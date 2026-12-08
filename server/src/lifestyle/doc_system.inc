#if defined _SRC_LIFESTYLE_DOC_SYSTEM_INC
    #endinput
#endif
#define _SRC_LIFESTYLE_DOC_SYSTEM_INC

// Sistem Dokumen Warga & Salinan (BROWSER_ID_DOCS = 1018)
// Invarian: 0 %s SQL (wajib %e), 0 mysql_query sinkron, 0 DELETE FROM (soft-delete is_deleted = 1), 0 SendClientMessage.

forward OnCefDocsUiReady(playerid, browserid);
forward OnCefDocsClose(playerid, browserid);
forward OnCefDocsIssue(playerid, browserid, const title[], const body[], const fieldsJson[], const signature[]);
forward OnCefDocsDelete(playerid, browserid, docId);
forward OnCefDocsGiveCopy(playerid, browserid, docId);
forward OnCefDocsDeleteCopy(playerid, browserid, copyId);
forward OnDocsLoadedOwn(playerid, charId);
forward OnDocsLoadedCopies(playerid, charId);
forward OnDocsIssued(playerid, charId);
forward OnDocsCopyFound(playerid, targetid, targetCharId);

static stock Docs_GetPlayerJobLabel(playerid, dest[], maxLen)
{
    new fid = gPlayer[playerid][pFactionId];
    if (fid >= 1 && fid <= FACTION_MAX_ID && gFactions[fid][fdActive])
    {
        format(dest, maxLen, "%s", gFactions[fid][fdTag]);
        return;
    }
    format(dest, maxLen, "CIVILIAN");
}

static stock Docs_SplitName(playerid, first[], firstLen, last[], lastLen)
{
    new charName[MAX_PLAYER_NAME + 1];
    Player_GetRpName(playerid, charName, sizeof(charName));
    new spaceIdx = strfind(charName, " ", true);
    if (spaceIdx == -1) spaceIdx = strfind(charName, "_", true);
    if (spaceIdx > 0)
    {
        strmid(first, charName, 0, spaceIdx, firstLen);
        strmid(last, charName, spaceIdx + 1, strlen(charName), lastLen);
    }
    else
    {
        format(first, firstLen, "%s", charName);
        format(last, lastLen, "-");
    }
}

public Docs_OpenUi(playerid)
{
    if (!gPlayer[playerid][pLoggedIn] || !gPlayer[playerid][pCefReady] || gPlayer[playerid][pKnockedDown]) return 0;
    Lifestyle_CloseCompetingModals(playerid, BROWSER_ID_DOCS);
    if (gPlayer[playerid][pDocsOpen])
    {
        Docs_FetchAll(playerid);
        return 1;
    }
    return CefBridge_OpenDocs(playerid);
}

