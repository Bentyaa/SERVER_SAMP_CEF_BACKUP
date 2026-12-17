#if defined _SRC_INVENTORY_STORAGE_SYSTEM_INC
    #endinput
#endif
#define _SRC_INVENTORY_STORAGE_SYSTEM_INC

// Sistem Penyimpanan Terpadu (`storages` & `storage_items`):
//   - shared_locker is a location. Each lease has a separate rental storage.
//   - Urutan kunci InnoDB TETAP di Deposit maupun Withdraw:
//       storages -> characters -> character_inventory -> storage_items (bebas deadlock).
//   - 0 %s, 0 ON DUPLICATE KEY UPDATE, buffer query static, multi-viewer broadcast.

#define STORAGE_LOCKER_OBJECT_MODEL 19918

enum E_STORAGE_POINT
{
    bool:stActive,
    stDbId,
    stOwnerId,
    stLabel[49],
    stMaxSlots,
    stMaxWeightGram,
    Float:stPosX,
    Float:stPosY,
    Float:stPosZ,
    Float:stRotZ,
    stInterior,
    stVirtualWorld,
    STREAMER_TAG_OBJECT:stObjId,
    Text3D:stLabelId
};

new gStorages[INV_MAX_STORAGES][E_STORAGE_POINT];
new gPlayerStorageCache[MAX_PLAYERS][INV_STORAGE_MAX_SLOTS][E_INV_SLOT];
new gPlayerStorageLabel[MAX_PLAYERS][49];
new gPlayerStorageMaxSlots[MAX_PLAYERS];
new gPlayerStorageMaxWeight[MAX_PLAYERS];

stock Storage_ClearPlayerCache(playerid)
{
    for (new s = 0; s < INV_STORAGE_MAX_SLOTS; s++)
    {
        gPlayerStorageCache[playerid][s][invItemId] = 0;
        gPlayerStorageCache[playerid][s][invQty] = 0;
    }
    gPlayerStorageLabel[playerid][0] = '\0';
    gPlayerStorageMaxSlots[playerid] = 20;
    gPlayerStorageMaxWeight[playerid] = 50000;
}

stock Storage_DestroyAll()
{
    for (new i = 0; i < INV_MAX_STORAGES; i++)
    {
        if (gStorages[i][stActive] && IsValidDynamicObject(gStorages[i][stObjId]))
        {
            DestroyDynamicObject(gStorages[i][stObjId]);
        }
        if (gStorages[i][stActive] && gStorages[i][stLabelId] != Text3D:INVALID_STREAMER_ID && gStorages[i][stLabelId] != Text3D:0)
        {
            DestroyDynamic3DTextLabel(gStorages[i][stLabelId]);
        }
        gStorages[i][stActive] = false;
        gStorages[i][stDbId] = 0;
        gStorages[i][stRotZ] = 0.0;
        gStorages[i][stObjId] = STREAMER_TAG_OBJECT:INVALID_STREAMER_ID;
        gStorages[i][stLabelId] = Text3D:0;
    }
}

stock Storage_FindFreeIndex()
{
    for (new i = 0; i < INV_MAX_STORAGES; i++)
    {
        if (!gStorages[i][stActive])
        {
            return i;
        }
    }
    return -1;
}

stock Storage_FindIndexByDbId(storageId)
{
    if (storageId <= 0)
    {
        return -1;
    }
    for (new i = 0; i < INV_MAX_STORAGES; i++)
    {
        if (gStorages[i][stActive] && gStorages[i][stDbId] == storageId)
        {
            return i;
        }
    }
    return -1;
}

stock Storage_FindNearestIndex(playerid, Float:maxRange = INV_INTERACT_RANGE)
{
    new Float:px, Float:py, Float:pz;
    GetPlayerPos(playerid, px, py, pz);
    new pint = GetPlayerInterior(playerid);
    new pvw = GetPlayerVirtualWorld(playerid);

    new bestIdx = -1;
    new Float:bestDist = maxRange + 0.01;
    for (new i = 0; i < INV_MAX_STORAGES; i++)
    {
        if (!gStorages[i][stActive])
        {
            continue;
        }
        if (gStorages[i][stInterior] != pint || gStorages[i][stVirtualWorld] != pvw)
        {
            continue;
        }
        new Float:dx = px - gStorages[i][stPosX];
        new Float:dy = py - gStorages[i][stPosY];
        new Float:dz = pz - gStorages[i][stPosZ];
        new Float:dist = floatsqroot(dx * dx + dy * dy + dz * dz);
        if (dist < bestDist)
        {
            bestDist = dist;
            bestIdx = i;
        }
    }
    return bestIdx;
}

stock Storage_SpawnPoint(dbId, ownerId, const label[], maxSlots, maxWeight, Float:x, Float:y, Float:z, interior, vw, Float:rotZ = 0.0)
{
    new idx = Storage_FindIndexByDbId(dbId);
    if (idx == -1)
    {
        idx = Storage_FindFreeIndex();
    }
    if (idx == -1)
    {
        return 0;
    }
    if (gStorages[idx][stActive] && IsValidDynamicObject(gStorages[idx][stObjId]))
    {
        DestroyDynamicObject(gStorages[idx][stObjId]);
    }
    if (gStorages[idx][stActive] && gStorages[idx][stLabelId] != Text3D:INVALID_STREAMER_ID && gStorages[idx][stLabelId] != Text3D:0)
    {
        DestroyDynamic3DTextLabel(gStorages[idx][stLabelId]);
    }

    new displayId = (dbId > 0) ? dbId : (idx + 1);
    gStorages[idx][stActive] = true;
    gStorages[idx][stDbId] = displayId;
    gStorages[idx][stOwnerId] = ownerId;
    Inv_SanitizeText(label, gStorages[idx][stLabel], 49);
    gStorages[idx][stMaxSlots] = (maxSlots > INV_STORAGE_MAX_SLOTS) ? INV_STORAGE_MAX_SLOTS : (maxSlots < 1 ? 20 : maxSlots);
    gStorages[idx][stMaxWeightGram] = (maxWeight < 1000) ? 50000 : maxWeight;
    gStorages[idx][stPosX] = x;
    gStorages[idx][stPosY] = y;
    gStorages[idx][stPosZ] = z;
    gStorages[idx][stRotZ] = rotZ;
    gStorages[idx][stInterior] = interior;
    gStorages[idx][stVirtualWorld] = vw;

    // Objek fisik lemari loker logam (model 19918) menapak rapi di lantai (z - 0.98)
    gStorages[idx][stObjId] = CreateDynamicObject(
        STORAGE_LOCKER_OBJECT_MODEL,
        x, y, z - 0.98,
        0.0, 0.0, rotZ,
        vw, interior, -1, 60.0, 60.0
    );

    new text[144];
    format(text, sizeof(text), "{E7C48B}[LOKER #%d]\n{FFFFFF}%s", displayId, gStorages[idx][stLabel]);
    gStorages[idx][stLabelId] = CreateDynamic3DTextLabel(text, 0xE7C48BFF, x, y, z + 0.58, 10.0, INVALID_PLAYER_ID, INVALID_VEHICLE_ID, 1, vw, interior);
    return 1;
}

forward Storage_InitFromDb();
public Storage_InitFromDb()
{
    Storage_DestroyAll();
    if (!Db_IsConnected())
    {
        return 0;
    }
    new q[256];
    mysql_format(
        gDbHandle, q, sizeof(q),
        "SELECT id, owner_id, label, max_slots, max_weight_gram, pos_x, pos_y, pos_z, interior, virtual_world FROM storages WHERE owner_type='shared_locker' AND pos_x IS NOT NULL ORDER BY id ASC LIMIT %d",
        INV_MAX_STORAGES
    );
    mysql_tquery(gDbHandle, q, "OnStoragesLoaded", "");
    return 1;
}

forward OnStoragesLoaded();
public OnStoragesLoaded()
{
    new rows = cache_num_rows();
    new count = 0;
    new label[49];
    for (new r = 0; r < rows; r++)
    {
        new dbId = 0, ownerId = 0, maxSlots = 20, maxWeight = 50000, interior = 0, vw = 0;
        new Float:x = 0.0, Float:y = 0.0, Float:z = 0.0;
        cache_get_value_name_int(r, "id", dbId);
        cache_get_value_name_int(r, "owner_id", ownerId);
        cache_get_value_name(r, "label", label, sizeof(label));
        cache_get_value_name_int(r, "max_slots", maxSlots);
        cache_get_value_name_int(r, "max_weight_gram", maxWeight);
        cache_get_value_name_float(r, "pos_x", x);
        cache_get_value_name_float(r, "pos_y", y);
        cache_get_value_name_float(r, "pos_z", z);
        cache_get_value_name_int(r, "interior", interior);
        cache_get_value_name_int(r, "virtual_world", vw);

        new Float:rotZ = 0.0;
        if (Storage_SpawnPoint(dbId, ownerId, label, maxSlots, maxWeight, x, y, z, interior, vw, rotZ))
        {
            count++;
        }
    }
    printf("[INV][STORAGE] Dimuat %d titik loker stasioner dari MariaDB.", count);
    return 1;
}

forward Veh_CanUseGlovebox(playerid, vehDbId, vid);
forward Veh_OnTrunkClosed(vehicleid);

