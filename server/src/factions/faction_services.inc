#if defined _SRC_FACTIONS_SERVICES_INC
    #endinput
#endif
#define _SRC_FACTIONS_SERVICES_INC

// Layanan & Mekanik RP Faksi Inti (Callable dari Command Chat maupun Panel Duty CEF per-Faksi):
//   - SAPD: /borgol, /geledah, /tilang, /penjara (waktu DB!), /bebaskan, /buatsim, /mdc, /911
//   - EMS: /tolong (alias /emsrevive + bonus $250), /obati, /buatbpjs
//   - Pemerintah: /buatktp, /buatizinburu, pengumuman resmi Balai Kota (Rank 5+)
//   - Bengkel/Mekanik: /repair, /repaint, /belikomponen ($50/pcs), tagihan servis atomik
//   - Pedagang: dapur racik hidangan ($15/pcs atomik), kasir tagihan pelanggan atomik
//   - Gojek & Trans: order warga (/gojek, /taksi), GPS jemput, tagihan ongkos/argo atomik
//   - Radio Faksi /r

forward OnFactionTilangPaid(charId, playerid, ok, extraArg);
forward OnFactionCompBuyDone(charId, playerid, ok, extraArg);
forward OnFactionHuntLicPaid(charId, playerid, ok, extraArg);
forward OnFactionEmsBonusDone(charId, playerid, ok, extraArg);
forward OnFactionMdcLoaded(officerid, targetid, seq);
forward OnFactionPedagangCookPaid(charId, playerid, ok, extraArg);
forward OnFactionServiceBillPaid(charId, playerid, ok, extraArg);
forward OnFactionServiceEarnDone(charId, playerid, ok, extraArg);

stock FactionSvc_ApplyIcJailPos(playerid)
{
    SetPlayerInterior(playerid, 0);
    SetPlayerVirtualWorld(playerid, 0);
    SetPlayerPos(playerid, FACTION_FEDERAL_JAIL_X, FACTION_FEDERAL_JAIL_Y, FACTION_FEDERAL_JAIL_Z);
    SetPlayerFacingAngle(playerid, 0.0);
}

stock FactionSvc_ReleaseIcJail(playerid, bool:autoExpired)
{
    gFactionPlayer[playerid][fpIcJailed] = false;
    gFactionPlayer[playerid][fpIcJailRemSec] = 0;
    gFactionPlayer[playerid][fpIcJailReason][0] = '\0';
    gFactionPlayer[playerid][fpCuffed] = false;
    gPlayer[playerid][pWantedLevel] = 0;

    if (Db_IsConnected() && gPlayer[playerid][pCharId] > 0)
    {
        new q[256];
        mysql_format(gDbHandle, q, sizeof(q),
            "UPDATE characters SET ic_jail_expires_at=NULL, ic_jail_reason='', wanted_level=0 WHERE id=%d",
            gPlayer[playerid][pCharId]);
        mysql_tquery(gDbHandle, q);
    }

    if (IsPlayerConnected(playerid) && gPlayer[playerid][pLoggedIn])
    {
        SetPlayerSpecialAction(playerid, SPECIAL_ACTION_NONE);
        TogglePlayerControllable(playerid, true);
        SetPlayerInterior(playerid, 0);
        SetPlayerVirtualWorld(playerid, 0);
        SetPlayerPos(playerid, FACTION_FEDERAL_RELEASE_X, FACTION_FEDERAL_RELEASE_Y, FACTION_FEDERAL_RELEASE_Z);
        Hud_Notify(playerid, "success", "Penjara Federal",
            autoExpired ? "Masa tahanan Penjara Federal Anda telah selesai. Anda bebas!" : "Anda telah dibebaskan oleh petugas SAPD.", 5000);
    }
}

stock FactionSvc_LogCriminalRecord(targetid, officerid, const offense[], fineAmount, jailMinutes)
{
    if (!Db_IsConnected() || gPlayer[targetid][pCharId] <= 0) return;
    new tName[MAX_PLAYER_NAME + 1], oName[MAX_PLAYER_NAME + 1], cleanOff[128];
    Player_GetRpName(targetid, tName, sizeof(tName));
    if (officerid != INVALID_PLAYER_ID && IsPlayerConnected(officerid)) Player_GetRpName(officerid, oName, sizeof(oName));
    else format(oName, sizeof(oName), "Sistem SAPD");
    Econ_SanitizeText(offense, cleanOff, sizeof(cleanOff));

    static q[512];
    mysql_format(gDbHandle, q, sizeof(q),
        "INSERT INTO criminal_records (char_id, char_name, officer_char_id, officer_name, offense, fine_amount, jail_minutes) " \
        "VALUES (%d, '%e', NULLIF(%d, 0), '%e', '%e', %d, %d)",
        gPlayer[targetid][pCharId], tName,
        (officerid != INVALID_PLAYER_ID) ? gPlayer[officerid][pCharId] : 0,
        oName, cleanOff, fineAmount, jailMinutes);
    mysql_tquery(gDbHandle, q);
}

static stock bool:FactionSvc_AreNearby(p1, p2, Float:dist = 4.5)
{
    if (p1 == p2 || !IsPlayerConnected(p1) || !IsPlayerConnected(p2)) return false;
    if (GetPlayerInterior(p1) != GetPlayerInterior(p2) || GetPlayerVirtualWorld(p1) != GetPlayerVirtualWorld(p2)) return false;
    new Float:x, Float:y, Float:z;
    GetPlayerPos(p2, x, y, z);
    return bool:IsPlayerInRangeOfPoint(p1, dist, x, y, z);
}

static stock FactionSvc_Feedback(playerid, bool:ok, const title[], const msg[])
{
    if (gPlayer[playerid][pFactionUiOpen])
    {
        Faction_SendUiFeedback(playerid, ok, msg);
    }
    else
    {
        Hud_Notify(playerid, ok ? "success" : "warning", title, msg, 4200);
    }
}

stock bool:FactionSvc_IsInBengkelBay(playerid)
{
    if (GetPlayerInterior(playerid) != 0 || GetPlayerVirtualWorld(playerid) != 0) return false;
    for (new i = 0; i < 6; i++)
    {
        if (IsPlayerInRangeOfPoint(playerid, 6.5, gBengkelBayCoords[i][0], gBengkelBayCoords[i][1], gBengkelBayCoords[i][2]))
        {
            return true;
        }
    }
    return false;
}

// =========================================================================
// 1. SAPD: Borgol, Geledah, Tilang, Penjara, Bebaskan, SIM, MDC, 911
// =========================================================================
stock bool:FactionSvc_SapdToggleCuff(playerid, targetid)
{
    if (gPlayer[playerid][pFactionId] != FACTION_SAPD || !gFactionPlayer[playerid][fpDuty])
    {
        FactionSvc_Feedback(playerid, false, "SAPD", "Aksi Borgol khusus petugas SAPD ON DUTY.");
        return false;
    }
    if (targetid < 0 || targetid >= MAX_PLAYERS || !IsPlayerConnected(targetid) || !gPlayer[targetid][pLoggedIn])
    {
        FactionSvc_Feedback(playerid, false, "SAPD", "Warga target tidak ditemukan.");
        return false;
    }
    if (!FactionSvc_AreNearby(playerid, targetid, 4.5))
    {
        FactionSvc_Feedback(playerid, false, "SAPD", "Target terlalu jauh (maksimal 4,5 meter).");
        return false;
    }

    gFactionPlayer[targetid][fpCuffed] = !gFactionPlayer[targetid][fpCuffed];
    gFactionPlayer[playerid][fpShiftActionCount]++;
    new tName[MAX_PLAYER_NAME + 1], msg[128], logSum[128];
    Player_GetRpName(targetid, tName, sizeof(tName));
    if (gFactionPlayer[targetid][fpCuffed])
    {
        SetPlayerSpecialAction(targetid, SPECIAL_ACTION_CUFFED);
        TogglePlayerControllable(targetid, false);
        format(msg, sizeof(msg), "Anda memborgol %s.", tName);
        format(logSum, sizeof(logSum), "Memborgol warga %s", tName);
        FactionSvc_Feedback(playerid, true, "SAPD · Borgol", msg);
        Hud_Notify(targetid, "warning", "Diborgol SAPD", "Anda diborgol oleh petugas Kepolisian Kota Impian.", 4500);
    }
    else
    {
        SetPlayerSpecialAction(targetid, SPECIAL_ACTION_NONE);
        if (!gPlayer[targetid][pKnockedDown] && !gAdminState[targetid][asFrozen])
        {
            TogglePlayerControllable(targetid, true);
        }
        format(msg, sizeof(msg), "Borgol %s telah dilepas.", tName);
        format(logSum, sizeof(logSum), "Melepas borgol warga %s", tName);
        FactionSvc_Feedback(playerid, true, "SAPD · Borgol", msg);
        Hud_Notify(targetid, "info", "Borgol Dilepas", "Borgol Anda telah dilepas oleh petugas SAPD.", 4000);
    }
    FactionCore_LogDutyActivity(FACTION_SAPD, playerid, "service", logSum, 0);
    if (gPlayer[playerid][pFactionUiOpen]) Faction_SendUiState(playerid);
    return true;
}

