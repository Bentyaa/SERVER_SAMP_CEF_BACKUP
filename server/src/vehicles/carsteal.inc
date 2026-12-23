#if defined _SRC_VEHICLES_CARSTEAL_INC
    #endinput
#endif
#define _SRC_VEHICLES_CARSTEAL_INC

// Sistem Kriminal Car Steal (Fase 2B — Lokasi Mapping Chop-Shop Las Venturas)
// - Memanfaatkan mapping `// Carstealing` yang sudah ada di `mapping.pwn` (931.33, 2066.61, 10.82).
// - Interaksi NPC Broker & bobol kendaraan 100% melalui `ox_target` + `/carsteal`, `/csinfo` (0 kerucut merah).
// - Progress Bar CEF universal (bobol kunci 8 detik & bongkar setor 6 detik) + Dual-Channel GPS kuning otomatis (`Minimap_SetJobCheckpoint`).
// - Dispatch peringatan real-time ke SAPD on-duty + imbalan atomik via `Econ_Credit` + cooldown anti-farming (0 gettime()).

#define CARSTEAL_NPC_SKIN           115
#define CARSTEAL_NPC_X              931.3300
#define CARSTEAL_NPC_Y              2066.6100
#define CARSTEAL_NPC_Z              10.8200
#define CARSTEAL_NPC_A              0.0000

#define CARSTEAL_DROPOFF_X          933.1342
#define CARSTEAL_DROPOFF_Y          2079.3425
#define CARSTEAL_DROPOFF_Z          10.5437

#define CARSTEAL_ITEM_LOCKPICK      94  // Kunci T (Lockpick) dari 015_items_catalog_expansion.sql
#define CARSTEAL_LOCKPICK_PRICE     1000
#define CARSTEAL_PLAYER_CD_SEC      900 // 15 menit cooldown per pemain
#define CARSTEAL_MISSION_TIME_SEC   1200 // 20 menit batas kontrak

enum E_CARSTEAL_TARGET
{
    cstModel,
    cstReward,
    cstZoneName[36],
    Float:cstX,
    Float:cstY,
    Float:cstZ,
    Float:cstA
};

static const gCarStealTargets[4][E_CARSTEAL_TARGET] =
{
    { 560, 3500, "Ocean Docks LS",     2640.1260, -2228.1013, 16.0020,  89.8542 }, // Sultan
    { 559, 4500, "El Quebrados",      -1473.6002,  2626.9861, 55.5413, 358.9156 }, // Jester
    { 415, 5500, "Ocean Flats SF",    -2524.3005,   305.7137, 27.6205,  69.5191 }, // Cheetah
    { 541, 6500, "Angel Pine",        -2202.3462, -2338.8181, 30.2633,  54.6390 }  // Bullet
};

enum E_CARSTEAL_PLAYER
{
    bool:csActive,
    csStage,        // 0=none, 1=menuju & bobol mobil, 2=bawa ke chop-shop, 3=sedang setor
    csTargetIdx,
    csVehId,
    csTimeLeftSec,
    csCooldownSec,
    bool:csBuyBusy
};

static gCarSteal[MAX_PLAYERS][E_CARSTEAL_PLAYER];
static STREAMER_TAG_ACTOR:gCarStealNpc = STREAMER_TAG_ACTOR:INVALID_STREAMER_ID;
static STREAMER_TAG_3D_TEXT_LABEL:gCarStealNpcLabel = STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID;

forward OnCarStealLockpickDone(playerid, vid, unusedArg);
forward OnCarStealLockpickConsumed(charId, playerid, ok, vid);
forward OnCarStealDropoffDone(playerid, vid, unusedArg);
forward OnCarStealBuyLockpickPaid(charId, playerid, bool:ok, unusedArg);

stock CarSteal_InitAll()
{
    for (new p = 0; p < MAX_PLAYERS; p++)
    {
        CarSteal_ResetPlayer(p, false);
    }

    gCarStealNpc = CreateDynamicActor(
        CARSTEAL_NPC_SKIN,
        CARSTEAL_NPC_X, CARSTEAL_NPC_Y, CARSTEAL_NPC_Z, CARSTEAL_NPC_A,
        true, 100.0, 0, 0, -1, 45.0
    );
    gCarStealNpcLabel = CreateDynamic3DTextLabel(
        "{EF4444}BROKER CAR STEAL\n{F8FAFC}Pasar Gelap Kendaraan\n{CBD5E1}Tahan ALT dan klik kanan pada broker atau /carsteal",
        0xF8FAFCFF,
        CARSTEAL_NPC_X, CARSTEAL_NPC_Y, CARSTEAL_NPC_Z + 1.05,
        12.0, INVALID_PLAYER_ID, INVALID_VEHICLE_ID, 0, 0, 0
    );
}

