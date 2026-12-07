#if defined _SRC_PROPERTIES_GARAGE_INC
    #endinput
#endif
#define _SRC_PROPERTIES_GARAGE_INC

// Modul Garasi Pribadi (`private_garages`):
//   - Terintegrasi langsung dengan sistem kendaraan & UI Garasi CEF eksisting (BROWSER_ID_GARAGE = 1017).
//   - Menggunakan parked_garage_id = 10000 + private_garages.id di tabel vehicles (bebas bentrok dengan 36 Garasi Umum 1..36).
//   - Saat garasi dijual/dihapus, kendaraan tersimpan otomatis dipindahkan aman ke Garasi Umum #1 agar 0 kendaraan hilang.

forward OnPropGaragesLoaded();
forward OnPropGarageCreated(playerid, seq, const gName[], price, maxVeh, Float:px, Float:py, Float:pz, Float:sx, Float:sy, Float:sz, Float:sa, gInt, gVw);
forward OnPropGarageSoldDb(playerid, seq, pgIdx, pgDbId, refund, const gName[]);
forward PropGarage_LocateForPlayer(playerid, pgDbId);

stock PropGarage_DestroySlotVisuals(idx)
{
    if (idx < 0 || idx >= PROP_MAX_GARAGES) return;
    if (IsValidDynamicObject(gPropGarages[idx][pgrObj])) DestroyDynamicObject(gPropGarages[idx][pgrObj]);
    if (IsValidDynamic3DTextLabel(gPropGarages[idx][pgrLabel])) DestroyDynamic3DTextLabel(gPropGarages[idx][pgrLabel]);
    gPropGarages[idx][pgrObj] = STREAMER_TAG_OBJECT:INVALID_STREAMER_ID;
    gPropGarages[idx][pgrLabel] = STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID;
}

stock PropGarage_DestroyAll()
{
    for (new i = 0; i < PROP_MAX_GARAGES; i++)
    {
        PropGarage_DestroySlotVisuals(i);
        gPropGarages[i][pgrActive] = false;
        gPropGarages[i][pgrDbId] = 0;
        gPropGarages[i][pgrOwnerCharId] = 0;
        gPropGarages[i][pgrOwnerName][0] = '\0';
        gPropGarages[i][pgrTxLocked] = false;
    }
    gPropGarageCount = 0;
}

stock PropGarage_FindByDbId(dbId)
{
    if (dbId <= 0) return -1;
    for (new i = 0; i < PROP_MAX_GARAGES; i++)
    {
        if (gPropGarages[i][pgrActive] && gPropGarages[i][pgrDbId] == dbId) return i;
    }
    return -1;
}

stock PropGarage_FindFreeSlot()
{
    for (new i = 0; i < PROP_MAX_GARAGES; i++)
    {
        if (!gPropGarages[i][pgrActive]) return i;
    }
    return -1;
}

stock PropGarage_CountOwnedByChar(charId)
{
    if (charId <= 0) return 0;
    new cnt = 0;
    for (new i = 0; i < PROP_MAX_GARAGES; i++)
    {
        if (gPropGarages[i][pgrActive] && gPropGarages[i][pgrOwnerCharId] == charId) cnt++;
    }
    return cnt;
}

stock PropGarage_CountPlayerStoredVeh(playerid, pgDbId)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS || pgDbId <= 0) return 0;
    new targetGid = PROP_PRIV_GARAGE_ID_OFFSET + pgDbId;
    new cnt = 0;
    for (new s = 0; s < VEH_MAX_OWNED_PER_CHAR; s++)
    {
        if (!gPlayerOwnedVeh[playerid][s][ovUsed] || gPlayerOwnedVeh[playerid][s][ovInInsurance]) continue;
        if (gPlayerOwnedVeh[playerid][s][ovSampVehId] != INVALID_VEHICLE_ID && IsValidVehicle(gPlayerOwnedVeh[playerid][s][ovSampVehId])) continue;
        if (gPlayerOwnedVeh[playerid][s][ovParkedGarageId] == targetGid) cnt++;
    }
    return cnt;
}

