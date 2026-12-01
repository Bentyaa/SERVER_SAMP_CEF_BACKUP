#if defined _SRC_COMMANDS_RP_CHAT_INC
    #endinput
#endif
#define _SRC_COMMANDS_RP_CHAT_INC

// Sistem Chat Roleplay & Komunikasi Inti (Fase M1 + World2D CEF Bubble /me, /do, /oocl)
// Terlihat di atas kepala karakter untuk DIRI SENDIRI & pemain sekitar (<= 20m) via CEF_CreateWorld2DBrowser.

#define RP_BUBBLE_DURATION_MS   10000
#define RP_BUBBLE_TICK_MS       100
#define RP_BUBBLE_RESEND_MS     300
#define RP_BUBBLE_PAUSE_MS      550
#define RP_BUBBLE_RANGE         20.0
#define RP_BUBBLE_MAX_ACTIVE    32

enum E_RP_BUBBLE
{
    bool:rpbActive,
    rpbSpeaker,
    rpbKind[8],
    rpbText[128],
    rpbExpireTick
};

static gRpBubbles[RP_BUBBLE_MAX_ACTIVE][E_RP_BUBBLE];
static bool:gRpBubbleViewerHas[RP_BUBBLE_MAX_ACTIVE][MAX_PLAYERS];
static bool:gRpBubbleViewerAck[RP_BUBBLE_MAX_ACTIVE][MAX_PLAYERS];
static gRpBubbleViewerLastPush[RP_BUBBLE_MAX_ACTIVE][MAX_PLAYERS];
static gRpBubbleViewerLastUpd[MAX_PLAYERS];
static gRpBubbleResyncCooldown[MAX_PLAYERS];
static gRpBubbleTickTimer = -1;

forward OnRpBubbleTick();
forward OnCefRpBubbleReady(playerid, browserid);
forward OnCefRpBubbleShown(playerid, browserid);
forward OnCefRpBubbleResync(playerid, browserid);
forward RpChat_ShowBubblePublic(playerid, const kind[], const rawText[]);

static stock RpChat_SanitizeBubbleText(const src[], dest[], maxLen)
{
    new out = 0;
    for (new i = 0; src[i] != '\0' && out < maxLen - 1; i++)
    {
        new c = src[i];
        if (c == '\r' || c == '\n' || c == '\t')
        {
            dest[out++] = ' ';
        }
        else if (c >= 32 && c != 127)
        {
            dest[out++] = c;
        }
    }
    dest[out] = '\0';
}

static stock RpChat_DestroySlot(slot)
{
    if (slot < 0 || slot >= RP_BUBBLE_MAX_ACTIVE) return;
    new browserId = BROWSER_ID_RPBUBBLE_BASE + slot;
    for (new idx = 0; idx < gConnectedCount; idx++)
    {
        new p = gConnectedPlayers[idx];
        if (p >= 0 && p < MAX_PLAYERS && gRpBubbleViewerHas[slot][p])
        {
            if (IsPlayerConnected(p) && gPlayer[p][pCefReady])
            {
                CEF_DestroyBrowser(p, browserId);
            }
            gRpBubbleViewerHas[slot][p] = false;
            gRpBubbleViewerAck[slot][p] = false;
            gRpBubbleViewerLastPush[slot][p] = 0;
        }
    }
    gRpBubbles[slot][rpbActive] = false;
    gRpBubbles[slot][rpbSpeaker] = INVALID_PLAYER_ID;
    gRpBubbles[slot][rpbKind][0] = '\0';
    gRpBubbles[slot][rpbText][0] = '\0';
    gRpBubbles[slot][rpbExpireTick] = 0;
}

static stock RpChat_FindSlotBySpeaker(speakerid)
{
    for (new s = 0; s < RP_BUBBLE_MAX_ACTIVE; s++)
    {
        if (gRpBubbles[s][rpbActive] && gRpBubbles[s][rpbSpeaker] == speakerid)
        {
            return s;
        }
    }
    return -1;
}

