#if defined _SRC_VEHICLES_CONFIG_INC
    #endinput
#endif
#define _SRC_VEHICLES_CONFIG_INC

// Konfigurasi terpusat Sistem Kendaraan Lengkap (Fase M3 — Kota Impian Roleplay)
// Seluruh mutasi uang wajib melalui Econ_Charge / Econ_Credit; 0 SendClientMessage; 0 %s di SQL.

#define VEH_MAX_OWNED_PER_CHAR      5
#define VEH_MAX_CATALOG             80
#define VEH_MAX_GARAGES             64
#define VEH_MAX_SPBU                32
#define VEH_MAX_RENTALS             16
#define VEH_MAX_INSURANCE           8

#define VEH_SHOWROOM_X              397.7520
#define VEH_SHOWROOM_Y              -1329.1530
#define VEH_SHOWROOM_Z              14.8170
#define VEH_SHOWROOM_SPAWN_X        400.1090
#define VEH_SHOWROOM_SPAWN_Y        -1321.0880
#define VEH_SHOWROOM_SPAWN_Z        14.9430
#define VEH_SHOWROOM_SPAWN_A        200.0000

#define VEH_FUEL_PRICE_PER_PCT      10
#define VEH_INSURANCE_CLAIM_FEE     700
#define VEH_SELL_REFUND_PCT         50
#define VEH_ACTION_COOLDOWN_MS      900

#define VEH_RENT_BMX_PRICE          400
#define VEH_RENT_FAGGIO_PRICE       1000
#define VEH_RENT_WAYFARER_PRICE     1500

// Fase 2B: Modshop, Upgrade, Impound & Aksesoris Kendaraan
#define VEH_MOD_SLOTS               17
#define VEH_MAX_OBJECTS_PER_VEH     6
#define VEH_ENGINE_UPG_MAX_HP       1500.0
#define VEH_BODY_UPG_ARMOR_MAX      600.0

#define VEH_IMPOUND_NPC_X           668.7130
#define VEH_IMPOUND_NPC_Y           -1548.4550
#define VEH_IMPOUND_NPC_Z           15.4390
#define VEH_IMPOUND_NPC_A           92.4000
#define VEH_IMPOUND_SPAWN_X         659.1280
#define VEH_IMPOUND_SPAWN_Y         -1542.2590
#define VEH_IMPOUND_SPAWN_Z         15.4390
#define VEH_IMPOUND_SPAWN_A         92.4000
#define VEH_IMPOUND_NPC_SKIN        280

#define VEH_MODSHOP_BAY1_X          1103.7428
#define VEH_MODSHOP_BAY1_Y          -1246.4520
#define VEH_MODSHOP_BAY1_Z          15.8362
#define VEH_MODSHOP_BAY2_X          1093.8877
#define VEH_MODSHOP_BAY2_Y          -1246.2726
#define VEH_MODSHOP_BAY2_Z          15.8362

// Offset ID garasi untuk membedakan Garasi Umum (1..9999), Garasi Pribadi (10001..19999), Garasi Gang/Family (20001+)
#define VEH_PRIV_GARAGE_ID_OFFSET   10000
#define VEH_FAMILY_GARAGE_ID_OFFSET 20000

enum E_VEH_TYPE
{
    VEH_TYPE_NONE = 0,
    VEH_TYPE_OWNED,
    VEH_TYPE_RENTAL,
    VEH_TYPE_ADMIN,
    VEH_TYPE_JOB,
    VEH_TYPE_FACTION
};

enum E_VEH_UI_MODE
{
    VEH_UI_NONE = 0,
    VEH_UI_SHOWROOM,
    VEH_UI_GARAGE,
    VEH_UI_MYV,
    VEH_UI_RENTAL,
    VEH_UI_INSURANCE,
    VEH_UI_IMPOUND,
    VEH_UI_SELL_OFFER
};

enum E_VEH_RUNTIME
{
    bool:vrActive,
    E_VEH_TYPE:vrType,
    vrDbId,
    vrOwnerCharId,
    vrOwnerPid,
    vrModel,
    vrPlate[17],
    vrColor1,
    vrColor2,
    vrFuel,
    vrFuelAccum,
    bool:vrEngine,
    bool:vrLights,
    bool:vrLocked,
    bool:vrBootOpen,
    vrTrunkSlots,
    vrTrunkWeightGram,
    vrRentalSecLeft,
    vrPaintjob,
    vrNeonColor,
    vrEngineUpgrade,
    vrBodyUpgrade,
    Float:vrBodyArmorPool,
    vrMods[VEH_MOD_SLOTS],
    vrCarStealOwnerPid
};

