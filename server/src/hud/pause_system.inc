#if defined _SRC_HUD_PAUSE_SYSTEM_INC
    #endinput
#endif
#define _SRC_HUD_PAUSE_SYSTEM_INC

// Sistem Pause Menu (Tuff Pause Menu) + Sinkronisasi Meta HUD (Pekerjaan, Kompas, Zona)
// Tanpa perubahan client.dll: memanfaatkan CEF_ESCAPE_MENU_CUSTOM + mode sementara Native GTA Settings.

#define PAUSE_ESC_COOLDOWN_MS       350
#define PAUSE_NATIVE_GAP_MS         650
#define PAUSE_NATIVE_TIMEOUT_MS     25000

static stock Pause_EscapeJson(const src[], dest[], maxLen)
{
    new out = 0;
    for (new i = 0; src[i] != '\0' && out < maxLen - 2; i++)
    {
        new c = src[i];
        if (c == '"' || c == '\\')
        {
            if (out + 2 >= maxLen) break;
            dest[out++] = '\\';
            dest[out++] = c;
        }
        else if (c >= 32 && c != 127)
        {
            dest[out++] = c;
        }
    }
    dest[out] = '\0';
}

stock Pause_FormatJobOrFaction(playerid, dest[], len)
{
    new fid = gPlayer[playerid][pFactionId];
    if (fid >= 1 && fid <= FACTION_MAX_ID && gFactions[fid][fdName][0] != '\0')
    {
        format(dest, len, "%s (Rank %d)", gFactions[fid][fdName], gPlayer[playerid][pFactionRank]);
        return 1;
    }
    if (gPlayer[playerid][pJobId] > 0)
    {
        Job_GetName(gPlayer[playerid][pJobId], dest, len);
        return 1;
    }
    format(dest, len, "Warga Sipil");
    return 1;
}

stock Pause_GetCompassDir(Float:angle, dir[], len)
{
    new Float:a = angle;
    while (a < 0.0) a += 360.0;
    while (a >= 360.0) a -= 360.0;

    // Sudut GTA:SA: 0=Utara(N), 90=Barat(W), 180=Selatan(S), 270=Timur(E)
    if (a >= 337.5 || a < 22.5) format(dir, len, "N");
    else if (a < 67.5) format(dir, len, "NW");
    else if (a < 112.5) format(dir, len, "W");
    else if (a < 157.5) format(dir, len, "SW");
    else if (a < 202.5) format(dir, len, "S");
    else if (a < 247.5) format(dir, len, "SE");
    else if (a < 292.5) format(dir, len, "E");
    else format(dir, len, "NE");
    return 1;
}

