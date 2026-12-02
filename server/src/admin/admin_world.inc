#if defined _SRC_ADMIN_WORLD_INC
    #endinput
#endif
#define _SRC_ADMIN_WORLD_INC

// Modul Kontrol Utama & Dunia (Irisan 4 — Tab Main & Tab Pengumuman, tanpa migrasi DB):
//   - Player Mode: Normal / God Mode (Lv 2+, wajib on-duty, badge [GOD], HP terjaga)
//   - Teleport: Waypoint (OnPlayerClickMap, Lv 1+ wajib on-duty), Coords (/gotoco, Lv 2+), Teleport Back,
//     /gotols, /gotosf, /sendto, /sendtoplayer
//   - Vehicle: Fix Vehicle (/afix) & Delete Vehicle (/dveh) khusus kendaraan dikendarai (Lv 2+); Spawn terkunci
//   - Heal: Heal Self (Lv 1+) & Heal All (/healall, Lv 4+ re-check DB + 4 kontrol destruktif, cooldown 60 dtk)
//   - World Tools: Toggle Player IDs (/ntag, on-duty <= 40m via Streamer per-admin),
//     Clear Area (Lv 3+, HANYA kendaraan kosong <= 100m, 4 kontrol destruktif, cooldown 30 dtk),
//     Copy Coords, Send Announcement (/ann, /annp, Tab Pengumuman, Lv 2+, cooldown 10 dtk),
//     /settime, /setweather, /togooc, /clearallchat
//   - Nol %s di mysql_format, nol mysql_query sinkron, nol gettime() Pawn.

forward OnAdminAnnouncementsLoaded(playerid, seq);
forward OnAdminDisconnectMarkerExpire(slot);
forward AdminWorld_SpawnDisconnectMarker(playerid, reason);
forward Veh_AdminSpawn(adminid, modelid, color1, color2);
forward Veh_OnAdminDestroyVehicle(vehicleid);

// Pool penanda 3D Text lokasi pemain disconnect / timeout / crash (Poin #9)
enum E_DISCONNECT_MARKER
{
    bool:dmUsed,
    STREAMER_TAG_3D_TEXT_LABEL:dmLabel,
    dmTimer
};
static gDisconnectMarkers[ADMIN_DISCONNECT_MARKER_MAX][E_DISCONNECT_MARKER];
static gCustomQuitReason[MAX_PLAYERS][64];
static bool:gHasCustomQuitReason[MAX_PLAYERS];

stock AdminWorld_SetCustomQuitReason(playerid, const reason[])
{
    if (playerid < 0 || playerid >= MAX_PLAYERS) return 0;
    gHasCustomQuitReason[playerid] = true;
    format(gCustomQuitReason[playerid], 64, "%s", reason);
    return 1;
}

// Pool ringan label 3D Toggle Player IDs per-admin (hemat RAM: 24 viewer x 48 label)
enum E_ADMIN_ID_VIEWER
{
    aivAdminId,
    aivTargetIds[ADMIN_IDS_MAX_LABELS],
    STREAMER_TAG_3D_TEXT_LABEL:aivLabels[ADMIN_IDS_MAX_LABELS]
};
static gAdminIdViewers[ADMIN_IDS_MAX_VIEWERS][E_ADMIN_ID_VIEWER];

stock AdminWorld_Init()
{
    for (new m = 0; m < ADMIN_DISCONNECT_MARKER_MAX; m++)
    {
        gDisconnectMarkers[m][dmUsed] = false;
        gDisconnectMarkers[m][dmLabel] = STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID;
        gDisconnectMarkers[m][dmTimer] = -1;
    }
    for (new v = 0; v < ADMIN_IDS_MAX_VIEWERS; v++)
    {
        gAdminIdViewers[v][aivAdminId] = INVALID_PLAYER_ID;
        for (new s = 0; s < ADMIN_IDS_MAX_LABELS; s++)
        {
            gAdminIdViewers[v][aivTargetIds][s] = INVALID_PLAYER_ID;
            gAdminIdViewers[v][aivLabels][s] = STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID;
        }
    }
    gAdminOocDisabled = false;
}

public OnAdminDisconnectMarkerExpire(slot)
{
    if (slot < 0 || slot >= ADMIN_DISCONNECT_MARKER_MAX) return 1;
    if (IsValidDynamic3DTextLabel(gDisconnectMarkers[slot][dmLabel]))
    {
        DestroyDynamic3DTextLabel(gDisconnectMarkers[slot][dmLabel]);
    }
    gDisconnectMarkers[slot][dmLabel] = STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID;
    gDisconnectMarkers[slot][dmTimer] = -1;
    gDisconnectMarkers[slot][dmUsed] = false;
    return 1;
}

public AdminWorld_SpawnDisconnectMarker(playerid, reason)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS) return 0;
    if (!gPlayer[playerid][pLoggedIn] || !gPlayer[playerid][pSpawned]) return 0;
    if (Admin_IsSpectating(playerid) || AdminNoClip_IsActive(playerid)) return 0;

    new Float:x, Float:y, Float:z;
    GetPlayerPos(playerid, x, y, z);
    new interior = GetPlayerInterior(playerid);
    new vw = GetPlayerVirtualWorld(playerid);

    new slot = -1;
    for (new m = 0; m < ADMIN_DISCONNECT_MARKER_MAX; m++)
    {
        if (!gDisconnectMarkers[m][dmUsed]) { slot = m; break; }
    }
    if (slot == -1)
    {
        slot = 0;
        if (gDisconnectMarkers[slot][dmTimer] != -1) KillTimer(gDisconnectMarkers[slot][dmTimer]);
        OnAdminDisconnectMarkerExpire(slot);
    }

    new reasonText[88];
    if (gHasCustomQuitReason[playerid])
    {
        if (gCustomQuitReason[playerid][0] != '\0')
        {
            format(reasonText, sizeof(reasonText), "Keluar Kota (/quit: %s)", gCustomQuitReason[playerid]);
        }
        else
        {
            format(reasonText, sizeof(reasonText), "Keluar Kota (/quit)");
        }
        gHasCustomQuitReason[playerid] = false;
        gCustomQuitReason[playerid][0] = '\0';
    }
    else
    {
        switch (reason)
        {
            case 0: format(reasonText, sizeof(reasonText), "Hilang Jaringan / Crash (Timeout)");
            case 1: format(reasonText, sizeof(reasonText), "Keluar Kota (/q / Disconnect)");
            case 2: format(reasonText, sizeof(reasonText), "Dikeluarkan (Kick / Ban)");
            default: format(reasonText, sizeof(reasonText), "Terputus dari Server");
        }
    }

    new rpName[MAX_PLAYER_NAME + 1], labelText[192], nearMsg[160];
    Player_GetRpName(playerid, rpName, sizeof(rpName));
    format(labelText, sizeof(labelText),
        "{FB7185}[TERPUTUS] {F8FAFC}%s (ID: %d)\n{FBBF24}Status: %s",
        rpName, playerid, reasonText);

    gDisconnectMarkers[slot][dmUsed] = true;
    gDisconnectMarkers[slot][dmLabel] = CreateDynamic3DTextLabel(
        labelText, 0xFB7185FF, x, y, z + 0.35, 22.0,
        INVALID_PLAYER_ID, INVALID_VEHICLE_ID, 0, vw, interior
    );
    gDisconnectMarkers[slot][dmTimer] = SetTimerEx("OnAdminDisconnectMarkerExpire", ADMIN_DISCONNECT_MARKER_MS, false, "i", slot);

    format(nearMsg, sizeof(nearMsg), "%s (ID:%d) terputus di sekitar Anda: %s.", rpName, playerid, reasonText);
    for (new idx = 0; idx < gConnectedCount; idx++)
    {
        new p = gConnectedPlayers[idx];
        if (p == playerid || !IsPlayerConnected(p) || !gPlayer[p][pLoggedIn]) continue;
        if (GetPlayerInterior(p) != interior || GetPlayerVirtualWorld(p) != vw) continue;
        if (GetPlayerDistanceFromPoint(p, x, y, z) <= 25.0)
        {
            Hud_Notify(p, "warning", "Warga Terputus", nearMsg, 5500);
        }
    }
    return 1;
}

static stock AdminWorld_FindViewerSlot(adminid)
{
    for (new v = 0; v < ADMIN_IDS_MAX_VIEWERS; v++)
    {
        if (gAdminIdViewers[v][aivAdminId] == adminid) return v;
    }
    return -1;
}

static stock AdminWorld_AllocViewerSlot(adminid)
{
    new existing = AdminWorld_FindViewerSlot(adminid);
    if (existing != -1) return existing;
    for (new v = 0; v < ADMIN_IDS_MAX_VIEWERS; v++)
    {
        if (gAdminIdViewers[v][aivAdminId] == INVALID_PLAYER_ID)
        {
            gAdminIdViewers[v][aivAdminId] = adminid;
            return v;
        }
    }
    return -1;
}

