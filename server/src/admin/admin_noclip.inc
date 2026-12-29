#if defined _SRC_ADMIN_NOCLIP_INC
    #endinput
#endif
#define _SRC_ADMIN_NOCLIP_INC

// Sistem NoClip Kustom Admin (Irisan 5 — Terpisah dari Spectate & CharSelect):
//   - Wajib Senior Admin (Lv 3+ / ACT_NOCLIP), wajib ON DUTY, dan !pKnockedDown.
//   - Memakai flag terpisah `pAdminNoClip` & `pAdminNoClipRestoring`.
//   - TIDAK pernah mengubah `pLoggedIn`, `pSpawned`, atau `pCharSelectOpen`.
//   - Saling eksklusif dengan `pAdminSpectating` dan diblokir pada `/gantikarakter`.
//   - Pergerakan kamera bebas via `CreatePlayerObject(19300)` + `AttachCameraToPlayerObject`
//     + `MovePlayerObject` berdasarkan `GetPlayerCameraFrontVector` & `GetPlayerKeys`.
//   - Nol command debug (/camerapos* dilarang).

forward bool:AdminNoClip_IsActive(playerid);
forward bool:AdminNoClip_HandleRestoreSpawn(playerid);
forward AdminNoClip_GetSaveSnapshotPos(playerid, &Float:x, &Float:y, &Float:z, &Float:a, &interior, &vw);
forward AdminNoClip_Stop(playerid, bool:returnToOrigin, const notifyMsg[], bool:silent);

public bool:AdminNoClip_IsActive(playerid)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS)
    {
        return false;
    }
    return gAdminState[playerid][pAdminNoClip];
}

public AdminNoClip_GetSaveSnapshotPos(playerid, &Float:x, &Float:y, &Float:z, &Float:a, &interior, &vw)
{
    x = gAdminState[playerid][pAdminNoClipOrigX];
    y = gAdminState[playerid][pAdminNoClipOrigY];
    z = gAdminState[playerid][pAdminNoClipOrigZ];
    a = gAdminState[playerid][pAdminNoClipOrigA];
    interior = gAdminState[playerid][pAdminNoClipOrigInt];
    vw = gAdminState[playerid][pAdminNoClipOrigVw];
    return 1;
}

static stock Float:AdminNoClip_ClampCoord(Float:val, Float:minVal, Float:maxVal)
{
    if (val < minVal) return minVal;
    if (val > maxVal) return maxVal;
    return val;
}

