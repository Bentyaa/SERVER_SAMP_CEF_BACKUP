#if defined _SRC_ADMIN_REPORTS_INC
    #endinput
#endif
#define _SRC_ADMIN_REPORTS_INC

// Sistem Tiket Report & Ask Persisten + Panel Komunikasi 2 Arah (Irisan 5 + Revisi Poin #1 & #6):
//   - Panel khusus player (`BROWSER_ID_TICKET = 1009`): /report, /ask, /tiket (/myticket)
//   - Chat langsung 2 arah Player <-> Admin tersimpan di `admin_report_messages` (0 DELETE, trigger DB)
//   - Hanya Admin yang dapat menutup sesi (`resolve`/`dismiss`); auto-close 10 menit (600 dtk jam DB)
//     bila belum ada admin yang mengambil (`status = 'open'`)
//   - Filter Tab `Tiket` di `/tx`: jenis (`all`/`report`/`ask`) x status (`open`/`claimed`/`active`/`closed`/`all`)
//   - Nol %s di mysql_format, nol mysql_query sinkron, nol gettime() Pawn, nol DELETE.

#define ADMIN_REPORTS_PAGE_SIZE 15

forward OnPlayerReportCountChecked(playerid, seq, kindCode, targetCharId, const targetName[], const message[]);
forward OnPlayerReportInserted(playerid, seq, kindCode, const targetName[], const message[]);
forward OnTicketStateLoaded(playerid, seq);
forward OnTicketMessagesLoaded(playerid, seq, ticketId, const metaJson[]);
forward OnTicketPlayerMsgChecked(playerid, seq, const message[]);
forward OnTicketPlayerMsgInserted(playerid, seq, ticketId, handledByUserId, const message[]);
forward OnAdminReportMsgsLoaded(adminid, seq, ticketId);
forward OnAdminReportSendMsgChecked(adminid, seq, ticketId, const message[]);
forward OnAdminReportsTimeoutList();
forward OnAdminReportsChatLoaded(playerid, seq, kindCode);
forward OnAdminReportReplyDone(adminid, seq, ticketId, kindCode, const replyText[], bool:fromPanel);
forward OnAdminReportNotifyLoaded(adminid, ticketId, kindCode, const replyText[]);
forward OnAdminReportsCleared(adminid, seq, kindCode, const reason[], bool:fromPanel);
forward OnAdminPanelReportsLoaded(playerid, seq, page);
forward OnAdminReportGotoLoaded(adminid, seq, ticketId);
forward OnCefTicketReady(playerid, browserid);
forward OnCefTicketCreate(playerid, browserid, const kind[], const targetStr[], const rawMsg[]);
forward OnCefTicketSendMsg(playerid, browserid, const rawMsg[]);
forward OnCefTicketClose(playerid, browserid);

static stock AdminReports_FindOnlineByCharId(charId)
{
    if (charId <= 0) return INVALID_PLAYER_ID;
    for (new idx = 0; idx < gConnectedCount; idx++)
    {
        new i = gConnectedPlayers[idx];
        if (IsPlayerConnected(i) && gPlayer[i][pLoggedIn] && gPlayer[i][pCharId] == charId)
        {
            return i;
        }
    }
    return INVALID_PLAYER_ID;
}

static stock AdminReports_FindOnlineByUserId(userId)
{
    if (userId <= 0) return INVALID_PLAYER_ID;
    for (new idx = 0; idx < gConnectedCount; idx++)
    {
        new i = gConnectedPlayers[idx];
        if (IsPlayerConnected(i) && gPlayer[i][pLoggedIn] && gPlayer[i][pUserId] == userId)
        {
            return i;
        }
    }
    return INVALID_PLAYER_ID;
}

static stock AdminReports_NotifyStaffAlert(const tone[], const title[], const message[])
{
    for (new idx = 0; idx < gConnectedCount; idx++)
    {
        new i = gConnectedPlayers[idx];
        if (IsPlayerConnected(i) && gPlayer[i][pLoggedIn] && Admin_HasActionPerm(i, ACT_REPORTS_HANDLE))
        {
            Hud_Notify(i, tone, title, message, 5500);
        }
    }
}

static stock bool:AdminReports_CheckCooldown(playerid)
{
    new now = GetTickCount();
    if (gAdminState[playerid][asLastReportTick] != 0
        && (now - gAdminState[playerid][asLastReportTick]) >= 0
        && (now - gAdminState[playerid][asLastReportTick]) < ADMIN_REPORT_COOLDOWN_MS)
    {
        new rem = ((ADMIN_REPORT_COOLDOWN_MS - (now - gAdminState[playerid][asLastReportTick])) + 999) / 1000;
        new msg[128];
        format(msg, sizeof(msg), "Tunggu %d detik sebelum membuat tiket baru.", rem);
        Hud_Notify(playerid, "warning", "Batas Laju Tiket", msg, 3800);
        if (gPlayer[playerid][pTicketOpen])
        {
            CEF_EmitEvent(playerid, BROWSER_ID_TICKET, "ticket:feedback", CEF_BOOL(false), CEF_STR(msg));
        }
        return false;
    }
    return true;
}

// =========================================================================
// 1. Panel Tiket Khusus Player (`BROWSER_ID_TICKET = 1009`)
// =========================================================================
stock TicketPanel_Open(playerid, const defaultKind[] = "report")
{
    if (!gPlayer[playerid][pCefReady] || !gPlayer[playerid][pLoggedIn])
    {
        Hud_Notify(playerid, "error", "Panel Tiket", "Anda harus masuk ke karakter dan CEF siap terlebih dahulu.", 4000);
        return 0;
    }
    if (gPlayer[playerid][pKnockedDown])
    {
        Hud_Notify(playerid, "error", "Panel Tiket", "Tidak dapat membuka Panel Tiket saat sedang pingsan.", 4000);
        return 0;
    }

    format(gAdminState[playerid][asTicketDefaultKind], 8, "%s", (!strcmp(defaultKind, "ask", true)) ? "ask" : "report");

    if (gPlayer[playerid][pTicketOpen])
    {
        TicketPanel_SyncPlayer(playerid);
        return 1;
    }

    // Tutup modal lain yang bersaing fokus kursor
    if (gPlayer[playerid][pAdminPanelOpen]) AdminPanel_ForceClose(playerid, "Membuka Panel Tiket.");
    if (gPlayer[playerid][pBankOpen]) Bank_Close(playerid);
    if (gPlayer[playerid][pShopOpen]) Shop_Close(playerid);
    if (gPlayer[playerid][pInvOpen])
    {
        Storage_CloseForPlayer(playerid);
        CefBridge_CloseInventory(playerid);
    }
    if (gPlayer[playerid][pCreditsOpen]) CefBridge_CloseCredits(playerid);

    return CefBridge_OpenTicket(playerid);
}

stock TicketPanel_SyncPlayer(playerid)
{
    if (!IsPlayerConnected(playerid) || !gPlayer[playerid][pLoggedIn] || !gPlayer[playerid][pTicketOpen])
    {
        return 0;
    }
    if (!Db_IsConnected())
    {
        CEF_EmitEvent(playerid, BROWSER_ID_TICKET, "ticket:state",
            CEF_STR("{\"active\":null,\"defaultKind\":\"report\",\"timeoutTotalSec\":600,\"messages\":[]}"));
        return 1;
    }

    new query[512];
    mysql_format(gDbHandle, query, sizeof(query),
        "SELECT id, kind, reporter_name, COALESCE(target_name, '') AS target_name, message, status, " \
        "COALESCE(handled_by_name, '') AS handled_by_name, COALESCE(resolution_note, '') AS resolution_note, " \
        "DATE_FORMAT(created_at, '%%d/%%m %%H:%%i') AS ts, " \
        "GREATEST(0, %d - TIMESTAMPDIFF(SECOND, created_at, NOW())) AS timeout_rem_sec " \
        "FROM admin_reports WHERE reporter_user_id = %d AND status IN ('open', 'claimed') " \
        "ORDER BY id DESC LIMIT 1",
        ADMIN_REPORT_TIMEOUT_SEC, gPlayer[playerid][pUserId]);
    mysql_tquery(gDbHandle, query, "OnTicketStateLoaded", "ii", playerid, gAdminState[playerid][asSessionSeq]);
    return 1;
}

