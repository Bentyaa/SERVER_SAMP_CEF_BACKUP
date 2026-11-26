#if defined _SRC_ADMIN_PANEL_INC
    #endinput
#endif
#define _SRC_ADMIN_PANEL_INC

// Panel Admin CEF /tx (Irisan 2 — BROWSER_ID_ADMIN = 1008)
// - Perintah: /tx (alias /ap, /admin), /spec, /freeze, /unfreeze, /warn
// - Server 100% otoritatif: setiap event admin:* memverifikasi browserid, pLoggedIn,
//   !pKnockedDown, pAdminPanelOpen, level & Admin_HasActionPerm (dari gAdminActionMinLevel),
//   targetCharId (anti slot-reuse), hierarki ketat, alasan >= 10 karakter, dan rate limit.
// - Aksi Lv 5 (givemoney, setmoney, setadmin) wajib users.role = 5 + re-check DB async.
// - Uang HANYA melalui Econ_* API. Aksi item terkunci ("Menunggu inventory terverifikasi").
// - Nol %s di SQL, nol mysql_query sinkron, nol gettime() Pawn.

#define ADMIN_PANEL_REFRESH_COOLDOWN_MS 800

forward OnCefAdminReady(playerid, browserid);
forward OnCefAdminClose(playerid, browserid);
forward OnCefAdminReqDashboard(playerid, browserid);
forward OnCefAdminReqPlayers(playerid, browserid);
forward OnCefAdminReqPlayerInfo(playerid, browserid, targetid, targetCharId);
forward OnCefAdminToggleDuty(playerid, browserid);
forward OnCefAdminPlayerAction(playerid, browserid, const action[], targetid, targetCharId, numParam, const textParam[]);
forward OnAdminDashCountsLoaded(playerid, seq);
forward OnAdminDashLogsLoaded(playerid, seq, kicks24, warns24, bans24, dms24);

static stock AdminPanel_Reply(playerid, bool:fromPanel, bool:ok, const message[])
{
    SendClientMessage(playerid, ok ? COLOR_SUCCESS : COLOR_ERROR, message);
    if (fromPanel || gPlayer[playerid][pAdminPanelOpen])
    {
        AdminPanel_SendFeedback(playerid, ok, message);
    }
}

static stock bool:AdminPanel_ValidateCefGate(playerid, browserid, E_ADMIN_ACTION:action, const context[])
{
    if (playerid < 0 || playerid >= MAX_PLAYERS || !IsPlayerConnected(playerid))
    {
        return false;
    }
    if (browserid != BROWSER_ID_ADMIN || !gPlayer[playerid][pLoggedIn] || !gPlayer[playerid][pAdminPanelOpen])
    {
        Admin_LogAuthDenied(playerid, context);
        return false;
    }
    if (gPlayer[playerid][pKnockedDown])
    {
        AdminPanel_ForceClose(playerid, "Panel ditutup otomatis karena Anda pingsan.");
        return false;
    }
    if (!Admin_HasActionPerm(playerid, ACT_OPEN_PANEL))
    {
        Admin_LogAuthDenied(playerid, context);
        AdminPanel_ForceClose(playerid, "Akses admin Anda tidak lagi berlaku.");
        return false;
    }
    if (!Admin_HasActionPerm(playerid, action))
    {
        Admin_LogAuthDenied(playerid, context);
        AdminPanel_SendFeedback(playerid, false, "Anda tidak memiliki izin untuk menjalankan aksi tersebut.");
        return false;
    }
    return true;
}

static stock bool:AdminPanel_CheckRefreshCooldown(playerid)
{
    new now = GetTickCount();
    if (gAdminState[playerid][asLastRefreshTick] != 0
        && (now - gAdminState[playerid][asLastRefreshTick]) >= 0
        && (now - gAdminState[playerid][asLastRefreshTick]) < ADMIN_PANEL_REFRESH_COOLDOWN_MS)
    {
        return false;
    }
    gAdminState[playerid][asLastRefreshTick] = now;
    return true;
}

// =========================================================================
// 1. Siklus Hidup Panel (/tx) & Auto-Close
// =========================================================================
stock AdminPanel_Open(playerid)
{
    if (!gPlayer[playerid][pCefReady] || !gPlayer[playerid][pLoggedIn])
    {
        SendClientMessage(playerid, COLOR_ERROR, "Anda harus masuk ke karakter dan CEF harus siap terlebih dahulu.");
        return 0;
    }
    if (!Admin_HasActionPerm(playerid, ACT_OPEN_PANEL))
    {
        Admin_LogAuthDenied(playerid, "cmd:tx");
        SendClientMessage(playerid, COLOR_ERROR, "Anda tidak memiliki akses ke panel admin /tx (min. Helper / Level 1).");
        return 0;
    }
    if (gPlayer[playerid][pKnockedDown])
    {
        SendClientMessage(playerid, COLOR_ERROR, "Tidak dapat membuka panel /tx saat sedang pingsan.");
        return 0;
    }

    if (gPlayer[playerid][pAdminPanelOpen])
    {
        CefBridge_CloseAdmin(playerid);
        return 1;
    }

    // Tutup modal CEF lain yang bersaing kursor sebelum membuka panel admin
    if (gPlayer[playerid][pBankOpen]) Bank_Close(playerid);
    if (gPlayer[playerid][pInvOpen]) CefBridge_CloseInventory(playerid);
    if (gPlayer[playerid][pCreditsOpen]) CefBridge_CloseCredits(playerid);

    return CefBridge_OpenAdmin(playerid);
}

public AdminPanel_ForceClose(playerid, const reason[])
{
    if (playerid < 0 || playerid >= MAX_PLAYERS)
    {
        return 0;
    }
    if (!gPlayer[playerid][pAdminPanelOpen])
    {
        return 0;
    }
    if (IsPlayerConnected(playerid))
    {
        CEF_EmitEvent(playerid, BROWSER_ID_ADMIN, "admin:force_close", CEF_STR(reason));
        CefBridge_CloseAdmin(playerid);
    }
    else
    {
        gPlayer[playerid][pAdminPanelOpen] = false;
    }
    return 1;
}

public AdminPanel_SendFeedback(playerid, bool:ok, const message[])
{
    if (playerid < 0 || playerid >= MAX_PLAYERS || !IsPlayerConnected(playerid) || !gPlayer[playerid][pAdminPanelOpen])
    {
        return 0;
    }
    CEF_EmitEvent(playerid, BROWSER_ID_ADMIN, "admin:feedback", CEF_BOOL(ok), CEF_STR(message));
    return 1;
}

