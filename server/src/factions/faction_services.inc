#if defined _SRC_FACTIONS_SERVICES_INC
    #endinput
#endif
#define _SRC_FACTIONS_SERVICES_INC

// Layanan & Mekanik RP Faksi Inti:
//   - SAPD: /borgol, /geledah, /tilang, /penjara (waktu DB!), /bebaskan, /buatsim, /mdc, /911
//   - EMS: /revive (pulihkan knockdown M1 + bonus $250), /obati, /buatbpjs
//   - Bengkel/Mekanik: /repair, /repaint, /belikomponen (Toko Komponen $50/pcs)
//   - Pemerintah: /buatizinburu (atau beli mandiri bila Gov off-duty), /buatktp
//   - Radio Faksi /r

forward OnFactionTilangPaid(charId, playerid, ok, extraArg);
forward OnFactionCompBuyDone(charId, playerid, ok, extraArg);
forward OnFactionHuntLicPaid(charId, playerid, ok, extraArg);
forward OnFactionEmsBonusDone(charId, playerid, ok, extraArg);
forward OnFactionMdcLoaded(officerid, targetid, seq);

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
        new q[160];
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

static stock bool:FactionSvc_AreNearby(p1, p2, Float:dist = 4.0)
{
    if (p1 == p2 || !IsPlayerConnected(p1) || !IsPlayerConnected(p2)) return false;
    if (GetPlayerInterior(p1) != GetPlayerInterior(p2) || GetPlayerVirtualWorld(p1) != GetPlayerVirtualWorld(p2)) return false;
    new Float:x, Float:y, Float:z;
    GetPlayerPos(p2, x, y, z);
    return bool:IsPlayerInRangeOfPoint(p1, dist, x, y, z);
}

// =========================================================================
// SAPD: /borgol, /geledah, /tilang, /penjara, /bebaskan, /buatsim, /mdc, /911
// =========================================================================
CMD:borgol(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pKnockedDown]) return 1;
    if (gPlayer[playerid][pFactionId] != FACTION_SAPD || !gFactionPlayer[playerid][fpDuty])
    {
        Hud_Notify(playerid, "error", "SAPD", "Perintah /borgol khusus anggota SAPD yang sedang ON DUTY.", 3800);
        return 1;
    }
    new targetid;
    if (sscanf(params, "u", targetid) || !IsPlayerConnected(targetid) || !gPlayer[targetid][pLoggedIn])
    {
        Hud_Notify(playerid, "info", "Penggunaan", "/borgol [id/nama]", 3500);
        return 1;
    }
    if (!FactionSvc_AreNearby(playerid, targetid, 3.8))
    {
        Hud_Notify(playerid, "warning", "SAPD", "Target terlalu jauh (maksimal 3,8 meter).", 3600);
        return 1;
    }

    gFactionPlayer[targetid][fpCuffed] = !gFactionPlayer[targetid][fpCuffed];
    new tName[MAX_PLAYER_NAME + 1], msg[128];
    Player_GetRpName(targetid, tName, sizeof(tName));
    if (gFactionPlayer[targetid][fpCuffed])
    {
        SetPlayerSpecialAction(targetid, SPECIAL_ACTION_CUFFED);
        TogglePlayerControllable(targetid, false);
        format(msg, sizeof(msg), "Anda memborgol %s.", tName);
        Hud_Notify(playerid, "success", "SAPD · Borgol", msg, 4000);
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
        Hud_Notify(playerid, "info", "SAPD · Borgol", msg, 3800);
        Hud_Notify(targetid, "info", "Borgol Dilepas", "Borgol Anda telah dilepas oleh petugas SAPD.", 4000);
    }
    return 1;
}
alias:borgol("cuff")

