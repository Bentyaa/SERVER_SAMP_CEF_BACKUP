#if defined _SRC_VOICE_SYSTEM_INC
    #endinput
#endif
#define _SRC_VOICE_SYSTEM_INC

// ============================================================================
// Sistem Voice Spasial (SampVoice) & Radio HT CEF (BROWSER_ID_RADIO = 1029)
// - Kompatibel compile-safe tanpa biner sampvoice.inc terpasang.
// - Saat sampvoice.inc + plugin sampvoice.so (0.3.DL-R1/open.mp) dipasang,
//   blok `#if defined _sampvoice_included` otomatis mengaktifkan stream audio
//   spasial (Bisik 5m / Normal 15m / Teriak 35m) & kanal frekuensi radio HT.
// - Frekuensi 101..108 MHz terkunci eksklusif untuk Faksi 1..8 (anti-bypass).
// ============================================================================

#define VOICE_RANGE_WHISPER         0
#define VOICE_RANGE_NORMAL          1
#define VOICE_RANGE_SHOUT           2

#define VOICE_DIST_WHISPER          5.0
#define VOICE_DIST_NORMAL           15.0
#define VOICE_DIST_SHOUT            35.0

#define VOICE_RADIO_MIN_FREQ        1
#define VOICE_RADIO_MAX_FREQ        999
#define VOICE_RADIO_FACTION_BASE    100 // 101..108 = Faksi 1..8
#define VOICE_RADIO_FACTION_MAX     108

#define VOICE_KEY_LOCAL_PTT         0x42 // B
#define VOICE_KEY_LOCAL_ALT         0x5A // Z
#define VOICE_KEY_RADIO_PTT         0x4E // N

#define INV_ITEM_RADIO_HT           101

static bool:gVoiceInitialized = false;
static gVoiceRange[MAX_PLAYERS];
static bool:gVoiceMuted[MAX_PLAYERS];
static gVoiceLocalKeys[MAX_PLAYERS]; // B = 1, Z = 2
static bool:gVoiceRadioTalking[MAX_PLAYERS];
static bool:gVoiceRadioPower[MAX_PLAYERS];
static gVoiceRadioFreq[MAX_PLAYERS]; // 0 = tidak terhubung

#if defined _sampvoice_included
static SV_DLSTREAM:gVoiceLocalStream[MAX_PLAYERS];
static SV_GSTREAM:gVoiceRadioStreams[VOICE_RADIO_MAX_FREQ + 1];
#endif

stock bool:Voice_IsPluginCompiled()
{
#if defined _sampvoice_included
    return true;
#else
    return false;
#endif
}

stock Float:Voice_GetRangeDistance(rangeMode)
{
    switch (rangeMode)
    {
        case VOICE_RANGE_WHISPER: return VOICE_DIST_WHISPER;
        case VOICE_RANGE_SHOUT:   return VOICE_DIST_SHOUT;
    }
    return VOICE_DIST_NORMAL;
}

stock Voice_GetRangeLabel(rangeMode, out[], outLen)
{
    switch (rangeMode)
    {
        case VOICE_RANGE_WHISPER: format(out, outLen, "Bisik (5m)");
        case VOICE_RANGE_SHOUT:   format(out, outLen, "Teriak (35m)");
        default:                  format(out, outLen, "Normal (15m)");
    }
}

stock bool:Voice_CanAccessFreq(playerid, freq)
{
    if (freq < VOICE_RADIO_MIN_FREQ || freq > VOICE_RADIO_MAX_FREQ) return false;
    if (freq > VOICE_RADIO_FACTION_BASE && freq <= VOICE_RADIO_FACTION_MAX)
    {
        new reqFaction = freq - VOICE_RADIO_FACTION_BASE;
        if (gPlayer[playerid][pAdminLevel] >= 3) return true; // Senior Admin+ boleh pantau
        return (gPlayer[playerid][pFactionId] == reqFaction);
    }
    return true;
}

