#if defined _SRC_COMMANDS_ADMIN_CMDS_INC
    #endinput
#endif
#define _SRC_COMMANDS_ADMIN_CMDS_INC

// 15 Perintah Admin Inti (Irisan 1 Sistem Admin)
// - Otorisasi terpusat melalui Admin_HasActionPerm (server/src/admin/admin_config.inc)
// - Hierarki ketat (actor > target) melalui Admin_CanActOn
// - Alasan wajib minimal 10 karakter pada aksi moderasi & destruktif
// - Re-verifikasi DB async (users.role) pada aksi destruktif Lv 4+
// - Nol penggunaan %s pada SQL, nol mysql_query sinkron, nol gettime() untuk waktu DB
// - Uang HANYA melalui API Ekonomi (Econ_AdminSetCash / Econ_AdminGiveCash)

forward OnDelayedKick(playerid);
public OnDelayedKick(playerid)
{
    if (IsPlayerConnected(playerid))
    {
        Kick(playerid);
    }
    return 1;
}

stock Admin_ScheduleKick(playerid)
{
    SetTimerEx("OnDelayedKick", 350, false, "i", playerid);
}

// Parser durasi ban: menerima "0"/"permanen", "<N>menit", "<N>jam", "<N>hari", "<N>minggu",
// atau angka bulat hari (kompatibilitas M1). Mengembalikan false jika tidak valid.
// outMinutes == 0 menandakan Permanen.
stock bool:Admin_ParseBanDuration(const token[], &outMinutes, label[], labelLen)
{
    new clean[32];
    if (!Admin_SanitizeText(token, clean, sizeof(clean), 1, 24))
    {
        return false;
    }

    if (!strcmp(clean, "0", true) || !strcmp(clean, "permanen", true) || !strcmp(clean, "permanent", true))
    {
        outMinutes = 0;
        format(label, labelLen, "Permanen");
        return true;
    }

    new len = strlen(clean);
    new digitsEnd = 0;
    while (digitsEnd < len && clean[digitsEnd] >= '0' && clean[digitsEnd] <= '9')
    {
        digitsEnd++;
    }
    if (digitsEnd == 0 || digitsEnd > 7)
    {
        return false;
    }

    new numStr[12];
    strmid(numStr, clean, 0, digitsEnd, sizeof(numStr));
    new value = strval(numStr);
    if (value <= 0)
    {
        return false;
    }

    new unit[16];
    if (digitsEnd < len)
    {
        strmid(unit, clean, digitsEnd, len, sizeof(unit));
    }
    else
    {
        // Angka polos (kompatibilitas M1) diperlakukan sebagai jumlah hari
        format(unit, sizeof(unit), "hari");
    }

    if (!strcmp(unit, "menit", true))
    {
        if (value > 525600) return false;
        outMinutes = value;
        format(label, labelLen, "%d menit", value);
        return true;
    }
    if (!strcmp(unit, "jam", true))
    {
        if (value > 8760) return false;
        outMinutes = value * 60;
        format(label, labelLen, "%d jam", value);
        return true;
    }
    if (!strcmp(unit, "hari", true))
    {
        if (value > 3650) return false;
        outMinutes = value * 1440;
        format(label, labelLen, "%d hari", value);
        return true;
    }
    if (!strcmp(unit, "minggu", true))
    {
        if (value > 520) return false;
        outMinutes = value * 10080;
        format(label, labelLen, "%d minggu", value);
        return true;
    }
    return false;
}

stock Admin_FormatDurationMinutes(minutes, dest[], len)
{
    if (minutes <= 0)
    {
        format(dest, len, "Permanen");
    }
    else if (minutes % 10080 == 0)
    {
        format(dest, len, "%d minggu", minutes / 10080);
    }
    else if (minutes % 1440 == 0)
    {
        format(dest, len, "%d hari", minutes / 1440);
    }
    else if (minutes % 60 == 0)
    {
        format(dest, len, "%d jam", minutes / 60);
    }
    else
    {
        format(dest, len, "%d menit", minutes);
    }
}

// =========================================================================
// 1. /ahelp (Lv 1+)
// =========================================================================
CMD:ahelp(playerid, const params[])
{
    #pragma unused params
    if (!Admin_HasActionPerm(playerid, ACT_ADMIN_CHAT))
    {
        Admin_LogAuthDenied(playerid, "cmd:ahelp");
        Hud_Notify(playerid, "error", "Admin", "Anda tidak memiliki akses admin.", 4000);
        return 1;
    }
    new rankName[33], hdr[128];
    Admin_GetRankName(Admin_GetLevel(playerid), rankName, sizeof(rankName));
    format(hdr, sizeof(hdr), "=== Daftar Perintah Admin (%s — Level %d) ===", rankName, Admin_GetLevel(playerid));
    SendClientMessage(playerid, COLOR_ADMIN, hdr);
    SendClientMessage(playerid, COLOR_INFO, "[Publik Lv 0] /admins, /id, /report, /ask, /tiket (/myticket)");
    SendClientMessage(playerid, COLOR_INFO, "[Lv 1+ Helper] /tx (/ap, /admin), /ahelp, /aduty, /a, /dm (/apm), /spec, /freeze, /unfreeze, /warn, /awarn, /mute, /unmute, /ajail, /kick, /goto, /gotols, /gotosf, /gethere, /revive, /ntag, /reports, /asks, /ar, /ans, /fixes, /near, /slap");
    SendClientMessage(playerid, COLOR_INFO, "[Lv 2+ Moderator] /ban (<=24 jam), /unban (sendiri), /unwarn, /owarn, /jail, /unjail, /ojail, /gotoco, /sendto, /sendtoplayer, /afix, /dveh, /ann, /annp, /togooc, /checkakun, /ostats, /sethp, /setneeds, /setint, /setvw, /setarmour (/setam), /setskin, /beriitem, /gotoatm, /gotoshop, /gotostorage");
    SendClientMessage(playerid, COLOR_INFO, "[Lv 3+ Senior Admin] /ban & /oban (<=14 hari), /unban (semua), /noclip, /ahide, /stafflist, /changegender, /clearreports, /clearask, /settime, /setweather, /clearallchat, /clearinv");
    SendClientMessage(playerid, COLOR_INFO, "[Lv 4+ Head Admin] /ban & /oban (Permanen), /banip, /unbanip, /clearwarn, /healall, /setlevel, /setcharslot, /achangename, /schedulemt (/smt), /addatm, /delatm, /paydaynow, /addshop, /delshop, /addstorage, /delstorage, /txstats");
    SendClientMessage(playerid, COLOR_INFO, "[Lv 5 Owner (users.role=5)] /setmoney, /givemoney, /setbankmoney (/setbmoney), /makeadmin, /aresign (/makeadminoff), /getip, /aka, /akaip");
    return 1;
}

