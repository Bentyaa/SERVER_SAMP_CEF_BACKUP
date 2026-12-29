// Authentication is opened only by the loading gate. Never accept a client account ID.
static gNonce[MAX_PLAYERS][65];

stock bool:Auth_Current(playerid, epoch)
{
    return IsPlayerConnected(playerid) && epoch == gSessionEpoch[playerid] && gPlayer[playerid][pLoginOpen]
        && !gPlayer[playerid][pLoadingOpen] && !gPlayer[playerid][pAccountAuthed] && Db_IsConnected();
}

stock Auth_Reject(playerid)
{
    gPlayer[playerid][pAuthPending] = false;
    gNonce[playerid][0] = '\0';
    CEF_EmitEvent(playerid, BROWSER_ID_LOGIN, "auth:failed");
    return 1;
}

stock Auth_Account(playerid, epoch, const clause[])
{
    new ip[46], sql[1024];
    GetPlayerIp(playerid, ip, sizeof(ip));
    mysql_format(gDbHandle, sql, sizeof(sql),
        "SELECT u.id,u.username,u.role,u.admin_hidden,COALESCE(u.evo_keys,'') AS bindings FROM users u WHERE " \
        "NOT EXISTS (SELECT 1 FROM bans b WHERE b.active=1 AND (b.expires_at IS NULL OR b.expires_at>NOW()) AND " \
        "(b.user_id=u.id OR (b.user_id IS NULL AND b.ip='%e'))) AND ", ip);
    strcat(sql, clause, sizeof(sql));
    mysql_tquery(gDbHandle, sql, "OnEvoAccount", "ii", playerid, epoch);
    return 1;
}

forward OnCefAuthUiReady(playerid, browserid);
public OnCefAuthUiReady(playerid, browserid)
{
    if (browserid != BROWSER_ID_LOGIN || !Auth_Current(playerid, gSessionEpoch[playerid]) || gPlayer[playerid][pAuthPending]) return 1;
    gPlayer[playerid][pAuthPending] = true;
    gNonce[playerid][0] = '\0';
    #if defined EVO_LOCAL_TEST
        new ip[46];
        GetPlayerIp(playerid, ip, sizeof(ip));
        new bindAddress[46];
        GetConsoleVarAsString("network.bind", bindAddress, sizeof(bindAddress));
        if (!strcmp(ip, "127.0.0.1") && !strcmp(bindAddress, "127.0.0.1") && GetConsoleVarAsInt("network.port") == 7777)
            return Auth_Account(playerid, gSessionEpoch[playerid], "u.username='Evo_Local_Test' AND u.role=0 AND u.discord_id IS NULL");
    #endif
    mysql_tquery(gDbHandle, "SELECT SHA2(CONCAT(UUID(),UUID(),RAND(),NOW(6)),256) AS nonce", "OnEvoNonce", "ii", playerid, gSessionEpoch[playerid]);
    return 1;
}

forward OnEvoNonce(playerid, epoch);
public OnEvoNonce(playerid, epoch)
{
    if (!Auth_Current(playerid, epoch)) return 1;
    if (cache_num_rows() != 1) return Auth_Reject(playerid);
    cache_get_value_name(0, "nonce", gNonce[playerid], 65);
    CEF_EmitEvent(playerid, BROWSER_ID_LOGIN, "auth:nonce", CEF_STR(gNonce[playerid]));
    return 1;
}

forward OnCefEvoTicket(playerid, browserid, const ticket[]);
public OnCefEvoTicket(playerid, browserid, const ticket[])
{
    if (browserid != BROWSER_ID_LOGIN || !Auth_Current(playerid, gSessionEpoch[playerid])
        || !gPlayer[playerid][pAuthPending] || strlen(gNonce[playerid]) != 64 || strlen(ticket) != 64) return 1;
    new digest[65], sql[448];
    SHA256_Hash(ticket, "", digest, sizeof(digest));
    mysql_format(gDbHandle, sql, sizeof(sql),
        "UPDATE evo_tickets SET consumed_at=UTC_TIMESTAMP() WHERE digest=UNHEX('%e') AND challenge=UNHEX('%e') AND consumed_at IS NULL AND expires_at>UTC_TIMESTAMP()",
        digest, gNonce[playerid]);
    gNonce[playerid][0] = '\0';
    mysql_tquery(gDbHandle, sql, "OnEvoClaim", "iis", playerid, gSessionEpoch[playerid], digest);
    return 1;
}

forward OnEvoClaim(playerid, epoch, const digest[]);
public OnEvoClaim(playerid, epoch, const digest[])
{
    if (!Auth_Current(playerid, epoch)) return 1;
    if (cache_affected_rows() != 1) return Auth_Reject(playerid);
    new clause[256];
    mysql_format(gDbHandle, clause, sizeof(clause),
        "u.discord_verified=1 AND u.discord_id IS NOT NULL AND u.id=(SELECT user_id FROM evo_tickets WHERE digest=UNHEX('%e') AND consumed_at IS NOT NULL)", digest);
    return Auth_Account(playerid, epoch, clause);
}

forward OnEvoAccount(playerid, epoch);
public OnEvoAccount(playerid, epoch)
{
    if (!Auth_Current(playerid, epoch)) return 1;
    if (cache_num_rows() != 1) return Auth_Reject(playerid);
    new uid, role, hidden, bindings[97];
    cache_get_value_name_int(0, "id", uid);
    if (uid <= 0) return Auth_Reject(playerid);
    for (new i; i < MAX_PLAYERS; ++i)
        if (gPlayer[i][pAccountAuthed] && gPlayer[i][pUserId] == uid && IsPlayerConnected(i)) return Auth_Reject(playerid);
    cache_get_value_name_int(0, "role", role);
    cache_get_value_name_int(0, "admin_hidden", hidden);
    cache_get_value_name(0, "username", gPlayer[playerid][pAccountName], MAX_PLAYER_NAME + 1);
    cache_get_value_name(0, "bindings", bindings, sizeof(bindings));
    gPlayer[playerid][pUserId] = uid;
    gPlayer[playerid][pAdminLevel] = Admin_ClampLevel(role);
    gPlayer[playerid][pAdminHidden] = (hidden != 0 && gPlayer[playerid][pAdminLevel] >= gAdminActionMinLevel[ACT_AHIDE_STAFF]);
    gPlayer[playerid][pMaxChars] = DEFAULT_PLAYER_MAX_CHARS;
    gPlayer[playerid][pAuthPending] = false;
    gPlayer[playerid][pAccountAuthed] = true;
    Evo_LoadKeys(playerid, bindings);
    new ip[46], upd[256];
    GetPlayerIp(playerid, ip, sizeof(ip));
    mysql_format(gDbHandle, upd, sizeof(upd), "UPDATE users SET last_login_at=NOW(), last_ip='%e', last_serial=NULLIF('%e','') WHERE id=%d",
        ip, gAdminState[playerid][asSerial], uid);
    mysql_tquery(gDbHandle, upd);
    Db_AuditLog("auth", "login", uid, 0, 0, 0, "EVOSTATE login");
    CefBridge_CloseLogin(playerid);
    CefBridge_OpenCharSelect(playerid);
    return 1;
}
