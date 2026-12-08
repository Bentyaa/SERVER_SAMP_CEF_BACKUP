#if defined _SRC_VEHICLES_CEF_INC
    #endinput
#endif
#define _SRC_VEHICLES_CEF_INC

// Jembatan CEF Panel Kendaraan Terpadu (BROWSER_ID_VEHICLE = 1010)
// Mendukung 5 mode dalam 1 modal ringan 3D Glass Navy-Emas-Perak:
//   showroom | garage | myv | rental | insurance

forward OnCefVehUiReady(playerid, browserid);
forward OnCefVehClose(playerid, browserid);
forward OnCefVehBuy(playerid, browserid, catalogId, color1, color2, const walletStr[]);
forward OnCefVehSell(playerid, browserid, vehDbId);
forward OnCefVehGarageStore(playerid, browserid, vehDbId);
forward OnCefVehGarageTake(playerid, browserid, vehDbId);
forward OnCefVehMyvAction(playerid, browserid, const actionStr[], vehDbId);
forward OnCefVehRentalRent(playerid, browserid, modelId, const walletStr[]);
forward OnCefVehRentalReturn(playerid, browserid);
forward OnCefVehInsuranceClaim(playerid, browserid, vehDbId, const walletStr[]);
forward OnCefVehSellOfferResp(playerid, browserid, accept, const walletStr[]);
forward VehAdv_BuildSellOfferJson(playerid, dest[], len);
forward VehAdv_HandleSellOfferResponse(playerid, bool:accept, const walletStr[]);
forward VehAdv_ReleaseImpound(playerid, vehDbId, E_ECON_WALLET:wallet);

static stock VehCef_CloseCompetingModals(playerid)
{
    if (gPlayer[playerid][pBankOpen]) Bank_Close(playerid);
    if (gPlayer[playerid][pShopOpen]) Shop_Close(playerid);
    if (gPlayer[playerid][pInvOpen])
    {
        Storage_CloseForPlayer(playerid);
        CefBridge_CloseInventory(playerid);
    }
    if (gPlayer[playerid][pAdminPanelOpen]) CefBridge_CloseAdmin(playerid);
    if (gPlayer[playerid][pTicketOpen]) CefBridge_CloseTicket(playerid);
    if (gPlayer[playerid][pJobUiOpen]) CefBridge_CloseJob(playerid);
    if (gPlayer[playerid][pFactionUiOpen]) CefBridge_CloseFaction(playerid);
    if (gPlayer[playerid][pCreditsOpen]) CefBridge_CloseCredits(playerid);
    if (gPlayer[playerid][pPropertyOpen]) CefBridge_CloseProperty(playerid);
    if (gPlayer[playerid][pModshopOpen]) CefBridge_CloseModshop(playerid);
    if (gPlayer[playerid][pCraftingOpen]) CefBridge_CloseCrafting(playerid);
}

stock bool:VehCef_OpenMode(playerid, E_VEH_UI_MODE:mode, ctxIdx = -1)
{
    if (!gPlayer[playerid][pLoggedIn] || !gPlayer[playerid][pCefReady])
    {
        Hud_Notify(playerid, "error", "Kendaraan", "Anda harus masuk kota dan CEF harus siap.", 3600);
        return false;
    }
    if (gPlayer[playerid][pKnockedDown])
    {
        Hud_Notify(playerid, "error", "Kendaraan", "Tidak dapat membuka menu kendaraan saat sedang pingsan.", 3600);
        return false;
    }

    VehCef_CloseCompetingModals(playerid);
    gVehPlayer[playerid][vpUiMode] = mode;
    gVehPlayer[playerid][vpOpenGarageIdx] = (mode == VEH_UI_GARAGE) ? ctxIdx : -1;
    gVehPlayer[playerid][vpOpenPrivGarageId] = 0;
    gVehPlayer[playerid][vpOpenPrivGarageOffset] = 0;
    gVehPlayer[playerid][vpOpenRentalIdx] = (mode == VEH_UI_RENTAL) ? ctxIdx : -1;
    gVehPlayer[playerid][vpOpenInsIdx] = (mode == VEH_UI_INSURANCE) ? ctxIdx : -1;

    if (mode == VEH_UI_GARAGE || mode == VEH_UI_INSURANCE || mode == VEH_UI_IMPOUND)
    {
        if (gPlayer[playerid][pVehicleUiOpen]) CefBridge_CloseVehicle(playerid);
        if (gPlayer[playerid][pGarageUiOpen])
        {
            GarageUi_SendState(playerid);
            return true;
        }
        return (CefBridge_OpenGarage(playerid) != 0);
    }

    if (gPlayer[playerid][pVehicleUiOpen])
    {
        Veh_SendUiState(playerid);
        return true;
    }
    return (CefBridge_OpenVehicle(playerid) != 0);
}

stock bool:VehCef_OpenPrivateGarage(
    playerid, pgDbId, const privName[], maxVeh,
    Float:px, Float:py, Float:pz,
    Float:sx, Float:sy, Float:sz, Float:sa,
    gInt, gVw)
{
    if (!gPlayer[playerid][pLoggedIn] || !gPlayer[playerid][pCefReady])
    {
        Hud_Notify(playerid, "error", "Garasi Pribadi", "Anda harus masuk kota dan CEF harus siap.", 3600);
        return false;
    }
    if (gPlayer[playerid][pKnockedDown])
    {
        Hud_Notify(playerid, "error", "Garasi Pribadi", "Tidak dapat membuka garasi saat sedang pingsan.", 3600);
        return false;
    }

    VehCef_CloseCompetingModals(playerid);
    gVehPlayer[playerid][vpUiMode] = VEH_UI_GARAGE;
    gVehPlayer[playerid][vpOpenGarageIdx] = -1;
    gVehPlayer[playerid][vpOpenRentalIdx] = -1;
    gVehPlayer[playerid][vpOpenInsIdx] = -1;
    gVehPlayer[playerid][vpOpenPrivGarageId] = pgDbId;
    gVehPlayer[playerid][vpOpenPrivGarageOffset] = VEH_PRIV_GARAGE_ID_OFFSET;
    format(gVehPlayer[playerid][vpOpenPrivGarageName], 65, "%s", privName);
    gVehPlayer[playerid][vpOpenPrivGarageMaxVeh] = (maxVeh > 0) ? maxVeh : 3;
    gVehPlayer[playerid][vpOpenPrivGaragePosX] = px;
    gVehPlayer[playerid][vpOpenPrivGaragePosY] = py;
    gVehPlayer[playerid][vpOpenPrivGaragePosZ] = pz;
    gVehPlayer[playerid][vpOpenPrivGarageSpawnX] = sx;
    gVehPlayer[playerid][vpOpenPrivGarageSpawnY] = sy;
    gVehPlayer[playerid][vpOpenPrivGarageSpawnZ] = sz;
    gVehPlayer[playerid][vpOpenPrivGarageSpawnA] = sa;
    gVehPlayer[playerid][vpOpenPrivGarageInt] = gInt;
    gVehPlayer[playerid][vpOpenPrivGarageVw] = gVw;

    if (gPlayer[playerid][pVehicleUiOpen]) CefBridge_CloseVehicle(playerid);
    if (gPlayer[playerid][pGarageUiOpen])
    {
        GarageUi_SendState(playerid);
        return true;
    }
    return (CefBridge_OpenGarage(playerid) != 0);
}

