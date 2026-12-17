#if defined _SRC_JOBS_MAIN_BATCH1_INC
    #endinput
#endif
#define _SRC_JOBS_MAIN_BATCH1_INC

// =============================================================================
// FASE 3B-1 — 6 PEKERJAAN UTAMA KOTA IMPIAN ROLEPLAY
//   1. Pabrik Ayam (JOB_BUTCHER  = 4): Tangkap Ayam -> Potong -> Kemas -> Pasar #4
//   2. Perkebunan Sawit (JOB_SAWIT = 5): Panen Tandan -> Olah CPO -> Pasar #2/#5/#7
//   3. Pekerja Minyak (JOB_OILMAN = 6): Pompa Sumur -> Suling Petrol -> Kilang Gas -> Pasar #7
//   4. Truk Kargo (JOB_HAULING   = 7): Kontrak BBM/Logistik Roadtrain + Trailer -> Upah Econ_Credit
//   5. Penjahit (JOB_TAILOR      = 8): Pintal Benang -> Tenun Kain -> Jahit Pakaian -> Pasar #1
//   6. Peternak Susu (JOB_MILKER = 9): Perah Sapi -> Pasteurisasi -> Kemas Susu -> Pasar #5
//
// Standar Anti-Regresi:
//   - 100% rewrite bersih open.mp (0 YSI, 0 easyDialog, 0 mysql_query sinkron, 0 %s SQL)
//   - 0 mutasi pCash/pBank langsung, 0 gettime(), 0 SendClientMessage, 0 TextDraw/Dialog
//   - 0 marker kerucut/cincin merah (19605/19606/1317), interaksi murni ox_target + Progress Bar CEF
//   - Navigasi rute kerja murni Dual-Channel GPS kuning (Minimap_SetJobCheckpoint)
// =============================================================================

// Kode aksi internal Progress Bar Fase 3B-1
#define JOB3B_ACT_NONE              0
#define JOB3B_ACT_BUTCHER_CATCH     1
#define JOB3B_ACT_BUTCHER_CUT       2
#define JOB3B_ACT_BUTCHER_PACK      3
#define JOB3B_ACT_SAWIT_HARVEST     4
#define JOB3B_ACT_SAWIT_PROCESS     5
#define JOB3B_ACT_OIL_PUMP          6
#define JOB3B_ACT_OIL_REFINE        7
#define JOB3B_ACT_OIL_MIX           8
#define JOB3B_ACT_TAILOR_SPIN       9
#define JOB3B_ACT_TAILOR_WEAVE      10
#define JOB3B_ACT_TAILOR_SEW        11
#define JOB3B_ACT_MILKER_MILK       12
#define JOB3B_ACT_MILKER_PASTEUR    13
#define JOB3B_ACT_MILKER_PACK       14

// Kode zona ox_target (TARGET_TYPE_ZONE: 46..57)
#define OXZONE_BUTCHER_CHICKEN      46
#define OXZONE_BUTCHER_CUT          47
#define OXZONE_BUTCHER_PACK         48
#define OXZONE_SAWIT_TREE           49
#define OXZONE_SAWIT_PROC           50
#define OXZONE_OIL_WELL             51
#define OXZONE_OIL_REFINERY         52
#define OXZONE_OIL_MIXING           53
#define OXZONE_TAILOR_SPIN          54
#define OXZONE_TAILOR_SEW           55
#define OXZONE_MILKER_COW           56
#define OXZONE_MILKER_PROC          57

// -----------------------------------------------------------------------------
// 1. TABEL KOORDINAT DUNIA (diselaraskan 1:1 terhadap mapping.pwn)
// -----------------------------------------------------------------------------

// 10 titik ayam ternak statis (model 19078) di Kandang Ayam Red County
stock const Float:gButcherChickenCoords[JOB_BUTCHER_CHICKEN_COUNT][4] =
{
    {1524.5046, 17.5618, 22.1356,  45.0},
    {1521.4846, 20.6929, 22.1920, 120.0},
    {1518.1981, 22.2124, 22.2016, 200.0},
    {1514.2369, 22.0209, 22.1268, 285.0},
    {1511.6138, 19.3712, 22.0258,  15.0},
    {1513.5974, 15.8620, 21.9888,  95.0},
    {1517.8781, 14.3746, 22.0493, 175.0},
    {1521.9235, 13.7844, 22.0831, 240.0},
    {1519.6512, 17.8420, 22.1120, 310.0},
    {1515.9204, 18.9510, 22.0890, 150.0}
};

// 4 meja pemotongan ayam di Pabrik Ayam Red County
stock const Float:gButcherCutCoords[JOB_BUTCHER_CUT_COUNT][3] =
{
    {1925.6368, 135.9666, 37.3512},
    {1921.9147, 137.1642, 37.3512},
    {1917.5660, 138.5687, 37.3512},
    {1913.5212, 139.9623, 37.3512}
};

// 6 meja pengemasan ayam di Pabrik Ayam Red County
stock const Float:gButcherPackCoords[JOB_BUTCHER_PACK_COUNT][3] =
{
    {1942.7374, 144.3086, 37.3512},
    {1944.2256, 148.7797, 37.3512},
    {1945.5770, 152.8428, 37.3512},
    {1951.6533, 150.8964, 37.3512},
    {1950.1649, 146.4068, 37.3512},
    {1948.6040, 141.7282, 37.3512}
};

// 16 titik pohon kelapa sawit di Kebun Sawit Red County
stock const Float:gSawitTreeCoords[JOB_SAWIT_TREE_COUNT][3] =
{
    {1471.9301, -67.3340, 21.8562},
    {1485.8124, -51.4041, 23.0012},
    {1497.2537, -40.4401, 24.1604},
    {1476.3320, -45.6940, 23.4892},
    {1464.5210, -59.1102, 22.8420},
    {1453.2104, -71.8840, 22.3105},
    {1440.6412, -84.2210, 21.7920},
    {1452.8840, -96.4512, 22.6140},
    {1465.4120, -83.7720, 22.1450},
    {1478.9210, -70.8840, 22.4210},
    {1491.3040, -64.1820, 22.9540},
    {1483.2910, -54.3120, 22.8110},
    {1473.1120, -74.1050, 21.8420},
    {1461.7520, -99.8210, 23.8840},
    {1477.4410, -89.3120, 24.9120},
    {1489.6620, -78.5410, 26.8850}
};

// 2 mesin pengolahan tandan sawit -> Minyak Sawit Kemas
stock const Float:gSawitProcCoords[JOB_SAWIT_PROC_COUNT][3] =
{
    {1546.6318, -25.8402, 21.2995},
    {1549.9812, -28.0612, 21.3344}
};

// 4 sumur pompa minyak mentah di Ladang Minyak Bone County
stock const Float:gOilWellCoords[JOB_OIL_WELL_COUNT][3] =
{
    {479.8763, 1300.6165, 10.3968},
    {482.6979, 1294.6884, 10.2835},
    {488.1861, 1291.2322, 10.0430},
    {492.3781, 1290.7634, 10.0365}
};

// 4 mesin pintal benang di Pabrik Tekstil Palomino Creek
stock const Float:gTailorSpinCoords[JOB_TAILOR_SPIN_COUNT][3] =
{
    {2381.9028, -85.9892, 26.8360},
    {2377.6863, -86.2427, 26.8360},
    {2373.0012, -86.0525, 26.8350},
    {2368.0559, -86.1394, 26.8350}
};

// 7 meja tenun kain & jahit pakaian di Pabrik Tekstil Palomino Creek
stock const Float:gTailorSewCoords[JOB_TAILOR_SEW_COUNT][3] =
{
    {2362.9548, -81.4612, 26.8350},
    {2366.5210, -81.4520, 26.8350},
    {2370.1140, -81.4410, 26.8350},
    {2373.6120, -81.4280, 26.8350},
    {2377.1450, -81.4190, 26.8350},
    {2380.7210, -81.3910, 26.8350},
    {2384.3474, -81.3582, 26.8350}
};

// 7 titik sapi perah statis (model 19833) di Peternakan Blueberry Acres
stock const Float:gMilkerCowCoords[JOB_MILKER_COW_COUNT][4] =
{
    {270.2712, 1138.8412, 10.4210,  90.0},
    {261.8420, 1144.2010, 10.8920, 145.0},
    {249.5120, 1131.6620, 12.6410, 210.0},
    {238.9410, 1114.3320, 14.8850, 275.0},
    {231.0840, 1092.4120, 17.3120,  35.0},
    {246.7720, 1071.8840, 19.4420, 115.0},
    {262.3310, 1049.7520, 21.0810, 320.0}
};

// 6 rute pengantaran Truk Kargo (0..2 = BBM Tanker 584, 3..5 = Logistik Kontainer 450)
// Seluruh titik telah diaudit terhadap mapping.pwn: 0 objek penghalang dalam radius >= 12m!
enum E_HAUL_ROUTE_DEF
{
    hrCargoKind,
    hrReward,
    Float:hrPosX,
    Float:hrPosY,
    Float:hrPosZ,
    hrDestName[48]
};

static const gHaulRoutes[JOB_HAULING_ROUTE_COUNT][E_HAUL_ROUTE_DEF] =
{
    {1, 1850, -1324.5900,  2690.5000, 50.0625, "Depot BBM El Quebrados"},
    {1, 1950,  1957.5000, -1772.5500, 13.3906, "Jalur Muat BBM Idlewood LS"},
    {1, 1550, -2405.2300,   975.4700, 45.2969, "Depot BBM Juniper Hollow SF"},
    {2, 1850, -1515.9000,  2532.1900, 55.6875, "Gudang Kargo El Quebrados"},
    {2, 2000,  1947.1000, -2121.3400, 13.5469, "Terminal Logistik El Corona LS"},
    {2, 1750,  -750.8500,  1585.2800, 26.9609, "Depot Logistik Las Barrancas"}
};

// -----------------------------------------------------------------------------
// 2. HANDLE OBJEK DUNIA & STATE PER-PEMAIN (hemat memori global)
// -----------------------------------------------------------------------------

static STREAMER_TAG_OBJECT:gButcherChickenObj[JOB_BUTCHER_CHICKEN_COUNT];
static STREAMER_TAG_3D_TEXT_LABEL:gButcherFarmLbl = STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID;
static STREAMER_TAG_3D_TEXT_LABEL:gButcherCutLbl[JOB_BUTCHER_CUT_COUNT];
static STREAMER_TAG_3D_TEXT_LABEL:gButcherPackLbl[JOB_BUTCHER_PACK_COUNT];
static STREAMER_TAG_MAP_ICON:gButcherIcons[2];

static STREAMER_TAG_3D_TEXT_LABEL:gSawitHqLbl = STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID;
static STREAMER_TAG_3D_TEXT_LABEL:gSawitTreeLbl[JOB_SAWIT_TREE_COUNT];
static STREAMER_TAG_3D_TEXT_LABEL:gSawitProcLbl[JOB_SAWIT_PROC_COUNT];
static STREAMER_TAG_MAP_ICON:gSawitIcon = STREAMER_TAG_MAP_ICON:INVALID_STREAMER_ID;

static STREAMER_TAG_3D_TEXT_LABEL:gOilWellLbl[JOB_OIL_WELL_COUNT];
static STREAMER_TAG_3D_TEXT_LABEL:gOilRefineryLbl = STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID;
static STREAMER_TAG_3D_TEXT_LABEL:gOilMixingLbl = STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID;
static STREAMER_TAG_MAP_ICON:gOilIcons[3];

static STREAMER_TAG_3D_TEXT_LABEL:gHaulingForemanLbl = STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID;
static STREAMER_TAG_MAP_ICON:gHaulingIcon = STREAMER_TAG_MAP_ICON:INVALID_STREAMER_ID;

static STREAMER_TAG_3D_TEXT_LABEL:gTailorEntryLbl = STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID;
static STREAMER_TAG_3D_TEXT_LABEL:gTailorSpinLbl[JOB_TAILOR_SPIN_COUNT];
static STREAMER_TAG_3D_TEXT_LABEL:gTailorSewLbl[JOB_TAILOR_SEW_COUNT];
static STREAMER_TAG_MAP_ICON:gTailorIcon = STREAMER_TAG_MAP_ICON:INVALID_STREAMER_ID;

static STREAMER_TAG_OBJECT:gMilkerCowObj[JOB_MILKER_COW_COUNT];
static STREAMER_TAG_3D_TEXT_LABEL:gMilkerCowLbl[JOB_MILKER_COW_COUNT];
static STREAMER_TAG_3D_TEXT_LABEL:gMilkerProcLbl = STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID;
static STREAMER_TAG_MAP_ICON:gMilkerIcon = STREAMER_TAG_MAP_ICON:INVALID_STREAMER_ID;

// State kerja pemain Fase 3B-1
static gJob3bAct[MAX_PLAYERS];
static gJob3bNode[MAX_PLAYERS];
static gButcherNodeCd[MAX_PLAYERS][JOB_BUTCHER_CHICKEN_COUNT];
static gSawitNodeCd[MAX_PLAYERS][JOB_SAWIT_TREE_COUNT];
static gOilNodeCd[MAX_PLAYERS][JOB_OIL_WELL_COUNT];
static gMilkerNodeCd[MAX_PLAYERS][JOB_MILKER_COW_COUNT];

// State kontrak Truk Kargo (Hauling)
static bool:gHaulActive[MAX_PLAYERS];
static gHaulStage[MAX_PLAYERS];        // 1 = menuju titik muat, 2 = memuat, 3 = kembali ke dermaga SF
static gHaulRouteIdx[MAX_PLAYERS];
static gHaulCargoKind[MAX_PLAYERS];
static gHaulTruckVid[MAX_PLAYERS];
static gHaulTrailerVid[MAX_PLAYERS];
static gHaulExitSec[MAX_PLAYERS];
static gHaulDetachSec[MAX_PLAYERS];
static gHaulAttachTimer[MAX_PLAYERS];
static gHaulVehOwner[MAX_VEHICLES];

