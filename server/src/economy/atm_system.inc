#if defined _SRC_ECONOMY_ATM_SYSTEM_INC
    #endinput
#endif
#define _SRC_ECONOMY_ATM_SYSTEM_INC

// Sistem ATM Dinamis:
//   - Memuat titik ATM dari tabel `atms` secara asinkron saat OnGameModeInit
//   - Objek Streamer model 2942 + 3D Text Label per titik ATM
//   - Pengecekan jarak server-side (ECON_ATM_RANGE = 2.5m, interior & virtual_world wajib cocok)
//   - Perintah pemain: /atm (alias /bank)
//   - Perintah admin: /addatm (Lv 4+), /delatm (Lv 4+), /gotoatm (Lv 2+) — seluruhnya tercatat di audit_logs

enum E_ATM_DATA
{
    bool:atmUsed,
    atmDbId,
    atmLabel[49],
    Float:atmX,
    Float:atmY,
    Float:atmZ,
    Float:atmRotZ,
    atmInterior,
    atmVw,
    STREAMER_TAG_OBJECT:atmObjId,
    STREAMER_TAG_3D_TEXT_LABEL:atmTextId,
    STREAMER_TAG_MAP_ICON:atmMapIconId
};

new gAtms[ECON_MAX_ATMS][E_ATM_DATA];
new gAtmCount = 0;

// Kantor Bank Kota Impian (Hanya di 2 loket teller: Setor Tunai, Tarik Tunai, Transfer)
#define ECON_BANK_BRANCH_COUNT 2
static const Float:gBankBranches[ECON_BANK_BRANCH_COUNT][3] = {
    { 2185.4600, 920.4300, 11.5100 }, // Teller 1 Kantor Bank Kota Impian
    { 2185.4700, 922.6800, 11.5100 }  // Teller 2 Kantor Bank Kota Impian
};
static const gBankBranchNames[ECON_BANK_BRANCH_COUNT][40] = {
    "Kantor Bank Kota Impian (Teller 1)",
    "Kantor Bank Kota Impian (Teller 2)"
};
static STREAMER_TAG_3D_TEXT_LABEL:gBankBranchLabels[ECON_BANK_BRANCH_COUNT] = { STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID, ... };

// Loket Klaim Payday Terpisah (Balai Kota)
#define ECON_PAYDAY_POINT_X 1472.3200
#define ECON_PAYDAY_POINT_Y -1805.0200
#define ECON_PAYDAY_POINT_Z 13.6728
static STREAMER_TAG_3D_TEXT_LABEL:gPaydayPointLabel = STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID;

stock Atm_SpawnBankBranches()
{
    for (new i = 0; i < ECON_BANK_BRANCH_COUNT; i++)
    {
        if (IsValidDynamic3DTextLabel(gBankBranchLabels[i]))
        {
            DestroyDynamic3DTextLabel(gBankBranchLabels[i]);
        }
        new lbl[128];
        format(lbl, sizeof(lbl), "{E7C48B}[KANTOR BANK]\n{DADFEF}%s\n{94A3B8}Setor Tunai | Tarik | Transfer", gBankBranchNames[i]);
        gBankBranchLabels[i] = CreateDynamic3DTextLabel(lbl, 0xE7C48BFF,
            gBankBranches[i][0], gBankBranches[i][1], gBankBranches[i][2] + 0.85, 16.0,
            INVALID_PLAYER_ID, INVALID_VEHICLE_ID, 0, 0, 0);
    }

    if (IsValidDynamic3DTextLabel(gPaydayPointLabel))
    {
        DestroyDynamic3DTextLabel(gPaydayPointLabel);
    }
    gPaydayPointLabel = CreateDynamic3DTextLabel(
        "{4ADE80}[LOKET PAYDAY]\n{DADFEF}Klaim Gaji & Tunjangan",
        0x4ADE80FF,
        ECON_PAYDAY_POINT_X, ECON_PAYDAY_POINT_Y, ECON_PAYDAY_POINT_Z + 1.38, 12.0,
        INVALID_PLAYER_ID, INVALID_VEHICLE_ID, 1, 0, 0);
}