stock bool:VehCef_OpenFamilyGarage(
    playerid, fgDbId, const famName[], maxVeh,
    Float:px, Float:py, Float:pz,
    Float:sx, Float:sy, Float:sz, Float:sa,
    gInt, gVw)
{
    if (!gPlayer[playerid][pLoggedIn] || !gPlayer[playerid][pCefReady])
    {
        Hud_Notify(playerid, "error", "Garasi Gang", "Anda harus masuk kota dan CEF harus siap.", 3600);
        return false;
    }
    if (gPlayer[playerid][pKnockedDown])
    {
        Hud_Notify(playerid, "error", "Garasi Gang", "Tidak dapat membuka garasi saat sedang pingsan.", 3600);
        return false;
    }

    VehCef_CloseCompetingModals(playerid);
    gVehPlayer[playerid][vpUiMode] = VEH_UI_GARAGE;
    gVehPlayer[playerid][vpOpenGarageIdx] = -1;
    gVehPlayer[playerid][vpOpenRentalIdx] = -1;
    gVehPlayer[playerid][vpOpenInsIdx] = -1;
    gVehPlayer[playerid][vpOpenPrivGarageId] = fgDbId;
    gVehPlayer[playerid][vpOpenPrivGarageOffset] = VEH_FAMILY_GARAGE_ID_OFFSET;
    format(gVehPlayer[playerid][vpOpenPrivGarageName], 65, "%s", famName);
    gVehPlayer[playerid][vpOpenPrivGarageMaxVeh] = (maxVeh > 0) ? maxVeh : 5;
    gVehPlayer[playerid][vpOpenPrivGaragePosX] = px;
    gVehPlayer[playerid][vpOpenPrivGaragePosY] = py;
    gVehPlayer[playerid][vpOpenPrivGaragePosZ] = pz;
    gVehPlayer[playerid][vpOpenPrivGarageSpawnX] = sx;
    gVehPlayer[playerid][vpOpenPrivGarageSpawnY] = sy;
    gVehPlayer[playerid][vpOpenPrivGarageSpawnZ] = sz;
    gVehPlayer[playerid][vpOpenPrivGarageSpawnA] = sa;
    gVehPlayer[playerid][vpOpenPrivGarageInt] = gInt;
    gVehPlayer[playerid][vpOpenPrivGarageVw] = gVw;

    if (gPlayer[playerid][pVehicleUiOpen]) CefBridge_CloseVehicle(playerid);
    if (gPlayer[playerid][pGarageUiOpen])
    {
        GarageUi_SendState(playerid);
        return true;
    }
    return (CefBridge_OpenGarage(playerid) != 0);
}

public Veh_SendUiFeedback(playerid, bool:ok, const message[])
{
    if (playerid < 0 || playerid >= MAX_PLAYERS || !IsPlayerConnected(playerid)) return 0;
    if (gPlayer[playerid][pGarageUiOpen])
    {
        new fbTitle[24];
        if (gVehPlayer[playerid][vpUiMode] == VEH_UI_INSURANCE) format(fbTitle, sizeof(fbTitle), "Asuransi");
        else if (gVehPlayer[playerid][vpUiMode] == VEH_UI_IMPOUND) format(fbTitle, sizeof(fbTitle), "Impound SAPD");
        else format(fbTitle, sizeof(fbTitle), "Garasi");
        Hud_SendToast(playerid, ok ? "success" : "error", fbTitle, message, 3800);
        GarageUi_SendState(playerid);
    }
    else if (gPlayer[playerid][pVehicleUiOpen])
    {
        CEF_EmitEvent(playerid, BROWSER_ID_VEHICLE, "veh:feedback", CEF_BOOL(ok), CEF_STR(message));
        Hud_Notify(playerid, ok ? "success" : "error", "Kendaraan", message, 4000);
    }
    else
    {
        Hud_Notify(playerid, ok ? "success" : "error", "Kendaraan", message, 4000);
    }
    return 1;
}

forward OnCefGarageUiReady(playerid, browserid);
forward OnCefGarageClose(playerid, browserid);
forward OnCefGarageTake(playerid, browserid, vehDbId);
forward OnCefGarageStore(playerid, browserid, vehDbId);
forward OnCefGarageClaim(playerid, browserid, vehDbId, const walletStr[]);
forward OnCefGarageImpoundRelease(playerid, browserid, vehDbId, const walletStr[]);

