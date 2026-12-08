#if defined _SRC_WORLD_DOORS_INC
    #endinput
#endif
#define _SRC_WORLD_DOORS_INC

// Sistem Pintu Teleport Interior (`world_doors` — 21 pintu exact GM-HOPE-3.0):
//   - Interaksi: tekan F / ENTER (KEY_SECONDARY_ATTACK) di dekat pickup, atau /masuk /keluar /pintu.
//   - Anti-jatuh interior kustom: Streamer_UpdateEx + freeze 900ms (tanpa melepas freeze admin/knockdown).
//   - 0 %s di SQL, 0 mysql_query sinkron, 0 SendClientMessage notifikasi (100% Hud_Notify).

#define WORLD_MAX_DOORS                 64
#define WORLD_DOOR_INTERACT_RANGE       2.2
#define WORLD_DOOR_COOLDOWN_MS          1200
#define WORLD_DOOR_STREAM_FREEZE_MS     900

enum E_WORLD_DOOR
{
    bool:wdActive,
    wdDbId,
    wdName[65],
    wdPickupModel,
    wdMapIcon,
    bool:wdLocked,
    wdMinAdmin,
    wdFactionId,
    wdFamilyId,
    bool:wdAllowVeh,
    bool:wdIsCustom,
    Float:wdExtX,
    Float:wdExtY,
    Float:wdExtZ,
    Float:wdExtA,
    wdExtInt,
    wdExtVw,
    Float:wdIntX,
    Float:wdIntY,
    Float:wdIntZ,
    Float:wdIntA,
    wdIntInt,
    wdIntVw,
    STREAMER_TAG_3D_TEXT_LABEL:wdExtLabel,
    STREAMER_TAG_PICKUP:wdExtPickup,
    STREAMER_TAG_3D_TEXT_LABEL:wdIntLabel,
    STREAMER_TAG_PICKUP:wdIntPickup,
    STREAMER_TAG_MAP_ICON:wdMapIconId
};

new gWorldDoors[WORLD_MAX_DOORS][E_WORLD_DOOR];
new gWorldDoorCount = 0;

static gPlayerInDoorIdx[MAX_PLAYERS];
static gPlayerDoorCooldown[MAX_PLAYERS];
static gPlayerDoorStreamTimer[MAX_PLAYERS];
static gPlayerDoorSeq[MAX_PLAYERS];

forward OnWorldDoorsLoaded();
forward OnWorldDoorStreamUnfreeze(playerid, seq);

stock WorldDoors_ResetPlayer(playerid)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS) return;
    if (gPlayerDoorStreamTimer[playerid] != -1)
    {
        KillTimer(gPlayerDoorStreamTimer[playerid]);
        gPlayerDoorStreamTimer[playerid] = -1;
    }
    gPlayerInDoorIdx[playerid] = -1;
    gPlayerDoorCooldown[playerid] = 0;
    gPlayerDoorSeq[playerid]++;
}

stock WorldDoors_InitState()
{
    for (new p = 0; p < MAX_PLAYERS; p++)
    {
        gPlayerInDoorIdx[p] = -1;
        gPlayerDoorCooldown[p] = 0;
        gPlayerDoorStreamTimer[p] = -1;
        gPlayerDoorSeq[p] = 0;
    }
    for (new i = 0; i < WORLD_MAX_DOORS; i++)
    {
        gWorldDoors[i][wdActive] = false;
        gWorldDoors[i][wdExtLabel] = STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID;
        gWorldDoors[i][wdExtPickup] = STREAMER_TAG_PICKUP:INVALID_STREAMER_ID;
        gWorldDoors[i][wdIntLabel] = STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID;
        gWorldDoors[i][wdIntPickup] = STREAMER_TAG_PICKUP:INVALID_STREAMER_ID;
        gWorldDoors[i][wdMapIconId] = STREAMER_TAG_MAP_ICON:INVALID_STREAMER_ID;
    }
    gWorldDoorCount = 0;
}

