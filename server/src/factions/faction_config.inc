#if defined _SRC_FACTIONS_CONFIG_INC
    #endinput
#endif
#define _SRC_FACTIONS_CONFIG_INC

// Konfigurasi terpusat Sistem Faksi Inti (8 Faksi) & Kriminal (Fase M6 — Kota Impian Roleplay)
// Invarian: 0 SendClientMessage, 0 %s di mysql_format, 0 mysql_query sinkron, 0 gettime() DB, uang via Econ_*.

#define FACTION_NONE                0
#define FACTION_SAPD                1
#define FACTION_EMS                 2
#define FACTION_PEMERINTAH          3
#define FACTION_BENGKEL             4
#define FACTION_PEDAGANG            5
#define FACTION_GOJEK               6
#define FACTION_TRANS               7
#define FACTION_FAMILIES            8
#define FACTION_MAX_ID              8

#define FACTION_MIN_RANK            1
#define FACTION_MAX_RANK            6
#define FACTION_LEADER_RANK         5 // Rank 5 (Wakil) & 6 (Pimpinan) dapat mengelola anggota & kas faksi

// Item ID Kriminal, Berburu & Bengkel (seed di 007_factions_crime.sql)
#define FACTION_ITEM_KANABIS_RAW    15
#define FACTION_ITEM_KANABIS_PACK   16
#define FACTION_ITEM_URANIUM_RAW    17
#define FACTION_ITEM_URANIUM_PACK   18
#define FACTION_ITEM_DAGING_RUSA    19
#define FACTION_ITEM_KULIT_RUSA     20
#define FACTION_ITEM_KOMPONEN       21

// Koordinat lokasi khusus faksi & kriminal (exact GM-HOPE-3.0)
#define FACTION_FEDERAL_JAIL_X      214.1200
#define FACTION_FEDERAL_JAIL_Y      1865.4500
#define FACTION_FEDERAL_JAIL_Z      13.1470
#define FACTION_FEDERAL_RELEASE_X   243.8185
#define FACTION_FEDERAL_RELEASE_Y   1858.8152
#define FACTION_FEDERAL_RELEASE_Z   14.0840

#define FACTION_COMP_STORE_X        569.4260
#define FACTION_COMP_STORE_Y        1219.9900
#define FACTION_COMP_STORE_Z        11.7188
#define FACTION_COMP_PRICE          50

#define CRIME_KANABIS_OLAH_X        873.7858
#define CRIME_KANABIS_OLAH_Y        -15.7096
#define CRIME_KANABIS_OLAH_Z        63.1953

#define CRIME_URANIUM_MIX_X         -953.2160
#define CRIME_URANIUM_MIX_Y         -494.5360
#define CRIME_URANIUM_MIX_Z         25.9600

#define CRIME_BLACKMARKET_X         -950.0000
#define CRIME_BLACKMARKET_Y         -498.0000
#define CRIME_BLACKMARKET_Z         25.9600

#define CRIME_PRICE_KANABIS         420
#define CRIME_PRICE_URANIUM         550
#define CRIME_ROB_MIN_PAY           450
#define CRIME_ROB_MAX_PAY           950
#define CRIME_ROB_COOLDOWN_SEC      300
#define CRIME_NODE_COOLDOWN_SEC     45
#define CRIME_WORK_MS               3500
#define CRIME_ROB_MS                6000

#define CRIME_MAX_ROBBERY           16
#define CRIME_MAX_LADANG            32
#define CRIME_MAX_URANIUM           40
#define CRIME_MAX_HUNTING           32

#define FACTION_HUNT_LIC_FEE        1000
#define FACTION_EMS_REVIVE_BONUS    250
#define FACTION_PEDAGANG_COOK_COST  15
#define FACTION_DISPATCH_MAX        8
#define FACTION_ORDER_MAX           8

#define FACTION_PEDAGANG_KITCHEN_X  583.2484
#define FACTION_PEDAGANG_KITCHEN_Y  -1813.5142
#define FACTION_PEDAGANG_KITCHEN_Z  6.9772

enum E_FACTION_CALL
{
    bool:fcActive,
    fcId,
    fcCallerPid,
    fcCallerName[MAX_PLAYER_NAME + 1],
    fcMessage[96],
    Float:fcPosX,
    Float:fcPosY,
    Float:fcPosZ,
    fcClaimedByPid
};