static stock RpChat_AllocSlot(speakerid)
{
    new existing = RpChat_FindSlotBySpeaker(speakerid);
    if (existing != -1) return existing;

    for (new s = 0; s < RP_BUBBLE_MAX_ACTIVE; s++)
    {
        if (!gRpBubbles[s][rpbActive]) return s;
    }

    // Jika 32 slot penuh, ganti slot yang paling dekat waktu kedaluwarsanya
    new oldestSlot = 0;
    new oldestExp = gRpBubbles[0][rpbExpireTick];
    for (new s = 1; s < RP_BUBBLE_MAX_ACTIVE; s++)
    {
        if ((gRpBubbles[s][rpbExpireTick] - oldestExp) < 0)
        {
            oldestExp = gRpBubbles[s][rpbExpireTick];
            oldestSlot = s;
        }
    }
    RpChat_DestroySlot(oldestSlot);
    return oldestSlot;
}

static stock RpChat_SyncSlotViewers(slot, bool:pushTextToExisting = false)
{
    if (slot < 0 || slot >= RP_BUBBLE_MAX_ACTIVE || !gRpBubbles[slot][rpbActive]) return;
    new speaker = gRpBubbles[slot][rpbSpeaker];
    if (speaker < 0 || speaker >= MAX_PLAYERS || !IsPlayerConnected(speaker) || !gPlayer[speaker][pLoggedIn]
        || GetPlayerState(speaker) == PLAYER_STATE_SPECTATING || gAdminState[speaker][pAdminNoClip])
    {
        RpChat_DestroySlot(slot);
        return;
    }

    new Float:sx, Float:sy, Float:sz;
    GetPlayerPos(speaker, sx, sy, sz);
    new Float:zOff = IsPlayerInAnyVehicle(speaker) ? 1.12 : 1.06;
    new sInt = GetPlayerInterior(speaker);
    new sVw = GetPlayerVirtualWorld(speaker);
    new browserId = BROWSER_ID_RPBUBBLE_BASE + slot;
    new now = GetTickCount();

    for (new idx = 0; idx < gConnectedCount; idx++)
    {
        new viewer = gConnectedPlayers[idx];
        if (viewer < 0 || viewer >= MAX_PLAYERS || !IsPlayerConnected(viewer)) continue;

        new bool:eligible = (gPlayer[viewer][pLoggedIn] && gPlayer[viewer][pCefReady] && gPlayer[viewer][pHudOpen]
            && GetPlayerInterior(viewer) == sInt && GetPlayerVirtualWorld(viewer) == sVw
            && (viewer == speaker || IsPlayerInRangeOfPoint(viewer, RP_BUBBLE_RANGE, sx, sy, sz)));

        if (eligible)
        {
            if (gRpBubbleViewerHas[slot][viewer])
            {
                CEF_SetWorld2DBrowserPos(viewer, browserId, sx, sy, sz + zOff);
                if (pushTextToExisting)
                {
                    gRpBubbleViewerAck[slot][viewer] = false;
                    gRpBubbleViewerLastPush[slot][viewer] = now;
                    CEF_EmitEvent(viewer, browserId, "rpbubble:set",
                        CEF_STR(gRpBubbles[slot][rpbKind]),
                        CEF_STR(gRpBubbles[slot][rpbText]));
                }
                else if (!gRpBubbleViewerAck[slot][viewer] && (now - gRpBubbleViewerLastPush[slot][viewer]) >= RP_BUBBLE_RESEND_MS)
                {
                    gRpBubbleViewerLastPush[slot][viewer] = now;
                    CEF_EmitEvent(viewer, browserId, "rpbubble:set",
                        CEF_STR(gRpBubbles[slot][rpbKind]),
                        CEF_STR(gRpBubbles[slot][rpbText]));
                }
            }
            else
            {
                // Jika viewer lain sedang pause/Alt-Tab, tunda pembuatan World2D browser sampai jendelanya kembali aktif
                if (viewer != speaker && gRpBubbleViewerLastUpd[viewer] != 0
                    && (now - gRpBubbleViewerLastUpd[viewer]) >= RP_BUBBLE_PAUSE_MS)
                {
                    continue;
                }
                CEF_CreateWorld2DBrowser(viewer, browserId, CEF_URL_RPBUBBLE, sx, sy, sz + zOff, 360.0, 76.0, 0.0, 0.5, 1.0);
                CEF_SetBrowserLayer(viewer, browserId, 20);
                CEF_SetBrowserVisible(viewer, browserId, true);
                gRpBubbleViewerHas[slot][viewer] = true;
                gRpBubbleViewerAck[slot][viewer] = false;
                gRpBubbleViewerLastPush[slot][viewer] = now;
            }
        }
        else if (gRpBubbleViewerHas[slot][viewer])
        {
            if (gPlayer[viewer][pCefReady])
            {
                CEF_DestroyBrowser(viewer, browserId);
            }
            gRpBubbleViewerHas[slot][viewer] = false;
            gRpBubbleViewerAck[slot][viewer] = false;
            gRpBubbleViewerLastPush[slot][viewer] = 0;
        }
    }
}