static stock WorldDoors_DestroySlotVisuals(idx)
{
    if (IsValidDynamic3DTextLabel(gWorldDoors[idx][wdExtLabel]))
    {
        DestroyDynamic3DTextLabel(gWorldDoors[idx][wdExtLabel]);
    }
    if (IsValidDynamicPickup(gWorldDoors[idx][wdExtPickup]))
    {
        DestroyDynamicPickup(gWorldDoors[idx][wdExtPickup]);
    }
    if (IsValidDynamic3DTextLabel(gWorldDoors[idx][wdIntLabel]))
    {
        DestroyDynamic3DTextLabel(gWorldDoors[idx][wdIntLabel]);
    }
    if (IsValidDynamicPickup(gWorldDoors[idx][wdIntPickup]))
    {
        DestroyDynamicPickup(gWorldDoors[idx][wdIntPickup]);
    }
    if (IsValidDynamicMapIcon(gWorldDoors[idx][wdMapIconId]))
    {
        DestroyDynamicMapIcon(gWorldDoors[idx][wdMapIconId]);
    }
    gWorldDoors[idx][wdExtLabel] = STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID;
    gWorldDoors[idx][wdExtPickup] = STREAMER_TAG_PICKUP:INVALID_STREAMER_ID;
    gWorldDoors[idx][wdIntLabel] = STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID;
    gWorldDoors[idx][wdIntPickup] = STREAMER_TAG_PICKUP:INVALID_STREAMER_ID;
    gWorldDoors[idx][wdMapIconId] = STREAMER_TAG_MAP_ICON:INVALID_STREAMER_ID;
}

stock WorldDoors_DestroyAll()
{
    for (new i = 0; i < WORLD_MAX_DOORS; i++)
    {
        if (gWorldDoors[i][wdActive])
        {
            WorldDoors_DestroySlotVisuals(i);
            gWorldDoors[i][wdActive] = false;
            gWorldDoors[i][wdDbId] = 0;
        }
    }
    gWorldDoorCount = 0;
}

static stock WorldDoors_RefreshVisuals(idx)
{
    WorldDoors_DestroySlotVisuals(idx);
    if (!gWorldDoors[idx][wdActive]) return;

    new lbl[160];
    new modelId = gWorldDoors[idx][wdPickupModel] > 0 ? gWorldDoors[idx][wdPickupModel] : 19197;

    format(lbl, sizeof(lbl), "{F59E0B}%s%s",
        gWorldDoors[idx][wdName],
        gWorldDoors[idx][wdLocked] ? " {EF4444}[TERKUNCI]" : ""
    );
    gWorldDoors[idx][wdExtPickup] = CreateDynamicPickup(
        modelId, 23,
        gWorldDoors[idx][wdExtX], gWorldDoors[idx][wdExtY], gWorldDoors[idx][wdExtZ],
        gWorldDoors[idx][wdExtVw], gWorldDoors[idx][wdExtInt], -1, 45.0
    );
    gWorldDoors[idx][wdExtLabel] = CreateDynamic3DTextLabel(
        lbl, 0xF8FAFCFF,
        gWorldDoors[idx][wdExtX], gWorldDoors[idx][wdExtY], gWorldDoors[idx][wdExtZ] + 0.72,
        10.0, INVALID_PLAYER_ID, INVALID_VEHICLE_ID, 1,
        gWorldDoors[idx][wdExtVw], gWorldDoors[idx][wdExtInt]
    );

    if (gWorldDoors[idx][wdIntX] != 0.0 || gWorldDoors[idx][wdIntY] != 0.0 || gWorldDoors[idx][wdIntZ] != 0.0)
    {
        format(lbl, sizeof(lbl), "{F59E0B}%s\n{CBD5E1}Pintu Keluar", gWorldDoors[idx][wdName]);
        gWorldDoors[idx][wdIntPickup] = CreateDynamicPickup(
            modelId, 23,
            gWorldDoors[idx][wdIntX], gWorldDoors[idx][wdIntY], gWorldDoors[idx][wdIntZ],
            gWorldDoors[idx][wdIntVw], gWorldDoors[idx][wdIntInt], -1, 45.0
        );
        gWorldDoors[idx][wdIntLabel] = CreateDynamic3DTextLabel(
            lbl, 0xF8FAFCFF,
            gWorldDoors[idx][wdIntX], gWorldDoors[idx][wdIntY], gWorldDoors[idx][wdIntZ] + 0.72,
            10.0, INVALID_PLAYER_ID, INVALID_VEHICLE_ID, 1,
            gWorldDoors[idx][wdIntVw], gWorldDoors[idx][wdIntInt]
        );
    }

    if (gWorldDoors[idx][wdMapIcon] > 0)
    {
        gWorldDoors[idx][wdMapIconId] = CreateDynamicMapIcon(
            gWorldDoors[idx][wdExtX], gWorldDoors[idx][wdExtY], gWorldDoors[idx][wdExtZ],
            gWorldDoors[idx][wdMapIcon], 0,
            gWorldDoors[idx][wdExtVw], gWorldDoors[idx][wdExtInt], -1, 180.0
        );
    }
}