CMD:geledah(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pKnockedDown]) return 1;
    if (gPlayer[playerid][pFactionId] != FACTION_SAPD || !gFactionPlayer[playerid][fpDuty])
    {
        Hud_Notify(playerid, "error", "SAPD", "Perintah /geledah khusus SAPD ON DUTY.", 3800);
        return 1;
    }
    new targetid;
    if (sscanf(params, "u", targetid) || !IsPlayerConnected(targetid) || !gPlayer[targetid][pLoggedIn])
    {
        Hud_Notify(playerid, "info", "Penggunaan", "/geledah [id/nama]", 3500);
        return 1;
    }
    if (!FactionSvc_AreNearby(playerid, targetid, 3.8))
    {
        Hud_Notify(playerid, "warning", "SAPD", "Dekati target (<= 3,8m) untuk melakukan penggeledahan.", 3600);
        return 1;
    }

    new illegalCnt = Inv_CountItem(targetid, FACTION_ITEM_KANABIS_RAW)
        + Inv_CountItem(targetid, FACTION_ITEM_KANABIS_PACK)
        + Inv_CountItem(targetid, FACTION_ITEM_URANIUM_RAW)
        + Inv_CountItem(targetid, FACTION_ITEM_URANIUM_PACK);
    new tName[MAX_PLAYER_NAME + 1], msg[192];
    Player_GetRpName(targetid, tName, sizeof(tName));
    format(msg, sizeof(msg), "Geledah %s: Barang Ilegal=%dx | Tunai=$%d | Wanted=%d | KTP=%s | SIM=%s",
        tName, illegalCnt, gPlayer[targetid][pCash], gPlayer[targetid][pWantedLevel],
        gPlayer[targetid][pHasKtp] ? "Ada" : "Tidak", gPlayer[targetid][pHasSim] ? "Ada" : "Tidak");
    Hud_Notify(playerid, illegalCnt > 0 ? "warning" : "info", "Hasil Geledah SAPD", msg, 6500);
    Hud_Notify(targetid, "info", "Penggeledahan", "Petugas SAPD sedang memeriksa barang bawaan Anda.", 3800);
    return 1;
}
alias:geledah("frisk")

CMD:tilang(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pKnockedDown]) return 1;
    if (gPlayer[playerid][pFactionId] != FACTION_SAPD || !gFactionPlayer[playerid][fpDuty])
    {
        Hud_Notify(playerid, "error", "SAPD", "Perintah /tilang khusus SAPD ON DUTY.", 3800);
        return 1;
    }
    new targetid, fine, reason[96];
    if (sscanf(params, "uds[96]", targetid, fine, reason) || !IsPlayerConnected(targetid) || !gPlayer[targetid][pLoggedIn])
    {
        Hud_Notify(playerid, "info", "Penggunaan", "/tilang [id/nama] [nominal $50-$25000] [alasan]", 4200);
        return 1;
    }
    if (!FactionSvc_AreNearby(playerid, targetid, 5.0))
    {
        Hud_Notify(playerid, "warning", "SAPD", "Target terlalu jauh (maksimal 5 meter).", 3600);
        return 1;
    }
    if (fine < 50 || fine > 25000)
    {
        Hud_Notify(playerid, "warning", "SAPD", "Nominal tilang harus antara $50 hingga $25.000.", 3800);
        return 1;
    }

    new E_ECON_WALLET:w = (gPlayer[targetid][pCash] >= fine) ? ECON_WALLET_CASH : ECON_WALLET_BANK;
    if (w == ECON_WALLET_BANK && gPlayer[targetid][pBank] < fine)
    {
        Hud_Notify(playerid, "warning", "SAPD", "Target tidak memiliki saldo Tunai maupun Bank yang cukup untuk denda ini.", 4200);
        return 1;
    }

    gFactionPlayer[targetid][fpPendAmount] = fine;
    gFactionPlayer[targetid][fpPendTargetPid] = playerid;
    FactionSvc_LogCriminalRecord(targetid, playerid, reason, fine, 0);

    if (!Econ_Charge(targetid, w, fine, "sapd_fine", "SAPD Kota Impian", reason, "OnFactionTilangPaid", fine))
    {
        Hud_Notify(playerid, "error", "SAPD", "Transaksi tilang gagal dimulai (target sedang bertransaksi).", 4000);
        return 1;
    }
    Hud_Notify(playerid, "info", "Tilang SAPD", "Surat tilang dikirim dan sedang diproses...", 3500);
    return 1;
}

