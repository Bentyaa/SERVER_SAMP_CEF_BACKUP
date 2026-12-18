#if defined _SRC_VEHICLES_MODSHOP_INC
    #endinput
#endif
#define _SRC_VEHICLES_MODSHOP_INC

// Sistem Modshop & Aksesoris Kendaraan (Fase 2B — BROWSER_ID_MODSHOP = 1025)
// - Persistensi penuh mod_json (17 slot), paintjob, neon_color (2 objek simetris), engine_upgrade, body_upgrade, & vehicle_objects.
// - Preview 3D real-time + kamera orbit interaktif + validasi kompatibilitas model GTA:SA.
// - Pembayaran atomik via Econ_Charge (Tunai/Bank), diskon 30% Mekanik Bengkel on-duty, + /modif, /tow, /untow.
// - 0 SendClientMessage, 0 %s di mysql_format, 0 mysql_query sinkron, 0 gettime(), 0 marker kerucut merah.

#define MODSHOP_PRICE_COLOR         400
#define MODSHOP_PRICE_PAINTJOB      1200
#define MODSHOP_PRICE_WHEELS        1800
#define MODSHOP_PRICE_SPOILER       1500
#define MODSHOP_PRICE_BUMPER        1600
#define MODSHOP_PRICE_EXHAUST       1400
#define MODSHOP_PRICE_SKIRT         1500
#define MODSHOP_PRICE_ROOF          1200
#define MODSHOP_PRICE_HOOD_VENT     1100
#define MODSHOP_PRICE_NITRO_2X      1500
#define MODSHOP_PRICE_NITRO_5X      2200
#define MODSHOP_PRICE_NITRO_10X     3200
#define MODSHOP_PRICE_HYDRAULICS    2000
#define MODSHOP_PRICE_NEON          2500
#define MODSHOP_PRICE_ENGINE_UPG    10000
#define MODSHOP_PRICE_BODY_UPG      7500
#define MODSHOP_PRICE_STICKER       2500
#define MODSHOP_MECH_DISCOUNT_PCT   30

#define MODSHOP_STICKER_MODEL       18661
#define MODSHOP_MAX_ACC_PRESETS     8
#define MODSHOP_FONTSIZE_NOBOLD_BIT 128

enum E_VEH_ATTACH_OBJ
{
    bool:voUsed,
    voDbId,
    voModelId,
    voType, // 1=Aksesoris Bodi, 2=Stiker Teks, 3=Spotlight
    voPresetIdx, // -1 untuk stiker/kustom, 0..7 untuk preset 3D
    bool:voVisible,
    voColorArgb,
    Float:voOffX,
    Float:voOffY,
    Float:voOffZ,
    Float:voRotX,
    Float:voRotY,
    Float:voRotZ,
    voText[65],
    voFont[33],
    voFontSize,
    bool:voBold,
    STREAMER_TAG_OBJECT:voHandle
};

enum E_MODSHOP_SESSION
{
    bool:msActive,
    msSessionSeq,
    msVid,
    msVehDbId,
    msOwnerPid,
    msOwnerSlot,
    bool:msIsMech,
    bool:msTxBusy,
    Float:msPanX, Float:msPanY, Float:msPanZ,
    Float:msCamYaw,
    Float:msCamPitch,
    Float:msCamDist,
    // Live PlayerObject editor (0-delay pada kendaraan diam)
    msEditPObj[VEH_MAX_OBJECTS_PER_VEH],
    msLastCreatedObjId,
    // Pending Econ_Charge context
    msPendKind[24],
    msPendParam1,
    msPendParam2,
    msPendPrice,
    msPendText[65],
    msPendFont[33],
    bool:msPendBold,
    msPendColorArgb,
    msPendFontSize,
    msPendObjType,
    msPendModelId
};

enum E_MODSHOP_ACC_PRESET
{
    accModelId,
    accType,
    accPrice,
    accName[36],
    Float:accDefX,
    Float:accDefY,
    Float:accDefZ
};

static const gModshopAccPresets[MODSHOP_MAX_ACC_PRESETS][E_MODSHOP_ACC_PRESET] =
{
    { 19314, 1, 2500, "Tanduk Banteng (Bull Horns)",    0.00,  1.65,  0.35 },
    { 19281, 3, 1800, "Spotlight Putih Depan",          0.00,  2.05,  0.10 },
    { 19282, 3, 1800, "Spotlight Merah Sport",          0.00,  2.05,  0.10 },
    { 19283, 3, 1800, "Spotlight Hijau Neon",           0.00,  2.05,  0.10 },
    { 19284, 3, 1800, "Spotlight Biru Taktis",          0.00,  2.05,  0.10 },
    { 19308, 1, 2000, "Lampu Atap Taksi / Sign",        0.00,  0.00,  0.88 },
    { 1003,  1, 3000, "Spoiler Custom Tempel",          0.00, -1.95,  0.48 },
    { 1080,  1, 2800, "Velg Cadangan Belakang",         0.00, -2.15,  0.22 }
};

static STREAMER_TAG_OBJECT:gVehNeonObj[MAX_VEHICLES][2];
static gVehAttachObj[MAX_VEHICLES][VEH_MAX_OBJECTS_PER_VEH][E_VEH_ATTACH_OBJ];
static gModshopSess[MAX_PLAYERS][E_MODSHOP_SESSION];
static STREAMER_TAG_3D_TEXT_LABEL:gModshopBayLabel[2] = { STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID, STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID };

forward OnVehObjectsLoaded(vid, vehDbId);
forward OnVehObjInserted(playerid, seq, vid, vehDbId, modelId, objType, presetIdx, colorArgb, fontSize, bool:isBold, Float:ox, Float:oy, Float:oz, Float:rx, Float:ry, Float:rz, const textLabel[], const fontName[]);
forward OnModshopChargeDone(charId, playerid, bool:ok, seq);
forward Modshop_OnSessionClosed(playerid);
forward Modshop_OnEconDbErrorRecovery();
forward OnCefModshopUiReady(playerid, browserid);
forward OnCefModshopClose(playerid, browserid);
forward OnCefModshopPreview(playerid, browserid, const kind[], param1, param2);
forward OnCefModshopBuy(playerid, browserid, const kind[], param1, param2, const walletStr[]);
forward OnCefModshopCamera(playerid, browserid, const dir[]);
forward OnCefModshopObjAction(playerid, browserid, const action[], objId, const payload[]);

// =========================================================================
// 1. Inisialisasi & Pembersihan Visual Neon + Vehicle Objects
// =========================================================================
stock VehMod_InitAll()
{
    for (new v = 0; v < MAX_VEHICLES; v++)
    {
        gVehNeonObj[v][0] = STREAMER_TAG_OBJECT:INVALID_STREAMER_ID;
        gVehNeonObj[v][1] = STREAMER_TAG_OBJECT:INVALID_STREAMER_ID;
        for (new i = 0; i < VEH_MAX_OBJECTS_PER_VEH; i++)
        {
            gVehAttachObj[v][i][voUsed] = false;
            gVehAttachObj[v][i][voHandle] = STREAMER_TAG_OBJECT:INVALID_STREAMER_ID;
        }
    }
    for (new p = 0; p < MAX_PLAYERS; p++)
    {
        for (new i = 0; i < VEH_MAX_OBJECTS_PER_VEH; i++)
        {
            gModshopSess[p][msEditPObj][i] = INVALID_OBJECT_ID;
        }
        VehMod_ResetPlayerSession(p);
    }

    // Label bersih pada 2 bay Exterior Modshop LS (0 objek tambahan, 0 kerucut merah)
    gModshopBayLabel[0] = CreateDynamic3DTextLabel(
        "{F59E0B}MODSHOP GARAGE #1\n{E2E8F0}Masuk dengan kendaraan lalu ketik /modif\natau tahan ALT dan klik kanan pada kendaraan",
        0xF8FAFCFF, VEH_MODSHOP_BAY1_X, VEH_MODSHOP_BAY1_Y, VEH_MODSHOP_BAY1_Z + 0.65, 16.0, INVALID_PLAYER_ID, INVALID_VEHICLE_ID, 0, 0, 0
    );
    gModshopBayLabel[1] = CreateDynamic3DTextLabel(
        "{F59E0B}MODSHOP GARAGE #2\n{E2E8F0}Masuk dengan kendaraan lalu ketik /modif\natau tahan ALT dan klik kanan pada kendaraan",
        0xF8FAFCFF, VEH_MODSHOP_BAY2_X, VEH_MODSHOP_BAY2_Y, VEH_MODSHOP_BAY2_Z + 0.65, 16.0, INVALID_PLAYER_ID, INVALID_VEHICLE_ID, 0, 0, 0
    );
}

stock VehMod_DestroyAll()
{
    for (new v = 0; v < MAX_VEHICLES; v++)
    {
        VehMod_CleanupVehicleVisuals(v);
    }
    for (new b = 0; b < 2; b++)
    {
        if (gModshopBayLabel[b] != STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID)
        {
            DestroyDynamic3DTextLabel(gModshopBayLabel[b]);
            gModshopBayLabel[b] = STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID;
        }
    }
}

stock VehMod_ResetPlayerSession(playerid)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS) return;
    if (IsPlayerConnected(playerid))
    {
        for (new i = 0; i < VEH_MAX_OBJECTS_PER_VEH; i++)
        {
            if (gModshopSess[playerid][msEditPObj][i] != INVALID_OBJECT_ID)
            {
                DestroyPlayerObject(playerid, gModshopSess[playerid][msEditPObj][i]);
                gModshopSess[playerid][msEditPObj][i] = INVALID_OBJECT_ID;
            }
        }
    }
    else
    {
        for (new i = 0; i < VEH_MAX_OBJECTS_PER_VEH; i++)
        {
            gModshopSess[playerid][msEditPObj][i] = INVALID_OBJECT_ID;
        }
    }
    gModshopSess[playerid][msActive] = false;
    gModshopSess[playerid][msSessionSeq]++;
    gModshopSess[playerid][msVid] = INVALID_VEHICLE_ID;
    gModshopSess[playerid][msVehDbId] = 0;
    gModshopSess[playerid][msOwnerPid] = INVALID_PLAYER_ID;
    gModshopSess[playerid][msOwnerSlot] = -1;
    gModshopSess[playerid][msIsMech] = false;
    gModshopSess[playerid][msTxBusy] = false;
    gModshopSess[playerid][msPanX] = gModshopSess[playerid][msPanY] = gModshopSess[playerid][msPanZ] = 0.0;
    gModshopSess[playerid][msCamYaw] = -42.0;
    gModshopSess[playerid][msCamPitch] = 17.0;
    gModshopSess[playerid][msCamDist] = 4.3;
    gModshopSess[playerid][msLastCreatedObjId] = 0;
    gModshopSess[playerid][msPendKind][0] = '\0';
    gModshopSess[playerid][msPendParam1] = 0;
    gModshopSess[playerid][msPendParam2] = 0;
    gModshopSess[playerid][msPendPrice] = 0;
    gModshopSess[playerid][msPendText][0] = '\0';
    format(gModshopSess[playerid][msPendFont], 33, "Arial");
    gModshopSess[playerid][msPendBold] = true;
    gModshopSess[playerid][msPendColorArgb] = 0;
    gModshopSess[playerid][msPendFontSize] = 28;
    gModshopSess[playerid][msPendObjType] = 0;
    gModshopSess[playerid][msPendModelId] = 0;
}

stock bool:VehMod_IsFourWheelModdable(model)
{
    if (model < 400 || model > 611) return false;
    if (Veh_IsBicycle(model) || Veh_IsMotorbike(model)) return false;
    switch (model)
    {
        // Kapal, pesawat, helikopter, trailer, kereta, RC
        case 417, 425, 430, 435, 441, 446, 447, 449, 450, 452, 453, 454, 460, 464, 465, 469, 472, 473, 476, 484, 487, 488, 493, 495, 497, 501, 511, 512, 513, 519, 520, 537, 538, 548, 553, 563, 564, 569, 570, 577, 584, 590, 591, 592, 593, 594, 595, 606, 607, 608, 610, 611:
            return false;
    }
    return true;
}

stock bool:VehMod_SupportsPaintjob(model)
{
    switch (model)
    {
        case 483, 534, 535, 536, 558, 559, 560, 561, 562, 565, 567, 575, 576:
            return true;
    }
    return false;
}

stock VehMod_GetNeonModel(colorId)
{
    switch (colorId)
    {
        case 1: return 18647; // Merah
        case 2: return 18648; // Biru
        case 3: return 18649; // Hijau
        case 4: return 18650; // Kuning
        case 5: return 18651; // Pink
        case 6: return 18652; // Putih
    }
    return 0;
}

stock VehMod_DestroyNeonObjects(vid)
{
    if (vid <= 0 || vid >= MAX_VEHICLES) return;
    for (new t = 0; t < 2; t++)
    {
        if (gVehNeonObj[vid][t] != STREAMER_TAG_OBJECT:INVALID_STREAMER_ID)
        {
            DestroyDynamicObject(gVehNeonObj[vid][t]);
            gVehNeonObj[vid][t] = STREAMER_TAG_OBJECT:INVALID_STREAMER_ID;
        }
    }
}

static stock Modshop_EncodeFontSize(size, bool:isBold)
{
    if (size < 14) size = 14;
    if (size > 64) size = 64;
    return isBold ? size : (size | MODSHOP_FONTSIZE_NOBOLD_BIT);
}

static stock Modshop_DecodeFontSize(rawVal, &bool:isBold)
{
    isBold = ((rawVal & MODSHOP_FONTSIZE_NOBOLD_BIT) == 0);
    new sz = (rawVal & 0x7F);
    if (sz < 14) sz = 28;
    if (sz > 64) sz = 64;
    return sz;
}

static stock Modshop_SanitizeFontName(const raw[], out[], len)
{
    if (!strcmp(raw, "Impact", true)) format(out, len, "Impact");
    else if (!strcmp(raw, "Verdana", true)) format(out, len, "Verdana");
    else if (!strcmp(raw, "Tahoma", true)) format(out, len, "Tahoma");
    else if (!strcmp(raw, "Georgia", true)) format(out, len, "Georgia");
    else if (!strcmp(raw, "Courier New", true)) format(out, len, "Courier New");
    else format(out, len, "Arial");
}

static stock Float:Modshop_WrapAngle(Float:ang)
{
    while (ang > 180.0) ang -= 360.0;
    while (ang < -180.0) ang += 360.0;
    return ang;
}

static stock Modshop_FindPresetIndexByModel(modelId)
{
    for (new i = 0; i < MODSHOP_MAX_ACC_PRESETS; i++)
    {
        if (gModshopAccPresets[i][accModelId] == modelId) return i;
    }
    return -1;
}

// Posisi & rotasi awal aman agar objek/stiker tampil langsung menghadap keluar & tidak tenggelam di bodi mobil
static stock Modshop_GetDefaultObjTransform(vehModel, objType, presetIdx, &Float:ox, &Float:oy, &Float:oz, &Float:rx, &Float:ry, &Float:rz)
{
    new Float:sx = 2.0, Float:sy = 4.4, Float:sz = 1.45;
    GetVehicleModelInfo(vehModel, VEHICLE_MODEL_INFO_SIZE, sx, sy, sz);
    if (sx < 1.2) sx = 2.0;
    if (sy < 2.2) sy = 4.4;
    if (sz < 0.9) sz = 1.45;

    rx = 0.0;
    ry = 0.0;
    rz = 0.0;

    if (objType == 2)
    {
        // SprayTag3 (18661) pada rot=(0,0,0) menghadap +X (pintu kanan, teks kiri->kanan).
        // Letakkan tepat +5cm di luar panel pintu kanan agar 100% terlihat oleh kamera preview Modshop!
        ox = (sx * 0.50) + 0.05;
        if (ox < 0.72) ox = 0.72;
        if (ox > 1.38) ox = 1.38;
        oy = 0.0;
        oz = 0.08;
        return;
    }

    if (presetIdx >= 0 && presetIdx < MODSHOP_MAX_ACC_PRESETS)
    {
        ox = gModshopAccPresets[presetIdx][accDefX];
        oy = gModshopAccPresets[presetIdx][accDefY];
        oz = gModshopAccPresets[presetIdx][accDefZ];
        // Skala Y untuk preset depan/belakang mengikuti panjang kendaraan agar pas di bemper
        if (presetIdx == 0) oy = sy * 0.38;                     // Tanduk Banteng di kap depan
        else if (presetIdx >= 1 && presetIdx <= 4) oy = sy * 0.47; // Spotlight Depan
        else if (presetIdx == 5) oz = (sz * 0.52) + 0.12;       // Lampu Atap di atas atap
        else if (presetIdx == 6) { oy = -(sy * 0.45); oz = sz * 0.34; } // Spoiler Belakang
        else if (presetIdx == 7) { oy = -(sy * 0.49); oz = 0.22; }      // Velg Cadangan Belakang
        return;
    }

    ox = 0.0;
    oy = 0.0;
    oz = (sz * 0.50) + 0.12;
}

static stock VehMod_StreamerUpdateNearby(vid)
{
    if (vid <= 0 || vid >= MAX_VEHICLES || !IsValidVehicle(vid)) return;
    new Float:vx, Float:vy, Float:vz;
    GetVehiclePos(vid, vx, vy, vz);
    new vw = GetVehicleVirtualWorld(vid);
    for (new idx = 0; idx < gConnectedCount; idx++)
    {
        new p = gConnectedPlayers[idx];
        if (IsPlayerConnected(p) && GetPlayerVirtualWorld(p) == vw && IsPlayerInRangeOfPoint(p, 75.0, vx, vy, vz))
        {
            Streamer_Update(p, STREAMER_TYPE_OBJECT);
        }
    }
}

