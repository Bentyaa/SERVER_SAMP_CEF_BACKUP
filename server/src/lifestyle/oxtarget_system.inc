#if defined _SRC_LIFESTYLE_OXTARGET_SYSTEM_INC
    #endinput
#endif
#define _SRC_LIFESTYLE_OXTARGET_SYSTEM_INC

// Sistem Otot Mata / ox_target SA-MP CEF (BROWSER_ID_OXTARGET = 1022)
// Mengikuti spesifikasi arsitektur SA-MP CEF:
//   - Overlay CEF permanen non-focused saat masuk kota (dibuka di CefBridge_OpenHud).
//   - Tahan Left ALT (KEY_WALK) -> titik bidik aktif + timer raycast kamera 120ms (GetPlayerCameraPos + FrontVector + Dot Product).
//   - Lepas Left ALT (jika belum fokus) -> tutup titik bidik & hentikan timer.
//   - Klik Kanan (KEY_HANDBRAKE) saat opsi tampil -> aktifkan kursor CEF (CEF_FocusBrowser true).
//   - Klik opsi -> target:select -> validasi ulang jarak server-side -> eksekusi aksi -> tutup target.

#define OXTARGET_MAX_PLAYER_OPTS    12
#define OXTARGET_SCAN_INTERVAL_MS   80
#define OXTARGET_MAX_RING_MARKERS   260
#define OXTARGET_MAX_WORLD_ACTORS   24
#define OXTARGET_MAX_HEAD_IDS       32
#define OXTARGET_HEAD_ID_RANGE      30.0
#define OXTARGET_RING_MODEL_BLUE    19605 // EnExMarker4-2 (ring bercahaya kecil tanpa kolisi — titik layanan)
#define OXTARGET_RING_MODEL_GREEN   19606 // EnExMarker4-3 (ring bercahaya kecil tanpa kolisi — pekerjaan & pasar gelap)

// Parameter toleransi Vertical Capsule/Cylinder (Radius ketat & Rentang Tinggi Z) untuk Camera Raycast
// A. Target berwujud fisik / objek / NPC / pintu (mengikuti dimensi asli)
#define OXTARGET_RAY_PLAYER_DIST    3.8
#define OXTARGET_RAY_PLAYER_RAD     0.42
#define OXTARGET_RAY_NPC_DIST       4.0
#define OXTARGET_RAY_NPC_RAD        0.45
#define OXTARGET_RAY_VEH_DIST       4.8
#define OXTARGET_RAY_VEH_RAD        1.15
#define OXTARGET_RAY_ATM_DIST       3.2
#define OXTARGET_RAY_ATM_RAD        0.48
#define OXTARGET_RAY_STONE_DIST     3.0
#define OXTARGET_RAY_STONE_RAD      0.58
#define OXTARGET_RAY_SPBU_DIST      6.0
#define OXTARGET_RAY_SPBU_RAD       1.35
#define OXTARGET_RAY_TREE_DIST      4.0
#define OXTARGET_RAY_TREE_RAD       0.85
#define OXTARGET_RAY_DELIV_DIST     4.5
#define OXTARGET_RAY_DELIV_RAD      1.25
#define OXTARGET_RAY_ROB_DIST       3.2
#define OXTARGET_RAY_ROB_RAD        0.55
#define OXTARGET_RAY_LADANG_DIST    3.0
#define OXTARGET_RAY_LADANG_RAD     0.60
#define OXTARGET_RAY_OLAHK_DIST     3.8
#define OXTARGET_RAY_OLAHK_RAD      0.75
#define OXTARGET_RAY_URAN_DIST      3.2
#define OXTARGET_RAY_URAN_RAD       0.65
#define OXTARGET_RAY_MIXU_DIST      4.0
#define OXTARGET_RAY_MIXU_RAD       0.95
#define OXTARGET_RAY_DOKTER_DIST    4.0
#define OXTARGET_RAY_DOKTER_RAD     0.65
#define OXTARGET_RAY_DOOR_DIST      3.2
#define OXTARGET_RAY_DOOR_RAD       0.80
#define OXTARGET_RAY_BTN_DIST       3.0
#define OXTARGET_RAY_BTN_RAD        0.75

// B. Target berbasis area/titik dengan penanda lingkaran kecil (hitbox ketat tepat di ring marker)
#define OXTARGET_RAY_BANK_DIST      4.0
#define OXTARGET_RAY_BANK_RAD       0.55
#define OXTARGET_RAY_PAYDAY_DIST    4.0
#define OXTARGET_RAY_PAYDAY_RAD     0.55
#define OXTARGET_RAY_SHOWROOM_DIST  4.5
#define OXTARGET_RAY_SHOWROOM_RAD   0.60
#define OXTARGET_RAY_GARAGE_DIST    5.5
#define OXTARGET_RAY_GARAGE_RAD     0.65
#define OXTARGET_RAY_SHOP_DIST      3.5
#define OXTARGET_RAY_SHOP_RAD       0.55
#define OXTARGET_RAY_DUTY_DIST      4.0
#define OXTARGET_RAY_DUTY_RAD       0.55
#define OXTARGET_RAY_DISNAKER_DIST  4.0
#define OXTARGET_RAY_DISNAKER_RAD   0.55
#define OXTARGET_RAY_WASH_DIST      6.0
#define OXTARGET_RAY_WASH_RAD       0.70
#define OXTARGET_RAY_LEBUR_DIST     3.5
#define OXTARGET_RAY_LEBUR_RAD      0.55
#define OXTARGET_RAY_INS_DIST       4.0
#define OXTARGET_RAY_INS_RAD        0.55
#define OXTARGET_RAY_LOKER_DIST     3.5
#define OXTARGET_RAY_LOKER_RAD      0.55
#define OXTARGET_RAY_PASAR_DIST     4.0
#define OXTARGET_RAY_PASAR_RAD      0.55
#define OXTARGET_RAY_LPROC_DIST     3.8
#define OXTARGET_RAY_LPROC_RAD      0.55
#define OXTARGET_RAY_BRANKAS_DIST   3.8
#define OXTARGET_RAY_BRANKAS_RAD    0.55
#define OXTARGET_RAY_COMP_DIST      4.0
#define OXTARGET_RAY_COMP_RAD       0.55
#define OXTARGET_RAY_BM_DIST        4.0
#define OXTARGET_RAY_BM_RAD         0.55

enum E_OXTARGET_TYPE
{
    TARGET_TYPE_NONE = 0,
    TARGET_TYPE_GLOBAL_PLAYER,
    TARGET_TYPE_GLOBAL_VEHICLE,
    TARGET_TYPE_ZONE
};

// Bagian spesifik kendaraan (hitbox per-bagian untuk Pintu, Bagasi, Kap Mesin)
#define OXTARGET_VEH_PART_BODY      0
#define OXTARGET_VEH_PART_BONNET    1
#define OXTARGET_VEH_PART_BOOT      2
#define OXTARGET_VEH_PART_DOOR_FL   3
#define OXTARGET_VEH_PART_DOOR_FR   4
#define OXTARGET_VEH_PART_DOOR_RL   5
#define OXTARGET_VEH_PART_DOOR_RR   6

enum E_OXTARGET_OPT_SLOT
{
    oxOptId,
    oxOptAction[24],
    oxOptTargetId,
    Float:oxOptMaxDist,
    bool:oxOptKeepOpen
};

enum E_PLAYER_TARGET_STATE
{
    bool:ptActive,
    bool:ptFocused,
    bool:ptTimerActive,
    ptTimer,
    ptReopenCooldownTick,
    ptEntityId,
    ptSubPart,
    E_OXTARGET_TYPE:ptEntityType,
    ptOptCount,
    ptLastSig[64]
};

static gTargetState[MAX_PLAYERS][E_PLAYER_TARGET_STATE];
static gTargetOpts[MAX_PLAYERS][OXTARGET_MAX_PLAYER_OPTS][E_OXTARGET_OPT_SLOT];
static STREAMER_TAG_OBJECT:gOxRingMarkers[OXTARGET_MAX_RING_MARKERS] = { STREAMER_TAG_OBJECT:INVALID_STREAMER_ID, ... };
static gOxRingMarkerCount = 0;
static STREAMER_TAG_ACTOR:gOxWorldActors[OXTARGET_MAX_WORLD_ACTORS] = { STREAMER_TAG_ACTOR:INVALID_STREAMER_ID, ... };
static gOxWorldActorCount = 0;

// State Give Cash (Otot Mata -> input jumlah CEF -> Econ_Charge / Econ_Credit)
static gOxCashTargetPid[MAX_PLAYERS] = { INVALID_PLAYER_ID, ... };
static gOxCashTargetCharId[MAX_PLAYERS] = { 0, ... };
static gOxCashAmount[MAX_PLAYERS] = { 0, ... };
static bool:gOxCashBusy[MAX_PLAYERS] = { false, ... };

// State Carry Person (Gendong / Turunkan Warga)
static gOxCarryTarget[MAX_PLAYERS] = { INVALID_PLAYER_ID, ... };
static gOxCarryCarrier[MAX_PLAYERS] = { INVALID_PLAYER_ID, ... };
static gOxCarryTimer[MAX_PLAYERS] = { -1, ... };

// State ID Player di Atas Kepala saat menahan ALT (per-player 3D Text)
static PlayerText3D:gOxHeadIdLabels[MAX_PLAYERS][OXTARGET_MAX_HEAD_IDS];
static gOxHeadIdTargets[MAX_PLAYERS][OXTARGET_MAX_HEAD_IDS];
static gOxHeadIdCount[MAX_PLAYERS];
static PlayerText3D:gOxSelfIdLabel[MAX_PLAYERS] = { PlayerText3D:INVALID_3DTEXT_ID, ... };

forward OnOxTargetScanTick(playerid);
forward OnTargetSelect(playerid, browserid, optionId);
forward OnTargetClose(playerid, browserid);
forward OnTargetGiveCash(playerid, browserid, targetId, amount);
forward OnOxGiveCashCharged(charId, playerid, ok, extraArg);
forward OnOxCarrySyncTick(carrierid);
forward OxTarget_ForceClose(playerid);
forward OxTarget_IsActivePublic(playerid);
forward OxTarget_StopCarryPublic(playerid);
forward OxTarget_DropCarryHotkey(playerid);
forward OxTarget_RebuildAreaMarkers();

static stock OxTarget_AddRingMarker(Float:x, Float:y, Float:z, vw, interior, modelId = OXTARGET_RING_MODEL_BLUE)
{
    if (gOxRingMarkerCount >= OXTARGET_MAX_RING_MARKERS) return 0;
    gOxRingMarkers[gOxRingMarkerCount] = CreateDynamicObject(
        modelId, x, y, z - 0.85,
        0.0, 0.0, 0.0,
        vw, interior, -1, 35.0, 35.0
    );
    gOxRingMarkerCount++;
    return 1;
}

static stock OxTarget_AddWorldActor(skin, Float:x, Float:y, Float:z, Float:a, vw, interior)
{
    if (gOxWorldActorCount >= OXTARGET_MAX_WORLD_ACTORS) return 0;
    gOxWorldActors[gOxWorldActorCount] = CreateDynamicActor(
        skin, x, y, z, a, true, 100.0, vw, interior, -1, 50.0
    );
    gOxWorldActorCount++;
    return 1;
}

stock OxTarget_DestroyAreaMarkers()
{
    for (new i = 0; i < gOxRingMarkerCount; i++)
    {
        if (IsValidDynamicObject(gOxRingMarkers[i]))
        {
            DestroyDynamicObject(gOxRingMarkers[i]);
        }
        gOxRingMarkers[i] = STREAMER_TAG_OBJECT:INVALID_STREAMER_ID;
    }
    gOxRingMarkerCount = 0;

    for (new i = 0; i < gOxWorldActorCount; i++)
    {
        if (IsValidDynamicActor(gOxWorldActors[i]))
        {
            DestroyDynamicActor(gOxWorldActors[i]);
        }
        gOxWorldActors[i] = STREAMER_TAG_ACTOR:INVALID_STREAMER_ID;
    }
    gOxWorldActorCount = 0;
}

public OxTarget_RebuildAreaMarkers()
{
    OxTarget_DestroyAreaMarkers();

    // 1. Kantor Bank (Teller 1 & 2)
    new bCount = Atm_GetBankBranchCount();
    for (new i = 0; i < bCount; i++)
    {
        new Float:bx, Float:by, Float:bz;
        if (Atm_GetBankBranchPos(i, bx, by, bz))
        {
            OxTarget_AddRingMarker(bx, by, bz, 0, 0, OXTARGET_RING_MODEL_BLUE);
        }
    }

    // 2. Loket Payday Balai Kota
    OxTarget_AddRingMarker(ECON_PAYDAY_POINT_X, ECON_PAYDAY_POINT_Y, ECON_PAYDAY_POINT_Z, 0, 0, OXTARGET_RING_MODEL_BLUE);

    // 3. Showroom Kendaraan
    OxTarget_AddRingMarker(VEH_SHOWROOM_X, VEH_SHOWROOM_Y, VEH_SHOWROOM_Z, 0, 0, OXTARGET_RING_MODEL_BLUE);

    // 4. Garasi Umum
    for (new i = 0; i < gPublicGarageCount; i++)
    {
        if (!gPublicGarages[i][pgActive]) continue;
        OxTarget_AddRingMarker(
            gPublicGarages[i][pgPosX], gPublicGarages[i][pgPosY], gPublicGarages[i][pgPosZ],
            gPublicGarages[i][pgVirtualWorld], gPublicGarages[i][pgInterior], OXTARGET_RING_MODEL_BLUE
        );
    }

    // 5. Toko / Warung
    for (new i = 0; i < INV_MAX_SHOPS; i++)
    {
        if (!gShops[i][shActive]) continue;
        OxTarget_AddRingMarker(
            gShops[i][shPosX], gShops[i][shPosY], gShops[i][shPosZ],
            gShops[i][shVirtualWorld], gShops[i][shInterior], OXTARGET_RING_MODEL_BLUE
        );
    }

    // 6. Panel Duty & Brankas Faksi
    for (new fid = 1; fid <= FACTION_MAX_ID; fid++)
    {
        if (!gFactions[fid][fdActive]) continue;
        OxTarget_AddRingMarker(
            gFactions[fid][fdDutyX], gFactions[fid][fdDutyY], gFactions[fid][fdDutyZ],
            0, 0, OXTARGET_RING_MODEL_BLUE
        );
        OxTarget_AddRingMarker(
            gFactions[fid][fdBrankasX], gFactions[fid][fdBrankasY], gFactions[fid][fdBrankasZ],
            0, 0, OXTARGET_RING_MODEL_BLUE
        );
    }

    // 7. Kantor Disnaker
    OxTarget_AddRingMarker(JOB_DISNAKER_X, JOB_DISNAKER_Y, JOB_DISNAKER_Z, 0, 0, OXTARGET_RING_MODEL_GREEN);

    // 8. Kerja Tambang (Batu Tambang Interior 10 & Tungku Peleburan — Cuci Batu kini memakai Polygon + tombol E)
    for (new i = 0; i < JOB_MINER_STONE_COUNT; i++)
    {
        OxTarget_AddRingMarker(
            gMinerStoneCoords[i][0], gMinerStoneCoords[i][1], gMinerStoneCoords[i][2],
            -1, 10, OXTARGET_RING_MODEL_GREEN
        );
    }
    for (new i = 0; i < JOB_MINER_LEBUR_COUNT; i++)
    {
        OxTarget_AddRingMarker(
            gMinerLeburCoords[i][0], gMinerLeburCoords[i][1], gMinerLeburCoords[i][2],
            0, 0, OXTARGET_RING_MODEL_GREEN
        );
    }

    // 9. Loker Penyimpanan Pribadi / Umum (Ring Biru)
    for (new i = 0; i < INV_MAX_STORAGES; i++)
    {
        if (!gStorages[i][stActive]) continue;
        OxTarget_AddRingMarker(
            gStorages[i][stPosX], gStorages[i][stPosY], gStorages[i][stPosZ],
            gStorages[i][stVirtualWorld], gStorages[i][stInterior], OXTARGET_RING_MODEL_BLUE
        );
    }

    // 10. 8 Kios Pasar Kota (Ring Biru)
    for (new i = 0; i < gPasarPointCount; i++)
    {
        if (!gPasarPoints[i][ppActive]) continue;
        OxTarget_AddRingMarker(
            gPasarPoints[i][ppPosX], gPasarPoints[i][ppPosY], gPasarPoints[i][ppPosZ],
            gPasarPoints[i][ppVirtualWorld], gPasarPoints[i][ppInterior], OXTARGET_RING_MODEL_BLUE
        );
    }

    // 11. Pengolahan / Kemas Kayu (Ring Hijau)
    for (new i = 0; i < JOB_LUMBER_PROC_COUNT; i++)
    {
        OxTarget_AddRingMarker(
            gLumberProcCoords[i][0], gLumberProcCoords[i][1], gLumberProcCoords[i][2],
            0, 0, OXTARGET_RING_MODEL_GREEN
        );
    }

    // 12. Toko Komponen Bengkel (Ring Biru) & Pasar Gelap (Ring Hijau)
    OxTarget_AddRingMarker(FACTION_COMP_STORE_X, FACTION_COMP_STORE_Y, FACTION_COMP_STORE_Z, 0, 0, OXTARGET_RING_MODEL_BLUE);
    OxTarget_AddRingMarker(CRIME_BLACKMARKET_X, CRIME_BLACKMARKET_Y, CRIME_BLACKMARKET_Z, 0, 0, OXTARGET_RING_MODEL_GREEN);

    // 13. NPC Fisik untuk Bidikan Otot Mata (NPC Rental, NPC Asuransi, & NPC Dokter RS Luar/Dalam)
    for (new i = 0; i < gVehRentalCount; i++)
    {
        if (!gVehRentals[i][rpActive]) continue;
        OxTarget_AddWorldActor(
            171,
            gVehRentals[i][rpPosX], gVehRentals[i][rpPosY], gVehRentals[i][rpPosZ],
            gVehRentals[i][rpSpawnA],
            gVehRentals[i][rpVirtualWorld], gVehRentals[i][rpInterior]
        );
    }
    for (new i = 0; i < gInsuranceOfficeCount; i++)
    {
        if (!gInsuranceOffices[i][ioActive]) continue;
        OxTarget_AddWorldActor(
            187,
            gInsuranceOffices[i][ioPosX], gInsuranceOffices[i][ioPosY], gInsuranceOffices[i][ioPosZ],
            gInsuranceOffices[i][ioSpawnA],
            gInsuranceOffices[i][ioVirtualWorld], gInsuranceOffices[i][ioInterior]
        );
    }
    OxTarget_AddWorldActor(274, WORLD_RS_EXT_X, WORLD_RS_EXT_Y, WORLD_RS_EXT_Z, 230.0, 0, 0);
    OxTarget_AddWorldActor(274, WORLD_RS_INT_X, WORLD_RS_INT_Y, WORLD_RS_INT_Z, 180.0, WORLD_RS_INT_VW, WORLD_RS_INT_ID);

    printf("[OXTARGET] Terpasang %d ring marker & %d NPC layanan untuk bidikan Otot Mata.", gOxRingMarkerCount, gOxWorldActorCount);
    return 1;
}

