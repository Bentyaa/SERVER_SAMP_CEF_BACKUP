#if defined _SRC_JOBS_CEF_INC
    #endinput
#endif
#define _SRC_JOBS_CEF_INC

// Jembatan CEF Disnaker & Pasar Kota (BROWSER_ID_JOB = 1011)
// 1 modal 3D Glass Navy-Emas-Perak untuk 2 mode: disnaker | pasar
// Seluruh payload JSON dijaga ketat < 2500 byte (aman terhadap batas 4096 byte omp-cef v1.4.1).

forward OnCefJobUiReady(playerid, browserid);
forward OnCefJobClose(playerid, browserid);
forward OnCefJobSelect(playerid, browserid, jobId);
forward OnCefJobBuyKtp(playerid, browserid, const walletStr[]);
forward OnCefJobGps(playerid, browserid, targetCode);
forward OnCefJobPasarSell(playerid, browserid, slot, qty, const walletStr[]);

static stock JobCef_EscapeJson(const src[], dest[], maxLen)
{
    new out = 0;
    for (new i = 0; src[i] != '\0' && out < maxLen - 2; i++)
    {
        new c = src[i];
        if (c == '"' || c == '\\')
        {
            if (out >= maxLen - 3) break;
            dest[out++] = '\\';
            dest[out++] = c;
        }
        else if (c >= 32 && c != 127)
        {
            dest[out++] = c;
        }
    }
    dest[out] = '\0';
}

static stock JobCef_CloseCompetingModals(playerid)
{
    if (gPlayer[playerid][pBankOpen]) Bank_Close(playerid);
    if (gPlayer[playerid][pShopOpen]) Shop_Close(playerid);
    if (gPlayer[playerid][pInvOpen])
    {
        Storage_CloseForPlayer(playerid);
        CefBridge_CloseInventory(playerid);
    }
    if (gPlayer[playerid][pAdminPanelOpen]) CefBridge_CloseAdmin(playerid);
    if (gPlayer[playerid][pTicketOpen]) CefBridge_CloseTicket(playerid);
    if (gPlayer[playerid][pVehicleUiOpen]) CefBridge_CloseVehicle(playerid);
    if (gPlayer[playerid][pFactionUiOpen]) CefBridge_CloseFaction(playerid);
    if (gPlayer[playerid][pCreditsOpen]) CefBridge_CloseCredits(playerid);
}

stock bool:JobCef_OpenMode(playerid, E_JOB_UI_MODE:mode, pasarIdx = -1)
{
    if (!gPlayer[playerid][pLoggedIn] || !gPlayer[playerid][pCefReady])
    {
        Hud_Notify(playerid, "error", "Pekerjaan & Pasar", "Anda harus masuk kota dan CEF harus siap.", 3600);
        return false;
    }
    if (gPlayer[playerid][pKnockedDown])
    {
        Hud_Notify(playerid, "error", "Pekerjaan & Pasar", "Tidak dapat membuka menu saat sedang pingsan.", 3600);
        return false;
    }

    JobCef_CloseCompetingModals(playerid);
    gJobPlayer[playerid][jpUiMode] = mode;
    gJobPlayer[playerid][jpOpenPasarIdx] = (mode == JOB_UI_PASAR) ? pasarIdx : -1;

    if (gPlayer[playerid][pJobUiOpen])
    {
        Job_SendUiState(playerid);
        return true;
    }
    return (CefBridge_OpenJob(playerid) != 0);
}

public Job_SendUiFeedback(playerid, bool:ok, const message[])
{
    if (playerid < 0 || playerid >= MAX_PLAYERS || !IsPlayerConnected(playerid)) return 0;
    if (gPlayer[playerid][pJobUiOpen])
    {
        CEF_EmitEvent(playerid, BROWSER_ID_JOB, "job:feedback", CEF_BOOL(ok), CEF_STR(message));
    }
    else
    {
        Hud_Notify(playerid, ok ? "success" : "error", "Pekerjaan & Pasar", message, 4200);
    }
    return 1;
}