stock Docs_FetchAll(playerid)
{
    if (!IsPlayerConnected(playerid) || !gPlayer[playerid][pDocsOpen] || gPlayer[playerid][pCharId] <= 0) return;

    new fn[32], ln[32], jobTag[32], escFn[48], escLn[48], escDob[32], escJob[48];
    Docs_SplitName(playerid, fn, sizeof(fn), ln, sizeof(ln));
    Docs_GetPlayerJobLabel(playerid, jobTag, sizeof(jobTag));
    Lifestyle_EscapeJson(fn, escFn, sizeof(escFn));
    Lifestyle_EscapeJson(ln, escLn, sizeof(escLn));
    Lifestyle_EscapeJson(gPlayer[playerid][pBirthdate], escDob, sizeof(escDob));
    Lifestyle_EscapeJson(jobTag, escJob, sizeof(escJob));

    new profileJson[320];
    format(profileJson, sizeof(profileJson),
        "{\"firstname\":\"%s\",\"lastname\":\"%s\",\"dob\":\"%s\",\"job\":\"%s\"}",
        escFn, escLn, escDob[0] ? escDob : "-", escJob);
    CEF_EmitEvent(playerid, BROWSER_ID_DOCS, "docs:profile", CEF_STR(profileJson));

    if (gDbHandle == MYSQL_INVALID_HANDLE) return;

    new q1[512], q2[512];
    mysql_format(gDbHandle, q1, sizeof(q1),
        "SELECT id, title, issuer_name, issuer_job, body, IFNULL(fields_json, '[]') AS fjson, signature, " \
        "IFNULL(doc_type, 'custom') AS doc_type, IFNULL(status, 'active') AS doc_status, " \
        "IF(expires_at IS NULL, '', DATE_FORMAT(expires_at, '%%d %%b %%Y')) AS exp_dt, " \
        "DATE_FORMAT(created_at, '%%d %%b %%Y, %%H:%%i') AS dt " \
        "FROM player_documents WHERE owner_char_id = %d AND is_deleted = 0 ORDER BY id DESC LIMIT 25",
        gPlayer[playerid][pCharId]);
    mysql_tquery(gDbHandle, q1, "OnDocsLoadedOwn", "ii", playerid, gPlayer[playerid][pCharId]);

    mysql_format(gDbHandle, q2, sizeof(q2),
        "SELECT id, title, issuer_name, issuer_job, body, IFNULL(fields_json, '[]') AS fjson, signature, " \
        "'copy' AS doc_type, 'active' AS doc_status, '' AS exp_dt, " \
        "DATE_FORMAT(received_at, '%%d %%b %%Y, %%H:%%i') AS dt " \
        "FROM player_document_copies WHERE recipient_char_id = %d AND is_deleted = 0 ORDER BY id DESC LIMIT 25",
        gPlayer[playerid][pCharId]);
    mysql_tquery(gDbHandle, q2, "OnDocsLoadedCopies", "ii", playerid, gPlayer[playerid][pCharId]);
}

static stock Docs_EmitRows(playerid, const eventName[])
{
    new rows = cache_num_rows();
    new json[4096];
    format(json, sizeof(json), "[");
    for (new r = 0; r < rows; r++)
    {
        new id, title[121], issuer[65], job[49], body[256], fjson[384], sig[65], dt[32], docType[24], docStatus[20], expDt[32];
        cache_get_value_name_int(r, "id", id);
        cache_get_value_name(r, "title", title, sizeof(title));
        cache_get_value_name(r, "issuer_name", issuer, sizeof(issuer));
        cache_get_value_name(r, "issuer_job", job, sizeof(job));
        cache_get_value_name(r, "body", body, sizeof(body));
        cache_get_value_name(r, "fjson", fjson, sizeof(fjson));
        cache_get_value_name(r, "signature", sig, sizeof(sig));
        cache_get_value_name(r, "doc_type", docType, sizeof(docType));
        cache_get_value_name(r, "doc_status", docStatus, sizeof(docStatus));
        cache_get_value_name(r, "exp_dt", expDt, sizeof(expDt));
        cache_get_value_name(r, "dt", dt, sizeof(dt));

        new escTitle[160], escIssuer[96], escJob[64], escBody[320], escSig[96], escDt[48], escType[32], escStatus[32], escExp[48];
        Lifestyle_EscapeJson(title, escTitle, sizeof(escTitle));
        Lifestyle_EscapeJson(issuer, escIssuer, sizeof(escIssuer));
        Lifestyle_EscapeJson(job, escJob, sizeof(escJob));
        Lifestyle_EscapeJson(body, escBody, sizeof(escBody));
        Lifestyle_EscapeJson(sig, escSig, sizeof(escSig));
        Lifestyle_EscapeJson(dt, escDt, sizeof(escDt));
        Lifestyle_EscapeJson(docType, escType, sizeof(escType));
        Lifestyle_EscapeJson(docStatus, escStatus, sizeof(escStatus));
        Lifestyle_EscapeJson(expDt, escExp, sizeof(escExp));
        if (fjson[0] != '[') format(fjson, sizeof(fjson), "[]");

        new entry[1152];
        format(entry, sizeof(entry),
            "%s{\"id\":%d,\"title\":\"%s\",\"issuer\":\"%s\",\"job\":\"%s\",\"body\":\"%s\",\"fields\":%s,\"signature\":\"%s\",\"date\":\"%s\",\"docType\":\"%s\",\"status\":\"%s\",\"expiresAt\":\"%s\"}",
            (r > 0) ? "," : "", id, escTitle, escIssuer, escJob, escBody, fjson, escSig, escDt, escType, escStatus, escExp);
        if (strlen(json) + strlen(entry) + 4 >= sizeof(json)) break;
        strcat(json, entry, sizeof(json));
    }
    strcat(json, "]", sizeof(json));
    CEF_EmitEvent(playerid, BROWSER_ID_DOCS, eventName, CEF_STR(json));
}

