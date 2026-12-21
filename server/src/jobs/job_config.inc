#if defined _SRC_JOBS_CONFIG_INC
    #endinput
#endif
#define _SRC_JOBS_CONFIG_INC

// Konfigurasi terpusat Sistem Pekerjaan (Disnaker + 4 Job Inti) & 8 Titik Pasar Kota (Fase M4)
// Sumber koordinat: GM-HOPE-3.0 (direbrand 100% ke Kota Impian Roleplay).
// Invarian: 0 SendClientMessage, 0 %s di mysql_format, 0 mysql_query sinkron, seluruh uang via Econ_*.

#define JOB_NONE                    0
#define JOB_MINER                   1
#define JOB_LUMBERJACK              2
#define JOB_BUS                     3
#define JOB_FARMER                  10
#define JOB_MAX_ID                  10

#define JOB_ITEM_BATU_KOTOR         9
#define JOB_ITEM_BATU_BERSIH        10
#define JOB_ITEM_BESI               11
#define JOB_ITEM_EMAS               12
#define JOB_ITEM_KAYU_LOG           13
#define JOB_ITEM_KAYU_KEMAS         14

// Item Komoditas Petani (JOB_FARMER = 10, sinkron dengan katalog SQL)
#define JOB_ITEM_BIBIT_PADI         50
#define JOB_ITEM_BIBIT_CABE         51
#define JOB_ITEM_BIBIT_TEBU         52
#define JOB_ITEM_PADI               53
#define JOB_ITEM_CABE               54
#define JOB_ITEM_TEBU               55

// ===========================================================================
// KONSTANTA PEKERJAAN PETANI (JOB_FARMER = 10 — weeds & lumbung DB)
// ===========================================================================
#define JOB3C_MAX_WEEDS             128
#define JOB3C_SKIN_FARMER           158

#define JOB3C_FARMER_SEED_X         -547.7806
#define JOB3C_FARMER_SEED_Y         -185.1288
#define JOB3C_FARMER_SEED_Z         78.4063
#define JOB3C_FARMER_LUMBUNG_X      -376.1269
#define JOB3C_FARMER_LUMBUNG_Y      -1439.9231
#define JOB3C_FARMER_LUMBUNG_Z      25.7266

// Kode Zona ox_target Petani (TARGET_TYPE_ZONE: 58..59)
#define OXZONE_FARMER_WEED          58
#define OXZONE_FARMER_LUMBUNG       59

#define JOB_KTP_PRICE               1500
#define JOB_WORK_DURATION_MS        3500
#define JOB_MINE_DURATION_MS        4000
#define JOB_WASH_DURATION_MS        3500
#define JOB_LEBUR_DURATION_MS       4500
#define JOB_CHOP_DURATION_MS        4500
#define JOB_KEMAS_DURATION_MS       3500
#define JOB_NODE_COOLDOWN_SEC       25
#define JOB_ATTACH_SLOT             9

#define JOB_BUS_WAIT_SEC            3
#define JOB_BUS_RETURN_SEC          60
#define JOB_BUS_PAY_AIRPORT         750
#define JOB_BUS_PAY_KANPOL          900
#define JOB_BUS_PAY_HOSPITAL        650

#define JOB_DELIVERY_STOPS          5
#define JOB_DELIVERY_REWARD         1000
// Cooldown Kurir Paket DINONAKTIFKAN TOTAL (revisi 2026-12-09).
#define JOB_DELIVERY_COOLDOWN_SEC   0
#define JOB_DELIVERY_RETURN_SEC     90

#define JOB_MAX_PASAR_POINTS        16
#define JOB_MAX_PASAR_PRICES        128
#define JOB_MINER_STONE_COUNT       23
#define JOB_MINER_LEBUR_COUNT       3
#define JOB_LUMBER_TREE_COUNT       12
#define JOB_LUMBER_PROC_COUNT       3
#define JOB_DELIVERY_HOUSE_COUNT    10

// Koordinat Disnaker (exact GM-HOPE-3.0 disnaker_functions.inc)
#define JOB_DISNAKER_X              1480.4204
#define JOB_DISNAKER_Y              -1803.1345
#define JOB_DISNAKER_Z              13.6628

