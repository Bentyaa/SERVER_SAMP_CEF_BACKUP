#if defined _SRC_INVENTORY_DROP_SYSTEM_INC
    #endinput
#endif
#define _SRC_INVENTORY_DROP_SYSTEM_INC

// Sistem Drop & Pickup Item Dunia (dropped_items):
//   - 1 sumber waktu mutlak = jam database MariaDB (NOW() / expires_at DATETIME), BUKAN GetTickCount!
//   - Batas drop per karakter (INV_MAX_DROPS_PER_CHAR = 50) + batas global (INV_MAX_DROPPED = 256).
//   - Kunci 2 lapis anti-race pickup (dropClaiming + InnoDB FOR UPDATE + DELETE bersyarat).
//   - Semua buffer query multi-statement memakai static q[...], 0 %s, 0 ON DUPLICATE KEY UPDATE.

enum E_DROPPED_ITEM
{
    bool:dActive,
    dDbId,
    dSlot,
    dItemId,
    dQty,
    dDroppedByCharId,
    Float:dPosX,
    Float:dPosY,
    Float:dPosZ,
    dInterior,
    dVirtualWorld,
    dObjectId,
    Text3D:dLabelId,
    bool:dClaiming
};

new gDropped[INV_MAX_DROPPED][E_DROPPED_ITEM];
new gDropCleanupTimer = -1;

stock Drop_FindFreeSlot()
{
    for (new i = 0; i < INV_MAX_DROPPED; i++)
    {
        if (!gDropped[i][dActive])
        {
            return i;
        }
    }
    return -1;
}

stock Drop_FindIndexByDbId(dropId)
{
    if (dropId <= 0)
    {
        return -1;
    }
    for (new i = 0; i < INV_MAX_DROPPED; i++)
    {
        if (gDropped[i][dActive] && gDropped[i][dDbId] == dropId)
        {
            return i;
        }
    }
    return -1;
}

stock Drop_ClearIndex(idx)
{
    if (idx < 0 || idx >= INV_MAX_DROPPED)
    {
        return;
    }
    if (gDropped[idx][dActive])
    {
        if (gDropped[idx][dObjectId] != INVALID_STREAMER_ID && gDropped[idx][dObjectId] != 0)
        {
            DestroyDynamicObject(gDropped[idx][dObjectId]);
        }
        if (gDropped[idx][dLabelId] != Text3D:INVALID_STREAMER_ID && gDropped[idx][dLabelId] != Text3D:0)
        {
            DestroyDynamic3DTextLabel(gDropped[idx][dLabelId]);
        }
    }
    gDropped[idx][dActive] = false;
    gDropped[idx][dDbId] = 0;
    gDropped[idx][dItemId] = 0;
    gDropped[idx][dQty] = 0;
    gDropped[idx][dDroppedByCharId] = 0;
    gDropped[idx][dObjectId] = 0;
    gDropped[idx][dLabelId] = Text3D:0;
    gDropped[idx][dClaiming] = false;
}

stock Drop_DestroyAll()
{
    if (gDropCleanupTimer != -1)
    {
        KillTimer(gDropCleanupTimer);
        gDropCleanupTimer = -1;
    }
    for (new i = 0; i < INV_MAX_DROPPED; i++)
    {
        Drop_ClearIndex(i);
    }
}

