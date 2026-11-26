#if defined _SRC_CEF_BRIDGE_INC
    #endinput
#endif
#define _SRC_CEF_BRIDGE_INC

stock CefBridge_Init()
{
    // Referensi: server/include/cef.inc & Wiki Resources-and-http-cef.md
    CEF_AddResource(CEF_RESOURCE_NAME);

    // Loading Screen (diadaptasi dari Asyrafi Community)
    CEF_RegisterEvent("loadingscreen:ui_ready", "OnCefLoadingUiReady");

    // Auth / Login
    CEF_RegisterEvent("auth:ui_ready", "OnCefAuthUiReady");
    CEF_RegisterEvent("auth:login", "OnCefAuthLogin", Argument_String, Argument_String);
    CEF_RegisterEvent("auth:register", "OnCefAuthRegister", Argument_String, Argument_String);

    // Character Select / Creation (Fase M1)
    CEF_RegisterEvent("char:ui_ready", "OnCefCharUiReady");
    CEF_RegisterEvent("char:select", "OnCefCharSelect", Argument_Integer);
    CEF_RegisterEvent("char:create", "OnCefCharCreate", Argument_String, Argument_Integer, Argument_String, Argument_String, Argument_Integer);
    CEF_RegisterEvent("char:logout", "OnCefCharLogout");

    // Custom HUD (ASYRAFI HUD — ASYRAFI STUDIOS)
    CEF_RegisterEvent("hud:pageReady", "OnCefHudPageReady");
    CEF_RegisterEvent("hud:minimap", "OnCefHudMinimap", Argument_Bool);
    CEF_RegisterEvent("hud:saveSettings", "OnCefHudSaveSettings", Argument_String);
    CEF_RegisterEvent("hud:resetSettings", "OnCefHudResetSettings");
    CEF_RegisterEvent("hud:closeSettings", "OnCefHudCloseSettings");

    // Inventory (Vanilla Opsi Inv-A)
    CEF_RegisterEvent("inv:ui_ready", "OnCefInvUiReady");
    CEF_RegisterEvent("inv:use", "OnCefInvUse", Argument_Integer);
    CEF_RegisterEvent("inv:drop", "OnCefInvDrop", Argument_Integer, Argument_Integer);
    CEF_RegisterEvent("inv:close", "OnCefInvClose");

    // Credits UI
    CEF_RegisterEvent("credits:close", "OnCefCreditsClose");

    // Bank & ATM (Irisan 1 / BROWSER_ID_BANK = 1006)
    CEF_RegisterEvent("bank:ui_ready", "OnCefBankUiReady");
    CEF_RegisterEvent("bank:deposit", "OnCefBankDeposit", Argument_String);
    CEF_RegisterEvent("bank:withdraw", "OnCefBankWithdraw", Argument_String);
    CEF_RegisterEvent("bank:transfer_lookup", "OnCefBankTransferLookup", Argument_String, Argument_String, Argument_String);
    CEF_RegisterEvent("bank:transfer_confirm", "OnCefBankTransferConfirm", Argument_String, Argument_String, Argument_String);
    CEF_RegisterEvent("bank:transfer_cancel", "OnCefBankTransferCancel");
    CEF_RegisterEvent("bank:claim_payday", "OnCefBankClaimPayday");
    CEF_RegisterEvent("bank:history", "OnCefBankHistory");
    CEF_RegisterEvent("bank:close", "OnCefBankClose");

    // Admin Panel /tx (Irisan 2 & 3 / BROWSER_ID_ADMIN = 1008)
    CEF_RegisterEvent("admin:ready", "OnCefAdminReady");
    CEF_RegisterEvent("admin:close", "OnCefAdminClose");
    CEF_RegisterEvent("admin:req_dashboard", "OnCefAdminReqDashboard");
    CEF_RegisterEvent("admin:req_players", "OnCefAdminReqPlayers");
    CEF_RegisterEvent("admin:req_player_info", "OnCefAdminReqPlayerInfo", Argument_Integer, Argument_Integer);
    CEF_RegisterEvent("admin:toggle_duty", "OnCefAdminToggleDuty");
    CEF_RegisterEvent("admin:player_action", "OnCefAdminPlayerAction", Argument_String, Argument_Integer, Argument_Integer, Argument_Integer, Argument_String);
    CEF_RegisterEvent("admin:req_player_ids", "OnCefAdminReqPlayerIds", Argument_Integer, Argument_Integer);
    CEF_RegisterEvent("admin:req_player_history", "OnCefAdminReqPlayerHistory", Argument_Integer, Argument_Integer);
    CEF_RegisterEvent("admin:note_action", "OnCefAdminNoteAction", Argument_String, Argument_Integer, Argument_Integer, Argument_String);
    CEF_RegisterEvent("admin:unwarn", "OnCefAdminUnwarn", Argument_Integer, Argument_String);
    CEF_RegisterEvent("admin:req_bans", "OnCefAdminReqBans", Argument_String, Argument_String, Argument_Integer);
    CEF_RegisterEvent("admin:unban", "OnCefAdminUnban", Argument_Integer, Argument_String);
    CEF_RegisterEvent("admin:req_logs", "OnCefAdminReqLogs", Argument_String, Argument_String, Argument_String, Argument_Integer);
    CEF_RegisterEvent("admin:main_action", "OnCefAdminMainAction", Argument_String, Argument_String);
    CEF_RegisterEvent("admin:announce", "OnCefAdminAnnounce", Argument_String, Argument_String);
    CEF_RegisterEvent("admin:req_announcements", "OnCefAdminReqAnnouncements");
    CEF_RegisterEvent("admin:req_reports", "OnCefAdminReqReports", Argument_String, Argument_String, Argument_Integer);
    CEF_RegisterEvent("admin:report_action", "OnCefAdminReportAction", Argument_String, Argument_Integer, Argument_String);

    print("[CEF] Resource '" CEF_RESOURCE_NAME "' dan event bridge terdaftar.");
}

