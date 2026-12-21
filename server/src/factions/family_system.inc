#if defined _SRC_FACTIONS_FAMILY_SYSTEM_INC
    #endinput
#endif
#define _SRC_FACTIONS_FAMILY_SYSTEM_INC

// Sistem Multi-Gang / Families Dinamis + Pencucian RedMoney (Fase 2C — Kota Impian Roleplay)
// - Namespace VW markas terisolasi: int_vw = 4000 + family_id (4001..4999)
// - Garasi Gang terintegrasi Garage CEF (parked_garage_id = 20000 + family_garages.id)
// - Brankas Gang terintegrasi `storages` (owner_type = 'family', owner_id = family_id)
// - 0 objek melayang/keypad/kerucut (19605/19606); interaksi langsung via ox_target raycast & /masuk|/keluar
// - 0 mysql_query, 0 %s SQL, 0 gettime(), 0 SendClientMessage, 100% mutasi uang lewat Econ_*

#define FAMILY_MAX_COUNT            32
#define FAMILY_MAX_GARAGES          48
#define FAMILY_VW_OFFSET            4000
#define FAMILY_MIN_RANK             1
#define FAMILY_OFFICER_RANK         4
#define FAMILY_MAX_RANK             6

// Titik Cuci Uang Kotor (tersembunyi dari peta publik — 0 map icon, 0 marker mencolok)
#define REDMONEY_WASH_X             -1499.9821
#define REDMONEY_WASH_Y             1960.0963
#define REDMONEY_WASH_Z             49.0234
#define REDMONEY_WASH_RATE_PCT      85
#define REDMONEY_WASH_DURATION_MS   10000

enum E_FAMILY_DEF
{
    bool:fmActive,
    fmId,
    fmName[51],
    fmTag[17],
    fmType,
    fmLeaderCharId,
    fmColorHex[17],
    fmVaultMoney,
    fmRedMoney,
    Float:fmExtX,
    Float:fmExtY,
    Float:fmExtZ,
    Float:fmExtA,
    fmExtInt,
    fmExtVw,
    Float:fmIntX,
    Float:fmIntY,
    Float:fmIntZ,
    Float:fmIntA,
    fmIntInt,
    fmIntVw,
    Float:fmBrankasX,
    Float:fmBrankasY,
    Float:fmBrankasZ,
    fmStorageId,
    STREAMER_TAG_3D_TEXT_LABEL:fmExtLbl,
    STREAMER_TAG_3D_TEXT_LABEL:fmIntLbl,
    STREAMER_TAG_3D_TEXT_LABEL:fmBrankasLbl
};

enum E_FAMILY_GARAGE
{
    bool:fgActive,
    fgId,
    fgFamilyId,
    fgLabel[49],
    Float:fgPosX,
    Float:fgPosY,
    Float:fgPosZ,
    Float:fgSpawnX,
    Float:fgSpawnY,
    Float:fgSpawnZ,
    Float:fgSpawnA,
    fgInterior,
    fgVw,
    STREAMER_TAG_3D_TEXT_LABEL:fgLbl
};

enum E_FAMILY_PLAYER
{
    fmpSessionSeq,
    bool:fmpTxBusy,
    fmpPendFamId,
    fmpPendAmount,
    bool:fmpWashActive,
    fmpWashAmount,
    fmpWashTimer
};

new gFamilies[FAMILY_MAX_COUNT][E_FAMILY_DEF];
new gFamilyGarages[FAMILY_MAX_GARAGES][E_FAMILY_GARAGE];
new gFamilyPlayer[MAX_PLAYERS][E_FAMILY_PLAYER];

// Forward callbacks
forward Family_OnCharLoaded(playerid);
forward Family_TryDoorInteractPublic(playerid);
forward Family_OnEconDbErrorRecovery();
forward bool:Family_IsNearOwnBrankas(playerid, familyId);
forward FamilyGarage_LocateForPlayer(playerid, fgDbId);
forward OnFamiliesLoaded();
forward OnFamilyGaragesLoaded();
forward OnFamilyMemberLoaded(playerid, seq, charId);
forward OnFamilyCreatedDb(playerid, seq, famType, const tag[], const famName[], Float:ex, Float:ey, Float:ez, Float:ea, eInt, eVw);
forward OnFamilyGarageInserted(playerid, seq, famId, const label[], Float:px, Float:py, Float:pz, Float:sa, pInt, pVw);
forward OnFamilyStateMembersLoaded(playerid, seq, famId);
forward OnFamilyVaultDepositCashDone(charId, playerid, ok, famId);
forward OnFamilyVaultWithdrawDbChecked(playerid, seq, famId, amount);
forward OnFamilyVaultWithdrawCashDone(charId, playerid, ok, famId);
forward OnFamilyRedDepositDone(charId, playerid, ok, famId);
forward OnFamilyRedWithdrawDbChecked(playerid, seq, famId, amount);
forward OnFamilyRedWithdrawDone(charId, playerid, ok, famId);
forward OnRedMoneyWashTimer(playerid, seq);
forward OnFamilyRedWashItemConsumed(charId, playerid, ok, amount);
forward OnRedMoneyWashEconDone(charId, playerid, ok, amount);
forward OnAdminRedMoneySetDone(charId, playerid, ok, delta);

static stock Family_DestroyLabel(&STREAMER_TAG_3D_TEXT_LABEL:id)
{
    if (id != STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID)
    {
        DestroyDynamic3DTextLabel(id);
        id = STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID;
    }
}

stock Family_GetTypeName(famType, dest[], len)
{
    switch (famType)
    {
        case 1: format(dest, len, "Gangster");
        case 2: format(dest, len, "Mafia");
        case 3: format(dest, len, "Motorcycle Club");
        case 4: format(dest, len, "Cartel");
        default: format(dest, len, "Organisasi");
    }
}

stock Family_GetRankName(rank, dest[], len)
{
    switch (rank)
    {
        case 1: format(dest, len, "Relasi");
        case 2: format(dest, len, "Anggota");
        case 3: format(dest, len, "Eksekutor");
        case 4: format(dest, len, "Kapten");
        case 5: format(dest, len, "Wakil Ketua");
        case 6: format(dest, len, "Ketua");
        default: format(dest, len, "Warga");
    }
}

static stock Family_GetInteriorPreset(presetId, &Float:ix, &Float:iy, &Float:iz, &Float:ia, &iInt, &Float:bx, &Float:by, &Float:bz)
{
    switch (presetId)
    {
        case 2:
        {
            // Mafia Penthouse (Int 5 — aman & berinterior penuh)
            ix = 226.7700; iy = 1114.2900; iz = 1080.9922; ia = 270.0; iInt = 5;
            bx = 233.6000; by = 1114.2500; bz = 1080.9922;
        }
        case 3:
        {
            // MC / Cartel Safe House (Int 7 — luas & solid)
            ix = 225.6300; iy = 1022.4800; iz = 1084.0177; ia = 0.0; iInt = 7;
            bx = 225.6000; by = 1029.8000; bz = 1084.0177;
        }
        default:
        {
            // Gangster Clubhouse (Int 10 — klasik aman)
            ix = 2269.8800; iy = -1210.3200; iz = 1047.5625; ia = 90.0; iInt = 10;
            bx = 2261.2000; by = -1210.3000; bz = 1047.5625;
        }
    }
}

stock Family_FindSlotById(famId)
{
    if (famId <= 0) return -1;
    for (new i = 0; i < FAMILY_MAX_COUNT; i++)
    {
        if (gFamilies[i][fmActive] && gFamilies[i][fmId] == famId) return i;
    }
    return -1;
}

static stock Family_FindFreeSlot()
{
    for (new i = 0; i < FAMILY_MAX_COUNT; i++)
    {
        if (!gFamilies[i][fmActive]) return i;
    }
    return -1;
}

stock Family_FindGarageSlotById(garageDbId)
{
    if (garageDbId <= 0) return -1;
    for (new i = 0; i < FAMILY_MAX_GARAGES; i++)
    {
        if (gFamilyGarages[i][fgActive] && gFamilyGarages[i][fgId] == garageDbId) return i;
    }
    return -1;
}

static stock Family_FindFreeGarageSlot()
{
    for (new i = 0; i < FAMILY_MAX_GARAGES; i++)
    {
        if (!gFamilyGarages[i][fgActive]) return i;
    }
    return -1;
}

stock Family_InitHandles()
{
    for (new i = 0; i < FAMILY_MAX_COUNT; i++)
    {
        gFamilies[i][fmActive] = false;
        gFamilies[i][fmId] = 0;
        gFamilies[i][fmExtLbl] = STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID;
        gFamilies[i][fmIntLbl] = STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID;
        gFamilies[i][fmBrankasLbl] = STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID;
    }
    for (new g = 0; g < FAMILY_MAX_GARAGES; g++)
    {
        gFamilyGarages[g][fgActive] = false;
        gFamilyGarages[g][fgId] = 0;
        gFamilyGarages[g][fgLbl] = STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID;
    }
    for (new p = 0; p < MAX_PLAYERS; p++)
    {
        gFamilyPlayer[p][fmpWashTimer] = -1;
        Family_ResetPlayer(p);
    }
}

stock Family_ResetPlayer(playerid)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS) return;
    if (gFamilyPlayer[playerid][fmpWashTimer] != -1)
    {
        KillTimer(gFamilyPlayer[playerid][fmpWashTimer]);
        gFamilyPlayer[playerid][fmpWashTimer] = -1;
    }
    gFamilyPlayer[playerid][fmpSessionSeq]++;
    gFamilyPlayer[playerid][fmpTxBusy] = false;
    gFamilyPlayer[playerid][fmpPendFamId] = 0;
    gFamilyPlayer[playerid][fmpPendAmount] = 0;
    gFamilyPlayer[playerid][fmpWashActive] = false;
    gFamilyPlayer[playerid][fmpWashAmount] = 0;
}

stock Family_RefreshLabels(slot)
{
    if (slot < 0 || slot >= FAMILY_MAX_COUNT || !gFamilies[slot][fmActive]) return;
    Family_DestroyLabel(gFamilies[slot][fmExtLbl]);
    Family_DestroyLabel(gFamilies[slot][fmIntLbl]);
    Family_DestroyLabel(gFamilies[slot][fmBrankasLbl]);

    new typeName[24], lbl[160];
    Family_GetTypeName(gFamilies[slot][fmType], typeName, sizeof(typeName));
    if (gFamilies[slot][fmExtX] != 0.0 || gFamilies[slot][fmExtY] != 0.0)
    {
        format(lbl, sizeof(lbl), "{F5C842}[MARKAS %s · #%d]\n{FFFFFF}%s (%s)\n{CBD5E1}Bidik Pintu / /masuk",
            gFamilies[slot][fmTag], gFamilies[slot][fmId], gFamilies[slot][fmName], typeName);
        gFamilies[slot][fmExtLbl] = CreateDynamic3DTextLabel(
            lbl, 0xFFFFFFFF, gFamilies[slot][fmExtX], gFamilies[slot][fmExtY], gFamilies[slot][fmExtZ] + 0.55, 11.0,
            INVALID_PLAYER_ID, INVALID_VEHICLE_ID, 1, gFamilies[slot][fmExtVw], gFamilies[slot][fmExtInt]);
    }
    if (gFamilies[slot][fmIntX] != 0.0 || gFamilies[slot][fmIntY] != 0.0)
    {
        format(lbl, sizeof(lbl), "{38BDF8}[PINTU KELUAR MARKAS]\n{FFFFFF}%s\n{CBD5E1}Bidik Pintu / /keluar",
            gFamilies[slot][fmName]);
        gFamilies[slot][fmIntLbl] = CreateDynamic3DTextLabel(
            lbl, 0xFFFFFFFF, gFamilies[slot][fmIntX], gFamilies[slot][fmIntY], gFamilies[slot][fmIntZ] + 0.55, 9.0,
            INVALID_PLAYER_ID, INVALID_VEHICLE_ID, 1, gFamilies[slot][fmIntVw], gFamilies[slot][fmIntInt]);
    }
    if (gFamilies[slot][fmBrankasX] != 0.0 || gFamilies[slot][fmBrankasY] != 0.0)
    {
        format(lbl, sizeof(lbl), "{F5C842}[BRANKAS %s]\n{FFFFFF}Penyimpanan & Kas Gang\n{CBD5E1}Bidik Brankas (ALT + RMB)",
            gFamilies[slot][fmTag]);
        gFamilies[slot][fmBrankasLbl] = CreateDynamic3DTextLabel(
            lbl, 0xFFFFFFFF, gFamilies[slot][fmBrankasX], gFamilies[slot][fmBrankasY], gFamilies[slot][fmBrankasZ] + 0.45, 8.0,
            INVALID_PLAYER_ID, INVALID_VEHICLE_ID, 1, gFamilies[slot][fmIntVw], gFamilies[slot][fmIntInt]);
    }
}

