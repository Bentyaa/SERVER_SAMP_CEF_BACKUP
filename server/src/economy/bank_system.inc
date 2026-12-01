#if defined _SRC_ECONOMY_BANK_SYSTEM_INC
    #endinput
#endif
#define _SRC_ECONOMY_BANK_SYSTEM_INC

// Sistem Bank & ATM CEF (BROWSER_ID_BANK = 1006):
//   - Deposit (ECON_RS_DEPOSIT = 8, idx 7)
//   - Withdraw (ECON_RS_WITHDRAW = 8, idx 7)
//   - Transfer 2 Langkah dengan Token Acak SHA-256 Sekali Pakai (ECON_RS_TRANSFER = 12, idx 11)
//   - Klaim Payday (delegasi ke Payday_ClaimFromAtm, ECON_RS_PAYDAY_CLAIM = 10, idx 9)
//   - Riwayat Mutasi khusus pemilik (WHERE owner_char_id = %d ORDER BY id DESC LIMIT 20)
//   - Setiap event memverifikasi ulang jarak ATM (<= 2.5m), status login, busy, & early return.

forward CefBridge_OpenBank(playerid);
forward CefBridge_CloseBank(playerid);

// Mode akses perbankan: 1 = ATM (Hanya Tarik Tunai), 2 = Kantor Bank (Lengkap: Setor, Tarik, Transfer, Payday)
static gBankAccessMode[MAX_PLAYERS];

public Bank_Open(playerid)
{
    if (!gPlayer[playerid][pCefReady] || !gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pCharId] <= 0)
    {
        return 0;
    }
    if (gPlayer[playerid][pKnockedDown])
    {
        Hud_Notify(playerid, "error", "Perbankan", "Tidak dapat menggunakan layanan bank/ATM saat sedang pingsan.", 4000);
        return 0;
    }
    if (!Econ_DbIsConnected())
    {
        Hud_Notify(playerid, "error", "Perbankan", "Layanan perbankan sedang tidak tersedia (database offline).", 4000);
        return 0;
    }

    if (Atm_IsPlayerNearBankBranch(playerid, 4.5))
    {
        gBankAccessMode[playerid] = 2;
    }
    else if (Atm_IsPlayerNearAny(playerid))
    {
        gBankAccessMode[playerid] = 1;
    }
    else if (Atm_IsPlayerNearPaydayPoint(playerid, 4.0))
    {
        return Payday_OpenUi(playerid);
    }
    else
    {
        Hud_Notify(playerid, "warning", "Perbankan", "Anda harus berada di dekat mesin ATM atau Kantor Bank Kota Impian.", 4000);
        return 0;
    }

    if (gPlayer[playerid][pInvOpen])
    {
        Storage_CloseForPlayer(playerid);
        CefBridge_CloseInventory(playerid);
    }
    if (gPlayer[playerid][pShopOpen]) Shop_Close(playerid);
    if (gPlayer[playerid][pCreditsOpen]) CefBridge_CloseCredits(playerid);
    if (gPlayer[playerid][pAdminPanelOpen]) CefBridge_CloseAdmin(playerid);
    if (gPlayer[playerid][pTicketOpen]) CefBridge_CloseTicket(playerid);

    Econ_ClearTransferToken(playerid);
    if (CefBridge_OpenBank(playerid))
    {
        return 1;
    }
    return 0;
}

public Bank_Close(playerid)
{
    Econ_ClearTransferToken(playerid);
    return CefBridge_CloseBank(playerid);
}

public Bank_SendState(playerid)
{
    if (!IsPlayerConnected(playerid) || !gPlayer[playerid][pBankOpen])
    {
        return 0;
    }

    new rpName[MAX_PLAYER_NAME + 1];
    Player_GetRpName(playerid, rpName, sizeof(rpName));

    CEF_EmitEvent(playerid, BROWSER_ID_BANK, "bank:state",
        CEF_STR(rpName),
        CEF_STR(gEconPlayer[playerid][epBankAccount]),
        CEF_INT(gPlayer[playerid][pCash]),
        CEF_INT(gPlayer[playerid][pBank]),
        CEF_INT(gEconPlayer[playerid][epPaydayAccrued]),
        CEF_INT(gEconPlayer[playerid][epPaydayMinutes]),
        CEF_INT(ECON_PAYDAY_INTERVAL_MIN),
        CEF_INT(ECON_MAX_TX_AMOUNT)
    );
    CEF_EmitEvent(playerid, BROWSER_ID_BANK, "bank:mode",
        CEF_STR((gBankAccessMode[playerid] == 2) ? "bank" : "atm"));
    return 1;
}

public Bank_SendResult(playerid, bool:ok, const action[], const message[])
{
    if (!IsPlayerConnected(playerid) || !gPlayer[playerid][pBankOpen])
    {
        return 0;
    }
    CEF_EmitEvent(playerid, BROWSER_ID_BANK, "bank:result",
        CEF_BOOL(ok), CEF_STR(action), CEF_STR(message));
    return 1;
}

