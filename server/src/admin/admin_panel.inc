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
// - Uang HANYA melalui Econ_* API. Aksi item (Give Item Lv 2+, Clear Inv Lv 3+) melalui API atomik Inv_Admin*.
// - Nol %s di SQL, nol mysql_query sinkron, nol gettime() Pawn.

#define ADMIN_PANEL_REFRESH_COOLDOWN_MS 800

forward OnCefAdminReady(playerid, browserid);
forward OnCefAdminClose(playerid, browserid);
forward OnCefAdminReqDashboard(playerid, browserid);
forward OnCefAdminReqPlayers(playerid, browserid);
forward OnCefAdminReqPlayerInfo(playerid, browserid, targetid, targetCharId);
forward OnCefAdminToggleDuty(playerid, browserid);
forward OnCefAdminPlayerAction(playerid, browserid, const action[], targetid, targetCharId, numParam, const textParam[]);
forward OnCefAdminReqPlayerIds(playerid, browserid, targetid, targetCharId);
forward OnCefAdminReqPlayerHistory(playerid, browserid, targetid, targetCharId);
forward OnCefAdminNoteAction(playerid, browserid, const mode[], targetUserId, noteId, const text[]);
forward OnCefAdminUnwarn(playerid, browserid, warnId, const rawReason[]);
forward OnCefAdminReqBans(playerid, browserid, const filterMode[], const search[], page);
forward OnCefAdminUnban(playerid, browserid, banId, const rawReason[]);
forward OnCefAdminReqLogs(playerid, browserid, const category[], const actionFilter[], const search[], page);
forward OnCefAdminMainAction(playerid, browserid, const action[], const paramStr[]);
forward OnCefAdminAnnounce(playerid, browserid, const kind[], const message[]);
forward OnCefAdminReqAnnouncements(playerid, browserid);
forward OnCefAdminReqReports(playerid, browserid, const filterKind[], const filterStatus[], page);
forward OnCefAdminReportAction(playerid, browserid, const action[], ticketId, const note[]);
forward OnCefAdminReqReportMsgs(playerid, browserid, ticketId);
forward OnCefAdminReportSendMsg(playerid, browserid, ticketId, const rawMsg[]);
forward OnAdminDashCountsLoaded(playerid, seq);
forward OnAdminDashLogsLoaded(playerid, seq, kicks24, warns24, bans24, dms24);
forward OnAdminPlayerNotesLoaded(playerid, seq, targetid, targetCharId, targetUserId);
forward OnAdminPlayerNotesRows(playerid, seq, targetid, targetCharId, targetUserId, const joinDate[]);
forward OnAdminHistoryWarnsLoaded(playerid, seq, targetid, targetCharId, targetUserId);
forward OnAdminHistoryBansLoaded(playerid, seq, targetid, targetCharId, targetUserId, const warnsJson[]);
forward OnAdminBansListLoaded(playerid, seq, page);
forward OnAdminLogsListLoaded(playerid, seq, page);

static stock AdminPanel_Reply(playerid, bool:fromPanel, bool:ok, const message[])
{
    Hud_Notify(playerid, ok ? "success" : "error", ok ? "Admin" : "Peringatan", message, 4000);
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
        Hud_Notify(playerid, "error", "Panel Admin", "Anda harus masuk ke karakter dan CEF harus siap terlebih dahulu.", 4000);
        return 0;
    }
    if (!Admin_HasActionPerm(playerid, ACT_OPEN_PANEL))
    {
        Admin_LogAuthDenied(playerid, "cmd:tx");
        Hud_Notify(playerid, "error", "Panel Admin", "Anda tidak memiliki akses ke panel admin /tx (min. Helper / Level 1).", 4000);
        return 0;
    }
    if (gPlayer[playerid][pKnockedDown])
    {
        Hud_Notify(playerid, "error", "Panel Admin", "Tidak dapat membuka panel /tx saat sedang pingsan.", 4000);
        return 0;
    }

    if (gPlayer[playerid][pAdminPanelOpen])
    {
        CefBridge_CloseAdmin(playerid);
        return 1;
    }

    // Tutup modal CEF lain yang bersaing kursor sebelum membuka panel admin
    if (gPlayer[playerid][pBankOpen]) Bank_Close(playerid);
    if (gPlayer[playerid][pShopOpen]) Shop_Close(playerid);
    if (gPlayer[playerid][pInvOpen])
    {
        Storage_CloseForPlayer(playerid);
        CefBridge_CloseInventory(playerid);
    }
    if (gPlayer[playerid][pCreditsOpen]) CefBridge_CloseCredits(playerid);
    if (gPlayer[playerid][pTicketOpen]) CefBridge_CloseTicket(playerid);
    if (gPlayer[playerid][pVehicleUiOpen]) CefBridge_CloseVehicle(playerid);
    if (gPlayer[playerid][pJobUiOpen]) CefBridge_CloseJob(playerid);
    if (gPlayer[playerid][pFactionUiOpen]) CefBridge_CloseFaction(playerid);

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
    static json[2048], capsPart[1280];
    format(json, sizeof(json),
        "{\"self\":{\"id\":%d,\"charId\":%d,\"userId\":%d,\"name\":\"%s\",\"account\":\"%s\"," \
        "\"adminLevel\":%d,\"rankName\":\"%s\",\"rankColor\":\"%s\",\"duty\":%s,\"hidden\":%s," \
        "\"godMode\":%s,\"noclip\":%s,\"waypointTp\":%s,\"playerIds\":%s,\"hasBackPos\":%s," \
        "\"spectating\":%s,\"specTargetId\":%d,\"specTargetName\":\"%s\"},\"capabilities\":{",
        playerid, gPlayer[playerid][pCharId], gPlayer[playerid][pUserId], escName, escAcc,
        lvl, escRank, rankHex,
        Admin_IsDuty(playerid) ? "true" : "false",
        gPlayer[playerid][pAdminHidden] ? "true" : "false",
        gAdminState[playerid][asGodMode] ? "true" : "false",
        AdminNoClip_IsActive(playerid) ? "true" : "false",
        gAdminState[playerid][asWaypointTp] ? "true" : "false",
        gAdminState[playerid][asPlayerIdsOn] ? "true" : "false",
        gAdminState[playerid][asHasBackPos] ? "true" : "false",
        gAdminState[playerid][pAdminSpectating] ? "true" : "false",
        specTarget, escSpecName
    );

    format(capsPart, sizeof(capsPart),
        "\"openPanel\":%s,\"aduty\":%s,\"viewDashboard\":%s,\"viewPlayers\":%s," \
        "\"goto\":%s,\"bring\":%s,\"spectate\":%s,\"healPlayer\":%s,\"healSelf\":%s,\"healAll\":%s,\"dm\":%s," \
        "\"freeze\":%s,\"warn\":%s,\"kick\":%s,\"mute\":%s,\"jail\":%s," \
        "\"ban24h\":%s,\"ban14d\":%s,\"banPerm\":%s,\"unwarn\":%s,\"unbanOwn\":%s,\"unbanAny\":%s," \
        "\"viewHistory\":%s,\"notesViewAdd\":%s,\"noteRevoke\":%s,\"viewBans\":%s,\"viewLogs\":%s," \
        "\"viewSecLogs\":%s,\"announce\":%s,\"godMode\":%s,\"tpWaypoint\":%s,\"tpCoords\":%s," \
        "\"vehFixDel\":%s,\"clearArea\":%s,\"toggleIds\":%s,\"copyCoords\":%s,\"noclip\":%s," \
        "\"reportsHandle\":%s,\"reportsClear\":%s,\"toggleHide\":%s," \
        "\"moneyAdjust\":%s,\"viewIdentifiers\":%s,\"setAdmin\":%s,\"itemPanel\":%s,\"clearInv\":%s,\"setFaction\":%s," \
        "\"maxBanMinutes\":%d,\"canPermBan\":%s,\"maxMuteMinutes\":%d,\"maxMuteSeconds\":%d,\"maxJailSeconds\":%d,\"minModSeconds\":%d,\"maxSetMoney\":%d,\"maxGiveMoney\":%d," \
        "\"reasonMinLen\":%d,\"itemActionsReady\":true,\"irisan\":5}}",
        Admin_HasActionPerm(playerid, ACT_OPEN_PANEL) ? "true" : "false",
        Admin_HasActionPerm(playerid, ACT_ADUTY) ? "true" : "false",
        Admin_HasActionPerm(playerid, ACT_VIEW_DASHBOARD) ? "true" : "false",
        Admin_HasActionPerm(playerid, ACT_VIEW_PLAYERS) ? "true" : "false",
        Admin_HasActionPerm(playerid, ACT_GOTO) ? "true" : "false",
        Admin_HasActionPerm(playerid, ACT_BRING) ? "true" : "false",
        Admin_HasActionPerm(playerid, ACT_SPECTATE) ? "true" : "false",
        Admin_HasActionPerm(playerid, ACT_HEAL_PLAYER) ? "true" : "false",
        Admin_HasActionPerm(playerid, ACT_HEAL_SELF) ? "true" : "false",
        Admin_HasActionPerm(playerid, ACT_HEAL_ALL) ? "true" : "false",
        Admin_HasActionPerm(playerid, ACT_DM_PLAYER) ? "true" : "false",
        Admin_HasActionPerm(playerid, ACT_FREEZE) ? "true" : "false",
        Admin_HasActionPerm(playerid, ACT_WARN) ? "true" : "false",
        Admin_HasActionPerm(playerid, ACT_KICK) ? "true" : "false",
        Admin_HasActionPerm(playerid, ACT_MUTE) ? "true" : "false",
        Admin_HasActionPerm(playerid, ACT_JAIL) ? "true" : "false",
        Admin_HasActionPerm(playerid, ACT_BAN_24H) ? "true" : "false",
        Admin_HasActionPerm(playerid, ACT_BAN_14D) ? "true" : "false",
        Admin_HasActionPerm(playerid, ACT_BAN_PERM) ? "true" : "false",
        Admin_HasActionPerm(playerid, ACT_UNWARN) ? "true" : "false",
        Admin_HasActionPerm(playerid, ACT_UNBAN_OWN) ? "true" : "false",
        Admin_HasActionPerm(playerid, ACT_UNBAN_ANY) ? "true" : "false",
        Admin_HasActionPerm(playerid, ACT_VIEW_HISTORY) ? "true" : "false",
        Admin_HasActionPerm(playerid, ACT_NOTES_VIEW_ADD) ? "true" : "false",
        Admin_HasActionPerm(playerid, ACT_AHIDE_STAFF) ? "true" : "false",
        Admin_HasActionPerm(playerid, ACT_VIEW_BANS) ? "true" : "false",
        Admin_HasActionPerm(playerid, ACT_VIEW_LOGS) ? "true" : "false",
        Admin_HasActionPerm(playerid, ACT_VIEW_SEC_LOGS) ? "true" : "false",
        Admin_HasActionPerm(playerid, ACT_ANNOUNCE) ? "true" : "false",
        Admin_HasActionPerm(playerid, ACT_GOD_MODE) ? "true" : "false",
        Admin_HasActionPerm(playerid, ACT_TP_WAYPOINT) ? "true" : "false",
        Admin_HasActionPerm(playerid, ACT_TP_COORDS) ? "true" : "false",
        Admin_HasActionPerm(playerid, ACT_VEH_FIX_DEL) ? "true" : "false",
        Admin_HasActionPerm(playerid, ACT_CLEAR_AREA) ? "true" : "false",
        Admin_HasActionPerm(playerid, ACT_TOGGLE_IDS) ? "true" : "false",
        Admin_HasActionPerm(playerid, ACT_COPY_COORDS) ? "true" : "false",
        Admin_HasActionPerm(playerid, ACT_NOCLIP) ? "true" : "false",
        Admin_HasActionPerm(playerid, ACT_REPORTS_HANDLE) ? "true" : "false",
        Admin_HasActionPerm(playerid, ACT_AHIDE_STAFF) ? "true" : "false",
        Admin_HasActionPerm(playerid, ACT_AHIDE_STAFF) ? "true" : "false",
        Admin_HasActionPerm(playerid, ACT_MONEY_ADJUST) ? "true" : "false",
        Admin_HasActionPerm(playerid, ACT_VIEW_IDENTIFIERS) ? "true" : "false",
        Admin_HasActionPerm(playerid, ACT_SET_ADMIN) ? "true" : "false",
        Admin_HasActionPerm(playerid, ACT_ITEM_PANEL) ? "true" : "false",
        Admin_HasActionPerm(playerid, ACT_CLEAR_INV) ? "true" : "false",
        Admin_HasActionPerm(playerid, ACT_SET_FACTION) ? "true" : "false",
        Admin_GetMaxBanMinutes(lvl),
        Admin_CanPermBan(lvl) ? "true" : "false",
        (lvl >= 2) ? ADMIN_MUTE_MAX_MIN_LV2 : ADMIN_MUTE_MAX_MIN_LV1,
        (lvl >= 2) ? ADMIN_MUTE_MAX_SEC_LV2 : ADMIN_MUTE_MAX_SEC_LV1,
        ADMIN_JAIL_MAX_SEC,
        ADMIN_MUTE_MIN_SEC,
        ADMIN_MAX_SETMONEY_CAP,
        ADMIN_MAX_GIVEMONEY_DELTA,
        ADMIN_REASON_MIN_LEN
    );
    strcat(json, capsPart, sizeof(json));

    CEF_EmitEvent(playerid, BROWSER_ID_ADMIN, "admin:init", CEF_STR(json));
    return 1;
}