stock bool:Storage_IsPlayerWithinOpenAnchor(playerid)
{
    new vehId = gInvPlayer[playerid][invOpenStorageVehId];
    if (gInvPlayer[playerid][invGloveboxDbId]) return Veh_CanUseGlovebox(playerid, gInvPlayer[playerid][invGloveboxDbId], vehId) != 0;
    if (vehId > 0 && vehId < MAX_VEHICLES)
    {
        if (!IsValidVehicle(vehId) || GetVehicleVirtualWorld(vehId) != GetPlayerVirtualWorld(playerid))
        {
            return false;
        }
        new Float:vx, Float:vy, Float:vz;
        GetVehiclePos(vehId, vx, vy, vz);
        return IsPlayerInRangeOfPoint(playerid, 4.5, vx, vy, vz);
    }

    new facId = gInvPlayer[playerid][invOpenStorageFactionId];
    if (facId > 0)
    {
        return (CallLocalFunction("Faction_IsNearOwnBrankas", "ii", playerid, facId) != 0);
    }

    new famId = gInvPlayer[playerid][invOpenStorageFamilyId];
    if (famId > 0)
    {
        return (CallLocalFunction("Family_IsNearOwnBrankas", "ii", playerid, famId) != 0);
    }

    new propType = gInvPlayer[playerid][invOpenStoragePropType];
    new propDbId = gInvPlayer[playerid][invOpenStoragePropDbId];
    if (propType > 0 && propDbId > 0)
    {
        return (CallLocalFunction("Prop_IsNearOpenVault", "iii", playerid, propType, propDbId) != 0);
    }

    new anchorIdx = gInvPlayer[playerid][invOpenStorageAnchorIdx];
    if (anchorIdx < 0 || anchorIdx >= INV_MAX_STORAGES || !gStorages[anchorIdx][stActive])
    {
        return false;
    }
    if (GetPlayerInterior(playerid) != gStorages[anchorIdx][stInterior] || GetPlayerVirtualWorld(playerid) != gStorages[anchorIdx][stVirtualWorld])
    {
        return false;
    }
    return IsPlayerInRangeOfPoint(playerid, INV_INTERACT_RANGE, gStorages[anchorIdx][stPosX], gStorages[anchorIdx][stPosY], gStorages[anchorIdx][stPosZ]);
}

public Storage_CloseForPlayer(playerid)
{
    new prevVehId = gInvPlayer[playerid][invGloveboxDbId] ? 0 : gInvPlayer[playerid][invOpenStorageVehId];
    gInvPlayer[playerid][invGloveboxDbId] = 0;
    gInvPlayer[playerid][invOpenStorageId] = 0;
    gInvPlayer[playerid][invLockerId] = 0;
    gInvPlayer[playerid][invLockerUntil] = 0;
    gInvPlayer[playerid][invLockerOffer] = false;
    gInvPlayer[playerid][invOpenStorageAnchorIdx] = -1;
    gInvPlayer[playerid][invOpenStorageVehId] = 0;
    gInvPlayer[playerid][invOpenStorageFactionId] = 0;
    gInvPlayer[playerid][invOpenStorageFamilyId] = 0;
    gInvPlayer[playerid][invOpenStoragePropType] = 0;
    gInvPlayer[playerid][invOpenStoragePropDbId] = 0;
    Storage_ClearPlayerCache(playerid);
    if (prevVehId > 0)
    {
        Veh_OnTrunkClosed(prevVehId);
    }
    return 1;
}

stock Storage_PickBestSlotInCache(playerid, itemId, qty)
{
    if (itemId <= 0 || itemId >= INV_MAX_CATALOG || !gItemCatalog[itemId][eItemExists] || qty <= 0)
    {
        return -1;
    }
    new maxSlots = gPlayerStorageMaxSlots[playerid];
    if (maxSlots < 1 || maxSlots > INV_STORAGE_MAX_SLOTS) maxSlots = 20;
    new maxStack = gItemCatalog[itemId][eItemMaxStack];
    if (maxStack > INV_MAX_SLOT_QTY) maxStack = INV_MAX_SLOT_QTY;
    if (qty > maxStack)
    {
        return -1;
    }

    for (new s = 0; s < maxSlots; s++)
    {
        if (gPlayerStorageCache[playerid][s][invItemId] == itemId && (gPlayerStorageCache[playerid][s][invQty] + qty) <= maxStack)
        {
            return s;
        }
    }
    for (new s = 0; s < maxSlots; s++)
    {
        if (gPlayerStorageCache[playerid][s][invItemId] <= 0 || gPlayerStorageCache[playerid][s][invQty] <= 0)
        {
            return s;
        }
    }
    return -1;
}

public Storage_BroadcastRefresh(storageId)
{
    if (storageId <= 0 || !Db_IsConnected())
    {
        return 0;
    }
    new q[384];
    mysql_format(
        gDbHandle, q, sizeof(q),
        "SELECT si.slot,si.item_id,si.quantity FROM storage_items si JOIN storages s ON s.id=si.storage_id " \
        "WHERE si.storage_id=%d AND (s.owner_type<>'rental' OR EXISTS (SELECT 1 FROM locker_rentals r WHERE r.id=s.owner_id AND r.expires_at>NOW())) ORDER BY si.slot ASC",
        storageId
    );
    mysql_tquery(gDbHandle, q, "OnStorageItemsFetched", "i", storageId);
    return 1;
}

forward OnStorageItemsFetched(storageId);
public OnStorageItemsFetched(storageId)
{
    new rows = cache_num_rows();
    static slotsPayload[4096];
    new entry[96];
    slotsPayload[0] = '\0';

    new tmpItem[INV_STORAGE_MAX_SLOTS];
    new tmpQty[INV_STORAGE_MAX_SLOTS];
    new curWeight = 0;

    for (new r = 0; r < rows; r++)
    {
        new slot = -1, itemId = 0, qty = 0;
        cache_get_value_name_int(r, "slot", slot);
        cache_get_value_name_int(r, "item_id", itemId);
        cache_get_value_name_int(r, "quantity", qty);

        if (slot >= 0 && slot < INV_STORAGE_MAX_SLOTS && itemId > 0 && itemId < INV_MAX_CATALOG && gItemCatalog[itemId][eItemExists] && qty > 0)
        {
            tmpItem[slot] = itemId;
            tmpQty[slot] = qty;
            curWeight += qty * gItemCatalog[itemId][eItemWeightGram];
            format(entry, sizeof(entry), "%s%d:%d:%s:%d",
                slotsPayload[0] == '\0' ? "" : "|",
                slot, itemId, gItemCatalog[itemId][eItemName], qty
            );
            if (strlen(slotsPayload) + strlen(entry) + 4 < sizeof(slotsPayload))
            {
                strcat(slotsPayload, entry, sizeof(slotsPayload));
            }
        }
    }

    // Broadcast ke seluruh pemain online yang sedang membuka storageId ini
    for (new idx = 0; idx < gConnectedCount; idx++)
    {
        new i = gConnectedPlayers[idx];
        if (!IsPlayerConnected(i) || !gPlayer[i][pLoggedIn] || !gPlayer[i][pInvOpen])
        {
            continue;
        }
        if (gInvPlayer[i][invOpenStorageId] != storageId || (gInvPlayer[i][invLockerId] && gettime() >= gInvPlayer[i][invLockerUntil]))
        {
            continue;
        }
        for (new s = 0; s < INV_STORAGE_MAX_SLOTS; s++)
        {
            gPlayerStorageCache[i][s][invItemId] = tmpItem[s];
            gPlayerStorageCache[i][s][invQty] = tmpQty[s];
        }
        CEF_EmitEvent(
            i,
            BROWSER_ID_INVENTORY,
            "inv:storage_sync",
            CEF_INT(storageId),
            CEF_STR(gPlayerStorageLabel[i]),
            CEF_INT(gPlayerStorageMaxSlots[i]),
            CEF_INT(curWeight),
            CEF_INT(gPlayerStorageMaxWeight[i]),
            CEF_STR(slotsPayload)
        );
    }
    return 1;
}

