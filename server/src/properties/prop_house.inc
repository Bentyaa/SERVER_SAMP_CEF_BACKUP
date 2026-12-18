#if defined _SRC_PROPERTIES_HOUSE_INC
    #endinput
#endif
#define _SRC_PROPERTIES_HOUSE_INC

// Modul Rumah Pribadi (`houses` + `house_keys`):
//   - Namespace VW: int_vw = 3000 + house.id (isolasi total per rumah).
//   - Tanpa objek tambahan (0 keypad 2886, 0 brankas 2332): ox_target membidik langsung pintu bawaan & titik brankas interior.
//   - Transaksi beli, jual 50%, & ganti preset interior 100% atomik melalui Econ_Charge / Econ_Credit.

forward OnPropHousesLoaded();
forward OnPropHouseKeysLoaded();
forward OnPropHouseCreated(playerid, seq, const hName[], houseType, price, Float:ex, Float:ey, Float:ez, Float:ea, extInt, extVw);
forward OnPropHouseSoldDb(playerid, seq, hIdx, hDbId, refund, const hName[]);
forward OnPropHouseKeyLookup(playerid, seq, hIdx, hDbId, const queryName[]);
forward OnPropHouseKeyInserted(playerid, seq, hIdx, hDbId, targetCharId, const targetName[]);
forward bool:PropHouse_InsertKeyForChar(playerid, hIdx, targetCharId, const targetName[]);

stock PropHouse_DestroySlotVisuals(idx)
{
    if (idx < 0 || idx >= PROP_MAX_HOUSES) return;
    if (IsValidDynamic3DTextLabel(gPropHouses[idx][phExtLabel])) DestroyDynamic3DTextLabel(gPropHouses[idx][phExtLabel]);
    if (IsValidDynamic3DTextLabel(gPropHouses[idx][phIntLabel])) DestroyDynamic3DTextLabel(gPropHouses[idx][phIntLabel]);
    if (IsValidDynamic3DTextLabel(gPropHouses[idx][phSafeLabel])) DestroyDynamic3DTextLabel(gPropHouses[idx][phSafeLabel]);

    gPropHouses[idx][phExtLabel] = STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID;
    gPropHouses[idx][phIntLabel] = STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID;
    gPropHouses[idx][phSafeLabel] = STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID;
}

stock PropHouse_ClearKeys(idx)
{
    if (idx < 0 || idx >= PROP_MAX_HOUSES) return;
    for (new k = 0; k < PROP_MAX_KEYS_PER_HOUSE; k++)
    {
        gPropHouseKeys[idx][k][hkUsed] = false;
        gPropHouseKeys[idx][k][hkCharId] = 0;
        gPropHouseKeys[idx][k][hkCharName][0] = '\0';
    }
}

stock PropHouse_DestroyAll()
{
    for (new i = 0; i < PROP_MAX_HOUSES; i++)
    {
        PropHouse_DestroySlotVisuals(i);
        PropHouse_ClearKeys(i);
        gPropHouses[i][phActive] = false;
        gPropHouses[i][phDbId] = 0;
        gPropHouses[i][phOwnerCharId] = 0;
        gPropHouses[i][phOwnerName][0] = '\0';
        gPropHouses[i][phTxLocked] = false;
    }
    gPropHouseCount = 0;
}

stock PropHouse_FindByDbId(dbId)
{
    if (dbId <= 0) return -1;
    for (new i = 0; i < PROP_MAX_HOUSES; i++)
    {
        if (gPropHouses[i][phActive] && gPropHouses[i][phDbId] == dbId) return i;
    }
    return -1;
}

stock PropHouse_FindFreeSlot()
{
    for (new i = 0; i < PROP_MAX_HOUSES; i++)
    {
        if (!gPropHouses[i][phActive]) return i;
    }
    return -1;
}

stock PropHouse_CountOwnedByChar(charId)
{
    if (charId <= 0) return 0;
    new cnt = 0;
    for (new i = 0; i < PROP_MAX_HOUSES; i++)
    {
        if (gPropHouses[i][phActive] && gPropHouses[i][phOwnerCharId] == charId) cnt++;
    }
    return cnt;
}

stock bool:PropHouse_HasKey(idx, charId)
{
    if (idx < 0 || idx >= PROP_MAX_HOUSES || !gPropHouses[idx][phActive] || charId <= 0) return false;
    for (new k = 0; k < PROP_MAX_KEYS_PER_HOUSE; k++)
    {
        if (gPropHouseKeys[idx][k][hkUsed] && gPropHouseKeys[idx][k][hkCharId] == charId)
        {
            return true;
        }
    }
    return false;
}

stock PropHouse_CountKeys(idx)
{
    if (idx < 0 || idx >= PROP_MAX_HOUSES || !gPropHouses[idx][phActive]) return 0;
    new cnt = 0;
    for (new k = 0; k < PROP_MAX_KEYS_PER_HOUSE; k++)
    {
        if (gPropHouseKeys[idx][k][hkUsed]) cnt++;
    }
    return cnt;
}

stock bool:PropHouse_HasAccess(idx, playerid)
{
    if (idx < 0 || idx >= PROP_MAX_HOUSES || !gPropHouses[idx][phActive]) return false;
    new charId = gPlayer[playerid][pCharId];
    if (charId <= 0) return false;
    if (gPropHouses[idx][phOwnerCharId] == charId) return true;
    if (PropHouse_HasKey(idx, charId)) return true;
    return false;
}