stock AdminPanel_SendItemCatalog(playerid)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS || !IsPlayerConnected(playerid) || !gPlayer[playerid][pAdminPanelOpen])
    {
        return 0;
    }

    // Kirim katalog item bertahap <= 2200 byte/chunk agar aman batas 4096 byte omp-cef v1.4.1
    // untuk 101..255 item (tetap kompatibel dengan handler admin:item_catalog_chunk di adminpanel.js).
    static json[2400];
    new entry[192], escName[96], escCat[48];
    new bool:isFirst = true;
    new added = 0;
    format(json, sizeof(json), "{\"items\":[");

    for (new id = 1; id < INV_MAX_CATALOG; id++)
    {
        if (!gItemCatalog[id][eItemExists])
        {
            continue;
        }
        new maxAllow = gItemCatalog[id][eItemMaxStack];
        if (maxAllow > INV_SHOP_MAX_QTY_PER_BUY) maxAllow = INV_SHOP_MAX_QTY_PER_BUY;

        Admin_JsonEscape(gItemCatalog[id][eItemName], escName, sizeof(escName));
        Admin_JsonEscape(gItemCatalog[id][eItemCategory], escCat, sizeof(escCat));
        format(entry, sizeof(entry),
            "%s{\"id\":%d,\"name\":\"%s\",\"category\":\"%s\",\"maxStack\":%d,\"weightGram\":%d}",
            added > 0 ? "," : "",
            id, escName, escCat, maxAllow, gItemCatalog[id][eItemWeightGram]
        );
        if (added > 0 && (added >= 24 || (strlen(json) + strlen(entry) + 8) >= sizeof(json)))
        {
            strcat(json, "]}", sizeof(json));
            CEF_EmitEvent(playerid, BROWSER_ID_ADMIN, "admin:item_catalog_chunk", CEF_BOOL(isFirst), CEF_BOOL(false), CEF_STR(json));
            isFirst = false;
            added = 0;
            format(json, sizeof(json), "{\"items\":[");
            format(entry, sizeof(entry),
                "{\"id\":%d,\"name\":\"%s\",\"category\":\"%s\",\"maxStack\":%d,\"weightGram\":%d}",
                id, escName, escCat, maxAllow, gItemCatalog[id][eItemWeightGram]
            );
        }
        strcat(json, entry, sizeof(json));
        added++;
    }
    strcat(json, "]}", sizeof(json));
    CEF_EmitEvent(playerid, BROWSER_ID_ADMIN, "admin:item_catalog_chunk", CEF_BOOL(isFirst), CEF_BOOL(true), CEF_STR(json));
    return 1;
}

public AdminPanel_SendPlayers(playerid)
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
            "\"adminLevel\":%d,\"rankName\":\"%s\",\"duty\":%s,\"factionId\":%d,\"factionRank\":%d," \
            "\"jailed\":%s,\"muted\":%s,\"warns\":%d,\"frozen\":%s,\"ko\":%s,\"spectating\":%s}",
            added > 0 ? "," : "",
            p, gPlayer[p][pCharId], gPlayer[p][pUserId], escName, escAcc,
            GetPlayerPing(p), dist, gPlayer[p][pPlaytimeSec], sessionSec,
            pLvl, escRank,
            Admin_IsDuty(p) ? "true" : "false",
            gPlayer[p][pFactionId], gPlayer[p][pFactionRank],
            gAdminState[p][asJailed] ? "true" : "false",
            gAdminState[p][asMuted] ? "true" : "false",
            gAdminState[p][asActiveWarnCount],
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

public AdminPanel_SendPlayerInfo(playerid, targetid, expectedCharId)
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

    new escJailRsn[192], escMuteRsn[192];
    Admin_JsonEscape(gAdminState[targetid][asJailReason], escJailRsn, sizeof(escJailRsn));
    Admin_JsonEscape(gAdminState[targetid][asMuteReason], escMuteRsn, sizeof(escMuteRsn));

    static json[1536];
    format(json, sizeof(json),
        "{\"id\":%d,\"charId\":%d,\"userId\":%d,\"name\":\"%s\",\"account\":\"%s\"," \
        "\"adminLevel\":%d,\"rankName\":\"%s\",\"duty\":%s,\"frozen\":%s,\"ko\":%s," \
        "\"jailed\":%s,\"jailRemSec\":%d,\"jailReason\":\"%s\"," \
        "\"muted\":%s,\"muteRemSec\":%d,\"muteReason\":\"%s\",\"activeWarns\":%d," \
        "\"level\":%d,\"ping\":%d,\"playtimeSec\":%d,\"sessionSec\":%d," \
        "\"health\":%d,\"armour\":%d,\"hunger\":%d,\"thirst\":%d,\"stress\":%d," \
        "\"cash\":%d,\"bank\":%d,\"interior\":%d,\"vw\":%d,\"inVehicle\":%s," \
        "\"factionId\":%d,\"factionRank\":%d," \
        "\"posX\":%.2f,\"posY\":%.2f,\"posZ\":%.2f,\"notesReady\":true}",
        targetid, gPlayer[targetid][pCharId], gPlayer[targetid][pUserId], escName, escAcc,
        Admin_GetLevel(targetid), escRank,
        Admin_IsDuty(targetid) ? "true" : "false",
        gAdminState[targetid][asFrozen] ? "true" : "false",
        gPlayer[targetid][pKnockedDown] ? "true" : "false",
        gAdminState[targetid][asJailed] ? "true" : "false",
        gAdminState[targetid][asJailRemSec], escJailRsn,
        gAdminState[targetid][asMuted] ? "true" : "false",
        gAdminState[targetid][asMuteRemSec], escMuteRsn,
        gAdminState[targetid][asActiveWarnCount],
        gPlayer[targetid][pLevel], GetPlayerPing(targetid), gPlayer[targetid][pPlaytimeSec], sessionSec,
        floatround(hp), floatround(ap),
        gPlayer[targetid][pHunger], gPlayer[targetid][pThirst], gPlayer[targetid][pStress],
        gPlayer[targetid][pCash], gPlayer[targetid][pBank],
        GetPlayerInterior(targetid), GetPlayerVirtualWorld(targetid),
        IsPlayerInAnyVehicle(targetid) ? "true" : "false",
        gPlayer[targetid][pFactionId], gPlayer[targetid][pFactionRank],
        x, y, z
    );

    CEF_EmitEvent(playerid, BROWSER_ID_ADMIN, "admin:player_info", CEF_STR(json));
    AdminPanel_QueryPlayerNotes(playerid, targetid, gPlayer[targetid][pCharId], gPlayer[targetid][pUserId]);
    return 1;
}

