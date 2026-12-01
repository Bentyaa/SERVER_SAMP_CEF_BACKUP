#if defined _SRC_LIFESTYLE_OXTARGET_SYSTEM_INC
    #endinput
#endif
#define _SRC_LIFESTYLE_OXTARGET_SYSTEM_INC

// Sistem Otot Mata / ox_target CEF (BROWSER_ID_OXTARGET = 1022)
// Diaktifkan dengan Left ALT (0xA4) atau /ototmata / /target.
// Memindai pemain sekitar, kendaraan sekitar, dan zona interaksi dunia (Bank, Payday, ATM, Garasi, Showroom, Toko, Faksi, dll).

forward OnCefOxTargetUiReady(playerid, browserid);
forward OnCefOxTargetSelect(playerid, browserid, const action[], targetId);
forward OnCefOxTargetClose(playerid, browserid);
forward OxTarget_Toggle(playerid);

static stock OxTarget_AppendOpt(json[], maxLen, &count, const action[], const label[], const icon[], targetId)
{
    new escLabel[96], entry[224];
    Lifestyle_EscapeJson(label, escLabel, sizeof(escLabel));
    format(entry, sizeof(entry),
        "%s{\"action\":\"%s\",\"label\":\"%s\",\"icon\":\"%s\",\"targetId\":%d}",
        (count > 0) ? "," : "", action, escLabel, icon, targetId);
    if (strlen(json) + strlen(entry) + 8 >= maxLen) return 0;
    strcat(json, entry, maxLen);
    count++;
    return 1;
}

static stock OxTarget_FindNearestPlayer(playerid, Float:maxDist = 3.5)
{
    new Float:px, Float:py, Float:pz;
    GetPlayerPos(playerid, px, py, pz);
    new pInt = GetPlayerInterior(playerid), pVw = GetPlayerVirtualWorld(playerid);
    new bestPid = INVALID_PLAYER_ID;
    new Float:bestDist = maxDist;

    for (new idx = 0; idx < gConnectedCount; idx++)
    {
        new other = gConnectedPlayers[idx];
        if (other == playerid || !IsPlayerConnected(other) || !gPlayer[other][pLoggedIn]) continue;
        if (GetPlayerInterior(other) != pInt || GetPlayerVirtualWorld(other) != pVw) continue;
        new Float:d = GetPlayerDistanceFromPoint(other, px, py, pz);
        if (d <= bestDist)
        {
            bestDist = d;
            bestPid = other;
        }
    }
    return bestPid;
}

static stock OxTarget_FindNearestVehicle(playerid, Float:maxDist = 4.5)
{
    new Float:px, Float:py, Float:pz;
    GetPlayerPos(playerid, px, py, pz);
    new pVw = GetPlayerVirtualWorld(playerid);
    new bestVid = INVALID_VEHICLE_ID;
    new Float:bestDist = maxDist;

    for (new v = 1; v < MAX_VEHICLES; v++)
    {
        if (GetVehicleModel(v) == 0) continue;
        if (GetVehicleVirtualWorld(v) != pVw) continue;
        new Float:d = GetVehicleDistanceFromPoint(v, px, py, pz);
        if (d <= bestDist)
        {
            bestDist = d;
            bestVid = v;
        }
    }
    return bestVid;
}

