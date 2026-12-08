#if defined _SRC_INVENTORY_CRAFTING_SYSTEM_INC
    #endinput
#endif
#define _SRC_INVENTORY_CRAFTING_SYSTEM_INC

// Sistem Crafting Meja Kerja Terpisah Sesuai Lokasi & Kegunaan (Fase 2B — BROWSER_ID_CRAFTING = 1026)
// - Pemisahan ketat tipe meja & resep (server-side anti-bypass):
//   * CRAFT_BENCH_MECHANIC (Bench #0 Bengkel Kota — publik): HANYA peralatan mekanik/otomotif & utilitas legal.
//   * CRAFT_BENCH_ILLEGAL  (Bench #1 Doherty SF & #2 Tierra Robada — rahasia): HANYA armor, amunisi/magasin, & peralatan kriminal.
// - Seluruh 17 resep memakai ID item aktual katalog SQL `003b` + `006` + `007` + `012` + `015` (ID #1..#109).
// - Validasi bahan + berat tas + Progress Bar CEF universal + transaksi multi-bahan 100% atomik pada `gEconDbHandle`.
// - 0 SendClientMessage, 0 %s di mysql_format, 0 mysql_query sinkron, 0 gettime(), 0 marker kerucut merah.

#define CRAFT_BENCH_MECHANIC        1
#define CRAFT_BENCH_ILLEGAL         2

#define CRAFT_MAX_RECIPES           17
#define CRAFT_MAX_ING               4
#define CRAFT_MAX_BENCHES           3
#define CRAFT_WORKBENCH_MODEL       2637

enum E_CRAFT_BENCH
{
    cbType,             // CRAFT_BENCH_MECHANIC | CRAFT_BENCH_ILLEGAL
    cbName[48],
    cbTitle[72],
    cbSub[112],
    Float:cbX,
    Float:cbY,
    Float:cbZ,
    Float:cbRotZ,
    bool:cbSpawnObj,    // false = gunakan objek meja fisik yang sudah ada di mapping.pwn!
    bool:cbPublicMap
};

stock const gCraftBenches[CRAFT_MAX_BENCHES][E_CRAFT_BENCH] =
{
    // Bench 0 (LEGAL — Mekanik): Meja logam model 2637 SUDAH ADA di mapping.pwn L84294 (-55.592, 999.431, 19.621) -> 0 objek tambahan!
    {
        CRAFT_BENCH_MECHANIC,
        "Meja Kerja Bengkel Kota",
        "MEJA KERJA BENGKEL — KHUSUS PERALATAN MEKANIK",
        "Khusus perakitan perkakas otomotif, komponen bengkel, jerigen, & utilitas legal warga.",
        -55.5920,   999.4310, 20.2014,   0.0, false, true
    },
    // Bench 1 & 2 (ILEGAL — Rahasia): Doherty SF & Tierra Robada, meja 2637 menapak lantai (z - 0.98)
    {
        CRAFT_BENCH_ILLEGAL,
        "Meja Rakitan Ilegal SF",
        "MEJA RAKITAN ILEGAL — SAN FIERRO",
        "Khusus perakitan rompi anti peluru, magasin amunisi, kunci T, & perlengkapan pasar gelap.",
        -2140.4128, -244.7229, 36.5156,  90.0, true,  false
    },
    {
        CRAFT_BENCH_ILLEGAL,
        "Meja Rakitan Ilegal TR",
        "MEJA RAKITAN ILEGAL — TIERRA ROBADA",
        "Khusus perakitan rompi anti peluru, magasin amunisi, kunci T, & perlengkapan pasar gelap.",
        -1668.1430, 2486.3270, 87.1720, 180.0, true,  false
    }
};

enum E_CRAFT_RECIPE
{
    crId,
    crBenchType,        // CRAFT_BENCH_MECHANIC | CRAFT_BENCH_ILLEGAL
    crCat[16],          // Mechanic: "mechanic"|"utility"; Illegal: "armor"|"criminal"|"ammo"
    crOutItemId,
    crOutQty,
    crDurationMs,
    crIngCount,
    crIngItem[CRAFT_MAX_ING],
    crIngQty[CRAFT_MAX_ING],
    crDesc[112]
};