forward OnJob3bProgressDone(playerid, seq, actCode);
forward OnJob3bSimpleGrantDone(charId, playerid, ok, extraArg);
forward OnJob3bConsumeDone(charId, playerid, ok, extraArg);
forward OnJobButcherCutGrantDone(charId, playerid, ok, extraArg);
forward OnJobButcherFeatherDone(charId, playerid, ok, extraArg);
forward OnJobHaulAttachTick(playerid, seq);
forward OnJobHaulLoadDone(playerid, seq, unusedArg);
forward OnJobHaulPayDone(charId, playerid, ok, extraArg);

// -----------------------------------------------------------------------------
// 3. INISIALISASI & PEMBERSIHAN OBJEK DUNIA
// -----------------------------------------------------------------------------

static stock JobMain_DestroyLabel(&STREAMER_TAG_3D_TEXT_LABEL:lbl)
{
    if (lbl != STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID)
    {
        DestroyDynamic3DTextLabel(lbl);
        lbl = STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID;
    }
}

static stock JobMain_DestroyIcon(&STREAMER_TAG_MAP_ICON:icon)
{
    if (icon != STREAMER_TAG_MAP_ICON:INVALID_STREAMER_ID)
    {
        DestroyDynamicMapIcon(icon);
        icon = STREAMER_TAG_MAP_ICON:INVALID_STREAMER_ID;
    }
}

static stock JobMain_DestroyObj(&STREAMER_TAG_OBJECT:obj)
{
    if (obj != STREAMER_TAG_OBJECT:INVALID_STREAMER_ID)
    {
        DestroyDynamicObject(obj);
        obj = STREAMER_TAG_OBJECT:INVALID_STREAMER_ID;
    }
}

public JobMain_InitWorld()
{
    for (new v = 0; v < MAX_VEHICLES; v++)
    {
        gHaulVehOwner[v] = INVALID_PLAYER_ID;
    }
    for (new p = 0; p < MAX_PLAYERS; p++)
    {
        gHaulTruckVid[p] = INVALID_VEHICLE_ID;
        gHaulTrailerVid[p] = INVALID_VEHICLE_ID;
        gHaulAttachTimer[p] = -1;
        JobMain_ResetPlayer(p);
    }

    // Reset handle default sebelum spawn
    for (new i = 0; i < JOB_BUTCHER_CHICKEN_COUNT; i++) gButcherChickenObj[i] = STREAMER_TAG_OBJECT:INVALID_STREAMER_ID;
    for (new i = 0; i < JOB_BUTCHER_CUT_COUNT; i++) gButcherCutLbl[i] = STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID;
    for (new i = 0; i < JOB_BUTCHER_PACK_COUNT; i++) gButcherPackLbl[i] = STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID;
    for (new i = 0; i < 2; i++) gButcherIcons[i] = STREAMER_TAG_MAP_ICON:INVALID_STREAMER_ID;
    for (new i = 0; i < JOB_SAWIT_TREE_COUNT; i++) gSawitTreeLbl[i] = STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID;
    for (new i = 0; i < JOB_SAWIT_PROC_COUNT; i++) gSawitProcLbl[i] = STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID;
    for (new i = 0; i < JOB_OIL_WELL_COUNT; i++) gOilWellLbl[i] = STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID;
    for (new i = 0; i < 3; i++) gOilIcons[i] = STREAMER_TAG_MAP_ICON:INVALID_STREAMER_ID;
    for (new i = 0; i < JOB_TAILOR_SPIN_COUNT; i++) gTailorSpinLbl[i] = STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID;
    for (new i = 0; i < JOB_TAILOR_SEW_COUNT; i++) gTailorSewLbl[i] = STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID;
    for (new i = 0; i < JOB_MILKER_COW_COUNT; i++)
    {
        gMilkerCowObj[i] = STREAMER_TAG_OBJECT:INVALID_STREAMER_ID;
        gMilkerCowLbl[i] = STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID;
    }

    JobMain_DestroyWorld();

    // 1. Pabrik Ayam (Kandang Ayam + Meja Potong + Meja Kemas)
    gButcherFarmLbl = CreateDynamic3DTextLabel(
        "{F5C842}[PETERNAKAN AYAM]\n{FFFFFF}Bidik Ayam Ternak dengan Otot Mata [ALT]",
        0xFFFFFFFF, JOB_BUTCHER_FARM_X, JOB_BUTCHER_FARM_Y, JOB_BUTCHER_FARM_Z + 0.5,
        18.0, INVALID_PLAYER_ID, INVALID_VEHICLE_ID, 1, 0, 0
    );
    for (new i = 0; i < JOB_BUTCHER_CHICKEN_COUNT; i++)
    {
        gButcherChickenObj[i] = CreateDynamicObject(
            JOB_BUTCHER_CHICKEN_MODEL,
            gButcherChickenCoords[i][0], gButcherChickenCoords[i][1], gButcherChickenCoords[i][2],
            0.0, 0.0, gButcherChickenCoords[i][3], 0, 0, -1, 120.0
        );
    }
    for (new i = 0; i < JOB_BUTCHER_CUT_COUNT; i++)
    {
        gButcherCutLbl[i] = CreateDynamic3DTextLabel(
            "{F5C842}[MEJA POTONG AYAM]\n{FFFFFF}1x Ayam Hidup -> Ayam Potong + Bulu",
            0xFFFFFFFF, gButcherCutCoords[i][0], gButcherCutCoords[i][1], gButcherCutCoords[i][2] + 0.35,
            10.0, INVALID_PLAYER_ID, INVALID_VEHICLE_ID, 1, 0, 0
        );
    }
    for (new i = 0; i < JOB_BUTCHER_PACK_COUNT; i++)
    {
        gButcherPackLbl[i] = CreateDynamic3DTextLabel(
            "{22C55E}[MEJA KEMAS AYAM]\n{FFFFFF}1x Ayam Potong -> 2x Ayam Kemas",
            0xFFFFFFFF, gButcherPackCoords[i][0], gButcherPackCoords[i][1], gButcherPackCoords[i][2] + 0.35,
            10.0, INVALID_PLAYER_ID, INVALID_VEHICLE_ID, 1, 0, 0
        );
    }
    gButcherIcons[0] = CreateDynamicMapIcon(JOB_BUTCHER_FARM_X, JOB_BUTCHER_FARM_Y, JOB_BUTCHER_FARM_Z, 56, 0, 0, 0, -1, 250.0, MAPICON_LOCAL);
    gButcherIcons[1] = CreateDynamicMapIcon(JOB_BUTCHER_FACTORY_X, JOB_BUTCHER_FACTORY_Y, JOB_BUTCHER_FACTORY_Z, 56, 0, 0, 0, -1, 250.0, MAPICON_LOCAL);

    // 2. Perkebunan Sawit
    gSawitHqLbl = CreateDynamic3DTextLabel(
        "{22C55E}[PERKEBUNAN KELAPA SAWIT]\n{FFFFFF}Panen Pohon Sawit & Olah Minyak Sawit Kemas",
        0xFFFFFFFF, JOB_SAWIT_HQ_X, JOB_SAWIT_HQ_Y, JOB_SAWIT_HQ_Z + 0.6,
        18.0, INVALID_PLAYER_ID, INVALID_VEHICLE_ID, 1, 0, 0
    );
    for (new i = 0; i < JOB_SAWIT_TREE_COUNT; i++)
    {
        gSawitTreeLbl[i] = CreateDynamic3DTextLabel(
            "{22C55E}[POHON SAWIT]\n{FFFFFF}Panen Tandan Sawit [ALT]",
            0xFFFFFFFF, gSawitTreeCoords[i][0], gSawitTreeCoords[i][1], gSawitTreeCoords[i][2] + 0.4,
            11.0, INVALID_PLAYER_ID, INVALID_VEHICLE_ID, 1, 0, 0
        );
    }
    for (new i = 0; i < JOB_SAWIT_PROC_COUNT; i++)
    {
        gSawitProcLbl[i] = CreateDynamic3DTextLabel(
            "{F5C842}[PENGOLAHAN SAWIT]\n{FFFFFF}2x Tandan Sawit -> 2x Minyak Sawit Kemas",
            0xFFFFFFFF, gSawitProcCoords[i][0], gSawitProcCoords[i][1], gSawitProcCoords[i][2] + 0.45,
            12.0, INVALID_PLAYER_ID, INVALID_VEHICLE_ID, 1, 0, 0
        );
    }
    gSawitIcon = CreateDynamicMapIcon(JOB_SAWIT_HQ_X, JOB_SAWIT_HQ_Y, JOB_SAWIT_HQ_Z, 56, 0, 0, 0, -1, 250.0, MAPICON_LOCAL);

    // 3. Pekerja Minyak (Oilman)
    for (new i = 0; i < JOB_OIL_WELL_COUNT; i++)
    {
        gOilWellLbl[i] = CreateDynamic3DTextLabel(
            "{F5C842}[SUMUR MINYAK]\n{FFFFFF}Pompa Minyak Mentah [ALT]",
            0xFFFFFFFF, gOilWellCoords[i][0], gOilWellCoords[i][1], gOilWellCoords[i][2] + 0.45,
            12.0, INVALID_PLAYER_ID, INVALID_VEHICLE_ID, 1, 0, 0
        );
    }
    gOilRefineryLbl = CreateDynamic3DTextLabel(
        "{38BDF8}[PENYULINGAN MINYAK]\n{FFFFFF}2x Minyak Mentah -> 2x Petrol Olahan",
        0xFFFFFFFF, JOB_OIL_REFINERY_X, JOB_OIL_REFINERY_Y, JOB_OIL_REFINERY_Z + 0.55,
        15.0, INVALID_PLAYER_ID, INVALID_VEHICLE_ID, 1, 0, 0
    );
    gOilMixingLbl = CreateDynamic3DTextLabel(
        "{22C55E}[KILANG GAS INDUSTRI]\n{FFFFFF}2x Petrol Olahan -> 2x Tabung Gas Industri",
        0xFFFFFFFF, JOB_OIL_MIXING_X, JOB_OIL_MIXING_Y, JOB_OIL_MIXING_Z + 0.55,
        15.0, INVALID_PLAYER_ID, INVALID_VEHICLE_ID, 1, 0, 0
    );
    gOilIcons[0] = CreateDynamicMapIcon(JOB_OIL_WELL_HUB_X, JOB_OIL_WELL_HUB_Y, JOB_OIL_WELL_HUB_Z, 56, 0, 0, 0, -1, 250.0, MAPICON_LOCAL);
    gOilIcons[1] = CreateDynamicMapIcon(JOB_OIL_REFINERY_X, JOB_OIL_REFINERY_Y, JOB_OIL_REFINERY_Z, 56, 0, 0, 0, -1, 250.0, MAPICON_LOCAL);
    gOilIcons[2] = CreateDynamicMapIcon(JOB_OIL_MIXING_X, JOB_OIL_MIXING_Y, JOB_OIL_MIXING_Z, 56, 0, 0, 0, -1, 250.0, MAPICON_LOCAL);

    // 4. Truk Kargo / Hauling (Dermaga Easter Basin SF)
    gHaulingForemanLbl = CreateDynamic3DTextLabel(
        "{F5C842}[MANDOR KARGO PELABUHAN]\n{FFFFFF}Kontrak Hauling BBM & Logistik ($1.550 - $2.000)",
        0xFFFFFFFF, JOB_HAULING_FOREMAN_X, JOB_HAULING_FOREMAN_Y, JOB_HAULING_FOREMAN_Z + 0.85,
        16.0, INVALID_PLAYER_ID, INVALID_VEHICLE_ID, 1, 0, 0
    );
    gHaulingIcon = CreateDynamicMapIcon(JOB_HAULING_FOREMAN_X, JOB_HAULING_FOREMAN_Y, JOB_HAULING_FOREMAN_Z, 51, 0, 0, 0, -1, 250.0, MAPICON_LOCAL);

    // 5. Penjahit / Tailor (Palomino Creek)
    gTailorEntryLbl = CreateDynamic3DTextLabel(
        "{A855F7}[WORKSHOP PENJAHIT TEKSTIL]\n{FFFFFF}Pintal Benang · Tenun Kain · Jahit Pakaian",
        0xFFFFFFFF, JOB_TAILOR_ENTRY_X, JOB_TAILOR_ENTRY_Y, JOB_TAILOR_ENTRY_Z + 0.65,
        16.0, INVALID_PLAYER_ID, INVALID_VEHICLE_ID, 1, 0, 0
    );
    for (new i = 0; i < JOB_TAILOR_SPIN_COUNT; i++)
    {
        gTailorSpinLbl[i] = CreateDynamic3DTextLabel(
            "{38BDF8}[MESIN PINTAL BENANG]\n{FFFFFF}Ambil & Pintal 2x Gulungan Benang",
            0xFFFFFFFF, gTailorSpinCoords[i][0], gTailorSpinCoords[i][1], gTailorSpinCoords[i][2] + 0.35,
            9.0, INVALID_PLAYER_ID, INVALID_VEHICLE_ID, 1, 0, 0
        );
    }
    for (new i = 0; i < JOB_TAILOR_SEW_COUNT; i++)
    {
        gTailorSewLbl[i] = CreateDynamic3DTextLabel(
            "{A855F7}[MEJA TENUN & JAHIT]\n{FFFFFF}Tenun Kain / Jahit Pakaian Jadi",
            0xFFFFFFFF, gTailorSewCoords[i][0], gTailorSewCoords[i][1], gTailorSewCoords[i][2] + 0.35,
            9.0, INVALID_PLAYER_ID, INVALID_VEHICLE_ID, 1, 0, 0
        );
    }
    gTailorIcon = CreateDynamicMapIcon(JOB_TAILOR_ENTRY_X, JOB_TAILOR_ENTRY_Y, JOB_TAILOR_ENTRY_Z, 45, 0, 0, 0, -1, 250.0, MAPICON_LOCAL);

    // 6. Peternak Susu / Milker (Blueberry Acres)
    for (new i = 0; i < JOB_MILKER_COW_COUNT; i++)
    {
        gMilkerCowObj[i] = CreateDynamicObject(
            JOB_MILKER_COW_MODEL,
            gMilkerCowCoords[i][0], gMilkerCowCoords[i][1], gMilkerCowCoords[i][2] - 0.95,
            0.0, 0.0, gMilkerCowCoords[i][3], 0, 0, -1, 140.0
        );
        gMilkerCowLbl[i] = CreateDynamic3DTextLabel(
            "{FFFFFF}[SAPI PERAH]\n{38BDF8}Perah Susu Segar [ALT]",
            0xFFFFFFFF, gMilkerCowCoords[i][0], gMilkerCowCoords[i][1], gMilkerCowCoords[i][2] + 0.55,
            12.0, INVALID_PLAYER_ID, INVALID_VEHICLE_ID, 1, 0, 0
        );
    }
    gMilkerProcLbl = CreateDynamic3DTextLabel(
        "{F5C842}[PENGOLAHAN SUSU BLUEBERRY]\n{FFFFFF}Pasteurisasi Susu Murni & Kemas Susu Olahan",
        0xFFFFFFFF, JOB_MILKER_PROC_X, JOB_MILKER_PROC_Y, JOB_MILKER_PROC_Z + 0.55,
        15.0, INVALID_PLAYER_ID, INVALID_VEHICLE_ID, 1, 0, 0
    );
    gMilkerIcon = CreateDynamicMapIcon(JOB_MILKER_HQ_X, JOB_MILKER_HQ_Y, JOB_MILKER_HQ_Z, 56, 0, 0, 0, -1, 250.0, MAPICON_LOCAL);

    print("[JOBS][3B-1] 6 Pekerjaan Utama terpasang (Ayam, Sawit, Oilman, Kargo, Tailor, Susu).");
    return 1;
}

