#if defined _SRC_FACTIONS_CORE_INC
    #endinput
#endif
#define _SRC_FACTIONS_CORE_INC

// Inti Faksi (8 Faksi): Loader DB, Marker Dunia, Duty, Brankas Terpadu (`storages`),
// Kas Faksi Atomik (Econ_Charge/Econ_Credit), Garasi Dinas & Manajemen Anggota.

forward OnFactionsLoaded();
forward OnFactionVaultDepositDone(charId, playerid, ok, extraArg);
forward OnFactionVaultWithdrawDone(charId, playerid, ok, extraArg);
forward OnFactionDutyLogInserted(playerid, seq);

static stock FactionCore_DestroyLabel(&STREAMER_TAG_3D_TEXT_LABEL:id)
{
    if (id != STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID)
    {
        DestroyDynamic3DTextLabel(id);
        id = STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID;
    }
}

static stock FactionCore_DestroyPickup(&STREAMER_TAG_PICKUP:id)
{
    if (id != STREAMER_TAG_PICKUP:INVALID_STREAMER_ID)
    {
        DestroyDynamicPickup(id);
        id = STREAMER_TAG_PICKUP:INVALID_STREAMER_ID;
    }
}

static stock FactionCore_DestroyIcon(&STREAMER_TAG_MAP_ICON:id)
{
    if (id != STREAMER_TAG_MAP_ICON:INVALID_STREAMER_ID)
    {
        DestroyDynamicMapIcon(id);
        id = STREAMER_TAG_MAP_ICON:INVALID_STREAMER_ID;
    }
}

stock FactionCore_InitHandles()
{
    for (new f = 0; f <= FACTION_MAX_ID; f++)
    {
        gFactions[f][fdActive] = false;
        gFactions[f][fdId] = f;
        gFactions[f][fdDutyLbl] = STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID;
        gFactions[f][fdDutyPickup] = STREAMER_TAG_PICKUP:INVALID_STREAMER_ID;
        gFactions[f][fdBrankasLbl] = STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID;
        gFactions[f][fdBrankasPickup] = STREAMER_TAG_PICKUP:INVALID_STREAMER_ID;
        gFactions[f][fdGarageLbl] = STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID;
        gFactions[f][fdGaragePickup] = STREAMER_TAG_PICKUP:INVALID_STREAMER_ID;
        gFactions[f][fdMapIcon] = STREAMER_TAG_MAP_ICON:INVALID_STREAMER_ID;
    }
    gCompStoreLbl = STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID;
    gCompStorePickup = STREAMER_TAG_PICKUP:INVALID_STREAMER_ID;
    gKanabisOlahLbl = STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID;
    gUraniumMixLbl = STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID;
    gBlackMarketLbl = STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID;
    gBlackMarketPickup = STREAMER_TAG_PICKUP:INVALID_STREAMER_ID;
    gFederalJailLbl = STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID;
    for (new c = 0; c < FACTION_DISPATCH_MAX; c++)
    {
        gDispatchCalls[c][fcActive] = false;
        gDispatchCalls[c][fcId] = 0;
        gDispatchCalls[c][fcCallerPid] = INVALID_PLAYER_ID;
        gDispatchCalls[c][fcClaimedByPid] = INVALID_PLAYER_ID;
    }
    for (new g = 0; g < FACTION_ORDER_MAX; g++)
    {
        gGojekOrders[g][fcActive] = false;
        gGojekOrders[g][fcId] = 0;
        gGojekOrders[g][fcCallerPid] = INVALID_PLAYER_ID;
        gGojekOrders[g][fcClaimedByPid] = INVALID_PLAYER_ID;
        gTransOrders[g][fcActive] = false;
        gTransOrders[g][fcId] = 0;
        gTransOrders[g][fcCallerPid] = INVALID_PLAYER_ID;
        gTransOrders[g][fcClaimedByPid] = INVALID_PLAYER_ID;
    }
}

stock FactionCore_DestroyAll()
{
    for (new f = 1; f <= FACTION_MAX_ID; f++)
    {
        FactionCore_DestroyLabel(gFactions[f][fdDutyLbl]);
        FactionCore_DestroyPickup(gFactions[f][fdDutyPickup]);
        FactionCore_DestroyLabel(gFactions[f][fdBrankasLbl]);
        FactionCore_DestroyPickup(gFactions[f][fdBrankasPickup]);
        FactionCore_DestroyLabel(gFactions[f][fdGarageLbl]);
        FactionCore_DestroyPickup(gFactions[f][fdGaragePickup]);
        FactionCore_DestroyIcon(gFactions[f][fdMapIcon]);
        gFactions[f][fdActive] = false;
    }
    FactionCore_DestroyLabel(gCompStoreLbl);
    FactionCore_DestroyPickup(gCompStorePickup);
    FactionCore_DestroyLabel(gKanabisOlahLbl);
    FactionCore_DestroyLabel(gUraniumMixLbl);
    FactionCore_DestroyLabel(gBlackMarketLbl);
    FactionCore_DestroyPickup(gBlackMarketPickup);
    FactionCore_DestroyLabel(gFederalJailLbl);
}