stock Atm_GetBankBranchCount()
{
    return ECON_BANK_BRANCH_COUNT;
}

stock bool:Atm_GetBankBranchPos(idx, &Float:x, &Float:y, &Float:z)
{
    if (idx < 0 || idx >= ECON_BANK_BRANCH_COUNT) return false;
    x = gBankBranches[idx][0];
    y = gBankBranches[idx][1];
    z = gBankBranches[idx][2];
    return true;
}

stock bool:Atm_IsPlayerNearBankBranch(playerid, Float:maxRange = 4.0)
{
    if (!IsPlayerConnected(playerid) || GetPlayerInterior(playerid) != 0 || GetPlayerVirtualWorld(playerid) != 0)
    {
        return false;
    }
    for (new i = 0; i < ECON_BANK_BRANCH_COUNT; i++)
    {
        if (IsPlayerInRangeOfPoint(playerid, maxRange, gBankBranches[i][0], gBankBranches[i][1], gBankBranches[i][2]))
        {
            return true;
        }
    }
    return false;
}

stock bool:Atm_IsPlayerNearPaydayPoint(playerid, Float:maxRange = 4.0)
{
    if (!IsPlayerConnected(playerid) || GetPlayerInterior(playerid) != 0 || GetPlayerVirtualWorld(playerid) != 0)
    {
        return false;
    }
    return bool:IsPlayerInRangeOfPoint(playerid, maxRange, ECON_PAYDAY_POINT_X, ECON_PAYDAY_POINT_Y, ECON_PAYDAY_POINT_Z);
}

stock bool:Atm_IsPlayerNearBankOrAtm(playerid)
{
    return (Atm_IsPlayerNearBankBranch(playerid, 4.5) || Atm_IsPlayerNearAny(playerid));
}

static stock Atm_FindFreeSlot()
{
    for (new i = 0; i < ECON_MAX_ATMS; i++)
    {
        if (!gAtms[i][atmUsed])
        {
            return i;
        }
    }
    return -1;
}

static stock Atm_FindSlotByDbId(dbId)
{
    if (dbId <= 0)
    {
        return -1;
    }
    for (new i = 0; i < ECON_MAX_ATMS; i++)
    {
        if (gAtms[i][atmUsed] && gAtms[i][atmDbId] == dbId)
        {
            return i;
        }
    }
    return -1;
}

static stock Atm_SpawnVisuals(slot)
{
    if (slot < 0 || slot >= ECON_MAX_ATMS || !gAtms[slot][atmUsed])
    {
        return 0;
    }

    if (IsValidDynamicObject(gAtms[slot][atmObjId]))
    {
        DestroyDynamicObject(gAtms[slot][atmObjId]);
    }
    if (IsValidDynamic3DTextLabel(gAtms[slot][atmTextId]))
    {
        DestroyDynamic3DTextLabel(gAtms[slot][atmTextId]);
    }
    if (IsValidDynamicMapIcon(gAtms[slot][atmMapIconId]))
    {
        DestroyDynamicMapIcon(gAtms[slot][atmMapIconId]);
    }

    gAtms[slot][atmObjId] = CreateDynamicObject(
        ECON_ATM_MODEL,
        gAtms[slot][atmX],
        gAtms[slot][atmY],
        gAtms[slot][atmZ] - 0.35,
        0.0,
        0.0,
        gAtms[slot][atmRotZ],
        gAtms[slot][atmVw],
        gAtms[slot][atmInterior]
    );

    new labelStr[128];
    format(labelStr, sizeof(labelStr),
        "{E7C48B}[ATM #%d]\n{DADFEF}%s",
        gAtms[slot][atmDbId], gAtms[slot][atmLabel]
    );
    gAtms[slot][atmTextId] = CreateDynamic3DTextLabel(
        labelStr,
        0xE7C48BFF,
        gAtms[slot][atmX],
        gAtms[slot][atmY],
        gAtms[slot][atmZ] + 0.65,
        12.0,
        INVALID_PLAYER_ID,
        INVALID_VEHICLE_ID,
        0,
        gAtms[slot][atmVw],
        gAtms[slot][atmInterior]
    );
    gAtms[slot][atmMapIconId] = CreateDynamicMapIcon(
        gAtms[slot][atmX],
        gAtms[slot][atmY],
        gAtms[slot][atmZ],
        52,
        0,
        gAtms[slot][atmVw],
        gAtms[slot][atmInterior],
        -1,
        250.0,
        MAPICON_LOCAL
    );
    return 1;
}