public JobMain_DestroyWorld()
{
    JobMain_DestroyLabel(gButcherFarmLbl);
    for (new i = 0; i < JOB_BUTCHER_CHICKEN_COUNT; i++) JobMain_DestroyObj(gButcherChickenObj[i]);
    for (new i = 0; i < JOB_BUTCHER_CUT_COUNT; i++) JobMain_DestroyLabel(gButcherCutLbl[i]);
    for (new i = 0; i < JOB_BUTCHER_PACK_COUNT; i++) JobMain_DestroyLabel(gButcherPackLbl[i]);
    for (new i = 0; i < 2; i++) JobMain_DestroyIcon(gButcherIcons[i]);

    JobMain_DestroyLabel(gSawitHqLbl);
    for (new i = 0; i < JOB_SAWIT_TREE_COUNT; i++) JobMain_DestroyLabel(gSawitTreeLbl[i]);
    for (new i = 0; i < JOB_SAWIT_PROC_COUNT; i++) JobMain_DestroyLabel(gSawitProcLbl[i]);
    JobMain_DestroyIcon(gSawitIcon);

    for (new i = 0; i < JOB_OIL_WELL_COUNT; i++) JobMain_DestroyLabel(gOilWellLbl[i]);
    JobMain_DestroyLabel(gOilRefineryLbl);
    JobMain_DestroyLabel(gOilMixingLbl);
    for (new i = 0; i < 3; i++) JobMain_DestroyIcon(gOilIcons[i]);

    JobMain_DestroyLabel(gHaulingForemanLbl);
    JobMain_DestroyIcon(gHaulingIcon);

    JobMain_DestroyLabel(gTailorEntryLbl);
    for (new i = 0; i < JOB_TAILOR_SPIN_COUNT; i++) JobMain_DestroyLabel(gTailorSpinLbl[i]);
    for (new i = 0; i < JOB_TAILOR_SEW_COUNT; i++) JobMain_DestroyLabel(gTailorSewLbl[i]);
    JobMain_DestroyIcon(gTailorIcon);

    for (new i = 0; i < JOB_MILKER_COW_COUNT; i++)
    {
        JobMain_DestroyObj(gMilkerCowObj[i]);
        JobMain_DestroyLabel(gMilkerCowLbl[i]);
    }
    JobMain_DestroyLabel(gMilkerProcLbl);
    JobMain_DestroyIcon(gMilkerIcon);
    return 1;
}

static stock JobMain_DestroyHaulVehicle(vid)
{
    if (vid != INVALID_VEHICLE_ID && vid > 0 && vid < MAX_VEHICLES)
    {
        gHaulVehOwner[vid] = INVALID_PLAYER_ID;
        if (IsValidVehicle(vid))
        {
            DestroyVehicle(vid);
            Veh_ClearRuntime(vid);
        }
    }
}

public JobMain_ResetPlayer(playerid)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS) return 0;

    if (gHaulAttachTimer[playerid] != -1)
    {
        KillTimer(gHaulAttachTimer[playerid]);
        gHaulAttachTimer[playerid] = -1;
    }
    JobMain_DestroyHaulVehicle(gHaulTrailerVid[playerid]);
    JobMain_DestroyHaulVehicle(gHaulTruckVid[playerid]);

    gHaulActive[playerid] = false;
    gHaulStage[playerid] = 0;
    gHaulRouteIdx[playerid] = 0;
    gHaulCargoKind[playerid] = 0;
    gHaulTruckVid[playerid] = INVALID_VEHICLE_ID;
    gHaulTrailerVid[playerid] = INVALID_VEHICLE_ID;
    gHaulExitSec[playerid] = 0;
    gHaulDetachSec[playerid] = 0;

    gJob3bAct[playerid] = JOB3B_ACT_NONE;
    gJob3bNode[playerid] = -1;
    for (new i = 0; i < JOB_BUTCHER_CHICKEN_COUNT; i++) gButcherNodeCd[playerid][i] = 0;
    for (new i = 0; i < JOB_SAWIT_TREE_COUNT; i++) gSawitNodeCd[playerid][i] = 0;
    for (new i = 0; i < JOB_OIL_WELL_COUNT; i++) gOilNodeCd[playerid][i] = 0;
    for (new i = 0; i < JOB_MILKER_COW_COUNT; i++) gMilkerNodeCd[playerid][i] = 0;
    return 1;
}

// -----------------------------------------------------------------------------
// 4. HELPER VALIDASI & EKSEKUSI PROGRESS BAR PRODUKSI (5 JOB KOMODITAS)
// -----------------------------------------------------------------------------

static stock Float:JobMain_Dist3D(Float:x1, Float:y1, Float:z1, Float:x2, Float:y2, Float:z2)
{
    new Float:dx = x1 - x2;
    new Float:dy = y1 - y2;
    new Float:dz = z1 - z2;
    return floatsqroot((dx * dx) + (dy * dy) + (dz * dz));
}

static stock bool:JobMain_CheckReady(playerid, reqJobId, const jobTitle[])
{
    if (!IsPlayerConnected(playerid) || !gPlayer[playerid][pLoggedIn]) return false;
    if (gPlayer[playerid][pJobId] != reqJobId)
    {
        static msg[128];
        format(msg, sizeof(msg), "Daftar profesi %s di Kantor Disnaker terlebih dahulu.", jobTitle);
        Hud_Notify(playerid, "warning", jobTitle, msg, 4000);
        return false;
    }
    if (GetPlayerState(playerid) != PLAYER_STATE_ONFOOT || gPlayer[playerid][pKnockedDown])
    {
        Hud_Notify(playerid, "warning", jobTitle, "Anda harus berjalan kaki dan dalam kondisi sadar.", 3200);
        return false;
    }
    if (GetPlayerInterior(playerid) != 0 || GetPlayerVirtualWorld(playerid) != 0)
    {
        return false;
    }
    if (gJob3bAct[playerid] != JOB3B_ACT_NONE
        || gJobPlayer[playerid][jpWorkAct] != JOB_ACT_NONE
        || Inv_IsTxBusy(playerid)
        || ProgressBar_IsActive(playerid))
    {
        Hud_Notify(playerid, "warning", jobTitle, "Tunggu proses kerja sebelumnya selesai.", 3000);
        return false;
    }
    return true;
}

static stock bool:JobMain_HasWeightRoom(playerid, addItemId, addQty, subItemId = 0, subQty = 0)
{
    new curWeight = Inv_CalcPlayerWeight(playerid);
    new addWeight = addQty * gItemCatalog[addItemId][eItemWeightGram];
    new subWeight = (subItemId > 0) ? (subQty * gItemCatalog[subItemId][eItemWeightGram]) : 0;
    if (curWeight - subWeight + addWeight > INV_MAX_WEIGHT_GRAM)
    {
        Hud_Notify(playerid, "warning", "Tas Penuh", "Kapasitas berat tas tidak mencukupi (maks 85,00 kg). Jual/olah isi tas terlebih dahulu.", 4000);
        return false;
    }
    return true;
}

static stock bool:JobMain_BeginProgress(
    playerid, actCode, nodeIdx, const barLabel[], durationMs,
    const animLib[], const animName[], const jobTitle[])
{
    gJob3bAct[playerid] = actCode;
    gJob3bNode[playerid] = nodeIdx;
    ApplyAnimation(playerid, animLib, animName, 4.1, true, false, false, false, 0, SYNC_ALL);
    if (!ProgressBar_Start(playerid, barLabel, durationMs, "OnJob3bProgressDone", gJobPlayer[playerid][jpSessionSeq], actCode))
    {
        gJob3bAct[playerid] = JOB3B_ACT_NONE;
        gJob3bNode[playerid] = -1;
        ClearAnimations(playerid, SYNC_ALL);
        Hud_Notify(playerid, "warning", jobTitle, "Aktivitas lain masih berjalan.", 2800);
        return false;
    }
    return true;
}

// --- A. PABRIK AYAM (JOB_BUTCHER = 4) ---
stock bool:JobButcher_TryCatch(playerid, chickenIdx)
{
    if (!JobMain_CheckReady(playerid, JOB_BUTCHER, "Pabrik Ayam")) return false;
    if (chickenIdx < 0 || chickenIdx >= JOB_BUTCHER_CHICKEN_COUNT) return false;
    if (!IsPlayerInRangeOfPoint(playerid, 4.5,
        gButcherChickenCoords[chickenIdx][0], gButcherChickenCoords[chickenIdx][1], gButcherChickenCoords[chickenIdx][2]))
    {
        Hud_Notify(playerid, "warning", "Pabrik Ayam", "Mendekatlah ke ayam ternak terlebih dahulu.", 3000);
        return false;
    }
    if (gButcherNodeCd[playerid][chickenIdx] > 0)
    {
        static msg[96];
        format(msg, sizeof(msg), "Ayam di titik ini baru ditangkap. Tunggu %d detik atau pilih ayam lain.", gButcherNodeCd[playerid][chickenIdx]);
        Hud_Notify(playerid, "info", "Pabrik Ayam", msg, 3200);
        return false;
    }
    if (!JobMain_HasWeightRoom(playerid, JOB_ITEM_AYAM_HIDUP, 2)) return false;
    return JobMain_BeginProgress(playerid, JOB3B_ACT_BUTCHER_CATCH, chickenIdx,
        "Menangkap Ayam Hidup...", 3400, "BOMBER", "BOM_Plant", "Pabrik Ayam");
}

stock bool:JobButcher_TryCut(playerid, stationIdx)
{
    if (!JobMain_CheckReady(playerid, JOB_BUTCHER, "Pabrik Ayam")) return false;
    if (stationIdx < 0 || stationIdx >= JOB_BUTCHER_CUT_COUNT) return false;
    if (!IsPlayerInRangeOfPoint(playerid, 4.2,
        gButcherCutCoords[stationIdx][0], gButcherCutCoords[stationIdx][1], gButcherCutCoords[stationIdx][2]))
    {
        Hud_Notify(playerid, "warning", "Pabrik Ayam", "Berdirilah di dekat Meja Potong Ayam.", 3000);
        return false;
    }
    if (Inv_FindSlotWithItem(playerid, JOB_ITEM_AYAM_HIDUP, 1) == -1)
    {
        Hud_Notify(playerid, "warning", "Meja Potong Ayam", "Anda membutuhkan minimal 1x Ayam Hidup di tas.", 3600);
        return false;
    }
    if (!JobMain_HasWeightRoom(playerid, JOB_ITEM_AYAM_POTONG, 1, JOB_ITEM_AYAM_HIDUP, 1)) return false;
    return JobMain_BeginProgress(playerid, JOB3B_ACT_BUTCHER_CUT, stationIdx,
        "Memotong & Membersihkan Ayam...", 3500, "BD_FIRE", "wash_up", "Pabrik Ayam");
}

stock bool:JobButcher_TryPack(playerid, stationIdx)
{
    if (!JobMain_CheckReady(playerid, JOB_BUTCHER, "Pabrik Ayam")) return false;
    if (stationIdx < 0 || stationIdx >= JOB_BUTCHER_PACK_COUNT) return false;
    if (!IsPlayerInRangeOfPoint(playerid, 4.2,
        gButcherPackCoords[stationIdx][0], gButcherPackCoords[stationIdx][1], gButcherPackCoords[stationIdx][2]))
    {
        Hud_Notify(playerid, "warning", "Pabrik Ayam", "Berdirilah di dekat Meja Kemas Ayam.", 3000);
        return false;
    }
    if (Inv_FindSlotWithItem(playerid, JOB_ITEM_AYAM_POTONG, 1) == -1)
    {
        Hud_Notify(playerid, "warning", "Meja Kemas Ayam", "Anda membutuhkan minimal 1x Ayam Potong di tas.", 3600);
        return false;
    }
    if (!JobMain_HasWeightRoom(playerid, JOB_ITEM_AYAM_KEMAS, 2, JOB_ITEM_AYAM_POTONG, 1)) return false;
    return JobMain_BeginProgress(playerid, JOB3B_ACT_BUTCHER_PACK, stationIdx,
        "Mengemas Daging Ayam Higienis...", 3400, "BD_FIRE", "wash_up", "Pabrik Ayam");
}

