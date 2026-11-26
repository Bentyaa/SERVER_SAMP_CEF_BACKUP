#if defined _SRC_ADMIN_REPORTS_INC
    #endinput
#endif
#define _SRC_ADMIN_REPORTS_INC

// Sistem Tiket Report & Ask Persisten (Irisan 5 — Tabel `admin_reports` dari 003c3):
//   - Perintah pemain (Lv 0): /report, /ask (cooldown 30 dtk, maks 2 tiket aktif).
//   - Perintah staf (Lv 1+): /reports, /asks, /ar, /ans.
//   - Perintah staf (Lv 3+): /clearreports, /clearask (UPDATE soft-dismiss, 0 DELETE!).
//   - Integrasi Panel /tx Tab `Tiket` (`admin:req_reports`, `admin:report_action`).
//   - Nol %s di mysql_format, nol mysql_query sinkron, nol gettime() Pawn, nol DELETE.

#define ADMIN_REPORTS_PAGE_SIZE 15

forward OnPlayerReportCountChecked(playerid, seq, kindCode, targetCharId, const targetName[], const message[]);
forward OnPlayerReportInserted(playerid, seq, kindCode, const targetName[], const message[]);
forward OnAdminReportsChatLoaded(playerid, seq, kindCode);
forward OnAdminReportReplyDone(adminid, seq, ticketId, kindCode, const replyText[], bool:fromPanel);
forward OnAdminReportNotifyLoaded(adminid, ticketId, kindCode, const replyText[]);
forward OnAdminReportsCleared(adminid, seq, kindCode, const reason[], bool:fromPanel);
forward OnAdminPanelReportsLoaded(playerid, seq, page);
forward OnAdminReportGotoLoaded(adminid, seq, ticketId);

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

static stock bool:AdminReports_CheckCooldown(playerid)
{
    new now = GetTickCount();
    if (gAdminState[playerid][asLastReportTick] != 0
        && (now - gAdminState[playerid][asLastReportTick]) >= 0
        && (now - gAdminState[playerid][asLastReportTick]) < ADMIN_REPORT_COOLDOWN_MS)
    {
        new rem = ((ADMIN_REPORT_COOLDOWN_MS - (now - gAdminState[playerid][asLastReportTick])) + 999) / 1000;
        new msg[128];
        format(msg, sizeof(msg), "Tunggu %d detik sebelum mengirim laporan/pertanyaan lagi.", rem);
        SendClientMessage(playerid, COLOR_WARNING, msg);
        return false;
    }
    return true;
}

static stock AdminReports_BeginSubmit(playerid, kindCode, targetCharId, const targetName[], const rawMsg[])
{
    if (!gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pCharId] <= 0)
    {
        SendClientMessage(playerid, COLOR_ERROR, "Anda harus masuk ke karakter terlebih dahulu.");
        return 0;
    }
    if (!Db_IsConnected())
    {
        SendClientMessage(playerid, COLOR_ERROR, "Database sedang tidak tersedia. Coba lagi nanti.");
        return 0;
    }
    if (!AdminReports_CheckCooldown(playerid))
    {
        return 0;
    }

    new cleanMsg[ADMIN_REPORT_MAX_LEN + 1];
    if (!Admin_SanitizeText(rawMsg, cleanMsg, sizeof(cleanMsg), ADMIN_REPORT_MIN_LEN, ADMIN_REPORT_MAX_LEN))
    {
        SendClientMessage(playerid, COLOR_ERROR, "Pesan laporan/pertanyaan harus 8 hingga 220 karakter.");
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
        SendClientMessage(playerid, COLOR_WARNING,
            "Anda masih memiliki 2 tiket aktif yang belum selesai. Tunggu staf menanganinya terlebih dahulu.");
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
        SendClientMessage(playerid, COLOR_ERROR, "Gagal menyimpan tiket ke database. Coba sesaat lagi.");
        return 1;
    }

    new rpName[MAX_PLAYER_NAME + 1], staffLine[256], confirmLine[160];
    Player_GetRpName(playerid, rpName, sizeof(rpName));

    if (kindCode == 1)
    {
        format(confirmLine, sizeof(confirmLine), "[ASK #%d] Pertanyaan Anda telah dikirim ke staf online.", ticketId);
        SendClientMessage(playerid, COLOR_SUCCESS, confirmLine);
        format(staffLine, sizeof(staffLine), "[ASK #%d] %s (ID:%d): %s  (/ans %d [jawaban])",
            ticketId, rpName, playerid, message, ticketId);
        Admin_SendStaffMessage(COLOR_ADMIN_CHAT, staffLine);
    }
    else
    {
        format(confirmLine, sizeof(confirmLine), "[REPORT #%d] Laporan Anda telah dicatat untuk staf online.", ticketId);
        SendClientMessage(playerid, COLOR_SUCCESS, confirmLine);
        if (targetName[0] != '\0')
        {
            format(staffLine, sizeof(staffLine), "[REPORT #%d] %s (ID:%d) -> %s: %s  (/ar %d [resolusi])",
                ticketId, rpName, playerid, targetName, message, ticketId);
        }
        else
        {
            format(staffLine, sizeof(staffLine), "[REPORT #%d] %s (ID:%d): %s  (/ar %d [resolusi])",
                ticketId, rpName, playerid, message, ticketId);
        }
        Admin_SendStaffMessage(COLOR_ADMIN_DM, staffLine);
    }
    return 1;
}