stock PropHouse_RefreshVisuals(idx)
{
    if (idx < 0 || idx >= PROP_MAX_HOUSES) return;
    PropHouse_DestroySlotVisuals(idx);
    if (!gPropHouses[idx][phActive]) return;

    Prop_ComputeHouseSafePos(
        gPropHouses[idx][phType],
        gPropHouses[idx][phIntX], gPropHouses[idx][phIntY], gPropHouses[idx][phIntZ], gPropHouses[idx][phIntA],
        gPropHouses[idx][phIntInt],
        gPropHouses[idx][phSafeX], gPropHouses[idx][phSafeY], gPropHouses[idx][phSafeZ], gPropHouses[idx][phSafeRz]
    );

    // 1. Label info pintu eksterior bawaan (0 objek tambahan)
    new lbl[192];
    if (gPropHouses[idx][phOwnerCharId] <= 0)
    {
        format(lbl, sizeof(lbl), "{E7C48B}[RUMAH #%d · DIJUAL]\n{FFFFFF}%s\n{4ADE80}Harga: $%d",
            gPropHouses[idx][phDbId], gPropHouses[idx][phName], gPropHouses[idx][phPrice]);
    }
    else
    {
        format(lbl, sizeof(lbl), "{E7C48B}[RUMAH #%d]%s\n{FFFFFF}%s\n{CBD5E1}Pemilik: %s",
            gPropHouses[idx][phDbId],
            gPropHouses[idx][phLocked] ? " {F87171}[TERKUNCI]" : " {4ADE80}[TERBUKA]",
            gPropHouses[idx][phName],
            gPropHouses[idx][phOwnerName]);
    }
    gPropHouses[idx][phExtLabel] = CreateDynamic3DTextLabel(
        lbl, 0xE7C48BFF,
        gPropHouses[idx][phExtX], gPropHouses[idx][phExtY], gPropHouses[idx][phExtZ] + 0.62,
        10.0, INVALID_PLAYER_ID, INVALID_VEHICLE_ID, 1,
        gPropHouses[idx][phExtVw], gPropHouses[idx][phExtInt]
    );

    // 2. Label pintu keluar interior bawaan (0 objek tambahan)
    format(lbl, sizeof(lbl), "{E7C48B}[PINTU KELUAR]\n{FFFFFF}%s", gPropHouses[idx][phName]);
    gPropHouses[idx][phIntLabel] = CreateDynamic3DTextLabel(
        lbl, 0xE7C48BFF,
        gPropHouses[idx][phIntX], gPropHouses[idx][phIntY], gPropHouses[idx][phIntZ] + 0.60,
        8.0, INVALID_PLAYER_ID, INVALID_VEHICLE_ID, 1,
        gPropHouses[idx][phIntVw], gPropHouses[idx][phIntInt]
    );

    // 3. Label titik brankas interior bawaan (0 objek tambahan)
    format(lbl, sizeof(lbl), "{E7C48B}[BRANKAS RUMAH]\n{FFFFFF}%s", gPropHouses[idx][phName]);
    gPropHouses[idx][phSafeLabel] = CreateDynamic3DTextLabel(
        lbl, 0xE7C48BFF,
        gPropHouses[idx][phSafeX], gPropHouses[idx][phSafeY], gPropHouses[idx][phSafeZ] + 0.45,
        8.0, INVALID_PLAYER_ID, INVALID_VEHICLE_ID, 1,
        gPropHouses[idx][phIntVw], gPropHouses[idx][phIntInt]
    );
}

stock PropHouse_LoadFromDb()
{
    if (!Db_IsConnected()) return 0;
    mysql_tquery(
        gDbHandle,
        "SELECT h.id, h.name, h.house_type, COALESCE(h.owner_char_id, 0) AS owner_char_id, " \
        "COALESCE(c.name, '') AS owner_name, h.price, h.locked, " \
        "h.ext_x, h.ext_y, h.ext_z, h.ext_a, h.ext_interior, h.ext_vw, " \
        "h.int_x, h.int_y, h.int_z, h.int_a, h.int_interior, h.int_vw, " \
        "COALESCE(h.storage_id, 0) AS storage_id " \
        "FROM houses h LEFT JOIN characters c ON c.id = h.owner_char_id " \
        "ORDER BY h.id ASC LIMIT 128",
        "OnPropHousesLoaded", ""
    );
    return 1;
}

public OnPropHousesLoaded()
{
    PropHouse_DestroyAll();
    new rows = cache_num_rows();
    new loaded = 0;

    for (new r = 0; r < rows && loaded < PROP_MAX_HOUSES; r++)
    {
        new lockedInt = 1, dbId = 0, intVw = 0;
        cache_get_value_name_int(r, "id", dbId);
        if (dbId <= 0) continue;

        gPropHouses[loaded][phActive] = true;
        gPropHouses[loaded][phDbId] = dbId;
        cache_get_value_name(r, "name", gPropHouses[loaded][phName], 65);
        cache_get_value_name_int(r, "house_type", gPropHouses[loaded][phType]);
        cache_get_value_name_int(r, "owner_char_id", gPropHouses[loaded][phOwnerCharId]);
        cache_get_value_name(r, "owner_name", gPropHouses[loaded][phOwnerName], MAX_PLAYER_NAME + 1);
        cache_get_value_name_int(r, "price", gPropHouses[loaded][phPrice]);
        cache_get_value_name_int(r, "locked", lockedInt);
        gPropHouses[loaded][phLocked] = (lockedInt != 0);
        gPropHouses[loaded][phTxLocked] = false;

        cache_get_value_name_float(r, "ext_x", gPropHouses[loaded][phExtX]);
        cache_get_value_name_float(r, "ext_y", gPropHouses[loaded][phExtY]);
        cache_get_value_name_float(r, "ext_z", gPropHouses[loaded][phExtZ]);
        cache_get_value_name_float(r, "ext_a", gPropHouses[loaded][phExtA]);
        cache_get_value_name_int(r, "ext_interior", gPropHouses[loaded][phExtInt]);
        cache_get_value_name_int(r, "ext_vw", gPropHouses[loaded][phExtVw]);

        cache_get_value_name_float(r, "int_x", gPropHouses[loaded][phIntX]);
        cache_get_value_name_float(r, "int_y", gPropHouses[loaded][phIntY]);
        cache_get_value_name_float(r, "int_z", gPropHouses[loaded][phIntZ]);
        cache_get_value_name_float(r, "int_a", gPropHouses[loaded][phIntA]);
        cache_get_value_name_int(r, "int_interior", gPropHouses[loaded][phIntInt]);
        cache_get_value_name_int(r, "int_vw", intVw);
        cache_get_value_name_int(r, "storage_id", gPropHouses[loaded][phStorageId]);

        // Pastikan namespace VW terisolasi: 3000 + house.id
        new expectedVw = PROP_VW_HOUSE_BASE + dbId;
        if (intVw != expectedVw)
        {
            intVw = expectedVw;
            new uq[160];
            mysql_format(gDbHandle, uq, sizeof(uq), "UPDATE houses SET int_vw=%d WHERE id=%d", expectedVw, dbId);
            mysql_tquery(gDbHandle, uq);
        }
        gPropHouses[loaded][phIntVw] = intVw;

        PropHouse_RefreshVisuals(loaded);
        loaded++;
    }
    gPropHouseCount = loaded;
    printf("[PROP][HOUSE] Dimuat %d Rumah Pribadi dari MariaDB (VW 3000+id).", loaded);

    if (loaded > 0 && Db_IsConnected())
    {
        mysql_tquery(
            gDbHandle,
            "SELECT hk.house_id, hk.char_id, c.name AS char_name " \
            "FROM house_keys hk JOIN characters c ON c.id = hk.char_id " \
            "ORDER BY hk.house_id ASC, hk.granted_at ASC",
            "OnPropHouseKeysLoaded", ""
        );
    }
    return 1;
}

