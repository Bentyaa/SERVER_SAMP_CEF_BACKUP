#if defined _SRC_VEHICLES_SYSTEM_INC
    #endinput
#endif
#define _SRC_VEHICLES_SYSTEM_INC

// Koordinator Sistem Kendaraan Lengkap (Langkah 2 — Fase M3):
//   - Menyatukan veh_config, veh_core, veh_world_points, veh_cef.
//   - Hook bersih ke main.pwn, char_system.inc, hud_system.inc, storage_system.inc, admin_world.inc.

#include "vehicles/veh_config.inc"
#include "vehicles/veh_core.inc"
#include "vehicles/veh_world_points.inc"
#include "vehicles/veh_cef.inc"

stock Veh_InitAll()
{
    for (new v = 0; v < MAX_VEHICLES; v++)
    {
        Veh_ClearRuntime(v);
    }
    for (new i = 0; i < MAX_PLAYERS; i++)
    {
        gVehPlayer[i][vpGpsTimer] = -1;
        Veh_ResetPlayerCache(i);
    }
    VehWorld_LoadAllFromDb();
}

stock Veh_DestroyAll()
{
    for (new v = 1; v < MAX_VEHICLES; v++)
    {
        if (gVehRuntime[v][vrActive] && IsValidVehicle(v))
        {
            if (gVehRuntime[v][vrType] == VEH_TYPE_OWNED)
            {
                Veh_SaveOwnedRuntime(v, false);
            }
            DestroyVehicle(v);
        }
        Veh_ClearRuntime(v);
    }
    VehWorld_DestroyAll();
}

stock Veh_OnPlayerConnect(playerid)
{
    Veh_ResetPlayerCache(playerid);
}

stock Veh_OnPlayerDisconnect(playerid)
{
    CefBridge_CloseVehicle(playerid);
    Veh_DespawnPlayerVehicles(playerid, true);
    Veh_ResetPlayerCache(playerid);
}

forward Veh_OnCharLoaded(playerid);
public Veh_OnCharLoaded(playerid)
{
    Veh_DespawnPlayerVehicles(playerid, false);
    Veh_ResetPlayerCache(playerid);
    Veh_LoadPlayerOwned(playerid);
    return 1;
}

forward Veh_OnSecondTick();
public Veh_OnSecondTick()
{
    VehWorld_FuelAndRentalSecondTick();
    return 1;
}

stock Veh_OnVehicleDeath(vehicleid, killerid)
{
    #pragma unused killerid
    Veh_HandleVehicleDeath(vehicleid);
}

stock Veh_OnPlayerStateChange(playerid, PLAYER_STATE:newstate, PLAYER_STATE:oldstate)
{
    if (newstate == PLAYER_STATE_DRIVER || newstate == PLAYER_STATE_PASSENGER)
    {
        gVehPlayer[playerid][vpSeatbelt] = false;
        new vid = GetPlayerVehicleID(playerid);
        if (vid > 0 && vid < MAX_VEHICLES && gVehRuntime[vid][vrActive])
        {
            if (newstate == PLAYER_STATE_DRIVER && !gVehRuntime[vid][vrEngine] && !Veh_IsBicycle(gVehRuntime[vid][vrModel]))
            {
                Hud_Notify(playerid, "info", "Kendaraan", "Tekan tombol 2 atau ketik /en untuk menyalakan mesin. Gunakan /seatbelt.", 4200);
            }
            if (gVehRuntime[vid][vrType] == VEH_TYPE_RENTAL && gVehRuntime[vid][vrOwnerCharId] == gPlayer[playerid][pCharId])
            {
                new m = gVehRuntime[vid][vrRentalSecLeft] / 60;
                new s = gVehRuntime[vid][vrRentalSecLeft] % 60;
                new rMsg[96];
                format(rMsg, sizeof(rMsg), "Sisa waktu sewa kendaraan rental: %d menit %d detik.", m, s);
                Hud_Notify(playerid, "info", "Rental Kendaraan", rMsg, 4000);
            }
        }
        Hud_SyncPlayer(playerid, true);
    }
    else if (oldstate == PLAYER_STATE_DRIVER || oldstate == PLAYER_STATE_PASSENGER)
    {
        gVehPlayer[playerid][vpSeatbelt] = false;
        Hud_SyncPlayer(playerid, true);
    }
}