stock Family_RefreshGarageLabel(gSlot)
{
    if (gSlot < 0 || gSlot >= FAMILY_MAX_GARAGES || !gFamilyGarages[gSlot][fgActive]) return;
    Family_DestroyLabel(gFamilyGarages[gSlot][fgLbl]);
    new famSlot = Family_FindSlotById(gFamilyGarages[gSlot][fgFamilyId]);
    new tag[17] = "GANG";
    if (famSlot != -1) format(tag, sizeof(tag), "%s", gFamilies[famSlot][fmTag]);

    new lbl[144];
    format(lbl, sizeof(lbl), "{38BDF8}[GARASI %s · #%d]\n{FFFFFF}%s\n{CBD5E1}Bidik / /garasi",
        tag, gFamilyGarages[gSlot][fgId], gFamilyGarages[gSlot][fgLabel]);
    gFamilyGarages[gSlot][fgLbl] = CreateDynamic3DTextLabel(
        lbl, 0xFFFFFFFF, gFamilyGarages[gSlot][fgPosX], gFamilyGarages[gSlot][fgPosY], gFamilyGarages[gSlot][fgPosZ] + 0.5, 12.0,
        INVALID_PLAYER_ID, INVALID_VEHICLE_ID, 1, gFamilyGarages[gSlot][fgVw], gFamilyGarages[gSlot][fgInterior]);
}

stock Family_DestroyAll()
{
    for (new i = 0; i < FAMILY_MAX_COUNT; i++)
    {
        Family_DestroyLabel(gFamilies[i][fmExtLbl]);
        Family_DestroyLabel(gFamilies[i][fmIntLbl]);
        Family_DestroyLabel(gFamilies[i][fmBrankasLbl]);
        gFamilies[i][fmActive] = false;
    }
    for (new g = 0; g < FAMILY_MAX_GARAGES; g++)
    {
        Family_DestroyLabel(gFamilyGarages[g][fgLbl]);
        gFamilyGarages[g][fgActive] = false;
    }
}

stock Family_LoadAllFromDb()
{
    if (!Db_IsConnected()) return;
    mysql_tquery(gDbHandle,
        "SELECT id, name, short_tag, family_type, IFNULL(leader_char_id, 0) AS leader_cid, color_hex, " \
        "vault_money, red_money, ext_x, ext_y, ext_z, ext_a, ext_interior, ext_vw, " \
        "int_x, int_y, int_z, int_a, int_interior, int_vw, brankas_x, brankas_y, brankas_z, IFNULL(storage_id, 0) AS sid " \
        "FROM families WHERE active = 1 ORDER BY id ASC LIMIT 32",
        "OnFamiliesLoaded", "");
    mysql_tquery(gDbHandle,
        "SELECT id, family_id, label, pos_x, pos_y, pos_z, spawn_x, spawn_y, spawn_z, spawn_a, interior, virtual_world " \
        "FROM family_garages WHERE active = 1 ORDER BY id ASC LIMIT 48",
        "OnFamilyGaragesLoaded", "");
}

public OnFamiliesLoaded()
{
    new rows = cache_num_rows(), loaded = 0;
    for (new r = 0; r < rows && loaded < FAMILY_MAX_COUNT; r++)
    {
        new s = loaded;
        gFamilies[s][fmActive] = true;
        cache_get_value_name_int(r, "id", gFamilies[s][fmId]);
        cache_get_value_name(r, "name", gFamilies[s][fmName], 51);
        cache_get_value_name(r, "short_tag", gFamilies[s][fmTag], 17);
        cache_get_value_name_int(r, "family_type", gFamilies[s][fmType]);
        cache_get_value_name_int(r, "leader_cid", gFamilies[s][fmLeaderCharId]);
        cache_get_value_name(r, "color_hex", gFamilies[s][fmColorHex], 17);
        cache_get_value_name_int(r, "vault_money", gFamilies[s][fmVaultMoney]);
        cache_get_value_name_int(r, "red_money", gFamilies[s][fmRedMoney]);
        cache_get_value_name_float(r, "ext_x", gFamilies[s][fmExtX]);
        cache_get_value_name_float(r, "ext_y", gFamilies[s][fmExtY]);
        cache_get_value_name_float(r, "ext_z", gFamilies[s][fmExtZ]);
        cache_get_value_name_float(r, "ext_a", gFamilies[s][fmExtA]);
        cache_get_value_name_int(r, "ext_interior", gFamilies[s][fmExtInt]);
        cache_get_value_name_int(r, "ext_vw", gFamilies[s][fmExtVw]);
        cache_get_value_name_float(r, "int_x", gFamilies[s][fmIntX]);
        cache_get_value_name_float(r, "int_y", gFamilies[s][fmIntY]);
        cache_get_value_name_float(r, "int_z", gFamilies[s][fmIntZ]);
        cache_get_value_name_float(r, "int_a", gFamilies[s][fmIntA]);
        cache_get_value_name_int(r, "int_interior", gFamilies[s][fmIntInt]);
        cache_get_value_name_int(r, "int_vw", gFamilies[s][fmIntVw]);
        if (gFamilies[s][fmIntVw] < FAMILY_VW_OFFSET) gFamilies[s][fmIntVw] = FAMILY_VW_OFFSET + gFamilies[s][fmId];
        cache_get_value_name_float(r, "brankas_x", gFamilies[s][fmBrankasX]);
        cache_get_value_name_float(r, "brankas_y", gFamilies[s][fmBrankasY]);
        cache_get_value_name_float(r, "brankas_z", gFamilies[s][fmBrankasZ]);
        cache_get_value_name_int(r, "sid", gFamilies[s][fmStorageId]);
        Family_RefreshLabels(s);
        loaded++;
    }
    printf("[FAMILY] Memuat %d gang/families aktif dari MariaDB.", loaded);
    return 1;
}

public OnFamilyGaragesLoaded()
{
    new rows = cache_num_rows(), loaded = 0;
    for (new r = 0; r < rows && loaded < FAMILY_MAX_GARAGES; r++)
    {
        new s = loaded;
        gFamilyGarages[s][fgActive] = true;
        cache_get_value_name_int(r, "id", gFamilyGarages[s][fgId]);
        cache_get_value_name_int(r, "family_id", gFamilyGarages[s][fgFamilyId]);
        cache_get_value_name(r, "label", gFamilyGarages[s][fgLabel], 49);
        cache_get_value_name_float(r, "pos_x", gFamilyGarages[s][fgPosX]);
        cache_get_value_name_float(r, "pos_y", gFamilyGarages[s][fgPosY]);
        cache_get_value_name_float(r, "pos_z", gFamilyGarages[s][fgPosZ]);
        cache_get_value_name_float(r, "spawn_x", gFamilyGarages[s][fgSpawnX]);
        cache_get_value_name_float(r, "spawn_y", gFamilyGarages[s][fgSpawnY]);
        cache_get_value_name_float(r, "spawn_z", gFamilyGarages[s][fgSpawnZ]);
        cache_get_value_name_float(r, "spawn_a", gFamilyGarages[s][fgSpawnA]);
        cache_get_value_name_int(r, "interior", gFamilyGarages[s][fgInterior]);
        cache_get_value_name_int(r, "virtual_world", gFamilyGarages[s][fgVw]);
        Family_RefreshGarageLabel(s);
        loaded++;
    }
    printf("[FAMILY] Memuat %d garasi gang aktif dari MariaDB.", loaded);
    return 1;
}

public Family_OnCharLoaded(playerid)
{
    if (!IsPlayerConnected(playerid) || !gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pCharId] <= 0 || !Db_IsConnected())
    {
        return 0;
    }
    gPlayer[playerid][pFamilyId] = 0;
    gPlayer[playerid][pFamilyRank] = 0;
    new q[192];
    mysql_format(gDbHandle, q, sizeof(q),
        "SELECT fm.family_id, fm.rank_level FROM family_members fm JOIN families f ON f.id = fm.family_id " \
        "WHERE fm.char_id = %d AND f.active = 1 LIMIT 1",
        gPlayer[playerid][pCharId]);
    mysql_tquery(gDbHandle, q, "OnFamilyMemberLoaded", "iii", playerid, gFamilyPlayer[playerid][fmpSessionSeq], gPlayer[playerid][pCharId]);
    return 1;
}

public OnFamilyMemberLoaded(playerid, seq, charId)
{
    if (!IsPlayerConnected(playerid) || gFamilyPlayer[playerid][fmpSessionSeq] != seq || gPlayer[playerid][pCharId] != charId) return 1;
    if (cache_num_rows() > 0)
    {
        cache_get_value_name_int(0, "family_id", gPlayer[playerid][pFamilyId]);
        cache_get_value_name_int(0, "rank_level", gPlayer[playerid][pFamilyRank]);
    }
    return 1;
}

public Family_OnEconDbErrorRecovery()
{
    for (new idx = 0; idx < gConnectedCount; idx++)
    {
        new p = gConnectedPlayers[idx];
        if (IsPlayerConnected(p))
        {
            gFamilyPlayer[p][fmpTxBusy] = false;
            gFamilyPlayer[p][fmpPendFamId] = 0;
            gFamilyPlayer[p][fmpPendAmount] = 0;
        }
    }
    return 1;
}

stock Family_SetMember(targetid, famId, rank)
{
    if (!IsPlayerConnected(targetid) || !gPlayer[targetid][pLoggedIn] || gPlayer[targetid][pCharId] <= 0) return 0;
    if (famId <= 0)
    {
        gPlayer[targetid][pFamilyId] = 0;
        gPlayer[targetid][pFamilyRank] = 0;
        if (Db_IsConnected())
        {
            new q[160];
            mysql_format(gDbHandle, q, sizeof(q), "DELETE FROM family_members WHERE char_id = %d", gPlayer[targetid][pCharId]);
            mysql_tquery(gDbHandle, q);
        }
        return 1;
    }

    if (rank < FAMILY_MIN_RANK) rank = FAMILY_MIN_RANK;
    if (rank > FAMILY_MAX_RANK) rank = FAMILY_MAX_RANK;
    gPlayer[targetid][pFamilyId] = famId;
    gPlayer[targetid][pFamilyRank] = rank;

    if (Db_IsConnected())
    {
        new q[256];
        mysql_format(gDbHandle, q, sizeof(q),
            "INSERT INTO family_members (family_id, char_id, rank_level) VALUES (%d, %d, %d) " \
            "ON DUPLICATE KEY UPDATE family_id = VALUES(family_id), rank_level = VALUES(rank_level)",
            famId, gPlayer[targetid][pCharId], rank);
        mysql_tquery(gDbHandle, q);
        if (rank == FAMILY_MAX_RANK)
        {
            new slot = Family_FindSlotById(famId);
            if (slot != -1) gFamilies[slot][fmLeaderCharId] = gPlayer[targetid][pCharId];
            mysql_format(gDbHandle, q, sizeof(q), "UPDATE families SET leader_char_id = %d WHERE id = %d", gPlayer[targetid][pCharId], famId);
            mysql_tquery(gDbHandle, q);
        }
    }
    return 1;
}