stock AdminPanel_QueryPlayerNotes(playerid, targetid, targetCharId, targetUserId)
{
    if (!IsPlayerConnected(playerid) || !gPlayer[playerid][pAdminPanelOpen] || targetUserId <= 0 || !Db_IsConnected())
    {
        return 0;
    }
    new q[192];
    mysql_format(gDbHandle, q, sizeof(q),
        "SELECT IFNULL(DATE_FORMAT(created_at, '%%Y-%%m-%%d %%H:%%i'), '-') AS join_date FROM users WHERE id = %d LIMIT 1",
        targetUserId);
    mysql_tquery(gDbHandle, q, "OnAdminPlayerNotesLoaded", "iiiii",
        playerid, gAdminState[playerid][asSessionSeq], targetid, targetCharId, targetUserId);
    return 1;
}

public OnAdminPlayerNotesLoaded(playerid, seq, targetid, targetCharId, targetUserId)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS || !IsPlayerConnected(playerid)
        || gAdminState[playerid][asSessionSeq] != seq || !gPlayer[playerid][pAdminPanelOpen])
    {
        return 1;
    }
    new joinDate[24] = "-";
    if (cache_num_rows() > 0)
    {
        cache_get_value_name(0, "join_date", joinDate, sizeof(joinDate));
    }
    if (!Db_IsConnected()) return 1;

    new q[288];
    mysql_format(gDbHandle, q, sizeof(q),
        "SELECT id, author_name, note, DATE_FORMAT(created_at, '%%d/%%m %%H:%%i') AS ts " \
        "FROM player_notes WHERE user_id = %d AND active = 1 ORDER BY id DESC LIMIT 15",
        targetUserId);
    mysql_tquery(gDbHandle, q, "OnAdminPlayerNotesRows", "iiiiis",
        playerid, seq, targetid, targetCharId, targetUserId, joinDate);
    return 1;
}

