#if defined _SRC_LIFESTYLE_RADIAL_INC
    #endinput
#endif
#define _SRC_LIFESTYLE_RADIAL_INC

// Sistem Radial Menu (F1 / /radial), Panel Kelola Kendaraan (Khusus di dalam Kendaraan)
// & Panel 32 Emote/Animasi RP (F3 / /e / /emotes) — BROWSER_ID_RADIAL = 1015

forward OnCefRadialUiReady(playerid, browserid);
forward OnCefRadialClose(playerid, browserid);
forward OnCefRadialAction(playerid, browserid, const act[]);
forward OnCefRadialEmote(playerid, browserid, emoteIdx);

stock bool:Radial_OpenUi(playerid, openMode = 0)
{
    if (!gPlayer[playerid][pLoggedIn] || !gPlayer[playerid][pCefReady] || gPlayer[playerid][pKnockedDown]) return false;
    gLifePlayer[playerid][lpRadialOpenMode] = (openMode == 1) ? 1 : 0;
    Lifestyle_CloseCompetingModals(playerid, BROWSER_ID_RADIAL);
    if (gPlayer[playerid][pRadialOpen])
    {
        Radial_SendState(playerid);
        return true;
    }
    return (CefBridge_OpenRadial(playerid) != 0);
}

public bool:Radial_ToggleHotkey(playerid, openMode)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS || !IsPlayerConnected(playerid) || !gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pKnockedDown])
    {
        return false;
    }
    new targetMode = (openMode == 1) ? 1 : 0;
    if (gPlayer[playerid][pRadialOpen])
    {
        if (gLifePlayer[playerid][lpRadialOpenMode] == targetMode)
        {
            CefBridge_CloseRadial(playerid);
            return true;
        }
        gLifePlayer[playerid][lpRadialOpenMode] = targetMode;
        Radial_SendState(playerid);
        return true;
    }
    return Radial_OpenUi(playerid, targetMode);
}

stock Radial_SendState(playerid)
{
    if (!IsPlayerConnected(playerid) || !gPlayer[playerid][pRadialOpen]) return;
    // Warm each library once before the first selection, without playing a pose.
    if (gLifePlayer[playerid][lpRadialOpenMode] == 1 && !gLifePlayer[playerid][lpEmoteLibsLoaded])
    {
        for (new i = 0; i < LIFE_EMOTE_COUNT; i++)
        {
            if (gEmoteDefs[i][emSpecial]) continue;
            new j = 0;
            while (j < i && strcmp(gEmoteDefs[i][emLib], gEmoteDefs[j][emLib], true) != 0) j++;
            if (j == i) ApplyAnimation(playerid, gEmoteDefs[i][emLib], " ", 0.0, false, false, false, false, 0, SYNC_NONE);
        }
        gLifePlayer[playerid][lpEmoteLibsLoaded] = true;
    }
    new bool:inVeh = IsPlayerInAnyVehicle(playerid);
    new bool:isDriver = (GetPlayerState(playerid) == PLAYER_STATE_DRIVER);
    new bool:engineOn = false, bool:lightsOn = false, bool:seatbeltOn = false, bool:locked = false, bool:bootOpen = false;
    new vehName[49] = "", escVeh[64] = "";

    if (inVeh)
    {
        new vid = GetPlayerVehicleID(playerid);
        if (vid > 0 && vid < MAX_VEHICLES && IsValidVehicle(vid))
        {
            Veh_GetModelName(GetVehicleModel(vid), vehName, sizeof(vehName));
            Lifestyle_EscapeJson(vehName, escVeh, sizeof(escVeh));
            engineOn = Veh_IsEngineOn(vid);
            lightsOn = Veh_AreLightsOn(vid);
            locked = Veh_IsLocked(vid);
            bootOpen = Veh_IsBootOpen(vid);
        }
        seatbeltOn = Veh_HasSeatbelt(playerid);
    }

    new payload[640];
    format(payload, sizeof(payload),
        "{\"openMode\":\"%s\",\"inVehicle\":%s,\"isDriver\":%s,\"vehName\":\"%s\"," \
        "\"engineOn\":%s,\"lightsOn\":%s,\"seatbeltOn\":%s,\"helmetOn\":%s,\"locked\":%s,\"bootOpen\":%s," \
        "\"hasFaction\":%s,\"hasJob\":%s,\"hideWeapons\":%s}",
        (gLifePlayer[playerid][lpRadialOpenMode] == 1) ? "emotes" : "radial",
        inVeh ? "true" : "false",
        isDriver ? "true" : "false",
        escVeh,
        engineOn ? "true" : "false",
        lightsOn ? "true" : "false",
        seatbeltOn ? "true" : "false",
        gLifePlayer[playerid][lpHelmetOn] ? "true" : "false",
        locked ? "true" : "false",
        bootOpen ? "true" : "false",
        (gPlayer[playerid][pFactionId] > 0) ? "true" : "false",
        (gPlayer[playerid][pJobId] > 0) ? "true" : "false",
        gPlayer[playerid][pHideWeapons] ? "true" : "false");
    CEF_EmitEvent(playerid, BROWSER_ID_RADIAL, "radial:state", CEF_STR(payload));
}

