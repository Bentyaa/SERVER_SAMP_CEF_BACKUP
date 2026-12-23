#if defined _SRC_FACTIONS_CRIME_INC
    #endinput
#endif
#define _SRC_FACTIONS_CRIME_INC

// Sistem Kriminal & Aktivitas Ilegal/Berburu (exact koordinat GM-HOPE-3.0 dari 007_factions_crime.sql):
//   1. Robbery (11 Brankas Toko unik) -> alarm SAPD + wanted + hasil $450-$950 via Econ_Credit
//   2. Ladang Kanabis (24 titik) -> Panen Daun Kanabis (#15) -> Olah Paket Kanabis (#16)
//   3. Uranium (31 titik) -> Ambil Bijih Uranium (#17) -> Mixer Kapsul Uranium (#18)
//   4. Hunting (22 Rusa) -> Daging Rusa (#19) / Kulit Rusa (#20) -> jual legal Pasar #4
//   5. Pengepul Pasar Gelap -> jual atomik Paket Kanabis ($420) & Kapsul Uranium ($550)

forward OnCrimeRobberyLoaded();
forward OnCrimeLadangLoaded();
forward OnCrimeUraniumLoaded();
forward OnCrimeHuntingLoaded();
forward OnCrimeWorkDone(playerid, seq);
forward OnCrimeRobPayDone(charId, playerid, ok, extraArg);
forward OnCrimeOlahKanabisDone(charId, playerid, ok, extraArg);
forward OnCrimeOlahUraniumDone(charId, playerid, ok, extraArg);
forward OnCrimeItemGranted(charId, playerid, ok, extraArg);
forward OnCrimeBlackMarketConsumeDone(charId, playerid, ok, extraArg);
forward OnCrimeBlackMarketPayDone(charId, playerid, ok, extraArg);

static stock Crime_DestroyNodeArray(arr[][E_CRIME_NODE], maxCount)
{
    for (new i = 0; i < maxCount; i++)
    {
        if (arr[i][cnObj] != STREAMER_TAG_OBJECT:INVALID_STREAMER_ID)
        {
            DestroyDynamicObject(arr[i][cnObj]);
            arr[i][cnObj] = STREAMER_TAG_OBJECT:INVALID_STREAMER_ID;
        }
        if (arr[i][cnLbl] != STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID)
        {
            DestroyDynamic3DTextLabel(arr[i][cnLbl]);
            arr[i][cnLbl] = STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID;
        }
        arr[i][cnActive] = false;
        arr[i][cnCooldownSec] = 0;
    }
}

stock Crime_InitHandles()
{
    for (new i = 0; i < CRIME_MAX_ROBBERY; i++)
    {
        gRobberyNodes[i][cnActive] = false;
        gRobberyNodes[i][cnObj] = STREAMER_TAG_OBJECT:INVALID_STREAMER_ID;
        gRobberyNodes[i][cnLbl] = STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID;
    }
    for (new i = 0; i < CRIME_MAX_LADANG; i++)
    {
        gLadangNodes[i][cnActive] = false;
        gLadangNodes[i][cnObj] = STREAMER_TAG_OBJECT:INVALID_STREAMER_ID;
        gLadangNodes[i][cnLbl] = STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID;
    }
    for (new i = 0; i < CRIME_MAX_URANIUM; i++)
    {
        gUraniumNodes[i][cnActive] = false;
        gUraniumNodes[i][cnObj] = STREAMER_TAG_OBJECT:INVALID_STREAMER_ID;
        gUraniumNodes[i][cnLbl] = STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID;
    }
    for (new i = 0; i < CRIME_MAX_HUNTING; i++)
    {
        gHuntingNodes[i][cnActive] = false;
        gHuntingNodes[i][cnObj] = STREAMER_TAG_OBJECT:INVALID_STREAMER_ID;
        gHuntingNodes[i][cnLbl] = STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID;
    }
    gRobberyCount = 0;
    gLadangCount = 0;
    gUraniumCount = 0;
    gHuntingCount = 0;
}

stock Crime_DestroyAll()
{
    Crime_DestroyNodeArray(gRobberyNodes, CRIME_MAX_ROBBERY);
    Crime_DestroyNodeArray(gLadangNodes, CRIME_MAX_LADANG);
    Crime_DestroyNodeArray(gUraniumNodes, CRIME_MAX_URANIUM);
    Crime_DestroyNodeArray(gHuntingNodes, CRIME_MAX_HUNTING);
    gRobberyCount = 0;
    gLadangCount = 0;
    gUraniumCount = 0;
    gHuntingCount = 0;
}

stock Crime_LoadAllFromDb()
{
    if (!Db_IsConnected()) return;

    mysql_tquery(gDbHandle, "SELECT id, label, pos_x, pos_y, pos_z, rot_z, interior, virtual_world FROM robbery_points WHERE active=1 ORDER BY id ASC", "OnCrimeRobberyLoaded", "");
    mysql_tquery(gDbHandle, "SELECT id, pos_x, pos_y, pos_z, rot_x, rot_y, rot_z, interior, virtual_world FROM ladang_points WHERE active=1 ORDER BY id ASC", "OnCrimeLadangLoaded", "");
    mysql_tquery(gDbHandle, "SELECT id, pos_x, pos_y, pos_z, interior, virtual_world FROM uranium_points WHERE active=1 ORDER BY id ASC", "OnCrimeUraniumLoaded", "");
    mysql_tquery(gDbHandle, "SELECT id, pos_x, pos_y, pos_z, rot_x, rot_y, rot_z, interior, virtual_world FROM hunting_points WHERE active=1 ORDER BY id ASC", "OnCrimeHuntingLoaded", "");
}

