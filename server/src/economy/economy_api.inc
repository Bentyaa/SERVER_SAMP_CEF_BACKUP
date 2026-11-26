#if defined _SRC_ECONOMY_API_INC
    #endinput
#endif
#define _SRC_ECONOMY_API_INC

// API Ekonomi Atomik Terpusat (satu-satunya jalur legal mutasi cash & bank):
//   - Econ_Charge(playerid, wallet, amount, txType, counterparty, reason, onDoneCb, extraArg)
//   - Econ_Credit(playerid, wallet, amount, txType, counterparty, reason, onDoneCb, extraArg)
//   - Econ_AdminSetCash(adminid, targetid, newCash, reason)
//   - Econ_AdminGiveCash(adminid, targetid, delta, reason)
//
// Kontrak callback Econ_Charge/Econ_Credit:
//   forward OnMyFeatureDone(charId, playerid, bool:ok, extraArg);
//   - playerid = Econ_FindOnlineByCharId(charId) (INVALID_PLAYER_ID jika pemain sudah offline).
//   - Efek DB wajib setelah pembayaran (mis. insert item/kendaraan) WAJIB dijalankan memakai charId
//     walaupun playerid == INVALID_PLAYER_ID; efek online-only dilewati aman saat offline.

static stock Econ_NotifyApiFailure(charId, playerid, const onDoneCb[], extraArg)
{
    if (onDoneCb[0] != '\0')
    {
        CallLocalFunction(onDoneCb, "iiii", charId, playerid, 0, extraArg);
    }
}

stock bool:Econ_Charge(
    playerid,
    E_ECON_WALLET:wallet,
    amount,
    const txType[],
    const counterparty[],
    const reason[],
    const onDoneCb[] = "",
    extraArg = 0
)
{
    if (!IsPlayerConnected(playerid) || !gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pCharId] <= 0)
    {
        return false;
    }
    new charId = gPlayer[playerid][pCharId];
    new userId = gPlayer[playerid][pUserId];

    if (!Econ_DbIsConnected() || gEconPlayer[playerid][epTxBusy])
    {
        Econ_NotifyApiFailure(charId, playerid, onDoneCb, extraArg);
        return false;
    }
    if (amount < ECON_MIN_TX_AMOUNT || amount > ECON_MAX_TX_AMOUNT)
    {
        Econ_NotifyApiFailure(charId, playerid, onDoneCb, extraArg);
        return false;
    }
    if (wallet == ECON_WALLET_CASH && gPlayer[playerid][pCash] < amount)
    {
        Econ_NotifyApiFailure(charId, playerid, onDoneCb, extraArg);
        return false;
    }
    if (wallet == ECON_WALLET_BANK && gPlayer[playerid][pBank] < amount)
    {
        Econ_NotifyApiFailure(charId, playerid, onDoneCb, extraArg);
        return false;
    }

    new cleanType[25], cleanCounter[33], cleanReason[ECON_MAX_NOTE_LEN + 1], summary[160];
    Econ_SanitizeText(txType, cleanType, sizeof(cleanType));
    Econ_SanitizeText(counterparty, cleanCounter, sizeof(cleanCounter));
    Econ_SanitizeText(reason, cleanReason, sizeof(cleanReason));
    if (cleanType[0] == '\0') format(cleanType, sizeof(cleanType), "charge");
    if (cleanCounter[0] == '\0') format(cleanCounter, sizeof(cleanCounter), "Sistem Kota");
    format(summary, sizeof(summary), "Debit %s $%d (%s): %s",
        wallet == ECON_WALLET_CASH ? "cash" : "bank", amount, cleanCounter, cleanReason);

    new seq = gEconPlayer[playerid][epSessionSeq];
    gEconPlayer[playerid][epTxBusy] = true;

    new query[2048];
    if (wallet == ECON_WALLET_CASH)
    {
        mysql_format(gEconDbHandle, query, sizeof(query),
            "ROLLBACK;START TRANSACTION;" \
            "UPDATE characters SET cash = cash - %d WHERE id = %d AND cash >= %d;" \
            "SET @ok = ROW_COUNT();" \
            "INSERT INTO bank_transactions (tx_type, wallet, owner_char_id, from_char_id, to_char_id, amount, fee, balance_after, counterparty_name, note) " \
            "SELECT '%e', 'cash', id, id, NULL, %d, 0, cash, '%e', '%e' FROM characters WHERE id = %d AND @ok = 1;" \
            "INSERT INTO audit_logs (category, action, actor_user_id, actor_char_id, target_user_id, target_char_id, summary) " \
            "SELECT 'economy', '%e', NULLIF(%d, 0), id, NULL, NULL, '%e' FROM characters WHERE id = %d AND @ok = 1;" \
            "COMMIT;" \
            "SELECT @ok AS ok, cash, bank, payday_accrued FROM characters WHERE id = %d;",
            amount, charId, amount,
            cleanType, amount, cleanCounter, cleanReason, charId,
            cleanType, userId, summary, charId,
            charId
        );
    }
    else
    {
        mysql_format(gEconDbHandle, query, sizeof(query),
            "ROLLBACK;START TRANSACTION;" \
            "UPDATE characters SET bank = bank - %d WHERE id = %d AND bank >= %d;" \
            "SET @ok = ROW_COUNT();" \
            "INSERT INTO bank_transactions (tx_type, wallet, owner_char_id, from_char_id, to_char_id, amount, fee, balance_after, counterparty_name, note) " \
            "SELECT '%e', 'bank', id, id, NULL, %d, 0, bank, '%e', '%e' FROM characters WHERE id = %d AND @ok = 1;" \
            "INSERT INTO audit_logs (category, action, actor_user_id, actor_char_id, target_user_id, target_char_id, summary) " \
            "SELECT 'economy', '%e', NULLIF(%d, 0), id, NULL, NULL, '%e' FROM characters WHERE id = %d AND @ok = 1;" \
            "COMMIT;" \
            "SELECT @ok AS ok, cash, bank, payday_accrued FROM characters WHERE id = %d;",
            amount, charId, amount,
            cleanType, amount, cleanCounter, cleanReason, charId,
            cleanType, userId, summary, charId,
            charId
        );
    }

    mysql_tquery(gEconDbHandle, query, "OnEconApiMutateDone", "iiiiis",
        charId, playerid, seq, ECON_ACT_API_CHARGE, extraArg, onDoneCb);
    return true;
}