enum E_OWNED_VEH_CACHE
{
    bool:ovUsed,
    ovDbId,
    ovModel,
    ovName[49],
    ovPlate[17],
    ovPlateExpires[32],
    ovColor1,
    ovColor2,
    ovPaintjob,
    ovNeonColor,
    ovEngineUpgrade,
    ovBodyUpgrade,
    ovMods[VEH_MOD_SLOTS],
    ovFuel,
    Float:ovHealth,
    Float:ovPosX,
    Float:ovPosY,
    Float:ovPosZ,
    Float:ovPosA,
    ovInterior,
    ovVirtualWorld,
    bool:ovLocked,
    ovParkedGarageId,
    bool:ovInInsurance,
    ovInsuranceSlots,
    bool:ovImpounded,
    ovImpoundReason[161],
    ovImpoundFee,
    ovPurchasePrice,
    ovTrunkSlots,
    ovTrunkWeightGram,
    ovSampVehId
};

enum E_VEH_CATALOG
{
    bool:vcActive,
    vcId,
    vcModel,
    vcName[49],
    vcCategory[25],
    vcPrice,
    vcTrunkSlots,
    vcTrunkWeightGram
};

enum E_PUBLIC_GARAGE
{
    bool:pgActive,
    pgId,
    pgName[65],
    Float:pgPosX,
    Float:pgPosY,
    Float:pgPosZ,
    Float:pgSpawnX,
    Float:pgSpawnY,
    Float:pgSpawnZ,
    Float:pgSpawnA,
    pgInterior,
    pgVirtualWorld,
    STREAMER_TAG_3D_TEXT_LABEL:pgLabel,
    STREAMER_TAG_PICKUP:pgPickup,
    STREAMER_TAG_MAP_ICON:pgIcon
};

enum E_FUEL_STATION
{
    bool:fsActive,
    fsId,
    fsName[65],
    Float:fsPosX,
    Float:fsPosY,
    Float:fsPosZ,
    Float:fsRadius,
    fsPricePerPct,
    fsInterior,
    fsVirtualWorld,
    STREAMER_TAG_3D_TEXT_LABEL:fsLabel,
    STREAMER_TAG_MAP_ICON:fsIcon
};

enum E_VEH_RENTAL_PT
{
    bool:rpActive,
    rpId,
    rpName[65],
    rpType,
    rpDurationSec,
    Float:rpPosX,
    Float:rpPosY,
    Float:rpPosZ,
    Float:rpSpawnX,
    Float:rpSpawnY,
    Float:rpSpawnZ,
    Float:rpSpawnA,
    rpInterior,
    rpVirtualWorld,
    STREAMER_TAG_3D_TEXT_LABEL:rpLabel,
    STREAMER_TAG_PICKUP:rpPickup,
    STREAMER_TAG_MAP_ICON:rpIcon
};

enum E_INSURANCE_OFFICE
{
    bool:ioActive,
    ioId,
    ioName[65],
    ioClaimFee,
    Float:ioPosX,
    Float:ioPosY,
    Float:ioPosZ,
    Float:ioSpawnX,
    Float:ioSpawnY,
    Float:ioSpawnZ,
    Float:ioSpawnA,
    ioInterior,
    ioVirtualWorld,
    STREAMER_TAG_3D_TEXT_LABEL:ioLabel,
    STREAMER_TAG_PICKUP:ioPickup,
    STREAMER_TAG_MAP_ICON:ioIcon
};