stock FactionCore_ResetPlayer(playerid)
{
    if (gFactionPlayer[playerid][fpCrimeTimer] != -1)
    {
        KillTimer(gFactionPlayer[playerid][fpCrimeTimer]);
        gFactionPlayer[playerid][fpCrimeTimer] = -1;
    }
    gFactionPlayer[playerid][fpSessionSeq]++;
    gFactionPlayer[playerid][fpDuty] = false;
    gFactionPlayer[playerid][fpDutyStartTick] = 0;
    gFactionPlayer[playerid][fpShiftActionCount] = 0;
    gFactionPlayer[playerid][fpSavedSkin] = DEFAULT_SPAWN_SKIN;
    gFactionPlayer[playerid][fpCuffed] = false;
    gFactionPlayer[playerid][fpTxBusy] = false;
    gFactionPlayer[playerid][fpLastActionTick] = 0;
    gFactionPlayer[playerid][fpIcJailed] = false;
    gFactionPlayer[playerid][fpIcJailRemSec] = 0;
    gFactionPlayer[playerid][fpIcJailReason][0] = '\0';
    gFactionPlayer[playerid][fpCrimeAct] = CRIME_ACT_NONE;
    gFactionPlayer[playerid][fpCrimeNodeIdx] = -1;
    gFactionPlayer[playerid][fpPendAmount] = 0;
    gFactionPlayer[playerid][fpPendTargetPid] = INVALID_PLAYER_ID;
    gFactionPlayer[playerid][fpPendTargetCharId] = 0;
    gFactionPlayer[playerid][fpPendExtraId] = 0;
    gFactionPlayer[playerid][fpPendQty] = 0;
}

stock FactionCore_LoadFromDb()
{
    // Label statis Toko Komponen, Penjara Federal, Pengolahan Kanabis, Mixer Uranium & Pasar Gelap
    gCompStoreLbl = CreateDynamic3DTextLabel(
        "{F5C842}[TOKO KOMPONEN BENGKEL]\n{FFFFFF}Harga: $50 / pcs\n{38BDF8}Tekan ALT atau /belikomponen [jumlah]",
        0xFFFFFFFF, FACTION_COMP_STORE_X, FACTION_COMP_STORE_Y, FACTION_COMP_STORE_Z + 0.6, 14.0,
        INVALID_PLAYER_ID, INVALID_VEHICLE_ID, 1, 0, 0
    );
    gCompStorePickup = CreateDynamicPickup(1239, 23, FACTION_COMP_STORE_X, FACTION_COMP_STORE_Y, FACTION_COMP_STORE_Z, 0, 0);

    gFederalJailLbl = CreateDynamic3DTextLabel(
        "{38BDF8}[PENJARA FEDERAL KOTA IMPIAN]\n{FFFFFF}Area Tugas SAPD (/penjara & /bebaskan)",
        0xFFFFFFFF, FACTION_FEDERAL_RELEASE_X, FACTION_FEDERAL_RELEASE_Y, FACTION_FEDERAL_RELEASE_Z + 0.6, 15.0,
        INVALID_PLAYER_ID, INVALID_VEHICLE_ID, 1, 0, 0
    );

    gKanabisOlahLbl = CreateDynamic3DTextLabel(
        "{EF4444}[PENGOLAHAN KANABIS]\n{FFFFFF}2x Daun Kanabis -> 2x Paket Kanabis\n{F5C842}Tekan ALT atau /olahkanabis",
        0xFFFFFFFF, CRIME_KANABIS_OLAH_X, CRIME_KANABIS_OLAH_Y, CRIME_KANABIS_OLAH_Z + 0.6, 12.0,
        INVALID_PLAYER_ID, INVALID_VEHICLE_ID, 1, 0, 0
    );
    gUraniumMixLbl = CreateDynamic3DTextLabel(
        "{EF4444}[MIXER URANIUM]\n{FFFFFF}2x Bijih Uranium -> 2x Kapsul Uranium\n{F5C842}Tekan ALT atau /olahuranium",
        0xFFFFFFFF, CRIME_URANIUM_MIX_X, CRIME_URANIUM_MIX_Y, CRIME_URANIUM_MIX_Z + 0.6, 12.0,
        INVALID_PLAYER_ID, INVALID_VEHICLE_ID, 1, 0, 0
    );
    gBlackMarketLbl = CreateDynamic3DTextLabel(
        "{EF4444}[PENGEPUL PASAR GELAP]\n{FFFFFF}Jual Paket Kanabis ($420) & Kapsul Uranium ($550)\n{F5C842}Tekan ALT atau /jualgelap",
        0xFFFFFFFF, CRIME_BLACKMARKET_X, CRIME_BLACKMARKET_Y, CRIME_BLACKMARKET_Z + 0.6, 12.0,
        INVALID_PLAYER_ID, INVALID_VEHICLE_ID, 1, 0, 0
    );
    gBlackMarketPickup = CreateDynamicPickup(1274, 23, CRIME_BLACKMARKET_X, CRIME_BLACKMARKET_Y, CRIME_BLACKMARKET_Z, 0, 0);

    if (!Db_IsConnected())
    {
        print("[FACTION] DB belum terhubung; tabel factions dilewati.");
        return;
    }

    mysql_tquery(
        gDbHandle,
        "SELECT id, code, name, short_tag, color_hex, vault_balance, duty_x, duty_y, duty_z, " \
        "brankas_x, brankas_y, brankas_z, garage_x, garage_y, garage_z, spawn_x, spawn_y, spawn_z, spawn_a, " \
        "duty_skin, veh_model, veh_color1, veh_color2 FROM factions WHERE active=1 ORDER BY id ASC",
        "OnFactionsLoaded", ""
    );
}