// =========================================================================
// Deposit Tas -> Storage (INV_RS_STORAGE_DEPOSIT = 23)
// =========================================================================
stock bool:Storage_Deposit(playerid, invSlot, dstStSlot, amount)
{
    if (!IsPlayerConnected(playerid) || !gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pCharId] <= 0)
    {
        return false;
    }
    new storageId = gInvPlayer[playerid][invOpenStorageId];
    if (storageId <= 0 || !gPlayer[playerid][pInvOpen])
    {
        Inv_SendFeedback(playerid, false, "Tidak ada loker yang sedang dibuka.");
        return false;
    }
    if (gPlayer[playerid][pKnockedDown] || !Storage_IsPlayerWithinOpenAnchor(playerid))
    {
        Inv_SendFeedback(playerid, false, "Anda terlalu jauh dari loker atau sedang pingsan.");
        Storage_CloseForPlayer(playerid);
        CefBridge_CloseInventory(playerid);
        return false;
    }
    if (Inv_IsTxBusy(playerid))
    {
        Inv_SendFeedback(playerid, false, "Tunggu transaksi sebelumnya selesai.");
        return false;
    }
    if (!Econ_DbIsConnected())
    {
        Inv_SendFeedback(playerid, false, "Koneksi database transaksi sedang tidak aktif.");
        return false;
    }
    new nowTick = GetTickCount();
    if (nowTick - gInvPlayer[playerid][invLastStorageTick] < INV_STORAGE_COOLDOWN_MS)
    {
        Inv_SendFeedback(playerid, false, "Terlalu cepat memindahkan item loker. Tunggu sesaat.");
        return false;
    }

    if (invSlot < 0 || invSlot >= INV_MAX_SLOTS || amount < 1 || amount > INV_MAX_SLOT_QTY)
    {
        Inv_SendFeedback(playerid, false, "Permintaan simpan item tidak valid.");
        return false;
    }
    new itemId = gPlayerInv[playerid][invSlot][invItemId];
    new qty = gPlayerInv[playerid][invSlot][invQty];
    if (itemId <= 0 || itemId >= INV_MAX_CATALOG || !gItemCatalog[itemId][eItemExists] || qty < amount)
    {
        Inv_SendFeedback(playerid, false, "Slot tas tidak sesuai atau jumlah kurang.");
        Inv_LoadFromDb(playerid);
        return false;
    }
    if (!gItemCatalog[itemId][eItemStorable])
    {
        Inv_SendFeedback(playerid, false, "Item ini tidak dapat disimpan di dalam loker.");
        return false;
    }

    new targetSlot = dstStSlot;
    if (targetSlot < 0)
    {
        targetSlot = Storage_PickBestSlotInCache(playerid, itemId, amount);
    }
    if (targetSlot < 0 || targetSlot >= gPlayerStorageMaxSlots[playerid])
    {
        Inv_SendFeedback(playerid, false, "Slot tujuan loker penuh atau tidak valid.");
        return false;
    }

    new charId = gPlayer[playerid][pCharId];
    new userId = gPlayer[playerid][pUserId];
    new seq = gInvPlayer[playerid][invSessionSeq];
    new summary[128];
    format(summary, sizeof(summary), "Simpan %dx %s (#%d) ke loker #%d slot %d",
        amount, gItemCatalog[itemId][eItemName], itemId, storageId, targetSlot);

    gInvPlayer[playerid][invLastStorageTick] = nowTick;
    gInvPlayer[playerid][invTxBusy] = true;
    new enqueueTick = Econ_TxTrackStart();

    static q[4608];
    new MySQL:tx = Econ_GetTxHandle();
    mysql_format(tx, q, sizeof(q),
        "ROLLBACK;START TRANSACTION;" \
        "SET @st_max_slots=0,@st_max_weight=0,@char_lock=NULL,@s_item=NULL,@s_qty=0,@item_weight=0,@max_stack=0,@storable=0,@st_cur_weight=0,@dst_item=NULL,@dst_qty=0,@can_move=0,@del_ok=0,@upd_src_ok=0,@src_ok=0,@ins_dst_ok=0,@upd_dst_ok=0,@ok=0,@reason=0;" \
        "SELECT max_slots,max_weight_gram INTO @st_max_slots,@st_max_weight FROM storages s WHERE s.id=%d AND (s.owner_type<>'rental' OR EXISTS (SELECT 1 FROM locker_rentals r WHERE r.id=s.owner_id AND r.character_id=%d AND r.locker_id=%d AND r.expires_at>NOW())) FOR UPDATE;" \
        "SELECT id INTO @char_lock FROM characters WHERE id=%d FOR UPDATE;" \
        "SELECT ci.item_id,ci.quantity,i.weight_gram,i.max_stack,i.storable INTO @s_item,@s_qty,@item_weight,@max_stack,@storable FROM character_inventory ci JOIN items i ON i.id=ci.item_id WHERE ci.character_id=%d AND ci.slot=%d FOR UPDATE;" \
        "SELECT COALESCE(SUM(si.quantity*it.weight_gram),0) INTO @st_cur_weight FROM storage_items si JOIN items it ON it.id=si.item_id WHERE si.storage_id=%d FOR UPDATE;" \
        "SELECT item_id,quantity INTO @dst_item,@dst_qty FROM storage_items WHERE storage_id=%d AND slot=%d FOR UPDATE;" \
        "SET @can_move=IF(@st_max_slots>0 AND %d>=0 AND %d<@st_max_slots AND @s_item IS NOT NULL AND @s_item=%d AND @storable=1 AND @s_qty>=%d AND (@st_cur_weight+(%d*@item_weight))<=@st_max_weight AND ((@dst_item IS NULL AND %d<=LEAST(@max_stack,1000000000)) OR (@dst_item=@s_item AND (@dst_qty+%d)<=LEAST(@max_stack,1000000000))),1,0);" \
        "SET @reason=IF(@can_move=1,0,IF(@s_item IS NULL OR @s_item<>%d OR @s_qty<%d,1,IF(@storable=0,2,IF((@st_cur_weight+(%d*@item_weight))>@st_max_weight,3,4))));" \
        "DELETE FROM character_inventory WHERE character_id=%d AND slot=%d AND item_id=@s_item AND item_id=%d AND quantity=@s_qty AND quantity=%d AND @can_move=1;" \
        "SET @del_ok=ROW_COUNT();" \
        "UPDATE character_inventory SET quantity=quantity-%d WHERE character_id=%d AND slot=%d AND item_id=@s_item AND item_id=%d AND quantity=@s_qty AND quantity>%d AND @can_move=1 AND @del_ok=0;" \
        "SET @upd_src_ok=ROW_COUNT();" \
        "SET @src_ok=@del_ok+@upd_src_ok;" \
        "INSERT INTO storage_items (storage_id,slot,item_id,quantity) SELECT %d,%d,@s_item,%d FROM DUAL WHERE @src_ok=1 AND @dst_item IS NULL AND @s_item IS NOT NULL AND %d<=LEAST(@max_stack,1000000000);" \
        "SET @ins_dst_ok=ROW_COUNT();" \
        "UPDATE storage_items SET quantity=quantity+%d WHERE storage_id=%d AND slot=%d AND item_id=@s_item AND quantity=@dst_qty AND @src_ok=1 AND @ins_dst_ok=0 AND @dst_item=@s_item AND (quantity+%d)<=LEAST(@max_stack,1000000000);" \
        "SET @upd_dst_ok=ROW_COUNT();" \
        "SET @ok=IF(@src_ok=1 AND (@ins_dst_ok+@upd_dst_ok)=1,1,0);" \
        "CALL Econ_InventoryCash(@char_lock,-%d,0,@s_item,@ok);" \
        "INSERT INTO audit_logs (category,action,actor_user_id,actor_char_id,target_user_id,target_char_id,summary) SELECT 'inventory','storage_deposit',NULLIF(%d,0),%d,NULL,NULL,'%e' FROM DUAL WHERE @ok=1;" \
        "COMMIT;" \
        "SELECT @ok AS ok,@reason AS reason;",
        storageId, charId, gInvPlayer[playerid][invLockerId], charId, charId, invSlot, storageId, storageId, targetSlot,
        targetSlot, targetSlot, itemId, amount, amount, amount, amount,
        itemId, amount, amount,
        charId, invSlot, itemId, amount,
        amount, charId, invSlot, itemId, amount,
        storageId, targetSlot, amount, amount,
        amount, storageId, targetSlot, amount,
        amount, userId, charId, summary
    );

    mysql_tquery(tx, q, "OnStorageDepositDone", "iiiii", charId, playerid, seq, enqueueTick, storageId);
    return true;
}

forward OnStorageDepositDone(charId, origPid, seq, enqueueTick, storageId);
public OnStorageDepositDone(charId, origPid, seq, enqueueTick, storageId)
{
    Econ_TxTrackEnd("OnStorageDepositDone", enqueueTick);

    if (!Econ_AssertResultSet("OnStorageDepositDone", INV_RS_STORAGE_DEPOSIT))
    {
        Inv_IssueRollback(origPid, seq, "Gagal menyimpan ke loker karena kesalahan database.");
        return 1;
    }

    new ok = 0, reason = 0;
    cache_get_value_name_int(0, "ok", ok);
    cache_get_value_name_int(0, "reason", reason);

    new livePid = Econ_FindOnlineByCharId(charId);
    if (origPid != INVALID_PLAYER_ID && IsPlayerConnected(origPid) && gInvPlayer[origPid][invSessionSeq] == seq)
    {
        gInvPlayer[origPid][invTxBusy] = false;
    }
    if (livePid != INVALID_PLAYER_ID)
    {
        gInvPlayer[livePid][invTxBusy] = false;
        if (ok == 1)
        {
            Inv_SendFeedback(livePid, true, "Item berhasil disimpan ke dalam loker.");
        }
        else if (reason == 3)
        {
            Inv_SendFeedback(livePid, false, "Kapasitas berat loker penuh.");
        }
        else if (reason == 2)
        {
            Inv_SendFeedback(livePid, false, "Item ini tidak dapat disimpan ke loker.");
        }
        else if (reason == 4)
        {
            Inv_SendFeedback(livePid, false, "Slot tujuan loker penuh atau berisi item berbeda.");
        }
        else
        {
            Inv_SendFeedback(livePid, false, "Isi tas berubah. Memuat ulang tas & loker...");
        }
        Inv_LoadFromDb(livePid);
    }

    // Refresh semua pengamat loker ini (termasuk saat gagal agar cache usang langsung sinkron)
    Storage_BroadcastRefresh(storageId);
    return 1;
}