static stock Modshop_FindEditorForVehicle(vid)
{
    for (new idx = 0; idx < gConnectedCount; idx++)
    {
        new p = gConnectedPlayers[idx];
        if (IsPlayerConnected(p) && gModshopSess[p][msActive] && gModshopSess[p][msVid] == vid)
        {
            return p;
        }
    }
    return INVALID_PLAYER_ID;
}

// Refresh objek tempel menggunakan CreatePlayerObject + AttachPlayerObjectToVehicle -> instan 0-delay pada mobil diam!
static stock Modshop_SyncLiveEditSlot(playerid, vid, idx)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS || !IsPlayerConnected(playerid)) return;
    if (vid <= 0 || vid >= MAX_VEHICLES || idx < 0 || idx >= VEH_MAX_OBJECTS_PER_VEH) return;

    if (gModshopSess[playerid][msEditPObj][idx] != INVALID_OBJECT_ID)
    {
        DestroyPlayerObject(playerid, gModshopSess[playerid][msEditPObj][idx]);
        gModshopSess[playerid][msEditPObj][idx] = INVALID_OBJECT_ID;
    }
    // Pastikan dynamic object dunia untuk slot ini dibersihkan selama live edit agar tidak dobel/tumpang tindih
    if (gVehAttachObj[vid][idx][voHandle] != STREAMER_TAG_OBJECT:INVALID_STREAMER_ID)
    {
        DestroyDynamicObject(gVehAttachObj[vid][idx][voHandle]);
        gVehAttachObj[vid][idx][voHandle] = STREAMER_TAG_OBJECT:INVALID_STREAMER_ID;
        Streamer_Update(playerid, STREAMER_TYPE_OBJECT);
    }

    if (!gVehAttachObj[vid][idx][voUsed] || !gVehAttachObj[vid][idx][voVisible] || !IsValidVehicle(vid)) return;

    new Float:vx, Float:vy, Float:vz;
    GetVehiclePos(vid, vx, vy, vz);
    new pobj = CreatePlayerObject(playerid, gVehAttachObj[vid][idx][voModelId], vx, vy, vz + 2.0, 0.0, 0.0, 0.0, 80.0);
    if (pobj == INVALID_OBJECT_ID) return;

    if (gVehAttachObj[vid][idx][voType] == 2)
    {
        new fsize = gVehAttachObj[vid][idx][voFontSize];
        if (fsize < 14) fsize = 14;
        if (fsize > 64) fsize = 64;
        new argb = gVehAttachObj[vid][idx][voColorArgb];
        if (argb == 0) argb = 0xFFFFFFFF;
        new stickerTxt[65], stickerFont[33];
        if (gVehAttachObj[vid][idx][voText][0] != '\0') format(stickerTxt, sizeof(stickerTxt), "%s", gVehAttachObj[vid][idx][voText]);
        else format(stickerTxt, sizeof(stickerTxt), "KOTA IMPIAN");
        Modshop_SanitizeFontName(gVehAttachObj[vid][idx][voFont], stickerFont, sizeof(stickerFont));

        SetPlayerObjectMaterialText(playerid, pobj,
            stickerTxt, 0,
            OBJECT_MATERIAL_SIZE_512x256,
            stickerFont, fsize, gVehAttachObj[vid][idx][voBold],
            argb, 0x00000000, OBJECT_MATERIAL_TEXT_ALIGN_CENTER);
    }
    else if (gVehAttachObj[vid][idx][voType] == 1 && gVehAttachObj[vid][idx][voColorArgb] != 0)
    {
        SetPlayerObjectMaterial(playerid, pobj, 0, -1, "none", "none", gVehAttachObj[vid][idx][voColorArgb]);
    }

    AttachPlayerObjectToVehicle(playerid, pobj, vid,
        gVehAttachObj[vid][idx][voOffX],
        gVehAttachObj[vid][idx][voOffY],
        gVehAttachObj[vid][idx][voOffZ],
        gVehAttachObj[vid][idx][voRotX],
        gVehAttachObj[vid][idx][voRotY],
        gVehAttachObj[vid][idx][voRotZ]);
    gModshopSess[playerid][msEditPObj][idx] = pobj;
}

static stock Modshop_BeginLiveEditObjects(playerid, vid)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS || !IsPlayerConnected(playerid)) return;
    if (vid <= 0 || vid >= MAX_VEHICLES || !IsValidVehicle(vid)) return;

    for (new i = 0; i < VEH_MAX_OBJECTS_PER_VEH; i++)
    {
        if (gVehAttachObj[vid][i][voHandle] != STREAMER_TAG_OBJECT:INVALID_STREAMER_ID)
        {
            DestroyDynamicObject(gVehAttachObj[vid][i][voHandle]);
            gVehAttachObj[vid][i][voHandle] = STREAMER_TAG_OBJECT:INVALID_STREAMER_ID;
        }
    }
    Streamer_Update(playerid, STREAMER_TYPE_OBJECT);

    for (new i = 0; i < VEH_MAX_OBJECTS_PER_VEH; i++)
    {
        Modshop_SyncLiveEditSlot(playerid, vid, i);
    }
}

static stock Modshop_EndLiveEditObjects(playerid, vid)
{
    if (playerid >= 0 && playerid < MAX_PLAYERS && IsPlayerConnected(playerid))
    {
        for (new i = 0; i < VEH_MAX_OBJECTS_PER_VEH; i++)
        {
            if (gModshopSess[playerid][msEditPObj][i] != INVALID_OBJECT_ID)
            {
                DestroyPlayerObject(playerid, gModshopSess[playerid][msEditPObj][i]);
                gModshopSess[playerid][msEditPObj][i] = INVALID_OBJECT_ID;
            }
        }
    }
    if (vid > 0 && vid < MAX_VEHICLES && IsValidVehicle(vid) && gVehRuntime[vid][vrActive])
    {
        for (new i = 0; i < VEH_MAX_OBJECTS_PER_VEH; i++)
        {
            if (gVehAttachObj[vid][i][voUsed] && gVehAttachObj[vid][i][voVisible])
            {
                VehMod_AttachObjectSlot(vid, i, false);
            }
        }
        VehMod_StreamerUpdateNearby(vid);
    }
}

stock VehMod_ApplyNeonVisual(vid, neonColor)
{
    if (vid <= 0 || vid >= MAX_VEHICLES || !IsValidVehicle(vid)) return;
    VehMod_DestroyNeonObjects(vid);

    new neonModel = VehMod_GetNeonModel(neonColor);
    if (neonModel <= 0)
    {
        VehMod_StreamerUpdateNearby(vid);
        return;
    }

    new model = GetVehicleModel(vid);
    if (!VehMod_IsFourWheelModdable(model)) return;

    new Float:sx = 2.0, Float:sy = 4.2, Float:sz = 1.4;
    GetVehicleModelInfo(model, VEHICLE_MODEL_INFO_SIZE, sx, sy, sz);
    new Float:offX = sx * 0.43;
    if (offX < 0.72) offX = 0.72;
    if (offX > 1.15) offX = 1.15;
    new Float:offZ = -(sz * 0.34);
    if (offZ > -0.35) offZ = -0.35;
    if (offZ < -0.68) offZ = -0.68;

    new Float:vx, Float:vy, Float:vz;
    GetVehiclePos(vid, vx, vy, vz);
    new vw = GetVehicleVirtualWorld(vid);
    gVehNeonObj[vid][0] = CreateDynamicObject(neonModel, vx, vy, vz, 0.0, 0.0, 0.0, vw, -1, -1, 70.0, 70.0);
    gVehNeonObj[vid][1] = CreateDynamicObject(neonModel, vx, vy, vz, 0.0, 0.0, 0.0, vw, -1, -1, 70.0, 70.0);
    AttachDynamicObjectToVehicle(gVehNeonObj[vid][0], vid, -offX, 0.0, offZ, 0.0, 0.0, 0.0);
    AttachDynamicObjectToVehicle(gVehNeonObj[vid][1], vid, offX, 0.0, offZ, 0.0, 0.0, 0.0);
    VehMod_StreamerUpdateNearby(vid);
}

stock VehMod_AttachObjectSlot(vid, idx, bool:updateStreamer = true)
{
    if (vid <= 0 || vid >= MAX_VEHICLES || idx < 0 || idx >= VEH_MAX_OBJECTS_PER_VEH) return;
    if (gVehAttachObj[vid][idx][voHandle] != STREAMER_TAG_OBJECT:INVALID_STREAMER_ID)
    {
        DestroyDynamicObject(gVehAttachObj[vid][idx][voHandle]);
        gVehAttachObj[vid][idx][voHandle] = STREAMER_TAG_OBJECT:INVALID_STREAMER_ID;
    }
    if (!gVehAttachObj[vid][idx][voUsed] || !gVehAttachObj[vid][idx][voVisible] || !IsValidVehicle(vid))
    {
        if (updateStreamer) VehMod_StreamerUpdateNearby(vid);
        return;
    }

    // Jika kendaraan sedang dibuka di Modshop oleh editor, delegasikan ke live PlayerObject (0-delay)
    new editorPid = Modshop_FindEditorForVehicle(vid);
    if (editorPid != INVALID_PLAYER_ID)
    {
        Modshop_SyncLiveEditSlot(editorPid, vid, idx);
        return;
    }

    new Float:vx, Float:vy, Float:vz;
    GetVehiclePos(vid, vx, vy, vz);
    new vw = GetVehicleVirtualWorld(vid);
    new Float:drawDist = (gVehAttachObj[vid][idx][voType] == 3) ? 45.0 : 65.0;
    new STREAMER_TAG_OBJECT:obj = CreateDynamicObject(
        gVehAttachObj[vid][idx][voModelId],
        vx, vy, vz,
        0.0, 0.0, 0.0,
        vw, -1, -1, drawDist, drawDist
    );
    if (obj == STREAMER_TAG_OBJECT:INVALID_STREAMER_ID) return;

    if (gVehAttachObj[vid][idx][voType] == 2)
    {
        new fsize = gVehAttachObj[vid][idx][voFontSize];
        if (fsize < 14) fsize = 14;
        if (fsize > 64) fsize = 64;
        new argb = gVehAttachObj[vid][idx][voColorArgb];
        if (argb == 0) argb = 0xFFFFFFFF;
        new stickerTxt[65], stickerFont[33];
        if (gVehAttachObj[vid][idx][voText][0] != '\0') format(stickerTxt, sizeof(stickerTxt), "%s", gVehAttachObj[vid][idx][voText]);
        else format(stickerTxt, sizeof(stickerTxt), "KOTA IMPIAN");
        Modshop_SanitizeFontName(gVehAttachObj[vid][idx][voFont], stickerFont, sizeof(stickerFont));
        SetDynamicObjectMaterialText(obj, 0,
            stickerTxt,
            OBJECT_MATERIAL_SIZE_512x256,
            stickerFont,
            fsize, gVehAttachObj[vid][idx][voBold] ? 1 : 0, argb, 0x00000000, OBJECT_MATERIAL_TEXT_ALIGN_CENTER);
    }
    else if (gVehAttachObj[vid][idx][voType] == 1 && gVehAttachObj[vid][idx][voColorArgb] != 0)
    {
        SetDynamicObjectMaterial(obj, 0, 0, "none", "none", gVehAttachObj[vid][idx][voColorArgb]);
    }

    AttachDynamicObjectToVehicle(obj, vid,
        gVehAttachObj[vid][idx][voOffX],
        gVehAttachObj[vid][idx][voOffY],
        gVehAttachObj[vid][idx][voOffZ],
        gVehAttachObj[vid][idx][voRotX],
        gVehAttachObj[vid][idx][voRotY],
        gVehAttachObj[vid][idx][voRotZ]);
    gVehAttachObj[vid][idx][voHandle] = obj;
    if (updateStreamer) VehMod_StreamerUpdateNearby(vid);
}

public VehMod_CleanupVehicleVisuals(vid)
{
    if (vid <= 0 || vid >= MAX_VEHICLES) return 0;
    new editorPid = Modshop_FindEditorForVehicle(vid);
    if (editorPid != INVALID_PLAYER_ID)
    {
        for (new i = 0; i < VEH_MAX_OBJECTS_PER_VEH; i++)
        {
            if (gModshopSess[editorPid][msEditPObj][i] != INVALID_OBJECT_ID)
            {
                DestroyPlayerObject(editorPid, gModshopSess[editorPid][msEditPObj][i]);
                gModshopSess[editorPid][msEditPObj][i] = INVALID_OBJECT_ID;
            }
        }
    }
    VehMod_DestroyNeonObjects(vid);
    for (new i = 0; i < VEH_MAX_OBJECTS_PER_VEH; i++)
    {
        if (gVehAttachObj[vid][i][voHandle] != STREAMER_TAG_OBJECT:INVALID_STREAMER_ID)
        {
            DestroyDynamicObject(gVehAttachObj[vid][i][voHandle]);
            gVehAttachObj[vid][i][voHandle] = STREAMER_TAG_OBJECT:INVALID_STREAMER_ID;
        }
        gVehAttachObj[vid][i][voUsed] = false;
        gVehAttachObj[vid][i][voDbId] = 0;
        gVehAttachObj[vid][i][voPresetIdx] = -1;
    }
    return 1;
}

public VehMod_OnOwnedVehicleSpawned(vid, playerid, slotIdx)
{
    #pragma unused playerid, slotIdx
    if (vid <= 0 || vid >= MAX_VEHICLES || !gVehRuntime[vid][vrActive] || !IsValidVehicle(vid)) return 0;

    for (new m = 0; m < VEH_MOD_SLOTS; m++)
    {
        new compId = gVehRuntime[vid][vrMods][m];
        if (compId >= 1000 && compId <= 1193)
        {
            AddVehicleComponent(vid, compId);
        }
    }
    ChangeVehicleColours(vid, gVehRuntime[vid][vrColor1], gVehRuntime[vid][vrColor2]);
    if (VehMod_SupportsPaintjob(gVehRuntime[vid][vrModel]) && gVehRuntime[vid][vrPaintjob] >= 0 && gVehRuntime[vid][vrPaintjob] <= 2)
    {
        ChangeVehiclePaintjob(vid, gVehRuntime[vid][vrPaintjob]);
    }
    if (gVehRuntime[vid][vrNeonColor] > 0)
    {
        VehMod_ApplyNeonVisual(vid, gVehRuntime[vid][vrNeonColor]);
    }

    // Muat aksesoris/stiker dari tabel vehicle_objects secara asinkron
    new dbId = gVehRuntime[vid][vrDbId];
    if (dbId > 0 && Db_IsConnected())
    {
        new q[384];
        mysql_format(gDbHandle, q, sizeof(q),
            "SELECT id, model_id, object_type, visible, color_argb, offset_x, offset_y, offset_z, rot_x, rot_y, rot_z, text_label, font_name, font_size " \
            "FROM vehicle_objects WHERE vehicle_id=%d ORDER BY id ASC LIMIT %d",
            dbId, VEH_MAX_OBJECTS_PER_VEH);
        mysql_tquery(gDbHandle, q, "OnVehObjectsLoaded", "ii", vid, dbId);
    }
    return 1;
}

public OnVehObjectsLoaded(vid, vehDbId)
{
    if (vid <= 0 || vid >= MAX_VEHICLES || !gVehRuntime[vid][vrActive] || gVehRuntime[vid][vrDbId] != vehDbId || !IsValidVehicle(vid))
    {
        return 1;
    }

    for (new i = 0; i < VEH_MAX_OBJECTS_PER_VEH; i++)
    {
        if (gVehAttachObj[vid][i][voHandle] != STREAMER_TAG_OBJECT:INVALID_STREAMER_ID)
        {
            DestroyDynamicObject(gVehAttachObj[vid][i][voHandle]);
            gVehAttachObj[vid][i][voHandle] = STREAMER_TAG_OBJECT:INVALID_STREAMER_ID;
        }
        gVehAttachObj[vid][i][voUsed] = false;
    }

    new rows = cache_num_rows();
    for (new r = 0; r < rows && r < VEH_MAX_OBJECTS_PER_VEH; r++)
    {
        new visInt = 1, rawFs = 28;
        gVehAttachObj[vid][r][voUsed] = true;
        cache_get_value_name_int(r, "id", gVehAttachObj[vid][r][voDbId]);
        cache_get_value_name_int(r, "model_id", gVehAttachObj[vid][r][voModelId]);
        cache_get_value_name_int(r, "object_type", gVehAttachObj[vid][r][voType]);
        gVehAttachObj[vid][r][voPresetIdx] = (gVehAttachObj[vid][r][voType] == 2) ? -1 : Modshop_FindPresetIndexByModel(gVehAttachObj[vid][r][voModelId]);
        cache_get_value_name_int(r, "visible", visInt);
        gVehAttachObj[vid][r][voVisible] = (visInt != 0);
        cache_get_value_name_int(r, "color_argb", gVehAttachObj[vid][r][voColorArgb]);
        cache_get_value_name_float(r, "offset_x", gVehAttachObj[vid][r][voOffX]);
        cache_get_value_name_float(r, "offset_y", gVehAttachObj[vid][r][voOffY]);
        cache_get_value_name_float(r, "offset_z", gVehAttachObj[vid][r][voOffZ]);
        cache_get_value_name_float(r, "rot_x", gVehAttachObj[vid][r][voRotX]);
        cache_get_value_name_float(r, "rot_y", gVehAttachObj[vid][r][voRotY]);
        cache_get_value_name_float(r, "rot_z", gVehAttachObj[vid][r][voRotZ]);
        cache_get_value_name(r, "text_label", gVehAttachObj[vid][r][voText], 65);
        cache_get_value_name(r, "font_name", gVehAttachObj[vid][r][voFont], 33);
        cache_get_value_name_int(r, "font_size", rawFs);
        gVehAttachObj[vid][r][voFontSize] = Modshop_DecodeFontSize(rawFs, gVehAttachObj[vid][r][voBold]);
        VehMod_AttachObjectSlot(vid, r, false);
    }
    VehMod_StreamerUpdateNearby(vid);

    // Jika pemilik/mekanik sedang membuka Modshop pada kendaraan ini, aktifkan live edit & segarkan daftar objek
    for (new idx = 0; idx < gConnectedCount; idx++)
    {
        new p = gConnectedPlayers[idx];
        if (IsPlayerConnected(p) && gModshopSess[p][msActive] && gModshopSess[p][msVid] == vid)
        {
            Modshop_BeginLiveEditObjects(p, vid);
            if (gPlayer[p][pModshopOpen]) Modshop_SendState(p);
        }
    }
    return 1;
}

