#if defined _SRC_JOBS_DB_MINIGAMES_INC
    #endinput
#endif
#define _SRC_JOBS_DB_MINIGAMES_INC

// =============================================================================
// FASE 3C — 5 PEKERJAAN DB & MINI-GAME KHUSUS KOTA IMPIAN ROLEPLAY
//   1. Petani (JOB_FARMER = 10): Tanam/Panen `weeds` DB + `lumbung` DB -> Pasar #5
//   2. Nelayan (JOB_FISHERMAN = 11): Perairan + CEF `minigame` (1028) `fishing_tension` -> Pasar #8
//   3. Recycler (JOB_RECYCLER = 12): 79 titik `trash` DB + 4 mesin olah -> Pasar #2
//   4. Mixer Beton (JOB_MIXER = 13): Batching Plant + CEF `minigame` (1028) `mixer_bar` + Truk Cement 524
//   5. Teknisi Listrik (JOB_ELECTRICIAN = 14): Grup/Party 2-4 pemain + 15 titik `socket` DB + CEF `electric_wire`
//
// Standar Anti-Regresi:
//   - 100% rewrite bersih open.mp (0 YSI, 0 easyDialog, 0 mysql_query sinkron, 0 %s SQL)
//   - 0 mutasi pCash/pBank langsung, 0 gettime(), 0 SendClientMessage, 0 TextDraw/Dialog
//   - 0 marker kerucut/cincin merah (19605/19606/1317), seluruh interaksi via ox_target + Dual-Channel GPS kuning
// =============================================================================

#define JOB3C_ACT_NONE              0
#define JOB3C_ACT_FARMER_HARVEST    1
#define JOB3C_ACT_RECYCLER_COLLECT  2
#define JOB3C_ACT_RECYCLER_PROC     3

#define JOB3C_MODEL_SOCKET          19129
#define JOB3C_MODEL_WEED_PADI       804
#define JOB3C_MODEL_WEED_CABE       2253
#define JOB3C_MODEL_WEED_TEBU       806

// 4 Mesin Pengolahan Daur Ulang Recycler (Bone County)
stock const Float:gRecyclerProcCoords[4][3] =
{
    {26.6877, 1384.8459, 9.2719},
    {26.6871, 1372.1544, 9.2719},
    {26.6879, 1359.6985, 9.2719},
    {26.6856, 1345.7262, 9.2719}
};

// -----------------------------------------------------------------------------
// 1. STRUKTUR DATA DB (weeds, lumbung, 79 trash, 15 socket) & GRUP LISTRIK
// -----------------------------------------------------------------------------

enum E_WEED_NODE
{
    bool:wnActive,
    wnDbId,
    wnCropType,        // 1 = Padi, 2 = Cabe, 3 = Tebu
    wnOwnerCharId,
    wnGrowthSec,
    Float:wnPosX,
    Float:wnPosY,
    Float:wnPosZ,
    wnInterior,
    wnVw,
    STREAMER_TAG_OBJECT:wnObj,
    STREAMER_TAG_3D_TEXT_LABEL:wnLabel
};

enum E_TRASH_NODE
{
    bool:tnActive,
    tnDbId,
    tnModelId,
    tnCooldownSec,
    tnInterior,
    tnVw,
    Float:tnPosX,
    Float:tnPosY,
    Float:tnPosZ,
    Float:tnRotX,
    Float:tnRotY,
    Float:tnRotZ,
    STREAMER_TAG_OBJECT:tnObj,
    STREAMER_TAG_3D_TEXT_LABEL:tnLabel
};

enum E_SOCKET_NODE
{
    bool:snActive,
    snDbId,
    Float:snPosX,
    Float:snPosY,
    Float:snPosZ,
    Float:snRotA,
    snInterior,
    snVw,
    STREAMER_TAG_OBJECT:snObj,
    STREAMER_TAG_3D_TEXT_LABEL:snLabel
};

enum E_ELECTRIC_GROUP
{
    bool:egActive,
    egLeaderPid,
    bool:egShiftRunning,
    egTargetSocketIdx,
    egFixedCount,
    egVanVid
};

static gWeedNodes[JOB3C_MAX_WEEDS][E_WEED_NODE];
static gTrashNodes[JOB3C_MAX_TRASH][E_TRASH_NODE];
static gTrashCount = 0;
static gSocketNodes[JOB3C_MAX_SOCKETS][E_SOCKET_NODE];
static gSocketCount = 0;

// Lumbung Tani global (disinkronkan dengan tabel `lumbung`)
static gLumbungPadi = 20;
static gLumbungCabe = 20;
static gLumbungTebu = 20;

// Grup / Party Teknisi Listrik (maks 16 grup, maks 4 anggota per grup)
static gElecGroups[JOB3C_ELECTRIC_MAX_GROUPS][E_ELECTRIC_GROUP];
static gElecPlayerGroup[MAX_PLAYERS];
static gElecInviteGroup[MAX_PLAYERS];
static gElecInviteExpire[MAX_PLAYERS];
static gElecSoloShift[MAX_PLAYERS];
static gElecSoloTarget[MAX_PLAYERS];
static gElecSoloVan[MAX_PLAYERS];

// State per-pemain Fase 3C
static gJob3cAct[MAX_PLAYERS];
static gJob3cNodeIdx[MAX_PLAYERS];
static gJob3cMgMode[MAX_PLAYERS];
static gJob3cMgCtx[MAX_PLAYERS];
static gJob3cMgExtra[MAX_PLAYERS];
static gJob3cPendSeedType[MAX_PLAYERS];
static gJob3cFisherBoatVid[MAX_PLAYERS];
static bool:gJob3cMixerActive[MAX_PLAYERS];
static gJob3cMixerStage[MAX_PLAYERS]; // 1 = racik, 2 = antar coran, 3 = kembali plant
static gJob3cMixerTruckVid[MAX_PLAYERS];
static gJob3cVehOwner[MAX_VEHICLES];

// Label & Map Icon Dunia Fase 3C
static STREAMER_TAG_3D_TEXT_LABEL:gJob3cLbls[8];
static STREAMER_TAG_MAP_ICON:gJob3cIcons[6];

forward OnJob3CLumbungLoaded();
forward OnJob3CWeedsLoaded();
forward OnJob3CWeedInserted(slot);
forward OnJob3CTrashLoaded();
forward OnJob3CSocketsLoaded();
forward OnJob3CProgressDone(playerid, seq, actCode);
forward OnJob3CFarmerSeedCharged(charId, playerid, ok, extraArg);
forward OnJob3CFarmerPlantConsumed(charId, playerid, ok, extraArg);
forward OnJob3CLumbungConsumed(charId, playerid, ok, extraArg);
forward OnJob3CFisherGearCharged(charId, playerid, ok, extraArg);
forward OnJob3CRecyclerConsumed(charId, playerid, ok, extraArg);
forward OnJob3CSimpleGrantDone(charId, playerid, ok, extraArg);
forward OnJob3CElecPayDone(charId, playerid, ok, extraArg);
forward OnJob3CMixerPayDone(charId, playerid, ok, extraArg);

// -----------------------------------------------------------------------------
// 2. HELPER UMUM & PEMUATAN DB ASINKRON
// -----------------------------------------------------------------------------

static stock Float:Job3C_Dist3D(Float:x1, Float:y1, Float:z1, Float:x2, Float:y2, Float:z2)
{
    new Float:dx = x1 - x2;
    new Float:dy = y1 - y2;
    new Float:dz = z1 - z2;
    return floatsqroot((dx * dx) + (dy * dy) + (dz * dz));
}

static stock Job3C_DestroyVeh(vid)
{
    if (vid != INVALID_VEHICLE_ID && vid > 0 && vid < MAX_VEHICLES)
    {
        gJob3cVehOwner[vid] = INVALID_PLAYER_ID;
        if (IsValidVehicle(vid))
        {
            DestroyVehicle(vid);
            Veh_ClearRuntime(vid);
        }
    }
}

static stock Job3C_GetWeedModel(cropType)
{
    if (cropType == 2) return JOB3C_MODEL_WEED_CABE;
    if (cropType == 3) return JOB3C_MODEL_WEED_TEBU;
    return JOB3C_MODEL_WEED_PADI;
}

static stock Job3C_GetWeedName(cropType, dest[], len)
{
    if (cropType == 2) format(dest, len, "Cabai Segar");
    else if (cropType == 3) format(dest, len, "Batang Tebu");
    else format(dest, len, "Padi Panen");
}

static stock Job3C_GetWeedItemId(cropType)
{
    if (cropType == 2) return JOB_ITEM_CABE;
    if (cropType == 3) return JOB_ITEM_TEBU;
    return JOB_ITEM_PADI;
}

static stock Job3C_UpdateWeedLabel(slot)
{
    if (slot < 0 || slot >= JOB3C_MAX_WEEDS || !gWeedNodes[slot][wnActive]) return;
    if (gWeedNodes[slot][wnLabel] == STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID) return;

    static cName[24], txt[112];
    Job3C_GetWeedName(gWeedNodes[slot][wnCropType], cName, sizeof(cName));
    if (gWeedNodes[slot][wnGrowthSec] <= 0)
    {
        format(txt, sizeof(txt), "{22C55E}[%s · SIAP PANEN]\n{FFFFFF}Bidik Tanaman [ALT + RMB]", cName);
    }
    else
    {
        format(txt, sizeof(txt), "{F5C842}[%s · TUMBUH]\n{FFFFFF}Sisa %d detik", cName, gWeedNodes[slot][wnGrowthSec]);
    }
    UpdateDynamic3DTextLabelText(gWeedNodes[slot][wnLabel], 0xFFFFFFFF, txt);
}

static stock Job3C_SaveLumbungDb()
{
    if (!Db_IsConnected()) return;
    static q[192];
    new total = gLumbungPadi + gLumbungCabe + gLumbungTebu;
    mysql_format(gDbHandle, q, sizeof(q),
        "UPDATE lumbung SET padi_stock=%d, cabe_stock=%d, tebu_stock=%d, total_stock=%d WHERE id=1",
        gLumbungPadi, gLumbungCabe, gLumbungTebu, total);
    mysql_tquery(gDbHandle, q);
}

static stock Job3C_UpdateLumbungLabel()
{
    if (gJob3cLbls[1] == STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID) return;
    static txt[160];
    format(txt, sizeof(txt), "{22C55E}[LUMBUNG TANI FLINT]\n{FFFFFF}Stok: Padi %d · Cabe %d · Tebu %d\nBidik [ALT + RMB] Setor/Ambil",
        gLumbungPadi, gLumbungCabe, gLumbungTebu);
    UpdateDynamic3DTextLabelText(gJob3cLbls[1], 0xFFFFFFFF, txt);
}

