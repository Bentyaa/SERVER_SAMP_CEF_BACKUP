#if defined _SRC_INVENTORY_SHOP_SYSTEM_INC
    #endinput
#endif
#define _SRC_INVENTORY_SHOP_SYSTEM_INC

// Sistem Warung / Toko CEF (`shops` & `shop_items`, BROWSER_ID_SHOP = 1007):
//   - Pembelian 1 transaksi atomik lewat Econ_ChargeWithGrant() di economy_api.inc!
//   - Modul ini TIDAK PERNAH menyentuh characters.cash/bank secara langsung.
//   - 0 %s, 0 mysql_query sinkron, validasi jarak <= 2.5m, integer harga/qty ketat.

enum E_SHOP_DEF
{
    bool:shActive,
    shDbId,
    shCode[33],
    shLabel[49],
    shType[16],
    Float:shPosX,
    Float:shPosY,
    Float:shPosZ,
    Float:shRotZ,
    shInterior,
    shVirtualWorld,
    Text3D:shLabelId,
    STREAMER_TAG_PICKUP:shPickupId,
    STREAMER_TAG_MAP_ICON:shMapIconId
};

enum E_SHOP_ITEM_DEF
{
    bool:siActive,
    siDbId,
    siShopId,
    siItemId,
    siPrice,
    siStock,
    siSortOrder
};

new gShops[INV_MAX_SHOPS][E_SHOP_DEF];
new gShopItems[INV_MAX_SHOP_ITEMS][E_SHOP_ITEM_DEF];

stock Shop_DestroyAll()
{
    for (new i = 0; i < INV_MAX_SHOPS; i++)
    {
        if (gShops[i][shActive])
        {
            if (gShops[i][shLabelId] != Text3D:INVALID_STREAMER_ID && gShops[i][shLabelId] != Text3D:0)
            {
                DestroyDynamic3DTextLabel(gShops[i][shLabelId]);
            }
            if (IsValidDynamicPickup(gShops[i][shPickupId]))
            {
                DestroyDynamicPickup(gShops[i][shPickupId]);
            }
            if (IsValidDynamicMapIcon(gShops[i][shMapIconId]))
            {
                DestroyDynamicMapIcon(gShops[i][shMapIconId]);
            }
        }
        gShops[i][shActive] = false;
        gShops[i][shDbId] = 0;
        gShops[i][shLabelId] = Text3D:0;
        gShops[i][shPickupId] = STREAMER_TAG_PICKUP:INVALID_STREAMER_ID;
        gShops[i][shMapIconId] = STREAMER_TAG_MAP_ICON:INVALID_STREAMER_ID;
    }
    for (new j = 0; j < INV_MAX_SHOP_ITEMS; j++)
    {
        gShopItems[j][siActive] = false;
        gShopItems[j][siDbId] = 0;
    }
}

stock Shop_FindFreeIndex()
{
    for (new i = 0; i < INV_MAX_SHOPS; i++)
    {
        if (!gShops[i][shActive])
        {
            return i;
        }
    }
    return -1;
}

stock Shop_FindIndexByDbId(shopId)
{
    if (shopId <= 0)
    {
        return -1;
    }
    for (new i = 0; i < INV_MAX_SHOPS; i++)
    {
        if (gShops[i][shActive] && gShops[i][shDbId] == shopId)
        {
            return i;
        }
    }
    return -1;
}

stock Shop_FindItemIndexByDbId(shopItemId)
{
    if (shopItemId <= 0)
    {
        return -1;
    }
    for (new i = 0; i < INV_MAX_SHOP_ITEMS; i++)
    {
        if (gShopItems[i][siActive] && gShopItems[i][siDbId] == shopItemId)
        {
            return i;
        }
    }
    return -1;
}

stock Shop_FindNearestIndex(playerid, Float:maxRange = INV_INTERACT_RANGE)
{
    new Float:px, Float:py, Float:pz;
    GetPlayerPos(playerid, px, py, pz);
    new pint = GetPlayerInterior(playerid);
    new pvw = GetPlayerVirtualWorld(playerid);

    new bestIdx = -1;
    new Float:bestDist = maxRange + 0.01;
    for (new i = 0; i < INV_MAX_SHOPS; i++)
    {
        if (!gShops[i][shActive])
        {
            continue;
        }
        if (gShops[i][shInterior] != pint || gShops[i][shVirtualWorld] != pvw)
        {
            continue;
        }
        new Float:dx = px - gShops[i][shPosX];
        new Float:dy = py - gShops[i][shPosY];
        new Float:dz = pz - gShops[i][shPosZ];
        new Float:dist = floatsqroot(dx * dx + dy * dy + dz * dz);
        if (dist < bestDist)
        {
            bestDist = dist;
            bestIdx = i;
        }
    }
    return bestIdx;
}

