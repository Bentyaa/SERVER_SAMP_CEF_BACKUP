#if defined _SRC_PROPERTIES_CMDS_INC
    #endinput
#endif
#define _SRC_PROPERTIES_CMDS_INC

// Perintah Pemain & Admin Sistem Properti Terpadu:
//   - Pemain: /properti, /kuncirumah (/kunciprop), /customint (preset 1..6), serta /masuk & /keluar (terhubung via world_doors.inc).
//   - Admin (Lv 4+): /addhouse, /edithouse, /deletehouse, /addrusun, /editrusun, /addgudang, /editgudang, /addgarage, /editgarage.
//   - Admin Teleport (Lv 1+): /gotohouse, /gotorusun, /gotogudang, /gotopgarage.

// =========================================================================
// 1. Perintah Pemain
// =========================================================================
CMD:properti(playerid, const params[])
{
    #pragma unused params
    if (!gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pKnockedDown]) return 1;

    // /properti HANYA membuka daftar "Properti Saya" (info/kelola properti di lokasi wajib via Otot Mata ALT)
    PropCef_OpenMyList(playerid);
    return 1;
}
alias:properti("myprop", "rumah", "rusun", "gudang")

CMD:kunciprop(playerid, const params[])
{
    #pragma unused params
    if (!gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pKnockedDown]) return 1;

    new pType = PROP_TYPE_NONE, pIdx = -1, bool:isIn = false;
    if (!Prop_FindNearestAny(playerid, 3.5, pType, pIdx, isIn))
    {
        Hud_Notify(playerid, "warning", "Kunci Properti", "Anda tidak berada di dekat pintu properti mana pun.", 3400);
        return 1;
    }
    if (pType == PROP_TYPE_HOUSE) PropHouse_ToggleLock(playerid, pIdx);
    else if (pType == PROP_TYPE_RUSUN) PropRusun_ToggleLock(playerid, pIdx);
    else if (pType == PROP_TYPE_GUDANG) Hud_Notify(playerid, "info", "Gudang Sewa", "Gudang diakses langsung dari gerbang luar tanpa kunci pintu.", 3600);
    else if (pType == PROP_TYPE_GARAGE) PropGarage_ToggleLock(playerid, pIdx);
    return 1;
}
alias:kunciprop("kuncirumah", "lockhouse", "lockprop")

CMD:customint(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pKnockedDown]) return 1;

    // Mode Admin (Lv 4+): /customint [house_id] [preset 1-6] ATAU /customint [house_id] [x] [y] [z] [a] [int_id]
    if (Econ_HasAdminLevel(playerid, 4))
    {
        new hid, Float:ix, Float:iy, Float:iz, Float:ia, intId;
        if (!sscanf(params, "dffffd", hid, ix, iy, iz, ia, intId))
        {
            new hIdx = PropHouse_FindByDbId(hid);
            if (hIdx == -1)
            {
                Hud_Notify(playerid, "error", "Custom Interior", "ID Rumah tidak ditemukan.", 3400);
                return 1;
            }
            gPropHouses[hIdx][phIntX] = ix;
            gPropHouses[hIdx][phIntY] = iy;
            gPropHouses[hIdx][phIntZ] = iz;
            gPropHouses[hIdx][phIntA] = ia;
            gPropHouses[hIdx][phIntInt] = intId;
            PropHouse_RefreshVisuals(hIdx);

            if (Db_IsConnected())
            {
                new q[384];
                mysql_format(gDbHandle, q, sizeof(q),
                    "UPDATE houses SET int_x=%f, int_y=%f, int_z=%f, int_a=%f, int_interior=%d WHERE id=%d",
                    ix, iy, iz, ia, intId, hid);
                mysql_tquery(gDbHandle, q);
            }
            new summary[160], msg[144];
            format(summary, sizeof(summary), "Custom interior Rumah #%d -> Int %d (%.1f, %.1f, %.1f)", hid, intId, ix, iy, iz);
            Db_AuditLog("admin", "customint", gPlayer[playerid][pUserId], gPlayer[playerid][pCharId], 0, 0, summary);
            format(msg, sizeof(msg), "Interior Rumah #%d diatur ke Int %d (%.1f, %.1f, %.1f).", hid, intId, ix, iy, iz);
            Hud_Notify(playerid, "success", "Custom Interior", msg, 4200);
            return 1;
        }
        new presetId;
        if (!sscanf(params, "dd", hid, presetId))
        {
            new hIdx = PropHouse_FindByDbId(hid);
            if (hIdx == -1)
            {
                Hud_Notify(playerid, "error", "Custom Interior", "ID Rumah tidak ditemukan.", 3400);
                return 1;
            }
            if (presetId < 1 || presetId > PROP_MAX_HOUSE_PRESETS)
            {
                Hud_Notify(playerid, "warning", "Custom Interior", "Preset harus bernilai 1 sampai 6.", 3400);
                return 1;
            }
            PropHouse_ChangeInterior(playerid, hIdx, presetId, ECON_WALLET_CASH, true);
            new msg[128];
            format(msg, sizeof(msg), "Interior Rumah #%d diubah ke Preset #%d (%s).", hid, presetId, gPropHousePresets[presetId - 1][phpName]);
            Hud_Notify(playerid, "success", "Custom Interior", msg, 4000);
            return 1;
        }
    }

    // Mode Pemilik Rumah: /customint [preset 1-6] (saat di dekat/dalam rumah sendiri)
    new pType = PROP_TYPE_NONE, pIdx = -1, bool:isIn = false;
    if (!Prop_FindNearestAny(playerid, 4.0, pType, pIdx, isIn) || pType != PROP_TYPE_HOUSE)
    {
        Hud_Notify(playerid, "info", "Penggunaan /customint",
            Econ_HasAdminLevel(playerid, 4)
                ? "Admin: /customint [house_id] [preset 1-6] atau /customint [house_id] [x] [y] [z] [a] [int]"
                : "Berdirilah di dekat/dalam rumah Anda lalu gunakan /customint [preset 1-6] atau lewat UI Properti.",
            4800);
        return 1;
    }

    new presetId = 0;
    if (sscanf(params, "d", presetId) || presetId < 1 || presetId > PROP_MAX_HOUSE_PRESETS)
    {
        Hud_Notify(playerid, "info", "Preset Interior Rumah ($2.500)",
            "Gunakan /customint [1-6]: 1=Studio, 2=Minimalis, 3=Keluarga, 4=Apartemen, 5=Villa, 6=Mansion.", 5500);
        return 1;
    }
    new E_ECON_WALLET:w = (gPlayer[playerid][pCash] >= PROP_INTERIOR_CHANGE_FEE) ? ECON_WALLET_CASH : ECON_WALLET_BANK;
    PropHouse_ChangeInterior(playerid, pIdx, presetId, w, false);
    return 1;
}