static stock AdminWorld_DestroyViewerLabels(adminid)
{
    new slot = AdminWorld_FindViewerSlot(adminid);
    if (slot == -1) return;
    for (new s = 0; s < ADMIN_IDS_MAX_LABELS; s++)
    {
        if (IsValidDynamic3DTextLabel(gAdminIdViewers[slot][aivLabels][s]))
        {
            DestroyDynamic3DTextLabel(gAdminIdViewers[slot][aivLabels][s]);
        }
        gAdminIdViewers[slot][aivLabels][s] = STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID;
        gAdminIdViewers[slot][aivTargetIds][s] = INVALID_PLAYER_ID;
    }
    gAdminIdViewers[slot][aivAdminId] = INVALID_PLAYER_ID;
}

public AdminWorld_DisableDutyTools(playerid)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS) return 0;
    gAdminState[playerid][asGodMode] = false;
    gAdminState[playerid][asWaypointTp] = false;
    if (gAdminState[playerid][asPlayerIdsOn])
    {
        gAdminState[playerid][asPlayerIdsOn] = false;
        AdminWorld_DestroyViewerLabels(playerid);
    }
    return 1;
}

public AdminWorld_SaveBackPos(playerid)
{
    if (!IsPlayerConnected(playerid) || !gPlayer[playerid][pLoggedIn] || Admin_IsSpectating(playerid))
    {
        return 0;
    }
    new Float:x, Float:y, Float:z, Float:a;
    GetPlayerPos(playerid, x, y, z);
    GetPlayerFacingAngle(playerid, a);
    gAdminState[playerid][asBackX] = x;
    gAdminState[playerid][asBackY] = y;
    gAdminState[playerid][asBackZ] = z;
    gAdminState[playerid][asBackA] = a;
    gAdminState[playerid][asBackInt] = GetPlayerInterior(playerid);
    gAdminState[playerid][asBackVw] = GetPlayerVirtualWorld(playerid);
    gAdminState[playerid][asHasBackPos] = true;
    return 1;
}

static stock AdminWorld_RefreshDutyLabel(playerid)
{
    if (!IsPlayerConnected(playerid) || !gAdminState[playerid][asDuty]) return;
    Admin_DestroyDutyLabel(playerid);
    new rankName[33], rpName[MAX_PLAYER_NAME + 1], labelText[128];
    Admin_GetRankName(Admin_GetLevel(playerid), rankName, sizeof(rankName));
    Player_GetRpName(playerid, rpName, sizeof(rpName));
    format(labelText, sizeof(labelText), "[ON DUTY - %s]%s\n%s (ID: %d)",
        rankName, gAdminState[playerid][asGodMode] ? " [GOD]" : "", rpName, playerid);
    gAdminState[playerid][asDutyLabel] = CreateDynamic3DTextLabel(labelText, COLOR_ADMIN_DUTY, 0.0, 0.0, 0.35, 25.0, playerid, INVALID_VEHICLE_ID, 1);
}

// =========================================================================
// 1. Player Mode: Normal / God Mode (Lv 2+, wajib on-duty)
// =========================================================================
stock bool:AdminWorld_SetGodMode(playerid, bool:enable, bool:fromPanel = false)
{
    if (!enable)
    {
        if (!gAdminState[playerid][asGodMode])
        {
            if (fromPanel) AdminPanel_SendFeedback(playerid, true, "Mode pemain sudah dalam keadaan Normal.");
            return true;
        }
        gAdminState[playerid][asGodMode] = false;
        AdminWorld_RefreshDutyLabel(playerid);
        Db_AuditLog("admin", "god_off", gPlayer[playerid][pUserId], gPlayer[playerid][pCharId], 0, 0, "Mematikan God Mode (Normal)");
        if (!fromPanel) Hud_Notify(playerid, "info", "Mode Admin", "Mode pemain dikembalikan ke NORMAL.", 3500);
        if (fromPanel)
        {
            AdminPanel_SendInit(playerid);
            AdminPanel_SendFeedback(playerid, true, "God Mode dimatikan (Mode Normal).");
        }
        return true;
    }

    if (!Admin_HasActionPerm(playerid, ACT_GOD_MODE))
    {
        Admin_LogAuthDenied(playerid, "god_mode");
        if (!fromPanel) Hud_Notify(playerid, "error", "God Mode", "God Mode khusus Moderator (Level 2+).", 4000);
        if (fromPanel) AdminPanel_SendFeedback(playerid, false, "God Mode khusus Moderator (Level 2+).");
        return false;
    }
    if (!Admin_IsDuty(playerid))
    {
        if (!fromPanel) Hud_Notify(playerid, "error", "God Mode", "Aktifkan ON DUTY (/aduty) terlebih dahulu untuk memakai God Mode.", 4000);
        if (fromPanel) AdminPanel_SendFeedback(playerid, false, "Wajib ON DUTY untuk mengaktifkan God Mode.");
        return false;
    }
    if (gPlayer[playerid][pKnockedDown])
    {
        if (fromPanel) AdminPanel_SendFeedback(playerid, false, "Tidak dapat mengaktifkan God Mode saat pingsan.");
        return false;
    }

    gAdminState[playerid][asGodMode] = true;
    gPlayer[playerid][pHealth] = 100.0;
    SetPlayerHealth(playerid, 100.0);
    AdminWorld_RefreshDutyLabel(playerid);
    Hud_SyncPlayer(playerid, false);

    Db_AuditLog("admin", "god_on", gPlayer[playerid][pUserId], gPlayer[playerid][pCharId], 0, 0, "Mengaktifkan God Mode (On Duty)");
    if (!fromPanel) Hud_Notify(playerid, "success", "God Mode", "GOD MODE aktif (mati otomatis saat Off Duty).", 4500);
    if (fromPanel)
    {
        AdminPanel_SendInit(playerid);
        AdminPanel_SendFeedback(playerid, true, "God Mode aktif (HP dijaga penuh selama On Duty).");
    }
    return true;
}

// =========================================================================
// 2. Teleport: Waypoint (OnPlayerClickMap), Coords, Teleport Back
// =========================================================================
stock bool:AdminWorld_ToggleWaypoint(playerid, bool:fromPanel = false)
{
    if (!Admin_HasActionPerm(playerid, ACT_TP_WAYPOINT))
    {
        Admin_LogAuthDenied(playerid, "tp_waypoint");
        if (fromPanel) AdminPanel_SendFeedback(playerid, false, "Izin Teleport Waypoint minimal Helper (Level 1).");
        return false;
    }
    if (!gAdminState[playerid][asWaypointTp] && !Admin_IsDuty(playerid))
    {
        if (!fromPanel) Hud_Notify(playerid, "error", "Waypoint TP", "Wajib ON DUTY (/aduty) untuk mengaktifkan Teleport to Waypoint.", 4000);
        if (fromPanel) AdminPanel_SendFeedback(playerid, false, "Wajib ON DUTY untuk mengaktifkan Teleport Waypoint.");
        return false;
    }

    gAdminState[playerid][asWaypointTp] = !gAdminState[playerid][asWaypointTp];
    new msg[128];
    if (gAdminState[playerid][asWaypointTp])
    {
        format(msg, sizeof(msg), "Teleport Waypoint AKTIF — klik kanan pada peta Pause (ESC -> Map) untuk berpindah.");
    }
    else
    {
        format(msg, sizeof(msg), "Teleport Waypoint dimatikan.");
    }
    if (!fromPanel) Hud_Notify(playerid, "info", "Waypoint TP", msg, 5000);
    if (fromPanel)
    {
        AdminPanel_SendInit(playerid);
        AdminPanel_SendFeedback(playerid, true, msg);
    }
    return true;
}

stock AdminWorld_OnClickMap(playerid, Float:fX, Float:fY, Float:fZ)
{
    if (!IsPlayerConnected(playerid) || !gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pKnockedDown])
    {
        return 0;
    }
    if (!gAdminState[playerid][asWaypointTp] || !Admin_IsDuty(playerid) || !Admin_HasActionPerm(playerid, ACT_TP_WAYPOINT))
    {
        return 0;
    }
    if (Admin_IsSpectating(playerid))
    {
        Hud_Notify(playerid, "warning", "Waypoint TP", "Hentikan spectate sebelum memakai Teleport Waypoint.", 4000);
        return 0;
    }
    if (!Admin_CheckRateLimit(playerid, ADMIN_RL_ACTION, "tp_waypoint"))
    {
        return 0;
    }

    AdminWorld_SaveBackPos(playerid);
    new vid = GetPlayerVehicleID(playerid);
    if (vid != 0 && GetPlayerState(playerid) == PLAYER_STATE_DRIVER)
    {
        LinkVehicleToInterior(vid, 0);
        SetVehicleVirtualWorld(vid, 0);
        SetVehiclePos(vid, fX, fY, fZ + 1.5);
    }
    else
    {
        SetPlayerInterior(playerid, 0);
        SetPlayerVirtualWorld(playerid, 0);
        SetPlayerPosFindZ(playerid, fX, fY, fZ + 1.0);
    }

    new summary[160], msg[128];
    format(summary, sizeof(summary), "Teleport Waypoint ke (%.1f, %.1f, %.1f)", fX, fY, fZ);
    Db_AuditLog("admin", "tp_waypoint", gPlayer[playerid][pUserId], gPlayer[playerid][pCharId], 0, 0, summary);
    format(msg, sizeof(msg), "Berpindah ke titik Waypoint (%.1f, %.1f, %.1f).", fX, fY, fZ);
    Hud_Notify(playerid, "success", "Waypoint TP", msg, 4000);
    return 1;
}

