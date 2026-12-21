#if defined _SRC_INVENTORY_CORE_INC
    #endinput
#endif
#define _SRC_INVENTORY_CORE_INC

// Cache slot tas per-pemain, perhitungan bobot akumulatif, pemilihan slot kandidat,
// pemuatan otoritatif dari MariaDB, serta sinkronisasi CEF (`inv:sync`, `inv:feedback`).

enum E_INV_SLOT
{
    invItemId,
    invQty
};

new gPlayerInv[MAX_PLAYERS][INV_MAX_SLOTS][E_INV_SLOT];

stock Inv_ResetPlayer(playerid)
{
    for (new s = 0; s < INV_MAX_SLOTS; s++)
    {
        gPlayerInv[playerid][s][invItemId] = 0;
        gPlayerInv[playerid][s][invQty] = 0;
    }
    Inv_ResetTxPlayerState(playerid);
}

stock Inv_CalcPlayerWeight(playerid)
{
    new total = 0;
    for (new s = 0; s < INV_MAX_SLOTS; s++)
    {
        new itemId = gPlayerInv[playerid][s][invItemId];
        new qty = gPlayerInv[playerid][s][invQty];
        if (itemId > 0 && itemId < INV_MAX_CATALOG && gItemCatalog[itemId][eItemExists] && qty > 0)
        {
            total += qty * gItemCatalog[itemId][eItemWeightGram];
        }
    }
    return total;
}

// Memilih slot tujuan kandidat dari cache: prioritaskan tumpukan item sama yang muat, lalu slot kosong pertama.
// Catatan: SQL transaksi tetap memverifikasi ulang kondisi aktual slot terkunci!
stock Inv_PickBestSlotForItem(playerid, itemId, qty)
{
    if (itemId <= 0 || itemId >= INV_MAX_CATALOG || !gItemCatalog[itemId][eItemExists] || qty <= 0)
    {
        return -1;
    }
    new maxStack = gItemCatalog[itemId][eItemMaxStack];
    if (maxStack > INV_MAX_SLOT_QTY) maxStack = INV_MAX_SLOT_QTY;
    if (qty > maxStack)
    {
        return -1;
    }

    // 1. Cek slot yang sudah berisi item sama dan cukup ruang stack
    for (new s = 0; s < INV_MAX_SLOTS; s++)
    {
        if (gPlayerInv[playerid][s][invItemId] == itemId && (gPlayerInv[playerid][s][invQty] + qty) <= maxStack)
        {
            return s;
        }
    }

    // 2. Cari slot kosong pertama
    for (new s = 0; s < INV_MAX_SLOTS; s++)
    {
        if (gPlayerInv[playerid][s][invItemId] <= 0 || gPlayerInv[playerid][s][invQty] <= 0)
        {
            return s;
        }
    }
    return -1;
}

stock Inv_CountItem(playerid, itemId)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS || itemId <= 0 || itemId >= INV_MAX_CATALOG)
    {
        return 0;
    }
    new total = 0;
    for (new s = 0; s < INV_MAX_SLOTS; s++)
    {
        if (gPlayerInv[playerid][s][invItemId] == itemId && gPlayerInv[playerid][s][invQty] > 0)
        {
            total += gPlayerInv[playerid][s][invQty];
        }
    }
    return total;
}

stock Inv_FindSlotWithItem(playerid, itemId, minQty = 1)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS || itemId <= 0 || itemId >= INV_MAX_CATALOG || minQty < 1)
    {
        return -1;
    }
    new bestSlot = -1;
    new bestQty = 0;
    for (new s = 0; s < INV_MAX_SLOTS; s++)
    {
        if (gPlayerInv[playerid][s][invItemId] == itemId && gPlayerInv[playerid][s][invQty] >= minQty)
        {
            if (gPlayerInv[playerid][s][invQty] > bestQty)
            {
                bestQty = gPlayerInv[playerid][s][invQty];
                bestSlot = s;
            }
        }
    }
    return bestSlot;
}

public Inv_SendFeedback(playerid, bool:ok, const message[])
{
    if (!IsPlayerConnected(playerid))
    {
        return 0;
    }
    if (Inv_HasPanel(playerid))
    {
        CEF_EmitEvent(playerid, Inv_Browser(playerid), "inv:feedback", CEF_BOOL(ok), CEF_STR(message));
    }
    else
    {
        Hud_Notify(playerid, ok ? "success" : "error", "Tas & Item", message, 3800);
    }
    return 1;
}

stock Inv_SyncToCef(playerid)
{
    if (!IsPlayerConnected(playerid) || !Inv_HasPanel(playerid))
    {
        return 0;
    }

    static payload[4096];
    new entry[96];
    payload[0] = '\0';

    for (new s = 0; s < INV_MAX_SLOTS; s++)
    {
        new itemId = gPlayerInv[playerid][s][invItemId];
        new qty = gPlayerInv[playerid][s][invQty];
        if (itemId > 0 && itemId < INV_MAX_CATALOG && gItemCatalog[itemId][eItemExists] && qty > 0)
        {
            format(entry, sizeof(entry), "%s%d:%d:%s:%d",
                payload[0] == '\0' ? "" : "|",
                s, itemId, gItemCatalog[itemId][eItemName], qty
            );
            if (strlen(payload) + strlen(entry) + 4 >= sizeof(payload))
            {
                break;
            }
            strcat(payload, entry, sizeof(payload));
        }
    }

    new curWeight = Inv_CalcPlayerWeight(playerid);
    CEF_EmitEvent(
        playerid,
        Inv_Browser(playerid),
        "inv:sync",
        CEF_STR(payload),
        CEF_INT(curWeight),
        CEF_INT(INV_MAX_WEIGHT_GRAM)
    );
    CEF_EmitEvent(playerid, Inv_Browser(playerid), "inv:cash", CEF_INT(gPlayer[playerid][pCash]));
    return 1;
}

