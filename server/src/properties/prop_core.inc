#if defined _SRC_PROPERTIES_CORE_INC
    #endinput
#endif
#define _SRC_PROPERTIES_CORE_INC

// Koordinator Inti Properti Terpadu:
//   - Lifecycle server & player, tick hitung mundur masa sewa (0 gettime()).
//   - Callback ekonomi atomik terpusat (OnPropEconChargeDone, OnPropEconCreditDone, & Prop_OnEconDbErrorRecovery).
//   - Deteksi permukaan pintu/lemari/gerbang bawaan untuk /masuk, /keluar, /kunciprop, ox_target, & storage_system.inc.

forward Prop_TryDoorInteract(playerid);
forward Prop_IsNearOpenVault(playerid, propType, propDbId);
forward Prop_OnSecondTick();
forward Prop_OnStorageLinked(propType, propDbId, storageId);
forward Prop_OnEconDbErrorRecovery();

stock Prop_ResetPlayer(playerid)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS) return;
    if (gPropPlayer[playerid][ppStreamTimer] != -1)
    {
        KillTimer(gPropPlayer[playerid][ppStreamTimer]);
        gPropPlayer[playerid][ppStreamTimer] = -1;
    }
    gPropPlayer[playerid][ppSessionSeq]++;
    gPropPlayer[playerid][ppOpenMode] = 0;
    gPropPlayer[playerid][ppOpenPropType] = PROP_TYPE_NONE;
    gPropPlayer[playerid][ppOpenPropIdx] = -1;
    gPropPlayer[playerid][ppDoorCooldownTick] = 0;
    gPropPlayer[playerid][ppActionCooldownTick] = 0;
    gPropPlayer[playerid][ppTxBusy] = false;
}

stock Prop_InitAll()
{
    for (new i = 0; i < MAX_PLAYERS; i++)
    {
        gPropPlayer[i][ppStreamTimer] = -1;
        Prop_ResetPlayer(i);
    }
    for (new i = 0; i < PROP_MAX_PENDING_TX; i++)
    {
        gPropPendingTx[i][ptxUsed] = false;
    }

    PropHouse_DestroyAll();
    PropRusun_DestroyAll();
    PropGudang_DestroyAll();
    PropGarage_DestroyAll();

    PropHouse_LoadFromDb();
    PropRusun_LoadFromDb();
    // 023 routes former warehouse entrances through Storage_InitFromDb.
    PropGarage_LoadFromDb();
}

stock Prop_DestroyAll()
{
    PropHouse_DestroyAll();
    PropRusun_DestroyAll();
    PropGudang_DestroyAll();
    PropGarage_DestroyAll();
}

stock Prop_OnPlayerConnect(playerid)
{
    Prop_ResetPlayer(playerid);
}

stock Prop_OnPlayerDisconnect(playerid)
{
    CefBridge_CloseProperty(playerid);
    Prop_ResetPlayer(playerid);
}

// Dipanggil tiap 1 detik dari OnAdminModSecondTick -> hitung mundur sewa Rusun & Gudang (tanpa gettime())
public Prop_OnSecondTick()
{
    for (new i = 0; i < PROP_MAX_RUSUNS; i++)
    {
        if (gPropRusuns[i][prActive] && gPropRusuns[i][prOwnerCharId] > 0 && gPropRusuns[i][prRentRemSec] > 0)
        {
            gPropRusuns[i][prRentRemSec]--;
            if (gPropRusuns[i][prRentRemSec] <= 0)
            {
                PropRusun_ExpireUnit(i, true);
            }
        }
    }
    for (new i = 0; i < PROP_MAX_GUDANGS; i++)
    {
        if (gPropGudangs[i][pgdActive] && gPropGudangs[i][pgdOwnerCharId] > 0 && gPropGudangs[i][pgdRentRemSec] > 0)
        {
            gPropGudangs[i][pgdRentRemSec]--;
            if (gPropGudangs[i][pgdRentRemSec] <= 0)
            {
                PropGudang_ExpireUnit(i, true);
            }
        }
    }
    return 1;
}

// Pemulihan kunci transaksi properti saat koneksi ekonomi melakukan ROLLBACK/reconnect
public Prop_OnEconDbErrorRecovery()
{
    for (new i = 0; i < PROP_MAX_PENDING_TX; i++)
    {
        gPropPendingTx[i][ptxUsed] = false;
    }
    for (new i = 0; i < PROP_MAX_HOUSES; i++) gPropHouses[i][phTxLocked] = false;
    for (new i = 0; i < PROP_MAX_RUSUNS; i++) gPropRusuns[i][prTxLocked] = false;
    for (new i = 0; i < PROP_MAX_GUDANGS; i++) gPropGudangs[i][pgdTxLocked] = false;
    for (new i = 0; i < PROP_MAX_GARAGES; i++) gPropGarages[i][pgrTxLocked] = false;
    for (new c = 0; c < gConnectedCount; c++)
    {
        new p = gConnectedPlayers[c];
        if (IsPlayerConnected(p) && gPropPlayer[p][ppTxBusy])
        {
            gPropPlayer[p][ppTxBusy] = false;
            PropCef_SendFeedback(p, false, "Transaksi properti dibatalkan karena koneksi database dipulihkan. Silakan coba lagi.");
        }
    }
    return 1;
}