stock Voice_CountChannelMembers(freq)
{
    if (freq < VOICE_RADIO_MIN_FREQ || freq > VOICE_RADIO_MAX_FREQ) return 0;
    new cnt = 0;
    for (new idx = 0; idx < gConnectedCount; idx++)
    {
        new pid = gConnectedPlayers[idx];
        if (IsPlayerConnected(pid) && gPlayer[pid][pLoggedIn] && gVoiceRadioPower[pid] && gVoiceRadioFreq[pid] == freq)
        {
            cnt++;
        }
    }
    return cnt;
}

// The UDP plugin can become available after OnPlayerConnect.
stock Voice_EnsureLocal(playerid)
{
    #if defined _sampvoice_included
        if (SvGetVersion(playerid) == SV_NULL || SvHasMicro(playerid) != SV_TRUE) return 0;
        if (gVoiceLocalStream[playerid] == SV_NULL) {
            SvAddKey(playerid, gEvoKeys[playerid][EK_PTT]);
            SvAddKey(playerid, VOICE_KEY_LOCAL_ALT);
            SvAddKey(playerid, gEvoKeys[playerid][EK_RADIO_PTT]);
            Voice_RebuildLocalStream(playerid);
        }
        return gVoiceLocalStream[playerid] != SV_NULL;
    #else
        return 0;
    #endif
}

stock Voice_PushPause(playerid)
{
    if (!gPlayer[playerid][pPauseMenuOpen]) return 0;
    new status = 0;
    #if defined _sampvoice_included
        if (SvGetVersion(playerid) != SV_NULL)
            status = SvHasMicro(playerid) == SV_TRUE ? 2 : 1;
    #endif
    CEF_EmitEvent(playerid, BROWSER_ID_PAUSE, "pause:voiceState",
        CEF_INT(status), CEF_INT(gVoiceRange[playerid]), CEF_INT(gVoiceMuted[playerid]),
        CEF_INT(gVoiceLocalKeys[playerid] != 0 || gVoiceRadioTalking[playerid]));
    return status;
}

forward OnCefPauseVoice(playerid, browserid, action);
public OnCefPauseVoice(playerid, browserid, action)
{
    if (browserid != BROWSER_ID_PAUSE || !gPlayer[playerid][pPauseMenuOpen] || !gPlayer[playerid][pLoggedIn]) return 1;
    if (action == -1) {
        Voice_EnsureLocal(playerid);
        #if defined EVO_LOCAL_TEST
            printf("[EVO] Voice probe playerid=%d version=%d mic=%d", playerid, _:SvGetVersion(playerid), _:SvHasMicro(playerid));
        #endif
        Voice_PushPause(playerid);
        return 1;
    }
    #if defined _sampvoice_included
        if (!Voice_EnsureLocal(playerid)) { Voice_PushPause(playerid); return 1; }
        if (action == 3) Voice_ToggleMute(playerid);
        else if (action >= VOICE_RANGE_WHISPER && action <= VOICE_RANGE_SHOUT) Voice_SetRangeMode(playerid, action);
    #endif
    return 1;
}

stock Voice_SyncHudIndicator(playerid)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS || !IsPlayerConnected(playerid)) return 0;
    Voice_PushPause(playerid);
    if (!gPlayer[playerid][pCefReady] || !gPlayer[playerid][pHudOpen]) return 0;

    new rangeLabel[24];
    Voice_GetRangeLabel(gVoiceRange[playerid], rangeLabel, sizeof(rangeLabel));

    new payload[224];
    format(payload, sizeof(payload),
        "{\"range\":%d,\"rangeLabel\":\"%s\",\"muted\":%s,\"talking\":%s,\"radioOn\":%s,\"freq\":%d,\"pluginReady\":%s}",
        gVoiceRange[playerid],
        rangeLabel,
        gVoiceMuted[playerid] ? "true" : "false",
        (gVoiceLocalKeys[playerid] != 0 || gVoiceRadioTalking[playerid]) ? "true" : "false",
        gVoiceRadioPower[playerid] ? "true" : "false",
        gVoiceRadioFreq[playerid],
        Voice_IsPluginCompiled() ? "true" : "false");

    CEF_EmitEvent(playerid, BROWSER_ID_HUD, "hud:voiceState", CEF_STR(payload));
    return 1;
}

