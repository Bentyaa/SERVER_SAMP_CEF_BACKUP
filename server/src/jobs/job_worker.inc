#if defined _SRC_JOBS_WORKER_INC
    #endinput
#endif
#define _SRC_JOBS_WORKER_INC

// Implementasi 4 Pekerjaan Inti Kota Impian Roleplay (Fase M4):
//   1. Penambang (JOB_MINER): Tambang 23 batu Int 10 -> Cuci Sungai -> Lebur Besi/Emas
//   2. Tukang Kayu (JOB_LUMBERJACK): Tebang 12 pohon -> Olah & Kemas Kayu
//   3. Supir Bus (JOB_BUS): 3 Rute Terminal Desa (Bandara / Kanpol / RS) -> Upah Econ_Credit
//   4. Kurir Paket Sidejob (Bebas semua warga): Boxville 609 -> 5 Rumah -> Upah Econ_Credit

forward OnJobWorkTimerDone(playerid, seq);
forward OnJobMinerGrantDone(charId, playerid, ok, extraArg);
forward OnJobMinerWashConsumeDone(charId, playerid, ok, extraArg);
forward OnJobMinerLeburConsumeDone(charId, playerid, ok, extraArg);
forward OnJobLumberGrantDone(charId, playerid, ok, extraArg);
forward OnJobLumberConsumeDone(charId, playerid, ok, extraArg);
forward OnJobBusBoardDone(playerid, seq);
forward OnJobBusPayDone(charId, playerid, ok, extraArg);
forward OnJobDeliveryPayDone(charId, playerid, ok, extraArg);
forward JobBus_CancelBySwitch(playerid);

static stock JobWorker_ClearWorkAnim(playerid)
{
    if (!IsPlayerConnected(playerid)) return;
    ClearAnimations(playerid, SYNC_ALL);
    SetPlayerSpecialAction(playerid, SPECIAL_ACTION_NONE);
    RemovePlayerAttachedObject(playerid, JOB_ATTACH_SLOT);
}

static stock JobWorker_StopWorkTimer(playerid, bool:clearAnim = true)
{
    if (gJobPlayer[playerid][jpWorkTimer] != -1)
    {
        KillTimer(gJobPlayer[playerid][jpWorkTimer]);
        gJobPlayer[playerid][jpWorkTimer] = -1;
    }
    gJobPlayer[playerid][jpWorkAct] = JOB_ACT_NONE;
    gJobPlayer[playerid][jpWorkNodeIdx] = -1;
    if (clearAnim)
    {
        JobWorker_ClearWorkAnim(playerid);
    }
    Hud_StopProgress(playerid, true);
}

stock JobWorker_AddExp(playerid, amount)
{
    if (!IsPlayerConnected(playerid) || gPlayer[playerid][pCharId] <= 0 || amount <= 0) return;
    gPlayer[playerid][pJobExp] += amount;
    if (Db_IsConnected())
    {
        new q[128];
        mysql_format(gDbHandle, q, sizeof(q),
            "UPDATE characters SET job_exp=%d WHERE id=%d",
            gPlayer[playerid][pJobExp], gPlayer[playerid][pCharId]);
        mysql_tquery(gDbHandle, q);
    }
}

stock JobWorker_ResetPlayer(playerid)
{
    if (gJobPlayer[playerid][jpWorkTimer] != -1)
    {
        KillTimer(gJobPlayer[playerid][jpWorkTimer]);
        gJobPlayer[playerid][jpWorkTimer] = -1;
    }
    if (gJobPlayer[playerid][jpBusWaitTimer] != -1)
    {
        KillTimer(gJobPlayer[playerid][jpBusWaitTimer]);
        gJobPlayer[playerid][jpBusWaitTimer] = -1;
    }
    gJobPlayer[playerid][jpSessionSeq]++;
    gJobPlayer[playerid][jpUiMode] = JOB_UI_NONE;
    gJobPlayer[playerid][jpOpenPasarIdx] = -1;
    gJobPlayer[playerid][jpTxBusy] = false;
    gJobPlayer[playerid][jpLastActionTick] = 0;
    gJobPlayer[playerid][jpWorkAct] = JOB_ACT_NONE;
    gJobPlayer[playerid][jpWorkNodeIdx] = -1;

    gJobPlayer[playerid][jpBusActive] = false;
    gJobPlayer[playerid][jpBusRoute] = 0;
    gJobPlayer[playerid][jpBusStep] = 0;
    gJobPlayer[playerid][jpBusVehId] = INVALID_VEHICLE_ID;
    gJobPlayer[playerid][jpBusWaiting] = false;
    gJobPlayer[playerid][jpBusExitSec] = 0;

    gJobPlayer[playerid][jpDelivActive] = false;
    gJobPlayer[playerid][jpDelivVehId] = INVALID_VEHICLE_ID;
    gJobPlayer[playerid][jpDelivStep] = 0;
    gJobPlayer[playerid][jpDelivReturning] = false;
    gJobPlayer[playerid][jpDelivCarrying] = false;
    gJobPlayer[playerid][jpDelivExitSec] = 0;
    gJobPlayer[playerid][jpDelivCooldownSec] = 0;

    for (new i = 0; i < JOB_MINER_STONE_COUNT; i++) gMinerNodeCd[playerid][i] = 0;
    for (new i = 0; i < JOB_LUMBER_TREE_COUNT; i++) gLumberNodeCd[playerid][i] = 0;
    for (new i = 0; i < JOB_DELIVERY_STOPS; i++) gDelivRouteIdx[playerid][i] = 0;

    // Reset state sidejob (objek dinamis, palet, rute, handle streamer).
    // CATATAN: cooldown sidejob TIDAK ikut di-reset di sini (anti reconnect-farming).
    SideJob_ResetPlayer(playerid);
    JobMain_ResetPlayer(playerid);
    Job3C_ResetPlayer(playerid);
}

static stock JobWorker_DestroyJobVeh(vid)
{
    if (vid != INVALID_VEHICLE_ID && vid > 0 && vid < MAX_VEHICLES && IsValidVehicle(vid))
    {
        DestroyVehicle(vid);
        Veh_ClearRuntime(vid);
    }
}

stock JobBus_Cancel(playerid, const reason[], bool:silent = false)
{
    if (!gJobPlayer[playerid][jpBusActive]) return;
    if (gJobPlayer[playerid][jpBusWaitTimer] != -1)
    {
        KillTimer(gJobPlayer[playerid][jpBusWaitTimer]);
        gJobPlayer[playerid][jpBusWaitTimer] = -1;
    }
    JobWorker_DestroyJobVeh(gJobPlayer[playerid][jpBusVehId]);
    gJobPlayer[playerid][jpBusActive] = false;
    gJobPlayer[playerid][jpBusRoute] = 0;
    gJobPlayer[playerid][jpBusStep] = 0;
    gJobPlayer[playerid][jpBusVehId] = INVALID_VEHICLE_ID;
    gJobPlayer[playerid][jpBusWaiting] = false;
    gJobPlayer[playerid][jpBusExitSec] = 0;
    if (IsPlayerConnected(playerid))
    {
        DisablePlayerRaceCheckpoint(playerid);
        TogglePlayerControllable(playerid, true);
        if (!silent && reason[0] != '\0')
        {
            Hud_Notify(playerid, "info", "Supir Bus", reason, 4200);
        }
    }
}