stock CarSteal_DestroyAll()
{
    for (new p = 0; p < MAX_PLAYERS; p++)
    {
        CarSteal_ResetPlayer(p, true);
    }
    if (gCarStealNpc != STREAMER_TAG_ACTOR:INVALID_STREAMER_ID)
    {
        DestroyDynamicActor(gCarStealNpc);
        gCarStealNpc = STREAMER_TAG_ACTOR:INVALID_STREAMER_ID;
    }
    if (gCarStealNpcLabel != STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID)
    {
        DestroyDynamic3DTextLabel(gCarStealNpcLabel);
        gCarStealNpcLabel = STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID;
    }
}

stock CarSteal_ResetPlayer(playerid, bool:destroyVeh = true)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS) return;
    if (destroyVeh)
    {
        new vid = gCarSteal[playerid][csVehId];
        if (vid > 0 && vid < MAX_VEHICLES && IsValidVehicle(vid))
        {
            DestroyVehicle(vid);
            Veh_ClearRuntime(vid);
        }
    }
    gCarSteal[playerid][csActive] = false;
    gCarSteal[playerid][csStage] = 0;
    gCarSteal[playerid][csTargetIdx] = -1;
    gCarSteal[playerid][csVehId] = INVALID_VEHICLE_ID;
    gCarSteal[playerid][csTimeLeftSec] = 0;
    gCarSteal[playerid][csBuyBusy] = false;
}

stock CarSteal_OnPlayerConnect(playerid)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS) return;
    CarSteal_ResetPlayer(playerid, false);
    gCarSteal[playerid][csCooldownSec] = 0;
}

stock CarSteal_OnPlayerDisconnect(playerid)
{
    CarSteal_ResetPlayer(playerid, true);
}

stock CarSteal_CancelMission(playerid, const reason[])
{
    if (!gCarSteal[playerid][csActive]) return;
    Robbery_Cancel(playerid, ROBBERY_VEHICLE);
    CarSteal_ResetPlayer(playerid, true);
    if (IsPlayerConnected(playerid))
    {
        Minimap_DisablePlayerCheckpoint(playerid);
        Hud_Notify(playerid, "warning", "Kontrak Car Steal Batal", reason, 5000);
    }
}

public CarSteal_OnVehicleDestroyed(vehicleid)
{
    for (new idx = 0; idx < gConnectedCount; idx++)
    {
        new p = gConnectedPlayers[idx];
        if (IsPlayerConnected(p) && gCarSteal[p][csActive] && gCarSteal[p][csVehId] == vehicleid)
        {
            gCarSteal[p][csVehId] = INVALID_VEHICLE_ID;
            CarSteal_CancelMission(p, "Kendaraan target hancur sebelum berhasil disetor!");
            return 1;
        }
    }
    return 0;
}

stock bool:CarSteal_IsNearBroker(playerid, Float:range = 4.8)
{
    if (GetPlayerInterior(playerid) != 0 || GetPlayerVirtualWorld(playerid) != 0) return false;
    return IsPlayerInRangeOfPoint(playerid, range, CARSTEAL_NPC_X, CARSTEAL_NPC_Y, CARSTEAL_NPC_Z);
}

stock bool:CarSteal_IsTargetVehicleForPlayer(playerid, vid)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS || vid <= 0 || vid >= MAX_VEHICLES) return false;
    return (gCarSteal[playerid][csActive] && gCarSteal[playerid][csStage] == 1 && gCarSteal[playerid][csVehId] == vid);
}