// =========================================================================
// 2. /aduty (Lv 1+)
// =========================================================================
CMD:aduty(playerid, const params[])
{
    #pragma unused params
    if (!gPlayer[playerid][pLoggedIn])
    {
        Hud_Notify(playerid, "error", "Admin Duty", "Anda harus masuk ke karakter terlebih dahulu.", 3500);
        return 1;
    }
    if (!Admin_HasActionPerm(playerid, ACT_ADUTY))
    {
        Admin_LogAuthDenied(playerid, "cmd:aduty");
        Hud_Notify(playerid, "error", "Admin Duty", "Anda tidak memiliki izin (min. Helper / Level 1).", 4000);
        return 1;
    }
    if (gPlayer[playerid][pKnockedDown])
    {
        Hud_Notify(playerid, "error", "Admin Duty", "Tidak dapat mengaktifkan mode On Duty saat sedang pingsan.", 4000);
        return 1;
    }
    if (!Admin_CheckRateLimit(playerid, ADMIN_RL_ACTION, "aduty"))
    {
        return 1;
    }

    new bool:nextState = !Admin_IsDuty(playerid);
    Admin_SetDuty(playerid, nextState, false);
    if (nextState)
    {
        Hud_Notify(playerid, "success", "Admin Duty", "Anda sekarang berstatus ON DUTY.", 4000);
    }
    else
    {
        Hud_Notify(playerid, "info", "Admin Duty", "Anda sekarang berstatus OFF DUTY (Roleplaying).", 4000);
    }
    return 1;
}

// =========================================================================
// 3. /a (Lv 1+ — Chat internal staff)
// =========================================================================
CMD:a(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn])
    {
        Hud_Notify(playerid, "error", "Chat Staff", "Anda harus masuk ke karakter terlebih dahulu.", 3500);
        return 1;
    }
    if (!Admin_HasActionPerm(playerid, ACT_ADMIN_CHAT))
    {
        Admin_LogAuthDenied(playerid, "cmd:a");
        Hud_Notify(playerid, "error", "Chat Staff", "Anda tidak memiliki izin chat staff (min. Helper / Level 1).", 4000);
        return 1;
    }
    if (!Admin_CheckRateLimit(playerid, ADMIN_RL_ACTION, "a"))
    {
        return 1;
    }

    new cleanMsg[ADMIN_CHAT_MAX_LEN + 1];
    if (!Admin_SanitizeText(params, cleanMsg, sizeof(cleanMsg), 1, ADMIN_CHAT_MAX_LEN))
    {
        Hud_Notify(playerid, "info", "Penggunaan", "/a [pesan staff]", 3500);
        return 1;
    }

    new rankName[33], rpName[MAX_PLAYER_NAME + 1], line[192];
    Admin_GetRankName(Admin_GetLevel(playerid), rankName, sizeof(rankName));
    Player_GetRpName(playerid, rpName, sizeof(rpName));
    format(line, sizeof(line), "[STAFF %s] %s (%d): %s", rankName, rpName, playerid, cleanMsg);
    Admin_SendStaffMessage(COLOR_ADMIN_CHAT, line);
    return 1;
}

// =========================================================================
// 4. /admins (Lv 0 publik — menghormati status admin_hidden)
// =========================================================================
CMD:admins(playerid, const params[])
{
    #pragma unused params
    if (!gPlayer[playerid][pLoggedIn])
    {
        Hud_Notify(playerid, "error", "Daftar Staff", "Anda harus masuk ke karakter terlebih dahulu.", 3500);
        return 1;
    }

    new viewerLvl = Admin_GetLevel(playerid);
    new count = 0;
    SendClientMessage(playerid, COLOR_ADMIN, "=== Daftar Staff Online — Kota Impian ===");

    for (new idx = 0; idx < gConnectedCount; idx++)
    {
        new i = gConnectedPlayers[idx];
        if (!IsPlayerConnected(i) || !gPlayer[i][pLoggedIn])
        {
            continue;
        }
        new staffLvl = Admin_GetLevel(i);
        if (staffLvl < 1)
        {
            continue;
        }
        // Hormati admin_hidden bagi pemain biasa atau admin dengan level lebih rendah
        if (gPlayer[i][pAdminHidden] && viewerLvl < staffLvl)
        {
            continue;
        }

        new rankName[33], rpName[MAX_PLAYER_NAME + 1], row[144];
        Admin_GetRankName(staffLvl, rankName, sizeof(rankName));
        Player_GetRpName(i, rpName, sizeof(rpName));
        format(row, sizeof(row), "- [%s] %s (ID: %d) — %s%s",
            rankName,
            rpName,
            i,
            Admin_IsDuty(i) ? "ON DUTY" : "Roleplaying",
            gPlayer[i][pAdminHidden] ? " [Tersembunyi]" : ""
        );
        SendClientMessage(playerid, Admin_IsDuty(i) ? COLOR_ADMIN_DUTY : COLOR_INFO, row);
        count++;
    }

    if (count == 0)
    {
        SendClientMessage(playerid, COLOR_INFO, "Saat ini tidak ada staff yang tampil online.");
    }
    return 1;
}