// =========================================================================
// 2. Perintah Admin Rumah (Lv 4+): /addhouse, /edithouse, /deletehouse, /gotohouse
// =========================================================================
CMD:addhouse(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn]) return 1;
    if (!Econ_HasAdminLevel(playerid, 4))
    {
        Admin_LogAuthDenied(playerid, "cmd:addhouse");
        Hud_Notify(playerid, "error", "Akses Ditolak", "Perintah /addhouse khusus Head Admin (Level 4+).", 3800);
        return 1;
    }
    new price, houseType, rawName[65];
    if (sscanf(params, "ddS(Rumah Warga)[65]", price, houseType, rawName))
    {
        Hud_Notify(playerid, "info", "Penggunaan /addhouse", "/addhouse [harga] [preset 1-6] [nama rumah]", 4500);
        return 1;
    }
    PropHouse_AdminCreate(playerid, price, houseType, rawName);
    return 1;
}

CMD:edithouse(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn]) return 1;
    if (!Econ_HasAdminLevel(playerid, 4))
    {
        Admin_LogAuthDenied(playerid, "cmd:edithouse");
        Hud_Notify(playerid, "error", "Akses Ditolak", "Perintah /edithouse khusus Head Admin (Level 4+).", 3800);
        return 1;
    }

    new hid, opt[24], val[65];
    if (sscanf(params, "ds[24]S()[65]", hid, opt, val))
    {
        Hud_Notify(playerid, "info", "Penggunaan /edithouse", "/edithouse [id] [name|price|location|type|owner|reset|lock] [nilai]", 5000);
        return 1;
    }
    new hIdx = PropHouse_FindByDbId(hid);
    if (hIdx == -1)
    {
        Hud_Notify(playerid, "error", "Admin Rumah", "ID Rumah tidak ditemukan.", 3400);
        return 1;
    }

    new q[384], msg[144], summary[160];
    if (!strcmp(opt, "name", true))
    {
        new clean[65];
        Prop_SanitizeText(val, clean, sizeof(clean));
        if (strlen(clean) < 3) { Hud_Notify(playerid, "error", "Admin Rumah", "Nama minimal 3 karakter.", 3200); return 1; }
        format(gPropHouses[hIdx][phName], 65, "%s", clean);
        PropHouse_RefreshVisuals(hIdx);
        if (Db_IsConnected()) { mysql_format(gDbHandle, q, sizeof(q), "UPDATE houses SET name='%e' WHERE id=%d", clean, hid); mysql_tquery(gDbHandle, q); }
        format(msg, sizeof(msg), "Nama Rumah #%d diubah menjadi '%s'.", hid, clean);
    }
    else if (!strcmp(opt, "price", true))
    {
        new newPrice = strval(val);
        if (newPrice < 1000 || newPrice > 50000000) { Hud_Notify(playerid, "error", "Admin Rumah", "Harga harus $1.000 - $50.000.000.", 3200); return 1; }
        gPropHouses[hIdx][phPrice] = newPrice;
        PropHouse_RefreshVisuals(hIdx);
        if (Db_IsConnected()) { mysql_format(gDbHandle, q, sizeof(q), "UPDATE houses SET price=%d WHERE id=%d", newPrice, hid); mysql_tquery(gDbHandle, q); }
        format(msg, sizeof(msg), "Harga Rumah #%d diubah menjadi $%d.", hid, newPrice);
    }
    else if (!strcmp(opt, "location", true))
    {
        GetPlayerPos(playerid, gPropHouses[hIdx][phExtX], gPropHouses[hIdx][phExtY], gPropHouses[hIdx][phExtZ]);
        GetPlayerFacingAngle(playerid, gPropHouses[hIdx][phExtA]);
        gPropHouses[hIdx][phExtInt] = GetPlayerInterior(playerid);
        gPropHouses[hIdx][phExtVw] = GetPlayerVirtualWorld(playerid);
        PropHouse_RefreshVisuals(hIdx);
        if (Db_IsConnected())
        {
            mysql_format(gDbHandle, q, sizeof(q),
                "UPDATE houses SET ext_x=%f, ext_y=%f, ext_z=%f, ext_a=%f, ext_interior=%d, ext_vw=%d WHERE id=%d",
                gPropHouses[hIdx][phExtX], gPropHouses[hIdx][phExtY], gPropHouses[hIdx][phExtZ], gPropHouses[hIdx][phExtA],
                gPropHouses[hIdx][phExtInt], gPropHouses[hIdx][phExtVw], hid);
            mysql_tquery(gDbHandle, q);
        }
        format(msg, sizeof(msg), "Posisi pintu eksterior Rumah #%d diperbarui ke lokasi Anda.", hid);
    }
    else if (!strcmp(opt, "type", true))
    {
        new presetId = strval(val);
        if (presetId < 1 || presetId > PROP_MAX_HOUSE_PRESETS) { Hud_Notify(playerid, "error", "Admin Rumah", "Preset harus 1..6.", 3200); return 1; }
        PropHouse_ApplyPreset(hIdx, presetId);
        format(msg, sizeof(msg), "Tipe interior Rumah #%d diubah ke Preset #%d (%s).", hid, presetId, gPropHousePresets[presetId - 1][phpName]);
    }
    else if (!strcmp(opt, "owner", true))
    {
        new targetPid = INVALID_PLAYER_ID;
        if (sscanf(val, "u", targetPid) || targetPid == INVALID_PLAYER_ID || !IsPlayerConnected(targetPid) || !gPlayer[targetPid][pLoggedIn])
        {
            Hud_Notify(playerid, "error", "Admin Rumah", "Gunakan /edithouse [id] owner [playerid online].", 3600);
            return 1;
        }
        gPropHouses[hIdx][phOwnerCharId] = gPlayer[targetPid][pCharId];
        format(gPropHouses[hIdx][phOwnerName], MAX_PLAYER_NAME + 1, "%s", gPlayer[targetPid][pCharName]);
        PropHouse_RefreshVisuals(hIdx);
        if (Db_IsConnected())
        {
            mysql_format(gDbHandle, q, sizeof(q), "UPDATE houses SET owner_char_id=%d, claimed_at=NOW() WHERE id=%d",
                gPlayer[targetPid][pCharId], hid);
            mysql_tquery(gDbHandle, q);
        }
        format(msg, sizeof(msg), "Pemilik Rumah #%d ditetapkan ke %s.", hid, gPlayer[targetPid][pCharName]);
    }
    else if (!strcmp(opt, "reset", true))
    {
        PropHouse_ClearKeys(hIdx);
        gPropHouses[hIdx][phOwnerCharId] = 0;
        gPropHouses[hIdx][phOwnerName][0] = '\0';
        gPropHouses[hIdx][phLocked] = true;
        Prop_KickInteriorOccupants(gPropHouses[hIdx][phIntInt], gPropHouses[hIdx][phIntVw],
            gPropHouses[hIdx][phExtX], gPropHouses[hIdx][phExtY], gPropHouses[hIdx][phExtZ], gPropHouses[hIdx][phExtA],
            gPropHouses[hIdx][phExtInt], gPropHouses[hIdx][phExtVw], "Kepemilikan rumah di-reset oleh admin.");
        PropHouse_RefreshVisuals(hIdx);
        if (Db_IsConnected())
        {
            mysql_format(gDbHandle, q, sizeof(q), "UPDATE houses SET owner_char_id=NULL, locked=1, claimed_at=NULL WHERE id=%d", hid);
            mysql_tquery(gDbHandle, q);
            mysql_format(gDbHandle, q, sizeof(q), "DELETE FROM house_keys WHERE house_id=%d", hid);
            mysql_tquery(gDbHandle, q);
        }
        format(msg, sizeof(msg), "Kepemilikan & kunci tamu Rumah #%d telah di-reset.", hid);
    }
    else if (!strcmp(opt, "lock", true))
    {
        PropHouse_ToggleLock(playerid, hIdx, true);
        return 1;
    }
    else
    {
        Hud_Notify(playerid, "info", "Penggunaan /edithouse", "Opsi valid: name, price, location, type, owner, reset, lock.", 4200);
        return 1;
    }

    format(summary, sizeof(summary), "Edit Rumah #%d (%s): %s", hid, opt, msg);
    Db_AuditLog("admin", "edithouse", gPlayer[playerid][pUserId], gPlayer[playerid][pCharId], 0, 0, summary);
    Hud_Notify(playerid, "success", "Admin Rumah", msg, 4000);
    return 1;
}