stock Radial_StopAnim(playerid)
{
    if (!IsPlayerConnected(playerid) || gPlayer[playerid][pKnockedDown] || gFactionPlayer[playerid][fpCuffed]) return;
    gLifePlayer[playerid][lpActiveEmoteIdx] = -1;
    gLifePlayer[playerid][lpActiveEmoteTick] = 0;
    CallLocalFunction("OxTarget_StopCarryPublic", "i", playerid);
    SetPlayerSpecialAction(playerid, SPECIAL_ACTION_NONE);
    ClearAnimations(playerid, SYNC_ALL);
}

stock Radial_GetActiveEmoteIdx(playerid)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS || !IsPlayerConnected(playerid)) return -1;
    new idx = gLifePlayer[playerid][lpActiveEmoteIdx];
    if (idx < 0 || idx >= LIFE_EMOTE_COUNT) return -1;
    if (GetPlayerState(playerid) != PLAYER_STATE_ONFOOT || gPlayer[playerid][pKnockedDown])
    {
        gLifePlayer[playerid][lpActiveEmoteIdx] = -1;
        return -1;
    }

    if (gEmoteDefs[idx][emSpecial] == 1)
    {
        if (GetPlayerSpecialAction(playerid) != SPECIAL_ACTION_HANDSUP)
        {
            if (GetTickCount() - gLifePlayer[playerid][lpActiveEmoteTick] > 1500)
            {
                gLifePlayer[playerid][lpActiveEmoteIdx] = -1;
                return -1;
            }
        }
        return idx;
    }

    new animIdx = GetPlayerAnimationIndex(playerid);
    if (animIdx <= 0)
    {
        if (GetTickCount() - gLifePlayer[playerid][lpActiveEmoteTick] > 1500)
        {
            gLifePlayer[playerid][lpActiveEmoteIdx] = -1;
            return -1;
        }
        return idx;
    }

    new lib[32], name[32];
    GetAnimationName(animIdx, lib, sizeof(lib), name, sizeof(name));
    if (strcmp(lib, gEmoteDefs[idx][emLib], true) != 0)
    {
        if (GetTickCount() - gLifePlayer[playerid][lpActiveEmoteTick] > 1500)
        {
            gLifePlayer[playerid][lpActiveEmoteIdx] = -1;
            return -1;
        }
    }
    return idx;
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
        if (GetPlayerSpecialAction(playerid) == SPECIAL_ACTION_HANDSUP)
            SetPlayerSpecialAction(playerid, SPECIAL_ACTION_NONE);
        ApplyAnimation(playerid, gEmoteDefs[idx][emLib], gEmoteDefs[idx][emName], 4.1,
            gEmoteDefs[idx][emLoop], false, false, gEmoteDefs[idx][emFreeze], 0, SYNC_ALL);
    }
    gLifePlayer[playerid][lpActiveEmoteIdx] = idx;
    gLifePlayer[playerid][lpActiveEmoteTick] = GetTickCount();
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