public JobBus_CancelBySwitch(playerid)
{
    JobBus_Cancel(playerid, "Shift Supir Bus dihentikan karena Anda mengganti pekerjaan.", false);
    return 1;
}

stock JobDelivery_Cancel(playerid, const reason[], bool:silent = false)
{
    if (!gJobPlayer[playerid][jpDelivActive]) return;
    JobWorker_DestroyJobVeh(gJobPlayer[playerid][jpDelivVehId]);
    gJobPlayer[playerid][jpDelivActive] = false;
    gJobPlayer[playerid][jpDelivVehId] = INVALID_VEHICLE_ID;
    gJobPlayer[playerid][jpDelivStep] = 0;
    gJobPlayer[playerid][jpDelivReturning] = false;
    gJobPlayer[playerid][jpDelivCarrying] = false;
    gJobPlayer[playerid][jpDelivExitSec] = 0;
    if (IsPlayerConnected(playerid))
    {
        JobWorker_ClearWorkAnim(playerid);
        DisablePlayerCheckpoint(playerid);
        DisablePlayerRaceCheckpoint(playerid);
        if (!silent && reason[0] != '\0')
        {
            Hud_Notify(playerid, "info", "Kurir Paket", reason, 4200);
        }
    }
}

stock JobWorker_CancelAll(playerid, bool:silent = false)
{
    JobWorker_StopWorkTimer(playerid, IsPlayerConnected(playerid));
    SideJob_CancelAll(playerid, silent);
    JobMain_CancelHauling(playerid, silent);
    Job3C_CancelAll(playerid, silent);
    JobBus_Cancel(playerid, "Pekerjaan Supir Bus dihentikan.", silent);
    JobDelivery_Cancel(playerid, "Sidejob Kurir Paket dihentikan.", silent);
}

// =========================================================================
// 1. PENAMBANG (Tambang Batu -> Cuci di Sungai -> Lebur Besi/Emas)
// =========================================================================
stock bool:JobMiner_TryMine(playerid, bool:silentIfOutside = false)
{
    if (gPlayer[playerid][pJobId] != JOB_MINER)
    {
        if (!silentIfOutside)
        {
            Hud_Notify(playerid, "warning", "Penambang", "Anda harus mengambil pekerjaan Penambang di Disnaker terlebih dahulu.", 4000);
        }
        return false;
    }
    if (GetPlayerState(playerid) != PLAYER_STATE_ONFOOT || gPlayer[playerid][pKnockedDown]) return false;
    if (GetPlayerInterior(playerid) != 10)
    {
        if (!silentIfOutside)
        {
            Hud_Notify(playerid, "info", "Penambang", "Masuk ke gua Tambang melalui pintu tambang terlebih dahulu.", 3800);
        }
        return false;
    }
    if (gJobPlayer[playerid][jpWorkAct] != JOB_ACT_NONE || Inv_IsTxBusy(playerid))
    {
        Hud_Notify(playerid, "warning", "Penambang", "Selesaikan aktivitas atau transaksi Anda terlebih dahulu.", 3200);
        return false;
    }

    new nodeIdx = -1;
    for (new i = 0; i < JOB_MINER_STONE_COUNT; i++)
    {
        if (IsPlayerInRangeOfPoint(playerid, 2.6, gMinerStoneCoords[i][0], gMinerStoneCoords[i][1], gMinerStoneCoords[i][2]))
        {
            nodeIdx = i;
            break;
        }
    }
    if (nodeIdx == -1) return false;

    if (gMinerNodeCd[playerid][nodeIdx] > 0)
    {
        new msg[96];
        format(msg, sizeof(msg), "Titik batu ini baru saja digali. Tunggu %d detik atau pindah ke batu lain.", gMinerNodeCd[playerid][nodeIdx]);
        Hud_Notify(playerid, "warning", "Penambang", msg, 3500);
        return true;
    }
    if (Inv_CalcPlayerWeight(playerid) + (2 * gItemCatalog[JOB_ITEM_BATU_KOTOR][eItemWeightGram]) > INV_MAX_WEIGHT_GRAM)
    {
        Hud_Notify(playerid, "warning", "Tas Penuh", "Tas Anda sudah terlalu berat (maks 85,00 kg). Cuci/jual barang terlebih dahulu.", 4000);
        return true;
    }

    gJobPlayer[playerid][jpWorkAct] = JOB_ACT_MINE;
    gJobPlayer[playerid][jpWorkNodeIdx] = nodeIdx;
    ApplyAnimation(playerid, "RIOT", "RIOT_ANGRY_B", 4.1, true, false, false, false, 0, SYNC_ALL);
    SetPlayerAttachedObject(playerid, JOB_ATTACH_SLOT, 19631, 6, 0.028, -0.127, 0.021, 95.8, 94.4, -85.0, 1.0, 1.0, 1.0);
    if (!ProgressBar_Start(playerid, "Menggali Batu Tambang...", JOB_MINE_DURATION_MS, "OnJobWorkProgressDone", gJobPlayer[playerid][jpSessionSeq], 0))
    {
        gJobPlayer[playerid][jpWorkAct] = JOB_ACT_NONE;
        gJobPlayer[playerid][jpWorkNodeIdx] = -1;
        JobWorker_ClearWorkAnim(playerid);
        Hud_Notify(playerid, "warning", "Penambang", "Proses lain masih berjalan.", 2600);
        return true;
    }
    return true;
}

