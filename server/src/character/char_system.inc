#if defined _SRC_CHARACTER_CHAR_SYSTEM_INC
    #endinput
#endif
#define _SRC_CHARACTER_CHAR_SYSTEM_INC

// Sistem Satu Karakter & Pemilihan/Pembuatan Karakter CEF (Fase M1)

forward Veh_OnCharLoaded(playerid);

static const gStarterSkinsMale[] = { 299, 101, 29, 60, 170, 240 };
static const gStarterSkinsFemale[] = { 192, 56, 93, 141, 211, 233 };

static gSpawnChoice[MAX_PLAYERS];
new gPendingCharName[MAX_PLAYERS][MAX_PLAYER_NAME + 1];
new gPendingCharGender[MAX_PLAYERS];
new gPendingCharBirthdate[MAX_PLAYERS][16];
new gPendingCharOrigin[MAX_PLAYERS][48];
new gPendingCharSkin[MAX_PLAYERS];

stock bool:Char_IsValidRpName(const name[])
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

stock Char_SetOnlineStatus(charId, bool:online)
{
    if (charId <= 0 || !Db_IsConnected())
    {
        return 0;
    }
    new q[128];
    mysql_format(gDbHandle, q, sizeof(q), "UPDATE characters SET is_online=%d WHERE id=%d", online ? 1 : 0, charId);
    mysql_tquery(gDbHandle, q);
    return 1;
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
        "SELECT id, name, skin, level, cash, bank, gender, origin FROM characters WHERE user_id=%d AND archived_at IS NULL LIMIT 1",
        gPlayer[playerid][pUserId]
    );
    mysql_tquery(gDbHandle, query, "OnCharListFetched", "ii", playerid, gSessionEpoch[playerid]);
    return 1;
}

forward OnCharListFetched(playerid, epoch);
public OnCharListFetched(playerid, epoch)
{
    if (gSessionEpoch[playerid] != epoch || !gPlayer[playerid][pAccountAuthed] || !gPlayer[playerid][pCharSelectOpen]) return 1;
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
        CEF_INT(1),
        CEF_STR(payload));
    return 1;
}

forward OnCefCharUiReady(playerid, browserid);
public OnCefCharUiReady(playerid, browserid)
{
    if (browserid != BROWSER_ID_CHARSELECT || !gPlayer[playerid][pCharSelectOpen] || !gPlayer[playerid][pAccountAuthed])
    {
        return 1;
    }
    Char_FetchList(playerid);
    return 1;
}