// Gerbang validasi server wajib pada setiap event transaksi bank (selalu diikuti early return!)
static stock bool:Bank_ValidateAtmGate(playerid, browserid, const action[], bool:checkCooldown = true)
{
    if (browserid != BROWSER_ID_BANK || !gPlayer[playerid][pBankOpen] || !gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pCharId] <= 0)
    {
        return false;
    }
    if (gPlayer[playerid][pKnockedDown])
    {
        Bank_SendResult(playerid, false, action, "Tidak dapat bertransaksi saat sedang pingsan.");
        Bank_Close(playerid);
        return false;
    }
    if (!Atm_IsPlayerNearBankOrAtm(playerid))
    {
        Bank_SendResult(playerid, false, action, "Anda terlalu jauh dari mesin ATM atau Kantor Bank.");
        Hud_Notify(playerid, "warning", "Perbankan", "Sesi ditutup karena Anda menjauh dari mesin ATM / Kantor Bank.", 4000);
        Bank_Close(playerid);
        return false;
    }
    if (!Econ_DbIsConnected())
    {
        Bank_SendResult(playerid, false, action, "Koneksi database ekonomi tidak tersedia.");
        return false;
    }
    if (gEconPlayer[playerid][epTxBusy])
    {
        Bank_SendResult(playerid, false, action, "Transaksi sebelumnya masih diproses. Harap tunggu.");
        return false;
    }
    if (checkCooldown)
    {
        new now = GetTickCount();
        if (gEconPlayer[playerid][epLastTxTick] != 0 && (now - gEconPlayer[playerid][epLastTxTick]) < ECON_TX_COOLDOWN_MS)
        {
            Bank_SendResult(playerid, false, action, "Terlalu cepat! Tunggu 1.5 detik antar transaksi.");
            return false;
        }
    }
    return true;
}

// =========================================================================
// 1. UI Ready & Riwayat Mutasi (WHERE owner_char_id = %d ORDER BY id DESC)
// =========================================================================
forward OnCefBankUiReady(playerid, browserid);
public OnCefBankUiReady(playerid, browserid)
{
    if (browserid != BROWSER_ID_BANK || !gPlayer[playerid][pBankOpen] || !gPlayer[playerid][pLoggedIn])
    {
        return 1;
    }
    if (!Atm_IsPlayerNearBankOrAtm(playerid))
    {
        Bank_Close(playerid);
        return 1;
    }

    if (gEconPlayer[playerid][epBankAccount][0] == '\0' && !gEconPlayer[playerid][epAccountAssigning] && gPlayer[playerid][pCharId] > 0)
    {
        Econ_AssignCharAccountAsync(gPlayer[playerid][pCharId], playerid, gEconPlayer[playerid][epSessionSeq], 0);
    }

    Bank_SendState(playerid);
    Bank_FetchHistory(playerid);
    return 1;
}

public Bank_FetchHistory(playerid)
{
    if (!IsPlayerConnected(playerid) || !gPlayer[playerid][pLoggedIn] || !gPlayer[playerid][pBankOpen] || gPlayer[playerid][pCharId] <= 0)
    {
        return 0;
    }
    if (!Db_IsConnected())
    {
        return 0;
    }

    new query[320];
    mysql_format(gDbHandle, query, sizeof(query),
        "SELECT id, tx_type, wallet, amount, balance_after, counterparty_name, note, " \
        "DATE_FORMAT(created_at, '%%d/%%m %%H:%%i') AS ts " \
        "FROM bank_transactions WHERE owner_char_id = %d ORDER BY id DESC LIMIT %d",
        gPlayer[playerid][pCharId], ECON_MAX_HISTORY_ROWS
    );
    mysql_tquery(gDbHandle, query, "OnEconHistoryFetched", "ii", playerid, gEconPlayer[playerid][epSessionSeq]);
    return 1;
}

