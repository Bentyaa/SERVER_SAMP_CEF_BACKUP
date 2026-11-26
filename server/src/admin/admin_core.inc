#if defined _SRC_ADMIN_CORE_INC
    #endinput
#endif
#define _SRC_ADMIN_CORE_INC

// Inti modul admin: pemuatan admin_ranks, otorisasi terpusat (Admin_HasActionPerm),
// hierarki ketat (Admin_CanActOn), validasi alasan (>= 10 karakter), rate limit,
// konfirmasi 2 langkah, re-check DB async Lv 4+, duty, dan audit log.

forward Admin_ResetPlayer(playerid);
forward Admin_OnCharacterReset(playerid);
forward Admin_OnPlayerKnockdown(playerid);
forward Admin_OnLevelChanged(playerid, oldLevel, newLevel);
forward Admin_ExecuteBanNow(adminid, targetid, targetUserId, targetCharId, durationMinutes, const reason[]);
forward Admin_ExecuteMakeAdminNow(adminid, targetid, targetUserId, targetCharId, newLevel, const reason[]);
forward AdminMod_ExecuteViewIdsNow(adminid, targetid, targetUserId, targetCharId);
forward AdminMod_ExecuteClearWarnsNow(adminid, targetid, targetUserId, targetCharId, const reason[]);
forward AdminMod_ExecuteOfflineBanNow(adminid, const username[], durationMinutes, const reason[]);
forward AdminMod_ExecuteBanIpNow(adminid, const ipAddr[], durationMinutes, const reason[]);
forward AdminMod_ExecuteUnbanIpNow(adminid, const ipAddr[], const reason[]);
forward AdminWorld_ExecuteHealAllNow(adminid, const reason[]);
forward AdminWorld_DisableDutyTools(playerid);
forward AdminWorld_SaveBackPos(playerid);
forward bool:AdminNoClip_IsActive(playerid);
forward AdminNoClip_Stop(playerid, bool:returnToOrigin, const notifyMsg[], bool:silent);
forward AdminTools_ExecuteSetLevelNow(adminid, targetid, targetUserId, targetCharId, newLevel, const reason[]);
forward AdminTools_ExecuteChangeNameNow(adminid, targetid, targetUserId, targetCharId, const newName[], const reason[]);
forward AdminTools_ExecuteScheduleMtNow(adminid, minutes, const reason[]);
forward AdminTools_ExecuteDemoteOfflineNow(adminid, const username[], const reason[]);
forward AdminTools_ExecuteSetCharSlotNow(adminid, targetid, targetUserId, targetCharId, newSlots, const reason[]);
forward AdminTools_SecondTick();
forward AdminReports_CheckTimeoutTick();
forward AdminPanel_ForceClose(playerid, const reason[]);
forward AdminPanel_SendFeedback(playerid, bool:ok, const message[]);
forward AdminPanel_SendInit(playerid);
forward AdminPanel_SendPlayers(playerid);
forward AdminPanel_SendPlayerInfo(playerid, targetid, expectedCharId);
forward Admin_StopSpectate(playerid, const notifyMsg[], bool:silent);
forward Admin_StopSpectatorsOf(targetid, const reason[]);
forward OnAdminRanksLoaded();
forward OnAdminDbRoleChecked(playerid, seq);

// Escape string aman untuk payload JSON menuju UI CEF
stock Admin_JsonEscape(const src[], dst[], dstLen)
{
    new out = 0;
    for (new i = 0; src[i] != '\0' && out < dstLen - 2; i++)
    {
        new ch = src[i] & 0xFF;
        if (ch == '"' || ch == '\\')
        {
            if (out >= dstLen - 3) break;
            dst[out++] = '\\';
            dst[out++] = ch;
        }
        else if (ch == '\r' || ch == '\n' || ch == '\t')
        {
            dst[out++] = ' ';
        }
        else if (ch >= 32 && ch != 127)
        {
            dst[out++] = ch;
        }
    }
    dst[out] = '\0';
}

stock Admin_InitAll()
{
    for (new i = 0; i < MAX_PLAYERS; i++)
    {
        gAdminState[i][asDutyLabel] = STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID;
        Admin_ResetPlayer(i);
    }
}

stock Admin_LoadRanksFromDb()
{
    if (!Db_IsConnected())
    {
        print("[ADMIN] Database tidak aktif; menggunakan definisi admin_ranks bawaan.");
        return 0;
    }

    mysql_tquery(
        gDbHandle,
        "SELECT level, code, display_name, color_hex, LEAST(max_ban_minutes, 2147483647) AS max_ban_minutes, can_perm_ban, can_open_panel FROM admin_ranks ORDER BY level ASC",
        "OnAdminRanksLoaded"
    );
    return 1;
}