stock CefBridge_OpenLoading(playerid)
{
    if (!gPlayer[playerid][pCefReady] || gPlayer[playerid][pLoadingOpen])
    {
        return 0;
    }

    CEF_ToggleSpawnScreen(playerid, false);
    CEF_ToggleHudComponent(playerid, HUD_COMPONENT_ALL, false);
    CEF_ToggleChatInput(playerid, false);
    CEF_CreateBrowser(playerid, BROWSER_ID_LOADING, CEF_URL_LOADING, false, true, 0.0, 0.0);
    CEF_SetBrowserLayer(playerid, BROWSER_ID_LOADING, 200);
    gPlayer[playerid][pLoadingOpen] = true;

    if (gPlayer[playerid][pLoadingTimer] != -1)
    {
        KillTimer(gPlayer[playerid][pLoadingTimer]);
    }
    gPlayer[playerid][pLoadingTimer] = SetTimerEx("OnCefLoadingFinished", LOADING_SCREEN_DURATION_MS, false, "i", playerid);
    return 1;
}

stock CefBridge_CloseLoading(playerid)
{
    if (gPlayer[playerid][pLoadingTimer] != -1)
    {
        KillTimer(gPlayer[playerid][pLoadingTimer]);
        gPlayer[playerid][pLoadingTimer] = -1;
    }
    if (!gPlayer[playerid][pLoadingOpen])
    {
        return 0;
    }
    CEF_DestroyBrowser(playerid, BROWSER_ID_LOADING);
    gPlayer[playerid][pLoadingOpen] = false;
    return 1;
}

forward OnCefLoadingUiReady(playerid, browserid);
public OnCefLoadingUiReady(playerid, browserid)
{
    if (browserid != BROWSER_ID_LOADING || !gPlayer[playerid][pLoadingOpen])
    {
        return 1;
    }

    new name[MAX_PLAYER_NAME + 1];
    GetPlayerName(playerid, name, sizeof(name));
    CEF_EmitEvent(playerid, BROWSER_ID_LOADING, "loadingscreen:init", CEF_STR(name), CEF_STR(SERVER_ADDRESS_DISPLAY));
    CEF_EmitEvent(playerid, BROWSER_ID_LOADING, "loadingscreen:duration", CEF_INT(LOADING_SCREEN_DURATION_MS));
    return 1;
}

forward OnCefLoadingFinished(playerid);
public OnCefLoadingFinished(playerid)
{
    gPlayer[playerid][pLoadingTimer] = -1;
    if (!IsPlayerConnected(playerid))
    {
        return 1;
    }

    CefBridge_CloseLoading(playerid);
    if (!gPlayer[playerid][pLoggedIn])
    {
        CefBridge_OpenLogin(playerid);
    }
    return 1;
}

stock CefBridge_OpenLogin(playerid)
{
    if (!gPlayer[playerid][pCefReady] || gPlayer[playerid][pLoginOpen])
    {
        return 0;
    }

    CEF_ToggleSpawnScreen(playerid, false);
    CEF_ToggleHudComponent(playerid, HUD_COMPONENT_ALL, false);
    CEF_ToggleChatInput(playerid, false);
    CEF_CreateBrowser(playerid, BROWSER_ID_LOGIN, CEF_URL_LOGIN, true, true, 0.0, 0.0);
    CEF_SetBrowserLayer(playerid, BROWSER_ID_LOGIN, 100);
    gPlayer[playerid][pLoginOpen] = true;
    return 1;
}