stock bool:FactionSvc_SapdFrisk(playerid, targetid)
{
    if (gPlayer[playerid][pFactionId] != FACTION_SAPD || !gFactionPlayer[playerid][fpDuty])
    {
        FactionSvc_Feedback(playerid, false, "SAPD", "Aksi Geledah khusus SAPD ON DUTY.");
        return false;
    }
    if (targetid < 0 || targetid >= MAX_PLAYERS || !IsPlayerConnected(targetid) || !gPlayer[targetid][pLoggedIn])
    {
        FactionSvc_Feedback(playerid, false, "SAPD", "Warga target tidak ditemukan.");
        return false;
    }
    if (!FactionSvc_AreNearby(playerid, targetid, 4.5))
    {
        FactionSvc_Feedback(playerid, false, "SAPD", "Dekati target (<= 4,5m) untuk melakukan penggeledahan.");
        return false;
    }

    new illegalCnt = Inv_CountItem(targetid, FACTION_ITEM_KANABIS_RAW)
        + Inv_CountItem(targetid, FACTION_ITEM_KANABIS_PACK)
        + Inv_CountItem(targetid, FACTION_ITEM_URANIUM_RAW)
        + Inv_CountItem(targetid, FACTION_ITEM_URANIUM_PACK);
    new redMoneyCnt = Inv_CountItem(targetid, INV_ITEM_RED_MONEY);
    new bool:hasIllegal = (illegalCnt > 0 || redMoneyCnt > 0);
    new tName[MAX_PLAYER_NAME + 1], msg[224], logSum[160];
    Player_GetRpName(targetid, tName, sizeof(tName));
    format(msg, sizeof(msg), "Geledah %s: Ilegal=%dx | RedMoney=$%d | Tunai=$%d | Wanted=%d | KTP=%s | SIM=%s",
        tName, illegalCnt, redMoneyCnt, gPlayer[targetid][pCash], gPlayer[targetid][pWantedLevel],
        gPlayer[targetid][pHasKtp] ? "Ada" : "Tidak", gPlayer[targetid][pHasSim] ? "Ada" : "Tidak");
    format(logSum, sizeof(logSum), "Geledah %s (Ilegal: %dx, RedMoney: $%d, Wanted: %d)", tName, illegalCnt, redMoneyCnt, gPlayer[targetid][pWantedLevel]);
    gFactionPlayer[playerid][fpShiftActionCount]++;
    FactionCore_LogDutyActivity(FACTION_SAPD, playerid, "service", logSum, 0);
    FactionSvc_Feedback(playerid, true, "Hasil Geledah SAPD", msg);
    Hud_Notify(playerid, hasIllegal ? "warning" : "info", "Hasil Geledah SAPD", msg, 6500);
    Hud_Notify(targetid, "info", "Penggeledahan", "Petugas SAPD sedang memeriksa barang bawaan Anda.", 3800);
    return true;
}

stock bool:FactionSvc_SapdFine(playerid, targetid, fine, const reason[])
{
    if (gPlayer[playerid][pFactionId] != FACTION_SAPD || !gFactionPlayer[playerid][fpDuty])
    {
        FactionSvc_Feedback(playerid, false, "SAPD", "Aksi Tilang khusus SAPD ON DUTY.");
        return false;
    }
    if (targetid < 0 || targetid >= MAX_PLAYERS || !IsPlayerConnected(targetid) || !gPlayer[targetid][pLoggedIn])
    {
        FactionSvc_Feedback(playerid, false, "SAPD", "Warga target tidak ditemukan.");
        return false;
    }
    if (!FactionSvc_AreNearby(playerid, targetid, 6.0))
    {
        FactionSvc_Feedback(playerid, false, "SAPD", "Target terlalu jauh (maksimal 6 meter).");
        return false;
    }
    if (fine < 50 || fine > 25000)
    {
        FactionSvc_Feedback(playerid, false, "SAPD", "Nominal tilang harus antara $50 hingga $25.000.");
        return false;
    }
    new cleanReason[96];
    Econ_SanitizeText(reason, cleanReason, sizeof(cleanReason));
    if (strlen(cleanReason) < 3) format(cleanReason, sizeof(cleanReason), "Pelanggaran Lalu Lintas");

    new E_ECON_WALLET:w = (gPlayer[targetid][pCash] >= fine) ? ECON_WALLET_CASH : ECON_WALLET_BANK;
    if (w == ECON_WALLET_BANK && gPlayer[targetid][pBank] < fine)
    {
        FactionSvc_Feedback(playerid, false, "SAPD", "Target tidak memiliki saldo Tunai maupun Bank yang cukup.");
        return false;
    }

    gFactionPlayer[targetid][fpPendAmount] = fine;
    gFactionPlayer[targetid][fpPendTargetPid] = playerid;
    FactionSvc_LogCriminalRecord(targetid, playerid, cleanReason, fine, 0);

    if (!Econ_Charge(targetid, w, fine, "sapd_fine", "SAPD Kota Impian", cleanReason, "OnFactionTilangPaid", fine))
    {
        FactionSvc_Feedback(playerid, false, "SAPD", "Transaksi tilang gagal dimulai (target sedang bertransaksi).");
        return false;
    }
    new tName[MAX_PLAYER_NAME + 1], logSum[144];
    Player_GetRpName(targetid, tName, sizeof(tName));
    format(logSum, sizeof(logSum), "Tilang %s sebesar $%d (%s)", tName, fine, cleanReason);
    gFactionPlayer[playerid][fpShiftActionCount]++;
    FactionCore_LogDutyActivity(FACTION_SAPD, playerid, "service", logSum, 0);
    FactionSvc_Feedback(playerid, true, "Tilang SAPD", "Surat tilang dikirim dan sedang diproses...");
    return true;
}

stock bool:FactionSvc_SapdJail(playerid, targetid, mins, const reason[])
{
    if (gPlayer[playerid][pFactionId] != FACTION_SAPD || !gFactionPlayer[playerid][fpDuty])
    {
        FactionSvc_Feedback(playerid, false, "SAPD", "Aksi Penjara khusus SAPD ON DUTY.");
        return false;
    }
    if (targetid < 0 || targetid >= MAX_PLAYERS || !IsPlayerConnected(targetid) || !gPlayer[targetid][pLoggedIn])
    {
        FactionSvc_Feedback(playerid, false, "SAPD", "Warga target tidak ditemukan.");
        return false;
    }
    if (!FactionSvc_AreNearby(playerid, targetid, 6.0))
    {
        FactionSvc_Feedback(playerid, false, "SAPD", "Target terlalu jauh (maksimal 6 meter).");
        return false;
    }
    if (mins < 1 || mins > 60)
    {
        FactionSvc_Feedback(playerid, false, "SAPD", "Durasi penjara IC antara 1 hingga 60 menit.");
        return false;
    }
    new bool:nearPolda = IsPlayerInRangeOfPoint(playerid, 40.0, gFactions[FACTION_SAPD][fdDutyX], gFactions[FACTION_SAPD][fdDutyY], gFactions[FACTION_SAPD][fdDutyZ]);
    new bool:nearFed = IsPlayerInRangeOfPoint(playerid, 40.0, FACTION_FEDERAL_RELEASE_X, FACTION_FEDERAL_RELEASE_Y, FACTION_FEDERAL_RELEASE_Z);
    if (!nearPolda && !nearFed)
    {
        FactionSvc_Feedback(playerid, false, "SAPD", "Bawa tersangka ke area Polda atau Penjara Federal terlebih dahulu.");
        return false;
    }

    new cleanReason[128];
    Econ_SanitizeText(reason, cleanReason, sizeof(cleanReason));
    if (strlen(cleanReason) < 3) format(cleanReason, sizeof(cleanReason), "Tindak Pidana Kota");

    gFactionPlayer[targetid][fpCuffed] = false;
    SetPlayerSpecialAction(targetid, SPECIAL_ACTION_NONE);
    TogglePlayerControllable(targetid, true);
    gFactionPlayer[targetid][fpIcJailed] = true;
    gFactionPlayer[targetid][fpIcJailRemSec] = mins * 60;
    format(gFactionPlayer[targetid][fpIcJailReason], 161, "%s", cleanReason);
    gPlayer[targetid][pWantedLevel] = 0;
    FactionSvc_ApplyIcJailPos(targetid);

    if (Db_IsConnected() && gPlayer[targetid][pCharId] > 0)
    {
        new q[384];
        mysql_format(gDbHandle, q, sizeof(q),
            "UPDATE characters SET ic_jail_expires_at = DATE_ADD(NOW(), INTERVAL %d MINUTE), ic_jail_reason='%e', wanted_level=0 WHERE id=%d",
            mins, cleanReason, gPlayer[targetid][pCharId]);
        mysql_tquery(gDbHandle, q);
    }
    FactionSvc_LogCriminalRecord(targetid, playerid, cleanReason, 0, mins);

    new tName[MAX_PLAYER_NAME + 1], bMsg[160], logSum[144];
    Player_GetRpName(targetid, tName, sizeof(tName));
    format(bMsg, sizeof(bMsg), "%s ditahan di Penjara Federal selama %d menit (%s).", tName, mins, cleanReason);
    format(logSum, sizeof(logSum), "Menahan %s (%d mnt · %s)", tName, mins, cleanReason);
    gFactionPlayer[playerid][fpShiftActionCount]++;
    FactionCore_LogDutyActivity(FACTION_SAPD, playerid, "service", logSum, 0);
    Faction_Broadcast(FACTION_SAPD, "info", "Penjara Federal", bMsg, false, false);
    Hud_Notify(targetid, "danger", "Penjara Federal", bMsg, 6000);
    FactionSvc_Feedback(playerid, true, "Penjara Federal", bMsg);
    if (gPlayer[playerid][pFactionUiOpen]) Faction_SendUiState(playerid);
    return true;
}