// =========================================================================
// Withdraw Storage -> Tas (INV_RS_STORAGE_WITHDRAW = 23, urutan kunci IDENTIK)
// =========================================================================
stock bool:Storage_Withdraw(playerid, stSlot, dstInvSlot, amount)
{
    if (!IsPlayerConnected(playerid) || !gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pCharId] <= 0)
    {
        return false;
    }
    new storageId = gInvPlayer[playerid][invOpenStorageId];
    if (storageId <= 0 || !gPlayer[playerid][pInvOpen])
    {
        Inv_SendFeedback(playerid, false, "Tidak ada loker yang sedang dibuka.");
        return false;
    }
    if (gPlayer[playerid][pKnockedDown] || !Storage_IsPlayerWithinOpenAnchor(playerid))
    {
        Inv_SendFeedback(playerid, false, "Anda terlalu jauh dari loker atau sedang pingsan.");
        Storage_CloseForPlayer(playerid);
        CefBridge_CloseInventory(playerid);
        return false;
    }
    if (Inv_IsTxBusy(playerid))
    {
        Inv_SendFeedback(playerid, false, "Tunggu transaksi sebelumnya selesai.");
        return false;
    }
    if (!Econ_DbIsConnected())
    {
        Inv_SendFeedback(playerid, false, "Koneksi database transaksi sedang tidak aktif.");
        return false;
    }
    new nowTick = GetTickCount();
    if (nowTick - gInvPlayer[playerid][invLastStorageTick] < INV_STORAGE_COOLDOWN_MS)
    {
        Inv_SendFeedback(playerid, false, "Terlalu cepat mengambil item dari loker. Tunggu sesaat.");
        return false;
    }

    if (stSlot < 0 || stSlot >= gPlayerStorageMaxSlots[playerid] || amount < 1 || amount > INV_MAX_SLOT_QTY)
    {
        Inv_SendFeedback(playerid, false, "Permintaan ambil dari loker tidak valid.");
        return false;
    }
    new itemId = gPlayerStorageCache[playerid][stSlot][invItemId];
    new qty = gPlayerStorageCache[playerid][stSlot][invQty];
    if (itemId <= 0 || itemId >= INV_MAX_CATALOG || !gItemCatalog[itemId][eItemExists] || qty < amount)
    {
        Inv_SendFeedback(playerid, false, "Slot loker kosong atau jumlah sudah berubah.");
        Storage_BroadcastRefresh(storageId);
        return false;
    }

    new targetSlot = dstInvSlot;
    if (targetSlot < 0)
    {
        targetSlot = Inv_PickBestSlotForItem(playerid, itemId, amount);
    }
    if (targetSlot < 0 || targetSlot >= INV_MAX_SLOTS)
    {
        Inv_SendFeedback(playerid, false, "Tas Anda penuh atau tumpukan slot sudah maksimal.");
        return false;
    }
    if (Inv_CalcPlayerWeight(playerid) + (amount * gItemCatalog[itemId][eItemWeightGram]) > INV_MAX_WEIGHT_GRAM)
    {
        Inv_SendFeedback(playerid, false, "Tas Anda terlalu berat (batas 85,00 kg).");
        return false;
    }

    new charId = gPlayer[playerid][pCharId];
    new userId = gPlayer[playerid][pUserId];
    new seq = gInvPlayer[playerid][invSessionSeq];
    new summary[128];
    format(summary, sizeof(summary), "Ambil %dx %s (#%d) dari loker #%d slot %d -> tas slot %d",
        amount, gItemCatalog[itemId][eItemName], itemId, storageId, stSlot, targetSlot);

    gInvPlayer[playerid][invLastStorageTick] = nowTick;
    gInvPlayer[playerid][invTxBusy] = true;
    new enqueueTick = Econ_TxTrackStart();

    static q[4608];
    new MySQL:tx = Econ_GetTxHandle();
    mysql_format(tx, q, sizeof(q),
        "ROLLBACK;START TRANSACTION;" \
        "SET @st_lock=NULL,@char_lock=NULL,@cur_weight=0,@dst_item=NULL,@dst_qty=0,@s_item=NULL,@s_qty=0,@item_weight=0,@max_stack=0,@can_move=0,@del_ok=0,@upd_src_ok=0,@src_ok=0,@ins_dst_ok=0,@upd_dst_ok=0,@ok=0,@reason=0;" \
        "SELECT id INTO @st_lock FROM storages s WHERE s.id=%d AND (s.owner_type<>'rental' OR EXISTS (SELECT 1 FROM locker_rentals r WHERE r.id=s.owner_id AND r.character_id=%d AND r.locker_id=%d AND r.expires_at>NOW())) FOR UPDATE;" \
        "SELECT id INTO @char_lock FROM characters WHERE id=%d FOR UPDATE;" \
        "SELECT COALESCE(SUM(ci.quantity*it.weight_gram),0) INTO @cur_weight FROM character_inventory ci JOIN items it ON it.id=ci.item_id WHERE ci.character_id=%d FOR UPDATE;" \
        "SELECT item_id,quantity INTO @dst_item,@dst_qty FROM character_inventory WHERE character_id=%d AND slot=%d FOR UPDATE;" \
        "SELECT si.item_id,si.quantity,i.weight_gram,i.max_stack INTO @s_item,@s_qty,@item_weight,@max_stack FROM storage_items si JOIN items i ON i.id=si.item_id WHERE si.storage_id=%d AND si.slot=%d FOR UPDATE;" \
        "SET @can_move=IF((@s_item<>112 OR (SELECT cash FROM characters WHERE id=@char_lock)+%d<=1000000000) AND @st_lock IS NOT NULL AND %d>=0 AND %d<%d AND @s_item IS NOT NULL AND @s_item=%d AND @s_qty>=%d AND (@cur_weight+(%d*@item_weight))<=%d AND ((@dst_item IS NULL AND %d<=LEAST(@max_stack,1000000000)) OR (@dst_item=@s_item AND (@dst_qty+%d)<=LEAST(@max_stack,1000000000))),1,0);" \
        "SET @reason=IF(@can_move=1,0,IF(@s_item IS NULL OR @s_item<>%d OR @s_qty<%d,1,IF((@cur_weight+(%d*@item_weight))>%d,2,3)));" \
        "DELETE FROM storage_items WHERE storage_id=%d AND slot=%d AND item_id=@s_item AND item_id=%d AND quantity=@s_qty AND quantity=%d AND @can_move=1;" \
        "SET @del_ok=ROW_COUNT();" \
        "UPDATE storage_items SET quantity=quantity-%d WHERE storage_id=%d AND slot=%d AND item_id=@s_item AND item_id=%d AND quantity=@s_qty AND quantity>%d AND @can_move=1 AND @del_ok=0;" \
        "SET @upd_src_ok=ROW_COUNT();" \
        "SET @src_ok=@del_ok+@upd_src_ok;" \
        "INSERT INTO character_inventory (character_id,slot,item_id,quantity) SELECT %d,%d,@s_item,%d FROM DUAL WHERE @src_ok=1 AND @dst_item IS NULL AND @s_item IS NOT NULL AND %d<=LEAST(@max_stack,1000000000);" \
        "SET @ins_dst_ok=ROW_COUNT();" \
        "UPDATE character_inventory SET quantity=quantity+%d WHERE character_id=%d AND slot=%d AND item_id=@s_item AND quantity=@dst_qty AND @src_ok=1 AND @ins_dst_ok=0 AND @dst_item=@s_item AND (quantity+%d)<=LEAST(@max_stack,1000000000);" \
        "SET @upd_dst_ok=ROW_COUNT();" \
        "SET @ok=IF(@src_ok=1 AND (@ins_dst_ok+@upd_dst_ok)=1,1,0);" \
        "CALL Econ_InventoryCash(@char_lock,+%d,0,@s_item,@ok);" \
        "INSERT INTO audit_logs (category,action,actor_user_id,actor_char_id,target_user_id,target_char_id,summary) SELECT 'inventory','storage_withdraw',NULLIF(%d,0),%d,NULL,NULL,'%e' FROM DUAL WHERE @ok=1;" \
        "COMMIT;" \
        "SELECT @ok AS ok,@reason AS reason;",
        storageId, charId, gInvPlayer[playerid][invLockerId], charId, charId, charId, targetSlot, storageId, stSlot,
        amount, targetSlot, targetSlot, INV_MAX_SLOTS, itemId, amount, amount, INV_MAX_WEIGHT_GRAM, amount, amount,
        itemId, amount, amount, INV_MAX_WEIGHT_GRAM,
        storageId, stSlot, itemId, amount,
        amount, storageId, stSlot, itemId, amount,
        charId, targetSlot, amount, amount,
        amount, charId, targetSlot, amount,
        amount, userId, charId, summary
    );

    mysql_tquery(tx, q, "OnStorageWithdrawDone", "iiiii", charId, playerid, seq, enqueueTick, storageId);
    return true;
}

forward OnStorageWithdrawDone(charId, origPid, seq, enqueueTick, storageId);
public OnStorageWithdrawDone(charId, origPid, seq, enqueueTick, storageId)
{
    Econ_TxTrackEnd("OnStorageWithdrawDone", enqueueTick);

    if (!Econ_AssertResultSet("OnStorageWithdrawDone", INV_RS_STORAGE_WITHDRAW))
    {
        Inv_IssueRollback(origPid, seq, "Gagal mengambil dari loker karena kesalahan database.");
        return 1;
    }

    new ok = 0, reason = 0;
    cache_get_value_name_int(0, "ok", ok);
    cache_get_value_name_int(0, "reason", reason);

    new livePid = Econ_FindOnlineByCharId(charId);
    if (origPid != INVALID_PLAYER_ID && IsPlayerConnected(origPid) && gInvPlayer[origPid][invSessionSeq] == seq)
    {
        gInvPlayer[origPid][invTxBusy] = false;
    }
    if (livePid != INVALID_PLAYER_ID)
    {
        gInvPlayer[livePid][invTxBusy] = false;
        if (ok == 1)
        {
            Inv_SendFeedback(livePid, true, "Item berhasil diambil dari loker ke tas Anda.");
        }
        else if (reason == 2)
        {
            Inv_SendFeedback(livePid, false, "Tas Anda terlalu berat untuk membawa item ini.");
        }
        else if (reason == 3)
        {
            Inv_SendFeedback(livePid, false, "Slot tujuan tas penuh atau berisi item berbeda.");
        }
        else
        {
            Inv_SendFeedback(livePid, false, "Item di loker sudah diambil pemain lain atau berubah.");
        }
        Inv_LoadFromDb(livePid);
    }

    Storage_BroadcastRefresh(storageId);
    return 1;
}