public OnTicketStateLoaded(playerid, seq)
{
    if (!IsPlayerConnected(playerid) || gAdminState[playerid][asSessionSeq] != seq || !gPlayer[playerid][pTicketOpen])
    {
        return 1;
    }

    new defKind[8];
    if (gAdminState[playerid][asTicketDefaultKind][0] != '\0')
    {
        format(defKind, sizeof(defKind), "%s", gAdminState[playerid][asTicketDefaultKind]);
    }
    else
    {
        format(defKind, sizeof(defKind), "report");
    }

    if (cache_num_rows() <= 0)
    {
        gAdminState[playerid][asTicketActiveId] = 0;
        new emptyJson[192];
        format(emptyJson, sizeof(emptyJson),
            "{\"active\":null,\"defaultKind\":\"%s\",\"timeoutTotalSec\":%d,\"messages\":[]}",
            defKind, ADMIN_REPORT_TIMEOUT_SEC);
        CEF_EmitEvent(playerid, BROWSER_ID_TICKET, "ticket:state", CEF_STR(emptyJson));
        return 1;
    }

    new id = 0, remSec = 0;
    new kindStr[12], repName[32], targName[32], msgText[224], st[16], handler[32], ts[24];
    new escRep[64], escTarg[64], escMsg[320], escHandler[64];

    cache_get_value_name_int(0, "id", id);
    cache_get_value_name(0, "kind", kindStr, sizeof(kindStr));
    cache_get_value_name(0, "reporter_name", repName, sizeof(repName));
    cache_get_value_name(0, "target_name", targName, sizeof(targName));
    cache_get_value_name(0, "message", msgText, sizeof(msgText));
    cache_get_value_name(0, "status", st, sizeof(st));
    cache_get_value_name(0, "handled_by_name", handler, sizeof(handler));
    cache_get_value_name(0, "ts", ts, sizeof(ts));
    cache_get_value_name_int(0, "timeout_rem_sec", remSec);

    gAdminState[playerid][asTicketActiveId] = id;

    Admin_JsonEscape(repName, escRep, sizeof(escRep));
    Admin_JsonEscape(targName, escTarg, sizeof(escTarg));
    Admin_JsonEscape(msgText, escMsg, sizeof(escMsg));
    Admin_JsonEscape(handler, escHandler, sizeof(escHandler));

    new metaJson[1024];
    format(metaJson, sizeof(metaJson),
        "{\"id\":%d,\"kind\":\"%s\",\"reporterName\":\"%s\",\"targetName\":\"%s\"," \
        "\"message\":\"%s\",\"status\":\"%s\",\"handledBy\":\"%s\",\"ts\":\"%s\",\"timeoutRemSec\":%d}",
        id, kindStr, escRep, escTarg, escMsg, st, escHandler, ts, remSec);

    new q[384];
    mysql_format(gDbHandle, q, sizeof(q),
        "SELECT id, sender_name, sender_is_admin, message, DATE_FORMAT(created_at, '%%H:%%i') AS ts " \
        "FROM admin_report_messages WHERE report_id = %d ORDER BY id ASC LIMIT 60", id);
    mysql_tquery(gDbHandle, q, "OnTicketMessagesLoaded", "iiis", playerid, seq, id, metaJson);
    return 1;
}

public OnTicketMessagesLoaded(playerid, seq, ticketId, const metaJson[])
{
    #pragma unused ticketId
    if (!IsPlayerConnected(playerid) || gAdminState[playerid][asSessionSeq] != seq || !gPlayer[playerid][pTicketOpen])
    {
        return 1;
    }

    new defKind[8];
    if (gAdminState[playerid][asTicketDefaultKind][0] != '\0')
    {
        format(defKind, sizeof(defKind), "%s", gAdminState[playerid][asTicketDefaultKind]);
    }
    else
    {
        format(defKind, sizeof(defKind), "report");
    }

    static json[12288], entry[512];
    format(json, sizeof(json), "{\"active\":%s,\"defaultKind\":\"%s\",\"timeoutTotalSec\":%d,\"messages\":[",
        metaJson, defKind, ADMIN_REPORT_TIMEOUT_SEC);

    new rows = cache_num_rows();
    for (new i = 0; i < rows; i++)
    {
        new mid = 0, isAdm = 0;
        new sName[32], mText[224], ts[16];
        new escName[64], escText[320];
        cache_get_value_name_int(i, "id", mid);
        cache_get_value_name(i, "sender_name", sName, sizeof(sName));
        cache_get_value_name_int(i, "sender_is_admin", isAdm);
        cache_get_value_name(i, "message", mText, sizeof(mText));
        cache_get_value_name(i, "ts", ts, sizeof(ts));

        Admin_JsonEscape(sName, escName, sizeof(escName));
        Admin_JsonEscape(mText, escText, sizeof(escText));

        format(entry, sizeof(entry),
            "%s{\"id\":%d,\"sender\":\"%s\",\"isAdmin\":%s,\"message\":\"%s\",\"ts\":\"%s\"}",
            i > 0 ? "," : "", mid, escName, (isAdm != 0) ? "true" : "false", escText, ts);
        if (strlen(json) + strlen(entry) + 16 >= sizeof(json)) break;
        strcat(json, entry, sizeof(json));
    }
    strcat(json, "]}", sizeof(json));
    CEF_EmitEvent(playerid, BROWSER_ID_TICKET, "ticket:state", CEF_STR(json));
    return 1;
}

public OnCefTicketReady(playerid, browserid)
{
    if (browserid != BROWSER_ID_TICKET || !gPlayer[playerid][pTicketOpen]) return 1;
    TicketPanel_SyncPlayer(playerid);
    return 1;
}

public OnCefTicketClose(playerid, browserid)
{
    if (browserid != BROWSER_ID_TICKET) return 1;
    CefBridge_CloseTicket(playerid);
    return 1;
}

public OnCefTicketCreate(playerid, browserid, const kind[], const targetStr[], const rawMsg[])
{
    if (browserid != BROWSER_ID_TICKET || !gPlayer[playerid][pTicketOpen] || !gPlayer[playerid][pLoggedIn])
    {
        return 1;
    }

    new kindCode = (!strcmp(kind, "ask", true)) ? 1 : 0;
    new targetCharId = 0;
    new targetName[MAX_PLAYER_NAME + 1];
    targetName[0] = '\0';

    if (kindCode == 0 && targetStr[0] != '\0')
    {
        new bool:allDigits = true;
        for (new i = 0; targetStr[i] != '\0'; i++)
        {
            if (targetStr[i] < '0' || targetStr[i] > '9') { allDigits = false; break; }
        }
        if (allDigits)
        {
            new tid = strval(targetStr);
            if (tid >= 0 && tid < MAX_PLAYERS && IsPlayerConnected(tid) && gPlayer[tid][pLoggedIn] && tid != playerid)
            {
                targetCharId = gPlayer[tid][pCharId];
                Player_GetRpName(tid, targetName, sizeof(targetName));
            }
        }
    }

    AdminReports_BeginSubmit(playerid, kindCode, targetCharId, targetName, rawMsg);
    return 1;
}

public OnCefTicketSendMsg(playerid, browserid, const rawMsg[])
{
    if (browserid != BROWSER_ID_TICKET || !gPlayer[playerid][pTicketOpen] || !gPlayer[playerid][pLoggedIn])
    {
        return 1;
    }
    if (!Db_IsConnected())
    {
        CEF_EmitEvent(playerid, BROWSER_ID_TICKET, "ticket:feedback", CEF_BOOL(false), CEF_STR("Database tidak terhubung."));
        return 1;
    }
    if (!Admin_CheckRateLimit(playerid, ADMIN_RL_ACTION, "ticket_chat"))
    {
        CEF_EmitEvent(playerid, BROWSER_ID_TICKET, "ticket:feedback", CEF_BOOL(false), CEF_STR("Tunggu sesaat sebelum mengirim pesan lagi."));
        return 1;
    }

    new cleanMsg[ADMIN_REPORT_MAX_LEN + 1];
    if (!Admin_SanitizeText(rawMsg, cleanMsg, sizeof(cleanMsg), 1, ADMIN_REPORT_MAX_LEN))
    {
        CEF_EmitEvent(playerid, BROWSER_ID_TICKET, "ticket:feedback", CEF_BOOL(false), CEF_STR("Pesan tidak boleh kosong (maks 220 karakter)."));
        return 1;
    }

    new q[384];
    mysql_format(gDbHandle, q, sizeof(q),
        "SELECT id, status, COALESCE(handled_by_user_id, 0) AS handler_uid " \
        "FROM admin_reports WHERE reporter_user_id = %d AND status IN ('open', 'claimed') ORDER BY id DESC LIMIT 1",
        gPlayer[playerid][pUserId]);
    mysql_tquery(gDbHandle, q, "OnTicketPlayerMsgChecked", "iis", playerid, gAdminState[playerid][asSessionSeq], cleanMsg);
    return 1;
}

public OnTicketPlayerMsgChecked(playerid, seq, const message[])
{
    if (!IsPlayerConnected(playerid) || gAdminState[playerid][asSessionSeq] != seq) return 1;
    if (cache_num_rows() <= 0)
    {
        gAdminState[playerid][asTicketActiveId] = 0;
        if (gPlayer[playerid][pTicketOpen])
        {
            CEF_EmitEvent(playerid, BROWSER_ID_TICKET, "ticket:feedback", CEF_BOOL(false), CEF_STR("Tiket sudah ditutup oleh staf atau melewati batas waktu."));
            TicketPanel_SyncPlayer(playerid);
        }
        return 1;
    }

    new ticketId = 0, handlerUid = 0;
    cache_get_value_name_int(0, "id", ticketId);
    cache_get_value_name_int(0, "handler_uid", handlerUid);

    new rpName[MAX_PLAYER_NAME + 1];
    Player_GetRpName(playerid, rpName, sizeof(rpName));

    new q[768];
    mysql_format(gDbHandle, q, sizeof(q),
        "INSERT INTO admin_report_messages (report_id, sender_user_id, sender_name, sender_is_admin, message) " \
        "VALUES (%d, %d, '%e', 0, '%e')",
        ticketId, gPlayer[playerid][pUserId], rpName, message);
    mysql_tquery(gDbHandle, q, "OnTicketPlayerMsgInserted", "iiiis",
        playerid, seq, ticketId, handlerUid, message);
    return 1;
}

