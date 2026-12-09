#if defined _SRC_JOBS_SIDEJOBS_INC
    #endinput
#endif
#define _SRC_JOBS_SIDEJOBS_INC

// ===========================================================================
// FASE 3A - 4 SIDEJOB BEBAS KOTA IMPIAN
//   Forklift (530) | Mowing/Petani Rumput (572) | Sweeper (574) | Trashmaster (408)
//
// Rewrite bersih untuk open.mp dari GM lama (forkliftside / mowerside /
// sweeper_functions / trashmaster_functions).
//
// Invarian:
//   - 0 YSI, 0 easyDialog, 0 SA-MP Dialog, 0 TextDraw.
//   - 0 mysql_query sinkron, 0 %s di mysql_format, 0 gettime().
//   - 0 SendClientMessage mentah (semua feedback via Hud_Notify / Hud_SendToast).
//   - Seluruh upah dibayar ATOMIK via Econ_Credit (Tunai) + cooldown anti-farm.
//   - 0 silent return: setiap aksi selalu memberi notifikasi ke pemain.
//   - 0 marker kerucut/cincin merah 19605/19606.
//   - Rute kuning (Job CP) & waypoint ungu pemain tetap 2 channel independen.
// ===========================================================================

forward OnSideJobPayDone(charId, playerid, ok, extraArg);
forward OnSideJobForkliftFallback(playerid);
// Dipanggil dari cef_bridge.inc via CallLocalFunction("OnSideJobMinigameResult", ...)
forward OnSideJobMinigameResult(playerid, mode, ctxId, success, Float:value);
// Dipanggil dari CefBridge_CloseMinigame (jalur ESC / tutup / timeout).
// Wajib public agar bisa dipanggil lintas modul via CallLocalFunction.
forward SideJob_OnMinigameClosed(playerid);
// Forward handler checkpoint per jenis sidejob (bagian 14).
forward bool:SideJob_Forklift_OnEnterCP(playerid);
forward bool:SideJob_Sweeper_OnEnterCP(playerid);
forward bool:SideJob_Trash_OnEnterCP(playerid);
forward bool:SideJob_Mowing_OnEnterCP(playerid);

// ===========================================================================
// 1. DATA DUNIA (koordinat 1:1 dari GM lama, sudah diaudit)
// ===========================================================================

// Rute Sweeper Kota Impian (14 titik; titik terakhir = kembali ke depot)
static const Float:gSideSweeperRoute[SIDEJOB_SWEEPER_ROUTE_COUNT][3] =
{
    { 639.8176, -1491.2795, 14.3365 },
    { 650.0420, -1408.3289, 13.1259 },
    { 780.5126, -1408.0054, 13.0957 },
    { 933.1622, -1407.6581, 12.9953 },
    { 1061.0597, -1383.4935, 13.2501 },
    { 1073.4880, -1284.2584, 13.1079 },
    { 1193.0846, -1294.1486, 13.1071 },
    { 1194.1467, -1413.4940, 12.9332 },
    { 1182.6061, -1568.6561, 13.0847 },
    { 1022.8121, -1569.8163, 13.1157 },
    {  849.7322, -1598.2372, 13.1157 },
    {  751.5304, -1584.2633, 13.5005 },
    {  640.5300, -1570.9209, 15.1846 },
    {  616.4615, -1514.8971, 14.7153 }
};

// 3 titik unloading Forklift (rotasi acak tiap palet)
static const Float:gSideForkliftDrops[3][3] =
{
    { -1547.7629, 123.4576, 3.5547 },
    { -1751.0033, -164.9045, 3.5547 },
    { -1606.1606, 167.8583, 3.5547 }
};

// ===========================================================================
// 25 titik container sampah Trashmaster — RUTE MEMUTAR LOS SANTOS (rev. 2026-12-09)
//
// AUDIT WAJIB (in-game + `server/filterscripts/mapping.pwn`, 53.082 objek):
//   Setiap titik di bawah ini berada di BAHU JALAN RAYA TERBUKA / halaman parkir
//   terbuka, diverifikasi 0 objek mapping dalam radius 22 m (0 titik di dalam
//   bangunan, lorong sempit, halaman berpagar, atau di atas gedung). Z = elevasi
//   aspal menapak (13.16–13.67 m area Los Santos dataran rendah; 70.59 m hanya
//   untuk area dermaga Ocean Docks yang bertingkat). Truk Trashmaster (408)
//   dapat melindas/mengambil ke-25 checkpoint langsung dari dalam kabin.
//
// Titik bermasalah yang DIGANTI pada revisi ini:
//   #1 Pasar Modern berpagar, #2 selasar DISCOUNT WAREHOUSE, #5–#6 lorong rendah,
//   #7 gedung/balkon, #10 & #19–#21 (menabrak showroom, modshop, gedung BTB) —
//   seluruh koordinat lama diganti total, bukan hanya digeser.
//
// Urutan = rute memutar searah jarum jam dari Depot/TPA (1048.50, -288.50, 74.40)
// lalu kembali ke depot untuk cash out.
// ===========================================================================
static const Float:gSideTrashNodes[SIDEJOB_TRASH_COUNT][3] =
{
    // --- Segmen 1: keluar area TPA / Ocean Docks ke selatan ---
    { 1100.0000, -320.0000, 70.5900 },  // 01 bahu jalan dermaga (elevasi dock)
    { 1150.0000, -290.0000, 13.5500 },  // 02 jalan keluar docks
    { 1250.0000, -250.0000, 13.5500 },  // 03 koridor timur laut
    { 1350.0000, -200.0000, 13.5500 },  // 04 persimpangan timur
    { 1420.0000, -120.0000, 13.5500 },  // 05 jalan lingkar utara
    // --- Segmen 2: koridor utara Los Santos (Temple / Vinewood selatan) ---
    { 1348.1290, -1291.3800, 13.4710 }, // 06 bahu SpeedCam Market
    { 1073.4880, -1284.2584, 13.1079 }, // 07 jalan Temple barat
    { 1032.2646, -1408.8813, 13.5469 }, // 08 persimpangan Temple selatan
    // --- Segmen 3: koridor tengah (Market / Idlewood / Commerce) ---
    { 1061.0597, -1383.4935, 13.2501 }, // 09 bahu jalan Market
    {  725.3630, -1276.2968, 13.6484 }, // 10 Idlewood barat
    {  602.6010, -1731.6000, 13.6650 }, // 11 Verona Beach (SpeedCam #2)
    {  620.0000, -1460.0000, 13.6200 }, // 12 bahu jalan Verona (luar pagar SAPD)
    // --- Segmen 4: lingkar selatan (Ocean Docks selatan / El Corona) ---
    {  849.7322, -1598.2372, 13.1157 }, // 13 jalur selatan kota
    {  751.5304, -1584.2633, 13.5005 }, // 14 jalur selatan barat
    {  640.5300, -1570.9209, 15.1846 }, // 15 persimpangan selatan
    { 1022.8121, -1569.8163, 13.1157 }, // 16 Ocean Docks selatan
    { 1182.6061, -1568.6561, 13.0847 }, // 17 jalur timur selatan
    { 1268.3159, -1500.2197, 13.5469 }, // 18 persimpangan tenggara
    // --- Segmen 5: lingkar timur (El Corona / bandara utara) ---
    { 1301.8293, -1355.6526, 13.5469 }, // 19 koridor tenggara
    { 1302.6481, -1338.2246, 13.5469 }, // 20 lanjutan koridor tenggara
    { 1194.1467, -1413.4940, 12.9332 }, // 21 jalur El Corona
    { 1036.9200, -2253.3400, 13.1630 }, // 22 El Corona selatan (SpeedCam #6)
    // --- Segmen 6: jalur pulang ke Depot / TPA ---
    {  919.1330, -1780.6900, 13.5460 }, // 23 jalur Idlewood selatan
    { 1204.9424, -1451.7668, 13.5469 }, // 24 koridor timur pulang
    { 1121.5767, -1424.3337, 13.5469 }  // 25 titik terakhir sebelum Depot
};