static const gCraftRecipes[CRAFT_MAX_RECIPES][E_CRAFT_RECIPE] =
{
    // =========================================================================
    // A. MEJA KERJA BENGKEL (CRAFT_BENCH_MECHANIC — HANYA LEGAL / OTOMOTIF)
    // =========================================================================
    { 10, CRAFT_BENCH_MECHANIC, "mechanic",   8,  1,  6000, 3, { 11, 85, 21,  0 }, {  4,  3,  5, 0 }, "Kotak perkakas perbaikan darurat kendaraan di jalan." },
    { 11, CRAFT_BENCH_MECHANIC, "mechanic",  92,  1,  8000, 3, { 11, 88, 21,  0 }, {  5,  3,  8, 0 }, "Perangkat mekanik presisi untuk servis mesin & bodi bengkel." },
    { 12, CRAFT_BENCH_MECHANIC, "mechanic",  21,  5,  5000, 3, { 11, 86, 84,  0 }, {  2,  2,  2, 0 }, "Rakit 5 unit suku cadang mekanik untuk servis & modifikasi kendaraan." },
    { 13, CRAFT_BENCH_MECHANIC, "mechanic",  26,  1,  4500, 2, { 82, 84,  0,  0 }, {  4,  2,  0, 0 }, "Jerigen bahan bakar kosong siap diisi di pompa SPBU terdekat." },
    { 14, CRAFT_BENCH_MECHANIC, "mechanic",  96,  1,  4500, 3, { 86, 82, 74,  0 }, {  2,  2,  1, 0 }, "Kaleng cat semprot warna otomotif untuk keperluan bengkel." },
    { 15, CRAFT_BENCH_MECHANIC, "utility",  101,  1,  6000, 3, { 82, 85, 86,  0 }, {  3,  4,  2, 0 }, "Walkie-talkie frekuensi komunikasi jarak jauh resmi." },
    { 16, CRAFT_BENCH_MECHANIC, "utility",  103,  1,  5000, 3, { 86, 83, 82,  0 }, {  2,  2,  2, 0 }, "Senter LED taktis bodi alumunium untuk area gelap." },
    { 17, CRAFT_BENCH_MECHANIC, "utility",   68,  1,  5000, 3, { 14, 77, 11,  0 }, {  2,  3,  1, 0 }, "Joran pancing lengkap dengan kail besi." },
    { 18, CRAFT_BENCH_MECHANIC, "utility",  105,  1,  7000, 3, { 78, 20, 77,  0 }, {  6,  4,  4, 0 }, "Tas ransel tambahan berbahan kain kuat dan kulit rusa." },

    // =========================================================================
    // B. MEJA RAKITAN ILEGAL SF / TR (CRAFT_BENCH_ILLEGAL — HANYA ILEGAL/SENJATA/ARMOR)
    // =========================================================================
    {  1, CRAFT_BENCH_ILLEGAL,  "armor",      4,  1,  8000, 3, { 89, 78, 90,  0 }, {  4,  4,  6, 0 }, "Rompi pelindung balistik dari plat besi, kain, dan material rakitan." },
    {  2, CRAFT_BENCH_ILLEGAL,  "armor",    104,  1,  4000, 2, { 78, 77,  0,  0 }, {  2,  2,  0, 0 }, "Masker penutup wajah jahitan gelap untuk menyamarkan identitas." },
    {  3, CRAFT_BENCH_ILLEGAL,  "criminal",  93,  1, 10000, 4, { 85, 82, 84, 90 }, {  4,  4,  3, 5 }, "Kartu sirkuit peretas elektronik untuk membobol brankas." },
    {  4, CRAFT_BENCH_ILLEGAL,  "criminal",  94,  1,  6000, 3, { 11, 88, 90,  0 }, {  3,  2,  3, 0 }, "Kunci T baja khusus pembobol pintu & kendaraan Car Steal." },
    {  5, CRAFT_BENCH_ILLEGAL,  "criminal",  95,  1,  7000, 3, { 11, 88, 84,  0 }, {  4,  3,  2, 0 }, "Linggis besi berlapis karet pegangan anti-selip." },
    {  6, CRAFT_BENCH_ILLEGAL,  "ammo",      97,  1,  7000, 3, { 90, 85, 88,  0 }, {  8,  4,  2, 0 }, "Magasin amunisi pistol kaliber standar." },
    {  7, CRAFT_BENCH_ILLEGAL,  "ammo",      98,  1,  9000, 3, { 90, 85, 88,  0 }, { 12,  6,  4, 0 }, "Kotak amunisi peluru shotgun." },
    {  8, CRAFT_BENCH_ILLEGAL,  "ammo",      99,  1, 11000, 3, { 90, 85, 88,  0 }, { 16,  8,  5, 0 }, "Magasin amunisi senapan serbu." }
};

enum E_CRAFT_PLAYER
{
    cpSeq,
    cpBenchIdx,
    bool:cpCrafting,
    cpActiveRecipeIdx
};

static gCraftPlayer[MAX_PLAYERS][E_CRAFT_PLAYER];
static STREAMER_TAG_OBJECT:gCraftBenchObj[CRAFT_MAX_BENCHES];
static STREAMER_TAG_3D_TEXT_LABEL:gCraftBenchLabel[CRAFT_MAX_BENCHES];

forward OnCefCraftUiReady(playerid, browserid);
forward OnCefCraftClose(playerid, browserid);
forward OnCefCraftStart(playerid, browserid, recipeId);
forward OnCraftProgressDone(playerid, recipeIdx, seq);
forward OnCraftAtomicTxDone(charId, playerid, seq, recipeIdx, enqueueTick);
forward Craft_OnEconDbErrorRecovery();

// =========================================================================
// 1. Inisialisasi & Deteksi Meja Kerja Fisik
// =========================================================================
stock Craft_InitAll()
{
    for (new p = 0; p < MAX_PLAYERS; p++)
    {
        Craft_ResetPlayer(p);
    }
    for (new i = 0; i < CRAFT_MAX_BENCHES; i++)
    {
        gCraftBenchObj[i] = STREAMER_TAG_OBJECT:INVALID_STREAMER_ID;
        gCraftBenchLabel[i] = STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID;

        if (gCraftBenches[i][cbSpawnObj])
        {
            gCraftBenchObj[i] = CreateDynamicObject(
                CRAFT_WORKBENCH_MODEL,
                gCraftBenches[i][cbX], gCraftBenches[i][cbY], gCraftBenches[i][cbZ] - 0.98,
                0.0, 0.0, gCraftBenches[i][cbRotZ],
                0, 0, -1, 60.0, 60.0
            );
        }

        new lbl[160];
        if (gCraftBenches[i][cbType] == CRAFT_BENCH_MECHANIC)
        {
            format(lbl, sizeof(lbl), "{F59E0B}MEJA KERJA BENGKEL (LEGAL)\n{F8FAFC}%s\n{CBD5E1}Tahan ALT bidik meja atau /crafting", gCraftBenches[i][cbName]);
        }
        else
        {
            format(lbl, sizeof(lbl), "{EF4444}MEJA RAKITAN ILEGAL\n{F8FAFC}%s\n{CBD5E1}Tahan ALT bidik meja atau /crafting", gCraftBenches[i][cbName]);
        }
        gCraftBenchLabel[i] = CreateDynamic3DTextLabel(
            lbl, 0xF8FAFCFF,
            gCraftBenches[i][cbX], gCraftBenches[i][cbY], gCraftBenches[i][cbZ] + 0.55,
            10.0, INVALID_PLAYER_ID, INVALID_VEHICLE_ID, 0, 0, 0
        );
    }
}

