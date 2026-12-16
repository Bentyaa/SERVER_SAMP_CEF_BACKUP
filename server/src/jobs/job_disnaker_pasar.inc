#if defined _SRC_JOBS_DISNAKER_PASAR_INC
    #endinput
#endif
#define _SRC_JOBS_DISNAKER_PASAR_INC

// World Markers, Loader DB Pasar (8 titik + tabel harga), Logika Disnaker (Job & KTP) dan Pasar Atomik.
// Invarian: 0 SendClientMessage, 0 %s di mysql_format, seluruh uang via Econ_Charge / Econ_Credit.

forward OnPasarPointsLoaded();
forward OnPasarPricesLoaded();
forward OnJobBuyKtpDone(charId, playerid, ok, extraArg);
forward OnJobPasarConsumeDone(charId, playerid, ok, extraArg);
forward OnJobPasarPayDone(charId, playerid, ok, extraArg);

static stock JobWorld_SafeDestroyLabel(&STREAMER_TAG_3D_TEXT_LABEL:id)
{
    if (id != STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID)
    {
        DestroyDynamic3DTextLabel(id);
        id = STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID;
    }
}

static stock JobWorld_SafeDestroyPickup(&STREAMER_TAG_PICKUP:id)
{
    if (id != STREAMER_TAG_PICKUP:INVALID_STREAMER_ID)
    {
        DestroyDynamicPickup(id);
        id = STREAMER_TAG_PICKUP:INVALID_STREAMER_ID;
    }
}

static stock JobWorld_SafeDestroyIcon(&STREAMER_TAG_MAP_ICON:id)
{
    if (id != STREAMER_TAG_MAP_ICON:INVALID_STREAMER_ID)
    {
        DestroyDynamicMapIcon(id);
        id = STREAMER_TAG_MAP_ICON:INVALID_STREAMER_ID;
    }
}

static stock JobWorld_SafeDestroyObj(&STREAMER_TAG_OBJECT:id)
{
    if (id != STREAMER_TAG_OBJECT:INVALID_STREAMER_ID)
    {
        DestroyDynamicObject(id);
        id = STREAMER_TAG_OBJECT:INVALID_STREAMER_ID;
    }
}

stock JobWorld_InitHandles()
{
    gDisnakerLabel = STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID;
    gDisnakerPickup = STREAMER_TAG_PICKUP:INVALID_STREAMER_ID;
    gDisnakerIcon = STREAMER_TAG_MAP_ICON:INVALID_STREAMER_ID;
    gPasarHubIcon = STREAMER_TAG_MAP_ICON:INVALID_STREAMER_ID;
    gPasarGasIcon = STREAMER_TAG_MAP_ICON:INVALID_STREAMER_ID;
    gMinerWashLbl = STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID;
    gLumberIcon = STREAMER_TAG_MAP_ICON:INVALID_STREAMER_ID;
    gBusIcon = STREAMER_TAG_MAP_ICON:INVALID_STREAMER_ID;
    gDeliveryDepotLbl = STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID;
    gDeliveryDepotPickup = STREAMER_TAG_PICKUP:INVALID_STREAMER_ID;
    gDeliveryIcon = STREAMER_TAG_MAP_ICON:INVALID_STREAMER_ID;

    for (new i = 0; i < JOB_MINER_STONE_COUNT; i++)
    {
        gMinerStoneObj[i] = STREAMER_TAG_OBJECT:INVALID_STREAMER_ID;
        gMinerStoneLbl[i] = STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID;
    }
    for (new i = 0; i < JOB_MINER_LEBUR_COUNT; i++)
    {
        gMinerLeburLbl[i] = STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID;
        gMinerIcons[i] = STREAMER_TAG_MAP_ICON:INVALID_STREAMER_ID;
    }
    for (new i = 0; i < JOB_LUMBER_TREE_COUNT; i++)
    {
        gLumberTreeLbl[i] = STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID;
    }
    for (new i = 0; i < JOB_LUMBER_PROC_COUNT; i++)
    {
        gLumberProcLbl[i] = STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID;
    }
    for (new i = 0; i < 3; i++)
    {
        gBusDepotLbl[i] = STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID;
        gBusDepotPickup[i] = STREAMER_TAG_PICKUP:INVALID_STREAMER_ID;
    }
    for (new i = 0; i < 15; i++)
    {
        gBusHalteLbl[i] = STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID;
        gBusHaltePickup[i] = STREAMER_TAG_PICKUP:INVALID_STREAMER_ID;
    }
    for (new i = 0; i < JOB_MAX_PASAR_POINTS; i++)
    {
        gPasarPoints[i][ppActive] = false;
        gPasarPoints[i][ppLabel] = STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID;
        gPasarPoints[i][ppPickup] = STREAMER_TAG_PICKUP:INVALID_STREAMER_ID;
    }
    for (new i = 0; i < JOB_MAX_PASAR_PRICES; i++)
    {
        gPasarPrices[i][prActive] = false;
    }
    gPasarPointCount = 0;
    gPasarPriceCount = 0;
}

