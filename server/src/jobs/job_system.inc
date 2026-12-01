#if defined _SRC_JOBS_SYSTEM_INC
    #endinput
#endif
#define _SRC_JOBS_SYSTEM_INC

// Koordinator Sistem Pekerjaan (Disnaker + 4 Job Inti) & 8 Titik Pasar Kota (Langkah 3 / Fase M4).
// Invarian: 0 SendClientMessage, 0 %s di mysql_format, seluruh mutasi uang via Econ_Charge/Econ_Credit.

#include "jobs/job_config.inc"
#include "jobs/job_disnaker_pasar.inc"
#include "jobs/job_worker.inc"
#include "jobs/job_cef.inc"

stock Job_InitAll()
{
    JobWorld_InitHandles();
    for (new i = 0; i < MAX_PLAYERS; i++)
    {
        gJobPlayer[i][jpWorkTimer] = -1;
        gJobPlayer[i][jpBusWaitTimer] = -1;
        JobWorker_ResetPlayer(i);
    }
    JobWorld_LoadAllFromDb();
}

stock Job_DestroyAll()
{
    for (new idx = 0; idx < gConnectedCount; idx++)
    {
        new p = gConnectedPlayers[idx];
        if (IsPlayerConnected(p))
        {
            JobWorker_CancelAll(p, true);
        }
    }
    JobWorld_DestroyAll();
}

stock Job_OnPlayerConnect(playerid)
{
    JobWorker_ResetPlayer(playerid);
}

stock Job_OnPlayerDisconnect(playerid)
{
    CefBridge_CloseJob(playerid);
    JobWorker_CancelAll(playerid, true);
    JobWorker_ResetPlayer(playerid);
}

stock Job_OnPlayerDeath(playerid)
{
    CefBridge_CloseJob(playerid);
    JobWorker_CancelAll(playerid, false);
}

stock Job_OnPlayerStateChange(playerid, PLAYER_STATE:newstate, PLAYER_STATE:oldstate)
{
    JobWorker_OnPlayerStateChange(playerid, newstate, oldstate);
}

stock bool:Job_OnEnterCheckpoint(playerid)
{
    if (!gPlayer[playerid][pLoggedIn]) return false;
    if (JobDelivery_OnEnterCP(playerid))
    {
        return true;
    }
    // GPS checkpoint biasa dari Disnaker / /myv -> hapus saat pemain tiba
    DisablePlayerCheckpoint(playerid);
    return false;
}

stock bool:Job_OnEnterRaceCheckpoint(playerid)
{
    if (!gPlayer[playerid][pLoggedIn]) return false;
    if (JobBus_OnEnterRaceCP(playerid))
    {
        return true;
    }
    if (JobDelivery_OnEnterRaceCP(playerid))
    {
        return true;
    }
    return false;
}