// =========================================================================
// 2. Pengirim Payload Server -> CEF (Init, Players, PlayerInfo, Dashboard)
// =========================================================================
public AdminPanel_SendInit(playerid)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS || !IsPlayerConnected(playerid) || !gPlayer[playerid][pAdminPanelOpen])
    {
        return 0;
    }

    new lvl = Admin_GetLevel(playerid);
    new rpName[MAX_PLAYER_NAME + 1], rankName[33], rankHex[8];
    new escName[64], escAcc[64], escRank[64], escSpecName[64];
    Player_GetRpName(playerid, rpName, sizeof(rpName));
    Admin_GetRankName(lvl, rankName, sizeof(rankName));
    Admin_GetRankColorHex(lvl, rankHex, sizeof(rankHex));
    Admin_JsonEscape(rpName, escName, sizeof(escName));
    Admin_JsonEscape(gPlayer[playerid][pAccountName], escAcc, sizeof(escAcc));
    Admin_JsonEscape(rankName, escRank, sizeof(escRank));

    new specTarget = gAdminState[playerid][pAdminSpectating] ? gAdminState[playerid][pAdminSpecTarget] : -1;
    escSpecName[0] = '\0';
    if (specTarget >= 0 && specTarget < MAX_PLAYERS && IsPlayerConnected(specTarget))
    {
        new specRp[MAX_PLAYER_NAME + 1];
        Player_GetRpName(specTarget, specRp, sizeof(specRp));
        Admin_JsonEscape(specRp, escSpecName, sizeof(escSpecName));
    }

    // capabilities murni untuk tampilan UI; server tetap menegakkan Admin_HasActionPerm di setiap event.
    static json[1536], capsPart[1024];
    format(json, sizeof(json),
        "{\"self\":{\"id\":%d,\"charId\":%d,\"userId\":%d,\"name\":\"%s\",\"account\":\"%s\"," \
        "\"adminLevel\":%d,\"rankName\":\"%s\",\"rankColor\":\"%s\",\"duty\":%s," \
        "\"spectating\":%s,\"specTargetId\":%d,\"specTargetName\":\"%s\"},\"capabilities\":{",
        playerid, gPlayer[playerid][pCharId], gPlayer[playerid][pUserId], escName, escAcc,
        lvl, escRank, rankHex,
        Admin_IsDuty(playerid) ? "true" : "false",
        gAdminState[playerid][pAdminSpectating] ? "true" : "false",
        specTarget, escSpecName
    );

    format(capsPart, sizeof(capsPart),
        "\"openPanel\":%s,\"aduty\":%s,\"viewDashboard\":%s,\"viewPlayers\":%s," \
        "\"goto\":%s,\"bring\":%s,\"spectate\":%s,\"healPlayer\":%s,\"dm\":%s," \
        "\"freeze\":%s,\"warn\":%s,\"kick\":%s,\"mute\":%s,\"jail\":%s," \
        "\"ban24h\":%s,\"ban14d\":%s,\"banPerm\":%s,\"viewHistory\":%s," \
        "\"notesViewAdd\":%s,\"viewBans\":%s,\"viewLogs\":%s,\"announce\":%s," \
        "\"moneyAdjust\":%s,\"viewIdentifiers\":%s,\"setAdmin\":%s,\"itemPanel\":false," \
        "\"maxBanMinutes\":%d,\"canPermBan\":%s,\"maxSetMoney\":%d,\"maxGiveMoney\":%d," \
        "\"reasonMinLen\":%d,\"itemActionsReady\":false,\"irisan\":2}}",
        Admin_HasActionPerm(playerid, ACT_OPEN_PANEL) ? "true" : "false",
        Admin_HasActionPerm(playerid, ACT_ADUTY) ? "true" : "false",
        Admin_HasActionPerm(playerid, ACT_VIEW_DASHBOARD) ? "true" : "false",
        Admin_HasActionPerm(playerid, ACT_VIEW_PLAYERS) ? "true" : "false",
        Admin_HasActionPerm(playerid, ACT_GOTO) ? "true" : "false",
        Admin_HasActionPerm(playerid, ACT_BRING) ? "true" : "false",
        Admin_HasActionPerm(playerid, ACT_SPECTATE) ? "true" : "false",
        Admin_HasActionPerm(playerid, ACT_HEAL_PLAYER) ? "true" : "false",
        Admin_HasActionPerm(playerid, ACT_DM_PLAYER) ? "true" : "false",
        Admin_HasActionPerm(playerid, ACT_FREEZE) ? "true" : "false",
        Admin_HasActionPerm(playerid, ACT_WARN) ? "true" : "false",
        Admin_HasActionPerm(playerid, ACT_KICK) ? "true" : "false",
        Admin_HasActionPerm(playerid, ACT_MUTE) ? "true" : "false",
        Admin_HasActionPerm(playerid, ACT_JAIL) ? "true" : "false",
        Admin_HasActionPerm(playerid, ACT_BAN_24H) ? "true" : "false",
        Admin_HasActionPerm(playerid, ACT_BAN_14D) ? "true" : "false",
        Admin_HasActionPerm(playerid, ACT_BAN_PERM) ? "true" : "false",
        Admin_HasActionPerm(playerid, ACT_VIEW_HISTORY) ? "true" : "false",
        Admin_HasActionPerm(playerid, ACT_NOTES_VIEW_ADD) ? "true" : "false",
        Admin_HasActionPerm(playerid, ACT_VIEW_BANS) ? "true" : "false",
        Admin_HasActionPerm(playerid, ACT_VIEW_LOGS) ? "true" : "false",
        Admin_HasActionPerm(playerid, ACT_ANNOUNCE) ? "true" : "false",
        Admin_HasActionPerm(playerid, ACT_MONEY_ADJUST) ? "true" : "false",
        Admin_HasActionPerm(playerid, ACT_VIEW_IDENTIFIERS) ? "true" : "false",
        Admin_HasActionPerm(playerid, ACT_SET_ADMIN) ? "true" : "false",
        Admin_GetMaxBanMinutes(lvl),
        Admin_CanPermBan(lvl) ? "true" : "false",
        ADMIN_MAX_SETMONEY_CAP,
        ADMIN_MAX_GIVEMONEY_DELTA,
        ADMIN_REASON_MIN_LEN
    );
    strcat(json, capsPart, sizeof(json));

    CEF_EmitEvent(playerid, BROWSER_ID_ADMIN, "admin:init", CEF_STR(json));
    return 1;
}

stock AdminPanel_SendPlayers(playerid)
{
    if (!IsPlayerConnected(playerid) || !gPlayer[playerid][pAdminPanelOpen])
    {
        return 0;
    }
    if (!Admin_HasActionPerm(playerid, ACT_VIEW_PLAYERS))
    {
        return 0;
    }

    new Float:ax, Float:ay, Float:az, Float:aa, aInt, aVw;
    if (Admin_IsSpectating(playerid))
    {
        Admin_GetSaveSnapshotPos(playerid, ax, ay, az, aa, aInt, aVw);
    }
    else
    {
        GetPlayerPos(playerid, ax, ay, az);
        aInt = GetPlayerInterior(playerid);
        aVw = GetPlayerVirtualWorld(playerid);
    }

    new now = GetTickCount();
    static json[8192];
    new item[384];
    format(json, sizeof(json), "{\"players\":[");
    new added = 0;

    for (new idx = 0; idx < gConnectedCount; idx++)
    {
        new p = gConnectedPlayers[idx];
        if (!IsPlayerConnected(p) || !gPlayer[p][pLoggedIn])
        {
            continue;
        }

        new pLvl = Admin_GetLevel(p);
        new rpName[MAX_PLAYER_NAME + 1], rankName[33];
        new escName[64], escAcc[64], escRank[64];
        Player_GetRpName(p, rpName, sizeof(rpName));
        Admin_GetRankName(pLvl, rankName, sizeof(rankName));
        Admin_JsonEscape(rpName, escName, sizeof(escName));
        Admin_JsonEscape(gPlayer[p][pAccountName], escAcc, sizeof(escAcc));
        Admin_JsonEscape(rankName, escRank, sizeof(escRank));

        new dist = -1;
        if (p == playerid)
        {
            dist = 0;
        }
        else if (GetPlayerInterior(p) == aInt && GetPlayerVirtualWorld(p) == aVw)
        {
            dist = floatround(GetPlayerDistanceFromPoint(p, ax, ay, az));
        }

        new sessionSec = 0;
        if (gAdminState[p][asSessionStartTick] != 0)
        {
            new diff = now - gAdminState[p][asSessionStartTick];
            if (diff > 0) sessionSec = diff / 1000;
        }

        // Payload daftar pemain TIDAK BOLEH memuat IP maupun serial GPCI
        format(item, sizeof(item),
            "%s{\"id\":%d,\"charId\":%d,\"userId\":%d,\"name\":\"%s\",\"account\":\"%s\"," \
            "\"ping\":%d,\"distance\":%d,\"playtimeSec\":%d,\"sessionSec\":%d," \
            "\"adminLevel\":%d,\"rankName\":\"%s\",\"duty\":%s," \
            "\"jailed\":false,\"muted\":false,\"frozen\":%s,\"ko\":%s,\"spectating\":%s}",
            added > 0 ? "," : "",
            p, gPlayer[p][pCharId], gPlayer[p][pUserId], escName, escAcc,
            GetPlayerPing(p), dist, gPlayer[p][pPlaytimeSec], sessionSec,
            pLvl, escRank,
            Admin_IsDuty(p) ? "true" : "false",
            gAdminState[p][asFrozen] ? "true" : "false",
            gPlayer[p][pKnockedDown] ? "true" : "false",
            gAdminState[p][pAdminSpectating] ? "true" : "false"
        );

        if (strlen(json) + strlen(item) + 16 >= sizeof(json))
        {
            break;
        }
        strcat(json, item, sizeof(json));
        added++;
    }

    strcat(json, "]}", sizeof(json));
    CEF_EmitEvent(playerid, BROWSER_ID_ADMIN, "admin:players", CEF_STR(json));
    return 1;
}