stock Drop_SpawnVisual(dropId, itemId, qty, droppedByCharId, Float:x, Float:y, Float:z, interior, vw, pos)
{
    if (Drop_FindIndexByDbId(dropId) != -1)
    {
        return 1;
    }
    new idx = Drop_FindFreeSlot();
    if (idx == -1)
    {
        return 0;
    }
    if (itemId <= 0 || itemId >= INV_MAX_CATALOG || !gItemCatalog[itemId][eItemExists])
    {
        return 0;
    }

    new model = gItemCatalog[itemId][eItemWorldModel];
    new label[112];
    format(label, sizeof(label), "{E7C48B}%s {FFFFFF}(x%d)\n{CBD5E1}Ketik /ambil atau buka /tas", gItemCatalog[itemId][eItemName], qty);

    gDropped[idx][dActive] = true;
    gDropped[idx][dSlot] = pos;
    gDropped[idx][dDbId] = dropId;
    gDropped[idx][dItemId] = itemId;
    gDropped[idx][dQty] = qty;
    gDropped[idx][dDroppedByCharId] = droppedByCharId;
    gDropped[idx][dPosX] = x;
    gDropped[idx][dPosY] = y;
    gDropped[idx][dPosZ] = z;
    gDropped[idx][dInterior] = interior;
    gDropped[idx][dVirtualWorld] = vw;
    gDropped[idx][dClaiming] = false;
    gDropped[idx][dObjectId] = CreateDynamicObject(model, x, y, z - 0.85, 0.0, 0.0, 0.0, vw, interior, -1, 45.0);
    gDropped[idx][dLabelId] = CreateDynamic3DTextLabel(label, 0xE7C48BFF, x, y, z - 0.35, 8.0, INVALID_PLAYER_ID, INVALID_VEHICLE_ID, 1, vw, interior);
    return 1;
}

// Startup: bersihkan drop kedaluwarsa & muat drop aktif menurut jam DB MariaDB (NOW())
forward Drop_InitFromDb();
public Drop_InitFromDb()
{
    Drop_DestroyAll();
    if (!Db_IsConnected())
    {
        return 0;
    }

    mysql_tquery(gDbHandle, "DELETE FROM dropped_items WHERE expires_at <= NOW()", "OnDropStartupPurgeDone", "");
    gDropCleanupTimer = SetTimer("OnDropCleanupTick", INV_DROP_CLEANUP_MS, true);
    return 1;
}

forward OnDropStartupPurgeDone();
public OnDropStartupPurgeDone()
{
    if (!Db_IsConnected())
    {
        return 1;
    }
    new q[256];
    mysql_format(
        gDbHandle, q, sizeof(q),
        "SELECT id, slot_index, item_id, quantity, COALESCE(dropped_by_char_id, 0) AS by_char, pos_x, pos_y, pos_z, interior, virtual_world FROM dropped_items WHERE expires_at > NOW() ORDER BY id ASC LIMIT %d",
        INV_MAX_DROPPED
    );
    mysql_tquery(gDbHandle, q, "OnDropStartupLoaded", "");
    return 1;
}

forward OnDropStartupLoaded();
public OnDropStartupLoaded()
{
    new rows = cache_num_rows();
    new spawned = 0;
    for (new r = 0; r < rows; r++)
    {
        new dropId = 0, itemId = 0, qty = 0, byChar = 0, interior = 0, vw = 0;
        new Float:x = 0.0, Float:y = 0.0, Float:z = 0.0;
        cache_get_value_name_int(r, "id", dropId);
        cache_get_value_name_int(r, "item_id", itemId);
        cache_get_value_name_int(r, "quantity", qty);
        cache_get_value_name_int(r, "by_char", byChar);
        cache_get_value_name_float(r, "pos_x", x);
        cache_get_value_name_float(r, "pos_y", y);
        cache_get_value_name_float(r, "pos_z", z);
        cache_get_value_name_int(r, "interior", interior);
        cache_get_value_name_int(r, "virtual_world", vw);

        new pos;
        cache_get_value_name_int(r, "slot_index", pos);
        if (Drop_SpawnVisual(dropId, itemId, qty, byChar, x, y, z, interior, vw, pos))
        {
            spawned++;
        }
    }
    printf("[INV][DROP] Dimuat %d drop aktif dari MariaDB (berdasarkan expires_at > NOW()).", spawned);
    return 1;
}

// Pembersihan berkala setiap 60 detik berbasis SATU SUMBER WAKTU DB (NOW())
forward OnDropCleanupTick();
public OnDropCleanupTick()
{
    if (!Db_IsConnected())
    {
        return 1;
    }
    mysql_tquery(
        gDbHandle,
        "SELECT id FROM dropped_items WHERE expires_at <= NOW() ORDER BY id ASC LIMIT 64",
        "OnDropExpiredIdsFetched", ""
    );
    return 1;
}

