#if defined _SRC_VEHICLES_CORE_INC
    #endinput
#endif
#define _SRC_VEHICLES_CORE_INC

// Inti Runtime Kendaraan, Persistensi DB, Bagasi Terpadu, Repair Kit & Perintah Pemain
//   - 0 SendClientMessage, 0 %s di mysql_format, 0 mysql_query sinkron, 0 gettime() DB.

forward OnPlayerOwnedVehiclesLoaded(playerid, seq);
forward OnVehGpsClear(playerid, seq);

stock Veh_TrackActive(vid)
{
    if (vid <= 0 || vid >= MAX_VEHICLES) return;
    for (new i = 0; i < gActiveVehCount; i++)
    {
        if (gActiveVehIds[i] == vid) return;
    }
    if (gActiveVehCount < MAX_VEHICLES)
    {
        gActiveVehIds[gActiveVehCount++] = vid;
    }
}

stock Veh_UntrackActive(vid)
{
    for (new i = 0; i < gActiveVehCount; i++)
    {
        if (gActiveVehIds[i] == vid)
        {
            gActiveVehIds[i] = gActiveVehIds[--gActiveVehCount];
            return;
        }
    }
}

stock Veh_ParseModJson(const jsonStr[], dest[])
{
    for (new i = 0; i < VEH_MOD_SLOTS; i++) dest[i] = 0;
    if (jsonStr[0] == '\0') return;
    new idx = 0, slot = 0, val = 0;
    new bool:inNum = false;
    while (jsonStr[idx] != '\0' && slot < VEH_MOD_SLOTS)
    {
        new ch = jsonStr[idx];
        if (ch >= '0' && ch <= '9')
        {
            val = (val * 10) + (ch - '0');
            inNum = true;
        }
        else if (inNum)
        {
            dest[slot++] = (val >= 1000 && val <= 1193) ? val : 0;
            val = 0;
            inNum = false;
        }
        idx++;
    }
    if (inNum && slot < VEH_MOD_SLOTS)
    {
        dest[slot] = (val >= 1000 && val <= 1193) ? val : 0;
    }
}

stock Veh_FormatModJson(const mods[], dest[], len)
{
    format(dest, len, "[%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d]",
        mods[0], mods[1], mods[2], mods[3], mods[4], mods[5], mods[6], mods[7],
        mods[8], mods[9], mods[10], mods[11], mods[12], mods[13], mods[14], mods[15], mods[16]);
}

stock Veh_ClearRuntime(vid)
{
    if (vid <= 0 || vid >= MAX_VEHICLES) return;
    CallLocalFunction("VehMod_CleanupVehicleVisuals", "i", vid);
    Veh_UntrackActive(vid);
    gVehRuntime[vid][vrActive] = false;
    gVehRuntime[vid][vrType] = VEH_TYPE_NONE;
    gVehRuntime[vid][vrDbId] = 0;
    gVehRuntime[vid][vrOwnerCharId] = 0;
    gVehRuntime[vid][vrOwnerPid] = INVALID_PLAYER_ID;
    gVehRuntime[vid][vrModel] = 0;
    gVehRuntime[vid][vrPlate][0] = '\0';
    gVehRuntime[vid][vrColor1] = 1;
    gVehRuntime[vid][vrColor2] = 1;
    gVehRuntime[vid][vrFuel] = 100;
    gVehRuntime[vid][vrFuelAccum] = 0;
    gVehRuntime[vid][vrEngine] = false;
    gVehRuntime[vid][vrLights] = false;
    gVehRuntime[vid][vrLocked] = false;
    gVehRuntime[vid][vrBootOpen] = false;
    gVehRuntime[vid][vrTrunkSlots] = 15;
    gVehRuntime[vid][vrTrunkWeightGram] = 30000;
    gVehRuntime[vid][vrRentalSecLeft] = 0;
    gVehRuntime[vid][vrPaintjob] = 3;
    gVehRuntime[vid][vrNeonColor] = 0;
    gVehRuntime[vid][vrEngineUpgrade] = 0;
    gVehRuntime[vid][vrBodyUpgrade] = 0;
    gVehRuntime[vid][vrBodyArmorPool] = 0.0;
    for (new m = 0; m < VEH_MOD_SLOTS; m++) gVehRuntime[vid][vrMods][m] = 0;
    gVehRuntime[vid][vrCarStealOwnerPid] = INVALID_PLAYER_ID;
}

stock Veh_ResetPlayerCache(playerid)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS) return;
    if (gVehPlayer[playerid][vpGpsTimer] != -1)
    {
        KillTimer(gVehPlayer[playerid][vpGpsTimer]);
        gVehPlayer[playerid][vpGpsTimer] = -1;
    }
    if (gVehPlayer[playerid][vpGpsActive] && IsPlayerConnected(playerid))
    {
        DisablePlayerCheckpoint(playerid);
    }
    gVehPlayer[playerid][vpSessionSeq]++;
    gVehPlayer[playerid][vpSeatbelt] = false;
    gVehPlayer[playerid][vpUiMode] = VEH_UI_NONE;
    gVehPlayer[playerid][vpOpenGarageIdx] = -1;
    gVehPlayer[playerid][vpOpenRentalIdx] = -1;
    gVehPlayer[playerid][vpOpenInsIdx] = -1;
    gVehPlayer[playerid][vpOpenPrivGarageId] = 0;
    gVehPlayer[playerid][vpOpenPrivGarageName][0] = '\0';
    gVehPlayer[playerid][vpOpenPrivGarageMaxVeh] = 0;
    gVehPlayer[playerid][vpOpenPrivGaragePosX] = 0.0;
    gVehPlayer[playerid][vpOpenPrivGaragePosY] = 0.0;
    gVehPlayer[playerid][vpOpenPrivGaragePosZ] = 0.0;
    gVehPlayer[playerid][vpOpenPrivGarageSpawnX] = 0.0;
    gVehPlayer[playerid][vpOpenPrivGarageSpawnY] = 0.0;
    gVehPlayer[playerid][vpOpenPrivGarageSpawnZ] = 0.0;
    gVehPlayer[playerid][vpOpenPrivGarageSpawnA] = 0.0;
    gVehPlayer[playerid][vpOpenPrivGarageInt] = 0;
    gVehPlayer[playerid][vpOpenPrivGarageVw] = 0;
    gVehPlayer[playerid][vpTxBusy] = false;
    gVehPlayer[playerid][vpLastActionTick] = 0;
    gVehPlayer[playerid][vpLastEngineTick] = 0;
    gVehPlayer[playerid][vpGpsActive] = false;
    gVehPlayer[playerid][vpPendCatId] = 0;
    gVehPlayer[playerid][vpPendModel] = 0;
    gVehPlayer[playerid][vpPendColor1] = 1;
    gVehPlayer[playerid][vpPendColor2] = 1;
    gVehPlayer[playerid][vpPendPrice] = 0;
    gVehPlayer[playerid][vpPendTrunkSlots] = 15;
    gVehPlayer[playerid][vpPendTrunkWeight] = 30000;
    gVehPlayer[playerid][vpPendName][0] = '\0';
    gVehPlayer[playerid][vpPendVehDbId] = 0;
    gVehPlayer[playerid][vpPendSampVehId] = INVALID_VEHICLE_ID;
    gVehPlayer[playerid][vpPendFuelTarget] = 100;
    gVehPlayer[playerid][vpPendRentalIdx] = -1;
    gVehPlayer[playerid][vpPendInsIdx] = -1;

    for (new s = 0; s < VEH_MAX_OWNED_PER_CHAR; s++)
    {
        gPlayerOwnedVeh[playerid][s][ovUsed] = false;
        gPlayerOwnedVeh[playerid][s][ovDbId] = 0;
        gPlayerOwnedVeh[playerid][s][ovModel] = 0;
        gPlayerOwnedVeh[playerid][s][ovName][0] = '\0';
        gPlayerOwnedVeh[playerid][s][ovPlate][0] = '\0';
        format(gPlayerOwnedVeh[playerid][s][ovPlateExpires], 32, "Permanen");
        gPlayerOwnedVeh[playerid][s][ovColor1] = 1;
        gPlayerOwnedVeh[playerid][s][ovColor2] = 1;
        gPlayerOwnedVeh[playerid][s][ovPaintjob] = 3;
        gPlayerOwnedVeh[playerid][s][ovNeonColor] = 0;
        gPlayerOwnedVeh[playerid][s][ovEngineUpgrade] = 0;
        gPlayerOwnedVeh[playerid][s][ovBodyUpgrade] = 0;
        for (new m = 0; m < VEH_MOD_SLOTS; m++) gPlayerOwnedVeh[playerid][s][ovMods][m] = 0;
        gPlayerOwnedVeh[playerid][s][ovFuel] = 100;
        gPlayerOwnedVeh[playerid][s][ovHealth] = 1000.0;
        gPlayerOwnedVeh[playerid][s][ovPosX] = VEH_SHOWROOM_SPAWN_X;
        gPlayerOwnedVeh[playerid][s][ovPosY] = VEH_SHOWROOM_SPAWN_Y;
        gPlayerOwnedVeh[playerid][s][ovPosZ] = VEH_SHOWROOM_SPAWN_Z;
        gPlayerOwnedVeh[playerid][s][ovPosA] = VEH_SHOWROOM_SPAWN_A;
        gPlayerOwnedVeh[playerid][s][ovInterior] = 0;
        gPlayerOwnedVeh[playerid][s][ovVirtualWorld] = 0;
        gPlayerOwnedVeh[playerid][s][ovLocked] = false;
        gPlayerOwnedVeh[playerid][s][ovParkedGarageId] = 0;
        gPlayerOwnedVeh[playerid][s][ovInInsurance] = false;
        gPlayerOwnedVeh[playerid][s][ovInsuranceSlots] = 3;
        gPlayerOwnedVeh[playerid][s][ovImpounded] = false;
        gPlayerOwnedVeh[playerid][s][ovImpoundReason][0] = '\0';
        gPlayerOwnedVeh[playerid][s][ovImpoundFee] = 0;
        gPlayerOwnedVeh[playerid][s][ovPurchasePrice] = 0;
        gPlayerOwnedVeh[playerid][s][ovTrunkSlots] = 15;
        gPlayerOwnedVeh[playerid][s][ovTrunkWeightGram] = 30000;
        gPlayerOwnedVeh[playerid][s][ovSampVehId] = INVALID_VEHICLE_ID;
    }
}

