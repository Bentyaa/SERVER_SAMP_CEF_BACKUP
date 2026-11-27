#if defined _SRC_FACTIONS_SYSTEM_INC
    #endinput
#endif
#define _SRC_FACTIONS_SYSTEM_INC

// Koordinator Sistem Faksi (8 Faksi + Brankas Terpadu + Panel CEF) & Kriminal (Langkah 4 / Fase M6)
// Invarian: 0 SendClientMessage, 0 %s SQL, 0 mysql_query sinkron, 0 gettime() DB, uang via Econ_*.

#include "factions/faction_config.inc"
#include "factions/faction_core.inc"
#include "factions/faction_services.inc"
#include "factions/faction_crime.inc"
#include "factions/faction_cef.inc"

stock Faction_InitAll()
{
    FactionCore_InitHandles();
    Crime_InitHandles();
    for (new i = 0; i < MAX_PLAYERS; i++)
    {
        gFactionPlayer[i][fpCrimeTimer] = -1;
        FactionCore_ResetPlayer(i);
    }
    FactionCore_LoadFromDb();
    Crime_LoadAllFromDb();
}

stock Faction_DestroyAll()
{
    FactionCore_DestroyAll();
    Crime_DestroyAll();
}

stock Faction_OnPlayerConnect(playerid)
{
    FactionCore_ResetPlayer(playerid);
}

stock Faction_OnPlayerDisconnect(playerid)
{
    FactionCore_OnDisconnectDutyLog(playerid);
    CefBridge_CloseFaction(playerid);
    FactionCore_ResetPlayer(playerid);
}

stock Faction_OnPlayerSpawn(playerid)
{
    if (gFactionPlayer[playerid][fpIcJailed] && gFactionPlayer[playerid][fpIcJailRemSec] > 0)
    {
        FactionSvc_ApplyIcJailPos(playerid);
        new jMsg[160];
        format(jMsg, sizeof(jMsg), "Anda masih menjalani tahanan Penjara Federal (sisa %d menit %d detik). Alasan: %s",
            gFactionPlayer[playerid][fpIcJailRemSec] / 60, gFactionPlayer[playerid][fpIcJailRemSec] % 60,
            gFactionPlayer[playerid][fpIcJailReason]);
        Hud_Notify(playerid, "warning", "Penjara Federal", jMsg, 5500);
    }
}

forward Faction_ApplyLoadedIcJail(playerid, remSec, const reason[]);
public Faction_ApplyLoadedIcJail(playerid, remSec, const reason[])
{
    if (playerid < 0 || playerid >= MAX_PLAYERS || !IsPlayerConnected(playerid)) return 0;
    if (remSec > 0)
    {
        gFactionPlayer[playerid][fpIcJailed] = true;
        gFactionPlayer[playerid][fpIcJailRemSec] = remSec;
        format(gFactionPlayer[playerid][fpIcJailReason], 161, "%s", reason);
    }
    else
    {
        gFactionPlayer[playerid][fpIcJailed] = false;
        gFactionPlayer[playerid][fpIcJailRemSec] = 0;
        gFactionPlayer[playerid][fpIcJailReason][0] = '\0';
    }
    return 1;
}

stock Faction_OnPlayerDeath(playerid)
{
    CefBridge_CloseFaction(playerid);
    if (gFactionPlayer[playerid][fpCrimeTimer] != -1)
    {
        KillTimer(gFactionPlayer[playerid][fpCrimeTimer]);
        gFactionPlayer[playerid][fpCrimeTimer] = -1;
    }
    gFactionPlayer[playerid][fpCrimeAct] = CRIME_ACT_NONE;
    gFactionPlayer[playerid][fpCuffed] = false;
}

public Faction_OnSecondTick()
{
    Crime_SecondTick();
    for (new idx = 0; idx < gConnectedCount; idx++)
    {
        new p = gConnectedPlayers[idx];
        if (!IsPlayerConnected(p) || !gPlayer[p][pLoggedIn]) continue;

        if (gFactionPlayer[p][fpIcJailed])
        {
            if (gFactionPlayer[p][fpIcJailRemSec] > 0)
            {
                gFactionPlayer[p][fpIcJailRemSec]--;
                if (gFactionPlayer[p][fpIcJailRemSec] <= 0)
                {
                    FactionSvc_ReleaseIcJail(p, true);
                }
                else if (!Admin_IsSpectating(p) && !IsPlayerInRangeOfPoint(p, 28.0, FACTION_FEDERAL_JAIL_X, FACTION_FEDERAL_JAIL_Y, FACTION_FEDERAL_JAIL_Z))
                {
                    FactionSvc_ApplyIcJailPos(p);
                }
            }
            else
            {
                FactionSvc_ReleaseIcJail(p, true);
            }
        }
    }
    return 1;
}