stock bool:JobMiner_TryWash(playerid)
{
    if (gPlayer[playerid][pJobId] != JOB_MINER)
    {
        Hud_Notify(playerid, "warning", "Penambang", "Hanya pekerja Penambang yang dapat mencuci batuan tambang.", 3800);
        return false;
    }
    if (GetPlayerState(playerid) != PLAYER_STATE_ONFOOT || gPlayer[playerid][pKnockedDown]) return false;
    if (gJobPlayer[playerid][jpWorkAct] != JOB_ACT_NONE || Inv_IsTxBusy(playerid) || ProgressBar_IsActive(playerid))
    {
        Hud_Notify(playerid, "warning", "Penambang", "Tunggu aktivitas sebelumnya selesai.", 3200);
        return false;
    }
    if (!JobWorld_IsInMinerWashZone(playerid))
    {
        return false;
    }
    if (Inv_FindSlotWithItem(playerid, JOB_ITEM_BATU_KOTOR, 2) == -1)
    {
        Hud_Notify(playerid, "warning", "Cuci Batuan", "Anda memerlukan minimal 2x Batu Kotor dalam 1 slot untuk dicuci.", 3800);
        return true;
    }

    gJobPlayer[playerid][jpWorkAct] = JOB_ACT_WASH;
    gJobPlayer[playerid][jpWorkNodeIdx] = -1;
    ApplyAnimation(playerid, "BD_FIRE", "wash_up", 4.1, true, false, false, false, 0, SYNC_ALL);
    if (!ProgressBar_Start(playerid, "Mencuci Batu di Sungai...", JOB_WASH_DURATION_MS, "OnJobWorkProgressDone", gJobPlayer[playerid][jpSessionSeq], 0))
    {
        gJobPlayer[playerid][jpWorkAct] = JOB_ACT_NONE;
        JobWorker_ClearWorkAnim(playerid);
        Hud_Notify(playerid, "warning", "Penambang", "Proses lain masih berjalan.", 2600);
        return true;
    }
    return true;
}

stock bool:JobMiner_TryLebur(playerid)
{
    if (gPlayer[playerid][pJobId] != JOB_MINER)
    {
        Hud_Notify(playerid, "warning", "Penambang", "Hanya pekerja Penambang yang dapat menggunakan tungku peleburan.", 3800);
        return false;
    }
    if (GetPlayerState(playerid) != PLAYER_STATE_ONFOOT || gPlayer[playerid][pKnockedDown]) return false;
    if (gJobPlayer[playerid][jpWorkAct] != JOB_ACT_NONE || Inv_IsTxBusy(playerid) || ProgressBar_IsActive(playerid))
    {
        Hud_Notify(playerid, "warning", "Penambang", "Tunggu aktivitas sebelumnya selesai.", 3200);
        return false;
    }
    if (GetPlayerInterior(playerid) != 0 || GetPlayerVirtualWorld(playerid) != 0) return false;

    new bool:nearFurnace = false;
    for (new i = 0; i < JOB_MINER_LEBUR_COUNT; i++)
    {
        if (IsPlayerInRangeOfPoint(playerid, 3.0, gMinerLeburCoords[i][0], gMinerLeburCoords[i][1], gMinerLeburCoords[i][2]))
        {
            nearFurnace = true;
            break;
        }
    }
    if (!nearFurnace) return false;

    if (Inv_FindSlotWithItem(playerid, JOB_ITEM_BATU_BERSIH, 2) == -1)
    {
        Hud_Notify(playerid, "warning", "Peleburan", "Anda memerlukan minimal 2x Batu Bersih dalam 1 slot untuk dilebur.", 3800);
        return true;
    }

    gJobPlayer[playerid][jpWorkAct] = JOB_ACT_LEBUR;
    gJobPlayer[playerid][jpWorkNodeIdx] = -1;
    ApplyAnimation(playerid, "BD_FIRE", "wash_up", 4.1, true, false, false, false, 0, SYNC_ALL);
    if (!ProgressBar_Start(playerid, "Melebur Batu di Tungku...", JOB_LEBUR_DURATION_MS, "OnJobWorkProgressDone", gJobPlayer[playerid][jpSessionSeq], 0))
    {
        gJobPlayer[playerid][jpWorkAct] = JOB_ACT_NONE;
        JobWorker_ClearWorkAnim(playerid);
        Hud_Notify(playerid, "warning", "Penambang", "Proses lain masih berjalan.", 2600);
        return true;
    }
    return true;
}

// =========================================================================
// 2. TUKANG KAYU (Tebang 12 Pohon -> Olah & Kemas Kayu)
// =========================================================================
stock bool:JobLumber_TryChop(playerid)
{
    if (gPlayer[playerid][pJobId] != JOB_LUMBERJACK)
    {
        Hud_Notify(playerid, "warning", "Tukang Kayu", "Anda harus mengambil pekerjaan Tukang Kayu di Disnaker terlebih dahulu.", 4000);
        return false;
    }
    if (GetPlayerState(playerid) != PLAYER_STATE_ONFOOT || gPlayer[playerid][pKnockedDown]) return false;
    if (gJobPlayer[playerid][jpWorkAct] != JOB_ACT_NONE || Inv_IsTxBusy(playerid) || ProgressBar_IsActive(playerid))
    {
        Hud_Notify(playerid, "warning", "Tukang Kayu", "Selesaikan aktivitas atau transaksi Anda terlebih dahulu.", 3200);
        return false;
    }
    if (GetPlayerInterior(playerid) != 0 || GetPlayerVirtualWorld(playerid) != 0) return false;

    new treeIdx = -1;
    for (new i = 0; i < JOB_LUMBER_TREE_COUNT; i++)
    {
        if (IsPlayerInRangeOfPoint(playerid, 3.0, gLumberTreeCoords[i][0], gLumberTreeCoords[i][1], gLumberTreeCoords[i][2]))
        {
            treeIdx = i;
            break;
        }
    }
    if (treeIdx == -1) return false;

    if (gLumberNodeCd[playerid][treeIdx] > 0)
    {
        new msg[96];
        format(msg, sizeof(msg), "Pohon ini baru ditebang. Tunggu %d detik atau pindah ke pohon lain.", gLumberNodeCd[playerid][treeIdx]);
        Hud_Notify(playerid, "warning", "Tukang Kayu", msg, 3500);
        return true;
    }
    if (Inv_CalcPlayerWeight(playerid) + (2 * gItemCatalog[JOB_ITEM_KAYU_LOG][eItemWeightGram]) > INV_MAX_WEIGHT_GRAM)
    {
        Hud_Notify(playerid, "warning", "Tas Penuh", "Tas Anda sudah terlalu berat (maks 85,00 kg). Kemas/jual kayu terlebih dahulu.", 4000);
        return true;
    }

    gJobPlayer[playerid][jpWorkAct] = JOB_ACT_CHOP;
    gJobPlayer[playerid][jpWorkNodeIdx] = treeIdx;
    ApplyAnimation(playerid, "CHAINSAW", "CSAW_G", 4.1, true, false, false, false, 0, SYNC_ALL);
    SetPlayerAttachedObject(playerid, JOB_ATTACH_SLOT, 341, 6, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 1.0, 1.0, 1.0);
    if (!ProgressBar_Start(playerid, "Menebang Pohon Kayu...", JOB_CHOP_DURATION_MS, "OnJobWorkProgressDone", gJobPlayer[playerid][jpSessionSeq], 0))
    {
        gJobPlayer[playerid][jpWorkAct] = JOB_ACT_NONE;
        gJobPlayer[playerid][jpWorkNodeIdx] = -1;
        JobWorker_ClearWorkAnim(playerid);
        Hud_Notify(playerid, "warning", "Tukang Kayu", "Proses lain masih berjalan.", 2600);
        return true;
    }
    return true;
}