stock Veh_ApplyParams(vid)
{
    if (vid <= 0 || vid >= MAX_VEHICLES || !IsValidVehicle(vid)) return;
    new engine = gVehRuntime[vid][vrEngine] ? VEHICLE_PARAMS_ON : VEHICLE_PARAMS_OFF;
    if (Veh_IsBicycle(gVehRuntime[vid][vrModel]))
    {
        engine = VEHICLE_PARAMS_ON;
    }
    new lights = gVehRuntime[vid][vrLights] ? VEHICLE_PARAMS_ON : VEHICLE_PARAMS_OFF;
    new doors = gVehRuntime[vid][vrLocked] ? VEHICLE_PARAMS_ON : VEHICLE_PARAMS_OFF;
    new boot = gVehRuntime[vid][vrBootOpen] ? VEHICLE_PARAMS_ON : VEHICLE_PARAMS_OFF;
    SetVehicleParamsEx(vid, engine, lights, VEHICLE_PARAMS_OFF, doors, VEHICLE_PARAMS_OFF, boot, VEHICLE_PARAMS_OFF);
}

public Veh_GetFuelPct(vehicleid)
{
    if (vehicleid <= 0 || vehicleid >= MAX_VEHICLES || !gVehRuntime[vehicleid][vrActive])
    {
        return 100;
    }
    if (Veh_IsBicycle(gVehRuntime[vehicleid][vrModel]))
    {
        return 100;
    }
    new f = gVehRuntime[vehicleid][vrFuel];
    if (f < 0) f = 0;
    if (f > 100) f = 100;
    return f;
}

public bool:Veh_HasSeatbelt(playerid)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS) return false;
    return gVehPlayer[playerid][vpSeatbelt];
}

public bool:Veh_IsEngineOn(vehicleid)
{
    if (vehicleid <= 0 || vehicleid >= MAX_VEHICLES || !gVehRuntime[vehicleid][vrActive])
    {
        return true;
    }
    if (Veh_IsBicycle(gVehRuntime[vehicleid][vrModel]))
    {
        return true;
    }
    return gVehRuntime[vehicleid][vrEngine];
}

public bool:Veh_AreLightsOn(vehicleid)
{
    if (vehicleid <= 0 || vehicleid >= MAX_VEHICLES || !gVehRuntime[vehicleid][vrActive])
    {
        return false;
    }
    return gVehRuntime[vehicleid][vrLights];
}

public bool:Veh_IsLocked(vehicleid)
{
    if (vehicleid <= 0 || vehicleid >= MAX_VEHICLES || !gVehRuntime[vehicleid][vrActive])
    {
        return false;
    }
    return gVehRuntime[vehicleid][vrLocked];
}

stock Veh_SyncOccupantsHud(vid)
{
    if (vid <= 0 || vid >= MAX_VEHICLES) return;
    for (new idx = 0; idx < gConnectedCount; idx++)
    {
        new p = gConnectedPlayers[idx];
        if (IsPlayerConnected(p) && gPlayer[p][pLoggedIn] && IsPlayerInVehicle(p, vid))
        {
            Hud_SyncPlayer(p, true);
        }
    }
}

stock Veh_CountOwned(playerid)
{
    new cnt = 0;
    for (new s = 0; s < VEH_MAX_OWNED_PER_CHAR; s++)
    {
        if (gPlayerOwnedVeh[playerid][s][ovUsed]) cnt++;
    }
    return cnt;
}

stock Veh_FindFreeOwnedSlot(playerid)
{
    for (new s = 0; s < VEH_MAX_OWNED_PER_CHAR; s++)
    {
        if (!gPlayerOwnedVeh[playerid][s][ovUsed]) return s;
    }
    return -1;
}

stock Veh_FindOwnedSlotByDbId(playerid, dbId)
{
    if (dbId <= 0) return -1;
    for (new s = 0; s < VEH_MAX_OWNED_PER_CHAR; s++)
    {
        if (gPlayerOwnedVeh[playerid][s][ovUsed] && gPlayerOwnedVeh[playerid][s][ovDbId] == dbId)
        {
            return s;
        }
    }
    return -1;
}

stock Veh_FindOwnedSlotBySampId(playerid, sampVehId)
{
    if (sampVehId <= 0 || sampVehId >= MAX_VEHICLES) return -1;
    for (new s = 0; s < VEH_MAX_OWNED_PER_CHAR; s++)
    {
        if (gPlayerOwnedVeh[playerid][s][ovUsed] && gPlayerOwnedVeh[playerid][s][ovSampVehId] == sampVehId)
        {
            return s;
        }
    }
    return -1;
}

stock Veh_FindPlayerRentalSampId(playerid)
{
    new charId = gPlayer[playerid][pCharId];
    if (charId <= 0) return INVALID_VEHICLE_ID;
    for (new v = 1; v < MAX_VEHICLES; v++)
    {
        if (gVehRuntime[v][vrActive] && gVehRuntime[v][vrType] == VEH_TYPE_RENTAL && gVehRuntime[v][vrOwnerCharId] == charId)
        {
            if (IsValidVehicle(v)) return v;
        }
    }
    return INVALID_VEHICLE_ID;
}

stock Veh_FindNearestControllable(playerid, Float:maxRange = 7.5)
{
    new curVid = GetPlayerVehicleID(playerid);
    if (curVid > 0 && curVid < MAX_VEHICLES && gVehRuntime[curVid][vrActive])
    {
        if (gVehRuntime[curVid][vrOwnerCharId] == gPlayer[playerid][pCharId] || gVehRuntime[curVid][vrType] == VEH_TYPE_ADMIN)
        {
            return curVid;
        }
    }

    new Float:px, Float:py, Float:pz;
    GetPlayerPos(playerid, px, py, pz);
    new pvw = GetPlayerVirtualWorld(playerid);
    new charId = gPlayer[playerid][pCharId];

    new bestVid = INVALID_VEHICLE_ID;
    new Float:bestDist = maxRange + 0.01;
    for (new v = 1; v < MAX_VEHICLES; v++)
    {
        if (!gVehRuntime[v][vrActive] || !IsValidVehicle(v)) continue;
        if (gVehRuntime[v][vrOwnerCharId] != charId) continue;
        if (GetVehicleVirtualWorld(v) != pvw) continue;
        new Float:d = GetVehicleDistanceFromPoint(v, px, py, pz);
        if (d < bestDist)
        {
            bestDist = d;
            bestVid = v;
        }
    }
    return bestVid;
}