forward OnDropExpiredIdsFetched();
public OnDropExpiredIdsFetched()
{
    if (!Db_IsConnected())
    {
        return 1;
    }
    new rows = cache_num_rows();
    if (rows <= 0)
    {
        return 1;
    }
    new q[128];
    for (new r = 0; r < rows; r++)
    {
        new dropId = 0;
        cache_get_value_name_int(r, "id", dropId);
        if (dropId <= 0)
        {
            continue;
        }
        new idx = Drop_FindIndexByDbId(dropId);
        if (idx != -1 && gDropped[idx][dClaiming])
        {
            continue; // Sedang diklaim pickup, lewati siklus ini
        }
        if (idx != -1)
        {
            Drop_ClearIndex(idx);
        }
        mysql_format(gDbHandle, q, sizeof(q), "DELETE FROM dropped_items WHERE id=%d AND expires_at <= NOW()", dropId);
        mysql_tquery(gDbHandle, q);
    }
    return 1;
}

public Drop_SendNearbyToCef(playerid)
{
    if (!IsPlayerConnected(playerid) || !gPlayer[playerid][pInvOpen])
    {
        return 0;
    }

    new Float:px, Float:py, Float:pz;
    GetPlayerPos(playerid, px, py, pz);
    new pint = GetPlayerInterior(playerid);
    new pvw = GetPlayerVirtualWorld(playerid);

    static payload[2048];
    new entry[96];
    payload[0] = '\0';

    for (new i = 0; i < INV_MAX_DROPPED; i++)
    {
        if (!gDropped[i][dActive] || gDropped[i][dClaiming])
        {
            continue;
        }
        if (gDropped[i][dInterior] != pint || gDropped[i][dVirtualWorld] != pvw)
        {
            continue;
        }
        new Float:dx = px - gDropped[i][dPosX];
        new Float:dy = py - gDropped[i][dPosY];
        new Float:dz = pz - gDropped[i][dPosZ];
        new Float:dist = floatsqroot(dx * dx + dy * dy + dz * dz);
        if (dist <= INV_INTERACT_RANGE)
        {
            new distCm = floatround(dist * 100.0);
            format(entry, sizeof(entry), "%s%d~%d~%d~%d~%d",
                payload[0] == '\0' ? "" : "|",
                gDropped[i][dDbId], gDropped[i][dItemId], gDropped[i][dQty], distCm, gDropped[i][dSlot]
            );
            strcat(payload, entry, sizeof(payload));
        }
    }

    CEF_EmitEvent(playerid, BROWSER_ID_INVENTORY, "inv:nearby_drops", CEF_STR(payload));
    return 1;
}

stock Drop_RefreshNearbyViewers(Float:x, Float:y, Float:z, interior, vw)
{
    for (new idx = 0; idx < gConnectedCount; idx++)
    {
        new i = gConnectedPlayers[idx];
        if (!IsPlayerConnected(i) || !gPlayer[i][pLoggedIn] || !gPlayer[i][pInvOpen])
        {
            continue;
        }
        if (GetPlayerInterior(i) != interior || GetPlayerVirtualWorld(i) != vw)
        {
            continue;
        }
        if (IsPlayerInRangeOfPoint(i, INV_INTERACT_RANGE + 1.5, x, y, z))
        {
            Drop_SendNearbyToCef(i);
        }
    }
}

