#if defined _SRC_FACTIONS_CEF_INC
    #endinput
#endif
#define _SRC_FACTIONS_CEF_INC

// Jembatan CEF Panel Duty & Operasional Per-Faksi (/faksi, /panelduty — BROWSER_ID_FACTION = 1012)
// - Payload dipecah menjadi 2 event ringkas (`faction:state` < 2900B & `faction:logs` < 2400B)
//   agar selalu jauh di bawah batas keras 4096 byte omp-cef v1.4.1.

forward OnCefFactionUiReady(playerid, browserid);
forward OnCefFactionClose(playerid, browserid);
forward OnCefFactionToggleDuty(playerid, browserid);
forward OnCefFactionVaultAction(playerid, browserid, const actionStr[], amount);
forward OnCefFactionMemberAction(playerid, browserid, const actionStr[], targetPid);
forward OnCefFactionGps(playerid, browserid, targetCode);
forward OnCefFactionSubmitReport(playerid, browserid, const category[], const note[]);
forward OnCefFactionAction(playerid, browserid, const actionStr[], targetParam, numParam, const textParam[]);
forward OnCefFactionReqLogs(playerid, browserid);
forward OnFactionLogsLoaded(playerid, seq);
forward FactionCef_OpenFamilyTab(playerid);
forward FactionCef_OpenDlogTab(playerid, targetid);

new gFactionUiInitialTab[MAX_PLAYERS][16];
new gFactionUiMode[MAX_PLAYERS][16];
new gFactionUiDlogTarget[MAX_PLAYERS];

static stock FactionCef_EscapeJson(const src[], dest[], maxLen)
{
    new out = 0;
    for (new i = 0; src[i] != '\0' && out < maxLen - 2; i++)
    {
        new c = src[i];
        if (c == '"' || c == '\\')
        {
            if (out >= maxLen - 3) break;
            dest[out++] = '\\';
            dest[out++] = c;
        }
        else if (c >= 32 && c != 127)
        {
            dest[out++] = c;
        }
    }
    dest[out] = '\0';
}

static stock FactionCef_CloseCompetingModals(playerid)
{
    if (gPlayer[playerid][pBankOpen]) Bank_Close(playerid);
    if (gPlayer[playerid][pShopOpen]) Shop_Close(playerid);
    if (gPlayer[playerid][pInvOpen])
    {
        Storage_CloseForPlayer(playerid);
        CefBridge_CloseInventory(playerid);
    }
    if (gPlayer[playerid][pAdminPanelOpen]) CefBridge_CloseAdmin(playerid);
    if (gPlayer[playerid][pTicketOpen]) CefBridge_CloseTicket(playerid);
    if (gPlayer[playerid][pVehicleUiOpen]) CefBridge_CloseVehicle(playerid);
    if (gPlayer[playerid][pJobUiOpen]) CefBridge_CloseJob(playerid);
    if (gPlayer[playerid][pCreditsOpen]) CefBridge_CloseCredits(playerid);
}

stock bool:FactionCef_Open(playerid)
{
    if (!gPlayer[playerid][pLoggedIn] || !gPlayer[playerid][pCefReady])
    {
        Hud_Notify(playerid, "error", "Panel Faksi", "Anda harus masuk kota dan CEF harus siap.", 3600);
        return false;
    }
    if (gPlayer[playerid][pKnockedDown])
    {
        Hud_Notify(playerid, "error", "Panel Faksi", "Tidak dapat membuka Panel Faksi saat pingsan.", 3600);
        return false;
    }
    new fid = gPlayer[playerid][pFactionId];
    if (fid < 1 || fid > FACTION_MAX_ID || !gFactions[fid][fdActive])
    {
        if (gPlayer[playerid][pFamilyId] > 0)
        {
            return (FactionCef_OpenFamilyTab(playerid) != 0);
        }
        Hud_Notify(playerid, "info", "Panel Faksi", "Anda belum tergabung di faksi mana pun. Gunakan /families untuk direktori gang atau hubungi pimpinan faksi.", 4500);
        return false;
    }

    format(gFactionUiMode[playerid], 16, "faction");
    format(gFactionUiInitialTab[playerid], 16, "ops");
    FactionCef_CloseCompetingModals(playerid);
    if (gPlayer[playerid][pFactionUiOpen])
    {
        Faction_SendUiState(playerid);
        Faction_SendUiLogs(playerid);
        if (fid == FACTION_SAPD) FacP2C_SendMdcAll(playerid);
        FacP2C_SendBlacklist(playerid);
        return true;
    }
    return (CefBridge_OpenFaction(playerid) != 0);
}

public FactionCef_OpenFamilyTab(playerid)
{
    if (!gPlayer[playerid][pLoggedIn] || !gPlayer[playerid][pCefReady] || gPlayer[playerid][pKnockedDown]) return 0;
    format(gFactionUiMode[playerid], 16, "family");
    format(gFactionUiInitialTab[playerid], 16, "family");
    FactionCef_CloseCompetingModals(playerid);
    if (gPlayer[playerid][pFactionUiOpen])
    {
        Faction_SendUiState(playerid);
        Family_SendUiState(playerid);
        return 1;
    }
    return CefBridge_OpenFaction(playerid);
}

public FactionCef_OpenDlogTab(playerid, targetid)
{
    if (!gPlayer[playerid][pLoggedIn] || !gPlayer[playerid][pCefReady] || gPlayer[playerid][pKnockedDown]) return 0;
    format(gFactionUiMode[playerid], 16, (gPlayer[playerid][pFactionId] == FACTION_EMS) ? "faction" : "dlog");
    format(gFactionUiInitialTab[playerid], 16, "dlog");
    gFactionUiDlogTarget[playerid] = targetid;
    FactionCef_CloseCompetingModals(playerid);
    if (gPlayer[playerid][pFactionUiOpen])
    {
        Faction_SendUiState(playerid);
        FacP2C_FetchDamageLogs(playerid, targetid);
        return 1;
    }
    return CefBridge_OpenFaction(playerid);
}

public Faction_SendUiFeedback(playerid, bool:ok, const message[])
{
    if (playerid < 0 || playerid >= MAX_PLAYERS || !IsPlayerConnected(playerid)) return 0;
    if (gPlayer[playerid][pFactionUiOpen])
    {
        CEF_EmitEvent(playerid, BROWSER_ID_FACTION, "faction:feedback", CEF_BOOL(ok), CEF_STR(message));
    }
    else
    {
        Hud_Notify(playerid, ok ? "success" : "error", "Faksi", message, 4200);
    }
    return 1;
}