public OnAdminRanksLoaded()
{
    new rows = cache_num_rows();
    new loaded = 0;
    for (new i = 0; i < rows; i++)
    {
        new lvl = -1;
        cache_get_value_name_int(i, "level", lvl);
        if (lvl < 0 || lvl > ADMIN_MAX_LEVEL)
        {
            continue;
        }

        new maxMin = 0, canPerm = 0, canPanel = 0;
        cache_get_value_name(i, "code", gAdminRanks[lvl][arCode], 25);
        cache_get_value_name(i, "display_name", gAdminRanks[lvl][arDisplayName], 33);
        cache_get_value_name(i, "color_hex", gAdminRanks[lvl][arColorHex], 8);
        cache_get_value_name_int(i, "max_ban_minutes", maxMin);
        cache_get_value_name_int(i, "can_perm_ban", canPerm);
        cache_get_value_name_int(i, "can_open_panel", canPanel);

        // Clamp ke int32 positif untuk Pawn jika 4294967295
        gAdminRanks[lvl][arMaxBanMinutes] = (maxMin < 0) ? 2147483647 : maxMin;
        gAdminRanks[lvl][arCanPermBan] = (canPerm != 0);
        gAdminRanks[lvl][arCanOpenPanel] = (canPanel != 0);
        loaded++;
    }
    printf("[ADMIN] Memuat %d definisi rank dari tabel admin_ranks.", loaded);
    return 1;
}

stock Admin_ClampLevel(level)
{
    if (level < 0) return 0;
    if (level > ADMIN_MAX_LEVEL) return ADMIN_MAX_LEVEL;
    return level;
}

stock Admin_GetLevel(playerid)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS || !IsPlayerConnected(playerid))
    {
        return 0;
    }
    return Admin_ClampLevel(gPlayer[playerid][pAdminLevel]);
}

stock Admin_GetRankName(level, dest[], len)
{
    new lvl = Admin_ClampLevel(level);
    format(dest, len, "%s", gAdminRanks[lvl][arDisplayName]);
}

stock Admin_GetRankColorHex(level, dest[], len)
{
    new lvl = Admin_ClampLevel(level);
    format(dest, len, "%s", gAdminRanks[lvl][arColorHex]);
}

stock Admin_GetMaxBanMinutes(level)
{
    new lvl = Admin_ClampLevel(level);
    return gAdminRanks[lvl][arMaxBanMinutes];
}

stock bool:Admin_CanPermBan(level)
{
    new lvl = Admin_ClampLevel(level);
    return gAdminRanks[lvl][arCanPermBan];
}

stock bool:Admin_IsDuty(playerid)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS)
    {
        return false;
    }
    return gAdminState[playerid][asDuty];
}

// Cek otorisasi aksi terpusat — SATU sumber kebenaran untuk command & event CEF admin:*
stock bool:Admin_HasActionPerm(playerid, E_ADMIN_ACTION:action)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS || !IsPlayerConnected(playerid))
    {
        return false;
    }

    new minLvl = gAdminActionMinLevel[action];
    if (minLvl >= ADMIN_LOCKED_LEVEL)
    {
        return false;
    }

    if (gAdminActionForbidsRconOnly[action])
    {
        // Aksi sensitif Lv 5 (makeadmin, setmoney, givemoney, identifiers):
        // WAJIB akun database terautentikasi dengan users.role >= minLvl, BUKAN RCON polos.
        return (gPlayer[playerid][pAccountAuthed] && gPlayer[playerid][pUserId] > 0 && Admin_GetLevel(playerid) >= minLvl);
    }

    if (gPlayer[playerid][pAccountAuthed] && Admin_GetLevel(playerid) >= minLvl)
    {
        return true;
    }

    // RCON hanya jalur darurat untuk aksi non-sensitif (di bawah Lv 5)
    if (minLvl < 5 && IsPlayerAdmin(playerid))
    {
        return true;
    }
    return false;
}

stock bool:Admin_HasLevel(playerid, minLevel)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS || !IsPlayerConnected(playerid))
    {
        return false;
    }
    if (minLevel >= 5)
    {
        return (gPlayer[playerid][pAccountAuthed] && gPlayer[playerid][pUserId] > 0 && Admin_GetLevel(playerid) >= minLevel);
    }
    if (gPlayer[playerid][pAccountAuthed] && Admin_GetLevel(playerid) >= minLevel)
    {
        return true;
    }
    return IsPlayerAdmin(playerid);
}

// Hierarki ketat: pelaku WAJIB memiliki level lebih tinggi (actor > target)
stock bool:Admin_CanActOn(actorid, targetid, bool:allowSelf = false)
{
    if (!IsPlayerConnected(actorid) || !IsPlayerConnected(targetid))
    {
        return false;
    }
    if (actorid == targetid)
    {
        return allowSelf;
    }
    new actorLvl = Admin_GetLevel(actorid);
    new targetLvl = Admin_GetLevel(targetid);
    return (actorLvl > targetLvl);
}