stock Shop_SpawnPoint(dbId, const code[], const label[], const sType[], Float:x, Float:y, Float:z, Float:rotZ, interior, vw)
{
    new idx = Shop_FindIndexByDbId(dbId);
    if (idx == -1)
    {
        idx = Shop_FindFreeIndex();
    }
    if (idx == -1)
    {
        return 0;
    }
    if (gShops[idx][shActive])
    {
        if (gShops[idx][shLabelId] != Text3D:INVALID_STREAMER_ID && gShops[idx][shLabelId] != Text3D:0)
        {
            DestroyDynamic3DTextLabel(gShops[idx][shLabelId]);
        }
        if (IsValidDynamicPickup(gShops[idx][shPickupId]))
        {
            DestroyDynamicPickup(gShops[idx][shPickupId]);
        }
        if (IsValidDynamicMapIcon(gShops[idx][shMapIconId]))
        {
            DestroyDynamicMapIcon(gShops[idx][shMapIconId]);
        }
    }

    gShops[idx][shActive] = true;
    gShops[idx][shDbId] = dbId;
    Inv_SanitizeText(code, gShops[idx][shCode], 33);
    Inv_SanitizeText(label, gShops[idx][shLabel], 49);
    Inv_SanitizeText(sType, gShops[idx][shType], 16);
    gShops[idx][shPosX] = x;
    gShops[idx][shPosY] = y;
    gShops[idx][shPosZ] = z;
    gShops[idx][shRotZ] = rotZ;
    gShops[idx][shInterior] = interior;
    gShops[idx][shVirtualWorld] = vw;

    new pickupModel = 2992;
    new mapIconType = 17;
    if (!strcmp(gShops[idx][shType], "farmasi", true))
    {
        pickupModel = 1240;
        mapIconType = 22;
    }
    else if (!strcmp(gShops[idx][shType], "perkakas", true))
    {
        pickupModel = 1277;
        mapIconType = 48;
    }

    new text[144];
    format(text, sizeof(text), "{E7C48B}[TOKO #%d]\n{FFFFFF}%s", dbId, gShops[idx][shLabel]);
    gShops[idx][shLabelId] = CreateDynamic3DTextLabel(text, 0xE7C48BFF, x, y, z + 0.45, 12.0, INVALID_PLAYER_ID, INVALID_VEHICLE_ID, 1, vw, interior);
    gShops[idx][shPickupId] = CreateDynamicPickup(pickupModel, 1, x, y, z, vw, interior, -1, 50.0);
    gShops[idx][shMapIconId] = CreateDynamicMapIcon(x, y, z, mapIconType, 0, vw, interior, -1, 300.0, MAPICON_LOCAL);
    return 1;
}

forward Shop_InitFromDb();
public Shop_InitFromDb()
{
    Shop_DestroyAll();
    if (!Db_IsConnected())
    {
        return 0;
    }
    new q[256];
    mysql_format(
        gDbHandle, q, sizeof(q),
        "SELECT id, code, label, shop_type, pos_x, pos_y, pos_z, rot_z, interior, virtual_world FROM shops ORDER BY id ASC LIMIT %d",
        INV_MAX_SHOPS
    );
    mysql_tquery(gDbHandle, q, "OnShopsLoaded", "");
    return 1;
}

forward OnShopsLoaded();
public OnShopsLoaded()
{
    new rows = cache_num_rows();
    new count = 0;
    new code[33], label[49], sType[16];
    for (new r = 0; r < rows; r++)
    {
        new dbId = 0, interior = 0, vw = 0;
        new Float:x = 0.0, Float:y = 0.0, Float:z = 0.0, Float:rotZ = 0.0;
        cache_get_value_name_int(r, "id", dbId);
        cache_get_value_name(r, "code", code, sizeof(code));
        cache_get_value_name(r, "label", label, sizeof(label));
        cache_get_value_name(r, "shop_type", sType, sizeof(sType));
        cache_get_value_name_float(r, "pos_x", x);
        cache_get_value_name_float(r, "pos_y", y);
        cache_get_value_name_float(r, "pos_z", z);
        cache_get_value_name_float(r, "rot_z", rotZ);
        cache_get_value_name_int(r, "interior", interior);
        cache_get_value_name_int(r, "virtual_world", vw);

        if (Shop_SpawnPoint(dbId, code, label, sType, x, y, z, rotZ, interior, vw))
        {
            count++;
        }
    }
    printf("[INV][SHOP] Dimuat %d titik warung/toko dari MariaDB.", count);

    new q[192];
    mysql_format(
        gDbHandle, q, sizeof(q),
        "SELECT id, shop_id, item_id, price, stock, sort_order FROM shop_items ORDER BY shop_id ASC, sort_order ASC, id ASC LIMIT %d",
        INV_MAX_SHOP_ITEMS
    );
    mysql_tquery(gDbHandle, q, "OnShopItemsLoaded", "");
    return 1;
}

