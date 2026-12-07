#if defined _SRC_PROPERTIES_CEF_INC
    #endinput
#endif
#define _SRC_PROPERTIES_CEF_INC

// Jembatan CEF Sistem Properti Terpadu (BROWSER_ID_PROPERTY = 1024):
//   - Mode "detail": Ringkasan & Aksi, Kunci & Tamu (Rumah), Pengaturan & Penyimpanan.
//   - Mode "mylist": Daftar seluruh properti dimiliki/disewa/akses kunci + Pasang GPS (Dual-Channel Purple Waypoint).
//   - Proteksi ESC penuh via CefBridge_CloseProperty -> pLastModalCloseTick.

forward OnCefPropUiReady(playerid, browserid);
forward OnCefPropClose(playerid, browserid);
forward OnCefPropAction(playerid, browserid, const action[], const propTypeStr[], propId, const extraStr[]);
forward OnCefPropKeyAdd(playerid, browserid, houseId, const targetInput[]);
forward OnCefPropKeyRemove(playerid, browserid, houseId, targetCharId);
forward OnCefPropSetInterior(playerid, browserid, houseId, presetId, const walletStr[]);
forward OnCefPropSetName(playerid, browserid, const propTypeStr[], propId, const newName[]);

static stock PropCef_TypeToStr(propType, dest[], len)
{
    switch (propType)
    {
        case PROP_TYPE_HOUSE: format(dest, len, "house");
        case PROP_TYPE_RUSUN: format(dest, len, "rusun");
        case PROP_TYPE_GUDANG: format(dest, len, "gudang");
        case PROP_TYPE_GARAGE: format(dest, len, "garage");
        default: format(dest, len, "none");
    }
}

static stock PropCef_StrToType(const s[])
{
    if (!strcmp(s, "house", true)) return PROP_TYPE_HOUSE;
    if (!strcmp(s, "rusun", true)) return PROP_TYPE_RUSUN;
    if (!strcmp(s, "gudang", true)) return PROP_TYPE_GUDANG;
    if (!strcmp(s, "garage", true)) return PROP_TYPE_GARAGE;
    return PROP_TYPE_NONE;
}

static stock PropCef_FindIdxByTypeAndDbId(propType, dbId)
{
    if (propType == PROP_TYPE_HOUSE) return PropHouse_FindByDbId(dbId);
    if (propType == PROP_TYPE_RUSUN) return PropRusun_FindByDbId(dbId);
    if (propType == PROP_TYPE_GUDANG) return PropGudang_FindByDbId(dbId);
    if (propType == PROP_TYPE_GARAGE) return PropGarage_FindByDbId(dbId);
    return -1;
}

public PropCef_OpenDetail(playerid, propType, propIdx)
{
    if (!IsPlayerConnected(playerid) || !gPlayer[playerid][pLoggedIn] || !gPlayer[playerid][pCefReady])
    {
        Hud_Notify(playerid, "error", "Properti", "Anda harus masuk kota dan CEF harus siap.", 3500);
        return 0;
    }
    if (gPlayer[playerid][pKnockedDown])
    {
        Hud_Notify(playerid, "error", "Properti", "Tidak dapat membuka menu properti saat pingsan.", 3500);
        return 0;
    }

    Lifestyle_CloseCompetingModals(playerid, BROWSER_ID_PROPERTY);
    gPropPlayer[playerid][ppOpenMode] = 0;
    gPropPlayer[playerid][ppOpenPropType] = propType;
    gPropPlayer[playerid][ppOpenPropIdx] = propIdx;

    if (gPlayer[playerid][pPropertyOpen])
    {
        PropCef_SendState(playerid);
        return 1;
    }
    return CefBridge_OpenProperty(playerid);
}

public PropCef_OpenMyList(playerid)
{
    if (!IsPlayerConnected(playerid) || !gPlayer[playerid][pLoggedIn] || !gPlayer[playerid][pCefReady])
    {
        Hud_Notify(playerid, "error", "Properti", "Anda harus masuk kota dan CEF harus siap.", 3500);
        return 0;
    }
    if (gPlayer[playerid][pKnockedDown])
    {
        Hud_Notify(playerid, "error", "Properti", "Tidak dapat membuka daftar properti saat pingsan.", 3500);
        return 0;
    }

    Lifestyle_CloseCompetingModals(playerid, BROWSER_ID_PROPERTY);
    gPropPlayer[playerid][ppOpenMode] = 1;
    gPropPlayer[playerid][ppOpenPropType] = PROP_TYPE_NONE;
    gPropPlayer[playerid][ppOpenPropIdx] = -1;

    if (gPlayer[playerid][pPropertyOpen])
    {
        PropCef_SendState(playerid);
        return 1;
    }
    return CefBridge_OpenProperty(playerid);
}

