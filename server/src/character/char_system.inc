#if defined _SRC_CHARACTER_CHAR_SYSTEM_INC
    #endinput
#endif
#define _SRC_CHARACTER_CHAR_SYSTEM_INC

// Sistem Multi-Karakter & Pemilihan/Pembuatan Karakter CEF (Fase M1)

static const gStarterSkinsMale[] = { 299, 101, 29, 60, 170, 240 };
static const gStarterSkinsFemale[] = { 192, 56, 93, 141, 211, 233 };

new gPendingCharName[MAX_PLAYERS][MAX_PLAYER_NAME + 1];
new gPendingCharGender[MAX_PLAYERS];
new gPendingCharBirthdate[MAX_PLAYERS][16];
new gPendingCharOrigin[MAX_PLAYERS][48];
new gPendingCharSkin[MAX_PLAYERS];

stock static bool:Char_IsValidRpName(const name[])
{
    new len = strlen(name);
    if (len < 5 || len > MAX_PLAYER_NAME)
    {
        return false;
    }

    new underscorePos = -1;
    for (new i = 0; i < len; i++)
    {
        new c = name[i];
        if (c == '_')
        {
            if (underscorePos != -1)
            {
                return false; // Lebih dari satu underscore
            }
            underscorePos = i;
        }
        else if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z')))
        {
            return false; // Hanya huruf dan satu '_'
        }
    }

    // Minimal 2 huruf sebelum '_' dan minimal 2 huruf sesudah '_'
    if (underscorePos < 2 || underscorePos > len - 3)
    {
        return false;
    }
    // Huruf awal nama depan & belakang wajib kapital
    if (!(name[0] >= 'A' && name[0] <= 'Z'))
    {
        return false;
    }
    if (!(name[underscorePos + 1] >= 'A' && name[underscorePos + 1] <= 'Z'))
    {
        return false;
    }
    return true;
}

stock static bool:Char_IsValidBirthdate(const dateStr[])
{
    if (strlen(dateStr) != 10)
    {
        return false;
    }
    if (dateStr[4] != '-' || dateStr[7] != '-')
    {
        return false;
    }
    for (new i = 0; i < 10; i++)
    {
        if (i == 4 || i == 7) continue;
        if (dateStr[i] < '0' || dateStr[i] > '9') return false;
    }
    return true;
}

stock static bool:Char_IsValidOrigin(const origin[])
{
    new len = strlen(origin);
    if (len < 2 || len > 40)
    {
        return false;
    }
    for (new i = 0; i < len; i++)
    {
        new c = origin[i];
        if (c == '|' || c == '~' || c == '<' || c == '>')
        {
            return false;
        }
    }
    return true;
}

stock static bool:Char_IsAllowedStarterSkin(gender, skin)
{
    if (gender == 2)
    {
        for (new i = 0; i < sizeof(gStarterSkinsFemale); i++)
        {
            if (gStarterSkinsFemale[i] == skin) return true;
        }
        return false;
    }
    for (new i = 0; i < sizeof(gStarterSkinsMale); i++)
    {
        if (gStarterSkinsMale[i] == skin) return true;
    }
    return false;
}

stock Char_SendResult(playerid, bool:ok, const message[])
{
    if (gPlayer[playerid][pCharSelectOpen])
    {
        CEF_EmitEvent(playerid, BROWSER_ID_CHARSELECT, "char:result", CEF_BOOL(ok), CEF_STR(message));
    }
}

stock Char_FetchList(playerid)
{
    if (!gPlayer[playerid][pAccountAuthed] || gPlayer[playerid][pUserId] <= 0 || !Db_IsConnected())
    {
        return 0;
    }

    new query[256];
    mysql_format(
        gDbHandle, query, sizeof(query),
        "SELECT id, name, skin, level, cash, bank, gender, origin FROM characters WHERE user_id=%d ORDER BY id ASC LIMIT %d",
        gPlayer[playerid][pUserId], MAX_CHARS_PER_ACCOUNT
    );
    mysql_tquery(gDbHandle, query, "OnCharListFetched", "i", playerid);
    return 1;
}