stock GarageUi_SendState(playerid)
{
    if (!IsPlayerConnected(playerid) || !gPlayer[playerid][pGarageUiOpen]) return;

    // Mode Impound SAPD (Tebus kendaraan sitaan lewat UI Garasi 1017)
    if (gVehPlayer[playerid][vpUiMode] == VEH_UI_IMPOUND)
    {
        new json[3072];
        format(json, sizeof(json), "{\"mode\":\"impound\",\"garageId\":0,\"garageName\":\"LOKET IMPOUND SAPD\",\"claimFee\":0,\"vehicles\":[");
        new bool:first = true;
        for (new s = 0; s < VEH_MAX_OWNED_PER_CHAR; s++)
        {
            if (!gPlayerOwnedVeh[playerid][s][ovUsed] || !gPlayerOwnedVeh[playerid][s][ovImpounded]) continue;

            new escMName[64], escPlate[32], escReason[200], item[448];
            Admin_JsonEscape(gPlayerOwnedVeh[playerid][s][ovName], escMName, sizeof(escMName));
            Admin_JsonEscape(gPlayerOwnedVeh[playerid][s][ovPlate], escPlate, sizeof(escPlate));
            new rawReason[161];
            if (gPlayerOwnedVeh[playerid][s][ovImpoundReason][0] != '\0') format(rawReason, sizeof(rawReason), "%s", gPlayerOwnedVeh[playerid][s][ovImpoundReason]);
            else format(rawReason, sizeof(rawReason), "Pelanggaran lalu lintas");
            Admin_JsonEscape(rawReason, escReason, sizeof(escReason));
            new fee = gPlayerOwnedVeh[playerid][s][ovImpoundFee];
            if (fee < 0) fee = 0;

            format(item, sizeof(item),
                "%s{\"id\":%d,\"plate\":\"%s\",\"label\":\"%s\",\"fuel\":%d,\"engine\":100,\"body\":100,\"status\":\"impound\",\"impoundFee\":%d,\"impoundReason\":\"%s\",\"canRelease\":true}",
                first ? "" : ",",
                gPlayerOwnedVeh[playerid][s][ovDbId],
                escPlate, escMName, gPlayerOwnedVeh[playerid][s][ovFuel],
                fee, escReason);
            if (strlen(json) + strlen(item) + 8 >= sizeof(json)) break;
            strcat(json, item, sizeof(json));
            first = false;
        }
        strcat(json, "]}", sizeof(json));
        CEF_EmitEvent(playerid, BROWSER_ID_GARAGE, "garage:state", CEF_STR(json));
        return;
    }

    // Mode Asuransi Kendaraan (UI bergaya Garasi)
    if (gVehPlayer[playerid][vpUiMode] == VEH_UI_INSURANCE)
    {
        new insIdx = gVehPlayer[playerid][vpOpenInsIdx];
        new insName[64] = "ASURANSI KENDARAAN", escInsName[96];
        new claimFee = VEH_INSURANCE_CLAIM_FEE;
        if (insIdx >= 0 && insIdx < gInsuranceOfficeCount && gInsuranceOffices[insIdx][ioActive])
        {
            format(insName, sizeof(insName), "%s", gInsuranceOffices[insIdx][ioName]);
            claimFee = gInsuranceOffices[insIdx][ioClaimFee];
        }
        Admin_JsonEscape(insName, escInsName, sizeof(escInsName));

        new json[3072];
        format(json, sizeof(json),
            "{\"mode\":\"insurance\",\"garageId\":0,\"garageName\":\"%s\",\"claimFee\":%d,\"vehicles\":[",
            escInsName, claimFee);
        new bool:first = true;
        for (new s = 0; s < VEH_MAX_OWNED_PER_CHAR; s++)
        {
            if (!gPlayerOwnedVeh[playerid][s][ovUsed] || !gPlayerOwnedVeh[playerid][s][ovInInsurance]) continue;

            new escMName[64], escPlate[32], item[320];
            Admin_JsonEscape(gPlayerOwnedVeh[playerid][s][ovName], escMName, sizeof(escMName));
            Admin_JsonEscape(gPlayerOwnedVeh[playerid][s][ovPlate], escPlate, sizeof(escPlate));
            new slots = gPlayerOwnedVeh[playerid][s][ovInsuranceSlots];
            new bool:canClaim = (slots > 0);

            format(item, sizeof(item),
                "%s{\"id\":%d,\"plate\":\"%s\",\"label\":\"%s\",\"fuel\":100,\"engine\":85,\"body\":85,\"status\":\"insurance\",\"insSlots\":%d,\"claimFee\":%d,\"canClaim\":%s}",
                first ? "" : ",",
                gPlayerOwnedVeh[playerid][s][ovDbId],
                escPlate, escMName, slots, claimFee,
                canClaim ? "true" : "false");
            if (strlen(json) + strlen(item) + 8 >= sizeof(json)) break;
            strcat(json, item, sizeof(json));
            first = false;
        }
        strcat(json, "]}", sizeof(json));
        CEF_EmitEvent(playerid, BROWSER_ID_GARAGE, "garage:state", CEF_STR(json));
        return;
    }

    new gIdx = gVehPlayer[playerid][vpOpenGarageIdx];
    new privGid = gVehPlayer[playerid][vpOpenPrivGarageId];
    new bool:isPrivate = (privGid > 0);
    new curGarageDbId = 1;
    new gName[96] = "GARASI UMUM", escGName[128];
    new privUsed = 0, privMax = 0;

    if (isPrivate)
    {
        new off = (gVehPlayer[playerid][vpOpenPrivGarageOffset] > 0) ? gVehPlayer[playerid][vpOpenPrivGarageOffset] : VEH_PRIV_GARAGE_ID_OFFSET;
        curGarageDbId = off + privGid;
        privMax = gVehPlayer[playerid][vpOpenPrivGarageMaxVeh];
        for (new s = 0; s < VEH_MAX_OWNED_PER_CHAR; s++)
        {
            if (!gPlayerOwnedVeh[playerid][s][ovUsed] || gPlayerOwnedVeh[playerid][s][ovInInsurance]) continue;
            if (gPlayerOwnedVeh[playerid][s][ovSampVehId] != INVALID_VEHICLE_ID && IsValidVehicle(gPlayerOwnedVeh[playerid][s][ovSampVehId])) continue;
            if (gPlayerOwnedVeh[playerid][s][ovParkedGarageId] == curGarageDbId) privUsed++;
        }
        format(gName, sizeof(gName), "%s · %s (%d/%d)",
            (off == VEH_FAMILY_GARAGE_ID_OFFSET) ? "GARASI GANG" : "GARASI PRIBADI",
            gVehPlayer[playerid][vpOpenPrivGarageName], privUsed, privMax);
    }
    else if (gIdx >= 0 && gIdx < gPublicGarageCount && gPublicGarages[gIdx][pgActive])
    {
        curGarageDbId = gPublicGarages[gIdx][pgId];
        format(gName, sizeof(gName), "GARASI %s", gPublicGarages[gIdx][pgName]);
    }
    Admin_JsonEscape(gName, escGName, sizeof(escGName));

    new json[3072];
    format(json, sizeof(json), "{\"mode\":\"garage\",\"garageId\":%d,\"garageName\":\"%s\",\"vehicles\":[", curGarageDbId, escGName);
    new bool:first = true;
    for (new s = 0; s < VEH_MAX_OWNED_PER_CHAR; s++)
    {
        if (!gPlayerOwnedVeh[playerid][s][ovUsed] || gPlayerOwnedVeh[playerid][s][ovInInsurance] || gPlayerOwnedVeh[playerid][s][ovImpounded]) continue;

        new bool:canTake = false, bool:canStore = false, bool:inOtherGarage = false;
        new statusStr[16] = "garage";
        new parkedGid = 0;
        new parkedLoc[64] = "";
        new vid = gPlayerOwnedVeh[playerid][s][ovSampVehId];
        new enginePct = floatround((gPlayerOwnedVeh[playerid][s][ovHealth] / 1000.0) * 100.0);
        if (enginePct < 0) enginePct = 0;
        if (enginePct > 100) enginePct = 100;
        new fuelPct = gPlayerOwnedVeh[playerid][s][ovFuel];

        if (vid != INVALID_VEHICLE_ID && IsValidVehicle(vid))
        {
            new Float:vh;
            GetVehicleHealth(vid, vh);
            enginePct = floatround((vh / 1000.0) * 100.0);
            if (enginePct < 0) enginePct = 0;
            if (enginePct > 100) enginePct = 100;
            fuelPct = gVehRuntime[vid][vrFuel];
            format(statusStr, sizeof(statusStr), "spawned");
            if (isPrivate)
            {
                if (privUsed < privMax && GetVehicleDistanceFromPoint(vid,
                    gVehPlayer[playerid][vpOpenPrivGaragePosX],
                    gVehPlayer[playerid][vpOpenPrivGaragePosY],
                    gVehPlayer[playerid][vpOpenPrivGaragePosZ]) <= 18.0)
                {
                    canStore = true;
                }
            }
            else if (gIdx >= 0 && gIdx < gPublicGarageCount && gPublicGarages[gIdx][pgActive])
            {
                if (GetVehicleDistanceFromPoint(vid, gPublicGarages[gIdx][pgPosX], gPublicGarages[gIdx][pgPosY], gPublicGarages[gIdx][pgPosZ]) <= 18.0)
                {
                    canStore = true;
                }
            }
        }
        else
        {
            // Kendaraan tersimpan di garasi: normalisasi data legacy (0 / NULL -> Garasi #1)
            parkedGid = (gPlayerOwnedVeh[playerid][s][ovParkedGarageId] > 0)
                ? gPlayerOwnedVeh[playerid][s][ovParkedGarageId]
                : 1;
            VehWorld_GetGarageNameById(parkedGid, parkedLoc, sizeof(parkedLoc));
            if (parkedGid == curGarageDbId)
            {
                canTake = true;
            }
            else
            {
                inOtherGarage = true;
                format(statusStr, sizeof(statusStr), "other_garage");
            }
        }

        if (!canTake && !canStore && !inOtherGarage) continue;

        new escMName[64], escPlate[32], escLoc[96], item[384];
        Admin_JsonEscape(gPlayerOwnedVeh[playerid][s][ovName], escMName, sizeof(escMName));
        Admin_JsonEscape(gPlayerOwnedVeh[playerid][s][ovPlate], escPlate, sizeof(escPlate));
        Admin_JsonEscape(parkedLoc, escLoc, sizeof(escLoc));

        format(item, sizeof(item),
            "%s{\"id\":%d,\"plate\":\"%s\",\"label\":\"%s\",\"fuel\":%d,\"engine\":%d,\"body\":%d,\"status\":\"%s\",\"canTake\":%s,\"canStore\":%s,\"inOtherGarage\":%s,\"garageId\":%d,\"garageLocation\":\"%s\"}",
            first ? "" : ",",
            gPlayerOwnedVeh[playerid][s][ovDbId],
            escPlate, escMName, fuelPct, enginePct, enginePct,
            statusStr,
            canTake ? "true" : "false",
            canStore ? "true" : "false",
            inOtherGarage ? "true" : "false",
            parkedGid, escLoc);
        if (strlen(json) + strlen(item) + 8 >= sizeof(json)) break;
        strcat(json, item, sizeof(json));
        first = false;
    }
    strcat(json, "]}", sizeof(json));
    CEF_EmitEvent(playerid, BROWSER_ID_GARAGE, "garage:state", CEF_STR(json));
}

