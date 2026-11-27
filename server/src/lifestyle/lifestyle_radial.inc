#if defined _SRC_LIFESTYLE_RADIAL_INC
    #endinput
#endif
#define _SRC_LIFESTYLE_RADIAL_INC

// Sistem Radial Menu & 32 Emote/Animasi RP (/radial, /e [nama], /stopanim — BROWSER_ID_RADIAL = 1015)

forward OnCefRadialUiReady(playerid, browserid);
forward OnCefRadialClose(playerid, browserid);
forward OnCefRadialAction(playerid, browserid, const act[]);
forward OnCefRadialEmote(playerid, browserid, emoteIdx);

stock bool:Radial_OpenUi(playerid)
{
    if (!gPlayer[playerid][pLoggedIn] || !gPlayer[playerid][pCefReady] || gPlayer[playerid][pKnockedDown]) return false;
    Lifestyle_CloseCompetingModals(playerid, BROWSER_ID_RADIAL);
    if (gPlayer[playerid][pRadialOpen])
    {
        Radial_SendState(playerid);
        return true;
    }
    return (CefBridge_OpenRadial(playerid) != 0);
}

stock Radial_SendState(playerid)
{
    if (!IsPlayerConnected(playerid) || !gPlayer[playerid][pRadialOpen]) return;
    new bool:inVeh = IsPlayerInAnyVehicle(playerid);
    new payload[384];
    format(payload, sizeof(payload),
        "{\"inVehicle\":%s,\"hasFaction\":%s,\"hasJob\":%s,\"helmetOn\":%s,\"hideWeapons\":%s,\"ktp\":%s,\"sim\":%s,\"bpjs\":%s}",
        inVeh ? "true" : "false",
        (gPlayer[playerid][pFactionId] > 0) ? "true" : "false",
        (gPlayer[playerid][pJobId] > 0) ? "true" : "false",
        gLifePlayer[playerid][lpHelmetOn] ? "true" : "false",
        gPlayer[playerid][pHideWeapons] ? "true" : "false",
        gPlayer[playerid][pHasKtp] ? "true" : "false",
        gPlayer[playerid][pHasSim] ? "true" : "false",
        gPlayer[playerid][pHasBpjs] ? "true" : "false");
    CEF_EmitEvent(playerid, BROWSER_ID_RADIAL, "radial:state", CEF_STR(payload));
}

stock Radial_StopAnim(playerid)
{
    if (!IsPlayerConnected(playerid) || gPlayer[playerid][pKnockedDown] || gFactionPlayer[playerid][fpCuffed]) return;
    SetPlayerSpecialAction(playerid, SPECIAL_ACTION_NONE);
    ClearAnimations(playerid, SYNC_ALL);
}

stock bool:Radial_PlayEmote(playerid, idx)
{
    if (!IsPlayerConnected(playerid) || !gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pKnockedDown] || gFactionPlayer[playerid][fpCuffed])
    {
        Hud_Notify(playerid, "warning", "Emote", "Tidak dapat menjalankan emote dalam kondisi saat ini.", 3400);
        return false;
    }
    if (GetPlayerState(playerid) != PLAYER_STATE_ONFOOT)
    {
        Hud_Notify(playerid, "warning", "Emote", "Turun dari kendaraan terlebih dahulu untuk memakai emote.", 3400);
        return false;
    }
    if (idx < 0 || idx >= LIFE_EMOTE_COUNT) return false;

    if (gEmoteDefs[idx][emSpecial] == 1)
    {
        SetPlayerSpecialAction(playerid, SPECIAL_ACTION_HANDSUP);
    }
    else
    {
        ApplyAnimation(playerid, gEmoteDefs[idx][emLib], gEmoteDefs[idx][emName], 4.1,
            gEmoteDefs[idx][emLoop], false, false, gEmoteDefs[idx][emFreeze], 0, SYNC_ALL);
    }
    new msg[96];
    format(msg, sizeof(msg), "Emote aktif: %s (/e %s · ketik /stopanim untuk berhenti).", gEmoteDefs[idx][emLabel], gEmoteDefs[idx][emCmd]);
    Hud_SendToast(playerid, "info", "Emote RP", msg, 3600);
    return true;
}

static stock Radial_ShowIdToNearby(playerid)
{
    new pName[MAX_PLAYER_NAME + 1], msg[192], facTag[24];
    Player_GetRpName(playerid, pName, sizeof(pName));
    new fid = gPlayer[playerid][pFactionId];
    if (fid >= 1 && fid <= FACTION_MAX_ID && gFactions[fid][fdActive]) format(facTag, sizeof(facTag), "%s", gFactions[fid][fdTag]);
    else format(facTag, sizeof(facTag), "Warga Sipil");

    format(msg, sizeof(msg), "Identitas %s | HP:%s | Faksi:%s | KTP:%s SIM:%s BPJS:%s Buru:%s",
        pName, gPlayer[playerid][pPhoneNumber], facTag,
        gPlayer[playerid][pHasKtp] ? "Ada" : "-",
        gPlayer[playerid][pHasSim] ? "Ada" : "-",
        gPlayer[playerid][pHasBpjs] ? "Ada" : "-",
        gPlayer[playerid][pHasHuntLicense] ? "Ada" : "-");
    Hud_Notify(playerid, "info", "Kartu Identitas Anda", msg, 6000);

    new Float:px, Float:py, Float:pz;
    GetPlayerPos(playerid, px, py, pz);
    new pInt = GetPlayerInterior(playerid), pVw = GetPlayerVirtualWorld(playerid);
    for (new idx = 0; idx < gConnectedCount; idx++)
    {
        new p = gConnectedPlayers[idx];
        if (p == playerid || !IsPlayerConnected(p) || !gPlayer[p][pLoggedIn]) continue;
        if (GetPlayerInterior(p) != pInt || GetPlayerVirtualWorld(p) != pVw) continue;
        if (IsPlayerInRangeOfPoint(p, 5.5, px, py, pz))
        {
            Hud_Notify(p, "info", "Identitas Warga", msg, 6000);
        }
    }
}

