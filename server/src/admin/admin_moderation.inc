#if defined _SRC_ADMIN_MODERATION_INC
    #endinput
#endif
#define _SRC_ADMIN_MODERATION_INC

// Modul Moderasi Admin (Irisan 3 — menggunakan tabel migrasi 003c2_admin_moderation.sql):
//   - Cek ban 3 titik (#1 OnPlayerConnect, #2 auth_system, #3 char_system) + capture GPCI
//   - Ban bertingkat (Lv 2 <= 24 jam, Lv 3 <= 14 hari, Lv 4+ Permanen + re-check DB), /oban, /banip, /unban, /unbanip
//   - Warn persisten (player_warns): /owarn, /unwarn, /awarn, /clearwarn (semua soft-revoke UPDATE, 0 DELETE)
//   - Player Notes (player_notes): tambah Lv 1+, arsip/revoke Lv 3+ (soft-revoke UPDATE, 0 DELETE)
//   - Jail & Mute persisten 1 sumber waktu DB (DATETIME / NOW() / TIMESTAMPDIFF, 0 gettime() Pawn)
//   - Privasi IDs (IP & GPCI): khusus Lv 5 users.role=5 + re-check DB async + audit view_identifiers (0 IP mentah di summary)
//   - Offline hierarchy check (A-18) untuk /ojail, /owarn, /oban
//   - Nol %s di mysql_format, nol mysql_query sinkron, nol DELETE pada tabel terlindungi.

forward OnAdminConnectBanChecked(playerid, seq);
forward OnAdminUnbanLookup(adminid, seq, bool:fromPanel, const reason[]);
forward OnAdminUnwarnLookup(adminid, seq, bool:fromPanel, const reason[]);
forward OnAdminAwarnLoaded(adminid, seq, const targetName[]);
forward OnAdminOfflineBanLookup(adminid, seq, durationMinutes, const reason[]);
forward OnAdminOfflineWarnLookup(adminid, seq, const reason[]);
forward OnAdminOfflineJailLookup(adminid, seq, totalSeconds, const reason[]);
forward OnAdminViewIdsUserLoaded(adminid, seq, targetid, targetUserId, targetCharId);
forward OnAdminViewIdsAltsLoaded(adminid, seq, targetid, targetUserId, targetCharId, const discordId[], const joinDate[], const liveIp[], const liveSerial[]);
forward OnAdminAkaLoaded(adminid, seq, const headerLabel[]);
forward OnAdminCheckAkunLoaded(adminid, seq, const username[]);
forward OnAdminOstatsLoaded(adminid, seq, const charName[]);
forward OnAdminModSecondTick();
forward Veh_OnSecondTick();

// =========================================================================
// 1. Titik Cek Ban #1 (OnPlayerConnect) & Capture Serial GPCI
// =========================================================================
stock AdminMod_OnPlayerConnect(playerid)
{
    gAdminState[playerid][asSerial][0] = '\0';
    GPCI(playerid, gAdminState[playerid][asSerial], 65);

    if (!Db_IsConnected())
    {
        return 0;
    }

    new ip[45], name[MAX_PLAYER_NAME + 1];
    GetPlayerIp(playerid, ip, sizeof(ip));
    GetPlayerName(playerid, name, sizeof(name));

    // Titik Cek Ban #1: hanya blokir IP ban eksplisit (user_id IS NULL AND ip) atau username akun terban.
    // Ban akun biasa (user_id != NULL) tidak memblokir pengguna lain di jaringan/localhost yang sama.
    new query[512];
    mysql_format(
        gDbHandle, query, sizeof(query),
        "SELECT reason, admin_name, IFNULL(DATE_FORMAT(expires_at, '%%Y-%%m-%%d %%H:%%i'), 'Permanen') AS exp_str " \
        "FROM bans WHERE active = 1 AND (expires_at IS NULL OR expires_at > NOW()) " \
        "AND ((user_id IS NULL AND ip = '%e') OR username = '%e') ORDER BY id DESC LIMIT 1",
        ip, name
    );
    mysql_tquery(gDbHandle, query, "OnAdminConnectBanChecked", "ii", playerid, gAdminState[playerid][asSessionSeq]);
    return 1;
}

public OnAdminConnectBanChecked(playerid, seq)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS || !IsPlayerConnected(playerid) || gAdminState[playerid][asSessionSeq] != seq)
    {
        return 1;
    }
    if (cache_num_rows() == 0)
    {
        return 1;
    }

    new reason[160], adminName[25], expStr[32], msg[256];
    cache_get_value_name(0, "reason", reason, sizeof(reason));
    cache_get_value_name(0, "admin_name", adminName, sizeof(adminName));
    cache_get_value_name(0, "exp_str", expStr, sizeof(expStr));

    format(msg, sizeof(msg), "[BAN] Akses ditolak oleh %s (%s). Alasan: %s", adminName, expStr, reason);
    SendClientMessage(playerid, COLOR_ERROR, msg);
    Admin_ScheduleKick(playerid);
    return 1;
}

// =========================================================================
// 2. Pembantu Jail & Mute (1 Sumber Waktu DB — Nol gettime() Pawn)
//    Mendukung durasi kustom menit & detik (DATE_ADD(NOW(), INTERVAL %d SECOND))
// =========================================================================
stock AdminMod_FormatDurationSec(totalSec, dest[], len)
{
    if (totalSec <= 0)
    {
        format(dest, len, "0 detik");
        return;
    }
    new hrs = totalSec / 3600;
    new mins = (totalSec % 3600) / 60;
    new secs = totalSec % 60;
    if (hrs > 0)
    {
        if (mins > 0 && secs > 0) format(dest, len, "%d jam %d mnt %d dtk", hrs, mins, secs);
        else if (mins > 0) format(dest, len, "%d jam %d menit", hrs, mins);
        else if (secs > 0) format(dest, len, "%d jam %d detik", hrs, secs);
        else format(dest, len, "%d jam", hrs);
    }
    else if (mins > 0)
    {
        if (secs > 0) format(dest, len, "%d menit %d detik", mins, secs);
        else format(dest, len, "%d menit", mins);
    }
    else
    {
        format(dest, len, "%d detik", secs);
    }
}

stock bool:AdminMod_ParseDurationSeconds(const token[], &outSec)
{
    outSec = 0;
    new clean[28];
    if (!Admin_SanitizeText(token, clean, sizeof(clean), 1, 24))
    {
        return false;
    }

    new len = strlen(clean);
    new i = 0;
    new total = 0;
    new bool:hasUnit = false;

    while (i < len)
    {
        if (clean[i] < '0' || clean[i] > '9')
        {
            return false;
        }
        new num = 0;
        new digits = 0;
        while (i < len && clean[i] >= '0' && clean[i] <= '9')
        {
            num = num * 10 + (clean[i] - '0');
            digits++;
            i++;
            if (digits > 6) return false;
        }
        if (i >= len)
        {
            if (hasUnit) return false;
            total += num * 60;
            break;
        }

        new uStart = i;
        while (i < len && ((clean[i] >= 'a' && clean[i] <= 'z') || (clean[i] >= 'A' && clean[i] <= 'Z')))
        {
            i++;
        }
        new unit[12];
        strmid(unit, clean, uStart, i, sizeof(unit));
        hasUnit = true;

        if (!strcmp(unit, "j", true) || !strcmp(unit, "h", true) || !strcmp(unit, "jam", true))
        {
            total += num * 3600;
        }
        else if (!strcmp(unit, "m", true) || !strcmp(unit, "min", true) || !strcmp(unit, "mnt", true) || !strcmp(unit, "menit", true))
        {
            total += num * 60;
        }
        else if (!strcmp(unit, "d", true) || !strcmp(unit, "s", true) || !strcmp(unit, "dtk", true) || !strcmp(unit, "detik", true) || !strcmp(unit, "sec", true))
        {
            total += num;
        }
        else
        {
            return false;
        }
    }

    if (total <= 0) return false;
    outSec = total;
    return true;
}

stock AdminMod_ApplyJailPosition(playerid)
{
    if (!IsPlayerConnected(playerid) || !gPlayer[playerid][pLoggedIn])
    {
        return 0;
    }
    if (IsPlayerInAnyVehicle(playerid))
    {
        RemovePlayerFromVehicle(playerid);
    }
    SetPlayerInterior(playerid, ADMIN_JAIL_INTERIOR);
    SetPlayerVirtualWorld(playerid, ADMIN_JAIL_VW_BASE + playerid);
    SetPlayerPos(playerid, ADMIN_JAIL_POS_X, ADMIN_JAIL_POS_Y, ADMIN_JAIL_POS_Z);
    SetPlayerFacingAngle(playerid, ADMIN_JAIL_POS_A);
    SetCameraBehindPlayer(playerid);
    return 1;
}

stock AdminMod_ReleaseFromJail(playerid, bool:notifyPlayer)
{
    if (!IsPlayerConnected(playerid))
    {
        return 0;
    }
    gAdminState[playerid][asJailed] = false;
    gAdminState[playerid][asJailRemSec] = 0;
    gAdminState[playerid][asJailReason][0] = '\0';

    if (Db_IsConnected() && gPlayer[playerid][pCharId] > 0)
    {
        new q[192];
        mysql_format(gDbHandle, q, sizeof(q),
            "UPDATE characters SET jail_until = 0, jail_expires_at = NULL, jail_reason = NULL, jail_by_user_id = NULL WHERE id = %d",
            gPlayer[playerid][pCharId]);
        mysql_tquery(gDbHandle, q);
    }

    if (gPlayer[playerid][pLoggedIn] && !Admin_IsSpectating(playerid))
    {
        SetPlayerInterior(playerid, 0);
        SetPlayerVirtualWorld(playerid, 0);
        SetPlayerPos(playerid, ADMIN_JAIL_RELEASE_X, ADMIN_JAIL_RELEASE_Y, ADMIN_JAIL_RELEASE_Z);
        SetPlayerFacingAngle(playerid, ADMIN_JAIL_RELEASE_A);
        SetCameraBehindPlayer(playerid);
    }

    if (notifyPlayer)
    {
        Hud_Notify(playerid, "success", "Bebas Penjara", "Masa hukuman penjara admin telah selesai. Anda dibebaskan di depan LSPD.", 5000);
    }
    return 1;
}

stock AdminMod_ClearMuteState(playerid, bool:notifyPlayer)
{
    if (!IsPlayerConnected(playerid))
    {
        return 0;
    }
    gAdminState[playerid][asMuted] = false;
    gAdminState[playerid][asMuteRemSec] = 0;
    gAdminState[playerid][asMuteReason][0] = '\0';

    if (Db_IsConnected() && gPlayer[playerid][pCharId] > 0)
    {
        new q[160];
        mysql_format(gDbHandle, q, sizeof(q),
            "UPDATE characters SET mute_expires_at = NULL, mute_reason = NULL, mute_by_user_id = NULL WHERE id = %d",
            gPlayer[playerid][pCharId]);
        mysql_tquery(gDbHandle, q);
    }

    if (notifyPlayer)
    {
        Hud_Notify(playerid, "success", "Mute Berakhir", "Masa pembisuan berakhir. Anda kini dapat berbicara kembali.", 4500);
    }
    return 1;
}

public OnAdminModSecondTick()
{
    for (new idx = 0; idx < gConnectedCount; idx++)
    {
        new p = gConnectedPlayers[idx];
        if (!IsPlayerConnected(p) || !gPlayer[p][pLoggedIn])
        {
            continue;
        }

        if (gAdminState[p][asJailed])
        {
            if (gAdminState[p][asJailRemSec] > 0)
            {
                gAdminState[p][asJailRemSec]--;
                if (gAdminState[p][asJailRemSec] <= 0)
                {
                    AdminMod_ReleaseFromJail(p, true);
                }
                else if (!Admin_IsSpectating(p) && GetPlayerVirtualWorld(p) != (ADMIN_JAIL_VW_BASE + p))
                {
                    AdminMod_ApplyJailPosition(p);
                }
            }
            else
            {
                AdminMod_ReleaseFromJail(p, true);
            }
        }

        if (gAdminState[p][asMuted])
        {
            if (gAdminState[p][asMuteRemSec] > 0)
            {
                gAdminState[p][asMuteRemSec]--;
                if (gAdminState[p][asMuteRemSec] <= 0)
                {
                    AdminMod_ClearMuteState(p, true);
                }
            }
            else
            {
                AdminMod_ClearMuteState(p, true);
            }
        }
    }
    AdminTools_SecondTick();
    Veh_OnSecondTick();
    CallLocalFunction("Job_OnSecondTick", "");
    CallLocalFunction("Faction_OnSecondTick", "");
    CallLocalFunction("Lifestyle_OnSecondTick", "");
    CallLocalFunction("Prop_OnSecondTick", "");
    CallLocalFunction("CarSteal_OnSecondTick", "");

    static sReportTimeoutTick = 0;
    sReportTimeoutTick++;
    if (sReportTimeoutTick >= 30)
    {
        sReportTimeoutTick = 0;
        AdminReports_CheckTimeoutTick();
    }
    return 1;
}