public OnTicketPlayerMsgInserted(playerid, seq, ticketId, handledByUserId, const message[])
{
    if (!IsPlayerConnected(playerid) || gAdminState[playerid][asSessionSeq] != seq) return 1;

    if (gPlayer[playerid][pTicketOpen])
    {
        TicketPanel_SyncPlayer(playerid);
    }

    new rpName[MAX_PLAYER_NAME + 1], notif[224];
    Player_GetRpName(playerid, rpName, sizeof(rpName));
    format(notif, sizeof(notif), "Tiket #%d (%s): %s", ticketId, rpName, message);

    if (handledByUserId > 0)
    {
        new admPid = AdminReports_FindOnlineByUserId(handledByUserId);
        if (admPid != INVALID_PLAYER_ID)
        {
            Hud_Notify(admPid, "info", "Pesan Tiket Masuk", notif, 5000);
            if (gPlayer[admPid][pAdminPanelOpen])
            {
                AdminReports_QueryMessagesForAdmin(admPid, ticketId);
            }
        }
    }
    else
    {
        AdminReports_NotifyStaffAlert("info", "Pesan Tiket Terbuka", notif);
    }
    return 1;
}

// =========================================================================
// 2. Pengajuan Tiket Baru & Auto-Timeout 10 Menit (Jam DB)
// =========================================================================
static stock AdminReports_BeginSubmit(playerid, kindCode, targetCharId, const targetName[], const rawMsg[])
{
    if (!gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pCharId] <= 0)
    {
        Hud_Notify(playerid, "error", "Tiket", "Anda harus masuk ke karakter terlebih dahulu.", 4000);
        return 0;
    }
    if (!Db_IsConnected())
    {
        Hud_Notify(playerid, "error", "Tiket", "Database sedang tidak tersedia. Coba lagi nanti.", 4000);
        return 0;
    }
    if (!AdminReports_CheckCooldown(playerid))
    {
        return 0;
    }

    new cleanMsg[ADMIN_REPORT_MAX_LEN + 1];
    if (!Admin_SanitizeText(rawMsg, cleanMsg, sizeof(cleanMsg), ADMIN_REPORT_MIN_LEN, ADMIN_REPORT_MAX_LEN))
    {
        Hud_Notify(playerid, "error", "Tiket", "Pesan laporan/pertanyaan harus 8 hingga 220 karakter.", 4500);
        if (gPlayer[playerid][pTicketOpen])
        {
            CEF_EmitEvent(playerid, BROWSER_ID_TICKET, "ticket:feedback", CEF_BOOL(false), CEF_STR("Pesan tiket harus 8 hingga 220 karakter."));
        }
        return 0;
    }

    gAdminState[playerid][asLastReportTick] = GetTickCount();

    new query[256];
    mysql_format(gDbHandle, query, sizeof(query),
        "SELECT COUNT(*) AS open_cnt FROM admin_reports WHERE reporter_user_id = %d AND status IN ('open', 'claimed')",
        gPlayer[playerid][pUserId]);
    mysql_tquery(gDbHandle, query, "OnPlayerReportCountChecked", "iiiiss",
        playerid, gAdminState[playerid][asSessionSeq], kindCode, targetCharId, targetName, cleanMsg);
    return 1;
}

public OnPlayerReportCountChecked(playerid, seq, kindCode, targetCharId, const targetName[], const message[])
{
    if (!IsPlayerConnected(playerid) || gAdminState[playerid][asSessionSeq] != seq) return 1;

    new openCnt = 0;
    if (cache_num_rows() > 0)
    {
        cache_get_value_name_int(0, "open_cnt", openCnt);
    }
    if (openCnt >= ADMIN_REPORT_MAX_OPEN)
    {
        new warnMsg[144];
        format(warnMsg, sizeof(warnMsg), "Anda masih memiliki sesi tiket aktif. Buka /tiket untuk melanjutkan percakapan.");
        Hud_Notify(playerid, "warning", "Tiket Aktif", warnMsg, 5000);
        if (gPlayer[playerid][pTicketOpen])
        {
            CEF_EmitEvent(playerid, BROWSER_ID_TICKET, "ticket:feedback", CEF_BOOL(false), CEF_STR(warnMsg));
            TicketPanel_SyncPlayer(playerid);
        }
        return 1;
    }

    new rpName[MAX_PLAYER_NAME + 1];
    Player_GetRpName(playerid, rpName, sizeof(rpName));

    new query[1024];
    if (targetCharId > 0)
    {
        mysql_format(gDbHandle, query, sizeof(query),
            "INSERT INTO admin_reports (kind, reporter_user_id, reporter_char_id, reporter_name, target_char_id, target_name, message, status) " \
            "VALUES ('%e', %d, %d, '%e', %d, '%e', '%e', 'open')",
            (kindCode == 1) ? "ask" : "report",
            gPlayer[playerid][pUserId], gPlayer[playerid][pCharId], rpName,
            targetCharId, targetName, message);
    }
    else
    {
        mysql_format(gDbHandle, query, sizeof(query),
            "INSERT INTO admin_reports (kind, reporter_user_id, reporter_char_id, reporter_name, target_char_id, target_name, message, status) " \
            "VALUES ('%e', %d, %d, '%e', NULL, NULL, '%e', 'open')",
            (kindCode == 1) ? "ask" : "report",
            gPlayer[playerid][pUserId], gPlayer[playerid][pCharId], rpName, message);
    }

    mysql_tquery(gDbHandle, query, "OnPlayerReportInserted", "iiiss",
        playerid, seq, kindCode, targetName, message);
    return 1;
}

public OnPlayerReportInserted(playerid, seq, kindCode, const targetName[], const message[])
{
    if (!IsPlayerConnected(playerid) || gAdminState[playerid][asSessionSeq] != seq) return 1;

    new ticketId = cache_insert_id();
    if (ticketId <= 0)
    {
        Hud_Notify(playerid, "error", "Tiket", "Gagal menyimpan tiket ke database. Coba sesaat lagi.", 4000);
        return 1;
    }

    gAdminState[playerid][asTicketActiveId] = ticketId;

    // Simpan juga pesan pembuka sebagai pesan pertama pada log chat `admin_report_messages`
    new rpName[MAX_PLAYER_NAME + 1], msgQ[768];
    Player_GetRpName(playerid, rpName, sizeof(rpName));
    mysql_format(gDbHandle, msgQ, sizeof(msgQ),
        "INSERT INTO admin_report_messages (report_id, sender_user_id, sender_name, sender_is_admin, message) " \
        "VALUES (%d, %d, '%e', 0, '%e')",
        ticketId, gPlayer[playerid][pUserId], rpName, message);
    mysql_tquery(gDbHandle, msgQ);

    new staffLine[240], confirmLine[160];
    if (kindCode == 1)
    {
        format(confirmLine, sizeof(confirmLine), "Ask #%d dibuat. Staf akan segera mengambil tiket Anda (/tiket).", ticketId);
        Hud_Notify(playerid, "success", "Tiket Ask Terkirim", confirmLine, 5500);
        format(staffLine, sizeof(staffLine), "Ask #%d · %s (ID:%d): %s", ticketId, rpName, playerid, message);
        AdminReports_NotifyStaffAlert("info", "Tiket Ask Baru", staffLine);
    }
    else
    {
        format(confirmLine, sizeof(confirmLine), "Report #%d dibuat. Staf akan segera mengambil tiket Anda (/tiket).", ticketId);
        Hud_Notify(playerid, "success", "Tiket Report Terkirim", confirmLine, 5500);
        if (targetName[0] != '\0')
        {
            format(staffLine, sizeof(staffLine), "Report #%d · %s (ID:%d) -> %s: %s", ticketId, rpName, playerid, targetName, message);
        }
        else
        {
            format(staffLine, sizeof(staffLine), "Report #%d · %s (ID:%d): %s", ticketId, rpName, playerid, message);
        }
        AdminReports_NotifyStaffAlert("warning", "Tiket Report Baru", staffLine);
    }

    if (gPlayer[playerid][pTicketOpen])
    {
        TicketPanel_SyncPlayer(playerid);
    }
    else
    {
        TicketPanel_Open(playerid, (kindCode == 1) ? "ask" : "report");
    }
    return 1;
}

// Auto-timeout tiap 30 detik: tutup otomatis tiket 'open' (> 10 menit jam DB tanpa diambil admin)
public AdminReports_CheckTimeoutTick()
{
    if (!Db_IsConnected()) return 0;

    new q[384];
    mysql_format(gDbHandle, q, sizeof(q),
        "SELECT id, kind, reporter_char_id FROM admin_reports " \
        "WHERE status = 'open' AND TIMESTAMPDIFF(SECOND, created_at, NOW()) >= %d ORDER BY id ASC LIMIT 20",
        ADMIN_REPORT_TIMEOUT_SEC);
    mysql_tquery(gDbHandle, q, "OnAdminReportsTimeoutList");
    return 1;
}

public OnAdminReportsTimeoutList()
{
    new rows = cache_num_rows();
    if (rows <= 0) return 1;

    for (new i = 0; i < rows; i++)
    {
        new tid = 0, repCharId = 0, kindStr[12];
        cache_get_value_name_int(i, "id", tid);
        cache_get_value_name_int(i, "reporter_char_id", repCharId);
        cache_get_value_name(i, "kind", kindStr, sizeof(kindStr));

        new upd[384];
        mysql_format(gDbHandle, upd, sizeof(upd),
            "UPDATE admin_reports SET status = 'dismissed', " \
            "resolution_note = 'Otomatis ditutup: melewati batas waktu tunggu (10 menit) tanpa penanganan staf.', " \
            "closed_at = NOW() WHERE id = %d AND status = 'open'", tid);
        mysql_tquery(gDbHandle, upd);

        new repPid = AdminReports_FindOnlineByCharId(repCharId);
        if (repPid != INVALID_PLAYER_ID)
        {
            gAdminState[repPid][asTicketActiveId] = 0;
            new msg[160];
            format(msg, sizeof(msg), "Tiket #%d otomatis ditutup karena melewati batas waktu tunggu 10 menit tanpa penanganan staf.", tid);
            Hud_Notify(repPid, "warning", "Tiket Kedaluwarsa", msg, 6000);
            if (gPlayer[repPid][pTicketOpen])
            {
                TicketPanel_SyncPlayer(repPid);
            }
        }
    }
    return 1;
}