public OnDocsLoadedOwn(playerid, charId)
{
    if (!IsPlayerConnected(playerid) || !gPlayer[playerid][pDocsOpen] || gPlayer[playerid][pCharId] != charId) return 1;
    Docs_EmitRows(playerid, "docs:own");
    return 1;
}

public OnDocsLoadedCopies(playerid, charId)
{
    if (!IsPlayerConnected(playerid) || !gPlayer[playerid][pDocsOpen] || gPlayer[playerid][pCharId] != charId) return 1;
    Docs_EmitRows(playerid, "docs:copies");
    return 1;
}

public OnCefDocsUiReady(playerid, browserid)
{
    if (browserid != BROWSER_ID_DOCS || !gPlayer[playerid][pLoggedIn] || !gPlayer[playerid][pDocsOpen]) return 1;
    Docs_FetchAll(playerid);
    return 1;
}

public OnCefDocsClose(playerid, browserid)
{
    if (browserid != BROWSER_ID_DOCS) return 1;
    CefBridge_CloseDocs(playerid);
    return 1;
}

public OnCefDocsIssue(playerid, browserid, const title[], const body[], const fieldsJson[], const signature[])
{
    if (browserid != BROWSER_ID_DOCS || !gPlayer[playerid][pLoggedIn] || !gPlayer[playerid][pDocsOpen]) return 1;
    if (title[0] == '\0' || gDbHandle == MYSQL_INVALID_HANDLE) return 1;

    new charName[MAX_PLAYER_NAME + 1], jobTag[32];
    Player_GetRpName(playerid, charName, sizeof(charName));
    Docs_GetPlayerJobLabel(playerid, jobTag, sizeof(jobTag));

    new q[1536];
    mysql_format(gDbHandle, q, sizeof(q),
        "INSERT INTO player_documents (owner_char_id, title, issuer_name, issuer_job, body, fields_json, signature) " \
        "VALUES (%d, '%e', '%e', '%e', '%e', '%e', '%e')",
        gPlayer[playerid][pCharId], title, charName, jobTag, body,
        (fieldsJson[0] == '[') ? fieldsJson : "[]", signature);
    mysql_tquery(gDbHandle, q, "OnDocsIssued", "ii", playerid, gPlayer[playerid][pCharId]);
    return 1;
}

public OnDocsIssued(playerid, charId)
{
    if (!IsPlayerConnected(playerid) || gPlayer[playerid][pCharId] != charId) return 1;
    Hud_SendToast(playerid, "success", "Dokumen", "Dokumen warga berhasil diterbitkan dan disimpan.", 3200);
    if (gPlayer[playerid][pDocsOpen]) Docs_FetchAll(playerid);
    return 1;
}

public OnCefDocsDelete(playerid, browserid, docId)
{
    if (browserid != BROWSER_ID_DOCS || !gPlayer[playerid][pLoggedIn] || docId <= 0 || gDbHandle == MYSQL_INVALID_HANDLE) return 1;
    new q[192];
    mysql_format(gDbHandle, q, sizeof(q),
        "UPDATE player_documents SET is_deleted = 1 WHERE id = %d AND owner_char_id = %d",
        docId, gPlayer[playerid][pCharId]);
    mysql_tquery(gDbHandle, q);
    Hud_SendToast(playerid, "info", "Dokumen", "Dokumen telah dihapus dari arsip Anda.", 2800);
    return 1;
}