// =========================================================================
// Interaksi Markas (Pintu Masuk/Keluar, Brankas, Garasi Gang, RedMoney Wash)
// =========================================================================
public bool:Family_IsNearOwnBrankas(playerid, familyId)
{
    if (gPlayer[playerid][pFamilyId] != familyId) return false;
    new slot = Family_FindSlotById(familyId);
    if (slot == -1) return false;
    if (GetPlayerInterior(playerid) != gFamilies[slot][fmIntInt] || GetPlayerVirtualWorld(playerid) != gFamilies[slot][fmIntVw]) return false;
    return IsPlayerInRangeOfPoint(playerid, 4.5, gFamilies[slot][fmBrankasX], gFamilies[slot][fmBrankasY], gFamilies[slot][fmBrankasZ]);
}

public FamilyGarage_LocateForPlayer(playerid, fgDbId)
{
    new slot = Family_FindGarageSlotById(fgDbId);
    if (slot == -1) return 0;
    Minimap_SetManualWaypoint(playerid, gFamilyGarages[slot][fgPosX], gFamilyGarages[slot][fgPosY], gFamilyGarages[slot][fgPosZ], 5.0);
    return 1;
}

stock bool:Family_TryEnterOrExit(playerid, famId = 0)
{
    if (!gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pKnockedDown] || IsPlayerInAnyVehicle(playerid)) return false;
    new pInt = GetPlayerInterior(playerid), pVw = GetPlayerVirtualWorld(playerid);
    for (new i = 0; i < FAMILY_MAX_COUNT; i++)
    {
        if (!gFamilies[i][fmActive]) continue;
        if (famId > 0 && gFamilies[i][fmId] != famId) continue;

        // Pintu Masuk Eksterior
        if (pInt == gFamilies[i][fmExtInt] && pVw == gFamilies[i][fmExtVw]
            && IsPlayerInRangeOfPoint(playerid, 3.0, gFamilies[i][fmExtX], gFamilies[i][fmExtY], gFamilies[i][fmExtZ]))
        {
            new bool:canEnter = (gPlayer[playerid][pFamilyId] == gFamilies[i][fmId]
                || (gPlayer[playerid][pFactionId] == FACTION_SAPD && gFactionPlayer[playerid][fpDuty])
                || Admin_GetLevel(playerid) >= 2);
            if (!canEnter)
            {
                Hud_Notify(playerid, "warning", "Markas Gang", "Pintu markas terkunci. Hanya anggota gang atau petugas SAPD (penggerebekan) yang dapat masuk.", 4200);
                return true;
            }
            SetPlayerInterior(playerid, gFamilies[i][fmIntInt]);
            SetPlayerVirtualWorld(playerid, gFamilies[i][fmIntVw]);
            SetPlayerPos(playerid, gFamilies[i][fmIntX], gFamilies[i][fmIntY], gFamilies[i][fmIntZ]);
            SetPlayerFacingAngle(playerid, gFamilies[i][fmIntA]);
            SetCameraBehindPlayer(playerid);
            new msg[128];
            format(msg, sizeof(msg), "Memasuki Markas %s [%s].", gFamilies[i][fmName], gFamilies[i][fmTag]);
            Hud_SendToast(playerid, "info", "Markas Gang", msg, 3200);
            return true;
        }

        // Pintu Keluar Interior
        if (pInt == gFamilies[i][fmIntInt] && pVw == gFamilies[i][fmIntVw]
            && IsPlayerInRangeOfPoint(playerid, 3.0, gFamilies[i][fmIntX], gFamilies[i][fmIntY], gFamilies[i][fmIntZ]))
        {
            SetPlayerInterior(playerid, gFamilies[i][fmExtInt]);
            SetPlayerVirtualWorld(playerid, gFamilies[i][fmExtVw]);
            SetPlayerPos(playerid, gFamilies[i][fmExtX], gFamilies[i][fmExtY], gFamilies[i][fmExtZ]);
            SetPlayerFacingAngle(playerid, gFamilies[i][fmExtA]);
            SetCameraBehindPlayer(playerid);
            Hud_SendToast(playerid, "info", "Markas Gang", "Anda keluar dari Markas Gang.", 2600);
            return true;
        }
    }
    return false;
}

public Family_TryDoorInteractPublic(playerid)
{
    return Family_TryEnterOrExit(playerid) ? 1 : 0;
}

stock bool:Family_OpenVaultForPlayer(playerid, famId = 0)
{
    new targetFam = (famId > 0) ? famId : gPlayer[playerid][pFamilyId];
    if (targetFam <= 0 || gPlayer[playerid][pFamilyId] != targetFam)
    {
        Hud_Notify(playerid, "error", "Brankas Gang", "Anda bukan anggota gang pemilik brankas ini.", 3800);
        return false;
    }
    new slot = Family_FindSlotById(targetFam);
    if (slot == -1) return false;
    if (!Family_IsNearOwnBrankas(playerid, targetFam))
    {
        Hud_Notify(playerid, "warning", "Brankas Gang", "Dekati brankas di dalam markas gang Anda terlebih dahulu.", 3800);
        return false;
    }
    new label[49];
    format(label, sizeof(label), "Brankas %s", gFamilies[slot][fmTag]);
    Storage_OpenFamilyVault(playerid, targetFam, label);
    return true;
}

stock bool:Family_OpenGarageForPlayer(playerid, garageDbId = 0)
{
    new pInt = GetPlayerInterior(playerid), pVw = GetPlayerVirtualWorld(playerid);
    for (new i = 0; i < FAMILY_MAX_GARAGES; i++)
    {
        if (!gFamilyGarages[i][fgActive]) continue;
        if (garageDbId > 0 && gFamilyGarages[i][fgId] != garageDbId) continue;
        if (gFamilyGarages[i][fgInterior] != pInt || gFamilyGarages[i][fgVw] != pVw) continue;
        if (!IsPlayerInRangeOfPoint(playerid, 6.0, gFamilyGarages[i][fgPosX], gFamilyGarages[i][fgPosY], gFamilyGarages[i][fgPosZ])) continue;

        if (gPlayer[playerid][pFamilyId] != gFamilyGarages[i][fgFamilyId] && Admin_GetLevel(playerid) < 3)
        {
            Hud_Notify(playerid, "error", "Garasi Gang", "Garasi ini khusus untuk anggota gang pemilik markas.", 3800);
            return true;
        }
        VehCef_OpenFamilyGarage(
            playerid, gFamilyGarages[i][fgId], gFamilyGarages[i][fgLabel], 5,
            gFamilyGarages[i][fgPosX], gFamilyGarages[i][fgPosY], gFamilyGarages[i][fgPosZ],
            gFamilyGarages[i][fgSpawnX], gFamilyGarages[i][fgSpawnY], gFamilyGarages[i][fgSpawnZ], gFamilyGarages[i][fgSpawnA],
            gFamilyGarages[i][fgInterior], gFamilyGarages[i][fgVw]
        );
        return true;
    }
    return false;
}

// Raycast surface matching langsung untuk ox_target (0 objek melayang)
// outKind: 1=Pintu Masuk HQ, 2=Pintu Keluar HQ, 3=Brankas Gang, 4=Garasi Gang, 5=Titik Cuci RedMoney
stock bool:Family_MatchSurfaceHit(playerid, Float:hx, Float:hy, Float:hz, &outId, &outKind)
{
    outId = 0;
    outKind = 0;
    new pInt = GetPlayerInterior(playerid), pVw = GetPlayerVirtualWorld(playerid);

    // 1. Titik Cuci Uang Kotor (tersembunyi di dunia utama)
    if (pInt == 0 && pVw == 0
        && VectorSize(hx - REDMONEY_WASH_X, hy - REDMONEY_WASH_Y, hz - REDMONEY_WASH_Z) <= 3.2
        && IsPlayerInRangeOfPoint(playerid, 4.5, REDMONEY_WASH_X, REDMONEY_WASH_Y, REDMONEY_WASH_Z))
    {
        outId = 1;
        outKind = 5;
        return true;
    }

    // 2. Markas Gang (Pintu Masuk, Pintu Keluar, Brankas)
    for (new i = 0; i < FAMILY_MAX_COUNT; i++)
    {
        if (!gFamilies[i][fmActive]) continue;
        if (pInt == gFamilies[i][fmExtInt] && pVw == gFamilies[i][fmExtVw]
            && VectorSize(hx - gFamilies[i][fmExtX], hy - gFamilies[i][fmExtY], hz - gFamilies[i][fmExtZ]) <= 3.0
            && IsPlayerInRangeOfPoint(playerid, 4.5, gFamilies[i][fmExtX], gFamilies[i][fmExtY], gFamilies[i][fmExtZ]))
        {
            outId = gFamilies[i][fmId];
            outKind = 1;
            return true;
        }
        if (pInt == gFamilies[i][fmIntInt] && pVw == gFamilies[i][fmIntVw])
        {
            if (VectorSize(hx - gFamilies[i][fmIntX], hy - gFamilies[i][fmIntY], hz - gFamilies[i][fmIntZ]) <= 3.0
                && IsPlayerInRangeOfPoint(playerid, 4.5, gFamilies[i][fmIntX], gFamilies[i][fmIntY], gFamilies[i][fmIntZ]))
            {
                outId = gFamilies[i][fmId];
                outKind = 2;
                return true;
            }
            if (VectorSize(hx - gFamilies[i][fmBrankasX], hy - gFamilies[i][fmBrankasY], hz - gFamilies[i][fmBrankasZ]) <= 3.0
                && IsPlayerInRangeOfPoint(playerid, 4.5, gFamilies[i][fmBrankasX], gFamilies[i][fmBrankasY], gFamilies[i][fmBrankasZ]))
            {
                outId = gFamilies[i][fmId];
                outKind = 3;
                return true;
            }
        }
    }

    // 3. Garasi Gang
    for (new g = 0; g < FAMILY_MAX_GARAGES; g++)
    {
        if (!gFamilyGarages[g][fgActive]) continue;
        if (pInt != gFamilyGarages[g][fgInterior] || pVw != gFamilyGarages[g][fgVw]) continue;
        if (VectorSize(hx - gFamilyGarages[g][fgPosX], hy - gFamilyGarages[g][fgPosY], hz - gFamilyGarages[g][fgPosZ]) <= 3.5
            && IsPlayerInRangeOfPoint(playerid, 5.5, gFamilyGarages[g][fgPosX], gFamilyGarages[g][fgPosY], gFamilyGarages[g][fgPosZ]))
        {
            outId = gFamilyGarages[g][fgId];
            outKind = 4;
            return true;
        }
    }
    return false;
}

