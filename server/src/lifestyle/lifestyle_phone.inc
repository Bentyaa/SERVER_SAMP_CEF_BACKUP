#if defined _SRC_LIFESTYLE_PHONE_INC
    #endinput
#endif
#define _SRC_LIFESTYLE_PHONE_INC

// Sistem Smartphone CEF Kota Impian (/hp, /phone — BROWSER_ID_PHONE = 1013):
//   - Profil Warga & Nomor HP (555-XXXX), Kontak, SMS/WA Persisten, Telepon Antar-Warga (/call, /angkat, /tutup, /p),
//   - Layanan 911 / Gojek / Trans langsung dari HP, Kicau Kota (Twit) & Iklan Baris ($100 atomik), M-Banking & GPS Kota.

forward OnPhoneContactsLoaded(playerid, seq);
forward OnPhoneMessagesLoaded(playerid, seq, const peerNum[]);
forward OnPhonePostsLoaded(playerid, seq, const postType[]);
forward OnPhoneAdPaid(charId, playerid, ok, extraArg);
forward OnCefPhoneUiReady(playerid, browserid);
forward OnCefPhoneClose(playerid, browserid);
forward OnCefPhoneSwitchUi(playerid, browserid, uiStyle);
forward OnPhoneSwitchReopen(playerid, seq);
forward OnCefPhoneAddContact(playerid, browserid, const cName[], const cNumber[]);
forward OnCefPhoneReqMessages(playerid, browserid, const peerNum[]);
forward OnCefPhoneSendSms(playerid, browserid, const targetNum[], const body[]);
forward OnCefPhoneReqPosts(playerid, browserid, const postType[]);
forward OnCefPhoneCreatePost(playerid, browserid, const postType[], const content[]);
forward OnCefPhoneServiceCall(playerid, browserid, const svc[], const note[]);
forward OnCefPhoneDial(playerid, browserid, const targetNum[]);
forward OnCefPhoneCallAction(playerid, browserid, const act[]);
forward OnCefPhoneGps(playerid, browserid, targetCode);

stock Phone_FindOnlineByNumber(const num[])
{
    if (num[0] == '\0') return INVALID_PLAYER_ID;
    for (new idx = 0; idx < gConnectedCount; idx++)
    {
        new p = gConnectedPlayers[idx];
        if (!IsPlayerConnected(p) || !gPlayer[p][pLoggedIn]) continue;
        if (!strcmp(gPlayer[p][pPhoneNumber], num, true)) return p;
    }
    return INVALID_PLAYER_ID;
}

stock Phone_SendFeedback(playerid, bool:ok, const msg[])
{
    if (gPlayer[playerid][pPhoneOpen])
    {
        CEF_EmitEvent(playerid, BROWSER_ID_PHONE, "phone:feedback", CEF_BOOL(ok), CEF_STR(msg));
    }
    else
    {
        Hud_Notify(playerid, ok ? "success" : "warning", "Smartphone", msg, 4200);
    }
}

stock bool:Phone_OpenUi(playerid)
{
    if (!gPlayer[playerid][pLoggedIn] || !gPlayer[playerid][pCefReady] || gPlayer[playerid][pKnockedDown]) return false;
    Lifestyle_CloseCompetingModals(playerid, BROWSER_ID_PHONE);
    if (gPlayer[playerid][pPhoneOpen])
    {
        Phone_SendState(playerid);
        return true;
    }
    return (CefBridge_OpenPhone(playerid) != 0);
}

public bool:Phone_ToggleHotkey(playerid)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS || !IsPlayerConnected(playerid) || !gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pKnockedDown])
    {
        return false;
    }
    if (gPlayer[playerid][pPhoneOpen])
    {
        CefBridge_ClosePhone(playerid);
        return true;
    }
    return Phone_OpenUi(playerid);
}

stock Phone_SendState(playerid)
{
    if (!IsPlayerConnected(playerid) || !gPlayer[playerid][pPhoneOpen] || !Db_IsConnected() || gPlayer[playerid][pCharId] <= 0) return;
    new q[192];
    mysql_format(gDbHandle, q, sizeof(q),
        "SELECT contact_name, contact_number FROM phone_contacts WHERE owner_char_id=%d ORDER BY contact_name ASC LIMIT 12",
        gPlayer[playerid][pCharId]);
    mysql_tquery(gDbHandle, q, "OnPhoneContactsLoaded", "ii", playerid, gLifePlayer[playerid][lpSessionSeq]);
}

