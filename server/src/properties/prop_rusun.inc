#if defined _SRC_PROPERTIES_RUSUN_INC
    #endinput
#endif
#define _SRC_PROPERTIES_RUSUN_INC

// Modul Rusun / Flat Sewa (`rusuns` — 7 unit East LS seeded dari 016_properties_core.sql):
//   - Namespace VW TERISOLASI: int_vw = 2000 + rusun.id (2001..2007), 0 bentrok antar penghuni & Helipad EMS (Int=5, VW=5).
//   - Tanpa objek tambahan (0 keypad 2886, 0 loker 19918): ox_target membidik langsung pintu bawaan & lemari kayu TV interior.
//   - Sewa & perpanjangan 30 hari memakai jam MariaDB (DATE_ADD / TIMESTAMPDIFF, 0 gettime()) + Econ_Charge atomik.

forward OnPropRusunsLoaded();
forward OnPropRusunCreated(playerid, seq, const rName[], price, Float:ex, Float:ey, Float:ez, Float:ea, extInt, extVw);

stock PropRusun_DestroySlotVisuals(idx)
{
    if (idx < 0 || idx >= PROP_MAX_RUSUNS) return;
    if (IsValidDynamic3DTextLabel(gPropRusuns[idx][prExtLabel])) DestroyDynamic3DTextLabel(gPropRusuns[idx][prExtLabel]);
    if (IsValidDynamic3DTextLabel(gPropRusuns[idx][prIntLabel])) DestroyDynamic3DTextLabel(gPropRusuns[idx][prIntLabel]);
    if (IsValidDynamic3DTextLabel(gPropRusuns[idx][prSafeLabel])) DestroyDynamic3DTextLabel(gPropRusuns[idx][prSafeLabel]);

    gPropRusuns[idx][prExtLabel] = STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID;
    gPropRusuns[idx][prIntLabel] = STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID;
    gPropRusuns[idx][prSafeLabel] = STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID;
}

stock PropRusun_DestroyAll()
{
    for (new i = 0; i < PROP_MAX_RUSUNS; i++)
    {
        PropRusun_DestroySlotVisuals(i);
        gPropRusuns[i][prActive] = false;
        gPropRusuns[i][prDbId] = 0;
        gPropRusuns[i][prOwnerCharId] = 0;
        gPropRusuns[i][prOwnerName][0] = '\0';
        gPropRusuns[i][prRentRemSec] = 0;
        gPropRusuns[i][prTxLocked] = false;
    }
    gPropRusunCount = 0;
}

stock PropRusun_FindByDbId(dbId)
{
    if (dbId <= 0) return -1;
    for (new i = 0; i < PROP_MAX_RUSUNS; i++)
    {
        if (gPropRusuns[i][prActive] && gPropRusuns[i][prDbId] == dbId) return i;
    }
    return -1;
}

stock PropRusun_FindFreeSlot()
{
    for (new i = 0; i < PROP_MAX_RUSUNS; i++)
    {
        if (!gPropRusuns[i][prActive]) return i;
    }
    return -1;
}

stock PropRusun_CountOwnedByChar(charId)
{
    if (charId <= 0) return 0;
    new cnt = 0;
    for (new i = 0; i < PROP_MAX_RUSUNS; i++)
    {
        if (gPropRusuns[i][prActive] && gPropRusuns[i][prOwnerCharId] == charId) cnt++;
    }
    return cnt;
}