stock PropGarage_MigrateVehiclesToPublic(pgDbId)
{
    if (pgDbId <= 0) return;
    new oldGid = PROP_PRIV_GARAGE_ID_OFFSET + pgDbId;
    if (Db_IsConnected())
    {
        new q[192];
        mysql_format(gDbHandle, q, sizeof(q),
            "UPDATE vehicles SET parked_garage_id=1 WHERE parked_garage_id=%d AND sold_at IS NULL",
            oldGid);
        mysql_tquery(gDbHandle, q);
    }
    for (new idx = 0; idx < gConnectedCount; idx++)
    {
        new p = gConnectedPlayers[idx];
        if (!IsPlayerConnected(p) || !gPlayer[p][pLoggedIn]) continue;
        new moved = 0;
        for (new s = 0; s < VEH_MAX_OWNED_PER_CHAR; s++)
        {
            if (gPlayerOwnedVeh[p][s][ovUsed] && gPlayerOwnedVeh[p][s][ovParkedGarageId] == oldGid)
            {
                gPlayerOwnedVeh[p][s][ovParkedGarageId] = 1;
                moved++;
            }
        }
        if (moved > 0)
        {
            Hud_Notify(p, "info", "Garasi Pribadi", "Kendaraan yang tersimpan di garasi pribadi tersebut dipindahkan aman ke Garasi Umum #1.", 5000);
        }
    }
}

stock PropGarage_RefreshVisuals(idx)
{
    if (idx < 0 || idx >= PROP_MAX_GARAGES) return;
    PropGarage_DestroySlotVisuals(idx);
    if (!gPropGarages[idx][pgrActive]) return;

    // Keypad panel garasi pribadi (model 2886) — 0 marker kerucut merah
    gPropGarages[idx][pgrObj] = CreateDynamicObject(
        PROP_OBJ_KEYPAD_MODEL,
        gPropGarages[idx][pgrPosX], gPropGarages[idx][pgrPosY], gPropGarages[idx][pgrPosZ] + 0.12,
        0.0, 0.0, gPropGarages[idx][pgrSpawnA],
        gPropGarages[idx][pgrVw], gPropGarages[idx][pgrInterior], -1, 45.0, 45.0
    );

    new lbl[192];
    if (gPropGarages[idx][pgrOwnerCharId] <= 0)
    {
        format(lbl, sizeof(lbl), "{A78BFA}[GARASI PRIBADI #%d · DIJUAL]\n{FFFFFF}%s\n{4ADE80}Harga: $%d (Maks %d Unit)",
            gPropGarages[idx][pgrDbId], gPropGarages[idx][pgrName], gPropGarages[idx][pgrPrice], gPropGarages[idx][pgrMaxVehicles]);
    }
    else
    {
        format(lbl, sizeof(lbl), "{A78BFA}[GARASI PRIBADI #%d]%s\n{FFFFFF}%s\n{CBD5E1}Pemilik: %s (%d Slot)",
            gPropGarages[idx][pgrDbId],
            gPropGarages[idx][pgrLocked] ? " {F87171}[TERKUNCI]" : " {4ADE80}[TERBUKA]",
            gPropGarages[idx][pgrName],
            gPropGarages[idx][pgrOwnerName],
            gPropGarages[idx][pgrMaxVehicles]);
    }
    gPropGarages[idx][pgrLabel] = CreateDynamic3DTextLabel(
        lbl, 0xA78BFAFF,
        gPropGarages[idx][pgrPosX], gPropGarages[idx][pgrPosY], gPropGarages[idx][pgrPosZ] + 0.72,
        12.0, INVALID_PLAYER_ID, INVALID_VEHICLE_ID, 1,
        gPropGarages[idx][pgrVw], gPropGarages[idx][pgrInterior]
    );
}

