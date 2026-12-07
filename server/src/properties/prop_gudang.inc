#if defined _SRC_PROPERTIES_GUDANG_INC
    #endinput
#endif
#define _SRC_PROPERTIES_GUDANG_INC

// Modul Gudang Sewa (`gudangs` — 2 unit seeded Willowfield & Fort Carson di 016_properties_core.sql):
//   - Akses langsung di gerbang/rolling door eksterior tanpa teleport interior (0 objek keypad 2886, 0 loker 19918).
//   - Penyewa membuka langsung Inventory 2-kolom penyimpanan gudang (owner_type='gudang', 30 slot / 300 kg) dari gerbang luar.
//   - Transaksi sewa/perpanjangan 30 hari via Econ_Charge & jam DB (DATE_ADD / TIMESTAMPDIFF).

forward OnPropGudangsLoaded();
forward OnPropGudangCreated(playerid, seq, const gName[], price, Float:px, Float:py, Float:pz, extInt, extVw);

stock PropGudang_DestroySlotVisuals(idx)
{
    if (idx < 0 || idx >= PROP_MAX_GUDANGS) return;
    if (IsValidDynamic3DTextLabel(gPropGudangs[idx][pgdExtLabel])) DestroyDynamic3DTextLabel(gPropGudangs[idx][pgdExtLabel]);
    gPropGudangs[idx][pgdExtLabel] = STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID;
}

stock PropGudang_DestroyAll()
{
    for (new i = 0; i < PROP_MAX_GUDANGS; i++)
    {
        PropGudang_DestroySlotVisuals(i);
        gPropGudangs[i][pgdActive] = false;
        gPropGudangs[i][pgdDbId] = 0;
        gPropGudangs[i][pgdOwnerCharId] = 0;
        gPropGudangs[i][pgdOwnerName][0] = '\0';
        gPropGudangs[i][pgdRentRemSec] = 0;
        gPropGudangs[i][pgdTxLocked] = false;
    }
    gPropGudangCount = 0;
}

stock PropGudang_FindByDbId(dbId)
{
    if (dbId <= 0) return -1;
    for (new i = 0; i < PROP_MAX_GUDANGS; i++)
    {
        if (gPropGudangs[i][pgdActive] && gPropGudangs[i][pgdDbId] == dbId) return i;
    }
    return -1;
}

stock PropGudang_FindFreeSlot()
{
    for (new i = 0; i < PROP_MAX_GUDANGS; i++)
    {
        if (!gPropGudangs[i][pgdActive]) return i;
    }
    return -1;
}

stock PropGudang_CountOwnedByChar(charId)
{
    if (charId <= 0) return 0;
    new cnt = 0;
    for (new i = 0; i < PROP_MAX_GUDANGS; i++)
    {
        if (gPropGudangs[i][pgdActive] && gPropGudangs[i][pgdOwnerCharId] == charId) cnt++;
    }
    return cnt;
}

stock PropGudang_RefreshVisuals(idx)
{
    if (idx < 0 || idx >= PROP_MAX_GUDANGS) return;
    PropGudang_DestroySlotVisuals(idx);
    if (!gPropGudangs[idx][pgdActive]) return;

    // Label 3D bersih di gerbang/rolling door luar gudang (0 objek keypad, 0 interior teleport)
    new lbl[192];
    if (gPropGudangs[idx][pgdOwnerCharId] <= 0)
    {
        format(lbl, sizeof(lbl), "{F59E0B}[GUDANG #%d · TERSEDIA]\n{FFFFFF}%s\n{4ADE80}Sewa: $%d / 30 hari (30 Slot / 300 kg)",
            gPropGudangs[idx][pgdDbId], gPropGudangs[idx][pgdName], gPropGudangs[idx][pgdRentPrice]);
    }
    else
    {
        format(lbl, sizeof(lbl), "{F59E0B}[GUDANG #%d · DISEWA]\n{FFFFFF}%s\n{CBD5E1}Penyewa: %s (30 Slot / 300 kg)",
            gPropGudangs[idx][pgdDbId],
            gPropGudangs[idx][pgdName],
            gPropGudangs[idx][pgdOwnerName]);
    }
    gPropGudangs[idx][pgdExtLabel] = CreateDynamic3DTextLabel(
        lbl, 0xF59E0BFF,
        gPropGudangs[idx][pgdPosX], gPropGudangs[idx][pgdPosY], gPropGudangs[idx][pgdPosZ] + 0.68,
        12.0, INVALID_PLAYER_ID, INVALID_VEHICLE_ID, 1,
        gPropGudangs[idx][pgdExtVw], gPropGudangs[idx][pgdExtInt]
    );
}