enum E_VEH_PLAYER
{
    vpSessionSeq,
    bool:vpSeatbelt,
    E_VEH_UI_MODE:vpUiMode,
    vpOpenGarageIdx,
    vpOpenRentalIdx,
    vpOpenInsIdx,
    // Konteks Garasi Pribadi / Garasi Gang aktif (parked_garage_id = vpOpenPrivGarageOffset + vpOpenPrivGarageId)
    vpOpenPrivGarageId,
    vpOpenPrivGarageOffset,
    vpOpenPrivGarageName[65],
    vpOpenPrivGarageMaxVeh,
    Float:vpOpenPrivGaragePosX,
    Float:vpOpenPrivGaragePosY,
    Float:vpOpenPrivGaragePosZ,
    Float:vpOpenPrivGarageSpawnX,
    Float:vpOpenPrivGarageSpawnY,
    Float:vpOpenPrivGarageSpawnZ,
    Float:vpOpenPrivGarageSpawnA,
    vpOpenPrivGarageInt,
    vpOpenPrivGarageVw,
    bool:vpTxBusy,
    vpLastActionTick,
    vpLastEngineTick,
    bool:vpGpsActive,
    vpGpsTimer,
    // Pending async payment context (diverifikasi dengan vpSessionSeq + charId)
    vpPendCatId,
    vpPendModel,
    vpPendColor1,
    vpPendColor2,
    vpPendPrice,
    vpPendTrunkSlots,
    vpPendTrunkWeight,
    vpPendName[49],
    vpPendVehDbId,
    vpPendSampVehId,
    vpPendFuelTarget,
    vpPendRentalIdx,
    vpPendInsIdx
};

new gVehRuntime[MAX_VEHICLES][E_VEH_RUNTIME];
new gActiveVehIds[MAX_VEHICLES];
new gActiveVehCount = 0;
new gPlayerOwnedVeh[MAX_PLAYERS][VEH_MAX_OWNED_PER_CHAR][E_OWNED_VEH_CACHE];
new gVehPlayer[MAX_PLAYERS][E_VEH_PLAYER];

new gVehCatalog[VEH_MAX_CATALOG][E_VEH_CATALOG];
new gVehCatalogCount = 0;

new gPublicGarages[VEH_MAX_GARAGES][E_PUBLIC_GARAGE];
new gPublicGarageCount = 0;

new gFuelStations[VEH_MAX_SPBU][E_FUEL_STATION];
new gFuelStationCount = 0;

new gVehRentals[VEH_MAX_RENTALS][E_VEH_RENTAL_PT];
new gVehRentalCount = 0;

new gInsuranceOffices[VEH_MAX_INSURANCE][E_INSURANCE_OFFICE];
new gInsuranceOfficeCount = 0;

new STREAMER_TAG_3D_TEXT_LABEL:gShowroomLabel = STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID;
new STREAMER_TAG_PICKUP:gShowroomPickup = STREAMER_TAG_PICKUP:INVALID_STREAMER_ID;
new STREAMER_TAG_MAP_ICON:gShowroomIcon = STREAMER_TAG_MAP_ICON:INVALID_STREAMER_ID;