// =========================================================================
// Callback Ekonomi Atomik (Econ_Charge & Econ_Credit)
// =========================================================================
public OnPropEconChargeDone(charId, playerid, bool:ok, pendIdx)
{
    if (pendIdx < 0 || pendIdx >= PROP_MAX_PENDING_TX || !gPropPendingTx[pendIdx][ptxUsed])
    {
        if (playerid != INVALID_PLAYER_ID && IsPlayerConnected(playerid)) gPropPlayer[playerid][ppTxBusy] = false;
        return 1;
    }

    new action = gPropPendingTx[pendIdx][ptxAction];
    new pType = gPropPendingTx[pendIdx][ptxPropType];
    new idx = gPropPendingTx[pendIdx][ptxPropIdx];
    new dbId = gPropPendingTx[pendIdx][ptxPropDbId];
    new amount = gPropPendingTx[pendIdx][ptxAmount];
    new extra = gPropPendingTx[pendIdx][ptxExtraInt];
    gPropPendingTx[pendIdx][ptxUsed] = false;

    // Lepas kunci transaksi properti
    if (pType == PROP_TYPE_HOUSE && idx >= 0 && idx < PROP_MAX_HOUSES) gPropHouses[idx][phTxLocked] = false;
    else if (pType == PROP_TYPE_RUSUN && idx >= 0 && idx < PROP_MAX_RUSUNS) gPropRusuns[idx][prTxLocked] = false;
    else if (pType == PROP_TYPE_GUDANG && idx >= 0 && idx < PROP_MAX_GUDANGS) gPropGudangs[idx][pgdTxLocked] = false;
    else if (pType == PROP_TYPE_GARAGE && idx >= 0 && idx < PROP_MAX_GARAGES) gPropGarages[idx][pgrTxLocked] = false;

    new bool:isOnline = (playerid != INVALID_PLAYER_ID && IsPlayerConnected(playerid) && gPlayer[playerid][pCharId] == charId);
    if (isOnline) gPropPlayer[playerid][ppTxBusy] = false;

    if (!ok)
    {
        if (isOnline)
        {
            PropCef_SendFeedback(playerid, false, "Pembayaran ditolak (saldo kurang atau transaksi lain sedang aktif).");
        }
        return 1;
    }

    new ownerName[MAX_PLAYER_NAME + 1];
    if (isOnline)
    {
        format(ownerName, sizeof(ownerName), "%s", gPlayer[playerid][pCharName]);
    }
    else
    {
        format(ownerName, sizeof(ownerName), "Warga #%d", charId);
    }

    new q[384], summary[160], msg[160];
    switch (action)
    {
        case PROP_TX_BUY_HOUSE:
        {
            if (idx >= 0 && idx < PROP_MAX_HOUSES && gPropHouses[idx][phActive] && gPropHouses[idx][phDbId] == dbId)
            {
                gPropHouses[idx][phOwnerCharId] = charId;
                format(gPropHouses[idx][phOwnerName], MAX_PLAYER_NAME + 1, "%s", ownerName);
                gPropHouses[idx][phLocked] = false;
                PropHouse_RefreshVisuals(idx);
            }
            if (Db_IsConnected())
            {
                mysql_format(gDbHandle, q, sizeof(q),
                    "UPDATE houses SET owner_char_id=%d, locked=0, claimed_at=NOW() WHERE id=%d AND owner_char_id IS NULL",
                    charId, dbId);
                mysql_tquery(gDbHandle, q);
            }
            format(summary, sizeof(summary), "Membeli Rumah #%d seharga $%d", dbId, amount);
            Db_AuditLog("property", "buy_house", isOnline ? gPlayer[playerid][pUserId] : 0, charId, 0, 0, summary);
            if (isOnline)
            {
                format(msg, sizeof(msg), "Selamat! Anda resmi memiliki Rumah #%d (%s).", dbId, gPropHouses[idx][phName]);
                PropCef_SendFeedback(playerid, true, msg);
                PropCef_SendState(playerid);
            }
        }
        case PROP_TX_HOUSE_INTERIOR:
        {
            if (idx >= 0 && idx < PROP_MAX_HOUSES && gPropHouses[idx][phActive] && gPropHouses[idx][phDbId] == dbId)
            {
                PropHouse_ApplyPreset(idx, extra);
            }
            format(summary, sizeof(summary), "Mengubah interior Rumah #%d ke Preset #%d ($%d)", dbId, extra, amount);
            Db_AuditLog("property", "house_interior", isOnline ? gPlayer[playerid][pUserId] : 0, charId, 0, 0, summary);
            if (isOnline)
            {
                new pi = Prop_GetPresetIndex(extra);
                format(msg, sizeof(msg), "Interior rumah berhasil diubah ke '%s'.", gPropHousePresets[pi][phpName]);
                PropCef_SendFeedback(playerid, true, msg);
                PropCef_SendState(playerid);
            }
        }
        case PROP_TX_RENT_RUSUN, PROP_TX_EXTEND_RUSUN:
        {
            new bool:isExt = (action == PROP_TX_EXTEND_RUSUN);
            new addSec = PROP_RENT_DAYS_PER_TERM * 86400;
            if (idx >= 0 && idx < PROP_MAX_RUSUNS && gPropRusuns[idx][prActive] && gPropRusuns[idx][prDbId] == dbId)
            {
                gPropRusuns[idx][prOwnerCharId] = charId;
                format(gPropRusuns[idx][prOwnerName], MAX_PLAYER_NAME + 1, "%s", ownerName);
                gPropRusuns[idx][prRentRemSec] = isExt ? (gPropRusuns[idx][prRentRemSec] + addSec) : addSec;
                if (!isExt) gPropRusuns[idx][prLocked] = false;
                PropRusun_RefreshVisuals(idx);
            }
            if (Db_IsConnected())
            {
                if (isExt)
                {
                    mysql_format(gDbHandle, q, sizeof(q),
                        "UPDATE rusuns SET rent_expires_at = DATE_ADD(GREATEST(NOW(), COALESCE(rent_expires_at, NOW())), INTERVAL %d DAY) WHERE id=%d AND owner_char_id=%d",
                        PROP_RENT_DAYS_PER_TERM, dbId, charId);
                }
                else
                {
                    mysql_format(gDbHandle, q, sizeof(q),
                        "UPDATE rusuns SET owner_char_id=%d, locked=0, rent_expires_at = DATE_ADD(NOW(), INTERVAL %d DAY) WHERE id=%d AND owner_char_id IS NULL",
                        charId, PROP_RENT_DAYS_PER_TERM, dbId);
                }
                mysql_tquery(gDbHandle, q);
            }
            format(summary, sizeof(summary), "%s Rusun #%d selama %d hari ($%d)", isExt ? "Perpanjang sewa" : "Menyewa", dbId, PROP_RENT_DAYS_PER_TERM, amount);
            Db_AuditLog("property", isExt ? "extend_rusun" : "rent_rusun", isOnline ? gPlayer[playerid][pUserId] : 0, charId, 0, 0, summary);
            if (isOnline)
            {
                format(msg, sizeof(msg), "%s %s berhasil (+%d hari).", isExt ? "Perpanjangan sewa" : "Sewa", gPropRusuns[idx][prName], PROP_RENT_DAYS_PER_TERM);
                PropCef_SendFeedback(playerid, true, msg);
                PropCef_SendState(playerid);
            }
        }
        case PROP_TX_RENT_GUDANG, PROP_TX_EXTEND_GUDANG:
        {
            new bool:isExt = (action == PROP_TX_EXTEND_GUDANG);
            new addSec = PROP_RENT_DAYS_PER_TERM * 86400;
            if (idx >= 0 && idx < PROP_MAX_GUDANGS && gPropGudangs[idx][pgdActive] && gPropGudangs[idx][pgdDbId] == dbId)
            {
                gPropGudangs[idx][pgdOwnerCharId] = charId;
                format(gPropGudangs[idx][pgdOwnerName], MAX_PLAYER_NAME + 1, "%s", ownerName);
                gPropGudangs[idx][pgdRentRemSec] = isExt ? (gPropGudangs[idx][pgdRentRemSec] + addSec) : addSec;
                if (!isExt) gPropGudangs[idx][pgdLocked] = false;
                PropGudang_RefreshVisuals(idx);
            }
            if (Db_IsConnected())
            {
                if (isExt)
                {
                    mysql_format(gDbHandle, q, sizeof(q),
                        "UPDATE gudangs SET rent_expires_at = DATE_ADD(GREATEST(NOW(), COALESCE(rent_expires_at, NOW())), INTERVAL %d DAY) WHERE id=%d AND owner_char_id=%d",
                        PROP_RENT_DAYS_PER_TERM, dbId, charId);
                }
                else
                {
                    mysql_format(gDbHandle, q, sizeof(q),
                        "UPDATE gudangs SET owner_char_id=%d, locked=0, rent_expires_at = DATE_ADD(NOW(), INTERVAL %d DAY) WHERE id=%d AND owner_char_id IS NULL",
                        charId, PROP_RENT_DAYS_PER_TERM, dbId);
                }
                mysql_tquery(gDbHandle, q);
            }
            format(summary, sizeof(summary), "%s Gudang #%d selama %d hari ($%d)", isExt ? "Perpanjang sewa" : "Menyewa", dbId, PROP_RENT_DAYS_PER_TERM, amount);
            Db_AuditLog("property", isExt ? "extend_gudang" : "rent_gudang", isOnline ? gPlayer[playerid][pUserId] : 0, charId, 0, 0, summary);
            if (isOnline)
            {
                format(msg, sizeof(msg), "%s %s berhasil (+%d hari).", isExt ? "Perpanjangan sewa" : "Sewa", gPropGudangs[idx][pgdName], PROP_RENT_DAYS_PER_TERM);
                PropCef_SendFeedback(playerid, true, msg);
                PropCef_SendState(playerid);
            }
        }
        case PROP_TX_BUY_GARAGE:
        {
            if (idx >= 0 && idx < PROP_MAX_GARAGES && gPropGarages[idx][pgrActive] && gPropGarages[idx][pgrDbId] == dbId)
            {
                gPropGarages[idx][pgrOwnerCharId] = charId;
                format(gPropGarages[idx][pgrOwnerName], MAX_PLAYER_NAME + 1, "%s", ownerName);
                gPropGarages[idx][pgrLocked] = false;
                PropGarage_RefreshVisuals(idx);
            }
            if (Db_IsConnected())
            {
                mysql_format(gDbHandle, q, sizeof(q),
                    "UPDATE private_garages SET owner_char_id=%d, locked=0 WHERE id=%d AND owner_char_id IS NULL",
                    charId, dbId);
                mysql_tquery(gDbHandle, q);
            }
            format(summary, sizeof(summary), "Membeli Garasi Pribadi #%d seharga $%d", dbId, amount);
            Db_AuditLog("property", "buy_garage", isOnline ? gPlayer[playerid][pUserId] : 0, charId, 0, 0, summary);
            if (isOnline)
            {
                format(msg, sizeof(msg), "Selamat! Anda resmi memiliki Garasi Pribadi #%d (%s).", dbId, gPropGarages[idx][pgrName]);
                PropCef_SendFeedback(playerid, true, msg);
                PropCef_SendState(playerid);
            }
        }
    }
    return 1;
}

