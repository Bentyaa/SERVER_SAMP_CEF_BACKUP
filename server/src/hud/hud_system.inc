#if defined _SRC_HUD_SYSTEM_INC
    #endinput
#endif
#define _SRC_HUD_SYSTEM_INC

// Integrasi HUD untuk ASYRAFI HUD (kredit UI: ASYRAFI STUDIOS)
// Hanya mengirim event ke CEF jika ada perubahan nilai (hemat FPS & bandwidth).

forward Veh_GetFuelPct(vehicleid);
forward bool:Veh_HasSeatbelt(playerid);
forward bool:Veh_IsEngineOn(vehicleid);
forward bool:Veh_AreLightsOn(vehicleid);
forward bool:Veh_IsLocked(vehicleid);

stock Hud_SyncPlayer(playerid, bool:force = false)
{
    if (!gPlayer[playerid][pLoggedIn] || !gPlayer[playerid][pHudOpen])
    {
        return 0;
    }

    new Float:fHp, Float:fAp;
    GetPlayerHealth(playerid, fHp);
    GetPlayerArmour(playerid, fAp);
    new hp = floatround(fHp, floatround_round);
    new ap = floatround(fAp, floatround_round);

    new hunger = gPlayer[playerid][pHunger];
    new thirst = gPlayer[playerid][pThirst];
    new stress = gPlayer[playerid][pStress];

    if (force
        || hp != gPlayer[playerid][pLastHudHp]
        || ap != gPlayer[playerid][pLastHudAp]
        || hunger != gPlayer[playerid][pLastHudHunger]
        || thirst != gPlayer[playerid][pLastHudThirst]
        || stress != gPlayer[playerid][pLastHudStress])
    {
        gPlayer[playerid][pLastHudHp] = hp;
        gPlayer[playerid][pLastHudAp] = ap;
        gPlayer[playerid][pLastHudHunger] = hunger;
        gPlayer[playerid][pLastHudThirst] = thirst;
        gPlayer[playerid][pLastHudStress] = stress;
        // hud:update(health, armor, hunger, thirst, stamina, oxygen, stress)
        CEF_EmitEvent(playerid, BROWSER_ID_HUD, "hud:update",
            CEF_INT(hp), CEF_INT(ap), CEF_INT(hunger), CEF_INT(thirst), CEF_INT(100), CEF_INT(100), CEF_INT(stress));
    }

    if (force || gPlayer[playerid][pCash] != gPlayer[playerid][pLastHudCash] || gPlayer[playerid][pBank] != gPlayer[playerid][pLastHudBank])
    {
        gPlayer[playerid][pLastHudCash] = gPlayer[playerid][pCash];
        gPlayer[playerid][pLastHudBank] = gPlayer[playerid][pBank];
        new idStr[12];
        format(idStr, sizeof(idStr), "%d", playerid);
        // hud:updateInfo(name, id, cash, bank, discord)
        CEF_EmitEvent(playerid, BROWSER_ID_HUD, "hud:updateInfo",
            CEF_STR(SERVER_DISPLAY_NAME),
            CEF_STR(idStr),
            CEF_INT(gPlayer[playerid][pCash]),
            CEF_INT(gPlayer[playerid][pBank]),
            CEF_STR(SERVER_DISCORD_TEXT));
    }

    new bool:inVeh = IsPlayerInAnyVehicle(playerid);
    new speedKmh = 0;
    new fuelPct = 100;
    new enginePct = 100;
    new bool:seatbelt = false;
    new bool:engineOn = false;
    new bool:lightsOn = false;
    new bool:locked = false;
    if (inVeh)
    {
        new vehId = GetPlayerVehicleID(playerid);
        new Float:vx, Float:vy, Float:vz, Float:vehHp;
        GetVehicleVelocity(vehId, vx, vy, vz);
        speedKmh = floatround(floatsqroot((vx * vx) + (vy * vy) + (vz * vz)) * 180.0, floatround_round);
        GetVehicleHealth(vehId, vehHp);
        enginePct = floatround((vehHp / 1000.0) * 100.0, floatround_round);
        if (enginePct < 0) enginePct = 0;
        if (enginePct > 100) enginePct = 100;
        fuelPct = Veh_GetFuelPct(vehId);
        seatbelt = Veh_HasSeatbelt(playerid);
        engineOn = Veh_IsEngineOn(vehId);
        lightsOn = Veh_AreLightsOn(vehId);
        locked = Veh_IsLocked(vehId);
    }

    if (force
        || inVeh != gPlayer[playerid][pLastHudInVeh]
        || (inVeh && (speedKmh != gPlayer[playerid][pLastHudSpeed]
            || fuelPct != gPlayer[playerid][pLastHudFuel]
            || enginePct != gPlayer[playerid][pLastHudEngine]
            || seatbelt != gPlayer[playerid][pLastHudSeatbelt]
            || engineOn != gPlayer[playerid][pLastHudEngineOn]
            || lightsOn != gPlayer[playerid][pLastHudLightsOn]
            || locked != gPlayer[playerid][pLastHudLocked])))
    {
        gPlayer[playerid][pLastHudInVeh] = inVeh;
        gPlayer[playerid][pLastHudSpeed] = speedKmh;
        gPlayer[playerid][pLastHudFuel] = fuelPct;
        gPlayer[playerid][pLastHudEngine] = enginePct;
        gPlayer[playerid][pLastHudSeatbelt] = seatbelt;
        gPlayer[playerid][pLastHudEngineOn] = engineOn;
        gPlayer[playerid][pLastHudLightsOn] = lightsOn;
        gPlayer[playerid][pLastHudLocked] = locked;
        // hud:updateVehicle(show, speed, fuel, engine, seatbelt, engineOn, lightsOn, locked)
        CEF_EmitEvent(playerid, BROWSER_ID_HUD, "hud:updateVehicle",
            CEF_BOOL(inVeh), CEF_INT(speedKmh), CEF_INT(fuelPct), CEF_INT(enginePct),
            CEF_BOOL(seatbelt), CEF_BOOL(engineOn), CEF_BOOL(lightsOn), CEF_BOOL(locked));
    }

    return 1;
}

