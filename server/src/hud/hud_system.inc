#if defined _SRC_HUD_SYSTEM_INC
    #endinput
#endif
#define _SRC_HUD_SYSTEM_INC

// EVOSTATE HUD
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

    static lastMinute[MAX_PLAYERS], lastWeapon[MAX_PLAYERS], lastAmmo[MAX_PLAYERS], lastOnline[MAX_PLAYERS];
    new hour, minute, second;
    gettime(hour, minute, second);
    new minuteKey = hour * 60 + minute;
    new WEAPON:held = GetPlayerWeapon(playerid);
    new ammo = GetPlayerAmmo(playerid);
    if (force || lastMinute[playerid] != minuteKey || lastWeapon[playerid] != _:held
        || lastAmmo[playerid] != ammo || lastOnline[playerid] != gConnectedCount)
    {
        new year, month, day, clockText[6], dateText[11], weaponText[40];
        getdate(year, month, day);
        format(clockText, sizeof clockText, "%02d:%02d", hour, minute);
        format(dateText, sizeof dateText, "%02d/%02d/%04d", day, month, year);
        if (_:held > 0) GetWeaponName(held, weaponText, sizeof weaponText);
        CEF_EmitEvent(playerid, BROWSER_ID_HUD, "hud:telemetry",
            CEF_STR(clockText), CEF_STR(dateText), CEF_INT(gConnectedCount),
            CEF_STR(weaponText), CEF_INT(ammo), CEF_INT(_:held));
        lastMinute[playerid] = minuteKey;
        lastWeapon[playerid] = _:held;
        lastAmmo[playerid] = ammo;
        lastOnline[playerid] = gConnectedCount;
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
            CEF_STR("EVOSTATE ROLEPLAY"),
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
        || gPlayer[playerid][pDocsOpen] || gPlayer[playerid][pBillingOpen] || gPlayer[playerid][pPaydayUiOpen]
        || gPlayer[playerid][pPropertyOpen] || gPlayer[playerid][pModshopOpen] || gPlayer[playerid][pCraftingOpen]
        || gPlayer[playerid][pPauseMenuOpen])
    {
        Hud_ForceHideHelpText(playerid);
        return 0;
    }
    new hintKey[16];
    if (!strcmp(key, "ALT+RMB") && gEvoKeys[playerid][EK_TARGET] != 18) {
        new activation = gEvoKeys[playerid][EK_TARGET];
        if (activation >= 112) format(hintKey, sizeof(hintKey), "F%d+RMB", activation - 111);
        else format(hintKey, sizeof(hintKey), "%c+RMB", activation);
    }
    else format(hintKey, sizeof(hintKey), "%s", key);
    if (gPlayer[playerid][pHelpTextVisible]
        && !strcmp(gPlayer[playerid][pLastHelpKey], hintKey, false)
        && !strcmp(gPlayer[playerid][pLastHelpText], text, false))
    {
        return 1;
    }
    gPlayer[playerid][pHelpTextVisible] = true;
    format(gPlayer[playerid][pLastHelpKey], 16, "%s", hintKey);
    format(gPlayer[playerid][pLastHelpText], 96, "%s", text);
    CEF_EmitEvent(playerid, BROWSER_ID_HUD, "hud:helpText", CEF_INT(1), CEF_STR(hintKey), CEF_STR(text));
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

stock Hud_EmitMapStyle(playerid)
{
    if (!IsPlayerConnected(playerid)) return 0;
    if (gPlayer[playerid][pMapStyle][0] == '\0')
    {
        format(gPlayer[playerid][pMapStyle], 16, "postal");
    }
    if (gPlayer[playerid][pHudOpen])
    {
        CEF_EmitEvent(playerid, BROWSER_ID_HUD, "map:style", CEF_STR(gPlayer[playerid][pMapStyle]));
    }
    if (gPlayer[playerid][pPauseMenuOpen])
    {
        CEF_EmitEvent(playerid, BROWSER_ID_PAUSE, "map:style", CEF_STR(gPlayer[playerid][pMapStyle]));
    }
    return 1;
}