public OnPropEconCreditDone(charId, playerid, bool:ok, amount)
{
    #pragma unused charId
    if (playerid == INVALID_PLAYER_ID || !IsPlayerConnected(playerid)) return 1;
    gPropPlayer[playerid][ppTxBusy] = false;
    if (ok)
    {
        new msg[128];
        format(msg, sizeof(msg), "Properti berhasil dijual. Dana $%d telah masuk ke rekening Bank Anda.", amount);
        PropCef_SendFeedback(playerid, true, msg);
        PropCef_SendState(playerid);
    }
    else
    {
        PropCef_SendFeedback(playerid, false, "Gagal mengkredit dana ke rekening bank.");
    }
    return 1;
}

public Prop_OnStorageLinked(propType, propDbId, storageId)
{
    if (storageId <= 0 || propDbId <= 0) return 0;
    new q[192];
    if (propType == PROP_TYPE_HOUSE)
    {
        new idx = PropHouse_FindByDbId(propDbId);
        if (idx != -1 && gPropHouses[idx][phStorageId] != storageId)
        {
            gPropHouses[idx][phStorageId] = storageId;
            if (Db_IsConnected())
            {
                mysql_format(gDbHandle, q, sizeof(q), "UPDATE houses SET storage_id=%d WHERE id=%d", storageId, propDbId);
                mysql_tquery(gDbHandle, q);
            }
        }
    }
    else if (propType == PROP_TYPE_RUSUN)
    {
        new idx = PropRusun_FindByDbId(propDbId);
        if (idx != -1 && gPropRusuns[idx][prStorageId] != storageId)
        {
            gPropRusuns[idx][prStorageId] = storageId;
            if (Db_IsConnected())
            {
                mysql_format(gDbHandle, q, sizeof(q), "UPDATE rusuns SET storage_id=%d WHERE id=%d", storageId, propDbId);
                mysql_tquery(gDbHandle, q);
            }
        }
    }
    else if (propType == PROP_TYPE_GUDANG)
    {
        new idx = PropGudang_FindByDbId(propDbId);
        if (idx != -1 && gPropGudangs[idx][pgdStorageId] != storageId)
        {
            gPropGudangs[idx][pgdStorageId] = storageId;
            if (Db_IsConnected())
            {
                mysql_format(gDbHandle, q, sizeof(q), "UPDATE gudangs SET storage_id=%d WHERE id=%d", storageId, propDbId);
                mysql_tquery(gDbHandle, q);
            }
        }
    }
    return 1;
}

