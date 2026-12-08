#if defined _SRC_VEHICLES_WORLD_POINTS_INC
    #endinput
#endif
#define _SRC_VEHICLES_WORLD_POINTS_INC

// Titik Dunia Kendaraan (DB-Driven dari 005_vehicles.sql):
//   - Showroom Kota Impian (397.752, -1329.153, 14.817) + 62 katalog kendaraan + Jual 50% (soft-sell)
//   - 36 Garasi Umum Kota (`public_garages`) — simpan & keluarkan kendaraan
//   - 17 Stasiun SPBU (`fuel_stations`) + konsumsi BBM otomatis + isi BBM atomik via Econ_Charge
//   - Rental Kendaraan Bandara LS (`vehicle_rentals`) + timer hitung mundur (tanpa gettime())
//   - 2 Kantor Asuransi Kendaraan LS & LV (`insurance_offices`) — tebus via Econ_Charge

#define VEH_MAX_PENDING_BUY 32

enum E_VEH_PENDING_BUY
{
    bool:pbUsed,
    pbCharId,
    pbModel,
    pbColor1,
    pbColor2,
    pbPrice,
    pbTrunkSlots,
    pbTrunkWeight,
    pbName[49]
};
static gVehPendingBuy[VEH_MAX_PENDING_BUY][E_VEH_PENDING_BUY];

forward OnVehCatalogLoaded();
forward OnPublicGaragesLoaded();
forward OnFuelStationsLoaded();
forward OnVehRentalsLoaded();
forward OnInsuranceOfficesLoaded();
forward OnVehShowroomBuyPaid(charId, playerid, bool:ok, pendingIdx);
forward OnVehInsertedToDb(charId, model, color1, color2, price, trunkSlots, trunkWeight, const name[]);
forward OnVehSellDbMarked(playerid, seq, dbId, refund, const vehName[]);
forward OnVehSellCredited(charId, playerid, bool:ok, refund);
forward OnVehFuelPaid(charId, playerid, bool:ok, targetFuel);
forward OnVehRentalPaid(charId, playerid, bool:ok, modelId);
forward OnVehInsurancePaid(charId, playerid, bool:ok, vehDbId);

stock VehWorld_InitPendingSlots()
{
    for (new i = 0; i < VEH_MAX_PENDING_BUY; i++)
    {
        gVehPendingBuy[i][pbUsed] = false;
    }
}

static stock VehWorld_AllocPendingBuy()
{
    for (new i = 0; i < VEH_MAX_PENDING_BUY; i++)
    {
        if (!gVehPendingBuy[i][pbUsed]) return i;
    }
    return -1;
}

// =========================================================================
// 1. Pemuatan & Pembersihan Semua Titik Dunia Kendaraan dari DB
// =========================================================================
stock VehWorld_DestroyAll()
{
    if (IsValidDynamic3DTextLabel(gShowroomLabel)) DestroyDynamic3DTextLabel(gShowroomLabel);
    if (IsValidDynamicPickup(gShowroomPickup)) DestroyDynamicPickup(gShowroomPickup);
    if (IsValidDynamicMapIcon(gShowroomIcon)) DestroyDynamicMapIcon(gShowroomIcon);
    gShowroomLabel = STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID;
    gShowroomPickup = STREAMER_TAG_PICKUP:INVALID_STREAMER_ID;
    gShowroomIcon = STREAMER_TAG_MAP_ICON:INVALID_STREAMER_ID;

    for (new i = 0; i < VEH_MAX_GARAGES; i++)
    {
        if (gPublicGarages[i][pgActive])
        {
            if (IsValidDynamic3DTextLabel(gPublicGarages[i][pgLabel])) DestroyDynamic3DTextLabel(gPublicGarages[i][pgLabel]);
            if (IsValidDynamicPickup(gPublicGarages[i][pgPickup])) DestroyDynamicPickup(gPublicGarages[i][pgPickup]);
            if (IsValidDynamicMapIcon(gPublicGarages[i][pgIcon])) DestroyDynamicMapIcon(gPublicGarages[i][pgIcon]);
        }
        gPublicGarages[i][pgActive] = false;
        gPublicGarages[i][pgLabel] = STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID;
        gPublicGarages[i][pgPickup] = STREAMER_TAG_PICKUP:INVALID_STREAMER_ID;
        gPublicGarages[i][pgIcon] = STREAMER_TAG_MAP_ICON:INVALID_STREAMER_ID;
    }
    gPublicGarageCount = 0;

    for (new i = 0; i < VEH_MAX_SPBU; i++)
    {
        if (gFuelStations[i][fsActive])
        {
            if (IsValidDynamic3DTextLabel(gFuelStations[i][fsLabel])) DestroyDynamic3DTextLabel(gFuelStations[i][fsLabel]);
            if (IsValidDynamicMapIcon(gFuelStations[i][fsIcon])) DestroyDynamicMapIcon(gFuelStations[i][fsIcon]);
        }
        gFuelStations[i][fsActive] = false;
        gFuelStations[i][fsLabel] = STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID;
        gFuelStations[i][fsIcon] = STREAMER_TAG_MAP_ICON:INVALID_STREAMER_ID;
    }
    gFuelStationCount = 0;

    for (new i = 0; i < VEH_MAX_RENTALS; i++)
    {
        if (gVehRentals[i][rpActive])
        {
            if (IsValidDynamic3DTextLabel(gVehRentals[i][rpLabel])) DestroyDynamic3DTextLabel(gVehRentals[i][rpLabel]);
            if (IsValidDynamicPickup(gVehRentals[i][rpPickup])) DestroyDynamicPickup(gVehRentals[i][rpPickup]);
            if (IsValidDynamicMapIcon(gVehRentals[i][rpIcon])) DestroyDynamicMapIcon(gVehRentals[i][rpIcon]);
        }
        gVehRentals[i][rpActive] = false;
        gVehRentals[i][rpLabel] = STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID;
        gVehRentals[i][rpPickup] = STREAMER_TAG_PICKUP:INVALID_STREAMER_ID;
        gVehRentals[i][rpIcon] = STREAMER_TAG_MAP_ICON:INVALID_STREAMER_ID;
    }
    gVehRentalCount = 0;

    for (new i = 0; i < VEH_MAX_INSURANCE; i++)
    {
        if (gInsuranceOffices[i][ioActive])
        {
            if (IsValidDynamic3DTextLabel(gInsuranceOffices[i][ioLabel])) DestroyDynamic3DTextLabel(gInsuranceOffices[i][ioLabel]);
            if (IsValidDynamicPickup(gInsuranceOffices[i][ioPickup])) DestroyDynamicPickup(gInsuranceOffices[i][ioPickup]);
            if (IsValidDynamicMapIcon(gInsuranceOffices[i][ioIcon])) DestroyDynamicMapIcon(gInsuranceOffices[i][ioIcon]);
        }
        gInsuranceOffices[i][ioActive] = false;
        gInsuranceOffices[i][ioLabel] = STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID;
        gInsuranceOffices[i][ioPickup] = STREAMER_TAG_PICKUP:INVALID_STREAMER_ID;
        gInsuranceOffices[i][ioIcon] = STREAMER_TAG_MAP_ICON:INVALID_STREAMER_ID;
    }
    gInsuranceOfficeCount = 0;
    gVehCatalogCount = 0;
}

stock VehWorld_LoadAllFromDb()
{
    VehWorld_DestroyAll();
    VehWorld_InitPendingSlots();

    // Titik Showroom Utama (exact GM-HOPE-3.0: 397.752, -1329.153, 14.817)
    gShowroomPickup = CreateDynamicPickup(1274, 23, VEH_SHOWROOM_X, VEH_SHOWROOM_Y, VEH_SHOWROOM_Z, 0, 0, -1, 35.0);
    gShowroomLabel = CreateDynamic3DTextLabel(
        "{E7C48B}[SHOWROOM KOTA IMPIAN]\n{F8FAFC}Dealer Resmi Kendaraan",
        0xE7C48BFF, VEH_SHOWROOM_X, VEH_SHOWROOM_Y, VEH_SHOWROOM_Z + 0.45, 14.0, INVALID_PLAYER_ID, INVALID_VEHICLE_ID, 1, 0, 0
    );
    gShowroomIcon = CreateDynamicMapIcon(VEH_SHOWROOM_X, VEH_SHOWROOM_Y, VEH_SHOWROOM_Z, 55, 0, 0, 0, -1, 450.0, MAPICON_LOCAL);

    if (!Db_IsConnected()) return 0;

    mysql_tquery(gDbHandle,
        "SELECT id, model, name, category, price, trunk_slots, trunk_weight_gram FROM vehicle_catalog WHERE active=1 ORDER BY id ASC LIMIT 80",
        "OnVehCatalogLoaded", "");
    mysql_tquery(gDbHandle,
        "SELECT id, name, pos_x, pos_y, pos_z, spawn_x, spawn_y, spawn_z, spawn_a, interior, virtual_world FROM public_garages ORDER BY id ASC LIMIT 64",
        "OnPublicGaragesLoaded", "");
    mysql_tquery(gDbHandle,
        "SELECT id, name, pos_x, pos_y, pos_z, radius, price_per_pct, interior, virtual_world FROM fuel_stations ORDER BY id ASC LIMIT 32",
        "OnFuelStationsLoaded", "");
    mysql_tquery(gDbHandle,
        "SELECT id, name, rent_type, duration_sec, pos_x, pos_y, pos_z, spawn_x, spawn_y, spawn_z, spawn_a, interior, virtual_world FROM vehicle_rentals ORDER BY id ASC LIMIT 16",
        "OnVehRentalsLoaded", "");
    mysql_tquery(gDbHandle,
        "SELECT id, name, claim_fee, pos_x, pos_y, pos_z, spawn_x, spawn_y, spawn_z, spawn_a, interior, virtual_world FROM insurance_offices ORDER BY id ASC LIMIT 8",
        "OnInsuranceOfficesLoaded", "");
    return 1;
}

public OnVehCatalogLoaded()
{
    new rows = cache_num_rows();
    gVehCatalogCount = 0;
    for (new r = 0; r < rows && r < VEH_MAX_CATALOG; r++)
    {
        gVehCatalog[r][vcActive] = true;
        cache_get_value_name_int(r, "id", gVehCatalog[r][vcId]);
        cache_get_value_name_int(r, "model", gVehCatalog[r][vcModel]);
        cache_get_value_name(r, "name", gVehCatalog[r][vcName], 49);
        cache_get_value_name(r, "category", gVehCatalog[r][vcCategory], 25);
        cache_get_value_name_int(r, "price", gVehCatalog[r][vcPrice]);
        cache_get_value_name_int(r, "trunk_slots", gVehCatalog[r][vcTrunkSlots]);
        cache_get_value_name_int(r, "trunk_weight_gram", gVehCatalog[r][vcTrunkWeightGram]);
        gVehCatalogCount++;
    }
    printf("[VEH] Dimuat %d model katalog Showroom dari MariaDB.", gVehCatalogCount);
    return 1;
}