public OnPhoneContactsLoaded(playerid, seq)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS || !IsPlayerConnected(playerid)
        || gLifePlayer[playerid][lpSessionSeq] != seq || !gPlayer[playerid][pPhoneOpen]) return 1;

    static contactsJson[1024];
    contactsJson[0] = '\0';
    strcat(contactsJson, "[", sizeof(contactsJson));
    new rows = cache_num_rows();
    new row[128], cName[41], cNum[17], escCN[56], escNum[24];
    for (new r = 0; r < rows && r < 12; r++)
    {
        cache_get_value_name(r, "contact_name", cName, sizeof(cName));
        cache_get_value_name(r, "contact_number", cNum, sizeof(cNum));
        Lifestyle_EscapeJson(cName, escCN, sizeof(escCN));
        Lifestyle_EscapeJson(cNum, escNum, sizeof(escNum));
        format(row, sizeof(row), "%s{\"name\":\"%s\",\"number\":\"%s\",\"online\":%s}",
            r > 0 ? "," : "", escCN, escNum, (Phone_FindOnlineByNumber(cNum) != INVALID_PLAYER_ID) ? "true" : "false");
        if (strlen(contactsJson) + strlen(row) + 4 >= sizeof(contactsJson)) break;
        strcat(contactsJson, row, sizeof(contactsJson));
    }
    strcat(contactsJson, "]", sizeof(contactsJson));

    new ownerRpName[MAX_PLAYER_NAME + 1], escName[48], escPhone[24], escAcc[24], escPeerNum[24], escPeerName[48], facTag[24];
    Player_GetRpName(playerid, ownerRpName, sizeof(ownerRpName));
    Lifestyle_EscapeJson(ownerRpName, escName, sizeof(escName));
    Lifestyle_EscapeJson(gPlayer[playerid][pPhoneNumber], escPhone, sizeof(escPhone));
    Lifestyle_EscapeJson(gEconPlayer[playerid][epBankAccount], escAcc, sizeof(escAcc));
    Lifestyle_EscapeJson(gLifePlayer[playerid][lpCallPeerNumber], escPeerNum, sizeof(escPeerNum));
    Lifestyle_EscapeJson(gLifePlayer[playerid][lpCallPeerName], escPeerName, sizeof(escPeerName));
    new fid = gPlayer[playerid][pFactionId];
    if (fid >= 1 && fid <= FACTION_MAX_ID && gFactions[fid][fdActive]) format(facTag, sizeof(facTag), "%s", gFactions[fid][fdTag]);
    else format(facTag, sizeof(facTag), "Warga");

    static payload[2400];
    format(payload, sizeof(payload),
        "{\"name\":\"%s\",\"phone\":\"%s\",\"uiStyle\":%d,\"cash\":%d,\"bank\":%d,\"bankAcc\":\"%s\"," \
        "\"ktp\":%s,\"sim\":%s,\"bpjs\":%s,\"hunt\":%s,\"factionTag\":\"%s\",\"jobId\":%d," \
        "\"callState\":%d,\"callPeerNum\":\"%s\",\"callPeerName\":\"%s\",\"adPrice\":%d,\"contacts\":%s}",
        escName, escPhone, gPlayer[playerid][pPhoneUiStyle], gPlayer[playerid][pCash], gPlayer[playerid][pBank], escAcc,
        gPlayer[playerid][pHasKtp] ? "true" : "false",
        gPlayer[playerid][pHasSim] ? "true" : "false",
        gPlayer[playerid][pHasBpjs] ? "true" : "false",
        gPlayer[playerid][pHasHuntLicense] ? "true" : "false",
        facTag, gPlayer[playerid][pJobId],
        gLifePlayer[playerid][lpCallState], escPeerNum, escPeerName, LIFE_AD_PRICE, contactsJson);
    CEF_EmitEvent(playerid, BROWSER_ID_PHONE, "phone:state", CEF_STR(payload));
    return 1;
}

stock Phone_RequestMessages(playerid, const peerNum[])
{
    if (!Db_IsConnected() || !gPlayer[playerid][pPhoneOpen]) return;
    new cleanPeer[16];
    Econ_SanitizeText(peerNum, cleanPeer, sizeof(cleanPeer));
    static q[640];
    if (cleanPeer[0] != '\0')
    {
        mysql_format(gDbHandle, q, sizeof(q),
            "SELECT sender_number, sender_name, receiver_number, body, DATE_FORMAT(created_at, '%%H:%%i') AS ts " \
            "FROM phone_messages WHERE (sender_number='%e' AND receiver_number='%e') OR (sender_number='%e' AND receiver_number='%e') " \
            "ORDER BY id DESC LIMIT 12",
            gPlayer[playerid][pPhoneNumber], cleanPeer, cleanPeer, gPlayer[playerid][pPhoneNumber]);
    }
    else
    {
        mysql_format(gDbHandle, q, sizeof(q),
            "SELECT sender_number, sender_name, receiver_number, body, DATE_FORMAT(created_at, '%%d/%%m %%H:%%i') AS ts " \
            "FROM phone_messages WHERE receiver_number='%e' OR sender_number='%e' ORDER BY id DESC LIMIT 12",
            gPlayer[playerid][pPhoneNumber], gPlayer[playerid][pPhoneNumber]);
    }
    mysql_tquery(gDbHandle, q, "OnPhoneMessagesLoaded", "iis", playerid, gLifePlayer[playerid][lpSessionSeq], cleanPeer);
}

