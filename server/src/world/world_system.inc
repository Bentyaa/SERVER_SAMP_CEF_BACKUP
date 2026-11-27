#if defined _SRC_WORLD_SYSTEM_INC
    #endinput
#endif
#define _SRC_WORLD_SYSTEM_INC

// Koordinator Akses & Elemen Dunia Mapping (Langkah 1):
//   - Menyatukan world_doors (21), world_gates_buttons (5+21), world_tolls (10),
//     world_props (7 actors + 23 labels + 15 map icons), dan world_dokter.
//   - Menyediakan hook bersih ke main.pwn tanpa YSI\y_hooks.

#include "world/world_doors.inc"
#include "world/world_gates_buttons.inc"
#include "world/world_tolls.inc"
#include "world/world_props.inc"
#include "world/world_dokter.inc"

stock World_InitAll()
{
    WorldDoors_InitState();
    WorldGatesButtons_InitState();
    WorldTolls_InitState();
    WorldProps_InitState();
    WorldDokter_Init();

    WorldDoors_LoadFromDb();
    WorldGatesButtons_LoadFromDb();
    WorldTolls_LoadFromDb();
    WorldProps_LoadFromDb();
}

stock World_DestroyAll()
{
    WorldDoors_DestroyAll();
    WorldGatesButtons_DestroyAll();
    WorldTolls_DestroyAll();
    WorldProps_DestroyAll();
    WorldDokter_DestroyAll();
}

stock World_ResetPlayer(playerid)
{
    WorldDoors_ResetPlayer(playerid);
    WorldDokter_CleanupPlayer(playerid);
}

stock World_OnPlayerKeyStateChange(playerid, KEY:newkeys, KEY:oldkeys)
{
    if (!gPlayer[playerid][pLoggedIn] || !gPlayer[playerid][pSpawned])
    {
        return 1;
    }

    // F / ENTER (on-foot): prioritaskan tombol keypad (1.8m), lalu pintu teleport (2.2m)
    if ((newkeys & KEY_SECONDARY_ATTACK) && !(oldkeys & KEY_SECONDARY_ATTACK))
    {
        if (GetPlayerState(playerid) == PLAYER_STATE_ONFOOT)
        {
            if (WorldButtons_TryPressNearest(playerid, true))
            {
                return 1;
            }
            if (WorldDoors_TryInteract(playerid, true))
            {
                return 1;
            }
        }
    }

    // Klakson / H (driver): prioritaskan gerbang tol (10m), lalu gerbang dinamis (9m)
    if ((newkeys & KEY_CROUCH) && !(oldkeys & KEY_CROUCH))
    {
        if (GetPlayerState(playerid) == PLAYER_STATE_DRIVER)
        {
            if (WorldTolls_TryPayNearest(playerid, true))
            {
                return 1;
            }
            if (WorldGates_TryToggleNearest(playerid, true))
            {
                return 1;
            }
        }
    }
    return 1;
}

CMD:worldstats(playerid, const params[])
{
    #pragma unused params
    if (!gPlayer[playerid][pLoggedIn]) return 1;
    if (!Admin_HasActionPerm(playerid, ACT_OPEN_PANEL))
    {
        Admin_LogAuthDenied(playerid, "cmd:worldstats");
        Hud_Notify(playerid, "error", "Akses Ditolak", "Perintah /worldstats minimal Helper (Level 1).", 3500);
        return 1;
    }
    new msg[192];
    format(msg, sizeof(msg),
        "Pintu: %d | Gerbang: %d | Tombol: %d | Tol: %d | NPC: %d | Label: %d | Ikon: %d",
        gWorldDoorCount, gWorldGateCount, gWorldButtonCount, gWorldTollCount,
        gWorldActorCount, gWorldLabelCount, gWorldMapIconCount);
    Hud_Notify(playerid, "info", "Status Akses Dunia Mapping", msg, 6500);
    return 1;
}