forward OnCefCharSelect(playerid, browserid, charId, spawnChoice);
public OnCefCharSelect(playerid, browserid, charId, spawnChoice)
{
    if (browserid != BROWSER_ID_CHARSELECT || !gPlayer[playerid][pCharSelectOpen] || !gPlayer[playerid][pAccountAuthed] || gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pCharPending])
    {
        return 1;
    }

    if (charId <= 0 || !Db_IsConnected())
    {
        Char_SendResult(playerid, false, "Pilihan karakter tidak valid.");
        return 1;
    }

    if (spawnChoice < 0 || spawnChoice > 2) return 1;
    gSpawnChoice[playerid] = spawnChoice;
    gPlayer[playerid][pCharPending] = true;
    new ip[45];
    GetPlayerIp(playerid, ip, sizeof(ip));
    static query[2048];
    mysql_format(
        gDbHandle, query, sizeof(query),
        "SELECT c.id, c.name, c.gender, c.birthdate, c.origin, c.skin, c.cash, c.bank, c.bank_account, c.red_money, c.gopay_balance, " \
        "c.payday_minutes, c.payday_accrued, c.health, c.armour, c.hunger, c.thirst, c.stress, c.knocked_down, " \
        "c.level, c.job_id, c.job_exp, c.has_ktp, c.faction_id, c.faction_rank, c.has_sim, c.has_hunt_license, c.has_bpjs, c.wanted_level, " \
        "IF(c.has_skck = 1 AND (c.skck_expires_at IS NULL OR c.skck_expires_at > NOW()), 1, 0) AS has_skck_eff, " \
        "IF(c.has_sks = 1 AND (c.sks_expires_at IS NULL OR c.sks_expires_at > NOW()), 1, 0) AS has_sks_eff, " \
        "IF(c.has_gunlic = 1 AND (c.gunlic_expires_at IS NULL OR c.gunlic_expires_at > NOW()), 1, 0) AS has_gunlic_eff, " \
        "IFNULL(c.phone_number, '') AS phone_number, c.phone_ui_style, IFNULL(c.hud_style, 'classic') AS hud_style, c.hide_weapons, " \
        "c.playtime_sec, c.pos_x, c.pos_y, c.pos_z, c.pos_a, c.interior, c.virtual_world, " \
        "IF(c.jail_expires_at IS NOT NULL AND c.jail_expires_at > NOW(), GREATEST(0, TIMESTAMPDIFF(SECOND, NOW(), c.jail_expires_at)), 0) AS jail_rem_sec, " \
        "IFNULL(c.jail_reason, '') AS jail_reason, " \
        "IF(c.ic_jail_expires_at IS NOT NULL AND c.ic_jail_expires_at > NOW(), GREATEST(0, TIMESTAMPDIFF(SECOND, NOW(), c.ic_jail_expires_at)), 0) AS ic_jail_rem_sec, " \
        "IFNULL(c.ic_jail_reason, '') AS ic_jail_reason, " \
        "IF(c.mute_expires_at IS NOT NULL AND c.mute_expires_at > NOW(), GREATEST(0, TIMESTAMPDIFF(SECOND, NOW(), c.mute_expires_at)), 0) AS mute_rem_sec, " \
        "IFNULL(c.mute_reason, '') AS mute_reason, " \
        "(SELECT COUNT(*) FROM player_warns pw WHERE pw.user_id = c.user_id AND pw.active = 1) AS active_warns, " \
        "(SELECT COUNT(*) FROM bans b WHERE b.active = 1 AND (b.expires_at IS NULL OR b.expires_at > NOW()) AND (b.user_id = c.user_id OR (b.user_id IS NULL AND b.ip = '%e'))) AS is_banned " \
        "FROM characters c WHERE c.id=%d AND c.user_id=%d AND c.archived_at IS NULL LIMIT 1",
        ip, charId, gPlayer[playerid][pUserId]
    );
    mysql_tquery(gDbHandle, query, "OnCharSelectedLoaded", "ii", playerid, gSessionEpoch[playerid]);
    return 1;
}