// =========================================================================
// 3. Chat 2 Arah dari Sisi Admin (`/tx -> Tiket`) & Daftar/Resolusi
// =========================================================================
stock AdminReports_QueryMessagesForAdmin(adminid, ticketId)
{
    if (!IsPlayerConnected(adminid) || !gPlayer[adminid][pAdminPanelOpen]) return 0;
    if (!Admin_HasActionPerm(adminid, ACT_REPORTS_HANDLE) || ticketId <= 0) return 0;
    if (!Db_IsConnected())
    {
        CEF_EmitEvent(adminid, BROWSER_ID_ADMIN, "admin:report_msgs", CEF_STR("{\"ticketId\":0,\"messages\":[]}"));
        return 1;
    }

    new q[384];
    mysql_format(gDbHandle, q, sizeof(q),
        "SELECT id, sender_name, sender_is_admin, message, DATE_FORMAT(created_at, '%%H:%%i') AS ts " \
        "FROM admin_report_messages WHERE report_id = %d ORDER BY id ASC LIMIT 60", ticketId);
    mysql_tquery(gDbHandle, q, "OnAdminReportMsgsLoaded", "iii", adminid, gAdminState[adminid][asSessionSeq], ticketId);
    return 1;
}

public OnAdminReportMsgsLoaded(adminid, seq, ticketId)
{
    if (!IsPlayerConnected(adminid) || gAdminState[adminid][asSessionSeq] != seq || !gPlayer[adminid][pAdminPanelOpen])
    {
        return 1;
    }

    static json[10240], entry[512];
    format(json, sizeof(json), "{\"ticketId\":%d,\"messages\":[", ticketId);

    new rows = cache_num_rows();
    for (new i = 0; i < rows; i++)
    {
        new mid = 0, isAdm = 0;
        new sName[32], mText[224], ts[16], escName[64], escText[320];
        cache_get_value_name_int(i, "id", mid);
        cache_get_value_name(i, "sender_name", sName, sizeof(sName));
        cache_get_value_name_int(i, "sender_is_admin", isAdm);
        cache_get_value_name(i, "message", mText, sizeof(mText));
        cache_get_value_name(i, "ts", ts, sizeof(ts));

        Admin_JsonEscape(sName, escName, sizeof(escName));
        Admin_JsonEscape(mText, escText, sizeof(escText));

        format(entry, sizeof(entry),
            "%s{\"id\":%d,\"sender\":\"%s\",\"isAdmin\":%s,\"message\":\"%s\",\"ts\":\"%s\"}",
            i > 0 ? "," : "", mid, escName, (isAdm != 0) ? "true" : "false", escText, ts);
        if (strlen(json) + strlen(entry) + 16 >= sizeof(json)) break;
        strcat(json, entry, sizeof(json));
    }
    strcat(json, "]}", sizeof(json));
    CEF_EmitEvent(adminid, BROWSER_ID_ADMIN, "admin:report_msgs", CEF_STR(json));
    return 1;
}

stock AdminReports_SendAdminMessage(adminid, ticketId, const rawMsg[])
{
    if (!Admin_HasActionPerm(adminid, ACT_REPORTS_HANDLE))
    {
        Admin_LogAuthDenied(adminid, "cef:report_send_msg");
        AdminPanel_SendFeedback(adminid, false, "Anda tidak memiliki izin menangani tiket.");
        return 0;
    }
    if (!Db_IsConnected() || ticketId <= 0)
    {
        AdminPanel_SendFeedback(adminid, false, "ID tiket tidak valid atau database offline.");
        return 0;
    }
    if (!Admin_CheckRateLimit(adminid, ADMIN_RL_ACTION, "report_chat"))
    {
        AdminPanel_SendFeedback(adminid, false, "Tunggu sesaat sebelum mengirim pesan lagi.");
        return 0;
    }

    new cleanMsg[ADMIN_REPORT_MAX_LEN + 1];
    if (!Admin_SanitizeText(rawMsg, cleanMsg, sizeof(cleanMsg), 1, ADMIN_REPORT_MAX_LEN))
    {
        AdminPanel_SendFeedback(adminid, false, "Pesan chat tiket tidak boleh kosong (maks 220 kar).");
        return 0;
    }

    new q[256];
    mysql_format(gDbHandle, q, sizeof(q),
        "SELECT reporter_char_id, status FROM admin_reports WHERE id = %d LIMIT 1", ticketId);
    mysql_tquery(gDbHandle, q, "OnAdminReportSendMsgChecked", "iiis",
        adminid, gAdminState[adminid][asSessionSeq], ticketId, cleanMsg);
    return 1;
}

public OnAdminReportSendMsgChecked(adminid, seq, ticketId, const message[])
{
    if (!IsPlayerConnected(adminid) || gAdminState[adminid][asSessionSeq] != seq) return 1;
    if (cache_num_rows() <= 0)
    {
        AdminPanel_SendFeedback(adminid, false, "Tiket tidak ditemukan.");
        return 1;
    }

    new repCharId = 0, st[16];
    cache_get_value_name_int(0, "reporter_char_id", repCharId);
    cache_get_value_name(0, "status", st, sizeof(st));
    if (strcmp(st, "open", true) != 0 && strcmp(st, "claimed", true) != 0)
    {
        AdminPanel_SendFeedback(adminid, false, "Sesi tiket ini sudah ditutup.");
        return 1;
    }

    new adminName[MAX_PLAYER_NAME + 1];
    Player_GetRpName(adminid, adminName, sizeof(adminName));

    // Jika masih open, otomatis claim agar timer auto-close berhenti
    if (!strcmp(st, "open", true))
    {
        new claimQ[384];
        mysql_format(gDbHandle, claimQ, sizeof(claimQ),
            "UPDATE admin_reports SET status = 'claimed', handled_by_user_id = %d, handled_by_name = '%e' " \
            "WHERE id = %d AND status = 'open'",
            gPlayer[adminid][pUserId], adminName, ticketId);
        mysql_tquery(gDbHandle, claimQ);
    }

    new insQ[768];
    mysql_format(gDbHandle, insQ, sizeof(insQ),
        "INSERT INTO admin_report_messages (report_id, sender_user_id, sender_name, sender_is_admin, message) " \
        "VALUES (%d, %d, '%e', 1, '%e')",
        ticketId, gPlayer[adminid][pUserId], adminName, message);
    mysql_tquery(gDbHandle, insQ);

    if (gPlayer[adminid][pAdminPanelOpen])
    {
        AdminReports_QueryMessagesForAdmin(adminid, ticketId);
    }

    new repPid = AdminReports_FindOnlineByCharId(repCharId);
    if (repPid != INVALID_PLAYER_ID)
    {
        if (gPlayer[repPid][pTicketOpen])
        {
            TicketPanel_SyncPlayer(repPid);
        }
        else
        {
            new notif[224];
            format(notif, sizeof(notif), "%s membalas Tiket #%d: %s (ketik /tiket)", adminName, ticketId, message);
            Hud_Notify(repPid, "gold", "Balasan Tiket Staff", notif, 6000);
        }
    }
    return 1;
}

static stock AdminReports_ListChat(playerid, kindCode)
{
    if (!Admin_HasActionPerm(playerid, ACT_REPORTS_HANDLE))
    {
        Admin_LogAuthDenied(playerid, (kindCode == 1) ? "cmd:asks" : "cmd:reports");
        Hud_Notify(playerid, "error", "Akses Ditolak", "Akses daftar tiket minimal Helper (Level 1).", 4000);
        return 0;
    }
    if (!Db_IsConnected())
    {
        Hud_Notify(playerid, "error", "Tiket", "Database tidak terhubung.", 4000);
        return 0;
    }

    new query[512];
    mysql_format(gDbHandle, query, sizeof(query),
        "SELECT id, reporter_name, COALESCE(target_name, '') AS target_name, message, status, COALESCE(handled_by_name, '') AS handler, " \
        "DATE_FORMAT(created_at, '%%H:%%i') AS ts " \
        "FROM admin_reports WHERE kind = '%e' AND status IN ('open', 'claimed') ORDER BY id ASC LIMIT 15",
        (kindCode == 1) ? "ask" : "report");
    mysql_tquery(gDbHandle, query, "OnAdminReportsChatLoaded", "iii",
        playerid, gAdminState[playerid][asSessionSeq], kindCode);
    return 1;
}

