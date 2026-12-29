#if defined _SRC_PLAYER_DATA_INC
    #endinput
#endif
#define _SRC_PLAYER_DATA_INC

forward Econ_ResetPlayer(playerid);
forward Econ_GetPaydayMinutes(playerid);
forward Admin_ResetPlayer(playerid);
forward Admin_OnCharacterReset(playerid);
forward bool:Admin_IsSpectating(playerid);
forward Admin_GetSaveSnapshotPos(playerid, &Float:x, &Float:y, &Float:z, &Float:a, &interior, &vw);
forward bool:AdminNoClip_IsActive(playerid);
forward AdminNoClip_GetSaveSnapshotPos(playerid, &Float:x, &Float:y, &Float:z, &Float:a, &interior, &vw);

enum E_PLAYER_DATA
{
    pUserId,
    pCharId,
    pAccountName[MAX_PLAYER_NAME + 1],
    pCharName[MAX_PLAYER_NAME + 1],
    bool:pAccountAuthed,
    bool:pLoggedIn,
    bool:pSpawned,
    bool:pAuthPending,
    bool:pCharPending,
    pAdminLevel,
    bool:pAdminHidden,
    pMaxChars,
    bool:pCefInitialized,
    bool:pCefReady,
    bool:pLoadingOpen,
    pLoadingTimer,
    pLoadingStart,
    bool:pLoadingReady,
    bool:pLoginOpen,
    bool:pCharSelectOpen,
    bool:pHudOpen,
    bool:pHudSettingsOpen,
    bool:pInvOpen,
    bool:pCreditsOpen,
    bool:pBankOpen,
    bool:pShopOpen,
    bool:pAdminPanelOpen,
    bool:pTicketOpen,
    bool:pVehicleUiOpen,
    bool:pJobUiOpen,
    bool:pFactionUiOpen,
    bool:pPhoneOpen,
    bool:pWardrobeOpen,
    bool:pRadialOpen,
    bool:pVehCtrlOpen,
    bool:pGarageUiOpen,
    bool:pDocsOpen,
    bool:pBillingOpen,
    bool:pPaydayUiOpen,
    bool:pChatUiOpen,
    bool:pChatUiFocused,
    bool:pOxTargetOpen,
    bool:pOxTargetFocused,
    bool:pPauseMenuOpen,
    bool:pPropertyOpen,
    bool:pModshopOpen,
    bool:pCraftingOpen,
    bool:pMinigameOpen,
    bool:pRadioOpen,
    bool:pNativePauseArmed,
    pNativePauseTick,
    pLastPlayerUpdateTick,
    pLastModalCloseTick,
    bool:pPropertyBlipsHidden,
    pPhoneNumber[16],
    pPhoneUiStyle,
    pHudStyle[16],
    bool:pHideWeapons,
    pJobId,
    pJobExp,
    bool:pHasKtp,
    pFactionId,
    pFactionRank,
    bool:pHasSim,
    bool:pHasHuntLicense,
    bool:pHasBpjs,
    pWantedLevel,
    pGender,
    pBirthdate[16],
    pOrigin[48],
    pSkin,
    pCash,
    pBank,
    pRedMoney,
    pGopayBalance,
    pFamilyId,
    pFamilyRank,
    bool:pHasSkck,
    bool:pHasSks,
    bool:pHasGunlic,
    bool:pAirdropEnabled,
    Float:pHealth,
    Float:pArmour,
    pHunger,
    pThirst,
    pStress,
    bool:pKnockedDown,
    pKnockdownSec,
    bool:pHasKnockPos,
    Float:pKnockX,
    Float:pKnockY,
    Float:pKnockZ,
    Float:pKnockA,
    pKnockInt,
    pKnockVw,
    pKnockAnimTimer,
    bool:pHasKnockWeapons,
    pLevel,
    pPlaytimeSec,
    pLastOocTick,
    Float:pPosX,
    Float:pPosY,
    Float:pPosZ,
    Float:pPosA,
    pInterior,
    pVirtualWorld,
    // Cache HUD untuk change-detection (hanya emit saat berubah)
    pLastHudHp,
    pLastHudAp,
    pLastHudHunger,
    pLastHudThirst,
    pLastHudStress,
    pLastHudCash,
    pLastHudBank,
    bool:pLastHudInVeh,
    pLastHudSpeed,
    pLastHudFuel,
    pLastHudEngine,
    bool:pLastHudSeatbelt,
    bool:pLastHudEngineOn,
    bool:pLastHudLightsOn,
    bool:pLastHudLocked,
    pLastHelpKey[16],
    pLastHelpText[96],
    pLastHudMetaHash[96],
    bool:pHelpTextVisible,
    bool:pProgressActive,
    pMapStyle[16],
    bool:pJobCpActive,
    Float:pJobCpX,
    Float:pJobCpY,
    Float:pJobCpZ,
    pJobCpKind,
    bool:pWpActive,
    Float:pWpX,
    Float:pWpY,
    Float:pWpZ,
    bool:pWpHasPhysicalCp
};