static stock Atm_DestroySlot(slot)
{
    if (slot < 0 || slot >= ECON_MAX_ATMS)
    {
        return;
    }
    if (gAtms[slot][atmUsed])
    {
        if (IsValidDynamicObject(gAtms[slot][atmObjId]))
        {
            DestroyDynamicObject(gAtms[slot][atmObjId]);
        }
        if (IsValidDynamic3DTextLabel(gAtms[slot][atmTextId]))
        {
            DestroyDynamic3DTextLabel(gAtms[slot][atmTextId]);
        }
        if (IsValidDynamicMapIcon(gAtms[slot][atmMapIconId]))
        {
            DestroyDynamicMapIcon(gAtms[slot][atmMapIconId]);
        }
        if (gAtmCount > 0)
        {
            gAtmCount--;
        }
    }
    gAtms[slot][atmUsed] = false;
    gAtms[slot][atmDbId] = 0;
    gAtms[slot][atmLabel][0] = '\0';
    gAtms[slot][atmObjId] = STREAMER_TAG_OBJECT:INVALID_STREAMER_ID;
    gAtms[slot][atmTextId] = STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID;
    gAtms[slot][atmMapIconId] = STREAMER_TAG_MAP_ICON:INVALID_STREAMER_ID;
}

stock Atm_DestroyAll()
{
    for (new i = 0; i < ECON_MAX_ATMS; i++)
    {
        Atm_DestroySlot(i);
    }
    gAtmCount = 0;
}

stock Atm_LoadFromDb()
{
    Atm_DestroyAll();
    if (!Db_IsConnected())
    {
        print("[ATM] PERINGATAN: MySQL belum terhubung, ATM belum dimuat.");
        return 0;
    }

    new query[192];
    mysql_format(gDbHandle, query, sizeof(query),
        "SELECT id, label, pos_x, pos_y, pos_z, rot_z, interior, virtual_world FROM atms ORDER BY id ASC LIMIT %d",
        ECON_MAX_ATMS
    );
    mysql_tquery(gDbHandle, query, "OnAtmsLoaded", "");
    return 1;
}

forward OnAtmsLoaded();
public OnAtmsLoaded()
{
    new rows = cache_num_rows();
    new loaded = 0;

    for (new r = 0; r < rows && r < ECON_MAX_ATMS; r++)
    {
        new slot = Atm_FindFreeSlot();
        if (slot == -1)
        {
            break;
        }

        cache_get_value_name_int(r, "id", gAtms[slot][atmDbId]);
        cache_get_value_name(r, "label", gAtms[slot][atmLabel], 49);
        cache_get_value_name_float(r, "pos_x", gAtms[slot][atmX]);
        cache_get_value_name_float(r, "pos_y", gAtms[slot][atmY]);
        cache_get_value_name_float(r, "pos_z", gAtms[slot][atmZ]);
        cache_get_value_name_float(r, "rot_z", gAtms[slot][atmRotZ]);
        cache_get_value_name_int(r, "interior", gAtms[slot][atmInterior]);
        cache_get_value_name_int(r, "virtual_world", gAtms[slot][atmVw]);

        gAtms[slot][atmUsed] = true;
        gAtms[slot][atmObjId] = STREAMER_TAG_OBJECT:INVALID_STREAMER_ID;
        gAtms[slot][atmTextId] = STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID;
        gAtmCount++;
        Atm_SpawnVisuals(slot);
        loaded++;
    }

    Atm_SpawnBankBranches();
    printf("[ATM] Berhasil memuat %d titik ATM + %d Kantor Bank.", loaded, ECON_BANK_BRANCH_COUNT);
    return 1;
}