stock PropGudang_LoadFromDb()
{
    if (!Db_IsConnected()) return 0;
    mysql_tquery(gDbHandle, "UPDATE gudangs SET owner_char_id=NULL, rent_expires_at=NULL, locked=1 WHERE owner_char_id IS NOT NULL AND rent_expires_at IS NOT NULL AND rent_expires_at <= NOW()");
    mysql_tquery(
        gDbHandle,
        "SELECT g.id, g.name, COALESCE(g.owner_char_id, 0) AS owner_char_id, " \
        "COALESCE(c.name, '') AS owner_name, g.rent_price, " \
        "COALESCE(GREATEST(0, TIMESTAMPDIFF(SECOND, NOW(), g.rent_expires_at)), 0) AS rem_sec, " \
        "g.locked, g.pos_x, g.pos_y, g.pos_z, g.ext_interior, g.ext_vw, g.int_vw, " \
        "COALESCE(g.storage_id, 0) AS storage_id " \
        "FROM gudangs g LEFT JOIN characters c ON c.id = g.owner_char_id " \
        "ORDER BY g.id ASC LIMIT 32",
        "OnPropGudangsLoaded", ""
    );
    return 1;
}

public OnPropGudangsLoaded()
{
    PropGudang_DestroyAll();
    new rows = cache_num_rows();
    new loaded = 0;

    for (new r = 0; r < rows && loaded < PROP_MAX_GUDANGS; r++)
    {
        new lockedInt = 1, dbId = 0, intVw = 0;
        cache_get_value_name_int(r, "id", dbId);
        if (dbId <= 0) continue;

        gPropGudangs[loaded][pgdActive] = true;
        gPropGudangs[loaded][pgdDbId] = dbId;
        cache_get_value_name(r, "name", gPropGudangs[loaded][pgdName], 65);
        cache_get_value_name_int(r, "owner_char_id", gPropGudangs[loaded][pgdOwnerCharId]);
        cache_get_value_name(r, "owner_name", gPropGudangs[loaded][pgdOwnerName], MAX_PLAYER_NAME + 1);
        cache_get_value_name_int(r, "rent_price", gPropGudangs[loaded][pgdRentPrice]);
        cache_get_value_name_int(r, "rem_sec", gPropGudangs[loaded][pgdRentRemSec]);
        cache_get_value_name_int(r, "locked", lockedInt);
        gPropGudangs[loaded][pgdLocked] = (lockedInt != 0);
        gPropGudangs[loaded][pgdTxLocked] = false;

        cache_get_value_name_float(r, "pos_x", gPropGudangs[loaded][pgdPosX]);
        cache_get_value_name_float(r, "pos_y", gPropGudangs[loaded][pgdPosY]);
        cache_get_value_name_float(r, "pos_z", gPropGudangs[loaded][pgdPosZ]);
        cache_get_value_name_int(r, "ext_interior", gPropGudangs[loaded][pgdExtInt]);
        cache_get_value_name_int(r, "ext_vw", gPropGudangs[loaded][pgdExtVw]);
        cache_get_value_name_int(r, "int_vw", intVw);
        cache_get_value_name_int(r, "storage_id", gPropGudangs[loaded][pgdStorageId]);

        // Wajib jaga isolasi VW = 5000 + id
        new expectedVw = PROP_VW_GUDANG_BASE + dbId;
        if (intVw != expectedVw)
        {
            intVw = expectedVw;
            new uq[160];
            mysql_format(gDbHandle, uq, sizeof(uq), "UPDATE gudangs SET int_vw=%d WHERE id=%d", expectedVw, dbId);
            mysql_tquery(gDbHandle, uq);
        }
        gPropGudangs[loaded][pgdIntVw] = intVw;

        PropGudang_RefreshVisuals(loaded);
        loaded++;
    }
    gPropGudangCount = loaded;
    printf("[PROP][GUDANG] Dimuat %d unit Gudang Sewa dari MariaDB (VW 5000+id).", loaded);
    return 1;
}