stock bool:Veh_OnKeyStateChange(playerid, KEY:newkeys, KEY:oldkeys)
{
    if (!gPlayer[playerid][pLoggedIn] || !gPlayer[playerid][pSpawned] || gPlayer[playerid][pKnockedDown])
    {
        return false;
    }

    // Driver: tombol 2 (KEY_SUBMISSION) menyalakan/mematikan mesin
    if ((newkeys & KEY_SUBMISSION) && !(oldkeys & KEY_SUBMISSION))
    {
        if (GetPlayerState(playerid) == PLAYER_STATE_DRIVER)
        {
            Veh_ToggleEngine(playerid);
            return true;
        }
    }

    // Driver: klakson H (KEY_CROUCH) di titik Garasi Umum untuk simpan kendaraan cepat
    if ((newkeys & KEY_CROUCH) && !(oldkeys & KEY_CROUCH))
    {
        if (GetPlayerState(playerid) == PLAYER_STATE_DRIVER)
        {
            new gIdx = VehWorld_FindNearestGarage(playerid, 5.5);
            if (gIdx != -1)
            {
                VehWorld_StoreInGarage(playerid, gIdx, 0, false);
                return true;
            }
        }
    }

    // On-foot: tombol ALT (KEY_WALK) untuk interaksi Showroom / Garasi / Rental / Asuransi / SPBU
    if ((newkeys & KEY_WALK) && !(oldkeys & KEY_WALK))
    {
        if (GetPlayerState(playerid) == PLAYER_STATE_ONFOOT)
        {
            if (VehWorld_IsNearShowroom(playerid, 3.8))
            {
                VehCef_OpenMode(playerid, VEH_UI_SHOWROOM, -1);
                return true;
            }
            new gIdx = VehWorld_FindNearestGarage(playerid, 3.8);
            if (gIdx != -1)
            {
                VehCef_OpenMode(playerid, VEH_UI_GARAGE, gIdx);
                return true;
            }
            new rIdx = VehWorld_FindNearestRental(playerid, 3.5);
            if (rIdx != -1)
            {
                VehCef_OpenMode(playerid, VEH_UI_RENTAL, rIdx);
                return true;
            }
            new iIdx = VehWorld_FindNearestInsurance(playerid, 3.5);
            if (iIdx != -1)
            {
                VehCef_OpenMode(playerid, VEH_UI_INSURANCE, iIdx);
                return true;
            }
            if (VehWorld_FindNearestSpbu(playerid) != -1)
            {
                VehWorld_StartRefuel(playerid, 0);
                return true;
            }
        }
    }
    return false;
}

// =========================================================================
// Perintah Pemain: /myv, /showroom, /garasi, /isibensin, /rental, /asuransi
// =========================================================================
CMD:myv(playerid, const params[])
{
    #pragma unused params
    if (!gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pKnockedDown]) return 1;
    VehCef_OpenMode(playerid, VEH_UI_MYV, -1);
    return 1;
}
alias:myv("kendaraan", "v", "mv")

CMD:showroom(playerid, const params[])
{
    #pragma unused params
    if (!gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pKnockedDown]) return 1;
    if (!VehWorld_IsNearShowroom(playerid, 6.0))
    {
        Hud_Notify(playerid, "warning", "Showroom", "Datangi meja Showroom Kota Impian (ikon mobil di selatan Temple) untuk membeli kendaraan.", 4200);
        return 1;
    }
    VehCef_OpenMode(playerid, VEH_UI_SHOWROOM, -1);
    return 1;
}
alias:showroom("dealer")

