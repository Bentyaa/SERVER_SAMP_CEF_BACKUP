#include <open.mp>
#pragma dynamic 65536
#include <crashdetect>
#include <a_mysql>
#include <sscanf2>
#include <streamer>
#include <Pawn.CMD>
#include <cef>
#include <sampvoice>

#include "core/config.inc"
#include "core/database.inc"
#include "core/discord_log.inc"
#include "player/player_data.inc"
#include "economy/economy_config.inc"
#include "economy/economy_db.inc"
#include "cef/evo_keys.inc"
#include "cef/cef_bridge.inc"
#include "hud/hud_system.inc"
#include "economy/atm_system.inc"
#include "economy/economy_api.inc"
#include "economy/payday_system.inc"
#include "economy/bank_system.inc"
#include "admin/admin_config.inc"
#include "admin/admin_core.inc"
#include "admin/admin_spectate.inc"
#include "player/needs_system.inc"
#include "inventory/inv_config.inc"
#include "inventory/inv_catalog.inc"
#include "inventory/inv_core.inc"
#include "inventory/drop_system.inc"
#include "inventory/storage_system.inc"
#include "inventory/shop_system.inc"
#include "inventory/inventory_system.inc"
#include "character/ped_registry.inc"
#include "character/char_system.inc"
#include "auth/auth_system.inc"
#include "commands/rp_chat.inc"
#include "commands/admin_cmds.inc"
#include "admin/admin_moderation.inc"
#include "admin/admin_world.inc"
#include "admin/admin_noclip.inc"
#include "admin/admin_reports.inc"
#include "admin/admin_tools.inc"
#include "admin/admin_panel.inc"
#include "world/world_system.inc"
#include "vehicles/veh_system.inc"
#include "jobs/job_system.inc"
#include "factions/faction_system.inc"
#include "lifestyle/lifestyle_system.inc"
#include "vehicles/veh_ctrl.inc"
#include "economy/billing_system.inc"
#include "chat/chat_ui.inc"
#include "properties/prop_system.inc"
#include "vehicles/veh_modshop.inc"
#include "vehicles/speedcam.inc"
#include "vehicles/veh_advanced.inc"
#include "vehicles/carsteal.inc"
#include "inventory/crafting_system.inc"
#include "lifestyle/oxtarget_system.inc"
#include "lifestyle/oxtarget_manager.inc"
#include "hud/hud_helptext.inc"
#include "hud/pause_system.inc"
#include "voice/voice_system.inc"

new gHudTimer = -1;
new gNeedsTimer = -1;
new gSaveTimer = -1;
new gModTimer = -1;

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
    ManualVehicleEngineAndLights();

    AddPlayerClass(DEFAULT_SPAWN_SKIN, DEFAULT_SPAWN_X, DEFAULT_SPAWN_Y, DEFAULT_SPAWN_Z, DEFAULT_SPAWN_A,
        WEAPON_FIST, 0, WEAPON_FIST, 0, WEAPON_FIST, 0);

    for (new i = 0; i < MAX_PLAYERS; i++)
    {
        gPlayer[i][pLoadingTimer] = -1;
        gPlayer[i][pKnockAnimTimer] = -1;
    }

    Inv_InitCatalogDefaults();
    RpChat_Init();
    Admin_InitAll();
    AdminWorld_Init();
    gAdminServerStartTick = GetTickCount();
    Db_Init();
    if (Db_IsConnected())
    {
        mysql_tquery(gDbHandle, "UPDATE characters SET is_online=0 WHERE is_online<>0");
    }
    Econ_DbInit();
    Econ_RunShopGrantBuilderTests();
    CefBridge_Init();
    Admin_LoadRanksFromDb();
    Atm_LoadFromDb();
    Inv_LoadCatalogFromDb();
    World_InitAll();
    Veh_InitAll();
    Job_InitAll();
    Faction_InitAll();
    Lifestyle_InitAll();
    Prop_InitAll();
    VehMod_InitAll();
    SpeedCam_InitAll();
    VehAdv_InitAll();
    CarSteal_InitAll();
    Craft_InitAll();
    Voice_InitAll();
    OxTarget_RebuildAreaMarkers();
    OxTargetMgr_Init();
    SetTimer("OxTarget_RebuildAreaMarkers", 2500, false);

    gHudTimer = SetTimer("OnHudTick", 500, true);
    gNeedsTimer = SetTimer("OnNeedsTick", NEEDS_TICK_INTERVAL_MS, true);
    gSaveTimer = SetTimer("OnAutoSaveTick", 300000, true);
    gModTimer = SetTimer("OnAdminModSecondTick", 1000, true);

    print("[CORE] OnGameModeInit selesai (Fase M1-M7: Ekonomi + Inventory + Admin + Dunia + Kendaraan + Pekerjaan + Faksi + Lifestyle/HP/Wardrobe/Radial aktif).");
    return 1;
}