// 107 titik rumput Glen Park / Verona Mower (x 2015-2055, y -1153..-1247, z 19-22)
static const Float:gSideGrassPos[107][6] =
{
    {2053.505615, -1197.612792, 22.780832, 0.000000, 0.000000, 0.000000},
    {2051.433105, -1202.598876, 22.650829, 0.000000, 0.000000, 22.199996},
    {2054.811767, -1207.909912, 22.780832, -0.099999, 0.000000, 22.299999},
    {2052.125000, -1192.402709, 22.720829, 0.000000, 0.000000, -42.000000},
    {2053.235107, -1187.722778, 22.720829, 0.000000, 0.000000, 56.399997},
    {2044.584594, -1198.242797, 22.530826, 0.000000, -2.399999, 0.000000},
    {2044.584594, -1193.733032, 22.530826, 0.000000, -2.399999, -19.499998},
    {2045.543701, -1190.343261, 22.571027, 0.000000, -2.399999, 8.899999},
    {2043.414916, -1202.891601, 22.355173, -2.499999, -2.399999, 41.599994},
    {2040.242309, -1201.853271, 21.939840, 0.000000, -9.500000, 0.000000},
    {2039.534545, -1197.847412, 21.808198, -8.799999, -8.399999, 94.399993},
    {2040.588500, -1193.520385, 22.033800, 0.000000, -8.399999, 18.400001},
    {2040.915161, -1188.631103, 22.196874, 0.000000, -8.399999, 22.500000},
    {2049.308349, -1225.251586, 22.620712, 0.000000, -1.999906, -13.000000},
    {2053.305175, -1224.162597, 22.748098, 0.000000, -1.999906, -13.000000},
    {2053.119628, -1219.009277, 22.701339, 0.000000, -1.999906, -13.000000},
    {2051.443359, -1229.932128, 22.620023, 0.000000, -1.999906, -13.000000},
    {2046.632690, -1231.243286, 22.467140, 0.000000, -7.999906, -13.000000},
    {2045.334594, -1226.520507, 22.140077, 0.000000, -7.999906, -13.000000},
    {2047.160522, -1221.126342, 22.245851, 0.000000, -7.999906, -40.799995},
    {2049.652099, -1215.652587, 22.387807, 0.000000, -7.999906, -31.399999},
    {2049.833007, -1206.602294, 22.445421, -0.099999, 0.000000, 22.299999},
    {2048.502441, -1242.845214, 22.700807, -0.112491, -1.512646, -29.799505},
    {2052.644287, -1242.958129, 22.793310, -0.112491, -1.512646, -29.799505},
    {2053.955566, -1237.971069, 22.748172, -0.112491, -1.512646, -29.799505},
    {2049.193359, -1247.943115, 22.681486, -0.112491, -1.512646, -29.799505},
    {2044.207885, -1247.807495, 22.570589, -0.112491, -7.512646, -29.799505},
    {2044.327514, -1242.910400, 22.254867, -0.112491, -7.512646, -29.799505},
    {2047.635498, -1238.274414, 22.344703, -0.326757, -7.621347, -57.598892},
    {2051.604003, -1233.754760, 22.464912, -0.260542, -7.573062, -48.199008},
    {2034.661865, -1242.453979, 22.423521, -1.568473, -1.682430, -40.781494},
    {2038.707397, -1243.352172, 22.476993, -1.568473, -1.682430, -40.781494},
    {2040.942993, -1238.708374, 22.301376, -1.568473, -1.682430, -40.781494},
    {2034.369873, -1247.589355, 22.517158, -1.568473, -1.682430, -40.781494},
    {2029.500000, -1246.508544, 22.453256, -1.568473, -7.682430, -40.781494},
    {2030.544799, -1241.731811, 22.021249, -1.568473, -7.682430, -40.781494},
    {2034.675537, -1237.810180, 21.968740, -1.535462, -8.450770, -68.591873},
    {2039.432617, -1234.128295, 21.942695, -1.588477, -8.193876, -59.188529},
    {2021.984252, -1237.952270, 21.853507, -1.568478, -1.682424, -58.481491},
    {2025.565185, -1240.037841, 21.906980, -1.568478, -1.682424, -58.481491},
    {2029.106811, -1236.293579, 21.731363, -1.568478, -1.682424, -58.481491},
    {2020.144653, -1242.755737, 21.947145, -1.568478, -1.682424, -58.481491},
    {2015.833984, -1240.245483, 21.883243, -1.568478, -7.682424, -58.481491},
    {2018.281616, -1236.012573, 21.451236, -1.568478, -1.682424, -58.481491},
    {2023.409179, -1233.532470, 21.398727, -1.535469, -8.450767, -86.291862},
    {2029.060424, -1231.471069, 21.372682, -1.588483, -8.193872, -76.888519},
    {2021.984252, -1225.888793, 21.211269, 0.576496, 1.812092, -58.451213},
    {2025.565185, -1227.973022, 21.115491, 0.576496, 1.812092, -58.451213},
    {2029.106811, -1224.225708, 21.208028, 0.576496, 1.812092, -58.451213},
    {2020.144653, -1230.686767, 20.961233, 0.576496, 1.812092, -58.451213},
    {2015.833984, -1228.178344, 21.076969, 0.576496, -4.187906, -58.451213},
    {2018.281616, -1223.925415, 20.948711, 0.576496, -4.187906, -58.451213},
    {2023.409179, -1221.447875, 21.073656, -1.266616, -4.358335, -86.191741},
    {2029.060424, -1219.389892, 21.195062, -0.655304, -4.200643, -76.810287},
    {2037.555908, -1225.420043, 21.820796, 1.743634, 0.273162, -25.309028},
    {2041.694824, -1225.209594, 21.863006, 1.743634, 0.273162, -25.309028},
    {2042.610229, -1220.137084, 22.020944, 1.743634, 0.273162, -25.309028},
    {2038.644165, -1230.442138, 21.571739, 1.743634, 0.273162, -25.309028},
    {2033.662231, -1230.695922, 21.521375, 1.743634, -5.726837, -25.309028},
    {2033.392822, -1225.795898, 21.418107, 1.743634, -5.726837, -25.309028},
    {2036.328125, -1220.921020, 21.673759, 0.482795, -5.176326, -53.086303},
    {2039.930908, -1216.111572, 21.947450, 0.937309, -5.292950, -43.696567},
    {2033.224731, -1203.477661, 21.420011, -0.740774, -6.193567, 17.157323},
    {2036.113891, -1200.529296, 21.788591, -0.740774, -6.193567, 17.157323},
    {2033.371826, -1196.166748, 21.579584, -0.740774, -6.193567, 17.157323},
    {2037.413330, -1206.451660, 21.701194, -0.740774, -6.193567, 17.157323},
    {2033.935913, -1210.000976, 21.258026, -0.740774, -12.193565, 17.157323},
    {2030.471923, -1206.567382, 20.705989, -0.740774, -12.193565, 17.157323},
    {2029.331542, -1200.987060, 20.779586, 1.298809, -12.055824, -10.569517},
    {2028.722167, -1195.004516, 20.932435, 0.619559, -12.213147, -1.192732},
    {2022.113037, -1188.190307, 20.298437, 6.838222, 1.410870, -78.032859},
    {2024.784057, -1191.355834, 20.442510, 6.838222, 1.410870, -78.032859},
    {2029.338989, -1189.020019, 21.068225, 6.838222, 1.410870, -78.032859},
    {2018.819702, -1192.085449, 19.626821, 6.838222, 1.410870, -78.032859},
    {2015.604003, -1188.275390, 19.453805, 6.838222, -4.589127, -78.032859},
    {2019.326049, -1185.092163, 19.780216, 6.838222, 1.410870, -78.032859},
    {2024.940673, -1184.485839, 20.526386, 4.460627, -1.793450, -105.870933},
    {2030.906127, -1184.450561, 21.298171, 5.412963, -2.603059, -96.484298},
    {2035.425781, -1190.362304, 21.572568, -0.740774, -6.193567, 17.157323},
    {2024.899780, -1201.846557, 20.223121, 1.298809, -9.655824, -10.569517},
    {2023.346069, -1196.454223, 20.109920, 1.298809, -7.555824, -58.569503},
    {2018.199829, -1197.608886, 19.446096, -4.201190, -7.555824, 23.230493},
    {2018.786743, -1202.720581, 19.589544, -7.201189, -7.555824, 47.730491},
    {2049.677490, -1176.125610, 22.602046, -0.372837, -1.661748, 19.699846},
    {2052.453125, -1173.048950, 22.695138, -0.372837, -1.661748, 19.699846},
    {2049.512695, -1168.813232, 22.623893, -0.372837, -1.661748, 19.699846},
    {2054.002929, -1178.910888, 22.609416, -0.372837, -1.661748, 19.699846},
    {2050.662353, -1182.614257, 22.497812, -0.372837, -7.661748, 19.699846},
    {2047.017456, -1179.343994, 22.156454, -0.372837, -7.661748, 19.699846},
    {2045.640380, -1173.817504, 22.222015, -0.487516, -7.874667, -8.100689},
    {2044.780395, -1167.864013, 22.318561, -0.460515, -7.796722, 1.299568},
    {2037.220581, -1177.220947, 22.292041, -0.372834, -1.661741, 38.799839},
    {2038.836669, -1173.405395, 22.385133, -0.372834, -1.661741, 38.799839},
    {2034.672119, -1170.364990, 22.313888, -0.372834, -1.661741, 38.799839},
    {2042.219238, -1178.437500, 22.299411, -0.372834, -1.661741, 38.799839},
    {2040.274536, -1183.030151, 22.187807, -0.372834, -7.661741, 38.799839},
    {2035.760131, -1181.132568, 21.846448, -0.372834, -7.661741, 38.799839},
    {2032.650512, -1176.360839, 21.912010, -0.487517, -7.874659, 10.999300},
    {2029.889770, -1171.016601, 22.008556, -0.460515, -7.796714, 20.399559},
    {2029.400634, -1157.987915, 21.942035, -0.372830, -1.661735, 69.799819},
    {2028.820800, -1153.884887, 22.035127, -0.372830, -1.661735, 69.799819},
    {2023.685058, -1153.423706, 21.963882, -0.372830, -1.661735, 69.799819},
    {2034.311889, -1156.456176, 21.949405, -0.372830, -1.661735, 69.799819},
    {2035.010375, -1161.394409, 21.837800, -0.372830, -7.661735, 69.799819},
    {2030.163330, -1162.093017, 21.496442, -0.372830, -7.661735, 69.799819},
    {2025.040405, -1159.604370, 21.562004, -0.487516, -7.874651, 41.999290},
    {2019.921386, -1156.445312, 21.658550, -0.460512, -7.796707, 51.399547}
};

// Pagar pembatas Verona Mower (3 segmen) + papan "{Verona Mower}"
static const Float:gSideMowerFence[3][6] =
{
    { 2113.670898, -1185.412963, 23.410762, 0.039101, -1.399432, 89.200439 },
    { 2113.728271, -1181.274414, 23.511877, 0.039101, -1.399432, 89.200439 },
    { 2113.786376, -1177.135864, 23.612991, 0.039101, -1.399432, 89.200439 }
};
#define SIDEJOB_MOWER_SIGN_X 2124.583251
#define SIDEJOB_MOWER_SIGN_Y -1178.859741
#define SIDEJOB_MOWER_SIGN_Z 26.545028

// ===========================================================================
// 2. STATE PER-PEMAIN (handle objek dinamis & cooldown)
// ===========================================================================

static STREAMER_TAG_OBJECT:gSideGrassObj[MAX_PLAYERS][107];
static STREAMER_TAG_AREA:gSideGrassArea[MAX_PLAYERS][107];
static STREAMER_TAG_OBJECT:gSideFenceObj[MAX_PLAYERS][4];
static STREAMER_TAG_OBJECT:gSidePalletObj[MAX_PLAYERS];
static STREAMER_TAG_OBJECT:gSideCarryObj[MAX_PLAYERS];
static STREAMER_TAG_MAP_ICON:gSideBinIcon[MAX_PLAYERS][SIDEJOB_TRASH_COUNT];

// Cooldown TIDAK ikut di-reset JobWorker_ResetPlayer (anti reconnect-farming)
static gSideJobCooldown[MAX_PLAYERS];
// Vehicle id -> pemilik shift (hanya pemilik boleh mengendarai kendaraan shift)
static gSideJobVehOwner[MAX_VEHICLES];

// ===========================================================================
// 3. HELPER UMUM
// ===========================================================================

static stock SideJob_GetName(E_SIDEJOB_KIND:kind, dest[], len)
{
    switch (kind)
    {
        case SIDEJOB_FORKLIFT:    format(dest, len, "Forklift");
        case SIDEJOB_MOWING:      format(dest, len, "Petani Rumput");
        case SIDEJOB_SWEEPER:     format(dest, len, "Sweeper Kota");
        case SIDEJOB_TRASHMASTER: format(dest, len, "Trashmaster");
        default:                 format(dest, len, "Sidejob");
    }
    return 1;
}