forward OnCharSelectedLoaded(playerid, epoch);
public OnCharSelectedLoaded(playerid, epoch)
{
    if (gSessionEpoch[playerid] != epoch || !gPlayer[playerid][pAccountAuthed] || !gPlayer[playerid][pCharSelectOpen]) return 1;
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

    // Titik Cek Ban #3 (Char Load): mencegah masuk kota jika diblokir saat berada di layar CharSelect
    new isBanned = 0;
    cache_get_value_name_int(0, "is_banned", isBanned);
    if (isBanned > 0)
    {
        Char_SendResult(playerid, false, "Akun/IP Anda sedang diblokir. Akses masuk ke kota ditolak.");
        SendClientMessage(playerid, COLOR_ERROR, "[BAN] Akun/IP Anda sedang diblokir dari server.");
        CefBridge_CloseCharSelect(playerid);
        SetTimerEx("OnDelayedKick", 400, false, "i", playerid);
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
    cache_get_value_name_int(0, "red_money", gPlayer[playerid][pRedMoney]);
    cache_get_value_name_int(0, "gopay_balance", gPlayer[playerid][pGopayBalance]);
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
    new hasKtpInt = 0, hasSimInt = 0, hasHuntInt = 0, hasBpjsInt = 0;
    new hasSkckInt = 0, hasSksInt = 0, hasGunlicInt = 0;
    cache_get_value_name_int(0, "level", gPlayer[playerid][pLevel]);
    cache_get_value_name_int(0, "job_id", gPlayer[playerid][pJobId]);
    cache_get_value_name_int(0, "job_exp", gPlayer[playerid][pJobExp]);
    cache_get_value_name_int(0, "has_ktp", hasKtpInt);
    gPlayer[playerid][pHasKtp] = (hasKtpInt != 0);
    cache_get_value_name_int(0, "faction_id", gPlayer[playerid][pFactionId]);
    cache_get_value_name_int(0, "faction_rank", gPlayer[playerid][pFactionRank]);
    cache_get_value_name_int(0, "has_sim", hasSimInt);
    gPlayer[playerid][pHasSim] = (hasSimInt != 0);
    cache_get_value_name_int(0, "has_hunt_license", hasHuntInt);
    gPlayer[playerid][pHasHuntLicense] = (hasHuntInt != 0);
    cache_get_value_name_int(0, "has_bpjs", hasBpjsInt);
    gPlayer[playerid][pHasBpjs] = (hasBpjsInt != 0);
    cache_get_value_name_int(0, "has_skck_eff", hasSkckInt);
    gPlayer[playerid][pHasSkck] = (hasSkckInt != 0);
    cache_get_value_name_int(0, "has_sks_eff", hasSksInt);
    gPlayer[playerid][pHasSks] = (hasSksInt != 0);
    cache_get_value_name_int(0, "has_gunlic_eff", hasGunlicInt);
    gPlayer[playerid][pHasGunlic] = (hasGunlicInt != 0);
    cache_get_value_name_int(0, "wanted_level", gPlayer[playerid][pWantedLevel]);
    new hideWeapInt = 0, phoneUiStyle = 0;
    cache_get_value_name(0, "phone_number", gPlayer[playerid][pPhoneNumber], 16);
    cache_get_value_name_int(0, "phone_ui_style", phoneUiStyle);
    if (phoneUiStyle < 0 || phoneUiStyle > 2) phoneUiStyle = 0;
    gPlayer[playerid][pPhoneUiStyle] = phoneUiStyle;
    cache_get_value_name(0, "hud_style", gPlayer[playerid][pHudStyle], 16);
    if (strcmp(gPlayer[playerid][pHudStyle], "gta6", true) != 0)
    {
        format(gPlayer[playerid][pHudStyle], 16, "classic");
    }
    cache_get_value_name_int(0, "hide_weapons", hideWeapInt);
    gPlayer[playerid][pHideWeapons] = (hideWeapInt != 0);
    if (gPlayer[playerid][pPhoneNumber][0] == '\0' && gPlayer[playerid][pCharId] > 0)
    {
        format(gPlayer[playerid][pPhoneNumber], 16, "555-%04d", 1000 + gPlayer[playerid][pCharId]);
        if (Db_IsConnected())
        {
            new phQ[160];
            mysql_format(gDbHandle, phQ, sizeof(phQ),
                "UPDATE characters SET phone_number='%e' WHERE id=%d",
                gPlayer[playerid][pPhoneNumber], gPlayer[playerid][pCharId]);
            mysql_tquery(gDbHandle, phQ);
        }
    }
    cache_get_value_name_int(0, "playtime_sec", gPlayer[playerid][pPlaytimeSec]);
    cache_get_value_name_float(0, "pos_x", gPlayer[playerid][pPosX]);
    cache_get_value_name_float(0, "pos_y", gPlayer[playerid][pPosY]);
    cache_get_value_name_float(0, "pos_z", gPlayer[playerid][pPosZ]);
    cache_get_value_name_float(0, "pos_a", gPlayer[playerid][pPosA]);
    cache_get_value_name_int(0, "interior", gPlayer[playerid][pInterior]);
    cache_get_value_name_int(0, "virtual_world", gPlayer[playerid][pVirtualWorld]);

    // Muat sisa durasi Jail & Mute dari jam DB (nol gettime() Pawn) + jumlah warn aktif
    new jailRem = 0, icJailRem = 0, muteRem = 0, activeWarns = 0;
    new icJailReason[161];
    cache_get_value_name_int(0, "jail_rem_sec", jailRem);
    cache_get_value_name_int(0, "ic_jail_rem_sec", icJailRem);
    cache_get_value_name(0, "ic_jail_reason", icJailReason, sizeof(icJailReason));
    cache_get_value_name_int(0, "mute_rem_sec", muteRem);
    cache_get_value_name_int(0, "active_warns", activeWarns);
    cache_get_value_name(0, "jail_reason", gAdminState[playerid][asJailReason], 161);
    cache_get_value_name(0, "mute_reason", gAdminState[playerid][asMuteReason], 161);
    CallLocalFunction("Faction_ApplyLoadedIcJail", "iis", playerid, icJailRem, icJailReason);

    gAdminState[playerid][asActiveWarnCount] = (activeWarns > 0) ? activeWarns : 0;
    if (jailRem > 0)
    {
        gAdminState[playerid][asJailed] = true;
        gAdminState[playerid][asJailRemSec] = jailRem;
    }
    if (muteRem > 0)
    {
        gAdminState[playerid][asMuted] = true;
        gAdminState[playerid][asMuteRemSec] = muteRem;
    }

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
    if (!knocked && !jailRem && !icJailRem && !gPlayer[playerid][pInterior] && !gPlayer[playerid][pVirtualWorld])
    {
        switch (gSpawnChoice[playerid])
        {
            case 1: {
                gPlayer[playerid][pPosX] = DEFAULT_SPAWN_X;
                gPlayer[playerid][pPosY] = DEFAULT_SPAWN_Y;
                gPlayer[playerid][pPosZ] = DEFAULT_SPAWN_Z;
                gPlayer[playerid][pPosA] = DEFAULT_SPAWN_A;
            }
            case 2: {
                gPlayer[playerid][pPosX] = 1481.0;
                gPlayer[playerid][pPosY] = -1771.0;
                gPlayer[playerid][pPosZ] = 18.8;
                gPlayer[playerid][pPosA] = 0.0;
            }
        }
    }
    gPlayer[playerid][pLoggedIn] = true;
    Char_SetOnlineStatus(gPlayer[playerid][pCharId], true);

    CefBridge_CloseCharSelect(playerid);
    Inv_LoadFromDb(playerid);
    Veh_OnCharLoaded(playerid);
    CallLocalFunction("Family_OnCharLoaded", "i", playerid);
    CallLocalFunction("Lifestyle_OnCharLoaded", "i", playerid);
    Player_SpawnCharacter(playerid);
    CefBridge_OpenHud(playerid);
    CEF_EmitEvent(playerid, BROWSER_ID_HUD, "evo:crouch", CEF_INT(gEvoKeys[playerid][EK_DUCK]));

    new rpName[MAX_PLAYER_NAME + 1];
    Player_GetRpName(playerid, rpName, sizeof(rpName));
    new welcome[144];
    format(welcome, sizeof(welcome), "Selamat datang kembali di kota, %s! Gunakan /tas, /myv, /garasi, /atm, /report.", rpName);
    Hud_Notify(playerid, "success", "Kota Impian Roleplay", welcome, 5500);
    return 1;
}

forward OnCefCharCreate(playerid, browserid, const charName[], gender, const birthdate[], const origin[], skin);
public OnCefCharCreate(playerid, browserid, const charName[], gender, const birthdate[], const origin[], skin)
{
    if (browserid != BROWSER_ID_CHARSELECT || !gPlayer[playerid][pCharSelectOpen] || !gPlayer[playerid][pAccountAuthed] || gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pCharPending])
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
        "SELECT (SELECT COUNT(*) FROM characters WHERE user_id=%d AND archived_at IS NULL) AS slot_count, (SELECT COUNT(*) FROM characters WHERE name='%e') AS name_taken",
        gPlayer[playerid][pUserId], charName
    );
    mysql_tquery(gDbHandle, query, "OnCharCreateValidated", "ii", playerid, gSessionEpoch[playerid]);
    return 1;
}