stock PropGudang_ExpireUnit(idx, bool:notifyOwner = true)
{
    if (idx < 0 || idx >= PROP_MAX_GUDANGS || !gPropGudangs[idx][pgdActive]) return;
    new prevOwner = gPropGudangs[idx][pgdOwnerCharId];

    gPropGudangs[idx][pgdOwnerCharId] = 0;
    gPropGudangs[idx][pgdOwnerName][0] = '\0';
    gPropGudangs[idx][pgdRentRemSec] = 0;
    gPropGudangs[idx][pgdLocked] = true;

    if (Db_IsConnected())
    {
        new q[192];
        mysql_format(gDbHandle, q, sizeof(q),
            "UPDATE gudangs SET owner_char_id=NULL, rent_expires_at=NULL, locked=1 WHERE id=%d",
            gPropGudangs[idx][pgdDbId]);
        mysql_tquery(gDbHandle, q);
    }

    // Tutup UI penyimpanan gudang jika ada pemain yang sedang membukanya saat sewa berakhir/dilepas
    new gDbId = gPropGudangs[idx][pgdDbId];
    for (new c = 0; c < gConnectedCount; c++)
    {
        new p = gConnectedPlayers[c];
        if (!IsPlayerConnected(p) || !gPlayer[p][pLoggedIn]) continue;
        if (gPlayer[p][pInvOpen]
            && gInvPlayer[p][invOpenStoragePropType] == PROP_TYPE_GUDANG
            && gInvPlayer[p][invOpenStoragePropDbId] == gDbId)
        {
            Storage_CloseForPlayer(p);
            CefBridge_CloseInventory(p);
            Hud_Notify(p, "warning", "Gudang", "Masa sewa gudang ini telah berakhir.", 4200);
        }
    }
    PropGudang_RefreshVisuals(idx);

    if (notifyOwner && prevOwner > 0)
    {
        new pid = Econ_FindOnlineByCharId(prevOwner);
        if (pid != INVALID_PLAYER_ID && IsPlayerConnected(pid))
        {
            new msg[128];
            format(msg, sizeof(msg), "Masa sewa %s telah berakhir. Barang di gudang tetap tersimpan aman.", gPropGudangs[idx][pgdName]);
            Hud_Notify(pid, "warning", "Sewa Gudang Berakhir", msg, 5500);
        }
    }
}