static stock SideJob_GetDepot(E_SIDEJOB_KIND:kind, &Float:x, &Float:y, &Float:z)
{
    switch (kind)
    {
        case SIDEJOB_FORKLIFT:
        {
            x = SIDEJOB_FORKLIFT_DEPOT_X; y = SIDEJOB_FORKLIFT_DEPOT_Y; z = SIDEJOB_FORKLIFT_DEPOT_Z;
        }
        case SIDEJOB_MOWING:
        {
            x = SIDEJOB_MOWING_DEPOT_X; y = SIDEJOB_MOWING_DEPOT_Y; z = SIDEJOB_MOWING_DEPOT_Z;
        }
        case SIDEJOB_SWEEPER:
        {
            x = SIDEJOB_SWEEPER_DEPOT_X; y = SIDEJOB_SWEEPER_DEPOT_Y; z = SIDEJOB_SWEEPER_DEPOT_Z;
        }
        case SIDEJOB_TRASHMASTER:
        {
            x = SIDEJOB_TRASH_DEPOT_X; y = SIDEJOB_TRASH_DEPOT_Y; z = SIDEJOB_TRASH_DEPOT_Z;
        }
        default:
        {
            x = 0.0; y = 0.0; z = 0.0;
        }
    }
    return 1;
}

static stock SideJob_GetVehicleSpawn(E_SIDEJOB_KIND:kind, &Float:x, &Float:y, &Float:z, &Float:a)
{
    switch (kind)
    {
        case SIDEJOB_FORKLIFT:
        {
            x = SIDEJOB_FORKLIFT_VEH_X; y = SIDEJOB_FORKLIFT_VEH_Y; z = SIDEJOB_FORKLIFT_VEH_Z; a = SIDEJOB_FORKLIFT_VEH_A;
        }
        case SIDEJOB_MOWING:
        {
            x = SIDEJOB_MOWING_VEH_X; y = SIDEJOB_MOWING_VEH_Y; z = SIDEJOB_MOWING_VEH_Z; a = SIDEJOB_MOWING_VEH_A;
        }
        case SIDEJOB_SWEEPER:
        {
            x = SIDEJOB_SWEEPER_VEH_X; y = SIDEJOB_SWEEPER_VEH_Y; z = SIDEJOB_SWEEPER_VEH_Z; a = SIDEJOB_SWEEPER_VEH_A;
        }
        case SIDEJOB_TRASHMASTER:
        {
            x = SIDEJOB_TRASH_VEH_X; y = SIDEJOB_TRASH_VEH_Y; z = SIDEJOB_TRASH_VEH_Z; a = SIDEJOB_TRASH_VEH_A;
        }
        default:
        {
            x = 0.0; y = 0.0; z = 0.0; a = 0.0;
        }
    }
    return 1;
}

static stock SideJob_GetVehicleModel(E_SIDEJOB_KIND:kind)
{
    switch (kind)
    {
        case SIDEJOB_FORKLIFT:    return SIDEJOB_FORKLIFT_MODEL;
        case SIDEJOB_MOWING:      return SIDEJOB_MOWING_MODEL;
        case SIDEJOB_SWEEPER:     return SIDEJOB_SWEEPER_MODEL;
        case SIDEJOB_TRASHMASTER: return SIDEJOB_TRASHMASTER_MODEL;
        case SIDEJOB_NONE:        return 0;
        case SIDEJOB_KIND_COUNT:  return 0;
    }
    return 0;
}

static stock SideJob_GetPlate(E_SIDEJOB_KIND:kind, dest[], len)
{
    switch (kind)
    {
        case SIDEJOB_FORKLIFT:    format(dest, len, "FORKLIFT");
        case SIDEJOB_MOWING:      format(dest, len, "MOWING");
        case SIDEJOB_SWEEPER:     format(dest, len, "SWEEPER");
        case SIDEJOB_TRASHMASTER: format(dest, len, "TRASHMASTER");
        default:                 format(dest, len, "SIDEJOB");
    }
    return 1;
}

// Cooldown sidejob DINONAKTIFKAN TOTAL untuk semua jenis (revisi 2026-12-09).
// Fungsi dipertahankan agar pemanggil lama tetap kompilasi & nilainya konsisten 0.
static stock SideJob_GetCooldownSec(E_SIDEJOB_KIND:kind)
{
    #pragma unused kind
    return 0;
}

static stock SideJob_GetSkin(E_SIDEJOB_KIND:kind)
{
    switch (kind)
    {
        case SIDEJOB_FORKLIFT:    return SIDEJOB_SKIN_FORKLIFT;
        case SIDEJOB_MOWING:      return SIDEJOB_SKIN_MOWING;
        case SIDEJOB_SWEEPER:     return SIDEJOB_SKIN_SWEEPER;
        case SIDEJOB_TRASHMASTER: return SIDEJOB_SKIN_TRASHMASTER;
        case SIDEJOB_NONE:        return 0;
        case SIDEJOB_KIND_COUNT:  return 0;
    }
    return 0;
}

// Upah penuh per shift
static stock SideJob_GetMaxPay(E_SIDEJOB_KIND:kind)
{
    switch (kind)
    {
        case SIDEJOB_FORKLIFT:    return SIDEJOB_FORKLIFT_PAY;
        case SIDEJOB_MOWING:      return SIDEJOB_MOWING_PAY_CLUMP * 107 + SIDEJOB_MOWING_BONUS;
        case SIDEJOB_SWEEPER:     return SIDEJOB_SWEEPER_PAY_POINT * (SIDEJOB_SWEEPER_ROUTE_COUNT - 1) + SIDEJOB_SWEEPER_BONUS;
        case SIDEJOB_TRASHMASTER: return SIDEJOB_TRASH_PAY;
        case SIDEJOB_NONE:        return 0;
        case SIDEJOB_KIND_COUNT:  return 0;
    }
    return 0;
}

// Jumlah target wajib untuk menerima upah penuh
static stock SideJob_GetMaxTarget(E_SIDEJOB_KIND:kind)
{
    switch (kind)
    {
        case SIDEJOB_FORKLIFT:    return SIDEJOB_FORKLIFT_PALLETS;
        case SIDEJOB_MOWING:      return 107;
        case SIDEJOB_SWEEPER:     return SIDEJOB_SWEEPER_ROUTE_COUNT - 1;
        case SIDEJOB_TRASHMASTER: return SIDEJOB_TRASH_COUNT;
        case SIDEJOB_NONE:        return 1;
        case SIDEJOB_KIND_COUNT:  return 1;
    }
    return 1;
}

// ===========================================================================
// 4. WORLD MARKER DEPOT (Label + Pickup + Map Icon) - statis & global
// ===========================================================================

stock SideJob_InitAll()
{
    for (new k = 0; k < SIDEJOB_DEPOT_SLOTS; k++)
    {
        gSideJobDepotLbl[k] = STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID;
        gSideJobDepotPickup[k] = STREAMER_TAG_PICKUP:INVALID_STREAMER_ID;
        gSideJobDepotIcon[k] = STREAMER_TAG_MAP_ICON:INVALID_STREAMER_ID;
    }

    new Float:dx, Float:dy, Float:dz;
    new label[176];

    // 1. Forklift
    SideJob_GetDepot(SIDEJOB_FORKLIFT, dx, dy, dz);
    format(label, sizeof(label),
        "{F5C842}[FOREMAN GUDANG]\n{FFFFFF}Sidejob Forklift - 6 Palet - Upah $1.550");
    gSideJobDepotLbl[SIDEJOB_SLOT_FORKLIFT] = CreateDynamic3DTextLabel(
        label, 0xFFFFFFFF, dx, dy, dz + 0.6, 16.0, INVALID_PLAYER_ID, INVALID_VEHICLE_ID, 1, 0, 0);
    gSideJobDepotPickup[SIDEJOB_SLOT_FORKLIFT] = CreateDynamicPickup(1239, 23, dx, dy, dz, 0, 0);
    gSideJobDepotIcon[SIDEJOB_SLOT_FORKLIFT] = CreateDynamicMapIcon(dx, dy, dz, 56, 0, 0, 0, -1, 250.0, MAPICON_LOCAL);

    // 2. Mowing
    SideJob_GetDepot(SIDEJOB_MOWING, dx, dy, dz);
    format(label, sizeof(label),
        "{22C55E}[FOREMAN VERONA MOWER]\n{FFFFFF}Sidejob Petani Rumput - 107 Rumpun - Upah $1.584");
    gSideJobDepotLbl[SIDEJOB_SLOT_MOWING] = CreateDynamic3DTextLabel(
        label, 0xFFFFFFFF, dx, dy, dz + 0.6, 16.0, INVALID_PLAYER_ID, INVALID_VEHICLE_ID, 1, 0, 0);
    gSideJobDepotPickup[SIDEJOB_SLOT_MOWING] = CreateDynamicPickup(1239, 23, dx, dy, dz, 0, 0);
    gSideJobDepotIcon[SIDEJOB_SLOT_MOWING] = CreateDynamicMapIcon(dx, dy, dz, 56, 0, 0, 0, -1, 250.0, MAPICON_LOCAL);

    // 3. Sweeper
    SideJob_GetDepot(SIDEJOB_SWEEPER, dx, dy, dz);
    format(label, sizeof(label),
        "{38BDF8}[FOREMAN SWEEPER KOTA]\n{FFFFFF}Sidejob Sweeper - 14 Titik Rute - Upah $1.140");
    gSideJobDepotLbl[SIDEJOB_SLOT_SWEEPER] = CreateDynamic3DTextLabel(
        label, 0xFFFFFFFF, dx, dy, dz + 0.6, 16.0, INVALID_PLAYER_ID, INVALID_VEHICLE_ID, 1, 0, 0);
    gSideJobDepotPickup[SIDEJOB_SLOT_SWEEPER] = CreateDynamicPickup(1239, 23, dx, dy, dz, 0, 0);
    gSideJobDepotIcon[SIDEJOB_SLOT_SWEEPER] = CreateDynamicMapIcon(dx, dy, dz, 56, 0, 0, 0, -1, 250.0, MAPICON_LOCAL);

    // 4. Trashmaster
    SideJob_GetDepot(SIDEJOB_TRASHMASTER, dx, dy, dz);
    format(label, sizeof(label),
        "{A855F7}[FOREMAN TRASHMASTER]\n{FFFFFF}Sidejob Sampah - 25 Container - Upah $2.000");
    gSideJobDepotLbl[SIDEJOB_SLOT_TRASHMASTER] = CreateDynamic3DTextLabel(
        label, 0xFFFFFFFF, dx, dy, dz + 0.6, 16.0, INVALID_PLAYER_ID, INVALID_VEHICLE_ID, 1, 0, 0);
    gSideJobDepotPickup[SIDEJOB_SLOT_TRASHMASTER] = CreateDynamicPickup(1239, 23, dx, dy, dz, 0, 0);
    gSideJobDepotIcon[SIDEJOB_SLOT_TRASHMASTER] = CreateDynamicMapIcon(dx, dy, dz, 56, 0, 0, 0, -1, 250.0, MAPICON_LOCAL);

    printf("[SIDEJOB] 4 Depot Sidejob terpasang (Forklift / Mowing / Sweeper / Trashmaster).");
    return 1;
}