CMD:garasi(playerid, const params[])
{
    #pragma unused params
    if (!gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pKnockedDown]) return 1;
    new gIdx = VehWorld_FindNearestGarage(playerid, 5.5);
    if (gIdx == -1)
    {
        Hud_Notify(playerid, "warning", "Garasi Kota", "Anda harus berada di dekat titik Garasi Umum (36 titik tersebar di peta).", 4000);
        return 1;
    }
    if (GetPlayerState(playerid) == PLAYER_STATE_DRIVER)
    {
        VehWorld_StoreInGarage(playerid, gIdx, 0, false);
        return 1;
    }
    VehCef_OpenMode(playerid, VEH_UI_GARAGE, gIdx);
    return 1;
}
alias:garasi("garage", "garkot")

CMD:isibensin(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pKnockedDown]) return 1;
    new liters = 0;
    sscanf(params, "I(0)", liters);
    if (liters < 0) liters = 0;
    if (liters > 100) liters = 100;
    VehWorld_StartRefuel(playerid, liters);
    return 1;
}
alias:isibensin("refuel", "bensin", "spbu")

CMD:rental(playerid, const params[])
{
    #pragma unused params
    if (!gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pKnockedDown]) return 1;
    new rIdx = VehWorld_FindNearestRental(playerid, 4.5);
    if (rIdx == -1)
    {
        Hud_Notify(playerid, "warning", "Rental", "Datangi titik Rental Kendaraan di Bandara LS untuk menyewa transportasi.", 4000);
        return 1;
    }
    VehCef_OpenMode(playerid, VEH_UI_RENTAL, rIdx);
    return 1;
}
alias:rental("sewa")

CMD:asuransi(playerid, const params[])
{
    #pragma unused params
    if (!gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pKnockedDown]) return 1;
    new iIdx = VehWorld_FindNearestInsurance(playerid, 4.5);
    if (iIdx == -1)
    {
        Hud_Notify(playerid, "warning", "Asuransi", "Datangi Kantor Asuransi Kendaraan LS atau LV untuk menebus kendaraan rusak.", 4000);
        return 1;
    }
    VehCef_OpenMode(playerid, VEH_UI_INSURANCE, iIdx);
    return 1;
}
alias:asuransi("insur", "klaim")

// =========================================================================
// Perintah Admin Kendaraan: /veh, /gotogarasi, /gotoshowroom, /gotospbu, /gotorental, /gotoasuransi, /vehstats
// =========================================================================
CMD:veh(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn]) return 1;
    if (!Admin_HasActionPerm(playerid, ACT_VEH_FIX_DEL))
    {
        Admin_LogAuthDenied(playerid, "cmd:veh");
        Hud_Notify(playerid, "error", "Spawn Kendaraan", "Perintah /veh khusus Moderator (Level 2+).", 4000);
        return 1;
    }
    new modelId, c1 = 1, c2 = 1;
    if (sscanf(params, "dI(1)I(1)", modelId, c1, c2) || modelId < 400 || modelId > 611)
    {
        Hud_Notify(playerid, "info", "Penggunaan", "/veh [model 400-611] [warna1] [warna2] (contoh: /veh 560 1 1)", 4200);
        return 1;
    }
    if (!Admin_CheckRateLimit(playerid, ADMIN_RL_ACTION, "veh_spawn")) return 1;

    new vid = Veh_AdminSpawn(playerid, modelId, c1, c2);
    if (vid == INVALID_VEHICLE_ID)
    {
        Hud_Notify(playerid, "error", "Spawn Kendaraan", "Gagal spawn kendaraan (batas kendaraan server tercapai).", 4000);
        return 1;
    }
    new vName[49], summary[128], msg[128];
    Veh_GetModelName(modelId, vName, sizeof(vName));
    format(summary, sizeof(summary), "Admin spawn %s (model %d, VID %d)", vName, modelId, vid);
    Db_AuditLog("admin", "veh_spawn", gPlayer[playerid][pUserId], gPlayer[playerid][pCharId], 0, 0, summary);
    format(msg, sizeof(msg), "Spawn kendaraan sementara %s (Model %d, VID %d).", vName, modelId, vid);
    Hud_Notify(playerid, "success", "Spawn Kendaraan", msg, 4000);
    return 1;
}
alias:veh("vspawn")

