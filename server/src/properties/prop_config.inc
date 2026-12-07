#if defined _SRC_PROPERTIES_CONFIG_INC
    #endinput
#endif
#define _SRC_PROPERTIES_CONFIG_INC

// Konfigurasi Terpusat Sistem Properti Terpadu (Fase 2A — Kota Impian Roleplay)
// Mencakup: Rumah (houses + house_keys), Rusun (rusuns), Gudang (gudangs), & Garasi Pribadi (private_garages).
// Invarian Wajib:
//   - Namespace VW terisolasi: Rusun 2000+id, Rumah 3000+id, Gudang 5000+id (0 bentrok world_doors & EMS VW=5).
//   - Semua transaksi uang WAJIB melalui API Econ_Charge / Econ_Credit (atomik + bank_transactions + audit_logs).
//   - 0 %s di mysql_format, 0 mysql_query sinkron, 0 gettime(), 0 SendClientMessage, 0 marker kerucut merah 19605/19606.

#define PROP_TYPE_NONE                  0
#define PROP_TYPE_HOUSE                 1
#define PROP_TYPE_RUSUN                 2
#define PROP_TYPE_GUDANG                3
#define PROP_TYPE_GARAGE                4

// Namespace Virtual World Terisolasi
#define PROP_VW_RUSUN_BASE              2000
#define PROP_VW_HOUSE_BASE              3000
#define PROP_VW_GUDANG_BASE             5000

// Offset parked_garage_id di tabel vehicles untuk Garasi Pribadi (1..999 = Garasi Umum, 10001+ = Garasi Pribadi)
#define PROP_PRIV_GARAGE_ID_OFFSET      10000

// Batas kapasitas memori & kepemilikan per karakter
#define PROP_MAX_HOUSES                 128
#define PROP_MAX_RUSUNS                 64
#define PROP_MAX_GUDANGS                32
#define PROP_MAX_GARAGES                64
#define PROP_MAX_KEYS_PER_HOUSE         5
#define PROP_MAX_HOUSE_PRESETS          6
#define PROP_MAX_PENDING_TX             32

#define PROP_MAX_HOUSES_PER_CHAR        3
#define PROP_MAX_RUSUNS_PER_CHAR        1
#define PROP_MAX_GUDANGS_PER_CHAR       1
#define PROP_MAX_GARAGES_PER_CHAR       2

// Ekonomi & aturan sewa
#define PROP_SELL_REFUND_PCT            50
#define PROP_INTERIOR_CHANGE_FEE        2500
#define PROP_RENT_DAYS_PER_TERM         30
#define PROP_RENT_MAX_EXTEND_DAYS       60
#define PROP_ACTION_COOLDOWN_MS         900
#define PROP_DOOR_STREAM_FREEZE_MS      850

// Model objek fisik 3D (khusus Garasi Pribadi; Rumah/Rusun/Gudang membidik langsung pintu/lemari/gerbang bawaan)
#define PROP_OBJ_KEYPAD_MODEL           2886

// Brankas Interior Rusun (GTA:SA Stock Hotel/Motel Int=5 — lemari kayu TV bawaan interior)
#define PROP_RUSUN_SAFE_X               2234.7104
#define PROP_RUSUN_SAFE_Y               -1106.1246
#define PROP_RUSUN_SAFE_Z               1050.8828
#define PROP_RUSUN_SAFE_RZ              180.0

// Kapasitas Brankas Penyimpanan (sinkron INV_STORAGE_MAX_SLOTS = 30)
#define PROP_RUSUN_VAULT_SLOTS          20
#define PROP_RUSUN_VAULT_WEIGHT_G       80000
#define PROP_GUDANG_VAULT_SLOTS         30
#define PROP_GUDANG_VAULT_WEIGHT_G      300000

// Aksi pending pembayaran atomik
#define PROP_TX_NONE                    0
#define PROP_TX_BUY_HOUSE               1
#define PROP_TX_RENT_RUSUN              2
#define PROP_TX_EXTEND_RUSUN            3
#define PROP_TX_RENT_GUDANG             4
#define PROP_TX_EXTEND_GUDANG           5
#define PROP_TX_BUY_GARAGE              6
#define PROP_TX_HOUSE_INTERIOR          7

enum E_PROP_HOUSE_PRESET
{
    phpId,
    phpName[40],
    phpIntId,
    Float:phpIntX,
    Float:phpIntY,
    Float:phpIntZ,
    Float:phpIntA,
    Float:phpSafeX,
    Float:phpSafeY,
    Float:phpSafeZ,
    Float:phpSafeRz,
    phpVaultSlots,
    phpVaultWeightG
};