stock bool:FactionSvc_SapdIssueSim(playerid, targetid)
{
    if (gPlayer[playerid][pFactionId] != FACTION_SAPD || !gFactionPlayer[playerid][fpDuty])
    {
        FactionSvc_Feedback(playerid, false, "SAPD", "Pembuatan SIM resmi khusus SAPD ON DUTY.");
        return false;
    }
    if (targetid < 0 || targetid >= MAX_PLAYERS || !IsPlayerConnected(targetid) || !gPlayer[targetid][pLoggedIn])
    {
        FactionSvc_Feedback(playerid, false, "SAPD", "Warga target tidak ditemukan.");
        return false;
    }
    if (!FactionSvc_AreNearby(playerid, targetid, 5.5))
    {
        FactionSvc_Feedback(playerid, false, "SAPD", "Warga harus berada dekat Anda (<= 5,5m).");
        return false;
    }
    gPlayer[targetid][pHasSim] = true;
    Inv_GrantCardItem(targetid, INV_ITEM_CARD_SIM);
    if (Db_IsConnected() && gPlayer[targetid][pCharId] > 0)
    {
        new q[160];
        mysql_format(gDbHandle, q, sizeof(q), "UPDATE characters SET has_sim=1 WHERE id=%d", gPlayer[targetid][pCharId]);
        mysql_tquery(gDbHandle, q);
    }
    new tName[MAX_PLAYER_NAME + 1], logSum[128];
    Player_GetRpName(targetid, tName, sizeof(tName));
    format(logSum, sizeof(logSum), "Menerbitkan SIM resmi untuk %s", tName);
    gFactionPlayer[playerid][fpShiftActionCount]++;
    FactionCore_LogDutyActivity(FACTION_SAPD, playerid, "service", logSum, 0);
    FactionSvc_Feedback(playerid, true, "SAPD · SIM", "SIM resmi Kota Impian berhasil diterbitkan untuk warga tersebut.");
    Hud_Notify(targetid, "success", "SIM Terbit", "Petugas SAPD telah menerbitkan SIM resmi Kota Impian untuk Anda!", 4800);
    if (gPlayer[playerid][pFactionUiOpen]) Faction_SendUiState(playerid);
    return true;
}

stock bool:FactionSvc_SapdMdc(playerid, targetid)
{
    if (gPlayer[playerid][pFactionId] != FACTION_SAPD || !gFactionPlayer[playerid][fpDuty])
    {
        FactionSvc_Feedback(playerid, false, "MDC SAPD", "Akses MDC khusus petugas SAPD ON DUTY.");
        return false;
    }
    if (targetid < 0 || targetid >= MAX_PLAYERS || !IsPlayerConnected(targetid) || !gPlayer[targetid][pLoggedIn] || gPlayer[targetid][pCharId] <= 0)
    {
        FactionSvc_Feedback(playerid, false, "MDC SAPD", "Warga target tidak ditemukan.");
        return false;
    }
    if (!Db_IsConnected()) return false;
    new q[224];
    mysql_format(gDbHandle, q, sizeof(q),
        "SELECT COUNT(*) AS cnt, COALESCE(SUM(fine_amount), 0) AS total_fine FROM criminal_records WHERE char_id=%d",
        gPlayer[targetid][pCharId]);
    mysql_tquery(gDbHandle, q, "OnFactionMdcLoaded", "iii", playerid, targetid, gFactionPlayer[playerid][fpSessionSeq]);
    return true;
}

CMD:borgol(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pKnockedDown]) return 1;
    new targetid;
    if (sscanf(params, "u", targetid))
    {
        Hud_Notify(playerid, "info", "Penggunaan", "/borgol [id/nama]", 3500);
        return 1;
    }
    FactionSvc_SapdToggleCuff(playerid, targetid);
    return 1;
}
alias:borgol("cuff")

CMD:geledah(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pKnockedDown]) return 1;
    new targetid;
    if (sscanf(params, "u", targetid))
    {
        Hud_Notify(playerid, "info", "Penggunaan", "/geledah [id/nama]", 3500);
        return 1;
    }
    FactionSvc_SapdFrisk(playerid, targetid);
    return 1;
}
alias:geledah("frisk")

CMD:tilang(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pKnockedDown]) return 1;
    new targetid, fine, reason[96];
    if (sscanf(params, "uds[96]", targetid, fine, reason))
    {
        Hud_Notify(playerid, "info", "Penggunaan", "/tilang [id/nama] [nominal $50-$25000] [alasan]", 4200);
        return 1;
    }
    FactionSvc_SapdFine(playerid, targetid, fine, reason);
    return 1;
}

public OnFactionTilangPaid(charId, playerid, ok, extraArg)
{
    #pragma unused charId
    if (ok != 1) return 1;
    gFactions[FACTION_SAPD][fdVaultBalance] += extraArg;
    if (Db_IsConnected())
    {
        new q[192];
        mysql_format(gDbHandle, q, sizeof(q),
            "UPDATE factions SET vault_balance = vault_balance + %d WHERE id=%d", extraArg, FACTION_SAPD);
        mysql_tquery(gDbHandle, q);
    }
    if (playerid != INVALID_PLAYER_ID && IsPlayerConnected(playerid))
    {
        new officerid = gFactionPlayer[playerid][fpPendTargetPid];
        new msg[128];
        format(msg, sizeof(msg), "Anda membayar denda tilang SAPD sebesar $%d (masuk ke Kas SAPD).", extraArg);
        Hud_Notify(playerid, "warning", "Denda Tilang SAPD", msg, 5000);
        if (officerid != INVALID_PLAYER_ID && IsPlayerConnected(officerid))
        {
            format(msg, sizeof(msg), "Denda tilang $%d berhasil ditarik dan masuk ke Kas SAPD.", extraArg);
            Hud_Notify(officerid, "success", "Tilang Lunas", msg, 4500);
            if (gPlayer[officerid][pFactionUiOpen]) Faction_SendUiState(officerid);
        }
    }
    return 1;
}

CMD:penjara(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pKnockedDown]) return 1;
    new targetid, mins, reason[96];
    if (sscanf(params, "uds[96]", targetid, mins, reason))
    {
        Hud_Notify(playerid, "info", "Penggunaan", "/penjara [id/nama] [menit 1-60] [alasan]", 4200);
        return 1;
    }
    FactionSvc_SapdJail(playerid, targetid, mins, reason);
    return 1;
}
alias:penjara("arrest")

CMD:bebaskan(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pKnockedDown]) return 1;
    if (gPlayer[playerid][pFactionId] != FACTION_SAPD || !gFactionPlayer[playerid][fpDuty])
    {
        Hud_Notify(playerid, "error", "SAPD", "Perintah /bebaskan khusus SAPD ON DUTY.", 3800);
        return 1;
    }
    new targetid;
    if (sscanf(params, "u", targetid) || !IsPlayerConnected(targetid) || !gPlayer[targetid][pLoggedIn])
    {
        Hud_Notify(playerid, "info", "Penggunaan", "/bebaskan [id/nama]", 3500);
        return 1;
    }
    if (!gFactionPlayer[targetid][fpIcJailed])
    {
        Hud_Notify(playerid, "warning", "SAPD", "Pemain tersebut tidak sedang menjalani tahanan Penjara Federal.", 3800);
        return 1;
    }
    new tName[MAX_PLAYER_NAME + 1], logSum[128];
    Player_GetRpName(targetid, tName, sizeof(tName));
    FactionSvc_ReleaseIcJail(targetid, false);
    format(logSum, sizeof(logSum), "Membebaskan tahanan %s dari Penjara Federal", tName);
    gFactionPlayer[playerid][fpShiftActionCount]++;
    FactionCore_LogDutyActivity(FACTION_SAPD, playerid, "service", logSum, 0);
    Hud_Notify(playerid, "success", "Penjara Federal", "Tahanan berhasil dibebaskan dari Penjara Federal.", 4000);
    return 1;
}
alias:bebaskan("release")

CMD:buatsim(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pKnockedDown]) return 1;
    new targetid;
    if (sscanf(params, "u", targetid))
    {
        Hud_Notify(playerid, "info", "Penggunaan", "/buatsim [id/nama]", 3500);
        return 1;
    }
    FactionSvc_SapdIssueSim(playerid, targetid);
    return 1;
}

CMD:mdc(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn]) return 1;
    new targetid;
    if (sscanf(params, "u", targetid))
    {
        Hud_Notify(playerid, "info", "Penggunaan", "/mdc [id/nama]", 3500);
        return 1;
    }
    FactionSvc_SapdMdc(playerid, targetid);
    return 1;
}