stock bool:Job_OnKeyStateChange(playerid, KEY:newkeys, KEY:oldkeys)
{
    if (!gPlayer[playerid][pLoggedIn] || !gPlayer[playerid][pSpawned] || gPlayer[playerid][pKnockedDown])
    {
        return false;
    }

    // Tombol H (KEY_CTRL_BACK) dekat van Kurir Paket untuk angkat/taruh kardus
    if ((newkeys & KEY_CTRL_BACK) && !(oldkeys & KEY_CTRL_BACK))
    {
        if (JobDelivery_ToggleCarryBox(playerid))
        {
            return true;
        }
    }

    // Tombol ALT (KEY_WALK) on-foot: Disnaker, 8 Pasar, Tambang/Cuci/Lebur, Tebang/Kemas Kayu, Bus, Kurir
    if ((newkeys & KEY_WALK) && !(oldkeys & KEY_WALK))
    {
        if (GetPlayerState(playerid) != PLAYER_STATE_ONFOOT) return false;

        if (JobWorld_IsNearDisnaker(playerid, 3.5))
        {
            JobCef_OpenMode(playerid, JOB_UI_DISNAKER, -1);
            return true;
        }
        new pIdx = JobWorld_FindNearestPasar(playerid, 3.5);
        if (pIdx != -1)
        {
            JobCef_OpenMode(playerid, JOB_UI_PASAR, pIdx);
            return true;
        }
        if (JobDelivery_ToggleCarryBox(playerid))
        {
            return true;
        }
        if (IsPlayerInRangeOfPoint(playerid, 3.5, JOB_DELIVERY_DEPOT_X, JOB_DELIVERY_DEPOT_Y, JOB_DELIVERY_DEPOT_Z)
            && GetPlayerInterior(playerid) == 0 && GetPlayerVirtualWorld(playerid) == 0)
        {
            JobDelivery_Start(playerid);
            return true;
        }
        // Cek 3 depot bus Terminal Desa
        if (GetPlayerInterior(playerid) == 0 && GetPlayerVirtualWorld(playerid) == 0)
        {
            for (new r = 0; r < 3; r++)
            {
                if (IsPlayerInRangeOfPoint(playerid, 3.5, gBusDepotCoords[r][0], gBusDepotCoords[r][1], gBusDepotCoords[r][2]))
                {
                    JobBus_Start(playerid, r + 1);
                    return true;
                }
            }
        }
        if (gPlayer[playerid][pJobId] == JOB_MINER)
        {
            if (JobMiner_TryMine(playerid, true)) return true;
            if (JobMiner_TryWash(playerid)) return true;
            if (JobMiner_TryLebur(playerid)) return true;
        }
        else if (gPlayer[playerid][pJobId] == JOB_LUMBERJACK)
        {
            if (JobLumber_TryChop(playerid)) return true;
            if (JobLumber_TryProcess(playerid)) return true;
        }
    }
    return false;
}

// =========================================================================
// Perintah Pemain: Disnaker, Pasar, Status Pekerjaan & 4 Job Inti
// =========================================================================
CMD:disnaker(playerid, const params[])
{
    #pragma unused params
    if (!gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pKnockedDown]) return 1;
    if (!JobWorld_IsNearDisnaker(playerid, 5.5))
    {
        Hud_Notify(playerid, "warning", "Disnaker", "Datangi Kantor Disnaker Kota Impian (ikon balai kota) untuk mendaftar pekerjaan / KTP.", 4500);
        return 1;
    }
    JobCef_OpenMode(playerid, JOB_UI_DISNAKER, -1);
    return 1;
}

CMD:pasar(playerid, const params[])
{
    #pragma unused params
    if (!gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pKnockedDown]) return 1;
    new pIdx = JobWorld_FindNearestPasar(playerid, 4.5);
    if (pIdx == -1)
    {
        Hud_Notify(playerid, "warning", "Pasar Kota", "Datangi salah satu dari 8 kios Pasar Kota (ikon $ di peta) untuk menjual hasil kerja.", 4500);
        return 1;
    }
    JobCef_OpenMode(playerid, JOB_UI_PASAR, pIdx);
    return 1;
}

CMD:pekerjaan(playerid, const params[])
{
    #pragma unused params
    if (!gPlayer[playerid][pLoggedIn]) return 1;
    new jName[32], msg[160];
    Job_GetName(gPlayer[playerid][pJobId], jName, sizeof(jName));
    format(msg, sizeof(msg), "Pekerjaan: %s | EXP Kerja: %d | KTP: %s. Datangi Disnaker (/disnaker) untuk ubah profesi.",
        jName, gPlayer[playerid][pJobExp], gPlayer[playerid][pHasKtp] ? "Aktif" : "Belum Punya");
    Hud_Notify(playerid, "info", "Profil Pekerjaan", msg, 5500);
    return 1;
}
alias:pekerjaan("job", "myjob")

CMD:tambang(playerid, const params[])
{
    #pragma unused params
    if (!gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pKnockedDown]) return 1;
    if (!JobMiner_TryMine(playerid))
    {
        Hud_Notify(playerid, "info", "Penambang", "Dekati batu tambang di dalam gua Interior 10 (sebagai Penambang) lalu tekan ALT atau /tambang.", 4200);
    }
    return 1;
}