stock SideJob_DestroyAll()
{
    for (new k = 0; k < SIDEJOB_DEPOT_SLOTS; k++)
    {
        if (gSideJobDepotLbl[k] != STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID)
        {
            DestroyDynamic3DTextLabel(gSideJobDepotLbl[k]);
            gSideJobDepotLbl[k] = STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID;
        }
        if (gSideJobDepotPickup[k] != STREAMER_TAG_PICKUP:INVALID_STREAMER_ID)
        {
            DestroyDynamicPickup(gSideJobDepotPickup[k]);
            gSideJobDepotPickup[k] = STREAMER_TAG_PICKUP:INVALID_STREAMER_ID;
        }
        if (gSideJobDepotIcon[k] != STREAMER_TAG_MAP_ICON:INVALID_STREAMER_ID)
        {
            DestroyDynamicMapIcon(gSideJobDepotIcon[k]);
            gSideJobDepotIcon[k] = STREAMER_TAG_MAP_ICON:INVALID_STREAMER_ID;
        }
    }
    return 1;
}

// ===========================================================================
// 5. CLEANUP (0 sisa objek / kendaraan / rute kuning)
// ===========================================================================

static stock SideJob_DestroyObjects(playerid)
{
    for (new i = 0; i < 107; i++)
    {
        if (gSideGrassObj[playerid][i] != STREAMER_TAG_OBJECT:INVALID_STREAMER_ID)
        {
            DestroyDynamicObject(gSideGrassObj[playerid][i]);
            gSideGrassObj[playerid][i] = STREAMER_TAG_OBJECT:INVALID_STREAMER_ID;
        }
        if (gSideGrassArea[playerid][i] != STREAMER_TAG_AREA:INVALID_STREAMER_ID)
        {
            DestroyDynamicArea(gSideGrassArea[playerid][i]);
            gSideGrassArea[playerid][i] = STREAMER_TAG_AREA:INVALID_STREAMER_ID;
        }
    }
    for (new i = 0; i < 4; i++)
    {
        if (gSideFenceObj[playerid][i] != STREAMER_TAG_OBJECT:INVALID_STREAMER_ID)
        {
            DestroyDynamicObject(gSideFenceObj[playerid][i]);
            gSideFenceObj[playerid][i] = STREAMER_TAG_OBJECT:INVALID_STREAMER_ID;
        }
    }
    if (gSidePalletObj[playerid] != STREAMER_TAG_OBJECT:INVALID_STREAMER_ID)
    {
        DestroyDynamicObject(gSidePalletObj[playerid]);
        gSidePalletObj[playerid] = STREAMER_TAG_OBJECT:INVALID_STREAMER_ID;
    }
    if (gSideCarryObj[playerid] != STREAMER_TAG_OBJECT:INVALID_STREAMER_ID)
    {
        DestroyDynamicObject(gSideCarryObj[playerid]);
        gSideCarryObj[playerid] = STREAMER_TAG_OBJECT:INVALID_STREAMER_ID;
    }
    for (new i = 0; i < SIDEJOB_TRASH_COUNT; i++)
    {
        if (gSideBinIcon[playerid][i] != STREAMER_TAG_MAP_ICON:INVALID_STREAMER_ID)
        {
            DestroyDynamicMapIcon(gSideBinIcon[playerid][i]);
            gSideBinIcon[playerid][i] = STREAMER_TAG_MAP_ICON:INVALID_STREAMER_ID;
        }
    }
    return 1;
}

// Reset state per-pemain (dipakai JobWorker_ResetPlayer)
public SideJob_ResetPlayer(playerid)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS) return 0;

    gJobPlayer[playerid][jpSideActive] = false;
    gJobPlayer[playerid][jpSideKind] = SIDEJOB_NONE;
    gJobPlayer[playerid][jpSideVehId] = INVALID_VEHICLE_ID;
    gJobPlayer[playerid][jpSideStep] = 0;
    gJobPlayer[playerid][jpSideCarry] = 0;
    gJobPlayer[playerid][jpSideExitSec] = 0;
    gJobPlayer[playerid][jpSideTimer] = -1;
    gJobPlayer[playerid][jpSidePalletCount] = 0;
    gJobPlayer[playerid][jpSideGrassCount] = 0;
    gJobPlayer[playerid][jpSideRouteIdx] = 0;
    gJobPlayer[playerid][jpSideProgress] = 0;
    gJobPlayer[playerid][jpSideCtxId] = 0;
    gJobPlayer[playerid][jpSideCpLocked] = false;
    gJobPlayer[playerid][jpSideFrozen] = false;
    gJobPlayer[playerid][jpSideDropIdx] = 0;

    for (new i = 0; i < 107; i++)
    {
        gSideGrassObj[playerid][i] = STREAMER_TAG_OBJECT:INVALID_STREAMER_ID;
        gSideGrassArea[playerid][i] = STREAMER_TAG_AREA:INVALID_STREAMER_ID;
    }
    for (new i = 0; i < 4; i++) gSideFenceObj[playerid][i] = STREAMER_TAG_OBJECT:INVALID_STREAMER_ID;
    gSidePalletObj[playerid] = STREAMER_TAG_OBJECT:INVALID_STREAMER_ID;
    gSideCarryObj[playerid] = STREAMER_TAG_OBJECT:INVALID_STREAMER_ID;
    for (new i = 0; i < SIDEJOB_TRASH_COUNT; i++)
    {
        gSideBinIcon[playerid][i] = STREAMER_TAG_MAP_ICON:INVALID_STREAMER_ID;
    }
    return 1;
}

public SideJob_CancelAll(playerid, bool:silent)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS) return 0;
    if (!gJobPlayer[playerid][jpSideActive]) return 0;

    new E_SIDEJOB_KIND:kind = gJobPlayer[playerid][jpSideKind];
    new name[32];
    SideJob_GetName(kind, name, sizeof(name));

    if (gJobPlayer[playerid][jpSideTimer] != -1)
    {
        KillTimer(gJobPlayer[playerid][jpSideTimer]);
        gJobPlayer[playerid][jpSideTimer] = -1;
    }

    // Rute kuning dimatikan TOTAL, waypoint ungu pemain TIDAK tersentuh
    Minimap_ClearJobCheckpoint(playerid);

    SideJob_DestroyObjects(playerid);

    new vid = gJobPlayer[playerid][jpSideVehId];
    if (vid != INVALID_VEHICLE_ID && vid > 0 && vid < MAX_VEHICLES)
    {
        if (IsValidVehicle(vid))
        {
            DestroyVehicle(vid);
            Veh_ClearRuntime(vid);
        }
        gSideJobVehOwner[vid] = INVALID_PLAYER_ID;
    }

    if (IsPlayerConnected(playerid))
    {
        RemovePlayerAttachedObject(playerid, JOB_ATTACH_SLOT);
        ClearAnimations(playerid, SYNC_ALL);
        SetPlayerSpecialAction(playerid, SPECIAL_ACTION_NONE);
        Hud_StopProgress(playerid, true);
        if (!silent)
        {
            new msg[176];
            format(msg, sizeof(msg),
                "Shift %s dihentikan. Kendaraan, objek kerja, dan rute kuning sudah dibersihkan.",
                name);
            Hud_Notify(playerid, "warning", "Sidejob Dihentikan", msg, 4200);
        }
    }

    gJobPlayer[playerid][jpSideActive] = false;
    gJobPlayer[playerid][jpSideKind] = SIDEJOB_NONE;
    gJobPlayer[playerid][jpSideVehId] = INVALID_VEHICLE_ID;
    gJobPlayer[playerid][jpSideStep] = 0;
    gJobPlayer[playerid][jpSideCarry] = 0;
    gJobPlayer[playerid][jpSideExitSec] = 0;
    gJobPlayer[playerid][jpSideTimer] = -1;
    gJobPlayer[playerid][jpSidePalletCount] = 0;
    gJobPlayer[playerid][jpSideGrassCount] = 0;
    gJobPlayer[playerid][jpSideRouteIdx] = 0;
    gJobPlayer[playerid][jpSideProgress] = 0;
    gJobPlayer[playerid][jpSideCtxId] = 0;
    gJobPlayer[playerid][jpSideCpLocked] = false;
    gJobPlayer[playerid][jpSideFrozen] = false;
    gJobPlayer[playerid][jpSideDropIdx] = 0;
    gJobPlayer[playerid][jpSideSeq]++;
    return 1;
}

// ===========================================================================
// 6. MULAI SHIFT
// ===========================================================================