stock RpChat_Init()
{
    if (gRpBubbleTickTimer != -1)
    {
        KillTimer(gRpBubbleTickTimer);
        gRpBubbleTickTimer = -1;
    }
    for (new s = 0; s < RP_BUBBLE_MAX_ACTIVE; s++)
    {
        gRpBubbles[s][rpbActive] = false;
        gRpBubbles[s][rpbSpeaker] = INVALID_PLAYER_ID;
        gRpBubbles[s][rpbKind][0] = '\0';
        gRpBubbles[s][rpbText][0] = '\0';
        gRpBubbles[s][rpbExpireTick] = 0;
        for (new p = 0; p < MAX_PLAYERS; p++)
        {
            gRpBubbleViewerHas[s][p] = false;
            gRpBubbleViewerAck[s][p] = false;
            gRpBubbleViewerLastPush[s][p] = 0;
        }
    }
    for (new p = 0; p < MAX_PLAYERS; p++)
    {
        gRpBubbleViewerLastUpd[p] = 0;
        gRpBubbleResyncCooldown[p] = 0;
    }
}

stock RpChat_ClearBubble(playerid)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS) return;
    new slot = RpChat_FindSlotBySpeaker(playerid);
    if (slot != -1)
    {
        RpChat_DestroySlot(slot);
    }
}

stock RpChat_DestroyAll()
{
    if (gRpBubbleTickTimer != -1)
    {
        KillTimer(gRpBubbleTickTimer);
        gRpBubbleTickTimer = -1;
    }
    for (new s = 0; s < RP_BUBBLE_MAX_ACTIVE; s++)
    {
        if (gRpBubbles[s][rpbActive])
        {
            RpChat_DestroySlot(s);
        }
    }
}

stock RpChat_OnPlayerDisconnect(playerid)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS) return;
    RpChat_ClearBubble(playerid);
    gRpBubbleViewerLastUpd[playerid] = 0;
    gRpBubbleResyncCooldown[playerid] = 0;
    for (new s = 0; s < RP_BUBBLE_MAX_ACTIVE; s++)
    {
        gRpBubbleViewerHas[s][playerid] = false;
        gRpBubbleViewerAck[s][playerid] = false;
        gRpBubbleViewerLastPush[s][playerid] = 0;
    }
}

stock RpChat_RecreateBubblesForViewer(viewer, const reason[])
{
    if (viewer < 0 || viewer >= MAX_PLAYERS || !IsPlayerConnected(viewer) || !gPlayer[viewer][pCefReady]) return;
    new now = GetTickCount();
    if (gRpBubbleResyncCooldown[viewer] != 0 && (now - gRpBubbleResyncCooldown[viewer]) < 500) return;

    new recreated = 0;
    for (new s = 0; s < RP_BUBBLE_MAX_ACTIVE; s++)
    {
        if (gRpBubbles[s][rpbActive] && gRpBubbleViewerHas[s][viewer])
        {
            CEF_DestroyBrowser(viewer, BROWSER_ID_RPBUBBLE_BASE + s);
            gRpBubbleViewerHas[s][viewer] = false;
            gRpBubbleViewerAck[s][viewer] = false;
            gRpBubbleViewerLastPush[s][viewer] = 0;
            recreated++;
        }
    }
    if (recreated > 0)
    {
        gRpBubbleResyncCooldown[viewer] = now;
        printf("[RPBUBBLE] RECREATE viewer=%d reason=%s count=%d", viewer, reason, recreated);
    }
}

stock RpChat_OnPlayerUpdate(playerid)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS) return;
    new now = GetTickCount();
    new prev = gRpBubbleViewerLastUpd[playerid];
    gRpBubbleViewerLastUpd[playerid] = now;
    if (prev != 0 && (now - prev) >= RP_BUBBLE_PAUSE_MS && gRpBubbleTickTimer != -1)
    {
        RpChat_RecreateBubblesForViewer(playerid, "unpause");
    }
}