public OnPropHouseKeysLoaded()
{
    new rows = cache_num_rows();
    new count = 0;
    for (new r = 0; r < rows; r++)
    {
        new hDbId = 0, cId = 0;
        new cName[MAX_PLAYER_NAME + 1];
        cache_get_value_name_int(r, "house_id", hDbId);
        cache_get_value_name_int(r, "char_id", cId);
        cache_get_value_name(r, "char_name", cName, sizeof(cName));

        new hIdx = PropHouse_FindByDbId(hDbId);
        if (hIdx == -1 || cId <= 0) continue;

        for (new k = 0; k < PROP_MAX_KEYS_PER_HOUSE; k++)
        {
            if (!gPropHouseKeys[hIdx][k][hkUsed])
            {
                gPropHouseKeys[hIdx][k][hkUsed] = true;
                gPropHouseKeys[hIdx][k][hkCharId] = cId;
                format(gPropHouseKeys[hIdx][k][hkCharName], MAX_PLAYER_NAME + 1, "%s", cName);
                count++;
                break;
            }
        }
    }
    printf("[PROP][HOUSE] Dimuat %d kunci tamu (house_keys) dari MariaDB.", count);
    return 1;
}

stock bool:PropHouse_Enter(playerid, hIdx)
{
    if (hIdx < 0 || hIdx >= PROP_MAX_HOUSES || !gPropHouses[hIdx][phActive]) return false;
    if (GetPlayerState(playerid) != PLAYER_STATE_ONFOOT)
    {
        Hud_Notify(playerid, "warning", "Rumah", "Turun dari kendaraan terlebih dahulu untuk masuk rumah.", 3200);
        return false;
    }
    if (gPropHouses[hIdx][phOwnerCharId] <= 0)
    {
        Hud_Notify(playerid, "warning", "Rumah Belum Dimiliki", "Rumah ini belum memiliki pemilik. Tahan ALT dan klik kanan pada pintu lalu pilih Info Properti untuk membelinya.", 4000);
        return false;
    }
    if (gPropHouses[hIdx][phLocked] && !PropHouse_HasAccess(hIdx, playerid))
    {
        Hud_Notify(playerid, "warning", "Pintu Terkunci", "Rumah ini sedang dikunci oleh pemiliknya.", 3400);
        return false;
    }
    if (!Prop_CheckCooldown(playerid, true)) return false;

    Prop_TeleportSafe(playerid,
        gPropHouses[hIdx][phIntX], gPropHouses[hIdx][phIntY], gPropHouses[hIdx][phIntZ], gPropHouses[hIdx][phIntA],
        gPropHouses[hIdx][phIntInt], gPropHouses[hIdx][phIntVw], true);

    new msg[112];
    format(msg, sizeof(msg), "Memasuki %s.", gPropHouses[hIdx][phName]);
    Hud_Notify(playerid, "info", "Rumah", msg, 2800);
    return true;
}

stock bool:PropHouse_Exit(playerid, hIdx)
{
    if (hIdx < 0 || hIdx >= PROP_MAX_HOUSES || !gPropHouses[hIdx][phActive]) return false;
    if (!Prop_CheckCooldown(playerid, true)) return false;

    Prop_TeleportSafe(playerid,
        gPropHouses[hIdx][phExtX], gPropHouses[hIdx][phExtY], gPropHouses[hIdx][phExtZ], gPropHouses[hIdx][phExtA],
        gPropHouses[hIdx][phExtInt], gPropHouses[hIdx][phExtVw], false);

    new msg[112];
    format(msg, sizeof(msg), "Keluar dari %s.", gPropHouses[hIdx][phName]);
    Hud_Notify(playerid, "info", "Rumah", msg, 2600);
    return true;
}

stock bool:PropHouse_ToggleLock(playerid, hIdx, bool:adminOverride = false)
{
    if (hIdx < 0 || hIdx >= PROP_MAX_HOUSES || !gPropHouses[hIdx][phActive]) return false;
    if (!adminOverride && (gPropHouses[hIdx][phOwnerCharId] <= 0 || !PropHouse_HasAccess(hIdx, playerid)))
    {
        Hud_Notify(playerid, "error", "Kunci Rumah", "Hanya pemilik rumah atau pemegang kunci yang dapat mengunci atau membuka pintu ini.", 3400);
        return false;
    }
    gPropHouses[hIdx][phLocked] = !gPropHouses[hIdx][phLocked];
    PropHouse_RefreshVisuals(hIdx);

    if (Db_IsConnected())
    {
        new q[160];
        mysql_format(gDbHandle, q, sizeof(q), "UPDATE houses SET locked=%d WHERE id=%d",
            gPropHouses[hIdx][phLocked] ? 1 : 0, gPropHouses[hIdx][phDbId]);
        mysql_tquery(gDbHandle, q);
    }

    new msg[112];
    format(msg, sizeof(msg), "%s sekarang %s.",
        gPropHouses[hIdx][phName], gPropHouses[hIdx][phLocked] ? "TERKUNCI" : "TERBUKA");
    Hud_SendToast(playerid, "info", "Kunci Rumah", msg, 3000);
    if (gPlayer[playerid][pPropertyOpen]) PropCef_SendState(playerid);
    return true;
}