forward OnEconHistoryFetched(playerid, seq);
public OnEconHistoryFetched(playerid, seq)
{
    if (!IsPlayerConnected(playerid) || gEconPlayer[playerid][epSessionSeq] != seq || !gPlayer[playerid][pBankOpen])
    {
        return 1;
    }

    new rows = cache_num_rows();
    static payload[3584];
    new entry[224];
    payload[0] = '\0';

    for (new r = 0; r < rows && r < ECON_MAX_HISTORY_ROWS; r++)
    {
        new id, amount, balAfter;
        new txType[25], wallet[10], counter[33], note[ECON_MAX_NOTE_LEN + 1], ts[20];
        new cleanCounter[33], cleanNote[ECON_MAX_NOTE_LEN + 1];

        cache_get_value_name_int(r, "id", id);
        cache_get_value_name(r, "tx_type", txType, sizeof(txType));
        cache_get_value_name(r, "wallet", wallet, sizeof(wallet));
        cache_get_value_name_int(r, "amount", amount);
        cache_get_value_name_int(r, "balance_after", balAfter);
        cache_get_value_name(r, "counterparty_name", counter, sizeof(counter));
        cache_get_value_name(r, "note", note, sizeof(note));
        cache_get_value_name(r, "ts", ts, sizeof(ts));

        Econ_SanitizeText(counter, cleanCounter, sizeof(cleanCounter));
        Econ_SanitizeText(note, cleanNote, sizeof(cleanNote));

        format(entry, sizeof(entry), "%s%d~%s~%s~%d~%d~%s~%s~%s",
            payload[0] == '\0' ? "" : "|",
            id, txType, wallet, amount, balAfter, cleanCounter, cleanNote, ts
        );
        strcat(payload, entry, sizeof(payload));
    }

    CEF_EmitEvent(playerid, BROWSER_ID_BANK, "bank:history_data", CEF_STR(payload));
    return 1;
}

forward OnCefBankHistory(playerid, browserid);
public OnCefBankHistory(playerid, browserid)
{
    if (browserid != BROWSER_ID_BANK || !gPlayer[playerid][pBankOpen] || !gPlayer[playerid][pLoggedIn])
    {
        return 1;
    }
    if (!Atm_IsPlayerNearBankOrAtm(playerid))
    {
        Bank_Close(playerid);
        return 1;
    }
    new now = GetTickCount();
    if (gEconPlayer[playerid][epLastHistTick] != 0 && (now - gEconPlayer[playerid][epLastHistTick]) < ECON_HISTORY_COOLDOWN_MS)
    {
        return 1;
    }
    gEconPlayer[playerid][epLastHistTick] = now;
    Bank_FetchHistory(playerid);
    return 1;
}

// =========================================================================
// 2. Deposit (cash -> bank, ECON_RS_DEPOSIT = 8, SELECT di indeks 7)
// =========================================================================
forward OnCefBankDeposit(playerid, browserid, const amountStr[]);
public OnCefBankDeposit(playerid, browserid, const amountStr[])
{
    if (!Bank_ValidateAtmGate(playerid, browserid, "deposit", true))
    {
        return 1;
    }
    if (gBankAccessMode[playerid] != 2)
    {
        Bank_SendResult(playerid, false, "deposit", "Setor tunai hanya dapat dilakukan di Kantor Bank Kota Impian (ATM hanya untuk penarikan tunai).");
        return 1;
    }

    new amount = 0;
    if (!Econ_ParsePositiveInt(amountStr, amount))
    {
        Bank_SendResult(playerid, false, "deposit", "Nominal setor harus berupa angka bulat positif.");
        return 1;
    }
    if (amount > ECON_MAX_TX_AMOUNT)
    {
        Bank_SendResult(playerid, false, "deposit", "Nominal melebihi batas maksimum per transaksi ($50.000.000).");
        return 1;
    }
    if (amount > gPlayer[playerid][pCash])
    {
        Bank_SendResult(playerid, false, "deposit", "Uang tunai Anda tidak mencukupi.");
        return 1;
    }
    if (gPlayer[playerid][pBank] > (ECON_MAX_BALANCE - amount))
    {
        Bank_SendResult(playerid, false, "deposit", "Saldo bank akan melebihi batas maksimum ($1.000.000.000).");
        return 1;
    }

    new charId = gPlayer[playerid][pCharId];
    new userId = gPlayer[playerid][pUserId];
    new seq = gEconPlayer[playerid][epSessionSeq];
    new summary[128];
    format(summary, sizeof(summary), "Setor tunai ATM sebesar $%d", amount);

    gEconPlayer[playerid][epTxBusy] = true;
    gEconPlayer[playerid][epLastTxTick] = GetTickCount();

    new query[2048];
    mysql_format(gEconDbHandle, query, sizeof(query),
        "ROLLBACK;START TRANSACTION;" \
        "UPDATE characters SET cash = cash - %d, bank = bank + %d WHERE id = %d AND cash >= %d AND bank <= (%d - %d);" \
        "SET @ok = ROW_COUNT();" \
        "INSERT INTO bank_transactions (tx_type, wallet, owner_char_id, from_char_id, to_char_id, amount, fee, balance_after, counterparty_name, note) " \
        "SELECT 'deposit', 'bank', id, id, id, %d, 0, bank, 'ATM Setor Tunai', 'Setor tunai via ATM' FROM characters WHERE id = %d AND @ok = 1;" \
        "INSERT INTO audit_logs (category, action, actor_user_id, actor_char_id, target_user_id, target_char_id, summary) " \
        "SELECT 'economy', 'bank_deposit', NULLIF(%d, 0), id, NULL, NULL, '%e' FROM characters WHERE id = %d AND @ok = 1;" \
        "COMMIT;" \
        "SELECT @ok AS ok, cash, bank, payday_accrued FROM characters WHERE id = %d;",
        amount, amount, charId, amount, ECON_MAX_BALANCE, amount,
        amount, charId,
        userId, summary, charId,
        charId
    );
    mysql_tquery(gEconDbHandle, query, "OnEconDepositDone", "iii", playerid, seq, amount);
    return 1;
}