stock bool:SideJob_TryStart(playerid, E_SIDEJOB_KIND:kind)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS || !IsPlayerConnected(playerid)) return false;

    if (kind <= SIDEJOB_NONE || kind >= SIDEJOB_KIND_COUNT)
    {
        Hud_Notify(playerid, "error", "Sidejob", "Jenis sidejob tidak dikenal.", 3000);
        return false;
    }
    if (!gPlayer[playerid][pLoggedIn] || !gPlayer[playerid][pSpawned])
    {
        Hud_Notify(playerid, "error", "Sidejob", "Anda harus login dan sudah spawn di kota.", 3200);
        return false;
    }
    if (gJobPlayer[playerid][jpSideActive])
    {
        Hud_Notify(playerid, "warning", "Sidejob",
            "Anda masih menjalankan shift sidejob sebelumnya. Akhiri shift itu lewat NPC Foreman terlebih dahulu.", 4000);
        return false;
    }
    if (gJobPlayer[playerid][jpDelivActive] || gJobPlayer[playerid][jpBusActive])
    {
        Hud_Notify(playerid, "warning", "Sidejob",
            "Selesaikan misi Kurir Paket / Supir Bus yang sedang berjalan terlebih dahulu.", 3600);
        return false;
    }
    if (Inv_IsTxBusy(playerid) || gJobPlayer[playerid][jpTxBusy])
    {
        Hud_Notify(playerid, "warning", "Sidejob",
            "Tunggu transaksi Anda selesai sebelum memulai shift.", 3200);
        return false;
    }
    // REVISI 2026-12-09: cooldown sidejob DINONAKTIFKAN TOTAL.
    // Pemain boleh langsung memulai shift sidejob lagi setelah menyelesaikan
    // atau membatalkan shift sebelumnya (tidak ada pesan "tunggu X detik").
    if (gPlayer[playerid][pKnockedDown])
    {
        Hud_Notify(playerid, "error", "Sidejob", "Anda sedang pingsan. Tidak bisa memulai shift sekarang.", 3200);
        return false;
    }

    // Validasi jarak depot (anti teleport / lompati peta)
    new Float:dx, Float:dy, Float:dz;
    SideJob_GetDepot(kind, dx, dy, dz);
    if (!IsPlayerInRangeOfPoint(playerid, 12.0, dx, dy, dz))
    {
        new msg[144], name[32];
        SideJob_GetName(kind, name, sizeof(name));
        format(msg, sizeof(msg), "Anda harus berada di area Depot %s untuk memulai shift.", name);
        Hud_Notify(playerid, "warning", "Sidejob", msg, 4200);
        return false;
    }

    // Spawn kendaraan shift
    new Float:vx, Float:vy, Float:vz, Float:va;
    SideJob_GetVehicleSpawn(kind, vx, vy, vz, va);
    new plate[16];
    SideJob_GetPlate(kind, plate, sizeof(plate));

    new vid = Veh_SpawnJobVehicle(playerid, SideJob_GetVehicleModel(kind), vx, vy, vz, va, 126, 126, plate);
    if (vid == INVALID_VEHICLE_ID)
    {
        Hud_Notify(playerid, "error", "Sidejob", "Gagal membuat kendaraan shift. Coba lagi sebentar.", 3600);
        return false;
    }
    gSideJobVehOwner[vid] = playerid;

    gJobPlayer[playerid][jpSideActive] = true;
    gJobPlayer[playerid][jpSideKind] = kind;
    gJobPlayer[playerid][jpSideVehId] = vid;
    gJobPlayer[playerid][jpSideStep] = 0;
    gJobPlayer[playerid][jpSideCarry] = 0;
    gJobPlayer[playerid][jpSideExitSec] = 0;
    gJobPlayer[playerid][jpSideTimer] = -1;
    gJobPlayer[playerid][jpSidePalletCount] = 0;
    gJobPlayer[playerid][jpSideGrassCount] = 0;
    gJobPlayer[playerid][jpSideRouteIdx] = 0;
    gJobPlayer[playerid][jpSideProgress] = 0;
    gJobPlayer[playerid][jpSideCtxId] = 0;
    gJobPlayer[playerid][jpSideSeq]++;

    new name[32], msg[176];
    SideJob_GetName(kind, name, sizeof(name));

    // Persiapan area per jenis sidejob
    if (kind == SIDEJOB_MOWING) SideJob_Mowing_SpawnGrass(playerid);
    else if (kind == SIDEJOB_SWEEPER) SideJob_Sweeper_NextPoint(playerid, 0);
    else if (kind == SIDEJOB_TRASHMASTER) SideJob_Trash_SpawnBins(playerid);
    else if (kind == SIDEJOB_FORKLIFT) SideJob_Forklift_NextTarget(playerid);

    format(msg, sizeof(msg),
        "Shift %s dimulai. Kendaraan shift sudah dekat. Ikuti rute kuning pada minimap dan kembali ke depot untuk menerima upah.",
        name);
    Hud_Notify(playerid, "success", "Sidejob Mulai", msg, 5200);
    return true;
}

// ===========================================================================
// 7. AKHIRI SHIFT + PEMBAYARAN ATOMIK
// ===========================================================================

stock bool:SideJob_Stop(playerid)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS) return false;
    if (!gJobPlayer[playerid][jpSideActive]) return false;

    new E_SIDEJOB_KIND:kind = gJobPlayer[playerid][jpSideKind];
    new done = gJobPlayer[playerid][jpSideProgress];
    new maxT = SideJob_GetMaxTarget(kind);
    new name[32];
    SideJob_GetName(kind, name, sizeof(name));

    new seq = gJobPlayer[playerid][jpSideSeq];
    new bool:completed = (done >= maxT);

    // Upah proporsional bila target belum tuntas (anti farming)
    new pay = SideJob_GetMaxPay(kind);
    if (!completed)
    {
        pay = (pay * done) / maxT;
    }

    SideJob_CancelAll(playerid, true);
    // Cooldown nonaktif: tidak menyimpan waktu tunggu apa pun setelah shift.
    gSideJobCooldown[playerid] = 0;

    if (pay <= 0)
    {
        new msg[160];
        format(msg, sizeof(msg),
            "Shift %s berakhir tanpa target Tercapai. Tidak ada upah yang dibayarkan.",
            name);
        Hud_Notify(playerid, "warning", "Sidejob Selesai", msg, 4200);
        return true;
    }

    if (!Econ_Credit(playerid, ECON_WALLET_CASH, pay, "job_sidejob", name,
        "Upah sidejob selesai", "OnSideJobPayDone", seq))
    {
        new msg[176];
        format(msg, sizeof(msg),
            "Shift %s selesai, namun pembayaran tertunda (transaksi aktif). Upah $%d masuk sebentar lagi.",
            name, pay);
        Hud_Notify(playerid, "warning", "Sidejob Selesai", msg, 4600);
    }
    else
    {
        new msg[176];
        format(msg, sizeof(msg),
            "Shift %s selesai. Upah $%d sedang dikirim ke dompet tunai Anda.",
            name, pay);
        Hud_Notify(playerid, "success", "Sidejob Selesai", msg, 4600);
    }
    return true;
}

// Akhiri shift sidejob tertentu (dipakai aksi ox_target "Akhiri Shift ...").
// Bila pemain sedang menjalankan shift jenis lain -> ditolak dengan notifikasi (0 silent return).
stock bool:SideJob_StopByKind(playerid, E_SIDEJOB_KIND:kind)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS || !IsPlayerConnected(playerid)) return false;
    if (!gJobPlayer[playerid][jpSideActive])
    {
        Hud_Notify(playerid, "warning", "Sidejob",
            "Anda sedang tidak menjalankan shift sidejob apa pun.", 3000);
        return false;
    }
    if (gJobPlayer[playerid][jpSideKind] != kind)
    {
        new curName[32], wantName[32];
        SideJob_GetName(gJobPlayer[playerid][jpSideKind], curName, sizeof(curName));
        SideJob_GetName(kind, wantName, sizeof(wantName));
        new msg[176];
        format(msg, sizeof(msg),
            "Shift aktif Anda adalah %s, bukan %s. Akhiri shift %s terlebih dahulu.",
            curName, wantName, curName);
        Hud_Notify(playerid, "warning", "Sidejob", msg, 4200);
        return false;
    }
    return SideJob_Stop(playerid);
}

public OnSideJobPayDone(charId, playerid, ok, extraArg)
{
    #pragma unused charId, extraArg
    if (playerid < 0 || playerid >= MAX_PLAYERS || !IsPlayerConnected(playerid)) return 1;
    if (ok != 1) return 1;

    Hud_Notify(playerid, "success", "Gaji Sidejob Masuk",
        "Upah sidejob Anda telah masuk ke dompet tunai. Terima kasih sudah bekerja!", 4800);
    return 1;
}

// ===========================================================================
// 8. TICK PER DETIK (cooldown + timeout keluar kendaraan)
// ===========================================================================

public SideJob_OnSecondTick()
{
    for (new idx = 0; idx < gConnectedCount; idx++)
    {
        new p = gConnectedPlayers[idx];
        if (!IsPlayerConnected(p) || !gPlayer[p][pLoggedIn]) continue;

        if (gSideJobCooldown[p] > 0)
        {
            gSideJobCooldown[p]--;
        }

        if (!gJobPlayer[p][jpSideActive]) continue;

        // Timeout keluar kendaraan shift (> 60 detik) -> shift batal
        if (gJobPlayer[p][jpSideExitSec] > 0)
        {
            gJobPlayer[p][jpSideExitSec]--;
            if (gJobPlayer[p][jpSideExitSec] <= 0)
            {
                new name[32], msg[176];
                SideJob_GetName(gJobPlayer[p][jpSideKind], name, sizeof(name));
                format(msg, sizeof(msg),
                    "Anda terlalu lama di luar kendaraan shift %s. Shift dibatalkan otomatis.",
                    name);
                Hud_Notify(p, "error", "Shift Dihentikan", msg, 4800);
                SideJob_CancelAll(p, true);
            }
        }
    }
    return 1;
}

// ===========================================================================
// 9. STATE CHANGE (hanya pekerja shift boleh mengendarai kendaraan shift)
// ===========================================================================

stock SideJob_OnPlayerStateChange(playerid, PLAYER_STATE:newstate, PLAYER_STATE:oldstate)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS) return 0;
    if (!gJobPlayer[playerid][jpSideActive]) return 0;

    new vid = gJobPlayer[playerid][jpSideVehId];
    if (vid == INVALID_VEHICLE_ID || vid <= 0 || vid >= MAX_VEHICLES || !IsValidVehicle(vid)) return 0;

    if (newstate == PLAYER_STATE_DRIVER)
    {
        if (GetPlayerVehicleID(playerid) == vid)
        {
            gJobPlayer[playerid][jpSideExitSec] = 0;
            return 1;
        }
        // Orang lain mencoba mengendarai kendaraan shift milik pekerja
        RemovePlayerFromVehicle(playerid);
        Hud_Notify(playerid, "error", "Kendaraan Shift",
            "Kendaraan shift ini dipakai oleh pekerja lain. Kembali ke kendaraan Anda sendiri.", 3600);
        return 1;
    }

    if (oldstate == PLAYER_STATE_DRIVER)
    {
        // Keluar dari kendaraan shift -> mulai hitung timeout
        if (GetPlayerVehicleID(playerid) != vid)
        {
            gJobPlayer[playerid][jpSideExitSec] = SIDEJOB_EXIT_TIMEOUT_SEC;
            new name[32], msg[176];
            SideJob_GetName(gJobPlayer[playerid][jpSideKind], name, sizeof(name));
            format(msg, sizeof(msg),
                "Anda keluar dari kendaraan shift %s. Kembali dalam %d detik atau shift dibatalkan.",
                name, SIDEJOB_EXIT_TIMEOUT_SEC);
            Hud_Notify(playerid, "warning", "Kembali ke Kendaraan", msg, 4200);
        }
    }
    return 1;
}

// ===========================================================================
// 10. FORKLIFT - palet (2912), ambil & antar, timing_bar CEF saat menurunkan
// ===========================================================================

// Tentukan tujuan berikutnya: titik ambil (belum ada palet) atau titik antar
static stock SideJob_Forklift_NextTarget(playerid)
{
    new Float:tx, Float:ty, Float:tz;
    new msg[176];

    if (!gJobPlayer[playerid][jpSideCarry])
    {
        tx = SIDEJOB_FORKLIFT_PICK_X;
        ty = SIDEJOB_FORKLIFT_PICK_Y;
        tz = SIDEJOB_FORKLIFT_PICK_Z;
        format(msg, sizeof(msg),
            "Ambil palet di titik muat. Rute kuning sudah diperbarui.");
    }
    else
    {
        new idx = random(3);
        gJobPlayer[playerid][jpSideDropIdx] = idx;
        tx = gSideForkliftDrops[idx][0];
        ty = gSideForkliftDrops[idx][1];
        tz = gSideForkliftDrops[idx][2];
        format(msg, sizeof(msg),
            "Antar palet ke titik pembongkaran. Rute kuning sudah diperbarui.");
    }

    gJobPlayer[playerid][jpSideCpLocked] = false;
    Minimap_SetJobCheckpoint(playerid, tx, ty, tz, 4.5);
    Hud_Notify(playerid, "info", "Forklift", msg, 3600);
    return 1;
}