public OnCrimeRobberyLoaded()
{
    new rows = cache_num_rows();
    gRobberyCount = 0;
    for (new r = 0; r < rows && gRobberyCount < CRIME_MAX_ROBBERY; r++)
    {
        new idx = gRobberyCount++;
        gRobberyNodes[idx][cnActive] = true;
        gRobberyNodes[idx][cnCooldownSec] = 0;
        cache_get_value_name_int(r, "id", gRobberyNodes[idx][cnId]);
        cache_get_value_name(r, "label", gRobberyNodes[idx][cnLabel], 49);
        cache_get_value_name_float(r, "pos_x", gRobberyNodes[idx][cnPosX]);
        cache_get_value_name_float(r, "pos_y", gRobberyNodes[idx][cnPosY]);
        cache_get_value_name_float(r, "pos_z", gRobberyNodes[idx][cnPosZ]);
        cache_get_value_name_float(r, "rot_z", gRobberyNodes[idx][cnRotZ]);
        cache_get_value_name_int(r, "interior", gRobberyNodes[idx][cnInterior]);
        cache_get_value_name_int(r, "virtual_world", gRobberyNodes[idx][cnVirtualWorld]);

        gRobberyNodes[idx][cnObj] = CreateDynamicObject(
            2332, gRobberyNodes[idx][cnPosX], gRobberyNodes[idx][cnPosY], gRobberyNodes[idx][cnPosZ],
            0.0, 0.0, gRobberyNodes[idx][cnRotZ],
            gRobberyNodes[idx][cnVirtualWorld], gRobberyNodes[idx][cnInterior], -1, 80.0, 80.0
        );
        new lbl[128];
        format(lbl, sizeof(lbl), "{EF4444}[#%d · %s]\n{FFFFFF}Brankas Toko", gRobberyNodes[idx][cnId], gRobberyNodes[idx][cnLabel]);
        gRobberyNodes[idx][cnLbl] = CreateDynamic3DTextLabel(
            lbl, 0xFFFFFFFF, gRobberyNodes[idx][cnPosX], gRobberyNodes[idx][cnPosY], gRobberyNodes[idx][cnPosZ] + 0.55,
            10.0, INVALID_PLAYER_ID, INVALID_VEHICLE_ID, 0,
            gRobberyNodes[idx][cnVirtualWorld], gRobberyNodes[idx][cnInterior]
        );
    }
    printf("[CRIME] Memuat %d titik Brankas Perampokan dari MariaDB.", gRobberyCount);
    return 1;
}

public OnCrimeLadangLoaded()
{
    new rows = cache_num_rows();
    gLadangCount = 0;
    for (new r = 0; r < rows && gLadangCount < CRIME_MAX_LADANG; r++)
    {
        new idx = gLadangCount++;
        gLadangNodes[idx][cnActive] = true;
        gLadangNodes[idx][cnCooldownSec] = 0;
        cache_get_value_name_int(r, "id", gLadangNodes[idx][cnId]);
        cache_get_value_name_float(r, "pos_x", gLadangNodes[idx][cnPosX]);
        cache_get_value_name_float(r, "pos_y", gLadangNodes[idx][cnPosY]);
        cache_get_value_name_float(r, "pos_z", gLadangNodes[idx][cnPosZ]);
        cache_get_value_name_float(r, "rot_x", gLadangNodes[idx][cnRotX]);
        cache_get_value_name_float(r, "rot_y", gLadangNodes[idx][cnRotY]);
        cache_get_value_name_float(r, "rot_z", gLadangNodes[idx][cnRotZ]);
        cache_get_value_name_int(r, "interior", gLadangNodes[idx][cnInterior]);
        cache_get_value_name_int(r, "virtual_world", gLadangNodes[idx][cnVirtualWorld]);

        gLadangNodes[idx][cnObj] = CreateDynamicObject(
            19473, gLadangNodes[idx][cnPosX], gLadangNodes[idx][cnPosY], gLadangNodes[idx][cnPosZ],
            gLadangNodes[idx][cnRotX], gLadangNodes[idx][cnRotY], gLadangNodes[idx][cnRotZ],
            gLadangNodes[idx][cnVirtualWorld], gLadangNodes[idx][cnInterior], -1, 100.0, 100.0
        );
        gLadangNodes[idx][cnLbl] = CreateDynamic3DTextLabel(
            "{22C55E}[TANAMAN KANABIS]",
            0xFFFFFFFF, gLadangNodes[idx][cnPosX], gLadangNodes[idx][cnPosY], gLadangNodes[idx][cnPosZ] + 0.7,
            10.0, INVALID_PLAYER_ID, INVALID_VEHICLE_ID, 0,
            gLadangNodes[idx][cnVirtualWorld], gLadangNodes[idx][cnInterior]
        );
    }
    printf("[CRIME] Memuat %d titik Ladang Kanabis dari MariaDB.", gLadangCount);
    return 1;
}