stock WorldDoors_LoadFromDb()
{
    if (!Db_IsConnected())
    {
        print("[WORLD][DOORS] DB belum terhubung; melewati pemuatan world_doors.");
        return 0;
    }
    mysql_tquery(
        gDbHandle,
        "SELECT id, name, pickup_model, map_icon, locked, min_admin, faction_id, family_id, allow_vehicle, is_custom, " \
        "ext_x, ext_y, ext_z, ext_a, ext_interior, ext_vw, int_x, int_y, int_z, int_a, int_interior, int_vw " \
        "FROM world_doors ORDER BY id ASC",
        "OnWorldDoorsLoaded"
    );
    return 1;
}

public OnWorldDoorsLoaded()
{
    WorldDoors_DestroyAll();
    new rows = cache_num_rows();
    new loaded = 0;

    for (new r = 0; r < rows && loaded < WORLD_MAX_DOORS; r++)
    {
        new lockedInt = 0, allowVehInt = 0, customInt = 0;
        gWorldDoors[loaded][wdActive] = true;
        cache_get_value_name_int(r, "id", gWorldDoors[loaded][wdDbId]);
        cache_get_value_name(r, "name", gWorldDoors[loaded][wdName], 65);
        cache_get_value_name_int(r, "pickup_model", gWorldDoors[loaded][wdPickupModel]);
        cache_get_value_name_int(r, "map_icon", gWorldDoors[loaded][wdMapIcon]);
        cache_get_value_name_int(r, "locked", lockedInt);
        cache_get_value_name_int(r, "min_admin", gWorldDoors[loaded][wdMinAdmin]);
        cache_get_value_name_int(r, "faction_id", gWorldDoors[loaded][wdFactionId]);
        cache_get_value_name_int(r, "family_id", gWorldDoors[loaded][wdFamilyId]);
        cache_get_value_name_int(r, "allow_vehicle", allowVehInt);
        cache_get_value_name_int(r, "is_custom", customInt);
        cache_get_value_name_float(r, "ext_x", gWorldDoors[loaded][wdExtX]);
        cache_get_value_name_float(r, "ext_y", gWorldDoors[loaded][wdExtY]);
        cache_get_value_name_float(r, "ext_z", gWorldDoors[loaded][wdExtZ]);
        cache_get_value_name_float(r, "ext_a", gWorldDoors[loaded][wdExtA]);
        cache_get_value_name_int(r, "ext_interior", gWorldDoors[loaded][wdExtInt]);
        cache_get_value_name_int(r, "ext_vw", gWorldDoors[loaded][wdExtVw]);
        cache_get_value_name_float(r, "int_x", gWorldDoors[loaded][wdIntX]);
        cache_get_value_name_float(r, "int_y", gWorldDoors[loaded][wdIntY]);
        cache_get_value_name_float(r, "int_z", gWorldDoors[loaded][wdIntZ]);
        cache_get_value_name_float(r, "int_a", gWorldDoors[loaded][wdIntA]);
        cache_get_value_name_int(r, "int_interior", gWorldDoors[loaded][wdIntInt]);
        cache_get_value_name_int(r, "int_vw", gWorldDoors[loaded][wdIntVw]);

        gWorldDoors[loaded][wdLocked] = (lockedInt != 0);
        gWorldDoors[loaded][wdAllowVeh] = (allowVehInt != 0);
        gWorldDoors[loaded][wdIsCustom] = (customInt != 0);

        WorldDoors_RefreshVisuals(loaded);
        loaded++;
    }

    gWorldDoorCount = loaded;
    printf("[WORLD][DOORS] Memuat %d pintu teleport interior dari MariaDB.", loaded);
    return 1;
}

static stock WorldDoors_FindByDbId(dbId)
{
    for (new i = 0; i < WORLD_MAX_DOORS; i++)
    {
        if (gWorldDoors[i][wdActive] && gWorldDoors[i][wdDbId] == dbId)
        {
            return i;
        }
    }
    return -1;
}