stock Hud_EmitMinimapJobCp(playerid)
{
    if (!IsPlayerConnected(playerid)) return 0;
    new payload[80];
    if (gPlayer[playerid][pJobCpActive])
    {
        format(payload, sizeof(payload), "1|%.2f|%.2f|%d|%.2f",
            gPlayer[playerid][pJobCpX], gPlayer[playerid][pJobCpY], gPlayer[playerid][pJobCpKind], gPlayer[playerid][pJobCpZ]);
    }
    else
    {
        format(payload, sizeof(payload), "0|0.00|0.00|0|0.00");
    }
    if (gPlayer[playerid][pHudOpen])
    {
        CEF_EmitEvent(playerid, BROWSER_ID_HUD, "hud:minimapJobCp", CEF_STR(payload));
    }
    if (gPlayer[playerid][pPauseMenuOpen])
    {
        CEF_EmitEvent(playerid, BROWSER_ID_PAUSE, "pause:jobCp", CEF_STR(payload));
    }
    return 1;
}

stock Hud_EmitMinimapWaypoint(playerid)
{
    if (!IsPlayerConnected(playerid)) return 0;
    new payload[80];
    if (gPlayer[playerid][pWpActive])
    {
        format(payload, sizeof(payload), "1|%.2f|%.2f|1|%.2f",
            gPlayer[playerid][pWpX], gPlayer[playerid][pWpY], gPlayer[playerid][pWpZ]);
    }
    else
    {
        format(payload, sizeof(payload), "0|0.00|0.00|0|0.00");
    }
    if (gPlayer[playerid][pHudOpen])
    {
        CEF_EmitEvent(playerid, BROWSER_ID_HUD, "hud:minimapWaypoint", CEF_STR(payload));
    }
    if (gPlayer[playerid][pPauseMenuOpen])
    {
        CEF_EmitEvent(playerid, BROWSER_ID_PAUSE, "pause:waypoint", CEF_STR(payload));
    }
    return 1;
}

stock Hud_EmitMinimapCheckpoint(playerid)
{
    if (!IsPlayerConnected(playerid)) return 0;
    // Dual-channel sync: kirim kedua kanal independen (Job kuning & Waypoint ungu)
    Hud_EmitMinimapJobCp(playerid);
    Hud_EmitMinimapWaypoint(playerid);
    return 1;
}

forward OnCefMapSetStyle(playerid, browserid, const style[]);
public OnCefMapSetStyle(playerid, browserid, const style[])
{
    if ((browserid != BROWSER_ID_HUD && browserid != BROWSER_ID_PAUSE) || !gPlayer[playerid][pLoggedIn])
    {
        return 1;
    }
    if (!strcmp(style, "satelit", true))
    {
        format(gPlayer[playerid][pMapStyle], 16, "satelit");
    }
    else if (!strcmp(style, "atlas", true))
    {
        format(gPlayer[playerid][pMapStyle], 16, "atlas");
    }
    else
    {
        format(gPlayer[playerid][pMapStyle], 16, "postal");
    }
    Hud_EmitMapStyle(playerid);
    return 1;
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
    Hud_EmitMapStyle(playerid);
    Hud_EmitMinimapCheckpoint(playerid);
    CallLocalFunction("Pause_SyncHudMetaPublic", "ii", playerid, 1);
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
        !strcmp(cleanStyle, "gta6", true) ? "Model HUD diganti ke GTA VI Style." : "Model HUD diganti ke Tuff HUD (Default).", 3600);
    return 1;
}