forward OnEconDepositDone(playerid, seq, amount);
public OnEconDepositDone(playerid, seq, amount)
{
    if (!Econ_AssertResultSet("OnEconDepositDone", ECON_RS_DEPOSIT))
    {
        Econ_IssueRollback(playerid, seq, ECON_ACT_DEPOSIT, "Setor tunai dibatalkan karena kesalahan database.");
        return 1;
    }

    new ok = 0, cash = 0, bank = 0, paydayAcc = 0;
    cache_get_value_name_int(0, "ok", ok);
    cache_get_value_name_int(0, "cash", cash);
    cache_get_value_name_int(0, "bank", bank);
    cache_get_value_name_int(0, "payday_accrued", paydayAcc);

    if (!IsPlayerConnected(playerid) || gEconPlayer[playerid][epSessionSeq] != seq)
    {
        return 1;
    }

    gEconPlayer[playerid][epTxBusy] = false;
    Econ_SyncPlayerMoney(playerid, cash, bank, paydayAcc);

    if (ok == 1)
    {
        new msg[128];
        format(msg, sizeof(msg), "Berhasil menyetor $%d ke rekening bank.", amount);
        Bank_SendResult(playerid, true, "deposit", msg);
        Hud_SendToast(playerid, "success", "Setor Tunai", msg, 3800);
        Bank_FetchHistory(playerid);
    }
    else
    {
        Bank_SendResult(playerid, false, "deposit", "Setor tunai gagal: saldo tunai tidak mencukupi atau bank penuh.");
    }
    return 1;
}

// =========================================================================
// 3. Withdraw (bank -> cash, ECON_RS_WITHDRAW = 8, SELECT di indeks 7)
// =========================================================================
forward OnCefBankWithdraw(playerid, browserid, const amountStr[]);
public OnCefBankWithdraw(playerid, browserid, const amountStr[])
{
    if (!Bank_ValidateAtmGate(playerid, browserid, "withdraw", true))
    {
        return 1;
    }

    new amount = 0;
    if (!Econ_ParsePositiveInt(amountStr, amount))
    {
        Bank_SendResult(playerid, false, "withdraw", "Nominal tarik harus berupa angka bulat positif.");
        return 1;
    }
    if (amount > ECON_MAX_TX_AMOUNT)
    {
        Bank_SendResult(playerid, false, "withdraw", "Nominal melebihi batas maksimum per transaksi ($50.000.000).");
        return 1;
    }
    if (amount > gPlayer[playerid][pBank])
    {
        Bank_SendResult(playerid, false, "withdraw", "Saldo bank Anda tidak mencukupi.");
        return 1;
    }
    if (gPlayer[playerid][pCash] > (ECON_MAX_BALANCE - amount))
    {
        Bank_SendResult(playerid, false, "withdraw", "Uang tunai akan melebihi batas maksimum ($1.000.000.000).");
        return 1;
    }

    new charId = gPlayer[playerid][pCharId];
    new userId = gPlayer[playerid][pUserId];
    new seq = gEconPlayer[playerid][epSessionSeq];
    new summary[128];
    format(summary, sizeof(summary), "Tarik tunai ATM sebesar $%d", amount);

    gEconPlayer[playerid][epTxBusy] = true;
    gEconPlayer[playerid][epLastTxTick] = GetTickCount();

    new query[2048];
    mysql_format(gEconDbHandle, query, sizeof(query),
        "ROLLBACK;START TRANSACTION;" \
        "UPDATE characters SET bank = bank - %d, cash = cash + %d WHERE id = %d AND bank >= %d AND cash <= (%d - %d);" \
        "SET @ok = ROW_COUNT();" \
        "INSERT INTO bank_transactions (tx_type, wallet, owner_char_id, from_char_id, to_char_id, amount, fee, balance_after, counterparty_name, note) " \
        "SELECT 'withdraw', 'bank', id, id, id, %d, 0, bank, 'ATM Tarik Tunai', 'Tarik tunai via ATM' FROM characters WHERE id = %d AND @ok = 1;" \
        "INSERT INTO audit_logs (category, action, actor_user_id, actor_char_id, target_user_id, target_char_id, summary) " \
        "SELECT 'economy', 'bank_withdraw', NULLIF(%d, 0), id, NULL, NULL, '%e' FROM characters WHERE id = %d AND @ok = 1;" \
        "COMMIT;" \
        "SELECT @ok AS ok, cash, bank, payday_accrued FROM characters WHERE id = %d;",
        amount, amount, charId, amount, ECON_MAX_BALANCE, amount,
        amount, charId,
        userId, summary, charId,
        charId
    );
    mysql_tquery(gEconDbHandle, query, "OnEconWithdrawDone", "iii", playerid, seq, amount);
    return 1;
}