// =========================================================================
forward Storage_OpenGlovebox(playerid, vehDbId, vid);
public Storage_OpenGlovebox(playerid, vehDbId, vid)
{
    if (!Db_IsConnected() || !Veh_CanUseGlovebox(playerid, vehDbId, vid)) return 0;
    new q[224];
    mysql_format(gDbHandle,q,sizeof(q),"INSERT IGNORE INTO storages(owner_type,owner_id,label,max_slots,max_weight_gram) VALUES ('glovebox',%d,'Glovebox',50,5000)",vehDbId);
    mysql_tquery(gDbHandle,q,"OnGloveEnsured","iiii",playerid,gInvPlayer[playerid][invSessionSeq],vehDbId,vid);
    return 1;
}

forward OnGloveEnsured(playerid,seq,vehDbId,vid);
public OnGloveEnsured(playerid,seq,vehDbId,vid)
{
    if (seq != gInvPlayer[playerid][invSessionSeq] || !Veh_CanUseGlovebox(playerid,vehDbId,vid)) return 1;
    new q[160];
    mysql_format(gDbHandle,q,sizeof(q),"SELECT id,label,max_slots,max_weight_gram FROM storages WHERE owner_type='glovebox' AND owner_id=%d",vehDbId);
    mysql_tquery(gDbHandle,q,"OnVehicleTrunkLoaded","iiii",playerid,seq,vid,vehDbId);
    return 1;
}

// =========================================================================
// Bagasi Kendaraan Terpadu (`owner_type = 'vehicle'`, reuse UI Inventory 2-kolom)
// =========================================================================
forward OnVehicleTrunkEnsured(playerid, seq, vehDbId, sampVehId);
forward OnVehicleTrunkLoaded(playerid, seq, sampVehId, gloveDbId);

forward Storage_OpenVehicleTrunk(playerid, vehDbId, sampVehId, const label[], maxSlots, maxWeight);
public Storage_OpenVehicleTrunk(playerid, vehDbId, sampVehId, const label[], maxSlots, maxWeight)
{
    if (!IsPlayerConnected(playerid) || !gPlayer[playerid][pLoggedIn] || !Db_IsConnected() || vehDbId <= 0)
    {
        return 0;
    }
    new cleanLabel[49];
    Inv_SanitizeText(label, cleanLabel, sizeof(cleanLabel));
    if (cleanLabel[0] == '\0') format(cleanLabel, sizeof(cleanLabel), "Bagasi Kendaraan");
    #pragma unused maxSlots
    new clampedSlots = INV_STORAGE_MAX_SLOTS;
    new clampedWeight = (maxWeight < 1000) ? 30000 : maxWeight;

    new q[384];
    mysql_format(
        gDbHandle, q, sizeof(q),
        "INSERT IGNORE INTO storages (owner_type, owner_id, label, max_slots, max_weight_gram) VALUES ('vehicle', %d, '%e', %d, %d)",
        vehDbId, cleanLabel, clampedSlots, clampedWeight
    );
    mysql_tquery(gDbHandle, q, "OnVehicleTrunkEnsured", "iiii", playerid, gInvPlayer[playerid][invSessionSeq], vehDbId, sampVehId);
    return 1;
}

public OnVehicleTrunkEnsured(playerid, seq, vehDbId, sampVehId)
{
    if (!IsPlayerConnected(playerid) || !gPlayer[playerid][pLoggedIn] || gInvPlayer[playerid][invSessionSeq] != seq)
    {
        return 1;
    }
    new q[192];
    mysql_format(
        gDbHandle, q, sizeof(q),
        "SELECT id, label, max_slots, max_weight_gram FROM storages WHERE owner_type='vehicle' AND owner_id=%d LIMIT 1",
        vehDbId
    );
    mysql_tquery(gDbHandle, q, "OnVehicleTrunkLoaded", "iiii", playerid, seq, sampVehId, 0);
    return 1;
}

public OnVehicleTrunkLoaded(playerid, seq, sampVehId, gloveDbId)
{
    if (!IsPlayerConnected(playerid) || !gPlayer[playerid][pLoggedIn] || gInvPlayer[playerid][invSessionSeq] != seq)
    {
        return 1;
    }
    if (cache_num_rows() <= 0)
    {
        Hud_Notify(playerid, "error", "Bagasi", "Gagal membuka bagasi kendaraan.", 3800);
        if (!gloveDbId) Veh_OnTrunkClosed(sampVehId);
        return 1;
    }

    // Chat or another modal may have opened while the storage lookup was pending.
    if (gloveDbId && (!Veh_CanUseGlovebox(playerid,gloveDbId,sampVehId) || !gPlayer[playerid][pSpawned]
        || gPlayer[playerid][pKnockedDown] || CEF_IsChatInputOpen(playerid) || CefBridge_IsAnyModalOpen(playerid)
        || GetPlayerDialogID(playerid) != INVALID_DIALOG_ID)) return 1;
    new dbId = 0, maxSlots = 15, maxWeight = 30000;
    new label[49];
    cache_get_value_name_int(0, "id", dbId);
    cache_get_value_name(0, "label", label, sizeof(label));
    cache_get_value_name_int(0, "max_slots", maxSlots);
    cache_get_value_name_int(0, "max_weight_gram", maxWeight);

    Storage_CloseForPlayer(playerid);
    gInvPlayer[playerid][invOpenStorageId] = dbId;
    gInvPlayer[playerid][invOpenStorageAnchorIdx] = -1;
    gInvPlayer[playerid][invGloveboxDbId] = gloveDbId;
    gInvPlayer[playerid][invOpenStorageVehId] = sampVehId;
    format(gPlayerStorageLabel[playerid], 49, "%s", label);
    gPlayerStorageMaxSlots[playerid] = (maxSlots > INV_STORAGE_MAX_SLOTS) ? INV_STORAGE_MAX_SLOTS : maxSlots;
    gPlayerStorageMaxWeight[playerid] = maxWeight;

    if (!gPlayer[playerid][pInvOpen])
    {
        if (gPlayer[playerid][pShopOpen]) Shop_Close(playerid);
        if (gPlayer[playerid][pBankOpen]) Bank_Close(playerid);
        if (gPlayer[playerid][pAdminPanelOpen]) CefBridge_CloseAdmin(playerid);
        if (gPlayer[playerid][pTicketOpen]) CefBridge_CloseTicket(playerid);
        if (gPlayer[playerid][pVehicleUiOpen]) CefBridge_CloseVehicle(playerid);
        if (gPlayer[playerid][pJobUiOpen]) CefBridge_CloseJob(playerid);
        if (gPlayer[playerid][pFactionUiOpen]) CefBridge_CloseFaction(playerid);
        if (gPlayer[playerid][pCreditsOpen]) CefBridge_CloseCredits(playerid);
        CefBridge_OpenInventory(playerid);
    }
    else
    {
        Storage_BroadcastRefresh(dbId);
    }
    return 1;
}

// =========================================================================
// Brankas Faksi Terpadu (`owner_type = 'faction'`, 8 Faksi dalam 1 sistem)
// =========================================================================
forward OnFactionVaultEnsured(playerid, seq, factionId);
forward OnFactionVaultLoaded(playerid, seq, factionId);

forward Storage_OpenFactionVault(playerid, factionId, const label[]);
public Storage_OpenFactionVault(playerid, factionId, const label[])
{
    if (!IsPlayerConnected(playerid) || !gPlayer[playerid][pLoggedIn] || !Db_IsConnected() || factionId <= 0)
    {
        return 0;
    }
    new cleanLabel[49];
    Inv_SanitizeText(label, cleanLabel, sizeof(cleanLabel));
    if (cleanLabel[0] == '\0') format(cleanLabel, sizeof(cleanLabel), "Brankas Faksi");

    new q[384];
    mysql_format(
        gDbHandle, q, sizeof(q),
        "INSERT IGNORE INTO storages (owner_type, owner_id, label, max_slots, max_weight_gram) VALUES ('faction', %d, '%e', 50, 200000)",
        factionId, cleanLabel
    );
    mysql_tquery(gDbHandle, q, "OnFactionVaultEnsured", "iii", playerid, gInvPlayer[playerid][invSessionSeq], factionId);
    return 1;
}

public OnFactionVaultEnsured(playerid, seq, factionId)
{
    if (!IsPlayerConnected(playerid) || !gPlayer[playerid][pLoggedIn] || gInvPlayer[playerid][invSessionSeq] != seq)
    {
        return 1;
    }
    new q[192];
    mysql_format(
        gDbHandle, q, sizeof(q),
        "SELECT id, label, max_slots, max_weight_gram FROM storages WHERE owner_type='faction' AND owner_id=%d LIMIT 1",
        factionId
    );
    mysql_tquery(gDbHandle, q, "OnFactionVaultLoaded", "iii", playerid, seq, factionId);
    return 1;
}