// =========================================================================
// 5. /dm (alias /apm) — Lv 1+ (Pesan pribadi resmi satu arah admin -> target)
// =========================================================================
CMD:dm(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn])
    {
        Hud_Notify(playerid, "error", "Admin DM", "Anda harus masuk ke karakter terlebih dahulu.", 3500);
        return 1;
    }
    if (!Admin_HasActionPerm(playerid, ACT_DM_PLAYER))
    {
        Admin_LogAuthDenied(playerid, "cmd:dm");
        Hud_Notify(playerid, "error", "Admin DM", "Anda tidak memiliki izin (min. Helper / Level 1).", 4000);
        return 1;
    }

    new targetid, rawMsg[ADMIN_DM_MAX_LEN + 1];
    if (sscanf(params, "us[161]", targetid, rawMsg))
    {
        Hud_Notify(playerid, "info", "Penggunaan", "/dm [id/nama] [pesan 5-160 karakter]", 4000);
        return 1;
    }
    if (targetid == INVALID_PLAYER_ID || !IsPlayerConnected(targetid) || !gPlayer[targetid][pLoggedIn])
    {
        Hud_Notify(playerid, "error", "Admin DM", "Pemain tujuan tidak ditemukan atau belum masuk kota.", 4000);
        return 1;
    }
    if (targetid == playerid)
    {
        Hud_Notify(playerid, "error", "Admin DM", "Anda tidak dapat mengirim Admin DM ke diri sendiri.", 4000);
        return 1;
    }

    new cleanMsg[ADMIN_DM_MAX_LEN + 1];
    if (!Admin_SanitizeText(rawMsg, cleanMsg, sizeof(cleanMsg), ADMIN_DM_MIN_LEN, ADMIN_DM_MAX_LEN))
    {
        Hud_Notify(playerid, "error", "Admin DM", "Pesan DM admin harus terdiri dari 5 hingga 160 karakter.", 4000);
        return 1;
    }
    if (!Admin_CheckRateLimit(playerid, ADMIN_RL_DM, "dm"))
    {
        return 1;
    }

    new rankName[33], adminName[MAX_PLAYER_NAME + 1], targetName[MAX_PLAYER_NAME + 1];
    Admin_GetRankName(Admin_GetLevel(playerid), rankName, sizeof(rankName));
    Player_GetRpName(playerid, adminName, sizeof(adminName));
    Player_GetRpName(targetid, targetName, sizeof(targetName));

    new bannerTitle[80], toAdmin[224], summary[224];
    format(bannerTitle, sizeof(bannerTitle), "DM ADMIN · %s %s (%d)", rankName, adminName, playerid);
    format(toAdmin, sizeof(toAdmin), "DM ke %s (%d): %s", targetName, targetid, cleanMsg);
    format(summary, sizeof(summary), "Admin DM ke %s (%s): %s", targetName, gPlayer[targetid][pAccountName], cleanMsg);

    // Poin #2: Admin DM -> Alert Atas-Tengah TANPA suara notif (0 spam chat log)
    Hud_SendBanner(targetid, "dm", bannerTitle, cleanMsg, 7500, false);
    Hud_Notify(playerid, "info", "Admin DM Terkirim", toAdmin, 4500);
    Db_AuditLog("admin", "admin_dm", gPlayer[playerid][pUserId], gPlayer[playerid][pCharId],
        gPlayer[targetid][pUserId], gPlayer[targetid][pCharId], summary);
    return 1;
}
alias:dm("apm")

// =========================================================================
// 6. /kick (Lv 1+, hierarki ketat, alasan wajib >= 10 karakter)
// =========================================================================
CMD:kick(playerid, const params[])
{
    if (!Admin_HasActionPerm(playerid, ACT_KICK))
    {
        Admin_LogAuthDenied(playerid, "cmd:kick");
        Hud_Notify(playerid, "error", "Kick Admin", "Anda tidak memiliki izin (min. Helper / Level 1).", 4000);
        return 1;
    }

    new targetid, rawReason[ADMIN_REASON_MAX_LEN + 1];
    if (sscanf(params, "us[121]", targetid, rawReason))
    {
        Hud_Notify(playerid, "info", "Penggunaan", "/kick [id/nama] [alasan min 10 karakter]", 4000);
        return 1;
    }
    if (targetid == INVALID_PLAYER_ID || !IsPlayerConnected(targetid))
    {
        Hud_Notify(playerid, "error", "Kick Admin", "Pemain tujuan tidak ditemukan.", 4000);
        return 1;
    }
    if (!Admin_CanActOn(playerid, targetid, false))
    {
        Admin_LogHierarchyDenied(playerid, targetid, "kick");
        Hud_Notify(playerid, "error", "Kick Admin", "Tidak dapat menindak diri sendiri atau admin dengan level setara/lebih tinggi.", 4500);
        return 1;
    }

    new cleanReason[ADMIN_REASON_MAX_LEN + 1];
    if (!Admin_ValidateReason(rawReason, cleanReason, sizeof(cleanReason)))
    {
        Hud_Notify(playerid, "error", "Kick Admin", "Alasan kick wajib diisi minimal 10 karakter (maksimal 120 karakter).", 4500);
        return 1;
    }
    if (!Admin_CheckRateLimit(playerid, ADMIN_RL_ACTION, "kick"))
    {
        return 1;
    }

    new adminName[MAX_PLAYER_NAME + 1], targetName[MAX_PLAYER_NAME + 1];
    Player_GetRpName(playerid, adminName, sizeof(adminName));
    Player_GetRpName(targetid, targetName, sizeof(targetName));

    new summary[192], notice[160];
    format(summary, sizeof(summary), "Kick %s (%s) oleh %s — Alasan: %s", targetName, gPlayer[targetid][pAccountName], adminName, cleanReason);
    Db_AuditLog("admin", "kick", gPlayer[playerid][pUserId], gPlayer[playerid][pCharId],
        gPlayer[targetid][pUserId], gPlayer[targetid][pCharId], summary);

    format(notice, sizeof(notice), "%s mengeluarkan %s dari server. Alasan: %s", adminName, targetName, cleanReason);
    Hud_NotifyAll("warning", "Kick Admin", notice, 5500);
    Admin_ScheduleKick(targetid);
    return 1;
}