public PropCef_SendFeedback(playerid, bool:ok, const message[])
{
    if (playerid < 0 || playerid >= MAX_PLAYERS || !IsPlayerConnected(playerid)) return 0;
    if (gPlayer[playerid][pPropertyOpen])
    {
        CEF_EmitEvent(playerid, BROWSER_ID_PROPERTY, "prop:feedback", CEF_BOOL(ok), CEF_STR(message));
    }
    Hud_Notify(playerid, ok ? "success" : "error", "Properti", message, 4200);
    return 1;
}

static stock PropCef_BuildMyListJson(playerid, dest[], maxLen)
{
    new charId = gPlayer[playerid][pCharId];
    new bool:first = true;
    dest[0] = '\0';
    new entry[320], escName[96], rentTxt[48], escRent[64];

    // 1. Rumah dimiliki atau pemegang kunci
    for (new i = 0; i < PROP_MAX_HOUSES; i++)
    {
        if (!gPropHouses[i][phActive]) continue;
        new bool:isOwner = (gPropHouses[i][phOwnerCharId] == charId);
        new bool:isKey = (!isOwner && PropHouse_HasKey(i, charId));
        if (!isOwner && !isKey) continue;

        Prop_EscapeJson(gPropHouses[i][phName], escName, sizeof(escName));
        format(entry, sizeof(entry),
            "%s{\"type\":\"house\",\"id\":%d,\"name\":\"%s\",\"role\":\"%s\",\"locked\":%s,\"price\":%d,\"rentText\":\"Permanen\",\"x\":%.2f,\"y\":%.2f,\"z\":%.2f}",
            first ? "" : ",",
            gPropHouses[i][phDbId], escName, isOwner ? "owner" : "key",
            gPropHouses[i][phLocked] ? "true" : "false",
            gPropHouses[i][phPrice],
            gPropHouses[i][phExtX], gPropHouses[i][phExtY], gPropHouses[i][phExtZ]);
        if (strlen(dest) + strlen(entry) + 8 >= maxLen) break;
        strcat(dest, entry, maxLen);
        first = false;
    }

    // 2. Rusun disewa
    for (new i = 0; i < PROP_MAX_RUSUNS; i++)
    {
        if (!gPropRusuns[i][prActive] || gPropRusuns[i][prOwnerCharId] != charId) continue;
        Prop_EscapeJson(gPropRusuns[i][prName], escName, sizeof(escName));
        Prop_FormatRentRemaining(gPropRusuns[i][prRentRemSec], rentTxt, sizeof(rentTxt));
        Prop_EscapeJson(rentTxt, escRent, sizeof(escRent));
        format(entry, sizeof(entry),
            "%s{\"type\":\"rusun\",\"id\":%d,\"name\":\"%s\",\"role\":\"tenant\",\"locked\":%s,\"price\":%d,\"rentText\":\"%s\",\"x\":%.2f,\"y\":%.2f,\"z\":%.2f}",
            first ? "" : ",",
            gPropRusuns[i][prDbId], escName,
            gPropRusuns[i][prLocked] ? "true" : "false",
            gPropRusuns[i][prRentPrice], escRent,
            gPropRusuns[i][prExtX], gPropRusuns[i][prExtY], gPropRusuns[i][prExtZ]);
        if (strlen(dest) + strlen(entry) + 8 >= maxLen) break;
        strcat(dest, entry, maxLen);
        first = false;
    }

    // 3. Gudang disewa
    for (new i = 0; i < PROP_MAX_GUDANGS; i++)
    {
        if (!gPropGudangs[i][pgdActive] || gPropGudangs[i][pgdOwnerCharId] != charId) continue;
        Prop_EscapeJson(gPropGudangs[i][pgdName], escName, sizeof(escName));
        Prop_FormatRentRemaining(gPropGudangs[i][pgdRentRemSec], rentTxt, sizeof(rentTxt));
        Prop_EscapeJson(rentTxt, escRent, sizeof(escRent));
        format(entry, sizeof(entry),
            "%s{\"type\":\"gudang\",\"id\":%d,\"name\":\"%s\",\"role\":\"tenant\",\"locked\":false,\"price\":%d,\"rentText\":\"%s\",\"x\":%.2f,\"y\":%.2f,\"z\":%.2f}",
            first ? "" : ",",
            gPropGudangs[i][pgdDbId], escName,
            gPropGudangs[i][pgdRentPrice], escRent,
            gPropGudangs[i][pgdPosX], gPropGudangs[i][pgdPosY], gPropGudangs[i][pgdPosZ]);
        if (strlen(dest) + strlen(entry) + 8 >= maxLen) break;
        strcat(dest, entry, maxLen);
        first = false;
    }

    // 4. Garasi Pribadi dimiliki
    for (new i = 0; i < PROP_MAX_GARAGES; i++)
    {
        if (!gPropGarages[i][pgrActive] || gPropGarages[i][pgrOwnerCharId] != charId) continue;
        Prop_EscapeJson(gPropGarages[i][pgrName], escName, sizeof(escName));
        format(entry, sizeof(entry),
            "%s{\"type\":\"garage\",\"id\":%d,\"name\":\"%s\",\"role\":\"owner\",\"locked\":%s,\"price\":%d,\"rentText\":\"Permanen (%d slot)\",\"x\":%.2f,\"y\":%.2f,\"z\":%.2f}",
            first ? "" : ",",
            gPropGarages[i][pgrDbId], escName,
            gPropGarages[i][pgrLocked] ? "true" : "false",
            gPropGarages[i][pgrPrice], gPropGarages[i][pgrMaxVehicles],
            gPropGarages[i][pgrPosX], gPropGarages[i][pgrPosY], gPropGarages[i][pgrPosZ]);
        if (strlen(dest) + strlen(entry) + 8 >= maxLen) break;
        strcat(dest, entry, maxLen);
        first = false;
    }
}

