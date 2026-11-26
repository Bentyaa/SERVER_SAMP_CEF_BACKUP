#if defined _SRC_CORE_DATABASE_INC
    #endinput
#endif
#define _SRC_CORE_DATABASE_INC

new MySQL:gDbHandle = MYSQL_INVALID_HANDLE;
new bool:gDbConnected = false;
new bool:gDevOfflineAuth = false;
new gDevOfflinePass[65] = "";

stock static TrimIniValue(str[])
{
    new len = strlen(str);
    while (len > 0 && (str[len - 1] == '\r' || str[len - 1] == '\n' || str[len - 1] == ' ' || str[len - 1] == '\t'))
    {
        str[--len] = '\0';
    }
    new start = 0;
    while (str[start] == ' ' || str[start] == '\t')
    {
        start++;
    }
    if (start > 0)
    {
        new i = 0;
        while (str[start + i] != '\0')
        {
            str[i] = str[start + i];
            i++;
        }
        str[i] = '\0';
    }
}

stock bool:Db_IsConnected()
{
    return (gDbConnected && gDbHandle != MYSQL_INVALID_HANDLE && mysql_errno(gDbHandle) == 0);
}

stock bool:Db_IsDevOfflineAuthEnabled()
{
    return (gDevOfflineAuth && gDevOfflinePass[0] != '\0');
}

stock bool:Db_CheckDevOfflinePass(const password[])
{
    return (Db_IsDevOfflineAuthEnabled() && !strcmp(password, gDevOfflinePass, false));
}

stock bool:Db_Init()
{
    mysql_log(ERROR | WARNING);
    gDevOfflineAuth = false;
    gDevOfflinePass[0] = '\0';

    if (!fexist("db.ini"))
    {
        print("[DB] PERINGATAN: scriptfiles/db.ini tidak ditemukan. Salin dari db.example.ini untuk mengaktifkan MySQL.");
        gDbConnected = false;
        return false;
    }

    new host[64] = "127.0.0.1";
    new user[64] = "root";
    new pass[128] = "";
    new database[64] = "samp_cef_rp";
    new port = 3306;
    new autoReconnect = 1;
    new poolSize = 2;

    new File:fh = fopen("db.ini", io_read);
    if (!fh)
    {
        print("[DB] ERROR: Gagal membuka scriptfiles/db.ini.");
        gDbConnected = false;
        return false;
    }

    new line[256], key[64], val[192];
    while (fread(fh, line))
    {
        TrimIniValue(line);
        if (line[0] == '\0' || line[0] == '#' || line[0] == ';')
        {
            continue;
        }
        new eq = strfind(line, "=");
        if (eq == -1)
        {
            continue;
        }
        strmid(key, line, 0, eq, sizeof(key));
        strmid(val, line, eq + 1, strlen(line), sizeof(val));
        TrimIniValue(key);
        TrimIniValue(val);

        if (!strcmp(key, "hostname", true)) format(host, sizeof(host), "%s", val);
        else if (!strcmp(key, "username", true)) format(user, sizeof(user), "%s", val);
        else if (!strcmp(key, "password", true)) format(pass, sizeof(pass), "%s", val);
        else if (!strcmp(key, "database", true)) format(database, sizeof(database), "%s", val);
        else if (!strcmp(key, "server_port", true)) port = strval(val);
        else if (!strcmp(key, "auto_reconnect", true)) autoReconnect = strval(val);
        else if (!strcmp(key, "pool_size", true)) poolSize = strval(val);
        else if (!strcmp(key, "dev_offline_auth", true)) gDevOfflineAuth = (strval(val) != 0);
        else if (!strcmp(key, "dev_offline_pass", true)) format(gDevOfflinePass, sizeof(gDevOfflinePass), "%s", val);
    }
    fclose(fh);

    if (Db_IsDevOfflineAuthEnabled())
    {
        print("[AUTH][PERINGATAN] Flag dev_offline_auth=1 aktif di db.ini. Matikan (0) sebelum produksi!");
    }

    new MySQLOpt:opt = mysql_init_options();
    mysql_set_option(opt, AUTO_RECONNECT, autoReconnect != 0);
    mysql_set_option(opt, SERVER_PORT, port);
    mysql_set_option(opt, POOL_SIZE, poolSize > 0 ? poolSize : 2);

    gDbHandle = mysql_connect(host, user, pass, database, opt);
    if (gDbHandle == MYSQL_INVALID_HANDLE || mysql_errno(gDbHandle) != 0)
    {
        new errMsg[128];
        mysql_error(errMsg, sizeof(errMsg), gDbHandle);
        printf("[DB] ERROR koneksi MySQL ke %s:%d/%s -> %s", host, port, database, errMsg);
        gDbConnected = false;
        return false;
    }

    mysql_set_charset("utf8mb4", gDbHandle);
    gDbConnected = true;
    printf("[DB] Terhubung ke MySQL (%s:%d / %s).", host, port, database);
    return true;
}

stock Db_Close()
{
    if (gDbHandle != MYSQL_INVALID_HANDLE)
    {
        mysql_close(gDbHandle);
        gDbHandle = MYSQL_INVALID_HANDLE;
    }
    gDbConnected = false;
}

forward Econ_OnQueryError(errorid, const error[], const callback[], MySQL:handle);

public OnQueryError(errorid, const error[], const callback[], const query[], MySQL:handle)
{
    printf("[DB][QueryError %d] cb='%s' err='%s'", errorid, callback, error);
    Econ_OnQueryError(errorid, error, callback, handle);
    return 1;
}

stock Db_AuditLog(const category[], const action[], actorUserId, actorCharId, targetUserId, targetCharId, const summary[])
{
    if (!Db_IsConnected())
    {
        return 0;
    }

    new query[512];
    new aUser[16], aChar[16], tUser[16], tChar[16];

    if (actorUserId > 0) format(aUser, sizeof(aUser), "%d", actorUserId); else format(aUser, sizeof(aUser), "NULL");
    if (actorCharId > 0) format(aChar, sizeof(aChar), "%d", actorCharId); else format(aChar, sizeof(aChar), "NULL");
    if (targetUserId > 0) format(tUser, sizeof(tUser), "%d", targetUserId); else format(tUser, sizeof(tUser), "NULL");
    if (targetCharId > 0) format(tChar, sizeof(tChar), "%d", targetCharId); else format(tChar, sizeof(tChar), "NULL");

    mysql_format(
        gDbHandle, query, sizeof(query),
        "INSERT INTO audit_logs (category, action, actor_user_id, actor_char_id, target_user_id, target_char_id, summary) VALUES ('%e', '%e', %s, %s, %s, %s, '%e')",
        category, action, aUser, aChar, tUser, tChar, summary
    );
    mysql_tquery(gDbHandle, query);
    return 1;
}