stock bool:PropHouse_Buy(playerid, hIdx, E_ECON_WALLET:wallet)
{
    if (hIdx < 0 || hIdx >= PROP_MAX_HOUSES || !gPropHouses[hIdx][phActive]) return false;
    if (gPropHouses[hIdx][phOwnerCharId] > 0)
    {
        PropCef_SendFeedback(playerid, false, "Rumah ini sudah dimiliki oleh warga lain.");
        return false;
    }
    if (gPropHouses[hIdx][phTxLocked] || gPropPlayer[playerid][ppTxBusy])
    {
        PropCef_SendFeedback(playerid, false, "Transaksi rumah sedang berlangsung. Tunggu sesaat.");
        return false;
    }
    if (PropHouse_CountOwnedByChar(gPlayer[playerid][pCharId]) >= PROP_MAX_HOUSES_PER_CHAR)
    {
        PropCef_SendFeedback(playerid, false, "Batas kepemilikan rumah Anda penuh (maksimal 3 rumah).");
        return false;
    }
    new price = gPropHouses[hIdx][phPrice];
    if (price < 1) price = 1;
    if (wallet == ECON_WALLET_CASH && gPlayer[playerid][pCash] < price)
    {
        PropCef_SendFeedback(playerid, false, "Uang tunai Anda tidak mencukupi untuk membeli rumah ini.");
        return false;
    }
    if (wallet == ECON_WALLET_BANK && gPlayer[playerid][pBank] < price)
    {
        PropCef_SendFeedback(playerid, false, "Saldo bank Anda tidak mencukupi untuk membeli rumah ini.");
        return false;
    }

    new pIdx = Prop_AllocPendingTx();
    if (pIdx == -1)
    {
        PropCef_SendFeedback(playerid, false, "Antrean transaksi properti sibuk. Coba sesaat lagi.");
        return false;
    }

    gPropPendingTx[pIdx][ptxUsed] = true;
    gPropPendingTx[pIdx][ptxAction] = PROP_TX_BUY_HOUSE;
    gPropPendingTx[pIdx][ptxPropType] = PROP_TYPE_HOUSE;
    gPropPendingTx[pIdx][ptxPropIdx] = hIdx;
    gPropPendingTx[pIdx][ptxPropDbId] = gPropHouses[hIdx][phDbId];
    gPropPendingTx[pIdx][ptxCharId] = gPlayer[playerid][pCharId];
    gPropPendingTx[pIdx][ptxAmount] = price;
    gPropPendingTx[pIdx][ptxExtraInt] = 0;

    gPropHouses[hIdx][phTxLocked] = true;
    gPropPlayer[playerid][ppTxBusy] = true;

    new note[64];
    format(note, sizeof(note), "Beli Rumah #%d (%s)", gPropHouses[hIdx][phDbId], gPropHouses[hIdx][phName]);
    if (!Econ_Charge(playerid, wallet, price, "prop_buy_house", "Pemda Properti", note, "OnPropEconChargeDone", pIdx))
    {
        new bool:stillPending = gPropPendingTx[pIdx][ptxUsed];
        gPropPendingTx[pIdx][ptxUsed] = false;
        gPropHouses[hIdx][phTxLocked] = false;
        gPropPlayer[playerid][ppTxBusy] = false;
        if (stillPending)
        {
            PropCef_SendFeedback(playerid, false, "Gagal memulai transaksi pembayaran.");
        }
        return false;
    }
    return true;
}

stock bool:PropHouse_Sell(playerid, hIdx)
{
    if (hIdx < 0 || hIdx >= PROP_MAX_HOUSES || !gPropHouses[hIdx][phActive]) return false;
    if (gPropHouses[hIdx][phOwnerCharId] != gPlayer[playerid][pCharId])
    {
        PropCef_SendFeedback(playerid, false, "Hanya pemilik rumah yang dapat menjual properti ini.");
        return false;
    }
    if (gPropHouses[hIdx][phTxLocked] || gPropPlayer[playerid][ppTxBusy])
    {
        PropCef_SendFeedback(playerid, false, "Transaksi properti sebelumnya masih diproses.");
        return false;
    }
    if (!Db_IsConnected())
    {
        PropCef_SendFeedback(playerid, false, "Database sedang tidak terhubung.");
        return false;
    }

    new refund = (gPropHouses[hIdx][phPrice] * PROP_SELL_REFUND_PCT) / 100;
    if (refund < 100) refund = 100;

    gPropHouses[hIdx][phTxLocked] = true;
    gPropPlayer[playerid][ppTxBusy] = true;

    new q[256];
    mysql_format(gDbHandle, q, sizeof(q),
        "UPDATE houses SET owner_char_id=NULL, locked=1, claimed_at=NULL WHERE id=%d AND owner_char_id=%d",
        gPropHouses[hIdx][phDbId], gPlayer[playerid][pCharId]);
    mysql_tquery(gDbHandle, q, "OnPropHouseSoldDb", "iiiiis",
        playerid, gPropPlayer[playerid][ppSessionSeq], hIdx, gPropHouses[hIdx][phDbId], refund, gPropHouses[hIdx][phName]);
    return true;
}

