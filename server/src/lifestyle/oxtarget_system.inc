#if defined _SRC_LIFESTYLE_OXTARGET_SYSTEM_INC
    #endinput
#endif
#define _SRC_LIFESTYLE_OXTARGET_SYSTEM_INC

// Sistem Otot Mata / ox_target SA-MP CEF (BROWSER_ID_OXTARGET = 1022)
// Mengikuti spesifikasi arsitektur SA-MP CEF:
//   - Overlay CEF permanen non-focused saat masuk kota (dibuka di CefBridge_OpenHud).
//   - Tahan Left ALT (KEY_WALK) -> titik bidik aktif + timer raycast kamera 120ms (GetPlayerCameraPos + FrontVector + Dot Product).
//   - Lepas Left ALT (jika belum fokus) -> tutup titik bidik & hentikan timer.
//   - Klik Kanan (KEY_HANDBRAKE) saat opsi tampil -> aktifkan kursor CEF (CEF_FocusBrowser true).
//   - Klik opsi -> target:select -> validasi ulang jarak server-side -> eksekusi aksi -> tutup target.

#define OXTARGET_MAX_PLAYER_OPTS    12
#define OXTARGET_SCAN_INTERVAL_MS   120

enum E_OXTARGET_TYPE
{
    TARGET_TYPE_NONE = 0,
    TARGET_TYPE_GLOBAL_PLAYER,
    TARGET_TYPE_GLOBAL_VEHICLE,
    TARGET_TYPE_ZONE
};

enum E_OXTARGET_OPT_SLOT
{
    oxOptId,
    oxOptAction[24],
    oxOptTargetId,
    Float:oxOptMaxDist
};

enum E_PLAYER_TARGET_STATE
{
    bool:ptActive,
    bool:ptFocused,
    bool:ptTimerActive,
    ptTimer,
    ptReopenCooldownTick,
    ptEntityId,
    E_OXTARGET_TYPE:ptEntityType,
    ptOptCount,
    ptLastSig[48]
};

static gTargetState[MAX_PLAYERS][E_PLAYER_TARGET_STATE];
static gTargetOpts[MAX_PLAYERS][OXTARGET_MAX_PLAYER_OPTS][E_OXTARGET_OPT_SLOT];

forward OnOxTargetScanTick(playerid);
forward OnTargetSelect(playerid, browserid, optionId);
forward OnTargetClose(playerid, browserid);
forward OxTarget_ForceClose(playerid);

static stock OxTarget_ResetState(playerid)
{
    if (gTargetState[playerid][ptTimerActive])
    {
        KillTimer(gTargetState[playerid][ptTimer]);
        gTargetState[playerid][ptTimerActive] = false;
    }
    gTargetState[playerid][ptActive] = false;
    gTargetState[playerid][ptFocused] = false;
    gPlayer[playerid][pOxTargetFocused] = false;
    gTargetState[playerid][ptTimer] = -1;
    gTargetState[playerid][ptEntityId] = -1;
    gTargetState[playerid][ptEntityType] = TARGET_TYPE_NONE;
    gTargetState[playerid][ptOptCount] = 0;
    gTargetState[playerid][ptLastSig][0] = '\0';
}

stock OxTarget_OnPlayerDisconnect(playerid)
{
    OxTarget_ResetState(playerid);
    gTargetState[playerid][ptReopenCooldownTick] = 0;
    return 1;
}

public OxTarget_ForceClose(playerid)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS) return 0;
    OxTarget_ResetState(playerid);
    gTargetState[playerid][ptReopenCooldownTick] = GetTickCount() + 600;
    if (IsPlayerConnected(playerid) && gPlayer[playerid][pOxTargetOpen])
    {
        CEF_FocusBrowser(playerid, BROWSER_ID_OXTARGET, false);
        CEF_SetBrowserVisible(playerid, BROWSER_ID_OXTARGET, false);
        CEF_EmitEvent(playerid, BROWSER_ID_OXTARGET, "target:leftTarget");
        CEF_EmitEvent(playerid, BROWSER_ID_OXTARGET, "target:focus", CEF_INT(0));
        CEF_EmitEvent(playerid, BROWSER_ID_OXTARGET, "target:visible", CEF_INT(0));
        CallLocalFunction("Hud_ForceHideHelpText", "i", playerid);
        CefBridge_SyncEscapeCapture(playerid);
    }
    return 1;
}