stock PropGarage_LoadFromDb()
{
    if (!Db_IsConnected()) return 0;
    mysql_tquery(
        gDbHandle,
        "SELECT pg.id, pg.name, COALESCE(pg.owner_char_id, 0) AS owner_char_id, " \
        "COALESCE(c.name, '') AS owner_name, pg.price, pg.max_vehicles, pg.locked, " \
        "pg.pos_x, pg.pos_y, pg.pos_z, pg.spawn_x, pg.spawn_y, pg.spawn_z, pg.spawn_a, " \
        "pg.interior, pg.virtual_world " \
        "FROM private_garages pg LEFT JOIN characters c ON c.id = pg.owner_char_id " \
        "ORDER BY pg.id ASC LIMIT 64",
        "OnPropGaragesLoaded", ""
    );
    return 1;
}

public OnPropGaragesLoaded()
{
    PropGarage_DestroyAll();
    new rows = cache_num_rows();
    new loaded = 0;

    for (new r = 0; r < rows && loaded < PROP_MAX_GARAGES; r++)
    {
        new lockedInt = 1, dbId = 0;
        cache_get_value_name_int(r, "id", dbId);
        if (dbId <= 0) continue;

        gPropGarages[loaded][pgrActive] = true;
        gPropGarages[loaded][pgrDbId] = dbId;
        cache_get_value_name(r, "name", gPropGarages[loaded][pgrName], 65);
        cache_get_value_name_int(r, "owner_char_id", gPropGarages[loaded][pgrOwnerCharId]);
        cache_get_value_name(r, "owner_name", gPropGarages[loaded][pgrOwnerName], MAX_PLAYER_NAME + 1);
        cache_get_value_name_int(r, "price", gPropGarages[loaded][pgrPrice]);
        cache_get_value_name_int(r, "max_vehicles", gPropGarages[loaded][pgrMaxVehicles]);
        cache_get_value_name_int(r, "locked", lockedInt);
        gPropGarages[loaded][pgrLocked] = (lockedInt != 0);
        gPropGarages[loaded][pgrTxLocked] = false;

        cache_get_value_name_float(r, "pos_x", gPropGarages[loaded][pgrPosX]);
        cache_get_value_name_float(r, "pos_y", gPropGarages[loaded][pgrPosY]);
        cache_get_value_name_float(r, "pos_z", gPropGarages[loaded][pgrPosZ]);
        cache_get_value_name_float(r, "spawn_x", gPropGarages[loaded][pgrSpawnX]);
        cache_get_value_name_float(r, "spawn_y", gPropGarages[loaded][pgrSpawnY]);
        cache_get_value_name_float(r, "spawn_z", gPropGarages[loaded][pgrSpawnZ]);
        cache_get_value_name_float(r, "spawn_a", gPropGarages[loaded][pgrSpawnA]);
        cache_get_value_name_int(r, "interior", gPropGarages[loaded][pgrInterior]);
        cache_get_value_name_int(r, "virtual_world", gPropGarages[loaded][pgrVw]);

        if (gPropGarages[loaded][pgrMaxVehicles] < 1) gPropGarages[loaded][pgrMaxVehicles] = 3;
        PropGarage_RefreshVisuals(loaded);
        loaded++;
    }
    gPropGarageCount = loaded;
    printf("[PROP][GARAGE] Dimuat %d Garasi Pribadi dari MariaDB.", loaded);
    return 1;
}

