#if defined _SRC_ECONOMY_DB_INC
    #endinput
#endif
#define _SRC_ECONOMY_DB_INC

// Koneksi MySQL khusus ekonomi (gEconDbHandle):
//   - Memakai kredensial sampuser dari scriptfiles/db.ini (TIDAK PERNAH root)
//   - MULTI_STATEMENTS = true, POOL_SIZE = 1, AUTO_RECONNECT = true, utf8mb4
//   - Perlindungan 3 lapis terhadap kegagalan di tengah batch:
//     (1) Prefiks ROLLBACK; START TRANSACTION; di setiap batch
//     (2) Econ_AssertResultSet() di setiap callback -> ROLLBACK eksplisit sebelum lepas pEconTxBusy
//     (3) OnQueryError & inisialisasi/reconnect selalu mengirim ROLLBACK;
//   - Termasuk penugasan rekening 8 digit untuk karakter baru + cadangan saat load (async & aman duplikat).

new MySQL:gEconDbHandle = MYSQL_INVALID_HANDLE;
new bool:gEconDbConnected = false;

forward Hud_Notify(playerid, const tone[], const title[], const message[], durationMs);

// Instrumentasi kontensi koneksi tunggal gEconDbHandle (docs/port/INVENTORY.md §5)
new gEconQueueDepth = 0;
new gEconMaxQueueDepth = 0;
new gEconTxTotal = 0;
new gEconTxSlowCount = 0;
new gEconMaxLatencyMs = 0;
new gEconLatBucketLt25 = 0;
new gEconLatBucket25_100 = 0;
new gEconLatBucket100_200 = 0;
new gEconLatBucketGt200 = 0;

stock MySQL:Econ_GetTxHandle()
{
    return gEconDbHandle;
}

stock Econ_TxTrackStart()
{
    gEconQueueDepth++;
    if (gEconQueueDepth > gEconMaxQueueDepth)
    {
        gEconMaxQueueDepth = gEconQueueDepth;
    }
    if (gEconQueueDepth >= ECON_QUEUE_WARN_DEPTH)
    {
        printf("[TX][QUEUE] Antrean gEconDbHandle tinggi: depth=%d max_depth=%d", gEconQueueDepth, gEconMaxQueueDepth);
    }
    return GetTickCount();
}

stock Econ_TxTrackEnd(const cbName[], enqueueTick)
{
    if (gEconQueueDepth > 0)
    {
        gEconQueueDepth--;
    }
    new latencyMs = GetTickCount() - enqueueTick;
    if (latencyMs < 0)
    {
        latencyMs = 0;
    }
    gEconTxTotal++;
    if (latencyMs > gEconMaxLatencyMs)
    {
        gEconMaxLatencyMs = latencyMs;
    }
    if (latencyMs < 25) gEconLatBucketLt25++;
    else if (latencyMs < 100) gEconLatBucket25_100++;
    else if (latencyMs <= 200) gEconLatBucket100_200++;
    else gEconLatBucketGt200++;

    if (latencyMs >= ECON_SLOW_TX_WARN_MS)
    {
        gEconTxSlowCount++;
        printf("[TX][SLOW] cb=%s latency=%dms queue_depth=%d max_depth=%d",
            cbName, latencyMs, gEconQueueDepth, gEconMaxQueueDepth);
    }
    return latencyMs;
}

stock static Econ_TrimIni(str[])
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

stock bool:Econ_DbIsConnected()
{
    if (!gEconDbConnected || gEconDbHandle == MYSQL_INVALID_HANDLE)
    {
        return false;
    }
    if (mysql_errno(gEconDbHandle) != 0)
    {
        return false;
    }
    return true;
}

