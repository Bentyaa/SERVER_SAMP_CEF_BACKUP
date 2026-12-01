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
    ChatUi_Push(playerid, "all", "blue", "Kota Impian", "SISTEM", "Chatlog FiveM aktif. Tekan F5 atau /chat untuk filter channel & kirim pesan.");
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
        // Teruskan perintah ke Pawn.CMD via CallLocalFunction jika cocok, atau beri tahu pakai T untuk command
        new cmd[32], params[128];
        if (sscanf(text[1], "s[32]S()[128]", cmd, params)) return 1;
        new funcName[48];
        format(funcName, sizeof(funcName), "cmd_%s", cmd);
        for (new i = 4; funcName[i] != '\0'; i++)
        {
            if (funcName[i] >= 'A' && funcName[i] <= 'Z') funcName[i] += 32;
        }
        if (funcidx(funcName) != -1)
        {
            CallLocalFunction(funcName, "is", playerid, params);
        }
        else
        {
            ChatUi_Push(playerid, "all", "red", "Sistem", "INFO", "Perintah tidak ditemukan. Gunakan tombol T untuk semua alias perintah.");
        }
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