enum E_FACTION_DEF
{
    bool:fdActive,
    fdId,
    fdCode[25],
    fdName[65],
    fdTag[17],
    fdColorHex[17],
    fdVaultBalance,
    Float:fdDutyX,
    Float:fdDutyY,
    Float:fdDutyZ,
    Float:fdBrankasX,
    Float:fdBrankasY,
    Float:fdBrankasZ,
    Float:fdGarageX,
    Float:fdGarageY,
    Float:fdGarageZ,
    Float:fdSpawnX,
    Float:fdSpawnY,
    Float:fdSpawnZ,
    Float:fdSpawnA,
    fdDutySkin,
    fdVehModel,
    fdVehColor1,
    fdVehColor2,
    STREAMER_TAG_3D_TEXT_LABEL:fdDutyLbl,
    STREAMER_TAG_PICKUP:fdDutyPickup,
    STREAMER_TAG_3D_TEXT_LABEL:fdBrankasLbl,
    STREAMER_TAG_PICKUP:fdBrankasPickup,
    STREAMER_TAG_3D_TEXT_LABEL:fdGarageLbl,
    STREAMER_TAG_PICKUP:fdGaragePickup,
    STREAMER_TAG_MAP_ICON:fdMapIcon
};

enum E_CRIME_ACT
{
    CRIME_ACT_NONE = 0,
    CRIME_ACT_ROBBERY,
    CRIME_ACT_LADANG,
    CRIME_ACT_OLAH_KANABIS,
    CRIME_ACT_URANIUM,
    CRIME_ACT_OLAH_URANIUM,
    CRIME_ACT_HUNTING
};

enum E_CRIME_NODE
{
    bool:cnActive,
    cnId,
    cnLabel[49],
    Float:cnPosX,
    Float:cnPosY,
    Float:cnPosZ,
    Float:cnRotX,
    Float:cnRotY,
    Float:cnRotZ,
    cnInterior,
    cnVirtualWorld,
    cnCooldownSec,
    STREAMER_TAG_OBJECT:cnObj,
    STREAMER_TAG_3D_TEXT_LABEL:cnLbl
};

enum E_FACTION_PLAYER
{
    fpSessionSeq,
    bool:fpDuty,
    fpDutyStartTick,
    fpShiftActionCount,
    fpSavedSkin,
    bool:fpCuffed,
    bool:fpTxBusy,
    fpLastActionTick,
    // Penjara IC (terpisah dari penjara admin OOC)
    bool:fpIcJailed,
    fpIcJailRemSec,
    fpIcJailReason[161],
    // Aksi kriminal berdurasi
    E_CRIME_ACT:fpCrimeAct,
    fpCrimeNodeIdx,
    fpCrimeTimer,
    // Pending async kontekstual (vault/tilang/komponen/jual gelap/izin/tagihan/masak)
    fpPendAmount,
    fpPendTargetPid,
    fpPendTargetCharId,
    fpPendExtraId,
    fpPendQty
};

new gFactions[FACTION_MAX_ID + 1][E_FACTION_DEF];
new gFactionPlayer[MAX_PLAYERS][E_FACTION_PLAYER];

new gDispatchCalls[FACTION_DISPATCH_MAX][E_FACTION_CALL];
new gDispatchSeq = 0;
new gGojekOrders[FACTION_ORDER_MAX][E_FACTION_CALL];
new gGojekOrderSeq = 0;
new gTransOrders[FACTION_ORDER_MAX][E_FACTION_CALL];
new gTransOrderSeq = 0;

new gRobberyNodes[CRIME_MAX_ROBBERY][E_CRIME_NODE];
new gRobberyCount = 0;

new gLadangNodes[CRIME_MAX_LADANG][E_CRIME_NODE];
new gLadangCount = 0;

new gUraniumNodes[CRIME_MAX_URANIUM][E_CRIME_NODE];
new gUraniumCount = 0;

new gHuntingNodes[CRIME_MAX_HUNTING][E_CRIME_NODE];
new gHuntingCount = 0;

// 6 bay modifikasi / servis Bengkel Kota (exact GM-HOPE-3.0 bengkel_functions.inc)
stock const Float:gBengkelBayCoords[6][3] =
{
    {-99.0523, 1001.3745, 20.3884},
    {-89.1023, 1001.4139, 20.3884},
    {-79.5917, 1001.5738, 20.3884},
    {-108.9292, 1019.5714, 20.3884},
    {-108.9932, 1000.7455, 20.3884},
    {-79.0024, 1005.4823, 29.4514}
};