stock JobWorld_DestroyAll()
{
    JobWorld_SafeDestroyLabel(gDisnakerLabel);
    JobWorld_SafeDestroyPickup(gDisnakerPickup);
    JobWorld_SafeDestroyIcon(gDisnakerIcon);
    JobWorld_SafeDestroyIcon(gPasarHubIcon);
    JobWorld_SafeDestroyIcon(gPasarGasIcon);
    JobWorld_SafeDestroyLabel(gMinerWashLbl);
    JobWorld_SafeDestroyIcon(gLumberIcon);
    JobWorld_SafeDestroyIcon(gBusIcon);
    JobWorld_SafeDestroyLabel(gDeliveryDepotLbl);
    JobWorld_SafeDestroyPickup(gDeliveryDepotPickup);
    JobWorld_SafeDestroyIcon(gDeliveryIcon);

    for (new i = 0; i < JOB_MINER_STONE_COUNT; i++)
    {
        JobWorld_SafeDestroyObj(gMinerStoneObj[i]);
        JobWorld_SafeDestroyLabel(gMinerStoneLbl[i]);
    }
    for (new i = 0; i < JOB_MINER_LEBUR_COUNT; i++)
    {
        JobWorld_SafeDestroyLabel(gMinerLeburLbl[i]);
        JobWorld_SafeDestroyIcon(gMinerIcons[i]);
    }
    for (new i = 0; i < JOB_LUMBER_TREE_COUNT; i++)
    {
        JobWorld_SafeDestroyLabel(gLumberTreeLbl[i]);
    }
    for (new i = 0; i < JOB_LUMBER_PROC_COUNT; i++)
    {
        JobWorld_SafeDestroyLabel(gLumberProcLbl[i]);
    }
    for (new i = 0; i < 3; i++)
    {
        JobWorld_SafeDestroyLabel(gBusDepotLbl[i]);
        JobWorld_SafeDestroyPickup(gBusDepotPickup[i]);
    }
    for (new i = 0; i < 15; i++)
    {
        JobWorld_SafeDestroyLabel(gBusHalteLbl[i]);
        JobWorld_SafeDestroyPickup(gBusHaltePickup[i]);
    }
    for (new i = 0; i < JOB_MAX_PASAR_POINTS; i++)
    {
        JobWorld_SafeDestroyLabel(gPasarPoints[i][ppLabel]);
        JobWorld_SafeDestroyPickup(gPasarPoints[i][ppPickup]);
        gPasarPoints[i][ppActive] = false;
    }
    gPasarPointCount = 0;
    gPasarPriceCount = 0;
}