stock Craft_DestroyAll()
{
    for (new i = 0; i < CRAFT_MAX_BENCHES; i++)
    {
        if (gCraftBenchObj[i] != STREAMER_TAG_OBJECT:INVALID_STREAMER_ID)
        {
            DestroyDynamicObject(gCraftBenchObj[i]);
            gCraftBenchObj[i] = STREAMER_TAG_OBJECT:INVALID_STREAMER_ID;
        }
        if (gCraftBenchLabel[i] != STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID)
        {
            DestroyDynamic3DTextLabel(gCraftBenchLabel[i]);
            gCraftBenchLabel[i] = STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID;
        }
    }
}

stock Craft_ResetPlayer(playerid)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS) return;
    gCraftPlayer[playerid][cpSeq]++;
    gCraftPlayer[playerid][cpBenchIdx] = -1;
    gCraftPlayer[playerid][cpCrafting] = false;
    gCraftPlayer[playerid][cpActiveRecipeIdx] = -1;
}

public Craft_OnEconDbErrorRecovery()
{
    for (new i = 0; i < MAX_PLAYERS; i++)
    {
        if (gCraftPlayer[i][cpCrafting])
        {
            gCraftPlayer[i][cpCrafting] = false;
            gCraftPlayer[i][cpActiveRecipeIdx] = -1;
            if (IsPlayerConnected(i))
            {
                Hud_Notify(i, "error", "Meja Crafting", "Proses perakitan dibatalkan karena pemulihan koneksi database.", 4200);
            }
        }
    }
    return 1;
}

stock Craft_FindNearestBench(playerid, Float:maxRange = 3.8)
{
    if (GetPlayerInterior(playerid) != 0 || GetPlayerVirtualWorld(playerid) != 0) return -1;
    new Float:px, Float:py, Float:pz;
    GetPlayerPos(playerid, px, py, pz);

    new best = -1;
    new Float:bestD2 = maxRange * maxRange;
    for (new i = 0; i < CRAFT_MAX_BENCHES; i++)
    {
        new Float:dx = px - gCraftBenches[i][cbX];
        new Float:dy = py - gCraftBenches[i][cbY];
        new Float:dz = pz - gCraftBenches[i][cbZ];
        if (floatabs(dz) > 2.5) continue;
        new Float:d2 = dx * dx + dy * dy;
        if (d2 <= bestD2)
        {
            bestD2 = d2;
            best = i;
        }
    }
    return best;
}

stock Craft_MatchWorkbenchHit(playerid, modelid, Float:hx, Float:hy, Float:hz)
{
    if (modelid != CRAFT_WORKBENCH_MODEL && modelid != 19921) return -1;
    if (GetPlayerInterior(playerid) != 0 || GetPlayerVirtualWorld(playerid) != 0) return -1;
    for (new i = 0; i < CRAFT_MAX_BENCHES; i++)
    {
        new Float:dx = hx - gCraftBenches[i][cbX];
        new Float:dy = hy - gCraftBenches[i][cbY];
        new Float:dz = hz - gCraftBenches[i][cbZ];
        if ((dx * dx + dy * dy) <= 6.25 && floatabs(dz) <= 2.2)
        {
            return i;
        }
    }
    return -1;
}

static stock Craft_FindRecipeIndexById(recipeId)
{
    for (new i = 0; i < CRAFT_MAX_RECIPES; i++)
    {
        if (gCraftRecipes[i][crId] == recipeId) return i;
    }
    return -1;
}

static stock bool:Craft_IsRecipeAllowedAtBench(recipeIdx, benchIdx)
{
    if (recipeIdx < 0 || recipeIdx >= CRAFT_MAX_RECIPES) return false;
    if (benchIdx < 0 || benchIdx >= CRAFT_MAX_BENCHES) return false;
    return (gCraftRecipes[recipeIdx][crBenchType] == gCraftBenches[benchIdx][cbType]);
}