// =========================================================================
// Read only the two affected world IDs on the same transaction connection.
stock Econ_QueueGround(playerid, fromBag, src, dst, itemId, amount)
{
    if (dst < -1 || dst >= 50 || amount <= 0 || amount > INV_MAX_SLOT_QTY) return 0;
    new Float:x, Float:y, Float:z;
    GetPlayerPos(playerid, x, y, z);
    new cid = gPlayer[playerid][pCharId], MySQL:tx = Econ_GetTxHandle();
    new q[768];
    mysql_format(tx, q, sizeof(q),
        "ROLLBACK;CALL Econ_MoveGround(%d,%d,%d,%d,%d,%d,%f,%f,%f,%d,%d,%d,@ok,@other);" \
        "SELECT @ok AS ok,t.did,d.item_id,d.quantity,d.slot_index,COALESCE(d.dropped_by_char_id,0) AS by_char,d.pos_x,d.pos_y,d.pos_z,d.interior,d.virtual_world " \
        "FROM (SELECT %d AS did UNION SELECT @other) t LEFT JOIN dropped_items d ON d.id=t.did ORDER BY d.id IS NULL DESC;",
        cid, fromBag, src, dst, itemId, amount, x, y, z, GetPlayerInterior(playerid), GetPlayerVirtualWorld(playerid), INV_DROP_EXPIRE_MIN,
        fromBag ? 0 : src);
    gInvPlayer[playerid][invTxBusy] = true;
    mysql_tquery(tx, q, "OnGroundMoved", "iiii", cid, fromBag, Econ_TxTrackStart(), gInvPlayer[playerid][invSessionSeq]);
    return 1;
}

forward OnGroundMoved(cid, fromBag, tick, seq);
public OnGroundMoved(cid, fromBag, tick, seq)
{
    Econ_TxTrackEnd("OnGroundMoved", tick);
    new pid = Econ_FindOnlineByCharId(cid), ok;
    if (Econ_AssertResultSet("OnGroundMoved", 3)) cache_get_value_name_int(0, "ok", ok);
    if (ok)
    {
        new rows = cache_num_rows();
        for (new r = 0; r < rows; r++)
        {
            new did, item, qty, owner, interior, vw, pos, Float:x, Float:y, Float:z;
            cache_get_value_name_int(r, "did", did);
            if (did <= 0) continue;
            new idx = Drop_FindIndexByDbId(did);
            if (idx != -1)
            {
                x = gDropped[idx][dPosX]; y = gDropped[idx][dPosY]; z = gDropped[idx][dPosZ];
                interior = gDropped[idx][dInterior]; vw = gDropped[idx][dVirtualWorld];
                Drop_ClearIndex(idx);
                Drop_RefreshNearbyViewers(x,y,z,interior,vw);
            }
            new bool:absent;
            cache_is_value_name_null(r, "item_id", absent);
            if (absent) continue;
            cache_get_value_name_int(r, "item_id", item);
            cache_get_value_name_int(r, "quantity", qty);
            cache_get_value_name_int(r, "slot_index", pos);
            cache_get_value_name_int(r, "by_char", owner);
            cache_get_value_name_float(r, "pos_x", x);
            cache_get_value_name_float(r, "pos_y", y);
            cache_get_value_name_float(r, "pos_z", z);
            cache_get_value_name_int(r, "interior", interior);
            cache_get_value_name_int(r, "virtual_world", vw);
            Drop_SpawnVisual(did,item,qty,owner,x,y,z,interior,vw,pos);
            Drop_RefreshNearbyViewers(x,y,z,interior,vw);
        }
    }
    if (pid != INVALID_PLAYER_ID && gInvPlayer[pid][invSessionSeq] == seq)
    {
        gInvPlayer[pid][invTxBusy] = false;
        if (fromBag) Inv_LoadFromDb(pid);
        if (!ok) Inv_SendFeedback(pid, false, "Slot tanah berubah, penuh, atau di luar jangkauan.");
    }
    return 1;
}