public Job3C_InitWorld()
{
    for (new v = 0; v < MAX_VEHICLES; v++) gJob3cVehOwner[v] = INVALID_PLAYER_ID;
    for (new g = 0; g < JOB3C_ELECTRIC_MAX_GROUPS; g++)
    {
        gElecGroups[g][egActive] = false;
        gElecGroups[g][egLeaderPid] = INVALID_PLAYER_ID;
        gElecGroups[g][egShiftRunning] = false;
        gElecGroups[g][egTargetSocketIdx] = -1;
        gElecGroups[g][egFixedCount] = 0;
        gElecGroups[g][egVanVid] = INVALID_VEHICLE_ID;
    }
    for (new p = 0; p < MAX_PLAYERS; p++)
    {
        gJob3cFisherBoatVid[p] = INVALID_VEHICLE_ID;
        gJob3cMixerTruckVid[p] = INVALID_VEHICLE_ID;
        gElecSoloVan[p] = INVALID_VEHICLE_ID;
        Job3C_ResetPlayer(p);
    }
    for (new i = 0; i < JOB3C_MAX_WEEDS; i++)
    {
        gWeedNodes[i][wnActive] = false;
        gWeedNodes[i][wnObj] = STREAMER_TAG_OBJECT:INVALID_STREAMER_ID;
        gWeedNodes[i][wnLabel] = STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID;
    }
    for (new i = 0; i < JOB3C_MAX_TRASH; i++)
    {
        gTrashNodes[i][tnActive] = false;
        gTrashNodes[i][tnObj] = STREAMER_TAG_OBJECT:INVALID_STREAMER_ID;
        gTrashNodes[i][tnLabel] = STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID;
    }
    for (new i = 0; i < JOB3C_MAX_SOCKETS; i++)
    {
        gSocketNodes[i][snActive] = false;
        gSocketNodes[i][snObj] = STREAMER_TAG_OBJECT:INVALID_STREAMER_ID;
        gSocketNodes[i][snLabel] = STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID;
    }
    for (new i = 0; i < 8; i++) gJob3cLbls[i] = STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID;
    for (new i = 0; i < 6; i++) gJob3cIcons[i] = STREAMER_TAG_MAP_ICON:INVALID_STREAMER_ID;

    Job3C_DestroyWorld();

    // Label & Map Icon 5 Markas Pekerjaan Fase 3C
    gJob3cLbls[0] = CreateDynamic3DTextLabel(
        "{22C55E}[TOKO BIBIT PERTANIAN]\n{FFFFFF}Beli Bibit Padi / Cabe / Tebu [ALT + RMB]",
        0xFFFFFFFF, JOB3C_FARMER_SEED_X, JOB3C_FARMER_SEED_Y, JOB3C_FARMER_SEED_Z + 0.65,
        16.0, INVALID_PLAYER_ID, INVALID_VEHICLE_ID, 1, 0, 0
    );
    gJob3cLbls[1] = CreateDynamic3DTextLabel(
        "{22C55E}[LUMBUNG TANI FLINT]\n{FFFFFF}Setor & Ambil Hasil Panen [ALT + RMB]",
        0xFFFFFFFF, JOB3C_FARMER_LUMBUNG_X, JOB3C_FARMER_LUMBUNG_Y, JOB3C_FARMER_LUMBUNG_Z + 0.65,
        16.0, INVALID_PLAYER_ID, INVALID_VEHICLE_ID, 1, 0, 0
    );
    gJob3cLbls[2] = CreateDynamic3DTextLabel(
        "{38BDF8}[DERMAGA NELAYAN]\n{FFFFFF}Memancing Mini-Game & Perahu Reefer [ALT + RMB]",
        0xFFFFFFFF, JOB3C_FISHER_PIER_X, JOB3C_FISHER_PIER_Y, JOB3C_FISHER_PIER_Z + 0.75,
        16.0, INVALID_PLAYER_ID, INVALID_VEHICLE_ID, 1, 0, 0
    );
    gJob3cLbls[3] = CreateDynamic3DTextLabel(
        "{22C55E}[MESIN DAUR ULANG RECYCLER]\n{FFFFFF}Olah Sampah -> Plastik / Kaca / Karet [ALT + RMB]",
        0xFFFFFFFF, JOB3C_RECYCLER_HQ_X, JOB3C_RECYCLER_HQ_Y, JOB3C_RECYCLER_HQ_Z + 0.65,
        16.0, INVALID_PLAYER_ID, INVALID_VEHICLE_ID, 1, 0, 0
    );
    gJob3cLbls[4] = CreateDynamic3DTextLabel(
        "{F5C842}[BATCHING PLANT MIXER BETON]\n{FFFFFF}Racik Beton Mini-Game & Kontrak Truk [ALT + RMB]",
        0xFFFFFFFF, JOB3C_MIXER_HQ_X, JOB3C_MIXER_HQ_Y, JOB3C_MIXER_HQ_Z + 0.75,
        16.0, INVALID_PLAYER_ID, INVALID_VEHICLE_ID, 1, 0, 0
    );
    gJob3cLbls[5] = CreateDynamic3DTextLabel(
        "{FACC15}[MARKAS TEKNISI LISTRIK]\n{FFFFFF}Shift Solo / Grup 2-4 Pemain (15 Socket) [ALT + RMB]",
        0xFFFFFFFF, JOB3C_ELECTRIC_HQ_X, JOB3C_ELECTRIC_HQ_Y, JOB3C_ELECTRIC_HQ_Z + 0.75,
        16.0, INVALID_PLAYER_ID, INVALID_VEHICLE_ID, 1, 0, 0
    );

    gJob3cIcons[0] = CreateDynamicMapIcon(JOB3C_FARMER_SEED_X, JOB3C_FARMER_SEED_Y, JOB3C_FARMER_SEED_Z, 56, 0, 0, 0, -1, 250.0, MAPICON_LOCAL);
    gJob3cIcons[1] = CreateDynamicMapIcon(JOB3C_FARMER_LUMBUNG_X, JOB3C_FARMER_LUMBUNG_Y, JOB3C_FARMER_LUMBUNG_Z, 56, 0, 0, 0, -1, 250.0, MAPICON_LOCAL);
    gJob3cIcons[2] = CreateDynamicMapIcon(JOB3C_FISHER_PIER_X, JOB3C_FISHER_PIER_Y, JOB3C_FISHER_PIER_Z, 9, 0, 0, 0, -1, 250.0, MAPICON_LOCAL);
    gJob3cIcons[3] = CreateDynamicMapIcon(JOB3C_RECYCLER_HQ_X, JOB3C_RECYCLER_HQ_Y, JOB3C_RECYCLER_HQ_Z, 56, 0, 0, 0, -1, 250.0, MAPICON_LOCAL);
    gJob3cIcons[4] = CreateDynamicMapIcon(JOB3C_MIXER_HQ_X, JOB3C_MIXER_HQ_Y, JOB3C_MIXER_HQ_Z, 56, 0, 0, 0, -1, 250.0, MAPICON_LOCAL);
    gJob3cIcons[5] = CreateDynamicMapIcon(JOB3C_ELECTRIC_HQ_X, JOB3C_ELECTRIC_HQ_Y, JOB3C_ELECTRIC_HQ_Z, 56, 0, 0, 0, -1, 250.0, MAPICON_LOCAL);

    if (Db_IsConnected())
    {
        mysql_tquery(gDbHandle, "SELECT padi_stock, cabe_stock, tebu_stock FROM lumbung WHERE id=1 LIMIT 1", "OnJob3CLumbungLoaded");
        mysql_tquery(gDbHandle, "SELECT id, crop_type, owner_char_id, growth_sec, pos_x, pos_y, pos_z, interior, virtual_world FROM weeds WHERE active=1 ORDER BY id ASC LIMIT 128", "OnJob3CWeedsLoaded");
        mysql_tquery(gDbHandle, "SELECT id, model_id, cooldown_sec, interior, virtual_world, pos_x, pos_y, pos_z, rot_x, rot_y, rot_z FROM trash WHERE active=1 ORDER BY id ASC LIMIT 96", "OnJob3CTrashLoaded");
        mysql_tquery(gDbHandle, "SELECT id, pos_x, pos_y, pos_z, rot_a, interior, virtual_world FROM socket WHERE active=1 ORDER BY id ASC LIMIT 24", "OnJob3CSocketsLoaded");
    }
    print("[JOBS][3C] 5 Pekerjaan DB & Mini-Game diinisialisasi (Petani, Nelayan, Recycler, Mixer, Teknisi Listrik).");
    return 1;
}

public OnJob3CLumbungLoaded()
{
    if (cache_num_rows() > 0)
    {
        cache_get_value_name_int(0, "padi_stock", gLumbungPadi);
        cache_get_value_name_int(0, "cabe_stock", gLumbungCabe);
        cache_get_value_name_int(0, "tebu_stock", gLumbungTebu);
        Job3C_UpdateLumbungLabel();
    }
    printf("[JOBS][3C] Lumbung dimuat (Padi=%d, Cabe=%d, Tebu=%d).", gLumbungPadi, gLumbungCabe, gLumbungTebu);
    return 1;
}

public OnJob3CWeedsLoaded()
{
    new rows = cache_num_rows();
    new loaded = 0;
    for (new r = 0; r < rows && r < JOB3C_MAX_WEEDS; r++)
    {
        gWeedNodes[r][wnActive] = true;
        cache_get_value_name_int(r, "id", gWeedNodes[r][wnDbId]);
        cache_get_value_name_int(r, "crop_type", gWeedNodes[r][wnCropType]);
        cache_get_value_name_int(r, "owner_char_id", gWeedNodes[r][wnOwnerCharId]);
        cache_get_value_name_int(r, "growth_sec", gWeedNodes[r][wnGrowthSec]);
        cache_get_value_name_float(r, "pos_x", gWeedNodes[r][wnPosX]);
        cache_get_value_name_float(r, "pos_y", gWeedNodes[r][wnPosY]);
        cache_get_value_name_float(r, "pos_z", gWeedNodes[r][wnPosZ]);
        cache_get_value_name_int(r, "interior", gWeedNodes[r][wnInterior]);
        cache_get_value_name_int(r, "virtual_world", gWeedNodes[r][wnVw]);

        gWeedNodes[r][wnObj] = CreateDynamicObject(
            Job3C_GetWeedModel(gWeedNodes[r][wnCropType]),
            gWeedNodes[r][wnPosX], gWeedNodes[r][wnPosY], gWeedNodes[r][wnPosZ] - 0.85,
            0.0, 0.0, 0.0, gWeedNodes[r][wnVw], gWeedNodes[r][wnInterior], -1, 100.0
        );
        gWeedNodes[r][wnLabel] = CreateDynamic3DTextLabel(
            "{22C55E}[TANAMAN]", 0xFFFFFFFF,
            gWeedNodes[r][wnPosX], gWeedNodes[r][wnPosY], gWeedNodes[r][wnPosZ] + 0.25,
            10.0, INVALID_PLAYER_ID, INVALID_VEHICLE_ID, 1, gWeedNodes[r][wnVw], gWeedNodes[r][wnInterior]
        );
        Job3C_UpdateWeedLabel(r);
        loaded++;
    }
    printf("[JOBS][3C] Memuat %d tanaman aktif dari tabel `weeds`.", loaded);
    return 1;
}

public OnJob3CTrashLoaded()
{
    new rows = cache_num_rows();
    gTrashCount = 0;
    for (new r = 0; r < rows && gTrashCount < JOB3C_MAX_TRASH; r++)
    {
        new i = gTrashCount++;
        gTrashNodes[i][tnActive] = true;
        cache_get_value_name_int(r, "id", gTrashNodes[i][tnDbId]);
        cache_get_value_name_int(r, "model_id", gTrashNodes[i][tnModelId]);
        cache_get_value_name_int(r, "cooldown_sec", gTrashNodes[i][tnCooldownSec]);
        cache_get_value_name_int(r, "interior", gTrashNodes[i][tnInterior]);
        cache_get_value_name_int(r, "virtual_world", gTrashNodes[i][tnVw]);
        cache_get_value_name_float(r, "pos_x", gTrashNodes[i][tnPosX]);
        cache_get_value_name_float(r, "pos_y", gTrashNodes[i][tnPosY]);
        cache_get_value_name_float(r, "pos_z", gTrashNodes[i][tnPosZ]);
        cache_get_value_name_float(r, "rot_x", gTrashNodes[i][tnRotX]);
        cache_get_value_name_float(r, "rot_y", gTrashNodes[i][tnRotY]);
        cache_get_value_name_float(r, "rot_z", gTrashNodes[i][tnRotZ]);
        if (gTrashNodes[i][tnModelId] <= 0) gTrashNodes[i][tnModelId] = 1300;

        gTrashNodes[i][tnObj] = CreateDynamicObject(
            gTrashNodes[i][tnModelId],
            gTrashNodes[i][tnPosX], gTrashNodes[i][tnPosY], gTrashNodes[i][tnPosZ],
            gTrashNodes[i][tnRotX], gTrashNodes[i][tnRotY], gTrashNodes[i][tnRotZ],
            gTrashNodes[i][tnVw], gTrashNodes[i][tnInterior], -1, 120.0
        );
        gTrashNodes[i][tnLabel] = CreateDynamic3DTextLabel(
            "{22C55E}[TITIK SAMPAH RECYCLER]\n{FFFFFF}Kumpulkan Rongsokan [ALT + RMB]",
            0xFFFFFFFF, gTrashNodes[i][tnPosX], gTrashNodes[i][tnPosY], gTrashNodes[i][tnPosZ] + 0.55,
            8.5, INVALID_PLAYER_ID, INVALID_VEHICLE_ID, 1, gTrashNodes[i][tnVw], gTrashNodes[i][tnInterior]
        );
    }
    printf("[JOBS][3C] Memuat %d titik sampah Recycler dari tabel `trash`.", gTrashCount);
    return 1;
}

public OnJob3CSocketsLoaded()
{
    new rows = cache_num_rows();
    gSocketCount = 0;
    for (new r = 0; r < rows && gSocketCount < JOB3C_MAX_SOCKETS; r++)
    {
        new i = gSocketCount++;
        gSocketNodes[i][snActive] = true;
        cache_get_value_name_int(r, "id", gSocketNodes[i][snDbId]);
        cache_get_value_name_float(r, "pos_x", gSocketNodes[i][snPosX]);
        cache_get_value_name_float(r, "pos_y", gSocketNodes[i][snPosY]);
        cache_get_value_name_float(r, "pos_z", gSocketNodes[i][snPosZ]);
        cache_get_value_name_float(r, "rot_a", gSocketNodes[i][snRotA]);
        cache_get_value_name_int(r, "interior", gSocketNodes[i][snInterior]);
        cache_get_value_name_int(r, "virtual_world", gSocketNodes[i][snVw]);

        gSocketNodes[i][snObj] = CreateDynamicObject(
            JOB3C_MODEL_SOCKET,
            gSocketNodes[i][snPosX], gSocketNodes[i][snPosY], gSocketNodes[i][snPosZ],
            0.0, 0.0, gSocketNodes[i][snRotA],
            gSocketNodes[i][snVw], gSocketNodes[i][snInterior], -1, 120.0
        );
        static sLbl[96];
        format(sLbl, sizeof(sLbl), "{FACC15}[PANEL LISTRIK #%d]\n{FFFFFF}Perbaiki Kabel [ALT + RMB]", gSocketNodes[i][snDbId]);
        gSocketNodes[i][snLabel] = CreateDynamic3DTextLabel(
            sLbl, 0xFFFFFFFF, gSocketNodes[i][snPosX], gSocketNodes[i][snPosY], gSocketNodes[i][snPosZ] + 0.65,
            12.0, INVALID_PLAYER_ID, INVALID_VEHICLE_ID, 1, gSocketNodes[i][snVw], gSocketNodes[i][snInterior]
        );
    }
    printf("[JOBS][3C] Memuat %d titik panel listrik dari tabel `socket`.", gSocketCount);
    return 1;
}