// =========================================================================
// 3. Aksi Jail / Unjail & Mute / Unmute (Durasi Detik + Jam DB)
// =========================================================================
stock bool:AdminMod_DoJail(adminid, targetid, totalSeconds, const rawReason[], bool:fromPanel = false)
{
    if (!Admin_HasActionPerm(adminid, ACT_JAIL))
    {
        Admin_LogAuthDenied(adminid, "jail", targetid);
        if (!fromPanel) Hud_Notify(adminid, "error", "Jail", "Anda tidak memiliki izin jail (min. Moderator / Level 2).", 4000);
        if (fromPanel) AdminPanel_SendFeedback(adminid, false, "Izin jail khusus Moderator (Level 2+).");
        return false;
    }
    if (targetid == INVALID_PLAYER_ID || !IsPlayerConnected(targetid) || !gPlayer[targetid][pLoggedIn] || gPlayer[targetid][pCharId] <= 0)
    {
        if (!fromPanel) Hud_Notify(adminid, "error", "Jail", "Target tidak ditemukan atau belum masuk kota.", 4000);
        if (fromPanel) AdminPanel_SendFeedback(adminid, false, "Target tidak ditemukan atau belum masuk kota.");
        return false;
    }
    if (!Admin_CanActOn(adminid, targetid, false))
    {
        Admin_LogHierarchyDenied(adminid, targetid, "jail");
        if (!fromPanel) Hud_Notify(adminid, "error", "Jail", "Tidak dapat memenjarakan diri sendiri atau admin setara/lebih tinggi.", 4000);
        if (fromPanel) AdminPanel_SendFeedback(adminid, false, "Tidak dapat memenjarakan diri sendiri atau admin setara/lebih tinggi.");
        return false;
    }
    if (totalSeconds < ADMIN_JAIL_MIN_SEC || totalSeconds > ADMIN_JAIL_MAX_SEC)
    {
        if (!fromPanel) Hud_Notify(adminid, "error", "Jail", "Durasi jail harus antara 10 detik hingga 24 jam (1440 menit).", 4500);
        if (fromPanel) AdminPanel_SendFeedback(adminid, false, "Durasi jail harus antara 10 detik hingga 24 jam.");
        return false;
    }

    new cleanReason[ADMIN_REASON_MAX_LEN + 1];
    if (!Admin_ValidateReason(rawReason, cleanReason, sizeof(cleanReason)))
    {
        if (!fromPanel) Hud_Notify(adminid, "error", "Jail", "Alasan jail wajib diisi minimal 10 karakter.", 4000);
        if (fromPanel) AdminPanel_SendFeedback(adminid, false, "Alasan jail wajib diisi minimal 10 karakter.");
        return false;
    }
    if (!Admin_CheckRateLimit(adminid, ADMIN_RL_ACTION, "jail"))
    {
        if (fromPanel) AdminPanel_SendFeedback(adminid, false, "Terlalu cepat! Tunggu sesaat.");
        return false;
    }

    if (Admin_IsSpectating(targetid))
    {
        Admin_StopSpectate(targetid, "Dihentikan karena karakter dimasukkan ke penjara admin.", false);
    }

    gAdminState[targetid][asJailed] = true;
    gAdminState[targetid][asJailRemSec] = totalSeconds;
    format(gAdminState[targetid][asJailReason], 161, "%s", cleanReason);

    if (Db_IsConnected())
    {
        new q[512];
        mysql_format(gDbHandle, q, sizeof(q),
            "UPDATE characters SET jail_expires_at = DATE_ADD(NOW(), INTERVAL %d SECOND), " \
            "jail_until = UNIX_TIMESTAMP(DATE_ADD(NOW(), INTERVAL %d SECOND)), " \
            "jail_reason = '%e', jail_by_user_id = NULLIF(%d, 0) WHERE id = %d",
            totalSeconds, totalSeconds, cleanReason, gPlayer[adminid][pUserId], gPlayer[targetid][pCharId]);
        mysql_tquery(gDbHandle, q);
    }

    AdminMod_ApplyJailPosition(targetid);

    new adminName[MAX_PLAYER_NAME + 1], targetName[MAX_PLAYER_NAME + 1], durStr[40];
    new summary[224], notice[192], fb[160];
    Player_GetRpName(adminid, adminName, sizeof(adminName));
    Player_GetRpName(targetid, targetName, sizeof(targetName));
    AdminMod_FormatDurationSec(totalSeconds, durStr, sizeof(durStr));

    format(summary, sizeof(summary), "Jail %s (%s) selama %s oleh %s — Alasan: %s",
        targetName, gPlayer[targetid][pAccountName], durStr, adminName, cleanReason);
    Db_AuditLog("admin", "jail", gPlayer[adminid][pUserId], gPlayer[adminid][pCharId],
        gPlayer[targetid][pUserId], gPlayer[targetid][pCharId], summary);

    format(notice, sizeof(notice), "%s memasukkan %s ke penjara (%s). Alasan: %s",
        adminName, targetName, durStr, cleanReason);
    Hud_NotifyAll("danger", "Penjara Admin", notice, 6000);

    if (fromPanel)
    {
        format(fb, sizeof(fb), "%s (%d) dipenjara selama %s (waktu DB).", targetName, targetid, durStr);
        AdminPanel_SendFeedback(adminid, true, fb);
    }
    return true;
}

stock bool:AdminMod_DoUnjail(adminid, targetid, const rawReason[], bool:fromPanel = false)
{
    if (!Admin_HasActionPerm(adminid, ACT_JAIL))
    {
        Admin_LogAuthDenied(adminid, "unjail", targetid);
        if (!fromPanel) Hud_Notify(adminid, "error", "Unjail", "Anda tidak memiliki izin unjail (min. Moderator / Level 2).", 4000);
        if (fromPanel) AdminPanel_SendFeedback(adminid, false, "Izin unjail khusus Moderator (Level 2+).");
        return false;
    }
    if (targetid == INVALID_PLAYER_ID || !IsPlayerConnected(targetid) || !gPlayer[targetid][pLoggedIn])
    {
        if (!fromPanel) Hud_Notify(adminid, "error", "Unjail", "Target tidak ditemukan atau belum masuk kota.", 4000);
        if (fromPanel) AdminPanel_SendFeedback(adminid, false, "Target tidak ditemukan.");
        return false;
    }
    if (!gAdminState[targetid][asJailed])
    {
        if (!fromPanel) Hud_Notify(adminid, "info", "Unjail", "Target tidak sedang berada di penjara admin.", 3500);
        if (fromPanel) AdminPanel_SendFeedback(adminid, false, "Target tidak sedang dipenjara.");
        return false;
    }
    new cleanReason[ADMIN_REASON_MAX_LEN + 1];
    if (!Admin_ValidateReason(rawReason, cleanReason, sizeof(cleanReason)))
    {
        if (!fromPanel) Hud_Notify(adminid, "error", "Unjail", "Alasan unjail wajib diisi minimal 10 karakter.", 4000);
        if (fromPanel) AdminPanel_SendFeedback(adminid, false, "Alasan unjail wajib diisi minimal 10 karakter.");
        return false;
    }
    if (!Admin_CheckRateLimit(adminid, ADMIN_RL_ACTION, "unjail"))
    {
        if (fromPanel) AdminPanel_SendFeedback(adminid, false, "Terlalu cepat! Tunggu sesaat.");
        return false;
    }

    AdminMod_ReleaseFromJail(targetid, false);

    new adminName[MAX_PLAYER_NAME + 1], targetName[MAX_PLAYER_NAME + 1], summary[224], msg[160];
    Player_GetRpName(adminid, adminName, sizeof(adminName));
    Player_GetRpName(targetid, targetName, sizeof(targetName));

    format(summary, sizeof(summary), "Unjail %s (%s) oleh %s — Alasan: %s",
        targetName, gPlayer[targetid][pAccountName], adminName, cleanReason);
    Db_AuditLog("admin", "unjail", gPlayer[adminid][pUserId], gPlayer[adminid][pCharId],
        gPlayer[targetid][pUserId], gPlayer[targetid][pCharId], summary);

    format(msg, sizeof(msg), "%s dibebaskan dari penjara admin.", targetName);
    Hud_Notify(adminid, "success", "Unjail", msg, 4000);
    Hud_Notify(targetid, "success", "Bebas Penjara", "Anda dibebaskan lebih awal dari penjara admin.", 4500);
    if (fromPanel) AdminPanel_SendFeedback(adminid, true, msg);
    return true;
}

stock bool:AdminMod_DoMute(adminid, targetid, totalSeconds, const rawReason[], bool:fromPanel = false)
{
    if (!Admin_HasActionPerm(adminid, ACT_MUTE))
    {
        Admin_LogAuthDenied(adminid, "mute", targetid);
        if (!fromPanel) Hud_Notify(adminid, "error", "Mute", "Anda tidak memiliki izin mute (min. Helper / Level 1).", 4000);
        if (fromPanel) AdminPanel_SendFeedback(adminid, false, "Anda tidak memiliki izin mute.");
        return false;
    }
    if (targetid == INVALID_PLAYER_ID || !IsPlayerConnected(targetid) || !gPlayer[targetid][pLoggedIn] || gPlayer[targetid][pCharId] <= 0)
    {
        if (!fromPanel) Hud_Notify(adminid, "error", "Mute", "Target tidak ditemukan atau belum masuk kota.", 4000);
        if (fromPanel) AdminPanel_SendFeedback(adminid, false, "Target tidak ditemukan.");
        return false;
    }
    if (!Admin_CanActOn(adminid, targetid, false))
    {
        Admin_LogHierarchyDenied(adminid, targetid, "mute");
        if (!fromPanel) Hud_Notify(adminid, "error", "Mute", "Tidak dapat membisukan diri sendiri atau admin setara/lebih tinggi.", 4000);
        if (fromPanel) AdminPanel_SendFeedback(adminid, false, "Tidak dapat membisukan diri sendiri atau admin setara/lebih tinggi.");
        return false;
    }

    new maxSec = (Admin_GetLevel(adminid) >= 2) ? ADMIN_MUTE_MAX_SEC_LV2 : ADMIN_MUTE_MAX_SEC_LV1;
    if (totalSeconds < ADMIN_MUTE_MIN_SEC || totalSeconds > maxSec)
    {
        new err[128], maxStr[40];
        AdminMod_FormatDurationSec(maxSec, maxStr, sizeof(maxStr));
        format(err, sizeof(err), "Batas durasi mute untuk level Anda adalah 10 detik hingga %s.", maxStr);
        if (!fromPanel) Hud_Notify(adminid, "error", "Mute", err, 4500);
        if (fromPanel) AdminPanel_SendFeedback(adminid, false, err);
        return false;
    }

    new cleanReason[ADMIN_REASON_MAX_LEN + 1];
    if (!Admin_ValidateReason(rawReason, cleanReason, sizeof(cleanReason)))
    {
        if (!fromPanel) Hud_Notify(adminid, "error", "Mute", "Alasan mute wajib diisi minimal 10 karakter.", 4000);
        if (fromPanel) AdminPanel_SendFeedback(adminid, false, "Alasan mute wajib diisi minimal 10 karakter.");
        return false;
    }
    if (!Admin_CheckRateLimit(adminid, ADMIN_RL_ACTION, "mute"))
    {
        if (fromPanel) AdminPanel_SendFeedback(adminid, false, "Terlalu cepat! Tunggu sesaat.");
        return false;
    }

    gAdminState[targetid][asMuted] = true;
    gAdminState[targetid][asMuteRemSec] = totalSeconds;
    format(gAdminState[targetid][asMuteReason], 161, "%s", cleanReason);

    if (Db_IsConnected())
    {
        new q[512];
        mysql_format(gDbHandle, q, sizeof(q),
            "UPDATE characters SET mute_expires_at = DATE_ADD(NOW(), INTERVAL %d SECOND), " \
            "mute_reason = '%e', mute_by_user_id = NULLIF(%d, 0) WHERE id = %d",
            totalSeconds, cleanReason, gPlayer[adminid][pUserId], gPlayer[targetid][pCharId]);
        mysql_tquery(gDbHandle, q);
    }

    new adminName[MAX_PLAYER_NAME + 1], targetName[MAX_PLAYER_NAME + 1], durStr[40];
    new summary[224], notice[192], fb[160];
    Player_GetRpName(adminid, adminName, sizeof(adminName));
    Player_GetRpName(targetid, targetName, sizeof(targetName));
    AdminMod_FormatDurationSec(totalSeconds, durStr, sizeof(durStr));

    format(summary, sizeof(summary), "Mute %s (%s) selama %s oleh %s — Alasan: %s",
        targetName, gPlayer[targetid][pAccountName], durStr, adminName, cleanReason);
    Db_AuditLog("admin", "mute", gPlayer[adminid][pUserId], gPlayer[adminid][pCharId],
        gPlayer[targetid][pUserId], gPlayer[targetid][pCharId], summary);

    format(notice, sizeof(notice), "%s membisukan %s (%s). Alasan: %s",
        adminName, targetName, durStr, cleanReason);
    Hud_NotifyAll("warning", "Mute Admin", notice, 5500);

    if (fromPanel)
    {
        format(fb, sizeof(fb), "%s (%d) dibisukan selama %s (waktu DB).", targetName, targetid, durStr);
        AdminPanel_SendFeedback(adminid, true, fb);
    }
    return true;
}