static stock OxTarget_ResetState(playerid)
{
    if (gTargetState[playerid][ptTimerActive])
    {
        KillTimer(gTargetState[playerid][ptTimer]);
        gTargetState[playerid][ptTimerActive] = false;
    }
    gTargetState[playerid][ptActive] = false;
    gTargetState[playerid][ptFocused] = false;
    gPlayer[playerid][pOxTargetFocused] = false;
    gTargetState[playerid][ptTimer] = -1;
    gTargetState[playerid][ptEntityId] = -1;
    gTargetState[playerid][ptSubPart] = 0;
    gTargetState[playerid][ptEntityType] = TARGET_TYPE_NONE;
    gTargetState[playerid][ptOptCount] = 0;
    gTargetState[playerid][ptLastSig][0] = '\0';
}

stock OxTarget_StopCarry(playerid, bool:silent = false)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS) return 0;

    new carrier = INVALID_PLAYER_ID;
    new target = INVALID_PLAYER_ID;

    if (gOxCarryTarget[playerid] != INVALID_PLAYER_ID)
    {
        carrier = playerid;
        target = gOxCarryTarget[playerid];
    }
    else if (gOxCarryCarrier[playerid] != INVALID_PLAYER_ID)
    {
        carrier = gOxCarryCarrier[playerid];
        target = playerid;
    }
    else
    {
        return 0;
    }

    if (carrier >= 0 && carrier < MAX_PLAYERS)
    {
        if (gOxCarryTimer[carrier] != -1)
        {
            KillTimer(gOxCarryTimer[carrier]);
            gOxCarryTimer[carrier] = -1;
        }
        gOxCarryTarget[carrier] = INVALID_PLAYER_ID;
    }
    if (target >= 0 && target < MAX_PLAYERS)
    {
        gOxCarryCarrier[target] = INVALID_PLAYER_ID;
    }

    new Float:cx = 0.0, Float:cy = 0.0, Float:cz = 0.0, Float:ca = 0.0;
    new bool:carrierOnline = (carrier >= 0 && carrier < MAX_PLAYERS && IsPlayerConnected(carrier));
    new bool:targetOnline = (target >= 0 && target < MAX_PLAYERS && IsPlayerConnected(target));

    if (carrierOnline)
    {
        GetPlayerPos(carrier, cx, cy, cz);
        GetPlayerFacingAngle(carrier, ca);
        if (!gPlayer[carrier][pKnockedDown] && !gFactionPlayer[carrier][fpCuffed])
        {
            SetPlayerSpecialAction(carrier, SPECIAL_ACTION_NONE);
            ClearAnimations(carrier, SYNC_ALL);
        }
    }
    if (targetOnline)
    {
        if (carrierOnline && GetPlayerState(target) == PLAYER_STATE_ONFOOT)
        {
            new Float:dropX = cx - (0.85 * floatsin(ca, degrees));
            new Float:dropY = cy + (0.85 * floatcos(ca, degrees));
            SetPlayerInterior(target, GetPlayerInterior(carrier));
            SetPlayerVirtualWorld(target, GetPlayerVirtualWorld(carrier));
            SetPlayerPos(target, dropX, dropY, cz + 0.05);
        }
        if (!gPlayer[target][pKnockedDown] && !gFactionPlayer[target][fpCuffed])
        {
            SetPlayerSpecialAction(target, SPECIAL_ACTION_NONE);
            ClearAnimations(target, SYNC_ALL);
        }
    }

    if (!silent)
    {
        if (carrierOnline)
        {
            Hud_SendToast(carrier, "info", "Gendong Warga", "Anda menurunkan warga yang digendong.", 2600);
        }
        if (targetOnline)
        {
            Hud_SendToast(target, "info", "Gendong Warga", "Anda telah diturunkan.", 2600);
        }
    }
    return 1;
}

public OxTarget_StopCarryPublic(playerid)
{
    return OxTarget_StopCarry(playerid, false);
}

public OxTarget_DropCarryHotkey(playerid)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS) return 0;
    if (gOxCarryTarget[playerid] == INVALID_PLAYER_ID && gOxCarryCarrier[playerid] == INVALID_PLAYER_ID)
    {
        return 0; // Hening jika tidak sedang menggendong / digendong
    }
    return OxTarget_StopCarry(playerid, false);
}

static stock bool:OxTarget_StartCarry(carrier, target)
{
    if (carrier < 0 || carrier >= MAX_PLAYERS || target < 0 || target >= MAX_PLAYERS || carrier == target) return false;
    if (!IsPlayerConnected(carrier) || !IsPlayerConnected(target)) return false;
    if (GetPlayerState(carrier) != PLAYER_STATE_ONFOOT || GetPlayerState(target) != PLAYER_STATE_ONFOOT)
    {
        Hud_Notify(carrier, "warning", "Gendong Warga", "Kedua pemain harus sedang berjalan kaki.", 3000);
        return false;
    }
    if (gPlayer[carrier][pKnockedDown] || gFactionPlayer[carrier][fpCuffed])
    {
        Hud_Notify(carrier, "warning", "Gendong Warga", "Anda tidak dapat menggendong dalam kondisi saat ini.", 3000);
        return false;
    }
    if (gOxCarryTarget[carrier] != INVALID_PLAYER_ID || gOxCarryCarrier[carrier] != INVALID_PLAYER_ID)
    {
        Hud_Notify(carrier, "warning", "Gendong Warga", "Anda sedang dalam status menggendong / digendong.", 3000);
        return false;
    }
    if (gOxCarryCarrier[target] != INVALID_PLAYER_ID || gOxCarryTarget[target] != INVALID_PLAYER_ID)
    {
        Hud_Notify(carrier, "warning", "Gendong Warga", "Warga tersebut sedang dalam status gendong.", 3000);
        return false;
    }

    gOxCarryTarget[carrier] = target;
    gOxCarryCarrier[target] = carrier;
    if (gOxCarryTimer[carrier] != -1) KillTimer(gOxCarryTimer[carrier]);
    gOxCarryTimer[carrier] = SetTimerEx("OnOxCarrySyncTick", 150, true, "i", carrier);

    // SPECIAL_ACTION_CARRY memungkinkan pembawa tetap berjalan, berbelok & bergerak bebas tanpa terkunci
    ClearAnimations(carrier, SYNC_ALL);
    SetPlayerSpecialAction(carrier, SPECIAL_ACTION_CARRY);
    ApplyAnimation(target, "BEACH", "Lay_Bac_Loop", 4.1, true, false, false, true, 0, SYNC_ALL);
    OnOxCarrySyncTick(carrier);

    new cName[MAX_PLAYER_NAME + 1], tName[MAX_PLAYER_NAME + 1], msg[160];
    Player_GetRpName(carrier, cName, sizeof(cName));
    Player_GetRpName(target, tName, sizeof(tName));
    format(msg, sizeof(msg), "Anda menggendong %s. Tekan [X], Otot Mata, atau /lepasgendong untuk menurunkan.", tName);
    Hud_SendToast(carrier, "success", "Gendong Warga", msg, 4000);
    format(msg, sizeof(msg), "%s menggendong Anda. Tekan [X] atau /lepasgendong untuk melepaskan diri.", cName);
    Hud_SendToast(target, "info", "Gendong Warga", msg, 4000);
    format(msg, sizeof(msg), "* %s mengangkat dan menggendong %s di bahunya.", cName, tName);
    ChatUi_PushRange(carrier, 16.0, "local", "purple", cName, "RP", msg);
    return true;
}

public OnOxCarrySyncTick(carrierid)
{
    if (carrierid < 0 || carrierid >= MAX_PLAYERS) return 0;
    new target = gOxCarryTarget[carrierid];
    if (target == INVALID_PLAYER_ID || !IsPlayerConnected(carrierid) || !IsPlayerConnected(target)
        || !gPlayer[carrierid][pLoggedIn] || !gPlayer[target][pLoggedIn]
        || GetPlayerState(carrierid) != PLAYER_STATE_ONFOOT || GetPlayerState(target) != PLAYER_STATE_ONFOOT
        || gPlayer[carrierid][pKnockedDown] || gFactionPlayer[carrierid][fpCuffed])
    {
        OxTarget_StopCarry(carrierid, false);
        return 1;
    }

    if (GetPlayerSpecialAction(carrierid) != SPECIAL_ACTION_CARRY)
    {
        SetPlayerSpecialAction(carrierid, SPECIAL_ACTION_CARRY);
    }

    new Float:cx, Float:cy, Float:cz, Float:ca;
    GetPlayerPos(carrierid, cx, cy, cz);
    GetPlayerFacingAngle(carrierid, ca);

    new Float:rightX = floatcos(ca, degrees);
    new Float:rightY = floatsin(ca, degrees);
    new Float:fwdX = -floatsin(ca, degrees);
    new Float:fwdY = floatcos(ca, degrees);

    new Float:tx = cx + (rightX * 0.28) - (fwdX * 0.14);
    new Float:ty = cy + (rightY * 0.28) - (fwdY * 0.14);
    new Float:tz = cz + 0.65;

    SetPlayerInterior(target, GetPlayerInterior(carrierid));
    SetPlayerVirtualWorld(target, GetPlayerVirtualWorld(carrierid));
    SetPlayerPos(target, tx, ty, tz);
    SetPlayerFacingAngle(target, ca + 180.0);

    // Pertahankan pose rebahan pada target
    new tAnim = GetPlayerAnimationIndex(target);
    if (tAnim <= 0)
    {
        ApplyAnimation(target, "BEACH", "Lay_Bac_Loop", 4.1, true, false, false, true, 0, SYNC_ALL);
    }
    return 1;
}

static stock OxTarget_ClearHeadIds(playerid)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS) return;
    new bool:connected = IsPlayerConnected(playerid);
    for (new i = 0; i < gOxHeadIdCount[playerid]; i++)
    {
        if (gOxHeadIdLabels[playerid][i] != PlayerText3D:INVALID_3DTEXT_ID)
        {
            if (connected) DeletePlayer3DTextLabel(playerid, gOxHeadIdLabels[playerid][i]);
            gOxHeadIdLabels[playerid][i] = PlayerText3D:INVALID_3DTEXT_ID;
        }
        gOxHeadIdTargets[playerid][i] = INVALID_PLAYER_ID;
    }
    gOxHeadIdCount[playerid] = 0;
    if (gOxSelfIdLabel[playerid] != PlayerText3D:INVALID_3DTEXT_ID)
    {
        if (connected) DeletePlayer3DTextLabel(playerid, gOxSelfIdLabel[playerid]);
        gOxSelfIdLabel[playerid] = PlayerText3D:INVALID_3DTEXT_ID;
    }
}

static stock OxTarget_UpdateHeadIds(playerid)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS || !IsPlayerConnected(playerid) || !gTargetState[playerid][ptActive]) return;

    new pInt = GetPlayerInterior(playerid);
    new pVw = GetPlayerVirtualWorld(playerid);
    new Float:px, Float:py, Float:pz;
    GetPlayerPos(playerid, px, py, pz);

    // 1. Tampilkan ID diri sendiri di atas kepala sendiri (posisi dunia yang selalu diperbarui)
    if (gOxSelfIdLabel[playerid] != PlayerText3D:INVALID_3DTEXT_ID)
    {
        DeletePlayer3DTextLabel(playerid, gOxSelfIdLabel[playerid]);
        gOxSelfIdLabel[playerid] = PlayerText3D:INVALID_3DTEXT_ID;
    }
    new selfTxt[24];
    format(selfTxt, sizeof(selfTxt), "{F5C842}[ID: %d]", playerid);
    gOxSelfIdLabel[playerid] = CreatePlayer3DTextLabel(
        playerid, selfTxt, 0xF5C842FF, px, py, pz + 1.08,
        OXTARGET_HEAD_ID_RANGE, INVALID_PLAYER_ID, INVALID_VEHICLE_ID, false
    );

    // 2. Hapus label target sekitar yang sudah keluar jarak / disconnect / beda Int/VW
    for (new i = gOxHeadIdCount[playerid] - 1; i >= 0; i--)
    {
        new other = gOxHeadIdTargets[playerid][i];
        new bool:stillValid = false;
        if (other >= 0 && other < MAX_PLAYERS && other != playerid && IsPlayerConnected(other) && gPlayer[other][pLoggedIn])
        {
            if (GetPlayerInterior(other) == pInt && GetPlayerVirtualWorld(other) == pVw)
            {
                new Float:ox, Float:oy, Float:oz;
                GetPlayerPos(other, ox, oy, oz);
                if (GetPlayerDistanceFromPoint(playerid, ox, oy, oz) <= OXTARGET_HEAD_ID_RANGE)
                {
                    stillValid = true;
                }
            }
        }
        if (!stillValid)
        {
            if (gOxHeadIdLabels[playerid][i] != PlayerText3D:INVALID_3DTEXT_ID)
            {
                DeletePlayer3DTextLabel(playerid, gOxHeadIdLabels[playerid][i]);
            }
            new last = gOxHeadIdCount[playerid] - 1;
            if (i != last)
            {
                gOxHeadIdLabels[playerid][i] = gOxHeadIdLabels[playerid][last];
                gOxHeadIdTargets[playerid][i] = gOxHeadIdTargets[playerid][last];
            }
            gOxHeadIdLabels[playerid][last] = PlayerText3D:INVALID_3DTEXT_ID;
            gOxHeadIdTargets[playerid][last] = INVALID_PLAYER_ID;
            gOxHeadIdCount[playerid]--;
        }
    }

    // 3. Tambahkan label untuk pemain sekitar yang belum terpasang (attached ke player -> menempel di atas kepala)
    for (new idx = 0; idx < gConnectedCount && gOxHeadIdCount[playerid] < OXTARGET_MAX_HEAD_IDS; idx++)
    {
        new other = gConnectedPlayers[idx];
        if (other == playerid || !IsPlayerConnected(other) || !gPlayer[other][pLoggedIn]) continue;
        if (GetPlayerInterior(other) != pInt || GetPlayerVirtualWorld(other) != pVw) continue;
        new Float:ox, Float:oy, Float:oz;
        GetPlayerPos(other, ox, oy, oz);
        if (GetPlayerDistanceFromPoint(playerid, ox, oy, oz) > OXTARGET_HEAD_ID_RANGE) continue;

        new bool:exists = false;
        for (new k = 0; k < gOxHeadIdCount[playerid]; k++)
        {
            if (gOxHeadIdTargets[playerid][k] == other) { exists = true; break; }
        }
        if (exists) continue;

        new lblTxt[24];
        format(lblTxt, sizeof(lblTxt), "{38BDF8}[ID: %d]", other);
        new slot = gOxHeadIdCount[playerid];
        gOxHeadIdLabels[playerid][slot] = CreatePlayer3DTextLabel(
            playerid, lblTxt, 0x38BDF8FF, 0.0, 0.0, 0.45,
            OXTARGET_HEAD_ID_RANGE, other, INVALID_VEHICLE_ID, false
        );
        gOxHeadIdTargets[playerid][slot] = other;
        gOxHeadIdCount[playerid]++;
    }
}