forward OnCharCreateValidated(playerid, epoch);
public OnCharCreateValidated(playerid, epoch)
{
    if (gSessionEpoch[playerid] != epoch || !gPlayer[playerid][pAccountAuthed] || !gPlayer[playerid][pCharSelectOpen]) return 1;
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

    if (slotCount >= 1)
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
    mysql_tquery(gDbHandle, query, "OnCharCreateInserted", "ii", playerid, gSessionEpoch[playerid]);
    return 1;
}

forward OnCharCreateInserted(playerid, epoch);
public OnCharCreateInserted(playerid, epoch)
{
    if (gSessionEpoch[playerid] != epoch || !gPlayer[playerid][pAccountAuthed] || !gPlayer[playerid][pCharSelectOpen]) return 1;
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

    // Tugaskan nomor HP unik (555-XXXX) & masukkan skin awal ke lemari pribadi
    new initPh[16], phInitQ[224];
    format(initPh, sizeof(initPh), "555-%04d", 1000 + charId);
    mysql_format(gDbHandle, phInitQ, sizeof(phInitQ),
        "UPDATE characters SET phone_number='%e' WHERE id=%d", initPh, charId);
    mysql_tquery(gDbHandle, phInitQ);
    mysql_format(gDbHandle, phInitQ, sizeof(phInitQ),
        "INSERT IGNORE INTO character_wardrobe (char_id, skin_id, label) VALUES (%d, %d, 'Pakaian Awal')",
        charId, gPendingCharSkin[playerid]);
    mysql_tquery(gDbHandle, phInitQ);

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
    if (browserid != BROWSER_ID_CHARSELECT || !gPlayer[playerid][pCharSelectOpen] || gPlayer[playerid][pCharPending])
    {
        return 1;
    }
    Kick(playerid);
    return 1;
}