public OnFactionsLoaded()
{
    new rows = cache_num_rows();
    new loaded = 0;
    for (new r = 0; r < rows; r++)
    {
        new fid = 0;
        cache_get_value_name_int(r, "id", fid);
        if (fid < 1 || fid > FACTION_MAX_ID) continue;

        gFactions[fid][fdActive] = true;
        gFactions[fid][fdId] = fid;
        cache_get_value_name(r, "code", gFactions[fid][fdCode], 25);
        cache_get_value_name(r, "name", gFactions[fid][fdName], 65);
        cache_get_value_name(r, "short_tag", gFactions[fid][fdTag], 17);
        cache_get_value_name(r, "color_hex", gFactions[fid][fdColorHex], 17);
        cache_get_value_name_int(r, "vault_balance", gFactions[fid][fdVaultBalance]);
        cache_get_value_name_float(r, "duty_x", gFactions[fid][fdDutyX]);
        cache_get_value_name_float(r, "duty_y", gFactions[fid][fdDutyY]);
        cache_get_value_name_float(r, "duty_z", gFactions[fid][fdDutyZ]);
        cache_get_value_name_float(r, "brankas_x", gFactions[fid][fdBrankasX]);
        cache_get_value_name_float(r, "brankas_y", gFactions[fid][fdBrankasY]);
        cache_get_value_name_float(r, "brankas_z", gFactions[fid][fdBrankasZ]);
        cache_get_value_name_float(r, "garage_x", gFactions[fid][fdGarageX]);
        cache_get_value_name_float(r, "garage_y", gFactions[fid][fdGarageY]);
        cache_get_value_name_float(r, "garage_z", gFactions[fid][fdGarageZ]);
        cache_get_value_name_float(r, "spawn_x", gFactions[fid][fdSpawnX]);
        cache_get_value_name_float(r, "spawn_y", gFactions[fid][fdSpawnY]);
        cache_get_value_name_float(r, "spawn_z", gFactions[fid][fdSpawnZ]);
        cache_get_value_name_float(r, "spawn_a", gFactions[fid][fdSpawnA]);
        cache_get_value_name_int(r, "duty_skin", gFactions[fid][fdDutySkin]);
        cache_get_value_name_int(r, "veh_model", gFactions[fid][fdVehModel]);
        cache_get_value_name_int(r, "veh_color1", gFactions[fid][fdVehColor1]);
        cache_get_value_name_int(r, "veh_color2", gFactions[fid][fdVehColor2]);

        new lbl[160];
        format(lbl, sizeof(lbl), "{F5C842}[PANEL DUTY · %s]\n{FFFFFF}%s\n{38BDF8}Tekan ALT: Panel Duty · /duty: Toggle Cepat",
            gFactions[fid][fdTag], gFactions[fid][fdName]);
        gFactions[fid][fdDutyLbl] = CreateDynamic3DTextLabel(
            lbl, 0xFFFFFFFF, gFactions[fid][fdDutyX], gFactions[fid][fdDutyY], gFactions[fid][fdDutyZ] + 0.5, 14.0,
            INVALID_PLAYER_ID, INVALID_VEHICLE_ID, 1, 0, 0
        );
        gFactions[fid][fdDutyPickup] = CreateDynamicPickup(1275, 23, gFactions[fid][fdDutyX], gFactions[fid][fdDutyY], gFactions[fid][fdDutyZ], 0, 0);

        format(lbl, sizeof(lbl), "{F5C842}[BRANKAS · %s]\n{FFFFFF}Penyimpanan Terpadu Faksi\n{38BDF8}Tekan ALT atau /brankas",
            gFactions[fid][fdTag]);
        gFactions[fid][fdBrankasLbl] = CreateDynamic3DTextLabel(
            lbl, 0xFFFFFFFF, gFactions[fid][fdBrankasX], gFactions[fid][fdBrankasY], gFactions[fid][fdBrankasZ] + 0.5, 12.0,
            INVALID_PLAYER_ID, INVALID_VEHICLE_ID, 1, 0, 0
        );
        gFactions[fid][fdBrankasPickup] = CreateDynamicPickup(1274, 23, gFactions[fid][fdBrankasX], gFactions[fid][fdBrankasY], gFactions[fid][fdBrankasZ], 0, 0);

        format(lbl, sizeof(lbl), "{38BDF8}[GARASI DINAS · %s]\n{FFFFFF}Kendaraan Operasional Faksi\n{F5C842}Tekan ALT atau /fveh",
            gFactions[fid][fdTag]);
        gFactions[fid][fdGarageLbl] = CreateDynamic3DTextLabel(
            lbl, 0xFFFFFFFF, gFactions[fid][fdGarageX], gFactions[fid][fdGarageY], gFactions[fid][fdGarageZ] + 0.5, 14.0,
            INVALID_PLAYER_ID, INVALID_VEHICLE_ID, 1, 0, 0
        );
        gFactions[fid][fdGaragePickup] = CreateDynamicPickup(1239, 23, gFactions[fid][fdGarageX], gFactions[fid][fdGarageY], gFactions[fid][fdGarageZ], 0, 0);

        new iconId = 58;
        switch (fid)
        {
            case FACTION_SAPD: iconId = 30;
            case FACTION_EMS: iconId = 22;
            case FACTION_PEMERINTAH: iconId = 56;
            case FACTION_BENGKEL: iconId = 27;
            case FACTION_PEDAGANG: iconId = 50;
            case FACTION_GOJEK, FACTION_TRANS: iconId = 55;
            case FACTION_FAMILIES: iconId = 23;
        }
        gFactions[fid][fdMapIcon] = CreateDynamicMapIcon(
            gFactions[fid][fdDutyX], gFactions[fid][fdDutyY], gFactions[fid][fdDutyZ],
            iconId, 0, 0, 0, -1, 250.0, MAPICON_LOCAL
        );
        loaded++;
    }
    printf("[FACTION] Memuat %d faksi resmi beserta Duty, Brankas & Garasi Dinas.", loaded);
    return 1;
}