stock bool:Econ_Credit(
    playerid,
    E_ECON_WALLET:wallet,
    amount,
    const txType[],
    const counterparty[],
    const reason[],
    const onDoneCb[] = "",
    extraArg = 0
)
{
    if (!IsPlayerConnected(playerid) || !gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pCharId] <= 0)
    {
        return false;
    }
    new charId = gPlayer[playerid][pCharId];
    new userId = gPlayer[playerid][pUserId];

    if (!Econ_DbIsConnected() || gEconPlayer[playerid][epTxBusy])
    {
        Econ_NotifyApiFailure(charId, playerid, onDoneCb, extraArg);
        return false;
    }
    if (amount < ECON_MIN_TX_AMOUNT || amount > ECON_MAX_TX_AMOUNT)
    {
        Econ_NotifyApiFailure(charId, playerid, onDoneCb, extraArg);
        return false;
    }
    if (wallet == ECON_WALLET_CASH && gPlayer[playerid][pCash] > (ECON_MAX_BALANCE - amount))
    {
        Econ_NotifyApiFailure(charId, playerid, onDoneCb, extraArg);
        return false;
    }
    if (wallet == ECON_WALLET_BANK && gPlayer[playerid][pBank] > (ECON_MAX_BALANCE - amount))
    {
        Econ_NotifyApiFailure(charId, playerid, onDoneCb, extraArg);
        return false;
    }

    new cleanType[25], cleanCounter[33], cleanReason[ECON_MAX_NOTE_LEN + 1], summary[160];
    Econ_SanitizeText(txType, cleanType, sizeof(cleanType));
    Econ_SanitizeText(counterparty, cleanCounter, sizeof(cleanCounter));
    Econ_SanitizeText(reason, cleanReason, sizeof(cleanReason));
    if (cleanType[0] == '\0') format(cleanType, sizeof(cleanType), "credit");
    if (cleanCounter[0] == '\0') format(cleanCounter, sizeof(cleanCounter), "Sistem Kota");
    format(summary, sizeof(summary), "Kredit %s $%d (%s): %s",
        wallet == ECON_WALLET_CASH ? "cash" : "bank", amount, cleanCounter, cleanReason);

    new seq = gEconPlayer[playerid][epSessionSeq];
    gEconPlayer[playerid][epTxBusy] = true;

    new query[2048];
    if (wallet == ECON_WALLET_CASH)
    {
        mysql_format(gEconDbHandle, query, sizeof(query),
            "ROLLBACK;START TRANSACTION;" \
            "UPDATE characters SET cash = cash + %d WHERE id = %d AND cash <= (%d - %d);" \
            "SET @ok = ROW_COUNT();" \
            "INSERT INTO bank_transactions (tx_type, wallet, owner_char_id, from_char_id, to_char_id, amount, fee, balance_after, counterparty_name, note) " \
            "SELECT '%e', 'cash', id, NULL, id, %d, 0, cash, '%e', '%e' FROM characters WHERE id = %d AND @ok = 1;" \
            "INSERT INTO audit_logs (category, action, actor_user_id, actor_char_id, target_user_id, target_char_id, summary) " \
            "SELECT 'economy', '%e', NULLIF(%d, 0), id, NULL, NULL, '%e' FROM characters WHERE id = %d AND @ok = 1;" \
            "COMMIT;" \
            "SELECT @ok AS ok, cash, bank, payday_accrued FROM characters WHERE id = %d;",
            amount, charId, ECON_MAX_BALANCE, amount,
            cleanType, amount, cleanCounter, cleanReason, charId,
            cleanType, userId, summary, charId,
            charId
        );
    }
    else
    {
        mysql_format(gEconDbHandle, query, sizeof(query),
            "ROLLBACK;START TRANSACTION;" \
            "UPDATE characters SET bank = bank + %d WHERE id = %d AND bank <= (%d - %d);" \
            "SET @ok = ROW_COUNT();" \
            "INSERT INTO bank_transactions (tx_type, wallet, owner_char_id, from_char_id, to_char_id, amount, fee, balance_after, counterparty_name, note) " \
            "SELECT '%e', 'bank', id, NULL, id, %d, 0, bank, '%e', '%e' FROM characters WHERE id = %d AND @ok = 1;" \
            "INSERT INTO audit_logs (category, action, actor_user_id, actor_char_id, target_user_id, target_char_id, summary) " \
            "SELECT 'economy', '%e', NULLIF(%d, 0), id, NULL, NULL, '%e' FROM characters WHERE id = %d AND @ok = 1;" \
            "COMMIT;" \
            "SELECT @ok AS ok, cash, bank, payday_accrued FROM characters WHERE id = %d;",
            amount, charId, ECON_MAX_BALANCE, amount,
            cleanType, amount, cleanCounter, cleanReason, charId,
            cleanType, userId, summary, charId,
            charId
        );
    }

    mysql_tquery(gEconDbHandle, query, "OnEconApiMutateDone", "iiiiis",
        charId, playerid, seq, ECON_ACT_API_CREDIT, extraArg, onDoneCb);
    return true;
}

