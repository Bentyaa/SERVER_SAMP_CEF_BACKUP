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

stock Lifestyle_ResetPlayer(playerid)
{
    gLifePlayer[playerid][lpSessionSeq]++;
    gLifePlayer[playerid][lpTxBusy] = false;
    gLifePlayer[playerid][lpLastActionTick] = 0;
    gLifePlayer[playerid][lpLastPostTick] = 0;
    gLifePlayer[playerid][lpEditToySlot] = -1;
    gLifePlayer[playerid][lpHelmetOn] = false;
    gLifePlayer[playerid][lpPendInt1] = 0;
    gLifePlayer[playerid][lpPendInt2] = 0;
    gLifePlayer[playerid][lpPendStr][0] = '\0';
    gLifePlayer[playerid][lpCallState] = LIFE_CALL_IDLE;
    gLifePlayer[playerid][lpCallPeerPid] = INVALID_PLAYER_ID;
    gLifePlayer[playerid][lpCallPeerNumber][0] = '\0';
    gLifePlayer[playerid][lpCallPeerName][0] = '\0';
    gLifePlayer[playerid][lpLastHeldWeapon] = WEAPON_FIST;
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

stock bool:Lifestyle_OnKeyStateChange(playerid, KEY:newkeys, KEY:oldkeys)
{
    if (!gPlayer[playerid][pLoggedIn] || !gPlayer[playerid][pSpawned] || gPlayer[playerid][pKnockedDown] || gFactionPlayer[playerid][fpCuffed])
    {
        return false;
    }

    // ALT di Toko Baju / Toko Aksesoris -> buka Wardrobe & Fashion CEF
    if ((newkeys & KEY_WALK) && !(oldkeys & KEY_WALK) && GetPlayerState(playerid) == PLAYER_STATE_ONFOOT)
    {
        if (Wardrobe_IsNearAnyShop(playerid))
        {
            Wardrobe_OpenUi(playerid);
            return true;
        }
    }

    // Tombol N (KEY_NO) -> buka Radial Menu & Emotes CEF (kecuali sedang ada modal CEF lain terbuka)
    if ((newkeys & KEY_NO) && !(oldkeys & KEY_NO))
    {
        if (!gPlayer[playerid][pAdminPanelOpen] && !gPlayer[playerid][pInvOpen] && !gPlayer[playerid][pBankOpen]
            && !gPlayer[playerid][pShopOpen] && !gPlayer[playerid][pVehicleUiOpen] && !gPlayer[playerid][pJobUiOpen]
            && !gPlayer[playerid][pFactionUiOpen] && !gPlayer[playerid][pPhoneOpen] && !gPlayer[playerid][pWardrobeOpen])
        {
            if (gPlayer[playerid][pRadialOpen]) CefBridge_CloseRadial(playerid);
            else Radial_OpenUi(playerid);
            return true;
        }
    }
    return false;
}