public bool:Faction_IsNearOwnBrankas(playerid, factionId)
{
    if (factionId < 1 || factionId > FACTION_MAX_ID || !gFactions[factionId][fdActive]) return false;
    if (gPlayer[playerid][pFactionId] != factionId) return false;
    return (GetPlayerInterior(playerid) == 0 && GetPlayerVirtualWorld(playerid) == 0
        && IsPlayerInRangeOfPoint(playerid, 5.5, gFactions[factionId][fdBrankasX], gFactions[factionId][fdBrankasY], gFactions[factionId][fdBrankasZ]));
}

// =========================================================================
// Log Duty & Kegiatan Per-Faksi (`faction_duty_logs`) + Antrean Dispatch/Order
// =========================================================================
stock FactionCore_GetDutyElapsedSec(playerid)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS || !gFactionPlayer[playerid][fpDuty] || gFactionPlayer[playerid][fpDutyStartTick] == 0)
    {
        return 0;
    }
    new diff = GetTickCount() - gFactionPlayer[playerid][fpDutyStartTick];
    return (diff > 0) ? (diff / 1000) : 0;
}

stock FactionCore_LogDutyActivity(factionId, playerid, const actionType[], const summary[], durationSec = 0)
{
    if (!Db_IsConnected() || factionId < 1 || factionId > FACTION_MAX_ID) return;
    if (playerid < 0 || playerid >= MAX_PLAYERS || !IsPlayerConnected(playerid) || gPlayer[playerid][pCharId] <= 0) return;

    new pName[MAX_PLAYER_NAME + 1], cleanType[25], cleanSum[176];
    Player_GetRpName(playerid, pName, sizeof(pName));
    Econ_SanitizeText(actionType, cleanType, sizeof(cleanType));
    Econ_SanitizeText(summary, cleanSum, sizeof(cleanSum));
    if (cleanSum[0] == '\0') format(cleanSum, sizeof(cleanSum), "-");

    static q[512];
    mysql_format(gDbHandle, q, sizeof(q),
        "INSERT INTO faction_duty_logs (faction_id, char_id, char_name, action_type, summary, duration_sec) " \
        "VALUES (%d, %d, '%e', '%e', '%e', %d)",
        factionId, gPlayer[playerid][pCharId], pName, cleanType, cleanSum, durationSec);
    mysql_tquery(gDbHandle, q, "OnFactionDutyLogInserted", "ii", playerid, gFactionPlayer[playerid][fpSessionSeq]);
}

public OnFactionDutyLogInserted(playerid, seq)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS || !IsPlayerConnected(playerid) || gFactionPlayer[playerid][fpSessionSeq] != seq) return 1;
    if (gPlayer[playerid][pFactionUiOpen])
    {
        Faction_SendUiLogs(playerid);
    }
    return 1;
}