public Job3C_DestroyWorld()
{
    for (new i = 0; i < 8; i++)
    {
        if (gJob3cLbls[i] != STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID)
        {
            DestroyDynamic3DTextLabel(gJob3cLbls[i]);
            gJob3cLbls[i] = STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID;
        }
    }
    for (new i = 0; i < 6; i++)
    {
        if (gJob3cIcons[i] != STREAMER_TAG_MAP_ICON:INVALID_STREAMER_ID)
        {
            DestroyDynamicMapIcon(gJob3cIcons[i]);
            gJob3cIcons[i] = STREAMER_TAG_MAP_ICON:INVALID_STREAMER_ID;
        }
    }
    for (new i = 0; i < JOB3C_MAX_WEEDS; i++)
    {
        if (gWeedNodes[i][wnObj] != STREAMER_TAG_OBJECT:INVALID_STREAMER_ID) DestroyDynamicObject(gWeedNodes[i][wnObj]);
        if (gWeedNodes[i][wnLabel] != STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID) DestroyDynamic3DTextLabel(gWeedNodes[i][wnLabel]);
        gWeedNodes[i][wnObj] = STREAMER_TAG_OBJECT:INVALID_STREAMER_ID;
        gWeedNodes[i][wnLabel] = STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID;
        gWeedNodes[i][wnActive] = false;
    }
    for (new i = 0; i < JOB3C_MAX_TRASH; i++)
    {
        if (gTrashNodes[i][tnObj] != STREAMER_TAG_OBJECT:INVALID_STREAMER_ID) DestroyDynamicObject(gTrashNodes[i][tnObj]);
        if (gTrashNodes[i][tnLabel] != STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID) DestroyDynamic3DTextLabel(gTrashNodes[i][tnLabel]);
        gTrashNodes[i][tnObj] = STREAMER_TAG_OBJECT:INVALID_STREAMER_ID;
        gTrashNodes[i][tnLabel] = STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID;
        gTrashNodes[i][tnActive] = false;
    }
    gTrashCount = 0;
    for (new i = 0; i < JOB3C_MAX_SOCKETS; i++)
    {
        if (gSocketNodes[i][snObj] != STREAMER_TAG_OBJECT:INVALID_STREAMER_ID) DestroyDynamicObject(gSocketNodes[i][snObj]);
        if (gSocketNodes[i][snLabel] != STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID) DestroyDynamic3DTextLabel(gSocketNodes[i][snLabel]);
        gSocketNodes[i][snObj] = STREAMER_TAG_OBJECT:INVALID_STREAMER_ID;
        gSocketNodes[i][snLabel] = STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID;
        gSocketNodes[i][snActive] = false;
    }
    gSocketCount = 0;
    return 1;
}

public Job3C_ResetPlayer(playerid)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS) return 0;
    gJob3cAct[playerid] = JOB3C_ACT_NONE;
    gJob3cNodeIdx[playerid] = -1;
    gJob3cMgMode[playerid] = -1;
    gJob3cMgCtx[playerid] = 0;
    gJob3cMgExtra[playerid] = -1;
    gJob3cPendSeedType[playerid] = 0;
    Job3C_DestroyVeh(gJob3cFisherBoatVid[playerid]);
    gJob3cFisherBoatVid[playerid] = INVALID_VEHICLE_ID;
    Job3C_DestroyVeh(gJob3cMixerTruckVid[playerid]);
    gJob3cMixerTruckVid[playerid] = INVALID_VEHICLE_ID;
    gJob3cMixerActive[playerid] = false;
    gJob3cMixerStage[playerid] = 0;
    Job3C_DestroyVeh(gElecSoloVan[playerid]);
    gElecSoloVan[playerid] = INVALID_VEHICLE_ID;
    gElecSoloShift[playerid] = 0;
    gElecSoloTarget[playerid] = -1;
    gElecPlayerGroup[playerid] = -1;
    gElecInviteGroup[playerid] = -1;
    gElecInviteExpire[playerid] = 0;
    return 1;
}

public Job3C_CancelAll(playerid, bool:silent)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS) return 0;
    if (gJob3cMgCtx[playerid] != 0)
    {
        gJob3cMgMode[playerid] = -1;
        gJob3cMgCtx[playerid] = 0;
        gJob3cMgExtra[playerid] = -1;
        if (IsPlayerConnected(playerid))
        {
            TogglePlayerControllable(playerid, true);
            CefBridge_CloseMinigame(playerid);
        }
    }
    gJob3cAct[playerid] = JOB3C_ACT_NONE;
    gJob3cNodeIdx[playerid] = -1;

    if (gJob3cFisherBoatVid[playerid] != INVALID_VEHICLE_ID)
    {
        Job3C_DestroyVeh(gJob3cFisherBoatVid[playerid]);
        gJob3cFisherBoatVid[playerid] = INVALID_VEHICLE_ID;
    }
    if (gJob3cMixerActive[playerid])
    {
        Job3C_DestroyVeh(gJob3cMixerTruckVid[playerid]);
        gJob3cMixerTruckVid[playerid] = INVALID_VEHICLE_ID;
        gJob3cMixerActive[playerid] = false;
        gJob3cMixerStage[playerid] = 0;
        if (IsPlayerConnected(playerid)) Minimap_ClearJobCheckpoint(playerid);
    }
    Job3C_ElectricLeaveGroup(playerid, silent);
    if (gElecSoloShift[playerid])
    {
        Job3C_DestroyVeh(gElecSoloVan[playerid]);
        gElecSoloVan[playerid] = INVALID_VEHICLE_ID;
        gElecSoloShift[playerid] = 0;
        gElecSoloTarget[playerid] = -1;
        if (IsPlayerConnected(playerid)) Minimap_ClearJobCheckpoint(playerid);
    }
    return 1;
}

static stock bool:Job3C_CheckBusy(playerid, const title[])
{
    if (gJob3cAct[playerid] != JOB3C_ACT_NONE || gJob3cMgCtx[playerid] != 0
        || gJobPlayer[playerid][jpWorkAct] != JOB_ACT_NONE
        || Inv_IsTxBusy(playerid) || ProgressBar_IsActive(playerid) || gPlayer[playerid][pMinigameOpen])
    {
        Hud_Notify(playerid, "warning", title, "Selesaikan aktivitas atau mini-game Anda terlebih dahulu.", 3000);
        return true;
    }
    return false;
}

// -----------------------------------------------------------------------------
// 3. PETANI (JOB_FARMER = 10 — weeds DB & lumbung DB)
// -----------------------------------------------------------------------------

stock bool:Job3C_FarmerBuySeed(playerid, cropType)
{
    if (!gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pJobId] != JOB_FARMER)
    {
        Hud_Notify(playerid, "warning", "Petani", "Daftar profesi Petani di Disnaker terlebih dahulu.", 3800);
        return false;
    }
    if (Job3C_CheckBusy(playerid, "Petani")) return false;
    new price = (cropType == 2) ? 50 : ((cropType == 3) ? 45 : 40);
    if (gPlayer[playerid][pCash] < price)
    {
        Hud_Notify(playerid, "warning", "Toko Bibit", "Uang tunai Anda tidak cukup untuk membeli 2x bibit.", 3400);
        return false;
    }
    gJob3cPendSeedType[playerid] = cropType;
    if (!Econ_Charge(playerid, ECON_WALLET_CASH, price, "farmer_seed", "Toko Bibit Pertanian", "Beli 2x Bibit Tani", "OnJob3CFarmerSeedCharged", cropType))
    {
        Hud_Notify(playerid, "error", "Toko Bibit", "Transaksi gagal dimulai. Coba sesaat lagi.", 3200);
        return false;
    }
    return true;
}

public OnJob3CFarmerSeedCharged(charId, playerid, ok, extraArg)
{
    #pragma unused charId
    if (playerid == INVALID_PLAYER_ID || !IsPlayerConnected(playerid)) return 1;
    if (ok != 1)
    {
        Hud_Notify(playerid, "error", "Toko Bibit", "Pembelian bibit gagal atau saldo kurang.", 3200);
        return 1;
    }
    new itemId = (extraArg == 2) ? JOB_ITEM_BIBIT_CABE : ((extraArg == 3) ? JOB_ITEM_BIBIT_TEBU : JOB_ITEM_BIBIT_PADI);
    Inv_JobGrantItem(playerid, itemId, 2, "Beli Bibit Tani", "OnJob3CSimpleGrantDone", 1);
    return 1;
}

stock bool:Job3C_FarmerPlant(playerid, cropType)
{
    if (!gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pJobId] != JOB_FARMER)
    {
        Hud_Notify(playerid, "warning", "Petani", "Daftar profesi Petani di Disnaker terlebih dahulu.", 3800);
        return false;
    }
    if (GetPlayerState(playerid) != PLAYER_STATE_ONFOOT || gPlayer[playerid][pKnockedDown]) return false;
    if (GetPlayerInterior(playerid) != 0 || GetPlayerVirtualWorld(playerid) != 0) return false;
    if (Job3C_CheckBusy(playerid, "Petani")) return false;

    if (!IsPlayerInRangeOfPoint(playerid, 65.0, JOB3C_FARMER_LUMBUNG_X, JOB3C_FARMER_LUMBUNG_Y, JOB3C_FARMER_LUMBUNG_Z)
        && !IsPlayerInRangeOfPoint(playerid, 65.0, JOB3C_FARMER_SEED_X, JOB3C_FARMER_SEED_Y, JOB3C_FARMER_SEED_Z))
    {
        Hud_Notify(playerid, "warning", "Ladang Tani", "Anda harus berada di area ladang pertanian (Flint County / sekitar Toko Bibit).", 4000);
        return false;
    }

    // Jika cropType == 0, deteksi otomatis bibit apa pun yang dimiliki di tas
    if (cropType < 1 || cropType > 3)
    {
        if (Inv_FindSlotWithItem(playerid, JOB_ITEM_BIBIT_PADI, 1) != -1) cropType = 1;
        else if (Inv_FindSlotWithItem(playerid, JOB_ITEM_BIBIT_CABE, 1) != -1) cropType = 2;
        else if (Inv_FindSlotWithItem(playerid, JOB_ITEM_BIBIT_TEBU, 1) != -1) cropType = 3;
        else
        {
            Hud_Notify(playerid, "warning", "Petani", "Anda tidak memiliki Bibit Padi/Cabe/Tebu. Beli di Toko Bibit terlebih dahulu.", 3800);
            return false;
        }
    }

    new seedItem = (cropType == 2) ? JOB_ITEM_BIBIT_CABE : ((cropType == 3) ? JOB_ITEM_BIBIT_TEBU : JOB_ITEM_BIBIT_PADI);
    new slot = Inv_FindSlotWithItem(playerid, seedItem, 1);
    if (slot == -1)
    {
        Hud_Notify(playerid, "warning", "Petani", "Bibit jenis tersebut tidak tersedia di tas Anda.", 3400);
        return false;
    }

    new freeSlot = -1;
    for (new i = 0; i < JOB3C_MAX_WEEDS; i++)
    {
        if (!gWeedNodes[i][wnActive]) { freeSlot = i; break; }
    }
    if (freeSlot == -1)
    {
        Hud_Notify(playerid, "warning", "Ladang Penuh", "Kapasitas tanaman di ladang sedang penuh. Panen tanaman yang sudah matang terlebih dahulu.", 4000);
        return false;
    }

    gJob3cNodeIdx[playerid] = freeSlot;
    gJob3cPendSeedType[playerid] = cropType;
    if (!Inv_JobConsumeItem(playerid, slot, seedItem, 1, "Tanam Bibit Tani", "OnJob3CFarmerPlantConsumed", cropType))
    {
        Hud_Notify(playerid, "error", "Petani", "Gagal menanam bibit. Coba sesaat lagi.", 3200);
        return false;
    }
    return true;
}

public OnJob3CFarmerPlantConsumed(charId, playerid, ok, extraArg)
{
    if (ok != 1 || playerid == INVALID_PLAYER_ID || !IsPlayerConnected(playerid)) return 1;

    new slot = -1;
    for (new i = 0; i < JOB3C_MAX_WEEDS; i++)
    {
        if (!gWeedNodes[i][wnActive]) { slot = i; break; }
    }
    if (slot == -1) return 1;

    new Float:px, Float:py, Float:pz;
    GetPlayerPos(playerid, px, py, pz);
    ApplyAnimation(playerid, "BOMBER", "BOM_Plant", 4.1, false, false, false, false, 0, SYNC_ALL);

    gWeedNodes[slot][wnActive] = true;
    gWeedNodes[slot][wnDbId] = 0;
    gWeedNodes[slot][wnCropType] = extraArg;
    gWeedNodes[slot][wnOwnerCharId] = charId;
    gWeedNodes[slot][wnGrowthSec] = 45;
    gWeedNodes[slot][wnPosX] = px;
    gWeedNodes[slot][wnPosY] = py;
    gWeedNodes[slot][wnPosZ] = pz;
    gWeedNodes[slot][wnInterior] = 0;
    gWeedNodes[slot][wnVw] = 0;

    gWeedNodes[slot][wnObj] = CreateDynamicObject(
        Job3C_GetWeedModel(extraArg), px, py, pz - 0.85, 0.0, 0.0, 0.0, 0, 0, -1, 100.0
    );
    gWeedNodes[slot][wnLabel] = CreateDynamic3DTextLabel(
        "{F5C842}[TANAMAN]", 0xFFFFFFFF, px, py, pz + 0.25, 10.0, INVALID_PLAYER_ID, INVALID_VEHICLE_ID, 1, 0, 0
    );
    Job3C_UpdateWeedLabel(slot);

    if (Db_IsConnected())
    {
        static q[256];
        mysql_format(gDbHandle, q, sizeof(q),
            "INSERT INTO weeds (crop_type, owner_char_id, growth_sec, pos_x, pos_y, pos_z, interior, virtual_world, active) VALUES (%d, %d, 45, %f, %f, %f, 0, 0, 1)",
            extraArg, charId, px, py, pz);
        mysql_tquery(gDbHandle, q, "OnJob3CWeedInserted", "i", slot);
    }

    Hud_Notify(playerid, "success", "Tanaman Ditanam", "Bibit berhasil ditanam! Tunggu 45 detik lalu bidik tanaman dengan [ALT + RMB] untuk memanen.", 4500);
    return 1;
}

