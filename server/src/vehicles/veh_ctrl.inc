#if defined _SRC_VEHICLES_VEH_CTRL_INC
    #endinput
#endif
#define _SRC_VEHICLES_VEH_CTRL_INC

// Sistem UI Kelola Kendaraan (BROWSER_ID_VEHCTRL = 1016)
// Dibuka dari Radial Menu (F1 -> Vehicle saat di dalam kendaraan) atau /vehmenu.
// Invarian: 0 SendClientMessage, 0 %s SQL, 0 mutasi uang langsung.

forward OnCefVehCtrlUiReady(playerid, browserid);
forward OnCefVehCtrlClose(playerid, browserid);
forward OnCefVehCtrlToggleEngine(playerid, browserid);
forward OnCefVehCtrlToggleDoor(playerid, browserid, doorIdx);
forward OnCefVehCtrlToggleWindow(playerid, browserid, winIdx);
forward OnCefVehCtrlSwitchSeat(playerid, browserid, seatIdx);
forward OnCefVehCtrlControl(playerid, browserid, const ctrl[]);

static stock VehCtrl_GetVehicleLayoutType(modelid)
{
    // 0 = bike, 1 = 2seat, 2 = 4seat
    switch (modelid)
    {
        case 448, 461, 462, 463, 468, 471, 481, 509, 510, 521, 522, 523, 581, 586:
            return 0;
        case 401, 402, 410, 411, 412, 415, 419, 422, 424, 429, 434, 436, 439, 451,
             474, 475, 477, 478, 480, 489, 491, 494, 495, 496, 500, 502, 503, 505,
             506, 517, 518, 526, 527, 533, 534, 535, 536, 541, 542, 543, 545, 549,
             554, 555, 558, 559, 562, 565, 567, 575, 576, 587, 589, 600, 602, 603:
            return 1;
    }
    return 2;
}

static stock bool:VehCtrl_IsSeatOccupied(vehicleid, seatIdx)
{
    for (new idx = 0; idx < gConnectedCount; idx++)
    {
        new p = gConnectedPlayers[idx];
        if (IsPlayerConnected(p) && GetPlayerVehicleID(p) == vehicleid && GetPlayerVehicleSeat(p) == seatIdx)
        {
            return true;
        }
    }
    return false;
}

public VehCtrl_OpenUi(playerid)
{
    if (!gPlayer[playerid][pLoggedIn] || !gPlayer[playerid][pCefReady] || gPlayer[playerid][pKnockedDown]) return 0;
    if (!IsPlayerInAnyVehicle(playerid))
    {
        Hud_Notify(playerid, "warning", "Kelola Kendaraan", "Anda harus berada di dalam kendaraan.", 3200);
        return 0;
    }
    Lifestyle_CloseCompetingModals(playerid, BROWSER_ID_VEHCTRL);
    if (gPlayer[playerid][pVehCtrlOpen])
    {
        VehCtrl_SendState(playerid);
        return 1;
    }
    return CefBridge_OpenVehCtrl(playerid);
}

