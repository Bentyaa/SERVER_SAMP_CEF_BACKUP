#if defined _SRC_CEF_BRIDGE_INC
    #endinput
#endif
#define _SRC_CEF_BRIDGE_INC

forward bool:Robbery_Active(playerid, kind);
forward OnCefMinigameUiReady(playerid, browserid);
forward OnCefMinigameClose(playerid, browserid);
forward OnCefMinigameResult(playerid, browserid, mode, ctxId, success, Float:value);
forward OnCefRadioUiReady(playerid, browserid);
forward OnCefRadioClose(playerid, browserid);
forward OnCefRadioAction(playerid, browserid, const action[], value);
forward Shop_Close(playerid);
forward Storage_CloseForPlayer(playerid);
forward Inv_UseSlot(playerid, slot, bool:fromHotbar);
forward Inv_ToggleTasHotkey(playerid);
forward Veh_OpenGlovebox(playerid);
forward bool:Veh_ToggleEngine(playerid);
forward Veh_ToggleLockHotkey(playerid);
forward bool:Phone_ToggleHotkey(playerid);
forward bool:Wardrobe_ToggleHotkey(playerid);
forward bool:Radial_ToggleHotkey(playerid, openMode);
forward RpChat_OnCefBrowserCreated(playerid, browserid);