public PropCef_SendState(playerid)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS || !IsPlayerConnected(playerid) || !gPlayer[playerid][pPropertyOpen]) return 0;

    static json[3400];
    static myListJson[1400];
    PropCef_BuildMyListJson(playerid, myListJson, sizeof(myListJson));

    new mode = gPropPlayer[playerid][ppOpenMode];
    new pType = gPropPlayer[playerid][ppOpenPropType];
    new pIdx = gPropPlayer[playerid][ppOpenPropIdx];
    new charId = gPlayer[playerid][pCharId];

    // Validasi apakah detail yang terbuka masih aktif; jika tidak, pindah ke mode mylist
    new bool:hasDetail = false;
    if (mode == 0)
    {
        if (pType == PROP_TYPE_HOUSE && pIdx >= 0 && pIdx < PROP_MAX_HOUSES && gPropHouses[pIdx][phActive]) hasDetail = true;
        else if (pType == PROP_TYPE_RUSUN && pIdx >= 0 && pIdx < PROP_MAX_RUSUNS && gPropRusuns[pIdx][prActive]) hasDetail = true;
        else if (pType == PROP_TYPE_GUDANG && pIdx >= 0 && pIdx < PROP_MAX_GUDANGS && gPropGudangs[pIdx][pgdActive]) hasDetail = true;
        else if (pType == PROP_TYPE_GARAGE && pIdx >= 0 && pIdx < PROP_MAX_GARAGES && gPropGarages[pIdx][pgrActive]) hasDetail = true;
    }

    if (!hasDetail)
    {
        format(json, sizeof(json),
            "{\"mode\":\"mylist\",\"cash\":%d,\"bank\":%d,\"detail\":null,\"myProperties\":[%s]}",
            gPlayer[playerid][pCash], gPlayer[playerid][pBank], myListJson);
        CEF_EmitEvent(playerid, BROWSER_ID_PROPERTY, "prop:state", CEF_STR(json));
        return 1;
    }

    new typeStr[16], name[65], ownerName[MAX_PLAYER_NAME + 1], rentText[48];
    new dbId = 0, price = 0, sellRefund = 0, ownerCharId = 0, rentRemSec = 0;
    new bool:locked = true, bool:isOwner = false, bool:hasKey = false, bool:isInside = false, bool:isNear = false;
    new vaultSlots = 0, vaultKg = 0, garageUsed = 0, garageMax = 0, housePreset = 0;
    new Float:px = 0.0, Float:py = 0.0, Float:pz = 0.0;

    new pInt = GetPlayerInterior(playerid);
    new pVw = GetPlayerVirtualWorld(playerid);
    PropCef_TypeToStr(pType, typeStr, sizeof(typeStr));

    if (pType == PROP_TYPE_HOUSE)
    {
        dbId = gPropHouses[pIdx][phDbId];
        format(name, sizeof(name), "%s", gPropHouses[pIdx][phName]);
        ownerCharId = gPropHouses[pIdx][phOwnerCharId];
        format(ownerName, sizeof(ownerName), "%s", gPropHouses[pIdx][phOwnerName]);
        price = gPropHouses[pIdx][phPrice];
        sellRefund = (price * PROP_SELL_REFUND_PCT) / 100;
        if (sellRefund < 100) sellRefund = 100;
        locked = gPropHouses[pIdx][phLocked];
        isOwner = (ownerCharId > 0 && ownerCharId == charId);
        hasKey = (!isOwner && PropHouse_HasKey(pIdx, charId));
        isInside = (pInt == gPropHouses[pIdx][phIntInt] && pVw == gPropHouses[pIdx][phIntVw]);
        isNear = isInside || (pInt == gPropHouses[pIdx][phExtInt] && pVw == gPropHouses[pIdx][phExtVw]
            && IsPlayerInRangeOfPoint(playerid, 6.0, gPropHouses[pIdx][phExtX], gPropHouses[pIdx][phExtY], gPropHouses[pIdx][phExtZ]));
        housePreset = gPropHouses[pIdx][phType];
        new vW = 100000;
        Prop_GetHouseVaultSpec(housePreset, vaultSlots, vW);
        vaultKg = vW / 1000;
        px = gPropHouses[pIdx][phExtX]; py = gPropHouses[pIdx][phExtY]; pz = gPropHouses[pIdx][phExtZ];
        format(rentText, sizeof(rentText), "Kepemilikan Permanen");
    }
    else if (pType == PROP_TYPE_RUSUN)
    {
        dbId = gPropRusuns[pIdx][prDbId];
        format(name, sizeof(name), "%s", gPropRusuns[pIdx][prName]);
        ownerCharId = gPropRusuns[pIdx][prOwnerCharId];
        format(ownerName, sizeof(ownerName), "%s", gPropRusuns[pIdx][prOwnerName]);
        price = gPropRusuns[pIdx][prRentPrice];
        rentRemSec = gPropRusuns[pIdx][prRentRemSec];
        locked = gPropRusuns[pIdx][prLocked];
        isOwner = (ownerCharId > 0 && ownerCharId == charId);
        isInside = (pInt == gPropRusuns[pIdx][prIntInt] && pVw == gPropRusuns[pIdx][prIntVw]);
        isNear = isInside || (pInt == gPropRusuns[pIdx][prExtInt] && pVw == gPropRusuns[pIdx][prExtVw]
            && IsPlayerInRangeOfPoint(playerid, 6.0, gPropRusuns[pIdx][prExtX], gPropRusuns[pIdx][prExtY], gPropRusuns[pIdx][prExtZ]));
        vaultSlots = PROP_RUSUN_VAULT_SLOTS;
        vaultKg = PROP_RUSUN_VAULT_WEIGHT_G / 1000;
        px = gPropRusuns[pIdx][prExtX]; py = gPropRusuns[pIdx][prExtY]; pz = gPropRusuns[pIdx][prExtZ];
        if (ownerCharId > 0) Prop_FormatRentRemaining(rentRemSec, rentText, sizeof(rentText));
        else format(rentText, sizeof(rentText), "30 Hari / Periode");
    }
    else if (pType == PROP_TYPE_GUDANG)
    {
        dbId = gPropGudangs[pIdx][pgdDbId];
        format(name, sizeof(name), "%s", gPropGudangs[pIdx][pgdName]);
        ownerCharId = gPropGudangs[pIdx][pgdOwnerCharId];
        format(ownerName, sizeof(ownerName), "%s", gPropGudangs[pIdx][pgdOwnerName]);
        price = gPropGudangs[pIdx][pgdRentPrice];
        rentRemSec = gPropGudangs[pIdx][pgdRentRemSec];
        locked = false;
        isOwner = (ownerCharId > 0 && ownerCharId == charId);
        isInside = false;
        isNear = (pInt == gPropGudangs[pIdx][pgdExtInt] && pVw == gPropGudangs[pIdx][pgdExtVw]
            && IsPlayerInRangeOfPoint(playerid, 6.0, gPropGudangs[pIdx][pgdPosX], gPropGudangs[pIdx][pgdPosY], gPropGudangs[pIdx][pgdPosZ]));
        vaultSlots = PROP_GUDANG_VAULT_SLOTS;
        vaultKg = PROP_GUDANG_VAULT_WEIGHT_G / 1000;
        px = gPropGudangs[pIdx][pgdPosX]; py = gPropGudangs[pIdx][pgdPosY]; pz = gPropGudangs[pIdx][pgdPosZ];
        if (ownerCharId > 0) Prop_FormatRentRemaining(rentRemSec, rentText, sizeof(rentText));
        else format(rentText, sizeof(rentText), "30 Hari / Periode");
    }
    else if (pType == PROP_TYPE_GARAGE)
    {
        dbId = gPropGarages[pIdx][pgrDbId];
        format(name, sizeof(name), "%s", gPropGarages[pIdx][pgrName]);
        ownerCharId = gPropGarages[pIdx][pgrOwnerCharId];
        format(ownerName, sizeof(ownerName), "%s", gPropGarages[pIdx][pgrOwnerName]);
        price = gPropGarages[pIdx][pgrPrice];
        sellRefund = (price * PROP_SELL_REFUND_PCT) / 100;
        if (sellRefund < 100) sellRefund = 100;
        locked = gPropGarages[pIdx][pgrLocked];
        isOwner = (ownerCharId > 0 && ownerCharId == charId);
        isNear = (pInt == gPropGarages[pIdx][pgrInterior] && pVw == gPropGarages[pIdx][pgrVw]
            && IsPlayerInRangeOfPoint(playerid, 8.0, gPropGarages[pIdx][pgrPosX], gPropGarages[pIdx][pgrPosY], gPropGarages[pIdx][pgrPosZ]));
        garageMax = gPropGarages[pIdx][pgrMaxVehicles];
        garageUsed = isOwner ? PropGarage_CountPlayerStoredVeh(playerid, dbId) : 0;
        px = gPropGarages[pIdx][pgrPosX]; py = gPropGarages[pIdx][pgrPosY]; pz = gPropGarages[pIdx][pgrPosZ];
        format(rentText, sizeof(rentText), "Kepemilikan Permanen");
    }

    // Daftar kunci tamu (khusus Rumah)
    new keysJson[512];
    keysJson[0] = '\0';
    if (pType == PROP_TYPE_HOUSE)
    {
        new bool:firstK = true;
        for (new k = 0; k < PROP_MAX_KEYS_PER_HOUSE; k++)
        {
            if (!gPropHouseKeys[pIdx][k][hkUsed]) continue;
            new escKn[64], kItem[112];
            Prop_EscapeJson(gPropHouseKeys[pIdx][k][hkCharName], escKn, sizeof(escKn));
            format(kItem, sizeof(kItem), "%s{\"charId\":%d,\"name\":\"%s\"}",
                firstK ? "" : ",", gPropHouseKeys[pIdx][k][hkCharId], escKn);
            if (strlen(keysJson) + strlen(kItem) + 4 < sizeof(keysJson))
            {
                strcat(keysJson, kItem, sizeof(keysJson));
                firstK = false;
            }
        }
    }

    new escName[96], escOwner[64], escRent[64];
    Prop_EscapeJson(name, escName, sizeof(escName));
    Prop_EscapeJson(ownerName, escOwner, sizeof(escOwner));
    Prop_EscapeJson(rentText, escRent, sizeof(escRent));

    format(json, sizeof(json),
        "{\"mode\":\"detail\",\"cash\":%d,\"bank\":%d,\"renovFee\":%d,\"detail\":{" \
        "\"type\":\"%s\",\"id\":%d,\"name\":\"%s\",\"owned\":%s,\"ownerName\":\"%s\"," \
        "\"isOwner\":%s,\"hasKey\":%s,\"locked\":%s,\"isInside\":%s,\"isNear\":%s," \
        "\"price\":%d,\"sellRefund\":%d,\"rentRemSec\":%d,\"rentText\":\"%s\"," \
        "\"vaultSlots\":%d,\"vaultKg\":%d,\"garageUsed\":%d,\"garageMax\":%d," \
        "\"housePreset\":%d,\"x\":%.2f,\"y\":%.2f,\"z\":%.2f,\"keys\":[%s]}," \
        "\"myProperties\":[%s]}",
        gPlayer[playerid][pCash], gPlayer[playerid][pBank], PROP_INTERIOR_CHANGE_FEE,
        typeStr, dbId, escName, (ownerCharId > 0) ? "true" : "false", escOwner,
        isOwner ? "true" : "false", hasKey ? "true" : "false",
        locked ? "true" : "false", isInside ? "true" : "false", isNear ? "true" : "false",
        price, sellRefund, rentRemSec, escRent,
        vaultSlots, vaultKg, garageUsed, garageMax,
        housePreset, px, py, pz, keysJson,
        myListJson
    );
    CEF_EmitEvent(playerid, BROWSER_ID_PROPERTY, "prop:state", CEF_STR(json));
    return 1;
}