new gPlayer[MAX_PLAYERS][E_PLAYER_DATA];
new WEAPON:gKnockWeapons[MAX_PLAYERS][13];
new gKnockAmmo[MAX_PLAYERS][13];
new gConnectedPlayers[MAX_PLAYERS];
new gConnectedCount = 0;

stock Player_AddConnected(playerid)
{
    for (new idx = 0; idx < gConnectedCount; idx++)
    {
        if (gConnectedPlayers[idx] == playerid)
        {
            return;
        }
    }
    if (gConnectedCount < MAX_PLAYERS)
    {
        gConnectedPlayers[gConnectedCount++] = playerid;
    }
}

stock Player_RemoveConnected(playerid)
{
    for (new idx = 0; idx < gConnectedCount; idx++)
    {
        if (gConnectedPlayers[idx] == playerid)
        {
            gConnectedPlayers[idx] = gConnectedPlayers[--gConnectedCount];
            return;
        }
    }
}

stock Player_ResetCharacterState(playerid)
{
    if (gPlayer[playerid][pKnockAnimTimer] != -1)
    {
        KillTimer(gPlayer[playerid][pKnockAnimTimer]);
        gPlayer[playerid][pKnockAnimTimer] = -1;
    }

    gPlayer[playerid][pCharId] = 0;
    gPlayer[playerid][pCharName][0] = '\0';
    gPlayer[playerid][pLoggedIn] = false;
    gPlayer[playerid][pSpawned] = false;
    gPlayer[playerid][pCharPending] = false;
    gPlayer[playerid][pGender] = 1;
    format(gPlayer[playerid][pBirthdate], 16, "1998-01-01");
    format(gPlayer[playerid][pOrigin], 48, "Los Santos");
    gPlayer[playerid][pSkin] = DEFAULT_SPAWN_SKIN;
    gPlayer[playerid][pCash] = DEFAULT_START_CASH;
    gPlayer[playerid][pBank] = DEFAULT_START_BANK;
    gPlayer[playerid][pRedMoney] = 0;
    gPlayer[playerid][pGopayBalance] = 0;
    gPlayer[playerid][pFamilyId] = 0;
    gPlayer[playerid][pFamilyRank] = 0;
    gPlayer[playerid][pHasSkck] = false;
    gPlayer[playerid][pHasSks] = false;
    gPlayer[playerid][pHasGunlic] = false;
    gPlayer[playerid][pAirdropEnabled] = true;
    gPlayer[playerid][pHealth] = 100.0;
    gPlayer[playerid][pArmour] = 0.0;
    gPlayer[playerid][pHunger] = 100;
    gPlayer[playerid][pThirst] = 100;
    gPlayer[playerid][pStress] = 0;
    gPlayer[playerid][pKnockedDown] = false;
    gPlayer[playerid][pKnockdownSec] = 0;
    gPlayer[playerid][pHasKnockPos] = false;
    gPlayer[playerid][pKnockX] = 0.0;
    gPlayer[playerid][pKnockY] = 0.0;
    gPlayer[playerid][pKnockZ] = 0.0;
    gPlayer[playerid][pKnockA] = 0.0;
    gPlayer[playerid][pKnockInt] = 0;
    gPlayer[playerid][pKnockVw] = 0;
    gPlayer[playerid][pHasKnockWeapons] = false;
    for (new ws = 0; ws < 13; ws++)
    {
        gKnockWeapons[playerid][ws] = WEAPON_FIST;
        gKnockAmmo[playerid][ws] = 0;
    }
    gPlayer[playerid][pLevel] = 1;
    gPlayer[playerid][pJobId] = 0;
    gPlayer[playerid][pJobExp] = 0;
    gPlayer[playerid][pHasKtp] = false;
    gPlayer[playerid][pFactionId] = 0;
    gPlayer[playerid][pFactionRank] = 0;
    gPlayer[playerid][pHasSim] = false;
    gPlayer[playerid][pHasHuntLicense] = false;
    gPlayer[playerid][pHasBpjs] = false;
    gPlayer[playerid][pWantedLevel] = 0;
    gPlayer[playerid][pPhoneNumber][0] = '\0';
    gPlayer[playerid][pPhoneUiStyle] = 0;
    format(gPlayer[playerid][pHudStyle], 16, "classic");
    gPlayer[playerid][pHideWeapons] = false;
    gPlayer[playerid][pPlaytimeSec] = 0;
    gPlayer[playerid][pLastOocTick] = 0;
    gPlayer[playerid][pPosX] = DEFAULT_SPAWN_X;
    gPlayer[playerid][pPosY] = DEFAULT_SPAWN_Y;
    gPlayer[playerid][pPosZ] = DEFAULT_SPAWN_Z;
    gPlayer[playerid][pPosA] = DEFAULT_SPAWN_A;
    gPlayer[playerid][pInterior] = 0;
    gPlayer[playerid][pVirtualWorld] = 0;

    gPlayer[playerid][pLastHudHp] = -1;
    gPlayer[playerid][pLastHudAp] = -1;
    gPlayer[playerid][pLastHudHunger] = -1;
    gPlayer[playerid][pLastHudThirst] = -1;
    gPlayer[playerid][pLastHudStress] = -1;
    gPlayer[playerid][pLastHudCash] = -999999999;
    gPlayer[playerid][pLastHudBank] = -999999999;
    gPlayer[playerid][pLastHudInVeh] = false;
    gPlayer[playerid][pLastHudSpeed] = -1;
    gPlayer[playerid][pLastHudFuel] = -1;
    gPlayer[playerid][pLastHudEngine] = -1;
    gPlayer[playerid][pLastHudSeatbelt] = false;
    gPlayer[playerid][pLastHudEngineOn] = false;
    gPlayer[playerid][pLastHudLightsOn] = false;
    gPlayer[playerid][pLastHudLocked] = false;
    gPlayer[playerid][pLastHelpKey][0] = '\0';
    gPlayer[playerid][pLastHelpText][0] = '\0';
    gPlayer[playerid][pLastHudMetaHash][0] = '\0';
    gPlayer[playerid][pHelpTextVisible] = false;
    gPlayer[playerid][pProgressActive] = false;
    format(gPlayer[playerid][pMapStyle], 16, "postal");
    gPlayer[playerid][pJobCpActive] = false;
    gPlayer[playerid][pJobCpX] = 0.0;
    gPlayer[playerid][pJobCpY] = 0.0;
    gPlayer[playerid][pJobCpZ] = 0.0;
    gPlayer[playerid][pJobCpKind] = 0;
    gPlayer[playerid][pWpActive] = false;
    gPlayer[playerid][pWpX] = 0.0;
    gPlayer[playerid][pWpY] = 0.0;
    gPlayer[playerid][pWpZ] = 0.0;
    gPlayer[playerid][pWpHasPhysicalCp] = false;
    Econ_ResetPlayer(playerid);
    Admin_OnCharacterReset(playerid);
}

