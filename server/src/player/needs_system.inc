#if defined _SRC_PLAYER_NEEDS_SYSTEM_INC
    #endinput
#endif
#define _SRC_PLAYER_NEEDS_SYSTEM_INC

stock static Needs_Clamp(value, minVal, maxVal)
{
    if (value < minVal) return minVal;
    if (value > maxVal) return maxVal;
    return value;
}

stock Needs_Adjust(playerid, dHunger, dThirst, dStress)
{
    gPlayer[playerid][pHunger] = Needs_Clamp(gPlayer[playerid][pHunger] + dHunger, 0, 100);
    gPlayer[playerid][pThirst] = Needs_Clamp(gPlayer[playerid][pThirst] + dThirst, 0, 100);
    gPlayer[playerid][pStress] = Needs_Clamp(gPlayer[playerid][pStress] + dStress, 0, 100);
    Hud_SyncPlayer(playerid, false);
}

stock Needs_StopKnockAnimTimer(playerid)
{
    if (gPlayer[playerid][pKnockAnimTimer] != -1)
    {
        KillTimer(gPlayer[playerid][pKnockAnimTimer]);
        gPlayer[playerid][pKnockAnimTimer] = -1;
    }
}

stock Needs_CaptureKnockPos(playerid)
{
    new Float:x, Float:y, Float:z, Float:a;
    GetPlayerPos(playerid, x, y, z);
    GetPlayerFacingAngle(playerid, a);
    new interior = GetPlayerInterior(playerid);
    new vw = GetPlayerVirtualWorld(playerid);

    gPlayer[playerid][pKnockX] = x;
    gPlayer[playerid][pKnockY] = y;
    gPlayer[playerid][pKnockZ] = z;
    gPlayer[playerid][pKnockA] = a;
    gPlayer[playerid][pKnockInt] = interior;
    gPlayer[playerid][pKnockVw] = vw;
    gPlayer[playerid][pHasKnockPos] = true;

    gPlayer[playerid][pPosX] = x;
    gPlayer[playerid][pPosY] = y;
    gPlayer[playerid][pPosZ] = z;
    gPlayer[playerid][pPosA] = a;
    gPlayer[playerid][pInterior] = interior;
    gPlayer[playerid][pVirtualWorld] = vw;
}

stock Needs_ClearKnockPos(playerid)
{
    Needs_StopKnockAnimTimer(playerid);
    gPlayer[playerid][pHasKnockPos] = false;
    gPlayer[playerid][pHasKnockWeapons] = false;
}

stock Needs_CaptureKnockLoadout(playerid)
{
    new activeSkin = GetPlayerSkin(playerid);
    if (activeSkin >= 0)
    {
        gPlayer[playerid][pSkin] = activeSkin;
    }

    for (new s = 0; s < 13; s++)
    {
        GetPlayerWeaponData(playerid, WEAPON_SLOT:s, gKnockWeapons[playerid][s], gKnockAmmo[playerid][s]);
    }
    gPlayer[playerid][pHasKnockWeapons] = true;
}

stock Needs_RestoreKnockWeapons(playerid)
{
    if (!gPlayer[playerid][pHasKnockWeapons])
    {
        return;
    }

    ResetPlayerWeapons(playerid);
    for (new s = 0; s < 13; s++)
    {
        if (gKnockWeapons[playerid][s] != WEAPON_FIST && gKnockAmmo[playerid][s] > 0)
        {
            GivePlayerWeapon(playerid, gKnockWeapons[playerid][s], gKnockAmmo[playerid][s]);
        }
    }
    gPlayer[playerid][pHasKnockWeapons] = false;
}

forward OnKnockAnimReinforce(playerid);
public OnKnockAnimReinforce(playerid)
{
    gPlayer[playerid][pKnockAnimTimer] = -1;
    if (!IsPlayerConnected(playerid) || !gPlayer[playerid][pLoggedIn] || !gPlayer[playerid][pKnockedDown])
    {
        return 1;
    }
    TogglePlayerControllable(playerid, false);
    ApplyAnimation(playerid, "CRACK", "crckdeth2", 4.1, true, false, false, true, 0, SYNC_ALL);
    return 1;
}