public OnPhoneMessagesLoaded(playerid, seq, const peerNum[])
{
    if (playerid < 0 || playerid >= MAX_PLAYERS || !IsPlayerConnected(playerid)
        || gLifePlayer[playerid][lpSessionSeq] != seq || !gPlayer[playerid][pPhoneOpen]) return 1;

    static json[2304];
    new escPeer[24];
    Lifestyle_EscapeJson(peerNum, escPeer, sizeof(escPeer));
    format(json, sizeof(json), "{\"peer\":\"%s\",\"messages\":[", escPeer);
    new rows = cache_num_rows();
    new row[256], sNum[17], sName[33], rNum[17], body[181], ts[20];
    new escSN[24], escName[48], escRN[24], escBody[192], escTs[24];
    for (new r = 0; r < rows && r < 12; r++)
    {
        cache_get_value_name(r, "sender_number", sNum, sizeof(sNum));
        cache_get_value_name(r, "sender_name", sName, sizeof(sName));
        cache_get_value_name(r, "receiver_number", rNum, sizeof(rNum));
        cache_get_value_name(r, "body", body, sizeof(body));
        cache_get_value_name(r, "ts", ts, sizeof(ts));
        Lifestyle_EscapeJson(sNum, escSN, sizeof(escSN));
        Lifestyle_EscapeJson(sName, escName, sizeof(escName));
        Lifestyle_EscapeJson(rNum, escRN, sizeof(escRN));
        Lifestyle_EscapeJson(body, escBody, sizeof(escBody));
        Lifestyle_EscapeJson(ts, escTs, sizeof(escTs));
        format(row, sizeof(row), "%s{\"from\":\"%s\",\"fromName\":\"%s\",\"to\":\"%s\",\"body\":\"%s\",\"ts\":\"%s\"}",
            r > 0 ? "," : "", escSN, escName, escRN, escBody, escTs);
        if (strlen(json) + strlen(row) + 6 >= sizeof(json)) break;
        strcat(json, row, sizeof(json));
    }
    strcat(json, "]}", sizeof(json));
    CEF_EmitEvent(playerid, BROWSER_ID_PHONE, "phone:messages", CEF_STR(json));
    return 1;
}

stock Phone_RequestPosts(playerid, const postType[])
{
    if (!Db_IsConnected() || !gPlayer[playerid][pPhoneOpen]) return;
    new cleanType[16];
    if (!strcmp(postType, "ad", true)) format(cleanType, sizeof(cleanType), "ad");
    else format(cleanType, sizeof(cleanType), "twit");

    new q[256];
    mysql_format(gDbHandle, q, sizeof(q),
        "SELECT author_name, author_number, content, DATE_FORMAT(created_at, '%%d/%%m %%H:%%i') AS ts " \
        "FROM phone_posts WHERE post_type='%e' ORDER BY id DESC LIMIT 10",
        cleanType);
    mysql_tquery(gDbHandle, q, "OnPhonePostsLoaded", "iis", playerid, gLifePlayer[playerid][lpSessionSeq], cleanType);
}

public OnPhonePostsLoaded(playerid, seq, const postType[])
{
    if (playerid < 0 || playerid >= MAX_PLAYERS || !IsPlayerConnected(playerid)
        || gLifePlayer[playerid][lpSessionSeq] != seq || !gPlayer[playerid][pPhoneOpen]) return 1;

    static json[2304];
    format(json, sizeof(json), "{\"postType\":\"%s\",\"posts\":[", !strcmp(postType, "ad", true) ? "ad" : "twit");
    new rows = cache_num_rows();
    new row[256], aName[33], aNum[17], content[181], ts[20];
    new escName[48], escNum[24], escContent[192], escTs[24];
    for (new r = 0; r < rows && r < 10; r++)
    {
        cache_get_value_name(r, "author_name", aName, sizeof(aName));
        cache_get_value_name(r, "author_number", aNum, sizeof(aNum));
        cache_get_value_name(r, "content", content, sizeof(content));
        cache_get_value_name(r, "ts", ts, sizeof(ts));
        Lifestyle_EscapeJson(aName, escName, sizeof(escName));
        Lifestyle_EscapeJson(aNum, escNum, sizeof(escNum));
        Lifestyle_EscapeJson(content, escContent, sizeof(escContent));
        Lifestyle_EscapeJson(ts, escTs, sizeof(escTs));
        format(row, sizeof(row), "%s{\"author\":\"%s\",\"number\":\"%s\",\"content\":\"%s\",\"ts\":\"%s\"}",
            r > 0 ? "," : "", escName, escNum, escContent, escTs);
        if (strlen(json) + strlen(row) + 6 >= sizeof(json)) break;
        strcat(json, row, sizeof(json));
    }
    strcat(json, "]}", sizeof(json));
    CEF_EmitEvent(playerid, BROWSER_ID_PHONE, "phone:posts", CEF_STR(json));
    return 1;
}