stock bool:AdminNoClip_Start(playerid, bool:fromPanel = false)
{
    if (!IsPlayerConnected(playerid) || !gPlayer[playerid][pLoggedIn])
    {
        return false;
    }
    if (!Admin_HasActionPerm(playerid, ACT_NOCLIP))
    {
        Admin_LogAuthDenied(playerid, "noclip");
        Hud_Notify(playerid, "error", "NoClip", "NoClip khusus Senior Admin (Level 3+).", 4000);
        if (fromPanel) AdminPanel_SendFeedback(playerid, false, "NoClip khusus Senior Admin (Level 3+).");
        return false;
    }
    if (!Admin_IsDuty(playerid))
    {
        Hud_Notify(playerid, "error", "NoClip", "Wajib ON DUTY (/aduty) untuk mengaktifkan NoClip.", 4000);
        if (fromPanel) AdminPanel_SendFeedback(playerid, false, "Wajib ON DUTY (/aduty) untuk mengaktifkan NoClip.");
        return false;
    }
    if (gPlayer[playerid][pKnockedDown])
    {
        Hud_Notify(playerid, "error", "NoClip", "Tidak dapat mengaktifkan NoClip saat pingsan.", 4000);
        if (fromPanel) AdminPanel_SendFeedback(playerid, false, "Tidak dapat mengaktifkan NoClip saat pingsan.");
        return false;
    }
    if (Admin_IsSpectating(playerid))
    {
        Hud_Notify(playerid, "error", "NoClip", "Hentikan mode Spectate (/spec off) terlebih dahulu sebelum mengaktifkan NoClip.", 4000);
        if (fromPanel) AdminPanel_SendFeedback(playerid, false, "Hentikan mode Spectate terlebih dahulu sebelum NoClip.");
        return false;
    }
    if (gAdminState[playerid][pAdminNoClip])
    {
        if (fromPanel) AdminPanel_SendFeedback(playerid, true, "Mode NoClip sudah aktif.");
        return true;
    }

    // Simpan snapshot asal (untuk Teleport Back, Player_Save, dan rollback darurat)
    AdminWorld_SaveBackPos(playerid);

    new Float:x, Float:y, Float:z, Float:a, Float:hp, Float:ap;
    GetPlayerPos(playerid, x, y, z);
    GetPlayerFacingAngle(playerid, a);
    GetPlayerHealth(playerid, hp);
    GetPlayerArmour(playerid, ap);

    gAdminState[playerid][pAdminNoClipOrigX] = x;
    gAdminState[playerid][pAdminNoClipOrigY] = y;
    gAdminState[playerid][pAdminNoClipOrigZ] = z;
    gAdminState[playerid][pAdminNoClipOrigA] = a;
    gAdminState[playerid][pAdminNoClipOrigInt] = GetPlayerInterior(playerid);
    gAdminState[playerid][pAdminNoClipOrigVw] = GetPlayerVirtualWorld(playerid);
    gAdminState[playerid][pAdminNoClipOrigHp] = (hp > 5.0) ? hp : 100.0;
    gAdminState[playerid][pAdminNoClipOrigArmour] = ap;

    gAdminState[playerid][pAdminNoClipLandX] = x;
    gAdminState[playerid][pAdminNoClipLandY] = y;
    gAdminState[playerid][pAdminNoClipLandZ] = z;
    gAdminState[playerid][pAdminNoClipLandA] = a;

    if (gAdminState[playerid][pAdminNoClipObj] != 0 && gAdminState[playerid][pAdminNoClipObj] != INVALID_OBJECT_ID)
    {
        DestroyPlayerObject(playerid, gAdminState[playerid][pAdminNoClipObj]);
        gAdminState[playerid][pAdminNoClipObj] = INVALID_OBJECT_ID;
    }

    gAdminState[playerid][pAdminNoClip] = true;
    gAdminState[playerid][pAdminNoClipRestoring] = false;
    gAdminState[playerid][pAdminNoClipLastTick] = 0;
    gAdminState[playerid][pAdminNoClipLastDir] = 0;

    // Masuk mode kamera terbang tanpa pernah menyentuh pLoggedIn, pSpawned, atau pCharSelectOpen
    TogglePlayerSpectating(playerid, true);
    new obj = CreatePlayerObject(playerid, ADMIN_NOCLIP_CAM_MODEL, x, y, z + 0.6, 0.0, 0.0, 0.0);
    gAdminState[playerid][pAdminNoClipObj] = obj;
    AttachCameraToPlayerObject(playerid, obj);

    Db_AuditLog("admin", "noclip_on", gPlayer[playerid][pUserId], gPlayer[playerid][pCharId], 0, 0,
        "Mengaktifkan mode NoClip kustom (On Duty)");

    Hud_Notify(playerid, "success", "NoClip Aktif",
        "Kontrol: WASD (gerak), Mouse (arah), SPRINT (cepat), ALT (pelan), JUMP/CROUCH (naik/turun). /noclip untuk keluar.", 6500);
    if (fromPanel)
    {
        AdminPanel_SendInit(playerid);
        AdminPanel_SendFeedback(playerid, true, "Mode NoClip aktif! Tutup /tx (ESC) untuk mulai terbang.");
    }
    return true;
}