forward OnEconApiMutateDone(charId, origPlayerId, seq, actionCode, extraArg, const onDoneCb[]);
public OnEconApiMutateDone(charId, origPlayerId, seq, actionCode, extraArg, const onDoneCb[])
{
    new resolvedPid = Econ_FindOnlineByCharId(charId);

    if (!Econ_AssertResultSet("OnEconApiMutateDone", ECON_RS_API_MUTATE))
    {
        Econ_IssueRollback(origPlayerId, seq, actionCode, "Transaksi dibatalkan karena kesalahan database.");
        if (onDoneCb[0] != '\0')
        {
            CallLocalFunction(onDoneCb, "iiii", charId, resolvedPid, 0, extraArg);
        }
        return 1;
    }

    new ok = 0, cash = 0, bank = 0, paydayAcc = 0;
    cache_get_value_name_int(0, "ok", ok);
    cache_get_value_name_int(0, "cash", cash);
    cache_get_value_name_int(0, "bank", bank);
    cache_get_value_name_int(0, "payday_accrued", paydayAcc);

    if (origPlayerId != INVALID_PLAYER_ID && IsPlayerConnected(origPlayerId) && gEconPlayer[origPlayerId][epSessionSeq] == seq)
    {
        gEconPlayer[origPlayerId][epTxBusy] = false;
    }

    if (resolvedPid != INVALID_PLAYER_ID)
    {
        gEconPlayer[resolvedPid][epTxBusy] = false;
        Econ_SyncPlayerMoney(resolvedPid, cash, bank, paydayAcc);
    }

    // Callback SELALU dipanggil membawa charId (meski pemain sudah offline / resolvedPid == INVALID_PLAYER_ID)
    if (onDoneCb[0] != '\0')
    {
        CallLocalFunction(onDoneCb, "iiii", charId, resolvedPid, (ok == 1) ? 1 : 0, extraArg);
    }
    return 1;
}