public Job_SendUiState(playerid)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS || !IsPlayerConnected(playerid) || !gPlayer[playerid][pJobUiOpen])
    {
        return 0;
    }

    new E_JOB_UI_MODE:mode = gJobPlayer[playerid][jpUiMode];
    new modeStr[16], title[64], subtitle[96], jName[32];
    new escTitle[96], escSub[144], escJobName[48], escPasarName[64];
    Job_GetName(gPlayer[playerid][pJobId], jName, sizeof(jName));
    JobCef_EscapeJson(jName, escJobName, sizeof(escJobName));

    new pasarId = 0, pasarType = 0;
    escPasarName[0] = '\0';

    if (mode == JOB_UI_PASAR)
    {
        format(modeStr, sizeof(modeStr), "pasar");
        new pIdx = gJobPlayer[playerid][jpOpenPasarIdx];
        if (pIdx >= 0 && pIdx < gPasarPointCount && gPasarPoints[pIdx][ppActive])
        {
            pasarId = gPasarPoints[pIdx][ppId];
            pasarType = gPasarPoints[pIdx][ppType];
            JobCef_EscapeJson(gPasarPoints[pIdx][ppName], escPasarName, sizeof(escPasarName));
            format(title, sizeof(title), "PASAR KOTA · %s", gPasarPoints[pIdx][ppName]);
            format(subtitle, sizeof(subtitle), "Kios #%d · Jual hasil kerja langsung masuk Tunai atau Bank", pasarId);
        }
        else
        {
            format(title, sizeof(title), "PASAR KOTA IMPIAN");
            format(subtitle, sizeof(subtitle), "Penjualan komoditas hasil pekerjaan warga");
        }
    }
    else
    {
        format(modeStr, sizeof(modeStr), "disnaker");
        format(title, sizeof(title), "DISNAKER KOTA IMPIAN");
        format(subtitle, sizeof(subtitle), "Pendaftaran Pekerjaan Resmi, GPS Lokasi & Pembuatan KTP");
    }

    JobCef_EscapeJson(title, escTitle, sizeof(escTitle));
    JobCef_EscapeJson(subtitle, escSub, sizeof(escSub));

    // Daftar harga diterima oleh kios Pasar ini
    static pricesJson[1024];
    pricesJson[0] = '\0';
    strcat(pricesJson, "[", sizeof(pricesJson));
    if (mode == JOB_UI_PASAR && pasarType > 0)
    {
        new bool:firstP = true;
        new pItem[144], escItemName[64];
        for (new i = 0; i < gPasarPriceCount; i++)
        {
            if (!gPasarPrices[i][prActive] || gPasarPrices[i][prPasarType] != pasarType) continue;
            new iid = gPasarPrices[i][prItemId];
            if (iid <= 0 || iid >= INV_MAX_CATALOG || !gItemCatalog[iid][eItemExists]) continue;
            JobCef_EscapeJson(gItemCatalog[iid][eItemName], escItemName, sizeof(escItemName));
            format(pItem, sizeof(pItem), "%s{\"itemId\":%d,\"name\":\"%s\",\"price\":%d}",
                firstP ? "" : ",", iid, escItemName, gPasarPrices[i][prSellPrice]);
            if (strlen(pricesJson) + strlen(pItem) + 4 >= sizeof(pricesJson)) break;
            strcat(pricesJson, pItem, sizeof(pricesJson));
            firstP = false;
        }
    }
    strcat(pricesJson, "]", sizeof(pricesJson));

    // Daftar slot tas yang bisa dijual di kios Pasar ini
    static bagJson[1536];
    bagJson[0] = '\0';
    strcat(bagJson, "[", sizeof(bagJson));
    if (mode == JOB_UI_PASAR && pasarType > 0)
    {
        new bool:firstB = true;
        new bItem[160], escItemName[64];
        for (new s = 0; s < INV_MAX_SLOTS; s++)
        {
            new iid = gPlayerInv[playerid][s][invItemId];
            new qty = gPlayerInv[playerid][s][invQty];
            if (iid <= 0 || iid >= INV_MAX_CATALOG || !gItemCatalog[iid][eItemExists] || qty <= 0) continue;
            new price = JobWorld_GetSellPrice(pasarType, iid);
            if (price <= 0) continue;
            JobCef_EscapeJson(gItemCatalog[iid][eItemName], escItemName, sizeof(escItemName));
            format(bItem, sizeof(bItem), "%s{\"slot\":%d,\"itemId\":%d,\"name\":\"%s\",\"qty\":%d,\"price\":%d}",
                firstB ? "" : ",", s, iid, escItemName, qty, price);
            if (strlen(bagJson) + strlen(bItem) + 4 >= sizeof(bagJson)) break;
            strcat(bagJson, bItem, sizeof(bagJson));
            firstB = false;
        }
    }
    strcat(bagJson, "]", sizeof(bagJson));

    static payload[4096];
    format(payload, sizeof(payload),
        "{\"mode\":\"%s\",\"title\":\"%s\",\"subtitle\":\"%s\",\"cash\":%d,\"bank\":%d," \
        "\"jobId\":%d,\"jobName\":\"%s\",\"jobExp\":%d,\"hasKtp\":%s,\"ktpPrice\":%d," \
        "\"online\":{\"miner\":%d,\"lumber\":%d,\"bus\":%d,\"butcher\":%d,\"sawit\":%d," \
        "\"oilman\":%d,\"hauling\":%d,\"tailor\":%d,\"milker\":%d,\"farmer\":%d," \
        "\"fisher\":%d,\"recycler\":%d,\"mixer\":%d,\"electric\":%d,\"delivery\":%d," \
        "\"forklift\":%d,\"mowing\":%d,\"sweeper\":%d,\"trashmaster\":%d}," \
        "\"pasar\":{\"id\":%d,\"type\":%d,\"name\":\"%s\"},\"prices\":%s,\"bag\":%s}",
        modeStr, escTitle, escSub,
        gPlayer[playerid][pCash], gPlayer[playerid][pBank],
        gPlayer[playerid][pJobId], escJobName, gPlayer[playerid][pJobExp],
        gPlayer[playerid][pHasKtp] ? "true" : "false", JOB_KTP_PRICE,
        Job_CountOnlineByJob(JOB_MINER),
        Job_CountOnlineByJob(JOB_LUMBERJACK),
        Job_CountOnlineByJob(JOB_BUS),
        Job_CountOnlineByJob(JOB_BUTCHER),
        Job_CountOnlineByJob(JOB_SAWIT),
        Job_CountOnlineByJob(JOB_OILMAN),
        Job_CountOnlineByJob(JOB_HAULING),
        Job_CountOnlineByJob(JOB_TAILOR),
        Job_CountOnlineByJob(JOB_MILKER),
        Job_CountOnlineByJob(JOB_FARMER),
        Job_CountOnlineByJob(JOB_FISHERMAN),
        Job_CountOnlineByJob(JOB_RECYCLER),
        Job_CountOnlineByJob(JOB_MIXER),
        Job_CountOnlineByJob(JOB_ELECTRICIAN),
        Job_CountOnlineDelivery(),
        Job_CountOnlineSideJob(SIDEJOB_FORKLIFT),
        Job_CountOnlineSideJob(SIDEJOB_MOWING),
        Job_CountOnlineSideJob(SIDEJOB_SWEEPER),
        Job_CountOnlineSideJob(SIDEJOB_TRASHMASTER),
        pasarId, pasarType, escPasarName,
        pricesJson, bagJson
    );

    CEF_EmitEvent(playerid, BROWSER_ID_JOB, "job:state", CEF_STR(payload));
    return 1;
}

