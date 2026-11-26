#if defined _SRC_HUD_SYSTEM_INC
    #endinput
#endif
#define _SRC_HUD_SYSTEM_INC

// Integrasi HUD untuk ASYRAFI HUD (kredit UI: ASYRAFI STUDIOS)
// Hanya mengirim event ke CEF jika ada perubahan nilai (hemat FPS & bandwidth).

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
    new enginePct = 100;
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
    }

    if (force || inVeh != gPlayer[playerid][pLastHudInVeh] || (inVeh && speedKmh != gPlayer[playerid][pLastHudSpeed]))
    {
        gPlayer[playerid][pLastHudInVeh] = inVeh;
        gPlayer[playerid][pLastHudSpeed] = speedKmh;
        // hud:updateVehicle(show, speed, fuel, engine, seatbelt)
        CEF_EmitEvent(playerid, BROWSER_ID_HUD, "hud:updateVehicle",
            CEF_BOOL(inVeh), CEF_INT(speedKmh), CEF_INT(100), CEF_INT(enginePct), CEF_BOOL(false));
    }

    return 1;
}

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
    new fallback[144];
    format(fallback, sizeof(fallback), "[%s] %s", title, message);
    SendClientMessage(playerid, !strcmp(tone, "error", true) ? COLOR_ERROR : COLOR_INFO, fallback);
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
    SendClientMessage(playerid, COLOR_SUCCESS, "[HUD] Pengaturan tampilan HUD disimpan secara lokal.");
    return 1;
}

forward OnCefHudResetSettings(playerid, browserid);
public OnCefHudResetSettings(playerid, browserid)
{
    if (browserid != BROWSER_ID_HUD)
    {
        return 1;
    }
    SendClientMessage(playerid, COLOR_INFO, "[HUD] Pengaturan HUD dikembalikan ke bawaan.");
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
    return 1;
}

CMD:hudsettings(playerid, const params[])
{
    #pragma unused params
    if (!gPlayer[playerid][pLoggedIn] || !gPlayer[playerid][pHudOpen])
    {
        SendClientMessage(playerid, COLOR_ERROR, "HUD belum aktif.");
        return 1;
    }
    gPlayer[playerid][pHudSettingsOpen] = !gPlayer[playerid][pHudSettingsOpen];
    CEF_FocusBrowser(playerid, BROWSER_ID_HUD, gPlayer[playerid][pHudSettingsOpen]);
    CEF_EmitEvent(playerid, BROWSER_ID_HUD, "hud:toggleSettings", CEF_BOOL(gPlayer[playerid][pHudSettingsOpen]));
    return 1;
}