// =========================================================================
// Pencucian Uang Kotor (RedMoney -> Cash 85%, 10 detik Progress Bar Universal)
// =========================================================================
stock bool:Family_StartRedMoneyWash(playerid, amount)
{
    if (!gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pKnockedDown] || IsPlayerInAnyVehicle(playerid))
    {
        Hud_Notify(playerid, "error", "Pencucian Uang", "Tidak dapat mencuci uang saat pingsan atau di dalam kendaraan.", 3800);
        return false;
    }
    if (GetPlayerInterior(playerid) != 0 || GetPlayerVirtualWorld(playerid) != 0
        || !IsPlayerInRangeOfPoint(playerid, 4.5, REDMONEY_WASH_X, REDMONEY_WASH_Y, REDMONEY_WASH_Z))
    {
        Hud_Notify(playerid, "warning", "Pencucian Uang", "Anda tidak berada di lokasi pencucian uang kotor.", 3800);
        return false;
    }
    if (gFamilyPlayer[playerid][fmpWashActive] || gFamilyPlayer[playerid][fmpTxBusy] || gPlayer[playerid][pProgressActive] || Inv_IsTxBusy(playerid))
    {
        Hud_Notify(playerid, "warning", "Pencucian Uang", "Tunggu proses sebelumnya selesai terlebih dahulu.", 3500);
        return false;
    }
    new bestSlot = Inv_FindSlotWithItem(playerid, INV_ITEM_RED_MONEY, 1);
    if (bestSlot == -1)
    {
        Hud_Notify(playerid, "error", "Pencucian Uang", "Anda tidak membawa item Uang Kotor (RedMoney) di dalam /tas.", 4000);
        return false;
    }
    if (amount <= 0) amount = gPlayerInv[playerid][bestSlot][invQty];
    if (amount < 100)
    {
        Hud_Notify(playerid, "error", "Pencucian Uang", "Minimal pencucian uang kotor adalah 100 lembar ($100) Uang Kotor.", 3800);
        return false;
    }
    if (Inv_FindSlotWithItem(playerid, INV_ITEM_RED_MONEY, amount) == -1)
    {
        Hud_Notify(playerid, "error", "Pencucian Uang", "Jumlah Uang Kotor di 1 slot /tas tidak cukup (gabungkan tumpukan di /tas terlebih dahulu).", 4500);
        return false;
    }

    gFamilyPlayer[playerid][fmpWashActive] = true;
    gFamilyPlayer[playerid][fmpWashAmount] = amount;
    ApplyAnimation(playerid, "BD_FIRE", "wash_up", 4.1, true, false, false, false, 0, SYNC_ALL);
    Hud_StartProgress(playerid, "Mencuci Uang Kotor (Rate 85%)", REDMONEY_WASH_DURATION_MS, false);
    gFamilyPlayer[playerid][fmpWashTimer] = SetTimerEx("OnRedMoneyWashTimer", REDMONEY_WASH_DURATION_MS, false,
        "ii", playerid, gFamilyPlayer[playerid][fmpSessionSeq]);
    return true;
}

public OnRedMoneyWashTimer(playerid, seq)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS) return 1;
    gFamilyPlayer[playerid][fmpWashTimer] = -1;
    if (!IsPlayerConnected(playerid) || gFamilyPlayer[playerid][fmpSessionSeq] != seq || !gFamilyPlayer[playerid][fmpWashActive])
    {
        return 1;
    }

    new amount = gFamilyPlayer[playerid][fmpWashAmount];
    gFamilyPlayer[playerid][fmpWashActive] = false;
    gFamilyPlayer[playerid][fmpWashAmount] = 0;
    ClearAnimations(playerid);
    Hud_StopProgress(playerid, false);

    if (gPlayer[playerid][pKnockedDown] || IsPlayerInAnyVehicle(playerid)
        || !IsPlayerInRangeOfPoint(playerid, 5.0, REDMONEY_WASH_X, REDMONEY_WASH_Y, REDMONEY_WASH_Z))
    {
        Hud_Notify(playerid, "warning", "Pencucian Uang", "Proses dibatalkan karena Anda menjauh dari lokasi.", 3800);
        return 1;
    }
    new slot = Inv_FindSlotWithItem(playerid, INV_ITEM_RED_MONEY, amount);
    if (slot == -1)
    {
        Hud_Notify(playerid, "error", "Pencucian Uang", "Item Uang Kotor (RedMoney) di /tas berubah dan tidak mencukupi.", 3800);
        return 1;
    }

    gFamilyPlayer[playerid][fmpTxBusy] = true;
    if (!Inv_JobConsumeItem(playerid, slot, INV_ITEM_RED_MONEY, amount, "Pencucian Uang Kotor", "OnFamilyRedWashItemConsumed", amount))
    {
        gFamilyPlayer[playerid][fmpTxBusy] = false;
        Hud_Notify(playerid, "error", "Pencucian Uang", "Gagal memotong item Uang Kotor dari /tas. Coba lagi.", 3800);
    }
    return 1;
}

public OnFamilyRedWashItemConsumed(charId, playerid, ok, amount)
{
    #pragma unused charId
    if (playerid == INVALID_PLAYER_ID || !IsPlayerConnected(playerid)) return 1;
    if (!ok || amount <= 0)
    {
        gFamilyPlayer[playerid][fmpTxBusy] = false;
        Hud_Notify(playerid, "error", "Pencucian Uang", "Gagal memverifikasi item Uang Kotor di tas Anda.", 4200);
        return 1;
    }
    new cleanPayout = (amount * REDMONEY_WASH_RATE_PCT) / 100;
    if (cleanPayout < 1) cleanPayout = 1;
    if (!Econ_Credit(playerid, ECON_WALLET_CASH, cleanPayout, "redmoney_wash", "Pencucian Uang", "Hasil cuci Uang Kotor (85%)", "OnRedMoneyWashEconDone", amount))
    {
        gFamilyPlayer[playerid][fmpTxBusy] = false;
        Hud_Notify(playerid, "error", "Pencucian Uang", "Gagal mengkredit hasil cuci uang ke dompet tunai.", 4200);
    }
    return 1;
}

public OnRedMoneyWashEconDone(charId, playerid, ok, amount)
{
    #pragma unused charId
    if (playerid == INVALID_PLAYER_ID || !IsPlayerConnected(playerid)) return 1;
    gFamilyPlayer[playerid][fmpTxBusy] = false;
    if (!ok)
    {
        Hud_Notify(playerid, "error", "Pencucian Uang", "Gagal memproses pencucian RedMoney di database.", 4200);
        return 1;
    }
    new cleanPayout = (amount * REDMONEY_WASH_RATE_PCT) / 100;
    new msg[144];
    format(msg, sizeof(msg), "Berhasil mencuci $%d RedMoney menjadi $%d uang tunai bersih (potongan 15%%).", amount, cleanPayout);
    Hud_Notify(playerid, "success", "Pencucian Uang", msg, 5200);
    if (gPlayer[playerid][pFactionUiOpen]) Family_SendUiState(playerid);
    return 1;
}

// =========================================================================
// Payload CEF & Aksi Panel Gang / Families (`faction:family_state`)
// =========================================================================
stock Family_SendUiState(playerid)
{
    if (!IsPlayerConnected(playerid) || !gPlayer[playerid][pLoggedIn] || !gPlayer[playerid][pFactionUiOpen]) return 0;
    new famId = gPlayer[playerid][pFamilyId];
    if (famId > 0 && Db_IsConnected())
    {
        new q[256];
        mysql_format(gDbHandle, q, sizeof(q),
            "SELECT fm.char_id, fm.rank_level, c.name FROM family_members fm JOIN characters c ON c.id = fm.char_id " \
            "WHERE fm.family_id = %d ORDER BY fm.rank_level DESC, c.name ASC LIMIT 16",
            famId);
        mysql_tquery(gDbHandle, q, "OnFamilyStateMembersLoaded", "iii", playerid, gFamilyPlayer[playerid][fmpSessionSeq], famId);
        return 1;
    }
    Family_EmitUiState(playerid, "[]");
    return 1;
}

public OnFamilyStateMembersLoaded(playerid, seq, famId)
{
    if (!IsPlayerConnected(playerid) || gFamilyPlayer[playerid][fmpSessionSeq] != seq || !gPlayer[playerid][pFactionUiOpen]) return 1;
    if (gPlayer[playerid][pFamilyId] != famId)
    {
        Family_EmitUiState(playerid, "[]");
        return 1;
    }

    static mJson[1280];
    mJson[0] = '\0';
    strcat(mJson, "[", sizeof(mJson));
    new rows = cache_num_rows();
    new bool:first = true;
    for (new r = 0; r < rows; r++)
    {
        new cid = 0, rk = 1, cname[MAX_PLAYER_NAME + 1], escName[48], rkName[24], row[160];
        cache_get_value_name_int(r, "char_id", cid);
        cache_get_value_name_int(r, "rank_level", rk);
        cache_get_value_name(r, "name", cname, sizeof(cname));
        for (new k = 0; cname[k] != '\0'; k++) if (cname[k] == '_') cname[k] = ' ';
        Admin_JsonEscape(cname, escName, sizeof(escName));
        Family_GetRankName(rk, rkName, sizeof(rkName));
        new onlinePid = Econ_FindOnlineByCharId(cid);
        format(row, sizeof(row), "%s{\"cid\":%d,\"pid\":%d,\"name\":\"%s\",\"rank\":%d,\"rankName\":\"%s\",\"online\":%s}",
            first ? "" : ",", cid, (onlinePid == INVALID_PLAYER_ID) ? -1 : onlinePid, escName, rk, rkName,
            (onlinePid != INVALID_PLAYER_ID) ? "true" : "false");
        if (strlen(mJson) + strlen(row) + 4 >= sizeof(mJson)) break;
        strcat(mJson, row, sizeof(mJson));
        first = false;
    }
    strcat(mJson, "]", sizeof(mJson));
    Family_EmitUiState(playerid, mJson);
    return 1;
}

static stock Family_EmitUiState(playerid, const membersJson[])
{
    new famId = gPlayer[playerid][pFamilyId];
    new slot = Family_FindSlotById(famId);

    // Daftar ringkas seluruh gang aktif (untuk /families)
    static dirJson[1024];
    dirJson[0] = '\0';
    strcat(dirJson, "[", sizeof(dirJson));
    new bool:firstD = true, shownD = 0;
    for (new i = 0; i < FAMILY_MAX_COUNT && shownD < 12; i++)
    {
        if (!gFamilies[i][fmActive]) continue;
        new escN[64], escT[24], typeN[24], row[144];
        Admin_JsonEscape(gFamilies[i][fmName], escN, sizeof(escN));
        Admin_JsonEscape(gFamilies[i][fmTag], escT, sizeof(escT));
        Family_GetTypeName(gFamilies[i][fmType], typeN, sizeof(typeN));
        new onCnt = 0;
        for (new c = 0; c < gConnectedCount; c++)
        {
            new p = gConnectedPlayers[c];
            if (IsPlayerConnected(p) && gPlayer[p][pLoggedIn] && gPlayer[p][pFamilyId] == gFamilies[i][fmId]) onCnt++;
        }
        format(row, sizeof(row), "%s{\"id\":%d,\"name\":\"%s\",\"tag\":\"%s\",\"type\":\"%s\",\"online\":%d}",
            firstD ? "" : ",", gFamilies[i][fmId], escN, escT, typeN, onCnt);
        if (strlen(dirJson) + strlen(row) + 4 >= sizeof(dirJson)) break;
        strcat(dirJson, row, sizeof(dirJson));
        firstD = false;
        shownD++;
    }
    strcat(dirJson, "]", sizeof(dirJson));

    new myBagRed = Inv_CountItem(playerid, INV_ITEM_RED_MONEY);
    static payload[3200];
    if (slot == -1)
    {
        format(payload, sizeof(payload),
            "{\"inFamily\":false,\"myRedMoney\":%d,\"myCash\":%d,\"myFamily\":null,\"members\":[],\"directory\":%s}",
            myBagRed, gPlayer[playerid][pCash], dirJson);
    }
    else
    {
        new escFN[64], escFT[24], escCol[24], typeN[24], rkN[24];
        Admin_JsonEscape(gFamilies[slot][fmName], escFN, sizeof(escFN));
        Admin_JsonEscape(gFamilies[slot][fmTag], escFT, sizeof(escFT));
        Admin_JsonEscape(gFamilies[slot][fmColorHex], escCol, sizeof(escCol));
        Family_GetTypeName(gFamilies[slot][fmType], typeN, sizeof(typeN));
        Family_GetRankName(gPlayer[playerid][pFamilyRank], rkN, sizeof(rkN));
        new gCnt = 0;
        for (new g = 0; g < FAMILY_MAX_GARAGES; g++)
        {
            if (gFamilyGarages[g][fgActive] && gFamilyGarages[g][fgFamilyId] == famId) gCnt++;
        }
        format(payload, sizeof(payload),
            "{\"inFamily\":true,\"myRedMoney\":%d,\"myCash\":%d," \
            "\"myFamily\":{\"id\":%d,\"name\":\"%s\",\"tag\":\"%s\",\"type\":\"%s\",\"color\":\"%s\"," \
            "\"rank\":%d,\"rankName\":\"%s\",\"isOfficer\":%s,\"vaultMoney\":%d,\"redMoney\":%d,\"garages\":%d,\"vw\":%d}," \
            "\"members\":%s,\"directory\":%s}",
            myBagRed, gPlayer[playerid][pCash],
            gFamilies[slot][fmId], escFN, escFT, typeN, escCol,
            gPlayer[playerid][pFamilyRank], rkN,
            (gPlayer[playerid][pFamilyRank] >= FAMILY_OFFICER_RANK) ? "true" : "false",
            gFamilies[slot][fmVaultMoney], gFamilies[slot][fmRedMoney], gCnt, gFamilies[slot][fmIntVw],
            membersJson, dirJson);
    }
    CEF_EmitEvent(playerid, BROWSER_ID_FACTION, "faction:family_state", CEF_STR(payload));
}