public OnCrimeUraniumLoaded()
{
    new rows = cache_num_rows();
    gUraniumCount = 0;
    for (new r = 0; r < rows && gUraniumCount < CRIME_MAX_URANIUM; r++)
    {
        new idx = gUraniumCount++;
        gUraniumNodes[idx][cnActive] = true;
        gUraniumNodes[idx][cnCooldownSec] = 0;
        cache_get_value_name_int(r, "id", gUraniumNodes[idx][cnId]);
        cache_get_value_name_float(r, "pos_x", gUraniumNodes[idx][cnPosX]);
        cache_get_value_name_float(r, "pos_y", gUraniumNodes[idx][cnPosY]);
        cache_get_value_name_float(r, "pos_z", gUraniumNodes[idx][cnPosZ]);
        cache_get_value_name_int(r, "interior", gUraniumNodes[idx][cnInterior]);
        cache_get_value_name_int(r, "virtual_world", gUraniumNodes[idx][cnVirtualWorld]);

        gUraniumNodes[idx][cnObj] = CreateDynamicObject(
            3632, gUraniumNodes[idx][cnPosX], gUraniumNodes[idx][cnPosY], gUraniumNodes[idx][cnPosZ],
            0.0, 0.0, 0.0,
            gUraniumNodes[idx][cnVirtualWorld], gUraniumNodes[idx][cnInterior], -1, 100.0, 100.0
        );
        gUraniumNodes[idx][cnLbl] = CreateDynamic3DTextLabel(
            "{A855F7}[BIJIH URANIUM]",
            0xFFFFFFFF, gUraniumNodes[idx][cnPosX], gUraniumNodes[idx][cnPosY], gUraniumNodes[idx][cnPosZ] + 0.7,
            10.0, INVALID_PLAYER_ID, INVALID_VEHICLE_ID, 0,
            gUraniumNodes[idx][cnVirtualWorld], gUraniumNodes[idx][cnInterior]
        );
    }
    printf("[CRIME] Memuat %d titik Uranium dari MariaDB.", gUraniumCount);
    return 1;
}

public OnCrimeHuntingLoaded()
{
    new rows = cache_num_rows();
    gHuntingCount = 0;
    for (new r = 0; r < rows && gHuntingCount < CRIME_MAX_HUNTING; r++)
    {
        new idx = gHuntingCount++;
        gHuntingNodes[idx][cnActive] = true;
        gHuntingNodes[idx][cnCooldownSec] = 0;
        cache_get_value_name_int(r, "id", gHuntingNodes[idx][cnId]);
        cache_get_value_name_float(r, "pos_x", gHuntingNodes[idx][cnPosX]);
        cache_get_value_name_float(r, "pos_y", gHuntingNodes[idx][cnPosY]);
        cache_get_value_name_float(r, "pos_z", gHuntingNodes[idx][cnPosZ]);
        cache_get_value_name_float(r, "rot_x", gHuntingNodes[idx][cnRotX]);
        cache_get_value_name_float(r, "rot_y", gHuntingNodes[idx][cnRotY]);
        cache_get_value_name_float(r, "rot_z", gHuntingNodes[idx][cnRotZ]);
        cache_get_value_name_int(r, "interior", gHuntingNodes[idx][cnInterior]);
        cache_get_value_name_int(r, "virtual_world", gHuntingNodes[idx][cnVirtualWorld]);

        gHuntingNodes[idx][cnObj] = CreateDynamicObject(
            19315, gHuntingNodes[idx][cnPosX], gHuntingNodes[idx][cnPosY], gHuntingNodes[idx][cnPosZ],
            gHuntingNodes[idx][cnRotX], gHuntingNodes[idx][cnRotY], gHuntingNodes[idx][cnRotZ],
            gHuntingNodes[idx][cnVirtualWorld], gHuntingNodes[idx][cnInterior], -1, 150.0, 150.0
        );
        gHuntingNodes[idx][cnLbl] = CreateDynamic3DTextLabel(
            "{F5C842}[RUSA LIAR]",
            0xFFFFFFFF, gHuntingNodes[idx][cnPosX], gHuntingNodes[idx][cnPosY], gHuntingNodes[idx][cnPosZ] + 0.9,
            12.0, INVALID_PLAYER_ID, INVALID_VEHICLE_ID, 0,
            gHuntingNodes[idx][cnVirtualWorld], gHuntingNodes[idx][cnInterior]
        );
    }
    printf("[CRIME] Memuat %d titik Rusa Berburu dari MariaDB.", gHuntingCount);
    return 1;
}

static stock Crime_AddWanted(playerid, delta)
{
    gPlayer[playerid][pWantedLevel] += delta;
    if (gPlayer[playerid][pWantedLevel] > 6) gPlayer[playerid][pWantedLevel] = 6;
    if (Db_IsConnected() && gPlayer[playerid][pCharId] > 0)
    {
        new q[128];
        mysql_format(gDbHandle, q, sizeof(q),
            "UPDATE characters SET wanted_level=%d WHERE id=%d",
            gPlayer[playerid][pWantedLevel], gPlayer[playerid][pCharId]);
        mysql_tquery(gDbHandle, q);
    }
}