stock bool:AdminWorld_TeleportCoords(playerid, Float:x, Float:y, Float:z, interior, vw, bool:fromPanel = false)
{
    if (!Admin_HasActionPerm(playerid, ACT_TP_COORDS))
    {
        Admin_LogAuthDenied(playerid, "tp_coords");
        Hud_Notify(playerid, "error", "Teleport Coords", "Teleport Coords khusus Moderator (Level 2+).", 4000);
        if (fromPanel) AdminPanel_SendFeedback(playerid, false, "Teleport Coords khusus Moderator (Level 2+).");
        return false;
    }
    if (Admin_IsSpectating(playerid))
    {
        Hud_Notify(playerid, "error", "Teleport Coords", "Hentikan spectate sebelum Teleport Coords.", 4000);
        if (fromPanel) AdminPanel_SendFeedback(playerid, false, "Hentikan spectate terlebih dahulu.");
        return false;
    }
    if (x < -3500.0 || x > 3500.0 || y < -3500.0 || y > 3500.0 || z < -500.0 || z > 2500.0 || interior < 0 || interior > 255 || vw < 0 || vw > 1000000)
    {
        Hud_Notify(playerid, "error", "Teleport Coords", "Koordinat, Interior (0-255), atau Virtual World di luar batas aman.", 4000);
        if (fromPanel) AdminPanel_SendFeedback(playerid, false, "Koordinat/Int/VW di luar batas aman.");
        return false;
    }
    if (!Admin_CheckRateLimit(playerid, ADMIN_RL_ACTION, "tp_coords"))
    {
        if (fromPanel) AdminPanel_SendFeedback(playerid, false, "Terlalu cepat! Tunggu sesaat.");
        return false;
    }

    AdminWorld_SaveBackPos(playerid);
    SetPlayerInterior(playerid, interior);
    SetPlayerVirtualWorld(playerid, vw);
    SetPlayerPos(playerid, x, y, z);

    new summary[160], msg[144];
    format(summary, sizeof(summary), "Teleport Coords ke (%.2f, %.2f, %.2f) Int:%d VW:%d", x, y, z, interior, vw);
    Db_AuditLog("admin", "tp_coords", gPlayer[playerid][pUserId], gPlayer[playerid][pCharId], 0, 0, summary);
    format(msg, sizeof(msg), "Berpindah ke %.2f, %.2f, %.2f (Int %d, VW %d).", x, y, z, interior, vw);
    Hud_Notify(playerid, "success", "Teleport Coords", msg, 4000);
    if (fromPanel)
    {
        AdminPanel_SendInit(playerid);
        AdminPanel_SendFeedback(playerid, true, msg);
        AdminWorld_SendCoords(playerid);
    }
    return true;
}

stock bool:AdminWorld_TeleportBack(playerid, bool:fromPanel = false)
{
    if (!Admin_HasActionPerm(playerid, ACT_TP_COORDS))
    {
        Admin_LogAuthDenied(playerid, "tp_back");
        Hud_Notify(playerid, "error", "Teleport Back", "Teleport Back khusus Moderator (Level 2+).", 4000);
        if (fromPanel) AdminPanel_SendFeedback(playerid, false, "Teleport Back khusus Moderator (Level 2+).");
        return false;
    }
    if (Admin_IsSpectating(playerid))
    {
        Hud_Notify(playerid, "error", "Teleport Back", "Hentikan spectate terlebih dahulu.", 4000);
        if (fromPanel) AdminPanel_SendFeedback(playerid, false, "Hentikan spectate terlebih dahulu.");
        return false;
    }
    if (!gAdminState[playerid][asHasBackPos])
    {
        Hud_Notify(playerid, "info", "Teleport Back", "Belum ada posisi sebelumnya yang tersimpan.", 4000);
        if (fromPanel) AdminPanel_SendFeedback(playerid, false, "Belum ada posisi sebelumnya yang tersimpan.");
        return false;
    }
    if (!Admin_CheckRateLimit(playerid, ADMIN_RL_ACTION, "tp_back"))
    {
        if (fromPanel) AdminPanel_SendFeedback(playerid, false, "Terlalu cepat! Tunggu sesaat.");
        return false;
    }

    new Float:bx = gAdminState[playerid][asBackX];
    new Float:by = gAdminState[playerid][asBackY];
    new Float:bz = gAdminState[playerid][asBackZ];
    new Float:ba = gAdminState[playerid][asBackA];
    new bInt = gAdminState[playerid][asBackInt];
    new bVw = gAdminState[playerid][asBackVw];

    AdminWorld_SaveBackPos(playerid);
    SetPlayerInterior(playerid, bInt);
    SetPlayerVirtualWorld(playerid, bVw);
    SetPlayerPos(playerid, bx, by, bz + 0.15);
    SetPlayerFacingAngle(playerid, ba);

    Db_AuditLog("admin", "tp_back", gPlayer[playerid][pUserId], gPlayer[playerid][pCharId], 0, 0, "Teleport kembali ke posisi sebelumnya");
    Hud_Notify(playerid, "success", "Teleport Back", "Kembali ke posisi sebelumnya.", 3500);
    if (fromPanel)
    {
        AdminPanel_SendFeedback(playerid, true, "Berhasil kembali ke posisi sebelumnya.");
        AdminWorld_SendCoords(playerid);
    }
    return true;
}

// =========================================================================
// 3. Vehicle (HANYA Kendaraan yang Sedang Dikendarai — Lv 2+)
// =========================================================================
stock bool:AdminWorld_VehicleFix(playerid, bool:fromPanel = false)
{
    if (!Admin_HasActionPerm(playerid, ACT_VEH_FIX_DEL))
    {
        Admin_LogAuthDenied(playerid, "veh_fix");
        Hud_Notify(playerid, "error", "Fix Kendaraan", "Fix Vehicle khusus Moderator (Level 2+).", 4000);
        if (fromPanel) AdminPanel_SendFeedback(playerid, false, "Fix Vehicle khusus Moderator (Level 2+).");
        return false;
    }
    new vid = GetPlayerVehicleID(playerid);
    if (vid == 0 || !IsPlayerInAnyVehicle(playerid))
    {
        Hud_Notify(playerid, "error", "Fix Kendaraan", "Anda harus sedang berada di dalam kendaraan untuk menggunakan Fix Vehicle.", 4000);
        if (fromPanel) AdminPanel_SendFeedback(playerid, false, "Anda tidak sedang mengendarai kendaraan.");
        return false;
    }
    if (!Admin_CheckRateLimit(playerid, ADMIN_RL_ACTION, "veh_fix"))
    {
        if (fromPanel) AdminPanel_SendFeedback(playerid, false, "Terlalu cepat! Tunggu sesaat.");
        return false;
    }

    RepairVehicle(vid);
    SetVehicleHealth(vid, 1000.0);

    new summary[128];
    format(summary, sizeof(summary), "Fix Vehicle ID %d (model %d)", vid, GetVehicleModel(vid));
    Db_AuditLog("admin", "veh_fix", gPlayer[playerid][pUserId], gPlayer[playerid][pCharId], 0, 0, summary);
    Hud_Notify(playerid, "success", "Fix Kendaraan", "Kendaraan yang Anda kendarai telah diperbaiki penuh.", 4000);
    if (fromPanel) AdminPanel_SendFeedback(playerid, true, "Kendaraan berhasil diperbaiki penuh.");
    return true;
}