public OnAdminReportsChatLoaded(playerid, seq, kindCode)
{
    if (!IsPlayerConnected(playerid) || gAdminState[playerid][asSessionSeq] != seq) return 1;

    new rows = cache_num_rows();
    if (rows == 0)
    {
        Hud_Notify(playerid, "info", "Antrean Tiket",
            (kindCode == 1) ? "Tidak ada pertanyaan terbuka saat ini." : "Tidak ada laporan terbuka saat ini.", 4000);
        return 1;
    }

    new hdr[96];
    format(hdr, sizeof(hdr), "=== %s TERBUKA (%d) — buka /tx -> Tiket untuk chat & kelola ===",
        (kindCode == 1) ? "ANTREAN ASK" : "ANTREAN REPORT", rows);
    SendClientMessage(playerid, COLOR_ADMIN, hdr);

    for (new i = 0; i < rows; i++)
    {
        new id = 0, repName[32], targName[32], msgText[128], st[16], handler[32], ts[12], line[256];
        cache_get_value_name_int(i, "id", id);
        cache_get_value_name(i, "reporter_name", repName, sizeof(repName));
        cache_get_value_name(i, "target_name", targName, sizeof(targName));
        cache_get_value_name(i, "message", msgText, sizeof(msgText));
        cache_get_value_name(i, "status", st, sizeof(st));
        cache_get_value_name(i, "handler", handler, sizeof(handler));
        cache_get_value_name(i, "ts", ts, sizeof(ts));

        if (targName[0] != '\0')
        {
            format(line, sizeof(line), "#%d [%s %s] %s -> %s: %s%s%s",
                id, st, ts, repName, targName, msgText,
                handler[0] != '\0' ? " (ditangani " : "", handler);
            if (handler[0] != '\0') strcat(line, ")", sizeof(line));
        }
        else
        {
            format(line, sizeof(line), "#%d [%s %s] %s: %s%s%s",
                id, st, ts, repName, msgText,
                handler[0] != '\0' ? " (ditangani " : "", handler);
            if (handler[0] != '\0') strcat(line, ")", sizeof(line));
        }
        SendClientMessage(playerid, COLOR_INFO, line);
    }
    return 1;
}

stock bool:AdminReports_ResolveOrDismiss(adminid, ticketId, kindCode, bool:isDismiss, const rawNote[], bool:fromPanel = false)
{
    if (!Admin_HasActionPerm(adminid, ACT_REPORTS_HANDLE))
    {
        Admin_LogAuthDenied(adminid, isDismiss ? "report_dismiss" : "report_resolve");
        Hud_Notify(adminid, "error", "Akses Ditolak", "Penanganan tiket minimal Helper (Level 1).", 4000);
        if (fromPanel) AdminPanel_SendFeedback(adminid, false, "Penanganan tiket minimal Helper (Level 1).");
        return false;
    }
    if (!Db_IsConnected() || ticketId <= 0)
    {
        if (fromPanel) AdminPanel_SendFeedback(adminid, false, "ID tiket tidak valid atau database offline.");
        return false;
    }

    new cleanNote[ADMIN_REPORT_MAX_LEN + 1];
    if (!Admin_SanitizeText(rawNote, cleanNote, sizeof(cleanNote), ADMIN_REPORT_REPLY_MIN_LEN, ADMIN_REPORT_MAX_LEN))
    {
        Hud_Notify(adminid, "error", "Tiket", "Jawaban/catatan resolusi tiket harus 5 hingga 220 karakter.", 4500);
        if (fromPanel) AdminPanel_SendFeedback(adminid, false, "Jawaban/catatan resolusi tiket harus 5-220 karakter.");
        return false;
    }

    new adminName[MAX_PLAYER_NAME + 1];
    Player_GetRpName(adminid, adminName, sizeof(adminName));

    new query[1024];
    if (kindCode == 0 || kindCode == 1)
    {
        mysql_format(gDbHandle, query, sizeof(query),
            "UPDATE admin_reports SET status = '%e', handled_by_user_id = %d, handled_by_name = '%e', " \
            "resolution_note = '%e', closed_at = NOW() " \
            "WHERE id = %d AND kind = '%e' AND status IN ('open', 'claimed')",
            isDismiss ? "dismissed" : "resolved",
            gPlayer[adminid][pUserId], adminName, cleanNote,
            ticketId, (kindCode == 1) ? "ask" : "report");
    }
    else
    {
        mysql_format(gDbHandle, query, sizeof(query),
            "UPDATE admin_reports SET status = '%e', handled_by_user_id = %d, handled_by_name = '%e', " \
            "resolution_note = '%e', closed_at = NOW() " \
            "WHERE id = %d AND status IN ('open', 'claimed')",
            isDismiss ? "dismissed" : "resolved",
            gPlayer[adminid][pUserId], adminName, cleanNote,
            ticketId);
    }

    mysql_tquery(gDbHandle, query, "OnAdminReportReplyDone", "iiiisi",
        adminid, gAdminState[adminid][asSessionSeq], ticketId, isDismiss ? 2 : kindCode, cleanNote, fromPanel ? 1 : 0);
    return true;
}

public OnAdminReportReplyDone(adminid, seq, ticketId, kindCode, const replyText[], bool:fromPanel)
{
    if (!IsPlayerConnected(adminid) || gAdminState[adminid][asSessionSeq] != seq) return 1;

    if (cache_affected_rows() <= 0)
    {
        Hud_Notify(adminid, "warning", "Tiket", "Tiket tidak ditemukan, jenis tidak cocok, atau sudah ditutup.", 4000);
        if (fromPanel) AdminPanel_SendFeedback(adminid, false, "Tiket tidak ditemukan atau sudah ditutup.");
        return 1;
    }

    new adminName[MAX_PLAYER_NAME + 1], summary[256], fb[144];
    Player_GetRpName(adminid, adminName, sizeof(adminName));
    format(summary, sizeof(summary), "Tiket #%d %s oleh %s: %s",
        ticketId, (kindCode == 2) ? "ditutup (dismissed)" : "diselesaikan (resolved)", adminName, replyText);
    Db_AuditLog("admin", (kindCode == 2) ? "ticket_dismiss" : "ticket_resolve",
        gPlayer[adminid][pUserId], gPlayer[adminid][pCharId], 0, 0, summary);

    // Catat pula pesan penutupan ke `admin_report_messages` agar riwayat chat lengkap
    new closeMsgQ[768];
    mysql_format(gDbHandle, closeMsgQ, sizeof(closeMsgQ),
        "INSERT INTO admin_report_messages (report_id, sender_user_id, sender_name, sender_is_admin, message) " \
        "VALUES (%d, %d, '%e', 1, '%e')",
        ticketId, gPlayer[adminid][pUserId], adminName, replyText);
    mysql_tquery(gDbHandle, closeMsgQ);

    format(fb, sizeof(fb), "Tiket #%d berhasil %s.", ticketId, (kindCode == 2) ? "ditutup" : "dijawab & diselesaikan");
    Hud_Notify(adminid, "success", "Tiket Selesai", fb, 4500);
    if (fromPanel)
    {
        AdminPanel_SendFeedback(adminid, true, fb);
    }

    new q[256];
    mysql_format(gDbHandle, q, sizeof(q),
        "SELECT reporter_char_id, kind FROM admin_reports WHERE id = %d LIMIT 1", ticketId);
    mysql_tquery(gDbHandle, q, "OnAdminReportNotifyLoaded", "iiis", adminid, ticketId, kindCode, replyText);
    return 1;
}

public OnAdminReportNotifyLoaded(adminid, ticketId, kindCode, const replyText[])
{
    if (cache_num_rows() <= 0) return 1;
    new repCharId = 0, kindStr[12];
    cache_get_value_name_int(0, "reporter_char_id", repCharId);
    cache_get_value_name(0, "kind", kindStr, sizeof(kindStr));

    new repPid = AdminReports_FindOnlineByCharId(repCharId);
    if (repPid != INVALID_PLAYER_ID)
    {
        gAdminState[repPid][asTicketActiveId] = 0;
        new adminName[MAX_PLAYER_NAME + 1], msg[256];
        if (IsPlayerConnected(adminid)) Player_GetRpName(adminid, adminName, sizeof(adminName));
        else format(adminName, sizeof(adminName), "Staff");

        format(msg, sizeof(msg), "Tiket #%d ditutup oleh %s: %s", ticketId, adminName, replyText);
        Hud_Notify(repPid, (kindCode == 2) ? "warning" : "success",
            (!strcmp(kindStr, "ask", true)) ? "Tiket Ask Ditutup" : "Tiket Report Ditutup", msg, 6500);
        if (gPlayer[repPid][pTicketOpen])
        {
            TicketPanel_SyncPlayer(repPid);
        }
    }
    return 1;
}

stock bool:AdminReports_SoftClearKind(adminid, kindCode, const rawReason[], bool:fromPanel = false)
{
    if (!Admin_HasActionPerm(adminid, ACT_AHIDE_STAFF))
    {
        Admin_LogAuthDenied(adminid, (kindCode == 1) ? "clearask" : "clearreports");
        Hud_Notify(adminid, "error", "Akses Ditolak", "Pembersihan antrean tiket khusus Senior Admin (Level 3+).", 4000);
        if (fromPanel) AdminPanel_SendFeedback(adminid, false, "Pembersihan antrean tiket khusus Senior Admin (Level 3+).");
        return false;
    }
    if (!Db_IsConnected())
    {
        if (fromPanel) AdminPanel_SendFeedback(adminid, false, "Database tidak terhubung.");
        return false;
    }

    new cleanReason[ADMIN_REASON_MAX_LEN + 1];
    if (!Admin_ValidateReason(rawReason, cleanReason, sizeof(cleanReason)))
    {
        Hud_Notify(adminid, "error", "Tiket", "Alasan pembersihan tiket wajib diisi minimal 10 karakter.", 4500);
        if (fromPanel) AdminPanel_SendFeedback(adminid, false, "Alasan wajib diisi minimal 10 karakter.");
        return false;
    }

    new adminName[MAX_PLAYER_NAME + 1];
    Player_GetRpName(adminid, adminName, sizeof(adminName));

    // WAJIB UPDATE soft-dismiss (NOL DELETE — dilindungi trigger trg_admin_reports_no_delete)
    new query[768];
    mysql_format(gDbHandle, query, sizeof(query),
        "UPDATE admin_reports SET status = 'dismissed', handled_by_user_id = %d, handled_by_name = '%e', " \
        "resolution_note = '%e', closed_at = NOW() " \
        "WHERE kind = '%e' AND status IN ('open', 'claimed')",
        gPlayer[adminid][pUserId], adminName, cleanReason, (kindCode == 1) ? "ask" : "report");
    mysql_tquery(gDbHandle, query, "OnAdminReportsCleared", "iiisi",
        adminid, gAdminState[adminid][asSessionSeq], kindCode, cleanReason, fromPanel ? 1 : 0);
    return true;
}