stock bool:Drop_ExecuteDrop(playerid, slot, amount, dst)
{
    if (!IsPlayerConnected(playerid) || !gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pCharId] <= 0)
    {
        return false;
    }
    if (gPlayer[playerid][pKnockedDown])
    {
        Inv_SendFeedback(playerid, false, "Tidak dapat membuang item saat pingsan.");
        return false;
    }
    if (IsPlayerInAnyVehicle(playerid))
    {
        Inv_SendFeedback(playerid, false, "Keluar dari kendaraan terlebih dahulu untuk menjatuhkan item.");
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
    if (nowTick - gInvPlayer[playerid][invLastDropTick] < INV_DROP_COOLDOWN_MS)
    {
        Inv_SendFeedback(playerid, false, "Terlalu cepat menjatuhkan item. Tunggu sesaat.");
        return false;
    }

    if (slot < 0 || slot >= INV_MAX_SLOTS || amount < 1 || amount > INV_MAX_SLOT_QTY)
    {
        Inv_SendFeedback(playerid, false, "Permintaan buang item tidak valid.");
        return false;
    }

    new itemId = gPlayerInv[playerid][slot][invItemId];
    new qty = gPlayerInv[playerid][slot][invQty];
    if (itemId <= 0 || itemId >= INV_MAX_CATALOG || !gItemCatalog[itemId][eItemExists] || qty < amount)
    {
        Inv_SendFeedback(playerid, false, "Slot kosong atau jumlah item tidak mencukupi.");
        Inv_LoadFromDb(playerid);
        return false;
    }
    if (!gItemCatalog[itemId][eItemDroppable])
    {
        Inv_SendFeedback(playerid, false, "Item ini tidak dapat dijatuhkan ke tanah.");
        return false;
    }
    gInvPlayer[playerid][invLastDropTick] = nowTick;
    return Econ_QueueGround(playerid, 1, slot, dst, itemId, amount) != 0;
}