// =========================================================================
// 7. /goto (Lv 1+)
// =========================================================================
CMD:goto(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn])
    {
        Hud_Notify(playerid, "error", "Teleport", "Anda harus masuk ke karakter terlebih dahulu.", 3500);
        return 1;
    }
    if (!Admin_HasActionPerm(playerid, ACT_GOTO))
    {
        Admin_LogAuthDenied(playerid, "cmd:goto");
        Hud_Notify(playerid, "error", "Teleport", "Anda tidak memiliki izin (min. Helper / Level 1).", 4000);
        return 1;
    }

    new targetid;
    if (sscanf(params, "u", targetid))
    {
        Hud_Notify(playerid, "info", "Penggunaan", "/goto [id/nama]", 3500);
        return 1;
    }
    if (targetid == INVALID_PLAYER_ID || !IsPlayerConnected(targetid) || !gPlayer[targetid][pLoggedIn])
    {
        Hud_Notify(playerid, "error", "Teleport", "Target tidak ditemukan atau belum masuk kota.", 4000);
        return 1;
    }
    if (targetid == playerid)
    {
        Hud_Notify(playerid, "error", "Teleport", "Anda sudah berada di posisi Anda sendiri.", 3500);
        return 1;
    }
    if (!Admin_CheckRateLimit(playerid, ADMIN_RL_ACTION, "goto"))
    {
        return 1;
    }

    AdminWorld_SaveBackPos(playerid);
    new Float:x, Float:y, Float:z;
    GetPlayerPos(targetid, x, y, z);
    SetPlayerInterior(playerid, GetPlayerInterior(targetid));
    SetPlayerVirtualWorld(playerid, GetPlayerVirtualWorld(targetid));
    SetPlayerPos(playerid, x + 1.5, y, z + 0.5);

    new msg[128], summary[144], targetName[MAX_PLAYER_NAME + 1];
    Player_GetRpName(targetid, targetName, sizeof(targetName));
    format(summary, sizeof(summary), "Teleport /goto ke %s (%s)", targetName, gPlayer[targetid][pAccountName]);
    Db_AuditLog("admin", "goto", gPlayer[playerid][pUserId], gPlayer[playerid][pCharId],
        gPlayer[targetid][pUserId], gPlayer[targetid][pCharId], summary);

    format(msg, sizeof(msg), "Anda berpindah ke lokasi %s (%d).", targetName, targetid);
    Hud_Notify(playerid, "success", "Teleport", msg, 3500);
    return 1;
}

// =========================================================================
// 8. /gethere (Lv 1+, hierarki ketat)
// =========================================================================
CMD:gethere(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn])
    {
        Hud_Notify(playerid, "error", "Get Here", "Anda harus masuk ke karakter terlebih dahulu.", 3500);
        return 1;
    }
    if (!Admin_HasActionPerm(playerid, ACT_BRING))
    {
        Admin_LogAuthDenied(playerid, "cmd:gethere");
        Hud_Notify(playerid, "error", "Get Here", "Anda tidak memiliki izin (min. Helper / Level 1).", 4000);
        return 1;
    }

    new targetid;
    if (sscanf(params, "u", targetid))
    {
        Hud_Notify(playerid, "info", "Penggunaan", "/gethere [id/nama]", 3500);
        return 1;
    }
    if (targetid == INVALID_PLAYER_ID || !IsPlayerConnected(targetid) || !gPlayer[targetid][pLoggedIn])
    {
        Hud_Notify(playerid, "error", "Get Here", "Target tidak ditemukan atau belum masuk kota.", 4000);
        return 1;
    }
    if (!Admin_CanActOn(playerid, targetid, false))
    {
        Admin_LogHierarchyDenied(playerid, targetid, "gethere");
        Hud_Notify(playerid, "error", "Get Here", "Tidak dapat menarik diri sendiri atau admin dengan level setara/lebih tinggi.", 4500);
        return 1;
    }
    if (gAdminState[targetid][asJailed])
    {
        Hud_Notify(playerid, "error", "Get Here", "Tidak dapat menarik pemain yang sedang berada di penjara admin.", 4000);
        return 1;
    }
    if (!Admin_CheckRateLimit(playerid, ADMIN_RL_ACTION, "gethere"))
    {
        return 1;
    }

    new Float:x, Float:y, Float:z;
    GetPlayerPos(playerid, x, y, z);
    SetPlayerInterior(targetid, GetPlayerInterior(playerid));
    SetPlayerVirtualWorld(targetid, GetPlayerVirtualWorld(playerid));
    SetPlayerPos(targetid, x + 1.5, y, z + 0.5);

    new msg[128], summary[144], targetName[MAX_PLAYER_NAME + 1];
    Player_GetRpName(targetid, targetName, sizeof(targetName));
    format(summary, sizeof(summary), "Menarik %s (%s) via /gethere", targetName, gPlayer[targetid][pAccountName]);
    Db_AuditLog("admin", "gethere", gPlayer[playerid][pUserId], gPlayer[playerid][pCharId],
        gPlayer[targetid][pUserId], gPlayer[targetid][pCharId], summary);

    format(msg, sizeof(msg), "Memindahkan %s (%d) ke posisi Anda.", targetName, targetid);
    Hud_Notify(playerid, "success", "Get Here", msg, 3500);
    Hud_Notify(targetid, "info", "Dipindahkan Admin", "Anda dipindahkan ke lokasi staf.", 4000);
    return 1;
}

// =========================================================================
// 9. /revive (Lv 1+)
// =========================================================================
CMD:revive(playerid, const params[])
{
    if (!Admin_HasActionPerm(playerid, ACT_HEAL_PLAYER))
    {
        Admin_LogAuthDenied(playerid, "cmd:revive");
        Hud_Notify(playerid, "error", "Revive", "Anda tidak memiliki izin (min. Helper / Level 1).", 4000);
        return 1;
    }

    new targetid;
    if (sscanf(params, "u", targetid))
    {
        targetid = playerid;
    }
    if (targetid == INVALID_PLAYER_ID || !IsPlayerConnected(targetid) || !gPlayer[targetid][pLoggedIn])
    {
        Hud_Notify(playerid, "error", "Revive", "Target tidak ditemukan atau belum masuk kota.", 4000);
        return 1;
    }
    if (!Admin_CheckRateLimit(playerid, ADMIN_RL_ACTION, "revive"))
    {
        return 1;
    }

    Needs_SetKnockdown(targetid, false);
    SetPlayerHealth(targetid, 100.0);
    gPlayer[targetid][pHealth] = 100.0;
    gPlayer[targetid][pHunger] = 100;
    gPlayer[targetid][pThirst] = 100;
    gPlayer[targetid][pStress] = 0;
    Hud_SyncPlayer(targetid, true);

    new summary[144], targetName[MAX_PLAYER_NAME + 1];
    Player_GetRpName(targetid, targetName, sizeof(targetName));
    format(summary, sizeof(summary), "Revive %s (%s)", targetName, gPlayer[targetid][pAccountName]);
    Db_AuditLog("admin", "revive", gPlayer[playerid][pUserId], gPlayer[playerid][pCharId],
        gPlayer[targetid][pUserId], gPlayer[targetid][pCharId], summary);

    Hud_Notify(playerid, "success", "Revive", "Target berhasil dipulihkan sepenuhnya.", 3500);
    if (targetid != playerid)
    {
        Hud_Notify(targetid, "success", "Dipulihkan", "Kondisi kesehatan Anda telah dipulihkan oleh admin.", 4000);
    }
    return 1;
}