stock FactionCore_OnDisconnectDutyLog(playerid)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS || !gPlayer[playerid][pLoggedIn] || !gFactionPlayer[playerid][fpDuty]) return;
    new fid = gPlayer[playerid][pFactionId];
    if (fid < 1 || fid > FACTION_MAX_ID) return;
    new sec = FactionCore_GetDutyElapsedSec(playerid);
    new sum[144];
    format(sum, sizeof(sum), "Shift berakhir (keluar kota) — durasi %d mnt %d dtk · %d kegiatan",
        sec / 60, sec % 60, gFactionPlayer[playerid][fpShiftActionCount]);
    FactionCore_LogDutyActivity(fid, playerid, "duty_end", sum, sec);
}

stock FactionCore_AddDispatch911(callerPid, const msg[])
{
    new slot = 0;
    for (new i = 0; i < FACTION_DISPATCH_MAX; i++)
    {
        if (!gDispatchCalls[i][fcActive])
        {
            slot = i;
            break;
        }
        if (gDispatchCalls[i][fcId] < gDispatchCalls[slot][fcId]) slot = i;
    }
    gDispatchSeq++;
    gDispatchCalls[slot][fcActive] = true;
    gDispatchCalls[slot][fcId] = gDispatchSeq;
    gDispatchCalls[slot][fcCallerPid] = callerPid;
    Player_GetRpName(callerPid, gDispatchCalls[slot][fcCallerName], MAX_PLAYER_NAME + 1);
    Econ_SanitizeText(msg, gDispatchCalls[slot][fcMessage], 96);
    GetPlayerPos(callerPid, gDispatchCalls[slot][fcPosX], gDispatchCalls[slot][fcPosY], gDispatchCalls[slot][fcPosZ]);
    gDispatchCalls[slot][fcClaimedByPid] = INVALID_PLAYER_ID;
    return gDispatchSeq;
}

stock FactionCore_AddGojekOrder(callerPid, const msg[])
{
    new slot = 0;
    for (new i = 0; i < FACTION_ORDER_MAX; i++)
    {
        if (!gGojekOrders[i][fcActive])
        {
            slot = i;
            break;
        }
        if (gGojekOrders[i][fcId] < gGojekOrders[slot][fcId]) slot = i;
    }
    gGojekOrderSeq++;
    gGojekOrders[slot][fcActive] = true;
    gGojekOrders[slot][fcId] = gGojekOrderSeq;
    gGojekOrders[slot][fcCallerPid] = callerPid;
    Player_GetRpName(callerPid, gGojekOrders[slot][fcCallerName], MAX_PLAYER_NAME + 1);
    Econ_SanitizeText(msg, gGojekOrders[slot][fcMessage], 96);
    GetPlayerPos(callerPid, gGojekOrders[slot][fcPosX], gGojekOrders[slot][fcPosY], gGojekOrders[slot][fcPosZ]);
    gGojekOrders[slot][fcClaimedByPid] = INVALID_PLAYER_ID;
    return gGojekOrderSeq;
}

stock FactionCore_AddTransOrder(callerPid, const msg[])
{
    new slot = 0;
    for (new i = 0; i < FACTION_ORDER_MAX; i++)
    {
        if (!gTransOrders[i][fcActive])
        {
            slot = i;
            break;
        }
        if (gTransOrders[i][fcId] < gTransOrders[slot][fcId]) slot = i;
    }
    gTransOrderSeq++;
    gTransOrders[slot][fcActive] = true;
    gTransOrders[slot][fcId] = gTransOrderSeq;
    gTransOrders[slot][fcCallerPid] = callerPid;
    Player_GetRpName(callerPid, gTransOrders[slot][fcCallerName], MAX_PLAYER_NAME + 1);
    Econ_SanitizeText(msg, gTransOrders[slot][fcMessage], 96);
    GetPlayerPos(callerPid, gTransOrders[slot][fcPosX], gTransOrders[slot][fcPosY], gTransOrders[slot][fcPosZ]);
    gTransOrders[slot][fcClaimedByPid] = INVALID_PLAYER_ID;
    return gTransOrderSeq;
}