stock bool:Faction_OnKeyStateChange(playerid, KEY:newkeys, KEY:oldkeys)
{
    if (!gPlayer[playerid][pLoggedIn] || !gPlayer[playerid][pSpawned] || gPlayer[playerid][pKnockedDown] || gFactionPlayer[playerid][fpCuffed])
    {
        return false;
    }
    if ((newkeys & KEY_WALK) && !(oldkeys & KEY_WALK) && GetPlayerState(playerid) == PLAYER_STATE_ONFOOT)
    {
        // 1. Interaksi titik markas faksi sendiri (Duty, Brankas, Garasi Dinas)
        new fid = gPlayer[playerid][pFactionId];
        if (fid >= 1 && fid <= FACTION_MAX_ID && gFactions[fid][fdActive]
            && GetPlayerInterior(playerid) == 0 && GetPlayerVirtualWorld(playerid) == 0)
        {
            if (IsPlayerInRangeOfPoint(playerid, 3.8, gFactions[fid][fdDutyX], gFactions[fid][fdDutyY], gFactions[fid][fdDutyZ]))
            {
                FactionCef_Open(playerid);
                return true;
            }
            if (IsPlayerInRangeOfPoint(playerid, 3.2, gFactions[fid][fdBrankasX], gFactions[fid][fdBrankasY], gFactions[fid][fdBrankasZ]))
            {
                FactionCore_OpenBrankas(playerid);
                return true;
            }
            if (IsPlayerInRangeOfPoint(playerid, 4.0, gFactions[fid][fdGarageX], gFactions[fid][fdGarageY], gFactions[fid][fdGarageZ]))
            {
                FactionCore_SpawnDutyVehicle(playerid);
                return true;
            }
        }

        // 2. Toko Komponen Bengkel
        if (IsPlayerInRangeOfPoint(playerid, 3.5, FACTION_COMP_STORE_X, FACTION_COMP_STORE_Y, FACTION_COMP_STORE_Z))
        {
            FactionSvc_BuyComponents(playerid, 5);
            return true;
        }

        // 3. Aktivitas Kriminal & Berburu (Robbery, Ladang, Olah Kanabis, Uranium, Mixer Uranium, Hunting, Pasar Gelap)
        if (Crime_TryRobbery(playerid)) return true;
        if (Crime_TryLadang(playerid)) return true;
        if (Crime_TryOlahKanabis(playerid)) return true;
        if (Crime_TryUranium(playerid)) return true;
        if (Crime_TryOlahUranium(playerid)) return true;
        if (Crime_TryHunting(playerid)) return true;
        if (Crime_TrySellBlackMarket(playerid)) return true;
    }
    return false;
}

// =========================================================================
// Perintah Pemain: Panel Faksi, Duty, Brankas, Garasi Dinas, Invite & Kriminal
// =========================================================================
CMD:faksi(playerid, const params[])
{
    #pragma unused params
    if (!gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pKnockedDown]) return 1;
    FactionCef_Open(playerid);
    return 1;
}
alias:faksi("fmenu", "faction", "panelduty")

CMD:duty(playerid, const params[])
{
    #pragma unused params
    if (!gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pKnockedDown]) return 1;
    FactionCore_ToggleDuty(playerid, true);
    return 1;
}

CMD:brankas(playerid, const params[])
{
    #pragma unused params
    if (!gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pKnockedDown]) return 1;
    FactionCore_OpenBrankas(playerid);
    return 1;
}

CMD:fveh(playerid, const params[])
{
    #pragma unused params
    if (!gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pKnockedDown]) return 1;
    FactionCore_SpawnDutyVehicle(playerid);
    return 1;
}