stock bool:Econ_DbInit()
{
    if (!fexist("db.ini"))
    {
        print("[ECON][DB] PERINGATAN: scriptfiles/db.ini tidak ditemukan. Modul ekonomi dinonaktifkan.");
        gEconDbConnected = false;
        return false;
    }

    new host[64] = "127.0.0.1";
    new user[64] = "";
    new pass[128] = "";
    new database[64] = "samp_cef_rp";
    new port = 3306;
    new autoReconnect = 1;

    new File:fh = fopen("db.ini", io_read);
    if (!fh)
    {
        print("[ECON][DB] ERROR: Gagal membuka scriptfiles/db.ini.");
        gEconDbConnected = false;
        return false;
    }

    new line[256], key[64], val[192];
    while (fread(fh, line))
    {
        Econ_TrimIni(line);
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
        Econ_TrimIni(key);
        Econ_TrimIni(val);

        if (!strcmp(key, "hostname", true)) format(host, sizeof(host), "%s", val);
        else if (!strcmp(key, "username", true)) format(user, sizeof(user), "%s", val);
        else if (!strcmp(key, "password", true)) format(pass, sizeof(pass), "%s", val);
        else if (!strcmp(key, "database", true)) format(database, sizeof(database), "%s", val);
        else if (!strcmp(key, "server_port", true)) port = strval(val);
        else if (!strcmp(key, "auto_reconnect", true)) autoReconnect = strval(val);
    }
    fclose(fh);

    if (user[0] == '\0' || !strcmp(user, "root", true))
    {
        print("[ECON][DB] ERROR: Koneksi ekonomi menolak user kosong atau 'root'. Gunakan sampuser di db.ini.");
        gEconDbConnected = false;
        return false;
    }

    new MySQLOpt:opt = mysql_init_options();
    mysql_set_option(opt, AUTO_RECONNECT, autoReconnect != 0);
    mysql_set_option(opt, MULTI_STATEMENTS, true);
    mysql_set_option(opt, POOL_SIZE, 1);
    mysql_set_option(opt, SERVER_PORT, port);

    // Izinkan koneksi kedua ke DB yang sama agar gEconDbHandle terpisah dari gDbHandle
    // (tanpa ini, MySQL R41-4 mengembalikan handle utama yang MULTI_STATEMENTS=false!)
    mysql_global_options(DUPLICATE_CONNECTIONS, true);
    mysql_global_options(DUPLICATE_CONNECTION_WARNING, false);
    gEconDbHandle = mysql_connect(host, user, pass, database, opt);
    mysql_global_options(DUPLICATE_CONNECTIONS, false);
    mysql_global_options(DUPLICATE_CONNECTION_WARNING, true);

    if (gEconDbHandle == MYSQL_INVALID_HANDLE || mysql_errno(gEconDbHandle) != 0)
    {
        new errMsg[128];
        mysql_error(errMsg, sizeof(errMsg), gEconDbHandle);
        printf("[ECON][DB] ERROR koneksi gEconDbHandle (%s:%d/%s) -> %s", host, port, database, errMsg);
        gEconDbConnected = false;
        return false;
    }

    if (gEconDbHandle == gDbHandle)
    {
        printf("[ECON][DB] ERROR KRITIS: gEconDbHandle (%d) identik dengan gDbHandle (%d)! Modul ekonomi dinonaktifkan.",
            _:gEconDbHandle, _:gDbHandle);
        gEconDbHandle = MYSQL_INVALID_HANDLE;
        gEconDbConnected = false;
        return false;
    }

    mysql_set_charset("utf8mb4", gEconDbHandle);
    gEconDbConnected = true;
    // Probe read-only 2 statement: ROLLBACK awal + verifikasi MULTI_STATEMENTS aktif (expected rs=2)
    mysql_tquery(gEconDbHandle, "ROLLBACK; SELECT 1 AS ok;", "OnEconInitRollbackDone", "");
    printf("[ECON][DB] Terhubung gEconDbHandle (handle=%d, main=%d, MULTI_STATEMENTS=1, POOL_SIZE=1, user=%s, db=%s).",
        _:gEconDbHandle, _:gDbHandle, user, database);
    return true;
}

