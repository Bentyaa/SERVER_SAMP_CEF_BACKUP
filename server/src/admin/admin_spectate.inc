#if defined _SRC_ADMIN_SPECTATE_INC
    #endinput
#endif
#define _SRC_ADMIN_SPECTATE_INC

// Sistem Spectate Admin TERISOLASI PENUH dari jalur spectate charselect:
//   - Memakai flag terpisah `pAdminSpectating` & `pAdminSpecRestoring`
//   - TIDAK pernah mengubah `pLoggedIn`, `pSpawned`, maupun `pCharSelectOpen`
//   - Menyimpan & memulihkan snapshot Pos, Angle, Interior, VirtualWorld, HP, Armour
//   - Menangani target disconnect, target /gantikarakter, pindah kendaraan, & pindah Int/VW
//   - `/gantikarakter` ditolak selama `pAdminSpectating == true`

forward bool:Admin_IsSpectating(playerid);
forward bool:Admin_HandleSpectateRestoreSpawn(playerid);
forward Admin_GetSaveSnapshotPos(playerid, &Float:x, &Float:y, &Float:z, &Float:a, &interior, &vw);
forward Admin_StopSpectate(playerid, const notifyMsg[], bool:silent);
forward Admin_StopSpectatorsOf(targetid, const reason[]);
forward Admin_OnTargetStateChange(targetid);

public bool:Admin_IsSpectating(playerid)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS)
    {
        return false;
    }
    return gAdminState[playerid][pAdminSpectating];
}

public Admin_GetSaveSnapshotPos(playerid, &Float:x, &Float:y, &Float:z, &Float:a, &interior, &vw)
{
    x = gAdminState[playerid][pAdminSpecOrigX];
    y = gAdminState[playerid][pAdminSpecOrigY];
    z = gAdminState[playerid][pAdminSpecOrigZ];
    a = gAdminState[playerid][pAdminSpecOrigA];
    interior = gAdminState[playerid][pAdminSpecOrigInt];
    vw = gAdminState[playerid][pAdminSpecOrigVw];
    return 1;
}

static stock Admin_AttachSpectateCamera(adminid, targetid)
{
    new tInt = GetPlayerInterior(targetid);
    new tVw = GetPlayerVirtualWorld(targetid);
    new tVeh = GetPlayerVehicleID(targetid);

    SetPlayerInterior(adminid, tInt);
    SetPlayerVirtualWorld(adminid, tVw);

    if (tVeh != 0 && IsPlayerInAnyVehicle(targetid))
    {
        PlayerSpectateVehicle(adminid, tVeh);
    }
    else
    {
        PlayerSpectatePlayer(adminid, targetid);
    }

    gAdminState[adminid][pAdminSpecLastInt] = tInt;
    gAdminState[adminid][pAdminSpecLastVw] = tVw;
    gAdminState[adminid][pAdminSpecLastVehId] = tVeh;
}