stock PropRusun_RefreshVisuals(idx)
{
    if (idx < 0 || idx >= PROP_MAX_RUSUNS) return;
    PropRusun_DestroySlotVisuals(idx);
    if (!gPropRusuns[idx][prActive]) return;

    // 1. Label info pintu eksterior bawaan (0 objek tambahan; draw distance ketat 8m agar rapi di kompleks East LS)
    new lbl[192];
    if (gPropRusuns[idx][prOwnerCharId] <= 0)
    {
        format(lbl, sizeof(lbl), "{38BDF8}[RUSUN #%d · TERSEDIA]\n{FFFFFF}%s\n{4ADE80}Sewa: $%d / 30 hari",
            gPropRusuns[idx][prDbId], gPropRusuns[idx][prName], gPropRusuns[idx][prRentPrice]);
    }
    else
    {
        format(lbl, sizeof(lbl), "{38BDF8}[RUSUN #%d]%s\n{FFFFFF}%s\n{CBD5E1}Penyewa: %s",
            gPropRusuns[idx][prDbId],
            gPropRusuns[idx][prLocked] ? " {F87171}[TERKUNCI]" : " {4ADE80}[TERBUKA]",
            gPropRusuns[idx][prName],
            gPropRusuns[idx][prOwnerName]);
    }
    gPropRusuns[idx][prExtLabel] = CreateDynamic3DTextLabel(
        lbl, 0x38BDF8FF,
        gPropRusuns[idx][prExtX], gPropRusuns[idx][prExtY], gPropRusuns[idx][prExtZ] + 0.58,
        8.0, INVALID_PLAYER_ID, INVALID_VEHICLE_ID, 1,
        gPropRusuns[idx][prExtVw], gPropRusuns[idx][prExtInt]
    );

    // 2. Label pintu keluar bawaan di dalam interior Rusun (VW = 2000 + id, Int = 5)
    format(lbl, sizeof(lbl), "{38BDF8}[PINTU KELUAR]\n{FFFFFF}%s", gPropRusuns[idx][prName]);
    gPropRusuns[idx][prIntLabel] = CreateDynamic3DTextLabel(
        lbl, 0x38BDF8FF,
        gPropRusuns[idx][prIntX], gPropRusuns[idx][prIntY], gPropRusuns[idx][prIntZ] + 0.58,
        8.0, INVALID_PLAYER_ID, INVALID_VEHICLE_ID, 1,
        gPropRusuns[idx][prIntVw], gPropRusuns[idx][prIntInt]
    );

    // 3. Label lemari brankas pada lemari kayu TV bawaan interior (0 objek tambahan)
    format(lbl, sizeof(lbl), "{E7C48B}[LEMARI BRANKAS RUSUN]\n{FFFFFF}%s", gPropRusuns[idx][prName]);
    gPropRusuns[idx][prSafeLabel] = CreateDynamic3DTextLabel(
        lbl, 0xE7C48BFF,
        PROP_RUSUN_SAFE_X, PROP_RUSUN_SAFE_Y, PROP_RUSUN_SAFE_Z + 0.45,
        8.0, INVALID_PLAYER_ID, INVALID_VEHICLE_ID, 1,
        gPropRusuns[idx][prIntVw], gPropRusuns[idx][prIntInt]
    );
}

stock PropRusun_LoadFromDb()
{
    if (!Db_IsConnected()) return 0;
    // Lepas sewa rusun yang sudah jatuh tempo sebelum memuat
    mysql_tquery(gDbHandle, "UPDATE rusuns SET owner_char_id=NULL, rent_expires_at=NULL, locked=1 WHERE owner_char_id IS NOT NULL AND rent_expires_at IS NOT NULL AND rent_expires_at <= NOW()");
    mysql_tquery(
        gDbHandle,
        "SELECT r.id, r.name, COALESCE(r.owner_char_id, 0) AS owner_char_id, " \
        "COALESCE(c.name, '') AS owner_name, r.rent_price, " \
        "COALESCE(GREATEST(0, TIMESTAMPDIFF(SECOND, NOW(), r.rent_expires_at)), 0) AS rem_sec, " \
        "r.locked, r.ext_x, r.ext_y, r.ext_z, r.ext_a, r.ext_interior, r.ext_vw, " \
        "r.int_x, r.int_y, r.int_z, r.int_a, r.int_interior, r.int_vw, " \
        "COALESCE(r.storage_id, 0) AS storage_id " \
        "FROM rusuns r LEFT JOIN characters c ON c.id = r.owner_char_id " \
        "ORDER BY r.id ASC LIMIT 64",
        "OnPropRusunsLoaded", ""
    );
    return 1;
}