public VehMod_OnVehicleDamageStatus(vehicleid, playerid)
{
    if (vehicleid <= 0 || vehicleid >= MAX_VEHICLES || !gVehRuntime[vehicleid][vrActive]) return 0;
    if (gVehRuntime[vehicleid][vrBodyUpgrade] > 0 && gVehRuntime[vehicleid][vrBodyArmorPool] > 0.0)
    {
        UpdateVehicleDamageStatus(vehicleid, VEHICLE_PANEL_STATUS:0, VEHICLE_DOOR_STATUS:0, VEHICLE_LIGHT_STATUS:0, VEHICLE_TYRE_STATUS:0);
        gVehRuntime[vehicleid][vrBodyArmorPool] -= 35.0;
        if (gVehRuntime[vehicleid][vrBodyArmorPool] <= 0.0)
        {
            gVehRuntime[vehicleid][vrBodyArmorPool] = 0.0;
            if (playerid >= 0 && playerid < MAX_PLAYERS && IsPlayerConnected(playerid))
            {
                Hud_Notify(playerid, "warning", "Perkuatan Bodi", "Pelindung bodi kendaraan habis! Perbaiki dengan Kotak Perkakas atau di Bengkel.", 4200);
            }
        }
        return 1;
    }
    return 0;
}

// =========================================================================
// 2. Deteksi Zona Modshop/Bengkel & Tabel Kompatibilitas Komponen GTA:SA
// =========================================================================
stock bool:VehMod_IsPointInModshopZone(Float:x, Float:y, Float:z, Float:radius = 7.5)
{
    new Float:dx, Float:dy, Float:dz, Float:r2 = radius * radius;
    dx = x - VEH_MODSHOP_BAY1_X; dy = y - VEH_MODSHOP_BAY1_Y; dz = z - VEH_MODSHOP_BAY1_Z;
    if ((dx * dx + dy * dy) <= r2 && floatabs(dz) <= 4.0) return true;

    dx = x - VEH_MODSHOP_BAY2_X; dy = y - VEH_MODSHOP_BAY2_Y; dz = z - VEH_MODSHOP_BAY2_Z;
    if ((dx * dx + dy * dy) <= r2 && floatabs(dz) <= 4.0) return true;

    // 6 bay Bengkel Kota Fort Carson (dari faction_config.inc — koordinat identik)
    static const Float:bayCoords[6][3] =
    {
        { -99.0523, 1001.3745, 20.3884 },
        { -89.1023, 1001.4139, 20.3884 },
        { -79.5917, 1001.5738, 20.3884 },
        { -108.9292, 1019.5714, 20.3884 },
        { -108.9932, 1000.7455, 20.3884 },
        { -79.0024, 1005.4823, 29.4514 }
    };
    for (new i = 0; i < 6; i++)
    {
        dx = x - bayCoords[i][0]; dy = y - bayCoords[i][1]; dz = z - bayCoords[i][2];
        if ((dx * dx + dy * dy) <= r2 && floatabs(dz) <= 4.5) return true;
    }
    return false;
}

stock bool:VehMod_IsPlayerInModshopZone(playerid, Float:radius = 8.0)
{
    if (GetPlayerInterior(playerid) != 0 || GetPlayerVirtualWorld(playerid) != 0) return false;
    new Float:px, Float:py, Float:pz;
    GetPlayerPos(playerid, px, py, pz);
    return VehMod_IsPointInModshopZone(px, py, pz, radius);
}

stock bool:VehMod_IsVehicleInModshopZone(vid, Float:radius = 8.5)
{
    if (vid <= 0 || vid >= MAX_VEHICLES || !IsValidVehicle(vid) || GetVehicleVirtualWorld(vid) != 0) return false;
    new Float:vx, Float:vy, Float:vz;
    GetVehiclePos(vid, vx, vy, vz);
    return VehMod_IsPointInModshopZone(vx, vy, vz, radius);
}

static stock Modshop_ApplyPrice(basePrice, bool:isMech)
{
    if (!isMech) return basePrice;
    new disc = (basePrice * (100 - MODSHOP_MECH_DISCOUNT_PCT)) / 100;
    return (disc < 50) ? 50 : disc;
}

static stock bool:VehMod_IsTransfenderCar(model)
{
    switch (model)
    {
        case 400, 401, 402, 404, 405, 410, 415, 418, 420, 421, 422, 426, 436, 439, 458,
             474, 475, 477, 479, 480, 489, 491, 492, 496, 500, 505, 507, 516, 517, 518,
             526, 527, 529, 540, 542, 546, 547, 549, 550, 551, 555, 580, 585, 587, 589,
             600, 602, 603:
            return true;
    }
    return false;
}

// Memetakan komponen GTA:SA ke indeks slot 0..16 (konsisten dengan GM lama)
stock VehMod_GetSlotForComponent(compId)
{
    switch (compId)
    {
        // 0: Spoiler
        case 1000..1003, 1014..1016, 1023, 1049, 1050, 1058, 1060, 1138, 1139, 1146, 1147, 1158, 1162..1164:
            return 0;
        // 1: Nitro
        case 1008..1010:
            return 1;
        // 2: Front Bumper
        case 1115..1117, 1152, 1153, 1155, 1157, 1160, 1165, 1166, 1169..1175, 1179, 1181, 1182, 1185, 1188..1191:
            return 2;
        // 3: Rear Bumper
        case 1109, 1110, 1140, 1141, 1148..1151, 1154, 1156, 1159, 1161, 1167, 1168, 1176..1178, 1180, 1183, 1184, 1186, 1187, 1192, 1193:
            return 3;
        // 4: Exhaust
        case 1018..1022, 1028, 1029, 1034, 1037, 1043..1046, 1059, 1064..1066, 1089, 1092, 1104, 1105, 1113, 1114, 1126, 1127, 1129, 1132, 1135, 1136:
            return 4;
        // 5: Vent R, 6: Vent L
        case 1142, 1144:
            return 5;
        case 1143, 1145:
            return 6;
        // 7: Hood
        case 1004, 1005, 1011, 1012:
            return 7;
        // 8: Roof
        case 1006, 1032, 1033, 1035, 1038, 1053..1055, 1061, 1067, 1068, 1088, 1091, 1103, 1128, 1130, 1131:
            return 8;
        // 9: Left Skirt
        case 1007, 1026, 1031, 1036, 1039, 1042, 1047, 1048, 1056, 1057, 1069, 1070, 1090, 1093, 1102, 1106, 1108, 1118, 1119, 1134:
            return 9;
        // 10: Right Skirt
        case 1017, 1027, 1030, 1040, 1041, 1051, 1052, 1062, 1063, 1071, 1072, 1094, 1095, 1099, 1101, 1107, 1120, 1121, 1124, 1133, 1137:
            return 10;
        // 11: Hydraulics
        case 1087:
            return 11;
        // 12: Stereo
        case 1086:
            return 12;
        // 14: Bullbars
        case 1100, 1123, 1125:
            return 14;
        // 15: Wheels
        case 1025, 1073..1085, 1096..1098:
            return 15;
        // 16: Lights
        case 1013, 1024:
            return 16;
    }
    return -1;
}

stock VehMod_GetPairComponent(compId)
{
    switch (compId)
    {
        // Side Skirt pairs L -> R
        case 1007: return 1017;
        case 1026: return 1027;
        case 1031: return 1030;
        case 1036: return 1040;
        case 1039: return 1041;
        case 1042: return 1099;
        case 1047: return 1051;
        case 1048: return 1052;
        case 1056: return 1062;
        case 1057: return 1063;
        case 1069: return 1071;
        case 1070: return 1072;
        case 1090: return 1094;
        case 1093: return 1095;
        case 1102: return 1133;
        case 1106: return 1124;
        case 1108: return 1107;
        case 1118: return 1120;
        case 1119: return 1121;
        case 1134: return 1137;
        // Vent pairs
        case 1142: return 1143;
        case 1144: return 1145;
    }
    return 0;
}

static stock Modshop_AppendComp(dest[], len, &bool:first, const cat[], compId, const label[], price, const installed[])
{
    new slot = VehMod_GetSlotForComponent(compId);
    if (slot < 0) return;
    new bool:has = (installed[slot] == compId);
    new item[192];
    format(item, sizeof(item),
        "%s{\"cat\":\"%s\",\"slot\":%d,\"id\":%d,\"name\":\"%s\",\"price\":%d,\"installed\":%s}",
        first ? "" : ",", cat, slot, compId, label, price, has ? "true" : "false");
    if (strlen(dest) + strlen(item) + 8 < len)
    {
        strcat(dest, item, len);
        first = false;
    }
}

// Mengembalikan harga komponen valid untuk model tertentu (0 = tidak kompatibel!)
stock VehMod_GetCompatibleCompPrice(model, compId, bool:isMech)
{
    if (!VehMod_IsFourWheelModdable(model)) return 0;

    // Universal 4-wheel: Velg, Nitro, Hydraulics
    switch (compId)
    {
        case 1025, 1073..1085, 1096..1098: return Modshop_ApplyPrice(MODSHOP_PRICE_WHEELS, isMech);
        case 1009: return Modshop_ApplyPrice(MODSHOP_PRICE_NITRO_2X, isMech);
        case 1008: return Modshop_ApplyPrice(MODSHOP_PRICE_NITRO_5X, isMech);
        case 1010: return Modshop_ApplyPrice(MODSHOP_PRICE_NITRO_10X, isMech);
        case 1087: return Modshop_ApplyPrice(MODSHOP_PRICE_HYDRAULICS, isMech);
    }

    // WAA Tuners (558 Uranus, 559 Jester, 560 Sultan, 561 Stratum, 562 Elegy, 565 Flash)
    switch (model)
    {
        case 560: // Sultan
            switch (compId)
            {
                case 1138, 1139: return Modshop_ApplyPrice(MODSHOP_PRICE_SPOILER, isMech);
                case 1028, 1029: return Modshop_ApplyPrice(MODSHOP_PRICE_EXHAUST, isMech);
                case 1169, 1170, 1140, 1141: return Modshop_ApplyPrice(MODSHOP_PRICE_BUMPER, isMech);
                case 1032, 1033: return Modshop_ApplyPrice(MODSHOP_PRICE_ROOF, isMech);
                case 1026, 1031: return Modshop_ApplyPrice(MODSHOP_PRICE_SKIRT, isMech);
            }
        case 562: // Elegy
            switch (compId)
            {
                case 1146, 1147: return Modshop_ApplyPrice(MODSHOP_PRICE_SPOILER, isMech);
                case 1034, 1037: return Modshop_ApplyPrice(MODSHOP_PRICE_EXHAUST, isMech);
                case 1171, 1172, 1148, 1149: return Modshop_ApplyPrice(MODSHOP_PRICE_BUMPER, isMech);
                case 1035, 1038: return Modshop_ApplyPrice(MODSHOP_PRICE_ROOF, isMech);
                case 1036, 1039: return Modshop_ApplyPrice(MODSHOP_PRICE_SKIRT, isMech);
            }
        case 559: // Jester
            switch (compId)
            {
                case 1158, 1162: return Modshop_ApplyPrice(MODSHOP_PRICE_SPOILER, isMech);
                case 1065, 1066: return Modshop_ApplyPrice(MODSHOP_PRICE_EXHAUST, isMech);
                case 1160, 1173, 1159, 1161: return Modshop_ApplyPrice(MODSHOP_PRICE_BUMPER, isMech);
                case 1067, 1068: return Modshop_ApplyPrice(MODSHOP_PRICE_ROOF, isMech);
                case 1069, 1070: return Modshop_ApplyPrice(MODSHOP_PRICE_SKIRT, isMech);
            }
        case 565: // Flash
            switch (compId)
            {
                case 1049, 1050: return Modshop_ApplyPrice(MODSHOP_PRICE_SPOILER, isMech);
                case 1045, 1046: return Modshop_ApplyPrice(MODSHOP_PRICE_EXHAUST, isMech);
                case 1152, 1153, 1150, 1151: return Modshop_ApplyPrice(MODSHOP_PRICE_BUMPER, isMech);
                case 1053, 1054: return Modshop_ApplyPrice(MODSHOP_PRICE_ROOF, isMech);
                case 1047, 1048: return Modshop_ApplyPrice(MODSHOP_PRICE_SKIRT, isMech);
            }
        case 561: // Stratum
            switch (compId)
            {
                case 1058, 1060: return Modshop_ApplyPrice(MODSHOP_PRICE_SPOILER, isMech);
                case 1059, 1064: return Modshop_ApplyPrice(MODSHOP_PRICE_EXHAUST, isMech);
                case 1155, 1157, 1154, 1156: return Modshop_ApplyPrice(MODSHOP_PRICE_BUMPER, isMech);
                case 1055, 1061: return Modshop_ApplyPrice(MODSHOP_PRICE_ROOF, isMech);
                case 1056, 1057: return Modshop_ApplyPrice(MODSHOP_PRICE_SKIRT, isMech);
            }
        case 558: // Uranus
            switch (compId)
            {
                case 1163, 1164: return Modshop_ApplyPrice(MODSHOP_PRICE_SPOILER, isMech);
                case 1089, 1092: return Modshop_ApplyPrice(MODSHOP_PRICE_EXHAUST, isMech);
                case 1165, 1166, 1167, 1168: return Modshop_ApplyPrice(MODSHOP_PRICE_BUMPER, isMech);
                case 1088, 1091: return Modshop_ApplyPrice(MODSHOP_PRICE_ROOF, isMech);
                case 1090, 1093: return Modshop_ApplyPrice(MODSHOP_PRICE_SKIRT, isMech);
            }
        // Loco Lowriders
        case 534: // Remington
            switch (compId)
            {
                case 1126, 1127: return Modshop_ApplyPrice(MODSHOP_PRICE_EXHAUST, isMech);
                case 1179, 1185, 1178, 1180: return Modshop_ApplyPrice(MODSHOP_PRICE_BUMPER, isMech);
                case 1106: return Modshop_ApplyPrice(MODSHOP_PRICE_SKIRT, isMech);
                case 1100, 1123, 1125: return Modshop_ApplyPrice(MODSHOP_PRICE_HOOD_VENT, isMech);
            }
        case 535: // Slamvan
            switch (compId)
            {
                case 1113, 1114, 1135, 1136: return Modshop_ApplyPrice(MODSHOP_PRICE_EXHAUST, isMech);
                case 1115, 1116, 1109, 1110: return Modshop_ApplyPrice(MODSHOP_PRICE_BUMPER, isMech);
                case 1118, 1119: return Modshop_ApplyPrice(MODSHOP_PRICE_SKIRT, isMech);
            }
        case 536: // Blade
            switch (compId)
            {
                case 1104, 1105: return Modshop_ApplyPrice(MODSHOP_PRICE_EXHAUST, isMech);
                case 1181, 1182, 1183, 1184: return Modshop_ApplyPrice(MODSHOP_PRICE_BUMPER, isMech);
                case 1103, 1128: return Modshop_ApplyPrice(MODSHOP_PRICE_ROOF, isMech);
                case 1108: return Modshop_ApplyPrice(MODSHOP_PRICE_SKIRT, isMech);
            }
        case 567: // Savanna
            switch (compId)
            {
                case 1129, 1132: return Modshop_ApplyPrice(MODSHOP_PRICE_EXHAUST, isMech);
                case 1188, 1189, 1186, 1187: return Modshop_ApplyPrice(MODSHOP_PRICE_BUMPER, isMech);
                case 1130, 1131: return Modshop_ApplyPrice(MODSHOP_PRICE_ROOF, isMech);
                case 1102: return Modshop_ApplyPrice(MODSHOP_PRICE_SKIRT, isMech);
            }
        case 575: // Broadway
            switch (compId)
            {
                case 1043, 1044: return Modshop_ApplyPrice(MODSHOP_PRICE_EXHAUST, isMech);
                case 1174, 1175, 1176, 1177: return Modshop_ApplyPrice(MODSHOP_PRICE_BUMPER, isMech);
                case 1042: return Modshop_ApplyPrice(MODSHOP_PRICE_SKIRT, isMech);
            }
        case 576: // Tornado
            switch (compId)
            {
                case 1113, 1114: return Modshop_ApplyPrice(MODSHOP_PRICE_EXHAUST, isMech);
                case 1190, 1191, 1192, 1193: return Modshop_ApplyPrice(MODSHOP_PRICE_BUMPER, isMech);
                case 1134: return Modshop_ApplyPrice(MODSHOP_PRICE_SKIRT, isMech);
            }
    }

    if (VehMod_IsTransfenderCar(model))
    {
        switch (compId)
        {
            case 1000..1003, 1014, 1015, 1023: return Modshop_ApplyPrice(MODSHOP_PRICE_SPOILER, isMech);
            case 1018..1021: return Modshop_ApplyPrice(MODSHOP_PRICE_EXHAUST, isMech);
            case 1006: return Modshop_ApplyPrice(MODSHOP_PRICE_ROOF, isMech);
            case 1007: return Modshop_ApplyPrice(MODSHOP_PRICE_SKIRT, isMech);
            case 1004, 1005, 1011, 1012, 1013, 1024, 1142, 1144: return Modshop_ApplyPrice(MODSHOP_PRICE_HOOD_VENT, isMech);
        }
    }
    return 0;
}