public OnPropHouseSoldDb(playerid, seq, hIdx, hDbId, refund, const hName[])
{
    if (hIdx >= 0 && hIdx < PROP_MAX_HOUSES) gPropHouses[hIdx][phTxLocked] = false;
    if (playerid < 0 || playerid >= MAX_PLAYERS || !IsPlayerConnected(playerid) || gPropPlayer[playerid][ppSessionSeq] != seq)
    {
        return 1;
    }
    if (cache_affected_rows() <= 0)
    {
        gPropPlayer[playerid][ppTxBusy] = false;
        PropCef_SendFeedback(playerid, false, "Rumah sudah terjual atau kepemilikan berubah.");
        PropCef_SendState(playerid);
        return 1;
    }

    // Lepas seluruh kunci tamu & keluarkan semua pemain dari interior rumah
    PropHouse_ClearKeys(hIdx);
    if (Db_IsConnected())
    {
        new dq[128];
        mysql_format(gDbHandle, dq, sizeof(dq), "DELETE FROM house_keys WHERE house_id=%d", hDbId);
        mysql_tquery(gDbHandle, dq);
    }

    gPropHouses[hIdx][phOwnerCharId] = 0;
    gPropHouses[hIdx][phOwnerName][0] = '\0';
    gPropHouses[hIdx][phLocked] = true;
    Prop_KickInteriorOccupants(
        gPropHouses[hIdx][phIntInt], gPropHouses[hIdx][phIntVw],
        gPropHouses[hIdx][phExtX], gPropHouses[hIdx][phExtY], gPropHouses[hIdx][phExtZ], gPropHouses[hIdx][phExtA],
        gPropHouses[hIdx][phExtInt], gPropHouses[hIdx][phExtVw],
        "Rumah ini telah dijual kembali ke Pemerintah."
    );
    PropHouse_RefreshVisuals(hIdx);

    new summary[144];
    format(summary, sizeof(summary), "Menjual Rumah #%d (%s) ke Pemerintah (refund $%d)", hDbId, hName, refund);
    Db_AuditLog("property", "sell_house", gPlayer[playerid][pUserId], gPlayer[playerid][pCharId], 0, 0, summary);

    new note[64];
    format(note, sizeof(note), "Jual Rumah #%d ke Pemerintah", hDbId);
    if (!Econ_Credit(playerid, ECON_WALLET_BANK, refund, "prop_sell_house", "Pemda Properti", note, "OnPropEconCreditDone", refund))
    {
        gPropPlayer[playerid][ppTxBusy] = false;
        PropCef_SendFeedback(playerid, false, "Rumah dilepas; gagal mengkredit dana otomatis, hubungi admin.");
    }
    return 1;
}

stock bool:PropHouse_ChangeInterior(playerid, hIdx, presetId, E_ECON_WALLET:wallet, bool:isFreeAdmin = false)
{
    if (hIdx < 0 || hIdx >= PROP_MAX_HOUSES || !gPropHouses[hIdx][phActive]) return false;
    if (presetId < 1 || presetId > PROP_MAX_HOUSE_PRESETS)
    {
        PropCef_SendFeedback(playerid, false, "Preset interior tidak valid (pilih 1 sampai 6).");
        return false;
    }
    if (!isFreeAdmin && gPropHouses[hIdx][phOwnerCharId] != gPlayer[playerid][pCharId])
    {
        PropCef_SendFeedback(playerid, false, "Hanya pemilik rumah yang dapat mengganti preset interior.");
        return false;
    }
    if (gPropHouses[hIdx][phType] == presetId && !isFreeAdmin)
    {
        PropCef_SendFeedback(playerid, false, "Rumah ini sudah menggunakan preset interior tersebut.");
        return false;
    }

    if (isFreeAdmin)
    {
        PropHouse_ApplyPreset(hIdx, presetId);
        return true;
    }

    if (gPropHouses[hIdx][phTxLocked] || gPropPlayer[playerid][ppTxBusy])
    {
        PropCef_SendFeedback(playerid, false, "Transaksi properti sebelumnya masih berjalan.");
        return false;
    }
    new fee = PROP_INTERIOR_CHANGE_FEE;
    if (wallet == ECON_WALLET_CASH && gPlayer[playerid][pCash] < fee)
    {
        PropCef_SendFeedback(playerid, false, "Uang tunai tidak mencukupi untuk biaya renovasi interior ($2.500).");
        return false;
    }
    if (wallet == ECON_WALLET_BANK && gPlayer[playerid][pBank] < fee)
    {
        PropCef_SendFeedback(playerid, false, "Saldo bank tidak mencukupi untuk biaya renovasi interior ($2.500).");
        return false;
    }

    new pIdx = Prop_AllocPendingTx();
    if (pIdx == -1)
    {
        PropCef_SendFeedback(playerid, false, "Antrean transaksi sibuk.");
        return false;
    }

    gPropPendingTx[pIdx][ptxUsed] = true;
    gPropPendingTx[pIdx][ptxAction] = PROP_TX_HOUSE_INTERIOR;
    gPropPendingTx[pIdx][ptxPropType] = PROP_TYPE_HOUSE;
    gPropPendingTx[pIdx][ptxPropIdx] = hIdx;
    gPropPendingTx[pIdx][ptxPropDbId] = gPropHouses[hIdx][phDbId];
    gPropPendingTx[pIdx][ptxCharId] = gPlayer[playerid][pCharId];
    gPropPendingTx[pIdx][ptxAmount] = fee;
    gPropPendingTx[pIdx][ptxExtraInt] = presetId;

    gPropHouses[hIdx][phTxLocked] = true;
    gPropPlayer[playerid][ppTxBusy] = true;

    new note[64];
    format(note, sizeof(note), "Renovasi Interior Rumah #%d -> Preset %d", gPropHouses[hIdx][phDbId], presetId);
    if (!Econ_Charge(playerid, wallet, fee, "prop_renov_house", "Kontraktor Kota", note, "OnPropEconChargeDone", pIdx))
    {
        new bool:stillPending = gPropPendingTx[pIdx][ptxUsed];
        gPropPendingTx[pIdx][ptxUsed] = false;
        gPropHouses[hIdx][phTxLocked] = false;
        gPropPlayer[playerid][ppTxBusy] = false;
        if (stillPending)
        {
            PropCef_SendFeedback(playerid, false, "Gagal memulai pembayaran renovasi.");
        }
        return false;
    }
    return true;
}