static stock bool:Crime_CanStartAction(playerid)
{
    if (GetPlayerState(playerid) != PLAYER_STATE_ONFOOT || gPlayer[playerid][pKnockedDown] || gFactionPlayer[playerid][fpCuffed])
    {
        return false;
    }
    if (gFactionPlayer[playerid][fpCrimeAct] != CRIME_ACT_NONE || gFactionPlayer[playerid][fpTxBusy] || Inv_IsTxBusy(playerid) || Robbery_Active(playerid, 0))
    {
        Hud_Notify(playerid, "warning", "Aktivitas", "Tunggu aktivitas atau transaksi Anda sebelumnya selesai.", 3200);
        return false;
    }
    return true;
}

// =========================================================================
// 1. Perampokan Brankas Toko (11 titik)
// =========================================================================
public bool:Crime_ValidRobberyTarget(playerid, node)
{
    return node >= 0 && node < gRobberyCount && gRobberyNodes[node][cnActive]
        && !gRobberyNodes[node][cnCooldownSec]
        && !(gPlayer[playerid][pFactionId] == FACTION_SAPD && gFactionPlayer[playerid][fpDuty])
        && GetPlayerInterior(playerid) == gRobberyNodes[node][cnInterior]
        && GetPlayerVirtualWorld(playerid) == gRobberyNodes[node][cnVirtualWorld]
        && IsPlayerInRangeOfPoint(playerid, 3.0, gRobberyNodes[node][cnPosX], gRobberyNodes[node][cnPosY], gRobberyNodes[node][cnPosZ]);
}

stock bool:Crime_TryRobbery(playerid)
{
    new found = -1;
    for (new i = 0; i < gRobberyCount; i++)
    {
        if (gRobberyNodes[i][cnActive]
            && GetPlayerInterior(playerid) == gRobberyNodes[i][cnInterior]
            && GetPlayerVirtualWorld(playerid) == gRobberyNodes[i][cnVirtualWorld]
            && IsPlayerInRangeOfPoint(playerid, 3.0, gRobberyNodes[i][cnPosX], gRobberyNodes[i][cnPosY], gRobberyNodes[i][cnPosZ]))
        {
            found = i;
            break;
        }
    }
    if (found == -1) return false;
    if (!Crime_CanStartAction(playerid)) return true;

    if (gPlayer[playerid][pFactionId] == FACTION_SAPD && gFactionPlayer[playerid][fpDuty])
    {
        Hud_Notify(playerid, "error", "SAPD", "Petugas SAPD ON DUTY dilarang membobol brankas toko!", 4000);
        return true;
    }
    if (gRobberyNodes[found][cnCooldownSec] > 0)
    {
        new msg[96];
        format(msg, sizeof(msg), "Brankas ini baru saja dirampok. Tunggu %d detik lagi.", gRobberyNodes[found][cnCooldownSec]);
        Hud_Notify(playerid, "warning", "Perampokan", msg, 3800);
        return true;
    }

    if (!Robbery_Open(playerid, ROBBERY_SAFE, found))
    {
        Hud_Notify(playerid, "warning", "Perampokan", "CEF harus siap dan aktivitas lain harus selesai.", 3800);
        return true;
    }

    // Kirim alarm ke seluruh SAPD ON DUTY
    new alarm[160];
    format(alarm, sizeof(alarm), "ALARM PERAMPOKAN! %s (#%d) sedang dibobol! Segera kirim unit SAPD!",
        gRobberyNodes[found][cnLabel], gRobberyNodes[found][cnId]);
    Faction_Broadcast(FACTION_SAPD, "danger", "ALARM PERAMPOKAN", alarm, true, true);
    Hud_Notify(playerid, "warning", "Membobol Brankas", "Selesaikan minigame. Alarm polisi telah berbunyi!", 5500);
    return true;
}

stock Crime_StartRobberyWork(playerid, node)
{
    if (!Crime_CanStartAction(playerid) || !Crime_ValidRobberyTarget(playerid, node)) return;
    gFactionPlayer[playerid][fpCrimeAct] = CRIME_ACT_ROBBERY;
    gFactionPlayer[playerid][fpCrimeNodeIdx] = node;
    ApplyAnimation(playerid, "BOMBER", "BOM_Plant", 4.1, true, false, false, false, 0, SYNC_ALL);
    gFactionPlayer[playerid][fpCrimeTimer] = SetTimerEx("OnCrimeWorkDone", CRIME_ROB_MS, false, "ii", playerid, gFactionPlayer[playerid][fpSessionSeq]);
    Hud_StartProgress(playerid, "Membobol Brankas Toko...", CRIME_ROB_MS, false);
}