stock bool:AdminWorld_VehicleDelete(playerid, bool:fromPanel = false)
{
    if (!Admin_HasActionPerm(playerid, ACT_VEH_FIX_DEL))
    {
        Admin_LogAuthDenied(playerid, "veh_delete");
        Hud_Notify(playerid, "error", "Hapus Kendaraan", "Delete Vehicle khusus Moderator (Level 2+).", 4000);
        if (fromPanel) AdminPanel_SendFeedback(playerid, false, "Delete Vehicle khusus Moderator (Level 2+).");
        return false;
    }
    new vid = GetPlayerVehicleID(playerid);
    if (vid == 0 || !IsPlayerInAnyVehicle(playerid))
    {
        Hud_Notify(playerid, "error", "Hapus Kendaraan", "Anda harus sedang berada di dalam kendaraan untuk menghapusnya.", 4000);
        if (fromPanel) AdminPanel_SendFeedback(playerid, false, "Anda tidak sedang berada di dalam kendaraan.");
        return false;
    }
    if (!Admin_CheckRateLimit(playerid, ADMIN_RL_ACTION, "veh_delete"))
    {
        if (fromPanel) AdminPanel_SendFeedback(playerid, false, "Terlalu cepat! Tunggu sesaat.");
        return false;
    }

    new modelId = GetVehicleModel(vid);
    for (new idx = 0; idx < gConnectedCount; idx++)
    {
        new p = gConnectedPlayers[idx];
        if (IsPlayerConnected(p) && IsPlayerInVehicle(p, vid))
        {
            RemovePlayerFromVehicle(p);
        }
    }
    Veh_OnAdminDestroyVehicle(vid);
    DestroyVehicle(vid);

    new summary[128];
    format(summary, sizeof(summary), "Delete Vehicle ID %d (model %d) yang dikendarai", vid, modelId);
    Db_AuditLog("admin", "veh_delete", gPlayer[playerid][pUserId], gPlayer[playerid][pCharId], 0, 0, summary);
    Hud_Notify(playerid, "success", "Hapus Kendaraan", "Kendaraan yang Anda kendarai telah dihapus.", 4000);
    if (fromPanel) AdminPanel_SendFeedback(playerid, true, "Kendaraan berhasil dihapus.");
    return true;
}

stock bool:AdminWorld_VehicleSpawn(playerid, modelId, color1 = 1, color2 = 1, bool:fromPanel = false)
{
    if (!Admin_HasActionPerm(playerid, ACT_VEH_FIX_DEL))
    {
        Admin_LogAuthDenied(playerid, "veh_spawn");
        Hud_Notify(playerid, "error", "Spawn Kendaraan", "Spawn Vehicle khusus Moderator (Level 2+).", 4000);
        if (fromPanel) AdminPanel_SendFeedback(playerid, false, "Spawn Vehicle khusus Moderator (Level 2+).");
        return false;
    }
    if (modelId < 400 || modelId > 611)
    {
        Hud_Notify(playerid, "error", "Spawn Kendaraan", "Model kendaraan harus berupa angka 400 hingga 611.", 4000);
        if (fromPanel) AdminPanel_SendFeedback(playerid, false, "Model kendaraan harus angka 400..611 (mis. 560 Sultan).");
        return false;
    }
    if (!Admin_CheckRateLimit(playerid, ADMIN_RL_ACTION, "veh_spawn"))
    {
        if (fromPanel) AdminPanel_SendFeedback(playerid, false, "Terlalu cepat! Tunggu sesaat.");
        return false;
    }

    new vid = Veh_AdminSpawn(playerid, modelId, color1, color2);
    if (vid == INVALID_VEHICLE_ID)
    {
        Hud_Notify(playerid, "error", "Spawn Kendaraan", "Gagal spawn kendaraan (batas kendaraan server penuh).", 4000);
        if (fromPanel) AdminPanel_SendFeedback(playerid, false, "Gagal spawn kendaraan (slot penuh).");
        return false;
    }

    new summary[128], msg[128];
    format(summary, sizeof(summary), "Spawn Vehicle model %d (VID %d) via %s", modelId, vid, fromPanel ? "/tx" : "/veh");
    Db_AuditLog("admin", "veh_spawn", gPlayer[playerid][pUserId], gPlayer[playerid][pCharId], 0, 0, summary);
    format(msg, sizeof(msg), "Kendaraan sementara Model %d (VID %d) berhasil di-spawn.", modelId, vid);
    Hud_Notify(playerid, "success", "Spawn Kendaraan", msg, 4000);
    if (fromPanel) AdminPanel_SendFeedback(playerid, true, msg);
    return true;
}

// =========================================================================
// 4. Heal Self (Lv 1+) & Heal All (Lv 4+ Destruktif + Re-Check DB Async)
// =========================================================================
stock bool:AdminWorld_HealSelf(playerid, bool:fromPanel = false)
{
    if (!Admin_HasActionPerm(playerid, ACT_HEAL_SELF))
    {
        Admin_LogAuthDenied(playerid, "heal_self");
        Hud_Notify(playerid, "error", "Heal Self", "Anda tidak memiliki izin Heal Self.", 4000);
        if (fromPanel) AdminPanel_SendFeedback(playerid, false, "Anda tidak memiliki izin Heal Self.");
        return false;
    }
    if (!Admin_CheckRateLimit(playerid, ADMIN_RL_ACTION, "heal_self"))
    {
        if (fromPanel) AdminPanel_SendFeedback(playerid, false, "Terlalu cepat! Tunggu sesaat.");
        return false;
    }

    Needs_SetKnockdown(playerid, false);
    if (gAdminState[playerid][asFrozen]) TogglePlayerControllable(playerid, false);
    SetPlayerHealth(playerid, 100.0);
    gPlayer[playerid][pHealth] = 100.0;
    gPlayer[playerid][pHunger] = 100;
    gPlayer[playerid][pThirst] = 100;
    gPlayer[playerid][pStress] = 0;
    Hud_SyncPlayer(playerid, true);

    Db_AuditLog("admin", "heal_self", gPlayer[playerid][pUserId], gPlayer[playerid][pCharId],
        gPlayer[playerid][pUserId], gPlayer[playerid][pCharId], "Heal Self (HP & kebutuhan penuh)");
    Hud_Notify(playerid, "success", "Heal Self", "Kesehatan dan kebutuhan Anda dipulihkan penuh.", 4000);
    if (fromPanel) AdminPanel_SendFeedback(playerid, true, "Kesehatan Anda berhasil dipulihkan penuh.");
    return true;
}

public AdminWorld_ExecuteHealAllNow(adminid, const reason[])
{
    if (!IsPlayerConnected(adminid)) return 0;

    new affected = 0;
    for (new idx = 0; idx < gConnectedCount; idx++)
    {
        new p = gConnectedPlayers[idx];
        if (!IsPlayerConnected(p) || !gPlayer[p][pLoggedIn]) continue;
        Needs_SetKnockdown(p, false);
        if (gAdminState[p][asFrozen]) TogglePlayerControllable(p, false);
        SetPlayerHealth(p, 100.0);
        gPlayer[p][pHealth] = 100.0;
        gPlayer[p][pHunger] = 100;
        gPlayer[p][pThirst] = 100;
        gPlayer[p][pStress] = 0;
        Hud_SyncPlayer(p, true);
        Hud_SendToast(p, "success", "Pemulihan Massal", "Kesehatan seluruh warga dipulihkan oleh Head Admin.", 4500);
        affected++;
    }

    new adminName[MAX_PLAYER_NAME + 1], summary[224], notice[192], fb[144];
    Player_GetRpName(adminid, adminName, sizeof(adminName));
    format(summary, sizeof(summary), "Heal All (%d pemain) oleh %s — Alasan: %s", affected, adminName, reason);
    Db_AuditLog("admin", "heal_all", gPlayer[adminid][pUserId], gPlayer[adminid][pCharId], 0, 0, summary);

    format(notice, sizeof(notice), "Head Admin %s memulihkan seluruh warga (%d pemain). Alasan: %s", adminName, affected, reason);
    Hud_NotifyAll("success", "Pemulihan Massal", notice, 5500);
    format(fb, sizeof(fb), "Heal All selesai (%d pemain dipulihkan).", affected);
    AdminPanel_SendFeedback(adminid, true, fb);
    return 1;
}

stock bool:AdminWorld_RequestHealAll(playerid, const rawReason[], bool:fromPanel = false)
{
    if (!Admin_HasActionPerm(playerid, ACT_HEAL_ALL))
    {
        Admin_LogAuthDenied(playerid, "heal_all");
        Hud_Notify(playerid, "error", "Heal All", "Heal All khusus Head Admin (Level 4+).", 4000);
        if (fromPanel) AdminPanel_SendFeedback(playerid, false, "Heal All khusus Head Admin (Level 4+).");
        return false;
    }
    new cleanReason[ADMIN_REASON_MAX_LEN + 1];
    if (!Admin_ValidateReason(rawReason, cleanReason, sizeof(cleanReason)))
    {
        Hud_Notify(playerid, "error", "Heal All", "Alasan Heal All wajib diisi minimal 10 karakter.", 4500);
        if (fromPanel) AdminPanel_SendFeedback(playerid, false, "Alasan Heal All wajib diisi minimal 10 karakter.");
        return false;
    }
    if (!Admin_CheckRateLimit(playerid, ADMIN_RL_HEAL_ALL, "heal_all"))
    {
        if (fromPanel) AdminPanel_SendFeedback(playerid, false, "Cooldown Heal All 60 detik masih berjalan.");
        return false;
    }

    // Dari chat memerlukan konfirmasi 2 langkah di chat; dari panel sudah lewat modal 2 langkah
    if (!fromPanel)
    {
        new prompt[192];
        format(prompt, sizeof(prompt), "Heal All seluruh pemain online — Alasan: %s", cleanReason);
        if (!Admin_ConsumeOrArmConfirm(playerid, ADMIN_PEND_HEAL_ALL, INVALID_PLAYER_ID, 0, 0, 0, cleanReason, prompt))
        {
            return false;
        }
    }

    // Wajib re-check DB async users.role >= 4 sebelum eksekusi massal
    if (Admin_BeginDbRoleVerify(playerid, ACT_HEAL_ALL, ADMIN_PEND_HEAL_ALL, INVALID_PLAYER_ID, 0, 0, 0, cleanReason))
    {
        if (fromPanel) AdminPanel_SendFeedback(playerid, true, "Memverifikasi role Head Admin di database...");
        return true;
    }
    return false;
}

