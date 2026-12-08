#if defined _SRC_VEHICLES_SPEEDCAM_INC
    #endinput
#endif
#define _SRC_VEHICLES_SPEEDCAM_INC

// Sistem 22 Speed Camera Otomatis (Fase 2B — Tabel `speedcameras` dari Migrasi 017)
// - Hanya aktif saat PLAYER_STATE_DRIVER pada kendaraan bermotor (pengecualian SAPD & EMS on-duty).
// - Cooldown 30 detik per kamera per pemain agar tidak spam tilang.
// - Efek flash suara + banner HUD + tagihan tilang resmi `player_bills` (`Billing_CreateSystemBill`) + alert radar SAPD.
// - 0 SendClientMessage, 0 %s di mysql_format, 0 mysql_query sinkron, 0 gettime().

#define SPEEDCAM_MAX                64
#define SPEEDCAM_OBJ_MODEL          18880
#define SPEEDCAM_COOLDOWN_MS        30000

enum E_SPEEDCAM_DATA
{
    bool:scUsed,
    scDbId,
    scLabel[49],
    Float:scRange,
    scLimit,
    scFine,
    Float:scPosX,
    Float:scPosY,
    Float:scPosZ,
    Float:scRotZ,
    bool:scActive,
    STREAMER_TAG_OBJECT:scObj,
    STREAMER_TAG_3D_TEXT_LABEL:scLabel3d
};

static gSpeedCams[SPEEDCAM_MAX][E_SPEEDCAM_DATA];
static gSpeedCamCount = 0;
static gSpeedCamLastHitTick[MAX_PLAYERS][SPEEDCAM_MAX];
static bool:gSpeedCamAlertMuted[MAX_PLAYERS];

forward OnSpeedCamsLoaded();
forward OnSpeedCamCreated(adminid, slotIdx);

stock SpeedCam_DestroyVisual(idx)
{
    if (idx < 0 || idx >= SPEEDCAM_MAX) return;
    if (gSpeedCams[idx][scObj] != STREAMER_TAG_OBJECT:INVALID_STREAMER_ID)
    {
        DestroyDynamicObject(gSpeedCams[idx][scObj]);
        gSpeedCams[idx][scObj] = STREAMER_TAG_OBJECT:INVALID_STREAMER_ID;
    }
    if (gSpeedCams[idx][scLabel3d] != STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID)
    {
        DestroyDynamic3DTextLabel(gSpeedCams[idx][scLabel3d]);
        gSpeedCams[idx][scLabel3d] = STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID;
    }
}

stock SpeedCam_SpawnVisual(idx)
{
    if (idx < 0 || idx >= SPEEDCAM_MAX) return;
    SpeedCam_DestroyVisual(idx);
    if (!gSpeedCams[idx][scUsed] || !gSpeedCams[idx][scActive]) return;

    gSpeedCams[idx][scObj] = CreateDynamicObject(
        SPEEDCAM_OBJ_MODEL,
        gSpeedCams[idx][scPosX],
        gSpeedCams[idx][scPosY],
        gSpeedCams[idx][scPosZ] - 1.0,
        0.0, 0.0, gSpeedCams[idx][scRotZ],
        0, 0, -1, 110.0, 110.0
    );

    new lbl[160];
    format(lbl, sizeof(lbl), "{F59E0B}[SPEED CAMERA #%d]\n{F8FAFC}%s\n{CBD5E1}Batas: {22C55E}%d km/h {CBD5E1}| Tilang: {EF4444}$%d",
        gSpeedCams[idx][scDbId], gSpeedCams[idx][scLabel], gSpeedCams[idx][scLimit], gSpeedCams[idx][scFine]);
    gSpeedCams[idx][scLabel3d] = CreateDynamic3DTextLabel(
        lbl, 0xF8FAFCFF,
        gSpeedCams[idx][scPosX], gSpeedCams[idx][scPosY], gSpeedCams[idx][scPosZ] + 2.1,
        24.0, INVALID_PLAYER_ID, INVALID_VEHICLE_ID, 0, 0, 0
    );
}