static stock FactionCef_BuildCallsJson(playerid, dest[], maxLen, maxItems)
{
    new Float:px, Float:py, Float:pz;
    GetPlayerPos(playerid, px, py, pz);
    dest[0] = '\0';
    strcat(dest, "[", maxLen);
    new bool:first = true, shown = 0;
    new row[192], escCaller[48], escMsg[112];
    for (new i = 0; i < FACTION_DISPATCH_MAX && shown < maxItems; i++)
    {
        if (!gDispatchCalls[i][fcActive]) continue;
        new dist = floatround(VectorSize(gDispatchCalls[i][fcPosX] - px, gDispatchCalls[i][fcPosY] - py, gDispatchCalls[i][fcPosZ] - pz));
        FactionCef_EscapeJson(gDispatchCalls[i][fcCallerName], escCaller, sizeof(escCaller));
        FactionCef_EscapeJson(gDispatchCalls[i][fcMessage], escMsg, sizeof(escMsg));
        format(row, sizeof(row), "%s{\"id\":%d,\"caller\":\"%s\",\"msg\":\"%s\",\"dist\":%d,\"claimed\":%s}",
            first ? "" : ",", gDispatchCalls[i][fcId], escCaller, escMsg, dist,
            (gDispatchCalls[i][fcClaimedByPid] != INVALID_PLAYER_ID) ? "true" : "false");
        if (strlen(dest) + strlen(row) + 4 >= maxLen) break;
        strcat(dest, row, maxLen);
        first = false;
        shown++;
    }
    strcat(dest, "]", maxLen);
}

static stock FactionCef_BuildOrdersJson(playerid, bool:isTrans, dest[], maxLen)
{
    new Float:px, Float:py, Float:pz;
    GetPlayerPos(playerid, px, py, pz);
    dest[0] = '\0';
    strcat(dest, "[", maxLen);
    new bool:first = true, shown = 0;
    new row[192], escCaller[48], escMsg[112];
    for (new i = 0; i < FACTION_ORDER_MAX && shown < 5; i++)
    {
        new bool:act = isTrans ? gTransOrders[i][fcActive] : gGojekOrders[i][fcActive];
        if (!act) continue;
        new oid = isTrans ? gTransOrders[i][fcId] : gGojekOrders[i][fcId];
        new Float:ox = isTrans ? gTransOrders[i][fcPosX] : gGojekOrders[i][fcPosX];
        new Float:oy = isTrans ? gTransOrders[i][fcPosY] : gGojekOrders[i][fcPosY];
        new Float:oz = isTrans ? gTransOrders[i][fcPosZ] : gGojekOrders[i][fcPosZ];
        new claimedPid = isTrans ? gTransOrders[i][fcClaimedByPid] : gGojekOrders[i][fcClaimedByPid];
        new dist = floatround(VectorSize(ox - px, oy - py, oz - pz));
        if (isTrans)
        {
            FactionCef_EscapeJson(gTransOrders[i][fcCallerName], escCaller, sizeof(escCaller));
            FactionCef_EscapeJson(gTransOrders[i][fcMessage], escMsg, sizeof(escMsg));
        }
        else
        {
            FactionCef_EscapeJson(gGojekOrders[i][fcCallerName], escCaller, sizeof(escCaller));
            FactionCef_EscapeJson(gGojekOrders[i][fcMessage], escMsg, sizeof(escMsg));
        }
        format(row, sizeof(row), "%s{\"id\":%d,\"caller\":\"%s\",\"msg\":\"%s\",\"dist\":%d,\"claimed\":%s}",
            first ? "" : ",", oid, escCaller, escMsg, dist, (claimedPid != INVALID_PLAYER_ID) ? "true" : "false");
        if (strlen(dest) + strlen(row) + 4 >= maxLen) break;
        strcat(dest, row, maxLen);
        first = false;
        shown++;
    }
    strcat(dest, "]", maxLen);
}