stock bool:OxTarget_IsActive(playerid)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS) return false;
    return (gTargetState[playerid][ptActive] || gTargetState[playerid][ptFocused]);
}

stock bool:OxTarget_IsFocused(playerid)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS) return false;
    return gTargetState[playerid][ptFocused];
}

static stock Float:OxTarget_CalcCamDot(Float:cx, Float:cy, Float:cz, Float:fx, Float:fy, Float:fz, Float:tx, Float:ty, Float:tz)
{
    new Float:dx = tx - cx;
    new Float:dy = ty - cy;
    new Float:dz = tz - cz;
    new Float:len = floatsqroot(dx * dx + dy * dy + dz * dz);
    if (len < 0.001) return 1.0;
    return ((dx / len) * fx) + ((dy / len) * fy) + ((dz / len) * fz);
}

static stock OxTarget_AddOption(playerid, json[], maxLen, const action[], const label[], const icon[], targetId, Float:maxDist)
{
    new idx = gTargetState[playerid][ptOptCount];
    if (idx >= OXTARGET_MAX_PLAYER_OPTS) return 0;

    new optId = idx + 1;
    gTargetOpts[playerid][idx][oxOptId] = optId;
    format(gTargetOpts[playerid][idx][oxOptAction], 24, "%s", action);
    gTargetOpts[playerid][idx][oxOptTargetId] = targetId;
    gTargetOpts[playerid][idx][oxOptMaxDist] = maxDist;
    gTargetState[playerid][ptOptCount]++;

    new escLabel[96], entry[208];
    Lifestyle_EscapeJson(label, escLabel, sizeof(escLabel));
    format(entry, sizeof(entry),
        "%s{\"id\":%d,\"label\":\"%s\",\"icon\":\"%s\"}",
        (idx > 0) ? "," : "", optId, escLabel, icon);
    if (strlen(json) + strlen(entry) + 8 >= maxLen) return 0;
    strcat(json, entry, maxLen);
    return 1;
}

