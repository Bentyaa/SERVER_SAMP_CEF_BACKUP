#if defined _SRC_LIFESTYLE_OXTARGET_SYSTEM_INC
    #endinput
#endif
#define _SRC_LIFESTYLE_OXTARGET_SYSTEM_INC

// Sistem Otot Mata / ox_target SA-MP CEF (BROWSER_ID_OXTARGET = 1022)
// Arsitektur Native 3D Collision Raycast (CWorld::ProcessLineOfSight di client.dll) + Model Registry (ala ox_target:addModel):
//   - Overlay CEF permanen non-focused saat masuk kota (dibuka di CefBridge_OpenHud).
//   - Tahan ALT (KEY_WALK) -> client.dll menjalankan CWorld::ProcessLineOfSight (max 7.0m) -> kirim oxtarget:raycastHit (~80ms, anti-spam).
//   - Server mencocokkan entityType/modelId/hitPos terhadap Model Registry (ATM, SPBU, Pohon, Batu, Brankas, Kanabis, Uranium, NPC, dll.),
//     bagian bodi kendaraan presisi (Pintu FL/FR/RL/RR, Kap Mesin, Bagasi), sesama player, serta fallback Zona/Ring Marker non-fisik.
//   - Lepas ALT (jika belum fokus) -> tutup titik bidik & hentikan raycast client.
//   - Klik Kanan (KEY_AIM) saat opsi tampil -> aktifkan kursor CEF (CEF_FocusBrowser true).
//   - Klik opsi -> target:select -> validasi ulang jarak server-side -> eksekusi aksi -> tutup target.

#define OXTARGET_MAX_PLAYER_OPTS    12
#define OXTARGET_SCAN_INTERVAL_MS   80
#define OXTARGET_MAX_WORLD_ACTORS   64
#define OXTARGET_MAX_HEAD_IDS       32
#define OXTARGET_HEAD_ID_RANGE      30.0

// Parameter jarak validasi Native 3D Collision Raycast (entitas fisik 100% murni dari CWorld::ProcessLineOfSight)
#define OXTARGET_RAY_PLAYER_DIST    3.8
#define OXTARGET_RAY_VEH_DIST       4.8
#define OXTARGET_RAY_BTN_DIST       3.0

// Parameter toleransi ketat HANYA untuk Zona Ring Marker & Pintu Interior non-fisik (tanpa objek 3D)
#define OXTARGET_RAY_BANK_DIST      4.0
#define OXTARGET_RAY_BANK_RAD       0.52
#define OXTARGET_RAY_SHOWROOM_DIST  4.5
#define OXTARGET_RAY_SHOWROOM_RAD   0.55
#define OXTARGET_RAY_GARAGE_DIST    5.2
#define OXTARGET_RAY_GARAGE_RAD     0.60
#define OXTARGET_RAY_SHOP_DIST      3.5
#define OXTARGET_RAY_SHOP_RAD       0.52
#define OXTARGET_RAY_DUTY_DIST      4.0
#define OXTARGET_RAY_DUTY_RAD       0.52
#define OXTARGET_RAY_DISNAKER_DIST  4.0
#define OXTARGET_RAY_DISNAKER_RAD   0.52
#define OXTARGET_RAY_LEBUR_DIST     3.5
#define OXTARGET_RAY_LEBUR_RAD      0.52
#define OXTARGET_RAY_LOKER_DIST     3.5
#define OXTARGET_RAY_LOKER_RAD      0.52
#define OXTARGET_RAY_PASAR_DIST     4.0
#define OXTARGET_RAY_PASAR_RAD      0.52
#define OXTARGET_RAY_LPROC_DIST     3.8
#define OXTARGET_RAY_LPROC_RAD      0.52
#define OXTARGET_RAY_BRANKAS_DIST   3.8
#define OXTARGET_RAY_BRANKAS_RAD    0.52
#define OXTARGET_RAY_COMP_DIST      4.0
#define OXTARGET_RAY_COMP_RAD       0.52
#define OXTARGET_RAY_BM_DIST        4.0
#define OXTARGET_RAY_BM_RAD         0.52
#define OXTARGET_RAY_DELIV_DIST     4.2
#define OXTARGET_RAY_DELIV_RAD      0.65
#define OXTARGET_RAY_OLAHK_DIST     3.6
#define OXTARGET_RAY_OLAHK_RAD      0.60
#define OXTARGET_RAY_MIXU_DIST      3.8
#define OXTARGET_RAY_MIXU_RAD       0.65
#define OXTARGET_RAY_DOOR_DIST      3.2
#define OXTARGET_RAY_DOOR_RAD       0.65

#define OXTARGET_MAX_MODELS         200
#define OXTARGET_MAX_MODEL_OPTS     3

enum E_OXTARGET_TYPE
{
    TARGET_TYPE_NONE = 0,
    TARGET_TYPE_GLOBAL_PLAYER,
    TARGET_TYPE_GLOBAL_VEHICLE,
    TARGET_TYPE_ZONE,
    TARGET_TYPE_MODEL,
    TARGET_TYPE_CUSTOM_RULE
};

enum E_OXMODEL_KIND
{
    OXMODEL_KIND_OBJECT = 0, // building / dynamic object (ATM, SPBU, batu, pohon, brankas, dll.)
    OXMODEL_KIND_PED         // ped / dynamic actor (NPC Rental, Dokter, Asuransi, dll.)
};

enum E_OXNATIVE_HIT_KIND
{
    OXRAY_NONE = 0,
    OXRAY_BUILDING,
    OXRAY_OBJECT,
    OXRAY_VEHICLE,
    OXRAY_PED
};

enum E_OXTARGET_MODEL_ENTRY
{
    bool:omUsed,
    omModelId,
    E_OXMODEL_KIND:omKind,
    omZoneCode,          // 0 = pure custom model action, >0 = sinkron dengan zona/handler sistem
    Float:omMaxDist,
    omTitle[48],
    omOptCount,
    omOptAction0[24],
    omOptLabel0[48],
    omOptIcon0[16],
    omOptAction1[24],
    omOptLabel1[48],
    omOptIcon1[16],
    omOptAction2[24],
    omOptLabel2[48],
    omOptIcon2[16]
};

enum E_OXNATIVE_RAY_STATE
{
    bool:nrHasClient,
    bool:nrReceivedThisHold,
    nrLastTick,
    E_OXNATIVE_HIT_KIND:nrKind,
    nrModelId,
    Float:nrHitX,
    Float:nrHitY,
    Float:nrHitZ,
    Float:nrDist,
    Float:nrEntX,
    Float:nrEntY,
    Float:nrEntZ
};

enum E_OXVERIFIED_ANCHOR
{
    bool:vaValid,
    Float:vaX,
    Float:vaY,
    Float:vaZ,
    vaInt,
    vaVw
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
    oxOptLabel[65],
    oxOptIcon[25],
    bool:oxOptVehicleRule,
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
    Float:ptHitX,
    Float:ptHitY,
    Float:ptHitZ,
    ptOptCount,
    ptRuleVersion,
    ptRuleWorld,
    ptRuleInterior,
    ptLastSig[64]
};

static gTargetState[MAX_PLAYERS][E_PLAYER_TARGET_STATE];
static gTargetOpts[MAX_PLAYERS][OXTARGET_MAX_PLAYER_OPTS][E_OXTARGET_OPT_SLOT];
static gOxModels[OXTARGET_MAX_MODELS][E_OXTARGET_MODEL_ENTRY];
static gOxModelCount = 0;
static bool:gOxModelsRegistered = false;
static gNativeRay[MAX_PLAYERS][E_OXNATIVE_RAY_STATE];
static gOxVerifiedAtm[MAX_PLAYERS][E_OXVERIFIED_ANCHOR];
static gOxVerifiedSpbu[MAX_PLAYERS][E_OXVERIFIED_ANCHOR];
static STREAMER_TAG_ACTOR:gOxWorldActors[OXTARGET_MAX_WORLD_ACTORS] = { STREAMER_TAG_ACTOR:INVALID_STREAMER_ID, ... };
static gOxWorldActorCount = 0;

// State Give Cash (Otot Mata -> input jumlah CEF -> Econ_Charge / Econ_Credit)

// State Carry Person (Gendong / Turunkan Warga)
static gOxCarryTarget[MAX_PLAYERS] = { INVALID_PLAYER_ID, ... };
static gOxCarryCarrier[MAX_PLAYERS] = { INVALID_PLAYER_ID, ... };
static gOxCarryTimer[MAX_PLAYERS] = { -1, ... };

// State ID Player di Atas Kepala saat menahan ALT (per-player 3D Text)
static PlayerText3D:gOxHeadIdLabels[MAX_PLAYERS][OXTARGET_MAX_HEAD_IDS];

// Forward bridge hooks ke oxtarget_manager.inc (override/custom rules DB hybrid, 0 query saat scan)
new gOxTargetRuleVersion;
forward bool:OxTargetMgr_ValidateCustomSelection(playerid, slot, const action[], param);
forward bool:OxTargetMgr_IsModelEnabled(modelId, E_OXMODEL_KIND:kind);
forward bool:OxTargetMgr_IsZoneEnabled(zoneCode);
forward bool:OxTargetMgr_MatchCustomNative(playerid, pInt, pVw, E_OXNATIVE_HIT_KIND:kind, modelId, Float:hx, Float:hy, Float:hz, Float:hitDist, &outRuleSlot);
forward bool:OxTargetMgr_ScanCustomPoints(playerid, pInt, pVw, Float:cx, Float:cy, Float:cz, Float:fx, Float:fy, Float:fz, bool:useOcclusion, Float:camHitDist, &Float:bestScore, &outRuleSlot, &Float:outX, &Float:outY, &Float:outZ);
forward bool:OxTargetMgr_ApplyModelOverride(modelId, E_OXMODEL_KIND:kind, title[], titleLen, &Float:maxDist, action0[], actionLen, label0[], labelLen, icon0[], iconLen, &overrideParam);
forward bool:OxTargetMgr_ApplyZoneOverride(zoneCode, title[], titleLen, &Float:maxDist, &bool:hasLabel, label[], labelLen, &bool:hasIcon, icon[], iconLen, &bool:hasAction, action[], actionLen, &overrideParam);
forward bool:OxTargetMgr_GetCustomRuleForEmit(ruleSlot, title[], titleLen, action[], actionLen, label[], labelLen, icon[], iconLen, &Float:maxDist, &actionParam);
forward bool:OxTargetMgr_GetVehModelRule(vehModelId, action[], actionLen, label[], labelLen, icon[], iconLen, &Float:maxDist, &actionParam);
static gOxHeadIdTargets[MAX_PLAYERS][OXTARGET_MAX_HEAD_IDS];
static gOxHeadIdCount[MAX_PLAYERS];
static PlayerText3D:gOxSelfIdLabel[MAX_PLAYERS] = { PlayerText3D:INVALID_3DTEXT_ID, ... };

forward OnOxTargetScanTick(playerid);
forward OnOxTargetRaycastHit(playerid, browserid, const payload[]);
forward OnTargetSelect(playerid, browserid, optionId);
forward OnTargetClose(playerid, browserid);
forward OnTargetGiveCash(playerid, browserid, targetId, amount);
forward OnOxCarrySyncTick(carrierid);
forward OxTarget_ForceClose(playerid);
forward OxTarget_IsActivePublic(playerid);
forward OxTarget_StopCarryPublic(playerid);
forward OxTarget_DropCarryHotkey(playerid);
forward OxTarget_RebuildAreaMarkers();
forward OxTarget_IsNearVerifiedAtm(playerid);
forward OxTarget_IsNearVerifiedSpbu(playerid);

static stock OxTarget_AddWorldActor(skin, Float:x, Float:y, Float:z, Float:a, vw, interior)
{
    if (gOxWorldActorCount >= OXTARGET_MAX_WORLD_ACTORS) return 0;
    gOxWorldActors[gOxWorldActorCount] = CreateDynamicActor(
        Ped_Actor(skin), x, y, z, a, true, 100.0, vw, interior, -1, 50.0
    );
    gOxWorldActorCount++;
    return 1;
}

stock OxTarget_DestroyAreaMarkers()
{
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

// =========================================================================
// Model Registry (ala FiveM ox_target:addModel) — Registrasi Model ID -> Aksi
// =========================================================================
stock OxTarget_FindModelEntry(modelId, E_OXMODEL_KIND:kind = OXMODEL_KIND_OBJECT)
{
    for (new i = 0; i < gOxModelCount; i++)
    {
        if (gOxModels[i][omUsed] && gOxModels[i][omModelId] == modelId && gOxModels[i][omKind] == kind)
        {
            return i;
        }
    }
    return -1;
}

// Daftarkan 1 Model ID ke tabel target Otot Mata.
// Jika (modelId, kind) sudah ada, opsi baru akan ditambahkan (maks 3 opsi per model).
stock OxTarget_AddModel(
    modelId, const title[], const action[], const label[], const icon[],
    Float:maxDist = 3.5, E_OXMODEL_KIND:kind = OXMODEL_KIND_OBJECT, zoneCode = 0)
{
    new slot = OxTarget_FindModelEntry(modelId, kind);
    if (slot == -1)
    {
        if (gOxModelCount >= OXTARGET_MAX_MODELS) return -1;
        slot = gOxModelCount++;
        gOxModels[slot][omUsed] = true;
        gOxModels[slot][omModelId] = modelId;
        gOxModels[slot][omKind] = kind;
        gOxModels[slot][omZoneCode] = zoneCode;
        gOxModels[slot][omMaxDist] = maxDist;
        format(gOxModels[slot][omTitle], 48, "%s", title);
        gOxModels[slot][omOptCount] = 0;
    }

    new optIdx = gOxModels[slot][omOptCount];
    if (optIdx >= OXTARGET_MAX_MODEL_OPTS) return slot;

    switch (optIdx)
    {
        case 0:
        {
            format(gOxModels[slot][omOptAction0], 24, "%s", action);
            format(gOxModels[slot][omOptLabel0], 48, "%s", label);
            format(gOxModels[slot][omOptIcon0], 16, "%s", icon);
        }
        case 1:
        {
            format(gOxModels[slot][omOptAction1], 24, "%s", action);
            format(gOxModels[slot][omOptLabel1], 48, "%s", label);
            format(gOxModels[slot][omOptIcon1], 16, "%s", icon);
        }
        case 2:
        {
            format(gOxModels[slot][omOptAction2], 24, "%s", action);
            format(gOxModels[slot][omOptLabel2], 48, "%s", label);
            format(gOxModels[slot][omOptIcon2], 16, "%s", icon);
        }
    }
    gOxModels[slot][omOptCount]++;
    return slot;
}

// Daftarkan banyak Model ID sekaligus dengan aksi yang sama (ala ox_target:addModel({ ... }, opt)).
stock OxTarget_AddModels(
    const models[], count, const title[], const action[], const label[], const icon[],
    Float:maxDist = 3.5, E_OXMODEL_KIND:kind = OXMODEL_KIND_OBJECT, zoneCode = 0)
{
    for (new i = 0; i < count; i++)
    {
        OxTarget_AddModel(models[i], title, action, label, icon, maxDist, kind, zoneCode);
    }
    return count;
}

stock OxTarget_RegisterDefaultModels()
{
    if (gOxModelsRegistered) return gOxModelCount;
    gOxModelsRegistered = true;
    gOxModelCount = 0;

    // 1. Mesin ATM (bawaan GTA:SA & mapping server)
    static const atmModels[] = { 2942, 2754, 19324, 2618 };
    OxTarget_AddModels(atmModels, sizeof(atmModels),
        "MESIN ATM", "open_atm", "Akses Mesin ATM (Tarik)", "bank",
        3.8, OXMODEL_KIND_OBJECT, 3);

    // 2. Pompa SPBU (bawaan GTA:SA & mapping server) — 2 opsi otomatis
    static const spbuModels[] = { 1676, 1686, 3465 };
    OxTarget_AddModels(spbuModels, sizeof(spbuModels),
        "MESIN POMPA SPBU", "spbu_refuel", "Isi Bensin Kendaraan", "car",
        6.5, OXMODEL_KIND_OBJECT, 20);
    OxTarget_AddModels(spbuModels, sizeof(spbuModels),
        "MESIN POMPA SPBU", "spbu_jerrycan", "Isi Jerigen Bensin", "bag",
        6.5, OXMODEL_KIND_OBJECT, 20);

    // 3. Batu Tambang (Interior 10 & mapping tambang)
    static const stoneModels[] = { 3930, 897, 898, 905, 1304 };
    OxTarget_AddModels(stoneModels, sizeof(stoneModels),
        "BATU TAMBANG", "miner_mine", "Gali Batu Tambang", "wrench",
        3.8, OXMODEL_KIND_OBJECT, 9);

    // 4. Pohon Tukang Kayu (mesh pohon hutan/Flint County/Whetstone — terverifikasi dekat titik kerja)
    static const treeModels[] = {
        615, 616, 617, 618,
        654, 655, 656, 657, 658, 659, 660, 661,
        669, 670, 671, 672, 673, 674,
        685, 686, 687, 688, 689, 690, 691,
        700, 713, 714, 715, 716, 717, 718,
        727, 728, 729, 730, 731, 732, 733, 734, 735
    };
    OxTarget_AddModels(treeModels, sizeof(treeModels),
        "POHON KAYU", "lumber_chop", "Tebang Pohon Kayu", "wrench",
        4.5, OXMODEL_KIND_OBJECT, 21);

    // 5. Objek Kriminal, Loker Penyimpanan & Keypad Pintu
    OxTarget_AddModel(19918, "LOKER PENYIMPANAN", "loker_open", "Open Stash", "bag",
        3.5, OXMODEL_KIND_OBJECT, 13);
    OxTarget_AddModel(2332, "BRANKAS PERAMPOKAN", "crime_rob", "Bobol Brankas Toko", "lock",
        3.6, OXMODEL_KIND_OBJECT, 23);
    OxTarget_AddModel(19473, "TANAMAN KANABIS", "crime_ladang", "Panen Daun Kanabis", "wrench",
        3.4, OXMODEL_KIND_OBJECT, 24);
    OxTarget_AddModel(3632, "BIJIH URANIUM", "crime_uranium", "Ambil Bijih Uranium", "wrench",
        3.6, OXMODEL_KIND_OBJECT, 26);
    OxTarget_AddModel(2886, "KEYPAD PINTU", "world_button", "Buka / Tutup Pintu Keypad", "door",
        3.5, OXMODEL_KIND_OBJECT, 31);
    OxTarget_AddModel(CRAFT_WORKBENCH_MODEL, "MEJA CRAFTING", "craft_open", "Buka Meja Crafting", "wrench",
        3.8, OXMODEL_KIND_OBJECT, 38);

    // 5b. Barikade Fisik SAPD (Cone 1238, Roadblock 1422, Spike Strip 2899)
    static const sapdBarricadeModels[] = { FAC2C_MODEL_CONE, FAC2C_MODEL_ROADBLOCK, FAC2C_MODEL_SPIKE };
    OxTarget_AddModels(sapdBarricadeModels, sizeof(sapdBarricadeModels),
        "BARIKADE SAPD", "sapd_del_barricade", "Bongkar Barikade SAPD", "badge",
        4.5, OXMODEL_KIND_OBJECT, 0);

    // 6. NPC Dinamis (hitbox ped asli + pencocokan posisi terdekat — tanpa ring/pickup visual)
    OxTarget_AddModel(9, "LOKET PAYDAY BALAI KOTA", "open_payday", "Buka Loket Klaim Payday", "cash",
        4.5, OXMODEL_KIND_PED, 2);
    OxTarget_AddModel(171, "NPC RENTAL KENDARAAN", "open_rental", "Sewa Kendaraan Rental", "car",
        4.5, OXMODEL_KIND_PED, 19);
    OxTarget_AddModel(187, "NPC ASURANSI KENDARAAN", "open_insurance", "Klaim Asuransi Kendaraan", "docs",
        4.5, OXMODEL_KIND_PED, 12);
    OxTarget_AddModel(274, "DOKTER RUMAH SAKIT", "world_berobat", "Berobat ke Dokter RS ($150)", "medical",
        4.5, OXMODEL_KIND_PED, 28);
    OxTarget_AddModel(VEH_IMPOUND_NPC_SKIN, "LOKET IMPOUND SAPD", "impound_open", "Tebus Kendaraan Sitaan", "car",
        4.5, OXMODEL_KIND_PED, 37);
    OxTarget_AddModel(CARSTEAL_NPC_SKIN, "BROKER CAR STEAL", "carsteal_start", "Ambil Kontrak Car Steal", "car",
        4.5, OXMODEL_KIND_PED, 39);

    // 7. NPC & Objek Pekerjaan Petani (JOB_FARMER = 10 — Toko Bibit & Tanaman Ladang)
    OxTarget_AddModel(JOB3C_SKIN_FARMER, "TOKO BIBIT PERTANIAN", "farm_buy_padi",
        "Beli 2x Bibit Padi ($40)", "bag", 4.5, OXMODEL_KIND_PED, 0);
    OxTarget_AddModel(JOB3C_SKIN_FARMER, "TOKO BIBIT PERTANIAN", "farm_buy_cabe",
        "Beli 2x Bibit Cabe ($50)", "bag", 4.5, OXMODEL_KIND_PED, 0);
    OxTarget_AddModel(JOB3C_SKIN_FARMER, "TOKO BIBIT PERTANIAN", "farm_buy_tebu",
        "Beli 2x Bibit Tebu ($45)", "bag", 4.5, OXMODEL_KIND_PED, 0);

    static const weedModels[] = { JOB3C_MODEL_WEED_PADI, JOB3C_MODEL_WEED_CABE, JOB3C_MODEL_WEED_TEBU };
    OxTarget_AddModels(weedModels, sizeof(weedModels),
        "TANAMAN LADANG", "farm_harvest", "Panen Tanaman Ladang", "wrench",
        4.2, OXMODEL_KIND_OBJECT, OXZONE_FARMER_WEED);

    printf("[OXTARGET] Registrasi Model ID selesai: %d model aktif untuk Native 3D Raycast.", gOxModelCount);
    return gOxModelCount;
}

static stock OxTarget_SetVerifiedAtmAnchor(playerid, Float:x, Float:y, Float:z, interior, vw)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS) return;
    gOxVerifiedAtm[playerid][vaValid] = true;
    gOxVerifiedAtm[playerid][vaX] = x;
    gOxVerifiedAtm[playerid][vaY] = y;
    gOxVerifiedAtm[playerid][vaZ] = z;
    gOxVerifiedAtm[playerid][vaInt] = interior;
    gOxVerifiedAtm[playerid][vaVw] = vw;
}