stock bool:CarSteal_BuyLockpick(playerid)
{
    if (!gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pKnockedDown]) return false;
    if (!CarSteal_IsNearBroker(playerid, 5.5))
    {
        Hud_Notify(playerid, "warning", "Pasar Gelap", "Datangi Broker Car Steal untuk membeli Kunci T (Lockpick).", 3800);
        return false;
    }
    if (gCarSteal[playerid][csBuyBusy] || Inv_IsTxBusy(playerid))
    {
        Hud_Notify(playerid, "warning", "Pasar Gelap", "Transaksi sebelumnya masih diproses.", 3500);
        return false;
    }
    if (gPlayer[playerid][pCash] < CARSTEAL_LOCKPICK_PRICE)
    {
        new msg[96];
        format(msg, sizeof(msg), "Uang tunai tidak cukup (butuh $%d untuk 1x Kunci T).", CARSTEAL_LOCKPICK_PRICE);
        Hud_Notify(playerid, "error", "Pasar Gelap", msg, 3800);
        return false;
    }
    if (Inv_PickBestSlotForItem(playerid, CARSTEAL_ITEM_LOCKPICK, 1) == -1)
    {
        Hud_Notify(playerid, "error", "Tas Penuh", "Tidak ada slot kosong di tas Anda untuk Kunci T.", 3800);
        return false;
    }

    gCarSteal[playerid][csBuyBusy] = true;
    if (!Econ_Charge(playerid, ECON_WALLET_CASH, CARSTEAL_LOCKPICK_PRICE, "carsteal_tool", "Broker Car Steal",
        "Beli 1x Kunci T (Lockpick)", "OnCarStealBuyLockpickPaid", 0))
    {
        gCarSteal[playerid][csBuyBusy] = false;
        Hud_Notify(playerid, "error", "Pasar Gelap", "Gagal memulai transaksi pembelian Kunci T.", 3800);
        return false;
    }
    return true;
}

public OnCarStealBuyLockpickPaid(charId, playerid, bool:ok, unusedArg)
{
    #pragma unused charId, unusedArg
    if (playerid == INVALID_PLAYER_ID || !IsPlayerConnected(playerid)) return 1;
    gCarSteal[playerid][csBuyBusy] = false;
    if (!ok)
    {
        Hud_Notify(playerid, "error", "Pasar Gelap", "Pembayaran gagal (uang tunai tidak cukup).", 3800);
        return 1;
    }
    Inv_JobGrantItem(playerid, CARSTEAL_ITEM_LOCKPICK, 1, "Beli Kunci T di Broker Car Steal");
    Hud_Notify(playerid, "success", "Pasar Gelap", "Anda membeli 1x Kunci T (Lockpick) seharga $1.000.", 4000);
    return 1;
}