// Pasang ulang rute ke titik bongkar TERAKHIR (dipakai saat gagal / ESC)
// agar pemain bisa langsung memicu minigame ulang di titik yang sama.
static stock SideJob_Forklift_KeepDropTarget(playerid)
{
    new idx = gJobPlayer[playerid][jpSideDropIdx];
    if (idx < 0 || idx > 2) idx = 0;
    gJobPlayer[playerid][jpSideCpLocked] = false;
    Minimap_SetJobCheckpoint(playerid,
        gSideForkliftDrops[idx][0], gSideForkliftDrops[idx][1], gSideForkliftDrops[idx][2],
        SIDEJOB_FORKLIFT_CP_RADIUS);
    return 1;
}

static stock SideJob_Forklift_AttachPallet(playerid)
{
    new vid = gJobPlayer[playerid][jpSideVehId];
    if (vid == INVALID_VEHICLE_ID || vid <= 0 || vid >= MAX_VEHICLES || !IsValidVehicle(vid)) return 0;

    if (gSidePalletObj[playerid] != STREAMER_TAG_OBJECT:INVALID_STREAMER_ID)
    {
        DestroyDynamicObject(gSidePalletObj[playerid]);
        gSidePalletObj[playerid] = STREAMER_TAG_OBJECT:INVALID_STREAMER_ID;
    }

    gSidePalletObj[playerid] = CreateDynamicObject(SIDEJOB_PALLET_MODEL,
        0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0, 0, -1, 40.0, 40.0);
    AttachDynamicObjectToVehicle(gSidePalletObj[playerid], vid, 0.0, 0.5, 0.0, 0.0, 0.0, 0.0);
    gJobPlayer[playerid][jpSideCarry] = 1;
    return 1;
}

static stock SideJob_Forklift_DetachPallet(playerid)
{
    if (gSidePalletObj[playerid] != STREAMER_TAG_OBJECT:INVALID_STREAMER_ID)
    {
        DestroyDynamicObject(gSidePalletObj[playerid]);
        gSidePalletObj[playerid] = STREAMER_TAG_OBJECT:INVALID_STREAMER_ID;
    }
    gJobPlayer[playerid][jpSideCarry] = 0;
    return 1;
}

// ---------------------------------------------------------------------------
// Kunci / buka checkpoint selama minigame CEF terbuka.
// Mencegah `Job_OnEnterCheckpoint` memicu minigame berulang setiap tick
// selama pemain masih diam di dalam radius checkpoint pembongkaran.
// ---------------------------------------------------------------------------

static stock SideJob_LockCheckpoint(playerid)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS) return 0;
    gJobPlayer[playerid][jpSideCpLocked] = true;
    // Checkpoint fisik dimatikan sementara; rute kuning tetap tersimpan di state
    // sehingga bisa dipasang ulang setelah minigame selesai.
    DisablePlayerCheckpoint(playerid);
    gPlayer[playerid][pJobCpActive] = false;
    return 1;
}

// Bekukan kendaraan shift + alihkan fokus keyboard/mouse penuh ke browser CEF
// minigame agar tombol SPACE / ENTER / klik UI langsung terdeteksi.
static stock SideJob_FreezeForMinigame(playerid)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS || !IsPlayerConnected(playerid)) return 0;
    gJobPlayer[playerid][jpSideFrozen] = true;

    new vid = gJobPlayer[playerid][jpSideVehId];
    if (vid != INVALID_VEHICLE_ID && vid > 0 && vid < MAX_VEHICLES && IsValidVehicle(vid))
    {
        // Rem tangan: kendaraan tidak meluncur keluar dari zona bongkar.
        new Float:vx, Float:vy, Float:vz;
        GetVehicleVelocity(vid, vx, vy, vz);
        SetVehicleVelocity(vid, 0.0, 0.0, 0.0);
        #pragma unused vx, vy, vz
    }
    // Hentikan gerak pemain & lepas kontrol sampai minigame ditutup
    // (pada praktiknya `TogglePlayerControllable(false)` + fokus CEF membuat
    // seluruh input keyboard masuk ke DOM minigame, bukan ke GTA:SA).
    TogglePlayerControllable(playerid, false);
    return 1;
}

// Lepas pembekuan kendaraan + kembalikan kontrol penuh ke pemain.
// WAJIB dipanggil di SETIAP jalur keluar minigame (berhasil / gagal / timeout / ESC).
static stock SideJob_UnfreezeFromMinigame(playerid)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS) return 0;
    if (!gJobPlayer[playerid][jpSideFrozen]) return 0;
    gJobPlayer[playerid][jpSideFrozen] = false;
    if (IsPlayerConnected(playerid))
    {
        TogglePlayerControllable(playerid, true);
    }
    return 1;
}

// Reset TOTAL state minigame Forklift (0 stuck): dipakai seluruh jalur keluar.
// Mengembalikan `true` bila sebelumnya memang ada sesi minigame aktif.
static stock bool:SideJob_EndMinigameSession(playerid, bool:wasSuccess)
{
    #pragma unused wasSuccess
    if (playerid < 0 || playerid >= MAX_PLAYERS) return false;

    new bool:hadSession = (gJobPlayer[playerid][jpSideCpLocked]
        || gJobPlayer[playerid][jpSideFrozen]
        || gJobPlayer[playerid][jpSideCtxId] == SIDEJOB_MINIGAME_CTX_FORK);

    gJobPlayer[playerid][jpSideCtxId] = 0;
    gJobPlayer[playerid][jpSideCpLocked] = false;
    SideJob_UnfreezeFromMinigame(playerid);
    return hadSession;
}

// Callback hasil minigame CEF: pemain berhasil / gagal menurunkan palet.
// Semua jalur (Berhasil / Gagal / Timeout / ESC lewat CefBridge) berakhir di sini
// atau di `SideJob_OnMinigameClosed` — tidak pernah ada state menggantung.
public OnSideJobMinigameResult(playerid, mode, ctxId, success, Float:value)
{
    #pragma unused mode, value
    if (playerid < 0 || playerid >= MAX_PLAYERS || !IsPlayerConnected(playerid)) return 1;
    if (!gJobPlayer[playerid][jpSideActive]) return 1;
    if (gJobPlayer[playerid][jpSideKind] != SIDEJOB_FORKLIFT) return 1;
    if (ctxId != SIDEJOB_MINIGAME_CTX_FORK) return 1;

    // 1) SELALU lepas pembekuan kendaraan + kontrol pemain lebih dulu.
    SideJob_EndMinigameSession(playerid, success != 0);

    // 2) Palet TETAP di garpu bila gagal: pemain cukup mundur & masuk lagi.
    if (!success)
    {
        Hud_Notify(playerid, "warning", "Forklift",
            "Gagal menurunkan palet, mundur dan masuk kembali ke titik bongkar untuk mencoba lagi.", 5200);
        // Pasang ulang rute ke titik bongkar yang sama agar tidak stuck.
        if (gJobPlayer[playerid][jpSideCarry])
        {
            SideJob_Forklift_KeepDropTarget(playerid);
        }
        return 1;
    }

    // 3) Berhasil tetapi palet tidak ada di garpu (mis. hasil ganda) -> aman keluar.
    if (!gJobPlayer[playerid][jpSideCarry])
    {
        Hud_Notify(playerid, "warning", "Forklift",
            "Tidak ada palet di garpu untuk diturunkan. Ambil palet di titik muat.", 4200);
        SideJob_Forklift_NextTarget(playerid);
        return 1;
    }

    // 4) Jalur BERHASIL: lepas & hapus objek palet, tambah progres.
    SideJob_Forklift_DetachPallet(playerid);
    gJobPlayer[playerid][jpSidePalletCount]++;
    gJobPlayer[playerid][jpSideProgress] = gJobPlayer[playerid][jpSidePalletCount];

    new msg[176];
    format(msg, sizeof(msg), "Palet berhasil diturunkan! Progress %d/%d palet.",
        gJobPlayer[playerid][jpSidePalletCount], SIDEJOB_FORKLIFT_PALLETS);
    Hud_Notify(playerid, "success", "Forklift", msg, 4000);

    // 5) Semua palet selesai -> arahkan ke depot untuk cash out.
    if (gJobPlayer[playerid][jpSidePalletCount] >= SIDEJOB_FORKLIFT_PALLETS)
    {
        new msg2[176];
        format(msg2, sizeof(msg2),
            "Semua %d palet selesai! Kembali ke Depot Forklift untuk menerima upah $%d.",
            SIDEJOB_FORKLIFT_PALLETS, SIDEJOB_FORKLIFT_PAY);
        Hud_Notify(playerid, "success", "Forklift Selesai", msg2, 5200);
        Minimap_SetJobCheckpoint(playerid,
            SIDEJOB_FORKLIFT_DEPOT_X, SIDEJOB_FORKLIFT_DEPOT_Y, SIDEJOB_FORKLIFT_DEPOT_Z,
            SIDEJOB_FORKLIFT_CP_RADIUS);
        return 1;
    }

    // 6) Palet berikutnya: langsung arahkan ke titik muat.
    SideJob_Forklift_NextTarget(playerid);
    return 1;
}

// Jalur keluar "Tutup (ESC)" dari CEF: TIDAK dianggap berhasil, TIDAK dianggap
// gagal permanen — palet tetap di garpu & checkpoint bongkar langsung bisa
// memicu minigame ulang. 0 silent close.
public SideJob_OnMinigameClosed(playerid)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS || !IsPlayerConnected(playerid)) return 1;
    if (!gJobPlayer[playerid][jpSideActive] || gJobPlayer[playerid][jpSideKind] != SIDEJOB_FORKLIFT)
    {
        return 1;
    }

    // Bila `minigame:result` sudah diproses, sesi sudah bersih -> jangan gandakan toast.
    new bool:hadSession = SideJob_EndMinigameSession(playerid, false);
    if (!hadSession) return 1;

    Hud_Notify(playerid, "warning", "Forklift",
        "Minigame ditutup. Palet masih di garpu — mundur dan masuk kembali ke titik bongkar untuk mencoba lagi.", 5200);

    if (gJobPlayer[playerid][jpSideCarry])
    {
        SideJob_Forklift_KeepDropTarget(playerid);
    }
    else
    {
        SideJob_Forklift_NextTarget(playerid);
    }
    return 1;
}