// =========================================================================
// 5. Clear Area (Lv 3+, HANYA Kendaraan Kosong <= 100m, 4 Kontrol Destruktif)
// =========================================================================
stock bool:AdminWorld_ClearArea(playerid, Float:radius, const rawReason[], bool:fromPanel = false)
{
    if (!Admin_HasActionPerm(playerid, ACT_CLEAR_AREA))
    {
        Admin_LogAuthDenied(playerid, "clear_area");
        Hud_Notify(playerid, "error", "Clear Area", "Clear Area khusus Senior Admin (Level 3+).", 4000);
        if (fromPanel) AdminPanel_SendFeedback(playerid, false, "Clear Area khusus Senior Admin (Level 3+).");
        return false;
    }
    if (radius < 5.0) radius = 5.0;
    if (radius > ADMIN_CLEAR_AREA_MAX_RADIUS) radius = ADMIN_CLEAR_AREA_MAX_RADIUS;

    new cleanReason[ADMIN_REASON_MAX_LEN + 1];
    if (!Admin_ValidateReason(rawReason, cleanReason, sizeof(cleanReason)))
    {
        Hud_Notify(playerid, "error", "Clear Area", "Alasan Clear Area wajib diisi minimal 10 karakter.", 4500);
        if (fromPanel) AdminPanel_SendFeedback(playerid, false, "Alasan Clear Area wajib diisi minimal 10 karakter.");
        return false;
    }
    if (!Admin_CheckRateLimit(playerid, ADMIN_RL_CLEAR_AREA, "clear_area"))
    {
        if (fromPanel) AdminPanel_SendFeedback(playerid, false, "Cooldown Clear Area 30 detik masih berjalan.");
        return false;
    }

    new Float:ax, Float:ay, Float:az;
    GetPlayerPos(playerid, ax, ay, az);
    new aVw = GetPlayerVirtualWorld(playerid);

    new deleted = 0;
    for (new vid = 1; vid < MAX_VEHICLES; vid++)
    {
        if (GetVehicleModel(vid) == 0) continue;
        if (GetVehicleVirtualWorld(vid) != aVw) continue;
        if (GetVehicleDistanceFromPoint(vid, ax, ay, az) > radius) continue;

        // Pastikan kendaraan 100% KOSONG (tidak ada pengemudi maupun penumpang)
        new bool:occupied = false;
        for (new idx = 0; idx < gConnectedCount; idx++)
        {
            new p = gConnectedPlayers[idx];
            if (IsPlayerConnected(p) && IsPlayerInVehicle(p, vid))
            {
                occupied = true;
                break;
            }
        }
        if (occupied) continue;

        Veh_OnAdminDestroyVehicle(vid);
        DestroyVehicle(vid);
        deleted++;
    }

    new summary[224], msg[160];
    format(summary, sizeof(summary), "Clear Area radius %.0fm: %d kendaraan kosong dihapus — Alasan: %s", radius, deleted, cleanReason);
    Db_AuditLog("admin", "clear_area", gPlayer[playerid][pUserId], gPlayer[playerid][pCharId], 0, 0, summary);

    format(msg, sizeof(msg), "Clear Area (%.0fm): %d kendaraan kosong dihapus (kendaraan berpenumpang & objek aman).", radius, deleted);
    Hud_Notify(playerid, "success", "Clear Area", msg, 4500);
    if (fromPanel) AdminPanel_SendFeedback(playerid, true, msg);
    return true;
}

// =========================================================================
// 6. Toggle Player IDs (On Duty, jarak <= 40m via Streamer per-admin) & Tick
// =========================================================================
stock bool:AdminWorld_TogglePlayerIds(playerid, bool:fromPanel = false)
{
    if (!Admin_HasActionPerm(playerid, ACT_TOGGLE_IDS))
    {
        Admin_LogAuthDenied(playerid, "toggle_ids");
        Hud_Notify(playerid, "error", "Toggle Player IDs", "Toggle Player IDs minimal Helper (Level 1).", 4000);
        if (fromPanel) AdminPanel_SendFeedback(playerid, false, "Toggle Player IDs minimal Helper (Level 1).");
        return false;
    }
    if (!gAdminState[playerid][asPlayerIdsOn] && !Admin_IsDuty(playerid))
    {
        Hud_Notify(playerid, "error", "Toggle Player IDs", "Wajib ON DUTY (/aduty) untuk mengaktifkan Toggle Player IDs.", 4000);
        if (fromPanel) AdminPanel_SendFeedback(playerid, false, "Wajib ON DUTY untuk mengaktifkan Toggle Player IDs.");
        return false;
    }

    if (gAdminState[playerid][asPlayerIdsOn])
    {
        gAdminState[playerid][asPlayerIdsOn] = false;
        AdminWorld_DestroyViewerLabels(playerid);
        Db_AuditLog("admin", "toggle_ids_off", gPlayer[playerid][pUserId], gPlayer[playerid][pCharId], 0, 0, "Mematikan Toggle Player IDs");
        Hud_Notify(playerid, "info", "Toggle Player IDs", "Label Toggle Player IDs dimatikan.", 3500);
        if (fromPanel)
        {
            AdminPanel_SendInit(playerid);
            AdminPanel_SendFeedback(playerid, true, "Toggle Player IDs dimatikan.");
        }
        return true;
    }

    if (AdminWorld_AllocViewerSlot(playerid) == -1)
    {
        Hud_Notify(playerid, "warning", "Toggle Player IDs", "Batas staf aktif pemakai Toggle Player IDs tercapai.", 4000);
        if (fromPanel) AdminPanel_SendFeedback(playerid, false, "Slot Toggle Player IDs sedang penuh.");
        return false;
    }

    gAdminState[playerid][asPlayerIdsOn] = true;
    Db_AuditLog("admin", "toggle_ids_on", gPlayer[playerid][pUserId], gPlayer[playerid][pCharId], 0, 0, "Mengaktifkan Toggle Player IDs (<= 40m)");
    Hud_Notify(playerid, "success", "Toggle Player IDs", "Toggle Player IDs aktif (menampilkan ID/HP/AP pemain dalam jarak 40m).", 4000);
    if (fromPanel)
    {
        AdminPanel_SendInit(playerid);
        AdminPanel_SendFeedback(playerid, true, "Toggle Player IDs aktif (jarak <= 40m).");
    }
    return true;
}