forward OnShopItemsLoaded();
public OnShopItemsLoaded()
{
    new rows = cache_num_rows();
    new count = 0;
    for (new r = 0; r < rows && r < INV_MAX_SHOP_ITEMS; r++)
    {
        new dbId = 0, shopId = 0, itemId = 0, price = 0, itemStock = -1, sortOrder = 0;
        cache_get_value_name_int(r, "id", dbId);
        cache_get_value_name_int(r, "shop_id", shopId);
        cache_get_value_name_int(r, "item_id", itemId);
        cache_get_value_name_int(r, "price", price);
        cache_get_value_name_int(r, "stock", itemStock);
        cache_get_value_name_int(r, "sort_order", sortOrder);

        if (dbId > 0 && shopId > 0 && itemId > 0 && itemId < INV_MAX_CATALOG && gItemCatalog[itemId][eItemExists] && price > 0)
        {
            gShopItems[count][siActive] = true;
            gShopItems[count][siDbId] = dbId;
            gShopItems[count][siShopId] = shopId;
            gShopItems[count][siItemId] = itemId;
            gShopItems[count][siPrice] = price;
            gShopItems[count][siStock] = itemStock;
            gShopItems[count][siSortOrder] = sortOrder;
            count++;
        }
    }
    printf("[INV][SHOP] Dimuat %d produk warung/toko dari MariaDB.", count);
    return 1;
}

stock bool:Shop_IsPlayerNearOpenShop(playerid)
{
    new idx = gInvPlayer[playerid][invOpenShopIdx];
    if (idx < 0 || idx >= INV_MAX_SHOPS || !gShops[idx][shActive])
    {
        return false;
    }
    if (GetPlayerInterior(playerid) != gShops[idx][shInterior] || GetPlayerVirtualWorld(playerid) != gShops[idx][shVirtualWorld])
    {
        return false;
    }
    return IsPlayerInRangeOfPoint(playerid, INV_INTERACT_RANGE, gShops[idx][shPosX], gShops[idx][shPosY], gShops[idx][shPosZ]);
}

public Shop_Close(playerid)
{
    gInvPlayer[playerid][invOpenShopIdx] = -1;
    CefBridge_CloseShop(playerid);
    return 1;
}

public Shop_SendState(playerid)
{
    if (!IsPlayerConnected(playerid) || !gPlayer[playerid][pShopOpen])
    {
        return 0;
    }
    new shopIdx = gInvPlayer[playerid][invOpenShopIdx];
    if (shopIdx < 0 || shopIdx >= INV_MAX_SHOPS || !gShops[shopIdx][shActive])
    {
        Shop_Close(playerid);
        return 0;
    }

    new shopDbId = gShops[shopIdx][shDbId];
    static itemsPayload[3072];
    new entry[320];
    itemsPayload[0] = '\0';

    for (new i = 0; i < INV_MAX_SHOP_ITEMS; i++)
    {
        if (!gShopItems[i][siActive] || gShopItems[i][siShopId] != shopDbId)
        {
            continue;
        }
        new itemId = gShopItems[i][siItemId];
        if (itemId <= 0 || itemId >= INV_MAX_CATALOG || !gItemCatalog[itemId][eItemExists])
        {
            continue;
        }
        format(entry, sizeof(entry), "%s%d~%d~%s~%d~%d~%d~%s~%s",
            itemsPayload[0] == '\0' ? "" : "|",
            gShopItems[i][siDbId],
            itemId,
            gItemCatalog[itemId][eItemName],
            gShopItems[i][siPrice],
            gShopItems[i][siStock],
            gItemCatalog[itemId][eItemWeightGram],
            gItemCatalog[itemId][eItemIconFile],
            gItemCatalog[itemId][eItemDesc]
        );
        if (strlen(itemsPayload) + strlen(entry) + 4 >= sizeof(itemsPayload))
        {
            // Keep the entire catalogue below the per-event CEF limit.
            CEF_EmitEvent(playerid, BROWSER_ID_SHOP, "shop:chunk", CEF_STR(itemsPayload));
            itemsPayload[0] = '\0';
        }
        strcat(itemsPayload, entry, sizeof(itemsPayload));
    }

    new curWeight = Inv_CalcPlayerWeight(playerid);
    CEF_EmitEvent(
        playerid,
        BROWSER_ID_SHOP,
        "shop:state",
        CEF_STR(gShops[shopIdx][shLabel]),
        CEF_STR(gShops[shopIdx][shType]),
        CEF_INT(gPlayer[playerid][pCash]),
        CEF_INT(gPlayer[playerid][pBank]),
        CEF_INT(curWeight),
        CEF_INT(INV_MAX_WEIGHT_GRAM),
        CEF_STR(itemsPayload)
    );
    return 1;
}