public OnPropRusunsLoaded()
{
    PropRusun_DestroyAll();
    new rows = cache_num_rows();
    new loaded = 0;

    for (new r = 0; r < rows && loaded < PROP_MAX_RUSUNS; r++)
    {
        new lockedInt = 1, dbId = 0, intVw = 0;
        cache_get_value_name_int(r, "id", dbId);
        if (dbId <= 0) continue;

        gPropRusuns[loaded][prActive] = true;
        gPropRusuns[loaded][prDbId] = dbId;
        cache_get_value_name(r, "name", gPropRusuns[loaded][prName], 65);
        cache_get_value_name_int(r, "owner_char_id", gPropRusuns[loaded][prOwnerCharId]);
        cache_get_value_name(r, "owner_name", gPropRusuns[loaded][prOwnerName], MAX_PLAYER_NAME + 1);
        cache_get_value_name_int(r, "rent_price", gPropRusuns[loaded][prRentPrice]);
        cache_get_value_name_int(r, "rem_sec", gPropRusuns[loaded][prRentRemSec]);
        cache_get_value_name_int(r, "locked", lockedInt);
        gPropRusuns[loaded][prLocked] = (lockedInt != 0);
        gPropRusuns[loaded][prTxLocked] = false;

        cache_get_value_name_float(r, "ext_x", gPropRusuns[loaded][prExtX]);
        cache_get_value_name_float(r, "ext_y", gPropRusuns[loaded][prExtY]);
        cache_get_value_name_float(r, "ext_z", gPropRusuns[loaded][prExtZ]);
        cache_get_value_name_float(r, "ext_a", gPropRusuns[loaded][prExtA]);
        cache_get_value_name_int(r, "ext_interior", gPropRusuns[loaded][prExtInt]);
        cache_get_value_name_int(r, "ext_vw", gPropRusuns[loaded][prExtVw]);

        cache_get_value_name_float(r, "int_x", gPropRusuns[loaded][prIntX]);
        cache_get_value_name_float(r, "int_y", gPropRusuns[loaded][prIntY]);
        cache_get_value_name_float(r, "int_z", gPropRusuns[loaded][prIntZ]);
        cache_get_value_name_float(r, "int_a", gPropRusuns[loaded][prIntA]);
        cache_get_value_name_int(r, "int_interior", gPropRusuns[loaded][prIntInt]);
        cache_get_value_name_int(r, "int_vw", intVw);
        cache_get_value_name_int(r, "storage_id", gPropRusuns[loaded][prStorageId]);

        // Wajib jaga isolasi VW = 2000 + id (tidak pernah VW=0)
        new expectedVw = PROP_VW_RUSUN_BASE + dbId;
        if (intVw != expectedVw)
        {
            intVw = expectedVw;
            new uq[160];
            mysql_format(gDbHandle, uq, sizeof(uq), "UPDATE rusuns SET int_vw=%d WHERE id=%d", expectedVw, dbId);
            mysql_tquery(gDbHandle, uq);
        }
        gPropRusuns[loaded][prIntVw] = intVw;

        PropRusun_RefreshVisuals(loaded);
        loaded++;
    }
    gPropRusunCount = loaded;
    printf("[PROP][RUSUN] Dimuat %d unit Rusun Sewa dari MariaDB (VW 2000+id).", loaded);
    return 1;
}

