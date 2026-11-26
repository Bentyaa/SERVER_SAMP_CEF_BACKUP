#if defined _SRC_AUTH_SYSTEM_INC
    #endinput
#endif
#define _SRC_AUTH_SYSTEM_INC

new gPendingUsername[MAX_PLAYERS][MAX_PLAYER_NAME + 1];
new gPendingPassword[MAX_PLAYERS][65];
new gPendingUserId[MAX_PLAYERS];
new gPendingRole[MAX_PLAYERS];
new gPendingAdminHidden[MAX_PLAYERS];
new gPendingMaxChars[MAX_PLAYERS];

stock static bool:Auth_IsValidUsername(const username[])
{
    new len = strlen(username);
    if (len < 3 || len > MAX_PLAYER_NAME)
    {
        return false;
    }
    for (new i = 0; i < len; i++)
    {
        new c = username[i];
        new bool:ok = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_';
        if (!ok)
        {
            return false;
        }
    }
    return true;
}

stock Auth_SendResult(playerid, bool:ok, const message[])
{
    if (gPlayer[playerid][pLoginOpen])
    {
        CEF_EmitEvent(playerid, BROWSER_ID_LOGIN, "auth:result", CEF_BOOL(ok), CEF_STR(message));
    }
}

forward OnCefAuthUiReady(playerid, browserid);
public OnCefAuthUiReady(playerid, browserid)
{
    if (browserid != BROWSER_ID_LOGIN)
    {
        return 1;
    }

    new name[MAX_PLAYER_NAME + 1];
    GetPlayerName(playerid, name, sizeof(name));

    if (!Db_IsConnected())
    {
        CEF_EmitEvent(playerid, BROWSER_ID_LOGIN, "auth:init",
            CEF_STR(name), CEF_BOOL(true), CEF_STR(SERVER_DISPLAY_NAME));

        if (Db_IsDevOfflineAuthEnabled())
        {
            Auth_SendResult(playerid, false, "Info: MySQL offline, tetapi flag dev_offline_auth aktif di db.ini.");
        }
        else
        {
            Auth_SendResult(playerid, false, "Database MySQL belum aktif. Jalankan MySQL dan konfigurasi server/scriptfiles/db.ini.");
        }
        return 1;
    }

    new query[160];
    mysql_format(gDbHandle, query, sizeof(query), "SELECT id FROM users WHERE username='%e' LIMIT 1", name);
    mysql_tquery(gDbHandle, query, "OnAuthCheckExists", "is", playerid, name);
    return 1;
}

forward OnAuthCheckExists(playerid, const name[]);
public OnAuthCheckExists(playerid, const name[])
{
    if (!IsPlayerConnected(playerid) || !gPlayer[playerid][pLoginOpen])
    {
        return 1;
    }
    new bool:exists = (cache_num_rows() > 0);
    CEF_EmitEvent(playerid, BROWSER_ID_LOGIN, "auth:init",
        CEF_STR(name), CEF_BOOL(exists), CEF_STR(SERVER_DISPLAY_NAME));
    return 1;
}

forward OnCefAuthRegister(playerid, browserid, const username[], const password[]);
public OnCefAuthRegister(playerid, browserid, const username[], const password[])
{
    if (browserid != BROWSER_ID_LOGIN || gPlayer[playerid][pAccountAuthed] || gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pAuthPending])
    {
        return 1;
    }

    if (!Auth_IsValidUsername(username))
    {
        Auth_SendResult(playerid, false, "Nama akun hanya boleh huruf, angka, dan '_' (3-24 karakter).");
        return 1;
    }

    new passLen = strlen(password);
    if (passLen < 6 || passLen > 64)
    {
        Auth_SendResult(playerid, false, "Kata sandi harus 6 hingga 64 karakter.");
        return 1;
    }

    if (!Db_IsConnected())
    {
        Auth_SendResult(playerid, false, "Database MySQL belum aktif. Pendaftaran memerlukan MySQL aktif.");
        return 1;
    }

    gPlayer[playerid][pAuthPending] = true;
    format(gPendingUsername[playerid], sizeof(gPendingUsername[]), "%s", username);
    format(gPendingPassword[playerid], sizeof(gPendingPassword[]), "%s", password);

    new query[160];
    mysql_format(gDbHandle, query, sizeof(query), "SELECT id FROM users WHERE username='%e' LIMIT 1", username);
    mysql_tquery(gDbHandle, query, "OnAuthRegisterCheck", "i", playerid);
    return 1;
}

forward OnAuthRegisterCheck(playerid);
public OnAuthRegisterCheck(playerid)
{
    if (!IsPlayerConnected(playerid))
    {
        return 1;
    }

    if (cache_num_rows() > 0)
    {
        gPlayer[playerid][pAuthPending] = false;
        gPendingPassword[playerid][0] = '\0';
        Auth_SendResult(playerid, false, "Nama akun sudah terdaftar. Silakan pindah ke tab Masuk.");
        return 1;
    }

    // Hash password secara asynchronous menggunakan samp-bcrypt 0.4.1
    bcrypt_hash(playerid, "OnAuthRegisterHashed", gPendingPassword[playerid], BCRYPT_COST);
    gPendingPassword[playerid][0] = '\0';
    return 1;
}