stock Shop_BroadcastStateToShopViewers(shopDbId)
{
    for (new c = 0; c < gConnectedCount; c++)
    {
        new p = gConnectedPlayers[c];
        if (!IsPlayerConnected(p) || !gPlayer[p][pShopOpen])
        {
            continue;
        }
        new sIdx = gInvPlayer[p][invOpenShopIdx];
        if (sIdx >= 0 && sIdx < INV_MAX_SHOPS && gShops[sIdx][shDbId] == shopDbId)
        {
            Shop_SendState(p);
        }
    }
}

forward OnCefShopUiReady(playerid, browserid);
public OnCefShopUiReady(playerid, browserid)
{
    if (browserid != BROWSER_ID_SHOP || !gPlayer[playerid][pLoggedIn] || !gPlayer[playerid][pShopOpen])
    {
        return 1;
    }
    if (!Shop_IsPlayerNearOpenShop(playerid))
    {
        Shop_Close(playerid);
        return 1;
    }
    new rpName[MAX_PLAYER_NAME + 1];
    Player_GetRpName(playerid, rpName, sizeof(rpName));
    CEF_EmitEvent(playerid, browserid, "inv:player_meta", CEF_STR(rpName));
    Inv_SendCatalogToCef(playerid);
    Inv_SyncToCef(playerid);
    Shop_SendState(playerid);
    return 1;
}

forward OnCefShopClose(playerid, browserid);
public OnCefShopClose(playerid, browserid)
{
    if (browserid != BROWSER_ID_SHOP)
    {
        return 1;
    }
    Shop_Close(playerid);
    return 1;
}