CMD:deletehouse(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn]) return 1;
    if (!Econ_HasAdminLevel(playerid, 4))
    {
        Admin_LogAuthDenied(playerid, "cmd:deletehouse");
        Hud_Notify(playerid, "error", "Akses Ditolak", "Perintah /deletehouse khusus Head Admin (Level 4+).", 3800);
        return 1;
    }
    new hid;
    if (sscanf(params, "d", hid) || hid <= 0)
    {
        Hud_Notify(playerid, "info", "Penggunaan /deletehouse", "/deletehouse [house_id]", 3600);
        return 1;
    }
    PropHouse_AdminDelete(playerid, hid);
    return 1;
}
alias:deletehouse("delhouse")

CMD:gotohouse(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn]) return 1;
    if (!Admin_HasActionPerm(playerid, ACT_GOTO))
    {
        Admin_LogAuthDenied(playerid, "cmd:gotohouse");
        Hud_Notify(playerid, "error", "Akses Ditolak", "Minimal Helper (Level 1).", 3400);
        return 1;
    }
    new hid;
    if (sscanf(params, "d", hid) || hid <= 0) { Hud_Notify(playerid, "info", "Penggunaan", "/gotohouse [id]", 3400); return 1; }
    new hIdx = PropHouse_FindByDbId(hid);
    if (hIdx == -1) { Hud_Notify(playerid, "error", "Teleport", "ID Rumah tidak ditemukan.", 3400); return 1; }

    AdminWorld_SaveBackPos(playerid);
    Prop_TeleportSafe(playerid, gPropHouses[hIdx][phExtX], gPropHouses[hIdx][phExtY], gPropHouses[hIdx][phExtZ], gPropHouses[hIdx][phExtA],
        gPropHouses[hIdx][phExtInt], gPropHouses[hIdx][phExtVw], false);
    new msg[112];
    format(msg, sizeof(msg), "Teleport ke Rumah #%d (%s).", hid, gPropHouses[hIdx][phName]);
    Hud_Notify(playerid, "success", "Teleport Rumah", msg, 3400);
    return 1;
}