public AdminNoClip_Stop(playerid, bool:returnToOrigin, const notifyMsg[], bool:silent)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS || !gAdminState[playerid][pAdminNoClip])
    {
        return 0;
    }

    new Float:lx = gAdminState[playerid][pAdminNoClipOrigX];
    new Float:ly = gAdminState[playerid][pAdminNoClipOrigY];
    new Float:lz = gAdminState[playerid][pAdminNoClipOrigZ];
    new Float:la = gAdminState[playerid][pAdminNoClipOrigA];

    new obj = gAdminState[playerid][pAdminNoClipObj];
    if (!returnToOrigin && IsPlayerConnected(playerid) && obj != 0 && obj != INVALID_OBJECT_ID)
    {
        new Float:ox, Float:oy, Float:oz;
        if (GetPlayerObjectPos(playerid, obj, ox, oy, oz))
        {
            lx = AdminNoClip_ClampCoord(ox, -3400.0, 3400.0);
            ly = AdminNoClip_ClampCoord(oy, -3400.0, 3400.0);
            lz = AdminNoClip_ClampCoord(oz, -80.0, 1500.0);
        }
        new Float:fvX, Float:fvY, Float:fvZ;
        GetPlayerCameraFrontVector(playerid, fvX, fvY, fvZ);
        if (fvX != 0.0 || fvY != 0.0)
        {
            la = atan2(-fvX, fvY);
        }
    }

    if (IsPlayerConnected(playerid) && obj != 0 && obj != INVALID_OBJECT_ID)
    {
        StopPlayerObject(playerid, obj);
        DestroyPlayerObject(playerid, obj);
    }

    gAdminState[playerid][pAdminNoClip] = false;
    gAdminState[playerid][pAdminNoClipObj] = INVALID_OBJECT_ID;
    gAdminState[playerid][pAdminNoClipLastTick] = 0;
    gAdminState[playerid][pAdminNoClipLastDir] = 0;
    gAdminState[playerid][pAdminNoClipLandX] = lx;
    gAdminState[playerid][pAdminNoClipLandY] = ly;
    gAdminState[playerid][pAdminNoClipLandZ] = lz;
    gAdminState[playerid][pAdminNoClipLandA] = la;

    if (IsPlayerConnected(playerid) && gPlayer[playerid][pLoggedIn])
    {
        gAdminState[playerid][pAdminNoClipRestoring] = true;
        SetSpawnInfo(
            playerid,
            NO_TEAM,
            gPlayer[playerid][pSkin],
            lx, ly, lz, la,
            WEAPON_FIST, 0,
            WEAPON_FIST, 0,
            WEAPON_FIST, 0
        );
        TogglePlayerSpectating(playerid, false);

        Db_AuditLog("admin", "noclip_off", gPlayer[playerid][pUserId], gPlayer[playerid][pCharId], 0, 0,
            returnToOrigin ? "Mematikan NoClip (kembali ke posisi asal)" : "Mematikan NoClip (mendarat di posisi kamera)");

        if (!silent && notifyMsg[0] != '\0')
        {
            Hud_Notify(playerid, "info", "NoClip", notifyMsg, 4500);
        }
        if (gPlayer[playerid][pAdminPanelOpen])
        {
            CallLocalFunction("AdminPanel_SendInit", "i", playerid);
        }
    }
    return 1;
}

// Dipanggil di awal OnPlayerSpawn untuk mendarat bersih tanpa mengganggu alur charselect/HUD
public bool:AdminNoClip_HandleRestoreSpawn(playerid)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS || !gAdminState[playerid][pAdminNoClipRestoring])
    {
        return false;
    }

    gAdminState[playerid][pAdminNoClipRestoring] = false;

    SetPlayerSkin(playerid, Ped_Resolve(playerid, gPlayer[playerid][pSkin]));
    SetPlayerInterior(playerid, gAdminState[playerid][pAdminNoClipOrigInt]);
    SetPlayerVirtualWorld(playerid, gAdminState[playerid][pAdminNoClipOrigVw]);
    SetPlayerPos(playerid,
        gAdminState[playerid][pAdminNoClipLandX],
        gAdminState[playerid][pAdminNoClipLandY],
        gAdminState[playerid][pAdminNoClipLandZ] + 0.15);
    SetPlayerFacingAngle(playerid, gAdminState[playerid][pAdminNoClipLandA]);

    new Float:hp = gAdminState[playerid][pAdminNoClipOrigHp];
    if (gAdminState[playerid][asGodMode] && Admin_IsDuty(playerid)) hp = 100.0;
    else if (hp < 5.0) hp = 100.0;
    SetPlayerHealth(playerid, hp);
    SetPlayerArmour(playerid, gAdminState[playerid][pAdminNoClipOrigArmour]);
    Player_ApplyMoney(playerid);
    SetCameraBehindPlayer(playerid);
    TogglePlayerControllable(playerid, !gAdminState[playerid][asFrozen]);
    Hud_SyncPlayer(playerid, false);
    return true;
}