public OnJob3CWeedInserted(slot)
{
    if (slot >= 0 && slot < JOB3C_MAX_WEEDS && gWeedNodes[slot][wnActive])
    {
        gWeedNodes[slot][wnDbId] = cache_insert_id();
    }
    return 1;
}

stock bool:Job3C_FarmerHarvest(playerid, weedSlot)
{
    if (!gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pJobId] != JOB_FARMER)
    {
        Hud_Notify(playerid, "warning", "Petani", "Hanya Petani yang dapat memanen tanaman ladang.", 3500);
        return false;
    }
    if (weedSlot < 0 || weedSlot >= JOB3C_MAX_WEEDS || !gWeedNodes[weedSlot][wnActive]) return false;
    if (Job3C_CheckBusy(playerid, "Petani")) return false;
    if (!IsPlayerInRangeOfPoint(playerid, 4.0, gWeedNodes[weedSlot][wnPosX], gWeedNodes[weedSlot][wnPosY], gWeedNodes[weedSlot][wnPosZ]))
    {
        Hud_Notify(playerid, "warning", "Petani", "Mendekatlah ke tanaman terlebih dahulu.", 3000);
        return false;
    }
    if (gWeedNodes[weedSlot][wnGrowthSec] > 0)
    {
        static msg[96];
        format(msg, sizeof(msg), "Tanaman masih tumbuh (%d detik lagi sebelum siap panen).", gWeedNodes[weedSlot][wnGrowthSec]);
        Hud_Notify(playerid, "info", "Belum Siap Panen", msg, 3200);
        return false;
    }

    gJob3cAct[playerid] = JOB3C_ACT_FARMER_HARVEST;
    gJob3cNodeIdx[playerid] = weedSlot;
    ApplyAnimation(playerid, "BOMBER", "BOM_Plant", 4.1, true, false, false, false, 0, SYNC_ALL);
    if (!ProgressBar_Start(playerid, "Memanen Tanaman Ladang...", 3200, "OnJob3CProgressDone", gJobPlayer[playerid][jpSessionSeq], JOB3C_ACT_FARMER_HARVEST))
    {
        gJob3cAct[playerid] = JOB3C_ACT_NONE;
        ClearAnimations(playerid, SYNC_ALL);
        return false;
    }
    return true;
}

stock bool:Job3C_LumbungDeposit(playerid)
{
    if (!gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pJobId] != JOB_FARMER)
    {
        Hud_Notify(playerid, "warning", "Lumbung Tani", "Hanya Petani yang dapat menyetor ke Lumbung Tani.", 3500);
        return false;
    }
    if (Job3C_CheckBusy(playerid, "Lumbung Tani")) return false;
    new cropType = 0, itemId = 0, slot = Inv_FindSlotWithItem(playerid, JOB_ITEM_PADI, 2);
    if (slot != -1) { cropType = 1; itemId = JOB_ITEM_PADI; }
    else
    {
        slot = Inv_FindSlotWithItem(playerid, JOB_ITEM_CABE, 2);
        if (slot != -1) { cropType = 2; itemId = JOB_ITEM_CABE; }
        else
        {
            slot = Inv_FindSlotWithItem(playerid, JOB_ITEM_TEBU, 2);
            if (slot != -1) { cropType = 3; itemId = JOB_ITEM_TEBU; }
            else
            {
                Hud_Notify(playerid, "warning", "Lumbung Tani", "Anda butuh minimal 2x Padi/Cabe/Tebu dalam 1 slot untuk disetor.", 3800);
                return false;
            }
        }
    }
    return Inv_JobConsumeItem(playerid, slot, itemId, 2, "Setor Lumbung Tani", "OnJob3CLumbungConsumed", cropType);
}

public OnJob3CLumbungConsumed(charId, playerid, ok, extraArg)
{
    #pragma unused charId
    if (ok != 1 || playerid == INVALID_PLAYER_ID || !IsPlayerConnected(playerid)) return 1;

    if (extraArg == 1) gLumbungPadi += 2;
    else if (extraArg == 2) gLumbungCabe += 2;
    else gLumbungTebu += 2;
    Job3C_SaveLumbungDb();
    Job3C_UpdateLumbungLabel();

    Econ_Credit(playerid, ECON_WALLET_CASH, 240, "lumbung_deposit", "Lumbung Tani Flint", "Setor 2x Hasil Panen ke Lumbung");
    JobWorker_AddExp(playerid, 3);
    Hud_Notify(playerid, "success", "Lumbung Tani", "2x hasil panen disetor ke Lumbung! Anda menerima insentif tunai $240 (+3 EXP).", 4200);
    return 1;
}

stock bool:Job3C_LumbungWithdraw(playerid)
{
    if (!gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pJobId] != JOB_FARMER)
    {
        Hud_Notify(playerid, "warning", "Lumbung Tani", "Hanya Petani yang dapat mengambil stok distribusi Lumbung.", 3500);
        return false;
    }
    if (Job3C_CheckBusy(playerid, "Lumbung Tani")) return false;
    new itemId = 0;
    if (gLumbungPadi >= 2) { gLumbungPadi -= 2; itemId = JOB_ITEM_PADI; }
    else if (gLumbungCabe >= 2) { gLumbungCabe -= 2; itemId = JOB_ITEM_CABE; }
    else if (gLumbungTebu >= 2) { gLumbungTebu -= 2; itemId = JOB_ITEM_TEBU; }
    else
    {
        Hud_Notify(playerid, "warning", "Lumbung Kosong", "Stok hasil panen di Lumbung Tani sedang habis. Tanam & panen terlebih dahulu.", 3800);
        return false;
    }
    Job3C_SaveLumbungDb();
    Job3C_UpdateLumbungLabel();
    Inv_JobGrantItem(playerid, itemId, 2, "Ambil Stok Lumbung", "OnJob3CSimpleGrantDone", 2);
    return true;
}

// -----------------------------------------------------------------------------
// 4. NELAYAN (JOB_FISHERMAN = 11 — CEF minigame 1028 mode fishing_tension)
// -----------------------------------------------------------------------------

stock bool:Job3C_FisherBuyGear(playerid)
{
    if (!gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pJobId] != JOB_FISHERMAN)
    {
        Hud_Notify(playerid, "warning", "Nelayan", "Daftar profesi Nelayan di Disnaker terlebih dahulu.", 3800);
        return false;
    }
    if (Job3C_CheckBusy(playerid, "Nelayan")) return false;
    if (gPlayer[playerid][pCash] < 120)
    {
        Hud_Notify(playerid, "warning", "Dermaga Nelayan", "Uang tunai Anda kurang ($120 untuk Alat Pancing).", 3400);
        return false;
    }
    return Econ_Charge(playerid, ECON_WALLET_CASH, 120, "fisher_gear", "Dermaga Nelayan", "Beli Alat Pancing", "OnJob3CFisherGearCharged", 0);
}

public OnJob3CFisherGearCharged(charId, playerid, ok, extraArg)
{
    #pragma unused charId, extraArg
    if (playerid == INVALID_PLAYER_ID || !IsPlayerConnected(playerid)) return 1;
    if (ok != 1)
    {
        Hud_Notify(playerid, "error", "Dermaga Nelayan", "Gagal membeli alat pancing.", 3200);
        return 1;
    }
    Inv_JobGrantItem(playerid, JOB_ITEM_PANCINGAN, 1, "Beli Alat Pancing", "OnJob3CSimpleGrantDone", 3);
    return 1;
}

stock bool:Job3C_FisherToggleBoat(playerid)
{
    if (!gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pJobId] != JOB_FISHERMAN)
    {
        Hud_Notify(playerid, "warning", "Nelayan", "Daftar profesi Nelayan di Disnaker terlebih dahulu.", 3800);
        return false;
    }
    if (gJob3cFisherBoatVid[playerid] != INVALID_VEHICLE_ID)
    {
        Job3C_DestroyVeh(gJob3cFisherBoatVid[playerid]);
        gJob3cFisherBoatVid[playerid] = INVALID_VEHICLE_ID;
        Minimap_ClearJobCheckpoint(playerid);
        Hud_Notify(playerid, "info", "Perahu Nelayan", "Perahu Reefer telah dikembalikan ke dermaga.", 3200);
        return true;
    }
    new vid = Veh_SpawnJobVehicle(playerid, 453, JOB3C_FISHER_BOAT_X, JOB3C_FISHER_BOAT_Y, JOB3C_FISHER_BOAT_Z, 180.0, 1, 3, "NELAYAN");
    if (vid == INVALID_VEHICLE_ID)
    {
        Hud_Notify(playerid, "error", "Dermaga Nelayan", "Gagal menyiapkan Perahu Reefer.", 3200);
        return false;
    }
    gJob3cFisherBoatVid[playerid] = vid;
    gJob3cVehOwner[vid] = playerid;
    Minimap_SetJobCheckpoint(playerid, JOB3C_FISHER_SEA_X, JOB3C_FISHER_SEA_Y, JOB3C_FISHER_SEA_Z, 12.0);
    Hud_Notify(playerid, "success", "Perahu Nelayan", "Perahu Reefer siap! Berlayar ke zona laut (rute kuning) lalu ketik /mancing untuk ikan laut langka.", 5000);
    return true;
}

stock bool:Job3C_FisherStart(playerid)
{
    if (!gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pJobId] != JOB_FISHERMAN)
    {
        Hud_Notify(playerid, "warning", "Nelayan", "Daftar profesi Nelayan di Disnaker terlebih dahulu.", 3800);
        return false;
    }
    if (gPlayer[playerid][pKnockedDown] || Job3C_CheckBusy(playerid, "Nelayan")) return false;

    new bool:nearPier = IsPlayerInRangeOfPoint(playerid, 35.0, JOB3C_FISHER_PIER_X, JOB3C_FISHER_PIER_Y, JOB3C_FISHER_PIER_Z);
    new bool:inDeepSea = IsPlayerInRangeOfPoint(playerid, 120.0, JOB3C_FISHER_SEA_X, JOB3C_FISHER_SEA_Y, JOB3C_FISHER_SEA_Z);
    new bool:onBoat = (gJob3cFisherBoatVid[playerid] != INVALID_VEHICLE_ID && IsPlayerInVehicle(playerid, gJob3cFisherBoatVid[playerid]));
    if (!nearPier && !inDeepSea && !onBoat)
    {
        Hud_Notify(playerid, "warning", "Nelayan", "Berdirilah di Dermaga Nelayan atau naik perahu ke zona laut untuk memancing.", 4000);
        return false;
    }
    if (Inv_FindSlotWithItem(playerid, JOB_ITEM_PANCINGAN, 1) == -1)
    {
        Hud_Notify(playerid, "warning", "Alat Pancing", "Anda belum memiliki Alat Pancing! Beli di NPC Dermaga Nelayan ($120).", 4000);
        return false;
    }

    gJob3cMgMode[playerid] = SIDEJOB_MINIGAME_MODE_FISHING_TENSION;
    gJob3cMgCtx[playerid] = JOB3C_MG_CTX_FISHING;
    gJob3cMgExtra[playerid] = (inDeepSea || onBoat) ? 1 : 0; // 1 = laut lepas, 0 = dermaga
    TogglePlayerControllable(playerid, false);
    if (GetPlayerState(playerid) == PLAYER_STATE_ONFOOT)
    {
        ApplyAnimation(playerid, "SWORD", "sword_IDLE", 4.1, true, false, false, false, 0, SYNC_ALL);
    }

    if (!CefBridge_OpenMinigame(playerid, SIDEJOB_MINIGAME_MODE_FISHING_TENSION, JOB3C_MG_CTX_FISHING))
    {
        TogglePlayerControllable(playerid, true);
        gJob3cMgMode[playerid] = -1;
        gJob3cMgCtx[playerid] = 0;
        Hud_Notify(playerid, "error", "Nelayan", "CEF belum siap membuka mini-game memancing.", 3400);
        return false;
    }
    return true;
}

// -----------------------------------------------------------------------------
// 5. RECYCLER (JOB_RECYCLER = 12 — 79 titik trash DB + 4 mesin daur ulang)
// -----------------------------------------------------------------------------

stock bool:Job3C_RecyclerCollect(playerid, trashIdx)
{
    if (!gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pJobId] != JOB_RECYCLER)
    {
        Hud_Notify(playerid, "warning", "Recycler", "Daftar profesi Recycler Daur Ulang di Disnaker terlebih dahulu.", 3800);
        return false;
    }
    if (trashIdx < 0 || trashIdx >= gTrashCount || !gTrashNodes[trashIdx][tnActive]) return false;
    if (GetPlayerState(playerid) != PLAYER_STATE_ONFOOT || Job3C_CheckBusy(playerid, "Recycler")) return false;
    if (!IsPlayerInRangeOfPoint(playerid, 4.5, gTrashNodes[trashIdx][tnPosX], gTrashNodes[trashIdx][tnPosY], gTrashNodes[trashIdx][tnPosZ]))
    {
        Hud_Notify(playerid, "warning", "Recycler", "Mendekatlah ke tempat sampah terlebih dahulu.", 3000);
        return false;
    }
    if (gTrashNodes[trashIdx][tnCooldownSec] > 0)
    {
        static msg[96];
        format(msg, sizeof(msg), "Titik sampah ini baru dibersihkan (%d detik lagi). Pindah ke titik lain.", gTrashNodes[trashIdx][tnCooldownSec]);
        Hud_Notify(playerid, "info", "Recycler", msg, 3200);
        return false;
    }

    gJob3cAct[playerid] = JOB3C_ACT_RECYCLER_COLLECT;
    gJob3cNodeIdx[playerid] = trashIdx;
    ApplyAnimation(playerid, "BOMBER", "BOM_Plant", 4.1, true, false, false, false, 0, SYNC_ALL);
    if (!ProgressBar_Start(playerid, "Mengumpulkan Rongsokan Daur Ulang...", 3200, "OnJob3CProgressDone", gJobPlayer[playerid][jpSessionSeq], JOB3C_ACT_RECYCLER_COLLECT))
    {
        gJob3cAct[playerid] = JOB3C_ACT_NONE;
        ClearAnimations(playerid, SYNC_ALL);
        return false;
    }
    return true;
}