// Koordinat Tambang (pintu masuk luar + cuci sungai — exact minerv2_functions.inc)
#define JOB_MINER_ENTRY_X           696.7040
#define JOB_MINER_ENTRY_Y           905.7970
#define JOB_MINER_ENTRY_Z           -38.6118
#define JOB_MINER_INT_X             2541.6800
#define JOB_MINER_INT_Y             1623.1200
#define JOB_MINER_INT_Z             -5.5235
#define JOB_MINER_WASH_X            -427.2000
#define JOB_MINER_WASH_Y            1207.4000
#define JOB_MINER_WASH_Z            2.0000

// Area Polygon 4 Titik Sungai Cuci Batu (tombol E)
stock const Float:gMinerWashPoly[4][2] =
{
    { -410.23, 1151.83 },
    { -430.09, 1146.28 },
    { -446.08, 1246.41 },
    { -413.37, 1241.27 }
};

stock bool:JobWorld_IsInMinerWashZone(playerid)
{
    if (!IsPlayerConnected(playerid)) return false;
    if (GetPlayerInterior(playerid) != 0 || GetPlayerVirtualWorld(playerid) != 0) return false;
    new Float:px, Float:py, Float:pz;
    GetPlayerPos(playerid, px, py, pz);
    if (pz < -5.0 || pz > 10.0) return false;

    new bool:inside = false;
    for (new i = 0; i < 4; i++)
    {
        new j = (i + 3) % 4;
        new Float:xi = gMinerWashPoly[i][0], Float:yi = gMinerWashPoly[i][1];
        new Float:xj = gMinerWashPoly[j][0], Float:yj = gMinerWashPoly[j][1];
        if (((yi > py) != (yj > py)) && (px < (xj - xi) * (py - yi) / (yj - yi) + xi))
        {
            inside = !inside;
        }
    }
    return inside;
}

// Koordinat Tukang Kayu HQ (exact lumber_functions.inc)
#define JOB_LUMBER_HQ_X             -439.7503
#define JOB_LUMBER_HQ_Y             -62.3335
#define JOB_LUMBER_HQ_Z             58.9720

// Koordinat Kurir Paket Sidejob (exact deliveryside_functions.inc)
#define JOB_DELIVERY_DEPOT_X        1000.6937
#define JOB_DELIVERY_DEPOT_Y        -1432.9775
#define JOB_DELIVERY_DEPOT_Z        13.5469
#define JOB_DELIVERY_VAN_X          993.8989
#define JOB_DELIVERY_VAN_Y          -1434.7814
#define JOB_DELIVERY_VAN_Z          13.6210
#define JOB_DELIVERY_VAN_A          182.1553
#define JOB_DELIVERY_RET_X          996.8121
#define JOB_DELIVERY_RET_Y          -1445.0454
#define JOB_DELIVERY_RET_Z          13.5469

enum E_JOB_UI_MODE
{
    JOB_UI_NONE = 0,
    JOB_UI_DISNAKER,
    JOB_UI_PASAR
};

enum E_JOB_WORK_ACT
{
    JOB_ACT_NONE = 0,
    JOB_ACT_MINE,
    JOB_ACT_WASH,
    JOB_ACT_LEBUR,
    JOB_ACT_CHOP,
    JOB_ACT_KEMAS_KAYU
};

enum E_PASAR_POINT
{
    bool:ppActive,
    ppId,
    ppName[49],
    ppType,
    Float:ppPosX,
    Float:ppPosY,
    Float:ppPosZ,
    ppInterior,
    ppVirtualWorld,
    STREAMER_TAG_3D_TEXT_LABEL:ppLabel,
    STREAMER_TAG_PICKUP:ppPickup
};

enum E_PASAR_PRICE
{
    bool:prActive,
    prId,
    prPasarType,
    prItemId,
    prSellPrice
};