forward OnCefHudMinimap(playerid, browserid, bool:enabled);
public OnCefHudMinimap(playerid, browserid, bool:enabled)
{
    #pragma unused enabled
    if (browserid != BROWSER_ID_HUD)
    {
        return 1;
    }
    // Radar bawaan GTA:SA selalu disembunyikan — visibilitas minimap kini dikendalikan penuh oleh CEF Minimap
    CEF_ToggleHudComponent(playerid, HUD_COMPONENT_RADAR, false);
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
    Hud_Notify(playerid, "info", "Pengaturan HUD", "Pengaturan HUD dikembalikan ke bawaan (Tuff Default).", 3800);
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

// ============================================================================
// Sinkronisasi Dual-Channel GPS & Checkpoint -> CEF Minimap (ALS Hooks)
// Kanal 1 (Job/Misi — Kuning): pJobCpActive / pJobCpKind (2=Race/Bus, 3=Job CP)
// Kanal 2 (Waypoint Manual — Ungu): pWpActive (anti-timpa CP fisik pekerjaan)
// ============================================================================
stock bool:Minimap_SetManualWaypoint(playerid, Float:centreX, Float:centreY, Float:centreZ, Float:radius = 5.0)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS || !IsPlayerConnected(playerid))
    {
        return false;
    }

    gPlayer[playerid][pWpActive] = true;
    gPlayer[playerid][pWpX] = centreX;
    gPlayer[playerid][pWpY] = centreY;
    gPlayer[playerid][pWpZ] = centreZ;

    // Anti-timpa: JANGAN panggil SetPlayerCheckpoint bila pekerjaan/misi sedang aktif
    // agar checkpoint merah fisik Bus/Kurir di dunia game tetap utuh 100%.
    if (!gPlayer[playerid][pJobCpActive])
    {
        SetPlayerCheckpoint(playerid, centreX, centreY, centreZ, radius);
        gPlayer[playerid][pWpHasPhysicalCp] = true;
    }
    else
    {
        gPlayer[playerid][pWpHasPhysicalCp] = false;
    }

    Hud_EmitMinimapWaypoint(playerid);
    return true;
}

stock bool:Minimap_ClearManualWaypoint(playerid)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS || !IsPlayerConnected(playerid))
    {
        return false;
    }

    new bool:hadPhysical = gPlayer[playerid][pWpHasPhysicalCp];
    gPlayer[playerid][pWpActive] = false;
    gPlayer[playerid][pWpHasPhysicalCp] = false;

    // Anti-timpa: hanya matikan CP fisik jika benar-benar milik waypoint & bukan milik job aktif
    if (hadPhysical && !gPlayer[playerid][pJobCpActive])
    {
        DisablePlayerCheckpoint(playerid);
    }

    Hud_EmitMinimapWaypoint(playerid);
    return true;
}

stock bool:Minimap_SetPlayerCheckpoint(playerid, Float:centreX, Float:centreY, Float:centreZ, Float:radius)
{
    return Minimap_SetManualWaypoint(playerid, centreX, centreY, centreZ, radius);
}

stock bool:Minimap_SetJobCheckpoint(playerid, Float:centreX, Float:centreY, Float:centreZ, Float:radius)
{
    new bool:ret = SetPlayerCheckpoint(playerid, centreX, centreY, centreZ, radius);
    if (playerid >= 0 && playerid < MAX_PLAYERS && IsPlayerConnected(playerid))
    {
        gPlayer[playerid][pJobCpActive] = true;
        gPlayer[playerid][pJobCpX] = centreX;
        gPlayer[playerid][pJobCpY] = centreY;
        gPlayer[playerid][pJobCpZ] = centreZ;
        gPlayer[playerid][pJobCpKind] = 3;
        gPlayer[playerid][pWpHasPhysicalCp] = false;
        Hud_EmitMinimapJobCp(playerid);
    }
    return ret;
}