// =========================================================================
// Telepon Antar-Warga (Dial / Angkat / Tutup / Bicara /p)
// =========================================================================
stock Phone_EndCall(playerid, bool:notifyPeer = true)
{
    new peer = gLifePlayer[playerid][lpCallPeerPid];
    gLifePlayer[playerid][lpCallState] = LIFE_CALL_IDLE;
    gLifePlayer[playerid][lpCallPeerPid] = INVALID_PLAYER_ID;
    gLifePlayer[playerid][lpCallPeerNumber][0] = '\0';
    gLifePlayer[playerid][lpCallPeerName][0] = '\0';

    if (notifyPeer && peer >= 0 && peer < MAX_PLAYERS && IsPlayerConnected(peer) && gLifePlayer[peer][lpCallPeerPid] == playerid)
    {
        gLifePlayer[peer][lpCallState] = LIFE_CALL_IDLE;
        gLifePlayer[peer][lpCallPeerPid] = INVALID_PLAYER_ID;
        gLifePlayer[peer][lpCallPeerNumber][0] = '\0';
        gLifePlayer[peer][lpCallPeerName][0] = '\0';
        Hud_Notify(peer, "info", "Telepon Berakhir", "Panggilan telepon telah ditutup oleh lawan bicara.", 3800);
        if (gPlayer[peer][pPhoneOpen]) Phone_SendState(peer);
    }
    if (IsPlayerConnected(playerid) && gPlayer[playerid][pPhoneOpen]) Phone_SendState(playerid);
}

stock bool:Phone_DialNumber(playerid, const rawNum[])
{
    if (gLifePlayer[playerid][lpCallState] != LIFE_CALL_IDLE)
    {
        Phone_SendFeedback(playerid, false, "Anda sedang dalam panggilan aktif. Tutup panggilan dulu (/tutup).");
        return false;
    }
    new cleanNum[16];
    Econ_SanitizeText(rawNum, cleanNum, sizeof(cleanNum));
    if (!strcmp(cleanNum, gPlayer[playerid][pPhoneNumber], true))
    {
        Phone_SendFeedback(playerid, false, "Tidak dapat menelepon nomor Anda sendiri.");
        return false;
    }
    new target = Phone_FindOnlineByNumber(cleanNum);
    if (target == INVALID_PLAYER_ID)
    {
        Phone_SendFeedback(playerid, false, "Nomor tujuan tidak aktif atau berada di luar jangkauan.");
        return false;
    }
    if (gLifePlayer[target][lpCallState] != LIFE_CALL_IDLE)
    {
        Phone_SendFeedback(playerid, false, "Nomor tujuan sedang sibuk menerima panggilan lain.");
        return false;
    }

    new myName[MAX_PLAYER_NAME + 1], tName[MAX_PLAYER_NAME + 1];
    Player_GetRpName(playerid, myName, sizeof(myName));
    Player_GetRpName(target, tName, sizeof(tName));

    gLifePlayer[playerid][lpCallState] = LIFE_CALL_RINGING_OUT;
    gLifePlayer[playerid][lpCallPeerPid] = target;
    format(gLifePlayer[playerid][lpCallPeerNumber], 16, "%s", gPlayer[target][pPhoneNumber]);
    format(gLifePlayer[playerid][lpCallPeerName], MAX_PLAYER_NAME + 1, "%s", tName);

    gLifePlayer[target][lpCallState] = LIFE_CALL_RINGING_IN;
    gLifePlayer[target][lpCallPeerPid] = playerid;
    format(gLifePlayer[target][lpCallPeerNumber], 16, "%s", gPlayer[playerid][pPhoneNumber]);
    format(gLifePlayer[target][lpCallPeerName], MAX_PLAYER_NAME + 1, "%s", myName);

    new msg[144];
    format(msg, sizeof(msg), "Panggilan masuk dari %s (%s). Ketik /angkat atau buka /hp untuk menjawab.", myName, gPlayer[playerid][pPhoneNumber]);
    Hud_SendToast(target, "info", "Telepon Masuk", msg, 6000);
    Phone_SendFeedback(playerid, true, "Menghubungi nomor tujuan...");
    if (gPlayer[playerid][pPhoneOpen]) Phone_SendState(playerid);
    if (gPlayer[target][pPhoneOpen]) Phone_SendState(target);
    return true;
}