// =========================================================================
// API Admin Atomik (/setmoney & /givemoney — ECON_RS_ADMIN_ADJUST = 11)
// =========================================================================
stock bool:Econ_AdminSetCash(adminid, targetid, newCash, const reason[] = "Admin /setmoney")
{
    if (!IsPlayerConnected(targetid) || !gPlayer[targetid][pLoggedIn] || gPlayer[targetid][pCharId] <= 0)
    {
        Hud_Notify(adminid, "error", "Ekonomi Admin", "Target tidak ditemukan atau belum masuk kota.", 4000);
        return false;
    }
    if (!Econ_DbIsConnected())
    {
        Hud_Notify(adminid, "error", "Ekonomi Admin", "Koneksi database ekonomi tidak aktif.", 4000);
        return false;
    }
    if (gEconPlayer[targetid][epTxBusy])
    {
        Hud_Notify(adminid, "warning", "Ekonomi Admin", "Target sedang menjalankan transaksi keuangan. Coba sesaat lagi.", 4000);
        return false;
    }
    if (newCash < 0 || newCash > ECON_MAX_BALANCE)
    {
        Hud_Notify(adminid, "error", "Ekonomi Admin", "Jumlah uang harus antara $0 hingga $1.000.000.000.", 4000);
        return false;
    }

    new adminName[MAX_PLAYER_NAME + 1], targetName[MAX_PLAYER_NAME + 1];
    new cleanReason[ECON_MAX_NOTE_LEN + 1], summary[160];
    Player_GetRpName(adminid, adminName, sizeof(adminName));
    Player_GetRpName(targetid, targetName, sizeof(targetName));
    Econ_SanitizeText(reason, cleanReason, sizeof(cleanReason));
    format(summary, sizeof(summary), "Set uang tunai %s menjadi $%d (%s)", targetName, newCash, cleanReason);

    new targetCharId = gPlayer[targetid][pCharId];
    new targetSeq = gEconPlayer[targetid][epSessionSeq];
    gEconPlayer[targetid][epTxBusy] = true;

    // Catatan MariaDB 10.4.32: SET @new_cash dan SET @delta dipisah 2 statement (ECON_RS_ADMIN_ADJUST = 11)
    new query[2048];
    mysql_format(gEconDbHandle, query, sizeof(query),
        "ROLLBACK;START TRANSACTION;" \
        "SELECT cash INTO @old_cash FROM characters WHERE id = %d FOR UPDATE;" \
        "SET @new_cash = %d;" \
        "SET @delta = ABS(@new_cash - @old_cash);" \
        "UPDATE characters SET cash = @new_cash WHERE id = %d AND @delta > 0;" \
        "SET @ok = ROW_COUNT();" \
        "INSERT INTO bank_transactions (tx_type, wallet, owner_char_id, from_char_id, to_char_id, amount, fee, balance_after, counterparty_name, note) " \
        "SELECT 'admin_adjust', 'cash', id, IF(@new_cash < @old_cash, id, NULL), IF(@new_cash >= @old_cash, id, NULL), @delta, 0, cash, '%e', '%e' " \
        "FROM characters WHERE id = %d AND @ok = 1;" \
        "INSERT INTO audit_logs (category, action, actor_user_id, actor_char_id, target_user_id, target_char_id, summary) " \
        "SELECT 'admin', 'setmoney', NULLIF(%d, 0), NULLIF(%d, 0), NULLIF(%d, 0), id, '%e' " \
        "FROM characters WHERE id = %d AND @ok = 1;" \
        "COMMIT;" \
        "SELECT @ok AS ok, @old_cash AS old_cash, @delta AS delta, cash, bank FROM characters WHERE id = %d;",
        targetCharId,
        newCash,
        targetCharId,
        adminName, cleanReason, targetCharId,
        gPlayer[adminid][pUserId], gPlayer[adminid][pCharId], gPlayer[targetid][pUserId], summary, targetCharId,
        targetCharId
    );

    mysql_tquery(gEconDbHandle, query, "OnEconAdminAdjustDone", "iiiiii",
        adminid, gEconPlayer[adminid][epSessionSeq], targetid, targetSeq, targetCharId, ECON_ACT_ADMIN_SET);
    return true;
}