stock AdminPanel_SendPlayerInfo(playerid, targetid, expectedCharId)
{
    if (!IsPlayerConnected(playerid) || !gPlayer[playerid][pAdminPanelOpen])
    {
        return 0;
    }
    if (targetid < 0 || targetid >= MAX_PLAYERS || !IsPlayerConnected(targetid) || !gPlayer[targetid][pLoggedIn])
    {
        AdminPanel_SendFeedback(playerid, false, "Pemain target tidak lagi online.");
        return 0;
    }
    if (expectedCharId > 0 && gPlayer[targetid][pCharId] != expectedCharId)
    {
        AdminPanel_SendFeedback(playerid, false, "Slot pemain telah berganti karakter; muat ulang daftar pemain.");
        return 0;
    }

    new Float:hp = 0.0, Float:ap = 0.0, Float:x = 0.0, Float:y = 0.0, Float:z = 0.0;
    GetPlayerHealth(targetid, hp);
    GetPlayerArmour(targetid, ap);
    GetPlayerPos(targetid, x, y, z);

    new sessionSec = 0;
    if (gAdminState[targetid][asSessionStartTick] != 0)
    {
        new diff = GetTickCount() - gAdminState[targetid][asSessionStartTick];
        if (diff > 0) sessionSec = diff / 1000;
    }

    new rpName[MAX_PLAYER_NAME + 1], rankName[33];
    new escName[64], escAcc[64], escRank[64];
    Player_GetRpName(targetid, rpName, sizeof(rpName));
    Admin_GetRankName(Admin_GetLevel(targetid), rankName, sizeof(rankName));
    Admin_JsonEscape(rpName, escName, sizeof(escName));
    Admin_JsonEscape(gPlayer[targetid][pAccountName], escAcc, sizeof(escAcc));
    Admin_JsonEscape(rankName, escRank, sizeof(escRank));

    static json[1024];
    format(json, sizeof(json),
        "{\"id\":%d,\"charId\":%d,\"userId\":%d,\"name\":\"%s\",\"account\":\"%s\"," \
        "\"adminLevel\":%d,\"rankName\":\"%s\",\"duty\":%s,\"frozen\":%s,\"ko\":%s," \
        "\"level\":%d,\"ping\":%d,\"playtimeSec\":%d,\"sessionSec\":%d," \
        "\"health\":%d,\"armour\":%d,\"hunger\":%d,\"thirst\":%d,\"stress\":%d," \
        "\"cash\":%d,\"bank\":%d,\"interior\":%d,\"vw\":%d,\"inVehicle\":%s," \
        "\"posX\":%.2f,\"posY\":%.2f,\"posZ\":%.2f," \
        "\"notesReady\":false,\"notesStatus\":\"Player Notes persisten aktif pada Irisan 3 (migrasi 003c2).\"}",
        targetid, gPlayer[targetid][pCharId], gPlayer[targetid][pUserId], escName, escAcc,
        Admin_GetLevel(targetid), escRank,
        Admin_IsDuty(targetid) ? "true" : "false",
        gAdminState[targetid][asFrozen] ? "true" : "false",
        gPlayer[targetid][pKnockedDown] ? "true" : "false",
        gPlayer[targetid][pLevel], GetPlayerPing(targetid), gPlayer[targetid][pPlaytimeSec], sessionSec,
        floatround(hp), floatround(ap),
        gPlayer[targetid][pHunger], gPlayer[targetid][pThirst], gPlayer[targetid][pStress],
        gPlayer[targetid][pCash], gPlayer[targetid][pBank],
        GetPlayerInterior(targetid), GetPlayerVirtualWorld(targetid),
        IsPlayerInAnyVehicle(targetid) ? "true" : "false",
        x, y, z
    );

    CEF_EmitEvent(playerid, BROWSER_ID_ADMIN, "admin:player_info", CEF_STR(json));
    return 1;
}

static stock AdminPanel_EmitDashboardJson(playerid, kicks24, warns24, bans24, dms24, const logsArrayJson[])
{
    if (!IsPlayerConnected(playerid) || !gPlayer[playerid][pAdminPanelOpen])
    {
        return 0;
    }

    new online = 0, dutyAdmins = 0;
    for (new idx = 0; idx < gConnectedCount; idx++)
    {
        new p = gConnectedPlayers[idx];
        if (IsPlayerConnected(p) && gPlayer[p][pLoggedIn])
        {
            online++;
            if (Admin_GetLevel(p) >= 1 && Admin_IsDuty(p))
            {
                dutyAdmins++;
            }
        }
    }

    new uptimeSec = 0;
    if (gAdminServerStartTick != 0)
    {
        new diff = GetTickCount() - gAdminServerStartTick;
        if (diff > 0) uptimeSec = diff / 1000;
    }

    static json[3584];
    format(json, sizeof(json),
        "{\"online\":%d,\"maxPlayers\":%d,\"dutyAdmins\":%d,\"uptimeSec\":%d,\"tickRate\":%d," \
        "\"dbOk\":%s,\"econDbOk\":%s," \
        "\"txStats\":{\"ready\":false,\"activeAtms\":%d,\"note\":\"Fallback aman — statistik inventory menunggu verifikasi port-inventory\"}," \
        "\"mod24h\":{\"kicks\":%d,\"warns\":%d,\"bans\":%d,\"dms\":%d}," \
        "\"recentLogs\":%s}",
        online, GetMaxPlayers(), dutyAdmins, uptimeSec, GetServerTickRate(),
        Db_IsConnected() ? "true" : "false",
        Econ_DbIsConnected() ? "true" : "false",
        gAtmCount,
        kicks24, warns24, bans24, dms24,
        logsArrayJson
    );

    CEF_EmitEvent(playerid, BROWSER_ID_ADMIN, "admin:dashboard", CEF_STR(json));
    return 1;
}

stock AdminPanel_QueryDashboard(playerid)
{
    if (!IsPlayerConnected(playerid) || !gPlayer[playerid][pAdminPanelOpen])
    {
        return 0;
    }
    if (!Admin_HasActionPerm(playerid, ACT_VIEW_DASHBOARD))
    {
        return 0;
    }
    if (!Db_IsConnected())
    {
        AdminPanel_EmitDashboardJson(playerid, 0, 0, 0, 0, "[]");
        return 1;
    }

    // Menggunakan jam database NOW() (nol gettime() Pawn, nol %s)
    mysql_tquery(
        gDbHandle,
        "SELECT COALESCE(SUM(action = 'kick'), 0) AS c_kick, " \
        "COALESCE(SUM(action = 'warn'), 0) AS c_warn, " \
        "COALESCE(SUM(action = 'ban'), 0) AS c_ban, " \
        "COALESCE(SUM(action = 'admin_dm'), 0) AS c_dm " \
        "FROM audit_logs WHERE created_at >= DATE_SUB(NOW(), INTERVAL 24 HOUR)",
        "OnAdminDashCountsLoaded",
        "ii",
        playerid,
        gAdminState[playerid][asSessionSeq]
    );
    return 1;
}