public OnCefGarageUiReady(playerid, browserid)
{
    if (browserid != BROWSER_ID_GARAGE || !gPlayer[playerid][pLoggedIn] || !gPlayer[playerid][pGarageUiOpen]) return 1;
    GarageUi_SendState(playerid);
    return 1;
}

public OnCefGarageClose(playerid, browserid)
{
    if (browserid != BROWSER_ID_GARAGE) return 1;
    gVehPlayer[playerid][vpOpenPrivGarageId] = 0;
    CefBridge_CloseGarage(playerid);
    return 1;
}

public OnCefGarageTake(playerid, browserid, vehDbId)
{
    if (browserid != BROWSER_ID_GARAGE || !gPlayer[playerid][pLoggedIn] || !gPlayer[playerid][pGarageUiOpen]) return 1;
    new bool:ok = (gVehPlayer[playerid][vpOpenPrivGarageId] > 0)
        ? VehWorld_TakeFromPrivateGarage(playerid, vehDbId)
        : VehWorld_TakeFromGarage(playerid, gVehPlayer[playerid][vpOpenGarageIdx], vehDbId);
    if (ok)
    {
        gVehPlayer[playerid][vpOpenPrivGarageId] = 0;
        CefBridge_CloseGarage(playerid);
    }
    else
    {
        GarageUi_SendState(playerid);
    }
    return 1;
}