public OnPublicGaragesLoaded()
{
    new rows = cache_num_rows();
    gPublicGarageCount = 0;
    new txt[160];
    for (new r = 0; r < rows && r < VEH_MAX_GARAGES; r++)
    {
        gPublicGarages[r][pgActive] = true;
        cache_get_value_name_int(r, "id", gPublicGarages[r][pgId]);
        cache_get_value_name(r, "name", gPublicGarages[r][pgName], 65);
        cache_get_value_name_float(r, "pos_x", gPublicGarages[r][pgPosX]);
        cache_get_value_name_float(r, "pos_y", gPublicGarages[r][pgPosY]);
        cache_get_value_name_float(r, "pos_z", gPublicGarages[r][pgPosZ]);
        cache_get_value_name_float(r, "spawn_x", gPublicGarages[r][pgSpawnX]);
        cache_get_value_name_float(r, "spawn_y", gPublicGarages[r][pgSpawnY]);
        cache_get_value_name_float(r, "spawn_z", gPublicGarages[r][pgSpawnZ]);
        cache_get_value_name_float(r, "spawn_a", gPublicGarages[r][pgSpawnA]);
        cache_get_value_name_int(r, "interior", gPublicGarages[r][pgInterior]);
        cache_get_value_name_int(r, "virtual_world", gPublicGarages[r][pgVirtualWorld]);

        format(txt, sizeof(txt), "{38BDF8}[GARASI #%d]\n{F8FAFC}%s",
            gPublicGarages[r][pgId], gPublicGarages[r][pgName]);
        gPublicGarages[r][pgLabel] = CreateDynamic3DTextLabel(
            txt, 0x38BDF8FF, gPublicGarages[r][pgPosX], gPublicGarages[r][pgPosY], gPublicGarages[r][pgPosZ] + 0.45,
            14.0, INVALID_PLAYER_ID, INVALID_VEHICLE_ID, 1, gPublicGarages[r][pgVirtualWorld], gPublicGarages[r][pgInterior]);
        gPublicGarages[r][pgPickup] = CreateDynamicPickup(
            1239, 23, gPublicGarages[r][pgPosX], gPublicGarages[r][pgPosY], gPublicGarages[r][pgPosZ],
            gPublicGarages[r][pgVirtualWorld], gPublicGarages[r][pgInterior], -1, 35.0);
        gPublicGarages[r][pgIcon] = CreateDynamicMapIcon(
            gPublicGarages[r][pgPosX], gPublicGarages[r][pgPosY], gPublicGarages[r][pgPosZ],
            55, 0, gPublicGarages[r][pgVirtualWorld], gPublicGarages[r][pgInterior], -1, 320.0, MAPICON_LOCAL);
        gPublicGarageCount++;
    }
    printf("[VEH] Dimuat %d Garasi Umum Kota dari MariaDB.", gPublicGarageCount);
    return 1;
}

public OnFuelStationsLoaded()
{
    new rows = cache_num_rows();
    gFuelStationCount = 0;
    new txt[160];
    for (new r = 0; r < rows && r < VEH_MAX_SPBU; r++)
    {
        gFuelStations[r][fsActive] = true;
        cache_get_value_name_int(r, "id", gFuelStations[r][fsId]);
        cache_get_value_name(r, "name", gFuelStations[r][fsName], 65);
        cache_get_value_name_float(r, "pos_x", gFuelStations[r][fsPosX]);
        cache_get_value_name_float(r, "pos_y", gFuelStations[r][fsPosY]);
        cache_get_value_name_float(r, "pos_z", gFuelStations[r][fsPosZ]);
        cache_get_value_name_float(r, "radius", gFuelStations[r][fsRadius]);
        cache_get_value_name_int(r, "price_per_pct", gFuelStations[r][fsPricePerPct]);
        cache_get_value_name_int(r, "interior", gFuelStations[r][fsInterior]);
        cache_get_value_name_int(r, "virtual_world", gFuelStations[r][fsVirtualWorld]);

        format(txt, sizeof(txt), "{F59E0B}[%s]\n{F8FAFC}Tarif: $%d / 1%% BBM",
            gFuelStations[r][fsName], gFuelStations[r][fsPricePerPct]);
        gFuelStations[r][fsLabel] = CreateDynamic3DTextLabel(
            txt, 0xF59E0BFF, gFuelStations[r][fsPosX], gFuelStations[r][fsPosY], gFuelStations[r][fsPosZ] + 0.75,
            18.0, INVALID_PLAYER_ID, INVALID_VEHICLE_ID, 1, gFuelStations[r][fsVirtualWorld], gFuelStations[r][fsInterior]);
        gFuelStations[r][fsIcon] = CreateDynamicMapIcon(
            gFuelStations[r][fsPosX], gFuelStations[r][fsPosY], gFuelStations[r][fsPosZ],
            47, 0, gFuelStations[r][fsVirtualWorld], gFuelStations[r][fsInterior], -1, 350.0, MAPICON_LOCAL);
        gFuelStationCount++;
    }
    printf("[VEH] Dimuat %d Stasiun SPBU dari MariaDB.", gFuelStationCount);
    return 1;
}

public OnVehRentalsLoaded()
{
    new rows = cache_num_rows();
    gVehRentalCount = 0;
    new txt[160];
    for (new r = 0; r < rows && r < VEH_MAX_RENTALS; r++)
    {
        gVehRentals[r][rpActive] = true;
        cache_get_value_name_int(r, "id", gVehRentals[r][rpId]);
        cache_get_value_name(r, "name", gVehRentals[r][rpName], 65);
        cache_get_value_name_int(r, "rent_type", gVehRentals[r][rpType]);
        cache_get_value_name_int(r, "duration_sec", gVehRentals[r][rpDurationSec]);
        cache_get_value_name_float(r, "pos_x", gVehRentals[r][rpPosX]);
        cache_get_value_name_float(r, "pos_y", gVehRentals[r][rpPosY]);
        cache_get_value_name_float(r, "pos_z", gVehRentals[r][rpPosZ]);
        cache_get_value_name_float(r, "spawn_x", gVehRentals[r][rpSpawnX]);
        cache_get_value_name_float(r, "spawn_y", gVehRentals[r][rpSpawnY]);
        cache_get_value_name_float(r, "spawn_z", gVehRentals[r][rpSpawnZ]);
        cache_get_value_name_float(r, "spawn_a", gVehRentals[r][rpSpawnA]);
        cache_get_value_name_int(r, "interior", gVehRentals[r][rpInterior]);
        cache_get_value_name_int(r, "virtual_world", gVehRentals[r][rpVirtualWorld]);

        format(txt, sizeof(txt), "{22C55E}[%s]\n{F8FAFC}Sewa Motor & Sepeda (%d menit)",
            gVehRentals[r][rpName], gVehRentals[r][rpDurationSec] / 60);
        gVehRentals[r][rpLabel] = CreateDynamic3DTextLabel(
            txt, 0x22C55EFF, gVehRentals[r][rpPosX], gVehRentals[r][rpPosY], gVehRentals[r][rpPosZ] + 1.05,
            12.0, INVALID_PLAYER_ID, INVALID_VEHICLE_ID, 1, gVehRentals[r][rpVirtualWorld], gVehRentals[r][rpInterior]);
        // NPC Rental fisik (skin 171) sudah terdaftar di ox_target — tanpa pickup visual melayang.
        gVehRentals[r][rpPickup] = STREAMER_TAG_PICKUP:INVALID_STREAMER_ID;
        gVehRentals[r][rpIcon] = CreateDynamicMapIcon(
            gVehRentals[r][rpPosX], gVehRentals[r][rpPosY], gVehRentals[r][rpPosZ],
            55, 0, gVehRentals[r][rpVirtualWorld], gVehRentals[r][rpInterior], -1, 320.0, MAPICON_LOCAL);
        gVehRentalCount++;
    }
    printf("[VEH] Dimuat %d Titik Rental Kendaraan dari MariaDB.", gVehRentalCount);
    return 1;
}

public OnInsuranceOfficesLoaded()
{
    new rows = cache_num_rows();
    gInsuranceOfficeCount = 0;
    new txt[160];
    for (new r = 0; r < rows && r < VEH_MAX_INSURANCE; r++)
    {
        gInsuranceOffices[r][ioActive] = true;
        cache_get_value_name_int(r, "id", gInsuranceOffices[r][ioId]);
        cache_get_value_name(r, "name", gInsuranceOffices[r][ioName], 65);
        cache_get_value_name_int(r, "claim_fee", gInsuranceOffices[r][ioClaimFee]);
        cache_get_value_name_float(r, "pos_x", gInsuranceOffices[r][ioPosX]);
        cache_get_value_name_float(r, "pos_y", gInsuranceOffices[r][ioPosY]);
        cache_get_value_name_float(r, "pos_z", gInsuranceOffices[r][ioPosZ]);
        cache_get_value_name_float(r, "spawn_x", gInsuranceOffices[r][ioSpawnX]);
        cache_get_value_name_float(r, "spawn_y", gInsuranceOffices[r][ioSpawnY]);
        cache_get_value_name_float(r, "spawn_z", gInsuranceOffices[r][ioSpawnZ]);
        cache_get_value_name_float(r, "spawn_a", gInsuranceOffices[r][ioSpawnA]);
        cache_get_value_name_int(r, "interior", gInsuranceOffices[r][ioInterior]);
        cache_get_value_name_int(r, "virtual_world", gInsuranceOffices[r][ioVirtualWorld]);

        format(txt, sizeof(txt), "{E7C48B}[%s]\n{F8FAFC}Tebus Kendaraan Rusak ($%d)",
            gInsuranceOffices[r][ioName], gInsuranceOffices[r][ioClaimFee]);
        gInsuranceOffices[r][ioLabel] = CreateDynamic3DTextLabel(
            txt, 0xE7C48BFF, gInsuranceOffices[r][ioPosX], gInsuranceOffices[r][ioPosY], gInsuranceOffices[r][ioPosZ] + 1.05,
            12.0, INVALID_PLAYER_ID, INVALID_VEHICLE_ID, 1, gInsuranceOffices[r][ioVirtualWorld], gInsuranceOffices[r][ioInterior]);
        // NPC Asuransi fisik (skin 187) sudah terdaftar di ox_target — tanpa pickup visual melayang.
        gInsuranceOffices[r][ioPickup] = STREAMER_TAG_PICKUP:INVALID_STREAMER_ID;
        gInsuranceOffices[r][ioIcon] = CreateDynamicMapIcon(
            gInsuranceOffices[r][ioPosX], gInsuranceOffices[r][ioPosY], gInsuranceOffices[r][ioPosZ],
            52, 0, gInsuranceOffices[r][ioVirtualWorld], gInsuranceOffices[r][ioInterior], -1, 350.0, MAPICON_LOCAL);
        gInsuranceOfficeCount++;
    }
    printf("[VEH] Dimuat %d Kantor Asuransi Kendaraan dari MariaDB.", gInsuranceOfficeCount);
    return 1;
}

// =========================================================================
// 2. Pencarian Titik Terdekat (Showroom, Garasi, SPBU, Rental, Asuransi)
// =========================================================================
stock bool:VehWorld_IsNearShowroom(playerid, Float:range = 4.5)
{
    if (GetPlayerInterior(playerid) != 0 || GetPlayerVirtualWorld(playerid) != 0) return false;
    return IsPlayerInRangeOfPoint(playerid, range, VEH_SHOWROOM_X, VEH_SHOWROOM_Y, VEH_SHOWROOM_Z);
}

stock VehWorld_FindNearestGarage(playerid, Float:range = 4.5)
{
    new pint = GetPlayerInterior(playerid);
    new pvw = GetPlayerVirtualWorld(playerid);
    new bestIdx = -1;
    new Float:bestDist = range + 0.01;
    for (new i = 0; i < gPublicGarageCount; i++)
    {
        if (!gPublicGarages[i][pgActive]) continue;
        if (gPublicGarages[i][pgInterior] != pint || gPublicGarages[i][pgVirtualWorld] != pvw) continue;
        new Float:d = GetPlayerDistanceFromPoint(playerid, gPublicGarages[i][pgPosX], gPublicGarages[i][pgPosY], gPublicGarages[i][pgPosZ]);
        if (d < bestDist)
        {
            bestDist = d;
            bestIdx = i;
        }
    }
    return bestIdx;
}

stock VehWorld_GetGarageNameById(garageDbId, dest[], len)
{
    if (garageDbId > VEH_FAMILY_GARAGE_ID_OFFSET)
    {
        format(dest, len, "Garasi Gang #%d", garageDbId - VEH_FAMILY_GARAGE_ID_OFFSET);
        return 1;
    }
    if (garageDbId > VEH_PRIV_GARAGE_ID_OFFSET)
    {
        format(dest, len, "Garasi Pribadi #%d", garageDbId - VEH_PRIV_GARAGE_ID_OFFSET);
        return 1;
    }
    for (new i = 0; i < gPublicGarageCount; i++)
    {
        if (gPublicGarages[i][pgActive] && gPublicGarages[i][pgId] == garageDbId)
        {
            format(dest, len, "%s", gPublicGarages[i][pgName]);
            return 1;
        }
    }
    format(dest, len, "Garasi #%d", garageDbId);
    return 0;
}