public OnFactionTilangPaid(charId, playerid, ok, extraArg)
{
    #pragma unused charId
    if (ok != 1) return 1;
    gFactions[FACTION_SAPD][fdVaultBalance] += extraArg;
    if (Db_IsConnected())
    {
        new q[160];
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
        }
    }
    return 1;
}

CMD:penjara(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pKnockedDown]) return 1;
    if (gPlayer[playerid][pFactionId] != FACTION_SAPD || !gFactionPlayer[playerid][fpDuty])
    {
        Hud_Notify(playerid, "error", "SAPD", "Perintah /penjara khusus SAPD ON DUTY.", 3800);
        return 1;
    }
    new targetid, mins, reason[96];
    if (sscanf(params, "uds[96]", targetid, mins, reason) || !IsPlayerConnected(targetid) || !gPlayer[targetid][pLoggedIn])
    {
        Hud_Notify(playerid, "info", "Penggunaan", "/penjara [id/nama] [menit 1-60] [alasan]", 4200);
        return 1;
    }
    if (!FactionSvc_AreNearby(playerid, targetid, 5.0))
    {
        Hud_Notify(playerid, "warning", "SAPD", "Target terlalu jauh (maksimal 5 meter).", 3600);
        return 1;
    }
    if (mins < 1 || mins > 60)
    {
        Hud_Notify(playerid, "warning", "SAPD", "Durasi penjara IC antara 1 hingga 60 menit.", 3800);
        return 1;
    }
    new bool:nearPolda = IsPlayerInRangeOfPoint(playerid, 35.0, gFactions[FACTION_SAPD][fdDutyX], gFactions[FACTION_SAPD][fdDutyY], gFactions[FACTION_SAPD][fdDutyZ]);
    new bool:nearFed = IsPlayerInRangeOfPoint(playerid, 35.0, FACTION_FEDERAL_RELEASE_X, FACTION_FEDERAL_RELEASE_Y, FACTION_FEDERAL_RELEASE_Z);
    if (!nearPolda && !nearFed)
    {
        Hud_Notify(playerid, "warning", "SAPD", "Bawa tersangka ke area Polda atau Penjara Federal terlebih dahulu.", 4200);
        return 1;
    }

    new cleanReason[128];
    Econ_SanitizeText(reason, cleanReason, sizeof(cleanReason));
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

    new tName[MAX_PLAYER_NAME + 1], bMsg[160];
    Player_GetRpName(targetid, tName, sizeof(tName));
    format(bMsg, sizeof(bMsg), "%s ditahan di Penjara Federal selama %d menit (%s).", tName, mins, cleanReason);
    Faction_Broadcast(FACTION_SAPD, "info", "Penjara Federal", bMsg, false, false);
    Hud_Notify(targetid, "danger", "Penjara Federal", bMsg, 6000);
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
    FactionSvc_ReleaseIcJail(targetid, false);
    Hud_Notify(playerid, "success", "Penjara Federal", "Tahanan berhasil dibebaskan dari Penjara Federal.", 4000);
    return 1;
}
alias:bebaskan("release")