// =========================================================================
// Daftar & Penanganan Tiket (Chat & Panel /tx)
// =========================================================================
static stock AdminReports_ListChat(playerid, kindCode)
{
    if (!Admin_HasActionPerm(playerid, ACT_REPORTS_HANDLE))
    {
        Admin_LogAuthDenied(playerid, (kindCode == 1) ? "cmd:asks" : "cmd:reports");
        SendClientMessage(playerid, COLOR_ERROR, "Akses daftar tiket minimal Helper (Level 1).");
        return 0;
    }
    if (!Db_IsConnected())
    {
        SendClientMessage(playerid, COLOR_ERROR, "Database tidak terhubung.");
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
        SendClientMessage(playerid, COLOR_INFO,
            (kindCode == 1) ? "[ASKS] Tidak ada pertanyaan terbuka saat ini." : "[REPORTS] Tidak ada laporan terbuka saat ini.");
        return 1;
    }

    new hdr[96];
    format(hdr, sizeof(hdr), "=== %s TERBUKA (%d) — buka /tx -> Tiket untuk kelola cepat ===",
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
        SendClientMessage(adminid, COLOR_ERROR, "Penanganan tiket minimal Helper (Level 1).");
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
        SendClientMessage(adminid, COLOR_ERROR, "Jawaban/catatan resolusi tiket harus 5 hingga 220 karakter.");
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
        SendClientMessage(adminid, COLOR_WARNING, "[TIKET] Tiket tidak ditemukan, jenis tidak cocok, atau sudah ditutup.");
        if (fromPanel) AdminPanel_SendFeedback(adminid, false, "Tiket tidak ditemukan atau sudah ditutup.");
        return 1;
    }

    new adminName[MAX_PLAYER_NAME + 1], summary[256], fb[144];
    Player_GetRpName(adminid, adminName, sizeof(adminName));
    format(summary, sizeof(summary), "Tiket #%d %s oleh %s: %s",
        ticketId, (kindCode == 2) ? "ditutup (dismissed)" : "diselesaikan (resolved)", adminName, replyText);
    Db_AuditLog("admin", (kindCode == 2) ? "ticket_dismiss" : "ticket_resolve",
        gPlayer[adminid][pUserId], gPlayer[adminid][pCharId], 0, 0, summary);

    format(fb, sizeof(fb), "[TIKET] Tiket #%d berhasil %s.", ticketId, (kindCode == 2) ? "ditutup" : "dijawab & diselesaikan");
    SendClientMessage(adminid, COLOR_SUCCESS, fb);
    if (fromPanel)
    {
        AdminPanel_SendFeedback(adminid, true, fb);
    }

    // Ambil pelapor untuk mengirim notifikasi bila sedang online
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
        new adminName[MAX_PLAYER_NAME + 1];
        if (IsPlayerConnected(adminid)) Player_GetRpName(adminid, adminName, sizeof(adminName));
        else format(adminName, sizeof(adminName), "Staff");

        new msg[256];
        format(msg, sizeof(msg), "[%s #%d — %s] %s: %s",
            (!strcmp(kindStr, "ask", true)) ? "ASK" : "REPORT",
            ticketId, (kindCode == 2) ? "Ditutup" : "Jawaban Staff", adminName, replyText);
        SendClientMessage(repPid, COLOR_ADMIN_DM, msg);
        Hud_SendToast(repPid, (kindCode == 2) ? "warning" : "success",
            (!strcmp(kindStr, "ask", true)) ? "Jawaban Ask" : "Update Laporan", replyText, 6000);
    }
    return 1;
}