stock AdminWorld_Tick()
{
    // 1. Jaga HP God Mode tetap penuh selama On Duty
    for (new idx = 0; idx < gConnectedCount; idx++)
    {
        new p = gConnectedPlayers[idx];
        if (!IsPlayerConnected(p) || !gPlayer[p][pLoggedIn]) continue;
        if (gAdminState[p][asGodMode])
        {
            if (!Admin_IsDuty(p) || !Admin_HasActionPerm(p, ACT_GOD_MODE))
            {
                gAdminState[p][asGodMode] = false;
            }
            else
            {
                new Float:hp = 100.0;
                GetPlayerHealth(p, hp);
                if (hp < 99.5)
                {
                    SetPlayerHealth(p, 100.0);
                    gPlayer[p][pHealth] = 100.0;
                }
            }
        }
    }

    // 2. Sinkronisasi label Toggle Player IDs (<= 40m, khusus admin on-duty)
    for (new v = 0; v < ADMIN_IDS_MAX_VIEWERS; v++)
    {
        new adminid = gAdminIdViewers[v][aivAdminId];
        if (adminid == INVALID_PLAYER_ID) continue;
        if (!IsPlayerConnected(adminid) || !gPlayer[adminid][pLoggedIn] || !gAdminState[adminid][asPlayerIdsOn] || !Admin_IsDuty(adminid))
        {
            gAdminState[adminid][asPlayerIdsOn] = false;
            AdminWorld_DestroyViewerLabels(adminid);
            continue;
        }

        new Float:ax, Float:ay, Float:az;
        GetPlayerPos(adminid, ax, ay, az);
        new aInt = GetPlayerInterior(adminid);
        new aVw = GetPlayerVirtualWorld(adminid);

        // Bersihkan label yang targetnya keluar/jauh/beda Int-VW
        for (new s = 0; s < ADMIN_IDS_MAX_LABELS; s++)
        {
            new t = gAdminIdViewers[v][aivTargetIds][s];
            if (t == INVALID_PLAYER_ID) continue;
            if (!IsPlayerConnected(t) || !gPlayer[t][pLoggedIn] || t == adminid
                || GetPlayerInterior(t) != aInt || GetPlayerVirtualWorld(t) != aVw
                || GetPlayerDistanceFromPoint(t, ax, ay, az) > ADMIN_IDS_RANGE)
            {
                if (IsValidDynamic3DTextLabel(gAdminIdViewers[v][aivLabels][s]))
                {
                    DestroyDynamic3DTextLabel(gAdminIdViewers[v][aivLabels][s]);
                }
                gAdminIdViewers[v][aivLabels][s] = STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID;
                gAdminIdViewers[v][aivTargetIds][s] = INVALID_PLAYER_ID;
            }
            else
            {
                new Float:thp, Float:tap, rpName[MAX_PLAYER_NAME + 1], txt[96];
                GetPlayerHealth(t, thp);
                GetPlayerArmour(t, tap);
                Player_GetRpName(t, rpName, sizeof(rpName));
                format(txt, sizeof(txt), "[ID: %d] %s\nHP:%d AP:%d", t, rpName, floatround(thp), floatround(tap));
                UpdateDynamic3DTextLabelText(gAdminIdViewers[v][aivLabels][s], 0xE7C48BFF, txt);
            }
        }

        // Tambahkan pemain baru dalam radius <= 40m
        for (new idx = 0; idx < gConnectedCount; idx++)
        {
            new t = gConnectedPlayers[idx];
            if (!IsPlayerConnected(t) || !gPlayer[t][pLoggedIn] || t == adminid) continue;
            if (GetPlayerInterior(t) != aInt || GetPlayerVirtualWorld(t) != aVw) continue;
            if (GetPlayerDistanceFromPoint(t, ax, ay, az) > ADMIN_IDS_RANGE) continue;

            new bool:already = false;
            new freeSlot = -1;
            for (new s = 0; s < ADMIN_IDS_MAX_LABELS; s++)
            {
                if (gAdminIdViewers[v][aivTargetIds][s] == t) { already = true; break; }
                if (freeSlot == -1 && gAdminIdViewers[v][aivTargetIds][s] == INVALID_PLAYER_ID) freeSlot = s;
            }
            if (already || freeSlot == -1) continue;

            new Float:thp, Float:tap, rpName[MAX_PLAYER_NAME + 1], txt[96];
            GetPlayerHealth(t, thp);
            GetPlayerArmour(t, tap);
            Player_GetRpName(t, rpName, sizeof(rpName));
            format(txt, sizeof(txt), "[ID: %d] %s\nHP:%d AP:%d", t, rpName, floatround(thp), floatround(tap));
            gAdminIdViewers[v][aivTargetIds][freeSlot] = t;
            gAdminIdViewers[v][aivLabels][freeSlot] = CreateDynamic3DTextLabel(
                txt, 0xE7C48BFF, 0.0, 0.0, 0.62, ADMIN_IDS_RANGE, t, INVALID_VEHICLE_ID, 0, aVw, aInt, adminid
            );
        }
    }
}

// =========================================================================
// 7. Copy Coords & Pengumuman Global (Lv 2+, Cooldown 10 dtk, Audit)
// =========================================================================
stock AdminWorld_SendCoords(playerid)
{
    if (!IsPlayerConnected(playerid) || !gPlayer[playerid][pAdminPanelOpen]) return 0;
    if (!Admin_HasActionPerm(playerid, ACT_COPY_COORDS)) return 0;

    new Float:x, Float:y, Float:z, Float:a;
    GetPlayerPos(playerid, x, y, z);
    GetPlayerFacingAngle(playerid, a);
    new interior = GetPlayerInterior(playerid);
    new vw = GetPlayerVirtualWorld(playerid);

    static json[320];
    format(json, sizeof(json),
        "{\"x\":%.2f,\"y\":%.2f,\"z\":%.2f,\"a\":%.2f,\"interior\":%d,\"vw\":%d," \
        "\"formatted\":\"%.2f, %.2f, %.2f, %.2f | Int:%d VW:%d\"}",
        x, y, z, a, interior, vw, x, y, z, a, interior, vw);
    CEF_EmitEvent(playerid, BROWSER_ID_ADMIN, "admin:coords", CEF_STR(json));
    return 1;
}

stock bool:AdminWorld_SendAnnouncement(playerid, const kind[], const rawMsg[], bool:fromPanel = false)
{
    if (!Admin_HasActionPerm(playerid, ACT_ANNOUNCE))
    {
        Admin_LogAuthDenied(playerid, "announce");
        Hud_Notify(playerid, "error", "Pengumuman", "Pengumuman global khusus Moderator (Level 2+).", 4000);
        if (fromPanel) AdminPanel_SendFeedback(playerid, false, "Pengumuman global khusus Moderator (Level 2+).");
        return false;
    }

    new cleanKind[16], toastTone[16], prefix[32];
    if (!strcmp(kind, "warning", true))
    {
        format(cleanKind, sizeof(cleanKind), "warning");
        format(toastTone, sizeof(toastTone), "warning");
        format(prefix, sizeof(prefix), "[PERINGATAN SERVER]");
    }
    else if (!strcmp(kind, "maintenance", true))
    {
        format(cleanKind, sizeof(cleanKind), "maintenance");
        format(toastTone, sizeof(toastTone), "danger");
        format(prefix, sizeof(prefix), "[MAINTENANCE]");
    }
    else
    {
        format(cleanKind, sizeof(cleanKind), "info");
        format(toastTone, sizeof(toastTone), "gold");
        format(prefix, sizeof(prefix), "[PENGUMUMAN]");
    }

    new cleanMsg[ADMIN_ANN_MAX_LEN + 1];
    if (!Admin_SanitizeText(rawMsg, cleanMsg, sizeof(cleanMsg), ADMIN_ANN_MIN_LEN, ADMIN_ANN_MAX_LEN))
    {
        Hud_Notify(playerid, "error", "Pengumuman", "Isi pengumuman harus 5 hingga 180 karakter.", 4000);
        if (fromPanel) AdminPanel_SendFeedback(playerid, false, "Isi pengumuman harus 5 hingga 180 karakter.");
        return false;
    }
    if (!Admin_CheckRateLimit(playerid, ADMIN_RL_ANNOUNCE, "announce"))
    {
        if (fromPanel) AdminPanel_SendFeedback(playerid, false, "Cooldown pengumuman 10 detik masih berjalan.");
        return false;
    }

    new adminName[MAX_PLAYER_NAME + 1], titleText[64], summary[240];
    Player_GetRpName(playerid, adminName, sizeof(adminName));
    format(titleText, sizeof(titleText), "%s · %s", prefix, adminName);
    format(summary, sizeof(summary), "[%s] %s: %s", cleanKind, adminName, cleanMsg);

    // Pengumuman Server -> Banner Atas-Tengah DENGAN suara notif (Poin #2, tanpa membanjiri chat log)
    for (new idx = 0; idx < gConnectedCount; idx++)
    {
        new p = gConnectedPlayers[idx];
        if (IsPlayerConnected(p) && gPlayer[p][pLoggedIn])
        {
            Hud_SendBanner(p, toastTone, titleText, cleanMsg, 8000, true);
        }
    }

    Db_AuditLog("admin", "announce", gPlayer[playerid][pUserId], gPlayer[playerid][pCharId], 0, 0, summary);
    if (fromPanel)
    {
        AdminPanel_SendFeedback(playerid, true, "Pengumuman global terkirim ke seluruh pemain online.");
        AdminWorld_QueryAnnouncements(playerid);
    }
    return true;
}

stock AdminWorld_QueryAnnouncements(playerid)
{
    if (!IsPlayerConnected(playerid) || !gPlayer[playerid][pAdminPanelOpen] || !Admin_HasActionPerm(playerid, ACT_ANNOUNCE))
    {
        return 0;
    }
    if (!Db_IsConnected())
    {
        CEF_EmitEvent(playerid, BROWSER_ID_ADMIN, "admin:announcements", CEF_STR("{\"rows\":[]}"));
        return 1;
    }
    mysql_tquery(
        gDbHandle,
        "SELECT id, summary, DATE_FORMAT(created_at, '%d/%m %H:%i') AS ts " \
        "FROM audit_logs WHERE category = 'admin' AND action = 'announce' ORDER BY id DESC LIMIT 15",
        "OnAdminAnnouncementsLoaded",
        "ii",
        playerid,
        gAdminState[playerid][asSessionSeq]
    );
    return 1;
}

