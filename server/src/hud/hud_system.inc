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
forward Hud_StartProgress(playerid, const label[], durationMs, bool:canCancel);
forward Hud_StopProgress(playerid, bool:cancelled);
forward Hud_ShowHelpText(playerid, const key[], const text[]);
forward Hud_HideHelpText(playerid);
forward Hud_ForceHideHelpText(playerid);
forward Hud_ShowIdCard(playerid, const payloadJson[]);
forward CefBridge_SyncEscapeCapture(playerid);
forward OnProgressBarDone(playerid, seq);

static gProgTimer[MAX_PLAYERS] = { -1, ... };
static gProgSeq[MAX_PLAYERS];
static gProgCallback[MAX_PLAYERS][48];
static gProgArg1[MAX_PLAYERS];
static gProgArg2[MAX_PLAYERS];

stock bool:ProgressBar_IsActive(playerid)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS) return false;
    return gPlayer[playerid][pProgressActive];
}

stock ProgressBar_Cancel(playerid, bool:notify = false)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS) return 0;
    if (gProgTimer[playerid] != -1)
    {
        KillTimer(gProgTimer[playerid]);
        gProgTimer[playerid] = -1;
    }
    gProgSeq[playerid]++;
    gProgCallback[playerid][0] = '\0';
    gProgArg1[playerid] = 0;
    gProgArg2[playerid] = 0;
    if (gPlayer[playerid][pProgressActive])
    {
        Hud_StopProgress(playerid, true);
        if (notify && IsPlayerConnected(playerid))
        {
            Hud_SendToast(playerid, "warning", "Dibatalkan", "Proses dibatalkan.", 2200);
        }
        return 1;
    }
    return 0;
}

// Helper universal Progress Bar CEF untuk seluruh pekerjaan & kegiatan (Makan/Minum, SPBU, Tambang, Kayu, dll.)
// Callback signature bila diisi: public OnXxxDone(playerid, arg1, arg2)
stock bool:ProgressBar_Start(
    playerid,
    const label[],
    durationMs,
    const callback[] = "",
    arg1 = 0,
    arg2 = 0,
    bool:canCancel = false
)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS || !IsPlayerConnected(playerid) || !gPlayer[playerid][pLoggedIn])
    {
        return false;
    }
    if (gPlayer[playerid][pProgressActive] || gProgTimer[playerid] != -1)
    {
        return false;
    }
    if (durationMs < 250) durationMs = 250;

    gProgSeq[playerid]++;
    new seq = gProgSeq[playerid];
    format(gProgCallback[playerid], 48, "%s", callback);
    gProgArg1[playerid] = arg1;
    gProgArg2[playerid] = arg2;

    if (!Hud_StartProgress(playerid, label, durationMs, canCancel))
    {
        // Tetap tandai aktif agar timer callback berjalan konsisten meski HUD belum terbuka
        gPlayer[playerid][pProgressActive] = true;
    }
    gProgTimer[playerid] = SetTimerEx("OnProgressBarDone", durationMs, false, "ii", playerid, seq);
    return true;
}

public OnProgressBarDone(playerid, seq)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS) return 0;
    if (gProgSeq[playerid] != seq) return 0;

    gProgTimer[playerid] = -1;
    new cb[48];
    format(cb, sizeof(cb), "%s", gProgCallback[playerid]);
    new a1 = gProgArg1[playerid];
    new a2 = gProgArg2[playerid];
    gProgCallback[playerid][0] = '\0';
    gProgArg1[playerid] = 0;
    gProgArg2[playerid] = 0;

    Hud_StopProgress(playerid, false);

    if (IsPlayerConnected(playerid) && cb[0] != '\0')
    {
        CallLocalFunction(cb, "iii", playerid, a1, a2);
    }
    return 1;
}

public Hud_StartProgress(playerid, const label[], durationMs, bool:canCancel)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS || !IsPlayerConnected(playerid) || !gPlayer[playerid][pHudOpen])
    {
        return 0;
    }
    gPlayer[playerid][pProgressActive] = true;
    CEF_EmitEvent(playerid, BROWSER_ID_HUD, "hud:progressStart",
        CEF_STR(label), CEF_INT(durationMs), CEF_BOOL(canCancel));
    return 1;
}

public Hud_StopProgress(playerid, bool:cancelled)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS || !IsPlayerConnected(playerid))
    {
        return 0;
    }
    if (!gPlayer[playerid][pProgressActive])
    {
        return 0;
    }
    gPlayer[playerid][pProgressActive] = false;
    if (gPlayer[playerid][pHudOpen])
    {
        CEF_EmitEvent(playerid, BROWSER_ID_HUD, "hud:progressEnd", CEF_BOOL(cancelled));
    }
    return 1;
}

public Hud_ShowHelpText(playerid, const key[], const text[])
{
    if (playerid < 0 || playerid >= MAX_PLAYERS || !IsPlayerConnected(playerid) || !gPlayer[playerid][pHudOpen])
    {
        return 0;
    }
    if (gPlayer[playerid][pShopOpen] || gPlayer[playerid][pBankOpen] || gPlayer[playerid][pInvOpen]
        || gPlayer[playerid][pOxTargetFocused] || gPlayer[playerid][pChatUiFocused] || gPlayer[playerid][pFactionUiOpen]
        || gPlayer[playerid][pPhoneOpen] || gPlayer[playerid][pRadialOpen] || gPlayer[playerid][pGarageUiOpen]
        || gPlayer[playerid][pDocsOpen] || gPlayer[playerid][pBillingOpen] || gPlayer[playerid][pPaydayUiOpen])
    {
        Hud_ForceHideHelpText(playerid);
        return 0;
    }
    if (gPlayer[playerid][pHelpTextVisible]
        && !strcmp(gPlayer[playerid][pLastHelpKey], key, false)
        && !strcmp(gPlayer[playerid][pLastHelpText], text, false))
    {
        return 1;
    }
    gPlayer[playerid][pHelpTextVisible] = true;
    format(gPlayer[playerid][pLastHelpKey], 16, "%s", key);
    format(gPlayer[playerid][pLastHelpText], 96, "%s", text);
    CEF_EmitEvent(playerid, BROWSER_ID_HUD, "hud:helpText", CEF_INT(1), CEF_STR(key), CEF_STR(text));
    return 1;
}