public OnGameModeExit()
{
    if (gHudTimer != -1) KillTimer(gHudTimer);
    if (gNeedsTimer != -1) KillTimer(gNeedsTimer);
    if (gSaveTimer != -1) KillTimer(gSaveTimer);
    if (gModTimer != -1) KillTimer(gModTimer);

    for (new idx = 0; idx < gConnectedCount; idx++)
    {
        new i = gConnectedPlayers[idx];
        if (IsPlayerConnected(i) && gPlayer[i][pLoggedIn])
        {
            Player_Save(i);
            Char_SetOnlineStatus(gPlayer[i][pCharId], false);
        }
    }
    if (Db_IsConnected())
    {
        mysql_tquery(gDbHandle, "UPDATE characters SET is_online=0 WHERE is_online<>0");
    }

    OxTargetMgr_Shutdown();
    OxTarget_DestroyAreaMarkers();
    Voice_DestroyAll();
    Craft_DestroyAll();
    CarSteal_DestroyAll();
    VehAdv_DestroyAll();
    SpeedCam_DestroyAll();
    VehMod_DestroyAll();
    Prop_DestroyAll();
    Lifestyle_DestroyAll();
    RpChat_DestroyAll();
    Faction_DestroyAll();
    Job_DestroyAll();
    Veh_DestroyAll();
    World_DestroyAll();
    Atm_DestroyAll();
    Drop_DestroyAll();
    Storage_DestroyAll();
    Shop_DestroyAll();
    Econ_DbClose();
    Db_Close();
    return 1;
}

public OnPlayerConnect(playerid)
{
    gArtReady[playerid] = false;
    new blankStudio[E_STUDIO];
    Studio[playerid] = blankStudio;
    Player_AddConnected(playerid);
    Player_ResetData(playerid);
    Evo_DefaultKeys(playerid);
    Inv_ResetPlayer(playerid);
    World_ResetPlayer(playerid);
    Veh_OnPlayerConnect(playerid);
    Job_OnPlayerConnect(playerid);
    Faction_OnPlayerConnect(playerid);
    Lifestyle_OnPlayerConnect(playerid);
    Prop_OnPlayerConnect(playerid);
    VehMod_ResetPlayerSession(playerid);
    SpeedCam_OnPlayerConnect(playerid);
    VehAdv_ResetPlayer(playerid);
    CarSteal_OnPlayerConnect(playerid);
    Craft_ResetPlayer(playerid);
    Voice_OnPlayerConnect(playerid);
    AdminMod_OnPlayerConnect(playerid);

    new name[MAX_PLAYER_NAME + 1];
    GetPlayerName(playerid, name, sizeof(name));
    printf("[CORE] Pemain terhubung: %s (ID: %d)", name, playerid);
    SendClientMessage(playerid, COLOR_INFO, "Selamat datang di " SERVER_DISPLAY_NAME "! Menunggu inisialisasi UI CEF...");
    return 1;
}