stock bool:Minimap_ClearJobCheckpoint(playerid)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS || !IsPlayerConnected(playerid))
    {
        return false;
    }

    // Kanal kuning (rute kerja) dimatikan SEPENUHNYA tanpa menyentuh kanal ungu (pWpActive)
    // supaya waypoint manual pemain yang sudah terpasang tidak ikut hilang.
    if (!gPlayer[playerid][pJobCpActive])
    {
        return false;
    }

    DisablePlayerCheckpoint(playerid);
    gPlayer[playerid][pJobCpActive] = false;
    gPlayer[playerid][pJobCpKind] = 0;
    gPlayer[playerid][pJobCpX] = 0.0;
    gPlayer[playerid][pJobCpY] = 0.0;
    gPlayer[playerid][pJobCpZ] = 0.0;
    Hud_EmitMinimapJobCp(playerid);
    return true;
}

stock bool:Minimap_DisablePlayerCheckpoint(playerid)
{
    new bool:ret = DisablePlayerCheckpoint(playerid);
    if (playerid >= 0 && playerid < MAX_PLAYERS && IsPlayerConnected(playerid))
    {
        if (gPlayer[playerid][pJobCpActive] && gPlayer[playerid][pJobCpKind] == 3)
        {
            gPlayer[playerid][pJobCpActive] = false;
            gPlayer[playerid][pJobCpKind] = 0;
            Hud_EmitMinimapJobCp(playerid);
        }
        else if (gPlayer[playerid][pWpActive] && gPlayer[playerid][pWpHasPhysicalCp])
        {
            gPlayer[playerid][pWpActive] = false;
            gPlayer[playerid][pWpHasPhysicalCp] = false;
            Hud_EmitMinimapWaypoint(playerid);
        }
    }
    return ret;
}

stock bool:Minimap_SetPlayerRaceCP(playerid, CP_TYPE:type, Float:centreX, Float:centreY, Float:centreZ, Float:nextX, Float:nextY, Float:nextZ, Float:radius)
{
    new bool:ret = SetPlayerRaceCheckpoint(playerid, type, centreX, centreY, centreZ, nextX, nextY, nextZ, radius);
    if (playerid >= 0 && playerid < MAX_PLAYERS && IsPlayerConnected(playerid))
    {
        gPlayer[playerid][pJobCpActive] = true;
        gPlayer[playerid][pJobCpX] = centreX;
        gPlayer[playerid][pJobCpY] = centreY;
        gPlayer[playerid][pJobCpZ] = centreZ;
        gPlayer[playerid][pJobCpKind] = 2;
        Hud_EmitMinimapJobCp(playerid);
    }
    return ret;
}

stock bool:Minimap_DisablePlayerRaceCP(playerid)
{
    new bool:ret = DisablePlayerRaceCheckpoint(playerid);
    if (playerid >= 0 && playerid < MAX_PLAYERS && IsPlayerConnected(playerid))
    {
        if (gPlayer[playerid][pJobCpActive] && gPlayer[playerid][pJobCpKind] == 2)
        {
            gPlayer[playerid][pJobCpActive] = false;
            gPlayer[playerid][pJobCpKind] = 0;
            Hud_EmitMinimapJobCp(playerid);
        }
    }
    return ret;
}

#if defined _ALS_SetPlayerCheckpoint
    #undef SetPlayerCheckpoint
#else
    #define _ALS_SetPlayerCheckpoint
#endif
#define SetPlayerCheckpoint Minimap_SetPlayerCheckpoint

#if defined _ALS_DisablePlayerCheckpoint
    #undef DisablePlayerCheckpoint
#else
    #define _ALS_DisablePlayerCheckpoint
#endif
#define DisablePlayerCheckpoint Minimap_DisablePlayerCheckpoint

#if defined _ALS_SetPlayerRaceCheckpoint
    #undef SetPlayerRaceCheckpoint
#else
    #define _ALS_SetPlayerRaceCheckpoint
#endif
#define SetPlayerRaceCheckpoint Minimap_SetPlayerRaceCP

#if defined _ALS_DisablePlayerRaceCP
    #undef DisablePlayerRaceCheckpoint
#else
    #define _ALS_DisablePlayerRaceCP
#endif
#define DisablePlayerRaceCheckpoint Minimap_DisablePlayerRaceCP