public OnAdminDashCountsLoaded(playerid, seq)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS || !IsPlayerConnected(playerid)
        || gAdminState[playerid][asSessionSeq] != seq || !gPlayer[playerid][pAdminPanelOpen])
    {
        return 1;
    }

    new kicks24 = 0, warns24 = 0, bans24 = 0, dms24 = 0;
    if (cache_num_rows() > 0)
    {
        cache_get_value_name_int(0, "c_kick", kicks24);
        cache_get_value_name_int(0, "c_warn", warns24);
        cache_get_value_name_int(0, "c_ban", bans24);
        cache_get_value_name_int(0, "c_dm", dms24);
    }

    if (!Db_IsConnected())
    {
        AdminPanel_EmitDashboardJson(playerid, kicks24, warns24, bans24, dms24, "[]");
        return 1;
    }

    if (Admin_HasActionPerm(playerid, ACT_VIEW_SEC_LOGS))
    {
        mysql_tquery(
            gDbHandle,
            "SELECT id, category, action, summary, DATE_FORMAT(created_at, '%d/%m %H:%i') AS ts " \
            "FROM audit_logs WHERE category IN ('admin', 'economy', 'admin_sec') ORDER BY id DESC LIMIT 10",
            "OnAdminDashLogsLoaded",
            "iiiiii",
            playerid, seq, kicks24, warns24, bans24, dms24
        );
    }
    else
    {
        mysql_tquery(
            gDbHandle,
            "SELECT id, category, action, summary, DATE_FORMAT(created_at, '%d/%m %H:%i') AS ts " \
            "FROM audit_logs WHERE category IN ('admin', 'economy') ORDER BY id DESC LIMIT 10",
            "OnAdminDashLogsLoaded",
            "iiiiii",
            playerid, seq, kicks24, warns24, bans24, dms24
        );
    }
    return 1;
}

public OnAdminDashLogsLoaded(playerid, seq, kicks24, warns24, bans24, dms24)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS || !IsPlayerConnected(playerid)
        || gAdminState[playerid][asSessionSeq] != seq || !gPlayer[playerid][pAdminPanelOpen])
    {
        return 1;
    }

    new rows = cache_num_rows();
    static logsJson[2816];
    new entry[320];
    format(logsJson, sizeof(logsJson), "[");

    for (new r = 0; r < rows && r < 10; r++)
    {
        new logId = 0;
        new cat[25], act[33], rawSum[192], ts[20];
        new escCat[40], escAct[48], escSum[224], escTs[24];

        cache_get_value_name_int(r, "id", logId);
        cache_get_value_name(r, "category", cat, sizeof(cat));
        cache_get_value_name(r, "action", act, sizeof(act));
        cache_get_value_name(r, "summary", rawSum, sizeof(rawSum));
        cache_get_value_name(r, "ts", ts, sizeof(ts));

        Admin_JsonEscape(cat, escCat, sizeof(escCat));
        Admin_JsonEscape(act, escAct, sizeof(escAct));
        Admin_JsonEscape(rawSum, escSum, sizeof(escSum));
        Admin_JsonEscape(ts, escTs, sizeof(escTs));

        format(entry, sizeof(entry),
            "%s{\"id\":%d,\"category\":\"%s\",\"action\":\"%s\",\"summary\":\"%s\",\"ts\":\"%s\"}",
            r > 0 ? "," : "",
            logId, escCat, escAct, escSum, escTs
        );

        if (strlen(logsJson) + strlen(entry) + 4 >= sizeof(logsJson))
        {
            break;
        }
        strcat(logsJson, entry, sizeof(logsJson));
    }
    strcat(logsJson, "]", sizeof(logsJson));

    AdminPanel_EmitDashboardJson(playerid, kicks24, warns24, bans24, dms24, logsJson);
    return 1;
}

// =========================================================================
// 3. Aksi Otoritatif Bersama (Dipakai Perintah Chat & Panel /tx)
// =========================================================================
stock bool:Admin_DoFreeze(adminid, targetid, bool:freeze, const rawReason[], bool:fromPanel = false)
{
    if (!Admin_HasActionPerm(adminid, ACT_FREEZE))
    {
        Admin_LogAuthDenied(adminid, freeze ? "freeze" : "unfreeze", targetid);
        AdminPanel_Reply(adminid, fromPanel, false, "Anda tidak memiliki izin freeze/unfreeze (min. Helper / Level 1).");
        return false;
    }
    if (targetid == INVALID_PLAYER_ID || !IsPlayerConnected(targetid) || !gPlayer[targetid][pLoggedIn])
    {
        AdminPanel_Reply(adminid, fromPanel, false, "Target tidak ditemukan atau belum masuk kota.");
        return false;
    }
    if (!Admin_CanActOn(adminid, targetid, false))
    {
        Admin_LogHierarchyDenied(adminid, targetid, freeze ? "freeze" : "unfreeze");
        AdminPanel_Reply(adminid, fromPanel, false, "Tidak dapat membekukan diri sendiri atau admin dengan level setara/lebih tinggi.");
        return false;
    }
    if (!Admin_CheckRateLimit(adminid, ADMIN_RL_ACTION, freeze ? "freeze" : "unfreeze"))
    {
        if (fromPanel) AdminPanel_SendFeedback(adminid, false, "Terlalu cepat! Tunggu sesaat sebelum mengulangi aksi.");
        return false;
    }

    new cleanReason[ADMIN_REASON_MAX_LEN + 1];
    cleanReason[0] = '\0';
    if (rawReason[0] != '\0')
    {
        Admin_SanitizeText(rawReason, cleanReason, sizeof(cleanReason), 0, ADMIN_REASON_MAX_LEN);
    }

    gAdminState[targetid][asFrozen] = freeze;
    if (freeze)
    {
        TogglePlayerControllable(targetid, false);
    }
    else if (!gPlayer[targetid][pKnockedDown])
    {
        TogglePlayerControllable(targetid, true);
    }

    new adminName[MAX_PLAYER_NAME + 1], targetName[MAX_PLAYER_NAME + 1];
    new summary[192], msg[160];
    Player_GetRpName(adminid, adminName, sizeof(adminName));
    Player_GetRpName(targetid, targetName, sizeof(targetName));

    if (freeze)
    {
        format(summary, sizeof(summary), "Freeze %s (%s) oleh %s%s%s",
            targetName, gPlayer[targetid][pAccountName], adminName,
            cleanReason[0] != '\0' ? " — " : "", cleanReason);
        Db_AuditLog("admin", "freeze", gPlayer[adminid][pUserId], gPlayer[adminid][pCharId],
            gPlayer[targetid][pUserId], gPlayer[targetid][pCharId], summary);

        format(msg, sizeof(msg), "[ADMIN] %s (%d) telah dibekukan (Frozen).", targetName, targetid);
        AdminPanel_Reply(adminid, fromPanel, true, msg);
        SendClientMessage(targetid, COLOR_WARNING, "[ADMIN] Pergerakan Anda dibekukan sementara oleh admin.");
        Hud_SendToast(targetid, "warning", "Dibekukan Admin", "Pergerakan Anda dibekukan sementara oleh staf.", 4500);
    }
    else
    {
        format(summary, sizeof(summary), "Unfreeze %s (%s) oleh %s",
            targetName, gPlayer[targetid][pAccountName], adminName);
        Db_AuditLog("admin", "unfreeze", gPlayer[adminid][pUserId], gPlayer[adminid][pCharId],
            gPlayer[targetid][pUserId], gPlayer[targetid][pCharId], summary);

        format(msg, sizeof(msg), "[ADMIN] Pembekuan %s (%d) telah dilepaskan.", targetName, targetid);
        AdminPanel_Reply(adminid, fromPanel, true, msg);
        SendClientMessage(targetid, COLOR_SUCCESS, "[ADMIN] Pembekuan Anda telah dilepaskan oleh admin.");
    }
    return true;
}