stock bool:Family_HandleCefAction(playerid, const actionStr[], targetParam, numParam, const textParam[])
{
    #pragma unused textParam
    if (!strcmp(actionStr, "fam_refresh", true))
    {
        Family_SendUiState(playerid);
        return true;
    }

    new famId = gPlayer[playerid][pFamilyId];
    new slot = Family_FindSlotById(famId);
    if (slot == -1)
    {
        Faction_SendUiFeedback(playerid, false, "Anda belum tergabung dalam gang/family mana pun.");
        return true;
    }

    if (!strcmp(actionStr, "fam_gps_hq", true))
    {
        Minimap_SetManualWaypoint(playerid, gFamilies[slot][fmExtX], gFamilies[slot][fmExtY], gFamilies[slot][fmExtZ], 5.0);
        Faction_SendUiFeedback(playerid, true, "GPS diarahkan ke Markas Gang Anda.");
        return true;
    }

    if (!strcmp(actionStr, "fam_open_brankas", true))
    {
        Family_OpenVaultForPlayer(playerid, famId);
        return true;
    }

    if (!strcmp(actionStr, "fam_leave", true))
    {
        Family_SetMember(playerid, 0, 0);
        Faction_SendUiFeedback(playerid, true, "Anda telah keluar dari gang.");
        Family_SendUiState(playerid);
        return true;
    }

    if (!strcmp(actionStr, "fam_vault_deposit", true))
    {
        if (numParam < 100 || numParam > 5000000)
        {
            Faction_SendUiFeedback(playerid, false, "Nominal setor kas bersih harus antara $100 - $5.000.000.");
            return true;
        }
        if (gFamilyPlayer[playerid][fmpTxBusy] || gPlayer[playerid][pCash] < numParam)
        {
            Faction_SendUiFeedback(playerid, false, "Uang tunai tidak cukup atau transaksi sebelumnya sedang berjalan.");
            return true;
        }
        gFamilyPlayer[playerid][fmpTxBusy] = true;
        gFamilyPlayer[playerid][fmpPendFamId] = famId;
        gFamilyPlayer[playerid][fmpPendAmount] = numParam;
        if (!Econ_Charge(playerid, ECON_WALLET_CASH, numParam, "fam_vault_in", gFamilies[slot][fmName], "Setor Kas Gang", "OnFamilyVaultDepositCashDone", famId))
        {
            gFamilyPlayer[playerid][fmpTxBusy] = false;
            Faction_SendUiFeedback(playerid, false, "Gagal memulai transaksi setor kas gang.");
        }
        return true;
    }

    if (!strcmp(actionStr, "fam_vault_withdraw", true))
    {
        if (gPlayer[playerid][pFamilyRank] < FAMILY_OFFICER_RANK)
        {
            Faction_SendUiFeedback(playerid, false, "Minimal Rank 4 (Kapten) untuk menarik kas gang.");
            return true;
        }
        if (numParam < 100 || numParam > 5000000 || gFamilies[slot][fmVaultMoney] < numParam || gFamilyPlayer[playerid][fmpTxBusy])
        {
            Faction_SendUiFeedback(playerid, false, "Saldo kas gang tidak mencukupi atau nominal tidak valid.");
            return true;
        }
        gFamilyPlayer[playerid][fmpTxBusy] = true;
        gFamilyPlayer[playerid][fmpPendFamId] = famId;
        gFamilyPlayer[playerid][fmpPendAmount] = numParam;
        new q[192];
        mysql_format(gDbHandle, q, sizeof(q),
            "UPDATE families SET vault_money = vault_money - %d WHERE id = %d AND vault_money >= %d",
            numParam, famId, numParam);
        mysql_tquery(gDbHandle, q, "OnFamilyVaultWithdrawDbChecked", "iiii",
            playerid, gFamilyPlayer[playerid][fmpSessionSeq], famId, numParam);
        return true;
    }

    if (!strcmp(actionStr, "fam_red_deposit", true) || !strcmp(actionStr, "fam_red_withdraw", true))
    {
        // Uang Kotor (RedMoney) berbentuk item fisik (#110) — arahkan langsung ke Brankas Item Gang
        Family_OpenVaultForPlayer(playerid, famId);
        return true;
    }

    // Manajemen Anggota (Officer Rank 4+)
    if (gPlayer[playerid][pFamilyRank] < FAMILY_OFFICER_RANK)
    {
        Faction_SendUiFeedback(playerid, false, "Minimal Rank 4 (Kapten) untuk mengelola anggota gang.");
        return true;
    }

    if (!strcmp(actionStr, "fam_invite", true))
    {
        if (targetParam < 0 || targetParam >= MAX_PLAYERS || !IsPlayerConnected(targetParam) || !gPlayer[targetParam][pLoggedIn] || targetParam == playerid)
        {
            Faction_SendUiFeedback(playerid, false, "ID pemain target tidak online.");
            return true;
        }
        if (gPlayer[targetParam][pFamilyId] > 0)
        {
            Faction_SendUiFeedback(playerid, false, "Pemain tersebut sudah tergabung di gang lain.");
            return true;
        }
        Family_SetMember(targetParam, famId, 1);
        new tName[MAX_PLAYER_NAME + 1], msg[144];
        Player_GetRpName(targetParam, tName, sizeof(tName));
        format(msg, sizeof(msg), "%s resmi bergabung ke %s (Rank 1).", tName, gFamilies[slot][fmName]);
        Faction_SendUiFeedback(playerid, true, msg);
        format(msg, sizeof(msg), "Anda diundang dan bergabung ke gang %s [%s]. Ketik /myfam untuk panel gang.", gFamilies[slot][fmName], gFamilies[slot][fmTag]);
        Hud_Notify(targetParam, "success", "Gang / Families", msg, 5000);
        Family_SendUiState(playerid);
        return true;
    }

    if (!strcmp(actionStr, "fam_kick", true) || !strcmp(actionStr, "fam_promote", true) || !strcmp(actionStr, "fam_demote", true))
    {
        new targetCharId = targetParam;
        if (targetCharId <= 0 || targetCharId == gPlayer[playerid][pCharId])
        {
            Faction_SendUiFeedback(playerid, false, "Target anggota tidak valid.");
            return true;
        }
        new onlineTarget = Econ_FindOnlineByCharId(targetCharId);
        if (!strcmp(actionStr, "fam_kick", true))
        {
            if (onlineTarget != INVALID_PLAYER_ID && gPlayer[onlineTarget][pFamilyRank] >= gPlayer[playerid][pFamilyRank])
            {
                Faction_SendUiFeedback(playerid, false, "Tidak dapat mengeluarkan anggota dengan pangkat setara atau lebih tinggi.");
                return true;
            }
            if (onlineTarget != INVALID_PLAYER_ID)
            {
                gPlayer[onlineTarget][pFamilyId] = 0;
                gPlayer[onlineTarget][pFamilyRank] = 0;
                Hud_Notify(onlineTarget, "warning", "Gang / Families", "Anda telah dikeluarkan dari keanggotaan gang.", 4500);
            }
            new q[192];
            mysql_format(gDbHandle, q, sizeof(q),
                "DELETE FROM family_members WHERE family_id = %d AND char_id = %d AND rank_level < %d",
                famId, targetCharId, gPlayer[playerid][pFamilyRank]);
            mysql_tquery(gDbHandle, q);
            Faction_SendUiFeedback(playerid, true, "Anggota dikeluarkan dari gang.");
            Family_SendUiState(playerid);
            return true;
        }

        new bool:isPromo = (!strcmp(actionStr, "fam_promote", true));
        new q[224];
        if (isPromo)
        {
            mysql_format(gDbHandle, q, sizeof(q),
                "UPDATE family_members SET rank_level = LEAST(%d, rank_level + 1) WHERE family_id = %d AND char_id = %d AND rank_level < %d",
                gPlayer[playerid][pFamilyRank] - 1, famId, targetCharId, gPlayer[playerid][pFamilyRank] - 1);
            if (onlineTarget != INVALID_PLAYER_ID && gPlayer[onlineTarget][pFamilyRank] < gPlayer[playerid][pFamilyRank] - 1)
            {
                gPlayer[onlineTarget][pFamilyRank]++;
            }
        }
        else
        {
            mysql_format(gDbHandle, q, sizeof(q),
                "UPDATE family_members SET rank_level = GREATEST(1, rank_level - 1) WHERE family_id = %d AND char_id = %d AND rank_level < %d",
                famId, targetCharId, gPlayer[playerid][pFamilyRank]);
            if (onlineTarget != INVALID_PLAYER_ID && gPlayer[onlineTarget][pFamilyRank] > 1 && gPlayer[onlineTarget][pFamilyRank] < gPlayer[playerid][pFamilyRank])
            {
                gPlayer[onlineTarget][pFamilyRank]--;
            }
        }
        mysql_tquery(gDbHandle, q);
        Faction_SendUiFeedback(playerid, true, isPromo ? "Pangkat anggota gang dinaikkan." : "Pangkat anggota gang diturunkan.");
        Family_SendUiState(playerid);
        return true;
    }

    return false;
}

public OnFamilyVaultDepositCashDone(charId, playerid, ok, famId)
{
    #pragma unused charId
    new slot = Family_FindSlotById(famId);
    new amount = (playerid != INVALID_PLAYER_ID && IsPlayerConnected(playerid)) ? gFamilyPlayer[playerid][fmpPendAmount] : 0;
    if (playerid != INVALID_PLAYER_ID && IsPlayerConnected(playerid))
    {
        gFamilyPlayer[playerid][fmpTxBusy] = false;
        gFamilyPlayer[playerid][fmpPendAmount] = 0;
    }
    if (!ok || slot == -1 || amount <= 0)
    {
        if (playerid != INVALID_PLAYER_ID) Faction_SendUiFeedback(playerid, false, "Gagal menyetor uang tunai ke kas gang.");
        return 1;
    }
    gFamilies[slot][fmVaultMoney] += amount;
    if (Db_IsConnected())
    {
        new q[160];
        mysql_format(gDbHandle, q, sizeof(q), "UPDATE families SET vault_money = vault_money + %d WHERE id = %d", amount, famId);
        mysql_tquery(gDbHandle, q);
    }
    if (playerid != INVALID_PLAYER_ID)
    {
        new msg[128];
        format(msg, sizeof(msg), "Berhasil menyetor $%d ke Kas Gang %s.", amount, gFamilies[slot][fmTag]);
        Faction_SendUiFeedback(playerid, true, msg);
        Family_SendUiState(playerid);
    }
    return 1;
}