// =========================================================================
// Duty Toggle, Brankas Terpadu (`storages`), Garasi Dinas, Kas Faksi Atomik
// =========================================================================
stock bool:FactionCore_ToggleDuty(playerid, bool:requireLocation = true)
{
    new fid = gPlayer[playerid][pFactionId];
    if (fid < 1 || fid > FACTION_MAX_ID || !gFactions[fid][fdActive])
    {
        Hud_Notify(playerid, "warning", "Faksi", "Anda belum tergabung dalam faksi mana pun.", 3800);
        return false;
    }
    // Mulai shift (ON DUTY) wajib di titik Duty markas; akhiri shift (OFF DUTY) boleh kapan saja
    if (!gFactionPlayer[playerid][fpDuty] && requireLocation
        && !IsPlayerInRangeOfPoint(playerid, 6.0, gFactions[fid][fdDutyX], gFactions[fid][fdDutyY], gFactions[fid][fdDutyZ]))
    {
        Hud_Notify(playerid, "warning", "Duty Faksi", "Datangi titik Panel Duty markas faksi Anda (gunakan GPS di /faksi) untuk memulai shift.", 4500);
        if (gPlayer[playerid][pFactionUiOpen])
        {
            Faction_SendUiFeedback(playerid, false, "Datangi titik Duty markas faksi Anda (<= 6m) untuk memulai shift ON DUTY.");
        }
        return false;
    }

    if (!gFactionPlayer[playerid][fpDuty])
    {
        gFactionPlayer[playerid][fpSavedSkin] = GetPlayerSkin(playerid);
        gFactionPlayer[playerid][fpDuty] = true;
        gFactionPlayer[playerid][fpDutyStartTick] = GetTickCount();
        gFactionPlayer[playerid][fpShiftActionCount] = 0;
        SetPlayerSkin(playerid, gFactions[fid][fdDutySkin]);
        if (fid == FACTION_SAPD)
        {
            SetPlayerArmour(playerid, 100.0);
            gPlayer[playerid][pArmour] = 100.0;
        }
        new rName[32], logSum[144], msg[128];
        Faction_GetRankName(fid, gPlayer[playerid][pFactionRank], rName, sizeof(rName));
        format(logSum, sizeof(logSum), "Memulai shift ON DUTY (%s · Rank %d)", rName, gPlayer[playerid][pFactionRank]);
        FactionCore_LogDutyActivity(fid, playerid, "duty_start", logSum, 0);
        format(msg, sizeof(msg), "Anda kini ON DUTY sebagai anggota %s [%s].", gFactions[fid][fdName], gFactions[fid][fdTag]);
        Hud_Notify(playerid, "success", "Duty Aktif", msg, 4500);
        if (gPlayer[playerid][pFactionUiOpen]) Faction_SendUiFeedback(playerid, true, msg);
    }
    else
    {
        new elapsedSec = FactionCore_GetDutyElapsedSec(playerid);
        new actionsDone = gFactionPlayer[playerid][fpShiftActionCount];
        gFactionPlayer[playerid][fpDuty] = false;
        gFactionPlayer[playerid][fpDutyStartTick] = 0;
        gFactionPlayer[playerid][fpShiftActionCount] = 0;
        SetPlayerSkin(playerid, gPlayer[playerid][pSkin]);

        new logSum[144], msg[144];
        format(logSum, sizeof(logSum), "Menyelesaikan shift OFF DUTY — durasi %d mnt %d dtk · %d kegiatan",
            elapsedSec / 60, elapsedSec % 60, actionsDone);
        FactionCore_LogDutyActivity(fid, playerid, "duty_end", logSum, elapsedSec);
        format(msg, sizeof(msg), "Shift selesai (%d mnt %d dtk, %d kegiatan tercatat di Log Duty).",
            elapsedSec / 60, elapsedSec % 60, actionsDone);
        Hud_Notify(playerid, "info", "Duty Selesai", msg, 4500);
        if (gPlayer[playerid][pFactionUiOpen]) Faction_SendUiFeedback(playerid, true, msg);
    }
    Hud_SyncPlayer(playerid, true);
    if (gPlayer[playerid][pFactionUiOpen]) Faction_SendUiState(playerid);
    return true;
}

stock bool:FactionCore_OpenBrankas(playerid)
{
    new fid = gPlayer[playerid][pFactionId];
    if (fid < 1 || fid > FACTION_MAX_ID || !gFactions[fid][fdActive])
    {
        Hud_Notify(playerid, "warning", "Brankas Faksi", "Anda bukan anggota faksi.", 3600);
        return false;
    }
    if (!Faction_IsNearOwnBrankas(playerid, fid))
    {
        Hud_Notify(playerid, "warning", "Brankas Faksi", "Datangi titik Brankas di markas faksi Anda terlebih dahulu.", 4000);
        return false;
    }
    new label[49];
    format(label, sizeof(label), "Brankas %s", gFactions[fid][fdTag]);
    Storage_OpenFactionVault(playerid, fid, label);
    return true;
}