public Hud_HideHelpText(playerid)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS || !IsPlayerConnected(playerid))
    {
        return 0;
    }
    if (!gPlayer[playerid][pHelpTextVisible])
    {
        return 0;
    }
    return Hud_ForceHideHelpText(playerid);
}

public Hud_ForceHideHelpText(playerid)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS || !IsPlayerConnected(playerid))
    {
        return 0;
    }
    gPlayer[playerid][pHelpTextVisible] = false;
    gPlayer[playerid][pLastHelpKey][0] = '\0';
    gPlayer[playerid][pLastHelpText][0] = '\0';
    if (gPlayer[playerid][pHudOpen])
    {
        CEF_EmitEvent(playerid, BROWSER_ID_HUD, "hud:helpText", CEF_INT(0), CEF_STR(""), CEF_STR(""));
    }
    return 1;
}

public Hud_ShowIdCard(playerid, const payloadJson[])
{
    if (playerid < 0 || playerid >= MAX_PLAYERS || !IsPlayerConnected(playerid) || !gPlayer[playerid][pHudOpen])
    {
        return 0;
    }
    CEF_EmitEvent(playerid, BROWSER_ID_HUD, "hud:idCard", CEF_STR(payloadJson));
    return 1;
}

stock Hud_SendStyle(playerid)
{
    if (!IsPlayerConnected(playerid) || !gPlayer[playerid][pHudOpen]) return 0;
    if (gPlayer[playerid][pHudStyle][0] == '\0')
    {
        format(gPlayer[playerid][pHudStyle], 16, "classic");
    }
    CEF_EmitEvent(playerid, BROWSER_ID_HUD, "hud:setStyle", CEF_STR(gPlayer[playerid][pHudStyle]));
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
    Hud_SendStyle(playerid);
    Hud_SyncPlayer(playerid, true);
    return 1;
}

forward OnCefHudSetStyle(playerid, browserid, const style[]);
public OnCefHudSetStyle(playerid, browserid, const style[])
{
    if (browserid != BROWSER_ID_HUD || !gPlayer[playerid][pLoggedIn])
    {
        return 1;
    }
    new cleanStyle[16];
    if (!strcmp(style, "gta6", true))
    {
        format(cleanStyle, sizeof(cleanStyle), "gta6");
    }
    else
    {
        format(cleanStyle, sizeof(cleanStyle), "classic");
    }
    format(gPlayer[playerid][pHudStyle], 16, "%s", cleanStyle);
    if (Db_IsConnected() && gPlayer[playerid][pCharId] > 0)
    {
        new q[160];
        mysql_format(gDbHandle, q, sizeof(q),
            "UPDATE characters SET hud_style='%e' WHERE id=%d",
            cleanStyle, gPlayer[playerid][pCharId]);
        mysql_tquery(gDbHandle, q);
    }
    Hud_Notify(playerid, "success", "Model HUD",
        !strcmp(cleanStyle, "gta6", true) ? "Model HUD diganti ke GTA VI Style." : "Model HUD dikembalikan ke Kota Impian Klasik (Default).", 3600);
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
    if (browserid != BROWSER_ID_HUD)
    {
        return 1;
    }
    if (strfind(settingsJson, "\"hudStyle\":\"gta6\"", true) != -1)
    {
        format(gPlayer[playerid][pHudStyle], 16, "gta6");
    }
    else if (strfind(settingsJson, "\"hudStyle\":\"classic\"", true) != -1)
    {
        format(gPlayer[playerid][pHudStyle], 16, "classic");
    }
    if (Db_IsConnected() && gPlayer[playerid][pCharId] > 0)
    {
        new q[160];
        mysql_format(gDbHandle, q, sizeof(q),
            "UPDATE characters SET hud_style='%e' WHERE id=%d",
            gPlayer[playerid][pHudStyle], gPlayer[playerid][pCharId]);
        mysql_tquery(gDbHandle, q);
    }
    Hud_Notify(playerid, "success", "Pengaturan HUD", "Pengaturan tampilan HUD disimpan.", 3800);
    return 1;
}

forward OnCefHudResetSettings(playerid, browserid);
public OnCefHudResetSettings(playerid, browserid)
{
    if (browserid != BROWSER_ID_HUD)
    {
        return 1;
    }
    format(gPlayer[playerid][pHudStyle], 16, "classic");
    if (Db_IsConnected() && gPlayer[playerid][pCharId] > 0)
    {
        new q[144];
        mysql_format(gDbHandle, q, sizeof(q),
            "UPDATE characters SET hud_style='classic' WHERE id=%d",
            gPlayer[playerid][pCharId]);
        mysql_tquery(gDbHandle, q);
    }
    Hud_Notify(playerid, "info", "Pengaturan HUD", "Pengaturan HUD dikembalikan ke bawaan (Klasik).", 3800);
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