CMD:gotoshowroom(playerid, const params[])
{
    #pragma unused params
    if (!gPlayer[playerid][pLoggedIn]) return 1;
    if (!Admin_HasActionPerm(playerid, ACT_GOTO))
    {
        Admin_LogAuthDenied(playerid, "cmd:gotoshowroom");
        Hud_Notify(playerid, "error", "Akses Ditolak", "Minimal Helper (Level 1).", 3500);
        return 1;
    }
    AdminWorld_SaveBackPos(playerid);
    SetPlayerInterior(playerid, 0);
    SetPlayerVirtualWorld(playerid, 0);
    SetPlayerPos(playerid, VEH_SHOWROOM_X, VEH_SHOWROOM_Y + 2.0, VEH_SHOWROOM_Z + 0.5);
    Hud_Notify(playerid, "success", "Teleport", "Berpindah ke Showroom Kota Impian.", 3500);
    return 1;
}

CMD:gotogarasi(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn]) return 1;
    if (!Admin_HasActionPerm(playerid, ACT_GOTO))
    {
        Admin_LogAuthDenied(playerid, "cmd:gotogarasi");
        Hud_Notify(playerid, "error", "Akses Ditolak", "Minimal Helper (Level 1).", 3500);
        return 1;
    }
    new id = 1;
    if (sscanf(params, "I(1)", id)) id = 1;
    for (new i = 0; i < gPublicGarageCount; i++)
    {
        if (gPublicGarages[i][pgActive] && gPublicGarages[i][pgId] == id)
        {
            AdminWorld_SaveBackPos(playerid);
            SetPlayerInterior(playerid, gPublicGarages[i][pgInterior]);
            SetPlayerVirtualWorld(playerid, gPublicGarages[i][pgVirtualWorld]);
            SetPlayerPos(playerid, gPublicGarages[i][pgPosX], gPublicGarages[i][pgPosY], gPublicGarages[i][pgPosZ] + 0.5);
            new msg[112];
            format(msg, sizeof(msg), "Berpindah ke Garasi #%d (%s).", id, gPublicGarages[i][pgName]);
            Hud_Notify(playerid, "success", "Teleport Garasi", msg, 3600);
            return 1;
        }
    }
    Hud_Notify(playerid, "error", "Teleport Garasi", "ID Garasi tidak ditemukan (gunakan 1 sampai 36).", 3800);
    return 1;
}
alias:gotogarasi("gotogarkot")

CMD:gotospbu(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn]) return 1;
    if (!Admin_HasActionPerm(playerid, ACT_GOTO))
    {
        Admin_LogAuthDenied(playerid, "cmd:gotospbu");
        Hud_Notify(playerid, "error", "Akses Ditolak", "Minimal Helper (Level 1).", 3500);
        return 1;
    }
    new id = 1;
    if (sscanf(params, "I(1)", id)) id = 1;
    for (new i = 0; i < gFuelStationCount; i++)
    {
        if (gFuelStations[i][fsActive] && gFuelStations[i][fsId] == id)
        {
            AdminWorld_SaveBackPos(playerid);
            SetPlayerInterior(playerid, gFuelStations[i][fsInterior]);
            SetPlayerVirtualWorld(playerid, gFuelStations[i][fsVirtualWorld]);
            SetPlayerPos(playerid, gFuelStations[i][fsPosX], gFuelStations[i][fsPosY], gFuelStations[i][fsPosZ] + 0.5);
            new msg[112];
            format(msg, sizeof(msg), "Berpindah ke SPBU #%d (%s).", id, gFuelStations[i][fsName]);
            Hud_Notify(playerid, "success", "Teleport SPBU", msg, 3600);
            return 1;
        }
    }
    Hud_Notify(playerid, "error", "Teleport SPBU", "ID SPBU tidak ditemukan (gunakan 1 sampai 17).", 3800);
    return 1;
}

