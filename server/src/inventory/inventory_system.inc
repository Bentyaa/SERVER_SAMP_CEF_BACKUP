#if defined _SRC_INVENTORY_SYSTEM_INC
    #endinput
#endif
#define _SRC_INVENTORY_SYSTEM_INC

enum E_ITEM_DEF
{
    bool:eItemExists,
    eItemId,
    eItemName[48],
    eItemMaxStack,
    Float:eItemHeal,
    Float:eItemArmour,
    eItemHunger,
    eItemThirst,
    eItemStressRelief
};

enum E_INV_SLOT
{
    invItemId,
    invQty
};

new gItemCatalog[MAX_ITEM_CATALOG][E_ITEM_DEF];
new gPlayerInv[MAX_PLAYERS][MAX_INVENTORY_SLOTS][E_INV_SLOT];

stock Inv_InitCatalogDefaults()
{
    // Katalog default sinkron dengan server/sql/001_init.sql & 002_m1_core_rp.sql
    for (new i = 0; i < MAX_ITEM_CATALOG; i++)
    {
        gItemCatalog[i][eItemExists] = false;
        gItemCatalog[i][eItemId] = 0;
    }

    Inv_RegisterCatalogItem(1, "Air Mineral", 10, 5.0, 0.0, 0, 35, 5);
    Inv_RegisterCatalogItem(2, "Nasi Goreng", 10, 10.0, 0.0, 40, 0, 5);
    Inv_RegisterCatalogItem(3, "Kotak P3K", 5, 50.0, 0.0, 0, 0, 0);
    Inv_RegisterCatalogItem(4, "Rompi Anti Peluru", 2, 0.0, 50.0, 0, 0, 0);
}

stock Inv_RegisterCatalogItem(id, const name[], maxStack, Float:heal, Float:armour, hunger = 0, thirst = 0, stressRelief = 0)
{
    if (id <= 0 || id >= MAX_ITEM_CATALOG)
    {
        return 0;
    }
    gItemCatalog[id][eItemExists] = true;
    gItemCatalog[id][eItemId] = id;
    format(gItemCatalog[id][eItemName], 48, "%s", name);
    gItemCatalog[id][eItemMaxStack] = maxStack;
    gItemCatalog[id][eItemHeal] = heal;
    gItemCatalog[id][eItemArmour] = armour;
    gItemCatalog[id][eItemHunger] = hunger;
    gItemCatalog[id][eItemThirst] = thirst;
    gItemCatalog[id][eItemStressRelief] = stressRelief;
    return 1;
}

stock Inv_ResetPlayer(playerid)
{
    for (new s = 0; s < MAX_INVENTORY_SLOTS; s++)
    {
        gPlayerInv[playerid][s][invItemId] = 0;
        gPlayerInv[playerid][s][invQty] = 0;
    }
}

stock Inv_LoadFromDb(playerid)
{
    Inv_ResetPlayer(playerid);
    if (!Db_IsConnected() || gPlayer[playerid][pCharId] <= 0)
    {
        return 0;
    }

    new query[160];
    mysql_format(
        gDbHandle, query, sizeof(query),
        "SELECT slot, item_id, quantity FROM character_inventory WHERE character_id=%d ORDER BY slot ASC",
        gPlayer[playerid][pCharId]
    );
    mysql_tquery(gDbHandle, query, "OnInvLoaded", "i", playerid);
    return 1;
}

forward OnInvLoaded(playerid);
public OnInvLoaded(playerid)
{
    if (!IsPlayerConnected(playerid) || !gPlayer[playerid][pLoggedIn])
    {
        return 1;
    }

    new rows = cache_num_rows();
    for (new r = 0; r < rows; r++)
    {
        new slot, itemId, qty;
        cache_get_value_name_int(r, "slot", slot);
        cache_get_value_name_int(r, "item_id", itemId);
        cache_get_value_name_int(r, "quantity", qty);

        if (slot >= 0 && slot < MAX_INVENTORY_SLOTS && itemId > 0 && itemId < MAX_ITEM_CATALOG && gItemCatalog[itemId][eItemExists] && qty > 0)
        {
            gPlayerInv[playerid][slot][invItemId] = itemId;
            gPlayerInv[playerid][slot][invQty] = qty;
        }
    }

    if (gPlayer[playerid][pInvOpen])
    {
        Inv_SyncToCef(playerid);
    }
    return 1;
}

stock Inv_SaveSlotToDb(playerid, slot)
{
    if (!Db_IsConnected() || gPlayer[playerid][pCharId] <= 0 || slot < 0 || slot >= MAX_INVENTORY_SLOTS)
    {
        return 0;
    }

    new query[224];
    if (gPlayerInv[playerid][slot][invItemId] <= 0 || gPlayerInv[playerid][slot][invQty] <= 0)
    {
        mysql_format(
            gDbHandle, query, sizeof(query),
            "DELETE FROM character_inventory WHERE character_id=%d AND slot=%d",
            gPlayer[playerid][pCharId], slot
        );
    }
    else
    {
        mysql_format(
            gDbHandle, query, sizeof(query),
            "INSERT INTO character_inventory (character_id, slot, item_id, quantity) VALUES (%d, %d, %d, %d) ON DUPLICATE KEY UPDATE item_id=VALUES(item_id), quantity=VALUES(quantity)",
            gPlayer[playerid][pCharId], slot, gPlayerInv[playerid][slot][invItemId], gPlayerInv[playerid][slot][invQty]
        );
    }
    mysql_tquery(gDbHandle, query);
    return 1;
}