stock VehCtrl_SendState(playerid)
{
    if (!IsPlayerConnected(playerid) || !gPlayer[playerid][pVehCtrlOpen]) return;
    if (!IsPlayerInAnyVehicle(playerid))
    {
        CefBridge_CloseVehCtrl(playerid);
        return;
    }

    new vid = GetPlayerVehicleID(playerid);
    if (vid <= 0 || vid >= MAX_VEHICLES || !IsValidVehicle(vid))
    {
        CefBridge_CloseVehCtrl(playerid);
        return;
    }

    new modelid = GetVehicleModel(vid);
    new layoutType = VehCtrl_GetVehicleLayoutType(modelid);
    new typeStr[8];
    if (layoutType == 0) format(typeStr, sizeof(typeStr), "bike");
    else if (layoutType == 1) format(typeStr, sizeof(typeStr), "2seat");
    else format(typeStr, sizeof(typeStr), "4seat");

    new vehName[49], escName[64], plate[20], escPlate[32];
    Veh_GetModelName(modelid, vehName, sizeof(vehName));
    Lifestyle_EscapeJson(vehName, escName, sizeof(escName));
    if (gVehRuntime[vid][vrPlate][0] != '\0')
    {
        format(plate, sizeof(plate), "%s", gVehRuntime[vid][vrPlate]);
    }
    else
    {
        format(plate, sizeof(plate), "EVO-%04d", vid);
    }
    Lifestyle_EscapeJson(plate, escPlate, sizeof(escPlate));

    new engine, lights, alarm, doors, bonnet, boot, objective;
    GetVehicleParamsEx(vid, engine, lights, alarm, doors, bonnet, boot, objective);

    new dDriver, dPass, dBackL, dBackR;
    GetVehicleParamsCarDoors(vid, dDriver, dPass, dBackL, dBackR);

    new wDriver, wPass, wBackL, wBackR;
    GetVehicleParamsCarWindows(vid, wDriver, wPass, wBackL, wBackR);

    new seat = GetPlayerVehicleSeat(playerid);

    new payload[768];
    format(payload, sizeof(payload),
        "{\"vehicleType\":\"%s\",\"modelName\":\"%s\",\"plate\":\"%s\"," \
        "\"engine\":%s,\"lights\":%s,\"alarm\":%s,\"locked\":%s," \
        "\"seatbelt\":%s,\"helmet\":%s,\"seat\":%d," \
        "\"doors\":[%d,%d,%d,%d,%d,%d],\"windows\":[%d,%d,%d,%d]}",
        typeStr, escName, escPlate,
        (engine == 1) ? "true" : "false",
        (lights == 1) ? "true" : "false",
        (alarm == 1) ? "true" : "false",
        (doors == 1) ? "true" : "false",
        Veh_HasSeatbelt(playerid) ? "true" : "false",
        gLifePlayer[playerid][lpHelmetOn] ? "true" : "false",
        seat,
        (dDriver == 1) ? 1 : 0, (dPass == 1) ? 1 : 0, (dBackL == 1) ? 1 : 0, (dBackR == 1) ? 1 : 0,
        (bonnet == 1) ? 1 : 0, (boot == 1) ? 1 : 0,
        (wDriver == 0) ? 1 : 0, (wPass == 0) ? 1 : 0, (wBackL == 0) ? 1 : 0, (wBackR == 0) ? 1 : 0);

    CEF_EmitEvent(playerid, BROWSER_ID_VEHCTRL, "vehctrl:state", CEF_STR(payload));
}

public OnCefVehCtrlUiReady(playerid, browserid)
{
    if (browserid != BROWSER_ID_VEHCTRL || !gPlayer[playerid][pLoggedIn] || !gPlayer[playerid][pVehCtrlOpen]) return 1;
    VehCtrl_SendState(playerid);
    return 1;
}

public OnCefVehCtrlClose(playerid, browserid)
{
    if (browserid != BROWSER_ID_VEHCTRL) return 1;
    CefBridge_CloseVehCtrl(playerid);
    return 1;
}

public OnCefVehCtrlToggleEngine(playerid, browserid)
{
    if (browserid != BROWSER_ID_VEHCTRL || !gPlayer[playerid][pVehCtrlOpen] || !IsPlayerInAnyVehicle(playerid)) return 1;
    Veh_ToggleEngine(playerid);
    VehCtrl_SendState(playerid);
    return 1;
}

public OnCefVehCtrlToggleDoor(playerid, browserid, doorIdx)
{
    if (browserid != BROWSER_ID_VEHCTRL || !gPlayer[playerid][pVehCtrlOpen] || !IsPlayerInAnyVehicle(playerid)) return 1;
    new vid = GetPlayerVehicleID(playerid);
    if (vid <= 0 || vid >= MAX_VEHICLES || !IsValidVehicle(vid)) return 1;

    if (doorIdx >= 0 && doorIdx <= 3)
    {
        new dDriver, dPass, dBackL, dBackR;
        GetVehicleParamsCarDoors(vid, dDriver, dPass, dBackL, dBackR);
        if (dDriver < 0) dDriver = 0;
        if (dPass < 0) dPass = 0;
        if (dBackL < 0) dBackL = 0;
        if (dBackR < 0) dBackR = 0;

        if (doorIdx == 0) dDriver = (dDriver == 1) ? 0 : 1;
        else if (doorIdx == 1) dPass = (dPass == 1) ? 0 : 1;
        else if (doorIdx == 2) dBackL = (dBackL == 1) ? 0 : 1;
        else if (doorIdx == 3) dBackR = (dBackR == 1) ? 0 : 1;

        SetVehicleParamsCarDoors(vid, dDriver, dPass, dBackL, dBackR);
    }
    else if (doorIdx == 4)
    {
        new engine, lights, alarm, doors, bonnet, boot, objective;
        GetVehicleParamsEx(vid, engine, lights, alarm, doors, bonnet, boot, objective);
        bonnet = (bonnet == 1) ? 0 : 1;
        SetVehicleParamsEx(vid, engine, lights, alarm, doors, bonnet, boot, objective);
    }
    else if (doorIdx == 5)
    {
        Veh_ToggleBoot(playerid);
    }
    VehCtrl_SendState(playerid);
    return 1;
}