stock bool:PropGarage_OpenVehicleUi(playerid, pgIdx)
{
    if (pgIdx < 0 || pgIdx >= PROP_MAX_GARAGES || !gPropGarages[pgIdx][pgrActive]) return false;
    if (gPropGarages[pgIdx][pgrOwnerCharId] <= 0)
    {
        Hud_Notify(playerid, "info", "Garasi Pribadi", "Garasi ini belum memiliki pemilik. Buka Info Garasi untuk membelinya.", 3800);
        return false;
    }
    if (gPropGarages[pgIdx][pgrOwnerCharId] != gPlayer[playerid][pCharId]
        && gPropGarages[pgIdx][pgrLocked]
        && !Econ_HasAdminLevel(playerid, 2))
    {
        Hud_Notify(playerid, "warning", "Garasi Terkunci", "Garasi pribadi ini sedang dikunci oleh pemiliknya.", 3400);
        return false;
    }
    if (GetPlayerInterior(playerid) != gPropGarages[pgIdx][pgrInterior]
        || GetPlayerVirtualWorld(playerid) != gPropGarages[pgIdx][pgrVw]
        || !IsPlayerInRangeOfPoint(playerid, 8.0, gPropGarages[pgIdx][pgrPosX], gPropGarages[pgIdx][pgrPosY], gPropGarages[pgIdx][pgrPosZ]))
    {
        Hud_Notify(playerid, "warning", "Garasi Pribadi", "Anda harus berada di dekat titik Garasi Pribadi ini.", 3400);
        return false;
    }

    if (gPlayer[playerid][pPropertyOpen]) CefBridge_CloseProperty(playerid);

    return VehCef_OpenPrivateGarage(
        playerid,
        gPropGarages[pgIdx][pgrDbId],
        gPropGarages[pgIdx][pgrName],
        gPropGarages[pgIdx][pgrMaxVehicles],
        gPropGarages[pgIdx][pgrPosX], gPropGarages[pgIdx][pgrPosY], gPropGarages[pgIdx][pgrPosZ],
        gPropGarages[pgIdx][pgrSpawnX], gPropGarages[pgIdx][pgrSpawnY], gPropGarages[pgIdx][pgrSpawnZ], gPropGarages[pgIdx][pgrSpawnA],
        gPropGarages[pgIdx][pgrInterior], gPropGarages[pgIdx][pgrVw]
    );
}

stock bool:PropGarage_ToggleLock(playerid, pgIdx, bool:adminOverride = false)
{
    if (pgIdx < 0 || pgIdx >= PROP_MAX_GARAGES || !gPropGarages[pgIdx][pgrActive]) return false;
    if (!adminOverride && (gPropGarages[pgIdx][pgrOwnerCharId] <= 0 || gPropGarages[pgIdx][pgrOwnerCharId] != gPlayer[playerid][pCharId]))
    {
        Hud_Notify(playerid, "error", "Garasi Pribadi", "Hanya pemilik garasi pribadi yang dapat mengunci atau membuka garasi ini.", 3400);
        return false;
    }
    gPropGarages[pgIdx][pgrLocked] = !gPropGarages[pgIdx][pgrLocked];
    PropGarage_RefreshVisuals(pgIdx);

    if (Db_IsConnected())
    {
        new q[160];
        mysql_format(gDbHandle, q, sizeof(q), "UPDATE private_garages SET locked=%d WHERE id=%d",
            gPropGarages[pgIdx][pgrLocked] ? 1 : 0, gPropGarages[pgIdx][pgrDbId]);
        mysql_tquery(gDbHandle, q);
    }

    new msg[112];
    format(msg, sizeof(msg), "%s sekarang %s.",
        gPropGarages[pgIdx][pgrName], gPropGarages[pgIdx][pgrLocked] ? "TERKUNCI" : "TERBUKA");
    Hud_SendToast(playerid, "info", "Kunci Garasi", msg, 3000);
    if (gPlayer[playerid][pPropertyOpen]) PropCef_SendState(playerid);
    return true;
}