static stock WorldDoors_TeleportSafe(playerid, Float:tx, Float:ty, Float:tz, Float:ta, tInt, tVw, bool:withStreamFreeze)
{
    SetPlayerInterior(playerid, tInt);
    SetPlayerVirtualWorld(playerid, tVw);
    SetPlayerPos(playerid, tx, ty, tz);
    SetPlayerFacingAngle(playerid, ta);
    SetCameraBehindPlayer(playerid);
    Streamer_UpdateEx(playerid, tx, ty, tz, tVw, tInt, STREAMER_TYPE_OBJECT, -1, 0);

    if (withStreamFreeze && !gAdminState[playerid][asFrozen] && !gPlayer[playerid][pKnockedDown])
    {
        if (gPlayerDoorStreamTimer[playerid] != -1)
        {
            KillTimer(gPlayerDoorStreamTimer[playerid]);
        }
        TogglePlayerControllable(playerid, false);
        gPlayerDoorStreamTimer[playerid] = SetTimerEx(
            "OnWorldDoorStreamUnfreeze",
            WORLD_DOOR_STREAM_FREEZE_MS,
            false,
            "ii",
            playerid,
            gPlayerDoorSeq[playerid]
        );
    }
}

public OnWorldDoorStreamUnfreeze(playerid, seq)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS) return 1;
    gPlayerDoorStreamTimer[playerid] = -1;
    if (!IsPlayerConnected(playerid) || gPlayerDoorSeq[playerid] != seq) return 1;
    if (!gAdminState[playerid][asFrozen] && !gPlayer[playerid][pKnockedDown])
    {
        TogglePlayerControllable(playerid, true);
    }
    return 1;
}

static stock bool:WorldDoors_CanInteract(playerid)
{
    if (!gPlayer[playerid][pLoggedIn] || !gPlayer[playerid][pSpawned]) return false;
    if (gPlayer[playerid][pKnockedDown] || gAdminState[playerid][asJailed]) return false;
    if (gAdminState[playerid][pAdminSpectating] || gAdminState[playerid][pAdminNoClip]) return false;
    if (gPlayer[playerid][pAdminPanelOpen] || gPlayer[playerid][pBankOpen] || gPlayer[playerid][pShopOpen]
        || gPlayer[playerid][pInvOpen] || gPlayer[playerid][pTicketOpen] || gPlayer[playerid][pPropertyOpen])
    {
        return false;
    }
    return true;
}