stock bool:JobLumber_TryProcess(playerid)
{
    if (gPlayer[playerid][pJobId] != JOB_LUMBERJACK)
    {
        Hud_Notify(playerid, "warning", "Tukang Kayu", "Hanya pekerja Tukang Kayu yang dapat mengolah kayu.", 3800);
        return false;
    }
    if (GetPlayerState(playerid) != PLAYER_STATE_ONFOOT || gPlayer[playerid][pKnockedDown]) return false;
    if (gJobPlayer[playerid][jpWorkAct] != JOB_ACT_NONE || Inv_IsTxBusy(playerid) || ProgressBar_IsActive(playerid))
    {
        Hud_Notify(playerid, "warning", "Tukang Kayu", "Tunggu aktivitas sebelumnya selesai.", 3200);
        return false;
    }
    if (GetPlayerInterior(playerid) != 0 || GetPlayerVirtualWorld(playerid) != 0) return false;

    new bool:nearProc = false;
    for (new i = 0; i < JOB_LUMBER_PROC_COUNT; i++)
    {
        if (IsPlayerInRangeOfPoint(playerid, 3.5, gLumberProcCoords[i][0], gLumberProcCoords[i][1], gLumberProcCoords[i][2]))
        {
            nearProc = true;
            break;
        }
    }
    if (!nearProc) return false;

    if (Inv_FindSlotWithItem(playerid, JOB_ITEM_KAYU_LOG, 2) == -1)
    {
        Hud_Notify(playerid, "warning", "Olah Kayu", "Anda memerlukan minimal 2x Kayu Mentah dalam 1 slot untuk dikemas.", 3800);
        return true;
    }

    gJobPlayer[playerid][jpWorkAct] = JOB_ACT_KEMAS_KAYU;
    gJobPlayer[playerid][jpWorkNodeIdx] = -1;
    ApplyAnimation(playerid, "BD_FIRE", "wash_up", 4.1, true, false, false, false, 0, SYNC_ALL);
    if (!ProgressBar_Start(playerid, "Menggergaji & Mengemas Kayu...", JOB_KEMAS_DURATION_MS, "OnJobWorkProgressDone", gJobPlayer[playerid][jpSessionSeq], 0))
    {
        gJobPlayer[playerid][jpWorkAct] = JOB_ACT_NONE;
        JobWorker_ClearWorkAnim(playerid);
        Hud_Notify(playerid, "warning", "Tukang Kayu", "Proses lain masih berjalan.", 2600);
        return true;
    }
    return true;
}

forward OnJobWorkProgressDone(playerid, seq, unusedArg);
public OnJobWorkProgressDone(playerid, seq, unusedArg)
{
    #pragma unused unusedArg
    return OnJobWorkTimerDone(playerid, seq);
}

// Callback penyelesaian animasi kerja Miner & Lumberjack
public OnJobWorkTimerDone(playerid, seq)
{
    gJobPlayer[playerid][jpWorkTimer] = -1;
    if (!IsPlayerConnected(playerid) || !gPlayer[playerid][pLoggedIn] || gJobPlayer[playerid][jpSessionSeq] != seq)
    {
        return 1;
    }

    new E_JOB_WORK_ACT:act = gJobPlayer[playerid][jpWorkAct];
    new nodeIdx = gJobPlayer[playerid][jpWorkNodeIdx];
    gJobPlayer[playerid][jpWorkAct] = JOB_ACT_NONE;
    gJobPlayer[playerid][jpWorkNodeIdx] = -1;
    JobWorker_ClearWorkAnim(playerid);
    Hud_StopProgress(playerid, false);

    if (gPlayer[playerid][pKnockedDown]) return 1;

    switch (act)
    {
        case JOB_ACT_MINE:
        {
            if (nodeIdx >= 0 && nodeIdx < JOB_MINER_STONE_COUNT)
            {
                gMinerNodeCd[playerid][nodeIdx] = JOB_NODE_COOLDOWN_SEC;
            }
            Inv_JobGrantItem(playerid, JOB_ITEM_BATU_KOTOR, 2, "Tambang Batu", "OnJobMinerGrantDone", 1);
        }
        case JOB_ACT_WASH:
        {
            new slot = Inv_FindSlotWithItem(playerid, JOB_ITEM_BATU_KOTOR, 2);
            if (slot == -1)
            {
                Hud_Notify(playerid, "warning", "Cuci Batu", "Batu Kotor Anda tidak lagi mencukupi.", 3600);
                return 1;
            }
            Inv_JobConsumeItem(playerid, slot, JOB_ITEM_BATU_KOTOR, 2, "Cuci Batu Tambang", "OnJobMinerWashConsumeDone", seq);
        }
        case JOB_ACT_LEBUR:
        {
            new slot = Inv_FindSlotWithItem(playerid, JOB_ITEM_BATU_BERSIH, 2);
            if (slot == -1)
            {
                Hud_Notify(playerid, "warning", "Peleburan", "Batu Bersih Anda tidak lagi mencukupi.", 3600);
                return 1;
            }
            Inv_JobConsumeItem(playerid, slot, JOB_ITEM_BATU_BERSIH, 2, "Lebur Batu Tambang", "OnJobMinerLeburConsumeDone", seq);
        }
        case JOB_ACT_CHOP:
        {
            if (nodeIdx >= 0 && nodeIdx < JOB_LUMBER_TREE_COUNT)
            {
                gLumberNodeCd[playerid][nodeIdx] = JOB_NODE_COOLDOWN_SEC;
            }
            Inv_JobGrantItem(playerid, JOB_ITEM_KAYU_LOG, 2, "Tebang Kayu", "OnJobLumberGrantDone", 1);
        }
        case JOB_ACT_KEMAS_KAYU:
        {
            new slot = Inv_FindSlotWithItem(playerid, JOB_ITEM_KAYU_LOG, 2);
            if (slot == -1)
            {
                Hud_Notify(playerid, "warning", "Olah Kayu", "Kayu Mentah Anda tidak lagi mencukupi.", 3600);
                return 1;
            }
            Inv_JobConsumeItem(playerid, slot, JOB_ITEM_KAYU_LOG, 2, "Olah Kayu Mentah", "OnJobLumberConsumeDone", seq);
        }
        default: {}
    }
    return 1;
}

public OnJobMinerWashConsumeDone(charId, playerid, ok, extraArg)
{
    #pragma unused charId
    if (ok != 1 || playerid == INVALID_PLAYER_ID || !IsPlayerConnected(playerid) || gJobPlayer[playerid][jpSessionSeq] != extraArg)
    {
        return 1;
    }
    Inv_JobGrantItem(playerid, JOB_ITEM_BATU_BERSIH, 2, "Hasil Cuci Batu", "OnJobMinerGrantDone", 2);
    return 1;
}