CMD:invite(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pKnockedDown]) return 1;
    new fid = gPlayer[playerid][pFactionId];
    if (fid < 1 || fid > FACTION_MAX_ID || gPlayer[playerid][pFactionRank] < FACTION_LEADER_RANK)
    {
        Hud_Notify(playerid, "error", "Faksi", "Hanya Pimpinan Faksi (Rank 5+) yang dapat merekrut anggota baru.", 3800);
        return 1;
    }
    new targetid;
    if (sscanf(params, "u", targetid) || !IsPlayerConnected(targetid) || !gPlayer[targetid][pLoggedIn] || targetid == playerid)
    {
        Hud_Notify(playerid, "info", "Penggunaan", "/invite [id/nama]", 3500);
        return 1;
    }
    if (gPlayer[targetid][pFactionId] != FACTION_NONE)
    {
        Hud_Notify(playerid, "warning", "Faksi", "Pemain tersebut sudah tergabung di faksi lain.", 3800);
        return 1;
    }
    FactionCore_SetMemberFaction(targetid, fid, FACTION_MIN_RANK);
    new tName[MAX_PLAYER_NAME + 1], msg[128];
    Player_GetRpName(targetid, tName, sizeof(tName));
    format(msg, sizeof(msg), "%s resmi bergabung ke %s (Rank 1).", tName, gFactions[fid][fdName]);
    Hud_Notify(playerid, "success", "Rekrutmen Faksi", msg, 4200);
    format(msg, sizeof(msg), "Selamat! Anda diterima di %s. Ketik /faksi untuk membuka panel & GPS markas.", gFactions[fid][fdName]);
    Hud_Notify(targetid, "success", "Diterima Faksi", msg, 5200);
    return 1;
}

CMD:rampok(playerid, const params[])
{
    #pragma unused params
    if (!gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pKnockedDown]) return 1;
    if (!Crime_TryRobbery(playerid))
    {
        Hud_Notify(playerid, "info", "Perampokan", "Dekati salah satu dari 11 Brankas Toko lalu tekan ALT atau /rampok.", 4000);
    }
    return 1;
}

CMD:panen(playerid, const params[])
{
    #pragma unused params
    if (!gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pKnockedDown]) return 1;
    if (!Crime_TryLadang(playerid))
    {
        Hud_Notify(playerid, "info", "Ladang Kanabis", "Dekati tanaman di Ladang Kanabis (24 titik) lalu tekan ALT atau /panen.", 4000);
    }
    return 1;
}

CMD:olahkanabis(playerid, const params[])
{
    #pragma unused params
    if (!gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pKnockedDown]) return 1;
    if (!Crime_TryOlahKanabis(playerid))
    {
        Hud_Notify(playerid, "info", "Olah Kanabis", "Datangi pos pengolahan Kanabis dengan 2x Daun Kanabis lalu tekan ALT atau /olahkanabis.", 4000);
    }
    return 1;
}

CMD:ambiluranium(playerid, const params[])
{
    #pragma unused params
    if (!gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pKnockedDown]) return 1;
    if (!Crime_TryUranium(playerid))
    {
        Hud_Notify(playerid, "info", "Uranium", "Dekati titik Bijih Uranium (31 titik) lalu tekan ALT atau /ambiluranium.", 4000);
    }
    return 1;
}

CMD:olahuranium(playerid, const params[])
{
    #pragma unused params
    if (!gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pKnockedDown]) return 1;
    if (!Crime_TryOlahUranium(playerid))
    {
        Hud_Notify(playerid, "info", "Mixer Uranium", "Datangi Mixer Uranium dengan 2x Bijih Uranium lalu tekan ALT atau /olahuranium.", 4000);
    }
    return 1;
}

CMD:buru(playerid, const params[])
{
    #pragma unused params
    if (!gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pKnockedDown]) return 1;
    if (!Crime_TryHunting(playerid))
    {
        Hud_Notify(playerid, "info", "Berburu", "Dekati Rusa Liar di hutan berburu (22 titik) lalu tekan ALT atau /buru.", 4000);
    }
    return 1;
}

CMD:jualgelap(playerid, const params[])
{
    #pragma unused params
    if (!gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pKnockedDown]) return 1;
    if (!Crime_TrySellBlackMarket(playerid))
    {
        Hud_Notify(playerid, "info", "Pasar Gelap", "Datangi Pengepul Pasar Gelap untuk menjual Paket Kanabis / Kapsul Uranium.", 4000);
    }
    return 1;
}