public OnCefPropUiReady(playerid, browserid)
{
    if (browserid != BROWSER_ID_PROPERTY || !gPlayer[playerid][pLoggedIn] || !gPlayer[playerid][pPropertyOpen]) return 1;
    PropCef_SendState(playerid);
    return 1;
}

public OnCefPropClose(playerid, browserid)
{
    if (browserid != BROWSER_ID_PROPERTY) return 1;
    CefBridge_CloseProperty(playerid);
    return 1;
}

public OnCefPropAction(playerid, browserid, const action[], const propTypeStr[], propId, const extraStr[])
{
    if (browserid != BROWSER_ID_PROPERTY || !gPlayer[playerid][pLoggedIn] || !gPlayer[playerid][pPropertyOpen]) return 1;
    if (gPlayer[playerid][pKnockedDown])
    {
        CefBridge_CloseProperty(playerid);
        return 1;
    }

    if (!strcmp(action, "switch_mylist", true))
    {
        gPropPlayer[playerid][ppOpenMode] = 1;
        PropCef_SendState(playerid);
        return 1;
    }

    new pType = PropCef_StrToType(propTypeStr);
    new pIdx = PropCef_FindIdxByTypeAndDbId(pType, propId);
    if (pType == PROP_TYPE_NONE || pIdx == -1)
    {
        PropCef_SendFeedback(playerid, false, "Data properti tidak ditemukan.");
        return 1;
    }

    if (!strcmp(action, "select_detail", true))
    {
        gPropPlayer[playerid][ppOpenMode] = 0;
        gPropPlayer[playerid][ppOpenPropType] = pType;
        gPropPlayer[playerid][ppOpenPropIdx] = pIdx;
        PropCef_SendState(playerid);
        return 1;
    }

    if (!strcmp(action, "gps", true))
    {
        new Float:gx = 0.0, Float:gy = 0.0, Float:gz = 0.0;
        new pName[65];
        if (pType == PROP_TYPE_HOUSE) { gx = gPropHouses[pIdx][phExtX]; gy = gPropHouses[pIdx][phExtY]; gz = gPropHouses[pIdx][phExtZ]; format(pName, sizeof(pName), "%s", gPropHouses[pIdx][phName]); }
        else if (pType == PROP_TYPE_RUSUN) { gx = gPropRusuns[pIdx][prExtX]; gy = gPropRusuns[pIdx][prExtY]; gz = gPropRusuns[pIdx][prExtZ]; format(pName, sizeof(pName), "%s", gPropRusuns[pIdx][prName]); }
        else if (pType == PROP_TYPE_GUDANG) { gx = gPropGudangs[pIdx][pgdPosX]; gy = gPropGudangs[pIdx][pgdPosY]; gz = gPropGudangs[pIdx][pgdPosZ]; format(pName, sizeof(pName), "%s", gPropGudangs[pIdx][pgdName]); }
        else if (pType == PROP_TYPE_GARAGE) { gx = gPropGarages[pIdx][pgrPosX]; gy = gPropGarages[pIdx][pgrPosY]; gz = gPropGarages[pIdx][pgrPosZ]; format(pName, sizeof(pName), "%s", gPropGarages[pIdx][pgrName]); }

        Minimap_SetManualWaypoint(playerid, gx, gy, gz, 5.0);
        new gMsg[128];
        format(gMsg, sizeof(gMsg), "Rute GPS dipasang menuju %s.", pName);
        PropCef_SendFeedback(playerid, true, gMsg);
        return 1;
    }

    if (!Prop_CheckCooldown(playerid, false))
    {
        PropCef_SendFeedback(playerid, false, "Tunggu sesaat sebelum melakukan aksi berikutnya.");
        return 1;
    }

    new E_ECON_WALLET:wallet = (!strcmp(extraStr, "bank", true)) ? ECON_WALLET_BANK : ECON_WALLET_CASH;

    if (!strcmp(action, "buy", true))
    {
        if (pType == PROP_TYPE_HOUSE) PropHouse_Buy(playerid, pIdx, wallet);
        else if (pType == PROP_TYPE_GARAGE) PropGarage_Buy(playerid, pIdx, wallet);
        else if (pType == PROP_TYPE_RUSUN) PropRusun_RentOrExtend(playerid, pIdx, wallet, false);
        else if (pType == PROP_TYPE_GUDANG) PropGudang_RentOrExtend(playerid, pIdx, wallet, false);
        else PropCef_SendFeedback(playerid, false, "Jenis properti tidak mendukung pembelian/sewa.");
        return 1;
    }
    if (!strcmp(action, "extend", true))
    {
        if (pType == PROP_TYPE_RUSUN) PropRusun_RentOrExtend(playerid, pIdx, wallet, true);
        else if (pType == PROP_TYPE_GUDANG) PropGudang_RentOrExtend(playerid, pIdx, wallet, true);
        else PropCef_SendFeedback(playerid, false, "Perpanjangan sewa hanya tersedia untuk Rusun dan Gudang.");
        return 1;
    }
    if (!strcmp(action, "sell", true) || !strcmp(action, "release", true))
    {
        if (pType == PROP_TYPE_HOUSE) PropHouse_Sell(playerid, pIdx);
        else if (pType == PROP_TYPE_GARAGE) PropGarage_Sell(playerid, pIdx);
        else if (pType == PROP_TYPE_RUSUN) PropRusun_Release(playerid, pIdx);
        else if (pType == PROP_TYPE_GUDANG) PropGudang_Release(playerid, pIdx);
        else PropCef_SendFeedback(playerid, false, "Jenis properti tidak valid untuk pelepasan.");
        return 1;
    }
    if (!strcmp(action, "lock", true))
    {
        if (pType == PROP_TYPE_HOUSE) PropHouse_ToggleLock(playerid, pIdx);
        else if (pType == PROP_TYPE_RUSUN) PropRusun_ToggleLock(playerid, pIdx);
        else if (pType == PROP_TYPE_GARAGE) PropGarage_ToggleLock(playerid, pIdx);
        else PropCef_SendFeedback(playerid, false, "Gudang diakses langsung dari gerbang luar tanpa kunci pintu.");
        return 1;
    }
    if (!strcmp(action, "enter", true))
    {
        if (pType == PROP_TYPE_GUDANG)
        {
            PropCef_SendFeedback(playerid, false, "Gudang menggunakan akses penyimpanan langsung di gerbang luar (tanpa interior).");
            return 1;
        }
        CefBridge_CloseProperty(playerid);
        if (pType == PROP_TYPE_HOUSE) PropHouse_Enter(playerid, pIdx);
        else if (pType == PROP_TYPE_RUSUN) PropRusun_Enter(playerid, pIdx);
        return 1;
    }
    if (!strcmp(action, "exit", true))
    {
        if (pType == PROP_TYPE_GUDANG)
        {
            PropCef_SendFeedback(playerid, false, "Gudang tidak memiliki interior.");
            return 1;
        }
        CefBridge_CloseProperty(playerid);
        if (pType == PROP_TYPE_HOUSE) PropHouse_Exit(playerid, pIdx);
        else if (pType == PROP_TYPE_RUSUN) PropRusun_Exit(playerid, pIdx);
        return 1;
    }
    if (!strcmp(action, "open_vault", true))
    {
        Prop_OpenVault(playerid, pType, pIdx);
        return 1;
    }
    if (!strcmp(action, "open_garage", true))
    {
        if (pType == PROP_TYPE_GARAGE) PropGarage_OpenVehicleUi(playerid, pIdx);
        else PropCef_SendFeedback(playerid, false, "Aksi ini khusus untuk Garasi Pribadi.");
        return 1;
    }
    printf("[PROP][CEF][WARN] Aksi prop:action tidak dikenal pid=%d action='%s' type='%s' id=%d", playerid, action, propTypeStr, propId);
    PropCef_SendFeedback(playerid, false, "Aksi properti tidak dikenali.");
    return 1;
}