stock Admin_LogAuthDenied(playerid, const context[], targetid = INVALID_PLAYER_ID)
{
    new actorName[MAX_PLAYER_NAME + 1], summary[192];
    Player_GetRpName(playerid, actorName, sizeof(actorName));
    new targetUserId = (targetid != INVALID_PLAYER_ID && IsPlayerConnected(targetid)) ? gPlayer[targetid][pUserId] : 0;
    new targetCharId = (targetid != INVALID_PLAYER_ID && IsPlayerConnected(targetid)) ? gPlayer[targetid][pCharId] : 0;
    format(summary, sizeof(summary), "Penolakan hak akses '%s' oleh %s (akun:%s lv:%d rcon:%d)",
        context, actorName, gPlayer[playerid][pAccountName], Admin_GetLevel(playerid), IsPlayerAdmin(playerid) ? 1 : 0);
    Db_AuditLog("admin_sec", "auth_denied", gPlayer[playerid][pUserId], gPlayer[playerid][pCharId], targetUserId, targetCharId, summary);
}

stock Admin_LogHierarchyDenied(actorid, targetid, const actionName[])
{
    new actorName[MAX_PLAYER_NAME + 1], targetName[MAX_PLAYER_NAME + 1], summary[192];
    Player_GetRpName(actorid, actorName, sizeof(actorName));
    Player_GetRpName(targetid, targetName, sizeof(targetName));
    format(summary, sizeof(summary), "Hierarki ditolak pada '%s': %s (Lv %d) mencoba menindak %s (Lv %d)",
        actionName, actorName, Admin_GetLevel(actorid), targetName, Admin_GetLevel(targetid));
    Db_AuditLog("admin_sec", "hierarchy_denied", gPlayer[actorid][pUserId], gPlayer[actorid][pCharId],
        gPlayer[targetid][pUserId], gPlayer[targetid][pCharId], summary);
}

// Sanitasi string bebas karakter kontrol & trim spasi awal/akhir
stock bool:Admin_SanitizeText(const raw[], clean[], cleanLen, minLen, maxLen)
{
    new out = 0;
    new bool:prevSpace = true;
    new maxCopy = (cleanLen - 1 < maxLen) ? (cleanLen - 1) : maxLen;

    for (new i = 0; raw[i] != '\0' && out < maxCopy; i++)
    {
        new ch = raw[i] & 0xFF;
        if (ch < 32 || ch == 127)
        {
            continue;
        }
        if (ch == ' ')
        {
            if (prevSpace)
            {
                continue;
            }
            prevSpace = true;
            clean[out++] = ' ';
        }
        else
        {
            prevSpace = false;
            clean[out++] = ch;
        }
    }
    while (out > 0 && clean[out - 1] == ' ')
    {
        out--;
    }
    clean[out] = '\0';

    return (out >= minLen && out <= maxLen);
}

stock bool:Admin_ValidateReason(const raw[], clean[], cleanLen)
{
    return Admin_SanitizeText(raw, clean, cleanLen, ADMIN_REASON_MIN_LEN, ADMIN_REASON_MAX_LEN);
}

stock bool:Admin_CheckRateLimit(playerid, E_ADMIN_RL_BUCKET:bucket, const actionLabel[])
{
    new now = GetTickCount();
    new lastTick = 0;
    new cooldownMs = ADMIN_RL_ACTION_MS;

    switch (bucket)
    {
        case ADMIN_RL_ACTION:     { lastTick = gAdminState[playerid][asLastActionTick];    cooldownMs = ADMIN_RL_ACTION_MS; }
        case ADMIN_RL_DM:         { lastTick = gAdminState[playerid][asLastDmTick];        cooldownMs = ADMIN_RL_DM_MS; }
        case ADMIN_RL_BAN:        { lastTick = gAdminState[playerid][asLastBanTick];       cooldownMs = ADMIN_RL_BAN_MS; }
        case ADMIN_RL_HEAVY:      { lastTick = gAdminState[playerid][asLastHeavyTick];     cooldownMs = ADMIN_RL_HEAVY_MS; }
        case ADMIN_RL_ANNOUNCE:   { lastTick = gAdminState[playerid][asLastAnnounceTick];  cooldownMs = ADMIN_RL_ANNOUNCE_MS; }
        case ADMIN_RL_CLEAR_AREA: { lastTick = gAdminState[playerid][asLastClearAreaTick]; cooldownMs = ADMIN_RL_CLEAR_AREA_MS; }
        case ADMIN_RL_HEAL_ALL:   { lastTick = gAdminState[playerid][asLastHealAllTick];   cooldownMs = ADMIN_RL_HEAL_ALL_MS; }
    }

    if (lastTick != 0 && (now - lastTick) >= 0 && (now - lastTick) < cooldownMs)
    {
        new remSec = ((cooldownMs - (now - lastTick)) + 999) / 1000;
        new msg[128];
        format(msg, sizeof(msg), "Tunggu %d detik sebelum menjalankan '%s' lagi.", remSec, actionLabel);
        Hud_Notify(playerid, "warning", "Batas Laju", msg, 3500);

        if (gAdminState[playerid][asRlWindowTick] == 0 || (now - gAdminState[playerid][asRlWindowTick]) > ADMIN_RL_WINDOW_MS)
        {
            gAdminState[playerid][asRlWindowTick] = now;
            gAdminState[playerid][asRlViolationCount] = 1;
        }
        else
        {
            gAdminState[playerid][asRlViolationCount]++;
            if (gAdminState[playerid][asRlViolationCount] == ADMIN_RL_AUDIT_THRESHOLD)
            {
                new summary[160];
                format(summary, sizeof(summary), "Rate limit berulang pada '%s' oleh akun %s (Lv %d)",
                    actionLabel, gPlayer[playerid][pAccountName], Admin_GetLevel(playerid));
                Db_AuditLog("admin_sec", "rate_limited", gPlayer[playerid][pUserId], gPlayer[playerid][pCharId], 0, 0, summary);
            }
        }
        return false;
    }

    switch (bucket)
    {
        case ADMIN_RL_ACTION:     gAdminState[playerid][asLastActionTick] = now;
        case ADMIN_RL_DM:         gAdminState[playerid][asLastDmTick] = now;
        case ADMIN_RL_BAN:        gAdminState[playerid][asLastBanTick] = now;
        case ADMIN_RL_HEAVY:      gAdminState[playerid][asLastHeavyTick] = now;
        case ADMIN_RL_ANNOUNCE:   gAdminState[playerid][asLastAnnounceTick] = now;
        case ADMIN_RL_CLEAR_AREA: gAdminState[playerid][asLastClearAreaTick] = now;
        case ADMIN_RL_HEAL_ALL:   gAdminState[playerid][asLastHealAllTick] = now;
    }
    return true;
}