// --- B. PERKEBUNAN SAWIT (JOB_SAWIT = 5) ---
stock bool:JobSawit_TryHarvest(playerid, treeIdx)
{
    if (!JobMain_CheckReady(playerid, JOB_SAWIT, "Perkebunan Sawit")) return false;
    if (treeIdx < 0 || treeIdx >= JOB_SAWIT_TREE_COUNT) return false;
    if (!IsPlayerInRangeOfPoint(playerid, 5.5,
        gSawitTreeCoords[treeIdx][0], gSawitTreeCoords[treeIdx][1], gSawitTreeCoords[treeIdx][2]))
    {
        Hud_Notify(playerid, "warning", "Perkebunan Sawit", "Mendekatlah ke pohon kelapa sawit.", 3000);
        return false;
    }
    if (gSawitNodeCd[playerid][treeIdx] > 0)
    {
        static msg[96];
        format(msg, sizeof(msg), "Pohon sawit ini baru dipanen. Tunggu %d detik atau pindah ke pohon sebelah.", gSawitNodeCd[playerid][treeIdx]);
        Hud_Notify(playerid, "info", "Perkebunan Sawit", msg, 3200);
        return false;
    }
    if (!JobMain_HasWeightRoom(playerid, JOB_ITEM_TANDAN_SAWIT, 2)) return false;
    return JobMain_BeginProgress(playerid, JOB3B_ACT_SAWIT_HARVEST, treeIdx,
        "Memanen Tandan Buah Sawit...", 3800, "CHAINSAW", "WEAPON_csaw", "Perkebunan Sawit");
}

stock bool:JobSawit_TryProcess(playerid, procIdx)
{
    if (!JobMain_CheckReady(playerid, JOB_SAWIT, "Perkebunan Sawit")) return false;
    if (procIdx < 0 || procIdx >= JOB_SAWIT_PROC_COUNT) procIdx = 0;
    if (!IsPlayerInRangeOfPoint(playerid, 4.8,
        gSawitProcCoords[procIdx][0], gSawitProcCoords[procIdx][1], gSawitProcCoords[procIdx][2]))
    {
        Hud_Notify(playerid, "warning", "Perkebunan Sawit", "Berdirilah di dekat titik Pengolahan Sawit.", 3000);
        return false;
    }
    if (Inv_FindSlotWithItem(playerid, JOB_ITEM_TANDAN_SAWIT, 2) == -1)
    {
        Hud_Notify(playerid, "warning", "Pengolahan Sawit", "Anda membutuhkan minimal 2x Tandan Buah Sawit dalam 1 slot.", 3600);
        return false;
    }
    if (!JobMain_HasWeightRoom(playerid, JOB_ITEM_MINYAK_SAWIT, 2, JOB_ITEM_TANDAN_SAWIT, 2)) return false;
    return JobMain_BeginProgress(playerid, JOB3B_ACT_SAWIT_PROCESS, procIdx,
        "Memeras & Mengemas Minyak Sawit...", 3800, "BD_FIRE", "wash_up", "Perkebunan Sawit");
}

// --- C. PEKERJA MINYAK (JOB_OILMAN = 6) ---
stock bool:JobOil_TryPump(playerid, wellIdx)
{
    if (!JobMain_CheckReady(playerid, JOB_OILMAN, "Pekerja Minyak")) return false;
    if (wellIdx < 0 || wellIdx >= JOB_OIL_WELL_COUNT) return false;
    if (!IsPlayerInRangeOfPoint(playerid, 5.0,
        gOilWellCoords[wellIdx][0], gOilWellCoords[wellIdx][1], gOilWellCoords[wellIdx][2]))
    {
        Hud_Notify(playerid, "warning", "Pekerja Minyak", "Mendekatlah ke sumur pompa minyak.", 3000);
        return false;
    }
    if (gOilNodeCd[playerid][wellIdx] > 0)
    {
        static msg[96];
        format(msg, sizeof(msg), "Tekanan sumur ini sedang pulih (%d detik). Gunakan sumur pompa di sebelahnya.", gOilNodeCd[playerid][wellIdx]);
        Hud_Notify(playerid, "info", "Pekerja Minyak", msg, 3200);
        return false;
    }
    if (!JobMain_HasWeightRoom(playerid, JOB_ITEM_MINYAK_MENTAH, 2)) return false;
    return JobMain_BeginProgress(playerid, JOB3B_ACT_OIL_PUMP, wellIdx,
        "Memompa Minyak Bumi Mentah...", 3800, "BOMBER", "BOM_Plant", "Pekerja Minyak");
}

stock bool:JobOil_TryRefine(playerid)
{
    if (!JobMain_CheckReady(playerid, JOB_OILMAN, "Pekerja Minyak")) return false;
    if (!IsPlayerInRangeOfPoint(playerid, 5.2, JOB_OIL_REFINERY_X, JOB_OIL_REFINERY_Y, JOB_OIL_REFINERY_Z))
    {
        Hud_Notify(playerid, "warning", "Pekerja Minyak", "Berdirilah di dekat tangki Penyulingan Minyak.", 3000);
        return false;
    }
    if (Inv_FindSlotWithItem(playerid, JOB_ITEM_MINYAK_MENTAH, 2) == -1)
    {
        Hud_Notify(playerid, "warning", "Penyulingan Minyak", "Anda membutuhkan minimal 2x Minyak Mentah dalam 1 slot.", 3600);
        return false;
    }
    if (!JobMain_HasWeightRoom(playerid, JOB_ITEM_PETROL_OLAHAN, 2, JOB_ITEM_MINYAK_MENTAH, 2)) return false;
    return JobMain_BeginProgress(playerid, JOB3B_ACT_OIL_REFINE, 0,
        "Menyuling Minyak Mentah -> Petrol...", 4000, "BD_FIRE", "wash_up", "Pekerja Minyak");
}

stock bool:JobOil_TryMixGas(playerid)
{
    if (!JobMain_CheckReady(playerid, JOB_OILMAN, "Pekerja Minyak")) return false;
    if (!IsPlayerInRangeOfPoint(playerid, 5.2, JOB_OIL_MIXING_X, JOB_OIL_MIXING_Y, JOB_OIL_MIXING_Z))
    {
        Hud_Notify(playerid, "warning", "Pekerja Minyak", "Berdirilah di dekat Kilang Gas Industri.", 3000);
        return false;
    }
    if (Inv_FindSlotWithItem(playerid, JOB_ITEM_PETROL_OLAHAN, 2) == -1)
    {
        Hud_Notify(playerid, "warning", "Kilang Gas", "Anda membutuhkan minimal 2x Petrol Olahan dalam 1 slot.", 3600);
        return false;
    }
    if (!JobMain_HasWeightRoom(playerid, JOB_ITEM_GAS_TABUNG, 2, JOB_ITEM_PETROL_OLAHAN, 2)) return false;
    return JobMain_BeginProgress(playerid, JOB3B_ACT_OIL_MIX, 0,
        "Mengisi Tabung Gas Industri...", 4200, "BD_FIRE", "wash_up", "Pekerja Minyak");
}

// --- D. PENJAHIT / TAILOR (JOB_TAILOR = 8) ---
stock bool:JobTailor_TrySpin(playerid, spinIdx)
{
    if (!JobMain_CheckReady(playerid, JOB_TAILOR, "Penjahit")) return false;
    if (spinIdx < 0 || spinIdx >= JOB_TAILOR_SPIN_COUNT) return false;
    if (!IsPlayerInRangeOfPoint(playerid, 4.2,
        gTailorSpinCoords[spinIdx][0], gTailorSpinCoords[spinIdx][1], gTailorSpinCoords[spinIdx][2]))
    {
        Hud_Notify(playerid, "warning", "Penjahit", "Berdirilah di depan Mesin Pintal Benang.", 3000);
        return false;
    }
    if (!JobMain_HasWeightRoom(playerid, JOB_ITEM_BENANG, 2)) return false;
    return JobMain_BeginProgress(playerid, JOB3B_ACT_TAILOR_SPIN, spinIdx,
        "Memintal Serat Menjadi Gulungan Benang...", 3300, "BD_FIRE", "wash_up", "Penjahit");
}

stock bool:JobTailor_TryWeave(playerid, sewIdx)
{
    if (!JobMain_CheckReady(playerid, JOB_TAILOR, "Penjahit")) return false;
    if (sewIdx < 0 || sewIdx >= JOB_TAILOR_SEW_COUNT) return false;
    if (!IsPlayerInRangeOfPoint(playerid, 4.2,
        gTailorSewCoords[sewIdx][0], gTailorSewCoords[sewIdx][1], gTailorSewCoords[sewIdx][2]))
    {
        Hud_Notify(playerid, "warning", "Penjahit", "Berdirilah di depan Meja Tenun & Jahit.", 3000);
        return false;
    }
    if (Inv_FindSlotWithItem(playerid, JOB_ITEM_BENANG, 2) == -1)
    {
        Hud_Notify(playerid, "warning", "Meja Tenun", "Anda membutuhkan minimal 2x Gulungan Benang dalam 1 slot.", 3600);
        return false;
    }
    if (!JobMain_HasWeightRoom(playerid, JOB_ITEM_KAIN, 2, JOB_ITEM_BENANG, 2)) return false;
    return JobMain_BeginProgress(playerid, JOB3B_ACT_TAILOR_WEAVE, sewIdx,
        "Menenun Benang Menjadi Lembaran Kain...", 3500, "BD_FIRE", "wash_up", "Penjahit");
}

stock bool:JobTailor_TrySew(playerid, sewIdx)
{
    if (!JobMain_CheckReady(playerid, JOB_TAILOR, "Penjahit")) return false;
    if (sewIdx < 0 || sewIdx >= JOB_TAILOR_SEW_COUNT) return false;
    if (!IsPlayerInRangeOfPoint(playerid, 4.2,
        gTailorSewCoords[sewIdx][0], gTailorSewCoords[sewIdx][1], gTailorSewCoords[sewIdx][2]))
    {
        Hud_Notify(playerid, "warning", "Penjahit", "Berdirilah di depan Meja Tenun & Jahit.", 3000);
        return false;
    }
    if (Inv_FindSlotWithItem(playerid, JOB_ITEM_KAIN, 2) == -1)
    {
        Hud_Notify(playerid, "warning", "Meja Jahit", "Anda membutuhkan minimal 2x Lembaran Kain dalam 1 slot.", 3600);
        return false;
    }
    if (!JobMain_HasWeightRoom(playerid, JOB_ITEM_PAKAIAN_JADI, 2, JOB_ITEM_KAIN, 2)) return false;
    return JobMain_BeginProgress(playerid, JOB3B_ACT_TAILOR_SEW, sewIdx,
        "Menjahit Pakaian Jadi...", 3800, "BD_FIRE", "wash_up", "Penjahit");
}

// --- E. PETERNAK SUSU / MILKER (JOB_MILKER = 9) ---
stock bool:JobMilker_TryMilk(playerid, cowIdx)
{
    if (!JobMain_CheckReady(playerid, JOB_MILKER, "Peternak Susu")) return false;
    if (cowIdx < 0 || cowIdx >= JOB_MILKER_COW_COUNT) return false;
    if (!IsPlayerInRangeOfPoint(playerid, 4.8,
        gMilkerCowCoords[cowIdx][0], gMilkerCowCoords[cowIdx][1], gMilkerCowCoords[cowIdx][2]))
    {
        Hud_Notify(playerid, "warning", "Peternak Susu", "Mendekatlah ke sapi perah terlebih dahulu.", 3000);
        return false;
    }
    if (gMilkerNodeCd[playerid][cowIdx] > 0)
    {
        static msg[96];
        format(msg, sizeof(msg), "Sapi ini baru saja diperah. Tunggu %d detik atau perah sapi lainnya.", gMilkerNodeCd[playerid][cowIdx]);
        Hud_Notify(playerid, "info", "Peternak Susu", msg, 3200);
        return false;
    }
    if (!JobMain_HasWeightRoom(playerid, JOB_ITEM_SUSU_SEGAR, 2)) return false;
    return JobMain_BeginProgress(playerid, JOB3B_ACT_MILKER_MILK, cowIdx,
        "Memerah Susu Sapi Segar...", 3600, "BOMBER", "BOM_Plant", "Peternak Susu");
}

stock bool:JobMilker_TryPasteurize(playerid)
{
    if (!JobMain_CheckReady(playerid, JOB_MILKER, "Peternak Susu")) return false;
    if (!IsPlayerInRangeOfPoint(playerid, 5.2, JOB_MILKER_PROC_X, JOB_MILKER_PROC_Y, JOB_MILKER_PROC_Z))
    {
        Hud_Notify(playerid, "warning", "Peternak Susu", "Berdirilah di dekat Pengolahan Susu Blueberry.", 3000);
        return false;
    }
    if (Inv_FindSlotWithItem(playerid, JOB_ITEM_SUSU_SEGAR, 2) == -1)
    {
        Hud_Notify(playerid, "warning", "Pasteurisasi Susu", "Anda membutuhkan minimal 2x Susu Segar dalam 1 slot.", 3600);
        return false;
    }
    if (!JobMain_HasWeightRoom(playerid, JOB_ITEM_SUSU_MURNI, 2, JOB_ITEM_SUSU_SEGAR, 2)) return false;
    return JobMain_BeginProgress(playerid, JOB3B_ACT_MILKER_PASTEUR, 0,
        "Mempasteurisasi Susu Murni...", 3600, "BD_FIRE", "wash_up", "Peternak Susu");
}

stock bool:JobMilker_TryPackMilk(playerid)
{
    if (!JobMain_CheckReady(playerid, JOB_MILKER, "Peternak Susu")) return false;
    if (!IsPlayerInRangeOfPoint(playerid, 5.2, JOB_MILKER_PROC_X, JOB_MILKER_PROC_Y, JOB_MILKER_PROC_Z))
    {
        Hud_Notify(playerid, "warning", "Peternak Susu", "Berdirilah di dekat Pengolahan Susu Blueberry.", 3000);
        return false;
    }
    if (Inv_FindSlotWithItem(playerid, JOB_ITEM_SUSU_MURNI, 2) == -1)
    {
        Hud_Notify(playerid, "warning", "Pengemasan Susu", "Anda membutuhkan minimal 2x Susu Murni dalam 1 slot.", 3600);
        return false;
    }
    if (!JobMain_HasWeightRoom(playerid, JOB_ITEM_SUSU_OLAHAN, 2, JOB_ITEM_SUSU_MURNI, 2)) return false;
    return JobMain_BeginProgress(playerid, JOB3B_ACT_MILKER_PACK, 0,
        "Mengemas Susu Olahan Higienis...", 3800, "BD_FIRE", "wash_up", "Peternak Susu");
}