public OnCefDocsDeleteCopy(playerid, browserid, copyId)
{
    if (browserid != BROWSER_ID_DOCS || !gPlayer[playerid][pLoggedIn] || copyId <= 0 || gDbHandle == MYSQL_INVALID_HANDLE) return 1;
    new q[192];
    mysql_format(gDbHandle, q, sizeof(q),
        "UPDATE player_document_copies SET is_deleted = 1 WHERE id = %d AND recipient_char_id = %d",
        copyId, gPlayer[playerid][pCharId]);
    mysql_tquery(gDbHandle, q);
    Hud_SendToast(playerid, "info", "Dokumen", "Salinan dokumen telah dihapus.", 2800);
    return 1;
}

public OnCefDocsGiveCopy(playerid, browserid, docId)
{
    if (browserid != BROWSER_ID_DOCS || !gPlayer[playerid][pLoggedIn] || docId <= 0 || gDbHandle == MYSQL_INVALID_HANDLE) return 1;

    new Float:px, Float:py, Float:pz;
    GetPlayerPos(playerid, px, py, pz);
    new pInt = GetPlayerInterior(playerid), pVw = GetPlayerVirtualWorld(playerid);
    new target = INVALID_PLAYER_ID;
    new Float:bestDist = 4.5;

    for (new idx = 0; idx < gConnectedCount; idx++)
    {
        new p = gConnectedPlayers[idx];
        if (p == playerid || !IsPlayerConnected(p) || !gPlayer[p][pLoggedIn] || gPlayer[p][pCharId] <= 0) continue;
        if (GetPlayerInterior(p) != pInt || GetPlayerVirtualWorld(p) != pVw) continue;
        new Float:d = GetPlayerDistanceFromPoint(p, px, py, pz);
        if (d < bestDist)
        {
            bestDist = d;
            target = p;
        }
    }

    if (target == INVALID_PLAYER_ID)
    {
        Hud_Notify(playerid, "warning", "Dokumen", "Tidak ada warga lain di dekat Anda (maks. 4.5 meter).", 3500);
        return 1;
    }

    new q[256];
    mysql_format(gDbHandle, q, sizeof(q),
        "SELECT id, title, issuer_name, issuer_job, body, IFNULL(fields_json, '[]') AS fjson, signature " \
        "FROM player_documents WHERE id = %d AND owner_char_id = %d AND is_deleted = 0 LIMIT 1",
        docId, gPlayer[playerid][pCharId]);
    mysql_tquery(gDbHandle, q, "OnDocsCopyFound", "iii", playerid, target, gPlayer[target][pCharId]);
    return 1;
}

public OnDocsCopyFound(playerid, targetid, targetCharId)
{
    if (cache_num_rows() <= 0 || !IsPlayerConnected(playerid) || !IsPlayerConnected(targetid) || gPlayer[targetid][pCharId] != targetCharId) return 1;

    new srcId, title[121], issuer[65], job[49], body[256], fjson[384], sig[65];
    cache_get_value_name_int(0, "id", srcId);
    cache_get_value_name(0, "title", title, sizeof(title));
    cache_get_value_name(0, "issuer_name", issuer, sizeof(issuer));
    cache_get_value_name(0, "issuer_job", job, sizeof(job));
    cache_get_value_name(0, "body", body, sizeof(body));
    cache_get_value_name(0, "fjson", fjson, sizeof(fjson));
    cache_get_value_name(0, "signature", sig, sizeof(sig));

    new q[1536];
    mysql_format(gDbHandle, q, sizeof(q),
        "INSERT INTO player_document_copies (recipient_char_id, source_doc_id, title, issuer_name, issuer_job, body, fields_json, signature) " \
        "VALUES (%d, %d, '%e', '%e', '%e', '%e', '%e', '%e')",
        targetCharId, srcId, title, issuer, job, body, fjson, sig);
    mysql_tquery(gDbHandle, q);

    new tName[MAX_PLAYER_NAME + 1], sName[MAX_PLAYER_NAME + 1], msg[160];
    Player_GetRpName(targetid, tName, sizeof(tName));
    Player_GetRpName(playerid, sName, sizeof(sName));
    format(msg, sizeof(msg), "Salinan dokumen \"%s\" diberikan kepada %s.", title, tName);
    Hud_SendToast(playerid, "success", "Dokumen", msg, 3500);
    format(msg, sizeof(msg), "%s memberikan salinan dokumen \"%s\" (buka di F1 -> Docs).", sName, title);
    Hud_Notify(targetid, "info", "Salinan Dokumen", msg, 4500);
    if (gPlayer[targetid][pDocsOpen]) Docs_FetchAll(targetid);
    return 1;
}