// Tabel 212 nama model kendaraan GTA:SA (Model 400..611)
static const gVehicleModelNames[212][] =
{
    "Landstalker", "Bravura", "Buffalo", "Linerunner", "Perennial", "Sentinel", "Dumper", "Firetruck", "Trashmaster",
    "Stretch", "Manana", "Infernus", "Voodoo", "Pony", "Mule", "Cheetah", "Ambulance", "Leviathan", "Moonbeam",
    "Esperanto", "Taxi", "Washington", "Bobcat", "Mr Whoopee", "BF Injection", "Hunter", "Premier", "Enforcer",
    "Securicar", "Banshee", "Predator", "Bus", "Rhino", "Barracks", "Hotknife", "Trailer 1", "Previon", "Coach",
    "Cabbie", "Stallion", "Rumpo", "RC Bandit", "Romero", "Packer", "Monster", "Admiral", "Squalo", "Seasparrow",
    "Pizzaboy", "Tram", "Trailer 2", "Turismo", "Speeder", "Reefer", "Tropic", "Flatbed", "Yankee", "Caddy",
    "Solair", "Berkley's RC Van", "Skimmer", "PCJ-600", "Faggio", "Freeway", "RC Baron", "RC Raider", "Glendale",
    "Oceanic", "Sanchez", "Sparrow", "Patriot", "Quad", "Coastguard", "Dinghy", "Hermes", "Sabre", "Rustler",
    "ZR-350", "Walton", "Regina", "Comet", "BMX", "Burrito", "Camper", "Marquis", "Baggage", "Dozer", "Maverick",
    "News Chopper", "Rancher", "FBI Rancher", "Virgo", "Greenwood", "Jetmax", "Hotring", "Sandking", "Blista Compact",
    "Police Maverick", "Boxville", "Benson", "Mesa", "RC Goblin", "Hotring A", "Hotring B", "Bloodring Banger",
    "Rancher Lure", "Super GT", "Elegant", "Journey", "Bike", "Mountain Bike", "Beagle", "Cropduster", "Stuntplane",
    "Tanker", "Roadtrain", "Nebula", "Majestic", "Buccaneer", "Shamal", "Hydra", "FCR-900", "NRG-500", "HPV1000",
    "Cement Truck", "Tow Truck", "Fortune", "Cadrona", "FBI Truck", "Willard", "Forklift", "Tractor", "Combine",
    "Feltzer", "Remington", "Slamvan", "Blade", "Freight", "Streak", "Vortex", "Vincent", "Bullet", "Clover",
    "Sadler", "Firetruck LA", "Hustler", "Intruder", "Primo", "Cargobob", "Tampa", "Sunrise", "Merit", "Utility",
    "Nevada", "Yosemite", "Windsor", "Monster A", "Monster B", "Uranus", "Jester", "Sultan", "Stratum", "Elegy",
    "Raindance", "RC Tiger", "Flash", "Tahoma", "Savanna", "Bandito", "Freight Flat", "Streak Carriage", "Kart",
    "Mower", "Duneride", "Sweeper", "Broadway", "Tornado", "AT-400", "DFT-30", "Huntley", "Stafford", "BF-400",
    "Newsvan", "Tug", "Trailer 3", "Emperor", "Wayfarer", "Euros", "Hotdog", "Club", "Freight Carriage", "Trailer 4",
    "Andromada", "Dodo", "RC Cam", "Launch", "Police Car LS", "Police Car SF", "Police Car LV", "Police Ranger",
    "Picador", "S.W.A.T.", "Alpha", "Phoenix", "Glendale Damaged", "Sadler Damaged", "Baggage Trailer A",
    "Baggage Trailer B", "Tug Stairs", "Boxville Mission", "Farm Trailer", "Utility Trailer"
};

stock Veh_GetModelName(modelid, dest[], len)
{
    if (modelid >= 400 && modelid <= 611)
    {
        format(dest, len, "%s", gVehicleModelNames[modelid - 400]);
    }
    else
    {
        format(dest, len, "Kendaraan #%d", modelid);
    }
}

stock bool:Veh_IsBicycle(modelid)
{
    return (modelid == 481 || modelid == 509 || modelid == 510);
}

stock bool:Veh_IsMotorbike(modelid)
{
    switch (modelid)
    {
        case 448, 461, 462, 463, 468, 471, 521, 522, 523, 581, 586: return true;
    }
    return false;
}

// Forward deklarasi lintas-modul (HUD, Inventory/Bagasi, Admin, CEF)
forward Veh_GetFuelPct(vehicleid);
forward bool:Veh_HasSeatbelt(playerid);
forward bool:Veh_IsEngineOn(vehicleid);
forward bool:Veh_AreLightsOn(vehicleid);
forward bool:Veh_IsLocked(vehicleid);
forward bool:Veh_IsBootOpen(vehicleid);
forward bool:Veh_ToggleEngine(playerid);
forward bool:Veh_ToggleBoot(playerid);
forward Veh_ToggleLockHotkey(playerid);
forward bool:Veh_CanUseRepairKit(playerid);
forward Veh_ApplyRepairKit(playerid);
forward Veh_OnTrunkClosed(vehicleid);
forward Veh_OnAdminDestroyVehicle(vehicleid);
forward Veh_SendUiState(playerid);
forward Veh_SendUiFeedback(playerid, bool:ok, const message[]);
forward CefBridge_OpenVehicle(playerid);
forward CefBridge_CloseVehicle(playerid);
forward CefBridge_OpenModshop(playerid);
forward CefBridge_CloseModshop(playerid);
forward Storage_OpenVehicleTrunk(playerid, vehDbId, sampVehId, const label[], maxSlots, maxWeight);
forward VehMod_OnOwnedVehicleSpawned(vid, playerid, slotIdx);
forward VehMod_CleanupVehicleVisuals(vid);
forward VehMod_OnVehicleDamageStatus(vehicleid, playerid);
forward CarSteal_OnVehicleDestroyed(vehicleid);
forward bool:Billing_CreateSystemBill(targetid, const senderName[], const society[], amount, const payMethod[], dueMinutes, const reason[]);