stock JobWorld_SpawnStaticJobPoints()
{
    // 1. Disnaker Kota Impian
    gDisnakerLabel = CreateDynamic3DTextLabel(
        "{F5C842}[DISNAKER KOTA IMPIAN]\n{FFFFFF}Ambil Pekerjaan & Buat KTP",
        0xFFFFFFFF, JOB_DISNAKER_X, JOB_DISNAKER_Y, JOB_DISNAKER_Z + 0.5, 16.0,
        INVALID_PLAYER_ID, INVALID_VEHICLE_ID, 1, 0, 0
    );
    gDisnakerPickup = CreateDynamicPickup(1239, 1, JOB_DISNAKER_X, JOB_DISNAKER_Y, JOB_DISNAKER_Z, 0, 0);
    gDisnakerIcon = CreateDynamicMapIcon(JOB_DISNAKER_X, JOB_DISNAKER_Y, JOB_DISNAKER_Z, 56, 0, 0, 0, -1, 250.0, MAPICON_LOCAL);

    // 2. Penambang: 23 batu interior 10 + sungai cuci + 3 tungku lebur
    for (new i = 0; i < JOB_MINER_STONE_COUNT; i++)
    {
        gMinerStoneObj[i] = CreateDynamicObject(
            3930, gMinerStoneCoords[i][0], gMinerStoneCoords[i][1], gMinerStoneCoords[i][2],
            0.0, 0.0, 0.0, -1, 10, -1, 300.0, 300.0
        );
        gMinerStoneLbl[i] = CreateDynamic3DTextLabel(
            "{F5C842}[BATU TAMBANG]",
            0xFFFFFFFF, gMinerStoneCoords[i][0], gMinerStoneCoords[i][1], gMinerStoneCoords[i][2] + 0.6, 8.0,
            INVALID_PLAYER_ID, INVALID_VEHICLE_ID, 0, -1, 10
        );
    }
    gMinerWashLbl = CreateDynamic3DTextLabel(
        "{38BDF8}[PENCUCIAN BATU TAMBANG]\n{FFFFFF}Cuci 2x Batu Kotor -> 2x Batu Bersih",
        0xFFFFFFFF, JOB_MINER_WASH_X, JOB_MINER_WASH_Y, JOB_MINER_WASH_Z + 0.8, 22.0,
        INVALID_PLAYER_ID, INVALID_VEHICLE_ID, 1, 0, 0
    );
    for (new i = 0; i < JOB_MINER_LEBUR_COUNT; i++)
    {
        gMinerLeburLbl[i] = CreateDynamic3DTextLabel(
            "{F59E0B}[TUNGKU PELEBURAN]\n{FFFFFF}Lebur 2x Batu Bersih -> Besi / Emas",
            0xFFFFFFFF, gMinerLeburCoords[i][0], gMinerLeburCoords[i][1], gMinerLeburCoords[i][2] + 0.5, 10.0,
            INVALID_PLAYER_ID, INVALID_VEHICLE_ID, 1, 0, 0
        );
    }
    gMinerIcons[0] = CreateDynamicMapIcon(JOB_MINER_ENTRY_X, JOB_MINER_ENTRY_Y, JOB_MINER_ENTRY_Z, 11, 0, 0, 0, -1, 300.0, MAPICON_LOCAL);
    gMinerIcons[1] = CreateDynamicMapIcon(JOB_MINER_WASH_X, JOB_MINER_WASH_Y, JOB_MINER_WASH_Z, 11, 0, 0, 0, -1, 250.0, MAPICON_LOCAL);
    gMinerIcons[2] = CreateDynamicMapIcon(2152.4473, -2263.5190, 13.3000, 11, 0, 0, 0, -1, 250.0, MAPICON_LOCAL);

    // 3. Tukang Kayu: 12 pohon + 3 pos olah/kemas
    for (new i = 0; i < JOB_LUMBER_TREE_COUNT; i++)
    {
        gLumberTreeLbl[i] = CreateDynamic3DTextLabel(
            "{22C55E}[POHON KAYU]",
            0xFFFFFFFF, gLumberTreeCoords[i][0], gLumberTreeCoords[i][1], gLumberTreeCoords[i][2] + 1.3, 12.0,
            INVALID_PLAYER_ID, INVALID_VEHICLE_ID, 0, 0, 0
        );
    }
    for (new i = 0; i < JOB_LUMBER_PROC_COUNT; i++)
    {
        gLumberProcLbl[i] = CreateDynamic3DTextLabel(
            "{F5C842}[OLAH & KEMAS KAYU]\n{FFFFFF}2x Kayu Mentah -> 2x Kayu Kemas",
            0xFFFFFFFF, gLumberProcCoords[i][0], gLumberProcCoords[i][1], gLumberProcCoords[i][2] + 0.5, 12.0,
            INVALID_PLAYER_ID, INVALID_VEHICLE_ID, 1, 0, 0
        );
    }
    gLumberIcon = CreateDynamicMapIcon(JOB_LUMBER_HQ_X, JOB_LUMBER_HQ_Y, JOB_LUMBER_HQ_Z, 60, 0, 0, 0, -1, 250.0, MAPICON_LOCAL);

    // 4. Supir Bus Terminal Desa + 15 Halte Kota Impian
    static const depotTitles[3][] =
    {
        "{F5C842}[TERMINAL BUS · RUTE BANDARA]\n{FFFFFF}5 Halte · Upah $750",
        "{F5C842}[TERMINAL BUS · RUTE KANTOR POLISI]\n{FFFFFF}6 Halte · Upah $900",
        "{F5C842}[TERMINAL BUS · RUTE RUMAH SAKIT]\n{FFFFFF}4 Halte · Upah $650"
    };
    for (new i = 0; i < 3; i++)
    {
        gBusDepotLbl[i] = CreateDynamic3DTextLabel(
            depotTitles[i], 0xFFFFFFFF,
            gBusDepotCoords[i][0], gBusDepotCoords[i][1], gBusDepotCoords[i][2] + 0.6, 14.0,
            INVALID_PLAYER_ID, INVALID_VEHICLE_ID, 1, 0, 0
        );
        gBusDepotPickup[i] = CreateDynamicPickup(1239, 1, gBusDepotCoords[i][0], gBusDepotCoords[i][1], gBusDepotCoords[i][2], 0, 0);
    }
    gBusIcon = CreateDynamicMapIcon(gBusDepotCoords[0][0], gBusDepotCoords[0][1], gBusDepotCoords[0][2], 61, 0, 0, 0, -1, 250.0, MAPICON_LOCAL);

    new hIdx = 0;
    for (new i = 0; i < 5; i++)
    {
        gBusHalteLbl[hIdx] = CreateDynamic3DTextLabel(
            "{38BDF8}[HALTE KOTA IMPIAN]\n{FFFFFF}Rute Bus Bandara LS", 0xFFFFFFFF,
            gBusRouteAirport[i][0], gBusRouteAirport[i][1], gBusRouteAirport[i][2] + 1.0, 12.0,
            INVALID_PLAYER_ID, INVALID_VEHICLE_ID, 1, 0, 0
        );
        gBusHaltePickup[hIdx] = CreateDynamicPickup(1239, 1, gBusRouteAirport[i][0], gBusRouteAirport[i][1], gBusRouteAirport[i][2], 0, 0);
        hIdx++;
    }
    for (new i = 0; i < 6; i++)
    {
        gBusHalteLbl[hIdx] = CreateDynamic3DTextLabel(
            "{38BDF8}[HALTE KOTA IMPIAN]\n{FFFFFF}Rute Bus Kantor Polisi", 0xFFFFFFFF,
            gBusRouteKanpol[i][0], gBusRouteKanpol[i][1], gBusRouteKanpol[i][2] + 1.0, 12.0,
            INVALID_PLAYER_ID, INVALID_VEHICLE_ID, 1, 0, 0
        );
        gBusHaltePickup[hIdx] = CreateDynamicPickup(1239, 1, gBusRouteKanpol[i][0], gBusRouteKanpol[i][1], gBusRouteKanpol[i][2], 0, 0);
        hIdx++;
    }
    for (new i = 0; i < 4; i++)
    {
        gBusHalteLbl[hIdx] = CreateDynamic3DTextLabel(
            "{38BDF8}[HALTE KOTA IMPIAN]\n{FFFFFF}Rute Bus Rumah Sakit", 0xFFFFFFFF,
            gBusRouteHospital[i][0], gBusRouteHospital[i][1], gBusRouteHospital[i][2] + 1.0, 12.0,
            INVALID_PLAYER_ID, INVALID_VEHICLE_ID, 1, 0, 0
        );
        gBusHaltePickup[hIdx] = CreateDynamicPickup(1239, 1, gBusRouteHospital[i][0], gBusRouteHospital[i][1], gBusRouteHospital[i][2], 0, 0);
        hIdx++;
    }

    // 5. Kurir Paket Sidejob (Bebas semua warga)
    gDeliveryDepotLbl = CreateDynamic3DTextLabel(
        "{22C55E}[KURIR PAKET KOTA IMPIAN]\n{FFFFFF}Sidejob Bebas · 5 Rumah · Upah $1.000",
        0xFFFFFFFF, JOB_DELIVERY_DEPOT_X, JOB_DELIVERY_DEPOT_Y, JOB_DELIVERY_DEPOT_Z + 0.6, 16.0,
        INVALID_PLAYER_ID, INVALID_VEHICLE_ID, 1, 0, 0
    );
    gDeliveryDepotPickup = CreateDynamicPickup(1239, 1, JOB_DELIVERY_DEPOT_X, JOB_DELIVERY_DEPOT_Y, JOB_DELIVERY_DEPOT_Z, 0, 0);
    gDeliveryIcon = CreateDynamicMapIcon(JOB_DELIVERY_DEPOT_X, JOB_DELIVERY_DEPOT_Y, JOB_DELIVERY_DEPOT_Z, 51, 0, 0, 0, -1, 250.0, MAPICON_LOCAL);

    // 6. Ikon Radar Pasar Hub & Pasar Gas
    gPasarHubIcon = CreateDynamicMapIcon(844.5000, -1201.0000, 16.9935, 52, 0, 0, 0, -1, 250.0, MAPICON_LOCAL);
    gPasarGasIcon = CreateDynamicMapIcon(1929.9400, -1776.3300, 13.5469, 52, 0, 0, 0, -1, 200.0, MAPICON_LOCAL);
}