stock bool:AdminMod_DoUnmute(adminid, targetid, const rawReason[], bool:fromPanel = false)
{
    if (!Admin_HasActionPerm(adminid, ACT_MUTE))
    {
        Admin_LogAuthDenied(adminid, "unmute", targetid);
        if (!fromPanel) Hud_Notify(adminid, "error", "Unmute", "Anda tidak memiliki izin unmute (min. Helper / Level 1).", 4000);
        if (fromPanel) AdminPanel_SendFeedback(adminid, false, "Anda tidak memiliki izin unmute.");
        return false;
    }
    if (targetid == INVALID_PLAYER_ID || !IsPlayerConnected(targetid) || !gPlayer[targetid][pLoggedIn])
    {
        if (!fromPanel) Hud_Notify(adminid, "error", "Unmute", "Target tidak ditemukan atau belum masuk kota.", 4000);
        if (fromPanel) AdminPanel_SendFeedback(adminid, false, "Target tidak ditemukan.");
        return false;
    }
    if (!gAdminState[targetid][asMuted])
    {
        if (!fromPanel) Hud_Notify(adminid, "info", "Unmute", "Target tidak sedang dalam status mute.", 3500);
        if (fromPanel) AdminPanel_SendFeedback(adminid, false, "Target tidak sedang dibisukan.");
        return false;
    }
    new cleanReason[ADMIN_REASON_MAX_LEN + 1];
    if (!Admin_ValidateReason(rawReason, cleanReason, sizeof(cleanReason)))
    {
        if (!fromPanel) Hud_Notify(adminid, "error", "Unmute", "Alasan unmute wajib diisi minimal 10 karakter.", 4000);
        if (fromPanel) AdminPanel_SendFeedback(adminid, false, "Alasan unmute wajib diisi minimal 10 karakter.");
        return false;
    }
    if (!Admin_CheckRateLimit(adminid, ADMIN_RL_ACTION, "unmute"))
    {
        if (fromPanel) AdminPanel_SendFeedback(adminid, false, "Terlalu cepat! Tunggu sesaat.");
        return false;
    }

    AdminMod_ClearMuteState(targetid, false);

    new adminName[MAX_PLAYER_NAME + 1], targetName[MAX_PLAYER_NAME + 1], summary[224], msg[160];
    Player_GetRpName(adminid, adminName, sizeof(adminName));
    Player_GetRpName(targetid, targetName, sizeof(targetName));

    format(summary, sizeof(summary), "Unmute %s (%s) oleh %s — Alasan: %s",
        targetName, gPlayer[targetid][pAccountName], adminName, cleanReason);
    Db_AuditLog("admin", "unmute", gPlayer[adminid][pUserId], gPlayer[adminid][pCharId],
        gPlayer[targetid][pUserId], gPlayer[targetid][pCharId], summary);

    format(msg, sizeof(msg), "Pembisuan %s telah dicabut.", targetName);
    Hud_Notify(adminid, "success", "Unmute", msg, 4000);
    Hud_Notify(targetid, "success", "Mute Dicabut", "Pembisuan chat Anda telah dicabut oleh admin.", 4500);
    if (fromPanel) AdminPanel_SendFeedback(adminid, true, msg);
    return true;
}

// =========================================================================
// 4. Soft-Revoke Unban (UPDATE tanpa DELETE) & Unwarn / ClearWarn
// =========================================================================
stock bool:AdminMod_BeginUnbanById(adminid, banId, const rawReason[], bool:fromPanel = false)
{
    if (!Admin_HasActionPerm(adminid, ACT_UNBAN_OWN))
    {
        Admin_LogAuthDenied(adminid, "unban");
        Hud_Notify(adminid, "error", "Unban", "Anda tidak memiliki izin unban (min. Moderator / Level 2).", 4000);
        if (fromPanel) AdminPanel_SendFeedback(adminid, false, "Izin unban minimal Moderator (Level 2+).");
        return false;
    }
    if (banId <= 0 || !Db_IsConnected())
    {
        Hud_Notify(adminid, "error", "Unban", "ID ban tidak valid atau database offline.", 4000);
        if (fromPanel) AdminPanel_SendFeedback(adminid, false, "ID ban tidak valid atau database offline.");
        return false;
    }
    new cleanReason[ADMIN_REASON_MAX_LEN + 1];
    if (!Admin_ValidateReason(rawReason, cleanReason, sizeof(cleanReason)))
    {
        Hud_Notify(adminid, "error", "Unban", "Alasan unban wajib diisi minimal 10 karakter.", 4000);
        if (fromPanel) AdminPanel_SendFeedback(adminid, false, "Alasan unban wajib diisi minimal 10 karakter.");
        return false;
    }
    if (!Admin_CheckRateLimit(adminid, ADMIN_RL_BAN, "unban"))
    {
        if (fromPanel) AdminPanel_SendFeedback(adminid, false, "Tunggu 3 detik sebelum aksi unban berikutnya.");
        return false;
    }

    new q[320];
    mysql_format(gDbHandle, q, sizeof(q),
        "SELECT b.id, b.user_id, b.username, b.admin_user_id, b.active, IFNULL(u.role, 0) AS issuer_role " \
        "FROM bans b LEFT JOIN users u ON u.id = b.admin_user_id WHERE b.id = %d LIMIT 1",
        banId);
    mysql_tquery(gDbHandle, q, "OnAdminUnbanLookup", "iiis", adminid, gAdminState[adminid][asSessionSeq], fromPanel ? 1 : 0, cleanReason);
    return true;
}

stock bool:AdminMod_BeginUnbanByUsername(adminid, const username[], const rawReason[])
{
    if (!Admin_HasActionPerm(adminid, ACT_UNBAN_OWN))
    {
        Admin_LogAuthDenied(adminid, "cmd:unban");
        Hud_Notify(adminid, "error", "Unban", "Anda tidak memiliki izin unban (min. Moderator / Level 2).", 4000);
        return false;
    }
    if (!Db_IsConnected())
    {
        Hud_Notify(adminid, "error", "Unban", "Database tidak aktif.", 4000);
        return false;
    }
    new cleanUser[32], cleanReason[ADMIN_REASON_MAX_LEN + 1];
    if (!Admin_SanitizeText(username, cleanUser, sizeof(cleanUser), 2, 24))
    {
        Hud_Notify(adminid, "error", "Unban", "Nama akun tidak valid.", 4000);
        return false;
    }
    if (!Admin_ValidateReason(rawReason, cleanReason, sizeof(cleanReason)))
    {
        Hud_Notify(adminid, "error", "Unban", "Alasan unban wajib diisi minimal 10 karakter.", 4000);
        return false;
    }
    if (!Admin_CheckRateLimit(adminid, ADMIN_RL_BAN, "unban"))
    {
        return false;
    }

    new q[352];
    mysql_format(gDbHandle, q, sizeof(q),
        "SELECT b.id, b.user_id, b.username, b.admin_user_id, b.active, IFNULL(u.role, 0) AS issuer_role " \
        "FROM bans b LEFT JOIN users u ON u.id = b.admin_user_id WHERE b.username = '%e' AND b.active = 1 ORDER BY b.id DESC LIMIT 1",
        cleanUser);
    mysql_tquery(gDbHandle, q, "OnAdminUnbanLookup", "iiis", adminid, gAdminState[adminid][asSessionSeq], 0, cleanReason);
    return true;
}

public OnAdminUnbanLookup(adminid, seq, bool:fromPanel, const reason[])
{
    if (adminid < 0 || adminid >= MAX_PLAYERS || !IsPlayerConnected(adminid) || gAdminState[adminid][asSessionSeq] != seq)
    {
        return 1;
    }
    if (cache_num_rows() == 0)
    {
        Hud_Notify(adminid, "error", "Unban", "Data ban aktif yang dimaksud tidak ditemukan.", 4000);
        if (fromPanel) AdminPanel_SendFeedback(adminid, false, "Data ban aktif tidak ditemukan.");
        return 1;
    }

    new banId = 0, targetUserId = 0, issuerUserId = 0, active = 0, issuerRole = 0;
    new uname[25];
    cache_get_value_name_int(0, "id", banId);
    cache_get_value_name_int(0, "user_id", targetUserId);
    cache_get_value_name(0, "username", uname, sizeof(uname));
    cache_get_value_name_int(0, "admin_user_id", issuerUserId);
    cache_get_value_name_int(0, "active", active);
    cache_get_value_name_int(0, "issuer_role", issuerRole);

    if (active == 0)
    {
        Hud_Notify(adminid, "info", "Unban", "Ban tersebut sudah dicabut sebelumnya.", 4000);
        if (fromPanel) AdminPanel_SendFeedback(adminid, false, "Ban tersebut sudah dicabut sebelumnya.");
        return 1;
    }

    // Moderator (Lv 2) hanya boleh mencabut ban sendiri atau ban dari level di bawahnya; Senior Admin (Lv 3+) bebas.
    if (!Admin_HasActionPerm(adminid, ACT_UNBAN_ANY))
    {
        new bool:isOwn = (gPlayer[adminid][pUserId] > 0 && issuerUserId == gPlayer[adminid][pUserId]);
        new bool:isLowerIssuer = (Admin_GetLevel(adminid) > issuerRole && issuerUserId > 0);
        if (!isOwn && !isLowerIssuer)
        {
            Admin_LogAuthDenied(adminid, "unban_other_admin");
            Hud_Notify(adminid, "error", "Unban", "Moderator (Lv 2) hanya dapat mencabut ban milik sendiri. Ban staf lain butuh Senior Admin (Lv 3+).", 5000);
            if (fromPanel) AdminPanel_SendFeedback(adminid, false, "Mencabut ban buatan admin lain membutuhkan Senior Admin (Level 3+).");
            return 1;
        }
    }

    new adminName[MAX_PLAYER_NAME + 1];
    Player_GetRpName(adminid, adminName, sizeof(adminName));

    // Soft-revoke UPDATE (0 DELETE)
    new upd[512];
    mysql_format(gDbHandle, upd, sizeof(upd),
        "UPDATE bans SET active = 0, revoked_at = NOW(), revoked_by_user_id = NULLIF(%d, 0), " \
        "revoked_by_name = '%e', revoke_reason = '%e' WHERE id = %d AND active = 1",
        gPlayer[adminid][pUserId], adminName, reason, banId);
    mysql_tquery(gDbHandle, upd);

    new summary[224], msg[160];
    format(summary, sizeof(summary), "Unban (soft-revoke) ban#%d akun '%s' oleh %s — Alasan: %s",
        banId, uname, adminName, reason);
    Db_AuditLog("admin", "unban", gPlayer[adminid][pUserId], gPlayer[adminid][pCharId], targetUserId, 0, summary);

    format(msg, sizeof(msg), "Ban #%d (%s) berhasil dicabut (soft-revoke).", banId, uname);
    Hud_Notify(adminid, "success", "Unban", msg, 4500);
    if (fromPanel) AdminPanel_SendFeedback(adminid, true, msg);
    return 1;
}