stock Admin_ClearConfirm(playerid)
{
    gAdminState[playerid][asConfirmActive] = false;
    gAdminState[playerid][asConfirmKind] = ADMIN_PEND_NONE;
    gAdminState[playerid][asConfirmTargetId] = INVALID_PLAYER_ID;
    gAdminState[playerid][asConfirmTargetCharId] = 0;
    gAdminState[playerid][asConfirmTargetUserId] = 0;
    gAdminState[playerid][asConfirmParam] = 0;
    gAdminState[playerid][asConfirmReason][0] = '\0';
    gAdminState[playerid][asConfirmExpiresTick] = 0;
}

// Konfirmasi 2 langkah untuk perintah destruktif di chat:
// Panggilan 1 menyimpan pending token (30 detik) dan mengembalikan false.
// Panggilan 2 dengan parameter persis sama dalam 30 detik mengonsumsi token dan mengembalikan true.
stock bool:Admin_ConsumeOrArmConfirm(playerid, E_ADMIN_PENDING_KIND:kind, targetid, targetCharId, targetUserId, param, const reason[], const summaryPrompt[])
{
    new now = GetTickCount();
    if (gAdminState[playerid][asConfirmActive])
    {
        new bool:notExpired = ((gAdminState[playerid][asConfirmExpiresTick] - now) > 0);
        if (notExpired
            && gAdminState[playerid][asConfirmKind] == kind
            && gAdminState[playerid][asConfirmTargetId] == targetid
            && gAdminState[playerid][asConfirmTargetCharId] == targetCharId
            && gAdminState[playerid][asConfirmTargetUserId] == targetUserId
            && gAdminState[playerid][asConfirmParam] == param
            && !strcmp(gAdminState[playerid][asConfirmReason], reason, false))
        {
            Admin_ClearConfirm(playerid);
            return true;
        }
    }

    gAdminState[playerid][asConfirmActive] = true;
    gAdminState[playerid][asConfirmKind] = kind;
    gAdminState[playerid][asConfirmTargetId] = targetid;
    gAdminState[playerid][asConfirmTargetCharId] = targetCharId;
    gAdminState[playerid][asConfirmTargetUserId] = targetUserId;
    gAdminState[playerid][asConfirmParam] = param;
    format(gAdminState[playerid][asConfirmReason], ADMIN_REASON_MAX_LEN + 1, "%s", reason);
    gAdminState[playerid][asConfirmExpiresTick] = now + ADMIN_CONFIRM_TTL_MS;

    new msg[224];
    format(msg, sizeof(msg), "%s — Ulangi perintah yang sama dalam 30 detik untuk konfirmasi.", summaryPrompt);
    Hud_Notify(playerid, "warning", "Konfirmasi 2 Langkah", msg, 6500);
    return false;
}

stock Admin_DestroyDutyLabel(playerid)
{
    if (IsValidDynamic3DTextLabel(gAdminState[playerid][asDutyLabel]))
    {
        DestroyDynamic3DTextLabel(gAdminState[playerid][asDutyLabel]);
    }
    gAdminState[playerid][asDutyLabel] = STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID;
}