// =========================================================================
// 10. /sethp (Lv 2+, hierarki ketat)
// =========================================================================
CMD:sethp(playerid, const params[])
{
    if (!Admin_HasActionPerm(playerid, ACT_SET_HP_NEEDS))
    {
        Admin_LogAuthDenied(playerid, "cmd:sethp");
        Hud_Notify(playerid, "error", "Set HP", "Anda tidak memiliki izin (min. Moderator / Level 2).", 4000);
        return 1;
    }

    new targetid, Float:hp;
    if (sscanf(params, "uf", targetid, hp))
    {
        Hud_Notify(playerid, "info", "Penggunaan", "/sethp [id/nama] [1-100]", 3500);
        return 1;
    }
    if (targetid == INVALID_PLAYER_ID || !IsPlayerConnected(targetid) || !gPlayer[targetid][pLoggedIn])
    {
        Hud_Notify(playerid, "error", "Set HP", "Target tidak ditemukan atau belum masuk kota.", 4000);
        return 1;
    }
    if (!Admin_CanActOn(playerid, targetid, true))
    {
        Admin_LogHierarchyDenied(playerid, targetid, "sethp");
        Hud_Notify(playerid, "error", "Set HP", "Tidak dapat mengubah HP admin dengan level setara atau lebih tinggi.", 4500);
        return 1;
    }
    if (!Admin_CheckRateLimit(playerid, ADMIN_RL_ACTION, "sethp"))
    {
        return 1;
    }

    if (hp < 1.0) hp = 1.0;
    if (hp > 100.0) hp = 100.0;

    if (hp >= 20.0 && gPlayer[targetid][pKnockedDown])
    {
        Needs_SetKnockdown(targetid, false);
    }
    gPlayer[targetid][pHealth] = hp;
    SetPlayerHealth(targetid, hp);
    Hud_SyncPlayer(targetid, false);

    new summary[144], msg[128], targetName[MAX_PLAYER_NAME + 1];
    Player_GetRpName(targetid, targetName, sizeof(targetName));
    format(summary, sizeof(summary), "Set HP %s menjadi %.1f", targetName, hp);
    Db_AuditLog("admin", "sethp", gPlayer[playerid][pUserId], gPlayer[playerid][pCharId],
        gPlayer[targetid][pUserId], gPlayer[targetid][pCharId], summary);

    format(msg, sizeof(msg), "HP %s diatur menjadi %.1f.", targetName, hp);
    Hud_Notify(playerid, "success", "Set HP", msg, 3500);
    return 1;
}

// =========================================================================
// 11. /setneeds (Lv 2+, hierarki ketat)
// =========================================================================
CMD:setneeds(playerid, const params[])
{
    if (!Admin_HasActionPerm(playerid, ACT_SET_HP_NEEDS))
    {
        Admin_LogAuthDenied(playerid, "cmd:setneeds");
        Hud_Notify(playerid, "error", "Set Needs", "Anda tidak memiliki izin (min. Moderator / Level 2).", 4000);
        return 1;
    }

    new targetid, hunger, thirst, stress;
    if (sscanf(params, "uiii", targetid, hunger, thirst, stress))
    {
        Hud_Notify(playerid, "info", "Penggunaan", "/setneeds [id/nama] [lapar 0-100] [haus 0-100] [stres 0-100]", 4500);
        return 1;
    }
    if (targetid == INVALID_PLAYER_ID || !IsPlayerConnected(targetid) || !gPlayer[targetid][pLoggedIn])
    {
        Hud_Notify(playerid, "error", "Set Needs", "Target tidak ditemukan atau belum masuk kota.", 4000);
        return 1;
    }
    if (!Admin_CanActOn(playerid, targetid, true))
    {
        Admin_LogHierarchyDenied(playerid, targetid, "setneeds");
        Hud_Notify(playerid, "error", "Set Needs", "Tidak dapat mengubah kebutuhan admin dengan level setara atau lebih tinggi.", 4500);
        return 1;
    }
    if (!Admin_CheckRateLimit(playerid, ADMIN_RL_ACTION, "setneeds"))
    {
        return 1;
    }

    if (hunger < 0) hunger = 0; else if (hunger > 100) hunger = 100;
    if (thirst < 0) thirst = 0; else if (thirst > 100) thirst = 100;
    if (stress < 0) stress = 0; else if (stress > 100) stress = 100;

    gPlayer[targetid][pHunger] = hunger;
    gPlayer[targetid][pThirst] = thirst;
    gPlayer[targetid][pStress] = stress;
    Hud_SyncPlayer(targetid, true);

    new summary[160], targetName[MAX_PLAYER_NAME + 1];
    Player_GetRpName(targetid, targetName, sizeof(targetName));
    format(summary, sizeof(summary), "Set needs %s (lapar:%d haus:%d stres:%d)", targetName, hunger, thirst, stress);
    Db_AuditLog("admin", "setneeds", gPlayer[playerid][pUserId], gPlayer[playerid][pCharId],
        gPlayer[targetid][pUserId], gPlayer[targetid][pCharId], summary);

    Hud_Notify(playerid, "success", "Set Needs", "Status lapar/haus/stres target diperbarui.", 3500);
    return 1;
}