stock CefBridge_Init()
{
    // Referensi: server/include/cef.inc & Wiki Resources-and-http-cef.md
    CEF_AddResource(CEF_RESOURCE_NAME);

    // Loading Screen EVOSTATE
    CEF_RegisterEvent("loadingscreen:ui_ready", "OnCefLoadingUiReady");
    CEF_RegisterEvent("loadingscreen:finished", "OnCefLoadingClientFinished");

    // Auth / Login
    CEF_RegisterEvent("auth:ui_ready", "OnCefAuthUiReady");
    CEF_RegisterEvent("auth:ticket", "OnCefEvoTicket", Argument_String);

    // Character Select / Creation (Fase M1)
    CEF_RegisterEvent("char:ui_ready", "OnCefCharUiReady");
    CEF_RegisterEvent("char:select", "OnCefCharSelect", Argument_Integer, Argument_Integer);
    CEF_RegisterEvent("char:create", "OnCefCharCreate", Argument_String, Argument_Integer, Argument_String, Argument_String, Argument_Integer);
    CEF_RegisterEvent("char:logout", "OnCefCharLogout");

    // Custom HUD (ASYRAFI HUD + GTA VI Style + GF-UI Overlays)
    CEF_RegisterEvent("hud:pageReady", "OnCefHudPageReady");
    CEF_RegisterEvent("hud:minimap", "OnCefHudMinimap", Argument_Bool);
    CEF_RegisterEvent("hud:setStyle", "OnCefHudSetStyle", Argument_String);
    CEF_RegisterEvent("hud:saveSettings", "OnCefHudSaveSettings", Argument_String);
    CEF_RegisterEvent("hud:resetSettings", "OnCefHudResetSettings");
    CEF_RegisterEvent("hud:closeSettings", "OnCefHudCloseSettings");

    // Inventory & Storage (Irisan 2 / BROWSER_ID_INVENTORY = 1003)
    CEF_RegisterEvent("inv:ui_ready", "OnCefInvUiReady");
    CEF_RegisterEvent("inv:use", "OnCefInvUse", Argument_Integer);
    CEF_RegisterEvent("inv:move", "OnCefInvMove", Argument_Integer, Argument_Integer, Argument_Integer);
    CEF_RegisterEvent("inv:drop", "OnCefInvDrop", Argument_Integer, Argument_Integer, Argument_Integer);
    CEF_RegisterEvent("inv:right_move", "OnCefInvRightMove", Argument_Integer, Argument_Integer, Argument_Integer, Argument_Integer, Argument_Integer);
    CEF_RegisterEvent("inv:pickup", "OnCefInvPickup", Argument_Integer, Argument_Integer, Argument_Integer);
    CEF_RegisterEvent("inv:req_nearby_players", "OnCefInvReqNearbyPlayers");
    CEF_RegisterEvent("inv:give", "OnCefInvGive", Argument_Integer, Argument_Integer, Argument_Integer, Argument_Integer);
    CEF_RegisterEvent("inv:storage_deposit", "OnCefInvStorageDeposit", Argument_Integer, Argument_Integer, Argument_Integer);
    CEF_RegisterEvent("inv:storage_withdraw", "OnCefInvStorageWithdraw", Argument_Integer, Argument_Integer, Argument_Integer);
    CEF_RegisterEvent("inv:rent", "OnCefLockerRent", Argument_Integer, Argument_Integer);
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

    // Warung & Toko CEF (Irisan 2 / BROWSER_ID_SHOP = 1007)
    CEF_RegisterEvent("shop:ui_ready", "OnCefShopUiReady");
    CEF_RegisterEvent("shop:buy", "OnCefShopBuy", Argument_Integer, Argument_String, Argument_String, Argument_Integer);
    CEF_RegisterEvent("shop:close", "OnCefShopClose");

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
    CEF_RegisterEvent("admin:req_report_msgs", "OnCefAdminReqReportMsgs", Argument_Integer);
    CEF_RegisterEvent("admin:report_send_msg", "OnCefAdminReportSendMsg", Argument_Integer, Argument_String);

    // Panel Tiket Player (/report, /ask, /tiket — BROWSER_ID_TICKET = 1009)
    CEF_RegisterEvent("ticket:ready", "OnCefTicketReady");
    CEF_RegisterEvent("ticket:create", "OnCefTicketCreate", Argument_String, Argument_String, Argument_String);
    CEF_RegisterEvent("ticket:send_msg", "OnCefTicketSendMsg", Argument_String);
    CEF_RegisterEvent("ticket:close", "OnCefTicketClose");

    // Sistem Kendaraan Terpadu (Showroom, Garasi, /myv, Rental, Asuransi — BROWSER_ID_VEHICLE = 1010)
    CEF_RegisterEvent("veh:ui_ready", "OnCefVehUiReady");
    CEF_RegisterEvent("veh:close", "OnCefVehClose");
    CEF_RegisterEvent("veh:buy", "OnCefVehBuy", Argument_Integer, Argument_Integer, Argument_Integer, Argument_String);
    CEF_RegisterEvent("veh:sell", "OnCefVehSell", Argument_Integer);
    CEF_RegisterEvent("veh:garage_store", "OnCefVehGarageStore", Argument_Integer);
    CEF_RegisterEvent("veh:garage_take", "OnCefVehGarageTake", Argument_Integer);
    CEF_RegisterEvent("veh:myv_action", "OnCefVehMyvAction", Argument_String, Argument_Integer);
    CEF_RegisterEvent("veh:rental_rent", "OnCefVehRentalRent", Argument_Integer, Argument_String);
    CEF_RegisterEvent("veh:rental_return", "OnCefVehRentalReturn");
    CEF_RegisterEvent("veh:insurance_claim", "OnCefVehInsuranceClaim", Argument_Integer, Argument_String);
    CEF_RegisterEvent("veh:sell_offer_resp", "OnCefVehSellOfferResp", Argument_Integer, Argument_String);

    // Sistem Pekerjaan (Disnaker) & Pasar Kota (BROWSER_ID_JOB = 1011)
    CEF_RegisterEvent("job:ui_ready", "OnCefJobUiReady");
    CEF_RegisterEvent("job:close", "OnCefJobClose");
    CEF_RegisterEvent("job:select", "OnCefJobSelect", Argument_Integer);
    CEF_RegisterEvent("job:buy_ktp", "OnCefJobBuyKtp", Argument_String);
    CEF_RegisterEvent("job:gps", "OnCefJobGps", Argument_Integer);
    CEF_RegisterEvent("job:pasar_sell", "OnCefJobPasarSell", Argument_Integer, Argument_Integer, Argument_String);

    // Sistem Faksi (/faksi — BROWSER_ID_FACTION = 1012)
    CEF_RegisterEvent("faction:ui_ready", "OnCefFactionUiReady");
    CEF_RegisterEvent("faction:close", "OnCefFactionClose");
    CEF_RegisterEvent("faction:toggle_duty", "OnCefFactionToggleDuty");
    CEF_RegisterEvent("faction:vault_action", "OnCefFactionVaultAction", Argument_String, Argument_Integer);
    CEF_RegisterEvent("faction:member_action", "OnCefFactionMemberAction", Argument_String, Argument_Integer);
    CEF_RegisterEvent("faction:gps", "OnCefFactionGps", Argument_Integer);
    CEF_RegisterEvent("faction:submit_report", "OnCefFactionSubmitReport", Argument_String, Argument_String);
    CEF_RegisterEvent("faction:action", "OnCefFactionAction", Argument_String, Argument_Integer, Argument_Integer, Argument_String);
    CEF_RegisterEvent("faction:req_logs", "OnCefFactionReqLogs");

    // Fase M7 + UI Upgrade: Smartphone CEF (BROWSER_ID_PHONE = 1013 — 3 Model Switchable)
    CEF_RegisterEvent("phone:ui_ready", "OnCefPhoneUiReady");
    CEF_RegisterEvent("phone:close", "OnCefPhoneClose");
    CEF_RegisterEvent("phone:switch_ui", "OnCefPhoneSwitchUi", Argument_Integer);
    CEF_RegisterEvent("phone:add_contact", "OnCefPhoneAddContact", Argument_String, Argument_String);
    CEF_RegisterEvent("phone:req_messages", "OnCefPhoneReqMessages", Argument_String);
    CEF_RegisterEvent("phone:send_sms", "OnCefPhoneSendSms", Argument_String, Argument_String);
    CEF_RegisterEvent("phone:req_posts", "OnCefPhoneReqPosts", Argument_String);
    CEF_RegisterEvent("phone:create_post", "OnCefPhoneCreatePost", Argument_String, Argument_String);
    CEF_RegisterEvent("phone:service_call", "OnCefPhoneServiceCall", Argument_String, Argument_String);
    CEF_RegisterEvent("phone:dial", "OnCefPhoneDial", Argument_String);
    CEF_RegisterEvent("phone:call_action", "OnCefPhoneCallAction", Argument_String);
    CEF_RegisterEvent("phone:gps", "OnCefPhoneGps", Argument_Integer);
    CEF_RegisterEvent("phone:bank_req_history", "OnCefPhoneBankReqHistory");
    CEF_RegisterEvent("phone:bank_transfer", "OnCefPhoneBankTransfer", Argument_String, Argument_Integer, Argument_String);
    CEF_RegisterEvent("phone:garage_req", "OnCefPhoneGarageReq");
    CEF_RegisterEvent("phone:veh_gps", "OnCefPhoneVehGps", Argument_Integer);
    CEF_RegisterEvent("phone:gopay_topup", "OnCefPhoneGopayTopUp", Argument_Integer);
    CEF_RegisterEvent("phone:ride_req", "OnCefPhoneRideReq");
    CEF_RegisterEvent("phone:ride_order", "OnCefPhoneRideOrder", Argument_String, Argument_String, Argument_Integer, Argument_String);
    CEF_RegisterEvent("phone:ride_driver_act", "OnCefPhoneRideDriverAct", Argument_String, Argument_Integer);
    CEF_RegisterEvent("phone:contact_block", "OnCefPhoneContactBlock", Argument_String, Argument_Integer);
    CEF_RegisterEvent("phone:airdrop_toggle", "OnCefPhoneAirdropToggle", Argument_Integer);
    CEF_RegisterEvent("phone:airdrop_send", "OnCefPhoneAirdropSend", Argument_String);
    CEF_RegisterEvent("phone:airdrop_resp", "OnCefPhoneAirdropResp", Argument_Integer);

    // Fase M7: Wardrobe, 0.3.DL Skin & Aksesoris/Toys CEF (BROWSER_ID_WARDROBE = 1014)
    CEF_RegisterEvent("wardrobe:ui_ready", "OnCefWardrobeUiReady");
    CEF_RegisterEvent("wardrobe:close", "OnCefWardrobeClose");
    CEF_RegisterEvent("wardrobe:buy_skin", "OnCefWardrobeBuySkin", Argument_Integer, Argument_String);
    CEF_RegisterEvent("studio:action", "OnCefStudio", Argument_Integer, Argument_Integer);
    CEF_RegisterEvent("wardrobe:wear_skin", "OnCefWardrobeWearSkin", Argument_Integer);
    CEF_RegisterEvent("wardrobe:buy_toy", "OnCefWardrobeBuyToy", Argument_Integer, Argument_Integer);
    CEF_RegisterEvent("wardrobe:toggle_toy", "OnCefWardrobeToggleToy", Argument_Integer);
    CEF_RegisterEvent("wardrobe:edit_toy", "OnCefWardrobeEditToy", Argument_Integer);
    CEF_RegisterEvent("wardrobe:remove_toy", "OnCefWardrobeRemoveToy", Argument_Integer);
    CEF_RegisterEvent("wardrobe:toggle_weapons", "OnCefWardrobeToggleWeapons");

    // Fase M7: Radial Menu & Emotes CEF (BROWSER_ID_RADIAL = 1015)
    CEF_RegisterEvent("radial:ui_ready", "OnCefRadialUiReady");
    CEF_RegisterEvent("radial:close", "OnCefRadialClose");
    CEF_RegisterEvent("radial:action", "OnCefRadialAction", Argument_String);
    CEF_RegisterEvent("radial:emote", "OnCefRadialEmote", Argument_Integer);

    // Paket UI FiveM: Vehicle Control (1016), Garage (1017), Documents (1018), Billing (1019)
    CEF_RegisterEvent("vehctrl:ui_ready", "OnCefVehCtrlUiReady");
    CEF_RegisterEvent("vehctrl:close", "OnCefVehCtrlClose");
    CEF_RegisterEvent("vehctrl:toggle_engine", "OnCefVehCtrlToggleEngine");
    CEF_RegisterEvent("vehctrl:toggle_door", "OnCefVehCtrlToggleDoor", Argument_Integer);
    CEF_RegisterEvent("vehctrl:toggle_window", "OnCefVehCtrlToggleWindow", Argument_Integer);
    CEF_RegisterEvent("vehctrl:switch_seat", "OnCefVehCtrlSwitchSeat", Argument_Integer);
    CEF_RegisterEvent("vehctrl:control", "OnCefVehCtrlControl", Argument_String);

    CEF_RegisterEvent("garage:ui_ready", "OnCefGarageUiReady");
    CEF_RegisterEvent("garage:close", "OnCefGarageClose");
    CEF_RegisterEvent("garage:take", "OnCefGarageTake", Argument_Integer);
    CEF_RegisterEvent("garage:store", "OnCefGarageStore", Argument_Integer);
    CEF_RegisterEvent("garage:claim", "OnCefGarageClaim", Argument_Integer, Argument_String);
    CEF_RegisterEvent("garage:impound_release", "OnCefGarageImpoundRelease", Argument_Integer, Argument_String);

    CEF_RegisterEvent("docs:ui_ready", "OnCefDocsUiReady");
    CEF_RegisterEvent("docs:close", "OnCefDocsClose");
    CEF_RegisterEvent("docs:issue", "OnCefDocsIssue", Argument_String, Argument_String, Argument_String, Argument_String);
    CEF_RegisterEvent("docs:delete", "OnCefDocsDelete", Argument_Integer);
    CEF_RegisterEvent("docs:give_copy", "OnCefDocsGiveCopy", Argument_Integer);
    CEF_RegisterEvent("docs:delete_copy", "OnCefDocsDeleteCopy", Argument_Integer);

    CEF_RegisterEvent("billing:ui_ready", "OnCefBillingUiReady");
    CEF_RegisterEvent("billing:close", "OnCefBillingClose");
    CEF_RegisterEvent("billing:pay", "OnCefBillingPay", Argument_Integer);
    CEF_RegisterEvent("billing:cancel", "OnCefBillingCancel", Argument_Integer);

    // Cash Give di Tas, Loket Payday Terpisah (1020), dan FiveM Chatlog Overlay (1021)
    CEF_RegisterEvent("inv:give_cash", "OnCefInvGiveCash", Argument_Integer, Argument_Integer, Argument_Integer);
    CEF_RegisterEvent("payday:ui_ready", "OnCefPaydayUiReady");
    CEF_RegisterEvent("payday:claim", "OnCefPaydayClaim");
    CEF_RegisterEvent("payday:close", "OnCefPaydayClose");
    CEF_RegisterEvent("chat:ui_ready", "OnCefChatUiReady");
    CEF_RegisterEvent("chat:submit", "OnCefChatSubmit", Argument_String);
    CEF_RegisterEvent("chat:blur", "OnCefChatBlur");

    // Otot Mata / ox_target (BROWSER_ID_OXTARGET = 1022 — protokol standar spesifikasi SA-MP CEF)
    CEF_RegisterEvent("target:select", "OnTargetSelect", Argument_Integer);
    CEF_RegisterEvent("target:close", "OnTargetClose");
    CEF_RegisterEvent("target:giveCash", "OnTargetGiveCash", Argument_Integer, Argument_Integer);
    CEF_RegisterEvent("oxtarget:raycastHit", "OnOxTargetRaycastHit", Argument_String);

    // World2D RP Bubble (/me, /do, /oocl — BROWSER_ID_RPBUBBLE_BASE = 5000+)
    CEF_RegisterEvent("rpbubble:ready", "OnCefRpBubbleReady");
    CEF_RegisterEvent("rpbubble:shown", "OnCefRpBubbleShown");
    CEF_RegisterEvent("rpbubble:resync", "OnCefRpBubbleResync");

    // Pause Menu Tuff (BROWSER_ID_PAUSE = 1023 — ESC custom, Peta Kota, Settings, /quit)
    CEF_RegisterEvent("pause:esc_pressed", "OnCefPauseEscPressed");
    CEF_RegisterEvent("pause:saveKeys", "OnEvoSaveKeys", Argument_String);
    CEF_RegisterEvent("pause:voice", "OnCefPauseVoice", Argument_Integer);
    CEF_RegisterEvent("pause:ui_ready", "OnCefPauseUiReady");
    #if defined EVO_LOCAL_TEST
        print("[EVO] Registered pause:saveKeys, pause:voice, pause:ui_ready. Device IPC handled in client.dll.");
    #endif
    CEF_RegisterEvent("pause:resume", "OnCefPauseResume");
    CEF_RegisterEvent("pause:open_hud_settings", "OnCefPauseOpenHudSettings");
    CEF_RegisterEvent("pause:native_settings", "OnCefPauseNativeSettings");
    CEF_RegisterEvent("pause:set_waypoint", "OnCefPauseSetWaypoint", Argument_Float, Argument_Float);
    CEF_RegisterEvent("pause:clear_waypoint", "OnCefPauseClearWaypoint");
    CEF_RegisterEvent("pause:quit", "OnCefPauseQuit");
    CEF_RegisterEvent("map:setStyle", "OnCefMapSetStyle", Argument_String);

    // Sistem Properti Terpadu (BROWSER_ID_PROPERTY = 1024 — Rumah, Rusun, Gudang, Garasi Pribadi)
    CEF_RegisterEvent("prop:ui_ready", "OnCefPropUiReady");
    CEF_RegisterEvent("prop:close", "OnCefPropClose");
    CEF_RegisterEvent("prop:action", "OnCefPropAction", Argument_String, Argument_String, Argument_Integer, Argument_String);
    CEF_RegisterEvent("prop:key_add", "OnCefPropKeyAdd", Argument_Integer, Argument_String);
    CEF_RegisterEvent("prop:key_remove", "OnCefPropKeyRemove", Argument_Integer, Argument_Integer);
    CEF_RegisterEvent("prop:set_interior", "OnCefPropSetInterior", Argument_Integer, Argument_Integer, Argument_String);
    CEF_RegisterEvent("prop:set_name", "OnCefPropSetName", Argument_String, Argument_Integer, Argument_String);

    // Sistem Modshop & Aksesoris Kendaraan (BROWSER_ID_MODSHOP = 1025)
    CEF_RegisterEvent("modshop:ui_ready", "OnCefModshopUiReady");
    CEF_RegisterEvent("modshop:close", "OnCefModshopClose");
    CEF_RegisterEvent("modshop:preview", "OnCefModshopPreview", Argument_String, Argument_Integer, Argument_Integer);
    CEF_RegisterEvent("modshop:buy", "OnCefModshopBuy", Argument_String, Argument_Integer, Argument_Integer, Argument_String);
    CEF_RegisterEvent("modshop:camera", "OnCefModshopCamera", Argument_String);
    CEF_RegisterEvent("modshop:obj_action", "OnCefModshopObjAction", Argument_String, Argument_Integer, Argument_String);

    // Sistem Crafting Meja Kerja (BROWSER_ID_CRAFTING = 1026)
    CEF_RegisterEvent("craft:ui_ready", "OnCefCraftUiReady");
    CEF_RegisterEvent("craft:close", "OnCefCraftClose");
    CEF_RegisterEvent("craft:start", "OnCefCraftStart", Argument_Integer);

    // Fondasi Minigame CEF (BROWSER_ID_MINIGAME = 1028 — Fase 3A/3B/3C)
    CEF_RegisterEvent("robbery:ready", "OnRobberyReady");
    CEF_RegisterEvent("robbery:close", "OnRobberyClose", Argument_Integer);
    CEF_RegisterEvent("robbery:input", "OnRobberyInput", Argument_Integer, Argument_Integer, Argument_Integer);
    CEF_RegisterEvent("minigame:ui_ready", "OnCefMinigameUiReady");
    CEF_RegisterEvent("minigame:close", "OnCefMinigameClose");
    CEF_RegisterEvent("minigame:result", "OnCefMinigameResult", Argument_Integer, Argument_Integer, Argument_Integer, Argument_Float);

    // Radio HT & Voice CEF (BROWSER_ID_RADIO = 1029 — Fase 5)
    CEF_RegisterEvent("radio:ui_ready", "OnCefRadioUiReady");
    CEF_RegisterEvent("radio:close", "OnCefRadioClose");
    CEF_RegisterEvent("radio:action", "OnCefRadioAction", Argument_String, Argument_Integer);

    print("[CEF] Resource '" CEF_RESOURCE_NAME "' dan event bridge terdaftar.");
}