stock Pause_GetZoneAndStreet(Float:x, Float:y, zone[], zoneLen, street[], streetLen)
{
    if (x >= 1300.0 && x <= 2150.0 && y >= -2680.0 && y <= -2150.0)
    {
        format(zone, zoneLen, "Los Santos");
        format(street, streetLen, "Bandara Internasional LS");
    }
    else if (x >= 1350.0 && x <= 1680.0 && y >= -1880.0 && y <= -1580.0)
    {
        format(zone, zoneLen, "Los Santos");
        format(street, streetLen, "Pershing Square");
    }
    else if (x >= 1150.0 && x <= 1650.0 && y >= -2140.0 && y <= -1800.0)
    {
        format(zone, zoneLen, "Los Santos");
        format(street, streetLen, "Commerce");
    }
    else if (x >= 950.0 && x <= 1400.0 && y >= -1550.0 && y <= -1150.0)
    {
        format(zone, zoneLen, "Los Santos");
        format(street, streetLen, "Market & All Saints");
    }
    else if (x >= 1800.0 && x <= 2450.0 && y >= -2100.0 && y <= -1550.0)
    {
        format(zone, zoneLen, "Los Santos");
        format(street, streetLen, "Willowfield & Idlewood");
    }
    else if (x >= 2200.0 && x <= 2850.0 && y >= -2700.0 && y <= -2100.0)
    {
        format(zone, zoneLen, "Los Santos");
        format(street, streetLen, "Ocean Docks");
    }
    else if (x >= 2200.0 && x <= 2900.0 && y >= -1850.0 && y <= -1100.0)
    {
        format(zone, zoneLen, "Los Santos");
        format(street, streetLen, "Ganton & East LS");
    }
    else if (x >= 500.0 && x <= 1600.0 && y >= -1150.0 && y <= -500.0)
    {
        format(zone, zoneLen, "Los Santos");
        format(street, streetLen, "Vinewood & Mulholland");
    }
    else if (x >= 100.0 && x <= 950.0 && y >= -2150.0 && y <= -1150.0)
    {
        format(zone, zoneLen, "Los Santos");
        format(street, streetLen, "Rodeo & Santa Maria Beach");
    }
    else if (x >= 100.0 && x <= 2950.0 && y >= -2950.0 && y <= -400.0)
    {
        format(zone, zoneLen, "Los Santos");
        format(street, streetLen, "Pusat Kota LS");
    }
    else if (x < -1100.0 && y >= -1200.0 && y <= 1650.0)
    {
        format(zone, zoneLen, "San Fierro");
        format(street, streetLen, "Distrik San Fierro");
    }
    else if (x >= 800.0 && y >= 500.0)
    {
        format(zone, zoneLen, "Las Venturas");
        format(street, streetLen, "The Strip & Venturas");
    }
    else if (y >= 450.0)
    {
        format(zone, zoneLen, "Bone County");
        format(street, streetLen, "Wilayah Gurun Utara");
    }
    else if (x < 100.0 && y < -400.0)
    {
        format(zone, zoneLen, "Flint & Whetstone");
        format(street, streetLen, "Pedesaan Barat");
    }
    else
    {
        format(zone, zoneLen, "Red County");
        format(street, streetLen, "Perbatasan Kota");
    }
    return 1;
}

stock Pause_ComputePostal(Float:x, Float:y, dest[], len)
{
    new prefix = 10;
    if (x < -1100.0 && y >= -1200.0) prefix = 30;
    else if (y >= 450.0) prefix = 40;
    else if (x < 100.0 && y < -400.0) prefix = 50;
    else if (y >= -400.0) prefix = 20;

    new gx = floatround((x + 3000.0) / 300.0, floatround_floor);
    new gy = floatround((3000.0 - y) / 300.0, floatround_floor);
    if (gx < 0) gx = 0;
    if (gx > 19) gx = 19;
    if (gy < 0) gy = 0;
    if (gy > 19) gy = 19;
    new code = (prefix * 1000) + (gy * 10) + (gx % 10);
    format(dest, len, "%d", code);
    return 1;
}

stock Pause_SyncHudMeta(playerid, bool:force = false)
{
    if (!IsPlayerConnected(playerid) || !gPlayer[playerid][pLoggedIn] || !gPlayer[playerid][pHudOpen])
    {
        return 0;
    }

    new Float:px, Float:py, Float:pz, Float:ang;
    GetPlayerPos(playerid, px, py, pz);
    if (IsPlayerInAnyVehicle(playerid))
    {
        GetVehicleZAngle(GetPlayerVehicleID(playerid), ang);
    }
    else
    {
        GetPlayerFacingAngle(playerid, ang);
    }

    new jobText[48], dirText[8], zoneText[32], streetText[36], postalText[12], sig[96];
    Pause_FormatJobOrFaction(playerid, jobText, sizeof(jobText));
    Pause_GetCompassDir(ang, dirText, sizeof(dirText));
    Pause_GetZoneAndStreet(px, py, zoneText, sizeof(zoneText), streetText, sizeof(streetText));
    Pause_ComputePostal(px, py, postalText, sizeof(postalText));

    format(sig, sizeof(sig), "%s|%s|%s|%s|%s", jobText, dirText, zoneText, streetText, postalText);
    if (!force && !strcmp(sig, gPlayer[playerid][pLastHudMetaHash], false))
    {
        return 1;
    }

    format(gPlayer[playerid][pLastHudMetaHash], 96, "%s", sig);
    CEF_EmitEvent(playerid, BROWSER_ID_HUD, "hud:updateMeta",
        CEF_STR(jobText), CEF_STR(dirText), CEF_STR(zoneText), CEF_STR(streetText), CEF_STR(postalText));
    return 1;
}