stock bool:PropGudang_RentOrExtend(playerid, gIdx, E_ECON_WALLET:wallet, bool:isExtend)
{
    if (gIdx < 0 || gIdx >= PROP_MAX_GUDANGS || !gPropGudangs[gIdx][pgdActive]) return false;
    if (gPropGudangs[gIdx][pgdTxLocked] || gPropPlayer[playerid][ppTxBusy])
    {
        PropCef_SendFeedback(playerid, false, "Transaksi gudang sedang diproses. Tunggu sesaat.");
        return false;
    }
    if (!isExtend)
    {
        if (gPropGudangs[gIdx][pgdOwnerCharId] > 0)
        {
            PropCef_SendFeedback(playerid, false, "Gudang ini sudah disewa warga lain.");
            return false;
        }
        if (PropGudang_CountOwnedByChar(gPlayer[playerid][pCharId]) >= PROP_MAX_GUDANGS_PER_CHAR)
        {
            PropCef_SendFeedback(playerid, false, "Anda sudah menyewa 1 gudang aktif.");
            return false;
        }
    }
    else
    {
        if (gPropGudangs[gIdx][pgdOwnerCharId] != gPlayer[playerid][pCharId])
        {
            PropCef_SendFeedback(playerid, false, "Hanya penyewa aktif yang dapat memperpanjang sewa gudang.");
            return false;
        }
        if (gPropGudangs[gIdx][pgdRentRemSec] > (PROP_RENT_MAX_EXTEND_DAYS * 86400))
        {
            PropCef_SendFeedback(playerid, false, "Masa sewa masih panjang (batas perpanjangan maksimal 90 hari).");
            return false;
        }
    }

    new price = gPropGudangs[gIdx][pgdRentPrice];
    if (price < 1) price = 1;
    if (wallet == ECON_WALLET_CASH && gPlayer[playerid][pCash] < price)
    {
        PropCef_SendFeedback(playerid, false, "Uang tunai Anda tidak mencukupi untuk menyewa gudang ini.");
        return false;
    }
    if (wallet == ECON_WALLET_BANK && gPlayer[playerid][pBank] < price)
    {
        PropCef_SendFeedback(playerid, false, "Saldo bank Anda tidak mencukupi untuk menyewa gudang ini.");
        return false;
    }

    new pIdx = Prop_AllocPendingTx();
    if (pIdx == -1)
    {
        PropCef_SendFeedback(playerid, false, "Antrean transaksi sedang sibuk.");
        return false;
    }

    gPropPendingTx[pIdx][ptxUsed] = true;
    gPropPendingTx[pIdx][ptxAction] = isExtend ? PROP_TX_EXTEND_GUDANG : PROP_TX_RENT_GUDANG;
    gPropPendingTx[pIdx][ptxPropType] = PROP_TYPE_GUDANG;
    gPropPendingTx[pIdx][ptxPropIdx] = gIdx;
    gPropPendingTx[pIdx][ptxPropDbId] = gPropGudangs[gIdx][pgdDbId];
    gPropPendingTx[pIdx][ptxCharId] = gPlayer[playerid][pCharId];
    gPropPendingTx[pIdx][ptxAmount] = price;
    gPropPendingTx[pIdx][ptxExtraInt] = 0;

    gPropGudangs[gIdx][pgdTxLocked] = true;
    gPropPlayer[playerid][ppTxBusy] = true;

    new note[64];
    format(note, sizeof(note), "%s Gudang #%d (30 hari)", isExtend ? "Perpanjang" : "Sewa", gPropGudangs[gIdx][pgdDbId]);
    if (!Econ_Charge(playerid, wallet, price, isExtend ? "prop_ext_gudang" : "prop_rent_gudang", "Pengelola Gudang", note, "OnPropEconChargeDone", pIdx))
    {
        new bool:stillPending = gPropPendingTx[pIdx][ptxUsed];
        gPropPendingTx[pIdx][ptxUsed] = false;
        gPropGudangs[gIdx][pgdTxLocked] = false;
        gPropPlayer[playerid][ppTxBusy] = false;
        if (stillPending)
        {
            PropCef_SendFeedback(playerid, false, "Gagal memulai transaksi pembayaran gudang.");
        }
        return false;
    }
    return true;
}

stock bool:PropGudang_Release(playerid, gIdx)
{
    if (gIdx < 0 || gIdx >= PROP_MAX_GUDANGS || !gPropGudangs[gIdx][pgdActive]) return false;
    if (gPropGudangs[gIdx][pgdOwnerCharId] != gPlayer[playerid][pCharId])
    {
        PropCef_SendFeedback(playerid, false, "Anda bukan penyewa gudang ini.");
        return false;
    }
    if (gPropGudangs[gIdx][pgdTxLocked])
    {
        PropCef_SendFeedback(playerid, false, "Tunggu transaksi selesai terlebih dahulu.");
        return false;
    }

    new summary[128];
    format(summary, sizeof(summary), "Berhenti menyewa Gudang #%d (%s)", gPropGudangs[gIdx][pgdDbId], gPropGudangs[gIdx][pgdName]);
    Db_AuditLog("property", "release_gudang", gPlayer[playerid][pUserId], gPlayer[playerid][pCharId], 0, 0, summary);

    PropGudang_ExpireUnit(gIdx, false);
    PropCef_SendFeedback(playerid, true, "Anda telah berhenti menyewa gudang ini.");
    PropCef_SendState(playerid);
    return true;
}