stock bool:Job3C_RecyclerProcess(playerid, procIdx)
{
    #pragma unused procIdx
    if (!gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pJobId] != JOB_RECYCLER)
    {
        Hud_Notify(playerid, "warning", "Recycler", "Hanya pekerja Recycler yang dapat mengoperasikan mesin daur ulang.", 3800);
        return false;
    }
    if (GetPlayerState(playerid) != PLAYER_STATE_ONFOOT || Job3C_CheckBusy(playerid, "Recycler")) return false;
    if (Inv_FindSlotWithItem(playerid, JOB_ITEM_BOTOL_BEKAS, 2) == -1
        && Inv_FindSlotWithItem(playerid, JOB_ITEM_SAMPAH_MAKANAN, 2) == -1)
    {
        Hud_Notify(playerid, "warning", "Mesin Daur Ulang", "Anda butuh minimal 2x Botol Bekas atau 2x Sampah Makanan di tas.", 3800);
        return false;
    }

    gJob3cAct[playerid] = JOB3C_ACT_RECYCLER_PROC;
    gJob3cNodeIdx[playerid] = 0;
    ApplyAnimation(playerid, "BD_FIRE", "wash_up", 4.1, true, false, false, false, 0, SYNC_ALL);
    if (!ProgressBar_Start(playerid, "Mendaur Ulang Material...", 3600, "OnJob3CProgressDone", gJobPlayer[playerid][jpSessionSeq], JOB3C_ACT_RECYCLER_PROC))
    {
        gJob3cAct[playerid] = JOB3C_ACT_NONE;
        ClearAnimations(playerid, SYNC_ALL);
        return false;
    }
    return true;
}

// -----------------------------------------------------------------------------
// 6. MIXER BETON (JOB_MIXER = 13 — CEF minigame 1028 mode mixer_bar + Truk 524)
// -----------------------------------------------------------------------------

stock bool:Job3C_MixerStartMini(playerid)
{
    if (!gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pJobId] != JOB_MIXER)
    {
        Hud_Notify(playerid, "warning", "Mixer Beton", "Daftar profesi Mixer Beton di Disnaker terlebih dahulu.", 3800);
        return false;
    }
    if (gPlayer[playerid][pKnockedDown] || Job3C_CheckBusy(playerid, "Mixer Beton")) return false;
    if (!IsPlayerInRangeOfPoint(playerid, 12.0, JOB3C_MIXER_HQ_X, JOB3C_MIXER_HQ_Y, JOB3C_MIXER_HQ_Z)
        && !IsPlayerInRangeOfPoint(playerid, 12.0, JOB3C_MIXER_RETURN_X, JOB3C_MIXER_RETURN_Y, JOB3C_MIXER_RETURN_Z))
    {
        Hud_Notify(playerid, "warning", "Mixer Beton", "Berdirilah di area Batching Plant Bone County.", 3600);
        return false;
    }

    gJob3cMgMode[playerid] = SIDEJOB_MINIGAME_MODE_MIXER_BAR;
    gJob3cMgCtx[playerid] = JOB3C_MG_CTX_MIXER;
    gJob3cMgExtra[playerid] = gJob3cMixerActive[playerid] ? 1 : 0;
    TogglePlayerControllable(playerid, false);
    if (!CefBridge_OpenMinigame(playerid, SIDEJOB_MINIGAME_MODE_MIXER_BAR, JOB3C_MG_CTX_MIXER))
    {
        TogglePlayerControllable(playerid, true);
        gJob3cMgMode[playerid] = -1;
        gJob3cMgCtx[playerid] = 0;
        Hud_Notify(playerid, "error", "Mixer Beton", "CEF belum siap membuka mini-game Mixer Bar.", 3400);
        return false;
    }
    return true;
}

stock bool:Job3C_MixerToggleTruck(playerid, bool:startShift)
{
    if (!gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pJobId] != JOB_MIXER)
    {
        Hud_Notify(playerid, "warning", "Mixer Beton", "Daftar profesi Mixer Beton di Disnaker terlebih dahulu.", 3800);
        return false;
    }
    if (!startShift)
    {
        if (!gJob3cMixerActive[playerid])
        {
            Hud_Notify(playerid, "info", "Mixer Beton", "Anda tidak sedang menjalankan shift Truk Mixer.", 3200);
            return false;
        }
        Job3C_DestroyVeh(gJob3cMixerTruckVid[playerid]);
        gJob3cMixerTruckVid[playerid] = INVALID_VEHICLE_ID;
        gJob3cMixerActive[playerid] = false;
        gJob3cMixerStage[playerid] = 0;
        Minimap_ClearJobCheckpoint(playerid);
        Hud_Notify(playerid, "info", "Mixer Beton", "Shift Truk Mixer dibatalkan.", 3400);
        return true;
    }

    if (gJob3cMixerActive[playerid])
    {
        Hud_Notify(playerid, "warning", "Mixer Beton", "Shift Truk Mixer Anda sudah aktif! Racik adonan dulu lalu kirim ke proyek.", 3800);
        return false;
    }
    new vid = Veh_SpawnJobVehicle(playerid, JOB3C_MIXER_TRUCK_MODEL,
        JOB3C_MIXER_TRUCK_X, JOB3C_MIXER_TRUCK_Y, JOB3C_MIXER_TRUCK_Z, JOB3C_MIXER_TRUCK_A, 1, 6, "MIXER-KI");
    if (vid == INVALID_VEHICLE_ID)
    {
        Hud_Notify(playerid, "error", "Mixer Beton", "Gagal menyiapkan Truk Cement Mixer.", 3400);
        return false;
    }
    gJob3cMixerActive[playerid] = true;
    gJob3cMixerStage[playerid] = 1;
    gJob3cMixerTruckVid[playerid] = vid;
    gJob3cVehOwner[vid] = playerid;
    Hud_Notify(playerid, "success", "Truk Mixer Siap", "Turun sebentar & pilih 'Racik Adonan Beton (Mini-Game)' di Mandor/Plant untuk memuat coran!", 5200);
    return true;
}

// -----------------------------------------------------------------------------
// 7. TEKNISI LISTRIK (JOB_ELECTRICIAN = 14) + SISTEM GRUP/PARTY (2-4 PEMAIN)
// -----------------------------------------------------------------------------

static stock Job3C_ElectricCountGroupMembers(gIdx)
{
    if (gIdx < 0 || gIdx >= JOB3C_ELECTRIC_MAX_GROUPS || !gElecGroups[gIdx][egActive]) return 0;
    new cnt = 0;
    for (new idx = 0; idx < gConnectedCount; idx++)
    {
        new p = gConnectedPlayers[idx];
        if (IsPlayerConnected(p) && gPlayer[p][pLoggedIn] && gElecPlayerGroup[p] == gIdx) cnt++;
    }
    return cnt;
}

static stock Job3C_ElectricBroadcastGroup(gIdx, const type[], const title[], const msg[])
{
    for (new idx = 0; idx < gConnectedCount; idx++)
    {
        new p = gConnectedPlayers[idx];
        if (IsPlayerConnected(p) && gPlayer[p][pLoggedIn] && gElecPlayerGroup[p] == gIdx)
        {
            Hud_Notify(p, type, title, msg, 4500);
        }
    }
}

static stock Job3C_ElectricAssignNextSocket(gIdx, soloPid)
{
    if (gSocketCount <= 0) return -1;
    new sIdx = random(gSocketCount);
    new Float:sx = gSocketNodes[sIdx][snPosX];
    new Float:sy = gSocketNodes[sIdx][snPosY];
    new Float:sz = gSocketNodes[sIdx][snPosZ];

    if (gIdx >= 0 && gIdx < JOB3C_ELECTRIC_MAX_GROUPS && gElecGroups[gIdx][egActive])
    {
        gElecGroups[gIdx][egTargetSocketIdx] = sIdx;
        static msg[144];
        format(msg, sizeof(msg), "Target Panel Listrik #%d aktif! Ikuti rute GPS kuning bersama rekan tim Anda.", gSocketNodes[sIdx][snDbId]);
        for (new idx = 0; idx < gConnectedCount; idx++)
        {
            new p = gConnectedPlayers[idx];
            if (IsPlayerConnected(p) && gPlayer[p][pLoggedIn] && gElecPlayerGroup[p] == gIdx)
            {
                Minimap_SetJobCheckpoint(p, sx, sy, sz, 5.0);
                Hud_Notify(p, "info", "Grup Teknisi Listrik", msg, 4500);
            }
        }
        return sIdx;
    }

    if (soloPid >= 0 && soloPid < MAX_PLAYERS && IsPlayerConnected(soloPid))
    {
        gElecSoloTarget[soloPid] = sIdx;
        Minimap_SetJobCheckpoint(soloPid, sx, sy, sz, 5.0);
        static msg[128];
        format(msg, sizeof(msg), "Menuju Panel Listrik #%d! Ikuti rute kuning lalu bidik panel dengan [ALT + RMB].", gSocketNodes[sIdx][snDbId]);
        Hud_Notify(soloPid, "info", "Teknisi Listrik", msg, 4500);
        return sIdx;
    }
    return -1;
}

stock Job3C_ElectricLeaveGroup(playerid, bool:silent = false)
{
    new gIdx = gElecPlayerGroup[playerid];
    if (gIdx < 0 || gIdx >= JOB3C_ELECTRIC_MAX_GROUPS) return 0;

    gElecPlayerGroup[playerid] = -1;
    if (IsPlayerConnected(playerid))
    {
        Minimap_ClearJobCheckpoint(playerid);
        if (!silent) Hud_Notify(playerid, "info", "Grup Listrik", "Anda keluar dari grup Teknisi Listrik.", 3200);
    }

    if (gElecGroups[gIdx][egLeaderPid] == playerid || Job3C_ElectricCountGroupMembers(gIdx) <= 0)
    {
        Job3C_DestroyVeh(gElecGroups[gIdx][egVanVid]);
        gElecGroups[gIdx][egVanVid] = INVALID_VEHICLE_ID;
        gElecGroups[gIdx][egActive] = false;
        gElecGroups[gIdx][egShiftRunning] = false;
        gElecGroups[gIdx][egLeaderPid] = INVALID_PLAYER_ID;
        gElecGroups[gIdx][egTargetSocketIdx] = -1;
        for (new idx = 0; idx < gConnectedCount; idx++)
        {
            new p = gConnectedPlayers[idx];
            if (IsPlayerConnected(p) && gElecPlayerGroup[p] == gIdx)
            {
                gElecPlayerGroup[p] = -1;
                Minimap_ClearJobCheckpoint(p);
                Hud_Notify(p, "warning", "Grup Listrik", "Ketua grup keluar; grup & shift Teknisi Listrik dibubarkan.", 4000);
            }
        }
    }
    return 1;
}

stock bool:Job3C_ElectricStartShift(playerid)
{
    if (!gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pJobId] != JOB_ELECTRICIAN)
    {
        Hud_Notify(playerid, "warning", "Teknisi Listrik", "Daftar profesi Teknisi Listrik di Disnaker terlebih dahulu.", 3800);
        return false;
    }
    if (gSocketCount <= 0)
    {
        Hud_Notify(playerid, "error", "Teknisi Listrik", "Data 15 titik socket belum termuat dari database (jalankan 021_phase3c_db_jobs.sql).", 4500);
        return false;
    }

    new gIdx = gElecPlayerGroup[playerid];
    if (gIdx != -1 && gElecGroups[gIdx][egActive])
    {
        if (gElecGroups[gIdx][egLeaderPid] != playerid)
        {
            Hud_Notify(playerid, "warning", "Grup Listrik", "Hanya ketua grup yang dapat memulai shift tim.", 3500);
            return false;
        }
        if (gElecGroups[gIdx][egShiftRunning])
        {
            Hud_Notify(playerid, "info", "Grup Listrik", "Shift tim Anda sudah berjalan! Ikuti rute kuning ke panel listrik.", 3500);
            return false;
        }
        new vid = Veh_SpawnJobVehicle(playerid, JOB3C_ELECTRIC_VAN_MODEL,
            JOB3C_ELECTRIC_VAN_X, JOB3C_ELECTRIC_VAN_Y, JOB3C_ELECTRIC_VAN_Z, JOB3C_ELECTRIC_VAN_A, 6, 1, "PLN-TIM");
        gElecGroups[gIdx][egVanVid] = vid;
        if (vid != INVALID_VEHICLE_ID) gJob3cVehOwner[vid] = playerid;
        gElecGroups[gIdx][egShiftRunning] = true;
        gElecGroups[gIdx][egFixedCount] = 0;
        Job3C_ElectricAssignNextSocket(gIdx, INVALID_PLAYER_ID);
        return true;
    }

    if (gElecSoloShift[playerid])
    {
        Hud_Notify(playerid, "info", "Teknisi Listrik", "Shift Teknisi Listrik Anda sudah aktif.", 3200);
        return false;
    }
    new vid = Veh_SpawnJobVehicle(playerid, JOB3C_ELECTRIC_VAN_MODEL,
        JOB3C_ELECTRIC_VAN_X, JOB3C_ELECTRIC_VAN_Y, JOB3C_ELECTRIC_VAN_Z, JOB3C_ELECTRIC_VAN_A, 6, 1, "PLN-KI");
    gElecSoloVan[playerid] = vid;
    if (vid != INVALID_VEHICLE_ID) gJob3cVehOwner[vid] = playerid;
    gElecSoloShift[playerid] = 1;
    Job3C_ElectricAssignNextSocket(-1, playerid);
    return true;
}