public OnPlayerDisconnect(playerid, reason)
{
    AdminWorld_SpawnDisconnectMarker(playerid, reason);
    AdminPanel_ForceClose(playerid, "Disconnect");
    CefBridge_CloseTicket(playerid);
    AdminNoClip_Stop(playerid, true, "", true);
    AdminWorld_DisableDutyTools(playerid);
    Admin_StopSpectatorsOf(playerid, "[SPECTATE] Target terputus dari server; spectate dihentikan otomatis.");
    Player_RemoveConnected(playerid);
    if (gPlayer[playerid][pLoggedIn])
    {
        new discBody[128];
        format(discBody, sizeof(discBody), "Karakter **%s** (ID %d) keluar dari kota (reason=%d).",
            gPlayer[playerid][pCharName], playerid, reason);
        DiscordLog_Enqueue("leave", "Pemain Keluar", discBody, "#94A3B8", gPlayer[playerid][pUserId], gPlayer[playerid][pCharId]);
        Player_Save(playerid);
        Char_SetOnlineStatus(gPlayer[playerid][pCharId], false);
    }
    Needs_ClearKnockPos(playerid);
    CefBridge_CloseLoading(playerid);
    CefBridge_CloseLogin(playerid);
    CefBridge_CloseCharSelect(playerid);
    CefBridge_CloseCredits(playerid);
    Bank_Close(playerid);
    Shop_Close(playerid);
    Storage_CloseForPlayer(playerid);
    CefBridge_CloseInventory(playerid);
    CefBridge_CloseAdmin(playerid);
    CefBridge_CloseVehicle(playerid);
    CefBridge_CloseJob(playerid);
    CefBridge_CloseFaction(playerid);
    CefBridge_ClosePhone(playerid);
    CefBridge_CloseWardrobe(playerid);
    CefBridge_CloseRadial(playerid);
    CefBridge_CloseProperty(playerid);
    CefBridge_CloseModshop(playerid);
    CefBridge_CloseCrafting(playerid);
    CefBridge_CloseRadio(playerid);
    CefBridge_ClosePause(playerid);
    CefBridge_CloseHud(playerid);
    ProgressBar_Cancel(playerid, false);
    OxTargetMgr_OnDisconnect(playerid);
    OxTarget_OnPlayerDisconnect(playerid);
    Voice_OnPlayerDisconnect(playerid);
    Craft_ResetPlayer(playerid);
    CarSteal_OnPlayerDisconnect(playerid);
    VehAdv_OnPlayerDisconnect(playerid);
    Prop_OnPlayerDisconnect(playerid);
    Lifestyle_OnPlayerDisconnect(playerid);
    RpChat_OnPlayerDisconnect(playerid);
    Faction_OnPlayerDisconnect(playerid);
    Job_OnPlayerDisconnect(playerid);
    Veh_OnPlayerDisconnect(playerid);
    Player_ResetData(playerid);
    Inv_ResetPlayer(playerid);
    World_ResetPlayer(playerid);
    return 1;
}

public OnPlayerRequestClass(playerid, classid)
{
    #pragma unused classid
    if (!gPlayer[playerid][pLoggedIn])
    {
        gPlayer[playerid][pSpawned] = false;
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
        gPlayer[playerid][pSpawned] = false;
        TogglePlayerSpectating(playerid, true);
        return 1;
    }

    // Pemulihan pasca-spectate & pasca-noclip admin (terisolasi penuh dari alur charselect & spawn biasa)
    if (Admin_HandleSpectateRestoreSpawn(playerid))
    {
        return 1;
    }
    if (AdminNoClip_HandleRestoreSpawn(playerid))
    {
        return 1;
    }

    if (gAdminState[playerid][asSessionStartTick] == 0)
    {
        gAdminState[playerid][asSessionStartTick] = GetTickCount();
    }

    gPlayer[playerid][pSpawned] = true;
    printf("[CORE] Spawn playerid=%d state=%d knocked=%d", playerid, _:GetPlayerState(playerid), gPlayer[playerid][pKnockedDown] ? 1 : 0);
    SetPlayerSkin(playerid, Ped_Resolve(playerid, gPlayer[playerid][pSkin]));

    if (gPlayer[playerid][pKnockedDown] && gPlayer[playerid][pHasKnockPos])
    {
        // Urutan pemulihan knockdown: Interior -> VirtualWorld -> Pos -> FacingAngle -> Senjata -> Animasi
        SetPlayerInterior(playerid, gPlayer[playerid][pKnockInt]);
        SetPlayerVirtualWorld(playerid, gPlayer[playerid][pKnockVw]);
        SetPlayerPos(playerid, gPlayer[playerid][pKnockX], gPlayer[playerid][pKnockY], gPlayer[playerid][pKnockZ] + 0.15);
        SetPlayerFacingAngle(playerid, gPlayer[playerid][pKnockA]);
        Needs_RestoreKnockWeapons(playerid);
        SetPlayerArmour(playerid, gPlayer[playerid][pArmour]);
        Player_ApplyMoney(playerid);
        SetCameraBehindPlayer(playerid);
        Needs_SetKnockdown(playerid, true, false);
    }
    else
    {
        SetPlayerInterior(playerid, gPlayer[playerid][pInterior]);
        SetPlayerVirtualWorld(playerid, gPlayer[playerid][pVirtualWorld]);
        SetPlayerHealth(playerid, gPlayer[playerid][pHealth] > 5.0 ? gPlayer[playerid][pHealth] : 100.0);
        SetPlayerArmour(playerid, gPlayer[playerid][pArmour]);
        Player_ApplyMoney(playerid);
        SetCameraBehindPlayer(playerid);

        if (gPlayer[playerid][pKnockedDown])
        {
            Needs_SetKnockdown(playerid, true, true);
        }
        else
        {
            TogglePlayerControllable(playerid, !gAdminState[playerid][asFrozen]);
        }
        if (gAdminState[playerid][asJailed] && gAdminState[playerid][asJailRemSec] > 0)
        {
            AdminMod_ApplyJailPosition(playerid);
            new jMsg[192];
            format(jMsg, sizeof(jMsg), "Anda masih menjalani hukuman penjara admin (sisa %d menit %d detik). Alasan: %s",
                gAdminState[playerid][asJailRemSec] / 60, gAdminState[playerid][asJailRemSec] % 60, gAdminState[playerid][asJailReason]);
            Hud_Notify(playerid, "warning", "Penjara Admin", jMsg, 6000);
        }
        else
        {
            Faction_OnPlayerSpawn(playerid);
        }
        Lifestyle_OnPlayerSpawn(playerid);
    }

    Hud_SyncPlayer(playerid, true);
    return 1;
}