public OnAdminReportsCleared(adminid, seq, kindCode, const reason[], bool:fromPanel)
{
    if (!IsPlayerConnected(adminid) || gAdminState[adminid][asSessionSeq] != seq) return 1;

    new count = cache_affected_rows();
    new adminName[MAX_PLAYER_NAME + 1], summary[224], msg[160];
    Player_GetRpName(adminid, adminName, sizeof(adminName));

    format(summary, sizeof(summary), "Soft-dismiss %d tiket %s oleh %s — Alasan: %s",
        count, (kindCode == 1) ? "ask" : "report", adminName, reason);
    Db_AuditLog("admin", (kindCode == 1) ? "clear_asks" : "clear_reports",
        gPlayer[adminid][pUserId], gPlayer[adminid][pCharId], 0, 0, summary);

    format(msg, sizeof(msg), "%d tiket %s terbuka telah ditutup (soft-dismiss).",
        count, (kindCode == 1) ? "Ask" : "Report");
    Hud_Notify(adminid, "success", "Pembersihan Tiket", msg, 4500);
    if (fromPanel)
    {
        AdminPanel_SendFeedback(adminid, true, msg);
        AdminReports_QueryPanelList(adminid, "all", "active", 1);
    }
    return 1;
}

// =========================================================================
// 4. Bridge Panel /tx — Tab Tiket (Filter Jenis & Status Penuh — Poin #6)
// =========================================================================
stock AdminReports_QueryPanelList(playerid, const filterKind[], const filterStatus[], page)
{
    if (!IsPlayerConnected(playerid) || !gPlayer[playerid][pAdminPanelOpen]) return 0;
    if (!Admin_HasActionPerm(playerid, ACT_REPORTS_HANDLE)) return 0;
    if (!Db_IsConnected())
    {
        CEF_EmitEvent(playerid, BROWSER_ID_ADMIN, "admin:reports", CEF_STR("{\"page\":1,\"hasNext\":false,\"openCount\":0,\"rows\":[]}"));
        return 1;
    }

    if (page < 1) page = 1;
    if (page > 100) page = 100;
    new offset = (page - 1) * ADMIN_REPORTS_PAGE_SIZE;

    new bool:hasKind = (!strcmp(filterKind, "report", true) || !strcmp(filterKind, "ask", true));
    new kindVal[8];
    format(kindVal, sizeof(kindVal), "%s", (!strcmp(filterKind, "ask", true)) ? "ask" : "report");

    new statusCode = 0; // 0=active (open+claimed), 1=open, 2=claimed, 3=closed, 4=all
    if (!strcmp(filterStatus, "open", true)) statusCode = 1;
    else if (!strcmp(filterStatus, "claimed", true)) statusCode = 2;
    else if (!strcmp(filterStatus, "closed", true)) statusCode = 3;
    else if (!strcmp(filterStatus, "all", true)) statusCode = 4;

    new query[1024];
    if (hasKind)
    {
        if (statusCode == 1)
        {
            mysql_format(gDbHandle, query, sizeof(query),
                "SELECT r.id, r.kind, r.reporter_char_id, r.reporter_name, COALESCE(r.target_name, '') AS target_name, " \
                "r.message, r.status, COALESCE(r.handled_by_name, '') AS handled_by_name, " \
                "COALESCE(r.resolution_note, '') AS resolution_note, " \
                "DATE_FORMAT(r.created_at, '%%d/%%m %%H:%%i') AS ts, " \
                "COALESCE(DATE_FORMAT(r.closed_at, '%%d/%%m %%H:%%i'), '') AS closed_ts, " \
                "(SELECT COUNT(*) FROM admin_reports WHERE status IN ('open', 'claimed')) AS open_total " \
                "FROM admin_reports r WHERE r.status = 'open' AND r.kind = '%e' ORDER BY r.id ASC LIMIT %d OFFSET %d",
                kindVal, ADMIN_REPORTS_PAGE_SIZE + 1, offset);
        }
        else if (statusCode == 2)
        {
            mysql_format(gDbHandle, query, sizeof(query),
                "SELECT r.id, r.kind, r.reporter_char_id, r.reporter_name, COALESCE(r.target_name, '') AS target_name, " \
                "r.message, r.status, COALESCE(r.handled_by_name, '') AS handled_by_name, " \
                "COALESCE(r.resolution_note, '') AS resolution_note, " \
                "DATE_FORMAT(r.created_at, '%%d/%%m %%H:%%i') AS ts, " \
                "COALESCE(DATE_FORMAT(r.closed_at, '%%d/%%m %%H:%%i'), '') AS closed_ts, " \
                "(SELECT COUNT(*) FROM admin_reports WHERE status IN ('open', 'claimed')) AS open_total " \
                "FROM admin_reports r WHERE r.status = 'claimed' AND r.kind = '%e' ORDER BY r.id ASC LIMIT %d OFFSET %d",
                kindVal, ADMIN_REPORTS_PAGE_SIZE + 1, offset);
        }
        else if (statusCode == 3)
        {
            mysql_format(gDbHandle, query, sizeof(query),
                "SELECT r.id, r.kind, r.reporter_char_id, r.reporter_name, COALESCE(r.target_name, '') AS target_name, " \
                "r.message, r.status, COALESCE(r.handled_by_name, '') AS handled_by_name, " \
                "COALESCE(r.resolution_note, '') AS resolution_note, " \
                "DATE_FORMAT(r.created_at, '%%d/%%m %%H:%%i') AS ts, " \
                "COALESCE(DATE_FORMAT(r.closed_at, '%%d/%%m %%H:%%i'), '') AS closed_ts, " \
                "(SELECT COUNT(*) FROM admin_reports WHERE status IN ('open', 'claimed')) AS open_total " \
                "FROM admin_reports r WHERE r.status IN ('resolved', 'dismissed') AND r.kind = '%e' ORDER BY r.id DESC LIMIT %d OFFSET %d",
                kindVal, ADMIN_REPORTS_PAGE_SIZE + 1, offset);
        }
        else if (statusCode == 4)
        {
            mysql_format(gDbHandle, query, sizeof(query),
                "SELECT r.id, r.kind, r.reporter_char_id, r.reporter_name, COALESCE(r.target_name, '') AS target_name, " \
                "r.message, r.status, COALESCE(r.handled_by_name, '') AS handled_by_name, " \
                "COALESCE(r.resolution_note, '') AS resolution_note, " \
                "DATE_FORMAT(r.created_at, '%%d/%%m %%H:%%i') AS ts, " \
                "COALESCE(DATE_FORMAT(r.closed_at, '%%d/%%m %%H:%%i'), '') AS closed_ts, " \
                "(SELECT COUNT(*) FROM admin_reports WHERE status IN ('open', 'claimed')) AS open_total " \
                "FROM admin_reports r WHERE r.kind = '%e' ORDER BY r.id DESC LIMIT %d OFFSET %d",
                kindVal, ADMIN_REPORTS_PAGE_SIZE + 1, offset);
        }
        else
        {
            mysql_format(gDbHandle, query, sizeof(query),
                "SELECT r.id, r.kind, r.reporter_char_id, r.reporter_name, COALESCE(r.target_name, '') AS target_name, " \
                "r.message, r.status, COALESCE(r.handled_by_name, '') AS handled_by_name, " \
                "COALESCE(r.resolution_note, '') AS resolution_note, " \
                "DATE_FORMAT(r.created_at, '%%d/%%m %%H:%%i') AS ts, " \
                "COALESCE(DATE_FORMAT(r.closed_at, '%%d/%%m %%H:%%i'), '') AS closed_ts, " \
                "(SELECT COUNT(*) FROM admin_reports WHERE status IN ('open', 'claimed')) AS open_total " \
                "FROM admin_reports r WHERE r.status IN ('open', 'claimed') AND r.kind = '%e' ORDER BY r.id ASC LIMIT %d OFFSET %d",
                kindVal, ADMIN_REPORTS_PAGE_SIZE + 1, offset);
        }
    }
    else
    {
        if (statusCode == 1)
        {
            mysql_format(gDbHandle, query, sizeof(query),
                "SELECT r.id, r.kind, r.reporter_char_id, r.reporter_name, COALESCE(r.target_name, '') AS target_name, " \
                "r.message, r.status, COALESCE(r.handled_by_name, '') AS handled_by_name, " \
                "COALESCE(r.resolution_note, '') AS resolution_note, " \
                "DATE_FORMAT(r.created_at, '%%d/%%m %%H:%%i') AS ts, " \
                "COALESCE(DATE_FORMAT(r.closed_at, '%%d/%%m %%H:%%i'), '') AS closed_ts, " \
                "(SELECT COUNT(*) FROM admin_reports WHERE status IN ('open', 'claimed')) AS open_total " \
                "FROM admin_reports r WHERE r.status = 'open' ORDER BY r.id ASC LIMIT %d OFFSET %d",
                ADMIN_REPORTS_PAGE_SIZE + 1, offset);
        }
        else if (statusCode == 2)
        {
            mysql_format(gDbHandle, query, sizeof(query),
                "SELECT r.id, r.kind, r.reporter_char_id, r.reporter_name, COALESCE(r.target_name, '') AS target_name, " \
                "r.message, r.status, COALESCE(r.handled_by_name, '') AS handled_by_name, " \
                "COALESCE(r.resolution_note, '') AS resolution_note, " \
                "DATE_FORMAT(r.created_at, '%%d/%%m %%H:%%i') AS ts, " \
                "COALESCE(DATE_FORMAT(r.closed_at, '%%d/%%m %%H:%%i'), '') AS closed_ts, " \
                "(SELECT COUNT(*) FROM admin_reports WHERE status IN ('open', 'claimed')) AS open_total " \
                "FROM admin_reports r WHERE r.status = 'claimed' ORDER BY r.id ASC LIMIT %d OFFSET %d",
                ADMIN_REPORTS_PAGE_SIZE + 1, offset);
        }
        else if (statusCode == 3)
        {
            mysql_format(gDbHandle, query, sizeof(query),
                "SELECT r.id, r.kind, r.reporter_char_id, r.reporter_name, COALESCE(r.target_name, '') AS target_name, " \
                "r.message, r.status, COALESCE(r.handled_by_name, '') AS handled_by_name, " \
                "COALESCE(r.resolution_note, '') AS resolution_note, " \
                "DATE_FORMAT(r.created_at, '%%d/%%m %%H:%%i') AS ts, " \
                "COALESCE(DATE_FORMAT(r.closed_at, '%%d/%%m %%H:%%i'), '') AS closed_ts, " \
                "(SELECT COUNT(*) FROM admin_reports WHERE status IN ('open', 'claimed')) AS open_total " \
                "FROM admin_reports r WHERE r.status IN ('resolved', 'dismissed') ORDER BY r.id DESC LIMIT %d OFFSET %d",
                ADMIN_REPORTS_PAGE_SIZE + 1, offset);
        }
        else if (statusCode == 4)
        {
            mysql_format(gDbHandle, query, sizeof(query),
                "SELECT r.id, r.kind, r.reporter_char_id, r.reporter_name, COALESCE(r.target_name, '') AS target_name, " \
                "r.message, r.status, COALESCE(r.handled_by_name, '') AS handled_by_name, " \
                "COALESCE(r.resolution_note, '') AS resolution_note, " \
                "DATE_FORMAT(r.created_at, '%%d/%%m %%H:%%i') AS ts, " \
                "COALESCE(DATE_FORMAT(r.closed_at, '%%d/%%m %%H:%%i'), '') AS closed_ts, " \
                "(SELECT COUNT(*) FROM admin_reports WHERE status IN ('open', 'claimed')) AS open_total " \
                "FROM admin_reports r ORDER BY r.id DESC LIMIT %d OFFSET %d",
                ADMIN_REPORTS_PAGE_SIZE + 1, offset);
        }
        else
        {
            mysql_format(gDbHandle, query, sizeof(query),
                "SELECT r.id, r.kind, r.reporter_char_id, r.reporter_name, COALESCE(r.target_name, '') AS target_name, " \
                "r.message, r.status, COALESCE(r.handled_by_name, '') AS handled_by_name, " \
                "COALESCE(r.resolution_note, '') AS resolution_note, " \
                "DATE_FORMAT(r.created_at, '%%d/%%m %%H:%%i') AS ts, " \
                "COALESCE(DATE_FORMAT(r.closed_at, '%%d/%%m %%H:%%i'), '') AS closed_ts, " \
                "(SELECT COUNT(*) FROM admin_reports WHERE status IN ('open', 'claimed')) AS open_total " \
                "FROM admin_reports r WHERE r.status IN ('open', 'claimed') ORDER BY r.id ASC LIMIT %d OFFSET %d",
                ADMIN_REPORTS_PAGE_SIZE + 1, offset);
        }
    }

    mysql_tquery(gDbHandle, query, "OnAdminPanelReportsLoaded", "iii",
        playerid, gAdminState[playerid][asSessionSeq], page);
    return 1;
}