stock bool:Inv_AddItem(playerid, itemId, qty)
{
    if (itemId <= 0 || itemId >= MAX_ITEM_CATALOG || !gItemCatalog[itemId][eItemExists] || qty <= 0)
    {
        return false;
    }

    new maxStack = gItemCatalog[itemId][eItemMaxStack];

    // 1. Coba gabung ke slot existing
    for (new s = 0; s < MAX_INVENTORY_SLOTS; s++)
    {
        if (gPlayerInv[playerid][s][invItemId] == itemId && gPlayerInv[playerid][s][invQty] + qty <= maxStack)
        {
            gPlayerInv[playerid][s][invQty] += qty;
            Inv_SaveSlotToDb(playerid, s);
            if (gPlayer[playerid][pInvOpen]) Inv_SyncToCef(playerid);
            return true;
        }
    }

    // 2. Cari slot kosong
    for (new s = 0; s < MAX_INVENTORY_SLOTS; s++)
    {
        if (gPlayerInv[playerid][s][invItemId] == 0)
        {
            gPlayerInv[playerid][s][invItemId] = itemId;
            gPlayerInv[playerid][s][invQty] = qty > maxStack ? maxStack : qty;
            Inv_SaveSlotToDb(playerid, s);
            if (gPlayer[playerid][pInvOpen]) Inv_SyncToCef(playerid);
            return true;
        }
    }

    return false;
}

stock Inv_SyncToCef(playerid)
{
    if (!gPlayer[playerid][pInvOpen])
    {
        return 0;
    }

    new payload[1024];
    new entry[96];
    payload[0] = '\0';

    for (new s = 0; s < MAX_INVENTORY_SLOTS; s++)
    {
        new itemId = gPlayerInv[playerid][s][invItemId];
        new qty = gPlayerInv[playerid][s][invQty];
        if (itemId > 0 && itemId < MAX_ITEM_CATALOG && gItemCatalog[itemId][eItemExists] && qty > 0)
        {
            format(entry, sizeof(entry), "%s%d:%d:%s:%d",
                payload[0] == '\0' ? "" : "|",
                s, itemId, gItemCatalog[itemId][eItemName], qty
            );
            strcat(payload, entry, sizeof(payload));
        }
    }

    CEF_EmitEvent(playerid, BROWSER_ID_INVENTORY, "inv:sync", CEF_STR(payload));
    return 1;
}

forward OnCefInvUiReady(playerid, browserid);
public OnCefInvUiReady(playerid, browserid)
{
    if (browserid != BROWSER_ID_INVENTORY)
    {
        return 1;
    }
    Inv_SyncToCef(playerid);
    return 1;
}

forward OnCefInvUse(playerid, browserid, slot);
public OnCefInvUse(playerid, browserid, slot)
{
    if (browserid != BROWSER_ID_INVENTORY || !gPlayer[playerid][pLoggedIn] || !gPlayer[playerid][pInvOpen])
    {
        return 1;
    }

    // Validasi penuh di sisi server Pawn
    if (slot < 0 || slot >= MAX_INVENTORY_SLOTS)
    {
        CEF_EmitEvent(playerid, BROWSER_ID_INVENTORY, "inv:feedback", CEF_STR("Slot tidak valid."));
        return 1;
    }

    new itemId = gPlayerInv[playerid][slot][invItemId];
    new qty = gPlayerInv[playerid][slot][invQty];
    if (itemId <= 0 || itemId >= MAX_ITEM_CATALOG || !gItemCatalog[itemId][eItemExists] || qty <= 0)
    {
        CEF_EmitEvent(playerid, BROWSER_ID_INVENTORY, "inv:feedback", CEF_STR("Slot kosong atau item tidak valid."));
        return 1;
    }

    if (gItemCatalog[itemId][eItemHeal] > 0.0)
    {
        new Float:hp;
        GetPlayerHealth(playerid, hp);
        hp += gItemCatalog[itemId][eItemHeal];
        if (hp > 100.0) hp = 100.0;
        SetPlayerHealth(playerid, hp);
    }

    if (gItemCatalog[itemId][eItemArmour] > 0.0)
    {
        new Float:ap;
        GetPlayerArmour(playerid, ap);
        ap += gItemCatalog[itemId][eItemArmour];
        if (ap > 100.0) ap = 100.0;
        SetPlayerArmour(playerid, ap);
    }

    if (gItemCatalog[itemId][eItemHunger] > 0 || gItemCatalog[itemId][eItemThirst] > 0 || gItemCatalog[itemId][eItemStressRelief] > 0)
    {
        Needs_Adjust(playerid,
            gItemCatalog[itemId][eItemHunger],
            gItemCatalog[itemId][eItemThirst],
            -gItemCatalog[itemId][eItemStressRelief]);
    }

    gPlayerInv[playerid][slot][invQty]--;
    if (gPlayerInv[playerid][slot][invQty] <= 0)
    {
        gPlayerInv[playerid][slot][invItemId] = 0;
        gPlayerInv[playerid][slot][invQty] = 0;
    }

    Inv_SaveSlotToDb(playerid, slot);
    Inv_SyncToCef(playerid);
    Hud_SyncPlayer(playerid, false);

    new msg[96];
    format(msg, sizeof(msg), "Anda menggunakan %s.", gItemCatalog[itemId][eItemName]);
    CEF_EmitEvent(playerid, BROWSER_ID_INVENTORY, "inv:feedback", CEF_STR(msg));
    return 1;
}

