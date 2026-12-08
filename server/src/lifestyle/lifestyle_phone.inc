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

// Fase 2C: M-Banking, Garasi GPS, GoPay/Ojek-Taksi, Kontak Blokir & Unread, Airdrop
forward Phone_NotifyBalanceSync(playerid);
forward OnCefPhoneBankReqHistory(playerid, browserid);
forward OnCefPhoneBankTransfer(playerid, browserid, const targetInput[], amount, const note[]);
forward OnCefPhoneGarageReq(playerid, browserid);
forward OnCefPhoneVehGps(playerid, browserid, vehDbId);
forward OnCefPhoneGopayTopUp(playerid, browserid, amount);
forward OnCefPhoneRideReq(playerid, browserid);
forward OnCefPhoneRideOrder(playerid, browserid, const svcType[], const payMethod[], fareEst, const note[]);
forward OnCefPhoneRideDriverAct(playerid, browserid, const act[], orderId);
forward OnCefPhoneContactBlock(playerid, browserid, const contactNum[], blockFlag);
forward OnCefPhoneAirdropToggle(playerid, browserid, enabled);
forward OnCefPhoneAirdropSend(playerid, browserid, const kind[]);
forward OnCefPhoneAirdropResp(playerid, browserid, accept);
forward OnPhoneBankHistoryLoaded(playerid, seq);
forward OnPhoneBankTransferLookup(playerid, seq, amount, const note[]);
forward OnPhoneBankTransferDone(charId, playerid, ok, amount);
forward OnPhoneGopayTopUpDone(charId, playerid, ok, amount);
forward OnPhoneRideGopayDone(charId, passengerPid, ok, driverPid);
forward OnPhoneSmsBlockChecked(playerid, seq, const targetNum[], const body[]);
forward OnPhoneDialBlockChecked(playerid, seq, targetPid, targetCharId);

enum E_PHONE_AIRDROP
{
    bool:adPending,
    adSenderPid,
    adSenderName[MAX_PLAYER_NAME + 1],
    adSenderPhone[16],
    adKind[16],
    Float:adX,
    Float:adY,
    Float:adZ
};

enum E_PHONE_ORDER_META
{
    pomOrderId,
    bool:pomIsTrans,
    bool:pomUseGopay,
    pomFare
};

new gPhoneAirdrop[MAX_PLAYERS][E_PHONE_AIRDROP];
new gPhoneOrderMeta[16][E_PHONE_ORDER_META];
new gPhoneOrderMetaCursor = 0;

static stock Phone_SaveOrderMeta(orderId, bool:isTrans, bool:useGopay, fare)
{
    new idx = gPhoneOrderMetaCursor % 16;
    gPhoneOrderMetaCursor++;
    gPhoneOrderMeta[idx][pomOrderId] = orderId;
    gPhoneOrderMeta[idx][pomIsTrans] = isTrans;
    gPhoneOrderMeta[idx][pomUseGopay] = useGopay;
    gPhoneOrderMeta[idx][pomFare] = fare;
}

static stock Phone_FindOrderMeta(orderId, bool:isTrans, &bool:useGopay, &fare)
{
    useGopay = false;
    fare = 0;
    for (new i = 0; i < 16; i++)
    {
        if (gPhoneOrderMeta[i][pomOrderId] == orderId && gPhoneOrderMeta[i][pomIsTrans] == isTrans)
        {
            useGopay = gPhoneOrderMeta[i][pomUseGopay];
            fare = gPhoneOrderMeta[i][pomFare];
            return 1;
        }
    }
    return 0;
}

public Phone_NotifyBalanceSync(playerid)
{
    if (playerid >= 0 && playerid < MAX_PLAYERS && IsPlayerConnected(playerid) && gPlayer[playerid][pPhoneOpen])
    {
        Phone_SendState(playerid);
        OnCefPhoneBankReqHistory(playerid, BROWSER_ID_PHONE);
    }
    return 1;
}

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
    new q[256];
    mysql_format(gDbHandle, q, sizeof(q),
        "SELECT contact_name, contact_number, is_blocked, unread_count FROM phone_contacts WHERE owner_char_id=%d ORDER BY contact_name ASC LIMIT 12",
        gPlayer[playerid][pCharId]);
    mysql_tquery(gDbHandle, q, "OnPhoneContactsLoaded", "ii", playerid, gLifePlayer[playerid][lpSessionSeq]);
}

