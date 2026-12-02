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
    CallLocalFunction("Billing_CheckDueForPlayer", "i", playerid);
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

        if (gPlayer[livePid][pBankOpen])
        {
            Bank_SendState(livePid);
        }
    }

    if (forcedByAdmin && adminid != INVALID_PLAYER_ID && IsPlayerConnected(adminid))
    {
        new adminMsg[128];
        format(adminMsg, sizeof(adminMsg), "Payday +$%d diberikan ke karakter #%d (total siap klaim: $%d).",
            reward, charId, pacc);
        Hud_Notify(adminid, "success", "Payday Admin", adminMsg, 4500);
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
        Payday_SendResult(playerid, true, msg);
        Payday_SendState(playerid);
        Hud_SendToast(playerid, "success", "Payday Diklaim", msg, 4500);
        Bank_FetchHistory(playerid);
    }
    else
    {
        Bank_SendResult(playerid, false, "payday", "Tidak ada saldo payday yang dapat diklaim saat ini.");
        Payday_SendResult(playerid, false, "Tidak ada saldo payday yang dapat diklaim saat ini.");
    }
    return 1;
}

forward CefBridge_OpenPayday(playerid);
forward CefBridge_ClosePayday(playerid);
forward OnCefPaydayUiReady(playerid, browserid);
forward OnCefPaydayClaim(playerid, browserid);
forward OnCefPaydayClose(playerid, browserid);

stock Payday_SendState(playerid)
{
    if (!IsPlayerConnected(playerid) || !gPlayer[playerid][pPaydayUiOpen]) return 0;
    new rpName[MAX_PLAYER_NAME + 1];
    Player_GetRpName(playerid, rpName, sizeof(rpName));
    new est = Payday_ComputeReward(gPlayer[playerid][pBank]);
    CEF_EmitEvent(playerid, BROWSER_ID_PAYDAY, "payday:state",
        CEF_STR(rpName),
        CEF_STR(gEconPlayer[playerid][epBankAccount]),
        CEF_INT(gPlayer[playerid][pBank]),
        CEF_INT(gEconPlayer[playerid][epPaydayAccrued]),
        CEF_INT(gEconPlayer[playerid][epPaydayMinutes]),
        CEF_INT(ECON_PAYDAY_INTERVAL_MIN),
        CEF_INT(est)
    );
    return 1;
}

stock Payday_SendResult(playerid, bool:ok, const message[])
{
    if (!IsPlayerConnected(playerid) || !gPlayer[playerid][pPaydayUiOpen]) return 0;
    CEF_EmitEvent(playerid, BROWSER_ID_PAYDAY, "payday:result", CEF_BOOL(ok), CEF_STR(message));
    return 1;
}

stock Payday_OpenUi(playerid)
{
    if (!gPlayer[playerid][pCefReady] || !gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pCharId] <= 0) return 0;
    if (gPlayer[playerid][pKnockedDown])
    {
        Hud_Notify(playerid, "error", "Loket Payday", "Tidak dapat mengakses Loket Payday saat sedang pingsan.", 3800);
        return 0;
    }
    if (!Atm_IsPlayerNearPaydayPoint(playerid, 4.5))
    {
        Hud_Notify(playerid, "warning", "Loket Payday", "Datangi Loket Payday di Balai Kota untuk mengklaim gaji.", 4200);
        return 0;
    }
    if (gPlayer[playerid][pPaydayUiOpen])
    {
        Payday_SendState(playerid);
        return 1;
    }
    return CefBridge_OpenPayday(playerid);
}

public OnCefPaydayUiReady(playerid, browserid)
{
    if (browserid != BROWSER_ID_PAYDAY || !gPlayer[playerid][pPaydayUiOpen] || !gPlayer[playerid][pLoggedIn]) return 1;
    if (!Atm_IsPlayerNearPaydayPoint(playerid, 5.0))
    {
        CefBridge_ClosePayday(playerid);
        return 1;
    }
    Payday_SendState(playerid);
    return 1;
}