stock bool:AdminMod_BeginUnwarn(adminid, warnId, const rawReason[], bool:fromPanel = false)
{
    if (!Admin_HasActionPerm(adminid, ACT_UNWARN))
    {
        Admin_LogAuthDenied(adminid, "unwarn");
        Hud_Notify(adminid, "error", "Unwarn", "Anda tidak memiliki izin unwarn (min. Moderator / Level 2).", 4000);
        if (fromPanel) AdminPanel_SendFeedback(adminid, false, "Izin unwarn minimal Moderator (Level 2+).");
        return false;
    }
    if (warnId <= 0 || !Db_IsConnected())
    {
        Hud_Notify(adminid, "error", "Unwarn", "ID warn tidak valid atau database offline.", 4000);
        if (fromPanel) AdminPanel_SendFeedback(adminid, false, "ID warn tidak valid atau database offline.");
        return false;
    }
    new cleanReason[ADMIN_REASON_MAX_LEN + 1];
    if (!Admin_ValidateReason(rawReason, cleanReason, sizeof(cleanReason)))
    {
        Hud_Notify(adminid, "error", "Unwarn", "Alasan pencabutan warn wajib diisi minimal 10 karakter.", 4000);
        if (fromPanel) AdminPanel_SendFeedback(adminid, false, "Alasan unwarn wajib diisi minimal 10 karakter.");
        return false;
    }
    if (!Admin_CheckRateLimit(adminid, ADMIN_RL_ACTION, "unwarn"))
    {
        if (fromPanel) AdminPanel_SendFeedback(adminid, false, "Terlalu cepat! Tunggu sesaat.");
        return false;
    }

    new q[224];
    mysql_format(gDbHandle, q, sizeof(q),
        "SELECT id, user_id, char_id, active FROM player_warns WHERE id = %d LIMIT 1", warnId);
    mysql_tquery(gDbHandle, q, "OnAdminUnwarnLookup", "iiis", adminid, gAdminState[adminid][asSessionSeq], fromPanel ? 1 : 0, cleanReason);
    return true;
}

public OnAdminUnwarnLookup(adminid, seq, bool:fromPanel, const reason[])
{
    if (adminid < 0 || adminid >= MAX_PLAYERS || !IsPlayerConnected(adminid) || gAdminState[adminid][asSessionSeq] != seq)
    {
        return 1;
    }
    if (cache_num_rows() == 0)
    {
        Hud_Notify(adminid, "error", "Unwarn", "ID peringatan tidak ditemukan.", 4000);
        if (fromPanel) AdminPanel_SendFeedback(adminid, false, "ID peringatan tidak ditemukan.");
        return 1;
    }

    new warnId = 0, targetUserId = 0, targetCharId = 0, active = 0;
    cache_get_value_name_int(0, "id", warnId);
    cache_get_value_name_int(0, "user_id", targetUserId);
    cache_get_value_name_int(0, "char_id", targetCharId);
    cache_get_value_name_int(0, "active", active);

    if (active == 0)
    {
        Hud_Notify(adminid, "info", "Unwarn", "Peringatan tersebut sudah dicabut sebelumnya.", 4000);
        if (fromPanel) AdminPanel_SendFeedback(adminid, false, "Peringatan tersebut sudah dicabut sebelumnya.");
        return 1;
    }

    new adminName[MAX_PLAYER_NAME + 1];
    Player_GetRpName(adminid, adminName, sizeof(adminName));

    // Soft-revoke UPDATE (0 DELETE)
    new upd[512];
    mysql_format(gDbHandle, upd, sizeof(upd),
        "UPDATE player_warns SET active = 0, revoked_at = NOW(), revoked_by_user_id = NULLIF(%d, 0), " \
        "revoked_by_name = '%e', revoke_reason = '%e' WHERE id = %d AND active = 1",
        gPlayer[adminid][pUserId], adminName, reason, warnId);
    mysql_tquery(gDbHandle, upd);

    // Perbarui hitungan warn aktif jika target sedang online
    for (new idx = 0; idx < gConnectedCount; idx++)
    {
        new p = gConnectedPlayers[idx];
        if (IsPlayerConnected(p) && gPlayer[p][pUserId] == targetUserId && gAdminState[p][asActiveWarnCount] > 0)
        {
            gAdminState[p][asActiveWarnCount]--;
        }
    }

    new summary[224], msg[144];
    format(summary, sizeof(summary), "Unwarn (soft-revoke) warn#%d user#%d oleh %s — Alasan: %s",
        warnId, targetUserId, adminName, reason);
    Db_AuditLog("admin", "unwarn", gPlayer[adminid][pUserId], gPlayer[adminid][pCharId], targetUserId, targetCharId, summary);

    format(msg, sizeof(msg), "Peringatan #%d berhasil dicabut (soft-revoke).", warnId);
    Hud_Notify(adminid, "success", "Unwarn", msg, 4500);
    if (fromPanel) AdminPanel_SendFeedback(adminid, true, msg);
    return 1;
}

public AdminMod_ExecuteClearWarnsNow(adminid, targetid, targetUserId, targetCharId, const reason[])
{
    if (!IsPlayerConnected(adminid) || targetUserId <= 0 || !Db_IsConnected())
    {
        return 0;
    }

    new adminName[MAX_PLAYER_NAME + 1], targetName[MAX_PLAYER_NAME + 1];
    Player_GetRpName(adminid, adminName, sizeof(adminName));
    if (targetid != INVALID_PLAYER_ID && IsPlayerConnected(targetid))
    {
        Player_GetRpName(targetid, targetName, sizeof(targetName));
        gAdminState[targetid][asActiveWarnCount] = 0;
    }
    else
    {
        format(targetName, sizeof(targetName), "user#%d", targetUserId);
    }

    // Soft-revoke seluruh warn aktif milik target (0 DELETE)
    new upd[512];
    mysql_format(gDbHandle, upd, sizeof(upd),
        "UPDATE player_warns SET active = 0, revoked_at = NOW(), revoked_by_user_id = NULLIF(%d, 0), " \
        "revoked_by_name = '%e', revoke_reason = '%e' WHERE user_id = %d AND active = 1",
        gPlayer[adminid][pUserId], adminName, reason, targetUserId);
    mysql_tquery(gDbHandle, upd);

    new summary[224], msg[160];
    format(summary, sizeof(summary), "ClearWarn (soft-revoke semua warn aktif) %s (user#%d) oleh %s — Alasan: %s",
        targetName, targetUserId, adminName, reason);
    Db_AuditLog("admin", "clearwarn", gPlayer[adminid][pUserId], gPlayer[adminid][pCharId], targetUserId, targetCharId, summary);

    format(msg, sizeof(msg), "Seluruh peringatan aktif milik %s telah dibersihkan (soft-revoke).", targetName);
    Hud_Notify(adminid, "success", "Clear Warn", msg, 4500);
    if (targetid != INVALID_PLAYER_ID && IsPlayerConnected(targetid))
    {
        Hud_Notify(targetid, "info", "Clear Warn", "Seluruh peringatan aktif pada akun Anda telah dibersihkan oleh Head Admin.", 5000);
    }
    return 1;
}

// =========================================================================
// 5. Offline Ban (/oban), IP Ban (/banip, /unbanip), Offline Warn & Jail (A-18)
// =========================================================================
public AdminMod_ExecuteOfflineBanNow(adminid, const username[], durationMinutes, const reason[])
{
    if (!IsPlayerConnected(adminid) || !Db_IsConnected())
    {
        return 0;
    }
    new q[192];
    mysql_format(gDbHandle, q, sizeof(q),
        "SELECT id, username, role FROM users WHERE username = '%e' LIMIT 1", username);
    mysql_tquery(gDbHandle, q, "OnAdminOfflineBanLookup", "iiis",
        adminid, gAdminState[adminid][asSessionSeq], durationMinutes, reason);
    return 1;
}

public OnAdminOfflineBanLookup(adminid, seq, durationMinutes, const reason[])
{
    if (adminid < 0 || adminid >= MAX_PLAYERS || !IsPlayerConnected(adminid) || gAdminState[adminid][asSessionSeq] != seq)
    {
        return 1;
    }
    if (cache_num_rows() == 0)
    {
        Hud_Notify(adminid, "error", "Offline Ban", "Akun tidak ditemukan di database.", 4000);
        return 1;
    }

    new targetUserId = 0, targetRole = 0;
    new uname[25];
    cache_get_value_name_int(0, "id", targetUserId);
    cache_get_value_name(0, "username", uname, sizeof(uname));
    cache_get_value_name_int(0, "role", targetRole);

    // Offline moderation hierarchy (A-18): wajib actorLevel > targetRole
    if (targetUserId == gPlayer[adminid][pUserId] || Admin_GetLevel(adminid) <= targetRole)
    {
        new summary[192];
        format(summary, sizeof(summary), "Hierarki offline ditolak pada 'oban': %s (Lv %d) mencoba ban akun %s (Lv %d)",
            gPlayer[adminid][pAccountName], Admin_GetLevel(adminid), uname, targetRole);
        Db_AuditLog("admin_sec", "hierarchy_denied", gPlayer[adminid][pUserId], gPlayer[adminid][pCharId], targetUserId, 0, summary);
        Hud_Notify(adminid, "error", "Offline Ban", "Tidak dapat memblokir akun sendiri atau staf dengan level setara/lebih tinggi.", 4500);
        return 1;
    }

    new adminName[MAX_PLAYER_NAME + 1], query[512];
    Player_GetRpName(adminid, adminName, sizeof(adminName));
    if (durationMinutes > 0)
    {
        mysql_format(gDbHandle, query, sizeof(query),
            "INSERT INTO bans (user_id, username, ip, serial, admin_user_id, admin_name, reason, expires_at, active) " \
            "VALUES (%d, '%e', NULL, NULL, NULLIF(%d, 0), '%e', '%e', DATE_ADD(NOW(), INTERVAL %d MINUTE), 1)",
            targetUserId, uname, gPlayer[adminid][pUserId], adminName, reason, durationMinutes);
    }
    else
    {
        mysql_format(gDbHandle, query, sizeof(query),
            "INSERT INTO bans (user_id, username, ip, serial, admin_user_id, admin_name, reason, expires_at, active) " \
            "VALUES (%d, '%e', NULL, NULL, NULLIF(%d, 0), '%e', '%e', NULL, 1)",
            targetUserId, uname, gPlayer[adminid][pUserId], adminName, reason);
    }
    mysql_tquery(gDbHandle, query);

    new durLabel[32], summary[224], msg[192];
    Admin_FormatDurationMinutes(durationMinutes, durLabel, sizeof(durLabel));
    format(summary, sizeof(summary), "Offline Ban akun '%s' (%s) oleh %s — Alasan: %s", uname, durLabel, adminName, reason);
    Db_AuditLog("admin", "oban", gPlayer[adminid][pUserId], gPlayer[adminid][pCharId], targetUserId, 0, summary);

    format(msg, sizeof(msg), "Akun %s diblokir secara offline (%s). Alasan: %s", uname, durLabel, reason);
    Hud_Notify(adminid, "success", "Offline Ban", msg, 5000);

    // Jika akun ternyata sedang online saat oban, segera keluarkan
    for (new idx = 0; idx < gConnectedCount; idx++)
    {
        new p = gConnectedPlayers[idx];
        if (IsPlayerConnected(p) && gPlayer[p][pUserId] == targetUserId)
        {
            Hud_Notify(p, "danger", "Ban Admin", "Akun Anda baru saja diblokir oleh admin.", 5000);
            Admin_ScheduleKick(p);
        }
    }
    return 1;
}