stock PropHouse_ApplyPreset(hIdx, presetId)
{
    if (hIdx < 0 || hIdx >= PROP_MAX_HOUSES || !gPropHouses[hIdx][phActive]) return 0;
    new pi = Prop_GetPresetIndex(presetId);
    new oldInt = gPropHouses[hIdx][phIntInt];
    new vw = gPropHouses[hIdx][phIntVw];

    gPropHouses[hIdx][phType] = gPropHousePresets[pi][phpId];
    gPropHouses[hIdx][phIntInt] = gPropHousePresets[pi][phpIntId];
    gPropHouses[hIdx][phIntX] = gPropHousePresets[pi][phpIntX];
    gPropHouses[hIdx][phIntY] = gPropHousePresets[pi][phpIntY];
    gPropHouses[hIdx][phIntZ] = gPropHousePresets[pi][phpIntZ];
    gPropHouses[hIdx][phIntA] = gPropHousePresets[pi][phpIntA];
    PropHouse_RefreshVisuals(hIdx);

    if (Db_IsConnected())
    {
        new q[384];
        mysql_format(gDbHandle, q, sizeof(q),
            "UPDATE houses SET house_type=%d, int_x=%f, int_y=%f, int_z=%f, int_a=%f, int_interior=%d WHERE id=%d",
            gPropHouses[hIdx][phType],
            gPropHouses[hIdx][phIntX], gPropHouses[hIdx][phIntY], gPropHouses[hIdx][phIntZ], gPropHouses[hIdx][phIntA],
            gPropHouses[hIdx][phIntInt], gPropHouses[hIdx][phDbId]);
        mysql_tquery(gDbHandle, q);

        // Perbarui kapasitas brankas rumah jika storage sudah pernah dibuat
        if (gPropHouses[hIdx][phStorageId] > 0)
        {
            new vSlots = 20, vWeight = 100000;
            Prop_GetHouseVaultSpec(gPropHouses[hIdx][phType], vSlots, vWeight);
            new sq[192];
            mysql_format(gDbHandle, sq, sizeof(sq),
                "UPDATE storages SET max_slots=%d, max_weight_gram=%d WHERE id=%d AND owner_type='house'",
                vSlots, vWeight, gPropHouses[hIdx][phStorageId]);
            mysql_tquery(gDbHandle, sq);
        }
    }

    // Pindahkan penghuni yang sedang berada di dalam rumah ke interior baru
    for (new idx = 0; idx < gConnectedCount; idx++)
    {
        new p = gConnectedPlayers[idx];
        if (IsPlayerConnected(p) && gPlayer[p][pLoggedIn]
            && GetPlayerVirtualWorld(p) == vw && GetPlayerInterior(p) == oldInt)
        {
            Prop_TeleportSafe(p,
                gPropHouses[hIdx][phIntX], gPropHouses[hIdx][phIntY], gPropHouses[hIdx][phIntZ], gPropHouses[hIdx][phIntA],
                gPropHouses[hIdx][phIntInt], vw, true);
        }
    }
    return 1;
}

stock bool:PropHouse_GrantKeyRequest(playerid, hIdx, const rawInput[])
{
    if (hIdx < 0 || hIdx >= PROP_MAX_HOUSES || !gPropHouses[hIdx][phActive]) return false;
    if (gPropHouses[hIdx][phOwnerCharId] != gPlayer[playerid][pCharId])
    {
        PropCef_SendFeedback(playerid, false, "Hanya pemilik rumah yang dapat memberikan kunci tamu.");
        return false;
    }
    if (PropHouse_CountKeys(hIdx) >= PROP_MAX_KEYS_PER_HOUSE)
    {
        PropCef_SendFeedback(playerid, false, "Slot kunci tamu penuh (maksimal 5 tamu per rumah).");
        return false;
    }

    new clean[48];
    Prop_SanitizeText(rawInput, clean, sizeof(clean));
    if (strlen(clean) < 1)
    {
        PropCef_SendFeedback(playerid, false, "Masukkan ID Player online atau Nama IC karakter.");
        return false;
    }

    // Cek apakah input angka murni (Player ID online)
    new bool:allDigits = true;
    for (new i = 0; clean[i] != '\0'; i++)
    {
        if (clean[i] < '0' || clean[i] > '9') { allDigits = false; break; }
    }

    if (allDigits)
    {
        new targetPid = strval(clean);
        if (targetPid < 0 || targetPid >= MAX_PLAYERS || !IsPlayerConnected(targetPid) || !gPlayer[targetPid][pLoggedIn] || gPlayer[targetPid][pCharId] <= 0)
        {
            PropCef_SendFeedback(playerid, false, "Player dengan ID tersebut tidak sedang online.");
            return false;
        }
        return PropHouse_InsertKeyForChar(playerid, hIdx, gPlayer[targetPid][pCharId], gPlayer[targetPid][pCharName]);
    }

    // Ubah spasi menjadi underscore untuk pencarian karakter IC di DB
    for (new i = 0; clean[i] != '\0'; i++)
    {
        if (clean[i] == ' ') clean[i] = '_';
    }
    if (!Db_IsConnected())
    {
        PropCef_SendFeedback(playerid, false, "Database sedang tidak aktif.");
        return false;
    }
    new q[256];
    mysql_format(gDbHandle, q, sizeof(q),
        "SELECT id, name FROM characters WHERE LOWER(name)=LOWER('%e') LIMIT 1",
        clean);
    mysql_tquery(gDbHandle, q, "OnPropHouseKeyLookup", "iiiis",
        playerid, gPropPlayer[playerid][ppSessionSeq], hIdx, gPropHouses[hIdx][phDbId], clean);
    return true;
}

public OnPropHouseKeyLookup(playerid, seq, hIdx, hDbId, const queryName[])
{
    #pragma unused queryName
    if (playerid < 0 || playerid >= MAX_PLAYERS || !IsPlayerConnected(playerid) || gPropPlayer[playerid][ppSessionSeq] != seq) return 1;
    if (hIdx < 0 || hIdx >= PROP_MAX_HOUSES || !gPropHouses[hIdx][phActive] || gPropHouses[hIdx][phDbId] != hDbId) return 1;

    if (cache_num_rows() <= 0)
    {
        PropCef_SendFeedback(playerid, false, "Karakter dengan nama tersebut tidak ditemukan di database.");
        return 1;
    }
    new targetCharId = 0;
    new targetName[MAX_PLAYER_NAME + 1];
    cache_get_value_name_int(0, "id", targetCharId);
    cache_get_value_name(0, "name", targetName, sizeof(targetName));
    PropHouse_InsertKeyForChar(playerid, hIdx, targetCharId, targetName);
    return 1;
}