// =========================================================================
// Deteksi Posisi Pemain (Di Dalam / Dekat Pintu / Dekat Brankas / Garasi)
// =========================================================================
stock bool:Prop_FindInside(playerid, &outType, &outIdx)
{
    new pInt = GetPlayerInterior(playerid);
    new pVw = GetPlayerVirtualWorld(playerid);
    if (pVw < PROP_VW_RUSUN_BASE) return false;

    if (pVw >= PROP_VW_RUSUN_BASE && pVw < PROP_VW_HOUSE_BASE)
    {
        for (new i = 0; i < PROP_MAX_RUSUNS; i++)
        {
            if (gPropRusuns[i][prActive] && gPropRusuns[i][prIntVw] == pVw && gPropRusuns[i][prIntInt] == pInt)
            {
                outType = PROP_TYPE_RUSUN; outIdx = i; return true;
            }
        }
    }
    else if (pVw >= PROP_VW_HOUSE_BASE && pVw < 4000)
    {
        for (new i = 0; i < PROP_MAX_HOUSES; i++)
        {
            if (gPropHouses[i][phActive] && gPropHouses[i][phIntVw] == pVw && gPropHouses[i][phIntInt] == pInt)
            {
                outType = PROP_TYPE_HOUSE; outIdx = i; return true;
            }
        }
    }
    return false;
}

stock bool:Prop_FindNearestAny(playerid, Float:maxRange, &outType, &outIdx, &bool:outIsInside)
{
    new pInt = GetPlayerInterior(playerid);
    new pVw = GetPlayerVirtualWorld(playerid);

    // 1. Cek jika sedang di dalam interior properti
    new inType = PROP_TYPE_NONE, inIdx = -1;
    if (Prop_FindInside(playerid, inType, inIdx))
    {
        outType = inType;
        outIdx = inIdx;
        outIsInside = true;
        return true;
    }

    // 2. Cek pintu eksterior terdekat
    new bestType = PROP_TYPE_NONE, bestIdx = -1;
    new Float:bestDist = maxRange + 0.01;

    for (new i = 0; i < PROP_MAX_HOUSES; i++)
    {
        if (!gPropHouses[i][phActive] || gPropHouses[i][phExtInt] != pInt || gPropHouses[i][phExtVw] != pVw) continue;
        new Float:d = GetPlayerDistanceFromPoint(playerid, gPropHouses[i][phExtX], gPropHouses[i][phExtY], gPropHouses[i][phExtZ]);
        if (d < bestDist) { bestDist = d; bestType = PROP_TYPE_HOUSE; bestIdx = i; }
    }
    for (new i = 0; i < PROP_MAX_RUSUNS; i++)
    {
        if (!gPropRusuns[i][prActive] || gPropRusuns[i][prExtInt] != pInt || gPropRusuns[i][prExtVw] != pVw) continue;
        new Float:d = GetPlayerDistanceFromPoint(playerid, gPropRusuns[i][prExtX], gPropRusuns[i][prExtY], gPropRusuns[i][prExtZ]);
        if (d < bestDist) { bestDist = d; bestType = PROP_TYPE_RUSUN; bestIdx = i; }
    }
    for (new i = 0; i < PROP_MAX_GUDANGS; i++)
    {
        if (!gPropGudangs[i][pgdActive] || gPropGudangs[i][pgdExtInt] != pInt || gPropGudangs[i][pgdExtVw] != pVw) continue;
        new Float:d = GetPlayerDistanceFromPoint(playerid, gPropGudangs[i][pgdPosX], gPropGudangs[i][pgdPosY], gPropGudangs[i][pgdPosZ]);
        if (d < bestDist) { bestDist = d; bestType = PROP_TYPE_GUDANG; bestIdx = i; }
    }
    for (new i = 0; i < PROP_MAX_GARAGES; i++)
    {
        if (!gPropGarages[i][pgrActive] || gPropGarages[i][pgrInterior] != pInt || gPropGarages[i][pgrVw] != pVw) continue;
        new Float:d = GetPlayerDistanceFromPoint(playerid, gPropGarages[i][pgrPosX], gPropGarages[i][pgrPosY], gPropGarages[i][pgrPosZ]);
        if (d < bestDist) { bestDist = d; bestType = PROP_TYPE_GARAGE; bestIdx = i; }
    }

    if (bestType == PROP_TYPE_NONE) return false;
    outType = bestType;
    outIdx = bestIdx;
    outIsInside = false;
    return true;
}

// Dipanggil dari CMD:masuk / /keluar di world_doors.inc (prioritas pintu properti jika sedang di dekat pintu properti)
public Prop_TryDoorInteract(playerid)
{
    if (!gPlayer[playerid][pLoggedIn] || !gPlayer[playerid][pSpawned] || gPlayer[playerid][pKnockedDown]) return 0;
    if (GetPlayerState(playerid) != PLAYER_STATE_ONFOOT) return 0;

    new pInt = GetPlayerInterior(playerid);
    new pVw = GetPlayerVirtualWorld(playerid);

    // 1. Cek pintu keluar interior
    new inType = PROP_TYPE_NONE, inIdx = -1;
    if (Prop_FindInside(playerid, inType, inIdx))
    {
        if (inType == PROP_TYPE_HOUSE && IsPlayerInRangeOfPoint(playerid, 2.6, gPropHouses[inIdx][phIntX], gPropHouses[inIdx][phIntY], gPropHouses[inIdx][phIntZ]))
        {
            PropHouse_Exit(playerid, inIdx);
            return 1;
        }
        if (inType == PROP_TYPE_RUSUN && IsPlayerInRangeOfPoint(playerid, 2.6, gPropRusuns[inIdx][prIntX], gPropRusuns[inIdx][prIntY], gPropRusuns[inIdx][prIntZ]))
        {
            PropRusun_Exit(playerid, inIdx);
            return 1;
        }
        return 0;
    }

    // 2. Cek pintu masuk eksterior (jarak ketat 2.3m agar presisi di kompleks rusun)
    for (new i = 0; i < PROP_MAX_HOUSES; i++)
    {
        if (gPropHouses[i][phActive] && gPropHouses[i][phExtInt] == pInt && gPropHouses[i][phExtVw] == pVw
            && IsPlayerInRangeOfPoint(playerid, 2.3, gPropHouses[i][phExtX], gPropHouses[i][phExtY], gPropHouses[i][phExtZ]))
        {
            PropHouse_Enter(playerid, i);
            return 1;
        }
    }
    for (new i = 0; i < PROP_MAX_RUSUNS; i++)
    {
        if (gPropRusuns[i][prActive] && gPropRusuns[i][prExtInt] == pInt && gPropRusuns[i][prExtVw] == pVw
            && IsPlayerInRangeOfPoint(playerid, 2.3, gPropRusuns[i][prExtX], gPropRusuns[i][prExtY], gPropRusuns[i][prExtZ]))
        {
            PropRusun_Enter(playerid, i);
            return 1;
        }
    }
    for (new i = 0; i < PROP_MAX_GUDANGS; i++)
    {
        if (gPropGudangs[i][pgdActive] && gPropGudangs[i][pgdExtInt] == pInt && gPropGudangs[i][pgdExtVw] == pVw
            && IsPlayerInRangeOfPoint(playerid, 3.0, gPropGudangs[i][pgdPosX], gPropGudangs[i][pgdPosY], gPropGudangs[i][pgdPosZ]))
        {
            Hud_Notify(playerid, "info", "Gudang Sewa", "Gudang diakses langsung dari gerbang luar. Tahan ALT dan klik kanan pada gerbang gudang.", 3800);
            return 1;
        }
    }
    return 0;
}