stock bool:Econ_AdminGiveCash(adminid, targetid, delta, const reason[] = "Admin /givemoney")
{
    if (!IsPlayerConnected(targetid) || !gPlayer[targetid][pLoggedIn] || gPlayer[targetid][pCharId] <= 0)
    {
        Hud_Notify(adminid, "error", "Ekonomi Admin", "Target tidak ditemukan atau belum masuk kota.", 4000);
        return false;
    }
    if (!Econ_DbIsConnected())
    {
        Hud_Notify(adminid, "error", "Ekonomi Admin", "Koneksi database ekonomi tidak aktif.", 4000);
        return false;
    }
    if (gEconPlayer[targetid][epTxBusy])
    {
        Hud_Notify(adminid, "warning", "Ekonomi Admin", "Target sedang menjalankan transaksi keuangan. Coba sesaat lagi.", 4000);
        return false;
    }
    if (delta == 0 || delta < -ECON_MAX_TX_AMOUNT || delta > ECON_MAX_TX_AMOUNT)
    {
        Hud_Notify(adminid, "error", "Ekonomi Admin", "Perubahan uang harus antara -$50.000.000 hingga +$50.000.000 (tidak 0).", 4000);
        return false;
    }

    new adminName[MAX_PLAYER_NAME + 1], targetName[MAX_PLAYER_NAME + 1];
    new cleanReason[ECON_MAX_NOTE_LEN + 1], summary[160];
    Player_GetRpName(adminid, adminName, sizeof(adminName));
    Player_GetRpName(targetid, targetName, sizeof(targetName));
    Econ_SanitizeText(reason, cleanReason, sizeof(cleanReason));
    format(summary, sizeof(summary), "Give uang tunai %s sebesar %+d (%s)", targetName, delta, cleanReason);

    new targetCharId = gPlayer[targetid][pCharId];
    new targetSeq = gEconPlayer[targetid][epSessionSeq];
    gEconPlayer[targetid][epTxBusy] = true;

    new query[2048];
    mysql_format(gEconDbHandle, query, sizeof(query),
        "ROLLBACK;START TRANSACTION;" \
        "SELECT cash INTO @old_cash FROM characters WHERE id = %d FOR UPDATE;" \
        "SET @new_cash = GREATEST(0, LEAST(%d, @old_cash + (%d)));" \
        "SET @delta = ABS(@new_cash - @old_cash);" \
        "UPDATE characters SET cash = @new_cash WHERE id = %d AND @delta > 0;" \
        "SET @ok = ROW_COUNT();" \
        "INSERT INTO bank_transactions (tx_type, wallet, owner_char_id, from_char_id, to_char_id, amount, fee, balance_after, counterparty_name, note) " \
        "SELECT 'admin_adjust', 'cash', id, IF(@new_cash < @old_cash, id, NULL), IF(@new_cash >= @old_cash, id, NULL), @delta, 0, cash, '%e', '%e' " \
        "FROM characters WHERE id = %d AND @ok = 1;" \
        "INSERT INTO audit_logs (category, action, actor_user_id, actor_char_id, target_user_id, target_char_id, summary) " \
        "SELECT 'admin', 'givemoney', NULLIF(%d, 0), NULLIF(%d, 0), NULLIF(%d, 0), id, '%e' " \
        "FROM characters WHERE id = %d AND @ok = 1;" \
        "COMMIT;" \
        "SELECT @ok AS ok, @old_cash AS old_cash, @delta AS delta, cash, bank FROM characters WHERE id = %d;",
        targetCharId,
        ECON_MAX_BALANCE, delta,
        targetCharId,
        adminName, cleanReason, targetCharId,
        gPlayer[adminid][pUserId], gPlayer[adminid][pCharId], gPlayer[targetid][pUserId], summary, targetCharId,
        targetCharId
    );

    mysql_tquery(gEconDbHandle, query, "OnEconAdminAdjustDone", "iiiiii",
        adminid, gEconPlayer[adminid][epSessionSeq], targetid, targetSeq, targetCharId, ECON_ACT_ADMIN_GIVE);
    return true;
}