public OnFactionVaultLoaded(playerid, seq, factionId)
{
    if (!IsPlayerConnected(playerid) || !gPlayer[playerid][pLoggedIn] || gInvPlayer[playerid][invSessionSeq] != seq)
    {
        return 1;
    }
    if (cache_num_rows() <= 0)
    {
        Hud_Notify(playerid, "error", "Brankas Faksi", "Gagal membuka Brankas Faksi.", 3800);
        return 1;
    }

    new dbId = 0, maxSlots = 25, maxWeight = 200000;
    new label[49];
    cache_get_value_name_int(0, "id", dbId);
    cache_get_value_name(0, "label", label, sizeof(label));
    cache_get_value_name_int(0, "max_slots", maxSlots);
    cache_get_value_name_int(0, "max_weight_gram", maxWeight);

    Storage_CloseForPlayer(playerid);
    gInvPlayer[playerid][invOpenStorageId] = dbId;
    gInvPlayer[playerid][invOpenStorageAnchorIdx] = -1;
    gInvPlayer[playerid][invOpenStorageVehId] = 0;
    gInvPlayer[playerid][invOpenStorageFactionId] = factionId;
    gInvPlayer[playerid][invOpenStorageFamilyId] = 0;
    gInvPlayer[playerid][invOpenStoragePropType] = 0;
    gInvPlayer[playerid][invOpenStoragePropDbId] = 0;
    format(gPlayerStorageLabel[playerid], 49, "%s", label);
    gPlayerStorageMaxSlots[playerid] = (maxSlots > INV_STORAGE_MAX_SLOTS) ? INV_STORAGE_MAX_SLOTS : maxSlots;
    gPlayerStorageMaxWeight[playerid] = maxWeight;

    if (!gPlayer[playerid][pInvOpen])
    {
        if (gPlayer[playerid][pShopOpen]) Shop_Close(playerid);
        if (gPlayer[playerid][pBankOpen]) Bank_Close(playerid);
        if (gPlayer[playerid][pAdminPanelOpen]) CefBridge_CloseAdmin(playerid);
        if (gPlayer[playerid][pTicketOpen]) CefBridge_CloseTicket(playerid);
        if (gPlayer[playerid][pVehicleUiOpen]) CefBridge_CloseVehicle(playerid);
        if (gPlayer[playerid][pJobUiOpen]) CefBridge_CloseJob(playerid);
        if (gPlayer[playerid][pFactionUiOpen]) CefBridge_CloseFaction(playerid);
        if (gPlayer[playerid][pCreditsOpen]) CefBridge_CloseCredits(playerid);
        CefBridge_OpenInventory(playerid);
    }
    else
    {
        Storage_BroadcastRefresh(dbId);
    }
    return 1;
}

// =========================================================================
// Brankas Gang / Family Terpadu (`owner_type = 'family'`, Fase 2C)
// =========================================================================
forward OnFamilyVaultEnsured(playerid, seq, familyId);
forward OnFamilyVaultLoaded(playerid, seq, familyId);

forward Storage_OpenFamilyVault(playerid, familyId, const label[]);
public Storage_OpenFamilyVault(playerid, familyId, const label[])
{
    if (!IsPlayerConnected(playerid) || !gPlayer[playerid][pLoggedIn] || !Db_IsConnected() || familyId <= 0)
    {
        return 0;
    }
    new cleanLabel[49];
    Inv_SanitizeText(label, cleanLabel, sizeof(cleanLabel));
    if (cleanLabel[0] == '\0') format(cleanLabel, sizeof(cleanLabel), "Brankas Gang");

    new q[384];
    mysql_format(
        gDbHandle, q, sizeof(q),
        "INSERT IGNORE INTO storages (owner_type, owner_id, label, max_slots, max_weight_gram) VALUES ('family', %d, '%e', 50, 250000)",
        familyId, cleanLabel
    );
    mysql_tquery(gDbHandle, q, "OnFamilyVaultEnsured", "iii", playerid, gInvPlayer[playerid][invSessionSeq], familyId);
    return 1;
}

public OnFamilyVaultEnsured(playerid, seq, familyId)
{
    if (!IsPlayerConnected(playerid) || !gPlayer[playerid][pLoggedIn] || gInvPlayer[playerid][invSessionSeq] != seq)
    {
        return 1;
    }
    new q[192];
    mysql_format(
        gDbHandle, q, sizeof(q),
        "SELECT id, label, max_slots, max_weight_gram FROM storages WHERE owner_type='family' AND owner_id=%d LIMIT 1",
        familyId
    );
    mysql_tquery(gDbHandle, q, "OnFamilyVaultLoaded", "iii", playerid, seq, familyId);
    return 1;
}

public OnFamilyVaultLoaded(playerid, seq, familyId)
{
    if (!IsPlayerConnected(playerid) || !gPlayer[playerid][pLoggedIn] || gInvPlayer[playerid][invSessionSeq] != seq)
    {
        return 1;
    }
    if (cache_num_rows() <= 0)
    {
        Hud_Notify(playerid, "error", "Brankas Gang", "Gagal membuka Brankas Gang.", 3800);
        return 1;
    }

    new dbId = 0, maxSlots = 25, maxWeight = 250000;
    new label[49];
    cache_get_value_name_int(0, "id", dbId);
    cache_get_value_name(0, "label", label, sizeof(label));
    cache_get_value_name_int(0, "max_slots", maxSlots);
    cache_get_value_name_int(0, "max_weight_gram", maxWeight);

    Storage_CloseForPlayer(playerid);
    gInvPlayer[playerid][invOpenStorageId] = dbId;
    gInvPlayer[playerid][invOpenStorageAnchorIdx] = -1;
    gInvPlayer[playerid][invOpenStorageVehId] = 0;
    gInvPlayer[playerid][invOpenStorageFactionId] = 0;
    gInvPlayer[playerid][invOpenStorageFamilyId] = familyId;
    gInvPlayer[playerid][invOpenStoragePropType] = 0;
    gInvPlayer[playerid][invOpenStoragePropDbId] = 0;
    format(gPlayerStorageLabel[playerid], 49, "%s", label);
    gPlayerStorageMaxSlots[playerid] = (maxSlots > INV_STORAGE_MAX_SLOTS) ? INV_STORAGE_MAX_SLOTS : maxSlots;
    gPlayerStorageMaxWeight[playerid] = maxWeight;

    if (!gPlayer[playerid][pInvOpen])
    {
        if (gPlayer[playerid][pShopOpen]) Shop_Close(playerid);
        if (gPlayer[playerid][pBankOpen]) Bank_Close(playerid);
        if (gPlayer[playerid][pAdminPanelOpen]) CefBridge_CloseAdmin(playerid);
        if (gPlayer[playerid][pTicketOpen]) CefBridge_CloseTicket(playerid);
        if (gPlayer[playerid][pVehicleUiOpen]) CefBridge_CloseVehicle(playerid);
        if (gPlayer[playerid][pJobUiOpen]) CefBridge_CloseJob(playerid);
        if (gPlayer[playerid][pFactionUiOpen]) CefBridge_CloseFaction(playerid);
        if (gPlayer[playerid][pCreditsOpen]) CefBridge_CloseCredits(playerid);
        CefBridge_OpenInventory(playerid);
    }
    else
    {
        Storage_BroadcastRefresh(dbId);
    }
    return 1;
}

// =========================================================================
// Brankas Properti Terpadu (`owner_type` = 'house' | 'rusun')
// =========================================================================
forward OnPropertyVaultEnsured(playerid, seq, propType, propDbId);
forward OnPropertyVaultLoaded(playerid, seq, propType, propDbId);

forward Storage_OpenPropertyVault(playerid, propType, propDbId, const label[], maxSlots, maxWeight);
public Storage_OpenPropertyVault(playerid, propType, propDbId, const label[], maxSlots, maxWeight)
{
    if (!IsPlayerConnected(playerid) || !gPlayer[playerid][pLoggedIn])
    {
        return 0;
    }
    if (!Db_IsConnected())
    {
        Hud_Notify(playerid, "error", "Brankas Properti", "Koneksi database sedang tidak aktif.", 3600);
        return 0;
    }
    if (propDbId <= 0 || propType < 1 || propType > 2)
    {
        Hud_Notify(playerid, "error", "Brankas Properti", "Identitas penyimpanan properti tidak valid.", 3600);
        return 0;
    }

    new cleanLabel[49];
    Inv_SanitizeText(label, cleanLabel, sizeof(cleanLabel));
    if (cleanLabel[0] == '\0') format(cleanLabel, sizeof(cleanLabel), "Brankas Properti");
    #pragma unused maxSlots
    new clampedSlots = INV_STORAGE_MAX_SLOTS;
    new clampedWeight = (maxWeight < 1000) ? 80000 : maxWeight;

    new q[384];
    switch (propType)
    {
        case 1: mysql_format(gDbHandle, q, sizeof(q),
            "INSERT IGNORE INTO storages (owner_type, owner_id, label, max_slots, max_weight_gram) VALUES ('house', %d, '%e', %d, %d)",
            propDbId, cleanLabel, clampedSlots, clampedWeight);
        case 2: mysql_format(gDbHandle, q, sizeof(q),
            "INSERT IGNORE INTO storages (owner_type, owner_id, label, max_slots, max_weight_gram) VALUES ('rusun', %d, '%e', %d, %d)",
            propDbId, cleanLabel, clampedSlots, clampedWeight);
        default: return 0;
    }
    mysql_tquery(gDbHandle, q, "OnPropertyVaultEnsured", "iiii", playerid, gInvPlayer[playerid][invSessionSeq], propType, propDbId);
    return 1;
}