static stock OxTarget_ScanCamera(playerid)
{
    if (!IsPlayerConnected(playerid) || !gTargetState[playerid][ptActive] || !gPlayer[playerid][pOxTargetOpen]) return 0;
    if (gTargetState[playerid][ptFocused]) return 0; // saat kursor aktif, kunci daftar opsi agar stabil untuk diklik

    new Float:px, Float:py, Float:pz;
    GetPlayerPos(playerid, px, py, pz);
    new Float:cx, Float:cy, Float:cz, Float:fx, Float:fy, Float:fz;
    GetPlayerCameraPos(playerid, cx, cy, cz);
    GetPlayerCameraFrontVector(playerid, fx, fy, fz);

    new pInt = GetPlayerInterior(playerid);
    new pVw = GetPlayerVirtualWorld(playerid);
    new fid = gPlayer[playerid][pFactionId];
    new bool:onDuty = gFactionPlayer[playerid][fpDuty];

    // 1. Cari pemain dalam arah bidikan kamera (<= 4.0m, dot >= 0.80)
    new bestPid = INVALID_PLAYER_ID;
    new Float:bestPDot = 0.80;
    for (new idx = 0; idx < gConnectedCount; idx++)
    {
        new other = gConnectedPlayers[idx];
        if (other == playerid || !IsPlayerConnected(other) || !gPlayer[other][pLoggedIn]) continue;
        if (GetPlayerInterior(other) != pInt || GetPlayerVirtualWorld(other) != pVw) continue;
        new Float:tx, Float:ty, Float:tz;
        GetPlayerPos(other, tx, ty, tz);
        new Float:dist = GetPlayerDistanceFromPoint(playerid, tx, ty, tz);
        if (dist > 4.0) continue;
        new Float:dot = OxTarget_CalcCamDot(cx, cy, cz, fx, fy, fz, tx, ty, tz + 0.35);
        if (dot >= bestPDot)
        {
            bestPDot = dot;
            bestPid = other;
        }
    }

    // 2. Cari kendaraan dalam arah bidikan kamera (<= 5.0m, dot >= 0.78)
    new bestVid = INVALID_VEHICLE_ID;
    new Float:bestVDot = 0.78;
    if (bestPid == INVALID_PLAYER_ID)
    {
        for (new v = 1; v < MAX_VEHICLES; v++)
        {
            if (GetVehicleModel(v) == 0 || GetVehicleVirtualWorld(v) != pVw) continue;
            new Float:vx, Float:vy, Float:vz;
            GetVehiclePos(v, vx, vy, vz);
            new Float:dist = GetPlayerDistanceFromPoint(playerid, vx, vy, vz);
            if (dist > 5.0) continue;
            new Float:dot = OxTarget_CalcCamDot(cx, cy, cz, fx, fy, fz, vx, vy, vz);
            if (dot >= bestVDot)
            {
                bestVDot = dot;
                bestVid = v;
            }
        }
    }

    // 3. Cek Zona Layanan Dunia terdekat
    new zoneCode = 0; // 1=Bank, 2=Payday, 3=ATM, 4=Showroom, 5=Garage, 6=Shop, 7=Duty
    if (bestPid == INVALID_PLAYER_ID && bestVid == INVALID_VEHICLE_ID)
    {
        if (Atm_IsPlayerNearBankBranch(playerid, 4.5)) zoneCode = 1;
        else if (Atm_IsPlayerNearPaydayPoint(playerid, 4.5)) zoneCode = 2;
        else if (Atm_IsPlayerNearAny(playerid)) zoneCode = 3;
        else if (pInt == 0 && pVw == 0 && IsPlayerInRangeOfPoint(playerid, 5.0, VEH_SHOWROOM_X, VEH_SHOWROOM_Y, VEH_SHOWROOM_Z)) zoneCode = 4;
        else
        {
            for (new i = 0; i < gPublicGarageCount; i++)
            {
                if (!gPublicGarages[i][pgActive]) continue;
                if (gPublicGarages[i][pgInterior] == pInt && gPublicGarages[i][pgVirtualWorld] == pVw
                    && IsPlayerInRangeOfPoint(playerid, 6.0, gPublicGarages[i][pgPosX], gPublicGarages[i][pgPosY], gPublicGarages[i][pgPosZ]))
                {
                    zoneCode = 5;
                    break;
                }
            }
            if (zoneCode == 0)
            {
                for (new i = 0; i < INV_MAX_SHOPS; i++)
                {
                    if (!gShops[i][shActive]) continue;
                    if (gShops[i][shInterior] == pInt && gShops[i][shVirtualWorld] == pVw
                        && IsPlayerInRangeOfPoint(playerid, 3.5, gShops[i][shPosX], gShops[i][shPosY], gShops[i][shPosZ]))
                    {
                        zoneCode = 6;
                        break;
                    }
                }
            }
            if (zoneCode == 0 && fid >= 1 && fid <= FACTION_MAX_ID && gFactions[fid][fdActive]
                && IsPlayerInRangeOfPoint(playerid, 4.5, gFactions[fid][fdDutyX], gFactions[fid][fdDutyY], gFactions[fid][fdDutyZ]))
            {
                zoneCode = 7;
            }
        }
    }

    // Bangun signature anti-spam network
    new sig[48];
    if (bestPid != INVALID_PLAYER_ID) format(sig, sizeof(sig), "P:%d:%d:%d", bestPid, fid, onDuty ? 1 : 0);
    else if (bestVid != INVALID_VEHICLE_ID) format(sig, sizeof(sig), "V:%d:%d:%d", bestVid, fid, onDuty ? 1 : 0);
    else if (zoneCode > 0) format(sig, sizeof(sig), "Z:%d", zoneCode);
    else format(sig, sizeof(sig), "NONE");

    if (!strcmp(sig, gTargetState[playerid][ptLastSig], false))
    {
        return 1; // target sama dengan tick sebelumnya, hemat bandwidth
    }
    format(gTargetState[playerid][ptLastSig], 48, "%s", sig);

    gTargetState[playerid][ptOptCount] = 0;
    if (bestPid == INVALID_PLAYER_ID && bestVid == INVALID_VEHICLE_ID && zoneCode == 0)
    {
        gTargetState[playerid][ptEntityId] = -1;
        gTargetState[playerid][ptEntityType] = TARGET_TYPE_NONE;
        CEF_EmitEvent(playerid, BROWSER_ID_OXTARGET, "target:leftTarget");
        return 1;
    }

    new title[64], escTitle[96], optsJson[1536], json[1792];
    optsJson[0] = '\0';

    if (bestPid != INVALID_PLAYER_ID)
    {
        gTargetState[playerid][ptEntityId] = bestPid;
        gTargetState[playerid][ptEntityType] = TARGET_TYPE_GLOBAL_PLAYER;
        new tName[MAX_PLAYER_NAME + 1];
        Player_GetRpName(bestPid, tName, sizeof(tName));
        format(title, sizeof(title), "WARGA: %s [ID %d]", tName, bestPid);

        OxTarget_AddOption(playerid, optsJson, sizeof(optsJson), "check_phys", "Cek Kondisi Fisik", "heart", bestPid, 4.5);
        OxTarget_AddOption(playerid, optsJson, sizeof(optsJson), "give_cash_ui", "Berikan Uang / Item", "cash", bestPid, 4.5);
        if (onDuty && fid == FACTION_EMS)
        {
            if (gPlayer[bestPid][pKnockedDown])
                OxTarget_AddOption(playerid, optsJson, sizeof(optsJson), "ems_revive", "Revive / Tolong Warga", "medical", bestPid, 4.5);
            OxTarget_AddOption(playerid, optsJson, sizeof(optsJson), "ems_heal", "Obati Warga (EMS)", "medical", bestPid, 4.5);
        }
        if (onDuty && fid == FACTION_SAPD)
        {
            OxTarget_AddOption(playerid, optsJson, sizeof(optsJson), "sapd_cuff", "Borgol / Lepas Borgol", "badge", bestPid, 4.5);
            OxTarget_AddOption(playerid, optsJson, sizeof(optsJson), "sapd_frisk", "Geledah Warga", "badge", bestPid, 4.5);
        }
        if (onDuty && fid >= 1 && fid <= 7)
        {
            OxTarget_AddOption(playerid, optsJson, sizeof(optsJson), "open_faction", "Kirim Tagihan Billing", "docs", bestPid, 6.0);
        }
    }
    else if (bestVid != INVALID_VEHICLE_ID)
    {
        gTargetState[playerid][ptEntityId] = bestVid;
        gTargetState[playerid][ptEntityType] = TARGET_TYPE_GLOBAL_VEHICLE;
        format(title, sizeof(title), "KENDARAAN [#%d]", bestVid);

        OxTarget_AddOption(playerid, optsJson, sizeof(optsJson), "veh_lock", "Kunci / Buka Kunci", "lock", bestVid, 5.5);
        OxTarget_AddOption(playerid, optsJson, sizeof(optsJson), "veh_trunk", "Buka / Tutup Bagasi", "trunk", bestVid, 5.5);
        OxTarget_AddOption(playerid, optsJson, sizeof(optsJson), "veh_hood", "Buka / Tutup Kap Mesin", "car", bestVid, 5.5);
        if (onDuty && fid == FACTION_BENGKEL)
        {
            OxTarget_AddOption(playerid, optsJson, sizeof(optsJson), "mech_repair", "Perbaiki Kendaraan", "wrench", bestVid, 5.5);
        }
    }
    else
    {
        gTargetState[playerid][ptEntityId] = zoneCode;
        gTargetState[playerid][ptEntityType] = TARGET_TYPE_ZONE;
        switch (zoneCode)
        {
            case 1: { format(title, sizeof(title), "KANTOR BANK KOTA IMPIAN"); OxTarget_AddOption(playerid, optsJson, sizeof(optsJson), "open_bank", "Buka Teller Kantor Bank", "bank", 0, 5.0); }
            case 2: { format(title, sizeof(title), "LOKET PAYDAY BALAI KOTA"); OxTarget_AddOption(playerid, optsJson, sizeof(optsJson), "open_payday", "Buka Loket Klaim Payday", "cash", 0, 5.0); }
            case 3: { format(title, sizeof(title), "MESIN ATM"); OxTarget_AddOption(playerid, optsJson, sizeof(optsJson), "open_atm", "Akses Mesin ATM (Tarik)", "bank", 0, 4.0); }
            case 4: { format(title, sizeof(title), "SHOWROOM KENDARAAN"); OxTarget_AddOption(playerid, optsJson, sizeof(optsJson), "open_showroom", "Buka Showroom", "car", 0, 5.5); }
            case 5: { format(title, sizeof(title), "GARASI UMUM"); OxTarget_AddOption(playerid, optsJson, sizeof(optsJson), "open_garage", "Buka Garasi Umum", "car", 0, 6.5); }
            case 6: { format(title, sizeof(title), "TOKO / WARUNG"); OxTarget_AddOption(playerid, optsJson, sizeof(optsJson), "open_shop", "Belanja di Toko", "shop", 0, 4.5); }
            case 7: { format(title, sizeof(title), "PANEL DUTY FAKSI"); OxTarget_AddOption(playerid, optsJson, sizeof(optsJson), "open_faction", "Buka Panel Duty", "badge", 0, 5.0); }
        }
    }

    Lifestyle_EscapeJson(title, escTitle, sizeof(escTitle));
    format(json, sizeof(json), "{\"title\":\"%s\",\"options\":[%s]}", escTitle, optsJson);
    CEF_EmitEvent(playerid, BROWSER_ID_OXTARGET, "target:setTarget", CEF_STR(json));
    return 1;
}