public OnCefGarageStore(playerid, browserid, vehDbId)
{
    if (browserid != BROWSER_ID_GARAGE || !gPlayer[playerid][pLoggedIn] || !gPlayer[playerid][pGarageUiOpen]) return 1;
    if (gVehPlayer[playerid][vpOpenPrivGarageId] > 0)
    {
        VehWorld_StoreInPrivateGarage(playerid, vehDbId);
    }
    else
    {
        VehWorld_StoreInGarage(playerid, gVehPlayer[playerid][vpOpenGarageIdx], vehDbId, true);
    }
    GarageUi_SendState(playerid);
    return 1;
}

public OnCefGarageClaim(playerid, browserid, vehDbId, const walletStr[])
{
    if (browserid != BROWSER_ID_GARAGE || !gPlayer[playerid][pLoggedIn] || !gPlayer[playerid][pGarageUiOpen]) return 1;
    if (gVehPlayer[playerid][vpUiMode] != VEH_UI_INSURANCE) return 1;
    new E_ECON_WALLET:wallet = (!strcmp(walletStr, "bank", true)) ? ECON_WALLET_BANK : ECON_WALLET_CASH;
    VehWorld_ClaimInsurance(playerid, gVehPlayer[playerid][vpOpenInsIdx], vehDbId, wallet);
    return 1;
}

public OnCefGarageImpoundRelease(playerid, browserid, vehDbId, const walletStr[])
{
    if (browserid != BROWSER_ID_GARAGE || !gPlayer[playerid][pLoggedIn] || !gPlayer[playerid][pGarageUiOpen]) return 1;
    if (gVehPlayer[playerid][vpUiMode] != VEH_UI_IMPOUND) return 1;
    new E_ECON_WALLET:wallet = (!strcmp(walletStr, "bank", true)) ? ECON_WALLET_BANK : ECON_WALLET_CASH;
    VehAdv_ReleaseImpound(playerid, vehDbId, wallet);
    return 1;
}