stock bool:Admin_DoWarn(adminid, targetid, const rawReason[], bool:fromPanel = false)
{
    if (!Admin_HasActionPerm(adminid, ACT_WARN))
    {
        Admin_LogAuthDenied(adminid, "warn", targetid);
        AdminPanel_Reply(adminid, fromPanel, false, "Anda tidak memiliki izin warn (min. Helper / Level 1).");
        return false;
    }
    if (targetid == INVALID_PLAYER_ID || !IsPlayerConnected(targetid) || !gPlayer[targetid][pLoggedIn])
    {
        AdminPanel_Reply(adminid, fromPanel, false, "Target tidak ditemukan atau belum masuk kota.");
        return false;
    }
    if (!Admin_CanActOn(adminid, targetid, false))
    {
        Admin_LogHierarchyDenied(adminid, targetid, "warn");
        AdminPanel_Reply(adminid, fromPanel, false, "Tidak dapat memberi peringatan ke diri sendiri atau admin setara/lebih tinggi.");
        return false;
    }

    new cleanReason[ADMIN_REASON_MAX_LEN + 1];
    if (!Admin_ValidateReason(rawReason, cleanReason, sizeof(cleanReason)))
    {
        AdminPanel_Reply(adminid, fromPanel, false, "Alasan warn wajib diisi minimal 10 karakter (maksimal 120 karakter).");
        return false;
    }
    if (!Admin_CheckRateLimit(adminid, ADMIN_RL_ACTION, "warn"))
    {
        if (fromPanel) AdminPanel_SendFeedback(adminid, false, "Terlalu cepat! Tunggu sesaat sebelum memberi warn lagi.");
        return false;
    }

    new adminName[MAX_PLAYER_NAME + 1], targetName[MAX_PLAYER_NAME + 1];
    Player_GetRpName(adminid, adminName, sizeof(adminName));
    Player_GetRpName(targetid, targetName, sizeof(targetName));

    new summary[224], notice[192], toTarget[192];
    format(summary, sizeof(summary), "Warn %s (%s) oleh %s — Alasan: %s",
        targetName, gPlayer[targetid][pAccountName], adminName, cleanReason);
    Db_AuditLog("admin", "warn", gPlayer[adminid][pUserId], gPlayer[adminid][pCharId],
        gPlayer[targetid][pUserId], gPlayer[targetid][pCharId], summary);

    format(toTarget, sizeof(toTarget), "[PERINGATAN ADMIN] Anda menerima peringatan dari %s. Alasan: %s", adminName, cleanReason);
    SendClientMessage(targetid, COLOR_ERROR, toTarget);
    Hud_SendToast(targetid, "danger", "Peringatan Resmi Admin", cleanReason, 7000);

    format(notice, sizeof(notice), "[ADMIN] %s memberi peringatan kepada %s. Alasan: %s", adminName, targetName, cleanReason);
    SendClientMessageToAll(COLOR_ADMIN, notice);

    if (fromPanel)
    {
        new fb[144];
        format(fb, sizeof(fb), "Peringatan berhasil dikirim ke %s (%d) dan dicatat di audit_logs.", targetName, targetid);
        AdminPanel_SendFeedback(adminid, true, fb);
    }
    return true;
}

static stock bool:Admin_DoPanelGoto(adminid, targetid)
{
    if (!Admin_HasActionPerm(adminid, ACT_GOTO))
    {
        Admin_LogAuthDenied(adminid, "cef:goto", targetid);
        AdminPanel_SendFeedback(adminid, false, "Anda tidak memiliki izin Go To.");
        return false;
    }
    if (Admin_IsSpectating(adminid))
    {
        AdminPanel_SendFeedback(adminid, false, "Hentikan mode spectate terlebih dahulu sebelum Go To.");
        return false;
    }
    if (targetid == adminid)
    {
        AdminPanel_SendFeedback(adminid, false, "Anda sudah berada di posisi Anda sendiri.");
        return false;
    }
    if (!Admin_CheckRateLimit(adminid, ADMIN_RL_ACTION, "goto"))
    {
        AdminPanel_SendFeedback(adminid, false, "Terlalu cepat! Tunggu sesaat.");
        return false;
    }

    new Float:x, Float:y, Float:z;
    GetPlayerPos(targetid, x, y, z);
    SetPlayerInterior(adminid, GetPlayerInterior(targetid));
    SetPlayerVirtualWorld(adminid, GetPlayerVirtualWorld(targetid));
    SetPlayerPos(adminid, x + 1.5, y, z + 0.5);

    new targetName[MAX_PLAYER_NAME + 1], summary[144], msg[128];
    Player_GetRpName(targetid, targetName, sizeof(targetName));
    format(summary, sizeof(summary), "Teleport Go To (/tx) ke %s (%s)", targetName, gPlayer[targetid][pAccountName]);
    Db_AuditLog("admin", "goto", gPlayer[adminid][pUserId], gPlayer[adminid][pCharId],
        gPlayer[targetid][pUserId], gPlayer[targetid][pCharId], summary);

    format(msg, sizeof(msg), "Berpindah ke lokasi %s (%d).", targetName, targetid);
    AdminPanel_Reply(adminid, true, true, msg);
    return true;
}

static stock bool:Admin_DoPanelBring(adminid, targetid)
{
    if (!Admin_HasActionPerm(adminid, ACT_BRING))
    {
        Admin_LogAuthDenied(adminid, "cef:bring", targetid);
        AdminPanel_SendFeedback(adminid, false, "Anda tidak memiliki izin Bring.");
        return false;
    }
    if (Admin_IsSpectating(adminid))
    {
        AdminPanel_SendFeedback(adminid, false, "Hentikan mode spectate terlebih dahulu sebelum Bring.");
        return false;
    }
    if (!Admin_CanActOn(adminid, targetid, false))
    {
        Admin_LogHierarchyDenied(adminid, targetid, "bring");
        AdminPanel_SendFeedback(adminid, false, "Tidak dapat menarik diri sendiri atau admin setara/lebih tinggi.");
        return false;
    }
    if (!Admin_CheckRateLimit(adminid, ADMIN_RL_ACTION, "bring"))
    {
        AdminPanel_SendFeedback(adminid, false, "Terlalu cepat! Tunggu sesaat.");
        return false;
    }

    new Float:x, Float:y, Float:z;
    GetPlayerPos(adminid, x, y, z);
    SetPlayerInterior(targetid, GetPlayerInterior(adminid));
    SetPlayerVirtualWorld(targetid, GetPlayerVirtualWorld(adminid));
    SetPlayerPos(targetid, x + 1.5, y, z + 0.5);

    new targetName[MAX_PLAYER_NAME + 1], summary[144], msg[128];
    Player_GetRpName(targetid, targetName, sizeof(targetName));
    format(summary, sizeof(summary), "Menarik %s (%s) via /tx Bring", targetName, gPlayer[targetid][pAccountName]);
    Db_AuditLog("admin", "gethere", gPlayer[adminid][pUserId], gPlayer[adminid][pCharId],
        gPlayer[targetid][pUserId], gPlayer[targetid][pCharId], summary);

    format(msg, sizeof(msg), "Memindahkan %s (%d) ke posisi Anda.", targetName, targetid);
    AdminPanel_Reply(adminid, true, true, msg);
    SendClientMessage(targetid, COLOR_INFO, "[ADMIN] Anda dipindahkan oleh admin.");
    return true;
}

static stock bool:Admin_DoPanelHeal(adminid, targetid)
{
    if (!Admin_HasActionPerm(adminid, ACT_HEAL_PLAYER))
    {
        Admin_LogAuthDenied(adminid, "cef:heal", targetid);
        AdminPanel_SendFeedback(adminid, false, "Anda tidak memiliki izin Heal.");
        return false;
    }
    if (!Admin_CheckRateLimit(adminid, ADMIN_RL_ACTION, "heal"))
    {
        AdminPanel_SendFeedback(adminid, false, "Terlalu cepat! Tunggu sesaat.");
        return false;
    }

    Needs_SetKnockdown(targetid, false);
    if (gAdminState[targetid][asFrozen])
    {
        TogglePlayerControllable(targetid, false);
    }
    SetPlayerHealth(targetid, 100.0);
    gPlayer[targetid][pHealth] = 100.0;
    gPlayer[targetid][pHunger] = 100;
    gPlayer[targetid][pThirst] = 100;
    gPlayer[targetid][pStress] = 0;
    Hud_SyncPlayer(targetid, true);

    new targetName[MAX_PLAYER_NAME + 1], summary[144], msg[128];
    Player_GetRpName(targetid, targetName, sizeof(targetName));
    format(summary, sizeof(summary), "Heal/Revive (/tx) %s (%s)", targetName, gPlayer[targetid][pAccountName]);
    Db_AuditLog("admin", "revive", gPlayer[adminid][pUserId], gPlayer[adminid][pCharId],
        gPlayer[targetid][pUserId], gPlayer[targetid][pCharId], summary);

    format(msg, sizeof(msg), "Kondisi kesehatan %s (%d) dipulihkan sepenuhnya.", targetName, targetid);
    AdminPanel_Reply(adminid, true, true, msg);
    if (targetid != adminid)
    {
        SendClientMessage(targetid, COLOR_SUCCESS, "[ADMIN] Kondisi kesehatan Anda telah dipulihkan oleh admin.");
    }
    return true;
}