public Faction_SendUiState(playerid)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS || !IsPlayerConnected(playerid) || !gPlayer[playerid][pFactionUiOpen]) return 0;
    new fid = gPlayer[playerid][pFactionId];
    if (gFactionUiMode[playerid][0] == '\0') format(gFactionUiMode[playerid], 16, (fid >= 1 && fid <= FACTION_MAX_ID) ? "faction" : "family");
    if (gFactionUiInitialTab[playerid][0] == '\0') format(gFactionUiInitialTab[playerid], 16, !strcmp(gFactionUiMode[playerid], "family", true) ? "family" : "ops");

    new bool:isFamilyMode = !strcmp(gFactionUiMode[playerid], "family", true);
    new bool:isDlogOnly = !strcmp(gFactionUiMode[playerid], "dlog", true);

    if (isFamilyMode || isDlogOnly || fid < 1 || fid > FACTION_MAX_ID || !gFactions[fid][fdActive])
    {
        static emptyPayload[720];
        new modeStr[16];
        format(modeStr, sizeof(modeStr), "%s", isDlogOnly ? "dlog" : "family");
        format(emptyPayload, sizeof(emptyPayload),
            "{\"panelMode\":\"%s\",\"factionId\":0,\"name\":\"%s\",\"tag\":\"%s\",\"color\":\"%s\",\"vault\":0," \
            "\"selfPid\":%d,\"rank\":0,\"rankName\":\"Warga\",\"duty\":false,\"dutySec\":0,\"shiftActions\":0," \
            "\"canManage\":false,\"nearDuty\":false,\"inBay\":false,\"compCount\":0," \
            "\"cash\":%d,\"bank\":%d,\"redMoney\":%d,\"onlineTotal\":0,\"onlineDuty\":0," \
            "\"initialTab\":\"%s\",\"isAdmin\":%s,\"inFamily\":%s,\"familyId\":%d," \
            "\"members\":[],\"nearby\":[],\"extra\":{}}",
            modeStr,
            isDlogOnly ? "Inspeksi Luka Medis" : "Portal Gang & Families",
            isDlogOnly ? "DLOG" : "GANG",
            isDlogOnly ? "#FB7185" : "#EF4444",
            playerid, gPlayer[playerid][pCash], gPlayer[playerid][pBank], Inv_CountItem(playerid, INV_ITEM_RED_MONEY),
            isDlogOnly ? "dlog" : "family",
            (Admin_GetLevel(playerid) >= 1) ? "true" : "false",
            (gPlayer[playerid][pFamilyId] > 0) ? "true" : "false",
            gPlayer[playerid][pFamilyId]);
        CEF_EmitEvent(playerid, BROWSER_ID_FACTION, "faction:state", CEF_STR(emptyPayload));
        return 1;
    }

    new escName[80], escTag[24], escColor[24], rankName[32], escRank[48];
    FactionCef_EscapeJson(gFactions[fid][fdName], escName, sizeof(escName));
    FactionCef_EscapeJson(gFactions[fid][fdTag], escTag, sizeof(escTag));
    FactionCef_EscapeJson(gFactions[fid][fdColorHex], escColor, sizeof(escColor));
    Faction_GetRankName(fid, gPlayer[playerid][pFactionRank], rankName, sizeof(rankName));
    FactionCef_EscapeJson(rankName, escRank, sizeof(escRank));

    new bool:nearDuty = (GetPlayerInterior(playerid) == 0 && GetPlayerVirtualWorld(playerid) == 0
        && IsPlayerInRangeOfPoint(playerid, 6.0, gFactions[fid][fdDutyX], gFactions[fid][fdDutyY], gFactions[fid][fdDutyZ]));
    new bool:inBay = (fid == FACTION_BENGKEL) ? FactionSvc_IsInBengkelBay(playerid) : false;
    new compCount = (fid == FACTION_BENGKEL) ? Inv_CountItem(playerid, FACTION_ITEM_KOMPONEN) : 0;
    new dutySec = FactionCore_GetDutyElapsedSec(playerid);

    // 1. Anggota online (maks 10 -> < 800B)
    static membersJson[896];
    membersJson[0] = '\0';
    strcat(membersJson, "[", sizeof(membersJson));
    new bool:firstM = true, shownM = 0;
    new mRow[144], pName[MAX_PLAYER_NAME + 1], escPName[48], mRank[32], escMRank[48];
    for (new idx = 0; idx < gConnectedCount && shownM < 10; idx++)
    {
        new p = gConnectedPlayers[idx];
        if (!IsPlayerConnected(p) || !gPlayer[p][pLoggedIn] || gPlayer[p][pFactionId] != fid) continue;
        Player_GetRpName(p, pName, sizeof(pName));
        FactionCef_EscapeJson(pName, escPName, sizeof(escPName));
        Faction_GetRankName(fid, gPlayer[p][pFactionRank], mRank, sizeof(mRank));
        FactionCef_EscapeJson(mRank, escMRank, sizeof(escMRank));
        format(mRow, sizeof(mRow), "%s{\"pid\":%d,\"name\":\"%s\",\"rank\":%d,\"rankName\":\"%s\",\"duty\":%s}",
            firstM ? "" : ",", p, escPName, gPlayer[p][pFactionRank], escMRank, gFactionPlayer[p][fpDuty] ? "true" : "false");
        if (strlen(membersJson) + strlen(mRow) + 4 >= sizeof(membersJson)) break;
        strcat(membersJson, mRow, sizeof(membersJson));
        firstM = false;
        shownM++;
    }
    strcat(membersJson, "]", sizeof(membersJson));

    // 2. Warga sekitar <= 8m (maks 5 -> < 550B)
    new Float:px, Float:py, Float:pz;
    GetPlayerPos(playerid, px, py, pz);
    new pInt = GetPlayerInterior(playerid), pVw = GetPlayerVirtualWorld(playerid);
    static nearbyJson[640];
    nearbyJson[0] = '\0';
    strcat(nearbyJson, "[", sizeof(nearbyJson));
    new bool:firstN = true, shownN = 0;
    new nRow[160];
    for (new idx = 0; idx < gConnectedCount && shownN < 5; idx++)
    {
        new p = gConnectedPlayers[idx];
        if (p == playerid || !IsPlayerConnected(p) || !gPlayer[p][pLoggedIn]) continue;
        if (GetPlayerInterior(p) != pInt || GetPlayerVirtualWorld(p) != pVw) continue;
        new Float:tx, Float:ty, Float:tz;
        GetPlayerPos(p, tx, ty, tz);
        new Float:d = VectorSize(tx - px, ty - py, tz - pz);
        if (d > 8.0) continue;
        new Float:hp = 100.0;
        GetPlayerHealth(p, hp);
        Player_GetRpName(p, pName, sizeof(pName));
        FactionCef_EscapeJson(pName, escPName, sizeof(escPName));
        format(nRow, sizeof(nRow),
            "%s{\"pid\":%d,\"name\":\"%s\",\"hp\":%d,\"ko\":%s,\"cuffed\":%s,\"ktp\":%s,\"sim\":%s,\"hunt\":%s,\"bpjs\":%s,\"dist\":%d}",
            firstN ? "" : ",", p, escPName, floatround(hp),
            gPlayer[p][pKnockedDown] ? "true" : "false",
            gFactionPlayer[p][fpCuffed] ? "true" : "false",
            gPlayer[p][pHasKtp] ? "true" : "false",
            gPlayer[p][pHasSim] ? "true" : "false",
            gPlayer[p][pHasHuntLicense] ? "true" : "false",
            gPlayer[p][pHasBpjs] ? "true" : "false",
            floatround(d));
        if (strlen(nearbyJson) + strlen(nRow) + 4 >= sizeof(nearbyJson)) break;
        strcat(nearbyJson, nRow, sizeof(nearbyJson));
        firstN = false;
        shownN++;
    }
    strcat(nearbyJson, "]", sizeof(nearbyJson));

    // 3. Data khusus mekanik tiap faksi (< 850B)
    static extraJson[896];
    format(extraJson, sizeof(extraJson), "{}");
    if (fid == FACTION_SAPD)
    {
        static callsBuf[768];
        FactionCef_BuildCallsJson(playerid, callsBuf, sizeof(callsBuf), 4);
        format(extraJson, sizeof(extraJson), "{\"calls\":%s}", callsBuf);
    }
    else if (fid == FACTION_EMS)
    {
        static koBuf[448], callsBuf[384];
        koBuf[0] = '\0';
        strcat(koBuf, "[", sizeof(koBuf));
        new bool:firstK = true, shownK = 0;
        for (new idx = 0; idx < gConnectedCount && shownK < 4; idx++)
        {
            new p = gConnectedPlayers[idx];
            if (!IsPlayerConnected(p) || !gPlayer[p][pLoggedIn] || !gPlayer[p][pKnockedDown]) continue;
            new Float:kx, Float:ky, Float:kz;
            GetPlayerPos(p, kx, ky, kz);
            new dist = floatround(VectorSize(kx - px, ky - py, kz - pz));
            Player_GetRpName(p, pName, sizeof(pName));
            FactionCef_EscapeJson(pName, escPName, sizeof(escPName));
            format(nRow, sizeof(nRow), "%s{\"pid\":%d,\"name\":\"%s\",\"dist\":%d}", firstK ? "" : ",", p, escPName, dist);
            if (strlen(koBuf) + strlen(nRow) + 4 >= sizeof(koBuf)) break;
            strcat(koBuf, nRow, sizeof(koBuf));
            firstK = false;
            shownK++;
        }
        strcat(koBuf, "]", sizeof(koBuf));
        FactionCef_BuildCallsJson(playerid, callsBuf, sizeof(callsBuf), 2);
        format(extraJson, sizeof(extraJson), "{\"koList\":%s,\"calls\":%s}", koBuf, callsBuf);
    }
    else if (fid == FACTION_BENGKEL)
    {
        new vid = Veh_FindNearestAny(playerid, 6.5);
        if (vid != INVALID_VEHICLE_ID && IsValidVehicle(vid))
        {
            new model = GetVehicleModel(vid);
            new vName[49], escVName[64], plate[24], escPlate[32];
            Veh_GetModelName(model, vName, sizeof(vName));
            FactionCef_EscapeJson(vName, escVName, sizeof(escVName));
            if (gVehRuntime[vid][vrActive] && gVehRuntime[vid][vrPlate][0] != '\0')
                format(plate, sizeof(plate), "%s", gVehRuntime[vid][vrPlate]);
            else
                format(plate, sizeof(plate), "KOTA-%d", vid);
            FactionCef_EscapeJson(plate, escPlate, sizeof(escPlate));
            new Float:vhp = 1000.0;
            GetVehicleHealth(vid, vhp);
            format(extraJson, sizeof(extraJson),
                "{\"nearVeh\":{\"vid\":%d,\"model\":%d,\"name\":\"%s\",\"plate\":\"%s\",\"hp\":%d,\"c1\":%d,\"c2\":%d}}",
                vid, model, escVName, escPlate, floatround(vhp),
                gVehRuntime[vid][vrActive] ? gVehRuntime[vid][vrColor1] : 1,
                gVehRuntime[vid][vrActive] ? gVehRuntime[vid][vrColor2] : 1);
        }
        else
        {
            format(extraJson, sizeof(extraJson), "{\"nearVeh\":null}");
        }
    }
    else if (fid == FACTION_GOJEK)
    {
        static ordBuf[768];
        FactionCef_BuildOrdersJson(playerid, false, ordBuf, sizeof(ordBuf));
        format(extraJson, sizeof(extraJson), "{\"orders\":%s}", ordBuf);
    }
    else if (fid == FACTION_TRANS)
    {
        static ordBuf[768];
        FactionCef_BuildOrdersJson(playerid, true, ordBuf, sizeof(ordBuf));
        format(extraJson, sizeof(extraJson), "{\"orders\":%s}", ordBuf);
    }

    static payload[3456];
    format(payload, sizeof(payload),
        "{\"panelMode\":\"faction\",\"factionId\":%d,\"name\":\"%s\",\"tag\":\"%s\",\"color\":\"%s\",\"vault\":%d," \
        "\"selfPid\":%d,\"rank\":%d,\"rankName\":\"%s\",\"duty\":%s,\"dutySec\":%d,\"shiftActions\":%d," \
        "\"canManage\":%s,\"nearDuty\":%s,\"inBay\":%s,\"compCount\":%d," \
        "\"cash\":%d,\"bank\":%d,\"redMoney\":%d,\"onlineTotal\":%d,\"onlineDuty\":%d," \
        "\"initialTab\":\"%s\",\"isAdmin\":%s,\"inFamily\":%s,\"familyId\":%d," \
        "\"members\":%s,\"nearby\":%s,\"extra\":%s}",
        fid, escName, escTag, escColor, gFactions[fid][fdVaultBalance],
        playerid, gPlayer[playerid][pFactionRank], escRank,
        gFactionPlayer[playerid][fpDuty] ? "true" : "false",
        dutySec, gFactionPlayer[playerid][fpShiftActionCount],
        (gPlayer[playerid][pFactionRank] >= FACTION_LEADER_RANK) ? "true" : "false",
        nearDuty ? "true" : "false",
        inBay ? "true" : "false",
        compCount,
        gPlayer[playerid][pCash], gPlayer[playerid][pBank], Inv_CountItem(playerid, INV_ITEM_RED_MONEY),
        Faction_CountOnline(fid, false), Faction_CountOnline(fid, true),
        gFactionUiInitialTab[playerid],
        (Admin_GetLevel(playerid) >= 1) ? "true" : "false",
        (gPlayer[playerid][pFamilyId] > 0) ? "true" : "false",
        gPlayer[playerid][pFamilyId],
        membersJson, nearbyJson, extraJson
    );
    CEF_EmitEvent(playerid, BROWSER_ID_FACTION, "faction:state", CEF_STR(payload));
    return 1;
}