new gSessionEpoch[MAX_PLAYERS];

stock Player_ResetData(playerid)
{
    gSessionEpoch[playerid]++;
    gPlayer[playerid][pUserId] = 0;
    gPlayer[playerid][pAccountName][0] = '\0';
    gPlayer[playerid][pAccountAuthed] = false;
    gPlayer[playerid][pAuthPending] = false;
    gPlayer[playerid][pAdminLevel] = 0;
    gPlayer[playerid][pAdminHidden] = false;
    gPlayer[playerid][pMaxChars] = MAX_CHARS_PER_ACCOUNT;
    gPlayer[playerid][pCefInitialized] = false;
    gPlayer[playerid][pCefReady] = false;
    gPlayer[playerid][pLoadingOpen] = false;
    gPlayer[playerid][pLoadingTimer] = -1;
    gPlayer[playerid][pLoadingReady] = false;
    gPlayer[playerid][pLoadingStart] = 0;
    gPlayer[playerid][pLoginOpen] = false;
    gPlayer[playerid][pCharSelectOpen] = false;
    gPlayer[playerid][pHudOpen] = false;
    gPlayer[playerid][pHudSettingsOpen] = false;
    gPlayer[playerid][pInvOpen] = false;
    gPlayer[playerid][pCreditsOpen] = false;
    gPlayer[playerid][pBankOpen] = false;
    gPlayer[playerid][pShopOpen] = false;
    gPlayer[playerid][pAdminPanelOpen] = false;
    gPlayer[playerid][pTicketOpen] = false;
    gPlayer[playerid][pVehicleUiOpen] = false;
    gPlayer[playerid][pJobUiOpen] = false;
    gPlayer[playerid][pFactionUiOpen] = false;
    gPlayer[playerid][pPhoneOpen] = false;
    gPlayer[playerid][pWardrobeOpen] = false;
    gPlayer[playerid][pRadialOpen] = false;
    gPlayer[playerid][pPauseMenuOpen] = false;
    gPlayer[playerid][pPropertyOpen] = false;
    gPlayer[playerid][pModshopOpen] = false;
    gPlayer[playerid][pCraftingOpen] = false;
    gPlayer[playerid][pNativePauseArmed] = false;
    gPlayer[playerid][pNativePauseTick] = 0;
    gPlayer[playerid][pLastPlayerUpdateTick] = 0;
    gPlayer[playerid][pLastModalCloseTick] = 0;

    Player_ResetCharacterState(playerid);
    Admin_ResetPlayer(playerid);
}