// -----------------------------------------------------------------------------
// 5. CALLBACK PENYELESAIAN PROGRESS BAR & GRANT/CONSUME ATOMIK
// -----------------------------------------------------------------------------

public OnJob3bProgressDone(playerid, seq, actCode)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS || !IsPlayerConnected(playerid)) return 1;
    if (!gPlayer[playerid][pLoggedIn] || gJobPlayer[playerid][jpSessionSeq] != seq) return 1;

    new nodeIdx = gJob3bNode[playerid];
    new curAct = gJob3bAct[playerid];
    gJob3bAct[playerid] = JOB3B_ACT_NONE;
    gJob3bNode[playerid] = -1;
    ClearAnimations(playerid, SYNC_ALL);
    Hud_StopProgress(playerid, false);

    if (curAct == JOB3B_ACT_NONE || curAct != actCode || gPlayer[playerid][pKnockedDown]) return 1;

    switch (actCode)
    {
        case JOB3B_ACT_BUTCHER_CATCH:
        {
            if (nodeIdx >= 0 && nodeIdx < JOB_BUTCHER_CHICKEN_COUNT)
            {
                gButcherNodeCd[playerid][nodeIdx] = JOB_MAIN_NODE_COOLDOWN_SEC;
            }
            Inv_JobGrantItem(playerid, JOB_ITEM_AYAM_HIDUP, 2, "Tangkap Ayam Ternak", "OnJob3bSimpleGrantDone", actCode);
        }
        case JOB3B_ACT_BUTCHER_CUT:
        {
            new slot = Inv_FindSlotWithItem(playerid, JOB_ITEM_AYAM_HIDUP, 1);
            if (slot == -1)
            {
                Hud_Notify(playerid, "warning", "Meja Potong Ayam", "Ayam Hidup di tas tidak lagi mencukupi.", 3200);
                return 1;
            }
            Inv_JobConsumeItem(playerid, slot, JOB_ITEM_AYAM_HIDUP, 1, "Potong Ayam Hidup", "OnJob3bConsumeDone", actCode);
        }
        case JOB3B_ACT_BUTCHER_PACK:
        {
            new slot = Inv_FindSlotWithItem(playerid, JOB_ITEM_AYAM_POTONG, 1);
            if (slot == -1)
            {
                Hud_Notify(playerid, "warning", "Meja Kemas Ayam", "Ayam Potong di tas tidak lagi mencukupi.", 3200);
                return 1;
            }
            Inv_JobConsumeItem(playerid, slot, JOB_ITEM_AYAM_POTONG, 1, "Kemas Daging Ayam", "OnJob3bConsumeDone", actCode);
        }
        case JOB3B_ACT_SAWIT_HARVEST:
        {
            if (nodeIdx >= 0 && nodeIdx < JOB_SAWIT_TREE_COUNT)
            {
                gSawitNodeCd[playerid][nodeIdx] = JOB_MAIN_NODE_COOLDOWN_SEC;
            }
            Inv_JobGrantItem(playerid, JOB_ITEM_TANDAN_SAWIT, 2, "Panen Tandan Sawit", "OnJob3bSimpleGrantDone", actCode);
        }
        case JOB3B_ACT_SAWIT_PROCESS:
        {
            new slot = Inv_FindSlotWithItem(playerid, JOB_ITEM_TANDAN_SAWIT, 2);
            if (slot == -1)
            {
                Hud_Notify(playerid, "warning", "Pengolahan Sawit", "Tandan Buah Sawit di tas tidak mencukupi.", 3200);
                return 1;
            }
            Inv_JobConsumeItem(playerid, slot, JOB_ITEM_TANDAN_SAWIT, 2, "Olah Tandan Sawit", "OnJob3bConsumeDone", actCode);
        }
        case JOB3B_ACT_OIL_PUMP:
        {
            if (nodeIdx >= 0 && nodeIdx < JOB_OIL_WELL_COUNT)
            {
                gOilNodeCd[playerid][nodeIdx] = JOB_MAIN_NODE_COOLDOWN_SEC;
            }
            Inv_JobGrantItem(playerid, JOB_ITEM_MINYAK_MENTAH, 2, "Pompa Sumur Minyak", "OnJob3bSimpleGrantDone", actCode);
        }
        case JOB3B_ACT_OIL_REFINE:
        {
            new slot = Inv_FindSlotWithItem(playerid, JOB_ITEM_MINYAK_MENTAH, 2);
            if (slot == -1)
            {
                Hud_Notify(playerid, "warning", "Penyulingan Minyak", "Minyak Mentah di tas tidak mencukupi.", 3200);
                return 1;
            }
            Inv_JobConsumeItem(playerid, slot, JOB_ITEM_MINYAK_MENTAH, 2, "Suling Minyak Mentah", "OnJob3bConsumeDone", actCode);
        }
        case JOB3B_ACT_OIL_MIX:
        {
            new slot = Inv_FindSlotWithItem(playerid, JOB_ITEM_PETROL_OLAHAN, 2);
            if (slot == -1)
            {
                Hud_Notify(playerid, "warning", "Kilang Gas", "Petrol Olahan di tas tidak mencukupi.", 3200);
                return 1;
            }
            Inv_JobConsumeItem(playerid, slot, JOB_ITEM_PETROL_OLAHAN, 2, "Isi Tabung Gas Industri", "OnJob3bConsumeDone", actCode);
        }
        case JOB3B_ACT_TAILOR_SPIN:
        {
            Inv_JobGrantItem(playerid, JOB_ITEM_BENANG, 2, "Pintal Benang Tekstil", "OnJob3bSimpleGrantDone", actCode);
        }
        case JOB3B_ACT_TAILOR_WEAVE:
        {
            new slot = Inv_FindSlotWithItem(playerid, JOB_ITEM_BENANG, 2);
            if (slot == -1)
            {
                Hud_Notify(playerid, "warning", "Meja Tenun", "Gulungan Benang di tas tidak mencukupi.", 3200);
                return 1;
            }
            Inv_JobConsumeItem(playerid, slot, JOB_ITEM_BENANG, 2, "Tenun Lembaran Kain", "OnJob3bConsumeDone", actCode);
        }
        case JOB3B_ACT_TAILOR_SEW:
        {
            new slot = Inv_FindSlotWithItem(playerid, JOB_ITEM_KAIN, 2);
            if (slot == -1)
            {
                Hud_Notify(playerid, "warning", "Meja Jahit", "Lembaran Kain di tas tidak mencukupi.", 3200);
                return 1;
            }
            Inv_JobConsumeItem(playerid, slot, JOB_ITEM_KAIN, 2, "Jahit Pakaian Jadi", "OnJob3bConsumeDone", actCode);
        }
        case JOB3B_ACT_MILKER_MILK:
        {
            if (nodeIdx >= 0 && nodeIdx < JOB_MILKER_COW_COUNT)
            {
                gMilkerNodeCd[playerid][nodeIdx] = JOB_MAIN_NODE_COOLDOWN_SEC;
            }
            Inv_JobGrantItem(playerid, JOB_ITEM_SUSU_SEGAR, 2, "Perah Susu Sapi", "OnJob3bSimpleGrantDone", actCode);
        }
        case JOB3B_ACT_MILKER_PASTEUR:
        {
            new slot = Inv_FindSlotWithItem(playerid, JOB_ITEM_SUSU_SEGAR, 2);
            if (slot == -1)
            {
                Hud_Notify(playerid, "warning", "Pasteurisasi Susu", "Susu Segar di tas tidak mencukupi.", 3200);
                return 1;
            }
            Inv_JobConsumeItem(playerid, slot, JOB_ITEM_SUSU_SEGAR, 2, "Pasteurisasi Susu", "OnJob3bConsumeDone", actCode);
        }
        case JOB3B_ACT_MILKER_PACK:
        {
            new slot = Inv_FindSlotWithItem(playerid, JOB_ITEM_SUSU_MURNI, 2);
            if (slot == -1)
            {
                Hud_Notify(playerid, "warning", "Pengemasan Susu", "Susu Murni di tas tidak mencukupi.", 3200);
                return 1;
            }
            Inv_JobConsumeItem(playerid, slot, JOB_ITEM_SUSU_MURNI, 2, "Kemas Susu Olahan", "OnJob3bConsumeDone", actCode);
        }
    }
    return 1;
}

public OnJob3bConsumeDone(charId, playerid, ok, extraArg)
{
    #pragma unused charId
    if (ok != 1 || playerid == INVALID_PLAYER_ID || !IsPlayerConnected(playerid) || !gPlayer[playerid][pLoggedIn])
    {
        if (playerid != INVALID_PLAYER_ID && IsPlayerConnected(playerid))
        {
            Hud_Notify(playerid, "error", "Pekerjaan", "Gagal memproses bahan di tas. Silakan coba lagi.", 3200);
        }
        return 1;
    }

    switch (extraArg)
    {
        case JOB3B_ACT_BUTCHER_CUT:
            Inv_JobGrantItem(playerid, JOB_ITEM_AYAM_POTONG, 1, "Hasil Potong Ayam", "OnJobButcherCutGrantDone", 0);
        case JOB3B_ACT_BUTCHER_PACK:
            Inv_JobGrantItem(playerid, JOB_ITEM_AYAM_KEMAS, 2, "Hasil Kemas Ayam", "OnJob3bSimpleGrantDone", extraArg);
        case JOB3B_ACT_SAWIT_PROCESS:
            Inv_JobGrantItem(playerid, JOB_ITEM_MINYAK_SAWIT, 2, "Hasil Olah Sawit", "OnJob3bSimpleGrantDone", extraArg);
        case JOB3B_ACT_OIL_REFINE:
            Inv_JobGrantItem(playerid, JOB_ITEM_PETROL_OLAHAN, 2, "Hasil Suling Minyak", "OnJob3bSimpleGrantDone", extraArg);
        case JOB3B_ACT_OIL_MIX:
            Inv_JobGrantItem(playerid, JOB_ITEM_GAS_TABUNG, 2, "Hasil Kilang Gas", "OnJob3bSimpleGrantDone", extraArg);
        case JOB3B_ACT_TAILOR_WEAVE:
            Inv_JobGrantItem(playerid, JOB_ITEM_KAIN, 2, "Hasil Tenun Kain", "OnJob3bSimpleGrantDone", extraArg);
        case JOB3B_ACT_TAILOR_SEW:
            Inv_JobGrantItem(playerid, JOB_ITEM_PAKAIAN_JADI, 2, "Hasil Jahit Pakaian", "OnJob3bSimpleGrantDone", extraArg);
        case JOB3B_ACT_MILKER_PASTEUR:
            Inv_JobGrantItem(playerid, JOB_ITEM_SUSU_MURNI, 2, "Hasil Pasteurisasi Susu", "OnJob3bSimpleGrantDone", extraArg);
        case JOB3B_ACT_MILKER_PACK:
            Inv_JobGrantItem(playerid, JOB_ITEM_SUSU_OLAHAN, 2, "Hasil Kemas Susu", "OnJob3bSimpleGrantDone", extraArg);
    }
    return 1;
}

public OnJobButcherCutGrantDone(charId, playerid, ok, extraArg)
{
    #pragma unused charId, extraArg
    if (ok != 1 || playerid == INVALID_PLAYER_ID || !IsPlayerConnected(playerid) || !gPlayer[playerid][pLoggedIn]) return 1;

    JobWorker_AddExp(playerid, 2);
    // Berikan bonus sampingan 1x Bulu Ayam secara sekuensial (aman single-flight!) bila berat tas masih muat
    if (Inv_CalcPlayerWeight(playerid) + gItemCatalog[JOB_ITEM_BULU_AYAM][eItemWeightGram] <= INV_MAX_WEIGHT_GRAM)
    {
        Inv_JobGrantItem(playerid, JOB_ITEM_BULU_AYAM, 1, "Bulu Sampingan Potong Ayam", "OnJobButcherFeatherDone", 0);
    }
    else
    {
        Hud_Notify(playerid, "success", "Pabrik Ayam", "Berhasil memotong +1x Ayam Potong! Lanjut kemas di Meja Kemas.", 3600);
    }
    return 1;
}

public OnJobButcherFeatherDone(charId, playerid, ok, extraArg)
{
    #pragma unused charId, extraArg
    if (playerid == INVALID_PLAYER_ID || !IsPlayerConnected(playerid)) return 1;
    if (ok == 1)
        Hud_Notify(playerid, "success", "Pabrik Ayam", "Diterima +1x Ayam Potong & +1x Bulu Ayam! Kemas di Meja Kemas Ayam.", 3600);
    else
        Hud_Notify(playerid, "success", "Pabrik Ayam", "Diterima +1x Ayam Potong! Lanjut kemas di Meja Kemas Ayam.", 3600);
    return 1;
}