public OnCefVehCtrlToggleWindow(playerid, browserid, winIdx)
{
    if (browserid != BROWSER_ID_VEHCTRL || !gPlayer[playerid][pVehCtrlOpen] || !IsPlayerInAnyVehicle(playerid)) return 1;
    if (winIdx < 0 || winIdx > 3) return 1;
    new vid = GetPlayerVehicleID(playerid);
    if (vid <= 0 || vid >= MAX_VEHICLES || !IsValidVehicle(vid)) return 1;

    new wDriver, wPass, wBackL, wBackR;
    GetVehicleParamsCarWindows(vid, wDriver, wPass, wBackL, wBackR);
    // Di SA-MP: 1 = tertutup (closed), 0 = terbuka (open/down)
    if (wDriver < 0) wDriver = 1;
    if (wPass < 0) wPass = 1;
    if (wBackL < 0) wBackL = 1;
    if (wBackR < 0) wBackR = 1;

    if (winIdx == 0) wDriver = (wDriver == 0) ? 1 : 0;
    else if (winIdx == 1) wPass = (wPass == 0) ? 1 : 0;
    else if (winIdx == 2) wBackL = (wBackL == 0) ? 1 : 0;
    else if (winIdx == 3) wBackR = (wBackR == 0) ? 1 : 0;

    SetVehicleParamsCarWindows(vid, wDriver, wPass, wBackL, wBackR);
    VehCtrl_SendState(playerid);
    return 1;
}

public OnCefVehCtrlSwitchSeat(playerid, browserid, seatIdx)
{
    if (browserid != BROWSER_ID_VEHCTRL || !gPlayer[playerid][pVehCtrlOpen] || !IsPlayerInAnyVehicle(playerid)) return 1;
    if (seatIdx < 0 || seatIdx > 3) return 1;
    new vid = GetPlayerVehicleID(playerid);
    if (vid <= 0 || vid >= MAX_VEHICLES || !IsValidVehicle(vid)) return 1;

    new layoutType = VehCtrl_GetVehicleLayoutType(GetVehicleModel(vid));
    new maxSeats = (layoutType == 2) ? 4 : 2;
    if (seatIdx >= maxSeats) return 1;
    if (GetPlayerVehicleSeat(playerid) == seatIdx) return 1;
    if (VehCtrl_IsSeatOccupied(vid, seatIdx))
    {
        Hud_Notify(playerid, "warning", "Kursi Terisi", "Kursi tujuan sedang digunakan penumpang lain.", 2800);
        return 1;
    }

    PutPlayerInVehicle(playerid, vid, seatIdx);
    VehCtrl_SendState(playerid);
    return 1;
}

public OnCefVehCtrlControl(playerid, browserid, const ctrl[])
{
    if (browserid != BROWSER_ID_VEHCTRL || !gPlayer[playerid][pVehCtrlOpen] || !IsPlayerInAnyVehicle(playerid)) return 1;
    new vid = GetPlayerVehicleID(playerid);
    if (vid <= 0 || vid >= MAX_VEHICLES || !IsValidVehicle(vid)) return 1;

    if (!strcmp(ctrl, "lights", true))
    {
        Veh_ToggleLights(playerid);
    }
    else if (!strcmp(ctrl, "seatbelt", true))
    {
        pc_cmd_seatbelt(playerid, "");
    }
    else if (!strcmp(ctrl, "helmet", true))
    {
        Wardrobe_ToggleHelmet(playerid);
    }
    else if (!strcmp(ctrl, "lock", true))
    {
        Veh_ToggleLockHotkey(playerid);
    }
    else if (!strcmp(ctrl, "alarm", true))
    {
        new engine, lights, alarm, doors, bonnet, boot, objective;
        GetVehicleParamsEx(vid, engine, lights, alarm, doors, bonnet, boot, objective);
        alarm = (alarm == 1) ? 0 : 1;
        SetVehicleParamsEx(vid, engine, lights, alarm, doors, bonnet, boot, objective);
    }
    VehCtrl_SendState(playerid);
    return 1;
}

CMD:vehmenu(playerid, const params[])
{
    #pragma unused params
    VehCtrl_OpenUi(playerid);
    return 1;
}
alias:vehmenu("kendaraan", "vmenu")