public AdminMod_ExecuteBanIpNow(adminid, const ipAddr[], durationMinutes, const reason[])
{
    if (!IsPlayerConnected(adminid) || !Db_IsConnected())
    {
        return 0;
    }
    new adminName[MAX_PLAYER_NAME + 1], query[512];
    Player_GetRpName(adminid, adminName, sizeof(adminName));

    if (durationMinutes > 0)
    {
        mysql_format(gDbHandle, query, sizeof(query),
            "INSERT INTO bans (user_id, username, ip, serial, admin_user_id, admin_name, reason, expires_at, active) " \
            "VALUES (NULL, 'IP-BAN', '%e', NULL, NULLIF(%d, 0), '%e', '%e', DATE_ADD(NOW(), INTERVAL %d MINUTE), 1)",
            ipAddr, gPlayer[adminid][pUserId], adminName, reason, durationMinutes);
    }
    else
    {
        mysql_format(gDbHandle, query, sizeof(query),
            "INSERT INTO bans (user_id, username, ip, serial, admin_user_id, admin_name, reason, expires_at, active) " \
            "VALUES (NULL, 'IP-BAN', '%e', NULL, NULLIF(%d, 0), '%e', '%e', NULL, 1)",
            ipAddr, gPlayer[adminid][pUserId], adminName, reason);
    }
    mysql_tquery(gDbHandle, query);

    new durLabel[32], summary[224], msg[160];
    Admin_FormatDurationMinutes(durationMinutes, durLabel, sizeof(durLabel));
    // Kebijakan privasi: jangan tulis nilai IP mentah di summary audit_logs umum
    format(summary, sizeof(summary), "Ban IP (%s) oleh %s — Alasan: %s", durLabel, adminName, reason);
    Db_AuditLog("admin_sec", "banip", gPlayer[adminid][pUserId], gPlayer[adminid][pCharId], 0, 0, summary);

    format(msg, sizeof(msg), "Blokir IP (%s) aktif. Gunakan /unbanip jika terjadi false positive jaringan bersama.", durLabel);
    Hud_Notify(adminid, "success", "Ban IP", msg, 5000);
    return 1;
}

public AdminMod_ExecuteUnbanIpNow(adminid, const ipAddr[], const reason[])
{
    if (!IsPlayerConnected(adminid) || !Db_IsConnected())
    {
        return 0;
    }
    new adminName[MAX_PLAYER_NAME + 1], query[512];
    Player_GetRpName(adminid, adminName, sizeof(adminName));

    mysql_format(gDbHandle, query, sizeof(query),
        "UPDATE bans SET active = 0, revoked_at = NOW(), revoked_by_user_id = NULLIF(%d, 0), " \
        "revoked_by_name = '%e', revoke_reason = '%e' WHERE user_id IS NULL AND ip = '%e' AND active = 1",
        gPlayer[adminid][pUserId], adminName, reason, ipAddr);
    mysql_tquery(gDbHandle, query);

    new summary[224];
    format(summary, sizeof(summary), "Unban IP (soft-revoke) oleh %s — Alasan: %s", adminName, reason);
    Db_AuditLog("admin_sec", "unbanip", gPlayer[adminid][pUserId], gPlayer[adminid][pCharId], 0, 0, summary);
    Hud_Notify(adminid, "success", "Unban IP", "Blokir IP terkait telah dicabut (soft-revoke).", 4500);
    return 1;
}

public OnAdminOfflineWarnLookup(adminid, seq, const reason[])
{
    if (adminid < 0 || adminid >= MAX_PLAYERS || !IsPlayerConnected(adminid) || gAdminState[adminid][asSessionSeq] != seq)
    {
        return 1;
    }
    if (cache_num_rows() == 0)
    {
        Hud_Notify(adminid, "error", "Offline Warn", "Akun tujuan tidak ditemukan di database.", 4000);
        return 1;
    }

    new targetUserId = 0, targetRole = 0;
    new uname[25];
    cache_get_value_name_int(0, "id", targetUserId);
    cache_get_value_name(0, "username", uname, sizeof(uname));
    cache_get_value_name_int(0, "role", targetRole);

    // Offline moderation hierarchy (A-18)
    if (targetUserId == gPlayer[adminid][pUserId] || Admin_GetLevel(adminid) <= targetRole)
    {
        new summary[192];
        format(summary, sizeof(summary), "Hierarki offline ditolak pada 'owarn': %s (Lv %d) mencoba warn akun %s (Lv %d)",
            gPlayer[adminid][pAccountName], Admin_GetLevel(adminid), uname, targetRole);
        Db_AuditLog("admin_sec", "hierarchy_denied", gPlayer[adminid][pUserId], gPlayer[adminid][pCharId], targetUserId, 0, summary);
        Hud_Notify(adminid, "error", "Offline Warn", "Tidak dapat memberi warn ke akun sendiri atau staf setara/lebih tinggi.", 4500);
        return 1;
    }

    new adminName[MAX_PLAYER_NAME + 1], query[512];
    Player_GetRpName(adminid, adminName, sizeof(adminName));
    mysql_format(gDbHandle, query, sizeof(query),
        "INSERT INTO player_warns (user_id, char_id, admin_user_id, admin_name, reason, active) " \
        "VALUES (%d, NULL, NULLIF(%d, 0), '%e', '%e', 1)",
        targetUserId, gPlayer[adminid][pUserId], adminName, reason);
    mysql_tquery(gDbHandle, query);

    new summary[224], msg[160];
    format(summary, sizeof(summary), "Offline Warn akun '%s' oleh %s — Alasan: %s", uname, adminName, reason);
    Db_AuditLog("admin", "owarn", gPlayer[adminid][pUserId], gPlayer[adminid][pCharId], targetUserId, 0, summary);

    format(msg, sizeof(msg), "Peringatan offline dicatat untuk akun %s.", uname);
    Hud_Notify(adminid, "success", "Offline Warn", msg, 4500);
    return 1;
}

public OnAdminOfflineJailLookup(adminid, seq, totalSeconds, const reason[])
{
    if (adminid < 0 || adminid >= MAX_PLAYERS || !IsPlayerConnected(adminid) || gAdminState[adminid][asSessionSeq] != seq)
    {
        return 1;
    }
    if (cache_num_rows() == 0)
    {
        Hud_Notify(adminid, "error", "Offline Jail", "Nama karakter tidak ditemukan di database.", 4000);
        return 1;
    }

    new targetCharId = 0, targetUserId = 0, targetRole = 0;
    new cname[25], uname[25];
    cache_get_value_name_int(0, "char_id", targetCharId);
    cache_get_value_name_int(0, "user_id", targetUserId);
    cache_get_value_name(0, "name", cname, sizeof(cname));
    cache_get_value_name(0, "username", uname, sizeof(uname));
    cache_get_value_name_int(0, "role", targetRole);

    // Offline moderation hierarchy (A-18)
    if (targetUserId == gPlayer[adminid][pUserId] || Admin_GetLevel(adminid) <= targetRole)
    {
        new summary[192];
        format(summary, sizeof(summary), "Hierarki offline ditolak pada 'ojail': %s (Lv %d) mencoba jail %s (Lv %d)",
            gPlayer[adminid][pAccountName], Admin_GetLevel(adminid), cname, targetRole);
        Db_AuditLog("admin_sec", "hierarchy_denied", gPlayer[adminid][pUserId], gPlayer[adminid][pCharId], targetUserId, targetCharId, summary);
        Hud_Notify(adminid, "error", "Offline Jail", "Tidak dapat memenjarakan karakter sendiri atau milik staf setara/lebih tinggi.", 4500);
        return 1;
    }

    new query[512];
    mysql_format(gDbHandle, query, sizeof(query),
        "UPDATE characters SET jail_expires_at = DATE_ADD(NOW(), INTERVAL %d SECOND), " \
        "jail_until = UNIX_TIMESTAMP(DATE_ADD(NOW(), INTERVAL %d SECOND)), " \
        "jail_reason = '%e', jail_by_user_id = NULLIF(%d, 0) WHERE id = %d",
        totalSeconds, totalSeconds, reason, gPlayer[adminid][pUserId], targetCharId);
    mysql_tquery(gDbHandle, query);

    // Jika karakter ternyata sedang online, terapkan seketika
    for (new idx = 0; idx < gConnectedCount; idx++)
    {
        new p = gConnectedPlayers[idx];
        if (IsPlayerConnected(p) && gPlayer[p][pLoggedIn] && gPlayer[p][pCharId] == targetCharId)
        {
            gAdminState[p][asJailed] = true;
            gAdminState[p][asJailRemSec] = totalSeconds;
            format(gAdminState[p][asJailReason], 161, "%s", reason);
            AdminMod_ApplyJailPosition(p);
            Hud_Notify(p, "danger", "Penjara Admin", reason, 6000);
        }
    }

    new adminName[MAX_PLAYER_NAME + 1], durStr[40], summary[224], msg[160];
    Player_GetRpName(adminid, adminName, sizeof(adminName));
    AdminMod_FormatDurationSec(totalSeconds, durStr, sizeof(durStr));
    format(summary, sizeof(summary), "Offline Jail %s (%s) %s oleh %s — Alasan: %s",
        cname, uname, durStr, adminName, reason);
    Db_AuditLog("admin", "ojail", gPlayer[adminid][pUserId], gPlayer[adminid][pCharId], targetUserId, targetCharId, summary);

    format(msg, sizeof(msg), "Karakter %s dijail secara offline selama %s (waktu DB).", cname, durStr);
    Hud_Notify(adminid, "success", "Offline Jail", msg, 4500);
    return 1;
}

// =========================================================================
// 6. Privasi IDs (IP & GPCI — Khusus Lv 5 users.role=5 + Re-Check DB + Audit)
// =========================================================================
public AdminMod_ExecuteViewIdsNow(adminid, targetid, targetUserId, targetCharId)
{
    if (!IsPlayerConnected(adminid) || !gPlayer[adminid][pAdminPanelOpen] || !Db_IsConnected())
    {
        return 0;
    }
    if (targetid == INVALID_PLAYER_ID || !IsPlayerConnected(targetid) || gPlayer[targetid][pUserId] != targetUserId)
    {
        AdminPanel_SendFeedback(adminid, false, "Target tidak lagi online.");
        return 0;
    }

    // WAJIB audit view_identifiers TANPA menuliskan nilai IP maupun serial GPCI di summary!
    new adminName[MAX_PLAYER_NAME + 1], summary[192];
    Player_GetRpName(adminid, adminName, sizeof(adminName));
    format(summary, sizeof(summary), "Akses identifiers (IP & GPCI) akun %s (user#%d char#%d) oleh %s",
        gPlayer[targetid][pAccountName], targetUserId, targetCharId, adminName);
    Db_AuditLog("admin_sec", "view_identifiers", gPlayer[adminid][pUserId], gPlayer[adminid][pCharId], targetUserId, targetCharId, summary);

    new q[384];
    mysql_format(gDbHandle, q, sizeof(q),
        "SELECT IFNULL(discord_id, '') AS discord_id, IFNULL(DATE_FORMAT(created_at, '%%Y-%%m-%%d %%H:%%i'), '-') AS join_date, " \
        "IFNULL(last_ip, '') AS last_ip, IFNULL(last_serial, '') AS last_serial FROM users WHERE id = %d LIMIT 1",
        targetUserId);
    mysql_tquery(gDbHandle, q, "OnAdminViewIdsUserLoaded", "iiiii",
        adminid, gAdminState[adminid][asSessionSeq], targetid, targetUserId, targetCharId);
    return 1;
}

public OnAdminViewIdsUserLoaded(adminid, seq, targetid, targetUserId, targetCharId)
{
    if (adminid < 0 || adminid >= MAX_PLAYERS || !IsPlayerConnected(adminid)
        || gAdminState[adminid][asSessionSeq] != seq || !gPlayer[adminid][pAdminPanelOpen])
    {
        return 1;
    }
    if (!IsPlayerConnected(targetid) || gPlayer[targetid][pUserId] != targetUserId)
    {
        AdminPanel_SendFeedback(adminid, false, "Target keluar sebelum data IDs selesai dimuat.");
        return 1;
    }

    new discordId[33], joinDate[24], dbIp[46], dbSerial[65], liveIp[46], liveSerial[65];
    discordId[0] = '\0';
    format(joinDate, sizeof(joinDate), "-");
    dbIp[0] = '\0';
    dbSerial[0] = '\0';

    if (cache_num_rows() > 0)
    {
        cache_get_value_name(0, "discord_id", discordId, sizeof(discordId));
        cache_get_value_name(0, "join_date", joinDate, sizeof(joinDate));
        cache_get_value_name(0, "last_ip", dbIp, sizeof(dbIp));
        cache_get_value_name(0, "last_serial", dbSerial, sizeof(dbSerial));
    }

    GetPlayerIp(targetid, liveIp, sizeof(liveIp));
    format(liveSerial, sizeof(liveSerial), "%s", gAdminState[targetid][asSerial]);
    if (liveIp[0] == '\0') format(liveIp, sizeof(liveIp), "%s", dbIp);
    if (liveSerial[0] == '\0') format(liveSerial, sizeof(liveSerial), "%s", dbSerial);

    // Cari akun terkait yang berbagi IP atau serial (sinyal pendukung investigasi, BUKAN ban otomatis)
    new q[512];
    mysql_format(gDbHandle, q, sizeof(q),
        "SELECT id, username, role FROM users WHERE id <> %d AND " \
        "(('%e' <> '' AND last_ip = '%e') OR ('%e' <> '' AND last_serial = '%e')) ORDER BY id DESC LIMIT 10",
        targetUserId, liveIp, liveIp, liveSerial, liveSerial);
    mysql_tquery(gDbHandle, q, "OnAdminViewIdsAltsLoaded", "iiiiissss",
        adminid, seq, targetid, targetUserId, targetCharId, discordId, joinDate, liveIp, liveSerial);
    return 1;
}