static stock OxTarget_SetVerifiedSpbuAnchor(playerid, Float:x, Float:y, Float:z, interior, vw)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS) return;
    gOxVerifiedSpbu[playerid][vaValid] = true;
    gOxVerifiedSpbu[playerid][vaX] = x;
    gOxVerifiedSpbu[playerid][vaY] = y;
    gOxVerifiedSpbu[playerid][vaZ] = z;
    gOxVerifiedSpbu[playerid][vaInt] = interior;
    gOxVerifiedSpbu[playerid][vaVw] = vw;
}

static stock OxTarget_ClearVerifiedAnchors(playerid)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS) return;
    gOxVerifiedAtm[playerid][vaValid] = false;
    gOxVerifiedSpbu[playerid][vaValid] = false;
}

public OxTarget_IsNearVerifiedAtm(playerid)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS || !IsPlayerConnected(playerid)) return 0;
    if (!gOxVerifiedAtm[playerid][vaValid]) return 0;
    if (GetPlayerInterior(playerid) != gOxVerifiedAtm[playerid][vaInt]
        || GetPlayerVirtualWorld(playerid) != gOxVerifiedAtm[playerid][vaVw])
    {
        gOxVerifiedAtm[playerid][vaValid] = false;
        return 0;
    }
    if (!IsPlayerInRangeOfPoint(playerid, 4.2,
        gOxVerifiedAtm[playerid][vaX], gOxVerifiedAtm[playerid][vaY], gOxVerifiedAtm[playerid][vaZ]))
    {
        gOxVerifiedAtm[playerid][vaValid] = false;
        return 0;
    }
    return 1;
}

public OxTarget_IsNearVerifiedSpbu(playerid)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS || !IsPlayerConnected(playerid)) return 0;
    if (!gOxVerifiedSpbu[playerid][vaValid]) return 0;
    if (GetPlayerInterior(playerid) != gOxVerifiedSpbu[playerid][vaInt]
        || GetPlayerVirtualWorld(playerid) != gOxVerifiedSpbu[playerid][vaVw])
    {
        gOxVerifiedSpbu[playerid][vaValid] = false;
        return 0;
    }
    if (!IsPlayerInRangeOfPoint(playerid, 7.5,
        gOxVerifiedSpbu[playerid][vaX], gOxVerifiedSpbu[playerid][vaY], gOxVerifiedSpbu[playerid][vaZ]))
    {
        gOxVerifiedSpbu[playerid][vaValid] = false;
        return 0;
    }
    return 1;
}

public OxTarget_RebuildAreaMarkers()
{
    OxTarget_RegisterDefaultModels();
    OxTarget_DestroyAreaMarkers();

    // Seluruh marker kerucut/cincin merah 19605/19606 telah dihapus total agar visual kota
    // (Loker Pershing Square, City Hall, Bank, Showroom, Toko, Disnaker, Pasar, dll.) tampil bersih.
    // Interaksi zona tetap berjalan via raycast koordinat & 3D Text Label + GF-UI Help Text.

    // NPC Fisik untuk Bidikan Otot Mata (NPC Rental, NPC Asuransi, & NPC Dokter RS Luar/Dalam)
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

    // NPC Toko Bibit Pertanian (Petani — JOB_FARMER = 10)
    OxTarget_AddWorldActor(JOB3C_SKIN_FARMER,
        JOB3C_FARMER_SEED_X, JOB3C_FARMER_SEED_Y, JOB3C_FARMER_SEED_Z, 180.0, 0, 0);

    printf("[OXTARGET] Terpasang %d NPC layanan untuk bidikan Otot Mata (0 marker kerucut merah).", gOxWorldActorCount);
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
    gTargetState[playerid][ptHitX] = 0.0;
    gTargetState[playerid][ptHitY] = 0.0;
    gTargetState[playerid][ptHitZ] = 0.0;
    gTargetState[playerid][ptOptCount] = 0;
    gTargetState[playerid][ptLastSig][0] = '\0';
    gNativeRay[playerid][nrReceivedThisHold] = false;
    gNativeRay[playerid][nrKind] = OXRAY_NONE;
    gNativeRay[playerid][nrModelId] = 0;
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
    OxTarget_ClearVerifiedAnchors(playerid);
    gNativeRay[playerid][nrHasClient] = false;
    gNativeRay[playerid][nrLastTick] = 0;
    OxTarget_ResetState(playerid);
    gTargetState[playerid][ptReopenCooldownTick] = 0;
    return 1;
}

stock OxTarget_OnPlayerDeath(playerid)
{
    OxTarget_ClearHeadIds(playerid);
    OxTarget_StopCarry(playerid, false);
    OxTarget_ClearVerifiedAnchors(playerid);
    OxTarget_ForceClose(playerid);
    return 1;
}

static stock OxTarget_CloseInternal(playerid, bool:withReopenCooldown)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS) return 0;
    OxTarget_ClearHeadIds(playerid);
    OxTarget_ResetState(playerid);
    gTargetState[playerid][ptReopenCooldownTick] = withReopenCooldown ? (GetTickCount() + 250) : 0;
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

public OxTarget_ForceClose(playerid)
{
    return OxTarget_CloseInternal(playerid, true);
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
    #pragma unused json, maxLen
    new idx = gTargetState[playerid][ptOptCount];
    if (idx >= OXTARGET_MAX_PLAYER_OPTS) return 0;
    gTargetOpts[playerid][idx][oxOptId] = idx + 1;
    format(gTargetOpts[playerid][idx][oxOptAction], 24, "%s", action);
    format(gTargetOpts[playerid][idx][oxOptLabel], 65, "%s", label);
    format(gTargetOpts[playerid][idx][oxOptIcon], 25, "%s", icon);
    gTargetOpts[playerid][idx][oxOptTargetId] = targetId;
    gTargetOpts[playerid][idx][oxOptMaxDist] = maxDist;
    gTargetOpts[playerid][idx][oxOptKeepOpen] = keepOpen;
    gTargetOpts[playerid][idx][oxOptVehicleRule] = false;
    gTargetState[playerid][ptOptCount]++;
    return 1;
}

static stock OxTarget_SerializeOptions(playerid, json[], maxLen)
{
    json[0] = 0;
    new label[132], entry[240];
    for (new i = 0; i < gTargetState[playerid][ptOptCount]; i++)
    {
        Lifestyle_EscapeJson(gTargetOpts[playerid][i][oxOptLabel], label, sizeof(label));
        format(entry, sizeof(entry), "%s{\"id\":%d,\"label\":\"%s\",\"icon\":\"%s\"%s}",
            i ? "," : "", gTargetOpts[playerid][i][oxOptId], label, gTargetOpts[playerid][i][oxOptIcon],
            gTargetOpts[playerid][i][oxOptKeepOpen] ? ",\"keepOpen\":true" : "");
        if (strlen(json) + strlen(entry) >= maxLen)
        {
            gTargetState[playerid][ptOptCount] = i;
            break;
        }
        strcat(json, entry, maxLen);
    }
}

static stock OxTarget_AddVehicleRule(playerid, json[], maxLen, const action[], const label[], const icon[], vehicleid, Float:dist)
{
    new count = gTargetState[playerid][ptOptCount], i;
    for (i = 0; i < count; i++)
    {
        if (gTargetOpts[playerid][i][oxOptTargetId] == vehicleid
            && !strcmp(gTargetOpts[playerid][i][oxOptAction], action, true)) break;
    }
    if (i == count)
    {
        // When full, reserve the last option for the explicit model rule.
        if (i == OXTARGET_MAX_PLAYER_OPTS) i--;
        gTargetState[playerid][ptOptCount] = i;
        OxTarget_AddOption(playerid, json, maxLen, action, label, icon, vehicleid, dist);
    }
    else
    {
        format(gTargetOpts[playerid][i][oxOptLabel], 65, "%s", label);
        format(gTargetOpts[playerid][i][oxOptIcon], 25, "%s", icon);
        gTargetOpts[playerid][i][oxOptMaxDist] = dist;
    }
    gTargetOpts[playerid][i][oxOptVehicleRule] = true;
}