stock bool:PropGarage_Buy(playerid, pgIdx, E_ECON_WALLET:wallet)
{
    if (pgIdx < 0 || pgIdx >= PROP_MAX_GARAGES || !gPropGarages[pgIdx][pgrActive]) return false;
    if (gPropGarages[pgIdx][pgrOwnerCharId] > 0)
    {
        PropCef_SendFeedback(playerid, false, "Garasi pribadi ini sudah dimiliki warga lain.");
        return false;
    }
    if (gPropGarages[pgIdx][pgrTxLocked] || gPropPlayer[playerid][ppTxBusy])
    {
        PropCef_SendFeedback(playerid, false, "Transaksi garasi sedang berlangsung.");
        return false;
    }
    if (PropGarage_CountOwnedByChar(gPlayer[playerid][pCharId]) >= PROP_MAX_GARAGES_PER_CHAR)
    {
        PropCef_SendFeedback(playerid, false, "Batas kepemilikan garasi pribadi Anda penuh (maksimal 2 garasi).");
        return false;
    }

    new price = gPropGarages[pgIdx][pgrPrice];
    if (price < 1) price = 1;
    if (wallet == ECON_WALLET_CASH && gPlayer[playerid][pCash] < price)
    {
        PropCef_SendFeedback(playerid, false, "Uang tunai Anda tidak mencukupi untuk membeli garasi ini.");
        return false;
    }
    if (wallet == ECON_WALLET_BANK && gPlayer[playerid][pBank] < price)
    {
        PropCef_SendFeedback(playerid, false, "Saldo bank Anda tidak mencukupi untuk membeli garasi ini.");
        return false;
    }

    new pIdx = Prop_AllocPendingTx();
    if (pIdx == -1)
    {
        PropCef_SendFeedback(playerid, false, "Antrean transaksi sedang sibuk.");
        return false;
    }

    gPropPendingTx[pIdx][ptxUsed] = true;
    gPropPendingTx[pIdx][ptxAction] = PROP_TX_BUY_GARAGE;
    gPropPendingTx[pIdx][ptxPropType] = PROP_TYPE_GARAGE;
    gPropPendingTx[pIdx][ptxPropIdx] = pgIdx;
    gPropPendingTx[pIdx][ptxPropDbId] = gPropGarages[pgIdx][pgrDbId];
    gPropPendingTx[pIdx][ptxCharId] = gPlayer[playerid][pCharId];
    gPropPendingTx[pIdx][ptxAmount] = price;
    gPropPendingTx[pIdx][ptxExtraInt] = 0;

    gPropGarages[pgIdx][pgrTxLocked] = true;
    gPropPlayer[playerid][ppTxBusy] = true;

    new note[64];
    format(note, sizeof(note), "Beli Garasi Pribadi #%d", gPropGarages[pgIdx][pgrDbId]);
    if (!Econ_Charge(playerid, wallet, price, "prop_buy_garage", "Pemda Properti", note, "OnPropEconChargeDone", pIdx))
    {
        new bool:stillPending = gPropPendingTx[pIdx][ptxUsed];
        gPropPendingTx[pIdx][ptxUsed] = false;
        gPropGarages[pgIdx][pgrTxLocked] = false;
        gPropPlayer[playerid][ppTxBusy] = false;
        if (stillPending)
        {
            PropCef_SendFeedback(playerid, false, "Gagal memulai transaksi pembelian garasi.");
        }
        return false;
    }
    return true;
}

stock bool:PropGarage_Sell(playerid, pgIdx)
{
    if (pgIdx < 0 || pgIdx >= PROP_MAX_GARAGES || !gPropGarages[pgIdx][pgrActive]) return false;
    if (gPropGarages[pgIdx][pgrOwnerCharId] != gPlayer[playerid][pCharId])
    {
        PropCef_SendFeedback(playerid, false, "Hanya pemilik garasi yang dapat menjualnya.");
        return false;
    }
    if (gPropGarages[pgIdx][pgrTxLocked] || gPropPlayer[playerid][ppTxBusy])
    {
        PropCef_SendFeedback(playerid, false, "Tunggu transaksi sebelumnya selesai.");
        return false;
    }
    if (!Db_IsConnected()) return false;

    new refund = (gPropGarages[pgIdx][pgrPrice] * PROP_SELL_REFUND_PCT) / 100;
    if (refund < 100) refund = 100;

    gPropGarages[pgIdx][pgrTxLocked] = true;
    gPropPlayer[playerid][ppTxBusy] = true;

    new q[224];
    mysql_format(gDbHandle, q, sizeof(q),
        "UPDATE private_garages SET owner_char_id=NULL, locked=1 WHERE id=%d AND owner_char_id=%d",
        gPropGarages[pgIdx][pgrDbId], gPlayer[playerid][pCharId]);
    mysql_tquery(gDbHandle, q, "OnPropGarageSoldDb", "iiiiis",
        playerid, gPropPlayer[playerid][ppSessionSeq], pgIdx, gPropGarages[pgIdx][pgrDbId], refund, gPropGarages[pgIdx][pgrName]);
    return true;
}