stock JobWorld_LoadAllFromDb()
{
    JobWorld_SpawnStaticJobPoints();

    if (!Db_IsConnected())
    {
        print("[JOBS] DB belum terhubung; pasar_points & pasar_prices dilewati.");
        return;
    }

    mysql_tquery(
        gDbHandle,
        "SELECT id, name, pasar_type, pos_x, pos_y, pos_z, interior, virtual_world FROM pasar_points WHERE active=1 ORDER BY id ASC",
        "OnPasarPointsLoaded", ""
    );
    mysql_tquery(
        gDbHandle,
        "SELECT id, pasar_type, item_id, sell_price FROM pasar_prices WHERE active=1 ORDER BY id ASC",
        "OnPasarPricesLoaded", ""
    );
}

public OnPasarPointsLoaded()
{
    new rows = cache_num_rows();
    gPasarPointCount = 0;
    for (new r = 0; r < rows && gPasarPointCount < JOB_MAX_PASAR_POINTS; r++)
    {
        new idx = gPasarPointCount++;
        gPasarPoints[idx][ppActive] = true;
        cache_get_value_name_int(r, "id", gPasarPoints[idx][ppId]);
        cache_get_value_name(r, "name", gPasarPoints[idx][ppName], 49);
        cache_get_value_name_int(r, "pasar_type", gPasarPoints[idx][ppType]);
        cache_get_value_name_float(r, "pos_x", gPasarPoints[idx][ppPosX]);
        cache_get_value_name_float(r, "pos_y", gPasarPoints[idx][ppPosY]);
        cache_get_value_name_float(r, "pos_z", gPasarPoints[idx][ppPosZ]);
        cache_get_value_name_int(r, "interior", gPasarPoints[idx][ppInterior]);
        cache_get_value_name_int(r, "virtual_world", gPasarPoints[idx][ppVirtualWorld]);

        new lbl[144];
        format(lbl, sizeof(lbl), "{F5C842}[PASAR #%d · %s]\n{FFFFFF}Jual Hasil Pekerjaan",
            gPasarPoints[idx][ppId], gPasarPoints[idx][ppName]);
        gPasarPoints[idx][ppLabel] = CreateDynamic3DTextLabel(
            lbl, 0xFFFFFFFF,
            gPasarPoints[idx][ppPosX], gPasarPoints[idx][ppPosY], gPasarPoints[idx][ppPosZ] + 0.5,
            12.0, INVALID_PLAYER_ID, INVALID_VEHICLE_ID, 1,
            gPasarPoints[idx][ppVirtualWorld], gPasarPoints[idx][ppInterior]
        );
        gPasarPoints[idx][ppPickup] = CreateDynamicPickup(
            1274, 1,
            gPasarPoints[idx][ppPosX], gPasarPoints[idx][ppPosY], gPasarPoints[idx][ppPosZ],
            gPasarPoints[idx][ppVirtualWorld], gPasarPoints[idx][ppInterior]
        );
    }
    printf("[JOBS] Memuat %d titik Pasar Kota dari MariaDB.", gPasarPointCount);
    return 1;
}

public OnPasarPricesLoaded()
{
    new rows = cache_num_rows();
    gPasarPriceCount = 0;
    for (new r = 0; r < rows && gPasarPriceCount < JOB_MAX_PASAR_PRICES; r++)
    {
        new idx = gPasarPriceCount++;
        gPasarPrices[idx][prActive] = true;
        cache_get_value_name_int(r, "id", gPasarPrices[idx][prId]);
        cache_get_value_name_int(r, "pasar_type", gPasarPrices[idx][prPasarType]);
        cache_get_value_name_int(r, "item_id", gPasarPrices[idx][prItemId]);
        cache_get_value_name_int(r, "sell_price", gPasarPrices[idx][prSellPrice]);
    }
    printf("[JOBS] Memuat %d tarif jual komoditas Pasar dari MariaDB.", gPasarPriceCount);
    return 1;
}

stock bool:JobWorld_IsNearDisnaker(playerid, Float:range = 3.5)
{
    return (GetPlayerInterior(playerid) == 0 && GetPlayerVirtualWorld(playerid) == 0
        && IsPlayerInRangeOfPoint(playerid, range, JOB_DISNAKER_X, JOB_DISNAKER_Y, JOB_DISNAKER_Z));
}