static gLastChatF6KeyTick[MAX_PLAYERS];
static bool:gPrevAnyModalOpen[MAX_PLAYERS];

stock bool:CefBridge_IsAnyModalOpen(playerid, bool:ignoreInventory = false)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS) return false;
    return (gPlayer[playerid][pAdminPanelOpen]
        || gPlayer[playerid][pTicketOpen]
        || gPlayer[playerid][pVehicleUiOpen]
        || gPlayer[playerid][pJobUiOpen]
        || gPlayer[playerid][pFactionUiOpen]
        || gPlayer[playerid][pPhoneOpen]
        || gPlayer[playerid][pWardrobeOpen]
        || gPlayer[playerid][pRadialOpen]
        || gPlayer[playerid][pVehCtrlOpen]
        || gPlayer[playerid][pGarageUiOpen]
        || gPlayer[playerid][pDocsOpen]
        || gPlayer[playerid][pBillingOpen]
        || gPlayer[playerid][pPaydayUiOpen]
        || gPlayer[playerid][pOxTargetFocused]
        || gPlayer[playerid][pChatUiFocused]
        || gPlayer[playerid][pPauseMenuOpen]
        || gPlayer[playerid][pPropertyOpen]
        || gPlayer[playerid][pModshopOpen]
        || gPlayer[playerid][pCraftingOpen]
        || gPlayer[playerid][pMinigameOpen]
        || gPlayer[playerid][pRadioOpen]
        || gPlayer[playerid][pBankOpen]
        || gPlayer[playerid][pShopOpen]
        || (!ignoreInventory && gPlayer[playerid][pInvOpen])
        || gPlayer[playerid][pCreditsOpen]
        || gPlayer[playerid][pHudSettingsOpen]);
}

forward OnCefChatReenableNative(playerid);
public OnCefChatReenableNative(playerid)
{
    if (!IsPlayerConnected(playerid) || !gPlayer[playerid][pLoggedIn] || !gPlayer[playerid][pHudOpen]) return 1;
    if (!gPlayer[playerid][pChatUiFocused])
    {
        CefBridge_SyncEscapeCapture(playerid);
    }
    return 1;
}

public OnCefChatInputState(playerid, bool:open)
{
    if (!IsPlayerConnected(playerid) || !gPlayer[playerid][pLoggedIn] || !gPlayer[playerid][pHudOpen]) return 1;
    if (open)
    {
        // Tutup kotak chat bawaan SA-MP seketika
        CEF_ToggleChatInput(playerid, false);
        CEF_ClearChat(playerid);
        // Hanya buka FiveM Chatlog jika BUKAN dipicu oleh F6
        if (gEvoKeys[playerid][EK_CHAT] == 84 && (GetTickCount() - gLastChatF6KeyTick[playerid]) > 300)
        {
            if (!gPlayer[playerid][pChatUiOpen]) CefBridge_OpenChatOverlay(playerid);
            if (gPlayer[playerid][pChatUiOpen] && !gPlayer[playerid][pChatUiFocused])
            {
                CefBridge_FocusChat(playerid, true);
            }
        }
        else
        {
            // F6 ditekan -> biarkan tetap tertutup lalu aktifkan lagi listener T
            SetTimerEx("OnCefChatReenableNative", 100, false, "i", playerid);
        }
    }
    return 1;
}

forward CefBridge_SyncEscapeCapture(playerid);
public CefBridge_SyncEscapeCapture(playerid)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS || !IsPlayerConnected(playerid) || !gPlayer[playerid][pCefReady])
    {
        return 0;
    }
    new bool:anyModalOpen = CefBridge_IsAnyModalOpen(playerid);

    if (gPrevAnyModalOpen[playerid] && !anyModalOpen)
    {
        gPlayer[playerid][pLastModalCloseTick] = GetTickCount();
    }
    gPrevAnyModalOpen[playerid] = anyModalOpen;

    new bool:hotbarActive = (gPlayer[playerid][pLoggedIn]
        && gPlayer[playerid][pHudOpen]
        && !anyModalOpen
        && !gPlayer[playerid][pLoadingOpen]
        && !gPlayer[playerid][pLoginOpen]
        && !gPlayer[playerid][pCharSelectOpen]);

    if (anyModalOpen)
    {
        CEF_ToggleChatInput(playerid, false);
        CEF_SetEscapeMenuMode(playerid, CEF_ESCAPE_MENU_CUSTOM);
        CEF_EnableKey(playerid, 0x1B, true);
        for (new k = 0x31; k <= 0x35; k++) CEF_EnableKey(playerid, k, false);
        CEF_EnableKey(playerid, 0xA2, false);
        CEF_EnableKey(playerid, 0x11, false);
        CEF_EnableKey(playerid, 0x4D, false); // M (jangan ganggu ketik di form modal)
        CEF_EnableKey(playerid, 0x4C, false); // L
        CEF_EnableKey(playerid, 0x4B, false); // K
        CEF_EnableKey(playerid, 0x45, false); // E (Garasi/Baju/Bus/Garasi Faksi/Cuci Batu — jangan ganggu ketik di form modal/chat)
        CEF_EnableKey(playerid, 0x58, false); // X (Turunkan warga gendong — jangan ganggu ketik di form modal/chat)
        CEF_EnableKey(playerid, 0x09, false); // TAB (Hotbar — nonaktif saat modal/chat terbuka)
        CEF_EnableKey(playerid, 0x54, false); // T (jangan ganggu ketik di form modal)
        if (gPlayer[playerid][pHudOpen]) CEF_EmitEvent(playerid, BROWSER_ID_HUD, "hud:hotbarHide");
        CEF_EnableKey(playerid, 0x75, false); // F6
        // Izinkan F1/F2/F3 untuk toggle-tutup panel masing-masing
        CEF_EnableKey(playerid, 0x70, gPlayer[playerid][pRadialOpen]);
        CEF_EnableKey(playerid, 0x71, gPlayer[playerid][pInvOpen]);
        CEF_EnableKey(playerid, 0x72, gPlayer[playerid][pRadialOpen]);
        CEF_SetKeyCapture(playerid, true);
    }
    else if (hotbarActive)
    {
        // Matikan chat input bawaan SA-MP agar kotak chat lama tidak pernah muncul saat tekan T / F6
        CEF_ToggleChatInput(playerid, false);
        // Mode ESC: Custom Pause Menu secara default; pindah sementara ke GTA native saat user memilih Native GTA Settings
        CEF_SetEscapeMenuMode(playerid, gPlayer[playerid][pNativePauseArmed] ? CEF_ESCAPE_MENU_GTA : CEF_ESCAPE_MENU_CUSTOM);
        CEF_EnableKey(playerid, 0x1B, false);
        for (new k = 0x31; k <= 0x35; k++) CEF_EnableKey(playerid, k, true); // 1..5 hotbar
        // CTRL Kiri (VK_LCONTROL 0xA2 / VK_CONTROL 0x11 scancode 0x1D) untuk nyala/mati mesin kendaraan
        CEF_EnableKey(playerid, 0xA2, true);
        CEF_EnableKey(playerid, 0x11, true);
        // Pintasan UI & Kendaraan: F1=Radial, F2=Tas/Glovebox, F3=Emote, T=Chatlog, TAB=Hotbar, E=Interaksi Cepat, X=Turunkan Gendong, M=HP, K=Wardrobe/Toys, L=Kunci Kendaraan
        CEF_EnableKey(playerid, 0x70, true); // F1
        CEF_EnableKey(playerid, 0x71, true); // F2
        CEF_EnableKey(playerid, 0x72, true); // F3
        CEF_EnableKey(playerid, 0x54, true); // T (khusus Chatlog)
        CEF_EnableKey(playerid, 0x09, true); // TAB (Tampilkan/sembunyikan Hotbar 1-5)
        CEF_EnableKey(playerid, 0x45, true); // E (Garasi Umum, Toko Baju, Terminal Bus, Garasi Dinas Faksi, Cuci Batu)
        CEF_EnableKey(playerid, 0x58, true); // X (Turunkan warga yang digendong)
        CEF_EnableKey(playerid, 0x4D, true); // M
        CEF_EnableKey(playerid, 0x4B, true); // K
        CEF_EnableKey(playerid, 0x4C, true); // L
        CEF_SetKeyCapture(playerid, true);
    }
    else
    {
        CEF_SetEscapeMenuMode(playerid, CEF_ESCAPE_MENU_GTA);
        CEF_EnableKey(playerid, 0x1B, false);
        for (new k = 0x31; k <= 0x35; k++) CEF_EnableKey(playerid, k, false);
        CEF_EnableKey(playerid, 0xA2, false);
        CEF_EnableKey(playerid, 0x11, false);
        CEF_EnableKey(playerid, 0x70, false);
        CEF_EnableKey(playerid, 0x71, false);
        CEF_EnableKey(playerid, 0x72, false);
        CEF_EnableKey(playerid, 0x09, false);
        CEF_EnableKey(playerid, 0x45, false);
        CEF_EnableKey(playerid, 0x58, false);
        CEF_EnableKey(playerid, 0x4D, false);
        CEF_EnableKey(playerid, 0x4B, false);
        CEF_EnableKey(playerid, 0x4C, false);
        CEF_SetKeyCapture(playerid, false);
    }
    Evo_Capture(playerid, hotbarActive);
    return 1;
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
    CEF_CreateBrowser(playerid, BROWSER_ID_LOADING, CEF_URL_LOADING, true, true, 0.0, 0.0);
    CEF_SetBrowserLayer(playerid, BROWSER_ID_LOADING, 200);
    CEF_SetBrowserAudioMode(playerid, BROWSER_ID_LOADING, AUDIO_MODE_UI);
    gPlayer[playerid][pLoadingOpen] = true;

    if (gPlayer[playerid][pLoadingTimer] != -1)
    {
        KillTimer(gPlayer[playerid][pLoadingTimer]);
    }
    gPlayer[playerid][pLoadingReady] = false;
    gPlayer[playerid][pLoadingTimer] = SetTimerEx("OnCefLoadingFinished", LOADING_SCREEN_FALLBACK_MS, false, "i", playerid);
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
    CEF_EmitEvent(playerid, BROWSER_ID_LOADING, "loadingscreen:stop");
    CEF_FocusBrowser(playerid, BROWSER_ID_LOADING, false);
    CEF_DestroyBrowser(playerid, BROWSER_ID_LOADING);
    gPlayer[playerid][pLoadingOpen] = false;
    return 1;
}