forward OnCefShopBuy(playerid, browserid, shopItemId, const qtyStr[], const walletMode[], requestedSlot);
public OnCefShopBuy(playerid, browserid, shopItemId, const qtyStr[], const walletMode[], requestedSlot)
{
    if (browserid != BROWSER_ID_SHOP || !gPlayer[playerid][pLoggedIn] || !gPlayer[playerid][pShopOpen])
    {
        return 1;
    }
    if (gPlayer[playerid][pKnockedDown] || !Shop_IsPlayerNearOpenShop(playerid))
    {
        CEF_EmitEvent(playerid, BROWSER_ID_SHOP, "shop:result", CEF_BOOL(false), CEF_STR("Anda terlalu jauh dari warung atau sedang pingsan."));
        Shop_Close(playerid);
        return 1;
    }
    if (Inv_IsTxBusy(playerid))
    {
        CEF_EmitEvent(playerid, BROWSER_ID_SHOP, "shop:result", CEF_BOOL(false), CEF_STR("Tunggu transaksi sebelumnya selesai."));
        return 1;
    }
    if (!Econ_DbIsConnected())
    {
        CEF_EmitEvent(playerid, BROWSER_ID_SHOP, "shop:result", CEF_BOOL(false), CEF_STR("Koneksi database transaksi sedang tidak aktif."));
        return 1;
    }

    new nowTick = GetTickCount();
    if (nowTick - gInvPlayer[playerid][invLastShopTick] < INV_SHOP_COOLDOWN_MS)
    {
        CEF_EmitEvent(playerid, BROWSER_ID_SHOP, "shop:result", CEF_BOOL(false), CEF_STR("Terlalu cepat membeli. Tunggu sesaat."));
        return 1;
    }

    new qty = 0;
    if (!Econ_ParsePositiveInt(qtyStr, qty) || qty < 1 || qty > INV_SHOP_MAX_QTY_PER_BUY)
    {
        CEF_EmitEvent(playerid, BROWSER_ID_SHOP, "shop:result", CEF_BOOL(false), CEF_STR("Jumlah pembelian harus bilangan bulat 1 hingga 20."));
        return 1;
    }

    new E_ECON_WALLET:wallet = ECON_WALLET_CASH;
    if (!strcmp(walletMode, "cash", true))
    {
        wallet = ECON_WALLET_CASH;
    }
    else if (!strcmp(walletMode, "bank", true))
    {
        wallet = ECON_WALLET_BANK;
    }
    else
    {
        CEF_EmitEvent(playerid, BROWSER_ID_SHOP, "shop:result", CEF_BOOL(false), CEF_STR("Metode pembayaran tidak valid (pilih Tunai atau Bank)."));
        return 1;
    }

    new shopIdx = gInvPlayer[playerid][invOpenShopIdx];
    new itemIdx = Shop_FindItemIndexByDbId(shopItemId);
    if (shopIdx < 0 || itemIdx == -1 || gShopItems[itemIdx][siShopId] != gShops[shopIdx][shDbId])
    {
        CEF_EmitEvent(playerid, BROWSER_ID_SHOP, "shop:result", CEF_BOOL(false), CEF_STR("Produk tidak tersedia di warung ini."));
        return 1;
    }

    new itemId = gShopItems[itemIdx][siItemId];
    new unitPrice = gShopItems[itemIdx][siPrice];
    new itemStock = gShopItems[itemIdx][siStock];
    if (itemId <= 0 || itemId >= INV_MAX_CATALOG || !gItemCatalog[itemId][eItemExists] || unitPrice <= 0)
    {
        CEF_EmitEvent(playerid, BROWSER_ID_SHOP, "shop:result", CEF_BOOL(false), CEF_STR("Data item tidak valid."));
        return 1;
    }
    if (itemStock != -1 && itemStock < qty)
    {
        CEF_EmitEvent(playerid, BROWSER_ID_SHOP, "shop:result", CEF_BOOL(false), CEF_STR("Stok produk tidak mencukupi."));
        Shop_SendState(playerid);
        return 1;
    }
    if (unitPrice > (ECON_MAX_TX_AMOUNT / qty))
    {
        CEF_EmitEvent(playerid, BROWSER_ID_SHOP, "shop:result", CEF_BOOL(false), CEF_STR("Total harga melebihi batas transaksi."));
        return 1;
    }

    new totalPrice = unitPrice * qty;
    if (wallet == ECON_WALLET_CASH && gPlayer[playerid][pCash] < totalPrice)
    {
        CEF_EmitEvent(playerid, BROWSER_ID_SHOP, "shop:result", CEF_BOOL(false), CEF_STR("Uang tunai Anda tidak mencukupi."));
        return 1;
    }
    if (wallet == ECON_WALLET_BANK && gPlayer[playerid][pBank] < totalPrice)
    {
        CEF_EmitEvent(playerid, BROWSER_ID_SHOP, "shop:result", CEF_BOOL(false), CEF_STR("Saldo bank Anda tidak mencukupi."));
        return 1;
    }
    if (Inv_CalcPlayerWeight(playerid) + (qty * gItemCatalog[itemId][eItemWeightGram]) > INV_MAX_WEIGHT_GRAM)
    {
        CEF_EmitEvent(playerid, BROWSER_ID_SHOP, "shop:result", CEF_BOOL(false), CEF_STR("Tas Anda tidak muat menampung berat barang ini (batas 85,00 kg)."));
        return 1;
    }

    if (requestedSlot < -1 || requestedSlot >= INV_MAX_SLOTS) return 1;
    new dstSlot = requestedSlot == -1 ? Inv_PickBestSlotForItem(playerid, itemId, qty) : requestedSlot;
    if (dstSlot == -1)
    {
        CEF_EmitEvent(playerid, BROWSER_ID_SHOP, "shop:result", CEF_BOOL(false), CEF_STR("Tas penuh atau tumpukan slot sudah maksimal."));
        return 1;
    }

    new note[64];
    format(note, sizeof(note), "Beli %dx %s", qty, gItemCatalog[itemId][eItemName]);

    gInvPlayer[playerid][invLastShopTick] = nowTick;
    gInvPlayer[playerid][invTxBusy] = true;

    // 1 transaksi atomik (potong uang + kurangi stok + beri item + ledger + audit) lewat modul ekonomi!
    if (!Econ_ChargeWithGrant(
        playerid,
        wallet,
        unitPrice,
        "shop_buy",
        gShops[shopIdx][shLabel],
        note,
        ECON_GRANT_SHOP_ITEM,
        gShops[shopIdx][shDbId],
        shopItemId,
        itemId,
        qty,
        dstSlot,
        INV_MAX_WEIGHT_GRAM,
        "OnShopBuyDone",
        itemIdx * (INV_SHOP_MAX_QTY_PER_BUY + 1) + qty
    ))
    {
        gInvPlayer[playerid][invTxBusy] = false;
        CEF_EmitEvent(playerid, BROWSER_ID_SHOP, "shop:result", CEF_BOOL(false), CEF_STR("Transaksi ditolak oleh sistem ekonomi."));
    }
    return 1;
}