forward Voice_SendRadioUiState(playerid);
public Voice_SendRadioUiState(playerid)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS || !IsPlayerConnected(playerid)) return 0;
    if (!gPlayer[playerid][pRadioOpen]) return 0;

    new rangeLabel[24];
    Voice_GetRangeLabel(gVoiceRange[playerid], rangeLabel, sizeof(rangeLabel));
    new members = Voice_CountChannelMembers(gVoiceRadioFreq[playerid]);

    new payload[288];
    format(payload, sizeof(payload),
        "{\"power\":%s,\"freq\":%d,\"members\":%d,\"muted\":%s,\"range\":%d,\"rangeLabel\":\"%s\",\"factionId\":%d,\"pluginReady\":%s}",
        gVoiceRadioPower[playerid] ? "true" : "false",
        gVoiceRadioFreq[playerid],
        members,
        gVoiceMuted[playerid] ? "true" : "false",
        gVoiceRange[playerid],
        rangeLabel,
        gPlayer[playerid][pFactionId],
        Voice_IsPluginCompiled() ? "true" : "false");

    CEF_EmitEvent(playerid, BROWSER_ID_RADIO, "radio:state", CEF_STR(payload));
    return 1;
}

stock Voice_DetachRadioStream(playerid)
{
    gVoiceRadioTalking[playerid] = false;
#if defined _sampvoice_included
    new curFreq = gVoiceRadioFreq[playerid];
    if (curFreq >= VOICE_RADIO_MIN_FREQ && curFreq <= VOICE_RADIO_MAX_FREQ && gVoiceRadioStreams[curFreq] != SV_NULL)
    {
        SvDetachListenerFromStream(gVoiceRadioStreams[curFreq], playerid);
        SvDetachSpeakerFromStream(gVoiceRadioStreams[curFreq], playerid);
    }
#else
    #pragma unused playerid
#endif
}

stock Voice_AttachRadioStream(playerid, freq)
{
#if defined _sampvoice_included
    if (freq < VOICE_RADIO_MIN_FREQ || freq > VOICE_RADIO_MAX_FREQ) return 0;
    if (gVoiceRadioStreams[freq] == SV_NULL)
    {
        new streamName[16] = "RadioHT";
        gVoiceRadioStreams[freq] = SvCreateGStream(0x38BDF8FF, streamName);
    }
    if (gVoiceRadioStreams[freq] != SV_NULL)
    {
        SvAttachListenerToStream(gVoiceRadioStreams[freq], playerid);
    }
    return 1;
#else
    #pragma unused playerid, freq
    return 1;
#endif
}

stock Voice_RebuildLocalStream(playerid)
{
#if defined _sampvoice_included
    if (SvGetVersion(playerid) == SV_NULL) return;
    if (gVoiceLocalStream[playerid] != SV_NULL)
    {
        SvUpdateDistanceForLStream(gVoiceLocalStream[playerid], Voice_GetRangeDistance(gVoiceRange[playerid]));
        return;
    }
    if (SvHasMicro(playerid) == SV_TRUE)
    {
        new streamName[16] = "LocalVoice";
        gVoiceLocalStream[playerid] = SvCreateDLStreamAtPlayer(Voice_GetRangeDistance(gVoiceRange[playerid]), SV_INFINITY, playerid, 0xF0C850FF, streamName);
    }
#else
    #pragma unused playerid
#endif
}

stock Voice_InitAll()
{
    if (gVoiceInitialized) return 1;
    gVoiceInitialized = true;
#if defined _sampvoice_included
    SvInit(6000);
    for (new f = 0; f <= VOICE_RADIO_MAX_FREQ; f++)
    {
        gVoiceRadioStreams[f] = SV_NULL;
    }
    for (new i = 0; i < MAX_PLAYERS; i++)
    {
        gVoiceLocalStream[i] = SV_NULL;
    }
    print("[VOICE] SampVoice open.mp component aktif (spasial B/Z + radio HT N 1..999 MHz, bitrate=6000).");
#else
    print("[VOICE] Modul Voice & Radio HT CEF siap (mode fallback; pasang sampvoice.inc + sampvoice.so untuk audio live).");
#endif
    return 1;
}