stock Needs_SetKnockdown(playerid, bool:knocked, bool:captureNow = true)
{
    gPlayer[playerid][pKnockedDown] = knocked;
    if (knocked)
    {
        if (gPlayer[playerid][pBankOpen])
        {
            Bank_Close(playerid);
        }
        Admin_OnPlayerKnockdown(playerid);
        if (captureNow && !gPlayer[playerid][pHasKnockPos])
        {
            Needs_CaptureKnockPos(playerid);
        }
        gPlayer[playerid][pKnockdownSec] = KNOCKDOWN_RECOVERY_SEC;
        gPlayer[playerid][pHealth] = 15.0;
        SetPlayerHealth(playerid, 15.0);
        TogglePlayerControllable(playerid, false);
        ApplyAnimation(playerid, "CRACK", "crckdeth2", 4.1, true, false, false, true, 0, SYNC_ALL);
        Needs_StopKnockAnimTimer(playerid);
        gPlayer[playerid][pKnockAnimTimer] = SetTimerEx("OnKnockAnimReinforce", 250, false, "i", playerid);
        SendClientMessage(playerid, COLOR_ERROR, "[KESEHATAN] Anda pingsan karena kelelahan atau kelaparan! Tunggu 60 detik lalu ketik /bangun.");
    }
    else
    {
        Needs_ClearKnockPos(playerid);
        gPlayer[playerid][pKnockdownSec] = 0;
        TogglePlayerControllable(playerid, true);
        ClearAnimations(playerid, SYNC_ALL);
    }
    Hud_SyncPlayer(playerid, false);
}

stock Needs_ProcessPlayerMinute(playerid)
{
    if (!gPlayer[playerid][pLoggedIn])
    {
        return;
    }

    gPlayer[playerid][pPlaytimeSec] += 60;
    Payday_ProcessMinute(playerid);

    if (gPlayer[playerid][pKnockedDown])
    {
        if (gPlayer[playerid][pKnockdownSec] > 0)
        {
            gPlayer[playerid][pKnockdownSec] -= 60;
            if (gPlayer[playerid][pKnockdownSec] <= 0)
            {
                gPlayer[playerid][pKnockdownSec] = 0;
                SendClientMessage(playerid, COLOR_INFO, "[KESEHATAN] Kesadaran Anda mulai pulih. Gunakan /bangun untuk berdiri kembali.");
            }
        }
        return;
    }

    // Penurunan normal per menit (lapar -1, haus -2)
    gPlayer[playerid][pHunger] = Needs_Clamp(gPlayer[playerid][pHunger] - 1, 0, 100);
    gPlayer[playerid][pThirst] = Needs_Clamp(gPlayer[playerid][pThirst] - 2, 0, 100);

    // Dampak stres & kelaparan/dehidrasi
    if (gPlayer[playerid][pHunger] <= 15 || gPlayer[playerid][pThirst] <= 15)
    {
        gPlayer[playerid][pStress] = Needs_Clamp(gPlayer[playerid][pStress] + 2, 0, 100);
        SendClientMessage(playerid, COLOR_WARNING, "[KESEHATAN] Anda merasa sangat lapar atau haus. Segera makan/minum lewat /tas.");
    }
    else if (gPlayer[playerid][pHunger] >= 50 && gPlayer[playerid][pThirst] >= 50 && gPlayer[playerid][pStress] > 0)
    {
        gPlayer[playerid][pStress] = Needs_Clamp(gPlayer[playerid][pStress] - 1, 0, 100);
    }

    if (gPlayer[playerid][pHunger] == 0 || gPlayer[playerid][pThirst] == 0)
    {
        new Float:hp;
        GetPlayerHealth(playerid, hp);
        hp -= 4.0;
        if (hp <= 10.0)
        {
            Needs_SetKnockdown(playerid, true);
        }
        else
        {
            SetPlayerHealth(playerid, hp);
        }
    }

    Hud_SyncPlayer(playerid, false);
}

CMD:bangun(playerid, const params[])
{
    #pragma unused params
    if (!gPlayer[playerid][pLoggedIn])
    {
        SendClientMessage(playerid, COLOR_ERROR, "Anda belum masuk ke dalam kota.");
        return 1;
    }
    if (!gPlayer[playerid][pKnockedDown])
    {
        SendClientMessage(playerid, COLOR_INFO, "Anda tidak sedang dalam kondisi pingsan.");
        return 1;
    }
    if (gPlayer[playerid][pKnockdownSec] > 0)
    {
        new msg[96];
        format(msg, sizeof(msg), "[KESEHATAN] Anda masih terlalu lemas. Tunggu sekitar %d detik lagi.", gPlayer[playerid][pKnockdownSec]);
        SendClientMessage(playerid, COLOR_WARNING, msg);
        return 1;
    }

    Needs_SetKnockdown(playerid, false);
    SetPlayerHealth(playerid, 25.0);
    if (gPlayer[playerid][pHunger] < 20) gPlayer[playerid][pHunger] = 20;
    if (gPlayer[playerid][pThirst] < 20) gPlayer[playerid][pThirst] = 20;
    Hud_SyncPlayer(playerid, true);
    SendClientMessage(playerid, COLOR_SUCCESS, "[KESEHATAN] Anda berhasil bangkit kembali. Segera cari makanan dan minuman.");
    return 1;
}
