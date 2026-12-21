#if defined _SRC_JOBS_DB_MINIGAMES_INC
    #endinput
#endif
#define _SRC_JOBS_DB_MINIGAMES_INC

// =============================================================================
// PEKERJAAN PETANI BERBASIS DB — EVOSTATE ROLEPLAY
//   - Petani (JOB_FARMER = 10): Toko Bibit Pertanian, Tanam/Panen `weeds` DB
//     (Padi, Cabai, Tebu), & Lumbung Tani Flint (`lumbung` DB) -> Pasar #5.
//
// Standar Anti-Regresi:
//   - 100% open.mp (0 YSI, 0 easyDialog, 0 mysql_query sinkron, 0 %s SQL)
//   - 0 mutasi pCash/pBank langsung, 0 gettime(), 0 SendClientMessage, 0 TextDraw/Dialog
//   - 0 marker kerucut/cincin merah (19605/19606/1317), interaksi via ox_target
// =============================================================================

#define JOB3C_ACT_NONE              0
#define JOB3C_ACT_FARMER_HARVEST    1

#define JOB3C_MODEL_WEED_PADI       804
#define JOB3C_MODEL_WEED_CABE       2253
#define JOB3C_MODEL_WEED_TEBU       806

// -----------------------------------------------------------------------------
// 1. STRUKTUR DATA DB (`weeds` & `lumbung`)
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

static gWeedNodes[JOB3C_MAX_WEEDS][E_WEED_NODE];

// Lumbung Tani global (disinkronkan dengan tabel `lumbung`)
static gLumbungPadi = 20;
static gLumbungCabe = 20;
static gLumbungTebu = 20;

// State per-pemain Petani
static gJob3cAct[MAX_PLAYERS];
static gJob3cNodeIdx[MAX_PLAYERS];
static gJob3cPendSeedType[MAX_PLAYERS];

// Label & Map Icon Dunia Petani (Toko Bibit & Lumbung Tani)
static STREAMER_TAG_3D_TEXT_LABEL:gJob3cLbls[2];
static STREAMER_TAG_MAP_ICON:gJob3cIcons[2];

forward OnJob3CLumbungLoaded();
forward OnJob3CWeedsLoaded();
forward OnJob3CWeedInserted(slot);
forward OnJob3CProgressDone(playerid, seq, actCode);
forward OnJob3CFarmerSeedCharged(charId, playerid, ok, extraArg);
forward OnJob3CFarmerPlantConsumed(charId, playerid, ok, extraArg);
forward OnJob3CLumbungConsumed(charId, playerid, ok, extraArg);
forward OnJob3CSimpleGrantDone(charId, playerid, ok, extraArg);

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
    for (new p = 0; p < MAX_PLAYERS; p++)
    {
        Job3C_ResetPlayer(p);
    }
    for (new i = 0; i < JOB3C_MAX_WEEDS; i++)
    {
        gWeedNodes[i][wnActive] = false;
        gWeedNodes[i][wnObj] = STREAMER_TAG_OBJECT:INVALID_STREAMER_ID;
        gWeedNodes[i][wnLabel] = STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID;
    }
    for (new i = 0; i < 2; i++) gJob3cLbls[i] = STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID;
    for (new i = 0; i < 2; i++) gJob3cIcons[i] = STREAMER_TAG_MAP_ICON:INVALID_STREAMER_ID;

    Job3C_DestroyWorld();

    // Label & Map Icon Markas Petani (Toko Bibit & Lumbung Tani)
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

    gJob3cIcons[0] = CreateDynamicMapIcon(JOB3C_FARMER_SEED_X, JOB3C_FARMER_SEED_Y, JOB3C_FARMER_SEED_Z, 56, 0, 0, 0, -1, 250.0, MAPICON_LOCAL);
    gJob3cIcons[1] = CreateDynamicMapIcon(JOB3C_FARMER_LUMBUNG_X, JOB3C_FARMER_LUMBUNG_Y, JOB3C_FARMER_LUMBUNG_Z, 56, 0, 0, 0, -1, 250.0, MAPICON_LOCAL);

    if (Db_IsConnected())
    {
        mysql_tquery(gDbHandle, "SELECT padi_stock, cabe_stock, tebu_stock FROM lumbung WHERE id=1 LIMIT 1", "OnJob3CLumbungLoaded");
        mysql_tquery(gDbHandle, "SELECT id, crop_type, owner_char_id, growth_sec, pos_x, pos_y, pos_z, interior, virtual_world FROM weeds WHERE active=1 ORDER BY id ASC LIMIT 128", "OnJob3CWeedsLoaded");
    }
    print("[JOBS][PETANI] Sistem Pertanian DB (Toko Bibit, weeds, & Lumbung Tani) diinisialisasi.");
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
    printf("[JOBS][PETANI] Lumbung dimuat (Padi=%d, Cabe=%d, Tebu=%d).", gLumbungPadi, gLumbungCabe, gLumbungTebu);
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
    printf("[JOBS][PETANI] Memuat %d tanaman aktif dari tabel `weeds`.", loaded);
    return 1;
}

public Job3C_DestroyWorld()
{
    for (new i = 0; i < 2; i++)
    {
        if (gJob3cLbls[i] != STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID)
        {
            DestroyDynamic3DTextLabel(gJob3cLbls[i]);
            gJob3cLbls[i] = STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID;
        }
    }
    for (new i = 0; i < 2; i++)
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
    return 1;
}

public Job3C_ResetPlayer(playerid)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS) return 0;
    gJob3cAct[playerid] = JOB3C_ACT_NONE;
    gJob3cNodeIdx[playerid] = -1;
    gJob3cPendSeedType[playerid] = 0;
    return 1;
}

public Job3C_CancelAll(playerid, bool:silent)
{
    #pragma unused silent
    if (playerid < 0 || playerid >= MAX_PLAYERS) return 0;
    gJob3cAct[playerid] = JOB3C_ACT_NONE;
    gJob3cNodeIdx[playerid] = -1;
    return 1;
}

static stock bool:Job3C_CheckBusy(playerid, const title[])
{
    if (gJob3cAct[playerid] != JOB3C_ACT_NONE
        || gJobPlayer[playerid][jpWorkAct] != JOB_ACT_NONE
        || Inv_IsTxBusy(playerid) || ProgressBar_IsActive(playerid) || gPlayer[playerid][pMinigameOpen])
    {
        Hud_Notify(playerid, "warning", title, "Selesaikan aktivitas Anda terlebih dahulu.", 3000);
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
// 4. CALLBACK PROGRESS BAR & GRANT ITEM PETANI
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
        case 4: { JobWorker_AddExp(playerid, 3); Hud_Notify(playerid, "success", "Panen Berhasil", "Terpanen +2x hasil ladang! Setor ke Lumbung Tani atau jual di Pasar (#5).", 4200); }
    }
    return 1;
}

// -----------------------------------------------------------------------------
// 5. TICK 1 DETIK, OX_TARGET & HELP TEXT PETANI
// -----------------------------------------------------------------------------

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
    return false;
}

// -----------------------------------------------------------------------------
// 6. PERINTAH PEMAIN (/tanam) & TELEPORT ADMIN PETANI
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