forward Hud_SendBanner(playerid, const tone[], const title[], const message[], durationMs, bool:withSound);
forward Hud_Notify(playerid, const tone[], const title[], const message[], durationMs);
forward Hud_NotifyAll(const tone[], const title[], const message[], durationMs);
forward CefBridge_SyncEscapeCapture(playerid);

public Hud_SendToast(playerid, const tone[], const title[], const message[], durationMs)
{
    if (!IsPlayerConnected(playerid))
    {
        return 0;
    }
    if (gPlayer[playerid][pHudOpen])
    {
        CEF_EmitEvent(playerid, BROWSER_ID_HUD, "hud:toast",
            CEF_STR(tone), CEF_STR(title), CEF_STR(message), CEF_INT(durationMs));
        return 1;
    }
    new fallback[192];
    format(fallback, sizeof(fallback), "[%s] %s", title, message);
    SendClientMessage(playerid, !strcmp(tone, "error", true) ? COLOR_ERROR : COLOR_INFO, fallback);
    return 0;
}

public Hud_Notify(playerid, const tone[], const title[], const message[], durationMs)
{
    return Hud_SendToast(playerid, tone, title, message, durationMs);
}

public Hud_NotifyAll(const tone[], const title[], const message[], durationMs)
{
    for (new idx = 0; idx < gConnectedCount; idx++)
    {
        new p = gConnectedPlayers[idx];
        if (IsPlayerConnected(p) && gPlayer[p][pLoggedIn])
        {
            Hud_SendToast(p, tone, title, message, durationMs);
        }
    }
    return 1;
}

// Banner Atas-Tengah: withSound=true untuk Pengumuman Server (+suara chime), withSound=false untuk Admin DM (hening)
public Hud_SendBanner(playerid, const tone[], const title[], const message[], durationMs, bool:withSound)
{
    if (!IsPlayerConnected(playerid))
    {
        return 0;
    }
    if (withSound)
    {
        PlayerPlaySound(playerid, 1138, 0.0, 0.0, 0.0);
    }
    if (gPlayer[playerid][pHudOpen])
    {
        CEF_EmitEvent(playerid, BROWSER_ID_HUD, "hud:banner",
            CEF_STR(tone), CEF_STR(title), CEF_STR(message), CEF_INT(durationMs), CEF_BOOL(withSound));
        return 1;
    }
    new fallback[224];
    format(fallback, sizeof(fallback), "[%s] %s", title, message);
    SendClientMessage(playerid, COLOR_WARNING, fallback);
    return 0;
}

forward OnCefHudPageReady(playerid, browserid);
public OnCefHudPageReady(playerid, browserid)
{
    if (browserid != BROWSER_ID_HUD)
    {
        return 1;
    }
    Hud_SyncPlayer(playerid, true);
    return 1;
}

forward OnCefHudMinimap(playerid, browserid, bool:enabled);
public OnCefHudMinimap(playerid, browserid, bool:enabled)
{
    if (browserid != BROWSER_ID_HUD)
    {
        return 1;
    }
    CEF_ToggleHudComponent(playerid, HUD_COMPONENT_RADAR, enabled);
    return 1;
}

forward OnCefHudSaveSettings(playerid, browserid, const settingsJson[]);
public OnCefHudSaveSettings(playerid, browserid, const settingsJson[])
{
    #pragma unused settingsJson
    if (browserid != BROWSER_ID_HUD)
    {
        return 1;
    }
    Hud_Notify(playerid, "success", "Pengaturan HUD", "Pengaturan tampilan HUD disimpan secara lokal.", 3800);
    return 1;
}

forward OnCefHudResetSettings(playerid, browserid);
public OnCefHudResetSettings(playerid, browserid)
{
    if (browserid != BROWSER_ID_HUD)
    {
        return 1;
    }
    Hud_Notify(playerid, "info", "Pengaturan HUD", "Pengaturan HUD dikembalikan ke bawaan.", 3800);
    return 1;
}

forward OnCefHudCloseSettings(playerid, browserid);
public OnCefHudCloseSettings(playerid, browserid)
{
    if (browserid != BROWSER_ID_HUD)
    {
        return 1;
    }
    gPlayer[playerid][pHudSettingsOpen] = false;
    CEF_FocusBrowser(playerid, BROWSER_ID_HUD, false);
    CefBridge_SyncEscapeCapture(playerid);
    return 1;
}

CMD:hudsettings(playerid, const params[])
{
    #pragma unused params
    if (!gPlayer[playerid][pLoggedIn] || !gPlayer[playerid][pHudOpen])
    {
        Hud_Notify(playerid, "error", "HUD", "HUD belum aktif.", 3500);
        return 1;
    }
    gPlayer[playerid][pHudSettingsOpen] = !gPlayer[playerid][pHudSettingsOpen];
    CEF_FocusBrowser(playerid, BROWSER_ID_HUD, gPlayer[playerid][pHudSettingsOpen]);
    CEF_EmitEvent(playerid, BROWSER_ID_HUD, "hud:toggleSettings", CEF_BOOL(gPlayer[playerid][pHudSettingsOpen]));
    CefBridge_SyncEscapeCapture(playerid);
    return 1;
}
