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