// =========================================================================
// 2. Ladang Kanabis (24 titik) & Pengolahan
// =========================================================================
stock bool:Crime_TryLadang(playerid)
{
    new found = -1;
    for (new i = 0; i < gLadangCount; i++)
    {
        if (gLadangNodes[i][cnActive]
            && IsPlayerInRangeOfPoint(playerid, 2.8, gLadangNodes[i][cnPosX], gLadangNodes[i][cnPosY], gLadangNodes[i][cnPosZ]))
        {
            found = i;
            break;
        }
    }
    if (found == -1) return false;
    if (!Crime_CanStartAction(playerid)) return true;

    if (gLadangNodes[found][cnCooldownSec] > 0)
    {
        new msg[96];
        format(msg, sizeof(msg), "Tanaman ini baru dipanen. Tunggu %d detik atau pilih tanaman lain.", gLadangNodes[found][cnCooldownSec]);
        Hud_Notify(playerid, "warning", "Ladang Kanabis", msg, 3500);
        return true;
    }

    gFactionPlayer[playerid][fpCrimeAct] = CRIME_ACT_LADANG;
    gFactionPlayer[playerid][fpCrimeNodeIdx] = found;
    ApplyAnimation(playerid, "BOMBER", "BOM_Plant", 4.1, true, false, false, false, 0, SYNC_ALL);
    gFactionPlayer[playerid][fpCrimeTimer] = SetTimerEx("OnCrimeWorkDone", CRIME_WORK_MS, false, "ii", playerid, gFactionPlayer[playerid][fpSessionSeq]);
    Hud_StartProgress(playerid, "Memanen Daun Kanabis...", CRIME_WORK_MS, false);
    Hud_Notify(playerid, "info", "Ladang Kanabis", "Sedang memanen Daun Kanabis (3,5 detik)...", 3500);
    return true;
}

stock bool:Crime_TryOlahKanabis(playerid)
{
    if (!IsPlayerInRangeOfPoint(playerid, 4.5, CRIME_KANABIS_OLAH_X, CRIME_KANABIS_OLAH_Y, CRIME_KANABIS_OLAH_Z)) return false;
    if (!Crime_CanStartAction(playerid)) return true;
    if (Inv_FindSlotWithItem(playerid, FACTION_ITEM_KANABIS_RAW, 2) == -1)
    {
        Hud_Notify(playerid, "warning", "Olah Kanabis", "Diperlukan minimal 2x Daun Kanabis dalam 1 slot untuk diolah.", 3800);
        return true;
    }
    gFactionPlayer[playerid][fpCrimeAct] = CRIME_ACT_OLAH_KANABIS;
    gFactionPlayer[playerid][fpCrimeNodeIdx] = -1;
    ApplyAnimation(playerid, "BD_FIRE", "wash_up", 4.1, true, false, false, false, 0, SYNC_ALL);
    gFactionPlayer[playerid][fpCrimeTimer] = SetTimerEx("OnCrimeWorkDone", CRIME_WORK_MS, false, "ii", playerid, gFactionPlayer[playerid][fpSessionSeq]);
    Hud_StartProgress(playerid, "Mengolah Paket Kanabis...", CRIME_WORK_MS, false);
    Hud_Notify(playerid, "info", "Olah Kanabis", "Mengolah 2x Daun Kanabis menjadi Paket Kanabis (3,5 detik)...", 3500);
    return true;
}

// =========================================================================
// 3. Uranium (31 titik) & Mixer Uranium
// =========================================================================
stock bool:Crime_TryUranium(playerid)
{
    new found = -1;
    for (new i = 0; i < gUraniumCount; i++)
    {
        if (gUraniumNodes[i][cnActive]
            && IsPlayerInRangeOfPoint(playerid, 2.8, gUraniumNodes[i][cnPosX], gUraniumNodes[i][cnPosY], gUraniumNodes[i][cnPosZ]))
        {
            found = i;
            break;
        }
    }
    if (found == -1) return false;
    if (!Crime_CanStartAction(playerid)) return true;

    if (gUraniumNodes[found][cnCooldownSec] > 0)
    {
        new msg[96];
        format(msg, sizeof(msg), "Titik uranium ini baru diambil. Tunggu %d detik atau pindah titik.", gUraniumNodes[found][cnCooldownSec]);
        Hud_Notify(playerid, "warning", "Uranium", msg, 3500);
        return true;
    }

    gFactionPlayer[playerid][fpCrimeAct] = CRIME_ACT_URANIUM;
    gFactionPlayer[playerid][fpCrimeNodeIdx] = found;
    ApplyAnimation(playerid, "BOMBER", "BOM_Plant", 4.1, true, false, false, false, 0, SYNC_ALL);
    gFactionPlayer[playerid][fpCrimeTimer] = SetTimerEx("OnCrimeWorkDone", CRIME_WORK_MS, false, "ii", playerid, gFactionPlayer[playerid][fpSessionSeq]);
    Hud_StartProgress(playerid, "Mengambil Bijih Uranium...", CRIME_WORK_MS, false);
    Hud_Notify(playerid, "info", "Uranium", "Sedang mengambil Bijih Uranium (3,5 detik)...", 3500);
    return true;
}