public OnJob3bSimpleGrantDone(charId, playerid, ok, extraArg)
{
    #pragma unused charId
    if (playerid == INVALID_PLAYER_ID || !IsPlayerConnected(playerid) || !gPlayer[playerid][pLoggedIn]) return 1;
    if (ok != 1)
    {
        Hud_Notify(playerid, "warning", "Tas Penuh", "Tidak dapat menyimpan hasil kerja ke tas (slot/berat penuh).", 3600);
        return 1;
    }

    switch (extraArg)
    {
        case JOB3B_ACT_BUTCHER_CATCH:
        {
            JobWorker_AddExp(playerid, 2);
            Hud_Notify(playerid, "success", "Pabrik Ayam", "Tertangkap +2x Ayam Hidup! Bawa ke Pabrik Potong Ayam.", 3500);
        }
        case JOB3B_ACT_BUTCHER_PACK:
        {
            JobWorker_AddExp(playerid, 3);
            Hud_Notify(playerid, "success", "Pabrik Ayam", "Dikemas +2x Ayam Kemas! Jual di Pasar Ayam Kemas (#4).", 3800);
        }
        case JOB3B_ACT_SAWIT_HARVEST:
        {
            JobWorker_AddExp(playerid, 2);
            Hud_Notify(playerid, "success", "Perkebunan Sawit", "Terpanen +2x Tandan Buah Sawit! Olah di Mesin Pengolahan Sawit.", 3500);
        }
        case JOB3B_ACT_SAWIT_PROCESS:
        {
            JobWorker_AddExp(playerid, 3);
            Hud_Notify(playerid, "success", "Perkebunan Sawit", "Diolah +2x Minyak Sawit Kemas! Jual di Pasar Kota (#2 / #5 / #7).", 3800);
        }
        case JOB3B_ACT_OIL_PUMP:
        {
            JobWorker_AddExp(playerid, 2);
            Hud_Notify(playerid, "success", "Pekerja Minyak", "Terpompa +2x Minyak Mentah! Suling di Penyulingan Minyak.", 3500);
        }
        case JOB3B_ACT_OIL_REFINE:
        {
            JobWorker_AddExp(playerid, 3);
            Hud_Notify(playerid, "success", "Pekerja Minyak", "Disuling +2x Petrol Olahan! Jual di Pasar Gas (#7) atau olah di Kilang Gas.", 3800);
        }
        case JOB3B_ACT_OIL_MIX:
        {
            JobWorker_AddExp(playerid, 4);
            Hud_Notify(playerid, "success", "Pekerja Minyak", "Terisi +2x Tabung Gas Industri! Jual harga tinggi di Pasar Gas Kota (#7).", 3800);
        }
        case JOB3B_ACT_TAILOR_SPIN:
        {
            JobWorker_AddExp(playerid, 2);
            Hud_Notify(playerid, "success", "Penjahit", "Terpintal +2x Gulungan Benang! Tenun menjadi kain di Meja Tenun.", 3500);
        }
        case JOB3B_ACT_TAILOR_WEAVE:
        {
            JobWorker_AddExp(playerid, 2);
            Hud_Notify(playerid, "success", "Penjahit", "Ditenun +2x Lembaran Kain! Jahit menjadi pakaian di Meja Jahit.", 3500);
        }
        case JOB3B_ACT_TAILOR_SEW:
        {
            JobWorker_AddExp(playerid, 4);
            Hud_Notify(playerid, "success", "Penjahit", "Selesai menjahit +2x Pakaian Jadi! Jual di Pasar Pakaian (#1).", 3800);
        }
        case JOB3B_ACT_MILKER_MILK:
        {
            JobWorker_AddExp(playerid, 2);
            Hud_Notify(playerid, "success", "Peternak Susu", "Diperah +2x Susu Segar! Olah di Pengolahan Susu Blueberry.", 3500);
        }
        case JOB3B_ACT_MILKER_PASTEUR:
        {
            JobWorker_AddExp(playerid, 3);
            Hud_Notify(playerid, "success", "Peternak Susu", "Dipasteurisasi +2x Susu Murni! Kemas menjadi Susu Olahan atau jual di Pasar (#5).", 3600);
        }
        case JOB3B_ACT_MILKER_PACK:
        {
            JobWorker_AddExp(playerid, 4);
            Hud_Notify(playerid, "success", "Peternak Susu", "Dikemas +2x Susu Olahan Kemas! Jual di Pasar Susu Olahan (#5).", 3800);
        }
    }
    return 1;
}

// -----------------------------------------------------------------------------
// 6. TRUK KARGO / HAULING (JOB_HAULING = 7, Roadtrain 515 + Trailer 584/450)
// -----------------------------------------------------------------------------

static stock JobHaul_SpawnTrailer(playerid, trailerModel, Float:x, Float:y, Float:z, Float:a, const plate[])
{
    new trId = CreateVehicle(trailerModel, x, y, z + 0.35, a, 1, 1, -1, false);
    if (trId == INVALID_VEHICLE_ID || trId <= 0 || trId >= MAX_VEHICLES)
    {
        return INVALID_VEHICLE_ID;
    }
    LinkVehicleToInterior(trId, 0);
    SetVehicleVirtualWorld(trId, 0);
    if (plate[0] != '\0') SetVehicleNumberPlate(trId, plate);

    Veh_ClearRuntime(trId);
    gVehRuntime[trId][vrActive] = true;
    Veh_TrackActive(trId);
    gVehRuntime[trId][vrType] = VEH_TYPE_JOB;
    gVehRuntime[trId][vrOwnerCharId] = gPlayer[playerid][pCharId];
    gVehRuntime[trId][vrOwnerPid] = playerid;
    gVehRuntime[trId][vrModel] = trailerModel;
    format(gVehRuntime[trId][vrPlate], 17, "%s", plate);
    gVehRuntime[trId][vrFuel] = 100;
    gVehRuntime[trId][vrLocked] = false;
    return trId;
}

stock bool:JobHauling_Start(playerid, cargoKind)
{
    if (!IsPlayerConnected(playerid) || !gPlayer[playerid][pLoggedIn]) return false;
    if (gPlayer[playerid][pJobId] != JOB_HAULING)
    {
        Hud_Notify(playerid, "warning", "Truk Kargo", "Daftar profesi Truk Kargo di Kantor Disnaker terlebih dahulu.", 4000);
        return false;
    }
    if (gHaulActive[playerid])
    {
        Hud_Notify(playerid, "warning", "Truk Kargo", "Anda masih memiliki kontrak kargo aktif. Selesaikan atau pilih Batalkan Kontrak.", 3800);
        return false;
    }
    if (gJobPlayer[playerid][jpBusActive] || gJobPlayer[playerid][jpDelivActive] || gJobPlayer[playerid][jpSideActive])
    {
        Hud_Notify(playerid, "warning", "Truk Kargo", "Selesaikan shift kendaraan kerja aktif Anda terlebih dahulu.", 3800);
        return false;
    }
    if (GetPlayerState(playerid) != PLAYER_STATE_ONFOOT || gPlayer[playerid][pKnockedDown])
    {
        Hud_Notify(playerid, "warning", "Truk Kargo", "Turun dari kendaraan di hadapan Mandor Kargo terlebih dahulu.", 3500);
        return false;
    }
    if (!IsPlayerInRangeOfPoint(playerid, 6.5, JOB_HAULING_FOREMAN_X, JOB_HAULING_FOREMAN_Y, JOB_HAULING_FOREMAN_Z))
    {
        Hud_Notify(playerid, "warning", "Truk Kargo", "Datangi Mandor Kargo di Dermaga Easter Basin SF terlebih dahulu.", 3800);
        return false;
    }

    // Pilih rute sesuai jenis kontrak (1 = BBM Tanker [0..2], 2 = Logistik Kontainer [3..5])
    new baseIdx = (cargoKind == 1) ? 0 : 3;
    new rIdx = baseIdx + random(3);
    new trModel = (cargoKind == 1) ? JOB_HAULING_TRAILER_FUEL : JOB_HAULING_TRAILER_CARGO;

    // Posisi trailer 11.0m lurus di belakang Roadtrain sesuai sudut hadap
    new Float:trX = JOB_HAULING_SPAWN_X + (11.0 * floatsin(JOB_HAULING_SPAWN_A, degrees));
    new Float:trY = JOB_HAULING_SPAWN_Y - (11.0 * floatcos(JOB_HAULING_SPAWN_A, degrees));

    new trVid = JobHaul_SpawnTrailer(playerid, trModel, trX, trY, JOB_HAULING_SPAWN_Z, JOB_HAULING_SPAWN_A, "KARGO-TR");
    if (trVid == INVALID_VEHICLE_ID)
    {
        Hud_Notify(playerid, "error", "Truk Kargo", "Gagal menyiapkan trailer kargo. Coba sesaat lagi.", 3800);
        return false;
    }

    new truckVid = Veh_SpawnJobVehicle(
        playerid, JOB_HAULING_TRUCK_MODEL,
        JOB_HAULING_SPAWN_X, JOB_HAULING_SPAWN_Y, JOB_HAULING_SPAWN_Z, JOB_HAULING_SPAWN_A,
        (cargoKind == 1) ? 3 : 0, 1, "KARGO-KI"
    );
    if (truckVid == INVALID_VEHICLE_ID)
    {
        JobMain_DestroyHaulVehicle(trVid);
        Hud_Notify(playerid, "error", "Truk Kargo", "Gagal menyiapkan unit Roadtrain. Coba sesaat lagi.", 3800);
        return false;
    }

    gHaulActive[playerid] = true;
    gHaulStage[playerid] = 1;
    gHaulRouteIdx[playerid] = rIdx;
    gHaulCargoKind[playerid] = (cargoKind == 1) ? 1 : 2;
    gHaulTruckVid[playerid] = truckVid;
    gHaulTrailerVid[playerid] = trVid;
    gHaulExitSec[playerid] = 0;
    gHaulDetachSec[playerid] = 0;
    gHaulVehOwner[truckVid] = playerid;
    gHaulVehOwner[trVid] = playerid;

    AttachTrailerToVehicle(trVid, truckVid);
    if (gHaulAttachTimer[playerid] != -1) KillTimer(gHaulAttachTimer[playerid]);
    gHaulAttachTimer[playerid] = SetTimerEx("OnJobHaulAttachTick", 450, false, "ii", playerid, gJobPlayer[playerid][jpSessionSeq]);

    Minimap_SetJobCheckpoint(playerid,
        gHaulRoutes[rIdx][hrPosX], gHaulRoutes[rIdx][hrPosY], gHaulRoutes[rIdx][hrPosZ],
        JOB_HAULING_CP_RADIUS);

    static msg[160];
    format(msg, sizeof(msg), "Kontrak %s dimulai! Bawa Roadtrain + Trailer ke %s (Upah $%d). Ikuti rute kuning!",
        (cargoKind == 1) ? "BBM Tanker" : "Kargo Logistik",
        gHaulRoutes[rIdx][hrDestName],
        gHaulRoutes[rIdx][hrReward]);
    Hud_Notify(playerid, "success", "Kontrak Kargo Aktif", msg, 5500);
    return true;
}

public OnJobHaulAttachTick(playerid, seq)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS) return 1;
    gHaulAttachTimer[playerid] = -1;
    if (!IsPlayerConnected(playerid) || !gHaulActive[playerid] || gJobPlayer[playerid][jpSessionSeq] != seq) return 1;

    new truckVid = gHaulTruckVid[playerid];
    new trVid = gHaulTrailerVid[playerid];
    if (truckVid != INVALID_VEHICLE_ID && trVid != INVALID_VEHICLE_ID
        && IsValidVehicle(truckVid) && IsValidVehicle(trVid))
    {
        AttachTrailerToVehicle(trVid, truckVid);
    }
    return 1;
}

public JobMain_CancelHauling(playerid, bool:silent)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS || !gHaulActive[playerid]) return 0;

    if (gHaulAttachTimer[playerid] != -1)
    {
        KillTimer(gHaulAttachTimer[playerid]);
        gHaulAttachTimer[playerid] = -1;
    }
    JobMain_DestroyHaulVehicle(gHaulTrailerVid[playerid]);
    JobMain_DestroyHaulVehicle(gHaulTruckVid[playerid]);

    gHaulActive[playerid] = false;
    gHaulStage[playerid] = 0;
    gHaulTruckVid[playerid] = INVALID_VEHICLE_ID;
    gHaulTrailerVid[playerid] = INVALID_VEHICLE_ID;
    gHaulExitSec[playerid] = 0;
    gHaulDetachSec[playerid] = 0;

    if (IsPlayerConnected(playerid))
    {
        TogglePlayerControllable(playerid, true);
        Hud_StopProgress(playerid, true);
        Minimap_ClearJobCheckpoint(playerid);
        if (!silent)
        {
            Hud_Notify(playerid, "info", "Truk Kargo", "Kontrak pengangkutan kargo dihentikan dan unit ditarik kembali ke depot.", 4200);
        }
    }
    return 1;
}

stock bool:JobHauling_IsActive(playerid)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS) return false;
    return gHaulActive[playerid];
}

forward JobHauling_IsActivePub(playerid);
public JobHauling_IsActivePub(playerid)
{
    return JobHauling_IsActive(playerid) ? 1 : 0;
}

stock bool:JobHauling_StopByPlayer(playerid)
{
    if (!gHaulActive[playerid])
    {
        Hud_Notify(playerid, "info", "Truk Kargo", "Anda tidak sedang menjalankan kontrak Truk Kargo.", 3200);
        return false;
    }
    JobMain_CancelHauling(playerid, false);
    return true;
}