public OnFactionMdcLoaded(officerid, targetid, seq)
{
    if (!IsPlayerConnected(officerid) || gFactionPlayer[officerid][fpSessionSeq] != seq || !IsPlayerConnected(targetid)) return 1;
    new cnt = 0, totalFine = 0;
    if (cache_num_rows() > 0)
    {
        cache_get_value_name_int(0, "cnt", cnt);
        cache_get_value_name_int(0, "total_fine", totalFine);
    }
    new tName[MAX_PLAYER_NAME + 1], msg[192];
    Player_GetRpName(targetid, tName, sizeof(tName));
    format(msg, sizeof(msg), "MDC %s | Wanted: %d | Rekam Kriminal: %d kasus (Denda $%d) | KTP:%s SIM:%s Berburu:%s",
        tName, gPlayer[targetid][pWantedLevel], cnt, totalFine,
        gPlayer[targetid][pHasKtp] ? "Y" : "T", gPlayer[targetid][pHasSim] ? "Y" : "T",
        gPlayer[targetid][pHasHuntLicense] ? "Y" : "T");
    Hud_Notify(officerid, "info", "MDC Kepolisian", msg, 7000);
    if (gPlayer[officerid][pFactionUiOpen]) Faction_SendUiFeedback(officerid, true, msg);
    return 1;
}

CMD:911(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn]) return 1;
    if (params[0] == '\0')
    {
        Hud_Notify(playerid, "info", "Panggilan Darurat 911", "Gunakan /911 [laporan darurat lokasi & kejadian]", 4200);
        return 1;
    }
    new pName[MAX_PLAYER_NAME + 1], cleanMsg[96], alert[192];
    Player_GetRpName(playerid, pName, sizeof(pName));
    Econ_SanitizeText(params, cleanMsg, sizeof(cleanMsg));
    new callId = FactionCore_AddDispatch911(playerid, cleanMsg);
    format(alert, sizeof(alert), "[911 #%d · %s]: %s (Cek Panel Duty /faksi untuk GPS TKP)", callId, pName, cleanMsg);

    new responders = Faction_CountOnline(FACTION_SAPD, true) + Faction_CountOnline(FACTION_EMS, true);
    Faction_Broadcast(FACTION_SAPD, "warning", "Panggilan Darurat 911", alert, true, true);
    Faction_Broadcast(FACTION_EMS, "warning", "Panggilan Darurat 911", alert, true, true);
    if (responders > 0)
    {
        Hud_Notify(playerid, "success", "911 Terkirim", "Laporan darurat Anda diteruskan ke Panel Dispatch SAPD & EMS!", 4500);
    }
    else
    {
        Hud_Notify(playerid, "info", "911 Tercatat", "Laporan darurat masuk ke antrean 911 (saat ini belum ada SAPD/EMS on-duty).", 5200);
    }
    return 1;
}

// =========================================================================
// 2. EMS: Resusitasi (/tolong), Pengobatan (/obati), Kartu BPJS (/buatbpjs)
// =========================================================================
stock bool:FactionSvc_EmsRevive(playerid, targetid)
{
    if (gPlayer[playerid][pFactionId] != FACTION_EMS || !gFactionPlayer[playerid][fpDuty])
    {
        FactionSvc_Feedback(playerid, false, "EMS", "Resusitasi khusus tenaga medis EMS ON DUTY.");
        return false;
    }
    if (targetid < 0 || targetid >= MAX_PLAYERS || !IsPlayerConnected(targetid) || !gPlayer[targetid][pLoggedIn])
    {
        FactionSvc_Feedback(playerid, false, "EMS", "Pasien target tidak ditemukan.");
        return false;
    }
    if (!FactionSvc_AreNearby(playerid, targetid, 5.0))
    {
        FactionSvc_Feedback(playerid, false, "EMS", "Dekati pasien (<= 5,0m) untuk melakukan resusitasi.");
        return false;
    }
    if (!gPlayer[targetid][pKnockedDown])
    {
        FactionSvc_Feedback(playerid, false, "EMS", "Pasien tidak sedang pingsan. Gunakan Obati untuk memulihkan HP.");
        return false;
    }

    if (GetPlayerState(playerid) == PLAYER_STATE_ONFOOT)
    {
        ApplyAnimation(playerid, "MEDIC", "CPR", 4.1, false, false, false, false, 2800, SYNC_ALL);
    }
    Hud_StartProgress(playerid, "Melakukan Resusitasi Medis...", 2800, false);

    Needs_SetKnockdown(targetid, false, false);
    gPlayer[targetid][pHealth] = 65.0;
    SetPlayerHealth(targetid, 65.0);
    Needs_Adjust(targetid, 15, 15, -20);

    new tName[MAX_PLAYER_NAME + 1], msg[128], logSum[128];
    Player_GetRpName(targetid, tName, sizeof(tName));
    format(msg, sizeof(msg), "Berhasil menyadarkan %s! Insentif medis $%d sedang dikirim.", tName, FACTION_EMS_REVIVE_BONUS);
    format(logSum, sizeof(logSum), "Resusitasi darurat pasien %s (+$%d)", tName, FACTION_EMS_REVIVE_BONUS);
    gFactionPlayer[playerid][fpShiftActionCount]++;
    FactionCore_LogDutyActivity(FACTION_EMS, playerid, "service", logSum, 0);
    FactionSvc_Feedback(playerid, true, "EMS · Resusitasi", msg);
    Hud_Notify(targetid, "success", "Pertolongan Medis", "Petugas EMS telah menyadarkan Anda kembali!", 4800);

    Econ_Credit(playerid, ECON_WALLET_BANK, FACTION_EMS_REVIVE_BONUS, "ems_revive", "RS Kota Impian", "Insentif pertolongan darurat EMS", "OnFactionEmsBonusDone", gFactionPlayer[playerid][fpSessionSeq]);
    if (gPlayer[playerid][pFactionUiOpen]) Faction_SendUiState(playerid);
    return true;
}

stock bool:FactionSvc_EmsHeal(playerid, targetid)
{
    if (gPlayer[playerid][pFactionId] != FACTION_EMS || !gFactionPlayer[playerid][fpDuty])
    {
        FactionSvc_Feedback(playerid, false, "EMS", "Pengobatan khusus EMS ON DUTY.");
        return false;
    }
    if (targetid < 0 || targetid >= MAX_PLAYERS || !IsPlayerConnected(targetid) || !gPlayer[targetid][pLoggedIn])
    {
        FactionSvc_Feedback(playerid, false, "EMS", "Pasien target tidak ditemukan.");
        return false;
    }
    if (!FactionSvc_AreNearby(playerid, targetid, 5.0))
    {
        FactionSvc_Feedback(playerid, false, "EMS", "Dekati pasien (<= 5,0m).");
        return false;
    }
    if (GetPlayerState(playerid) == PLAYER_STATE_ONFOOT)
    {
        ApplyAnimation(playerid, "BOMBER", "BOM_Plant", 4.1, false, false, false, false, 2200, SYNC_ALL);
    }
    Hud_StartProgress(playerid, "Merawat Kesehatan Pasien...", 2200, false);

    gPlayer[targetid][pHealth] = 100.0;
    SetPlayerHealth(targetid, 100.0);
    Needs_Adjust(targetid, 0, 0, -25);

    new tName[MAX_PLAYER_NAME + 1], logSum[128];
    Player_GetRpName(targetid, tName, sizeof(tName));
    format(logSum, sizeof(logSum), "Merawat & memulihkan HP pasien %s (100 HP)", tName);
    gFactionPlayer[playerid][fpShiftActionCount]++;
    FactionCore_LogDutyActivity(FACTION_EMS, playerid, "service", logSum, 0);
    FactionSvc_Feedback(playerid, true, "EMS · Pengobatan", "Kondisi kesehatan pasien telah dipulihkan penuh (100 HP).");
    Hud_Notify(targetid, "success", "Perawatan Medis", "Petugas EMS memulihkan kesehatan Anda hingga 100 HP.", 4200);
    if (gPlayer[playerid][pFactionUiOpen]) Faction_SendUiState(playerid);
    return true;
}

stock bool:FactionSvc_EmsIssueBpjs(playerid, targetid)
{
    if (gPlayer[playerid][pFactionId] != FACTION_EMS || !gFactionPlayer[playerid][fpDuty])
    {
        FactionSvc_Feedback(playerid, false, "EMS", "Penerbitan kartu BPJS khusus EMS ON DUTY.");
        return false;
    }
    if (targetid < 0 || targetid >= MAX_PLAYERS || !IsPlayerConnected(targetid) || !gPlayer[targetid][pLoggedIn])
    {
        FactionSvc_Feedback(playerid, false, "EMS", "Warga target tidak ditemukan.");
        return false;
    }
    if (!FactionSvc_AreNearby(playerid, targetid, 5.5))
    {
        FactionSvc_Feedback(playerid, false, "EMS", "Warga harus berada dekat Anda (<= 5,5m).");
        return false;
    }
    gPlayer[targetid][pHasBpjs] = true;
    Inv_GrantCardItem(targetid, INV_ITEM_CARD_BPJS);
    if (Db_IsConnected() && gPlayer[targetid][pCharId] > 0)
    {
        new q[160];
        mysql_format(gDbHandle, q, sizeof(q), "UPDATE characters SET has_bpjs=1 WHERE id=%d", gPlayer[targetid][pCharId]);
        mysql_tquery(gDbHandle, q);
    }
    new tName[MAX_PLAYER_NAME + 1], logSum[128];
    Player_GetRpName(targetid, tName, sizeof(tName));
    format(logSum, sizeof(logSum), "Mengaktifkan Kartu BPJS Kesehatan untuk %s", tName);
    gFactionPlayer[playerid][fpShiftActionCount]++;
    FactionCore_LogDutyActivity(FACTION_EMS, playerid, "service", logSum, 0);
    FactionSvc_Feedback(playerid, true, "EMS · BPJS", "Kartu BPJS Kesehatan berhasil diaktifkan untuk pasien.");
    Hud_Notify(targetid, "success", "BPJS Aktif", "Petugas EMS telah mengaktifkan Kartu BPJS Kesehatan Anda!", 4500);
    if (gPlayer[playerid][pFactionUiOpen]) Faction_SendUiState(playerid);
    return true;
}