stock OxTarget_OnPlayerDisconnect(playerid)
{
    OxTarget_ClearHeadIds(playerid);
    OxTarget_StopCarry(playerid, true);
    gOxCashTargetPid[playerid] = INVALID_PLAYER_ID;
    gOxCashTargetCharId[playerid] = 0;
    gOxCashAmount[playerid] = 0;
    gOxCashBusy[playerid] = false;
    OxTarget_ResetState(playerid);
    gTargetState[playerid][ptReopenCooldownTick] = 0;
    return 1;
}

stock OxTarget_OnPlayerDeath(playerid)
{
    OxTarget_ClearHeadIds(playerid);
    OxTarget_StopCarry(playerid, false);
    OxTarget_ForceClose(playerid);
    return 1;
}

public OxTarget_ForceClose(playerid)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS) return 0;
    OxTarget_ClearHeadIds(playerid);
    OxTarget_ResetState(playerid);
    gTargetState[playerid][ptReopenCooldownTick] = GetTickCount() + 600;
    if (IsPlayerConnected(playerid) && gPlayer[playerid][pOxTargetOpen])
    {
        CEF_FocusBrowser(playerid, BROWSER_ID_OXTARGET, false);
        CEF_SetBrowserVisible(playerid, BROWSER_ID_OXTARGET, false);
        CEF_EmitEvent(playerid, BROWSER_ID_OXTARGET, "target:leftTarget");
        CEF_EmitEvent(playerid, BROWSER_ID_OXTARGET, "target:focus", CEF_INT(0));
        CEF_EmitEvent(playerid, BROWSER_ID_OXTARGET, "target:visible", CEF_INT(0));
        CallLocalFunction("Hud_ForceHideHelpText", "i", playerid);
        CefBridge_SyncEscapeCapture(playerid);
    }
    return 1;
}

stock bool:OxTarget_IsActive(playerid)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS) return false;
    return (gTargetState[playerid][ptActive] || gTargetState[playerid][ptFocused]);
}

public OxTarget_IsActivePublic(playerid)
{
    return OxTarget_IsActive(playerid) ? 1 : 0;
}

stock bool:OxTarget_IsFocused(playerid)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS) return false;
    return gTargetState[playerid][ptFocused];
}

// Uji tabrakan garis bidikan kamera (Ray) terhadap Vertical Capsule/Cylinder (Hitbox) target.
// Mengikuti bentuk vertikal objek/karakter (rentang Z [zMin..zMax] dan radius horizontal ketat):
//   1. Cari titik terdekat pada sinar kamera secara horizontal (XY) ke sumbu vertikal (tx, ty).
//   2. Evaluasi tinggi Z sinar pada titik tersebut dan clamp ke [zMin, zMax].
//   3. Hitung proyeksi ulang t dan jarak tegak lurus d_perp terhadap titik segmen terdekat.
//   4. Lolos hanya jika di depan kamera (t > 0.1), dalam jangkauan kamera, dan d_perp <= radius.
static stock bool:OxTarget_RayHitsCylinder(
    Float:cx, Float:cy, Float:cz,
    Float:fx, Float:fy, Float:fz,
    Float:tx, Float:ty, Float:zMin, Float:zMax,
    Float:radius, Float:maxPlayerDist,
    &Float:outScore)
{
    new Float:xyLenSq = (fx * fx) + (fy * fy);
    new Float:tHoriz = 0.0;
    if (xyLenSq > 0.0001)
    {
        tHoriz = (((tx - cx) * fx) + ((ty - cy) * fy)) / xyLenSq;
    }
    else
    {
        if (floatabs(fz) < 0.0001) return false;
        tHoriz = (((zMin + zMax) * 0.5) - cz) / fz;
    }

    if (tHoriz <= 0.1 || tHoriz > (maxPlayerDist + 6.0))
    {
        return false; // target berada di belakang kamera atau terlalu jauh dari kamera
    }

    new Float:zAtRay = cz + (tHoriz * fz);
    if (zAtRay < zMin) zAtRay = zMin;
    else if (zAtRay > zMax) zAtRay = zMax;

    new Float:lx = tx - cx;
    new Float:ly = ty - cy;
    new Float:lz = zAtRay - cz;

    new Float:t = (lx * fx) + (ly * fy) + (lz * fz);
    if (t <= 0.1 || t > (maxPlayerDist + 6.0))
    {
        return false;
    }

    new Float:lenSq = (lx * lx) + (ly * ly) + (lz * lz);
    new Float:perpSq = lenSq - (t * t);
    if (perpSq < 0.0) perpSq = 0.0;

    new Float:radSq = radius * radius;
    if (perpSq > radSq)
    {
        return false; // titik mata di tengah layar tidak menabrak badan/marker target
    }

    outScore = (radius > 0.001) ? (floatsqroot(perpSq) / radius) : 0.0;
    return true;
}

static stock OxTarget_AddOption(playerid, json[], maxLen, const action[], const label[], const icon[], targetId, Float:maxDist, bool:keepOpen = false)
{
    new idx = gTargetState[playerid][ptOptCount];
    if (idx >= OXTARGET_MAX_PLAYER_OPTS) return 0;

    new optId = idx + 1;
    gTargetOpts[playerid][idx][oxOptId] = optId;
    format(gTargetOpts[playerid][idx][oxOptAction], 24, "%s", action);
    gTargetOpts[playerid][idx][oxOptTargetId] = targetId;
    gTargetOpts[playerid][idx][oxOptMaxDist] = maxDist;
    gTargetOpts[playerid][idx][oxOptKeepOpen] = keepOpen;
    gTargetState[playerid][ptOptCount]++;

    new escLabel[96], entry[240];
    Lifestyle_EscapeJson(label, escLabel, sizeof(escLabel));
    if (keepOpen)
    {
        format(entry, sizeof(entry),
            "%s{\"id\":%d,\"label\":\"%s\",\"icon\":\"%s\",\"keepOpen\":true}",
            (idx > 0) ? "," : "", optId, escLabel, icon);
    }
    else
    {
        format(entry, sizeof(entry),
            "%s{\"id\":%d,\"label\":\"%s\",\"icon\":\"%s\"}",
            (idx > 0) ? "," : "", optId, escLabel, icon);
    }
    if (strlen(json) + strlen(entry) + 8 >= maxLen) return 0;
    strcat(json, entry, maxLen);
    return 1;
}

// 0 = motor/sepeda/tanpa pintu, 1 = mobil 2 pintu, 2 = mobil 4 pintu
static stock OxTarget_GetVehDoorLayout(modelid)
{
    switch (modelid)
    {
        case 448, 461, 462, 463, 468, 471, 481, 509, 510, 521, 522, 523, 581, 586,
             430, 446, 452, 453, 454, 472, 473, 484, 493, 595, 539:
            return 0;
        case 401, 402, 410, 411, 412, 415, 419, 422, 424, 429, 434, 436, 439, 451,
             474, 475, 477, 478, 480, 489, 491, 494, 495, 496, 500, 502, 503, 505,
             506, 517, 518, 526, 527, 533, 534, 535, 536, 541, 542, 543, 545, 549,
             554, 555, 558, 559, 562, 565, 567, 575, 576, 587, 589, 600, 602, 603,
             413, 414, 423, 440, 455, 456, 459, 482, 498, 499, 514, 515, 524, 578, 609:
            return 1;
    }
    new Float:rx, Float:ry, Float:rz;
    GetVehicleModelInfo(modelid, VEHICLE_MODEL_INFO_REARSEAT, rx, ry, rz);
    if (rx == 0.0 && ry == 0.0 && rz == 0.0)
    {
        return 1;
    }
    return 2;
}

// Konversi offset lokal kendaraan (+X=kanan, +Y=depan, +Z=atas) ke koordinat dunia
static stock OxTarget_VehLocalToWorld(
    Float:vx, Float:vy, Float:vz, Float:va,
    Float:lx, Float:ly, Float:lz,
    &Float:wx, &Float:wy, &Float:wz)
{
    new Float:cosA = floatcos(va, degrees);
    new Float:sinA = floatsin(va, degrees);
    wx = vx + (lx * cosA) - (ly * sinA);
    wy = vy + (lx * sinA) + (ly * cosA);
    wz = vz + lz;
}

// Raycast per-bagian kendaraan: Kap Mesin, Bagasi, Pintu FL/FR/RL/RR, dan fallback Bodi Umum
static stock bool:OxTarget_ScanVehiclePart(
    Float:cx, Float:cy, Float:cz,
    Float:fx, Float:fy, Float:fz,
    vehicleid,
    &outPart, &Float:outScore)
{
    new modelid = GetVehicleModel(vehicleid);
    if (modelid < 400) return false;

    new Float:vx, Float:vy, Float:vz, Float:va;
    GetVehiclePos(vehicleid, vx, vy, vz);
    GetVehicleZAngle(vehicleid, va);

    new Float:sx, Float:sy, Float:sz;
    GetVehicleModelInfo(modelid, VEHICLE_MODEL_INFO_SIZE, sx, sy, sz);
    if (sx < 0.6) sx = 2.0;
    if (sy < 1.0) sy = 4.4;
    if (sz < 0.6) sz = 1.5;

    new layout = OxTarget_GetVehDoorLayout(modelid);
    if (layout == 0 || sx < 1.15)
    {
        // Motor / sepeda / kapal: hanya hitbox bodi umum ketat
        new Float:bikeRad = (sx * 0.55 > 0.72) ? 0.72 : (sx * 0.55);
        if (bikeRad < 0.45) bikeRad = 0.45;
        if (OxTarget_RayHitsCylinder(cx, cy, cz, fx, fy, fz, vx, vy, vz - 0.45, vz + (sz * 0.60), bikeRad, OXTARGET_RAY_VEH_DIST, outScore))
        {
            outPart = OXTARGET_VEH_PART_BODY;
            return true;
        }
        return false;
    }

    new Float:fxSeat, Float:fySeat, Float:fzSeat;
    GetVehicleModelInfo(modelid, VEHICLE_MODEL_INFO_FRONTSEAT, fxSeat, fySeat, fzSeat);
    new Float:rxSeat, Float:rySeat, Float:rzSeat;
    GetVehicleModelInfo(modelid, VEHICLE_MODEL_INFO_REARSEAT, rxSeat, rySeat, rzSeat);

    new Float:halfW = sx * 0.48;
    new Float:halfL = sy * 0.46;
    new Float:halfH = sz * 0.45;
    new Float:capRad = (halfW * 0.82 < 0.72) ? (halfW * 0.82) : 0.72;
    if (capRad < 0.45) capRad = 0.45;

    new Float:doorX = (fxSeat > 0.2) ? (fxSeat + 0.38) : halfW;
    if (doorX > halfW + 0.12) doorX = halfW + 0.05;
    new Float:frontDoorY = (fySeat != 0.0) ? fySeat : (halfL * 0.12);
    new Float:rearDoorY = (rySeat != 0.0) ? rySeat : -(halfL * 0.24);
    new Float:doorRad = 0.52;

    new bool:hitAny = false;
    new bestPart = OXTARGET_VEH_PART_BODY;
    new Float:bestSc = 999.0;
    new Float:sc = 0.0;
    new Float:wx, Float:wy, Float:wz;

    // 1. Kap Mesin (Depan / +Y)
    OxTarget_VehLocalToWorld(vx, vy, vz, va, 0.0, halfL * 0.82, 0.0, wx, wy, wz);
    if (OxTarget_RayHitsCylinder(cx, cy, cz, fx, fy, fz, wx, wy, wz - 0.30, wz + (halfH * 0.72), capRad, OXTARGET_RAY_VEH_DIST, sc))
    {
        if (sc < bestSc) { bestSc = sc; bestPart = OXTARGET_VEH_PART_BONNET; hitAny = true; }
    }

    // 2. Bagasi (Belakang / -Y)
    OxTarget_VehLocalToWorld(vx, vy, vz, va, 0.0, -(halfL * 0.82), 0.0, wx, wy, wz);
    if (OxTarget_RayHitsCylinder(cx, cy, cz, fx, fy, fz, wx, wy, wz - 0.30, wz + (halfH * 0.78), capRad, OXTARGET_RAY_VEH_DIST, sc))
    {
        if (sc < bestSc) { bestSc = sc; bestPart = OXTARGET_VEH_PART_BOOT; hitAny = true; }
    }

    // 3. Pintu Depan Kiri (-X) & Kanan (+X)
    OxTarget_VehLocalToWorld(vx, vy, vz, va, -doorX, frontDoorY, 0.0, wx, wy, wz);
    if (OxTarget_RayHitsCylinder(cx, cy, cz, fx, fy, fz, wx, wy, wz - 0.35, wz + (halfH * 0.88), doorRad, OXTARGET_RAY_VEH_DIST, sc))
    {
        if (sc < bestSc) { bestSc = sc; bestPart = OXTARGET_VEH_PART_DOOR_FL; hitAny = true; }
    }

    OxTarget_VehLocalToWorld(vx, vy, vz, va, doorX, frontDoorY, 0.0, wx, wy, wz);
    if (OxTarget_RayHitsCylinder(cx, cy, cz, fx, fy, fz, wx, wy, wz - 0.35, wz + (halfH * 0.88), doorRad, OXTARGET_RAY_VEH_DIST, sc))
    {
        if (sc < bestSc) { bestSc = sc; bestPart = OXTARGET_VEH_PART_DOOR_FR; hitAny = true; }
    }

    // 4. Pintu Belakang Kiri & Kanan (khusus kendaraan 4 pintu)
    if (layout == 2)
    {
        OxTarget_VehLocalToWorld(vx, vy, vz, va, -doorX, rearDoorY, 0.0, wx, wy, wz);
        if (OxTarget_RayHitsCylinder(cx, cy, cz, fx, fy, fz, wx, wy, wz - 0.35, wz + (halfH * 0.88), doorRad, OXTARGET_RAY_VEH_DIST, sc))
        {
            if (sc < bestSc) { bestSc = sc; bestPart = OXTARGET_VEH_PART_DOOR_RL; hitAny = true; }
        }

        OxTarget_VehLocalToWorld(vx, vy, vz, va, doorX, rearDoorY, 0.0, wx, wy, wz);
        if (OxTarget_RayHitsCylinder(cx, cy, cz, fx, fy, fz, wx, wy, wz - 0.35, wz + (halfH * 0.88), doorRad, OXTARGET_RAY_VEH_DIST, sc))
        {
            if (sc < bestSc) { bestSc = sc; bestPart = OXTARGET_VEH_PART_DOOR_RR; hitAny = true; }
        }
    }

    // 5. Fallback Bodi Umum (penalti skor +0.65 agar bagian spesifik selalu menang bila tersentuh sinar)
    if (!hitAny)
    {
        new Float:bodyRad = (halfW < 0.95) ? halfW : 0.95;
        if (OxTarget_RayHitsCylinder(cx, cy, cz, fx, fy, fz, vx, vy, vz - 0.40, vz + halfH, bodyRad, OXTARGET_RAY_VEH_DIST, sc))
        {
            bestSc = sc + 0.65;
            bestPart = OXTARGET_VEH_PART_BODY;
            hitAny = true;
        }
    }

    if (!hitAny) return false;
    outPart = bestPart;
    outScore = bestSc;
    return true;
}