stock VehWorld_FindNearestSpbu(playerid)
{
    new pint = GetPlayerInterior(playerid);
    new pvw = GetPlayerVirtualWorld(playerid);
    for (new i = 0; i < gFuelStationCount; i++)
    {
        if (!gFuelStations[i][fsActive]) continue;
        if (gFuelStations[i][fsInterior] != pint || gFuelStations[i][fsVirtualWorld] != pvw) continue;
        if (IsPlayerInRangeOfPoint(playerid, gFuelStations[i][fsRadius], gFuelStations[i][fsPosX], gFuelStations[i][fsPosY], gFuelStations[i][fsPosZ]))
        {
            return i;
        }
    }
    return -1;
}

stock VehWorld_FindNearestRental(playerid, Float:range = 3.5)
{
    new pint = GetPlayerInterior(playerid);
    new pvw = GetPlayerVirtualWorld(playerid);
    for (new i = 0; i < gVehRentalCount; i++)
    {
        if (!gVehRentals[i][rpActive]) continue;
        if (gVehRentals[i][rpInterior] != pint || gVehRentals[i][rpVirtualWorld] != pvw) continue;
        if (IsPlayerInRangeOfPoint(playerid, range, gVehRentals[i][rpPosX], gVehRentals[i][rpPosY], gVehRentals[i][rpPosZ]))
        {
            return i;
        }
    }
    return -1;
}

stock VehWorld_FindNearestInsurance(playerid, Float:range = 3.5)
{
    new pint = GetPlayerInterior(playerid);
    new pvw = GetPlayerVirtualWorld(playerid);
    for (new i = 0; i < gInsuranceOfficeCount; i++)
    {
        if (!gInsuranceOffices[i][ioActive]) continue;
        if (gInsuranceOffices[i][ioInterior] != pint || gInsuranceOffices[i][ioVirtualWorld] != pvw) continue;
        if (IsPlayerInRangeOfPoint(playerid, range, gInsuranceOffices[i][ioPosX], gInsuranceOffices[i][ioPosY], gInsuranceOffices[i][ioPosZ]))
        {
            return i;
        }
    }
    return -1;
}

// =========================================================================
// 3. Showroom Beli & Jual Kendaraan (Atomik via Econ_Charge / Econ_Credit)
// =========================================================================
stock bool:VehWorld_BuyFromShowroom(playerid, catalogId, color1, color2, E_ECON_WALLET:wallet)
{
    if (!VehWorld_IsNearShowroom(playerid, 6.0))
    {
        Veh_SendUiFeedback(playerid, false, "Anda harus berada di area Showroom Kota Impian.");
        return false;
    }
    if (gVehPlayer[playerid][vpTxBusy])
    {
        Veh_SendUiFeedback(playerid, false, "Transaksi kendaraan sebelumnya masih diproses.");
        return false;
    }
    if (Veh_CountOwned(playerid) >= VEH_MAX_OWNED_PER_CHAR)
    {
        Veh_SendUiFeedback(playerid, false, "Slot kendaraan pribadi Anda sudah penuh (maksimal 5 kendaraan).");
        return false;
    }

    new catIdx = -1;
    for (new i = 0; i < gVehCatalogCount; i++)
    {
        if (gVehCatalog[i][vcActive] && gVehCatalog[i][vcId] == catalogId)
        {
            catIdx = i;
            break;
        }
    }
    if (catIdx == -1)
    {
        Veh_SendUiFeedback(playerid, false, "Model kendaraan tidak ditemukan pada katalog Showroom.");
        return false;
    }

    new price = gVehCatalog[catIdx][vcPrice];
    if (wallet == ECON_WALLET_CASH && gPlayer[playerid][pCash] < price)
    {
        Veh_SendUiFeedback(playerid, false, "Uang tunai Anda tidak mencukupi untuk membeli kendaraan ini.");
        return false;
    }
    if (wallet == ECON_WALLET_BANK && gPlayer[playerid][pBank] < price)
    {
        Veh_SendUiFeedback(playerid, false, "Saldo bank Anda tidak mencukupi untuk membeli kendaraan ini.");
        return false;
    }

    if (color1 < 0 || color1 > 255) color1 = 1;
    if (color2 < 0 || color2 > 255) color2 = color1;

    new pIdx = VehWorld_AllocPendingBuy();
    if (pIdx == -1)
    {
        Veh_SendUiFeedback(playerid, false, "Antrean transaksi Showroom penuh sesaat. Coba lagi.");
        return false;
    }

    gVehPendingBuy[pIdx][pbUsed] = true;
    gVehPendingBuy[pIdx][pbCharId] = gPlayer[playerid][pCharId];
    gVehPendingBuy[pIdx][pbModel] = gVehCatalog[catIdx][vcModel];
    gVehPendingBuy[pIdx][pbColor1] = color1;
    gVehPendingBuy[pIdx][pbColor2] = color2;
    gVehPendingBuy[pIdx][pbPrice] = price;
    gVehPendingBuy[pIdx][pbTrunkSlots] = gVehCatalog[catIdx][vcTrunkSlots];
    gVehPendingBuy[pIdx][pbTrunkWeight] = gVehCatalog[catIdx][vcTrunkWeightGram];
    format(gVehPendingBuy[pIdx][pbName], 49, "%s", gVehCatalog[catIdx][vcName]);

    new note[64];
    format(note, sizeof(note), "Beli %s di Showroom", gVehCatalog[catIdx][vcName]);
    gVehPlayer[playerid][vpTxBusy] = true;

    if (!Econ_Charge(playerid, wallet, price, "veh_buy", "Showroom Kota Impian", note, "OnVehShowroomBuyPaid", pIdx))
    {
        gVehPendingBuy[pIdx][pbUsed] = false;
        gVehPlayer[playerid][vpTxBusy] = false;
        Veh_SendUiFeedback(playerid, false, "Gagal memulai transaksi pembayaran. Pastikan tidak ada transaksi lain berjalan.");
        return false;
    }
    return true;
}

public OnVehShowroomBuyPaid(charId, playerid, bool:ok, pendingIdx)
{
    if (pendingIdx < 0 || pendingIdx >= VEH_MAX_PENDING_BUY || !gVehPendingBuy[pendingIdx][pbUsed])
    {
        if (playerid != INVALID_PLAYER_ID && IsPlayerConnected(playerid)) gVehPlayer[playerid][vpTxBusy] = false;
        return 1;
    }

    new model = gVehPendingBuy[pendingIdx][pbModel];
    new color1 = gVehPendingBuy[pendingIdx][pbColor1];
    new color2 = gVehPendingBuy[pendingIdx][pbColor2];
    new price = gVehPendingBuy[pendingIdx][pbPrice];
    new tSlots = gVehPendingBuy[pendingIdx][pbTrunkSlots];
    new tWeight = gVehPendingBuy[pendingIdx][pbTrunkWeight];
    new vName[49];
    format(vName, sizeof(vName), "%s", gVehPendingBuy[pendingIdx][pbName]);
    gVehPendingBuy[pendingIdx][pbUsed] = false;

    if (!ok)
    {
        if (playerid != INVALID_PLAYER_ID && IsPlayerConnected(playerid))
        {
            gVehPlayer[playerid][vpTxBusy] = false;
            Veh_SendUiFeedback(playerid, false, "Pembayaran Showroom ditolak (saldo kurang atau transaksi sibuk).");
        }
        return 1;
    }

    // Pembayaran SUKSES: WAJIB simpan kendaraan ke DB memakai charId meski pemain sempat offline!
    new bool:isOnline = (playerid != INVALID_PLAYER_ID && IsPlayerConnected(playerid) && gPlayer[playerid][pCharId] == charId);
    new q[768];
    if (isOnline)
    {
        mysql_format(gDbHandle, q, sizeof(q),
            "INSERT INTO vehicles (owner_char_id, model, name, plate, color1, color2, fuel, health, pos_x, pos_y, pos_z, pos_a, interior, virtual_world, locked, parked_garage_id, in_insurance, insurance_slots, purchase_price, trunk_slots, trunk_weight_gram) " \
            "VALUES (%d, %d, '%e', 'KI-NEW', %d, %d, 100, 1000.0, %f, %f, %f, %f, 0, 0, 0, NULL, 0, 3, %d, %d, %d)",
            charId, model, vName, color1, color2,
            VEH_SHOWROOM_SPAWN_X, VEH_SHOWROOM_SPAWN_Y, VEH_SHOWROOM_SPAWN_Z, VEH_SHOWROOM_SPAWN_A,
            price, tSlots, tWeight
        );
    }
    else
    {
        // Bila pemain sempat putus sesudah bayar, simpan aman di Garasi Dealer (#34) agar tidak hilang
        mysql_format(gDbHandle, q, sizeof(q),
            "INSERT INTO vehicles (owner_char_id, model, name, plate, color1, color2, fuel, health, pos_x, pos_y, pos_z, pos_a, interior, virtual_world, locked, parked_garage_id, in_insurance, insurance_slots, purchase_price, trunk_slots, trunk_weight_gram) " \
            "VALUES (%d, %d, '%e', 'KI-NEW', %d, %d, 100, 1000.0, %f, %f, %f, %f, 0, 0, 0, 34, 0, 3, %d, %d, %d)",
            charId, model, vName, color1, color2,
            VEH_SHOWROOM_SPAWN_X, VEH_SHOWROOM_SPAWN_Y, VEH_SHOWROOM_SPAWN_Z, VEH_SHOWROOM_SPAWN_A,
            price, tSlots, tWeight
        );
    }
    mysql_tquery(gDbHandle, q, "OnVehInsertedToDb", "iiiiiiis", charId, model, color1, color2, price, tSlots, tWeight, vName);
    return 1;
}

public OnVehInsertedToDb(charId, model, color1, color2, price, trunkSlots, trunkWeight, const name[])
{
    new dbId = cache_insert_id();
    if (dbId <= 0)
    {
        new livePid = Econ_FindOnlineByCharId(charId);
        if (livePid != INVALID_PLAYER_ID)
        {
            gVehPlayer[livePid][vpTxBusy] = false;
            Veh_SendUiFeedback(livePid, false, "Gagal mencatat kendaraan baru di database.");
        }
        return 1;
    }

    new plate[17];
    format(plate, sizeof(plate), "KI-%04d", dbId % 10000);
    new q[192];
    mysql_format(gDbHandle, q, sizeof(q), "UPDATE vehicles SET plate='%e' WHERE id=%d", plate, dbId);
    mysql_tquery(gDbHandle, q);

    new livePid = Econ_FindOnlineByCharId(charId);
    if (livePid == INVALID_PLAYER_ID)
    {
        return 1;
    }

    gVehPlayer[livePid][vpTxBusy] = false;
    new slot = Veh_FindFreeOwnedSlot(livePid);
    if (slot != -1)
    {
        gPlayerOwnedVeh[livePid][slot][ovUsed] = true;
        gPlayerOwnedVeh[livePid][slot][ovDbId] = dbId;
        gPlayerOwnedVeh[livePid][slot][ovModel] = model;
        format(gPlayerOwnedVeh[livePid][slot][ovName], 49, "%s", name);
        format(gPlayerOwnedVeh[livePid][slot][ovPlate], 17, "%s", plate);
        format(gPlayerOwnedVeh[livePid][slot][ovPlateExpires], 32, "Permanen");
        gPlayerOwnedVeh[livePid][slot][ovColor1] = color1;
        gPlayerOwnedVeh[livePid][slot][ovColor2] = color2;
        gPlayerOwnedVeh[livePid][slot][ovPaintjob] = 3;
        gPlayerOwnedVeh[livePid][slot][ovNeonColor] = 0;
        gPlayerOwnedVeh[livePid][slot][ovEngineUpgrade] = 0;
        gPlayerOwnedVeh[livePid][slot][ovBodyUpgrade] = 0;
        for (new m = 0; m < VEH_MOD_SLOTS; m++) gPlayerOwnedVeh[livePid][slot][ovMods][m] = 0;
        gPlayerOwnedVeh[livePid][slot][ovFuel] = 100;
        gPlayerOwnedVeh[livePid][slot][ovHealth] = 1000.0;
        gPlayerOwnedVeh[livePid][slot][ovPosX] = VEH_SHOWROOM_SPAWN_X;
        gPlayerOwnedVeh[livePid][slot][ovPosY] = VEH_SHOWROOM_SPAWN_Y;
        gPlayerOwnedVeh[livePid][slot][ovPosZ] = VEH_SHOWROOM_SPAWN_Z;
        gPlayerOwnedVeh[livePid][slot][ovPosA] = VEH_SHOWROOM_SPAWN_A;
        gPlayerOwnedVeh[livePid][slot][ovInterior] = 0;
        gPlayerOwnedVeh[livePid][slot][ovVirtualWorld] = 0;
        gPlayerOwnedVeh[livePid][slot][ovLocked] = false;
        gPlayerOwnedVeh[livePid][slot][ovParkedGarageId] = 0;
        gPlayerOwnedVeh[livePid][slot][ovInInsurance] = false;
        gPlayerOwnedVeh[livePid][slot][ovInsuranceSlots] = 3;
        gPlayerOwnedVeh[livePid][slot][ovImpounded] = false;
        gPlayerOwnedVeh[livePid][slot][ovImpoundReason][0] = '\0';
        gPlayerOwnedVeh[livePid][slot][ovImpoundFee] = 0;
        gPlayerOwnedVeh[livePid][slot][ovPurchasePrice] = price;
        gPlayerOwnedVeh[livePid][slot][ovTrunkSlots] = trunkSlots;
        gPlayerOwnedVeh[livePid][slot][ovTrunkWeightGram] = trunkWeight;
        gPlayerOwnedVeh[livePid][slot][ovSampVehId] = INVALID_VEHICLE_ID;

        new vid = Veh_SpawnOwnedSlot(livePid, slot, VEH_SHOWROOM_SPAWN_X, VEH_SHOWROOM_SPAWN_Y, VEH_SHOWROOM_SPAWN_Z, VEH_SHOWROOM_SPAWN_A, 0, 0);
        if (vid != INVALID_VEHICLE_ID)
        {
            CefBridge_CloseVehicle(livePid);
            PutPlayerInVehicle(livePid, vid, 0);
            Hud_SyncPlayer(livePid, true);
        }
    }

    new msg[160];
    format(msg, sizeof(msg), "Selamat! Anda membeli %s (Plat %s) seharga $%d. Tekan CTRL Kiri atau /en untuk menyalakan mesin.", name, plate, price);
    Hud_Notify(livePid, "success", "Showroom Kota Impian", msg, 6000);
    return 1;
}