// =========================================================================
// Perintah Admin Faksi & Kriminal
// =========================================================================
CMD:setfaction(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn]) return 1;
    if (!Admin_HasActionPerm(playerid, ACT_SET_FACTION))
    {
        Admin_LogAuthDenied(playerid, "cmd:setfaction");
        Hud_Notify(playerid, "error", "Akses Ditolak", "Perintah /setfaction khusus Senior Admin (Level 3+).", 3800);
        return 1;
    }
    new targetid, fid, rank = 6;
    if (sscanf(params, "udI(6)", targetid, fid, rank) || !IsPlayerConnected(targetid) || !gPlayer[targetid][pLoggedIn]
        || fid < 0 || fid > FACTION_MAX_ID)
    {
        Hud_Notify(playerid, "info", "Penggunaan", "/setfaction [id/nama] [0=None,1=SAPD,2=EMS,3=Pemda,4=Bengkel,5=Pedagang,6=Gojek,7=Trans,8=Families] [rank 1-6]", 5500);
        return 1;
    }
    FactionCore_SetMemberFaction(targetid, fid, rank);

    new tName[MAX_PLAYER_NAME + 1], msg[144], summary[160];
    Player_GetRpName(targetid, tName, sizeof(tName));
    if (fid == 0)
    {
        format(msg, sizeof(msg), "%s dilepas dari seluruh faksi.", tName);
    }
    else
    {
        format(msg, sizeof(msg), "%s ditempatkan di %s (Rank %d).", tName, gFactions[fid][fdName], gPlayer[targetid][pFactionRank]);
    }
    format(summary, sizeof(summary), "Admin setfaction %s -> faksi #%d rank %d", tName, fid, gPlayer[targetid][pFactionRank]);
    Db_AuditLog("admin", "setfaction", gPlayer[playerid][pUserId], gPlayer[playerid][pCharId], gPlayer[targetid][pUserId], gPlayer[targetid][pCharId], summary);
    Hud_Notify(playerid, "success", "Admin Faksi", msg, 4500);
    if (targetid != playerid)
    {
        Hud_Notify(targetid, "info", "Penugasan Faksi", msg, 4800);
    }
    return 1;
}
alias:setfaction("setfaksi")

CMD:gotofaksi(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn]) return 1;
    if (!Admin_HasActionPerm(playerid, ACT_GOTO))
    {
        Admin_LogAuthDenied(playerid, "cmd:gotofaksi");
        Hud_Notify(playerid, "error", "Akses Ditolak", "Minimal Helper (Level 1).", 3500);
        return 1;
    }
    new fid = 1;
    if (sscanf(params, "I(1)", fid) || fid < 1 || fid > FACTION_MAX_ID || !gFactions[fid][fdActive])
    {
        Hud_Notify(playerid, "info", "Penggunaan", "/gotofaksi [1=SAPD, 2=EMS, 3=Pemda, 4=Bengkel, 5=Pedagang, 6=Gojek, 7=Trans, 8=Families]", 4800);
        return 1;
    }
    AdminWorld_SaveBackPos(playerid);
    SetPlayerInterior(playerid, 0);
    SetPlayerVirtualWorld(playerid, 0);
    SetPlayerPos(playerid, gFactions[fid][fdDutyX], gFactions[fid][fdDutyY] + 1.8, gFactions[fid][fdDutyZ] + 0.5);
    new msg[112];
    format(msg, sizeof(msg), "Berpindah ke Markas %s [%s].", gFactions[fid][fdName], gFactions[fid][fdTag]);
    Hud_Notify(playerid, "success", "Teleport Faksi", msg, 3800);
    return 1;
}

CMD:gotopenjara(playerid, const params[])
{
    #pragma unused params
    if (!gPlayer[playerid][pLoggedIn] || !Admin_HasActionPerm(playerid, ACT_GOTO)) return 1;
    AdminWorld_SaveBackPos(playerid);
    SetPlayerInterior(playerid, 0);
    SetPlayerVirtualWorld(playerid, 0);
    SetPlayerPos(playerid, FACTION_FEDERAL_RELEASE_X, FACTION_FEDERAL_RELEASE_Y, FACTION_FEDERAL_RELEASE_Z + 0.5);
    Hud_Notify(playerid, "success", "Teleport", "Berpindah ke Penjara Federal Kota Impian.", 3500);
    return 1;
}

CMD:gotokomponen(playerid, const params[])
{
    #pragma unused params
    if (!gPlayer[playerid][pLoggedIn] || !Admin_HasActionPerm(playerid, ACT_GOTO)) return 1;
    AdminWorld_SaveBackPos(playerid);
    SetPlayerInterior(playerid, 0);
    SetPlayerVirtualWorld(playerid, 0);
    SetPlayerPos(playerid, FACTION_COMP_STORE_X, FACTION_COMP_STORE_Y + 2.0, FACTION_COMP_STORE_Z + 0.5);
    Hud_Notify(playerid, "success", "Teleport", "Berpindah ke Toko Komponen Bengkel.", 3500);
    return 1;
}