// Eksekusi Pickup Atomik Anti-Race (INV_RS_PICKUP = 24, 0 ON DUPLICATE KEY)
// =========================================================================
stock bool:Drop_ExecutePickup(playerid, dropId, dst = -1, amount = 0)
{
    if (!IsPlayerConnected(playerid) || !gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pCharId] <= 0)
    {
        return false;
    }
    if (gPlayer[playerid][pKnockedDown])
    {
        Inv_SendFeedback(playerid, false, "Tidak dapat mengambil item saat pingsan.");
        return false;
    }
    if (IsPlayerInAnyVehicle(playerid))
    {
        Inv_SendFeedback(playerid, false, "Keluar dari kendaraan untuk mengambil item.");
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

    new idx = Drop_FindIndexByDbId(dropId);
    if (idx == -1 || !gDropped[idx][dActive])
    {
        Inv_SendFeedback(playerid, false, "Item sudah tidak ada di tanah.");
        Drop_SendNearbyToCef(playerid);
        return false;
    }
    if (gDropped[idx][dClaiming])
    {
        Inv_SendFeedback(playerid, false, "Item sedang diambil pemain lain.");
        return false;
    }
    if (GetPlayerInterior(playerid) != gDropped[idx][dInterior] || GetPlayerVirtualWorld(playerid) != gDropped[idx][dVirtualWorld])
    {
        Inv_SendFeedback(playerid, false, "Anda tidak berada di ruangan yang sama dengan item tersebut.");
        return false;
    }
    if (!IsPlayerInRangeOfPoint(playerid, INV_INTERACT_RANGE, gDropped[idx][dPosX], gDropped[idx][dPosY], gDropped[idx][dPosZ]))
    {
        Inv_SendFeedback(playerid, false, "Anda terlalu jauh dari item (maks 2.5 meter).");
        Drop_SendNearbyToCef(playerid);
        return false;
    }

    new itemId = gDropped[idx][dItemId];
    new qty = gDropped[idx][dQty];
    if (amount < 0 || amount > qty || dst < -1 || dst >= INV_MAX_SLOTS) return false;
    if (amount > 0) qty = amount;
    if (itemId <= 0 || itemId >= INV_MAX_CATALOG || !gItemCatalog[itemId][eItemExists])
    {
        Inv_SendFeedback(playerid, false, "Item tidak dikenal.");
        return false;
    }
    if (Inv_CalcPlayerWeight(playerid) + (qty * gItemCatalog[itemId][eItemWeightGram]) > INV_MAX_WEIGHT_GRAM)
    {
        Inv_SendFeedback(playerid, false, "Tas Anda terlalu berat (batas 85,00 kg).");
        return false;
    }
    new dstSlot = dst < 0 ? Inv_PickBestSlotForItem(playerid, itemId, qty) : dst;
    if (dstSlot == -1)
    {
        Inv_SendFeedback(playerid, false, "Tas penuh atau tumpukan slot sudah maksimal.");
        return false;
    }

    new charId = gPlayer[playerid][pCharId];
    new userId = gPlayer[playerid][pUserId];
    new seq = gInvPlayer[playerid][invSessionSeq];
    new summary[128];
    format(summary, sizeof(summary), "Pickup drop #%d item #%d (%s) x%d -> slot %d",
        dropId, itemId, gItemCatalog[itemId][eItemName], qty, dstSlot);

    // Kunci Lapis 1 (memori) sebelum Lapis 2 (InnoDB FOR UPDATE)
    gDropped[idx][dClaiming] = true;
    gInvPlayer[playerid][invTxBusy] = true;
    new enqueueTick = Econ_TxTrackStart();

    static q[4096];
    new MySQL:tx = Econ_GetTxHandle();
    mysql_format(tx, q, sizeof(q),
        "ROLLBACK;START TRANSACTION;" \
        "SET @now_ts=NOW(),@char_lock=NULL,@d_item=NULL,@d_qty=0,@item_weight=0,@max_stack=0,@cur_weight=0,@dst_item=NULL,@dst_qty=0,@can_fit=0,@del_ok=0,@ins_ok=0,@upd_ok=0,@ok=0,@reason=0;" \
        "SELECT id INTO @char_lock FROM characters WHERE id=%d FOR UPDATE;" \
        "SELECT d.item_id,d.quantity,i.weight_gram,i.max_stack INTO @d_item,@d_qty,@item_weight,@max_stack FROM dropped_items d JOIN items i ON i.id=d.item_id WHERE d.id=%d AND d.expires_at>@now_ts FOR UPDATE;" \
        "SELECT COALESCE(SUM(ci.quantity*it.weight_gram),0) INTO @cur_weight FROM character_inventory ci JOIN items it ON it.id=ci.item_id WHERE ci.character_id=%d FOR UPDATE;" \
        "SELECT item_id,quantity INTO @dst_item,@dst_qty FROM character_inventory WHERE character_id=%d AND slot=%d FOR UPDATE;" \
        "SET @remaining=CAST(@d_qty AS SIGNED)-%d;SET @d_qty=%d;SET @can_fit=IF((@d_item<>112 OR (SELECT cash FROM characters WHERE id=@char_lock)+@d_qty<=1000000000) AND @d_item=%d AND @remaining>=0 AND @d_qty>=1 AND %d>=0 AND %d<%d AND (@cur_weight+(@d_qty*@item_weight))<=%d AND ((@dst_item IS NULL AND @d_qty<=LEAST(@max_stack,1000000000)) OR (@dst_item=@d_item AND (@dst_qty+@d_qty)<=LEAST(@max_stack,1000000000))),1,0);" \
        "SET @reason=IF(@can_fit=1,0,IF(@d_item IS NULL OR @d_qty<1,1,IF((@cur_weight+(@d_qty*@item_weight))>%d,2,3)));" \
        "DELETE FROM dropped_items WHERE id=%d AND item_id=@d_item AND quantity=@d_qty AND expires_at>@now_ts AND @can_fit=1;" \
        "SET @del_ok=ROW_COUNT();" \
        "UPDATE dropped_items SET quantity=@remaining WHERE id=%d AND item_id=@d_item AND quantity=@remaining+@d_qty AND @remaining>0 AND @can_fit=1;" \
        "SET @del_ok=@del_ok+ROW_COUNT();" \
        "INSERT INTO character_inventory (character_id,slot,item_id,quantity) SELECT %d,%d,@d_item,@d_qty FROM DUAL WHERE @del_ok=1 AND @dst_item IS NULL AND @d_item IS NOT NULL AND @d_qty>=1 AND @d_qty<=LEAST(@max_stack,1000000000);" \
        "SET @ins_ok=ROW_COUNT();" \
        "UPDATE character_inventory SET quantity=quantity+@d_qty WHERE character_id=%d AND slot=%d AND item_id=@d_item AND quantity=@dst_qty AND @del_ok=1 AND @ins_ok=0 AND @dst_item=@d_item AND (quantity+@d_qty)<=LEAST(@max_stack,1000000000);" \
        "SET @upd_ok=ROW_COUNT();" \
        "SET @ok=IF(@del_ok=1 AND (@ins_ok+@upd_ok)=1,1,0);" \
        "CALL Econ_InventoryCash(@char_lock,@d_qty,0,@d_item,@ok);" \
        "INSERT INTO audit_logs (category,action,actor_user_id,actor_char_id,target_user_id,target_char_id,summary) SELECT 'inventory','pickup',NULLIF(%d,0),%d,NULL,NULL,'%e' FROM DUAL WHERE @ok=1;" \
        "COMMIT;" \
        "SELECT @ok AS ok,@reason AS reason,COALESCE(@d_item,0) AS item_id,@d_qty AS qty,@remaining AS remaining;",
        charId, dropId, charId, charId, dstSlot,
        qty, qty, itemId, dstSlot, dstSlot, INV_MAX_SLOTS, INV_MAX_WEIGHT_GRAM, INV_MAX_WEIGHT_GRAM,
        dropId, dropId,
        charId, dstSlot,
        charId, dstSlot,
        userId, charId, summary
    );

    mysql_tquery(tx, q, "OnPickupTxDone", "iiiii", charId, playerid, seq, enqueueTick, dropId);
    return true;
}