stock Veh_FindNearestAny(playerid, Float:maxRange = 5.0)
{
    new curVid = GetPlayerVehicleID(playerid);
    if (curVid > 0 && curVid < MAX_VEHICLES && IsValidVehicle(curVid))
    {
        return curVid;
    }

    new Float:px, Float:py, Float:pz;
    GetPlayerPos(playerid, px, py, pz);
    new pvw = GetPlayerVirtualWorld(playerid);

    new bestVid = INVALID_VEHICLE_ID;
    new Float:bestDist = maxRange + 0.01;
    for (new v = 1; v < MAX_VEHICLES; v++)
    {
        if (GetVehicleModel(v) == 0 || !IsValidVehicle(v)) continue;
        if (GetVehicleVirtualWorld(v) != pvw) continue;
        new Float:d = GetVehicleDistanceFromPoint(v, px, py, pz);
        if (d < bestDist)
        {
            bestDist = d;
            bestVid = v;
        }
    }
    return bestVid;
}

stock Veh_SpawnOwnedSlot(playerid, slotIdx, Float:x, Float:y, Float:z, Float:a, interior, vw)
{
    if (slotIdx < 0 || slotIdx >= VEH_MAX_OWNED_PER_CHAR || !gPlayerOwnedVeh[playerid][slotIdx][ovUsed])
    {
        return INVALID_VEHICLE_ID;
    }

    new existing = gPlayerOwnedVeh[playerid][slotIdx][ovSampVehId];
    if (existing != INVALID_VEHICLE_ID && existing > 0 && existing < MAX_VEHICLES && IsValidVehicle(existing))
    {
        DestroyVehicle(existing);
        Veh_ClearRuntime(existing);
    }

    new model = gPlayerOwnedVeh[playerid][slotIdx][ovModel];
    new c1 = gPlayerOwnedVeh[playerid][slotIdx][ovColor1];
    new c2 = gPlayerOwnedVeh[playerid][slotIdx][ovColor2];

    new vid = CreateVehicle(model, x, y, z + 0.25, a, c1, c2, -1, false);
    if (vid == INVALID_VEHICLE_ID || vid <= 0 || vid >= MAX_VEHICLES)
    {
        return INVALID_VEHICLE_ID;
    }

    LinkVehicleToInterior(vid, interior);
    SetVehicleVirtualWorld(vid, vw);
    if (gPlayerOwnedVeh[playerid][slotIdx][ovPlate][0] != '\0')
    {
        SetVehicleNumberPlate(vid, gPlayerOwnedVeh[playerid][slotIdx][ovPlate]);
    }
    new Float:maxHp = (gPlayerOwnedVeh[playerid][slotIdx][ovEngineUpgrade] > 0) ? VEH_ENGINE_UPG_MAX_HP : 1000.0;
    new Float:hp = gPlayerOwnedVeh[playerid][slotIdx][ovHealth];
    if (hp < 350.0) hp = 350.0;
    if (hp > maxHp) hp = maxHp;
    SetVehicleHealth(vid, hp);

    Veh_ClearRuntime(vid);
    gVehRuntime[vid][vrActive] = true;
    Veh_TrackActive(vid);
    gVehRuntime[vid][vrType] = VEH_TYPE_OWNED;
    gVehRuntime[vid][vrDbId] = gPlayerOwnedVeh[playerid][slotIdx][ovDbId];
    gVehRuntime[vid][vrOwnerCharId] = gPlayer[playerid][pCharId];
    gVehRuntime[vid][vrOwnerPid] = playerid;
    gVehRuntime[vid][vrModel] = model;
    format(gVehRuntime[vid][vrPlate], 17, "%s", gPlayerOwnedVeh[playerid][slotIdx][ovPlate]);
    gVehRuntime[vid][vrColor1] = c1;
    gVehRuntime[vid][vrColor2] = c2;
    gVehRuntime[vid][vrFuel] = gPlayerOwnedVeh[playerid][slotIdx][ovFuel];
    gVehRuntime[vid][vrEngine] = Veh_IsBicycle(model);
    gVehRuntime[vid][vrLights] = false;
    gVehRuntime[vid][vrLocked] = gPlayerOwnedVeh[playerid][slotIdx][ovLocked];
    gVehRuntime[vid][vrBootOpen] = false;
    gVehRuntime[vid][vrTrunkSlots] = gPlayerOwnedVeh[playerid][slotIdx][ovTrunkSlots];
    gVehRuntime[vid][vrTrunkWeightGram] = gPlayerOwnedVeh[playerid][slotIdx][ovTrunkWeightGram];
    gVehRuntime[vid][vrPaintjob] = gPlayerOwnedVeh[playerid][slotIdx][ovPaintjob];
    gVehRuntime[vid][vrNeonColor] = gPlayerOwnedVeh[playerid][slotIdx][ovNeonColor];
    gVehRuntime[vid][vrEngineUpgrade] = gPlayerOwnedVeh[playerid][slotIdx][ovEngineUpgrade];
    gVehRuntime[vid][vrBodyUpgrade] = gPlayerOwnedVeh[playerid][slotIdx][ovBodyUpgrade];
    gVehRuntime[vid][vrBodyArmorPool] = (gVehRuntime[vid][vrBodyUpgrade] > 0) ? VEH_BODY_UPG_ARMOR_MAX : 0.0;
    for (new m = 0; m < VEH_MOD_SLOTS; m++) gVehRuntime[vid][vrMods][m] = gPlayerOwnedVeh[playerid][slotIdx][ovMods][m];

    Veh_ApplyParams(vid);

    gPlayerOwnedVeh[playerid][slotIdx][ovSampVehId] = vid;
    gPlayerOwnedVeh[playerid][slotIdx][ovPosX] = x;
    gPlayerOwnedVeh[playerid][slotIdx][ovPosY] = y;
    gPlayerOwnedVeh[playerid][slotIdx][ovPosZ] = z;
    gPlayerOwnedVeh[playerid][slotIdx][ovPosA] = a;
    gPlayerOwnedVeh[playerid][slotIdx][ovInterior] = interior;
    gPlayerOwnedVeh[playerid][slotIdx][ovVirtualWorld] = vw;

    CallLocalFunction("VehMod_OnOwnedVehicleSpawned", "iii", vid, playerid, slotIdx);
    return vid;
}

stock Veh_SaveOwnedRuntime(vid, bool:saveCoords = true)
{
    if (vid <= 0 || vid >= MAX_VEHICLES || !gVehRuntime[vid][vrActive] || gVehRuntime[vid][vrType] != VEH_TYPE_OWNED)
    {
        return 0;
    }
    new dbId = gVehRuntime[vid][vrDbId];
    if (dbId <= 0 || !Db_IsConnected() || !IsValidVehicle(vid))
    {
        return 0;
    }

    new Float:maxHp = (gVehRuntime[vid][vrEngineUpgrade] > 0) ? VEH_ENGINE_UPG_MAX_HP : 1000.0;
    new Float:hp = 1000.0;
    GetVehicleHealth(vid, hp);
    if (hp < 250.0) hp = 250.0;
    if (hp > maxHp) hp = maxHp;

    new pid = gVehRuntime[vid][vrOwnerPid];
    new slot = -1;
    if (pid >= 0 && pid < MAX_PLAYERS && IsPlayerConnected(pid))
    {
        slot = Veh_FindOwnedSlotByDbId(pid, dbId);
    }

    new q[512];
    if (saveCoords)
    {
        new Float:vx, Float:vy, Float:vz, Float:va;
        GetVehiclePos(vid, vx, vy, vz);
        GetVehicleZAngle(vid, va);
        new vw = GetVehicleVirtualWorld(vid);
        new interior = (slot != -1) ? gPlayerOwnedVeh[pid][slot][ovInterior] : 0;

        if (slot != -1)
        {
            gPlayerOwnedVeh[pid][slot][ovFuel] = gVehRuntime[vid][vrFuel];
            gPlayerOwnedVeh[pid][slot][ovHealth] = hp;
            gPlayerOwnedVeh[pid][slot][ovLocked] = gVehRuntime[vid][vrLocked];
            gPlayerOwnedVeh[pid][slot][ovPosX] = vx;
            gPlayerOwnedVeh[pid][slot][ovPosY] = vy;
            gPlayerOwnedVeh[pid][slot][ovPosZ] = vz;
            gPlayerOwnedVeh[pid][slot][ovPosA] = va;
            gPlayerOwnedVeh[pid][slot][ovVirtualWorld] = vw;
        }

        mysql_format(
            gDbHandle, q, sizeof(q),
            "UPDATE vehicles SET fuel=%d, health=%f, locked=%d, pos_x=%f, pos_y=%f, pos_z=%f, pos_a=%f, interior=%d, virtual_world=%d WHERE id=%d AND sold_at IS NULL",
            gVehRuntime[vid][vrFuel], hp, gVehRuntime[vid][vrLocked] ? 1 : 0,
            vx, vy, vz, va, interior, vw, dbId
        );
    }
    else
    {
        if (slot != -1)
        {
            gPlayerOwnedVeh[pid][slot][ovFuel] = gVehRuntime[vid][vrFuel];
            gPlayerOwnedVeh[pid][slot][ovHealth] = hp;
            gPlayerOwnedVeh[pid][slot][ovLocked] = gVehRuntime[vid][vrLocked];
        }
        mysql_format(
            gDbHandle, q, sizeof(q),
            "UPDATE vehicles SET fuel=%d, health=%f, locked=%d WHERE id=%d AND sold_at IS NULL",
            gVehRuntime[vid][vrFuel], hp, gVehRuntime[vid][vrLocked] ? 1 : 0, dbId
        );
    }
    mysql_tquery(gDbHandle, q);
    return 1;
}