forward OnEconAdminAdjustDone(adminid, adminSeq, targetid, targetSeq, targetCharId, actionCode);
public OnEconAdminAdjustDone(adminid, adminSeq, targetid, targetSeq, targetCharId, actionCode)
{
    if (!Econ_AssertResultSet("OnEconAdminAdjustDone", ECON_RS_ADMIN_ADJUST))
    {
        Econ_IssueRollback(targetid, targetSeq, actionCode, "Penyesuaian uang gagal dan telah dibatalkan.");
        if (IsPlayerConnected(adminid) && gEconPlayer[adminid][epSessionSeq] == adminSeq)
        {
            Hud_Notify(adminid, "error", "Ekonomi Admin", "Penyesuaian uang gagal pada database (di-rollback).", 4500);
            if (gPlayer[adminid][pAdminPanelOpen])
            {
                CallLocalFunction("AdminPanel_SendFeedback", "iis", adminid, 0, "Penyesuaian uang gagal pada database (di-rollback).");
            }
        }
        return 1;
    }

    new ok = 0, oldCash = 0, delta = 0, cash = 0, bank = 0;
    cache_get_value_name_int(0, "ok", ok);
    cache_get_value_name_int(0, "old_cash", oldCash);
    cache_get_value_name_int(0, "delta", delta);
    cache_get_value_name_int(0, "cash", cash);
    cache_get_value_name_int(0, "bank", bank);

    if (IsPlayerConnected(targetid) && gEconPlayer[targetid][epSessionSeq] == targetSeq)
    {
        gEconPlayer[targetid][epTxBusy] = false;
    }

    new liveTarget = Econ_FindOnlineByCharId(targetCharId);
    if (liveTarget != INVALID_PLAYER_ID)
    {
        gEconPlayer[liveTarget][epTxBusy] = false;
        Econ_SyncPlayerMoney(liveTarget, cash, bank);
    }

    if (IsPlayerConnected(adminid) && gEconPlayer[adminid][epSessionSeq] == adminSeq)
    {
        new msg[144];
        if (ok == 1)
        {
            format(msg, sizeof(msg), "Uang tunai karakter #%d diperbarui: $%d -> $%d (selisih $%d).",
                targetCharId, oldCash, cash, delta);
            Hud_Notify(adminid, "success", "Ekonomi Admin", msg, 4500);
            if (gPlayer[adminid][pAdminPanelOpen])
            {
                CallLocalFunction("AdminPanel_SendFeedback", "iis", adminid, 1, msg);
            }
        }
        else
        {
            format(msg, sizeof(msg), "Tidak ada perubahan saldo tunai (saldo tetap $%d).", cash);
            Hud_Notify(adminid, "info", "Ekonomi Admin", msg, 4000);
            if (gPlayer[adminid][pAdminPanelOpen])
            {
                CallLocalFunction("AdminPanel_SendFeedback", "iis", adminid, 0, msg);
            }
        }
    }

    if (ok == 1 && liveTarget != INVALID_PLAYER_ID)
    {
        new tMsg[128];
        format(tMsg, sizeof(tMsg), "Saldo tunai Anda disesuaikan oleh admin menjadi $%d.", cash);
        Hud_SendToast(liveTarget, "info", "Penyesuaian Admin", tMsg, 4500);
        if (gPlayer[liveTarget][pBankOpen])
        {
            Bank_FetchHistory(liveTarget);
        }
    }
    return 1;
}