static stock OxTarget_ScanCamera(playerid)
{
    if (!IsPlayerConnected(playerid) || !gTargetState[playerid][ptActive] || !gPlayer[playerid][pOxTargetOpen]) return 0;
    if (gTargetState[playerid][ptFocused]) return 0; // saat kursor aktif, kunci daftar opsi agar stabil untuk diklik

    new Float:cx, Float:cy, Float:cz, Float:fx, Float:fy, Float:fz;
    GetPlayerCameraPos(playerid, cx, cy, cz);
    GetPlayerCameraFrontVector(playerid, fx, fy, fz);

    // Normalisasi front vector kamera untuk presisi proyeksi raycast
    new Float:fLen = floatsqroot((fx * fx) + (fy * fy) + (fz * fz));
    if (fLen < 0.001) return 0;
    fx /= fLen;
    fy /= fLen;
    fz /= fLen;

    new pInt = GetPlayerInterior(playerid);
    new pVw = GetPlayerVirtualWorld(playerid);
    new fid = gPlayer[playerid][pFactionId];
    new bool:onDuty = gFactionPlayer[playerid][fpDuty];

    // Pilih 1 target terbaik (skor d_perp/radius terkecil) yang benar-benar ditembus
    // sinar titik mata kamera dalam jarak interaksi maksimal.
    new E_OXTARGET_TYPE:bestType = TARGET_TYPE_NONE;
    new bestId = -1;
    new bestSubPart = 0;
    new Float:bestScore = 999.0;
    new Float:score = 0.0;

    // 1. Warga / Pemain dalam bidikan kamera (capsule ketat: radius 0.42m, kaki-hingga-kepala)
    for (new idx = 0; idx < gConnectedCount; idx++)
    {
        new other = gConnectedPlayers[idx];
        if (other == playerid || !IsPlayerConnected(other) || !gPlayer[other][pLoggedIn]) continue;
        if (GetPlayerInterior(other) != pInt || GetPlayerVirtualWorld(other) != pVw) continue;
        new Float:tx, Float:ty, Float:tz;
        GetPlayerPos(other, tx, ty, tz);
        if (GetPlayerDistanceFromPoint(playerid, tx, ty, tz) > OXTARGET_RAY_PLAYER_DIST) continue;
        if (OxTarget_RayHitsCylinder(cx, cy, cz, fx, fy, fz, tx, ty, tz - 0.90, tz + 0.90, OXTARGET_RAY_PLAYER_RAD, OXTARGET_RAY_PLAYER_DIST, score))
        {
            if (score < bestScore)
            {
                bestScore = score;
                bestType = TARGET_TYPE_GLOBAL_PLAYER;
                bestId = other;
                bestSubPart = 0;
            }
        }
    }

    // 2. Kendaraan dalam bidikan kamera (per-bagian: Pintu FL/FR/RL/RR, Bagasi, Kap Mesin)
    for (new v = 1; v < MAX_VEHICLES; v++)
    {
        if (GetVehicleModel(v) == 0 || GetVehicleVirtualWorld(v) != pVw) continue;
        new Float:vx, Float:vy, Float:vz;
        GetVehiclePos(v, vx, vy, vz);
        if (GetPlayerDistanceFromPoint(playerid, vx, vy, vz) > (OXTARGET_RAY_VEH_DIST + 1.2)) continue;
        new part = OXTARGET_VEH_PART_BODY;
        if (OxTarget_ScanVehiclePart(cx, cy, cz, fx, fy, fz, v, part, score))
        {
            if (score < bestScore)
            {
                bestScore = score;
                bestType = TARGET_TYPE_GLOBAL_VEHICLE;
                bestId = v;
                bestSubPart = part;
            }
        }
    }

    // 3. Zona Layanan Dunia — seluruhnya wajib ditembus sinar titik mata tepat di objek/penanda lingkaran kecil
    // 1=Bank, 2=Payday, 3=ATM, 4=Showroom, 5=Garage, 6=Shop, 7=Duty, 8=Disnaker, 9=Batu Tambang, 10=Cuci Batu, 11=Lebur Batu
    if (pInt == 0 && pVw == 0)
    {
        // 3a. Kantor Bank (Teller 1 & 2 — tepat di penanda lingkaran kecil)
        new bCount = Atm_GetBankBranchCount();
        for (new i = 0; i < bCount; i++)
        {
            new Float:bx, Float:by, Float:bz;
            if (!Atm_GetBankBranchPos(i, bx, by, bz)) continue;
            if (GetPlayerDistanceFromPoint(playerid, bx, by, bz) > OXTARGET_RAY_BANK_DIST) continue;
            if (OxTarget_RayHitsCylinder(cx, cy, cz, fx, fy, fz, bx, by, bz - 0.90, bz + 0.35, OXTARGET_RAY_BANK_RAD, OXTARGET_RAY_BANK_DIST, score))
            {
                if (score < bestScore)
                {
                    bestScore = score;
                    bestType = TARGET_TYPE_ZONE;
                    bestId = 1;
                }
            }
        }

        // 3b. Loket Payday Balai Kota
        if (GetPlayerDistanceFromPoint(playerid, ECON_PAYDAY_POINT_X, ECON_PAYDAY_POINT_Y, ECON_PAYDAY_POINT_Z) <= OXTARGET_RAY_PAYDAY_DIST)
        {
            if (OxTarget_RayHitsCylinder(cx, cy, cz, fx, fy, fz,
                ECON_PAYDAY_POINT_X, ECON_PAYDAY_POINT_Y, ECON_PAYDAY_POINT_Z - 0.90, ECON_PAYDAY_POINT_Z + 0.35,
                OXTARGET_RAY_PAYDAY_RAD, OXTARGET_RAY_PAYDAY_DIST, score))
            {
                if (score < bestScore)
                {
                    bestScore = score;
                    bestType = TARGET_TYPE_ZONE;
                    bestId = 2;
                }
            }
        }

        // 3c. Showroom Kendaraan
        if (GetPlayerDistanceFromPoint(playerid, VEH_SHOWROOM_X, VEH_SHOWROOM_Y, VEH_SHOWROOM_Z) <= OXTARGET_RAY_SHOWROOM_DIST)
        {
            if (OxTarget_RayHitsCylinder(cx, cy, cz, fx, fy, fz,
                VEH_SHOWROOM_X, VEH_SHOWROOM_Y, VEH_SHOWROOM_Z - 0.90, VEH_SHOWROOM_Z + 0.35,
                OXTARGET_RAY_SHOWROOM_RAD, OXTARGET_RAY_SHOWROOM_DIST, score))
            {
                if (score < bestScore)
                {
                    bestScore = score;
                    bestType = TARGET_TYPE_ZONE;
                    bestId = 4;
                }
            }
        }

        // 3d. Panel Duty Faksi (hanya milik faksi pemain — tepat di penanda lingkaran kecil)
        if (fid >= 1 && fid <= FACTION_MAX_ID && gFactions[fid][fdActive]
            && GetPlayerDistanceFromPoint(playerid, gFactions[fid][fdDutyX], gFactions[fid][fdDutyY], gFactions[fid][fdDutyZ]) <= OXTARGET_RAY_DUTY_DIST)
        {
            if (OxTarget_RayHitsCylinder(cx, cy, cz, fx, fy, fz,
                gFactions[fid][fdDutyX], gFactions[fid][fdDutyY],
                gFactions[fid][fdDutyZ] - 0.90, gFactions[fid][fdDutyZ] + 0.35,
                OXTARGET_RAY_DUTY_RAD, OXTARGET_RAY_DUTY_DIST, score))
            {
                if (score < bestScore)
                {
                    bestScore = score;
                    bestType = TARGET_TYPE_ZONE;
                    bestId = 7;
                }
            }
        }

        // 3e. Kantor Disnaker (tepat di penanda lingkaran kecil)
        if (GetPlayerDistanceFromPoint(playerid, JOB_DISNAKER_X, JOB_DISNAKER_Y, JOB_DISNAKER_Z) <= OXTARGET_RAY_DISNAKER_DIST)
        {
            if (OxTarget_RayHitsCylinder(cx, cy, cz, fx, fy, fz,
                JOB_DISNAKER_X, JOB_DISNAKER_Y, JOB_DISNAKER_Z - 0.90, JOB_DISNAKER_Z + 0.35,
                OXTARGET_RAY_DISNAKER_RAD, OXTARGET_RAY_DISNAKER_DIST, score))
            {
                if (score < bestScore)
                {
                    bestScore = score;
                    bestType = TARGET_TYPE_ZONE;
                    bestId = 8;
                }
            }
        }

        // 3f. Kerja Tambang — Tungku Peleburan (Cuci Batu kini memakai Area Polygon + Tombol E)
        for (new i = 0; i < JOB_MINER_LEBUR_COUNT; i++)
        {
            if (GetPlayerDistanceFromPoint(playerid, gMinerLeburCoords[i][0], gMinerLeburCoords[i][1], gMinerLeburCoords[i][2]) > OXTARGET_RAY_LEBUR_DIST) continue;
            if (OxTarget_RayHitsCylinder(cx, cy, cz, fx, fy, fz,
                gMinerLeburCoords[i][0], gMinerLeburCoords[i][1],
                gMinerLeburCoords[i][2] - 0.90, gMinerLeburCoords[i][2] + 0.45,
                OXTARGET_RAY_LEBUR_RAD, OXTARGET_RAY_LEBUR_DIST, score))
            {
                if (score < bestScore)
                {
                    bestScore = score;
                    bestType = TARGET_TYPE_ZONE;
                    bestId = 11;
                }
            }
        }
    }

    // 3g. Kerja Tambang — Batu Tambang di Interior 10 (objek batu fisik + ring marker)
    if (pInt == 10)
    {
        for (new i = 0; i < JOB_MINER_STONE_COUNT; i++)
        {
            if (GetPlayerDistanceFromPoint(playerid, gMinerStoneCoords[i][0], gMinerStoneCoords[i][1], gMinerStoneCoords[i][2]) > OXTARGET_RAY_STONE_DIST) continue;
            if (OxTarget_RayHitsCylinder(cx, cy, cz, fx, fy, fz,
                gMinerStoneCoords[i][0], gMinerStoneCoords[i][1],
                gMinerStoneCoords[i][2] - 0.85, gMinerStoneCoords[i][2] + 0.70,
                OXTARGET_RAY_STONE_RAD, OXTARGET_RAY_STONE_DIST, score))
            {
                if (score < bestScore)
                {
                    bestScore = score;
                    bestType = TARGET_TYPE_ZONE;
                    bestId = 9;
                }
            }
        }
    }

    // 3h. Mesin ATM (hitbox fisik ketat radius 0.48m, tinggi kabinet mesin)
    for (new i = 0; i < ECON_MAX_ATMS; i++)
    {
        if (!gAtms[i][atmUsed]) continue;
        if (gAtms[i][atmInterior] != pInt || gAtms[i][atmVw] != pVw) continue;
        if (GetPlayerDistanceFromPoint(playerid, gAtms[i][atmX], gAtms[i][atmY], gAtms[i][atmZ]) > OXTARGET_RAY_ATM_DIST) continue;
        if (OxTarget_RayHitsCylinder(cx, cy, cz, fx, fy, fz,
            gAtms[i][atmX], gAtms[i][atmY], gAtms[i][atmZ] - 0.05, gAtms[i][atmZ] + 1.45,
            OXTARGET_RAY_ATM_RAD, OXTARGET_RAY_ATM_DIST, score))
        {
            if (score < bestScore)
            {
                bestScore = score;
                bestType = TARGET_TYPE_ZONE;
                bestId = 3;
            }
        }
    }

    // 3i. Garasi Umum (tepat di penanda lingkaran kecil)
    for (new i = 0; i < gPublicGarageCount; i++)
    {
        if (!gPublicGarages[i][pgActive]) continue;
        if (gPublicGarages[i][pgInterior] != pInt || gPublicGarages[i][pgVirtualWorld] != pVw) continue;
        if (GetPlayerDistanceFromPoint(playerid, gPublicGarages[i][pgPosX], gPublicGarages[i][pgPosY], gPublicGarages[i][pgPosZ]) > OXTARGET_RAY_GARAGE_DIST) continue;
        if (OxTarget_RayHitsCylinder(cx, cy, cz, fx, fy, fz,
            gPublicGarages[i][pgPosX], gPublicGarages[i][pgPosY],
            gPublicGarages[i][pgPosZ] - 0.90, gPublicGarages[i][pgPosZ] + 0.35,
            OXTARGET_RAY_GARAGE_RAD, OXTARGET_RAY_GARAGE_DIST, score))
        {
            if (score < bestScore)
            {
                bestScore = score;
                bestType = TARGET_TYPE_ZONE;
                bestId = 5;
            }
        }
    }

    // 3j. Toko / Warung (tepat di penanda lingkaran kecil)
    for (new i = 0; i < INV_MAX_SHOPS; i++)
    {
        if (!gShops[i][shActive]) continue;
        if (gShops[i][shInterior] != pInt || gShops[i][shVirtualWorld] != pVw) continue;
        if (GetPlayerDistanceFromPoint(playerid, gShops[i][shPosX], gShops[i][shPosY], gShops[i][shPosZ]) > OXTARGET_RAY_SHOP_DIST) continue;
        if (OxTarget_RayHitsCylinder(cx, cy, cz, fx, fy, fz,
            gShops[i][shPosX], gShops[i][shPosY],
            gShops[i][shPosZ] - 0.90, gShops[i][shPosZ] + 0.35,
            OXTARGET_RAY_SHOP_RAD, OXTARGET_RAY_SHOP_DIST, score))
        {
            if (score < bestScore)
            {
                bestScore = score;
                bestType = TARGET_TYPE_ZONE;
                bestId = 6;
                bestSubPart = 0;
            }
        }
    }

    // 3k. Kantor Asuransi Kendaraan — Hitbox Fisik NPC Asuransi (karakter)
    for (new i = 0; i < gInsuranceOfficeCount; i++)
    {
        if (!gInsuranceOffices[i][ioActive]) continue;
        if (gInsuranceOffices[i][ioInterior] != pInt || gInsuranceOffices[i][ioVirtualWorld] != pVw) continue;
        if (GetPlayerDistanceFromPoint(playerid, gInsuranceOffices[i][ioPosX], gInsuranceOffices[i][ioPosY], gInsuranceOffices[i][ioPosZ]) > OXTARGET_RAY_NPC_DIST) continue;
        if (OxTarget_RayHitsCylinder(cx, cy, cz, fx, fy, fz,
            gInsuranceOffices[i][ioPosX], gInsuranceOffices[i][ioPosY],
            gInsuranceOffices[i][ioPosZ] - 0.90, gInsuranceOffices[i][ioPosZ] + 0.90,
            OXTARGET_RAY_NPC_RAD, OXTARGET_RAY_NPC_DIST, score))
        {
            if (score < bestScore) { bestScore = score; bestType = TARGET_TYPE_ZONE; bestId = 12; bestSubPart = i; }
        }
    }

    // 3l. Loker Penyimpanan Pribadi / Umum (ring marker biru)
    for (new i = 0; i < INV_MAX_STORAGES; i++)
    {
        if (!gStorages[i][stActive]) continue;
        if (gStorages[i][stInterior] != pInt || gStorages[i][stVirtualWorld] != pVw) continue;
        if (GetPlayerDistanceFromPoint(playerid, gStorages[i][stPosX], gStorages[i][stPosY], gStorages[i][stPosZ]) > OXTARGET_RAY_LOKER_DIST) continue;
        if (OxTarget_RayHitsCylinder(cx, cy, cz, fx, fy, fz,
            gStorages[i][stPosX], gStorages[i][stPosY],
            gStorages[i][stPosZ] - 0.90, gStorages[i][stPosZ] + 0.35,
            OXTARGET_RAY_LOKER_RAD, OXTARGET_RAY_LOKER_DIST, score))
        {
            if (score < bestScore) { bestScore = score; bestType = TARGET_TYPE_ZONE; bestId = 13; bestSubPart = i; }
        }
    }

    // 3m. 8 Kios Pasar Kota (ring marker biru)
    for (new i = 0; i < gPasarPointCount; i++)
    {
        if (!gPasarPoints[i][ppActive]) continue;
        if (gPasarPoints[i][ppInterior] != pInt || gPasarPoints[i][ppVirtualWorld] != pVw) continue;
        if (GetPlayerDistanceFromPoint(playerid, gPasarPoints[i][ppPosX], gPasarPoints[i][ppPosY], gPasarPoints[i][ppPosZ]) > OXTARGET_RAY_PASAR_DIST) continue;
        if (OxTarget_RayHitsCylinder(cx, cy, cz, fx, fy, fz,
            gPasarPoints[i][ppPosX], gPasarPoints[i][ppPosY],
            gPasarPoints[i][ppPosZ] - 0.90, gPasarPoints[i][ppPosZ] + 0.35,
            OXTARGET_RAY_PASAR_RAD, OXTARGET_RAY_PASAR_DIST, score))
        {
            if (score < bestScore) { bestScore = score; bestType = TARGET_TYPE_ZONE; bestId = 14; bestSubPart = i; }
        }
    }

    // 3n. Zona Outdoor (int 0, vw 0): Kemas Kayu, Brankas Faksi, Toko Komponen, Pasar Gelap, Tebang Pohon, Depot Kurir, Olah Kanabis, Mixer Uranium
    if (pInt == 0 && pVw == 0)
    {
        // Pengolahan / Kemas Kayu (ring marker hijau)
        for (new i = 0; i < JOB_LUMBER_PROC_COUNT; i++)
        {
            if (GetPlayerDistanceFromPoint(playerid, gLumberProcCoords[i][0], gLumberProcCoords[i][1], gLumberProcCoords[i][2]) > OXTARGET_RAY_LPROC_DIST) continue;
            if (OxTarget_RayHitsCylinder(cx, cy, cz, fx, fy, fz,
                gLumberProcCoords[i][0], gLumberProcCoords[i][1],
                gLumberProcCoords[i][2] - 0.90, gLumberProcCoords[i][2] + 0.40,
                OXTARGET_RAY_LPROC_RAD, OXTARGET_RAY_LPROC_DIST, score))
            {
                if (score < bestScore) { bestScore = score; bestType = TARGET_TYPE_ZONE; bestId = 15; bestSubPart = i; }
            }
        }

        // Brankas Faksi (ring marker biru — khusus anggota faksi pemiliknya)
        if (fid >= 1 && fid <= FACTION_MAX_ID && gFactions[fid][fdActive]
            && GetPlayerDistanceFromPoint(playerid, gFactions[fid][fdBrankasX], gFactions[fid][fdBrankasY], gFactions[fid][fdBrankasZ]) <= OXTARGET_RAY_BRANKAS_DIST)
        {
            if (OxTarget_RayHitsCylinder(cx, cy, cz, fx, fy, fz,
                gFactions[fid][fdBrankasX], gFactions[fid][fdBrankasY],
                gFactions[fid][fdBrankasZ] - 0.90, gFactions[fid][fdBrankasZ] + 0.35,
                OXTARGET_RAY_BRANKAS_RAD, OXTARGET_RAY_BRANKAS_DIST, score))
            {
                if (score < bestScore) { bestScore = score; bestType = TARGET_TYPE_ZONE; bestId = 16; bestSubPart = fid; }
            }
        }

        // Toko Komponen Bengkel (ring marker biru)
        if (GetPlayerDistanceFromPoint(playerid, FACTION_COMP_STORE_X, FACTION_COMP_STORE_Y, FACTION_COMP_STORE_Z) <= OXTARGET_RAY_COMP_DIST)
        {
            if (OxTarget_RayHitsCylinder(cx, cy, cz, fx, fy, fz,
                FACTION_COMP_STORE_X, FACTION_COMP_STORE_Y, FACTION_COMP_STORE_Z - 0.90, FACTION_COMP_STORE_Z + 0.35,
                OXTARGET_RAY_COMP_RAD, OXTARGET_RAY_COMP_DIST, score))
            {
                if (score < bestScore) { bestScore = score; bestType = TARGET_TYPE_ZONE; bestId = 17; bestSubPart = 0; }
            }
        }

        // Pasar Gelap (ring marker hijau)
        if (GetPlayerDistanceFromPoint(playerid, CRIME_BLACKMARKET_X, CRIME_BLACKMARKET_Y, CRIME_BLACKMARKET_Z) <= OXTARGET_RAY_BM_DIST)
        {
            if (OxTarget_RayHitsCylinder(cx, cy, cz, fx, fy, fz,
                CRIME_BLACKMARKET_X, CRIME_BLACKMARKET_Y, CRIME_BLACKMARKET_Z - 0.90, CRIME_BLACKMARKET_Z + 0.35,
                OXTARGET_RAY_BM_RAD, OXTARGET_RAY_BM_DIST, score))
            {
                if (score < bestScore) { bestScore = score; bestType = TARGET_TYPE_ZONE; bestId = 18; bestSubPart = 0; }
            }
        }

        // Tebang Pohon / Tukang Kayu (hitbox fisik full pohon: z-0.90 s.d. z+3.80, radius 0.85m)
        for (new i = 0; i < JOB_LUMBER_TREE_COUNT; i++)
        {
            if (GetPlayerDistanceFromPoint(playerid, gLumberTreeCoords[i][0], gLumberTreeCoords[i][1], gLumberTreeCoords[i][2]) > OXTARGET_RAY_TREE_DIST) continue;
            if (OxTarget_RayHitsCylinder(cx, cy, cz, fx, fy, fz,
                gLumberTreeCoords[i][0], gLumberTreeCoords[i][1],
                gLumberTreeCoords[i][2] - 0.90, gLumberTreeCoords[i][2] + 3.80,
                OXTARGET_RAY_TREE_RAD, OXTARGET_RAY_TREE_DIST, score))
            {
                if (score < bestScore) { bestScore = score; bestType = TARGET_TYPE_ZONE; bestId = 21; bestSubPart = i; }
            }
        }

        // Depot Kurir Paket (hitbox fisik full area van/depot)
        if (GetPlayerDistanceFromPoint(playerid, JOB_DELIVERY_DEPOT_X, JOB_DELIVERY_DEPOT_Y, JOB_DELIVERY_DEPOT_Z) <= OXTARGET_RAY_DELIV_DIST)
        {
            if (OxTarget_RayHitsCylinder(cx, cy, cz, fx, fy, fz,
                JOB_DELIVERY_DEPOT_X, JOB_DELIVERY_DEPOT_Y, JOB_DELIVERY_DEPOT_Z - 0.60, JOB_DELIVERY_DEPOT_Z + 1.45,
                OXTARGET_RAY_DELIV_RAD, OXTARGET_RAY_DELIV_DIST, score))
            {
                if (score < bestScore) { bestScore = score; bestType = TARGET_TYPE_ZONE; bestId = 22; bestSubPart = 0; }
            }
        }

        // Pengolahan Kanabis (hitbox fisik meja/alat pengolahan)
        if (GetPlayerDistanceFromPoint(playerid, CRIME_KANABIS_OLAH_X, CRIME_KANABIS_OLAH_Y, CRIME_KANABIS_OLAH_Z) <= OXTARGET_RAY_OLAHK_DIST)
        {
            if (OxTarget_RayHitsCylinder(cx, cy, cz, fx, fy, fz,
                CRIME_KANABIS_OLAH_X, CRIME_KANABIS_OLAH_Y, CRIME_KANABIS_OLAH_Z - 0.85, CRIME_KANABIS_OLAH_Z + 0.75,
                OXTARGET_RAY_OLAHK_RAD, OXTARGET_RAY_OLAHK_DIST, score))
            {
                if (score < bestScore) { bestScore = score; bestType = TARGET_TYPE_ZONE; bestId = 25; bestSubPart = 0; }
            }
        }

        // Mixer Uranium (hitbox fisik mesin mixer)
        if (GetPlayerDistanceFromPoint(playerid, CRIME_URANIUM_MIX_X, CRIME_URANIUM_MIX_Y, CRIME_URANIUM_MIX_Z) <= OXTARGET_RAY_MIXU_DIST)
        {
            if (OxTarget_RayHitsCylinder(cx, cy, cz, fx, fy, fz,
                CRIME_URANIUM_MIX_X, CRIME_URANIUM_MIX_Y, CRIME_URANIUM_MIX_Z - 0.85, CRIME_URANIUM_MIX_Z + 1.35,
                OXTARGET_RAY_MIXU_RAD, OXTARGET_RAY_MIXU_DIST, score))
            {
                if (score < bestScore) { bestScore = score; bestType = TARGET_TYPE_ZONE; bestId = 27; bestSubPart = 0; }
            }
        }
    }

    // 3o. Rental Kendaraan — Hitbox Fisik NPC Rental (karakter)
    for (new i = 0; i < gVehRentalCount; i++)
    {
        if (!gVehRentals[i][rpActive]) continue;
        if (gVehRentals[i][rpInterior] != pInt || gVehRentals[i][rpVirtualWorld] != pVw) continue;
        if (GetPlayerDistanceFromPoint(playerid, gVehRentals[i][rpPosX], gVehRentals[i][rpPosY], gVehRentals[i][rpPosZ]) > OXTARGET_RAY_NPC_DIST) continue;
        if (OxTarget_RayHitsCylinder(cx, cy, cz, fx, fy, fz,
            gVehRentals[i][rpPosX], gVehRentals[i][rpPosY],
            gVehRentals[i][rpPosZ] - 0.90, gVehRentals[i][rpPosZ] + 0.90,
            OXTARGET_RAY_NPC_RAD, OXTARGET_RAY_NPC_DIST, score))
        {
            if (score < bestScore) { bestScore = score; bestType = TARGET_TYPE_ZONE; bestId = 19; bestSubPart = i; }
        }
    }

    // 3p. Stasiun SPBU — Hitbox Fisik Full Kotak Mesin Pompa SPBU
    for (new i = 0; i < gFuelStationCount; i++)
    {
        if (!gFuelStations[i][fsActive]) continue;
        if (gFuelStations[i][fsInterior] != pInt || gFuelStations[i][fsVirtualWorld] != pVw) continue;
        new Float:maxSpbuD = (gFuelStations[i][fsRadius] > 1.0 && gFuelStations[i][fsRadius] < 8.5)
            ? gFuelStations[i][fsRadius] : OXTARGET_RAY_SPBU_DIST;
        if (GetPlayerDistanceFromPoint(playerid, gFuelStations[i][fsPosX], gFuelStations[i][fsPosY], gFuelStations[i][fsPosZ]) > maxSpbuD) continue;
        if (OxTarget_RayHitsCylinder(cx, cy, cz, fx, fy, fz,
            gFuelStations[i][fsPosX], gFuelStations[i][fsPosY],
            gFuelStations[i][fsPosZ] - 0.90, gFuelStations[i][fsPosZ] + 1.55,
            OXTARGET_RAY_SPBU_RAD, maxSpbuD, score))
        {
            if (score < bestScore) { bestScore = score; bestType = TARGET_TYPE_ZONE; bestId = 20; bestSubPart = i; }
        }
    }

    // 3q. Aktivitas Kriminal Berwujud Objek: Robbery (Brankas 2332), Ladang Kanabis (19473), Uranium (3632)
    for (new i = 0; i < gRobberyCount; i++)
    {
        if (!gRobberyNodes[i][cnActive]) continue;
        if (gRobberyNodes[i][cnInterior] != pInt || gRobberyNodes[i][cnVirtualWorld] != pVw) continue;
        if (GetPlayerDistanceFromPoint(playerid, gRobberyNodes[i][cnPosX], gRobberyNodes[i][cnPosY], gRobberyNodes[i][cnPosZ]) > OXTARGET_RAY_ROB_DIST) continue;
        if (OxTarget_RayHitsCylinder(cx, cy, cz, fx, fy, fz,
            gRobberyNodes[i][cnPosX], gRobberyNodes[i][cnPosY],
            gRobberyNodes[i][cnPosZ] - 0.45, gRobberyNodes[i][cnPosZ] + 0.60,
            OXTARGET_RAY_ROB_RAD, OXTARGET_RAY_ROB_DIST, score))
        {
            if (score < bestScore) { bestScore = score; bestType = TARGET_TYPE_ZONE; bestId = 23; bestSubPart = i; }
        }
    }
    for (new i = 0; i < gLadangCount; i++)
    {
        if (!gLadangNodes[i][cnActive]) continue;
        if (gLadangNodes[i][cnInterior] != pInt || gLadangNodes[i][cnVirtualWorld] != pVw) continue;
        if (GetPlayerDistanceFromPoint(playerid, gLadangNodes[i][cnPosX], gLadangNodes[i][cnPosY], gLadangNodes[i][cnPosZ]) > OXTARGET_RAY_LADANG_DIST) continue;
        if (OxTarget_RayHitsCylinder(cx, cy, cz, fx, fy, fz,
            gLadangNodes[i][cnPosX], gLadangNodes[i][cnPosY],
            gLadangNodes[i][cnPosZ] - 0.25, gLadangNodes[i][cnPosZ] + 1.25,
            OXTARGET_RAY_LADANG_RAD, OXTARGET_RAY_LADANG_DIST, score))
        {
            if (score < bestScore) { bestScore = score; bestType = TARGET_TYPE_ZONE; bestId = 24; bestSubPart = i; }
        }
    }
    for (new i = 0; i < gUraniumCount; i++)
    {
        if (!gUraniumNodes[i][cnActive]) continue;
        if (gUraniumNodes[i][cnInterior] != pInt || gUraniumNodes[i][cnVirtualWorld] != pVw) continue;
        if (GetPlayerDistanceFromPoint(playerid, gUraniumNodes[i][cnPosX], gUraniumNodes[i][cnPosY], gUraniumNodes[i][cnPosZ]) > OXTARGET_RAY_URAN_DIST) continue;
        if (OxTarget_RayHitsCylinder(cx, cy, cz, fx, fy, fz,
            gUraniumNodes[i][cnPosX], gUraniumNodes[i][cnPosY],
            gUraniumNodes[i][cnPosZ] - 0.35, gUraniumNodes[i][cnPosZ] + 1.05,
            OXTARGET_RAY_URAN_RAD, OXTARGET_RAY_URAN_DIST, score))
        {
            if (score < bestScore) { bestScore = score; bestType = TARGET_TYPE_ZONE; bestId = 26; bestSubPart = i; }
        }
    }

    // 3r. Dokter RS Lokal (Luar & Dalam RS — Hitbox Fisik Meja Resepsionis / NPC Dokter)
    if (pInt == 0 && pVw == 0
        && GetPlayerDistanceFromPoint(playerid, WORLD_RS_EXT_X, WORLD_RS_EXT_Y, WORLD_RS_EXT_Z) <= OXTARGET_RAY_DOKTER_DIST)
    {
        if (OxTarget_RayHitsCylinder(cx, cy, cz, fx, fy, fz,
            WORLD_RS_EXT_X, WORLD_RS_EXT_Y, WORLD_RS_EXT_Z - 0.90, WORLD_RS_EXT_Z + 0.95,
            OXTARGET_RAY_DOKTER_RAD, OXTARGET_RAY_DOKTER_DIST, score))
        {
            if (score < bestScore) { bestScore = score; bestType = TARGET_TYPE_ZONE; bestId = 28; bestSubPart = 0; }
        }
    }
    else if (pInt == WORLD_RS_INT_ID && pVw == WORLD_RS_INT_VW
        && GetPlayerDistanceFromPoint(playerid, WORLD_RS_INT_X, WORLD_RS_INT_Y, WORLD_RS_INT_Z) <= OXTARGET_RAY_DOKTER_DIST)
    {
        if (OxTarget_RayHitsCylinder(cx, cy, cz, fx, fy, fz,
            WORLD_RS_INT_X, WORLD_RS_INT_Y, WORLD_RS_INT_Z - 0.90, WORLD_RS_INT_Z + 0.95,
            OXTARGET_RAY_DOKTER_RAD, OXTARGET_RAY_DOKTER_DIST, score))
        {
            if (score < bestScore) { bestScore = score; bestType = TARGET_TYPE_ZONE; bestId = 28; bestSubPart = 1; }
        }
    }

    // 3s. Pintu Masuk/Keluar Interior (Hitbox Full Pintu: radius 0.80m, z-0.95 s.d. z+1.35)
    for (new i = 0; i < gWorldDoorCount; i++)
    {
        if (!gWorldDoors[i][wdActive]) continue;
        if (gWorldDoors[i][wdExtInt] == pInt && gWorldDoors[i][wdExtVw] == pVw
            && GetPlayerDistanceFromPoint(playerid, gWorldDoors[i][wdExtX], gWorldDoors[i][wdExtY], gWorldDoors[i][wdExtZ]) <= OXTARGET_RAY_DOOR_DIST)
        {
            if (OxTarget_RayHitsCylinder(cx, cy, cz, fx, fy, fz,
                gWorldDoors[i][wdExtX], gWorldDoors[i][wdExtY],
                gWorldDoors[i][wdExtZ] - 0.95, gWorldDoors[i][wdExtZ] + 1.35,
                OXTARGET_RAY_DOOR_RAD, OXTARGET_RAY_DOOR_DIST, score))
            {
                if (score < bestScore) { bestScore = score; bestType = TARGET_TYPE_ZONE; bestId = 29; bestSubPart = i; }
            }
        }
        if ((gWorldDoors[i][wdIntX] != 0.0 || gWorldDoors[i][wdIntY] != 0.0 || gWorldDoors[i][wdIntZ] != 0.0)
            && gWorldDoors[i][wdIntInt] == pInt && gWorldDoors[i][wdIntVw] == pVw
            && GetPlayerDistanceFromPoint(playerid, gWorldDoors[i][wdIntX], gWorldDoors[i][wdIntY], gWorldDoors[i][wdIntZ]) <= OXTARGET_RAY_DOOR_DIST)
        {
            if (OxTarget_RayHitsCylinder(cx, cy, cz, fx, fy, fz,
                gWorldDoors[i][wdIntX], gWorldDoors[i][wdIntY],
                gWorldDoors[i][wdIntZ] - 0.95, gWorldDoors[i][wdIntZ] + 1.35,
                OXTARGET_RAY_DOOR_RAD, OXTARGET_RAY_DOOR_DIST, score))
            {
                if (score < bestScore) { bestScore = score; bestType = TARGET_TYPE_ZONE; bestId = 30; bestSubPart = i; }
            }
        }
    }

    // 3t. Keypad / Pintu Tombol (Hitbox Full Pintu & Keypad: cek posisi keypad & objek pintu)
    for (new i = 0; i < gWorldButtonCount; i++)
    {
        if (!gWorldButtons[i][wbActive] || gWorldButtons[i][wbDoorModel] <= 0) continue;
        if (gWorldButtons[i][wbInterior] != pInt || gWorldButtons[i][wbVw] != pVw) continue;
        if (GetPlayerDistanceFromPoint(playerid, gWorldButtons[i][wbBtnX], gWorldButtons[i][wbBtnY], gWorldButtons[i][wbBtnZ]) <= OXTARGET_RAY_BTN_DIST)
        {
            if (OxTarget_RayHitsCylinder(cx, cy, cz, fx, fy, fz,
                gWorldButtons[i][wbBtnX], gWorldButtons[i][wbBtnY],
                gWorldButtons[i][wbBtnZ] - 0.90, gWorldButtons[i][wbBtnZ] + 1.30,
                OXTARGET_RAY_BTN_RAD, OXTARGET_RAY_BTN_DIST, score)
                || OxTarget_RayHitsCylinder(cx, cy, cz, fx, fy, fz,
                gWorldButtons[i][wbCX], gWorldButtons[i][wbCY],
                gWorldButtons[i][wbCZ] - 0.90, gWorldButtons[i][wbCZ] + 1.35,
                OXTARGET_RAY_DOOR_RAD, OXTARGET_RAY_BTN_DIST + 1.2, score))
            {
                if (score < bestScore) { bestScore = score; bestType = TARGET_TYPE_ZONE; bestId = 31; bestSubPart = i; }
            }
        }
    }

    new bestPid = (bestType == TARGET_TYPE_GLOBAL_PLAYER) ? bestId : INVALID_PLAYER_ID;
    new bestVid = (bestType == TARGET_TYPE_GLOBAL_VEHICLE) ? bestId : INVALID_VEHICLE_ID;
    new zoneCode = (bestType == TARGET_TYPE_ZONE) ? bestId : 0;

    // Bangun signature anti-spam network (menyertakan bagian kendaraan, van kurir, status carry, emote aktif, & sub-index zona)
    new sig[64];
    new targetEmote = -1;
    new carryMode = 0; // 0=none, 1=can_carry, 2=carrying_this
    new bool:isDelivVan = false;
    if (bestPid != INVALID_PLAYER_ID)
    {
        targetEmote = Radial_GetActiveEmoteIdx(bestPid);
        if (gOxCarryTarget[playerid] == bestPid) carryMode = 2;
        else if (gOxCarryTarget[playerid] == INVALID_PLAYER_ID && gOxCarryCarrier[playerid] == INVALID_PLAYER_ID && gOxCarryCarrier[bestPid] == INVALID_PLAYER_ID) carryMode = 1;
        format(sig, sizeof(sig), "P:%d:%d:%d:%d:%d", bestPid, fid, onDuty ? 1 : 0, carryMode, targetEmote);
    }
    else if (bestVid != INVALID_VEHICLE_ID)
    {
        isDelivVan = (gJobPlayer[playerid][jpDelivActive] && !gJobPlayer[playerid][jpDelivReturning]
            && bestVid == gJobPlayer[playerid][jpDelivVehId]);
        new eE, eL, eA, eD, eBon, eBoot, eObj;
        GetVehicleParamsEx(bestVid, eE, eL, eA, eD, eBon, eBoot, eObj);
        new dFL, dFR, dRL, dRR;
        GetVehicleParamsCarDoors(bestVid, dFL, dFR, dRL, dRR);
        format(sig, sizeof(sig), "V:%d:%d:%d:%d:%d:%d:%d:%d:%d:%d",
            bestVid, bestSubPart, fid, onDuty ? 1 : 0,
            (eBon == 1) ? 1 : 0, (eBoot == 1) ? 1 : 0,
            (dFL == 1) ? 1 : 0, (dFR == 1) ? 1 : 0,
            ((dRL == 1) ? 2 : 0) + ((dRR == 1) ? 1 : 0),
            isDelivVan ? (gJobPlayer[playerid][jpDelivCarrying] ? 2 : 1) : 0);
    }
    else if (zoneCode > 0) format(sig, sizeof(sig), "Z:%d:%d", zoneCode, bestSubPart);
    else format(sig, sizeof(sig), "NONE");

    if (!strcmp(sig, gTargetState[playerid][ptLastSig], false))
    {
        return 1; // target sama dengan tick sebelumnya, hemat bandwidth
    }
    format(gTargetState[playerid][ptLastSig], 64, "%s", sig);

    gTargetState[playerid][ptOptCount] = 0;
    if (bestPid == INVALID_PLAYER_ID && bestVid == INVALID_VEHICLE_ID && zoneCode == 0)
    {
        gTargetState[playerid][ptEntityId] = -1;
        gTargetState[playerid][ptSubPart] = 0;
        gTargetState[playerid][ptEntityType] = TARGET_TYPE_NONE;
        CEF_EmitEvent(playerid, BROWSER_ID_OXTARGET, "target:leftTarget");
        return 1;
    }

    new title[80], escTitle[96], optsJson[1536], json[1792];
    optsJson[0] = '\0';

    if (bestPid != INVALID_PLAYER_ID)
    {
        gTargetState[playerid][ptEntityId] = bestPid;
        gTargetState[playerid][ptSubPart] = 0;
        gTargetState[playerid][ptEntityType] = TARGET_TYPE_GLOBAL_PLAYER;
        new tName[MAX_PLAYER_NAME + 1];
        Player_GetRpName(bestPid, tName, sizeof(tName));
        format(title, sizeof(title), "WARGA: %s [ID %d]", tName, bestPid);

        OxTarget_AddOption(playerid, optsJson, sizeof(optsJson), "give_cash_prompt", "Berikan Uang Tunai", "cash", bestPid, 4.5, true);
        if (carryMode == 2)
        {
            OxTarget_AddOption(playerid, optsJson, sizeof(optsJson), "carry_stop", "Turunkan Warga", "carry", bestPid, 4.5);
        }
        else if (carryMode == 1)
        {
            OxTarget_AddOption(playerid, optsJson, sizeof(optsJson), "carry_start", "Gendong Warga", "carry", bestPid, 4.5);
        }
        if (targetEmote >= 0 && targetEmote < LIFE_EMOTE_COUNT)
        {
            new emOptLabel[64];
            format(emOptLabel, sizeof(emOptLabel), "Ikut Emote: %s", gEmoteDefs[targetEmote][emLabel]);
            OxTarget_AddOption(playerid, optsJson, sizeof(optsJson), "sync_emote", emOptLabel, "music", bestPid, 4.5);
        }
        OxTarget_AddOption(playerid, optsJson, sizeof(optsJson), "check_phys", "Cek Kondisi Fisik", "heart", bestPid, 4.5);
        if (onDuty && fid == FACTION_EMS)
        {
            if (gPlayer[bestPid][pKnockedDown])
                OxTarget_AddOption(playerid, optsJson, sizeof(optsJson), "ems_revive", "Revive / Tolong Warga", "medical", bestPid, 4.5);
            OxTarget_AddOption(playerid, optsJson, sizeof(optsJson), "ems_heal", "Obati Warga (EMS)", "medical", bestPid, 4.5);
        }
        if (onDuty && fid == FACTION_SAPD)
        {
            OxTarget_AddOption(playerid, optsJson, sizeof(optsJson), "sapd_cuff", "Borgol / Lepas Borgol", "badge", bestPid, 4.5);
            OxTarget_AddOption(playerid, optsJson, sizeof(optsJson), "sapd_frisk", "Geledah Warga", "badge", bestPid, 4.5);
        }
        if (onDuty && fid >= 1 && fid <= 7)
        {
            OxTarget_AddOption(playerid, optsJson, sizeof(optsJson), "open_faction", "Kirim Tagihan Billing", "docs", bestPid, 6.0);
        }
    }
    else if (bestVid != INVALID_VEHICLE_ID)
    {
        gTargetState[playerid][ptEntityId] = bestVid;
        gTargetState[playerid][ptSubPart] = bestSubPart;
        gTargetState[playerid][ptEntityType] = TARGET_TYPE_GLOBAL_VEHICLE;

        new vehName[49];
        Veh_GetModelName(GetVehicleModel(bestVid), vehName, sizeof(vehName));

        new eE, eL, eA, eD, eBon, eBoot, eObj;
        GetVehicleParamsEx(bestVid, eE, eL, eA, eD, eBon, eBoot, eObj);
        new dFL, dFR, dRL, dRR;
        GetVehicleParamsCarDoors(bestVid, dFL, dFR, dRL, dRR);

        switch (bestSubPart)
        {
            case OXTARGET_VEH_PART_BONNET:
            {
                format(title, sizeof(title), "%s · KAP MESIN", vehName);
                OxTarget_AddOption(playerid, optsJson, sizeof(optsJson), "veh_hood",
                    (eBon == 1) ? "Tutup Kap Mesin" : "Buka Kap Mesin", "car", bestVid, 6.0);
                if (onDuty && fid == FACTION_BENGKEL)
                {
                    OxTarget_AddOption(playerid, optsJson, sizeof(optsJson), "mech_repair", "Perbaiki Kendaraan", "wrench", bestVid, 6.0);
                }
                OxTarget_AddOption(playerid, optsJson, sizeof(optsJson), "veh_lock", "Kunci / Buka Kunci", "lock", bestVid, 6.0);
            }
            case OXTARGET_VEH_PART_BOOT:
            {
                format(title, sizeof(title), "%s · BAGASI", vehName);
                OxTarget_AddOption(playerid, optsJson, sizeof(optsJson), "veh_trunk",
                    (eBoot == 1) ? "Tutup Bagasi" : "Buka Bagasi", "trunk", bestVid, 6.0);
                if (gVehRuntime[bestVid][vrActive] && gVehRuntime[bestVid][vrType] == VEH_TYPE_OWNED && gVehRuntime[bestVid][vrTrunkSlots] > 0)
                {
                    OxTarget_AddOption(playerid, optsJson, sizeof(optsJson), "veh_open_trunk", "Buka Isi Bagasi (Trunk)", "bag", bestVid, 6.0);
                }
                OxTarget_AddOption(playerid, optsJson, sizeof(optsJson), "veh_lock", "Kunci / Buka Kunci", "lock", bestVid, 6.0);
            }
            case OXTARGET_VEH_PART_DOOR_FL:
            {
                format(title, sizeof(title), "%s · PINTU DEPAN KIRI", vehName);
                OxTarget_AddOption(playerid, optsJson, sizeof(optsJson), "veh_door_fl",
                    (dFL == 1) ? "Tutup Pintu Depan Kiri" : "Buka Pintu Depan Kiri", "door", bestVid, 6.0);
                OxTarget_AddOption(playerid, optsJson, sizeof(optsJson), "veh_lock", "Kunci / Buka Kunci", "lock", bestVid, 6.0);
            }
            case OXTARGET_VEH_PART_DOOR_FR:
            {
                format(title, sizeof(title), "%s · PINTU DEPAN KANAN", vehName);
                OxTarget_AddOption(playerid, optsJson, sizeof(optsJson), "veh_door_fr",
                    (dFR == 1) ? "Tutup Pintu Depan Kanan" : "Buka Pintu Depan Kanan", "door", bestVid, 6.0);
                OxTarget_AddOption(playerid, optsJson, sizeof(optsJson), "veh_lock", "Kunci / Buka Kunci", "lock", bestVid, 6.0);
            }
            case OXTARGET_VEH_PART_DOOR_RL:
            {
                format(title, sizeof(title), "%s · PINTU BELAKANG KIRI", vehName);
                OxTarget_AddOption(playerid, optsJson, sizeof(optsJson), "veh_door_rl",
                    (dRL == 1) ? "Tutup Pintu Belakang Kiri" : "Buka Pintu Belakang Kiri", "door", bestVid, 6.0);
                OxTarget_AddOption(playerid, optsJson, sizeof(optsJson), "veh_lock", "Kunci / Buka Kunci", "lock", bestVid, 6.0);
            }
            case OXTARGET_VEH_PART_DOOR_RR:
            {
                format(title, sizeof(title), "%s · PINTU BELAKANG KANAN", vehName);
                OxTarget_AddOption(playerid, optsJson, sizeof(optsJson), "veh_door_rr",
                    (dRR == 1) ? "Tutup Pintu Belakang Kanan" : "Buka Pintu Belakang Kanan", "door", bestVid, 6.0);
                OxTarget_AddOption(playerid, optsJson, sizeof(optsJson), "veh_lock", "Kunci / Buka Kunci", "lock", bestVid, 6.0);
            }
            default:
            {
                format(title, sizeof(title), "%s [#%d]", vehName, bestVid);
                OxTarget_AddOption(playerid, optsJson, sizeof(optsJson), "veh_lock", "Kunci / Buka Kunci", "lock", bestVid, 6.0);
                if (onDuty && fid == FACTION_BENGKEL)
                {
                    OxTarget_AddOption(playerid, optsJson, sizeof(optsJson), "mech_repair", "Perbaiki Kendaraan", "wrench", bestVid, 6.0);
                }
            }
        }
        // Van Kurir Paket: hitbox full satu mobil/van (wajib turun dari van untuk ambil/taruh kardus via Otot Mata)
        if (isDelivVan)
        {
            OxTarget_AddOption(playerid, optsJson, sizeof(optsJson), "deliv_carry_box",
                gJobPlayer[playerid][jpDelivCarrying] ? "Taruh Kardus ke Van" : "Angkat Kardus Paket",
                "bag", bestVid, 6.0);
        }
    }
    else
    {
        gTargetState[playerid][ptEntityId] = zoneCode;
        gTargetState[playerid][ptSubPart] = bestSubPart;
        gTargetState[playerid][ptEntityType] = TARGET_TYPE_ZONE;
        switch (zoneCode)
        {
            case 1: { format(title, sizeof(title), "KANTOR BANK KOTA IMPIAN"); OxTarget_AddOption(playerid, optsJson, sizeof(optsJson), "open_bank", "Buka Teller Kantor Bank", "bank", 0, 5.0); }
            case 2: { format(title, sizeof(title), "LOKET PAYDAY BALAI KOTA"); OxTarget_AddOption(playerid, optsJson, sizeof(optsJson), "open_payday", "Buka Loket Klaim Payday", "cash", 0, 5.0); }
            case 3: { format(title, sizeof(title), "MESIN ATM"); OxTarget_AddOption(playerid, optsJson, sizeof(optsJson), "open_atm", "Akses Mesin ATM (Tarik)", "bank", 0, 4.0); }
            case 4: { format(title, sizeof(title), "SHOWROOM KENDARAAN"); OxTarget_AddOption(playerid, optsJson, sizeof(optsJson), "open_showroom", "Buka Showroom", "car", 0, 5.5); }
            case 5: { format(title, sizeof(title), "GARASI UMUM"); OxTarget_AddOption(playerid, optsJson, sizeof(optsJson), "open_garage", "Buka Garasi Umum", "car", 0, 6.5); }
            case 6: { format(title, sizeof(title), "TOKO / WARUNG"); OxTarget_AddOption(playerid, optsJson, sizeof(optsJson), "open_shop", "Belanja di Toko", "shop", 0, 4.5); }
            case 7: { format(title, sizeof(title), "PANEL DUTY FAKSI"); OxTarget_AddOption(playerid, optsJson, sizeof(optsJson), "open_faction", "Buka Panel Duty", "badge", 0, 5.0); }
            case 8: { format(title, sizeof(title), "DISNAKER KOTA IMPIAN"); OxTarget_AddOption(playerid, optsJson, sizeof(optsJson), "open_disnaker", "Buka Panel Disnaker & KTP", "docs", 0, 5.0); }
            case 9: { format(title, sizeof(title), "BATU TAMBANG"); OxTarget_AddOption(playerid, optsJson, sizeof(optsJson), "miner_mine", "Gali Batu Tambang", "wrench", 0, 3.5); }
            case 11: { format(title, sizeof(title), "TUNGKU PELEBURAN"); OxTarget_AddOption(playerid, optsJson, sizeof(optsJson), "miner_lebur", "Lebur 2x Batu Bersih", "wrench", 0, 4.0); }
            case 12:
            {
                if (bestSubPart >= 0 && bestSubPart < gInsuranceOfficeCount && gInsuranceOffices[bestSubPart][ioActive])
                    format(title, sizeof(title), "NPC %s", gInsuranceOffices[bestSubPart][ioName]);
                else
                    format(title, sizeof(title), "NPC ASURANSI KENDARAAN");
                OxTarget_AddOption(playerid, optsJson, sizeof(optsJson), "open_insurance", "Klaim Asuransi Kendaraan", "docs", 0, 4.5);
            }
            case 13:
            {
                if (bestSubPart >= 0 && bestSubPart < INV_MAX_STORAGES && gStorages[bestSubPart][stActive])
                    format(title, sizeof(title), "LOKER: %s", gStorages[bestSubPart][stLabel]);
                else
                    format(title, sizeof(title), "LOKER PENYIMPANAN");
                OxTarget_AddOption(playerid, optsJson, sizeof(optsJson), "open_loker_priv", "Buka Loker Pribadi", "bag", 0, 4.0);
                OxTarget_AddOption(playerid, optsJson, sizeof(optsJson), "open_loker_pub", "Buka Loker Umum", "trunk", 0, 4.0);
            }
            case 14:
            {
                if (bestSubPart >= 0 && bestSubPart < gPasarPointCount && gPasarPoints[bestSubPart][ppActive])
                    format(title, sizeof(title), "PASAR: %s", gPasarPoints[bestSubPart][ppName]);
                else
                    format(title, sizeof(title), "PASAR KOTA");
                OxTarget_AddOption(playerid, optsJson, sizeof(optsJson), "open_pasar", "Jual Hasil Kerja di Pasar", "shop", 0, 4.5);
            }
            case 15: { format(title, sizeof(title), "PENGOLAHAN KAYU"); OxTarget_AddOption(playerid, optsJson, sizeof(optsJson), "lumber_proc", "Olah & Kemas 2x Kayu", "wrench", 0, 4.2); }
            case 16: { format(title, sizeof(title), "BRANKAS FAKSI"); OxTarget_AddOption(playerid, optsJson, sizeof(optsJson), "open_brankas", "Buka Brankas Faksi", "lock", 0, 4.2); }
            case 17: { format(title, sizeof(title), "TOKO KOMPONEN BENGKEL"); OxTarget_AddOption(playerid, optsJson, sizeof(optsJson), "buy_comp", "Beli 5x Komponen ($250)", "wrench", 0, 4.5); }
            case 18: { format(title, sizeof(title), "PENGEPUL PASAR GELAP"); OxTarget_AddOption(playerid, optsJson, sizeof(optsJson), "crime_blackmarket", "Jual Barang Pasar Gelap", "cash", 0, 4.5); }
            case 19:
            {
                if (bestSubPart >= 0 && bestSubPart < gVehRentalCount && gVehRentals[bestSubPart][rpActive])
                    format(title, sizeof(title), "NPC %s", gVehRentals[bestSubPart][rpName]);
                else
                    format(title, sizeof(title), "NPC RENTAL KENDARAAN");
                OxTarget_AddOption(playerid, optsJson, sizeof(optsJson), "open_rental", "Sewa Kendaraan Rental", "car", 0, 4.5);
            }
            case 20:
            {
                if (bestSubPart >= 0 && bestSubPart < gFuelStationCount && gFuelStations[bestSubPart][fsActive])
                    format(title, sizeof(title), "POMPA %s", gFuelStations[bestSubPart][fsName]);
                else
                    format(title, sizeof(title), "MESIN POMPA SPBU");
                OxTarget_AddOption(playerid, optsJson, sizeof(optsJson), "spbu_refuel", "Isi Bensin Kendaraan", "car", 0, 8.5);
                OxTarget_AddOption(playerid, optsJson, sizeof(optsJson), "spbu_jerrycan", "Isi Jerigen Bensin", "bag", 0, 8.5);
            }
            case 21: { format(title, sizeof(title), "POHON KAYU"); OxTarget_AddOption(playerid, optsJson, sizeof(optsJson), "lumber_chop", "Tebang Pohon Kayu", "wrench", 0, 4.5); }
            case 22: { format(title, sizeof(title), "DEPOT KURIR PAKET"); OxTarget_AddOption(playerid, optsJson, sizeof(optsJson), "deliv_start", "Mulai Shift Kurir Paket", "bag", 0, 5.0); }
            case 23: { format(title, sizeof(title), "BRANKAS PERAMPOKAN"); OxTarget_AddOption(playerid, optsJson, sizeof(optsJson), "crime_rob", "Bobol Brankas Toko", "lock", 0, 3.6); }
            case 24: { format(title, sizeof(title), "TANAMAN KANABIS"); OxTarget_AddOption(playerid, optsJson, sizeof(optsJson), "crime_ladang", "Panen Daun Kanabis", "wrench", 0, 3.4); }
            case 25: { format(title, sizeof(title), "PENGOLAHAN KANABIS"); OxTarget_AddOption(playerid, optsJson, sizeof(optsJson), "crime_olah_kanabis", "Olah 2x Daun Kanabis", "wrench", 0, 4.2); }
            case 26: { format(title, sizeof(title), "BIJIH URANIUM"); OxTarget_AddOption(playerid, optsJson, sizeof(optsJson), "crime_uranium", "Ambil Bijih Uranium", "wrench", 0, 3.6); }
            case 27: { format(title, sizeof(title), "MIXER URANIUM"); OxTarget_AddOption(playerid, optsJson, sizeof(optsJson), "crime_olah_uranium", "Proses 2x Bijih Uranium", "wrench", 0, 4.4); }
            case 28: { format(title, sizeof(title), "DOKTER RUMAH SAKIT"); OxTarget_AddOption(playerid, optsJson, sizeof(optsJson), "world_berobat", "Berobat ke Dokter RS ($150)", "medical", 0, 4.5); }
            case 29:
            {
                if (bestSubPart >= 0 && bestSubPart < gWorldDoorCount && gWorldDoors[bestSubPart][wdActive])
                    format(title, sizeof(title), "PINTU: %s", gWorldDoors[bestSubPart][wdName]);
                else
                    format(title, sizeof(title), "PINTU BANGUNAN");
                OxTarget_AddOption(playerid, optsJson, sizeof(optsJson), "world_door", "Masuk Bangunan", "door", 0, 3.6);
            }
            case 30:
            {
                if (bestSubPart >= 0 && bestSubPart < gWorldDoorCount && gWorldDoors[bestSubPart][wdActive])
                    format(title, sizeof(title), "PINTU KELUAR: %s", gWorldDoors[bestSubPart][wdName]);
                else
                    format(title, sizeof(title), "PINTU KELUAR");
                OxTarget_AddOption(playerid, optsJson, sizeof(optsJson), "world_door", "Keluar Bangunan", "door", 0, 3.6);
            }
            case 31:
            {
                new bool:btnOpen = (bestSubPart >= 0 && bestSubPart < gWorldButtonCount && gWorldButtons[bestSubPart][wbIsOpen]);
                format(title, sizeof(title), "KEYPAD PINTU");
                OxTarget_AddOption(playerid, optsJson, sizeof(optsJson), "world_button",
                    btnOpen ? "Tutup Pintu Keypad" : "Buka Pintu Keypad", "door", 0, 3.5);
            }
        }
    }

    Lifestyle_EscapeJson(title, escTitle, sizeof(escTitle));
    format(json, sizeof(json), "{\"title\":\"%s\",\"options\":[%s]}", escTitle, optsJson);
    CEF_EmitEvent(playerid, BROWSER_ID_OXTARGET, "target:setTarget", CEF_STR(json));
    return 1;
}