stock CefBridge_CloseLogin(playerid)
{
    if (!gPlayer[playerid][pLoginOpen])
    {
        return 0;
    }
    CEF_FocusBrowser(playerid, BROWSER_ID_LOGIN, false);
    CEF_DestroyBrowser(playerid, BROWSER_ID_LOGIN);
    gPlayer[playerid][pLoginOpen] = false;
    return 1;
}

stock CefBridge_OpenCharSelect(playerid)
{
    if (!gPlayer[playerid][pCefReady] || gPlayer[playerid][pCharSelectOpen])
    {
        return 0;
    }

    CEF_ToggleSpawnScreen(playerid, false);
    CEF_ToggleHudComponent(playerid, HUD_COMPONENT_ALL, false);
    CEF_ToggleChatInput(playerid, false);
    CEF_CreateBrowser(playerid, BROWSER_ID_CHARSELECT, CEF_URL_CHARSELECT, true, true, 0.0, 0.0);
    CEF_SetBrowserLayer(playerid, BROWSER_ID_CHARSELECT, 95);
    gPlayer[playerid][pCharSelectOpen] = true;
    return 1;
}

stock CefBridge_CloseCharSelect(playerid)
{
    if (!gPlayer[playerid][pCharSelectOpen])
    {
        return 0;
    }
    CEF_FocusBrowser(playerid, BROWSER_ID_CHARSELECT, false);
    CEF_DestroyBrowser(playerid, BROWSER_ID_CHARSELECT);
    gPlayer[playerid][pCharSelectOpen] = false;
    return 1;
}

stock CefBridge_OpenHud(playerid)
{
    if (!gPlayer[playerid][pCefReady] || gPlayer[playerid][pHudOpen])
    {
        return 0;
    }

    // Sembunyikan komponen HUD bawaan GTA yang digantikan ASYRAFI HUD, pertahankan radar & crosshair
    CEF_ToggleHudComponent(playerid, HUD_COMPONENT_HEALTH, false);
    CEF_ToggleHudComponent(playerid, HUD_COMPONENT_ARMOUR, false);
    CEF_ToggleHudComponent(playerid, HUD_COMPONENT_MONEY, false);
    CEF_ToggleHudComponent(playerid, HUD_COMPONENT_WEAPON, false);
    CEF_ToggleHudComponent(playerid, HUD_COMPONENT_AMMO, false);
    CEF_ToggleHudComponent(playerid, HUD_COMPONENT_RADAR, true);
    CEF_ToggleHudComponent(playerid, HUD_COMPONENT_CROSSHAIR, true);
    CEF_ToggleChatInput(playerid, true);

    CEF_CreateBrowser(playerid, BROWSER_ID_HUD, CEF_URL_HUD, false, false, 0.0, 0.0);
    CEF_SetBrowserLayer(playerid, BROWSER_ID_HUD, 10);
    gPlayer[playerid][pHudOpen] = true;
    gPlayer[playerid][pHudSettingsOpen] = false;
    return 1;
}

stock CefBridge_CloseHud(playerid)
{
    if (!gPlayer[playerid][pHudOpen])
    {
        return 0;
    }
    CEF_FocusBrowser(playerid, BROWSER_ID_HUD, false);
    CEF_DestroyBrowser(playerid, BROWSER_ID_HUD);
    gPlayer[playerid][pHudOpen] = false;
    gPlayer[playerid][pHudSettingsOpen] = false;
    return 1;
}

stock CefBridge_OpenInventory(playerid)
{
    if (!gPlayer[playerid][pCefReady] || !gPlayer[playerid][pLoggedIn])
    {
        return 0;
    }
    if (gPlayer[playerid][pInvOpen])
    {
        return 1;
    }
    CEF_CreateBrowser(playerid, BROWSER_ID_INVENTORY, CEF_URL_INVENTORY, true, true, 0.0, 0.0);
    CEF_SetBrowserLayer(playerid, BROWSER_ID_INVENTORY, 50);
    gPlayer[playerid][pInvOpen] = true;
    return 1;
}

stock CefBridge_CloseInventory(playerid)
{
    if (!gPlayer[playerid][pInvOpen])
    {
        return 0;
    }
    CEF_FocusBrowser(playerid, BROWSER_ID_INVENTORY, false);
    CEF_DestroyBrowser(playerid, BROWSER_ID_INVENTORY);
    gPlayer[playerid][pInvOpen] = false;
    return 1;
}