public Veh_SendUiState(playerid)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS || !IsPlayerConnected(playerid) || !gPlayer[playerid][pVehicleUiOpen])
    {
        return 0;
    }

    new modeStr[16], title[64], subtitle[96];
    new escTitle[96], escSub[144];
    new E_VEH_UI_MODE:mode = gVehPlayer[playerid][vpUiMode];

    switch (mode)
    {
        case VEH_UI_SHOWROOM:
        {
            format(modeStr, sizeof(modeStr), "showroom");
            format(title, sizeof(title), "SHOWROOM KOTA IMPIAN");
            format(subtitle, sizeof(subtitle), "Dealer resmi kendaraan · Pembayaran tunai/bank atomik");
        }
        case VEH_UI_GARAGE:
        {
            format(modeStr, sizeof(modeStr), "garage");
            new gIdx = gVehPlayer[playerid][vpOpenGarageIdx];
            if (gIdx >= 0 && gIdx < gPublicGarageCount && gPublicGarages[gIdx][pgActive])
            {
                format(title, sizeof(title), "GARASI · %s", gPublicGarages[gIdx][pgName]);
                format(subtitle, sizeof(subtitle), "Garasi Umum #%d · Simpan kendaraan sekitar atau keluarkan unit tersimpan", gPublicGarages[gIdx][pgId]);
            }
            else
            {
                format(title, sizeof(title), "GARASI UMUM KOTA");
                format(subtitle, sizeof(subtitle), "Kelola penyimpanan kendaraan pribadi Anda");
            }
        }
        case VEH_UI_RENTAL:
        {
            format(modeStr, sizeof(modeStr), "rental");
            new rIdx = gVehPlayer[playerid][vpOpenRentalIdx];
            if (rIdx >= 0 && rIdx < gVehRentalCount && gVehRentals[rIdx][rpActive])
            {
                format(title, sizeof(title), "%s", gVehRentals[rIdx][rpName]);
                format(subtitle, sizeof(subtitle), "Durasi sewa %d menit · Kembalikan kapan saja", gVehRentals[rIdx][rpDurationSec] / 60);
            }
            else
            {
                format(title, sizeof(title), "RENTAL KENDARAAN");
                format(subtitle, sizeof(subtitle), "Sewa transportasi cepat di Bandara LS");
            }
        }
        case VEH_UI_INSURANCE:
        {
            format(modeStr, sizeof(modeStr), "insurance");
            new iIdx = gVehPlayer[playerid][vpOpenInsIdx];
            if (iIdx >= 0 && iIdx < gInsuranceOfficeCount && gInsuranceOffices[iIdx][ioActive])
            {
                format(title, sizeof(title), "%s", gInsuranceOffices[iIdx][ioName]);
                format(subtitle, sizeof(subtitle), "Biaya tebus klaim asuransi: $%d per unit", gInsuranceOffices[iIdx][ioClaimFee]);
            }
            else
            {
                format(title, sizeof(title), "ASURANSI KENDARAAN");
                format(subtitle, sizeof(subtitle), "Tebus kendaraan yang rusak/hancur");
            }
        }
        case VEH_UI_SELL_OFFER:
        {
            format(modeStr, sizeof(modeStr), "sell_offer");
            format(title, sizeof(title), "PENAWARAN JUAL BELI KENDARAAN");
            format(subtitle, sizeof(subtitle), "Periksa detail unit & harga sebelum menyetujui transfer atomik");
        }
        default:
        {
            format(modeStr, sizeof(modeStr), "myv");
            format(title, sizeof(title), "KENDARAAN SAYA (/myv)");
            format(subtitle, sizeof(subtitle), "Lacak GPS, kunci, & pantau status kendaraan pribadi");
        }
    }

    Admin_JsonEscape(title, escTitle, sizeof(escTitle));
    Admin_JsonEscape(subtitle, escSub, sizeof(escSub));

    static json[3072];
    new entry[320];
    new ownedCount = Veh_CountOwned(playerid);
    new bool:nearShowroom = VehWorld_IsNearShowroom(playerid, 8.0);
    new rentalVid = Veh_FindPlayerRentalSampId(playerid);
    new rentalSec = (rentalVid != INVALID_VEHICLE_ID) ? gVehRuntime[rentalVid][vrRentalSecLeft] : 0;
    new claimFee = VEH_INSURANCE_CLAIM_FEE;
    if (gVehPlayer[playerid][vpOpenInsIdx] >= 0 && gVehPlayer[playerid][vpOpenInsIdx] < gInsuranceOfficeCount)
    {
        claimFee = gInsuranceOffices[gVehPlayer[playerid][vpOpenInsIdx]][ioClaimFee];
    }

    format(json, sizeof(json),
        "{\"mode\":\"%s\",\"title\":\"%s\",\"subtitle\":\"%s\",\"cash\":%d,\"bank\":%d," \
        "\"ownedCount\":%d,\"maxOwned\":%d,\"nearShowroom\":%s,\"hasRental\":%s,\"rentalSecLeft\":%d,\"claimFee\":%d,\"owned\":[",
        modeStr, escTitle, escSub, gPlayer[playerid][pCash], gPlayer[playerid][pBank],
        ownedCount, VEH_MAX_OWNED_PER_CHAR,
        nearShowroom ? "true" : "false",
        (rentalVid != INVALID_VEHICLE_ID) ? "true" : "false",
        rentalSec, claimFee
    );

    new addedOwned = 0;
    new gIdx = gVehPlayer[playerid][vpOpenGarageIdx];
    for (new s = 0; s < VEH_MAX_OWNED_PER_CHAR; s++)
    {
        if (!gPlayerOwnedVeh[playerid][s][ovUsed]) continue;

        new vid = gPlayerOwnedVeh[playerid][s][ovSampVehId];
        new bool:isSpawned = (vid != INVALID_VEHICLE_ID && vid > 0 && vid < MAX_VEHICLES && IsValidVehicle(vid));
        new fuel = isSpawned ? gVehRuntime[vid][vrFuel] : gPlayerOwnedVeh[playerid][s][ovFuel];
        new bool:locked = isSpawned ? gVehRuntime[vid][vrLocked] : gPlayerOwnedVeh[playerid][s][ovLocked];
        new Float:hp = gPlayerOwnedVeh[playerid][s][ovHealth];
        if (isSpawned) GetVehicleHealth(vid, hp);
        new hpPct = floatround((hp / 1000.0) * 100.0);
        if (hpPct < 0) hpPct = 0;
        if (hpPct > 100) hpPct = 100;

        new status[24], locLabel[64], escName[64], escPlate[32], escLoc[96];
        new bool:canStoreHere = false;
        if (gPlayerOwnedVeh[playerid][s][ovImpounded])
        {
            format(status, sizeof(status), "impound");
            format(locLabel, sizeof(locLabel), "Impound SAPD ($%d)", gPlayerOwnedVeh[playerid][s][ovImpoundFee]);
        }
        else if (gPlayerOwnedVeh[playerid][s][ovInInsurance])
        {
            format(status, sizeof(status), "insurance");
            format(locLabel, sizeof(locLabel), "Kantor Asuransi");
        }
        else if (gPlayerOwnedVeh[playerid][s][ovParkedGarageId] > 0)
        {
            format(status, sizeof(status), "garage");
            VehWorld_GetGarageNameById(gPlayerOwnedVeh[playerid][s][ovParkedGarageId], locLabel, sizeof(locLabel));
        }
        else if (isSpawned)
        {
            format(status, sizeof(status), "active");
            format(locLabel, sizeof(locLabel), "Aktif di Jalan");
            if (gIdx >= 0 && gIdx < gPublicGarageCount && gPublicGarages[gIdx][pgActive])
            {
                if (GetVehicleDistanceFromPoint(vid, gPublicGarages[gIdx][pgPosX], gPublicGarages[gIdx][pgPosY], gPublicGarages[gIdx][pgPosZ]) <= 15.0)
                {
                    canStoreHere = true;
                }
            }
        }
        else
        {
            format(status, sizeof(status), "garage");
            VehWorld_GetGarageNameById(1, locLabel, sizeof(locLabel));
        }

        Admin_JsonEscape(gPlayerOwnedVeh[playerid][s][ovName], escName, sizeof(escName));
        Admin_JsonEscape(gPlayerOwnedVeh[playerid][s][ovPlate], escPlate, sizeof(escPlate));
        Admin_JsonEscape(locLabel, escLoc, sizeof(escLoc));
        new sellPrice = (gPlayerOwnedVeh[playerid][s][ovPurchasePrice] * VEH_SELL_REFUND_PCT) / 100;
        if (sellPrice < 50) sellPrice = 50;

        format(entry, sizeof(entry),
            "%s{\"id\":%d,\"model\":%d,\"name\":\"%s\",\"plate\":\"%s\",\"fuel\":%d,\"hpPct\":%d," \
            "\"locked\":%s,\"status\":\"%s\",\"location\":\"%s\",\"insSlots\":%d,\"sellPrice\":%d," \
            "\"trunkSlots\":%d,\"trunkKg\":%d,\"canStoreHere\":%s}",
            addedOwned > 0 ? "," : "",
            gPlayerOwnedVeh[playerid][s][ovDbId],
            gPlayerOwnedVeh[playerid][s][ovModel],
            escName, escPlate, fuel, hpPct,
            locked ? "true" : "false",
            status, escLoc,
            gPlayerOwnedVeh[playerid][s][ovInsuranceSlots],
            sellPrice,
            gPlayerOwnedVeh[playerid][s][ovTrunkSlots],
            gPlayerOwnedVeh[playerid][s][ovTrunkWeightGram] / 1000,
            canStoreHere ? "true" : "false"
        );
        if (strlen(json) + strlen(entry) + 16 < sizeof(json))
        {
            strcat(json, entry, sizeof(json));
            addedOwned++;
        }
    }

    if (mode == VEH_UI_SELL_OFFER)
    {
        new offerJson[640];
        VehAdv_BuildSellOfferJson(playerid, offerJson, sizeof(offerJson));
        strcat(json, "],\"sellOffer\":", sizeof(json));
        strcat(json, offerJson, sizeof(json));
        strcat(json, "}", sizeof(json));
    }
    else
    {
        strcat(json, "]}", sizeof(json));
    }
    CEF_EmitEvent(playerid, BROWSER_ID_VEHICLE, "veh:state", CEF_STR(json));

    // Katalog Showroom dikirim terpisah dalam potongan <= 16 item (< 2000 byte/chunk)
    // agar selalu jauh di bawah batas 4096 byte string omp-cef v1.4.1.
    if (mode == VEH_UI_SHOWROOM)
    {
        Veh_SendShowroomCatalogChunks(playerid);
    }
    return 1;
}