static stock bool:Admin_DoPanelDm(adminid, targetid, const rawMsg[])
{
    if (!Admin_HasActionPerm(adminid, ACT_DM_PLAYER))
    {
        Admin_LogAuthDenied(adminid, "cef:dm", targetid);
        AdminPanel_SendFeedback(adminid, false, "Anda tidak memiliki izin Admin DM.");
        return false;
    }
    if (targetid == adminid)
    {
        AdminPanel_SendFeedback(adminid, false, "Anda tidak dapat mengirim Admin DM ke diri sendiri.");
        return false;
    }

    new cleanMsg[ADMIN_DM_MAX_LEN + 1];
    if (!Admin_SanitizeText(rawMsg, cleanMsg, sizeof(cleanMsg), ADMIN_DM_MIN_LEN, ADMIN_DM_MAX_LEN))
    {
        AdminPanel_SendFeedback(adminid, false, "Pesan DM admin harus terdiri dari 5 hingga 160 karakter.");
        return false;
    }
    if (!Admin_CheckRateLimit(adminid, ADMIN_RL_DM, "dm"))
    {
        AdminPanel_SendFeedback(adminid, false, "Tunggu 3 detik antar pengiriman Admin DM.");
        return false;
    }

    new rankName[33], adminName[MAX_PLAYER_NAME + 1], targetName[MAX_PLAYER_NAME + 1];
    Admin_GetRankName(Admin_GetLevel(adminid), rankName, sizeof(rankName));
    Player_GetRpName(adminid, adminName, sizeof(adminName));
    Player_GetRpName(targetid, targetName, sizeof(targetName));

    new toTarget[224], toAdmin[224], summary[224];
    format(toTarget, sizeof(toTarget), "[ADMIN DM] %s %s (%d): %s", rankName, adminName, adminid, cleanMsg);
    format(toAdmin, sizeof(toAdmin), "[ADMIN DM -> %s (%d)]: %s", targetName, targetid, cleanMsg);
    format(summary, sizeof(summary), "Admin DM (/tx) ke %s (%s): %s", targetName, gPlayer[targetid][pAccountName], cleanMsg);

    SendClientMessage(targetid, COLOR_ADMIN_DM, toTarget);
    SendClientMessage(adminid, COLOR_ADMIN_DM, toAdmin);
    Hud_SendToast(targetid, "warning", "Pesan Resmi Admin", cleanMsg, 6000);
    Db_AuditLog("admin", "admin_dm", gPlayer[adminid][pUserId], gPlayer[adminid][pCharId],
        gPlayer[targetid][pUserId], gPlayer[targetid][pCharId], summary);

    AdminPanel_SendFeedback(adminid, true, "Admin DM berhasil dikirim dan tercatat di audit_logs.");
    return true;
}

static stock bool:Admin_DoPanelKick(adminid, targetid, const rawReason[])
{
    if (!Admin_HasActionPerm(adminid, ACT_KICK))
    {
        Admin_LogAuthDenied(adminid, "cef:kick", targetid);
        AdminPanel_SendFeedback(adminid, false, "Anda tidak memiliki izin Kick.");
        return false;
    }
    if (!Admin_CanActOn(adminid, targetid, false))
    {
        Admin_LogHierarchyDenied(adminid, targetid, "kick");
        AdminPanel_SendFeedback(adminid, false, "Tidak dapat mengeluarkan diri sendiri atau admin setara/lebih tinggi.");
        return false;
    }

    new cleanReason[ADMIN_REASON_MAX_LEN + 1];
    if (!Admin_ValidateReason(rawReason, cleanReason, sizeof(cleanReason)))
    {
        AdminPanel_SendFeedback(adminid, false, "Alasan kick wajib diisi minimal 10 karakter (maksimal 120 karakter).");
        return false;
    }
    if (!Admin_CheckRateLimit(adminid, ADMIN_RL_ACTION, "kick"))
    {
        AdminPanel_SendFeedback(adminid, false, "Terlalu cepat! Tunggu sesaat.");
        return false;
    }

    new adminName[MAX_PLAYER_NAME + 1], targetName[MAX_PLAYER_NAME + 1];
    Player_GetRpName(adminid, adminName, sizeof(adminName));
    Player_GetRpName(targetid, targetName, sizeof(targetName));

    new summary[192], notice[160], fb[144];
    format(summary, sizeof(summary), "Kick (/tx) %s (%s) oleh %s — Alasan: %s", targetName, gPlayer[targetid][pAccountName], adminName, cleanReason);
    Db_AuditLog("admin", "kick", gPlayer[adminid][pUserId], gPlayer[adminid][pCharId],
        gPlayer[targetid][pUserId], gPlayer[targetid][pCharId], summary);

    format(notice, sizeof(notice), "[ADMIN] %s mengeluarkan %s dari server. Alasan: %s", adminName, targetName, cleanReason);
    SendClientMessageToAll(COLOR_ADMIN, notice);
    Admin_ScheduleKick(targetid);

    format(fb, sizeof(fb), "%s (%d) berhasil dikeluarkan dari server.", targetName, targetid);
    AdminPanel_SendFeedback(adminid, true, fb);
    return true;
}

// =========================================================================
// 4. Handler Event CEF (admin:*) — 100% Validasi Server Otoritatif
// =========================================================================
public OnCefAdminReady(playerid, browserid)
{
    if (!AdminPanel_ValidateCefGate(playerid, browserid, ACT_OPEN_PANEL, "cef:admin_ready"))
    {
        return 1;
    }
    AdminPanel_SendInit(playerid);
    AdminPanel_SendPlayers(playerid);
    AdminPanel_QueryDashboard(playerid);
    return 1;
}

public OnCefAdminClose(playerid, browserid)
{
    if (browserid != BROWSER_ID_ADMIN)
    {
        return 1;
    }
    CefBridge_CloseAdmin(playerid);
    return 1;
}

public OnCefAdminReqDashboard(playerid, browserid)
{
    if (!AdminPanel_ValidateCefGate(playerid, browserid, ACT_VIEW_DASHBOARD, "cef:req_dashboard"))
    {
        return 1;
    }
    if (!AdminPanel_CheckRefreshCooldown(playerid))
    {
        return 1;
    }
    AdminPanel_SendInit(playerid);
    AdminPanel_QueryDashboard(playerid);
    return 1;
}

public OnCefAdminReqPlayers(playerid, browserid)
{
    if (!AdminPanel_ValidateCefGate(playerid, browserid, ACT_VIEW_PLAYERS, "cef:req_players"))
    {
        return 1;
    }
    if (!AdminPanel_CheckRefreshCooldown(playerid))
    {
        return 1;
    }
    AdminPanel_SendPlayers(playerid);
    return 1;
}

public OnCefAdminReqPlayerInfo(playerid, browserid, targetid, targetCharId)
{
    if (!AdminPanel_ValidateCefGate(playerid, browserid, ACT_VIEW_PLAYERS, "cef:req_player_info"))
    {
        return 1;
    }
    AdminPanel_SendPlayerInfo(playerid, targetid, targetCharId);
    return 1;
}