stock OxTarget_SendContext(playerid)
{
    if (!IsPlayerConnected(playerid) || !gPlayer[playerid][pOxTargetOpen]) return 0;

    new title[64], escTitle[96];
    format(title, sizeof(title), "OTOT MATA - INTERAKSI SEKITAR");

    new json[2560];
    new optsJson[2304];
    optsJson[0] = '\0';
    new optCount = 0;

    new pInt = GetPlayerInterior(playerid);
    new pVw = GetPlayerVirtualWorld(playerid);
    new fid = gPlayer[playerid][pFactionId];
    new bool:onDuty = gFactionPlayer[playerid][fpDuty];

    // 1. Cek Zona Ekonomi & Layanan Kota Terdekat
    if (Atm_IsPlayerNearBankBranch(playerid, 4.5))
    {
        format(title, sizeof(title), "KANTOR BANK KOTA IMPIAN");
        OxTarget_AppendOpt(optsJson, sizeof(optsJson), optCount, "open_bank", "Buka Teller Kantor Bank", "bank", 0);
    }
    if (Atm_IsPlayerNearPaydayPoint(playerid, 4.5))
    {
        format(title, sizeof(title), "LOKET PAYDAY BALAI KOTA");
        OxTarget_AppendOpt(optsJson, sizeof(optsJson), optCount, "open_payday", "Buka Loket Klaim Payday", "cash", 0);
    }
    if (Atm_IsPlayerNearAny(playerid))
    {
        format(title, sizeof(title), "MESIN ATM");
        OxTarget_AppendOpt(optsJson, sizeof(optsJson), optCount, "open_atm", "Akses Mesin ATM (Tarik)", "bank", 0);
    }
    if (pInt == 0 && pVw == 0 && IsPlayerInRangeOfPoint(playerid, 5.0, VEH_SHOWROOM_X, VEH_SHOWROOM_Y, VEH_SHOWROOM_Z))
    {
        format(title, sizeof(title), "SHOWROOM KENDARAAN");
        OxTarget_AppendOpt(optsJson, sizeof(optsJson), optCount, "open_showroom", "Buka Showroom Kendaraan", "car", 0);
    }
    for (new i = 0; i < gPublicGarageCount; i++)
    {
        if (!gPublicGarages[i][pgActive]) continue;
        if (gPublicGarages[i][pgInterior] == pInt && gPublicGarages[i][pgVirtualWorld] == pVw
            && IsPlayerInRangeOfPoint(playerid, 6.0, gPublicGarages[i][pgPosX], gPublicGarages[i][pgPosY], gPublicGarages[i][pgPosZ]))
        {
            format(title, sizeof(title), "GARASI UMUM");
            OxTarget_AppendOpt(optsJson, sizeof(optsJson), optCount, "open_garage", "Buka Garasi Umum", "car", 0);
            break;
        }
    }
    for (new i = 0; i < INV_MAX_SHOPS; i++)
    {
        if (!gShops[i][shActive]) continue;
        if (gShops[i][shInterior] == pInt && gShops[i][shVirtualWorld] == pVw
            && IsPlayerInRangeOfPoint(playerid, 3.5, gShops[i][shPosX], gShops[i][shPosY], gShops[i][shPosZ]))
        {
            format(title, sizeof(title), "TOKO / WARUNG KOTA");
            OxTarget_AppendOpt(optsJson, sizeof(optsJson), optCount, "open_shop", "Belanja di Toko / Warung", "shop", 0);
            break;
        }
    }
    if (fid >= 1 && fid <= FACTION_MAX_ID && gFactions[fid][fdActive]
        && IsPlayerInRangeOfPoint(playerid, 4.5, gFactions[fid][fdDutyX], gFactions[fid][fdDutyY], gFactions[fid][fdDutyZ]))
    {
        format(title, sizeof(title), "PANEL DUTY %s", gFactions[fid][fdTag]);
        OxTarget_AppendOpt(optsJson, sizeof(optsJson), optCount, "open_faction", "Buka Panel Duty Faksi", "badge", 0);
    }

    // 2. Cek Pemain Terdekat (<= 3.5m)
    new nearPid = OxTarget_FindNearestPlayer(playerid, 3.5);
    if (nearPid != INVALID_PLAYER_ID)
    {
        new tName[MAX_PLAYER_NAME + 1];
        Player_GetRpName(nearPid, tName, sizeof(tName));
        if (optCount == 0) format(title, sizeof(title), "WARGA: %s [ID %d]", tName, nearPid);

        OxTarget_AppendOpt(optsJson, sizeof(optsJson), optCount, "check_phys", "Cek Kondisi Fisik", "heart", nearPid);
        OxTarget_AppendOpt(optsJson, sizeof(optsJson), optCount, "give_cash_ui", "Berikan Uang / Item (Tas)", "cash", nearPid);

        if (onDuty && fid == FACTION_EMS)
        {
            if (gPlayer[nearPid][pKnockedDown])
                OxTarget_AppendOpt(optsJson, sizeof(optsJson), optCount, "ems_revive", "Revive / Tolong Warga", "medical", nearPid);
            OxTarget_AppendOpt(optsJson, sizeof(optsJson), optCount, "ems_heal", "Obati Warga (EMS)", "medical", nearPid);
        }
        if (onDuty && fid == FACTION_SAPD)
        {
            OxTarget_AppendOpt(optsJson, sizeof(optsJson), optCount, "sapd_cuff", "Borgol / Lepas Borgol", "badge", nearPid);
            OxTarget_AppendOpt(optsJson, sizeof(optsJson), optCount, "sapd_frisk", "Geledah Warga", "badge", nearPid);
        }
        if (onDuty && fid >= 1 && fid <= 7)
        {
            OxTarget_AppendOpt(optsJson, sizeof(optsJson), optCount, "open_faction", "Kirim Tagihan Billing", "docs", nearPid);
        }
    }

    // 3. Cek Kendaraan Terdekat (<= 4.5m)
    new nearVid = OxTarget_FindNearestVehicle(playerid, 4.5);
    if (nearVid != INVALID_VEHICLE_ID)
    {
        if (optCount == 0) format(title, sizeof(title), "KENDARAAN [#%d]", nearVid);
        OxTarget_AppendOpt(optsJson, sizeof(optsJson), optCount, "veh_lock", "Kunci / Buka Kunci", "lock", nearVid);
        OxTarget_AppendOpt(optsJson, sizeof(optsJson), optCount, "veh_trunk", "Buka / Tutup Bagasi", "trunk", nearVid);
        OxTarget_AppendOpt(optsJson, sizeof(optsJson), optCount, "veh_hood", "Buka / Tutup Kap Mesin", "car", nearVid);
        if (onDuty && fid == FACTION_BENGKEL)
        {
            OxTarget_AppendOpt(optsJson, sizeof(optsJson), optCount, "mech_repair", "Perbaiki Kendaraan", "wrench", nearVid);
        }
    }

    // 4. Opsi Default Diri Sendiri jika tidak ada target khusus
    if (optCount == 0)
    {
        OxTarget_AppendOpt(optsJson, sizeof(optsJson), optCount, "open_inv", "Buka Tas (F2)", "bag", 0);
        OxTarget_AppendOpt(optsJson, sizeof(optsJson), optCount, "open_docs", "Buka Dokumen", "docs", 0);
        OxTarget_AppendOpt(optsJson, sizeof(optsJson), optCount, "open_billing", "Buka Tablet Billing", "cash", 0);
        OxTarget_AppendOpt(optsJson, sizeof(optsJson), optCount, "open_wardrobe", "Wardrobe & Toys (K)", "person", 0);
    }

    Lifestyle_EscapeJson(title, escTitle, sizeof(escTitle));
    format(json, sizeof(json), "{\"title\":\"%s\",\"options\":[%s]}", escTitle, optsJson);
    CEF_EmitEvent(playerid, BROWSER_ID_OXTARGET, "oxtarget:state", CEF_STR(json));
    return 1;
}