stock Atm_FindNearestSlot(playerid, Float:maxRange = ECON_ATM_RANGE)
{
    if (!IsPlayerConnected(playerid))
    {
        return -1;
    }
    new pInt = GetPlayerInterior(playerid);
    new pVw = GetPlayerVirtualWorld(playerid);
    new bestSlot = -1;
    new Float:bestDist = maxRange + 0.001;

    for (new i = 0; i < ECON_MAX_ATMS; i++)
    {
        if (!gAtms[i][atmUsed])
        {
            continue;
        }
        if (gAtms[i][atmInterior] != pInt || gAtms[i][atmVw] != pVw)
        {
            continue;
        }
        new Float:dist = GetPlayerDistanceFromPoint(playerid, gAtms[i][atmX], gAtms[i][atmY], gAtms[i][atmZ]);
        if (dist <= maxRange && dist < bestDist)
        {
            bestDist = dist;
            bestSlot = i;
        }
    }
    return bestSlot;
}

public bool:Atm_IsPlayerNearAny(playerid)
{
    if (Atm_IsPlayerNearBankBranch(playerid)) return true;
    if (Atm_FindNearestSlot(playerid, ECON_ATM_RANGE) != -1) return true;
    return (CallLocalFunction("OxTarget_IsNearVerifiedAtm", "i", playerid) != 0);
}

// =========================================================================
// Perintah Pemain: /atm (alias /bank)
// =========================================================================
CMD:atm(playerid, const params[])
{
    #pragma unused params
    if (!gPlayer[playerid][pLoggedIn])
    {
        Hud_Notify(playerid, "error", "ATM", "Anda belum masuk ke dalam kota.", 4000);
        return 1;
    }
    if (!gPlayer[playerid][pCefReady])
    {
        Hud_Notify(playerid, "error", "ATM", "UI CEF belum siap.", 4000);
        return 1;
    }
    if (gPlayer[playerid][pKnockedDown])
    {
        Hud_Notify(playerid, "error", "ATM", "Tidak dapat menggunakan ATM saat sedang pingsan.", 4000);
        return 1;
    }

    if (gPlayer[playerid][pBankOpen])
    {
        Bank_Close(playerid);
        return 1;
    }

    Bank_Open(playerid);
    return 1;
}
alias:atm("bank")

// =========================================================================
// Perintah Admin ATM (/addatm, /delatm, /gotoatm — semua tercatat di audit_logs)
// =========================================================================
CMD:addatm(playerid, const params[])
{
    if (!Econ_HasAdminLevel(playerid, 4))
    {
        Hud_Notify(playerid, "error", "Admin ATM", "Anda tidak memiliki izin (min. Admin level 4).", 4000);
        return 1;
    }
    if (!gPlayer[playerid][pLoggedIn] || !Db_IsConnected())
    {
        Hud_Notify(playerid, "error", "Admin ATM", "Masuk dengan karakter dan pastikan MySQL aktif.", 4000);
        return 1;
    }
    if (Atm_FindFreeSlot() == -1)
    {
        Hud_Notify(playerid, "error", "Admin ATM", "Kapasitas maksimum titik ATM server sudah penuh.", 4000);
        return 1;
    }

    new cleanLabel[49];
    if (params[0] != '\0')
    {
        Econ_SanitizeText(params, cleanLabel, sizeof(cleanLabel));
    }
    if (strlen(cleanLabel) < 2)
    {
        format(cleanLabel, sizeof(cleanLabel), "ATM Kota Impian");
    }

    new Float:px, Float:py, Float:pz, Float:pa;
    GetPlayerPos(playerid, px, py, pz);
    GetPlayerFacingAngle(playerid, pa);
    new Float:posX = px + (1.2 * floatsin(-pa, degrees));
    new Float:posY = py + (1.2 * floatcos(-pa, degrees));
    new Float:posZ = pz;
    new interior = GetPlayerInterior(playerid);
    new vw = GetPlayerVirtualWorld(playerid);

    new query[384];
    mysql_format(gDbHandle, query, sizeof(query),
        "INSERT INTO atms (label, pos_x, pos_y, pos_z, rot_z, interior, virtual_world, created_by_user_id) " \
        "VALUES ('%e', %f, %f, %f, %f, %d, %d, NULLIF(%d, 0))",
        cleanLabel, posX, posY, posZ, pa, interior, vw, gPlayer[playerid][pUserId]
    );
    mysql_tquery(gDbHandle, query, "OnAtmInserted", "iiffffiis",
        playerid, gEconPlayer[playerid][epSessionSeq], posX, posY, posZ, pa, interior, vw, cleanLabel);
    return 1;
}