enum E_JOB_PLAYER
{
    jpSessionSeq,
    E_JOB_UI_MODE:jpUiMode,
    jpOpenPasarIdx,
    bool:jpTxBusy,
    jpLastActionTick,
    // Aksi kerja berdurasi (Miner / Lumber)
    E_JOB_WORK_ACT:jpWorkAct,
    jpWorkNodeIdx,
    jpWorkTimer,
    // State Bus
    bool:jpBusActive,
    jpBusRoute,
    jpBusStep,
    jpBusVehId,
    jpBusWaitTimer,
    bool:jpBusWaiting,
    jpBusExitSec,
    // State Kurir Paket Sidejob
    bool:jpDelivActive,
    jpDelivVehId,
    jpDelivStep,
    bool:jpDelivReturning,
    bool:jpDelivCarrying,
    jpDelivExitSec,
    jpDelivCooldownSec,
    // Konteks pending Pasar sell & KTP
    jpPendSellItemId,
    jpPendSellQty,
    jpPendSellTotal,
    E_ECON_WALLET:jpPendSellWallet
};

// 23 titik batu tambang di Interior 10 (exact GM-HOPE-3.0 minerv2_functions.inc)
stock const Float:gMinerStoneCoords[JOB_MINER_STONE_COUNT][3] =
{
    {2446.5718, 1670.3893, -31.1351},
    {2448.5574, 1674.9519, -30.9392},
    {2452.1331, 1678.1527, -30.7297},
    {2463.5471, 1663.8259, -33.5534},
    {2456.4482, 1673.3002, -46.2388},
    {2461.8013, 1676.5792, -45.8906},
    {2468.6677, 1679.9635, -47.7813},
    {2469.7810, 1665.7661, -49.6703},
    {2490.5830, 1685.2363, -44.9371},
    {2500.9004, 1683.1783, -46.6367},
    {2503.3433, 1681.0159, -49.2038},
    {2511.1812, 1664.8365, -49.8231},
    {2521.9780, 1678.7570, -42.5805},
    {2526.2708, 1676.7462, -42.8905},
    {2522.8027, 1664.8669, -49.7314},
    {2510.8723, 1664.3043, -46.7650},
    {2482.6584, 1691.9159, -23.2668},
    {2486.9697, 1692.3062, -23.0968},
    {2518.2437, 1683.5490, -30.1349},
    {2520.8630, 1682.4501, -30.1349},
    {2520.1423, 1661.8386, -29.0017},
    {2498.5933, 1660.7927, -27.5005},
    {2526.8550, 1660.7354, -17.9100}
};

// 3 tungku peleburan tambang (exact minerv2_functions.inc)
stock const Float:gMinerLeburCoords[JOB_MINER_LEBUR_COUNT][3] =
{
    {2152.4473, -2263.5190, 13.3000},
    {2152.1008, -2268.0110, 13.3072},
    {2147.9453, -2263.9194, 13.2982}
};

// 12 pohon tukang kayu (exact lumber_functions.inc)
stock const Float:gLumberTreeCoords[JOB_LUMBER_TREE_COUNT][3] =
{
    {-491.7042, -47.8217, 59.5096},
    {-486.2642, -40.7817, 59.0996},
    {-477.8743, -47.8017, 59.0096},
    {-484.6343, -54.4817, 59.5796},
    {-484.6343, -46.4817, 59.1996},
    {-484.6343, -31.4817, 58.0696},
    {-493.4343, -31.4817, 58.0196},
    {-479.4243, -24.9117, 57.0296},
    {-472.0043, -33.9987, 58.3330},
    {-445.3742, -45.1317, 58.5296},
    {-436.3542, -49.5116, 58.0996},
    {-437.0042, -41.5216, 58.0496}
};

// 2 titik Gergaji + 1 titik Kemas Kayu (exact lumber_functions.inc)
stock const Float:gLumberProcCoords[JOB_LUMBER_PROC_COUNT][3] =
{
    {-438.2198, -75.8204, 58.9699},
    {-438.2239, -79.1185, 58.9451},
    {-463.6386, -41.6182, 59.9543}
};