// Buka minigame CEF 1028 (mode timing_bar) untuk penurunan palet.
// Bila CEF tidak siap -> fallback progress bar HUD 2,5 detik secara ATOMIK
// (tidak pernah buntu dan tidak pernah masuk 2 jalur hasil sekaligus).
stock bool:SideJob_OpenMinigame(playerid)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS || !IsPlayerConnected(playerid)) return false;
    if (!gJobPlayer[playerid][jpSideActive] || gJobPlayer[playerid][jpSideKind] != SIDEJOB_FORKLIFT)
    {
        return false;
    }

    // Kunci checkpoint + bekukan kendaraan SEBELUM browser dibuka, supaya
    // `Job_OnEnterCheckpoint` tidak memicu minigame berkali-kali.
    SideJob_LockCheckpoint(playerid);

    if (!gPlayer[playerid][pCefReady] || !gPlayer[playerid][pLoggedIn])
    {
        SideJob_FreezeForMinigame(playerid);
        gJobPlayer[playerid][jpSideCtxId] = SIDEJOB_MINIGAME_CTX_FORK;
        Hud_StartProgress(playerid, "Menurunkan Palet...", SIDEJOB_FORKLIFT_PICK_MS, false);
        gJobPlayer[playerid][jpSideTimer] = SetTimerEx("OnSideJobForkliftFallback",
            SIDEJOB_FORKLIFT_PICK_MS, false, "i", playerid);
        Hud_Notify(playerid, "info", "Forklift",
            "UI Minigame belum siap, memakai progress bar standar untuk menurunkan palet.", 3600);
        return false;
    }

    SideJob_FreezeForMinigame(playerid);
    gJobPlayer[playerid][jpSideCtxId] = SIDEJOB_MINIGAME_CTX_FORK;
    CallLocalFunction("CefBridge_OpenMinigame", "iii",
        playerid, SIDEJOB_MINIGAME_MODE_TIMING_BAR, SIDEJOB_MINIGAME_CTX_FORK);
    return true;
}

public OnSideJobForkliftFallback(playerid)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS || !IsPlayerConnected(playerid)) return 1;
    if (!gJobPlayer[playerid][jpSideActive] || gJobPlayer[playerid][jpSideKind] != SIDEJOB_FORKLIFT) return 1;
    if (!gJobPlayer[playerid][jpSideCarry]) return 1;

    gJobPlayer[playerid][jpSideTimer] = -1;
    Hud_StopProgress(playerid, false);
    OnSideJobMinigameResult(playerid, SIDEJOB_MINIGAME_MODE_TIMING_BAR,
        SIDEJOB_MINIGAME_CTX_FORK, true, 0.0);
    return 1;
}

// ===========================================================================
// 11. MOWING - 107 rumput (14402) + area dinamis + pagar (970) + papan Verona
// ===========================================================================

static stock SideJob_Mowing_SpawnGrass(playerid)
{
    for (new i = 0; i < 107; i++)
    {
        gSideGrassObj[playerid][i] = CreateDynamicObject(
            SIDEJOB_GRASS_MODEL,
            gSideGrassPos[i][0], gSideGrassPos[i][1], gSideGrassPos[i][2],
            gSideGrassPos[i][3], gSideGrassPos[i][4], gSideGrassPos[i][5],
            0, 0, playerid, 50.0, 50.0
        );
        gSideGrassArea[playerid][i] = CreateDynamicSphere(
            gSideGrassPos[i][0], gSideGrassPos[i][1], gSideGrassPos[i][2], 1.8, 0, 0, playerid
        );
    }

    // Pagar pembatas (3 segmen) + papan Verona Mower
    for (new i = 0; i < 3; i++)
    {
        gSideFenceObj[playerid][i] = CreateDynamicObject(
            SIDEJOB_FENCE_MODEL,
            gSideMowerFence[i][0], gSideMowerFence[i][1], gSideMowerFence[i][2],
            gSideMowerFence[i][3], gSideMowerFence[i][4], gSideMowerFence[i][5],
            0, 0, playerid, 300.0, 300.0
        );
        if (gSideFenceObj[playerid][i] != STREAMER_TAG_OBJECT:INVALID_STREAMER_ID)
        {
            SetDynamicObjectMaterial(gSideFenceObj[playerid][i], 0, 1649, "wglass", "carshowwin2", 0x00000000);
            SetDynamicObjectMaterial(gSideFenceObj[playerid][i], 1, 18646, "matcolours", "grey-93-percent", 0x00000000);
        }
    }
    gSideFenceObj[playerid][3] = CreateDynamicObject(
        SIDEJOB_SIGN_MODEL,
        SIDEJOB_MOWER_SIGN_X, SIDEJOB_MOWER_SIGN_Y, SIDEJOB_MOWER_SIGN_Z,
        0.0, 0.0, 270.0, 0, 0, playerid, 300.0, 300.0
    );
    if (gSideFenceObj[playerid][3] != STREAMER_TAG_OBJECT:INVALID_STREAMER_ID)
    {
        SetDynamicObjectMaterial(gSideFenceObj[playerid][3], 0, 18646, "matcolours", "grey-93-percent", 0x00000000);
        SetDynamicObjectMaterialText(gSideFenceObj[playerid][3], 0, "{FFFFFF}Verona Mower",
            130, "Arial", 60, 0, 0x00000000, 0x00000001, 1);
    }

    // REVISI 2026-12-09: Mowing TIDAK memasang checkpoint merah
    // (`SetPlayerCheckpoint`) maupun waypoint/rute GPS kuning ke titik rumput.
    // Pemain memangkas 107 objek rumput secara visual & bebas di area taman;
    // seluruh progres dilaporkan lewat `Hud_Notify`. Rute/checkpoint hanya
    // dipasang SETELAH 107/107 selesai (titik pengembalian depot).
    Minimap_ClearJobCheckpoint(playerid);
    Hud_Notify(playerid, "info", "Petani Rumput",
        "Area rumput Glen Park siap dipangkas. Potong 107 rumpun dengan mower — tanpa rute, bebas menjelajah taman.", 5400);
    return 1;
}

// Dipanggil dari callback OnPlayerLeaveDynamicArea (main.pwn):
// pemain keluar dari area dinamis rumput -> mower memotong rumput tersebut.
stock SideJob_OnPlayerLeaveDynamicArea(playerid, STREAMER_TAG_AREA:areaid)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS) return 0;
    if (!gJobPlayer[playerid][jpSideActive]) return 0;
    if (gJobPlayer[playerid][jpSideKind] != SIDEJOB_MOWING) return 0;

    // Hanya bila sedang mengendarai kendaraan shift (mower)
    new vid = gJobPlayer[playerid][jpSideVehId];
    if (vid == INVALID_VEHICLE_ID || vid <= 0 || vid >= MAX_VEHICLES || !IsValidVehicle(vid)) return 0;
    if (GetPlayerVehicleID(playerid) != vid) return 0;

    for (new i = 0; i < 107; i++)
    {
        if (gSideGrassArea[playerid][i] != areaid) continue;

        if (gSideGrassObj[playerid][i] != STREAMER_TAG_OBJECT:INVALID_STREAMER_ID)
        {
            DestroyDynamicObject(gSideGrassObj[playerid][i]);
            gSideGrassObj[playerid][i] = STREAMER_TAG_OBJECT:INVALID_STREAMER_ID;
        }
        DestroyDynamicArea(gSideGrassArea[playerid][i]);
        gSideGrassArea[playerid][i] = STREAMER_TAG_AREA:INVALID_STREAMER_ID;

        gJobPlayer[playerid][jpSideGrassCount]++;
        gJobPlayer[playerid][jpSideProgress] = gJobPlayer[playerid][jpSideGrassCount];

        new pct = (gJobPlayer[playerid][jpSideGrassCount] * 100) / 107;
        new msg[176];
        format(msg, sizeof(msg), "Rumput dipotong! %d/107 rumpun (%d%%).",
            gJobPlayer[playerid][jpSideGrassCount], pct);
        Hud_Notify(playerid, "success", "Petani Rumput", msg, 2600);

        if (gJobPlayer[playerid][jpSideGrassCount] >= 107)
        {
            new msg2[176];
            format(msg2, sizeof(msg2),
                "Seluruh 107 rumpun sudah dipangkas! Kembali ke Depot Verona Mower untuk menerima upah $%d.",
                SIDEJOB_MOWING_PAY_CLUMP * 107 + SIDEJOB_MOWING_BONUS);
            Hud_Notify(playerid, "success", "Petani Rumput Selesai", msg2, 5600);
            // Baru di sini (107/107) titik pengembalian depot dipasang.
            Minimap_SetJobCheckpoint(playerid,
                SIDEJOB_MOWING_DEPOT_X, SIDEJOB_MOWING_DEPOT_Y, SIDEJOB_MOWING_DEPOT_Z, 5.0);
            return 1;
        }

        // Di tengah proses memangkas: TANPA checkpoint & TANPA waypoint kuning.
        // Umpan balik hanya toast progres (anti-spam rute ke 107 titik rumput).
        return 1;
    }
    return 0;
}

// ===========================================================================
// 12. SWEEPER - 14 titik rute kota
// ===========================================================================

static stock SideJob_Sweeper_NextPoint(playerid, idx)
{
    if (idx < 0 || idx >= SIDEJOB_SWEEPER_ROUTE_COUNT) return 0;

    gJobPlayer[playerid][jpSideRouteIdx] = idx;
    Minimap_SetJobCheckpoint(playerid,
        gSideSweeperRoute[idx][0], gSideSweeperRoute[idx][1], gSideSweeperRoute[idx][2],
        SIDEJOB_SWEEPER_CP_RADIUS);

    new msg[176];
    format(msg, sizeof(msg),
        "Titik rute %d/%d. Ikuti rute kuning, lalu kembali ke depot untuk menerima upah.",
        idx + 1, SIDEJOB_SWEEPER_ROUTE_COUNT);
    Hud_Notify(playerid, "info", "Sweeper Kota", msg, 3200);
    return 1;
}

// ===========================================================================
// 13. TRASHMASTER - 25 container -> buang di TPA -> kembali depot
// ===========================================================================

static stock SideJob_Trash_SpawnBins(playerid)
{
    for (new i = 0; i < SIDEJOB_TRASH_COUNT; i++)
    {
        gSideBinIcon[playerid][i] = CreateDynamicMapIcon(
            gSideTrashNodes[i][0], gSideTrashNodes[i][1], gSideTrashNodes[i][2],
            0, 0xFF0000FF, 0, 0, playerid, 250.0, MAPICON_GLOBAL
        );
    }
    gJobPlayer[playerid][jpSideStep] = 0;
    // Radius lebar (6.0 m) agar badan truk Trashmaster (408) langsung menyentuh
    // checkpoint tanpa pemain perlu turun dari kabin.
    Minimap_SetJobCheckpoint(playerid,
        gSideTrashNodes[0][0], gSideTrashNodes[0][1], gSideTrashNodes[0][2],
        SIDEJOB_TRASH_CP_RADIUS);
    Hud_Notify(playerid, "info", "Trashmaster",
        "25 container sampah ditandai di peta. Ambil semua, buang di TPA, lalu kembali ke depot untuk upah.", 5000);
    return 1;
}