// =========================================================================
// 3. Perintah Admin Rusun (Lv 4+): /addrusun, /editrusun, /gotorusun
// =========================================================================
CMD:addrusun(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn]) return 1;
    if (!Econ_HasAdminLevel(playerid, 4))
    {
        Admin_LogAuthDenied(playerid, "cmd:addrusun");
        Hud_Notify(playerid, "error", "Akses Ditolak", "Perintah /addrusun khusus Head Admin (Level 4+).", 3800);
        return 1;
    }
    new price, rawName[65];
    if (sscanf(params, "dS(Rusun Kota Impian)[65]", price, rawName))
    {
        Hud_Notify(playerid, "info", "Penggunaan /addrusun", "/addrusun [harga_30hari] [nama rusun]", 4200);
        return 1;
    }
    PropRusun_AdminCreate(playerid, price, rawName);
    return 1;
}

CMD:editrusun(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn]) return 1;
    if (!Econ_HasAdminLevel(playerid, 4))
    {
        Admin_LogAuthDenied(playerid, "cmd:editrusun");
        Hud_Notify(playerid, "error", "Akses Ditolak", "Perintah /editrusun khusus Head Admin (Level 4+).", 3800);
        return 1;
    }
    new rid, opt[24], val[65];
    if (sscanf(params, "ds[24]S()[65]", rid, opt, val))
    {
        Hud_Notify(playerid, "info", "Penggunaan /editrusun", "/editrusun [id] [name|price|location|reset|delete|lock] [nilai]", 4800);
        return 1;
    }
    new rIdx = PropRusun_FindByDbId(rid);
    if (rIdx == -1) { Hud_Notify(playerid, "error", "Admin Rusun", "ID Rusun tidak ditemukan.", 3400); return 1; }

    new q[384], msg[144], summary[160];
    if (!strcmp(opt, "name", true))
    {
        new clean[65];
        Prop_SanitizeText(val, clean, sizeof(clean));
        if (strlen(clean) < 3) { Hud_Notify(playerid, "error", "Admin Rusun", "Nama minimal 3 karakter.", 3200); return 1; }
        format(gPropRusuns[rIdx][prName], 65, "%s", clean);
        PropRusun_RefreshVisuals(rIdx);
        if (Db_IsConnected()) { mysql_format(gDbHandle, q, sizeof(q), "UPDATE rusuns SET name='%e' WHERE id=%d", clean, rid); mysql_tquery(gDbHandle, q); }
        format(msg, sizeof(msg), "Nama Rusun #%d diubah menjadi '%s'.", rid, clean);
    }
    else if (!strcmp(opt, "price", true))
    {
        new newPrice = strval(val);
        if (newPrice < 500 || newPrice > 10000000) { Hud_Notify(playerid, "error", "Admin Rusun", "Harga sewa harus $500 - $10.000.000.", 3200); return 1; }
        gPropRusuns[rIdx][prRentPrice] = newPrice;
        PropRusun_RefreshVisuals(rIdx);
        if (Db_IsConnected()) { mysql_format(gDbHandle, q, sizeof(q), "UPDATE rusuns SET rent_price=%d WHERE id=%d", newPrice, rid); mysql_tquery(gDbHandle, q); }
        format(msg, sizeof(msg), "Harga sewa Rusun #%d diubah menjadi $%d / 30 hari.", rid, newPrice);
    }
    else if (!strcmp(opt, "location", true))
    {
        GetPlayerPos(playerid, gPropRusuns[rIdx][prExtX], gPropRusuns[rIdx][prExtY], gPropRusuns[rIdx][prExtZ]);
        GetPlayerFacingAngle(playerid, gPropRusuns[rIdx][prExtA]);
        gPropRusuns[rIdx][prExtInt] = GetPlayerInterior(playerid);
        gPropRusuns[rIdx][prExtVw] = GetPlayerVirtualWorld(playerid);
        PropRusun_RefreshVisuals(rIdx);
        if (Db_IsConnected())
        {
            mysql_format(gDbHandle, q, sizeof(q),
                "UPDATE rusuns SET ext_x=%f, ext_y=%f, ext_z=%f, ext_a=%f, ext_interior=%d, ext_vw=%d WHERE id=%d",
                gPropRusuns[rIdx][prExtX], gPropRusuns[rIdx][prExtY], gPropRusuns[rIdx][prExtZ], gPropRusuns[rIdx][prExtA],
                gPropRusuns[rIdx][prExtInt], gPropRusuns[rIdx][prExtVw], rid);
            mysql_tquery(gDbHandle, q);
        }
        format(msg, sizeof(msg), "Lokasi eksterior Rusun #%d diperbarui.", rid);
    }
    else if (!strcmp(opt, "reset", true))
    {
        PropRusun_ExpireUnit(rIdx, true);
        format(msg, sizeof(msg), "Sewa Rusun #%d telah di-reset menjadi tersedia.", rid);
    }
    else if (!strcmp(opt, "delete", true))
    {
        PropRusun_ExpireUnit(rIdx, false);
        PropRusun_DestroySlotVisuals(rIdx);
        gPropRusuns[rIdx][prActive] = false;
        gPropRusuns[rIdx][prDbId] = 0;
        if (Db_IsConnected()) { mysql_format(gDbHandle, q, sizeof(q), "DELETE FROM rusuns WHERE id=%d", rid); mysql_tquery(gDbHandle, q); }
        format(msg, sizeof(msg), "Rusun #%d telah dihapus dari dunia & database.", rid);
    }
    else if (!strcmp(opt, "lock", true))
    {
        PropRusun_ToggleLock(playerid, rIdx, true);
        return 1;
    }
    else
    {
        Hud_Notify(playerid, "info", "Penggunaan /editrusun", "Opsi valid: name, price, location, reset, delete, lock.", 4000);
        return 1;
    }

    format(summary, sizeof(summary), "Edit Rusun #%d (%s): %s", rid, opt, msg);
    Db_AuditLog("admin", "editrusun", gPlayer[playerid][pUserId], gPlayer[playerid][pCharId], 0, 0, summary);
    Hud_Notify(playerid, "success", "Admin Rusun", msg, 4000);
    return 1;
}