CMD:cuci(playerid, const params[])
{
    #pragma unused params
    if (!gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pKnockedDown]) return 1;
    if (!JobMiner_TryWash(playerid))
    {
        Hud_Notify(playerid, "info", "Cuci Batu", "Datangi sungai pencucian tambang (sebagai Penambang) dengan 2x Batu Kotor lalu tekan ALT atau /cuci.", 4200);
    }
    return 1;
}

CMD:lebur(playerid, const params[])
{
    #pragma unused params
    if (!gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pKnockedDown]) return 1;
    if (!JobMiner_TryLebur(playerid))
    {
        Hud_Notify(playerid, "info", "Peleburan", "Datangi tungku peleburan tambang (sebagai Penambang) dengan 2x Batu Bersih lalu tekan ALT atau /lebur.", 4200);
    }
    return 1;
}

CMD:tebang(playerid, const params[])
{
    #pragma unused params
    if (!gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pKnockedDown]) return 1;
    if (!JobLumber_TryChop(playerid))
    {
        Hud_Notify(playerid, "info", "Tukang Kayu", "Dekati pohon di area Tukang Kayu lalu tekan ALT atau /tebang.", 4200);
    }
    return 1;
}

CMD:kemaskayu(playerid, const params[])
{
    #pragma unused params
    if (!gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pKnockedDown]) return 1;
    if (!JobLumber_TryProcess(playerid))
    {
        Hud_Notify(playerid, "info", "Olah Kayu", "Dekati pos gergaji / kemas kayu dengan 2x Kayu Mentah lalu tekan ALT atau /kemaskayu.", 4200);
    }
    return 1;
}

CMD:mulaibus(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pKnockedDown]) return 1;
    new routeId = 1;
    sscanf(params, "I(1)", routeId);
    JobBus_Start(playerid, routeId);
    return 1;
}

CMD:batalbus(playerid, const params[])
{
    #pragma unused params
    if (!gPlayer[playerid][pLoggedIn]) return 1;
    if (!gJobPlayer[playerid][jpBusActive])
    {
        Hud_Notify(playerid, "info", "Supir Bus", "Anda tidak sedang menjalankan rute Bus.", 3500);
        return 1;
    }
    JobBus_Cancel(playerid, "Shift Supir Bus dibatalkan oleh Anda.", false);
    return 1;
}

CMD:mulaikurir(playerid, const params[])
{
    #pragma unused params
    if (!gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pKnockedDown]) return 1;
    JobDelivery_Start(playerid);
    return 1;
}

CMD:batalkurir(playerid, const params[])
{
    #pragma unused params
    if (!gPlayer[playerid][pLoggedIn]) return 1;
    if (!gJobPlayer[playerid][jpDelivActive])
    {
        Hud_Notify(playerid, "info", "Kurir Paket", "Anda tidak sedang menjalankan Sidejob Kurir Paket.", 3500);
        return 1;
    }
    JobDelivery_Cancel(playerid, "Sidejob Kurir Paket dibatalkan oleh Anda.", false);
    return 1;
}

// =========================================================================
// Perintah Admin Teleport & Diagnostik Pekerjaan / Pasar
// =========================================================================
CMD:gotodisnaker(playerid, const params[])
{
    #pragma unused params
    if (!gPlayer[playerid][pLoggedIn]) return 1;
    if (!Admin_HasActionPerm(playerid, ACT_GOTO))
    {
        Admin_LogAuthDenied(playerid, "cmd:gotodisnaker");
        Hud_Notify(playerid, "error", "Akses Ditolak", "Minimal Helper (Level 1).", 3500);
        return 1;
    }
    AdminWorld_SaveBackPos(playerid);
    SetPlayerInterior(playerid, 0);
    SetPlayerVirtualWorld(playerid, 0);
    SetPlayerPos(playerid, JOB_DISNAKER_X, JOB_DISNAKER_Y + 2.0, JOB_DISNAKER_Z + 0.5);
    Hud_Notify(playerid, "success", "Teleport", "Berpindah ke Kantor Disnaker Kota Impian.", 3500);
    return 1;
}