static stock RpChat_PushBubbleToViewer(viewer, slot, browserid)
{
    new speaker = gRpBubbles[slot][rpbSpeaker];
    if (speaker >= 0 && speaker < MAX_PLAYERS && IsPlayerConnected(speaker))
    {
        new Float:sx, Float:sy, Float:sz;
        GetPlayerPos(speaker, sx, sy, sz);
        new Float:zOff = IsPlayerInAnyVehicle(speaker) ? 1.12 : 1.06;
        CEF_SetWorld2DBrowserPos(viewer, browserid, sx, sy, sz + zOff);
    }
    CEF_SetBrowserLayer(viewer, browserid, 20);
    CEF_SetBrowserVisible(viewer, browserid, true);
    gRpBubbleViewerLastPush[slot][viewer] = GetTickCount();
    CEF_EmitEvent(viewer, browserid, "rpbubble:set",
        CEF_STR(gRpBubbles[slot][rpbKind]),
        CEF_STR(gRpBubbles[slot][rpbText]));
}

public RpChat_OnCefBrowserCreated(playerid, browserid)
{
    new slot = browserid - BROWSER_ID_RPBUBBLE_BASE;
    if (slot < 0 || slot >= RP_BUBBLE_MAX_ACTIVE) return 1;
    if (!gRpBubbles[slot][rpbActive] || playerid < 0 || playerid >= MAX_PLAYERS || !gRpBubbleViewerHas[slot][playerid])
    {
        return 1;
    }
    RpChat_PushBubbleToViewer(playerid, slot, browserid);
    return 1;
}

public OnCefRpBubbleReady(playerid, browserid)
{
    new slot = browserid - BROWSER_ID_RPBUBBLE_BASE;
    if (slot < 0 || slot >= RP_BUBBLE_MAX_ACTIVE) return 1;
    if (!gRpBubbles[slot][rpbActive] || playerid < 0 || playerid >= MAX_PLAYERS || !gRpBubbleViewerHas[slot][playerid])
    {
        return 1;
    }
    RpChat_PushBubbleToViewer(playerid, slot, browserid);
    return 1;
}

public OnCefRpBubbleShown(playerid, browserid)
{
    new slot = browserid - BROWSER_ID_RPBUBBLE_BASE;
    if (slot < 0 || slot >= RP_BUBBLE_MAX_ACTIVE) return 1;
    if (!gRpBubbles[slot][rpbActive] || playerid < 0 || playerid >= MAX_PLAYERS || !gRpBubbleViewerHas[slot][playerid])
    {
        return 1;
    }
    gRpBubbleViewerAck[slot][playerid] = true;
    printf("[RPBUBBLE] SHOWN viewer=%d speaker=%d slot=%d browser=%d",
        playerid, gRpBubbles[slot][rpbSpeaker], slot, browserid);
    return 1;
}

public OnCefRpBubbleResync(playerid, browserid)
{
    #pragma unused browserid
    RpChat_RecreateBubblesForViewer(playerid, "focus");
    return 1;
}

public OnRpBubbleTick()
{
    new now = GetTickCount();
    new activeCount = 0;
    for (new s = 0; s < RP_BUBBLE_MAX_ACTIVE; s++)
    {
        if (!gRpBubbles[s][rpbActive]) continue;
        if ((now - gRpBubbles[s][rpbExpireTick]) >= 0)
        {
            RpChat_DestroySlot(s);
            continue;
        }
        RpChat_SyncSlotViewers(s, false);
        if (gRpBubbles[s][rpbActive]) activeCount++;
    }
    if (activeCount == 0 && gRpBubbleTickTimer != -1)
    {
        KillTimer(gRpBubbleTickTimer);
        gRpBubbleTickTimer = -1;
    }
    return 1;
}