stock bool:CarSteal_StartContract(playerid)
{
    if (!gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pKnockedDown]) return false;
    if (!CarSteal_IsNearBroker(playerid, 5.5))
    {
        Hud_Notify(playerid, "warning", "Car Steal", "Datangi Broker Car Steal di gudang pasar gelap Las Venturas untuk mengambil kontrak.", 4500);
        return false;
    }
    if (gFactionPlayer[playerid][fpDuty] && (gPlayer[playerid][pFactionId] == FACTION_SAPD || gPlayer[playerid][pFactionId] == FACTION_EMS))
    {
        Hud_Notify(playerid, "error", "Car Steal", "Petugas instansi resmi on-duty dilarang mengambil kontrak pencurian kendaraan!", 4500);
        return false;
    }
    if (gCarSteal[playerid][csActive])
    {
        Hud_Notify(playerid, "warning", "Car Steal", "Anda sudah memiliki kontrak Car Steal aktif. Ketik /csinfo untuk detail.", 4200);
        return false;
    }
    if (gCarSteal[playerid][csCooldownSec] > 0)
    {
        new msg[112];
        format(msg, sizeof(msg), "Tunggu %d menit %d detik sebelum mengambil kontrak Car Steal berikutnya.",
            gCarSteal[playerid][csCooldownSec] / 60, gCarSteal[playerid][csCooldownSec] % 60);
        Hud_Notify(playerid, "warning", "Cooldown Car Steal", msg, 4200);
        return false;
    }
    if (Inv_CountItem(playerid, CARSTEAL_ITEM_LOCKPICK) < 1)
    {
        Hud_Notify(playerid, "warning", "Alat Dibutuhkan",
            "Anda butuh minimal 1x Kunci T (Lockpick)! Beli lewat Broker (ALT + RMB) atau rakit di Meja Crafting.", 5000);
        return false;
    }

    new tIdx = random(4);
    new model = gCarStealTargets[tIdx][cstModel];
    new vid = CreateVehicle(
        model,
        gCarStealTargets[tIdx][cstX], gCarStealTargets[tIdx][cstY], gCarStealTargets[tIdx][cstZ] + 0.35, gCarStealTargets[tIdx][cstA],
        126, 1, -1, false
    );
    if (vid == INVALID_VEHICLE_ID || vid <= 0 || vid >= MAX_VEHICLES)
    {
        Hud_Notify(playerid, "error", "Car Steal", "Gagal menyiapkan kendaraan target (batas slot kendaraan server).", 4000);
        return false;
    }

    LinkVehicleToInterior(vid, 0);
    SetVehicleVirtualWorld(vid, 0);
    SetVehicleNumberPlate(vid, "TARGET");

    Veh_ClearRuntime(vid);
    gVehRuntime[vid][vrActive] = true;
    Veh_TrackActive(vid);
    gVehRuntime[vid][vrType] = VEH_TYPE_JOB;
    gVehRuntime[vid][vrOwnerCharId] = gPlayer[playerid][pCharId];
    gVehRuntime[vid][vrOwnerPid] = playerid;
    gVehRuntime[vid][vrModel] = model;
    format(gVehRuntime[vid][vrPlate], 17, "TARGET");
    gVehRuntime[vid][vrColor1] = 126;
    gVehRuntime[vid][vrColor2] = 1;
    gVehRuntime[vid][vrFuel] = 100;
    gVehRuntime[vid][vrEngine] = false;
    gVehRuntime[vid][vrLights] = false;
    gVehRuntime[vid][vrLocked] = true;
    gVehRuntime[vid][vrCarStealOwnerPid] = playerid;
    Veh_ApplyParams(vid);

    gCarSteal[playerid][csActive] = true;
    gCarSteal[playerid][csStage] = 1;
    gCarSteal[playerid][csTargetIdx] = tIdx;
    gCarSteal[playerid][csVehId] = vid;
    gCarSteal[playerid][csTimeLeftSec] = CARSTEAL_MISSION_TIME_SEC;

    Minimap_SetJobCheckpoint(playerid, gCarStealTargets[tIdx][cstX], gCarStealTargets[tIdx][cstY], gCarStealTargets[tIdx][cstZ], 5.5);

    new vName[49], msg[192];
    Veh_GetModelName(model, vName, sizeof(vName));
    format(msg, sizeof(msg), "Kontrak dimulai! Cari %s (Pink/Putih) di %s (ikuti rute GPS kuning), bobol dengan ALT + RMB + Kunci T! Imbalan: $%d.",
        vName, gCarStealTargets[tIdx][cstZoneName], gCarStealTargets[tIdx][cstReward]);
    Hud_Notify(playerid, "success", "Kontrak Car Steal", msg, 7000);
    return true;
}

public bool:CarSteal_ValidRobberyTarget(playerid, vid)
{
    if (!CarSteal_IsTargetVehicleForPlayer(playerid, vid) || !IsValidVehicle(vid)
        || GetPlayerInterior(playerid) != 0 || GetPlayerVirtualWorld(playerid) != GetVehicleVirtualWorld(vid)) return false;
    new Float:x, Float:y, Float:z;
    GetPlayerPos(playerid, x, y, z);
    return GetVehicleDistanceFromPoint(vid, x, y, z) <= 6.5;
}

stock bool:CarSteal_StartLockpick(playerid, vid)
{
    if (!CarSteal_IsTargetVehicleForPlayer(playerid, vid))
    {
        Hud_Notify(playerid, "warning", "Car Steal", "Ini bukan kendaraan target kontrak Car Steal Anda.", 3800);
        return false;
    }
    if (IsPlayerInAnyVehicle(playerid))
    {
        Hud_Notify(playerid, "warning", "Car Steal", "Turun terlebih dahulu untuk membobol pintu kendaraan.", 3600);
        return false;
    }
    if (ProgressBar_IsActive(playerid) || Inv_IsTxBusy(playerid) || gFactionPlayer[playerid][fpCrimeAct] != CRIME_ACT_NONE)
    {
        Hud_Notify(playerid, "warning", "Car Steal", "Selesaikan aksi Anda sebelumnya terlebih dahulu.", 3500);
        return false;
    }
    if (Inv_FindSlotWithItem(playerid, CARSTEAL_ITEM_LOCKPICK, 1) == -1)
    {
        Hud_Notify(playerid, "error", "Kunci T Hilang", "Anda membutuhkan 1x Kunci T (Lockpick) untuk membobol kendaraan ini.", 4200);
        return false;
    }

    if (!CarSteal_ValidRobberyTarget(playerid, vid) || !Robbery_Open(playerid, ROBBERY_VEHICLE, vid))
    {
        Hud_Notify(playerid, "warning", "Car Steal", "Dekati target dan pastikan CEF siap serta aktivitas lain selesai.", 3800);
        return false;
    }
    return true;
}