public Faction_SendUiLogs(playerid)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS || !IsPlayerConnected(playerid) || !gPlayer[playerid][pFactionUiOpen]) return 0;
    new fid = gPlayer[playerid][pFactionId];
    if (fid < 1 || fid > FACTION_MAX_ID || !Db_IsConnected()) return 0;

    new q[256];
    mysql_format(gDbHandle, q, sizeof(q),
        "SELECT char_name, action_type, summary, duration_sec, DATE_FORMAT(created_at, '%%d/%%m %%H:%%i') AS ts " \
        "FROM faction_duty_logs WHERE faction_id=%d ORDER BY id DESC LIMIT 12",
        fid);
    mysql_tquery(gDbHandle, q, "OnFactionLogsLoaded", "ii", playerid, gFactionPlayer[playerid][fpSessionSeq]);
    return 1;
}

public OnFactionLogsLoaded(playerid, seq)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS || !IsPlayerConnected(playerid)
        || gFactionPlayer[playerid][fpSessionSeq] != seq || !gPlayer[playerid][pFactionUiOpen]) return 1;

    new rows = cache_num_rows();
    static json[2688];
    json[0] = '\0';
    strcat(json, "{\"logs\":[", sizeof(json));
    new row[288], cName[33], aType[25], sum[181], ts[20];
    new escName[48], escType[32], escSum[208], escTs[24];
    for (new r = 0; r < rows && r < 12; r++)
    {
        new dur = 0;
        cache_get_value_name(r, "char_name", cName, sizeof(cName));
        cache_get_value_name(r, "action_type", aType, sizeof(aType));
        cache_get_value_name(r, "summary", sum, sizeof(sum));
        cache_get_value_name_int(r, "duration_sec", dur);
        cache_get_value_name(r, "ts", ts, sizeof(ts));
        FactionCef_EscapeJson(cName, escName, sizeof(escName));
        FactionCef_EscapeJson(aType, escType, sizeof(escType));
        FactionCef_EscapeJson(sum, escSum, sizeof(escSum));
        FactionCef_EscapeJson(ts, escTs, sizeof(escTs));
        format(row, sizeof(row),
            "%s{\"name\":\"%s\",\"type\":\"%s\",\"summary\":\"%s\",\"dur\":%d,\"ts\":\"%s\"}",
            r > 0 ? "," : "", escName, escType, escSum, dur, escTs);
        if (strlen(json) + strlen(row) + 6 >= sizeof(json)) break;
        strcat(json, row, sizeof(json));
    }
    strcat(json, "]}", sizeof(json));
    CEF_EmitEvent(playerid, BROWSER_ID_FACTION, "faction:logs", CEF_STR(json));
    return 1;
}