stock Voice_DestroyAll()
{
    gVoiceInitialized = false;
#if defined _sampvoice_included
    for (new f = 0; f <= VOICE_RADIO_MAX_FREQ; f++)
    {
        if (gVoiceRadioStreams[f] != SV_NULL)
        {
            SvDetachAllListenersFromStream(gVoiceRadioStreams[f]);
            SvDetachAllSpeakersFromStream(gVoiceRadioStreams[f]);
            SvDeleteStream(gVoiceRadioStreams[f]);
            gVoiceRadioStreams[f] = SV_NULL;
        }
    }
    for (new i = 0; i < MAX_PLAYERS; i++)
    {
        if (gVoiceLocalStream[i] != SV_NULL)
        {
            SvDetachAllListenersFromStream(gVoiceLocalStream[i]);
            SvDetachAllSpeakersFromStream(gVoiceLocalStream[i]);
            SvDeleteStream(gVoiceLocalStream[i]);
            gVoiceLocalStream[i] = SV_NULL;
        }
    }
#endif
    return 1;
}

forward Evo_RebindVoice(playerid, localKey, radioKey);
public Evo_RebindVoice(playerid, localKey, radioKey)
{
    #if defined _sampvoice_included
        if (SvGetVersion(playerid) != SV_NULL && SvHasMicro(playerid) == SV_TRUE)
        {
            OnPlayerActivationKeyRelease(playerid, gEvoKeys[playerid][EK_PTT]);
            OnPlayerActivationKeyRelease(playerid, gEvoKeys[playerid][EK_RADIO_PTT]);
            SvRemoveKey(playerid, gEvoKeys[playerid][EK_PTT]);
            SvRemoveKey(playerid, gEvoKeys[playerid][EK_RADIO_PTT]);
            SvAddKey(playerid, localKey);
            SvAddKey(playerid, radioKey);
        }
    #endif
    return 1;
}

stock Voice_OnPlayerConnect(playerid)
{
    gVoiceRange[playerid] = VOICE_RANGE_NORMAL;
    gVoiceMuted[playerid] = false;
    gVoiceLocalKeys[playerid] = 0;
    gVoiceRadioTalking[playerid] = false;
    gVoiceRadioPower[playerid] = false;
    gVoiceRadioFreq[playerid] = 0;

#if defined _sampvoice_included
    gVoiceLocalStream[playerid] = SV_NULL;
    if (SvGetVersion(playerid) != SV_NULL)
    {
        SvMutePlayerDisable(playerid);
        if (SvHasMicro(playerid) == SV_TRUE)
        {
            SvAddKey(playerid, gEvoKeys[playerid][EK_PTT]);
            SvAddKey(playerid, VOICE_KEY_LOCAL_ALT);
            SvAddKey(playerid, gEvoKeys[playerid][EK_RADIO_PTT]);
            Voice_RebuildLocalStream(playerid);
        }
    }
#endif
    return 1;
}

stock Voice_OnPlayerDisconnect(playerid)
{
    Voice_DetachRadioStream(playerid);
#if defined _sampvoice_included
    if (SvGetVersion(playerid) != SV_NULL)
    {
        SvRemoveAllKeys(playerid);
    }
    if (gVoiceLocalStream[playerid] != SV_NULL)
    {
        SvDetachAllListenersFromStream(gVoiceLocalStream[playerid]);
        SvDetachAllSpeakersFromStream(gVoiceLocalStream[playerid]);
        SvDeleteStream(gVoiceLocalStream[playerid]);
        gVoiceLocalStream[playerid] = SV_NULL;
    }
#endif
    gVoiceRange[playerid] = VOICE_RANGE_NORMAL;
    gVoiceMuted[playerid] = false;
    gVoiceLocalKeys[playerid] = 0;
    gVoiceRadioTalking[playerid] = false;
    gVoiceRadioPower[playerid] = false;
    gVoiceRadioFreq[playerid] = 0;
    return 1;
}