CMD:gotorental(playerid, const params[])
{
    #pragma unused params
    if (!gPlayer[playerid][pLoggedIn]) return 1;
    if (!Admin_HasActionPerm(playerid, ACT_GOTO))
    {
        Admin_LogAuthDenied(playerid, "cmd:gotorental");
        Hud_Notify(playerid, "error", "Akses Ditolak", "Minimal Helper (Level 1).", 3500);
        return 1;
    }
    if (gVehRentalCount <= 0)
    {
        Hud_Notify(playerid, "error", "Teleport", "Titik rental belum dimuat.", 3500);
        return 1;
    }
    AdminWorld_SaveBackPos(playerid);
    SetPlayerInterior(playerid, gVehRentals[0][rpInterior]);
    SetPlayerVirtualWorld(playerid, gVehRentals[0][rpVirtualWorld]);
    SetPlayerPos(playerid, gVehRentals[0][rpPosX], gVehRentals[0][rpPosY] + 1.5, gVehRentals[0][rpPosZ] + 0.5);
    Hud_Notify(playerid, "success", "Teleport", "Berpindah ke Rental Kendaraan Bandara LS.", 3500);
    return 1;
}

CMD:gotoasuransi(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn]) return 1;
    if (!Admin_HasActionPerm(playerid, ACT_GOTO))
    {
        Admin_LogAuthDenied(playerid, "cmd:gotoasuransi");
        Hud_Notify(playerid, "error", "Akses Ditolak", "Minimal Helper (Level 1).", 3500);
        return 1;
    }
    new id = 1;
    if (sscanf(params, "I(1)", id)) id = 1;
    for (new i = 0; i < gInsuranceOfficeCount; i++)
    {
        if (gInsuranceOffices[i][ioActive] && gInsuranceOffices[i][ioId] == id)
        {
            AdminWorld_SaveBackPos(playerid);
            SetPlayerInterior(playerid, gInsuranceOffices[i][ioInterior]);
            SetPlayerVirtualWorld(playerid, gInsuranceOffices[i][ioVirtualWorld]);
            SetPlayerPos(playerid, gInsuranceOffices[i][ioPosX], gInsuranceOffices[i][ioPosY] + 1.5, gInsuranceOffices[i][ioPosZ] + 0.5);
            new msg[112];
            format(msg, sizeof(msg), "Berpindah ke %s.", gInsuranceOffices[i][ioName]);
            Hud_Notify(playerid, "success", "Teleport Asuransi", msg, 3500);
            return 1;
        }
    }
    Hud_Notify(playerid, "error", "Teleport Asuransi", "ID Kantor Asuransi tidak ditemukan (1=LS, 2=LV).", 3800);
    return 1;
}

CMD:vehstats(playerid, const params[])
{
    #pragma unused params
    if (!gPlayer[playerid][pLoggedIn]) return 1;
    if (!Admin_HasActionPerm(playerid, ACT_OPEN_PANEL))
    {
        Admin_LogAuthDenied(playerid, "cmd:vehstats");
        Hud_Notify(playerid, "error", "Akses Ditolak", "Perintah /vehstats minimal Helper (Level 1).", 3500);
        return 1;
    }
    new activeVeh = 0;
    for (new v = 1; v < MAX_VEHICLES; v++)
    {
        if (gVehRuntime[v][vrActive] && IsValidVehicle(v)) activeVeh++;
    }
    new msg[192];
    format(msg, sizeof(msg), "Katalog: %d | Garasi: %d | SPBU: %d | Rental: %d | Asuransi: %d | Aktif: %d",
        gVehCatalogCount, gPublicGarageCount, gFuelStationCount, gVehRentalCount, gInsuranceOfficeCount, activeVeh);
    Hud_Notify(playerid, "info", "Status Sistem Kendaraan", msg, 6000);
    return 1;
}