static stock bool:FactionCef_RateLimitOk(playerid)
{
    new now = GetTickCount();
    if (now - gFactionPlayer[playerid][fpLastActionTick] < 650)
    {
        Faction_SendUiFeedback(playerid, false, "Tunggu sesaat sebelum menekan aksi lagi.");
        return false;
    }
    gFactionPlayer[playerid][fpLastActionTick] = now;
    return true;
}

public OnCefFactionUiReady(playerid, browserid)
{
    if (browserid != BROWSER_ID_FACTION || !gPlayer[playerid][pLoggedIn] || !gPlayer[playerid][pFactionUiOpen]) return 1;
    Faction_SendUiState(playerid);
    if (!strcmp(gFactionUiMode[playerid], "family", true))
    {
        Family_SendUiState(playerid);
        return 1;
    }
    if (!strcmp(gFactionUiMode[playerid], "dlog", true))
    {
        FacP2C_FetchDamageLogs(playerid, gFactionUiDlogTarget[playerid]);
        return 1;
    }
    if (gPlayer[playerid][pFactionId] >= 1)
    {
        Faction_SendUiLogs(playerid);
        FacP2C_SendBlacklist(playerid);
    }
    if (gPlayer[playerid][pFactionId] == FACTION_SAPD)
    {
        FacP2C_SendMdcAll(playerid);
    }
    if (gPlayer[playerid][pFactionId] == FACTION_EMS && !strcmp(gFactionUiInitialTab[playerid], "dlog", true))
    {
        FacP2C_FetchDamageLogs(playerid, gFactionUiDlogTarget[playerid]);
    }
    return 1;
}

public OnCefFactionClose(playerid, browserid)
{
    if (browserid != BROWSER_ID_FACTION) return 1;
    CefBridge_CloseFaction(playerid);
    return 1;
}

public OnCefFactionToggleDuty(playerid, browserid)
{
    if (browserid != BROWSER_ID_FACTION || !gPlayer[playerid][pLoggedIn] || !gPlayer[playerid][pFactionUiOpen]) return 1;
    if (strcmp(gFactionUiMode[playerid], "faction", true) != 0) return 1;
    if (!FactionCef_RateLimitOk(playerid)) return 1;
    FactionCore_ToggleDuty(playerid, true);
    return 1;
}

public OnCefFactionReqLogs(playerid, browserid)
{
    if (browserid != BROWSER_ID_FACTION || !gPlayer[playerid][pLoggedIn] || !gPlayer[playerid][pFactionUiOpen]) return 1;
    Faction_SendUiState(playerid);
    if (!strcmp(gFactionUiMode[playerid], "family", true))
    {
        Family_SendUiState(playerid);
        return 1;
    }
    if (!strcmp(gFactionUiMode[playerid], "dlog", true))
    {
        FacP2C_FetchDamageLogs(playerid, gFactionUiDlogTarget[playerid]);
        return 1;
    }
    Faction_SendUiLogs(playerid);
    return 1;
}

public OnCefFactionSubmitReport(playerid, browserid, const category[], const note[])
{
    if (browserid != BROWSER_ID_FACTION || !gPlayer[playerid][pLoggedIn] || !gPlayer[playerid][pFactionUiOpen]) return 1;
    if (strcmp(gFactionUiMode[playerid], "faction", true) != 0) return 1;
    if (!FactionCef_RateLimitOk(playerid)) return 1;

    new fid = gPlayer[playerid][pFactionId];
    if (fid < 1 || fid > FACTION_MAX_ID || !gFactions[fid][fdActive]) return 1;

    new cleanCat[32], cleanNote[136];
    Econ_SanitizeText(category, cleanCat, sizeof(cleanCat));
    Econ_SanitizeText(note, cleanNote, sizeof(cleanNote));
    if (strlen(cleanNote) < 5)
    {
        Faction_SendUiFeedback(playerid, false, "Catatan laporan kegiatan wajib minimal 5 karakter.");
        return 1;
    }
    if (cleanCat[0] == '\0') format(cleanCat, sizeof(cleanCat), "Laporan");

    new fullSum[176];
    format(fullSum, sizeof(fullSum), "[%s] %s", cleanCat, cleanNote);
    gFactionPlayer[playerid][fpShiftActionCount]++;
    FactionCore_LogDutyActivity(fid, playerid, "report", fullSum, FactionCore_GetDutyElapsedSec(playerid));
    Faction_SendUiFeedback(playerid, true, "Laporan kegiatan duty berhasil disimpan ke database faksi!");
    Faction_SendUiState(playerid);
    return 1;
}

CMD:showbadge(playerid, const params[])
{
    #pragma unused params
    new fid = gPlayer[playerid][pFactionId];
    if (!gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pKnockedDown]) return 1;
    if ((fid != FACTION_SAPD && fid != FACTION_EMS) || !gFactions[fid][fdActive] || !gFactionPlayer[playerid][fpDuty])
    {
        Hud_SendToast(playerid, "error", "Identitas dinas", "Khusus SAPD dan EMS saat bertugas.", 3000);
        return 1;
    }
    if (!FactionCef_RateLimitOk(playerid)) return 1;
    new holder[MAX_PLAYER_NAME + 1], rank[40], safeName[52], safeRank[82], dob[32], payload[480];
    Player_GetRpName(playerid, holder, sizeof holder);
    Faction_GetRankName(fid, gPlayer[playerid][pFactionRank], rank, sizeof rank);
    FactionCef_EscapeJson(holder, safeName, sizeof safeName);
    FactionCef_EscapeJson(rank, safeRank, sizeof safeRank);
    FactionCef_EscapeJson(gPlayer[playerid][pBirthdate], dob, sizeof dob);
    format(payload, sizeof payload, "{\"kind\":\"%s\",\"holder\":\"%s\",\"dob\":\"%s\",\"rank\":\"%s\",\"badgeNo\":\"%06d\",\"faction\":\"%s\",\"status\":\"ON DUTY\"}",
        fid == FACTION_SAPD ? "police" : "ambulance", safeName, dob, safeRank, gPlayer[playerid][pCharId],
        fid == FACTION_SAPD ? "SAPD" : "EMS");
    Inv_ShowNearbyCard(playerid, payload);
    return 1;
}

static stock bool:Mdt_CanRead(playerid, fid, section)
{
    if (!IsPlayerConnected(playerid) || !gPlayer[playerid][pLoggedIn]
        || !gPlayer[playerid][pFactionUiOpen] || gPlayer[playerid][pKnockedDown]
        || strcmp(gFactionUiMode[playerid], "faction", true)
        || !gFactionPlayer[playerid][fpDuty] || gPlayer[playerid][pFactionId] != fid) return false;
    if (fid != FACTION_SAPD && fid != FACTION_EMS) return false;
    if (!gFactions[fid][fdActive]) return false;
    if (section == 0) return true;
    if (fid == FACTION_SAPD) return section == 1 || section == 2;
    return section == 3;
}

