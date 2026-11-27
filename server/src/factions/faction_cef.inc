#if defined _SRC_FACTIONS_CEF_INC
    #endinput
#endif
#define _SRC_FACTIONS_CEF_INC

// Jembatan CEF Panel Faksi (/faksi — BROWSER_ID_FACTION = 1012)
// Seluruh payload JSON dijaga ketat < 2800 byte (aman terhadap batas 4096 byte omp-cef v1.4.1).

forward OnCefFactionUiReady(playerid, browserid);
forward OnCefFactionClose(playerid, browserid);
forward OnCefFactionToggleDuty(playerid, browserid);
forward OnCefFactionVaultAction(playerid, browserid, const actionStr[], amount);
forward OnCefFactionMemberAction(playerid, browserid, const actionStr[], targetPid);
forward OnCefFactionGps(playerid, browserid, targetCode);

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
        Hud_Notify(playerid, "info", "Panel Faksi", "Anda belum tergabung di faksi mana pun. Hubungi pimpinan faksi atau staf (/setfaction).", 4500);
        return false;
    }

    FactionCef_CloseCompetingModals(playerid);
    if (gPlayer[playerid][pFactionUiOpen])
    {
        Faction_SendUiState(playerid);
        return true;
    }
    return (CefBridge_OpenFaction(playerid) != 0);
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

public Faction_SendUiState(playerid)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS || !IsPlayerConnected(playerid) || !gPlayer[playerid][pFactionUiOpen]) return 0;
    new fid = gPlayer[playerid][pFactionId];
    if (fid < 1 || fid > FACTION_MAX_ID || !gFactions[fid][fdActive])
    {
        CefBridge_CloseFaction(playerid);
        return 0;
    }

    new escName[80], escTag[24], escColor[24], rankName[32], escRank[48];
    FactionCef_EscapeJson(gFactions[fid][fdName], escName, sizeof(escName));
    FactionCef_EscapeJson(gFactions[fid][fdTag], escTag, sizeof(escTag));
    FactionCef_EscapeJson(gFactions[fid][fdColorHex], escColor, sizeof(escColor));
    Faction_GetRankName(fid, gPlayer[playerid][pFactionRank], rankName, sizeof(rankName));
    FactionCef_EscapeJson(rankName, escRank, sizeof(escRank));

    // Daftar anggota online (maks 16 agar payload < 2,5 KB)
    static membersJson[1792];
    membersJson[0] = '\0';
    strcat(membersJson, "[", sizeof(membersJson));
    new bool:firstM = true;
    new shown = 0;
    new mRow[144], pName[MAX_PLAYER_NAME + 1], escPName[48], mRank[32], escMRank[48];
    for (new idx = 0; idx < gConnectedCount && shown < 16; idx++)
    {
        new p = gConnectedPlayers[idx];
        if (!IsPlayerConnected(p) || !gPlayer[p][pLoggedIn] || gPlayer[p][pFactionId] != fid) continue;
        Player_GetRpName(p, pName, sizeof(pName));
        FactionCef_EscapeJson(pName, escPName, sizeof(escPName));
        Faction_GetRankName(fid, gPlayer[p][pFactionRank], mRank, sizeof(mRank));
        FactionCef_EscapeJson(mRank, escMRank, sizeof(escMRank));
        format(mRow, sizeof(mRow), "%s{\"pid\":%d,\"name\":\"%s\",\"rank\":%d,\"rankName\":\"%s\",\"duty\":%s}",
            firstM ? "" : ",", p, escPName, gPlayer[p][pFactionRank], escMRank, gFactionPlayer[p][fpDuty] ? "true" : "false");
        strcat(membersJson, mRow, sizeof(membersJson));
        firstM = false;
        shown++;
    }
    strcat(membersJson, "]", sizeof(membersJson));

    static payload[2816];
    format(payload, sizeof(payload),
        "{\"factionId\":%d,\"name\":\"%s\",\"tag\":\"%s\",\"color\":\"%s\",\"vault\":%d," \
        "\"selfPid\":%d,\"rank\":%d,\"rankName\":\"%s\",\"duty\":%s,\"canManage\":%s," \
        "\"cash\":%d,\"bank\":%d,\"onlineTotal\":%d,\"onlineDuty\":%d,\"members\":%s}",
        fid, escName, escTag, escColor, gFactions[fid][fdVaultBalance],
        playerid, gPlayer[playerid][pFactionRank], escRank,
        gFactionPlayer[playerid][fpDuty] ? "true" : "false",
        (gPlayer[playerid][pFactionRank] >= FACTION_LEADER_RANK) ? "true" : "false",
        gPlayer[playerid][pCash], gPlayer[playerid][pBank],
        Faction_CountOnline(fid, false), Faction_CountOnline(fid, true),
        membersJson
    );
    CEF_EmitEvent(playerid, BROWSER_ID_FACTION, "faction:state", CEF_STR(payload));
    return 1;
}

static stock bool:FactionCef_RateLimitOk(playerid)
{
    new now = GetTickCount();
    if (now - gFactionPlayer[playerid][fpLastActionTick] < 700)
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
    if (!FactionCef_RateLimitOk(playerid)) return 1;
    FactionCore_ToggleDuty(playerid, true);
    return 1;
}

public OnCefFactionVaultAction(playerid, browserid, const actionStr[], amount)
{
    if (browserid != BROWSER_ID_FACTION || !gPlayer[playerid][pLoggedIn] || !gPlayer[playerid][pFactionUiOpen]) return 1;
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
        default: return 1;
    }
    SetPlayerCheckpoint(playerid, x, y, z, 4.5);
    new msg[112];
    format(msg, sizeof(msg), "GPS diarahkan ke %s. Ikuti penanda merah di radar.", label);
    Faction_SendUiFeedback(playerid, true, msg);
    Hud_Notify(playerid, "info", "GPS Faksi", msg, 4200);
    return 1;
}