stock bool:WorldDoors_TryInteract(playerid, bool:silentIfNone = true)
{
    if (!WorldDoors_CanInteract(playerid)) return false;
    if (GetPlayerState(playerid) != PLAYER_STATE_ONFOOT) return false;

    new now = GetTickCount();
    if (gPlayerDoorCooldown[playerid] != 0 && (now - gPlayerDoorCooldown[playerid]) >= 0
        && (now - gPlayerDoorCooldown[playerid]) < WORLD_DOOR_COOLDOWN_MS)
    {
        return false;
    }

    new pInt = GetPlayerInterior(playerid);
    new pVw = GetPlayerVirtualWorld(playerid);

    // 1. Cek pintu keluar terlebih dahulu (prioritaskan pintu yang terakhir dimasuki)
    new lastIdx = gPlayerInDoorIdx[playerid];
    if (lastIdx >= 0 && lastIdx < WORLD_MAX_DOORS && gWorldDoors[lastIdx][wdActive])
    {
        if (gWorldDoors[lastIdx][wdIntInt] == pInt && gWorldDoors[lastIdx][wdIntVw] == pVw
            && IsPlayerInRangeOfPoint(playerid, WORLD_DOOR_INTERACT_RANGE, gWorldDoors[lastIdx][wdIntX], gWorldDoors[lastIdx][wdIntY], gWorldDoors[lastIdx][wdIntZ]))
        {
            gPlayerDoorCooldown[playerid] = now;
            gPlayerInDoorIdx[playerid] = -1;
            WorldDoors_TeleportSafe(playerid,
                gWorldDoors[lastIdx][wdExtX], gWorldDoors[lastIdx][wdExtY], gWorldDoors[lastIdx][wdExtZ], gWorldDoors[lastIdx][wdExtA],
                gWorldDoors[lastIdx][wdExtInt], gWorldDoors[lastIdx][wdExtVw], gWorldDoors[lastIdx][wdIsCustom]);
            new msg[96];
            format(msg, sizeof(msg), "Keluar dari %s.", gWorldDoors[lastIdx][wdName]);
            Hud_Notify(playerid, "info", "Pintu", msg, 2600);
            return true;
        }
    }

    // 2. Fallback keluar jika pemain relog di dalam interior
    for (new i = 0; i < WORLD_MAX_DOORS; i++)
    {
        if (!gWorldDoors[i][wdActive]) continue;
        if (gWorldDoors[i][wdIntX] == 0.0 && gWorldDoors[i][wdIntY] == 0.0 && gWorldDoors[i][wdIntZ] == 0.0) continue;
        if (gWorldDoors[i][wdIntInt] == pInt && gWorldDoors[i][wdIntVw] == pVw
            && IsPlayerInRangeOfPoint(playerid, WORLD_DOOR_INTERACT_RANGE, gWorldDoors[i][wdIntX], gWorldDoors[i][wdIntY], gWorldDoors[i][wdIntZ]))
        {
            gPlayerDoorCooldown[playerid] = now;
            gPlayerInDoorIdx[playerid] = -1;
            WorldDoors_TeleportSafe(playerid,
                gWorldDoors[i][wdExtX], gWorldDoors[i][wdExtY], gWorldDoors[i][wdExtZ], gWorldDoors[i][wdExtA],
                gWorldDoors[i][wdExtInt], gWorldDoors[i][wdExtVw], gWorldDoors[i][wdIsCustom]);
            new msg[96];
            format(msg, sizeof(msg), "Keluar dari %s.", gWorldDoors[i][wdName]);
            Hud_Notify(playerid, "info", "Pintu", msg, 2600);
            return true;
        }
    }

    // 3. Cek pintu masuk (eksterior -> interior)
    for (new i = 0; i < WORLD_MAX_DOORS; i++)
    {
        if (!gWorldDoors[i][wdActive]) continue;
        if (gWorldDoors[i][wdExtInt] != pInt || gWorldDoors[i][wdExtVw] != pVw) continue;
        if (!IsPlayerInRangeOfPoint(playerid, WORLD_DOOR_INTERACT_RANGE, gWorldDoors[i][wdExtX], gWorldDoors[i][wdExtY], gWorldDoors[i][wdExtZ])) continue;

        if (gWorldDoors[i][wdIntX] == 0.0 && gWorldDoors[i][wdIntY] == 0.0 && gWorldDoors[i][wdIntZ] == 0.0)
        {
            Hud_Notify(playerid, "error", "Pintu", "Interior untuk pintu ini belum diatur.", 3500);
            return true;
        }
        if (gWorldDoors[i][wdLocked] && !Admin_HasActionPerm(playerid, ACT_TP_COORDS))
        {
            Hud_Notify(playerid, "warning", "Pintu Terkunci", "Pintu ini sedang terkunci.", 3200);
            return true;
        }
        if (gWorldDoors[i][wdMinAdmin] > 0 && Admin_GetLevel(playerid) < gWorldDoors[i][wdMinAdmin])
        {
            Hud_Notify(playerid, "error", "Akses Ditolak", "Pintu ini khusus staf admin.", 3500);
            return true;
        }

        gPlayerDoorCooldown[playerid] = now;
        gPlayerInDoorIdx[playerid] = i;
        WorldDoors_TeleportSafe(playerid,
            gWorldDoors[i][wdIntX], gWorldDoors[i][wdIntY], gWorldDoors[i][wdIntZ], gWorldDoors[i][wdIntA],
            gWorldDoors[i][wdIntInt], gWorldDoors[i][wdIntVw], gWorldDoors[i][wdIsCustom]);
        new msg[96];
        format(msg, sizeof(msg), "Memasuki %s.", gWorldDoors[i][wdName]);
        Hud_Notify(playerid, "info", "Pintu", msg, 2600);
        return true;
    }

    if (!silentIfNone)
    {
        Hud_Notify(playerid, "info", "Pintu", "Anda tidak berada di dekat pintu masuk/keluar mana pun.", 3200);
    }
    return false;
}

CMD:masuk(playerid, const params[])
{
    #pragma unused params
    if (CallLocalFunction("Prop_TryDoorInteract", "i", playerid) != 0)
    {
        return 1;
    }
    if (CallLocalFunction("Family_TryDoorInteractPublic", "i", playerid) != 0)
    {
        return 1;
    }
    WorldDoors_TryInteract(playerid, false);
    return 1;
}
alias:masuk("keluar", "pintu", "enter", "exit")