stock Loading_Minimum(playerid)
{
    #if LOADING_LOCAL_BYPASS
        new ip[46];
        GetPlayerIp(playerid, ip, sizeof(ip));
        if (!strcmp(ip, "127.0.0.1")) return 0;
    #else
        #pragma unused playerid
    #endif
    return LOADING_SCREEN_DURATION_MS;
}

stock bool:Loading_CanEnter(playerid)
{
    return gPlayer[playerid][pLoadingReady] && gPlayer[playerid][pCefReady] && Db_IsConnected()
        && GetTickCount() - gPlayer[playerid][pLoadingStart] >= Loading_Minimum(playerid);
}

forward OnCefLoadingUiReady(playerid, browserid);
public OnCefLoadingUiReady(playerid, browserid)
{
    if (browserid != BROWSER_ID_LOADING || !gPlayer[playerid][pLoadingOpen])
    {
        return 1;
    }

    if (!gPlayer[playerid][pLoadingReady])
    {
        gPlayer[playerid][pLoadingStart] = GetTickCount();
        gPlayer[playerid][pLoadingReady] = true;
    }
    new nickname[MAX_PLAYER_NAME + 1];
    GetPlayerName(playerid, nickname, sizeof(nickname));
    CEF_EmitEvent(playerid, browserid, "loadingscreen:init",
        CEF_INT(Loading_Minimum(playerid)), CEF_INT(Db_IsConnected() && gPlayer[playerid][pCefReady]),
        CEF_INT(Loading_CanEnter(playerid)), CEF_STR(nickname), CEF_INT(gConnectedCount),
        CEF_INT(GetMaxPlayers()), CEF_INT(GetPlayerPing(playerid)));
    return 1;
}

forward OnCefLoadingClientFinished(playerid, browserid);
public OnCefLoadingClientFinished(playerid, browserid)
{
    if (browserid != BROWSER_ID_LOADING || !IsPlayerConnected(playerid) || !gPlayer[playerid][pLoadingOpen])
    {
        return 1;
    }
    if (!Loading_CanEnter(playerid))
    {
        return OnCefLoadingUiReady(playerid, browserid);
    }
    CefBridge_CloseLoading(playerid);
    if (!gPlayer[playerid][pLoggedIn])
    {
        CefBridge_OpenLogin(playerid);
    }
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

    if (gPlayer[playerid][pLoadingOpen]) Kick(playerid);
    return 1;
}

stock CefBridge_OpenLogin(playerid)
{
    if (!gPlayer[playerid][pCefReady] || gPlayer[playerid][pLoginOpen] || gPlayer[playerid][pLoadingOpen])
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

    // Sembunyikan seluruh HUD bawaan GTA termasuk radar (digantikan CEF Minimap), pertahankan crosshair
    CEF_ToggleHudComponent(playerid, HUD_COMPONENT_HEALTH, false);
    CEF_ToggleHudComponent(playerid, HUD_COMPONENT_ARMOUR, false);
    CEF_ToggleHudComponent(playerid, HUD_COMPONENT_MONEY, false);
    CEF_ToggleHudComponent(playerid, HUD_COMPONENT_WEAPON, false);
    CEF_ToggleHudComponent(playerid, HUD_COMPONENT_AMMO, false);
    CEF_ToggleHudComponent(playerid, HUD_COMPONENT_RADAR, false);
    CEF_ToggleHudComponent(playerid, HUD_COMPONENT_CROSSHAIR, true);
    CEF_ClearChat(playerid);
    CEF_ToggleChatInput(playerid, false);

    CEF_CreateBrowser(playerid, BROWSER_ID_HUD, CEF_URL_HUD, false, false, 0.0, 0.0);
    CEF_SetBrowserLayer(playerid, BROWSER_ID_HUD, 10);
    CEF_SetBrowserAudioMode(playerid, BROWSER_ID_HUD, AUDIO_MODE_UI);
    gPlayer[playerid][pHudOpen] = true;
    gPlayer[playerid][pHudSettingsOpen] = false;
    CefBridge_OpenChatOverlay(playerid);
    CefBridge_OpenOxTarget(playerid);
    CefBridge_SyncEscapeCapture(playerid);
    return 1;
}

stock CefBridge_CloseHud(playerid)
{
    if (!gPlayer[playerid][pHudOpen])
    {
        return 0;
    }
    CefBridge_CloseOxTarget(playerid);
    CefBridge_CloseChatOverlay(playerid);
    CEF_FocusBrowser(playerid, BROWSER_ID_HUD, false);
    CEF_DestroyBrowser(playerid, BROWSER_ID_HUD);
    gPlayer[playerid][pHudOpen] = false;
    gPlayer[playerid][pHudSettingsOpen] = false;
    gPrevAnyModalOpen[playerid] = false;
    CefBridge_SyncEscapeCapture(playerid);
    return 1;
}

public CefBridge_OpenPayday(playerid)
{
    if (!gPlayer[playerid][pCefReady] || !gPlayer[playerid][pLoggedIn]) return 0;
    if (gPlayer[playerid][pPaydayUiOpen]) return 1;
    CEF_CreateBrowser(playerid, BROWSER_ID_PAYDAY, CEF_URL_PAYDAY, true, true, 0.0, 0.0);
    CEF_SetBrowserLayer(playerid, BROWSER_ID_PAYDAY, 62);
    gPlayer[playerid][pPaydayUiOpen] = true;
    CefBridge_SyncEscapeCapture(playerid);
    return 1;
}

public CefBridge_ClosePayday(playerid)
{
    if (!gPlayer[playerid][pPaydayUiOpen]) return 0;
    CEF_FocusBrowser(playerid, BROWSER_ID_PAYDAY, false);
    CEF_DestroyBrowser(playerid, BROWSER_ID_PAYDAY);
    gPlayer[playerid][pPaydayUiOpen] = false;
    CefBridge_SyncEscapeCapture(playerid);
    return 1;
}

stock CefBridge_OpenChatOverlay(playerid)
{
    if (!gPlayer[playerid][pCefReady] || !gPlayer[playerid][pLoggedIn]) return 0;
    if (gPlayer[playerid][pChatUiOpen]) return 1;
    CEF_CreateBrowser(playerid, BROWSER_ID_CHAT, CEF_URL_CHAT, false, true, 0.0, 0.0);
    CEF_SetBrowserLayer(playerid, BROWSER_ID_CHAT, 15);
    gPlayer[playerid][pChatUiOpen] = true;
    gPlayer[playerid][pChatUiFocused] = false;
    return 1;
}

stock CefBridge_CloseChatOverlay(playerid)
{
    if (!gPlayer[playerid][pChatUiOpen]) return 0;
    CEF_FocusBrowser(playerid, BROWSER_ID_CHAT, false);
    CEF_DestroyBrowser(playerid, BROWSER_ID_CHAT);
    gPlayer[playerid][pChatUiOpen] = false;
    gPlayer[playerid][pChatUiFocused] = false;
    return 1;
}

stock CefBridge_FocusChat(playerid, bool:focused)
{
    if (!gPlayer[playerid][pChatUiOpen]) return 0;
    gPlayer[playerid][pChatUiFocused] = focused;
    if (focused)
    {
        // Pastikan browser chat selalu visible & di z-layer paling atas (sekaligus memicu repaint CEF)
        CEF_SetBrowserVisible(playerid, BROWSER_ID_CHAT, true);
    }
    CEF_SetBrowserLayer(playerid, BROWSER_ID_CHAT, focused ? 90 : 15);
    CEF_FocusBrowser(playerid, BROWSER_ID_CHAT, focused);
    CEF_EmitEvent(playerid, BROWSER_ID_CHAT, "chat:focus", CEF_INT(focused ? 1 : 0));
    CefBridge_SyncEscapeCapture(playerid);
    return 1;
}

stock CefBridge_OpenOxTarget(playerid)
{
    if (!gPlayer[playerid][pCefReady] || !gPlayer[playerid][pLoggedIn]) return 0;
    if (gPlayer[playerid][pOxTargetOpen]) return 1;
    CEF_CreateBrowser(playerid, BROWSER_ID_OXTARGET, CEF_URL_OXTARGET, false, false, 0.0, 0.0);
    CEF_SetBrowserLayer(playerid, BROWSER_ID_OXTARGET, 58);
    CEF_SetBrowserVisible(playerid, BROWSER_ID_OXTARGET, false);
    gPlayer[playerid][pOxTargetOpen] = true;
    return 1;
}

stock CefBridge_CloseOxTarget(playerid)
{
    if (!gPlayer[playerid][pOxTargetOpen]) return 0;
    CEF_FocusBrowser(playerid, BROWSER_ID_OXTARGET, false);
    CEF_DestroyBrowser(playerid, BROWSER_ID_OXTARGET);
    gPlayer[playerid][pOxTargetOpen] = false;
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
    CefBridge_SyncEscapeCapture(playerid);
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
    CefBridge_SyncEscapeCapture(playerid);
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
    CefBridge_SyncEscapeCapture(playerid);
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
    CefBridge_SyncEscapeCapture(playerid);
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
    CefBridge_SyncEscapeCapture(playerid);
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
    CefBridge_SyncEscapeCapture(playerid);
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
    CefBridge_SyncEscapeCapture(playerid);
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
    CefBridge_SyncEscapeCapture(playerid);
    return 1;
}

forward CefBridge_OpenTicket(playerid);
public CefBridge_OpenTicket(playerid)
{
    if (!gPlayer[playerid][pCefReady] || !gPlayer[playerid][pLoggedIn])
    {
        return 0;
    }
    if (gPlayer[playerid][pTicketOpen])
    {
        return 1;
    }
    CEF_CreateBrowser(playerid, BROWSER_ID_TICKET, CEF_URL_TICKET, true, true, 0.0, 0.0);
    CEF_SetBrowserLayer(playerid, BROWSER_ID_TICKET, 70);
    gPlayer[playerid][pTicketOpen] = true;
    CefBridge_SyncEscapeCapture(playerid);
    return 1;
}

