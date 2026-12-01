#if defined _SRC_ECONOMY_BILLING_SYSTEM_INC
    #endinput
#endif
#define _SRC_ECONOMY_BILLING_SYSTEM_INC

// Sistem Billing Finance Tablet (BROWSER_ID_BILLING = 1019)
// Invarian: 0 %s SQL (wajib %e), 0 mysql_query sinkron, 0 DELETE FROM, pembayaran WAJIB lewat Econ_Charge.

forward OnCefBillingUiReady(playerid, browserid);
forward OnCefBillingClose(playerid, browserid);
forward OnCefBillingPay(playerid, browserid, billId);
forward OnCefBillingCancel(playerid, browserid, billId);
forward OnBillingLoaded(playerid, charId);
forward OnBillingPayLookup(playerid, charId, billId);
forward OnBillingChargeDone(charId, playerid, ok, billId);

public Billing_OpenUi(playerid)
{
    if (!gPlayer[playerid][pLoggedIn] || !gPlayer[playerid][pCefReady] || gPlayer[playerid][pKnockedDown]) return 0;
    Lifestyle_CloseCompetingModals(playerid, BROWSER_ID_BILLING);
    if (gPlayer[playerid][pBillingOpen])
    {
        Billing_FetchAll(playerid);
        return 1;
    }
    return CefBridge_OpenBilling(playerid);
}

stock Billing_FetchAll(playerid)
{
    if (!IsPlayerConnected(playerid) || !gPlayer[playerid][pBillingOpen] || gPlayer[playerid][pCharId] <= 0) return;
    if (gDbHandle == MYSQL_INVALID_HANDLE) return;

    new q[320];
    mysql_format(gDbHandle, q, sizeof(q),
        "SELECT id, sender_name, society, amount, pay_method, status, reason, " \
        "DATE_FORMAT(created_at, '%%d %%b %%Y, %%H:%%i') AS dt " \
        "FROM player_bills WHERE recipient_char_id = %d ORDER BY id DESC LIMIT 40",
        gPlayer[playerid][pCharId]);
    mysql_tquery(gDbHandle, q, "OnBillingLoaded", "ii", playerid, gPlayer[playerid][pCharId]);
}

public OnBillingLoaded(playerid, charId)
{
    if (!IsPlayerConnected(playerid) || !gPlayer[playerid][pBillingOpen] || gPlayer[playerid][pCharId] != charId) return 1;

    new charName[MAX_PLAYER_NAME + 1], escName[64], tag[32], escTag[48];
    Player_GetRpName(playerid, charName, sizeof(charName));
    Lifestyle_EscapeJson(charName, escName, sizeof(escName));
    new fid = gPlayer[playerid][pFactionId];
    if (fid >= 1 && fid <= FACTION_MAX_ID && gFactions[fid][fdActive]) format(tag, sizeof(tag), "%s", gFactions[fid][fdTag]);
    else format(tag, sizeof(tag), "WARGA");
    Lifestyle_EscapeJson(tag, escTag, sizeof(escTag));

    new json[4096];
    format(json, sizeof(json), "{\"playerName\":\"%s\",\"accountTag\":\"%s\",\"bills\":[", escName, escTag);
    new rows = cache_num_rows();
    for (new r = 0; r < rows; r++)
    {
        new id, amount, sender[65], society[49], payMethod[16], status[16], reason[161], dt[32];
        cache_get_value_name_int(r, "id", id);
        cache_get_value_name_int(r, "amount", amount);
        cache_get_value_name(r, "sender_name", sender, sizeof(sender));
        cache_get_value_name(r, "society", society, sizeof(society));
        cache_get_value_name(r, "pay_method", payMethod, sizeof(payMethod));
        cache_get_value_name(r, "status", status, sizeof(status));
        cache_get_value_name(r, "reason", reason, sizeof(reason));
        cache_get_value_name(r, "dt", dt, sizeof(dt));

        new escSender[96], escSoc[64], escReason[200], escDt[48];
        Lifestyle_EscapeJson(sender, escSender, sizeof(escSender));
        Lifestyle_EscapeJson(society, escSoc, sizeof(escSoc));
        Lifestyle_EscapeJson(reason, escReason, sizeof(escReason));
        Lifestyle_EscapeJson(dt, escDt, sizeof(escDt));

        new entry[512];
        format(entry, sizeof(entry),
            "%s{\"id\":%d,\"sender\":\"%s\",\"society\":\"%s\",\"amount\":%d,\"payMethod\":\"%s\",\"status\":\"%s\",\"date\":\"%s\",\"reason\":\"%s\"}",
            (r > 0) ? "," : "", id, escSender, escSoc, amount, payMethod, status, escDt, escReason);
        if (strlen(json) + strlen(entry) + 4 >= sizeof(json)) break;
        strcat(json, entry, sizeof(json));
    }
    strcat(json, "]}", sizeof(json));
    CEF_EmitEvent(playerid, BROWSER_ID_BILLING, "billing:state", CEF_STR(json));
    return 1;
}