stock Admin_SetDuty(playerid, bool:enable, bool:silent = false)
{
    if (!IsPlayerConnected(playerid))
    {
        return 0;
    }

    if (enable)
    {
        if (gAdminState[playerid][asDuty])
        {
            return 1;
        }
        Admin_DestroyDutyLabel(playerid);

        new rankName[33], rpName[MAX_PLAYER_NAME + 1], labelText[128];
        Admin_GetRankName(Admin_GetLevel(playerid), rankName, sizeof(rankName));
        Player_GetRpName(playerid, rpName, sizeof(rpName));
        format(labelText, sizeof(labelText), "[ON DUTY - %s]%s\n%s (ID: %d)",
            rankName, gAdminState[playerid][asGodMode] ? " [GOD]" : "", rpName, playerid);

        gAdminState[playerid][asDuty] = true;
        gAdminState[playerid][asDutyLabel] = CreateDynamic3DTextLabel(labelText, COLOR_ADMIN_DUTY, 0.0, 0.0, 0.35, 25.0, playerid, INVALID_VEHICLE_ID, 1);
        SetPlayerColor(playerid, COLOR_ADMIN_DUTY);

        if (!silent)
        {
            new summary[128], notice[144];
            format(summary, sizeof(summary), "Admin %s (%s) mulai On Duty", rpName, rankName);
            Db_AuditLog("admin", "aduty_on", gPlayer[playerid][pUserId], gPlayer[playerid][pCharId], 0, 0, summary);
            format(notice, sizeof(notice), "[STAFF] %s %s sekarang ON DUTY.", rankName, rpName);
            Admin_SendStaffMessage(COLOR_ADMIN_CHAT, notice);
        }
    }
    else
    {
        AdminNoClip_Stop(playerid, false, "[NOCLIP] Mode NoClip dimatikan otomatis karena Off Duty.", silent);
        AdminWorld_DisableDutyTools(playerid);
        if (!gAdminState[playerid][asDuty])
        {
            Admin_DestroyDutyLabel(playerid);
            return 1;
        }
        Admin_DestroyDutyLabel(playerid);
        gAdminState[playerid][asDuty] = false;
        SetPlayerColor(playerid, COLOR_PLAYER_DEFAULT);

        if (!silent)
        {
            new rankName[33], rpName[MAX_PLAYER_NAME + 1], summary[128], notice[144];
            Admin_GetRankName(Admin_GetLevel(playerid), rankName, sizeof(rankName));
            Player_GetRpName(playerid, rpName, sizeof(rpName));
            format(summary, sizeof(summary), "Admin %s (%s) selesai Off Duty", rpName, rankName);
            Db_AuditLog("admin", "aduty_off", gPlayer[playerid][pUserId], gPlayer[playerid][pCharId], 0, 0, summary);
            format(notice, sizeof(notice), "[STAFF] %s %s sekarang OFF DUTY.", rankName, rpName);
            Admin_SendStaffMessage(COLOR_ADMIN_CHAT, notice);
        }
    }
    return 1;
}

stock Admin_SendStaffMessage(color, const message[])
{
    for (new idx = 0; idx < gConnectedCount; idx++)
    {
        new i = gConnectedPlayers[idx];
        if (IsPlayerConnected(i) && gPlayer[i][pLoggedIn] && Admin_HasActionPerm(i, ACT_ADMIN_CHAT))
        {
            SendClientMessage(i, color, message);
        }
    }
}

public Admin_OnLevelChanged(playerid, oldLevel, newLevel)
{
    if (!IsPlayerConnected(playerid))
    {
        return 1;
    }

    Admin_ClearConfirm(playerid);

    if (newLevel < 1)
    {
        AdminNoClip_Stop(playerid, true, "[NOCLIP] Akses admin dicabut; mode NoClip dihentikan.", false);
        AdminWorld_DisableDutyTools(playerid);
        if (gAdminState[playerid][asDuty])
        {
            Admin_SetDuty(playerid, false, true);
        }
        Admin_StopSpectate(playerid, "[SPECTATE] Akses admin dicabut; mode spectate dihentikan.", false);
        gPlayer[playerid][pAdminHidden] = false;
        AdminPanel_ForceClose(playerid, "Akses admin Anda telah dicabut; panel ditutup otomatis.");
        if (oldLevel >= 1)
        {
            Hud_Notify(playerid, "warning", "Akses Admin", "Akses admin Anda telah dicabut. Mode tugas dimatikan.", 5000);
        }
    }
    else if (newLevel != oldLevel)
    {
        if (newLevel < gAdminActionMinLevel[ACT_GOD_MODE])
        {
            gAdminState[playerid][asGodMode] = false;
        }
        if (newLevel < gAdminActionMinLevel[ACT_NOCLIP])
        {
            AdminNoClip_Stop(playerid, true, "[NOCLIP] Level admin turun di bawah syarat NoClip; mode dihentikan.", false);
        }
        if (newLevel < gAdminActionMinLevel[ACT_AHIDE_STAFF])
        {
            gPlayer[playerid][pAdminHidden] = false;
        }
        // Penutupan otomatis setiap kali level admin berubah (turun maupun naik) agar hak UI tidak usang
        AdminPanel_ForceClose(playerid, "Level admin Anda berubah; panel ditutup otomatis. Buka ulang /tx.");
        // Refresh label duty dengan nama rank baru bila sedang on-duty
        if (gAdminState[playerid][asDuty])
        {
            Admin_SetDuty(playerid, false, true);
            Admin_SetDuty(playerid, true, true);
        }
    }
    return 1;
}