forward Pause_SyncHudMetaPublic(playerid, force);
public Pause_SyncHudMetaPublic(playerid, force)
{
    return Pause_SyncHudMeta(playerid, force != 0);
}

stock Pause_PushState(playerid)
{
    if (!IsPlayerConnected(playerid) || !gPlayer[playerid][pPauseMenuOpen]) return 0;

    new charDisplayName[MAX_PLAYER_NAME + 1], escName[64];
    Player_GetRpName(playerid, charDisplayName, sizeof(charDisplayName));
    Pause_EscapeJson(charDisplayName, escName, sizeof(escName));

    new jobText[48], escJob[64];
    Pause_FormatJobOrFaction(playerid, jobText, sizeof(jobText));
    Pause_EscapeJson(jobText, escJob, sizeof(escJob));

    new Float:px, Float:py, Float:pz;
    GetPlayerPos(playerid, px, py, pz);

    new zoneText[32], streetText[36], locFull[72], escLoc[96];
    Pause_GetZoneAndStreet(px, py, zoneText, sizeof(zoneText), streetText, sizeof(streetText));
    format(locFull, sizeof(locFull), "%s, %s", streetText, zoneText);
    Pause_EscapeJson(locFull, escLoc, sizeof(escLoc));

    new maxP = GetMaxPlayers();
    if (maxP <= 0) maxP = 100;

    new mapStyle[16];
    if (gPlayer[playerid][pMapStyle][0] != '\0')
    {
        format(mapStyle, sizeof(mapStyle), "%s", gPlayer[playerid][pMapStyle]);
    }
    else
    {
        format(mapStyle, sizeof(mapStyle), "postal");
    }

    new hours, minutes, seconds;
    gettime(hours, minutes, seconds);
    new json[832];
    format(json, sizeof(json),
        "{\"time\":\"%02d:%02d\",\"name\":\"%s\",\"id\":%d,\"cash\":%d,\"bank\":%d,\"job\":\"%s\",\"location\":\"%s\",\"online\":%d,\"maxPlayers\":%d,\"ping\":%d,\"x\":%.2f,\"y\":%.2f,\"serverAddress\":\"%s\",\"mapStyle\":\"%s\",\"jobCpActive\":%s,\"jobCpX\":%.2f,\"jobCpY\":%.2f,\"jobCpKind\":%d,\"wpActive\":%s,\"wpX\":%.2f,\"wpY\":%.2f,\"cpActive\":%s,\"cpX\":%.2f,\"cpY\":%.2f,\"cpKind\":%d}",
        hours, minutes, escName, playerid, gPlayer[playerid][pCash], gPlayer[playerid][pBank],
        escJob, escLoc, gConnectedCount, maxP, GetPlayerPing(playerid), px, py, SERVER_ADDRESS_DISPLAY,
        mapStyle,
        gPlayer[playerid][pJobCpActive] ? "true" : "false", gPlayer[playerid][pJobCpX], gPlayer[playerid][pJobCpY], gPlayer[playerid][pJobCpKind],
        gPlayer[playerid][pWpActive] ? "true" : "false", gPlayer[playerid][pWpX], gPlayer[playerid][pWpY],
        gPlayer[playerid][pWpActive] ? "true" : "false", gPlayer[playerid][pWpX], gPlayer[playerid][pWpY], gPlayer[playerid][pWpActive] ? 1 : 0);

    CEF_EmitEvent(playerid, BROWSER_ID_PAUSE, "pause:state", CEF_STR(json));
    return 1;
}