CMD:gotopasar(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn]) return 1;
    if (!Admin_HasActionPerm(playerid, ACT_GOTO))
    {
        Admin_LogAuthDenied(playerid, "cmd:gotopasar");
        Hud_Notify(playerid, "error", "Akses Ditolak", "Minimal Helper (Level 1).", 3500);
        return 1;
    }
    new id = 3;
    if (sscanf(params, "I(3)", id)) id = 3;
    for (new i = 0; i < gPasarPointCount; i++)
    {
        if (gPasarPoints[i][ppActive] && gPasarPoints[i][ppId] == id)
        {
            AdminWorld_SaveBackPos(playerid);
            SetPlayerInterior(playerid, gPasarPoints[i][ppInterior]);
            SetPlayerVirtualWorld(playerid, gPasarPoints[i][ppVirtualWorld]);
            SetPlayerPos(playerid, gPasarPoints[i][ppPosX], gPasarPoints[i][ppPosY] + 1.5, gPasarPoints[i][ppPosZ] + 0.5);
            new msg[112];
            format(msg, sizeof(msg), "Berpindah ke Pasar #%d (%s).", id, gPasarPoints[i][ppName]);
            Hud_Notify(playerid, "success", "Teleport Pasar", msg, 3600);
            return 1;
        }
    }
    Hud_Notify(playerid, "error", "Teleport Pasar", "ID Pasar tidak ditemukan (gunakan 1 sampai 8).", 3800);
    return 1;
}

CMD:gototambang(playerid, const params[])
{
    #pragma unused params
    if (!gPlayer[playerid][pLoggedIn]) return 1;
    if (!Admin_HasActionPerm(playerid, ACT_GOTO))
    {
        Admin_LogAuthDenied(playerid, "cmd:gototambang");
        Hud_Notify(playerid, "error", "Akses Ditolak", "Minimal Helper (Level 1).", 3500);
        return 1;
    }
    AdminWorld_SaveBackPos(playerid);
    SetPlayerInterior(playerid, 10);
    SetPlayerVirtualWorld(playerid, 1);
    SetPlayerPos(playerid, JOB_MINER_INT_X, JOB_MINER_INT_Y, JOB_MINER_INT_Z + 0.5);
    Hud_Notify(playerid, "success", "Teleport", "Berpindah ke Interior Tambang (23 titik batu).", 3500);
    return 1;
}

CMD:gotocuci(playerid, const params[])
{
    #pragma unused params
    if (!gPlayer[playerid][pLoggedIn]) return 1;
    if (!Admin_HasActionPerm(playerid, ACT_GOTO))
    {
        Admin_LogAuthDenied(playerid, "cmd:gotocuci");
        Hud_Notify(playerid, "error", "Akses Ditolak", "Minimal Helper (Level 1).", 3500);
        return 1;
    }
    AdminWorld_SaveBackPos(playerid);
    SetPlayerInterior(playerid, 0);
    SetPlayerVirtualWorld(playerid, 0);
    SetPlayerPos(playerid, JOB_MINER_WASH_X, JOB_MINER_WASH_Y, JOB_MINER_WASH_Z + 0.5);
    Hud_Notify(playerid, "success", "Teleport", "Berpindah ke Sungai Pencucian Batu Tambang.", 3500);
    return 1;
}

CMD:gotolebur(playerid, const params[])
{
    #pragma unused params
    if (!gPlayer[playerid][pLoggedIn]) return 1;
    if (!Admin_HasActionPerm(playerid, ACT_GOTO))
    {
        Admin_LogAuthDenied(playerid, "cmd:gotolebur");
        Hud_Notify(playerid, "error", "Akses Ditolak", "Minimal Helper (Level 1).", 3500);
        return 1;
    }
    AdminWorld_SaveBackPos(playerid);
    SetPlayerInterior(playerid, 0);
    SetPlayerVirtualWorld(playerid, 0);
    SetPlayerPos(playerid, gMinerLeburCoords[0][0], gMinerLeburCoords[0][1] + 2.0, gMinerLeburCoords[0][2] + 0.5);
    Hud_Notify(playerid, "success", "Teleport", "Berpindah ke Tungku Peleburan Tambang.", 3500);
    return 1;
}