stock bool:OxTarget_IsFinite(Float:value)
{
    return ((_:value & 0x7F800000) != 0x7F800000);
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

static stock Float:OxTarget_Dist3D(Float:ax, Float:ay, Float:az, Float:bx, Float:by, Float:bz)
{
    new Float:dx = ax - bx;
    new Float:dy = ay - by;
    new Float:dz = az - bz;
    return floatsqroot((dx * dx) + (dy * dy) + (dz * dz));
}

// Klasifikasi bagian kendaraan secara presisi menggunakan titik tumbukan asli (hitPos)
// pada collision mesh kendaraan relatif terhadap posisi & sudut rotasi (GetVehicleZAngle).
static stock OxTarget_ClassifyVehicleHitPart(vehicleid, Float:hx, Float:hy, Float:hz)
{
    new modelid = GetVehicleModel(vehicleid);
    if (modelid < 400) return OXTARGET_VEH_PART_BODY;

    new Float:sx, Float:sy, Float:sz;
    GetVehicleModelInfo(modelid, VEHICLE_MODEL_INFO_SIZE, sx, sy, sz);
    #pragma unused sz
    if (sx < 0.6) sx = 2.0;
    if (sy < 1.0) sy = 4.4;

    new layout = OxTarget_GetVehDoorLayout(modelid);
    if (layout == 0 || sx < 1.15)
    {
        return OXTARGET_VEH_PART_BODY; // Motor / sepeda / kapal
    }

    new Float:vx, Float:vy, Float:vz, Float:va;
    GetVehiclePos(vehicleid, vx, vy, vz);
    GetVehicleZAngle(vehicleid, va);

    // Transformasi balik (World -> Local kendaraan: +lx = kanan, +ly = depan/kap mesin, -ly = belakang/bagasi)
    new Float:dx = hx - vx;
    new Float:dy = hy - vy;
    new Float:dz = hz - vz;
    #pragma unused dz
    new Float:cosA = floatcos(va, degrees);
    new Float:sinA = floatsin(va, degrees);

    new Float:lx = (dx * cosA) + (dy * sinA);
    new Float:ly = -(dx * sinA) + (dy * cosA);

    new Float:halfW = sx * 0.5;
    new Float:halfL = sy * 0.5;

    // 1. Kap Mesin (depan) & Bagasi (belakang)
    if (ly >= (halfL * 0.42) && floatabs(lx) <= (halfW * 0.96))
    {
        return OXTARGET_VEH_PART_BONNET;
    }
    if (ly <= -(halfL * 0.42) && floatabs(lx) <= (halfW * 0.96))
    {
        return OXTARGET_VEH_PART_BOOT;
    }

    // 2. Pintu Samping (Kiri: lx < 0, Kanan: lx >= 0)
    if (floatabs(lx) >= (halfW * 0.30) && ly > -(halfL * 0.62) && ly < (halfL * 0.58))
    {
        if (layout == 1)
        {
            return (lx < 0.0) ? OXTARGET_VEH_PART_DOOR_FL : OXTARGET_VEH_PART_DOOR_FR;
        }
        new Float:fxSeat, Float:fySeat, Float:fzSeat;
        GetVehicleModelInfo(modelid, VEHICLE_MODEL_INFO_FRONTSEAT, fxSeat, fySeat, fzSeat);
        new Float:rxSeat, Float:rySeat, Float:rzSeat;
        GetVehicleModelInfo(modelid, VEHICLE_MODEL_INFO_REARSEAT, rxSeat, rySeat, rzSeat);
        new Float:doorSplitY = (fySeat != 0.0 && rySeat != 0.0) ? ((fySeat + rySeat) * 0.5) : -0.15;

        if (ly >= doorSplitY)
        {
            return (lx < 0.0) ? OXTARGET_VEH_PART_DOOR_FL : OXTARGET_VEH_PART_DOOR_FR;
        }
        return (lx < 0.0) ? OXTARGET_VEH_PART_DOOR_RL : OXTARGET_VEH_PART_DOOR_RR;
    }

    // 3. Fallback area atas/kaca sesuai posisi longitudinal
    if (ly > (halfL * 0.28)) return OXTARGET_VEH_PART_BONNET;
    if (ly < -(halfL * 0.28)) return OXTARGET_VEH_PART_BOOT;
    return OXTARGET_VEH_PART_BODY;
}

static stock OxTarget_FindVehicleByNativeHit(playerid, pVw, modelId, Float:ex, Float:ey, Float:ez)
{
    new bestVid = INVALID_VEHICLE_ID;
    new Float:bestEntDist = 4.5;
    for (new v = 1; v < MAX_VEHICLES; v++)
    {
        if (GetVehicleModel(v) != modelId) continue;
        if (GetVehicleVirtualWorld(v) != pVw) continue;
        new Float:vx, Float:vy, Float:vz;
        GetVehiclePos(v, vx, vy, vz);
        if (GetPlayerDistanceFromPoint(playerid, vx, vy, vz) > (OXTARGET_RAY_VEH_DIST + 3.5)) continue;
        new Float:d = OxTarget_Dist3D(vx, vy, vz, ex, ey, ez);
        if (d < bestEntDist)
        {
            bestEntDist = d;
            bestVid = v;
        }
    }
    return bestVid;
}

// Evaluasi hasil Native 3D Collision Raycast dari client.dll (vehicle, ped/player/NPC, building/object modelId).
static stock bool:OxTarget_MatchNativeHit(
    playerid, pInt, pVw,
    &E_OXTARGET_TYPE:outType, &outId, &outSubPart,
    &Float:outHitX, &Float:outHitY, &Float:outHitZ)
{
    new E_OXNATIVE_HIT_KIND:kind = gNativeRay[playerid][nrKind];
    if (kind == OXRAY_NONE) return false;

    new modelId = gNativeRay[playerid][nrModelId];
    new Float:hx = gNativeRay[playerid][nrHitX];
    new Float:hy = gNativeRay[playerid][nrHitY];
    new Float:hz = gNativeRay[playerid][nrHitZ];
    new Float:hitDist = gNativeRay[playerid][nrDist];
    new Float:ex = gNativeRay[playerid][nrEntX];
    new Float:ey = gNativeRay[playerid][nrEntY];
    new Float:ez = gNativeRay[playerid][nrEntZ];

    // Validasi jarak server-side terhadap posisi pemain saat ini
    new Float:serverHitDist = GetPlayerDistanceFromPoint(playerid, hx, hy, hz);
    if (serverHitDist > 7.8) return false;

    // 1. Kendaraan (Vehicle) — anti tembus tembok/bodi + klasifikasi bagian presisi dari hitPos
    if (kind == OXRAY_VEHICLE)
    {
        if (hitDist > (OXTARGET_RAY_VEH_DIST + 1.5)) return false;
        new vid = OxTarget_FindVehicleByNativeHit(playerid, pVw, modelId, ex, ey, ez);
        if (vid == INVALID_VEHICLE_ID) return false;
        outType = TARGET_TYPE_GLOBAL_VEHICLE;
        outId = vid;
        outSubPart = OxTarget_ClassifyVehicleHitPart(vid, hx, hy, hz);
        outHitX = hx;
        outHitY = hy;
        outHitZ = hz;
        return true;
    }

    // 2. Ped / Actor: cocokkan sesama pemain terlebih dahulu, lalu NPC Dinamis berdasarkan Model ID (skin)
    if (kind == OXRAY_PED)
    {
        // 2a. Sesama pemain (Give Cash, Carry Person, Sync Emote, EMS, SAPD)
        if (hitDist <= (OXTARGET_RAY_PLAYER_DIST + 0.6))
        {
            new bestPid = INVALID_PLAYER_ID;
            new Float:bestPedDist = 1.85;
            for (new idx = 0; idx < gConnectedCount; idx++)
            {
                new other = gConnectedPlayers[idx];
                if (other == playerid || !IsPlayerConnected(other) || !gPlayer[other][pLoggedIn]) continue;
                if (GetPlayerInterior(other) != pInt || GetPlayerVirtualWorld(other) != pVw) continue;
                new Float:tx, Float:ty, Float:tz;
                GetPlayerPos(other, tx, ty, tz);
                if (GetPlayerDistanceFromPoint(playerid, tx, ty, tz) > (OXTARGET_RAY_PLAYER_DIST + 0.8)) continue;
                new Float:d = OxTarget_Dist3D(tx, ty, tz, ex, ey, ez);
                // Beri sedikit bonus skor jika skin cocok tepat
                new Float:effD = (GetPlayerSkin(other) == modelId) ? d : (d + 0.35);
                if (effD < bestPedDist)
                {
                    bestPedDist = effD;
                    bestPid = other;
                }
            }
            if (bestPid != INVALID_PLAYER_ID)
            {
                outType = TARGET_TYPE_GLOBAL_PLAYER;
                outId = bestPid;
                outSubPart = 0;
                outHitX = hx;
                outHitY = hy;
                outHitZ = hz;
                return true;
            }
        }

        // 2b. NPC Dinamis (NPC Paycheck 9, NPC Rental 171, NPC Asuransi 187, NPC Dokter 274, atau ped model kustom)
        new mSlot = OxTarget_FindModelEntry(modelId, OXMODEL_KIND_PED);
        if (mSlot != -1 && OxTargetMgr_IsModelEnabled(modelId, OXMODEL_KIND_PED))
        {
            new Float:effPedDist = gOxModels[mSlot][omMaxDist];
            new _ovT[64], _ovA[24], _ovL[64], _ovI[24], _ovP = 0;
            OxTargetMgr_ApplyModelOverride(modelId, OXMODEL_KIND_PED, _ovT, sizeof(_ovT), effPedDist, _ovA, sizeof(_ovA), _ovL, sizeof(_ovL), _ovI, sizeof(_ovI), _ovP);
            if (hitDist <= effPedDist)
            {
            new zCode = gOxModels[mSlot][omZoneCode];
            if (zCode > 0 && !OxTargetMgr_IsZoneEnabled(zCode)) return false;
            if (zCode == 2) // NPC Paycheck / Loket Payday Balai Kota (skin 9 di world_actors)
            {
                if (pInt == 0 && pVw == 0 && OxTarget_Dist3D(ECON_PAYDAY_POINT_X, ECON_PAYDAY_POINT_Y, ECON_PAYDAY_POINT_Z, ex, ey, ez) <= 3.5)
                {
                    outType = TARGET_TYPE_ZONE;
                    outId = 2;
                    outSubPart = 0;
                    outHitX = hx; outHitY = hy; outHitZ = hz;
                    return true;
                }
                return false;
            }
            if (zCode == 19) // NPC Rental Kendaraan (skin 171)
            {
                new bestIdx = -1;
                new Float:bestD = 3.5;
                for (new i = 0; i < gVehRentalCount; i++)
                {
                    if (!gVehRentals[i][rpActive]) continue;
                    if (gVehRentals[i][rpInterior] != pInt || gVehRentals[i][rpVirtualWorld] != pVw) continue;
                    new Float:d = OxTarget_Dist3D(gVehRentals[i][rpPosX], gVehRentals[i][rpPosY], gVehRentals[i][rpPosZ], ex, ey, ez);
                    if (d < bestD) { bestD = d; bestIdx = i; }
                }
                if (bestIdx != -1)
                {
                    outType = TARGET_TYPE_ZONE;
                    outId = 19;
                    outSubPart = bestIdx;
                    outHitX = hx; outHitY = hy; outHitZ = hz;
                    return true;
                }
                return false;
            }
            if (zCode == 12) // NPC Asuransi Kendaraan (skin 187)
            {
                new bestIdx = -1;
                new Float:bestD = 3.5;
                for (new i = 0; i < gInsuranceOfficeCount; i++)
                {
                    if (!gInsuranceOffices[i][ioActive]) continue;
                    if (gInsuranceOffices[i][ioInterior] != pInt || gInsuranceOffices[i][ioVirtualWorld] != pVw) continue;
                    new Float:d = OxTarget_Dist3D(gInsuranceOffices[i][ioPosX], gInsuranceOffices[i][ioPosY], gInsuranceOffices[i][ioPosZ], ex, ey, ez);
                    if (d < bestD) { bestD = d; bestIdx = i; }
                }
                if (bestIdx != -1)
                {
                    outType = TARGET_TYPE_ZONE;
                    outId = 12;
                    outSubPart = bestIdx;
                    outHitX = hx; outHitY = hy; outHitZ = hz;
                    return true;
                }
                return false;
            }
            if (zCode == 28) // NPC Dokter RS (skin 274)
            {
                if (pInt == 0 && pVw == 0 && OxTarget_Dist3D(WORLD_RS_EXT_X, WORLD_RS_EXT_Y, WORLD_RS_EXT_Z, ex, ey, ez) <= 3.5)
                {
                    outType = TARGET_TYPE_ZONE; outId = 28; outSubPart = 0;
                    outHitX = hx; outHitY = hy; outHitZ = hz;
                    return true;
                }
                if (pInt == WORLD_RS_INT_ID && pVw == WORLD_RS_INT_VW && OxTarget_Dist3D(WORLD_RS_INT_X, WORLD_RS_INT_Y, WORLD_RS_INT_Z, ex, ey, ez) <= 3.5)
                {
                    outType = TARGET_TYPE_ZONE; outId = 28; outSubPart = 1;
                    outHitX = hx; outHitY = hy; outHitZ = hz;
                    return true;
                }
                return false;
            }
            if (zCode == 37) // NPC Petugas Impound SAPD (skin 280)
            {
                if (pInt == 0 && pVw == 0 && OxTarget_Dist3D(VEH_IMPOUND_NPC_X, VEH_IMPOUND_NPC_Y, VEH_IMPOUND_NPC_Z, ex, ey, ez) <= 3.5)
                {
                    outType = TARGET_TYPE_ZONE; outId = 37; outSubPart = 0;
                    outHitX = hx; outHitY = hy; outHitZ = hz;
                    return true;
                }
                return false;
            }
            if (zCode == 39) // NPC Broker Car Steal LV (skin 115)
            {
                if (pInt == 0 && pVw == 0 && OxTarget_Dist3D(CARSTEAL_NPC_X, CARSTEAL_NPC_Y, CARSTEAL_NPC_Z, ex, ey, ez) <= 3.5)
                {
                    outType = TARGET_TYPE_ZONE; outId = 39; outSubPart = 0;
                    outHitX = hx; outHitY = hy; outHitZ = hz;
                    return true;
                }
                return false;
            }
            // Custom ped model terdaftar lewat OxTarget_AddModel(..., OXMODEL_KIND_PED, 0)
            outType = TARGET_TYPE_MODEL;
            outId = mSlot;
            outSubPart = modelId;
            outHitX = hx; outHitY = hy; outHitZ = hz;
            return true;
            }
        }
        new customRuleSlot = -1;
        if (OxTargetMgr_MatchCustomNative(playerid, pInt, pVw, kind, modelId, hx, hy, hz, hitDist, customRuleSlot))
        {
            outType = TARGET_TYPE_CUSTOM_RULE;
            outId = customRuleSlot;
            outSubPart = modelId;
            outHitX = hx; outHitY = hy; outHitZ = hz;
            return true;
        }
        return false;
    }

    // 3. Building (bawaan map GTA:SA) & Object (CreateDynamicObject mapping server)
    if (kind == OXRAY_BUILDING || kind == OXRAY_OBJECT)
    {
        new mSlot = OxTarget_FindModelEntry(modelId, OXMODEL_KIND_OBJECT);
        new Float:effObjDist = (mSlot != -1) ? gOxModels[mSlot][omMaxDist] : 0.0;
        if (mSlot != -1 && OxTargetMgr_IsModelEnabled(modelId, OXMODEL_KIND_OBJECT))
        {
            new _ovT[64], _ovA[24], _ovL[64], _ovI[24], _ovP = 0;
            OxTargetMgr_ApplyModelOverride(modelId, OXMODEL_KIND_OBJECT, _ovT, sizeof(_ovT), effObjDist, _ovA, sizeof(_ovA), _ovL, sizeof(_ovL), _ovI, sizeof(_ovI), _ovP);
        }
        if (mSlot != -1 && OxTargetMgr_IsModelEnabled(modelId, OXMODEL_KIND_OBJECT) && hitDist <= effObjDist)
        {
            new zCode = gOxModels[mSlot][omZoneCode];
            if (zCode > 0 && !OxTargetMgr_IsZoneEnabled(zCode)) return false;
            switch (zCode)
            {
                case 3: // Mesin ATM (otomatis kenali semua ATM bawaan map & mapping baru tanpa daftar koordinat!)
                {
                    new atmSlot = -1;
                    new Float:bestD = 3.0;
                    for (new i = 0; i < ECON_MAX_ATMS; i++)
                    {
                        if (!gAtms[i][atmUsed] || gAtms[i][atmInterior] != pInt || gAtms[i][atmVw] != pVw) continue;
                        new Float:d = OxTarget_Dist3D(gAtms[i][atmX], gAtms[i][atmY], gAtms[i][atmZ], ex, ey, ez);
                        if (d < bestD) { bestD = d; atmSlot = i; }
                    }
                    outType = TARGET_TYPE_ZONE;
                    outId = 3;
                    outSubPart = atmSlot; // -1 jika ATM bawaan map / mapping baru di luar DB
                    outHitX = hx; outHitY = hy; outHitZ = hz;
                    return true;
                }
                case 20: // Pompa SPBU (otomatis kenali semua pompa bawaan map & mapping baru!)
                {
                    new spbuSlot = -1;
                    new Float:bestD = 9.0;
                    for (new i = 0; i < gFuelStationCount; i++)
                    {
                        if (!gFuelStations[i][fsActive] || gFuelStations[i][fsInterior] != pInt || gFuelStations[i][fsVirtualWorld] != pVw) continue;
                        new Float:d = OxTarget_Dist3D(gFuelStations[i][fsPosX], gFuelStations[i][fsPosY], gFuelStations[i][fsPosZ], hx, hy, hz);
                        if (d < bestD) { bestD = d; spbuSlot = i; }
                    }
                    outType = TARGET_TYPE_ZONE;
                    outId = 20;
                    outSubPart = spbuSlot; // -1 jika pompa bawaan map / mapping baru di luar DB
                    outHitX = hx; outHitY = hy; outHitZ = hz;
                    return true;
                }
                case 9: // Batu Tambang (Interior 10)
                {
                    if (pInt != 10) return false;
                    new bestIdx = -1;
                    new Float:bestD = 4.2;
                    for (new i = 0; i < JOB_MINER_STONE_COUNT; i++)
                    {
                        new Float:d = OxTarget_Dist3D(gMinerStoneCoords[i][0], gMinerStoneCoords[i][1], gMinerStoneCoords[i][2], hx, hy, hz);
                        if (d < bestD) { bestD = d; bestIdx = i; }
                    }
                    if (bestIdx == -1) return false;
                    outType = TARGET_TYPE_ZONE; outId = 9; outSubPart = bestIdx;
                    outHitX = hx; outHitY = hy; outHitZ = hz;
                    return true;
                }
                case 21: // Pohon Tukang Kayu (mesh asli pohon di titik kerja)
                {
                    if (pInt != 0 || pVw != 0) return false;
                    new bestIdx = -1;
                    new Float:bestD = 5.2;
                    for (new i = 0; i < JOB_LUMBER_TREE_COUNT; i++)
                    {
                        new Float:d1 = OxTarget_Dist3D(gLumberTreeCoords[i][0], gLumberTreeCoords[i][1], gLumberTreeCoords[i][2], ex, ey, ez);
                        new Float:d2 = OxTarget_Dist3D(gLumberTreeCoords[i][0], gLumberTreeCoords[i][1], gLumberTreeCoords[i][2], hx, hy, hz);
                        new Float:d = (d1 < d2) ? d1 : d2;
                        if (d < bestD) { bestD = d; bestIdx = i; }
                    }
                    if (bestIdx == -1) return false;
                    outType = TARGET_TYPE_ZONE; outId = 21; outSubPart = bestIdx;
                    outHitX = hx; outHitY = hy; outHitZ = hz;
                    return true;
                }
                case 13: // Loker Penyimpanan Fisik (19918)
                {
                    new bestIdx = -1;
                    new Float:bestD = 3.2;
                    for (new i = 0; i < INV_MAX_STORAGES; i++)
                    {
                        if (!gStorages[i][stActive] || gStorages[i][stInterior] != pInt || gStorages[i][stVirtualWorld] != pVw) continue;
                        new Float:d = OxTarget_Dist3D(gStorages[i][stPosX], gStorages[i][stPosY], gStorages[i][stPosZ], ex, ey, ez);
                        if (d < bestD) { bestD = d; bestIdx = i; }
                    }
                    if (bestIdx != -1)
                    {
                        outType = TARGET_TYPE_ZONE; outId = 13; outSubPart = bestIdx;
                        outHitX = hx; outHitY = hy; outHitZ = hz;
                        return true;
                    }
                    return false;
                }
                case 23: // Brankas Robbery (2332)
                {
                    new bestIdx = -1;
                    new Float:bestD = 3.5;
                    for (new i = 0; i < gRobberyCount; i++)
                    {
                        if (!gRobberyNodes[i][cnActive] || gRobberyNodes[i][cnInterior] != pInt || gRobberyNodes[i][cnVirtualWorld] != pVw) continue;
                        new Float:d = OxTarget_Dist3D(gRobberyNodes[i][cnPosX], gRobberyNodes[i][cnPosY], gRobberyNodes[i][cnPosZ], ex, ey, ez);
                        if (d < bestD) { bestD = d; bestIdx = i; }
                    }
                    if (bestIdx != -1)
                    {
                        outType = TARGET_TYPE_ZONE; outId = 23; outSubPart = bestIdx;
                        outHitX = hx; outHitY = hy; outHitZ = hz;
                        return true;
                    }
                    return false;
                }
                case 24: // Tanaman Kanabis (19473)
                {
                    new bestIdx = -1;
                    new Float:bestD = 3.5;
                    for (new i = 0; i < gLadangCount; i++)
                    {
                        if (!gLadangNodes[i][cnActive] || gLadangNodes[i][cnInterior] != pInt || gLadangNodes[i][cnVirtualWorld] != pVw) continue;
                        new Float:d = OxTarget_Dist3D(gLadangNodes[i][cnPosX], gLadangNodes[i][cnPosY], gLadangNodes[i][cnPosZ], ex, ey, ez);
                        if (d < bestD) { bestD = d; bestIdx = i; }
                    }
                    if (bestIdx == -1) return false;
                    outType = TARGET_TYPE_ZONE; outId = 24; outSubPart = bestIdx;
                    outHitX = hx; outHitY = hy; outHitZ = hz;
                    return true;
                }
                case 26: // Kontainer / Bijih Uranium (3632)
                {
                    new bestIdx = -1;
                    new Float:bestD = 3.5;
                    for (new i = 0; i < gUraniumCount; i++)
                    {
                        if (!gUraniumNodes[i][cnActive] || gUraniumNodes[i][cnInterior] != pInt || gUraniumNodes[i][cnVirtualWorld] != pVw) continue;
                        new Float:d = OxTarget_Dist3D(gUraniumNodes[i][cnPosX], gUraniumNodes[i][cnPosY], gUraniumNodes[i][cnPosZ], ex, ey, ez);
                        if (d < bestD) { bestD = d; bestIdx = i; }
                    }
                    if (bestIdx == -1) return false;
                    outType = TARGET_TYPE_ZONE; outId = 26; outSubPart = bestIdx;
                    outHitX = hx; outHitY = hy; outHitZ = hz;
                    return true;
                }
                case 31: // Keypad Pintu (2886): Keypad Dunia atau Keypad Properti (Rumah/Rusun/Gudang/Garasi Pribadi)
                {
                    new bestIdx = -1;
                    new Float:bestD = 3.0;
                    for (new i = 0; i < gWorldButtonCount; i++)
                    {
                        if (!gWorldButtons[i][wbActive] || gWorldButtons[i][wbDoorModel] <= 0) continue;
                        if (gWorldButtons[i][wbInterior] != pInt || gWorldButtons[i][wbVw] != pVw) continue;
                        new Float:d = OxTarget_Dist3D(gWorldButtons[i][wbBtnX], gWorldButtons[i][wbBtnY], gWorldButtons[i][wbBtnZ], ex, ey, ez);
                        if (d < bestD) { bestD = d; bestIdx = i; }
                    }
                    if (bestIdx != -1)
                    {
                        outType = TARGET_TYPE_ZONE; outId = 31; outSubPart = bestIdx;
                        outHitX = hx; outHitY = hy; outHitZ = hz;
                        return true;
                    }
                    new pZone = 0, pSub = 0;
                    if (Prop_MatchKeypadHit(pInt, pVw, ex, ey, ez, pZone, pSub))
                    {
                        outType = TARGET_TYPE_ZONE; outId = pZone; outSubPart = pSub;
                        outHitX = hx; outHitY = hy; outHitZ = hz;
                        return true;
                    }
                    return false;
                }
                case 38: // Meja Kerja Crafting (model 2637) atau Meja Jahit Tailor Palomino
                {
                    new bIdx = Craft_MatchWorkbenchHit(playerid, modelId, hx, hy, hz);
                    if (bIdx != -1)
                    {
                        outType = TARGET_TYPE_ZONE; outId = 38; outSubPart = bIdx;
                        outHitX = hx; outHitY = hy; outHitZ = hz;
                        return true;
                    }
                    return false;
                }
                case OXZONE_FARMER_WEED:
                {
                    new z3c = 0, s3c = 0;
                    if (!Job3C_MatchModelHit(playerid, pInt, pVw, modelId, hx, hy, hz, z3c, s3c)) return false;
                    outType = TARGET_TYPE_ZONE; outId = z3c; outSubPart = s3c;
                    outHitX = hx; outHitY = hy; outHitZ = hz;
                    return true;
                }
                default: // Pure custom Model ID terdaftar via OxTarget_AddModel (zoneCode == 0)
                {
                    outType = TARGET_TYPE_MODEL;
                    outId = mSlot;
                    outSubPart = modelId;
                    outHitX = hx; outHitY = hy; outHitZ = hz;
                    return true;
                }
            }
        }

        // Cek objek pintu yang terhubung ke Keypad (wbDoorModel)
        if (hitDist <= (OXTARGET_RAY_BTN_DIST + 1.2))
        {
            for (new i = 0; i < gWorldButtonCount; i++)
            {
                if (!gWorldButtons[i][wbActive] || gWorldButtons[i][wbDoorModel] != modelId) continue;
                if (gWorldButtons[i][wbInterior] != pInt || gWorldButtons[i][wbVw] != pVw) continue;
                if (GetPlayerDistanceFromPoint(playerid, gWorldButtons[i][wbBtnX], gWorldButtons[i][wbBtnY], gWorldButtons[i][wbBtnZ]) > (OXTARGET_RAY_BTN_DIST + 1.2)) continue;
                if (OxTarget_Dist3D(gWorldButtons[i][wbCX], gWorldButtons[i][wbCY], gWorldButtons[i][wbCZ], ex, ey, ez) <= 4.0
                    || OxTarget_Dist3D(gWorldButtons[i][wbOX], gWorldButtons[i][wbOY], gWorldButtons[i][wbOZ], ex, ey, ez) <= 4.0)
                {
                    outType = TARGET_TYPE_ZONE; outId = 31; outSubPart = i;
                    outHitX = hx; outHitY = hy; outHitZ = hz;
                    return true;
                }
            }
        }

        // Bidik langsung permukaan pintu bawaan Rumah/Rusun, lemari kayu TV Rusun, & gerbang/rolling door Gudang
        if (hitDist <= 4.6)
        {
            new pZone = 0, pSub = 0;
            if (Prop_MatchSurfaceHit(playerid, pInt, pVw, hx, hy, hz, pZone, pSub))
            {
                outType = TARGET_TYPE_ZONE;
                outId = pZone;
                outSubPart = pSub;
                outHitX = hx; outHitY = hy; outHitZ = hz;
                return true;
            }
            new cBench = Craft_MatchWorkbenchHit(playerid, modelId, hx, hy, hz);
            if (cBench != -1)
            {
                outType = TARGET_TYPE_ZONE;
                outId = 38;
                outSubPart = cBench;
                outHitX = hx; outHitY = hy; outHitZ = hz;
                return true;
            }
            // Fase 2C: Markas Gang (Pintu/Brankas/Garasi), Cuci RedMoney & Tungku Insinerator SAPD
            new famHitId = 0, famHitKind = 0;
            if (Family_MatchSurfaceHit(playerid, hx, hy, hz, famHitId, famHitKind))
            {
                outType = TARGET_TYPE_ZONE;
                outId = 39 + famHitKind; // 40..44
                outSubPart = famHitId;
                outHitX = hx; outHitY = hy; outHitZ = hz;
                return true;
            }
            if (pInt == 0 && pVw == 0
                && OxTarget_Dist3D(hx, hy, hz, FAC2C_MELT_X, FAC2C_MELT_Y, FAC2C_MELT_Z) <= 4.5
                && IsPlayerInRangeOfPoint(playerid, 6.0, FAC2C_MELT_X, FAC2C_MELT_Y, FAC2C_MELT_Z))
            {
                outType = TARGET_TYPE_ZONE;
                outId = 45;
                outSubPart = 0;
                outHitX = hx; outHitY = hy; outHitZ = hz;
                return true;
            }
            // Petani: Lumbung Tani Flint
            new jZone = 0, jSub = 0;
            if (Job3C_MatchSurfaceHit(playerid, pInt, pVw, hx, hy, hz, jZone, jSub))
            {
                outType = TARGET_TYPE_ZONE;
                outId = jZone;
                outSubPart = jSub;
                outHitX = hx; outHitY = hy; outHitZ = hz;
                return true;
            }
        }

        // Aturan kustom DB (custom:model / custom:object)
        new customObjRule = -1;
        if (OxTargetMgr_MatchCustomNative(playerid, pInt, pVw, kind, modelId, hx, hy, hz, hitDist, customObjRule))
        {
            outType = TARGET_TYPE_CUSTOM_RULE;
            outId = customObjRule;
            outSubPart = modelId;
            outHitX = hx; outHitY = hy; outHitZ = hz;
            return true;
        }
    }
    return false;
}

// Fallback pemindaian HANYA untuk zona/area non-fisik (Ring Marker Kantor Bank, Showroom, Garasi,
// Warung, Panel Duty, Disnaker, Tungku Lebur, Loker, Pasar, Kemas Kayu, Brankas Faksi, Komponen,
// Pasar Gelap, Depot Kurir, Olah Kanabis, Mixer Uranium, & Pintu Interior) dengan pelindung anti-tembus-tembok.
// Catatan: Semua entitas fisik (ATM, SPBU, Kendaraan, NPC Paycheck/Rental/Asuransi/Dokter, Batu, Pohon,
// Brankas, Kanabis, Uranium, Keypad) 100% murni dari Native 3D Collision Raycast (OxTarget_MatchNativeHit).
static stock bool:OxTarget_ScanFallbackZones(
    playerid, pInt, pVw, fid,
    bool:useOcclusion, Float:camHitDist,
    &E_OXTARGET_TYPE:outType, &outId, &outSubPart,
    &Float:outHitX, &Float:outHitY, &Float:outHitZ)
{
    new Float:cx, Float:cy, Float:cz, Float:fx, Float:fy, Float:fz;
    GetPlayerCameraPos(playerid, cx, cy, cz);
    GetPlayerCameraFrontVector(playerid, fx, fy, fz);

    new Float:fLen = floatsqroot((fx * fx) + (fy * fy) + (fz * fz));
    if (fLen < 0.001) return false;
    fx /= fLen; fy /= fLen; fz /= fLen;

    new E_OXTARGET_TYPE:bestType = TARGET_TYPE_NONE;
    new bestId = -1;
    new bestSubPart = 0;
    new Float:bestScore = 999.0;
    new Float:bestX = 0.0, Float:bestY = 0.0, Float:bestZ = 0.0;
    new Float:score = 0.0;
    new Float:maxCamDist = camHitDist + 1.15;

    if (pInt == 0 && pVw == 0)
    {
        // Kantor Bank (Teller 1 & 2)
        new bCount = Atm_GetBankBranchCount();
        for (new i = 0; i < bCount; i++)
        {
            new Float:bx, Float:by, Float:bz;
            if (!Atm_GetBankBranchPos(i, bx, by, bz)) continue;
            if (GetPlayerDistanceFromPoint(playerid, bx, by, bz) > OXTARGET_RAY_BANK_DIST) continue;
            if (useOcclusion && OxTarget_Dist3D(cx, cy, cz, bx, by, bz) > maxCamDist) continue;
            if (OxTarget_RayHitsCylinder(cx, cy, cz, fx, fy, fz, bx, by, bz - 0.90, bz + 0.35, OXTARGET_RAY_BANK_RAD, OXTARGET_RAY_BANK_DIST, score))
            {
                if (score < bestScore && OxTargetMgr_IsZoneEnabled(1)) { bestScore = score; bestType = TARGET_TYPE_ZONE; bestId = 1; bestSubPart = i; bestX = bx; bestY = by; bestZ = bz; }
            }
        }

        // Showroom Kendaraan
        if (GetPlayerDistanceFromPoint(playerid, VEH_SHOWROOM_X, VEH_SHOWROOM_Y, VEH_SHOWROOM_Z) <= OXTARGET_RAY_SHOWROOM_DIST
            && (!useOcclusion || OxTarget_Dist3D(cx, cy, cz, VEH_SHOWROOM_X, VEH_SHOWROOM_Y, VEH_SHOWROOM_Z) <= maxCamDist))
        {
            if (OxTarget_RayHitsCylinder(cx, cy, cz, fx, fy, fz,
                VEH_SHOWROOM_X, VEH_SHOWROOM_Y, VEH_SHOWROOM_Z - 0.90, VEH_SHOWROOM_Z + 0.35,
                OXTARGET_RAY_SHOWROOM_RAD, OXTARGET_RAY_SHOWROOM_DIST, score))
            {
                if (score < bestScore && OxTargetMgr_IsZoneEnabled(4)) { bestScore = score; bestType = TARGET_TYPE_ZONE; bestId = 4; bestSubPart = 0; bestX = VEH_SHOWROOM_X; bestY = VEH_SHOWROOM_Y; bestZ = VEH_SHOWROOM_Z; }
            }
        }

        // Panel Duty Faksi
        if (fid >= 1 && fid <= FACTION_MAX_ID && gFactions[fid][fdActive]
            && GetPlayerDistanceFromPoint(playerid, gFactions[fid][fdDutyX], gFactions[fid][fdDutyY], gFactions[fid][fdDutyZ]) <= OXTARGET_RAY_DUTY_DIST
            && (!useOcclusion || OxTarget_Dist3D(cx, cy, cz, gFactions[fid][fdDutyX], gFactions[fid][fdDutyY], gFactions[fid][fdDutyZ]) <= maxCamDist))
        {
            if (OxTarget_RayHitsCylinder(cx, cy, cz, fx, fy, fz,
                gFactions[fid][fdDutyX], gFactions[fid][fdDutyY],
                gFactions[fid][fdDutyZ] - 0.90, gFactions[fid][fdDutyZ] + 0.35,
                OXTARGET_RAY_DUTY_RAD, OXTARGET_RAY_DUTY_DIST, score))
            {
                if (score < bestScore && OxTargetMgr_IsZoneEnabled(7)) { bestScore = score; bestType = TARGET_TYPE_ZONE; bestId = 7; bestSubPart = fid; bestX = gFactions[fid][fdDutyX]; bestY = gFactions[fid][fdDutyY]; bestZ = gFactions[fid][fdDutyZ]; }
            }
        }

        // Kantor Disnaker
        if (GetPlayerDistanceFromPoint(playerid, JOB_DISNAKER_X, JOB_DISNAKER_Y, JOB_DISNAKER_Z) <= OXTARGET_RAY_DISNAKER_DIST
            && (!useOcclusion || OxTarget_Dist3D(cx, cy, cz, JOB_DISNAKER_X, JOB_DISNAKER_Y, JOB_DISNAKER_Z) <= maxCamDist))
        {
            if (OxTarget_RayHitsCylinder(cx, cy, cz, fx, fy, fz,
                JOB_DISNAKER_X, JOB_DISNAKER_Y, JOB_DISNAKER_Z - 0.90, JOB_DISNAKER_Z + 0.35,
                OXTARGET_RAY_DISNAKER_RAD, OXTARGET_RAY_DISNAKER_DIST, score))
            {
                if (score < bestScore && OxTargetMgr_IsZoneEnabled(8)) { bestScore = score; bestType = TARGET_TYPE_ZONE; bestId = 8; bestSubPart = 0; bestX = JOB_DISNAKER_X; bestY = JOB_DISNAKER_Y; bestZ = JOB_DISNAKER_Z; }
            }
        }

        // Tungku Peleburan
        for (new i = 0; i < JOB_MINER_LEBUR_COUNT; i++)
        {
            if (GetPlayerDistanceFromPoint(playerid, gMinerLeburCoords[i][0], gMinerLeburCoords[i][1], gMinerLeburCoords[i][2]) > OXTARGET_RAY_LEBUR_DIST) continue;
            if (useOcclusion && OxTarget_Dist3D(cx, cy, cz, gMinerLeburCoords[i][0], gMinerLeburCoords[i][1], gMinerLeburCoords[i][2]) > maxCamDist) continue;
            if (OxTarget_RayHitsCylinder(cx, cy, cz, fx, fy, fz,
                gMinerLeburCoords[i][0], gMinerLeburCoords[i][1],
                gMinerLeburCoords[i][2] - 0.90, gMinerLeburCoords[i][2] + 0.45,
                OXTARGET_RAY_LEBUR_RAD, OXTARGET_RAY_LEBUR_DIST, score))
            {
                if (score < bestScore && OxTargetMgr_IsZoneEnabled(11)) { bestScore = score; bestType = TARGET_TYPE_ZONE; bestId = 11; bestSubPart = i; bestX = gMinerLeburCoords[i][0]; bestY = gMinerLeburCoords[i][1]; bestZ = gMinerLeburCoords[i][2]; }
            }
        }

        // Pengolahan / Kemas Kayu
        for (new i = 0; i < JOB_LUMBER_PROC_COUNT; i++)
        {
            if (GetPlayerDistanceFromPoint(playerid, gLumberProcCoords[i][0], gLumberProcCoords[i][1], gLumberProcCoords[i][2]) > OXTARGET_RAY_LPROC_DIST) continue;
            if (useOcclusion && OxTarget_Dist3D(cx, cy, cz, gLumberProcCoords[i][0], gLumberProcCoords[i][1], gLumberProcCoords[i][2]) > maxCamDist) continue;
            if (OxTarget_RayHitsCylinder(cx, cy, cz, fx, fy, fz,
                gLumberProcCoords[i][0], gLumberProcCoords[i][1],
                gLumberProcCoords[i][2] - 0.90, gLumberProcCoords[i][2] + 0.40,
                OXTARGET_RAY_LPROC_RAD, OXTARGET_RAY_LPROC_DIST, score))
            {
                if (score < bestScore && OxTargetMgr_IsZoneEnabled(15)) { bestScore = score; bestType = TARGET_TYPE_ZONE; bestId = 15; bestSubPart = i; bestX = gLumberProcCoords[i][0]; bestY = gLumberProcCoords[i][1]; bestZ = gLumberProcCoords[i][2]; }
            }
        }

        // Brankas Faksi
        if (fid >= 1 && fid <= FACTION_MAX_ID && gFactions[fid][fdActive]
            && GetPlayerDistanceFromPoint(playerid, gFactions[fid][fdBrankasX], gFactions[fid][fdBrankasY], gFactions[fid][fdBrankasZ]) <= OXTARGET_RAY_BRANKAS_DIST
            && (!useOcclusion || OxTarget_Dist3D(cx, cy, cz, gFactions[fid][fdBrankasX], gFactions[fid][fdBrankasY], gFactions[fid][fdBrankasZ]) <= maxCamDist))
        {
            if (OxTarget_RayHitsCylinder(cx, cy, cz, fx, fy, fz,
                gFactions[fid][fdBrankasX], gFactions[fid][fdBrankasY],
                gFactions[fid][fdBrankasZ] - 0.90, gFactions[fid][fdBrankasZ] + 0.35,
                OXTARGET_RAY_BRANKAS_RAD, OXTARGET_RAY_BRANKAS_DIST, score))
            {
                if (score < bestScore && OxTargetMgr_IsZoneEnabled(16)) { bestScore = score; bestType = TARGET_TYPE_ZONE; bestId = 16; bestSubPart = fid; bestX = gFactions[fid][fdBrankasX]; bestY = gFactions[fid][fdBrankasY]; bestZ = gFactions[fid][fdBrankasZ]; }
            }
        }

        // Toko Komponen Bengkel
        if (GetPlayerDistanceFromPoint(playerid, FACTION_COMP_STORE_X, FACTION_COMP_STORE_Y, FACTION_COMP_STORE_Z) <= OXTARGET_RAY_COMP_DIST
            && (!useOcclusion || OxTarget_Dist3D(cx, cy, cz, FACTION_COMP_STORE_X, FACTION_COMP_STORE_Y, FACTION_COMP_STORE_Z) <= maxCamDist))
        {
            if (OxTarget_RayHitsCylinder(cx, cy, cz, fx, fy, fz,
                FACTION_COMP_STORE_X, FACTION_COMP_STORE_Y, FACTION_COMP_STORE_Z - 0.90, FACTION_COMP_STORE_Z + 0.35,
                OXTARGET_RAY_COMP_RAD, OXTARGET_RAY_COMP_DIST, score))
            {
                if (score < bestScore && OxTargetMgr_IsZoneEnabled(17)) { bestScore = score; bestType = TARGET_TYPE_ZONE; bestId = 17; bestSubPart = 0; bestX = FACTION_COMP_STORE_X; bestY = FACTION_COMP_STORE_Y; bestZ = FACTION_COMP_STORE_Z; }
            }
        }

        // Pasar Gelap
        if (GetPlayerDistanceFromPoint(playerid, CRIME_BLACKMARKET_X, CRIME_BLACKMARKET_Y, CRIME_BLACKMARKET_Z) <= OXTARGET_RAY_BM_DIST
            && (!useOcclusion || OxTarget_Dist3D(cx, cy, cz, CRIME_BLACKMARKET_X, CRIME_BLACKMARKET_Y, CRIME_BLACKMARKET_Z) <= maxCamDist))
        {
            if (OxTarget_RayHitsCylinder(cx, cy, cz, fx, fy, fz,
                CRIME_BLACKMARKET_X, CRIME_BLACKMARKET_Y, CRIME_BLACKMARKET_Z - 0.90, CRIME_BLACKMARKET_Z + 0.35,
                OXTARGET_RAY_BM_RAD, OXTARGET_RAY_BM_DIST, score))
            {
                if (score < bestScore && OxTargetMgr_IsZoneEnabled(18)) { bestScore = score; bestType = TARGET_TYPE_ZONE; bestId = 18; bestSubPart = 0; bestX = CRIME_BLACKMARKET_X; bestY = CRIME_BLACKMARKET_Y; bestZ = CRIME_BLACKMARKET_Z; }
            }
        }

        // Depot Kurir Paket
        if (GetPlayerDistanceFromPoint(playerid, JOB_DELIVERY_DEPOT_X, JOB_DELIVERY_DEPOT_Y, JOB_DELIVERY_DEPOT_Z) <= OXTARGET_RAY_DELIV_DIST
            && (!useOcclusion || OxTarget_Dist3D(cx, cy, cz, JOB_DELIVERY_DEPOT_X, JOB_DELIVERY_DEPOT_Y, JOB_DELIVERY_DEPOT_Z) <= maxCamDist))
        {
            if (OxTarget_RayHitsCylinder(cx, cy, cz, fx, fy, fz,
                JOB_DELIVERY_DEPOT_X, JOB_DELIVERY_DEPOT_Y, JOB_DELIVERY_DEPOT_Z - 0.60, JOB_DELIVERY_DEPOT_Z + 1.45,
                OXTARGET_RAY_DELIV_RAD, OXTARGET_RAY_DELIV_DIST, score))
            {
                if (score < bestScore && OxTargetMgr_IsZoneEnabled(22)) { bestScore = score; bestType = TARGET_TYPE_ZONE; bestId = 22; bestSubPart = 0; bestX = JOB_DELIVERY_DEPOT_X; bestY = JOB_DELIVERY_DEPOT_Y; bestZ = JOB_DELIVERY_DEPOT_Z; }
            }
        }

        // Pengolahan Kanabis
        if (GetPlayerDistanceFromPoint(playerid, CRIME_KANABIS_OLAH_X, CRIME_KANABIS_OLAH_Y, CRIME_KANABIS_OLAH_Z) <= OXTARGET_RAY_OLAHK_DIST
            && (!useOcclusion || OxTarget_Dist3D(cx, cy, cz, CRIME_KANABIS_OLAH_X, CRIME_KANABIS_OLAH_Y, CRIME_KANABIS_OLAH_Z) <= maxCamDist))
        {
            if (OxTarget_RayHitsCylinder(cx, cy, cz, fx, fy, fz,
                CRIME_KANABIS_OLAH_X, CRIME_KANABIS_OLAH_Y, CRIME_KANABIS_OLAH_Z - 0.85, CRIME_KANABIS_OLAH_Z + 0.75,
                OXTARGET_RAY_OLAHK_RAD, OXTARGET_RAY_OLAHK_DIST, score))
            {
                if (score < bestScore && OxTargetMgr_IsZoneEnabled(25)) { bestScore = score; bestType = TARGET_TYPE_ZONE; bestId = 25; bestSubPart = 0; bestX = CRIME_KANABIS_OLAH_X; bestY = CRIME_KANABIS_OLAH_Y; bestZ = CRIME_KANABIS_OLAH_Z; }
            }
        }

        // Mixer Uranium
        if (GetPlayerDistanceFromPoint(playerid, CRIME_URANIUM_MIX_X, CRIME_URANIUM_MIX_Y, CRIME_URANIUM_MIX_Z) <= OXTARGET_RAY_MIXU_DIST
            && (!useOcclusion || OxTarget_Dist3D(cx, cy, cz, CRIME_URANIUM_MIX_X, CRIME_URANIUM_MIX_Y, CRIME_URANIUM_MIX_Z) <= maxCamDist))
        {
            if (OxTarget_RayHitsCylinder(cx, cy, cz, fx, fy, fz,
                CRIME_URANIUM_MIX_X, CRIME_URANIUM_MIX_Y, CRIME_URANIUM_MIX_Z - 0.85, CRIME_URANIUM_MIX_Z + 1.35,
                OXTARGET_RAY_MIXU_RAD, OXTARGET_RAY_MIXU_DIST, score))
            {
                if (score < bestScore && OxTargetMgr_IsZoneEnabled(27)) { bestScore = score; bestType = TARGET_TYPE_ZONE; bestId = 27; bestSubPart = 0; bestX = CRIME_URANIUM_MIX_X; bestY = CRIME_URANIUM_MIX_Y; bestZ = CRIME_URANIUM_MIX_Z; }
            }
        }
    }

    // Garasi Umum
    for (new i = 0; i < gPublicGarageCount; i++)
    {
        if (!gPublicGarages[i][pgActive]) continue;
        if (gPublicGarages[i][pgInterior] != pInt || gPublicGarages[i][pgVirtualWorld] != pVw) continue;
        if (GetPlayerDistanceFromPoint(playerid, gPublicGarages[i][pgPosX], gPublicGarages[i][pgPosY], gPublicGarages[i][pgPosZ]) > OXTARGET_RAY_GARAGE_DIST) continue;
        if (useOcclusion && OxTarget_Dist3D(cx, cy, cz, gPublicGarages[i][pgPosX], gPublicGarages[i][pgPosY], gPublicGarages[i][pgPosZ]) > maxCamDist) continue;
        if (OxTarget_RayHitsCylinder(cx, cy, cz, fx, fy, fz,
            gPublicGarages[i][pgPosX], gPublicGarages[i][pgPosY],
            gPublicGarages[i][pgPosZ] - 0.90, gPublicGarages[i][pgPosZ] + 0.35,
            OXTARGET_RAY_GARAGE_RAD, OXTARGET_RAY_GARAGE_DIST, score))
        {
            if (score < bestScore && OxTargetMgr_IsZoneEnabled(5)) { bestScore = score; bestType = TARGET_TYPE_ZONE; bestId = 5; bestSubPart = i; bestX = gPublicGarages[i][pgPosX]; bestY = gPublicGarages[i][pgPosY]; bestZ = gPublicGarages[i][pgPosZ]; }
        }
    }

    // Toko / Warung
    for (new i = 0; i < INV_MAX_SHOPS; i++)
    {
        if (!gShops[i][shActive]) continue;
        if (gShops[i][shInterior] != pInt || gShops[i][shVirtualWorld] != pVw) continue;
        if (GetPlayerDistanceFromPoint(playerid, gShops[i][shPosX], gShops[i][shPosY], gShops[i][shPosZ]) > OXTARGET_RAY_SHOP_DIST) continue;
        if (useOcclusion && OxTarget_Dist3D(cx, cy, cz, gShops[i][shPosX], gShops[i][shPosY], gShops[i][shPosZ]) > maxCamDist) continue;
        if (OxTarget_RayHitsCylinder(cx, cy, cz, fx, fy, fz,
            gShops[i][shPosX], gShops[i][shPosY],
            gShops[i][shPosZ] - 0.90, gShops[i][shPosZ] + 0.35,
            OXTARGET_RAY_SHOP_RAD, OXTARGET_RAY_SHOP_DIST, score))
        {
            if (score < bestScore && OxTargetMgr_IsZoneEnabled(6)) { bestScore = score; bestType = TARGET_TYPE_ZONE; bestId = 6; bestSubPart = i; bestX = gShops[i][shPosX]; bestY = gShops[i][shPosY]; bestZ = gShops[i][shPosZ]; }
        }
    }

    // Loker Penyimpanan
    for (new i = 0; i < INV_MAX_STORAGES; i++)
    {
        if (!gStorages[i][stActive]) continue;
        if (gStorages[i][stInterior] != pInt || gStorages[i][stVirtualWorld] != pVw) continue;
        if (GetPlayerDistanceFromPoint(playerid, gStorages[i][stPosX], gStorages[i][stPosY], gStorages[i][stPosZ]) > OXTARGET_RAY_LOKER_DIST) continue;
        if (useOcclusion && OxTarget_Dist3D(cx, cy, cz, gStorages[i][stPosX], gStorages[i][stPosY], gStorages[i][stPosZ]) > maxCamDist) continue;
        if (OxTarget_RayHitsCylinder(cx, cy, cz, fx, fy, fz,
            gStorages[i][stPosX], gStorages[i][stPosY],
            gStorages[i][stPosZ] - 0.90, gStorages[i][stPosZ] + 0.35,
            OXTARGET_RAY_LOKER_RAD, OXTARGET_RAY_LOKER_DIST, score))
        {
            if (score < bestScore && OxTargetMgr_IsZoneEnabled(13)) { bestScore = score; bestType = TARGET_TYPE_ZONE; bestId = 13; bestSubPart = i; bestX = gStorages[i][stPosX]; bestY = gStorages[i][stPosY]; bestZ = gStorages[i][stPosZ]; }
        }
    }

    // 8 Kios Pasar Kota
    for (new i = 0; i < gPasarPointCount; i++)
    {
        if (!gPasarPoints[i][ppActive]) continue;
        if (gPasarPoints[i][ppInterior] != pInt || gPasarPoints[i][ppVirtualWorld] != pVw) continue;
        if (GetPlayerDistanceFromPoint(playerid, gPasarPoints[i][ppPosX], gPasarPoints[i][ppPosY], gPasarPoints[i][ppPosZ]) > OXTARGET_RAY_PASAR_DIST) continue;
        if (useOcclusion && OxTarget_Dist3D(cx, cy, cz, gPasarPoints[i][ppPosX], gPasarPoints[i][ppPosY], gPasarPoints[i][ppPosZ]) > maxCamDist) continue;
        if (OxTarget_RayHitsCylinder(cx, cy, cz, fx, fy, fz,
            gPasarPoints[i][ppPosX], gPasarPoints[i][ppPosY],
            gPasarPoints[i][ppPosZ] - 0.90, gPasarPoints[i][ppPosZ] + 0.35,
            OXTARGET_RAY_PASAR_RAD, OXTARGET_RAY_PASAR_DIST, score))
        {
            if (score < bestScore && OxTargetMgr_IsZoneEnabled(14)) { bestScore = score; bestType = TARGET_TYPE_ZONE; bestId = 14; bestSubPart = i; bestX = gPasarPoints[i][ppPosX]; bestY = gPasarPoints[i][ppPosY]; bestZ = gPasarPoints[i][ppPosZ]; }
        }
    }

    // Pintu Masuk/Keluar Interior
    for (new i = 0; i < gWorldDoorCount; i++)
    {
        if (!gWorldDoors[i][wdActive]) continue;
        if (gWorldDoors[i][wdExtInt] == pInt && gWorldDoors[i][wdExtVw] == pVw
            && GetPlayerDistanceFromPoint(playerid, gWorldDoors[i][wdExtX], gWorldDoors[i][wdExtY], gWorldDoors[i][wdExtZ]) <= OXTARGET_RAY_DOOR_DIST
            && (!useOcclusion || OxTarget_Dist3D(cx, cy, cz, gWorldDoors[i][wdExtX], gWorldDoors[i][wdExtY], gWorldDoors[i][wdExtZ]) <= maxCamDist))
        {
            if (OxTarget_RayHitsCylinder(cx, cy, cz, fx, fy, fz,
                gWorldDoors[i][wdExtX], gWorldDoors[i][wdExtY],
                gWorldDoors[i][wdExtZ] - 0.95, gWorldDoors[i][wdExtZ] + 1.35,
                OXTARGET_RAY_DOOR_RAD, OXTARGET_RAY_DOOR_DIST, score))
            {
                if (score < bestScore && OxTargetMgr_IsZoneEnabled(29)) { bestScore = score; bestType = TARGET_TYPE_ZONE; bestId = 29; bestSubPart = i; bestX = gWorldDoors[i][wdExtX]; bestY = gWorldDoors[i][wdExtY]; bestZ = gWorldDoors[i][wdExtZ]; }
            }
        }
        if ((gWorldDoors[i][wdIntX] != 0.0 || gWorldDoors[i][wdIntY] != 0.0 || gWorldDoors[i][wdIntZ] != 0.0)
            && gWorldDoors[i][wdIntInt] == pInt && gWorldDoors[i][wdIntVw] == pVw
            && GetPlayerDistanceFromPoint(playerid, gWorldDoors[i][wdIntX], gWorldDoors[i][wdIntY], gWorldDoors[i][wdIntZ]) <= OXTARGET_RAY_DOOR_DIST
            && (!useOcclusion || OxTarget_Dist3D(cx, cy, cz, gWorldDoors[i][wdIntX], gWorldDoors[i][wdIntY], gWorldDoors[i][wdIntZ]) <= maxCamDist))
        {
            if (OxTarget_RayHitsCylinder(cx, cy, cz, fx, fy, fz,
                gWorldDoors[i][wdIntX], gWorldDoors[i][wdIntY],
                gWorldDoors[i][wdIntZ] - 0.95, gWorldDoors[i][wdIntZ] + 1.35,
                OXTARGET_RAY_DOOR_RAD, OXTARGET_RAY_DOOR_DIST, score))
            {
                if (score < bestScore && OxTargetMgr_IsZoneEnabled(30)) { bestScore = score; bestType = TARGET_TYPE_ZONE; bestId = 30; bestSubPart = i; bestX = gWorldDoors[i][wdIntX]; bestY = gWorldDoors[i][wdIntY]; bestZ = gWorldDoors[i][wdIntZ]; }
            }
        }
    }

    // Pintu Properti (Rumah & Rusun), Gerbang Gudang (zone 36), Garasi Pribadi, & Interior Exit/Lemari Brankas (silinder ketat ber-occlusion)
    for (new i = 0; i < PROP_MAX_HOUSES; i++)
    {
        if (!gPropHouses[i][phActive]) continue;
        if (gPropHouses[i][phExtInt] == pInt && gPropHouses[i][phExtVw] == pVw
            && GetPlayerDistanceFromPoint(playerid, gPropHouses[i][phExtX], gPropHouses[i][phExtY], gPropHouses[i][phExtZ]) <= 2.8
            && (!useOcclusion || OxTarget_Dist3D(cx, cy, cz, gPropHouses[i][phExtX], gPropHouses[i][phExtY], gPropHouses[i][phExtZ]) <= (maxCamDist + 0.40)))
        {
            if (OxTarget_RayHitsCylinder(cx, cy, cz, fx, fy, fz,
                gPropHouses[i][phExtX], gPropHouses[i][phExtY],
                gPropHouses[i][phExtZ] - 0.90, gPropHouses[i][phExtZ] + 1.25, 0.72, 2.8, score))
            {
                if (score < bestScore && OxTargetMgr_IsZoneEnabled(32)) { bestScore = score; bestType = TARGET_TYPE_ZONE; bestId = 32; bestSubPart = Prop_EncodeTargetSub(PROP_TYPE_HOUSE, i); bestX = gPropHouses[i][phExtX]; bestY = gPropHouses[i][phExtY]; bestZ = gPropHouses[i][phExtZ]; }
            }
        }
        if (pVw >= PROP_VW_HOUSE_BASE && gPropHouses[i][phIntInt] == pInt && gPropHouses[i][phIntVw] == pVw)
        {
            if (GetPlayerDistanceFromPoint(playerid, gPropHouses[i][phIntX], gPropHouses[i][phIntY], gPropHouses[i][phIntZ]) <= 3.0
                && (!useOcclusion || OxTarget_Dist3D(cx, cy, cz, gPropHouses[i][phIntX], gPropHouses[i][phIntY], gPropHouses[i][phIntZ]) <= (maxCamDist + 0.40)))
            {
                if (OxTarget_RayHitsCylinder(cx, cy, cz, fx, fy, fz,
                    gPropHouses[i][phIntX], gPropHouses[i][phIntY],
                    gPropHouses[i][phIntZ] - 0.90, gPropHouses[i][phIntZ] + 1.25, 0.72, 3.0, score))
                {
                    if (score < bestScore && OxTargetMgr_IsZoneEnabled(33)) { bestScore = score; bestType = TARGET_TYPE_ZONE; bestId = 33; bestSubPart = Prop_EncodeTargetSub(PROP_TYPE_HOUSE, i); bestX = gPropHouses[i][phIntX]; bestY = gPropHouses[i][phIntY]; bestZ = gPropHouses[i][phIntZ]; }
                }
            }
            if (GetPlayerDistanceFromPoint(playerid, gPropHouses[i][phSafeX], gPropHouses[i][phSafeY], gPropHouses[i][phSafeZ]) <= 3.2
                && (!useOcclusion || OxTarget_Dist3D(cx, cy, cz, gPropHouses[i][phSafeX], gPropHouses[i][phSafeY], gPropHouses[i][phSafeZ]) <= (maxCamDist + 0.40)))
            {
                if (OxTarget_RayHitsCylinder(cx, cy, cz, fx, fy, fz,
                    gPropHouses[i][phSafeX], gPropHouses[i][phSafeY],
                    gPropHouses[i][phSafeZ] - 0.90, gPropHouses[i][phSafeZ] + 0.85, 0.75, 3.2, score))
                {
                    if (score < bestScore && OxTargetMgr_IsZoneEnabled(34)) { bestScore = score; bestType = TARGET_TYPE_ZONE; bestId = 34; bestSubPart = Prop_EncodeTargetSub(PROP_TYPE_HOUSE, i); bestX = gPropHouses[i][phSafeX]; bestY = gPropHouses[i][phSafeY]; bestZ = gPropHouses[i][phSafeZ]; }
                }
            }
        }
    }
    for (new i = 0; i < PROP_MAX_RUSUNS; i++)
    {
        if (!gPropRusuns[i][prActive]) continue;
        if (gPropRusuns[i][prExtInt] == pInt && gPropRusuns[i][prExtVw] == pVw
            && GetPlayerDistanceFromPoint(playerid, gPropRusuns[i][prExtX], gPropRusuns[i][prExtY], gPropRusuns[i][prExtZ]) <= 2.6
            && (!useOcclusion || OxTarget_Dist3D(cx, cy, cz, gPropRusuns[i][prExtX], gPropRusuns[i][prExtY], gPropRusuns[i][prExtZ]) <= (maxCamDist + 0.40)))
        {
            if (OxTarget_RayHitsCylinder(cx, cy, cz, fx, fy, fz,
                gPropRusuns[i][prExtX], gPropRusuns[i][prExtY],
                gPropRusuns[i][prExtZ] - 0.90, gPropRusuns[i][prExtZ] + 1.25, 0.70, 2.6, score))
            {
                if (score < bestScore && OxTargetMgr_IsZoneEnabled(32)) { bestScore = score; bestType = TARGET_TYPE_ZONE; bestId = 32; bestSubPart = Prop_EncodeTargetSub(PROP_TYPE_RUSUN, i); bestX = gPropRusuns[i][prExtX]; bestY = gPropRusuns[i][prExtY]; bestZ = gPropRusuns[i][prExtZ]; }
            }
        }
        if (pVw >= PROP_VW_RUSUN_BASE && pVw < PROP_VW_HOUSE_BASE && gPropRusuns[i][prIntInt] == pInt && gPropRusuns[i][prIntVw] == pVw)
        {
            if (GetPlayerDistanceFromPoint(playerid, gPropRusuns[i][prIntX], gPropRusuns[i][prIntY], gPropRusuns[i][prIntZ]) <= 3.0
                && (!useOcclusion || OxTarget_Dist3D(cx, cy, cz, gPropRusuns[i][prIntX], gPropRusuns[i][prIntY], gPropRusuns[i][prIntZ]) <= (maxCamDist + 0.40)))
            {
                if (OxTarget_RayHitsCylinder(cx, cy, cz, fx, fy, fz,
                    gPropRusuns[i][prIntX], gPropRusuns[i][prIntY],
                    gPropRusuns[i][prIntZ] - 0.90, gPropRusuns[i][prIntZ] + 1.25, 0.72, 3.0, score))
                {
                    if (score < bestScore && OxTargetMgr_IsZoneEnabled(33)) { bestScore = score; bestType = TARGET_TYPE_ZONE; bestId = 33; bestSubPart = Prop_EncodeTargetSub(PROP_TYPE_RUSUN, i); bestX = gPropRusuns[i][prIntX]; bestY = gPropRusuns[i][prIntY]; bestZ = gPropRusuns[i][prIntZ]; }
                }
            }
            if (GetPlayerDistanceFromPoint(playerid, PROP_RUSUN_SAFE_X, PROP_RUSUN_SAFE_Y, PROP_RUSUN_SAFE_Z) <= 3.2
                && (!useOcclusion || OxTarget_Dist3D(cx, cy, cz, PROP_RUSUN_SAFE_X, PROP_RUSUN_SAFE_Y, PROP_RUSUN_SAFE_Z) <= (maxCamDist + 0.40)))
            {
                if (OxTarget_RayHitsCylinder(cx, cy, cz, fx, fy, fz,
                    PROP_RUSUN_SAFE_X, PROP_RUSUN_SAFE_Y,
                    PROP_RUSUN_SAFE_Z - 0.95, PROP_RUSUN_SAFE_Z + 0.95, 0.80, 3.2, score))
                {
                    if (score < bestScore && OxTargetMgr_IsZoneEnabled(34)) { bestScore = score; bestType = TARGET_TYPE_ZONE; bestId = 34; bestSubPart = Prop_EncodeTargetSub(PROP_TYPE_RUSUN, i); bestX = PROP_RUSUN_SAFE_X; bestY = PROP_RUSUN_SAFE_Y; bestZ = PROP_RUSUN_SAFE_Z; }
                }
            }
        }
    }
    for (new i = 0; i < PROP_MAX_GARAGES; i++)
    {
        if (!gPropGarages[i][pgrActive]) continue;
        if (gPropGarages[i][pgrInterior] != pInt || gPropGarages[i][pgrVw] != pVw) continue;
        if (GetPlayerDistanceFromPoint(playerid, gPropGarages[i][pgrPosX], gPropGarages[i][pgrPosY], gPropGarages[i][pgrPosZ]) > 3.2) continue;
        if (useOcclusion && OxTarget_Dist3D(cx, cy, cz, gPropGarages[i][pgrPosX], gPropGarages[i][pgrPosY], gPropGarages[i][pgrPosZ]) > maxCamDist) continue;
        if (OxTarget_RayHitsCylinder(cx, cy, cz, fx, fy, fz,
            gPropGarages[i][pgrPosX], gPropGarages[i][pgrPosY],
            gPropGarages[i][pgrPosZ] - 0.85, gPropGarages[i][pgrPosZ] + 1.15, 0.60, 3.2, score))
        {
            if (score < bestScore && OxTargetMgr_IsZoneEnabled(35)) { bestScore = score; bestType = TARGET_TYPE_ZONE; bestId = 35; bestSubPart = Prop_EncodeTargetSub(PROP_TYPE_GARAGE, i); bestX = gPropGarages[i][pgrPosX]; bestY = gPropGarages[i][pgrPosY]; bestZ = gPropGarages[i][pgrPosZ]; }
        }
    }

    // Fase 2B Fallback: Loket Impound SAPD (37), Meja Kerja Crafting (38), Broker Car Steal (39)
    if (pInt == 0 && pVw == 0)
    {
        if (GetPlayerDistanceFromPoint(playerid, VEH_IMPOUND_NPC_X, VEH_IMPOUND_NPC_Y, VEH_IMPOUND_NPC_Z) <= 4.2
            && (!useOcclusion || OxTarget_Dist3D(cx, cy, cz, VEH_IMPOUND_NPC_X, VEH_IMPOUND_NPC_Y, VEH_IMPOUND_NPC_Z) <= (maxCamDist + 0.45)))
        {
            if (OxTarget_RayHitsCylinder(cx, cy, cz, fx, fy, fz,
                VEH_IMPOUND_NPC_X, VEH_IMPOUND_NPC_Y, VEH_IMPOUND_NPC_Z - 0.90, VEH_IMPOUND_NPC_Z + 0.95, 0.72, 4.2, score))
            {
                if (score < bestScore && OxTargetMgr_IsZoneEnabled(37)) { bestScore = score; bestType = TARGET_TYPE_ZONE; bestId = 37; bestSubPart = 0; bestX = VEH_IMPOUND_NPC_X; bestY = VEH_IMPOUND_NPC_Y; bestZ = VEH_IMPOUND_NPC_Z; }
            }
        }
        for (new b = 0; b < CRAFT_MAX_BENCHES; b++)
        {
            if (GetPlayerDistanceFromPoint(playerid, gCraftBenches[b][cbX], gCraftBenches[b][cbY], gCraftBenches[b][cbZ]) > 3.6) continue;
            if (useOcclusion && OxTarget_Dist3D(cx, cy, cz, gCraftBenches[b][cbX], gCraftBenches[b][cbY], gCraftBenches[b][cbZ]) > (maxCamDist + 0.45)) continue;
            if (OxTarget_RayHitsCylinder(cx, cy, cz, fx, fy, fz,
                gCraftBenches[b][cbX], gCraftBenches[b][cbY], gCraftBenches[b][cbZ] - 0.95, gCraftBenches[b][cbZ] + 0.75, 0.82, 3.6, score))
            {
                if (score < bestScore && OxTargetMgr_IsZoneEnabled(38)) { bestScore = score; bestType = TARGET_TYPE_ZONE; bestId = 38; bestSubPart = b; bestX = gCraftBenches[b][cbX]; bestY = gCraftBenches[b][cbY]; bestZ = gCraftBenches[b][cbZ]; }
            }
        }
        if (GetPlayerDistanceFromPoint(playerid, CARSTEAL_NPC_X, CARSTEAL_NPC_Y, CARSTEAL_NPC_Z) <= 4.2
            && (!useOcclusion || OxTarget_Dist3D(cx, cy, cz, CARSTEAL_NPC_X, CARSTEAL_NPC_Y, CARSTEAL_NPC_Z) <= (maxCamDist + 0.45)))
        {
            if (OxTarget_RayHitsCylinder(cx, cy, cz, fx, fy, fz,
                CARSTEAL_NPC_X, CARSTEAL_NPC_Y, CARSTEAL_NPC_Z - 0.90, CARSTEAL_NPC_Z + 0.95, 0.72, 4.2, score))
            {
                if (score < bestScore && OxTargetMgr_IsZoneEnabled(39)) { bestScore = score; bestType = TARGET_TYPE_ZONE; bestId = 39; bestSubPart = 0; bestX = CARSTEAL_NPC_X; bestY = CARSTEAL_NPC_Y; bestZ = CARSTEAL_NPC_Z; }
            }
        }
        // Fase 2C Fallback: Cuci RedMoney (44) & Tungku Pemusnahan Bukti SAPD (45)
        if (GetPlayerDistanceFromPoint(playerid, REDMONEY_WASH_X, REDMONEY_WASH_Y, REDMONEY_WASH_Z) <= 4.5)
        {
            if (OxTarget_RayHitsCylinder(cx, cy, cz, fx, fy, fz,
                REDMONEY_WASH_X, REDMONEY_WASH_Y, REDMONEY_WASH_Z - 1.0, REDMONEY_WASH_Z + 1.2, 1.1, 4.5, score))
            {
                if (score < bestScore && OxTargetMgr_IsZoneEnabled(44)) { bestScore = score; bestType = TARGET_TYPE_ZONE; bestId = 44; bestSubPart = 1; bestX = REDMONEY_WASH_X; bestY = REDMONEY_WASH_Y; bestZ = REDMONEY_WASH_Z; }
            }
        }
        if (GetPlayerDistanceFromPoint(playerid, FAC2C_MELT_X, FAC2C_MELT_Y, FAC2C_MELT_Z) <= 5.5)
        {
            if (OxTarget_RayHitsCylinder(cx, cy, cz, fx, fy, fz,
                FAC2C_MELT_X, FAC2C_MELT_Y, FAC2C_MELT_Z - 1.0, FAC2C_MELT_Z + 1.5, 1.3, 5.5, score))
            {
                if (score < bestScore && OxTargetMgr_IsZoneEnabled(45)) { bestScore = score; bestType = TARGET_TYPE_ZONE; bestId = 45; bestSubPart = 0; bestX = FAC2C_MELT_X; bestY = FAC2C_MELT_Y; bestZ = FAC2C_MELT_Z; }
            }
        }

        // Petani Fallback: Lumbung Tani Flint (59)
        if (GetPlayerDistanceFromPoint(playerid, JOB3C_FARMER_LUMBUNG_X, JOB3C_FARMER_LUMBUNG_Y, JOB3C_FARMER_LUMBUNG_Z) <= 4.8)
        {
            if (OxTarget_RayHitsCylinder(cx, cy, cz, fx, fy, fz,
                JOB3C_FARMER_LUMBUNG_X, JOB3C_FARMER_LUMBUNG_Y, JOB3C_FARMER_LUMBUNG_Z - 0.9, JOB3C_FARMER_LUMBUNG_Z + 1.4, 1.0, 4.8, score))
            {
                if (score < bestScore && OxTargetMgr_IsZoneEnabled(OXZONE_FARMER_LUMBUNG)) { bestScore = score; bestType = TARGET_TYPE_ZONE; bestId = OXZONE_FARMER_LUMBUNG; bestSubPart = 0; bestX = JOB3C_FARMER_LUMBUNG_X; bestY = JOB3C_FARMER_LUMBUNG_Y; bestZ = JOB3C_FARMER_LUMBUNG_Z; }
            }
        }
    }
    // Fase 2C Fallback: Pintu Markas Gang (40/41), Brankas Gang (42) & Garasi Gang (43)
    for (new i = 0; i < FAMILY_MAX_COUNT; i++)
    {
        if (!gFamilies[i][fmActive]) continue;
        if (pInt == gFamilies[i][fmExtInt] && pVw == gFamilies[i][fmExtVw]
            && GetPlayerDistanceFromPoint(playerid, gFamilies[i][fmExtX], gFamilies[i][fmExtY], gFamilies[i][fmExtZ]) <= 4.0)
        {
            if (OxTarget_RayHitsCylinder(cx, cy, cz, fx, fy, fz,
                gFamilies[i][fmExtX], gFamilies[i][fmExtY], gFamilies[i][fmExtZ] - 0.9, gFamilies[i][fmExtZ] + 1.4, 0.95, 4.0, score))
            {
                if (score < bestScore && OxTargetMgr_IsZoneEnabled(40)) { bestScore = score; bestType = TARGET_TYPE_ZONE; bestId = 40; bestSubPart = gFamilies[i][fmId]; bestX = gFamilies[i][fmExtX]; bestY = gFamilies[i][fmExtY]; bestZ = gFamilies[i][fmExtZ]; }
            }
        }
        if (pInt == gFamilies[i][fmIntInt] && pVw == gFamilies[i][fmIntVw])
        {
            if (GetPlayerDistanceFromPoint(playerid, gFamilies[i][fmIntX], gFamilies[i][fmIntY], gFamilies[i][fmIntZ]) <= 4.0)
            {
                if (OxTarget_RayHitsCylinder(cx, cy, cz, fx, fy, fz,
                    gFamilies[i][fmIntX], gFamilies[i][fmIntY], gFamilies[i][fmIntZ] - 0.9, gFamilies[i][fmIntZ] + 1.4, 0.95, 4.0, score))
                {
                    if (score < bestScore && OxTargetMgr_IsZoneEnabled(41)) { bestScore = score; bestType = TARGET_TYPE_ZONE; bestId = 41; bestSubPart = gFamilies[i][fmId]; bestX = gFamilies[i][fmIntX]; bestY = gFamilies[i][fmIntY]; bestZ = gFamilies[i][fmIntZ]; }
                }
            }
            if (GetPlayerDistanceFromPoint(playerid, gFamilies[i][fmBrankasX], gFamilies[i][fmBrankasY], gFamilies[i][fmBrankasZ]) <= 4.0)
            {
                if (OxTarget_RayHitsCylinder(cx, cy, cz, fx, fy, fz,
                    gFamilies[i][fmBrankasX], gFamilies[i][fmBrankasY], gFamilies[i][fmBrankasZ] - 0.9, gFamilies[i][fmBrankasZ] + 1.2, 0.95, 4.0, score))
                {
                    if (score < bestScore && OxTargetMgr_IsZoneEnabled(42)) { bestScore = score; bestType = TARGET_TYPE_ZONE; bestId = 42; bestSubPart = gFamilies[i][fmId]; bestX = gFamilies[i][fmBrankasX]; bestY = gFamilies[i][fmBrankasY]; bestZ = gFamilies[i][fmBrankasZ]; }
                }
            }
        }
    }
    for (new g = 0; g < FAMILY_MAX_GARAGES; g++)
    {
        if (!gFamilyGarages[g][fgActive]) continue;
        if (pInt != gFamilyGarages[g][fgInterior] || pVw != gFamilyGarages[g][fgVw]) continue;
        if (GetPlayerDistanceFromPoint(playerid, gFamilyGarages[g][fgPosX], gFamilyGarages[g][fgPosY], gFamilyGarages[g][fgPosZ]) <= 5.0)
        {
            if (OxTarget_RayHitsCylinder(cx, cy, cz, fx, fy, fz,
                gFamilyGarages[g][fgPosX], gFamilyGarages[g][fgPosY], gFamilyGarages[g][fgPosZ] - 0.9, gFamilyGarages[g][fgPosZ] + 1.4, 1.1, 5.0, score))
            {
                if (score < bestScore && OxTargetMgr_IsZoneEnabled(43)) { bestScore = score; bestType = TARGET_TYPE_ZONE; bestId = 43; bestSubPart = gFamilyGarages[g][fgId]; bestX = gFamilyGarages[g][fgPosX]; bestY = gFamilyGarages[g][fgPosY]; bestZ = gFamilyGarages[g][fgPosZ]; }
            }
        }
    }

    // Pindai titik/NPC kustom dari cache DB ox_target_rules (0 query DB saat tick)
    new mgrRuleSlot = -1;
    new Float:mgrX = 0.0, Float:mgrY = 0.0, Float:mgrZ = 0.0;
    if (OxTargetMgr_ScanCustomPoints(playerid, pInt, pVw, cx, cy, cz, fx, fy, fz,
        useOcclusion, camHitDist, bestScore, mgrRuleSlot, mgrX, mgrY, mgrZ))
    {
        bestType = TARGET_TYPE_CUSTOM_RULE;
        bestId = mgrRuleSlot;
        bestSubPart = 0;
        bestX = mgrX;
        bestY = mgrY;
        bestZ = mgrZ;
    }

    if (bestType == TARGET_TYPE_NONE) return false;
    outType = bestType;
    outId = bestId;
    outSubPart = bestSubPart;
    outHitX = bestX;
    outHitY = bestY;
    outHitZ = bestZ;
    return true;
}

// Bangun signature anti-spam & kirim opsi target ke overlay CEF (digunakan bersama Native Raycast & Fallback)
static stock OxTarget_EmitTargetResult(
    playerid,
    E_OXTARGET_TYPE:bestType, bestId, bestSubPart,
    Float:hitX = 0.0, Float:hitY = 0.0, Float:hitZ = 0.0)
{
    new fid = gPlayer[playerid][pFactionId];
    new bool:onDuty = gFactionPlayer[playerid][fpDuty];

    new bestPid = (bestType == TARGET_TYPE_GLOBAL_PLAYER) ? bestId : INVALID_PLAYER_ID;
    new bestVid = (bestType == TARGET_TYPE_GLOBAL_VEHICLE) ? bestId : INVALID_VEHICLE_ID;
    new zoneCode = (bestType == TARGET_TYPE_ZONE) ? bestId : 0;
    new modelSlot = (bestType == TARGET_TYPE_MODEL) ? bestId : -1;

    new sig[64];
    new targetEmote = -1;
    new carryMode = 0;
    new bool:isDelivVan = false;
    new bool:canModshopVeh = false;
    new bool:canImpoundVeh = false;
    new bool:isCarStealTarget = false;
    new bool:canSellVehToPlayer = false;

    if (bestPid != INVALID_PLAYER_ID)
    {
        targetEmote = Radial_GetActiveEmoteIdx(bestPid);
        if (gOxCarryTarget[playerid] == bestPid) carryMode = 2;
        else if (gOxCarryTarget[playerid] == INVALID_PLAYER_ID && gOxCarryCarrier[playerid] == INVALID_PLAYER_ID && gOxCarryCarrier[bestPid] == INVALID_PLAYER_ID) carryMode = 1;
        new nearOwnVid = Veh_FindNearestControllable(playerid, 8.0);
        canSellVehToPlayer = (nearOwnVid != INVALID_VEHICLE_ID && gVehRuntime[nearOwnVid][vrActive] && gVehRuntime[nearOwnVid][vrType] == VEH_TYPE_OWNED);
        format(sig, sizeof(sig), "P:%d:%d:%d:%d:%d:%d", bestPid, fid, onDuty ? 1 : 0, carryMode, targetEmote, canSellVehToPlayer ? 1 : 0);
    }
    else if (bestVid != INVALID_VEHICLE_ID)
    {
        isDelivVan = (gJobPlayer[playerid][jpDelivActive] && !gJobPlayer[playerid][jpDelivReturning]
            && bestVid == gJobPlayer[playerid][jpDelivVehId]);
        new bool:isOwnedVeh = (gVehRuntime[bestVid][vrActive] && gVehRuntime[bestVid][vrType] == VEH_TYPE_OWNED);
        canModshopVeh = (isOwnedVeh && VehMod_IsVehicleInModshopZone(bestVid, 9.5)
            && ((gVehRuntime[bestVid][vrOwnerCharId] == gPlayer[playerid][pCharId]) || (onDuty && fid == FACTION_BENGKEL)));
        canImpoundVeh = (isOwnedVeh && onDuty && fid == FACTION_SAPD);
        isCarStealTarget = CarSteal_IsTargetVehicleForPlayer(playerid, bestVid);

        new eE, eL, eA, eD, eBon, eBoot, eObj;
        GetVehicleParamsEx(bestVid, eE, eL, eA, eD, eBon, eBoot, eObj);
        new dFL, dFR, dRL, dRR;
        GetVehicleParamsCarDoors(bestVid, dFL, dFR, dRL, dRR);
        new extraFlags = (canModshopVeh ? 1 : 0) | (canImpoundVeh ? 2 : 0) | (isCarStealTarget ? 4 : 0);
        format(sig, sizeof(sig), "V:%d:%d:%d:%d:%d:%d:%d:%d:%d:%d:%d",
            bestVid, bestSubPart, fid, onDuty ? 1 : 0,
            (eBon == 1) ? 1 : 0, (eBoot == 1) ? 1 : 0,
            (dFL == 1) ? 1 : 0, (dFR == 1) ? 1 : 0,
            ((dRL == 1) ? 2 : 0) + ((dRR == 1) ? 1 : 0),
            isDelivVan ? (gJobPlayer[playerid][jpDelivCarrying] ? 2 : 1) : 0,
            extraFlags);
    }
    else if (zoneCode > 0)
    {
        if (zoneCode >= 32 && zoneCode <= 36)
        {
            new pType, pIdx, bool:pOwned, bool:pAuth, bool:pLocked;
            Prop_DecodeTargetSub(bestSubPart, pType, pIdx);
            Prop_GetTargetAccessState(playerid, pType, pIdx, pOwned, pAuth, pLocked);
            format(sig, sizeof(sig), "Z:%d:%d:%d:%d:%d", zoneCode, bestSubPart, pOwned ? 1 : 0, pAuth ? 1 : 0, pLocked ? 1 : 0);
        }
        else
        {
            format(sig, sizeof(sig), "Z:%d:%d", zoneCode, bestSubPart);
        }
    }
    else if (modelSlot >= 0 && modelSlot < gOxModelCount && gOxModels[modelSlot][omUsed])
    {
        format(sig, sizeof(sig), "M:%d:%d", modelSlot, bestSubPart);
    }
    else if (bestType == TARGET_TYPE_CUSTOM_RULE && bestId >= 0)
    {
        format(sig, sizeof(sig), "CR:%d:%d", bestId, bestSubPart);
    }
    else
    {
        format(sig, sizeof(sig), "NONE");
    }

    // Selalu simpan koordinat tumbukan terakhir untuk validasi jarak & anchor ATM/SPBU
    gTargetState[playerid][ptHitX] = hitX;
    gTargetState[playerid][ptHitY] = hitY;
    gTargetState[playerid][ptHitZ] = hitZ;

    if (!strcmp(sig, gTargetState[playerid][ptLastSig], false))
    {
        return 1;
    }
    format(gTargetState[playerid][ptLastSig], 64, "%s", sig);

    gTargetState[playerid][ptOptCount] = 0;
    if (bestPid == INVALID_PLAYER_ID && bestVid == INVALID_VEHICLE_ID && zoneCode == 0 && modelSlot < 0 && bestType != TARGET_TYPE_CUSTOM_RULE)
    {
        gTargetState[playerid][ptEntityId] = -1;
        gTargetState[playerid][ptSubPart] = 0;
        gTargetState[playerid][ptEntityType] = TARGET_TYPE_NONE;
        CEF_EmitEvent(playerid, BROWSER_ID_OXTARGET, "target:leftTarget");
        return 1;
    }

    new title[80], escTitle[96], optsJson[2688], json[2944];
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
            OxTarget_AddOption(playerid, optsJson, sizeof(optsJson), "ems_dlog", "Periksa Luka Medis", "docs", bestPid, 5.0);
            OxTarget_AddOption(playerid, optsJson, sizeof(optsJson), "ems_tandu", "Tandu Pasien", "carry", bestPid, 4.5);
        }
        else if (Admin_GetLevel(playerid) >= 1)
        {
            OxTarget_AddOption(playerid, optsJson, sizeof(optsJson), "ems_dlog", "Periksa Luka Medis (Admin)", "docs", bestPid, 6.0);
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
        if (canSellVehToPlayer)
        {
            OxTarget_AddOption(playerid, optsJson, sizeof(optsJson), "veh_sell_hint", "Tawarkan Jual Kendaraan", "car", bestPid, 5.5);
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
        if (isDelivVan)
        {
            OxTarget_AddOption(playerid, optsJson, sizeof(optsJson), "deliv_carry_box",
                gJobPlayer[playerid][jpDelivCarrying] ? "Taruh Kardus ke Van" : "Angkat Kardus Paket",
                "bag", bestVid, 6.0);
        }
        if (canModshopVeh)
        {
            OxTarget_AddOption(playerid, optsJson, sizeof(optsJson), "veh_modshop", "Modifikasi Kendaraan (Modshop)", "wrench", bestVid, 6.5);
        }
        if (canImpoundVeh)
        {
            OxTarget_AddOption(playerid, optsJson, sizeof(optsJson), "veh_impound", "Sita ke Impound SAPD ($1.500)", "badge", bestVid, 6.0);
        }
        if (isCarStealTarget)
        {
            OxTarget_AddOption(playerid, optsJson, sizeof(optsJson), "veh_cs_lockpick", "Bobol Kunci Kendaraan (Car Steal)", "lock", bestVid, 5.5);
        }
    }
    else if (bestType == TARGET_TYPE_CUSTOM_RULE && bestId >= 0)
    {
        new rAction[24], rLabel[64], rIcon[24], Float:rDist = 3.5, rParam = 0;
        if (!OxTargetMgr_GetCustomRuleForEmit(bestId, title, sizeof(title), rAction, sizeof(rAction), rLabel, sizeof(rLabel), rIcon, sizeof(rIcon), rDist, rParam))
        {
            gTargetState[playerid][ptEntityId] = -1;
            gTargetState[playerid][ptSubPart] = 0;
            gTargetState[playerid][ptEntityType] = TARGET_TYPE_NONE;
            CEF_EmitEvent(playerid, BROWSER_ID_OXTARGET, "target:leftTarget");
            return 1;
        }
        gTargetState[playerid][ptEntityId] = bestId;
        gTargetState[playerid][ptSubPart] = rParam;
        gTargetState[playerid][ptEntityType] = TARGET_TYPE_CUSTOM_RULE;
        OxTarget_AddOption(playerid, optsJson, sizeof(optsJson), rAction, rLabel, rIcon, rParam, rDist);
    }
    else if (modelSlot >= 0 && modelSlot < gOxModelCount && gOxModels[modelSlot][omUsed])
    {
        gTargetState[playerid][ptEntityId] = modelSlot;
        gTargetState[playerid][ptSubPart] = bestSubPart;
        gTargetState[playerid][ptEntityType] = TARGET_TYPE_MODEL;
        format(title, sizeof(title), "%s", gOxModels[modelSlot][omTitle]);

        new Float:mDist = gOxModels[modelSlot][omMaxDist];
        new mAct0[24], mLbl0[64], mIco0[24], mParam = bestSubPart;
        format(mAct0, sizeof(mAct0), "%s", gOxModels[modelSlot][omOptAction0]);
        format(mLbl0, sizeof(mLbl0), "%s", gOxModels[modelSlot][omOptLabel0]);
        format(mIco0, sizeof(mIco0), "%s", gOxModels[modelSlot][omOptIcon0]);
        OxTargetMgr_ApplyModelOverride(gOxModels[modelSlot][omModelId], gOxModels[modelSlot][omKind],
            title, sizeof(title), mDist, mAct0, sizeof(mAct0), mLbl0, sizeof(mLbl0), mIco0, sizeof(mIco0), mParam);

        new optN = gOxModels[modelSlot][omOptCount];
        if (optN >= 1)
            OxTarget_AddOption(playerid, optsJson, sizeof(optsJson),
                mAct0, mLbl0, mIco0, mParam, mDist);
        if (optN >= 2)
            OxTarget_AddOption(playerid, optsJson, sizeof(optsJson),
                gOxModels[modelSlot][omOptAction1], gOxModels[modelSlot][omOptLabel1], gOxModels[modelSlot][omOptIcon1],
                bestSubPart, mDist);
        if (optN >= 3)
            OxTarget_AddOption(playerid, optsJson, sizeof(optsJson),
                gOxModels[modelSlot][omOptAction2], gOxModels[modelSlot][omOptLabel2], gOxModels[modelSlot][omOptIcon2],
                bestSubPart, mDist);
    }
    else
    {
        gTargetState[playerid][ptEntityId] = zoneCode;
        gTargetState[playerid][ptSubPart] = bestSubPart;
        gTargetState[playerid][ptEntityType] = TARGET_TYPE_ZONE;
        switch (zoneCode)
        {
            case 1: { format(title, sizeof(title), "KANTOR BANK EVOSTATE"); OxTarget_AddOption(playerid, optsJson, sizeof(optsJson), "open_bank", "Buka Teller Kantor Bank", "bank", 0, 5.0); }
            case 2: { format(title, sizeof(title), "LOKET PAYDAY BALAI KOTA"); OxTarget_AddOption(playerid, optsJson, sizeof(optsJson), "open_payday", "Buka Loket Klaim Payday", "cash", 0, 5.0); }
            case 3:
            {
                if (bestSubPart >= 0 && bestSubPart < ECON_MAX_ATMS && gAtms[bestSubPart][atmUsed] && gAtms[bestSubPart][atmLabel][0] != '\0')
                    format(title, sizeof(title), "MESIN ATM · %s", gAtms[bestSubPart][atmLabel]);
                else
                    format(title, sizeof(title), "MESIN ATM");
                OxTarget_AddOption(playerid, optsJson, sizeof(optsJson), "open_atm", "Akses Mesin ATM (Tarik)", "bank", 0, 4.2);
            }
            case 4: { format(title, sizeof(title), "SHOWROOM KENDARAAN"); OxTarget_AddOption(playerid, optsJson, sizeof(optsJson), "open_showroom", "Buka Showroom", "car", 0, 5.5); }
            case 5: { format(title, sizeof(title), "GARASI UMUM"); OxTarget_AddOption(playerid, optsJson, sizeof(optsJson), "open_garage", "Buka Garasi Umum", "car", 0, 6.5); }
            case 6: { format(title, sizeof(title), "TOKO / WARUNG"); OxTarget_AddOption(playerid, optsJson, sizeof(optsJson), "open_shop", "Open Shop", "shop", 0, 4.5); }
            case 7: { format(title, sizeof(title), "PANEL DUTY FAKSI"); OxTarget_AddOption(playerid, optsJson, sizeof(optsJson), "open_faction", "Buka Panel Duty", "badge", 0, 5.0); }
            case 8: { format(title, sizeof(title), "DISNAKER EVOSTATE"); OxTarget_AddOption(playerid, optsJson, sizeof(optsJson), "open_disnaker", "Buka Panel Disnaker & KTP", "docs", 0, 5.0); }
            case 9: { format(title, sizeof(title), "BATU TAMBANG"); OxTarget_AddOption(playerid, optsJson, sizeof(optsJson), "miner_mine", "Gali Batu Tambang", "wrench", 0, 3.8); }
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
                OxTarget_AddOption(playerid, optsJson, sizeof(optsJson), "open_loker_pub", "Open Stash", "trunk", 0, 4.0);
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
            case 32: // Pintu Eksterior Properti (Rumah & Rusun — aturan akses ketat sesuai status sewa/kunci)
            {
                new pType, pIdx, bool:pOwned, bool:pAuth, bool:pLocked;
                Prop_DecodeTargetSub(bestSubPart, pType, pIdx);
                Prop_GetTargetAccessState(playerid, pType, pIdx, pOwned, pAuth, pLocked);
                Prop_GetDisplayTitle(pType, pIdx, title, sizeof(title));
                if (!pOwned)
                {
                    OxTarget_AddOption(playerid, optsJson, sizeof(optsJson), "prop_info", "Info Properti", "docs", bestSubPart, 3.8);
                }
                else if (pAuth)
                {
                    OxTarget_AddOption(playerid, optsJson, sizeof(optsJson), "prop_info", "Info & Kelola Properti", "docs", bestSubPart, 3.8);
                    OxTarget_AddOption(playerid, optsJson, sizeof(optsJson), "prop_enter", "Masuk Properti", "door", bestSubPart, 3.8);
                    OxTarget_AddOption(playerid, optsJson, sizeof(optsJson), "prop_lock", "Kunci / Buka Kunci", "lock", bestSubPart, 3.8);
                }
                else if (!pLocked)
                {
                    OxTarget_AddOption(playerid, optsJson, sizeof(optsJson), "prop_info", "Info Properti", "docs", bestSubPart, 3.8);
                    OxTarget_AddOption(playerid, optsJson, sizeof(optsJson), "prop_enter", "Masuk Properti", "door", bestSubPart, 3.8);
                }
                else
                {
                    OxTarget_AddOption(playerid, optsJson, sizeof(optsJson), "prop_info", "Info Properti", "docs", bestSubPart, 3.8);
                }
            }
            case 33: // Pintu Keluar Interior Properti (Rumah & Rusun)
            {
                new pType, pIdx, bool:pOwned, bool:pAuth, bool:pLocked;
                Prop_DecodeTargetSub(bestSubPart, pType, pIdx);
                Prop_GetTargetAccessState(playerid, pType, pIdx, pOwned, pAuth, pLocked);
                Prop_GetDisplayTitle(pType, pIdx, title, sizeof(title));
                OxTarget_AddOption(playerid, optsJson, sizeof(optsJson), "prop_exit", "Keluar Properti", "door", bestSubPart, 3.8);
                OxTarget_AddOption(playerid, optsJson, sizeof(optsJson), "prop_info", pAuth ? "Info & Kelola Properti" : "Info Properti", "docs", bestSubPart, 3.8);
                if (pOwned && pAuth)
                {
                    OxTarget_AddOption(playerid, optsJson, sizeof(optsJson), "prop_lock", "Kunci / Buka Kunci", "lock", bestSubPart, 3.8);
                }
            }
            case 34: // Lemari Brankas Interior Properti (Rumah & Rusun — bidik langsung lemari bawaan)
            {
                new pType, pIdx, bool:pOwned, bool:pAuth, bool:pLocked, baseTitle[64];
                Prop_DecodeTargetSub(bestSubPart, pType, pIdx);
                Prop_GetTargetAccessState(playerid, pType, pIdx, pOwned, pAuth, pLocked);
                Prop_GetDisplayTitle(pType, pIdx, baseTitle, sizeof(baseTitle));
                format(title, sizeof(title), "LEMARI BRANKAS · %s", baseTitle);
                OxTarget_AddOption(playerid, optsJson, sizeof(optsJson), "prop_vault", "Buka Brankas Penyimpanan", "bag", bestSubPart, 4.4);
                OxTarget_AddOption(playerid, optsJson, sizeof(optsJson), "prop_info", pAuth ? "Info & Kelola Properti" : "Info Properti", "docs", bestSubPart, 4.4);
            }
            case 35: // Garasi Pribadi
            {
                new pType, pIdx, bool:pOwned, bool:pAuth, bool:pLocked;
                Prop_DecodeTargetSub(bestSubPart, pType, pIdx);
                Prop_GetTargetAccessState(playerid, pType, pIdx, pOwned, pAuth, pLocked);
                Prop_GetDisplayTitle(pType, pIdx, title, sizeof(title));
                if (!pOwned)
                {
                    OxTarget_AddOption(playerid, optsJson, sizeof(optsJson), "prop_info", "Info & Beli Garasi", "docs", bestSubPart, 5.0);
                }
                else if (pAuth)
                {
                    OxTarget_AddOption(playerid, optsJson, sizeof(optsJson), "prop_garage_open", "Buka Garasi Pribadi", "car", bestSubPart, 5.0);
                    OxTarget_AddOption(playerid, optsJson, sizeof(optsJson), "prop_info", "Info & Kelola Garasi", "docs", bestSubPart, 5.0);
                    OxTarget_AddOption(playerid, optsJson, sizeof(optsJson), "prop_lock", "Kunci / Buka Kunci", "lock", bestSubPart, 5.0);
                }
                else if (!pLocked)
                {
                    OxTarget_AddOption(playerid, optsJson, sizeof(optsJson), "prop_garage_open", "Buka Garasi Pribadi", "car", bestSubPart, 5.0);
                    OxTarget_AddOption(playerid, optsJson, sizeof(optsJson), "prop_info", "Info Garasi Pribadi", "docs", bestSubPart, 5.0);
                }
                else
                {
                    OxTarget_AddOption(playerid, optsJson, sizeof(optsJson), "prop_info", "Info Garasi Pribadi", "docs", bestSubPart, 5.0);
                }
            }
            case 37: // Loket Impound SAPD (NPC skin 280)
            {
                format(title, sizeof(title), "LOKET IMPOUND SAPD");
                OxTarget_AddOption(playerid, optsJson, sizeof(optsJson), "impound_open", "Tebus Kendaraan Sitaan", "car", 0, 5.0);
            }
            case 38: // Meja Kerja Crafting (3 lokasi fisik: Bengkel Legal vs Rakitan Ilegal)
            {
                if (bestSubPart >= 0 && bestSubPart < CRAFT_MAX_BENCHES)
                {
                    format(title, sizeof(title), "%s", gCraftBenches[bestSubPart][cbName]);
                    if (gCraftBenches[bestSubPart][cbType] == CRAFT_BENCH_MECHANIC)
                        OxTarget_AddOption(playerid, optsJson, sizeof(optsJson), "craft_open", "Buka Meja Kerja Bengkel", "wrench", bestSubPart, 4.2);
                    else
                        OxTarget_AddOption(playerid, optsJson, sizeof(optsJson), "craft_open", "Buka Meja Rakitan Ilegal", "wrench", bestSubPart, 4.2);
                }
                else
                {
                    format(title, sizeof(title), "MEJA CRAFTING");
                    OxTarget_AddOption(playerid, optsJson, sizeof(optsJson), "craft_open", "Buka Meja Crafting", "wrench", bestSubPart, 4.2);
                }
            }
            case 39: // Broker Pasar Gelap Car Steal (NPC skin 115)
            {
                format(title, sizeof(title), "BROKER CAR STEAL");
                OxTarget_AddOption(playerid, optsJson, sizeof(optsJson), "carsteal_start", "Ambil Kontrak Car Steal", "car", 0, 5.0);
                OxTarget_AddOption(playerid, optsJson, sizeof(optsJson), "carsteal_info", "Cek Status Kontrak", "docs", 0, 5.0);
                OxTarget_AddOption(playerid, optsJson, sizeof(optsJson), "carsteal_tool", "Beli Kunci T ($1.000)", "lock", 0, 5.0);
            }
            case 40: // Pintu Masuk Markas Gang
            {
                new s = Family_FindSlotById(bestSubPart);
                if (s != -1) format(title, sizeof(title), "MARKAS %s [%s]", gFamilies[s][fmName], gFamilies[s][fmTag]);
                else format(title, sizeof(title), "MARKAS GANG");
                OxTarget_AddOption(playerid, optsJson, sizeof(optsJson), "fam_door", "Masuk Markas Gang", "door", bestSubPart, 4.5);
                OxTarget_AddOption(playerid, optsJson, sizeof(optsJson), "fam_panel", "Panel Gang / Families", "badge", bestSubPart, 4.5);
            }
            case 41: // Pintu Keluar Markas Gang
            {
                format(title, sizeof(title), "PINTU KELUAR MARKAS");
                OxTarget_AddOption(playerid, optsJson, sizeof(optsJson), "fam_door", "Keluar Markas Gang", "door", bestSubPart, 4.5);
            }
            case 42: // Brankas Markas Gang
            {
                format(title, sizeof(title), "BRANKAS MARKAS GANG");
                OxTarget_AddOption(playerid, optsJson, sizeof(optsJson), "fam_vault", "Buka Brankas Gang", "lock", bestSubPart, 4.5);
                OxTarget_AddOption(playerid, optsJson, sizeof(optsJson), "fam_panel", "Kelola Kas & RedMoney", "cash", bestSubPart, 4.5);
            }
            case 43: // Garasi Gang
            {
                format(title, sizeof(title), "GARASI MARKAS GANG");
                OxTarget_AddOption(playerid, optsJson, sizeof(optsJson), "fam_garage", "Buka Garasi Gang", "car", bestSubPart, 5.5);
            }
            case 44: // Pencucian Uang Kotor (RedMoney)
            {
                format(title, sizeof(title), "TEMPAT CUCI UANG KOTOR");
                OxTarget_AddOption(playerid, optsJson, sizeof(optsJson), "fam_wash", "Cuci Semua RedMoney (Rate 85%)", "cash", 0, 4.5);
            }
            case 45: // Tungku Insinerator Pemusnahan Barang Bukti SAPD
            {
                format(title, sizeof(title), "TUNGKU PEMUSNAHAN BUKTI SAPD");
                OxTarget_AddOption(playerid, optsJson, sizeof(optsJson), "sapd_melt", "Musnahkan Barang Bukti (/melt)", "badge", 0, 6.0);
            }
            case OXZONE_FARMER_WEED: // Tanaman Ladang (58)
            {
                format(title, sizeof(title), "TANAMAN LADANG");
                OxTarget_AddOption(playerid, optsJson, sizeof(optsJson), "farm_harvest", "Panen Tanaman Ladang (+2)", "wrench", bestSubPart, 4.2);
            }
            case OXZONE_FARMER_LUMBUNG: // Lumbung Tani Flint (59)
            {
                format(title, sizeof(title), "LUMBUNG TANI FLINT");
                OxTarget_AddOption(playerid, optsJson, sizeof(optsJson), "lumbung_deposit", "Setor 2x Hasil Panen (+$240)", "cash", 0, 4.8);
                OxTarget_AddOption(playerid, optsJson, sizeof(optsJson), "lumbung_withdraw", "Ambil 2x Stok Panen Lumbung", "bag", 0, 4.8);
                OxTarget_AddOption(playerid, optsJson, sizeof(optsJson), "farm_plant", "Tanam Bibit di Ladang", "wrench", 0, 4.8);
            }
        }
        // Terapkan override label/radius/ikon/aksi dari cache DB (builtin:zone:<zoneCode>) jika ada
        if (zoneCode > 0 && gTargetState[playerid][ptOptCount] > 0)
        {
            new Float:zDist = gTargetOpts[playerid][0][oxOptMaxDist];
            new bool:zHasLbl = false, bool:zHasIco = false, bool:zHasAct = false;
            new zLbl[64], zIco[24], zAct[24], zParam = gTargetOpts[playerid][0][oxOptTargetId];
            if (OxTargetMgr_ApplyZoneOverride(zoneCode, title, sizeof(title), zDist,
                zHasLbl, zLbl, sizeof(zLbl), zHasIco, zIco, sizeof(zIco), zHasAct, zAct, sizeof(zAct), zParam))
            {
                if (zHasLbl) format(title, sizeof(title), "%s", zLbl);
                gTargetOpts[playerid][0][oxOptMaxDist] = zDist;
                if (zHasAct && zAct[0] != '\0')
                {
                    format(gTargetOpts[playerid][0][oxOptAction], 24, "%s", zAct);
                    gTargetOpts[playerid][0][oxOptTargetId] = zParam;
                }
                if (zHasLbl) format(gTargetOpts[playerid][0][oxOptLabel], 65, "%s", zLbl);
                if (zHasIco) format(gTargetOpts[playerid][0][oxOptIcon], 25, "%s", zIco);
            }
        }
    }

    // Opsi tambahan khusus vehicle_model dari cache DB (tidak menghapus aksi kendaraan bawaan)
    if (bestVid != INVALID_VEHICLE_ID)
    {
        new vmAct[24], vmLbl[64], vmIco[24], Float:vmDist = 4.8, vmParam = 0;
        if (OxTargetMgr_GetVehModelRule(GetVehicleModel(bestVid), vmAct, sizeof(vmAct), vmLbl, sizeof(vmLbl), vmIco, sizeof(vmIco), vmDist, vmParam))
        {
            OxTarget_AddVehicleRule(playerid, optsJson, sizeof(optsJson), vmAct, vmLbl, vmIco, bestVid, vmDist);
        }
    }

    gTargetState[playerid][ptRuleVersion] = gOxTargetRuleVersion;
    gTargetState[playerid][ptRuleWorld] = GetPlayerVirtualWorld(playerid);
    gTargetState[playerid][ptRuleInterior] = GetPlayerInterior(playerid);
    OxTarget_SerializeOptions(playerid, optsJson, sizeof(optsJson));
    Lifestyle_EscapeJson(title, escTitle, sizeof(escTitle));
    format(json, sizeof(json), "{\"title\":\"%s\",\"options\":[%s]}", escTitle, optsJson);
    CEF_EmitEvent(playerid, BROWSER_ID_OXTARGET, "target:setTarget", CEF_STR(json));
    return 1;
}

// Evaluasi target aktif: 100% murni Native 3D Collision Raycast untuk semua entitas fisik
// (ATM, SPBU, Kendaraan, Pemain, NPC Paycheck/Rental/Asuransi/Dokter, Batu, Pohon, Brankas,
// Kanabis, Uranium, Keypad) + fallback ketat HANYA untuk Zona Ring Marker & Pintu Interior non-fisik.
static stock OxTarget_EvaluateTarget(playerid)
{
    if (!IsPlayerConnected(playerid) || !gTargetState[playerid][ptActive] || !gPlayer[playerid][pOxTargetOpen]) return 0;
    if (gTargetState[playerid][ptFocused]) return 0;

    new pInt = GetPlayerInterior(playerid);
    new pVw = GetPlayerVirtualWorld(playerid);
    new fid = gPlayer[playerid][pFactionId];

    new E_OXTARGET_TYPE:bestType = TARGET_TYPE_NONE;
    new bestId = -1;
    new bestSubPart = 0;
    new Float:hitX = 0.0, Float:hitY = 0.0, Float:hitZ = 0.0;

    // 1. Pencocokan entitas fisik murni dari hasil CWorld::ProcessLineOfSight (client.dll).
    //    Tidak ada lagi tebakan radius/bounding-box jika sinar tidak menyentuh mesh fisik.
    new bool:hasPhysicalHit = (gNativeRay[playerid][nrReceivedThisHold] && gNativeRay[playerid][nrKind] != OXRAY_NONE);
    if (hasPhysicalHit)
    {
        if (OxTarget_MatchNativeHit(playerid, pInt, pVw, bestType, bestId, bestSubPart, hitX, hitY, hitZ))
        {
            return OxTarget_EmitTargetResult(playerid, bestType, bestId, bestSubPart, hitX, hitY, hitZ);
        }
    }

    // 2. Fallback ketat HANYA untuk Zona Ring Marker & Pintu Interior non-fisik (tanpa objek 3D).
    //    Jika raycast mengenai tembok/benda tak terdaftar di depan zona, aktifkan occlusion check
    //    agar zona non-fisik tetap tidak bisa ditembus menembus tembok.
    new bool:useOcclusion = false;
    new Float:camHitDist = 14.0;
    if (hasPhysicalHit)
    {
        new Float:cx, Float:cy, Float:cz;
        GetPlayerCameraPos(playerid, cx, cy, cz);
        camHitDist = OxTarget_Dist3D(cx, cy, cz,
            gNativeRay[playerid][nrHitX], gNativeRay[playerid][nrHitY], gNativeRay[playerid][nrHitZ]);
        useOcclusion = (camHitDist > 0.25);
    }

    if (OxTarget_ScanFallbackZones(playerid, pInt, pVw, fid, useOcclusion, camHitDist,
        bestType, bestId, bestSubPart, hitX, hitY, hitZ))
    {
        return OxTarget_EmitTargetResult(playerid, bestType, bestId, bestSubPart, hitX, hitY, hitZ);
    }

    return OxTarget_EmitTargetResult(playerid, TARGET_TYPE_NONE, -1, 0);
}

public OnOxTargetRaycastHit(playerid, browserid, const payload[])
{
    if (browserid != BROWSER_ID_OXTARGET) return 1;
    if (playerid < 0 || playerid >= MAX_PLAYERS || !IsPlayerConnected(playerid) || !gPlayer[playerid][pLoggedIn])
    {
        return 1;
    }
    if (payload[0] == '\0' || !gPlayer[playerid][pOxTargetOpen] || gTargetState[playerid][ptFocused])
    {
        return 1;
    }

    new entityType[16], modelId;
    new Float:hx, Float:hy, Float:hz, Float:distance, Float:ex, Float:ey, Float:ez;
    if (sscanf(payload, "p<|>s[16]ifffffff", entityType, modelId, hx, hy, hz, distance, ex, ey, ez))
    {
        return 1;
    }

    new E_OXNATIVE_HIT_KIND:kind = OXRAY_NONE;
    if (!strcmp(entityType, "building", true)) kind = OXRAY_BUILDING;
    else if (!strcmp(entityType, "object", true)) kind = OXRAY_OBJECT;
    else if (!strcmp(entityType, "vehicle", true)) kind = OXRAY_VEHICLE;
    else if (!strcmp(entityType, "ped", true)) kind = OXRAY_PED;

    else if (strcmp(entityType, "none", true)) return 1;

    if (!OxTarget_IsFinite(hx) || !OxTarget_IsFinite(hy) || !OxTarget_IsFinite(hz)
        || !OxTarget_IsFinite(ex) || !OxTarget_IsFinite(ey) || !OxTarget_IsFinite(ez)
        || !OxTarget_IsFinite(distance) || distance < 0.0 || distance > 32.0) return 1;
    if (kind == OXRAY_VEHICLE && (modelId < 400 || modelId > 611)) return 1;
    if (kind == OXRAY_PED && (modelId < 0 || modelId > 311)) return 1;
    if ((kind == OXRAY_OBJECT || kind == OXRAY_BUILDING) && (modelId < 1 || modelId > 25000)) return 1;
    if (kind != OXRAY_NONE)
    {
        new Float:px, Float:py, Float:pz;
        GetPlayerPos(playerid, px, py, pz);
        if (OxTarget_Dist3D(px, py, pz, hx, hy, hz) > 32.0) return 1;
    }

    gNativeRay[playerid][nrHasClient] = true;
    gNativeRay[playerid][nrLastTick] = GetTickCount();
    gNativeRay[playerid][nrKind] = kind;
    gNativeRay[playerid][nrModelId] = (kind == OXRAY_NONE) ? 0 : modelId;
    gNativeRay[playerid][nrHitX] = hx;
    gNativeRay[playerid][nrHitY] = hy;
    gNativeRay[playerid][nrHitZ] = hz;
    gNativeRay[playerid][nrDist] = (distance < 0.0) ? 0.0 : distance;
    gNativeRay[playerid][nrEntX] = ex;
    gNativeRay[playerid][nrEntY] = ey;
    gNativeRay[playerid][nrEntZ] = ez;

    if (!gTargetState[playerid][ptActive])
    {
        return 1; // Simpan sebagai cache segar (<250ms) untuk frame pertama saat KEY_WALK tiba
    }

    gNativeRay[playerid][nrReceivedThisHold] = true;
    OxTarget_EvaluateTarget(playerid);
    return 1;
}

static stock bool:OxTarget_IsBlocked(playerid)
{
    return (GetPlayerState(playerid) != PLAYER_STATE_ONFOOT || _:GetPlayerWeapon(playerid) != 0
        || !gPlayer[playerid][pSpawned] || gFactionPlayer[playerid][fpCuffed] || AdminNoClip_IsActive(playerid)
        || GetPlayerDialogID(playerid) != INVALID_DIALOG_ID
        || CEF_IsChatInputOpen(playerid) || gPlayer[playerid][pPauseMenuOpen] || gPlayer[playerid][pRadioOpen]
        || gPlayer[playerid][pMinigameOpen] || gPlayer[playerid][pHudSettingsOpen] || gPlayer[playerid][pCreditsOpen]
        || gPlayer[playerid][pChatUiFocused] || gPlayer[playerid][pInvOpen] || gPlayer[playerid][pBankOpen]
        || gPlayer[playerid][pShopOpen] || gPlayer[playerid][pFactionUiOpen] || gPlayer[playerid][pPhoneOpen]
        || gPlayer[playerid][pRadialOpen] || gPlayer[playerid][pGarageUiOpen] || gPlayer[playerid][pDocsOpen]
        || gPlayer[playerid][pBillingOpen] || gPlayer[playerid][pPaydayUiOpen] || gPlayer[playerid][pAdminPanelOpen]
        || gPlayer[playerid][pVehicleUiOpen] || gPlayer[playerid][pJobUiOpen] || gPlayer[playerid][pWardrobeOpen]
        || gPlayer[playerid][pVehCtrlOpen] || gPlayer[playerid][pTicketOpen] || gPlayer[playerid][pPropertyOpen]
        || gPlayer[playerid][pModshopOpen] || gPlayer[playerid][pCraftingOpen]);
}

public OnOxTargetScanTick(playerid)
{
    if (!IsPlayerConnected(playerid) || !gTargetState[playerid][ptActive] || !gPlayer[playerid][pLoggedIn]
        || gPlayer[playerid][pKnockedDown] || OxTarget_IsBlocked(playerid))
    {
        OxTarget_ForceClose(playerid);
        return 1;
    }
    OxTarget_UpdateHeadIds(playerid);
    OxTarget_EvaluateTarget(playerid);
    return 1;
}

stock bool:OxTarget_OnKeyStateChange(playerid, KEY:newkeys, KEY:oldkeys, bool:custom = false)
{
    if (!gPlayer[playerid][pLoggedIn] || !gPlayer[playerid][pOxTargetOpen] || gPlayer[playerid][pKnockedDown]) return false;
    if (OxTarget_IsBlocked(playerid))
    {
        if (gTargetState[playerid][ptActive]) OxTarget_ForceClose(playerid);
        return false;
    }

    // 1. Klik Kanan (KEY_AIM) saat Otot Mata aktif & ada opsi -> Fokus kursor CEF
    // Catatan: Menurunkan warga gendong kini memakai tombol X (0x58 -> OxTarget_DropCarryHotkey), bukan F/ENTER.
    if (gTargetState[playerid][ptActive] && !gTargetState[playerid][ptFocused] && gTargetState[playerid][ptOptCount] > 0)
    {
        // Only a fresh RMB while activation is still held may focus the menu.
        if (!custom && (newkeys & KEY_AIM) && !(oldkeys & KEY_AIM)
            && (gEvoKeys[playerid][EK_TARGET] != 18 || (newkeys & KEY_WALK)))
        {
            gTargetState[playerid][ptFocused] = true;
            gPlayer[playerid][pOxTargetFocused] = true;
            ClearAnimations(playerid, SYNC_ALL);
            CEF_FocusBrowser(playerid, BROWSER_ID_OXTARGET, true);
            CEF_EmitEvent(playerid, BROWSER_ID_OXTARGET, "target:focus", CEF_INT(1));
            CefBridge_SyncEscapeCapture(playerid);
            return true;
        }
    }

    if (!custom && gEvoKeys[playerid][EK_TARGET] != 18) return false;
    // 2. ALT (KEY_WALK) ditekan -> Aktifkan Otot Mata + sinyal Native Raycast ke client.dll
    //    (TIDAK pernah mengunci kontrol / fokus kursor saat baru menekan ALT)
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
            gPlayer[playerid][pOxTargetFocused] = false;
            gTargetState[playerid][ptLastSig][0] = '\0';
            gTargetState[playerid][ptOptCount] = 0;

            new nowTick = GetTickCount();
            new bool:freshNativeHit = (gNativeRay[playerid][nrHasClient]
                && gNativeRay[playerid][nrLastTick] != 0
                && (nowTick - gNativeRay[playerid][nrLastTick]) >= 0
                && (nowTick - gNativeRay[playerid][nrLastTick]) <= 250
                && gNativeRay[playerid][nrKind] != OXRAY_NONE);
            if (freshNativeHit)
            {
                gNativeRay[playerid][nrReceivedThisHold] = true;
            }
            else
            {
                gNativeRay[playerid][nrReceivedThisHold] = false;
                gNativeRay[playerid][nrKind] = OXRAY_NONE;
                gNativeRay[playerid][nrModelId] = 0;
            }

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
            OxTarget_EvaluateTarget(playerid);
        }
        return false;
    }

    // 3. ALT (KEY_WALK) dilepas -> Tutup Otot Mata tanpa cooldown reopen (kecuali sedang fokus kursor)
    if (!(newkeys & KEY_WALK) && (oldkeys & KEY_WALK))
    {
        if (gTargetState[playerid][ptActive] && !gTargetState[playerid][ptFocused])
        {
            OxTarget_CloseInternal(playerid, false);
        }
        return false;
    }

    return false;
}