// ===========================================================================
// 14. CHECKPOINT HANDLER (dipanggil dari Job_OnEnterCheckpoint)
// ===========================================================================

stock bool:SideJob_OnEnterCheckpoint(playerid)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS) return false;
    if (!gJobPlayer[playerid][jpSideActive]) return false;

    new E_SIDEJOB_KIND:kind = gJobPlayer[playerid][jpSideKind];
    if (kind == SIDEJOB_FORKLIFT) return SideJob_Forklift_OnEnterCP(playerid);
    if (kind == SIDEJOB_SWEEPER) return SideJob_Sweeper_OnEnterCP(playerid);
    if (kind == SIDEJOB_TRASHMASTER) return SideJob_Trash_OnEnterCP(playerid);
    if (kind == SIDEJOB_MOWING) return SideJob_Mowing_OnEnterCP(playerid);
    return false;
}

static stock bool:SideJob_Forklift_OnEnterCP(playerid)
{
    new vid = gJobPlayer[playerid][jpSideVehId];
    new bool:inVeh = (vid != INVALID_VEHICLE_ID && vid > 0 && vid < MAX_VEHICLES
        && GetPlayerVehicleID(playerid) == vid);

    // Semua palet selesai -> hanya boleh cash out di depot
    if (gJobPlayer[playerid][jpSidePalletCount] >= SIDEJOB_FORKLIFT_PALLETS)
    {
        if (!inVeh)
        {
            Hud_Notify(playerid, "warning", "Forklift",
                "Kendarai forklift kembali ke depot untuk menerima upah.", 3400);
            return true;
        }
        if (IsPlayerInRangeOfPoint(playerid, 14.0,
            SIDEJOB_FORKLIFT_DEPOT_X, SIDEJOB_FORKLIFT_DEPOT_Y, SIDEJOB_FORKLIFT_DEPOT_Z))
        {
            SideJob_Stop(playerid);
            return true;
        }
        Minimap_SetJobCheckpoint(playerid,
            SIDEJOB_FORKLIFT_DEPOT_X, SIDEJOB_FORKLIFT_DEPOT_Y, SIDEJOB_FORKLIFT_DEPOT_Z,
            SIDEJOB_FORKLIFT_CP_RADIUS);
        Hud_Notify(playerid, "info", "Forklift",
            "Semua palet selesai. Kembali ke Depot Forklift untuk menerima upah.", 3600);
        return true;
    }

    // Belum ada palet -> titik muat
    if (!gJobPlayer[playerid][jpSideCarry])
    {
        if (!inVeh)
        {
            Hud_Notify(playerid, "warning", "Forklift",
                "Kendarai forklift ke titik muat untuk mengambil palet.", 3400);
            return true;
        }
        SideJob_Forklift_AttachPallet(playerid);
        Hud_Notify(playerid, "success", "Forklift",
            "Palet dimuat di atas forklift. Antar ke titik pembongkaran.", 3600);
        SideJob_Forklift_NextTarget(playerid);
        return true;
    }

    // Palet terpasang -> titik antar: buka minigame timing_bar untuk menurunkan.
    // Kunci ganda: bila sesi minigame masih aktif ATAU checkpoint sudah dikunci,
    // jangan pernah membuka browser kedua / memicu hasil ganda.
    if (gJobPlayer[playerid][jpSideCtxId] == SIDEJOB_MINIGAME_CTX_FORK) return true;
    if (gJobPlayer[playerid][jpSideCpLocked]) return true;
    if (!inVeh)
    {
        Hud_Notify(playerid, "warning", "Forklift",
            "Kendarai forklift untuk menurunkan palet di titik pembongkaran.", 3400);
        return true;
    }
    SideJob_OpenMinigame(playerid);
    return true;
}

static stock bool:SideJob_Sweeper_OnEnterCP(playerid)
{
    new vid = gJobPlayer[playerid][jpSideVehId];
    if (vid == INVALID_VEHICLE_ID || vid <= 0 || vid >= MAX_VEHICLES
        || GetPlayerVehicleID(playerid) != vid)
    {
        Hud_Notify(playerid, "warning", "Sweeper Kota",
            "Kendarai Sweeper untuk melewati titik rute.", 3200);
        return true;
    }

    new maxT = SideJob_GetMaxTarget(SIDEJOB_SWEEPER);

    if (gJobPlayer[playerid][jpSideProgress] >= maxT)
    {
        if (IsPlayerInRangeOfPoint(playerid, 14.0,
            SIDEJOB_SWEEPER_DEPOT_X, SIDEJOB_SWEEPER_DEPOT_Y, SIDEJOB_SWEEPER_DEPOT_Z))
        {
            SideJob_Stop(playerid);
            return true;
        }
        Minimap_SetJobCheckpoint(playerid,
            SIDEJOB_SWEEPER_DEPOT_X, SIDEJOB_SWEEPER_DEPOT_Y, SIDEJOB_SWEEPER_DEPOT_Z, 5.0);
        Hud_Notify(playerid, "info", "Sweeper Kota",
            "Rute selesai. Kembali ke Depot Sweeper untuk menerima upah.", 3600);
        return true;
    }

    gJobPlayer[playerid][jpSideProgress]++;
    if (gJobPlayer[playerid][jpSideProgress] >= maxT)
    {
        Minimap_SetJobCheckpoint(playerid,
            SIDEJOB_SWEEPER_DEPOT_X, SIDEJOB_SWEEPER_DEPOT_Y, SIDEJOB_SWEEPER_DEPOT_Z, 5.0);
        new msg[176];
        format(msg, sizeof(msg),
            "Rute %d/%d selesai! Kembali ke Depot Sweeper untuk menerima upah $%d.",
            maxT, SIDEJOB_SWEEPER_ROUTE_COUNT, SideJob_GetMaxPay(SIDEJOB_SWEEPER));
        Hud_Notify(playerid, "success", "Sweeper Kota Selesai", msg, 5200);
        return true;
    }

    SideJob_Sweeper_NextPoint(playerid, gJobPlayer[playerid][jpSideRouteIdx] + 1);
    return true;
}

static stock bool:SideJob_Trash_OnEnterCP(playerid)
{
    new maxT = SideJob_GetMaxTarget(SIDEJOB_TRASHMASTER);

    // Semua container terangkut -> buang di TPA lalu kembali depot
    if (gJobPlayer[playerid][jpSideProgress] >= maxT)
    {
        if (IsPlayerInRangeOfPoint(playerid, 14.0,
            SIDEJOB_TRASH_DEPOT_X, SIDEJOB_TRASH_DEPOT_Y, SIDEJOB_TRASH_DEPOT_Z))
        {
            SideJob_Stop(playerid);
            return true;
        }
        Minimap_SetJobCheckpoint(playerid,
            SIDEJOB_TRASH_DEPOT_X, SIDEJOB_TRASH_DEPOT_Y, SIDEJOB_TRASH_DEPOT_Z, 5.0);
        Hud_Notify(playerid, "info", "Trashmaster",
            "Sampah sudah dibuang. Kembali ke Depot Trashmaster untuk menerima upah.", 3600);
        return true;
    }

    gJobPlayer[playerid][jpSideProgress]++;

    // Hapus ikon container yang baru diambil
    new collected = gJobPlayer[playerid][jpSideStep];
    if (collected >= 0 && collected < SIDEJOB_TRASH_COUNT
        && gSideBinIcon[playerid][collected] != STREAMER_TAG_MAP_ICON:INVALID_STREAMER_ID)
    {
        DestroyDynamicMapIcon(gSideBinIcon[playerid][collected]);
        gSideBinIcon[playerid][collected] = STREAMER_TAG_MAP_ICON:INVALID_STREAMER_ID;
    }

    new msg[176];
    format(msg, sizeof(msg), "Container sampah diambil! %d/%d container.",
        gJobPlayer[playerid][jpSideProgress], maxT);
    Hud_Notify(playerid, "success", "Trashmaster", msg, 2600);

    if (gJobPlayer[playerid][jpSideProgress] >= maxT)
    {
        // Buang di TPA
        Minimap_SetJobCheckpoint(playerid,
            SIDEJOB_TRASH_DUMP_X, SIDEJOB_TRASH_DUMP_Y, SIDEJOB_TRASH_DUMP_Z, 5.0);
        new msg2[176];
        format(msg2, sizeof(msg2),
            "Semua %d container terangkut! Buang di TPA lalu kembali ke depot untuk menerima upah $%d.",
            maxT, SideJob_GetMaxPay(SIDEJOB_TRASHMASTER));
        Hud_Notify(playerid, "success", "Trashmaster Selesai", msg2, 5400);
        return true;
    }

    // Container berikutnya
    new nextIdx = collected + 1;
    gJobPlayer[playerid][jpSideStep] = nextIdx;
    if (nextIdx >= 0 && nextIdx < SIDEJOB_TRASH_COUNT)
    {
        Minimap_SetJobCheckpoint(playerid,
            gSideTrashNodes[nextIdx][0], gSideTrashNodes[nextIdx][1], gSideTrashNodes[nextIdx][2],
            SIDEJOB_TRASH_CP_RADIUS);
    }
    return true;
}

static stock bool:SideJob_Mowing_OnEnterCP(playerid)
{
    new vid = gJobPlayer[playerid][jpSideVehId];
    new bool:inVeh = (vid != INVALID_VEHICLE_ID && vid > 0 && vid < MAX_VEHICLES
        && GetPlayerVehicleID(playerid) == vid);

    if (gJobPlayer[playerid][jpSideProgress] >= 107)
    {
        if (!inVeh)
        {
            Hud_Notify(playerid, "warning", "Petani Rumput",
                "Kendarai mower kembali ke depot untuk menerima upah.", 3400);
            return true;
        }
        if (IsPlayerInRangeOfPoint(playerid, 14.0,
            SIDEJOB_MOWING_DEPOT_X, SIDEJOB_MOWING_DEPOT_Y, SIDEJOB_MOWING_DEPOT_Z))
        {
            SideJob_Stop(playerid);
            return true;
        }
        Minimap_SetJobCheckpoint(playerid,
            SIDEJOB_MOWING_DEPOT_X, SIDEJOB_MOWING_DEPOT_Y, SIDEJOB_MOWING_DEPOT_Z, 5.0);
        Hud_Notify(playerid, "info", "Petani Rumput",
            "Semua rumput sudah dipangkas. Kembali ke Depot Verona Mower untuk menerima upah.", 3600);
        return true;
    }
    return true;
}