public OnCefBillingUiReady(playerid, browserid)
{
    if (browserid != BROWSER_ID_BILLING || !gPlayer[playerid][pLoggedIn] || !gPlayer[playerid][pBillingOpen]) return 1;
    Billing_FetchAll(playerid);
    return 1;
}

public OnCefBillingClose(playerid, browserid)
{
    if (browserid != BROWSER_ID_BILLING) return 1;
    CefBridge_CloseBilling(playerid);
    return 1;
}

public OnCefBillingPay(playerid, browserid, billId)
{
    if (browserid != BROWSER_ID_BILLING || !gPlayer[playerid][pLoggedIn] || !gPlayer[playerid][pBillingOpen] || billId <= 0) return 1;
    if (gDbHandle == MYSQL_INVALID_HANDLE) return 1;

    new q[256];
    mysql_format(gDbHandle, q, sizeof(q),
        "SELECT amount, pay_method, society, reason FROM player_bills " \
        "WHERE id = %d AND recipient_char_id = %d AND status = 'unpaid' LIMIT 1",
        billId, gPlayer[playerid][pCharId]);
    mysql_tquery(gDbHandle, q, "OnBillingPayLookup", "iii", playerid, gPlayer[playerid][pCharId], billId);
    return 1;
}

public OnBillingPayLookup(playerid, charId, billId)
{
    if (!IsPlayerConnected(playerid) || gPlayer[playerid][pCharId] != charId) return 1;
    if (cache_num_rows() <= 0)
    {
        Hud_Notify(playerid, "warning", "Billing", "Tagihan tidak ditemukan atau sudah dibayar.", 3200);
        return 1;
    }

    new amount, payMethod[16], society[49], reason[161];
    cache_get_value_name_int(0, "amount", amount);
    cache_get_value_name(0, "pay_method", payMethod, sizeof(payMethod));
    cache_get_value_name(0, "society", society, sizeof(society));
    cache_get_value_name(0, "reason", reason, sizeof(reason));

    new E_ECON_WALLET:wallet = (!strcmp(payMethod, "Cash", true)) ? ECON_WALLET_CASH : ECON_WALLET_BANK;
    if (wallet == ECON_WALLET_BANK && gPlayer[playerid][pBank] < amount)
    {
        Hud_Notify(playerid, "error", "Billing", "Saldo Bank tidak mencukupi untuk membayar tagihan ini.", 3800);
        return 1;
    }
    if (wallet == ECON_WALLET_CASH && gPlayer[playerid][pCash] < amount)
    {
        Hud_Notify(playerid, "error", "Billing", "Uang Tunai tidak mencukupi untuk membayar tagihan ini.", 3800);
        return 1;
    }

    Econ_Charge(playerid, wallet, amount, "billing_pay", society, reason[0] ? reason : "Pembayaran Tagihan", "OnBillingChargeDone", billId);
    return 1;
}