static stock bool:OxTarget_IsAnyModalOpen(playerid)
{
    return (gPlayer[playerid][pChatUiFocused] || gPlayer[playerid][pInvOpen] || gPlayer[playerid][pBankOpen]
        || gPlayer[playerid][pShopOpen] || gPlayer[playerid][pFactionUiOpen] || gPlayer[playerid][pPhoneOpen]
        || gPlayer[playerid][pRadialOpen] || gPlayer[playerid][pGarageUiOpen] || gPlayer[playerid][pDocsOpen]
        || gPlayer[playerid][pBillingOpen] || gPlayer[playerid][pPaydayUiOpen] || gPlayer[playerid][pAdminPanelOpen]
        || gPlayer[playerid][pVehicleUiOpen] || gPlayer[playerid][pJobUiOpen] || gPlayer[playerid][pWardrobeOpen]
        || gPlayer[playerid][pVehCtrlOpen] || gPlayer[playerid][pTicketOpen]);
}

public OnOxTargetScanTick(playerid)
{
    if (!IsPlayerConnected(playerid) || !gTargetState[playerid][ptActive] || !gPlayer[playerid][pLoggedIn]
        || gPlayer[playerid][pKnockedDown] || OxTarget_IsAnyModalOpen(playerid))
    {
        OxTarget_ForceClose(playerid);
        return 1;
    }
    OxTarget_UpdateHeadIds(playerid);
    OxTarget_ScanCamera(playerid);
    return 1;
}