stock bool:Crime_TryOlahUranium(playerid)
{
    if (!IsPlayerInRangeOfPoint(playerid, 4.5, CRIME_URANIUM_MIX_X, CRIME_URANIUM_MIX_Y, CRIME_URANIUM_MIX_Z)) return false;
    if (!Crime_CanStartAction(playerid)) return true;
    if (Inv_FindSlotWithItem(playerid, FACTION_ITEM_URANIUM_RAW, 2) == -1)
    {
        Hud_Notify(playerid, "warning", "Mixer Uranium", "Diperlukan minimal 2x Bijih Uranium dalam 1 slot untuk diproses.", 3800);
        return true;
    }
    gFactionPlayer[playerid][fpCrimeAct] = CRIME_ACT_OLAH_URANIUM;
    gFactionPlayer[playerid][fpCrimeNodeIdx] = -1;
    ApplyAnimation(playerid, "BD_FIRE", "wash_up", 4.1, true, false, false, false, 0, SYNC_ALL);
    gFactionPlayer[playerid][fpCrimeTimer] = SetTimerEx("OnCrimeWorkDone", CRIME_WORK_MS, false, "ii", playerid, gFactionPlayer[playerid][fpSessionSeq]);
    Hud_StartProgress(playerid, "Memproses Kapsul Uranium...", CRIME_WORK_MS, false);
    Hud_Notify(playerid, "info", "Mixer Uranium", "Memproses 2x Bijih Uranium menjadi Kapsul Uranium (3,5 detik)...", 3500);
    return true;
}

// =========================================================================
// 4. Berburu Rusa (22 titik)
// =========================================================================
stock bool:Crime_TryHunting(playerid)
{
    new found = -1;
    for (new i = 0; i < gHuntingCount; i++)
    {
        if (gHuntingNodes[i][cnActive]
            && IsPlayerInRangeOfPoint(playerid, 3.2, gHuntingNodes[i][cnPosX], gHuntingNodes[i][cnPosY], gHuntingNodes[i][cnPosZ]))
        {
            found = i;
            break;
        }
    }
    if (found == -1) return false;
    if (!Crime_CanStartAction(playerid)) return true;

    if (gHuntingNodes[found][cnCooldownSec] > 0)
    {
        new msg[96];
        format(msg, sizeof(msg), "Rusa di titik ini baru diburu. Tunggu %d detik atau cari titik lain.", gHuntingNodes[found][cnCooldownSec]);
        Hud_Notify(playerid, "warning", "Berburu", msg, 3500);
        return true;
    }

    gFactionPlayer[playerid][fpCrimeAct] = CRIME_ACT_HUNTING;
    gFactionPlayer[playerid][fpCrimeNodeIdx] = found;
    ApplyAnimation(playerid, "BOMBER", "BOM_Plant", 4.1, true, false, false, false, 0, SYNC_ALL);
    gFactionPlayer[playerid][fpCrimeTimer] = SetTimerEx("OnCrimeWorkDone", CRIME_WORK_MS, false, "ii", playerid, gFactionPlayer[playerid][fpSessionSeq]);
    Hud_StartProgress(playerid, "Memproses Hasil Buruan Rusa...", CRIME_WORK_MS, false);
    if (!gPlayer[playerid][pHasHuntLicense])
    {
        Hud_Notify(playerid, "warning", "Berburu Ilegal!", "Anda tidak punya Izin Berburu (/buatizinburu)! Berburu liar menambah tingkat Wanted.", 4000);
    }
    else
    {
        Hud_Notify(playerid, "info", "Berburu Legal", "Sedang memproses hasil buruan rusa (3,5 detik)...", 3500);
    }
    return true;
}

// =========================================================================
// 5. Pengepul Pasar Gelap (Jual Atomik Paket Kanabis & Kapsul Uranium)
// =========================================================================
stock bool:Crime_TrySellBlackMarket(playerid)
{
    if (!IsPlayerInRangeOfPoint(playerid, 4.5, CRIME_BLACKMARKET_X, CRIME_BLACKMARKET_Y, CRIME_BLACKMARKET_Z)) return false;
    if (!Crime_CanStartAction(playerid)) return true;

    new slot = Inv_FindSlotWithItem(playerid, FACTION_ITEM_URANIUM_PACK, 1);
    new itemId = FACTION_ITEM_URANIUM_PACK;
    new unitPrice = CRIME_PRICE_URANIUM;
    if (slot == -1)
    {
        slot = Inv_FindSlotWithItem(playerid, FACTION_ITEM_KANABIS_PACK, 1);
        itemId = FACTION_ITEM_KANABIS_PACK;
        unitPrice = CRIME_PRICE_KANABIS;
    }
    if (slot == -1)
    {
        Hud_Notify(playerid, "info", "Pasar Gelap", "Anda tidak membawa Paket Kanabis atau Kapsul Uranium untuk dijual.", 4200);
        return true;
    }

    new qty = gPlayerInv[playerid][slot][invQty];
    new total = qty * unitPrice;
    gFactionPlayer[playerid][fpTxBusy] = true;
    gFactionPlayer[playerid][fpPendAmount] = total;
    gFactionPlayer[playerid][fpPendQty] = qty;
    gFactionPlayer[playerid][fpPendExtraId] = itemId;
    new seq = gFactionPlayer[playerid][fpSessionSeq];
    if (!Inv_JobConsumeItem(playerid, slot, itemId, qty, "Jual Pasar Gelap", "OnCrimeBlackMarketConsumeDone", seq))
    {
        gFactionPlayer[playerid][fpTxBusy] = false;
        return true;
    }
    return true;
}