// 3 depot bus Terminal Desa (exact bus_funcs.inc: 1=Bandara, 2=Kanpol, 3=Rumah Sakit)
stock const Float:gBusDepotCoords[3][4] =
{
    {78.0562, -298.9631, 1.6756, 179.2272},
    {92.0224, -298.4567, 1.6783, 179.6553},
    {85.4388, -298.2834, 1.6717, 179.5000}
};

// Halte Rute 1 Bandara LS (5 halte + kembali terminal)
stock const Float:gBusRouteAirport[6][3] =
{
    {118.9531, -1459.3467, 24.3454},
    {415.6029, -1778.9414,  5.5469},
    {1695.0912, -2247.4392, 13.5469},
    {1326.6183,  -917.9512, 37.0724},
    {275.6585,  -179.4285,  1.5781},
    {78.4014,  -298.3891,  1.6819}
};

// Halte Rute 2 Kantor Polisi (6 halte + kembali terminal)
stock const Float:gBusRouteKanpol[7][3] =
{
    {634.8659,  -552.8594, 16.3359},
    {934.6875, -1579.2477, 13.5469},
    {1071.4409, -1718.4834, 13.5469},
    {1265.9503, -2005.9641, 59.4531},
    {1201.3481, -1274.0947, 13.5469},
    {1024.7743, -1133.9796, 23.8203},
    {92.0224,  -298.4567,  1.6783}
};

// Halte Rute 3 Rumah Sakit (4 halte + kembali terminal)
stock const Float:gBusRouteHospital[5][3] =
{
    {-118.5932, -1155.1671,  2.2529},
    {313.6201,  -1482.1116, 33.6070},
    {1371.3846, -1084.7994, 24.8435},
    {688.6235,   -616.1765, 16.3359},
    {85.4388,   -298.2834,  1.6717}
};

// 10 rumah pengantaran Kurir Paket (exact deliveryside_functions.inc)
stock const Float:gDeliveryHouses[JOB_DELIVERY_HOUSE_COUNT][3] =
{
    {725.3630,  -1276.2968,  13.6484},
    {841.0327,  -1471.5468,  14.2162},
    {1094.9868,  -647.7197, 113.6484},
    {2470.3723, -1295.6129,  30.2332},
    {300.0987,  -1154.3085,  81.3900},
    {1497.0000,  -687.8920,  95.5633},
    {980.3992,   -677.3172, 121.9763},
    {2756.3333, -1182.7914,  69.4034},
    {1093.8484,  -807.1465, 107.4199},
    {864.8474,  -1633.9808,  14.9297}
};

new gPasarPoints[JOB_MAX_PASAR_POINTS][E_PASAR_POINT];
new gPasarPointCount = 0;

new gPasarPrices[JOB_MAX_PASAR_PRICES][E_PASAR_PRICE];
new gPasarPriceCount = 0;

new gJobPlayer[MAX_PLAYERS][E_JOB_PLAYER];
new gMinerNodeCd[MAX_PLAYERS][JOB_MINER_STONE_COUNT];
new gLumberNodeCd[MAX_PLAYERS][JOB_LUMBER_TREE_COUNT];
new gDelivRouteIdx[MAX_PLAYERS][JOB_DELIVERY_STOPS];

// Streamer world handles (dibersihkan rapi saat OnGameModeExit)
new STREAMER_TAG_3D_TEXT_LABEL:gDisnakerLabel = STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID;
new STREAMER_TAG_PICKUP:gDisnakerPickup = STREAMER_TAG_PICKUP:INVALID_STREAMER_ID;
new STREAMER_TAG_MAP_ICON:gDisnakerIcon = STREAMER_TAG_MAP_ICON:INVALID_STREAMER_ID;
new STREAMER_TAG_MAP_ICON:gPasarHubIcon = STREAMER_TAG_MAP_ICON:INVALID_STREAMER_ID;