stock SpeedCam_InitAll()
{
    gSpeedCamCount = 0;
    for (new i = 0; i < SPEEDCAM_MAX; i++)
    {
        gSpeedCams[i][scUsed] = false;
        gSpeedCams[i][scObj] = STREAMER_TAG_OBJECT:INVALID_STREAMER_ID;
        gSpeedCams[i][scLabel3d] = STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID;
    }
    for (new p = 0; p < MAX_PLAYERS; p++)
    {
        gSpeedCamAlertMuted[p] = false;
        for (new i = 0; i < SPEEDCAM_MAX; i++) gSpeedCamLastHitTick[p][i] = 0;
    }

    if (Db_IsConnected())
    {
        mysql_tquery(gDbHandle,
            "SELECT id, label, detect_range, speed_limit, fine_amount, pos_x, pos_y, pos_z, rot_z, active " \
            "FROM speedcameras ORDER BY id ASC LIMIT 64",
            "OnSpeedCamsLoaded");
    }
}

stock SpeedCam_DestroyAll()
{
    for (new i = 0; i < SPEEDCAM_MAX; i++)
    {
        SpeedCam_DestroyVisual(i);
        gSpeedCams[i][scUsed] = false;
    }
    gSpeedCamCount = 0;
}

stock SpeedCam_OnPlayerConnect(playerid)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS) return;
    gSpeedCamAlertMuted[playerid] = false;
    for (new i = 0; i < SPEEDCAM_MAX; i++) gSpeedCamLastHitTick[playerid][i] = 0;
}

public OnSpeedCamsLoaded()
{
    new rows = cache_num_rows();
    gSpeedCamCount = 0;
    for (new r = 0; r < rows && r < SPEEDCAM_MAX; r++)
    {
        new actInt = 1;
        gSpeedCams[r][scUsed] = true;
        cache_get_value_name_int(r, "id", gSpeedCams[r][scDbId]);
        cache_get_value_name(r, "label", gSpeedCams[r][scLabel], 49);
        cache_get_value_name_float(r, "detect_range", gSpeedCams[r][scRange]);
        cache_get_value_name_int(r, "speed_limit", gSpeedCams[r][scLimit]);
        cache_get_value_name_int(r, "fine_amount", gSpeedCams[r][scFine]);
        cache_get_value_name_float(r, "pos_x", gSpeedCams[r][scPosX]);
        cache_get_value_name_float(r, "pos_y", gSpeedCams[r][scPosY]);
        cache_get_value_name_float(r, "pos_z", gSpeedCams[r][scPosZ]);
        cache_get_value_name_float(r, "rot_z", gSpeedCams[r][scRotZ]);
        cache_get_value_name_int(r, "active", actInt);
        gSpeedCams[r][scActive] = (actInt != 0);
        if (gSpeedCams[r][scRange] < 6.0) gSpeedCams[r][scRange] = 18.0;
        SpeedCam_SpawnVisual(r);
        gSpeedCamCount++;
    }
    printf("[SPEEDCAM] %d kamera kecepatan berhasil dimuat dari database.", gSpeedCamCount);
    return 1;
}

stock SpeedCam_FindSlotByDbId(dbId)
{
    for (new i = 0; i < SPEEDCAM_MAX; i++)
    {
        if (gSpeedCams[i][scUsed] && gSpeedCams[i][scDbId] == dbId) return i;
    }
    return -1;
}