CMD:buatsim(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pKnockedDown]) return 1;
    if (gPlayer[playerid][pFactionId] != FACTION_SAPD || !gFactionPlayer[playerid][fpDuty])
    {
        Hud_Notify(playerid, "error", "SAPD", "Pembuatan SIM resmi khusus SAPD ON DUTY.", 3800);
        return 1;
    }
    new targetid;
    if (sscanf(params, "u", targetid) || !IsPlayerConnected(targetid) || !gPlayer[targetid][pLoggedIn])
    {
        Hud_Notify(playerid, "info", "Penggunaan", "/buatsim [id/nama]", 3500);
        return 1;
    }
    if (!FactionSvc_AreNearby(playerid, targetid, 4.5))
    {
        Hud_Notify(playerid, "warning", "SAPD", "Warga harus berada dekat Anda (<= 4,5m).", 3600);
        return 1;
    }
    gPlayer[targetid][pHasSim] = true;
    if (Db_IsConnected() && gPlayer[targetid][pCharId] > 0)
    {
        new q[128];
        mysql_format(gDbHandle, q, sizeof(q), "UPDATE characters SET has_sim=1 WHERE id=%d", gPlayer[targetid][pCharId]);
        mysql_tquery(gDbHandle, q);
    }
    Hud_Notify(playerid, "success", "SAPD · SIM", "SIM resmi Kota Impian berhasil diterbitkan untuk warga tersebut.", 4200);
    Hud_Notify(targetid, "success", "SIM Terbit", "Petugas SAPD telah menerbitkan SIM resmi Kota Impian untuk Anda!", 4800);
    return 1;
}

CMD:mdc(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn]) return 1;
    if (gPlayer[playerid][pFactionId] != FACTION_SAPD || !gFactionPlayer[playerid][fpDuty])
    {
        Hud_Notify(playerid, "error", "MDC SAPD", "Akses MDC khusus petugas SAPD ON DUTY.", 3800);
        return 1;
    }
    new targetid;
    if (sscanf(params, "u", targetid) || !IsPlayerConnected(targetid) || !gPlayer[targetid][pLoggedIn] || gPlayer[targetid][pCharId] <= 0)
    {
        Hud_Notify(playerid, "info", "Penggunaan", "/mdc [id/nama]", 3500);
        return 1;
    }
    if (!Db_IsConnected()) return 1;
    new q[192];
    mysql_format(gDbHandle, q, sizeof(q),
        "SELECT COUNT(*) AS cnt, COALESCE(SUM(fine_amount), 0) AS total_fine FROM criminal_records WHERE char_id=%d",
        gPlayer[targetid][pCharId]);
    mysql_tquery(gDbHandle, q, "OnFactionMdcLoaded", "iii", playerid, targetid, gFactionPlayer[playerid][fpSessionSeq]);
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
    new pName[MAX_PLAYER_NAME + 1], cleanMsg[112], alert[192];
    Player_GetRpName(playerid, pName, sizeof(pName));
    Econ_SanitizeText(params, cleanMsg, sizeof(cleanMsg));
    format(alert, sizeof(alert), "[911 #%d %s]: %s", playerid, pName, cleanMsg);

    new responders = Faction_CountOnline(FACTION_SAPD, true) + Faction_CountOnline(FACTION_EMS, true);
    Faction_Broadcast(FACTION_SAPD, "warning", "Panggilan Darurat 911", alert, true, true);
    Faction_Broadcast(FACTION_EMS, "warning", "Panggilan Darurat 911", alert, true, true);
    if (responders > 0)
    {
        Hud_Notify(playerid, "success", "911 Terkirim", "Laporan darurat Anda telah diteruskan ke petugas SAPD & EMS yang bertugas.", 4500);
    }
    else
    {
        Hud_Notify(playerid, "info", "911 Tercatat", "Laporan darurat dicatat (saat ini belum ada petugas SAPD/EMS on-duty; gunakan Dokter Lokal bila darurat medis).", 5200);
    }
    return 1;
}