public OnJobMinerLeburConsumeDone(charId, playerid, ok, extraArg)
{
    #pragma unused charId
    if (ok != 1 || playerid == INVALID_PLAYER_ID || !IsPlayerConnected(playerid) || gJobPlayer[playerid][jpSessionSeq] != extraArg)
    {
        return 1;
    }
    // 35% peluang dapat Emas Murni ($320), 65% dapat 2x Besi Olahan ($280) — 100% single-flight atomik!
    if (random(100) < 35)
    {
        Inv_JobGrantItem(playerid, JOB_ITEM_EMAS, 1, "Peleburan Emas Murni", "OnJobMinerGrantDone", 4);
    }
    else
    {
        Inv_JobGrantItem(playerid, JOB_ITEM_BESI, 2, "Peleburan Besi Olahan", "OnJobMinerGrantDone", 3);
    }
    return 1;
}

public OnJobMinerGrantDone(charId, playerid, ok, extraArg)
{
    #pragma unused charId
    if (ok != 1 || playerid == INVALID_PLAYER_ID || !IsPlayerConnected(playerid)) return 1;
    JobWorker_AddExp(playerid, (extraArg >= 3) ? 3 : 1);
    switch (extraArg)
    {
        case 1: Hud_Notify(playerid, "success", "Penambang", "Mendapat +2x Batu Kotor! Cuci di sungai tambang (/cuci) lalu lebur.", 4200);
        case 2: Hud_Notify(playerid, "success", "Cuci Batu", "Berhasil mencuci -> +2x Batu Bersih! Bawa ke tungku peleburan (/lebur).", 4200);
        case 3: Hud_Notify(playerid, "success", "Peleburan", "Berhasil melebur -> +2x Besi Olahan! Jual di Pasar Hasil Tambang (#3).", 4500);
        case 4: Hud_Notify(playerid, "success", "Jackpot Emas!", "Luar biasa! Peleburan menghasilkan +1x Emas Murni! Jual di Pasar Tambang (#3).", 5000);
    }
    return 1;
}

public OnJobLumberConsumeDone(charId, playerid, ok, extraArg)
{
    #pragma unused charId
    if (ok != 1 || playerid == INVALID_PLAYER_ID || !IsPlayerConnected(playerid) || gJobPlayer[playerid][jpSessionSeq] != extraArg)
    {
        return 1;
    }
    Inv_JobGrantItem(playerid, JOB_ITEM_KAYU_KEMAS, 2, "Hasil Kemas Kayu", "OnJobLumberGrantDone", 2);
    return 1;
}

public OnJobLumberGrantDone(charId, playerid, ok, extraArg)
{
    #pragma unused charId
    if (ok != 1 || playerid == INVALID_PLAYER_ID || !IsPlayerConnected(playerid)) return 1;
    JobWorker_AddExp(playerid, (extraArg == 2) ? 3 : 1);
    if (extraArg == 1)
    {
        Hud_Notify(playerid, "success", "Tukang Kayu", "Mendapat +2x Kayu Mentah! Olah & kemas di pos gergaji (/kemaskayu).", 4200);
    }
    else
    {
        Hud_Notify(playerid, "success", "Olah Kayu", "Berhasil mengemas -> +2x Kayu Kemas! Jual di Pasar Kayu Kemas (#6).", 4500);
    }
    return 1;
}

// =========================================================================
// 3. SUPIR BUS (3 Rute Terminal Desa -> RaceCP Halte -> Upah Atomik)
// =========================================================================
static stock JobBus_GetRouteStepCount(routeId)
{
    switch (routeId)
    {
        case 1: return 6; // 5 halte + terminal
        case 2: return 7; // 6 halte + terminal
        case 3: return 5; // 4 halte + terminal
    }
    return 0;
}

static stock JobBus_GetStepCoord(routeId, step, &Float:x, &Float:y, &Float:z)
{
    switch (routeId)
    {
        case 1: { x = gBusRouteAirport[step][0];  y = gBusRouteAirport[step][1];  z = gBusRouteAirport[step][2]; }
        case 2: { x = gBusRouteKanpol[step][0];   y = gBusRouteKanpol[step][1];   z = gBusRouteKanpol[step][2]; }
        case 3: { x = gBusRouteHospital[step][0]; y = gBusRouteHospital[step][1]; z = gBusRouteHospital[step][2]; }
    }
}

static stock JobBus_ShowCurrentCP(playerid)
{
    new routeId = gJobPlayer[playerid][jpBusRoute];
    new step = gJobPlayer[playerid][jpBusStep];
    new total = JobBus_GetRouteStepCount(routeId);
    if (step < 0 || step >= total) return;

    new Float:x, Float:y, Float:z;
    JobBus_GetStepCoord(routeId, step, x, y, z);
    if (step + 1 < total)
    {
        new Float:nx, Float:ny, Float:nz;
        JobBus_GetStepCoord(routeId, step + 1, nx, ny, nz);
        SetPlayerRaceCheckpoint(playerid, CP_TYPE_GROUND_NORMAL, x, y, z, nx, ny, nz, 5.5);
    }
    else
    {
        SetPlayerRaceCheckpoint(playerid, CP_TYPE_GROUND_FINISH, x, y, z, x, y, z, 5.5);
    }
}

stock bool:JobBus_Start(playerid, routeId)
{
    if (gPlayer[playerid][pJobId] != JOB_BUS)
    {
        Hud_Notify(playerid, "warning", "Supir Bus", "Anda harus mengambil pekerjaan Supir Bus di Disnaker terlebih dahulu.", 4200);
        return false;
    }
    if (routeId < 1 || routeId > 3)
    {
        Hud_Notify(playerid, "warning", "Supir Bus", "Pilih rute 1 (Bandara), 2 (Kantor Polisi), atau 3 (Rumah Sakit).", 4000);
        return false;
    }
    if (gJobPlayer[playerid][jpBusActive])
    {
        JobBus_Cancel(playerid, "Bus dikembalikan ke Terminal Desa.", false);
        return true;
    }
    if (gJobPlayer[playerid][jpDelivActive])
    {
        Hud_Notify(playerid, "warning", "Supir Bus", "Selesaikan atau batalkan Sidejob Kurir Paket terlebih dahulu (/batalkurir).", 4000);
        return false;
    }
    if (GetPlayerState(playerid) != PLAYER_STATE_ONFOOT || gPlayer[playerid][pKnockedDown])
    {
        Hud_Notify(playerid, "warning", "Supir Bus", "Turun dari kendaraan terlebih dahulu di Terminal Bus Desa.", 3800);
        return false;
    }

    new dIdx = routeId - 1;
    if (!IsPlayerInRangeOfPoint(playerid, 12.0, gBusDepotCoords[dIdx][0], gBusDepotCoords[dIdx][1], gBusDepotCoords[dIdx][2]))
    {
        Hud_Notify(playerid, "warning", "Terminal Bus", "Datangi Terminal Bus Desa terlebih dahulu untuk mengambil unit Bus.", 4000);
        return false;
    }

    new c1 = (routeId == 1) ? 0 : (routeId == 2 ? 13 : 6);
    new c2 = (routeId == 1) ? 1 : (routeId == 2 ? 13 : 1);
    new vid = Veh_SpawnJobVehicle(
        playerid, 431,
        gBusDepotCoords[dIdx][0], gBusDepotCoords[dIdx][1], gBusDepotCoords[dIdx][2], gBusDepotCoords[dIdx][3],
        c1, c2, "BUS-KI"
    );
    if (vid == INVALID_VEHICLE_ID)
    {
        Hud_Notify(playerid, "error", "Supir Bus", "Gagal mengeluarkan armada Bus. Coba beberapa saat lagi.", 4000);
        return false;
    }

    gJobPlayer[playerid][jpBusActive] = true;
    gJobPlayer[playerid][jpBusRoute] = routeId;
    gJobPlayer[playerid][jpBusStep] = 0;
    gJobPlayer[playerid][jpBusVehId] = vid;
    gJobPlayer[playerid][jpBusWaiting] = false;
    gJobPlayer[playerid][jpBusExitSec] = 0;
    JobBus_ShowCurrentCP(playerid);

    new msg[128];
    format(msg, sizeof(msg), "Rute Bus #%d dimulai! Ikuti checkpoint merah dari halte ke halte lalu kembali ke Terminal.", routeId);
    Hud_Notify(playerid, "success", "Supir Bus", msg, 5000);
    return true;
}