forward OnEconWithdrawDone(playerid, seq, amount);
public OnEconWithdrawDone(playerid, seq, amount)
{
    if (!Econ_AssertResultSet("OnEconWithdrawDone", ECON_RS_WITHDRAW))
    {
        Econ_IssueRollback(playerid, seq, ECON_ACT_WITHDRAW, "Tarik tunai dibatalkan karena kesalahan database.");
        return 1;
    }

    new ok = 0, cash = 0, bank = 0, paydayAcc = 0;
    cache_get_value_name_int(0, "ok", ok);
    cache_get_value_name_int(0, "cash", cash);
    cache_get_value_name_int(0, "bank", bank);
    cache_get_value_name_int(0, "payday_accrued", paydayAcc);

    if (!IsPlayerConnected(playerid) || gEconPlayer[playerid][epSessionSeq] != seq)
    {
        return 1;
    }

    gEconPlayer[playerid][epTxBusy] = false;
    Econ_SyncPlayerMoney(playerid, cash, bank, paydayAcc);

    if (ok == 1)
    {
        new msg[128];
        format(msg, sizeof(msg), "Berhasil menarik $%d tunai dari rekening bank.", amount);
        Bank_SendResult(playerid, true, "withdraw", msg);
        Hud_SendToast(playerid, "success", "Tarik Tunai", msg, 3800);
        Bank_FetchHistory(playerid);
    }
    else
    {
        Bank_SendResult(playerid, false, "withdraw", "Tarik tunai gagal: saldo bank tidak mencukupi atau dompet penuh.");
    }
    return 1;
}

// =========================================================================
// 4. Transfer 2 Langkah (Lookup -> Token SHA-256 -> Confirm)
// =========================================================================
static stock Bank_EmitTransferPreviewError(playerid, const message[])
{
    if (gPlayer[playerid][pBankOpen])
    {
        CEF_EmitEvent(playerid, BROWSER_ID_BANK, "bank:transfer_preview",
            CEF_BOOL(false), CEF_STR(""), CEF_STR(""), CEF_STR(""),
            CEF_INT(0), CEF_INT(0), CEF_STR(""), CEF_INT(0), CEF_STR(message));
    }
}

forward OnCefBankTransferLookup(playerid, browserid, const targetAccount[], const amountStr[], const note[]);
public OnCefBankTransferLookup(playerid, browserid, const targetAccount[], const amountStr[], const note[])
{
    if (!Bank_ValidateAtmGate(playerid, browserid, "transfer_lookup", false))
    {
        return 1;
    }

    new now = GetTickCount();
    if (gEconPlayer[playerid][epLastLookupTick] != 0 && (now - gEconPlayer[playerid][epLastLookupTick]) < ECON_LOOKUP_COOLDOWN_MS)
    {
        Bank_EmitTransferPreviewError(playerid, "Tunggu sesaat sebelum mengecek rekening lagi.");
        return 1;
    }

    if (!Econ_IsValidAccountNumber(gEconPlayer[playerid][epBankAccount]))
    {
        Bank_EmitTransferPreviewError(playerid, "Rekening bank Anda sedang disiapkan. Coba sesaat lagi.");
        return 1;
    }
    if (!Econ_IsValidAccountNumber(targetAccount))
    {
        Bank_EmitTransferPreviewError(playerid, "Nomor rekening tujuan wajib tepat 8 digit angka.");
        return 1;
    }
    if (!strcmp(targetAccount, gEconPlayer[playerid][epBankAccount], false))
    {
        Bank_EmitTransferPreviewError(playerid, "Tidak dapat mentransfer ke rekening Anda sendiri.");
        return 1;
    }

    new amount = 0;
    if (!Econ_ParsePositiveInt(amountStr, amount))
    {
        Bank_EmitTransferPreviewError(playerid, "Nominal transfer harus berupa angka bulat positif.");
        return 1;
    }
    if (amount > ECON_MAX_TX_AMOUNT)
    {
        Bank_EmitTransferPreviewError(playerid, "Nominal melebihi batas maksimum transfer ($50.000.000).");
        return 1;
    }
    if (amount > gPlayer[playerid][pBank])
    {
        Bank_EmitTransferPreviewError(playerid, "Saldo bank Anda tidak mencukupi.");
        return 1;
    }

    new cleanNote[ECON_MAX_NOTE_LEN + 1];
    Econ_SanitizeText(note, cleanNote, sizeof(cleanNote));

    Econ_ClearTransferToken(playerid);
    gEconPlayer[playerid][epTxBusy] = true;
    gEconPlayer[playerid][epLastLookupTick] = now;

    new query[192];
    mysql_format(gDbHandle, query, sizeof(query),
        "SELECT id, user_id, name, bank_account FROM characters WHERE bank_account = '%e' LIMIT 1",
        targetAccount
    );
    mysql_tquery(gDbHandle, query, "OnEconTransferLookupDone", "iiis",
        playerid, gEconPlayer[playerid][epSessionSeq], amount, cleanNote);
    return 1;
}