// =========================================================================
// 2. Validasi Bahan, Berat Tas & Perhitungan Slot Atomic
// =========================================================================
static stock bool:Craft_ValidateAndPlan(
    playerid, benchIdx, recipeIdx,
    dedSlots[8], dedItems[8], dedQtys[8], &dedCount,
    &dstSlot, errMsg[], errLen)
{
    dedCount = 0;
    dstSlot = -1;
    errMsg[0] = '\0';

    if (benchIdx < 0 || benchIdx >= CRAFT_MAX_BENCHES)
    {
        format(errMsg, errLen, "Anda terlalu jauh dari Meja Kerja Crafting.");
        return false;
    }
    if (recipeIdx < 0 || recipeIdx >= CRAFT_MAX_RECIPES)
    {
        format(errMsg, errLen, "Resep crafting tidak ditemukan.");
        return false;
    }
    if (!Craft_IsRecipeAllowedAtBench(recipeIdx, benchIdx))
    {
        if (gCraftBenches[benchIdx][cbType] == CRAFT_BENCH_MECHANIC)
        {
            format(errMsg, errLen, "Meja Bengkel Kota hanya mengizinkan perakitan peralatan mekanik & utilitas legal.");
        }
        else
        {
            format(errMsg, errLen, "Meja Rakitan Ilegal hanya mengizinkan perakitan armor, amunisi, & peralatan ilegal.");
        }
        return false;
    }

    new outItem = gCraftRecipes[recipeIdx][crOutItemId];
    new outQty = gCraftRecipes[recipeIdx][crOutQty];
    if (outItem <= 0 || outItem >= INV_MAX_CATALOG || !gItemCatalog[outItem][eItemExists])
    {
        format(errMsg, errLen, "Katalog item hasil belum dimuat. Hubungi admin.");
        return false;
    }

    // Simulasikan pengurangan slot tas untuk memastikan semua bahan tersedia (mendukung stack terpecah)
    new remSlotQty[INV_MAX_SLOTS];
    for (new s = 0; s < INV_MAX_SLOTS; s++)
    {
        remSlotQty[s] = gPlayerInv[playerid][s][invQty];
    }

    new ingWeightTotal = 0;
    new ingCount = gCraftRecipes[recipeIdx][crIngCount];
    for (new k = 0; k < ingCount; k++)
    {
        new reqItem = gCraftRecipes[recipeIdx][crIngItem][k];
        new reqQty = gCraftRecipes[recipeIdx][crIngQty][k];
        if (reqItem <= 0 || reqItem >= INV_MAX_CATALOG || !gItemCatalog[reqItem][eItemExists])
        {
            format(errMsg, errLen, "Definisi bahan resep tidak valid.");
            return false;
        }

        new have = Inv_CountItem(playerid, reqItem);
        if (have < reqQty)
        {
            format(errMsg, errLen, "Bahan kurang: butuh %dx %s (Anda punya %d).", reqQty, gItemCatalog[reqItem][eItemName], have);
            return false;
        }
        ingWeightTotal += reqQty * gItemCatalog[reqItem][eItemWeightGram];

        new need = reqQty;
        for (new s = 0; s < INV_MAX_SLOTS && need > 0; s++)
        {
            if (gPlayerInv[playerid][s][invItemId] == reqItem && remSlotQty[s] > 0)
            {
                if (dedCount >= 8)
                {
                    format(errMsg, errLen, "Bahan tersebar di terlalu banyak slot. Gabungkan stack di tas (/tas) terlebih dahulu.");
                    return false;
                }
                new take = (remSlotQty[s] >= need) ? need : remSlotQty[s];
                dedSlots[dedCount] = s;
                dedItems[dedCount] = reqItem;
                dedQtys[dedCount] = take;
                dedCount++;
                remSlotQty[s] -= take;
                need -= take;
            }
        }
        if (need > 0)
        {
            format(errMsg, errLen, "Jumlah bahan %s tidak mencukupi.", gItemCatalog[reqItem][eItemName]);
            return false;
        }
    }

    // Cek kapasitas berat tas bersih (berat sekarang - bahan terpakai + hasil)
    new curWeight = Inv_CalcPlayerWeight(playerid);
    new outWeight = outQty * gItemCatalog[outItem][eItemWeightGram];
    if ((curWeight - ingWeightTotal + outWeight) > INV_MAX_WEIGHT_GRAM)
    {
        format(errMsg, errLen, "Tas akan melebihi batas berat 20,00 kg setelah perakitan.");
        return false;
    }

    // Pilih slot tujuan: utamakan stack item sejenis yang muat, lalu slot kosong (termasuk slot yang dikosongkan bahan!)
    new maxStack = gItemCatalog[outItem][eItemMaxStack];
    if (maxStack < 1) maxStack = 1;
    for (new s = 0; s < INV_MAX_SLOTS; s++)
    {
        if (gPlayerInv[playerid][s][invItemId] == outItem && remSlotQty[s] > 0 && (remSlotQty[s] + outQty) <= maxStack)
        {
            dstSlot = s;
            break;
        }
    }
    if (dstSlot == -1)
    {
        for (new s = 0; s < INV_MAX_SLOTS; s++)
        {
            if (gPlayerInv[playerid][s][invItemId] == 0 || remSlotQty[s] <= 0)
            {
                dstSlot = s;
                break;
            }
        }
    }
    if (dstSlot == -1)
    {
        format(errMsg, errLen, "Slot tas Anda penuh (20/20). Kosongkan minimal 1 slot terlebih dahulu.");
        return false;
    }
    return true;
}

// =========================================================================
// 3. Pembukaan Modal CEF Crafting (`1026`) & Pengiriman Payload Terfilter
// =========================================================================
stock Craft_SendFeedback(playerid, bool:ok, const message[])
{
    if (playerid < 0 || playerid >= MAX_PLAYERS || !IsPlayerConnected(playerid)) return;
    if (gPlayer[playerid][pCraftingOpen])
    {
        CEF_EmitEvent(playerid, BROWSER_ID_CRAFTING, "craft:feedback", CEF_BOOL(ok), CEF_STR(message));
    }
    Hud_Notify(playerid, ok ? "success" : "error", "Meja Crafting", message, 4200);
}