stock bool:Prop_OpenVault(playerid, propType, propIdx)
{
    if (!gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pKnockedDown] || IsPlayerInAnyVehicle(playerid))
    {
        PropCef_SendFeedback(playerid, false, "Tidak dapat membuka brankas/penyimpanan dalam kondisi saat ini.");
        return false;
    }
    new pInt = GetPlayerInterior(playerid);
    new pVw = GetPlayerVirtualWorld(playerid);

    if (propType == PROP_TYPE_HOUSE)
    {
        if (propIdx < 0 || propIdx >= PROP_MAX_HOUSES || !gPropHouses[propIdx][phActive])
        {
            PropCef_SendFeedback(playerid, false, "Data rumah tidak ditemukan.");
            return false;
        }
        if (pInt != gPropHouses[propIdx][phIntInt] || pVw != gPropHouses[propIdx][phIntVw])
        {
            PropCef_SendFeedback(playerid, false, "Anda harus berada di dalam rumah untuk membuka brankas.");
            return false;
        }
        if (gPropHouses[propIdx][phOwnerCharId] <= 0 || !PropHouse_HasAccess(propIdx, playerid))
        {
            PropCef_SendFeedback(playerid, false, "Hanya pemilik rumah atau pemegang kunci yang dapat membuka brankas ini.");
            return false;
        }
        if (!IsPlayerInRangeOfPoint(playerid, 4.5, gPropHouses[propIdx][phSafeX], gPropHouses[propIdx][phSafeY], gPropHouses[propIdx][phSafeZ]))
        {
            PropCef_SendFeedback(playerid, false, "Dekati titik brankas di dalam rumah untuk membukanya.");
            return false;
        }
        new vSlots = 20, vWeight = 100000;
        Prop_GetHouseVaultSpec(gPropHouses[propIdx][phType], vSlots, vWeight);
        new label[49];
        format(label, sizeof(label), "Brankas %s", gPropHouses[propIdx][phName]);
        if (gPlayer[playerid][pPropertyOpen]) CefBridge_CloseProperty(playerid);
        if (Storage_OpenPropertyVault(playerid, PROP_TYPE_HOUSE, gPropHouses[propIdx][phDbId], label, vSlots, vWeight) == 0)
        {
            Hud_Notify(playerid, "error", "Brankas Rumah", "Gagal membuka brankas rumah (database belum siap).", 3600);
            return false;
        }
        return true;
    }
    if (propType == PROP_TYPE_RUSUN)
    {
        if (propIdx < 0 || propIdx >= PROP_MAX_RUSUNS || !gPropRusuns[propIdx][prActive])
        {
            PropCef_SendFeedback(playerid, false, "Data unit rusun tidak ditemukan.");
            return false;
        }
        if (pInt != gPropRusuns[propIdx][prIntInt] || pVw != gPropRusuns[propIdx][prIntVw])
        {
            PropCef_SendFeedback(playerid, false, "Anda harus berada di dalam rusun untuk membuka lemari brankas.");
            return false;
        }
        if (gPropRusuns[propIdx][prOwnerCharId] <= 0 || gPropRusuns[propIdx][prOwnerCharId] != gPlayer[playerid][pCharId])
        {
            PropCef_SendFeedback(playerid, false, "Hanya penyewa aktif unit rusun yang dapat membuka lemari brankas ini.");
            return false;
        }
        if (!IsPlayerInRangeOfPoint(playerid, 4.5, PROP_RUSUN_SAFE_X, PROP_RUSUN_SAFE_Y, PROP_RUSUN_SAFE_Z))
        {
            PropCef_SendFeedback(playerid, false, "Dekati lemari kayu brankas di dalam rusun untuk membukanya.");
            return false;
        }
        new label[49];
        format(label, sizeof(label), "Brankas %s", gPropRusuns[propIdx][prName]);
        if (gPlayer[playerid][pPropertyOpen]) CefBridge_CloseProperty(playerid);
        if (Storage_OpenPropertyVault(playerid, PROP_TYPE_RUSUN, gPropRusuns[propIdx][prDbId], label, PROP_RUSUN_VAULT_SLOTS, PROP_RUSUN_VAULT_WEIGHT_G) == 0)
        {
            Hud_Notify(playerid, "error", "Brankas Rusun", "Gagal membuka lemari brankas rusun (database belum siap).", 3600);
            return false;
        }
        return true;
    }
    if (propType == PROP_TYPE_GUDANG)
    {
        if (propIdx < 0 || propIdx >= PROP_MAX_GUDANGS || !gPropGudangs[propIdx][pgdActive])
        {
            PropCef_SendFeedback(playerid, false, "Data gudang tidak ditemukan.");
            return false;
        }
        if (gPropGudangs[propIdx][pgdOwnerCharId] <= 0)
        {
            PropCef_SendFeedback(playerid, false, "Gudang ini belum disewa. Bidik gerbang dengan ALT + RMB lalu pilih Sewa Gudang.");
            return false;
        }
        if (gPropGudangs[propIdx][pgdOwnerCharId] != gPlayer[playerid][pCharId])
        {
            PropCef_SendFeedback(playerid, false, "Hanya penyewa gudang yang dapat membuka penyimpanan ini.");
            return false;
        }
        if (pInt != gPropGudangs[propIdx][pgdExtInt] || pVw != gPropGudangs[propIdx][pgdExtVw]
            || !IsPlayerInRangeOfPoint(playerid, 5.2, gPropGudangs[propIdx][pgdPosX], gPropGudangs[propIdx][pgdPosY], gPropGudangs[propIdx][pgdPosZ]))
        {
            PropCef_SendFeedback(playerid, false, "Dekati gerbang luar gudang untuk membuka penyimpanan.");
            return false;
        }
        new label[49];
        if (strfind(gPropGudangs[propIdx][pgdName], "Gudang", true) == 0)
        {
            format(label, sizeof(label), "%s", gPropGudangs[propIdx][pgdName]);
        }
        else
        {
            format(label, sizeof(label), "Gudang %s", gPropGudangs[propIdx][pgdName]);
        }
        if (gPlayer[playerid][pPropertyOpen]) CefBridge_CloseProperty(playerid);
        if (Storage_OpenPropertyVault(playerid, PROP_TYPE_GUDANG, gPropGudangs[propIdx][pgdDbId], label, PROP_GUDANG_VAULT_SLOTS, PROP_GUDANG_VAULT_WEIGHT_G) == 0)
        {
            Hud_Notify(playerid, "error", "Penyimpanan Gudang", "Gagal membuka penyimpanan gudang (database belum siap).", 3600);
            return false;
        }
        return true;
    }
    PropCef_SendFeedback(playerid, false, "Jenis brankas properti tidak valid.");
    return false;
}