static stock Veh_SendShowroomCatalogChunks(playerid)
{
    static chunk[2560];
    new entry[192], escName[64], escCat[32];
    new bool:isFirst = true;
    new inChunk = 0;
    format(chunk, sizeof(chunk), "[");

    for (new i = 0; i < gVehCatalogCount; i++)
    {
        if (!gVehCatalog[i][vcActive]) continue;
        Admin_JsonEscape(gVehCatalog[i][vcName], escName, sizeof(escName));
        Admin_JsonEscape(gVehCatalog[i][vcCategory], escCat, sizeof(escCat));
        format(entry, sizeof(entry),
            "%s{\"id\":%d,\"model\":%d,\"name\":\"%s\",\"cat\":\"%s\",\"price\":%d,\"trunkSlots\":%d,\"trunkKg\":%d}",
            inChunk > 0 ? "," : "",
            gVehCatalog[i][vcId], gVehCatalog[i][vcModel], escName, escCat,
            gVehCatalog[i][vcPrice], gVehCatalog[i][vcTrunkSlots], gVehCatalog[i][vcTrunkWeightGram] / 1000
        );

        if (inChunk >= 16 || (strlen(chunk) + strlen(entry) + 4) >= sizeof(chunk))
        {
            strcat(chunk, "]", sizeof(chunk));
            CEF_EmitEvent(playerid, BROWSER_ID_VEHICLE, "veh:catalog_chunk", CEF_BOOL(isFirst), CEF_BOOL(false), CEF_STR(chunk));
            isFirst = false;
            inChunk = 0;
            format(chunk, sizeof(chunk), "[");
            format(entry, sizeof(entry),
                "{\"id\":%d,\"model\":%d,\"name\":\"%s\",\"cat\":\"%s\",\"price\":%d,\"trunkSlots\":%d,\"trunkKg\":%d}",
                gVehCatalog[i][vcId], gVehCatalog[i][vcModel], escName, escCat,
                gVehCatalog[i][vcPrice], gVehCatalog[i][vcTrunkSlots], gVehCatalog[i][vcTrunkWeightGram] / 1000
            );
        }

        strcat(chunk, entry, sizeof(chunk));
        inChunk++;
    }

    strcat(chunk, "]", sizeof(chunk));
    CEF_EmitEvent(playerid, BROWSER_ID_VEHICLE, "veh:catalog_chunk", CEF_BOOL(isFirst), CEF_BOOL(true), CEF_STR(chunk));
}

static stock bool:VehCef_ValidateGate(playerid, browserid)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS || !IsPlayerConnected(playerid)) return false;
    if (browserid != BROWSER_ID_VEHICLE || !gPlayer[playerid][pLoggedIn] || !gPlayer[playerid][pVehicleUiOpen]) return false;
    if (gPlayer[playerid][pKnockedDown])
    {
        CefBridge_CloseVehicle(playerid);
        return false;
    }
    new now = GetTickCount();
    if (gVehPlayer[playerid][vpLastActionTick] != 0 && (now - gVehPlayer[playerid][vpLastActionTick]) < VEH_ACTION_COOLDOWN_MS)
    {
        Veh_SendUiFeedback(playerid, false, "Terlalu cepat! Tunggu sesaat.");
        return false;
    }
    gVehPlayer[playerid][vpLastActionTick] = now;
    return true;
}

public OnCefVehUiReady(playerid, browserid)
{
    if (browserid != BROWSER_ID_VEHICLE || !gPlayer[playerid][pLoggedIn] || !gPlayer[playerid][pVehicleUiOpen]) return 1;
    Veh_SendUiState(playerid);
    return 1;
}

public OnCefVehClose(playerid, browserid)
{
    if (browserid != BROWSER_ID_VEHICLE) return 1;
    gVehPlayer[playerid][vpUiMode] = VEH_UI_NONE;
    CefBridge_CloseVehicle(playerid);
    return 1;
}

public OnCefVehBuy(playerid, browserid, catalogId, color1, color2, const walletStr[])
{
    if (!VehCef_ValidateGate(playerid, browserid)) return 1;
    if (gVehPlayer[playerid][vpUiMode] != VEH_UI_SHOWROOM)
    {
        Veh_SendUiFeedback(playerid, false, "Mode Showroom tidak aktif.");
        return 1;
    }
    new E_ECON_WALLET:wallet = (!strcmp(walletStr, "bank", true)) ? ECON_WALLET_BANK : ECON_WALLET_CASH;
    VehWorld_BuyFromShowroom(playerid, catalogId, color1, color2, wallet);
    return 1;
}

public OnCefVehSell(playerid, browserid, vehDbId)
{
    if (!VehCef_ValidateGate(playerid, browserid)) return 1;
    VehWorld_SellOwnedToState(playerid, vehDbId);
    return 1;
}

public OnCefVehGarageStore(playerid, browserid, vehDbId)
{
    if (!VehCef_ValidateGate(playerid, browserid)) return 1;
    if (gVehPlayer[playerid][vpUiMode] != VEH_UI_GARAGE) return 1;
    VehWorld_StoreInGarage(playerid, gVehPlayer[playerid][vpOpenGarageIdx], vehDbId, true);
    return 1;
}

public OnCefVehGarageTake(playerid, browserid, vehDbId)
{
    if (!VehCef_ValidateGate(playerid, browserid)) return 1;
    if (gVehPlayer[playerid][vpUiMode] != VEH_UI_GARAGE) return 1;
    VehWorld_TakeFromGarage(playerid, gVehPlayer[playerid][vpOpenGarageIdx], vehDbId);
    return 1;
}