CMD:tolong(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pKnockedDown]) return 1;
    new targetid;
    if (sscanf(params, "u", targetid))
    {
        Hud_Notify(playerid, "info", "Penggunaan", "/tolong [id/nama]", 3500);
        return 1;
    }
    FactionSvc_EmsRevive(playerid, targetid);
    return 1;
}
alias:tolong("emsrevive", "resusitasi")

public OnFactionEmsBonusDone(charId, playerid, ok, extraArg)
{
    #pragma unused charId, extraArg
    if (ok == 1 && playerid != INVALID_PLAYER_ID && IsPlayerConnected(playerid))
    {
        Hud_SendToast(playerid, "success", "Insentif EMS", "Insentif medis $250 masuk ke rekening Bank Anda.", 4000);
    }
    return 1;
}

CMD:obati(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pKnockedDown]) return 1;
    new targetid;
    if (sscanf(params, "u", targetid))
    {
        Hud_Notify(playerid, "info", "Penggunaan", "/obati [id/nama]", 3500);
        return 1;
    }
    FactionSvc_EmsHeal(playerid, targetid);
    return 1;
}

CMD:buatbpjs(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pKnockedDown]) return 1;
    new targetid;
    if (sscanf(params, "u", targetid))
    {
        Hud_Notify(playerid, "info", "Penggunaan", "/buatbpjs [id/nama]", 3500);
        return 1;
    }
    FactionSvc_EmsIssueBpjs(playerid, targetid);
    return 1;
}

// =========================================================================
// 3. BENGKEL / MEKANIK: Repair, Repaint, Beli Komponen
// =========================================================================
stock bool:FactionSvc_MechRepair(playerid)
{
    if (gPlayer[playerid][pFactionId] != FACTION_BENGKEL || !gFactionPlayer[playerid][fpDuty])
    {
        FactionSvc_Feedback(playerid, false, "Bengkel", "Perbaikan khusus Mekanik Bengkel yang sedang ON DUTY.");
        return false;
    }
    new vid = Veh_FindNearestAny(playerid, 6.0);
    if (vid == INVALID_VEHICLE_ID || !IsValidVehicle(vid))
    {
        FactionSvc_Feedback(playerid, false, "Bengkel", "Berdirilah dekat kendaraan (<= 6 meter) untuk melakukan perbaikan.");
        return false;
    }
    new bool:inBay = FactionSvc_IsInBengkelBay(playerid);
    if (!inBay)
    {
        new slot = Inv_FindSlotWithItem(playerid, FACTION_ITEM_KOMPONEN, 1);
        if (slot == -1)
        {
            FactionSvc_Feedback(playerid, false, "Bengkel", "Servis di luar bay Bengkel butuh 1x Komponen Bengkel (/belikomponen).");
            return false;
        }
        Inv_JobConsumeItem(playerid, slot, FACTION_ITEM_KOMPONEN, 1, "Servis Bengkel Mekanik", "", 0);
    }

    if (GetPlayerState(playerid) == PLAYER_STATE_ONFOOT)
    {
        ApplyAnimation(playerid, "BOMBER", "BOM_Plant", 4.1, false, false, false, false, 3000, SYNC_ALL);
    }
    Hud_StartProgress(playerid, "Memperbaiki Mesin & Bodi...", 3000, false);

    RepairVehicle(vid);
    SetVehicleHealth(vid, 1000.0);
    if (gVehRuntime[vid][vrActive] && gVehRuntime[vid][vrType] == VEH_TYPE_OWNED)
    {
        Veh_SaveOwnedRuntime(vid, false);
    }

    new vName[49], logSum[144];
    Veh_GetModelName(GetVehicleModel(vid), vName, sizeof(vName));
    format(logSum, sizeof(logSum), "Memperbaiki kendaraan %s (%s)", vName, inBay ? "Bay Bengkel" : "Servis Lapangan -1 Komp");
    gFactionPlayer[playerid][fpShiftActionCount]++;
    FactionCore_LogDutyActivity(FACTION_BENGKEL, playerid, "service", logSum, 0);
    FactionSvc_Feedback(playerid, true, "Bengkel · Servis", "Mesin & bodi kendaraan berhasil diperbaiki hingga 100%!");
    if (gPlayer[playerid][pFactionUiOpen]) Faction_SendUiState(playerid);
    return true;
}

stock bool:FactionSvc_MechRepaint(playerid, c1, c2)
{
    if (gPlayer[playerid][pFactionId] != FACTION_BENGKEL || !gFactionPlayer[playerid][fpDuty])
    {
        FactionSvc_Feedback(playerid, false, "Bengkel", "Pengecatan khusus Mekanik Bengkel ON DUTY.");
        return false;
    }
    if (!FactionSvc_IsInBengkelBay(playerid))
    {
        FactionSvc_Feedback(playerid, false, "Bengkel", "Pengecatan kendaraan harus dilakukan di area bay Bengkel Kota.");
        return false;
    }
    if (c1 < 0 || c1 > 255 || c2 < 0 || c2 > 255)
    {
        FactionSvc_Feedback(playerid, false, "Bengkel", "Kode warna harus 0 hingga 255.");
        return false;
    }
    new vid = Veh_FindNearestAny(playerid, 6.0);
    if (vid == INVALID_VEHICLE_ID || !IsValidVehicle(vid))
    {
        FactionSvc_Feedback(playerid, false, "Bengkel", "Tidak ada kendaraan dalam jarak 6 meter.");
        return false;
    }
    if (GetPlayerState(playerid) == PLAYER_STATE_ONFOOT)
    {
        ApplyAnimation(playerid, "SPRAYCAN", "spraycan_full", 4.1, false, false, false, false, 2500, SYNC_ALL);
    }
    Hud_StartProgress(playerid, "Mengecat Ulang Kendaraan...", 2500, false);

    ChangeVehicleColours(vid, c1, c2);
    if (gVehRuntime[vid][vrActive])
    {
        gVehRuntime[vid][vrColor1] = c1;
        gVehRuntime[vid][vrColor2] = c2;
        if (gVehRuntime[vid][vrType] == VEH_TYPE_OWNED && gVehRuntime[vid][vrDbId] > 0 && Db_IsConnected())
        {
            new q[192];
            mysql_format(gDbHandle, q, sizeof(q),
                "UPDATE vehicles SET color1=%d, color2=%d WHERE id=%d AND sold_at IS NULL",
                c1, c2, gVehRuntime[vid][vrDbId]);
            mysql_tquery(gDbHandle, q);
        }
    }
    new vName[49], logSum[144];
    Veh_GetModelName(GetVehicleModel(vid), vName, sizeof(vName));
    format(logSum, sizeof(logSum), "Repaint kendaraan %s (Warna %d / %d)", vName, c1, c2);
    gFactionPlayer[playerid][fpShiftActionCount]++;
    FactionCore_LogDutyActivity(FACTION_BENGKEL, playerid, "service", logSum, 0);
    FactionSvc_Feedback(playerid, true, "Bengkel · Repaint", "Warna cat kendaraan berhasil diperbarui!");
    if (gPlayer[playerid][pFactionUiOpen]) Faction_SendUiState(playerid);
    return true;
}

CMD:repair(playerid, const params[])
{
    #pragma unused params
    if (!gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pKnockedDown]) return 1;
    FactionSvc_MechRepair(playerid);
    return 1;
}

CMD:repaint(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pKnockedDown]) return 1;
    new c1, c2;
    if (sscanf(params, "dd", c1, c2))
    {
        Hud_Notify(playerid, "info", "Penggunaan", "/repaint [warna1 0-255] [warna2 0-255]", 3800);
        return 1;
    }
    FactionSvc_MechRepaint(playerid, c1, c2);
    return 1;
}