public Admin_OnPlayerKnockdown(playerid)
{
    if (!IsPlayerConnected(playerid))
    {
        return 1;
    }
    Admin_ClearConfirm(playerid);
    AdminPanel_ForceClose(playerid, "Panel ditutup otomatis karena Anda pingsan.");
    AdminNoClip_Stop(playerid, true, "[NOCLIP] Mode NoClip dihentikan otomatis karena Anda pingsan.", false);
    Admin_StopSpectate(playerid, "[SPECTATE] Mode spectate dihentikan otomatis karena Anda pingsan.", false);
    if (gAdminState[playerid][asDuty])
    {
        Admin_SetDuty(playerid, false, true);
        Hud_Notify(playerid, "warning", "Admin Duty", "Mode On Duty dimatikan otomatis karena Anda pingsan.", 4500);
    }
    return 1;
}

public Admin_OnCharacterReset(playerid)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS)
    {
        return 1;
    }
    Admin_ClearConfirm(playerid);
    AdminWorld_DisableDutyTools(playerid);
    Admin_DestroyDutyLabel(playerid);
    gAdminState[playerid][asDuty] = false;
    gAdminState[playerid][asGodMode] = false;
    gAdminState[playerid][asWaypointTp] = false;
    gAdminState[playerid][asPlayerIdsOn] = false;
    gAdminState[playerid][asHasBackPos] = false;
    gAdminState[playerid][asFrozen] = false;
    gAdminState[playerid][asJailed] = false;
    gAdminState[playerid][asJailRemSec] = 0;
    gAdminState[playerid][asJailReason][0] = '\0';
    gAdminState[playerid][asMuted] = false;
    gAdminState[playerid][asMuteRemSec] = 0;
    gAdminState[playerid][asMuteReason][0] = '\0';
    gAdminState[playerid][asActiveWarnCount] = 0;
    gAdminState[playerid][asSessionStartTick] = 0;
    gAdminState[playerid][asLastRefreshTick] = 0;
    gAdminState[playerid][asLastQueryTick] = 0;
    gAdminState[playerid][pAdminSpectating] = false;
    gAdminState[playerid][pAdminSpecTarget] = INVALID_PLAYER_ID;
    gAdminState[playerid][pAdminSpecTargetCharId] = 0;
    gAdminState[playerid][pAdminSpecRestoring] = false;
    gAdminState[playerid][pAdminSpecLastVehId] = 0;
    gAdminState[playerid][pAdminSpecLastInt] = 0;
    gAdminState[playerid][pAdminSpecLastVw] = 0;
    if (gAdminState[playerid][pAdminNoClipObj] != 0 && gAdminState[playerid][pAdminNoClipObj] != INVALID_OBJECT_ID && IsPlayerConnected(playerid))
    {
        DestroyPlayerObject(playerid, gAdminState[playerid][pAdminNoClipObj]);
    }
    gAdminState[playerid][pAdminNoClip] = false;
    gAdminState[playerid][pAdminNoClipRestoring] = false;
    gAdminState[playerid][pAdminNoClipObj] = INVALID_OBJECT_ID;
    gAdminState[playerid][pAdminNoClipLastTick] = 0;
    gAdminState[playerid][pAdminNoClipLastDir] = 0;
    gAdminState[playerid][asDbVerifyBusy] = false;
    gAdminState[playerid][asDbVerifyKind] = ADMIN_PEND_NONE;
    gAdminState[playerid][asDbVerifyStr][0] = '\0';
    gAdminState[playerid][asSessionSeq]++;
    return 1;
}

public Admin_ResetPlayer(playerid)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS)
    {
        return 1;
    }
    Admin_OnCharacterReset(playerid);
    gAdminState[playerid][asSerial][0] = '\0';
    gAdminState[playerid][asLastReportTick] = 0;
    gAdminState[playerid][asLastActionTick] = 0;
    gAdminState[playerid][asLastDmTick] = 0;
    gAdminState[playerid][asLastBanTick] = 0;
    gAdminState[playerid][asLastHeavyTick] = 0;
    gAdminState[playerid][asLastAnnounceTick] = 0;
    gAdminState[playerid][asLastClearAreaTick] = 0;
    gAdminState[playerid][asLastHealAllTick] = 0;
    gAdminState[playerid][asRlViolationCount] = 0;
    gAdminState[playerid][asRlWindowTick] = 0;
    return 1;
}