stock CarSteal_StartLockpickWork(playerid, vid)
{
    if (!CarSteal_ValidRobberyTarget(playerid, vid) || ProgressBar_IsActive(playerid) || Inv_IsTxBusy(playerid)) return;
    ApplyAnimation(playerid, "BOMBER", "BOM_Plant", 4.1, true, false, false, false, 0, SYNC_ALL);
    ProgressBar_Start(playerid, "Membobol Kunci Kendaraan (Kunci T)...", 8000, "OnCarStealLockpickDone", vid, 0, true);
}

public OnCarStealLockpickDone(playerid, vid, unusedArg)
{
    #pragma unused unusedArg
    if (!IsPlayerConnected(playerid) || gPlayer[playerid][pKnockedDown]
        || gFactionPlayer[playerid][fpCuffed] || GetPlayerState(playerid) != PLAYER_STATE_ONFOOT) return 1;
    ClearAnimations(playerid, SYNC_ALL);

    if (!CarSteal_IsTargetVehicleForPlayer(playerid, vid) || !IsValidVehicle(vid))
    {
        Hud_Notify(playerid, "warning", "Car Steal", "Kendaraan target sudah tidak tersedia.", 3800);
        return 1;
    }
    if (!CarSteal_ValidRobberyTarget(playerid, vid))
    {
        Hud_Notify(playerid, "warning", "Car Steal", "Anda terlalu jauh dari kendaraan saat membobol kunci.", 3800);
        return 1;
    }

    new slot = Inv_FindSlotWithItem(playerid, CARSTEAL_ITEM_LOCKPICK, 1);
    if (slot == -1)
    {
        Hud_Notify(playerid, "error", "Car Steal", "Kunci T tidak ditemukan di tas Anda.", 3800);
        return 1;
    }
    Inv_JobConsumeItem(playerid, slot, CARSTEAL_ITEM_LOCKPICK, 1, "Membobol kendaraan Car Steal", "OnCarStealLockpickConsumed", vid);
    return 1;
}

public OnCarStealLockpickConsumed(charId, playerid, ok, vid)
{
    #pragma unused charId
    if (playerid == INVALID_PLAYER_ID || !IsPlayerConnected(playerid)) return 1;
    if (!ok || !CarSteal_IsTargetVehicleForPlayer(playerid, vid) || !IsValidVehicle(vid))
    {
        Hud_Notify(playerid, "error", "Car Steal", "Gagal membobol kunci kendaraan.", 3800);
        return 1;
    }

    gCarSteal[playerid][csStage] = 2;
    gVehRuntime[vid][vrLocked] = false;
    gVehRuntime[vid][vrEngine] = true;
    Veh_ApplyParams(vid);
    PlayerPlaySound(playerid, 1145, 0.0, 0.0, 0.0);

    // Rute Dual-Channel GPS kuning otomatis ke titik setor Chop-Shop
    Minimap_SetJobCheckpoint(playerid, CARSTEAL_DROPOFF_X, CARSTEAL_DROPOFF_Y, CARSTEAL_DROPOFF_Z, 5.5);

    new tIdx = gCarSteal[playerid][csTargetIdx];
    new vName[49], pdAlert[192];
    Veh_GetModelName(gVehRuntime[vid][vrModel], vName, sizeof(vName));

    Hud_Notify(playerid, "success", "Kunci Terbobol!",
        "Alarm berbunyi & SAPD telah menerima laporan! Bawa kendaraan ke titik setor Pasar Gelap (rute GPS kuning).", 6500);

    new zName[36];
    if (tIdx >= 0 && tIdx < 4) format(zName, sizeof(zName), "%s", gCarStealTargets[tIdx][cstZoneName]);
    else format(zName, sizeof(zName), "San Andreas");
    format(pdAlert, sizeof(pdAlert), "Pencurian %s (Pink/Putih) terdeteksi di area %s! Pelaku bergerak melarikan diri.",
        vName, zName);
    Faction_Broadcast(FACTION_SAPD, "danger", "LAPORAN CAR STEAL", pdAlert, true, true);
    FactionCore_AddDispatch911(playerid, pdAlert);
    return 1;
}