stock Veh_DespawnPlayerVehicles(playerid, bool:saveFirst = true)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS) return;

    // Despawn semua kendaraan milik pemain ini
    for (new s = 0; s < VEH_MAX_OWNED_PER_CHAR; s++)
    {
        if (!gPlayerOwnedVeh[playerid][s][ovUsed]) continue;
        new vid = gPlayerOwnedVeh[playerid][s][ovSampVehId];
        if (vid != INVALID_VEHICLE_ID && vid > 0 && vid < MAX_VEHICLES && IsValidVehicle(vid))
        {
            if (saveFirst)
            {
                Veh_SaveOwnedRuntime(vid, false);
            }
            DestroyVehicle(vid);
            Veh_ClearRuntime(vid);
        }
        gPlayerOwnedVeh[playerid][s][ovSampVehId] = INVALID_VEHICLE_ID;
    }

    // Despawn rental, kerja & kendaraan faksi milik pemain ini
    new charId = gPlayer[playerid][pCharId];
    for (new v = 1; v < MAX_VEHICLES; v++)
    {
        if (!gVehRuntime[v][vrActive]) continue;
        if ((gVehRuntime[v][vrType] == VEH_TYPE_RENTAL || gVehRuntime[v][vrType] == VEH_TYPE_JOB || gVehRuntime[v][vrType] == VEH_TYPE_FACTION)
            && (gVehRuntime[v][vrOwnerPid] == playerid || (charId > 0 && gVehRuntime[v][vrOwnerCharId] == charId)))
        {
            if (IsValidVehicle(v)) DestroyVehicle(v);
            Veh_ClearRuntime(v);
        }
    }
}

stock Veh_LoadPlayerOwned(playerid)
{
    if (!IsPlayerConnected(playerid) || !gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pCharId] <= 0 || !Db_IsConnected())
    {
        return 0;
    }

    new q[768];
    mysql_format(
        gDbHandle, q, sizeof(q),
        "SELECT id, model, name, plate, IF(plate_expires_at IS NULL, 'Permanen', DATE_FORMAT(plate_expires_at, '%%d %%b %%Y')) AS plate_exp, " \
        "color1, color2, COALESCE(mod_json, '') AS mod_json, paintjob, neon_color, engine_upgrade, body_upgrade, " \
        "fuel, health, pos_x, pos_y, pos_z, pos_a, interior, virtual_world, locked, " \
        "COALESCE(parked_garage_id, 0) AS parked_gid, in_insurance, insurance_slots, " \
        "is_impounded, impound_reason, impound_fee, purchase_price, trunk_slots, trunk_weight_gram " \
        "FROM vehicles WHERE owner_char_id=%d AND sold_at IS NULL ORDER BY id ASC LIMIT %d",
        gPlayer[playerid][pCharId], VEH_MAX_OWNED_PER_CHAR
    );
    mysql_tquery(gDbHandle, q, "OnPlayerOwnedVehiclesLoaded", "ii", playerid, gVehPlayer[playerid][vpSessionSeq]);
    return 1;
}

public OnPlayerOwnedVehiclesLoaded(playerid, seq)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS || !IsPlayerConnected(playerid) || gVehPlayer[playerid][vpSessionSeq] != seq)
    {
        return 1;
    }

    new rows = cache_num_rows();
    new spawnedCount = 0;

    for (new s = 0; s < VEH_MAX_OWNED_PER_CHAR; s++)
    {
        gPlayerOwnedVeh[playerid][s][ovUsed] = false;
        gPlayerOwnedVeh[playerid][s][ovSampVehId] = INVALID_VEHICLE_ID;
    }

    for (new r = 0; r < rows && r < VEH_MAX_OWNED_PER_CHAR; r++)
    {
        new lockedInt = 0, insInt = 0, impInt = 0;
        new modJsonBuf[256];
        gPlayerOwnedVeh[playerid][r][ovUsed] = true;
        cache_get_value_name_int(r, "id", gPlayerOwnedVeh[playerid][r][ovDbId]);
        cache_get_value_name_int(r, "model", gPlayerOwnedVeh[playerid][r][ovModel]);
        cache_get_value_name(r, "name", gPlayerOwnedVeh[playerid][r][ovName], 49);
        cache_get_value_name(r, "plate", gPlayerOwnedVeh[playerid][r][ovPlate], 17);
        cache_get_value_name(r, "plate_exp", gPlayerOwnedVeh[playerid][r][ovPlateExpires], 32);
        cache_get_value_name_int(r, "color1", gPlayerOwnedVeh[playerid][r][ovColor1]);
        cache_get_value_name_int(r, "color2", gPlayerOwnedVeh[playerid][r][ovColor2]);
        cache_get_value_name(r, "mod_json", modJsonBuf, sizeof(modJsonBuf));
        Veh_ParseModJson(modJsonBuf, gPlayerOwnedVeh[playerid][r][ovMods]);
        cache_get_value_name_int(r, "paintjob", gPlayerOwnedVeh[playerid][r][ovPaintjob]);
        cache_get_value_name_int(r, "neon_color", gPlayerOwnedVeh[playerid][r][ovNeonColor]);
        cache_get_value_name_int(r, "engine_upgrade", gPlayerOwnedVeh[playerid][r][ovEngineUpgrade]);
        cache_get_value_name_int(r, "body_upgrade", gPlayerOwnedVeh[playerid][r][ovBodyUpgrade]);
        cache_get_value_name_int(r, "fuel", gPlayerOwnedVeh[playerid][r][ovFuel]);
        cache_get_value_name_float(r, "health", gPlayerOwnedVeh[playerid][r][ovHealth]);
        cache_get_value_name_float(r, "pos_x", gPlayerOwnedVeh[playerid][r][ovPosX]);
        cache_get_value_name_float(r, "pos_y", gPlayerOwnedVeh[playerid][r][ovPosY]);
        cache_get_value_name_float(r, "pos_z", gPlayerOwnedVeh[playerid][r][ovPosZ]);
        cache_get_value_name_float(r, "pos_a", gPlayerOwnedVeh[playerid][r][ovPosA]);
        cache_get_value_name_int(r, "interior", gPlayerOwnedVeh[playerid][r][ovInterior]);
        cache_get_value_name_int(r, "virtual_world", gPlayerOwnedVeh[playerid][r][ovVirtualWorld]);
        cache_get_value_name_int(r, "locked", lockedInt);
        cache_get_value_name_int(r, "parked_gid", gPlayerOwnedVeh[playerid][r][ovParkedGarageId]);
        cache_get_value_name_int(r, "in_insurance", insInt);
        cache_get_value_name_int(r, "insurance_slots", gPlayerOwnedVeh[playerid][r][ovInsuranceSlots]);
        cache_get_value_name_int(r, "is_impounded", impInt);
        cache_get_value_name(r, "impound_reason", gPlayerOwnedVeh[playerid][r][ovImpoundReason], 161);
        cache_get_value_name_int(r, "impound_fee", gPlayerOwnedVeh[playerid][r][ovImpoundFee]);
        cache_get_value_name_int(r, "purchase_price", gPlayerOwnedVeh[playerid][r][ovPurchasePrice]);
        cache_get_value_name_int(r, "trunk_slots", gPlayerOwnedVeh[playerid][r][ovTrunkSlots]);
        cache_get_value_name_int(r, "trunk_weight_gram", gPlayerOwnedVeh[playerid][r][ovTrunkWeightGram]);
        gPlayerOwnedVeh[playerid][r][ovLocked] = (lockedInt != 0);
        gPlayerOwnedVeh[playerid][r][ovInInsurance] = (insInt != 0);
        gPlayerOwnedVeh[playerid][r][ovImpounded] = (impInt != 0);
        gPlayerOwnedVeh[playerid][r][ovSampVehId] = INVALID_VEHICLE_ID;

        // Auto-spawn hanya kendaraan yang terparkir di luar garasi, tidak di asuransi, & tidak disita SAPD
        if (gPlayerOwnedVeh[playerid][r][ovParkedGarageId] == 0
            && !gPlayerOwnedVeh[playerid][r][ovInInsurance]
            && !gPlayerOwnedVeh[playerid][r][ovImpounded])
        {
            new vid = Veh_SpawnOwnedSlot(
                playerid, r,
                gPlayerOwnedVeh[playerid][r][ovPosX],
                gPlayerOwnedVeh[playerid][r][ovPosY],
                gPlayerOwnedVeh[playerid][r][ovPosZ],
                gPlayerOwnedVeh[playerid][r][ovPosA],
                gPlayerOwnedVeh[playerid][r][ovInterior],
                gPlayerOwnedVeh[playerid][r][ovVirtualWorld]
            );
            if (vid != INVALID_VEHICLE_ID) spawnedCount++;
        }
    }

    if (rows > 0)
    {
        new msg[128];
        format(msg, sizeof(msg), "%d kendaraan pribadi dimuat (%d aktif di jalan). Ketik /myv untuk mengelola.", rows, spawnedCount);
        Hud_Notify(playerid, "info", "Kendaraan Pribadi", msg, 4500);
    }
    return 1;
}