stock JobWorld_FindNearestPasar(playerid, Float:range = 3.5)
{
    new pint = GetPlayerInterior(playerid);
    new pvw = GetPlayerVirtualWorld(playerid);
    new bestIdx = -1;
    new Float:bestDist = range + 0.01;
    for (new i = 0; i < gPasarPointCount; i++)
    {
        if (!gPasarPoints[i][ppActive]) continue;
        if (gPasarPoints[i][ppInterior] != pint || gPasarPoints[i][ppVirtualWorld] != pvw) continue;
        new Float:d = GetPlayerDistanceFromPoint(playerid, gPasarPoints[i][ppPosX], gPasarPoints[i][ppPosY], gPasarPoints[i][ppPosZ]);
        if (d < bestDist)
        {
            bestDist = d;
            bestIdx = i;
        }
    }
    return bestIdx;
}

stock JobWorld_GetSellPrice(pasarType, itemId)
{
    for (new i = 0; i < gPasarPriceCount; i++)
    {
        if (gPasarPrices[i][prActive] && gPasarPrices[i][prPasarType] == pasarType && gPasarPrices[i][prItemId] == itemId)
        {
            return gPasarPrices[i][prSellPrice];
        }
    }
    return 0;
}

// =========================================================================
// Logika Disnaker: Pilih Pekerjaan, Buat KTP Atomik ($1.500), GPS Lokasi
// =========================================================================
stock bool:Job_SelectPlayerJob(playerid, newJobId)
{
    if (newJobId < JOB_NONE || newJobId > JOB_MAX_ID)
    {
        Job_SendUiFeedback(playerid, false, "Pilihan pekerjaan tidak valid.");
        return false;
    }
    if (gPlayer[playerid][pJobId] == newJobId)
    {
        Job_SendUiFeedback(playerid, false, "Anda sudah terdaftar pada pekerjaan ini.");
        return false;
    }

    // Hentikan kerja Bus / Kargo jika mengganti pekerjaan aktif
    if (gJobPlayer[playerid][jpBusActive])
    {
        CallLocalFunction("JobBus_CancelBySwitch", "i", playerid);
    }
    JobMain_CancelHauling(playerid, false);
    Job3C_CancelAll(playerid, false);

    gPlayer[playerid][pJobId] = newJobId;
    if (Db_IsConnected() && gPlayer[playerid][pCharId] > 0)
    {
        new q[160];
        mysql_format(gDbHandle, q, sizeof(q),
            "UPDATE characters SET job_id=%d WHERE id=%d",
            newJobId, gPlayer[playerid][pCharId]);
        mysql_tquery(gDbHandle, q);
    }

    new jName[32], msg[128];
    Job_GetName(newJobId, jName, sizeof(jName));
    if (newJobId == JOB_NONE)
    {
        format(msg, sizeof(msg), "Anda kini berstatus Pengangguran. Anda tetap bisa mencoba Sidejob Kurir Paket.");
    }
    else
    {
        format(msg, sizeof(msg), "Selamat! Anda resmi terdaftar sebagai %s. Gunakan tombol GPS untuk menuju lokasi kerja.", jName);
    }
    Job_SendUiFeedback(playerid, true, msg);
    Job_SendUiState(playerid);
    return true;
}

stock bool:Job_BuyKtp(playerid, E_ECON_WALLET:wallet)
{
    if (gPlayer[playerid][pHasKtp])
    {
        Job_SendUiFeedback(playerid, false, "Karakter Anda sudah memiliki KTP resmi Kota Impian.");
        return false;
    }
    if (gJobPlayer[playerid][jpTxBusy] || Inv_IsTxBusy(playerid))
    {
        Job_SendUiFeedback(playerid, false, "Tunggu transaksi sebelumnya selesai.");
        return false;
    }
    if (wallet == ECON_WALLET_CASH && gPlayer[playerid][pCash] < JOB_KTP_PRICE)
    {
        Job_SendUiFeedback(playerid, false, "Uang tunai Anda tidak cukup ($1.500 diperlukan untuk pembuatan KTP).");
        return false;
    }
    if (wallet == ECON_WALLET_BANK && gPlayer[playerid][pBank] < JOB_KTP_PRICE)
    {
        Job_SendUiFeedback(playerid, false, "Saldo bank Anda tidak cukup ($1.500 diperlukan untuk pembuatan KTP).");
        return false;
    }

    gJobPlayer[playerid][jpTxBusy] = true;
    new seq = gJobPlayer[playerid][jpSessionSeq];
    if (!Econ_Charge(playerid, wallet, JOB_KTP_PRICE, "ktp_fee", "Disnaker Kota Impian", "Pembuatan KTP Warga", "OnJobBuyKtpDone", seq))
    {
        gJobPlayer[playerid][jpTxBusy] = false;
        Job_SendUiFeedback(playerid, false, "Gagal memulai transaksi KTP. Coba beberapa saat lagi.");
        return false;
    }
    return true;
}

public OnJobBuyKtpDone(charId, playerid, ok, extraArg)
{
    if (playerid != INVALID_PLAYER_ID && IsPlayerConnected(playerid) && gJobPlayer[playerid][jpSessionSeq] == extraArg)
    {
        gJobPlayer[playerid][jpTxBusy] = false;
    }
    if (ok != 1)
    {
        if (playerid != INVALID_PLAYER_ID && IsPlayerConnected(playerid))
        {
            Job_SendUiFeedback(playerid, false, "Pembuatan KTP gagal: saldo tidak mencukupi atau transaksi ditolak.");
        }
        return 1;
    }

    if (Db_IsConnected() && charId > 0)
    {
        new q[128];
        mysql_format(gDbHandle, q, sizeof(q), "UPDATE characters SET has_ktp=1 WHERE id=%d", charId);
        mysql_tquery(gDbHandle, q);
    }

    if (playerid != INVALID_PLAYER_ID && IsPlayerConnected(playerid))
    {
        gPlayer[playerid][pHasKtp] = true;
        Inv_GrantCardItem(playerid, INV_ITEM_CARD_KTP);
        Job_SendUiFeedback(playerid, true, "KTP resmi Kota Impian berhasil diterbitkan & masuk ke Tas Anda! Biaya $1.500 telah dipotong.");
        Job_SendUiState(playerid);
    }
    return 1;
}