forward OnCharListFetched(playerid);
public OnCharListFetched(playerid)
{
    if (!IsPlayerConnected(playerid) || !gPlayer[playerid][pCharSelectOpen])
    {
        return 1;
    }

    new rows = cache_num_rows();
    new payload[1024];
    new entry[192];
    payload[0] = '\0';

    for (new r = 0; r < rows && r < MAX_CHARS_PER_ACCOUNT; r++)
    {
        new cid, skin, level, cash, bank, gender;
        new cname[MAX_PLAYER_NAME + 1];
        new origin[48];
        cache_get_value_name_int(r, "id", cid);
        cache_get_value_name(r, "name", cname, sizeof(cname));
        cache_get_value_name_int(r, "skin", skin);
        cache_get_value_name_int(r, "level", level);
        cache_get_value_name_int(r, "cash", cash);
        cache_get_value_name_int(r, "bank", bank);
        cache_get_value_name_int(r, "gender", gender);
        cache_get_value_name(r, "origin", origin, sizeof(origin));

        format(entry, sizeof(entry), "%s%d~%s~%d~%d~%d~%d~%d~%s",
            payload[0] == '\0' ? "" : "|",
            cid, cname, skin, level, cash, bank, gender, origin
        );
        strcat(payload, entry, sizeof(payload));
    }

    CEF_EmitEvent(playerid, BROWSER_ID_CHARSELECT, "char:list",
        CEF_STR(gPlayer[playerid][pAccountName]),
        CEF_INT(gPlayer[playerid][pMaxChars]),
        CEF_STR(payload));
    return 1;
}

forward OnCefCharUiReady(playerid, browserid);
public OnCefCharUiReady(playerid, browserid)
{
    if (browserid != BROWSER_ID_CHARSELECT || !gPlayer[playerid][pAccountAuthed])
    {
        return 1;
    }
    Char_FetchList(playerid);
    return 1;
}

forward OnCefCharSelect(playerid, browserid, charId);
public OnCefCharSelect(playerid, browserid, charId)
{
    if (browserid != BROWSER_ID_CHARSELECT || !gPlayer[playerid][pAccountAuthed] || gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pCharPending])
    {
        return 1;
    }

    if (charId <= 0 || !Db_IsConnected())
    {
        Char_SendResult(playerid, false, "Pilihan karakter tidak valid.");
        return 1;
    }

    gPlayer[playerid][pCharPending] = true;
    new query[448];
    mysql_format(
        gDbHandle, query, sizeof(query),
        "SELECT id, name, gender, birthdate, origin, skin, cash, bank, bank_account, payday_minutes, payday_accrued, health, armour, hunger, thirst, stress, knocked_down, level, playtime_sec, pos_x, pos_y, pos_z, pos_a, interior, virtual_world FROM characters WHERE id=%d AND user_id=%d LIMIT 1",
        charId, gPlayer[playerid][pUserId]
    );
    mysql_tquery(gDbHandle, query, "OnCharSelectedLoaded", "i", playerid);
    return 1;
}