stock bool:Craft_OpenUi(playerid, benchIdx = -1)
{
    if (!gPlayer[playerid][pLoggedIn] || !gPlayer[playerid][pCefReady] || gPlayer[playerid][pKnockedDown])
    {
        Hud_Notify(playerid, "error", "Meja Crafting", "Tidak dapat membuka Meja Crafting saat ini.", 3500);
        return false;
    }
    if (IsPlayerInAnyVehicle(playerid))
    {
        Hud_Notify(playerid, "warning", "Meja Crafting", "Turun dari kendaraan terlebih dahulu untuk menggunakan Meja Crafting.", 3800);
        return false;
    }
    if (gCraftPlayer[playerid][cpCrafting] || ProgressBar_IsActive(playerid))
    {
        Hud_Notify(playerid, "warning", "Meja Crafting", "Anda sedang dalam proses perakitan.", 3500);
        return false;
    }

    // Validasi jarak ke meja spesifik (anti-bypass targetId dari client)
    new nearIdx = Craft_FindNearestBench(playerid, 4.5);
    if (benchIdx >= 0 && benchIdx < CRAFT_MAX_BENCHES)
    {
        if (GetPlayerInterior(playerid) != 0 || GetPlayerVirtualWorld(playerid) != 0 ||
            !IsPlayerInRangeOfPoint(playerid, 5.0, gCraftBenches[benchIdx][cbX], gCraftBenches[benchIdx][cbY], gCraftBenches[benchIdx][cbZ]))
        {
            benchIdx = nearIdx;
        }
    }
    else
    {
        benchIdx = nearIdx;
    }

    if (benchIdx == -1)
    {
        Hud_Notify(playerid, "warning", "Meja Crafting", "Berdirilah di depan Meja Kerja Crafting (contoh: Bengkel Kota) lalu tahan ALT atau ketik /crafting.", 4500);
        return false;
    }

    Lifestyle_CloseCompetingModals(playerid, BROWSER_ID_CRAFTING);
    if (gPlayer[playerid][pPropertyOpen]) CefBridge_CloseProperty(playerid);
    if (gPlayer[playerid][pModshopOpen]) CefBridge_CloseModshop(playerid);

    gCraftPlayer[playerid][cpBenchIdx] = benchIdx;
    if (gPlayer[playerid][pCraftingOpen])
    {
        Craft_SendState(playerid);
        return true;
    }
    return (CefBridge_OpenCrafting(playerid) != 0);
}