// =========================================================================
// Re-verifikasi DB Async untuk Aksi Destruktif Lv 4+ (anti-demosi via DB langsung)
// =========================================================================
stock bool:Admin_BeginDbRoleVerify(playerid, E_ADMIN_ACTION:action, E_ADMIN_PENDING_KIND:kind, targetid, targetCharId, targetUserId, param, const reason[], const auxStr[] = "")
{
    if (!Db_IsConnected() || !gPlayer[playerid][pAccountAuthed] || gPlayer[playerid][pUserId] <= 0)
    {
        Hud_Notify(playerid, "error", "Verifikasi Admin", "Verifikasi akun database diperlukan untuk aksi ini.", 4500);
        return false;
    }
    if (gAdminState[playerid][asDbVerifyBusy])
    {
        Hud_Notify(playerid, "warning", "Verifikasi Admin", "Verifikasi izin aksi sebelumnya masih diproses. Tunggu sesaat.", 4000);
        return false;
    }

    gAdminState[playerid][asDbVerifyBusy] = true;
    gAdminState[playerid][asDbVerifyAction] = action;
    gAdminState[playerid][asDbVerifyKind] = kind;
    gAdminState[playerid][asDbVerifyTargetId] = targetid;
    gAdminState[playerid][asDbVerifyTargetCharId] = targetCharId;
    gAdminState[playerid][asDbVerifyTargetUserId] = targetUserId;
    gAdminState[playerid][asDbVerifyParam] = param;
    format(gAdminState[playerid][asDbVerifyStr], 65, "%s", auxStr);
    format(gAdminState[playerid][asDbVerifyReason], ADMIN_REASON_MAX_LEN + 1, "%s", reason);

    new query[128];
    mysql_format(gDbHandle, query, sizeof(query), "SELECT role FROM users WHERE id = %d LIMIT 1", gPlayer[playerid][pUserId]);
    mysql_tquery(gDbHandle, query, "OnAdminDbRoleChecked", "ii", playerid, gAdminState[playerid][asSessionSeq]);
    return true;
}