forward OnMdtRows(playerid, session, cid, fid, section, request);
public OnMdtRows(playerid, session, cid, fid, section, request)
{
    if (!Mdt_CanRead(playerid, fid, section) || gFactionPlayer[playerid][fpSessionSeq] != session
        || gPlayer[playerid][pCharId] != cid) return 1;
    new count = cache_num_rows(), title[65], detail[192];
    for (new i = 0; i < count && i < 15; i++)
    {
        cache_get_value_name(i, "title", title, sizeof title);
        cache_get_value_name(i, "detail", detail, sizeof detail);
        CEF_EmitEvent(playerid, BROWSER_ID_FACTION, "mdt:row", CEF_INT(request), CEF_INT(section), CEF_STR(title), CEF_STR(detail));
    }
    CEF_EmitEvent(playerid, BROWSER_ID_FACTION, "mdt:done", CEF_INT(request), CEF_INT(section), CEF_INT(count));
    return 1;
}

static stock Mdt_Search(playerid, section, request, const term[])
{
    new fid = gPlayer[playerid][pFactionId];
    if (!Mdt_CanRead(playerid, fid, section) || strlen(term) > 32) return 1;
    new query[512];
    switch (section)
    {
        case 0: mysql_format(gDbHandle, query, sizeof query,
            "SELECT name AS title, CONCAT('ID #',id) AS detail FROM characters WHERE LOCATE('%e',name)>0 ORDER BY name LIMIT 15", term);
        case 1: mysql_format(gDbHandle, query, sizeof query,
            "SELECT v.plate AS title, CONCAT(v.name,' - ',c.name) AS detail FROM vehicles v JOIN characters c ON c.id=v.owner_char_id WHERE LOCATE('%e',v.plate)>0 OR LOCATE('%e',c.name)>0 ORDER BY v.id DESC LIMIT 15", term, term);
        case 2: mysql_format(gDbHandle, query, sizeof query,
            "SELECT char_name AS title, CONCAT(created_at,' - ',offense) AS detail FROM criminal_records WHERE LOCATE('%e',char_name)>0 ORDER BY id DESC LIMIT 15", term);
        case 3: mysql_format(gDbHandle, query, sizeof query,
            "SELECT c.name AS title, CONCAT(d.created_at,' - Cedera ',ROUND(d.damage_amount,1),' / bagian tubuh ',d.body_part) AS detail FROM damage_logs d JOIN characters c ON c.id=d.victim_char_id WHERE LOCATE('%e',c.name)>0 ORDER BY d.id DESC LIMIT 15", term);
        default: return 1;
    }
    mysql_tquery(gDbHandle, query, "OnMdtRows", "iiiiii", playerid, gFactionPlayer[playerid][fpSessionSeq],
        gPlayer[playerid][pCharId], fid, section, request);
    return 1;
}