stock bool:Econ_AdminSetBank(adminid, targetid, newBank, const reason[] = "Admin /setbankmoney")
{
    if (!IsPlayerConnected(targetid) || !gPlayer[targetid][pLoggedIn] || gPlayer[targetid][pCharId] <= 0)
    {
        Hud_Notify(adminid, "error", "Ekonomi Admin", "Target tidak ditemukan atau belum masuk kota.", 4000);
        return false;
    }
    if (!Econ_DbIsConnected())
    {
        Hud_Notify(adminid, "error", "Ekonomi Admin", "Koneksi database ekonomi tidak aktif.", 4000);
        return false;
    }
    if (gEconPlayer[targetid][epTxBusy])
    {
        Hud_Notify(adminid, "warning", "Ekonomi Admin", "Target sedang menjalankan transaksi keuangan. Coba sesaat lagi.", 4000);
        return false;
    }
    if (newBank < 0 || newBank > ECON_MAX_BALANCE)
    {
        Hud_Notify(adminid, "error", "Ekonomi Admin", "Jumlah saldo bank harus antara $0 hingga $1.000.000.000.", 4000);
        return false;
    }

    new adminName[MAX_PLAYER_NAME + 1], targetName[MAX_PLAYER_NAME + 1];
    new cleanReason[ECON_MAX_NOTE_LEN + 1], summary[160];
    Player_GetRpName(adminid, adminName, sizeof(adminName));
    Player_GetRpName(targetid, targetName, sizeof(targetName));
    Econ_SanitizeText(reason, cleanReason, sizeof(cleanReason));
    format(summary, sizeof(summary), "Set saldo bank %s menjadi $%d (%s)", targetName, newBank, cleanReason);

    new targetCharId = gPlayer[targetid][pCharId];
    new targetSeq = gEconPlayer[targetid][epSessionSeq];
    gEconPlayer[targetid][epTxBusy] = true;

    new query[2048];
    mysql_format(gEconDbHandle, query, sizeof(query),
        "ROLLBACK;START TRANSACTION;" \
        "SELECT bank INTO @old_bank FROM characters WHERE id = %d FOR UPDATE;" \
        "SET @new_bank = %d;" \
        "SET @delta = ABS(@new_bank - @old_bank);" \
        "UPDATE characters SET bank = @new_bank WHERE id = %d AND @delta > 0;" \
        "SET @ok = ROW_COUNT();" \
        "INSERT INTO bank_transactions (tx_type, wallet, owner_char_id, from_char_id, to_char_id, amount, fee, balance_after, counterparty_name, note) " \
        "SELECT 'admin_adjust', 'bank', id, IF(@new_bank < @old_bank, id, NULL), IF(@new_bank >= @old_bank, id, NULL), @delta, 0, bank, '%e', '%e' " \
        "FROM characters WHERE id = %d AND @ok = 1;" \
        "INSERT INTO audit_logs (category, action, actor_user_id, actor_char_id, target_user_id, target_char_id, summary) " \
        "SELECT 'admin', 'setbankmoney', NULLIF(%d, 0), NULLIF(%d, 0), NULLIF(%d, 0), id, '%e' " \
        "FROM characters WHERE id = %d AND @ok = 1;" \
        "COMMIT;" \
        "SELECT @ok AS ok, @old_bank AS old_bank, @delta AS delta, cash, bank FROM characters WHERE id = %d;",
        targetCharId,
        newBank,
        targetCharId,
        adminName, cleanReason, targetCharId,
        gPlayer[adminid][pUserId], gPlayer[adminid][pCharId], gPlayer[targetid][pUserId], summary, targetCharId,
        targetCharId
    );

    mysql_tquery(gEconDbHandle, query, "OnEconAdminSetBankDone", "iiiiii",
        adminid, gEconPlayer[adminid][epSessionSeq], targetid, targetSeq, targetCharId, ECON_ACT_ADMIN_SET_BANK);
    return true;
}