stock bool:AdminReports_SoftClearKind(adminid, kindCode, const rawReason[], bool:fromPanel = false)
{
    if (!Admin_HasActionPerm(adminid, ACT_AHIDE_STAFF))
    {
        Admin_LogAuthDenied(adminid, (kindCode == 1) ? "clearask" : "clearreports");
        SendClientMessage(adminid, COLOR_ERROR, "Pembersihan antrean tiket khusus Senior Admin (Level 3+).");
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
        SendClientMessage(adminid, COLOR_ERROR, "Alasan pembersihan tiket wajib diisi minimal 10 karakter.");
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

    format(msg, sizeof(msg), "[TIKET] %d tiket %s terbuka telah ditutup (soft-dismiss).",
        count, (kindCode == 1) ? "Ask" : "Report");
    SendClientMessage(adminid, COLOR_SUCCESS, msg);
    if (fromPanel)
    {
        AdminPanel_SendFeedback(adminid, true, msg);
        AdminReports_QueryPanelList(adminid, "all", "open", 1);
    }
    return 1;
}

// =========================================================================
// Bridge Panel /tx — Tab Tiket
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

    new query[1024];
    if (!strcmp(filterKind, "report", true) || !strcmp(filterKind, "ask", true))
    {
        if (!strcmp(filterStatus, "closed", true))
        {
            mysql_format(gDbHandle, query, sizeof(query),
                "SELECT r.id, r.kind, r.reporter_char_id, r.reporter_name, COALESCE(r.target_name, '') AS target_name, " \
                "r.message, r.status, COALESCE(r.handled_by_name, '') AS handled_by_name, " \
                "COALESCE(r.resolution_note, '') AS resolution_note, " \
                "DATE_FORMAT(r.created_at, '%%d/%%m %%H:%%i') AS ts, " \
                "COALESCE(DATE_FORMAT(r.closed_at, '%%d/%%m %%H:%%i'), '') AS closed_ts, " \
                "(SELECT COUNT(*) FROM admin_reports WHERE status IN ('open', 'claimed')) AS open_total " \
                "FROM admin_reports r WHERE r.status IN ('resolved', 'dismissed') AND r.kind = '%e' " \
                "ORDER BY r.id DESC LIMIT %d OFFSET %d",
                (!strcmp(filterKind, "ask", true)) ? "ask" : "report", ADMIN_REPORTS_PAGE_SIZE + 1, offset);
        }
        else if (!strcmp(filterStatus, "all", true))
        {
            mysql_format(gDbHandle, query, sizeof(query),
                "SELECT r.id, r.kind, r.reporter_char_id, r.reporter_name, COALESCE(r.target_name, '') AS target_name, " \
                "r.message, r.status, COALESCE(r.handled_by_name, '') AS handled_by_name, " \
                "COALESCE(r.resolution_note, '') AS resolution_note, " \
                "DATE_FORMAT(r.created_at, '%%d/%%m %%H:%%i') AS ts, " \
                "COALESCE(DATE_FORMAT(r.closed_at, '%%d/%%m %%H:%%i'), '') AS closed_ts, " \
                "(SELECT COUNT(*) FROM admin_reports WHERE status IN ('open', 'claimed')) AS open_total " \
                "FROM admin_reports r WHERE r.kind = '%e' ORDER BY r.id DESC LIMIT %d OFFSET %d",
                (!strcmp(filterKind, "ask", true)) ? "ask" : "report", ADMIN_REPORTS_PAGE_SIZE + 1, offset);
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
                "FROM admin_reports r WHERE r.status IN ('open', 'claimed') AND r.kind = '%e' " \
                "ORDER BY r.id ASC LIMIT %d OFFSET %d",
                (!strcmp(filterKind, "ask", true)) ? "ask" : "report", ADMIN_REPORTS_PAGE_SIZE + 1, offset);
        }
    }
    else
    {
        if (!strcmp(filterStatus, "closed", true))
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
        else if (!strcmp(filterStatus, "all", true))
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
        AdminPanel_SendFeedback(playerid, true, "Tiket ditandai sedang ditangani (claimed).");
        AdminReports_QueryPanelList(playerid, "all", "open", 1);
        return 1;
    }

    if (!strcmp(action, "resolve", true))
    {
        if (AdminReports_ResolveOrDismiss(playerid, ticketId, -1, false, note, true))
        {
            AdminReports_QueryPanelList(playerid, "all", "open", 1);
        }
        return 1;
    }

    if (!strcmp(action, "dismiss", true))
    {
        if (AdminReports_ResolveOrDismiss(playerid, ticketId, -1, true, note, true))
        {
            AdminReports_QueryPanelList(playerid, "all", "open", 1);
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
    SendClientMessage(adminid, COLOR_SUCCESS, fb);
    AdminPanel_SendFeedback(adminid, true, fb);
    return 1;
}

// =========================================================================
// Perintah Chat Pemain (/report, /ask) & Staf (/reports, /asks, /ar, /ans, /clear*)
// =========================================================================
CMD:report(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn])
    {
        SendClientMessage(playerid, COLOR_ERROR, "Anda harus masuk ke karakter terlebih dahulu.");
        return 1;
    }

    new firstTok[32], restMsg[ADMIN_REPORT_MAX_LEN + 1];
    new targetCharId = 0;
    new targetName[MAX_PLAYER_NAME + 1];
    targetName[0] = '\0';

    if (!sscanf(params, "s[32]s[221]", firstTok, restMsg))
    {
        // Jika token pertama angka valid ID pemain online, kaitkan sebagai target laporan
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

    if (params[0] == '\0')
    {
        SendClientMessage(playerid, COLOR_INFO, "Penggunaan: /report [id target (opsional)] [pesan laporan min 8 karakter]");
        return 1;
    }

    AdminReports_BeginSubmit(playerid, 0, 0, "", params);
    return 1;
}

CMD:ask(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn])
    {
        SendClientMessage(playerid, COLOR_ERROR, "Anda harus masuk ke karakter terlebih dahulu.");
        return 1;
    }
    if (params[0] == '\0')
    {
        SendClientMessage(playerid, COLOR_INFO, "Penggunaan: /ask [pertanyaan min 8 karakter]");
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
        SendClientMessage(playerid, COLOR_INFO, "Penggunaan: /ar [ID tiket report] [jawaban/resolusi min 5 karakter]");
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
        SendClientMessage(playerid, COLOR_INFO, "Penggunaan: /ans [ID tiket ask] [jawaban min 5 karakter]");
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
        SendClientMessage(playerid, COLOR_INFO, "Penggunaan: /clearreports [alasan min 10 karakter] (soft-dismiss, 0 DELETE)");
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
        SendClientMessage(playerid, COLOR_INFO, "Penggunaan: /clearask [alasan min 10 karakter] (soft-dismiss, 0 DELETE)");
        return 1;
    }
    AdminReports_SoftClearKind(playerid, 1, params, false);
    return 1;
}