stock Player_GetRpName(playerid, dest[], len)
{
    if (gPlayer[playerid][pCharName][0] != '\0')
    {
        format(dest, len, "%s", gPlayer[playerid][pCharName]);
    }
    else
    {
        GetPlayerName(playerid, dest, len);
    }

    for (new i = 0; dest[i] != '\0'; i++)
    {
        if (dest[i] == '_')
        {
            dest[i] = ' ';
        }
    }
}

stock Player_ApplyMoney(playerid)
{
    ResetPlayerMoney(playerid);
    GivePlayerMoney(playerid, gPlayer[playerid][pCash]);
}

stock Player_SpawnCharacter(playerid)
{
    SetSpawnInfo(
        playerid,
        NO_TEAM,
        Ped_Resolve(playerid, gPlayer[playerid][pSkin]),
        gPlayer[playerid][pPosX],
        gPlayer[playerid][pPosY],
        gPlayer[playerid][pPosZ],
        gPlayer[playerid][pPosA],
        WEAPON_FIST, 0,
        WEAPON_FIST, 0,
        WEAPON_FIST, 0
    );
    if (GetPlayerState(playerid) == PLAYER_STATE_SPECTATING)
    {
        TogglePlayerSpectating(playerid, false);
    }
    else
    {
        SpawnPlayer(playerid);
    }
}