// =========================================================================
// Integrasi Admin Spawn / Delete, Vehicle Death -> Asuransi, & Repair Kit
// =========================================================================
forward Veh_AdminSpawn(adminid, modelid, color1, color2);
public Veh_AdminSpawn(adminid, modelid, color1, color2)
{
    if (modelid < 400 || modelid > 611)
    {
        return INVALID_VEHICLE_ID;
    }
    if (color1 < 0 || color1 > 255) color1 = 1;
    if (color2 < 0 || color2 > 255) color2 = 1;

    new Float:px, Float:py, Float:pz, Float:pa;
    GetPlayerPos(adminid, px, py, pz);
    GetPlayerFacingAngle(adminid, pa);
    new pint = GetPlayerInterior(adminid);
    new pvw = GetPlayerVirtualWorld(adminid);

    new Float:sx = px + (3.2 * floatsin(-pa, degrees));
    new Float:sy = py + (3.2 * floatcos(-pa, degrees));
    new vid = CreateVehicle(modelid, sx, sy, pz + 0.5, pa, color1, color2, -1, false);
    if (vid == INVALID_VEHICLE_ID || vid <= 0 || vid >= MAX_VEHICLES)
    {
        return INVALID_VEHICLE_ID;
    }

    LinkVehicleToInterior(vid, pint);
    SetVehicleVirtualWorld(vid, pvw);
    SetVehicleNumberPlate(vid, "ADMIN");

    Veh_ClearRuntime(vid);
    gVehRuntime[vid][vrActive] = true;
    Veh_TrackActive(vid);
    gVehRuntime[vid][vrType] = VEH_TYPE_ADMIN;
    gVehRuntime[vid][vrOwnerCharId] = gPlayer[adminid][pCharId];
    gVehRuntime[vid][vrOwnerPid] = adminid;
    gVehRuntime[vid][vrModel] = modelid;
    format(gVehRuntime[vid][vrPlate], 17, "ADMIN");
    gVehRuntime[vid][vrColor1] = color1;
    gVehRuntime[vid][vrColor2] = color2;
    gVehRuntime[vid][vrFuel] = 100;
    gVehRuntime[vid][vrEngine] = true;
    gVehRuntime[vid][vrLights] = false;
    gVehRuntime[vid][vrLocked] = false;
    Veh_ApplyParams(vid);

    if (!IsPlayerInAnyVehicle(adminid))
    {
        PutPlayerInVehicle(adminid, vid, 0);
    }
    Hud_SyncPlayer(adminid, true);
    return vid;
}

forward Veh_SpawnJobVehicle(playerid, modelid, Float:x, Float:y, Float:z, Float:a, color1, color2, const plate[]);
public Veh_SpawnJobVehicle(playerid, modelid, Float:x, Float:y, Float:z, Float:a, color1, color2, const plate[])
{
    if (playerid < 0 || playerid >= MAX_PLAYERS || !IsPlayerConnected(playerid) || modelid < 400 || modelid > 611)
    {
        return INVALID_VEHICLE_ID;
    }

    new vid = CreateVehicle(modelid, x, y, z + 0.35, a, color1, color2, -1, false);
    if (vid == INVALID_VEHICLE_ID || vid <= 0 || vid >= MAX_VEHICLES)
    {
        return INVALID_VEHICLE_ID;
    }

    LinkVehicleToInterior(vid, 0);
    SetVehicleVirtualWorld(vid, 0);
    if (plate[0] != '\0')
    {
        SetVehicleNumberPlate(vid, plate);
    }

    Veh_ClearRuntime(vid);
    gVehRuntime[vid][vrActive] = true;
    Veh_TrackActive(vid);
    gVehRuntime[vid][vrType] = VEH_TYPE_JOB;
    gVehRuntime[vid][vrOwnerCharId] = gPlayer[playerid][pCharId];
    gVehRuntime[vid][vrOwnerPid] = playerid;
    gVehRuntime[vid][vrModel] = modelid;
    format(gVehRuntime[vid][vrPlate], 17, "%s", plate);
    gVehRuntime[vid][vrColor1] = color1;
    gVehRuntime[vid][vrColor2] = color2;
    gVehRuntime[vid][vrFuel] = 100;
    gVehRuntime[vid][vrEngine] = true;
    gVehRuntime[vid][vrLights] = false;
    gVehRuntime[vid][vrLocked] = false;
    Veh_ApplyParams(vid);

    PutPlayerInVehicle(playerid, vid, 0);
    Hud_SyncPlayer(playerid, true);
    return vid;
}

forward Veh_SpawnFactionVehicle(playerid, modelid, Float:x, Float:y, Float:z, Float:a, color1, color2, const plate[]);
public Veh_SpawnFactionVehicle(playerid, modelid, Float:x, Float:y, Float:z, Float:a, color1, color2, const plate[])
{
    if (playerid < 0 || playerid >= MAX_PLAYERS || !IsPlayerConnected(playerid) || modelid < 400 || modelid > 611)
    {
        return INVALID_VEHICLE_ID;
    }

    // Hapus kendaraan dinas lama milik pemain ini agar tidak spam unit
    new charId = gPlayer[playerid][pCharId];
    for (new v = 1; v < MAX_VEHICLES; v++)
    {
        if (gVehRuntime[v][vrActive] && gVehRuntime[v][vrType] == VEH_TYPE_FACTION
            && (gVehRuntime[v][vrOwnerPid] == playerid || (charId > 0 && gVehRuntime[v][vrOwnerCharId] == charId)))
        {
            if (IsValidVehicle(v)) DestroyVehicle(v);
            Veh_ClearRuntime(v);
        }
    }

    new vid = CreateVehicle(modelid, x, y, z + 0.35, a, color1, color2, -1, false);
    if (vid == INVALID_VEHICLE_ID || vid <= 0 || vid >= MAX_VEHICLES)
    {
        return INVALID_VEHICLE_ID;
    }

    LinkVehicleToInterior(vid, 0);
    SetVehicleVirtualWorld(vid, 0);
    if (plate[0] != '\0')
    {
        SetVehicleNumberPlate(vid, plate);
    }

    Veh_ClearRuntime(vid);
    gVehRuntime[vid][vrActive] = true;
    Veh_TrackActive(vid);
    gVehRuntime[vid][vrType] = VEH_TYPE_FACTION;
    gVehRuntime[vid][vrOwnerCharId] = charId;
    gVehRuntime[vid][vrOwnerPid] = playerid;
    gVehRuntime[vid][vrModel] = modelid;
    format(gVehRuntime[vid][vrPlate], 17, "%s", plate);
    gVehRuntime[vid][vrColor1] = color1;
    gVehRuntime[vid][vrColor2] = color2;
    gVehRuntime[vid][vrFuel] = 100;
    gVehRuntime[vid][vrEngine] = true;
    gVehRuntime[vid][vrLights] = false;
    gVehRuntime[vid][vrLocked] = false;
    Veh_ApplyParams(vid);

    PutPlayerInVehicle(playerid, vid, 0);
    Hud_SyncPlayer(playerid, true);
    return vid;
}