CMD:gantikarakter(playerid, const params[])
{
    #pragma unused params
    if (!gPlayer[playerid][pLoggedIn] || !gPlayer[playerid][pAccountAuthed])
    {
        Hud_Notify(playerid, "error", "Ganti Karakter", "Anda belum masuk dengan akun database.", 4000);
        return 1;
    }
    if (gPlayer[playerid][pMaxChars] <= 1 && Admin_GetLevel(playerid) < 1)
    {
        Hud_Notify(playerid, "warning", "Batas Karakter", "Akun Anda hanya memiliki 1 slot karakter. Fitur /gantikarakter hanya untuk akun dengan izin multi-karakter.", 5500);
        return 1;
    }
    if (gPlayer[playerid][pKnockedDown])
    {
        Hud_Notify(playerid, "error", "Ganti Karakter", "Tidak dapat ganti karakter saat sedang pingsan.", 4000);
        return 1;
    }
    if (Admin_IsSpectating(playerid))
    {
        Hud_Notify(playerid, "error", "Ganti Karakter", "Hentikan mode spectate (/spec off) terlebih dahulu sebelum ganti karakter.", 4500);
        return 1;
    }
    if (AdminNoClip_IsActive(playerid))
    {
        Hud_Notify(playerid, "error", "Ganti Karakter", "Matikan mode NoClip (/noclip) terlebih dahulu sebelum ganti karakter.", 4500);
        return 1;
    }
    if (Inv_IsTxBusy(playerid))
    {
        Hud_Notify(playerid, "warning", "Ganti Karakter", "Tunggu transaksi item atau keuangan Anda selesai sebelum ganti karakter.", 4000);
        return 1;
    }
    if (!Db_IsConnected())
    {
        Hud_Notify(playerid, "error", "Ganti Karakter", "Fitur ganti karakter memerlukan koneksi MySQL aktif.", 4000);
        return 1;
    }

    AdminPanel_ForceClose(playerid, "Beralih ke pemilihan karakter.");
    CefBridge_CloseTicket(playerid);
    Admin_StopSpectatorsOf(playerid, "[SPECTATE] Target beralih ke pemilihan karakter; spectate dihentikan otomatis.");

    Player_Save(playerid);
    Char_SetOnlineStatus(gPlayer[playerid][pCharId], false);
    Bank_Close(playerid);
    Shop_Close(playerid);
    Storage_CloseForPlayer(playerid);
    CefBridge_CloseInventory(playerid);
    CefBridge_CloseJob(playerid);
    CefBridge_CloseFaction(playerid);
    CefBridge_ClosePhone(playerid);
    CefBridge_CloseWardrobe(playerid);
    CefBridge_CloseRadial(playerid);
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