// Dipanggil dari OnHudTick (500ms) agar kendaraan kecepatan tinggi (>140 km/h) tetap terdeteksi presisi
stock SpeedCam_CheckPlayer(playerid)
{
    if (gSpeedCamCount <= 0) return;
    if (!gPlayer[playerid][pLoggedIn] || !gPlayer[playerid][pSpawned] || gPlayer[playerid][pKnockedDown]) return;
    if (GetPlayerState(playerid) != PLAYER_STATE_DRIVER) return;
    if (GetPlayerInterior(playerid) != 0 || GetPlayerVirtualWorld(playerid) != 0) return;

    // Pengecualian kendaraan dinas darurat SAPD & EMS on-duty
    if (gFactionPlayer[playerid][fpDuty] && (gPlayer[playerid][pFactionId] == FACTION_SAPD || gPlayer[playerid][pFactionId] == FACTION_EMS))
    {
        return;
    }

    new vid = GetPlayerVehicleID(playerid);
    if (vid <= 0 || vid >= MAX_VEHICLES || !IsValidVehicle(vid)) return;
    new model = GetVehicleModel(vid);
    if (Veh_IsBicycle(model)) return;

    new Float:vx, Float:vy, Float:vz;
    GetVehicleVelocity(vid, vx, vy, vz);
    new speedKmh = floatround(floatsqroot((vx * vx) + (vy * vy) + (vz * vz)) * 180.0);
    if (speedKmh <= 55) return;

    new Float:px, Float:py, Float:pz;
    GetVehiclePos(vid, px, py, pz);
    new now = GetTickCount();

    for (new i = 0; i < SPEEDCAM_MAX; i++)
    {
        if (!gSpeedCams[i][scUsed] || !gSpeedCams[i][scActive]) continue;
        if (speedKmh <= gSpeedCams[i][scLimit]) continue;

        new Float:dx = px - gSpeedCams[i][scPosX];
        new Float:dy = py - gSpeedCams[i][scPosY];
        new Float:dz = pz - gSpeedCams[i][scPosZ];
        new Float:r = gSpeedCams[i][scRange];
        if ((dx * dx + dy * dy) > (r * r) || floatabs(dz) > 6.0) continue;

        if (gSpeedCamLastHitTick[playerid][i] != 0 && (now - gSpeedCamLastHitTick[playerid][i]) < SPEEDCAM_COOLDOWN_MS)
        {
            continue;
        }
        gSpeedCamLastHitTick[playerid][i] = now;

        new fine = gSpeedCams[i][scFine];
        if (fine < 50) fine = 250;

        new vName[49], plate[17], reason[160], bannerMsg[192];
        Veh_GetModelName(model, vName, sizeof(vName));
        if (gVehRuntime[vid][vrActive] && gVehRuntime[vid][vrPlate][0] != '\0')
        {
            format(plate, sizeof(plate), "%s", gVehRuntime[vid][vrPlate]);
        }
        else
        {
            format(plate, sizeof(plate), "TANPA-PLAT");
        }

        format(reason, sizeof(reason), "Tilang %s: %d km/h (batas %d km/h) · %s [%s]",
            gSpeedCams[i][scLabel], speedKmh, gSpeedCams[i][scLimit], vName, plate);

        // Flash suara kamera + banner peringatan + tagihan resmi ke player_bills (bayar via Billing / auto-potong Econ_Charge)
        PlayerPlaySound(playerid, 1132, 0.0, 0.0, 0.0);
        format(bannerMsg, sizeof(bannerMsg), "%s · Kecepatan %d km/h (Batas %d km/h) · Tagihan tilang $%d masuk Billing (/billing).",
            gSpeedCams[i][scLabel], speedKmh, gSpeedCams[i][scLimit], fine);
        Hud_SendBanner(playerid, "danger", "FLASH SPEED CAMERA!", bannerMsg, 5200, true);
        Hud_Notify(playerid, "warning", "Tilang Elektronik (E-TLE)", bannerMsg, 5500);

        Billing_CreateSystemBill(playerid, "Speed Camera SAPD", "SAPD", fine, "Bank", 1440, reason);
        Db_AuditLog("vehicle", "speedcam_fine", gPlayer[playerid][pUserId], gPlayer[playerid][pCharId], 0, 0, reason);

        // Siaran radar ke SAPD on-duty yang tidak mematikan /togspeedtrap
        new pName[MAX_PLAYER_NAME + 1], pdMsg[192];
        Player_GetRpName(playerid, pName, sizeof(pName));
        format(pdMsg, sizeof(pdMsg), "[RADAR] %s [%s] melaju %d/%d km/h di %s (Tilang $%d).",
            vName, plate, speedKmh, gSpeedCams[i][scLimit], gSpeedCams[i][scLabel], fine);
        for (new idx = 0; idx < gConnectedCount; idx++)
        {
            new pd = gConnectedPlayers[idx];
            if (IsPlayerConnected(pd) && gPlayer[pd][pLoggedIn]
                && gPlayer[pd][pFactionId] == FACTION_SAPD && gFactionPlayer[pd][fpDuty]
                && !gSpeedCamAlertMuted[pd])
            {
                Hud_Notify(pd, "info", "Speed Camera SAPD", pdMsg, 5000);
            }
        }
        return;
    }
}