stock bool:FactionSvc_BuyComponents(playerid, qty)
{
    if (!IsPlayerInRangeOfPoint(playerid, 5.0, FACTION_COMP_STORE_X, FACTION_COMP_STORE_Y, FACTION_COMP_STORE_Z))
    {
        Hud_Notify(playerid, "warning", "Toko Komponen", "Datangi Toko Komponen Bengkel terlebih dahulu (/gotokomponen).", 4000);
        return false;
    }
    if (qty < 1 || qty > 25)
    {
        Hud_Notify(playerid, "warning", "Toko Komponen", "Jumlah pembelian komponen antara 1 hingga 25 pcs per transaksi.", 3800);
        return false;
    }
    if (gFactionPlayer[playerid][fpTxBusy] || Inv_IsTxBusy(playerid))
    {
        Hud_Notify(playerid, "warning", "Toko Komponen", "Tunggu transaksi sebelumnya selesai.", 3200);
        return false;
    }
    new cost = qty * FACTION_COMP_PRICE;
    if (gPlayer[playerid][pCash] < cost)
    {
        new msg[96];
        format(msg, sizeof(msg), "Uang tunai tidak cukup ($%d dibutuhkan untuk %dx Komponen).", cost, qty);
        Hud_Notify(playerid, "warning", "Toko Komponen", msg, 4000);
        return false;
    }
    gFactionPlayer[playerid][fpTxBusy] = true;
    gFactionPlayer[playerid][fpPendQty] = qty;
    new seq = gFactionPlayer[playerid][fpSessionSeq];
    if (!Econ_Charge(playerid, ECON_WALLET_CASH, cost, "buy_comp", "Toko Komponen Kota", "Pembelian Komponen Bengkel", "OnFactionCompBuyDone", seq))
    {
        gFactionPlayer[playerid][fpTxBusy] = false;
        return false;
    }
    return true;
}

public OnFactionCompBuyDone(charId, playerid, ok, extraArg)
{
    #pragma unused charId
    if (playerid == INVALID_PLAYER_ID || !IsPlayerConnected(playerid) || gFactionPlayer[playerid][fpSessionSeq] != extraArg) return 1;
    gFactionPlayer[playerid][fpTxBusy] = false;
    if (ok != 1)
    {
        Hud_Notify(playerid, "error", "Toko Komponen", "Pembelian komponen gagal (saldo tidak cukup).", 4000);
        return 1;
    }
    new qty = gFactionPlayer[playerid][fpPendQty];
    Inv_JobGrantItem(playerid, FACTION_ITEM_KOMPONEN, qty, "Beli Komponen Bengkel", "", 0);
    new msg[112];
    format(msg, sizeof(msg), "Berhasil membeli %dx Komponen Bengkel ($%d).", qty, qty * FACTION_COMP_PRICE);
    Hud_Notify(playerid, "success", "Toko Komponen", msg, 4200);
    return 1;
}

CMD:belikomponen(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pKnockedDown]) return 1;
    new qty = 5;
    sscanf(params, "I(5)", qty);
    FactionSvc_BuyComponents(playerid, qty);
    return 1;
}

// =========================================================================
// 4. PEMERINTAH: Terbitkan KTP, Izin Berburu, Pengumuman Resmi Kota
// =========================================================================
stock bool:FactionSvc_GovIssueKtp(playerid, targetid)
{
    if (gPlayer[playerid][pFactionId] != FACTION_PEMERINTAH || !gFactionPlayer[playerid][fpDuty])
    {
        FactionSvc_Feedback(playerid, false, "Pemerintah", "Penerbitan KTP aparatur khusus Pemerintah ON DUTY.");
        return false;
    }
    if (targetid < 0 || targetid >= MAX_PLAYERS || !IsPlayerConnected(targetid) || !gPlayer[targetid][pLoggedIn])
    {
        FactionSvc_Feedback(playerid, false, "Pemerintah", "Warga target tidak ditemukan.");
        return false;
    }
    if (!FactionSvc_AreNearby(playerid, targetid, 5.5))
    {
        FactionSvc_Feedback(playerid, false, "Pemerintah", "Warga harus berada dekat Anda (<= 5,5m).");
        return false;
    }
    gPlayer[targetid][pHasKtp] = true;
    Inv_GrantCardItem(targetid, INV_ITEM_CARD_KTP);
    if (Db_IsConnected() && gPlayer[targetid][pCharId] > 0)
    {
        new q[160];
        mysql_format(gDbHandle, q, sizeof(q), "UPDATE characters SET has_ktp=1 WHERE id=%d", gPlayer[targetid][pCharId]);
        mysql_tquery(gDbHandle, q);
    }
    new tName[MAX_PLAYER_NAME + 1], logSum[128];
    Player_GetRpName(targetid, tName, sizeof(tName));
    format(logSum, sizeof(logSum), "Menerbitkan KTP resmi Kota Impian untuk %s", tName);
    gFactionPlayer[playerid][fpShiftActionCount]++;
    FactionCore_LogDutyActivity(FACTION_PEMERINTAH, playerid, "service", logSum, 0);
    FactionSvc_Feedback(playerid, true, "Pemerintah · KTP", "KTP resmi Kota Impian berhasil diterbitkan untuk warga.");
    Hud_Notify(targetid, "success", "KTP Resmi Aktif", "Aparatur Pemerintah Kota Impian telah menerbitkan KTP resmi Anda!", 4800);
    if (gPlayer[playerid][pFactionUiOpen]) Faction_SendUiState(playerid);
    return true;
}

stock bool:FactionSvc_GovIssueHunt(playerid, targetid)
{
    if (gPlayer[playerid][pFactionId] != FACTION_PEMERINTAH || !gFactionPlayer[playerid][fpDuty])
    {
        FactionSvc_Feedback(playerid, false, "Pemerintah", "Penerbitan Izin Berburu khusus Pemerintah ON DUTY.");
        return false;
    }
    if (targetid < 0 || targetid >= MAX_PLAYERS || !IsPlayerConnected(targetid) || !gPlayer[targetid][pLoggedIn])
    {
        FactionSvc_Feedback(playerid, false, "Pemerintah", "Warga target tidak ditemukan.");
        return false;
    }
    if (!FactionSvc_AreNearby(playerid, targetid, 5.5))
    {
        FactionSvc_Feedback(playerid, false, "Pemerintah", "Warga harus berada dekat Anda (<= 5,5m).");
        return false;
    }
    gPlayer[targetid][pHasHuntLicense] = true;
    Inv_GrantCardItem(targetid, INV_ITEM_CARD_HUNT);
    if (Db_IsConnected() && gPlayer[targetid][pCharId] > 0)
    {
        new q[160];
        mysql_format(gDbHandle, q, sizeof(q), "UPDATE characters SET has_hunt_license=1 WHERE id=%d", gPlayer[targetid][pCharId]);
        mysql_tquery(gDbHandle, q);
    }
    new tName[MAX_PLAYER_NAME + 1], logSum[128];
    Player_GetRpName(targetid, tName, sizeof(tName));
    format(logSum, sizeof(logSum), "Menerbitkan Izin Berburu resmi untuk %s", tName);
    gFactionPlayer[playerid][fpShiftActionCount]++;
    FactionCore_LogDutyActivity(FACTION_PEMERINTAH, playerid, "service", logSum, 0);
    FactionSvc_Feedback(playerid, true, "Pemerintah", "Izin Berburu resmi berhasil diterbitkan untuk warga tersebut.");
    Hud_Notify(targetid, "success", "Izin Berburu Aktif", "Pemerintah Kota Impian telah menerbitkan Izin Berburu resmi untuk Anda!", 4500);
    if (gPlayer[playerid][pFactionUiOpen]) Faction_SendUiState(playerid);
    return true;
}

stock bool:FactionSvc_GovAnnounce(playerid, const rawMsg[])
{
    if (gPlayer[playerid][pFactionId] != FACTION_PEMERINTAH || !gFactionPlayer[playerid][fpDuty])
    {
        FactionSvc_Feedback(playerid, false, "Balai Kota", "Siaran pengumuman kota khusus Aparatur Pemerintah ON DUTY.");
        return false;
    }
    if (gPlayer[playerid][pFactionRank] < FACTION_LEADER_RANK)
    {
        FactionSvc_Feedback(playerid, false, "Balai Kota", "Siaran pengumuman resmi kota khusus Pimpinan Pemerintah (Rank 5+).");
        return false;
    }
    new cleanMsg[128];
    Econ_SanitizeText(rawMsg, cleanMsg, sizeof(cleanMsg));
    if (strlen(cleanMsg) < 6)
    {
        FactionSvc_Feedback(playerid, false, "Balai Kota", "Isi pengumuman resmi minimal 6 karakter.");
        return false;
    }
    new pName[MAX_PLAYER_NAME + 1], fullMsg[180], logSum[160];
    Player_GetRpName(playerid, pName, sizeof(pName));
    format(fullMsg, sizeof(fullMsg), "[BALAI KOTA · %s]: %s", pName, cleanMsg);
    for (new idx = 0; idx < gConnectedCount; idx++)
    {
        new p = gConnectedPlayers[idx];
        if (IsPlayerConnected(p) && gPlayer[p][pLoggedIn])
        {
            Hud_SendBanner(p, "info", "Pengumuman Resmi Pemerintah", fullMsg, 7500, true);
        }
    }
    format(logSum, sizeof(logSum), "Siaran resmi kota: %s", cleanMsg);
    gFactionPlayer[playerid][fpShiftActionCount]++;
    FactionCore_LogDutyActivity(FACTION_PEMERINTAH, playerid, "service", logSum, 0);
    FactionSvc_Feedback(playerid, true, "Balai Kota", "Pengumuman resmi kota telah disiarkan ke seluruh warga!");
    return true;
}

