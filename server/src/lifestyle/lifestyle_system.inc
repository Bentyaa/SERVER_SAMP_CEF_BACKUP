#if defined _SRC_LIFESTYLE_SYSTEM_INC
    #endinput
#endif
#define _SRC_LIFESTYLE_SYSTEM_INC

// Koordinator Fase M7: Smartphone CEF, Wardrobe/16 Custom Skin 0.3.DL/Toys/Weapon Attach, & Radial Menu/Emotes.
// Invarian: 0 SendClientMessage, 0 %s SQL, 0 mysql_query sinkron, 0 gettime() DB, uang via Econ_*.

#include "lifestyle/lifestyle_config.inc"
#include "lifestyle/lifestyle_wardrobe.inc"
#include "lifestyle/lifestyle_phone.inc"
#include "lifestyle/lifestyle_radial.inc"
#include "lifestyle/doc_system.inc"

stock Lifestyle_ResetPlayer(playerid)
{
    gLifePlayer[playerid][lpSessionSeq]++;
    gLifePlayer[playerid][lpTxBusy] = false;
    gLifePlayer[playerid][lpLastActionTick] = 0;
    gLifePlayer[playerid][lpLastPostTick] = 0;
    gLifePlayer[playerid][lpEditToySlot] = -1;
    gLifePlayer[playerid][lpHelmetOn] = false;
    gLifePlayer[playerid][lpRadialOpenMode] = 0;
    gLifePlayer[playerid][lpEmoteLibsLoaded] = false;
    gLifePlayer[playerid][lpPendInt1] = 0;
    gLifePlayer[playerid][lpPendInt2] = 0;
    gLifePlayer[playerid][lpPendStr][0] = '\0';
    gLifePlayer[playerid][lpCallState] = LIFE_CALL_IDLE;
    gLifePlayer[playerid][lpCallPeerPid] = INVALID_PLAYER_ID;
    gLifePlayer[playerid][lpCallPeerNumber][0] = '\0';
    gLifePlayer[playerid][lpCallPeerName][0] = '\0';
    gLifePlayer[playerid][lpLastHeldWeapon] = WEAPON_FIST;
    gLifePlayer[playerid][lpActiveEmoteIdx] = -1;
    gLifePlayer[playerid][lpActiveEmoteTick] = 0;
    gPhoneAirdrop[playerid][adPending] = false;
    Wardrobe_ResetPlayerToys(playerid);
}

stock Lifestyle_InitAll()
{
    Wardrobe_RegisterCustomSkins();
    Wardrobe_InitHandles();
    for (new i = 0; i < MAX_PLAYERS; i++)
    {
        Lifestyle_ResetPlayer(i);
    }
    Wardrobe_LoadShopsFromDb();
}

stock Lifestyle_DestroyAll()
{
    Wardrobe_DestroyAll();
}

stock Lifestyle_OnPlayerConnect(playerid)
{
    Lifestyle_ResetPlayer(playerid);
}

stock Lifestyle_OnPlayerDisconnect(playerid)
{
    Phone_EndCall(playerid, true);
    CefBridge_ClosePhone(playerid);
    CefBridge_CloseWardrobe(playerid);
    CefBridge_CloseRadial(playerid);
    Lifestyle_ResetPlayer(playerid);
}

public Lifestyle_OnCharLoaded(playerid)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS || !IsPlayerConnected(playerid)) return 0;
    Wardrobe_LoadPlayerToys(playerid);
    return 1;
}

stock Lifestyle_OnPlayerSpawn(playerid)
{
    Wardrobe_ApplyPlayerToys(playerid);
    if (gLifePlayer[playerid][lpHelmetOn])
    {
        SetPlayerAttachedObject(playerid, 9, 18645, 2, 0.07, 0.01, 0.0, 0.0, 0.0, 0.0, 1.0, 1.0, 1.0);
    }
    Wardrobe_SyncWeaponAttachments(playerid, true);
}

stock Lifestyle_OnPlayerDeath(playerid)
{
    Phone_EndCall(playerid, true);
    CefBridge_ClosePhone(playerid);
    CefBridge_CloseWardrobe(playerid);
    CefBridge_CloseRadial(playerid);
    gLifePlayer[playerid][lpActiveEmoteIdx] = -1;
    gLifePlayer[playerid][lpActiveEmoteTick] = 0;
}

public Lifestyle_OnSecondTick()
{
    for (new idx = 0; idx < gConnectedCount; idx++)
    {
        new p = gConnectedPlayers[idx];
        if (IsPlayerConnected(p) && gPlayer[p][pLoggedIn] && gPlayer[p][pSpawned])
        {
            Wardrobe_SyncWeaponAttachments(p, false);
        }
    }
    return 1;
}

forward Lifestyle_WardrobeHotkey(playerid);
public Lifestyle_WardrobeHotkey(playerid)
{
    if (!IsPlayerConnected(playerid) || !gPlayer[playerid][pLoggedIn] || !gPlayer[playerid][pSpawned]
        || gPlayer[playerid][pKnockedDown] || gFactionPlayer[playerid][fpCuffed])
    {
        return 0;
    }
    if (GetPlayerState(playerid) != PLAYER_STATE_ONFOOT) return 0;
    if (!Wardrobe_IsNearAnyShop(playerid)) return 0;

    Wardrobe_OpenUi(playerid);
    return 1;
}

stock bool:Lifestyle_OnKeyStateChange(playerid, KEY:newkeys, KEY:oldkeys)
{
    #pragma unused playerid, newkeys, oldkeys
    // Akses Toko Baju / Toko Aksesoris telah dipindahkan dari ALT + RMB ke tombol E (0x45 -> Lifestyle_WardrobeHotkey)
    return false;
}