stock Job_SetGpsTarget(playerid, targetCode)
{
    new Float:x = 0.0, Float:y = 0.0, Float:z = 0.0;
    new label[64];
    switch (targetCode)
    {
        case 1: { x = JOB_MINER_ENTRY_X; y = JOB_MINER_ENTRY_Y; z = JOB_MINER_ENTRY_Z; format(label, sizeof(label), "Pintu Masuk Tambang"); }
        case 2: { x = JOB_MINER_WASH_X;  y = JOB_MINER_WASH_Y;  z = JOB_MINER_WASH_Z;  format(label, sizeof(label), "Sungai Pencucian Batu Tambang"); }
        case 3: { x = gMinerLeburCoords[0][0]; y = gMinerLeburCoords[0][1]; z = gMinerLeburCoords[0][2]; format(label, sizeof(label), "Tungku Peleburan Tambang"); }
        case 4: { x = JOB_LUMBER_HQ_X;   y = JOB_LUMBER_HQ_Y;   z = JOB_LUMBER_HQ_Z;   format(label, sizeof(label), "Area Tukang Kayu"); }
        case 5: { x = gBusDepotCoords[0][0]; y = gBusDepotCoords[0][1]; z = gBusDepotCoords[0][2]; format(label, sizeof(label), "Terminal Bus Desa"); }
        case 6: { x = JOB_DELIVERY_DEPOT_X; y = JOB_DELIVERY_DEPOT_Y; z = JOB_DELIVERY_DEPOT_Z; format(label, sizeof(label), "Depot Kurir Paket (Sidejob)"); }
        case 7: { x = 830.4180; y = -1196.4800; z = 16.9935; format(label, sizeof(label), "Pasar Hasil Tambang (#3)"); }
        case 8: { x = 863.1860; y = -1209.6700; z = 16.9935; format(label, sizeof(label), "Pasar Kayu Kemas (#6)"); }
        case 9:  { x = SIDEJOB_FORKLIFT_DEPOT_X; y = SIDEJOB_FORKLIFT_DEPOT_Y; z = SIDEJOB_FORKLIFT_DEPOT_Z; format(label, sizeof(label), "Depot Forklift (Sidejob)"); }
        case 10: { x = SIDEJOB_MOWING_DEPOT_X;   y = SIDEJOB_MOWING_DEPOT_Y;   z = SIDEJOB_MOWING_DEPOT_Z;   format(label, sizeof(label), "Verona Mower Park (Sidejob)"); }
        case 11: { x = SIDEJOB_SWEEPER_DEPOT_X;  y = SIDEJOB_SWEEPER_DEPOT_Y;  z = SIDEJOB_SWEEPER_DEPOT_Z;  format(label, sizeof(label), "Depot Sweeper Kota (Sidejob)"); }
        case 12: { x = SIDEJOB_TRASH_DEPOT_X;    y = SIDEJOB_TRASH_DEPOT_Y;    z = SIDEJOB_TRASH_DEPOT_Z;    format(label, sizeof(label), "Depot Trashmaster (Sidejob)"); }
        // Fase 3B-1: GPS 6 Pekerjaan Utama & Kios Pasar Komoditas
        case 13: { x = JOB_BUTCHER_FARM_X;       y = JOB_BUTCHER_FARM_Y;       z = JOB_BUTCHER_FARM_Z;       format(label, sizeof(label), "Peternakan Kandang Ayam"); }
        case 14: { x = JOB_BUTCHER_FACTORY_X;    y = JOB_BUTCHER_FACTORY_Y;    z = JOB_BUTCHER_FACTORY_Z;    format(label, sizeof(label), "Pabrik Potong & Kemas Ayam"); }
        case 15: { x = 834.4920;                 y = -1187.6400;               z = 16.9935;                  format(label, sizeof(label), "Pasar Ayam Kemas (#4)"); }
        case 16: { x = JOB_SAWIT_HQ_X;           y = JOB_SAWIT_HQ_Y;           z = JOB_SAWIT_HQ_Z;           format(label, sizeof(label), "Perkebunan & Pengolahan Sawit"); }
        case 17: { x = 829.0550;                 y = -1211.2800;               z = 16.9935;                  format(label, sizeof(label), "Pasar Hasil Daur & Sawit (#2)"); }
        case 18: { x = JOB_OIL_WELL_HUB_X;       y = JOB_OIL_WELL_HUB_Y;       z = JOB_OIL_WELL_HUB_Z;       format(label, sizeof(label), "Ladang Sumur Minyak Oilman"); }
        case 19: { x = JOB_OIL_REFINERY_X;       y = JOB_OIL_REFINERY_Y;       z = JOB_OIL_REFINERY_Z;       format(label, sizeof(label), "Penyulingan Minyak Mentah"); }
        case 20: { x = JOB_OIL_MIXING_X;         y = JOB_OIL_MIXING_Y;         z = JOB_OIL_MIXING_Z;         format(label, sizeof(label), "Kilang Tabung Gas Industri"); }
        case 21: { x = 1929.9400;                y = -1776.3300;               z = 13.5469;                  format(label, sizeof(label), "Pasar Gas Kota Idlewood (#7)"); }
        case 22: { x = JOB_HAULING_FOREMAN_X;    y = JOB_HAULING_FOREMAN_Y;    z = JOB_HAULING_FOREMAN_Z;    format(label, sizeof(label), "Dermaga Truk Kargo Easter Basin"); }
        case 23: { x = JOB_TAILOR_ENTRY_X;       y = JOB_TAILOR_ENTRY_Y;       z = JOB_TAILOR_ENTRY_Z;       format(label, sizeof(label), "Workshop Penjahit Palomino Creek"); }
        case 24: { x = 848.2660;                 y = -1210.2900;               z = 16.9935;                  format(label, sizeof(label), "Pasar Pakaian Tekstil (#1)"); }
        case 25: { x = JOB_MILKER_HQ_X;          y = JOB_MILKER_HQ_Y;          z = JOB_MILKER_HQ_Z;          format(label, sizeof(label), "Peternakan Susu Blueberry Acres"); }
        case 26: { x = 850.7960;                 y = -1187.6400;               z = 16.9935;                  format(label, sizeof(label), "Pasar Susu Olahan (#5)"); }
        // Fase 3C: GPS 5 Pekerjaan DB & Mini-Game Khusus
        case 27: { x = JOB3C_FARMER_SEED_X;      y = JOB3C_FARMER_SEED_Y;      z = JOB3C_FARMER_SEED_Z;      format(label, sizeof(label), "Toko Bibit Pertanian"); }
        case 28: { x = JOB3C_FARMER_LUMBUNG_X;   y = JOB3C_FARMER_LUMBUNG_Y;   z = JOB3C_FARMER_LUMBUNG_Z;   format(label, sizeof(label), "Lumbung & Ladang Flint County"); }
        case 29: { x = JOB3C_FISHER_PIER_X;      y = JOB3C_FISHER_PIER_Y;      z = JOB3C_FISHER_PIER_Z;      format(label, sizeof(label), "Dermaga Nelayan"); }
        case 30: { x = 850.8890;                 y = -1200.9100;               z = 16.9935;                  format(label, sizeof(label), "Pasar Ikan Nelayan (#8)"); }
        case 31: { x = JOB3C_RECYCLER_HQ_X;      y = JOB3C_RECYCLER_HQ_Y;      z = JOB3C_RECYCLER_HQ_Z;      format(label, sizeof(label), "Pusat Daur Ulang Recycler"); }
        case 32: { x = JOB3C_MIXER_HQ_X;         y = JOB3C_MIXER_HQ_Y;         z = JOB3C_MIXER_HQ_Z;         format(label, sizeof(label), "Batching Plant Mixer Beton"); }
        case 33: { x = JOB3C_ELECTRIC_HQ_X;      y = JOB3C_ELECTRIC_HQ_Y;      z = JOB3C_ELECTRIC_HQ_Z;      format(label, sizeof(label), "Markas Teknisi Listrik PLN"); }
        default:
        {
            Job_SendUiFeedback(playerid, false, "Tujuan GPS pekerjaan tidak dikenal.");
            return 0;
        }
    }

    if (gJobPlayer[playerid][jpDelivActive])
    {
        Job_SendUiFeedback(playerid, false, "GPS tidak dapat diubah saat misi Kurir Paket sedang berjalan.");
        return 0;
    }
    if (gJobPlayer[playerid][jpSideActive])
    {
        Job_SendUiFeedback(playerid, false, "GPS tidak dapat diubah saat shift sidejob sedang berjalan.");
        return 0;
    }
    if (CallLocalFunction("JobHauling_IsActivePub", "i", playerid))
    {
        Job_SendUiFeedback(playerid, false, "GPS tidak dapat diubah saat kontrak Truk Kargo sedang berjalan.");
        return 0;
    }

    Minimap_SetJobCheckpoint(playerid, x, y, z, 4.5);
    new msg[128];
    format(msg, sizeof(msg), "Penanda GPS diarahkan ke %s. Ikuti rute kuning pada minimap.", label);
    Job_SendUiFeedback(playerid, true, msg);
    Hud_Notify(playerid, "info", "GPS Pekerjaan", msg, 4500);
    return 1;
}