stock PropRusun_ExpireUnit(idx, bool:notifyOwner = true)
{
    if (idx < 0 || idx >= PROP_MAX_RUSUNS || !gPropRusuns[idx][prActive]) return;
    new prevOwner = gPropRusuns[idx][prOwnerCharId];

    gPropRusuns[idx][prOwnerCharId] = 0;
    gPropRusuns[idx][prOwnerName][0] = '\0';
    gPropRusuns[idx][prRentRemSec] = 0;
    gPropRusuns[idx][prLocked] = true;

    if (Db_IsConnected())
    {
        new q[192];
        mysql_format(gDbHandle, q, sizeof(q),
            "UPDATE rusuns SET owner_char_id=NULL, rent_expires_at=NULL, locked=1 WHERE id=%d",
            gPropRusuns[idx][prDbId]);
        mysql_tquery(gDbHandle, q);
    }

    Prop_KickInteriorOccupants(
        gPropRusuns[idx][prIntInt], gPropRusuns[idx][prIntVw],
        gPropRusuns[idx][prExtX], gPropRusuns[idx][prExtY], gPropRusuns[idx][prExtZ], gPropRusuns[idx][prExtA],
        gPropRusuns[idx][prExtInt], gPropRusuns[idx][prExtVw],
        "Masa sewa Rusun ini telah berakhir."
    );
    PropRusun_RefreshVisuals(idx);

    if (notifyOwner && prevOwner > 0)
    {
        new pid = Econ_FindOnlineByCharId(prevOwner);
        if (pid != INVALID_PLAYER_ID && IsPlayerConnected(pid))
        {
            new msg[128];
            format(msg, sizeof(msg), "Masa sewa %s telah berakhir. Barang di brankas tetap aman tersimpan.", gPropRusuns[idx][prName]);
            Hud_Notify(pid, "warning", "Sewa Rusun Berakhir", msg, 5500);
        }
    }
}

stock bool:PropRusun_Enter(playerid, rIdx)
{
    if (rIdx < 0 || rIdx >= PROP_MAX_RUSUNS || !gPropRusuns[rIdx][prActive]) return false;
    if (GetPlayerState(playerid) != PLAYER_STATE_ONFOOT)
    {
        Hud_Notify(playerid, "warning", "Rusun", "Turun dari kendaraan terlebih dahulu untuk masuk rusun.", 3200);
        return false;
    }
    if (gPropRusuns[rIdx][prOwnerCharId] <= 0)
    {
        Hud_Notify(playerid, "warning", "Rusun Belum Disewa", "Unit rusun ini belum disewa. Tahan ALT dan klik kanan pada pintu lalu pilih Info Properti untuk menyewanya.", 4000);
        return false;
    }
    if (gPropRusuns[rIdx][prLocked] && gPropRusuns[rIdx][prOwnerCharId] != gPlayer[playerid][pCharId])
    {
        Hud_Notify(playerid, "warning", "Pintu Terkunci", "Unit rusun ini sedang dikunci oleh penyewanya.", 3400);
        return false;
    }
    if (!Prop_CheckCooldown(playerid, true)) return false;

    Prop_TeleportSafe(playerid,
        gPropRusuns[rIdx][prIntX], gPropRusuns[rIdx][prIntY], gPropRusuns[rIdx][prIntZ], gPropRusuns[rIdx][prIntA],
        gPropRusuns[rIdx][prIntInt], gPropRusuns[rIdx][prIntVw], true);

    new msg[112];
    format(msg, sizeof(msg), "Memasuki %s.", gPropRusuns[rIdx][prName]);
    Hud_Notify(playerid, "info", "Rusun", msg, 2600);
    return true;
}

stock bool:PropRusun_Exit(playerid, rIdx)
{
    if (rIdx < 0 || rIdx >= PROP_MAX_RUSUNS || !gPropRusuns[rIdx][prActive]) return false;
    if (!Prop_CheckCooldown(playerid, true)) return false;

    Prop_TeleportSafe(playerid,
        gPropRusuns[rIdx][prExtX], gPropRusuns[rIdx][prExtY], gPropRusuns[rIdx][prExtZ], gPropRusuns[rIdx][prExtA],
        gPropRusuns[rIdx][prExtInt], gPropRusuns[rIdx][prExtVw], false);

    new msg[112];
    format(msg, sizeof(msg), "Keluar dari %s.", gPropRusuns[rIdx][prName]);
    Hud_Notify(playerid, "info", "Rusun", msg, 2600);
    return true;
}