static stock Modshop_BuildCompatComponentsJson(model, const installed[], bool:isMech, dest[], len)
{
    dest[0] = '\0';
    strcat(dest, "[", len);
    new bool:first = true;

    if (!VehMod_IsFourWheelModdable(model))
    {
        strcat(dest, "]", len);
        return;
    }

    // Velg (semua mobil 4 roda)
    static const wheelIds[17] = { 1025, 1073, 1074, 1075, 1076, 1077, 1078, 1079, 1080, 1081, 1082, 1083, 1084, 1085, 1096, 1097, 1098 };
    static const wheelNames[17][] = {
        "Velg Offroad", "Velg Shadow", "Velg Mega", "Velg Rimshine", "Velg Wires", "Velg Classic",
        "Velg Twist", "Velg Cutter", "Velg Switch", "Velg Grove", "Velg Import", "Velg Dollar",
        "Velg Trance", "Velg Atomic", "Velg Ahab", "Velg Virtual", "Velg Access"
    };
    new pWheel = Modshop_ApplyPrice(MODSHOP_PRICE_WHEELS, isMech);
    for (new i = 0; i < 17; i++)
    {
        Modshop_AppendComp(dest, len, first, "Velg", wheelIds[i], wheelNames[i], pWheel, installed);
    }

    // Nitro & Hydraulics
    Modshop_AppendComp(dest, len, first, "Nitro", 1009, "Nitro 2x Boost", Modshop_ApplyPrice(MODSHOP_PRICE_NITRO_2X, isMech), installed);
    Modshop_AppendComp(dest, len, first, "Nitro", 1008, "Nitro 5x Boost", Modshop_ApplyPrice(MODSHOP_PRICE_NITRO_5X, isMech), installed);
    Modshop_AppendComp(dest, len, first, "Nitro", 1010, "Nitro 10x Boost", Modshop_ApplyPrice(MODSHOP_PRICE_NITRO_10X, isMech), installed);
    Modshop_AppendComp(dest, len, first, "Suspensi", 1087, "Hydraulics", Modshop_ApplyPrice(MODSHOP_PRICE_HYDRAULICS, isMech), installed);

    new pSp = Modshop_ApplyPrice(MODSHOP_PRICE_SPOILER, isMech);
    new pEx = Modshop_ApplyPrice(MODSHOP_PRICE_EXHAUST, isMech);
    new pBp = Modshop_ApplyPrice(MODSHOP_PRICE_BUMPER, isMech);
    new pRf = Modshop_ApplyPrice(MODSHOP_PRICE_ROOF, isMech);
    new pSk = Modshop_ApplyPrice(MODSHOP_PRICE_SKIRT, isMech);
    new pHv = Modshop_ApplyPrice(MODSHOP_PRICE_HOOD_VENT, isMech);

    switch (model)
    {
        case 560: // Sultan
        {
            Modshop_AppendComp(dest, len, first, "Spoiler", 1138, "Spoiler Alien", pSp, installed);
            Modshop_AppendComp(dest, len, first, "Spoiler", 1139, "Spoiler X-Flow", pSp, installed);
            Modshop_AppendComp(dest, len, first, "Knalpot", 1028, "Knalpot Alien", pEx, installed);
            Modshop_AppendComp(dest, len, first, "Knalpot", 1029, "Knalpot X-Flow", pEx, installed);
            Modshop_AppendComp(dest, len, first, "Bumper", 1169, "Bumper Depan Alien", pBp, installed);
            Modshop_AppendComp(dest, len, first, "Bumper", 1170, "Bumper Depan X-Flow", pBp, installed);
            Modshop_AppendComp(dest, len, first, "Bumper", 1141, "Bumper Belakang Alien", pBp, installed);
            Modshop_AppendComp(dest, len, first, "Bumper", 1140, "Bumper Belakang X-Flow", pBp, installed);
            Modshop_AppendComp(dest, len, first, "Atap", 1032, "Atap Scoop Alien", pRf, installed);
            Modshop_AppendComp(dest, len, first, "Atap", 1033, "Atap Scoop X-Flow", pRf, installed);
            Modshop_AppendComp(dest, len, first, "Side Skirt", 1026, "Side Skirt Alien (L+R)", pSk, installed);
            Modshop_AppendComp(dest, len, first, "Side Skirt", 1031, "Side Skirt X-Flow (L+R)", pSk, installed);
        }
        case 562: // Elegy
        {
            Modshop_AppendComp(dest, len, first, "Spoiler", 1147, "Spoiler Alien", pSp, installed);
            Modshop_AppendComp(dest, len, first, "Spoiler", 1146, "Spoiler X-Flow", pSp, installed);
            Modshop_AppendComp(dest, len, first, "Knalpot", 1034, "Knalpot Alien", pEx, installed);
            Modshop_AppendComp(dest, len, first, "Knalpot", 1037, "Knalpot X-Flow", pEx, installed);
            Modshop_AppendComp(dest, len, first, "Bumper", 1171, "Bumper Depan Alien", pBp, installed);
            Modshop_AppendComp(dest, len, first, "Bumper", 1172, "Bumper Depan X-Flow", pBp, installed);
            Modshop_AppendComp(dest, len, first, "Bumper", 1149, "Bumper Belakang Alien", pBp, installed);
            Modshop_AppendComp(dest, len, first, "Bumper", 1148, "Bumper Belakang X-Flow", pBp, installed);
            Modshop_AppendComp(dest, len, first, "Atap", 1038, "Atap Scoop Alien", pRf, installed);
            Modshop_AppendComp(dest, len, first, "Atap", 1035, "Atap Scoop X-Flow", pRf, installed);
            Modshop_AppendComp(dest, len, first, "Side Skirt", 1036, "Side Skirt Alien (L+R)", pSk, installed);
            Modshop_AppendComp(dest, len, first, "Side Skirt", 1039, "Side Skirt X-Flow (L+R)", pSk, installed);
        }
        case 559: // Jester
        {
            Modshop_AppendComp(dest, len, first, "Spoiler", 1162, "Spoiler Alien", pSp, installed);
            Modshop_AppendComp(dest, len, first, "Spoiler", 1158, "Spoiler X-Flow", pSp, installed);
            Modshop_AppendComp(dest, len, first, "Knalpot", 1065, "Knalpot Alien", pEx, installed);
            Modshop_AppendComp(dest, len, first, "Knalpot", 1066, "Knalpot X-Flow", pEx, installed);
            Modshop_AppendComp(dest, len, first, "Bumper", 1160, "Bumper Depan Alien", pBp, installed);
            Modshop_AppendComp(dest, len, first, "Bumper", 1173, "Bumper Depan X-Flow", pBp, installed);
            Modshop_AppendComp(dest, len, first, "Bumper", 1159, "Bumper Belakang Alien", pBp, installed);
            Modshop_AppendComp(dest, len, first, "Bumper", 1161, "Bumper Belakang X-Flow", pBp, installed);
            Modshop_AppendComp(dest, len, first, "Atap", 1067, "Atap Scoop Alien", pRf, installed);
            Modshop_AppendComp(dest, len, first, "Atap", 1068, "Atap Scoop X-Flow", pRf, installed);
            Modshop_AppendComp(dest, len, first, "Side Skirt", 1069, "Side Skirt Alien (L+R)", pSk, installed);
            Modshop_AppendComp(dest, len, first, "Side Skirt", 1070, "Side Skirt X-Flow (L+R)", pSk, installed);
        }
        case 565: // Flash
        {
            Modshop_AppendComp(dest, len, first, "Spoiler", 1049, "Spoiler Alien", pSp, installed);
            Modshop_AppendComp(dest, len, first, "Spoiler", 1050, "Spoiler X-Flow", pSp, installed);
            Modshop_AppendComp(dest, len, first, "Knalpot", 1046, "Knalpot Alien", pEx, installed);
            Modshop_AppendComp(dest, len, first, "Knalpot", 1045, "Knalpot X-Flow", pEx, installed);
            Modshop_AppendComp(dest, len, first, "Bumper", 1153, "Bumper Depan Alien", pBp, installed);
            Modshop_AppendComp(dest, len, first, "Bumper", 1152, "Bumper Depan X-Flow", pBp, installed);
            Modshop_AppendComp(dest, len, first, "Bumper", 1150, "Bumper Belakang Alien", pBp, installed);
            Modshop_AppendComp(dest, len, first, "Bumper", 1151, "Bumper Belakang X-Flow", pBp, installed);
            Modshop_AppendComp(dest, len, first, "Atap", 1054, "Atap Scoop Alien", pRf, installed);
            Modshop_AppendComp(dest, len, first, "Atap", 1053, "Atap Scoop X-Flow", pRf, installed);
            Modshop_AppendComp(dest, len, first, "Side Skirt", 1047, "Side Skirt Alien (L+R)", pSk, installed);
            Modshop_AppendComp(dest, len, first, "Side Skirt", 1048, "Side Skirt X-Flow (L+R)", pSk, installed);
        }
        case 561: // Stratum
        {
            Modshop_AppendComp(dest, len, first, "Spoiler", 1058, "Spoiler Alien", pSp, installed);
            Modshop_AppendComp(dest, len, first, "Spoiler", 1060, "Spoiler X-Flow", pSp, installed);
            Modshop_AppendComp(dest, len, first, "Knalpot", 1064, "Knalpot Alien", pEx, installed);
            Modshop_AppendComp(dest, len, first, "Knalpot", 1059, "Knalpot X-Flow", pEx, installed);
            Modshop_AppendComp(dest, len, first, "Bumper", 1155, "Bumper Depan Alien", pBp, installed);
            Modshop_AppendComp(dest, len, first, "Bumper", 1157, "Bumper Depan X-Flow", pBp, installed);
            Modshop_AppendComp(dest, len, first, "Bumper", 1154, "Bumper Belakang Alien", pBp, installed);
            Modshop_AppendComp(dest, len, first, "Bumper", 1156, "Bumper Belakang X-Flow", pBp, installed);
            Modshop_AppendComp(dest, len, first, "Atap", 1055, "Atap Scoop Alien", pRf, installed);
            Modshop_AppendComp(dest, len, first, "Atap", 1061, "Atap Scoop X-Flow", pRf, installed);
            Modshop_AppendComp(dest, len, first, "Side Skirt", 1056, "Side Skirt Alien (L+R)", pSk, installed);
            Modshop_AppendComp(dest, len, first, "Side Skirt", 1057, "Side Skirt X-Flow (L+R)", pSk, installed);
        }
        case 558: // Uranus
        {
            Modshop_AppendComp(dest, len, first, "Spoiler", 1164, "Spoiler Alien", pSp, installed);
            Modshop_AppendComp(dest, len, first, "Spoiler", 1163, "Spoiler X-Flow", pSp, installed);
            Modshop_AppendComp(dest, len, first, "Knalpot", 1089, "Knalpot Alien", pEx, installed);
            Modshop_AppendComp(dest, len, first, "Knalpot", 1092, "Knalpot X-Flow", pEx, installed);
            Modshop_AppendComp(dest, len, first, "Bumper", 1166, "Bumper Depan Alien", pBp, installed);
            Modshop_AppendComp(dest, len, first, "Bumper", 1165, "Bumper Depan X-Flow", pBp, installed);
            Modshop_AppendComp(dest, len, first, "Bumper", 1168, "Bumper Belakang Alien", pBp, installed);
            Modshop_AppendComp(dest, len, first, "Bumper", 1167, "Bumper Belakang X-Flow", pBp, installed);
            Modshop_AppendComp(dest, len, first, "Atap", 1088, "Atap Scoop Alien", pRf, installed);
            Modshop_AppendComp(dest, len, first, "Atap", 1091, "Atap Scoop X-Flow", pRf, installed);
            Modshop_AppendComp(dest, len, first, "Side Skirt", 1090, "Side Skirt Alien (L+R)", pSk, installed);
            Modshop_AppendComp(dest, len, first, "Side Skirt", 1093, "Side Skirt X-Flow (L+R)", pSk, installed);
        }
        case 534: // Remington
        {
            Modshop_AppendComp(dest, len, first, "Knalpot", 1126, "Knalpot Chrome", pEx, installed);
            Modshop_AppendComp(dest, len, first, "Knalpot", 1127, "Knalpot Slamin", pEx, installed);
            Modshop_AppendComp(dest, len, first, "Bumper", 1179, "Bumper Depan Chrome", pBp, installed);
            Modshop_AppendComp(dest, len, first, "Bumper", 1185, "Bumper Depan Slamin", pBp, installed);
            Modshop_AppendComp(dest, len, first, "Bumper", 1180, "Bumper Belakang Chrome", pBp, installed);
            Modshop_AppendComp(dest, len, first, "Bumper", 1178, "Bumper Belakang Slamin", pBp, installed);
            Modshop_AppendComp(dest, len, first, "Side Skirt", 1106, "Side Skirt Chrome Arches", pSk, installed);
            Modshop_AppendComp(dest, len, first, "Bullbar", 1100, "Chrome Grill", pHv, installed);
            Modshop_AppendComp(dest, len, first, "Bullbar", 1123, "Chrome Bars", pHv, installed);
        }
        case 535: // Slamvan
        {
            Modshop_AppendComp(dest, len, first, "Knalpot", 1136, "Knalpot Chrome", pEx, installed);
            Modshop_AppendComp(dest, len, first, "Knalpot", 1135, "Knalpot Slamin", pEx, installed);
            Modshop_AppendComp(dest, len, first, "Bumper", 1115, "Bumper Depan Chrome", pBp, installed);
            Modshop_AppendComp(dest, len, first, "Bumper", 1116, "Bumper Depan Slamin", pBp, installed);
            Modshop_AppendComp(dest, len, first, "Bumper", 1109, "Bumper Belakang Chrome", pBp, installed);
            Modshop_AppendComp(dest, len, first, "Bumper", 1110, "Bumper Belakang Slamin", pBp, installed);
            Modshop_AppendComp(dest, len, first, "Side Skirt", 1118, "Side Skirt Trim (L+R)", pSk, installed);
            Modshop_AppendComp(dest, len, first, "Side Skirt", 1119, "Side Skirt Wheelcovers (L+R)", pSk, installed);
        }
        case 536: // Blade
        {
            Modshop_AppendComp(dest, len, first, "Knalpot", 1104, "Knalpot Chrome", pEx, installed);
            Modshop_AppendComp(dest, len, first, "Knalpot", 1105, "Knalpot Slamin", pEx, installed);
            Modshop_AppendComp(dest, len, first, "Bumper", 1182, "Bumper Depan Chrome", pBp, installed);
            Modshop_AppendComp(dest, len, first, "Bumper", 1181, "Bumper Depan Slamin", pBp, installed);
            Modshop_AppendComp(dest, len, first, "Bumper", 1184, "Bumper Belakang Chrome", pBp, installed);
            Modshop_AppendComp(dest, len, first, "Bumper", 1183, "Bumper Belakang Slamin", pBp, installed);
            Modshop_AppendComp(dest, len, first, "Atap", 1128, "Atap Hardtop", pRf, installed);
            Modshop_AppendComp(dest, len, first, "Atap", 1103, "Atap Softtop", pRf, installed);
            Modshop_AppendComp(dest, len, first, "Side Skirt", 1108, "Side Skirt Chrome (L+R)", pSk, installed);
        }
        case 567: // Savanna
        {
            Modshop_AppendComp(dest, len, first, "Knalpot", 1129, "Knalpot Chrome", pEx, installed);
            Modshop_AppendComp(dest, len, first, "Knalpot", 1132, "Knalpot Slamin", pEx, installed);
            Modshop_AppendComp(dest, len, first, "Bumper", 1189, "Bumper Depan Chrome", pBp, installed);
            Modshop_AppendComp(dest, len, first, "Bumper", 1188, "Bumper Depan Slamin", pBp, installed);
            Modshop_AppendComp(dest, len, first, "Bumper", 1187, "Bumper Belakang Chrome", pBp, installed);
            Modshop_AppendComp(dest, len, first, "Bumper", 1186, "Bumper Belakang Slamin", pBp, installed);
            Modshop_AppendComp(dest, len, first, "Atap", 1130, "Atap Hardtop", pRf, installed);
            Modshop_AppendComp(dest, len, first, "Atap", 1131, "Atap Softtop", pRf, installed);
            Modshop_AppendComp(dest, len, first, "Side Skirt", 1102, "Side Skirt Chrome (L+R)", pSk, installed);
        }
        case 575: // Broadway
        {
            Modshop_AppendComp(dest, len, first, "Knalpot", 1044, "Knalpot Chrome", pEx, installed);
            Modshop_AppendComp(dest, len, first, "Knalpot", 1043, "Knalpot Slamin", pEx, installed);
            Modshop_AppendComp(dest, len, first, "Bumper", 1174, "Bumper Depan Chrome", pBp, installed);
            Modshop_AppendComp(dest, len, first, "Bumper", 1175, "Bumper Depan Slamin", pBp, installed);
            Modshop_AppendComp(dest, len, first, "Bumper", 1176, "Bumper Belakang Chrome", pBp, installed);
            Modshop_AppendComp(dest, len, first, "Bumper", 1177, "Bumper Belakang Slamin", pBp, installed);
            Modshop_AppendComp(dest, len, first, "Side Skirt", 1042, "Side Skirt Chrome (L+R)", pSk, installed);
        }
        case 576: // Tornado
        {
            Modshop_AppendComp(dest, len, first, "Knalpot", 1113, "Knalpot Chrome", pEx, installed);
            Modshop_AppendComp(dest, len, first, "Knalpot", 1114, "Knalpot Slamin", pEx, installed);
            Modshop_AppendComp(dest, len, first, "Bumper", 1191, "Bumper Depan Chrome", pBp, installed);
            Modshop_AppendComp(dest, len, first, "Bumper", 1190, "Bumper Depan Slamin", pBp, installed);
            Modshop_AppendComp(dest, len, first, "Bumper", 1192, "Bumper Belakang Chrome", pBp, installed);
            Modshop_AppendComp(dest, len, first, "Bumper", 1193, "Bumper Belakang Slamin", pBp, installed);
            Modshop_AppendComp(dest, len, first, "Side Skirt", 1134, "Side Skirt Chrome (L+R)", pSk, installed);
        }
        default:
        {
            if (VehMod_IsTransfenderCar(model))
            {
                Modshop_AppendComp(dest, len, first, "Spoiler", 1000, "Spoiler Pro", pSp, installed);
                Modshop_AppendComp(dest, len, first, "Spoiler", 1001, "Spoiler Win", pSp, installed);
                Modshop_AppendComp(dest, len, first, "Spoiler", 1002, "Spoiler Drag", pSp, installed);
                Modshop_AppendComp(dest, len, first, "Spoiler", 1003, "Spoiler Alpha", pSp, installed);
                Modshop_AppendComp(dest, len, first, "Spoiler", 1023, "Spoiler Fury", pSp, installed);
                Modshop_AppendComp(dest, len, first, "Knalpot", 1018, "Knalpot Upswept", pEx, installed);
                Modshop_AppendComp(dest, len, first, "Knalpot", 1019, "Knalpot Twin", pEx, installed);
                Modshop_AppendComp(dest, len, first, "Knalpot", 1020, "Knalpot Large", pEx, installed);
                Modshop_AppendComp(dest, len, first, "Knalpot", 1021, "Knalpot Medium", pEx, installed);
                Modshop_AppendComp(dest, len, first, "Atap", 1006, "Atap Roof Scoop", pRf, installed);
                Modshop_AppendComp(dest, len, first, "Side Skirt", 1007, "Side Skirt Sport (L+R)", pSk, installed);
                Modshop_AppendComp(dest, len, first, "Kap & Lampu", 1004, "Kap Champ Scoop", pHv, installed);
                Modshop_AppendComp(dest, len, first, "Kap & Lampu", 1005, "Kap Fury Scoop", pHv, installed);
                Modshop_AppendComp(dest, len, first, "Kap & Lampu", 1142, "Ventilasi Oval (L+R)", pHv, installed);
                Modshop_AppendComp(dest, len, first, "Kap & Lampu", 1144, "Ventilasi Square (L+R)", pHv, installed);
                Modshop_AppendComp(dest, len, first, "Kap & Lampu", 1013, "Lampu Bulat", pHv, installed);
                Modshop_AppendComp(dest, len, first, "Kap & Lampu", 1024, "Lampu Kotak", pHv, installed);
            }
        }
    }

    strcat(dest, "]", len);
}