stock bool:VehWorld_SellOwnedToState(playerid, vehDbId)
{
    if (!VehWorld_IsNearShowroom(playerid, 8.0))
    {
        Veh_SendUiFeedback(playerid, false, "Penjualan kendaraan ke negara hanya dapat dilakukan di area Showroom.");
        return false;
    }
    if (gVehPlayer[playerid][vpTxBusy])
    {
        Veh_SendUiFeedback(playerid, false, "Tunggu transaksi kendaraan sebelumnya selesai.");
        return false;
    }
    new slot = Veh_FindOwnedSlotByDbId(playerid, vehDbId);
    if (slot == -1)
    {
        Veh_SendUiFeedback(playerid, false, "Kendaraan tidak ditemukan di daftar milik Anda.");
        return false;
    }
    if (gPlayerOwnedVeh[playerid][slot][ovInInsurance])
    {
        Veh_SendUiFeedback(playerid, false, "Tebus kendaraan dari asuransi terlebih dahulu sebelum menjualnya.");
        return false;
    }
    if (gPlayerOwnedVeh[playerid][slot][ovImpounded])
    {
        Veh_SendUiFeedback(playerid, false, "Tebus kendaraan dari Impound SAPD terlebih dahulu sebelum menjualnya.");
        return false;
    }

    new refund = (gPlayerOwnedVeh[playerid][slot][ovPurchasePrice] * VEH_SELL_REFUND_PCT) / 100;
    if (refund < 50) refund = 50;

    new vName[49];
    format(vName, sizeof(vName), "%s", gPlayerOwnedVeh[playerid][slot][ovName]);

    // Hapus fisik & tandai slot kosong lebih dulu agar mustahil jual ganda
    new vid = gPlayerOwnedVeh[playerid][slot][ovSampVehId];
    if (vid != INVALID_VEHICLE_ID && vid > 0 && vid < MAX_VEHICLES && IsValidVehicle(vid))
    {
        DestroyVehicle(vid);
        Veh_ClearRuntime(vid);
    }
    gPlayerOwnedVeh[playerid][slot][ovUsed] = false;
    gPlayerOwnedVeh[playerid][slot][ovSampVehId] = INVALID_VEHICLE_ID;
    gVehPlayer[playerid][vpTxBusy] = true;

    // Soft-sell UPDATE (0 DELETE) -> setelah DB memastikan 1 baris terubah, baru Econ_Credit!
    new q[256];
    mysql_format(gDbHandle, q, sizeof(q),
        "UPDATE vehicles SET sold_at=NOW(), parked_garage_id=NULL, in_insurance=0 WHERE id=%d AND owner_char_id=%d AND sold_at IS NULL",
        vehDbId, gPlayer[playerid][pCharId]);
    mysql_tquery(gDbHandle, q, "OnVehSellDbMarked", "iiiis", playerid, gVehPlayer[playerid][vpSessionSeq], vehDbId, refund, vName);
    return true;
}

public OnVehSellDbMarked(playerid, seq, dbId, refund, const vehName[])
{
    if (playerid < 0 || playerid >= MAX_PLAYERS || !IsPlayerConnected(playerid) || gVehPlayer[playerid][vpSessionSeq] != seq)
    {
        return 1;
    }
    if (cache_affected_rows() <= 0)
    {
        gVehPlayer[playerid][vpTxBusy] = false;
        Veh_SendUiFeedback(playerid, false, "Kendaraan sudah terjual atau tidak valid.");
        Veh_LoadPlayerOwned(playerid);
        return 1;
    }

    new note[64];
    format(note, sizeof(note), "Jual %s (#%d) ke Showroom", vehName, dbId);
    if (!Econ_Credit(playerid, ECON_WALLET_BANK, refund, "veh_sell", "Showroom Kota Impian", note, "OnVehSellCredited", refund))
    {
        gVehPlayer[playerid][vpTxBusy] = false;
        Hud_Notify(playerid, "warning", "Penjualan Kendaraan", "Kendaraan dijual; silakan lapor staf jika dana bank belum masuk.", 5000);
        return 1;
    }
    return 1;
}

public OnVehSellCredited(charId, playerid, bool:ok, refund)
{
    #pragma unused charId
    if (playerid == INVALID_PLAYER_ID || !IsPlayerConnected(playerid)) return 1;
    gVehPlayer[playerid][vpTxBusy] = false;
    if (ok)
    {
        new msg[128];
        format(msg, sizeof(msg), "Kendaraan berhasil dijual ke negara. Dana $%d masuk ke rekening Bank Anda.", refund);
        Veh_SendUiFeedback(playerid, true, msg);
        Hud_Notify(playerid, "success", "Penjualan Showroom", msg, 5000);
        Veh_SendUiState(playerid);
    }
    else
    {
        Veh_SendUiFeedback(playerid, false, "Gagal mengkredit dana penjualan ke rekening bank.");
    }
    return 1;
}

// =========================================================================
// 4. 36 Garasi Umum Kota (Simpan & Keluarkan Kendaraan)
// =========================================================================
stock bool:VehWorld_StoreInGarage(playerid, garageIdx, vehDbId = 0, bool:fromUi = false)
{
    if (garageIdx < 0 || garageIdx >= gPublicGarageCount || !gPublicGarages[garageIdx][pgActive])
    {
        if (fromUi) Veh_SendUiFeedback(playerid, false, "Anda tidak berada di titik Garasi Umum.");
        return false;
    }

    new targetSlot = -1;
    if (vehDbId > 0)
    {
        targetSlot = Veh_FindOwnedSlotByDbId(playerid, vehDbId);
    }
    else if (GetPlayerState(playerid) == PLAYER_STATE_DRIVER)
    {
        new curVid = GetPlayerVehicleID(playerid);
        targetSlot = Veh_FindOwnedSlotBySampId(playerid, curVid);
    }
    else
    {
        new nearVid = Veh_FindNearestControllable(playerid, 12.0);
        if (nearVid != INVALID_VEHICLE_ID && gVehRuntime[nearVid][vrType] == VEH_TYPE_OWNED)
        {
            targetSlot = Veh_FindOwnedSlotBySampId(playerid, nearVid);
        }
    }

    if (targetSlot == -1 || !gPlayerOwnedVeh[playerid][targetSlot][ovUsed])
    {
        if (fromUi) Veh_SendUiFeedback(playerid, false, "Tidak ada kendaraan pribadi Anda di dekat garasi ini.");
        else Hud_Notify(playerid, "warning", "Garasi", "Kendarai atau dekatkan kendaraan milik Anda ke titik garasi.", 3800);
        return false;
    }

    new vid = gPlayerOwnedVeh[playerid][targetSlot][ovSampVehId];
    if (vid == INVALID_VEHICLE_ID || vid <= 0 || vid >= MAX_VEHICLES || !IsValidVehicle(vid))
    {
        if (fromUi) Veh_SendUiFeedback(playerid, false, "Kendaraan tersebut sudah berada di garasi atau asuransi.");
        return false;
    }

    new Float:gx = gPublicGarages[garageIdx][pgPosX];
    new Float:gy = gPublicGarages[garageIdx][pgPosY];
    new Float:gz = gPublicGarages[garageIdx][pgPosZ];
    if (GetVehicleDistanceFromPoint(vid, gx, gy, gz) > 15.0)
    {
        if (fromUi) Veh_SendUiFeedback(playerid, false, "Kendaraan terlalu jauh dari titik garasi (maksimal 15 meter).");
        else Hud_Notify(playerid, "warning", "Garasi", "Dekatkan kendaraan ke titik garasi (maksimal 15 meter).", 3600);
        return false;
    }

    new Float:hp = 1000.0;
    GetVehicleHealth(vid, hp);
    if (hp < 250.0) hp = 250.0;
    new fuel = gVehRuntime[vid][vrFuel];
    new dbId = gPlayerOwnedVeh[playerid][targetSlot][ovDbId];
    new gDbId = gPublicGarages[garageIdx][pgId];

    // Turunkan penumpang terlebih dahulu
    for (new idx = 0; idx < gConnectedCount; idx++)
    {
        new p = gConnectedPlayers[idx];
        if (IsPlayerConnected(p) && IsPlayerInVehicle(p, vid))
        {
            RemovePlayerFromVehicle(p);
        }
    }

    DestroyVehicle(vid);
    Veh_ClearRuntime(vid);

    gPlayerOwnedVeh[playerid][targetSlot][ovSampVehId] = INVALID_VEHICLE_ID;
    gPlayerOwnedVeh[playerid][targetSlot][ovParkedGarageId] = gDbId;
    gPlayerOwnedVeh[playerid][targetSlot][ovFuel] = fuel;
    gPlayerOwnedVeh[playerid][targetSlot][ovHealth] = hp;

    if (Db_IsConnected())
    {
        new q[256];
        mysql_format(gDbHandle, q, sizeof(q),
            "UPDATE vehicles SET parked_garage_id=%d, fuel=%d, health=%f WHERE id=%d AND owner_char_id=%d AND sold_at IS NULL",
            gDbId, fuel, hp, dbId, gPlayer[playerid][pCharId]);
        mysql_tquery(gDbHandle, q);
    }

    new msg[144];
    format(msg, sizeof(msg), "%s [%s] berhasil disimpan di %s.",
        gPlayerOwnedVeh[playerid][targetSlot][ovName],
        gPlayerOwnedVeh[playerid][targetSlot][ovPlate],
        gPublicGarages[garageIdx][pgName]);
    if (fromUi)
    {
        Veh_SendUiFeedback(playerid, true, msg);
        Veh_SendUiState(playerid);
    }
    Hud_Notify(playerid, "success", "Garasi Kota", msg, 4200);
    return true;
}