forward OnCharSelectedLoaded(playerid);
public OnCharSelectedLoaded(playerid)
{
    if (!IsPlayerConnected(playerid))
    {
        return 1;
    }

    gPlayer[playerid][pCharPending] = false;
    if (cache_num_rows() == 0)
    {
        Char_SendResult(playerid, false, "Karakter tidak ditemukan atau bukan milik akun Anda.");
        return 1;
    }

    Player_ResetCharacterState(playerid);

    new knocked = 0;
    cache_get_value_name_int(0, "id", gPlayer[playerid][pCharId]);
    cache_get_value_name(0, "name", gPlayer[playerid][pCharName], MAX_PLAYER_NAME + 1);
    cache_get_value_name_int(0, "gender", gPlayer[playerid][pGender]);
    cache_get_value_name(0, "birthdate", gPlayer[playerid][pBirthdate], 16);
    cache_get_value_name(0, "origin", gPlayer[playerid][pOrigin], 48);
    cache_get_value_name_int(0, "skin", gPlayer[playerid][pSkin]);
    cache_get_value_name_int(0, "cash", gPlayer[playerid][pCash]);
    cache_get_value_name_int(0, "bank", gPlayer[playerid][pBank]);
    cache_get_value_name_int(0, "payday_minutes", gEconPlayer[playerid][epPaydayMinutes]);
    cache_get_value_name_int(0, "payday_accrued", gEconPlayer[playerid][epPaydayAccrued]);

    new bool:accIsNull = false;
    new loadedAcc[17];
    loadedAcc[0] = '\0';
    cache_is_value_name_null(0, "bank_account", accIsNull);
    if (!accIsNull)
    {
        cache_get_value_name(0, "bank_account", loadedAcc, sizeof(loadedAcc));
    }
    if (Econ_IsValidAccountNumber(loadedAcc))
    {
        format(gEconPlayer[playerid][epBankAccount], 17, "%s", loadedAcc);
    }
    else
    {
        // Cadangan saat karakter dimuat jika bank_account NULL/kosong (async & aman duplikat)
        gEconPlayer[playerid][epBankAccount][0] = '\0';
        Econ_AssignCharAccountAsync(gPlayer[playerid][pCharId], playerid, gEconPlayer[playerid][epSessionSeq], 0);
    }
    cache_get_value_name_float(0, "health", gPlayer[playerid][pHealth]);
    cache_get_value_name_float(0, "armour", gPlayer[playerid][pArmour]);
    cache_get_value_name_int(0, "hunger", gPlayer[playerid][pHunger]);
    cache_get_value_name_int(0, "thirst", gPlayer[playerid][pThirst]);
    cache_get_value_name_int(0, "stress", gPlayer[playerid][pStress]);
    cache_get_value_name_int(0, "knocked_down", knocked);
    cache_get_value_name_int(0, "level", gPlayer[playerid][pLevel]);
    cache_get_value_name_int(0, "playtime_sec", gPlayer[playerid][pPlaytimeSec]);
    cache_get_value_name_float(0, "pos_x", gPlayer[playerid][pPosX]);
    cache_get_value_name_float(0, "pos_y", gPlayer[playerid][pPosY]);
    cache_get_value_name_float(0, "pos_z", gPlayer[playerid][pPosZ]);
    cache_get_value_name_float(0, "pos_a", gPlayer[playerid][pPosA]);
    cache_get_value_name_int(0, "interior", gPlayer[playerid][pInterior]);
    cache_get_value_name_int(0, "virtual_world", gPlayer[playerid][pVirtualWorld]);

    gPlayer[playerid][pKnockedDown] = (knocked != 0);
    if (gPlayer[playerid][pKnockedDown])
    {
        gPlayer[playerid][pKnockdownSec] = KNOCKDOWN_RECOVERY_SEC;
        gPlayer[playerid][pKnockX] = gPlayer[playerid][pPosX];
        gPlayer[playerid][pKnockY] = gPlayer[playerid][pPosY];
        gPlayer[playerid][pKnockZ] = gPlayer[playerid][pPosZ];
        gPlayer[playerid][pKnockA] = gPlayer[playerid][pPosA];
        gPlayer[playerid][pKnockInt] = gPlayer[playerid][pInterior];
        gPlayer[playerid][pKnockVw] = gPlayer[playerid][pVirtualWorld];
        gPlayer[playerid][pHasKnockPos] = true;
    }

    SetPlayerName(playerid, gPlayer[playerid][pCharName]);
    gPlayer[playerid][pLoggedIn] = true;

    CefBridge_CloseCharSelect(playerid);
    Inv_LoadFromDb(playerid);
    Player_SpawnCharacter(playerid);
    CefBridge_OpenHud(playerid);

    new rpName[MAX_PLAYER_NAME + 1];
    Player_GetRpName(playerid, rpName, sizeof(rpName));
    new welcome[128];
    format(welcome, sizeof(welcome), "Selamat datang kembali di kota, %s!", rpName);
    SendClientMessage(playerid, COLOR_SUCCESS, welcome);
    SendClientMessage(playerid, COLOR_INFO, "Perintah dasar: /tas, /atm, /payday, /stats, /me, /do, /b, /o, /pm, /gantikarakter, /hudsettings.");
    return 1;
}