CMD:gotorusun(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn]) return 1;
    if (!Admin_HasActionPerm(playerid, ACT_GOTO))
    {
        Admin_LogAuthDenied(playerid, "cmd:gotorusun");
        Hud_Notify(playerid, "error", "Akses Ditolak", "Minimal Helper (Level 1).", 3400);
        return 1;
    }
    new rid = 1;
    if (sscanf(params, "I(1)", rid)) rid = 1;
    new rIdx = PropRusun_FindByDbId(rid);
    if (rIdx == -1) { Hud_Notify(playerid, "error", "Teleport", "ID Rusun tidak ditemukan (default 1..7).", 3400); return 1; }

    AdminWorld_SaveBackPos(playerid);
    Prop_TeleportSafe(playerid, gPropRusuns[rIdx][prExtX], gPropRusuns[rIdx][prExtY], gPropRusuns[rIdx][prExtZ], gPropRusuns[rIdx][prExtA],
        gPropRusuns[rIdx][prExtInt], gPropRusuns[rIdx][prExtVw], false);
    new msg[112];
    format(msg, sizeof(msg), "Teleport ke Rusun #%d (%s).", rid, gPropRusuns[rIdx][prName]);
    Hud_Notify(playerid, "success", "Teleport Rusun", msg, 3400);
    return 1;
}

// =========================================================================
// 4. Perintah Admin Gudang (Lv 4+): /addgudang, /editgudang, /gotogudang
// =========================================================================
CMD:addgudang(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn]) return 1;
    if (!Econ_HasAdminLevel(playerid, 4))
    {
        Admin_LogAuthDenied(playerid, "cmd:addgudang");
        Hud_Notify(playerid, "error", "Akses Ditolak", "Perintah /addgudang khusus Head Admin (Level 4+).", 3800);
        return 1;
    }
    new price, rawName[65];
    if (sscanf(params, "dS(Gudang Sewa)[65]", price, rawName))
    {
        Hud_Notify(playerid, "info", "Penggunaan /addgudang", "/addgudang [harga_30hari] [nama gudang]", 4200);
        return 1;
    }
    PropGudang_AdminCreate(playerid, price, rawName);
    return 1;
}