public OnCrimeBlackMarketConsumeDone(charId, playerid, ok, extraArg)
{
    #pragma unused charId
    if (playerid == INVALID_PLAYER_ID || !IsPlayerConnected(playerid) || gFactionPlayer[playerid][fpSessionSeq] != extraArg) return 1;
    if (ok != 1)
    {
        gFactionPlayer[playerid][fpTxBusy] = false;
        Hud_Notify(playerid, "error", "Pasar Gelap", "Penjualan gagal: isi tas berubah.", 3800);
        return 1;
    }
    new total = gFactionPlayer[playerid][fpPendAmount];
    if (!Econ_Credit(playerid, ECON_WALLET_CASH, total, "black_market", "Pengepul Gelap", "Penjualan barang ilegal", "OnCrimeBlackMarketPayDone", extraArg))
    {
        gFactionPlayer[playerid][fpTxBusy] = false;
    }
    return 1;
}

public OnCrimeBlackMarketPayDone(charId, playerid, ok, extraArg)
{
    #pragma unused charId
    if (playerid == INVALID_PLAYER_ID || !IsPlayerConnected(playerid) || gFactionPlayer[playerid][fpSessionSeq] != extraArg) return 1;
    gFactionPlayer[playerid][fpTxBusy] = false;
    if (ok == 1)
    {
        new msg[128];
        format(msg, sizeof(msg), "Terjual %dx %s di Pasar Gelap seharga $%d (Tunai)!",
            gFactionPlayer[playerid][fpPendQty], gItemCatalog[gFactionPlayer[playerid][fpPendExtraId]][eItemName],
            gFactionPlayer[playerid][fpPendAmount]);
        Hud_Notify(playerid, "success", "Pasar Gelap", msg, 4800);
    }
    return 1;
}

// =========================================================================
// Callback Penyelesaian Aksi Kriminal / Berburu
// =========================================================================
public OnCrimeWorkDone(playerid, seq)
{
    gFactionPlayer[playerid][fpCrimeTimer] = -1;
    if (!IsPlayerConnected(playerid) || !gPlayer[playerid][pLoggedIn] || gFactionPlayer[playerid][fpSessionSeq] != seq) return 1;

    new E_CRIME_ACT:act = gFactionPlayer[playerid][fpCrimeAct];
    new nodeIdx = gFactionPlayer[playerid][fpCrimeNodeIdx];
    gFactionPlayer[playerid][fpCrimeAct] = CRIME_ACT_NONE;
    gFactionPlayer[playerid][fpCrimeNodeIdx] = -1;
    ClearAnimations(playerid, SYNC_ALL);
    Hud_StopProgress(playerid, false);

    if (gPlayer[playerid][pKnockedDown] || gFactionPlayer[playerid][fpCuffed]) return 1;

    switch (act)
    {
        case CRIME_ACT_ROBBERY:
        {
            if (GetPlayerState(playerid) != PLAYER_STATE_ONFOOT || !Crime_ValidRobberyTarget(playerid, nodeIdx))
            {
                Hud_Notify(playerid, "warning", "Perampokan", "Pembobolan batal karena kondisi atau target berubah.", 3800);
                return 1;
            }
            gRobberyNodes[nodeIdx][cnCooldownSec] = CRIME_ROB_COOLDOWN_SEC;
            new loot = CRIME_ROB_MIN_PAY + random((CRIME_ROB_MAX_PAY - CRIME_ROB_MIN_PAY) + 1);
            Crime_AddWanted(playerid, 2);
            if (!Inv_JobGrantItem(playerid, INV_ITEM_RED_MONEY, loot, "Hasil Perampokan Brankas", "OnCrimeRobPayDone", loot))
            {
                Econ_Credit(playerid, ECON_WALLET_CASH, loot, "robbery", "Brankas Toko", "Hasil perampokan brankas", "OnCrimeRobPayDone", loot);
            }
        }
        case CRIME_ACT_LADANG:
        {
            if (nodeIdx >= 0 && nodeIdx < gLadangCount) gLadangNodes[nodeIdx][cnCooldownSec] = CRIME_NODE_COOLDOWN_SEC;
            Inv_JobGrantItem(playerid, FACTION_ITEM_KANABIS_RAW, 2, "Panen Ladang Kanabis", "OnCrimeItemGranted", 1);
        }
        case CRIME_ACT_OLAH_KANABIS:
        {
            new slot = Inv_FindSlotWithItem(playerid, FACTION_ITEM_KANABIS_RAW, 2);
            if (slot != -1) Inv_JobConsumeItem(playerid, slot, FACTION_ITEM_KANABIS_RAW, 2, "Olah Kanabis", "OnCrimeOlahKanabisDone", seq);
        }
        case CRIME_ACT_URANIUM:
        {
            if (nodeIdx >= 0 && nodeIdx < gUraniumCount) gUraniumNodes[nodeIdx][cnCooldownSec] = CRIME_NODE_COOLDOWN_SEC;
            Inv_JobGrantItem(playerid, FACTION_ITEM_URANIUM_RAW, 2, "Ambil Bijih Uranium", "OnCrimeItemGranted", 3);
        }
        case CRIME_ACT_OLAH_URANIUM:
        {
            new slot = Inv_FindSlotWithItem(playerid, FACTION_ITEM_URANIUM_RAW, 2);
            if (slot != -1) Inv_JobConsumeItem(playerid, slot, FACTION_ITEM_URANIUM_RAW, 2, "Mixer Uranium", "OnCrimeOlahUraniumDone", seq);
        }
        case CRIME_ACT_HUNTING:
        {
            if (nodeIdx >= 0 && nodeIdx < gHuntingCount) gHuntingNodes[nodeIdx][cnCooldownSec] = CRIME_NODE_COOLDOWN_SEC;
            if (!gPlayer[playerid][pHasHuntLicense]) Crime_AddWanted(playerid, 1);
            if (random(100) < 40)
            {
                Inv_JobGrantItem(playerid, FACTION_ITEM_KULIT_RUSA, 1, "Berburu Kulit Rusa", "OnCrimeItemGranted", 6);
            }
            else
            {
                Inv_JobGrantItem(playerid, FACTION_ITEM_DAGING_RUSA, 1, "Berburu Daging Rusa", "OnCrimeItemGranted", 5);
            }
        }
        default: {}
    }
    return 1;
}