stock bool:JobBus_OnEnterRaceCP(playerid)
{
    if (!gJobPlayer[playerid][jpBusActive] || gJobPlayer[playerid][jpBusWaiting])
    {
        return false;
    }
    if (GetPlayerState(playerid) != PLAYER_STATE_DRIVER || GetPlayerVehicleID(playerid) != gJobPlayer[playerid][jpBusVehId])
    {
        Hud_Notify(playerid, "warning", "Supir Bus", "Anda harus mengemudikan Bus dinas Anda untuk masuk ke halte!", 3800);
        return true;
    }

    new routeId = gJobPlayer[playerid][jpBusRoute];
    new step = gJobPlayer[playerid][jpBusStep];
    new total = JobBus_GetRouteStepCount(routeId);
    DisablePlayerRaceCheckpoint(playerid);

    if (step + 1 >= total)
    {
        // Tiba kembali di Terminal Desa -> Bayar upah atomik via Econ_Credit!
        new pay = (routeId == 1) ? JOB_BUS_PAY_AIRPORT : (routeId == 2 ? JOB_BUS_PAY_KANPOL : JOB_BUS_PAY_HOSPITAL);
        new seq = gJobPlayer[playerid][jpSessionSeq];
        JobBus_Cancel(playerid, "", true);
        if (!Econ_Credit(playerid, ECON_WALLET_CASH, pay, "job_bus", "Terminal Bus Kota Impian", "Upah rute Supir Bus selesai", "OnJobBusPayDone", (seq << 12) | (pay & 0xFFF)))
        {
            Hud_Notify(playerid, "warning", "Supir Bus", "Rute selesai, namun pembayaran sedang tertunda (transaksi aktif).", 4500);
        }
        return true;
    }

    // Berhenti 3 detik di halte untuk naik-turun penumpang
    gJobPlayer[playerid][jpBusWaiting] = true;
    TogglePlayerControllable(playerid, false);
    gJobPlayer[playerid][jpBusWaitTimer] = SetTimerEx("OnJobBusBoardDone", JOB_BUS_WAIT_SEC * 1000, false, "ii", playerid, gJobPlayer[playerid][jpSessionSeq]);
    Hud_StartProgress(playerid, "Menaikkan Penumpang Halte...", JOB_BUS_WAIT_SEC * 1000, false);

    new msg[112];
    format(msg, sizeof(msg), "Halte %d/%d — Menaikkan & menurunkan penumpang (3 detik)...", step + 1, total - 1);
    Hud_Notify(playerid, "info", "Halte Bus", msg, 3000);
    return true;
}

public OnJobBusBoardDone(playerid, seq)
{
    gJobPlayer[playerid][jpBusWaitTimer] = -1;
    if (!IsPlayerConnected(playerid) || !gJobPlayer[playerid][jpBusActive] || gJobPlayer[playerid][jpSessionSeq] != seq)
    {
        return 1;
    }
    gJobPlayer[playerid][jpBusWaiting] = false;
    TogglePlayerControllable(playerid, true);
    Hud_StopProgress(playerid, false);
    gJobPlayer[playerid][jpBusStep]++;
    JobBus_ShowCurrentCP(playerid);

    new total = JobBus_GetRouteStepCount(gJobPlayer[playerid][jpBusRoute]);
    if (gJobPlayer[playerid][jpBusStep] + 1 >= total)
    {
        Hud_Notify(playerid, "success", "Supir Bus", "Semua halte selesai! Kembali ke Terminal Desa untuk menerima upah.", 4500);
    }
    else
    {
        Hud_Notify(playerid, "info", "Supir Bus", "Penumpang naik! Lanjutkan perjalanan ke halte berikutnya.", 3500);
    }
    return 1;
}

public OnJobBusPayDone(charId, playerid, ok, extraArg)
{
    #pragma unused charId
    if (playerid == INVALID_PLAYER_ID || !IsPlayerConnected(playerid)) return 1;
    new pay = extraArg & 0xFFF;
    if (ok == 1)
    {
        JobWorker_AddExp(playerid, 10);
        new msg[128];
        format(msg, sizeof(msg), "Rute Bus selesai! Anda menerima upah tunai $%d (+10 EXP Kerja).", pay);
        Hud_Notify(playerid, "success", "Gaji Supir Bus", msg, 5200);
    }
    return 1;
}

// =========================================================================
// 4. KURIR PAKET SIDEJOB (Bebas Semua Warga — Boxville 609 -> 5 Rumah)
// =========================================================================
static stock JobDelivery_PickRandomHouses(playerid)
{
    new pool[JOB_DELIVERY_HOUSE_COUNT];
    for (new i = 0; i < JOB_DELIVERY_HOUSE_COUNT; i++) pool[i] = i;
    for (new i = JOB_DELIVERY_HOUSE_COUNT - 1; i > 0; i--)
    {
        new j = random(i + 1);
        new tmp = pool[i];
        pool[i] = pool[j];
        pool[j] = tmp;
    }
    for (new s = 0; s < JOB_DELIVERY_STOPS; s++)
    {
        gDelivRouteIdx[playerid][s] = pool[s];
    }
}