public OnPlayerDeath(playerid, killerid, WEAPON:reason)
{
    #pragma unused killerid, reason
    ProgressBar_Cancel(playerid, false);
    CefBridge_CloseModshop(playerid);
    CefBridge_CloseCrafting(playerid);
    CarSteal_CancelMission(playerid, "Anda pingsan saat menjalankan kontrak Car Steal.");
    OxTargetMgr_OnDeath(playerid);
    Studio_End(playerid);
    OxTarget_OnPlayerDeath(playerid);
    if (gPlayer[playerid][pLoggedIn])
    {
        // Ambil snapshot posisi & perlengkapan SEBELUM perubahan state/respawn
        Needs_CaptureKnockPos(playerid);
        Needs_CaptureKnockLoadout(playerid);

        new team = GetPlayerTeam(playerid);
        new WEAPON:w1 = WEAPON_FIST, a1 = 0;
        new WEAPON:w2 = WEAPON_FIST, a2 = 0;
        new WEAPON:w3 = WEAPON_FIST, a3 = 0;
        new found = 0;
        for (new s = 0; s < 13 && found < 3; s++)
        {
            if (gKnockWeapons[playerid][s] != WEAPON_FIST && gKnockAmmo[playerid][s] > 0)
            {
                if (found == 0) { w1 = gKnockWeapons[playerid][s]; a1 = gKnockAmmo[playerid][s]; }
                else if (found == 1) { w2 = gKnockWeapons[playerid][s]; a2 = gKnockAmmo[playerid][s]; }
                else if (found == 2) { w3 = gKnockWeapons[playerid][s]; a3 = gKnockAmmo[playerid][s]; }
                found++;
            }
        }

        gPlayer[playerid][pHealth] = 15.0;
        gPlayer[playerid][pKnockedDown] = true;
        gPlayer[playerid][pKnockdownSec] = KNOCKDOWN_RECOVERY_SEC;
        Admin_OnPlayerKnockdown(playerid);
        Job_OnPlayerDeath(playerid);
        Faction_OnPlayerDeath(playerid);
        Lifestyle_OnPlayerDeath(playerid);
        RpChat_ClearBubble(playerid);
        Hud_StopProgress(playerid, true);
        Hud_HideHelpText(playerid);

        SetSpawnInfo(
            playerid,
            team,
            Ped_Resolve(playerid, gPlayer[playerid][pSkin]),
            gPlayer[playerid][pKnockX],
            gPlayer[playerid][pKnockY],
            gPlayer[playerid][pKnockZ] + 0.15,
            gPlayer[playerid][pKnockA],
            w1, a1,
            w2, a2,
            w3, a3
        );
    }
    return 1;
}

public OnDialogResponse(playerid, dialogid, response, listitem, inputtext[])
{
    if (OxTargetMgr_OnDialogResponse(playerid, dialogid, response, listitem, inputtext))
    {
        return 1;
    }
    return 0;
}

public OnPlayerClickMap(playerid, Float:fX, Float:fY, Float:fZ)
{
    AdminWorld_OnClickMap(playerid, fX, fY, fZ);
    return 1;
}

public OnPlayerTakeDamage(playerid, issuerid, Float:amount, WEAPON:weaponid, bodypart)
{
    if (gAdminState[playerid][asGodMode] && Admin_IsDuty(playerid))
    {
        SetPlayerHealth(playerid, 100.0);
        gPlayer[playerid][pHealth] = 100.0;
        return 1;
    }
    FacP2C_OnPlayerTakeDamage(playerid, issuerid, amount, weaponid, bodypart);
    return 1;
}