forward OnAtmInserted(playerid, seq, Float:x, Float:y, Float:z, Float:rotZ, interior, vw, const label[]);
public OnAtmInserted(playerid, seq, Float:x, Float:y, Float:z, Float:rotZ, interior, vw, const label[])
{
    new dbId = cache_insert_id();
    if (dbId <= 0)
    {
        if (IsPlayerConnected(playerid) && gEconPlayer[playerid][epSessionSeq] == seq)
        {
            Hud_Notify(playerid, "error", "Admin ATM", "Gagal menambahkan ATM baru ke database.", 4500);
        }
        return 1;
    }

    new slot = Atm_FindFreeSlot();
    if (slot != -1)
    {
        gAtms[slot][atmUsed] = true;
        gAtms[slot][atmDbId] = dbId;
        format(gAtms[slot][atmLabel], 49, "%s", label);
        gAtms[slot][atmX] = x;
        gAtms[slot][atmY] = y;
        gAtms[slot][atmZ] = z;
        gAtms[slot][atmRotZ] = rotZ;
        gAtms[slot][atmInterior] = interior;
        gAtms[slot][atmVw] = vw;
        gAtms[slot][atmObjId] = STREAMER_TAG_OBJECT:INVALID_STREAMER_ID;
        gAtms[slot][atmTextId] = STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID;
        gAtmCount++;
        Atm_SpawnVisuals(slot);
    }

    new summary[160];
    format(summary, sizeof(summary), "Menambahkan ATM #%d '%s' di (%.2f, %.2f, %.2f) int=%d vw=%d",
        dbId, label, x, y, z, interior, vw);
    if (IsPlayerConnected(playerid) && gEconPlayer[playerid][epSessionSeq] == seq)
    {
        Db_AuditLog("admin", "addatm", gPlayer[playerid][pUserId], gPlayer[playerid][pCharId], 0, 0, summary);
        new msg[128];
        format(msg, sizeof(msg), "ATM #%d '%s' berhasil dibuat dan disimpan ke database.", dbId, label);
        Hud_Notify(playerid, "success", "Admin ATM", msg, 4500);
    }
    else
    {
        Db_AuditLog("admin", "addatm", 0, 0, 0, 0, summary);
    }
    return 1;
}

CMD:delatm(playerid, const params[])
{
    if (!Econ_HasAdminLevel(playerid, 4))
    {
        Hud_Notify(playerid, "error", "Admin ATM", "Anda tidak memiliki izin (min. Admin level 4).", 4000);
        return 1;
    }
    if (!gPlayer[playerid][pLoggedIn] || !Db_IsConnected())
    {
        Hud_Notify(playerid, "error", "Admin ATM", "Masuk dengan karakter dan pastikan MySQL aktif.", 4000);
        return 1;
    }

    new slot = -1;
    if (params[0] == '\0')
    {
        slot = Atm_FindNearestSlot(playerid, 5.0);
        if (slot == -1)
        {
            Hud_Notify(playerid, "info", "Penggunaan", "/delatm [id] (atau berdiri dalam radius 5m dari ATM).", 4500);
            return 1;
        }
    }
    else
    {
        new dbId = 0;
        if (sscanf(params, "i", dbId) || dbId <= 0)
        {
            Hud_Notify(playerid, "info", "Penggunaan", "/delatm [id]", 4000);
            return 1;
        }
        slot = Atm_FindSlotByDbId(dbId);
        if (slot == -1)
        {
            Hud_Notify(playerid, "error", "Admin ATM", "ATM dengan ID tersebut tidak ditemukan.", 4000);
            return 1;
        }
    }

    new targetDbId = gAtms[slot][atmDbId];
    new labelCopy[49];
    format(labelCopy, sizeof(labelCopy), "%s", gAtms[slot][atmLabel]);

    new query[128];
    mysql_format(gDbHandle, query, sizeof(query), "DELETE FROM atms WHERE id = %d LIMIT 1", targetDbId);
    mysql_tquery(gDbHandle, query, "OnAtmDeleted", "iiis",
        playerid, gEconPlayer[playerid][epSessionSeq], targetDbId, labelCopy);
    return 1;
}