static stock JobDelivery_ShowCurrentCP(playerid)
{
    new step = gJobPlayer[playerid][jpDelivStep];
    if (step < 0 || step >= JOB_DELIVERY_STOPS) return;
    new hIdx = gDelivRouteIdx[playerid][step];
    Minimap_SetJobCheckpoint(playerid, gDeliveryHouses[hIdx][0], gDeliveryHouses[hIdx][1], gDeliveryHouses[hIdx][2], 2.4);
}

stock bool:JobDelivery_Start(playerid)
{
    if (gJobPlayer[playerid][jpDelivActive])
    {
        JobDelivery_Cancel(playerid, "Sidejob Kurir Paket dibatalkan dan mobil dikembalikan.", false);
        return true;
    }
    if (gJobPlayer[playerid][jpBusActive])
    {
        Hud_Notify(playerid, "warning", "Kurir Paket", "Selesaikan atau batalkan rute Supir Bus terlebih dahulu (/batalbus).", 4000);
        return false;
    }
    if (GetPlayerState(playerid) != PLAYER_STATE_ONFOOT || gPlayer[playerid][pKnockedDown])
    {
        Hud_Notify(playerid, "warning", "Kurir Paket", "Turun dari kendaraan terlebih dahulu di Depot Kurir Paket.", 3800);
        return false;
    }
    if (!IsPlayerInRangeOfPoint(playerid, 8.0, JOB_DELIVERY_DEPOT_X, JOB_DELIVERY_DEPOT_Y, JOB_DELIVERY_DEPOT_Z))
    {
        Hud_Notify(playerid, "warning", "Kurir Paket", "Datangi Depot Kurir Paket terlebih dahulu (gunakan GPS di Disnaker).", 4000);
        return false;
    }
    // REVISI 2026-12-09: cooldown Kurir Paket dinonaktifkan total — pemain boleh
    // langsung memulai shift berikutnya tanpa pesan "tunggu X detik".

    new vid = Veh_SpawnJobVehicle(
        playerid, 609,
        JOB_DELIVERY_VAN_X, JOB_DELIVERY_VAN_Y, JOB_DELIVERY_VAN_Z, JOB_DELIVERY_VAN_A,
        1, 126, "KURIR-KI"
    );
    if (vid == INVALID_VEHICLE_ID)
    {
        Hud_Notify(playerid, "error", "Kurir Paket", "Gagal menyiapkan van Kurir Paket. Coba sesaat lagi.", 4000);
        return false;
    }

    JobDelivery_PickRandomHouses(playerid);
    gJobPlayer[playerid][jpDelivActive] = true;
    gJobPlayer[playerid][jpDelivVehId] = vid;
    gJobPlayer[playerid][jpDelivStep] = 0;
    gJobPlayer[playerid][jpDelivReturning] = false;
    gJobPlayer[playerid][jpDelivCarrying] = false;
    gJobPlayer[playerid][jpDelivExitSec] = 0;
    JobDelivery_ShowCurrentCP(playerid);

    Hud_Notify(playerid, "success", "Kurir Paket Dimulai", "Antarkan 5 paket ke rumah bertanda merah! Turun dari van & gunakan Otot Mata (tahan ALT, klik kanan) ke van untuk angkat kardus.", 5500);
    return true;
}

stock bool:JobDelivery_ToggleCarryBox(playerid)
{
    if (!gJobPlayer[playerid][jpDelivActive] || gJobPlayer[playerid][jpDelivReturning]) return false;
    if (GetPlayerState(playerid) != PLAYER_STATE_ONFOOT) return false;
    new vid = gJobPlayer[playerid][jpDelivVehId];
    if (vid == INVALID_VEHICLE_ID || !IsValidVehicle(vid)) return false;

    new Float:vx, Float:vy, Float:vz;
    GetVehiclePos(vid, vx, vy, vz);
    if (!IsPlayerInRangeOfPoint(playerid, 4.5, vx, vy, vz)) return false;

    if (!gJobPlayer[playerid][jpDelivCarrying])
    {
        SetPlayerAttachedObject(playerid, JOB_ATTACH_SLOT, 1271, 1, 0.238, 0.473, -0.067, 1.1, 88.0, -177.4, 0.716, 0.573, 0.734);
        SetPlayerSpecialAction(playerid, SPECIAL_ACTION_CARRY);
        gJobPlayer[playerid][jpDelivCarrying] = true;
        Hud_Notify(playerid, "info", "Kurir Paket", "Kardus paket diangkat! Jalan kaki ke checkpoint merah depan rumah.", 3800);
    }
    else
    {
        JobWorker_ClearWorkAnim(playerid);
        gJobPlayer[playerid][jpDelivCarrying] = false;
        Hud_Notify(playerid, "info", "Kurir Paket", "Kardus paket ditaruh kembali ke van.", 3000);
    }
    return true;
}

stock bool:JobDelivery_OnEnterCP(playerid)
{
    if (!gJobPlayer[playerid][jpDelivActive] || gJobPlayer[playerid][jpDelivReturning])
    {
        return false;
    }
    if (GetPlayerState(playerid) != PLAYER_STATE_ONFOOT)
    {
        Hud_Notify(playerid, "warning", "Kurir Paket", "Turun dari van, ambil kardus lewat Otot Mata (tahan ALT dan klik kanan pada van), lalu antarkan ke depan rumah!", 4200);
        return true;
    }
    if (!gJobPlayer[playerid][jpDelivCarrying])
    {
        Hud_Notify(playerid, "warning", "Kurir Paket", "Ambil kardus paket dari van Anda terlebih dahulu lewat Otot Mata (tahan ALT dan klik kanan pada van)!", 4200);
        return true;
    }

    JobWorker_ClearWorkAnim(playerid);
    gJobPlayer[playerid][jpDelivCarrying] = false;
    gJobPlayer[playerid][jpDelivStep]++;
    DisablePlayerCheckpoint(playerid);

    if (gJobPlayer[playerid][jpDelivStep] < JOB_DELIVERY_STOPS)
    {
        JobDelivery_ShowCurrentCP(playerid);
        new msg[112];
        format(msg, sizeof(msg), "Paket %d/%d terkirim! Lanjut ke rumah pengiriman berikutnya.",
            gJobPlayer[playerid][jpDelivStep], JOB_DELIVERY_STOPS);
        Hud_Notify(playerid, "success", "Kurir Paket", msg, 4200);
    }
    else
    {
        gJobPlayer[playerid][jpDelivReturning] = true;
        SetPlayerRaceCheckpoint(playerid, CP_TYPE_GROUND_FINISH,
            JOB_DELIVERY_RET_X, JOB_DELIVERY_RET_Y, JOB_DELIVERY_RET_Z,
            JOB_DELIVERY_RET_X, JOB_DELIVERY_RET_Y, JOB_DELIVERY_RET_Z, 5.5);
        Hud_Notify(playerid, "success", "Semua Paket Terkirim!", "Kembalikan van ke Depot Kurir (checkpoint merah) untuk menerima upah $1.000!", 5500);
    }
    return true;
}