CMD:editgudang(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn]) return 1;
    if (!Econ_HasAdminLevel(playerid, 4))
    {
        Admin_LogAuthDenied(playerid, "cmd:editgudang");
        Hud_Notify(playerid, "error", "Akses Ditolak", "Perintah /editgudang khusus Head Admin (Level 4+).", 3800);
        return 1;
    }
    new gid, opt[24], val[65];
    if (sscanf(params, "ds[24]S()[65]", gid, opt, val))
    {
        Hud_Notify(playerid, "info", "Penggunaan /editgudang", "/editgudang [id] [name|price|location|reset|delete] [nilai]", 4800);
        return 1;
    }
    new gIdx = PropGudang_FindByDbId(gid);
    if (gIdx == -1) { Hud_Notify(playerid, "error", "Admin Gudang", "ID Gudang tidak ditemukan.", 3400); return 1; }

    new q[384], msg[144], summary[160];
    if (!strcmp(opt, "name", true))
    {
        new clean[65];
        Prop_SanitizeText(val, clean, sizeof(clean));
        if (strlen(clean) < 3) { Hud_Notify(playerid, "error", "Admin Gudang", "Nama minimal 3 karakter.", 3200); return 1; }
        format(gPropGudangs[gIdx][pgdName], 65, "%s", clean);
        PropGudang_RefreshVisuals(gIdx);
        if (Db_IsConnected()) { mysql_format(gDbHandle, q, sizeof(q), "UPDATE gudangs SET name='%e' WHERE id=%d", clean, gid); mysql_tquery(gDbHandle, q); }
        format(msg, sizeof(msg), "Nama Gudang #%d diubah menjadi '%s'.", gid, clean);
    }
    else if (!strcmp(opt, "price", true))
    {
        new newPrice = strval(val);
        if (newPrice < 500 || newPrice > 10000000) { Hud_Notify(playerid, "error", "Admin Gudang", "Harga sewa harus $500 - $10.000.000.", 3200); return 1; }
        gPropGudangs[gIdx][pgdRentPrice] = newPrice;
        PropGudang_RefreshVisuals(gIdx);
        if (Db_IsConnected()) { mysql_format(gDbHandle, q, sizeof(q), "UPDATE gudangs SET rent_price=%d WHERE id=%d", newPrice, gid); mysql_tquery(gDbHandle, q); }
        format(msg, sizeof(msg), "Harga sewa Gudang #%d diubah menjadi $%d / 30 hari.", gid, newPrice);
    }
    else if (!strcmp(opt, "location", true))
    {
        GetPlayerPos(playerid, gPropGudangs[gIdx][pgdPosX], gPropGudangs[gIdx][pgdPosY], gPropGudangs[gIdx][pgdPosZ]);
        gPropGudangs[gIdx][pgdExtInt] = GetPlayerInterior(playerid);
        gPropGudangs[gIdx][pgdExtVw] = GetPlayerVirtualWorld(playerid);
        PropGudang_RefreshVisuals(gIdx);
        if (Db_IsConnected())
        {
            mysql_format(gDbHandle, q, sizeof(q),
                "UPDATE gudangs SET pos_x=%f, pos_y=%f, pos_z=%f, ext_interior=%d, ext_vw=%d WHERE id=%d",
                gPropGudangs[gIdx][pgdPosX], gPropGudangs[gIdx][pgdPosY], gPropGudangs[gIdx][pgdPosZ],
                gPropGudangs[gIdx][pgdExtInt], gPropGudangs[gIdx][pgdExtVw], gid);
            mysql_tquery(gDbHandle, q);
        }
        format(msg, sizeof(msg), "Lokasi eksterior Gudang #%d diperbarui.", gid);
    }
    else if (!strcmp(opt, "reset", true))
    {
        PropGudang_ExpireUnit(gIdx, true);
        format(msg, sizeof(msg), "Sewa Gudang #%d telah di-reset menjadi tersedia.", gid);
    }
    else if (!strcmp(opt, "delete", true))
    {
        PropGudang_ExpireUnit(gIdx, false);
        PropGudang_DestroySlotVisuals(gIdx);
        gPropGudangs[gIdx][pgdActive] = false;
        gPropGudangs[gIdx][pgdDbId] = 0;
        if (Db_IsConnected()) { mysql_format(gDbHandle, q, sizeof(q), "DELETE FROM gudangs WHERE id=%d", gid); mysql_tquery(gDbHandle, q); }
        format(msg, sizeof(msg), "Gudang #%d telah dihapus dari dunia & database.", gid);
    }
    else
    {
        Hud_Notify(playerid, "info", "Penggunaan /editgudang", "Opsi valid: name, price, location, reset, delete.", 4000);
        return 1;
    }

    format(summary, sizeof(summary), "Edit Gudang #%d (%s): %s", gid, opt, msg);
    Db_AuditLog("admin", "editgudang", gPlayer[playerid][pUserId], gPlayer[playerid][pCharId], 0, 0, summary);
    Hud_Notify(playerid, "success", "Admin Gudang", msg, 4000);
    return 1;
}

CMD:gotogudang(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn]) return 1;
    if (!Admin_HasActionPerm(playerid, ACT_GOTO))
    {
        Admin_LogAuthDenied(playerid, "cmd:gotogudang");
        Hud_Notify(playerid, "error", "Akses Ditolak", "Minimal Helper (Level 1).", 3400);
        return 1;
    }
    new gid = 1;
    if (sscanf(params, "I(1)", gid)) gid = 1;
    new gIdx = PropGudang_FindByDbId(gid);
    if (gIdx == -1) { Hud_Notify(playerid, "error", "Teleport", "ID Gudang tidak ditemukan (1=Willowfield, 2=Fort Carson).", 3600); return 1; }

    AdminWorld_SaveBackPos(playerid);
    Prop_TeleportSafe(playerid, gPropGudangs[gIdx][pgdPosX], gPropGudangs[gIdx][pgdPosY], gPropGudangs[gIdx][pgdPosZ], 0.0,
        gPropGudangs[gIdx][pgdExtInt], gPropGudangs[gIdx][pgdExtVw], false);
    new msg[112];
    format(msg, sizeof(msg), "Teleport ke Gudang #%d (%s).", gid, gPropGudangs[gIdx][pgdName]);
    Hud_Notify(playerid, "success", "Teleport Gudang", msg, 3400);
    return 1;
}

// =========================================================================
// 5. Perintah Admin Garasi Pribadi (Lv 4+): /addgarage, /editgarage, /gotopgarage
// =========================================================================
CMD:addgarage(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn]) return 1;
    if (!Econ_HasAdminLevel(playerid, 4))
    {
        Admin_LogAuthDenied(playerid, "cmd:addgarage");
        Hud_Notify(playerid, "error", "Akses Ditolak", "Perintah /addgarage khusus Head Admin (Level 4+).", 3800);
        return 1;
    }
    new price, maxVeh, rawName[65];
    if (sscanf(params, "dI(3)S(Garasi Pribadi)[65]", price, maxVeh, rawName))
    {
        Hud_Notify(playerid, "info", "Penggunaan /addgarage", "/addgarage [harga] [max_slot 1-5] [nama garasi]", 4500);
        return 1;
    }
    PropGarage_AdminCreate(playerid, price, maxVeh, rawName);
    return 1;
}