public OnCefVehMyvAction(playerid, browserid, const actionStr[], vehDbId)
{
    if (!VehCef_ValidateGate(playerid, browserid)) return 1;
    new slot = Veh_FindOwnedSlotByDbId(playerid, vehDbId);
    if (slot == -1)
    {
        Veh_SendUiFeedback(playerid, false, "Kendaraan tidak ditemukan.");
        return 1;
    }

    if (!strcmp(actionStr, "locate", true))
    {
        if (gPlayerOwnedVeh[playerid][slot][ovImpounded])
        {
            Veh_SetGpsToPoint(playerid, VEH_IMPOUND_NPC_X, VEH_IMPOUND_NPC_Y, VEH_IMPOUND_NPC_Z, "Loket Impound SAPD");
            Veh_SendUiFeedback(playerid, true, "GPS diarahkan ke Loket Impound SAPD (Kantor Polisi Verona).");
            return 1;
        }
        if (gPlayerOwnedVeh[playerid][slot][ovInInsurance])
        {
            if (gInsuranceOfficeCount > 0)
            {
                Veh_SetGpsToPoint(playerid, gInsuranceOffices[0][ioPosX], gInsuranceOffices[0][ioPosY], gInsuranceOffices[0][ioPosZ], gInsuranceOffices[0][ioName]);
                Veh_SendUiFeedback(playerid, true, "GPS diarahkan ke Kantor Asuransi Kendaraan LS.");
            }
            return 1;
        }
        if (gPlayerOwnedVeh[playerid][slot][ovParkedGarageId] > 0)
        {
            new gId = gPlayerOwnedVeh[playerid][slot][ovParkedGarageId];
            if (gId > VEH_FAMILY_GARAGE_ID_OFFSET)
            {
                if (CallLocalFunction("FamilyGarage_LocateForPlayer", "ii", playerid, gId - VEH_FAMILY_GARAGE_ID_OFFSET) != 0)
                {
                    Veh_SendUiFeedback(playerid, true, "GPS diarahkan ke lokasi Garasi Gang tempat kendaraan tersimpan.");
                    return 1;
                }
            }
            else if (gId > VEH_PRIV_GARAGE_ID_OFFSET)
            {
                if (CallLocalFunction("PropGarage_LocateForPlayer", "ii", playerid, gId - VEH_PRIV_GARAGE_ID_OFFSET) != 0)
                {
                    Veh_SendUiFeedback(playerid, true, "GPS diarahkan ke lokasi Garasi Pribadi tempat kendaraan tersimpan.");
                    return 1;
                }
            }
            for (new i = 0; i < gPublicGarageCount; i++)
            {
                if (gPublicGarages[i][pgActive] && gPublicGarages[i][pgId] == gId)
                {
                    Veh_SetGpsToPoint(playerid, gPublicGarages[i][pgPosX], gPublicGarages[i][pgPosY], gPublicGarages[i][pgPosZ], gPublicGarages[i][pgName]);
                    Veh_SendUiFeedback(playerid, true, "GPS diarahkan ke lokasi Garasi tempat kendaraan tersimpan.");
                    return 1;
                }
            }
            Veh_SendUiFeedback(playerid, false, "Lokasi garasi kendaraan tidak ditemukan.");
            return 1;
        }
        new vid = gPlayerOwnedVeh[playerid][slot][ovSampVehId];
        if (vid != INVALID_VEHICLE_ID && vid > 0 && vid < MAX_VEHICLES && IsValidVehicle(vid))
        {
            new Float:vx, Float:vy, Float:vz;
            GetVehiclePos(vid, vx, vy, vz);
            Veh_SetGpsToPoint(playerid, vx, vy, vz, gPlayerOwnedVeh[playerid][slot][ovName]);
            Veh_SendUiFeedback(playerid, true, "GPS diarahkan ke posisi terakhir kendaraan Anda.");
        }
        else
        {
            Veh_SendUiFeedback(playerid, false, "Kendaraan tidak sedang aktif di jalan.");
        }
        return 1;
    }

    if (!strcmp(actionStr, "lock", true))
    {
        new vid = gPlayerOwnedVeh[playerid][slot][ovSampVehId];
        if (vid == INVALID_VEHICLE_ID || !IsValidVehicle(vid))
        {
            Veh_SendUiFeedback(playerid, false, "Kendaraan harus sedang aktif di jalan untuk dikunci/dibuka.");
            return 1;
        }
        Veh_ToggleLockByVid(playerid, vid, true);
        Veh_SendUiState(playerid);
        return 1;
    }

    if (!strcmp(actionStr, "sell", true))
    {
        VehWorld_SellOwnedToState(playerid, vehDbId);
        return 1;
    }
    return 1;
}

public OnCefVehRentalRent(playerid, browserid, modelId, const walletStr[])
{
    if (!VehCef_ValidateGate(playerid, browserid)) return 1;
    if (gVehPlayer[playerid][vpUiMode] != VEH_UI_RENTAL) return 1;
    new E_ECON_WALLET:wallet = (!strcmp(walletStr, "bank", true)) ? ECON_WALLET_BANK : ECON_WALLET_CASH;
    VehWorld_RentVehicle(playerid, gVehPlayer[playerid][vpOpenRentalIdx], modelId, wallet);
    return 1;
}

public OnCefVehRentalReturn(playerid, browserid)
{
    if (!VehCef_ValidateGate(playerid, browserid)) return 1;
    VehWorld_ReturnRental(playerid);
    return 1;
}

public OnCefVehInsuranceClaim(playerid, browserid, vehDbId, const walletStr[])
{
    if (!VehCef_ValidateGate(playerid, browserid)) return 1;
    if (gVehPlayer[playerid][vpUiMode] != VEH_UI_INSURANCE) return 1;
    new E_ECON_WALLET:wallet = (!strcmp(walletStr, "bank", true)) ? ECON_WALLET_BANK : ECON_WALLET_CASH;
    VehWorld_ClaimInsurance(playerid, gVehPlayer[playerid][vpOpenInsIdx], vehDbId, wallet);
    return 1;
}

public OnCefVehSellOfferResp(playerid, browserid, accept, const walletStr[])
{
    if (!VehCef_ValidateGate(playerid, browserid)) return 1;
    if (gVehPlayer[playerid][vpUiMode] != VEH_UI_SELL_OFFER) return 1;
    VehAdv_HandleSellOfferResponse(playerid, (accept != 0), walletStr);
    return 1;
}
