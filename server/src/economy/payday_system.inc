#if defined _SRC_ECONOMY_PAYDAY_SYSTEM_INC
    #endinput
#endif
#define _SRC_ECONOMY_PAYDAY_SYSTEM_INC

// Sistem Payday Periodik & Klaim Atomik di ATM
//   - Akumulasi 1 menit setiap Needs tick (ECON_PAYDAY_INTERVAL_MIN = 60 menit)
//   - Semua perhitungan integer bulat (gaji dasar + bunga bank 0.1% dibatasi maks $25.000)
//   - Klaim payday memakai ECON_RS_PAYDAY_CLAIM = 10 (SELECT di indeks 9)

stock Payday_ComputeReward(bankBalance)
{
    new interest = 0;
    if (bankBalance > 0)
    {
        interest = bankBalance / 1000; // 0.10% integer murni, bebas overflow
        if (interest > ECON_PAYDAY_MAX_INTEREST)
        {
            interest = ECON_PAYDAY_MAX_INTEREST;
        }
    }
    return ECON_PAYDAY_BASE_SALARY + interest;
}

stock bool:Payday_Accrue(playerid, bool:forcedByAdmin, adminid = INVALID_PLAYER_ID)
{
    if (!IsPlayerConnected(playerid) || !gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pCharId] <= 0)
    {
        return false;
    }
    if (!Econ_DbIsConnected())
    {
        return false;
    }

    new charId = gPlayer[playerid][pCharId];
    new userId = gPlayer[playerid][pUserId];
    new reward = Payday_ComputeReward(gPlayer[playerid][pBank]);
    new summary[160];

    if (forcedByAdmin && adminid != INVALID_PLAYER_ID)
    {
        new adminName[MAX_PLAYER_NAME + 1];
        Player_GetRpName(adminid, adminName, sizeof(adminName));
        format(summary, sizeof(summary), "Payday paksa (/paydaynow) oleh %s: +$%d", adminName, reward);
    }
    else
    {
        format(summary, sizeof(summary), "Akumulasi payday 60 menit: +$%d", reward);
    }

    new query[1536];
    mysql_format(gEconDbHandle, query, sizeof(query),
        "ROLLBACK;START TRANSACTION;" \
        "UPDATE characters SET payday_minutes = 0, payday_accrued = LEAST(payday_accrued + %d, %d) WHERE id = %d;" \
        "SET @ok = ROW_COUNT();" \
        "INSERT INTO audit_logs (category, action, actor_user_id, actor_char_id, target_user_id, target_char_id, summary) " \
        "SELECT 'economy', 'payday_accrue', NULLIF(%d, 0), id, NULL, NULL, '%e' FROM characters WHERE id = %d AND @ok = 1;" \
        "COMMIT;" \
        "SELECT @ok AS ok, payday_minutes, payday_accrued FROM characters WHERE id = %d;",
        reward, ECON_MAX_PAYDAY_ACCRUED, charId,
        userId, summary, charId,
        charId
    );

    mysql_tquery(gEconDbHandle, query, "OnEconPaydayAccrueDone", "iiiiii",
        charId, playerid, gEconPlayer[playerid][epSessionSeq], reward, forcedByAdmin ? 1 : 0, adminid);
    return true;
}

stock Payday_ProcessMinute(playerid)
{
    if (!IsPlayerConnected(playerid) || !gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pCharId] <= 0)
    {
        return 0;
    }
    if (!Econ_DbIsConnected())
    {
        return 0;
    }

    gEconPlayer[playerid][epPaydayMinutes]++;
    if (gEconPlayer[playerid][epPaydayMinutes] >= ECON_PAYDAY_INTERVAL_MIN)
    {
        Payday_Accrue(playerid, false, INVALID_PLAYER_ID);
    }
    else if (gPlayer[playerid][pBankOpen])
    {
        Bank_SendState(playerid);
    }
    return 1;
}