CMD:editgarage(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn]) return 1;
    if (!Econ_HasAdminLevel(playerid, 4))
    {
        Admin_LogAuthDenied(playerid, "cmd:editgarage");
        Hud_Notify(playerid, "error", "Akses Ditolak", "Perintah /editgarage khusus Head Admin (Level 4+).", 3800);
        return 1;
    }
    new gid, opt[24], val[65];
    if (sscanf(params, "ds[24]S()[65]", gid, opt, val))
    {
        Hud_Notify(playerid, "info", "Penggunaan /editgarage", "/editgarage [id] [name|price|slots|location|spawnpos|owner|reset|delete|lock] [nilai]", 5000);
        return 1;
    }
    new pgIdx = PropGarage_FindByDbId(gid);
    if (pgIdx == -1) { Hud_Notify(playerid, "error", "Admin Garasi", "ID Garasi Pribadi tidak ditemukan.", 3400); return 1; }

    new q[384], msg[144], summary[160];
    if (!strcmp(opt, "name", true))
    {
        new clean[65];
        Prop_SanitizeText(val, clean, sizeof(clean));
        if (strlen(clean) < 3) { Hud_Notify(playerid, "error", "Admin Garasi", "Nama minimal 3 karakter.", 3200); return 1; }
        format(gPropGarages[pgIdx][pgrName], 65, "%s", clean);
        PropGarage_RefreshVisuals(pgIdx);
        if (Db_IsConnected()) { mysql_format(gDbHandle, q, sizeof(q), "UPDATE private_garages SET name='%e' WHERE id=%d", clean, gid); mysql_tquery(gDbHandle, q); }
        format(msg, sizeof(msg), "Nama Garasi Pribadi #%d diubah menjadi '%s'.", gid, clean);
    }
    else if (!strcmp(opt, "price", true))
    {
        new newPrice = strval(val);
        if (newPrice < 1000 || newPrice > 25000000) { Hud_Notify(playerid, "error", "Admin Garasi", "Harga harus $1.000 - $25.000.000.", 3200); return 1; }
        gPropGarages[pgIdx][pgrPrice] = newPrice;
        PropGarage_RefreshVisuals(pgIdx);
        if (Db_IsConnected()) { mysql_format(gDbHandle, q, sizeof(q), "UPDATE private_garages SET price=%d WHERE id=%d", newPrice, gid); mysql_tquery(gDbHandle, q); }
        format(msg, sizeof(msg), "Harga Garasi Pribadi #%d diubah menjadi $%d.", gid, newPrice);
    }
    else if (!strcmp(opt, "slots", true))
    {
        new sVal = strval(val);
        if (sVal < 1 || sVal > VEH_MAX_OWNED_PER_CHAR) { Hud_Notify(playerid, "error", "Admin Garasi", "Jumlah slot kendaraan harus 1 sampai 5.", 3200); return 1; }
        gPropGarages[pgIdx][pgrMaxVehicles] = sVal;
        PropGarage_RefreshVisuals(pgIdx);
        if (Db_IsConnected()) { mysql_format(gDbHandle, q, sizeof(q), "UPDATE private_garages SET max_vehicles=%d WHERE id=%d", sVal, gid); mysql_tquery(gDbHandle, q); }
        format(msg, sizeof(msg), "Kapasitas Garasi Pribadi #%d diubah menjadi %d kendaraan.", gid, sVal);
    }
    else if (!strcmp(opt, "location", true))
    {
        GetPlayerPos(playerid, gPropGarages[pgIdx][pgrPosX], gPropGarages[pgIdx][pgrPosY], gPropGarages[pgIdx][pgrPosZ]);
        gPropGarages[pgIdx][pgrInterior] = GetPlayerInterior(playerid);
        gPropGarages[pgIdx][pgrVw] = GetPlayerVirtualWorld(playerid);
        PropGarage_RefreshVisuals(pgIdx);
        if (Db_IsConnected())
        {
            mysql_format(gDbHandle, q, sizeof(q),
                "UPDATE private_garages SET pos_x=%f, pos_y=%f, pos_z=%f, interior=%d, virtual_world=%d WHERE id=%d",
                gPropGarages[pgIdx][pgrPosX], gPropGarages[pgIdx][pgrPosY], gPropGarages[pgIdx][pgrPosZ],
                gPropGarages[pgIdx][pgrInterior], gPropGarages[pgIdx][pgrVw], gid);
            mysql_tquery(gDbHandle, q);
        }
        format(msg, sizeof(msg), "Lokasi titik Garasi Pribadi #%d diperbarui.", gid);
    }
    else if (!strcmp(opt, "spawnpos", true))
    {
        if (GetPlayerState(playerid) == PLAYER_STATE_DRIVER)
        {
            new vid = GetPlayerVehicleID(playerid);
            GetVehiclePos(vid, gPropGarages[pgIdx][pgrSpawnX], gPropGarages[pgIdx][pgrSpawnY], gPropGarages[pgIdx][pgrSpawnZ]);
            GetVehicleZAngle(vid, gPropGarages[pgIdx][pgrSpawnA]);
        }
        else
        {
            GetPlayerPos(playerid, gPropGarages[pgIdx][pgrSpawnX], gPropGarages[pgIdx][pgrSpawnY], gPropGarages[pgIdx][pgrSpawnZ]);
            GetPlayerFacingAngle(playerid, gPropGarages[pgIdx][pgrSpawnA]);
        }
        if (Db_IsConnected())
        {
            mysql_format(gDbHandle, q, sizeof(q),
                "UPDATE private_garages SET spawn_x=%f, spawn_y=%f, spawn_z=%f, spawn_a=%f WHERE id=%d",
                gPropGarages[pgIdx][pgrSpawnX], gPropGarages[pgIdx][pgrSpawnY], gPropGarages[pgIdx][pgrSpawnZ], gPropGarages[pgIdx][pgrSpawnA], gid);
            mysql_tquery(gDbHandle, q);
        }
        format(msg, sizeof(msg), "Posisi spawn kendaraan Garasi Pribadi #%d diperbarui.", gid);
    }
    else if (!strcmp(opt, "owner", true))
    {
        new targetPid = INVALID_PLAYER_ID;
        if (sscanf(val, "u", targetPid) || targetPid == INVALID_PLAYER_ID || !IsPlayerConnected(targetPid) || !gPlayer[targetPid][pLoggedIn])
        {
            Hud_Notify(playerid, "error", "Admin Garasi", "Gunakan /editgarage [id] owner [playerid online].", 3600);
            return 1;
        }
        gPropGarages[pgIdx][pgrOwnerCharId] = gPlayer[targetPid][pCharId];
        format(gPropGarages[pgIdx][pgrOwnerName], MAX_PLAYER_NAME + 1, "%s", gPlayer[targetPid][pCharName]);
        PropGarage_RefreshVisuals(pgIdx);
        if (Db_IsConnected())
        {
            mysql_format(gDbHandle, q, sizeof(q), "UPDATE private_garages SET owner_char_id=%d WHERE id=%d",
                gPlayer[targetPid][pCharId], gid);
            mysql_tquery(gDbHandle, q);
        }
        format(msg, sizeof(msg), "Pemilik Garasi Pribadi #%d ditetapkan ke %s.", gid, gPlayer[targetPid][pCharName]);
    }
    else if (!strcmp(opt, "reset", true))
    {
        gPropGarages[pgIdx][pgrOwnerCharId] = 0;
        gPropGarages[pgIdx][pgrOwnerName][0] = '\0';
        gPropGarages[pgIdx][pgrLocked] = true;
        PropGarage_MigrateVehiclesToPublic(gid);
        PropGarage_RefreshVisuals(pgIdx);
        if (Db_IsConnected()) { mysql_format(gDbHandle, q, sizeof(q), "UPDATE private_garages SET owner_char_id=NULL, locked=1 WHERE id=%d", gid); mysql_tquery(gDbHandle, q); }
        format(msg, sizeof(msg), "Kepemilikan Garasi Pribadi #%d di-reset.", gid);
    }
    else if (!strcmp(opt, "delete", true))
    {
        PropGarage_MigrateVehiclesToPublic(gid);
        PropGarage_DestroySlotVisuals(pgIdx);
        gPropGarages[pgIdx][pgrActive] = false;
        gPropGarages[pgIdx][pgrDbId] = 0;
        if (Db_IsConnected()) { mysql_format(gDbHandle, q, sizeof(q), "DELETE FROM private_garages WHERE id=%d", gid); mysql_tquery(gDbHandle, q); }
        format(msg, sizeof(msg), "Garasi Pribadi #%d dihapus dari dunia & database.", gid);
    }
    else if (!strcmp(opt, "lock", true))
    {
        PropGarage_ToggleLock(playerid, pgIdx, true);
        return 1;
    }
    else
    {
        Hud_Notify(playerid, "info", "Penggunaan /editgarage", "Opsi valid: name, price, slots, location, spawnpos, owner, reset, delete, lock.", 4500);
        return 1;
    }

    format(summary, sizeof(summary), "Edit Garasi Pribadi #%d (%s): %s", gid, opt, msg);
    Db_AuditLog("admin", "editgarage", gPlayer[playerid][pUserId], gPlayer[playerid][pCharId], 0, 0, summary);
    Hud_Notify(playerid, "success", "Admin Garasi", msg, 4000);
    return 1;
}