forward OnCefCharCreate(playerid, browserid, const charName[], gender, const birthdate[], const origin[], skin);
public OnCefCharCreate(playerid, browserid, const charName[], gender, const birthdate[], const origin[], skin)
{
    if (browserid != BROWSER_ID_CHARSELECT || !gPlayer[playerid][pAccountAuthed] || gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pCharPending])
    {
        return 1;
    }

    if (!Db_IsConnected())
    {
        Char_SendResult(playerid, false, "Database MySQL tidak terhubung.");
        return 1;
    }

    if (!Char_IsValidRpName(charName))
    {
        Char_SendResult(playerid, false, "Nama karakter wajib format Roleplay 'Nama_Belakang' (huruf saja, 5-24 karakter, awalan kapital).");
        return 1;
    }

    if (gender != 1 && gender != 2)
    {
        Char_SendResult(playerid, false, "Pilihan jenis kelamin tidak valid.");
        return 1;
    }

    if (!Char_IsValidBirthdate(birthdate))
    {
        Char_SendResult(playerid, false, "Format tanggal lahir wajib YYYY-MM-DD (contoh: 1998-05-15).");
        return 1;
    }

    if (!Char_IsValidOrigin(origin))
    {
        Char_SendResult(playerid, false, "Asal kota harus 2-40 karakter tanpa simbol khusus.");
        return 1;
    }

    if (!Char_IsAllowedStarterSkin(gender, skin))
    {
        Char_SendResult(playerid, false, "Skin awal yang dipilih tidak tersedia.");
        return 1;
    }

    gPlayer[playerid][pCharPending] = true;
    format(gPendingCharName[playerid], sizeof(gPendingCharName[]), "%s", charName);
    gPendingCharGender[playerid] = gender;
    format(gPendingCharBirthdate[playerid], sizeof(gPendingCharBirthdate[]), "%s", birthdate);
    format(gPendingCharOrigin[playerid], sizeof(gPendingCharOrigin[]), "%s", origin);
    gPendingCharSkin[playerid] = skin;

    new query[256];
    mysql_format(
        gDbHandle, query, sizeof(query),
        "SELECT (SELECT COUNT(*) FROM characters WHERE user_id=%d) AS slot_count, (SELECT COUNT(*) FROM characters WHERE name='%e') AS name_taken",
        gPlayer[playerid][pUserId], charName
    );
    mysql_tquery(gDbHandle, query, "OnCharCreateValidated", "i", playerid);
    return 1;
}

forward OnCharCreateValidated(playerid);
public OnCharCreateValidated(playerid)
{
    if (!IsPlayerConnected(playerid))
    {
        return 1;
    }

    new slotCount = 0, nameTaken = 0;
    if (cache_num_rows() > 0)
    {
        cache_get_value_name_int(0, "slot_count", slotCount);
        cache_get_value_name_int(0, "name_taken", nameTaken);
    }

    if (slotCount >= gPlayer[playerid][pMaxChars])
    {
        gPlayer[playerid][pCharPending] = false;
        Char_SendResult(playerid, false, "Slot karakter akun Anda sudah penuh.");
        return 1;
    }

    if (nameTaken > 0)
    {
        gPlayer[playerid][pCharPending] = false;
        Char_SendResult(playerid, false, "Nama karakter sudah digunakan pemain lain. Pilih nama berbeda.");
        return 1;
    }

    new query[512];
    mysql_format(
        gDbHandle, query, sizeof(query),
        "INSERT INTO characters (user_id, name, gender, birthdate, origin, skin, cash, bank, health, armour, hunger, thirst, stress, pos_x, pos_y, pos_z, pos_a) VALUES (%d, '%e', %d, '%e', '%e', %d, %d, %d, 100.0, 0.0, 100, 100, 0, %f, %f, %f, %f)",
        gPlayer[playerid][pUserId],
        gPendingCharName[playerid],
        gPendingCharGender[playerid],
        gPendingCharBirthdate[playerid],
        gPendingCharOrigin[playerid],
        gPendingCharSkin[playerid],
        DEFAULT_START_CASH,
        DEFAULT_START_BANK,
        DEFAULT_SPAWN_X,
        DEFAULT_SPAWN_Y,
        DEFAULT_SPAWN_Z,
        DEFAULT_SPAWN_A
    );
    mysql_tquery(gDbHandle, query, "OnCharCreateInserted", "i", playerid);
    return 1;
}