public OnAdminAnnouncementsLoaded(playerid, seq)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS || !IsPlayerConnected(playerid)
        || gAdminState[playerid][asSessionSeq] != seq || !gPlayer[playerid][pAdminPanelOpen])
    {
        return 1;
    }
    new rows = cache_num_rows();
    static json[4096];
    new item[320];
    format(json, sizeof(json), "{\"rows\":[");
    for (new r = 0; r < rows && r < 15; r++)
    {
        new lid = 0;
        new sum[256], ts[20], escSum[256], escTs[24];
        cache_get_value_name_int(r, "id", lid);
        cache_get_value_name(r, "summary", sum, sizeof(sum));
        cache_get_value_name(r, "ts", ts, sizeof(ts));
        Admin_JsonEscape(sum, escSum, sizeof(escSum));
        Admin_JsonEscape(ts, escTs, sizeof(escTs));
        format(item, sizeof(item), "%s{\"id\":%d,\"summary\":\"%s\",\"ts\":\"%s\"}", r > 0 ? "," : "", lid, escSum, escTs);
        if (strlen(json) + strlen(item) + 6 >= sizeof(json)) break;
        strcat(json, item, sizeof(json));
    }
    strcat(json, "]}", sizeof(json));
    CEF_EmitEvent(playerid, BROWSER_ID_ADMIN, "admin:announcements", CEF_STR(json));
    return 1;
}

// =========================================================================
// 8. Perintah Chat Irisan 4 (Teleport, Kendaraan, Heal All, Pengumuman, Dunia)
// =========================================================================
CMD:gotoco(playerid, const params[])
{
    new Float:x, Float:y, Float:z, interior = 0, vw = 0;
    if (sscanf(params, "fffI(0)I(0)", x, y, z, interior, vw))
    {
        Hud_Notify(playerid, "info", "Penggunaan", "/gotoco [x] [y] [z] (opsional: [interior] [vw])", 4500);
        return 1;
    }
    AdminWorld_TeleportCoords(playerid, x, y, z, interior, vw, false);
    return 1;
}

CMD:gotols(playerid, const params[])
{
    #pragma unused params
    if (!Admin_HasActionPerm(playerid, ACT_GOTO))
    {
        Admin_LogAuthDenied(playerid, "cmd:gotols");
        Hud_Notify(playerid, "error", "Teleport", "Anda tidak memiliki izin (min. Helper / Level 1).", 4000);
        return 1;
    }
    if (Admin_IsSpectating(playerid))
    {
        Hud_Notify(playerid, "error", "Teleport", "Hentikan spectate sebelum berpindah lokasi.", 4000);
        return 1;
    }
    AdminWorld_SaveBackPos(playerid);
    SetPlayerInterior(playerid, 0);
    SetPlayerVirtualWorld(playerid, 0);
    SetPlayerPos(playerid, 1481.03, -1771.22, 18.79);
    Db_AuditLog("admin", "gotols", gPlayer[playerid][pUserId], gPlayer[playerid][pCharId], 0, 0, "Teleport /gotols (Los Santos)");
    Hud_Notify(playerid, "success", "Teleport", "Berpindah ke Pershing Square, Los Santos.", 3500);
    return 1;
}

CMD:gotosf(playerid, const params[])
{
    #pragma unused params
    if (!Admin_HasActionPerm(playerid, ACT_GOTO))
    {
        Admin_LogAuthDenied(playerid, "cmd:gotosf");
        Hud_Notify(playerid, "error", "Teleport", "Anda tidak memiliki izin (min. Helper / Level 1).", 4000);
        return 1;
    }
    if (Admin_IsSpectating(playerid))
    {
        Hud_Notify(playerid, "error", "Teleport", "Hentikan spectate sebelum berpindah lokasi.", 4000);
        return 1;
    }
    AdminWorld_SaveBackPos(playerid);
    SetPlayerInterior(playerid, 0);
    SetPlayerVirtualWorld(playerid, 0);
    SetPlayerPos(playerid, -1980.82, 138.01, 27.68);
    Db_AuditLog("admin", "gotosf", gPlayer[playerid][pUserId], gPlayer[playerid][pCharId], 0, 0, "Teleport /gotosf (San Fierro)");
    Hud_Notify(playerid, "success", "Teleport", "Berpindah ke Stasiun San Fierro.", 3500);
    return 1;
}

CMD:sendto(playerid, const params[])
{
    if (!Admin_HasActionPerm(playerid, ACT_TP_COORDS))
    {
        Admin_LogAuthDenied(playerid, "cmd:sendto");
        Hud_Notify(playerid, "error", "SendTo", "Perintah /sendto khusus Moderator (Level 2+).", 4000);
        return 1;
    }
    new targetid, loc[16];
    if (sscanf(params, "us[16]", targetid, loc))
    {
        Hud_Notify(playerid, "info", "Penggunaan", "/sendto [id/nama] [ls | sf | lv]", 4000);
        return 1;
    }
    if (targetid == INVALID_PLAYER_ID || !IsPlayerConnected(targetid) || !gPlayer[targetid][pLoggedIn])
    {
        Hud_Notify(playerid, "error", "SendTo", "Target tidak ditemukan.", 4000);
        return 1;
    }
    if (!Admin_CanActOn(playerid, targetid, true))
    {
        Admin_LogHierarchyDenied(playerid, targetid, "sendto");
        Hud_Notify(playerid, "error", "SendTo", "Tidak dapat memindahkan admin setara atau lebih tinggi.", 4500);
        return 1;
    }
    if (gAdminState[targetid][asJailed])
    {
        Hud_Notify(playerid, "error", "SendTo", "Tidak dapat memindahkan pemain yang sedang di penjara admin.", 4000);
        return 1;
    }
    new Float:tx, Float:ty, Float:tz, destLabel[24];
    if (!strcmp(loc, "ls", true)) { tx = 1481.03; ty = -1771.22; tz = 18.79; format(destLabel, sizeof(destLabel), "Los Santos"); }
    else if (!strcmp(loc, "sf", true)) { tx = -1980.82; ty = 138.01; tz = 27.68; format(destLabel, sizeof(destLabel), "San Fierro"); }
    else if (!strcmp(loc, "lv", true)) { tx = 2027.49; ty = 1007.82; tz = 10.82; format(destLabel, sizeof(destLabel), "Las Venturas"); }
    else
    {
        Hud_Notify(playerid, "error", "SendTo", "Lokasi tidak dikenal. Pilih: ls, sf, atau lv.", 4000);
        return 1;
    }

    SetPlayerInterior(targetid, 0);
    SetPlayerVirtualWorld(targetid, 0);
    SetPlayerPos(targetid, tx, ty, tz);

    new targetName[MAX_PLAYER_NAME + 1], summary[160], msg[144];
    Player_GetRpName(targetid, targetName, sizeof(targetName));
    format(summary, sizeof(summary), "SendTo %s ke %s", targetName, destLabel);
    Db_AuditLog("admin", "sendto", gPlayer[playerid][pUserId], gPlayer[playerid][pCharId],
        gPlayer[targetid][pUserId], gPlayer[targetid][pCharId], summary);
    format(msg, sizeof(msg), "Memindahkan %s ke %s.", targetName, destLabel);
    Hud_Notify(playerid, "success", "SendTo", msg, 3500);
    return 1;
}

CMD:sendtoplayer(playerid, const params[])
{
    if (!Admin_HasActionPerm(playerid, ACT_TP_COORDS))
    {
        Admin_LogAuthDenied(playerid, "cmd:sendtoplayer");
        Hud_Notify(playerid, "error", "SendToPlayer", "Perintah /sendtoplayer khusus Moderator (Level 2+).", 4000);
        return 1;
    }
    new p1, p2;
    if (sscanf(params, "uu", p1, p2))
    {
        Hud_Notify(playerid, "info", "Penggunaan", "/sendtoplayer [id_dipindah] [id_tujuan]", 4000);
        return 1;
    }
    if (p1 == INVALID_PLAYER_ID || p2 == INVALID_PLAYER_ID || !IsPlayerConnected(p1) || !IsPlayerConnected(p2) || !gPlayer[p1][pLoggedIn] || !gPlayer[p2][pLoggedIn])
    {
        Hud_Notify(playerid, "error", "SendToPlayer", "Kedua pemain harus online dan masuk kota.", 4000);
        return 1;
    }
    if (!Admin_CanActOn(playerid, p1, true))
    {
        Admin_LogHierarchyDenied(playerid, p1, "sendtoplayer");
        Hud_Notify(playerid, "error", "SendToPlayer", "Tidak dapat memindahkan admin setara atau lebih tinggi.", 4500);
        return 1;
    }
    if (gAdminState[p1][asJailed])
    {
        Hud_Notify(playerid, "error", "SendToPlayer", "Tidak dapat memindahkan pemain yang sedang di penjara admin.", 4000);
        return 1;
    }

    new Float:x, Float:y, Float:z;
    GetPlayerPos(p2, x, y, z);
    SetPlayerInterior(p1, GetPlayerInterior(p2));
    SetPlayerVirtualWorld(p1, GetPlayerVirtualWorld(p2));
    SetPlayerPos(p1, x + 1.5, y, z + 0.4);

    new n1[MAX_PLAYER_NAME + 1], n2[MAX_PLAYER_NAME + 1], summary[160];
    Player_GetRpName(p1, n1, sizeof(n1));
    Player_GetRpName(p2, n2, sizeof(n2));
    format(summary, sizeof(summary), "SendToPlayer memindahkan %s ke %s", n1, n2);
    Db_AuditLog("admin", "sendtoplayer", gPlayer[playerid][pUserId], gPlayer[playerid][pCharId],
        gPlayer[p1][pUserId], gPlayer[p1][pCharId], summary);
    Hud_Notify(playerid, "success", "SendToPlayer", "Pemain berhasil dipindahkan.", 3500);
    return 1;
}