stock bool:Job3C_ElectricStopShift(playerid)
{
    new gIdx = gElecPlayerGroup[playerid];
    if (gIdx != -1 && gElecGroups[gIdx][egActive])
    {
        Job3C_ElectricLeaveGroup(playerid, false);
        return true;
    }
    if (!gElecSoloShift[playerid])
    {
        Hud_Notify(playerid, "info", "Teknisi Listrik", "Anda tidak sedang menjalankan shift Teknisi Listrik.", 3200);
        return false;
    }
    Job3C_DestroyVeh(gElecSoloVan[playerid]);
    gElecSoloVan[playerid] = INVALID_VEHICLE_ID;
    gElecSoloShift[playerid] = 0;
    gElecSoloTarget[playerid] = -1;
    Minimap_ClearJobCheckpoint(playerid);
    Hud_Notify(playerid, "info", "Teknisi Listrik", "Shift Teknisi Listrik diakhiri dan kendaraan dikembalikan.", 3500);
    return true;
}

stock bool:Job3C_ElectricShowGroupInfo(playerid)
{
    new gIdx = gElecPlayerGroup[playerid];
    if (gIdx == -1 || !gElecGroups[gIdx][egActive])
    {
        Hud_Notify(playerid, "info", "Grup Teknisi Listrik", "Belum bergabung grup. Gunakan /listrikgrup untuk membuat tim (maks 4 orang) & /listrikinvite [ID].", 5000);
        return true;
    }
    new cnt = Job3C_ElectricCountGroupMembers(gIdx);
    static msg[160];
    format(msg, sizeof(msg), "Grup Listrik #%d (%d/%d anggota) · Status: %s · Panel diperbaiki: %d. (/listrikinvite [ID] / /listrikkeluar)",
        gIdx + 1, cnt, JOB3C_ELECTRIC_MAX_MEMBERS,
        gElecGroups[gIdx][egShiftRunning] ? "Shift Aktif" : "Siap Mulai",
        gElecGroups[gIdx][egFixedCount]);
    Hud_Notify(playerid, "info", "Grup Teknisi Listrik", msg, 5500);
    return true;
}

stock bool:Job3C_ElectricFixSocket(playerid, socketIdx)
{
    if (!gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pJobId] != JOB_ELECTRICIAN)
    {
        Hud_Notify(playerid, "warning", "Teknisi Listrik", "Hanya Teknisi Listrik yang dapat memperbaiki panel listrik.", 3800);
        return false;
    }
    if (socketIdx < 0 || socketIdx >= gSocketCount || !gSocketNodes[socketIdx][snActive]) return false;
    if (GetPlayerState(playerid) != PLAYER_STATE_ONFOOT || Job3C_CheckBusy(playerid, "Teknisi Listrik")) return false;

    new gIdx = gElecPlayerGroup[playerid];
    new activeTarget = -1;
    if (gIdx != -1 && gElecGroups[gIdx][egActive] && gElecGroups[gIdx][egShiftRunning])
    {
        activeTarget = gElecGroups[gIdx][egTargetSocketIdx];
    }
    else if (gElecSoloShift[playerid])
    {
        activeTarget = gElecSoloTarget[playerid];
    }
    if (activeTarget == -1)
    {
        Hud_Notify(playerid, "warning", "Teknisi Listrik", "Mulai shift Teknisi Listrik terlebih dahulu di Markas PLN (Missionary Hill SF).", 4200);
        return false;
    }
    if (activeTarget != socketIdx)
    {
        Hud_Notify(playerid, "warning", "Panel Listrik", "Panel ini dalam kondisi normal. Ikuti rute kuning ke panel yang rusak!", 3800);
        return false;
    }

    gJob3cMgMode[playerid] = SIDEJOB_MINIGAME_MODE_ELECTRIC_WIRE;
    gJob3cMgCtx[playerid] = JOB3C_MG_CTX_ELECTRIC;
    gJob3cMgExtra[playerid] = socketIdx;
    TogglePlayerControllable(playerid, false);
    ApplyAnimation(playerid, "BD_FIRE", "wash_up", 4.1, true, false, false, false, 0, SYNC_ALL);

    if (!CefBridge_OpenMinigame(playerid, SIDEJOB_MINIGAME_MODE_ELECTRIC_WIRE, JOB3C_MG_CTX_ELECTRIC))
    {
        TogglePlayerControllable(playerid, true);
        ClearAnimations(playerid, SYNC_ALL);
        gJob3cMgMode[playerid] = -1;
        gJob3cMgCtx[playerid] = 0;
        Hud_Notify(playerid, "error", "Teknisi Listrik", "CEF belum siap membuka mini-game Electric Wire.", 3400);
        return false;
    }
    return true;
}

// -----------------------------------------------------------------------------
// 8. CALLBACK PROGRESS BAR & VALIDATOR MINI-GAME CEF (1028)
// -----------------------------------------------------------------------------

public OnJob3CProgressDone(playerid, seq, actCode)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS || !IsPlayerConnected(playerid)) return 1;
    if (!gPlayer[playerid][pLoggedIn] || gJobPlayer[playerid][jpSessionSeq] != seq) return 1;

    new nodeIdx = gJob3cNodeIdx[playerid];
    new curAct = gJob3cAct[playerid];
    gJob3cAct[playerid] = JOB3C_ACT_NONE;
    gJob3cNodeIdx[playerid] = -1;
    ClearAnimations(playerid, SYNC_ALL);
    Hud_StopProgress(playerid, false);

    if (curAct == JOB3C_ACT_NONE || curAct != actCode || gPlayer[playerid][pKnockedDown]) return 1;

    if (actCode == JOB3C_ACT_FARMER_HARVEST)
    {
        if (nodeIdx < 0 || nodeIdx >= JOB3C_MAX_WEEDS || !gWeedNodes[nodeIdx][wnActive]) return 1;
        new cropType = gWeedNodes[nodeIdx][wnCropType];
        new dbId = gWeedNodes[nodeIdx][wnDbId];

        if (gWeedNodes[nodeIdx][wnObj] != STREAMER_TAG_OBJECT:INVALID_STREAMER_ID) DestroyDynamicObject(gWeedNodes[nodeIdx][wnObj]);
        if (gWeedNodes[nodeIdx][wnLabel] != STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID) DestroyDynamic3DTextLabel(gWeedNodes[nodeIdx][wnLabel]);
        gWeedNodes[nodeIdx][wnObj] = STREAMER_TAG_OBJECT:INVALID_STREAMER_ID;
        gWeedNodes[nodeIdx][wnLabel] = STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID;
        gWeedNodes[nodeIdx][wnActive] = false;

        if (Db_IsConnected() && dbId > 0)
        {
            static q[128];
            mysql_format(gDbHandle, q, sizeof(q), "UPDATE weeds SET active=0 WHERE id=%d", dbId);
            mysql_tquery(gDbHandle, q);
        }
        Inv_JobGrantItem(playerid, Job3C_GetWeedItemId(cropType), 2, "Panen Ladang Tani", "OnJob3CSimpleGrantDone", 4);
    }
    else if (actCode == JOB3C_ACT_RECYCLER_COLLECT)
    {
        if (nodeIdx >= 0 && nodeIdx < gTrashCount)
        {
            gTrashNodes[nodeIdx][tnCooldownSec] = 25;
        }
        new itemId = (random(2) == 0) ? JOB_ITEM_BOTOL_BEKAS : JOB_ITEM_SAMPAH_MAKANAN;
        Inv_JobGrantItem(playerid, itemId, 2, "Kumpul Rongsokan", "OnJob3CSimpleGrantDone", 5);
    }
    else if (actCode == JOB3C_ACT_RECYCLER_PROC)
    {
        new slot = Inv_FindSlotWithItem(playerid, JOB_ITEM_BOTOL_BEKAS, 2);
        new itemId = JOB_ITEM_BOTOL_BEKAS;
        if (slot == -1)
        {
            slot = Inv_FindSlotWithItem(playerid, JOB_ITEM_SAMPAH_MAKANAN, 2);
            itemId = JOB_ITEM_SAMPAH_MAKANAN;
        }
        if (slot == -1)
        {
            Hud_Notify(playerid, "warning", "Mesin Daur Ulang", "Bahan sampah di tas tidak lagi mencukupi.", 3200);
            return 1;
        }
        Inv_JobConsumeItem(playerid, slot, itemId, 2, "Olah Material Daur Ulang", "OnJob3CRecyclerConsumed", 0);
    }
    return 1;
}

public OnJob3CRecyclerConsumed(charId, playerid, ok, extraArg)
{
    #pragma unused charId, extraArg
    if (ok != 1 || playerid == INVALID_PLAYER_ID || !IsPlayerConnected(playerid)) return 1;
    new roll = random(3);
    new outItem = (roll == 0) ? JOB_ITEM_PLASTIK_BEKAS : ((roll == 1) ? JOB_ITEM_KACA_BEKAS : JOB_ITEM_KARET_MENTAH);
    Inv_JobGrantItem(playerid, outItem, 2, "Hasil Mesin Daur Ulang", "OnJob3CSimpleGrantDone", 6);
    return 1;
}

public OnJob3CSimpleGrantDone(charId, playerid, ok, extraArg)
{
    #pragma unused charId
    if (playerid == INVALID_PLAYER_ID || !IsPlayerConnected(playerid)) return 1;
    if (ok != 1)
    {
        Hud_Notify(playerid, "warning", "Tas Penuh", "Kapasitas tas penuh; kosongkan slot/berat terlebih dahulu.", 3600);
        return 1;
    }
    switch (extraArg)
    {
        case 1: Hud_Notify(playerid, "success", "Toko Bibit", "Berhasil membeli +2x Bibit Tani! Gunakan /tanam di ladang pertanian.", 4000);
        case 2: Hud_Notify(playerid, "success", "Lumbung Tani", "Berhasil mengambil +2x stok panen dari Lumbung! Jual di Pasar (#5).", 4000);
        case 3: Hud_Notify(playerid, "success", "Dermaga Nelayan", "Alat Pancing masuk ke tas! Bidik dermaga atau ketik /mancing.", 4000);
        case 4: { JobWorker_AddExp(playerid, 3); Hud_Notify(playerid, "success", "Panen Berhasil", "Terpanen +2x hasil ladang! Setor ke Lumbung Tani atau jual di Pasar (#5).", 4200); }
        case 5: { JobWorker_AddExp(playerid, 2); Hud_Notify(playerid, "success", "Recycler", "Didapat +2x bahan rongsokan! Olah di Mesin Daur Ulang Bone County.", 3800); }
        case 6: { JobWorker_AddExp(playerid, 4); Hud_Notify(playerid, "success", "Daur Ulang Selesai", "Diperoleh +2x material daur ulang! Jual di Pasar Hasil Daur (#2).", 4000); }
        case 7: { JobWorker_AddExp(playerid, 3); Hud_Notify(playerid, "success", "Tangkapan Nelayan", "Berhasil menangkap ikan! Jual hasil tangkapan di Pasar Ikan Nelayan (#8).", 4200); }
        case 8: { JobWorker_AddExp(playerid, 4); Hud_Notify(playerid, "success", "Adonan Beton Siap", "Racikan sempurna! +2x Adonan Beton Siap Cor masuk tas (jual di Pasar #3).", 4200); }
    }
    return 1;
}

public Job3C_OnMinigameClosed(playerid)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS) return 0;
    if (gJob3cMgCtx[playerid] == 0) return 0;

    gJob3cMgMode[playerid] = -1;
    gJob3cMgCtx[playerid] = 0;
    gJob3cMgExtra[playerid] = -1;
    if (IsPlayerConnected(playerid))
    {
        TogglePlayerControllable(playerid, true);
        ClearAnimations(playerid, SYNC_ALL);
        Hud_Notify(playerid, "info", "Mini-Game Dibatalkan", "Anda menutup mini-game sebelum selesai.", 3200);
    }
    return 1;
}