new STREAMER_TAG_3D_TEXT_LABEL:gCompStoreLbl = STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID;
new STREAMER_TAG_PICKUP:gCompStorePickup = STREAMER_TAG_PICKUP:INVALID_STREAMER_ID;
new STREAMER_TAG_3D_TEXT_LABEL:gKanabisOlahLbl = STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID;
new STREAMER_TAG_3D_TEXT_LABEL:gUraniumMixLbl = STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID;
new STREAMER_TAG_3D_TEXT_LABEL:gBlackMarketLbl = STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID;
new STREAMER_TAG_PICKUP:gBlackMarketPickup = STREAMER_TAG_PICKUP:INVALID_STREAMER_ID;
new STREAMER_TAG_3D_TEXT_LABEL:gFederalJailLbl = STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID;

stock Faction_GetRankName(factionId, rank, dest[], len)
{
    if (factionId == FACTION_SAPD)
    {
        switch (rank)
        {
            case 1: format(dest, len, "Bripda");
            case 2: format(dest, len, "Bripka");
            case 3: format(dest, len, "Ipda");
            case 4: format(dest, len, "AKP");
            case 5: format(dest, len, "Kompol");
            case 6: format(dest, len, "Kapolres");
            default: format(dest, len, "Anggota");
        }
        return;
    }
    if (factionId == FACTION_EMS)
    {
        switch (rank)
        {
            case 1: format(dest, len, "Training");
            case 2: format(dest, len, "Perawat");
            case 3: format(dest, len, "Dokter Umum");
            case 4: format(dest, len, "Dokter Spesialis");
            case 5: format(dest, len, "Wakil Direktur");
            case 6: format(dest, len, "Direktur Utama");
            default: format(dest, len, "Medis");
        }
        return;
    }
    if (factionId == FACTION_PEMERINTAH)
    {
        switch (rank)
        {
            case 1: format(dest, len, "Magang");
            case 2: format(dest, len, "Staf");
            case 3: format(dest, len, "Kepala Seksi");
            case 4: format(dest, len, "Kepala Divisi");
            case 5: format(dest, len, "Wakil Gubernur");
            case 6: format(dest, len, "Gubernur");
            default: format(dest, len, "Aparatur");
        }
        return;
    }
    switch (rank)
    {
        case 1: format(dest, len, "Magang");
        case 2: format(dest, len, "Junior");
        case 3: format(dest, len, "Senior");
        case 4: format(dest, len, "Supervisor");
        case 5: format(dest, len, "Wakil Pimpinan");
        case 6: format(dest, len, "Pimpinan");
        default: format(dest, len, "Warga");
    }
}

stock Faction_CountOnline(factionId, bool:dutyOnly = false)
{
    new cnt = 0;
    for (new idx = 0; idx < gConnectedCount; idx++)
    {
        new p = gConnectedPlayers[idx];
        if (!IsPlayerConnected(p) || !gPlayer[p][pLoggedIn]) continue;
        if (gPlayer[p][pFactionId] != factionId) continue;
        if (dutyOnly && !gFactionPlayer[p][fpDuty]) continue;
        cnt++;
    }
    return cnt;
}

stock Faction_Broadcast(factionId, const tone[], const title[], const msg[], bool:dutyOnly = false, bool:banner = false)
{
    for (new idx = 0; idx < gConnectedCount; idx++)
    {
        new p = gConnectedPlayers[idx];
        if (!IsPlayerConnected(p) || !gPlayer[p][pLoggedIn]) continue;
        if (gPlayer[p][pFactionId] != factionId) continue;
        if (dutyOnly && !gFactionPlayer[p][fpDuty]) continue;
        if (banner)
        {
            Hud_SendBanner(p, tone, title, msg, 6500, true);
        }
        else
        {
            Hud_Notify(p, tone, title, msg, 5200);
        }
    }
}

forward Faction_SendUiState(playerid);
forward Faction_SendUiLogs(playerid);
forward Faction_SendUiFeedback(playerid, bool:ok, const message[]);
forward Faction_OnSecondTick();
forward bool:Faction_IsNearOwnBrankas(playerid, factionId);
forward FactionCore_SetMemberFactionPublic(targetid, newFactionId, newRank);