stock CarSteal_TriggerDropoff(playerid)
{
    if (!gCarSteal[playerid][csActive] || gCarSteal[playerid][csStage] != 2) return;
    new vid = gCarSteal[playerid][csVehId];
    if (GetPlayerState(playerid) != PLAYER_STATE_DRIVER || GetPlayerVehicleID(playerid) != vid) return;
    if (ProgressBar_IsActive(playerid)) return;

    gCarSteal[playerid][csStage] = 3;
    gVehRuntime[vid][vrEngine] = false;
    Veh_ApplyParams(vid);
    TogglePlayerControllable(playerid, false);
    ProgressBar_Start(playerid, "Menyetor & Membongkar Kendaraan Curian...", 6000, "OnCarStealDropoffDone", vid, 0, false);
}

public OnCarStealDropoffDone(playerid, vid, unusedArg)
{
    #pragma unused unusedArg
    if (!IsPlayerConnected(playerid)) return 1;
    if (!gPlayer[playerid][pKnockedDown]) TogglePlayerControllable(playerid, !gAdminState[playerid][asFrozen]);

    if (!gCarSteal[playerid][csActive] || gCarSteal[playerid][csVehId] != vid) return 1;

    new tIdx = gCarSteal[playerid][csTargetIdx];
    new reward = (tIdx >= 0 && tIdx < 4) ? gCarStealTargets[tIdx][cstReward] : 3500;
    new vName[49] = "Kendaraan";
    if (vid > 0 && vid < MAX_VEHICLES && gVehRuntime[vid][vrActive])
    {
        Veh_GetModelName(gVehRuntime[vid][vrModel], vName, sizeof(vName));
    }

    if (IsPlayerInVehicle(playerid, vid)) RemovePlayerFromVehicle(playerid);
    CarSteal_ResetPlayer(playerid, true);
    Minimap_DisablePlayerCheckpoint(playerid);
    gCarSteal[playerid][csCooldownSec] = CARSTEAL_PLAYER_CD_SEC;

    new reason[96], msg[160];
    format(reason, sizeof(reason), "Imbalan Setor Car Steal (%s)", vName);
    Econ_Credit(playerid, ECON_WALLET_CASH, reward, "carsteal_payout", "Broker Car Steal", reason);
    Db_AuditLog("crime", "carsteal_complete", gPlayer[playerid][pUserId], gPlayer[playerid][pCharId], 0, 0, reason);

    format(msg, sizeof(msg), "Setoran Car Steal (%s) berhasil! Anda menerima imbalan tunai $%d.", vName, reward);
    Hud_Notify(playerid, "success", "Car Steal Selesai", msg, 6000);
    return 1;
}

stock CarSteal_OnEnterCheckpoint(playerid)
{
    if (!gCarSteal[playerid][csActive] || gCarSteal[playerid][csStage] != 2) return 0;
    if (IsPlayerInRangeOfPoint(playerid, 6.5, CARSTEAL_DROPOFF_X, CARSTEAL_DROPOFF_Y, CARSTEAL_DROPOFF_Z))
    {
        CarSteal_TriggerDropoff(playerid);
        return 1;
    }
    return 0;
}

forward CarSteal_OnSecondTick();
public CarSteal_OnSecondTick()
{
    for (new idx = 0; idx < gConnectedCount; idx++)
    {
        new p = gConnectedPlayers[idx];
        if (!IsPlayerConnected(p) || !gPlayer[p][pLoggedIn]) continue;

        if (gCarSteal[p][csCooldownSec] > 0)
        {
            gCarSteal[p][csCooldownSec]--;
        }
        if (gCarSteal[p][csActive])
        {
            gCarSteal[p][csTimeLeftSec]--;
            if (gCarSteal[p][csTimeLeftSec] <= 0)
            {
                CarSteal_CancelMission(p, "Waktu kontrak Car Steal habis!");
                continue;
            }
            // Cek kedekatan otomatis di bay setor bila checkpoint dilewati cepat
            if (gCarSteal[p][csStage] == 2 && GetPlayerState(p) == PLAYER_STATE_DRIVER
                && GetPlayerVehicleID(p) == gCarSteal[p][csVehId]
                && IsPlayerInRangeOfPoint(p, 5.8, CARSTEAL_DROPOFF_X, CARSTEAL_DROPOFF_Y, CARSTEAL_DROPOFF_Z))
            {
                CarSteal_TriggerDropoff(p);
            }
        }
    }
    return 1;
}