forward OnEconTransferLookupDone(playerid, seq, amount, const cleanNote[]);
public OnEconTransferLookupDone(playerid, seq, amount, const cleanNote[])
{
    if (!IsPlayerConnected(playerid) || gEconPlayer[playerid][epSessionSeq] != seq)
    {
        return 1;
    }
    gEconPlayer[playerid][epTxBusy] = false;

    if (!gPlayer[playerid][pBankOpen] || !Atm_IsPlayerNearBankOrAtm(playerid))
    {
        Bank_Close(playerid);
        return 1;
    }
    if (cache_num_rows() == 0)
    {
        Bank_EmitTransferPreviewError(playerid, "Nomor rekening tujuan tidak ditemukan.");
        return 1;
    }

    new targetCharId = 0, targetUserId = 0;
    new targetName[MAX_PLAYER_NAME + 1], targetAcc[17];
    cache_get_value_name_int(0, "id", targetCharId);
    cache_get_value_name_int(0, "user_id", targetUserId);
    cache_get_value_name(0, "name", targetName, sizeof(targetName));
    cache_get_value_name(0, "bank_account", targetAcc, sizeof(targetAcc));

    if (targetCharId <= 0 || targetCharId == gPlayer[playerid][pCharId])
    {
        Bank_EmitTransferPreviewError(playerid, "Rekening tujuan tidak valid.");
        return 1;
    }

    new token[65];
    Econ_GenerateTransferToken(playerid, targetCharId, token, sizeof(token));

    // Simpan seluruh payload otoritatif terikat pada token di sisi server
    gEconPlayer[playerid][epTransferTokenActive] = true;
    format(gEconPlayer[playerid][epTransferToken], 65, "%s", token);
    gEconPlayer[playerid][epTransferTokenCreatedMs] = GetTickCount();
    gEconPlayer[playerid][epTransferTargetCharId] = targetCharId;
    gEconPlayer[playerid][epTransferTargetUserId] = targetUserId;
    format(gEconPlayer[playerid][epTransferTargetAccount], 17, "%s", targetAcc);
    format(gEconPlayer[playerid][epTransferTargetName], MAX_PLAYER_NAME + 1, "%s", targetName);
    gEconPlayer[playerid][epTransferAmount] = amount;
    format(gEconPlayer[playerid][epTransferNote], ECON_MAX_NOTE_LEN + 1, "%s", cleanNote);

    // Format tampilan nama RP (ganti '_' dengan spasi hanya untuk pratinjau UI)
    new displayTarget[MAX_PLAYER_NAME + 1];
    format(displayTarget, sizeof(displayTarget), "%s", targetName);
    for (new i = 0; displayTarget[i] != '\0'; i++)
    {
        if (displayTarget[i] == '_') displayTarget[i] = ' ';
    }

    CEF_EmitEvent(playerid, BROWSER_ID_BANK, "bank:transfer_preview",
        CEF_BOOL(true),
        CEF_STR(token),
        CEF_STR(targetAcc),
        CEF_STR(displayTarget),
        CEF_INT(amount),
        CEF_INT(0),
        CEF_STR(cleanNote),
        CEF_INT(ECON_TRANSFER_TOKEN_TTL_MS / 1000),
        CEF_STR("Periksa data penerima sebelum mengonfirmasi transfer.")
    );
    return 1;
}