stock Pause_Open(playerid)
{
    if (!IsPlayerConnected(playerid) || !gPlayer[playerid][pCefReady] || !gPlayer[playerid][pLoggedIn] || !gPlayer[playerid][pHudOpen])
    {
        return 0;
    }
    if (gPlayer[playerid][pPauseMenuOpen])
    {
        Pause_PushState(playerid);
        return 1;
    }
    Lifestyle_CloseCompetingModals(playerid, BROWSER_ID_PAUSE);
    Hud_ForceHideHelpText(playerid);
    if (CefBridge_OpenPause(playerid))
    {
        Pause_PushState(playerid);
        return 1;
    }
    return 0;
}

stock Pause_Close(playerid)
{
    return CefBridge_ClosePause(playerid);
}

stock Pause_OnPlayerUpdate(playerid)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS) return;
    new now = GetTickCount();
    new prev = gPlayer[playerid][pLastPlayerUpdateTick];
    gPlayer[playerid][pLastPlayerUpdateTick] = now;

    if (gPlayer[playerid][pNativePauseArmed] && prev > 0)
    {
        if ((now - prev) > PAUSE_NATIVE_GAP_MS && (now - gPlayer[playerid][pNativePauseTick]) > PAUSE_NATIVE_GAP_MS)
        {
            gPlayer[playerid][pNativePauseArmed] = false;
            gPlayer[playerid][pNativePauseTick] = 0;
            CefBridge_SyncEscapeCapture(playerid);
        }
    }
}

stock Pause_OnHudTick(playerid)
{
    if (!IsPlayerConnected(playerid) || !gPlayer[playerid][pLoggedIn] || !gPlayer[playerid][pHudOpen])
    {
        return;
    }
    Pause_SyncHudMeta(playerid, false);

    // Auto-clear Waypoint manual saat pemain tiba dalam radius 20m (tanpa menyentuh checkpoint pekerjaan!)
    if (gPlayer[playerid][pWpActive])
    {
        new Float:wpx, Float:wpy, Float:wpz;
        GetPlayerPos(playerid, wpx, wpy, wpz);
        new Float:ddx = wpx - gPlayer[playerid][pWpX];
        new Float:ddy = wpy - gPlayer[playerid][pWpY];
        if ((ddx * ddx + ddy * ddy) <= (20.0 * 20.0))
        {
            Minimap_ClearManualWaypoint(playerid);
            Hud_Notify(playerid, "success", "GPS Peta Kota", "Anda telah tiba di tujuan GPS.", 3000);
        }
    }

    if (gPlayer[playerid][pPauseMenuOpen])
    {
        Pause_PushState(playerid);
    }
    else if (gPlayer[playerid][pNativePauseArmed])
    {
        new now = GetTickCount();
        if ((now - gPlayer[playerid][pNativePauseTick]) >= PAUSE_NATIVE_TIMEOUT_MS)
        {
            gPlayer[playerid][pNativePauseArmed] = false;
            gPlayer[playerid][pNativePauseTick] = 0;
            CefBridge_SyncEscapeCapture(playerid);
        }
    }
}

forward OnCefPauseEscPressed(playerid, browserid);
public OnCefPauseEscPressed(playerid, browserid)
{
    if (gEvoKeys[playerid][EK_PAUSE] != 27 || browserid != BROWSER_ID_HUD || !IsPlayerConnected(playerid)) return 1;
    if (!gPlayer[playerid][pLoggedIn] || !gPlayer[playerid][pHudOpen]) return 1;
    if (gPlayer[playerid][pLoadingOpen] || gPlayer[playerid][pLoginOpen] || gPlayer[playerid][pCharSelectOpen]) return 1;
    if (gPlayer[playerid][pPauseMenuOpen] || gPlayer[playerid][pNativePauseArmed]) return 1;
    if (CefBridge_IsAnyModalOpen(playerid)) return 1;
    if ((GetTickCount() - gPlayer[playerid][pLastModalCloseTick]) < PAUSE_ESC_COOLDOWN_MS) return 1;

    Pause_Open(playerid);
    return 1;
}