forward CefBridge_CloseTicket(playerid);
public CefBridge_CloseTicket(playerid)
{
    if (!gPlayer[playerid][pTicketOpen])
    {
        return 0;
    }
    CEF_FocusBrowser(playerid, BROWSER_ID_TICKET, false);
    CEF_DestroyBrowser(playerid, BROWSER_ID_TICKET);
    gPlayer[playerid][pTicketOpen] = false;
    CefBridge_SyncEscapeCapture(playerid);
    return 1;
}

forward CefBridge_OpenVehicle(playerid);
public CefBridge_OpenVehicle(playerid)
{
    if (!gPlayer[playerid][pCefReady] || !gPlayer[playerid][pLoggedIn])
    {
        return 0;
    }
    if (gPlayer[playerid][pVehicleUiOpen])
    {
        return 1;
    }
    CEF_CreateBrowser(playerid, BROWSER_ID_VEHICLE, CEF_URL_VEHICLE, true, true, 0.0, 0.0);
    CEF_SetBrowserLayer(playerid, BROWSER_ID_VEHICLE, 65);
    gPlayer[playerid][pVehicleUiOpen] = true;
    CefBridge_SyncEscapeCapture(playerid);
    return 1;
}

forward CefBridge_CloseVehicle(playerid);
public CefBridge_CloseVehicle(playerid)
{
    if (!gPlayer[playerid][pVehicleUiOpen])
    {
        return 0;
    }
    CEF_FocusBrowser(playerid, BROWSER_ID_VEHICLE, false);
    CEF_DestroyBrowser(playerid, BROWSER_ID_VEHICLE);
    gPlayer[playerid][pVehicleUiOpen] = false;
    CefBridge_SyncEscapeCapture(playerid);
    return 1;
}

forward CefBridge_OpenJob(playerid);
public CefBridge_OpenJob(playerid)
{
    if (!gPlayer[playerid][pCefReady] || !gPlayer[playerid][pLoggedIn])
    {
        return 0;
    }
    if (gPlayer[playerid][pJobUiOpen])
    {
        return 1;
    }
    CEF_CreateBrowser(playerid, BROWSER_ID_JOB, CEF_URL_JOB, true, true, 0.0, 0.0);
    CEF_SetBrowserLayer(playerid, BROWSER_ID_JOB, 64);
    gPlayer[playerid][pJobUiOpen] = true;
    CefBridge_SyncEscapeCapture(playerid);
    return 1;
}

forward CefBridge_CloseJob(playerid);
public CefBridge_CloseJob(playerid)
{
    if (!gPlayer[playerid][pJobUiOpen])
    {
        return 0;
    }
    CEF_FocusBrowser(playerid, BROWSER_ID_JOB, false);
    CEF_DestroyBrowser(playerid, BROWSER_ID_JOB);
    gPlayer[playerid][pJobUiOpen] = false;
    CefBridge_SyncEscapeCapture(playerid);
    return 1;
}

forward CefBridge_OpenFaction(playerid);
public CefBridge_OpenFaction(playerid)
{
    if (!gPlayer[playerid][pCefReady] || !gPlayer[playerid][pLoggedIn])
    {
        return 0;
    }
    if (gPlayer[playerid][pFactionUiOpen])
    {
        return 1;
    }
    CEF_CreateBrowser(playerid, BROWSER_ID_FACTION, CEF_URL_FACTION, true, true, 0.0, 0.0);
    CEF_SetBrowserLayer(playerid, BROWSER_ID_FACTION, 64);
    gPlayer[playerid][pFactionUiOpen] = true;
    CefBridge_SyncEscapeCapture(playerid);
    return 1;
}

forward CefBridge_CloseFaction(playerid);
public CefBridge_CloseFaction(playerid)
{
    if (!gPlayer[playerid][pFactionUiOpen])
    {
        return 0;
    }
    CEF_FocusBrowser(playerid, BROWSER_ID_FACTION, false);
    CEF_DestroyBrowser(playerid, BROWSER_ID_FACTION);
    gPlayer[playerid][pFactionUiOpen] = false;
    CefBridge_SyncEscapeCapture(playerid);
    return 1;
}

stock CefBridge_OpenPhone(playerid)
{
    if (!gPlayer[playerid][pCefReady]) return 0;
    if (gPlayer[playerid][pPhoneOpen]) return 1;
    new url[96];
    switch (gPlayer[playerid][pPhoneUiStyle])
    {
        case 1: format(url, sizeof(url), CEF_URL_PHONE_SKY);
        case 2: format(url, sizeof(url), CEF_URL_PHONE_Y);
        default: format(url, sizeof(url), CEF_URL_PHONE_DEFAULT);
    }
    CEF_CreateBrowser(playerid, BROWSER_ID_PHONE, url, true, true, 0.0, 0.0);
    CEF_SetBrowserLayer(playerid, BROWSER_ID_PHONE, 66);
    gPlayer[playerid][pPhoneOpen] = true;
    CefBridge_SyncEscapeCapture(playerid);
    return 1;
}

forward CefBridge_ClosePhone(playerid);
public CefBridge_ClosePhone(playerid)
{
    if (!gPlayer[playerid][pPhoneOpen]) return 0;
    CEF_FocusBrowser(playerid, BROWSER_ID_PHONE, false);
    CEF_DestroyBrowser(playerid, BROWSER_ID_PHONE);
    gPlayer[playerid][pPhoneOpen] = false;
    CefBridge_SyncEscapeCapture(playerid);
    return 1;
}

stock CefBridge_OpenWardrobe(playerid)
{
    if (!gPlayer[playerid][pCefReady]) return 0;
    if (gPlayer[playerid][pWardrobeOpen]) return 1;
    CEF_CreateBrowser(playerid, BROWSER_ID_WARDROBE, CEF_URL_WARDROBE, true, true, 0.0, 0.0);
    CEF_SetBrowserLayer(playerid, BROWSER_ID_WARDROBE, 65);
    gPlayer[playerid][pWardrobeOpen] = true;
    CefBridge_SyncEscapeCapture(playerid);
    return 1;
}

forward CefBridge_CloseWardrobe(playerid);
public CefBridge_CloseWardrobe(playerid)
{
    if (!gPlayer[playerid][pWardrobeOpen]) return 0;
    CEF_FocusBrowser(playerid, BROWSER_ID_WARDROBE, false);
    Studio_End(playerid);
    CEF_DestroyBrowser(playerid, BROWSER_ID_WARDROBE);
    gPlayer[playerid][pWardrobeOpen] = false;
    CefBridge_SyncEscapeCapture(playerid);
    return 1;
}

stock CefBridge_OpenRadial(playerid)
{
    if (!gPlayer[playerid][pCefReady]) return 0;
    if (gPlayer[playerid][pRadialOpen]) return 1;
    CEF_CreateBrowser(playerid, BROWSER_ID_RADIAL, CEF_URL_RADIAL, true, true, 0.0, 0.0);
    CEF_SetBrowserLayer(playerid, BROWSER_ID_RADIAL, 67);
    gPlayer[playerid][pRadialOpen] = true;
    CefBridge_SyncEscapeCapture(playerid);
    return 1;
}

forward CefBridge_CloseRadial(playerid);
public CefBridge_CloseRadial(playerid)
{
    if (!gPlayer[playerid][pRadialOpen]) return 0;
    CEF_FocusBrowser(playerid, BROWSER_ID_RADIAL, false);
    CEF_DestroyBrowser(playerid, BROWSER_ID_RADIAL);
    gPlayer[playerid][pRadialOpen] = false;
    CefBridge_SyncEscapeCapture(playerid);
    return 1;
}

stock CefBridge_OpenVehCtrl(playerid)
{
    if (!gPlayer[playerid][pCefReady]) return 0;
    if (gPlayer[playerid][pVehCtrlOpen]) return 1;
    CEF_CreateBrowser(playerid, BROWSER_ID_VEHCTRL, CEF_URL_VEHCTRL, true, true, 0.0, 0.0);
    CEF_SetBrowserLayer(playerid, BROWSER_ID_VEHCTRL, 68);
    gPlayer[playerid][pVehCtrlOpen] = true;
    CefBridge_SyncEscapeCapture(playerid);
    return 1;
}

forward CefBridge_CloseVehCtrl(playerid);
public CefBridge_CloseVehCtrl(playerid)
{
    if (!gPlayer[playerid][pVehCtrlOpen]) return 0;
    CEF_FocusBrowser(playerid, BROWSER_ID_VEHCTRL, false);
    CEF_DestroyBrowser(playerid, BROWSER_ID_VEHCTRL);
    gPlayer[playerid][pVehCtrlOpen] = false;
    CefBridge_SyncEscapeCapture(playerid);
    return 1;
}

stock CefBridge_OpenGarage(playerid)
{
    if (!gPlayer[playerid][pCefReady]) return 0;
    if (gPlayer[playerid][pGarageUiOpen]) return 1;
    CEF_CreateBrowser(playerid, BROWSER_ID_GARAGE, CEF_URL_GARAGE, true, true, 0.0, 0.0);
    CEF_SetBrowserLayer(playerid, BROWSER_ID_GARAGE, 66);
    gPlayer[playerid][pGarageUiOpen] = true;
    CefBridge_SyncEscapeCapture(playerid);
    return 1;
}

forward CefBridge_CloseGarage(playerid);
public CefBridge_CloseGarage(playerid)
{
    if (!gPlayer[playerid][pGarageUiOpen]) return 0;
    CEF_FocusBrowser(playerid, BROWSER_ID_GARAGE, false);
    CEF_DestroyBrowser(playerid, BROWSER_ID_GARAGE);
    gPlayer[playerid][pGarageUiOpen] = false;
    CefBridge_SyncEscapeCapture(playerid);
    return 1;
}

stock CefBridge_OpenDocs(playerid)
{
    if (!gPlayer[playerid][pCefReady]) return 0;
    if (gPlayer[playerid][pDocsOpen]) return 1;
    CEF_CreateBrowser(playerid, BROWSER_ID_DOCS, CEF_URL_DOCS, true, true, 0.0, 0.0);
    CEF_SetBrowserLayer(playerid, BROWSER_ID_DOCS, 66);
    gPlayer[playerid][pDocsOpen] = true;
    CefBridge_SyncEscapeCapture(playerid);
    return 1;
}

forward CefBridge_CloseDocs(playerid);
public CefBridge_CloseDocs(playerid)
{
    if (!gPlayer[playerid][pDocsOpen]) return 0;
    CEF_FocusBrowser(playerid, BROWSER_ID_DOCS, false);
    CEF_DestroyBrowser(playerid, BROWSER_ID_DOCS);
    gPlayer[playerid][pDocsOpen] = false;
    CefBridge_SyncEscapeCapture(playerid);
    return 1;
}