public OnAdminPanelReportsLoaded(playerid, seq, page)
{
    if (!IsPlayerConnected(playerid) || gAdminState[playerid][asSessionSeq] != seq || !gPlayer[playerid][pAdminPanelOpen])
    {
        return 1;
    }

    new total = cache_num_rows();
    new bool:hasNext = (total > ADMIN_REPORTS_PAGE_SIZE);
    new count = hasNext ? ADMIN_REPORTS_PAGE_SIZE : total;
    new openTotal = 0;
    if (total > 0)
    {
        cache_get_value_name_int(0, "open_total", openTotal);
    }

    static json[12288], entry[768];
    format(json, sizeof(json), "{\"page\":%d,\"hasNext\":%s,\"openCount\":%d,\"rows\":[",
        page, hasNext ? "true" : "false", openTotal);

    new bool:first = true;
    for (new i = 0; i < count; i++)
    {
        new id = 0, repCharId = 0;
        new kindStr[12], repName[32], targName[32], msgText[224], st[16], handler[32], resNote[224], ts[24], closedTs[24];
        new escRep[64], escTarg[64], escMsg[320], escHandler[64], escRes[320];

        cache_get_value_name_int(i, "id", id);
        cache_get_value_name(i, "kind", kindStr, sizeof(kindStr));
        cache_get_value_name_int(i, "reporter_char_id", repCharId);
        cache_get_value_name(i, "reporter_name", repName, sizeof(repName));
        cache_get_value_name(i, "target_name", targName, sizeof(targName));
        cache_get_value_name(i, "message", msgText, sizeof(msgText));
        cache_get_value_name(i, "status", st, sizeof(st));
        cache_get_value_name(i, "handled_by_name", handler, sizeof(handler));
        cache_get_value_name(i, "resolution_note", resNote, sizeof(resNote));
        cache_get_value_name(i, "ts", ts, sizeof(ts));
        cache_get_value_name(i, "closed_ts", closedTs, sizeof(closedTs));

        Admin_JsonEscape(repName, escRep, sizeof(escRep));
        Admin_JsonEscape(targName, escTarg, sizeof(escTarg));
        Admin_JsonEscape(msgText, escMsg, sizeof(escMsg));
        Admin_JsonEscape(handler, escHandler, sizeof(escHandler));
        Admin_JsonEscape(resNote, escRes, sizeof(escRes));

        new repOnline = AdminReports_FindOnlineByCharId(repCharId);

        format(entry, sizeof(entry),
            "%s{\"id\":%d,\"kind\":\"%s\",\"reporterCharId\":%d,\"reporterName\":\"%s\"," \
            "\"reporterOnlineId\":%d,\"targetName\":\"%s\",\"message\":\"%s\"," \
            "\"status\":\"%s\",\"handledBy\":\"%s\",\"resolution\":\"%s\",\"ts\":\"%s\",\"closedTs\":\"%s\"}",
            first ? "" : ",",
            id, kindStr, repCharId, escRep,
            (repOnline != INVALID_PLAYER_ID) ? repOnline : -1,
            escTarg, escMsg, st, escHandler, escRes, ts, closedTs);

        if (strlen(json) + strlen(entry) + 16 >= sizeof(json)) break;
        strcat(json, entry, sizeof(json));
        first = false;
    }

    strcat(json, "]}", sizeof(json));
    CEF_EmitEvent(playerid, BROWSER_ID_ADMIN, "admin:reports", CEF_STR(json));
    return 1;
}