stock Phone_AnswerCall(playerid)
{
    if (gLifePlayer[playerid][lpCallState] != LIFE_CALL_RINGING_IN)
    {
        Phone_SendFeedback(playerid, false, "Tidak ada panggilan masuk saat ini.");
        return;
    }
    new peer = gLifePlayer[playerid][lpCallPeerPid];
    if (peer < 0 || peer >= MAX_PLAYERS || !IsPlayerConnected(peer) || gLifePlayer[peer][lpCallPeerPid] != playerid)
    {
        Phone_EndCall(playerid, false);
        return;
    }
    gLifePlayer[playerid][lpCallState] = LIFE_CALL_ACTIVE;
    gLifePlayer[peer][lpCallState] = LIFE_CALL_ACTIVE;
    Hud_Notify(playerid, "success", "Telepon Tersambung", "Gunakan /p [pesan] untuk berbicara melalui telepon, /tutup untuk mengakhiri.", 5000);
    Hud_Notify(peer, "success", "Telepon Tersambung", "Panggilan dijawab! Gunakan /p [pesan] untuk berbicara, /tutup untuk mengakhiri.", 5000);
    if (gPlayer[playerid][pPhoneOpen]) Phone_SendState(playerid);
    if (gPlayer[peer][pPhoneOpen]) Phone_SendState(peer);
}

// =========================================================================
// Handler Event CEF Smartphone
// =========================================================================
public OnCefPhoneUiReady(playerid, browserid)
{
    if (browserid != BROWSER_ID_PHONE || !gPlayer[playerid][pLoggedIn] || !gPlayer[playerid][pPhoneOpen]) return 1;
    Phone_SendState(playerid);
    Phone_RequestMessages(playerid, "");
    Phone_RequestPosts(playerid, "twit");
    return 1;
}

public OnCefPhoneClose(playerid, browserid)
{
    if (browserid != BROWSER_ID_PHONE) return 1;
    CefBridge_ClosePhone(playerid);
    return 1;
}

public OnCefPhoneSwitchUi(playerid, browserid, uiStyle)
{
    if (browserid != BROWSER_ID_PHONE || !gPlayer[playerid][pLoggedIn]) return 1;
    new cleanStyle = uiStyle;
    if (cleanStyle < 0 || cleanStyle > 2) cleanStyle = 0;

    if (gPlayer[playerid][pPhoneUiStyle] == cleanStyle)
    {
        Phone_SendFeedback(playerid, true, "Model UI Smartphone tersebut sudah aktif.");
        return 1;
    }

    gPlayer[playerid][pPhoneUiStyle] = cleanStyle;
    if (Db_IsConnected() && gPlayer[playerid][pCharId] > 0)
    {
        new q[160];
        mysql_format(gDbHandle, q, sizeof(q),
            "UPDATE characters SET phone_ui_style=%d WHERE id=%d",
            cleanStyle, gPlayer[playerid][pCharId]);
        mysql_tquery(gDbHandle, q);
    }

    new styleName[32];
    switch (cleanStyle)
    {
        case 1: format(styleName, sizeof(styleName), "Sky Series");
        case 2: format(styleName, sizeof(styleName), "Y-Series Titanium");
        default: format(styleName, sizeof(styleName), "iPhone 14 Pro Max (Default)");
    }
    new msg[112];
    format(msg, sizeof(msg), "Tampilan HP diubah ke %s.", styleName);
    Hud_Notify(playerid, "success", "Model UI Smartphone", msg, 3800);

    CefBridge_ClosePhone(playerid);
    SetTimerEx("OnPhoneSwitchReopen", 140, false, "ii", playerid, gLifePlayer[playerid][lpSessionSeq]);
    return 1;
}

public OnPhoneSwitchReopen(playerid, seq)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS || !IsPlayerConnected(playerid)
        || !gPlayer[playerid][pLoggedIn] || gLifePlayer[playerid][lpSessionSeq] != seq)
    {
        return 1;
    }
    Phone_OpenUi(playerid);
    return 1;
}

public OnCefPhoneAddContact(playerid, browserid, const cName[], const cNumber[])
{
    if (browserid != BROWSER_ID_PHONE || !gPlayer[playerid][pLoggedIn] || !Db_IsConnected()) return 1;
    new cleanName[40], cleanNum[16];
    Econ_SanitizeText(cName, cleanName, sizeof(cleanName));
    Econ_SanitizeText(cNumber, cleanNum, sizeof(cleanNum));
    if (strlen(cleanName) < 2 || strlen(cleanNum) < 4)
    {
        Phone_SendFeedback(playerid, false, "Nama kontak (min 2 kar) & nomor HP (min 4 kar) wajib diisi.");
        return 1;
    }
    new q[384];
    mysql_format(gDbHandle, q, sizeof(q),
        "INSERT INTO phone_contacts (owner_char_id, contact_name, contact_number) VALUES (%d, '%e', '%e') " \
        "ON DUPLICATE KEY UPDATE contact_name=VALUES(contact_name)",
        gPlayer[playerid][pCharId], cleanName, cleanNum);
    mysql_tquery(gDbHandle, q);
    Phone_SendFeedback(playerid, true, "Kontak berhasil disimpan!");
    Phone_SendState(playerid);
    return 1;
}

public OnCefPhoneReqMessages(playerid, browserid, const peerNum[])
{
    if (browserid != BROWSER_ID_PHONE || !gPlayer[playerid][pLoggedIn]) return 1;
    Phone_RequestMessages(playerid, peerNum);
    return 1;
}