stock CefBridge_OpenCredits(playerid)
{
    if (!gPlayer[playerid][pCefReady] || gPlayer[playerid][pCreditsOpen])
    {
        return 0;
    }
    CEF_CreateBrowser(playerid, BROWSER_ID_CREDITS, CEF_URL_CREDITS, true, true, 0.0, 0.0);
    CEF_SetBrowserLayer(playerid, BROWSER_ID_CREDITS, 80);
    gPlayer[playerid][pCreditsOpen] = true;
    return 1;
}

stock CefBridge_CloseCredits(playerid)
{
    if (!gPlayer[playerid][pCreditsOpen])
    {
        return 0;
    }
    CEF_FocusBrowser(playerid, BROWSER_ID_CREDITS, false);
    CEF_DestroyBrowser(playerid, BROWSER_ID_CREDITS);
    gPlayer[playerid][pCreditsOpen] = false;
    return 1;
}

public CefBridge_OpenBank(playerid)
{
    if (!gPlayer[playerid][pCefReady] || !gPlayer[playerid][pLoggedIn])
    {
        return 0;
    }
    if (gPlayer[playerid][pBankOpen])
    {
        return 1;
    }
    CEF_CreateBrowser(playerid, BROWSER_ID_BANK, CEF_URL_BANK, true, true, 0.0, 0.0);
    CEF_SetBrowserLayer(playerid, BROWSER_ID_BANK, 60);
    gPlayer[playerid][pBankOpen] = true;
    return 1;
}

public CefBridge_CloseBank(playerid)
{
    if (!gPlayer[playerid][pBankOpen])
    {
        return 0;
    }
    CEF_FocusBrowser(playerid, BROWSER_ID_BANK, false);
    CEF_DestroyBrowser(playerid, BROWSER_ID_BANK);
    gPlayer[playerid][pBankOpen] = false;
    return 1;
}

forward CefBridge_OpenAdmin(playerid);
public CefBridge_OpenAdmin(playerid)
{
    if (!gPlayer[playerid][pCefReady] || !gPlayer[playerid][pLoggedIn])
    {
        return 0;
    }
    if (gPlayer[playerid][pAdminPanelOpen])
    {
        return 1;
    }
    CEF_CreateBrowser(playerid, BROWSER_ID_ADMIN, CEF_URL_ADMIN, true, true, 0.0, 0.0);
    CEF_SetBrowserLayer(playerid, BROWSER_ID_ADMIN, 75);
    gPlayer[playerid][pAdminPanelOpen] = true;
    return 1;
}

forward CefBridge_CloseAdmin(playerid);
public CefBridge_CloseAdmin(playerid)
{
    if (!gPlayer[playerid][pAdminPanelOpen])
    {
        return 0;
    }
    CEF_FocusBrowser(playerid, BROWSER_ID_ADMIN, false);
    CEF_DestroyBrowser(playerid, BROWSER_ID_ADMIN);
    gPlayer[playerid][pAdminPanelOpen] = false;
    return 1;
}

forward OnCefCreditsClose(playerid, browserid);
public OnCefCreditsClose(playerid, browserid)
{
    if (browserid != BROWSER_ID_CREDITS)
    {
        return 1;
    }
    CefBridge_CloseCredits(playerid);
    return 1;
}

CMD:credits(playerid, const params[])
{
    #pragma unused params
    if (!gPlayer[playerid][pCefReady])
    {
        SendClientMessage(playerid, COLOR_ERROR, "CEF belum siap.");
        return 1;
    }
    if (gPlayer[playerid][pCreditsOpen])
    {
        CefBridge_CloseCredits(playerid);
    }
    else
    {
        CefBridge_OpenCredits(playerid);
    }
    return 1;
}

public OnCefInitialize(playerid, bool:success, E_CEF_INIT_REASON:reason, const message[])
{
    gPlayer[playerid][pCefInitialized] = success;
    printf("[CEF] OnCefInitialize playerid=%d success=%d reason=%d msg='%s'", playerid, _:success, _:reason, message);

    if (!success)
    {
        SendClientMessage(playerid, COLOR_ERROR, "[CEF] Plugin CEF klien tidak terdeteksi / gagal handshake. Pastikan menjalankan game lewat Launcher.");
    }
    return 1;
}

public OnCefReady(playerid)
{
    gPlayer[playerid][pCefReady] = true;
    printf("[CEF] OnCefReady playerid=%d — membuka Loading Screen lalu Login.", playerid);

    if (!gPlayer[playerid][pLoggedIn])
    {
        CefBridge_OpenLoading(playerid);
    }
    return 1;
}

public OnCefBrowserCreated(playerid, browserid, bool:success, E_CEF_CREATE_STATUS:code, const reason[])
{
    printf("[CEF] OnCefBrowserCreated playerid=%d browserid=%d success=%d code=%d reason='%s'",
        playerid, browserid, _:success, _:code, reason);
    return 1;
}