stock Player_Save(playerid)
{
    if (!gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pCharId] <= 0 || !Db_IsConnected())
    {
        return 0;
    }

    // Jangan menimpa posisi di DB jika pemain belum benar-benar spawn (kecuali memiliki snapshot knockdown)
    if (!gPlayer[playerid][pSpawned] && !(gPlayer[playerid][pKnockedDown] && gPlayer[playerid][pHasKnockPos]))
    {
        return 0;
    }

    if (Admin_IsSpectating(playerid))
    {
        Admin_GetSaveSnapshotPos(
            playerid,
            gPlayer[playerid][pPosX],
            gPlayer[playerid][pPosY],
            gPlayer[playerid][pPosZ],
            gPlayer[playerid][pPosA],
            gPlayer[playerid][pInterior],
            gPlayer[playerid][pVirtualWorld]
        );
    }
    else if (AdminNoClip_IsActive(playerid))
    {
        AdminNoClip_GetSaveSnapshotPos(
            playerid,
            gPlayer[playerid][pPosX],
            gPlayer[playerid][pPosY],
            gPlayer[playerid][pPosZ],
            gPlayer[playerid][pPosA],
            gPlayer[playerid][pInterior],
            gPlayer[playerid][pVirtualWorld]
        );
    }
    else if (gPlayer[playerid][pKnockedDown] && gPlayer[playerid][pHasKnockPos])
    {
        gPlayer[playerid][pPosX] = gPlayer[playerid][pKnockX];
        gPlayer[playerid][pPosY] = gPlayer[playerid][pKnockY];
        gPlayer[playerid][pPosZ] = gPlayer[playerid][pKnockZ];
        gPlayer[playerid][pPosA] = gPlayer[playerid][pKnockA];
        gPlayer[playerid][pInterior] = gPlayer[playerid][pKnockInt];
        gPlayer[playerid][pVirtualWorld] = gPlayer[playerid][pKnockVw];
    }
    else
    {
        new PLAYER_STATE:st = GetPlayerState(playerid);
        if (st != PLAYER_STATE_NONE && st != PLAYER_STATE_SPECTATING && st != PLAYER_STATE_WASTED)
        {
            new Float:x, Float:y, Float:z, Float:a, Float:hp, Float:ap;
            GetPlayerPos(playerid, x, y, z);
            GetPlayerFacingAngle(playerid, a);
            GetPlayerHealth(playerid, hp);
            GetPlayerArmour(playerid, ap);

            gPlayer[playerid][pPosX] = x;
            gPlayer[playerid][pPosY] = y;
            gPlayer[playerid][pPosZ] = z;
            gPlayer[playerid][pPosA] = a;
            gPlayer[playerid][pHealth] = hp;
            gPlayer[playerid][pArmour] = ap;
            gPlayer[playerid][pInterior] = GetPlayerInterior(playerid);
            gPlayer[playerid][pVirtualWorld] = GetPlayerVirtualWorld(playerid);
        }
    }

    // Catatan ekonomi: cash, bank, dan payday_accrued TIDAK ditulis dari Player_Save
    // agar tidak pernah menimpa transaksi atomik di gEconDbHandle.
    new query[640];
    mysql_format(
        gDbHandle, query, sizeof(query),
        "UPDATE characters SET skin=IF(%d,skin,%d), health=%f, armour=%f, hunger=%d, thirst=%d, stress=%d, knocked_down=%d, level=%d, playtime_sec=%d, payday_minutes=%d, pos_x=%f, pos_y=%f, pos_z=%f, pos_a=%f, interior=%d, virtual_world=%d WHERE id=%d",
        Studio_Saving(playerid), gPlayer[playerid][pSkin],
        gPlayer[playerid][pHealth],
        gPlayer[playerid][pArmour],
        gPlayer[playerid][pHunger],
        gPlayer[playerid][pThirst],
        gPlayer[playerid][pStress],
        gPlayer[playerid][pKnockedDown] ? 1 : 0,
        gPlayer[playerid][pLevel],
        gPlayer[playerid][pPlaytimeSec],
        Econ_GetPaydayMinutes(playerid),
        gPlayer[playerid][pPosX],
        gPlayer[playerid][pPosY],
        gPlayer[playerid][pPosZ],
        gPlayer[playerid][pPosA],
        gPlayer[playerid][pInterior],
        gPlayer[playerid][pVirtualWorld],
        gPlayer[playerid][pCharId]
    );
    mysql_tquery(gDbHandle, query);
    return 1;
}