stock bool:Voice_SetFrequency(playerid, freq)
{
    if (freq < VOICE_RADIO_MIN_FREQ || freq > VOICE_RADIO_MAX_FREQ)
    {
        Hud_Notify(playerid, "error", "Radio HT", "Frekuensi harus antara 1 sampai 999 MHz.", 3500);
        return false;
    }
    if (!Voice_CanAccessFreq(playerid, freq))
    {
        Hud_Notify(playerid, "error", "Radio HT", "Frekuensi 101-108 MHz terenkripsi khusus anggota faksi terkait.", 4000);
        return false;
    }

    Voice_DetachRadioStream(playerid);
    gVoiceRadioFreq[playerid] = freq;
    gVoiceRadioPower[playerid] = true;
    Voice_AttachRadioStream(playerid, freq);

    new msg[96];
    format(msg, sizeof(msg), "Radio HT terhubung ke frekuensi %d MHz.", freq);
    Hud_Notify(playerid, "success", "Radio HT", msg, 3000);
    Voice_SyncHudIndicator(playerid);
    Voice_SendRadioUiState(playerid);
    return true;
}

stock Voice_SetRadioPower(playerid, bool:powerOn)
{
    if (!powerOn)
    {
        Voice_DetachRadioStream(playerid);
        gVoiceRadioPower[playerid] = false;
        Hud_Notify(playerid, "info", "Radio HT", "Radio HT dimatikan.", 2500);
    }
    else
    {
        gVoiceRadioPower[playerid] = true;
        if (gVoiceRadioFreq[playerid] >= VOICE_RADIO_MIN_FREQ)
        {
            Voice_AttachRadioStream(playerid, gVoiceRadioFreq[playerid]);
        }
        Hud_Notify(playerid, "success", "Radio HT", "Radio HT dinyalakan.", 2500);
    }
    Voice_SyncHudIndicator(playerid);
    Voice_SendRadioUiState(playerid);
    return 1;
}

stock Voice_SetRangeMode(playerid, rangeMode)
{
    if (rangeMode < VOICE_RANGE_WHISPER || rangeMode > VOICE_RANGE_SHOUT)
    {
        rangeMode = VOICE_RANGE_NORMAL;
    }
    gVoiceRange[playerid] = rangeMode;
    Voice_RebuildLocalStream(playerid);

    new lbl[24], msg[72];
    Voice_GetRangeLabel(rangeMode, lbl, sizeof(lbl));
    format(msg, sizeof(msg), "Jarak suara diubah ke %s.", lbl);
    Hud_Notify(playerid, "info", "Voice", msg, 2500);
    Voice_SyncHudIndicator(playerid);
    Voice_SendRadioUiState(playerid);
    return 1;
}

stock Voice_ToggleMute(playerid)
{
    gVoiceMuted[playerid] = !gVoiceMuted[playerid];
    if (gVoiceMuted[playerid])
    {
        gVoiceLocalKeys[playerid] = 0;
        gVoiceRadioTalking[playerid] = false;
#if defined _sampvoice_included
        if (SvGetVersion(playerid) != SV_NULL)
        {
            SvMutePlayerEnable(playerid);
        }
        if (gVoiceLocalStream[playerid] != SV_NULL)
        {
            SvDetachSpeakerFromStream(gVoiceLocalStream[playerid], playerid);
        }
        new curFreq = gVoiceRadioFreq[playerid];
        if (curFreq >= VOICE_RADIO_MIN_FREQ && curFreq <= VOICE_RADIO_MAX_FREQ && gVoiceRadioStreams[curFreq] != SV_NULL)
        {
            SvDetachSpeakerFromStream(gVoiceRadioStreams[curFreq], playerid);
        }
#endif
        Hud_Notify(playerid, "warning", "Voice", "Mikrofon dibisukan (Muted).", 2500);
    }
    else
    {
#if defined _sampvoice_included
        if (SvGetVersion(playerid) != SV_NULL)
        {
            SvMutePlayerDisable(playerid);
        }
#endif
        Hud_Notify(playerid, "success", "Voice", "Mikrofon diaktifkan kembali.", 2500);
    }
    Voice_SyncHudIndicator(playerid);
    Voice_SendRadioUiState(playerid);
    return 1;
}