forward OnAuthRegisterHashed(playerid, hashid);
public OnAuthRegisterHashed(playerid, hashid)
{
    #pragma unused hashid
    if (!IsPlayerConnected(playerid))
    {
        return 1;
    }

    new hash[BCRYPT_HASH_LENGTH];
    bcrypt_get_hash(hash, sizeof(hash));

    new query[256];
    mysql_format(
        gDbHandle, query, sizeof(query),
        "INSERT INTO users (username, password_hash, role, max_chars) VALUES ('%e', '%e', 0, %d)",
        gPendingUsername[playerid], hash, DEFAULT_PLAYER_MAX_CHARS
    );
    mysql_tquery(gDbHandle, query, "OnAuthUserInserted", "i", playerid);
    return 1;
}

forward OnAuthUserInserted(playerid);
public OnAuthUserInserted(playerid)
{
    if (!IsPlayerConnected(playerid))
    {
        return 1;
    }

    gPlayer[playerid][pAuthPending] = false;
    new userId = cache_insert_id();
    if (userId <= 0)
    {
        Auth_SendResult(playerid, false, "Gagal membuat akun di database.");
        return 1;
    }

    gPlayer[playerid][pUserId] = userId;
    gPlayer[playerid][pAdminLevel] = 0;
    gPlayer[playerid][pMaxChars] = DEFAULT_PLAYER_MAX_CHARS;
    format(gPlayer[playerid][pAccountName], MAX_PLAYER_NAME + 1, "%s", gPendingUsername[playerid]);
    gPlayer[playerid][pAccountAuthed] = true;

    new ip[45], upd[256];
    GetPlayerIp(playerid, ip, sizeof(ip));
    mysql_format(gDbHandle, upd, sizeof(upd),
        "UPDATE users SET last_login_at=NOW(), last_ip='%e', last_serial=NULLIF('%e', '') WHERE id=%d",
        ip, gAdminState[playerid][asSerial], userId);
    mysql_tquery(gDbHandle, upd);

    Db_AuditLog("auth", "register", userId, 0, 0, 0, "Akun baru terdaftar");
    Auth_ProceedToCharSelect(playerid, "Akun berhasil dibuat! Silakan buat karakter pertama Anda.");
    return 1;
}

forward OnCefAuthLogin(playerid, browserid, const username[], const password[]);
public OnCefAuthLogin(playerid, browserid, const username[], const password[])
{
    if (browserid != BROWSER_ID_LOGIN || gPlayer[playerid][pAccountAuthed] || gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pAuthPending])
    {
        return 1;
    }

    if (!Auth_IsValidUsername(username) || strlen(password) < 6)
    {
        Auth_SendResult(playerid, false, "Nama akun atau kata sandi tidak valid.");
        return 1;
    }

    if (!Db_IsConnected())
    {
        if (!Db_IsDevOfflineAuthEnabled())
        {
            Auth_SendResult(playerid, false, "Database MySQL belum aktif. Login dinonaktifkan saat database offline.");
            return 1;
        }

        if (Db_CheckDevOfflinePass(password))
        {
            printf("[AUTH][DEV] Login offline (dev_offline_auth=1) oleh playerid=%d user='%s'", playerid, username);
            gPlayer[playerid][pLoggedIn] = true;
            format(gPlayer[playerid][pAccountName], MAX_PLAYER_NAME + 1, "%s", username);
            format(gPlayer[playerid][pCharName], MAX_PLAYER_NAME + 1, "%s", username);
            SetPlayerName(playerid, username);
            Inv_ResetPlayer(playerid);
            Inv_AddItem(playerid, 1, 2);
            Inv_AddItem(playerid, 2, 1);

            Auth_SendResult(playerid, true, "Mode dev offline aktif: masuk tanpa database.");
            CefBridge_CloseLogin(playerid);
            Player_SpawnCharacter(playerid);
            CefBridge_OpenHud(playerid);
        }
        else
        {
            Auth_SendResult(playerid, false, "Kata sandi dev offline tidak cocok.");
        }
        return 1;
    }

    gPlayer[playerid][pAuthPending] = true;
    format(gPendingUsername[playerid], sizeof(gPendingUsername[]), "%s", username);
    format(gPendingPassword[playerid], sizeof(gPendingPassword[]), "%s", password);

    new query[256];
    mysql_format(
        gDbHandle, query, sizeof(query),
        "SELECT id, password_hash, role, max_chars, admin_hidden FROM users WHERE username='%e' LIMIT 1",
        username
    );
    mysql_tquery(gDbHandle, query, "OnAuthLoginFetched", "i", playerid);
    return 1;
}