public OnCefAdminToggleDuty(playerid, browserid)
{
    if (!AdminPanel_ValidateCefGate(playerid, browserid, ACT_ADUTY, "cef:toggle_duty"))
    {
        return 1;
    }
    if (!Admin_CheckRateLimit(playerid, ADMIN_RL_ACTION, "aduty"))
    {
        AdminPanel_SendFeedback(playerid, false, "Tunggu sesaat sebelum mengubah status Duty lagi.");
        return 1;
    }

    new bool:nextState = !Admin_IsDuty(playerid);
    Admin_SetDuty(playerid, nextState, false);
    AdminPanel_SendInit(playerid);
    AdminPanel_SendPlayers(playerid);
    AdminPanel_SendFeedback(playerid, true, nextState ? "Status Anda sekarang ON DUTY." : "Status Anda sekarang OFF DUTY.");
    return 1;
}

public OnCefAdminPlayerAction(playerid, browserid, const action[], targetid, targetCharId, numParam, const textParam[])
{
    if (!AdminPanel_ValidateCefGate(playerid, browserid, ACT_OPEN_PANEL, "cef:player_action"))
    {
        return 1;
    }

    // Aksi item SELALU terkunci di sisi server sampai port-inventory terverifikasi
    if (!strcmp(action, "giveitem", true) || !strcmp(action, "clearinv", true)
        || !strcmp(action, "item", true) || !strcmp(action, "setitem", true))
    {
        Admin_LogAuthDenied(playerid, "cef:item_locked", targetid);
        AdminPanel_SendFeedback(playerid, false, "Aksi item terkunci: Menunggu inventory terverifikasi.");
        return 1;
    }

    // Stop Spectate boleh tanpa target aktif
    if (!strcmp(action, "spectate_stop", true))
    {
        if (!Admin_HasActionPerm(playerid, ACT_SPECTATE))
        {
            Admin_LogAuthDenied(playerid, "cef:spectate_stop");
            AdminPanel_SendFeedback(playerid, false, "Anda tidak memiliki izin spectate.");
            return 1;
        }
        if (!Admin_IsSpectating(playerid))
        {
            AdminPanel_SendFeedback(playerid, false, "Anda tidak sedang berada dalam mode spectate.");
            return 1;
        }
        Admin_StopSpectate(playerid, "[SPECTATE] Mode spectate dihentikan; posisi Anda dipulihkan.", false);
        AdminPanel_SendInit(playerid);
        AdminPanel_SendFeedback(playerid, true, "Mode spectate dihentikan; posisi Anda dipulihkan.");
        return 1;
    }

    // Validasi target & anti slot-reuse (targetCharId) untuk seluruh aksi bertarget
    if (targetid < 0 || targetid >= MAX_PLAYERS || !IsPlayerConnected(targetid) || !gPlayer[targetid][pLoggedIn])
    {
        AdminPanel_SendFeedback(playerid, false, "Pemain target tidak ditemukan atau sudah keluar dari server.");
        return 1;
    }
    if (targetCharId <= 0 || gPlayer[targetid][pCharId] != targetCharId)
    {
        Admin_LogAuthDenied(playerid, "cef:slot_reuse_mismatch", targetid);
        AdminPanel_SendFeedback(playerid, false, "Target berganti karakter/sesi (proteksi slot-reuse). Muat ulang daftar pemain.");
        return 1;
    }

    if (!strcmp(action, "goto", true))
    {
        Admin_DoPanelGoto(playerid, targetid);
        return 1;
    }
    if (!strcmp(action, "bring", true))
    {
        Admin_DoPanelBring(playerid, targetid);
        return 1;
    }
    if (!strcmp(action, "spectate", true))
    {
        if (!Admin_HasActionPerm(playerid, ACT_SPECTATE))
        {
            Admin_LogAuthDenied(playerid, "cef:spectate", targetid);
            AdminPanel_SendFeedback(playerid, false, "Anda tidak memiliki izin spectate.");
            return 1;
        }
        if (Admin_StartSpectate(playerid, targetid))
        {
            AdminPanel_SendInit(playerid);
            AdminPanel_SendPlayers(playerid);
            AdminPanel_SendFeedback(playerid, true, "Mode spectate dimulai (terisolasi dari charselect).");
        }
        else
        {
            AdminPanel_SendFeedback(playerid, false, "Gagal memulai mode spectate pada target ini.");
        }
        return 1;
    }
    if (!strcmp(action, "freeze", true))
    {
        if (Admin_DoFreeze(playerid, targetid, true, textParam, true))
        {
            AdminPanel_SendPlayers(playerid);
            AdminPanel_SendPlayerInfo(playerid, targetid, targetCharId);
        }
        return 1;
    }
    if (!strcmp(action, "unfreeze", true))
    {
        if (Admin_DoFreeze(playerid, targetid, false, textParam, true))
        {
            AdminPanel_SendPlayers(playerid);
            AdminPanel_SendPlayerInfo(playerid, targetid, targetCharId);
        }
        return 1;
    }
    if (!strcmp(action, "heal", true))
    {
        if (Admin_DoPanelHeal(playerid, targetid))
        {
            AdminPanel_SendPlayers(playerid);
            AdminPanel_SendPlayerInfo(playerid, targetid, targetCharId);
        }
        return 1;
    }
    if (!strcmp(action, "dm", true))
    {
        Admin_DoPanelDm(playerid, targetid, textParam);
        return 1;
    }
    if (!strcmp(action, "warn", true))
    {
        Admin_DoWarn(playerid, targetid, textParam, true);
        return 1;
    }
    if (!strcmp(action, "kick", true))
    {
        if (Admin_DoPanelKick(playerid, targetid, textParam))
        {
            AdminPanel_SendPlayers(playerid);
        }
        return 1;
    }

    // Aksi Lv 5 (users.role = 5 + re-check DB async, BUKAN RCON polos; uang HANYA via Econ_* API)
    if (!strcmp(action, "givemoney", true))
    {
        if (!Admin_HasActionPerm(playerid, ACT_MONEY_ADJUST))
        {
            Admin_LogAuthDenied(playerid, "cef:givemoney", targetid);
            AdminPanel_SendFeedback(playerid, false, "Khusus Owner terautentikasi (users.role = 5). RCON polos tidak diizinkan.");
            return 1;
        }
        if (numParam == 0 || numParam < -ADMIN_MAX_GIVEMONEY_DELTA || numParam > ADMIN_MAX_GIVEMONEY_DELTA)
        {
            AdminPanel_SendFeedback(playerid, false, "Batas Give Money per aksi: -$10.000.000 hingga +$10.000.000 (tidak 0).");
            return 1;
        }
        new cleanReason[ADMIN_REASON_MAX_LEN + 1];
        if (!Admin_ValidateReason(textParam, cleanReason, sizeof(cleanReason)))
        {
            AdminPanel_SendFeedback(playerid, false, "Alasan Give Money wajib diisi minimal 10 karakter.");
            return 1;
        }
        if (!Admin_CheckRateLimit(playerid, ADMIN_RL_HEAVY, "givemoney"))
        {
            AdminPanel_SendFeedback(playerid, false, "Tunggu 5 detik sebelum penyesuaian uang berikutnya.");
            return 1;
        }
        if (Admin_BeginDbRoleVerify(playerid, ACT_MONEY_ADJUST, ADMIN_PEND_GIVEMONEY, targetid, targetCharId, gPlayer[targetid][pUserId], numParam, cleanReason))
        {
            AdminPanel_SendFeedback(playerid, true, "Memverifikasi role Owner di database...");
        }
        else
        {
            AdminPanel_SendFeedback(playerid, false, "Gagal memulai verifikasi database Owner.");
        }
        return 1;
    }

    if (!strcmp(action, "setmoney", true))
    {
        if (!Admin_HasActionPerm(playerid, ACT_MONEY_ADJUST))
        {
            Admin_LogAuthDenied(playerid, "cef:setmoney", targetid);
            AdminPanel_SendFeedback(playerid, false, "Khusus Owner terautentikasi (users.role = 5). RCON polos tidak diizinkan.");
            return 1;
        }
        if (numParam < 0 || numParam > ADMIN_MAX_SETMONEY_CAP)
        {
            AdminPanel_SendFeedback(playerid, false, "Batas Set Money per aksi: $0 hingga $50.000.000.");
            return 1;
        }
        new cleanReason[ADMIN_REASON_MAX_LEN + 1];
        if (!Admin_ValidateReason(textParam, cleanReason, sizeof(cleanReason)))
        {
            AdminPanel_SendFeedback(playerid, false, "Alasan Set Money wajib diisi minimal 10 karakter.");
            return 1;
        }
        if (!Admin_CheckRateLimit(playerid, ADMIN_RL_HEAVY, "setmoney"))
        {
            AdminPanel_SendFeedback(playerid, false, "Tunggu 5 detik sebelum penyesuaian uang berikutnya.");
            return 1;
        }
        if (Admin_BeginDbRoleVerify(playerid, ACT_MONEY_ADJUST, ADMIN_PEND_SETMONEY, targetid, targetCharId, gPlayer[targetid][pUserId], numParam, cleanReason))
        {
            AdminPanel_SendFeedback(playerid, true, "Memverifikasi role Owner di database...");
        }
        else
        {
            AdminPanel_SendFeedback(playerid, false, "Gagal memulai verifikasi database Owner.");
        }
        return 1;
    }

    if (!strcmp(action, "setadmin", true))
    {
        if (!Admin_HasActionPerm(playerid, ACT_SET_ADMIN))
        {
            Admin_LogAuthDenied(playerid, "cef:setadmin", targetid);
            AdminPanel_SendFeedback(playerid, false, "Khusus Owner terautentikasi (users.role = 5). RCON polos tidak diizinkan.");
            return 1;
        }
        if (!gPlayer[targetid][pAccountAuthed] || gPlayer[targetid][pUserId] <= 0)
        {
            AdminPanel_SendFeedback(playerid, false, "Target belum masuk dengan akun database.");
            return 1;
        }
        if (!Admin_CanActOn(playerid, targetid, false))
        {
            Admin_LogHierarchyDenied(playerid, targetid, "setadmin");
            AdminPanel_SendFeedback(playerid, false, "Tidak dapat mengubah level diri sendiri atau sesama/di atas level Anda.");
            return 1;
        }
        if (numParam < 0 || numParam > 4)
        {
            AdminPanel_SendFeedback(playerid, false, "Level admin melalui panel hanya 0 hingga 4 (Owner Lv 5 hanya lewat bootstrap root DB).");
            return 1;
        }
        new cleanReason[ADMIN_REASON_MAX_LEN + 1];
        if (!Admin_ValidateReason(textParam, cleanReason, sizeof(cleanReason)))
        {
            AdminPanel_SendFeedback(playerid, false, "Alasan perubahan level admin wajib diisi minimal 10 karakter.");
            return 1;
        }
        if (!Admin_CheckRateLimit(playerid, ADMIN_RL_HEAVY, "makeadmin"))
        {
            AdminPanel_SendFeedback(playerid, false, "Tunggu 5 detik sebelum perubahan level berikutnya.");
            return 1;
        }
        if (Admin_BeginDbRoleVerify(playerid, ACT_SET_ADMIN, ADMIN_PEND_MAKEADMIN, targetid, targetCharId, gPlayer[targetid][pUserId], numParam, cleanReason))
        {
            AdminPanel_SendFeedback(playerid, true, "Memverifikasi role Owner di database...");
        }
        else
        {
            AdminPanel_SendFeedback(playerid, false, "Gagal memulai verifikasi database Owner.");
        }
        return 1;
    }

    // Aksi Irisan 3 (ban/mute/jail di panel) menunggu migrasi 003c2
    if (!strcmp(action, "ban", true) || !strcmp(action, "mute", true) || !strcmp(action, "unmute", true)
        || !strcmp(action, "jail", true) || !strcmp(action, "unjail", true))
    {
        AdminPanel_SendFeedback(playerid, false, "Aksi ini aktif di panel pada Irisan 3 setelah migrasi 003c2 (gunakan /ban di chat untuk sementara).");
        return 1;
    }

    Admin_LogAuthDenied(playerid, "cef:unknown_action", targetid);
    AdminPanel_SendFeedback(playerid, false, "Aksi tidak dikenali atau belum diaktifkan.");
    return 1;
}