public OnJob3CMinigameResult(playerid, mode, ctxId, success, Float:value)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS || !IsPlayerConnected(playerid)) return 0;
    if (gJob3cMgCtx[playerid] == 0 || gJob3cMgCtx[playerid] != ctxId || gJob3cMgMode[playerid] != mode)
    {
        return 0; // Bukan sesi Fase 3C (bisa milik Forklift Fase 3A)
    }

    new extra = gJob3cMgExtra[playerid];
    gJob3cMgMode[playerid] = -1;
    gJob3cMgCtx[playerid] = 0;
    gJob3cMgExtra[playerid] = -1;
    TogglePlayerControllable(playerid, true);
    ClearAnimations(playerid, SYNC_ALL);

    // 1. Nelayan (fishing_tension)
    if (ctxId == JOB3C_MG_CTX_FISHING)
    {
        if (success != 1)
        {
            Hud_Notify(playerid, "warning", "Memancing Gagal", "Tali pancing putus atau ikan terlepas! Coba lagi.", 3600);
            return 1;
        }
        new fishItem = JOB_ITEM_IKAN_TAWAR;
        new fishQty = 2;
        if (extra == 1 && value >= 92.0)
        {
            fishItem = (random(2) == 0) ? JOB_ITEM_IKAN_HIU : JOB_ITEM_PENYU;
            fishQty = 1;
        }
        else if (extra == 1 || value >= 75.0)
        {
            fishItem = JOB_ITEM_IKAN_LAUT;
            fishQty = 2;
        }
        Inv_JobGrantItem(playerid, fishItem, fishQty, "Hasil Memancing Nelayan", "OnJob3CSimpleGrantDone", 7);
        return 1;
    }

    // 2. Mixer Beton (mixer_bar)
    if (ctxId == JOB3C_MG_CTX_MIXER)
    {
        if (success != 1)
        {
            Hud_Notify(playerid, "warning", "Racikan Gagal", "Takaran adukan beton meleset dari zona stabil! Coba racik ulang.", 3800);
            return 1;
        }
        if (gJob3cMixerActive[playerid] && gJob3cMixerStage[playerid] == 1)
        {
            gJob3cMixerStage[playerid] = 2;
            Minimap_SetJobCheckpoint(playerid, JOB3C_MIXER_DEST_X, JOB3C_MIXER_DEST_Y, JOB3C_MIXER_DEST_Z, 6.0);
            Hud_Notify(playerid, "success", "Beton Dimuat", "Adukan beton sempurna dimuat ke truk! Antarkan ke proyek konstruksi (rute kuning).", 5000);
            return 1;
        }
        Inv_JobGrantItem(playerid, JOB_ITEM_BETON_CAMPURAN, 2, "Racik Adonan Beton", "OnJob3CSimpleGrantDone", 8);
        return 1;
    }

    // 3. Teknisi Listrik (electric_wire)
    if (ctxId == JOB3C_MG_CTX_ELECTRIC)
    {
        if (success != 1)
        {
            Hud_Notify(playerid, "warning", "Korsleting", "Sambungan kabel salah atau waktu habis! Coba perbaiki panel lagi.", 3800);
            return 1;
        }

        new gIdx = gElecPlayerGroup[playerid];
        if (gIdx != -1 && gElecGroups[gIdx][egActive] && gElecGroups[gIdx][egShiftRunning])
        {
            gElecGroups[gIdx][egFixedCount]++;
            new members = Job3C_ElectricCountGroupMembers(gIdx);
            new fixerPay = 450 + ((members > 1) ? 100 : 0);
            Econ_Credit(playerid, ECON_WALLET_CASH, fixerPay, "job_electric", "PLN Kota Impian", "Perbaikan Panel Listrik (Grup)", "OnJob3CElecPayDone", fixerPay);
            JobWorker_AddExp(playerid, 5);

            // Bagi hasil atomik ke rekan grup lain yang aktif online
            for (new idx = 0; idx < gConnectedCount; idx++)
            {
                new mate = gConnectedPlayers[idx];
                if (mate != playerid && IsPlayerConnected(mate) && gPlayer[mate][pLoggedIn] && gElecPlayerGroup[mate] == gIdx)
                {
                    Econ_Credit(mate, ECON_WALLET_CASH, 350, "job_electric_team", "PLN Kota Impian", "Bonus Kerja Tim Panel Listrik", "OnJob3CElecPayDone", 350);
                    JobWorker_AddExp(mate, 3);
                }
            }
            Job3C_ElectricAssignNextSocket(gIdx, INVALID_PLAYER_ID);
            return 1;
        }

        Econ_Credit(playerid, ECON_WALLET_CASH, 450, "job_electric", "PLN Kota Impian", "Perbaikan Panel Listrik", "OnJob3CElecPayDone", 450);
        JobWorker_AddExp(playerid, 4);
        Job3C_ElectricAssignNextSocket(-1, playerid);
        return 1;
    }
    return 1;
}

public OnJob3CElecPayDone(charId, playerid, ok, extraArg)
{
    #pragma unused charId
    if (ok == 1 && playerid != INVALID_PLAYER_ID && IsPlayerConnected(playerid))
    {
        static msg[128];
        format(msg, sizeof(msg), "Panel listrik berhasil diperbaiki! Anda menerima upah tunai $%d.", extraArg);
        Hud_Notify(playerid, "success", "Upah Teknisi Listrik", msg, 4200);
    }
    return 1;
}

public OnJob3CMixerPayDone(charId, playerid, ok, extraArg)
{
    #pragma unused charId
    if (ok == 1 && playerid != INVALID_PLAYER_ID && IsPlayerConnected(playerid))
    {
        JobWorker_AddExp(playerid, 12);
        static msg[128];
        format(msg, sizeof(msg), "Kontrak Mixer Beton selesai! Anda menerima upah tunai $%d (+12 EXP).", extraArg);
        Hud_Notify(playerid, "success", "Gaji Mixer Beton", msg, 5000);
    }
    return 1;
}

// -----------------------------------------------------------------------------
// 9. CHECKPOINT, KENDARAAN, TICK 1 DETIK, OX_TARGET & HELP TEXT
// -----------------------------------------------------------------------------

public bool:Job3C_OnEnterCheckpoint(playerid)
{
    if (!gJob3cMixerActive[playerid]) return false;
    if (GetPlayerState(playerid) != PLAYER_STATE_DRIVER || GetPlayerVehicleID(playerid) != gJob3cMixerTruckVid[playerid]) return false;

    if (gJob3cMixerStage[playerid] == 2
        && IsPlayerInRangeOfPoint(playerid, 9.0, JOB3C_MIXER_DEST_X, JOB3C_MIXER_DEST_Y, JOB3C_MIXER_DEST_Z))
    {
        gJob3cMixerStage[playerid] = 3;
        Minimap_SetJobCheckpoint(playerid, JOB3C_MIXER_RETURN_X, JOB3C_MIXER_RETURN_Y, JOB3C_MIXER_RETURN_Z, 6.0);
        Hud_Notify(playerid, "success", "Coran Dituang", "Beton berhasil dituang di lokasi proyek! Kembalikan truk ke Batching Plant (rute kuning).", 5000);
        return true;
    }
    if (gJob3cMixerStage[playerid] == 3
        && IsPlayerInRangeOfPoint(playerid, 9.0, JOB3C_MIXER_RETURN_X, JOB3C_MIXER_RETURN_Y, JOB3C_MIXER_RETURN_Z))
    {
        Job3C_DestroyVeh(gJob3cMixerTruckVid[playerid]);
        gJob3cMixerTruckVid[playerid] = INVALID_VEHICLE_ID;
        gJob3cMixerActive[playerid] = false;
        gJob3cMixerStage[playerid] = 0;
        Minimap_ClearJobCheckpoint(playerid);
        Econ_Credit(playerid, ECON_WALLET_CASH, 1450, "job_mixer", "Batching Plant Bone County", "Kontrak Kirim Beton Mixer", "OnJob3CMixerPayDone", 1450);
        return true;
    }
    return false;
}

public Job3C_OnPlayerStateChange(playerid, PLAYER_STATE:newstate, PLAYER_STATE:oldstate)
{
    #pragma unused oldstate
    if (newstate == PLAYER_STATE_DRIVER)
    {
        new vid = GetPlayerVehicleID(playerid);
        if (vid > 0 && vid < MAX_VEHICLES && gJob3cVehOwner[vid] != INVALID_PLAYER_ID && gJob3cVehOwner[vid] != playerid)
        {
            new owner = gJob3cVehOwner[vid];
            // Izinkan rekan satu grup listrik mengendarai van tim
            if (!(gElecPlayerGroup[playerid] != -1 && gElecPlayerGroup[playerid] == gElecPlayerGroup[owner]))
            {
                RemovePlayerFromVehicle(playerid);
                Hud_Notify(playerid, "warning", "Kendaraan Kerja", "Kendaraan kerja ini milik pekerja lain.", 3400);
            }
        }
    }
    return 1;
}

public bool:Job3C_OnVehicleDestroyed(vehicleid)
{
    if (vehicleid <= 0 || vehicleid >= MAX_VEHICLES) return false;
    new owner = gJob3cVehOwner[vehicleid];
    if (owner != INVALID_PLAYER_ID && owner >= 0 && owner < MAX_PLAYERS)
    {
        gJob3cVehOwner[vehicleid] = INVALID_PLAYER_ID;
        if (gJob3cFisherBoatVid[owner] == vehicleid) gJob3cFisherBoatVid[owner] = INVALID_VEHICLE_ID;
        if (gJob3cMixerTruckVid[owner] == vehicleid)
        {
            gJob3cMixerTruckVid[owner] = INVALID_VEHICLE_ID;
            gJob3cMixerActive[owner] = false;
            gJob3cMixerStage[owner] = 0;
            if (IsPlayerConnected(owner)) Minimap_ClearJobCheckpoint(owner);
        }
        return true;
    }
    return false;
}

public Job3C_OnSecondTick()
{
    for (new i = 0; i < JOB3C_MAX_WEEDS; i++)
    {
        if (gWeedNodes[i][wnActive] && gWeedNodes[i][wnGrowthSec] > 0)
        {
            gWeedNodes[i][wnGrowthSec]--;
            if (gWeedNodes[i][wnGrowthSec] == 0 || (gWeedNodes[i][wnGrowthSec] % 15) == 0)
            {
                Job3C_UpdateWeedLabel(i);
            }
        }
    }
    for (new i = 0; i < gTrashCount; i++)
    {
        if (gTrashNodes[i][tnActive] && gTrashNodes[i][tnCooldownSec] > 0)
        {
            gTrashNodes[i][tnCooldownSec]--;
        }
    }
    for (new idx = 0; idx < gConnectedCount; idx++)
    {
        new p = gConnectedPlayers[idx];
        if (gElecInviteExpire[p] > 0)
        {
            gElecInviteExpire[p]--;
            if (gElecInviteExpire[p] == 0) gElecInviteGroup[p] = -1;
        }
    }
    return 1;
}

public bool:Job3C_MatchModelHit(playerid, pInt, pVw, modelId, Float:hx, Float:hy, Float:hz, &outZone, &outSub)
{
    if (modelId == JOB3C_MODEL_WEED_PADI || modelId == JOB3C_MODEL_WEED_CABE || modelId == JOB3C_MODEL_WEED_TEBU)
    {
        for (new i = 0; i < JOB3C_MAX_WEEDS; i++)
        {
            if (!gWeedNodes[i][wnActive] || gWeedNodes[i][wnInterior] != pInt || gWeedNodes[i][wnVw] != pVw) continue;
            if (Job3C_Dist3D(hx, hy, hz, gWeedNodes[i][wnPosX], gWeedNodes[i][wnPosY], gWeedNodes[i][wnPosZ]) <= 2.4
                && IsPlayerInRangeOfPoint(playerid, 4.0, gWeedNodes[i][wnPosX], gWeedNodes[i][wnPosY], gWeedNodes[i][wnPosZ]))
            {
                outZone = OXZONE_FARMER_WEED; outSub = i;
                return true;
            }
        }
    }
    if (modelId == 1300 || modelId == 1344)
    {
        for (new i = 0; i < gTrashCount; i++)
        {
            if (!gTrashNodes[i][tnActive] || gTrashNodes[i][tnInterior] != pInt || gTrashNodes[i][tnVw] != pVw) continue;
            if (Job3C_Dist3D(hx, hy, hz, gTrashNodes[i][tnPosX], gTrashNodes[i][tnPosY], gTrashNodes[i][tnPosZ]) <= 2.8
                && IsPlayerInRangeOfPoint(playerid, 4.5, gTrashNodes[i][tnPosX], gTrashNodes[i][tnPosY], gTrashNodes[i][tnPosZ]))
            {
                outZone = OXZONE_RECYCLER_TRASH; outSub = i;
                return true;
            }
        }
    }
    if (modelId == JOB3C_MODEL_SOCKET)
    {
        for (new i = 0; i < gSocketCount; i++)
        {
            if (!gSocketNodes[i][snActive] || gSocketNodes[i][snInterior] != pInt || gSocketNodes[i][snVw] != pVw) continue;
            if (Job3C_Dist3D(hx, hy, hz, gSocketNodes[i][snPosX], gSocketNodes[i][snPosY], gSocketNodes[i][snPosZ]) <= 2.8
                && IsPlayerInRangeOfPoint(playerid, 4.5, gSocketNodes[i][snPosX], gSocketNodes[i][snPosY], gSocketNodes[i][snPosZ]))
            {
                outZone = OXZONE_ELECTRIC_SOCKET; outSub = i;
                return true;
            }
        }
    }
    return false;
}

public bool:Job3C_MatchSurfaceHit(playerid, pInt, pVw, Float:hx, Float:hy, Float:hz, &outZone, &outSub)
{
    if (pInt != 0 || pVw != 0) return false;
    if (Job3C_Dist3D(hx, hy, hz, JOB3C_FARMER_LUMBUNG_X, JOB3C_FARMER_LUMBUNG_Y, JOB3C_FARMER_LUMBUNG_Z) <= 3.5
        && IsPlayerInRangeOfPoint(playerid, 4.8, JOB3C_FARMER_LUMBUNG_X, JOB3C_FARMER_LUMBUNG_Y, JOB3C_FARMER_LUMBUNG_Z))
    {
        outZone = OXZONE_FARMER_LUMBUNG; outSub = 0;
        return true;
    }
    for (new i = 0; i < 4; i++)
    {
        if (Job3C_Dist3D(hx, hy, hz, gRecyclerProcCoords[i][0], gRecyclerProcCoords[i][1], gRecyclerProcCoords[i][2]) <= 3.2
            && IsPlayerInRangeOfPoint(playerid, 4.8, gRecyclerProcCoords[i][0], gRecyclerProcCoords[i][1], gRecyclerProcCoords[i][2]))
        {
            outZone = OXZONE_RECYCLER_PROC; outSub = i;
            return true;
        }
    }
    if (Job3C_Dist3D(hx, hy, hz, JOB3C_MIXER_RETURN_X, JOB3C_MIXER_RETURN_Y, JOB3C_MIXER_RETURN_Z) <= 4.0
        && IsPlayerInRangeOfPoint(playerid, 5.5, JOB3C_MIXER_RETURN_X, JOB3C_MIXER_RETURN_Y, JOB3C_MIXER_RETURN_Z))
    {
        outZone = OXZONE_MIXER_PLANT; outSub = 0;
        return true;
    }
    return false;
}