CMD:gotopgarage(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn]) return 1;
    if (!Admin_HasActionPerm(playerid, ACT_GOTO))
    {
        Admin_LogAuthDenied(playerid, "cmd:gotopgarage");
        Hud_Notify(playerid, "error", "Akses Ditolak", "Minimal Helper (Level 1).", 3400);
        return 1;
    }
    new gid = 1;
    if (sscanf(params, "I(1)", gid)) gid = 1;
    new pgIdx = PropGarage_FindByDbId(gid);
    if (pgIdx == -1) { Hud_Notify(playerid, "error", "Teleport", "ID Garasi Pribadi tidak ditemukan.", 3400); return 1; }

    AdminWorld_SaveBackPos(playerid);
    Prop_TeleportSafe(playerid, gPropGarages[pgIdx][pgrPosX], gPropGarages[pgIdx][pgrPosY], gPropGarages[pgIdx][pgrPosZ], gPropGarages[pgIdx][pgrSpawnA],
        gPropGarages[pgIdx][pgrInterior], gPropGarages[pgIdx][pgrVw], false);
    new msg[112];
    format(msg, sizeof(msg), "Teleport ke Garasi Pribadi #%d (%s).", gid, gPropGarages[pgIdx][pgrName]);
    Hud_Notify(playerid, "success", "Teleport Garasi", msg, 3400);
    return 1;
}