forward Docs_OpenUi(playerid);
forward Billing_OpenUi(playerid);
forward VehCtrl_OpenUi(playerid);

public OnCefRadialAction(playerid, browserid, const act[])
{
    if (browserid != BROWSER_ID_RADIAL || !gPlayer[playerid][pLoggedIn]) return 1;

    CefBridge_CloseRadial(playerid);

    if (!strcmp(act, "open_docs", true))
    {
        Docs_OpenUi(playerid);
        return 1;
    }
    if (!strcmp(act, "reload_skin", true))
    {
        if (GetPlayerState(playerid) == PLAYER_STATE_ONFOOT && !gPlayer[playerid][pKnockedDown] && !gFactionPlayer[playerid][fpCuffed])
        {
            ClearAnimations(playerid, SYNC_ALL);
            SetPlayerSpecialAction(playerid, SPECIAL_ACTION_NONE);
            SetPlayerSkin(playerid, Ped_Resolve(playerid, gPlayer[playerid][pSkin]));
            Wardrobe_ApplyPlayerToys(playerid);
            Wardrobe_SyncWeaponAttachments(playerid, true);
            Hud_SendToast(playerid, "success", "Reload Skin", "Skin, animasi, dan aksesoris karakter berhasil dimuat ulang.", 3000);
        }
        else
        {
            Hud_Notify(playerid, "warning", "Reload Skin", "Hanya dapat memuat ulang skin saat berjalan kaki dalam kondisi normal.", 3200);
        }
        return 1;
    }
    if (!strcmp(act, "open_billing", true))
    {
        Billing_OpenUi(playerid);
        return 1;
    }
    if (!strcmp(act, "toggle_blips", true))
    {
        gPlayer[playerid][pPropertyBlipsHidden] = !gPlayer[playerid][pPropertyBlipsHidden];
        Streamer_ToggleItemUpdate(playerid, STREAMER_TYPE_MAP_ICON, !gPlayer[playerid][pPropertyBlipsHidden]);
        Streamer_Update(playerid);
        Hud_SendToast(playerid, "info", "Property Blips",
            gPlayer[playerid][pPropertyBlipsHidden] ? "Ikon properti & lokasi di peta disembunyikan." : "Ikon properti & lokasi di peta ditampilkan kembali.", 3000);
        return 1;
    }
    if (!strcmp(act, "open_vehctrl", true))
    {
        VehCtrl_OpenUi(playerid);
        return 1;
    }
    if (!strcmp(act, "open_faction", true))
    {
        FactionCef_Open(playerid);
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
    if (!gPlayer[playerid][pRadialOpen] || gLifePlayer[playerid][lpRadialOpenMode] != 1) return 1;
    if (emoteIdx < 0 || emoteIdx >= LIFE_EMOTE_COUNT) return 1;
    CefBridge_CloseRadial(playerid);
    Radial_PlayEmote(playerid, emoteIdx);
    return 1;
}

CMD:radial(playerid, const params[])
{
    #pragma unused params
    if (!gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pKnockedDown]) return 1;
    Radial_OpenUi(playerid, 0);
    return 1;
}
alias:radial("menu")

CMD:emotes(playerid, const params[])
{
    #pragma unused params
    if (!gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pKnockedDown]) return 1;
    Radial_OpenUi(playerid, 1);
    return 1;
}
alias:emotes("anim")

CMD:e(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pKnockedDown]) return 1;
    if (params[0] == '\0')
    {
        Radial_OpenUi(playerid, 1);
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
    Hud_Notify(playerid, "info", "Emote", "Emote tidak ditemukan. Tekan F3 atau ketik /e untuk membuka daftar 32 emote CEF.", 4200);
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