forward Evo_TargetKey(playerid, bool:down);
public Evo_TargetKey(playerid, bool:down)
{
    if (gEvoKeys[playerid][EK_TARGET] != 18)
        OxTarget_OnKeyStateChange(playerid, down ? KEY_WALK : (KEY:0), down ? (KEY:0) : KEY_WALK, true);
    return 1;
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

    if (!gTargetState[playerid][ptActive] || !gTargetState[playerid][ptFocused] || OxTarget_IsBlocked(playerid))
    {
        OxTarget_ForceClose(playerid);
        return 1;
    }
    if (gTargetState[playerid][ptRuleVersion] != gOxTargetRuleVersion)
    {
        OxTarget_ForceClose(playerid);
        Hud_Notify(playerid, "info", "Otot Mata", "Target diperbarui. Buka kembali menu.", 2800);
        return 1;
    }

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

    if (eType == TARGET_TYPE_CUSTOM_RULE || gTargetOpts[playerid][foundIdx][oxOptVehicleRule])
    {
        if (gTargetState[playerid][ptRuleWorld] != GetPlayerVirtualWorld(playerid)
            || gTargetState[playerid][ptRuleInterior] != GetPlayerInterior(playerid))
        {
            OxTarget_ForceClose(playerid);
            return 1;
        }
        if (eType == TARGET_TYPE_CUSTOM_RULE)
        {
            if (!OxTargetMgr_ValidateCustomSelection(playerid, gTargetState[playerid][ptEntityId], action, targetId))
            {
                OxTarget_ForceClose(playerid);
                return 1;
            }
        }
        else
        {
            new currentAction[24], unusedLabel[65], unusedIcon[25], Float:currentRadius, unusedParam;
            new Float:vx, Float:vy, Float:vz;
            if (targetId != gTargetState[playerid][ptEntityId] || !IsValidVehicle(targetId)
                || GetVehicleVirtualWorld(targetId) != GetPlayerVirtualWorld(playerid)
                || GetVehicleInterior(targetId) != GetPlayerInterior(playerid)
                || !OxTargetMgr_GetVehModelRule(GetVehicleModel(targetId), currentAction, sizeof(currentAction),
                    unusedLabel, sizeof(unusedLabel), unusedIcon, sizeof(unusedIcon), currentRadius, unusedParam)
                || strcmp(currentAction, action, true))
            {
                OxTarget_ForceClose(playerid);
                return 1;
            }
            GetVehiclePos(targetId, vx, vy, vz);
            if (!IsPlayerInRangeOfPoint(playerid, currentRadius, vx, vy, vz))
            {
                OxTarget_ForceClose(playerid);
                return 1;
            }
        }
    }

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
        if (!IsPlayerInRangeOfPoint(playerid, maxDist + 1.5, vx, vy, vz))
        {
            OxTarget_ForceClose(playerid);
            Hud_Notify(playerid, "warning", "Otot Mata", "Kendaraan terlalu jauh.", 2800);
            return 1;
        }
    }
    else if (eType == TARGET_TYPE_MODEL || eType == TARGET_TYPE_CUSTOM_RULE)
    {
        if (!IsPlayerInRangeOfPoint(playerid, maxDist + 1.0,
            gTargetState[playerid][ptHitX], gTargetState[playerid][ptHitY], gTargetState[playerid][ptHitZ]))
        {
            OxTarget_ForceClose(playerid);
            Hud_Notify(playerid, "warning", "Otot Mata", "Objek target terlalu jauh.", 2800);
            return 1;
        }
    }

    // Simpan anchor server-side terverifikasi untuk ATM / Pompa SPBU bawaan map atau mapping baru
    new Float:hitAx = gTargetState[playerid][ptHitX];
    new Float:hitAy = gTargetState[playerid][ptHitY];
    new Float:hitAz = gTargetState[playerid][ptHitZ];
    new bool:hasHitAnchor = (hitAx != 0.0 || hitAy != 0.0 || hitAz != 0.0);
    if (hasHitAnchor && !strcmp(action, "open_atm", true))
    {
        if (IsPlayerInRangeOfPoint(playerid, 4.2, hitAx, hitAy, hitAz))
        {
            OxTarget_SetVerifiedAtmAnchor(playerid, hitAx, hitAy, hitAz, GetPlayerInterior(playerid), GetPlayerVirtualWorld(playerid));
        }
    }
    else if (hasHitAnchor && (!strcmp(action, "spbu_refuel", true) || !strcmp(action, "spbu_jerrycan", true)))
    {
        if (IsPlayerInRangeOfPoint(playerid, 7.5, hitAx, hitAy, hitAz))
        {
            OxTarget_SetVerifiedSpbuAnchor(playerid, hitAx, hitAy, hitAz, GetPlayerInterior(playerid), GetPlayerVirtualWorld(playerid));
        }
    }

    // Kasus khusus: prompt input jumlah uang (pertahankan fokus browser oxtarget)
    if (!strcmp(action, "give_cash_prompt", true))
    {
        if (gEconPlayer[playerid][epTxBusy])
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
    if (!strcmp(action, "open_loker_pub", true) || !strcmp(action, "loker_open", true)) { PC_EmulateCommand(playerid, "/loker"); return 1; }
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

    if (Prop_HandleOxTargetAction(playerid, action, targetId))
    {
        return 1;
    }
    // Fase 2B: Modshop, Impound, Car Steal, Jual P2P, & Crafting
    if (!strcmp(action, "veh_modshop", true)) { Modshop_OpenForVehicle(playerid, targetId); return 1; }
    if (!strcmp(action, "veh_impound", true)) { VehAdv_StartImpound(playerid, targetId, 1500, "Pelanggaran parkir / penyitaan SAPD"); return 1; }
    if (!strcmp(action, "veh_cs_lockpick", true)) { CarSteal_StartLockpick(playerid, targetId); return 1; }
    if (!strcmp(action, "veh_sell_hint", true))
    {
        new tName[MAX_PLAYER_NAME + 1], msg[160];
        Player_GetRpName(targetId, tName, sizeof(tName));
        format(msg, sizeof(msg), "Untuk menawarkan kendaraan Anda ke %s [ID %d], ketik: /sellveh %d [harga]", tName, targetId, targetId);
        Hud_Notify(playerid, "info", "Jual Kendaraan P2P", msg, 5500);
        return 1;
    }
    if (!strcmp(action, "impound_open", true)) { VehAdv_OpenImpoundUi(playerid); return 1; }
    if (!strcmp(action, "craft_open", true)) { Craft_OpenUi(playerid, targetId); return 1; }
    if (!strcmp(action, "carsteal_start", true)) { CarSteal_StartContract(playerid); return 1; }
    if (!strcmp(action, "carsteal_info", true)) { CarSteal_ShowInfo(playerid); return 1; }
    if (!strcmp(action, "carsteal_tool", true)) { CarSteal_BuyLockpick(playerid); return 1; }
    // Fase 2C: Multi-Gang Families, RedMoney Wash, Barikade SAPD, Melt, EMS Tandu & Damage Logs
    if (!strcmp(action, "sapd_del_barricade", true)) { FacP2C_RemoveNearestBarricade(playerid, hitAx, hitAy, hitAz, hasHitAnchor); return 1; }
    if (!strcmp(action, "sapd_melt", true)) { FacP2C_StartMeltEvidence(playerid); return 1; }
    if (!strcmp(action, "ems_dlog", true)) { FacP2C_OpenDamageLogs(playerid, targetId); return 1; }
    if (!strcmp(action, "ems_tandu", true)) { FacP2C_ToggleTandu(playerid, targetId); return 1; }
    if (!strcmp(action, "fam_door", true)) { Family_TryEnterOrExit(playerid, targetId); return 1; }
    if (!strcmp(action, "fam_panel", true)) { FactionCef_OpenFamilyTab(playerid); return 1; }
    if (!strcmp(action, "fam_vault", true)) { Family_OpenVaultForPlayer(playerid, targetId); return 1; }
    if (!strcmp(action, "fam_garage", true)) { Family_OpenGarageForPlayer(playerid, targetId); return 1; }
    if (!strcmp(action, "fam_wash", true)) { Family_StartRedMoneyWash(playerid, gPlayer[playerid][pRedMoney]); return 1; }

    // Aksi Otot Mata Pekerjaan Petani (JOB_FARMER = 10)
    if (!strcmp(action, "farm_buy_padi", true))    { Job3C_FarmerBuySeed(playerid, 1); return 1; }
    if (!strcmp(action, "farm_buy_cabe", true))    { Job3C_FarmerBuySeed(playerid, 2); return 1; }
    if (!strcmp(action, "farm_buy_tebu", true))    { Job3C_FarmerBuySeed(playerid, 3); return 1; }
    if (!strcmp(action, "farm_plant", true))       { Job3C_FarmerPlant(playerid, 0); return 1; }
    if (!strcmp(action, "farm_harvest", true))     { Job3C_FarmerHarvest(playerid, targetId); return 1; }
    if (!strcmp(action, "lumbung_deposit", true))  { Job3C_LumbungDeposit(playerid); return 1; }
    if (!strcmp(action, "lumbung_withdraw", true)) { Job3C_LumbungWithdraw(playerid); return 1; }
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
    if (gEconPlayer[playerid][epTxBusy] || gEconPlayer[targetId][epTxBusy])
    {
        Hud_Notify(playerid, "warning", "Berikan Uang", "Transaksi ekonomi sedang berlangsung, coba sesaat lagi.", 3000);
        return 1;
    }

    Econ_GiveCash(playerid, targetId, amount);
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

// Read-only accessor untuk modul oxtarget_manager.inc (tanpa membuka variabel static)
stock OxTarget_GetBuiltinModelCount()
{
    return gOxModelCount;
}

stock bool:OxTarget_GetBuiltinModelInfo(
    slot, &modelId, &E_OXMODEL_KIND:kind, &zoneCode, &Float:maxDist,
    title[], titleLen, action0[], actionLen, label0[], labelLen, icon0[], iconLen)
{
    if (slot < 0 || slot >= gOxModelCount || !gOxModels[slot][omUsed]) return false;
    modelId = gOxModels[slot][omModelId];
    kind = gOxModels[slot][omKind];
    zoneCode = gOxModels[slot][omZoneCode];
    maxDist = gOxModels[slot][omMaxDist];
    format(title, titleLen, "%s", gOxModels[slot][omTitle]);
    format(action0, actionLen, "%s", gOxModels[slot][omOptAction0]);
    format(label0, labelLen, "%s", gOxModels[slot][omOptLabel0]);
    format(icon0, iconLen, "%s", gOxModels[slot][omOptIcon0]);
    return true;
}

stock OxTarget_GetWorldActorCount()
{
    return gOxWorldActorCount;
}

stock STREAMER_TAG_ACTOR:OxTarget_GetWorldActorHandle(slot)
{
    if (slot < 0 || slot >= gOxWorldActorCount) return STREAMER_TAG_ACTOR:INVALID_STREAMER_ID;
    return gOxWorldActors[slot];
}

stock bool:OxTarget_GetLastNativeRay(
    playerid, &bool:hasClient, &ageMs, &E_OXNATIVE_HIT_KIND:kind, &modelId,
    &Float:hx, &Float:hy, &Float:hz, &Float:dist, &Float:ex, &Float:ey, &Float:ez)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS) return false;
    hasClient = gNativeRay[playerid][nrHasClient];
    if (!hasClient || gNativeRay[playerid][nrLastTick] == 0)
    {
        ageMs = 999999;
        kind = OXRAY_NONE;
        modelId = 0;
        return false;
    }
    ageMs = GetTickCount() - gNativeRay[playerid][nrLastTick];
    if (ageMs < 0) ageMs = 999999;
    kind = gNativeRay[playerid][nrKind];
    modelId = gNativeRay[playerid][nrModelId];
    hx = gNativeRay[playerid][nrHitX];
    hy = gNativeRay[playerid][nrHitY];
    hz = gNativeRay[playerid][nrHitZ];
    dist = gNativeRay[playerid][nrDist];
    ex = gNativeRay[playerid][nrEntX];
    ey = gNativeRay[playerid][nrEntY];
    ez = gNativeRay[playerid][nrEntZ];
    return (kind != OXRAY_NONE);
}

stock OxTarget_ForceRefreshPlayer(playerid)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS) return 0;
    gTargetState[playerid][ptLastSig][0] = '\0';
    return 1;
}