stock CefBridge_OpenBilling(playerid)
{
    if (!gPlayer[playerid][pCefReady]) return 0;
    if (gPlayer[playerid][pBillingOpen]) return 1;
    CEF_CreateBrowser(playerid, BROWSER_ID_BILLING, CEF_URL_BILLING, true, true, 0.0, 0.0);
    CEF_SetBrowserLayer(playerid, BROWSER_ID_BILLING, 66);
    gPlayer[playerid][pBillingOpen] = true;
    CefBridge_SyncEscapeCapture(playerid);
    return 1;
}

forward CefBridge_CloseBilling(playerid);
public CefBridge_CloseBilling(playerid)
{
    if (!gPlayer[playerid][pBillingOpen]) return 0;
    CEF_FocusBrowser(playerid, BROWSER_ID_BILLING, false);
    CEF_DestroyBrowser(playerid, BROWSER_ID_BILLING);
    gPlayer[playerid][pBillingOpen] = false;
    CefBridge_SyncEscapeCapture(playerid);
    return 1;
}

stock CefBridge_OpenPause(playerid)
{
    if (!gPlayer[playerid][pCefReady] || !gPlayer[playerid][pLoggedIn]) return 0;
    if (gPlayer[playerid][pPauseMenuOpen]) return 1;
    gPlayer[playerid][pNativePauseArmed] = false;
    CEF_CreateBrowser(playerid, BROWSER_ID_PAUSE, CEF_URL_PAUSE, true, true, 0.0, 0.0);
    CEF_SetBrowserLayer(playerid, BROWSER_ID_PAUSE, 92);
    gPlayer[playerid][pPauseMenuOpen] = true;
    CefBridge_SyncEscapeCapture(playerid);
    return 1;
}

forward CefBridge_ClosePause(playerid);
public CefBridge_ClosePause(playerid)
{
    if (!gPlayer[playerid][pPauseMenuOpen]) return 0;
    CEF_FocusBrowser(playerid, BROWSER_ID_PAUSE, false);
    CEF_DestroyBrowser(playerid, BROWSER_ID_PAUSE);
    gPlayer[playerid][pPauseMenuOpen] = false;
    CefBridge_SyncEscapeCapture(playerid);
    return 1;
}

forward CefBridge_OpenProperty(playerid);
public CefBridge_OpenProperty(playerid)
{
    if (!gPlayer[playerid][pCefReady] || !gPlayer[playerid][pLoggedIn]) return 0;
    if (gPlayer[playerid][pPropertyOpen]) return 1;
    CEF_CreateBrowser(playerid, BROWSER_ID_PROPERTY, CEF_URL_PROPERTY, true, true, 0.0, 0.0);
    CEF_SetBrowserLayer(playerid, BROWSER_ID_PROPERTY, 66);
    gPlayer[playerid][pPropertyOpen] = true;
    CefBridge_SyncEscapeCapture(playerid);
    return 1;
}

forward CefBridge_CloseProperty(playerid);
public CefBridge_CloseProperty(playerid)
{
    if (!gPlayer[playerid][pPropertyOpen]) return 0;
    CEF_FocusBrowser(playerid, BROWSER_ID_PROPERTY, false);
    CEF_DestroyBrowser(playerid, BROWSER_ID_PROPERTY);
    gPlayer[playerid][pPropertyOpen] = false;
    gPlayer[playerid][pLastModalCloseTick] = GetTickCount();
    CefBridge_SyncEscapeCapture(playerid);
    return 1;
}

forward CefBridge_OpenModshop(playerid);
public CefBridge_OpenModshop(playerid)
{
    if (!gPlayer[playerid][pCefReady] || !gPlayer[playerid][pLoggedIn]) return 0;
    if (gPlayer[playerid][pModshopOpen]) return 1;
    CallLocalFunction("OxTarget_ForceClose", "i", playerid);
    CallLocalFunction("Hud_ForceHideHelpText", "i", playerid);
    CEF_CreateBrowser(playerid, BROWSER_ID_MODSHOP, CEF_URL_MODSHOP, true, true, 0.0, 0.0);
    CEF_SetBrowserLayer(playerid, BROWSER_ID_MODSHOP, 66);
    gPlayer[playerid][pModshopOpen] = true;
    CefBridge_SyncEscapeCapture(playerid);
    return 1;
}

forward CefBridge_CloseModshop(playerid);
public CefBridge_CloseModshop(playerid)
{
    if (!gPlayer[playerid][pModshopOpen]) return 0;
    CEF_FocusBrowser(playerid, BROWSER_ID_MODSHOP, false);
    CEF_DestroyBrowser(playerid, BROWSER_ID_MODSHOP);
    gPlayer[playerid][pModshopOpen] = false;
    gPlayer[playerid][pLastModalCloseTick] = GetTickCount();
    CallLocalFunction("Modshop_OnSessionClosed", "i", playerid);
    CefBridge_SyncEscapeCapture(playerid);
    return 1;
}

forward CefBridge_OpenCrafting(playerid);
public CefBridge_OpenCrafting(playerid)
{
    if (!gPlayer[playerid][pCefReady] || !gPlayer[playerid][pLoggedIn]) return 0;
    if (gPlayer[playerid][pCraftingOpen]) return 1;
    CallLocalFunction("OxTarget_ForceClose", "i", playerid);
    CallLocalFunction("Hud_ForceHideHelpText", "i", playerid);
    CEF_CreateBrowser(playerid, BROWSER_ID_CRAFTING, CEF_URL_CRAFTING, true, true, 0.0, 0.0);
    CEF_SetBrowserLayer(playerid, BROWSER_ID_CRAFTING, 66);
    gPlayer[playerid][pCraftingOpen] = true;
    CefBridge_SyncEscapeCapture(playerid);
    return 1;
}

forward CefBridge_CloseCrafting(playerid);
public CefBridge_CloseCrafting(playerid)
{
    if (!gPlayer[playerid][pCraftingOpen]) return 0;
    CEF_FocusBrowser(playerid, BROWSER_ID_CRAFTING, false);
    CEF_DestroyBrowser(playerid, BROWSER_ID_CRAFTING);
    gPlayer[playerid][pCraftingOpen] = false;
    gPlayer[playerid][pLastModalCloseTick] = GetTickCount();
    CefBridge_SyncEscapeCapture(playerid);
    return 1;
}

// ============================================================================
// MINIGAME CEF (BROWSER_ID_MINIGAME = 1028)
// Fondasi reusable untuk Fase 3A (Forklift timing_bar), Fase 3B & 3C.
// Mode dikirim sebagai integer: 0=timing_bar, 1=electric_wire, 2=mixer_bar, 3=fishing_tension.
// ctxId dipakai server-side untuk memvalidasi konteks pemakaian (anti-abuse).
// ============================================================================

forward CefBridge_OpenMinigame(playerid, mode, ctxId);
public CefBridge_OpenMinigame(playerid, mode, ctxId)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS || !IsPlayerConnected(playerid)) return 0;
    if (!gPlayer[playerid][pCefReady] || !gPlayer[playerid][pLoggedIn]) return 0;
    if (Robbery_Active(playerid, 0)) return 0;
    if (gPlayer[playerid][pMinigameOpen]) return 1;
    if (mode < 0 || mode > 3) return 0;

    CallLocalFunction("OxTarget_ForceClose", "i", playerid);
    CallLocalFunction("Hud_ForceHideHelpText", "i", playerid);
    CEF_CreateBrowser(playerid, BROWSER_ID_MINIGAME, CEF_URL_MINIGAME, true, true, 0.0, 0.0);
    CEF_SetBrowserLayer(playerid, BROWSER_ID_MINIGAME, 66);
    gPlayer[playerid][pMinigameOpen] = true;
    CefBridge_SyncEscapeCapture(playerid);

    // Kirim konfigurasi awal ke UI agar bisa langsung menampilkan mode yang diminta.
    new payload[96];
    format(payload, sizeof(payload), "{\"mode\":%d,\"ctxId\":%d}", mode, ctxId);
    CEF_EmitEvent(playerid, BROWSER_ID_MINIGAME, "minigame:init", CEF_STR(payload));
    return 1;
}

forward CefBridge_CloseMinigame(playerid);
public CefBridge_CloseMinigame(playerid)
{
    if (!gPlayer[playerid][pMinigameOpen]) return 0;
    Robbery_Clear(playerid);
    CEF_FocusBrowser(playerid, BROWSER_ID_MINIGAME, false);
    CEF_DestroyBrowser(playerid, BROWSER_ID_MINIGAME);
    gPlayer[playerid][pMinigameOpen] = false;
    gPlayer[playerid][pLastModalCloseTick] = GetTickCount();
    CefBridge_SyncEscapeCapture(playerid);
    return 1;
}

public OnCefMinigameUiReady(playerid, browserid)
{
    if (browserid != BROWSER_ID_MINIGAME || Robbery_Active(playerid, 0)) return 1;
    if (!gPlayer[playerid][pLoggedIn] || !gPlayer[playerid][pMinigameOpen]) return 1;
    // UI sudah siap: server kirim event "minigame:ready" agar UI mulai merender panel.
    CEF_EmitEvent(playerid, BROWSER_ID_MINIGAME, "minigame:ready");
    return 1;
}

public OnCefMinigameClose(playerid, browserid)
{
    if (browserid != BROWSER_ID_MINIGAME || Robbery_Active(playerid, 0)) return 1;
    CefBridge_CloseMinigame(playerid);
    return 1;
}

public OnCefMinigameResult(playerid, browserid, mode, ctxId, success, Float:value)
{
    #pragma unused mode, ctxId, success, value
    if (browserid != BROWSER_ID_MINIGAME || Robbery_Active(playerid, 0)) return 1;
    if (!gPlayer[playerid][pLoggedIn] || !gPlayer[playerid][pMinigameOpen]) return 1;

    CefBridge_CloseMinigame(playerid);
    return 1;
}

// ============================================================================
// RADIO HT & VOICE CEF (BROWSER_ID_RADIO = 1029 — Fase 5)
// ============================================================================

forward CefBridge_OpenRadio(playerid);
public CefBridge_OpenRadio(playerid)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS || !IsPlayerConnected(playerid)) return 0;
    if (!gPlayer[playerid][pCefReady] || !gPlayer[playerid][pLoggedIn]) return 0;
    if (gPlayer[playerid][pRadioOpen]) return 1;

    CallLocalFunction("OxTarget_ForceClose", "i", playerid);
    CallLocalFunction("Hud_ForceHideHelpText", "i", playerid);
    CEF_CreateBrowser(playerid, BROWSER_ID_RADIO, CEF_URL_RADIO, true, true, 0.0, 0.0);
    CEF_SetBrowserLayer(playerid, BROWSER_ID_RADIO, 67);
    gPlayer[playerid][pRadioOpen] = true;
    CefBridge_SyncEscapeCapture(playerid);
    return 1;
}

