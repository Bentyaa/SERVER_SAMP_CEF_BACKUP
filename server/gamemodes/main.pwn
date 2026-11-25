#include <open.mp>
#include <crashdetect>
#include <a_mysql>
#include <samp_bcrypt>
#include <sscanf2>
#include <streamer>
#include <Pawn.CMD>
#include <cef>

#include "core/config.inc"
#include "core/database.inc"
#include "player/player_data.inc"
#include "cef/cef_bridge.inc"
#include "hud/hud_system.inc"
#include "player/needs_system.inc"
#include "inventory/inventory_system.inc"
#include "character/char_system.inc"
#include "auth/auth_system.inc"
#include "commands/rp_chat.inc"
#include "commands/admin_cmds.inc"

new gHudTimer = -1;
new gNeedsTimer = -1;
new gSaveTimer = -1;

main()
{
    print("==========================================");
    print(" " SERVER_DISPLAY_NAME " — Gamemode Loaded");
    print("==========================================");
}

public OnGameModeInit()
{
    SetGameModeText(SERVER_GAMEMODE_TEXT);
    UsePlayerPedAnims();
    DisableInteriorEnterExits();
    EnableStuntBonusForAll(false);

    AddPlayerClass(DEFAULT_SPAWN_SKIN, DEFAULT_SPAWN_X, DEFAULT_SPAWN_Y, DEFAULT_SPAWN_Z, DEFAULT_SPAWN_A,
        WEAPON_FIST, 0, WEAPON_FIST, 0, WEAPON_FIST, 0);

    Inv_InitCatalogDefaults();
    Db_Init();
    CefBridge_Init();

    gHudTimer = SetTimer("OnHudTick", 500, true);
    gNeedsTimer = SetTimer("OnNeedsTick", NEEDS_TICK_INTERVAL_MS, true);
    gSaveTimer = SetTimer("OnAutoSaveTick", 300000, true);

    print("[CORE] OnGameModeInit selesai (Fase M1 aktif).");
    return 1;
}

public OnGameModeExit()
{
    if (gHudTimer != -1) KillTimer(gHudTimer);
    if (gNeedsTimer != -1) KillTimer(gNeedsTimer);
    if (gSaveTimer != -1) KillTimer(gSaveTimer);

    for (new idx = 0; idx < gConnectedCount; idx++)
    {
        new i = gConnectedPlayers[idx];
        if (IsPlayerConnected(i) && gPlayer[i][pLoggedIn])
        {
            Player_Save(i);
        }
    }

    Db_Close();
    return 1;
}

public OnPlayerConnect(playerid)
{
    Player_AddConnected(playerid);
    Player_ResetData(playerid);
    Inv_ResetPlayer(playerid);

    new name[MAX_PLAYER_NAME + 1];
    GetPlayerName(playerid, name, sizeof(name));
    printf("[CORE] Pemain terhubung: %s (ID: %d)", name, playerid);
    SendClientMessage(playerid, COLOR_INFO, "Selamat datang di " SERVER_DISPLAY_NAME "! Menunggu inisialisasi UI CEF...");
    return 1;
}

public OnPlayerDisconnect(playerid, reason)
{
    #pragma unused reason
    Player_RemoveConnected(playerid);
    if (gPlayer[playerid][pLoggedIn])
    {
        Player_Save(playerid);
    }
    CefBridge_CloseLoading(playerid);
    CefBridge_CloseLogin(playerid);
    CefBridge_CloseCharSelect(playerid);
    CefBridge_CloseCredits(playerid);
    CefBridge_CloseInventory(playerid);
    CefBridge_CloseHud(playerid);
    Player_ResetData(playerid);
    Inv_ResetPlayer(playerid);
    return 1;
}

public OnPlayerRequestClass(playerid, classid)
{
    #pragma unused classid
    if (!gPlayer[playerid][pLoggedIn])
    {
        TogglePlayerSpectating(playerid, true);
        SetPlayerCameraPos(playerid, 1745.0, -1935.0, 28.0);
        SetPlayerCameraLookAt(playerid, 1715.2720, -1912.2260, 13.5665);
        return 1;
    }
    Player_SpawnCharacter(playerid);
    return 1;
}

public OnPlayerSpawn(playerid)
{
    if (!gPlayer[playerid][pLoggedIn])
    {
        TogglePlayerSpectating(playerid, true);
        return 1;
    }

    TogglePlayerSpectating(playerid, false);
    SetPlayerSkin(playerid, gPlayer[playerid][pSkin]);
    SetPlayerInterior(playerid, gPlayer[playerid][pInterior]);
    SetPlayerVirtualWorld(playerid, gPlayer[playerid][pVirtualWorld]);
    SetPlayerHealth(playerid, gPlayer[playerid][pHealth] > 5.0 ? gPlayer[playerid][pHealth] : 100.0);
    SetPlayerArmour(playerid, gPlayer[playerid][pArmour]);
    Player_ApplyMoney(playerid);
    SetCameraBehindPlayer(playerid);

    if (gPlayer[playerid][pKnockedDown])
    {
        Needs_SetKnockdown(playerid, true);
    }

    Hud_SyncPlayer(playerid, true);
    return 1;
}

public OnPlayerDeath(playerid, killerid, WEAPON:reason)
{
    #pragma unused killerid, reason
    if (gPlayer[playerid][pLoggedIn])
    {
        gPlayer[playerid][pHealth] = 25.0;
        gPlayer[playerid][pKnockedDown] = true;
        gPlayer[playerid][pKnockdownSec] = KNOCKDOWN_RECOVERY_SEC;
        GetPlayerPos(playerid, gPlayer[playerid][pPosX], gPlayer[playerid][pPosY], gPlayer[playerid][pPosZ]);
        GetPlayerFacingAngle(playerid, gPlayer[playerid][pPosA]);
        gPlayer[playerid][pInterior] = GetPlayerInterior(playerid);
        gPlayer[playerid][pVirtualWorld] = GetPlayerVirtualWorld(playerid);
    }
    return 1;
}

public OnPlayerText(playerid, text[])
{
    return RpChat_HandlePlayerText(playerid, text);
}

forward OnHudTick();
public OnHudTick()
{
    for (new idx = 0; idx < gConnectedCount; idx++)
    {
        new i = gConnectedPlayers[idx];
        if (IsPlayerConnected(i) && gPlayer[i][pLoggedIn] && gPlayer[i][pHudOpen])
        {
            Hud_SyncPlayer(i, false);
        }
    }
    return 1;
}

forward OnNeedsTick();
public OnNeedsTick()
{
    for (new idx = 0; idx < gConnectedCount; idx++)
    {
        new i = gConnectedPlayers[idx];
        if (IsPlayerConnected(i) && gPlayer[i][pLoggedIn])
        {
            Needs_ProcessPlayerMinute(i);
        }
    }
    return 1;
}

forward OnAutoSaveTick();
public OnAutoSaveTick()
{
    for (new idx = 0; idx < gConnectedCount; idx++)
    {
        new i = gConnectedPlayers[idx];
        if (IsPlayerConnected(i) && gPlayer[i][pLoggedIn])
        {
            Player_Save(i);
        }
    }
    return 1;
}