public OnCefFactionAction(playerid, browserid, const actionStr[], targetParam, numParam, const textParam[])
{
    if (browserid != BROWSER_ID_FACTION || !gPlayer[playerid][pLoggedIn] || !gPlayer[playerid][pFactionUiOpen]) return 1;
    if (!FactionCef_RateLimitOk(playerid)) return 1;

    if (!strcmp(actionStr, "mdt_search", true)) return Mdt_Search(playerid, targetParam, numParam, textParam);

    // 0. Aksi Fase 2C (Families, MDC Lanjutan, Damage Logs, Blacklist, 18 Resep Lounge, Surat Resmi)
    if (FacP2C_HandleCefAction(playerid, gFactionUiMode[playerid], actionStr, targetParam, numParam, textParam)) return 1;

    if (strcmp(gFactionUiMode[playerid], "faction", true) != 0)
    {
        Faction_SendUiFeedback(playerid, false, "Aksi faksi legal tidak tersedia pada mode panel ini.");
        return 1;
    }

    new fid = gPlayer[playerid][pFactionId];
    if (fid < 1 || fid > FACTION_MAX_ID || !gFactions[fid][fdActive]) return 1;

    // 1. SAPD Actions
    if (!strcmp(actionStr, "sapd_cuff", true)) { FactionSvc_SapdToggleCuff(playerid, targetParam); return 1; }
    if (!strcmp(actionStr, "sapd_frisk", true)) { FactionSvc_SapdFrisk(playerid, targetParam); return 1; }
    if (!strcmp(actionStr, "sapd_sim", true)) { FactionSvc_SapdIssueSim(playerid, targetParam); return 1; }
    if (!strcmp(actionStr, "sapd_mdc", true)) { FactionSvc_SapdMdc(playerid, targetParam); return 1; }
    if (!strcmp(actionStr, "sapd_fine", true)) { FactionSvc_SapdFine(playerid, targetParam, numParam, textParam); return 1; }
    if (!strcmp(actionStr, "sapd_jail", true)) { FactionSvc_SapdJail(playerid, targetParam, numParam, textParam); return 1; }

    // 2. EMS Actions
    if (!strcmp(actionStr, "ems_revive", true)) { FactionSvc_EmsRevive(playerid, targetParam); return 1; }
    if (!strcmp(actionStr, "ems_heal", true)) { FactionSvc_EmsHeal(playerid, targetParam); return 1; }
    if (!strcmp(actionStr, "ems_bpjs", true)) { FactionSvc_EmsIssueBpjs(playerid, targetParam); return 1; }
    if (!strcmp(actionStr, "ems_gps_ko", true))
    {
        if (fid != FACTION_EMS || !gFactionPlayer[playerid][fpDuty])
        {
            Faction_SendUiFeedback(playerid, false, "Radar GPS pasien KO khusus EMS ON DUTY.");
            return 1;
        }
        if (targetParam < 0 || targetParam >= MAX_PLAYERS || !IsPlayerConnected(targetParam) || !gPlayer[targetParam][pKnockedDown])
        {
            Faction_SendUiFeedback(playerid, false, "Pasien tersebut sudah sadar atau tidak tersedia.");
            Faction_SendUiState(playerid);
            return 1;
        }
        new Float:kx, Float:ky, Float:kz;
        GetPlayerPos(targetParam, kx, ky, kz);
        Minimap_SetJobCheckpoint(playerid, kx, ky, kz, 4.5);
        new tName[MAX_PLAYER_NAME + 1], msg[128];
        Player_GetRpName(targetParam, tName, sizeof(tName));
        format(msg, sizeof(msg), "GPS diarahkan ke lokasi pasien pingsan: %s.", tName);
        Faction_SendUiFeedback(playerid, true, msg);
        Hud_Notify(playerid, "info", "EMS · Evakuasi", msg, 4500);
        return 1;
    }

    // 3. Dispatch 911 (SAPD & EMS)
    if (!strcmp(actionStr, "dispatch_gps", true) || !strcmp(actionStr, "dispatch_close", true))
    {
        if ((fid != FACTION_SAPD && fid != FACTION_EMS) || !gFactionPlayer[playerid][fpDuty])
        {
            Faction_SendUiFeedback(playerid, false, "Aksi Dispatch 911 khusus SAPD/EMS ON DUTY.");
            return 1;
        }
        for (new i = 0; i < FACTION_DISPATCH_MAX; i++)
        {
            if (gDispatchCalls[i][fcActive] && gDispatchCalls[i][fcId] == targetParam)
            {
                if (!strcmp(actionStr, "dispatch_close", true))
                {
                    gDispatchCalls[i][fcActive] = false;
                    Faction_SendUiFeedback(playerid, true, "Panggilan 911 ditandai selesai.");
                }
                else
                {
                    gDispatchCalls[i][fcClaimedByPid] = playerid;
                    Minimap_SetJobCheckpoint(playerid, gDispatchCalls[i][fcPosX], gDispatchCalls[i][fcPosY], gDispatchCalls[i][fcPosZ], 5.0);
                    Faction_SendUiFeedback(playerid, true, "GPS diarahkan ke TKP panggilan 911!");
                    Hud_Notify(playerid, "info", "Dispatch 911", "Penanda merah TKP 911 aktif di radar Anda.", 4200);
                }
                Faction_SendUiState(playerid);
                return 1;
            }
        }
        Faction_SendUiFeedback(playerid, false, "Panggilan 911 sudah tidak aktif.");
        Faction_SendUiState(playerid);
        return 1;
    }

    // 4. Pemerintah Actions
    if (!strcmp(actionStr, "gov_ktp", true)) { FactionSvc_GovIssueKtp(playerid, targetParam); return 1; }
    if (!strcmp(actionStr, "gov_hunt", true)) { FactionSvc_GovIssueHunt(playerid, targetParam); return 1; }
    if (!strcmp(actionStr, "gov_announce", true)) { FactionSvc_GovAnnounce(playerid, textParam); return 1; }

    // 5. Bengkel Actions
    if (!strcmp(actionStr, "mech_repair", true)) { FactionSvc_MechRepair(playerid); return 1; }
    if (!strcmp(actionStr, "mech_repaint", true)) { FactionSvc_MechRepaint(playerid, targetParam, numParam); return 1; }

    // 6. Pedagang Actions
    if (!strcmp(actionStr, "pedagang_cook", true)) { FactionSvc_PedagangCook(playerid, numParam); return 1; }

    // 7. Tagihan Layanan Atomik (Bengkel, Pedagang, Gojek, Trans)
    if (!strcmp(actionStr, "service_bill", true)) { FactionSvc_BillCitizen(playerid, targetParam, numParam, textParam); return 1; }

    // 8. Gojek & Trans Order Dispatch
    if (!strcmp(actionStr, "order_gps", true) || !strcmp(actionStr, "order_complete", true))
    {
        if ((fid != FACTION_GOJEK && fid != FACTION_TRANS) || !gFactionPlayer[playerid][fpDuty])
        {
            Faction_SendUiFeedback(playerid, false, "Kelola order hanya untuk driver Gojek/Trans ON DUTY.");
            return 1;
        }
        new bool:isTrans = (fid == FACTION_TRANS);
        for (new i = 0; i < FACTION_ORDER_MAX; i++)
        {
            new bool:act = isTrans ? gTransOrders[i][fcActive] : gGojekOrders[i][fcActive];
            new oid = isTrans ? gTransOrders[i][fcId] : gGojekOrders[i][fcId];
            if (!act || oid != targetParam) continue;

            if (!strcmp(actionStr, "order_complete", true))
            {
                new callerLbl[MAX_PLAYER_NAME + 1];
                if (isTrans)
                {
                    gTransOrders[i][fcActive] = false;
                    format(callerLbl, sizeof(callerLbl), "%s", gTransOrders[i][fcCallerName]);
                }
                else
                {
                    gGojekOrders[i][fcActive] = false;
                    format(callerLbl, sizeof(callerLbl), "%s", gGojekOrders[i][fcCallerName]);
                }
                new logSum[128];
                format(logSum, sizeof(logSum), "Menyelesaikan order #%d (%s)", oid, callerLbl);
                gFactionPlayer[playerid][fpShiftActionCount]++;
                FactionCore_LogDutyActivity(fid, playerid, "service", logSum, 0);
                Faction_SendUiFeedback(playerid, true, "Order berhasil diselesaikan & tercatat di log!");
            }
            else
            {
                new Float:ox = isTrans ? gTransOrders[i][fcPosX] : gGojekOrders[i][fcPosX];
                new Float:oy = isTrans ? gTransOrders[i][fcPosY] : gGojekOrders[i][fcPosY];
                new Float:oz = isTrans ? gTransOrders[i][fcPosZ] : gGojekOrders[i][fcPosZ];
                new callerPid = isTrans ? gTransOrders[i][fcCallerPid] : gGojekOrders[i][fcCallerPid];
                if (isTrans) gTransOrders[i][fcClaimedByPid] = playerid;
                else gGojekOrders[i][fcClaimedByPid] = playerid;
                Minimap_SetJobCheckpoint(playerid, ox, oy, oz, 5.0);
                if (callerPid >= 0 && callerPid < MAX_PLAYERS && IsPlayerConnected(callerPid))
                {
                    new dName[MAX_PLAYER_NAME + 1], nMsg[128];
                    Player_GetRpName(playerid, dName, sizeof(dName));
                    format(nMsg, sizeof(nMsg), "Driver %s (%s) sedang menuju lokasi Anda!", gFactions[fid][fdTag], dName);
                    Hud_Notify(callerPid, "success", "Order Diterima", nMsg, 5000);
                }
                Faction_SendUiFeedback(playerid, true, "Order diambil! Penanda GPS penjemputan aktif di radar.");
            }
            Faction_SendUiState(playerid);
            return 1;
        }
        Faction_SendUiFeedback(playerid, false, "Order tersebut sudah selesai atau tidak ditemukan.");
        Faction_SendUiState(playerid);
        return 1;
    }

    Faction_SendUiFeedback(playerid, false, "Aksi faksi tidak dikenali.");
    return 1;
}

public OnCefFactionVaultAction(playerid, browserid, const actionStr[], amount)
{
    if (browserid != BROWSER_ID_FACTION || !gPlayer[playerid][pLoggedIn] || !gPlayer[playerid][pFactionUiOpen]) return 1;
    if (strcmp(gFactionUiMode[playerid], "faction", true) != 0) return 1;
    if (!FactionCef_RateLimitOk(playerid)) return 1;
    if (!strcmp(actionStr, "deposit", true))
    {
        FactionCore_DepositVault(playerid, amount);
    }
    else if (!strcmp(actionStr, "withdraw", true))
    {
        FactionCore_WithdrawVault(playerid, amount);
    }
    return 1;
}