// Dipanggil dari Storage_IsPlayerWithinOpenAnchor di storage_system.inc
public Prop_IsNearOpenVault(playerid, propType, propDbId)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS || !IsPlayerConnected(playerid)) return 0;
    new pInt = GetPlayerInterior(playerid);
    new pVw = GetPlayerVirtualWorld(playerid);

    if (propType == PROP_TYPE_HOUSE)
    {
        new idx = PropHouse_FindByDbId(propDbId);
        if (idx == -1) return 0;
        if (gPropHouses[idx][phOwnerCharId] <= 0 || !PropHouse_HasAccess(idx, playerid)) return 0;
        if (pInt != gPropHouses[idx][phIntInt] || pVw != gPropHouses[idx][phIntVw]) return 0;
        return IsPlayerInRangeOfPoint(playerid, 5.2, gPropHouses[idx][phSafeX], gPropHouses[idx][phSafeY], gPropHouses[idx][phSafeZ]) ? 1 : 0;
    }
    if (propType == PROP_TYPE_RUSUN)
    {
        new idx = PropRusun_FindByDbId(propDbId);
        if (idx == -1) return 0;
        if (gPropRusuns[idx][prOwnerCharId] <= 0 || gPropRusuns[idx][prOwnerCharId] != gPlayer[playerid][pCharId]) return 0;
        if (pInt != gPropRusuns[idx][prIntInt] || pVw != gPropRusuns[idx][prIntVw]) return 0;
        return IsPlayerInRangeOfPoint(playerid, 5.2, PROP_RUSUN_SAFE_X, PROP_RUSUN_SAFE_Y, PROP_RUSUN_SAFE_Z) ? 1 : 0;
    }
    if (propType == PROP_TYPE_GUDANG)
    {
        new idx = PropGudang_FindByDbId(propDbId);
        if (idx == -1) return 0;
        if (gPropGudangs[idx][pgdOwnerCharId] <= 0 || gPropGudangs[idx][pgdOwnerCharId] != gPlayer[playerid][pCharId]) return 0;
        if (pInt != gPropGudangs[idx][pgdExtInt] || pVw != gPropGudangs[idx][pgdExtVw]) return 0;
        return IsPlayerInRangeOfPoint(playerid, 5.6, gPropGudangs[idx][pgdPosX], gPropGudangs[idx][pgdPosY], gPropGudangs[idx][pgdPosZ]) ? 1 : 0;
    }
    return 0;
}

// =========================================================================
// Helper Pencocokan Native 3D Raycast ox_target (Permukaan Pintu/Lemari/Gerbang Bawaan)
// Encoding subPart: (propType * 1000) + propIdx
// =========================================================================
stock Prop_EncodeTargetSub(propType, propIdx)
{
    return (propType * 1000) + propIdx;
}

stock Prop_DecodeTargetSub(encoded, &propType, &propIdx)
{
    propType = encoded / 1000;
    propIdx = encoded % 1000;
}

static stock Float:Prop_Dist3D(Float:ax, Float:ay, Float:az, Float:bx, Float:by, Float:bz)
{
    new Float:dx = ax - bx;
    new Float:dy = ay - by;
    new Float:dz = az - bz;
    return floatsqroot((dx * dx) + (dy * dy) + (dz * dz));
}

static stock Float:Prop_Dist2D(Float:ax, Float:ay, Float:bx, Float:by)
{
    new Float:dx = ax - bx;
    new Float:dy = ay - by;
    return floatsqroot((dx * dx) + (dy * dy));
}