stock Econ_DbClose()
{
    if (gEconDbHandle != MYSQL_INVALID_HANDLE)
    {
        mysql_close(gEconDbHandle);
        gEconDbHandle = MYSQL_INVALID_HANDLE;
    }
    gEconDbConnected = false;
}

forward OnEconInitRollbackDone();
public OnEconInitRollbackDone()
{
    new rs = cache_num_results();
    new ok = 0;
    if (rs == 2)
    {
        cache_set_result(1);
        if (cache_num_rows() > 0)
        {
            cache_get_value_name_int(0, "ok", ok);
        }
    }
    if (rs == 2 && ok == 1)
    {
        printf("[ECON][DB] Verifikasi MULTI_STATEMENTS gEconDbHandle: LULUS (rs=%d, ok=%d).", rs, ok);
    }
    else
    {
        printf("[ECON][DB][ERR] Verifikasi MULTI_STATEMENTS GAGAL (rs=%d, ok=%d)! Modul ekonomi dinonaktifkan.", rs, ok);
        gEconDbConnected = false;
    }

    // Pastikan tidak ada pemain tersangkut busy saat koneksi ekonomi baru siap/reconnect
    gEconQueueDepth = 0;
    for (new idx = 0; idx < gConnectedCount; idx++)
    {
        new i = gConnectedPlayers[idx];
        if (IsPlayerConnected(i))
        {
            gEconPlayer[i][epTxBusy] = false;
        }
    }
    CallLocalFunction("Inv_OnEconDbErrorRecovery", "");
    CallLocalFunction("Prop_OnEconDbErrorRecovery", "");
    CallLocalFunction("Modshop_OnEconDbErrorRecovery", "");
    CallLocalFunction("VehAdv_OnEconDbErrorRecovery", "");
    CallLocalFunction("Craft_OnEconDbErrorRecovery", "");
    CallLocalFunction("Family_OnEconDbErrorRecovery", "");
    CallLocalFunction("FacP2C_OnEconDbErrorRecovery", "");
    return 1;
}

// Helper assert wajib pada setiap callback ekonomi: memastikan jumlah result set tepat sama
// dengan konstanta ECON_RS_* dan result terakhir memiliki baris.
stock bool:Econ_AssertResultSet(const cbName[], expectedRs)
{
    new actual = cache_num_results();
    if (actual != expectedRs)
    {
        printf("[ECON][ASSERT][ERR] cb=%s expected_rs=%d actual_rs=%d -> issuing ROLLBACK", cbName, expectedRs, actual);
        return false;
    }
    cache_set_result(expectedRs - 1);
    if (cache_num_rows() <= 0)
    {
        printf("[ECON][ASSERT][ERR] cb=%s last_result[%d] returned 0 rows -> issuing ROLLBACK", cbName, expectedRs - 1);
        return false;
    }
    return true;
}

// Kirim ROLLBACK eksplisit sebelum melepas epTxBusy saat terjadi kegagalan di tengah batch
stock Econ_IssueRollback(playerid, seq, actionCode, const reason[])
{
    if (gEconDbHandle == MYSQL_INVALID_HANDLE)
    {
        if (playerid != INVALID_PLAYER_ID && IsPlayerConnected(playerid) && gEconPlayer[playerid][epSessionSeq] == seq)
        {
            gEconPlayer[playerid][epTxBusy] = false;
        }
        return 0;
    }
    mysql_tquery(gEconDbHandle, "ROLLBACK;", "OnEconRollbackDone", "iiis", playerid, seq, actionCode, reason);
    return 1;
}