static stock bool:OxTarget_IsAnyModalOpen(playerid)
{
    return (gPlayer[playerid][pChatUiFocused] || gPlayer[playerid][pInvOpen] || gPlayer[playerid][pBankOpen]
        || gPlayer[playerid][pShopOpen] || gPlayer[playerid][pFactionUiOpen] || gPlayer[playerid][pPhoneOpen]
        || gPlayer[playerid][pRadialOpen] || gPlayer[playerid][pGarageUiOpen] || gPlayer[playerid][pDocsOpen]
        || gPlayer[playerid][pBillingOpen] || gPlayer[playerid][pPaydayUiOpen] || gPlayer[playerid][pAdminPanelOpen]
        || gPlayer[playerid][pVehicleUiOpen] || gPlayer[playerid][pJobUiOpen] || gPlayer[playerid][pWardrobeOpen]
        || gPlayer[playerid][pVehCtrlOpen] || gPlayer[playerid][pTicketOpen]);
}

public OnOxTargetScanTick(playerid)
{
    if (!IsPlayerConnected(playerid) || !gTargetState[playerid][ptActive] || !gPlayer[playerid][pLoggedIn]
        || gPlayer[playerid][pKnockedDown] || OxTarget_IsAnyModalOpen(playerid))
    {
        OxTarget_ForceClose(playerid);
        return 1;
    }
    OxTarget_ScanCamera(playerid);
    return 1;
}