CMD:gotorob(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn] || !Admin_HasActionPerm(playerid, ACT_GOTO)) return 1;
    new id = 1;
    if (sscanf(params, "I(1)", id)) id = 1;
    for (new i = 0; i < gRobberyCount; i++)
    {
        if (gRobberyNodes[i][cnActive] && gRobberyNodes[i][cnId] == id)
        {
            AdminWorld_SaveBackPos(playerid);
            SetPlayerInterior(playerid, gRobberyNodes[i][cnInterior]);
            SetPlayerVirtualWorld(playerid, gRobberyNodes[i][cnVirtualWorld]);
            SetPlayerPos(playerid, gRobberyNodes[i][cnPosX], gRobberyNodes[i][cnPosY] + 1.5, gRobberyNodes[i][cnPosZ] + 0.5);
            new msg[96];
            format(msg, sizeof(msg), "Berpindah ke %s (#%d).", gRobberyNodes[i][cnLabel], id);
            Hud_Notify(playerid, "success", "Teleport Perampokan", msg, 3500);
            return 1;
        }
    }
    Hud_Notify(playerid, "error", "Teleport", "ID Brankas tidak ditemukan (1..11).", 3500);
    return 1;
}

CMD:gotoladang(playerid, const params[])
{
    #pragma unused params
    if (!gPlayer[playerid][pLoggedIn] || !Admin_HasActionPerm(playerid, ACT_GOTO)) return 1;
    if (gLadangCount <= 0) return 1;
    AdminWorld_SaveBackPos(playerid);
    SetPlayerInterior(playerid, 0);
    SetPlayerVirtualWorld(playerid, 0);
    SetPlayerPos(playerid, gLadangNodes[0][cnPosX], gLadangNodes[0][cnPosY], gLadangNodes[0][cnPosZ] + 1.0);
    Hud_Notify(playerid, "success", "Teleport", "Berpindah ke Ladang Kanabis (24 titik).", 3500);
    return 1;
}

CMD:gotouranium(playerid, const params[])
{
    #pragma unused params
    if (!gPlayer[playerid][pLoggedIn] || !Admin_HasActionPerm(playerid, ACT_GOTO)) return 1;
    if (gUraniumCount <= 0) return 1;
    AdminWorld_SaveBackPos(playerid);
    SetPlayerInterior(playerid, 0);
    SetPlayerVirtualWorld(playerid, 0);
    SetPlayerPos(playerid, gUraniumNodes[0][cnPosX], gUraniumNodes[0][cnPosY], gUraniumNodes[0][cnPosZ] + 1.0);
    Hud_Notify(playerid, "success", "Teleport", "Berpindah ke Area Uranium (31 titik).", 3500);
    return 1;
}

CMD:gotohunt(playerid, const params[])
{
    #pragma unused params
    if (!gPlayer[playerid][pLoggedIn] || !Admin_HasActionPerm(playerid, ACT_GOTO)) return 1;
    if (gHuntingCount <= 0) return 1;
    AdminWorld_SaveBackPos(playerid);
    SetPlayerInterior(playerid, 0);
    SetPlayerVirtualWorld(playerid, 0);
    SetPlayerPos(playerid, gHuntingNodes[0][cnPosX], gHuntingNodes[0][cnPosY], gHuntingNodes[0][cnPosZ] + 1.0);
    Hud_Notify(playerid, "success", "Teleport", "Berpindah ke Hutan Berburu Rusa (22 titik).", 3500);
    return 1;
}

CMD:gotogelap(playerid, const params[])
{
    #pragma unused params
    if (!gPlayer[playerid][pLoggedIn] || !Admin_HasActionPerm(playerid, ACT_GOTO)) return 1;
    AdminWorld_SaveBackPos(playerid);
    SetPlayerInterior(playerid, 0);
    SetPlayerVirtualWorld(playerid, 0);
    SetPlayerPos(playerid, CRIME_BLACKMARKET_X, CRIME_BLACKMARKET_Y + 2.0, CRIME_BLACKMARKET_Z + 0.5);
    Hud_Notify(playerid, "success", "Teleport", "Berpindah ke Pengepul Pasar Gelap & Mixer Uranium.", 3500);
    return 1;
}

CMD:faksistats(playerid, const params[])
{
    #pragma unused params
    if (!gPlayer[playerid][pLoggedIn] || !Admin_HasActionPerm(playerid, ACT_OPEN_PANEL)) return 1;
    new fCnt = 0;
    for (new f = 1; f <= FACTION_MAX_ID; f++) if (gFactions[f][fdActive]) fCnt++;
    new msg[192];
    format(msg, sizeof(msg),
        "Faksi: %d | Rob: %d | Ladang: %d | Uranium: %d | Hunt: %d | Duty SAPD:%d EMS:%d Mekanik:%d",
        fCnt, gRobberyCount, gLadangCount, gUraniumCount, gHuntingCount,
        Faction_CountOnline(FACTION_SAPD, true), Faction_CountOnline(FACTION_EMS, true), Faction_CountOnline(FACTION_BENGKEL, true));
    Hud_Notify(playerid, "info", "Status Faksi & Kriminal", msg, 6500);
    return 1;
}