public Inv_LoadFromDb(playerid)
{
    if (!IsPlayerConnected(playerid) || !Db_IsConnected() || gPlayer[playerid][pCharId] <= 0)
    {
        return 0;
    }

    new query[256];
    mysql_format(
        gDbHandle, query, sizeof(query),
        "SELECT c.cash,COALESCE(i.slot,-1) slot,COALESCE(i.item_id,0) item_id,COALESCE(i.quantity,0) quantity FROM characters c LEFT JOIN character_inventory i ON i.character_id=c.id WHERE c.id=%d ORDER BY i.slot ASC",
        gPlayer[playerid][pCharId]
    );
    mysql_tquery(gDbHandle, query, "OnInvLoaded", "ii", playerid, gInvPlayer[playerid][invSessionSeq]);
    return 1;
}

forward OnInvLoaded(playerid, seq);
public OnInvLoaded(playerid, seq)
{
    if (!IsPlayerConnected(playerid) || !gPlayer[playerid][pLoggedIn] || gInvPlayer[playerid][invSessionSeq] != seq)
    {
        return 1;
    }

    if (!cache_num_rows()) return 1;
    // Aggregate by item, so rearranging or splitting a stack produces no toast.
    new changes[INV_MAX_CATALOG];
    for (new s = 0; s < INV_MAX_SLOTS; s++)
    {
        changes[gPlayerInv[playerid][s][invItemId]] -= gPlayerInv[playerid][s][invQty];
        gPlayerInv[playerid][s][invItemId] = 0;
        gPlayerInv[playerid][s][invQty] = 0;
    }

    new rows = cache_num_rows();
    for (new r = 0; r < rows; r++)
    {
        new slot = -1, itemId = 0, qty = 0;
        cache_get_value_name_int(r, "slot", slot);
        cache_get_value_name_int(r, "item_id", itemId);
        cache_get_value_name_int(r, "quantity", qty);

        if (slot >= 0 && slot < INV_MAX_SLOTS && itemId > 0 && itemId < INV_MAX_CATALOG && gItemCatalog[itemId][eItemExists] && qty > 0)
        {
            gPlayerInv[playerid][slot][invItemId] = itemId;
            gPlayerInv[playerid][slot][invQty] = qty;
            changes[itemId] += qty;
        }
    }

    // Item transfers commit on the economy handle before this snapshot.
    new wallet;
    cache_get_value_name_int(0, "cash", wallet);
    if (wallet != gPlayer[playerid][pCash])
    {
        gPlayer[playerid][pCash] = wallet;
        Player_ApplyMoney(playerid);
        Hud_SyncPlayer(playerid, false);
    }
    if (Inv_HasPanel(playerid))
    {
        Inv_SyncToCef(playerid);
    }
    else if (gInvPlayer[playerid][invHasSnapshot] && gPlayer[playerid][pCefReady])
    {
        new sent = 0;
        for (new id = 1; id < INV_MAX_CATALOG && sent < 4; id++)
        {
            if (!changes[id] || !gItemCatalog[id][eItemExists]) continue;
            CEF_EmitEvent(playerid, BROWSER_ID_HUD, "hud:item_delta", CEF_STR(gItemCatalog[id][eItemName]),
                CEF_STR(gItemCatalog[id][eItemIconFile]), CEF_STR(gItemCatalog[id][eItemCode]), CEF_INT(changes[id]));
            sent++;
        }
    }
    gInvPlayer[playerid][invHasSnapshot] = true;
    if (gPlayer[playerid][pShopOpen])
    {
        Shop_SendState(playerid);
    }
    if (gPlayer[playerid][pJobUiOpen])
    {
        CallLocalFunction("Job_SendUiState", "i", playerid);
    }
    CallLocalFunction("Inv_SyncIdentityCards", "i", playerid);
    CallLocalFunction("Inv_SyncHotbarToHud", "i", playerid);
    return 1;
}

// Hanya untuk mode dev offline (!Db_IsConnected() && dev_offline_auth=1): tidak pernah menulis DB!
stock bool:Inv_AddOfflineMockItem(playerid, itemId, qty)
{
    if (Db_IsConnected())
    {
        return false;
    }
    new slot = Inv_PickBestSlotForItem(playerid, itemId, qty);
    if (slot == -1)
    {
        return false;
    }
    if (gPlayerInv[playerid][slot][invItemId] == itemId)
    {
        gPlayerInv[playerid][slot][invQty] += qty;
    }
    else
    {
        gPlayerInv[playerid][slot][invItemId] = itemId;
        gPlayerInv[playerid][slot][invQty] = qty;
    }
    return true;
}