// =========================================================================
// 3. Kamera Orbit 3D Anti-Tembok Garasi & Pembukaan / Penutupan Sesi Modshop
// =========================================================================
static stock Float:Modshop_ClampCamera(Float:value, Float:low, Float:high)
{
    if (value < low) return low;
    if (value > high) return high;
    return value;
}

stock Modshop_UpdateCamera(playerid)
{
    if (!gModshopSess[playerid][msActive]) return;
    new vid = gModshopSess[playerid][msVid];
    if (vid <= 0 || vid >= MAX_VEHICLES || !IsValidVehicle(vid)) return;

    new Float:vx, Float:vy, Float:vz, Float:va;
    GetVehiclePos(vid, vx, vy, vz);
    GetVehicleZAngle(vid, va);

    new Float:lookZ = vz + 0.42 + gModshopSess[playerid][msPanZ];
    new Float:baseX = vx, Float:baseY = vy;
    vx += gModshopSess[playerid][msPanX];
    vy += gModshopSess[playerid][msPanY];
    new Float:ang = va + gModshopSess[playerid][msCamYaw];
    new Float:dist = gModshopSess[playerid][msCamDist];

    new Float:pitchRad = gModshopSess[playerid][msCamPitch] * 0.01745329;
    new Float:horiz = dist * floatcos(pitchRad);
    new Float:dx = horiz * floatsin(-ang, degrees);
    new Float:dy = horiz * floatcos(-ang, degrees);
    new Float:dz = dist * floatsin(pitchRad);

    new Float:cx = vx + dx;
    new Float:cy = vy + dy;
    new Float:cz = lookZ + dz;

    // Spring-arm Ray-to-AABB Clamping khusus Ruang Garasi Modshop LS (Bay 1 & Bay 2 di mapping.pwn)
    // Menjaga sudut orbit persis sama namun menghentikan kamera 0.75m sebelum tembok/langit-langit!
    if (baseY >= -1253.8 && baseY <= -1239.6 && baseX >= 1088.2 && baseX <= 1109.6 && vz >= 14.0 && vz <= 21.0)
    {
        new Float:minX, Float:maxX;
        new Float:minY = -1252.65, Float:maxY = -1240.80;
        new Float:minZ = 15.16, Float:maxZ = 19.25;
        if (baseX >= 1099.10)
        {
            // Bay 1 (kanan, dinding tengah X=1099.10, dinding kanan X=1109.44)
            minX = 1099.85;
            maxX = 1108.65;
        }
        else
        {
            // Bay 2 (kiri, dinding kiri X=1088.43, dinding tengah X=1099.10)
            minX = 1089.20;
            maxX = 1098.35;
        }

        vx = Modshop_ClampCamera(vx, minX + 0.05, maxX - 0.05);
        vy = Modshop_ClampCamera(vy, minY + 0.05, maxY - 0.05);
        lookZ = Modshop_ClampCamera(lookZ, minZ + 0.05, maxZ - 0.05);
        cx = vx + dx; cy = vy + dy; cz = lookZ + dz;
        new Float:t = 1.0, Float:cand;
        if (dx < -0.001 && cx < minX) { cand = (minX - vx) / dx; if (cand < t) t = cand; }
        if (dx >  0.001 && cx > maxX) { cand = (maxX - vx) / dx; if (cand < t) t = cand; }
        if (dy < -0.001 && cy < minY) { cand = (minY - vy) / dy; if (cand < t) t = cand; }
        if (dy >  0.001 && cy > maxY) { cand = (maxY - vy) / dy; if (cand < t) t = cand; }
        if (dz >  0.001 && cz > maxZ) { cand = (maxZ - lookZ) / dz; if (cand < t) t = cand; }
        // Keep horizontal distance near the floor instead of collapsing the orbit.

        if (t < 0.0) t = 0.0;
        if (t > 1.0) t = 1.0;
        cx = vx + dx * t;
        cy = vy + dy * t;
        cz = lookZ + dz * t;
        if (cz < minZ) cz = minZ;
        if (cz > maxZ) cz = maxZ;
    }
    else if (cz < vz - 0.22)
    {
        cz = vz - 0.22;
    }

    SetPlayerCameraPos(playerid, cx, cy, cz);
    SetPlayerCameraLookAt(playerid, vx, vy, lookZ);
}

stock Modshop_RevertPreviewVisuals(vid)
{
    if (vid <= 0 || vid >= MAX_VEHICLES || !gVehRuntime[vid][vrActive] || !IsValidVehicle(vid)) return;

    // Bersihkan komponen sementara yang bukan milik mod tersimpan
    for (new slot = 0; slot < 14; slot++)
    {
        new curComp = GetVehicleComponentInSlot(vid, CARMODTYPE:slot);
        if (curComp > 0)
        {
            new bool:keep = false;
            for (new m = 0; m < VEH_MOD_SLOTS; m++)
            {
                if (gVehRuntime[vid][vrMods][m] == curComp)
                {
                    keep = true;
                    break;
                }
            }
            if (!keep) RemoveVehicleComponent(vid, curComp);
        }
    }
    for (new m = 0; m < VEH_MOD_SLOTS; m++)
    {
        if (gVehRuntime[vid][vrMods][m] >= 1000 && gVehRuntime[vid][vrMods][m] <= 1193)
        {
            AddVehicleComponent(vid, gVehRuntime[vid][vrMods][m]);
        }
    }
    ChangeVehicleColours(vid, gVehRuntime[vid][vrColor1], gVehRuntime[vid][vrColor2]);
    if (VehMod_SupportsPaintjob(gVehRuntime[vid][vrModel]))
    {
        ChangeVehiclePaintjob(vid, gVehRuntime[vid][vrPaintjob]);
    }
    VehMod_ApplyNeonVisual(vid, gVehRuntime[vid][vrNeonColor]);
}

stock bool:Modshop_OpenForVehicle(playerid, vid)
{
    if (!gPlayer[playerid][pLoggedIn] || !gPlayer[playerid][pCefReady] || gPlayer[playerid][pKnockedDown])
    {
        Hud_Notify(playerid, "error", "Modshop", "Tidak dapat membuka Modshop saat ini.", 3500);
        return false;
    }
    if (vid <= 0 || vid >= MAX_VEHICLES || !gVehRuntime[vid][vrActive] || !IsValidVehicle(vid))
    {
        Hud_Notify(playerid, "warning", "Modshop", "Kendaraan target tidak valid.", 3500);
        return false;
    }
    if (gVehRuntime[vid][vrType] != VEH_TYPE_OWNED || gVehRuntime[vid][vrDbId] <= 0)
    {
        Hud_Notify(playerid, "warning", "Modshop", "Hanya kendaraan pribadi yang dapat dimodifikasi secara permanen.", 4000);
        return false;
    }
    if (!VehMod_IsVehicleInModshopZone(vid, 9.5) && !VehMod_IsPlayerInModshopZone(playerid, 9.5))
    {
        Hud_Notify(playerid, "warning", "Modshop", "Bawa kendaraan ke area Bengkel Kota atau Modshop Garage LS terlebih dahulu.", 4500);
        return false;
    }

    new bool:isMech = (gPlayer[playerid][pFactionId] == FACTION_BENGKEL && gFactionPlayer[playerid][fpDuty]);
    new bool:isOwner = (gVehRuntime[vid][vrOwnerCharId] == gPlayer[playerid][pCharId]);
    if (!isMech && !isOwner)
    {
        Hud_Notify(playerid, "error", "Modshop", "Hanya pemilik kendaraan atau Mekanik Bengkel on-duty yang dapat memodifikasi unit ini.", 4200);
        return false;
    }

    // Pastikan kendaraan tidak sedang dibuka di Modshop oleh pemain lain
    for (new idx = 0; idx < gConnectedCount; idx++)
    {
        new other = gConnectedPlayers[idx];
        if (other != playerid && IsPlayerConnected(other) && gModshopSess[other][msActive] && gModshopSess[other][msVid] == vid)
        {
            Hud_Notify(playerid, "warning", "Modshop", "Kendaraan ini sedang dimodifikasi oleh mekanik/pemain lain.", 3800);
            return false;
        }
    }

    new ownerPid = gVehRuntime[vid][vrOwnerPid];
    new ownerSlot = (ownerPid >= 0 && ownerPid < MAX_PLAYERS && IsPlayerConnected(ownerPid))
        ? Veh_FindOwnedSlotByDbId(ownerPid, gVehRuntime[vid][vrDbId])
        : -1;

    Lifestyle_CloseCompetingModals(playerid, BROWSER_ID_MODSHOP);

    gModshopSess[playerid][msActive] = true;
    gModshopSess[playerid][msSessionSeq]++;
    gModshopSess[playerid][msVid] = vid;
    gModshopSess[playerid][msVehDbId] = gVehRuntime[vid][vrDbId];
    gModshopSess[playerid][msOwnerPid] = ownerPid;
    gModshopSess[playerid][msOwnerSlot] = ownerSlot;
    gModshopSess[playerid][msIsMech] = isMech;
    gModshopSess[playerid][msTxBusy] = false;
    gModshopSess[playerid][msPanX] = gModshopSess[playerid][msPanY] = gModshopSess[playerid][msPanZ] = 0.0;
    gModshopSess[playerid][msCamYaw] = -42.0;
    gModshopSess[playerid][msCamPitch] = 17.0;
    gModshopSess[playerid][msCamDist] = 4.3;
    gModshopSess[playerid][msLastCreatedObjId] = 0;

    TogglePlayerControllable(playerid, false);
    Modshop_BeginLiveEditObjects(playerid, vid);
    Modshop_UpdateCamera(playerid);

    if (gPlayer[playerid][pModshopOpen])
    {
        Modshop_SendState(playerid);
        return true;
    }
    return (CefBridge_OpenModshop(playerid) != 0);
}

public Modshop_OnSessionClosed(playerid)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS) return 0;
    if (gModshopSess[playerid][msActive])
    {
        new vid = gModshopSess[playerid][msVid];
        gModshopSess[playerid][msActive] = false;
        Modshop_EndLiveEditObjects(playerid, vid);
        if (vid > 0 && vid < MAX_VEHICLES && IsValidVehicle(vid))
        {
            Modshop_RevertPreviewVisuals(vid);
        }
        if (IsPlayerConnected(playerid) && !gPlayer[playerid][pKnockedDown])
        {
            TogglePlayerControllable(playerid, !gAdminState[playerid][asFrozen]);
            SetCameraBehindPlayer(playerid);
        }
        VehMod_ResetPlayerSession(playerid);
    }
    return 1;
}

public Modshop_OnEconDbErrorRecovery()
{
    for (new i = 0; i < MAX_PLAYERS; i++)
    {
        if (gModshopSess[i][msTxBusy])
        {
            gModshopSess[i][msTxBusy] = false;
            if (IsPlayerConnected(i))
            {
                Modshop_SendFeedback(i, false, "Transaksi Modshop dibatalkan karena pemulihan koneksi database.");
            }
        }
    }
    return 1;
}

// =========================================================================
// 4. CEF State & Feedback (`BROWSER_ID_MODSHOP = 1025`)
// =========================================================================
stock Modshop_SendFeedback(playerid, bool:ok, const message[])
{
    if (playerid < 0 || playerid >= MAX_PLAYERS || !IsPlayerConnected(playerid)) return;
    if (gPlayer[playerid][pModshopOpen])
    {
        CEF_EmitEvent(playerid, BROWSER_ID_MODSHOP, "modshop:feedback", CEF_BOOL(ok), CEF_STR(message));
    }
    Hud_Notify(playerid, ok ? "success" : "error", "Modshop Kendaraan", message, 4000);
}

static stock Modshop_SendObjectsPayload(playerid, vid, selectObjId = 0)
{
    if (!IsPlayerConnected(playerid) || !gPlayer[playerid][pModshopOpen]) return;
    static objsJson[1900];
    objsJson[0] = '\0';
    strcat(objsJson, "[", sizeof(objsJson));
    new bool:firstObj = true;
    for (new i = 0; i < VEH_MAX_OBJECTS_PER_VEH; i++)
    {
        if (!gVehAttachObj[vid][i][voUsed]) continue;
        new escTxt[96], escFont[48], entry[340];
        Admin_JsonEscape(gVehAttachObj[vid][i][voText], escTxt, sizeof(escTxt));
        Admin_JsonEscape(gVehAttachObj[vid][i][voFont], escFont, sizeof(escFont));
        format(entry, sizeof(entry),
            "%s{\"id\":%d,\"model\":%d,\"type\":%d,\"visible\":%s,\"color\":%d,\"x\":%.2f,\"y\":%.2f,\"z\":%.2f,\"rx\":%.0f,\"ry\":%.0f,\"rz\":%.0f,\"text\":\"%s\",\"font\":\"%s\",\"fontSize\":%d,\"bold\":%s}",
            firstObj ? "" : ",",
            gVehAttachObj[vid][i][voDbId],
            gVehAttachObj[vid][i][voModelId],
            gVehAttachObj[vid][i][voType],
            gVehAttachObj[vid][i][voVisible] ? "true" : "false",
            gVehAttachObj[vid][i][voColorArgb],
            gVehAttachObj[vid][i][voOffX], gVehAttachObj[vid][i][voOffY], gVehAttachObj[vid][i][voOffZ],
            gVehAttachObj[vid][i][voRotX], gVehAttachObj[vid][i][voRotY], gVehAttachObj[vid][i][voRotZ],
            escTxt, escFont, gVehAttachObj[vid][i][voFontSize],
            gVehAttachObj[vid][i][voBold] ? "true" : "false");
        if (strlen(objsJson) + strlen(entry) + 8 >= sizeof(objsJson)) break;
        strcat(objsJson, entry, sizeof(objsJson));
        firstObj = false;
    }
    strcat(objsJson, "]", sizeof(objsJson));
    CEF_EmitEvent(playerid, BROWSER_ID_MODSHOP, "modshop:objects", CEF_STR(objsJson));
    if (selectObjId > 0)
    {
        CEF_EmitEvent(playerid, BROWSER_ID_MODSHOP, "modshop:select_obj", CEF_INT(selectObjId));
    }
}