forward OnCefPauseUiReady(playerid, browserid);
public OnCefPauseUiReady(playerid, browserid)
{
    if (browserid != BROWSER_ID_PAUSE || !gPlayer[playerid][pPauseMenuOpen]) return 1;
    Evo_KeyState(playerid, true);
    Pause_PushState(playerid);
    return 1;
}

forward OnCefPauseResume(playerid, browserid);
public OnCefPauseResume(playerid, browserid)
{
    if (browserid != BROWSER_ID_PAUSE) return 1;
    Pause_Close(playerid);
    return 1;
}

forward OnCefPauseOpenHudSettings(playerid, browserid);
public OnCefPauseOpenHudSettings(playerid, browserid)
{
    if (browserid != BROWSER_ID_PAUSE || !gPlayer[playerid][pLoggedIn] || !gPlayer[playerid][pHudOpen]) return 1;
    Pause_Close(playerid);
    gPlayer[playerid][pHudSettingsOpen] = true;
    CEF_FocusBrowser(playerid, BROWSER_ID_HUD, true);
    CEF_EmitEvent(playerid, BROWSER_ID_HUD, "hud:toggleSettings", CEF_BOOL(true));
    CefBridge_SyncEscapeCapture(playerid);
    return 1;
}

forward OnCefPauseNativeSettings(playerid, browserid);
public OnCefPauseNativeSettings(playerid, browserid)
{
    if (browserid != BROWSER_ID_PAUSE || !gPlayer[playerid][pLoggedIn]) return 1;
    gPlayer[playerid][pNativePauseArmed] = true;
    gPlayer[playerid][pNativePauseTick] = GetTickCount();
    Pause_Close(playerid);
    Hud_Notify(playerid, "info", "Pengaturan GTA:SA",
        "Mode ESC GTA aktif — tekan ESC untuk membuka Pengaturan GTA:SA bawaan. Kembali otomatis setelah selesai.", 6000);
    return 1;
}

forward OnCefPauseSetWaypoint(playerid, browserid, Float:wx, Float:wy);
public OnCefPauseSetWaypoint(playerid, browserid, Float:wx, Float:wy)
{
    if (browserid != BROWSER_ID_PAUSE || !gPlayer[playerid][pLoggedIn]) return 1;
    if (wx < -3000.0) wx = -3000.0;
    if (wx > 3000.0) wx = 3000.0;
    if (wy < -3000.0) wy = -3000.0;
    if (wy > 3000.0) wy = 3000.0;

    if (AdminWorld_OnClickMap(playerid, wx, wy, 20.0))
    {
        Pause_Close(playerid);
        return 1;
    }

    Minimap_SetManualWaypoint(playerid, wx, wy, 15.0, 5.0);
    Hud_Notify(playerid, "info", "GPS Peta Kota", "Penanda GPS dipasang pada lokasi yang Anda pilih.", 3600);
    return 1;
}

forward OnCefPauseClearWaypoint(playerid, browserid);
public OnCefPauseClearWaypoint(playerid, browserid)
{
    if (browserid != BROWSER_ID_PAUSE || !gPlayer[playerid][pLoggedIn]) return 1;
    Minimap_ClearManualWaypoint(playerid);
    Hud_Notify(playerid, "info", "GPS Peta Kota", "Penanda GPS dihapus.", 2600);
    return 1;
}

forward OnCefPauseQuit(playerid, browserid);
public OnCefPauseQuit(playerid, browserid)
{
    if (browserid != BROWSER_ID_PAUSE || !IsPlayerConnected(playerid)) return 1;
    Pause_Close(playerid);
    ChatUi_ExecuteQuit(playerid, "Pause Menu");
    return 1;
}

CMD:pause(playerid, const params[])
{
    #pragma unused params
    if (!gPlayer[playerid][pLoggedIn] || !gPlayer[playerid][pHudOpen])
    {
        return 1;
    }
    if (gPlayer[playerid][pPauseMenuOpen])
    {
        Pause_Close(playerid);
    }
    else
    {
        gPlayer[playerid][pNativePauseArmed] = false;
        Pause_Open(playerid);
    }
    return 1;
}