public OnAdminViewIdsAltsLoaded(adminid, seq, targetid, targetUserId, targetCharId, const discordId[], const joinDate[], const liveIp[], const liveSerial[])
{
    if (adminid < 0 || adminid >= MAX_PLAYERS || !IsPlayerConnected(adminid)
        || gAdminState[adminid][asSessionSeq] != seq || !gPlayer[adminid][pAdminPanelOpen])
    {
        return 1;
    }

    new rows = cache_num_rows();
    static altsJson[1024], json[2048];
    new entry[128];
    format(altsJson, sizeof(altsJson), "[");
    for (new r = 0; r < rows && r < 10; r++)
    {
        new uid = 0, urole = 0;
        new uname[25], escUname[48];
        cache_get_value_name_int(r, "id", uid);
        cache_get_value_name(r, "username", uname, sizeof(uname));
        cache_get_value_name_int(r, "role", urole);
        Admin_JsonEscape(uname, escUname, sizeof(escUname));
        format(entry, sizeof(entry), "%s{\"userId\":%d,\"username\":\"%s\",\"role\":%d}",
            r > 0 ? "," : "", uid, escUname, urole);
        if (strlen(altsJson) + strlen(entry) + 4 >= sizeof(altsJson)) break;
        strcat(altsJson, entry, sizeof(altsJson));
    }
    strcat(altsJson, "]", sizeof(altsJson));

    new escAcc[48], escDisc[48], escJoin[32], escIp[64], escSer[96];
    escAcc[0] = '\0';
    if (IsPlayerConnected(targetid))
    {
        Admin_JsonEscape(gPlayer[targetid][pAccountName], escAcc, sizeof(escAcc));
    }
    Admin_JsonEscape(discordId, escDisc, sizeof(escDisc));
    Admin_JsonEscape(joinDate, escJoin, sizeof(escJoin));
    Admin_JsonEscape(liveIp, escIp, sizeof(escIp));
    Admin_JsonEscape(liveSerial, escSer, sizeof(escSer));

    format(json, sizeof(json),
        "{\"targetId\":%d,\"targetCharId\":%d,\"userId\":%d,\"username\":\"%s\",\"discordId\":\"%s\"," \
        "\"joinDate\":\"%s\",\"ip\":\"%s\",\"serial\":\"%s\",\"relatedAccounts\":%s," \
        "\"auditNotice\":\"Akses ini telah dicatat di audit_logs (admin_sec: view_identifiers). IP & GPCI hanya sinyal investigasi tambahan.\"}",
        targetid, targetCharId, targetUserId, escAcc, escDisc, escJoin, escIp, escSer, altsJson);

    CEF_EmitEvent(adminid, BROWSER_ID_ADMIN, "admin:player_ids", CEF_STR(json));
    return 1;
}

// =========================================================================
// 7. Perintah Moderasi Chat Irisan 3
// =========================================================================
CMD:jail(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn])
    {
        Hud_Notify(playerid, "error", "Jail", "Anda harus masuk ke karakter terlebih dahulu.", 3500);
        return 1;
    }
    new targetid, durToken[24], rawReason[ADMIN_REASON_MAX_LEN + 1];
    if (sscanf(params, "us[24]s[121]", targetid, durToken, rawReason))
    {
        Hud_Notify(playerid, "info", "Penggunaan", "/jail [id/nama] [durasi cth: 2m30d / 45d / 10] [alasan min 10 kar]", 5000);
        return 1;
    }
    new totalSec = 0;
    if (!AdminMod_ParseDurationSeconds(durToken, totalSec))
    {
        Hud_Notify(playerid, "error", "Jail", "Format durasi tidak valid. Contoh: 45d, 5m, 2m30d, atau angka menit.", 4500);
        return 1;
    }
    AdminMod_DoJail(playerid, targetid, totalSec, rawReason, false);
    return 1;
}

CMD:unjail(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn])
    {
        Hud_Notify(playerid, "error", "Unjail", "Anda harus masuk ke karakter terlebih dahulu.", 3500);
        return 1;
    }
    new targetid, rawReason[ADMIN_REASON_MAX_LEN + 1];
    if (sscanf(params, "us[121]", targetid, rawReason))
    {
        Hud_Notify(playerid, "info", "Penggunaan", "/unjail [id/nama] [alasan min 10 karakter]", 4500);
        return 1;
    }
    AdminMod_DoUnjail(playerid, targetid, rawReason, false);
    return 1;
}

CMD:ojail(playerid, const params[])
{
    if (!Admin_HasActionPerm(playerid, ACT_JAIL))
    {
        Admin_LogAuthDenied(playerid, "cmd:ojail");
        Hud_Notify(playerid, "error", "Offline Jail", "Anda tidak memiliki izin ojail (min. Moderator / Level 2).", 4000);
        return 1;
    }
    new charName[25], durToken[24], rawReason[ADMIN_REASON_MAX_LEN + 1];
    if (sscanf(params, "s[25]s[24]s[121]", charName, durToken, rawReason))
    {
        Hud_Notify(playerid, "info", "Penggunaan", "/ojail [Nama_Karakter] [durasi cth: 2m30d / 45d / 10] [alasan min 10 kar]", 5000);
        return 1;
    }
    new totalSec = 0;
    if (!AdminMod_ParseDurationSeconds(durToken, totalSec) || totalSec < ADMIN_JAIL_MIN_SEC || totalSec > ADMIN_JAIL_MAX_SEC)
    {
        Hud_Notify(playerid, "error", "Offline Jail", "Durasi ojail harus 10 detik hingga 24 jam (cth: 45d, 5m, 2m30d).", 4500);
        return 1;
    }
    new cleanReason[ADMIN_REASON_MAX_LEN + 1];
    if (!Admin_ValidateReason(rawReason, cleanReason, sizeof(cleanReason)))
    {
        Hud_Notify(playerid, "error", "Offline Jail", "Alasan ojail wajib diisi minimal 10 karakter.", 4000);
        return 1;
    }
    if (!Admin_CheckRateLimit(playerid, ADMIN_RL_ACTION, "ojail") || !Db_IsConnected())
    {
        return 1;
    }

    new q[256];
    mysql_format(gDbHandle, q, sizeof(q),
        "SELECT c.id AS char_id, c.user_id, c.name, u.username, u.role " \
        "FROM characters c INNER JOIN users u ON u.id = c.user_id WHERE c.name = '%e' LIMIT 1",
        charName);
    mysql_tquery(gDbHandle, q, "OnAdminOfflineJailLookup", "iiis",
        playerid, gAdminState[playerid][asSessionSeq], totalSec, cleanReason);
    return 1;
}

CMD:ajail(playerid, const params[])
{
    #pragma unused params
    if (!Admin_HasActionPerm(playerid, ACT_VIEW_PLAYERS))
    {
        Admin_LogAuthDenied(playerid, "cmd:ajail");
        Hud_Notify(playerid, "error", "Daftar Jail", "Anda tidak memiliki izin (min. Helper / Level 1).", 4000);
        return 1;
    }
    new count = 0;
    SendClientMessage(playerid, COLOR_ADMIN, "=== Daftar Pemain di Penjara Admin (Online) ===");
    for (new idx = 0; idx < gConnectedCount; idx++)
    {
        new p = gConnectedPlayers[idx];
        if (IsPlayerConnected(p) && gPlayer[p][pLoggedIn] && gAdminState[p][asJailed])
        {
            new rpName[MAX_PLAYER_NAME + 1], line[192];
            Player_GetRpName(p, rpName, sizeof(rpName));
            format(line, sizeof(line), "- %s (ID: %d) | Sisa: %dm %ds | Alasan: %s",
                rpName, p, gAdminState[p][asJailRemSec] / 60, gAdminState[p][asJailRemSec] % 60, gAdminState[p][asJailReason]);
            SendClientMessage(playerid, COLOR_INFO, line);
            count++;
        }
    }
    if (count == 0)
    {
        SendClientMessage(playerid, COLOR_INFO, "Tidak ada pemain online yang sedang berada di penjara admin.");
    }
    return 1;
}

CMD:mute(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn])
    {
        Hud_Notify(playerid, "error", "Mute", "Anda harus masuk ke karakter terlebih dahulu.", 3500);
        return 1;
    }
    new targetid, durToken[24], rawReason[ADMIN_REASON_MAX_LEN + 1];
    if (sscanf(params, "us[24]s[121]", targetid, durToken, rawReason))
    {
        Hud_Notify(playerid, "info", "Penggunaan", "/mute [id/nama] [durasi cth: 2m30d / 45d / 5] [alasan min 10 kar]", 5000);
        return 1;
    }
    new totalSec = 0;
    if (!AdminMod_ParseDurationSeconds(durToken, totalSec))
    {
        Hud_Notify(playerid, "error", "Mute", "Format durasi tidak valid. Contoh: 45d, 5m, 2m30d, atau angka menit.", 4500);
        return 1;
    }
    AdminMod_DoMute(playerid, targetid, totalSec, rawReason, false);
    return 1;
}

CMD:unmute(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn])
    {
        Hud_Notify(playerid, "error", "Unmute", "Anda harus masuk ke karakter terlebih dahulu.", 3500);
        return 1;
    }
    new targetid, rawReason[ADMIN_REASON_MAX_LEN + 1];
    if (sscanf(params, "us[121]", targetid, rawReason))
    {
        Hud_Notify(playerid, "info", "Penggunaan", "/unmute [id/nama] [alasan min 10 karakter]", 4500);
        return 1;
    }
    AdminMod_DoUnmute(playerid, targetid, rawReason, false);
    return 1;
}

CMD:unban(playerid, const params[])
{
    new targetToken[32], rawReason[ADMIN_REASON_MAX_LEN + 1];
    if (sscanf(params, "s[32]s[121]", targetToken, rawReason))
    {
        Hud_Notify(playerid, "info", "Penggunaan", "/unban [id_ban|username] [alasan min 10 karakter]", 4500);
        return 1;
    }
    new bool:allDigits = true;
    for (new i = 0; targetToken[i] != '\0'; i++)
    {
        if (targetToken[i] < '0' || targetToken[i] > '9') { allDigits = false; break; }
    }
    if (allDigits && targetToken[0] != '\0')
    {
        AdminMod_BeginUnbanById(playerid, strval(targetToken), rawReason, false);
    }
    else
    {
        AdminMod_BeginUnbanByUsername(playerid, targetToken, rawReason);
    }
    return 1;
}