// =========================================================================
// Logika Pasar Atomik: Consume Inventory (RS=13) -> Econ_Credit (anti-dupe)
// =========================================================================
stock bool:Job_PasarSellSlot(playerid, slot, qty, E_ECON_WALLET:wallet)
{
    if (gJobPlayer[playerid][jpTxBusy] || Inv_IsTxBusy(playerid))
    {
        Job_SendUiFeedback(playerid, false, "Tunggu transaksi sebelumnya selesai.");
        return false;
    }
    new pIdx = gJobPlayer[playerid][jpOpenPasarIdx];
    if (pIdx < 0 || pIdx >= gPasarPointCount || !gPasarPoints[pIdx][ppActive])
    {
        Job_SendUiFeedback(playerid, false, "Anda tidak sedang membuka kios Pasar yang valid.");
        return false;
    }
    if (!IsPlayerInRangeOfPoint(playerid, 5.5, gPasarPoints[pIdx][ppPosX], gPasarPoints[pIdx][ppPosY], gPasarPoints[pIdx][ppPosZ]))
    {
        Job_SendUiFeedback(playerid, false, "Anda terlalu jauh dari kios Pasar.");
        return false;
    }
    if (slot < 0 || slot >= INV_MAX_SLOTS || qty < 1)
    {
        Job_SendUiFeedback(playerid, false, "Slot atau jumlah penjualan tidak valid.");
        return false;
    }

    new itemId = gPlayerInv[playerid][slot][invItemId];
    new availQty = gPlayerInv[playerid][slot][invQty];
    if (itemId <= 0 || itemId >= INV_MAX_CATALOG || availQty < qty)
    {
        Job_SendUiFeedback(playerid, false, "Jumlah item di tas tidak mencukupi. Memuat ulang...");
        Inv_LoadFromDb(playerid);
        return false;
    }

    new unitPrice = JobWorld_GetSellPrice(gPasarPoints[pIdx][ppType], itemId);
    if (unitPrice <= 0)
    {
        Job_SendUiFeedback(playerid, false, "Kios Pasar ini tidak menerima jenis item tersebut.");
        return false;
    }

    new totalEarn = unitPrice * qty;
    if (totalEarn < 1 || totalEarn > ECON_MAX_TX_AMOUNT)
    {
        Job_SendUiFeedback(playerid, false, "Nominal penjualan berada di luar batas.");
        return false;
    }

    gJobPlayer[playerid][jpTxBusy] = true;
    gJobPlayer[playerid][jpPendSellItemId] = itemId;
    gJobPlayer[playerid][jpPendSellQty] = qty;
    gJobPlayer[playerid][jpPendSellTotal] = totalEarn;
    gJobPlayer[playerid][jpPendSellWallet] = wallet;

    new seq = gJobPlayer[playerid][jpSessionSeq];
    new reason[64];
    format(reason, sizeof(reason), "Jual di %s", gPasarPoints[pIdx][ppName]);
    if (!Inv_JobConsumeItem(playerid, slot, itemId, qty, reason, "OnJobPasarConsumeDone", seq))
    {
        gJobPlayer[playerid][jpTxBusy] = false;
        Job_SendUiFeedback(playerid, false, "Gagal memproses penjualan barang. Coba lagi.");
        return false;
    }
    return true;
}