// Menampilkan floating World2D CEF bubble di atas karakter (terlihat oleh diri sendiri & pemain sekitar 20m)
stock RpChat_ShowCharacterBubble(playerid, const kind[], const rawText[])
{
    if (playerid < 0 || playerid >= MAX_PLAYERS || !IsPlayerConnected(playerid) || !gPlayer[playerid][pLoggedIn]) return;
    if (GetPlayerState(playerid) == PLAYER_STATE_SPECTATING || gAdminState[playerid][pAdminNoClip]) return;

    new cleanText[128];
    RpChat_SanitizeBubbleText(rawText, cleanText, sizeof(cleanText));
    if (cleanText[0] == '\0') return;

    new slot = RpChat_AllocSlot(playerid);
    new bool:wasActive = gRpBubbles[slot][rpbActive];

    gRpBubbles[slot][rpbActive] = true;
    gRpBubbles[slot][rpbSpeaker] = playerid;
    if (!strcmp(kind, "me", true)) format(gRpBubbles[slot][rpbKind], 8, "me");
    else if (!strcmp(kind, "do", true)) format(gRpBubbles[slot][rpbKind], 8, "do");
    else format(gRpBubbles[slot][rpbKind], 8, "oocl");
    format(gRpBubbles[slot][rpbText], 128, "%s", cleanText);
    gRpBubbles[slot][rpbExpireTick] = GetTickCount() + RP_BUBBLE_DURATION_MS;

    RpChat_SyncSlotViewers(slot, wasActive);

    new vCount = 0;
    for (new idx = 0; idx < gConnectedCount; idx++)
    {
        new v = gConnectedPlayers[idx];
        if (v >= 0 && v < MAX_PLAYERS && gRpBubbleViewerHas[slot][v]) vCount++;
    }
    printf("[RPBUBBLE] SHOW speaker=%d slot=%d kind=%s viewers=%d", playerid, slot, gRpBubbles[slot][rpbKind], vCount);

    if (gRpBubbleTickTimer == -1)
    {
        gRpBubbleTickTimer = SetTimer("OnRpBubbleTick", RP_BUBBLE_TICK_MS, true);
    }
}

public RpChat_ShowBubblePublic(playerid, const kind[], const rawText[])
{
    RpChat_ShowCharacterBubble(playerid, kind, rawText);
    return 1;
}

stock RpChat_SendProximity(playerid, Float:radius, color, const message[])
{
    new Float:px, Float:py, Float:pz;
    GetPlayerPos(playerid, px, py, pz);
    new interior = GetPlayerInterior(playerid);
    new vw = GetPlayerVirtualWorld(playerid);

    for (new idx = 0; idx < gConnectedCount; idx++)
    {
        new i = gConnectedPlayers[idx];
        if (!IsPlayerConnected(i) || !gPlayer[i][pLoggedIn])
        {
            continue;
        }
        if (GetPlayerInterior(i) != interior || GetPlayerVirtualWorld(i) != vw)
        {
            continue;
        }
        if (IsPlayerInRangeOfPoint(i, radius, px, py, pz))
        {
            SendClientMessage(i, color, message);
        }
    }
}

static stock bool:RpChat_BlockIfMuted(playerid)
{
    if (gAdminState[playerid][asMuted] && gAdminState[playerid][asMuteRemSec] > 0)
    {
        new rem = gAdminState[playerid][asMuteRemSec];
        new mins = rem / 60;
        new secs = rem % 60;
        new msg[192];
        if (gAdminState[playerid][asMuteReason][0] != '\0')
        {
            format(msg, sizeof(msg), "Anda sedang dibisukan (sisa %d menit %d detik). Alasan: %s",
                mins, secs, gAdminState[playerid][asMuteReason]);
        }
        else
        {
            format(msg, sizeof(msg), "Anda sedang dibisukan (sisa %d menit %d detik). Alasan: Pelanggaran chat",
                mins, secs);
        }
        Hud_Notify(playerid, "error", "Chat Dibisukan", msg, 4500);
        return true;
    }
    return false;
}

stock RpChat_HandlePlayerText(playerid, const text[])
{
    if (!gPlayer[playerid][pLoggedIn])
    {
        Hud_Notify(playerid, "error", "Chat", "Anda harus memilih karakter sebelum berbicara.", 3500);
        return 0;
    }
    if (RpChat_BlockIfMuted(playerid))
    {
        return 0;
    }

    if (gPlayer[playerid][pKnockedDown])
    {
        Hud_Notify(playerid, "warning", "Kondisi Pingsan", "Anda sedang pingsan dan tidak dapat berbicara keras (gunakan /do atau /b).", 4000);
        return 0;
    }

    new rpName[MAX_PLAYER_NAME + 1];
    new out[144];
    Player_GetRpName(playerid, rpName, sizeof(rpName));
    format(out, sizeof(out), "%s berkata: %s", rpName, text);
    RpChat_SendProximity(playerid, 20.0, COLOR_CHAT_IC, out);
    CallLocalFunction("ChatUi_PushRange", "ifsssss", playerid, 20.0, "local", "default", rpName, "IC", text);
    return 0;
}