forward OnAtmDeleted(playerid, seq, dbId, const label[]);
public OnAtmDeleted(playerid, seq, dbId, const label[])
{
    new slot = Atm_FindSlotByDbId(dbId);
    if (slot != -1)
    {
        Atm_DestroySlot(slot);
    }

    new summary[160];
    format(summary, sizeof(summary), "Menghapus ATM #%d '%s'", dbId, label);
    if (IsPlayerConnected(playerid) && gEconPlayer[playerid][epSessionSeq] == seq)
    {
        Db_AuditLog("admin", "delatm", gPlayer[playerid][pUserId], gPlayer[playerid][pCharId], 0, 0, summary);
        new msg[128];
        format(msg, sizeof(msg), "ATM #%d '%s' berhasil dihapus.", dbId, label);
        Hud_Notify(playerid, "success", "Admin ATM", msg, 4500);
    }
    else
    {
        Db_AuditLog("admin", "delatm", 0, 0, 0, 0, summary);
    }
    return 1;
}

CMD:gotoatm(playerid, const params[])
{
    if (!Econ_HasAdminLevel(playerid, 2))
    {
        Hud_Notify(playerid, "error", "Admin ATM", "Anda tidak memiliki izin (min. Admin level 2).", 4000);
        return 1;
    }
    if (!gPlayer[playerid][pLoggedIn])
    {
        Hud_Notify(playerid, "error", "Admin ATM", "Anda belum masuk ke dalam kota.", 4000);
        return 1;
    }

    new dbId = 0;
    if (params[0] == '\0' || sscanf(params, "i", dbId) || dbId <= 0)
    {
        SendClientMessage(playerid, COLOR_INFO, "Penggunaan: /gotoatm [id]. Daftar ATM aktif:");
        new shown = 0;
        for (new i = 0; i < ECON_MAX_ATMS && shown < 10; i++)
        {
            if (!gAtms[i][atmUsed]) continue;
            new line[112];
            format(line, sizeof(line), "  - ATM #%d: %s (int=%d, vw=%d)",
                gAtms[i][atmDbId], gAtms[i][atmLabel], gAtms[i][atmInterior], gAtms[i][atmVw]);
            SendClientMessage(playerid, COLOR_INFO, line);
            shown++;
        }
        if (shown == 0)
        {
            SendClientMessage(playerid, COLOR_WARNING, "  (Belum ada titik ATM termuat)");
        }
        return 1;
    }

    new slot = Atm_FindSlotByDbId(dbId);
    if (slot == -1)
    {
        Hud_Notify(playerid, "error", "Admin ATM", "ATM dengan ID tersebut tidak ditemukan.", 4000);
        return 1;
    }

    new Float:destX = gAtms[slot][atmX] - (1.4 * floatsin(-gAtms[slot][atmRotZ], degrees));
    new Float:destY = gAtms[slot][atmY] - (1.4 * floatcos(-gAtms[slot][atmRotZ], degrees));
    SetPlayerInterior(playerid, gAtms[slot][atmInterior]);
    SetPlayerVirtualWorld(playerid, gAtms[slot][atmVw]);
    SetPlayerPos(playerid, destX, destY, gAtms[slot][atmZ] + 0.35);

    new summary[144], msg[128];
    format(summary, sizeof(summary), "Teleport ke ATM #%d '%s'", gAtms[slot][atmDbId], gAtms[slot][atmLabel]);
    Db_AuditLog("admin", "gotoatm", gPlayer[playerid][pUserId], gPlayer[playerid][pCharId], 0, 0, summary);

    format(msg, sizeof(msg), "Berpindah ke ATM #%d (%s).", gAtms[slot][atmDbId], gAtms[slot][atmLabel]);
    Hud_Notify(playerid, "success", "Teleport ATM", msg, 3500);
    return 1;
}