public Veh_OnAdminDestroyVehicle(vehicleid)
{
    if (vehicleid <= 0 || vehicleid >= MAX_VEHICLES || !gVehRuntime[vehicleid][vrActive])
    {
        return 0;
    }

    if (gVehRuntime[vehicleid][vrType] == VEH_TYPE_OWNED)
    {
        // Bila admin menghapus kendaraan milik pemain, kembalikan aman ke Garasi Umum #1 (jangan hilang!)
        new dbId = gVehRuntime[vehicleid][vrDbId];
        new pid = gVehRuntime[vehicleid][vrOwnerPid];
        if (dbId > 0 && Db_IsConnected())
        {
            new q[256];
            mysql_format(gDbHandle, q, sizeof(q),
                "UPDATE vehicles SET parked_garage_id=1, fuel=%d WHERE id=%d AND sold_at IS NULL",
                gVehRuntime[vehicleid][vrFuel], dbId);
            mysql_tquery(gDbHandle, q);
        }
        if (pid >= 0 && pid < MAX_PLAYERS && IsPlayerConnected(pid))
        {
            new slot = Veh_FindOwnedSlotByDbId(pid, dbId);
            if (slot != -1)
            {
                gPlayerOwnedVeh[pid][slot][ovParkedGarageId] = 1;
                gPlayerOwnedVeh[pid][slot][ovSampVehId] = INVALID_VEHICLE_ID;
            }
            Hud_Notify(pid, "warning", "Kendaraan Diparkir Admin", "Kendaraan Anda dikembalikan ke Garasi Umum oleh staf.", 4800);
        }
    }
    Veh_ClearRuntime(vehicleid);
    return 1;
}

stock Veh_HandleVehicleDeath(vehicleid)
{
    if (vehicleid <= 0 || vehicleid >= MAX_VEHICLES || !gVehRuntime[vehicleid][vrActive])
    {
        return 0;
    }

    new E_VEH_TYPE:vtype = gVehRuntime[vehicleid][vrType];
    if (vtype == VEH_TYPE_OWNED)
    {
        new dbId = gVehRuntime[vehicleid][vrDbId];
        new pid = gVehRuntime[vehicleid][vrOwnerPid];
        new vName[49];
        Veh_GetModelName(gVehRuntime[vehicleid][vrModel], vName, sizeof(vName));

        if (dbId > 0 && Db_IsConnected())
        {
            new q[320];
            mysql_format(gDbHandle, q, sizeof(q),
                "UPDATE vehicles SET in_insurance=1, parked_garage_id=NULL, health=850.0, fuel=100, " \
                "insurance_slots=GREATEST(0, insurance_slots-1), insurance_ready_at=NOW() WHERE id=%d AND sold_at IS NULL",
                dbId);
            mysql_tquery(gDbHandle, q);
        }

        if (pid >= 0 && pid < MAX_PLAYERS && IsPlayerConnected(pid))
        {
            new slot = Veh_FindOwnedSlotByDbId(pid, dbId);
            if (slot != -1)
            {
                gPlayerOwnedVeh[pid][slot][ovInInsurance] = true;
                gPlayerOwnedVeh[pid][slot][ovParkedGarageId] = 0;
                if (gPlayerOwnedVeh[pid][slot][ovInsuranceSlots] > 0)
                {
                    gPlayerOwnedVeh[pid][slot][ovInsuranceSlots]--;
                }
                gPlayerOwnedVeh[pid][slot][ovHealth] = 850.0;
                gPlayerOwnedVeh[pid][slot][ovFuel] = 100;
                gPlayerOwnedVeh[pid][slot][ovSampVehId] = INVALID_VEHICLE_ID;
            }
            new msg[160];
            format(msg, sizeof(msg), "%s Anda hancur dan masuk Kantor Asuransi! Tebus di Asuransi LS/LV dengan /asuransi ($%d).", vName, VEH_INSURANCE_CLAIM_FEE);
            Hud_Notify(pid, "warning", "Asuransi Kendaraan", msg, 6000);
        }
    }
    else if (vtype == VEH_TYPE_RENTAL)
    {
        new pid = gVehRuntime[vehicleid][vrOwnerPid];
        if (pid >= 0 && pid < MAX_PLAYERS && IsPlayerConnected(pid))
        {
            Hud_Notify(pid, "warning", "Rental Kendaraan", "Kendaraan rental Anda rusak/hancur dan masa sewa berakhir.", 4800);
        }
    }
    else if (vtype == VEH_TYPE_JOB)
    {
        if (gVehRuntime[vehicleid][vrCarStealOwnerPid] != INVALID_PLAYER_ID)
        {
            CallLocalFunction("CarSteal_OnVehicleDestroyed", "i", vehicleid);
        }
        else
        {
            CallLocalFunction("Job_OnJobVehicleDestroyed", "i", vehicleid);
        }
    }

    DestroyVehicle(vehicleid);
    Veh_ClearRuntime(vehicleid);
    return 1;
}

public Veh_OnTrunkClosed(vehicleid)
{
    if (vehicleid <= 0 || vehicleid >= MAX_VEHICLES || !gVehRuntime[vehicleid][vrActive] || !IsValidVehicle(vehicleid))
    {
        return 0;
    }
    gVehRuntime[vehicleid][vrBootOpen] = false;
    Veh_ApplyParams(vehicleid);
    return 1;
}

public bool:Veh_CanUseRepairKit(playerid)
{
    if (IsPlayerInAnyVehicle(playerid))
    {
        Hud_Notify(playerid, "warning", "Kotak Perkakas", "Turun dari kendaraan terlebih dahulu untuk memperbaiki mesin.", 3800);
        return false;
    }
    new vid = Veh_FindNearestAny(playerid, 4.2);
    if (vid == INVALID_VEHICLE_ID)
    {
        Hud_Notify(playerid, "warning", "Kotak Perkakas", "Berdirilah dalam jarak 4 meter dari kendaraan yang ingin diperbaiki.", 3800);
        return false;
    }
    new Float:maxHp = (gVehRuntime[vid][vrActive] && gVehRuntime[vid][vrEngineUpgrade] > 0) ? VEH_ENGINE_UPG_MAX_HP : 1000.0;
    new Float:hp = 1000.0;
    GetVehicleHealth(vid, hp);
    if (hp >= (maxHp - 20.0))
    {
        Hud_Notify(playerid, "info", "Kotak Perkakas", "Kondisi kendaraan ini sudah prima (tidak perlu diperbaiki).", 3800);
        return false;
    }
    return true;
}

public Veh_ApplyRepairKit(playerid)
{
    new vid = Veh_FindNearestAny(playerid, 4.5);
    if (vid == INVALID_VEHICLE_ID || !IsValidVehicle(vid))
    {
        return 0;
    }
    new Float:maxHp = (gVehRuntime[vid][vrActive] && gVehRuntime[vid][vrEngineUpgrade] > 0) ? VEH_ENGINE_UPG_MAX_HP : 1000.0;
    RepairVehicle(vid);
    SetVehicleHealth(vid, maxHp);
    if (gVehRuntime[vid][vrActive] && gVehRuntime[vid][vrBodyUpgrade] > 0)
    {
        gVehRuntime[vid][vrBodyArmorPool] = VEH_BODY_UPG_ARMOR_MAX;
    }
    if (gVehRuntime[vid][vrActive] && gVehRuntime[vid][vrType] == VEH_TYPE_OWNED)
    {
        Veh_SaveOwnedRuntime(vid, false);
    }
    new vName[49], msg[128];
    Veh_GetModelName(GetVehicleModel(vid), vName, sizeof(vName));
    format(msg, sizeof(msg), "Berhasil memperbaiki %s hingga kondisi 100%% menggunakan Kotak Perkakas.", vName);
    Hud_Notify(playerid, "success", "Perbaikan Kendaraan", msg, 4500);
    return 1;
}