// =========================================================================
// 12. /ban (Lv 2 <= 24 jam, Lv 3 <= 14 hari, Lv 4+ Permanen + re-check DB)
//     - 0 %s di SQL, waktu DB DATE_ADD(NOW(), INTERVAL %d MINUTE) / NULL
//     - Alasan wajib >= 10 karakter, konfirmasi 2 langkah untuk > 24 jam
// =========================================================================
public Admin_ExecuteBanNow(adminid, targetid, targetUserId, targetCharId, durationMinutes, const reason[])
{
    if (!IsPlayerConnected(adminid) || !IsPlayerConnected(targetid))
    {
        return 0;
    }

    new adminName[MAX_PLAYER_NAME + 1], targetName[MAX_PLAYER_NAME + 1], uname[MAX_PLAYER_NAME + 1];
    Player_GetRpName(adminid, adminName, sizeof(adminName));
    Player_GetRpName(targetid, targetName, sizeof(targetName));
    if (gPlayer[targetid][pAccountName][0] != '\0')
    {
        format(uname, sizeof(uname), "%s", gPlayer[targetid][pAccountName]);
    }
    else
    {
        GetPlayerName(targetid, uname, sizeof(uname));
    }

    if (Db_IsConnected())
    {
        new query[512];
        // Ban akun mengikat user_id & username (ip/serial NULL agar tidak mengunci jaringan bersama/localhost;
        // pemblokiran IP eksplisit menggunakan /banip Lv 4+).
        if (durationMinutes > 0)
        {
            mysql_format(
                gDbHandle, query, sizeof(query),
                "INSERT INTO bans (user_id, username, ip, serial, admin_user_id, admin_name, reason, expires_at, active) VALUES (NULLIF(%d, 0), '%e', NULL, NULL, NULLIF(%d, 0), '%e', '%e', DATE_ADD(NOW(), INTERVAL %d MINUTE), 1)",
                targetUserId, uname, gPlayer[adminid][pUserId], adminName, reason, durationMinutes
            );
        }
        else
        {
            mysql_format(
                gDbHandle, query, sizeof(query),
                "INSERT INTO bans (user_id, username, ip, serial, admin_user_id, admin_name, reason, expires_at, active) VALUES (NULLIF(%d, 0), '%e', NULL, NULL, NULLIF(%d, 0), '%e', '%e', NULL, 1)",
                targetUserId, uname, gPlayer[adminid][pUserId], adminName, reason
            );
        }
        mysql_tquery(gDbHandle, query);
    }

    new durLabel[32], summary[224], notice[192], fb[144];
    Admin_FormatDurationMinutes(durationMinutes, durLabel, sizeof(durLabel));
    format(summary, sizeof(summary), "Ban %s (%s) durasi %s oleh %s — Alasan: %s", targetName, uname, durLabel, adminName, reason);
    Db_AuditLog("admin", "ban", gPlayer[adminid][pUserId], gPlayer[adminid][pCharId], targetUserId, targetCharId, summary);

    format(notice, sizeof(notice), "%s memblokir %s (%s). Alasan: %s", adminName, targetName, durLabel, reason);
    Hud_NotifyAll("danger", "Ban Admin", notice, 6500);
    if (gPlayer[adminid][pAdminPanelOpen])
    {
        format(fb, sizeof(fb), "%s diblokir (%s).", targetName, durLabel);
        AdminPanel_SendFeedback(adminid, true, fb);
    }
    Admin_ScheduleKick(targetid);
    return 1;
}

CMD:ban(playerid, const params[])
{
    if (!Admin_HasActionPerm(playerid, ACT_BAN_24H))
    {
        Admin_LogAuthDenied(playerid, "cmd:ban");
        Hud_Notify(playerid, "error", "Ban Admin", "Anda tidak memiliki izin ban (min. Moderator / Level 2).", 4000);
        return 1;
    }

    new targetid, durToken[32], rawReason[ADMIN_REASON_MAX_LEN + 1];
    if (sscanf(params, "us[32]s[121]", targetid, durToken, rawReason))
    {
        Hud_Notify(playerid, "info", "Penggunaan", "/ban [id/nama] [2jam|8jam|1hari|2hari|1minggu|2minggu|permanen] [alasan min 10 kar]", 5000);
        return 1;
    }
    if (targetid == INVALID_PLAYER_ID || !IsPlayerConnected(targetid))
    {
        Hud_Notify(playerid, "error", "Ban Admin", "Pemain tujuan tidak ditemukan.", 4000);
        return 1;
    }
    if (!Admin_CanActOn(playerid, targetid, false))
    {
        Admin_LogHierarchyDenied(playerid, targetid, "ban");
        Hud_Notify(playerid, "error", "Ban Admin", "Tidak dapat memblokir diri sendiri atau admin dengan level setara/lebih tinggi.", 4500);
        return 1;
    }

    new minutes = 0;
    new durLabel[32];
    if (!Admin_ParseBanDuration(durToken, minutes, durLabel, sizeof(durLabel)))
    {
        Hud_Notify(playerid, "error", "Ban Admin", "Format durasi tidak valid. Contoh: 2jam, 8jam, 1hari, 2hari, 1minggu, 2minggu, permanen.", 4500);
        return 1;
    }

    new E_ADMIN_ACTION:reqAction = ACT_BAN_24H;
    if (minutes == 0 || minutes > ADMIN_BAN_MAX_MIN_LV3)
    {
        reqAction = ACT_BAN_PERM;
    }
    else if (minutes > ADMIN_BAN_MAX_MIN_LV2)
    {
        reqAction = ACT_BAN_14D;
    }

    if (!Admin_HasActionPerm(playerid, reqAction))
    {
        Admin_LogAuthDenied(playerid, "cmd:ban_duration", targetid);
        if (reqAction == ACT_BAN_PERM)
        {
            Hud_Notify(playerid, "error", "Ban Admin", "Ban permanen atau > 14 hari khusus Head Admin (Level 4+).", 4500);
        }
        else
        {
            Hud_Notify(playerid, "error", "Ban Admin", "Moderator (Level 2) hanya dapat ban maksimal 24 jam. Senior Admin (Level 3) maksimal 14 hari.", 4500);
        }
        return 1;
    }

    new cleanReason[ADMIN_REASON_MAX_LEN + 1];
    if (!Admin_ValidateReason(rawReason, cleanReason, sizeof(cleanReason)))
    {
        Hud_Notify(playerid, "error", "Ban Admin", "Alasan ban wajib diisi minimal 10 karakter (maksimal 120 karakter).", 4500);
        return 1;
    }
    if (!Admin_CheckRateLimit(playerid, ADMIN_RL_BAN, "ban"))
    {
        return 1;
    }

    new targetUserId = gPlayer[targetid][pUserId];
    new targetCharId = gPlayer[targetid][pCharId];
    new targetName[MAX_PLAYER_NAME + 1];
    Player_GetRpName(targetid, targetName, sizeof(targetName));

    // Ban > 24 jam (atau permanen) wajib konfirmasi 2 langkah
    if (minutes == 0 || minutes > ADMIN_BAN_CONFIRM_MIN)
    {
        new prompt[192];
        format(prompt, sizeof(prompt), "Ban %s (%d) durasi %s — Alasan: %s", targetName, targetid, durLabel, cleanReason);
        if (!Admin_ConsumeOrArmConfirm(playerid, ADMIN_PEND_BAN, targetid, targetCharId, targetUserId, minutes, cleanReason, prompt))
        {
            return 1;
        }
    }

    // Aksi Lv 4+ (ban permanen / > 14 hari) WAJIB re-verifikasi users.role dari DB (async)
    if (gAdminActionNeedsDbCheck[reqAction])
    {
        Admin_BeginDbRoleVerify(playerid, reqAction, ADMIN_PEND_BAN, targetid, targetCharId, targetUserId, minutes, cleanReason);
        return 1;
    }

    Admin_ExecuteBanNow(playerid, targetid, targetUserId, targetCharId, minutes, cleanReason);
    return 1;
}