// =========================================================================
// 5. Perintah Chat Irisan 2: /tx (/ap, /admin), /spec, /freeze, /unfreeze, /warn
// =========================================================================
CMD:tx(playerid, const params[])
{
    #pragma unused params
    AdminPanel_Open(playerid);
    return 1;
}
alias:tx("ap", "admin")

CMD:spec(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn])
    {
        SendClientMessage(playerid, COLOR_ERROR, "Anda harus masuk ke karakter terlebih dahulu.");
        return 1;
    }
    if (!Admin_HasActionPerm(playerid, ACT_SPECTATE))
    {
        Admin_LogAuthDenied(playerid, "cmd:spec");
        SendClientMessage(playerid, COLOR_ERROR, "Anda tidak memiliki izin spectate (min. Helper / Level 1).");
        return 1;
    }

    new token[32];
    if (sscanf(params, "s[32]", token))
    {
        if (Admin_IsSpectating(playerid))
        {
            Admin_StopSpectate(playerid, "[SPECTATE] Mode spectate dihentikan; posisi Anda dipulihkan.", false);
            return 1;
        }
        SendClientMessage(playerid, COLOR_INFO, "Penggunaan: /spec [id/nama | off]");
        return 1;
    }

    if (!strcmp(token, "off", true) || !strcmp(token, "stop", true))
    {
        if (!Admin_IsSpectating(playerid))
        {
            SendClientMessage(playerid, COLOR_INFO, "Anda tidak sedang dalam mode spectate.");
            return 1;
        }
        Admin_StopSpectate(playerid, "[SPECTATE] Mode spectate dihentikan; posisi Anda dipulihkan.", false);
        return 1;
    }

    new targetid;
    if (sscanf(params, "u", targetid))
    {
        SendClientMessage(playerid, COLOR_INFO, "Penggunaan: /spec [id/nama | off]");
        return 1;
    }
    Admin_StartSpectate(playerid, targetid);
    return 1;
}

CMD:freeze(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn])
    {
        SendClientMessage(playerid, COLOR_ERROR, "Anda harus masuk ke karakter terlebih dahulu.");
        return 1;
    }
    new targetid, rawReason[ADMIN_REASON_MAX_LEN + 1];
    rawReason[0] = '\0';
    if (sscanf(params, "uS()[121]", targetid, rawReason))
    {
        SendClientMessage(playerid, COLOR_INFO, "Penggunaan: /freeze [id/nama] (opsional alasan)");
        return 1;
    }
    Admin_DoFreeze(playerid, targetid, true, rawReason, false);
    return 1;
}

CMD:unfreeze(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn])
    {
        SendClientMessage(playerid, COLOR_ERROR, "Anda harus masuk ke karakter terlebih dahulu.");
        return 1;
    }
    new targetid;
    if (sscanf(params, "u", targetid))
    {
        SendClientMessage(playerid, COLOR_INFO, "Penggunaan: /unfreeze [id/nama]");
        return 1;
    }
    Admin_DoFreeze(playerid, targetid, false, "", false);
    return 1;
}

CMD:warn(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn])
    {
        SendClientMessage(playerid, COLOR_ERROR, "Anda harus masuk ke karakter terlebih dahulu.");
        return 1;
    }
    new targetid, rawReason[ADMIN_REASON_MAX_LEN + 1];
    if (sscanf(params, "us[121]", targetid, rawReason))
    {
        SendClientMessage(playerid, COLOR_INFO, "Penggunaan: /warn [id/nama] [alasan min 10 karakter]");
        return 1;
    }
    Admin_DoWarn(playerid, targetid, rawReason, false);
    return 1;
}