public bool:JobMain_OnEnterCheckpoint(playerid)
{
    if (!gHaulActive[playerid]) return false;

    new truckVid = gHaulTruckVid[playerid];
    new trVid = gHaulTrailerVid[playerid];
    if (GetPlayerState(playerid) != PLAYER_STATE_DRIVER || GetPlayerVehicleID(playerid) != truckVid)
    {
        return false;
    }

    new rIdx = gHaulRouteIdx[playerid];
    if (gHaulStage[playerid] == 1)
    {
        if (!IsPlayerInRangeOfPoint(playerid, JOB_HAULING_CP_RADIUS + 4.5,
            gHaulRoutes[rIdx][hrPosX], gHaulRoutes[rIdx][hrPosY], gHaulRoutes[rIdx][hrPosZ]))
        {
            return false;
        }
        if (!IsTrailerAttachedToVehicle(truckVid) || GetVehicleTrailer(truckVid) != trVid)
        {
            Hud_Notify(playerid, "warning", "Trailer Terlepas", "Gandengkan kembali trailer kargo Anda sebelum melakukan pemuatan!", 4200);
            return true;
        }

        gHaulStage[playerid] = 2;
        Minimap_ClearJobCheckpoint(playerid);
        TogglePlayerControllable(playerid, false);
        if (!ProgressBar_Start(playerid, "Memuat Kargo ke Trailer...", 4000, "OnJobHaulLoadDone", gJobPlayer[playerid][jpSessionSeq], 0))
        {
            OnJobHaulLoadDone(playerid, gJobPlayer[playerid][jpSessionSeq], 0);
        }
        return true;
    }

    if (gHaulStage[playerid] == 3)
    {
        if (!IsPlayerInRangeOfPoint(playerid, JOB_HAULING_CP_RADIUS + 4.5,
            JOB_HAULING_RETURN_X, JOB_HAULING_RETURN_Y, JOB_HAULING_RETURN_Z))
        {
            return false;
        }
        if (!IsTrailerAttachedToVehicle(truckVid) || GetVehicleTrailer(truckVid) != trVid)
        {
            Hud_Notify(playerid, "warning", "Trailer Terlepas", "Trailer kargo harus tetap tergandeng untuk membongkar muatan di dermaga!", 4200);
            return true;
        }

        new reward = gHaulRoutes[rIdx][hrReward];
        static note[96];
        format(note, sizeof(note), "Kontrak Hauling %s", gHaulRoutes[rIdx][hrDestName]);

        JobMain_CancelHauling(playerid, true);

        new seq = gJobPlayer[playerid][jpSessionSeq];
        if (!Econ_Credit(playerid, ECON_WALLET_CASH, reward, "job_hauling", "PT Logistik Kargo SF", note, "OnJobHaulPayDone", seq))
        {
            Hud_Notify(playerid, "error", "Truk Kargo", "Pembayaran kontrak tertunda karena antrean transaksi sibuk.", 4000);
        }
        return true;
    }
    return false;
}

public OnJobHaulLoadDone(playerid, seq, unusedArg)
{
    #pragma unused unusedArg
    if (playerid < 0 || playerid >= MAX_PLAYERS || !IsPlayerConnected(playerid)) return 1;
    if (!gHaulActive[playerid] || gJobPlayer[playerid][jpSessionSeq] != seq) return 1;

    TogglePlayerControllable(playerid, true);
    Hud_StopProgress(playerid, false);
    gHaulStage[playerid] = 3;
    Minimap_SetJobCheckpoint(playerid, JOB_HAULING_RETURN_X, JOB_HAULING_RETURN_Y, JOB_HAULING_RETURN_Z, JOB_HAULING_CP_RADIUS);
    Hud_Notify(playerid, "success", "Muatan Penuh", "Kargo selesai dimuat! Antarkan trailer kembali ke Dermaga Bongkar SF (rute kuning).", 5000);
    return 1;
}

public OnJobHaulPayDone(charId, playerid, ok, extraArg)
{
    #pragma unused charId
    if (playerid == INVALID_PLAYER_ID || !IsPlayerConnected(playerid) || !gPlayer[playerid][pLoggedIn]) return 1;
    if (gJobPlayer[playerid][jpSessionSeq] != extraArg) return 1;

    if (ok == 1)
    {
        JobWorker_AddExp(playerid, 15);
        new rIdx = gHaulRouteIdx[playerid];
        new reward = (rIdx >= 0 && rIdx < JOB_HAULING_ROUTE_COUNT) ? gHaulRoutes[rIdx][hrReward] : 1750;
        static msg[144];
        format(msg, sizeof(msg), "Kontrak Kargo selesai! Anda menerima upah tunai $%d (+15 EXP Kerja).", reward);
        Hud_Notify(playerid, "success", "Gaji Truk Kargo", msg, 5500);
    }
    return 1;
}

public JobMain_OnPlayerStateChange(playerid, PLAYER_STATE:newstate, PLAYER_STATE:oldstate)
{
    if (newstate == PLAYER_STATE_DRIVER)
    {
        new vid = GetPlayerVehicleID(playerid);
        if (vid > 0 && vid < MAX_VEHICLES && gHaulVehOwner[vid] != INVALID_PLAYER_ID && gHaulVehOwner[vid] != playerid)
        {
            RemovePlayerFromVehicle(playerid);
            Hud_Notify(playerid, "warning", "Truk Kargo", "Unit Roadtrain ini sedang dikontrak oleh pengemudi kargo lain.", 3500);
            return 1;
        }
    }

    if (gHaulActive[playerid])
    {
        if (newstate == PLAYER_STATE_DRIVER && GetPlayerVehicleID(playerid) == gHaulTruckVid[playerid])
        {
            gHaulExitSec[playerid] = 0;
        }
        else if (oldstate == PLAYER_STATE_DRIVER)
        {
            gHaulExitSec[playerid] = JOB_HAULING_EXIT_SEC;
            Hud_Notify(playerid, "warning", "Truk Kargo", "Kembali ke kabin Roadtrain dalam 90 detik atau kontrak kargo dibatalkan!", 4500);
        }
    }
    return 1;
}

public bool:JobMain_OnVehicleDestroyed(vehicleid)
{
    if (vehicleid <= 0 || vehicleid >= MAX_VEHICLES) return false;
    new owner = gHaulVehOwner[vehicleid];
    if (owner != INVALID_PLAYER_ID && owner >= 0 && owner < MAX_PLAYERS && gHaulActive[owner])
    {
        if (gHaulTruckVid[owner] == vehicleid) gHaulTruckVid[owner] = INVALID_VEHICLE_ID;
        if (gHaulTrailerVid[owner] == vehicleid) gHaulTrailerVid[owner] = INVALID_VEHICLE_ID;
        gHaulVehOwner[vehicleid] = INVALID_PLAYER_ID;
        JobMain_CancelHauling(owner, true);
        if (IsPlayerConnected(owner))
        {
            Hud_Notify(owner, "error", "Truk Kargo", "Unit Roadtrain atau trailer kargo Anda hancur! Kontrak dibatalkan.", 4500);
        }
        return true;
    }
    return false;
}

public JobMain_OnSecondTick()
{
    for (new idx = 0; idx < gConnectedCount; idx++)
    {
        new p = gConnectedPlayers[idx];
        if (!IsPlayerConnected(p) || !gPlayer[p][pLoggedIn]) continue;

        for (new i = 0; i < JOB_BUTCHER_CHICKEN_COUNT; i++)
        {
            if (gButcherNodeCd[p][i] > 0) gButcherNodeCd[p][i]--;
        }
        for (new i = 0; i < JOB_SAWIT_TREE_COUNT; i++)
        {
            if (gSawitNodeCd[p][i] > 0) gSawitNodeCd[p][i]--;
        }
        for (new i = 0; i < JOB_OIL_WELL_COUNT; i++)
        {
            if (gOilNodeCd[p][i] > 0) gOilNodeCd[p][i]--;
        }
        for (new i = 0; i < JOB_MILKER_COW_COUNT; i++)
        {
            if (gMilkerNodeCd[p][i] > 0) gMilkerNodeCd[p][i]--;
        }

        if (gHaulActive[p])
        {
            if (gHaulExitSec[p] > 0)
            {
                gHaulExitSec[p]--;
                if (gHaulExitSec[p] <= 0)
                {
                    JobMain_CancelHauling(p, true);
                    Hud_Notify(p, "warning", "Truk Kargo", "Waktu kembali ke kabin Roadtrain habis (90 detik). Kontrak dibatalkan.", 4500);
                    continue;
                }
            }

            new truckVid = gHaulTruckVid[p];
            new trVid = gHaulTrailerVid[p];
            if (truckVid != INVALID_VEHICLE_ID && trVid != INVALID_VEHICLE_ID
                && IsValidVehicle(truckVid) && IsValidVehicle(trVid)
                && gHaulStage[p] != 2)
            {
                new bool:attached = (IsTrailerAttachedToVehicle(truckVid) && GetVehicleTrailer(truckVid) == trVid);
                if (!attached)
                {
                    if (gHaulDetachSec[p] == 0)
                    {
                        gHaulDetachSec[p] = JOB_HAULING_DETACH_SEC;
                        Hud_Notify(p, "warning", "Trailer Terlepas", "Trailer kargo terlepas! Sambungkan kembali dalam 35 detik.", 4200);
                    }
                    else
                    {
                        gHaulDetachSec[p]--;
                        if (gHaulDetachSec[p] <= 0)
                        {
                            JobMain_CancelHauling(p, true);
                            Hud_Notify(p, "error", "Truk Kargo", "Trailer kargo dibiarkan terlepas terlalu lama. Kontrak dibatalkan.", 4500);
                            continue;
                        }
                    }
                }
                else if (gHaulDetachSec[p] > 0)
                {
                    gHaulDetachSec[p] = 0;
                    Hud_Notify(p, "success", "Trailer Tersambung", "Trailer kargo berhasil digandeng kembali. Lanjutkan perjalanan!", 3200);
                }
            }
        }
    }
    return 1;
}

// -----------------------------------------------------------------------------
// 7. DETEKSI OX_TARGET (RAYCAST MESH FISIK & SURFACE HIT) + GF-UI HELP TEXT
// -----------------------------------------------------------------------------

public bool:JobMain_MatchChickenHit(Float:hx, Float:hy, Float:hz, &outIdx)
{
    new best = -1;
    new Float:bestD = 3.2;
    for (new i = 0; i < JOB_BUTCHER_CHICKEN_COUNT; i++)
    {
        new Float:d = JobMain_Dist3D(gButcherChickenCoords[i][0], gButcherChickenCoords[i][1], gButcherChickenCoords[i][2], hx, hy, hz);
        if (d < bestD) { bestD = d; best = i; }
    }
    if (best == -1) return false;
    outIdx = best;
    return true;
}

public bool:JobMain_MatchSawitModelHit(Float:hx, Float:hy, Float:hz, Float:ex, Float:ey, Float:ez, &outIdx)
{
    new best = -1;
    new Float:bestD = 7.5;
    for (new i = 0; i < JOB_SAWIT_TREE_COUNT; i++)
    {
        new Float:d1 = JobMain_Dist3D(gSawitTreeCoords[i][0], gSawitTreeCoords[i][1], gSawitTreeCoords[i][2], ex, ey, ez);
        new Float:d2 = JobMain_Dist3D(gSawitTreeCoords[i][0], gSawitTreeCoords[i][1], gSawitTreeCoords[i][2], hx, hy, hz);
        new Float:d = (d1 < d2) ? d1 : d2;
        if (d < bestD) { bestD = d; best = i; }
    }
    if (best == -1) return false;
    outIdx = best;
    return true;
}

public bool:JobMain_MatchCowHit(Float:hx, Float:hy, Float:hz, &outIdx)
{
    new best = -1;
    new Float:bestD = 4.2;
    for (new i = 0; i < JOB_MILKER_COW_COUNT; i++)
    {
        new Float:d = JobMain_Dist3D(gMilkerCowCoords[i][0], gMilkerCowCoords[i][1], gMilkerCowCoords[i][2], hx, hy, hz);
        if (d < bestD) { bestD = d; best = i; }
    }
    if (best == -1) return false;
    outIdx = best;
    return true;
}

public bool:JobMain_MatchSurfaceHit(playerid, pInt, pVw, Float:hx, Float:hy, Float:hz, &outZone, &outSub)
{
    if (pInt != 0 || pVw != 0) return false;

    for (new i = 0; i < JOB_BUTCHER_CUT_COUNT; i++)
    {
        if (JobMain_Dist3D(hx, hy, hz, gButcherCutCoords[i][0], gButcherCutCoords[i][1], gButcherCutCoords[i][2]) <= 2.6
            && IsPlayerInRangeOfPoint(playerid, 4.0, gButcherCutCoords[i][0], gButcherCutCoords[i][1], gButcherCutCoords[i][2]))
        {
            outZone = OXZONE_BUTCHER_CUT; outSub = i;
            return true;
        }
    }
    for (new i = 0; i < JOB_BUTCHER_PACK_COUNT; i++)
    {
        if (JobMain_Dist3D(hx, hy, hz, gButcherPackCoords[i][0], gButcherPackCoords[i][1], gButcherPackCoords[i][2]) <= 2.8
            && IsPlayerInRangeOfPoint(playerid, 4.0, gButcherPackCoords[i][0], gButcherPackCoords[i][1], gButcherPackCoords[i][2]))
        {
            outZone = OXZONE_BUTCHER_PACK; outSub = i;
            return true;
        }
    }
    for (new i = 0; i < JOB_SAWIT_PROC_COUNT; i++)
    {
        if (JobMain_Dist3D(hx, hy, hz, gSawitProcCoords[i][0], gSawitProcCoords[i][1], gSawitProcCoords[i][2]) <= 3.2
            && IsPlayerInRangeOfPoint(playerid, 4.6, gSawitProcCoords[i][0], gSawitProcCoords[i][1], gSawitProcCoords[i][2]))
        {
            outZone = OXZONE_SAWIT_PROC; outSub = i;
            return true;
        }
    }
    for (new i = 0; i < JOB_OIL_WELL_COUNT; i++)
    {
        if (JobMain_Dist3D(hx, hy, hz, gOilWellCoords[i][0], gOilWellCoords[i][1], gOilWellCoords[i][2]) <= 3.4
            && IsPlayerInRangeOfPoint(playerid, 4.8, gOilWellCoords[i][0], gOilWellCoords[i][1], gOilWellCoords[i][2]))
        {
            outZone = OXZONE_OIL_WELL; outSub = i;
            return true;
        }
    }
    if (JobMain_Dist3D(hx, hy, hz, JOB_OIL_REFINERY_X, JOB_OIL_REFINERY_Y, JOB_OIL_REFINERY_Z) <= 3.6
        && IsPlayerInRangeOfPoint(playerid, 5.0, JOB_OIL_REFINERY_X, JOB_OIL_REFINERY_Y, JOB_OIL_REFINERY_Z))
    {
        outZone = OXZONE_OIL_REFINERY; outSub = 0;
        return true;
    }
    if (JobMain_Dist3D(hx, hy, hz, JOB_OIL_MIXING_X, JOB_OIL_MIXING_Y, JOB_OIL_MIXING_Z) <= 3.6
        && IsPlayerInRangeOfPoint(playerid, 5.0, JOB_OIL_MIXING_X, JOB_OIL_MIXING_Y, JOB_OIL_MIXING_Z))
    {
        outZone = OXZONE_OIL_MIXING; outSub = 0;
        return true;
    }
    for (new i = 0; i < JOB_TAILOR_SPIN_COUNT; i++)
    {
        if (JobMain_Dist3D(hx, hy, hz, gTailorSpinCoords[i][0], gTailorSpinCoords[i][1], gTailorSpinCoords[i][2]) <= 2.4
            && IsPlayerInRangeOfPoint(playerid, 3.8, gTailorSpinCoords[i][0], gTailorSpinCoords[i][1], gTailorSpinCoords[i][2]))
        {
            outZone = OXZONE_TAILOR_SPIN; outSub = i;
            return true;
        }
    }
    for (new i = 0; i < JOB_TAILOR_SEW_COUNT; i++)
    {
        if (JobMain_Dist3D(hx, hy, hz, gTailorSewCoords[i][0], gTailorSewCoords[i][1], gTailorSewCoords[i][2]) <= 2.4
            && IsPlayerInRangeOfPoint(playerid, 3.8, gTailorSewCoords[i][0], gTailorSewCoords[i][1], gTailorSewCoords[i][2]))
        {
            outZone = OXZONE_TAILOR_SEW; outSub = i;
            return true;
        }
    }
    if (JobMain_Dist3D(hx, hy, hz, JOB_MILKER_PROC_X, JOB_MILKER_PROC_Y, JOB_MILKER_PROC_Z) <= 3.8
        && IsPlayerInRangeOfPoint(playerid, 5.0, JOB_MILKER_PROC_X, JOB_MILKER_PROC_Y, JOB_MILKER_PROC_Z))
    {
        outZone = OXZONE_MILKER_PROC; outSub = 0;
        return true;
    }
    return false;
}