public OnPropGarageSoldDb(playerid, seq, pgIdx, pgDbId, refund, const gName[])
{
    if (pgIdx >= 0 && pgIdx < PROP_MAX_GARAGES) gPropGarages[pgIdx][pgrTxLocked] = false;
    if (playerid < 0 || playerid >= MAX_PLAYERS || !IsPlayerConnected(playerid) || gPropPlayer[playerid][ppSessionSeq] != seq)
    {
        return 1;
    }
    if (cache_affected_rows() <= 0)
    {
        gPropPlayer[playerid][ppTxBusy] = false;
        PropCef_SendFeedback(playerid, false, "Garasi pribadi sudah terjual atau kepemilikan berubah.");
        PropCef_SendState(playerid);
        return 1;
    }

    gPropGarages[pgIdx][pgrOwnerCharId] = 0;
    gPropGarages[pgIdx][pgrOwnerName][0] = '\0';
    gPropGarages[pgIdx][pgrLocked] = true;
    PropGarage_MigrateVehiclesToPublic(pgDbId);
    PropGarage_RefreshVisuals(pgIdx);

    new summary[144];
    format(summary, sizeof(summary), "Menjual Garasi Pribadi #%d (%s) ke Pemerintah (refund $%d)", pgDbId, gName, refund);
    Db_AuditLog("property", "sell_garage", gPlayer[playerid][pUserId], gPlayer[playerid][pCharId], 0, 0, summary);

    new note[64];
    format(note, sizeof(note), "Jual Garasi Pribadi #%d ke Pemerintah", pgDbId);
    if (!Econ_Credit(playerid, ECON_WALLET_BANK, refund, "prop_sell_garage", "Pemda Properti", note, "OnPropEconCreditDone", refund))
    {
        gPropPlayer[playerid][ppTxBusy] = false;
        PropCef_SendFeedback(playerid, false, "Garasi dilepas; gagal mengkredit dana otomatis, hubungi admin.");
    }
    return 1;
}

// Admin: Create Private Garage
stock bool:PropGarage_AdminCreate(playerid, price, maxVeh, const rawName[])
{
    if (!Db_IsConnected()) return false;
    if (PropGarage_FindFreeSlot() == -1)
    {
        Hud_Notify(playerid, "error", "Admin Garasi", "Batas maksimal garasi pribadi telah tercapai.", 3800);
        return false;
    }
    if (price < 1000 || price > 25000000)
    {
        Hud_Notify(playerid, "error", "Admin Garasi", "Harga garasi pribadi harus antara $1.000 hingga $25.000.000.", 3800);
        return false;
    }
    if (maxVeh < 1) maxVeh = 1;
    if (maxVeh > VEH_MAX_OWNED_PER_CHAR) maxVeh = VEH_MAX_OWNED_PER_CHAR;

    new cleanName[65];
    Prop_SanitizeText(rawName, cleanName, sizeof(cleanName));
    if (strlen(cleanName) < 3) format(cleanName, sizeof(cleanName), "Garasi Pribadi");

    new Float:x, Float:y, Float:z, Float:a;
    GetPlayerPos(playerid, x, y, z);
    GetPlayerFacingAngle(playerid, a);
    new gInt = GetPlayerInterior(playerid);
    new gVw = GetPlayerVirtualWorld(playerid);

    // Posisi spawn default kendaraan: 3.5m di depan posisi admin (bisa diubah via /editgarage [id] spawnpos)
    new Float:sx = x - (3.5 * floatsin(a, degrees));
    new Float:sy = y + (3.5 * floatcos(a, degrees));
    new Float:sz = z + 0.15;

    new q[512];
    mysql_format(gDbHandle, q, sizeof(q),
        "INSERT INTO private_garages (name, price, max_vehicles, locked, pos_x, pos_y, pos_z, spawn_x, spawn_y, spawn_z, spawn_a, interior, virtual_world) " \
        "VALUES ('%e', %d, %d, 1, %f, %f, %f, %f, %f, %f, %f, %d, %d)",
        cleanName, price, maxVeh, x, y, z, sx, sy, sz, a, gInt, gVw);
    mysql_tquery(gDbHandle, q, "OnPropGarageCreated", "iisiifffffffii",
        playerid, gPropPlayer[playerid][ppSessionSeq], cleanName, price, maxVeh, x, y, z, sx, sy, sz, a, gInt, gVw);
    return true;
}