new STREAMER_TAG_OBJECT:gMinerStoneObj[JOB_MINER_STONE_COUNT];
new STREAMER_TAG_3D_TEXT_LABEL:gMinerStoneLbl[JOB_MINER_STONE_COUNT];
new STREAMER_TAG_3D_TEXT_LABEL:gMinerWashLbl = STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID;
new STREAMER_TAG_3D_TEXT_LABEL:gMinerLeburLbl[JOB_MINER_LEBUR_COUNT];
new STREAMER_TAG_MAP_ICON:gMinerIcons[3];

new STREAMER_TAG_3D_TEXT_LABEL:gLumberTreeLbl[JOB_LUMBER_TREE_COUNT];
new STREAMER_TAG_3D_TEXT_LABEL:gLumberProcLbl[JOB_LUMBER_PROC_COUNT];
new STREAMER_TAG_MAP_ICON:gLumberIcon = STREAMER_TAG_MAP_ICON:INVALID_STREAMER_ID;

new STREAMER_TAG_3D_TEXT_LABEL:gBusDepotLbl[3];
new STREAMER_TAG_PICKUP:gBusDepotPickup[3];
new STREAMER_TAG_MAP_ICON:gBusIcon = STREAMER_TAG_MAP_ICON:INVALID_STREAMER_ID;
new STREAMER_TAG_3D_TEXT_LABEL:gBusHalteLbl[15];
new STREAMER_TAG_PICKUP:gBusHaltePickup[15];

new STREAMER_TAG_3D_TEXT_LABEL:gDeliveryDepotLbl = STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID;
new STREAMER_TAG_PICKUP:gDeliveryDepotPickup = STREAMER_TAG_PICKUP:INVALID_STREAMER_ID;
new STREAMER_TAG_MAP_ICON:gDeliveryIcon = STREAMER_TAG_MAP_ICON:INVALID_STREAMER_ID;

stock bool:Job_IsSelectable(jobId)
{
    return (jobId == JOB_NONE || jobId == JOB_MINER || jobId == JOB_LUMBERJACK || jobId == JOB_BUS || jobId == JOB_FARMER);
}

stock Job_GetName(jobId, dest[], len)
{
    switch (jobId)
    {
        case JOB_MINER:      format(dest, len, "Penambang");
        case JOB_LUMBERJACK: format(dest, len, "Tukang Kayu");
        case JOB_BUS:        format(dest, len, "Supir Bus");
        case JOB_FARMER:     format(dest, len, "Petani");
        default:             format(dest, len, "Pengangguran");
    }
}

stock Job_CountOnlineByJob(jobId)
{
    new cnt = 0;
    for (new idx = 0; idx < gConnectedCount; idx++)
    {
        new p = gConnectedPlayers[idx];
        if (IsPlayerConnected(p) && gPlayer[p][pLoggedIn] && gPlayer[p][pJobId] == jobId)
        {
            cnt++;
        }
    }
    return cnt;
}

stock Job_CountOnlineDelivery()
{
    new cnt = 0;
    for (new idx = 0; idx < gConnectedCount; idx++)
    {
        new p = gConnectedPlayers[idx];
        if (IsPlayerConnected(p) && gPlayer[p][pLoggedIn] && gJobPlayer[p][jpDelivActive])
        {
            cnt++;
        }
    }
    return cnt;
}

// Forward declarations lintas-modul
forward Job_SendUiState(playerid);
forward Job_SendUiFeedback(playerid, bool:ok, const message[]);
forward Job_OnJobVehicleDestroyed(vehicleid);
forward Job_OnSecondTick();

// Forward Pekerjaan Petani berbasis DB (diimplementasikan di jobs/job_db_minigames.inc)
forward Job3C_InitWorld();
forward Job3C_DestroyWorld();
forward Job3C_ResetPlayer(playerid);
forward Job3C_CancelAll(playerid, bool:silent);
forward Job3C_OnSecondTick();
forward bool:Job3C_MatchModelHit(playerid, pInt, pVw, modelId, Float:hx, Float:hy, Float:hz, &outZone, &outSub);
forward bool:Job3C_MatchSurfaceHit(playerid, pInt, pVw, Float:hx, Float:hy, Float:hz, &outZone, &outSub);
forward bool:Job3C_CheckHelpText(playerid, pInt, pVw, bool:inVeh);