stock Craft_SendState(playerid)
{
    if (!IsPlayerConnected(playerid) || !gPlayer[playerid][pCraftingOpen]) return;

    new bIdx = gCraftPlayer[playerid][cpBenchIdx];
    if (bIdx < 0 || bIdx >= CRAFT_MAX_BENCHES)
    {
        bIdx = Craft_FindNearestBench(playerid, 4.5);
        gCraftPlayer[playerid][cpBenchIdx] = bIdx;
    }
    if (bIdx < 0 || bIdx >= CRAFT_MAX_BENCHES)
    {
        CefBridge_CloseCrafting(playerid);
        return;
    }

    new benchType = gCraftBenches[bIdx][cbType];
    new benchTypeStr[16];
    new benchBadge[40];
    if (benchType == CRAFT_BENCH_MECHANIC)
    {
        format(benchTypeStr, sizeof(benchTypeStr), "mechanic");
        format(benchBadge, sizeof(benchBadge), "MEJA BENGKEL · LEGAL");
    }
    else
    {
        format(benchTypeStr, sizeof(benchTypeStr), "illegal");
        format(benchBadge, sizeof(benchBadge), "MEJA RAKITAN · ILEGAL");
    }

    new escBench[72], escTitle[96], escSub[144], escBadge[64];
    Admin_JsonEscape(gCraftBenches[bIdx][cbName], escBench, sizeof(escBench));
    Admin_JsonEscape(gCraftBenches[bIdx][cbTitle], escTitle, sizeof(escTitle));
    Admin_JsonEscape(gCraftBenches[bIdx][cbSub], escSub, sizeof(escSub));
    Admin_JsonEscape(benchBadge, escBadge, sizeof(escBadge));

    new curWeight = Inv_CalcPlayerWeight(playerid);
    new usedSlots = 0;
    for (new s = 0; s < INV_MAX_SLOTS; s++)
    {
        if (gPlayerInv[playerid][s][invItemId] > 0 && gPlayerInv[playerid][s][invQty] > 0) usedSlots++;
    }

    new allowedCount = 0;
    for (new r = 0; r < CRAFT_MAX_RECIPES; r++)
    {
        if (gCraftRecipes[r][crBenchType] == benchType) allowedCount++;
    }

    // Header info meja aktif + jenis legal/ilegal
    new headJson[560];
    format(headJson, sizeof(headJson),
        "{\"benchType\":\"%s\",\"benchBadge\":\"%s\",\"benchName\":\"%s\",\"benchTitle\":\"%s\",\"benchSub\":\"%s\"," \
        "\"weightGram\":%d,\"maxWeightGram\":%d,\"usedSlots\":%d,\"maxSlots\":%d,\"recipeCount\":%d}",
        benchTypeStr, escBadge, escBench, escTitle, escSub,
        curWeight, INV_MAX_WEIGHT_GRAM, usedSlots, INV_MAX_SLOTS, allowedCount);
    CEF_EmitEvent(playerid, BROWSER_ID_CRAFTING, "craft:state", CEF_STR(headJson));

    // Kirim HANYA resep yang sesuai tipe meja aktif (chunk <= 4 item agar jauh di bawah 4096 byte)
    static chunk[3200];
    new bool:isFirst = true;
    new inChunk = 0;
    format(chunk, sizeof(chunk), "[");

    for (new r = 0; r < CRAFT_MAX_RECIPES; r++)
    {
        if (gCraftRecipes[r][crBenchType] != benchType) continue;

        new outId = gCraftRecipes[r][crOutItemId];
        new outName[49] = "Item", outIcon[65] = "", outWeight = 0, outStack = 1;
        if (outId > 0 && outId < INV_MAX_CATALOG && gItemCatalog[outId][eItemExists])
        {
            format(outName, sizeof(outName), "%s", gItemCatalog[outId][eItemName]);
            format(outIcon, sizeof(outIcon), "%s", gItemCatalog[outId][eItemIconFile]);
            outWeight = gItemCatalog[outId][eItemWeightGram];
            outStack = gItemCatalog[outId][eItemMaxStack];
        }
        new escOutName[72], escDesc[144], escIcon[80];
        Admin_JsonEscape(outName, escOutName, sizeof(escOutName));
        Admin_JsonEscape(gCraftRecipes[r][crDesc], escDesc, sizeof(escDesc));
        Admin_JsonEscape(outIcon, escIcon, sizeof(escIcon));

        new ingJson[768];
        format(ingJson, sizeof(ingJson), "[");
        new bool:hasAll = true;
        new ingWeight = 0;
        for (new k = 0; k < gCraftRecipes[r][crIngCount]; k++)
        {
            new iId = gCraftRecipes[r][crIngItem][k];
            new req = gCraftRecipes[r][crIngQty][k];
            new have = Inv_CountItem(playerid, iId);
            if (have < req) hasAll = false;

            new iName[49] = "Bahan", escIName[72], iPart[160];
            if (iId > 0 && iId < INV_MAX_CATALOG && gItemCatalog[iId][eItemExists])
            {
                format(iName, sizeof(iName), "%s", gItemCatalog[iId][eItemName]);
                ingWeight += req * gItemCatalog[iId][eItemWeightGram];
            }
            Admin_JsonEscape(iName, escIName, sizeof(escIName));
            format(iPart, sizeof(iPart), "%s{\"itemId\":%d,\"name\":\"%s\",\"req\":%d,\"have\":%d}",
                (k > 0) ? "," : "", iId, escIName, req, have);
            strcat(ingJson, iPart, sizeof(ingJson));
        }
        strcat(ingJson, "]", sizeof(ingJson));

        new bool:weightOk = ((curWeight - ingWeight + (gCraftRecipes[r][crOutQty] * outWeight)) <= INV_MAX_WEIGHT_GRAM);
        new entry[1024];
        format(entry, sizeof(entry),
            "%s{\"id\":%d,\"cat\":\"%s\",\"outItemId\":%d,\"name\":\"%s\",\"qty\":%d,\"icon\":\"%s\"," \
            "\"durationMs\":%d,\"outWeight\":%d,\"maxStack\":%d,\"desc\":\"%s\",\"canCraft\":%s,\"weightOk\":%s,\"ingredients\":%s}",
            (inChunk > 0) ? "," : "",
            gCraftRecipes[r][crId], gCraftRecipes[r][crCat], outId, escOutName, gCraftRecipes[r][crOutQty], escIcon,
            gCraftRecipes[r][crDurationMs], outWeight, outStack, escDesc,
            (hasAll && weightOk) ? "true" : "false",
            weightOk ? "true" : "false",
            ingJson);

        if (inChunk >= 4 || (strlen(chunk) + strlen(entry) + 8) >= sizeof(chunk))
        {
            strcat(chunk, "]", sizeof(chunk));
            CEF_EmitEvent(playerid, BROWSER_ID_CRAFTING, "craft:recipes_chunk", CEF_BOOL(isFirst), CEF_BOOL(false), CEF_STR(chunk));
            isFirst = false;
            inChunk = 0;
            format(chunk, sizeof(chunk), "[");
            if (entry[0] == ',') strdel(entry, 0, 1);
        }
        strcat(chunk, entry, sizeof(chunk));
        inChunk++;
    }

    strcat(chunk, "]", sizeof(chunk));
    CEF_EmitEvent(playerid, BROWSER_ID_CRAFTING, "craft:recipes_chunk", CEF_BOOL(isFirst), CEF_BOOL(true), CEF_STR(chunk));
}

public OnCefCraftUiReady(playerid, browserid)
{
    if (browserid != BROWSER_ID_CRAFTING || !gPlayer[playerid][pLoggedIn] || !gPlayer[playerid][pCraftingOpen]) return 1;
    Craft_SendState(playerid);
    return 1;
}

public OnCefCraftClose(playerid, browserid)
{
    if (browserid != BROWSER_ID_CRAFTING) return 1;
    CefBridge_CloseCrafting(playerid);
    return 1;
}