CMD:oban(playerid, const params[])
{
    if (!Admin_HasActionPerm(playerid, ACT_BAN_14D))
    {
        Admin_LogAuthDenied(playerid, "cmd:oban");
        Hud_Notify(playerid, "error", "Offline Ban", "Anda tidak memiliki izin offline ban (min. Senior Admin / Level 3).", 4000);
        return 1;
    }
    new uname[25], durToken[32], rawReason[ADMIN_REASON_MAX_LEN + 1];
    if (sscanf(params, "s[25]s[32]s[121]", uname, durToken, rawReason))
    {
        Hud_Notify(playerid, "info", "Penggunaan", "/oban [username] [2jam|1hari|1minggu|2minggu|permanen] [alasan min 10 kar]", 5000);
        return 1;
    }
    new minutes = 0, durLabel[32];
    if (!Admin_ParseBanDuration(durToken, minutes, durLabel, sizeof(durLabel)))
    {
        Hud_Notify(playerid, "error", "Offline Ban", "Format durasi tidak valid. Contoh: 1hari, 2hari, 1minggu, 2minggu, permanen.", 4500);
        return 1;
    }
    new E_ADMIN_ACTION:reqAct = (minutes == 0 || minutes > ADMIN_BAN_MAX_MIN_LV3) ? ACT_BAN_PERM : ACT_BAN_14D;
    if (!Admin_HasActionPerm(playerid, reqAct))
    {
        Admin_LogAuthDenied(playerid, "cmd:oban_duration");
        Hud_Notify(playerid, "error", "Offline Ban", "Offline ban permanen atau > 14 hari khusus Head Admin (Level 4+).", 4500);
        return 1;
    }
    new cleanReason[ADMIN_REASON_MAX_LEN + 1];
    if (!Admin_ValidateReason(rawReason, cleanReason, sizeof(cleanReason)))
    {
        Hud_Notify(playerid, "error", "Offline Ban", "Alasan oban wajib diisi minimal 10 karakter.", 4500);
        return 1;
    }
    if (!Admin_CheckRateLimit(playerid, ADMIN_RL_BAN, "oban"))
    {
        return 1;
    }
    if (minutes == 0 || minutes > ADMIN_BAN_CONFIRM_MIN)
    {
        new prompt[192];
        format(prompt, sizeof(prompt), "Offline Ban akun '%s' (%s) — Alasan: %s", uname, durLabel, cleanReason);
        if (!Admin_ConsumeOrArmConfirm(playerid, ADMIN_PEND_BAN_OFFLINE, INVALID_PLAYER_ID, 0, 0, minutes, cleanReason, prompt))
        {
            return 1;
        }
    }
    if (gAdminActionNeedsDbCheck[reqAct])
    {
        Admin_BeginDbRoleVerify(playerid, reqAct, ADMIN_PEND_BAN_OFFLINE, INVALID_PLAYER_ID, 0, 0, minutes, cleanReason, uname);
        return 1;
    }
    AdminMod_ExecuteOfflineBanNow(playerid, uname, minutes, cleanReason);
    return 1;
}

CMD:banip(playerid, const params[])
{
    if (!Admin_HasActionPerm(playerid, ACT_BAN_PERM))
    {
        Admin_LogAuthDenied(playerid, "cmd:banip");
        Hud_Notify(playerid, "error", "Ban IP", "Perintah /banip khusus Head Admin (Level 4+).", 4000);
        return 1;
    }
    new ipAddr[46], durToken[32], rawReason[ADMIN_REASON_MAX_LEN + 1];
    if (sscanf(params, "s[46]s[32]s[121]", ipAddr, durToken, rawReason))
    {
        Hud_Notify(playerid, "info", "Penggunaan", "/banip [alamat_ip] [2jam|1hari|1minggu|permanen] [alasan min 10 kar]", 5000);
        return 1;
    }
    new minutes = 0, durLabel[32];
    if (!Admin_ParseBanDuration(durToken, minutes, durLabel, sizeof(durLabel)))
    {
        Hud_Notify(playerid, "error", "Ban IP", "Format durasi tidak valid.", 4000);
        return 1;
    }
    new cleanReason[ADMIN_REASON_MAX_LEN + 1];
    if (!Admin_ValidateReason(rawReason, cleanReason, sizeof(cleanReason)))
    {
        Hud_Notify(playerid, "error", "Ban IP", "Alasan /banip wajib diisi minimal 10 karakter.", 4500);
        return 1;
    }
    if (!Admin_CheckRateLimit(playerid, ADMIN_RL_BAN, "banip"))
    {
        return 1;
    }
    new prompt[192];
    format(prompt, sizeof(prompt), "Ban IP (%s) — Alasan: %s", durLabel, cleanReason);
    if (!Admin_ConsumeOrArmConfirm(playerid, ADMIN_PEND_BAN_IP, INVALID_PLAYER_ID, 0, 0, minutes, cleanReason, prompt))
    {
        return 1;
    }
    Admin_BeginDbRoleVerify(playerid, ACT_BAN_PERM, ADMIN_PEND_BAN_IP, INVALID_PLAYER_ID, 0, 0, minutes, cleanReason, ipAddr);
    return 1;
}

CMD:unbanip(playerid, const params[])
{
    if (!Admin_HasActionPerm(playerid, ACT_BAN_PERM))
    {
        Admin_LogAuthDenied(playerid, "cmd:unbanip");
        Hud_Notify(playerid, "error", "Unban IP", "Perintah /unbanip khusus Head Admin (Level 4+).", 4000);
        return 1;
    }
    new ipAddr[46], rawReason[ADMIN_REASON_MAX_LEN + 1];
    if (sscanf(params, "s[46]s[121]", ipAddr, rawReason))
    {
        Hud_Notify(playerid, "info", "Penggunaan", "/unbanip [alamat_ip] [alasan min 10 karakter]", 4500);
        return 1;
    }
    new cleanReason[ADMIN_REASON_MAX_LEN + 1];
    if (!Admin_ValidateReason(rawReason, cleanReason, sizeof(cleanReason)))
    {
        Hud_Notify(playerid, "error", "Unban IP", "Alasan /unbanip wajib diisi minimal 10 karakter.", 4500);
        return 1;
    }
    if (!Admin_CheckRateLimit(playerid, ADMIN_RL_BAN, "unbanip"))
    {
        return 1;
    }
    Admin_BeginDbRoleVerify(playerid, ACT_BAN_PERM, ADMIN_PEND_UNBAN_IP, INVALID_PLAYER_ID, 0, 0, 0, cleanReason, ipAddr);
    return 1;
}

CMD:owarn(playerid, const params[])
{
    if (!Admin_HasActionPerm(playerid, ACT_UNWARN))
    {
        Admin_LogAuthDenied(playerid, "cmd:owarn");
        Hud_Notify(playerid, "error", "Offline Warn", "Anda tidak memiliki izin offline warn (min. Moderator / Level 2).", 4000);
        return 1;
    }
    new uname[25], rawReason[ADMIN_REASON_MAX_LEN + 1];
    if (sscanf(params, "s[25]s[121]", uname, rawReason))
    {
        Hud_Notify(playerid, "info", "Penggunaan", "/owarn [username] [alasan min 10 karakter]", 4500);
        return 1;
    }
    new cleanReason[ADMIN_REASON_MAX_LEN + 1];
    if (!Admin_ValidateReason(rawReason, cleanReason, sizeof(cleanReason)))
    {
        Hud_Notify(playerid, "error", "Offline Warn", "Alasan owarn wajib diisi minimal 10 karakter.", 4500);
        return 1;
    }
    if (!Admin_CheckRateLimit(playerid, ADMIN_RL_ACTION, "owarn") || !Db_IsConnected())
    {
        return 1;
    }

    new q[192];
    mysql_format(gDbHandle, q, sizeof(q), "SELECT id, username, role FROM users WHERE username = '%e' LIMIT 1", uname);
    mysql_tquery(gDbHandle, q, "OnAdminOfflineWarnLookup", "iis", playerid, gAdminState[playerid][asSessionSeq], cleanReason);
    return 1;
}

CMD:unwarn(playerid, const params[])
{
    new warnId, rawReason[ADMIN_REASON_MAX_LEN + 1];
    if (sscanf(params, "is[121]", warnId, rawReason))
    {
        Hud_Notify(playerid, "info", "Penggunaan", "/unwarn [id_warn] [alasan min 10 karakter]", 4500);
        return 1;
    }
    AdminMod_BeginUnwarn(playerid, warnId, rawReason, false);
    return 1;
}

CMD:awarn(playerid, const params[])
{
    if (!Admin_HasActionPerm(playerid, ACT_VIEW_HISTORY))
    {
        Admin_LogAuthDenied(playerid, "cmd:awarn");
        Hud_Notify(playerid, "error", "Daftar Warn", "Anda tidak memiliki izin melihat daftar warn (min. Helper / Level 1).", 4000);
        return 1;
    }
    new targetid;
    if (sscanf(params, "u", targetid))
    {
        Hud_Notify(playerid, "info", "Penggunaan", "/awarn [id/nama]", 3500);
        return 1;
    }
    if (targetid == INVALID_PLAYER_ID || !IsPlayerConnected(targetid) || gPlayer[targetid][pUserId] <= 0 || !Db_IsConnected())
    {
        Hud_Notify(playerid, "error", "Daftar Warn", "Target tidak ditemukan atau belum login akun DB.", 4000);
        return 1;
    }
    new rpName[MAX_PLAYER_NAME + 1], q[256];
    Player_GetRpName(targetid, rpName, sizeof(rpName));
    mysql_format(gDbHandle, q, sizeof(q),
        "SELECT id, admin_name, reason, DATE_FORMAT(created_at, '%%d/%%m %%H:%%i') AS ts " \
        "FROM player_warns WHERE user_id = %d AND active = 1 ORDER BY id DESC LIMIT 10",
        gPlayer[targetid][pUserId]);
    mysql_tquery(gDbHandle, q, "OnAdminAwarnLoaded", "iis", playerid, gAdminState[playerid][asSessionSeq], rpName);
    return 1;
}

public OnAdminAwarnLoaded(adminid, seq, const targetName[])
{
    if (adminid < 0 || adminid >= MAX_PLAYERS || !IsPlayerConnected(adminid) || gAdminState[adminid][asSessionSeq] != seq)
    {
        return 1;
    }
    new rows = cache_num_rows();
    new hdr[128];
    format(hdr, sizeof(hdr), "=== Peringatan Aktif: %s (%d ditemukan) ===", targetName, rows);
    SendClientMessage(adminid, COLOR_ADMIN, hdr);
    if (rows == 0)
    {
        SendClientMessage(adminid, COLOR_INFO, "Tidak ada peringatan aktif pada akun ini.");
        return 1;
    }
    for (new r = 0; r < rows; r++)
    {
        new wid = 0;
        new aname[25], rsn[161], ts[20], line[224];
        cache_get_value_name_int(r, "id", wid);
        cache_get_value_name(r, "admin_name", aname, sizeof(aname));
        cache_get_value_name(r, "reason", rsn, sizeof(rsn));
        cache_get_value_name(r, "ts", ts, sizeof(ts));
        format(line, sizeof(line), "- Warn #%d [%s] oleh %s: %s", wid, ts, aname, rsn);
        SendClientMessage(adminid, COLOR_INFO, line);
    }
    return 1;
}

CMD:clearwarn(playerid, const params[])
{
    if (!Admin_HasActionPerm(playerid, ACT_CLEAR_WARN_TOOLS))
    {
        Admin_LogAuthDenied(playerid, "cmd:clearwarn");
        Hud_Notify(playerid, "error", "Clear Warn", "Perintah /clearwarn khusus Head Admin (Level 4+).", 4000);
        return 1;
    }
    new targetid, rawReason[ADMIN_REASON_MAX_LEN + 1];
    if (sscanf(params, "us[121]", targetid, rawReason))
    {
        Hud_Notify(playerid, "info", "Penggunaan", "/clearwarn [id/nama] [alasan min 10 karakter]", 4500);
        return 1;
    }
    if (targetid == INVALID_PLAYER_ID || !IsPlayerConnected(targetid) || gPlayer[targetid][pUserId] <= 0)
    {
        Hud_Notify(playerid, "error", "Clear Warn", "Target tidak ditemukan atau belum login akun DB.", 4000);
        return 1;
    }
    new cleanReason[ADMIN_REASON_MAX_LEN + 1];
    if (!Admin_ValidateReason(rawReason, cleanReason, sizeof(cleanReason)))
    {
        Hud_Notify(playerid, "error", "Clear Warn", "Alasan /clearwarn wajib diisi minimal 10 karakter.", 4500);
        return 1;
    }
    if (!Admin_CheckRateLimit(playerid, ADMIN_RL_HEAVY, "clearwarn"))
    {
        return 1;
    }
    new rpName[MAX_PLAYER_NAME + 1], prompt[192];
    Player_GetRpName(targetid, rpName, sizeof(rpName));
    format(prompt, sizeof(prompt), "Cabut SEMUA warn aktif milik %s (%d) — Alasan: %s", rpName, targetid, cleanReason);
    if (!Admin_ConsumeOrArmConfirm(playerid, ADMIN_PEND_CLEARWARNS, targetid, gPlayer[targetid][pCharId], gPlayer[targetid][pUserId], 0, cleanReason, prompt))
    {
        return 1;
    }
    Admin_BeginDbRoleVerify(playerid, ACT_CLEAR_WARN_TOOLS, ADMIN_PEND_CLEARWARNS, targetid, gPlayer[targetid][pCharId], gPlayer[targetid][pUserId], 0, cleanReason);
    return 1;
}