stock bool:VehWorld_TakeFromGarage(playerid, garageIdx, vehDbId)
{
    if (garageIdx < 0 || garageIdx >= gPublicGarageCount || !gPublicGarages[garageIdx][pgActive])
    {
        Veh_SendUiFeedback(playerid, false, "Anda tidak berada di titik Garasi Umum.");
        return false;
    }
    new slot = Veh_FindOwnedSlotByDbId(playerid, vehDbId);
    if (slot == -1)
    {
        Veh_SendUiFeedback(playerid, false, "Kendaraan tidak ditemukan di daftar milik Anda.");
        return false;
    }
    if (gPlayerOwnedVeh[playerid][slot][ovInInsurance])
    {
        Veh_SendUiFeedback(playerid, false, "Kendaraan ini berada di Kantor Asuransi (/asuransi).");
        return false;
    }
    if (gPlayerOwnedVeh[playerid][slot][ovImpounded])
    {
        Veh_SendUiFeedback(playerid, false, "Kendaraan ini sedang disita (Impound SAPD). Tebus di Loket Impound Kantor Polisi.");
        return false;
    }
    if (gPlayerOwnedVeh[playerid][slot][ovSampVehId] != INVALID_VEHICLE_ID && IsValidVehicle(gPlayerOwnedVeh[playerid][slot][ovSampVehId]))
    {
        Veh_SendUiFeedback(playerid, false, "Kendaraan ini sedang aktif di jalan (bukan di dalam garasi).");
        return false;
    }

    // Validasi per-garasi: kendaraan hanya boleh diambil di garasi tempat terakhir disimpan
    // Data legacy (parked_garage_id = 0 / NULL saat tidak spawned) diarahkan ke Garasi #1
    new curGarageDbId = gPublicGarages[garageIdx][pgId];
    new parkedGid = (gPlayerOwnedVeh[playerid][slot][ovParkedGarageId] > 0)
        ? gPlayerOwnedVeh[playerid][slot][ovParkedGarageId]
        : 1;
    if (parkedGid != curGarageDbId)
    {
        new storedName[64], errMsg[144];
        VehWorld_GetGarageNameById(parkedGid, storedName, sizeof(storedName));
        format(errMsg, sizeof(errMsg), "Kendaraan ini tersimpan di %s, bukan di garasi ini.", storedName);
        Veh_SendUiFeedback(playerid, false, errMsg);
        Hud_Notify(playerid, "warning", "Garasi Kota", errMsg, 4200);
        return false;
    }

    new vid = Veh_SpawnOwnedSlot(
        playerid, slot,
        gPublicGarages[garageIdx][pgSpawnX],
        gPublicGarages[garageIdx][pgSpawnY],
        gPublicGarages[garageIdx][pgSpawnZ],
        gPublicGarages[garageIdx][pgSpawnA],
        gPublicGarages[garageIdx][pgInterior],
        gPublicGarages[garageIdx][pgVirtualWorld]
    );
    if (vid == INVALID_VEHICLE_ID)
    {
        Veh_SendUiFeedback(playerid, false, "Gagal mengeluarkan kendaraan (batas slot server tercapai).");
        return false;
    }

    gPlayerOwnedVeh[playerid][slot][ovParkedGarageId] = 0;
    if (Db_IsConnected())
    {
        new q[384];
        mysql_format(gDbHandle, q, sizeof(q),
            "UPDATE vehicles SET parked_garage_id=NULL, pos_x=%f, pos_y=%f, pos_z=%f, pos_a=%f, interior=%d, virtual_world=%d WHERE id=%d AND owner_char_id=%d AND sold_at IS NULL",
            gPublicGarages[garageIdx][pgSpawnX], gPublicGarages[garageIdx][pgSpawnY],
            gPublicGarages[garageIdx][pgSpawnZ], gPublicGarages[garageIdx][pgSpawnA],
            gPublicGarages[garageIdx][pgInterior], gPublicGarages[garageIdx][pgVirtualWorld],
            vehDbId, gPlayer[playerid][pCharId]);
        mysql_tquery(gDbHandle, q);
    }

    CefBridge_CloseVehicle(playerid);
    PutPlayerInVehicle(playerid, vid, 0);
    Hud_SyncPlayer(playerid, true);

    new msg[144];
    format(msg, sizeof(msg), "%s [%s] dikeluarkan dari %s.",
        gPlayerOwnedVeh[playerid][slot][ovName],
        gPlayerOwnedVeh[playerid][slot][ovPlate],
        gPublicGarages[garageIdx][pgName]);
    Hud_Notify(playerid, "success", "Garasi Kota", msg, 4200);
    return true;
}

stock bool:VehWorld_StoreInPrivateGarage(playerid, vehDbId)
{
    new pgDbId = gVehPlayer[playerid][vpOpenPrivGarageId];
    if (pgDbId <= 0)
    {
        Veh_SendUiFeedback(playerid, false, "Sesi Garasi Pribadi tidak valid.");
        return false;
    }

    new targetSlot = Veh_FindOwnedSlotByDbId(playerid, vehDbId);
    if (targetSlot == -1 || !gPlayerOwnedVeh[playerid][targetSlot][ovUsed])
    {
        Veh_SendUiFeedback(playerid, false, "Kendaraan tidak ditemukan di daftar milik Anda.");
        return false;
    }
    new vid = gPlayerOwnedVeh[playerid][targetSlot][ovSampVehId];
    if (vid == INVALID_VEHICLE_ID || vid <= 0 || vid >= MAX_VEHICLES || !IsValidVehicle(vid))
    {
        Veh_SendUiFeedback(playerid, false, "Kendaraan tersebut sudah berada di garasi atau asuransi.");
        return false;
    }

    new Float:gx = gVehPlayer[playerid][vpOpenPrivGaragePosX];
    new Float:gy = gVehPlayer[playerid][vpOpenPrivGaragePosY];
    new Float:gz = gVehPlayer[playerid][vpOpenPrivGaragePosZ];
    if (GetVehicleDistanceFromPoint(vid, gx, gy, gz) > 18.0)
    {
        Veh_SendUiFeedback(playerid, false, "Kendaraan terlalu jauh dari titik Garasi Pribadi (maksimal 18 meter).");
        return false;
    }

    new off = (gVehPlayer[playerid][vpOpenPrivGarageOffset] > 0) ? gVehPlayer[playerid][vpOpenPrivGarageOffset] : VEH_PRIV_GARAGE_ID_OFFSET;
    new curGid = off + pgDbId;
    new maxVeh = gVehPlayer[playerid][vpOpenPrivGarageMaxVeh];
    if (maxVeh < 1) maxVeh = 1;
    new storedCnt = 0;
    for (new s = 0; s < VEH_MAX_OWNED_PER_CHAR; s++)
    {
        if (!gPlayerOwnedVeh[playerid][s][ovUsed] || gPlayerOwnedVeh[playerid][s][ovInInsurance]) continue;
        if (gPlayerOwnedVeh[playerid][s][ovSampVehId] != INVALID_VEHICLE_ID && IsValidVehicle(gPlayerOwnedVeh[playerid][s][ovSampVehId])) continue;
        if (gPlayerOwnedVeh[playerid][s][ovParkedGarageId] == curGid) storedCnt++;
    }
    if (storedCnt >= maxVeh)
    {
        Veh_SendUiFeedback(playerid, false, "Kapasitas slot Garasi Pribadi ini sudah penuh.");
        return false;
    }

    new Float:hp = 1000.0;
    GetVehicleHealth(vid, hp);
    if (hp < 250.0) hp = 250.0;
    new fuel = gVehRuntime[vid][vrFuel];

    for (new idx = 0; idx < gConnectedCount; idx++)
    {
        new p = gConnectedPlayers[idx];
        if (IsPlayerConnected(p) && IsPlayerInVehicle(p, vid))
        {
            RemovePlayerFromVehicle(p);
        }
    }

    DestroyVehicle(vid);
    Veh_ClearRuntime(vid);

    gPlayerOwnedVeh[playerid][targetSlot][ovSampVehId] = INVALID_VEHICLE_ID;
    gPlayerOwnedVeh[playerid][targetSlot][ovParkedGarageId] = curGid;
    gPlayerOwnedVeh[playerid][targetSlot][ovFuel] = fuel;
    gPlayerOwnedVeh[playerid][targetSlot][ovHealth] = hp;

    if (Db_IsConnected())
    {
        new q[256];
        mysql_format(gDbHandle, q, sizeof(q),
            "UPDATE vehicles SET parked_garage_id=%d, fuel=%d, health=%f WHERE id=%d AND owner_char_id=%d AND sold_at IS NULL",
            curGid, fuel, hp, vehDbId, gPlayer[playerid][pCharId]);
        mysql_tquery(gDbHandle, q);
    }

    new msg[160];
    format(msg, sizeof(msg), "%s [%s] berhasil disimpan di %s.",
        gPlayerOwnedVeh[playerid][targetSlot][ovName],
        gPlayerOwnedVeh[playerid][targetSlot][ovPlate],
        gVehPlayer[playerid][vpOpenPrivGarageName]);
    Veh_SendUiFeedback(playerid, true, msg);
    Hud_Notify(playerid, "success", "Garasi Pribadi", msg, 4200);
    return true;
}

stock bool:VehWorld_TakeFromPrivateGarage(playerid, vehDbId)
{
    new pgDbId = gVehPlayer[playerid][vpOpenPrivGarageId];
    if (pgDbId <= 0)
    {
        Veh_SendUiFeedback(playerid, false, "Sesi Garasi Pribadi tidak valid.");
        return false;
    }
    new slot = Veh_FindOwnedSlotByDbId(playerid, vehDbId);
    if (slot == -1)
    {
        Veh_SendUiFeedback(playerid, false, "Kendaraan tidak ditemukan di daftar milik Anda.");
        return false;
    }
    if (gPlayerOwnedVeh[playerid][slot][ovInInsurance])
    {
        Veh_SendUiFeedback(playerid, false, "Kendaraan ini berada di Kantor Asuransi (/asuransi).");
        return false;
    }
    if (gPlayerOwnedVeh[playerid][slot][ovImpounded])
    {
        Veh_SendUiFeedback(playerid, false, "Kendaraan ini sedang disita (Impound SAPD). Tebus di Loket Impound Kantor Polisi.");
        return false;
    }
    if (gPlayerOwnedVeh[playerid][slot][ovSampVehId] != INVALID_VEHICLE_ID && IsValidVehicle(gPlayerOwnedVeh[playerid][slot][ovSampVehId]))
    {
        Veh_SendUiFeedback(playerid, false, "Kendaraan ini sedang aktif di jalan.");
        return false;
    }

    new off = (gVehPlayer[playerid][vpOpenPrivGarageOffset] > 0) ? gVehPlayer[playerid][vpOpenPrivGarageOffset] : VEH_PRIV_GARAGE_ID_OFFSET;
    new curGid = off + pgDbId;
    if (gPlayerOwnedVeh[playerid][slot][ovParkedGarageId] != curGid)
    {
        new storedName[64], errMsg[144];
        new parkedGid = (gPlayerOwnedVeh[playerid][slot][ovParkedGarageId] > 0) ? gPlayerOwnedVeh[playerid][slot][ovParkedGarageId] : 1;
        VehWorld_GetGarageNameById(parkedGid, storedName, sizeof(storedName));
        format(errMsg, sizeof(errMsg), "Kendaraan ini tersimpan di %s, bukan di Garasi Pribadi ini.", storedName);
        Veh_SendUiFeedback(playerid, false, errMsg);
        return false;
    }

    new vid = Veh_SpawnOwnedSlot(
        playerid, slot,
        gVehPlayer[playerid][vpOpenPrivGarageSpawnX],
        gVehPlayer[playerid][vpOpenPrivGarageSpawnY],
        gVehPlayer[playerid][vpOpenPrivGarageSpawnZ],
        gVehPlayer[playerid][vpOpenPrivGarageSpawnA],
        gVehPlayer[playerid][vpOpenPrivGarageInt],
        gVehPlayer[playerid][vpOpenPrivGarageVw]
    );
    if (vid == INVALID_VEHICLE_ID)
    {
        Veh_SendUiFeedback(playerid, false, "Gagal mengeluarkan kendaraan (batas slot server tercapai).");
        return false;
    }

    gPlayerOwnedVeh[playerid][slot][ovParkedGarageId] = 0;
    if (Db_IsConnected())
    {
        new q[384];
        mysql_format(gDbHandle, q, sizeof(q),
            "UPDATE vehicles SET parked_garage_id=NULL, pos_x=%f, pos_y=%f, pos_z=%f, pos_a=%f, interior=%d, virtual_world=%d WHERE id=%d AND owner_char_id=%d AND sold_at IS NULL",
            gVehPlayer[playerid][vpOpenPrivGarageSpawnX], gVehPlayer[playerid][vpOpenPrivGarageSpawnY],
            gVehPlayer[playerid][vpOpenPrivGarageSpawnZ], gVehPlayer[playerid][vpOpenPrivGarageSpawnA],
            gVehPlayer[playerid][vpOpenPrivGarageInt], gVehPlayer[playerid][vpOpenPrivGarageVw],
            vehDbId, gPlayer[playerid][pCharId]);
        mysql_tquery(gDbHandle, q);
    }

    CefBridge_CloseVehicle(playerid);
    PutPlayerInVehicle(playerid, vid, 0);
    Hud_SyncPlayer(playerid, true);

    new msg[160];
    format(msg, sizeof(msg), "%s [%s] dikeluarkan dari %s.",
        gPlayerOwnedVeh[playerid][slot][ovName],
        gPlayerOwnedVeh[playerid][slot][ovPlate],
        gVehPlayer[playerid][vpOpenPrivGarageName]);
    Hud_Notify(playerid, "success", "Garasi Pribadi", msg, 4200);
    return true;
}