forward OnCefBankTransferConfirm(playerid, browserid, const token[], const targetAccount[], const amountStr[]);
public OnCefBankTransferConfirm(playerid, browserid, const token[], const targetAccount[], const amountStr[])
{
    if (!Bank_ValidateAtmGate(playerid, browserid, "transfer", true))
    {
        return 1;
    }
    if (!gEconPlayer[playerid][epTransferTokenActive] || token[0] == '\0')
    {
        Bank_SendResult(playerid, false, "transfer", "Sesi konfirmasi transfer tidak ditemukan. Ulangi pengecekan rekening.");
        return 1;
    }

    new now = GetTickCount();
    if ((now - gEconPlayer[playerid][epTransferTokenCreatedMs]) > ECON_TRANSFER_TOKEN_TTL_MS)
    {
        Econ_ClearTransferToken(playerid);
        Bank_SendResult(playerid, false, "transfer", "Token konfirmasi kedaluwarsa (>30 detik). Silakan cek penerima ulang.");
        return 1;
    }

    // Argumen klien HANYA dicocokkan terhadap nilai tersimpan di token server
    new clientAmount = 0;
    if (strcmp(token, gEconPlayer[playerid][epTransferToken], false) != 0
        || strcmp(targetAccount, gEconPlayer[playerid][epTransferTargetAccount], false) != 0
        || !Econ_ParsePositiveInt(amountStr, clientAmount)
        || clientAmount != gEconPlayer[playerid][epTransferAmount])
    {
        Econ_ClearTransferToken(playerid);
        Bank_SendResult(playerid, false, "transfer", "Data konfirmasi tidak cocok dengan token server. Transfer dibatalkan.");
        return 1;
    }

    // Salin seluruh payload otoritatif dari token server, lalu HANGUSKAN token seketika (sekali pakai!)
    new targetCharId = gEconPlayer[playerid][epTransferTargetCharId];
    new targetUserId = gEconPlayer[playerid][epTransferTargetUserId];
    new amount = gEconPlayer[playerid][epTransferAmount];
    new targetAcc[17], targetName[MAX_PLAYER_NAME + 1], note[ECON_MAX_NOTE_LEN + 1];
    format(targetAcc, sizeof(targetAcc), "%s", gEconPlayer[playerid][epTransferTargetAccount]);
    format(targetName, sizeof(targetName), "%s", gEconPlayer[playerid][epTransferTargetName]);
    format(note, sizeof(note), "%s", gEconPlayer[playerid][epTransferNote]);
    Econ_ClearTransferToken(playerid);

    if (targetCharId <= 0 || targetCharId == gPlayer[playerid][pCharId] || amount < ECON_MIN_TX_AMOUNT || amount > ECON_MAX_TX_AMOUNT)
    {
        Bank_SendResult(playerid, false, "transfer", "Parameter transfer tidak valid.");
        return 1;
    }
    if (amount > gPlayer[playerid][pBank])
    {
        Bank_SendResult(playerid, false, "transfer", "Saldo bank Anda tidak mencukupi.");
        return 1;
    }

    new senderCharId = gPlayer[playerid][pCharId];
    new senderUserId = gPlayer[playerid][pUserId];
    new seq = gEconPlayer[playerid][epSessionSeq];
    new senderRpName[MAX_PLAYER_NAME + 1], targetRpName[MAX_PLAYER_NAME + 1], summary[180];
    Player_GetRpName(playerid, senderRpName, sizeof(senderRpName));
    format(targetRpName, sizeof(targetRpName), "%s", targetName);
    for (new i = 0; targetRpName[i] != '\0'; i++)
    {
        if (targetRpName[i] == '_') targetRpName[i] = ' ';
    }
    format(summary, sizeof(summary), "Transfer $%d ke %s (rek %s): %s", amount, targetRpName, targetAcc, note);

    gEconPlayer[playerid][epTxBusy] = true;
    gEconPlayer[playerid][epLastTxTick] = now;

    // ECON_RS_TRANSFER = 12 (SELECT final di indeks 11); 100% dari payload token server
    static query[2560], part2[1536];
    query[0] = '\0';
    part2[0] = '\0';
    mysql_format(gEconDbHandle, query, sizeof(query),
        "ROLLBACK;START TRANSACTION;" \
        "SELECT id FROM characters WHERE id IN (%d, %d) ORDER BY id ASC FOR UPDATE;" \
        "SET @can_recv = (SELECT COUNT(*) FROM characters WHERE id = %d AND bank <= (%d - %d));" \
        "UPDATE characters SET bank = bank - %d WHERE id = %d AND bank >= %d AND @can_recv = 1;" \
        "SET @ok = ROW_COUNT();" \
        "UPDATE characters SET bank = bank + %d WHERE id = %d AND @ok = 1;",
        senderCharId, targetCharId,
        targetCharId, ECON_MAX_BALANCE, amount,
        amount, senderCharId, amount,
        amount, targetCharId
    );
    mysql_format(gEconDbHandle, part2, sizeof(part2),
        "INSERT INTO bank_transactions (tx_type, wallet, owner_char_id, from_char_id, to_char_id, amount, fee, balance_after, counterparty_name, note) " \
        "SELECT 'transfer_out', 'bank', %d, %d, %d, %d, 0, bank, '%e', '%e' FROM characters WHERE id = %d AND @ok = 1;" \
        "INSERT INTO bank_transactions (tx_type, wallet, owner_char_id, from_char_id, to_char_id, amount, fee, balance_after, counterparty_name, note) " \
        "SELECT 'transfer_in', 'bank', %d, %d, %d, %d, 0, bank, '%e', '%e' FROM characters WHERE id = %d AND @ok = 1;" \
        "INSERT INTO audit_logs (category, action, actor_user_id, actor_char_id, target_user_id, target_char_id, summary) " \
        "SELECT 'economy', 'bank_transfer', NULLIF(%d, 0), %d, NULLIF(%d, 0), NULLIF(%d, 0), '%e' FROM characters WHERE id = %d AND @ok = 1;" \
        "COMMIT;" \
        "SELECT @ok AS ok, " \
        "(SELECT cash FROM characters WHERE id = %d) AS sender_cash, " \
        "(SELECT bank FROM characters WHERE id = %d) AS sender_bank, " \
        "(SELECT cash FROM characters WHERE id = %d) AS target_cash, " \
        "(SELECT bank FROM characters WHERE id = %d) AS target_bank;",
        senderCharId, senderCharId, targetCharId, amount, targetRpName, note, senderCharId,
        targetCharId, senderCharId, targetCharId, amount, senderRpName, note, targetCharId,
        senderUserId, senderCharId, targetUserId, targetCharId, summary, senderCharId,
        senderCharId, senderCharId, targetCharId, targetCharId
    );
    strcat(query, part2, sizeof(query));

    mysql_tquery(gEconDbHandle, query, "OnEconTransferDone", "iiiiiss",
        playerid, seq, senderCharId, targetCharId, amount, senderRpName, targetRpName);
    return 1;
}