stock bool:OxTarget_OnKeyStateChange(playerid, KEY:newkeys, KEY:oldkeys)
{
    if (!gPlayer[playerid][pLoggedIn] || !gPlayer[playerid][pOxTargetOpen] || gPlayer[playerid][pKnockedDown]) return false;
    if (GetPlayerState(playerid) != PLAYER_STATE_ONFOOT) return false;
    if (OxTarget_IsAnyModalOpen(playerid))
    {
        if (gTargetState[playerid][ptActive]) OxTarget_ForceClose(playerid);
        return false;
    }

    // 1. Klik Kanan (KEY_HANDBRAKE) saat Otot Mata aktif & ada opsi -> Fokus kursor CEF
    // Catatan: Menurunkan warga gendong kini memakai tombol X (0x58 -> OxTarget_DropCarryHotkey), bukan F/ENTER.
    if (gTargetState[playerid][ptActive] && !gTargetState[playerid][ptFocused] && gTargetState[playerid][ptOptCount] > 0)
    {
        if ((newkeys & KEY_HANDBRAKE) && !(oldkeys & KEY_HANDBRAKE))
        {
            gTargetState[playerid][ptFocused] = true;
            gPlayer[playerid][pOxTargetFocused] = true;
            CEF_FocusBrowser(playerid, BROWSER_ID_OXTARGET, true);
            CEF_EmitEvent(playerid, BROWSER_ID_OXTARGET, "target:focus", CEF_INT(1));
            CefBridge_SyncEscapeCapture(playerid);
            return true;
        }
    }

    // 2. Left ALT (KEY_WALK) ditekan -> Aktifkan Otot Mata + mulai raycast 120ms
    if ((newkeys & KEY_WALK) && !(oldkeys & KEY_WALK))
    {
        if (gTargetState[playerid][ptReopenCooldownTick] != 0 && (GetTickCount() - gTargetState[playerid][ptReopenCooldownTick]) < 0)
        {
            return false; // abaikan stale KEY_WALK segera setelah menutup modal
        }
        if (!gTargetState[playerid][ptActive])
        {
            gTargetState[playerid][ptActive] = true;
            gTargetState[playerid][ptFocused] = false;
            gTargetState[playerid][ptLastSig][0] = '\0';
            gTargetState[playerid][ptOptCount] = 0;
            CEF_SetBrowserVisible(playerid, BROWSER_ID_OXTARGET, true);
            CEF_EmitEvent(playerid, BROWSER_ID_OXTARGET, "target:visible", CEF_INT(1));
            CEF_EmitEvent(playerid, BROWSER_ID_OXTARGET, "target:focus", CEF_INT(0));
            CallLocalFunction("Hud_ForceHideHelpText", "i", playerid);
            if (gTargetState[playerid][ptTimerActive])
            {
                KillTimer(gTargetState[playerid][ptTimer]);
                gTargetState[playerid][ptTimerActive] = false;
            }
            gTargetState[playerid][ptTimer] = SetTimerEx("OnOxTargetScanTick", OXTARGET_SCAN_INTERVAL_MS, true, "i", playerid);
            gTargetState[playerid][ptTimerActive] = true;
            OxTarget_UpdateHeadIds(playerid);
            OxTarget_ScanCamera(playerid);
        }
        return false;
    }

    // 3. Left ALT (KEY_WALK) dilepas -> Tutup Otot Mata (kecuali sedang fokus kursor)
    if (!(newkeys & KEY_WALK) && (oldkeys & KEY_WALK))
    {
        if (gTargetState[playerid][ptActive] && !gTargetState[playerid][ptFocused])
        {
            OxTarget_ForceClose(playerid);
        }
        return false;
    }

    return false;
}