stock bool:PropRusun_ToggleLock(playerid, rIdx, bool:adminOverride = false)
{
    if (rIdx < 0 || rIdx >= PROP_MAX_RUSUNS || !gPropRusuns[rIdx][prActive]) return false;
    if (!adminOverride && (gPropRusuns[rIdx][prOwnerCharId] <= 0 || gPropRusuns[rIdx][prOwnerCharId] != gPlayer[playerid][pCharId]))
    {
        Hud_Notify(playerid, "error", "Kunci Rusun", "Hanya penyewa aktif yang dapat mengunci atau membuka pintu rusun ini.", 3400);
        return false;
    }
    gPropRusuns[rIdx][prLocked] = !gPropRusuns[rIdx][prLocked];
    PropRusun_RefreshVisuals(rIdx);

    if (Db_IsConnected())
    {
        new q[160];
        mysql_format(gDbHandle, q, sizeof(q), "UPDATE rusuns SET locked=%d WHERE id=%d",
            gPropRusuns[rIdx][prLocked] ? 1 : 0, gPropRusuns[rIdx][prDbId]);
        mysql_tquery(gDbHandle, q);
    }

    new msg[112];
    format(msg, sizeof(msg), "%s sekarang %s.",
        gPropRusuns[rIdx][prName], gPropRusuns[rIdx][prLocked] ? "TERKUNCI" : "TERBUKA");
    Hud_SendToast(playerid, "info", "Kunci Rusun", msg, 3000);
    if (gPlayer[playerid][pPropertyOpen]) PropCef_SendState(playerid);
    return true;
}

stock bool:PropRusun_RentOrExtend(playerid, rIdx, E_ECON_WALLET:wallet, bool:isExtend)
{
    if (rIdx < 0 || rIdx >= PROP_MAX_RUSUNS || !gPropRusuns[rIdx][prActive]) return false;
    if (gPropRusuns[rIdx][prTxLocked] || gPropPlayer[playerid][ppTxBusy])
    {
        PropCef_SendFeedback(playerid, false, "Transaksi rusun sedang diproses. Tunggu sesaat.");
        return false;
    }
    if (!isExtend)
    {
        if (gPropRusuns[rIdx][prOwnerCharId] > 0)
        {
            PropCef_SendFeedback(playerid, false, "Unit rusun ini sudah disewa warga lain.");
            return false;
        }
        if (PropRusun_CountOwnedByChar(gPlayer[playerid][pCharId]) >= PROP_MAX_RUSUNS_PER_CHAR)
        {
            PropCef_SendFeedback(playerid, false, "Anda sudah menyewa 1 unit rusun aktif.");
            return false;
        }
    }
    else
    {
        if (gPropRusuns[rIdx][prOwnerCharId] != gPlayer[playerid][pCharId])
        {
            PropCef_SendFeedback(playerid, false, "Hanya penyewa aktif yang dapat memperpanjang sewa.");
            return false;
        }
        if (gPropRusuns[rIdx][prRentRemSec] > (PROP_RENT_MAX_EXTEND_DAYS * 86400))
        {
            PropCef_SendFeedback(playerid, false, "Masa sewa masih panjang (batas perpanjangan maksimal 90 hari).");
            return false;
        }
    }

    new price = gPropRusuns[rIdx][prRentPrice];
    if (price < 1) price = 1;
    if (wallet == ECON_WALLET_CASH && gPlayer[playerid][pCash] < price)
    {
        PropCef_SendFeedback(playerid, false, "Uang tunai Anda tidak mencukupi untuk biaya sewa rusun.");
        return false;
    }
    if (wallet == ECON_WALLET_BANK && gPlayer[playerid][pBank] < price)
    {
        PropCef_SendFeedback(playerid, false, "Saldo bank Anda tidak mencukupi untuk biaya sewa rusun.");
        return false;
    }

    new pIdx = Prop_AllocPendingTx();
    if (pIdx == -1)
    {
        PropCef_SendFeedback(playerid, false, "Antrean transaksi sedang sibuk.");
        return false;
    }

    gPropPendingTx[pIdx][ptxUsed] = true;
    gPropPendingTx[pIdx][ptxAction] = isExtend ? PROP_TX_EXTEND_RUSUN : PROP_TX_RENT_RUSUN;
    gPropPendingTx[pIdx][ptxPropType] = PROP_TYPE_RUSUN;
    gPropPendingTx[pIdx][ptxPropIdx] = rIdx;
    gPropPendingTx[pIdx][ptxPropDbId] = gPropRusuns[rIdx][prDbId];
    gPropPendingTx[pIdx][ptxCharId] = gPlayer[playerid][pCharId];
    gPropPendingTx[pIdx][ptxAmount] = price;
    gPropPendingTx[pIdx][ptxExtraInt] = 0;

    gPropRusuns[rIdx][prTxLocked] = true;
    gPropPlayer[playerid][ppTxBusy] = true;

    new note[64];
    format(note, sizeof(note), "%s Rusun #%d (30 hari)", isExtend ? "Perpanjang" : "Sewa", gPropRusuns[rIdx][prDbId]);
    if (!Econ_Charge(playerid, wallet, price, isExtend ? "prop_ext_rusun" : "prop_rent_rusun", "Pengelola Rusun", note, "OnPropEconChargeDone", pIdx))
    {
        new bool:stillPending = gPropPendingTx[pIdx][ptxUsed];
        gPropPendingTx[pIdx][ptxUsed] = false;
        gPropRusuns[rIdx][prTxLocked] = false;
        gPropPlayer[playerid][ppTxBusy] = false;
        if (stillPending)
        {
            PropCef_SendFeedback(playerid, false, "Gagal memulai transaksi pembayaran sewa.");
        }
        return false;
    }
    return true;
}