CMD:afix(playerid, const params[])
{
    #pragma unused params
    AdminWorld_VehicleFix(playerid, false);
    return 1;
}

CMD:dveh(playerid, const params[])
{
    #pragma unused params
    AdminWorld_VehicleDelete(playerid, false);
    return 1;
}

CMD:healall(playerid, const params[])
{
    if (params[0] == '\0')
    {
        Hud_Notify(playerid, "info", "Penggunaan", "/healall [alasan min 10 karakter] (konfirmasi 2 langkah + cooldown 60 dtk)", 5000);
        return 1;
    }
    AdminWorld_RequestHealAll(playerid, params, false);
    return 1;
}

CMD:ann(playerid, const params[])
{
    if (params[0] == '\0')
    {
        Hud_Notify(playerid, "info", "Penggunaan", "/ann [pesan pengumuman 5-180 karakter]", 4000);
        return 1;
    }
    AdminWorld_SendAnnouncement(playerid, "info", params, false);
    return 1;
}

CMD:annp(playerid, const params[])
{
    if (!Admin_HasActionPerm(playerid, ACT_ANNOUNCE))
    {
        Admin_LogAuthDenied(playerid, "cmd:annp");
        Hud_Notify(playerid, "error", "Pengumuman Khusus", "Perintah /annp khusus Moderator (Level 2+).", 4000);
        return 1;
    }
    new targetid, rawMsg[ADMIN_ANN_MAX_LEN + 1];
    if (sscanf(params, "us[181]", targetid, rawMsg))
    {
        Hud_Notify(playerid, "info", "Penggunaan", "/annp [id/nama] [pesan 5-180 karakter]", 4500);
        return 1;
    }
    if (targetid == INVALID_PLAYER_ID || !IsPlayerConnected(targetid) || !gPlayer[targetid][pLoggedIn])
    {
        Hud_Notify(playerid, "error", "Pengumuman Khusus", "Target tidak ditemukan.", 4000);
        return 1;
    }
    new cleanMsg[ADMIN_ANN_MAX_LEN + 1];
    if (!Admin_SanitizeText(rawMsg, cleanMsg, sizeof(cleanMsg), ADMIN_ANN_MIN_LEN, ADMIN_ANN_MAX_LEN))
    {
        Hud_Notify(playerid, "error", "Pengumuman Khusus", "Pesan /annp harus 5 hingga 180 karakter.", 4000);
        return 1;
    }
    if (!Admin_CheckRateLimit(playerid, ADMIN_RL_ACTION, "annp")) return 1;

    new targetName[MAX_PLAYER_NAME + 1], adminName[MAX_PLAYER_NAME + 1], titleText[64], summary[224];
    Player_GetRpName(targetid, targetName, sizeof(targetName));
    Player_GetRpName(playerid, adminName, sizeof(adminName));
    format(titleText, sizeof(titleText), "PENGUMUMAN KHUSUS · %s", adminName);
    Hud_SendBanner(targetid, "gold", titleText, cleanMsg, 8000, true);
    format(summary, sizeof(summary), "AnnP ke %s: %s", targetName, cleanMsg);
    Db_AuditLog("admin", "annp", gPlayer[playerid][pUserId], gPlayer[playerid][pCharId],
        gPlayer[targetid][pUserId], gPlayer[targetid][pCharId], summary);
    Hud_Notify(playerid, "success", "Pengumuman Khusus", "Pengumuman pribadi terkirim ke target.", 4000);
    return 1;
}

CMD:ntag(playerid, const params[])
{
    #pragma unused params
    AdminWorld_TogglePlayerIds(playerid, false);
    return 1;
}

CMD:settime(playerid, const params[])
{
    if (!Admin_HasActionPerm(playerid, ACT_AHIDE_STAFF))
    {
        Admin_LogAuthDenied(playerid, "cmd:settime");
        Hud_Notify(playerid, "error", "Waktu Kota", "Perintah /settime khusus Senior Admin (Level 3+).", 4000);
        return 1;
    }
    new hour;
    if (sscanf(params, "i", hour) || hour < 0 || hour > 23)
    {
        Hud_Notify(playerid, "info", "Penggunaan", "/settime [jam 0-23]", 3500);
        return 1;
    }
    SetWorldTime(hour);
    new summary[96], msg[128];
    format(summary, sizeof(summary), "Mengubah waktu dunia server ke jam %02d:00", hour);
    Db_AuditLog("admin", "settime", gPlayer[playerid][pUserId], gPlayer[playerid][pCharId], 0, 0, summary);
    format(msg, sizeof(msg), "Waktu dunia server diubah menjadi %02d:00.", hour);
    Hud_NotifyAll("info", "Waktu Kota", msg, 4000);
    return 1;
}

CMD:setweather(playerid, const params[])
{
    if (!Admin_HasActionPerm(playerid, ACT_AHIDE_STAFF))
    {
        Admin_LogAuthDenied(playerid, "cmd:setweather");
        Hud_Notify(playerid, "error", "Cuaca Kota", "Perintah /setweather khusus Senior Admin (Level 3+).", 4000);
        return 1;
    }
    new weatherId;
    if (sscanf(params, "i", weatherId) || weatherId < 0 || weatherId > 45)
    {
        Hud_Notify(playerid, "info", "Penggunaan", "/setweather [id cuaca 0-45]", 3500);
        return 1;
    }
    SetWeather(weatherId);
    new summary[96], msg[128];
    format(summary, sizeof(summary), "Mengubah cuaca dunia server ke ID %d", weatherId);
    Db_AuditLog("admin", "setweather", gPlayer[playerid][pUserId], gPlayer[playerid][pCharId], 0, 0, summary);
    format(msg, sizeof(msg), "Cuaca dunia server diubah ke ID %d.", weatherId);
    Hud_NotifyAll("info", "Cuaca Kota", msg, 4000);
    return 1;
}

CMD:togooc(playerid, const params[])
{
    #pragma unused params
    if (!Admin_HasActionPerm(playerid, ACT_ANNOUNCE))
    {
        Admin_LogAuthDenied(playerid, "cmd:togooc");
        Hud_Notify(playerid, "error", "Global OOC", "Perintah /togooc khusus Moderator (Level 2+).", 4000);
        return 1;
    }
    gAdminOocDisabled = !gAdminOocDisabled;
    Db_AuditLog("admin", "togooc", gPlayer[playerid][pUserId], gPlayer[playerid][pCharId], 0, 0,
        gAdminOocDisabled ? "Menonaktifkan chat /o global" : "Mengaktifkan kembali chat /o global");
    Hud_NotifyAll("warning", "Chat Global OOC",
        gAdminOocDisabled ? "Chat Global OOC (/o) dinonaktifkan sementara oleh staf." : "Chat Global OOC (/o) telah dibuka kembali.", 4500);
    return 1;
}

CMD:clearallchat(playerid, const params[])
{
    #pragma unused params
    if (!Admin_HasActionPerm(playerid, ACT_AHIDE_STAFF))
    {
        Admin_LogAuthDenied(playerid, "cmd:clearallchat");
        Hud_Notify(playerid, "error", "Bersihkan Chat", "Perintah /clearallchat khusus Senior Admin (Level 3+).", 4000);
        return 1;
    }
    if (!Admin_CheckRateLimit(playerid, ADMIN_RL_ANNOUNCE, "clearallchat")) return 1;

    for (new i = 0; i < 25; i++)
    {
        SendClientMessageToAll(COLOR_INFO, " ");
    }
    new adminName[MAX_PLAYER_NAME + 1], notice[128];
    Player_GetRpName(playerid, adminName, sizeof(adminName));
    format(notice, sizeof(notice), "Layar chat global telah dibersihkan oleh %s.", adminName);
    Hud_NotifyAll("info", "Chat Dibersihkan", notice, 4000);
    Db_AuditLog("admin", "clearallchat", gPlayer[playerid][pUserId], gPlayer[playerid][pCharId], 0, 0, "Membersihkan layar chat global");
    return 1;
}