forward OnCharCreateInserted(playerid);
public OnCharCreateInserted(playerid)
{
    if (!IsPlayerConnected(playerid))
    {
        return 1;
    }

    gPlayer[playerid][pCharPending] = false;
    new charId = cache_insert_id();
    if (charId <= 0)
    {
        Char_SendResult(playerid, false, "Gagal menyimpan karakter baru ke database.");
        return 1;
    }

    // Tugaskan nomor rekening bank 8 digit unik (10000000 + id, async & aman duplikat)
    Econ_AssignCharAccountAsync(charId, INVALID_PLAYER_ID, 0, 0);

    // Berikan starter items langsung di DB untuk karakter baru (2x Air Mineral, 1x Nasi Goreng)
    new invQ[256];
    mysql_format(
        gDbHandle, invQ, sizeof(invQ),
        "INSERT INTO character_inventory (character_id, slot, item_id, quantity) VALUES (%d, 0, 1, 2), (%d, 1, 2, 1)",
        charId, charId
    );
    mysql_tquery(gDbHandle, invQ);

    new summary[128];
    format(summary, sizeof(summary), "Membuat karakter baru '%s' (skin %d)", gPendingCharName[playerid], gPendingCharSkin[playerid]);
    Db_AuditLog("char", "char_create", gPlayer[playerid][pUserId], charId, 0, 0, summary);

    Char_SendResult(playerid, true, "Karakter baru berhasil dibuat! Klik Mainkan untuk masuk ke kota.");
    Char_FetchList(playerid);
    return 1;
}

forward OnCefCharLogout(playerid, browserid);
public OnCefCharLogout(playerid, browserid)
{
    if (browserid != BROWSER_ID_CHARSELECT)
    {
        return 1;
    }
    CefBridge_CloseCharSelect(playerid);
    new oldRole = gPlayer[playerid][pAdminLevel];
    gPlayer[playerid][pAccountAuthed] = false;
    gPlayer[playerid][pUserId] = 0;
    gPlayer[playerid][pAdminLevel] = 0;
    gPlayer[playerid][pAdminHidden] = false;
    Admin_OnLevelChanged(playerid, oldRole, 0);
    CefBridge_OpenLogin(playerid);
    return 1;
}

CMD:gantikarakter(playerid, const params[])
{
    #pragma unused params
    if (!gPlayer[playerid][pLoggedIn] || !gPlayer[playerid][pAccountAuthed])
    {
        SendClientMessage(playerid, COLOR_ERROR, "Anda belum masuk dengan akun database.");
        return 1;
    }
    if (gPlayer[playerid][pKnockedDown])
    {
        SendClientMessage(playerid, COLOR_ERROR, "Tidak dapat ganti karakter saat sedang pingsan.");
        return 1;
    }
    if (Admin_IsSpectating(playerid))
    {
        SendClientMessage(playerid, COLOR_ERROR, "Hentikan mode spectate (/spec off) terlebih dahulu sebelum ganti karakter.");
        return 1;
    }
    if (gEconPlayer[playerid][epTxBusy])
    {
        SendClientMessage(playerid, COLOR_WARNING, "Tunggu transaksi keuangan Anda selesai sebelum ganti karakter.");
        return 1;
    }
    if (!Db_IsConnected())
    {
        SendClientMessage(playerid, COLOR_ERROR, "Fitur ganti karakter memerlukan koneksi MySQL aktif.");
        return 1;
    }

    AdminPanel_ForceClose(playerid, "Beralih ke pemilihan karakter.");
    Admin_StopSpectatorsOf(playerid, "[SPECTATE] Target beralih ke pemilihan karakter; spectate dihentikan otomatis.");

    Player_Save(playerid);
    Bank_Close(playerid);
    CefBridge_CloseInventory(playerid);
    CefBridge_CloseCredits(playerid);
    CefBridge_CloseHud(playerid);
    Inv_ResetPlayer(playerid);
    Player_ResetCharacterState(playerid);

    TogglePlayerSpectating(playerid, true);
    SetPlayerCameraPos(playerid, 1745.0, -1935.0, 28.0);
    SetPlayerCameraLookAt(playerid, 1715.2720, -1912.2260, 13.5665);

    CefBridge_OpenCharSelect(playerid);
    return 1;
}
alias:gantikarakter("switchchar")