public OnCefPhoneSendSms(playerid, browserid, const targetNum[], const body[])
{
    if (browserid != BROWSER_ID_PHONE || !gPlayer[playerid][pLoggedIn] || !Db_IsConnected()) return 1;
    if (gAdminState[playerid][asMuted])
    {
        Phone_SendFeedback(playerid, false, "Anda sedang di-mute dan tidak dapat mengirim SMS.");
        return 1;
    }
    new cleanNum[16], cleanBody[160];
    Econ_SanitizeText(targetNum, cleanNum, sizeof(cleanNum));
    Econ_SanitizeText(body, cleanBody, sizeof(cleanBody));
    if (strlen(cleanNum) < 4 || strlen(cleanBody) < 1)
    {
        Phone_SendFeedback(playerid, false, "Nomor tujuan dan isi pesan wajib diisi.");
        return 1;
    }

    new myName[MAX_PLAYER_NAME + 1];
    Player_GetRpName(playerid, myName, sizeof(myName));
    static q[640];
    mysql_format(gDbHandle, q, sizeof(q),
        "INSERT INTO phone_messages (sender_number, sender_name, receiver_number, body) VALUES ('%e', '%e', '%e', '%e')",
        gPlayer[playerid][pPhoneNumber], myName, cleanNum, cleanBody);
    mysql_tquery(gDbHandle, q);

    new targetPid = Phone_FindOnlineByNumber(cleanNum);
    if (targetPid != INVALID_PLAYER_ID && targetPid != playerid)
    {
        new toast[160];
        format(toast, sizeof(toast), "SMS dari %s (%s): %s", myName, gPlayer[playerid][pPhoneNumber], cleanBody);
        Hud_SendToast(targetPid, "info", "Pesan Baru", toast, 5200);
        if (gPlayer[targetPid][pPhoneOpen]) Phone_RequestMessages(targetPid, gPlayer[playerid][pPhoneNumber]);
    }
    Phone_SendFeedback(playerid, true, "Pesan terkirim!");
    Phone_RequestMessages(playerid, cleanNum);
    return 1;
}

public OnCefPhoneReqPosts(playerid, browserid, const postType[])
{
    if (browserid != BROWSER_ID_PHONE || !gPlayer[playerid][pLoggedIn]) return 1;
    Phone_RequestPosts(playerid, postType);
    return 1;
}

public OnCefPhoneCreatePost(playerid, browserid, const postType[], const content[])
{
    if (browserid != BROWSER_ID_PHONE || !gPlayer[playerid][pLoggedIn] || !Db_IsConnected()) return 1;
    if (gAdminState[playerid][asMuted])
    {
        Phone_SendFeedback(playerid, false, "Anda sedang di-mute dan tidak dapat mengirim postingan.");
        return 1;
    }
    new now = GetTickCount();
    if (now - gLifePlayer[playerid][lpLastPostTick] < 12000)
    {
        Phone_SendFeedback(playerid, false, "Tunggu 12 detik sebelum mengirim kicauan/iklan baru.");
        return 1;
    }
    new cleanContent[150];
    Econ_SanitizeText(content, cleanContent, sizeof(cleanContent));
    if (strlen(cleanContent) < 5)
    {
        Phone_SendFeedback(playerid, false, "Isi kiriman minimal 5 karakter.");
        return 1;
    }

    if (!strcmp(postType, "ad", true))
    {
        if (gLifePlayer[playerid][lpTxBusy] || Inv_IsTxBusy(playerid))
        {
            Phone_SendFeedback(playerid, false, "Tunggu transaksi sebelumnya selesai.");
            return 1;
        }
        if (gPlayer[playerid][pCash] < LIFE_AD_PRICE)
        {
            Phone_SendFeedback(playerid, false, "Saldo tunai kurang ($100 biaya pasang Iklan Kota).");
            return 1;
        }
        gLifePlayer[playerid][lpTxBusy] = true;
        format(gLifePlayer[playerid][lpPendStr], 160, "%s", cleanContent);
        if (!Econ_Charge(playerid, ECON_WALLET_CASH, LIFE_AD_PRICE, "phone_ad", "Iklan Kota Impian", "Biaya Pasang Iklan Baris", "OnPhoneAdPaid", gLifePlayer[playerid][lpSessionSeq]))
        {
            gLifePlayer[playerid][lpTxBusy] = false;
            Phone_SendFeedback(playerid, false, "Gagal memulai transaksi iklan.");
        }
        return 1;
    }

    gLifePlayer[playerid][lpLastPostTick] = now;
    new myName[MAX_PLAYER_NAME + 1];
    Player_GetRpName(playerid, myName, sizeof(myName));
    static q[512];
    mysql_format(gDbHandle, q, sizeof(q),
        "INSERT INTO phone_posts (post_type, char_id, author_name, author_number, content) VALUES ('twit', %d, '%e', '%e', '%e')",
        gPlayer[playerid][pCharId], myName, gPlayer[playerid][pPhoneNumber], cleanContent);
    mysql_tquery(gDbHandle, q);
    Phone_SendFeedback(playerid, true, "Kicauan Kota berhasil dipublikasikan!");
    Phone_RequestPosts(playerid, "twit");
    return 1;
}

