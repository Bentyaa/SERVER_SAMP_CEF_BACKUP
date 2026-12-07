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
    if (gPlayer[playerid][pInvOpen])
    {
        CEF_EmitEvent(playerid, BROWSER_ID_INVENTORY, "inv:feedback", CEF_BOOL(ok), CEF_STR(message));
    }
    else
    {
        Hud_Notify(playerid, ok ? "success" : "error", "Tas & Item", message, 3800);
    }
    return 1;
}

stock Inv_SyncToCef(playerid)
{
    if (!IsPlayerConnected(playerid) || !gPlayer[playerid][pInvOpen])
    {
        return 0;
    }

    static payload[2048];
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
        BROWSER_ID_INVENTORY,
        "inv:sync",
        CEF_STR(payload),
        CEF_INT(curWeight),
        CEF_INT(INV_MAX_WEIGHT_GRAM)
    );
    CEF_EmitEvent(playerid, BROWSER_ID_INVENTORY, "inv:cash", CEF_INT(gPlayer[playerid][pCash]));
    return 1;
}

public Inv_LoadFromDb(playerid)
{
    if (!IsPlayerConnected(playerid) || !Db_IsConnected() || gPlayer[playerid][pCharId] <= 0)
    {
        return 0;
    }

    new query[160];
    mysql_format(
        gDbHandle, query, sizeof(query),
        "SELECT slot, item_id, quantity FROM character_inventory WHERE character_id=%d ORDER BY slot ASC",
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

    for (new s = 0; s < INV_MAX_SLOTS; s++)
    {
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
        }
    }

    if (gPlayer[playerid][pInvOpen])
    {
        Inv_SyncToCef(playerid);
    }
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