stock bool:PropRusun_Release(playerid, rIdx)
{
    if (rIdx < 0 || rIdx >= PROP_MAX_RUSUNS || !gPropRusuns[rIdx][prActive]) return false;
    if (gPropRusuns[rIdx][prOwnerCharId] != gPlayer[playerid][pCharId])
    {
        PropCef_SendFeedback(playerid, false, "Anda bukan penyewa unit rusun ini.");
        return false;
    }
    if (gPropRusuns[rIdx][prTxLocked])
    {
        PropCef_SendFeedback(playerid, false, "Tunggu transaksi selesai terlebih dahulu.");
        return false;
    }

    new summary[128];
    format(summary, sizeof(summary), "Berhenti menyewa Rusun #%d (%s)", gPropRusuns[rIdx][prDbId], gPropRusuns[rIdx][prName]);
    Db_AuditLog("property", "release_rusun", gPlayer[playerid][pUserId], gPlayer[playerid][pCharId], 0, 0, summary);

    PropRusun_ExpireUnit(rIdx, false);
    PropCef_SendFeedback(playerid, true, "Anda telah berhenti menyewa unit rusun ini.");
    PropCef_SendState(playerid);
    return true;
}

// Admin: Create Rusun
stock bool:PropRusun_AdminCreate(playerid, price, const rawName[])
{
    if (!Db_IsConnected()) return false;
    if (PropRusun_FindFreeSlot() == -1)
    {
        Hud_Notify(playerid, "error", "Admin Rusun", "Batas maksimal rusun di server telah tercapai.", 3800);
        return false;
    }
    if (price < 500 || price > 10000000)
    {
        Hud_Notify(playerid, "error", "Admin Rusun", "Harga sewa rusun harus antara $500 hingga $10.000.000.", 3800);
        return false;
    }

    new cleanName[65];
    Prop_SanitizeText(rawName, cleanName, sizeof(cleanName));
    if (strlen(cleanName) < 3) format(cleanName, sizeof(cleanName), "Rusun Kota Impian");

    new Float:x, Float:y, Float:z, Float:a;
    GetPlayerPos(playerid, x, y, z);
    GetPlayerFacingAngle(playerid, a);
    new extInt = GetPlayerInterior(playerid);
    new extVw = GetPlayerVirtualWorld(playerid);
    new tempVw = PROP_VW_RUSUN_BASE + 900 + (playerid % 90);

    new q[512];
    mysql_format(gDbHandle, q, sizeof(q),
        "INSERT INTO rusuns (name, rent_price, locked, ext_x, ext_y, ext_z, ext_a, ext_interior, ext_vw, int_x, int_y, int_z, int_a, int_interior, int_vw) " \
        "VALUES ('%e', %d, 1, %f, %f, %f, %f, %d, %d, 2233.7300, -1115.1900, 1050.8800, 0.1506, 5, %d)",
        cleanName, price, x, y, z, a, extInt, extVw, tempVw);
    mysql_tquery(gDbHandle, q, "OnPropRusunCreated", "iisiffffii",
        playerid, gPropPlayer[playerid][ppSessionSeq], cleanName, price, x, y, z, a, extInt, extVw);
    return true;
}