forward CefBridge_CloseRadio(playerid);
public CefBridge_CloseRadio(playerid)
{
    if (!gPlayer[playerid][pRadioOpen]) return 0;
    CEF_FocusBrowser(playerid, BROWSER_ID_RADIO, false);
    CEF_DestroyBrowser(playerid, BROWSER_ID_RADIO);
    gPlayer[playerid][pRadioOpen] = false;
    gPlayer[playerid][pLastModalCloseTick] = GetTickCount();
    CefBridge_SyncEscapeCapture(playerid);
    return 1;
}

public OnCefRadioUiReady(playerid, browserid)
{
    if (browserid != BROWSER_ID_RADIO) return 1;
    if (!gPlayer[playerid][pLoggedIn] || !gPlayer[playerid][pRadioOpen]) return 1;
    CallLocalFunction("Voice_SendRadioUiState", "i", playerid);
    return 1;
}

public OnCefRadioClose(playerid, browserid)
{
    if (browserid != BROWSER_ID_RADIO) return 1;
    CefBridge_CloseRadio(playerid);
    return 1;
}

public OnCefRadioAction(playerid, browserid, const action[], value)
{
    if (browserid != BROWSER_ID_RADIO) return 1;
    if (!gPlayer[playerid][pLoggedIn] || !gPlayer[playerid][pRadioOpen]) return 1;
    CallLocalFunction("Voice_OnRadioUiAction", "isi", playerid, action, value);
    return 1;
}

public OnCefPressKey(playerid, key, scancode, modifiers, bool:down, bool:repeat)
{
    if (!IsPlayerConnected(playerid)) return 1;
    modifiers &= ~0x101; // CEF flags NumLock & CapsLock are toggles, not modifiers.
    if (key == 17 && scancode != 0 && scancode != 0x1D) return 1;
    if (key != 27) {
        key = Evo_MapKey(playerid, key);
        if (key < 0) return 1;
        if (key == 18 && gEvoKeys[playerid][EK_TARGET] != 18 && !repeat) {
            CallLocalFunction("Evo_TargetKey", "ii", playerid, down);
            return 1;
        }
        if ((key == 82 || key == 74 || key == 27) && down && !repeat) {
            if (!gPlayer[playerid][pLoggedIn] || !gPlayer[playerid][pSpawned] || gPlayer[playerid][pKnockedDown]
                || CefBridge_IsAnyModalOpen(playerid) || CEF_IsChatInputOpen(playerid) || modifiers) return 1;
            if (key == 27) PC_EmulateCommand(playerid, "/pause");
            else if (key == 82) PC_EmulateCommand(playerid, "/radio");
            else PC_EmulateCommand(playerid, "/seatbelt");
            return 1;
        }
    }
    if (key == 0x1B && down && !repeat && IsPlayerConnected(playerid))
    {
        if (gPlayer[playerid][pPauseMenuOpen])
        {
            CefBridge_ClosePause(playerid);
            return 1;
        }
        if (gPlayer[playerid][pPropertyOpen])
        {
            CefBridge_CloseProperty(playerid);
            return 1;
        }
        if (gPlayer[playerid][pModshopOpen])
        {
            CefBridge_CloseModshop(playerid);
            return 1;
        }
        if (gPlayer[playerid][pCraftingOpen])
        {
            CefBridge_CloseCrafting(playerid);
            return 1;
        }
        if (gPlayer[playerid][pMinigameOpen])
        {
            CefBridge_CloseMinigame(playerid);
            return 1;
        }
        if (gPlayer[playerid][pRadioOpen])
        {
            CefBridge_CloseRadio(playerid);
            return 1;
        }
        if (gPlayer[playerid][pAdminPanelOpen])
        {
            CefBridge_CloseAdmin(playerid);
            return 1;
        }
        if (gPlayer[playerid][pTicketOpen])
        {
            CefBridge_CloseTicket(playerid);
            return 1;
        }
        if (gPlayer[playerid][pVehicleUiOpen])
        {
            CefBridge_CloseVehicle(playerid);
            return 1;
        }
        if (gPlayer[playerid][pJobUiOpen])
        {
            CefBridge_CloseJob(playerid);
            return 1;
        }
        if (gPlayer[playerid][pFactionUiOpen])
        {
            CefBridge_CloseFaction(playerid);
            return 1;
        }
        if (gPlayer[playerid][pPhoneOpen])
        {
            CefBridge_ClosePhone(playerid);
            return 1;
        }
        if (gPlayer[playerid][pWardrobeOpen])
        {
            CefBridge_CloseWardrobe(playerid);
            return 1;
        }
        if (gPlayer[playerid][pRadialOpen])
        {
            CefBridge_CloseRadial(playerid);
            return 1;
        }
        if (gPlayer[playerid][pVehCtrlOpen])
        {
            CefBridge_CloseVehCtrl(playerid);
            return 1;
        }
        if (gPlayer[playerid][pGarageUiOpen])
        {
            CefBridge_CloseGarage(playerid);
            return 1;
        }
        if (gPlayer[playerid][pDocsOpen])
        {
            CefBridge_CloseDocs(playerid);
            return 1;
        }
        if (gPlayer[playerid][pBillingOpen])
        {
            CefBridge_CloseBilling(playerid);
            return 1;
        }
        if (gPlayer[playerid][pPaydayUiOpen])
        {
            CefBridge_ClosePayday(playerid);
            return 1;
        }
        if (gPlayer[playerid][pOxTargetFocused])
        {
            CallLocalFunction("OxTarget_ForceClose", "i", playerid);
            return 1;
        }
        if (gPlayer[playerid][pChatUiFocused])
        {
            CefBridge_FocusChat(playerid, false);
            return 1;
        }
        if (gPlayer[playerid][pBankOpen])
        {
            Bank_Close(playerid);
            return 1;
        }
        if (gPlayer[playerid][pShopOpen])
        {
            Shop_Close(playerid);
            return 1;
        }
        if (gPlayer[playerid][pInvOpen])
        {
            Storage_CloseForPlayer(playerid);
            CefBridge_CloseInventory(playerid);
            return 1;
        }
        if (gPlayer[playerid][pCreditsOpen])
        {
            CefBridge_CloseCredits(playerid);
            return 1;
        }
        if (gPlayer[playerid][pHudSettingsOpen])
        {
            gPlayer[playerid][pHudSettingsOpen] = false;
            CEF_FocusBrowser(playerid, BROWSER_ID_HUD, false);
            CEF_EmitEvent(playerid, BROWSER_ID_HUD, "hud:toggleSettings", CEF_BOOL(false));
            CefBridge_SyncEscapeCapture(playerid);
            return 1;
        }
    }
    else if (key == 0x70 && down && !repeat && modifiers == 0 && IsPlayerConnected(playerid))
    {
        // F1 -> Toggle Radial Menu
        if (!gPlayer[playerid][pLoggedIn] || !gPlayer[playerid][pSpawned] || gPlayer[playerid][pCharId] <= 0 || CEF_IsChatInputOpen(playerid)) return 1;
        if (gPlayer[playerid][pLoadingOpen] || gPlayer[playerid][pLoginOpen] || gPlayer[playerid][pCharSelectOpen] || gPlayer[playerid][pPauseMenuOpen]) return 1;
        Radial_ToggleHotkey(playerid, 0);
        return 1;
    }
    else if (key == 0x71 && down && !repeat && modifiers == 0 && IsPlayerConnected(playerid))
    {
        // F2 uses the same ownership check as /glovebox. The focused UI decides whether it can close.
        if (!gPlayer[playerid][pLoggedIn] || !gPlayer[playerid][pSpawned] || gPlayer[playerid][pCharId] <= 0 || CEF_IsChatInputOpen(playerid)) return 1;
        if (gPlayer[playerid][pLoadingOpen] || gPlayer[playerid][pLoginOpen] || gPlayer[playerid][pCharSelectOpen] || gPlayer[playerid][pPauseMenuOpen]) return 1;
        if (!gPlayer[playerid][pCefReady] || gPlayer[playerid][pKnockedDown] || GetPlayerDialogID(playerid) != INVALID_DIALOG_ID
            || CefBridge_IsAnyModalOpen(playerid, true)) return 1;
        if (gPlayer[playerid][pInvOpen])
            CEF_EmitEvent(playerid, BROWSER_ID_INVENTORY, "inv:toggle_request");
        else if (IsPlayerInAnyVehicle(playerid))
            Veh_OpenGlovebox(playerid);
        else
            Inv_ToggleTasHotkey(playerid);
        return 1;
    }
    else if (key == 0x75 && down && !repeat && IsPlayerConnected(playerid))
    {
        // F6 ditekan -> tandai agar OnCefChatInputState menolak & menutupnya (khusus T saja)
        gLastChatF6KeyTick[playerid] = GetTickCount();
        return 1;
    }
    else if (key == 0x54 && down && !repeat && IsPlayerConnected(playerid))
    {
        // HANYA tombol T -> Buka FiveM Chatlog Input & Filter Bar
        printf("[CHAT] T pressed pid=%d logged=%d spawned=%d chatOpen=%d chatFoc=%d mod=%d",
            playerid, _:gPlayer[playerid][pLoggedIn], _:gPlayer[playerid][pSpawned],
            _:gPlayer[playerid][pChatUiOpen], _:gPlayer[playerid][pChatUiFocused], modifiers);
        if (!gPlayer[playerid][pLoggedIn] || !gPlayer[playerid][pSpawned] || gPlayer[playerid][pCharId] <= 0) return 1;
        if (gPlayer[playerid][pLoadingOpen] || gPlayer[playerid][pLoginOpen] || gPlayer[playerid][pCharSelectOpen] || gPlayer[playerid][pPauseMenuOpen]) return 1;
        if (!gPlayer[playerid][pChatUiOpen]) CefBridge_OpenChatOverlay(playerid);
        if (gPlayer[playerid][pChatUiOpen] && !gPlayer[playerid][pChatUiFocused])
        {
            CEF_ToggleChatInput(playerid, false);
            CEF_ClearChat(playerid);
            CefBridge_FocusChat(playerid, true);
        }
        return 1;
    }
    else if (key == 0x72 && down && !repeat && modifiers == 0 && IsPlayerConnected(playerid))
    {
        // F3 -> Toggle Emote & Animasi RP
        if (!gPlayer[playerid][pLoggedIn] || !gPlayer[playerid][pSpawned] || gPlayer[playerid][pCharId] <= 0 || CEF_IsChatInputOpen(playerid)) return 1;
        if (gPlayer[playerid][pLoadingOpen] || gPlayer[playerid][pLoginOpen] || gPlayer[playerid][pCharSelectOpen] || gPlayer[playerid][pPauseMenuOpen]) return 1;
        Radial_ToggleHotkey(playerid, 1);
        return 1;
    }
    else if (key == 0x45 && down && !repeat && modifiers == 0 && IsPlayerConnected(playerid))
    {
        // E -> Akses Garasi Umum, Toko Baju & Aksesoris, Terminal Bus (3 Depot), & Garasi Dinas Faksi
        if (!gPlayer[playerid][pLoggedIn] || !gPlayer[playerid][pSpawned] || gPlayer[playerid][pCharId] <= 0 || CEF_IsChatInputOpen(playerid)) return 1;
        if (gPlayer[playerid][pKnockedDown] || gPlayer[playerid][pLoadingOpen] || gPlayer[playerid][pLoginOpen] || gPlayer[playerid][pCharSelectOpen]
            || CefBridge_IsAnyModalOpen(playerid)) return 1;
        if (CallLocalFunction("OxTarget_IsActivePublic", "i", playerid)) return 1;
        if (CallLocalFunction("Veh_GarageHotkey", "i", playerid)) return 1;
        if (CallLocalFunction("Lifestyle_WardrobeHotkey", "i", playerid)) return 1;
        if (CallLocalFunction("Job_MinerWashHotkey", "i", playerid)) return 1;
        if (CallLocalFunction("Job_BusDepotHotkey", "i", playerid)) return 1;
        CallLocalFunction("Faction_GarageHotkey", "i", playerid);
        return 1;
    }
    else if (key == 0x09 && down && !repeat && modifiers == 0 && IsPlayerConnected(playerid))
    {
        // TAB -> Tampilkan / sembunyikan Hotbar (slot 1-5) di HUD CEF (scoreboard bawaan SA-MP diblokir)
        if (!gPlayer[playerid][pLoggedIn] || !gPlayer[playerid][pSpawned] || gPlayer[playerid][pCharId] <= 0 || CEF_IsChatInputOpen(playerid)) return 1;
        if (gPlayer[playerid][pLoadingOpen] || gPlayer[playerid][pLoginOpen] || gPlayer[playerid][pCharSelectOpen]
            || CefBridge_IsAnyModalOpen(playerid)) return 1;
        CallLocalFunction("Inv_ToggleHotbarOverlay", "i", playerid);
        return 1;
    }
    else if (key == 0x58 && down && !repeat && modifiers == 0 && IsPlayerConnected(playerid))
    {
        // X -> Turunkan warga yang sedang digendong (Carry Person)
        if (!gPlayer[playerid][pLoggedIn] || !gPlayer[playerid][pSpawned] || gPlayer[playerid][pCharId] <= 0 || CEF_IsChatInputOpen(playerid)) return 1;
        if (gPlayer[playerid][pKnockedDown] || gPlayer[playerid][pLoadingOpen] || gPlayer[playerid][pLoginOpen] || gPlayer[playerid][pCharSelectOpen]
            || CefBridge_IsAnyModalOpen(playerid)) return 1;
        CallLocalFunction("OxTarget_DropCarryHotkey", "i", playerid);
        return 1;
    }
    else if (key == 0x4D && down && !repeat && modifiers == 0 && IsPlayerConnected(playerid))
    {
        // M -> Buka Smartphone (/hp)
        if (!gPlayer[playerid][pLoggedIn] || !gPlayer[playerid][pSpawned] || gPlayer[playerid][pCharId] <= 0 || CEF_IsChatInputOpen(playerid)) return 1;
        if (gPlayer[playerid][pLoadingOpen] || gPlayer[playerid][pLoginOpen] || gPlayer[playerid][pCharSelectOpen] || gPlayer[playerid][pPauseMenuOpen]
            || gPlayer[playerid][pPropertyOpen]
            || gPlayer[playerid][pModshopOpen] || gPlayer[playerid][pCraftingOpen] || gPlayer[playerid][pMinigameOpen] || gPlayer[playerid][pRadioOpen]
            || gPlayer[playerid][pAdminPanelOpen] || gPlayer[playerid][pTicketOpen] || gPlayer[playerid][pVehicleUiOpen]
            || gPlayer[playerid][pJobUiOpen] || gPlayer[playerid][pFactionUiOpen] || gPlayer[playerid][pWardrobeOpen]
            || gPlayer[playerid][pRadialOpen] || gPlayer[playerid][pBankOpen] || gPlayer[playerid][pShopOpen]
            || gPlayer[playerid][pInvOpen] || gPlayer[playerid][pCreditsOpen] || gPlayer[playerid][pHudSettingsOpen]) return 1;
        Phone_ToggleHotkey(playerid);
        return 1;
    }
    else if (key == 0x4C && down && !repeat && modifiers == 0 && IsPlayerConnected(playerid))
    {
        // L -> Kunci / Buka Kunci Kendaraan (/sl)
        if (!gPlayer[playerid][pLoggedIn] || !gPlayer[playerid][pSpawned] || gPlayer[playerid][pCharId] <= 0 || CEF_IsChatInputOpen(playerid)) return 1;
        if (gPlayer[playerid][pLoadingOpen] || gPlayer[playerid][pLoginOpen] || gPlayer[playerid][pCharSelectOpen]
            || CefBridge_IsAnyModalOpen(playerid)) return 1;
        Veh_ToggleLockHotkey(playerid);
        return 1;
    }
    else if (key == 0x4B && down && !repeat && modifiers == 0 && IsPlayerConnected(playerid))
    {
        // K -> Buka Wardrobe & Toys (/baju)
        if (!gPlayer[playerid][pLoggedIn] || !gPlayer[playerid][pSpawned] || gPlayer[playerid][pCharId] <= 0 || CEF_IsChatInputOpen(playerid)) return 1;
        if (gPlayer[playerid][pLoadingOpen] || gPlayer[playerid][pLoginOpen] || gPlayer[playerid][pCharSelectOpen] || gPlayer[playerid][pPauseMenuOpen]
            || gPlayer[playerid][pPropertyOpen]
            || gPlayer[playerid][pModshopOpen] || gPlayer[playerid][pCraftingOpen] || gPlayer[playerid][pMinigameOpen] || gPlayer[playerid][pRadioOpen]
            || gPlayer[playerid][pAdminPanelOpen] || gPlayer[playerid][pTicketOpen] || gPlayer[playerid][pVehicleUiOpen]
            || gPlayer[playerid][pJobUiOpen] || gPlayer[playerid][pFactionUiOpen] || gPlayer[playerid][pPhoneOpen]
            || gPlayer[playerid][pRadialOpen] || gPlayer[playerid][pBankOpen] || gPlayer[playerid][pShopOpen]
            || gPlayer[playerid][pInvOpen] || gPlayer[playerid][pCreditsOpen] || gPlayer[playerid][pHudSettingsOpen]) return 1;
        Wardrobe_ToggleHotkey(playerid);
        return 1;
    }
    else if (key >= 0x31 && key <= 0x35 && down && !repeat && modifiers == 0 && IsPlayerConnected(playerid))
    {
        if (!gPlayer[playerid][pLoggedIn] || !gPlayer[playerid][pSpawned] || gPlayer[playerid][pCharId] <= 0)
        {
            return 1;
        }
        if (CEF_IsChatInputOpen(playerid))
        {
            return 1;
        }
        if (gPlayer[playerid][pLoadingOpen] || gPlayer[playerid][pLoginOpen] || gPlayer[playerid][pCharSelectOpen]
            || CefBridge_IsAnyModalOpen(playerid))
        {
            return 1;
        }
        Inv_UseSlot(playerid, key - 0x31, true);
        return 1;
    }
    else if ((key == 0xA2 || (key == 0x11 && (scancode == 0 || scancode == 0x1D))) && down && !repeat && IsPlayerConnected(playerid))
    {
        if (!gPlayer[playerid][pLoggedIn] || !gPlayer[playerid][pSpawned] || gPlayer[playerid][pCharId] <= 0)
        {
            return 1;
        }
        if (CEF_IsChatInputOpen(playerid))
        {
            return 1;
        }
        if (gPlayer[playerid][pLoadingOpen] || gPlayer[playerid][pLoginOpen] || gPlayer[playerid][pCharSelectOpen]
            || CefBridge_IsAnyModalOpen(playerid))
        {
            return 1;
        }
        if (GetPlayerState(playerid) == PLAYER_STATE_DRIVER)
        {
            Veh_ToggleEngine(playerid);
        }
        return 1;
    }
    return 1;
}