// =========================================================================
// Perintah Admin & SAPD: /speedmenu, /gotospeedcam, /togspeedtrap
// =========================================================================
CMD:speedmenu(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn]) return 1;
    if (Admin_GetLevel(playerid) < 4)
    {
        Admin_LogAuthDenied(playerid, "cmd:speedmenu");
        Hud_Notify(playerid, "error", "Speed Camera", "Perintah /speedmenu khusus Admin Level 4+.", 3600);
        return 1;
    }

    new sub[16], rest[128];
    if (sscanf(params, "s[16]S()[128]", sub, rest))
    {
        Hud_Notify(playerid, "info", "Penggunaan /speedmenu",
            "/speedmenu [list | create <limit> <denda> <nama> | limit <id> <50-200> | fine <id> <50-5000> | toggle <id> | delete <id>]", 6500);
        return 1;
    }

    if (!strcmp(sub, "list", true))
    {
        new activeCnt = 0;
        for (new i = 0; i < SPEEDCAM_MAX; i++)
        {
            if (gSpeedCams[i][scUsed] && gSpeedCams[i][scActive]) activeCnt++;
        }
        new msg[128];
        format(msg, sizeof(msg), "Total Speed Camera terdaftar: %d (%d aktif). Gunakan /gotospeedcam [id] untuk inspeksi.", gSpeedCamCount, activeCnt);
        Hud_Notify(playerid, "info", "Daftar Speed Camera", msg, 5500);
        return 1;
    }

    if (!strcmp(sub, "create", true))
    {
        new limit = 80, fine = 250, label[49] = "Speed Camera Kota";
        if (sscanf(rest, "I(80)I(250)S(Speed Camera Kota)[49]", limit, fine, label))
        {
            Hud_Notify(playerid, "info", "Speed Camera", "Format: /speedmenu create [limit 50-200] [denda 50-5000] [nama lokasi]", 4500);
            return 1;
        }
        if (limit < 50 || limit > 200 || fine < 50 || fine > 5000)
        {
            Hud_Notify(playerid, "error", "Speed Camera", "Batas kecepatan harus 50-200 km/h dan denda $50-$5.000.", 4000);
            return 1;
        }
        new freeSlot = -1;
        for (new i = 0; i < SPEEDCAM_MAX; i++)
        {
            if (!gSpeedCams[i][scUsed]) { freeSlot = i; break; }
        }
        if (freeSlot == -1)
        {
            Hud_Notify(playerid, "error", "Speed Camera", "Kapasitas maksimal Speed Camera server tercapai.", 4000);
            return 1;
        }

        new Float:px, Float:py, Float:pz, Float:pa;
        GetPlayerPos(playerid, px, py, pz);
        GetPlayerFacingAngle(playerid, pa);

        gSpeedCams[freeSlot][scUsed] = true;
        gSpeedCams[freeSlot][scDbId] = 0;
        format(gSpeedCams[freeSlot][scLabel], 49, "%s", label);
        gSpeedCams[freeSlot][scRange] = 18.0;
        gSpeedCams[freeSlot][scLimit] = limit;
        gSpeedCams[freeSlot][scFine] = fine;
        gSpeedCams[freeSlot][scPosX] = px;
        gSpeedCams[freeSlot][scPosY] = py;
        gSpeedCams[freeSlot][scPosZ] = pz;
        gSpeedCams[freeSlot][scRotZ] = pa;
        gSpeedCams[freeSlot][scActive] = true;
        gSpeedCamCount++;

        SetPlayerPos(playerid, px + (2.0 * floatsin(-pa, degrees)), py + (2.0 * floatcos(-pa, degrees)), pz + 0.3);

        new q[384];
        mysql_format(gDbHandle, q, sizeof(q),
            "INSERT INTO speedcameras (label, detect_range, speed_limit, fine_amount, pos_x, pos_y, pos_z, rot_z, active) " \
            "VALUES ('%e', 18.0, %d, %d, %f, %f, %f, %f, 1)",
            label, limit, fine, px, py, pz, pa);
        mysql_tquery(gDbHandle, q, "OnSpeedCamCreated", "ii", playerid, freeSlot);
        return 1;
    }

    if (!strcmp(sub, "limit", true))
    {
        new id, newLimit;
        if (sscanf(rest, "dd", id, newLimit) || newLimit < 50 || newLimit > 200)
        {
            Hud_Notify(playerid, "info", "Speed Camera", "Format: /speedmenu limit [id] [50-200]", 4000);
            return 1;
        }
        new idx = SpeedCam_FindSlotByDbId(id);
        if (idx == -1) { Hud_Notify(playerid, "error", "Speed Camera", "ID Speed Camera tidak ditemukan.", 3600); return 1; }
        gSpeedCams[idx][scLimit] = newLimit;
        SpeedCam_SpawnVisual(idx);
        new q[160];
        mysql_format(gDbHandle, q, sizeof(q), "UPDATE speedcameras SET speed_limit=%d WHERE id=%d", newLimit, id);
        mysql_tquery(gDbHandle, q);
        new msg[112];
        format(msg, sizeof(msg), "Batas Speed Camera #%d diubah menjadi %d km/h.", id, newLimit);
        Hud_Notify(playerid, "success", "Speed Camera", msg, 3800);
        return 1;
    }

    if (!strcmp(sub, "fine", true))
    {
        new id, newFine;
        if (sscanf(rest, "dd", id, newFine) || newFine < 50 || newFine > 5000)
        {
            Hud_Notify(playerid, "info", "Speed Camera", "Format: /speedmenu fine [id] [50-5000]", 4000);
            return 1;
        }
        new idx = SpeedCam_FindSlotByDbId(id);
        if (idx == -1) { Hud_Notify(playerid, "error", "Speed Camera", "ID Speed Camera tidak ditemukan.", 3600); return 1; }
        gSpeedCams[idx][scFine] = newFine;
        SpeedCam_SpawnVisual(idx);
        new q[160];
        mysql_format(gDbHandle, q, sizeof(q), "UPDATE speedcameras SET fine_amount=%d WHERE id=%d", newFine, id);
        mysql_tquery(gDbHandle, q);
        new msg[112];
        format(msg, sizeof(msg), "Denda Speed Camera #%d diubah menjadi $%d.", id, newFine);
        Hud_Notify(playerid, "success", "Speed Camera", msg, 3800);
        return 1;
    }

    if (!strcmp(sub, "toggle", true))
    {
        new id;
        if (sscanf(rest, "d", id)) { Hud_Notify(playerid, "info", "Speed Camera", "Format: /speedmenu toggle [id]", 3600); return 1; }
        new idx = SpeedCam_FindSlotByDbId(id);
        if (idx == -1) { Hud_Notify(playerid, "error", "Speed Camera", "ID Speed Camera tidak ditemukan.", 3600); return 1; }
        gSpeedCams[idx][scActive] = !gSpeedCams[idx][scActive];
        SpeedCam_SpawnVisual(idx);
        new q[160];
        mysql_format(gDbHandle, q, sizeof(q), "UPDATE speedcameras SET active=%d WHERE id=%d", gSpeedCams[idx][scActive] ? 1 : 0, id);
        mysql_tquery(gDbHandle, q);
        new msg[112];
        format(msg, sizeof(msg), "Speed Camera #%d kini %s.", id, gSpeedCams[idx][scActive] ? "AKTIF" : "NONAKTIF");
        Hud_Notify(playerid, "success", "Speed Camera", msg, 3800);
        return 1;
    }

    if (!strcmp(sub, "delete", true))
    {
        new id;
        if (sscanf(rest, "d", id)) { Hud_Notify(playerid, "info", "Speed Camera", "Format: /speedmenu delete [id]", 3600); return 1; }
        new idx = SpeedCam_FindSlotByDbId(id);
        if (idx == -1) { Hud_Notify(playerid, "error", "Speed Camera", "ID Speed Camera tidak ditemukan.", 3600); return 1; }
        SpeedCam_DestroyVisual(idx);
        gSpeedCams[idx][scUsed] = false;
        gSpeedCams[idx][scActive] = false;
        if (gSpeedCamCount > 0) gSpeedCamCount--;
        new q[160];
        mysql_format(gDbHandle, q, sizeof(q), "UPDATE speedcameras SET active=0 WHERE id=%d", id);
        mysql_tquery(gDbHandle, q);
        new msg[112];
        format(msg, sizeof(msg), "Speed Camera #%d telah dinonaktifkan dan dihapus dari jalan.", id);
        Hud_Notify(playerid, "success", "Speed Camera", msg, 3800);
        return 1;
    }

    Hud_Notify(playerid, "warning", "Speed Camera", "Sub-perintah tidak dikenali. Gunakan: list, create, limit, fine, toggle, delete.", 4200);
    return 1;
}
alias:speedmenu("spm")