public bool:JobMain_CheckHelpText(playerid, pInt, pVw, bool:inVeh)
{
    if (pInt != 0 || pVw != 0 || inVeh) return false;

    if (IsPlayerInRangeOfPoint(playerid, 4.5, JOB_HAULING_FOREMAN_X, JOB_HAULING_FOREMAN_Y, JOB_HAULING_FOREMAN_Z))
    {
        Hud_ShowHelpText(playerid, "ALT", "Tahan ALT (Otot Mata) bidik Mandor Kargo Pelabuhan");
        return true;
    }
    for (new i = 0; i < JOB_BUTCHER_CHICKEN_COUNT; i++)
    {
        if (IsPlayerInRangeOfPoint(playerid, 3.0, gButcherChickenCoords[i][0], gButcherChickenCoords[i][1], gButcherChickenCoords[i][2]))
        {
            Hud_ShowHelpText(playerid, "ALT", "Tahan ALT (Otot Mata) bidik Ayam Ternak");
            return true;
        }
    }
    for (new i = 0; i < JOB_BUTCHER_CUT_COUNT; i++)
    {
        if (IsPlayerInRangeOfPoint(playerid, 2.8, gButcherCutCoords[i][0], gButcherCutCoords[i][1], gButcherCutCoords[i][2]))
        {
            Hud_ShowHelpText(playerid, "ALT", "Tahan ALT (Otot Mata) bidik Meja Potong Ayam");
            return true;
        }
    }
    for (new i = 0; i < JOB_BUTCHER_PACK_COUNT; i++)
    {
        if (IsPlayerInRangeOfPoint(playerid, 2.8, gButcherPackCoords[i][0], gButcherPackCoords[i][1], gButcherPackCoords[i][2]))
        {
            Hud_ShowHelpText(playerid, "ALT", "Tahan ALT (Otot Mata) bidik Meja Kemas Ayam");
            return true;
        }
    }
    for (new i = 0; i < JOB_SAWIT_TREE_COUNT; i++)
    {
        if (IsPlayerInRangeOfPoint(playerid, 3.8, gSawitTreeCoords[i][0], gSawitTreeCoords[i][1], gSawitTreeCoords[i][2]))
        {
            Hud_ShowHelpText(playerid, "ALT", "Tahan ALT (Otot Mata) bidik Pohon Sawit");
            return true;
        }
    }
    for (new i = 0; i < JOB_SAWIT_PROC_COUNT; i++)
    {
        if (IsPlayerInRangeOfPoint(playerid, 3.5, gSawitProcCoords[i][0], gSawitProcCoords[i][1], gSawitProcCoords[i][2]))
        {
            Hud_ShowHelpText(playerid, "ALT", "Tahan ALT (Otot Mata) bidik Mesin Pengolahan Sawit");
            return true;
        }
    }
    for (new i = 0; i < JOB_OIL_WELL_COUNT; i++)
    {
        if (IsPlayerInRangeOfPoint(playerid, 3.8, gOilWellCoords[i][0], gOilWellCoords[i][1], gOilWellCoords[i][2]))
        {
            Hud_ShowHelpText(playerid, "ALT", "Tahan ALT (Otot Mata) bidik Sumur Pompa Minyak");
            return true;
        }
    }
    if (IsPlayerInRangeOfPoint(playerid, 4.0, JOB_OIL_REFINERY_X, JOB_OIL_REFINERY_Y, JOB_OIL_REFINERY_Z))
    {
        Hud_ShowHelpText(playerid, "ALT", "Tahan ALT (Otot Mata) bidik Penyulingan Minyak");
        return true;
    }
    if (IsPlayerInRangeOfPoint(playerid, 4.0, JOB_OIL_MIXING_X, JOB_OIL_MIXING_Y, JOB_OIL_MIXING_Z))
    {
        Hud_ShowHelpText(playerid, "ALT", "Tahan ALT (Otot Mata) bidik Kilang Gas Industri");
        return true;
    }
    for (new i = 0; i < JOB_TAILOR_SPIN_COUNT; i++)
    {
        if (IsPlayerInRangeOfPoint(playerid, 2.6, gTailorSpinCoords[i][0], gTailorSpinCoords[i][1], gTailorSpinCoords[i][2]))
        {
            Hud_ShowHelpText(playerid, "ALT", "Tahan ALT (Otot Mata) bidik Mesin Pintal Benang");
            return true;
        }
    }
    for (new i = 0; i < JOB_TAILOR_SEW_COUNT; i++)
    {
        if (IsPlayerInRangeOfPoint(playerid, 2.6, gTailorSewCoords[i][0], gTailorSewCoords[i][1], gTailorSewCoords[i][2]))
        {
            Hud_ShowHelpText(playerid, "ALT", "Tahan ALT (Otot Mata) bidik Meja Tenun & Jahit");
            return true;
        }
    }
    for (new i = 0; i < JOB_MILKER_COW_COUNT; i++)
    {
        if (IsPlayerInRangeOfPoint(playerid, 3.5, gMilkerCowCoords[i][0], gMilkerCowCoords[i][1], gMilkerCowCoords[i][2]))
        {
            Hud_ShowHelpText(playerid, "ALT", "Tahan ALT (Otot Mata) bidik Sapi Perah");
            return true;
        }
    }
    if (IsPlayerInRangeOfPoint(playerid, 4.0, JOB_MILKER_PROC_X, JOB_MILKER_PROC_Y, JOB_MILKER_PROC_Z))
    {
        Hud_ShowHelpText(playerid, "ALT", "Tahan ALT (Otot Mata) bidik Pengolahan Susu");
        return true;
    }
    return false;
}

// -----------------------------------------------------------------------------
// 8. PERINTAH PEMAIN FALLBACK (/batalkargo) & TELEPORT DIAGNOSTIK ADMIN
// -----------------------------------------------------------------------------

CMD:batalkargo(playerid, const params[])
{
    #pragma unused params
    if (!gPlayer[playerid][pLoggedIn]) return 1;
    JobHauling_StopByPlayer(playerid);
    return 1;
}

CMD:gotoayam(playerid, const params[])
{
    #pragma unused params
    if (!gPlayer[playerid][pLoggedIn]) return 1;
    if (!Admin_HasActionPerm(playerid, ACT_GOTO))
    {
        Admin_LogAuthDenied(playerid, "cmd:gotoayam");
        Hud_Notify(playerid, "error", "Akses Ditolak", "Minimal Helper (Level 1).", 3500);
        return 1;
    }
    AdminWorld_SaveBackPos(playerid);
    SetPlayerInterior(playerid, 0);
    SetPlayerVirtualWorld(playerid, 0);
    SetPlayerPos(playerid, JOB_BUTCHER_FARM_X, JOB_BUTCHER_FARM_Y, JOB_BUTCHER_FARM_Z + 0.5);
    Hud_Notify(playerid, "success", "Teleport", "Berpindah ke Peternakan Ayam Red County.", 3500);
    return 1;
}

CMD:gotopabrikayam(playerid, const params[])
{
    #pragma unused params
    if (!gPlayer[playerid][pLoggedIn]) return 1;
    if (!Admin_HasActionPerm(playerid, ACT_GOTO))
    {
        Admin_LogAuthDenied(playerid, "cmd:gotopabrikayam");
        Hud_Notify(playerid, "error", "Akses Ditolak", "Minimal Helper (Level 1).", 3500);
        return 1;
    }
    AdminWorld_SaveBackPos(playerid);
    SetPlayerInterior(playerid, 0);
    SetPlayerVirtualWorld(playerid, 0);
    SetPlayerPos(playerid, JOB_BUTCHER_FACTORY_X, JOB_BUTCHER_FACTORY_Y, JOB_BUTCHER_FACTORY_Z + 0.5);
    Hud_Notify(playerid, "success", "Teleport", "Berpindah ke Pabrik Potong & Kemas Ayam.", 3500);
    return 1;
}

CMD:gotosawit(playerid, const params[])
{
    #pragma unused params
    if (!gPlayer[playerid][pLoggedIn]) return 1;
    if (!Admin_HasActionPerm(playerid, ACT_GOTO))
    {
        Admin_LogAuthDenied(playerid, "cmd:gotosawit");
        Hud_Notify(playerid, "error", "Akses Ditolak", "Minimal Helper (Level 1).", 3500);
        return 1;
    }
    AdminWorld_SaveBackPos(playerid);
    SetPlayerInterior(playerid, 0);
    SetPlayerVirtualWorld(playerid, 0);
    SetPlayerPos(playerid, JOB_SAWIT_HQ_X, JOB_SAWIT_HQ_Y, JOB_SAWIT_HQ_Z + 0.5);
    Hud_Notify(playerid, "success", "Teleport", "Berpindah ke Perkebunan Kelapa Sawit.", 3500);
    return 1;
}

CMD:gotooilman(playerid, const params[])
{
    #pragma unused params
    if (!gPlayer[playerid][pLoggedIn]) return 1;
    if (!Admin_HasActionPerm(playerid, ACT_GOTO))
    {
        Admin_LogAuthDenied(playerid, "cmd:gotooilman");
        Hud_Notify(playerid, "error", "Akses Ditolak", "Minimal Helper (Level 1).", 3500);
        return 1;
    }
    AdminWorld_SaveBackPos(playerid);
    SetPlayerInterior(playerid, 0);
    SetPlayerVirtualWorld(playerid, 0);
    SetPlayerPos(playerid, JOB_OIL_WELL_HUB_X, JOB_OIL_WELL_HUB_Y, JOB_OIL_WELL_HUB_Z + 0.5);
    Hud_Notify(playerid, "success", "Teleport", "Berpindah ke Ladang Sumur Minyak Bone County.", 3500);
    return 1;
}

CMD:gotokargo(playerid, const params[])
{
    #pragma unused params
    if (!gPlayer[playerid][pLoggedIn]) return 1;
    if (!Admin_HasActionPerm(playerid, ACT_GOTO))
    {
        Admin_LogAuthDenied(playerid, "cmd:gotokargo");
        Hud_Notify(playerid, "error", "Akses Ditolak", "Minimal Helper (Level 1).", 3500);
        return 1;
    }
    AdminWorld_SaveBackPos(playerid);
    SetPlayerInterior(playerid, 0);
    SetPlayerVirtualWorld(playerid, 0);
    SetPlayerPos(playerid, JOB_HAULING_FOREMAN_X + 1.8, JOB_HAULING_FOREMAN_Y + 1.8, JOB_HAULING_FOREMAN_Z + 0.5);
    Hud_Notify(playerid, "success", "Teleport", "Berpindah ke Dermaga Truk Kargo Easter Basin SF.", 3500);
    return 1;
}

CMD:gototailor(playerid, const params[])
{
    #pragma unused params
    if (!gPlayer[playerid][pLoggedIn]) return 1;
    if (!Admin_HasActionPerm(playerid, ACT_GOTO))
    {
        Admin_LogAuthDenied(playerid, "cmd:gototailor");
        Hud_Notify(playerid, "error", "Akses Ditolak", "Minimal Helper (Level 1).", 3500);
        return 1;
    }
    AdminWorld_SaveBackPos(playerid);
    SetPlayerInterior(playerid, 0);
    SetPlayerVirtualWorld(playerid, 0);
    SetPlayerPos(playerid, JOB_TAILOR_ENTRY_X, JOB_TAILOR_ENTRY_Y, JOB_TAILOR_ENTRY_Z + 0.5);
    Hud_Notify(playerid, "success", "Teleport", "Berpindah ke Workshop Penjahit Palomino Creek.", 3500);
    return 1;
}

CMD:gotosusu(playerid, const params[])
{
    #pragma unused params
    if (!gPlayer[playerid][pLoggedIn]) return 1;
    if (!Admin_HasActionPerm(playerid, ACT_GOTO))
    {
        Admin_LogAuthDenied(playerid, "cmd:gotosusu");
        Hud_Notify(playerid, "error", "Akses Ditolak", "Minimal Helper (Level 1).", 3500);
        return 1;
    }
    AdminWorld_SaveBackPos(playerid);
    SetPlayerInterior(playerid, 0);
    SetPlayerVirtualWorld(playerid, 0);
    SetPlayerPos(playerid, JOB_MILKER_HQ_X, JOB_MILKER_HQ_Y, JOB_MILKER_HQ_Z + 0.5);
    Hud_Notify(playerid, "success", "Teleport", "Berpindah ke Peternakan Susu Blueberry Acres.", 3500);
    return 1;
}