forward OnCefInvDrop(playerid, browserid, slot, amount);
public OnCefInvDrop(playerid, browserid, slot, amount)
{
    if (browserid != BROWSER_ID_INVENTORY || !gPlayer[playerid][pLoggedIn] || !gPlayer[playerid][pInvOpen])
    {
        return 1;
    }

    if (slot < 0 || slot >= MAX_INVENTORY_SLOTS || amount <= 0)
    {
        CEF_EmitEvent(playerid, BROWSER_ID_INVENTORY, "inv:feedback", CEF_STR("Permintaan buang item tidak valid."));
        return 1;
    }

    new itemId = gPlayerInv[playerid][slot][invItemId];
    new qty = gPlayerInv[playerid][slot][invQty];
    if (itemId <= 0 || qty < amount)
    {
        CEF_EmitEvent(playerid, BROWSER_ID_INVENTORY, "inv:feedback", CEF_STR("Jumlah item tidak mencukupi."));
        return 1;
    }

    gPlayerInv[playerid][slot][invQty] -= amount;
    if (gPlayerInv[playerid][slot][invQty] <= 0)
    {
        gPlayerInv[playerid][slot][invItemId] = 0;
        gPlayerInv[playerid][slot][invQty] = 0;
    }

    Inv_SaveSlotToDb(playerid, slot);
    Inv_SyncToCef(playerid);

    new msg[96];
    format(msg, sizeof(msg), "Membuang %dx %s.", amount, gItemCatalog[itemId][eItemName]);
    CEF_EmitEvent(playerid, BROWSER_ID_INVENTORY, "inv:feedback", CEF_STR(msg));
    return 1;
}

forward OnCefInvClose(playerid, browserid);
public OnCefInvClose(playerid, browserid)
{
    if (browserid != BROWSER_ID_INVENTORY)
    {
        return 1;
    }
    CefBridge_CloseInventory(playerid);
    return 1;
}

CMD:tas(playerid, const params[])
{
    #pragma unused params
    if (!gPlayer[playerid][pLoggedIn])
    {
        SendClientMessage(playerid, COLOR_ERROR, "Anda harus masuk terlebih dahulu.");
        return 1;
    }
    if (!gPlayer[playerid][pCefReady])
    {
        SendClientMessage(playerid, COLOR_ERROR, "CEF belum siap.");
        return 1;
    }
    if (gPlayer[playerid][pInvOpen])
    {
        CefBridge_CloseInventory(playerid);
    }
    else
    {
        CefBridge_OpenInventory(playerid);
    }
    return 1;
}
alias:tas("inv", "inventory")

CMD:beriitem(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn])
    {
        SendClientMessage(playerid, COLOR_ERROR, "Anda harus masuk terlebih dahulu.");
        return 1;
    }
    if (gPlayer[playerid][pAdminLevel] < 2 && !IsPlayerAdmin(playerid))
    {
        SendClientMessage(playerid, COLOR_ERROR, "Perintah ini khusus Admin (level 2+) atau RCON.");
        return 1;
    }
    new itemId, qty;
    if (sscanf(params, "ii", itemId, qty))
    {
        SendClientMessage(playerid, COLOR_INFO, "Penggunaan: /beriitem [item_id 1-4] [jumlah]");
        return 1;
    }
    if (qty <= 0 || qty > 10)
    {
        SendClientMessage(playerid, COLOR_ERROR, "Jumlah harus antara 1 hingga 10.");
        return 1;
    }
    if (Inv_AddItem(playerid, itemId, qty))
    {
        new msg[96];
        format(msg, sizeof(msg), "[TAS] Menerima %dx %s.", qty, gItemCatalog[itemId][eItemName]);
        SendClientMessage(playerid, COLOR_SUCCESS, msg);
    }
    else
    {
        SendClientMessage(playerid, COLOR_ERROR, "Gagal menambahkan item (ID tidak valid atau tas penuh).");
    }
    return 1;
}