public OnSpeedCamCreated(adminid, slotIdx)
{
    new insId = cache_insert_id();
    if (slotIdx >= 0 && slotIdx < SPEEDCAM_MAX && gSpeedCams[slotIdx][scUsed])
    {
        gSpeedCams[slotIdx][scDbId] = insId;
        SpeedCam_SpawnVisual(slotIdx);
    }
    if (IsPlayerConnected(adminid))
    {
        new msg[128];
        format(msg, sizeof(msg), "Speed Camera #%d berhasil dibuat (%d km/h, denda $%d).",
            insId, gSpeedCams[slotIdx][scLimit], gSpeedCams[slotIdx][scFine]);
        Hud_Notify(adminid, "success", "Speed Camera", msg, 4200);
    }
    return 1;
}

CMD:gotospeedcam(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn]) return 1;
    if (!Admin_HasActionPerm(playerid, ACT_GOTO))
    {
        Admin_LogAuthDenied(playerid, "cmd:gotospeedcam");
        Hud_Notify(playerid, "error", "Akses Ditolak", "Minimal Helper (Level 1).", 3500);
        return 1;
    }
    new id = 1;
    sscanf(params, "I(1)", id);
    new idx = SpeedCam_FindSlotByDbId(id);
    if (idx == -1)
    {
        Hud_Notify(playerid, "error", "Teleport SpeedCam", "ID Speed Camera tidak ditemukan (1..22).", 3800);
        return 1;
    }
    AdminWorld_SaveBackPos(playerid);
    SetPlayerInterior(playerid, 0);
    SetPlayerVirtualWorld(playerid, 0);
    SetPlayerPos(playerid, gSpeedCams[idx][scPosX] + 2.5, gSpeedCams[idx][scPosY], gSpeedCams[idx][scPosZ] + 0.5);
    new msg[112];
    format(msg, sizeof(msg), "Berpindah ke Speed Camera #%d (%s).", id, gSpeedCams[idx][scLabel]);
    Hud_Notify(playerid, "success", "Teleport SpeedCam", msg, 3800);
    return 1;
}

CMD:togspeedtrap(playerid, const params[])
{
    #pragma unused params
    if (!gPlayer[playerid][pLoggedIn]) return 1;
    if (gPlayer[playerid][pFactionId] != FACTION_SAPD)
    {
        Hud_Notify(playerid, "error", "Radar SAPD", "Perintah ini khusus anggota Kepolisian SAPD.", 3600);
        return 1;
    }
    gSpeedCamAlertMuted[playerid] = !gSpeedCamAlertMuted[playerid];
    Hud_Notify(playerid, "info", "Radar Speed Camera",
        gSpeedCamAlertMuted[playerid] ? "Notifikasi radar Speed Camera DIMATIKAN." : "Notifikasi radar Speed Camera DIAKTIFKAN.", 3600);
    return 1;
}