stock Modshop_SendState(playerid)
{
    if (!IsPlayerConnected(playerid) || !gPlayer[playerid][pModshopOpen] || !gModshopSess[playerid][msActive]) return;
    new vid = gModshopSess[playerid][msVid];
    if (vid <= 0 || vid >= MAX_VEHICLES || !gVehRuntime[vid][vrActive] || !IsValidVehicle(vid))
    {
        CefBridge_CloseModshop(playerid);
        return;
    }

    new model = gVehRuntime[vid][vrModel];
    new vName[49], escName[72], escPlate[32];
    Veh_GetModelName(model, vName, sizeof(vName));
    Admin_JsonEscape(vName, escName, sizeof(escName));
    Admin_JsonEscape(gVehRuntime[vid][vrPlate], escPlate, sizeof(escPlate));
    new bool:isMech = gModshopSess[playerid][msIsMech];

    static compsJson[2800];
    Modshop_BuildCompatComponentsJson(model, gVehRuntime[vid][vrMods], isMech, compsJson, sizeof(compsJson));

    // Kirim header state dulu, lalu daftar komponen + objek (hindari batas 4096 byte omp-cef!)
    static headJson[1400];
    format(headJson, sizeof(headJson),
        "{\"vehDbId\":%d,\"model\":%d,\"name\":\"%s\",\"plate\":\"%s\",\"cash\":%d,\"bank\":%d,\"isMech\":%s,\"discountPct\":%d," \
        "\"color1\":%d,\"color2\":%d,\"paintjob\":%d,\"supportsPaintjob\":%s,\"neonColor\":%d,\"supportsNeon\":%s," \
        "\"engineUpgrade\":%d,\"bodyUpgrade\":%d,\"maxObjects\":%d," \
        "\"prices\":{\"color\":%d,\"paintjob\":%d,\"neon\":%d,\"engine\":%d,\"body\":%d,\"sticker\":%d}}",
        gVehRuntime[vid][vrDbId], model, escName, escPlate,
        gPlayer[playerid][pCash], gPlayer[playerid][pBank],
        isMech ? "true" : "false", isMech ? MODSHOP_MECH_DISCOUNT_PCT : 0,
        gVehRuntime[vid][vrColor1], gVehRuntime[vid][vrColor2],
        gVehRuntime[vid][vrPaintjob], VehMod_SupportsPaintjob(model) ? "true" : "false",
        gVehRuntime[vid][vrNeonColor], VehMod_IsFourWheelModdable(model) ? "true" : "false",
        gVehRuntime[vid][vrEngineUpgrade], gVehRuntime[vid][vrBodyUpgrade], VEH_MAX_OBJECTS_PER_VEH,
        Modshop_ApplyPrice(MODSHOP_PRICE_COLOR, isMech),
        Modshop_ApplyPrice(MODSHOP_PRICE_PAINTJOB, isMech),
        Modshop_ApplyPrice(MODSHOP_PRICE_NEON, isMech),
        Modshop_ApplyPrice(MODSHOP_PRICE_ENGINE_UPG, isMech),
        Modshop_ApplyPrice(MODSHOP_PRICE_BODY_UPG, isMech),
        Modshop_ApplyPrice(MODSHOP_PRICE_STICKER, isMech));

    new selId = gModshopSess[playerid][msLastCreatedObjId];
    gModshopSess[playerid][msLastCreatedObjId] = 0;

    CEF_EmitEvent(playerid, BROWSER_ID_MODSHOP, "modshop:state", CEF_STR(headJson));
    CEF_EmitEvent(playerid, BROWSER_ID_MODSHOP, "modshop:components", CEF_STR(compsJson));
    Modshop_SendObjectsPayload(playerid, vid, selId);
}

public OnCefModshopUiReady(playerid, browserid)
{
    if (browserid != BROWSER_ID_MODSHOP || !gPlayer[playerid][pLoggedIn] || !gPlayer[playerid][pModshopOpen]) return 1;
    Modshop_SendState(playerid);
    return 1;
}

public OnCefModshopClose(playerid, browserid)
{
    if (browserid != BROWSER_ID_MODSHOP) return 1;
    CefBridge_CloseModshop(playerid);
    return 1;
}

public OnCefModshopCamera(playerid, browserid, const dir[])
{
    if (browserid != BROWSER_ID_MODSHOP || !gModshopSess[playerid][msActive]) return 1;
    new bool:pan = strfind(dir, "pan|") == 0;
    if (!pan && strfind(dir, "drag|") != 0 && strfind(dir, "zoom_") != 0)
        gModshopSess[playerid][msPanX] = gModshopSess[playerid][msPanY] = gModshopSess[playerid][msPanZ] = 0.0;
    if (pan || strfind(dir, "drag|") == 0)
    {
        new dx, dy, zoom;
        if (strlen(dir) > 36 || sscanf(dir[pan ? 4 : 5], "p<|>ddd", dx, dy, zoom)) return 1;
        if (pan)
        {
            new Float:a, Float:scale = gModshopSess[playerid][msCamDist] * 0.0018;
            GetVehicleZAngle(gModshopSess[playerid][msVid], a);
            a += gModshopSess[playerid][msCamYaw];
            new Float:u = float(clamp(dx,-800,800)) * scale;
            new Float:v = float(clamp(dy,-800,800)) * scale;
            new Float:p = gModshopSess[playerid][msCamPitch];
            gModshopSess[playerid][msPanX] = Modshop_ClampCamera(gModshopSess[playerid][msPanX] + u*floatcos(a,degrees) + v*floatsin(p,degrees)*floatsin(a,degrees), -5.0, 5.0);
            gModshopSess[playerid][msPanY] = Modshop_ClampCamera(gModshopSess[playerid][msPanY] + u*floatsin(a,degrees) - v*floatsin(p,degrees)*floatcos(a,degrees), -5.0, 5.0);
            gModshopSess[playerid][msPanZ] = Modshop_ClampCamera(gModshopSess[playerid][msPanZ] + v*floatcos(p,degrees), -0.62, 4.0);
            dx = 0; dy = 0;
        }
        gModshopSess[playerid][msCamYaw] += float(clamp(dx, -300, 300)) * 0.3;
        if (gModshopSess[playerid][msCamYaw] > 360.0) gModshopSess[playerid][msCamYaw] -= 360.0;
        if (gModshopSess[playerid][msCamYaw] < -360.0) gModshopSess[playerid][msCamYaw] += 360.0;
        gModshopSess[playerid][msCamPitch] = Modshop_ClampCamera(gModshopSess[playerid][msCamPitch] + float(clamp(dy, -200, 200)) * 0.25, -85.0, 89.0);
        gModshopSess[playerid][msCamDist] = Modshop_ClampCamera(gModshopSess[playerid][msCamDist] + float(clamp(zoom, -4, 4)) * gModshopSess[playerid][msCamDist] * 0.12, 0.18, 16.0);
    }
    else if (!strcmp(dir, "left", true)) gModshopSess[playerid][msCamYaw] -= 30.0;
    else if (!strcmp(dir, "right", true)) gModshopSess[playerid][msCamYaw] += 30.0;
    else if (!strcmp(dir, "front", true))
    {
        gModshopSess[playerid][msCamYaw] = 0.0;
        gModshopSess[playerid][msCamPitch] = 15.0;
        if (gModshopSess[playerid][msCamDist] > 4.3) gModshopSess[playerid][msCamDist] = 4.3;
    }
    else if (!strcmp(dir, "side", true))
    {
        gModshopSess[playerid][msCamYaw] = -90.0;
        gModshopSess[playerid][msCamPitch] = 15.0;
        if (gModshopSess[playerid][msCamDist] > 4.0) gModshopSess[playerid][msCamDist] = 4.0;
    }
    else if (!strcmp(dir, "rear", true))
    {
        gModshopSess[playerid][msCamYaw] = 180.0;
        gModshopSess[playerid][msCamPitch] = 17.0;
        if (gModshopSess[playerid][msCamDist] > 4.2) gModshopSess[playerid][msCamDist] = 4.2;
    }
    else if (!strcmp(dir, "top", true))
    {
        gModshopSess[playerid][msCamPitch] = 48.0;
        if (gModshopSess[playerid][msCamDist] > 4.5) gModshopSess[playerid][msCamDist] = 4.5;
    }
    else if (!strcmp(dir, "zoom_in", true))
    {
        gModshopSess[playerid][msCamDist] -= 0.5;
        if (gModshopSess[playerid][msCamDist] < 0.18) gModshopSess[playerid][msCamDist] = 0.18;
    }
    else if (!strcmp(dir, "zoom_out", true))
    {
        gModshopSess[playerid][msCamDist] += 0.5;
        if (gModshopSess[playerid][msCamDist] > 16.0) gModshopSess[playerid][msCamDist] = 16.0;
    }
    Modshop_UpdateCamera(playerid);
    return 1;
}

public OnCefModshopPreview(playerid, browserid, const kind[], param1, param2)
{
    if (browserid != BROWSER_ID_MODSHOP || !gModshopSess[playerid][msActive]) return 1;
    new vid = gModshopSess[playerid][msVid];
    if (vid <= 0 || vid >= MAX_VEHICLES || !IsValidVehicle(vid)) return 1;

    if (!strcmp(kind, "revert", true))
    {
        Modshop_RevertPreviewVisuals(vid);
        return 1;
    }
    if (!strcmp(kind, "comp", true))
    {
        if (VehMod_GetCompatibleCompPrice(gVehRuntime[vid][vrModel], param1, false) > 0)
        {
            AddVehicleComponent(vid, param1);
            new pairId = VehMod_GetPairComponent(param1);
            if (pairId > 0) AddVehicleComponent(vid, pairId);
        }
        return 1;
    }
    if (!strcmp(kind, "color", true))
    {
        if (param1 >= 0 && param1 <= 255 && param2 >= 0 && param2 <= 255)
        {
            ChangeVehicleColours(vid, param1, param2);
        }
        return 1;
    }
    if (!strcmp(kind, "paintjob", true))
    {
        if (VehMod_SupportsPaintjob(gVehRuntime[vid][vrModel]) && param1 >= 0 && param1 <= 3)
        {
            ChangeVehiclePaintjob(vid, param1);
        }
        return 1;
    }
    if (!strcmp(kind, "neon", true))
    {
        if (param1 >= 0 && param1 <= 6)
        {
            VehMod_ApplyNeonVisual(vid, param1);
        }
        return 1;
    }
    return 1;
}

public OnCefModshopBuy(playerid, browserid, const kind[], param1, param2, const walletStr[])
{
    if (browserid != BROWSER_ID_MODSHOP || !gPlayer[playerid][pLoggedIn] || !gModshopSess[playerid][msActive]) return 1;
    if (gModshopSess[playerid][msTxBusy])
    {
        Modshop_SendFeedback(playerid, false, "Transaksi Modshop sebelumnya sedang diproses.");
        return 1;
    }

    new vid = gModshopSess[playerid][msVid];
    if (vid <= 0 || vid >= MAX_VEHICLES || !gVehRuntime[vid][vrActive] || !IsValidVehicle(vid))
    {
        CefBridge_CloseModshop(playerid);
        return 1;
    }

    new model = gVehRuntime[vid][vrModel];
    new bool:isMech = gModshopSess[playerid][msIsMech];
    new E_ECON_WALLET:wallet = (!strcmp(walletStr, "bank", true)) ? ECON_WALLET_BANK : ECON_WALLET_CASH;
    new price = 0;
    new reason[96];

    if (!strcmp(kind, "comp", true))
    {
        price = VehMod_GetCompatibleCompPrice(model, param1, isMech);
        if (price <= 0)
        {
            Modshop_SendFeedback(playerid, false, "Komponen modifikasi tidak kompatibel dengan model kendaraan ini.");
            return 1;
        }
        new slot = VehMod_GetSlotForComponent(param1);
        if (slot >= 0 && gVehRuntime[vid][vrMods][slot] == param1)
        {
            Modshop_SendFeedback(playerid, false, "Komponen tersebut sudah terpasang pada kendaraan ini.");
            return 1;
        }
        format(reason, sizeof(reason), "Modshop Komponen #%d", param1);
    }
    else if (!strcmp(kind, "comp_remove", true))
    {
        if (param1 < 0 || param1 >= VEH_MOD_SLOTS || gVehRuntime[vid][vrMods][param1] <= 0)
        {
            Modshop_SendFeedback(playerid, false, "Slot komponen tersebut sudah kosong.");
            return 1;
        }
        // Lepas komponen gratis dan langsung simpan
        new oldComp = gVehRuntime[vid][vrMods][param1];
        RemoveVehicleComponent(vid, oldComp);
        gVehRuntime[vid][vrMods][param1] = 0;
        new pairId = VehMod_GetPairComponent(oldComp);
        if (pairId > 0)
        {
            RemoveVehicleComponent(vid, pairId);
            new pSlot = VehMod_GetSlotForComponent(pairId);
            if (pSlot >= 0) gVehRuntime[vid][vrMods][pSlot] = 0;
        }
        Modshop_SyncModsToDbAndCache(playerid, vid);
        Modshop_SendFeedback(playerid, true, "Komponen modifikasi berhasil dilepas.");
        Modshop_SendState(playerid);
        return 1;
    }
    else if (!strcmp(kind, "color", true))
    {
        if (param1 < 0 || param1 > 255 || param2 < 0 || param2 > 255)
        {
            Modshop_SendFeedback(playerid, false, "ID warna kendaraan harus antara 0 sampai 255.");
            return 1;
        }
        price = Modshop_ApplyPrice(MODSHOP_PRICE_COLOR, isMech);
        format(reason, sizeof(reason), "Modshop Cat Warna (%d/%d)", param1, param2);
    }
    else if (!strcmp(kind, "paintjob", true))
    {
        if (!VehMod_SupportsPaintjob(model))
        {
            Modshop_SendFeedback(playerid, false, "Model kendaraan ini tidak mendukung Paintjob.");
            return 1;
        }
        if (param1 < 0 || param1 > 3)
        {
            Modshop_SendFeedback(playerid, false, "Pilihan Paintjob tidak valid.");
            return 1;
        }
        price = (param1 == 3) ? Modshop_ApplyPrice(300, isMech) : Modshop_ApplyPrice(MODSHOP_PRICE_PAINTJOB, isMech);
        format(reason, sizeof(reason), "Modshop Paintjob #%d", param1);
    }
    else if (!strcmp(kind, "neon", true))
    {
        if (!VehMod_IsFourWheelModdable(model))
        {
            Modshop_SendFeedback(playerid, false, "Neon bawah hanya tersedia untuk kendaraan roda empat.");
            return 1;
        }
        if (param1 < 0 || param1 > 6)
        {
            Modshop_SendFeedback(playerid, false, "Pilihan warna neon tidak valid.");
            return 1;
        }
        if (param1 == 0)
        {
            gVehRuntime[vid][vrNeonColor] = 0;
            VehMod_ApplyNeonVisual(vid, 0);
            Modshop_SyncModsToDbAndCache(playerid, vid);
            Modshop_SendFeedback(playerid, true, "Lampu neon bawah berhasil dilepas.");
            Modshop_SendState(playerid);
            return 1;
        }
        price = Modshop_ApplyPrice(MODSHOP_PRICE_NEON, isMech);
        format(reason, sizeof(reason), "Modshop Neon Warna #%d", param1);
    }
    else if (!strcmp(kind, "engine_upg", true))
    {
        if (gVehRuntime[vid][vrEngineUpgrade] > 0)
        {
            Modshop_SendFeedback(playerid, false, "Upgrade Mesin sudah terpasang pada kendaraan ini.");
            return 1;
        }
        price = Modshop_ApplyPrice(MODSHOP_PRICE_ENGINE_UPG, isMech);
        format(reason, sizeof(reason), "Modshop Upgrade Mesin (HP 1500)");
    }
    else if (!strcmp(kind, "body_upg", true))
    {
        if (gVehRuntime[vid][vrBodyUpgrade] > 0)
        {
            Modshop_SendFeedback(playerid, false, "Upgrade Perkuatan Bodi sudah terpasang pada kendaraan ini.");
            return 1;
        }
        price = Modshop_ApplyPrice(MODSHOP_PRICE_BODY_UPG, isMech);
        format(reason, sizeof(reason), "Modshop Upgrade Bodi Armor");
    }
    else
    {
        Modshop_SendFeedback(playerid, false, "Jenis modifikasi tidak dikenali.");
        return 1;
    }

    new avail = (wallet == ECON_WALLET_BANK) ? gPlayer[playerid][pBank] : gPlayer[playerid][pCash];
    if (avail < price)
    {
        new msg[128];
        format(msg, sizeof(msg), "Saldo %s tidak cukup (butuh $%d).", (wallet == ECON_WALLET_BANK) ? "Rekening Bank" : "Uang Tunai", price);
        Modshop_SendFeedback(playerid, false, msg);
        return 1;
    }

    format(gModshopSess[playerid][msPendKind], 24, "%s", kind);
    gModshopSess[playerid][msPendParam1] = param1;
    gModshopSess[playerid][msPendParam2] = param2;
    gModshopSess[playerid][msPendPrice] = price;
    gModshopSess[playerid][msTxBusy] = true;

    if (!Econ_Charge(playerid, wallet, price, "modshop_buy", "Modshop Kota", reason, "OnModshopChargeDone", gModshopSess[playerid][msSessionSeq]))
    {
        gModshopSess[playerid][msTxBusy] = false;
        Modshop_SendFeedback(playerid, false, "Gagal memulai transaksi pembayaran Modshop. Coba sesaat lagi.");
    }
    return 1;
}