forward OnEconRollbackDone(playerid, seq, actionCode, const reason[]);
public OnEconRollbackDone(playerid, seq, actionCode, const reason[])
{
    if (playerid != INVALID_PLAYER_ID && IsPlayerConnected(playerid) && gEconPlayer[playerid][epSessionSeq] == seq)
    {
        gEconPlayer[playerid][epTxBusy] = false;
        new actName[24];
        Econ_ActionToName(actionCode, actName, sizeof(actName));
        if (gPlayer[playerid][pBankOpen])
        {
            Bank_SendResult(playerid, false, actName, reason);
        }
        else
        {
            Hud_Notify(playerid, "error", "Transaksi Bank", reason, 4500);
        }
    }
    return 1;
}

// Dipanggil dari OnQueryError di core/database.inc saat handle == gEconDbHandle
public Econ_OnQueryError(errorid, const error[], const callback[], MySQL:handle)
{
    if (gEconDbHandle == MYSQL_INVALID_HANDLE || handle != gEconDbHandle)
    {
        return 0;
    }
    printf("[ECON][QueryError %d] cb='%s' err='%s' -> issuing recovery ROLLBACK", errorid, callback, error);
    mysql_tquery(gEconDbHandle, "ROLLBACK;", "OnEconErrorRollbackDone", "");
    return 1;
}

forward OnEconErrorRollbackDone();
public OnEconErrorRollbackDone()
{
    // Lepaskan status busy hanya sesudah ROLLBACK tuntas pada handle POOL_SIZE=1
    gEconQueueDepth = 0;
    for (new idx = 0; idx < gConnectedCount; idx++)
    {
        new i = gConnectedPlayers[idx];
        if (IsPlayerConnected(i) && gEconPlayer[i][epTxBusy])
        {
            gEconPlayer[i][epTxBusy] = false;
            if (gPlayer[i][pBankOpen])
            {
                Bank_SendResult(i, false, "error", "Transaksi gagal dan dibatalkan oleh server. Coba lagi.");
            }
            else
            {
                Hud_Notify(i, "error", "Transaksi Bank", "Transaksi gagal diproses dan telah dibatalkan.", 4500);
            }
        }
    }
    CallLocalFunction("Inv_OnEconDbErrorRecovery", "");
    CallLocalFunction("Prop_OnEconDbErrorRecovery", "");
    CallLocalFunction("Modshop_OnEconDbErrorRecovery", "");
    CallLocalFunction("VehAdv_OnEconDbErrorRecovery", "");
    CallLocalFunction("Craft_OnEconDbErrorRecovery", "");
    CallLocalFunction("Family_OnEconDbErrorRecovery", "");
    CallLocalFunction("FacP2C_OnEconDbErrorRecovery", "");
    return 1;
}

CMD:txstats(playerid, const params[])
{
    #pragma unused params
    if (!Econ_HasAdminLevel(playerid, 4))
    {
        Hud_Notify(playerid, "error", "TX Stats", "Perintah ini khusus Admin (level 4+) atau RCON.", 4000);
        return 1;
    }
    new msg[224];
    format(msg, sizeof(msg), "Total: %d | Slow(>=150ms): %d | MaxLat: %dms | Q: %d/%d | Bucket(<25/25-99/100-200/>200): %d/%d/%d/%d",
        gEconTxTotal, gEconTxSlowCount, gEconMaxLatencyMs, gEconQueueDepth, gEconMaxQueueDepth,
        gEconLatBucketLt25, gEconLatBucket25_100, gEconLatBucket100_200, gEconLatBucketGt200);
    Hud_Notify(playerid, "info", "Statistik TX Ekonomi", msg, 6500);
    return 1;
}