// Dipanggil dari OnPlayerUpdate (throttled ~60ms agar ringan & responsif)
stock AdminNoClip_OnPlayerUpdate(playerid)
{
    if (!gAdminState[playerid][pAdminNoClip])
    {
        return 1;
    }

    // Penjaga otomatis: jika duty mati, pingsan, atau level turun -> hentikan segera
    if (!Admin_IsDuty(playerid) || gPlayer[playerid][pKnockedDown] || !Admin_HasActionPerm(playerid, ACT_NOCLIP))
    {
        AdminNoClip_Stop(playerid, true, "[NOCLIP] Mode NoClip dihentikan otomatis.", false);
        return 1;
    }

    new obj = gAdminState[playerid][pAdminNoClipObj];
    if (obj == 0 || obj == INVALID_OBJECT_ID)
    {
        AdminNoClip_Stop(playerid, true, "[NOCLIP] Objek kamera tidak valid; mode dihentikan.", false);
        return 1;
    }

    new now = GetTickCount();
    if (gAdminState[playerid][pAdminNoClipLastTick] != 0
        && (now - gAdminState[playerid][pAdminNoClipLastTick]) >= 0
        && (now - gAdminState[playerid][pAdminNoClipLastTick]) < 60)
    {
        return 1;
    }
    gAdminState[playerid][pAdminNoClipLastTick] = now;

    new KEY:keys, ud, lr;
    GetPlayerKeys(playerid, keys, ud, lr);

    new Float:vert = 0.0;
    if (keys & KEY_JUMP) vert += 1.0;
    if (keys & KEY_CROUCH) vert -= 1.0;

    if (ud == 0 && lr == 0 && vert == 0.0)
    {
        if (gAdminState[playerid][pAdminNoClipLastDir] != 0)
        {
            StopPlayerObject(playerid, obj);
            gAdminState[playerid][pAdminNoClipLastDir] = 0;
        }
        return 1;
    }

    new Float:ox, Float:oy, Float:oz;
    if (!GetPlayerObjectPos(playerid, obj, ox, oy, oz))
    {
        return 1;
    }

    new Float:fvX, Float:fvY, Float:fvZ;
    GetPlayerCameraFrontVector(playerid, fvX, fvY, fvZ);

    new Float:dx = 0.0, Float:dy = 0.0, Float:dz = 0.0;
    if (ud < 0) // Maju (W)
    {
        dx += fvX;
        dy += fvY;
        dz += fvZ;
    }
    else if (ud > 0) // Mundur (S)
    {
        dx -= fvX;
        dy -= fvY;
        dz -= fvZ;
    }

    // Vektor kanan horizontal = (fvY, -fvX, 0)
    if (lr > 0) // Kanan (D)
    {
        dx += fvY;
        dy -= fvX;
    }
    else if (lr < 0) // Kiri (A)
    {
        dx -= fvY;
        dy += fvX;
    }

    dz += vert * 0.85;

    new Float:mag = floatsqroot((dx * dx) + (dy * dy) + (dz * dz));
    if (mag < 0.001)
    {
        return 1;
    }
    dx /= mag;
    dy /= mag;
    dz /= mag;

    new Float:speed = ADMIN_NOCLIP_MOVE_SPEED;
    if (keys & KEY_SPRINT) speed = ADMIN_NOCLIP_FAST_SPEED;
    else if (keys & KEY_WALK) speed = ADMIN_NOCLIP_SLOW_SPEED;

    new Float:nx = AdminNoClip_ClampCoord(ox + (dx * ADMIN_NOCLIP_STEP_DIST), -3400.0, 3400.0);
    new Float:ny = AdminNoClip_ClampCoord(oy + (dy * ADMIN_NOCLIP_STEP_DIST), -3400.0, 3400.0);
    new Float:nz = AdminNoClip_ClampCoord(oz + (dz * ADMIN_NOCLIP_STEP_DIST), -80.0, 1500.0);

    MovePlayerObject(playerid, obj, nx, ny, nz, speed);
    gAdminState[playerid][pAdminNoClipLastDir] = 1;
    return 1;
}

CMD:noclip(playerid, const params[])
{
    #pragma unused params
    if (!gPlayer[playerid][pLoggedIn])
    {
        Hud_Notify(playerid, "error", "NoClip", "Anda harus masuk ke karakter terlebih dahulu.", 3500);
        return 1;
    }
    if (AdminNoClip_IsActive(playerid))
    {
        AdminNoClip_Stop(playerid, false, "[NOCLIP] Mode NoClip dimatikan; mendarat di lokasi kamera.", false);
        return 1;
    }
    AdminNoClip_Start(playerid, false);
    return 1;
}