forward OnEconPaydayAccrueDone(charId, origPlayerId, seq, reward, forcedByAdmin, adminid);
public OnEconPaydayAccrueDone(charId, origPlayerId, seq, reward, forcedByAdmin, adminid)
{
    if (!Econ_AssertResultSet("OnEconPaydayAccrueDone", ECON_RS_PAYDAY_ACCRUE))
    {
        Econ_IssueRollback(origPlayerId, seq, ECON_ACT_PAYDAY_ACCRUE, "Gagal memproses akumulasi payday.");
        return 1;
    }

    new ok = 0, pmin = 0, pacc = 0;
    cache_get_value_name_int(0, "ok", ok);
    cache_get_value_name_int(0, "payday_minutes", pmin);
    cache_get_value_name_int(0, "payday_accrued", pacc);

    new livePid = Econ_FindOnlineByCharId(charId);
    if (ok == 1 && livePid != INVALID_PLAYER_ID)
    {
        gEconPlayer[livePid][epPaydayMinutes] = pmin;
        gEconPlayer[livePid][epPaydayAccrued] = pacc;

        new msg[144];
        format(msg, sizeof(msg), "Gaji +$%d siap diklaim di ATM (/atm). Total terkumpul: $%d.", reward, pacc);
        Hud_SendToast(livePid, "gold", "Payday Tersedia", msg, 5000);
        SendClientMessage(livePid, COLOR_SUCCESS, "[PAYDAY] Gaji payday Anda telah masuk ke tabungan payday. Kunjungi ATM terdekat (/atm) untuk klaim.");

        if (gPlayer[livePid][pBankOpen])
        {
            Bank_SendState(livePid);
        }
    }

    if (forcedByAdmin && adminid != INVALID_PLAYER_ID && IsPlayerConnected(adminid))
    {
        new adminMsg[128];
        format(adminMsg, sizeof(adminMsg), "[ADMIN] Payday +$%d diberikan ke karakter #%d (total siap klaim: $%d).",
            reward, charId, pacc);
        SendClientMessage(adminid, COLOR_SUCCESS, adminMsg);
    }
    return 1;
}

// Dipanggil dari bank_system.inc setelah seluruh gerbang ATM/busy/cooldown tervalidasi
stock Payday_ClaimFromAtm(playerid)
{
    if (gEconPlayer[playerid][epPaydayAccrued] <= 0)
    {
        Bank_SendResult(playerid, false, "payday", "Belum ada saldo payday yang dapat diklaim.");
        return 1;
    }
    if (gPlayer[playerid][pBank] > (ECON_MAX_BALANCE - gEconPlayer[playerid][epPaydayAccrued]))
    {
        Bank_SendResult(playerid, false, "payday", "Saldo bank akan melebihi batas maksimum ($1.000.000.000).");
        return 1;
    }

    new charId = gPlayer[playerid][pCharId];
    new userId = gPlayer[playerid][pUserId];
    new seq = gEconPlayer[playerid][epSessionSeq];

    gEconPlayer[playerid][epTxBusy] = true;
    gEconPlayer[playerid][epLastTxTick] = GetTickCount();

    // ECON_RS_PAYDAY_CLAIM = 10 -> SELECT final di indeks 9
    new query[2048];
    mysql_format(gEconDbHandle, query, sizeof(query),
        "ROLLBACK;START TRANSACTION;" \
        "SELECT payday_accrued, bank INTO @acc, @cur_bank FROM characters WHERE id = %d FOR UPDATE;" \
        "SET @claim = IF(@acc > 0 AND @cur_bank <= (%d - @acc), @acc, 0);" \
        "UPDATE characters SET bank = bank + @claim, payday_accrued = payday_accrued - @claim WHERE id = %d AND @claim > 0;" \
        "SET @ok = ROW_COUNT();" \
        "INSERT INTO bank_transactions (tx_type, wallet, owner_char_id, from_char_id, to_char_id, amount, fee, balance_after, counterparty_name, note) " \
        "SELECT 'payday', 'bank', id, NULL, id, @claim, 0, bank, 'Pemerintah Kota', 'Klaim Payday' FROM characters WHERE id = %d AND @ok = 1;" \
        "INSERT INTO audit_logs (category, action, actor_user_id, actor_char_id, target_user_id, target_char_id, summary) " \
        "SELECT 'economy', 'payday_claim', NULLIF(%d, 0), id, NULL, NULL, CONCAT('Klaim payday $', @claim) FROM characters WHERE id = %d AND @ok = 1;" \
        "COMMIT;" \
        "SELECT @ok AS ok, @claim AS claimed, cash, bank, payday_accrued FROM characters WHERE id = %d;",
        charId,
        ECON_MAX_BALANCE,
        charId,
        charId,
        userId, charId,
        charId
    );

    mysql_tquery(gEconDbHandle, query, "OnEconPaydayClaimDone", "ii", playerid, seq);
    return 1;
}

