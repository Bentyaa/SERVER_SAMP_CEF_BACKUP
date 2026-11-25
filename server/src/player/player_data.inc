#if defined _SRC_PLAYER_DATA_INC
    #endinput
#endif
#define _SRC_PLAYER_DATA_INC

enum E_PLAYER_DATA
{
    pUserId,
    pCharId,
    pAccountName[MAX_PLAYER_NAME + 1],
    pCharName[MAX_PLAYER_NAME + 1],
    bool:pAccountAuthed,
    bool:pLoggedIn,
    bool:pAuthPending,
    bool:pCharPending,
    pAdminLevel,
    pMaxChars,
    bool:pCefInitialized,
    bool:pCefReady,
    bool:pLoadingOpen,
    pLoadingTimer,
    bool:pLoginOpen,
    bool:pCharSelectOpen,
    bool:pHudOpen,
    bool:pHudSettingsOpen,
    bool:pInvOpen,
    bool:pCreditsOpen,
    pGender,
    pBirthdate[16],
    pOrigin[48],
    pSkin,
    pCash,
    pBank,
    Float:pHealth,
    Float:pArmour,
    pHunger,
    pThirst,
    pStress,
    bool:pKnockedDown,
    pKnockdownSec,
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
    pLastHudSpeed
};

new gPlayer[MAX_PLAYERS][E_PLAYER_DATA];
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
    gPlayer[playerid][pCharId] = 0;
    gPlayer[playerid][pCharName][0] = '\0';
    gPlayer[playerid][pLoggedIn] = false;
    gPlayer[playerid][pCharPending] = false;
    gPlayer[playerid][pGender] = 1;
    format(gPlayer[playerid][pBirthdate], 16, "1998-01-01");
    format(gPlayer[playerid][pOrigin], 48, "Los Santos");
    gPlayer[playerid][pSkin] = DEFAULT_SPAWN_SKIN;
    gPlayer[playerid][pCash] = DEFAULT_START_CASH;
    gPlayer[playerid][pBank] = DEFAULT_START_BANK;
    gPlayer[playerid][pHealth] = 100.0;
    gPlayer[playerid][pArmour] = 0.0;
    gPlayer[playerid][pHunger] = 100;
    gPlayer[playerid][pThirst] = 100;
    gPlayer[playerid][pStress] = 0;
    gPlayer[playerid][pKnockedDown] = false;
    gPlayer[playerid][pKnockdownSec] = 0;
    gPlayer[playerid][pLevel] = 1;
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
}

stock Player_ResetData(playerid)
{
    gPlayer[playerid][pUserId] = 0;
    gPlayer[playerid][pAccountName][0] = '\0';
    gPlayer[playerid][pAccountAuthed] = false;
    gPlayer[playerid][pAuthPending] = false;
    gPlayer[playerid][pAdminLevel] = 0;
    gPlayer[playerid][pMaxChars] = MAX_CHARS_PER_ACCOUNT;
    gPlayer[playerid][pCefInitialized] = false;
    gPlayer[playerid][pCefReady] = false;
    gPlayer[playerid][pLoadingOpen] = false;
    gPlayer[playerid][pLoadingTimer] = -1;
    gPlayer[playerid][pLoginOpen] = false;
    gPlayer[playerid][pCharSelectOpen] = false;
    gPlayer[playerid][pHudOpen] = false;
    gPlayer[playerid][pHudSettingsOpen] = false;
    gPlayer[playerid][pInvOpen] = false;
    gPlayer[playerid][pCreditsOpen] = false;

    Player_ResetCharacterState(playerid);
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
        gPlayer[playerid][pSkin],
        gPlayer[playerid][pPosX],
        gPlayer[playerid][pPosY],
        gPlayer[playerid][pPosZ],
        gPlayer[playerid][pPosA],
        WEAPON_FIST, 0,
        WEAPON_FIST, 0,
        WEAPON_FIST, 0
    );
    SpawnPlayer(playerid);
}

stock Player_Save(playerid)
{
    if (!gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pCharId] <= 0 || !Db_IsConnected())
    {
        return 0;
    }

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

    new query[640];
    mysql_format(
        gDbHandle, query, sizeof(query),
        "UPDATE characters SET skin=%d, cash=%d, bank=%d, health=%f, armour=%f, hunger=%d, thirst=%d, stress=%d, knocked_down=%d, level=%d, playtime_sec=%d, pos_x=%f, pos_y=%f, pos_z=%f, pos_a=%f, interior=%d, virtual_world=%d WHERE id=%d",
        gPlayer[playerid][pSkin],
        gPlayer[playerid][pCash],
        gPlayer[playerid][pBank],
        gPlayer[playerid][pHealth],
        gPlayer[playerid][pArmour],
        gPlayer[playerid][pHunger],
        gPlayer[playerid][pThirst],
        gPlayer[playerid][pStress],
        gPlayer[playerid][pKnockedDown] ? 1 : 0,
        gPlayer[playerid][pLevel],
        gPlayer[playerid][pPlaytimeSec],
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