// =========================================================================
// GPS Penunjuk Lokasi Kendaraan & Aksi Kontrol Dasar
// =========================================================================
stock Veh_SetGpsToPoint(playerid, Float:x, Float:y, Float:z, const label[])
{
    if (gVehPlayer[playerid][vpGpsTimer] != -1)
    {
        KillTimer(gVehPlayer[playerid][vpGpsTimer]);
        gVehPlayer[playerid][vpGpsTimer] = -1;
    }
    SetPlayerCheckpoint(playerid, x, y, z, 4.0);
    gVehPlayer[playerid][vpGpsActive] = true;
    gVehPlayer[playerid][vpGpsTimer] = SetTimerEx("OnVehGpsClear", 45000, false, "ii", playerid, gVehPlayer[playerid][vpSessionSeq]);

    new msg[128];
    format(msg, sizeof(msg), "Penanda GPS diarahkan ke %s (aktif 45 detik, /gpsoff untuk batal).", label);
    Hud_Notify(playerid, "info", "GPS Kendaraan", msg, 4500);
}

public OnVehGpsClear(playerid, seq)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS) return 1;
    gVehPlayer[playerid][vpGpsTimer] = -1;
    if (IsPlayerConnected(playerid) && gVehPlayer[playerid][vpSessionSeq] == seq && gVehPlayer[playerid][vpGpsActive])
    {
        DisablePlayerCheckpoint(playerid);
        gVehPlayer[playerid][vpGpsActive] = false;
    }
    return 1;
}

public bool:Veh_ToggleEngine(playerid)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS || !IsPlayerConnected(playerid) || !gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pKnockedDown])
    {
        return false;
    }
    if (GetPlayerState(playerid) != PLAYER_STATE_DRIVER)
    {
        Hud_Notify(playerid, "error", "Mesin", "Anda harus menjadi pengemudi kendaraan.", 3200);
        return false;
    }
    new now = GetTickCount();
    if (gVehPlayer[playerid][vpLastEngineTick] != 0 && (now - gVehPlayer[playerid][vpLastEngineTick]) < 450)
    {
        return false;
    }
    gVehPlayer[playerid][vpLastEngineTick] = now;

    new vid = GetPlayerVehicleID(playerid);
    if (vid <= 0 || vid >= MAX_VEHICLES || !IsValidVehicle(vid))
    {
        return false;
    }
    new model = GetVehicleModel(vid);
    if (Veh_IsBicycle(model))
    {
        Hud_Notify(playerid, "info", "Sepeda", "Sepeda tidak menggunakan mesin.", 3000);
        return false;
    }

    if (!gVehRuntime[vid][vrActive])
    {
        // Fallback aman untuk kendaraan tak terdaftar
        gVehRuntime[vid][vrActive] = true;
        Veh_TrackActive(vid);
        gVehRuntime[vid][vrType] = VEH_TYPE_ADMIN;
        gVehRuntime[vid][vrModel] = model;
        gVehRuntime[vid][vrFuel] = 100;
    }

    if (!gVehRuntime[vid][vrEngine])
    {
        if (gVehRuntime[vid][vrFuel] <= 0)
        {
            Hud_Notify(playerid, "error", "Bahan Bakar Habis", "Tangki BBM 0%! Isi bensin di SPBU terdekat (/isibensin).", 4200);
            return false;
        }
        new Float:hp = 1000.0;
        GetVehicleHealth(vid, hp);
        if (hp < 300.0)
        {
            Hud_Notify(playerid, "error", "Mesin Rusak", "Mesin terlalu rusak untuk dinyalakan. Gunakan Kotak Perkakas.", 4200);
            return false;
        }
        gVehRuntime[vid][vrEngine] = true;
        Veh_ApplyParams(vid);
        Hud_Notify(playerid, "success", "Mesin", "Mesin kendaraan DINYALAKAN.", 2800);
    }
    else
    {
        gVehRuntime[vid][vrEngine] = false;
        Veh_ApplyParams(vid);
        Hud_Notify(playerid, "info", "Mesin", "Mesin kendaraan DIMATIKAN.", 2800);
    }
    Veh_SyncOccupantsHud(vid);
    return true;
}

stock bool:Veh_ToggleLights(playerid)
{
    if (GetPlayerState(playerid) != PLAYER_STATE_DRIVER)
    {
        Hud_Notify(playerid, "error", "Lampu", "Anda harus menjadi pengemudi kendaraan.", 3200);
        return false;
    }
    new vid = GetPlayerVehicleID(playerid);
    if (vid <= 0 || vid >= MAX_VEHICLES || !IsValidVehicle(vid)) return false;

    if (!gVehRuntime[vid][vrActive])
    {
        gVehRuntime[vid][vrActive] = true;
        Veh_TrackActive(vid);
        gVehRuntime[vid][vrType] = VEH_TYPE_ADMIN;
        gVehRuntime[vid][vrModel] = GetVehicleModel(vid);
        gVehRuntime[vid][vrFuel] = 100;
    }

    gVehRuntime[vid][vrLights] = !gVehRuntime[vid][vrLights];
    Veh_ApplyParams(vid);
    Veh_SyncOccupantsHud(vid);
    Hud_Notify(playerid, "info", "Lampu Kendaraan", gVehRuntime[vid][vrLights] ? "Lampu utama DINYALAKAN." : "Lampu utama DIMATIKAN.", 2600);
    return true;
}

stock bool:Veh_ToggleLockByVid(playerid, vid, bool:fromUi = false)
{
    if (vid <= 0 || vid >= MAX_VEHICLES || !gVehRuntime[vid][vrActive] || !IsValidVehicle(vid))
    {
        if (!fromUi) Hud_Notify(playerid, "error", "Kunci", "Tidak ada kendaraan milik Anda di sekitar.", 3400);
        return false;
    }
    if (gVehRuntime[vid][vrOwnerCharId] != gPlayer[playerid][pCharId] && gVehRuntime[vid][vrType] != VEH_TYPE_ADMIN)
    {
        if (!fromUi) Hud_Notify(playerid, "error", "Kunci", "Anda tidak memiliki kunci kendaraan ini.", 3400);
        return false;
    }

    gVehRuntime[vid][vrLocked] = !gVehRuntime[vid][vrLocked];
    Veh_ApplyParams(vid);
    Veh_SyncOccupantsHud(vid);
    if (gVehRuntime[vid][vrType] == VEH_TYPE_OWNED)
    {
        Veh_SaveOwnedRuntime(vid, false);
    }

    new vName[49], msg[96];
    Veh_GetModelName(gVehRuntime[vid][vrModel], vName, sizeof(vName));
    format(msg, sizeof(msg), "%s kini %s.", vName, gVehRuntime[vid][vrLocked] ? "TERKUNCI" : "TERBUKA");
    PlayerPlaySound(playerid, 1145, 0.0, 0.0, 0.0);
    if (fromUi) Veh_SendUiFeedback(playerid, true, msg);
    else Hud_Notify(playerid, gVehRuntime[vid][vrLocked] ? "warning" : "success", "Kunci Kendaraan", msg, 3200);
    return true;
}

public Veh_ToggleLockHotkey(playerid)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS || !IsPlayerConnected(playerid) || !gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pKnockedDown])
    {
        return 0;
    }
    new vid = Veh_FindNearestControllable(playerid, 8.0);
    if (vid == INVALID_VEHICLE_ID)
    {
        Hud_Notify(playerid, "warning", "Kunci (L)", "Tidak ada kendaraan milik Anda dalam jarak 8 meter.", 3200);
        return 0;
    }
    return Veh_ToggleLockByVid(playerid, vid, false) ? 1 : 0;
}

public bool:Veh_IsBootOpen(vehicleid)
{
    if (vehicleid <= 0 || vehicleid >= MAX_VEHICLES || !gVehRuntime[vehicleid][vrActive]) return false;
    return gVehRuntime[vehicleid][vrBootOpen];
}

public bool:Veh_ToggleBoot(playerid)
{
    if (GetPlayerState(playerid) != PLAYER_STATE_DRIVER)
    {
        Hud_Notify(playerid, "error", "Kap Bagasi", "Anda harus menjadi pengemudi kendaraan.", 3200);
        return false;
    }
    new vid = GetPlayerVehicleID(playerid);
    if (vid <= 0 || vid >= MAX_VEHICLES || !IsValidVehicle(vid)) return false;
    if (!gVehRuntime[vid][vrActive])
    {
        gVehRuntime[vid][vrActive] = true;
        Veh_TrackActive(vid);
        gVehRuntime[vid][vrType] = VEH_TYPE_ADMIN;
        gVehRuntime[vid][vrModel] = GetVehicleModel(vid);
        gVehRuntime[vid][vrFuel] = 100;
    }
    gVehRuntime[vid][vrBootOpen] = !gVehRuntime[vid][vrBootOpen];
    Veh_ApplyParams(vid);
    Hud_Notify(playerid, "info", "Kap Bagasi", gVehRuntime[vid][vrBootOpen] ? "Kap bagasi DIBUKA." : "Kap bagasi DITUTUP.", 2600);
    return true;
}