public OnTargetClose(playerid, browserid)
{
    if (browserid != BROWSER_ID_OXTARGET) return 1;
    OxTarget_ForceClose(playerid);
    return 1;
}

public OnTargetSelect(playerid, browserid, optionId)
{
    if (browserid != BROWSER_ID_OXTARGET || !gPlayer[playerid][pLoggedIn]) return 1;

    new foundIdx = -1;
    for (new i = 0; i < gTargetState[playerid][ptOptCount]; i++)
    {
        if (gTargetOpts[playerid][i][oxOptId] == optionId)
        {
            foundIdx = i;
            break;
        }
    }

    if (foundIdx == -1)
    {
        OxTarget_ForceClose(playerid);
        return 1;
    }

    new action[24], targetId, Float:maxDist;
    format(action, sizeof(action), "%s", gTargetOpts[playerid][foundIdx][oxOptAction]);
    targetId = gTargetOpts[playerid][foundIdx][oxOptTargetId];
    maxDist = gTargetOpts[playerid][foundIdx][oxOptMaxDist];
    new E_OXTARGET_TYPE:eType = gTargetState[playerid][ptEntityType];

    // Validasi ulang jarak server-side (anti-exploit)
    if (eType == TARGET_TYPE_GLOBAL_PLAYER)
    {
        if (targetId < 0 || targetId >= MAX_PLAYERS || !IsPlayerConnected(targetId) || !gPlayer[targetId][pLoggedIn])
        {
            OxTarget_ForceClose(playerid);
            return 1;
        }
        new Float:tx, Float:ty, Float:tz;
        GetPlayerPos(targetId, tx, ty, tz);
        if (!IsPlayerInRangeOfPoint(playerid, maxDist, tx, ty, tz))
        {
            OxTarget_ForceClose(playerid);
            Hud_Notify(playerid, "warning", "Otot Mata", "Target terlalu jauh.", 2800);
            return 1;
        }
    }
    else if (eType == TARGET_TYPE_GLOBAL_VEHICLE)
    {
        if (targetId <= 0 || targetId >= MAX_VEHICLES || GetVehicleModel(targetId) == 0)
        {
            OxTarget_ForceClose(playerid);
            return 1;
        }
        new Float:vx, Float:vy, Float:vz;
        GetVehiclePos(targetId, vx, vy, vz);
        if (!IsPlayerInRangeOfPoint(playerid, maxDist, vx, vy, vz))
        {
            OxTarget_ForceClose(playerid);
            Hud_Notify(playerid, "warning", "Otot Mata", "Kendaraan terlalu jauh.", 2800);
            return 1;
        }
    }

    // Kasus khusus: prompt input jumlah uang (pertahankan fokus browser oxtarget)
    if (!strcmp(action, "give_cash_prompt", true))
    {
        if (gOxCashBusy[playerid] || gEconPlayer[playerid][epTxBusy])
        {
            OxTarget_ForceClose(playerid);
            Hud_Notify(playerid, "warning", "Berikan Uang", "Transaksi ekonomi sebelumnya masih diproses.", 3000);
            return 1;
        }
        new tName[MAX_PLAYER_NAME + 1], escName[64], payload[256];
        Player_GetRpName(targetId, tName, sizeof(tName));
        Lifestyle_EscapeJson(tName, escName, sizeof(escName));
        format(payload, sizeof(payload),
            "{\"targetId\":%d,\"targetName\":\"%s\",\"maxCash\":%d}",
            targetId, escName, gPlayer[playerid][pCash]);
        gTargetState[playerid][ptFocused] = true;
        gPlayer[playerid][pOxTargetFocused] = true;
        CEF_SetBrowserVisible(playerid, BROWSER_ID_OXTARGET, true);
        CEF_FocusBrowser(playerid, BROWSER_ID_OXTARGET, true);
        CEF_EmitEvent(playerid, BROWSER_ID_OXTARGET, "target:cashPrompt", CEF_STR(payload));
        CefBridge_SyncEscapeCapture(playerid);
        return 1;
    }

    OxTarget_ForceClose(playerid);

    if (!strcmp(action, "open_bank", true) || !strcmp(action, "open_atm", true)) { Bank_Open(playerid); return 1; }
    if (!strcmp(action, "open_payday", true)) { Payday_OpenUi(playerid); return 1; }
    if (!strcmp(action, "open_showroom", true)) { PC_EmulateCommand(playerid, "/showroom"); return 1; }
    if (!strcmp(action, "open_garage", true)) { PC_EmulateCommand(playerid, "/garasi"); return 1; }
    if (!strcmp(action, "open_shop", true)) { PC_EmulateCommand(playerid, "/toko"); return 1; }
    if (!strcmp(action, "open_faction", true)) { PC_EmulateCommand(playerid, "/faksi"); return 1; }
    if (!strcmp(action, "open_disnaker", true)) { PC_EmulateCommand(playerid, "/disnaker"); return 1; }
    if (!strcmp(action, "miner_mine", true)) { PC_EmulateCommand(playerid, "/tambang"); return 1; }
    if (!strcmp(action, "miner_lebur", true)) { PC_EmulateCommand(playerid, "/lebur"); return 1; }
    if (!strcmp(action, "open_insurance", true)) { PC_EmulateCommand(playerid, "/asuransi"); return 1; }
    if (!strcmp(action, "open_loker_pub", true)) { PC_EmulateCommand(playerid, "/loker"); return 1; }
    if (!strcmp(action, "open_loker_priv", true)) { PC_EmulateCommand(playerid, "/loker pribadi"); return 1; }
    if (!strcmp(action, "open_pasar", true)) { PC_EmulateCommand(playerid, "/pasar"); return 1; }
    if (!strcmp(action, "lumber_proc", true)) { PC_EmulateCommand(playerid, "/kemaskayu"); return 1; }
    if (!strcmp(action, "open_brankas", true)) { PC_EmulateCommand(playerid, "/brankas"); return 1; }
    if (!strcmp(action, "buy_comp", true)) { FactionSvc_BuyComponents(playerid, 5); return 1; }
    if (!strcmp(action, "crime_blackmarket", true)) { PC_EmulateCommand(playerid, "/jualgelap"); return 1; }
    if (!strcmp(action, "open_rental", true)) { PC_EmulateCommand(playerid, "/rental"); return 1; }
    if (!strcmp(action, "spbu_refuel", true)) { VehWorld_StartRefuel(playerid, 0); return 1; }
    if (!strcmp(action, "spbu_jerrycan", true)) { VehWorld_StartFillJerrycan(playerid); return 1; }
    if (!strcmp(action, "lumber_chop", true)) { PC_EmulateCommand(playerid, "/tebang"); return 1; }
    if (!strcmp(action, "deliv_start", true)) { PC_EmulateCommand(playerid, "/mulaikurir"); return 1; }
    if (!strcmp(action, "deliv_carry_box", true)) { JobDelivery_ToggleCarryBox(playerid); return 1; }
    if (!strcmp(action, "crime_rob", true)) { PC_EmulateCommand(playerid, "/rampok"); return 1; }
    if (!strcmp(action, "crime_ladang", true)) { PC_EmulateCommand(playerid, "/panen"); return 1; }
    if (!strcmp(action, "crime_olah_kanabis", true)) { PC_EmulateCommand(playerid, "/olahkanabis"); return 1; }
    if (!strcmp(action, "crime_uranium", true)) { PC_EmulateCommand(playerid, "/ambiluranium"); return 1; }
    if (!strcmp(action, "crime_olah_uranium", true)) { PC_EmulateCommand(playerid, "/olahuranium"); return 1; }
    if (!strcmp(action, "world_berobat", true)) { PC_EmulateCommand(playerid, "/berobat"); return 1; }
    if (!strcmp(action, "world_door", true)) { WorldDoors_TryInteract(playerid, false); return 1; }
    if (!strcmp(action, "world_button", true)) { WorldButtons_TryPressNearest(playerid, false); return 1; }
    if (!strcmp(action, "give_cash_ui", true)) { Inv_ToggleTasHotkey(playerid); return 1; }

    if (!strcmp(action, "carry_start", true))
    {
        OxTarget_StartCarry(playerid, targetId);
        return 1;
    }
    if (!strcmp(action, "carry_stop", true))
    {
        OxTarget_StopCarry(playerid, false);
        return 1;
    }
    if (!strcmp(action, "sync_emote", true))
    {
        new emIdx = Radial_GetActiveEmoteIdx(targetId);
        if (emIdx < 0 || emIdx >= LIFE_EMOTE_COUNT)
        {
            Hud_Notify(playerid, "warning", "Ikut Emote", "Warga tersebut sudah menghentikan emotenya.", 2800);
            return 1;
        }
        new Float:ta;
        GetPlayerFacingAngle(targetId, ta);
        SetPlayerFacingAngle(playerid, ta);
        if (Radial_PlayEmote(playerid, emIdx))
        {
            new tName[MAX_PLAYER_NAME + 1], msg[128];
            Player_GetRpName(targetId, tName, sizeof(tName));
            format(msg, sizeof(msg), "Menyinkronkan emote '%s' bersama %s.", gEmoteDefs[emIdx][emLabel], tName);
            Hud_SendToast(playerid, "success", "Ikut Emote", msg, 3200);
        }
        return 1;
    }

    if (!strcmp(action, "check_phys", true))
    {
        new Float:hp, Float:ap, tName[MAX_PLAYER_NAME + 1], msg[160];
        GetPlayerHealth(targetId, hp);
        GetPlayerArmour(targetId, ap);
        Player_GetRpName(targetId, tName, sizeof(tName));
        format(msg, sizeof(msg), "Kondisi %s: HP %.0f | Armor %.0f | Status: %s",
            tName, hp, ap, gPlayer[targetId][pKnockedDown] ? "PINGSAN / KRITIS" : "Sadar & Stabil");
        Hud_Notify(playerid, "info", "Cek Kondisi Fisik", msg, 5000);
        return 1;
    }
    if (!strcmp(action, "ems_revive", true))
    {
        new cmd[32]; format(cmd, sizeof(cmd), "/tolong %d", targetId);
        PC_EmulateCommand(playerid, cmd);
        return 1;
    }
    if (!strcmp(action, "ems_heal", true))
    {
        new cmd[32]; format(cmd, sizeof(cmd), "/obati %d", targetId);
        PC_EmulateCommand(playerid, cmd);
        return 1;
    }
    if (!strcmp(action, "sapd_cuff", true)) { FactionSvc_SapdToggleCuff(playerid, targetId); return 1; }
    if (!strcmp(action, "sapd_frisk", true)) { FactionSvc_SapdFrisk(playerid, targetId); return 1; }
    if (!strcmp(action, "mech_repair", true)) { PC_EmulateCommand(playerid, "/repair"); return 1; }
    if (!strcmp(action, "veh_lock", true)) { PC_EmulateCommand(playerid, "/kunci"); return 1; }
    if (!strcmp(action, "veh_open_trunk", true)) { PC_EmulateCommand(playerid, "/bagasi"); return 1; }

    if (!strcmp(action, "veh_door_fl", true) || !strcmp(action, "veh_door_fr", true)
        || !strcmp(action, "veh_door_rl", true) || !strcmp(action, "veh_door_rr", true))
    {
        if (gVehRuntime[targetId][vrActive] && gVehRuntime[targetId][vrLocked]
            && gVehRuntime[targetId][vrOwnerCharId] != gPlayer[playerid][pCharId])
        {
            Hud_Notify(playerid, "error", "Kendaraan Terkunci", "Pintu kendaraan ini sedang dikunci.", 2800);
            return 1;
        }
        new dFL, dFR, dRL, dRR;
        GetVehicleParamsCarDoors(targetId, dFL, dFR, dRL, dRR);
        if (dFL < 0) dFL = 0;
        if (dFR < 0) dFR = 0;
        if (dRL < 0) dRL = 0;
        if (dRR < 0) dRR = 0;

        new bool:opened = false;
        new doorName[32];
        if (!strcmp(action, "veh_door_fl", true))
        {
            dFL = (dFL == 1) ? 0 : 1;
            opened = (dFL == 1);
            format(doorName, sizeof(doorName), "Pintu Depan Kiri");
        }
        else if (!strcmp(action, "veh_door_fr", true))
        {
            dFR = (dFR == 1) ? 0 : 1;
            opened = (dFR == 1);
            format(doorName, sizeof(doorName), "Pintu Depan Kanan");
        }
        else if (!strcmp(action, "veh_door_rl", true))
        {
            dRL = (dRL == 1) ? 0 : 1;
            opened = (dRL == 1);
            format(doorName, sizeof(doorName), "Pintu Belakang Kiri");
        }
        else
        {
            dRR = (dRR == 1) ? 0 : 1;
            opened = (dRR == 1);
            format(doorName, sizeof(doorName), "Pintu Belakang Kanan");
        }
        SetVehicleParamsCarDoors(targetId, dFL, dFR, dRL, dRR);
        new msg[96];
        format(msg, sizeof(msg), "%s kendaraan %s.", doorName, opened ? "dibuka" : "ditutup");
        Hud_SendToast(playerid, "info", "Kendaraan", msg, 2400);
        return 1;
    }

    if (!strcmp(action, "veh_trunk", true) || !strcmp(action, "veh_hood", true))
    {
        if (gVehRuntime[targetId][vrActive] && gVehRuntime[targetId][vrLocked]
            && gVehRuntime[targetId][vrOwnerCharId] != gPlayer[playerid][pCharId])
        {
            Hud_Notify(playerid, "error", "Kendaraan Terkunci", "Kendaraan ini sedang dikunci.", 2800);
            return 1;
        }
        new eng, lights, alarm, doors, bonnet, boot, obj;
        GetVehicleParamsEx(targetId, eng, lights, alarm, doors, bonnet, boot, obj);
        if (!strcmp(action, "veh_trunk", true))
        {
            boot = (boot == 1) ? 0 : 1;
            if (gVehRuntime[targetId][vrActive]) gVehRuntime[targetId][vrBootOpen] = (boot == 1);
            SetVehicleParamsEx(targetId, eng, lights, alarm, doors, bonnet, boot, obj);
            Hud_SendToast(playerid, "info", "Kendaraan", boot ? "Bagasi kendaraan dibuka." : "Bagasi kendaraan ditutup.", 2400);
        }
        else
        {
            bonnet = (bonnet == 1) ? 0 : 1;
            SetVehicleParamsEx(targetId, eng, lights, alarm, doors, bonnet, boot, obj);
            Hud_SendToast(playerid, "info", "Kendaraan", bonnet ? "Kap mesin dibuka." : "Kap mesin ditutup.", 2400);
        }
        return 1;
    }
    return 1;
}