stock AdminReports_HandlePanelAction(playerid, const action[], ticketId, const note[])
{
    if (!Admin_HasActionPerm(playerid, ACT_REPORTS_HANDLE))
    {
        Admin_LogAuthDenied(playerid, "cef:report_action");
        AdminPanel_SendFeedback(playerid, false, "Anda tidak memiliki izin menangani tiket.");
        return 0;
    }
    if (!Admin_CheckRateLimit(playerid, ADMIN_RL_ACTION, "report_action"))
    {
        AdminPanel_SendFeedback(playerid, false, "Terlalu cepat; tunggu sesaat.");
        return 0;
    }

    if (!strcmp(action, "claim", true))
    {
        if (!Db_IsConnected() || ticketId <= 0)
        {
            AdminPanel_SendFeedback(playerid, false, "ID tiket tidak valid.");
            return 0;
        }
        new adminName[MAX_PLAYER_NAME + 1], query[512];
        Player_GetRpName(playerid, adminName, sizeof(adminName));
        mysql_format(gDbHandle, query, sizeof(query),
            "UPDATE admin_reports SET status = 'claimed', handled_by_user_id = %d, handled_by_name = '%e' " \
            "WHERE id = %d AND status = 'open'",
            gPlayer[playerid][pUserId], adminName, ticketId);
        mysql_tquery(gDbHandle, query);

        new summary[160];
        format(summary, sizeof(summary), "Mengambil (claim) tiket #%d oleh %s", ticketId, adminName);
        Db_AuditLog("admin", "ticket_claim", gPlayer[playerid][pUserId], gPlayer[playerid][pCharId], 0, 0, summary);
        AdminPanel_SendFeedback(playerid, true, "Tiket berhasil diambil (claimed). Anda dapat langsung chat dengan pelapor.");
        AdminReports_QueryMessagesForAdmin(playerid, ticketId);
        AdminReports_QueryPanelList(playerid, "all", "active", 1);

        // Beri tahu pelapor bila sedang online
        for (new idx = 0; idx < gConnectedCount; idx++)
        {
            new p = gConnectedPlayers[idx];
            if (IsPlayerConnected(p) && gPlayer[p][pLoggedIn] && gAdminState[p][asTicketActiveId] == ticketId)
            {
                new msg[160];
                format(msg, sizeof(msg), "Tiket #%d diambil oleh %s. Buka /tiket untuk berkomunikasi langsung.", ticketId, adminName);
                Hud_Notify(p, "success", "Tiket Ditangani", msg, 6000);
                if (gPlayer[p][pTicketOpen]) TicketPanel_SyncPlayer(p);
                break;
            }
        }
        return 1;
    }

    if (!strcmp(action, "resolve", true))
    {
        if (AdminReports_ResolveOrDismiss(playerid, ticketId, -1, false, note, true))
        {
            AdminReports_QueryPanelList(playerid, "all", "active", 1);
        }
        return 1;
    }

    if (!strcmp(action, "dismiss", true))
    {
        if (AdminReports_ResolveOrDismiss(playerid, ticketId, -1, true, note, true))
        {
            AdminReports_QueryPanelList(playerid, "all", "active", 1);
        }
        return 1;
    }

    if (!strcmp(action, "goto_reporter", true))
    {
        if (!Admin_HasActionPerm(playerid, ACT_GOTO))
        {
            Admin_LogAuthDenied(playerid, "cef:report_goto");
            AdminPanel_SendFeedback(playerid, false, "Izin Go To minimal Helper (Level 1).");
            return 0;
        }
        if (!Db_IsConnected() || ticketId <= 0)
        {
            AdminPanel_SendFeedback(playerid, false, "ID tiket tidak valid.");
            return 0;
        }
        new query[256];
        mysql_format(gDbHandle, query, sizeof(query),
            "SELECT reporter_char_id FROM admin_reports WHERE id = %d LIMIT 1", ticketId);
        mysql_tquery(gDbHandle, query, "OnAdminReportGotoLoaded", "iii",
            playerid, gAdminState[playerid][asSessionSeq], ticketId);
        return 1;
    }

    if (!strcmp(action, "clear_reports", true))
    {
        AdminReports_SoftClearKind(playerid, 0, note, true);
        return 1;
    }

    if (!strcmp(action, "clear_asks", true))
    {
        AdminReports_SoftClearKind(playerid, 1, note, true);
        return 1;
    }

    Admin_LogAuthDenied(playerid, "cef:unknown_report_action");
    AdminPanel_SendFeedback(playerid, false, "Aksi tiket tidak dikenali.");
    return 0;
}

public OnAdminReportGotoLoaded(adminid, seq, ticketId)
{
    if (!IsPlayerConnected(adminid) || gAdminState[adminid][asSessionSeq] != seq) return 1;
    if (cache_num_rows() <= 0)
    {
        AdminPanel_SendFeedback(adminid, false, "Tiket tidak ditemukan.");
        return 1;
    }
    new repCharId = 0;
    cache_get_value_name_int(0, "reporter_char_id", repCharId);
    new repPid = AdminReports_FindOnlineByCharId(repCharId);
    if (repPid == INVALID_PLAYER_ID)
    {
        AdminPanel_SendFeedback(adminid, false, "Pelapor sedang offline.");
        return 1;
    }
    if (repPid == adminid)
    {
        AdminPanel_SendFeedback(adminid, false, "Anda sendiri adalah pelapor tiket ini.");
        return 1;
    }
    if (Admin_IsSpectating(adminid) || AdminNoClip_IsActive(adminid))
    {
        AdminPanel_SendFeedback(adminid, false, "Matikan Spectate/NoClip sebelum Go To pelapor.");
        return 1;
    }

    AdminWorld_SaveBackPos(adminid);
    new Float:x, Float:y, Float:z;
    GetPlayerPos(repPid, x, y, z);
    SetPlayerInterior(adminid, GetPlayerInterior(repPid));
    SetPlayerVirtualWorld(adminid, GetPlayerVirtualWorld(repPid));
    SetPlayerPos(adminid, x + 1.2, y, z + 0.25);

    new repName[MAX_PLAYER_NAME + 1], summary[160], fb[144];
    Player_GetRpName(repPid, repName, sizeof(repName));
    format(summary, sizeof(summary), "Go To pelapor tiket #%d (%s)", ticketId, repName);
    Db_AuditLog("admin", "goto_ticket", gPlayer[adminid][pUserId], gPlayer[adminid][pCharId],
        gPlayer[repPid][pUserId], gPlayer[repPid][pCharId], summary);

    format(fb, sizeof(fb), "Teleport ke pelapor tiket #%d (%s).", ticketId, repName);
    Hud_Notify(adminid, "success", "Teleport Tiket", fb, 4000);
    AdminPanel_SendFeedback(adminid, true, fb);
    return 1;
}

// =========================================================================
// 5. Perintah Chat Pemain (/report, /ask, /tiket) & Staf (/reports, /asks, /ar, /ans, /clear*)
// =========================================================================
CMD:tiket(playerid, const params[])
{
    #pragma unused params
    TicketPanel_Open(playerid, "report");
    return 1;
}
alias:tiket("myticket")

CMD:report(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn])
    {
        Hud_Notify(playerid, "error", "Tiket", "Anda harus masuk ke karakter terlebih dahulu.", 4000);
        return 1;
    }
    if (params[0] == '\0')
    {
        TicketPanel_Open(playerid, "report");
        return 1;
    }

    new firstTok[32], restMsg[ADMIN_REPORT_MAX_LEN + 1];
    new targetCharId = 0;
    new targetName[MAX_PLAYER_NAME + 1];
    targetName[0] = '\0';

    if (!sscanf(params, "s[32]s[221]", firstTok, restMsg))
    {
        new bool:allDigits = (firstTok[0] != '\0');
        for (new i = 0; firstTok[i] != '\0'; i++)
        {
            if (firstTok[i] < '0' || firstTok[i] > '9') { allDigits = false; break; }
        }
        if (allDigits)
        {
            new tid = strval(firstTok);
            if (tid >= 0 && tid < MAX_PLAYERS && IsPlayerConnected(tid) && gPlayer[tid][pLoggedIn] && tid != playerid)
            {
                targetCharId = gPlayer[tid][pCharId];
                Player_GetRpName(tid, targetName, sizeof(targetName));
                AdminReports_BeginSubmit(playerid, 0, targetCharId, targetName, restMsg);
                return 1;
            }
        }
    }

    AdminReports_BeginSubmit(playerid, 0, 0, "", params);
    return 1;
}

CMD:ask(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn])
    {
        Hud_Notify(playerid, "error", "Tiket", "Anda harus masuk ke karakter terlebih dahulu.", 4000);
        return 1;
    }
    if (params[0] == '\0')
    {
        TicketPanel_Open(playerid, "ask");
        return 1;
    }
    AdminReports_BeginSubmit(playerid, 1, 0, "", params);
    return 1;
}

CMD:reports(playerid, const params[])
{
    #pragma unused params
    if (!gPlayer[playerid][pLoggedIn]) return 1;
    AdminReports_ListChat(playerid, 0);
    return 1;
}

CMD:asks(playerid, const params[])
{
    #pragma unused params
    if (!gPlayer[playerid][pLoggedIn]) return 1;
    AdminReports_ListChat(playerid, 1);
    return 1;
}

CMD:ar(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn]) return 1;
    new ticketId, note[ADMIN_REPORT_MAX_LEN + 1];
    if (sscanf(params, "ds[221]", ticketId, note))
    {
        Hud_Notify(playerid, "info", "Penggunaan", "/ar [ID tiket report] [jawaban/resolusi min 5 karakter]", 4500);
        return 1;
    }
    AdminReports_ResolveOrDismiss(playerid, ticketId, 0, false, note, false);
    return 1;
}

CMD:ans(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn]) return 1;
    new ticketId, answer[ADMIN_REPORT_MAX_LEN + 1];
    if (sscanf(params, "ds[221]", ticketId, answer))
    {
        Hud_Notify(playerid, "info", "Penggunaan", "/ans [ID tiket ask] [jawaban min 5 karakter]", 4500);
        return 1;
    }
    AdminReports_ResolveOrDismiss(playerid, ticketId, 1, false, answer, false);
    return 1;
}

CMD:clearreports(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn]) return 1;
    if (params[0] == '\0')
    {
        Hud_Notify(playerid, "info", "Penggunaan", "/clearreports [alasan min 10 karakter] (soft-dismiss, 0 DELETE)", 4500);
        return 1;
    }
    AdminReports_SoftClearKind(playerid, 0, params, false);
    return 1;
}

CMD:clearask(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn]) return 1;
    if (params[0] == '\0')
    {
        Hud_Notify(playerid, "info", "Penggunaan", "/clearask [alasan min 10 karakter] (soft-dismiss, 0 DELETE)", 4500);
        return 1;
    }
    AdminReports_SoftClearKind(playerid, 1, params, false);
    return 1;
}