CMD:gotokayu(playerid, const params[])
{
    #pragma unused params
    if (!gPlayer[playerid][pLoggedIn]) return 1;
    if (!Admin_HasActionPerm(playerid, ACT_GOTO))
    {
        Admin_LogAuthDenied(playerid, "cmd:gotokayu");
        Hud_Notify(playerid, "error", "Akses Ditolak", "Minimal Helper (Level 1).", 3500);
        return 1;
    }
    AdminWorld_SaveBackPos(playerid);
    SetPlayerInterior(playerid, 0);
    SetPlayerVirtualWorld(playerid, 0);
    SetPlayerPos(playerid, JOB_LUMBER_HQ_X, JOB_LUMBER_HQ_Y, JOB_LUMBER_HQ_Z + 0.5);
    Hud_Notify(playerid, "success", "Teleport", "Berpindah ke Area Tukang Kayu.", 3500);
    return 1;
}

CMD:gotobus(playerid, const params[])
{
    #pragma unused params
    if (!gPlayer[playerid][pLoggedIn]) return 1;
    if (!Admin_HasActionPerm(playerid, ACT_GOTO))
    {
        Admin_LogAuthDenied(playerid, "cmd:gotobus");
        Hud_Notify(playerid, "error", "Akses Ditolak", "Minimal Helper (Level 1).", 3500);
        return 1;
    }
    AdminWorld_SaveBackPos(playerid);
    SetPlayerInterior(playerid, 0);
    SetPlayerVirtualWorld(playerid, 0);
    SetPlayerPos(playerid, gBusDepotCoords[0][0], gBusDepotCoords[0][1] + 2.5, gBusDepotCoords[0][2] + 0.5);
    Hud_Notify(playerid, "success", "Teleport", "Berpindah ke Terminal Bus Desa.", 3500);
    return 1;
}

CMD:gotokurir(playerid, const params[])
{
    #pragma unused params
    if (!gPlayer[playerid][pLoggedIn]) return 1;
    if (!Admin_HasActionPerm(playerid, ACT_GOTO))
    {
        Admin_LogAuthDenied(playerid, "cmd:gotokurir");
        Hud_Notify(playerid, "error", "Akses Ditolak", "Minimal Helper (Level 1).", 3500);
        return 1;
    }
    AdminWorld_SaveBackPos(playerid);
    SetPlayerInterior(playerid, 0);
    SetPlayerVirtualWorld(playerid, 0);
    SetPlayerPos(playerid, JOB_DELIVERY_DEPOT_X, JOB_DELIVERY_DEPOT_Y + 2.0, JOB_DELIVERY_DEPOT_Z + 0.5);
    Hud_Notify(playerid, "success", "Teleport", "Berpindah ke Depot Kurir Paket (Sidejob).", 3500);
    return 1;
}

CMD:jobstats(playerid, const params[])
{
    #pragma unused params
    if (!gPlayer[playerid][pLoggedIn]) return 1;
    if (!Admin_HasActionPerm(playerid, ACT_OPEN_PANEL))
    {
        Admin_LogAuthDenied(playerid, "cmd:jobstats");
        Hud_Notify(playerid, "error", "Akses Ditolak", "Minimal Helper (Level 1).", 3500);
        return 1;
    }
    new msg[192];
    format(msg, sizeof(msg),
        "Pasar: %d kios | Tarif: %d item | Online -> Penambang: %d | Kayu: %d | Bus: %d | Kurir: %d",
        gPasarPointCount, gPasarPriceCount,
        Job_CountOnlineByJob(JOB_MINER), Job_CountOnlineByJob(JOB_LUMBERJACK),
        Job_CountOnlineByJob(JOB_BUS), Job_CountOnlineDelivery());
    Hud_Notify(playerid, "info", "Status Pekerjaan & Pasar", msg, 6000);
    return 1;
}