public OnTargetGiveCash(playerid, browserid, targetId, amount)
{
    if (browserid != BROWSER_ID_OXTARGET || !gPlayer[playerid][pLoggedIn]) return 1;
    OxTarget_ForceClose(playerid);

    if (playerid == targetId || targetId < 0 || targetId >= MAX_PLAYERS || !IsPlayerConnected(targetId) || !gPlayer[targetId][pLoggedIn])
    {
        Hud_Notify(playerid, "error", "Berikan Uang", "Target warga tidak ditemukan atau sudah keluar.", 3200);
        return 1;
    }
    if (gPlayer[playerid][pKnockedDown] || gFactionPlayer[playerid][fpCuffed])
    {
        Hud_Notify(playerid, "warning", "Berikan Uang", "Anda tidak dapat memberikan uang dalam kondisi saat ini.", 3200);
        return 1;
    }
    if (amount < 1 || amount > 1000000)
    {
        Hud_Notify(playerid, "warning", "Berikan Uang", "Nominal uang harus antara $1 hingga $1.000.000.", 3200);
        return 1;
    }
    if (gPlayer[playerid][pCash] < amount)
    {
        Hud_Notify(playerid, "error", "Saldo Tidak Cukup", "Uang tunai Anda tidak mencukupi untuk nominal tersebut.", 3400);
        return 1;
    }
    if (GetPlayerInterior(playerid) != GetPlayerInterior(targetId) || GetPlayerVirtualWorld(playerid) != GetPlayerVirtualWorld(targetId))
    {
        Hud_Notify(playerid, "warning", "Berikan Uang", "Target berada di ruangan berbeda.", 3000);
        return 1;
    }
    new Float:tx, Float:ty, Float:tz;
    GetPlayerPos(targetId, tx, ty, tz);
    if (!IsPlayerInRangeOfPoint(playerid, 4.5, tx, ty, tz))
    {
        Hud_Notify(playerid, "warning", "Berikan Uang", "Target terlalu jauh (maksimal 4.5 meter).", 3000);
        return 1;
    }
    if (gOxCashBusy[playerid] || gEconPlayer[playerid][epTxBusy] || gEconPlayer[targetId][epTxBusy])
    {
        Hud_Notify(playerid, "warning", "Berikan Uang", "Transaksi ekonomi sedang berlangsung, coba sesaat lagi.", 3000);
        return 1;
    }

    new tName[MAX_PLAYER_NAME + 1];
    Player_GetRpName(targetId, tName, sizeof(tName));

    gOxCashBusy[playerid] = true;
    gOxCashTargetPid[playerid] = targetId;
    gOxCashTargetCharId[playerid] = gPlayer[targetId][pCharId];
    gOxCashAmount[playerid] = amount;

    if (!Econ_Charge(playerid, ECON_WALLET_CASH, amount, "give_cash", tName,
        "Berikan uang tunai (Otot Mata)", "OnOxGiveCashCharged", targetId))
    {
        gOxCashBusy[playerid] = false;
        gOxCashTargetPid[playerid] = INVALID_PLAYER_ID;
        gOxCashTargetCharId[playerid] = 0;
        gOxCashAmount[playerid] = 0;
        Hud_Notify(playerid, "error", "Berikan Uang", "Gagal memproses transaksi uang tunai.", 3200);
    }
    return 1;
}

public OnOxGiveCashCharged(charId, playerid, ok, extraArg)
{
    #pragma unused charId
    if (playerid < 0 || playerid >= MAX_PLAYERS) return 1;

    new targetId = gOxCashTargetPid[playerid];
    new targetCharId = gOxCashTargetCharId[playerid];
    new amount = gOxCashAmount[playerid];
    gOxCashBusy[playerid] = false;
    gOxCashTargetPid[playerid] = INVALID_PLAYER_ID;
    gOxCashTargetCharId[playerid] = 0;
    gOxCashAmount[playerid] = 0;

    if (!ok || amount <= 0)
    {
        if (IsPlayerConnected(playerid))
        {
            Hud_Notify(playerid, "error", "Berikan Uang", "Transaksi gagal atau saldo tunai tidak mencukupi.", 3200);
        }
        return 1;
    }

    new gName[MAX_PLAYER_NAME + 1];
    if (IsPlayerConnected(playerid)) Player_GetRpName(playerid, gName, sizeof(gName));
    else format(gName, sizeof(gName), "Warga");

    if (targetId != extraArg || targetId < 0 || targetId >= MAX_PLAYERS
        || !IsPlayerConnected(targetId) || !gPlayer[targetId][pLoggedIn]
        || gPlayer[targetId][pCharId] != targetCharId)
    {
        // Target disconnect tepat saat debit berlangsung -> refund aman ke pengirim
        if (IsPlayerConnected(playerid))
        {
            Econ_Credit(playerid, ECON_WALLET_CASH, amount, "give_cash_refund", "Sistem Kota", "Refund target keluar saat transfer tunai");
            Hud_Notify(playerid, "warning", "Berikan Uang", "Target keluar sebelum uang diterima; dana dikembalikan.", 3600);
        }
        return 1;
    }

    if (!Econ_Credit(targetId, ECON_WALLET_CASH, amount, "recv_cash", gName, "Terima uang tunai (Otot Mata)"))
    {
        if (IsPlayerConnected(playerid))
        {
            Econ_Credit(playerid, ECON_WALLET_CASH, amount, "give_cash_refund", "Sistem Kota", "Refund gagal kredit target");
            Hud_Notify(playerid, "error", "Berikan Uang", "Gagal menyerahkan dana ke penerima; uang dikembalikan.", 3600);
        }
        return 1;
    }

    new tName[MAX_PLAYER_NAME + 1], msg[144];
    Player_GetRpName(targetId, tName, sizeof(tName));

    if (IsPlayerConnected(playerid))
    {
        if (GetPlayerState(playerid) == PLAYER_STATE_ONFOOT && !gPlayer[playerid][pKnockedDown])
        {
            ApplyAnimation(playerid, "DEALER", "shop_pay", 4.1, false, false, false, false, 0, SYNC_ALL);
        }
        format(msg, sizeof(msg), "Anda memberikan uang tunai $%d kepada %s.", amount, tName);
        Hud_Notify(playerid, "success", "Berikan Uang", msg, 3600);
        format(msg, sizeof(msg), "* %s menyerahkan sejumlah uang tunai kepada %s.", gName, tName);
        ChatUi_PushRange(playerid, 14.0, "local", "purple", gName, "RP", msg);
    }

    format(msg, sizeof(msg), "Anda menerima uang tunai $%d dari %s.", amount, gName);
    Hud_Notify(targetId, "success", "Terima Uang", msg, 3600);
    return 1;
}

CMD:lepasgendong(playerid, const params[])
{
    #pragma unused params
    if (!gPlayer[playerid][pLoggedIn]) return 1;
    if (!OxTarget_StopCarry(playerid, false))
    {
        Hud_Notify(playerid, "info", "Gendong Warga", "Anda tidak sedang menggendong atau digendong siapa pun.", 2800);
    }
    return 1;
}
alias:lepasgendong("uncarry", "turunkan")