public OnPhoneAdPaid(charId, playerid, ok, extraArg)
{
    #pragma unused charId
    if (playerid == INVALID_PLAYER_ID || !IsPlayerConnected(playerid) || gLifePlayer[playerid][lpSessionSeq] != extraArg) return 1;
    gLifePlayer[playerid][lpTxBusy] = false;
    if (ok != 1)
    {
        Phone_SendFeedback(playerid, false, "Iklan gagal dipasang: saldo tunai tidak mencukupi.");
        return 1;
    }
    gLifePlayer[playerid][lpLastPostTick] = GetTickCount();
    new myName[MAX_PLAYER_NAME + 1], adToast[192];
    Player_GetRpName(playerid, myName, sizeof(myName));
    if (Db_IsConnected() && gPlayer[playerid][pCharId] > 0)
    {
        static q[512];
        mysql_format(gDbHandle, q, sizeof(q),
            "INSERT INTO phone_posts (post_type, char_id, author_name, author_number, content) VALUES ('ad', %d, '%e', '%e', '%e')",
            gPlayer[playerid][pCharId], myName, gPlayer[playerid][pPhoneNumber], gLifePlayer[playerid][lpPendStr]);
        mysql_tquery(gDbHandle, q);
    }
    format(adToast, sizeof(adToast), "[IKLAN · %s (%s)]: %s", myName, gPlayer[playerid][pPhoneNumber], gLifePlayer[playerid][lpPendStr]);
    for (new idx = 0; idx < gConnectedCount; idx++)
    {
        new p = gConnectedPlayers[idx];
        if (IsPlayerConnected(p) && gPlayer[p][pLoggedIn]) Hud_SendToast(p, "info", "Iklan Baris Kota", adToast, 6000);
    }
    Phone_SendFeedback(playerid, true, "Iklan Baris berhasil ditayangkan ke seluruh kota ($100)!");
    Phone_SendState(playerid);
    Phone_RequestPosts(playerid, "ad");
    return 1;
}

public OnCefPhoneServiceCall(playerid, browserid, const svc[], const note[])
{
    if (browserid != BROWSER_ID_PHONE || !gPlayer[playerid][pLoggedIn]) return 1;
    new cleanNote[96], pName[MAX_PLAYER_NAME + 1], alert[192];
    Econ_SanitizeText(note, cleanNote, sizeof(cleanNote));
    if (cleanNote[0] == '\0') format(cleanNote, sizeof(cleanNote), "Butuh bantuan di lokasi saya");
    Player_GetRpName(playerid, pName, sizeof(pName));

    if (!strcmp(svc, "911", true))
    {
        new cid = FactionCore_AddDispatch911(playerid, cleanNote);
        format(alert, sizeof(alert), "[911 #%d · %s]: %s (Cek Panel Duty /faksi)", cid, pName, cleanNote);
        Faction_Broadcast(FACTION_SAPD, "warning", "Darurat 911", alert, true, true);
        Faction_Broadcast(FACTION_EMS, "warning", "Darurat 911", alert, true, true);
        Phone_SendFeedback(playerid, true, "Laporan Darurat 911 dikirim ke Panel Dispatch SAPD & EMS!");
    }
    else if (!strcmp(svc, "gojek", true))
    {
        new oid = FactionCore_AddGojekOrder(playerid, cleanNote);
        format(alert, sizeof(alert), "[ORDER GOJEK #%d · %s]: %s (Cek Panel /faksi)", oid, pName, cleanNote);
        Faction_Broadcast(FACTION_GOJEK, "success", "Order Gojek Masuk", alert, true, true);
        Phone_SendFeedback(playerid, true, "Order Gojek dikirim ke driver ON DUTY!");
    }
    else if (!strcmp(svc, "taksi", true))
    {
        new oid = FactionCore_AddTransOrder(playerid, cleanNote);
        format(alert, sizeof(alert), "[DISPATCH TAKSI #%d · %s]: %s (Cek Panel /faksi)", oid, pName, cleanNote);
        Faction_Broadcast(FACTION_TRANS, "info", "Order Taksi Trans", alert, true, true);
        Phone_SendFeedback(playerid, true, "Pesanan Taksi Trans diteruskan ke armada ON DUTY!");
    }
    return 1;
}

public OnCefPhoneDial(playerid, browserid, const targetNum[])
{
    if (browserid != BROWSER_ID_PHONE || !gPlayer[playerid][pLoggedIn]) return 1;
    Phone_DialNumber(playerid, targetNum);
    return 1;
}

public OnCefPhoneCallAction(playerid, browserid, const act[])
{
    if (browserid != BROWSER_ID_PHONE || !gPlayer[playerid][pLoggedIn]) return 1;
    if (!strcmp(act, "answer", true)) Phone_AnswerCall(playerid);
    else if (!strcmp(act, "hangup", true))
    {
        Phone_EndCall(playerid, true);
        Phone_SendFeedback(playerid, true, "Panggilan telepon diakhiri.");
    }
    return 1;
}