stock bool:Admin_StartSpectate(adminid, targetid)
{
    if (!IsPlayerConnected(adminid) || !gPlayer[adminid][pLoggedIn])
    {
        return false;
    }
    if (!Admin_HasActionPerm(adminid, ACT_SPECTATE))
    {
        Admin_LogAuthDenied(adminid, "spectate", targetid);
        Hud_Notify(adminid, "error", "Spectate", "Anda tidak memiliki izin spectate (min. Helper / Level 1).", 4000);
        return false;
    }
    if (gPlayer[adminid][pKnockedDown])
    {
        Hud_Notify(adminid, "error", "Spectate", "Tidak dapat spectate saat sedang pingsan.", 4000);
        return false;
    }
    if (AdminNoClip_IsActive(adminid))
    {
        Hud_Notify(adminid, "error", "Spectate", "Matikan mode NoClip (/noclip) terlebih dahulu sebelum memulai spectate.", 4000);
        return false;
    }
    if (targetid == INVALID_PLAYER_ID || !IsPlayerConnected(targetid) || !gPlayer[targetid][pLoggedIn])
    {
        Hud_Notify(adminid, "error", "Spectate", "Target tidak ditemukan atau belum masuk kota.", 4000);
        return false;
    }
    if (targetid == adminid)
    {
        Hud_Notify(adminid, "error", "Spectate", "Anda tidak dapat men-spectate diri sendiri.", 4000);
        return false;
    }
    if (gAdminState[targetid][pAdminSpectating])
    {
        Hud_Notify(adminid, "error", "Spectate", "Target sedang dalam mode spectate.", 4000);
        return false;
    }

    // Ambil snapshot posisi/Int/VW/HP/Armour HANYA saat pertama kali masuk mode spectate
    if (!gAdminState[adminid][pAdminSpectating])
    {
        new Float:x, Float:y, Float:z, Float:a, Float:hp, Float:ap;
        GetPlayerPos(adminid, x, y, z);
        GetPlayerFacingAngle(adminid, a);
        GetPlayerHealth(adminid, hp);
        GetPlayerArmour(adminid, ap);

        gAdminState[adminid][pAdminSpecOrigX] = x;
        gAdminState[adminid][pAdminSpecOrigY] = y;
        gAdminState[adminid][pAdminSpecOrigZ] = z;
        gAdminState[adminid][pAdminSpecOrigA] = a;
        gAdminState[adminid][pAdminSpecOrigInt] = GetPlayerInterior(adminid);
        gAdminState[adminid][pAdminSpecOrigVw] = GetPlayerVirtualWorld(adminid);
        gAdminState[adminid][pAdminSpecOrigHp] = (hp > 5.0) ? hp : 100.0;
        gAdminState[adminid][pAdminSpecOrigArmour] = ap;
    }

    gAdminState[adminid][pAdminSpectating] = true;
    gAdminState[adminid][pAdminSpecRestoring] = false;
    gAdminState[adminid][pAdminSpecTarget] = targetid;
    gAdminState[adminid][pAdminSpecTargetCharId] = gPlayer[targetid][pCharId];

    // Masuk mode kamera spectate tanpa menyentuh pLoggedIn, pSpawned, atau pCharSelectOpen
    TogglePlayerSpectating(adminid, true);
    Admin_AttachSpectateCamera(adminid, targetid);

    new targetName[MAX_PLAYER_NAME + 1], summary[160], msg[144];
    Player_GetRpName(targetid, targetName, sizeof(targetName));
    format(summary, sizeof(summary), "Mulai spectate %s (%s, ID %d)", targetName, gPlayer[targetid][pAccountName], targetid);
    Db_AuditLog("admin", "spectate_start", gPlayer[adminid][pUserId], gPlayer[adminid][pCharId],
        gPlayer[targetid][pUserId], gPlayer[targetid][pCharId], summary);

    format(msg, sizeof(msg), "Memantau %s (ID: %d). Ketik /spec off atau buka /tx untuk berhenti.", targetName, targetid);
    Hud_Notify(adminid, "info", "Spectate Aktif", msg, 5000);
    return true;
}

public Admin_StopSpectate(playerid, const notifyMsg[], bool:silent)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS || !gAdminState[playerid][pAdminSpectating])
    {
        return 0;
    }

    new prevTarget = gAdminState[playerid][pAdminSpecTarget];
    new prevTargetUserId = (prevTarget != INVALID_PLAYER_ID && IsPlayerConnected(prevTarget)) ? gPlayer[prevTarget][pUserId] : 0;
    new prevTargetCharId = gAdminState[playerid][pAdminSpecTargetCharId];

    gAdminState[playerid][pAdminSpectating] = false;
    gAdminState[playerid][pAdminSpecTarget] = INVALID_PLAYER_ID;
    gAdminState[playerid][pAdminSpecTargetCharId] = 0;
    gAdminState[playerid][pAdminSpecLastVehId] = 0;
    gAdminState[playerid][pAdminSpecLastInt] = 0;
    gAdminState[playerid][pAdminSpecLastVw] = 0;

    if (IsPlayerConnected(playerid) && gPlayer[playerid][pLoggedIn])
    {
        gAdminState[playerid][pAdminSpecRestoring] = true;
        SetSpawnInfo(
            playerid,
            NO_TEAM,
            gPlayer[playerid][pSkin],
            gAdminState[playerid][pAdminSpecOrigX],
            gAdminState[playerid][pAdminSpecOrigY],
            gAdminState[playerid][pAdminSpecOrigZ],
            gAdminState[playerid][pAdminSpecOrigA],
            WEAPON_FIST, 0,
            WEAPON_FIST, 0,
            WEAPON_FIST, 0
        );
        TogglePlayerSpectating(playerid, false);

        Db_AuditLog("admin", "spectate_stop", gPlayer[playerid][pUserId], gPlayer[playerid][pCharId],
            prevTargetUserId, prevTargetCharId, "Berhenti dari mode spectate admin");

        if (!silent && notifyMsg[0] != '\0')
        {
            Hud_Notify(playerid, "info", "Spectate", notifyMsg, 4500);
        }
        if (gPlayer[playerid][pAdminPanelOpen])
        {
            CallLocalFunction("AdminPanel_SendInit", "i", playerid);
        }
    }
    return 1;
}