public OnPhoneContactsLoaded(playerid, seq)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS || !IsPlayerConnected(playerid)
        || gLifePlayer[playerid][lpSessionSeq] != seq || !gPlayer[playerid][pPhoneOpen]) return 1;

    static contactsJson[1408];
    contactsJson[0] = '\0';
    strcat(contactsJson, "[", sizeof(contactsJson));
    new rows = cache_num_rows();
    new row[168], cName[41], cNum[17], escCN[56], escNum[24], blk = 0, unrd = 0, totalUnread = 0;
    for (new r = 0; r < rows && r < 12; r++)
    {
        cache_get_value_name(r, "contact_name", cName, sizeof(cName));
        cache_get_value_name(r, "contact_number", cNum, sizeof(cNum));
        cache_get_value_name_int(r, "is_blocked", blk);
        cache_get_value_name_int(r, "unread_count", unrd);
        if (unrd > 0) totalUnread += unrd;
        Lifestyle_EscapeJson(cName, escCN, sizeof(escCN));
        Lifestyle_EscapeJson(cNum, escNum, sizeof(escNum));
        format(row, sizeof(row), "%s{\"name\":\"%s\",\"number\":\"%s\",\"online\":%s,\"blocked\":%s,\"unread\":%d}",
            r > 0 ? "," : "", escCN, escNum,
            (Phone_FindOnlineByNumber(cNum) != INVALID_PLAYER_ID) ? "true" : "false",
            (blk != 0) ? "true" : "false", unrd);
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

    static payload[2944];
    format(payload, sizeof(payload),
        "{\"name\":\"%s\",\"phone\":\"%s\",\"uiStyle\":%d,\"cash\":%d,\"bank\":%d,\"gopay\":%d,\"redMoney\":%d,\"bankAcc\":\"%s\"," \
        "\"ktp\":%s,\"sim\":%s,\"bpjs\":%s,\"hunt\":%s,\"skck\":%s,\"sks\":%s,\"gunlic\":%s," \
        "\"factionId\":%d,\"factionTag\":\"%s\",\"duty\":%s,\"jobId\":%d,\"airdrop\":%s,\"totalUnread\":%d," \
        "\"callState\":%d,\"callPeerNum\":\"%s\",\"callPeerName\":\"%s\",\"adPrice\":%d,\"contacts\":%s}",
        escName, escPhone, gPlayer[playerid][pPhoneUiStyle],
        gPlayer[playerid][pCash], gPlayer[playerid][pBank], gPlayer[playerid][pGopayBalance], Inv_CountItem(playerid, INV_ITEM_RED_MONEY), escAcc,
        gPlayer[playerid][pHasKtp] ? "true" : "false",
        gPlayer[playerid][pHasSim] ? "true" : "false",
        gPlayer[playerid][pHasBpjs] ? "true" : "false",
        gPlayer[playerid][pHasHuntLicense] ? "true" : "false",
        gPlayer[playerid][pHasSkck] ? "true" : "false",
        gPlayer[playerid][pHasSks] ? "true" : "false",
        gPlayer[playerid][pHasGunlic] ? "true" : "false",
        fid, facTag, gFactionPlayer[playerid][fpDuty] ? "true" : "false",
        gPlayer[playerid][pJobId], gPlayer[playerid][pAirdropEnabled] ? "true" : "false", totalUnread,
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
        new uq[256];
        mysql_format(gDbHandle, uq, sizeof(uq),
            "UPDATE phone_contacts SET unread_count = 0 WHERE owner_char_id = %d AND contact_number = '%e' AND unread_count > 0",
            gPlayer[playerid][pCharId], cleanPeer);
        mysql_tquery(gDbHandle, uq);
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

    if (Db_IsConnected() && gPlayer[target][pCharId] > 0)
    {
        new bq[256];
        mysql_format(gDbHandle, bq, sizeof(bq),
            "SELECT is_blocked FROM phone_contacts WHERE owner_char_id = %d AND contact_number = '%e' LIMIT 1",
            gPlayer[target][pCharId], gPlayer[playerid][pPhoneNumber]);
        mysql_tquery(gDbHandle, bq, "OnPhoneDialBlockChecked", "iiii",
            playerid, gLifePlayer[playerid][lpSessionSeq], target, gPlayer[target][pCharId]);
        return true;
    }

    Phone_FinishDialConnect(playerid, target);
    return true;
}

public OnPhoneDialBlockChecked(playerid, seq, targetPid, targetCharId)
{
    if (!IsPlayerConnected(playerid) || gLifePlayer[playerid][lpSessionSeq] != seq) return 1;
    if (cache_num_rows() > 0)
    {
        new blk = 0;
        cache_get_value_name_int(0, "is_blocked", blk);
        if (blk != 0)
        {
            Phone_SendFeedback(playerid, false, "Panggilan ditolak: nomor Anda sedang diblokir oleh pemilik nomor.");
            return 1;
        }
    }
    if (!IsPlayerConnected(targetPid) || gPlayer[targetPid][pCharId] != targetCharId || gLifePlayer[targetPid][lpCallState] != LIFE_CALL_IDLE)
    {
        Phone_SendFeedback(playerid, false, "Nomor tujuan sedang tidak tersedia atau sibuk.");
        return 1;
    }
    Phone_FinishDialConnect(playerid, targetPid);
    return 1;
}

static stock Phone_FinishDialConnect(playerid, target)
{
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
    if (gPhoneAirdrop[playerid][adPending])
    {
        Phone_EmitPendingAirdrop(playerid);
    }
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

    new bq[384];
    mysql_format(gDbHandle, bq, sizeof(bq),
        "SELECT pc.is_blocked FROM phone_contacts pc JOIN characters c ON c.id = pc.owner_char_id " \
        "WHERE c.phone_number = '%e' AND pc.contact_number = '%e' LIMIT 1",
        cleanNum, gPlayer[playerid][pPhoneNumber]);
    mysql_tquery(gDbHandle, bq, "OnPhoneSmsBlockChecked", "iiss",
        playerid, gLifePlayer[playerid][lpSessionSeq], cleanNum, cleanBody);
    return 1;
}

public OnPhoneSmsBlockChecked(playerid, seq, const targetNum[], const body[])
{
    if (!IsPlayerConnected(playerid) || gLifePlayer[playerid][lpSessionSeq] != seq) return 1;
    if (cache_num_rows() > 0)
    {
        new blk = 0;
        cache_get_value_name_int(0, "is_blocked", blk);
        if (blk != 0)
        {
            Phone_SendFeedback(playerid, false, "Pesan ditolak: nomor Anda diblokir oleh penerima.");
            return 1;
        }
    }

    new myName[MAX_PLAYER_NAME + 1];
    Player_GetRpName(playerid, myName, sizeof(myName));
    static q[640];
    mysql_format(gDbHandle, q, sizeof(q),
        "INSERT INTO phone_messages (sender_number, sender_name, receiver_number, body) VALUES ('%e', '%e', '%e', '%e')",
        gPlayer[playerid][pPhoneNumber], myName, targetNum, body);
    mysql_tquery(gDbHandle, q);

    // Tambah unread_count di daftar kontak penerima (jika tersimpan)
    mysql_format(gDbHandle, q, sizeof(q),
        "UPDATE phone_contacts pc JOIN characters c ON c.id = pc.owner_char_id SET pc.unread_count = LEAST(99, pc.unread_count + 1) " \
        "WHERE c.phone_number = '%e' AND pc.contact_number = '%e'",
        targetNum, gPlayer[playerid][pPhoneNumber]);
    mysql_tquery(gDbHandle, q);

    new targetPid = Phone_FindOnlineByNumber(targetNum);
    if (targetPid != INVALID_PLAYER_ID && targetPid != playerid)
    {
        new toast[160];
        format(toast, sizeof(toast), "SMS dari %s (%s): %s", myName, gPlayer[playerid][pPhoneNumber], body);
        Hud_SendToast(targetPid, "info", "Pesan Baru", toast, 5200);
        if (gPlayer[targetPid][pPhoneOpen])
        {
            Phone_SendState(targetPid);
            Phone_RequestMessages(targetPid, gPlayer[playerid][pPhoneNumber]);
        }
    }
    Phone_SendFeedback(playerid, true, "Pesan terkirim!");
    Phone_RequestMessages(playerid, targetNum);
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

// =========================================================================
// Perluasan Smartphone Fase 2C: M-Banking, Garasi GPS, GoPay, Blokir & Airdrop
// =========================================================================
public OnCefPhoneBankReqHistory(playerid, browserid)
{
    if (browserid != BROWSER_ID_PHONE || !gPlayer[playerid][pLoggedIn] || !gPlayer[playerid][pPhoneOpen] || !Db_IsConnected()) return 1;
    new q[320];
    mysql_format(gDbHandle, q, sizeof(q),
        "SELECT tx_type, amount, balance_after, IFNULL(counterparty_name, '-') AS cp, IFNULL(note, '') AS note, " \
        "DATE_FORMAT(created_at, '%%d/%%m %%H:%%i') AS ts FROM bank_transactions WHERE owner_char_id = %d ORDER BY id DESC LIMIT 10",
        gPlayer[playerid][pCharId]);
    mysql_tquery(gDbHandle, q, "OnPhoneBankHistoryLoaded", "ii", playerid, gLifePlayer[playerid][lpSessionSeq]);
    return 1;
}

public OnPhoneBankHistoryLoaded(playerid, seq)
{
    if (!IsPlayerConnected(playerid) || gLifePlayer[playerid][lpSessionSeq] != seq || !gPlayer[playerid][pPhoneOpen]) return 1;
    new escAcc[24];
    Lifestyle_EscapeJson(gEconPlayer[playerid][epBankAccount], escAcc, sizeof(escAcc));
    static json[2600];
    format(json, sizeof(json), "{\"bank\":%d,\"gopay\":%d,\"acc\":\"%s\",\"items\":[",
        gPlayer[playerid][pBank], gPlayer[playerid][pGopayBalance], escAcc);
    new rows = cache_num_rows();
    for (new r = 0; r < rows; r++)
    {
        new amt, bal, tType[25], cp[40], nt[72], ts[20];
        new escType[32], escCp[48], escNt[96], row[288];
        cache_get_value_name(r, "tx_type", tType, sizeof(tType));
        cache_get_value_name_int(r, "amount", amt);
        cache_get_value_name_int(r, "balance_after", bal);
        cache_get_value_name(r, "cp", cp, sizeof(cp));
        cache_get_value_name(r, "note", nt, sizeof(nt));
        cache_get_value_name(r, "ts", ts, sizeof(ts));
        Lifestyle_EscapeJson(tType, escType, sizeof(escType));
        Lifestyle_EscapeJson(cp, escCp, sizeof(escCp));
        Lifestyle_EscapeJson(nt, escNt, sizeof(escNt));
        format(row, sizeof(row), "%s{\"type\":\"%s\",\"amount\":%d,\"bal\":%d,\"cp\":\"%s\",\"note\":\"%s\",\"ts\":\"%s\"}",
            r > 0 ? "," : "", escType, amt, bal, escCp, escNt, ts);
        if (strlen(json) + strlen(row) + 6 >= sizeof(json)) break;
        strcat(json, row, sizeof(json));
    }
    strcat(json, "]}", sizeof(json));
    CEF_EmitEvent(playerid, BROWSER_ID_PHONE, "phone:bank_history", CEF_STR(json));
    return 1;
}

public OnCefPhoneBankTransfer(playerid, browserid, const targetInput[], amount, const note[])
{
    if (browserid != BROWSER_ID_PHONE || !gPlayer[playerid][pLoggedIn] || !Db_IsConnected()) return 1;
    if (amount < 10 || amount > 50000000)
    {
        Phone_SendFeedback(playerid, false, "Nominal transfer harus antara $10 hingga $50.000.000.");
        return 1;
    }
    if (gPlayer[playerid][pBank] < amount)
    {
        Phone_SendFeedback(playerid, false, "Saldo rekening bank Anda tidak mencukupi.");
        return 1;
    }

    new cleanTarget[24], cleanNote[65];
    Econ_SanitizeText(targetInput, cleanTarget, sizeof(cleanTarget));
    Econ_SanitizeText(note, cleanNote, sizeof(cleanNote));
    if (cleanTarget[0] == '\0')
    {
        Phone_SendFeedback(playerid, false, "Masukkan Nomor Rekening (8 digit) atau ID Pemain tujuan.");
        return 1;
    }

    // 1. Cek jika 8 digit nomor rekening bank
    if (Econ_IsValidAccountNumber(cleanTarget))
    {
        if (!strcmp(cleanTarget, gEconPlayer[playerid][epBankAccount], false))
        {
            Phone_SendFeedback(playerid, false, "Tidak dapat mentransfer ke rekening Anda sendiri.");
            return 1;
        }
        new q[256];
        mysql_format(gDbHandle, q, sizeof(q),
            "SELECT id, user_id, name FROM characters WHERE bank_account = '%e' LIMIT 1", cleanTarget);
        mysql_tquery(gDbHandle, q, "OnPhoneBankTransferLookup", "iiis",
            playerid, gLifePlayer[playerid][lpSessionSeq], amount, cleanNote);
        return 1;
    }

    // 2. Jika bukan 8 digit -> cek ID pemain online
    new tPid = -1;
    if (!Econ_ParsePositiveInt(cleanTarget, tPid))
    {
        if (!strcmp(cleanTarget, "0", false)) tPid = 0;
        else
        {
            Phone_SendFeedback(playerid, false, "Tujuan wajib berupa 8 digit No. Rekening atau ID Pemain online.");
            return 1;
        }
    }
    if (tPid < 0 || tPid >= MAX_PLAYERS || !IsPlayerConnected(tPid) || !gPlayer[tPid][pLoggedIn] || tPid == playerid)
    {
        Phone_SendFeedback(playerid, false, "ID Pemain tujuan tidak online atau tidak valid.");
        return 1;
    }
    new tName[MAX_PLAYER_NAME + 1];
    Player_GetRpName(tPid, tName, sizeof(tName));
    if (!Econ_TransferBank(playerid, gPlayer[tPid][pCharId], gPlayer[tPid][pUserId], tName, amount, cleanNote, "OnPhoneBankTransferDone", amount))
    {
        Phone_SendFeedback(playerid, false, "Transaksi M-Banking sedang sibuk. Coba sesaat lagi.");
    }
    return 1;
}

public OnPhoneBankTransferLookup(playerid, seq, amount, const note[])
{
    if (!IsPlayerConnected(playerid) || gLifePlayer[playerid][lpSessionSeq] != seq) return 1;
    if (cache_num_rows() <= 0)
    {
        Phone_SendFeedback(playerid, false, "Nomor rekening tujuan tidak ditemukan.");
        return 1;
    }
    new tCid = 0, tUid = 0, tName[MAX_PLAYER_NAME + 1];
    cache_get_value_name_int(0, "id", tCid);
    cache_get_value_name_int(0, "user_id", tUid);
    cache_get_value_name(0, "name", tName, sizeof(tName));
    if (tCid <= 0 || tCid == gPlayer[playerid][pCharId])
    {
        Phone_SendFeedback(playerid, false, "Rekening tujuan tidak valid.");
        return 1;
    }
    if (!Econ_TransferBank(playerid, tCid, tUid, tName, amount, note, "OnPhoneBankTransferDone", amount))
    {
        Phone_SendFeedback(playerid, false, "Gagal memulai transfer M-Banking. Coba sesaat lagi.");
    }
    return 1;
}

public OnPhoneBankTransferDone(charId, playerid, ok, amount)
{
    #pragma unused charId
    if (playerid == INVALID_PLAYER_ID || !IsPlayerConnected(playerid)) return 1;
    if (!ok)
    {
        Phone_SendFeedback(playerid, false, "Transfer M-Banking gagal (cek saldo atau batas saldo penerima).");
        return 1;
    }
    new msg[128];
    format(msg, sizeof(msg), "Transfer M-Banking sebesar $%d berhasil dikirim!", amount);
    Phone_SendFeedback(playerid, true, msg);
    if (gPlayer[playerid][pPhoneOpen])
    {
        Phone_SendState(playerid);
        OnCefPhoneBankReqHistory(playerid, BROWSER_ID_PHONE);
    }
    return 1;
}

public OnCefPhoneGarageReq(playerid, browserid)
{
    if (browserid != BROWSER_ID_PHONE || !gPlayer[playerid][pLoggedIn] || !gPlayer[playerid][pPhoneOpen]) return 1;
    static json[2400];
    format(json, sizeof(json), "{\"vehicles\":[");
    new bool:first = true;
    for (new s = 0; s < VEH_MAX_OWNED_PER_CHAR; s++)
    {
        if (!gPlayerOwnedVeh[playerid][s][ovUsed]) continue;
        new escName[64], escPlate[32], statusStr[16], locStr[64], escLoc[80], row[320];
        Lifestyle_EscapeJson(gPlayerOwnedVeh[playerid][s][ovName], escName, sizeof(escName));
        Lifestyle_EscapeJson(gPlayerOwnedVeh[playerid][s][ovPlate], escPlate, sizeof(escPlate));
        new vid = gPlayerOwnedVeh[playerid][s][ovSampVehId];
        if (gPlayerOwnedVeh[playerid][s][ovImpounded])
        {
            format(statusStr, sizeof(statusStr), "impound");
            format(locStr, sizeof(locStr), "Impound SAPD ($%d)", gPlayerOwnedVeh[playerid][s][ovImpoundFee]);
        }
        else if (gPlayerOwnedVeh[playerid][s][ovInInsurance])
        {
            format(statusStr, sizeof(statusStr), "insurance");
            format(locStr, sizeof(locStr), "Kantor Asuransi");
        }
        else if (vid != INVALID_VEHICLE_ID && vid > 0 && vid < MAX_VEHICLES && IsValidVehicle(vid))
        {
            format(statusStr, sizeof(statusStr), "active");
            format(locStr, sizeof(locStr), "Aktif di Jalan");
        }
        else
        {
            format(statusStr, sizeof(statusStr), "garage");
            VehWorld_GetGarageNameById((gPlayerOwnedVeh[playerid][s][ovParkedGarageId] > 0) ? gPlayerOwnedVeh[playerid][s][ovParkedGarageId] : 1, locStr, sizeof(locStr));
        }
        Lifestyle_EscapeJson(locStr, escLoc, sizeof(escLoc));
        format(row, sizeof(row),
            "%s{\"id\":%d,\"model\":%d,\"name\":\"%s\",\"plate\":\"%s\",\"fuel\":%d,\"status\":\"%s\",\"loc\":\"%s\",\"ins\":%d}",
            first ? "" : ",", gPlayerOwnedVeh[playerid][s][ovDbId], gPlayerOwnedVeh[playerid][s][ovModel],
            escName, escPlate, gPlayerOwnedVeh[playerid][s][ovFuel], statusStr, escLoc, gPlayerOwnedVeh[playerid][s][ovInsuranceSlots]);
        if (strlen(json) + strlen(row) + 6 >= sizeof(json)) break;
        strcat(json, row, sizeof(json));
        first = false;
    }
    strcat(json, "]}", sizeof(json));
    CEF_EmitEvent(playerid, BROWSER_ID_PHONE, "phone:garage_list", CEF_STR(json));
    return 1;
}

public OnCefPhoneVehGps(playerid, browserid, vehDbId)
{
    if (browserid != BROWSER_ID_PHONE || !gPlayer[playerid][pLoggedIn]) return 1;
    new slot = Veh_FindOwnedSlotByDbId(playerid, vehDbId);
    if (slot == -1)
    {
        Phone_SendFeedback(playerid, false, "Kendaraan tidak ditemukan.");
        return 1;
    }
    if (gPlayerOwnedVeh[playerid][slot][ovImpounded])
    {
        Minimap_SetManualWaypoint(playerid, VEH_IMPOUND_NPC_X, VEH_IMPOUND_NPC_Y, VEH_IMPOUND_NPC_Z, 5.0);
        Phone_SendFeedback(playerid, true, "GPS Ungu diarahkan ke Loket Impound SAPD.");
        return 1;
    }
    if (gPlayerOwnedVeh[playerid][slot][ovInInsurance])
    {
        if (gInsuranceOfficeCount > 0)
            Minimap_SetManualWaypoint(playerid, gInsuranceOffices[0][ioPosX], gInsuranceOffices[0][ioPosY], gInsuranceOffices[0][ioPosZ], 5.0);
        Phone_SendFeedback(playerid, true, "GPS Ungu diarahkan ke Kantor Asuransi Kendaraan.");
        return 1;
    }
    new vid = gPlayerOwnedVeh[playerid][slot][ovSampVehId];
    if (vid != INVALID_VEHICLE_ID && vid > 0 && vid < MAX_VEHICLES && IsValidVehicle(vid))
    {
        new Float:vx, Float:vy, Float:vz;
        GetVehiclePos(vid, vx, vy, vz);
        Minimap_SetManualWaypoint(playerid, vx, vy, vz, 5.0);
        Phone_SendFeedback(playerid, true, "GPS Ungu diarahkan ke posisi aktif kendaraan Anda!");
        return 1;
    }
    new gId = gPlayerOwnedVeh[playerid][slot][ovParkedGarageId];
    if (gId > VEH_FAMILY_GARAGE_ID_OFFSET)
    {
        if (CallLocalFunction("FamilyGarage_LocateForPlayer", "ii", playerid, gId - VEH_FAMILY_GARAGE_ID_OFFSET) != 0)
        {
            Phone_SendFeedback(playerid, true, "GPS Ungu diarahkan ke Garasi Gang tempat kendaraan tersimpan.");
            return 1;
        }
    }
    else if (gId > VEH_PRIV_GARAGE_ID_OFFSET)
    {
        if (CallLocalFunction("PropGarage_LocateForPlayer", "ii", playerid, gId - VEH_PRIV_GARAGE_ID_OFFSET) != 0)
        {
            Phone_SendFeedback(playerid, true, "GPS Ungu diarahkan ke Garasi Pribadi tempat kendaraan tersimpan.");
            return 1;
        }
    }
    for (new i = 0; i < gPublicGarageCount; i++)
    {
        if (gPublicGarages[i][pgActive] && gPublicGarages[i][pgId] == ((gId > 0) ? gId : 1))
        {
            Minimap_SetManualWaypoint(playerid, gPublicGarages[i][pgPosX], gPublicGarages[i][pgPosY], gPublicGarages[i][pgPosZ], 5.0);
            Phone_SendFeedback(playerid, true, "GPS Ungu diarahkan ke Garasi Umum tempat kendaraan tersimpan.");
            return 1;
        }
    }
    Phone_SendFeedback(playerid, false, "Lokasi garasi kendaraan tidak ditemukan.");
    return 1;
}

public OnCefPhoneGopayTopUp(playerid, browserid, amount)
{
    if (browserid != BROWSER_ID_PHONE || !gPlayer[playerid][pLoggedIn]) return 1;
    if (amount < 100 || amount > 5000000)
    {
        Phone_SendFeedback(playerid, false, "Top-Up GoPay minimal $100 dan maksimal $5.000.000.");
        return 1;
    }
    if (gPlayer[playerid][pBank] < amount)
    {
        Phone_SendFeedback(playerid, false, "Saldo rekening bank tidak cukup untuk Top-Up GoPay.");
        return 1;
    }
    if (!Econ_GopayTopUp(playerid, amount, "OnPhoneGopayTopUpDone", amount))
    {
        Phone_SendFeedback(playerid, false, "Transaksi GoPay sedang sibuk. Coba sesaat lagi.");
    }
    return 1;
}

public OnPhoneGopayTopUpDone(charId, playerid, ok, amount)
{
    #pragma unused charId
    if (playerid == INVALID_PLAYER_ID || !IsPlayerConnected(playerid)) return 1;
    if (!ok)
    {
        Phone_SendFeedback(playerid, false, "Top-Up GoPay gagal diproses di database.");
        return 1;
    }
    new msg[128];
    format(msg, sizeof(msg), "Top-Up GoPay sebesar $%d dari Bank berhasil!", amount);
    Phone_SendFeedback(playerid, true, msg);
    if (gPlayer[playerid][pPhoneOpen])
    {
        Phone_SendState(playerid);
        OnCefPhoneBankReqHistory(playerid, BROWSER_ID_PHONE);
        OnCefPhoneRideReq(playerid, BROWSER_ID_PHONE);
    }
    return 1;
}

public OnCefPhoneRideReq(playerid, browserid)
{
    if (browserid != BROWSER_ID_PHONE || !gPlayer[playerid][pLoggedIn] || !gPlayer[playerid][pPhoneOpen]) return 1;
    new fid = gPlayer[playerid][pFactionId];
    new bool:isDriver = ((fid == FACTION_GOJEK || fid == FACTION_TRANS) && gFactionPlayer[playerid][fpDuty]);
    new bool:isTrans = (fid == FACTION_TRANS);
    new Float:px, Float:py, Float:pz;
    GetPlayerPos(playerid, px, py, pz);

    static ordJson[1400];
    format(ordJson, sizeof(ordJson), "[");
    new bool:first = true;
    for (new i = 0; i < FACTION_ORDER_MAX; i++)
    {
        new bool:act = isTrans ? gTransOrders[i][fcActive] : gGojekOrders[i][fcActive];
        if (!act) continue;
        new oid = isTrans ? gTransOrders[i][fcId] : gGojekOrders[i][fcId];
        new callerPid = isTrans ? gTransOrders[i][fcCallerPid] : gGojekOrders[i][fcCallerPid];
        new claimedPid = isTrans ? gTransOrders[i][fcClaimedByPid] : gGojekOrders[i][fcClaimedByPid];
        if (!isDriver && callerPid != playerid) continue;

        new Float:ox = isTrans ? gTransOrders[i][fcPosX] : gGojekOrders[i][fcPosX];
        new Float:oy = isTrans ? gTransOrders[i][fcPosY] : gGojekOrders[i][fcPosY];
        new Float:oz = isTrans ? gTransOrders[i][fcPosZ] : gGojekOrders[i][fcPosZ];
        new dist = floatround(VectorSize(ox - px, oy - py, oz - pz));
        new escC[48], escM[112], bool:useGp = false, fare = 0, row[240];
        if (isTrans)
        {
            Lifestyle_EscapeJson(gTransOrders[i][fcCallerName], escC, sizeof(escC));
            Lifestyle_EscapeJson(gTransOrders[i][fcMessage], escM, sizeof(escM));
        }
        else
        {
            Lifestyle_EscapeJson(gGojekOrders[i][fcCallerName], escC, sizeof(escC));
            Lifestyle_EscapeJson(gGojekOrders[i][fcMessage], escM, sizeof(escM));
        }
        Phone_FindOrderMeta(oid, isTrans, useGp, fare);
        format(row, sizeof(row), "%s{\"id\":%d,\"caller\":\"%s\",\"note\":\"%s\",\"dist\":%d,\"pay\":\"%s\",\"fare\":%d,\"claimed\":%s,\"mine\":%s}",
            first ? "" : ",", oid, escC, escM, dist, useGp ? "gopay" : "cash", fare,
            (claimedPid != INVALID_PLAYER_ID) ? "true" : "false",
            (claimedPid == playerid) ? "true" : "false");
        if (strlen(ordJson) + strlen(row) + 6 >= sizeof(ordJson)) break;
        strcat(ordJson, row, sizeof(ordJson));
        first = false;
    }
    strcat(ordJson, "]", sizeof(ordJson));

    static payload[1800];
    format(payload, sizeof(payload),
        "{\"gopay\":%d,\"cash\":%d,\"isDriver\":%s,\"driverRole\":\"%s\",\"gojekOnline\":%d,\"transOnline\":%d,\"orders\":%s}",
        gPlayer[playerid][pGopayBalance], gPlayer[playerid][pCash],
        isDriver ? "true" : "false", isTrans ? "taksi" : "gojek",
        Faction_CountOnline(FACTION_GOJEK, true), Faction_CountOnline(FACTION_TRANS, true), ordJson);
    CEF_EmitEvent(playerid, BROWSER_ID_PHONE, "phone:ride_state", CEF_STR(payload));
    return 1;
}

public OnCefPhoneRideOrder(playerid, browserid, const svcType[], const payMethod[], fareEst, const note[])
{
    if (browserid != BROWSER_ID_PHONE || !gPlayer[playerid][pLoggedIn]) return 1;
    new bool:isTrans = (!strcmp(svcType, "taksi", true) || !strcmp(svcType, "trans", true));
    new bool:useGopay = (!strcmp(payMethod, "gopay", true));
    new fare = (fareEst < 50) ? (isTrans ? 150 : 100) : ((fareEst > 50000) ? 50000 : fareEst);
    if (useGopay && gPlayer[playerid][pGopayBalance] < fare)
    {
        Phone_SendFeedback(playerid, false, "Saldo GoPay tidak mencukupi untuk tarif order. Silakan Top-Up dulu.");
        return 1;
    }

    new cleanNote[96], fullNote[96], pName[MAX_PLAYER_NAME + 1], alert[192];
    Econ_SanitizeText(note, cleanNote, sizeof(cleanNote));
    if (cleanNote[0] == '\0') format(cleanNote, sizeof(cleanNote), "Jemput di lokasi saya");
    format(fullNote, sizeof(fullNote), "[%s $%d] %s", useGopay ? "GoPay" : "Tunai", fare, cleanNote);
    Player_GetRpName(playerid, pName, sizeof(pName));

    new oid = isTrans ? FactionCore_AddTransOrder(playerid, fullNote) : FactionCore_AddGojekOrder(playerid, fullNote);
    Phone_SaveOrderMeta(oid, isTrans, useGopay, fare);
    format(alert, sizeof(alert), "[ORDER %s #%d · %s]: %s", isTrans ? "TAKSI" : "GOJEK", oid, pName, fullNote);
    Faction_Broadcast(isTrans ? FACTION_TRANS : FACTION_GOJEK, isTrans ? "info" : "success", "Order Baru Smartphone", alert, true, true);
    Phone_SendFeedback(playerid, true, isTrans ? "Pesanan Taksi dikirim ke armada ON DUTY!" : "Pesanan Gojek dikirim ke driver ON DUTY!");
    OnCefPhoneRideReq(playerid, BROWSER_ID_PHONE);
    return 1;
}

public OnCefPhoneRideDriverAct(playerid, browserid, const act[], orderId)
{
    if (browserid != BROWSER_ID_PHONE || !gPlayer[playerid][pLoggedIn]) return 1;
    new fid = gPlayer[playerid][pFactionId];
    if ((fid != FACTION_GOJEK && fid != FACTION_TRANS) || !gFactionPlayer[playerid][fpDuty])
    {
        Phone_SendFeedback(playerid, false, "Kelola order khusus Driver Gojek/Taksi yang sedang ON DUTY.");
        return 1;
    }
    new bool:isTrans = (fid == FACTION_TRANS);
    for (new i = 0; i < FACTION_ORDER_MAX; i++)
    {
        new bool:actFlag = isTrans ? gTransOrders[i][fcActive] : gGojekOrders[i][fcActive];
        new oid = isTrans ? gTransOrders[i][fcId] : gGojekOrders[i][fcId];
        if (!actFlag || oid != orderId) continue;

        new callerPid = isTrans ? gTransOrders[i][fcCallerPid] : gGojekOrders[i][fcCallerPid];
        if (!strcmp(act, "accept", true))
        {
            new Float:ox = isTrans ? gTransOrders[i][fcPosX] : gGojekOrders[i][fcPosX];
            new Float:oy = isTrans ? gTransOrders[i][fcPosY] : gGojekOrders[i][fcPosY];
            new Float:oz = isTrans ? gTransOrders[i][fcPosZ] : gGojekOrders[i][fcPosZ];
            if (isTrans) gTransOrders[i][fcClaimedByPid] = playerid;
            else gGojekOrders[i][fcClaimedByPid] = playerid;
            Minimap_SetJobCheckpoint(playerid, ox, oy, oz, 5.0);
            if (callerPid >= 0 && callerPid < MAX_PLAYERS && IsPlayerConnected(callerPid))
            {
                new dName[MAX_PLAYER_NAME + 1], msg[128];
                Player_GetRpName(playerid, dName, sizeof(dName));
                format(msg, sizeof(msg), "Driver %s (%s) menerima order Anda dan sedang meluncur!", gFactions[fid][fdTag], dName);
                Hud_Notify(callerPid, "success", "Order Diterima", msg, 5000);
            }
            Phone_SendFeedback(playerid, true, "Order diambil! GPS kuning diarahkan ke titik penjemputan.");
            OnCefPhoneRideReq(playerid, BROWSER_ID_PHONE);
            return 1;
        }
        if (!strcmp(act, "complete", true))
        {
            if (isTrans) gTransOrders[i][fcActive] = false;
            else gGojekOrders[i][fcActive] = false;
            new bool:useGp = false, fare = 0;
            Phone_FindOrderMeta(oid, isTrans, useGp, fare);
            if (useGp && fare > 0 && callerPid >= 0 && callerPid < MAX_PLAYERS && IsPlayerConnected(callerPid) && gPlayer[callerPid][pLoggedIn])
            {
                new dName[MAX_PLAYER_NAME + 1];
                Player_GetRpName(playerid, dName, sizeof(dName));
                Econ_GopayPay(callerPid, gPlayer[playerid][pCharId], gPlayer[playerid][pUserId], dName, fare, "Tarif Order GoPay", "OnPhoneRideGopayDone", playerid);
            }
            else
            {
                Phone_SendFeedback(playerid, true, "Order selesai! Silakan terima pembayaran tunai dari penumpang.");
            }
            OnCefPhoneRideReq(playerid, BROWSER_ID_PHONE);
            return 1;
        }
    }
    Phone_SendFeedback(playerid, false, "Order sudah selesai atau tidak ditemukan.");
    OnCefPhoneRideReq(playerid, BROWSER_ID_PHONE);
    return 1;
}

public OnPhoneRideGopayDone(charId, passengerPid, ok, driverPid)
{
    #pragma unused charId
    if (ok == 1)
    {
        if (passengerPid != INVALID_PLAYER_ID && IsPlayerConnected(passengerPid))
        {
            Hud_SendToast(passengerPid, "success", "GoPay", "Pembayaran tarif perjalanan via GoPay berhasil dipotong.", 4200);
            if (gPlayer[passengerPid][pPhoneOpen]) Phone_SendState(passengerPid);
        }
        if (driverPid >= 0 && driverPid < MAX_PLAYERS && IsPlayerConnected(driverPid))
        {
            Phone_SendFeedback(driverPid, true, "Order selesai! Tarif GoPay masuk ke rekening bank Anda.");
        }
    }
    else if (driverPid >= 0 && driverPid < MAX_PLAYERS && IsPlayerConnected(driverPid))
    {
        Phone_SendFeedback(driverPid, false, "Saldo GoPay penumpang tidak cukup — tagih pembayaran tunai.");
    }
    return 1;
}

public OnCefPhoneContactBlock(playerid, browserid, const contactNum[], blockFlag)
{
    if (browserid != BROWSER_ID_PHONE || !gPlayer[playerid][pLoggedIn] || !Db_IsConnected()) return 1;
    new cleanNum[16];
    Econ_SanitizeText(contactNum, cleanNum, sizeof(cleanNum));
    if (strlen(cleanNum) < 4) return 1;
    new blk = (blockFlag != 0) ? 1 : 0;
    new q[384];
    mysql_format(gDbHandle, q, sizeof(q),
        "INSERT INTO phone_contacts (owner_char_id, contact_name, contact_number, is_blocked) VALUES (%d, '%e', '%e', %d) " \
        "ON DUPLICATE KEY UPDATE is_blocked = %d",
        gPlayer[playerid][pCharId], cleanNum, cleanNum, blk, blk);
    mysql_tquery(gDbHandle, q);
    Phone_SendFeedback(playerid, true, blk ? "Kontak berhasil diblokir (SMS & telepon ditolak)." : "Blokir kontak dibuka kembali.");
    Phone_SendState(playerid);
    return 1;
}

static stock Phone_EmitPendingAirdrop(playerid)
{
    if (!gPlayer[playerid][pPhoneOpen] || !gPhoneAirdrop[playerid][adPending]) return;
    new escN[48], escP[24], json[256];
    Lifestyle_EscapeJson(gPhoneAirdrop[playerid][adSenderName], escN, sizeof(escN));
    Lifestyle_EscapeJson(gPhoneAirdrop[playerid][adSenderPhone], escP, sizeof(escP));
    format(json, sizeof(json), "{\"sender\":\"%s\",\"phone\":\"%s\",\"kind\":\"%s\"}",
        escN, escP, gPhoneAirdrop[playerid][adKind]);
    CEF_EmitEvent(playerid, BROWSER_ID_PHONE, "phone:airdrop_incoming", CEF_STR(json));
}

public OnCefPhoneAirdropToggle(playerid, browserid, enabled)
{
    if (browserid != BROWSER_ID_PHONE || !gPlayer[playerid][pLoggedIn]) return 1;
    gPlayer[playerid][pAirdropEnabled] = (enabled != 0);
    Phone_SendFeedback(playerid, true, gPlayer[playerid][pAirdropEnabled] ? "Airdrop Diaktifkan (warga <=5m dapat mengirim)." : "Airdrop Dinonaktifkan.");
    Phone_SendState(playerid);
    return 1;
}

public OnCefPhoneAirdropSend(playerid, browserid, const kind[])
{
    if (browserid != BROWSER_ID_PHONE || !gPlayer[playerid][pLoggedIn]) return 1;
    new Float:px, Float:py, Float:pz;
    GetPlayerPos(playerid, px, py, pz);
    new pInt = GetPlayerInterior(playerid), pVw = GetPlayerVirtualWorld(playerid);

    new bestTarget = INVALID_PLAYER_ID, Float:bestDist = 5.01;
    for (new idx = 0; idx < gConnectedCount; idx++)
    {
        new p = gConnectedPlayers[idx];
        if (p == playerid || !IsPlayerConnected(p) || !gPlayer[p][pLoggedIn] || !gPlayer[p][pAirdropEnabled]) continue;
        if (GetPlayerInterior(p) != pInt || GetPlayerVirtualWorld(p) != pVw) continue;
        new Float:d = GetPlayerDistanceFromPoint(p, px, py, pz);
        if (d < bestDist) { bestDist = d; bestTarget = p; }
    }
    if (bestTarget == INVALID_PLAYER_ID)
    {
        Phone_SendFeedback(playerid, false, "Tidak ada warga dalam jarak 5 meter dengan Airdrop aktif.");
        return 1;
    }

    new myName[MAX_PLAYER_NAME + 1], tName[MAX_PLAYER_NAME + 1];
    Player_GetRpName(playerid, myName, sizeof(myName));
    Player_GetRpName(bestTarget, tName, sizeof(tName));
    gPhoneAirdrop[bestTarget][adPending] = true;
    gPhoneAirdrop[bestTarget][adSenderPid] = playerid;
    format(gPhoneAirdrop[bestTarget][adSenderName], MAX_PLAYER_NAME + 1, "%s", myName);
    format(gPhoneAirdrop[bestTarget][adSenderPhone], 16, "%s", gPlayer[playerid][pPhoneNumber]);
    format(gPhoneAirdrop[bestTarget][adKind], 16, "%s", (!strcmp(kind, "gps", true)) ? "gps" : "contact");
    gPhoneAirdrop[bestTarget][adX] = px;
    gPhoneAirdrop[bestTarget][adY] = py;
    gPhoneAirdrop[bestTarget][adZ] = pz;

    new msg[160];
    format(msg, sizeof(msg), "Airdrop (%s) dikirim ke %s. Menunggu konfirmasi penerima...",
        (!strcmp(kind, "gps", true)) ? "Lokasi GPS" : "Kartu Kontak", tName);
    Phone_SendFeedback(playerid, true, msg);

    format(msg, sizeof(msg), "%s mengirim Airdrop (%s)! Buka /hp untuk Terima/Tolak atau ketik /terimaairdrop.",
        myName, (!strcmp(kind, "gps", true)) ? "Lokasi GPS" : "Kartu Kontak");
    Hud_Notify(bestTarget, "info", "Airdrop Masuk", msg, 6000);
    if (gPlayer[bestTarget][pPhoneOpen]) Phone_EmitPendingAirdrop(bestTarget);
    return 1;
}

static stock Phone_HandleAirdropDecision(playerid, bool:accept)
{
    if (!gPhoneAirdrop[playerid][adPending])
    {
        Phone_SendFeedback(playerid, false, "Tidak ada permintaan Airdrop yang menunggu.");
        return;
    }
    new senderPid = gPhoneAirdrop[playerid][adSenderPid];
    new sName[MAX_PLAYER_NAME + 1], sPhone[16], kind[16];
    format(sName, sizeof(sName), "%s", gPhoneAirdrop[playerid][adSenderName]);
    format(sPhone, sizeof(sPhone), "%s", gPhoneAirdrop[playerid][adSenderPhone]);
    format(kind, sizeof(kind), "%s", gPhoneAirdrop[playerid][adKind]);
    new Float:ax = gPhoneAirdrop[playerid][adX], Float:ay = gPhoneAirdrop[playerid][adY], Float:az = gPhoneAirdrop[playerid][adZ];
    gPhoneAirdrop[playerid][adPending] = false;

    if (!accept)
    {
        Phone_SendFeedback(playerid, true, "Permintaan Airdrop ditolak.");
        if (senderPid >= 0 && senderPid < MAX_PLAYERS && IsPlayerConnected(senderPid))
            Hud_SendToast(senderPid, "warning", "Airdrop", "Permintaan Airdrop Anda ditolak penerima.", 3600);
        return;
    }

    if (!strcmp(kind, "gps", true))
    {
        Minimap_SetManualWaypoint(playerid, ax, ay, az, 5.0);
        Phone_SendFeedback(playerid, true, "Airdrop Lokasi GPS diterima! Waypoint ungu aktif di peta Anda.");
    }
    else
    {
        if (Db_IsConnected() && gPlayer[playerid][pCharId] > 0)
        {
            new q[384];
            mysql_format(gDbHandle, q, sizeof(q),
                "INSERT INTO phone_contacts (owner_char_id, contact_name, contact_number) VALUES (%d, '%e', '%e') " \
                "ON DUPLICATE KEY UPDATE contact_name = VALUES(contact_name)",
                gPlayer[playerid][pCharId], sName, sPhone);
            mysql_tquery(gDbHandle, q);
        }
        new msg[128];
        format(msg, sizeof(msg), "Kontak %s (%s) berhasil disimpan via Airdrop!", sName, sPhone);
        Phone_SendFeedback(playerid, true, msg);
        if (gPlayer[playerid][pPhoneOpen]) Phone_SendState(playerid);
    }

    if (senderPid >= 0 && senderPid < MAX_PLAYERS && IsPlayerConnected(senderPid))
    {
        Hud_SendToast(senderPid, "success", "Airdrop Diterima", "Penerima telah menerima kiriman Airdrop Anda!", 3800);
    }
}

public OnCefPhoneAirdropResp(playerid, browserid, accept)
{
    if (browserid != BROWSER_ID_PHONE || !gPlayer[playerid][pLoggedIn]) return 1;
    Phone_HandleAirdropDecision(playerid, (accept != 0));
    return 1;
}

CMD:terimaairdrop(playerid, const params[])
{
    #pragma unused params
    if (!gPlayer[playerid][pLoggedIn]) return 1;
    Phone_HandleAirdropDecision(playerid, true);
    return 1;
}