forward OnShopBuyDone(charId, resolvedPid, ok, reasonCode, newStock, purchase);
public OnShopBuyDone(charId, resolvedPid, ok, reasonCode, newStock, purchase)
{
    #pragma unused charId
    new shopItemIdx = purchase / (INV_SHOP_MAX_QTY_PER_BUY + 1);
    new qty = purchase % (INV_SHOP_MAX_QTY_PER_BUY + 1);
    new affectedShopId = 0;
    if (shopItemIdx >= 0 && shopItemIdx < INV_MAX_SHOP_ITEMS && gShopItems[shopItemIdx][siActive])
    {
        affectedShopId = gShopItems[shopItemIdx][siShopId];
        if (newStock >= 0)
        {
            gShopItems[shopItemIdx][siStock] = newStock;
        }
    }

    if (resolvedPid != INVALID_PLAYER_ID && IsPlayerConnected(resolvedPid))
    {
        gInvPlayer[resolvedPid][invTxBusy] = false;

        if (ok == 1)
        {
            new msg[96];
            if (shopItemIdx >= 0 && shopItemIdx < INV_MAX_SHOP_ITEMS)
            {
                new itemId = gShopItems[shopItemIdx][siItemId];
                format(msg, sizeof(msg), "Purchased %d %s for $%d", qty, gItemCatalog[itemId][eItemName], qty * gShopItems[shopItemIdx][siPrice]);
            }
            else
            {
                format(msg, sizeof(msg), "Pembelian berhasil! Barang masuk ke tas Anda.");
            }
            if (gPlayer[resolvedPid][pShopOpen])
            {
                CEF_EmitEvent(resolvedPid, BROWSER_ID_SHOP, "shop:result", CEF_BOOL(true), CEF_STR(msg));
            }
            Hud_SendToast(resolvedPid, "success", "Pembelian Berhasil", msg, 3500);
        }
        else
        {
            new errMsg[128];
            switch (reasonCode)
            {
                case 1: format(errMsg, sizeof(errMsg), "Produk atau harga baru saja berubah. Katalog dimuat ulang.");
                case 2: format(errMsg, sizeof(errMsg), "Stok produk baru saja habis dibeli pemain lain. Uang Anda utuh.");
                case 3: format(errMsg, sizeof(errMsg), "Saldo Anda tidak mencukupi. Tidak ada uang terpotong.");
                case 4: format(errMsg, sizeof(errMsg), "Tas penuh / slot tujuan berubah. Uang Anda utuh, tas dimuat ulang.");
                default: format(errMsg, sizeof(errMsg), "Pembelian dibatalkan karena kesalahan database. Uang Anda utuh.");
            }
            if (gPlayer[resolvedPid][pShopOpen])
            {
                CEF_EmitEvent(resolvedPid, BROWSER_ID_SHOP, "shop:result", CEF_BOOL(false), CEF_STR(errMsg));
            }
            else
            {
                Hud_Notify(resolvedPid, "error", "Warung", errMsg, 4200);
            }
        }

        // Selalu muat ulang tas (dan shop:state lewat OnInvLoaded) agar cache 100% sinkron DB
        Inv_LoadFromDb(resolvedPid);
    }

    if (affectedShopId > 0)
    {
        Shop_BroadcastStateToShopViewers(affectedShopId);
    }
    return 1;
}

CMD:warung(playerid, const params[])
{
    #pragma unused params
    if (!gPlayer[playerid][pLoggedIn] || !gPlayer[playerid][pCefReady])
    {
        Hud_Notify(playerid, "error", "Warung", "Anda harus masuk kota dan CEF harus siap.", 3800);
        return 1;
    }
    if (gPlayer[playerid][pKnockedDown] || IsPlayerInAnyVehicle(playerid))
    {
        Hud_Notify(playerid, "error", "Warung", "Tidak dapat berbelanja saat pingsan atau di dalam kendaraan.", 3800);
        return 1;
    }
    if (gPlayer[playerid][pShopOpen])
    {
        Shop_Close(playerid);
        return 1;
    }

    new idx = Shop_FindNearestIndex(playerid, INV_INTERACT_RANGE);
    if (idx == -1)
    {
        Hud_Notify(playerid, "warning", "Warung", "Anda harus berada dalam jarak 2.5 meter dari titik warung/toko.", 3800);
        return 1;
    }

    // Tutup modal CEF lain bila sedang terbuka agar tidak tumpang tindih
    if (gPlayer[playerid][pInvOpen])
    {
        Storage_CloseForPlayer(playerid);
        CefBridge_CloseInventory(playerid);
    }
    if (gPlayer[playerid][pBankOpen]) Bank_Close(playerid);
    if (gPlayer[playerid][pAdminPanelOpen]) CefBridge_CloseAdmin(playerid);
    if (gPlayer[playerid][pTicketOpen]) CefBridge_CloseTicket(playerid);
    if (gPlayer[playerid][pCreditsOpen]) CefBridge_CloseCredits(playerid);

    gInvPlayer[playerid][invOpenShopIdx] = idx;
    CefBridge_OpenShop(playerid);
    return 1;
}
alias:warung("toko", "beli")