public bool:Job3C_CheckHelpText(playerid, pInt, pVw, bool:inVeh)
{
    if (pInt != 0 || pVw != 0 || inVeh) return false;
    if (IsPlayerInRangeOfPoint(playerid, 4.2, JOB3C_FARMER_SEED_X, JOB3C_FARMER_SEED_Y, JOB3C_FARMER_SEED_Z))
    {
        Hud_ShowHelpText(playerid, "ALT+RMB", "Tahan ALT dan klik kanan pada Penjual Bibit Pertanian");
        return true;
    }
    if (IsPlayerInRangeOfPoint(playerid, 4.5, JOB3C_FARMER_LUMBUNG_X, JOB3C_FARMER_LUMBUNG_Y, JOB3C_FARMER_LUMBUNG_Z))
    {
        Hud_ShowHelpText(playerid, "ALT+RMB", "Tahan ALT dan klik kanan pada Lumbung Tani atau /tanam di ladang");
        return true;
    }
    if (IsPlayerInRangeOfPoint(playerid, 4.5, JOB3C_FISHER_PIER_X, JOB3C_FISHER_PIER_Y, JOB3C_FISHER_PIER_Z))
    {
        Hud_ShowHelpText(playerid, "ALT+RMB", "Tahan ALT dan klik kanan pada NPC Dermaga Nelayan atau /mancing");
        return true;
    }
    for (new i = 0; i < 4; i++)
    {
        if (IsPlayerInRangeOfPoint(playerid, 3.8, gRecyclerProcCoords[i][0], gRecyclerProcCoords[i][1], gRecyclerProcCoords[i][2]))
        {
            Hud_ShowHelpText(playerid, "ALT+RMB", "Tahan ALT dan klik kanan pada Mesin Daur Ulang Recycler");
            return true;
        }
    }
    if (IsPlayerInRangeOfPoint(playerid, 4.8, JOB3C_MIXER_HQ_X, JOB3C_MIXER_HQ_Y, JOB3C_MIXER_HQ_Z))
    {
        Hud_ShowHelpText(playerid, "ALT+RMB", "Tahan ALT dan klik kanan pada Mandor Batching Plant Mixer");
        return true;
    }
    if (IsPlayerInRangeOfPoint(playerid, 4.8, JOB3C_ELECTRIC_HQ_X, JOB3C_ELECTRIC_HQ_Y, JOB3C_ELECTRIC_HQ_Z))
    {
        Hud_ShowHelpText(playerid, "ALT+RMB", "Tahan ALT dan klik kanan pada Mandor PLN atau /listrikgrup");
        return true;
    }
    return false;
}

// -----------------------------------------------------------------------------
// 10. PERINTAH PEMAIN (/tanam, /mancing, GRUP LISTRIK) & TELEPORT ADMIN
// -----------------------------------------------------------------------------

CMD:tanam(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn]) return 1;
    new cropType = 0;
    if (!strcmp(params, "padi", true)) cropType = 1;
    else if (!strcmp(params, "cabe", true)) cropType = 2;
    else if (!strcmp(params, "tebu", true)) cropType = 3;
    Job3C_FarmerPlant(playerid, cropType);
    return 1;
}

CMD:mancing(playerid, const params[])
{
    #pragma unused params
    if (!gPlayer[playerid][pLoggedIn]) return 1;
    Job3C_FisherStart(playerid);
    return 1;
}

CMD:listrikgrup(playerid, const params[])
{
    #pragma unused params
    if (!gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pJobId] != JOB_ELECTRICIAN)
    {
        Hud_Notify(playerid, "warning", "Teknisi Listrik", "Daftar profesi Teknisi Listrik di Disnaker terlebih dahulu.", 3800);
        return 1;
    }
    if (gElecPlayerGroup[playerid] != -1)
    {
        Job3C_ElectricShowGroupInfo(playerid);
        return 1;
    }
    new freeG = -1;
    for (new g = 0; g < JOB3C_ELECTRIC_MAX_GROUPS; g++)
    {
        if (!gElecGroups[g][egActive]) { freeG = g; break; }
    }
    if (freeG == -1)
    {
        Hud_Notify(playerid, "warning", "Grup Listrik", "Slot grup Teknisi Listrik sedang penuh.", 3500);
        return 1;
    }
    gElecGroups[freeG][egActive] = true;
    gElecGroups[freeG][egLeaderPid] = playerid;
    gElecGroups[freeG][egShiftRunning] = false;
    gElecGroups[freeG][egTargetSocketIdx] = -1;
    gElecGroups[freeG][egFixedCount] = 0;
    gElecGroups[freeG][egVanVid] = INVALID_VEHICLE_ID;
    gElecPlayerGroup[playerid] = freeG;
    Hud_Notify(playerid, "success", "Grup Listrik Dibuat", "Grup Teknisi Listrik dibuat! Undang rekan dengan /listrikinvite [ID] (maks 4 orang).", 4800);
    return 1;
}

CMD:listrikinvite(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn]) return 1;
    new gIdx = gElecPlayerGroup[playerid];
    if (gIdx == -1 || !gElecGroups[gIdx][egActive] || gElecGroups[gIdx][egLeaderPid] != playerid)
    {
        Hud_Notify(playerid, "warning", "Grup Listrik", "Anda harus menjadi ketua grup (/listrikgrup) untuk mengundang rekan.", 3800);
        return 1;
    }
    new targetid;
    if (sscanf(params, "u", targetid) || targetid == INVALID_PLAYER_ID || !IsPlayerConnected(targetid) || targetid == playerid)
    {
        Hud_Notify(playerid, "warning", "Grup Listrik", "Gunakan: /listrikinvite [ID Player]", 3200);
        return 1;
    }
    if (gPlayer[targetid][pJobId] != JOB_ELECTRICIAN)
    {
        Hud_Notify(playerid, "warning", "Grup Listrik", "Pemain target belum terdaftar sebagai Teknisi Listrik.", 3600);
        return 1;
    }
    if (gElecPlayerGroup[targetid] != -1)
    {
        Hud_Notify(playerid, "warning", "Grup Listrik", "Pemain target sudah tergabung dalam grup lain.", 3400);
        return 1;
    }
    if (Job3C_ElectricCountGroupMembers(gIdx) >= JOB3C_ELECTRIC_MAX_MEMBERS)
    {
        Hud_Notify(playerid, "warning", "Grup Penuh", "Kapasitas grup Teknisi Listrik maksimal 4 pemain.", 3400);
        return 1;
    }
    gElecInviteGroup[targetid] = gIdx;
    gElecInviteExpire[targetid] = 30;
    static invName[MAX_PLAYER_NAME + 1], msg[144];
    Player_GetRpName(playerid, invName, sizeof(invName));
    format(msg, sizeof(msg), "%s mengundang Anda ke Grup Teknisi Listrik! Ketik /listrikterima dalam 30 detik.", invName);
    Hud_Notify(targetid, "info", "Undangan Grup Listrik", msg, 5500);
    Hud_Notify(playerid, "success", "Undangan Terkirim", "Undangan grup Teknisi Listrik telah dikirim.", 3200);
    return 1;
}

CMD:listrikterima(playerid, const params[])
{
    #pragma unused params
    if (!gPlayer[playerid][pLoggedIn]) return 1;
    new gIdx = gElecInviteGroup[playerid];
    if (gIdx < 0 || gIdx >= JOB3C_ELECTRIC_MAX_GROUPS || !gElecGroups[gIdx][egActive] || gElecInviteExpire[playerid] <= 0)
    {
        Hud_Notify(playerid, "warning", "Grup Listrik", "Tidak ada undangan grup yang aktif.", 3200);
        return 1;
    }
    if (Job3C_ElectricCountGroupMembers(gIdx) >= JOB3C_ELECTRIC_MAX_MEMBERS)
    {
        Hud_Notify(playerid, "warning", "Grup Penuh", "Grup tersebut sudah mencapai batas 4 anggota.", 3400);
        return 1;
    }
    gElecInviteGroup[playerid] = -1;
    gElecInviteExpire[playerid] = 0;
    gElecPlayerGroup[playerid] = gIdx;
    static pName[MAX_PLAYER_NAME + 1], msg[128];
    Player_GetRpName(playerid, pName, sizeof(pName));
    format(msg, sizeof(msg), "%s bergabung ke Grup Teknisi Listrik!", pName);
    Job3C_ElectricBroadcastGroup(gIdx, "success", "Grup Teknisi Listrik", msg);
    if (gElecGroups[gIdx][egShiftRunning] && gElecGroups[gIdx][egTargetSocketIdx] >= 0)
    {
        new sIdx = gElecGroups[gIdx][egTargetSocketIdx];
        Minimap_SetJobCheckpoint(playerid, gSocketNodes[sIdx][snPosX], gSocketNodes[sIdx][snPosY], gSocketNodes[sIdx][snPosZ], 5.0);
    }
    return 1;
}

CMD:listrikkeluar(playerid, const params[])
{
    #pragma unused params
    if (!gPlayer[playerid][pLoggedIn]) return 1;
    if (!Job3C_ElectricLeaveGroup(playerid, false))
    {
        Hud_Notify(playerid, "info", "Grup Listrik", "Anda tidak tergabung dalam grup Teknisi Listrik.", 3000);
    }
    return 1;
}

// Perintah Teleport Diagnostik Admin Fase 3C
CMD:gotopetani(playerid, const params[])
{
    #pragma unused params
    if (!gPlayer[playerid][pLoggedIn] || !Admin_HasActionPerm(playerid, ACT_GOTO)) return 1;
    AdminWorld_SaveBackPos(playerid);
    SetPlayerInterior(playerid, 0); SetPlayerVirtualWorld(playerid, 0);
    SetPlayerPos(playerid, JOB3C_FARMER_SEED_X, JOB3C_FARMER_SEED_Y + 2.0, JOB3C_FARMER_SEED_Z + 0.5);
    Hud_Notify(playerid, "success", "Teleport", "Berpindah ke Toko Bibit Petani.", 3200);
    return 1;
}

CMD:gotolumbung(playerid, const params[])
{
    #pragma unused params
    if (!gPlayer[playerid][pLoggedIn] || !Admin_HasActionPerm(playerid, ACT_GOTO)) return 1;
    AdminWorld_SaveBackPos(playerid);
    SetPlayerInterior(playerid, 0); SetPlayerVirtualWorld(playerid, 0);
    SetPlayerPos(playerid, JOB3C_FARMER_LUMBUNG_X, JOB3C_FARMER_LUMBUNG_Y + 2.0, JOB3C_FARMER_LUMBUNG_Z + 0.5);
    Hud_Notify(playerid, "success", "Teleport", "Berpindah ke Lumbung Tani Flint County.", 3200);
    return 1;
}

CMD:gotonelayan(playerid, const params[])
{
    #pragma unused params
    if (!gPlayer[playerid][pLoggedIn] || !Admin_HasActionPerm(playerid, ACT_GOTO)) return 1;
    AdminWorld_SaveBackPos(playerid);
    SetPlayerInterior(playerid, 0); SetPlayerVirtualWorld(playerid, 0);
    SetPlayerPos(playerid, JOB3C_FISHER_PIER_X, JOB3C_FISHER_PIER_Y + 2.0, JOB3C_FISHER_PIER_Z + 0.5);
    Hud_Notify(playerid, "success", "Teleport", "Berpindah ke Dermaga Nelayan.", 3200);
    return 1;
}

CMD:gotorecycler(playerid, const params[])
{
    #pragma unused params
    if (!gPlayer[playerid][pLoggedIn] || !Admin_HasActionPerm(playerid, ACT_GOTO)) return 1;
    AdminWorld_SaveBackPos(playerid);
    SetPlayerInterior(playerid, 0); SetPlayerVirtualWorld(playerid, 0);
    SetPlayerPos(playerid, JOB3C_RECYCLER_HQ_X - 2.0, JOB3C_RECYCLER_HQ_Y, JOB3C_RECYCLER_HQ_Z + 0.5);
    Hud_Notify(playerid, "success", "Teleport", "Berpindah ke Pusat Daur Ulang Recycler Bone County.", 3200);
    return 1;
}

CMD:gotomixer(playerid, const params[])
{
    #pragma unused params
    if (!gPlayer[playerid][pLoggedIn] || !Admin_HasActionPerm(playerid, ACT_GOTO)) return 1;
    AdminWorld_SaveBackPos(playerid);
    SetPlayerInterior(playerid, 0); SetPlayerVirtualWorld(playerid, 0);
    SetPlayerPos(playerid, JOB3C_MIXER_HQ_X, JOB3C_MIXER_HQ_Y + 2.0, JOB3C_MIXER_HQ_Z + 0.5);
    Hud_Notify(playerid, "success", "Teleport", "Berpindah ke Batching Plant Mixer Beton.", 3200);
    return 1;
}

CMD:gotolistrik(playerid, const params[])
{
    #pragma unused params
    if (!gPlayer[playerid][pLoggedIn] || !Admin_HasActionPerm(playerid, ACT_GOTO)) return 1;
    AdminWorld_SaveBackPos(playerid);
    SetPlayerInterior(playerid, 0); SetPlayerVirtualWorld(playerid, 0);
    SetPlayerPos(playerid, JOB3C_ELECTRIC_HQ_X, JOB3C_ELECTRIC_HQ_Y + 2.0, JOB3C_ELECTRIC_HQ_Z + 0.5);
    Hud_Notify(playerid, "success", "Teleport", "Berpindah ke Markas Teknisi Listrik (Missionary Hill SF).", 3200);
    return 1;
}