// =========================================================================
// EMS: /tolong (alias /emsrevive), /obati, /buatbpjs
// =========================================================================
CMD:tolong(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pKnockedDown]) return 1;
    if (gPlayer[playerid][pFactionId] != FACTION_EMS || !gFactionPlayer[playerid][fpDuty])
    {
        Hud_Notify(playerid, "error", "EMS", "Perintah /tolong khusus tenaga medis EMS ON DUTY.", 3800);
        return 1;
    }
    new targetid;
    if (sscanf(params, "u", targetid) || !IsPlayerConnected(targetid) || !gPlayer[targetid][pLoggedIn])
    {
        Hud_Notify(playerid, "info", "Penggunaan", "/tolong [id/nama]", 3500);
        return 1;
    }
    if (!FactionSvc_AreNearby(playerid, targetid, 4.2))
    {
        Hud_Notify(playerid, "warning", "EMS", "Dekati pasien (<= 4,2m) untuk melakukan resusitasi.", 3600);
        return 1;
    }
    if (!gPlayer[targetid][pKnockedDown])
    {
        Hud_Notify(playerid, "info", "EMS", "Pasien tidak sedang pingsan. Gunakan /obati untuk memulihkan HP.", 3800);
        return 1;
    }

    Needs_SetKnockdown(targetid, false, false);
    gPlayer[targetid][pHealth] = 65.0;
    SetPlayerHealth(targetid, 65.0);
    Needs_Adjust(targetid, 15, 15, -20);

    new tName[MAX_PLAYER_NAME + 1], msg[128];
    Player_GetRpName(targetid, tName, sizeof(tName));
    format(msg, sizeof(msg), "Berhasil menyadarkan %s! Insentif medis $%d sedang dikirim.", tName, FACTION_EMS_REVIVE_BONUS);
    Hud_Notify(playerid, "success", "EMS · Resusitasi", msg, 4500);
    Hud_Notify(targetid, "success", "Pertolongan Medis", "Petugas EMS telah menyadarkan Anda kembali!", 4800);

    Econ_Credit(playerid, ECON_WALLET_BANK, FACTION_EMS_REVIVE_BONUS, "ems_revive", "RS Kota Impian", "Insentif pertolongan darurat EMS", "OnFactionEmsBonusDone", gFactionPlayer[playerid][fpSessionSeq]);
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
    if (gPlayer[playerid][pFactionId] != FACTION_EMS || !gFactionPlayer[playerid][fpDuty])
    {
        Hud_Notify(playerid, "error", "EMS", "Perintah /obati khusus EMS ON DUTY.", 3800);
        return 1;
    }
    new targetid;
    if (sscanf(params, "u", targetid) || !IsPlayerConnected(targetid) || !gPlayer[targetid][pLoggedIn])
    {
        Hud_Notify(playerid, "info", "Penggunaan", "/obati [id/nama]", 3500);
        return 1;
    }
    if (!FactionSvc_AreNearby(playerid, targetid, 4.2))
    {
        Hud_Notify(playerid, "warning", "EMS", "Dekati pasien (<= 4,2m).", 3500);
        return 1;
    }
    gPlayer[targetid][pHealth] = 100.0;
    SetPlayerHealth(targetid, 100.0);
    Needs_Adjust(targetid, 0, 0, -25);
    Hud_Notify(playerid, "success", "EMS · Pengobatan", "Kondisi kesehatan pasien telah dipulihkan penuh (100 HP).", 4000);
    Hud_Notify(targetid, "success", "Perawatan Medis", "Petugas EMS memulihkan kesehatan Anda hingga 100 HP.", 4200);
    return 1;
}

CMD:buatbpjs(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pKnockedDown]) return 1;
    if (gPlayer[playerid][pFactionId] != FACTION_EMS || !gFactionPlayer[playerid][fpDuty])
    {
        Hud_Notify(playerid, "error", "EMS", "Penerbitan kartu BPJS khusus EMS ON DUTY.", 3800);
        return 1;
    }
    new targetid;
    if (sscanf(params, "u", targetid) || !IsPlayerConnected(targetid) || !gPlayer[targetid][pLoggedIn])
    {
        Hud_Notify(playerid, "info", "Penggunaan", "/buatbpjs [id/nama]", 3500);
        return 1;
    }
    if (!FactionSvc_AreNearby(playerid, targetid, 4.5))
    {
        Hud_Notify(playerid, "warning", "EMS", "Warga harus berada dekat Anda (<= 4,5m).", 3500);
        return 1;
    }
    gPlayer[targetid][pHasBpjs] = true;
    if (Db_IsConnected() && gPlayer[targetid][pCharId] > 0)
    {
        new q[128];
        mysql_format(gDbHandle, q, sizeof(q), "UPDATE characters SET has_bpjs=1 WHERE id=%d", gPlayer[targetid][pCharId]);
        mysql_tquery(gDbHandle, q);
    }
    Hud_Notify(playerid, "success", "EMS · BPJS", "Kartu BPJS Kesehatan berhasil diaktifkan untuk pasien.", 4000);
    Hud_Notify(targetid, "success", "BPJS Aktif", "Petugas EMS telah mengaktifkan Kartu BPJS Kesehatan Anda!", 4500);
    return 1;
}