public OnCefModshopObjAction(playerid, browserid, const action[], objId, const payload[])
{
    if (browserid != BROWSER_ID_MODSHOP || !gPlayer[playerid][pLoggedIn] || !gModshopSess[playerid][msActive]) return 1;
    new vid = gModshopSess[playerid][msVid];
    if (vid <= 0 || vid >= MAX_VEHICLES || !gVehRuntime[vid][vrActive] || !IsValidVehicle(vid)) return 1;

    if (!strcmp(action, "add_sticker", true) || !strcmp(action, "add_acc", true))
    {
        if (gModshopSess[playerid][msTxBusy])
        {
            Modshop_SendFeedback(playerid, false, "Transaksi Modshop sebelumnya sedang diproses.");
            return 1;
        }
        new count = 0;
        for (new i = 0; i < VEH_MAX_OBJECTS_PER_VEH; i++)
        {
            if (gVehAttachObj[vid][i][voUsed]) count++;
        }
        if (count >= VEH_MAX_OBJECTS_PER_VEH)
        {
            Modshop_SendFeedback(playerid, false, "Batas maksimal 6 aksesoris/stiker per kendaraan sudah tercapai.");
            return 1;
        }

        new bool:isMech = gModshopSess[playerid][msIsMech];
        new walletStr[16] = "cash";
        new colorArgb = 0xFFFFFFFF;
        new fontSize = 28;
        new fontRaw[33] = "Arial";
        new fontClean[33] = "Arial";
        new boldInt = 1;
        new txt[65] = "";
        new price = 0;
        new modelId = MODSHOP_STICKER_MODEL;
        new objType = 2;

        if (!strcmp(action, "add_sticker", true))
        {
            // Format: text|colorArgb|fontSize|wallet[|fontName|bold(0/1)]
            if (sscanf(payload, "p<|>s[65]ddS(cash)[16]S(Arial)[33]I(1)", txt, colorArgb, fontSize, walletStr, fontRaw, boldInt))
            {
                Modshop_SendFeedback(playerid, false, "Format stiker teks tidak valid.");
                return 1;
            }
            if (strlen(txt) < 1 || strlen(txt) > 32)
            {
                Modshop_SendFeedback(playerid, false, "Teks stiker wajib 1-32 karakter.");
                return 1;
            }
            if (fontSize < 14) fontSize = 14;
            if (fontSize > 64) fontSize = 64;
            Modshop_SanitizeFontName(fontRaw, fontClean, sizeof(fontClean));
            price = Modshop_ApplyPrice(MODSHOP_PRICE_STICKER, isMech);
            objType = 2;
            modelId = MODSHOP_STICKER_MODEL;
        }
        else
        {
            if (objId < 0 || objId >= MODSHOP_MAX_ACC_PRESETS)
            {
                Modshop_SendFeedback(playerid, false, "Preset aksesoris tidak ditemukan.");
                return 1;
            }
            sscanf(payload, "p<|>dS(cash)[16]", colorArgb, walletStr);
            modelId = gModshopAccPresets[objId][accModelId];
            objType = gModshopAccPresets[objId][accType];
            price = Modshop_ApplyPrice(gModshopAccPresets[objId][accPrice], isMech);
            format(txt, sizeof(txt), "%s", gModshopAccPresets[objId][accName]);
        }

        new E_ECON_WALLET:wallet = (!strcmp(walletStr, "bank", true)) ? ECON_WALLET_BANK : ECON_WALLET_CASH;
        new avail = (wallet == ECON_WALLET_BANK) ? gPlayer[playerid][pBank] : gPlayer[playerid][pCash];
        if (avail < price)
        {
            new msg[128];
            format(msg, sizeof(msg), "Saldo %s tidak cukup (butuh $%d).", (wallet == ECON_WALLET_BANK) ? "Rekening Bank" : "Uang Tunai", price);
            Modshop_SendFeedback(playerid, false, msg);
            return 1;
        }

        format(gModshopSess[playerid][msPendKind], 24, "%s", action);
        gModshopSess[playerid][msPendParam1] = objId;
        gModshopSess[playerid][msPendPrice] = price;
        gModshopSess[playerid][msPendColorArgb] = colorArgb;
        gModshopSess[playerid][msPendFontSize] = fontSize;
        gModshopSess[playerid][msPendObjType] = objType;
        gModshopSess[playerid][msPendModelId] = modelId;
        format(gModshopSess[playerid][msPendText], 65, "%s", txt);
        format(gModshopSess[playerid][msPendFont], 33, "%s", fontClean);
        gModshopSess[playerid][msPendBold] = (boldInt != 0);
        gModshopSess[playerid][msTxBusy] = true;

        new reason[96];
        format(reason, sizeof(reason), "Modshop %s", (objType == 2) ? "Stiker Teks" : "Aksesoris Kendaraan");
        if (!Econ_Charge(playerid, wallet, price, "modshop_obj", "Modshop Kota", reason, "OnModshopChargeDone", gModshopSess[playerid][msSessionSeq]))
        {
            gModshopSess[playerid][msTxBusy] = false;
            Modshop_SendFeedback(playerid, false, "Gagal memulai transaksi aksesoris Modshop.");
        }
        return 1;
    }

    // Cari slot objek berdasarkan DB ID untuk toggle / nudge / reset / save / edit_sticker / delete
    new slotIdx = -1;
    for (new i = 0; i < VEH_MAX_OBJECTS_PER_VEH; i++)
    {
        if (gVehAttachObj[vid][i][voUsed] && gVehAttachObj[vid][i][voDbId] == objId)
        {
            slotIdx = i;
            break;
        }
    }
    if (slotIdx == -1)
    {
        Modshop_SendFeedback(playerid, false, "Objek aksesoris tidak ditemukan pada kendaraan ini.");
        return 1;
    }

    if (!strcmp(action, "toggle", true))
    {
        gVehAttachObj[vid][slotIdx][voVisible] = !gVehAttachObj[vid][slotIdx][voVisible];
        Modshop_SyncLiveEditSlot(playerid, vid, slotIdx);
        if (Db_IsConnected())
        {
            new q[192];
            mysql_format(gDbHandle, q, sizeof(q),
                "UPDATE vehicle_objects SET visible=%d WHERE id=%d AND vehicle_id=%d",
                gVehAttachObj[vid][slotIdx][voVisible] ? 1 : 0, objId, gVehRuntime[vid][vrDbId]);
            mysql_tquery(gDbHandle, q);
        }
        Modshop_SendFeedback(playerid, true, gVehAttachObj[vid][slotIdx][voVisible] ? "Aksesoris ditampilkan." : "Aksesoris disembunyikan.");
        Modshop_SendObjectsPayload(playerid, vid, 0);
        return 1;
    }

    if (!strcmp(action, "nudge", true))
    {
        new axis[8], Float:delta = 0.0;
        if (sscanf(payload, "p<|>s[8]f", axis, delta))
        {
            Modshop_SendFeedback(playerid, false, "Parameter posisi aksesoris tidak valid.");
            return 1;
        }
        new Float:sx = 2.4, Float:sy = 5.0, Float:sz = 2.2;
        GetVehicleModelInfo(gVehRuntime[vid][vrModel], VEHICLE_MODEL_INFO_SIZE, sx, sy, sz);
        new Float:limX = sx * 0.90, Float:limY = sy * 0.72, Float:limZ = sz * 0.95;

        new Float:nx = gVehAttachObj[vid][slotIdx][voOffX];
        new Float:ny = gVehAttachObj[vid][slotIdx][voOffY];
        new Float:nz = gVehAttachObj[vid][slotIdx][voOffZ];
        new Float:rx = gVehAttachObj[vid][slotIdx][voRotX];
        new Float:ry = gVehAttachObj[vid][slotIdx][voRotY];
        new Float:rz = gVehAttachObj[vid][slotIdx][voRotZ];

        if (!strcmp(axis, "x", true)) nx += delta;
        else if (!strcmp(axis, "y", true)) ny += delta;
        else if (!strcmp(axis, "z", true)) nz += delta;
        else if (!strcmp(axis, "rx", true)) rx = Modshop_WrapAngle(rx + delta);
        else if (!strcmp(axis, "ry", true)) ry = Modshop_WrapAngle(ry + delta);
        else if (!strcmp(axis, "rz", true)) rz = Modshop_WrapAngle(rz + delta);
        else
        {
            Modshop_SendFeedback(playerid, false, "Sumbu transformasi tidak dikenali.");
            return 1;
        }

        if (floatabs(nx) > limX || floatabs(ny) > limY || floatabs(nz) > limZ)
        {
            Modshop_SendFeedback(playerid, false, "Posisi aksesoris terlalu jauh dari bodi kendaraan.");
            return 1;
        }

        gVehAttachObj[vid][slotIdx][voOffX] = nx;
        gVehAttachObj[vid][slotIdx][voOffY] = ny;
        gVehAttachObj[vid][slotIdx][voOffZ] = nz;
        gVehAttachObj[vid][slotIdx][voRotX] = rx;
        gVehAttachObj[vid][slotIdx][voRotY] = ry;
        gVehAttachObj[vid][slotIdx][voRotZ] = rz;
        Modshop_SyncLiveEditSlot(playerid, vid, slotIdx);

        if (Db_IsConnected())
        {
            new q[320];
            mysql_format(gDbHandle, q, sizeof(q),
                "UPDATE vehicle_objects SET offset_x=%f, offset_y=%f, offset_z=%f, rot_x=%f, rot_y=%f, rot_z=%f WHERE id=%d AND vehicle_id=%d",
                nx, ny, nz, rx, ry, rz, objId, gVehRuntime[vid][vrDbId]);
            mysql_tquery(gDbHandle, q);
        }
        Modshop_SendObjectsPayload(playerid, vid, 0);
        return 1;
    }

    if (!strcmp(action, "reset", true))
    {
        new Float:ox, Float:oy, Float:oz, Float:rx, Float:ry, Float:rz;
        Modshop_GetDefaultObjTransform(
            gVehRuntime[vid][vrModel],
            gVehAttachObj[vid][slotIdx][voType],
            gVehAttachObj[vid][slotIdx][voPresetIdx],
            ox, oy, oz, rx, ry, rz
        );
        gVehAttachObj[vid][slotIdx][voOffX] = ox;
        gVehAttachObj[vid][slotIdx][voOffY] = oy;
        gVehAttachObj[vid][slotIdx][voOffZ] = oz;
        gVehAttachObj[vid][slotIdx][voRotX] = rx;
        gVehAttachObj[vid][slotIdx][voRotY] = ry;
        gVehAttachObj[vid][slotIdx][voRotZ] = rz;
        Modshop_SyncLiveEditSlot(playerid, vid, slotIdx);

        if (Db_IsConnected())
        {
            new q[320];
            mysql_format(gDbHandle, q, sizeof(q),
                "UPDATE vehicle_objects SET offset_x=%f, offset_y=%f, offset_z=%f, rot_x=%f, rot_y=%f, rot_z=%f WHERE id=%d AND vehicle_id=%d",
                ox, oy, oz, rx, ry, rz, objId, gVehRuntime[vid][vrDbId]);
            mysql_tquery(gDbHandle, q);
        }
        Modshop_SendFeedback(playerid, true, "Posisi & rotasi aksesoris dikembalikan ke posisi awal.");
        Modshop_SendObjectsPayload(playerid, vid, 0);
        return 1;
    }

    if (!strcmp(action, "save", true))
    {
        Modshop_SyncLiveEditSlot(playerid, vid, slotIdx);
        if (Db_IsConnected())
        {
            new encFs = Modshop_EncodeFontSize(gVehAttachObj[vid][slotIdx][voFontSize], gVehAttachObj[vid][slotIdx][voBold]);
            new q[640];
            mysql_format(gDbHandle, q, sizeof(q),
                "UPDATE vehicle_objects SET visible=%d, color_argb=%d, offset_x=%f, offset_y=%f, offset_z=%f, rot_x=%f, rot_y=%f, rot_z=%f, text_label='%e', font_name='%e', font_size=%d WHERE id=%d AND vehicle_id=%d",
                gVehAttachObj[vid][slotIdx][voVisible] ? 1 : 0,
                gVehAttachObj[vid][slotIdx][voColorArgb],
                gVehAttachObj[vid][slotIdx][voOffX], gVehAttachObj[vid][slotIdx][voOffY], gVehAttachObj[vid][slotIdx][voOffZ],
                gVehAttachObj[vid][slotIdx][voRotX], gVehAttachObj[vid][slotIdx][voRotY], gVehAttachObj[vid][slotIdx][voRotZ],
                gVehAttachObj[vid][slotIdx][voText], gVehAttachObj[vid][slotIdx][voFont], encFs,
                objId, gVehRuntime[vid][vrDbId]);
            mysql_tquery(gDbHandle, q);
        }
        PlayerPlaySound(playerid, 1139, 0.0, 0.0, 0.0);
        Modshop_SendFeedback(playerid, true, "Posisi & gaya aksesoris berhasil disimpan permanen.");
        Modshop_SendObjectsPayload(playerid, vid, 0);
        return 1;
    }

    if (!strcmp(action, "edit_sticker", true))
    {
        if (gVehAttachObj[vid][slotIdx][voType] != 2)
        {
            Modshop_SendFeedback(playerid, false, "Hanya objek stiker teks yang dapat diubah gaya teksnya.");
            return 1;
        }
        new txt[65], colorArgb = 0xFFFFFFFF, fontRaw[33], fontSize = 28, boldInt = 1;
        if (sscanf(payload, "p<|>s[65]ds[33]dd", txt, colorArgb, fontRaw, fontSize, boldInt))
        {
            Modshop_SendFeedback(playerid, false, "Format perubahan stiker tidak valid.");
            return 1;
        }
        if (strlen(txt) < 1 || strlen(txt) > 32)
        {
            Modshop_SendFeedback(playerid, false, "Teks stiker wajib 1-32 karakter.");
            return 1;
        }
        if (fontSize < 14) fontSize = 14;
        if (fontSize > 64) fontSize = 64;
        new fontClean[33];
        Modshop_SanitizeFontName(fontRaw, fontClean, sizeof(fontClean));

        format(gVehAttachObj[vid][slotIdx][voText], 65, "%s", txt);
        gVehAttachObj[vid][slotIdx][voColorArgb] = colorArgb;
        format(gVehAttachObj[vid][slotIdx][voFont], 33, "%s", fontClean);
        gVehAttachObj[vid][slotIdx][voFontSize] = fontSize;
        gVehAttachObj[vid][slotIdx][voBold] = (boldInt != 0);
        Modshop_SyncLiveEditSlot(playerid, vid, slotIdx);

        if (Db_IsConnected())
        {
            new encFs = Modshop_EncodeFontSize(fontSize, gVehAttachObj[vid][slotIdx][voBold]);
            new q[512];
            mysql_format(gDbHandle, q, sizeof(q),
                "UPDATE vehicle_objects SET text_label='%e', color_argb=%d, font_name='%e', font_size=%d WHERE id=%d AND vehicle_id=%d",
                txt, colorArgb, fontClean, encFs, objId, gVehRuntime[vid][vrDbId]);
            mysql_tquery(gDbHandle, q);
        }
        Modshop_SendFeedback(playerid, true, "Teks & gaya stiker diperbarui langsung di kendaraan.");
        Modshop_SendObjectsPayload(playerid, vid, 0);
        return 1;
    }

    if (!strcmp(action, "delete", true))
    {
        if (gModshopSess[playerid][msEditPObj][slotIdx] != INVALID_OBJECT_ID)
        {
            DestroyPlayerObject(playerid, gModshopSess[playerid][msEditPObj][slotIdx]);
            gModshopSess[playerid][msEditPObj][slotIdx] = INVALID_OBJECT_ID;
        }
        if (gVehAttachObj[vid][slotIdx][voHandle] != STREAMER_TAG_OBJECT:INVALID_STREAMER_ID)
        {
            DestroyDynamicObject(gVehAttachObj[vid][slotIdx][voHandle]);
            gVehAttachObj[vid][slotIdx][voHandle] = STREAMER_TAG_OBJECT:INVALID_STREAMER_ID;
        }
        gVehAttachObj[vid][slotIdx][voUsed] = false;
        gVehAttachObj[vid][slotIdx][voDbId] = 0;
        gVehAttachObj[vid][slotIdx][voPresetIdx] = -1;

        if (Db_IsConnected())
        {
            new q[192];
            mysql_format(gDbHandle, q, sizeof(q),
                "DELETE FROM vehicle_objects WHERE id=%d AND vehicle_id=%d",
                objId, gVehRuntime[vid][vrDbId]);
            mysql_tquery(gDbHandle, q);
        }
        Modshop_SendFeedback(playerid, true, "Aksesoris/stiker berhasil dihapus dari kendaraan.");
        Modshop_SendObjectsPayload(playerid, vid, 0);
        return 1;
    }

    Modshop_SendFeedback(playerid, false, "Aksi aksesoris Modshop tidak dikenali.");
    return 1;
}