public OnFamilyVaultWithdrawDbChecked(playerid, seq, famId, amount)
{
    new slot = Family_FindSlotById(famId);
    if (cache_affected_rows() <= 0 || slot == -1)
    {
        if (IsPlayerConnected(playerid) && gFamilyPlayer[playerid][fmpSessionSeq] == seq)
        {
            gFamilyPlayer[playerid][fmpTxBusy] = false;
            Faction_SendUiFeedback(playerid, false, "Saldo kas gang tidak mencukupi.");
        }
        return 1;
    }
    gFamilies[slot][fmVaultMoney] -= amount;
    if (gFamilies[slot][fmVaultMoney] < 0) gFamilies[slot][fmVaultMoney] = 0;
    if (!IsPlayerConnected(playerid) || gFamilyPlayer[playerid][fmpSessionSeq] != seq
        || !Econ_Credit(playerid, ECON_WALLET_CASH, amount, "fam_vault_out", gFamilies[slot][fmName], "Tarik Kas Gang", "OnFamilyVaultWithdrawCashDone", famId))
    {
        // Kembalikan ke DB jika gagal kredit
        gFamilies[slot][fmVaultMoney] += amount;
        new rq[160];
        mysql_format(gDbHandle, rq, sizeof(rq), "UPDATE families SET vault_money = vault_money + %d WHERE id = %d", amount, famId);
        mysql_tquery(gDbHandle, rq);
        if (IsPlayerConnected(playerid))
        {
            gFamilyPlayer[playerid][fmpTxBusy] = false;
            Faction_SendUiFeedback(playerid, false, "Gagal mengkredit penarikan kas gang (dana dikembalikan ke brankas).");
        }
    }
    return 1;
}

public OnFamilyVaultWithdrawCashDone(charId, playerid, ok, famId)
{
    #pragma unused charId
    new slot = Family_FindSlotById(famId);
    new amount = (playerid != INVALID_PLAYER_ID && IsPlayerConnected(playerid)) ? gFamilyPlayer[playerid][fmpPendAmount] : 0;
    if (playerid != INVALID_PLAYER_ID && IsPlayerConnected(playerid))
    {
        gFamilyPlayer[playerid][fmpTxBusy] = false;
        gFamilyPlayer[playerid][fmpPendAmount] = 0;
    }
    if (!ok && slot != -1 && amount > 0)
    {
        gFamilies[slot][fmVaultMoney] += amount;
        new rq[160];
        mysql_format(gDbHandle, rq, sizeof(rq), "UPDATE families SET vault_money = vault_money + %d WHERE id = %d", amount, famId);
        mysql_tquery(gDbHandle, rq);
        if (playerid != INVALID_PLAYER_ID) Faction_SendUiFeedback(playerid, false, "Gagal menerima penarikan kas gang.");
        return 1;
    }
    if (playerid != INVALID_PLAYER_ID && slot != -1)
    {
        new msg[128];
        format(msg, sizeof(msg), "Berhasil menarik $%d dari Kas Gang %s.", amount, gFamilies[slot][fmTag]);
        Faction_SendUiFeedback(playerid, true, msg);
        Family_SendUiState(playerid);
    }
    return 1;
}

public OnFamilyRedDepositDone(charId, playerid, ok, famId)
{
    #pragma unused charId
    new slot = Family_FindSlotById(famId);
    new amount = (playerid != INVALID_PLAYER_ID && IsPlayerConnected(playerid)) ? gFamilyPlayer[playerid][fmpPendAmount] : 0;
    if (playerid != INVALID_PLAYER_ID && IsPlayerConnected(playerid))
    {
        gFamilyPlayer[playerid][fmpTxBusy] = false;
        gFamilyPlayer[playerid][fmpPendAmount] = 0;
    }
    if (!ok || slot == -1 || amount <= 0)
    {
        if (playerid != INVALID_PLAYER_ID) Faction_SendUiFeedback(playerid, false, "Gagal menyetor RedMoney ke brankas gang.");
        return 1;
    }
    gFamilies[slot][fmRedMoney] += amount;
    if (Db_IsConnected())
    {
        new q[160];
        mysql_format(gDbHandle, q, sizeof(q), "UPDATE families SET red_money = red_money + %d WHERE id = %d", amount, famId);
        mysql_tquery(gDbHandle, q);
    }
    if (playerid != INVALID_PLAYER_ID)
    {
        new msg[128];
        format(msg, sizeof(msg), "Berhasil menyimpan $%d RedMoney ke Brankas %s.", amount, gFamilies[slot][fmTag]);
        Faction_SendUiFeedback(playerid, true, msg);
        Family_SendUiState(playerid);
    }
    return 1;
}

public OnFamilyRedWithdrawDbChecked(playerid, seq, famId, amount)
{
    new slot = Family_FindSlotById(famId);
    if (cache_affected_rows() <= 0 || slot == -1)
    {
        if (IsPlayerConnected(playerid) && gFamilyPlayer[playerid][fmpSessionSeq] == seq)
        {
            gFamilyPlayer[playerid][fmpTxBusy] = false;
            Faction_SendUiFeedback(playerid, false, "Saldo RedMoney brankas gang tidak mencukupi.");
        }
        return 1;
    }
    gFamilies[slot][fmRedMoney] -= amount;
    if (gFamilies[slot][fmRedMoney] < 0) gFamilies[slot][fmRedMoney] = 0;
    if (!IsPlayerConnected(playerid) || gFamilyPlayer[playerid][fmpSessionSeq] != seq
        || !Econ_AdjustRedMoney(playerid, amount, "fam_red_out", "Tarik RedMoney dari Brankas Gang", "OnFamilyRedWithdrawDone", famId))
    {
        gFamilies[slot][fmRedMoney] += amount;
        new rq[160];
        mysql_format(gDbHandle, rq, sizeof(rq), "UPDATE families SET red_money = red_money + %d WHERE id = %d", amount, famId);
        mysql_tquery(gDbHandle, rq);
        if (IsPlayerConnected(playerid))
        {
            gFamilyPlayer[playerid][fmpTxBusy] = false;
            Faction_SendUiFeedback(playerid, false, "Gagal menarik RedMoney (dana dikembalikan ke brankas).");
        }
    }
    return 1;
}

public OnFamilyRedWithdrawDone(charId, playerid, ok, famId)
{
    #pragma unused charId
    new slot = Family_FindSlotById(famId);
    new amount = (playerid != INVALID_PLAYER_ID && IsPlayerConnected(playerid)) ? gFamilyPlayer[playerid][fmpPendAmount] : 0;
    if (playerid != INVALID_PLAYER_ID && IsPlayerConnected(playerid))
    {
        gFamilyPlayer[playerid][fmpTxBusy] = false;
        gFamilyPlayer[playerid][fmpPendAmount] = 0;
    }
    if (!ok && slot != -1 && amount > 0)
    {
        gFamilies[slot][fmRedMoney] += amount;
        new rq[160];
        mysql_format(gDbHandle, rq, sizeof(rq), "UPDATE families SET red_money = red_money + %d WHERE id = %d", amount, famId);
        mysql_tquery(gDbHandle, rq);
        if (playerid != INVALID_PLAYER_ID) Faction_SendUiFeedback(playerid, false, "Gagal menerima penarikan RedMoney.");
        return 1;
    }
    if (playerid != INVALID_PLAYER_ID && slot != -1)
    {
        new msg[128];
        format(msg, sizeof(msg), "Berhasil menarik $%d RedMoney dari Brankas %s.", amount, gFamilies[slot][fmTag]);
        Faction_SendUiFeedback(playerid, true, msg);
        Family_SendUiState(playerid);
    }
    return 1;
}

// =========================================================================
// Perintah Pemain & Admin Multi-Gang (/families, /myfam, /cuciuang, /famcreate.. /gotofam)
// =========================================================================
CMD:myfam(playerid, const params[])
{
    #pragma unused params
    if (!gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pKnockedDown]) return 1;
    CallLocalFunction("FactionCef_OpenFamilyTab", "i", playerid);
    return 1;
}
alias:myfam("families", "gang")

CMD:cuciuang(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pKnockedDown]) return 1;
    new amount = 0;
    if (params[0] == '\0' || !strcmp(params, "all", true) || !strcmp(params, "semua", true))
    {
        amount = 0; // 0 = cuci seluruh tumpukan Uang Kotor terbesar di /tas
    }
    else if (sscanf(params, "i", amount))
    {
        Hud_Notify(playerid, "info", "Penggunaan /cuciuang", "/cuciuang [jumlah | semua] (berada di lokasi pencucian uang)", 4200);
        return 1;
    }
    Family_StartRedMoneyWash(playerid, amount);
    return 1;
}

CMD:famcreate(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn] || !Econ_HasAdminLevel(playerid, 4))
    {
        Hud_Notify(playerid, "error", "Akses Ditolak", "Perintah /famcreate khusus Admin Level 4+.", 3800);
        return 1;
    }
    if (!Db_IsConnected()) return 1;
    new famType, rawTag[17], rawName[51];
    if (sscanf(params, "is[17]s[51]", famType, rawTag, rawName) || famType < 1 || famType > 4)
    {
        Hud_Notify(playerid, "info", "Penggunaan /famcreate", "/famcreate [1=Gangster,2=Mafia,3=MC,4=Cartel] [TAG] [Nama Gang]", 4800);
        return 1;
    }
    if (Family_FindFreeSlot() == -1)
    {
        Hud_Notify(playerid, "error", "Families", "Slot maksimum gang (32) sudah penuh.", 3800);
        return 1;
    }
    new cleanTag[17], cleanName[51];
    Econ_SanitizeText(rawTag, cleanTag, sizeof(cleanTag));
    Econ_SanitizeText(rawName, cleanName, sizeof(cleanName));
    if (strlen(cleanTag) < 2 || strlen(cleanName) < 3)
    {
        Hud_Notify(playerid, "error", "Families", "Tag minimal 2 karakter dan Nama minimal 3 karakter.", 3800);
        return 1;
    }

    new Float:ex, Float:ey, Float:ez, Float:ea;
    GetPlayerPos(playerid, ex, ey, ez);
    GetPlayerFacingAngle(playerid, ea);
    new eInt = GetPlayerInterior(playerid), eVw = GetPlayerVirtualWorld(playerid);
    new Float:ix, Float:iy, Float:iz, Float:ia, iInt, Float:bx, Float:by, Float:bz;
    Family_GetInteriorPreset((famType == 2) ? 2 : ((famType >= 3) ? 3 : 1), ix, iy, iz, ia, iInt, bx, by, bz);

    static q[640];
    mysql_format(gDbHandle, q, sizeof(q),
        "INSERT INTO families (name, short_tag, family_type, ext_x, ext_y, ext_z, ext_a, ext_interior, ext_vw, " \
        "int_x, int_y, int_z, int_a, int_interior, int_vw, brankas_x, brankas_y, brankas_z, active) " \
        "VALUES ('%e', '%e', %d, %f, %f, %f, %f, %d, %d, %f, %f, %f, %f, %d, 4001, %f, %f, %f, 1)",
        cleanName, cleanTag, famType, ex, ey, ez, ea, eInt, eVw, ix, iy, iz, ia, iInt, bx, by, bz);
    mysql_tquery(gDbHandle, q, "OnFamilyCreatedDb", "iiissffffii",
        playerid, gFamilyPlayer[playerid][fmpSessionSeq], famType, cleanTag, cleanName, ex, ey, ez, ea, eInt, eVw);
    return 1;
}