// 6 Preset Interior Rumah GTA:SA Bawaan Terverifikasi (lantai solid, posisi brankas aman di dalam ruangan)
stock const gPropHousePresets[PROP_MAX_HOUSE_PRESETS][E_PROP_HOUSE_PRESET] =
{
    { 1, "Studio Sederhana",    1,  223.0439,  1287.0750, 1082.1406,   0.0,  226.4000,  1291.6000, 1082.1406, 180.0, 20, 100000 },
    { 2, "Rumah Minimalis",     2,  226.2939,  1239.9260, 1082.1406,  90.0,  222.5000,  1244.8000, 1082.1406, 270.0, 20, 100000 },
    { 3, "Rumah Keluarga",      3,  235.2780,  1186.6809, 1080.2578,   0.0,  230.8000,  1191.5000, 1080.2578, 180.0, 25, 150000 },
    { 4, "Apartemen Modern",   10, 2269.8772, -1210.3240, 1047.5625,  90.0, 2264.6000, -1211.2000, 1047.5625, 270.0, 25, 150000 },
    { 5, "Villa Mewah",         5,  226.7740,  1114.2949, 1080.9950, 270.0,  232.1000,  1111.4000, 1080.9950,  90.0, 30, 200000 },
    { 6, "Mansion Eksklusif",   7,  225.6309,  1022.4799, 1084.0177,   0.0,  229.8000,  1028.5000, 1084.0177, 180.0, 30, 200000 }
};

enum E_PROP_HOUSE_KEY
{
    bool:hkUsed,
    hkCharId,
    hkCharName[MAX_PLAYER_NAME + 1]
};

enum E_PROP_HOUSE
{
    bool:phActive,
    phDbId,
    phName[65],
    phType,
    phOwnerCharId,
    phOwnerName[MAX_PLAYER_NAME + 1],
    phPrice,
    bool:phLocked,
    bool:phTxLocked,
    Float:phExtX,
    Float:phExtY,
    Float:phExtZ,
    Float:phExtA,
    phExtInt,
    phExtVw,
    Float:phIntX,
    Float:phIntY,
    Float:phIntZ,
    Float:phIntA,
    phIntInt,
    phIntVw,
    Float:phSafeX,
    Float:phSafeY,
    Float:phSafeZ,
    Float:phSafeRz,
    phStorageId,
    STREAMER_TAG_3D_TEXT_LABEL:phExtLabel,
    STREAMER_TAG_3D_TEXT_LABEL:phIntLabel,
    STREAMER_TAG_3D_TEXT_LABEL:phSafeLabel
};

enum E_PROP_RUSUN
{
    bool:prActive,
    prDbId,
    prName[65],
    prOwnerCharId,
    prOwnerName[MAX_PLAYER_NAME + 1],
    prRentPrice,
    prRentRemSec,
    bool:prLocked,
    bool:prTxLocked,
    Float:prExtX,
    Float:prExtY,
    Float:prExtZ,
    Float:prExtA,
    prExtInt,
    prExtVw,
    Float:prIntX,
    Float:prIntY,
    Float:prIntZ,
    Float:prIntA,
    prIntInt,
    prIntVw,
    prStorageId,
    STREAMER_TAG_3D_TEXT_LABEL:prExtLabel,
    STREAMER_TAG_3D_TEXT_LABEL:prIntLabel,
    STREAMER_TAG_3D_TEXT_LABEL:prSafeLabel
};

enum E_PROP_GUDANG
{
    bool:pgdActive,
    pgdDbId,
    pgdName[65],
    pgdOwnerCharId,
    pgdOwnerName[MAX_PLAYER_NAME + 1],
    pgdRentPrice,
    pgdRentRemSec,
    bool:pgdLocked,
    bool:pgdTxLocked,
    Float:pgdPosX,
    Float:pgdPosY,
    Float:pgdPosZ,
    pgdExtInt,
    pgdExtVw,
    pgdIntVw,
    pgdStorageId,
    STREAMER_TAG_3D_TEXT_LABEL:pgdExtLabel
};

enum E_PROP_GARAGE
{
    bool:pgrActive,
    pgrDbId,
    pgrName[65],
    pgrOwnerCharId,
    pgrOwnerName[MAX_PLAYER_NAME + 1],
    pgrPrice,
    pgrMaxVehicles,
    bool:pgrLocked,
    bool:pgrTxLocked,
    Float:pgrPosX,
    Float:pgrPosY,
    Float:pgrPosZ,
    Float:pgrSpawnX,
    Float:pgrSpawnY,
    Float:pgrSpawnZ,
    Float:pgrSpawnA,
    pgrInterior,
    pgrVw,
    STREAMER_TAG_OBJECT:pgrObj,
    STREAMER_TAG_3D_TEXT_LABEL:pgrLabel
};