CMD:gotodoor(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn]) return 1;
    if (!Admin_HasActionPerm(playerid, ACT_TP_COORDS))
    {
        Admin_LogAuthDenied(playerid, "cmd:gotodoor");
        Hud_Notify(playerid, "error", "Akses Ditolak", "Perintah /gotodoor minimal Moderator (Level 2).", 3800);
        return 1;
    }
    new doorId = 0;
    if (sscanf(params, "d", doorId))
    {
        Hud_Notify(playerid, "info", "Penggunaan /gotodoor", "/gotodoor [id pintu] — Contoh: /gotodoor 5 (Helipad EMS/RS), /gotodoor 7 (Bandara).", 5000);
        return 1;
    }
    new idx = WorldDoors_FindByDbId(doorId);
    if (idx == -1)
    {
        Hud_Notify(playerid, "error", "Pintu", "ID pintu tidak ditemukan di database world_doors.", 3800);
        return 1;
    }

    AdminWorld_SaveBackPos(playerid);
    gPlayerInDoorIdx[playerid] = -1;
    WorldDoors_TeleportSafe(playerid,
        gWorldDoors[idx][wdExtX], gWorldDoors[idx][wdExtY], gWorldDoors[idx][wdExtZ], gWorldDoors[idx][wdExtA],
        gWorldDoors[idx][wdExtInt], gWorldDoors[idx][wdExtVw], true);

    new msg[128];
    format(msg, sizeof(msg), "Teleport ke Pintu #%d (%s).", gWorldDoors[idx][wdDbId], gWorldDoors[idx][wdName]);
    Hud_Notify(playerid, "success", "Teleport Pintu", msg, 3800);
    return 1;
}

CMD:lockdoor(playerid, const params[])
{
    #pragma unused params
    if (!gPlayer[playerid][pLoggedIn]) return 1;
    if (!Admin_HasActionPerm(playerid, ACT_TP_COORDS))
    {
        Admin_LogAuthDenied(playerid, "cmd:lockdoor");
        Hud_Notify(playerid, "error", "Akses Ditolak", "Perintah /lockdoor minimal Moderator (Level 2).", 3800);
        return 1;
    }

    new pInt = GetPlayerInterior(playerid);
    new pVw = GetPlayerVirtualWorld(playerid);
    new foundIdx = -1;
    for (new i = 0; i < WORLD_MAX_DOORS; i++)
    {
        if (!gWorldDoors[i][wdActive]) continue;
        if ((gWorldDoors[i][wdExtInt] == pInt && gWorldDoors[i][wdExtVw] == pVw
                && IsPlayerInRangeOfPoint(playerid, 3.0, gWorldDoors[i][wdExtX], gWorldDoors[i][wdExtY], gWorldDoors[i][wdExtZ]))
            || (gWorldDoors[i][wdIntInt] == pInt && gWorldDoors[i][wdIntVw] == pVw
                && IsPlayerInRangeOfPoint(playerid, 3.0, gWorldDoors[i][wdIntX], gWorldDoors[i][wdIntY], gWorldDoors[i][wdIntZ])))
        {
            foundIdx = i;
            break;
        }
    }
    if (foundIdx == -1)
    {
        Hud_Notify(playerid, "error", "Kunci Pintu", "Tidak ada pintu dalam radius 3 meter.", 3500);
        return 1;
    }

    gWorldDoors[foundIdx][wdLocked] = !gWorldDoors[foundIdx][wdLocked];
    WorldDoors_RefreshVisuals(foundIdx);

    if (Db_IsConnected())
    {
        new q[160];
        mysql_format(gDbHandle, q, sizeof(q),
            "UPDATE world_doors SET locked = %d WHERE id = %d",
            gWorldDoors[foundIdx][wdLocked] ? 1 : 0, gWorldDoors[foundIdx][wdDbId]);
        mysql_tquery(gDbHandle, q);
    }

    new summary[160], msg[128];
    format(summary, sizeof(summary), "%s pintu #%d (%s)",
        gWorldDoors[foundIdx][wdLocked] ? "Mengunci" : "Membuka kunci",
        gWorldDoors[foundIdx][wdDbId], gWorldDoors[foundIdx][wdName]);
    Db_AuditLog("admin", "lockdoor", gPlayer[playerid][pUserId], gPlayer[playerid][pCharId], 0, 0, summary);

    format(msg, sizeof(msg), "Pintu #%d (%s) sekarang %s.",
        gWorldDoors[foundIdx][wdDbId], gWorldDoors[foundIdx][wdName],
        gWorldDoors[foundIdx][wdLocked] ? "TERKUNCI" : "TERBUKA");
    Hud_Notify(playerid, "success", "Kunci Pintu", msg, 3800);
    return 1;
}