stock bool:FactionCore_SpawnDutyVehicle(playerid)
{
    new fid = gPlayer[playerid][pFactionId];
    if (fid < 1 || fid > FACTION_MAX_ID || !gFactions[fid][fdActive])
    {
        Hud_Notify(playerid, "warning", "Garasi Dinas", "Anda bukan anggota faksi.", 3600);
        return false;
    }
    if (!gFactionPlayer[playerid][fpDuty])
    {
        Hud_Notify(playerid, "warning", "Garasi Dinas", "Anda wajib ON DUTY terlebih dahulu sebelum mengambil kendaraan dinas.", 4000);
        return false;
    }
    if (!IsPlayerInRangeOfPoint(playerid, 6.0, gFactions[fid][fdGarageX], gFactions[fid][fdGarageY], gFactions[fid][fdGarageZ]))
    {
        Hud_Notify(playerid, "warning", "Garasi Dinas", "Datangi titik Garasi Dinas markas faksi Anda (cek GPS di /faksi).", 4200);
        return false;
    }
    if (GetPlayerState(playerid) != PLAYER_STATE_ONFOOT)
    {
        Hud_Notify(playerid, "warning", "Garasi Dinas", "Turun dari kendaraan terlebih dahulu.", 3500);
        return false;
    }

    new vid = Veh_SpawnFactionVehicle(
        playerid,
        gFactions[fid][fdVehModel],
        gFactions[fid][fdSpawnX], gFactions[fid][fdSpawnY], gFactions[fid][fdSpawnZ], gFactions[fid][fdSpawnA],
        gFactions[fid][fdVehColor1], gFactions[fid][fdVehColor2],
        gFactions[fid][fdTag]
    );
    if (vid == INVALID_VEHICLE_ID)
    {
        Hud_Notify(playerid, "error", "Garasi Dinas", "Gagal mengeluarkan kendaraan dinas. Coba sesaat lagi.", 4000);
        return false;
    }

    new vName[49], msg[128];
    Veh_GetModelName(gFactions[fid][fdVehModel], vName, sizeof(vName));
    format(msg, sizeof(msg), "Kendaraan dinas %s (%s) siap digunakan! Tekan CTRL Kiri atau /en untuk mesin.", vName, gFactions[fid][fdTag]);
    Hud_Notify(playerid, "success", "Garasi Dinas", msg, 4500);
    return true;
}

stock bool:FactionCore_DepositVault(playerid, amount)
{
    new fid = gPlayer[playerid][pFactionId];
    if (fid < 1 || fid > FACTION_MAX_ID || !gFactions[fid][fdActive]) return false;
    if (gFactionPlayer[playerid][fpTxBusy] || Inv_IsTxBusy(playerid))
    {
        Faction_SendUiFeedback(playerid, false, "Tunggu transaksi sebelumnya selesai.");
        return false;
    }
    if (amount < 100 || amount > 5000000)
    {
        Faction_SendUiFeedback(playerid, false, "Nominal setor kas faksi antara $100 hingga $5.000.000.");
        return false;
    }
    if (gPlayer[playerid][pCash] < amount)
    {
        Faction_SendUiFeedback(playerid, false, "Uang tunai Anda tidak mencukupi.");
        return false;
    }

    gFactionPlayer[playerid][fpTxBusy] = true;
    gFactionPlayer[playerid][fpPendAmount] = amount;
    gFactionPlayer[playerid][fpPendExtraId] = fid;
    new seq = gFactionPlayer[playerid][fpSessionSeq];
    if (!Econ_Charge(playerid, ECON_WALLET_CASH, amount, "faction_dep", gFactions[fid][fdTag], "Setor Kas Faksi", "OnFactionVaultDepositDone", seq))
    {
        gFactionPlayer[playerid][fpTxBusy] = false;
        Faction_SendUiFeedback(playerid, false, "Gagal memulai transaksi setor kas.");
        return false;
    }
    return true;
}

public OnFactionVaultDepositDone(charId, playerid, ok, extraArg)
{
    #pragma unused charId
    if (playerid == INVALID_PLAYER_ID || !IsPlayerConnected(playerid) || gFactionPlayer[playerid][fpSessionSeq] != extraArg) return 1;
    gFactionPlayer[playerid][fpTxBusy] = false;
    if (ok != 1)
    {
        Faction_SendUiFeedback(playerid, false, "Setor kas gagal: saldo tidak mencukupi.");
        return 1;
    }
    new fid = gFactionPlayer[playerid][fpPendExtraId];
    new amount = gFactionPlayer[playerid][fpPendAmount];
    if (fid >= 1 && fid <= FACTION_MAX_ID && gFactions[fid][fdActive])
    {
        gFactions[fid][fdVaultBalance] += amount;
        if (Db_IsConnected())
        {
            new q[160];
            mysql_format(gDbHandle, q, sizeof(q),
                "UPDATE factions SET vault_balance = vault_balance + %d WHERE id=%d", amount, fid);
            mysql_tquery(gDbHandle, q);
        }
        new msg[128];
        format(msg, sizeof(msg), "Berhasil menyetor $%d ke Kas %s (Total: $%d).", amount, gFactions[fid][fdTag], gFactions[fid][fdVaultBalance]);
        Faction_SendUiFeedback(playerid, true, msg);
        Faction_SendUiState(playerid);
    }
    return 1;
}