CMD:buatktp(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pKnockedDown]) return 1;
    new targetid;
    if (sscanf(params, "u", targetid))
    {
        Hud_Notify(playerid, "info", "Pemerintah", "/buatktp [id/nama]", 3500);
        return 1;
    }
    FactionSvc_GovIssueKtp(playerid, targetid);
    return 1;
}

CMD:buatizinburu(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pKnockedDown]) return 1;

    if (gPlayer[playerid][pFactionId] == FACTION_PEMERINTAH && gFactionPlayer[playerid][fpDuty])
    {
        new targetid;
        if (sscanf(params, "u", targetid))
        {
            Hud_Notify(playerid, "info", "Pemerintah", "/buatizinburu [id/nama]", 3500);
            return 1;
        }
        FactionSvc_GovIssueHunt(playerid, targetid);
        return 1;
    }

    if (gPlayer[playerid][pHasHuntLicense])
    {
        Hud_Notify(playerid, "info", "Izin Berburu", "Anda sudah memiliki Izin Berburu resmi.", 3800);
        return 1;
    }
    if (!IsPlayerInRangeOfPoint(playerid, 8.0, gFactions[FACTION_PEMERINTAH][fdDutyX], gFactions[FACTION_PEMERINTAH][fdDutyY], gFactions[FACTION_PEMERINTAH][fdDutyZ]))
    {
        Hud_Notify(playerid, "warning", "Balai Kota", "Datangi Kantor Pemerintah / Disnaker untuk mengurus Izin Berburu ($1.000).", 4200);
        return 1;
    }
    if (gPlayer[playerid][pCash] < FACTION_HUNT_LIC_FEE)
    {
        Hud_Notify(playerid, "warning", "Izin Berburu", "Uang tunai Anda kurang ($1.000 dibutuhkan).", 3800);
        return 1;
    }
    Econ_Charge(playerid, ECON_WALLET_CASH, FACTION_HUNT_LIC_FEE, "hunt_lic", "Pemerintah Kota Impian", "Penerbitan Izin Berburu", "OnFactionHuntLicPaid", gFactionPlayer[playerid][fpSessionSeq]);
    return 1;
}

public OnFactionHuntLicPaid(charId, playerid, ok, extraArg)
{
    #pragma unused extraArg
    if (ok != 1) return 1;
    if (Db_IsConnected() && charId > 0)
    {
        new q[160];
        mysql_format(gDbHandle, q, sizeof(q), "UPDATE characters SET has_hunt_license=1 WHERE id=%d", charId);
        mysql_tquery(gDbHandle, q);
    }
    if (playerid != INVALID_PLAYER_ID && IsPlayerConnected(playerid))
    {
        gPlayer[playerid][pHasHuntLicense] = true;
        Inv_GrantCardItem(playerid, INV_ITEM_CARD_HUNT);
        Hud_Notify(playerid, "success", "Izin Berburu Aktif", "Izin Berburu resmi Kota Impian aktif & kartu masuk ke Tas Anda! Biaya $1.000 dipotong.", 4800);
    }
    return 1;
}

// =========================================================================
// 5. PEDAGANG: Dapur Racik Hidangan Atomik ($15 bahan/porsi)
// =========================================================================
stock bool:FactionSvc_PedagangCook(playerid, itemId)
{
    if (gPlayer[playerid][pFactionId] != FACTION_PEDAGANG || !gFactionPlayer[playerid][fpDuty])
    {
        FactionSvc_Feedback(playerid, false, "Pedagang", "Dapur Restoran khusus Pedagang yang sedang ON DUTY.");
        return false;
    }
    if (itemId != 1 && itemId != 2 && itemId != 5 && itemId != 6)
    {
        FactionSvc_Feedback(playerid, false, "Pedagang", "Menu dapur hanya: Air Mineral (#1), Nasi Goreng (#2), Sprunk (#5), Burger Ayam (#6).");
        return false;
    }
    if (!IsPlayerInRangeOfPoint(playerid, 22.0, gFactions[FACTION_PEDAGANG][fdDutyX], gFactions[FACTION_PEDAGANG][fdDutyY], gFactions[FACTION_PEDAGANG][fdDutyZ])
        && !IsPlayerInRangeOfPoint(playerid, 22.0, FACTION_PEDAGANG_KITCHEN_X, FACTION_PEDAGANG_KITCHEN_Y, FACTION_PEDAGANG_KITCHEN_Z))
    {
        FactionSvc_Feedback(playerid, false, "Dapur Restoran", "Beradalah di area Restoran & Dapur Pedagang (<= 22m) untuk meracik menu.");
        return false;
    }
    if (gFactionPlayer[playerid][fpTxBusy] || Inv_IsTxBusy(playerid))
    {
        FactionSvc_Feedback(playerid, false, "Dapur Restoran", "Tunggu proses sebelumnya selesai.");
        return false;
    }
    if (gPlayer[playerid][pCash] < FACTION_PEDAGANG_COOK_COST)
    {
        FactionSvc_Feedback(playerid, false, "Dapur Restoran", "Tunai kurang ($15 biaya bahan per porsi).");
        return false;
    }

    gFactionPlayer[playerid][fpTxBusy] = true;
    gFactionPlayer[playerid][fpPendExtraId] = itemId;
    new seq = gFactionPlayer[playerid][fpSessionSeq];
    if (!Econ_Charge(playerid, ECON_WALLET_CASH, FACTION_PEDAGANG_COOK_COST, "cook_menu", "Dapur Restoran Kota", "Bahan Racik Menu Pedagang", "OnFactionPedagangCookPaid", seq))
    {
        gFactionPlayer[playerid][fpTxBusy] = false;
        FactionSvc_Feedback(playerid, false, "Dapur Restoran", "Gagal memproses biaya bahan dapur.");
        return false;
    }
    return true;
}

public OnFactionPedagangCookPaid(charId, playerid, ok, extraArg)
{
    #pragma unused charId
    if (playerid == INVALID_PLAYER_ID || !IsPlayerConnected(playerid) || gFactionPlayer[playerid][fpSessionSeq] != extraArg) return 1;
    gFactionPlayer[playerid][fpTxBusy] = false;
    if (ok != 1)
    {
        FactionSvc_Feedback(playerid, false, "Dapur Restoran", "Saldo tunai tidak cukup untuk bahan dapur ($15).");
        return 1;
    }
    new itemId = gFactionPlayer[playerid][fpPendExtraId];
    new itemLabel[32] = "Hidangan";
    switch (itemId)
    {
        case 1: format(itemLabel, sizeof(itemLabel), "Air Mineral");
        case 2: format(itemLabel, sizeof(itemLabel), "Nasi Goreng");
        case 5: format(itemLabel, sizeof(itemLabel), "Minuman Soda Sprunk");
        case 6: format(itemLabel, sizeof(itemLabel), "Burger Ayam");
    }
    Inv_JobGrantItem(playerid, itemId, 1, "Racik Dapur Pedagang", "", 0);
    new logSum[128], msg[128];
    format(logSum, sizeof(logSum), "Meracik 1x %s di Dapur Restoran (-$%d bahan)", itemLabel, FACTION_PEDAGANG_COOK_COST);
    gFactionPlayer[playerid][fpShiftActionCount]++;
    FactionCore_LogDutyActivity(FACTION_PEDAGANG, playerid, "service", logSum, 0);
    format(msg, sizeof(msg), "1x %s selesai diracik dan masuk ke tas Anda (siap disajikan/dijual)!", itemLabel);
    FactionSvc_Feedback(playerid, true, "Dapur Restoran", msg);
    if (gPlayer[playerid][pFactionUiOpen]) Faction_SendUiState(playerid);
    return 1;
}

