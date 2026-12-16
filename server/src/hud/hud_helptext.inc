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
        || gPlayer[playerid][pPropertyOpen]
        || gPlayer[playerid][pModshopOpen]
        || gPlayer[playerid][pCraftingOpen]
        || gPlayer[playerid][pOxTargetFocused]
        || gPlayer[playerid][pChatUiFocused]
        || OxTarget_IsActive(playerid)
        || gPlayer[playerid][pHudSettingsOpen])
    {
        Hud_HideHelpText(playerid);
        return 0;
    }

    new pInt = GetPlayerInterior(playerid);
    new pVw = GetPlayerVirtualWorld(playerid);
    new bool:inVeh = IsPlayerInAnyVehicle(playerid);
    new bool:isDriver = (GetPlayerState(playerid) == PLAYER_STATE_DRIVER);

    // 1. Kendaraan: Showroom, Garasi Umum, SPBU, Rental, Asuransi
    if (pInt == 0 && pVw == 0 && IsPlayerInRangeOfPoint(playerid, 4.5, VEH_SHOWROOM_X, VEH_SHOWROOM_Y, VEH_SHOWROOM_Z))
    {
        Hud_ShowHelpText(playerid, "ALT", "Tahan ALT (Otot Mata) untuk Showroom Kendaraan");
        return 1;
    }

    for (new i = 0; i < gPublicGarageCount; i++)
    {
        if (!gPublicGarages[i][pgActive]) continue;
        if (gPublicGarages[i][pgInterior] == pInt && gPublicGarages[i][pgVirtualWorld] == pVw
            && IsPlayerInRangeOfPoint(playerid, 5.5, gPublicGarages[i][pgPosX], gPublicGarages[i][pgPosY], gPublicGarages[i][pgPosZ]))
        {
            if (isDriver) Hud_ShowHelpText(playerid, "E", "Simpan kendaraan ke Garasi Umum");
            else Hud_ShowHelpText(playerid, "E", "Buka Garasi Umum");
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
            if (inVeh) Hud_ShowHelpText(playerid, "ALT", "Matikan mesin [CTRL], turun & bidik Pompa SPBU (Otot Mata)");
            else Hud_ShowHelpText(playerid, "ALT", "Tahan ALT (Otot Mata) bidik Pompa SPBU");
            return 1;
        }
    }

    for (new i = 0; i < gVehRentalCount; i++)
    {
        if (!gVehRentals[i][rpActive]) continue;
        if (gVehRentals[i][rpInterior] == pInt && gVehRentals[i][rpVirtualWorld] == pVw
            && IsPlayerInRangeOfPoint(playerid, 4.5, gVehRentals[i][rpPosX], gVehRentals[i][rpPosY], gVehRentals[i][rpPosZ]))
        {
            Hud_ShowHelpText(playerid, "ALT", "Tahan ALT (Otot Mata) bidik NPC Rental Kendaraan");
            return 1;
        }
    }

    for (new i = 0; i < gInsuranceOfficeCount; i++)
    {
        if (!gInsuranceOffices[i][ioActive]) continue;
        if (gInsuranceOffices[i][ioInterior] == pInt && gInsuranceOffices[i][ioVirtualWorld] == pVw
            && IsPlayerInRangeOfPoint(playerid, 4.5, gInsuranceOffices[i][ioPosX], gInsuranceOffices[i][ioPosY], gInsuranceOffices[i][ioPosZ]))
        {
            Hud_ShowHelpText(playerid, "ALT", "Tahan ALT (Otot Mata) bidik NPC Asuransi Kendaraan");
            return 1;
        }
    }

    // 2. Ekonomi & Inventory: Kantor Bank, Loket Payday, ATM, Warung/Toko/Apotek, Loker Penyimpanan
    if (Atm_IsPlayerNearBankBranch(playerid, 4.0))
    {
        Hud_ShowHelpText(playerid, "ALT", "Tahan ALT (Otot Mata) untuk Teller Kantor Bank");
        return 1;
    }
    if (Atm_IsPlayerNearPaydayPoint(playerid, 4.0))
    {
        Hud_ShowHelpText(playerid, "ALT", "Tahan ALT (Otot Mata) untuk Loket Klaim Payday");
        return 1;
    }
    for (new i = 0; i < ECON_MAX_ATMS; i++)
    {
        if (!gAtms[i][atmUsed]) continue;
        if (gAtms[i][atmInterior] == pInt && gAtms[i][atmVw] == pVw
            && IsPlayerInRangeOfPoint(playerid, 3.0, gAtms[i][atmX], gAtms[i][atmY], gAtms[i][atmZ]))
        {
            Hud_ShowHelpText(playerid, "ALT", "Tahan ALT (Otot Mata) bidik Mesin ATM");
            return 1;
        }
    }

    for (new i = 0; i < INV_MAX_SHOPS; i++)
    {
        if (!gShops[i][shActive]) continue;
        if (gShops[i][shInterior] == pInt && gShops[i][shVirtualWorld] == pVw
            && IsPlayerInRangeOfPoint(playerid, 3.5, gShops[i][shPosX], gShops[i][shPosY], gShops[i][shPosZ]))
        {
            Hud_ShowHelpText(playerid, "ALT", "Tahan ALT (Otot Mata) untuk Belanja di Toko");
            return 1;
        }
    }

    for (new i = 0; i < INV_MAX_STORAGES; i++)
    {
        if (!gStorages[i][stActive]) continue;
        if (gStorages[i][stInterior] == pInt && gStorages[i][stVirtualWorld] == pVw
            && IsPlayerInRangeOfPoint(playerid, 3.5, gStorages[i][stPosX], gStorages[i][stPosY], gStorages[i][stPosZ]))
        {
            Hud_ShowHelpText(playerid, "ALT", "Tahan ALT (Otot Mata) bidik Loker Penyimpanan");
            return 1;
        }
    }

    // 3. Pekerjaan: Disnaker, Pasar, Penambang, Tukang Kayu, Terminal Bus (E), Cuci Batu (E), Depot & Van Kurir
    if (pInt == 0 && pVw == 0 && IsPlayerInRangeOfPoint(playerid, 4.5, JOB_DISNAKER_X, JOB_DISNAKER_Y, JOB_DISNAKER_Z))
    {
        Hud_ShowHelpText(playerid, "ALT", "Tahan ALT (Otot Mata) untuk Panel Disnaker & KTP");
        return 1;
    }

    for (new i = 0; i < gPasarPointCount; i++)
    {
        if (!gPasarPoints[i][ppActive]) continue;
        if (gPasarPoints[i][ppInterior] == pInt && gPasarPoints[i][ppVirtualWorld] == pVw
            && IsPlayerInRangeOfPoint(playerid, 4.0, gPasarPoints[i][ppPosX], gPasarPoints[i][ppPosY], gPasarPoints[i][ppPosZ]))
        {
            Hud_ShowHelpText(playerid, "ALT", "Tahan ALT (Otot Mata) bidik Kios Pasar");
            return 1;
        }
    }

    if (pInt == 10 && !inVeh)
    {
        for (new i = 0; i < JOB_MINER_STONE_COUNT; i++)
        {
            if (IsPlayerInRangeOfPoint(playerid, 2.8, gMinerStoneCoords[i][0], gMinerStoneCoords[i][1], gMinerStoneCoords[i][2]))
            {
                Hud_ShowHelpText(playerid, "ALT", "Tahan ALT (Otot Mata) bidik Batu Tambang");
                return 1;
            }
        }
    }

    if (pInt == 0 && pVw == 0 && !inVeh)
    {
        if (JobWorld_IsInMinerWashZone(playerid))
        {
            Hud_ShowHelpText(playerid, "E", "Cuci 2x Batu Kotor di Sungai");
            return 1;
        }
        for (new i = 0; i < JOB_MINER_LEBUR_COUNT; i++)
        {
            if (IsPlayerInRangeOfPoint(playerid, 3.2, gMinerLeburCoords[i][0], gMinerLeburCoords[i][1], gMinerLeburCoords[i][2]))
            {
                Hud_ShowHelpText(playerid, "ALT", "Tahan ALT (Otot Mata) untuk Lebur 2x Batu Bersih");
                return 1;
            }
        }
        for (new i = 0; i < JOB_LUMBER_TREE_COUNT; i++)
        {
            if (IsPlayerInRangeOfPoint(playerid, 3.8, gLumberTreeCoords[i][0], gLumberTreeCoords[i][1], gLumberTreeCoords[i][2]))
            {
                Hud_ShowHelpText(playerid, "ALT", "Tahan ALT (Otot Mata) bidik Pohon Kayu");
                return 1;
            }
        }
        for (new i = 0; i < JOB_LUMBER_PROC_COUNT; i++)
        {
            if (IsPlayerInRangeOfPoint(playerid, 3.5, gLumberProcCoords[i][0], gLumberProcCoords[i][1], gLumberProcCoords[i][2]))
            {
                Hud_ShowHelpText(playerid, "ALT", "Tahan ALT (Otot Mata) bidik Pengolahan Kayu");
                return 1;
            }
        }
        for (new i = 0; i < 3; i++)
        {
            if (IsPlayerInRangeOfPoint(playerid, 4.5, gBusDepotCoords[i][0], gBusDepotCoords[i][1], gBusDepotCoords[i][2]))
            {
                Hud_ShowHelpText(playerid, "E", "Mulai Shift Supir Bus");
                return 1;
            }
        }
        if (IsPlayerInRangeOfPoint(playerid, 4.5, JOB_DELIVERY_DEPOT_X, JOB_DELIVERY_DEPOT_Y, JOB_DELIVERY_DEPOT_Z))
        {
            Hud_ShowHelpText(playerid, "ALT", "Tahan ALT (Otot Mata) bidik Depot Kurir Paket");
            return 1;
        }
        if (JobMain_CheckHelpText(playerid, pInt, pVw, inVeh))
        {
            return 1;
        }
        if (Job3C_CheckHelpText(playerid, pInt, pVw, inVeh))
        {
            return 1;
        }
        if (gJobPlayer[playerid][jpDelivActive] && !gJobPlayer[playerid][jpDelivReturning])
        {
            new vid = gJobPlayer[playerid][jpDelivVehId];
            if (vid != INVALID_VEHICLE_ID && IsValidVehicle(vid))
            {
                new Float:vx, Float:vy, Float:vz;
                GetVehiclePos(vid, vx, vy, vz);
                if (IsPlayerInRangeOfPoint(playerid, 4.8, vx, vy, vz))
                {
                    Hud_ShowHelpText(playerid, "ALT", gJobPlayer[playerid][jpDelivCarrying]
                        ? "Tahan ALT (Otot Mata) bidik Van untuk Taruh Kardus"
                        : "Tahan ALT (Otot Mata) bidik Van untuk Angkat Kardus");
                    return 1;
                }
            }
        }
    }

    // 4. Faksi & Kriminal: Panel Duty, Brankas, Garasi Dinas (E), Komponen, Olah/Mixer, Pasar Gelap, Robbery/Ladang/Uranium/Hunting
    if (pInt == 0 && pVw == 0)
    {
        for (new fid = 1; fid <= FACTION_MAX_ID; fid++)
        {
            if (!gFactions[fid][fdActive]) continue;
            if (IsPlayerInRangeOfPoint(playerid, 4.0, gFactions[fid][fdDutyX], gFactions[fid][fdDutyY], gFactions[fid][fdDutyZ]))
            {
                Hud_ShowHelpText(playerid, "ALT", "Tahan ALT (Otot Mata) untuk Panel Duty Faksi");
                return 1;
            }
            if (IsPlayerInRangeOfPoint(playerid, 3.8, gFactions[fid][fdBrankasX], gFactions[fid][fdBrankasY], gFactions[fid][fdBrankasZ]))
            {
                Hud_ShowHelpText(playerid, "ALT", "Tahan ALT (Otot Mata) bidik Brankas Faksi");
                return 1;
            }
            if (IsPlayerInRangeOfPoint(playerid, 4.5, gFactions[fid][fdGarageX], gFactions[fid][fdGarageY], gFactions[fid][fdGarageZ]))
            {
                Hud_ShowHelpText(playerid, "E", "Garasi Kendaraan Dinas Faksi");
                return 1;
            }
        }
        if (IsPlayerInRangeOfPoint(playerid, 4.5, FACTION_COMP_STORE_X, FACTION_COMP_STORE_Y, FACTION_COMP_STORE_Z))
        {
            Hud_ShowHelpText(playerid, "ALT", "Tahan ALT (Otot Mata) bidik Toko Komponen Bengkel");
            return 1;
        }
        if (IsPlayerInRangeOfPoint(playerid, 4.5, CRIME_KANABIS_OLAH_X, CRIME_KANABIS_OLAH_Y, CRIME_KANABIS_OLAH_Z))
        {
            Hud_ShowHelpText(playerid, "ALT", "Tahan ALT (Otot Mata) bidik Pengolahan Kanabis");
            return 1;
        }
        if (IsPlayerInRangeOfPoint(playerid, 4.5, CRIME_URANIUM_MIX_X, CRIME_URANIUM_MIX_Y, CRIME_URANIUM_MIX_Z))
        {
            Hud_ShowHelpText(playerid, "ALT", "Tahan ALT (Otot Mata) bidik Mixer Uranium");
            return 1;
        }
        if (IsPlayerInRangeOfPoint(playerid, 4.5, CRIME_BLACKMARKET_X, CRIME_BLACKMARKET_Y, CRIME_BLACKMARKET_Z))
        {
            Hud_ShowHelpText(playerid, "ALT", "Tahan ALT (Otot Mata) bidik Pengepul Pasar Gelap");
            return 1;
        }
    }

    for (new i = 0; i < gRobberyCount; i++)
    {
        if (!gRobberyNodes[i][cnActive]) continue;
        if (gRobberyNodes[i][cnInterior] == pInt && gRobberyNodes[i][cnVirtualWorld] == pVw
            && IsPlayerInRangeOfPoint(playerid, 3.0, gRobberyNodes[i][cnPosX], gRobberyNodes[i][cnPosY], gRobberyNodes[i][cnPosZ]))
        {
            Hud_ShowHelpText(playerid, "ALT", "Tahan ALT (Otot Mata) bidik Brankas Toko");
            return 1;
        }
    }
    for (new i = 0; i < gLadangCount; i++)
    {
        if (!gLadangNodes[i][cnActive]) continue;
        if (gLadangNodes[i][cnInterior] == pInt && gLadangNodes[i][cnVirtualWorld] == pVw
            && IsPlayerInRangeOfPoint(playerid, 2.8, gLadangNodes[i][cnPosX], gLadangNodes[i][cnPosY], gLadangNodes[i][cnPosZ]))
        {
            Hud_ShowHelpText(playerid, "ALT", "Tahan ALT (Otot Mata) bidik Tanaman Kanabis");
            return 1;
        }
    }
    for (new i = 0; i < gUraniumCount; i++)
    {
        if (!gUraniumNodes[i][cnActive]) continue;
        if (gUraniumNodes[i][cnInterior] == pInt && gUraniumNodes[i][cnVirtualWorld] == pVw
            && IsPlayerInRangeOfPoint(playerid, 2.8, gUraniumNodes[i][cnPosX], gUraniumNodes[i][cnPosY], gUraniumNodes[i][cnPosZ]))
        {
            Hud_ShowHelpText(playerid, "ALT", "Tahan ALT (Otot Mata) bidik Bijih Uranium");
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

    // 5. Lifestyle: Toko Baju & Toko Aksesoris (Tombol E)
    for (new i = 0; i < gClothShopCount; i++)
    {
        if (!gClothShops[i][csActive]) continue;
        if (gClothShops[i][csInt] == pInt && gClothShops[i][csVw] == pVw
            && IsPlayerInRangeOfPoint(playerid, 4.0, gClothShops[i][csX], gClothShops[i][csY], gClothShops[i][csZ]))
        {
            Hud_ShowHelpText(playerid, "E", gClothShops[i][csType] == 2 ? "Buka Toko Aksesoris & Fashion" : "Buka Toko Baju & Wardrobe");
            return 1;
        }
    }

    // 6. Dunia: Dokter RS, Pintu Interior, Keypad (Otot Mata) & Gerbang, Palang Tol (H)
    if ((pInt == 0 && pVw == 0 && IsPlayerInRangeOfPoint(playerid, 4.0, WORLD_RS_EXT_X, WORLD_RS_EXT_Y, WORLD_RS_EXT_Z))
        || (pInt == WORLD_RS_INT_ID && pVw == WORLD_RS_INT_VW && IsPlayerInRangeOfPoint(playerid, 4.0, WORLD_RS_INT_X, WORLD_RS_INT_Y, WORLD_RS_INT_Z)))
    {
        Hud_ShowHelpText(playerid, "ALT", "Tahan ALT (Otot Mata) bidik NPC Dokter RS ($150)");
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
            && IsPlayerInRangeOfPoint(playerid, 2.8, gWorldButtons[i][wbBtnX], gWorldButtons[i][wbBtnY], gWorldButtons[i][wbBtnZ]))
        {
            Hud_ShowHelpText(playerid, "ALT", "Tahan ALT (Otot Mata) bidik Pintu / Keypad");
            return 1;
        }
    }

    for (new i = 0; i < gWorldDoorCount; i++)
    {
        if (!gWorldDoors[i][wdActive]) continue;
        if (gWorldDoors[i][wdExtInt] == pInt && gWorldDoors[i][wdExtVw] == pVw
            && IsPlayerInRangeOfPoint(playerid, 2.8, gWorldDoors[i][wdExtX], gWorldDoors[i][wdExtY], gWorldDoors[i][wdExtZ]))
        {
            Hud_ShowHelpText(playerid, "ALT", "Tahan ALT (Otot Mata) bidik Pintu untuk Masuk");
            return 1;
        }
        if ((gWorldDoors[i][wdIntX] != 0.0 || gWorldDoors[i][wdIntY] != 0.0 || gWorldDoors[i][wdIntZ] != 0.0)
            && gWorldDoors[i][wdIntInt] == pInt && gWorldDoors[i][wdIntVw] == pVw
            && IsPlayerInRangeOfPoint(playerid, 2.8, gWorldDoors[i][wdIntX], gWorldDoors[i][wdIntY], gWorldDoors[i][wdIntZ]))
        {
            Hud_ShowHelpText(playerid, "ALT", "Tahan ALT (Otot Mata) bidik Pintu untuk Keluar");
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

    // 7. Properti Terpadu: Rumah, Rusun, Gerbang Gudang, Interior Exit/Brankas, & Garasi Pribadi (Otot Mata ALT)
    if (!inVeh)
    {
        if (pVw >= PROP_VW_RUSUN_BASE)
        {
            for (new i = 0; i < PROP_MAX_HOUSES; i++)
            {
                if (!gPropHouses[i][phActive] || gPropHouses[i][phIntInt] != pInt || gPropHouses[i][phIntVw] != pVw) continue;
                if (IsPlayerInRangeOfPoint(playerid, 2.4, gPropHouses[i][phIntX], gPropHouses[i][phIntY], gPropHouses[i][phIntZ]))
                {
                    Hud_ShowHelpText(playerid, "ALT", "Tahan ALT (Otot Mata) bidik Pintu Keluar atau /keluar");
                    return 1;
                }
                if (IsPlayerInRangeOfPoint(playerid, 2.6, gPropHouses[i][phSafeX], gPropHouses[i][phSafeY], gPropHouses[i][phSafeZ]))
                {
                    Hud_ShowHelpText(playerid, "ALT", "Tahan ALT (Otot Mata) bidik Brankas Rumah");
                    return 1;
                }
            }
            for (new i = 0; i < PROP_MAX_RUSUNS; i++)
            {
                if (!gPropRusuns[i][prActive] || gPropRusuns[i][prIntInt] != pInt || gPropRusuns[i][prIntVw] != pVw) continue;
                if (IsPlayerInRangeOfPoint(playerid, 2.4, gPropRusuns[i][prIntX], gPropRusuns[i][prIntY], gPropRusuns[i][prIntZ]))
                {
                    Hud_ShowHelpText(playerid, "ALT", "Tahan ALT (Otot Mata) bidik Pintu Keluar atau /keluar");
                    return 1;
                }
                if (IsPlayerInRangeOfPoint(playerid, 2.8, PROP_RUSUN_SAFE_X, PROP_RUSUN_SAFE_Y, PROP_RUSUN_SAFE_Z))
                {
                    Hud_ShowHelpText(playerid, "ALT", "Tahan ALT (Otot Mata) bidik Lemari Brankas");
                    return 1;
                }
            }
        }

        for (new i = 0; i < PROP_MAX_HOUSES; i++)
        {
            if (!gPropHouses[i][phActive] || gPropHouses[i][phExtInt] != pInt || gPropHouses[i][phExtVw] != pVw) continue;
            if (IsPlayerInRangeOfPoint(playerid, 2.4, gPropHouses[i][phExtX], gPropHouses[i][phExtY], gPropHouses[i][phExtZ]))
            {
                Hud_ShowHelpText(playerid, "ALT", "Tahan ALT (Otot Mata) bidik Pintu Rumah");
                return 1;
            }
        }
        for (new i = 0; i < PROP_MAX_RUSUNS; i++)
        {
            if (!gPropRusuns[i][prActive] || gPropRusuns[i][prExtInt] != pInt || gPropRusuns[i][prExtVw] != pVw) continue;
            if (IsPlayerInRangeOfPoint(playerid, 2.4, gPropRusuns[i][prExtX], gPropRusuns[i][prExtY], gPropRusuns[i][prExtZ]))
            {
                Hud_ShowHelpText(playerid, "ALT", "Tahan ALT (Otot Mata) bidik Pintu Rusun");
                return 1;
            }
        }
        for (new i = 0; i < PROP_MAX_GUDANGS; i++)
        {
            if (!gPropGudangs[i][pgdActive] || gPropGudangs[i][pgdExtInt] != pInt || gPropGudangs[i][pgdExtVw] != pVw) continue;
            if (IsPlayerInRangeOfPoint(playerid, 3.2, gPropGudangs[i][pgdPosX], gPropGudangs[i][pgdPosY], gPropGudangs[i][pgdPosZ]))
            {
                Hud_ShowHelpText(playerid, "ALT", "Tahan ALT (Otot Mata) bidik Gerbang Gudang");
                return 1;
            }
        }
    }

    for (new i = 0; i < PROP_MAX_GARAGES; i++)
    {
        if (!gPropGarages[i][pgrActive] || gPropGarages[i][pgrInterior] != pInt || gPropGarages[i][pgrVw] != pVw) continue;
        if (IsPlayerInRangeOfPoint(playerid, 3.0, gPropGarages[i][pgrPosX], gPropGarages[i][pgrPosY], gPropGarages[i][pgrPosZ]))
        {
            Hud_ShowHelpText(playerid, "ALT", "Tahan ALT (Otot Mata) bidik Garasi Pribadi");
            return 1;
        }
    }

    // 8. Fase 2B: Modshop Garage / Bengkel Bay, Loket Impound SAPD, Meja Crafting, & Broker Car Steal
    if (pInt == 0 && pVw == 0)
    {
        if (VehAdv_IsNearImpoundLot(playerid, 4.5))
        {
            Hud_ShowHelpText(playerid, "ALT", "Tahan ALT bidik Petugas Impound SAPD atau /tebusimpound");
            return 1;
        }
        if (!inVeh)
        {
            new cBench = Craft_FindNearestBench(playerid, 3.6);
            if (cBench != -1)
            {
                if (gCraftBenches[cBench][cbType] == CRAFT_BENCH_MECHANIC)
                    Hud_ShowHelpText(playerid, "ALT", "Tahan ALT bidik Meja Kerja Bengkel (Legal) atau /crafting");
                else
                    Hud_ShowHelpText(playerid, "ALT", "Tahan ALT bidik Meja Rakitan Ilegal atau /crafting");
                return 1;
            }
        }
        if (!inVeh && CarSteal_IsNearBroker(playerid, 4.5))
        {
            Hud_ShowHelpText(playerid, "ALT", "Tahan ALT bidik Broker Car Steal atau /carsteal");
            return 1;
        }
        if (VehMod_IsPlayerInModshopZone(playerid, 6.5))
        {
            Hud_ShowHelpText(playerid, "ALT", inVeh
                ? "Ketik /modif untuk membuka Modshop Kendaraan"
                : "Tahan ALT bidik kendaraan atau ketik /modif");
            return 1;
        }
    }

    Hud_HideHelpText(playerid);
    return 0;
}