stock CefBridge_OpenShop(playerid)
{
    if (!gPlayer[playerid][pCefReady] || !gPlayer[playerid][pLoggedIn])
    {
        return 0;
    }
    if (gPlayer[playerid][pShopOpen])
    {
        return 1;
    }
    CallLocalFunction("OxTarget_ForceClose", "i", playerid);
    CallLocalFunction("Hud_ForceHideHelpText", "i", playerid);
    CEF_CreateBrowser(playerid, BROWSER_ID_SHOP, CEF_URL_SHOP, true, true, 0.0, 0.0);
    CEF_SetBrowserLayer(playerid, BROWSER_ID_SHOP, 60);
    gPlayer[playerid][pShopOpen] = true;
    CefBridge_SyncEscapeCapture(playerid);
    return 1;
}

stock CefBridge_CloseShop(playerid)
{
    if (!gPlayer[playerid][pShopOpen])
    {
        return 0;
    }
    CEF_FocusBrowser(playerid, BROWSER_ID_SHOP, false);
    CEF_DestroyBrowser(playerid, BROWSER_ID_SHOP);
    gPlayer[playerid][pShopOpen] = false;
    CallLocalFunction("OxTarget_ForceClose", "i", playerid);
    CallLocalFunction("Hud_ForceHideHelpText", "i", playerid);
    CefBridge_SyncEscapeCapture(playerid);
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

    if (!gPlayer[playerid][pLoggedIn] && !gPlayer[playerid][pLoginOpen] && !gPlayer[playerid][pAccountAuthed])
    {
        CefBridge_OpenLoading(playerid);
    }
    return 1;
}

public OnCefBrowserCreated(playerid, browserid, bool:success, E_CEF_CREATE_STATUS:code, const reason[])
{
    printf("[CEF] OnCefBrowserCreated playerid=%d browserid=%d success=%d code=%d reason='%s'",
        playerid, browserid, _:success, _:code, reason);
    if (success && browserid >= BROWSER_ID_RPBUBBLE_BASE && browserid < BROWSER_ID_RPBUBBLE_BASE + 32)
    {
        RpChat_OnCefBrowserCreated(playerid, browserid);
    }
    return 1;
}