public OnPropertyVaultEnsured(playerid, seq, propType, propDbId)
{
    if (!IsPlayerConnected(playerid) || !gPlayer[playerid][pLoggedIn] || gInvPlayer[playerid][invSessionSeq] != seq)
    {
        return 1;
    }
    new q[224];
    switch (propType)
    {
        case 1: mysql_format(gDbHandle, q, sizeof(q),
            "SELECT id, label, max_slots, max_weight_gram FROM storages WHERE owner_type='house' AND owner_id=%d LIMIT 1", propDbId);
        case 2: mysql_format(gDbHandle, q, sizeof(q),
            "SELECT id, label, max_slots, max_weight_gram FROM storages WHERE owner_type='rusun' AND owner_id=%d LIMIT 1", propDbId);
        default: return 0;
    }
    mysql_tquery(gDbHandle, q, "OnPropertyVaultLoaded", "iiii", playerid, seq, propType, propDbId);
    return 1;
}

public OnPropertyVaultLoaded(playerid, seq, propType, propDbId)
{
    if (!IsPlayerConnected(playerid) || !gPlayer[playerid][pLoggedIn] || gInvPlayer[playerid][invSessionSeq] != seq)
    {
        return 1;
    }
    if (cache_num_rows() <= 0)
    {
        Hud_Notify(playerid, "error", "Brankas Properti", "Gagal membuka brankas penyimpanan properti.", 3800);
        return 1;
    }

    new dbId = 0, maxSlots = 20, maxWeight = 80000;
    new label[49];
    cache_get_value_name_int(0, "id", dbId);
    cache_get_value_name(0, "label", label, sizeof(label));
    cache_get_value_name_int(0, "max_slots", maxSlots);
    cache_get_value_name_int(0, "max_weight_gram", maxWeight);

    CallLocalFunction("Prop_OnStorageLinked", "iii", propType, propDbId, dbId);

    Storage_CloseForPlayer(playerid);
    gInvPlayer[playerid][invOpenStorageId] = dbId;
    gInvPlayer[playerid][invOpenStorageAnchorIdx] = -1;
    gInvPlayer[playerid][invOpenStorageVehId] = 0;
    gInvPlayer[playerid][invOpenStorageFactionId] = 0;
    gInvPlayer[playerid][invOpenStoragePropType] = propType;
    gInvPlayer[playerid][invOpenStoragePropDbId] = propDbId;
    format(gPlayerStorageLabel[playerid], 49, "%s", label);
    gPlayerStorageMaxSlots[playerid] = (maxSlots > INV_STORAGE_MAX_SLOTS) ? INV_STORAGE_MAX_SLOTS : maxSlots;
    gPlayerStorageMaxWeight[playerid] = maxWeight;

    if (!gPlayer[playerid][pInvOpen])
    {
        if (gPlayer[playerid][pPropertyOpen]) CefBridge_CloseProperty(playerid);
        if (gPlayer[playerid][pShopOpen]) Shop_Close(playerid);
        if (gPlayer[playerid][pBankOpen]) Bank_Close(playerid);
        if (gPlayer[playerid][pAdminPanelOpen]) CefBridge_CloseAdmin(playerid);
        if (gPlayer[playerid][pTicketOpen]) CefBridge_CloseTicket(playerid);
        if (gPlayer[playerid][pVehicleUiOpen]) CefBridge_CloseVehicle(playerid);
        if (gPlayer[playerid][pJobUiOpen]) CefBridge_CloseJob(playerid);
        if (gPlayer[playerid][pFactionUiOpen]) CefBridge_CloseFaction(playerid);
        if (gPlayer[playerid][pCreditsOpen]) CefBridge_CloseCredits(playerid);
        CefBridge_OpenInventory(playerid);
    }
    else
    {
        Storage_BroadcastRefresh(dbId);
    }
    return 1;
}

// Shared physical anchor, one storage per lease. The DB clock gates both transfers.
#define LOCKER_DAY_PRICE 500
#define LOCKER_MAX_DAYS 365

stock bool:Locker_AtAnchor(playerid, lockerId)
{
    new idx = gInvPlayer[playerid][invOpenStorageAnchorIdx];
    return (lockerId > 0 && gInvPlayer[playerid][invLockerId] == lockerId
        && gPlayer[playerid][pInvOpen] && gPlayer[playerid][pLoggedIn]
        && !gPlayer[playerid][pKnockedDown] && !IsPlayerInAnyVehicle(playerid)
        && Storage_IsPlayerWithinOpenAnchor(playerid) && gStorages[idx][stDbId] == lockerId);
}

stock Locker_Check(playerid)
{
    new lockerId = gInvPlayer[playerid][invLockerId];
    if (!Locker_AtAnchor(playerid, lockerId)) return 0;
    new q[384];
    mysql_format(gDbHandle, q, sizeof(q),
        "SELECT s.id,TIMESTAMPDIFF(SECOND,NOW(),r.expires_at) AS ttl FROM locker_rentals r JOIN storages s ON s.owner_type='rental' AND s.owner_id=r.id WHERE r.locker_id=%d AND r.character_id=%d AND r.expires_at>NOW()",
        lockerId, gPlayer[playerid][pCharId]);
    mysql_tquery(gDbHandle, q, "OnLockerChecked", "iii", playerid, gInvPlayer[playerid][invSessionSeq], lockerId);
    return 1;
}

forward OnLockerChecked(playerid, seq, lockerId);
public OnLockerChecked(playerid, seq, lockerId)
{
    if (!IsPlayerConnected(playerid) || gInvPlayer[playerid][invSessionSeq] != seq || !Locker_AtAnchor(playerid, lockerId)) return 1;
    new idx = gInvPlayer[playerid][invOpenStorageAnchorIdx];
    if (!cache_num_rows() || gInvPlayer[playerid][invLockerOffer])
    {
        gInvPlayer[playerid][invLockerOffer] = true;
        CEF_EmitEvent(playerid, BROWSER_ID_INVENTORY, "inv:rent_offer", CEF_STR(gStorages[idx][stLabel]), CEF_INT(LOCKER_DAY_PRICE), CEF_INT(LOCKER_MAX_DAYS), CEF_INT(lockerId));
        return 1;
    }
    new storageId, ttl;
    cache_get_value_name_int(0, "id", storageId);
    cache_get_value_name_int(0, "ttl", ttl);
    gInvPlayer[playerid][invLockerOffer] = false;
    gInvPlayer[playerid][invLockerUntil] = gettime() + ttl;
    gInvPlayer[playerid][invOpenStorageId] = storageId;
    gPlayerStorageMaxSlots[playerid] = 50;
    gPlayerStorageMaxWeight[playerid] = 150000;
    format(gPlayerStorageLabel[playerid], 49, "LOCKER - %s", gStorages[idx][stLabel]);
    Storage_BroadcastRefresh(storageId);
    return 1;
}

forward OnCefLockerRent(playerid, browserid, lockerId, days);
public OnCefLockerRent(playerid, browserid, lockerId, days)
{
    if (browserid != BROWSER_ID_INVENTORY || days < 1 || days > LOCKER_MAX_DAYS
        || !gInvPlayer[playerid][invLockerOffer] || !Locker_AtAnchor(playerid, lockerId)) return 1;
    if (Inv_IsTxBusy(playerid)) return Inv_SendFeedback(playerid, false, "Tunggu transaksi sebelumnya.");
    gInvPlayer[playerid][invLockerOffer] = false;
    new note[64];
    format(note, sizeof(note), "Loker #%d, %d hari", lockerId, days);
    Econ_Charge(playerid, ECON_WALLET_CASH, days * LOCKER_DAY_PRICE, "locker_rent", "Locker", note,
        "OnLockerCharged", lockerId, lockerId, days);
    return 1;
}

forward OnLockerCharged(charId, playerid, ok, lockerId);
public OnLockerCharged(charId, playerid, ok, lockerId)
{
    if (playerid == INVALID_PLAYER_ID || !IsPlayerConnected(playerid) || gPlayer[playerid][pCharId] != charId) return 1;
    if (!ok)
    {
        if (Locker_AtAnchor(playerid, lockerId)) gInvPlayer[playerid][invLockerOffer] = true;
        Inv_SendFeedback(playerid, false, "Sewa gagal. Periksa saldo tunai.");
        return 1;
    }
    if (Locker_AtAnchor(playerid, lockerId))
    {
        Inv_SyncToCef(playerid);
        Locker_Check(playerid);
    }
    return 1;
}

CMD:loker(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn] || !gPlayer[playerid][pCefReady])
    {
        Hud_Notify(playerid, "error", "Loker", "Anda harus masuk kota dan CEF harus siap.", 3800);
        return 1;
    }
    if (gPlayer[playerid][pKnockedDown] || IsPlayerInAnyVehicle(playerid))
    {
        Hud_Notify(playerid, "error", "Loker", "Tidak dapat membuka loker saat pingsan atau di dalam kendaraan.", 3800);
        return 1;
    }
    if (!Db_IsConnected())
    {
        Hud_Notify(playerid, "error", "Loker", "Database belum aktif.", 3800);
        return 1;
    }

    new idx = Storage_FindNearestIndex(playerid, INV_INTERACT_RANGE);
    if (idx == -1)
    {
        Hud_Notify(playerid, "warning", "Loker", "Anda harus berada dalam jarak 2.5 meter dari titik loker.", 3800);
        return 1;
    }

    Storage_CloseForPlayer(playerid);
    gInvPlayer[playerid][invOpenStorageAnchorIdx] = idx;
    gInvPlayer[playerid][invLockerId] = gStorages[idx][stDbId];
    gInvPlayer[playerid][invLockerOffer] = params[0] != 0 && !strcmp(params, "perpanjang", true);
    if (gPlayer[playerid][pShopOpen]) Shop_Close(playerid);
    if (gPlayer[playerid][pBankOpen]) Bank_Close(playerid);
    if (gPlayer[playerid][pAdminPanelOpen]) CefBridge_CloseAdmin(playerid);
    if (gPlayer[playerid][pTicketOpen]) CefBridge_CloseTicket(playerid);
    if (gPlayer[playerid][pCreditsOpen]) CefBridge_CloseCredits(playerid);
    if (gPlayer[playerid][pInvOpen]) Locker_Check(playerid);
    else CefBridge_OpenInventory(playerid);
    return 1;
}
alias:loker("storage", "stash", "gudang")