stock bool:JobDelivery_OnEnterRaceCP(playerid)
{
    if (!gJobPlayer[playerid][jpDelivActive] || !gJobPlayer[playerid][jpDelivReturning])
    {
        return false;
    }
    if (GetPlayerState(playerid) != PLAYER_STATE_DRIVER || GetPlayerVehicleID(playerid) != gJobPlayer[playerid][jpDelivVehId])
    {
        Hud_Notify(playerid, "warning", "Kurir Paket", "Kembalikan dengan mengendarai van Kurir Paket Anda ke titik depot!", 4000);
        return true;
    }

    new seq = gJobPlayer[playerid][jpSessionSeq];
    JobDelivery_Cancel(playerid, "", true);
    // Cooldown nonaktif: nilai tetap 0 sehingga shift berikutnya bisa langsung mulai.
    gJobPlayer[playerid][jpDelivCooldownSec] = 0;

    if (!Econ_Credit(playerid, ECON_WALLET_CASH, JOB_DELIVERY_REWARD, "job_delivery", "Kurir Paket Kota Impian", "Upah sidejob Kurir Paket selesai", "OnJobDeliveryPayDone", seq))
    {
        Hud_Notify(playerid, "warning", "Kurir Paket", "Pengantaran selesai, namun pembayaran tertunda (transaksi aktif).", 4500);
    }
    return true;
}

public OnJobDeliveryPayDone(charId, playerid, ok, extraArg)
{
    #pragma unused charId
    if (playerid == INVALID_PLAYER_ID || !IsPlayerConnected(playerid) || gJobPlayer[playerid][jpSessionSeq] != extraArg) return 1;
    if (ok == 1)
    {
        JobWorker_AddExp(playerid, 12);
        new msg[128];
        format(msg, sizeof(msg), "Sidejob Kurir Paket selesai! Anda menerima upah tunai $%d (+12 EXP Kerja).", JOB_DELIVERY_REWARD);
        Hud_Notify(playerid, "success", "Gaji Kurir Paket", msg, 5500);
    }
    return 1;
}

// =========================================================================
// Detak 1 Detik & Event Kendaraan Kerja
// =========================================================================
public Job_OnJobVehicleDestroyed(vehicleid)
{
    if (JobMain_OnVehicleDestroyed(vehicleid))
    {
        return 1;
    }
    if (Job3C_OnVehicleDestroyed(vehicleid))
    {
        return 1;
    }
    for (new idx = 0; idx < gConnectedCount; idx++)
    {
        new p = gConnectedPlayers[idx];
        if (!IsPlayerConnected(p)) continue;
        if (gJobPlayer[p][jpBusActive] && gJobPlayer[p][jpBusVehId] == vehicleid)
        {
            gJobPlayer[p][jpBusVehId] = INVALID_VEHICLE_ID;
            JobBus_Cancel(p, "Bus dinas Anda hancur; shift Supir Bus dibatalkan.", false);
            return 1;
        }
        if (gJobPlayer[p][jpDelivActive] && gJobPlayer[p][jpDelivVehId] == vehicleid)
        {
            gJobPlayer[p][jpDelivVehId] = INVALID_VEHICLE_ID;
            JobDelivery_Cancel(p, "Van Kurir Paket Anda hancur; pengantaran dibatalkan.", false);
            return 1;
        }
    }
    return 0;
}

stock JobWorker_OnPlayerStateChange(playerid, PLAYER_STATE:newstate, PLAYER_STATE:oldstate)
{
    if (gJobPlayer[playerid][jpBusActive])
    {
        if (newstate == PLAYER_STATE_DRIVER && GetPlayerVehicleID(playerid) == gJobPlayer[playerid][jpBusVehId])
        {
            gJobPlayer[playerid][jpBusExitSec] = 0;
        }
        else if (oldstate == PLAYER_STATE_DRIVER)
        {
            gJobPlayer[playerid][jpBusExitSec] = JOB_BUS_RETURN_SEC;
            Hud_Notify(playerid, "warning", "Supir Bus", "Kembali ke kemudi Bus dalam 60 detik atau shift dibatalkan!", 4500);
        }
    }
    if (gJobPlayer[playerid][jpDelivActive])
    {
        if (newstate == PLAYER_STATE_DRIVER && GetPlayerVehicleID(playerid) == gJobPlayer[playerid][jpDelivVehId])
        {
            gJobPlayer[playerid][jpDelivExitSec] = 0;
            if (gJobPlayer[playerid][jpDelivCarrying])
            {
                JobWorker_ClearWorkAnim(playerid);
                gJobPlayer[playerid][jpDelivCarrying] = false;
            }
        }
        else if (oldstate == PLAYER_STATE_DRIVER)
        {
            gJobPlayer[playerid][jpDelivExitSec] = JOB_DELIVERY_RETURN_SEC;
            if (!gJobPlayer[playerid][jpDelivReturning])
            {
                Hud_Notify(playerid, "info", "Kurir Paket", "Tahan ALT lalu klik kanan atau H di dekat van untuk mengangkat kardus paket.", 4200);
            }
        }
    }
}

public Job_OnSecondTick()
{
    SideJob_OnSecondTick();
    JobMain_OnSecondTick();
    Job3C_OnSecondTick();

    for (new idx = 0; idx < gConnectedCount; idx++)
    {
        new p = gConnectedPlayers[idx];
        if (!IsPlayerConnected(p) || !gPlayer[p][pLoggedIn]) continue;

        for (new i = 0; i < JOB_MINER_STONE_COUNT; i++)
        {
            if (gMinerNodeCd[p][i] > 0) gMinerNodeCd[p][i]--;
        }
        for (new i = 0; i < JOB_LUMBER_TREE_COUNT; i++)
        {
            if (gLumberNodeCd[p][i] > 0) gLumberNodeCd[p][i]--;
        }
        if (gJobPlayer[p][jpDelivCooldownSec] > 0)
        {
            gJobPlayer[p][jpDelivCooldownSec]--;
        }

        if (gJobPlayer[p][jpBusActive] && gJobPlayer[p][jpBusExitSec] > 0)
        {
            gJobPlayer[p][jpBusExitSec]--;
            if (gJobPlayer[p][jpBusExitSec] <= 0)
            {
                JobBus_Cancel(p, "Waktu kembali ke Bus habis (60 detik). Shift dibatalkan.", false);
            }
        }
        if (gJobPlayer[p][jpDelivActive] && gJobPlayer[p][jpDelivExitSec] > 0)
        {
            gJobPlayer[p][jpDelivExitSec]--;
            if (gJobPlayer[p][jpDelivExitSec] <= 0)
            {
                JobDelivery_Cancel(p, "Waktu meninggalkan van Kurir Paket habis (90 detik). Misi dibatalkan.", false);
            }
        }
    }
    return 1;
}