public OnCefFactionMemberAction(playerid, browserid, const actionStr[], targetPid)
{
    if (browserid != BROWSER_ID_FACTION || !gPlayer[playerid][pLoggedIn] || !gPlayer[playerid][pFactionUiOpen]) return 1;
    if (strcmp(gFactionUiMode[playerid], "faction", true) != 0) return 1;
    if (!FactionCef_RateLimitOk(playerid)) return 1;

    new fid = gPlayer[playerid][pFactionId];
    if (gPlayer[playerid][pFactionRank] < FACTION_LEADER_RANK)
    {
        Faction_SendUiFeedback(playerid, false, "Manajemen anggota hanya untuk Pimpinan Faksi (Rank 5+).");
        return 1;
    }
    if (targetPid < 0 || targetPid >= MAX_PLAYERS || !IsPlayerConnected(targetPid) || !gPlayer[targetPid][pLoggedIn]
        || gPlayer[targetPid][pFactionId] != fid || targetPid == playerid)
    {
        Faction_SendUiFeedback(playerid, false, "Target anggota tidak valid atau sudah offline.");
        return 1;
    }
    if (gPlayer[targetPid][pFactionRank] >= gPlayer[playerid][pFactionRank])
    {
        Faction_SendUiFeedback(playerid, false, "Tidak dapat mengatur anggota dengan pangkat setara/lebih tinggi.");
        return 1;
    }

    new tName[MAX_PLAYER_NAME + 1], msg[128];
    Player_GetRpName(targetPid, tName, sizeof(tName));
    if (!strcmp(actionStr, "promote", true))
    {
        new nr = gPlayer[targetPid][pFactionRank] + 1;
        if (nr >= gPlayer[playerid][pFactionRank])
        {
            Faction_SendUiFeedback(playerid, false, "Tidak dapat mempromosikan hingga menyamai pangkat Anda.");
            return 1;
        }
        FactionCore_SetMemberFaction(targetPid, fid, nr);
        format(msg, sizeof(msg), "%s dipromosikan ke Rank %d.", tName, nr);
        Faction_SendUiFeedback(playerid, true, msg);
        Hud_Notify(targetPid, "success", "Promosi Faksi", "Pangkat faksi Anda baru saja dinaikkan oleh pimpinan!", 4500);
    }
    else if (!strcmp(actionStr, "demote", true))
    {
        new nr = gPlayer[targetPid][pFactionRank] - 1;
        if (nr < FACTION_MIN_RANK)
        {
            Faction_SendUiFeedback(playerid, false, "Anggota sudah di pangkat terendah (Rank 1).");
            return 1;
        }
        FactionCore_SetMemberFaction(targetPid, fid, nr);
        format(msg, sizeof(msg), "Pangkat %s diturunkan ke Rank %d.", tName, nr);
        Faction_SendUiFeedback(playerid, true, msg);
        Hud_Notify(targetPid, "warning", "Faksi", "Pangkat faksi Anda telah disesuaikan oleh pimpinan.", 4200);
    }
    else if (!strcmp(actionStr, "kick", true))
    {
        FactionCore_SetMemberFaction(targetPid, FACTION_NONE, 0);
        format(msg, sizeof(msg), "%s telah dikeluarkan dari faksi.", tName);
        Faction_SendUiFeedback(playerid, true, msg);
        Hud_Notify(targetPid, "warning", "Faksi", "Anda telah dikeluarkan dari faksi oleh pimpinan.", 4800);
    }
    Faction_SendUiState(playerid);
    return 1;
}

public OnCefFactionGps(playerid, browserid, targetCode)
{
    if (browserid != BROWSER_ID_FACTION || !gPlayer[playerid][pLoggedIn] || !gPlayer[playerid][pFactionUiOpen]) return 1;
    if (strcmp(gFactionUiMode[playerid], "faction", true) != 0) return 1;
    if (!FactionCef_RateLimitOk(playerid)) return 1;
    new fid = gPlayer[playerid][pFactionId];
    if (fid < 1 || fid > FACTION_MAX_ID || !gFactions[fid][fdActive]) return 1;

    new Float:x = 0.0, Float:y = 0.0, Float:z = 0.0;
    new label[48];
    switch (targetCode)
    {
        case 1: { x = gFactions[fid][fdDutyX];    y = gFactions[fid][fdDutyY];    z = gFactions[fid][fdDutyZ];    format(label, sizeof(label), "Titik Duty %s", gFactions[fid][fdTag]); }
        case 2: { x = gFactions[fid][fdBrankasX]; y = gFactions[fid][fdBrankasY]; z = gFactions[fid][fdBrankasZ]; format(label, sizeof(label), "Brankas %s", gFactions[fid][fdTag]); }
        case 3: { x = gFactions[fid][fdGarageX];  y = gFactions[fid][fdGarageY];  z = gFactions[fid][fdGarageZ];  format(label, sizeof(label), "Garasi Dinas %s", gFactions[fid][fdTag]); }
        case 4: { x = FACTION_FEDERAL_RELEASE_X;  y = FACTION_FEDERAL_RELEASE_Y;  z = FACTION_FEDERAL_RELEASE_Z;  format(label, sizeof(label), "Penjara Federal"); }
        case 5: { x = FACTION_COMP_STORE_X;       y = FACTION_COMP_STORE_Y;       z = FACTION_COMP_STORE_Z;       format(label, sizeof(label), "Toko Komponen Bengkel"); }
        case 6: { x = CRIME_KANABIS_OLAH_X;       y = CRIME_KANABIS_OLAH_Y;       z = CRIME_KANABIS_OLAH_Z;       format(label, sizeof(label), "Pengolahan Kanabis"); }
        case 7: { x = CRIME_URANIUM_MIX_X;        y = CRIME_URANIUM_MIX_Y;        z = CRIME_URANIUM_MIX_Z;        format(label, sizeof(label), "Mixer Uranium"); }
        case 8: { x = CRIME_BLACKMARKET_X;        y = CRIME_BLACKMARKET_Y;        z = CRIME_BLACKMARKET_Z;        format(label, sizeof(label), "Pengepul Pasar Gelap"); }
        default: return 1;
    }
    Minimap_SetJobCheckpoint(playerid, x, y, z, 4.5);
    new msg[112];
    format(msg, sizeof(msg), "GPS diarahkan ke %s. Ikuti penanda merah di radar.", label);
    Faction_SendUiFeedback(playerid, true, msg);
    Hud_Notify(playerid, "info", "GPS Faksi", msg, 4200);
    return 1;
}