// =========================================================================
// 6. TAGIHAN LAYANAN ATOMIK (Bengkel, Pedagang, Gojek, Trans)
// =========================================================================
stock bool:FactionSvc_BillCitizen(playerid, targetid, amount, const rawDesc[])
{
    new fid = gPlayer[playerid][pFactionId];
    if (fid != FACTION_BENGKEL && fid != FACTION_PEDAGANG && fid != FACTION_GOJEK && fid != FACTION_TRANS
        && fid != FACTION_SAPD && fid != FACTION_EMS && fid != FACTION_PEMERINTAH)
    {
        FactionSvc_Feedback(playerid, false, "Kasir Tagihan", "Faksi Anda tidak memiliki akses kasir tagihan billing.");
        return false;
    }
    if (!gFactionPlayer[playerid][fpDuty])
    {
        FactionSvc_Feedback(playerid, false, "Kasir Tagihan", "Anda harus ON DUTY terlebih dahulu untuk mengirim tagihan billing.");
        return false;
    }
    if (targetid < 0 || targetid >= MAX_PLAYERS || !IsPlayerConnected(targetid) || !gPlayer[targetid][pLoggedIn] || targetid == playerid)
    {
        FactionSvc_Feedback(playerid, false, "Kasir Tagihan", "ID Pelanggan tidak ditemukan atau belum masuk kota.");
        return false;
    }
    if (amount < 25 || amount > 500000)
    {
        FactionSvc_Feedback(playerid, false, "Kasir Tagihan", "Nominal tagihan antara $25 hingga $500.000.");
        return false;
    }

    // Format terstruktur dari UI: "Bank|days|hours|mins|keterangan" (atau fallback teks biasa)
    new method[16], dDays = 0, dHours = 0, dMins = 30, descBuf[96];
    format(method, sizeof(method), "Bank");
    descBuf[0] = '\0';

    if (sscanf(rawDesc, "p<|>s[16]iiis[96]", method, dDays, dHours, dMins, descBuf))
    {
        format(method, sizeof(method), "Bank");
        dDays = 0; dHours = 0; dMins = 30;
        format(descBuf, sizeof(descBuf), "%s", rawDesc);
    }

    if (dDays < 0) dDays = 0;
    if (dDays > 30) dDays = 30;
    if (dHours < 0) dHours = 0;
    if (dHours > 23) dHours = 23;
    if (dMins < 0) dMins = 0;
    if (dMins > 59) dMins = 59;
    new totalMins = (dDays * 1440) + (dHours * 60) + dMins;

    new cleanDesc[96];
    Econ_SanitizeText(descBuf, cleanDesc, sizeof(cleanDesc));
    if (strlen(cleanDesc) < 2) format(cleanDesc, sizeof(cleanDesc), "Tagihan Layanan %s", gFactions[fid][fdTag]);

    if (!CallLocalFunction("Billing_CreateInvoice", "iiisis", playerid, targetid, amount, method, totalMins, cleanDesc))
    {
        FactionSvc_Feedback(playerid, false, "Kasir Tagihan", "Gagal membuat tagihan billing.");
        return false;
    }

    new custName[MAX_PLAYER_NAME + 1], logSum[144];
    Player_GetRpName(targetid, custName, sizeof(custName));
    gFactionPlayer[playerid][fpShiftActionCount]++;
    format(logSum, sizeof(logSum), "Kirim billing $%d (%s, batas %dh %dj %dm) ke %s [ID %d]",
        amount, method, dDays, dHours, dMins, custName, targetid);
    FactionCore_LogDutyActivity(fid, playerid, "service", logSum, amount);
    FactionSvc_Feedback(playerid, true, "Kasir Tagihan", "Tagihan billing berhasil dikirim ke pelanggan.");
    return true;
}

public OnFactionServiceBillPaid(charId, playerid, ok, extraArg)
{
    #pragma unused charId
    if (playerid == INVALID_PLAYER_ID || !IsPlayerConnected(playerid) || gFactionPlayer[playerid][fpSessionSeq] != extraArg) return 1;
    gFactionPlayer[playerid][fpTxBusy] = false;
    new providerPid = gFactionPlayer[playerid][fpPendTargetPid];
    new providerCharId = gFactionPlayer[playerid][fpPendTargetCharId];
    new amount = gFactionPlayer[playerid][fpPendAmount];
    new fid = gFactionPlayer[playerid][fpPendExtraId];

    if (ok != 1)
    {
        if (providerPid >= 0 && providerPid < MAX_PLAYERS && IsPlayerConnected(providerPid) && gPlayer[providerPid][pCharId] == providerCharId)
        {
            FactionSvc_Feedback(providerPid, false, "Tagihan Layanan", "Pembayaran ditolak karena saldo pelanggan tidak cukup.");
        }
        return 1;
    }

    new custName[MAX_PLAYER_NAME + 1], fTag[24], msg[144];
    Player_GetRpName(playerid, custName, sizeof(custName));
    if (fid >= 1 && fid <= FACTION_MAX_ID) format(fTag, sizeof(fTag), "%s", gFactions[fid][fdTag]);
    else format(fTag, sizeof(fTag), "Faksi");
    format(msg, sizeof(msg), "Anda membayar tagihan layanan %s sebesar $%d.", fTag, amount);
    Hud_Notify(playerid, "info", "Pembayaran Layanan", msg, 4500);

    if (providerPid >= 0 && providerPid < MAX_PLAYERS && IsPlayerConnected(providerPid) && gPlayer[providerPid][pCharId] == providerCharId)
    {
        Econ_Credit(providerPid, ECON_WALLET_CASH, amount, "fac_earn", gFactions[fid][fdTag], "Pendapatan Layanan Faksi", "OnFactionServiceEarnDone", gFactionPlayer[providerPid][fpSessionSeq]);
        new logSum[144];
        format(logSum, sizeof(logSum), "Tagihan layanan %s lunas: %s membayar $%d", gFactions[fid][fdTag], custName, amount);
        gFactionPlayer[providerPid][fpShiftActionCount]++;
        FactionCore_LogDutyActivity(fid, providerPid, "service", logSum, 0);
        format(msg, sizeof(msg), "Pembayaran $%d dari %s diterima! Dana masuk ke tunai Anda.", amount, custName);
        FactionSvc_Feedback(providerPid, true, "Pembayaran Diterima", msg);
        if (gPlayer[providerPid][pFactionUiOpen]) Faction_SendUiState(providerPid);
    }
    return 1;
}

public OnFactionServiceEarnDone(charId, playerid, ok, extraArg)
{
    #pragma unused charId, ok, extraArg
    if (playerid != INVALID_PLAYER_ID && IsPlayerConnected(playerid) && gPlayer[playerid][pFactionUiOpen])
    {
        Faction_SendUiState(playerid);
    }
    return 1;
}

// =========================================================================
// 7. ORDER WARGA: /gojek & /taksi + Radio Faksi /r
// =========================================================================
CMD:gojek(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pKnockedDown]) return 1;
    new note[96];
    if (params[0] == '\0') format(note, sizeof(note), "Jemput di lokasi saya saat ini");
    else Econ_SanitizeText(params, note, sizeof(note));

    new oid = FactionCore_AddGojekOrder(playerid, note);
    new pName[MAX_PLAYER_NAME + 1], alert[192];
    Player_GetRpName(playerid, pName, sizeof(pName));
    format(alert, sizeof(alert), "[ORDER GOJEK #%d · %s]: %s (Buka /faksi untuk Terima & GPS)", oid, pName, note);

    new drivers = Faction_CountOnline(FACTION_GOJEK, true);
    Faction_Broadcast(FACTION_GOJEK, "success", "Order Gojek Masuk", alert, true, true);
    if (drivers > 0)
    {
        Hud_Notify(playerid, "success", "Gojek Dipesan", "Order Gojek Anda dikirim ke driver ON DUTY! Mohon tunggu di lokasi.", 4500);
    }
    else
    {
        Hud_Notify(playerid, "info", "Gojek Tercatat", "Order Anda masuk antrean (belum ada driver Gojek ON DUTY saat ini).", 4800);
    }
    return 1;
}

CMD:taksi(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pKnockedDown]) return 1;
    new note[96];
    if (params[0] == '\0') format(note, sizeof(note), "Butuh penjemputan taksi di lokasi saya");
    else Econ_SanitizeText(params, note, sizeof(note));

    new oid = FactionCore_AddTransOrder(playerid, note);
    new pName[MAX_PLAYER_NAME + 1], alert[192];
    Player_GetRpName(playerid, pName, sizeof(pName));
    format(alert, sizeof(alert), "[DISPATCH TAKSI #%d · %s]: %s (Buka /faksi untuk Ambil & GPS)", oid, pName, note);

    new drivers = Faction_CountOnline(FACTION_TRANS, true);
    Faction_Broadcast(FACTION_TRANS, "info", "Order Taksi Trans Masuk", alert, true, true);
    if (drivers > 0)
    {
        Hud_Notify(playerid, "success", "Taksi Dipesan", "Pesanan Taksi Trans Anda diteruskan ke armada ON DUTY!", 4500);
    }
    else
    {
        Hud_Notify(playerid, "info", "Taksi Tercatat", "Pesanan masuk papan dispatch (belum ada armada Trans ON DUTY saat ini).", 4800);
    }
    return 1;
}
alias:taksi("taxi", "trans")

CMD:r(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn]) return 1;
    new fid = gPlayer[playerid][pFactionId];
    if (fid < 1 || fid > FACTION_MAX_ID || !gFactions[fid][fdActive])
    {
        Hud_Notify(playerid, "warning", "Radio Faksi", "Anda tidak tergabung dalam faksi mana pun.", 3600);
        return 1;
    }
    if (gAdminState[playerid][asMuted])
    {
        Hud_Notify(playerid, "error", "Radio Faksi", "Anda sedang di-mute dan tidak dapat mengirim pesan radio.", 3600);
        return 1;
    }
    if (params[0] == '\0')
    {
        Hud_Notify(playerid, "info", "Penggunaan", "/r [pesan radio faksi]", 3200);
        return 1;
    }

    new pName[MAX_PLAYER_NAME + 1], rName[32], cleanMsg[112], radioText[192], radioTitle[48];
    Player_GetRpName(playerid, pName, sizeof(pName));
    Faction_GetRankName(fid, gPlayer[playerid][pFactionRank], rName, sizeof(rName));
    Econ_SanitizeText(params, cleanMsg, sizeof(cleanMsg));
    format(radioTitle, sizeof(radioTitle), "Radio %s", gFactions[fid][fdTag]);
    format(radioText, sizeof(radioText), "[%s] %s: %s", rName, pName, cleanMsg);
    Faction_Broadcast(fid, "info", radioTitle, radioText, false, false);
    return 1;
}
alias:r("radio", "fr")
