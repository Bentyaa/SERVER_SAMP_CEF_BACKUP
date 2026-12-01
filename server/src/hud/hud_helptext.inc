#if defined _SRC_HUD_HELPTEXT_INC
    #endinput
#endif
#define _SRC_HUD_HELPTEXT_INC

// Sistem Deteksi Proximity GF-UI Left Help Text (dijalankan pada OnHudTick 500ms, 100% change-detected):
//   - Penanda 3D Text di dunia hanya menampilkan INFO lokasi (nama, tarif, keterangan).
//   - Petunjuk tombol/perintah muncul otomatis di sisi KIRI layar (GF-UI Help Text) saat pemain mendekati penanda.

stock HudHelp_CheckPlayer(playerid)
{
    if (!IsPlayerConnected(playerid) || !gPlayer[playerid][pLoggedIn] || !gPlayer[playerid][pHudOpen])
    {
        return 0;
    }

    // Sembunyikan help text jika pingsan, spectate, atau sedang membuka panel modal CEF
    if (gPlayer[playerid][pKnockedDown]
        || GetPlayerState(playerid) == PLAYER_STATE_SPECTATING
        || gPlayer[playerid][pInvOpen]
        || gPlayer[playerid][pBankOpen]
        || gPlayer[playerid][pShopOpen]
        || gPlayer[playerid][pAdminPanelOpen]
        || gPlayer[playerid][pTicketOpen]
        || gPlayer[playerid][pVehicleUiOpen]
        || gPlayer[playerid][pJobUiOpen]
        || gPlayer[playerid][pFactionUiOpen]
        || gPlayer[playerid][pPhoneOpen]
        || gPlayer[playerid][pWardrobeOpen]
        || gPlayer[playerid][pRadialOpen]
        || gPlayer[playerid][pVehCtrlOpen]
        || gPlayer[playerid][pGarageUiOpen]
        || gPlayer[playerid][pDocsOpen]
        || gPlayer[playerid][pBillingOpen]
        || gPlayer[playerid][pPaydayUiOpen]
        || gPlayer[playerid][pOxTargetFocused]
        || gPlayer[playerid][pChatUiFocused]
        || OxTarget_IsActive(playerid)
        || gPlayer[playerid][pHudSettingsOpen])
    {
        Hud_ForceHideHelpText(playerid);
        return 0;
    }

    new pInt = GetPlayerInterior(playerid);
    new pVw = GetPlayerVirtualWorld(playerid);
    new bool:inVeh = IsPlayerInAnyVehicle(playerid);
    new bool:isDriver = (GetPlayerState(playerid) == PLAYER_STATE_DRIVER);

    // 1. Kendaraan: Showroom, Garasi Umum, SPBU, Rental, Asuransi
    if (pInt == 0 && pVw == 0 && IsPlayerInRangeOfPoint(playerid, 4.5, VEH_SHOWROOM_X, VEH_SHOWROOM_Y, VEH_SHOWROOM_Z))
    {
        Hud_ShowHelpText(playerid, "ALT", "Buka Showroom Kendaraan (/showroom)");
        return 1;
    }

    for (new i = 0; i < gPublicGarageCount; i++)
    {
        if (!gPublicGarages[i][pgActive]) continue;
        if (gPublicGarages[i][pgInterior] == pInt && gPublicGarages[i][pgVirtualWorld] == pVw
            && IsPlayerInRangeOfPoint(playerid, 5.5, gPublicGarages[i][pgPosX], gPublicGarages[i][pgPosY], gPublicGarages[i][pgPosZ]))
        {
            if (isDriver) Hud_ShowHelpText(playerid, "H", "Simpan kendaraan ke Garasi ([ALT] Buka Garasi)");
            else Hud_ShowHelpText(playerid, "ALT", "Buka Garasi Umum (/garasi)");
            return 1;
        }
    }

    for (new i = 0; i < gFuelStationCount; i++)
    {
        if (!gFuelStations[i][fsActive]) continue;
        new Float:rad = gFuelStations[i][fsRadius] > 1.0 ? gFuelStations[i][fsRadius] : 8.0;
        if (gFuelStations[i][fsInterior] == pInt && gFuelStations[i][fsVirtualWorld] == pVw
            && IsPlayerInRangeOfPoint(playerid, rad, gFuelStations[i][fsPosX], gFuelStations[i][fsPosY], gFuelStations[i][fsPosZ]))
        {
            if (inVeh) Hud_ShowHelpText(playerid, "ALT", "Isi Bensin (/isibensin — matikan mesin dengan [CTRL])");
            else Hud_ShowHelpText(playerid, "ALT", "Stasiun SPBU — Naik kendaraan untuk /isibensin");
            return 1;
        }
    }

    for (new i = 0; i < gVehRentalCount; i++)
    {
        if (!gVehRentals[i][rpActive]) continue;
        if (gVehRentals[i][rpInterior] == pInt && gVehRentals[i][rpVirtualWorld] == pVw
            && IsPlayerInRangeOfPoint(playerid, 4.5, gVehRentals[i][rpPosX], gVehRentals[i][rpPosY], gVehRentals[i][rpPosZ]))
        {
            Hud_ShowHelpText(playerid, "ALT", "Sewa Kendaraan Rental (/rental)");
            return 1;
        }
    }

    for (new i = 0; i < gInsuranceOfficeCount; i++)
    {
        if (!gInsuranceOffices[i][ioActive]) continue;
        if (gInsuranceOffices[i][ioInterior] == pInt && gInsuranceOffices[i][ioVirtualWorld] == pVw
            && IsPlayerInRangeOfPoint(playerid, 4.5, gInsuranceOffices[i][ioPosX], gInsuranceOffices[i][ioPosY], gInsuranceOffices[i][ioPosZ]))
        {
            Hud_ShowHelpText(playerid, "ALT", "Klaim Asuransi Kendaraan (/asuransi)");
            return 1;
        }
    }

    // 2. Ekonomi & Inventory: Kantor Bank, Loket Payday, ATM, Warung/Toko/Apotek, Loker Penyimpanan
    if (Atm_IsPlayerNearBankBranch(playerid, 4.0))
    {
        Hud_ShowHelpText(playerid, "/bank", "Buka Teller Kantor Bank (Setor, Tarik, Transfer)");
        return 1;
    }
    if (Atm_IsPlayerNearPaydayPoint(playerid, 4.0))
    {
        Hud_ShowHelpText(playerid, "/payday", "Buka Loket Klaim Payday Balai Kota");
        return 1;
    }
    for (new i = 0; i < ECON_MAX_ATMS; i++)
    {
        if (!gAtms[i][atmUsed]) continue;
        if (gAtms[i][atmInterior] == pInt && gAtms[i][atmVw] == pVw
            && IsPlayerInRangeOfPoint(playerid, 3.0, gAtms[i][atmX], gAtms[i][atmY], gAtms[i][atmZ]))
        {
            Hud_ShowHelpText(playerid, "/atm", "Akses Mesin ATM (Penarikan Tunai)");
            return 1;
        }
    }

    for (new i = 0; i < INV_MAX_SHOPS; i++)
    {
        if (!gShops[i][shActive]) continue;
        if (gShops[i][shInterior] == pInt && gShops[i][shVirtualWorld] == pVw
            && IsPlayerInRangeOfPoint(playerid, 3.5, gShops[i][shPosX], gShops[i][shPosY], gShops[i][shPosZ]))
        {
            Hud_ShowHelpText(playerid, "/warung", "Belanja Kebutuhan di Toko / Warung");
            return 1;
        }
    }

    for (new i = 0; i < INV_MAX_STORAGES; i++)
    {
        if (!gStorages[i][stActive]) continue;
        if (gStorages[i][stInterior] == pInt && gStorages[i][stVirtualWorld] == pVw
            && IsPlayerInRangeOfPoint(playerid, 3.5, gStorages[i][stPosX], gStorages[i][stPosY], gStorages[i][stPosZ]))
        {
            Hud_ShowHelpText(playerid, "/loker", "Buka Loker Penyimpanan (/loker pribadi)");
            return 1;
        }
    }

    // 3. Pekerjaan: Disnaker, Pasar, Penambang, Tukang Kayu, Terminal Bus, Depot & Van Kurir
    if (pInt == 0 && pVw == 0 && IsPlayerInRangeOfPoint(playerid, 4.5, JOB_DISNAKER_X, JOB_DISNAKER_Y, JOB_DISNAKER_Z))
    {
        Hud_ShowHelpText(playerid, "ALT", "Buka Panel Disnaker & KTP (/disnaker)");
        return 1;
    }

    for (new i = 0; i < gPasarPointCount; i++)
    {
        if (!gPasarPoints[i][ppActive]) continue;
        if (gPasarPoints[i][ppInterior] == pInt && gPasarPoints[i][ppVirtualWorld] == pVw
            && IsPlayerInRangeOfPoint(playerid, 4.0, gPasarPoints[i][ppPosX], gPasarPoints[i][ppPosY], gPasarPoints[i][ppPosZ]))
        {
            Hud_ShowHelpText(playerid, "ALT", "Jual Hasil Pekerjaan di Pasar (/pasar)");
            return 1;
        }
    }

    if (pInt == 10 && !inVeh)
    {
        for (new i = 0; i < JOB_MINER_STONE_COUNT; i++)
        {
            if (IsPlayerInRangeOfPoint(playerid, 2.8, gMinerStoneCoords[i][0], gMinerStoneCoords[i][1], gMinerStoneCoords[i][2]))
            {
                Hud_ShowHelpText(playerid, "ALT", "Gali Batu Tambang (/tambang)");
                return 1;
            }
        }
    }

    if (pInt == 0 && pVw == 0 && !inVeh)
    {
        if (IsPlayerInRangeOfPoint(playerid, 10.0, JOB_MINER_WASH_X, JOB_MINER_WASH_Y, JOB_MINER_WASH_Z))
        {
            Hud_ShowHelpText(playerid, "ALT", "Cuci 2x Batu Kotor di Sungai (/cuci)");
            return 1;
        }
        for (new i = 0; i < JOB_MINER_LEBUR_COUNT; i++)
        {
            if (IsPlayerInRangeOfPoint(playerid, 3.2, gMinerLeburCoords[i][0], gMinerLeburCoords[i][1], gMinerLeburCoords[i][2]))
            {
                Hud_ShowHelpText(playerid, "ALT", "Lebur 2x Batu Bersih di Tungku (/lebur)");
                return 1;
            }
        }
        for (new i = 0; i < JOB_LUMBER_TREE_COUNT; i++)
        {
            if (IsPlayerInRangeOfPoint(playerid, 3.2, gLumberTreeCoords[i][0], gLumberTreeCoords[i][1], gLumberTreeCoords[i][2]))
            {
                Hud_ShowHelpText(playerid, "ALT", "Tebang Pohon Kayu (/tebang)");
                return 1;
            }
        }
        for (new i = 0; i < JOB_LUMBER_PROC_COUNT; i++)
        {
            if (IsPlayerInRangeOfPoint(playerid, 3.5, gLumberProcCoords[i][0], gLumberProcCoords[i][1], gLumberProcCoords[i][2]))
            {
                Hud_ShowHelpText(playerid, "ALT", "Olah & Kemas 2x Kayu Mentah (/kemaskayu)");
                return 1;
            }
        }
        for (new i = 0; i < 3; i++)
        {
            if (IsPlayerInRangeOfPoint(playerid, 4.5, gBusDepotCoords[i][0], gBusDepotCoords[i][1], gBusDepotCoords[i][2]))
            {
                Hud_ShowHelpText(playerid, "ALT", "Mulai Shift Supir Bus (/mulaibus)");
                return 1;
            }
        }
        if (IsPlayerInRangeOfPoint(playerid, 4.5, JOB_DELIVERY_DEPOT_X, JOB_DELIVERY_DEPOT_Y, JOB_DELIVERY_DEPOT_Z))
        {
            Hud_ShowHelpText(playerid, "ALT", "Mulai Sidejob Kurir Paket (/mulaikurir)");
            return 1;
        }
        if (gJobPlayer[playerid][jpDelivActive] && !gJobPlayer[playerid][jpDelivReturning])
        {
            new vid = gJobPlayer[playerid][jpDelivVehId];
            if (vid != INVALID_VEHICLE_ID && IsValidVehicle(vid))
            {
                new Float:vx, Float:vy, Float:vz;
                GetVehiclePos(vid, vx, vy, vz);
                if (IsPlayerInRangeOfPoint(playerid, 4.5, vx, vy, vz))
                {
                    Hud_ShowHelpText(playerid, "ALT", gJobPlayer[playerid][jpDelivCarrying] ? "Taruh Kardus Paket ke Van ([H])" : "Angkat Kardus Paket dari Van ([H])");
                    return 1;
                }
            }
        }
    }

    // 4. Faksi & Kriminal: Panel Duty, Brankas, Garasi Dinas, Komponen, Olah/Mixer, Pasar Gelap, Robbery/Ladang/Uranium/Hunting
    if (pInt == 0 && pVw == 0)
    {
        for (new fid = 1; fid <= FACTION_MAX_ID; fid++)
        {
            if (!gFactions[fid][fdActive]) continue;
            if (IsPlayerInRangeOfPoint(playerid, 4.0, gFactions[fid][fdDutyX], gFactions[fid][fdDutyY], gFactions[fid][fdDutyZ]))
            {
                Hud_ShowHelpText(playerid, "ALT", "Buka Panel Duty Faksi (/duty)");
                return 1;
            }
            if (IsPlayerInRangeOfPoint(playerid, 3.8, gFactions[fid][fdBrankasX], gFactions[fid][fdBrankasY], gFactions[fid][fdBrankasZ]))
            {
                Hud_ShowHelpText(playerid, "ALT", "Akses Brankas Faksi (/brankas)");
                return 1;
            }
            if (IsPlayerInRangeOfPoint(playerid, 4.5, gFactions[fid][fdGarageX], gFactions[fid][fdGarageY], gFactions[fid][fdGarageZ]))
            {
                Hud_ShowHelpText(playerid, "ALT", "Garasi Kendaraan Dinas Faksi (/fveh)");
                return 1;
            }
        }
        if (IsPlayerInRangeOfPoint(playerid, 4.5, FACTION_COMP_STORE_X, FACTION_COMP_STORE_Y, FACTION_COMP_STORE_Z))
        {
            Hud_ShowHelpText(playerid, "ALT", "Beli Komponen Bengkel (/belikomponen)");
            return 1;
        }
        if (IsPlayerInRangeOfPoint(playerid, 4.5, CRIME_KANABIS_OLAH_X, CRIME_KANABIS_OLAH_Y, CRIME_KANABIS_OLAH_Z))
        {
            Hud_ShowHelpText(playerid, "ALT", "Olah 2x Daun Kanabis (/olahkanabis)");
            return 1;
        }
        if (IsPlayerInRangeOfPoint(playerid, 4.5, CRIME_URANIUM_MIX_X, CRIME_URANIUM_MIX_Y, CRIME_URANIUM_MIX_Z))
        {
            Hud_ShowHelpText(playerid, "ALT", "Proses 2x Bijih Uranium (/olahuranium)");
            return 1;
        }
        if (IsPlayerInRangeOfPoint(playerid, 4.5, CRIME_BLACKMARKET_X, CRIME_BLACKMARKET_Y, CRIME_BLACKMARKET_Z))
        {
            Hud_ShowHelpText(playerid, "ALT", "Jual Barang di Pasar Gelap (/jualgelap)");
            return 1;
        }
    }

    for (new i = 0; i < gRobberyCount; i++)
    {
        if (!gRobberyNodes[i][cnActive]) continue;
        if (gRobberyNodes[i][cnInterior] == pInt && gRobberyNodes[i][cnVirtualWorld] == pVw
            && IsPlayerInRangeOfPoint(playerid, 3.0, gRobberyNodes[i][cnPosX], gRobberyNodes[i][cnPosY], gRobberyNodes[i][cnPosZ]))
        {
            Hud_ShowHelpText(playerid, "ALT", "Bobol Brankas Perampokan (/rampok)");
            return 1;
        }
    }
    for (new i = 0; i < gLadangCount; i++)
    {
        if (!gLadangNodes[i][cnActive]) continue;
        if (gLadangNodes[i][cnInterior] == pInt && gLadangNodes[i][cnVirtualWorld] == pVw
            && IsPlayerInRangeOfPoint(playerid, 2.8, gLadangNodes[i][cnPosX], gLadangNodes[i][cnPosY], gLadangNodes[i][cnPosZ]))
        {
            Hud_ShowHelpText(playerid, "ALT", "Panen Tanaman Kanabis (/panen)");
            return 1;
        }
    }
    for (new i = 0; i < gUraniumCount; i++)
    {
        if (!gUraniumNodes[i][cnActive]) continue;
        if (gUraniumNodes[i][cnInterior] == pInt && gUraniumNodes[i][cnVirtualWorld] == pVw
            && IsPlayerInRangeOfPoint(playerid, 2.8, gUraniumNodes[i][cnPosX], gUraniumNodes[i][cnPosY], gUraniumNodes[i][cnPosZ]))
        {
            Hud_ShowHelpText(playerid, "ALT", "Ambil Bijih Uranium (/ambiluranium)");
            return 1;
        }
    }
    for (new i = 0; i < gHuntingCount; i++)
    {
        if (!gHuntingNodes[i][cnActive]) continue;
        if (gHuntingNodes[i][cnInterior] == pInt && gHuntingNodes[i][cnVirtualWorld] == pVw
            && IsPlayerInRangeOfPoint(playerid, 3.2, gHuntingNodes[i][cnPosX], gHuntingNodes[i][cnPosY], gHuntingNodes[i][cnPosZ]))
        {
            Hud_ShowHelpText(playerid, "ALT", "Buru Rusa Liar (/buru)");
            return 1;
        }
    }

    // 5. Lifestyle: Toko Baju & Toko Aksesoris
    for (new i = 0; i < gClothShopCount; i++)
    {
        if (!gClothShops[i][csActive]) continue;
        if (gClothShops[i][csInt] == pInt && gClothShops[i][csVw] == pVw
            && IsPlayerInRangeOfPoint(playerid, 4.0, gClothShops[i][csX], gClothShops[i][csY], gClothShops[i][csZ]))
        {
            Hud_ShowHelpText(playerid, "ALT", gClothShops[i][csType] == 2 ? "Buka Toko Aksesoris & Fashion (/fashion)" : "Buka Toko Baju & Wardrobe (/baju)");
            return 1;
        }
    }

    // 6. Dunia: Dokter RS, Pintu Interior, Gerbang, Keypad, Palang Tol
    if ((pInt == 0 && pVw == 0 && IsPlayerInRangeOfPoint(playerid, 4.0, WORLD_RS_EXT_X, WORLD_RS_EXT_Y, WORLD_RS_EXT_Z))
        || (pInt == WORLD_RS_INT_ID && pVw == WORLD_RS_INT_VW && IsPlayerInRangeOfPoint(playerid, 4.0, WORLD_RS_INT_X, WORLD_RS_INT_Y, WORLD_RS_INT_Z)))
    {
        Hud_ShowHelpText(playerid, "/berobat", "Pulihkan Kesehatan ke Dokter RS ($150)");
        return 1;
    }

    for (new i = 0; i < gWorldTollCount; i++)
    {
        if (!gWorldTolls[i][wtActive]) continue;
        if (pInt == 0 && pVw == 0 && IsPlayerInRangeOfPoint(playerid, 7.5, gWorldTolls[i][wtLabelX], gWorldTolls[i][wtLabelY], gWorldTolls[i][wtLabelZ]))
        {
            Hud_ShowHelpText(playerid, "H", "Klakson / [/tol] untuk Bayar Gerbang Tol");
            return 1;
        }
    }

    for (new i = 0; i < gWorldButtonCount; i++)
    {
        if (!gWorldButtons[i][wbActive]) continue;
        if (gWorldButtons[i][wbInterior] == pInt && gWorldButtons[i][wbVw] == pVw
            && IsPlayerInRangeOfPoint(playerid, 2.6, gWorldButtons[i][wbBtnX], gWorldButtons[i][wbBtnY], gWorldButtons[i][wbBtnZ]))
        {
            Hud_ShowHelpText(playerid, "F", "Tekan Keypad Akses Pintu (/tombol)");
            return 1;
        }
    }

    for (new i = 0; i < gWorldDoorCount; i++)
    {
        if (!gWorldDoors[i][wdActive]) continue;
        if (gWorldDoors[i][wdExtInt] == pInt && gWorldDoors[i][wdExtVw] == pVw
            && IsPlayerInRangeOfPoint(playerid, 2.8, gWorldDoors[i][wdExtX], gWorldDoors[i][wdExtY], gWorldDoors[i][wdExtZ]))
        {
            Hud_ShowHelpText(playerid, "F", "Masuk Bangunan ([ENTER])");
            return 1;
        }
        if ((gWorldDoors[i][wdIntX] != 0.0 || gWorldDoors[i][wdIntY] != 0.0 || gWorldDoors[i][wdIntZ] != 0.0)
            && gWorldDoors[i][wdIntInt] == pInt && gWorldDoors[i][wdIntVw] == pVw
            && IsPlayerInRangeOfPoint(playerid, 2.8, gWorldDoors[i][wdIntX], gWorldDoors[i][wdIntY], gWorldDoors[i][wdIntZ]))
        {
            Hud_ShowHelpText(playerid, "F", "Keluar Bangunan ([ENTER])");
            return 1;
        }
    }

    for (new i = 0; i < gWorldGateCount; i++)
    {
        if (!gWorldGates[i][wgActive]) continue;
        if (gWorldGates[i][wgInterior] == pInt && gWorldGates[i][wgVw] == pVw
            && IsPlayerInRangeOfPoint(playerid, 7.0, gWorldGates[i][wgCX], gWorldGates[i][wgCY], gWorldGates[i][wgCZ]))
        {
            Hud_ShowHelpText(playerid, "H", "Buka / Tutup Gerbang (/gate)");
            return 1;
        }
    }

    Hud_HideHelpText(playerid);
    return 0;
}