// Status akses real-time untuk membangun signature & filter opsi ox_target
stock Prop_GetTargetAccessState(playerid, pType, pIdx, &bool:outOwned, &bool:outIsAuth, &bool:outLocked)
{
    outOwned = false;
    outIsAuth = false;
    outLocked = true;
    new charId = (playerid >= 0 && playerid < MAX_PLAYERS) ? gPlayer[playerid][pCharId] : 0;

    if (pType == PROP_TYPE_HOUSE && pIdx >= 0 && pIdx < PROP_MAX_HOUSES && gPropHouses[pIdx][phActive])
    {
        outOwned = (gPropHouses[pIdx][phOwnerCharId] > 0);
        outIsAuth = (outOwned && PropHouse_HasAccess(pIdx, playerid));
        outLocked = gPropHouses[pIdx][phLocked];
    }
    else if (pType == PROP_TYPE_RUSUN && pIdx >= 0 && pIdx < PROP_MAX_RUSUNS && gPropRusuns[pIdx][prActive])
    {
        outOwned = (gPropRusuns[pIdx][prOwnerCharId] > 0);
        outIsAuth = (outOwned && charId > 0 && gPropRusuns[pIdx][prOwnerCharId] == charId);
        outLocked = gPropRusuns[pIdx][prLocked];
    }
    else if (pType == PROP_TYPE_GUDANG && pIdx >= 0 && pIdx < PROP_MAX_GUDANGS && gPropGudangs[pIdx][pgdActive])
    {
        outOwned = (gPropGudangs[pIdx][pgdOwnerCharId] > 0);
        outIsAuth = (outOwned && charId > 0 && gPropGudangs[pIdx][pgdOwnerCharId] == charId);
        outLocked = false;
    }
    else if (pType == PROP_TYPE_GARAGE && pIdx >= 0 && pIdx < PROP_MAX_GARAGES && gPropGarages[pIdx][pgrActive])
    {
        outOwned = (gPropGarages[pIdx][pgrOwnerCharId] > 0);
        outIsAuth = (outOwned && charId > 0 && gPropGarages[pIdx][pgrOwnerCharId] == charId);
        outLocked = gPropGarages[pIdx][pgrLocked];
    }
}

// Pencocokan langsung permukaan pintu/lemari/gerbang bawaan GTA:SA dari titik tumbukan 3D raycast (hx, hy, hz)
stock bool:Prop_MatchSurfaceHit(playerid, pInt, pVw, Float:hx, Float:hy, Float:hz, &outZoneCode, &outSubPart)
{
    new bestZone = 0, bestSub = 0;
    new Float:bestD = 999.0;

    // 1. Interior Rumah & Rusun: pintu keluar bawaan (zone 33) & lemari/brankas bawaan (zone 34)
    if (pVw >= PROP_VW_RUSUN_BASE)
    {
        for (new i = 0; i < PROP_MAX_HOUSES; i++)
        {
            if (!gPropHouses[i][phActive] || gPropHouses[i][phIntInt] != pInt || gPropHouses[i][phIntVw] != pVw) continue;
            if (IsPlayerInRangeOfPoint(playerid, 3.6, gPropHouses[i][phIntX], gPropHouses[i][phIntY], gPropHouses[i][phIntZ])
                && floatabs(hz - gPropHouses[i][phIntZ]) <= 1.65)
            {
                new Float:d2 = Prop_Dist2D(gPropHouses[i][phIntX], gPropHouses[i][phIntY], hx, hy);
                if (d2 <= 1.55 && d2 < bestD)
                {
                    bestD = d2; bestZone = 33; bestSub = Prop_EncodeTargetSub(PROP_TYPE_HOUSE, i);
                }
            }
            if (IsPlayerInRangeOfPoint(playerid, 3.6, gPropHouses[i][phSafeX], gPropHouses[i][phSafeY], gPropHouses[i][phSafeZ])
                && floatabs(hz - gPropHouses[i][phSafeZ]) <= 1.45)
            {
                new Float:d2 = Prop_Dist2D(gPropHouses[i][phSafeX], gPropHouses[i][phSafeY], hx, hy);
                if (d2 <= 1.65 && d2 < bestD)
                {
                    bestD = d2; bestZone = 34; bestSub = Prop_EncodeTargetSub(PROP_TYPE_HOUSE, i);
                }
            }
        }
        for (new i = 0; i < PROP_MAX_RUSUNS; i++)
        {
            if (!gPropRusuns[i][prActive] || gPropRusuns[i][prIntInt] != pInt || gPropRusuns[i][prIntVw] != pVw) continue;
            if (IsPlayerInRangeOfPoint(playerid, 3.6, gPropRusuns[i][prIntX], gPropRusuns[i][prIntY], gPropRusuns[i][prIntZ])
                && floatabs(hz - gPropRusuns[i][prIntZ]) <= 1.65)
            {
                new Float:d2 = Prop_Dist2D(gPropRusuns[i][prIntX], gPropRusuns[i][prIntY], hx, hy);
                if (d2 <= 1.55 && d2 < bestD)
                {
                    bestD = d2; bestZone = 33; bestSub = Prop_EncodeTargetSub(PROP_TYPE_RUSUN, i);
                }
            }
            if (IsPlayerInRangeOfPoint(playerid, 3.8, PROP_RUSUN_SAFE_X, PROP_RUSUN_SAFE_Y, PROP_RUSUN_SAFE_Z)
                && floatabs(hz - PROP_RUSUN_SAFE_Z) <= 1.45)
            {
                new Float:d2 = Prop_Dist2D(PROP_RUSUN_SAFE_X, PROP_RUSUN_SAFE_Y, hx, hy);
                if (d2 <= 1.65 && d2 < bestD)
                {
                    bestD = d2; bestZone = 34; bestSub = Prop_EncodeTargetSub(PROP_TYPE_RUSUN, i);
                }
            }
        }
    }

    // 2. Eksterior: pintu fisik Rumah (zone 32), pintu fisik Rusun (zone 32), gerbang/rolling door Gudang (zone 36), & Garasi Pribadi (zone 35)
    for (new i = 0; i < PROP_MAX_HOUSES; i++)
    {
        if (!gPropHouses[i][phActive] || gPropHouses[i][phExtInt] != pInt || gPropHouses[i][phExtVw] != pVw) continue;
        if (!IsPlayerInRangeOfPoint(playerid, 3.4, gPropHouses[i][phExtX], gPropHouses[i][phExtY], gPropHouses[i][phExtZ])) continue;
        if (floatabs(hz - gPropHouses[i][phExtZ]) > 1.65) continue;
        new Float:d2 = Prop_Dist2D(gPropHouses[i][phExtX], gPropHouses[i][phExtY], hx, hy);
        if (d2 <= 1.55 && d2 < bestD)
        {
            bestD = d2; bestZone = 32; bestSub = Prop_EncodeTargetSub(PROP_TYPE_HOUSE, i);
        }
    }
    for (new i = 0; i < PROP_MAX_RUSUNS; i++)
    {
        if (!gPropRusuns[i][prActive] || gPropRusuns[i][prExtInt] != pInt || gPropRusuns[i][prExtVw] != pVw) continue;
        if (!IsPlayerInRangeOfPoint(playerid, 3.2, gPropRusuns[i][prExtX], gPropRusuns[i][prExtY], gPropRusuns[i][prExtZ])) continue;
        if (floatabs(hz - gPropRusuns[i][prExtZ]) > 1.65) continue;
        new Float:d2 = Prop_Dist2D(gPropRusuns[i][prExtX], gPropRusuns[i][prExtY], hx, hy);
        if (d2 <= 1.45 && d2 < bestD)
        {
            bestD = d2; bestZone = 32; bestSub = Prop_EncodeTargetSub(PROP_TYPE_RUSUN, i);
        }
    }
    for (new i = 0; i < PROP_MAX_GUDANGS; i++)
    {
        if (!gPropGudangs[i][pgdActive] || gPropGudangs[i][pgdExtInt] != pInt || gPropGudangs[i][pgdExtVw] != pVw) continue;
        if (!IsPlayerInRangeOfPoint(playerid, 4.6, gPropGudangs[i][pgdPosX], gPropGudangs[i][pgdPosY], gPropGudangs[i][pgdPosZ])) continue;
        if (floatabs(hz - gPropGudangs[i][pgdPosZ]) > 2.15) continue;
        new Float:d2 = Prop_Dist2D(gPropGudangs[i][pgdPosX], gPropGudangs[i][pgdPosY], hx, hy);
        if (d2 <= 2.85 && d2 < bestD)
        {
            bestD = d2; bestZone = 36; bestSub = Prop_EncodeTargetSub(PROP_TYPE_GUDANG, i);
        }
    }
    for (new i = 0; i < PROP_MAX_GARAGES; i++)
    {
        if (!gPropGarages[i][pgrActive] || gPropGarages[i][pgrInterior] != pInt || gPropGarages[i][pgrVw] != pVw) continue;
        if (!IsPlayerInRangeOfPoint(playerid, 4.0, gPropGarages[i][pgrPosX], gPropGarages[i][pgrPosY], gPropGarages[i][pgrPosZ])) continue;
        if (floatabs(hz - gPropGarages[i][pgrPosZ]) > 1.75) continue;
        new Float:d2 = Prop_Dist2D(gPropGarages[i][pgrPosX], gPropGarages[i][pgrPosY], hx, hy);
        if (d2 <= 1.90 && d2 < bestD)
        {
            bestD = d2; bestZone = 35; bestSub = Prop_EncodeTargetSub(PROP_TYPE_GARAGE, i);
        }
    }

    if (bestZone == 0) return false;
    outZoneCode = bestZone;
    outSubPart = bestSub;
    return true;
}