CMD:addshop(playerid, const params[])
{
    if (!Econ_HasAdminLevel(playerid, 4))
    {
        Hud_Notify(playerid, "error", "Akses Ditolak", "Perintah ini khusus Admin (level 4+) atau RCON.", 3800);
        return 1;
    }
    if (!Db_IsConnected())
    {
        Hud_Notify(playerid, "error", "Admin Toko", "Database belum aktif.", 3800);
        return 1;
    }
    new sType[16], rawLabel[49];
    if (sscanf(params, "s[16]s[49]", sType, rawLabel))
    {
        Hud_Notify(playerid, "info", "Penggunaan /addshop", "/addshop [warung/farmasi/perkakas] [nama toko]", 4200);
        return 1;
    }
    if (strcmp(sType, "warung", true) != 0 && strcmp(sType, "farmasi", true) != 0 && strcmp(sType, "perkakas", true) != 0)
    {
        Hud_Notify(playerid, "error", "Admin Toko", "Tipe toko harus salah satu: warung, farmasi, atau perkakas.", 4000);
        return 1;
    }
    new cleanLabel[49];
    Inv_SanitizeText(rawLabel, cleanLabel, sizeof(cleanLabel));
    if (strlen(cleanLabel) < 3)
    {
        Hud_Notify(playerid, "error", "Admin Toko", "Nama toko minimal 3 karakter.", 3800);
        return 1;
    }

    new Float:x, Float:y, Float:z, Float:a;
    GetPlayerPos(playerid, x, y, z);
    GetPlayerFacingAngle(playerid, a);
    new interior = GetPlayerInterior(playerid);
    new vw = GetPlayerVirtualWorld(playerid);

    new code[33];
    format(code, sizeof(code), "shop_%d_%d", gettime(), random(999));

    new q[384];
    mysql_format(
        gDbHandle, q, sizeof(q),
        "INSERT INTO shops (code, label, shop_type, pos_x, pos_y, pos_z, rot_z, interior, virtual_world, created_by_user_id) VALUES ('%e', '%e', '%e', %f, %f, %f, %f, %d, %d, NULLIF(%d, 0))",
        code, cleanLabel, sType, x, y, z, a, interior, vw, gPlayer[playerid][pUserId]
    );
    mysql_tquery(gDbHandle, q, "OnAdminAddShopDone", "iisssffffii",
        playerid, gInvPlayer[playerid][invSessionSeq], code, cleanLabel, sType, x, y, z, a, interior, vw);
    return 1;
}

forward OnAdminAddShopDone(playerid, seq, const code[], const label[], const sType[], Float:x, Float:y, Float:z, Float:a, interior, vw);
public OnAdminAddShopDone(playerid, seq, const code[], const label[], const sType[], Float:x, Float:y, Float:z, Float:a, interior, vw)
{
    new newId = cache_insert_id();
    if (newId <= 0)
    {
        if (IsPlayerConnected(playerid) && gInvPlayer[playerid][invSessionSeq] == seq)
        {
            Hud_Notify(playerid, "error", "Admin Toko", "Gagal menambahkan warung/toko ke database.", 4000);
        }
        return 1;
    }
    Shop_SpawnPoint(newId, code, label, sType, x, y, z, a, interior, vw);

    new summary[144];
    format(summary, sizeof(summary), "Menambah toko #%d (%s) '%s'", newId, sType, label);
    Db_AuditLog("admin", "addshop", gPlayer[playerid][pUserId], gPlayer[playerid][pCharId], 0, 0, summary);

    if (IsPlayerConnected(playerid) && gInvPlayer[playerid][invSessionSeq] == seq)
    {
        new msg[128];
        format(msg, sizeof(msg), "Toko #%d '%s' berhasil ditambahkan.", newId, label);
        Hud_Notify(playerid, "success", "Admin Toko", msg, 4000);
    }
    return 1;
}