// Admin: Create Gudang
stock bool:PropGudang_AdminCreate(playerid, price, const rawName[])
{
    if (!Db_IsConnected()) return false;
    if (PropGudang_FindFreeSlot() == -1)
    {
        Hud_Notify(playerid, "error", "Admin Gudang", "Batas maksimal gudang di server telah tercapai.", 3800);
        return false;
    }
    if (price < 500 || price > 10000000)
    {
        Hud_Notify(playerid, "error", "Admin Gudang", "Harga sewa gudang harus antara $500 hingga $10.000.000.", 3800);
        return false;
    }

    new cleanName[65];
    Prop_SanitizeText(rawName, cleanName, sizeof(cleanName));
    if (strlen(cleanName) < 3) format(cleanName, sizeof(cleanName), "Gudang Sewa");

    new Float:x, Float:y, Float:z;
    GetPlayerPos(playerid, x, y, z);
    new extInt = GetPlayerInterior(playerid);
    new extVw = GetPlayerVirtualWorld(playerid);
    new tempVw = PROP_VW_GUDANG_BASE + 900 + (playerid % 90);

    new q[448];
    mysql_format(gDbHandle, q, sizeof(q),
        "INSERT INTO gudangs (name, rent_price, locked, pos_x, pos_y, pos_z, ext_interior, ext_vw, int_vw) " \
        "VALUES ('%e', %d, 1, %f, %f, %f, %d, %d, %d)",
        cleanName, price, x, y, z, extInt, extVw, tempVw);
    mysql_tquery(gDbHandle, q, "OnPropGudangCreated", "iisifffii",
        playerid, gPropPlayer[playerid][ppSessionSeq], cleanName, price, x, y, z, extInt, extVw);
    return true;
}

public OnPropGudangCreated(playerid, seq, const gName[], price, Float:px, Float:py, Float:pz, extInt, extVw)
{
    new dbId = cache_insert_id();
    if (dbId <= 0)
    {
        if (playerid >= 0 && playerid < MAX_PLAYERS && IsPlayerConnected(playerid) && gPropPlayer[playerid][ppSessionSeq] == seq)
        {
            Hud_Notify(playerid, "error", "Admin Gudang", "Gagal menyimpan gudang baru ke database.", 3800);
        }
        return 1;
    }

    new intVw = PROP_VW_GUDANG_BASE + dbId;
    if (Db_IsConnected())
    {
        new uq[160];
        mysql_format(gDbHandle, uq, sizeof(uq), "UPDATE gudangs SET int_vw=%d WHERE id=%d", intVw, dbId);
        mysql_tquery(gDbHandle, uq);
    }

    new slot = PropGudang_FindFreeSlot();
    if (slot != -1)
    {
        gPropGudangs[slot][pgdActive] = true;
        gPropGudangs[slot][pgdDbId] = dbId;
        format(gPropGudangs[slot][pgdName], 65, "%s", gName);
        gPropGudangs[slot][pgdOwnerCharId] = 0;
        gPropGudangs[slot][pgdOwnerName][0] = '\0';
        gPropGudangs[slot][pgdRentPrice] = price;
        gPropGudangs[slot][pgdRentRemSec] = 0;
        gPropGudangs[slot][pgdLocked] = true;
        gPropGudangs[slot][pgdTxLocked] = false;
        gPropGudangs[slot][pgdPosX] = px;
        gPropGudangs[slot][pgdPosY] = py;
        gPropGudangs[slot][pgdPosZ] = pz;
        gPropGudangs[slot][pgdExtInt] = extInt;
        gPropGudangs[slot][pgdExtVw] = extVw;
        gPropGudangs[slot][pgdIntVw] = intVw;
        gPropGudangs[slot][pgdStorageId] = 0;
        PropGudang_RefreshVisuals(slot);
        if (slot >= gPropGudangCount) gPropGudangCount = slot + 1;
    }

    new summary[160];
    format(summary, sizeof(summary), "Membuat Gudang #%d '%s' ($%d/30 hari, VW %d)", dbId, gName, price, intVw);
    Db_AuditLog("admin", "addgudang", gPlayer[playerid][pUserId], gPlayer[playerid][pCharId], 0, 0, summary);

    if (playerid >= 0 && playerid < MAX_PLAYERS && IsPlayerConnected(playerid) && gPropPlayer[playerid][ppSessionSeq] == seq)
    {
        new msg[144];
        format(msg, sizeof(msg), "Gudang #%d '%s' dibuat ($%d/30 hari, VW %d).", dbId, gName, price, intVw);
        Hud_Notify(playerid, "success", "Admin Gudang", msg, 4200);
    }
    return 1;
}