public OnCefCraftStart(playerid, browserid, recipeId)
{
    if (browserid != BROWSER_ID_CRAFTING || !gPlayer[playerid][pLoggedIn] || !gPlayer[playerid][pCraftingOpen]) return 1;
    if (gPlayer[playerid][pKnockedDown] || gCraftPlayer[playerid][cpCrafting] || ProgressBar_IsActive(playerid) || Inv_IsTxBusy(playerid))
    {
        Craft_SendFeedback(playerid, false, "Selesaikan aktivitas atau transaksi Anda sebelumnya terlebih dahulu.");
        return 1;
    }

    // Validasi ketat server-side: pastikan pemain dekat meja & resep cocok dengan tipe meja aktif
    new bIdx = Craft_FindNearestBench(playerid, 4.5);
    if (bIdx == -1)
    {
        Craft_SendFeedback(playerid, false, "Anda terlalu jauh dari Meja Kerja Crafting.");
        CefBridge_CloseCrafting(playerid);
        return 1;
    }
    gCraftPlayer[playerid][cpBenchIdx] = bIdx;

    new rIdx = Craft_FindRecipeIndexById(recipeId);
    new dedSlots[8], dedItems[8], dedQtys[8], dedCount = 0, dstSlot = -1, errMsg[128];
    if (!Craft_ValidateAndPlan(playerid, bIdx, rIdx, dedSlots, dedItems, dedQtys, dedCount, dstSlot, errMsg, sizeof(errMsg)))
    {
        Craft_SendFeedback(playerid, false, errMsg);
        Craft_SendState(playerid);
        return 1;
    }

    // Tutup UI crafting, jalankan animasi merakit + Progress Bar CEF universal
    gCraftPlayer[playerid][cpSeq]++;
    gCraftPlayer[playerid][cpCrafting] = true;
    gCraftPlayer[playerid][cpActiveRecipeIdx] = rIdx;
    CefBridge_CloseCrafting(playerid);

    new outId = gCraftRecipes[rIdx][crOutItemId];
    new pbLabel[96];
    format(pbLabel, sizeof(pbLabel), "Merakit %s...", gItemCatalog[outId][eItemName]);
    ApplyAnimation(playerid, "BD_FIRE", "wash_up", 4.1, true, false, false, false, 0, SYNC_ALL);
    ProgressBar_Start(playerid, pbLabel, gCraftRecipes[rIdx][crDurationMs], "OnCraftProgressDone", rIdx, gCraftPlayer[playerid][cpSeq], true);
    return 1;
}

// =========================================================================
// 4. Eksekusi Transaksi SQL Multi-Bahan 100% Atomik (`gEconDbHandle`)
// =========================================================================
public OnCraftProgressDone(playerid, recipeIdx, seq)
{
    if (!IsPlayerConnected(playerid) || gCraftPlayer[playerid][cpSeq] != seq) return 1;
    ClearAnimations(playerid, SYNC_ALL);

    if (gPlayer[playerid][pKnockedDown])
    {
        gCraftPlayer[playerid][cpCrafting] = false;
        gCraftPlayer[playerid][cpActiveRecipeIdx] = -1;
        return 1;
    }
    new bIdx = Craft_FindNearestBench(playerid, 5.5);
    if (bIdx == -1)
    {
        gCraftPlayer[playerid][cpCrafting] = false;
        gCraftPlayer[playerid][cpActiveRecipeIdx] = -1;
        Hud_Notify(playerid, "warning", "Meja Crafting", "Perakitan dibatalkan karena Anda menjauh dari meja kerja.", 4000);
        return 1;
    }
    if (!Econ_DbIsConnected() || Inv_IsTxBusy(playerid))
    {
        gCraftPlayer[playerid][cpCrafting] = false;
        gCraftPlayer[playerid][cpActiveRecipeIdx] = -1;
        Hud_Notify(playerid, "error", "Meja Crafting", "Database transaksi sedang sibuk. Coba rakit ulang sesaat lagi.", 4000);
        return 1;
    }

    new dedSlots[8], dedItems[8], dedQtys[8], dedCount = 0, dstSlot = -1, errMsg[128];
    if (!Craft_ValidateAndPlan(playerid, bIdx, recipeIdx, dedSlots, dedItems, dedQtys, dedCount, dstSlot, errMsg, sizeof(errMsg)))
    {
        gCraftPlayer[playerid][cpCrafting] = false;
        gCraftPlayer[playerid][cpActiveRecipeIdx] = -1;
        Hud_Notify(playerid, "error", "Perakitan Gagal", errMsg, 4500);
        return 1;
    }

    new charId = gPlayer[playerid][pCharId];
    new outItem = gCraftRecipes[recipeIdx][crOutItemId];
    new outQty = gCraftRecipes[recipeIdx][crOutQty];
    new outMaxStack = gItemCatalog[outItem][eItemMaxStack];
    if (outMaxStack < 1) outMaxStack = 1;

    new summary[160];
    format(summary, sizeof(summary), "Crafting meja #%d resep #%d -> %dx %s (#%d)",
        bIdx + 1, gCraftRecipes[recipeIdx][crId], outQty, gItemCatalog[outItem][eItemName], outItem);

    gInvPlayer[playerid][invTxBusy] = true;
    new enqueueTick = Econ_TxTrackStart();
    new MySQL:tx = Econ_GetTxHandle();

    static q[4096];
    new seg[1024];
    mysql_format(tx, q, sizeof(q),
        "ROLLBACK;START TRANSACTION;" \
        "SET @lc=NULL,@m_ok=0,@can=0,@ins_ok=0,@upd_ok=0,@ok=0;" \
        "SELECT id INTO @lc FROM characters WHERE id=%d FOR UPDATE;" \
        "SELECT COUNT(*) INTO @m_ok FROM character_inventory WHERE character_id=%d AND (",
        charId, charId);

    for (new k = 0; k < dedCount; k++)
    {
        if (k > 0) strcat(q, " OR ", sizeof(q));
        mysql_format(tx, seg, sizeof(seg), "(slot=%d AND item_id=%d AND quantity>=%d)",
            dedSlots[k], dedItems[k], dedQtys[k]);
        strcat(q, seg, sizeof(q));
    }

    mysql_format(tx, seg, sizeof(seg),
        ") FOR UPDATE;SET @can=IF(@lc IS NOT NULL AND @m_ok=%d,1,0);",
        dedCount);
    strcat(q, seg, sizeof(q));

    for (new k = 0; k < dedCount; k++)
    {
        mysql_format(tx, seg, sizeof(seg),
            "DELETE FROM character_inventory WHERE character_id=%d AND slot=%d AND item_id=%d AND quantity=%d AND @can=1;" \
            "UPDATE character_inventory SET quantity=quantity-%d WHERE character_id=%d AND slot=%d AND item_id=%d AND quantity>%d AND @can=1;",
            charId, dedSlots[k], dedItems[k], dedQtys[k],
            dedQtys[k], charId, dedSlots[k], dedItems[k], dedQtys[k]);
        strcat(q, seg, sizeof(q));
    }

    mysql_format(tx, seg, sizeof(seg),
        "INSERT INTO character_inventory (character_id,slot,item_id,quantity) " \
        "SELECT %d,%d,%d,%d FROM DUAL WHERE @can=1 AND NOT EXISTS (SELECT 1 FROM character_inventory WHERE character_id=%d AND slot=%d);" \
        "SET @ins_ok=ROW_COUNT();" \
        "UPDATE character_inventory SET quantity=quantity+%d WHERE character_id=%d AND slot=%d AND item_id=%d AND (quantity+%d)<=%d AND @can=1 AND @ins_ok=0;" \
        "SET @upd_ok=ROW_COUNT();" \
        "SET @ok=IF(@can=1 AND (@ins_ok+@upd_ok)=1,1,0);" \
        "INSERT INTO audit_logs (category,action,actor_user_id,actor_char_id,summary) " \
        "SELECT 'crafting','craft_item',NULLIF(%d,0),%d,'%e' FROM DUAL WHERE @ok=1;" \
        "COMMIT;SELECT @ok AS ok;",
        charId, dstSlot, outItem, outQty, charId, dstSlot,
        outQty, charId, dstSlot, outItem, outQty, outMaxStack,
        gPlayer[playerid][pUserId], charId, summary);
    strcat(q, seg, sizeof(q));

    mysql_tquery(tx, q, "OnCraftAtomicTxDone", "iiiii", charId, playerid, seq, recipeIdx, enqueueTick);
    return 1;
}