CMD:me(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn])
    {
        Hud_Notify(playerid, "error", "Chat", "Anda harus masuk ke kota terlebih dahulu.", 3500);
        return 1;
    }
    if (RpChat_BlockIfMuted(playerid)) return 1;
    if (params[0] == '\0')
    {
        Hud_Notify(playerid, "info", "Penggunaan", "/me [aksi roleplay]", 3500);
        return 1;
    }

    new rpName[MAX_PLAYER_NAME + 1];
    new out[144];
    Player_GetRpName(playerid, rpName, sizeof(rpName));
    format(out, sizeof(out), "* %s %s", rpName, params);
    RpChat_SendProximity(playerid, 20.0, COLOR_RP_ACTION, out);
    RpChat_ShowCharacterBubble(playerid, "me", params);
    CallLocalFunction("ChatUi_PushRange", "ifsssss", playerid, 20.0, "local", "purple", rpName, "ME", params);
    return 1;
}

CMD:do(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn])
    {
        Hud_Notify(playerid, "error", "Chat", "Anda harus masuk ke kota terlebih dahulu.", 3500);
        return 1;
    }
    if (RpChat_BlockIfMuted(playerid)) return 1;
    if (params[0] == '\0')
    {
        Hud_Notify(playerid, "info", "Penggunaan", "/do [deskripsi situasi]", 3500);
        return 1;
    }

    new rpName[MAX_PLAYER_NAME + 1];
    new out[144];
    Player_GetRpName(playerid, rpName, sizeof(rpName));
    format(out, sizeof(out), "* %s (( %s ))", params, rpName);
    RpChat_SendProximity(playerid, 20.0, COLOR_RP_ACTION, out);
    RpChat_ShowCharacterBubble(playerid, "do", params);
    CallLocalFunction("ChatUi_PushRange", "ifsssss", playerid, 20.0, "local", "blue", rpName, "DO", params);
    return 1;
}

CMD:b(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn])
    {
        Hud_Notify(playerid, "error", "Chat", "Anda harus masuk ke kota terlebih dahulu.", 3500);
        return 1;
    }
    if (RpChat_BlockIfMuted(playerid)) return 1;
    if (params[0] == '\0')
    {
        Hud_Notify(playerid, "info", "Penggunaan", "/oocl atau /b [pesan OOC lokal]", 3500);
        return 1;
    }

    new rpName[MAX_PLAYER_NAME + 1];
    new out[144];
    Player_GetRpName(playerid, rpName, sizeof(rpName));
    format(out, sizeof(out), "(( [OOC] %s (%d): %s ))", rpName, playerid, params);
    RpChat_SendProximity(playerid, 20.0, COLOR_OOC_LOCAL, out);
    RpChat_ShowCharacterBubble(playerid, "oocl", params);
    CallLocalFunction("ChatUi_PushRange", "ifsssss", playerid, 20.0, "ooc", "purple", rpName, "OOC LOKAL", params);
    return 1;
}
alias:b("oocl")

CMD:o(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn])
    {
        Hud_Notify(playerid, "error", "Chat", "Anda harus masuk ke kota terlebih dahulu.", 3500);
        return 1;
    }
    if (RpChat_BlockIfMuted(playerid)) return 1;
    if (gAdminOocDisabled && Admin_GetLevel(playerid) < 1)
    {
        Hud_Notify(playerid, "warning", "Global OOC", "Chat Global OOC (/o) sedang dinonaktifkan sementara oleh admin.", 4000);
        return 1;
    }
    if (params[0] == '\0')
    {
        Hud_Notify(playerid, "info", "Penggunaan", "/o [pesan OOC global]", 3500);
        return 1;
    }

    new now = GetTickCount();
    if (gPlayer[playerid][pAdminLevel] == 0 && (now - gPlayer[playerid][pLastOocTick]) < 5000)
    {
        Hud_Notify(playerid, "warning", "Cooldown OOC", "Tunggu 5 detik sebelum mengirim chat /o lagi.", 3500);
        return 1;
    }
    gPlayer[playerid][pLastOocTick] = now;

    new rpName[MAX_PLAYER_NAME + 1];
    new out[144];
    Player_GetRpName(playerid, rpName, sizeof(rpName));
    format(out, sizeof(out), "(( [Global OOC] %s (%d): %s ))", rpName, playerid, params);
    CallLocalFunction("ChatUi_PushAll", "sssss", "ooc", "purple", rpName, "GLOBAL OOC", params);

    for (new idx = 0; idx < gConnectedCount; idx++)
    {
        new i = gConnectedPlayers[idx];
        if (IsPlayerConnected(i) && gPlayer[i][pLoggedIn])
        {
            SendClientMessage(i, COLOR_OOC_GLOBAL, out);
        }
    }
    return 1;
}