public OnCefRadialUiReady(playerid, browserid)
{
    if (browserid != BROWSER_ID_RADIAL || !gPlayer[playerid][pLoggedIn] || !gPlayer[playerid][pRadialOpen]) return 1;
    Radial_SendState(playerid);
    return 1;
}

public OnCefRadialClose(playerid, browserid)
{
    if (browserid != BROWSER_ID_RADIAL) return 1;
    CefBridge_CloseRadial(playerid);
    return 1;
}

public OnCefRadialAction(playerid, browserid, const act[])
{
    if (browserid != BROWSER_ID_RADIAL || !gPlayer[playerid][pLoggedIn]) return 1;
    CefBridge_CloseRadial(playerid);

    if (!strcmp(act, "open_phone", true)) { Phone_OpenUi(playerid); return 1; }
    if (!strcmp(act, "open_inv", true)) { pc_cmd_tas(playerid, ""); return 1; }
    if (!strcmp(act, "open_wardrobe", true)) { Wardrobe_OpenUi(playerid); return 1; }
    if (!strcmp(act, "open_faction", true)) { FactionCef_Open(playerid); return 1; }
    if (!strcmp(act, "open_job", true)) { JobCef_OpenMode(playerid, JOB_UI_DISNAKER, -1); return 1; }
    if (!strcmp(act, "veh_engine", true)) { Veh_ToggleEngine(playerid); return 1; }
    if (!strcmp(act, "veh_lights", true)) { Veh_ToggleLights(playerid); return 1; }
    if (!strcmp(act, "veh_lock", true)) { pc_cmd_sl(playerid, ""); return 1; }
    if (!strcmp(act, "veh_seatbelt", true)) { pc_cmd_seatbelt(playerid, ""); return 1; }
    if (!strcmp(act, "show_id", true)) { Radial_ShowIdToNearby(playerid); return 1; }
    if (!strcmp(act, "toggle_helmet", true)) { Wardrobe_ToggleHelmet(playerid); return 1; }
    if (!strcmp(act, "toggle_weapons", true))
    {
        gPlayer[playerid][pHideWeapons] = !gPlayer[playerid][pHideWeapons];
        Wardrobe_SyncWeaponAttachments(playerid, true);
        Hud_Notify(playerid, "info", "Visual Senjata", gPlayer[playerid][pHideWeapons] ? "Senjata di badan disembunyikan." : "Senjata di badan ditampilkan.", 3500);
        return 1;
    }
    if (!strcmp(act, "stop_anim", true))
    {
        Radial_StopAnim(playerid);
        Hud_SendToast(playerid, "info", "Animasi", "Animasi dihentikan.", 2600);
        return 1;
    }
    return 1;
}

public OnCefRadialEmote(playerid, browserid, emoteIdx)
{
    if (browserid != BROWSER_ID_RADIAL || !gPlayer[playerid][pLoggedIn]) return 1;
    CefBridge_CloseRadial(playerid);
    Radial_PlayEmote(playerid, emoteIdx);
    return 1;
}

CMD:radial(playerid, const params[])
{
    #pragma unused params
    if (!gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pKnockedDown]) return 1;
    Radial_OpenUi(playerid);
    return 1;
}
alias:radial("emotes", "anim", "menu")

CMD:e(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pKnockedDown]) return 1;
    if (params[0] == '\0')
    {
        Radial_OpenUi(playerid);
        return 1;
    }
    if (!strcmp(params, "stop", true) || !strcmp(params, "c", true))
    {
        Radial_StopAnim(playerid);
        Hud_SendToast(playerid, "info", "Emote", "Animasi dihentikan.", 2600);
        return 1;
    }
    for (new i = 0; i < LIFE_EMOTE_COUNT; i++)
    {
        if (!strcmp(params, gEmoteDefs[i][emCmd], true))
        {
            Radial_PlayEmote(playerid, i);
            return 1;
        }
    }
    Hud_Notify(playerid, "info", "Emote", "Emote tidak ditemukan. Ketik /radial atau /e untuk membuka daftar 32 emote CEF.", 4200);
    return 1;
}
alias:e("emote")

CMD:stopanim(playerid, const params[])
{
    #pragma unused params
    if (!gPlayer[playerid][pLoggedIn]) return 1;
    Radial_StopAnim(playerid);
    Hud_SendToast(playerid, "info", "Animasi", "Animasi dihentikan.", 2600);
    return 1;
}
alias:stopanim("sa", "ca")