forward OnPickupTxDone(charId, origPid, seq, enqueueTick, dropId);
public OnPickupTxDone(charId, origPid, seq, enqueueTick, dropId)
{
    Econ_TxTrackEnd("OnPickupTxDone", enqueueTick);
    new idx = Drop_FindIndexByDbId(dropId);

    if (!Econ_AssertResultSet("OnPickupTxDone", INV_RS_PICKUP))
    {
        if (idx != -1)
        {
            gDropped[idx][dClaiming] = false;
        }
        Inv_IssueRollback(origPid, seq, "Gagal mengambil item karena kesalahan database.");
        return 1;
    }

    new ok = 0, reason = 0, itemId = 0, qty = 0;
    cache_get_value_name_int(0, "ok", ok);
    cache_get_value_name_int(0, "reason", reason);
    cache_get_value_name_int(0, "item_id", itemId);
    cache_get_value_name_int(0, "qty", qty);

    new livePid = Econ_FindOnlineByCharId(charId);
    if (origPid != INVALID_PLAYER_ID && IsPlayerConnected(origPid) && gInvPlayer[origPid][invSessionSeq] == seq)
    {
        gInvPlayer[origPid][invTxBusy] = false;
    }
    if (livePid != INVALID_PLAYER_ID)
    {
        gInvPlayer[livePid][invTxBusy] = false;
    }

    if (ok == 1)
    {
        new Float:rx = 0.0, Float:ry = 0.0, Float:rz = 0.0, rint = 0, rvw = 0;
        if (idx != -1)
        {
            rx = gDropped[idx][dPosX];
            ry = gDropped[idx][dPosY];
            rz = gDropped[idx][dPosZ];
            rint = gDropped[idx][dInterior];
            rvw = gDropped[idx][dVirtualWorld];
            new remaining;
            cache_get_value_name_int(0, "remaining", remaining);
            if (remaining > 0)
            {
                gDropped[idx][dQty] = remaining;
                gDropped[idx][dClaiming] = false;
                new label[144];
                format(label, sizeof(label), "{E7C48B}%s {FFFFFF}(x%d)\n{CBD5E1}Ketik /ambil atau buka /tas", gItemCatalog[itemId][eItemName], remaining);
                UpdateDynamic3DTextLabelText(gDropped[idx][dLabelId], 0xE7C48BFF, label);
            }
            else Drop_ClearIndex(idx);
            Drop_RefreshNearbyViewers(rx, ry, rz, rint, rvw);
        }

        if (livePid != INVALID_PLAYER_ID)
        {
            new msg[96];
            if (itemId > 0 && itemId < INV_MAX_CATALOG && gItemCatalog[itemId][eItemExists])
            {
                format(msg, sizeof(msg), "Mengambil %dx %s.", qty, gItemCatalog[itemId][eItemName]);
            }
            else
            {
                format(msg, sizeof(msg), "Berhasil mengambil %dx item.", qty);
            }
            Inv_SendFeedback(livePid, true, msg);
            Hud_SendToast(livePid, "success", "Item Diambil", msg, 3200);
            Inv_LoadFromDb(livePid);
        }
    }
    else
    {
        if (reason == 1)
        {
            // Sudah diambil pemain lain atau kedaluwarsa di DB
            if (idx != -1)
            {
                new Float:rx = gDropped[idx][dPosX], Float:ry = gDropped[idx][dPosY], Float:rz = gDropped[idx][dPosZ];
                new rint = gDropped[idx][dInterior], rvw = gDropped[idx][dVirtualWorld];
                Drop_ClearIndex(idx);
                Drop_RefreshNearbyViewers(rx, ry, rz, rint, rvw);
            }
            if (livePid != INVALID_PLAYER_ID)
            {
                Inv_SendFeedback(livePid, false, "Item sudah diambil pemain lain atau telah kedaluwarsa.");
            }
        }
        else
        {
            if (idx != -1)
            {
                gDropped[idx][dClaiming] = false;
            }
            if (livePid != INVALID_PLAYER_ID)
            {
                if (reason == 2)
                {
                    Inv_SendFeedback(livePid, false, "Tas Anda terlalu berat untuk membawa item ini.");
                }
                else
                {
                    Inv_SendFeedback(livePid, false, "Slot tujuan penuh atau berubah. Memuat ulang isi tas...");
                }
                Inv_LoadFromDb(livePid);
            }
        }
    }
    return 1;
}