// API Terpadu Penerbitan & Pencabutan Dokumen Resmi (SKCK, SKS, Lisensi Senjata, KTA, KTP)
forward Docs_IssueOfficial(targetCharId, targetid, const docType[], const title[], const issuerName[], const issuerJob[], const body[], const fieldsJson[], const signature[], validDays);
public Docs_IssueOfficial(
    targetCharId,
    targetid,
    const docType[],
    const title[],
    const issuerName[],
    const issuerJob[],
    const body[],
    const fieldsJson[],
    const signature[],
    validDays
)
{
    if (targetCharId <= 0 || gDbHandle == MYSQL_INVALID_HANDLE) return 0;

    static q[1536];
    if (validDays > 0)
    {
        mysql_format(gDbHandle, q, sizeof(q),
            "INSERT INTO player_documents (owner_char_id, doc_type, status, expires_at, title, issuer_name, issuer_job, body, fields_json, signature) " \
            "VALUES (%d, '%e', 'active', DATE_ADD(NOW(), INTERVAL %d DAY), '%e', '%e', '%e', '%e', '%e', '%e')",
            targetCharId, docType, validDays, title, issuerName, issuerJob, body,
            (fieldsJson[0] == '[') ? fieldsJson : "[]", signature);
    }
    else
    {
        mysql_format(gDbHandle, q, sizeof(q),
            "INSERT INTO player_documents (owner_char_id, doc_type, status, expires_at, title, issuer_name, issuer_job, body, fields_json, signature) " \
            "VALUES (%d, '%e', 'active', NULL, '%e', '%e', '%e', '%e', '%e', '%e')",
            targetCharId, docType, title, issuerName, issuerJob, body,
            (fieldsJson[0] == '[') ? fieldsJson : "[]", signature);
    }
    mysql_tquery(gDbHandle, q);

    if (targetid != INVALID_PLAYER_ID && IsPlayerConnected(targetid) && gPlayer[targetid][pDocsOpen])
    {
        Docs_FetchAll(targetid);
    }
    return 1;
}

forward Docs_RevokeOfficial(targetCharId, const docType[], targetid);
public Docs_RevokeOfficial(targetCharId, const docType[], targetid)
{
    if (targetCharId <= 0 || gDbHandle == MYSQL_INVALID_HANDLE) return 0;
    new q[256];
    mysql_format(gDbHandle, q, sizeof(q),
        "UPDATE player_documents SET status = 'revoked' WHERE owner_char_id = %d AND doc_type = '%e' AND status = 'active' AND is_deleted = 0",
        targetCharId, docType);
    mysql_tquery(gDbHandle, q);

    if (targetid != INVALID_PLAYER_ID && IsPlayerConnected(targetid) && gPlayer[targetid][pDocsOpen])
    {
        Docs_FetchAll(targetid);
    }
    return 1;
}

CMD:docs(playerid, const params[])
{
    #pragma unused params
    Docs_OpenUi(playerid);
    return 1;
}
alias:docs("dokumen")