stock bool:OxTarget_OnKeyStateChange(playerid, KEY:newkeys, KEY:oldkeys)
{
    if (!gPlayer[playerid][pLoggedIn] || !gPlayer[playerid][pOxTargetOpen] || gPlayer[playerid][pKnockedDown]) return false;
    if (GetPlayerState(playerid) != PLAYER_STATE_ONFOOT) return false;
    if (OxTarget_IsAnyModalOpen(playerid))
    {
        if (gTargetState[playerid][ptActive]) OxTarget_ForceClose(playerid);
        return false;
    }

    // 1. Klik Kanan (KEY_HANDBRAKE) saat Otot Mata aktif & ada opsi -> Fokus kursor CEF
    if (gTargetState[playerid][ptActive] && !gTargetState[playerid][ptFocused] && gTargetState[playerid][ptOptCount] > 0)
    {
        if ((newkeys & KEY_HANDBRAKE) && !(oldkeys & KEY_HANDBRAKE))
        {
            gTargetState[playerid][ptFocused] = true;
            gPlayer[playerid][pOxTargetFocused] = true;
            CEF_FocusBrowser(playerid, BROWSER_ID_OXTARGET, true);
            CEF_EmitEvent(playerid, BROWSER_ID_OXTARGET, "target:focus", CEF_INT(1));
            CefBridge_SyncEscapeCapture(playerid);
            return true;
        }
    }

    // 2. Left ALT (KEY_WALK) ditekan -> Aktifkan Otot Mata + mulai raycast 120ms
    if ((newkeys & KEY_WALK) && !(oldkeys & KEY_WALK))
    {
        if (gTargetState[playerid][ptReopenCooldownTick] != 0 && (GetTickCount() - gTargetState[playerid][ptReopenCooldownTick]) < 0)
        {
            return false; // abaikan stale KEY_WALK segera setelah menutup modal
        }
        if (!gTargetState[playerid][ptActive])
        {
            gTargetState[playerid][ptActive] = true;
            gTargetState[playerid][ptFocused] = false;
            gTargetState[playerid][ptLastSig][0] = '\0';
            gTargetState[playerid][ptOptCount] = 0;
            CEF_SetBrowserVisible(playerid, BROWSER_ID_OXTARGET, true);
            CEF_EmitEvent(playerid, BROWSER_ID_OXTARGET, "target:visible", CEF_INT(1));
            CEF_EmitEvent(playerid, BROWSER_ID_OXTARGET, "target:focus", CEF_INT(0));
            CallLocalFunction("Hud_ForceHideHelpText", "i", playerid);
            if (gTargetState[playerid][ptTimerActive])
            {
                KillTimer(gTargetState[playerid][ptTimer]);
                gTargetState[playerid][ptTimerActive] = false;
            }
            gTargetState[playerid][ptTimer] = SetTimerEx("OnOxTargetScanTick", OXTARGET_SCAN_INTERVAL_MS, true, "i", playerid);
            gTargetState[playerid][ptTimerActive] = true;
            OxTarget_ScanCamera(playerid);
        }
        return false;
    }

    // 3. Left ALT (KEY_WALK) dilepas -> Tutup Otot Mata (kecuali sedang fokus kursor)
    if (!(newkeys & KEY_WALK) && (oldkeys & KEY_WALK))
    {
        if (gTargetState[playerid][ptActive] && !gTargetState[playerid][ptFocused])
        {
            OxTarget_ForceClose(playerid);
        }
        return false;
    }

    return false;
}