stock bool:PropHouse_InsertKeyForChar(playerid, hIdx, targetCharId, const targetName[])
{
    if (targetCharId <= 0 || targetCharId == gPropHouses[hIdx][phOwnerCharId])
    {
        PropCef_SendFeedback(playerid, false, "Tidak dapat memberikan kunci tamu kepada pemilik rumah sendiri.");
        return false;
    }
    if (PropHouse_HasKey(hIdx, targetCharId))
    {
        PropCef_SendFeedback(playerid, false, "Warga tersebut sudah terdaftar sebagai pemegang kunci rumah ini.");
        return false;
    }
    if (PropHouse_CountKeys(hIdx) >= PROP_MAX_KEYS_PER_HOUSE)
    {
        PropCef_SendFeedback(playerid, false, "Slot kunci tamu sudah penuh (maksimal 5 tamu).");
        return false;
    }
    if (!Db_IsConnected()) return false;

    new q[192];
    mysql_format(gDbHandle, q, sizeof(q),
        "INSERT IGNORE INTO house_keys (house_id, char_id) VALUES (%d, %d)",
        gPropHouses[hIdx][phDbId], targetCharId);
    mysql_tquery(gDbHandle, q, "OnPropHouseKeyInserted", "iiiiis",
        playerid, gPropPlayer[playerid][ppSessionSeq], hIdx, gPropHouses[hIdx][phDbId], targetCharId, targetName);
    return true;
}

public OnPropHouseKeyInserted(playerid, seq, hIdx, hDbId, targetCharId, const targetName[])
{
    if (hIdx < 0 || hIdx >= PROP_MAX_HOUSES || !gPropHouses[hIdx][phActive] || gPropHouses[hIdx][phDbId] != hDbId) return 1;
    for (new k = 0; k < PROP_MAX_KEYS_PER_HOUSE; k++)
    {
        if (!gPropHouseKeys[hIdx][k][hkUsed])
        {
            gPropHouseKeys[hIdx][k][hkUsed] = true;
            gPropHouseKeys[hIdx][k][hkCharId] = targetCharId;
            format(gPropHouseKeys[hIdx][k][hkCharName], MAX_PLAYER_NAME + 1, "%s", targetName);
            break;
        }
    }

    new liveTarget = Econ_FindOnlineByCharId(targetCharId);
    if (liveTarget != INVALID_PLAYER_ID && IsPlayerConnected(liveTarget))
    {
        new tMsg[128];
        format(tMsg, sizeof(tMsg), "Anda menerima kunci tamu untuk %s (#%d).", gPropHouses[hIdx][phName], hDbId);
        Hud_Notify(liveTarget, "success", "Kunci Rumah", tMsg, 4200);
    }

    if (playerid >= 0 && playerid < MAX_PLAYERS && IsPlayerConnected(playerid) && gPropPlayer[playerid][ppSessionSeq] == seq)
    {
        new msg[128];
        format(msg, sizeof(msg), "Kunci tamu berhasil diberikan kepada %s.", targetName);
        PropCef_SendFeedback(playerid, true, msg);
        PropCef_SendState(playerid);
    }
    return 1;
}

stock bool:PropHouse_RevokeKey(playerid, hIdx, targetCharId)
{
    if (hIdx < 0 || hIdx >= PROP_MAX_HOUSES || !gPropHouses[hIdx][phActive]) return false;
    if (gPropHouses[hIdx][phOwnerCharId] != gPlayer[playerid][pCharId])
    {
        PropCef_SendFeedback(playerid, false, "Hanya pemilik rumah yang dapat mencabut kunci tamu.");
        return false;
    }
    new found = -1;
    for (new k = 0; k < PROP_MAX_KEYS_PER_HOUSE; k++)
    {
        if (gPropHouseKeys[hIdx][k][hkUsed] && gPropHouseKeys[hIdx][k][hkCharId] == targetCharId)
        {
            found = k;
            break;
        }
    }
    if (found == -1)
    {
        PropCef_SendFeedback(playerid, false, "Pemegang kunci tidak ditemukan.");
        return false;
    }

    new removedName[MAX_PLAYER_NAME + 1];
    format(removedName, sizeof(removedName), "%s", gPropHouseKeys[hIdx][found][hkCharName]);
    gPropHouseKeys[hIdx][found][hkUsed] = false;
    gPropHouseKeys[hIdx][found][hkCharId] = 0;
    gPropHouseKeys[hIdx][found][hkCharName][0] = '\0';

    if (Db_IsConnected())
    {
        new q[160];
        mysql_format(gDbHandle, q, sizeof(q),
            "DELETE FROM house_keys WHERE house_id=%d AND char_id=%d",
            gPropHouses[hIdx][phDbId], targetCharId);
        mysql_tquery(gDbHandle, q);
    }

    new msg[128];
    format(msg, sizeof(msg), "Kunci tamu milik %s telah dicabut.", removedName);
    PropCef_SendFeedback(playerid, true, msg);
    PropCef_SendState(playerid);
    return true;
}

// Admin: Create House
stock bool:PropHouse_AdminCreate(playerid, price, houseType, const rawName[])
{
    if (!Db_IsConnected()) return false;
    if (PropHouse_FindFreeSlot() == -1)
    {
        Hud_Notify(playerid, "error", "Admin Rumah", "Batas maksimal rumah di server telah tercapai.", 3800);
        return false;
    }
    if (price < 1000 || price > 50000000)
    {
        Hud_Notify(playerid, "error", "Admin Rumah", "Harga rumah harus antara $1.000 hingga $50.000.000.", 3800);
        return false;
    }
    if (houseType < 1 || houseType > PROP_MAX_HOUSE_PRESETS) houseType = 1;

    new cleanName[65];
    Prop_SanitizeText(rawName, cleanName, sizeof(cleanName));
    if (strlen(cleanName) < 3) format(cleanName, sizeof(cleanName), "Rumah Warga");

    new Float:x, Float:y, Float:z, Float:a;
    GetPlayerPos(playerid, x, y, z);
    GetPlayerFacingAngle(playerid, a);
    new extInt = GetPlayerInterior(playerid);
    new extVw = GetPlayerVirtualWorld(playerid);
    new pi = Prop_GetPresetIndex(houseType);

    new tempVw = PROP_VW_HOUSE_BASE + 900 + (playerid % 90);
    new q[512];
    mysql_format(gDbHandle, q, sizeof(q),
        "INSERT INTO houses (name, house_type, price, locked, ext_x, ext_y, ext_z, ext_a, ext_interior, ext_vw, int_x, int_y, int_z, int_a, int_interior, int_vw) " \
        "VALUES ('%e', %d, %d, 1, %f, %f, %f, %f, %d, %d, %f, %f, %f, %f, %d, %d)",
        cleanName, houseType, price, x, y, z, a, extInt, extVw,
        gPropHousePresets[pi][phpIntX], gPropHousePresets[pi][phpIntY], gPropHousePresets[pi][phpIntZ], gPropHousePresets[pi][phpIntA],
        gPropHousePresets[pi][phpIntId], tempVw);
    mysql_tquery(gDbHandle, q, "OnPropHouseCreated", "iisiiiffffii",
        playerid, gPropPlayer[playerid][ppSessionSeq], cleanName, houseType, price, x, y, z, a, extInt, extVw);
    return true;
}