enum E_PROP_PENDING_TX
{
    bool:ptxUsed,
    ptxAction,
    ptxPropType,
    ptxPropIdx,
    ptxPropDbId,
    ptxCharId,
    ptxAmount,
    ptxExtraInt
};

enum E_PROP_PLAYER_STATE
{
    ppSessionSeq,
    ppOpenMode,      // 0 = detail, 1 = my_list
    ppOpenPropType,
    ppOpenPropIdx,
    ppDoorCooldownTick,
    ppActionCooldownTick,
    ppStreamTimer,
    bool:ppTxBusy
};

new gPropHouses[PROP_MAX_HOUSES][E_PROP_HOUSE];
new gPropHouseKeys[PROP_MAX_HOUSES][PROP_MAX_KEYS_PER_HOUSE][E_PROP_HOUSE_KEY];
new gPropHouseCount = 0;

new gPropRusuns[PROP_MAX_RUSUNS][E_PROP_RUSUN];
new gPropRusunCount = 0;

new gPropGudangs[PROP_MAX_GUDANGS][E_PROP_GUDANG];
new gPropGudangCount = 0;

new gPropGarages[PROP_MAX_GARAGES][E_PROP_GARAGE];
new gPropGarageCount = 0;

new gPropPendingTx[PROP_MAX_PENDING_TX][E_PROP_PENDING_TX];
new gPropPlayer[MAX_PLAYERS][E_PROP_PLAYER_STATE];

// Forward deklarasi lintas-modul properti
forward OnPropStreamUnfreeze(playerid, seq);
forward OnPropEconChargeDone(charId, playerid, bool:ok, pendIdx);
forward OnPropEconCreditDone(charId, playerid, bool:ok, amount);
forward PropCef_SendState(playerid);
forward PropCef_SendFeedback(playerid, bool:ok, const message[]);
forward PropCef_OpenDetail(playerid, propType, propIdx);
forward PropCef_OpenMyList(playerid);
forward CefBridge_OpenProperty(playerid);
forward CefBridge_CloseProperty(playerid);
forward Storage_OpenPropertyVault(playerid, propType, propDbId, const label[], maxSlots, maxWeight);

stock Prop_SanitizeText(const src[], dest[], maxLen)
{
    Econ_SanitizeText(src, dest, maxLen);
}

stock Prop_EscapeJson(const src[], dest[], maxLen)
{
    Lifestyle_EscapeJson(src, dest, maxLen);
}

stock Prop_FormatMoney(amount, dest[], len)
{
    format(dest, len, "$%d", amount);
}

stock Prop_FormatRentRemaining(remSec, dest[], len)
{
    if (remSec <= 0)
    {
        format(dest, len, "Habis / Tidak Aktif");
        return 0;
    }
    new days = remSec / 86400;
    new hours = (remSec % 86400) / 3600;
    new mins = (remSec % 3600) / 60;
    if (days > 0)
    {
        format(dest, len, "%d hari %d jam", days, hours);
    }
    else if (hours > 0)
    {
        format(dest, len, "%d jam %d menit", hours, mins);
    }
    else
    {
        format(dest, len, "%d menit", (mins < 1) ? 1 : mins);
    }
    return 1;
}

stock Prop_GetPresetIndex(presetId)
{
    if (presetId < 1 || presetId > PROP_MAX_HOUSE_PRESETS) return 0;
    return presetId - 1;
}

stock Prop_ComputeHouseSafePos(houseType, Float:ix, Float:iy, Float:iz, Float:ia, intId, &Float:sx, &Float:sy, &Float:sz, &Float:srz)
{
    for (new i = 0; i < PROP_MAX_HOUSE_PRESETS; i++)
    {
        if (gPropHousePresets[i][phpIntId] == intId)
        {
            new Float:dx = ix - gPropHousePresets[i][phpIntX];
            new Float:dy = iy - gPropHousePresets[i][phpIntY];
            if ((dx * dx + dy * dy) <= 4.0)
            {
                sx = gPropHousePresets[i][phpSafeX];
                sy = gPropHousePresets[i][phpSafeY];
                sz = gPropHousePresets[i][phpSafeZ];
                srz = gPropHousePresets[i][phpSafeRz];
                return 1;
            }
        }
    }
    #pragma unused houseType
    // Fallback untuk custom interior (/customint): tempatkan brankas 2.2m di depan titik masuk interior
    sx = ix - (2.2 * floatsin(ia, degrees));
    sy = iy + (2.2 * floatcos(ia, degrees));
    sz = iz;
    srz = ia + 180.0;
    return 1;
}