public OnTargetClose(playerid, browserid)
{
    if (browserid != BROWSER_ID_OXTARGET) return 1;
    OxTarget_ForceClose(playerid);
    return 1;
}

public OnTargetSelect(playerid, browserid, optionId)
{
    if (browserid != BROWSER_ID_OXTARGET || !gPlayer[playerid][pLoggedIn]) return 1;

    new foundIdx = -1;
    for (new i = 0; i < gTargetState[playerid][ptOptCount]; i++)
    {
        if (gTargetOpts[playerid][i][oxOptId] == optionId)
        {
            foundIdx = i;
            break;
        }
    }

    if (foundIdx == -1)
    {
        OxTarget_ForceClose(playerid);
        return 1;
    }

    new action[24], targetId, Float:maxDist;
    format(action, sizeof(action), "%s", gTargetOpts[playerid][foundIdx][oxOptAction]);
    targetId = gTargetOpts[playerid][foundIdx][oxOptTargetId];
    maxDist = gTargetOpts[playerid][foundIdx][oxOptMaxDist];
    new E_OXTARGET_TYPE:eType = gTargetState[playerid][ptEntityType];

    // Validasi ulang jarak server-side (anti-exploit)
    if (eType == TARGET_TYPE_GLOBAL_PLAYER)
    {
        if (targetId < 0 || targetId >= MAX_PLAYERS || !IsPlayerConnected(targetId) || !gPlayer[targetId][pLoggedIn])
        {
            OxTarget_ForceClose(playerid);
            return 1;
        }
        new Float:tx, Float:ty, Float:tz;
        GetPlayerPos(targetId, tx, ty, tz);
        if (!IsPlayerInRangeOfPoint(playerid, maxDist, tx, ty, tz))
        {
            OxTarget_ForceClose(playerid);
            Hud_Notify(playerid, "warning", "Otot Mata", "Target terlalu jauh.", 2800);
            return 1;
        }
    }
    else if (eType == TARGET_TYPE_GLOBAL_VEHICLE)
    {
        if (targetId <= 0 || targetId >= MAX_VEHICLES || GetVehicleModel(targetId) == 0)
        {
            OxTarget_ForceClose(playerid);
            return 1;
        }
        new Float:vx, Float:vy, Float:vz;
        GetVehiclePos(targetId, vx, vy, vz);
        if (!IsPlayerInRangeOfPoint(playerid, maxDist, vx, vy, vz))
        {
            OxTarget_ForceClose(playerid);
            Hud_Notify(playerid, "warning", "Otot Mata", "Kendaraan terlalu jauh.", 2800);
            return 1;
        }
    }

    OxTarget_ForceClose(playerid);

    if (!strcmp(action, "open_bank", true) || !strcmp(action, "open_atm", true)) { Bank_Open(playerid); return 1; }
    if (!strcmp(action, "open_payday", true)) { Payday_OpenUi(playerid); return 1; }
    if (!strcmp(action, "open_showroom", true)) { PC_EmulateCommand(playerid, "/showroom"); return 1; }
    if (!strcmp(action, "open_garage", true)) { PC_EmulateCommand(playerid, "/garasi"); return 1; }
    if (!strcmp(action, "open_shop", true)) { PC_EmulateCommand(playerid, "/toko"); return 1; }
    if (!strcmp(action, "open_faction", true)) { PC_EmulateCommand(playerid, "/faksi"); return 1; }
    if (!strcmp(action, "give_cash_ui", true)) { Inv_ToggleTasHotkey(playerid); return 1; }

    if (!strcmp(action, "check_phys", true))
    {
        new Float:hp, Float:ap, tName[MAX_PLAYER_NAME + 1], msg[160];
        GetPlayerHealth(targetId, hp);
        GetPlayerArmour(targetId, ap);
        Player_GetRpName(targetId, tName, sizeof(tName));
        format(msg, sizeof(msg), "Kondisi %s: HP %.0f | Armor %.0f | Status: %s",
            tName, hp, ap, gPlayer[targetId][pKnockedDown] ? "PINGSAN / KRITIS" : "Sadar & Stabil");
        Hud_Notify(playerid, "info", "Cek Kondisi Fisik", msg, 5000);
        return 1;
    }
    if (!strcmp(action, "ems_revive", true))
    {
        new cmd[32]; format(cmd, sizeof(cmd), "/tolong %d", targetId);
        PC_EmulateCommand(playerid, cmd);
        return 1;
    }
    if (!strcmp(action, "ems_heal", true))
    {
        new cmd[32]; format(cmd, sizeof(cmd), "/obati %d", targetId);
        PC_EmulateCommand(playerid, cmd);
        return 1;
    }
    if (!strcmp(action, "sapd_cuff", true)) { FactionSvc_SapdToggleCuff(playerid, targetId); return 1; }
    if (!strcmp(action, "sapd_frisk", true)) { FactionSvc_SapdFrisk(playerid, targetId); return 1; }
    if (!strcmp(action, "mech_repair", true)) { PC_EmulateCommand(playerid, "/repair"); return 1; }
    if (!strcmp(action, "veh_lock", true)) { PC_EmulateCommand(playerid, "/kunci"); return 1; }

    if (!strcmp(action, "veh_trunk", true) || !strcmp(action, "veh_hood", true))
    {
        new eng, lights, alarm, doors, bonnet, boot, obj;
        GetVehicleParamsEx(targetId, eng, lights, alarm, doors, bonnet, boot, obj);
        if (!strcmp(action, "veh_trunk", true))
        {
            boot = (boot == 1) ? 0 : 1;
            SetVehicleParamsEx(targetId, eng, lights, alarm, doors, bonnet, boot, obj);
            Hud_SendToast(playerid, "info", "Kendaraan", boot ? "Bagasi kendaraan dibuka." : "Bagasi kendaraan ditutup.", 2400);
        }
        else
        {
            bonnet = (bonnet == 1) ? 0 : 1;
            SetVehicleParamsEx(targetId, eng, lights, alarm, doors, bonnet, boot, obj);
            Hud_SendToast(playerid, "info", "Kendaraan", bonnet ? "Kap mesin dibuka." : "Kap mesin ditutup.", 2400);
        }
        return 1;
    }
    return 1;
}