// =========================================================================
// Perintah Pemain: /en, /lampu, /sl, /seatbelt, /park, /bagasi, /gpsoff
// =========================================================================
CMD:en(playerid, const params[])
{
    #pragma unused params
    if (!gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pKnockedDown]) return 1;
    Veh_ToggleEngine(playerid);
    return 1;
}
alias:en("mesin", "engine")

CMD:lampu(playerid, const params[])
{
    #pragma unused params
    if (!gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pKnockedDown]) return 1;
    Veh_ToggleLights(playerid);
    return 1;
}
alias:lampu("lights", "lmp")

CMD:sl(playerid, const params[])
{
    #pragma unused params
    if (!gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pKnockedDown]) return 1;
    new vid = Veh_FindNearestControllable(playerid, 8.0);
    if (vid == INVALID_VEHICLE_ID)
    {
        Hud_Notify(playerid, "warning", "Kunci", "Tidak ada kendaraan milik Anda dalam jarak 8 meter.", 3500);
        return 1;
    }
    Veh_ToggleLockByVid(playerid, vid, false);
    return 1;
}
alias:sl("kunci", "lock")

CMD:seatbelt(playerid, const params[])
{
    #pragma unused params
    if (!gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pKnockedDown]) return 1;
    if (!IsPlayerInAnyVehicle(playerid))
    {
        Hud_Notify(playerid, "error", "Sabuk Pengaman", "Anda harus berada di dalam kendaraan.", 3200);
        return 1;
    }
    new vid = GetPlayerVehicleID(playerid);
    new model = GetVehicleModel(vid);
    if (Veh_IsBicycle(model) || Veh_IsMotorbike(model))
    {
        gVehPlayer[playerid][vpSeatbelt] = !gVehPlayer[playerid][vpSeatbelt];
        Hud_Notify(playerid, "info", "Helm", gVehPlayer[playerid][vpSeatbelt] ? "Helm pengaman DIPASANG." : "Helm pengaman DILEPAS.", 3000);
    }
    else
    {
        gVehPlayer[playerid][vpSeatbelt] = !gVehPlayer[playerid][vpSeatbelt];
        Hud_Notify(playerid, "info", "Sabuk Pengaman", gVehPlayer[playerid][vpSeatbelt] ? "Sabuk pengaman TERPASANG." : "Sabuk pengaman DILEPAS.", 3000);
    }
    Hud_SyncPlayer(playerid, true);
    return 1;
}
alias:seatbelt("sabuk", "sb")

CMD:park(playerid, const params[])
{
    #pragma unused params
    if (!gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pKnockedDown]) return 1;
    if (GetPlayerState(playerid) != PLAYER_STATE_DRIVER)
    {
        Hud_Notify(playerid, "error", "Parkir", "Kendarai kendaraan milik Anda untuk menyimpan titik parkir (/park).", 3800);
        return 1;
    }
    new vid = GetPlayerVehicleID(playerid);
    if (vid <= 0 || vid >= MAX_VEHICLES || !gVehRuntime[vid][vrActive] || gVehRuntime[vid][vrType] != VEH_TYPE_OWNED
        || gVehRuntime[vid][vrOwnerCharId] != gPlayer[playerid][pCharId])
    {
        Hud_Notify(playerid, "error", "Parkir", "Anda hanya dapat memarkir permanen kendaraan milik sendiri.", 3800);
        return 1;
    }
    new slot = Veh_FindOwnedSlotByDbId(playerid, gVehRuntime[vid][vrDbId]);
    if (slot != -1)
    {
        gPlayerOwnedVeh[playerid][slot][ovInterior] = GetPlayerInterior(playerid);
    }
    Veh_SaveOwnedRuntime(vid, true);
    Hud_Notify(playerid, "success", "Parkir Tersimpan", "Posisi parkir kendaraan berhasil disimpan ke database.", 3800);
    return 1;
}
alias:park("parkir")

forward Storage_OpenGlovebox(playerid, vehDbId, vid);
forward Veh_CanUseGlovebox(playerid, vehDbId, vid);
public Veh_CanUseGlovebox(playerid, vehDbId, vid)
{
    return vid > 0 && vid < MAX_VEHICLES && GetPlayerVehicleID(playerid) == vid
        && gVehRuntime[vid][vrActive] && gVehRuntime[vid][vrType] == VEH_TYPE_OWNED
        && gVehRuntime[vid][vrDbId] == vehDbId && gVehRuntime[vid][vrOwnerCharId] == gPlayer[playerid][pCharId];
}

CMD:glovebox(playerid, const params[])
{
    #pragma unused params
    return Veh_OpenGlovebox(playerid);
}

public Veh_OpenGlovebox(playerid)
{
    if (!gPlayer[playerid][pLoggedIn] || !gPlayer[playerid][pCefReady] || gPlayer[playerid][pKnockedDown]) return 1;
    new vid = GetPlayerVehicleID(playerid);
    if (vid > 0 && vid < MAX_VEHICLES && Veh_CanUseGlovebox(playerid, gVehRuntime[vid][vrDbId], vid))
        Storage_OpenGlovebox(playerid, gVehRuntime[vid][vrDbId], vid);
    else Hud_Notify(playerid,"warning","Glovebox","Masuk ke kendaraan milik Anda.",3500);
    return 1;
}

CMD:bagasi(playerid, const params[])
{
    #pragma unused params
    if (!gPlayer[playerid][pLoggedIn] || !gPlayer[playerid][pCefReady] || gPlayer[playerid][pKnockedDown]) return 1;
    if (IsPlayerInAnyVehicle(playerid))
    {
        Hud_Notify(playerid, "warning", "Bagasi", "Turun dari kendaraan terlebih dahulu untuk membuka bagasi.", 3500);
        return 1;
    }
    new vid = Veh_FindNearestAny(playerid, 4.2);
    if (vid == INVALID_VEHICLE_ID || !gVehRuntime[vid][vrActive] || gVehRuntime[vid][vrType] != VEH_TYPE_OWNED)
    {
        Hud_Notify(playerid, "warning", "Bagasi", "Tidak ada kendaraan pribadi dalam jarak 4 meter.", 3800);
        return 1;
    }
    if (gVehRuntime[vid][vrTrunkSlots] <= 0 || gVehRuntime[vid][vrTrunkWeightGram] <= 0)
    {
        Hud_Notify(playerid, "warning", "Bagasi", "Kendaraan ini tidak memiliki ruang bagasi.", 3500);
        return 1;
    }
    if (gVehRuntime[vid][vrLocked] && gVehRuntime[vid][vrOwnerCharId] != gPlayer[playerid][pCharId])
    {
        Hud_Notify(playerid, "error", "Bagasi Terkunci", "Kendaraan ini sedang terkunci.", 3500);
        return 1;
    }

    gVehRuntime[vid][vrBootOpen] = true;
    Veh_ApplyParams(vid);

    new vName[49], label[49];
    Veh_GetModelName(gVehRuntime[vid][vrModel], vName, sizeof(vName));
    format(label, sizeof(label), "Bagasi %s [%s]", vName, gVehRuntime[vid][vrPlate]);
    Storage_OpenVehicleTrunk(
        playerid,
        gVehRuntime[vid][vrDbId],
        vid,
        label,
        gVehRuntime[vid][vrTrunkSlots],
        gVehRuntime[vid][vrTrunkWeightGram]
    );
    return 1;
}
alias:bagasi("trunk")

CMD:gpsoff(playerid, const params[])
{
    #pragma unused params
    if (!gPlayer[playerid][pLoggedIn]) return 1;
    if (gVehPlayer[playerid][vpGpsTimer] != -1)
    {
        KillTimer(gVehPlayer[playerid][vpGpsTimer]);
        gVehPlayer[playerid][vpGpsTimer] = -1;
    }
    if (gVehPlayer[playerid][vpGpsActive])
    {
        DisablePlayerCheckpoint(playerid);
        gVehPlayer[playerid][vpGpsActive] = false;
        Hud_Notify(playerid, "info", "GPS", "Penanda GPS kendaraan dimatikan.", 3000);
    }
    return 1;
}