static stock bool:JobCef_RateLimitOk(playerid)
{
    new now = GetTickCount();
    if (now - gJobPlayer[playerid][jpLastActionTick] < 700)
    {
        Job_SendUiFeedback(playerid, false, "Tunggu sesaat sebelum menekan aksi lagi.");
        return false;
    }
    gJobPlayer[playerid][jpLastActionTick] = now;
    return true;
}

public OnCefJobUiReady(playerid, browserid)
{
    if (browserid != BROWSER_ID_JOB || !gPlayer[playerid][pLoggedIn] || !gPlayer[playerid][pJobUiOpen])
    {
        return 1;
    }
    Job_SendUiState(playerid);
    return 1;
}

public OnCefJobClose(playerid, browserid)
{
    if (browserid != BROWSER_ID_JOB) return 1;
    gJobPlayer[playerid][jpUiMode] = JOB_UI_NONE;
    gJobPlayer[playerid][jpOpenPasarIdx] = -1;
    CefBridge_CloseJob(playerid);
    return 1;
}

public OnCefJobSelect(playerid, browserid, jobId)
{
    if (browserid != BROWSER_ID_JOB || !gPlayer[playerid][pLoggedIn] || !gPlayer[playerid][pJobUiOpen]) return 1;
    if (gJobPlayer[playerid][jpUiMode] != JOB_UI_DISNAKER) return 1;
    if (!JobCef_RateLimitOk(playerid)) return 1;
    Job_SelectPlayerJob(playerid, jobId);
    return 1;
}

public OnCefJobBuyKtp(playerid, browserid, const walletStr[])
{
    if (browserid != BROWSER_ID_JOB || !gPlayer[playerid][pLoggedIn] || !gPlayer[playerid][pJobUiOpen]) return 1;
    if (gJobPlayer[playerid][jpUiMode] != JOB_UI_DISNAKER) return 1;
    if (!JobCef_RateLimitOk(playerid)) return 1;
    new E_ECON_WALLET:w = (!strcmp(walletStr, "bank", true)) ? ECON_WALLET_BANK : ECON_WALLET_CASH;
    Job_BuyKtp(playerid, w);
    return 1;
}

public OnCefJobGps(playerid, browserid, targetCode)
{
    if (browserid != BROWSER_ID_JOB || !gPlayer[playerid][pLoggedIn] || !gPlayer[playerid][pJobUiOpen]) return 1;
    if (!JobCef_RateLimitOk(playerid)) return 1;
    Job_SetGpsTarget(playerid, targetCode);
    return 1;
}

public OnCefJobPasarSell(playerid, browserid, slot, qty, const walletStr[])
{
    if (browserid != BROWSER_ID_JOB || !gPlayer[playerid][pLoggedIn] || !gPlayer[playerid][pJobUiOpen]) return 1;
    if (gJobPlayer[playerid][jpUiMode] != JOB_UI_PASAR) return 1;
    if (!JobCef_RateLimitOk(playerid)) return 1;
    new E_ECON_WALLET:w = (!strcmp(walletStr, "bank", true)) ? ECON_WALLET_BANK : ECON_WALLET_CASH;
    Job_PasarSellSlot(playerid, slot, qty, w);
    return 1;
}