public OnAdminDbRoleChecked(playerid, seq)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS || !IsPlayerConnected(playerid) || gAdminState[playerid][asSessionSeq] != seq)
    {
        return 1;
    }

    gAdminState[playerid][asDbVerifyBusy] = false;

    new E_ADMIN_ACTION:action = gAdminState[playerid][asDbVerifyAction];
    new E_ADMIN_PENDING_KIND:kind = gAdminState[playerid][asDbVerifyKind];
    new targetid = gAdminState[playerid][asDbVerifyTargetId];
    new targetCharId = gAdminState[playerid][asDbVerifyTargetCharId];
    new targetUserId = gAdminState[playerid][asDbVerifyTargetUserId];
    new param = gAdminState[playerid][asDbVerifyParam];
    new auxStr[65], reason[ADMIN_REASON_MAX_LEN + 1];
    format(auxStr, sizeof(auxStr), "%s", gAdminState[playerid][asDbVerifyStr]);
    format(reason, sizeof(reason), "%s", gAdminState[playerid][asDbVerifyReason]);
    gAdminState[playerid][asDbVerifyKind] = ADMIN_PEND_NONE;
    gAdminState[playerid][asDbVerifyStr][0] = '\0';

    new dbRole = 0;
    if (cache_num_rows() > 0)
    {
        cache_get_value_name_int(0, "role", dbRole);
    }
    dbRole = Admin_ClampLevel(dbRole);

    new oldRole = Admin_GetLevel(playerid);
    if (dbRole != oldRole)
    {
        gPlayer[playerid][pAdminLevel] = dbRole;
        Admin_OnLevelChanged(playerid, oldRole, dbRole);
    }

    new requiredLvl = gAdminActionMinLevel[action];
    if (dbRole < requiredLvl)
    {
        new summary[192];
        format(summary, sizeof(summary), "Re-check DB gagal untuk aksi %d: akun %s cache Lv %d namun DB Lv %d (butuh Lv %d)",
            _:action, gPlayer[playerid][pAccountName], oldRole, dbRole, requiredLvl);
        Db_AuditLog("admin_sec", "db_role_mismatch", gPlayer[playerid][pUserId], gPlayer[playerid][pCharId], targetUserId, targetCharId, summary);
        Hud_Notify(playerid, "error", "Verifikasi Admin", "Izin Anda di database telah berubah. Aksi dibatalkan.", 4500);
        AdminPanel_SendFeedback(playerid, false, "Izin Anda di database telah berubah. Aksi dibatalkan.");
        return 1;
    }

    // Aksi berbasis string offline/IP tidak memerlukan slot target online
    if (kind == ADMIN_PEND_BAN_OFFLINE)
    {
        AdminMod_ExecuteOfflineBanNow(playerid, auxStr, param, reason);
        return 1;
    }
    if (kind == ADMIN_PEND_BAN_IP)
    {
        AdminMod_ExecuteBanIpNow(playerid, auxStr, param, reason);
        return 1;
    }
    if (kind == ADMIN_PEND_UNBAN_IP)
    {
        AdminMod_ExecuteUnbanIpNow(playerid, auxStr, reason);
        return 1;
    }
    if (kind == ADMIN_PEND_HEAL_ALL)
    {
        AdminWorld_ExecuteHealAllNow(playerid, reason);
        return 1;
    }
    if (kind == ADMIN_PEND_SCHEDULEMT)
    {
        AdminTools_ExecuteScheduleMtNow(playerid, param, reason);
        return 1;
    }
    if (kind == ADMIN_PEND_DEMOTE_OFF)
    {
        AdminTools_ExecuteDemoteOfflineNow(playerid, auxStr, reason);
        return 1;
    }

    // Validasi ulang target online (anti slot-reuse selama query async berlangsung)
    if (targetid == INVALID_PLAYER_ID || !IsPlayerConnected(targetid)
        || gPlayer[targetid][pUserId] != targetUserId
        || (targetCharId > 0 && gPlayer[targetid][pCharId] != targetCharId))
    {
        Hud_Notify(playerid, "error", "Admin", "Target telah keluar atau berganti sesi. Aksi dibatalkan demi keamanan.", 4500);
        AdminPanel_SendFeedback(playerid, false, "Target telah keluar atau berganti sesi. Aksi dibatalkan.");
        return 1;
    }

    // Validasi ulang hierarki pasca re-check DB
    if (kind == ADMIN_PEND_BAN || kind == ADMIN_PEND_MAKEADMIN)
    {
        if (!Admin_CanActOn(playerid, targetid, false))
        {
            Admin_LogHierarchyDenied(playerid, targetid, "db_verified_action");
            Hud_Notify(playerid, "error", "Admin", "Tidak dapat menindak admin dengan level setara atau lebih tinggi.", 4500);
            AdminPanel_SendFeedback(playerid, false, "Tidak dapat menindak admin dengan level setara atau lebih tinggi.");
            return 1;
        }
    }

    switch (kind)
    {
        case ADMIN_PEND_BAN:
        {
            Admin_ExecuteBanNow(playerid, targetid, targetUserId, targetCharId, param, reason);
        }
        case ADMIN_PEND_SETMONEY:
        {
            if (Econ_AdminSetCash(playerid, targetid, param, reason))
            {
                AdminPanel_SendFeedback(playerid, true, "Memproses Set Money melalui API Ekonomi...");
            }
            else
            {
                AdminPanel_SendFeedback(playerid, false, "Gagal memulai Set Money via API Ekonomi (target sibuk atau DB offline).");
            }
        }
        case ADMIN_PEND_GIVEMONEY:
        {
            if (Econ_AdminGiveCash(playerid, targetid, param, reason))
            {
                AdminPanel_SendFeedback(playerid, true, "Memproses Give Money melalui API Ekonomi...");
            }
            else
            {
                AdminPanel_SendFeedback(playerid, false, "Gagal memulai Give Money via API Ekonomi (target sibuk atau DB offline).");
            }
        }
        case ADMIN_PEND_MAKEADMIN:
        {
            Admin_ExecuteMakeAdminNow(playerid, targetid, targetUserId, targetCharId, param, reason);
        }
        case ADMIN_PEND_VIEW_IDS:
        {
            AdminMod_ExecuteViewIdsNow(playerid, targetid, targetUserId, targetCharId);
        }
        case ADMIN_PEND_CLEARWARNS:
        {
            AdminMod_ExecuteClearWarnsNow(playerid, targetid, targetUserId, targetCharId, reason);
        }
        case ADMIN_PEND_SETBANKMONEY:
        {
            if (Econ_AdminSetBank(playerid, targetid, param, reason))
            {
                AdminPanel_SendFeedback(playerid, true, "Memproses Set Bank Money melalui API Ekonomi...");
            }
            else
            {
                AdminPanel_SendFeedback(playerid, false, "Gagal memulai Set Bank Money via API Ekonomi.");
            }
        }
        case ADMIN_PEND_SETLEVEL:
        {
            AdminTools_ExecuteSetLevelNow(playerid, targetid, targetUserId, targetCharId, param, reason);
        }
        case ADMIN_PEND_CHANGENAME:
        {
            AdminTools_ExecuteChangeNameNow(playerid, targetid, targetUserId, targetCharId, auxStr, reason);
        }
        case ADMIN_PEND_SETCHARSLOT:
        {
            AdminTools_ExecuteSetCharSlotNow(playerid, targetid, targetUserId, targetCharId, param, reason);
        }
        case ADMIN_PEND_NONE, ADMIN_PEND_BAN_OFFLINE, ADMIN_PEND_BAN_IP, ADMIN_PEND_UNBAN_IP, ADMIN_PEND_HEAL_ALL, ADMIN_PEND_SCHEDULEMT, ADMIN_PEND_DEMOTE_OFF:
        {
            return 1;
        }
    }
    return 1;
}