public OnAdminPlayerNotesRows(playerid, seq, targetid, targetCharId, targetUserId, const joinDate[])
{
    if (playerid < 0 || playerid >= MAX_PLAYERS || !IsPlayerConnected(playerid)
        || gAdminState[playerid][asSessionSeq] != seq || !gPlayer[playerid][pAdminPanelOpen])
    {
        return 1;
    }

    new rows = cache_num_rows();
    static notesJson[3072], payload[3584];
    new item[384];
    format(notesJson, sizeof(notesJson), "[");
    for (new r = 0; r < rows && r < 15; r++)
    {
        new nid = 0;
        new author[25], note[256], ts[20];
        new escAuthor[48], escNote[320], escTs[24];
        cache_get_value_name_int(r, "id", nid);
        cache_get_value_name(r, "author_name", author, sizeof(author));
        cache_get_value_name(r, "note", note, sizeof(note));
        cache_get_value_name(r, "ts", ts, sizeof(ts));
        Admin_JsonEscape(author, escAuthor, sizeof(escAuthor));
        Admin_JsonEscape(note, escNote, sizeof(escNote));
        Admin_JsonEscape(ts, escTs, sizeof(escTs));

        format(item, sizeof(item), "%s{\"id\":%d,\"author\":\"%s\",\"note\":\"%s\",\"ts\":\"%s\"}",
            r > 0 ? "," : "", nid, escAuthor, escNote, escTs);
        if (strlen(notesJson) + strlen(item) + 4 >= sizeof(notesJson)) break;
        strcat(notesJson, item, sizeof(notesJson));
    }
    strcat(notesJson, "]", sizeof(notesJson));

    new escJoin[32];
    Admin_JsonEscape(joinDate, escJoin, sizeof(escJoin));
    format(payload, sizeof(payload),
        "{\"targetId\":%d,\"targetCharId\":%d,\"userId\":%d,\"joinDate\":\"%s\",\"notes\":%s}",
        targetid, targetCharId, targetUserId, escJoin, notesJson);
    CEF_EmitEvent(playerid, BROWSER_ID_ADMIN, "admin:player_notes", CEF_STR(payload));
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

    new activeShops = 0, activeStorages = 0, catalogItems = 0;
    for (new s = 0; s < INV_MAX_SHOPS; s++)
    {
        if (gShops[s][shActive]) activeShops++;
    }
    for (new st = 0; st < INV_MAX_STORAGES; st++)
    {
        if (gStorages[st][stActive]) activeStorages++;
    }
    for (new it = 1; it < INV_MAX_CATALOG; it++)
    {
        if (gItemCatalog[it][eItemExists]) catalogItems++;
    }

    static json[3584];
    format(json, sizeof(json),
        "{\"online\":%d,\"maxPlayers\":%d,\"dutyAdmins\":%d,\"uptimeSec\":%d,\"tickRate\":%d," \
        "\"dbOk\":%s,\"econDbOk\":%s," \
        "\"txStats\":{\"ready\":true,\"activeAtms\":%d,\"activeShops\":%d,\"activeStorages\":%d,\"catalogItems\":%d,\"note\":\"Ekonomi, Inventory, Storage & Warung aktif (terverifikasi).\"}," \
        "\"mod24h\":{\"kicks\":%d,\"warns\":%d,\"bans\":%d,\"dms\":%d}," \
        "\"recentLogs\":%s}",
        online, GetMaxPlayers(), dutyAdmins, uptimeSec, GetServerTickRate(),
        Db_IsConnected() ? "true" : "false",
        Econ_DbIsConnected() ? "true" : "false",
        gAtmCount, activeShops, activeStorages, catalogItems,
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

        format(msg, sizeof(msg), "%s (%d) telah dibekukan (Frozen).", targetName, targetid);
        AdminPanel_Reply(adminid, fromPanel, true, msg);
        Hud_Notify(targetid, "warning", "Dibekukan Admin", "Pergerakan Anda dibekukan sementara oleh staf.", 4500);
    }
    else
    {
        format(summary, sizeof(summary), "Unfreeze %s (%s) oleh %s",
            targetName, gPlayer[targetid][pAccountName], adminName);
        Db_AuditLog("admin", "unfreeze", gPlayer[adminid][pUserId], gPlayer[adminid][pCharId],
            gPlayer[targetid][pUserId], gPlayer[targetid][pCharId], summary);

        format(msg, sizeof(msg), "Pembekuan %s (%d) telah dilepaskan.", targetName, targetid);
        AdminPanel_Reply(adminid, fromPanel, true, msg);
        Hud_Notify(targetid, "success", "Bebas Freeze", "Pembekuan Anda telah dilepaskan oleh admin.", 4000);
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

    // Simpan peringatan persisten ke player_warns (003c2)
    if (Db_IsConnected() && gPlayer[targetid][pUserId] > 0)
    {
        new wq[512];
        mysql_format(gDbHandle, wq, sizeof(wq),
            "INSERT INTO player_warns (user_id, char_id, admin_user_id, admin_name, reason, active) " \
            "VALUES (%d, NULLIF(%d, 0), NULLIF(%d, 0), '%e', '%e', 1)",
            gPlayer[targetid][pUserId], gPlayer[targetid][pCharId], gPlayer[adminid][pUserId], adminName, cleanReason);
        mysql_tquery(gDbHandle, wq);
    }
    gAdminState[targetid][asActiveWarnCount]++;

    new summary[224], notice[192];
    format(summary, sizeof(summary), "Warn %s (%s) oleh %s — Alasan: %s",
        targetName, gPlayer[targetid][pAccountName], adminName, cleanReason);
    Db_AuditLog("admin", "warn", gPlayer[adminid][pUserId], gPlayer[adminid][pCharId],
        gPlayer[targetid][pUserId], gPlayer[targetid][pCharId], summary);

    format(notice, sizeof(notice), "%s memberi peringatan kepada %s. Alasan: %s", adminName, targetName, cleanReason);
    Hud_NotifyAll("danger", "Peringatan Admin", notice, 6500);

    if (fromPanel)
    {
        new fb[144];
        format(fb, sizeof(fb), "Peringatan berhasil dicatat di player_warns untuk %s (%d).", targetName, targetid);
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

    AdminWorld_SaveBackPos(adminid);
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
    if (gAdminState[targetid][asJailed])
    {
        AdminPanel_SendFeedback(adminid, false, "Tidak dapat menarik pemain yang sedang berada di penjara admin.");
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
    Hud_Notify(targetid, "info", "Dipindahkan Admin", "Anda dipindahkan oleh staf.", 4000);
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
        Hud_Notify(targetid, "success", "Dipulihkan", "Kondisi kesehatan Anda telah dipulihkan oleh admin.", 4000);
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

    new bannerTitle[80], summary[224];
    format(bannerTitle, sizeof(bannerTitle), "DM ADMIN · %s %s (%d)", rankName, adminName, adminid);
    format(summary, sizeof(summary), "Admin DM (/tx) ke %s (%s): %s", targetName, gPlayer[targetid][pAccountName], cleanMsg);

    // Poin #2: Admin DM -> Banner Atas-Tengah TANPA suara notif (0 spam chat log)
    Hud_SendBanner(targetid, "dm", bannerTitle, cleanMsg, 7500, false);
    Db_AuditLog("admin", "admin_dm", gPlayer[adminid][pUserId], gPlayer[adminid][pCharId],
        gPlayer[targetid][pUserId], gPlayer[targetid][pCharId], summary);

    Hud_Notify(adminid, "info", "Admin DM Terkirim", "Admin DM berhasil dikirim ke banner atas-tengah target.", 4000);
    AdminPanel_SendFeedback(adminid, true, "Admin DM berhasil dikirim ke banner atas-tengah target.");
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

    format(notice, sizeof(notice), "%s mengeluarkan %s dari server. Alasan: %s", adminName, targetName, cleanReason);
    Hud_NotifyAll("warning", "Kick Admin", notice, 5500);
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
    AdminPanel_SendItemCatalog(playerid);
    AdminPanel_SendPlayers(playerid);
    AdminPanel_QueryDashboard(playerid);
    AdminWorld_SendCoords(playerid);
    if (Admin_HasActionPerm(playerid, ACT_REPORTS_HANDLE))
    {
        AdminReports_QueryPanelList(playerid, "all", "active", 1);
    }
    return 1;
}

public OnCefAdminClose(playerid, browserid)
{
    if (!AdminPanel_ValidateCefGate(playerid, browserid, ACT_OPEN_PANEL, "cef:admin_close"))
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
    Hud_Notify(playerid, nextState ? "success" : "info", "Admin Duty",
        nextState ? "Anda sekarang berstatus ON DUTY." : "Anda sekarang berstatus OFF DUTY (Roleplaying).", 4000);
    AdminPanel_SendFeedback(playerid, true, nextState ? "Status Anda sekarang ON DUTY." : "Status Anda sekarang OFF DUTY.");
    return 1;
}

public OnCefAdminPlayerAction(playerid, browserid, const action[], targetid, targetCharId, numParam, const textParam[])
{
    if (!AdminPanel_ValidateCefGate(playerid, browserid, ACT_OPEN_PANEL, "cef:player_action"))
    {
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

    // Aksi Irisan 3: Mute / Unmute / Jail / Unjail / Ban bertingkat di panel /tx
    if (!strcmp(action, "mute", true))
    {
        if (AdminMod_DoMute(playerid, targetid, numParam, textParam, true))
        {
            AdminPanel_SendPlayers(playerid);
            AdminPanel_SendPlayerInfo(playerid, targetid, targetCharId);
        }
        return 1;
    }
    if (!strcmp(action, "unmute", true))
    {
        if (AdminMod_DoUnmute(playerid, targetid, textParam, true))
        {
            AdminPanel_SendPlayers(playerid);
            AdminPanel_SendPlayerInfo(playerid, targetid, targetCharId);
        }
        return 1;
    }
    if (!strcmp(action, "jail", true))
    {
        if (AdminMod_DoJail(playerid, targetid, numParam, textParam, true))
        {
            AdminPanel_SendPlayers(playerid);
            AdminPanel_SendPlayerInfo(playerid, targetid, targetCharId);
        }
        return 1;
    }
    if (!strcmp(action, "unjail", true))
    {
        if (AdminMod_DoUnjail(playerid, targetid, textParam, true))
        {
            AdminPanel_SendPlayers(playerid);
            AdminPanel_SendPlayerInfo(playerid, targetid, targetCharId);
        }
        return 1;
    }
    if (!strcmp(action, "ban", true))
    {
        if (!Admin_HasActionPerm(playerid, ACT_BAN_24H))
        {
            Admin_LogAuthDenied(playerid, "cef:ban", targetid);
            AdminPanel_SendFeedback(playerid, false, "Izin ban minimal Moderator (Level 2).");
            return 1;
        }
        if (!Admin_CanActOn(playerid, targetid, false))
        {
            Admin_LogHierarchyDenied(playerid, targetid, "ban");
            AdminPanel_SendFeedback(playerid, false, "Tidak dapat memblokir diri sendiri atau admin setara/lebih tinggi.");
            return 1;
        }
        if (numParam < 0 || numParam > 525600)
        {
            AdminPanel_SendFeedback(playerid, false, "Durasi ban tidak valid (0=Permanen atau 1..525600 menit).");
            return 1;
        }
        new E_ADMIN_ACTION:reqBanAct = ACT_BAN_24H;
        if (numParam == 0 || numParam > ADMIN_BAN_MAX_MIN_LV3)
        {
            reqBanAct = ACT_BAN_PERM;
        }
        else if (numParam > ADMIN_BAN_MAX_MIN_LV2)
        {
            reqBanAct = ACT_BAN_14D;
        }
        if (!Admin_HasActionPerm(playerid, reqBanAct))
        {
            Admin_LogAuthDenied(playerid, "cef:ban_duration", targetid);
            if (reqBanAct == ACT_BAN_PERM)
            {
                AdminPanel_SendFeedback(playerid, false, "Ban permanen atau > 14 hari khusus Head Admin (Level 4+).");
            }
            else
            {
                AdminPanel_SendFeedback(playerid, false, "Moderator (Lv 2) maks 24 jam. Senior Admin (Lv 3) maks 14 hari.");
            }
            return 1;
        }
        new cleanReason[ADMIN_REASON_MAX_LEN + 1];
        if (!Admin_ValidateReason(textParam, cleanReason, sizeof(cleanReason)))
        {
            AdminPanel_SendFeedback(playerid, false, "Alasan ban wajib diisi minimal 10 karakter.");
            return 1;
        }
        if (!Admin_CheckRateLimit(playerid, ADMIN_RL_BAN, "ban"))
        {
            AdminPanel_SendFeedback(playerid, false, "Tunggu 3 detik sebelum aksi ban berikutnya.");
            return 1;
        }
        if (gAdminActionNeedsDbCheck[reqBanAct])
        {
            if (Admin_BeginDbRoleVerify(playerid, reqBanAct, ADMIN_PEND_BAN, targetid, targetCharId, gPlayer[targetid][pUserId], numParam, cleanReason))
            {
                AdminPanel_SendFeedback(playerid, true, "Memverifikasi izin Head Admin di database sebelum ban permanen...");
            }
            else
            {
                AdminPanel_SendFeedback(playerid, false, "Gagal memulai verifikasi database.");
            }
            return 1;
        }
        Admin_ExecuteBanNow(playerid, targetid, gPlayer[targetid][pUserId], targetCharId, numParam, cleanReason);
        return 1;
    }

    // Aksi Item & Inventory terverifikasi (Give Item Lv 2+, Clear Inv Lv 3+, 100% atomik Inv_Admin*)
    if (!strcmp(action, "giveitem", true))
    {
        if (!Admin_HasActionPerm(playerid, ACT_ITEM_PANEL))
        {
            Admin_LogAuthDenied(playerid, "cef:giveitem", targetid);
            AdminPanel_SendFeedback(playerid, false, "Izin Give Item minimal Moderator (Level 2).");
            return 1;
        }
        if (!Admin_CanActOn(playerid, targetid, true))
        {
            Admin_LogHierarchyDenied(playerid, targetid, "giveitem");
            AdminPanel_SendFeedback(playerid, false, "Tidak dapat memberikan item ke admin dengan level setara atau lebih tinggi.");
            return 1;
        }
        new qty = 0, rawReason[ADMIN_REASON_MAX_LEN + 1];
        rawReason[0] = '\0';
        if (sscanf(textParam, "p<~>is[121]", qty, rawReason))
        {
            AdminPanel_SendFeedback(playerid, false, "Format parameter Give Item tidak valid (jumlah & alasan wajib diisi).");
            return 1;
        }
        new cleanReason[ADMIN_REASON_MAX_LEN + 1];
        if (!Admin_ValidateReason(rawReason, cleanReason, sizeof(cleanReason)))
        {
            AdminPanel_SendFeedback(playerid, false, "Alasan Give Item wajib diisi minimal 10 karakter (maksimal 120 karakter).");
            return 1;
        }
        if (!Admin_CheckRateLimit(playerid, ADMIN_RL_ACTION, "giveitem"))
        {
            AdminPanel_SendFeedback(playerid, false, "Terlalu cepat! Tunggu sesaat sebelum memberi item lagi.");
            return 1;
        }
        if (Inv_AdminGrantItem(playerid, targetid, numParam, qty, cleanReason, true))
        {
            AdminPanel_SendFeedback(playerid, true, "Memproses pemberian item atomik ke tas target...");
        }
        return 1;
    }

    if (!strcmp(action, "clearinv", true))
    {
        if (!Admin_HasActionPerm(playerid, ACT_CLEAR_INV))
        {
            Admin_LogAuthDenied(playerid, "cef:clearinv", targetid);
            AdminPanel_SendFeedback(playerid, false, "Izin Clear Inv minimal Senior Admin (Level 3).");
            return 1;
        }
        if (!Admin_CanActOn(playerid, targetid, true))
        {
            Admin_LogHierarchyDenied(playerid, targetid, "clearinv");
            AdminPanel_SendFeedback(playerid, false, "Tidak dapat mengosongkan tas admin dengan level setara atau lebih tinggi.");
            return 1;
        }
        new cleanReason[ADMIN_REASON_MAX_LEN + 1];
        if (!Admin_ValidateReason(textParam, cleanReason, sizeof(cleanReason)))
        {
            AdminPanel_SendFeedback(playerid, false, "Alasan Clear Inv wajib diisi minimal 10 karakter (maksimal 120 karakter).");
            return 1;
        }
        if (!Admin_CheckRateLimit(playerid, ADMIN_RL_HEAVY, "clearinv"))
        {
            AdminPanel_SendFeedback(playerid, false, "Tunggu 5 detik sebelum mengosongkan tas pemain lain.");
            return 1;
        }
        if (Inv_AdminClearInventory(playerid, targetid, cleanReason, true))
        {
            AdminPanel_SendFeedback(playerid, true, "Memproses pengosongan tas atomik...");
        }
        return 1;
    }

    // Aksi Set Faksi (Senior Admin Level 3+, terpadu dengan sistem faksi & audit_logs)
    if (!strcmp(action, "setfaction", true))
    {
        if (!Admin_HasActionPerm(playerid, ACT_SET_FACTION))
        {
            Admin_LogAuthDenied(playerid, "cef:setfaction", targetid);
            AdminPanel_SendFeedback(playerid, false, "Izin Set Faksi minimal Senior Admin (Level 3).");
            return 1;
        }
        if (!Admin_CanActOn(playerid, targetid, true))
        {
            Admin_LogHierarchyDenied(playerid, targetid, "setfaction");
            AdminPanel_SendFeedback(playerid, false, "Tidak dapat mengubah faksi admin dengan level setara atau lebih tinggi.");
            return 1;
        }
        new fid = numParam / 10;
        new rank = numParam % 10;
        if (fid < 0 || fid > 8)
        {
            AdminPanel_SendFeedback(playerid, false, "ID Faksi tidak valid (0=Warga hingga 8=Sindikat).");
            return 1;
        }
        if (fid == 0) rank = 0;
        else if (rank < 1 || rank > 6)
        {
            AdminPanel_SendFeedback(playerid, false, "Pangkat faksi harus antara Rank 1 hingga Rank 6.");
            return 1;
        }
        new cleanReason[ADMIN_REASON_MAX_LEN + 1];
        if (!Admin_ValidateReason(textParam, cleanReason, sizeof(cleanReason)))
        {
            AdminPanel_SendFeedback(playerid, false, "Alasan Set Faksi wajib diisi minimal 10 karakter (maksimal 120 karakter).");
            return 1;
        }
        if (!Admin_CheckRateLimit(playerid, ADMIN_RL_ACTION, "setfaction"))
        {
            AdminPanel_SendFeedback(playerid, false, "Terlalu cepat! Tunggu sesaat sebelum mengubah faksi lagi.");
            return 1;
        }
        if (!CallLocalFunction("FactionCore_SetMemberFactionPublic", "iii", targetid, fid, rank))
        {
            AdminPanel_SendFeedback(playerid, false, "Gagal menerapkan penugasan faksi pada pemain target.");
            return 1;
        }

        new tName[MAX_PLAYER_NAME + 1], summary[224], msg[144];
        Player_GetRpName(targetid, tName, sizeof(tName));
        format(summary, sizeof(summary), "Panel /tx setfaction %s -> faksi #%d rank %d (%s)", tName, fid, rank, cleanReason);
        Db_AuditLog("admin", "setfaction", gPlayer[playerid][pUserId], gPlayer[playerid][pCharId],
            gPlayer[targetid][pUserId], gPlayer[targetid][pCharId], summary);

        if (fid == 0)
        {
            format(msg, sizeof(msg), "%s dilepas dari faksi (menjadi Warga Sipil).", tName);
        }
        else
        {
            format(msg, sizeof(msg), "%s ditempatkan di Faksi #%d (Rank %d).", tName, fid, rank);
        }
        if (targetid != playerid)
        {
            Hud_Notify(targetid, "info", "Penugasan Faksi", msg, 4800);
        }
        AdminPanel_SendPlayers(playerid);
        AdminPanel_SendPlayerInfo(playerid, targetid, targetCharId);
        AdminPanel_SendFeedback(playerid, true, msg);
        return 1;
    }

    Admin_LogAuthDenied(playerid, "cef:unknown_action", targetid);
    AdminPanel_SendFeedback(playerid, false, "Aksi tidak dikenali atau belum diaktifkan.");
    return 1;
}

// =========================================================================
// 4B. Handler Event CEF Irisan 3 (IDs Lv 5, History, Notes, Unwarn, Bans, Logs)
// =========================================================================
public OnCefAdminReqPlayerIds(playerid, browserid, targetid, targetCharId)
{
    if (!AdminPanel_ValidateCefGate(playerid, browserid, ACT_VIEW_IDENTIFIERS, "cef:req_player_ids"))
    {
        return 1;
    }
    if (targetid < 0 || targetid >= MAX_PLAYERS || !IsPlayerConnected(targetid) || !gPlayer[targetid][pLoggedIn])
    {
        AdminPanel_SendFeedback(playerid, false, "Target tidak ditemukan atau sudah keluar.");
        return 1;
    }
    if (targetCharId <= 0 || gPlayer[targetid][pCharId] != targetCharId || gPlayer[targetid][pUserId] <= 0)
    {
        Admin_LogAuthDenied(playerid, "cef:ids_slot_mismatch", targetid);
        AdminPanel_SendFeedback(playerid, false, "Target berganti karakter/sesi; muat ulang daftar pemain.");
        return 1;
    }
    // Wajib re-check DB async users.role = 5 sebelum mengeksekusi AdminMod_ExecuteViewIdsNow (+ audit view_identifiers)
    Admin_BeginDbRoleVerify(playerid, ACT_VIEW_IDENTIFIERS, ADMIN_PEND_VIEW_IDS, targetid, targetCharId, gPlayer[targetid][pUserId], 0, "");
    return 1;
}

public OnCefAdminReqPlayerHistory(playerid, browserid, targetid, targetCharId)
{
    if (!AdminPanel_ValidateCefGate(playerid, browserid, ACT_VIEW_HISTORY, "cef:req_player_history"))
    {
        return 1;
    }
    if (targetid < 0 || targetid >= MAX_PLAYERS || !IsPlayerConnected(targetid) || !gPlayer[targetid][pLoggedIn])
    {
        AdminPanel_SendFeedback(playerid, false, "Target tidak lagi online.");
        return 1;
    }
    if (targetCharId <= 0 || gPlayer[targetid][pCharId] != targetCharId || gPlayer[targetid][pUserId] <= 0 || !Db_IsConnected())
    {
        AdminPanel_SendFeedback(playerid, false, "Target tidak valid atau database offline.");
        return 1;
    }

    new q[320];
    mysql_format(gDbHandle, q, sizeof(q),
        "SELECT id, admin_name, reason, active, IFNULL(revoked_by_name, '') AS revoked_by, " \
        "IFNULL(revoke_reason, '') AS revoke_reason, DATE_FORMAT(created_at, '%%d/%%m %%H:%%i') AS ts " \
        "FROM player_warns WHERE user_id = %d ORDER BY id DESC LIMIT 15",
        gPlayer[targetid][pUserId]);
    mysql_tquery(gDbHandle, q, "OnAdminHistoryWarnsLoaded", "iiiii",
        playerid, gAdminState[playerid][asSessionSeq], targetid, targetCharId, gPlayer[targetid][pUserId]);
    return 1;
}

public OnAdminHistoryWarnsLoaded(playerid, seq, targetid, targetCharId, targetUserId)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS || !IsPlayerConnected(playerid)
        || gAdminState[playerid][asSessionSeq] != seq || !gPlayer[playerid][pAdminPanelOpen])
    {
        return 1;
    }

    new rows = cache_num_rows();
    static warnsJson[2560];
    format(warnsJson, sizeof(warnsJson), "[");
    new item[448];
    for (new r = 0; r < rows && r < 15; r++)
    {
        new wid = 0, active = 0;
        new aname[25], rsn[161], revBy[25], revRsn[161], ts[20];
        new escAdmin[48], escRsn[192], escRevBy[48], escRevRsn[192], escTs[24];
        cache_get_value_name_int(r, "id", wid);
        cache_get_value_name(r, "admin_name", aname, sizeof(aname));
        cache_get_value_name(r, "reason", rsn, sizeof(rsn));
        cache_get_value_name_int(r, "active", active);
        cache_get_value_name(r, "revoked_by", revBy, sizeof(revBy));
        cache_get_value_name(r, "revoke_reason", revRsn, sizeof(revRsn));
        cache_get_value_name(r, "ts", ts, sizeof(ts));

        Admin_JsonEscape(aname, escAdmin, sizeof(escAdmin));
        Admin_JsonEscape(rsn, escRsn, sizeof(escRsn));
        Admin_JsonEscape(revBy, escRevBy, sizeof(escRevBy));
        Admin_JsonEscape(revRsn, escRevRsn, sizeof(escRevRsn));
        Admin_JsonEscape(ts, escTs, sizeof(escTs));

        format(item, sizeof(item),
            "%s{\"id\":%d,\"admin\":\"%s\",\"reason\":\"%s\",\"active\":%s,\"revokedBy\":\"%s\",\"revokeReason\":\"%s\",\"ts\":\"%s\"}",
            r > 0 ? "," : "", wid, escAdmin, escRsn, active ? "true" : "false", escRevBy, escRevRsn, escTs);
        if (strlen(warnsJson) + strlen(item) + 4 >= sizeof(warnsJson)) break;
        strcat(warnsJson, item, sizeof(warnsJson));
    }
    strcat(warnsJson, "]", sizeof(warnsJson));

    if (!Db_IsConnected()) return 1;
    // Riwayat ban milik target (TANPA IP/serial!)
    new q[384];
    mysql_format(gDbHandle, q, sizeof(q),
        "SELECT id, admin_name, reason, active, IFNULL(DATE_FORMAT(expires_at, '%%Y-%%m-%%d %%H:%%i'), 'Permanen') AS exp_str, " \
        "IFNULL(revoked_by_name, '') AS revoked_by, IFNULL(revoke_reason, '') AS revoke_reason, " \
        "DATE_FORMAT(created_at, '%%d/%%m %%H:%%i') AS ts FROM bans WHERE user_id = %d ORDER BY id DESC LIMIT 10",
        targetUserId);
    mysql_tquery(gDbHandle, q, "OnAdminHistoryBansLoaded", "iiiiis", playerid, seq, targetid, targetCharId, targetUserId, warnsJson);
    return 1;
}

public OnAdminHistoryBansLoaded(playerid, seq, targetid, targetCharId, targetUserId, const warnsJson[])
{
    if (playerid < 0 || playerid >= MAX_PLAYERS || !IsPlayerConnected(playerid)
        || gAdminState[playerid][asSessionSeq] != seq || !gPlayer[playerid][pAdminPanelOpen])
    {
        return 1;
    }

    new rows = cache_num_rows();
    static bansJson[2560], payload[6144];
    new item[448];
    format(bansJson, sizeof(bansJson), "[");
    for (new r = 0; r < rows && r < 10; r++)
    {
        new bid = 0, active = 0;
        new aname[25], rsn[161], expStr[24], revBy[25], revRsn[161], ts[20];
        new escAdmin[48], escRsn[192], escExp[32], escRevBy[48], escRevRsn[192], escTs[24];
        cache_get_value_name_int(r, "id", bid);
        cache_get_value_name(r, "admin_name", aname, sizeof(aname));
        cache_get_value_name(r, "reason", rsn, sizeof(rsn));
        cache_get_value_name_int(r, "active", active);
        cache_get_value_name(r, "exp_str", expStr, sizeof(expStr));
        cache_get_value_name(r, "revoked_by", revBy, sizeof(revBy));
        cache_get_value_name(r, "revoke_reason", revRsn, sizeof(revRsn));
        cache_get_value_name(r, "ts", ts, sizeof(ts));

        Admin_JsonEscape(aname, escAdmin, sizeof(escAdmin));
        Admin_JsonEscape(rsn, escRsn, sizeof(escRsn));
        Admin_JsonEscape(expStr, escExp, sizeof(escExp));
        Admin_JsonEscape(revBy, escRevBy, sizeof(escRevBy));
        Admin_JsonEscape(revRsn, escRevRsn, sizeof(escRevRsn));
        Admin_JsonEscape(ts, escTs, sizeof(escTs));

        format(item, sizeof(item),
            "%s{\"id\":%d,\"admin\":\"%s\",\"reason\":\"%s\",\"active\":%s,\"expires\":\"%s\",\"revokedBy\":\"%s\",\"revokeReason\":\"%s\",\"ts\":\"%s\"}",
            r > 0 ? "," : "", bid, escAdmin, escRsn, active ? "true" : "false", escExp, escRevBy, escRevRsn, escTs);
        if (strlen(bansJson) + strlen(item) + 4 >= sizeof(bansJson)) break;
        strcat(bansJson, item, sizeof(bansJson));
    }
    strcat(bansJson, "]", sizeof(bansJson));

    format(payload, sizeof(payload),
        "{\"targetId\":%d,\"targetCharId\":%d,\"userId\":%d,\"warns\":%s,\"bans\":%s}",
        targetid, targetCharId, targetUserId, warnsJson, bansJson);
    CEF_EmitEvent(playerid, BROWSER_ID_ADMIN, "admin:player_history", CEF_STR(payload));
    return 1;
}

public OnCefAdminNoteAction(playerid, browserid, const mode[], targetUserId, noteId, const text[])
{
    if (!AdminPanel_ValidateCefGate(playerid, browserid, ACT_NOTES_VIEW_ADD, "cef:note_action"))
    {
        return 1;
    }
    if (!Db_IsConnected() || targetUserId <= 0)
    {
        AdminPanel_SendFeedback(playerid, false, "Target akun tidak valid atau database offline.");
        return 1;
    }

    if (!strcmp(mode, "add", true))
    {
        new cleanNote[ADMIN_NOTE_MAX_LEN + 1];
        if (!Admin_SanitizeText(text, cleanNote, sizeof(cleanNote), ADMIN_NOTE_MIN_LEN, ADMIN_NOTE_MAX_LEN))
        {
            AdminPanel_SendFeedback(playerid, false, "Catatan pemain harus 5 hingga 250 karakter.");
            return 1;
        }
        if (!Admin_CheckRateLimit(playerid, ADMIN_RL_ACTION, "note_add"))
        {
            AdminPanel_SendFeedback(playerid, false, "Terlalu cepat! Tunggu sesaat.");
            return 1;
        }

        new authorName[MAX_PLAYER_NAME + 1], summary[224];
        static q[768];
        Player_GetRpName(playerid, authorName, sizeof(authorName));
        mysql_format(gDbHandle, q, sizeof(q),
            "INSERT INTO player_notes (user_id, author_user_id, author_name, note, active) " \
            "VALUES (%d, NULLIF(%d, 0), '%e', '%e', 1)",
            targetUserId, gPlayer[playerid][pUserId], authorName, cleanNote);
        mysql_tquery(gDbHandle, q);

        format(summary, sizeof(summary), "Tambah catatan pada user#%d oleh %s", targetUserId, authorName);
        Db_AuditLog("admin", "note_add", gPlayer[playerid][pUserId], gPlayer[playerid][pCharId], targetUserId, 0, summary);
        AdminPanel_SendFeedback(playerid, true, "Catatan pemain berhasil disimpan.");
        AdminPanel_QueryPlayerNotes(playerid, -1, 0, targetUserId);
        return 1;
    }

    if (!strcmp(mode, "revoke", true))
    {
        if (!Admin_HasActionPerm(playerid, ACT_AHIDE_STAFF))
        {
            Admin_LogAuthDenied(playerid, "cef:note_revoke");
            AdminPanel_SendFeedback(playerid, false, "Mengarsipkan Player Notes membutuhkan Senior Admin (Level 3+).");
            return 1;
        }
        if (noteId <= 0)
        {
            AdminPanel_SendFeedback(playerid, false, "ID catatan tidak valid.");
            return 1;
        }
        new cleanReason[ADMIN_REASON_MAX_LEN + 1];
        if (!Admin_ValidateReason(text, cleanReason, sizeof(cleanReason)))
        {
            AdminPanel_SendFeedback(playerid, false, "Alasan arsip catatan wajib diisi minimal 10 karakter.");
            return 1;
        }
        if (!Admin_CheckRateLimit(playerid, ADMIN_RL_ACTION, "note_revoke"))
        {
            AdminPanel_SendFeedback(playerid, false, "Terlalu cepat! Tunggu sesaat.");
            return 1;
        }

        new adminName[MAX_PLAYER_NAME + 1], q[512], summary[224];
        Player_GetRpName(playerid, adminName, sizeof(adminName));
        // Soft-revoke UPDATE (0 DELETE)
        mysql_format(gDbHandle, q, sizeof(q),
            "UPDATE player_notes SET active = 0, revoked_at = NOW(), revoked_by_user_id = NULLIF(%d, 0), " \
            "revoked_by_name = '%e', revoke_reason = '%e' WHERE id = %d AND user_id = %d AND active = 1",
            gPlayer[playerid][pUserId], adminName, cleanReason, noteId, targetUserId);
        mysql_tquery(gDbHandle, q);

        format(summary, sizeof(summary), "Arsip note#%d user#%d oleh %s — Alasan: %s", noteId, targetUserId, adminName, cleanReason);
        Db_AuditLog("admin", "note_revoke", gPlayer[playerid][pUserId], gPlayer[playerid][pCharId], targetUserId, 0, summary);
        AdminPanel_SendFeedback(playerid, true, "Catatan pemain berhasil diarsipkan (soft-revoke).");
        AdminPanel_QueryPlayerNotes(playerid, -1, 0, targetUserId);
        return 1;
    }

    AdminPanel_SendFeedback(playerid, false, "Mode note_action tidak dikenali.");
    return 1;
}

public OnCefAdminUnwarn(playerid, browserid, warnId, const rawReason[])
{
    if (!AdminPanel_ValidateCefGate(playerid, browserid, ACT_UNWARN, "cef:unwarn"))
    {
        return 1;
    }
    AdminMod_BeginUnwarn(playerid, warnId, rawReason, true);
    return 1;
}

public OnCefAdminReqBans(playerid, browserid, const filterMode[], const search[], page)
{
    if (!AdminPanel_ValidateCefGate(playerid, browserid, ACT_VIEW_BANS, "cef:req_bans"))
    {
        return 1;
    }
    if (!Db_IsConnected())
    {
        CEF_EmitEvent(playerid, BROWSER_ID_ADMIN, "admin:bans", CEF_STR("{\"page\":1,\"rows\":[]}"));
        return 1;
    }

    new now = GetTickCount();
    if (gAdminState[playerid][asLastQueryTick] != 0 && (now - gAdminState[playerid][asLastQueryTick]) < 500)
    {
        return 1;
    }
    gAdminState[playerid][asLastQueryTick] = now;

    new pNum = (page < 1) ? 1 : ((page > 500) ? 500 : page);
    new offset = (pNum - 1) * 15;
    new activeFilter = -1;
    if (!strcmp(filterMode, "active", true)) activeFilter = 1;
    else if (!strcmp(filterMode, "revoked", true)) activeFilter = 0;

    new cleanSearch[49];
    cleanSearch[0] = '\0';
    Admin_SanitizeText(search, cleanSearch, sizeof(cleanSearch), 0, 48);

    // 100% %d & %e (nol %s)
    static q[1024];
    mysql_format(gDbHandle, q, sizeof(q),
        "SELECT id, IFNULL(user_id, 0) AS uid, username, IFNULL(ip, '') AS ip, admin_name, reason, active, " \
        "IFNULL(DATE_FORMAT(expires_at, '%%Y-%%m-%%d %%H:%%i'), 'Permanen') AS exp_str, " \
        "IFNULL(revoked_by_name, '') AS revoked_by, IFNULL(revoke_reason, '') AS revoke_reason, " \
        "DATE_FORMAT(created_at, '%%d/%%m %%H:%%i') AS ts FROM bans " \
        "WHERE (%d = -1 OR active = %d) AND ('%e' = '' OR username LIKE CONCAT('%%', '%e', '%%') OR admin_name LIKE CONCAT('%%', '%e', '%%') OR reason LIKE CONCAT('%%', '%e', '%%')) " \
        "ORDER BY id DESC LIMIT 15 OFFSET %d",
        activeFilter, activeFilter, cleanSearch, cleanSearch, cleanSearch, cleanSearch, offset);
    mysql_tquery(gDbHandle, q, "OnAdminBansListLoaded", "iii", playerid, gAdminState[playerid][asSessionSeq], pNum);
    return 1;
}

public OnAdminBansListLoaded(playerid, seq, page)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS || !IsPlayerConnected(playerid)
        || gAdminState[playerid][asSessionSeq] != seq || !gPlayer[playerid][pAdminPanelOpen])
    {
        return 1;
    }

    new bool:canSeeIp = Admin_HasActionPerm(playerid, ACT_VIEW_IDENTIFIERS);
    new rows = cache_num_rows();
    static json[6144];
    new item[512];
    format(json, sizeof(json), "{\"page\":%d,\"hasMore\":%s,\"rows\":[", page, (rows >= 15) ? "true" : "false");

    for (new r = 0; r < rows && r < 15; r++)
    {
        new bid = 0, uid = 0, active = 0;
        new uname[25], ip[46], aname[25], rsn[161], expStr[24], revBy[25], revRsn[161], ts[20];
        new escUser[48], escIp[64], escAdmin[48], escRsn[192], escExp[32], escRevBy[48], escRevRsn[192], escTs[24];
        cache_get_value_name_int(r, "id", bid);
        cache_get_value_name_int(r, "uid", uid);
        cache_get_value_name(r, "username", uname, sizeof(uname));
        cache_get_value_name(r, "ip", ip, sizeof(ip));
        cache_get_value_name(r, "admin_name", aname, sizeof(aname));
        cache_get_value_name(r, "reason", rsn, sizeof(rsn));
        cache_get_value_name_int(r, "active", active);
        cache_get_value_name(r, "exp_str", expStr, sizeof(expStr));
        cache_get_value_name(r, "revoked_by", revBy, sizeof(revBy));
        cache_get_value_name(r, "revoke_reason", revRsn, sizeof(revRsn));
        cache_get_value_name(r, "ts", ts, sizeof(ts));

        Admin_JsonEscape(uname, escUser, sizeof(escUser));
        if (canSeeIp && ip[0] != '\0') Admin_JsonEscape(ip, escIp, sizeof(escIp));
        else escIp[0] = '\0';
        Admin_JsonEscape(aname, escAdmin, sizeof(escAdmin));
        Admin_JsonEscape(rsn, escRsn, sizeof(escRsn));
        Admin_JsonEscape(expStr, escExp, sizeof(escExp));
        Admin_JsonEscape(revBy, escRevBy, sizeof(escRevBy));
        Admin_JsonEscape(revRsn, escRevRsn, sizeof(escRevRsn));
        Admin_JsonEscape(ts, escTs, sizeof(escTs));

        // Kebijakan privasi: ip dikosongkan/null bagi staf Lv < 5
        format(item, sizeof(item),
            "%s{\"id\":%d,\"userId\":%d,\"username\":\"%s\",\"ip\":%s%s%s,\"admin\":\"%s\",\"reason\":\"%s\"," \
            "\"active\":%s,\"expires\":\"%s\",\"revokedBy\":\"%s\",\"revokeReason\":\"%s\",\"ts\":\"%s\"}",
            r > 0 ? "," : "", bid, uid, escUser,
            escIp[0] != '\0' ? "\"" : "", escIp[0] != '\0' ? escIp : "null", escIp[0] != '\0' ? "\"" : "",
            escAdmin, escRsn, active ? "true" : "false", escExp, escRevBy, escRevRsn, escTs);
        if (strlen(json) + strlen(item) + 8 >= sizeof(json)) break;
        strcat(json, item, sizeof(json));
    }
    strcat(json, "]}", sizeof(json));
    CEF_EmitEvent(playerid, BROWSER_ID_ADMIN, "admin:bans", CEF_STR(json));
    return 1;
}