// =========================================================================
// 13. /setmoney (Lv 5 users.role=5, re-check DB, cap $50jt, konfirmasi, Econ_*)
// =========================================================================
CMD:setmoney(playerid, const params[])
{
    if (!Admin_HasActionPerm(playerid, ACT_MONEY_ADJUST))
    {
        Admin_LogAuthDenied(playerid, "cmd:setmoney");
        Hud_Notify(playerid, "error", "Set Money", "Perintah ini khusus Owner terautentikasi (users.role = 5). RCON polos tidak diizinkan.", 4500);
        return 1;
    }

    new targetid, amount, rawReason[ADMIN_REASON_MAX_LEN + 1];
    if (sscanf(params, "uis[121]", targetid, amount, rawReason))
    {
        Hud_Notify(playerid, "info", "Penggunaan", "/setmoney [id/nama] [jumlah 0-50000000] [alasan min 10 karakter]", 4500);
        return 1;
    }
    if (targetid == INVALID_PLAYER_ID || !IsPlayerConnected(targetid) || !gPlayer[targetid][pLoggedIn])
    {
        Hud_Notify(playerid, "error", "Set Money", "Target tidak ditemukan atau belum masuk kota.", 4000);
        return 1;
    }
    if (amount < 0 || amount > ADMIN_MAX_SETMONEY_CAP)
    {
        Hud_Notify(playerid, "error", "Set Money", "Batas /setmoney per aksi adalah $0 hingga $50.000.000.", 4500);
        return 1;
    }

    new cleanReason[ADMIN_REASON_MAX_LEN + 1];
    if (!Admin_ValidateReason(rawReason, cleanReason, sizeof(cleanReason)))
    {
        Hud_Notify(playerid, "error", "Set Money", "Alasan /setmoney wajib diisi minimal 10 karakter.", 4500);
        return 1;
    }
    if (!Admin_CheckRateLimit(playerid, ADMIN_RL_HEAVY, "setmoney"))
    {
        return 1;
    }

    new targetName[MAX_PLAYER_NAME + 1], prompt[192];
    Player_GetRpName(targetid, targetName, sizeof(targetName));
    format(prompt, sizeof(prompt), "Set uang tunai %s (%d) menjadi $%d — Alasan: %s", targetName, targetid, amount, cleanReason);
    if (!Admin_ConsumeOrArmConfirm(playerid, ADMIN_PEND_SETMONEY, targetid, gPlayer[targetid][pCharId], gPlayer[targetid][pUserId], amount, cleanReason, prompt))
    {
        return 1;
    }

    Admin_BeginDbRoleVerify(playerid, ACT_MONEY_ADJUST, ADMIN_PEND_SETMONEY, targetid, gPlayer[targetid][pCharId], gPlayer[targetid][pUserId], amount, cleanReason);
    return 1;
}

// =========================================================================
// 14. /givemoney (Lv 5 users.role=5, re-check DB, cap +/-$10jt, konfirmasi, Econ_*)
// =========================================================================
CMD:givemoney(playerid, const params[])
{
    if (!Admin_HasActionPerm(playerid, ACT_MONEY_ADJUST))
    {
        Admin_LogAuthDenied(playerid, "cmd:givemoney");
        Hud_Notify(playerid, "error", "Give Money", "Perintah ini khusus Owner terautentikasi (users.role = 5). RCON polos tidak diizinkan.", 4500);
        return 1;
    }

    new targetid, delta, rawReason[ADMIN_REASON_MAX_LEN + 1];
    if (sscanf(params, "uis[121]", targetid, delta, rawReason))
    {
        Hud_Notify(playerid, "info", "Penggunaan", "/givemoney [id/nama] [jumlah +/-10000000] [alasan min 10 karakter]", 4500);
        return 1;
    }
    if (targetid == INVALID_PLAYER_ID || !IsPlayerConnected(targetid) || !gPlayer[targetid][pLoggedIn])
    {
        Hud_Notify(playerid, "error", "Give Money", "Target tidak ditemukan atau belum masuk kota.", 4000);
        return 1;
    }
    if (delta == 0 || delta < -ADMIN_MAX_GIVEMONEY_DELTA || delta > ADMIN_MAX_GIVEMONEY_DELTA)
    {
        Hud_Notify(playerid, "error", "Give Money", "Batas /givemoney per aksi adalah -$10.000.000 hingga +$10.000.000 (tidak 0).", 4500);
        return 1;
    }

    new cleanReason[ADMIN_REASON_MAX_LEN + 1];
    if (!Admin_ValidateReason(rawReason, cleanReason, sizeof(cleanReason)))
    {
        Hud_Notify(playerid, "error", "Give Money", "Alasan /givemoney wajib diisi minimal 10 karakter.", 4500);
        return 1;
    }
    if (!Admin_CheckRateLimit(playerid, ADMIN_RL_HEAVY, "givemoney"))
    {
        return 1;
    }

    new targetName[MAX_PLAYER_NAME + 1], prompt[192];
    Player_GetRpName(targetid, targetName, sizeof(targetName));
    format(prompt, sizeof(prompt), "Ubah uang tunai %s (%d) sebesar %+d — Alasan: %s", targetName, targetid, delta, cleanReason);
    if (!Admin_ConsumeOrArmConfirm(playerid, ADMIN_PEND_GIVEMONEY, targetid, gPlayer[targetid][pCharId], gPlayer[targetid][pUserId], delta, cleanReason, prompt))
    {
        return 1;
    }

    Admin_BeginDbRoleVerify(playerid, ACT_MONEY_ADJUST, ADMIN_PEND_GIVEMONEY, targetid, gPlayer[targetid][pCharId], gPlayer[targetid][pUserId], delta, cleanReason);
    return 1;
}