forward OnEconAdminSetBankDone(adminid, adminSeq, targetid, targetSeq, targetCharId, actionCode);
public OnEconAdminSetBankDone(adminid, adminSeq, targetid, targetSeq, targetCharId, actionCode)
{
    if (!Econ_AssertResultSet("OnEconAdminSetBankDone", ECON_RS_ADMIN_ADJUST))
    {
        Econ_IssueRollback(targetid, targetSeq, actionCode, "Penyesuaian saldo bank gagal dan telah dibatalkan.");
        if (IsPlayerConnected(adminid) && gEconPlayer[adminid][epSessionSeq] == adminSeq)
        {
            Hud_Notify(adminid, "error", "Ekonomi Admin", "Penyesuaian saldo bank gagal pada database (di-rollback).", 4500);
            if (gPlayer[adminid][pAdminPanelOpen])
            {
                CallLocalFunction("AdminPanel_SendFeedback", "iis", adminid, 0, "Penyesuaian saldo bank gagal pada database (di-rollback).");
            }
        }
        return 1;
    }

    new ok = 0, oldBank = 0, delta = 0, cash = 0, bank = 0;
    cache_get_value_name_int(0, "ok", ok);
    cache_get_value_name_int(0, "old_bank", oldBank);
    cache_get_value_name_int(0, "delta", delta);
    cache_get_value_name_int(0, "cash", cash);
    cache_get_value_name_int(0, "bank", bank);

    if (IsPlayerConnected(targetid) && gEconPlayer[targetid][epSessionSeq] == targetSeq)
    {
        gEconPlayer[targetid][epTxBusy] = false;
    }

    new liveTarget = Econ_FindOnlineByCharId(targetCharId);
    if (liveTarget != INVALID_PLAYER_ID)
    {
        gEconPlayer[liveTarget][epTxBusy] = false;
        Econ_SyncPlayerMoney(liveTarget, cash, bank);
    }

    if (IsPlayerConnected(adminid) && gEconPlayer[adminid][epSessionSeq] == adminSeq)
    {
        new msg[144];
        if (ok == 1)
        {
            format(msg, sizeof(msg), "Saldo bank karakter #%d diperbarui: $%d -> $%d (selisih $%d).",
                targetCharId, oldBank, bank, delta);
            Hud_Notify(adminid, "success", "Ekonomi Admin", msg, 4500);
            if (gPlayer[adminid][pAdminPanelOpen])
            {
                CallLocalFunction("AdminPanel_SendFeedback", "iis", adminid, 1, msg);
            }
        }
        else
        {
            format(msg, sizeof(msg), "Tidak ada perubahan saldo bank (saldo tetap $%d).", bank);
            Hud_Notify(adminid, "info", "Ekonomi Admin", msg, 4000);
            if (gPlayer[adminid][pAdminPanelOpen])
            {
                CallLocalFunction("AdminPanel_SendFeedback", "iis", adminid, 0, msg);
            }
        }
    }

    if (ok == 1 && liveTarget != INVALID_PLAYER_ID)
    {
        new tMsg[128];
        format(tMsg, sizeof(tMsg), "Saldo rekening bank Anda disesuaikan oleh admin menjadi $%d.", bank);
        Hud_SendToast(liveTarget, "info", "Penyesuaian Admin", tMsg, 4500);
        if (gPlayer[liveTarget][pBankOpen])
        {
            Bank_FetchHistory(liveTarget);
        }
    }
    return 1;
}