// Pencocokan keypad fisik model 2886 (khusus Garasi Pribadi)
stock bool:Prop_MatchKeypadHit(pInt, pVw, Float:ex, Float:ey, Float:ez, &outZoneCode, &outSubPart)
{
    new bestZone = 0, bestSub = 0;
    new Float:bestD = 2.6;

    for (new i = 0; i < PROP_MAX_GARAGES; i++)
    {
        if (!gPropGarages[i][pgrActive] || gPropGarages[i][pgrInterior] != pInt || gPropGarages[i][pgrVw] != pVw) continue;
        new Float:d = Prop_Dist3D(gPropGarages[i][pgrPosX], gPropGarages[i][pgrPosY], gPropGarages[i][pgrPosZ] + 0.12, ex, ey, ez);
        if (d < bestD) { bestD = d; bestZone = 35; bestSub = Prop_EncodeTargetSub(PROP_TYPE_GARAGE, i); }
    }

    if (bestZone == 0) return false;
    outZoneCode = bestZone;
    outSubPart = bestSub;
    return true;
}

stock Prop_GetDisplayTitle(propType, propIdx, dest[], len)
{
    if (propType == PROP_TYPE_HOUSE && propIdx >= 0 && propIdx < PROP_MAX_HOUSES && gPropHouses[propIdx][phActive])
    {
        format(dest, len, "RUMAH: %s", gPropHouses[propIdx][phName]);
    }
    else if (propType == PROP_TYPE_RUSUN && propIdx >= 0 && propIdx < PROP_MAX_RUSUNS && gPropRusuns[propIdx][prActive])
    {
        format(dest, len, "RUSUN: %s", gPropRusuns[propIdx][prName]);
    }
    else if (propType == PROP_TYPE_GUDANG && propIdx >= 0 && propIdx < PROP_MAX_GUDANGS && gPropGudangs[propIdx][pgdActive])
    {
        format(dest, len, "GUDANG: %s", gPropGudangs[propIdx][pgdName]);
    }
    else if (propType == PROP_TYPE_GARAGE && propIdx >= 0 && propIdx < PROP_MAX_GARAGES && gPropGarages[propIdx][pgrActive])
    {
        format(dest, len, "GARASI PRIBADI: %s", gPropGarages[propIdx][pgrName]);
    }
    else
    {
        format(dest, len, "PROPERTI");
    }
}

stock bool:Prop_HandleOxTargetAction(playerid, const action[], encodedSub)
{
    new pType, pIdx;
    Prop_DecodeTargetSub(encodedSub, pType, pIdx);

    if (!strcmp(action, "prop_info", true))
    {
        PropCef_OpenDetail(playerid, pType, pIdx);
        return true;
    }
    if (!strcmp(action, "prop_enter", true))
    {
        if (pType == PROP_TYPE_HOUSE) PropHouse_Enter(playerid, pIdx);
        else if (pType == PROP_TYPE_RUSUN) PropRusun_Enter(playerid, pIdx);
        return true;
    }
    if (!strcmp(action, "prop_exit", true))
    {
        if (pType == PROP_TYPE_HOUSE) PropHouse_Exit(playerid, pIdx);
        else if (pType == PROP_TYPE_RUSUN) PropRusun_Exit(playerid, pIdx);
        return true;
    }
    if (!strcmp(action, "prop_lock", true))
    {
        if (pType == PROP_TYPE_HOUSE) PropHouse_ToggleLock(playerid, pIdx);
        else if (pType == PROP_TYPE_RUSUN) PropRusun_ToggleLock(playerid, pIdx);
        else if (pType == PROP_TYPE_GARAGE) PropGarage_ToggleLock(playerid, pIdx);
        return true;
    }
    if (!strcmp(action, "prop_vault", true))
    {
        Prop_OpenVault(playerid, pType, pIdx);
        return true;
    }
    if (!strcmp(action, "prop_garage_open", true))
    {
        PropGarage_OpenVehicleUi(playerid, pIdx);
        return true;
    }
    return false;
}