// =========================================================================
// 8. Perintah Investigasi Privasi Lv 5 (/getip, /aka, /akaip) & Lookup Lv 2+
// =========================================================================
CMD:getip(playerid, const params[])
{
    if (!Admin_HasActionPerm(playerid, ACT_VIEW_IDENTIFIERS))
    {
        Admin_LogAuthDenied(playerid, "cmd:getip");
        Hud_Notify(playerid, "error", "Get IP", "Perintah /getip khusus Owner terautentikasi (users.role = 5). RCON polos tidak diizinkan.", 4500);
        return 1;
    }
    new targetid;
    if (sscanf(params, "u", targetid))
    {
        Hud_Notify(playerid, "info", "Penggunaan", "/getip [id/nama]", 3500);
        return 1;
    }
    if (targetid == INVALID_PLAYER_ID || !IsPlayerConnected(targetid))
    {
        Hud_Notify(playerid, "error", "Get IP", "Target tidak ditemukan.", 4000);
        return 1;
    }
    new ip[46], rpName[MAX_PLAYER_NAME + 1], msg[192], summary[192];
    GetPlayerIp(targetid, ip, sizeof(ip));
    Player_GetRpName(targetid, rpName, sizeof(rpName));

    // Audit wajib TANPA menulis IP/serial mentah ke summary
    format(summary, sizeof(summary), "Akses /getip akun %s (user#%d) oleh %s",
        gPlayer[targetid][pAccountName], gPlayer[targetid][pUserId], gPlayer[playerid][pAccountName]);
    Db_AuditLog("admin_sec", "view_identifiers", gPlayer[playerid][pUserId], gPlayer[playerid][pCharId],
        gPlayer[targetid][pUserId], gPlayer[targetid][pCharId], summary);

    format(msg, sizeof(msg), "[IDs Lv 5] %s (%s) | IP: %s | GPCI: %s",
        rpName, gPlayer[targetid][pAccountName], ip, gAdminState[targetid][asSerial]);
    SendClientMessage(playerid, COLOR_INFO, msg);
    return 1;
}

CMD:aka(playerid, const params[])
{
    if (!Admin_HasActionPerm(playerid, ACT_VIEW_IDENTIFIERS))
    {
        Admin_LogAuthDenied(playerid, "cmd:aka");
        Hud_Notify(playerid, "error", "Cek Akun Terkait", "Perintah /aka khusus Owner terautentikasi (users.role = 5).", 4000);
        return 1;
    }
    new targetid;
    if (sscanf(params, "u", targetid))
    {
        Hud_Notify(playerid, "info", "Penggunaan", "/aka [id/nama]", 3500);
        return 1;
    }
    if (targetid == INVALID_PLAYER_ID || !IsPlayerConnected(targetid) || !Db_IsConnected())
    {
        Hud_Notify(playerid, "error", "Cek Akun Terkait", "Target tidak ditemukan atau database offline.", 4000);
        return 1;
    }

    new ip[46], summary[192], q[384];
    GetPlayerIp(targetid, ip, sizeof(ip));
    format(summary, sizeof(summary), "Akses /aka korelasi akun %s (user#%d) oleh %s",
        gPlayer[targetid][pAccountName], gPlayer[targetid][pUserId], gPlayer[playerid][pAccountName]);
    Db_AuditLog("admin_sec", "view_identifiers", gPlayer[playerid][pUserId], gPlayer[playerid][pCharId],
        gPlayer[targetid][pUserId], gPlayer[targetid][pCharId], summary);

    mysql_format(gDbHandle, q, sizeof(q),
        "SELECT id, username, role FROM users WHERE (last_ip = '%e') OR ('%e' <> '' AND last_serial = '%e') ORDER BY id DESC LIMIT 15",
        ip, gAdminState[targetid][asSerial], gAdminState[targetid][asSerial]);
    mysql_tquery(gDbHandle, q, "OnAdminAkaLoaded", "iis", playerid, gAdminState[playerid][asSessionSeq], gPlayer[targetid][pAccountName]);
    return 1;
}

CMD:akaip(playerid, const params[])
{
    if (!Admin_HasActionPerm(playerid, ACT_VIEW_IDENTIFIERS))
    {
        Admin_LogAuthDenied(playerid, "cmd:akaip");
        Hud_Notify(playerid, "error", "Cek IP Terkait", "Perintah /akaip khusus Owner terautentikasi (users.role = 5).", 4000);
        return 1;
    }
    new ipAddr[46];
    if (sscanf(params, "s[46]", ipAddr))
    {
        Hud_Notify(playerid, "info", "Penggunaan", "/akaip [alamat_ip]", 3500);
        return 1;
    }
    if (!Db_IsConnected())
    {
        Hud_Notify(playerid, "error", "Cek IP Terkait", "Database offline.", 4000);
        return 1;
    }

    new summary[160], q[256];
    format(summary, sizeof(summary), "Akses /akaip investigasi jaringan oleh %s", gPlayer[playerid][pAccountName]);
    Db_AuditLog("admin_sec", "view_identifiers", gPlayer[playerid][pUserId], gPlayer[playerid][pCharId], 0, 0, summary);

    mysql_format(gDbHandle, q, sizeof(q),
        "SELECT id, username, role FROM users WHERE last_ip = '%e' ORDER BY id DESC LIMIT 15", ipAddr);
    mysql_tquery(gDbHandle, q, "OnAdminAkaLoaded", "iis", playerid, gAdminState[playerid][asSessionSeq], "Pencarian IP");
    return 1;
}

public OnAdminAkaLoaded(adminid, seq, const headerLabel[])
{
    if (adminid < 0 || adminid >= MAX_PLAYERS || !IsPlayerConnected(adminid) || gAdminState[adminid][asSessionSeq] != seq)
    {
        return 1;
    }
    new rows = cache_num_rows();
    new hdr[128];
    format(hdr, sizeof(hdr), "=== Korelasi Akun (%s — %d akun; sinyal pendukung saja) ===", headerLabel, rows);
    SendClientMessage(adminid, COLOR_ADMIN, hdr);
    if (rows == 0)
    {
        SendClientMessage(adminid, COLOR_INFO, "Tidak ada akun lain dengan kesamaan IP/GPCI.");
        return 1;
    }
    for (new r = 0; r < rows; r++)
    {
        new uid = 0, urole = 0;
        new uname[25], line[128];
        cache_get_value_name_int(r, "id", uid);
        cache_get_value_name(r, "username", uname, sizeof(uname));
        cache_get_value_name_int(r, "role", urole);
        format(line, sizeof(line), "- User #%d: %s (Role Lv %d)", uid, uname, urole);
        SendClientMessage(adminid, COLOR_INFO, line);
    }
    return 1;
}

CMD:checkakun(playerid, const params[])
{
    if (!Admin_HasActionPerm(playerid, ACT_VIEW_BANS))
    {
        Admin_LogAuthDenied(playerid, "cmd:checkakun");
        Hud_Notify(playerid, "error", "Cek Akun", "Anda tidak memiliki izin (min. Moderator / Level 2).", 4000);
        return 1;
    }
    new uname[25];
    if (sscanf(params, "s[25]", uname))
    {
        Hud_Notify(playerid, "info", "Penggunaan", "/checkakun [username]", 3500);
        return 1;
    }
    if (!Db_IsConnected()) return 1;

    new q[640];
    mysql_format(gDbHandle, q, sizeof(q),
        "SELECT u.id, u.username, u.role, IFNULL(DATE_FORMAT(u.created_at, '%%Y-%%m-%%d'), '-') AS joined, " \
        "(SELECT COUNT(*) FROM characters c WHERE c.user_id = u.id) AS char_cnt, " \
        "(SELECT COUNT(*) FROM player_warns pw WHERE pw.user_id = u.id AND pw.active = 1) AS warn_cnt, " \
        "(SELECT COUNT(*) FROM bans b WHERE b.user_id = u.id AND b.active = 1 AND (b.expires_at IS NULL OR b.expires_at > NOW())) AS ban_cnt " \
        "FROM users u WHERE u.username = '%e' LIMIT 1",
        uname);
    mysql_tquery(gDbHandle, q, "OnAdminCheckAkunLoaded", "iis", playerid, gAdminState[playerid][asSessionSeq], uname);
    return 1;
}

public OnAdminCheckAkunLoaded(adminid, seq, const username[])
{
    if (adminid < 0 || adminid >= MAX_PLAYERS || !IsPlayerConnected(adminid) || gAdminState[adminid][asSessionSeq] != seq)
    {
        return 1;
    }
    if (cache_num_rows() == 0)
    {
        Hud_Notify(adminid, "error", "Cek Akun", "Akun tidak ditemukan.", 4000);
        return 1;
    }
    new uid = 0, role = 0, chars = 0, warns = 0, bans = 0;
    new joined[16], msg[192];
    cache_get_value_name_int(0, "id", uid);
    cache_get_value_name_int(0, "role", role);
    cache_get_value_name(0, "joined", joined, sizeof(joined));
    cache_get_value_name_int(0, "char_cnt", chars);
    cache_get_value_name_int(0, "warn_cnt", warns);
    cache_get_value_name_int(0, "ban_cnt", bans);

    format(msg, sizeof(msg), "[AKUN] %s (ID #%d) | Role Lv %d | Gabung: %s | Karakter: %d | Warn Aktif: %d | Ban Aktif: %d",
        username, uid, role, joined, chars, warns, bans);
    SendClientMessage(adminid, COLOR_INFO, msg);
    return 1;
}

CMD:ostats(playerid, const params[])
{
    if (!Admin_HasActionPerm(playerid, ACT_VIEW_BANS))
    {
        Admin_LogAuthDenied(playerid, "cmd:ostats");
        Hud_Notify(playerid, "error", "Statistik Offline", "Anda tidak memiliki izin (min. Moderator / Level 2).", 4000);
        return 1;
    }
    new cname[25];
    if (sscanf(params, "s[25]", cname))
    {
        Hud_Notify(playerid, "info", "Penggunaan", "/ostats [Nama_Karakter]", 3500);
        return 1;
    }
    if (!Db_IsConnected()) return 1;

    new q[640];
    mysql_format(gDbHandle, q, sizeof(q),
        "SELECT c.id, c.name, c.level, c.cash, c.bank, c.playtime_sec, u.username, " \
        "IF(c.jail_expires_at IS NOT NULL AND c.jail_expires_at > NOW(), TIMESTAMPDIFF(MINUTE, NOW(), c.jail_expires_at), 0) AS jail_min, " \
        "IF(c.mute_expires_at IS NOT NULL AND c.mute_expires_at > NOW(), TIMESTAMPDIFF(MINUTE, NOW(), c.mute_expires_at), 0) AS mute_min " \
        "FROM characters c INNER JOIN users u ON u.id = c.user_id WHERE c.name = '%e' LIMIT 1",
        cname);
    mysql_tquery(gDbHandle, q, "OnAdminOstatsLoaded", "iis", playerid, gAdminState[playerid][asSessionSeq], cname);
    return 1;
}

public OnAdminOstatsLoaded(adminid, seq, const charName[])
{
    if (adminid < 0 || adminid >= MAX_PLAYERS || !IsPlayerConnected(adminid) || gAdminState[adminid][asSessionSeq] != seq)
    {
        return 1;
    }
    if (cache_num_rows() == 0)
    {
        Hud_Notify(adminid, "error", "Statistik Offline", "Karakter tidak ditemukan.", 4000);
        return 1;
    }
    new cid = 0, lvl = 0, cash = 0, bank = 0, psec = 0, jmin = 0, mmin = 0;
    new uname[25], msg[224];
    cache_get_value_name_int(0, "id", cid);
    cache_get_value_name_int(0, "level", lvl);
    cache_get_value_name_int(0, "cash", cash);
    cache_get_value_name_int(0, "bank", bank);
    cache_get_value_name_int(0, "playtime_sec", psec);
    cache_get_value_name(0, "username", uname, sizeof(uname));
    cache_get_value_name_int(0, "jail_min", jmin);
    cache_get_value_name_int(0, "mute_min", mmin);

    format(msg, sizeof(msg), "[OSTATS] %s (#%d | Akun: %s) | Lv %d | Tunai: $%d | Bank: $%d | Main: %d mnt | Jail: %dm | Mute: %dm",
        charName, cid, uname, lvl, cash, bank, psec / 60, jmin, mmin);
    SendClientMessage(adminid, COLOR_INFO, msg);
    return 1;
}