public OnFamilyCreatedDb(playerid, seq, famType, const tag[], const famName[], Float:ex, Float:ey, Float:ez, Float:ea, eInt, eVw)
{
    new newId = cache_insert_id();
    if (newId <= 0)
    {
        if (IsPlayerConnected(playerid) && gFamilyPlayer[playerid][fmpSessionSeq] == seq)
            Hud_Notify(playerid, "error", "Families", "Gagal membuat gang baru (nama mungkin sudah digunakan).", 4200);
        return 1;
    }
    new vw = FAMILY_VW_OFFSET + newId;
    new uq[160];
    mysql_format(gDbHandle, uq, sizeof(uq), "UPDATE families SET int_vw = %d WHERE id = %d", vw, newId);
    mysql_tquery(gDbHandle, uq);

    new s = Family_FindFreeSlot();
    if (s != -1)
    {
        new Float:ix, Float:iy, Float:iz, Float:ia, iInt, Float:bx, Float:by, Float:bz;
        Family_GetInteriorPreset((famType == 2) ? 2 : ((famType >= 3) ? 3 : 1), ix, iy, iz, ia, iInt, bx, by, bz);
        gFamilies[s][fmActive] = true;
        gFamilies[s][fmId] = newId;
        format(gFamilies[s][fmName], 51, "%s", famName);
        format(gFamilies[s][fmTag], 17, "%s", tag);
        gFamilies[s][fmType] = famType;
        gFamilies[s][fmLeaderCharId] = 0;
        format(gFamilies[s][fmColorHex], 17, "#EF4444");
        gFamilies[s][fmVaultMoney] = 0;
        gFamilies[s][fmRedMoney] = 0;
        gFamilies[s][fmExtX] = ex; gFamilies[s][fmExtY] = ey; gFamilies[s][fmExtZ] = ez; gFamilies[s][fmExtA] = ea;
        gFamilies[s][fmExtInt] = eInt; gFamilies[s][fmExtVw] = eVw;
        gFamilies[s][fmIntX] = ix; gFamilies[s][fmIntY] = iy; gFamilies[s][fmIntZ] = iz; gFamilies[s][fmIntA] = ia;
        gFamilies[s][fmIntInt] = iInt; gFamilies[s][fmIntVw] = vw;
        gFamilies[s][fmBrankasX] = bx; gFamilies[s][fmBrankasY] = by; gFamilies[s][fmBrankasZ] = bz;
        Family_RefreshLabels(s);
    }

    if (IsPlayerConnected(playerid) && gFamilyPlayer[playerid][fmpSessionSeq] == seq)
    {
        new msg[160], sum[160];
        format(msg, sizeof(msg), "Gang #%d '%s' [%s] berhasil dibuat (VW Terisolasi: %d). Gunakan /famedit atau /setfamilies.", newId, famName, tag, vw);
        Hud_Notify(playerid, "success", "Admin Families", msg, 5500);
        format(sum, sizeof(sum), "Membuat gang #%d '%s' [%s] VW=%d", newId, famName, tag, vw);
        Db_AuditLog("admin", "famcreate", gPlayer[playerid][pUserId], gPlayer[playerid][pCharId], 0, 0, sum);
    }
    return 1;
}

CMD:famedit(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn] || !Econ_HasAdminLevel(playerid, 4))
    {
        Hud_Notify(playerid, "error", "Akses Ditolak", "Perintah /famedit khusus Admin Level 4+.", 3800);
        return 1;
    }
    new famId, sub[24], val[64];
    if (sscanf(params, "is[24]S()[64]", famId, sub, val))
    {
        Hud_Notify(playerid, "info", "Penggunaan /famedit", "/famedit [fam_id] [name|tag|color|ext|interior|preset|brankas|garage] [nilai]", 5000);
        return 1;
    }
    new s = Family_FindSlotById(famId);
    if (s == -1)
    {
        Hud_Notify(playerid, "error", "Admin Families", "ID Gang tidak ditemukan.", 3800);
        return 1;
    }

    new q[384], msg[144];
    if (!strcmp(sub, "name", true) && val[0] != '\0')
    {
        Econ_SanitizeText(val, gFamilies[s][fmName], 51);
        mysql_format(gDbHandle, q, sizeof(q), "UPDATE families SET name = '%e' WHERE id = %d", gFamilies[s][fmName], famId);
        mysql_tquery(gDbHandle, q);
        Family_RefreshLabels(s);
        format(msg, sizeof(msg), "Nama Gang #%d diubah menjadi '%s'.", famId, gFamilies[s][fmName]);
        Hud_Notify(playerid, "success", "Admin Families", msg, 4200);
        return 1;
    }
    if (!strcmp(sub, "tag", true) && val[0] != '\0')
    {
        Econ_SanitizeText(val, gFamilies[s][fmTag], 17);
        mysql_format(gDbHandle, q, sizeof(q), "UPDATE families SET short_tag = '%e' WHERE id = %d", gFamilies[s][fmTag], famId);
        mysql_tquery(gDbHandle, q);
        Family_RefreshLabels(s);
        format(msg, sizeof(msg), "Tag Gang #%d diubah menjadi [%s].", famId, gFamilies[s][fmTag]);
        Hud_Notify(playerid, "success", "Admin Families", msg, 4200);
        return 1;
    }
    if (!strcmp(sub, "color", true) && val[0] != '\0')
    {
        Econ_SanitizeText(val, gFamilies[s][fmColorHex], 17);
        mysql_format(gDbHandle, q, sizeof(q), "UPDATE families SET color_hex = '%e' WHERE id = %d", gFamilies[s][fmColorHex], famId);
        mysql_tquery(gDbHandle, q);
        Hud_Notify(playerid, "success", "Admin Families", "Warna gang berhasil diperbarui.", 3800);
        return 1;
    }
    if (!strcmp(sub, "ext", true))
    {
        GetPlayerPos(playerid, gFamilies[s][fmExtX], gFamilies[s][fmExtY], gFamilies[s][fmExtZ]);
        GetPlayerFacingAngle(playerid, gFamilies[s][fmExtA]);
        gFamilies[s][fmExtInt] = GetPlayerInterior(playerid);
        gFamilies[s][fmExtVw] = GetPlayerVirtualWorld(playerid);
        mysql_format(gDbHandle, q, sizeof(q),
            "UPDATE families SET ext_x=%f, ext_y=%f, ext_z=%f, ext_a=%f, ext_interior=%d, ext_vw=%d WHERE id=%d",
            gFamilies[s][fmExtX], gFamilies[s][fmExtY], gFamilies[s][fmExtZ], gFamilies[s][fmExtA],
            gFamilies[s][fmExtInt], gFamilies[s][fmExtVw], famId);
        mysql_tquery(gDbHandle, q);
        Family_RefreshLabels(s);
        Hud_Notify(playerid, "success", "Admin Families", "Pintu masuk eksterior markas gang dipindahkan ke posisi Anda.", 4200);
        return 1;
    }
    if (!strcmp(sub, "interior", true))
    {
        GetPlayerPos(playerid, gFamilies[s][fmIntX], gFamilies[s][fmIntY], gFamilies[s][fmIntZ]);
        GetPlayerFacingAngle(playerid, gFamilies[s][fmIntA]);
        gFamilies[s][fmIntInt] = GetPlayerInterior(playerid);
        gFamilies[s][fmIntVw] = FAMILY_VW_OFFSET + famId;
        mysql_format(gDbHandle, q, sizeof(q),
            "UPDATE families SET int_x=%f, int_y=%f, int_z=%f, int_a=%f, int_interior=%d, int_vw=%d WHERE id=%d",
            gFamilies[s][fmIntX], gFamilies[s][fmIntY], gFamilies[s][fmIntZ], gFamilies[s][fmIntA],
            gFamilies[s][fmIntInt], gFamilies[s][fmIntVw], famId);
        mysql_tquery(gDbHandle, q);
        Family_RefreshLabels(s);
        Hud_Notify(playerid, "success", "Admin Families", "Posisi interior kustom markas gang disimpan (VW tetap terisolasi).", 4200);
        return 1;
    }
    if (!strcmp(sub, "preset", true))
    {
        new pid = strval(val);
        if (pid < 1 || pid > 3) pid = 1;
        Family_GetInteriorPreset(pid, gFamilies[s][fmIntX], gFamilies[s][fmIntY], gFamilies[s][fmIntZ],
            gFamilies[s][fmIntA], gFamilies[s][fmIntInt], gFamilies[s][fmBrankasX], gFamilies[s][fmBrankasY], gFamilies[s][fmBrankasZ]);
        gFamilies[s][fmIntVw] = FAMILY_VW_OFFSET + famId;
        mysql_format(gDbHandle, q, sizeof(q),
            "UPDATE families SET int_x=%f, int_y=%f, int_z=%f, int_a=%f, int_interior=%d, int_vw=%d, brankas_x=%f, brankas_y=%f, brankas_z=%f WHERE id=%d",
            gFamilies[s][fmIntX], gFamilies[s][fmIntY], gFamilies[s][fmIntZ], gFamilies[s][fmIntA], gFamilies[s][fmIntInt], gFamilies[s][fmIntVw],
            gFamilies[s][fmBrankasX], gFamilies[s][fmBrankasY], gFamilies[s][fmBrankasZ], famId);
        mysql_tquery(gDbHandle, q);
        Family_RefreshLabels(s);
        format(msg, sizeof(msg), "Interior Gang #%d diubah ke Preset #%d (Int %d, VW %d).", famId, pid, gFamilies[s][fmIntInt], gFamilies[s][fmIntVw]);
        Hud_Notify(playerid, "success", "Admin Families", msg, 4200);
        return 1;
    }
    if (!strcmp(sub, "brankas", true))
    {
        GetPlayerPos(playerid, gFamilies[s][fmBrankasX], gFamilies[s][fmBrankasY], gFamilies[s][fmBrankasZ]);
        mysql_format(gDbHandle, q, sizeof(q),
            "UPDATE families SET brankas_x=%f, brankas_y=%f, brankas_z=%f WHERE id=%d",
            gFamilies[s][fmBrankasX], gFamilies[s][fmBrankasY], gFamilies[s][fmBrankasZ], famId);
        mysql_tquery(gDbHandle, q);
        Family_RefreshLabels(s);
        Hud_Notify(playerid, "success", "Admin Families", "Titik brankas markas gang dipindahkan ke posisi Anda.", 4200);
        return 1;
    }
    if (!strcmp(sub, "garage", true))
    {
        if (Family_FindFreeGarageSlot() == -1)
        {
            Hud_Notify(playerid, "error", "Admin Families", "Slot garasi gang penuh.", 3800);
            return 1;
        }
        new Float:px, Float:py, Float:pz, Float:pa;
        GetPlayerPos(playerid, px, py, pz);
        GetPlayerFacingAngle(playerid, pa);
        new pInt = GetPlayerInterior(playerid), pVw = GetPlayerVirtualWorld(playerid);
        new gLabel[49];
        if (val[0] != '\0') Econ_SanitizeText(val, gLabel, sizeof(gLabel));
        else format(gLabel, sizeof(gLabel), "Garasi %s", gFamilies[s][fmName]);
        mysql_format(gDbHandle, q, sizeof(q),
            "INSERT INTO family_garages (family_id, label, pos_x, pos_y, pos_z, spawn_x, spawn_y, spawn_z, spawn_a, interior, virtual_world, active) " \
            "VALUES (%d, '%e', %f, %f, %f, %f, %f, %f, %f, %d, %d, 1)",
            famId, gLabel, px, py, pz, px, py, pz, pa, pInt, pVw);
        mysql_tquery(gDbHandle, q, "OnFamilyGarageInserted", "iiisffffii",
            playerid, gFamilyPlayer[playerid][fmpSessionSeq], famId, gLabel, px, py, pz, pa, pInt, pVw);
        return 1;
    }

    Hud_Notify(playerid, "info", "Subperintah /famedit", "Gunakan: name, tag, color, ext, interior, preset [1-3], brankas, garage [label]", 4800);
    return 1;
}