public OnCefAdminUnban(playerid, browserid, banId, const rawReason[])
{
    if (!AdminPanel_ValidateCefGate(playerid, browserid, ACT_UNBAN_OWN, "cef:unban"))
    {
        return 1;
    }
    AdminMod_BeginUnbanById(playerid, banId, rawReason, true);
    return 1;
}

public OnCefAdminReqLogs(playerid, browserid, const category[], const actionFilter[], const search[], page)
{
    if (!AdminPanel_ValidateCefGate(playerid, browserid, ACT_VIEW_LOGS, "cef:req_logs"))
    {
        return 1;
    }
    if (!Db_IsConnected())
    {
        CEF_EmitEvent(playerid, BROWSER_ID_ADMIN, "admin:logs", CEF_STR("{\"page\":1,\"rows\":[]}"));
        return 1;
    }

    new now = GetTickCount();
    if (gAdminState[playerid][asLastQueryTick] != 0 && (now - gAdminState[playerid][asLastQueryTick]) < 500)
    {
        return 1;
    }
    gAdminState[playerid][asLastQueryTick] = now;

    new bool:canSec = Admin_HasActionPerm(playerid, ACT_VIEW_SEC_LOGS);
    new catFilter[20];
    catFilter[0] = '\0';
    if (!strcmp(category, "admin", true)) format(catFilter, sizeof(catFilter), "admin");
    else if (!strcmp(category, "economy", true)) format(catFilter, sizeof(catFilter), "economy");
    else if (!strcmp(category, "auth", true)) format(catFilter, sizeof(catFilter), "auth");
    else if (!strcmp(category, "char", true)) format(catFilter, sizeof(catFilter), "char");
    else if (!strcmp(category, "admin_sec", true))
    {
        if (!canSec)
        {
            Admin_LogAuthDenied(playerid, "cef:req_sec_logs");
            AdminPanel_SendFeedback(playerid, false, "Log keamanan (admin_sec) khusus Head Admin (Level 4+).");
            return 1;
        }
        format(catFilter, sizeof(catFilter), "admin_sec");
    }

    new cleanAct[33], cleanSearch[49];
    cleanAct[0] = '\0';
    cleanSearch[0] = '\0';
    Admin_SanitizeText(actionFilter, cleanAct, sizeof(cleanAct), 0, 32);
    Admin_SanitizeText(search, cleanSearch, sizeof(cleanSearch), 0, 48);

    new pNum = (page < 1) ? 1 : ((page > 500) ? 500 : page);
    new offset = (pNum - 1) * 20;

    // 100% %d & %e (nol %s)
    static q[1024];
    mysql_format(gDbHandle, q, sizeof(q),
        "SELECT id, category, action, IFNULL(actor_user_id, 0) AS actor_uid, IFNULL(target_user_id, 0) AS target_uid, " \
        "summary, DATE_FORMAT(created_at, '%%d/%%m %%H:%%i') AS ts FROM audit_logs " \
        "WHERE (%d = 1 OR category <> 'admin_sec') AND ('%e' = '' OR category = '%e') " \
        "AND ('%e' = '' OR action LIKE CONCAT('%%', '%e', '%%')) " \
        "AND ('%e' = '' OR summary LIKE CONCAT('%%', '%e', '%%')) " \
        "ORDER BY id DESC LIMIT 20 OFFSET %d",
        canSec ? 1 : 0, catFilter, catFilter, cleanAct, cleanAct, cleanSearch, cleanSearch, offset);
    mysql_tquery(gDbHandle, q, "OnAdminLogsListLoaded", "iii", playerid, gAdminState[playerid][asSessionSeq], pNum);
    return 1;
}

