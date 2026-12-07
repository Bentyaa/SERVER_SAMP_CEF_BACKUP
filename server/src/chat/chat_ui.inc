#if defined _SRC_CHAT_CHAT_UI_INC
    #endinput
#endif
#define _SRC_CHAT_CHAT_UI_INC

// FiveM-Style CEF Chatlog Overlay (BROWSER_ID_CHAT = 1021)
// - Otomatis aktif non-focused saat pemain masuk kota (tidak mengganggu mouse/kamera).
// - Tekan F5 atau ketik /chat untuk membuka mode interaktif (filter tab All/Local/OOC/Job/Dispatch, clear, atau ketik pesan).

forward OnCefChatUiReady(playerid, browserid);
forward OnCefChatSubmit(playerid, browserid, const text[]);
forward OnCefChatBlur(playerid, browserid);
forward ChatUi_Push(playerid, const channel[], const theme[], const sender[], const badge[], const msg[]);
forward ChatUi_PushRange(playerid, Float:radius, const channel[], const theme[], const sender[], const badge[], const msg[]);
forward ChatUi_PushAll(const channel[], const theme[], const sender[], const badge[], const msg[]);
forward OnPlayerQuitKick(playerid);

static bool:gPlayerQuitting[MAX_PLAYERS];

public ChatUi_Push(playerid, const channel[], const theme[], const sender[], const badge[], const msg[])
{
    if (!IsPlayerConnected(playerid) || !gPlayer[playerid][pChatUiOpen]) return 0;
    CEF_EmitEvent(playerid, BROWSER_ID_CHAT, "chat:push",
        CEF_STR(channel), CEF_STR(theme), CEF_STR(sender), CEF_STR(badge), CEF_STR(msg));
    return 1;
}

public ChatUi_PushRange(playerid, Float:radius, const channel[], const theme[], const sender[], const badge[], const msg[])
{
    if (!IsPlayerConnected(playerid)) return 0;
    new Float:x, Float:y, Float:z;
    GetPlayerPos(playerid, x, y, z);
    new pInt = GetPlayerInterior(playerid);
    new pVw = GetPlayerVirtualWorld(playerid);

    for (new idx = 0; idx < gConnectedCount; idx++)
    {
        new other = gConnectedPlayers[idx];
        if (!IsPlayerConnected(other) || !gPlayer[other][pLoggedIn] || !gPlayer[other][pChatUiOpen]) continue;
        if (GetPlayerInterior(other) != pInt || GetPlayerVirtualWorld(other) != pVw) continue;
        if (IsPlayerInRangeOfPoint(other, radius, x, y, z))
        {
            ChatUi_Push(other, channel, theme, sender, badge, msg);
        }
    }
    return 1;
}

public ChatUi_PushAll(const channel[], const theme[], const sender[], const badge[], const msg[])
{
    for (new idx = 0; idx < gConnectedCount; idx++)
    {
        new i = gConnectedPlayers[idx];
        if (!IsPlayerConnected(i) || !gPlayer[i][pLoggedIn] || !gPlayer[i][pChatUiOpen]) continue;
        ChatUi_Push(i, channel, theme, sender, badge, msg);
    }
    return 1;
}

public OnCefChatUiReady(playerid, browserid)
{
    if (browserid != BROWSER_ID_CHAT || !gPlayer[playerid][pLoggedIn]) return 1;
    CEF_ClearChat(playerid);
    CEF_ToggleChatInput(playerid, false);
    CefBridge_SyncEscapeCapture(playerid);
    ChatUi_Push(playerid, "all", "blue", "Kota Impian", "SISTEM", "Chatlog aktif. Tekan T untuk mengetik pesan atau perintah.");
    return 1;
}

public OnCefChatBlur(playerid, browserid)
{
    if (browserid != BROWSER_ID_CHAT) return 1;
    if (!gPlayer[playerid][pChatUiFocused]) return 1;
    CefBridge_FocusChat(playerid, false);
    return 1;
}