// =========================================================================
// Penugasan Nomor Rekening Bank 8 Digit untuk Karakter Baru & Fallback Load
// =========================================================================
// Format utama: 10000000 + charId (identik dengan backfill migrasi 003a).
// Menggunakan UPDATE IGNORE + verifikasi SELECT agar 100% async & aman duplikat.
stock Econ_AssignCharAccountAsync(charId, playerid = INVALID_PLAYER_ID, seq = 0, attempt = 0)
{
    if (charId <= 0 || !Db_IsConnected())
    {
        return 0;
    }

    if (playerid != INVALID_PLAYER_ID && IsPlayerConnected(playerid) && gEconPlayer[playerid][epSessionSeq] == seq)
    {
        gEconPlayer[playerid][epAccountAssigning] = true;
    }

    new candidate[17];
    if (attempt == 0)
    {
        Econ_FormatAccountFromId(charId, candidate, sizeof(candidate));
    }
    else
    {
        // Cadangan aman duplikat: rentang 20000000..99999999 jika terjadi benturan unik
        new rnd = 20000000 + random(79999999);
        format(candidate, sizeof(candidate), "%08d", rnd);
    }

    new query[192];
    mysql_format(
        gDbHandle, query, sizeof(query),
        "UPDATE IGNORE characters SET bank_account = '%e' WHERE id = %d AND (bank_account IS NULL OR bank_account = '')",
        candidate, charId
    );
    mysql_tquery(gDbHandle, query, "OnEconAccountUpdateDone", "iiii", charId, playerid, seq, attempt);
    return 1;
}

forward OnEconAccountUpdateDone(charId, playerid, seq, attempt);
public OnEconAccountUpdateDone(charId, playerid, seq, attempt)
{
    if (!Db_IsConnected())
    {
        if (playerid != INVALID_PLAYER_ID && IsPlayerConnected(playerid) && gEconPlayer[playerid][epSessionSeq] == seq)
        {
            gEconPlayer[playerid][epAccountAssigning] = false;
        }
        return 1;
    }

    new query[128];
    mysql_format(gDbHandle, query, sizeof(query), "SELECT bank_account FROM characters WHERE id = %d LIMIT 1", charId);
    mysql_tquery(gDbHandle, query, "OnEconAccountVerifyDone", "iiii", charId, playerid, seq, attempt);
    return 1;
}

forward OnEconAccountVerifyDone(charId, playerid, seq, attempt);
public OnEconAccountVerifyDone(charId, playerid, seq, attempt)
{
    new acc[17];
    acc[0] = '\0';
    if (cache_num_rows() > 0)
    {
        new bool:isNull = false;
        cache_is_value_name_null(0, "bank_account", isNull);
        if (!isNull)
        {
            cache_get_value_name(0, "bank_account", acc, sizeof(acc));
        }
    }

    if (!Econ_IsValidAccountNumber(acc))
    {
        if (attempt < ECON_ACCOUNT_RETRY_MAX)
        {
            printf("[ECON][ACC] Retry penugasan bank_account charId=%d attempt=%d", charId, attempt + 1);
            Econ_AssignCharAccountAsync(charId, playerid, seq, attempt + 1);
            return 1;
        }
        printf("[ECON][ACC][ERR] Gagal menugaskan bank_account unik untuk charId=%d setelah %d percobaan.", charId, attempt);
        if (playerid != INVALID_PLAYER_ID && IsPlayerConnected(playerid) && gEconPlayer[playerid][epSessionSeq] == seq)
        {
            gEconPlayer[playerid][epAccountAssigning] = false;
        }
        return 1;
    }

    // Jika karakter sedang login saat ini, segera sinkronkan ke memori & UI Bank bila terbuka
    new livePid = Econ_FindOnlineByCharId(charId);
    if (livePid != INVALID_PLAYER_ID)
    {
        format(gEconPlayer[livePid][epBankAccount], 17, "%s", acc);
        gEconPlayer[livePid][epAccountAssigning] = false;
        if (gPlayer[livePid][pBankOpen])
        {
            Bank_SendState(livePid);
        }
    }
    else if (playerid != INVALID_PLAYER_ID && IsPlayerConnected(playerid) && gEconPlayer[playerid][epSessionSeq] == seq)
    {
        gEconPlayer[playerid][epAccountAssigning] = false;
    }
    return 1;
}