stock CarSteal_ShowInfo(playerid)
{
    if (!gCarSteal[playerid][csActive])
    {
        if (gCarSteal[playerid][csCooldownSec] > 0)
        {
            new msg[128];
            format(msg, sizeof(msg), "Tidak ada kontrak aktif. Cooldown Car Steal: %d menit %d detik.",
                gCarSteal[playerid][csCooldownSec] / 60, gCarSteal[playerid][csCooldownSec] % 60);
            Hud_Notify(playerid, "info", "Info Car Steal", msg, 4500);
        }
        else
        {
            Hud_Notify(playerid, "info", "Info Car Steal", "Tidak ada kontrak aktif. Temui Broker Pasar Gelap Las Venturas untuk mengambil kontrak.", 4500);
        }
        return;
    }

    new tIdx = gCarSteal[playerid][csTargetIdx];
    new vName[49];
    Veh_GetModelName((tIdx >= 0 && tIdx < 4) ? gCarStealTargets[tIdx][cstModel] : 560, vName, sizeof(vName));
    new msg[192];
    new zName[36];
    if (tIdx >= 0 && tIdx < 4) format(zName, sizeof(zName), "%s", gCarStealTargets[tIdx][cstZoneName]);
    else format(zName, sizeof(zName), "-");
    format(msg, sizeof(msg), "Target: %s di %s | Tahap: %s | Sisa Waktu: %02d:%02d | Imbalan: $%d.",
        vName,
        zName,
        (gCarSteal[playerid][csStage] == 1) ? "Bobol Kunci (ALT + RMB)" : "Setor ke Pasar Gelap",
        gCarSteal[playerid][csTimeLeftSec] / 60, gCarSteal[playerid][csTimeLeftSec] % 60,
        (tIdx >= 0 && tIdx < 4) ? gCarStealTargets[tIdx][cstReward] : 3500);
    Hud_Notify(playerid, "info", "Kontrak Car Steal Aktif", msg, 6000);
}

// =========================================================================
// Perintah: /carsteal, /csinfo, /gotocarsteal
// =========================================================================
CMD:carsteal(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pKnockedDown]) return 1;
    if (!strcmp(params, "batal", true) || !strcmp(params, "cancel", true))
    {
        if (!gCarSteal[playerid][csActive])
        {
            Hud_Notify(playerid, "info", "Car Steal", "Anda tidak sedang menjalankan kontrak Car Steal.", 3500);
            return 1;
        }
        CarSteal_CancelMission(playerid, "Kontrak Car Steal dibatalkan oleh Anda.");
        return 1;
    }
    CarSteal_StartContract(playerid);
    return 1;
}
alias:carsteal("cs")

CMD:csinfo(playerid, const params[])
{
    #pragma unused params
    if (!gPlayer[playerid][pLoggedIn]) return 1;
    CarSteal_ShowInfo(playerid);
    return 1;
}

CMD:gotocarsteal(playerid, const params[])
{
    #pragma unused params
    if (!gPlayer[playerid][pLoggedIn]) return 1;
    if (!Admin_HasActionPerm(playerid, ACT_GOTO))
    {
        Admin_LogAuthDenied(playerid, "cmd:gotocarsteal");
        Hud_Notify(playerid, "error", "Akses Ditolak", "Minimal Helper (Level 1).", 3500);
        return 1;
    }
    AdminWorld_SaveBackPos(playerid);
    SetPlayerInterior(playerid, 0);
    SetPlayerVirtualWorld(playerid, 0);
    SetPlayerPos(playerid, CARSTEAL_NPC_X, CARSTEAL_NPC_Y + 2.2, CARSTEAL_NPC_Z + 0.5);
    Hud_Notify(playerid, "success", "Teleport", "Berpindah ke Markas Chop-Shop Car Steal LV.", 3500);
    return 1;
}