public OnAdminLogsListLoaded(playerid, seq, page)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS || !IsPlayerConnected(playerid)
        || gAdminState[playerid][asSessionSeq] != seq || !gPlayer[playerid][pAdminPanelOpen])
    {
        return 1;
    }

    new rows = cache_num_rows();
    static json[6144];
    new item[384];
    format(json, sizeof(json), "{\"page\":%d,\"hasMore\":%s,\"rows\":[", page, (rows >= 20) ? "true" : "false");

    for (new r = 0; r < rows && r < 20; r++)
    {
        new lid = 0, actorUid = 0, targetUid = 0;
        new cat[25], act[49], sum[256], ts[20];
        new escCat[40], escAct[64], escSum[256], escTs[24];
        cache_get_value_name_int(r, "id", lid);
        cache_get_value_name(r, "category", cat, sizeof(cat));
        cache_get_value_name(r, "action", act, sizeof(act));
        cache_get_value_name_int(r, "actor_uid", actorUid);
        cache_get_value_name_int(r, "target_uid", targetUid);
        cache_get_value_name(r, "summary", sum, sizeof(sum));
        cache_get_value_name(r, "ts", ts, sizeof(ts));

        Admin_JsonEscape(cat, escCat, sizeof(escCat));
        Admin_JsonEscape(act, escAct, sizeof(escAct));
        Admin_JsonEscape(sum, escSum, sizeof(escSum));
        Admin_JsonEscape(ts, escTs, sizeof(escTs));

        format(item, sizeof(item),
            "%s{\"id\":%d,\"category\":\"%s\",\"action\":\"%s\",\"actorUid\":%d,\"targetUid\":%d,\"summary\":\"%s\",\"ts\":\"%s\"}",
            r > 0 ? "," : "", lid, escCat, escAct, actorUid, targetUid, escSum, escTs);
        if (strlen(json) + strlen(item) + 8 >= sizeof(json)) break;
        strcat(json, item, sizeof(json));
    }
    strcat(json, "]}", sizeof(json));
    CEF_EmitEvent(playerid, BROWSER_ID_ADMIN, "admin:logs", CEF_STR(json));
    return 1;
}