public OnCefPhoneGps(playerid, browserid, targetCode)
{
    if (browserid != BROWSER_ID_PHONE || !gPlayer[playerid][pLoggedIn]) return 1;
    new Float:x = 0.0, Float:y = 0.0, Float:z = 0.0, label[48];
    switch (targetCode)
    {
        case 1: { x = DEFAULT_SPAWN_X; y = DEFAULT_SPAWN_Y; z = DEFAULT_SPAWN_Z; format(label, sizeof(label), "Bandara Internasional LS"); }
        case 2: { x = 1481.03; y = -1772.31; z = 18.79; format(label, sizeof(label), "Balai Kota & Disnaker"); }
        case 3: { x = 381.30; y = -1323.20; z = 14.50; format(label, sizeof(label), "Showroom Kendaraan Kota"); }
        case 4: { x = gFactions[FACTION_SAPD][fdDutyX]; y = gFactions[FACTION_SAPD][fdDutyY]; z = gFactions[FACTION_SAPD][fdDutyZ]; format(label, sizeof(label), "Kantor Polda SAPD"); }
        case 5: { x = gFactions[FACTION_EMS][fdDutyX]; y = gFactions[FACTION_EMS][fdDutyY]; z = gFactions[FACTION_EMS][fdDutyZ]; format(label, sizeof(label), "Rumah Sakit EMS"); }
        case 6: { x = gFactions[FACTION_BENGKEL][fdDutyX]; y = gFactions[FACTION_BENGKEL][fdDutyY]; z = gFactions[FACTION_BENGKEL][fdDutyZ]; format(label, sizeof(label), "Bengkel Kota"); }
        case 7: { x = 1741.39; y = -2489.82; z = 13.60; format(label, sizeof(label), "Toko Baju Bandara LS"); }
        case 8: { x = 1293.59; y = -1874.64; z = 13.67; format(label, sizeof(label), "Toko Baju Commerce Kota"); }
        default: return 1;
    }
    SetPlayerCheckpoint(playerid, x, y, z, 5.0);
    new msg[112];
    format(msg, sizeof(msg), "GPS Smartphone diarahkan ke %s!", label);
    Phone_SendFeedback(playerid, true, msg);
    Hud_Notify(playerid, "info", "GPS Kota", msg, 4200);
    return 1;
}

CMD:hp(playerid, const params[])
{
    #pragma unused params
    if (!gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pKnockedDown]) return 1;
    Phone_OpenUi(playerid);
    return 1;
}
alias:hp("phone", "smartphone")

CMD:call(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pKnockedDown]) return 1;
    if (params[0] == '\0')
    {
        Hud_Notify(playerid, "info", "Penggunaan", "/call [nomor HP, mis. 555-1001] atau buka /hp", 4000);
        return 1;
    }
    Phone_DialNumber(playerid, params);
    return 1;
}

CMD:angkat(playerid, const params[])
{
    #pragma unused params
    if (!gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pKnockedDown]) return 1;
    Phone_AnswerCall(playerid);
    return 1;
}

CMD:tutup(playerid, const params[])
{
    #pragma unused params
    if (!gPlayer[playerid][pLoggedIn]) return 1;
    if (gLifePlayer[playerid][lpCallState] == LIFE_CALL_IDLE)
    {
        Hud_Notify(playerid, "info", "Telepon", "Anda tidak sedang dalam panggilan.", 3200);
        return 1;
    }
    Phone_EndCall(playerid, true);
    Hud_Notify(playerid, "info", "Telepon", "Panggilan telepon diakhiri.", 3500);
    return 1;
}
alias:tutup("hangup")

CMD:p(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pKnockedDown]) return 1;
    if (gLifePlayer[playerid][lpCallState] != LIFE_CALL_ACTIVE)
    {
        Hud_Notify(playerid, "warning", "Telepon", "Anda tidak sedang tersambung di telepon aktif.", 3500);
        return 1;
    }
    if (gAdminState[playerid][asMuted] || params[0] == '\0') return 1;
    new peer = gLifePlayer[playerid][lpCallPeerPid];
    if (peer < 0 || peer >= MAX_PLAYERS || !IsPlayerConnected(peer))
    {
        Phone_EndCall(playerid, false);
        return 1;
    }
    new pName[MAX_PLAYER_NAME + 1], clean[120], msg[176];
    Player_GetRpName(playerid, pName, sizeof(pName));
    Econ_SanitizeText(params, clean, sizeof(clean));
    format(msg, sizeof(msg), "[Telepon · %s]: %s", pName, clean);
    Hud_Notify(playerid, "info", "Suara Telepon", msg, 5000);
    Hud_Notify(peer, "info", "Suara Telepon", msg, 5000);
    return 1;
}