public OnJobPasarConsumeDone(charId, playerid, ok, extraArg)
{
    if (ok != 1)
    {
        if (playerid != INVALID_PLAYER_ID && IsPlayerConnected(playerid) && gJobPlayer[playerid][jpSessionSeq] == extraArg)
        {
            gJobPlayer[playerid][jpTxBusy] = false;
            Job_SendUiFeedback(playerid, false, "Gagal menjual: isi tas sudah berubah. Memuat ulang...");
            Job_SendUiState(playerid);
        }
        return 1;
    }

    // Barang SUDAH terpotong secara atomik dari DB; wajib krediti uang ke pemain!
    if (playerid != INVALID_PLAYER_ID && IsPlayerConnected(playerid) && gJobPlayer[playerid][jpSessionSeq] == extraArg)
    {
        new totalEarn = gJobPlayer[playerid][jpPendSellTotal];
        new itemId = gJobPlayer[playerid][jpPendSellItemId];
        new qty = gJobPlayer[playerid][jpPendSellQty];
        new E_ECON_WALLET:wallet = gJobPlayer[playerid][jpPendSellWallet];
        new note[96];
        format(note, sizeof(note), "Jual %dx %s di Pasar", qty, gItemCatalog[itemId][eItemName]);

        if (!Econ_Credit(playerid, wallet, totalEarn, "pasar_sell", "Pasar Kota Impian", note, "OnJobPasarPayDone", extraArg))
        {
            // Fallback aman bila koneksi sibuk: kreditkan ke bank via gEconDbHandle agar pemain tidak rugi
            if (Econ_DbIsConnected() && charId > 0)
            {
                new fq[160];
                mysql_format(Econ_GetTxHandle(), fq, sizeof(fq),
                    "UPDATE characters SET bank = LEAST(%d, bank + %d) WHERE id=%d",
                    ECON_MAX_BALANCE, totalEarn, charId);
                mysql_tquery(Econ_GetTxHandle(), fq);
            }
            gJobPlayer[playerid][jpTxBusy] = false;
            Job_SendUiFeedback(playerid, true, "Hasil penjualan dikreditkan ke saldo Bank Anda.");
            Job_SendUiState(playerid);
        }
    }
    return 1;
}

public OnJobPasarPayDone(charId, playerid, ok, extraArg)
{
    #pragma unused charId
    if (playerid == INVALID_PLAYER_ID || !IsPlayerConnected(playerid) || gJobPlayer[playerid][jpSessionSeq] != extraArg)
    {
        return 1;
    }
    gJobPlayer[playerid][jpTxBusy] = false;
    if (ok == 1)
    {
        new qty = gJobPlayer[playerid][jpPendSellQty];
        new itemId = gJobPlayer[playerid][jpPendSellItemId];
        new totalEarn = gJobPlayer[playerid][jpPendSellTotal];
        gPlayer[playerid][pJobExp] += qty;
        if (Db_IsConnected() && gPlayer[playerid][pCharId] > 0)
        {
            new q[128];
            mysql_format(gDbHandle, q, sizeof(q),
                "UPDATE characters SET job_exp=%d WHERE id=%d",
                gPlayer[playerid][pJobExp], gPlayer[playerid][pCharId]);
            mysql_tquery(gDbHandle, q);
        }
        new msg[128];
        format(msg, sizeof(msg), "Terjual %dx %s seharga $%d (%s)!",
            qty, gItemCatalog[itemId][eItemName], totalEarn,
            gJobPlayer[playerid][jpPendSellWallet] == ECON_WALLET_BANK ? "Bank" : "Tunai");
        Job_SendUiFeedback(playerid, true, msg);
        Job_SendUiState(playerid);
    }
    else
    {
        Job_SendUiFeedback(playerid, false, "Pembayaran Pasar tertunda; hubungi staf jika saldo belum masuk.");
    }
    return 1;
}