// =========================================================================
// 4C. Handler Event CEF Irisan 4 (Tab Main & Tab Pengumuman)
// =========================================================================
public OnCefAdminMainAction(playerid, browserid, const action[], const paramStr[])
{
    if (!AdminPanel_ValidateCefGate(playerid, browserid, ACT_OPEN_PANEL, "cef:main_action"))
    {
        return 1;
    }

    if (!strcmp(action, "mode_normal", true))
    {
        if (AdminNoClip_IsActive(playerid))
        {
            AdminNoClip_Stop(playerid, false, "[NOCLIP] Mode NoClip dimatikan (Mode Normal).", false);
        }
        AdminWorld_SetGodMode(playerid, false, true);
        return 1;
    }
    if (!strcmp(action, "mode_god", true))
    {
        AdminWorld_SetGodMode(playerid, true, true);
        return 1;
    }
    if (!strcmp(action, "mode_noclip", true))
    {
        if (AdminNoClip_IsActive(playerid))
        {
            AdminNoClip_Stop(playerid, false, "[NOCLIP] Mode NoClip dimatikan; mendarat di lokasi kamera.", false);
            AdminPanel_SendFeedback(playerid, true, "Mode NoClip dimatikan.");
        }
        else
        {
            AdminNoClip_Start(playerid, true);
        }
        return 1;
    }
    if (!strcmp(action, "toggle_hide", true))
    {
        AdminTools_ToggleHide(playerid, true);
        return 1;
    }
    if (!strcmp(action, "tp_waypoint_toggle", true))
    {
        AdminWorld_ToggleWaypoint(playerid, true);
        return 1;
    }
    if (!strcmp(action, "tp_back", true))
    {
        AdminWorld_TeleportBack(playerid, true);
        return 1;
    }
    if (!strcmp(action, "tp_coords", true))
    {
        new Float:x, Float:y, Float:z, interior = 0, vw = 0;
        if (sscanf(paramStr, "p<~>fffI(0)I(0)", x, y, z, interior, vw))
        {
            AdminPanel_SendFeedback(playerid, false, "Format koordinat tidak valid (X, Y, Z wajib angka).");
            return 1;
        }
        AdminWorld_TeleportCoords(playerid, x, y, z, interior, vw, true);
        return 1;
    }
    if (!strcmp(action, "veh_fix", true))
    {
        AdminWorld_VehicleFix(playerid, true);
        return 1;
    }
    if (!strcmp(action, "veh_delete", true))
    {
        AdminWorld_VehicleDelete(playerid, true);
        return 1;
    }
    if (!strcmp(action, "veh_spawn", true))
    {
        new modelId = 0, c1 = 1, c2 = 1;
        if (sscanf(paramStr, "p<~>dI(1)I(1)", modelId, c1, c2))
        {
            AdminPanel_SendFeedback(playerid, false, "Masukkan ID model kendaraan 400..611 (contoh: 560 untuk Sultan).");
            return 1;
        }
        AdminWorld_VehicleSpawn(playerid, modelId, c1, c2, true);
        return 1;
    }
    if (!strcmp(action, "heal_self", true))
    {
        AdminWorld_HealSelf(playerid, true);
        return 1;
    }
    if (!strcmp(action, "heal_all", true))
    {
        AdminWorld_RequestHealAll(playerid, paramStr, true);
        return 1;
    }
    if (!strcmp(action, "clear_area", true))
    {
        new Float:radius = 30.0, rawReason[ADMIN_REASON_MAX_LEN + 1];
        if (sscanf(paramStr, "p<~>fs[121]", radius, rawReason))
        {
            AdminPanel_SendFeedback(playerid, false, "Parameter Clear Area (radius & alasan min 10 kar) tidak valid.");
            return 1;
        }
        AdminWorld_ClearArea(playerid, radius, rawReason, true);
        return 1;
    }
    if (!strcmp(action, "toggle_ids", true))
    {
        AdminWorld_TogglePlayerIds(playerid, true);
        return 1;
    }
    if (!strcmp(action, "req_coords", true))
    {
        AdminWorld_SendCoords(playerid);
        return 1;
    }
    if (!strcmp(action, "toggle_duty", true))
    {
        OnCefAdminToggleDuty(playerid, browserid);
        return 1;
    }

    Admin_LogAuthDenied(playerid, "cef:unknown_main_action");
    AdminPanel_SendFeedback(playerid, false, "Aksi Tab Main tidak dikenali.");
    return 1;
}