public OnCefPropKeyAdd(playerid, browserid, houseId, const targetInput[])
{
    if (browserid != BROWSER_ID_PROPERTY || !gPlayer[playerid][pLoggedIn] || !gPlayer[playerid][pPropertyOpen]) return 1;
    new hIdx = PropHouse_FindByDbId(houseId);
    if (hIdx == -1)
    {
        PropCef_SendFeedback(playerid, false, "Rumah tidak ditemukan.");
        return 1;
    }
    PropHouse_GrantKeyRequest(playerid, hIdx, targetInput);
    return 1;
}

public OnCefPropKeyRemove(playerid, browserid, houseId, targetCharId)
{
    if (browserid != BROWSER_ID_PROPERTY || !gPlayer[playerid][pLoggedIn] || !gPlayer[playerid][pPropertyOpen]) return 1;
    new hIdx = PropHouse_FindByDbId(houseId);
    if (hIdx == -1)
    {
        PropCef_SendFeedback(playerid, false, "Rumah tidak ditemukan.");
        return 1;
    }
    PropHouse_RevokeKey(playerid, hIdx, targetCharId);
    return 1;
}

public OnCefPropSetInterior(playerid, browserid, houseId, presetId, const walletStr[])
{
    if (browserid != BROWSER_ID_PROPERTY || !gPlayer[playerid][pLoggedIn] || !gPlayer[playerid][pPropertyOpen]) return 1;
    new hIdx = PropHouse_FindByDbId(houseId);
    if (hIdx == -1)
    {
        PropCef_SendFeedback(playerid, false, "Rumah tidak ditemukan.");
        return 1;
    }
    new E_ECON_WALLET:wallet = (!strcmp(walletStr, "bank", true)) ? ECON_WALLET_BANK : ECON_WALLET_CASH;
    PropHouse_ChangeInterior(playerid, hIdx, presetId, wallet, false);
    return 1;
}