// =========================================================================
// BENGKEL / MEKANIK: /repair, /repaint, /belikomponen
// =========================================================================
static stock bool:FactionSvc_IsInBengkelBay(playerid)
{
    if (GetPlayerInterior(playerid) != 0 || GetPlayerVirtualWorld(playerid) != 0) return false;
    for (new i = 0; i < 6; i++)
    {
        if (IsPlayerInRangeOfPoint(playerid, 6.0, gBengkelBayCoords[i][0], gBengkelBayCoords[i][1], gBengkelBayCoords[i][2]))
        {
            return true;
        }
    }
    return false;
}

CMD:repair(playerid, const params[])
{
    #pragma unused params
    if (!gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pKnockedDown]) return 1;
    if (gPlayer[playerid][pFactionId] != FACTION_BENGKEL || !gFactionPlayer[playerid][fpDuty])
    {
        Hud_Notify(playerid, "error", "Bengkel", "Perintah /repair khusus Mekanik Bengkel yang sedang ON DUTY.", 3800);
        return 1;
    }
    new vid = Veh_FindNearestAny(playerid, 5.0);
    if (vid == INVALID_VEHICLE_ID || !IsValidVehicle(vid))
    {
        Hud_Notify(playerid, "warning", "Bengkel", "Berdirilah dekat kendaraan (<= 5 meter) untuk melakukan perbaikan.", 3800);
        return 1;
    }
    // Di luar bay bengkel butuh 1 Komponen Bengkel; di dalam bay bengkel gratis operasional
    if (!FactionSvc_IsInBengkelBay(playerid))
    {
        new slot = Inv_FindSlotWithItem(playerid, FACTION_ITEM_KOMPONEN, 1);
        if (slot == -1)
        {
            Hud_Notify(playerid, "warning", "Bengkel", "Servis di luar bay Bengkel butuh 1x Komponen Bengkel (beli di /belikomponen).", 4500);
            return 1;
        }
        Inv_JobConsumeItem(playerid, slot, FACTION_ITEM_KOMPONEN, 1, "Servis Bengkel Mekanik", "", 0);
    }

    RepairVehicle(vid);
    SetVehicleHealth(vid, 1000.0);
    if (gVehRuntime[vid][vrActive] && gVehRuntime[vid][vrType] == VEH_TYPE_OWNED)
    {
        Veh_SaveOwnedRuntime(vid, false);
    }
    Hud_Notify(playerid, "success", "Bengkel · Servis", "Mesin & bodi kendaraan berhasil diperbaiki hingga 100%!", 4200);
    return 1;
}