CMD:ambil(playerid, const params[])
{
    #pragma unused params
    if (!gPlayer[playerid][pLoggedIn])
    {
        Hud_Notify(playerid, "error", "Ambil Item", "Anda harus masuk terlebih dahulu.", 3800);
        return 1;
    }

    new Float:px, Float:py, Float:pz;
    GetPlayerPos(playerid, px, py, pz);
    new pint = GetPlayerInterior(playerid);
    new pvw = GetPlayerVirtualWorld(playerid);

    new bestDropId = 0;
    new Float:bestDist = INV_INTERACT_RANGE + 0.01;
    for (new i = 0; i < INV_MAX_DROPPED; i++)
    {
        if (!gDropped[i][dActive] || gDropped[i][dClaiming])
        {
            continue;
        }
        if (gDropped[i][dInterior] != pint || gDropped[i][dVirtualWorld] != pvw)
        {
            continue;
        }
        new Float:dx = px - gDropped[i][dPosX];
        new Float:dy = py - gDropped[i][dPosY];
        new Float:dz = pz - gDropped[i][dPosZ];
        new Float:dist = floatsqroot(dx * dx + dy * dy + dz * dz);
        if (dist < bestDist)
        {
            bestDist = dist;
            bestDropId = gDropped[i][dDbId];
        }
    }

    if (bestDropId <= 0)
    {
        Hud_Notify(playerid, "warning", "Ambil Item", "Tidak ada item jatuh dalam jarak 2.5 meter.", 3800);
        return 1;
    }

    Drop_ExecutePickup(playerid, bestDropId);
    return 1;
}
alias:ambil("pickup")