public OnPropRusunCreated(playerid, seq, const rName[], price, Float:ex, Float:ey, Float:ez, Float:ea, extInt, extVw)
{
    new dbId = cache_insert_id();
    if (dbId <= 0)
    {
        if (playerid >= 0 && playerid < MAX_PLAYERS && IsPlayerConnected(playerid) && gPropPlayer[playerid][ppSessionSeq] == seq)
        {
            Hud_Notify(playerid, "error", "Admin Rusun", "Gagal menyimpan rusun baru ke database.", 3800);
        }
        return 1;
    }

    new intVw = PROP_VW_RUSUN_BASE + dbId;
    if (Db_IsConnected())
    {
        new uq[160];
        mysql_format(gDbHandle, uq, sizeof(uq), "UPDATE rusuns SET int_vw=%d WHERE id=%d", intVw, dbId);
        mysql_tquery(gDbHandle, uq);
    }

    new slot = PropRusun_FindFreeSlot();
    if (slot != -1)
    {
        gPropRusuns[slot][prActive] = true;
        gPropRusuns[slot][prDbId] = dbId;
        format(gPropRusuns[slot][prName], 65, "%s", rName);
        gPropRusuns[slot][prOwnerCharId] = 0;
        gPropRusuns[slot][prOwnerName][0] = '\0';
        gPropRusuns[slot][prRentPrice] = price;
        gPropRusuns[slot][prRentRemSec] = 0;
        gPropRusuns[slot][prLocked] = true;
        gPropRusuns[slot][prTxLocked] = false;
        gPropRusuns[slot][prExtX] = ex;
        gPropRusuns[slot][prExtY] = ey;
        gPropRusuns[slot][prExtZ] = ez;
        gPropRusuns[slot][prExtA] = ea;
        gPropRusuns[slot][prExtInt] = extInt;
        gPropRusuns[slot][prExtVw] = extVw;
        gPropRusuns[slot][prIntX] = 2233.7300;
        gPropRusuns[slot][prIntY] = -1115.1900;
        gPropRusuns[slot][prIntZ] = 1050.8800;
        gPropRusuns[slot][prIntA] = 0.1506;
        gPropRusuns[slot][prIntInt] = 5;
        gPropRusuns[slot][prIntVw] = intVw;
        gPropRusuns[slot][prStorageId] = 0;
        PropRusun_RefreshVisuals(slot);
        if (slot >= gPropRusunCount) gPropRusunCount = slot + 1;
    }

    new summary[160];
    format(summary, sizeof(summary), "Membuat Rusun #%d '%s' ($%d/30 hari, VW %d)", dbId, rName, price, intVw);
    Db_AuditLog("admin", "addrusun", gPlayer[playerid][pUserId], gPlayer[playerid][pCharId], 0, 0, summary);

    if (playerid >= 0 && playerid < MAX_PLAYERS && IsPlayerConnected(playerid) && gPropPlayer[playerid][ppSessionSeq] == seq)
    {
        new msg[144];
        format(msg, sizeof(msg), "Rusun #%d '%s' dibuat ($%d/30 hari, VW %d).", dbId, rName, price, intVw);
        Hud_Notify(playerid, "success", "Admin Rusun", msg, 4200);
    }
    return 1;
}