forward OnEconTransferDone(senderId, seq, senderCharId, targetCharId, amount, const senderRpName[], const targetRpName[]);
public OnEconTransferDone(senderId, seq, senderCharId, targetCharId, amount, const senderRpName[], const targetRpName[])
{
    if (!Econ_AssertResultSet("OnEconTransferDone", ECON_RS_TRANSFER))
    {
        Econ_IssueRollback(senderId, seq, ECON_ACT_TRANSFER, "Transfer dibatalkan karena kesalahan database.");
        return 1;
    }

    new ok = 0, senderCash = 0, senderBank = 0, targetCash = 0, targetBank = 0;
    cache_get_value_name_int(0, "ok", ok);
    cache_get_value_name_int(0, "sender_cash", senderCash);
    cache_get_value_name_int(0, "sender_bank", senderBank);
    cache_get_value_name_int(0, "target_cash", targetCash);
    cache_get_value_name_int(0, "target_bank", targetBank);

    if (IsPlayerConnected(senderId) && gEconPlayer[senderId][epSessionSeq] == seq)
    {
        gEconPlayer[senderId][epTxBusy] = false;
    }

    new liveSender = Econ_FindOnlineByCharId(senderCharId);
    if (liveSender != INVALID_PLAYER_ID)
    {
        gEconPlayer[liveSender][epTxBusy] = false;
        Econ_SyncPlayerMoney(liveSender, senderCash, senderBank);
    }

    if (ok == 1)
    {
        if (liveSender != INVALID_PLAYER_ID)
        {
            new sMsg[144];
            format(sMsg, sizeof(sMsg), "Transfer $%d ke %s berhasil dikirim.", amount, targetRpName);
            Bank_SendResult(liveSender, true, "transfer", sMsg);
            Hud_SendToast(liveSender, "success", "Transfer Berhasil", sMsg, 4200);
            Bank_FetchHistory(liveSender);
        }

        // Jika penerima online, segera sinkronkan saldo tunai & bank dari SELECT pasca-commit + toast
        new liveTarget = Econ_FindOnlineByCharId(targetCharId);
        if (liveTarget != INVALID_PLAYER_ID)
        {
            Econ_SyncPlayerMoney(liveTarget, targetCash, targetBank);
            new tMsg[144];
            format(tMsg, sizeof(tMsg), "Anda menerima transfer $%d dari %s.", amount, senderRpName);
            Hud_SendToast(liveTarget, "gold", "Transfer Masuk", tMsg, 5000);
            if (gPlayer[liveTarget][pBankOpen])
            {
                Bank_FetchHistory(liveTarget);
            }
        }
    }
    else if (liveSender != INVALID_PLAYER_ID)
    {
        Bank_SendResult(liveSender, false, "transfer", "Transfer gagal: saldo tidak mencukupi atau rekening tujuan penuh.");
    }
    return 1;
}

forward OnCefBankTransferCancel(playerid, browserid);
public OnCefBankTransferCancel(playerid, browserid)
{
    if (browserid != BROWSER_ID_BANK || !gPlayer[playerid][pBankOpen])
    {
        return 1;
    }
    Econ_ClearTransferToken(playerid);
    Bank_SendResult(playerid, true, "transfer_cancel", "Konfirmasi transfer dibatalkan.");
    return 1;
}

// =========================================================================
// 5. Klaim Payday & Tutup Bank
// =========================================================================
forward OnCefBankClaimPayday(playerid, browserid);
public OnCefBankClaimPayday(playerid, browserid)
{
    if (!Bank_ValidateAtmGate(playerid, browserid, "payday", false))
    {
        return 1;
    }
    Bank_SendResult(playerid, false, "payday", "Klaim Payday hanya dapat dilakukan di Loket Payday Balai Kota (/payday).");
    return 1;
}

forward OnCefBankClose(playerid, browserid);
public OnCefBankClose(playerid, browserid)
{
    if (browserid != BROWSER_ID_BANK)
    {
        return 1;
    }
    Bank_Close(playerid);
    return 1;
}