public OnCefPaydayClaim(playerid, browserid)
{
    if (browserid != BROWSER_ID_PAYDAY || !gPlayer[playerid][pPaydayUiOpen] || !gPlayer[playerid][pLoggedIn]) return 1;
    if (!Atm_IsPlayerNearPaydayPoint(playerid, 5.0))
    {
        Payday_SendResult(playerid, false, "Anda terlalu jauh dari Loket Payday Balai Kota.");
        CefBridge_ClosePayday(playerid);
        return 1;
    }
    if (!Econ_DbIsConnected())
    {
        Payday_SendResult(playerid, false, "Layanan ekonomi sedang tidak tersedia.");
        return 1;
    }
    if (gEconPlayer[playerid][epTxBusy])
    {
        Payday_SendResult(playerid, false, "Transaksi sebelumnya masih diproses.");
        return 1;
    }
    return Payday_ClaimFromAtm(playerid);
}

public OnCefPaydayClose(playerid, browserid)
{
    if (browserid != BROWSER_ID_PAYDAY) return 1;
    CefBridge_ClosePayday(playerid);
    return 1;
}

// Perintah pemain: buka Loket Payday (jika di Balai Kota) atau cek status payday
CMD:payday(playerid, const params[])
{
    #pragma unused params
    if (!gPlayer[playerid][pLoggedIn])
    {
        Hud_Notify(playerid, "error", "Payday", "Anda belum masuk ke dalam kota.", 4000);
        return 1;
    }

    if (Atm_IsPlayerNearPaydayPoint(playerid, 4.5))
    {
        Payday_OpenUi(playerid);
        return 1;
    }

    new est = Payday_ComputeReward(gPlayer[playerid][pBank]);
    new msg[168];
    format(msg, sizeof(msg),
        "Progres: %d/%d menit | Siap klaim: $%d | Estimasi berikutnya: $%d (klaim di Loket Payday Balai Kota).",
        gEconPlayer[playerid][epPaydayMinutes],
        ECON_PAYDAY_INTERVAL_MIN,
        gEconPlayer[playerid][epPaydayAccrued],
        est
    );
    Hud_Notify(playerid, "info", "Status Payday", msg, 5500);
    return 1;
}

// Perintah admin Lv 4+: picu akumulasi payday segera (tercatat di audit_logs)
CMD:paydaynow(playerid, const params[])
{
    if (!Econ_HasAdminLevel(playerid, 4))
    {
        Hud_Notify(playerid, "error", "Payday Admin", "Anda tidak memiliki izin (min. Admin level 4).", 4000);
        return 1;
    }
    if (!Econ_DbIsConnected())
    {
        Hud_Notify(playerid, "error", "Payday Admin", "Koneksi database ekonomi belum aktif.", 4000);
        return 1;
    }

    new targetid = playerid;
    if (params[0] != '\0')
    {
        if (sscanf(params, "u", targetid))
        {
            Hud_Notify(playerid, "info", "Penggunaan", "/paydaynow [id/nama (opsional)]", 4000);
            return 1;
        }
    }
    if (targetid == INVALID_PLAYER_ID || !IsPlayerConnected(targetid) || !gPlayer[targetid][pLoggedIn] || gPlayer[targetid][pCharId] <= 0)
    {
        Hud_Notify(playerid, "error", "Payday Admin", "Target tidak ditemukan atau belum masuk kota.", 4000);
        return 1;
    }

    new targetName[MAX_PLAYER_NAME + 1], summary[160];
    Player_GetRpName(targetid, targetName, sizeof(targetName));
    format(summary, sizeof(summary), "Memicu /paydaynow untuk %s (char #%d)", targetName, gPlayer[targetid][pCharId]);
    Db_AuditLog("admin", "paydaynow", gPlayer[playerid][pUserId], gPlayer[playerid][pCharId], gPlayer[targetid][pUserId], gPlayer[targetid][pCharId], summary);

    Payday_Accrue(targetid, true, playerid);
    return 1;
}