// =========================================================================
// 5. SPBU / Bahan Bakar (Konsumsi Per-Detik & Isi BBM Atomik via Econ_Charge)
// =========================================================================
stock VehWorld_FuelAndRentalSecondTick()
{
    // Iterasi terpadat O(kendaraan aktif) agar bebas lonjakan tick/long-callback
    for (new i = gActiveVehCount - 1; i >= 0; i--)
    {
        new v = gActiveVehIds[i];
        if (v <= 0 || v >= MAX_VEHICLES || !gVehRuntime[v][vrActive] || !IsValidVehicle(v))
        {
            Veh_ClearRuntime(v);
            continue;
        }

        // Hitung mundur masa sewa kendaraan rental (tanpa gettime())
        if (gVehRuntime[v][vrType] == VEH_TYPE_RENTAL && gVehRuntime[v][vrRentalSecLeft] > 0)
        {
            gVehRuntime[v][vrRentalSecLeft]--;
            if (gVehRuntime[v][vrRentalSecLeft] == 300)
            {
                new pid = gVehRuntime[v][vrOwnerPid];
                if (pid >= 0 && pid < MAX_PLAYERS && IsPlayerConnected(pid))
                {
                    Hud_Notify(pid, "warning", "Rental Kendaraan", "Sisa waktu sewa kendaraan Anda tinggal 5 menit.", 4500);
                }
            }
            else if (gVehRuntime[v][vrRentalSecLeft] <= 0)
            {
                new pid = gVehRuntime[v][vrOwnerPid];
                for (new idx = 0; idx < gConnectedCount; idx++)
                {
                    new p = gConnectedPlayers[idx];
                    if (IsPlayerConnected(p) && IsPlayerInVehicle(p, v))
                    {
                        RemovePlayerFromVehicle(p);
                    }
                }
                if (pid >= 0 && pid < MAX_PLAYERS && IsPlayerConnected(pid))
                {
                    Hud_Notify(pid, "info", "Rental Berakhir", "Masa sewa kendaraan rental telah selesai dan dikembalikan.", 4800);
                }
                DestroyVehicle(v);
                Veh_ClearRuntime(v);
                continue;
            }
        }

        // Konsumsi BBM untuk kendaraan bermesin yang menyala
        if (gVehRuntime[v][vrEngine] && !Veh_IsBicycle(gVehRuntime[v][vrModel]) && gVehRuntime[v][vrFuel] > 0)
        {
            new Float:vx, Float:vy, Float:vz;
            GetVehicleVelocity(v, vx, vy, vz);
            new speedKmh = floatround(floatsqroot((vx * vx) + (vy * vy) + (vz * vz)) * 180.0);
            new drainStep = (speedKmh > 60) ? 5 : ((speedKmh > 10) ? 3 : 1);
            gVehRuntime[v][vrFuelAccum] += drainStep;

            if (gVehRuntime[v][vrFuelAccum] >= 60)
            {
                gVehRuntime[v][vrFuelAccum] -= 60;
                gVehRuntime[v][vrFuel]--;
                if (gVehRuntime[v][vrFuel] <= 0)
                {
                    gVehRuntime[v][vrFuel] = 0;
                    gVehRuntime[v][vrEngine] = false;
                    Veh_ApplyParams(v);

                    for (new idx = 0; idx < gConnectedCount; idx++)
                    {
                        new p = gConnectedPlayers[idx];
                        if (IsPlayerConnected(p) && GetPlayerVehicleID(p) == v && GetPlayerState(p) == PLAYER_STATE_DRIVER)
                        {
                            Hud_Notify(p, "error", "BBM Habis", "Bahan bakar kendaraan habis! Mesin mati otomatis.", 5000);
                            Hud_SyncPlayer(p, true);
                        }
                    }
                }
            }
        }
    }
}

stock bool:VehWorld_StartRefuel(playerid, reqLiters = 0)
{
    new spbuIdx = VehWorld_FindNearestSpbu(playerid);
    if (spbuIdx == -1 && CallLocalFunction("OxTarget_IsNearVerifiedSpbu", "i", playerid) != 0)
    {
        spbuIdx = -2; // Pompa SPBU terverifikasi via Native 3D Collision Raycast (mapping / bawaan map)
    }
    if (spbuIdx == -1)
    {
        Hud_Notify(playerid, "warning", "SPBU", "Anda harus berada di area SPBU untuk mengisi bahan bakar.", 3800);
        return false;
    }
    if (gVehPlayer[playerid][vpTxBusy] || ProgressBar_IsActive(playerid))
    {
        Hud_Notify(playerid, "warning", "SPBU", "Tunggu aktivitas atau transaksi sebelumnya selesai.", 3200);
        return false;
    }

    new vid = Veh_FindNearestAny(playerid, 6.5);
    if (vid == INVALID_VEHICLE_ID || !IsValidVehicle(vid))
    {
        Hud_Notify(playerid, "warning", "SPBU", "Tidak ada kendaraan dalam jarak 6.5 meter dari Anda.", 3600);
        return false;
    }
    new model = GetVehicleModel(vid);
    if (Veh_IsBicycle(model))
    {
        Hud_Notify(playerid, "info", "SPBU", "Sepeda tidak membutuhkan bahan bakar.", 3200);
        return false;
    }
    if (!gVehRuntime[vid][vrActive])
    {
        gVehRuntime[vid][vrActive] = true;
        Veh_TrackActive(vid);
        gVehRuntime[vid][vrType] = VEH_TYPE_ADMIN;
        gVehRuntime[vid][vrModel] = model;
        gVehRuntime[vid][vrFuel] = 50;
    }
    if (gVehRuntime[vid][vrEngine])
    {
        Hud_Notify(playerid, "error", "SPBU", "Matikan mesin kendaraan terlebih dahulu (/en atau CTRL Kiri) demi keselamatan.", 4000);
        return false;
    }
    new curFuel = gVehRuntime[vid][vrFuel];
    if (curFuel >= 100)
    {
        Hud_Notify(playerid, "info", "SPBU", "Tangki bahan bakar kendaraan ini sudah penuh (100%).", 3400);
        return false;
    }

    new need = 100 - curFuel;
    if (reqLiters > 0 && reqLiters < need) need = reqLiters;
    new pricePer = (spbuIdx >= 0 && spbuIdx < gFuelStationCount) ? gFuelStations[spbuIdx][fsPricePerPct] : VEH_FUEL_PRICE_PER_PCT;
    if (pricePer < 1) pricePer = VEH_FUEL_PRICE_PER_PCT;
    new totalCost = need * pricePer;

    new E_ECON_WALLET:wallet = (gPlayer[playerid][pCash] >= totalCost) ? ECON_WALLET_CASH : ECON_WALLET_BANK;
    if (wallet == ECON_WALLET_BANK && gPlayer[playerid][pBank] < totalCost)
    {
        new msg[128];
        format(msg, sizeof(msg), "Dana tidak cukup! Isi +%d%% BBM membutuhkan $%d (Tunai/Bank).", need, totalCost);
        Hud_Notify(playerid, "error", "SPBU", msg, 4200);
        return false;
    }

    gVehPlayer[playerid][vpPendSampVehId] = vid;
    gVehPlayer[playerid][vpPendFuelTarget] = curFuel + need;

    if (GetPlayerState(playerid) == PLAYER_STATE_ONFOOT)
    {
        ApplyAnimation(playerid, "BOMBER", "BOM_Plant", 4.1, false, false, false, false, 4000, SYNC_ALL);
    }
    if (!ProgressBar_Start(playerid, "Mengisi Bahan Bakar Kendaraan...", 4000, "OnVehRefuelProgressDone", spbuIdx, need))
    {
        Hud_Notify(playerid, "warning", "SPBU", "Proses lain masih berjalan.", 2800);
        return false;
    }
    return true;
}

forward OnVehRefuelProgressDone(playerid, spbuIdx, need);
public OnVehRefuelProgressDone(playerid, spbuIdx, need)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS || !IsPlayerConnected(playerid) || !gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pKnockedDown])
    {
        return 1;
    }
    if (GetPlayerState(playerid) == PLAYER_STATE_ONFOOT)
    {
        ClearAnimations(playerid, SYNC_ALL);
    }
    new bool:isNativeSpbu = (spbuIdx == -2);
    if (isNativeSpbu)
    {
        if (CallLocalFunction("OxTarget_IsNearVerifiedSpbu", "i", playerid) == 0)
        {
            Hud_Notify(playerid, "warning", "SPBU", "Anda meninggalkan area pompa SPBU; pengisian BBM dibatalkan.", 3400);
            return 1;
        }
    }
    else if (spbuIdx < 0 || spbuIdx >= gFuelStationCount || !gFuelStations[spbuIdx][fsActive])
    {
        return 1;
    }

    new vid = gVehPlayer[playerid][vpPendSampVehId];
    if (vid <= 0 || vid >= MAX_VEHICLES || !IsValidVehicle(vid) || !gVehRuntime[vid][vrActive])
    {
        Hud_Notify(playerid, "warning", "SPBU", "Kendaraan tidak ditemukan; pengisian BBM dibatalkan.", 3400);
        return 1;
    }
    new Float:vx, Float:vy, Float:vz;
    GetVehiclePos(vid, vx, vy, vz);
    if (!IsPlayerInRangeOfPoint(playerid, 7.5, vx, vy, vz))
    {
        Hud_Notify(playerid, "warning", "SPBU", "Anda terlalu jauh dari kendaraan; pengisian BBM dibatalkan.", 3400);
        return 1;
    }
    if (gVehRuntime[vid][vrEngine])
    {
        Hud_Notify(playerid, "error", "SPBU", "Mesin dinyalakan saat pengisian; pengisian dibatalkan.", 3600);
        return 1;
    }

    new curFuel = gVehRuntime[vid][vrFuel];
    new actualNeed = 100 - curFuel;
    if (actualNeed <= 0)
    {
        Hud_Notify(playerid, "info", "SPBU", "Tangki kendaraan sudah penuh.", 3000);
        return 1;
    }
    if (need > 0 && need < actualNeed) actualNeed = need;
    new pricePer = isNativeSpbu ? VEH_FUEL_PRICE_PER_PCT : gFuelStations[spbuIdx][fsPricePerPct];
    if (pricePer < 1) pricePer = VEH_FUEL_PRICE_PER_PCT;
    new totalCost = actualNeed * pricePer;

    new E_ECON_WALLET:wallet = (gPlayer[playerid][pCash] >= totalCost) ? ECON_WALLET_CASH : ECON_WALLET_BANK;
    if (wallet == ECON_WALLET_BANK && gPlayer[playerid][pBank] < totalCost)
    {
        Hud_Notify(playerid, "error", "SPBU", "Saldo tidak cukup untuk menyelesaikan pembayaran BBM.", 3800);
        return 1;
    }

    gVehPlayer[playerid][vpPendFuelTarget] = curFuel + actualNeed;
    gVehPlayer[playerid][vpTxBusy] = true;

    new spbuLabel[49];
    if (isNativeSpbu) format(spbuLabel, sizeof(spbuLabel), "SPBU Kota");
    else format(spbuLabel, sizeof(spbuLabel), "%s", gFuelStations[spbuIdx][fsName]);

    new note[64];
    format(note, sizeof(note), "Isi BBM +%d%% di %s", actualNeed, spbuLabel);
    if (!Econ_Charge(playerid, wallet, totalCost, "fuel_refill", spbuLabel, note, "OnVehFuelPaid", curFuel + actualNeed))
    {
        gVehPlayer[playerid][vpTxBusy] = false;
        Hud_Notify(playerid, "error", "SPBU", "Gagal memproses pembayaran SPBU. Coba sesaat lagi.", 3800);
    }
    return 1;
}