// Dipanggil di awal OnPlayerSpawn untuk memulihkan posisi/Int/VW/HP/Armour pra-spectate
// tanpa melewati alur spawn karakter biasa maupun mereset HUD.
public bool:Admin_HandleSpectateRestoreSpawn(playerid)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS || !gAdminState[playerid][pAdminSpecRestoring])
    {
        return false;
    }

    gAdminState[playerid][pAdminSpecRestoring] = false;

    SetPlayerSkin(playerid, Ped_Resolve(playerid, gPlayer[playerid][pSkin]));
    SetPlayerInterior(playerid, gAdminState[playerid][pAdminSpecOrigInt]);
    SetPlayerVirtualWorld(playerid, gAdminState[playerid][pAdminSpecOrigVw]);
    SetPlayerPos(playerid, gAdminState[playerid][pAdminSpecOrigX], gAdminState[playerid][pAdminSpecOrigY], gAdminState[playerid][pAdminSpecOrigZ] + 0.10);
    SetPlayerFacingAngle(playerid, gAdminState[playerid][pAdminSpecOrigA]);

    new Float:hp = gAdminState[playerid][pAdminSpecOrigHp];
    if (hp < 5.0) hp = 100.0;
    SetPlayerHealth(playerid, hp);
    SetPlayerArmour(playerid, gAdminState[playerid][pAdminSpecOrigArmour]);
    Player_ApplyMoney(playerid);
    SetCameraBehindPlayer(playerid);
    TogglePlayerControllable(playerid, !gAdminState[playerid][asFrozen]);
    Hud_SyncPlayer(playerid, false);
    return true;
}

public Admin_StopSpectatorsOf(targetid, const reason[])
{
    if (targetid == INVALID_PLAYER_ID)
    {
        return 0;
    }

    new stopped = 0;
    for (new idx = 0; idx < gConnectedCount; idx++)
    {
        new adminid = gConnectedPlayers[idx];
        if (IsPlayerConnected(adminid) && gAdminState[adminid][pAdminSpectating] && gAdminState[adminid][pAdminSpecTarget] == targetid)
        {
            Admin_StopSpectate(adminid, reason, false);
            stopped++;
        }
    }
    return stopped;
}

public Admin_OnTargetStateChange(targetid)
{
    if (targetid == INVALID_PLAYER_ID || !IsPlayerConnected(targetid) || !gPlayer[targetid][pLoggedIn])
    {
        return 0;
    }

    for (new idx = 0; idx < gConnectedCount; idx++)
    {
        new adminid = gConnectedPlayers[idx];
        if (IsPlayerConnected(adminid) && gAdminState[adminid][pAdminSpectating] && gAdminState[adminid][pAdminSpecTarget] == targetid)
        {
            Admin_AttachSpectateCamera(adminid, targetid);
        }
    }
    return 1;
}

// Dipanggil berkala (500ms) dari OnHudTick untuk menyinkronkan perpindahan Int/VW/kendaraan target
stock Admin_SpectateTick()
{
    for (new idx = 0; idx < gConnectedCount; idx++)
    {
        new adminid = gConnectedPlayers[idx];
        if (!IsPlayerConnected(adminid) || !gAdminState[adminid][pAdminSpectating])
        {
            continue;
        }

        new targetid = gAdminState[adminid][pAdminSpecTarget];
        if (targetid == INVALID_PLAYER_ID
            || !IsPlayerConnected(targetid)
            || !gPlayer[targetid][pLoggedIn]
            || gPlayer[targetid][pCharId] != gAdminState[adminid][pAdminSpecTargetCharId])
        {
            Admin_StopSpectate(adminid, "[SPECTATE] Target keluar atau mengganti karakter; spectate dihentikan otomatis.", false);
            continue;
        }

        new curInt = GetPlayerInterior(targetid);
        new curVw = GetPlayerVirtualWorld(targetid);
        new curVeh = GetPlayerVehicleID(targetid);
        if (curInt != gAdminState[adminid][pAdminSpecLastInt]
            || curVw != gAdminState[adminid][pAdminSpecLastVw]
            || curVeh != gAdminState[adminid][pAdminSpecLastVehId])
        {
            Admin_AttachSpectateCamera(adminid, targetid);
        }
    }
}