forward OnEconPaydayClaimDone(playerid, seq);
public OnEconPaydayClaimDone(playerid, seq)
{
    if (!Econ_AssertResultSet("OnEconPaydayClaimDone", ECON_RS_PAYDAY_CLAIM))
    {
        Econ_IssueRollback(playerid, seq, ECON_ACT_PAYDAY_CLAIM, "Klaim payday dibatalkan karena kesalahan database.");
        return 1;
    }

    new ok = 0, claimed = 0, cash = 0, bank = 0, paydayAcc = 0;
    cache_get_value_name_int(0, "ok", ok);
    cache_get_value_name_int(0, "claimed", claimed);
    cache_get_value_name_int(0, "cash", cash);
    cache_get_value_name_int(0, "bank", bank);
    cache_get_value_name_int(0, "payday_accrued", paydayAcc);

    if (!IsPlayerConnected(playerid) || gEconPlayer[playerid][epSessionSeq] != seq)
    {
        return 1;
    }

    gEconPlayer[playerid][epTxBusy] = false;
    Econ_SyncPlayerMoney(playerid, cash, bank, paydayAcc);

    if (ok == 1 && claimed > 0)
    {
        new msg[128];
        format(msg, sizeof(msg), "Berhasil mengklaim payday sebesar $%d ke rekening bank.", claimed);
        Bank_SendResult(playerid, true, "payday", msg);
        Hud_SendToast(playerid, "success", "Payday Diklaim", msg, 4500);
        Bank_FetchHistory(playerid);
    }
    else
    {
        Bank_SendResult(playerid, false, "payday", "Tidak ada saldo payday yang dapat diklaim saat ini.");
    }
    return 1;
}

// Perintah pemain: cek status payday
CMD:payday(playerid, const params[])
{
    #pragma unused params
    if (!gPlayer[playerid][pLoggedIn])
    {
        SendClientMessage(playerid, COLOR_ERROR, "Anda belum masuk ke dalam kota.");
        return 1;
    }

    new est = Payday_ComputeReward(gPlayer[playerid][pBank]);
    new msg[160];
    format(msg, sizeof(msg),
        "[PAYDAY] Progres: %d/%d menit | Siap klaim: $%d | Estimasi berikutnya: $%d (klaim di ATM via /atm).",
        gEconPlayer[playerid][epPaydayMinutes],
        ECON_PAYDAY_INTERVAL_MIN,
        gEconPlayer[playerid][epPaydayAccrued],
        est
    );
    SendClientMessage(playerid, COLOR_INFO, msg);
    return 1;
}

// Perintah admin Lv 4+: picu akumulasi payday segera (tercatat di audit_logs)
CMD:paydaynow(playerid, const params[])
{
    if (!Econ_HasAdminLevel(playerid, 4))
    {
        SendClientMessage(playerid, COLOR_ERROR, "Anda tidak memiliki izin (min. Admin level 4).");
        return 1;
    }
    if (!Econ_DbIsConnected())
    {
        SendClientMessage(playerid, COLOR_ERROR, "Koneksi database ekonomi belum aktif.");
        return 1;
    }

    new targetid = playerid;
    if (params[0] != '\0')
    {
        if (sscanf(params, "u", targetid))
        {
            SendClientMessage(playerid, COLOR_INFO, "Penggunaan: /paydaynow [id/nama (opsional)]");
            return 1;
        }
    }
    if (targetid == INVALID_PLAYER_ID || !IsPlayerConnected(targetid) || !gPlayer[targetid][pLoggedIn] || gPlayer[targetid][pCharId] <= 0)
    {
        SendClientMessage(playerid, COLOR_ERROR, "Target tidak ditemukan atau belum masuk kota.");
        return 1;
    }

    new targetName[MAX_PLAYER_NAME + 1], summary[160];
    Player_GetRpName(targetid, targetName, sizeof(targetName));
    format(summary, sizeof(summary), "Memicu /paydaynow untuk %s (char #%d)", targetName, gPlayer[targetid][pCharId]);
    Db_AuditLog("admin", "paydaynow", gPlayer[playerid][pUserId], gPlayer[playerid][pCharId], gPlayer[targetid][pUserId], gPlayer[targetid][pCharId], summary);

    Payday_Accrue(targetid, true, playerid);
    return 1;
}