public OnPlayerUpdate(playerid)
{
    RpChat_OnPlayerUpdate(playerid);
    Pause_OnPlayerUpdate(playerid);
    if (gAdminState[playerid][pAdminNoClip])
    {
        AdminNoClip_OnPlayerUpdate(playerid);
    }
    return 1;
}

public OnPlayerStateChange(playerid, PLAYER_STATE:newstate, PLAYER_STATE:oldstate)
{
    if (newstate != PLAYER_STATE_ONFOOT) Studio_End(playerid);
    Veh_OnPlayerStateChange(playerid, newstate, oldstate);
    Job_OnPlayerStateChange(playerid, newstate, oldstate);
    Admin_OnTargetStateChange(playerid);
    return 1;
}

public OnPlayerKeyStateChange(playerid, KEY:newkeys, KEY:oldkeys)
{
    // Inside an active deer node, hunting consumes ALT before ox_target starts.
    if (Faction_OnKeyStateChange(playerid, newkeys, oldkeys)) return 1;
    if (OxTarget_OnKeyStateChange(playerid, newkeys, oldkeys)) return 1;
    if (Veh_OnKeyStateChange(playerid, newkeys, oldkeys)) return 1;
    if (Job_OnKeyStateChange(playerid, newkeys, oldkeys)) return 1;
    if (Lifestyle_OnKeyStateChange(playerid, newkeys, oldkeys)) return 1;
    World_OnPlayerKeyStateChange(playerid, newkeys, oldkeys);
    return 1;
}

public OnPlayerEditAttachedObject(playerid, EDIT_RESPONSE:response, index, modelid, boneid, Float:fOffsetX, Float:fOffsetY, Float:fOffsetZ, Float:fRotX, Float:fRotY, Float:fRotZ, Float:fScaleX, Float:fScaleY, Float:fScaleZ)
{
    Wardrobe_OnEditAttachedObject(playerid, _:response, index, modelid, boneid, fOffsetX, fOffsetY, fOffsetZ, fRotX, fRotY, fRotZ, fScaleX, fScaleY, fScaleZ);
    return 1;
}

public OnPlayerEnterCheckpoint(playerid)
{
    Job_OnEnterCheckpoint(playerid);
    CarSteal_OnEnterCheckpoint(playerid);
    if (gPlayer[playerid][pWpActive] && gPlayer[playerid][pWpHasPhysicalCp] && !gPlayer[playerid][pJobCpActive])
    {
        Minimap_ClearManualWaypoint(playerid);
        Hud_Notify(playerid, "success", "GPS Peta Kota", "Anda telah tiba di tujuan GPS.", 3000);
    }
    return 1;
}

public OnPlayerEnterRaceCheckpoint(playerid)
{
    Job_OnEnterRaceCheckpoint(playerid);
    return 1;
}

public OnPlayerLeaveDynamicArea(playerid, STREAMER_TAG_AREA:areaid)
{
    // Sidejob Petani Rumput (Fase 3A): keluar dari area dinamis rumput = mower memotong rumput.
    return 1;
}

public OnVehicleDeath(vehicleid, killerid)
{
    FacP2C_CleanupVehicleVisuals(vehicleid);
    Veh_OnVehicleDeath(vehicleid, killerid);
    return 1;
}

public OnVehicleDamageStatusUpdate(vehicleid, playerid)
{
    VehMod_OnVehicleDamageStatus(vehicleid, playerid);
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
        if (IsPlayerConnected(i) && gPlayer[i][pLoggedIn])
        {
            Inv_CheckPlayerProximity(i);
            SpeedCam_CheckPlayer(i);
            FacP2C_CheckSpikes(i);
            if (gPlayer[i][pHudOpen])
            {
                Hud_SyncPlayer(i, false);
                HudHelp_CheckPlayer(i);
                Pause_OnHudTick(i);
            }
        }
    }
    Admin_SpectateTick();
    AdminWorld_Tick();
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
public OnPlayerFinishedDownloading(playerid, virtualworld)
{
    if (!IsPlayerConnected(playerid) || virtualworld != GetPlayerVirtualWorld(playerid)) return 1;
    gArtReady[playerid] = true;
    if (Studio[playerid][stOpen])
    {
        Studio_Show(playerid);
        return 1;
    }
    if (gPlayer[playerid][pSpawned] && !gFactionPlayer[playerid][fpDuty] && gPlayer[playerid][pSkin] >= 20000)
        SetPlayerSkin(playerid, Ped_Resolve(playerid, gPlayer[playerid][pSkin]));
    return 1;
}