#if defined _sampvoice_included
public SV_VOID:OnPlayerActivationKeyPress(SV_UINT:playerid, SV_UINT:keyid)
{
    if (!IsPlayerConnected(playerid) || !gPlayer[playerid][pLoggedIn] || gVoiceMuted[playerid]
        || gPlayer[playerid][pPauseMenuOpen] || gPlayer[playerid][pChatUiFocused]) return;
    if ((keyid == gEvoKeys[playerid][EK_PTT] || keyid == VOICE_KEY_LOCAL_ALT) && gVoiceLocalStream[playerid] != SV_NULL)
    {
        if (!gVoiceLocalKeys[playerid] && !SvAttachSpeakerToStream(gVoiceLocalStream[playerid], playerid)) return;
        gVoiceLocalKeys[playerid] |= (keyid == gEvoKeys[playerid][EK_PTT] ? 1 : 2);
        Voice_SyncHudIndicator(playerid);
    }
    else if (keyid == gEvoKeys[playerid][EK_RADIO_PTT] && gVoiceRadioPower[playerid])
    {
        new curFreq = gVoiceRadioFreq[playerid];
        if (curFreq >= VOICE_RADIO_MIN_FREQ && curFreq <= VOICE_RADIO_MAX_FREQ && gVoiceRadioStreams[curFreq] != SV_NULL)
        {
            gVoiceRadioTalking[playerid] = SvAttachSpeakerToStream(gVoiceRadioStreams[curFreq], playerid);
            Voice_SyncHudIndicator(playerid);
        }
    }
}

public SV_VOID:OnPlayerActivationKeyRelease(SV_UINT:playerid, SV_UINT:keyid)
{
    if (!IsPlayerConnected(playerid)) return;
    if (keyid == gEvoKeys[playerid][EK_PTT] || keyid == VOICE_KEY_LOCAL_ALT)
    {
        gVoiceLocalKeys[playerid] &= ~(keyid == gEvoKeys[playerid][EK_PTT] ? 1 : 2);
        if (!gVoiceLocalKeys[playerid] && gVoiceLocalStream[playerid] != SV_NULL)
            SvDetachSpeakerFromStream(gVoiceLocalStream[playerid], playerid);
    }
    else if (keyid == gEvoKeys[playerid][EK_RADIO_PTT])
    {
        gVoiceRadioTalking[playerid] = false;
        new curFreq = gVoiceRadioFreq[playerid];
        if (curFreq >= VOICE_RADIO_MIN_FREQ && curFreq <= VOICE_RADIO_MAX_FREQ && gVoiceRadioStreams[curFreq] != SV_NULL)
        {
            SvDetachSpeakerFromStream(gVoiceRadioStreams[curFreq], playerid);
        }
    }
    Voice_SyncHudIndicator(playerid);
}
#endif

// ============================================================================
// Bridge Callbacks dari CefBridge (BROWSER_ID_RADIO = 1029)
// ============================================================================

forward Voice_OnRadioUiAction(playerid, const action[], value);
public Voice_OnRadioUiAction(playerid, const action[], value)
{
    if (!IsPlayerConnected(playerid) || !gPlayer[playerid][pLoggedIn]) return 1;

    if (!strcmp(action, "power", true))
    {
        Voice_SetRadioPower(playerid, value != 0);
    }
    else if (!strcmp(action, "freq", true))
    {
        Voice_SetFrequency(playerid, value);
    }
    else if (!strcmp(action, "range", true))
    {
        Voice_SetRangeMode(playerid, value);
    }
    else if (!strcmp(action, "mute", true))
    {
        Voice_ToggleMute(playerid);
    }
    else if (!strcmp(action, "disconnect", true))
    {
        Voice_DetachRadioStream(playerid);
        gVoiceRadioFreq[playerid] = 0;
        gVoiceRadioPower[playerid] = false;
        Hud_Notify(playerid, "info", "Radio HT", "Terputus dari frekuensi radio.", 2500);
        Voice_SyncHudIndicator(playerid);
        Voice_SendRadioUiState(playerid);
    }
    return 1;
}