stock bool:FactionCore_WithdrawVault(playerid, amount)
{
    new fid = gPlayer[playerid][pFactionId];
    if (fid < 1 || fid > FACTION_MAX_ID || !gFactions[fid][fdActive]) return false;
    if (gPlayer[playerid][pFactionRank] < FACTION_LEADER_RANK)
    {
        Faction_SendUiFeedback(playerid, false, "Penarikan Kas Faksi hanya untuk Pimpinan (Rank 5+).");
        return false;
    }
    if (gFactionPlayer[playerid][fpTxBusy] || Inv_IsTxBusy(playerid))
    {
        Faction_SendUiFeedback(playerid, false, "Tunggu transaksi sebelumnya selesai.");
        return false;
    }
    if (amount < 100 || amount > 5000000 || amount > gFactions[fid][fdVaultBalance])
    {
        Faction_SendUiFeedback(playerid, false, "Nominal penarikan tidak valid atau melebihi saldo Kas Faksi.");
        return false;
    }

    gFactionPlayer[playerid][fpTxBusy] = true;
    gFactionPlayer[playerid][fpPendAmount] = amount;
    gFactionPlayer[playerid][fpPendExtraId] = fid;
    gFactions[fid][fdVaultBalance] -= amount;
    if (Db_IsConnected())
    {
        new q[160];
        mysql_format(gDbHandle, q, sizeof(q),
            "UPDATE factions SET vault_balance = GREATEST(0, vault_balance - %d) WHERE id=%d", amount, fid);
        mysql_tquery(gDbHandle, q);
    }

    new seq = gFactionPlayer[playerid][fpSessionSeq];
    if (!Econ_Credit(playerid, ECON_WALLET_CASH, amount, "faction_wd", gFactions[fid][fdTag], "Tarik Kas Faksi", "OnFactionVaultWithdrawDone", seq))
    {
        // Kembalikan saldo kas jika kredit gagal di-enqueue
        gFactions[fid][fdVaultBalance] += amount;
        if (Db_IsConnected())
        {
            new rq[160];
            mysql_format(gDbHandle, rq, sizeof(rq),
                "UPDATE factions SET vault_balance = vault_balance + %d WHERE id=%d", amount, fid);
            mysql_tquery(gDbHandle, rq);
        }
        gFactionPlayer[playerid][fpTxBusy] = false;
        Faction_SendUiFeedback(playerid, false, "Gagal memulai penarikan kas. Coba sesaat lagi.");
        return false;
    }
    return true;
}

public OnFactionVaultWithdrawDone(charId, playerid, ok, extraArg)
{
    #pragma unused charId
    if (playerid == INVALID_PLAYER_ID || !IsPlayerConnected(playerid) || gFactionPlayer[playerid][fpSessionSeq] != extraArg) return 1;
    gFactionPlayer[playerid][fpTxBusy] = false;
    new fid = gFactionPlayer[playerid][fpPendExtraId];
    new amount = gFactionPlayer[playerid][fpPendAmount];
    if (ok == 1)
    {
        new msg[128];
        format(msg, sizeof(msg), "Berhasil menarik $%d dari Kas %s (Sisa: $%d).", amount, gFactions[fid][fdTag], gFactions[fid][fdVaultBalance]);
        Faction_SendUiFeedback(playerid, true, msg);
        Faction_SendUiState(playerid);
    }
    else
    {
        gFactions[fid][fdVaultBalance] += amount;
        if (Db_IsConnected())
        {
            new rq[160];
            mysql_format(gDbHandle, rq, sizeof(rq),
                "UPDATE factions SET vault_balance = vault_balance + %d WHERE id=%d", amount, fid);
            mysql_tquery(gDbHandle, rq);
        }
        Faction_SendUiFeedback(playerid, false, "Penarikan kas dibatalkan karena batas saldo karakter.");
    }
    return 1;
}

stock bool:FactionCore_SetMemberFaction(targetid, newFactionId, newRank)
{
    if (targetid < 0 || targetid >= MAX_PLAYERS || !IsPlayerConnected(targetid) || !gPlayer[targetid][pLoggedIn])
    {
        return false;
    }
    if (newFactionId < FACTION_NONE || newFactionId > FACTION_MAX_ID) return false;
    if (newFactionId == FACTION_NONE) newRank = 0;
    else
    {
        if (newRank < FACTION_MIN_RANK) newRank = FACTION_MIN_RANK;
        if (newRank > FACTION_MAX_RANK) newRank = FACTION_MAX_RANK;
    }

    if (gFactionPlayer[targetid][fpDuty])
    {
        gFactionPlayer[targetid][fpDuty] = false;
        SetPlayerSkin(targetid, gPlayer[targetid][pSkin]);
    }
    gPlayer[targetid][pFactionId] = newFactionId;
    gPlayer[targetid][pFactionRank] = newRank;

    if (Db_IsConnected() && gPlayer[targetid][pCharId] > 0)
    {
        new q[160];
        mysql_format(gDbHandle, q, sizeof(q),
            "UPDATE characters SET faction_id=%d, faction_rank=%d WHERE id=%d",
            newFactionId, newRank, gPlayer[targetid][pCharId]);
        mysql_tquery(gDbHandle, q);
    }
    if (gPlayer[targetid][pFactionUiOpen])
    {
        if (newFactionId == FACTION_NONE) CefBridge_CloseFaction(targetid);
        else
        {
            Faction_SendUiState(targetid);
            Faction_SendUiLogs(targetid);
        }
    }
    return true;
}

public FactionCore_SetMemberFactionPublic(targetid, newFactionId, newRank)
{
    return FactionCore_SetMemberFaction(targetid, newFactionId, newRank) ? 1 : 0;
}