public OnCefChatSubmit(playerid, browserid, const text[])
{
    if (browserid != BROWSER_ID_CHAT || !gPlayer[playerid][pLoggedIn]) return 1;
    CefBridge_FocusChat(playerid, false);

    if (text[0] == '\0') return 1;
    if (text[0] == '/')
    {
        PC_EmulateCommand(playerid, text);
        return 1;
    }

    // Pesan IC normal
    RpChat_HandlePlayerText(playerid, text);
    return 1;
}

CMD:chat(playerid, const params[])
{
    #pragma unused params
    if (!gPlayer[playerid][pLoggedIn] || !gPlayer[playerid][pChatUiOpen]) return 1;
    CefBridge_FocusChat(playerid, !gPlayer[playerid][pChatUiFocused]);
    return 1;
}

static stock ChatUi_SanitizeQuitReason(const src[], dest[], maxLen)
{
    new start = 0;
    while (src[start] == ' ' || src[start] == '\t') start++;

    new out = 0;
    for (new i = start; src[i] != '\0' && out < maxLen - 1; i++)
    {
        new c = src[i];
        if (c >= 32 && c != 127)
        {
            dest[out++] = c;
        }
    }
    while (out > 0 && (dest[out - 1] == ' ' || dest[out - 1] == '\t'))
    {
        out--;
    }
    dest[out] = '\0';
}

public OnPlayerQuitKick(playerid)
{
    if (playerid >= 0 && playerid < MAX_PLAYERS)
    {
        gPlayerQuitting[playerid] = false;
    }
    if (IsPlayerConnected(playerid))
    {
        Kick(playerid);
    }
    return 1;
}

forward ChatUi_ExecuteQuit(playerid, const params[]);
public ChatUi_ExecuteQuit(playerid, const params[])
{
    if (!IsPlayerConnected(playerid)) return 1;
    if (gPlayerQuitting[playerid]) return 1;
    gPlayerQuitting[playerid] = true;

    new cleanReason[64];
    ChatUi_SanitizeQuitReason(params, cleanReason, sizeof(cleanReason));

    new quitName[MAX_PLAYER_NAME + 1];
    if (gPlayer[playerid][pLoggedIn])
    {
        Player_GetRpName(playerid, quitName, sizeof(quitName));
        Player_Save(playerid);
    }
    else
    {
        GetPlayerName(playerid, quitName, sizeof(quitName));
    }

    AdminWorld_SetCustomQuitReason(playerid, cleanReason);

    new areaMsg[160], selfMsg[144];
    if (cleanReason[0] != '\0')
    {
        format(areaMsg, sizeof(areaMsg), "%s (ID:%d) meninggalkan kota. Alasan: %s", quitName, playerid, cleanReason);
        format(selfMsg, sizeof(selfMsg), "Sampai jumpa lagi! Anda keluar dari server (Alasan: %s).", cleanReason);
        printf("[QUIT] %s (ID:%d) keluar via /quit — Alasan: %s", quitName, playerid, cleanReason);
    }
    else
    {
        format(areaMsg, sizeof(areaMsg), "%s (ID:%d) meninggalkan kota.", quitName, playerid);
        format(selfMsg, sizeof(selfMsg), "Sampai jumpa lagi di Kota Impian Roleplay!");
        printf("[QUIT] %s (ID:%d) keluar via /quit", quitName, playerid);
    }

    if (gPlayer[playerid][pLoggedIn] && gPlayer[playerid][pSpawned])
    {
        ChatUi_PushRange(playerid, 25.0, "local", "amber", "Kota Impian", "KELUAR", areaMsg);
    }
    else
    {
        ChatUi_Push(playerid, "all", "amber", "Kota Impian", "KELUAR", selfMsg);
    }
    Hud_Notify(playerid, "info", "Keluar Kota", selfMsg, 2200);

    SetTimerEx("OnPlayerQuitKick", 250, false, "i", playerid);
    return 1;
}

CMD:quit(playerid, const params[])
{
    return ChatUi_ExecuteQuit(playerid, params);
}
alias:quit("q")