CMD:addstorage(playerid, const params[])
{
    if (!Econ_HasAdminLevel(playerid, 4))
    {
        Hud_Notify(playerid, "error", "Akses Ditolak", "Perintah ini khusus Admin (level 4+) atau RCON.", 3800);
        return 1;
    }
    if (!Db_IsConnected())
    {
        Hud_Notify(playerid, "error", "Admin Loker", "Database belum aktif.", 3800);
        return 1;
    }

    new rawLabel[49];
    if (sscanf(params, "s[49]", rawLabel))
    {
        Hud_Notify(playerid, "info", "Penggunaan /addstorage", "/addstorage [nama lokasi]", 4200);
        return 1;
    }
    if (strfind(rawLabel, "shared ", true) == 0) strdel(rawLabel, 0, 7);
    while (strfind(rawLabel,"loker ",true)==0 || strfind(rawLabel,"locker ",true)==0
        || strfind(rawLabel,"bersama ",true)==0 || strfind(rawLabel,"gudang ",true)==0)
        strdel(rawLabel,0,strfind(rawLabel," ")+1);

    new cleanLabel[49];
    Inv_SanitizeText(rawLabel, cleanLabel, sizeof(cleanLabel));
    if (strlen(cleanLabel) < 3)
    {
        Hud_Notify(playerid, "error", "Admin Loker", "Nama loker minimal 3 karakter.", 3800);
        return 1;
    }

    new Float:x, Float:y, Float:z;
    GetPlayerPos(playerid, x, y, z);
    new interior = GetPlayerInterior(playerid);
    new vw = GetPlayerVirtualWorld(playerid);
    new ownerId = gettime();

    new q[384];
    mysql_format(
        gDbHandle, q, sizeof(q),
        "INSERT INTO storages (owner_type, owner_id, label, max_slots, max_weight_gram, pos_x, pos_y, pos_z, interior, virtual_world, created_by_user_id) VALUES ('shared_locker', %d, '%e', 50, 150000, %f, %f, %f, %d, %d, NULLIF(%d, 0))",
        ownerId, cleanLabel, x, y, z, interior, vw, gPlayer[playerid][pUserId]
    );
    mysql_tquery(gDbHandle, q, "OnAdminAddStorageDone", "iiisfffii",
        playerid, gInvPlayer[playerid][invSessionSeq], ownerId, cleanLabel, x, y, z, interior, vw);
    return 1;
}

forward OnAdminAddStorageDone(playerid, seq, ownerId, const label[], Float:x, Float:y, Float:z, interior, vw);
public OnAdminAddStorageDone(playerid, seq, ownerId, const label[], Float:x, Float:y, Float:z, interior, vw)
{
    new newId = cache_insert_id();
    if (newId <= 0)
    {
        if (IsPlayerConnected(playerid) && gInvPlayer[playerid][invSessionSeq] == seq)
        {
            Hud_Notify(playerid, "error", "Admin Loker", "Gagal menambahkan loker ke database.", 4000);
        }
        return 1;
    }
    Storage_SpawnPoint(newId, ownerId, label, 50, 150000, x, y, z, interior, vw);

    new summary[144];
    format(summary, sizeof(summary), "Menambah loker #%d '%s' di (%.1f, %.1f, %.1f)", newId, label, x, y, z);
    Db_AuditLog("admin", "addstorage", gPlayer[playerid][pUserId], gPlayer[playerid][pCharId], 0, 0, summary);

    if (IsPlayerConnected(playerid) && gInvPlayer[playerid][invSessionSeq] == seq)
    {
        new msg[128];
        format(msg, sizeof(msg), "Loker #%d '%s' berhasil dibuat.", newId, label);
        Hud_Notify(playerid, "success", "Admin Loker", msg, 4000);
    }
    return 1;
}

CMD:delstorage(playerid, const params[])
{
    if (!Econ_HasAdminLevel(playerid, 4))
    {
        Hud_Notify(playerid, "error", "Akses Ditolak", "Perintah ini khusus Admin (level 4+) atau RCON.", 3800);
        return 1;
    }
    new storageId;
    if (sscanf(params, "i", storageId) || storageId <= 0)
    {
        Hud_Notify(playerid, "info", "Penggunaan /delstorage", "/delstorage [storage_id]", 4000);
        return 1;
    }
    new idx = Storage_FindIndexByDbId(storageId);
    if (idx == -1)
    {
        Hud_Notify(playerid, "error", "Admin Loker", "Loker stasioner dengan ID tersebut tidak ditemukan.", 3800);
        return 1;
    }

    new q[320];
    mysql_format(gDbHandle, q, sizeof(q), "DELETE FROM storages WHERE id=%d AND owner_type='shared_locker' AND NOT EXISTS (SELECT 1 FROM locker_rentals WHERE locker_id=%d) AND NOT EXISTS (SELECT 1 FROM storage_items WHERE storage_id=%d)", storageId, storageId, storageId);
    mysql_tquery(gDbHandle, q, "OnLockerDeleted", "iii", playerid, gInvPlayer[playerid][invSessionSeq], storageId);
    return 1;
}

forward OnLockerDeleted(playerid, seq, storageId);
public OnLockerDeleted(playerid, seq, storageId)
{
    new idx = Storage_FindIndexByDbId(storageId);
    if (idx < 0) return 1;
    new bool:online = IsPlayerConnected(playerid) && gInvPlayer[playerid][invSessionSeq] == seq;
    if (cache_affected_rows() != 1)
    {
        if (online) Hud_Notify(playerid, "error", "Loker", "Lokasi tidak dapat dihapus bila pernah disewa.", 3500);
        return 1;
    }
    for (new c = 0; c < gConnectedCount; c++)
    {
        new p = gConnectedPlayers[c];
        if (gInvPlayer[p][invOpenStorageAnchorIdx] == idx)
        {
            Storage_CloseForPlayer(p);
            CefBridge_CloseInventory(p);
        }
    }
    if (IsValidDynamicObject(gStorages[idx][stObjId]))
    {
        DestroyDynamicObject(gStorages[idx][stObjId]);
    }
    if (gStorages[idx][stLabelId] != Text3D:INVALID_STREAMER_ID && gStorages[idx][stLabelId] != Text3D:0)
    {
        DestroyDynamic3DTextLabel(gStorages[idx][stLabelId]);
    }
    gStorages[idx][stActive] = false;
    gStorages[idx][stDbId] = 0;
    gStorages[idx][stObjId] = STREAMER_TAG_OBJECT:INVALID_STREAMER_ID;
    gStorages[idx][stLabelId] = Text3D:0;

    if (!online) return 1;
    new summary[128], msg[128];
    format(summary, sizeof(summary), "Menghapus loker #%d", storageId);
    Db_AuditLog("admin", "delstorage", gPlayer[playerid][pUserId], gPlayer[playerid][pCharId], 0, 0, summary);
    format(msg, sizeof(msg), "Loker #%d telah dihapus.", storageId);
    Hud_Notify(playerid, "success", "Admin Loker", msg, 4000);
    return 1;
}

CMD:gotostorage(playerid, const params[])
{
    if (!Econ_HasAdminLevel(playerid, 2))
    {
        Hud_Notify(playerid, "error", "Akses Ditolak", "Perintah ini khusus Admin (level 2+) atau RCON.", 3800);
        return 1;
    }
    new storageId;
    if (sscanf(params, "i", storageId) || storageId <= 0)
    {
        Hud_Notify(playerid, "info", "Penggunaan /gotostorage", "/gotostorage [storage_id]", 4000);
        return 1;
    }
    new idx = Storage_FindIndexByDbId(storageId);
    if (idx == -1)
    {
        Hud_Notify(playerid, "error", "Admin Loker", "Loker stasioner dengan ID tersebut tidak ditemukan.", 3800);
        return 1;
    }
    SetPlayerInterior(playerid, gStorages[idx][stInterior]);
    SetPlayerVirtualWorld(playerid, gStorages[idx][stVirtualWorld]);
    SetPlayerPos(playerid, gStorages[idx][stPosX] + 1.0, gStorages[idx][stPosY], gStorages[idx][stPosZ] + 0.3);

    new summary[128], msg[128];
    format(summary, sizeof(summary), "Teleport ke loker #%d (%s)", storageId, gStorages[idx][stLabel]);
    Db_AuditLog("admin", "gotostorage", gPlayer[playerid][pUserId], gPlayer[playerid][pCharId], 0, 0, summary);
    format(msg, sizeof(msg), "Berpindah ke Loker #%d (%s).", storageId, gStorages[idx][stLabel]);
    Hud_Notify(playerid, "success", "Admin Loker", msg, 3800);
    return 1;
}