stock Prop_GetHouseVaultSpec(houseType, &maxSlots, &maxWeightG)
{
    new pIdx = Prop_GetPresetIndex(houseType);
    maxSlots = gPropHousePresets[pIdx][phpVaultSlots];
    maxWeightG = gPropHousePresets[pIdx][phpVaultWeightG];
}

stock Prop_AllocPendingTx()
{
    for (new i = 0; i < PROP_MAX_PENDING_TX; i++)
    {
        if (!gPropPendingTx[i][ptxUsed]) return i;
    }
    return -1;
}

stock Prop_TeleportSafe(playerid, Float:tx, Float:ty, Float:tz, Float:ta, tInt, tVw, bool:withStreamFreeze = true)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS || !IsPlayerConnected(playerid)) return 0;

    SetPlayerInterior(playerid, tInt);
    SetPlayerVirtualWorld(playerid, tVw);
    SetPlayerPos(playerid, tx, ty, tz);
    SetPlayerFacingAngle(playerid, ta);
    SetCameraBehindPlayer(playerid);
    Streamer_UpdateEx(playerid, tx, ty, tz, tVw, tInt, STREAMER_TYPE_OBJECT, -1, 0);

    if (withStreamFreeze && !gAdminState[playerid][asFrozen] && !gPlayer[playerid][pKnockedDown])
    {
        if (gPropPlayer[playerid][ppStreamTimer] != -1)
        {
            KillTimer(gPropPlayer[playerid][ppStreamTimer]);
        }
        TogglePlayerControllable(playerid, false);
        gPropPlayer[playerid][ppStreamTimer] = SetTimerEx(
            "OnPropStreamUnfreeze",
            PROP_DOOR_STREAM_FREEZE_MS,
            false,
            "ii",
            playerid,
            gPropPlayer[playerid][ppSessionSeq]
        );
    }
    return 1;
}

public OnPropStreamUnfreeze(playerid, seq)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS) return 1;
    gPropPlayer[playerid][ppStreamTimer] = -1;
    if (!IsPlayerConnected(playerid) || gPropPlayer[playerid][ppSessionSeq] != seq) return 1;
    if (!gAdminState[playerid][asFrozen] && !gPlayer[playerid][pKnockedDown])
    {
        TogglePlayerControllable(playerid, true);
    }
    return 1;
}

stock Prop_KickInteriorOccupants(intId, intVw, Float:extX, Float:extY, Float:extZ, Float:extA, extInt, extVw, const reason[])
{
    for (new idx = 0; idx < gConnectedCount; idx++)
    {
        new p = gConnectedPlayers[idx];
        if (!IsPlayerConnected(p) || !gPlayer[p][pLoggedIn]) continue;
        if (GetPlayerInterior(p) == intId && GetPlayerVirtualWorld(p) == intVw)
        {
            if (gPlayer[p][pInvOpen] && gInvPlayer[p][invOpenStoragePropType] > 0)
            {
                Storage_CloseForPlayer(p);
                CefBridge_CloseInventory(p);
            }
            Prop_TeleportSafe(p, extX, extY, extZ, extA, extInt, extVw, false);
            if (reason[0] != '\0')
            {
                Hud_Notify(p, "info", "Properti", reason, 4200);
            }
        }
    }
}

stock bool:Prop_CheckCooldown(playerid, bool:isDoor = false)
{
    new now = GetTickCount();
    if (isDoor)
    {
        if (gPropPlayer[playerid][ppDoorCooldownTick] != 0
            && (now - gPropPlayer[playerid][ppDoorCooldownTick]) >= 0
            && (now - gPropPlayer[playerid][ppDoorCooldownTick]) < PROP_ACTION_COOLDOWN_MS)
        {
            return false;
        }
        gPropPlayer[playerid][ppDoorCooldownTick] = now;
        return true;
    }
    if (gPropPlayer[playerid][ppActionCooldownTick] != 0
        && (now - gPropPlayer[playerid][ppActionCooldownTick]) >= 0
        && (now - gPropPlayer[playerid][ppActionCooldownTick]) < PROP_ACTION_COOLDOWN_MS)
    {
        return false;
    }
    gPropPlayer[playerid][ppActionCooldownTick] = now;
    return true;
}