stock bool:VehWorld_StartFillJerrycan(playerid)
{
    new spbuIdx = VehWorld_FindNearestSpbu(playerid);
    if (spbuIdx == -1 && CallLocalFunction("OxTarget_IsNearVerifiedSpbu", "i", playerid) != 0)
    {
        spbuIdx = -2;
    }
    if (spbuIdx == -1)
    {
        Hud_Notify(playerid, "warning", "SPBU", "Anda harus berada di area SPBU untuk mengisi jerigen.", 3800);
        return false;
    }
    if (GetPlayerState(playerid) != PLAYER_STATE_ONFOOT || gPlayer[playerid][pKnockedDown])
    {
        Hud_Notify(playerid, "warning", "SPBU", "Turun dari kendaraan untuk mengisi Jerigen Bensin.", 3400);
        return false;
    }
    if (gVehPlayer[playerid][vpTxBusy] || Inv_IsTxBusy(playerid) || ProgressBar_IsActive(playerid))
    {
        Hud_Notify(playerid, "warning", "SPBU", "Tunggu aktivitas atau transaksi sebelumnya selesai.", 3200);
        return false;
    }

    new emptySlot = Inv_FindSlotWithItem(playerid, INV_ITEM_JERIGEN_KOSONG, 1);
    new totalCost = (emptySlot != -1) ? 150 : 250;
    new addWeight = (emptySlot != -1) ? 2000 : 2500;
    if (Inv_CalcPlayerWeight(playerid) + addWeight > INV_MAX_WEIGHT_GRAM)
    {
        Hud_Notify(playerid, "warning", "Tas Penuh", "Tas Anda tidak cukup muat untuk Jerigen Bensin (2,50 kg).", 3800);
        return false;
    }
    if (Inv_PickBestSlotForItem(playerid, INV_ITEM_JERIGEN_BENSIN, 1) == -1)
    {
        Hud_Notify(playerid, "warning", "Tas Penuh", "Tidak ada slot tas tersisa untuk Jerigen Bensin.", 3600);
        return false;
    }
    new E_ECON_WALLET:wallet = (gPlayer[playerid][pCash] >= totalCost) ? ECON_WALLET_CASH : ECON_WALLET_BANK;
    if (wallet == ECON_WALLET_BANK && gPlayer[playerid][pBank] < totalCost)
    {
        new msg[128];
        format(msg, sizeof(msg), "Dana tidak cukup! Isi Jerigen Bensin membutuhkan $%d (Tunai/Bank).", totalCost);
        Hud_Notify(playerid, "error", "SPBU", msg, 4000);
        return false;
    }

    ApplyAnimation(playerid, "BOMBER", "BOM_Plant", 4.1, false, false, false, false, 3500, SYNC_ALL);
    if (!ProgressBar_Start(playerid, "Mengisi Jerigen Bensin...", 3500, "OnVehJerrycanProgressDone", spbuIdx, emptySlot))
    {
        Hud_Notify(playerid, "warning", "SPBU", "Proses lain masih berjalan.", 2800);
        return false;
    }
    return true;
}

forward OnVehJerrycanProgressDone(playerid, spbuIdx, emptySlot);
public OnVehJerrycanProgressDone(playerid, spbuIdx, emptySlot)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS || !IsPlayerConnected(playerid) || !gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pKnockedDown])
    {
        return 1;
    }
    if (GetPlayerState(playerid) == PLAYER_STATE_ONFOOT)
    {
        ClearAnimations(playerid, SYNC_ALL);
    }
    new bool:isNativeSpbu = (spbuIdx == -2);
    if (isNativeSpbu)
    {
        if (CallLocalFunction("OxTarget_IsNearVerifiedSpbu", "i", playerid) == 0)
        {
            Hud_Notify(playerid, "warning", "SPBU", "Anda meninggalkan area SPBU; pengisian jerigen dibatalkan.", 3400);
            return 1;
        }
    }
    else
    {
        if (spbuIdx < 0 || spbuIdx >= gFuelStationCount || !gFuelStations[spbuIdx][fsActive])
        {
            return 1;
        }
        if (VehWorld_FindNearestSpbu(playerid) == -1)
        {
            Hud_Notify(playerid, "warning", "SPBU", "Anda meninggalkan area SPBU; pengisian jerigen dibatalkan.", 3400);
            return 1;
        }
    }

    new curEmptySlot = (emptySlot != -1) ? Inv_FindSlotWithItem(playerid, INV_ITEM_JERIGEN_KOSONG, 1) : -1;
    new totalCost = (curEmptySlot != -1) ? 150 : 250;
    new E_ECON_WALLET:wallet = (gPlayer[playerid][pCash] >= totalCost) ? ECON_WALLET_CASH : ECON_WALLET_BANK;
    if (wallet == ECON_WALLET_BANK && gPlayer[playerid][pBank] < totalCost)
    {
        Hud_Notify(playerid, "error", "SPBU", "Saldo tidak cukup untuk membayar Jerigen Bensin.", 3800);
        return 1;
    }

    gVehPlayer[playerid][vpTxBusy] = true;
    new spbuLabel[49];
    if (isNativeSpbu) format(spbuLabel, sizeof(spbuLabel), "SPBU Kota");
    else format(spbuLabel, sizeof(spbuLabel), "%s", gFuelStations[spbuIdx][fsName]);

    new note[64];
    format(note, sizeof(note), (curEmptySlot != -1) ? "Isi Ulang Jerigen di %s" : "Beli & Isi Jerigen di %s", spbuLabel);
    if (!Econ_Charge(playerid, wallet, totalCost, "fuel_jerrycan", spbuLabel, note, "OnVehJerrycanPaid", curEmptySlot))
    {
        gVehPlayer[playerid][vpTxBusy] = false;
        Hud_Notify(playerid, "error", "SPBU", "Gagal memproses pembayaran Jerigen Bensin.", 3600);
    }
    return 1;
}

forward OnVehJerrycanPaid(charId, playerid, bool:ok, emptySlot);
public OnVehJerrycanPaid(charId, playerid, bool:ok, emptySlot)
{
    #pragma unused charId
    if (playerid == INVALID_PLAYER_ID || !IsPlayerConnected(playerid)) return 1;
    gVehPlayer[playerid][vpTxBusy] = false;

    if (!ok)
    {
        Hud_Notify(playerid, "error", "SPBU", "Pembayaran Jerigen Bensin gagal.", 3800);
        return 1;
    }

    if (emptySlot != -1 && Inv_FindSlotWithItem(playerid, INV_ITEM_JERIGEN_KOSONG, 1) != -1)
    {
        new s = Inv_FindSlotWithItem(playerid, INV_ITEM_JERIGEN_KOSONG, 1);
        Inv_JobConsumeItem(playerid, s, INV_ITEM_JERIGEN_KOSONG, 1, "Tukar Jerigen Kosong di SPBU", "OnVehJerrycanEmptyConsumed", 1);
    }
    else
    {
        Inv_JobGrantItem(playerid, INV_ITEM_JERIGEN_BENSIN, 1, "Isi Jerigen Bensin di SPBU");
        PlayerPlaySound(playerid, 1085, 0.0, 0.0, 0.0);
        Hud_Notify(playerid, "success", "SPBU Kota Impian", "Jerigen Bensin penuh (+40% BBM) berhasil masuk ke Tas Anda!", 4200);
    }
    return 1;
}

forward OnVehJerrycanEmptyConsumed(charId, playerid, ok, extraArg);
public OnVehJerrycanEmptyConsumed(charId, playerid, ok, extraArg)
{
    #pragma unused charId, extraArg
    if (playerid < 0 || playerid >= MAX_PLAYERS || !IsPlayerConnected(playerid)) return 1;
    if (!ok)
    {
        Hud_Notify(playerid, "error", "SPBU", "Gagal menukar Jerigen Kosong.", 3600);
        return 1;
    }
    Inv_JobGrantItem(playerid, INV_ITEM_JERIGEN_BENSIN, 1, "Isi Ulang Jerigen Bensin di SPBU");
    PlayerPlaySound(playerid, 1085, 0.0, 0.0, 0.0);
    Hud_Notify(playerid, "success", "SPBU Kota Impian", "Jerigen Kosong berhasil diisi penuh (+40% BBM)!", 4200);
    return 1;
}

forward Veh_CanUseJerrycan(playerid);
public Veh_CanUseJerrycan(playerid)
{
    if (!IsPlayerConnected(playerid) || GetPlayerState(playerid) != PLAYER_STATE_ONFOOT) return 0;
    new vid = Veh_FindNearestAny(playerid, 4.5);
    if (vid == INVALID_VEHICLE_ID || !IsValidVehicle(vid)) return 0;
    new model = GetVehicleModel(vid);
    if (Veh_IsBicycle(model)) return 0;
    if (gVehRuntime[vid][vrActive])
    {
        if (gVehRuntime[vid][vrEngine]) return 0;
        if (gVehRuntime[vid][vrFuel] >= 100) return 0;
    }
    return 1;
}

forward Veh_ApplyJerrycan(playerid);
public Veh_ApplyJerrycan(playerid)
{
    if (!IsPlayerConnected(playerid)) return 0;
    new vid = Veh_FindNearestAny(playerid, 5.2);
    if (vid == INVALID_VEHICLE_ID || !IsValidVehicle(vid)) return 0;
    new model = GetVehicleModel(vid);
    if (Veh_IsBicycle(model)) return 0;
    if (!gVehRuntime[vid][vrActive])
    {
        gVehRuntime[vid][vrActive] = true;
        Veh_TrackActive(vid);
        gVehRuntime[vid][vrType] = VEH_TYPE_ADMIN;
        gVehRuntime[vid][vrModel] = model;
        gVehRuntime[vid][vrFuel] = 50;
    }
    if (gVehRuntime[vid][vrEngine] || gVehRuntime[vid][vrFuel] >= 100) return 0;
    gVehRuntime[vid][vrFuel] += 40;
    if (gVehRuntime[vid][vrFuel] > 100) gVehRuntime[vid][vrFuel] = 100;
    gVehRuntime[vid][vrFuelAccum] = 0;
    if (gVehRuntime[vid][vrType] == VEH_TYPE_OWNED)
    {
        Veh_SaveOwnedRuntime(vid, false);
    }
    PlayerPlaySound(playerid, 1085, 0.0, 0.0, 0.0);
    Hud_SyncPlayer(playerid, true);
    return 1;
}

public OnVehFuelPaid(charId, playerid, bool:ok, targetFuel)
{
    #pragma unused charId
    if (playerid == INVALID_PLAYER_ID || !IsPlayerConnected(playerid)) return 1;
    gVehPlayer[playerid][vpTxBusy] = false;

    if (!ok)
    {
        Hud_Notify(playerid, "error", "SPBU", "Pembayaran BBM gagal (saldo kurang atau transaksi sibuk).", 4000);
        return 1;
    }
    new vid = gVehPlayer[playerid][vpPendSampVehId];
    if (vid > 0 && vid < MAX_VEHICLES && IsValidVehicle(vid) && gVehRuntime[vid][vrActive])
    {
        if (targetFuel > 100) targetFuel = 100;
        gVehRuntime[vid][vrFuel] = targetFuel;
        gVehRuntime[vid][vrFuelAccum] = 0;
        if (gVehRuntime[vid][vrType] == VEH_TYPE_OWNED)
        {
            Veh_SaveOwnedRuntime(vid, false);
        }
        PlayerPlaySound(playerid, 1085, 0.0, 0.0, 0.0);
        new msg[112];
        format(msg, sizeof(msg), "Pengisian BBM selesai! Tangki kendaraan kini %d%%.", targetFuel);
        Hud_Notify(playerid, "success", "SPBU Kota Impian", msg, 4200);
        Hud_SyncPlayer(playerid, true);
    }
    return 1;
}

