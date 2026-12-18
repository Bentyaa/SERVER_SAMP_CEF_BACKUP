// Wire order matches pages/pause/preferences.js. Physical VK -> canonical action.
enum {
    EK_PHONE, EK_BAG, EK_DUCK, EK_PTT, EK_RADIO_PTT, EK_RADIO, EK_TARGET,
    EK_ENGINE, EK_LOCK, EK_BELT, EK_RADIAL, EK_EMOTE, EK_CHAT, EK_PAUSE, EK_COUNT
};
static const gEvoDefaults[EK_COUNT] = {77,113,67,66,78,82,18,162,76,74,112,114,84,27};
new gEvoKeys[MAX_PLAYERS][EK_COUNT];
static bool:gEvoSaving[MAX_PLAYERS];

stock Evo_DefaultKeys(playerid)
{
    gEvoSaving[playerid] = false;
    for (new i; i < EK_COUNT; ++i) gEvoKeys[playerid][i] = gEvoDefaults[i];
}

stock bool:Evo_ParseKeys(const raw[], outKeys[], bool:legacy = false)
{
    new pos, value, digits;
    for (new i; ; i++)
    {
        if (i >= 96) return false;
        if (raw[i] >= '0' && raw[i] <= '9')
        {
            if (++digits > 3) return false;
            value = value * 10 + raw[i] - '0';
            continue;
        }
        if (!digits || pos >= EK_COUNT || (raw[i] && raw[i] != ',')) return false;
        if (legacy && pos == EK_TARGET && value == 2) value = 18; // Old RMB activation -> ALT
        new bool:letter = value >= 65 && value <= 90;
        if (!letter && !(value >= 112 && value <= 123 && value != 115 && value != 117)
            && value != gEvoDefaults[pos]) return false;
        if (pos == EK_DUCK && !letter) return false;
        switch (value) {
            case 65,68,69,70,75,83,87,88,90: return false; // movement, E, vehicle entry, wardrobe, carry, alt PTT
        }
        for (new j; j < pos; ++j) if (outKeys[j] == value) return false;
        outKeys[pos++] = value;
        if (!raw[i]) break;
        digits = value = 0;
    }
    return pos == EK_COUNT;
}

stock Evo_KeyState(playerid, bool:ok)
{
    new payload[96], part[6];
    for (new i; i < EK_COUNT; ++i) {
        format(part, sizeof(part), "%d", gEvoKeys[playerid][i]);
        if (i) strcat(payload, ",", sizeof(payload));
        strcat(payload, part, sizeof(payload));
    }
    CEF_EmitEvent(playerid, BROWSER_ID_PAUSE, "pause:keys", CEF_INT(gPlayer[playerid][pUserId]), CEF_STR(payload), CEF_INT(ok));
}

stock Evo_LoadKeys(playerid, const raw[])
{
    new values[EK_COUNT];
    if (!Evo_ParseKeys(raw, values, true)) return 0;
    for (new i; i < EK_COUNT; ++i) {
        if (gEvoKeys[playerid][i] != gEvoDefaults[i])
            CEF_EnableKey(playerid, gEvoKeys[playerid][i], false);
    }
    CallLocalFunction("Evo_RebindVoice", "iii", playerid, values[EK_PTT], values[EK_RADIO_PTT]);
    for (new i; i < EK_COUNT; ++i) gEvoKeys[playerid][i] = values[i];
    return 1;
}

forward OnEvoSaveKeys(playerid, browserid, const raw[]);
public OnEvoSaveKeys(playerid, browserid, const raw[])
{
    if (browserid != BROWSER_ID_PAUSE || !gPlayer[playerid][pPauseMenuOpen] || !gPlayer[playerid][pLoggedIn] || gEvoSaving[playerid]) return 1;
    new keys[EK_COUNT];
    if (!Db_IsConnected() || !Evo_ParseKeys(raw, keys)) {
        Evo_KeyState(playerid, false);
        return 1;
    }
    new sql[224];
    mysql_format(gDbHandle, sql, sizeof(sql), "UPDATE users SET evo_keys='%e' WHERE id=%d", raw, gPlayer[playerid][pUserId]);
    if (!mysql_tquery(gDbHandle, sql, "OnEvoKeysSaved", "iis", playerid, gSessionEpoch[playerid], raw))
        Evo_KeyState(playerid, false);
    else gEvoSaving[playerid] = true;
    return 1;
}

forward OnEvoKeysSaved(playerid, epoch, const raw[]);
public OnEvoKeysSaved(playerid, epoch, const raw[])
{
    if (!IsPlayerConnected(playerid) || epoch != gSessionEpoch[playerid]) return 1;
    new query[112];
    mysql_format(gDbHandle, query, sizeof(query), "SELECT evo_keys FROM users WHERE id=%d LIMIT 1", gPlayer[playerid][pUserId]);
    if (!mysql_tquery(gDbHandle, query, "OnEvoKeysVerified", "iis", playerid, epoch, raw)) {
        gEvoSaving[playerid] = false;
        if (gPlayer[playerid][pPauseMenuOpen]) Evo_KeyState(playerid, false);
    }
    return 1;
}

forward OnEvoKeysVerified(playerid, epoch, const raw[]);
public OnEvoKeysVerified(playerid, epoch, const raw[])
{
    if (!IsPlayerConnected(playerid) || epoch != gSessionEpoch[playerid]) return 1;
    gEvoSaving[playerid] = false;
    new persisted[97];
    if (cache_num_rows() == 1) cache_get_value_name(0, "evo_keys", persisted, sizeof(persisted));
    if (!persisted[0] || strcmp(persisted, raw) || !Evo_LoadKeys(playerid, persisted)) {
        if (gPlayer[playerid][pPauseMenuOpen]) Evo_KeyState(playerid, false);
        return 1;
    }
    #if defined EVO_LOCAL_TEST
        printf("[EVO] Keybinds DB verified playerid=%d", playerid);
    #endif
    CallLocalFunction("CefBridge_SyncEscapeCapture", "i", playerid);
    CEF_EmitEvent(playerid, BROWSER_ID_HUD, "evo:crouch", CEF_INT(gEvoKeys[playerid][EK_DUCK]));
    if (gPlayer[playerid][pPauseMenuOpen]) Evo_KeyState(playerid, true);
    return 1;
}

stock Evo_Capture(playerid, bool:active)
{
    for (new i; i < EK_COUNT; ++i) {
        if (i == EK_DUCK || i == EK_PTT || i == EK_RADIO_PTT) continue;
        // R and J have no legacy capture entry. Register their defaults too.
        if (i != EK_RADIO && i != EK_BELT && gEvoKeys[playerid][i] == gEvoDefaults[i]) continue;
        CEF_EnableKey(playerid, gEvoKeys[playerid][i], active || (i == EK_BAG && gPlayer[playerid][pInvOpen])
            || (i == EK_RADIAL && gPlayer[playerid][pRadialOpen]) || (i == EK_EMOTE && gPlayer[playerid][pRadialOpen]));
    }
}

stock Evo_MapKey(playerid, key)
{
    if (key == 18) return -1; // Default ALT uses KEY_WALK, never translated from WM_SYSKEYDOWN.
    if (key == 17) key = 162;
    for (new i; i < EK_COUNT; ++i)
        if (key == gEvoKeys[playerid][i]) return gEvoDefaults[i];
    for (new i; i < EK_COUNT; ++i)
        if (key == gEvoDefaults[i]) return -1;
    return key;
}