public OnBillingChargeDone(charId, playerid, ok, billId)
{
    if (!IsPlayerConnected(playerid) || gPlayer[playerid][pCharId] != charId) return 1;
    if (!ok)
    {
        Hud_Notify(playerid, "error", "Billing", "Pembayaran tagihan gagal diproses. Pastikan saldo mencukupi.", 3800);
        return 1;
    }

    new q[192];
    mysql_format(gDbHandle, q, sizeof(q),
        "UPDATE player_bills SET status = 'paid', paid_at = NOW() WHERE id = %d AND recipient_char_id = %d",
        billId, charId);
    mysql_tquery(gDbHandle, q);

    Hud_SendToast(playerid, "success", "Billing", "Tagihan berhasil dibayar lunas.", 3200);
    if (gPlayer[playerid][pBillingOpen]) Billing_FetchAll(playerid);
    return 1;
}

public OnCefBillingCancel(playerid, browserid, billId)
{
    if (browserid != BROWSER_ID_BILLING || !gPlayer[playerid][pLoggedIn] || billId <= 0 || gDbHandle == MYSQL_INVALID_HANDLE) return 1;
    new q[192];
    mysql_format(gDbHandle, q, sizeof(q),
        "UPDATE player_bills SET status = 'canceled' WHERE id = %d AND recipient_char_id = %d AND status = 'unpaid'",
        billId, gPlayer[playerid][pCharId]);
    mysql_tquery(gDbHandle, q);
    Hud_SendToast(playerid, "info", "Billing", "Tagihan dibatalkan.", 2800);
    Billing_FetchAll(playerid);
    return 1;
}

CMD:billing(playerid, const params[])
{
    #pragma unused params
    Billing_OpenUi(playerid);
    return 1;
}
alias:billing("tagihan")

CMD:bill(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pKnockedDown]) return 1;
    new targetid, amount, reason[128];
    if (sscanf(params, "uds[128]", targetid, amount, reason))
    {
        Hud_Notify(playerid, "info", "Billing", "Penggunaan: /bill [id/nama] [nominal] [alasan]", 3800);
        return 1;
    }
    if (targetid == INVALID_PLAYER_ID || !IsPlayerConnected(targetid) || !gPlayer[targetid][pLoggedIn] || targetid == playerid)
    {
        Hud_Notify(playerid, "error", "Billing", "Target pemain tidak valid atau belum masuk kota.", 3500);
        return 1;
    }
    if (amount < 1 || amount > 500000)
    {
        Hud_Notify(playerid, "error", "Billing", "Nominal tagihan harus antara $1 sampai $500,000.", 3500);
        return 1;
    }

    new sName[MAX_PLAYER_NAME + 1], tName[MAX_PLAYER_NAME + 1], society[48];
    Player_GetRpName(playerid, sName, sizeof(sName));
    Player_GetRpName(targetid, tName, sizeof(tName));
    new fid = gPlayer[playerid][pFactionId];
    if (fid >= 1 && fid <= FACTION_MAX_ID && gFactions[fid][fdActive]) format(society, sizeof(society), "%s", gFactions[fid][fdTag]);
    else format(society, sizeof(society), "Warga");

    new q[512];
    mysql_format(gDbHandle, q, sizeof(q),
        "INSERT INTO player_bills (recipient_char_id, sender_char_id, sender_name, society, amount, pay_method, status, reason) " \
        "VALUES (%d, %d, '%e', '%e', %d, 'Bank', 'unpaid', '%e')",
        gPlayer[targetid][pCharId], gPlayer[playerid][pCharId], sName, society, amount, reason);
    mysql_tquery(gDbHandle, q);

    new msg[160];
    format(msg, sizeof(msg), "Tagihan $%d berhasil dikirim ke %s (%s).", amount, tName, reason);
    Hud_SendToast(playerid, "success", "Billing", msg, 3600);
    format(msg, sizeof(msg), "Anda menerima tagihan $%d dari %s (%s). Buka F1 -> Billing untuk membayar.", amount, sName, society);
    Hud_Notify(targetid, "warning", "Tagihan Masuk", msg, 4800);
    if (gPlayer[targetid][pBillingOpen]) Billing_FetchAll(targetid);
    return 1;
}