public OnFamilyGarageInserted(playerid, seq, famId, const label[], Float:px, Float:py, Float:pz, Float:sa, pInt, pVw)
{
    new newId = cache_insert_id();
    if (newId <= 0) return 1;
    new gSlot = Family_FindFreeGarageSlot();
    if (gSlot != -1)
    {
        gFamilyGarages[gSlot][fgActive] = true;
        gFamilyGarages[gSlot][fgId] = newId;
        gFamilyGarages[gSlot][fgFamilyId] = famId;
        format(gFamilyGarages[gSlot][fgLabel], 49, "%s", label);
        gFamilyGarages[gSlot][fgPosX] = px; gFamilyGarages[gSlot][fgPosY] = py; gFamilyGarages[gSlot][fgPosZ] = pz;
        gFamilyGarages[gSlot][fgSpawnX] = px; gFamilyGarages[gSlot][fgSpawnY] = py; gFamilyGarages[gSlot][fgSpawnZ] = pz;
        gFamilyGarages[gSlot][fgSpawnA] = sa;
        gFamilyGarages[gSlot][fgInterior] = pInt; gFamilyGarages[gSlot][fgVw] = pVw;
        Family_RefreshGarageLabel(gSlot);
    }
    if (IsPlayerConnected(playerid) && gFamilyPlayer[playerid][fmpSessionSeq] == seq)
    {
        new msg[128];
        format(msg, sizeof(msg), "Garasi Gang #%d '%s' berhasil ditambahkan pada posisi Anda.", newId, label);
        Hud_Notify(playerid, "success", "Admin Families", msg, 4500);
    }
    return 1;
}

CMD:famdelete(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn] || !Econ_HasAdminLevel(playerid, 4))
    {
        Hud_Notify(playerid, "error", "Akses Ditolak", "Perintah /famdelete khusus Admin Level 4+.", 3800);
        return 1;
    }
    new famId;
    if (sscanf(params, "i", famId) || famId <= 0)
    {
        Hud_Notify(playerid, "info", "Penggunaan /famdelete", "/famdelete [fam_id]", 3800);
        return 1;
    }
    new s = Family_FindSlotById(famId);
    if (s == -1)
    {
        Hud_Notify(playerid, "error", "Admin Families", "Gang tidak ditemukan.", 3800);
        return 1;
    }

    Family_DestroyLabel(gFamilies[s][fmExtLbl]);
    Family_DestroyLabel(gFamilies[s][fmIntLbl]);
    Family_DestroyLabel(gFamilies[s][fmBrankasLbl]);
    gFamilies[s][fmActive] = false;

    for (new g = 0; g < FAMILY_MAX_GARAGES; g++)
    {
        if (gFamilyGarages[g][fgActive] && gFamilyGarages[g][fgFamilyId] == famId)
        {
            Family_DestroyLabel(gFamilyGarages[g][fgLbl]);
            gFamilyGarages[g][fgActive] = false;
        }
    }
    for (new idx = 0; idx < gConnectedCount; idx++)
    {
        new p = gConnectedPlayers[idx];
        if (IsPlayerConnected(p) && gPlayer[p][pFamilyId] == famId)
        {
            gPlayer[p][pFamilyId] = 0;
            gPlayer[p][pFamilyRank] = 0;
            Hud_Notify(p, "warning", "Gang Dibubarkan", "Gang Anda telah dinonaktifkan oleh staf server.", 5000);
        }
    }

    if (Db_IsConnected())
    {
        new q[192];
        mysql_format(gDbHandle, q, sizeof(q), "UPDATE families SET active = 0 WHERE id = %d", famId);
        mysql_tquery(gDbHandle, q);
        mysql_format(gDbHandle, q, sizeof(q), "UPDATE family_garages SET active = 0 WHERE family_id = %d", famId);
        mysql_tquery(gDbHandle, q);
        mysql_format(gDbHandle, q, sizeof(q), "DELETE FROM family_members WHERE family_id = %d", famId);
        mysql_tquery(gDbHandle, q);
    }

    new msg[128], sum[128];
    format(msg, sizeof(msg), "Gang #%d '%s' telah dinonaktifkan.", famId, gFamilies[s][fmName]);
    format(sum, sizeof(sum), "Menonaktifkan gang #%d '%s'", famId, gFamilies[s][fmName]);
    Db_AuditLog("admin", "famdelete", gPlayer[playerid][pUserId], gPlayer[playerid][pCharId], 0, 0, sum);
    Hud_Notify(playerid, "success", "Admin Families", msg, 4500);
    return 1;
}

CMD:setfamilies(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn] || !Econ_HasAdminLevel(playerid, 4))
    {
        Hud_Notify(playerid, "error", "Akses Ditolak", "Perintah /setfamilies khusus Admin Level 4+.", 3800);
        return 1;
    }
    new targetid, famId, rank = 6;
    if (sscanf(params, "udI(6)", targetid, famId, rank) || !IsPlayerConnected(targetid) || !gPlayer[targetid][pLoggedIn])
    {
        Hud_Notify(playerid, "info", "Penggunaan /setfamilies", "/setfamilies [id/nama] [fam_id | 0=keluarkan] [rank 1-6]", 4800);
        return 1;
    }
    if (famId > 0 && Family_FindSlotById(famId) == -1)
    {
        Hud_Notify(playerid, "error", "Admin Families", "ID Gang tidak ditemukan.", 3800);
        return 1;
    }
    Family_SetMember(targetid, famId, rank);
    new tName[MAX_PLAYER_NAME + 1], msg[144];
    Player_GetRpName(targetid, tName, sizeof(tName));
    if (famId <= 0)
    {
        format(msg, sizeof(msg), "%s dilepas dari seluruh keanggotaan gang.", tName);
    }
    else
    {
        new s = Family_FindSlotById(famId);
        format(msg, sizeof(msg), "%s ditempatkan di gang %s [%s] (Rank %d).", tName, gFamilies[s][fmName], gFamilies[s][fmTag], gPlayer[targetid][pFamilyRank]);
    }
    Hud_Notify(playerid, "success", "Admin Families", msg, 4500);
    if (targetid != playerid) Hud_Notify(targetid, "info", "Gang / Families", msg, 4800);
    return 1;
}

CMD:gotofam(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn] || !Admin_HasActionPerm(playerid, ACT_GOTO))
    {
        Hud_Notify(playerid, "error", "Akses Ditolak", "Minimal Helper (Level 1) untuk /gotofam.", 3600);
        return 1;
    }
    new famId;
    if (sscanf(params, "i", famId) || famId <= 0)
    {
        Hud_Notify(playerid, "info", "Penggunaan /gotofam", "/gotofam [fam_id]", 3800);
        return 1;
    }
    new s = Family_FindSlotById(famId);
    if (s == -1)
    {
        Hud_Notify(playerid, "error", "Teleport Gang", "ID Gang tidak ditemukan.", 3800);
        return 1;
    }
    AdminWorld_SaveBackPos(playerid);
    SetPlayerInterior(playerid, gFamilies[s][fmExtInt]);
    SetPlayerVirtualWorld(playerid, gFamilies[s][fmExtVw]);
    SetPlayerPos(playerid, gFamilies[s][fmExtX], gFamilies[s][fmExtY] + 1.5, gFamilies[s][fmExtZ] + 0.5);
    new msg[128];
    format(msg, sizeof(msg), "Berpindah ke Markas %s [%s] (#%d).", gFamilies[s][fmName], gFamilies[s][fmTag], famId);
    Hud_Notify(playerid, "success", "Teleport Gang", msg, 3800);
    return 1;
}

public OnAdminRedMoneySetDone(charId, playerid, ok, delta)
{
    #pragma unused charId
    if (playerid == INVALID_PLAYER_ID || !IsPlayerConnected(playerid)) return 1;
    if (ok == 1)
    {
        new msg[144];
        if (delta > 0) format(msg, sizeof(msg), "Anda menerima $%d Uang Kotor (RedMoney) ke dalam /tas.", delta);
        else format(msg, sizeof(msg), "$%d Uang Kotor (RedMoney) telah dikurangi dari /tas Anda.", -delta);
        Hud_Notify(playerid, "info", "Uang Kotor (RedMoney)", msg, 4500);
        if (gPlayer[playerid][pFactionUiOpen]) Family_SendUiState(playerid);
    }
    return 1;
}

CMD:setredmoney(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn] || !Econ_HasAdminLevel(playerid, 4))
    {
        Hud_Notify(playerid, "error", "Akses Ditolak", "Perintah /setredmoney khusus Admin Level 4+.", 3800);
        return 1;
    }
    new targetid, delta;
    if (sscanf(params, "ui", targetid, delta) || !IsPlayerConnected(targetid) || !gPlayer[targetid][pLoggedIn] || delta == 0)
    {
        Hud_Notify(playerid, "info", "Penggunaan /setredmoney", "/setredmoney [id/nama] [+/-jumlah] (masuk/kurangi item Uang Kotor di /tas)", 4500);
        return 1;
    }
    if (delta > 10000000 || delta < -10000000)
    {
        Hud_Notify(playerid, "error", "Admin RedMoney", "Batas penyesuaian per perintah adalah +/- 10.000.000.", 4000);
        return 1;
    }

    new tName[MAX_PLAYER_NAME + 1], msg[144];
    Player_GetRpName(targetid, tName, sizeof(tName));
    if (delta > 0)
    {
        if (!Inv_JobGrantItem(targetid, INV_ITEM_RED_MONEY, delta, "Admin SetRedMoney", "OnAdminRedMoneySetDone", delta))
        {
            Hud_Notify(playerid, "error", "Admin RedMoney", "Gagal menambahkan item Uang Kotor ke tas target (slot penuh/busy).", 4200);
            return 1;
        }
        format(msg, sizeof(msg), "Menambahkan +$%d item Uang Kotor (RedMoney) ke /tas %s.", delta, tName);
    }
    else
    {
        new takeQty = -delta;
        new slot = Inv_FindSlotWithItem(targetid, INV_ITEM_RED_MONEY, 1);
        if (slot == -1)
        {
            Hud_Notify(playerid, "warning", "Admin RedMoney", "Target tidak memiliki item Uang Kotor di dalam /tas.", 4000);
            return 1;
        }
        if (takeQty > gPlayerInv[targetid][slot][invQty]) takeQty = gPlayerInv[targetid][slot][invQty];
        if (!Inv_JobConsumeItem(targetid, slot, INV_ITEM_RED_MONEY, takeQty, "Admin SetRedMoney", "OnAdminRedMoneySetDone", -takeQty))
        {
            Hud_Notify(playerid, "error", "Admin RedMoney", "Gagal mengurangi item Uang Kotor dari tas target.", 4200);
            return 1;
        }
        format(msg, sizeof(msg), "Mengurangi -$%d item Uang Kotor (RedMoney) dari /tas %s.", takeQty, tName);
    }
    Hud_Notify(playerid, "success", "Admin RedMoney", msg, 4500);
    return 1;
}