stock Modshop_SyncModsToDbAndCache(playerid, vid)
{
    #pragma unused playerid
    if (vid <= 0 || vid >= MAX_VEHICLES || !gVehRuntime[vid][vrActive]) return;
    new dbId = gVehRuntime[vid][vrDbId];
    new ownerPid = gVehRuntime[vid][vrOwnerPid];
    if (ownerPid >= 0 && ownerPid < MAX_PLAYERS && IsPlayerConnected(ownerPid))
    {
        new s = Veh_FindOwnedSlotByDbId(ownerPid, dbId);
        if (s != -1)
        {
            gPlayerOwnedVeh[ownerPid][s][ovColor1] = gVehRuntime[vid][vrColor1];
            gPlayerOwnedVeh[ownerPid][s][ovColor2] = gVehRuntime[vid][vrColor2];
            gPlayerOwnedVeh[ownerPid][s][ovPaintjob] = gVehRuntime[vid][vrPaintjob];
            gPlayerOwnedVeh[ownerPid][s][ovNeonColor] = gVehRuntime[vid][vrNeonColor];
            gPlayerOwnedVeh[ownerPid][s][ovEngineUpgrade] = gVehRuntime[vid][vrEngineUpgrade];
            gPlayerOwnedVeh[ownerPid][s][ovBodyUpgrade] = gVehRuntime[vid][vrBodyUpgrade];
            for (new m = 0; m < VEH_MOD_SLOTS; m++) gPlayerOwnedVeh[ownerPid][s][ovMods][m] = gVehRuntime[vid][vrMods][m];
        }
    }

    if (dbId > 0 && Db_IsConnected())
    {
        new modJson[192], q[512];
        Veh_FormatModJson(gVehRuntime[vid][vrMods], modJson, sizeof(modJson));
        mysql_format(gDbHandle, q, sizeof(q),
            "UPDATE vehicles SET color1=%d, color2=%d, mod_json='%e', paintjob=%d, neon_color=%d, engine_upgrade=%d, body_upgrade=%d WHERE id=%d AND sold_at IS NULL",
            gVehRuntime[vid][vrColor1], gVehRuntime[vid][vrColor2], modJson,
            gVehRuntime[vid][vrPaintjob], gVehRuntime[vid][vrNeonColor],
            gVehRuntime[vid][vrEngineUpgrade], gVehRuntime[vid][vrBodyUpgrade], dbId);
        mysql_tquery(gDbHandle, q);
    }
}

public OnModshopChargeDone(charId, playerid, bool:ok, seq)
{
    #pragma unused charId
    if (playerid == INVALID_PLAYER_ID || !IsPlayerConnected(playerid) || gModshopSess[playerid][msSessionSeq] != seq)
    {
        return 1;
    }
    gModshopSess[playerid][msTxBusy] = false;

    if (!ok)
    {
        Modshop_SendFeedback(playerid, false, "Pembayaran Modshop ditolak (saldo tidak mencukupi atau transaksi gagal).");
        return 1;
    }

    new vid = gModshopSess[playerid][msVid];
    if (vid <= 0 || vid >= MAX_VEHICLES || !gVehRuntime[vid][vrActive] || !IsValidVehicle(vid))
    {
        Modshop_SendFeedback(playerid, false, "Kendaraan tidak lagi tersedia.");
        return 1;
    }

    new kind[24];
    format(kind, sizeof(kind), "%s", gModshopSess[playerid][msPendKind]);
    new p1 = gModshopSess[playerid][msPendParam1];
    new p2 = gModshopSess[playerid][msPendParam2];
    new price = gModshopSess[playerid][msPendPrice];

    PlayerPlaySound(playerid, 1133, 0.0, 0.0, 0.0);

    if (!strcmp(kind, "comp", true))
    {
        new slot = VehMod_GetSlotForComponent(p1);
        if (slot >= 0)
        {
            AddVehicleComponent(vid, p1);
            gVehRuntime[vid][vrMods][slot] = p1;
            new pairId = VehMod_GetPairComponent(p1);
            if (pairId > 0)
            {
                AddVehicleComponent(vid, pairId);
                new pSlot = VehMod_GetSlotForComponent(pairId);
                if (pSlot >= 0) gVehRuntime[vid][vrMods][pSlot] = pairId;
            }
            Modshop_SyncModsToDbAndCache(playerid, vid);
            new msg[128];
            format(msg, sizeof(msg), "Komponen modifikasi berhasil dipasang (-$%d).", price);
            Modshop_SendFeedback(playerid, true, msg);
        }
    }
    else if (!strcmp(kind, "color", true))
    {
        gVehRuntime[vid][vrColor1] = p1;
        gVehRuntime[vid][vrColor2] = p2;
        ChangeVehicleColours(vid, p1, p2);
        Modshop_SyncModsToDbAndCache(playerid, vid);
        new msg[128];
        format(msg, sizeof(msg), "Warna cat kendaraan diperbarui (-$%d).", price);
        Modshop_SendFeedback(playerid, true, msg);
    }
    else if (!strcmp(kind, "paintjob", true))
    {
        gVehRuntime[vid][vrPaintjob] = p1;
        ChangeVehiclePaintjob(vid, p1);
        Modshop_SyncModsToDbAndCache(playerid, vid);
        new msg[128];
        format(msg, sizeof(msg), "Paintjob kendaraan diterapkan (-$%d).", price);
        Modshop_SendFeedback(playerid, true, msg);
    }
    else if (!strcmp(kind, "neon", true))
    {
        gVehRuntime[vid][vrNeonColor] = p1;
        VehMod_ApplyNeonVisual(vid, p1);
        Modshop_SyncModsToDbAndCache(playerid, vid);
        new msg[128];
        format(msg, sizeof(msg), "Lampu neon bawah berhasil dipasang (-$%d).", price);
        Modshop_SendFeedback(playerid, true, msg);
    }
    else if (!strcmp(kind, "engine_upg", true))
    {
        gVehRuntime[vid][vrEngineUpgrade] = 1;
        SetVehicleHealth(vid, VEH_ENGINE_UPG_MAX_HP);
        Modshop_SyncModsToDbAndCache(playerid, vid);
        Veh_SaveOwnedRuntime(vid, false);
        new msg[128];
        format(msg, sizeof(msg), "Upgrade Mesin terpasang! Ketahanan mesin kini 1500 HP (-$%d).", price);
        Modshop_SendFeedback(playerid, true, msg);
    }
    else if (!strcmp(kind, "body_upg", true))
    {
        gVehRuntime[vid][vrBodyUpgrade] = 1;
        gVehRuntime[vid][vrBodyArmorPool] = VEH_BODY_UPG_ARMOR_MAX;
        RepairVehicle(vid);
        SetVehicleHealth(vid, (gVehRuntime[vid][vrEngineUpgrade] > 0) ? VEH_ENGINE_UPG_MAX_HP : 1000.0);
        Modshop_SyncModsToDbAndCache(playerid, vid);
        new msg[128];
        format(msg, sizeof(msg), "Upgrade Bodi terpasang! Pelindung benturan aktif (-$%d).", price);
        Modshop_SendFeedback(playerid, true, msg);
    }
    else if (!strcmp(kind, "add_sticker", true) || !strcmp(kind, "add_acc", true))
    {
        new presetIdx = (!strcmp(kind, "add_acc", true) && p1 >= 0 && p1 < MODSHOP_MAX_ACC_PRESETS) ? p1 : -1;
        new Float:ox, Float:oy, Float:oz, Float:rx, Float:ry, Float:rz;
        Modshop_GetDefaultObjTransform(gVehRuntime[vid][vrModel], gModshopSess[playerid][msPendObjType], presetIdx, ox, oy, oz, rx, ry, rz);

        new encFs = Modshop_EncodeFontSize(gModshopSess[playerid][msPendFontSize], gModshopSess[playerid][msPendBold]);
        new q[640];
        mysql_format(gDbHandle, q, sizeof(q),
            "INSERT INTO vehicle_objects (vehicle_id, model_id, object_type, visible, color_argb, offset_x, offset_y, offset_z, rot_x, rot_y, rot_z, text_label, font_name, font_size) " \
            "VALUES (%d, %d, %d, 1, %d, %f, %f, %f, %f, %f, %f, '%e', '%e', %d)",
            gVehRuntime[vid][vrDbId], gModshopSess[playerid][msPendModelId],
            gModshopSess[playerid][msPendObjType], gModshopSess[playerid][msPendColorArgb],
            ox, oy, oz, rx, ry, rz, gModshopSess[playerid][msPendText], gModshopSess[playerid][msPendFont], encFs);
        mysql_tquery(gDbHandle, q, "OnVehObjInserted", "iiiiiiiiiiffffffss",
            playerid, seq, vid, gVehRuntime[vid][vrDbId],
            gModshopSess[playerid][msPendModelId], gModshopSess[playerid][msPendObjType],
            presetIdx, gModshopSess[playerid][msPendColorArgb],
            gModshopSess[playerid][msPendFontSize], _:gModshopSess[playerid][msPendBold],
            ox, oy, oz, rx, ry, rz,
            gModshopSess[playerid][msPendText], gModshopSess[playerid][msPendFont]);
        return 1;
    }

    Modshop_SendState(playerid);
    return 1;
}

public OnVehObjInserted(playerid, seq, vid, vehDbId, modelId, objType, presetIdx, colorArgb, fontSize, bool:isBold, Float:ox, Float:oy, Float:oz, Float:rx, Float:ry, Float:rz, const textLabel[], const fontName[])
{
    new insId = cache_insert_id();
    if (insId > 0 && vid > 0 && vid < MAX_VEHICLES && gVehRuntime[vid][vrActive] && gVehRuntime[vid][vrDbId] == vehDbId && IsValidVehicle(vid))
    {
        for (new i = 0; i < VEH_MAX_OBJECTS_PER_VEH; i++)
        {
            if (!gVehAttachObj[vid][i][voUsed])
            {
                gVehAttachObj[vid][i][voUsed] = true;
                gVehAttachObj[vid][i][voDbId] = insId;
                gVehAttachObj[vid][i][voModelId] = modelId;
                gVehAttachObj[vid][i][voType] = objType;
                gVehAttachObj[vid][i][voPresetIdx] = presetIdx;
                gVehAttachObj[vid][i][voVisible] = true;
                gVehAttachObj[vid][i][voColorArgb] = colorArgb;
                gVehAttachObj[vid][i][voOffX] = ox;
                gVehAttachObj[vid][i][voOffY] = oy;
                gVehAttachObj[vid][i][voOffZ] = oz;
                gVehAttachObj[vid][i][voRotX] = rx;
                gVehAttachObj[vid][i][voRotY] = ry;
                gVehAttachObj[vid][i][voRotZ] = rz;
                format(gVehAttachObj[vid][i][voText], 65, "%s", textLabel);
                format(gVehAttachObj[vid][i][voFont], 33, "%s", fontName);
                gVehAttachObj[vid][i][voFontSize] = fontSize;
                gVehAttachObj[vid][i][voBold] = isBold;
                if (IsPlayerConnected(playerid) && gModshopSess[playerid][msActive] && gModshopSess[playerid][msVid] == vid)
                {
                    Modshop_SyncLiveEditSlot(playerid, vid, i);
                }
                else
                {
                    VehMod_AttachObjectSlot(vid, i, true);
                }
                break;
            }
        }
    }
    if (IsPlayerConnected(playerid) && gModshopSess[playerid][msSessionSeq] == seq)
    {
        if (insId > 0)
        {
            gModshopSess[playerid][msLastCreatedObjId] = insId;
            // Arahkan kamera otomatis ke sisi pemasangan agar objek baru langsung terlihat jelas!
            if (objType == 2)
            {
                gModshopSess[playerid][msCamYaw] = -68.0;
                gModshopSess[playerid][msCamPitch] = 14.0;
                if (gModshopSess[playerid][msCamDist] > 4.0) gModshopSess[playerid][msCamDist] = 4.0;
                Modshop_UpdateCamera(playerid);
            }
            else if (presetIdx == 6 || presetIdx == 7)
            {
                gModshopSess[playerid][msCamYaw] = 162.0;
                gModshopSess[playerid][msCamPitch] = 16.0;
                if (gModshopSess[playerid][msCamDist] > 4.1) gModshopSess[playerid][msCamDist] = 4.1;
                Modshop_UpdateCamera(playerid);
            }
        }
        Modshop_SendFeedback(playerid, (insId > 0), (insId > 0) ? "Stiker/aksesoris terpasang! Atur posisi 6-axis di sub-tab Terpasang & Edit." : "Gagal menyimpan aksesoris ke database.");
        Modshop_SendState(playerid);
    }
    return 1;
}

// =========================================================================
// 5. Perintah /modif, /tow, /untow, & /gotomodshop
// =========================================================================
CMD:modif(playerid, const params[])
{
    #pragma unused params
    if (!gPlayer[playerid][pLoggedIn] || !gPlayer[playerid][pCefReady] || gPlayer[playerid][pKnockedDown]) return 1;
    new vid = GetPlayerVehicleID(playerid);
    if (vid <= 0 || vid >= MAX_VEHICLES || !IsValidVehicle(vid))
    {
        vid = Veh_FindNearestAny(playerid, 5.5);
    }
    if (vid == INVALID_VEHICLE_ID || vid <= 0)
    {
        Hud_Notify(playerid, "warning", "Modshop", "Berada di dekat atau di dalam kendaraan pribadi di area Bengkel / Modshop Garage.", 4200);
        return 1;
    }
    Modshop_OpenForVehicle(playerid, vid);
    return 1;
}
alias:modif("modshop", "buymod")

static stock bool:VehMod_IsTowVehicleModel(model)
{
    return (model == 525 || model == 485 || model == 583 || model == 574);
}

CMD:tow(playerid, const params[])
{
    #pragma unused params
    if (!gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pKnockedDown]) return 1;
    if (GetPlayerState(playerid) != PLAYER_STATE_DRIVER)
    {
        Hud_Notify(playerid, "warning", "Derek (/tow)", "Anda harus mengemudikan mobil derek (Towtruck).", 3800);
        return 1;
    }
    new towVid = GetPlayerVehicleID(playerid);
    new towModel = GetVehicleModel(towVid);
    if (!VehMod_IsTowVehicleModel(towModel))
    {
        Hud_Notify(playerid, "warning", "Derek (/tow)", "Hanya mobil derek (Towtruck / Utility) yang dapat menderek kendaraan.", 3800);
        return 1;
    }
    if (IsTrailerAttachedToVehicle(towVid))
    {
        Hud_Notify(playerid, "warning", "Derek (/tow)", "Mobil derek sudah menarik kendaraan lain. Gunakan /untow untuk melepas.", 3800);
        return 1;
    }

    new Float:tx, Float:ty, Float:tz;
    GetVehiclePos(towVid, tx, ty, tz);
    new vw = GetVehicleVirtualWorld(towVid);
    new bestVid = INVALID_VEHICLE_ID;
    new Float:bestDist = 8.6;

    for (new v = 1; v < MAX_VEHICLES; v++)
    {
        if (v == towVid || !IsValidVehicle(v) || GetVehicleModel(v) == 0) continue;
        if (GetVehicleVirtualWorld(v) != vw) continue;
        if (!VehMod_IsFourWheelModdable(GetVehicleModel(v))) continue;
        new Float:d = GetVehicleDistanceFromPoint(v, tx, ty, tz);
        if (d < bestDist)
        {
            bestDist = d;
            bestVid = v;
        }
    }
    if (bestVid == INVALID_VEHICLE_ID)
    {
        Hud_Notify(playerid, "warning", "Derek (/tow)", "Tidak ada kendaraan roda empat dalam jarak 8.5 meter di belakang mobil derek.", 4000);
        return 1;
    }

    // Tolak derek jika masih ada pengemudi di dalam kendaraan target
    for (new idx = 0; idx < gConnectedCount; idx++)
    {
        new p = gConnectedPlayers[idx];
        if (IsPlayerConnected(p) && GetPlayerVehicleID(p) == bestVid && GetPlayerState(p) == PLAYER_STATE_DRIVER)
        {
            Hud_Notify(playerid, "error", "Derek (/tow)", "Tidak dapat menderek kendaraan yang sedang dikemudikan orang lain.", 4000);
            return 1;
        }
    }

    AttachTrailerToVehicle(bestVid, towVid);
    new vName[49], msg[128];
    Veh_GetModelName(GetVehicleModel(bestVid), vName, sizeof(vName));
    format(msg, sizeof(msg), "Berhasil mengaitkan %s ke derek. Gunakan /untow untuk melepaskan.", vName);
    Hud_Notify(playerid, "success", "Derek Bengkel", msg, 4000);
    return 1;
}
alias:tow("derek")

CMD:untow(playerid, const params[])
{
    #pragma unused params
    if (!gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pKnockedDown]) return 1;
    if (GetPlayerState(playerid) != PLAYER_STATE_DRIVER)
    {
        Hud_Notify(playerid, "warning", "Lepas Derek", "Anda harus berada di kursi pengemudi mobil derek.", 3600);
        return 1;
    }
    new towVid = GetPlayerVehicleID(playerid);
    if (!IsTrailerAttachedToVehicle(towVid))
    {
        Hud_Notify(playerid, "info", "Lepas Derek", "Tidak ada kendaraan yang sedang diderek.", 3400);
        return 1;
    }
    DetachTrailerFromVehicle(towVid);
    Hud_Notify(playerid, "success", "Lepas Derek", "Kendaraan berhasil dilepaskan dari kait derek.", 3600);
    return 1;
}
alias:untow("lepasderek")

CMD:gotomodshop(playerid, const params[])
{
    #pragma unused params
    if (!gPlayer[playerid][pLoggedIn]) return 1;
    if (!Admin_HasActionPerm(playerid, ACT_GOTO))
    {
        Admin_LogAuthDenied(playerid, "cmd:gotomodshop");
        Hud_Notify(playerid, "error", "Akses Ditolak", "Minimal Helper (Level 1).", 3500);
        return 1;
    }
    AdminWorld_SaveBackPos(playerid);
    SetPlayerInterior(playerid, 0);
    SetPlayerVirtualWorld(playerid, 0);
    SetPlayerPos(playerid, VEH_MODSHOP_BAY1_X, VEH_MODSHOP_BAY1_Y + 6.0, VEH_MODSHOP_BAY1_Z + 0.5);
    Hud_Notify(playerid, "success", "Teleport", "Berpindah ke Modshop Garage LS.", 3500);
    return 1;
}