// =========================================================================
// 6. Rental Kendaraan (Bandara LS) & Asuransi Kendaraan (LS / LV)
// =========================================================================
stock bool:VehWorld_RentVehicle(playerid, rentalIdx, modelId, E_ECON_WALLET:wallet)
{
    if (rentalIdx < 0 || rentalIdx >= gVehRentalCount || !gVehRentals[rentalIdx][rpActive])
    {
        Veh_SendUiFeedback(playerid, false, "Anda tidak berada di titik Rental Kendaraan.");
        return false;
    }
    if (gVehPlayer[playerid][vpTxBusy])
    {
        Veh_SendUiFeedback(playerid, false, "Tunggu transaksi sebelumnya selesai.");
        return false;
    }
    if (Veh_FindPlayerRentalSampId(playerid) != INVALID_VEHICLE_ID)
    {
        Veh_SendUiFeedback(playerid, false, "Anda sudah menyewa kendaraan. Kembalikan terlebih dahulu sebelum menyewa lagi.");
        return false;
    }

    new price = 0;
    if (modelId == 481) price = VEH_RENT_BMX_PRICE;
    else if (modelId == 462) price = VEH_RENT_FAGGIO_PRICE;
    else if (modelId == 586) price = VEH_RENT_WAYFARER_PRICE;
    else
    {
        Veh_SendUiFeedback(playerid, false, "Pilihan kendaraan rental tidak valid.");
        return false;
    }

    if (wallet == ECON_WALLET_CASH && gPlayer[playerid][pCash] < price)
    {
        Veh_SendUiFeedback(playerid, false, "Uang tunai Anda tidak mencukupi untuk menyewa kendaraan ini.");
        return false;
    }
    if (wallet == ECON_WALLET_BANK && gPlayer[playerid][pBank] < price)
    {
        Veh_SendUiFeedback(playerid, false, "Saldo bank Anda tidak mencukupi untuk menyewa kendaraan ini.");
        return false;
    }

    gVehPlayer[playerid][vpPendRentalIdx] = rentalIdx;
    gVehPlayer[playerid][vpTxBusy] = true;

    new vName[49], note[64];
    Veh_GetModelName(modelId, vName, sizeof(vName));
    format(note, sizeof(note), "Sewa %s di %s", vName, gVehRentals[rentalIdx][rpName]);

    if (!Econ_Charge(playerid, wallet, price, "veh_rent", gVehRentals[rentalIdx][rpName], note, "OnVehRentalPaid", modelId))
    {
        gVehPlayer[playerid][vpTxBusy] = false;
        Veh_SendUiFeedback(playerid, false, "Gagal memproses pembayaran rental.");
        return false;
    }
    return true;
}

public OnVehRentalPaid(charId, playerid, bool:ok, modelId)
{
    #pragma unused charId
    if (playerid == INVALID_PLAYER_ID || !IsPlayerConnected(playerid)) return 1;
    gVehPlayer[playerid][vpTxBusy] = false;

    if (!ok)
    {
        Veh_SendUiFeedback(playerid, false, "Pembayaran sewa gagal (saldo kurang atau transaksi sibuk).");
        return 1;
    }
    new rIdx = gVehPlayer[playerid][vpPendRentalIdx];
    if (rIdx < 0 || rIdx >= gVehRentalCount || !gVehRentals[rIdx][rpActive]) rIdx = 0;

    new vid = CreateVehicle(
        modelId,
        gVehRentals[rIdx][rpSpawnX],
        gVehRentals[rIdx][rpSpawnY],
        gVehRentals[rIdx][rpSpawnZ] + 0.25,
        gVehRentals[rIdx][rpSpawnA],
        random(126), random(126), -1, false
    );
    if (vid == INVALID_VEHICLE_ID || vid <= 0 || vid >= MAX_VEHICLES)
    {
        Veh_SendUiFeedback(playerid, false, "Gagal spawn kendaraan rental (slot kendaraan penuh).");
        return 1;
    }

    LinkVehicleToInterior(vid, gVehRentals[rIdx][rpInterior]);
    SetVehicleVirtualWorld(vid, gVehRentals[rIdx][rpVirtualWorld]);
    SetVehicleNumberPlate(vid, "RENTAL");

    Veh_ClearRuntime(vid);
    gVehRuntime[vid][vrActive] = true;
    Veh_TrackActive(vid);
    gVehRuntime[vid][vrType] = VEH_TYPE_RENTAL;
    gVehRuntime[vid][vrOwnerCharId] = gPlayer[playerid][pCharId];
    gVehRuntime[vid][vrOwnerPid] = playerid;
    gVehRuntime[vid][vrModel] = modelId;
    format(gVehRuntime[vid][vrPlate], 17, "RENTAL");
    gVehRuntime[vid][vrFuel] = 100;
    gVehRuntime[vid][vrEngine] = true;
    gVehRuntime[vid][vrRentalSecLeft] = gVehRentals[rIdx][rpDurationSec];
    Veh_ApplyParams(vid);

    CefBridge_CloseVehicle(playerid);
    PutPlayerInVehicle(playerid, vid, 0);
    Hud_SyncPlayer(playerid, true);

    new vName[49], msg[144];
    Veh_GetModelName(modelId, vName, sizeof(vName));
    format(msg, sizeof(msg), "Berhasil menyewa %s untuk %d menit. Gunakan /sl untuk mengunci kendaraan.", vName, gVehRentals[rIdx][rpDurationSec] / 60);
    Hud_Notify(playerid, "success", "Rental Kendaraan", msg, 5200);
    return 1;
}

stock bool:VehWorld_ReturnRental(playerid)
{
    new vid = Veh_FindPlayerRentalSampId(playerid);
    if (vid == INVALID_VEHICLE_ID)
    {
        Veh_SendUiFeedback(playerid, false, "Anda tidak memiliki kendaraan rental aktif.");
        return false;
    }
    for (new idx = 0; idx < gConnectedCount; idx++)
    {
        new p = gConnectedPlayers[idx];
        if (IsPlayerConnected(p) && IsPlayerInVehicle(p, vid)) RemovePlayerFromVehicle(p);
    }
    DestroyVehicle(vid);
    Veh_ClearRuntime(vid);
    Veh_SendUiFeedback(playerid, true, "Kendaraan rental berhasil dikembalikan.");
    Hud_Notify(playerid, "success", "Rental Kendaraan", "Kendaraan rental Anda berhasil dikembalikan.", 3800);
    Veh_SendUiState(playerid);
    return true;
}

stock bool:VehWorld_ClaimInsurance(playerid, insIdx, vehDbId, E_ECON_WALLET:wallet)
{
    if (insIdx < 0 || insIdx >= gInsuranceOfficeCount || !gInsuranceOffices[insIdx][ioActive])
    {
        Veh_SendUiFeedback(playerid, false, "Anda tidak berada di Kantor Asuransi Kendaraan.");
        return false;
    }
    if (gVehPlayer[playerid][vpTxBusy])
    {
        Veh_SendUiFeedback(playerid, false, "Tunggu transaksi sebelumnya selesai.");
        return false;
    }
    new slot = Veh_FindOwnedSlotByDbId(playerid, vehDbId);
    if (slot == -1 || !gPlayerOwnedVeh[playerid][slot][ovInInsurance])
    {
        Veh_SendUiFeedback(playerid, false, "Kendaraan tersebut tidak sedang berada di Kantor Asuransi.");
        return false;
    }

    new fee = gInsuranceOffices[insIdx][ioClaimFee];
    if (wallet == ECON_WALLET_CASH && gPlayer[playerid][pCash] < fee)
    {
        Veh_SendUiFeedback(playerid, false, "Uang tunai Anda tidak cukup untuk biaya tebus asuransi.");
        return false;
    }
    if (wallet == ECON_WALLET_BANK && gPlayer[playerid][pBank] < fee)
    {
        Veh_SendUiFeedback(playerid, false, "Saldo bank Anda tidak cukup untuk biaya tebus asuransi.");
        return false;
    }

    gVehPlayer[playerid][vpPendInsIdx] = insIdx;
    gVehPlayer[playerid][vpTxBusy] = true;

    new note[64];
    format(note, sizeof(note), "Klaim Asuransi %s", gPlayerOwnedVeh[playerid][slot][ovName]);
    if (!Econ_Charge(playerid, wallet, fee, "veh_insure", gInsuranceOffices[insIdx][ioName], note, "OnVehInsurancePaid", vehDbId))
    {
        gVehPlayer[playerid][vpTxBusy] = false;
        Veh_SendUiFeedback(playerid, false, "Gagal memproses pembayaran asuransi.");
        return false;
    }
    return true;
}

public OnVehInsurancePaid(charId, playerid, bool:ok, vehDbId)
{
    #pragma unused charId
    if (playerid == INVALID_PLAYER_ID || !IsPlayerConnected(playerid)) return 1;
    gVehPlayer[playerid][vpTxBusy] = false;

    if (!ok)
    {
        Veh_SendUiFeedback(playerid, false, "Pembayaran klaim asuransi gagal.");
        return 1;
    }
    new slot = Veh_FindOwnedSlotByDbId(playerid, vehDbId);
    if (slot == -1) return 1;

    new insIdx = gVehPlayer[playerid][vpPendInsIdx];
    if (insIdx < 0 || insIdx >= gInsuranceOfficeCount || !gInsuranceOffices[insIdx][ioActive]) insIdx = 0;

    gPlayerOwnedVeh[playerid][slot][ovInInsurance] = false;
    gPlayerOwnedVeh[playerid][slot][ovParkedGarageId] = 0;
    gPlayerOwnedVeh[playerid][slot][ovHealth] = 850.0;
    gPlayerOwnedVeh[playerid][slot][ovFuel] = 100;
    gPlayerOwnedVeh[playerid][slot][ovLocked] = false;

    new vid = Veh_SpawnOwnedSlot(
        playerid, slot,
        gInsuranceOffices[insIdx][ioSpawnX],
        gInsuranceOffices[insIdx][ioSpawnY],
        gInsuranceOffices[insIdx][ioSpawnZ],
        gInsuranceOffices[insIdx][ioSpawnA],
        gInsuranceOffices[insIdx][ioInterior],
        gInsuranceOffices[insIdx][ioVirtualWorld]
    );

    if (Db_IsConnected())
    {
        new q[384];
        mysql_format(gDbHandle, q, sizeof(q),
            "UPDATE vehicles SET in_insurance=0, parked_garage_id=NULL, health=850.0, fuel=100, locked=0, " \
            "pos_x=%f, pos_y=%f, pos_z=%f, pos_a=%f, interior=%d, virtual_world=%d WHERE id=%d AND owner_char_id=%d AND sold_at IS NULL",
            gInsuranceOffices[insIdx][ioSpawnX], gInsuranceOffices[insIdx][ioSpawnY],
            gInsuranceOffices[insIdx][ioSpawnZ], gInsuranceOffices[insIdx][ioSpawnA],
            gInsuranceOffices[insIdx][ioInterior], gInsuranceOffices[insIdx][ioVirtualWorld],
            vehDbId, gPlayer[playerid][pCharId]);
        mysql_tquery(gDbHandle, q);
    }

    CefBridge_CloseGarage(playerid);
    CefBridge_CloseVehicle(playerid);
    if (vid != INVALID_VEHICLE_ID)
    {
        PutPlayerInVehicle(playerid, vid, 0);
        Hud_SyncPlayer(playerid, true);
    }
    new msg[144];
    format(msg, sizeof(msg), "%s [%s] berhasil ditebus dari %s!",
        gPlayerOwnedVeh[playerid][slot][ovName],
        gPlayerOwnedVeh[playerid][slot][ovPlate],
        gInsuranceOffices[insIdx][ioName]);
    Hud_Notify(playerid, "success", "Asuransi Kendaraan", msg, 5000);
    return 1;
}