CMD:pm(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn])
    {
        Hud_Notify(playerid, "error", "PM", "Anda harus masuk ke kota terlebih dahulu.", 3500);
        return 1;
    }
    if (RpChat_BlockIfMuted(playerid)) return 1;

    new targetid, msg[112];
    if (sscanf(params, "us[112]", targetid, msg))
    {
        Hud_Notify(playerid, "info", "Penggunaan", "/pm [id/nama] [pesan]", 3500);
        return 1;
    }
    if (targetid == INVALID_PLAYER_ID || !IsPlayerConnected(targetid) || !gPlayer[targetid][pLoggedIn])
    {
        Hud_Notify(playerid, "error", "PM", "Pemain tujuan tidak ditemukan atau belum masuk ke kota.", 3500);
        return 1;
    }
    if (targetid == playerid)
    {
        Hud_Notify(playerid, "warning", "PM", "Anda tidak dapat mengirim PM ke diri sendiri.", 3500);
        return 1;
    }

    new senderName[MAX_PLAYER_NAME + 1], targetName[MAX_PLAYER_NAME + 1];
    new outToTarget[144], outToSender[144];
    Player_GetRpName(playerid, senderName, sizeof(senderName));
    Player_GetRpName(targetid, targetName, sizeof(targetName));

    format(outToTarget, sizeof(outToTarget), "[PM dari %s (%d)]: %s", senderName, playerid, msg);
    format(outToSender, sizeof(outToSender), "[PM ke %s (%d)]: %s", targetName, targetid, msg);

    SendClientMessage(targetid, COLOR_PM, outToTarget);
    SendClientMessage(playerid, COLOR_PM, outToSender);
    return 1;
}

CMD:stats(playerid, const params[])
{
    #pragma unused params
    if (!gPlayer[playerid][pLoggedIn])
    {
        Hud_Notify(playerid, "error", "Statistik", "Anda harus masuk ke kota terlebih dahulu.", 3500);
        return 1;
    }

    new rpName[MAX_PLAYER_NAME + 1];
    Player_GetRpName(playerid, rpName, sizeof(rpName));

    new accDisplay[17];
    if (gEconPlayer[playerid][epBankAccount][0] != '\0')
    {
        format(accDisplay, sizeof(accDisplay), "%s", gEconPlayer[playerid][epBankAccount]);
    }
    else
    {
        format(accDisplay, sizeof(accDisplay), "-");
    }

    new line1[144], line2[144], line3[144];
    format(line1, sizeof(line1), "[STATS] Karakter: %s (ID: %d) | Akun: %s | Level: %d | Role Admin: %d",
        rpName, playerid, gPlayer[playerid][pAccountName], gPlayer[playerid][pLevel], gPlayer[playerid][pAdminLevel]);
    format(line2, sizeof(line2), "[STATS] Tunai: $%d | Bank: $%d (Rek: %s) | Payday: $%d | Kelamin: %s",
        gPlayer[playerid][pCash], gPlayer[playerid][pBank],
        accDisplay,
        gEconPlayer[playerid][epPaydayAccrued],
        gPlayer[playerid][pGender] == 2 ? "Perempuan" : "Laki-laki");
    format(line3, sizeof(line3), "[STATS] Lapar: %d%% | Haus: %d%% | Stres: %d%% | Jam Main: %d menit | Kondisi: %s",
        gPlayer[playerid][pHunger], gPlayer[playerid][pThirst], gPlayer[playerid][pStress],
        gPlayer[playerid][pPlaytimeSec] / 60,
        gPlayer[playerid][pKnockedDown] ? "Pingsan" : "Sehat");

    SendClientMessage(playerid, COLOR_INFO, line1);
    SendClientMessage(playerid, COLOR_INFO, line2);
    SendClientMessage(playerid, COLOR_INFO, line3);
    return 1;
}