public OnCefPropSetName(playerid, browserid, const propTypeStr[], propId, const newName[])
{
    if (browserid != BROWSER_ID_PROPERTY || !gPlayer[playerid][pLoggedIn] || !gPlayer[playerid][pPropertyOpen]) return 1;
    new pType = PropCef_StrToType(propTypeStr);
    new pIdx = PropCef_FindIdxByTypeAndDbId(pType, propId);
    if (pType == PROP_TYPE_NONE || pIdx == -1)
    {
        PropCef_SendFeedback(playerid, false, "Properti tidak ditemukan.");
        return 1;
    }

    new clean[49];
    Prop_SanitizeText(newName, clean, sizeof(clean));
    if (strlen(clean) < 3)
    {
        PropCef_SendFeedback(playerid, false, "Nama properti minimal 3 karakter.");
        return 1;
    }

    new charId = gPlayer[playerid][pCharId];
    new q[256];
    if (pType == PROP_TYPE_HOUSE)
    {
        if (gPropHouses[pIdx][phOwnerCharId] != charId) { PropCef_SendFeedback(playerid, false, "Hanya pemilik yang dapat mengganti nama."); return 1; }
        format(gPropHouses[pIdx][phName], 65, "%s", clean);
        PropHouse_RefreshVisuals(pIdx);
        if (Db_IsConnected()) { mysql_format(gDbHandle, q, sizeof(q), "UPDATE houses SET name='%e' WHERE id=%d", clean, propId); mysql_tquery(gDbHandle, q); }
    }
    else if (pType == PROP_TYPE_RUSUN)
    {
        if (gPropRusuns[pIdx][prOwnerCharId] != charId) { PropCef_SendFeedback(playerid, false, "Hanya penyewa yang dapat mengganti nama."); return 1; }
        format(gPropRusuns[pIdx][prName], 65, "%s", clean);
        PropRusun_RefreshVisuals(pIdx);
        if (Db_IsConnected()) { mysql_format(gDbHandle, q, sizeof(q), "UPDATE rusuns SET name='%e' WHERE id=%d", clean, propId); mysql_tquery(gDbHandle, q); }
    }
    else if (pType == PROP_TYPE_GUDANG)
    {
        if (gPropGudangs[pIdx][pgdOwnerCharId] != charId) { PropCef_SendFeedback(playerid, false, "Hanya penyewa yang dapat mengganti nama."); return 1; }
        format(gPropGudangs[pIdx][pgdName], 65, "%s", clean);
        PropGudang_RefreshVisuals(pIdx);
        if (Db_IsConnected()) { mysql_format(gDbHandle, q, sizeof(q), "UPDATE gudangs SET name='%e' WHERE id=%d", clean, propId); mysql_tquery(gDbHandle, q); }
    }
    else if (pType == PROP_TYPE_GARAGE)
    {
        if (gPropGarages[pIdx][pgrOwnerCharId] != charId) { PropCef_SendFeedback(playerid, false, "Hanya pemilik yang dapat mengganti nama."); return 1; }
        format(gPropGarages[pIdx][pgrName], 65, "%s", clean);
        PropGarage_RefreshVisuals(pIdx);
        if (Db_IsConnected()) { mysql_format(gDbHandle, q, sizeof(q), "UPDATE private_garages SET name='%e' WHERE id=%d", clean, propId); mysql_tquery(gDbHandle, q); }
    }

    PropCef_SendFeedback(playerid, true, "Nama properti berhasil diperbarui.");
    PropCef_SendState(playerid);
    return 1;
}