forward OnAuthLoginFetched(playerid);
public OnAuthLoginFetched(playerid)
{
    if (!IsPlayerConnected(playerid))
    {
        return 1;
    }

    if (cache_num_rows() == 0)
    {
        gPlayer[playerid][pAuthPending] = false;
        gPendingPassword[playerid][0] = '\0';
        Auth_SendResult(playerid, false, "Akun tidak ditemukan. Silakan daftar pada tab Daftar Baru.");
        return 1;
    }

    new userId, role, maxChars, adminHidden;
    new hash[BCRYPT_HASH_LENGTH];
    cache_get_value_name_int(0, "id", userId);
    cache_get_value_name(0, "password_hash", hash, sizeof(hash));
    cache_get_value_name_int(0, "role", role);
    cache_get_value_name_int(0, "max_chars", maxChars);
    cache_get_value_name_int(0, "admin_hidden", adminHidden);

    if (maxChars < 1 || maxChars > MAX_CHARS_PER_ACCOUNT)
    {
        maxChars = DEFAULT_PLAYER_MAX_CHARS;
    }

    gPendingUserId[playerid] = userId;
    gPendingRole[playerid] = Admin_ClampLevel(role);
    gPendingAdminHidden[playerid] = adminHidden;
    gPendingMaxChars[playerid] = maxChars;
    bcrypt_verify(playerid, "OnAuthLoginVerified", gPendingPassword[playerid], hash);
    gPendingPassword[playerid][0] = '\0';
    return 1;
}

forward OnAuthLoginVerified(playerid, bool:success);
public OnAuthLoginVerified(playerid, bool:success)
{
    if (!IsPlayerConnected(playerid))
    {
        return 1;
    }

    if (!success)
    {
        gPlayer[playerid][pAuthPending] = false;
        Auth_SendResult(playerid, false, "Kata sandi salah.");
        return 1;
    }

    // Titik Cek Ban #2 (Autentikasi): cek ban akun (user_id) atau IP ban eksplisit (user_id IS NULL AND ip)
    new ip[45];
    GetPlayerIp(playerid, ip, sizeof(ip));

    new banQ[512];
    mysql_format(
        gDbHandle, banQ, sizeof(banQ),
        "SELECT reason, admin_name, IFNULL(DATE_FORMAT(expires_at, '%%Y-%%m-%%d %%H:%%i'), 'Permanen') AS exp_str FROM bans WHERE active=1 AND (expires_at IS NULL OR expires_at > NOW()) AND (user_id=%d OR (user_id IS NULL AND ip='%e')) ORDER BY id DESC LIMIT 1",
        gPendingUserId[playerid], ip
    );
    mysql_tquery(gDbHandle, banQ, "OnAuthBanChecked", "i", playerid);
    return 1;
}

forward OnAuthBanChecked(playerid);
public OnAuthBanChecked(playerid)
{
    if (!IsPlayerConnected(playerid))
    {
        return 1;
    }

    gPlayer[playerid][pAuthPending] = false;

    if (cache_num_rows() > 0)
    {
        new reason[160], adminName[24], expStr[32], msg[256];
        cache_get_value_name(0, "reason", reason, sizeof(reason));
        cache_get_value_name(0, "admin_name", adminName, sizeof(adminName));
        cache_get_value_name(0, "exp_str", expStr, sizeof(expStr));

        format(msg, sizeof(msg), "Akun/IP diblokir oleh %s (%s). Alasan: %s", adminName, expStr, reason);
        Auth_SendResult(playerid, false, msg);
        return 1;
    }

    gPlayer[playerid][pUserId] = gPendingUserId[playerid];
    gPlayer[playerid][pAdminLevel] = Admin_ClampLevel(gPendingRole[playerid]);
    gPlayer[playerid][pAdminHidden] = (gPendingAdminHidden[playerid] != 0 && gPlayer[playerid][pAdminLevel] >= gAdminActionMinLevel[ACT_AHIDE_STAFF]);
    gPlayer[playerid][pMaxChars] = gPendingMaxChars[playerid];
    format(gPlayer[playerid][pAccountName], MAX_PLAYER_NAME + 1, "%s", gPendingUsername[playerid]);
    gPlayer[playerid][pAccountAuthed] = true;

    new ip[45], upd[256];
    GetPlayerIp(playerid, ip, sizeof(ip));
    mysql_format(gDbHandle, upd, sizeof(upd),
        "UPDATE users SET last_login_at=NOW(), last_ip='%e', last_serial=NULLIF('%e', '') WHERE id=%d",
        ip, gAdminState[playerid][asSerial], gPlayer[playerid][pUserId]);
    mysql_tquery(gDbHandle, upd);

    Db_AuditLog("auth", "login", gPlayer[playerid][pUserId], 0, 0, 0, "Berhasil autentikasi akun");
    Auth_ProceedToCharSelect(playerid, "Berhasil masuk! Memuat daftar karakter...");
    return 1;
}

stock Auth_ProceedToCharSelect(playerid, const message[])
{
    Auth_SendResult(playerid, true, message);
    CefBridge_CloseLogin(playerid);
    SendClientMessage(playerid, COLOR_SUCCESS, message);
    CefBridge_OpenCharSelect(playerid);
}