public OnCefAdminAnnounce(playerid, browserid, const kind[], const message[])
{
    if (!AdminPanel_ValidateCefGate(playerid, browserid, ACT_ANNOUNCE, "cef:announce"))
    {
        return 1;
    }
    AdminWorld_SendAnnouncement(playerid, kind, message, true);
    return 1;
}

public OnCefAdminReqAnnouncements(playerid, browserid)
{
    if (!AdminPanel_ValidateCefGate(playerid, browserid, ACT_ANNOUNCE, "cef:req_announcements"))
    {
        return 1;
    }
    AdminWorld_QueryAnnouncements(playerid);
    return 1;
}

public OnCefAdminReqReports(playerid, browserid, const filterKind[], const filterStatus[], page)
{
    if (!AdminPanel_ValidateCefGate(playerid, browserid, ACT_REPORTS_HANDLE, "cef:req_reports"))
    {
        return 1;
    }
    AdminReports_QueryPanelList(playerid, filterKind, filterStatus, page);
    return 1;
}

public OnCefAdminReportAction(playerid, browserid, const action[], ticketId, const note[])
{
    if (!AdminPanel_ValidateCefGate(playerid, browserid, ACT_REPORTS_HANDLE, "cef:report_action"))
    {
        return 1;
    }
    AdminReports_HandlePanelAction(playerid, action, ticketId, note);
    return 1;
}

public OnCefAdminReqReportMsgs(playerid, browserid, ticketId)
{
    if (!AdminPanel_ValidateCefGate(playerid, browserid, ACT_REPORTS_HANDLE, "cef:req_report_msgs"))
    {
        return 1;
    }
    AdminReports_QueryMessagesForAdmin(playerid, ticketId);
    return 1;
}

public OnCefAdminReportSendMsg(playerid, browserid, ticketId, const rawMsg[])
{
    if (!AdminPanel_ValidateCefGate(playerid, browserid, ACT_REPORTS_HANDLE, "cef:report_send_msg"))
    {
        return 1;
    }
    AdminReports_SendAdminMessage(playerid, ticketId, rawMsg);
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
        Hud_Notify(playerid, "error", "Spectate", "Anda harus masuk ke karakter terlebih dahulu.", 3500);
        return 1;
    }
    if (!Admin_HasActionPerm(playerid, ACT_SPECTATE))
    {
        Admin_LogAuthDenied(playerid, "cmd:spec");
        Hud_Notify(playerid, "error", "Spectate", "Anda tidak memiliki izin spectate (min. Helper / Level 1).", 4000);
        return 1;
    }

    new token[32];
    if (sscanf(params, "s[32]", token))
    {
        if (Admin_IsSpectating(playerid))
        {
            Admin_StopSpectate(playerid, "Mode spectate dihentikan; posisi Anda dipulihkan.", false);
            return 1;
        }
        Hud_Notify(playerid, "info", "Penggunaan", "/spec [id/nama | off]", 3500);
        return 1;
    }

    if (!strcmp(token, "off", true) || !strcmp(token, "stop", true))
    {
        if (!Admin_IsSpectating(playerid))
        {
            Hud_Notify(playerid, "info", "Spectate", "Anda tidak sedang dalam mode spectate.", 3500);
            return 1;
        }
        Admin_StopSpectate(playerid, "Mode spectate dihentikan; posisi Anda dipulihkan.", false);
        return 1;
    }

    new targetid;
    if (sscanf(params, "u", targetid))
    {
        Hud_Notify(playerid, "info", "Penggunaan", "/spec [id/nama | off]", 3500);
        return 1;
    }
    Admin_StartSpectate(playerid, targetid);
    return 1;
}

CMD:freeze(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn])
    {
        Hud_Notify(playerid, "error", "Freeze", "Anda harus masuk ke karakter terlebih dahulu.", 3500);
        return 1;
    }
    new targetid, rawReason[ADMIN_REASON_MAX_LEN + 1];
    rawReason[0] = '\0';
    if (sscanf(params, "uS()[121]", targetid, rawReason))
    {
        Hud_Notify(playerid, "info", "Penggunaan", "/freeze [id/nama] (opsional alasan)", 3500);
        return 1;
    }
    Admin_DoFreeze(playerid, targetid, true, rawReason, false);
    return 1;
}

CMD:unfreeze(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn])
    {
        Hud_Notify(playerid, "error", "Unfreeze", "Anda harus masuk ke karakter terlebih dahulu.", 3500);
        return 1;
    }
    new targetid;
    if (sscanf(params, "u", targetid))
    {
        Hud_Notify(playerid, "info", "Penggunaan", "/unfreeze [id/nama]", 3500);
        return 1;
    }
    Admin_DoFreeze(playerid, targetid, false, "", false);
    return 1;
}

CMD:warn(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn])
    {
        Hud_Notify(playerid, "error", "Warn", "Anda harus masuk ke karakter terlebih dahulu.", 3500);
        return 1;
    }
    new targetid, rawReason[ADMIN_REASON_MAX_LEN + 1];
    if (sscanf(params, "us[121]", targetid, rawReason))
    {
        Hud_Notify(playerid, "info", "Penggunaan", "/warn [id/nama] [alasan min 10 karakter]", 4000);
        return 1;
    }
    Admin_DoWarn(playerid, targetid, rawReason, false);
    return 1;
}