CMD:repaint(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pKnockedDown]) return 1;
    if (gPlayer[playerid][pFactionId] != FACTION_BENGKEL || !gFactionPlayer[playerid][fpDuty])
    {
        Hud_Notify(playerid, "error", "Bengkel", "Perintah /repaint khusus Mekanik Bengkel ON DUTY.", 3800);
        return 1;
    }
    if (!FactionSvc_IsInBengkelBay(playerid))
    {
        Hud_Notify(playerid, "warning", "Bengkel", "Pengecatan kendaraan harus dilakukan di area bay Bengkel Kota.", 4200);
        return 1;
    }
    new c1, c2;
    if (sscanf(params, "dd", c1, c2) || c1 < 0 || c1 > 255 || c2 < 0 || c2 > 255)
    {
        Hud_Notify(playerid, "info", "Penggunaan", "/repaint [warna1 0-255] [warna2 0-255]", 3800);
        return 1;
    }
    new vid = Veh_FindNearestAny(playerid, 5.0);
    if (vid == INVALID_VEHICLE_ID || !IsValidVehicle(vid))
    {
        Hud_Notify(playerid, "warning", "Bengkel", "Tidak ada kendaraan dalam jarak 5 meter.", 3600);
        return 1;
    }
    ChangeVehicleColours(vid, c1, c2);
    if (gVehRuntime[vid][vrActive])
    {
        gVehRuntime[vid][vrColor1] = c1;
        gVehRuntime[vid][vrColor2] = c2;
        if (gVehRuntime[vid][vrType] == VEH_TYPE_OWNED && gVehRuntime[vid][vrDbId] > 0 && Db_IsConnected())
        {
            new q[160];
            mysql_format(gDbHandle, q, sizeof(q),
                "UPDATE vehicles SET color1=%d, color2=%d WHERE id=%d AND sold_at IS NULL",
                c1, c2, gVehRuntime[vid][vrDbId]);
            mysql_tquery(gDbHandle, q);
        }
    }
    Hud_Notify(playerid, "success", "Bengkel · Repaint", "Warna cat kendaraan berhasil diperbarui!", 4000);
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
// PEMERINTAH: /buatizinburu & /buatktp + Radio Faksi /r
// =========================================================================
CMD:buatizinburu(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pKnockedDown]) return 1;

    // Jika Pemerintah ON DUTY -> terbitkan ke warga sekitar; jika tidak ada Pemerintah on-duty -> warga boleh urus mandiri di Balai Kota ($1.000)
    if (gPlayer[playerid][pFactionId] == FACTION_PEMERINTAH && gFactionPlayer[playerid][fpDuty])
    {
        new targetid;
        if (sscanf(params, "u", targetid) || !IsPlayerConnected(targetid) || !gPlayer[targetid][pLoggedIn])
        {
            Hud_Notify(playerid, "info", "Pemerintah", "/buatizinburu [id/nama]", 3500);
            return 1;
        }
        if (!FactionSvc_AreNearby(playerid, targetid, 4.5))
        {
            Hud_Notify(playerid, "warning", "Pemerintah", "Warga harus berada dekat Anda (<= 4,5m).", 3500);
            return 1;
        }
        gPlayer[targetid][pHasHuntLicense] = true;
        if (Db_IsConnected() && gPlayer[targetid][pCharId] > 0)
        {
            new q[128];
            mysql_format(gDbHandle, q, sizeof(q), "UPDATE characters SET has_hunt_license=1 WHERE id=%d", gPlayer[targetid][pCharId]);
            mysql_tquery(gDbHandle, q);
        }
        Hud_Notify(playerid, "success", "Pemerintah", "Izin Berburu resmi berhasil diterbitkan untuk warga tersebut.", 4000);
        Hud_Notify(targetid, "success", "Izin Berburu Aktif", "Pemerintah Kota Impian telah menerbitkan Izin Berburu resmi untuk Anda!", 4500);
        return 1;
    }

    // Layanan mandiri di Balai Kota bila petugas Pemerintah sedang tidak bertugas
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
        new q[128];
        mysql_format(gDbHandle, q, sizeof(q), "UPDATE characters SET has_hunt_license=1 WHERE id=%d", charId);
        mysql_tquery(gDbHandle, q);
    }
    if (playerid != INVALID_PLAYER_ID && IsPlayerConnected(playerid))
    {
        gPlayer[playerid][pHasHuntLicense] = true;
        Hud_Notify(playerid, "success", "Izin Berburu Aktif", "Izin Berburu resmi Kota Impian aktif! Biaya $1.000 telah dipotong.", 4800);
    }
    return 1;
}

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