public OnCraftAtomicTxDone(charId, playerid, seq, recipeIdx, enqueueTick)
{
    Econ_TxTrackEnd("OnCraftAtomicTxDone", enqueueTick);
    new livePid = Econ_FindOnlineByCharId(charId);

    if (playerid != INVALID_PLAYER_ID && IsPlayerConnected(playerid))
    {
        gInvPlayer[playerid][invTxBusy] = false;
        if (gCraftPlayer[playerid][cpSeq] == seq)
        {
            gCraftPlayer[playerid][cpCrafting] = false;
            gCraftPlayer[playerid][cpActiveRecipeIdx] = -1;
        }
    }
    if (livePid != INVALID_PLAYER_ID)
    {
        gInvPlayer[livePid][invTxBusy] = false;
    }

    new ok = 0;
    new rs = cache_num_results();
    if (rs > 0)
    {
        cache_set_result(rs - 1);
        if (cache_num_rows() > 0)
        {
            cache_get_value_name_int(0, "ok", ok);
        }
    }

    if (livePid != INVALID_PLAYER_ID)
    {
        Inv_LoadFromDb(livePid);
        if (ok == 1 && recipeIdx >= 0 && recipeIdx < CRAFT_MAX_RECIPES)
        {
            new outId = gCraftRecipes[recipeIdx][crOutItemId];
            new msg[128];
            format(msg, sizeof(msg), "Berhasil merakit %dx %s! Item masuk ke tas Anda (/tas).",
                gCraftRecipes[recipeIdx][crOutQty], gItemCatalog[outId][eItemName]);
            PlayerPlaySound(livePid, 1139, 0.0, 0.0, 0.0);
            Hud_Notify(livePid, "success", "Perakitan Selesai", msg, 5000);
        }
        else
        {
            Hud_Notify(livePid, "error", "Perakitan Gagal", "Isi tas berubah saat merakit; tidak ada bahan yang hilang.", 4500);
        }
    }
    return 1;
}

// =========================================================================
// 5. Perintah: /crafting & /gotocrafting
// =========================================================================
CMD:crafting(playerid, const params[])
{
    #pragma unused params
    if (!gPlayer[playerid][pLoggedIn] || !gPlayer[playerid][pCefReady] || gPlayer[playerid][pKnockedDown]) return 1;
    Craft_OpenUi(playerid, -1);
    return 1;
}
alias:crafting("craft", "rakit")

CMD:gotocrafting(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn]) return 1;
    if (!Admin_HasActionPerm(playerid, ACT_GOTO))
    {
        Admin_LogAuthDenied(playerid, "cmd:gotocrafting");
        Hud_Notify(playerid, "error", "Akses Ditolak", "Minimal Helper (Level 1).", 3500);
        return 1;
    }
    new idx = 1;
    sscanf(params, "I(1)", idx);
    if (idx < 1 || idx > CRAFT_MAX_BENCHES) idx = 1;
    new b = idx - 1;
    AdminWorld_SaveBackPos(playerid);
    SetPlayerInterior(playerid, 0);
    SetPlayerVirtualWorld(playerid, 0);
    SetPlayerPos(playerid, gCraftBenches[b][cbX] - 1.5, gCraftBenches[b][cbY], gCraftBenches[b][cbZ] + 0.4);
    new msg[128];
    format(msg, sizeof(msg), "Berpindah ke Meja Crafting #%d (%s).", idx, gCraftBenches[b][cbName]);
    Hud_Notify(playerid, "success", "Teleport Crafting", msg, 3800);
    return 1;
}