public OnCrimeRobPayDone(charId, playerid, ok, extraArg)
{
    #pragma unused charId
    if (ok == 1 && playerid != INVALID_PLAYER_ID && IsPlayerConnected(playerid))
    {
        new msg[128];
        format(msg, sizeof(msg), "Brankas terbuka! Anda merampas $%d Uang Kotor (RedMoney) ke /tas (Wanted +2). Cuci via /cuciuang!", extraArg);
        Hud_Notify(playerid, "success", "Perampokan Berhasil", msg, 5500);
    }
    return 1;
}

public OnCrimeOlahKanabisDone(charId, playerid, ok, extraArg)
{
    #pragma unused charId
    if (ok == 1 && playerid != INVALID_PLAYER_ID && IsPlayerConnected(playerid) && gFactionPlayer[playerid][fpSessionSeq] == extraArg)
    {
        Inv_JobGrantItem(playerid, FACTION_ITEM_KANABIS_PACK, 2, "Hasil Olah Kanabis", "OnCrimeItemGranted", 2);
    }
    return 1;
}

public OnCrimeOlahUraniumDone(charId, playerid, ok, extraArg)
{
    #pragma unused charId
    if (ok == 1 && playerid != INVALID_PLAYER_ID && IsPlayerConnected(playerid) && gFactionPlayer[playerid][fpSessionSeq] == extraArg)
    {
        Inv_JobGrantItem(playerid, FACTION_ITEM_URANIUM_PACK, 2, "Hasil Mixer Uranium", "OnCrimeItemGranted", 4);
    }
    return 1;
}

public OnCrimeItemGranted(charId, playerid, ok, extraArg)
{
    #pragma unused charId
    if (ok != 1 || playerid == INVALID_PLAYER_ID || !IsPlayerConnected(playerid)) return 1;
    switch (extraArg)
    {
        case 1: Hud_Notify(playerid, "success", "Ladang Kanabis", "Mendapat +2x Daun Kanabis! Olah di pos pengolahan (/olahkanabis).", 4200);
        case 2: Hud_Notify(playerid, "success", "Olah Kanabis", "Berhasil mengolah -> +2x Paket Kanabis! Jual di Pasar Gelap (/jualgelap).", 4500);
        case 3: Hud_Notify(playerid, "success", "Uranium", "Mendapat +2x Bijih Uranium! Proses di Mixer Uranium (/olahuranium).", 4200);
        case 4: Hud_Notify(playerid, "success", "Mixer Uranium", "Berhasil memproses -> +2x Kapsul Uranium! Jual di Pasar Gelap (/jualgelap).", 4500);
        case 5: Hud_Notify(playerid, "success", "Berburu", "Mendapat +1x Daging Rusa! Jual di Pasar #4 ($180/pcs).", 4200);
        case 6: Hud_Notify(playerid, "success", "Berburu", "Mendapat +1x Kulit Rusa! Jual di Pasar #4 ($220/pcs).", 4200);
    }
    return 1;
}

stock Crime_SecondTick()
{
    for (new i = 0; i < gRobberyCount; i++) if (gRobberyNodes[i][cnCooldownSec] > 0) gRobberyNodes[i][cnCooldownSec]--;
    for (new i = 0; i < gLadangCount; i++)  if (gLadangNodes[i][cnCooldownSec] > 0)  gLadangNodes[i][cnCooldownSec]--;
    for (new i = 0; i < gUraniumCount; i++) if (gUraniumNodes[i][cnCooldownSec] > 0) gUraniumNodes[i][cnCooldownSec]--;
    for (new i = 0; i < gHuntingCount; i++) if (gHuntingNodes[i][cnCooldownSec] > 0) gHuntingNodes[i][cnCooldownSec]--;
}