// =========================================================================
// 15. /makeadmin (Lv 5 users.role=5, re-check DB, level 0..4, konfirmasi 2 langkah)
// =========================================================================
public Admin_ExecuteMakeAdminNow(adminid, targetid, targetUserId, targetCharId, newLevel, const reason[])
{
    if (!IsPlayerConnected(adminid) || !IsPlayerConnected(targetid) || gPlayer[targetid][pUserId] != targetUserId)
    {
        return 0;
    }

    new oldLevel = Admin_GetLevel(targetid);
    gPlayer[targetid][pAdminLevel] = newLevel;

    if (Db_IsConnected() && targetUserId > 0)
    {
        new query[160];
        if (newLevel < gAdminActionMinLevel[ACT_AHIDE_STAFF])
        {
            mysql_format(gDbHandle, query, sizeof(query), "UPDATE users SET role=%d, admin_hidden=0 WHERE id=%d", newLevel, targetUserId);
        }
        else
        {
            mysql_format(gDbHandle, query, sizeof(query), "UPDATE users SET role=%d WHERE id=%d", newLevel, targetUserId);
        }
        mysql_tquery(gDbHandle, query);
    }

    Admin_OnLevelChanged(targetid, oldLevel, newLevel);

    new rankName[33], adminName[MAX_PLAYER_NAME + 1], targetName[MAX_PLAYER_NAME + 1];
    Admin_GetRankName(newLevel, rankName, sizeof(rankName));
    Player_GetRpName(adminid, adminName, sizeof(adminName));
    Player_GetRpName(targetid, targetName, sizeof(targetName));

    new summary[224], msg[160];
    format(summary, sizeof(summary), "MakeAdmin akun '%s' (%s) Lv %d -> Lv %d (%s) oleh %s — Alasan: %s",
        gPlayer[targetid][pAccountName], targetName, oldLevel, newLevel, rankName, adminName, reason);
    Db_AuditLog("admin", "makeadmin", gPlayer[adminid][pUserId], gPlayer[adminid][pCharId], targetUserId, targetCharId, summary);

    format(msg, sizeof(msg), "Role admin akun %s diubah menjadi Level %d (%s).", gPlayer[targetid][pAccountName], newLevel, rankName);
    Hud_Notify(adminid, "success", "Set Level Admin", msg, 4500);
    if (gPlayer[adminid][pAdminPanelOpen])
    {
        AdminPanel_SendFeedback(adminid, true, msg);
        AdminPanel_SendPlayers(adminid);
        AdminPanel_SendPlayerInfo(adminid, targetid, targetCharId);
    }
    format(msg, sizeof(msg), "Level admin Anda telah diubah menjadi Level %d (%s) oleh %s.", newLevel, rankName, adminName);
    Hud_Notify(targetid, "info", "Level Admin", msg, 5500);
    return 1;
}

CMD:makeadmin(playerid, const params[])
{
    if (!Admin_HasActionPerm(playerid, ACT_SET_ADMIN))
    {
        Admin_LogAuthDenied(playerid, "cmd:makeadmin");
        Hud_Notify(playerid, "error", "Make Admin", "Perintah ini khusus Owner terautentikasi (users.role = 5). RCON polos tidak diizinkan.", 4500);
        return 1;
    }

    new targetid, level, rawReason[ADMIN_REASON_MAX_LEN + 1];
    if (sscanf(params, "uis[121]", targetid, level, rawReason))
    {
        Hud_Notify(playerid, "info", "Penggunaan", "/makeadmin [id/nama] [level 0-4] [alasan min 10 karakter]", 4500);
        return 1;
    }
    if (targetid == INVALID_PLAYER_ID || !IsPlayerConnected(targetid) || !gPlayer[targetid][pAccountAuthed] || gPlayer[targetid][pUserId] <= 0)
    {
        Hud_Notify(playerid, "error", "Make Admin", "Target belum terhubung atau belum masuk dengan akun database.", 4000);
        return 1;
    }
    if (!Admin_CanActOn(playerid, targetid, false))
    {
        Admin_LogHierarchyDenied(playerid, targetid, "makeadmin");
        Hud_Notify(playerid, "error", "Make Admin", "Tidak dapat mengubah level diri sendiri atau sesama/di atas level Anda.", 4500);
        return 1;
    }
    if (level < 0 || level > 4)
    {
        Hud_Notify(playerid, "error", "Make Admin", "Level admin melalui /makeadmin hanya 0 hingga 4. Penetapan Owner (5) hanya lewat bootstrap root DB.", 4500);
        return 1;
    }

    new cleanReason[ADMIN_REASON_MAX_LEN + 1];
    if (!Admin_ValidateReason(rawReason, cleanReason, sizeof(cleanReason)))
    {
        Hud_Notify(playerid, "error", "Make Admin", "Alasan /makeadmin wajib diisi minimal 10 karakter.", 4500);
        return 1;
    }
    if (!Admin_CheckRateLimit(playerid, ADMIN_RL_HEAVY, "makeadmin"))
    {
        return 1;
    }

    new rankName[33], prompt[192];
    Admin_GetRankName(level, rankName, sizeof(rankName));
    format(prompt, sizeof(prompt), "Ubah role akun %s menjadi Lv %d (%s) — Alasan: %s", gPlayer[targetid][pAccountName], level, rankName, cleanReason);
    if (!Admin_ConsumeOrArmConfirm(playerid, ADMIN_PEND_MAKEADMIN, targetid, gPlayer[targetid][pCharId], gPlayer[targetid][pUserId], level, cleanReason, prompt))
    {
        return 1;
    }

    Admin_BeginDbRoleVerify(playerid, ACT_SET_ADMIN, ADMIN_PEND_MAKEADMIN, targetid, gPlayer[targetid][pCharId], gPlayer[targetid][pUserId], level, cleanReason);
    return 1;
}