public OxTarget_Toggle(playerid)
{
    if (!gPlayer[playerid][pLoggedIn] || !gPlayer[playerid][pCefReady] || gPlayer[playerid][pKnockedDown]) return 0;
    if (gPlayer[playerid][pOxTargetOpen])
    {
        CefBridge_CloseOxTarget(playerid);
        return 1;
    }
    Lifestyle_CloseCompetingModals(playerid, BROWSER_ID_OXTARGET);
    return CefBridge_OpenOxTarget(playerid);
}

public OnCefOxTargetUiReady(playerid, browserid)
{
    if (browserid != BROWSER_ID_OXTARGET || !gPlayer[playerid][pOxTargetOpen] || !gPlayer[playerid][pLoggedIn]) return 1;
    OxTarget_SendContext(playerid);
    return 1;
}

public OnCefOxTargetClose(playerid, browserid)
{
    if (browserid != BROWSER_ID_OXTARGET) return 1;
    CefBridge_CloseOxTarget(playerid);
    return 1;
}

public OnCefOxTargetSelect(playerid, browserid, const action[], targetId)
{
    if (browserid != BROWSER_ID_OXTARGET || !gPlayer[playerid][pLoggedIn]) return 1;
    CefBridge_CloseOxTarget(playerid);

    if (!strcmp(action, "open_bank", true) || !strcmp(action, "open_atm", true)) { Bank_Open(playerid); return 1; }
    if (!strcmp(action, "open_payday", true)) { Payday_OpenUi(playerid); return 1; }
    if (!strcmp(action, "open_showroom", true)) { PC_EmulateCommand(playerid, "/showroom"); return 1; }
    if (!strcmp(action, "open_garage", true)) { PC_EmulateCommand(playerid, "/garasi"); return 1; }
    if (!strcmp(action, "open_shop", true)) { PC_EmulateCommand(playerid, "/toko"); return 1; }
    if (!strcmp(action, "open_faction", true)) { PC_EmulateCommand(playerid, "/faksi"); return 1; }
    if (!strcmp(action, "open_inv", true) || !strcmp(action, "give_cash_ui", true)) { Inv_ToggleTasHotkey(playerid); return 1; }
    if (!strcmp(action, "open_docs", true)) { Docs_OpenUi(playerid); return 1; }
    if (!strcmp(action, "open_billing", true)) { Billing_OpenUi(playerid); return 1; }
    if (!strcmp(action, "open_wardrobe", true)) { Wardrobe_ToggleHotkey(playerid); return 1; }

    if (!strcmp(action, "check_phys", true))
    {
        if (targetId >= 0 && targetId < MAX_PLAYERS && IsPlayerConnected(targetId) && gPlayer[targetId][pLoggedIn])
        {
            new Float:hp, Float:ap, tName[MAX_PLAYER_NAME + 1], msg[160];
            GetPlayerHealth(targetId, hp);
            GetPlayerArmour(targetId, ap);
            Player_GetRpName(targetId, tName, sizeof(tName));
            format(msg, sizeof(msg), "Kondisi %s: HP %.0f | Armor %.0f | Status: %s",
                tName, hp, ap, gPlayer[targetId][pKnockedDown] ? "PINGSAN / KRITIS" : "Sadar & Stabil");
            Hud_Notify(playerid, "info", "Cek Kondisi Fisik", msg, 5000);
        }
        return 1;
    }

    if (!strcmp(action, "ems_revive", true))
    {
        new cmd[32];
        format(cmd, sizeof(cmd), "/tolong %d", targetId);
        PC_EmulateCommand(playerid, cmd);
        return 1;
    }
    if (!strcmp(action, "ems_heal", true))
    {
        new cmd[32];
        format(cmd, sizeof(cmd), "/obati %d", targetId);
        PC_EmulateCommand(playerid, cmd);
        return 1;
    }
    if (!strcmp(action, "sapd_cuff", true))
    {
        FactionSvc_SapdToggleCuff(playerid, targetId);
        return 1;
    }
    if (!strcmp(action, "sapd_frisk", true))
    {
        FactionSvc_SapdFrisk(playerid, targetId);
        return 1;
    }
    if (!strcmp(action, "mech_repair", true))
    {
        PC_EmulateCommand(playerid, "/repair");
        return 1;
    }
    if (!strcmp(action, "veh_lock", true))
    {
        PC_EmulateCommand(playerid, "/kunci");
        return 1;
    }
    if (!strcmp(action, "veh_trunk", true) || !strcmp(action, "veh_hood", true))
    {
        if (targetId > 0 && targetId < MAX_VEHICLES && GetVehicleModel(targetId) != 0)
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
        }
        return 1;
    }
    return 1;
}

CMD:ototmata(playerid, const params[])
{
    #pragma unused params
    OxTarget_Toggle(playerid);
    return 1;
}
alias:ototmata("target")