public OnPropGarageCreated(playerid, seq, const gName[], price, maxVeh, Float:px, Float:py, Float:pz, Float:sx, Float:sy, Float:sz, Float:sa, gInt, gVw)
{
    new dbId = cache_insert_id();
    if (dbId <= 0)
    {
        if (playerid >= 0 && playerid < MAX_PLAYERS && IsPlayerConnected(playerid) && gPropPlayer[playerid][ppSessionSeq] == seq)
        {
            Hud_Notify(playerid, "error", "Admin Garasi", "Gagal menyimpan garasi pribadi ke database.", 3800);
        }
        return 1;
    }

    new slot = PropGarage_FindFreeSlot();
    if (slot != -1)
    {
        gPropGarages[slot][pgrActive] = true;
        gPropGarages[slot][pgrDbId] = dbId;
        format(gPropGarages[slot][pgrName], 65, "%s", gName);
        gPropGarages[slot][pgrOwnerCharId] = 0;
        gPropGarages[slot][pgrOwnerName][0] = '\0';
        gPropGarages[slot][pgrPrice] = price;
        gPropGarages[slot][pgrMaxVehicles] = maxVeh;
        gPropGarages[slot][pgrLocked] = true;
        gPropGarages[slot][pgrTxLocked] = false;
        gPropGarages[slot][pgrPosX] = px;
        gPropGarages[slot][pgrPosY] = py;
        gPropGarages[slot][pgrPosZ] = pz;
        gPropGarages[slot][pgrSpawnX] = sx;
        gPropGarages[slot][pgrSpawnY] = sy;
        gPropGarages[slot][pgrSpawnZ] = sz;
        gPropGarages[slot][pgrSpawnA] = sa;
        gPropGarages[slot][pgrInterior] = gInt;
        gPropGarages[slot][pgrVw] = gVw;
        PropGarage_RefreshVisuals(slot);
        if (slot >= gPropGarageCount) gPropGarageCount = slot + 1;
    }

    new summary[160];
    format(summary, sizeof(summary), "Membuat Garasi Pribadi #%d '%s' ($%d, %d slot)", dbId, gName, price, maxVeh);
    Db_AuditLog("admin", "addgarage", gPlayer[playerid][pUserId], gPlayer[playerid][pCharId], 0, 0, summary);

    if (playerid >= 0 && playerid < MAX_PLAYERS && IsPlayerConnected(playerid) && gPropPlayer[playerid][ppSessionSeq] == seq)
    {
        new msg[160];
        format(msg, sizeof(msg), "Garasi Pribadi #%d '%s' dibuat ($%d, %d slot). Atur posisi spawn: /editgarage %d spawnpos.",
            dbId, gName, price, maxVeh, dbId);
        Hud_Notify(playerid, "success", "Admin Garasi", msg, 5200);
    }
    return 1;
}

public PropGarage_LocateForPlayer(playerid, pgDbId)
{
    new idx = PropGarage_FindByDbId(pgDbId);
    if (idx == -1) return 0;
    Minimap_SetManualWaypoint(playerid, gPropGarages[idx][pgrPosX], gPropGarages[idx][pgrPosY], gPropGarages[idx][pgrPosZ], 5.0);
    return 1;
}