// ============================================================================
// Commands (Pawn.CMD)
// ============================================================================

CMD:radio(playerid, params[])
{
    #pragma unused params
    if (!gPlayer[playerid][pLoggedIn] || !gPlayer[playerid][pSpawned]) return 1;
    if (gPlayer[playerid][pRadioOpen])
    {
        CefBridge_CloseRadio(playerid);
        return 1;
    }
    if (gPlayer[playerid][pFactionId] == 0 && gPlayer[playerid][pAdminLevel] < 1 && Inv_CountItem(playerid, INV_ITEM_RADIO_HT) <= 0)
    {
        Hud_Notify(playerid, "warning", "Radio HT", "Anda membutuhkan item Radio HT (#101) untuk membuka perangkat radio.", 4000);
        return 1;
    }
    CefBridge_OpenRadio(playerid);
    return 1;
}
alias:radio("ht")

CMD:frek(playerid, params[])
{
    if (!gPlayer[playerid][pLoggedIn] || !gPlayer[playerid][pSpawned]) return 1;
    new freq;
    if (sscanf(params, "d", freq))
    {
        SendClientMessage(playerid, COLOR_INFO, "[RADIO] Gunakan: /frek [1-999] (atau /radio untuk membuka UI HT).");
        return 1;
    }
    if (gPlayer[playerid][pFactionId] == 0 && gPlayer[playerid][pAdminLevel] < 1 && Inv_CountItem(playerid, INV_ITEM_RADIO_HT) <= 0)
    {
        Hud_Notify(playerid, "warning", "Radio HT", "Anda tidak memiliki Radio HT (#101).", 3500);
        return 1;
    }
    Voice_SetFrequency(playerid, freq);
    return 1;
}
alias:frek("freq")

CMD:vrange(playerid, params[])
{
    #pragma unused params
    if (!gPlayer[playerid][pLoggedIn] || !gPlayer[playerid][pSpawned]) return 1;
    new nextMode = (gVoiceRange[playerid] + 1) % 3;
    Voice_SetRangeMode(playerid, nextMode);
    return 1;
}
alias:vrange("suara")

CMD:vmute(playerid, params[])
{
    #pragma unused params
    if (!gPlayer[playerid][pLoggedIn] || !gPlayer[playerid][pSpawned]) return 1;
    Voice_ToggleMute(playerid);
    return 1;
}

CMD:vradio(playerid, params[])
{
    if (!gPlayer[playerid][pLoggedIn] || !gPlayer[playerid][pSpawned]) return 1;
    if (!gVoiceRadioPower[playerid] || gVoiceRadioFreq[playerid] < VOICE_RADIO_MIN_FREQ)
    {
        Hud_Notify(playerid, "warning", "Radio HT", "Nyalakan Radio HT dan pilih frekuensi dulu (/radio atau /frek).", 3500);
        return 1;
    }
    if (isnull(params))
    {
        SendClientMessage(playerid, COLOR_INFO, "[RADIO] Gunakan: /vradio [pesan]");
        return 1;
    }
    new msg[160], freq = gVoiceRadioFreq[playerid];
    format(msg, sizeof(msg), "[HT %d MHz] %s: %s", freq, gPlayer[playerid][pCharName], params);
    for (new idx = 0; idx < gConnectedCount; idx++)
    {
        new pid = gConnectedPlayers[idx];
        if (IsPlayerConnected(pid) && gPlayer[pid][pLoggedIn] && gVoiceRadioPower[pid] && gVoiceRadioFreq[pid] == freq)
        {
            SendClientMessage(pid, 0x7DD3FCFF, msg);
        }
    }
    return 1;
}
alias:vradio("rt")