public OnPropHouseCreated(playerid, seq, const hName[], houseType, price, Float:ex, Float:ey, Float:ez, Float:ea, extInt, extVw)
{
    new dbId = cache_insert_id();
    if (dbId <= 0)
    {
        if (playerid >= 0 && playerid < MAX_PLAYERS && IsPlayerConnected(playerid) && gPropPlayer[playerid][ppSessionSeq] == seq)
        {
            Hud_Notify(playerid, "error", "Admin Rumah", "Gagal menyimpan rumah baru ke database.", 3800);
        }
        return 1;
    }

    new intVw = PROP_VW_HOUSE_BASE + dbId;
    if (Db_IsConnected())
    {
        new uq[160];
        mysql_format(gDbHandle, uq, sizeof(uq), "UPDATE houses SET int_vw=%d WHERE id=%d", intVw, dbId);
        mysql_tquery(gDbHandle, uq);
    }

    new slot = PropHouse_FindFreeSlot();
    if (slot != -1)
    {
        new pi = Prop_GetPresetIndex(houseType);
        gPropHouses[slot][phActive] = true;
        gPropHouses[slot][phDbId] = dbId;
        format(gPropHouses[slot][phName], 65, "%s", hName);
        gPropHouses[slot][phType] = houseType;
        gPropHouses[slot][phOwnerCharId] = 0;
        gPropHouses[slot][phOwnerName][0] = '\0';
        gPropHouses[slot][phPrice] = price;
        gPropHouses[slot][phLocked] = true;
        gPropHouses[slot][phTxLocked] = false;
        gPropHouses[slot][phExtX] = ex;
        gPropHouses[slot][phExtY] = ey;
        gPropHouses[slot][phExtZ] = ez;
        gPropHouses[slot][phExtA] = ea;
        gPropHouses[slot][phExtInt] = extInt;
        gPropHouses[slot][phExtVw] = extVw;
        gPropHouses[slot][phIntX] = gPropHousePresets[pi][phpIntX];
        gPropHouses[slot][phIntY] = gPropHousePresets[pi][phpIntY];
        gPropHouses[slot][phIntZ] = gPropHousePresets[pi][phpIntZ];
        gPropHouses[slot][phIntA] = gPropHousePresets[pi][phpIntA];
        gPropHouses[slot][phIntInt] = gPropHousePresets[pi][phpIntId];
        gPropHouses[slot][phIntVw] = intVw;
        gPropHouses[slot][phStorageId] = 0;
        PropHouse_ClearKeys(slot);
        PropHouse_RefreshVisuals(slot);
        if (slot >= gPropHouseCount) gPropHouseCount = slot + 1;
    }

    new summary[160];
    format(summary, sizeof(summary), "Membuat Rumah #%d '%s' (Tipe %d, $%d, VW %d)", dbId, hName, houseType, price, intVw);
    Db_AuditLog("admin", "addhouse", gPlayer[playerid][pUserId], gPlayer[playerid][pCharId], 0, 0, summary);

    if (playerid >= 0 && playerid < MAX_PLAYERS && IsPlayerConnected(playerid) && gPropPlayer[playerid][ppSessionSeq] == seq)
    {
        new msg[160];
        format(msg, sizeof(msg), "Rumah #%d '%s' dibuat ($%d, Preset #%d, VW %d).", dbId, hName, price, houseType, intVw);
        Hud_Notify(playerid, "success", "Admin Rumah", msg, 4500);
    }
    return 1;
}

stock bool:PropHouse_AdminDelete(playerid, houseDbId)
{
    new hIdx = PropHouse_FindByDbId(houseDbId);
    if (hIdx == -1)
    {
        Hud_Notify(playerid, "error", "Admin Rumah", "ID Rumah tidak ditemukan.", 3500);
        return false;
    }

    Prop_KickInteriorOccupants(
        gPropHouses[hIdx][phIntInt], gPropHouses[hIdx][phIntVw],
        gPropHouses[hIdx][phExtX], gPropHouses[hIdx][phExtY], gPropHouses[hIdx][phExtZ], gPropHouses[hIdx][phExtA],
        gPropHouses[hIdx][phExtInt], gPropHouses[hIdx][phExtVw],
        "Rumah ini telah dihapus oleh staf admin."
    );
    PropHouse_DestroySlotVisuals(hIdx);
    PropHouse_ClearKeys(hIdx);
    gPropHouses[hIdx][phActive] = false;
    gPropHouses[hIdx][phDbId] = 0;
    gPropHouses[hIdx][phOwnerCharId] = 0;

    if (Db_IsConnected())
    {
        new q[160];
        mysql_format(gDbHandle, q, sizeof(q), "DELETE FROM houses WHERE id=%d", houseDbId);
        mysql_tquery(gDbHandle, q);
    }

    new summary[128], msg[128];
    format(summary, sizeof(summary), "Menghapus Rumah #%d", houseDbId);
    Db_AuditLog("admin", "deletehouse", gPlayer[playerid][pUserId], gPlayer[playerid][pCharId], 0, 0, summary);
    format(msg, sizeof(msg), "Rumah #%d berhasil dihapus dari dunia & database.", houseDbId);
    Hud_Notify(playerid, "success", "Admin Rumah", msg, 4000);
    return true;
}