CMD:delshop(playerid, const params[])
{
    if (!Econ_HasAdminLevel(playerid, 4))
    {
        Hud_Notify(playerid, "error", "Akses Ditolak", "Perintah ini khusus Admin (level 4+) atau RCON.", 3800);
        return 1;
    }
    new shopId;
    if (sscanf(params, "i", shopId) || shopId <= 0)
    {
        Hud_Notify(playerid, "info", "Penggunaan /delshop", "/delshop [shop_id]", 4000);
        return 1;
    }
    new idx = Shop_FindIndexByDbId(shopId);
    if (idx == -1)
    {
        Hud_Notify(playerid, "error", "Admin Toko", "Toko dengan ID tersebut tidak ditemukan.", 3800);
        return 1;
    }

    for (new c = 0; c < gConnectedCount; c++)
    {
        new p = gConnectedPlayers[c];
        if (IsPlayerConnected(p) && gPlayer[p][pShopOpen] && gInvPlayer[p][invOpenShopIdx] == idx)
        {
            Shop_Close(p);
        }
    }

    new q[128];
    mysql_format(gDbHandle, q, sizeof(q), "DELETE FROM shops WHERE id=%d", shopId);
    mysql_tquery(gDbHandle, q);

    if (gShops[idx][shLabelId] != Text3D:INVALID_STREAMER_ID && gShops[idx][shLabelId] != Text3D:0)
    {
        DestroyDynamic3DTextLabel(gShops[idx][shLabelId]);
    }
    if (IsValidDynamicPickup(gShops[idx][shPickupId]))
    {
        DestroyDynamicPickup(gShops[idx][shPickupId]);
    }
    if (IsValidDynamicMapIcon(gShops[idx][shMapIconId]))
    {
        DestroyDynamicMapIcon(gShops[idx][shMapIconId]);
    }
    gShops[idx][shActive] = false;
    gShops[idx][shDbId] = 0;
    gShops[idx][shLabelId] = Text3D:0;
    gShops[idx][shPickupId] = STREAMER_TAG_PICKUP:INVALID_STREAMER_ID;
    gShops[idx][shMapIconId] = STREAMER_TAG_MAP_ICON:INVALID_STREAMER_ID;

    for (new j = 0; j < INV_MAX_SHOP_ITEMS; j++)
    {
        if (gShopItems[j][siActive] && gShopItems[j][siShopId] == shopId)
        {
            gShopItems[j][siActive] = false;
        }
    }

    new summary[128], msg[128];
    format(summary, sizeof(summary), "Menghapus toko #%d", shopId);
    Db_AuditLog("admin", "delshop", gPlayer[playerid][pUserId], gPlayer[playerid][pCharId], 0, 0, summary);
    format(msg, sizeof(msg), "Toko #%d berhasil dihapus.", shopId);
    Hud_Notify(playerid, "success", "Admin Toko", msg, 4000);
    return 1;
}

CMD:gotoshop(playerid, const params[])
{
    if (!Econ_HasAdminLevel(playerid, 2))
    {
        Hud_Notify(playerid, "error", "Akses Ditolak", "Perintah ini khusus Admin (level 2+) atau RCON.", 3800);
        return 1;
    }
    new shopId;
    if (sscanf(params, "i", shopId) || shopId <= 0)
    {
        Hud_Notify(playerid, "info", "Penggunaan /gotoshop", "/gotoshop [shop_id]", 4000);
        return 1;
    }
    new idx = Shop_FindIndexByDbId(shopId);
    if (idx == -1)
    {
        Hud_Notify(playerid, "error", "Admin Toko", "Toko dengan ID tersebut tidak ditemukan.", 3800);
        return 1;
    }
    SetPlayerInterior(playerid, gShops[idx][shInterior]);
    SetPlayerVirtualWorld(playerid, gShops[idx][shVirtualWorld]);
    SetPlayerPos(playerid, gShops[idx][shPosX] + 1.0, gShops[idx][shPosY], gShops[idx][shPosZ] + 0.3);

    new summary[128], msg[128];
    format(summary, sizeof(summary), "Teleport ke toko #%d (%s)", shopId, gShops[idx][shLabel]);
    Db_AuditLog("admin", "gotoshop", gPlayer[playerid][pUserId], gPlayer[playerid][pCharId], 0, 0, summary);
    format(msg, sizeof(msg), "Berpindah ke Toko #%d (%s).", shopId, gShops[idx][shLabel]);
    Hud_Notify(playerid, "success", "Admin Toko", msg, 3800);
    return 1;
}
