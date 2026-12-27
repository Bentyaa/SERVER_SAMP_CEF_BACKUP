#if defined _SRC_INVENTORY_SYSTEM_INC
    #endinput
#endif
#define _SRC_INVENTORY_SYSTEM_INC

// Koordinator Inventory Irisan 2 (M2b):
//   - Operasi atomik inv:use (INV_RS_USE=12), inv:move (INV_RS_MOVE=20),
//     admin /beriitem (INV_RS_ADMIN_GRANT=17), dan /clearinv (INV_RS_CLEAR=9).
//   - Mendelegasikan drop/pickup ke drop_system.inc dan storage ke storage_system.inc.
//   - Penjaga jarak & knockdown untuk storage/warung terbuka.

forward bool:Veh_CanUseRepairKit(playerid);
forward Veh_ApplyRepairKit(playerid);

static stock Inv_EscapeCardJson(const src[], dest[], maxLen)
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

static stock Inv_GetCardFactionLabel(fid, dest[], len)
{
    switch (fid)
    {
        case 1: format(dest, len, "SAPD Kepolisian");
        case 2: format(dest, len, "EMS Rumah Sakit");
        case 3: format(dest, len, "Pemerintah Kota");
        case 4: format(dest, len, "Bengkel Mekanik");
        case 5: format(dest, len, "Pedagang Kota");
        case 6: format(dest, len, "Gojek Kota");
        case 7: format(dest, len, "Trans Taksi");
        default: format(dest, len, "Warga Sipil");
    }
}

stock Inv_ShowNearbyCard(playerid, const json[])
{
    // Tampilkan kartu fisik ke diri sendiri + semua pemain sekitar dalam radius 5.5m
    new Float:px, Float:py, Float:pz;
    GetPlayerPos(playerid, px, py, pz);
    new pInt = GetPlayerInterior(playerid), pVw = GetPlayerVirtualWorld(playerid);
    new shownCount = 0;
    for (new idx = 0; idx < gConnectedCount; idx++)
    {
        new other = gConnectedPlayers[idx];
        if (!IsPlayerConnected(other) || !gPlayer[other][pLoggedIn]) continue;
        if (other == playerid)
        {
            Hud_ShowIdCard(playerid, json);
            continue;
        }
        if (GetPlayerInterior(other) != pInt || GetPlayerVirtualWorld(other) != pVw) continue;
        if (IsPlayerInRangeOfPoint(other, 5.5, px, py, pz))
        {
            Hud_ShowIdCard(other, json);
            shownCount++;
        }
    }

    return shownCount;
}

static stock bool:Inv_ShowIdentityCard(playerid, itemId, bool:fromHotbar)
{
    new kind[12], title[48], issuer[48], statusTxt[32], meAction[96], badgeNo[32];
    new charId = gPlayer[playerid][pCharId];
    switch (itemId)
    {
        case INV_ITEM_CARD_KTP:
        {
            format(kind, sizeof(kind), "ktp");
            format(title, sizeof(title), "KARTU TANDA PENDUDUK");
            format(issuer, sizeof(issuer), "PEMERINTAH KOTA IMPIAN");
            format(statusTxt, sizeof(statusTxt), gPlayer[playerid][pHasKtp] ? "RESMI · AKTIF" : "TERDATA");
            format(badgeNo, sizeof(badgeNo), "3271-%06d-KI", charId);
            format(meAction, sizeof(meAction), "memperlihatkan Kartu Tanda Penduduk (KTP) kepada sekitar");
        }
        case INV_ITEM_CARD_SIM:
        {
            format(kind, sizeof(kind), "sim");
            format(title, sizeof(title), "SURAT IZIN MENGEMUDI");
            format(issuer, sizeof(issuer), "KEPOLISIAN SAPD KOTA IMPIAN");
            format(statusTxt, sizeof(statusTxt), gPlayer[playerid][pHasSim] ? "GOLONGAN A & C · AKTIF" : "TERDATA");
            format(badgeNo, sizeof(badgeNo), "SIM-%06d-PD", charId);
            format(meAction, sizeof(meAction), "memperlihatkan Surat Izin Mengemudi (SIM) kepada sekitar");
        }
        case INV_ITEM_CARD_BPJS:
        {
            format(kind, sizeof(kind), "bpjs");
            format(title, sizeof(title), "KARTU KESEHATAN BPJS");
            format(issuer, sizeof(issuer), "RUMAH SAKIT EMS KOTA IMPIAN");
            format(statusTxt, sizeof(statusTxt), gPlayer[playerid][pHasBpjs] ? "JAMINAN AKTIF" : "TERDATA");
            format(badgeNo, sizeof(badgeNo), "BPJS-%06d-RS", charId);
            format(meAction, sizeof(meAction), "memperlihatkan Kartu Kesehatan (BPJS) kepada sekitar");
        }
        case INV_ITEM_CARD_HUNT:
        {
            format(kind, sizeof(kind), "hunt");
            format(title, sizeof(title), "KARTU LISENSI BERBURU");
            format(issuer, sizeof(issuer), "BALAI KOTA IMPIAN");
            format(statusTxt, sizeof(statusTxt), gPlayer[playerid][pHasHuntLicense] ? "IZIN LEGAL · AKTIF" : "TERDATA");
            format(badgeNo, sizeof(badgeNo), "HUNT-%06d-GV", charId);
            format(meAction, sizeof(meAction), "memperlihatkan Kartu Lisensi Berburu kepada sekitar");
        }
        default: return false;
    }

    new rpName[MAX_PLAYER_NAME + 1], facLabel[32], phoneBuf[16];
    new escName[48], escDob[24], escOrigin[64], escPhone[24], escFac[40];
    Player_GetRpName(playerid, rpName, sizeof(rpName));
    Inv_GetCardFactionLabel(gPlayer[playerid][pFactionId], facLabel, sizeof(facLabel));
    if (gPlayer[playerid][pPhoneNumber][0] != '\0') format(phoneBuf, sizeof(phoneBuf), "%s", gPlayer[playerid][pPhoneNumber]);
    else format(phoneBuf, sizeof(phoneBuf), "-");
    Inv_EscapeCardJson(rpName, escName, sizeof(escName));
    Inv_EscapeCardJson(gPlayer[playerid][pBirthdate], escDob, sizeof(escDob));
    Inv_EscapeCardJson(gPlayer[playerid][pOrigin], escOrigin, sizeof(escOrigin));
    Inv_EscapeCardJson(phoneBuf, escPhone, sizeof(escPhone));
    Inv_EscapeCardJson(facLabel, escFac, sizeof(escFac));

    new json[512];
    format(json, sizeof(json),
        "{\"kind\":\"%s\",\"title\":\"%s\",\"issuer\":\"%s\",\"holder\":\"%s\",\"badgeNo\":\"%s\"," \
        "\"dob\":\"%s\",\"gender\":\"%s\",\"origin\":\"%s\",\"phone\":\"%s\",\"faction\":\"%s\",\"status\":\"%s\"}",
        kind, title, issuer, escName, badgeNo,
        escDob, (gPlayer[playerid][pGender] == 2) ? "Perempuan" : "Laki-laki",
        escOrigin, escPhone, escFac, statusTxt);

    if (GetPlayerState(playerid) == PLAYER_STATE_ONFOOT)
    {
        ApplyAnimation(playerid, "GANGS", "prtial_gngtlkA", 4.1, false, false, false, false, 1800, SYNC_ALL);
    }
    CallLocalFunction("RpChat_ShowBubblePublic", "iss", playerid, "me", meAction);

    new shownCount = Inv_ShowNearbyCard(playerid, json);
    new fb[112];
    if (shownCount > 0)
    {
        format(fb, sizeof(fb), "Memperlihatkan %s kepada Anda & %d warga di sekitar.", gItemCatalog[itemId][eItemName], shownCount);
    }
    else
    {
        format(fb, sizeof(fb), "Melihat & memperlihatkan %s Anda.", gItemCatalog[itemId][eItemName]);
    }
    if (!fromHotbar) Inv_SendFeedback(playerid, true, fb);
    else Hud_SendToast(playerid, "info", "Kartu Identitas", fb, 3500);
    return true;
}

stock Econ_GiveCash(playerid, targetid, amount)
{
    if (Inv_IsTxBusy(playerid) || Inv_IsTxBusy(targetid) || !Econ_DbIsConnected()
        || playerid == targetid || amount <= 0 || amount > ECON_MAX_TX_AMOUNT) return 0;
    new a = gPlayer[playerid][pCharId], b = gPlayer[targetid][pCharId], MySQL:tx = Econ_GetTxHandle(), q[160];
    mysql_format(tx, q, sizeof(q), "ROLLBACK;CALL Econ_GiveCash(%d,%d,%d,@ok);SELECT @ok AS ok;", a,b,amount);
    gInvPlayer[playerid][invTxBusy] = true;
    gInvPlayer[targetid][invTxBusy] = true;
    mysql_tquery(tx,q,"OnCashGiven","iiii", a,b,amount,Econ_TxTrackStart());
    return 1;
}

forward OnCashGiven(a,b,amount,tick);
public OnCashGiven(a,b,amount,tick)
{
    Econ_TxTrackEnd("OnCashGiven",tick);
    new ok;
    if (Econ_AssertResultSet("OnCashGiven",3)) cache_get_value_name_int(0,"ok",ok);
    for (new i=0; i<2; i++)
    {
        new pid = Econ_FindOnlineByCharId(i ? b : a);
        if (pid == INVALID_PLAYER_ID) continue;
        gInvPlayer[pid][invTxBusy] = false;
        Inv_LoadFromDb(pid);
        new msg[96];
        if (!ok) format(msg,sizeof(msg),"Transfer gagal. Periksa saldo dan ruang tas penerima.");
        else format(msg,sizeof(msg),"%s uang tunai $%d.", i ? "Menerima" : "Memberikan", amount);
        Hud_Notify(pid, ok ? "success" : "error", "Uang Tunai", msg, 3600);
    }
    return 1;
}

CMD:give_cash(playerid, const params[])
{
    new targetid, amount;
    if (!gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pKnockedDown]) return 1;
    if (sscanf(params, "dd",targetid,amount) || targetid < 0 || targetid >= MAX_PLAYERS || !IsPlayerConnected(targetid)
        || !gPlayer[targetid][pLoggedIn] || GetPlayerInterior(playerid)!=GetPlayerInterior(targetid)
        || GetPlayerVirtualWorld(playerid)!=GetPlayerVirtualWorld(targetid))
        return Hud_Notify(playerid, "warning", "Uang Tunai", "/give_cash [ID pemain dekat] [jumlah]", 3600);
    new Float:x,Float:y,Float:z;
    GetPlayerPos(targetid,x,y,z);
    if (!IsPlayerInRangeOfPoint(playerid,4.5,x,y,z) || !Econ_GiveCash(playerid,targetid,amount))
        Hud_Notify(playerid, "warning", "Uang Tunai", "Cek jarak, jumlah dan transaksi aktif.", 3600);
    return 1;
}

forward OnCefInvGiveCash(playerid, browserid, targetid, targetCharId, amount);
public OnCefInvGiveCash(playerid, browserid, targetid, targetCharId, amount)
{
    if (browserid != BROWSER_ID_INVENTORY || !gPlayer[playerid][pLoggedIn] || !gPlayer[playerid][pInvOpen]) return 1;
    if (gPlayer[playerid][pKnockedDown])
    {
        Inv_SendFeedback(playerid, false, "Tidak dapat memberikan uang saat sedang pingsan.");
        return 1;
    }
    if (targetid < 0 || targetid >= MAX_PLAYERS || targetid == playerid || !IsPlayerConnected(targetid)
        || !gPlayer[targetid][pLoggedIn] || gPlayer[targetid][pCharId] != targetCharId)
    {
        Inv_SendFeedback(playerid, false, "Pemain tujuan tidak ditemukan atau sudah keluar.");
        return 1;
    }
    if (GetPlayerInterior(playerid) != GetPlayerInterior(targetid) || GetPlayerVirtualWorld(playerid) != GetPlayerVirtualWorld(targetid))
    {
        Inv_SendFeedback(playerid, false, "Pemain tujuan terlalu jauh.");
        return 1;
    }
    new Float:tx, Float:ty, Float:tz;
    GetPlayerPos(targetid, tx, ty, tz);
    if (!IsPlayerInRangeOfPoint(playerid, 4.5, tx, ty, tz))
    {
        Inv_SendFeedback(playerid, false, "Pemain tujuan terlalu jauh (maksimal 4,5 meter).");
        return 1;
    }
    if (amount <= 0 || amount > gPlayer[playerid][pCash] || amount > ECON_MAX_TX_AMOUNT)
    {
        Inv_SendFeedback(playerid, false, "Nominal uang tunai tidak valid atau melebihi saldo cash Anda.");
        return 1;
    }

    if (!Econ_GiveCash(playerid,targetid,amount)) Inv_SendFeedback(playerid,false,"Transaksi sedang sibuk.");
    return 1;
}

forward OnCefInvUiReady(playerid, browserid);
public OnCefInvUiReady(playerid, browserid)
{
    if (browserid != BROWSER_ID_INVENTORY || !gPlayer[playerid][pLoggedIn])
    {
        return 1;
    }
    new rpName[MAX_PLAYER_NAME + 1];
    Player_GetRpName(playerid, rpName, sizeof(rpName));
    CEF_EmitEvent(playerid, BROWSER_ID_INVENTORY, "inv:player_meta", CEF_STR(rpName), CEF_INT(playerid));

    Inv_SendCatalogToCef(playerid);
    Inv_SyncToCef(playerid);
    if (gInvPlayer[playerid][invLockerId]) return Locker_Check(playerid);
    Drop_SendNearbyToCef(playerid);
    Inv_SendNearbyPlayersToCef(playerid);

    if (gInvPlayer[playerid][invOpenStorageId] > 0)
    {
        Storage_BroadcastRefresh(gInvPlayer[playerid][invOpenStorageId]);
    }
    return 1;
}

// =========================================================================
// Pakai Item Atomik (`inv:use` & Hotbar 1-5 — INV_RS_USE = 12)
// =========================================================================
public Inv_UseSlot(playerid, slot, bool:fromHotbar)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS || !IsPlayerConnected(playerid)
        || !gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pCharId] <= 0)
    {
        return 0;
    }
    if (fromHotbar && (slot < 0 || slot >= 5))
    {
        return 0;
    }
    if (slot < 0 || slot >= INV_MAX_SLOTS)
    {
        if (!fromHotbar) Inv_SendFeedback(playerid, false, "Slot tidak valid.");
        return 0;
    }
    if (gPlayer[playerid][pKnockedDown])
    {
        if (!fromHotbar) Inv_SendFeedback(playerid, false, "Tidak dapat menggunakan item saat pingsan.");
        else Hud_Notify(playerid, "error", "Hotbar", "Tidak dapat menggunakan item saat pingsan.", 3200);
        return 0;
    }
    if (fromHotbar && (GetPlayerState(playerid) == PLAYER_STATE_SPECTATING || gAdminState[playerid][pAdminNoClip]))
    {
        return 0;
    }
    if (Inv_IsTxBusy(playerid))
    {
        if (!fromHotbar) Inv_SendFeedback(playerid, false, "Tunggu transaksi sebelumnya selesai.");
        return 0;
    }
    if (!Econ_DbIsConnected())
    {
        if (!fromHotbar) Inv_SendFeedback(playerid, false, "Koneksi database transaksi sedang tidak aktif.");
        return 0;
    }

    new nowTick = GetTickCount();
    if (nowTick - gInvPlayer[playerid][invLastUseTick] < INV_USE_COOLDOWN_MS)
    {
        return 0;
    }

    new itemId = gPlayerInv[playerid][slot][invItemId];
    if (itemId == INV_ITEM_CASH) return Inv_SendFeedback(playerid, false, "Gunakan Give untuk menyerahkan uang tunai.");
    new qty = gPlayerInv[playerid][slot][invQty];
    if (itemId <= 0 || itemId >= INV_MAX_CATALOG || !gItemCatalog[itemId][eItemExists] || qty <= 0)
    {
        // Slot hotbar kosong diabaikan hening agar tidak membanjiri notif saat menekan angka 1-5
        if (!fromHotbar)
        {
            Inv_SendFeedback(playerid, false, "Slot kosong atau item tidak valid.");
            Inv_LoadFromDb(playerid);
        }
        return 0;
    }
    if (fromHotbar && gPlayer[playerid][pHudOpen])
    {
        Inv_SyncHotbarToHud(playerid);
        CEF_EmitEvent(playerid, BROWSER_ID_HUD, "hud:hotbarPulse", CEF_INT(slot + 1));
    }

    // Item kartu identitas fisik (#22..#25): TIDAK dikonsumsi! Perlihatkan ke diri sendiri & sekitar 5.5m
    if (itemId >= INV_ITEM_CARD_KTP && itemId <= INV_ITEM_CARD_HUNT)
    {
        gInvPlayer[playerid][invLastUseTick] = nowTick;
        return Inv_ShowIdentityCard(playerid, itemId, fromHotbar) ? 1 : 0;
    }

    // Item #8 (`repair_kit` — Kotak Perkakas) & Item #27 (`jerigen_bensin` — Jerigen Bensin)
    new bool:isRepairKit = !strcmp(gItemCatalog[itemId][eItemCode], "repair_kit", true);
    new bool:isJerrycan = (itemId == INV_ITEM_JERIGEN_BENSIN || !strcmp(gItemCatalog[itemId][eItemCode], "jerigen_bensin", true));
    if (ProgressBar_IsActive(playerid))
    {
        if (!fromHotbar) Inv_SendFeedback(playerid, false, "Tunggu aktivitas sebelumnya selesai terlebih dahulu.");
        else Hud_Notify(playerid, "warning", "Aktivitas", "Tunggu proses sebelumnya selesai.", 2400);
        return 0;
    }
    if (isRepairKit)
    {
        if (!Veh_CanUseRepairKit(playerid))
        {
            if (!fromHotbar) Inv_SendFeedback(playerid, false, "Berdirilah dekat kendaraan yang rusak (<= 4m) untuk memakai Kotak Perkakas.");
            return 0;
        }
    }
    else if (isJerrycan)
    {
        if (!CallLocalFunction("Veh_CanUseJerrycan", "i", playerid))
        {
            if (!fromHotbar) Inv_SendFeedback(playerid, false, "Berdirilah dekat kendaraan bermesin mati yang membutuhkan BBM (<= 4.5m).");
            else Hud_Notify(playerid, "warning", "Jerigen Bensin", "Berdirilah dekat kendaraan bermesin mati yang membutuhkan BBM (<= 4.5m).", 3400);
            return 0;
        }
    }
    else if (gItemCatalog[itemId][eItemHeal] <= 0.0 && gItemCatalog[itemId][eItemArmour] <= 0.0
        && gItemCatalog[itemId][eItemHunger] <= 0 && gItemCatalog[itemId][eItemThirst] <= 0
        && gItemCatalog[itemId][eItemStressRelief] <= 0)
    {
        if (fromHotbar)
        {
            new msg[112];
            format(msg, sizeof(msg), "Hotbar [%d]: %s belum dapat dipakai langsung.", slot + 1, gItemCatalog[itemId][eItemName]);
            Hud_Notify(playerid, "warning", "Hotbar", msg, 3200);
        }
        else
        {
            Inv_SendFeedback(playerid, false, "Item ini belum dapat dipakai langsung dari tas.");
        }
        return 0;
    }

    new charId = gPlayer[playerid][pCharId];
    new seq = gInvPlayer[playerid][invSessionSeq];
    gInvPlayer[playerid][invLastUseTick] = nowTick;
    gInvPlayer[playerid][invTxBusy] = true;
    new enqueueTick = Econ_TxTrackStart();

    static q[1536];
    new MySQL:tx = Econ_GetTxHandle();
    mysql_format(tx, q, sizeof(q),
        "ROLLBACK;START TRANSACTION;" \
        "SET @char_lock=NULL,@s_item=NULL,@s_qty=0,@del_ok=0,@upd_ok=0,@ok=0;" \
        "SELECT id INTO @char_lock FROM characters WHERE id=%d FOR UPDATE;" \
        "SELECT item_id,quantity INTO @s_item,@s_qty FROM character_inventory WHERE character_id=%d AND slot=%d FOR UPDATE;" \
        "DELETE FROM character_inventory WHERE character_id=%d AND slot=%d AND item_id=@s_item AND item_id=%d AND quantity=@s_qty AND quantity=1;" \
        "SET @del_ok=ROW_COUNT();" \
        "UPDATE character_inventory SET quantity=quantity-1 WHERE character_id=%d AND slot=%d AND item_id=@s_item AND item_id=%d AND quantity=@s_qty AND quantity>1 AND @del_ok=0;" \
        "SET @upd_ok=ROW_COUNT();" \
        "SET @ok=IF((@del_ok+@upd_ok)=1,1,0);" \
        "COMMIT;" \
        "SELECT @ok AS ok,COALESCE(@s_item,0) AS item_id;",
        charId, charId, slot,
        charId, slot, itemId,
        charId, slot, itemId
    );
    mysql_tquery(tx, q, "OnInvUseTxDone", "iiii", charId, playerid, seq, enqueueTick);
    return 1;
}

forward OnCefInvUse(playerid, browserid, slot);
public OnCefInvUse(playerid, browserid, slot)
{
    if (browserid != Inv_Browser(playerid) || !gPlayer[playerid][pLoggedIn] || !Inv_HasPanel(playerid))
    {
        return 1;
    }
    Inv_UseSlot(playerid, slot, false);
    return 1;
}

forward OnInvUseTxDone(charId, origPid, seq, enqueueTick);
public OnInvUseTxDone(charId, origPid, seq, enqueueTick)
{
    Econ_TxTrackEnd("OnInvUseTxDone", enqueueTick);

    if (!Econ_AssertResultSet("OnInvUseTxDone", INV_RS_USE))
    {
        Inv_IssueRollback(origPid, seq, "Gagal memakai item karena kesalahan database.");
        return 1;
    }

    new ok = 0, itemId = 0;
    cache_get_value_name_int(0, "ok", ok);
    cache_get_value_name_int(0, "item_id", itemId);

    new livePid = Econ_FindOnlineByCharId(charId);
    if (origPid != INVALID_PLAYER_ID && IsPlayerConnected(origPid) && gInvPlayer[origPid][invSessionSeq] == seq)
    {
        gInvPlayer[origPid][invTxBusy] = false;
    }
    if (livePid != INVALID_PLAYER_ID)
    {
        gInvPlayer[livePid][invTxBusy] = false;
        if (ok == 1 && itemId > 0 && itemId < INV_MAX_CATALOG && gItemCatalog[itemId][eItemExists])
        {
            new progLabel[80];
            new progDur = 2500;
            if (!strcmp(gItemCatalog[itemId][eItemCode], "repair_kit", true))
            {
                format(progLabel, sizeof(progLabel), "Memperbaiki Kendaraan...");
                progDur = 4500;
                if (GetPlayerState(livePid) == PLAYER_STATE_ONFOOT)
                {
                    ApplyAnimation(livePid, "BOMBER", "BOM_Plant", 4.1, false, false, false, false, progDur, SYNC_ALL);
                }
            }
            else if (itemId == INV_ITEM_JERIGEN_BENSIN || !strcmp(gItemCatalog[itemId][eItemCode], "jerigen_bensin", true))
            {
                format(progLabel, sizeof(progLabel), "Menuang Jerigen Bensin...");
                progDur = 4000;
                if (GetPlayerState(livePid) == PLAYER_STATE_ONFOOT)
                {
                    ApplyAnimation(livePid, "BOMBER", "BOM_Plant", 4.1, false, false, false, false, progDur, SYNC_ALL);
                }
            }
            else if (gItemCatalog[itemId][eItemHunger] > 0)
            {
                format(progLabel, sizeof(progLabel), "Memakan %s...", gItemCatalog[itemId][eItemName]);
                progDur = 3200;
                if (GetPlayerState(livePid) == PLAYER_STATE_ONFOOT)
                {
                    ApplyAnimation(livePid, "FOOD", "EAT_Burger", 4.1, false, false, false, false, progDur, SYNC_ALL);
                }
            }
            else if (gItemCatalog[itemId][eItemThirst] > 0)
            {
                format(progLabel, sizeof(progLabel), "Meminum %s...", gItemCatalog[itemId][eItemName]);
                progDur = 2500;
                if (GetPlayerState(livePid) == PLAYER_STATE_ONFOOT)
                {
                    ApplyAnimation(livePid, "BAR", "dnk_stndM_loop", 4.1, false, false, false, false, progDur, SYNC_ALL);
                }
            }
            else if (gItemCatalog[itemId][eItemHeal] > 0.0)
            {
                format(progLabel, sizeof(progLabel), "Menggunakan %s...", gItemCatalog[itemId][eItemName]);
                progDur = 3500;
                if (GetPlayerState(livePid) == PLAYER_STATE_ONFOOT)
                {
                    ApplyAnimation(livePid, "BOMBER", "BOM_Plant", 4.1, false, false, false, false, progDur, SYNC_ALL);
                }
            }
            else if (gItemCatalog[itemId][eItemArmour] > 0.0)
            {
                format(progLabel, sizeof(progLabel), "Memakai %s...", gItemCatalog[itemId][eItemName]);
                progDur = 3000;
                if (GetPlayerState(livePid) == PLAYER_STATE_ONFOOT)
                {
                    ApplyAnimation(livePid, "CLOTHES", "CLO_Pose_Torso", 4.1, false, false, false, false, progDur, SYNC_ALL);
                }
            }
            else
            {
                format(progLabel, sizeof(progLabel), "Menggunakan %s...", gItemCatalog[itemId][eItemName]);
                progDur = 2500;
            }

            if (!ProgressBar_Start(livePid, progLabel, progDur, "OnInvConsumeProgressDone", itemId, 0))
            {
                // Fallback bila HUD progress tidak tersedia: tetap jalankan efek secara aman
                Hud_StartProgress(livePid, progLabel, progDur, false);
                CallLocalFunction("OnInvConsumeProgressDone", "iii", livePid, itemId, 0);
            }
        }
        else
        {
            Inv_SendFeedback(livePid, false, "Slot sudah berubah. Memuat ulang isi tas...");
        }
        Inv_LoadFromDb(livePid);
    }
    return 1;
}

forward bool:Inv_JobGrantItem(playerid, itemId, qty, const reason[], const onDoneCb[] = "", extraArg = 0);
forward OnInvConsumeProgressDone(playerid, itemId, unusedArg);
public OnInvConsumeProgressDone(playerid, itemId, unusedArg)
{
    #pragma unused unusedArg
    if (playerid < 0 || playerid >= MAX_PLAYERS || !IsPlayerConnected(playerid) || !gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pKnockedDown])
    {
        return 1;
    }
    if (itemId <= 0 || itemId >= INV_MAX_CATALOG || !gItemCatalog[itemId][eItemExists])
    {
        return 1;
    }

    if (GetPlayerState(playerid) == PLAYER_STATE_ONFOOT)
    {
        ClearAnimations(playerid, SYNC_ALL);
    }

    if (!strcmp(gItemCatalog[itemId][eItemCode], "repair_kit", true))
    {
        Veh_ApplyRepairKit(playerid);
        Inv_SendFeedback(playerid, true, "Kendaraan terdekat berhasil diperbaiki dengan Kotak Perkakas.");
        return 1;
    }

    if (itemId == INV_ITEM_JERIGEN_BENSIN || !strcmp(gItemCatalog[itemId][eItemCode], "jerigen_bensin", true))
    {
        if (CallLocalFunction("Veh_ApplyJerrycan", "i", playerid))
        {
            Inv_JobGrantItem(playerid, INV_ITEM_JERIGEN_KOSONG, 1, "Sisa jerigen kosong setelah isi BBM");
            Inv_SendFeedback(playerid, true, "Bahan bakar kendaraan bertambah +40% (Jerigen Kosong kembali ke tas).");
        }
        else
        {
            // Kembalikan jerigen penuh bila kendaraan tiba-tiba menjauh
            Inv_JobGrantItem(playerid, INV_ITEM_JERIGEN_BENSIN, 1, "Refund jerigen bensin batal");
            Hud_Notify(playerid, "warning", "Jerigen Bensin", "Kendaraan menjauh; Jerigen Bensin dikembalikan ke tas.", 3400);
        }
        return 1;
    }

    if (gItemCatalog[itemId][eItemHeal] > 0.0)
    {
        new Float:hp;
        GetPlayerHealth(playerid, hp);
        hp += gItemCatalog[itemId][eItemHeal];
        if (hp > 100.0) hp = 100.0;
        SetPlayerHealth(playerid, hp);
    }
    if (gItemCatalog[itemId][eItemArmour] > 0.0)
    {
        new Float:ap;
        GetPlayerArmour(playerid, ap);
        ap += gItemCatalog[itemId][eItemArmour];
        if (ap > 100.0) ap = 100.0;
        SetPlayerArmour(playerid, ap);
    }
    if (gItemCatalog[itemId][eItemHunger] > 0 || gItemCatalog[itemId][eItemThirst] > 0 || gItemCatalog[itemId][eItemStressRelief] > 0)
    {
        Needs_Adjust(playerid,
            gItemCatalog[itemId][eItemHunger],
            gItemCatalog[itemId][eItemThirst],
            -gItemCatalog[itemId][eItemStressRelief]);
    }
    Hud_SyncPlayer(playerid, false);

    new msg[96];
    format(msg, sizeof(msg), "Anda selesai menggunakan %s.", gItemCatalog[itemId][eItemName]);
    Inv_SendFeedback(playerid, true, msg);
    return 1;
}

forward Inv_SyncHotbarToHud(playerid);
public Inv_SyncHotbarToHud(playerid)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS || !IsPlayerConnected(playerid) || !gPlayer[playerid][pHudOpen])
    {
        return 0;
    }
    // Format payload ringan untuk 5 slot hotbar (slot 0..4): "slot~itemId~name~qty~icon~code|..."
    new payload[768], entry[160];
    payload[0] = '\0';
    for (new s = 0; s < 5; s++)
    {
        new itemId = gPlayerInv[playerid][s][invItemId];
        new qty = gPlayerInv[playerid][s][invQty];
        if (itemId > 0 && itemId < INV_MAX_CATALOG && gItemCatalog[itemId][eItemExists] && qty > 0)
        {
            format(entry, sizeof(entry), "%s%d~%d~%s~%d~%s~%s",
                (s > 0) ? "|" : "",
                s + 1, itemId, gItemCatalog[itemId][eItemName], qty,
                gItemCatalog[itemId][eItemIconFile], gItemCatalog[itemId][eItemCode]);
        }
        else
        {
            format(entry, sizeof(entry), "%s%d~0~~0~~", (s > 0) ? "|" : "", s + 1);
        }
        strcat(payload, entry, sizeof(payload));
    }
    CEF_EmitEvent(playerid, BROWSER_ID_HUD, "hud:hotbarData", CEF_STR(payload));
    return 1;
}

forward Inv_ToggleHotbarOverlay(playerid);
public Inv_ToggleHotbarOverlay(playerid)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS || !IsPlayerConnected(playerid) || !gPlayer[playerid][pHudOpen])
    {
        return 0;
    }
    Inv_SyncHotbarToHud(playerid);
    CEF_EmitEvent(playerid, BROWSER_ID_HUD, "hud:hotbarToggle");
    return 1;
}

// =========================================================================
// Pindah / Tumpuk / Tukar / Pisah Slot Atomik (`inv:move` — INV_RS_MOVE = 20)
// =========================================================================
forward OnCefInvMove(playerid, browserid, srcSlot, dstSlot, amount);
public OnCefInvMove(playerid, browserid, srcSlot, dstSlot, amount)
{
    if (browserid != Inv_Browser(playerid) || !gPlayer[playerid][pLoggedIn] || !Inv_HasPanel(playerid))
    {
        return 1;
    }
    if (gPlayer[playerid][pKnockedDown])
    {
        Inv_SendFeedback(playerid, false, "Tidak dapat memindahkan item saat pingsan.");
        return 1;
    }
    if (Inv_IsTxBusy(playerid))
    {
        Inv_SendFeedback(playerid, false, "Tunggu operasi item sebelumnya selesai.");
        return 1;
    }
    if (!Econ_DbIsConnected())
    {
        Inv_SendFeedback(playerid, false, "Koneksi database transaksi sedang tidak aktif.");
        return 1;
    }

    new nowTick = GetTickCount();
    if (nowTick - gInvPlayer[playerid][invLastMoveTick] < INV_MOVE_COOLDOWN_MS)
    {
        Inv_SendFeedback(playerid, false, "Terlalu cepat memindahkan slot.");
        return 1;
    }

    if (srcSlot < 0 || srcSlot >= INV_MAX_SLOTS || dstSlot < 0 || dstSlot >= INV_MAX_SLOTS || srcSlot == dstSlot)
    {
        Inv_SendFeedback(playerid, false, "Slot asal atau tujuan tidak valid.");
        return 1;
    }

    new itemId = gPlayerInv[playerid][srcSlot][invItemId];
    new srcQty = gPlayerInv[playerid][srcSlot][invQty];
    if (itemId <= 0 || itemId >= INV_MAX_CATALOG || srcQty <= 0)
    {
        Inv_SendFeedback(playerid, false, "Slot asal kosong.");
        Inv_LoadFromDb(playerid);
        return 1;
    }
    if (amount < 1 || amount > srcQty || amount > INV_MAX_SLOT_QTY)
    {
        Inv_SendFeedback(playerid, false, "Jumlah pemindahan tidak valid.");
        return 1;
    }

    new charId = gPlayer[playerid][pCharId];
    new seq = gInvPlayer[playerid][invSessionSeq];
    gInvPlayer[playerid][invLastMoveTick] = nowTick;
    gInvPlayer[playerid][invTxBusy] = true;
    new enqueueTick = Econ_TxTrackStart();

    static q[3072];
    new MySQL:tx = Econ_GetTxHandle();
    mysql_format(tx, q, sizeof(q),
        "ROLLBACK;START TRANSACTION;" \
        "SET @char_lock=NULL,@s_item=NULL,@s_qty=0,@max_stack=0,@d_item=NULL,@d_qty=0,@mode=0,@src_ok=0,@dst_ok=0,@ok=0,@reason=0;" \
        "SELECT id INTO @char_lock FROM characters WHERE id=%d FOR UPDATE;" \
        "SELECT ci.item_id,ci.quantity,i.max_stack INTO @s_item,@s_qty,@max_stack FROM character_inventory ci JOIN items i ON i.id=ci.item_id WHERE ci.character_id=%d AND ci.slot=%d FOR UPDATE;" \
        "SELECT item_id,quantity INTO @d_item,@d_qty FROM character_inventory WHERE character_id=%d AND slot=%d FOR UPDATE;" \
        "SET @mode=IF(@s_item IS NULL OR @s_item<>%d OR @s_qty<%d,0,IF(@d_item IS NULL AND %d<=LEAST(@max_stack,1000000000),1,IF(@d_item=@s_item AND (@d_qty+%d)<=LEAST(@max_stack,1000000000),2,IF(@d_item IS NOT NULL AND @d_item<>@s_item AND %d=@s_qty,3,0))));" \
        "SET @reason=IF(@mode>0,0,IF(@s_item IS NULL OR @s_item<>%d OR @s_qty<%d,1,2));" \
        "DELETE FROM character_inventory WHERE character_id=%d AND slot=%d AND item_id=@s_item AND quantity=@s_qty AND @mode IN (1,2) AND @s_qty=%d;" \
        "SET @src_ok=ROW_COUNT();" \
        "UPDATE character_inventory SET quantity=quantity-%d WHERE character_id=%d AND slot=%d AND item_id=@s_item AND quantity=@s_qty AND @mode IN (1,2) AND @s_qty>%d AND @src_ok=0;" \
        "SET @src_ok=@src_ok+ROW_COUNT();" \
        "INSERT INTO character_inventory (character_id,slot,item_id,quantity) SELECT %d,%d,@s_item,%d FROM DUAL WHERE @mode=1 AND @src_ok=1 AND @d_item IS NULL AND @s_item IS NOT NULL;" \
        "SET @dst_ok=ROW_COUNT();" \
        "UPDATE character_inventory SET quantity=quantity+%d WHERE character_id=%d AND slot=%d AND item_id=@s_item AND quantity=@d_qty AND @mode=2 AND @src_ok=1 AND @dst_ok=0 AND (quantity+%d)<=LEAST(@max_stack,1000000000);" \
        "SET @dst_ok=@dst_ok+ROW_COUNT();" \
        "UPDATE character_inventory SET item_id=CASE slot WHEN %d THEN @d_item ELSE @s_item END,quantity=CASE slot WHEN %d THEN @d_qty ELSE @s_qty END WHERE character_id=%d AND ((slot=%d AND item_id=@s_item AND quantity=@s_qty) OR (slot=%d AND item_id=@d_item AND quantity=@d_qty)) AND @mode=3;" \
        "SET @ok=IF((@mode IN (1,2) AND @src_ok=1 AND @dst_ok=1) OR (@mode=3 AND ROW_COUNT()=2),1,0);" \
        "COMMIT;" \
        "SELECT @ok AS ok,@reason AS reason;",
        charId,
        charId, srcSlot,
        charId, dstSlot,
        itemId, amount, amount, amount, amount,
        itemId, amount,
        charId, srcSlot, amount,
        amount, charId, srcSlot, amount,
        charId, dstSlot, amount,
        amount, charId, dstSlot, amount,
        srcSlot, srcSlot, charId, srcSlot, dstSlot
    );
    mysql_tquery(tx, q, "OnInvMoveTxDone", "iiii", charId, playerid, seq, enqueueTick);
    return 1;
}

forward OnInvMoveTxDone(charId, origPid, seq, enqueueTick);
public OnInvMoveTxDone(charId, origPid, seq, enqueueTick)
{
    Econ_TxTrackEnd("OnInvMoveTxDone", enqueueTick);

    if (!Econ_AssertResultSet("OnInvMoveTxDone", INV_RS_MOVE))
    {
        Inv_IssueRollback(origPid, seq, "Gagal memindahkan slot karena kesalahan database.");
        return 1;
    }

    new ok = 0, reason = 0;
    cache_get_value_name_int(0, "ok", ok);
    cache_get_value_name_int(0, "reason", reason);

    new livePid = Econ_FindOnlineByCharId(charId);
    if (origPid != INVALID_PLAYER_ID && IsPlayerConnected(origPid) && gInvPlayer[origPid][invSessionSeq] == seq)
    {
        gInvPlayer[origPid][invTxBusy] = false;
    }
    if (livePid != INVALID_PLAYER_ID)
    {
        gInvPlayer[livePid][invTxBusy] = false;
        if (ok == 1)
        {
            Inv_SendFeedback(livePid, true, "Slot tas berhasil diperbarui.");
        }
        else if (reason == 2)
        {
            Inv_SendFeedback(livePid, false, "Tumpukan tujuan penuh atau tidak bisa ditukar sebagian.");
        }
        else
        {
            Inv_SendFeedback(livePid, false, "Isi slot berubah. Tas dimuat ulang dari server.");
        }
        Inv_LoadFromDb(livePid);
    }
    return 1;
}

// ID 0 means world ground. Storage IDs must match the server-side open panel.
forward OnCefInvRightMove(playerid, browserid, sid, src, dst, itemId, amount);
public OnCefInvRightMove(playerid, browserid, sid, src, dst, itemId, amount)
{
    if (browserid != BROWSER_ID_INVENTORY || !gPlayer[playerid][pLoggedIn] || !gPlayer[playerid][pInvOpen]
        || gPlayer[playerid][pKnockedDown] || Inv_IsTxBusy(playerid) || !Econ_DbIsConnected()
        || dst < 0 || dst >= 50 || itemId <= 0 || itemId >= INV_MAX_CATALOG || amount < 1 || amount > INV_MAX_SLOT_QTY) return 1;
    new now = GetTickCount();
    if (now - gInvPlayer[playerid][invLastMoveTick] < INV_MOVE_COOLDOWN_MS) return 1;
    gInvPlayer[playerid][invLastMoveTick] = now;
    if (!sid && gInvPlayer[playerid][invOpenStorageId] <= 0)
    {
        new idx = Drop_FindIndexByDbId(src);
        if (idx != -1 && !gDropped[idx][dClaiming] && gDropped[idx][dItemId] == itemId && !IsPlayerInAnyVehicle(playerid))
            Econ_QueueGround(playerid, 0, src, dst, itemId, amount);
        return 1;
    }
    if (sid <= 0 || sid != gInvPlayer[playerid][invOpenStorageId] || !Storage_IsPlayerWithinOpenAnchor(playerid)
        || src < 0 || src >= gPlayerStorageMaxSlots[playerid] || dst >= gPlayerStorageMaxSlots[playerid]
        || gPlayerStorageCache[playerid][src][invItemId] != itemId) return 1;
    new cid = gPlayer[playerid][pCharId], MySQL:tx = Econ_GetTxHandle(), q[196];
    mysql_format(tx, q, sizeof(q), "ROLLBACK;CALL Econ_MoveStorage(%d,%d,%d,%d,%d,%d,%d,@ok);SELECT @ok AS ok;",
        cid, sid, gInvPlayer[playerid][invLockerId], src, dst, itemId, amount);
    gInvPlayer[playerid][invTxBusy] = true;
    mysql_tquery(tx,q,"OnStorageMoved","iiii", cid, sid, Econ_TxTrackStart(), gInvPlayer[playerid][invSessionSeq]);
    return 1;
}

forward OnStorageMoved(cid, sid, tick, seq);
public OnStorageMoved(cid, sid, tick, seq)
{
    Econ_TxTrackEnd("OnStorageMoved", tick);
    new pid = Econ_FindOnlineByCharId(cid), ok;
    if (Econ_AssertResultSet("OnStorageMoved", 3)) cache_get_value_name_int(0, "ok", ok);
    if (pid != INVALID_PLAYER_ID && gInvPlayer[pid][invSessionSeq] == seq)
    {
        gInvPlayer[pid][invTxBusy] = false;
        if (!ok) Inv_SendFeedback(pid, false, "Slot berubah, sewa habis atau tumpukan penuh.");
    }
    Storage_BroadcastRefresh(sid);
    return 1;
}

forward OnCefInvDrop(playerid, browserid, slot, amount, dst);
public OnCefInvDrop(playerid, browserid, slot, amount, dst)
{
    if (browserid != Inv_Browser(playerid) || !gPlayer[playerid][pLoggedIn] || !Inv_HasPanel(playerid))
    {
        return 1;
    }
    Drop_ExecuteDrop(playerid, slot, amount, dst);
    return 1;
}

forward OnCefInvPickup(playerid, browserid, dropId, dst, amount);
public OnCefInvPickup(playerid, browserid, dropId, dst, amount)
{
    if (browserid != BROWSER_ID_INVENTORY || !gPlayer[playerid][pLoggedIn] || !gPlayer[playerid][pInvOpen])
    {
        return 1;
    }
    Drop_ExecutePickup(playerid, dropId, dst, amount);
    return 1;
}

// =========================================================================
// Daftar Pemain di Sekitar & Beri Item Antar-Pemain Atomik (`inv:give` — INV_RS_GIVE = 22)
// =========================================================================
public Inv_SendNearbyPlayersToCef(playerid)
{
    if (!IsPlayerConnected(playerid) || !gPlayer[playerid][pLoggedIn] || !Inv_HasPanel(playerid))
    {
        return 0;
    }

    new Float:px, Float:py, Float:pz;
    GetPlayerPos(playerid, px, py, pz);
    new pint = GetPlayerInterior(playerid);
    new pvw = GetPlayerVirtualWorld(playerid);

    new foundPids[12];
    new foundDistCm[12];
    new foundCount = 0;

    for (new idx = 0; idx < gConnectedCount; idx++)
    {
        new other = gConnectedPlayers[idx];
        if (other == playerid || !IsPlayerConnected(other) || !gPlayer[other][pLoggedIn] || gPlayer[other][pCharId] <= 0)
        {
            continue;
        }
        if (gPlayer[other][pKnockedDown] || GetPlayerState(other) == PLAYER_STATE_SPECTATING)
        {
            continue;
        }
        if (GetPlayerInterior(other) != pint || GetPlayerVirtualWorld(other) != pvw)
        {
            continue;
        }
        new Float:ox, Float:oy, Float:oz;
        GetPlayerPos(other, ox, oy, oz);
        new Float:dx = px - ox;
        new Float:dy = py - oy;
        new Float:dz = pz - oz;
        new Float:dist = floatsqroot(dx * dx + dy * dy + dz * dz);
        if (dist > INV_GIVE_RANGE)
        {
            continue;
        }
        new distCm = floatround(dist * 100.0, floatround_round);

        // Insertion sort (jarak terdekat di atas, maks 12 pemain)
        new pos = foundCount;
        if (pos >= 12)
        {
            if (distCm >= foundDistCm[11]) continue;
            pos = 11;
        }
        else
        {
            foundCount++;
        }
        while (pos > 0 && foundDistCm[pos - 1] > distCm)
        {
            foundPids[pos] = foundPids[pos - 1];
            foundDistCm[pos] = foundDistCm[pos - 1];
            pos--;
        }
        foundPids[pos] = other;
        foundDistCm[pos] = distCm;
    }

    static payload[1024];
    new entry[96];
    new rawName[MAX_PLAYER_NAME + 1];
    new cleanName[MAX_PLAYER_NAME + 1];
    payload[0] = '\0';

    for (new i = 0; i < foundCount; i++)
    {
        new p = foundPids[i];
        Player_GetRpName(p, rawName, sizeof(rawName));
        Inv_SanitizeText(rawName, cleanName, sizeof(cleanName));
        format(entry, sizeof(entry), "%s%d~%d~%s~%d",
            payload[0] == '\0' ? "" : "|",
            p,
            gPlayer[p][pCharId],
            cleanName,
            foundDistCm[i]
        );
        strcat(payload, entry, sizeof(payload));
    }

    CEF_EmitEvent(playerid, Inv_Browser(playerid), "inv:nearby_players", CEF_STR(payload));
    return 1;
}

forward OnCefInvReqNearbyPlayers(playerid, browserid);
public OnCefInvReqNearbyPlayers(playerid, browserid)
{
    if (browserid != Inv_Browser(playerid) || !gPlayer[playerid][pLoggedIn] || !Inv_HasPanel(playerid))
    {
        return 1;
    }
    Inv_SendNearbyPlayersToCef(playerid);
    Drop_SendNearbyToCef(playerid);
    return 1;
}

forward OnCefInvGive(playerid, browserid, slot, targetid, targetCharId, amount);
public OnCefInvGive(playerid, browserid, slot, targetid, targetCharId, amount)
{
    if (browserid != Inv_Browser(playerid) || !gPlayer[playerid][pLoggedIn] || !Inv_HasPanel(playerid) || gPlayer[playerid][pCharId] <= 0)
    {
        return 1;
    }
    if (gPlayer[playerid][pKnockedDown])
    {
        Inv_SendFeedback(playerid, false, "Tidak dapat memberikan item saat pingsan.");
        return 1;
    }
    if (Inv_IsTxBusy(playerid))
    {
        Inv_SendFeedback(playerid, false, "Tunggu transaksi item sebelumnya selesai.");
        return 1;
    }
    if (!Econ_DbIsConnected())
    {
        Inv_SendFeedback(playerid, false, "Koneksi database transaksi sedang tidak aktif.");
        return 1;
    }

    new nowTick = GetTickCount();
    if (nowTick - gInvPlayer[playerid][invLastGiveTick] < INV_GIVE_COOLDOWN_MS)
    {
        Inv_SendFeedback(playerid, false, "Terlalu cepat memberikan item. Tunggu sesaat.");
        return 1;
    }

    if (slot < 0 || slot >= INV_MAX_SLOTS)
    {
        Inv_SendFeedback(playerid, false, "Slot asal tidak valid.");
        return 1;
    }
    if (targetid < 0 || targetid >= MAX_PLAYERS || targetid == playerid
        || !IsPlayerConnected(targetid) || !gPlayer[targetid][pLoggedIn]
        || gPlayer[targetid][pCharId] <= 0 || gPlayer[targetid][pCharId] != targetCharId)
    {
        Inv_SendFeedback(playerid, false, "Pemain tujuan sudah tidak tersedia atau berganti sesi.");
        Inv_SendNearbyPlayersToCef(playerid);
        return 1;
    }
    if (gPlayer[targetid][pKnockedDown] || GetPlayerState(targetid) == PLAYER_STATE_SPECTATING)
    {
        Inv_SendFeedback(playerid, false, "Pemain tujuan sedang tidak dapat menerima item.");
        Inv_SendNearbyPlayersToCef(playerid);
        return 1;
    }
    if (Inv_IsTxBusy(targetid))
    {
        Inv_SendFeedback(playerid, false, "Pemain tujuan sedang memproses transaksi lain. Coba sesaat lagi.");
        return 1;
    }

    new Float:txPos, Float:tyPos, Float:tzPos;
    GetPlayerPos(targetid, txPos, tyPos, tzPos);
    if (GetPlayerInterior(playerid) != GetPlayerInterior(targetid)
        || GetPlayerVirtualWorld(playerid) != GetPlayerVirtualWorld(targetid)
        || !IsPlayerInRangeOfPoint(playerid, INV_GIVE_RANGE, txPos, tyPos, tzPos))
    {
        Inv_SendFeedback(playerid, false, "Pemain tujuan terlalu jauh (maksimal 3.0 meter).");
        Inv_SendNearbyPlayersToCef(playerid);
        return 1;
    }

    new itemId = gPlayerInv[playerid][slot][invItemId];
    new srcQty = gPlayerInv[playerid][slot][invQty];
    if (itemId <= 0 || itemId >= INV_MAX_CATALOG || !gItemCatalog[itemId][eItemExists] || srcQty <= 0)
    {
        Inv_SendFeedback(playerid, false, "Slot asal kosong atau berubah.");
        Inv_LoadFromDb(playerid);
        return 1;
    }
    if (!gItemCatalog[itemId][eItemDroppable])
    {
        Inv_SendFeedback(playerid, false, "Item ini tidak dapat diberikan ke pemain lain.");
        return 1;
    }
    if (amount < 1 || amount > srcQty || amount > INV_MAX_SLOT_QTY)
    {
        Inv_SendFeedback(playerid, false, "Jumlah item yang diberikan tidak valid.");
        return 1;
    }
    if (Inv_CalcPlayerWeight(targetid) + (amount * gItemCatalog[itemId][eItemWeightGram]) > INV_MAX_WEIGHT_GRAM)
    {
        Inv_SendFeedback(playerid, false, "Tas penerima akan melebihi batas berat 85,00 kg.");
        return 1;
    }
    new dstSlot = Inv_PickBestSlotForItem(targetid, itemId, amount);
    if (dstSlot == -1)
    {
        Inv_SendFeedback(playerid, false, "Tas penerima penuh atau tidak ada slot stack yang muat.");
        return 1;
    }

    new srcCharId = gPlayer[playerid][pCharId];
    new dstCharId = gPlayer[targetid][pCharId];
    new firstLockId = (srcCharId < dstCharId) ? srcCharId : dstCharId;
    new secondLockId = (srcCharId < dstCharId) ? dstCharId : srcCharId;

    new srcName[MAX_PLAYER_NAME + 1], dstName[MAX_PLAYER_NAME + 1];
    Player_GetRpName(playerid, srcName, sizeof(srcName));
    Player_GetRpName(targetid, dstName, sizeof(dstName));
    new summary[160];
    format(summary, sizeof(summary), "%s memberi %dx %s (#%d) ke %s (slot %d->%d)",
        srcName, amount, gItemCatalog[itemId][eItemName], itemId, dstName, slot, dstSlot);

    new srcSeq = gInvPlayer[playerid][invSessionSeq];
    new dstSeq = gInvPlayer[targetid][invSessionSeq];
    gInvPlayer[playerid][invLastGiveTick] = nowTick;
    gInvPlayer[playerid][invTxBusy] = true;
    gInvPlayer[targetid][invTxBusy] = true;
    new enqueueTick = Econ_TxTrackStart();

    static q[3072];
    new MySQL:tx = Econ_GetTxHandle();
    mysql_format(tx, q, sizeof(q),
        "ROLLBACK;START TRANSACTION;" \
        "SET @la=NULL,@lb=NULL,@s_item=NULL,@s_qty=0,@iw=0,@ms=0,@dw=0,@d_item=NULL,@d_qty=0,@can=0,@reason=0,@src_ok=0,@ins_ok=0,@upd_ok=0,@ok=0;" \
        "SELECT id INTO @la FROM characters WHERE id=%d FOR UPDATE;" \
        "SELECT id INTO @lb FROM characters WHERE id=%d FOR UPDATE;" \
        "SELECT ci.item_id,ci.quantity,i.weight_gram,i.max_stack INTO @s_item,@s_qty,@iw,@ms FROM character_inventory ci JOIN items i ON i.id=ci.item_id WHERE ci.character_id=%d AND ci.slot=%d FOR UPDATE;" \
        "SELECT COALESCE(SUM(ci.quantity*it.weight_gram),0) INTO @dw FROM character_inventory ci JOIN items it ON it.id=ci.item_id WHERE ci.character_id=%d FOR UPDATE;" \
        "SELECT item_id,quantity INTO @d_item,@d_qty FROM character_inventory WHERE character_id=%d AND slot=%d FOR UPDATE;" \
        "SET @can=IF((@s_item<>112 OR (SELECT cash FROM characters WHERE id=%d)+%d<=1000000000) AND @la IS NOT NULL AND @lb IS NOT NULL AND @s_item=%d AND @s_qty>=%d AND %d>=1 AND (@dw+(%d*@iw))<=%d AND ((@d_item IS NULL AND %d<=LEAST(@ms,1000000000)) OR (@d_item=@s_item AND (@d_qty+%d)<=LEAST(@ms,1000000000))),1,0);" \
        "SET @reason=IF(@can=1,0,IF(@s_item IS NULL OR @s_item<>%d OR @s_qty<%d,1,IF((@dw+(%d*@iw))>%d,2,3)));" \
        "DELETE FROM character_inventory WHERE character_id=%d AND slot=%d AND item_id=@s_item AND quantity=@s_qty AND @can=1 AND @s_qty=%d;" \
        "SET @src_ok=ROW_COUNT();" \
        "UPDATE character_inventory SET quantity=quantity-%d WHERE character_id=%d AND slot=%d AND item_id=@s_item AND quantity=@s_qty AND @can=1 AND @s_qty>%d AND @src_ok=0;" \
        "SET @src_ok=@src_ok+ROW_COUNT();" \
        "INSERT INTO character_inventory (character_id,slot,item_id,quantity) SELECT %d,%d,@s_item,%d FROM DUAL WHERE @can=1 AND @src_ok=1 AND @d_item IS NULL AND @s_item IS NOT NULL;" \
        "SET @ins_ok=ROW_COUNT();" \
        "UPDATE character_inventory SET quantity=quantity+%d WHERE character_id=%d AND slot=%d AND item_id=@s_item AND quantity=@d_qty AND @can=1 AND @src_ok=1 AND @ins_ok=0 AND @d_item=@s_item AND (quantity+%d)<=LEAST(@ms,1000000000);" \
        "SET @upd_ok=ROW_COUNT();" \
        "SET @ok=IF(@src_ok=1 AND (@ins_ok+@upd_ok)=1,1,0);" \
        "CALL Econ_InventoryCash(%d,-%d,%d,@s_item,@ok);" \
        "INSERT INTO audit_logs (category,action,actor_user_id,actor_char_id,target_user_id,target_char_id,summary) SELECT 'inventory','give_item',NULLIF(%d,0),%d,NULLIF(%d,0),%d,'%e' FROM DUAL WHERE @ok=1;" \
        "COMMIT;" \
        "SELECT @ok AS ok,@reason AS reason;",
        firstLockId, secondLockId,
        srcCharId, slot,
        dstCharId,
        dstCharId, dstSlot,
        dstCharId, amount, itemId, amount, amount, amount, INV_MAX_WEIGHT_GRAM, amount, amount,
        itemId, amount, amount, INV_MAX_WEIGHT_GRAM,
        srcCharId, slot, amount,
        amount, srcCharId, slot, amount,
        dstCharId, dstSlot, amount,
        amount, dstCharId, dstSlot, amount,
        srcCharId, amount, dstCharId,
        gPlayer[playerid][pUserId], srcCharId, gPlayer[targetid][pUserId], dstCharId, summary
    );

    mysql_tquery(tx, q, "OnInvGiveTxDone", "iiiiiiiii",
        srcCharId, playerid, srcSeq, dstCharId, targetid, dstSeq, enqueueTick, itemId, amount);
    return 1;
}

forward OnInvGiveTxDone(srcCharId, srcPid, srcSeq, dstCharId, dstPid, dstSeq, enqueueTick, itemId, amount);
public OnInvGiveTxDone(srcCharId, srcPid, srcSeq, dstCharId, dstPid, dstSeq, enqueueTick, itemId, amount)
{
    Econ_TxTrackEnd("OnInvGiveTxDone", enqueueTick);

    new liveSrc = Econ_FindOnlineByCharId(srcCharId);
    new liveDst = Econ_FindOnlineByCharId(dstCharId);

    if (!Econ_AssertResultSet("OnInvGiveTxDone", INV_RS_GIVE))
    {
        if (dstPid != INVALID_PLAYER_ID && IsPlayerConnected(dstPid) && gInvPlayer[dstPid][invSessionSeq] == dstSeq)
        {
            gInvPlayer[dstPid][invTxBusy] = false;
        }
        if (liveDst != INVALID_PLAYER_ID)
        {
            gInvPlayer[liveDst][invTxBusy] = false;
            Inv_LoadFromDb(liveDst);
        }
        Inv_IssueRollback(srcPid, srcSeq, "Gagal memberikan item karena kesalahan database.");
        return 1;
    }

    new ok = 0, reason = 0;
    cache_get_value_name_int(0, "ok", ok);
    cache_get_value_name_int(0, "reason", reason);

    if (srcPid != INVALID_PLAYER_ID && IsPlayerConnected(srcPid) && gInvPlayer[srcPid][invSessionSeq] == srcSeq)
    {
        gInvPlayer[srcPid][invTxBusy] = false;
    }
    if (dstPid != INVALID_PLAYER_ID && IsPlayerConnected(dstPid) && gInvPlayer[dstPid][invSessionSeq] == dstSeq)
    {
        gInvPlayer[dstPid][invTxBusy] = false;
    }
    if (liveSrc != INVALID_PLAYER_ID) gInvPlayer[liveSrc][invTxBusy] = false;
    if (liveDst != INVALID_PLAYER_ID) gInvPlayer[liveDst][invTxBusy] = false;

    if (ok == 1)
    {
        new itemName[49];
        if (itemId > 0 && itemId < INV_MAX_CATALOG && gItemCatalog[itemId][eItemExists])
        {
            format(itemName, sizeof(itemName), "%s", gItemCatalog[itemId][eItemName]);
        }
        else
        {
            format(itemName, sizeof(itemName), "Item #%d", itemId);
        }

        new srcName[MAX_PLAYER_NAME + 1], dstName[MAX_PLAYER_NAME + 1];
        if (liveSrc != INVALID_PLAYER_ID) Player_GetRpName(liveSrc, srcName, sizeof(srcName));
        else format(srcName, sizeof(srcName), "Pemain #%d", srcCharId);
        if (liveDst != INVALID_PLAYER_ID) Player_GetRpName(liveDst, dstName, sizeof(dstName));
        else format(dstName, sizeof(dstName), "Pemain #%d", dstCharId);

        if (liveSrc != INVALID_PLAYER_ID)
        {
            new msg[128];
            format(msg, sizeof(msg), "Memberikan %dx %s kepada %s [ID %d].", amount, itemName, dstName, liveDst != INVALID_PLAYER_ID ? liveDst : -1);
            Inv_SendFeedback(liveSrc, true, msg);
            Inv_LoadFromDb(liveSrc);
            Inv_SendNearbyPlayersToCef(liveSrc);
        }
        if (liveDst != INVALID_PLAYER_ID)
        {
            new msg[128];
            format(msg, sizeof(msg), "Anda menerima %dx %s dari %s.", amount, itemName, srcName);
            Hud_Notify(liveDst, "success", "Item Diterima", msg, 4200);
            Inv_LoadFromDb(liveDst);
        }
    }
    else
    {
        if (liveSrc != INVALID_PLAYER_ID)
        {
            if (reason == 2) Inv_SendFeedback(liveSrc, false, "Gagal: tas penerima melebihi batas berat 85,00 kg.");
            else if (reason == 3) Inv_SendFeedback(liveSrc, false, "Gagal: slot tas penerima penuh atau berubah.");
            else Inv_SendFeedback(liveSrc, false, "Gagal: isi slot tas berubah. Memuat ulang...");
            Inv_LoadFromDb(liveSrc);
        }
        if (liveDst != INVALID_PLAYER_ID)
        {
            Inv_LoadFromDb(liveDst);
        }
    }
    return 1;
}

forward OnCefInvStorageDeposit(playerid, browserid, invSlot, dstStSlot, amount);
public OnCefInvStorageDeposit(playerid, browserid, invSlot, dstStSlot, amount)
{
    if (browserid != BROWSER_ID_INVENTORY || !gPlayer[playerid][pLoggedIn] || !gPlayer[playerid][pInvOpen])
    {
        return 1;
    }
    Storage_Deposit(playerid, invSlot, dstStSlot, amount);
    return 1;
}

forward OnCefInvStorageWithdraw(playerid, browserid, stSlot, dstInvSlot, amount);
public OnCefInvStorageWithdraw(playerid, browserid, stSlot, dstInvSlot, amount)
{
    if (browserid != BROWSER_ID_INVENTORY || !gPlayer[playerid][pLoggedIn] || !gPlayer[playerid][pInvOpen])
    {
        return 1;
    }
    Storage_Withdraw(playerid, stSlot, dstInvSlot, amount);
    return 1;
}

forward OnCefInvClose(playerid, browserid);
public OnCefInvClose(playerid, browserid)
{
    if (browserid != BROWSER_ID_INVENTORY)
    {
        return 1;
    }
    Storage_CloseForPlayer(playerid);
    CefBridge_CloseInventory(playerid);
    return 1;
}

// Dipanggil dari OnHudTick (500ms) untuk menutup loker/warung bila pemain menjauh > 2.5m atau pingsan
stock Inv_CheckPlayerProximity(playerid)
{
    if (!IsPlayerConnected(playerid) || !gPlayer[playerid][pLoggedIn])
    {
        return;
    }
    if (gPlayer[playerid][pInvOpen])
    {
        gInvPlayer[playerid][invNearbyTickCount]++;
        if (gInvPlayer[playerid][invNearbyTickCount] >= 3)
        {
            gInvPlayer[playerid][invNearbyTickCount] = 0;
            Inv_SendNearbyPlayersToCef(playerid);
        }
    }
    if (gPlayer[playerid][pInvOpen] && (gInvPlayer[playerid][invOpenStorageId] > 0 || gInvPlayer[playerid][invLockerId]))
    {
        if (gInvPlayer[playerid][invLockerId] && gInvPlayer[playerid][invLockerUntil] && gettime() >= gInvPlayer[playerid][invLockerUntil])
        {
            Storage_CloseForPlayer(playerid);
            CefBridge_CloseInventory(playerid);
            Hud_Notify(playerid, "warning", "Loker", "Sewa berakhir. Barang tetap tersimpan.", 4000);
        }
        else if (gPlayer[playerid][pKnockedDown] || (IsPlayerInAnyVehicle(playerid) && !gInvPlayer[playerid][invGloveboxDbId]) || !Storage_IsPlayerWithinOpenAnchor(playerid))
        {
            Storage_CloseForPlayer(playerid);
            CefBridge_CloseInventory(playerid);
            Hud_Notify(playerid, "warning", "Loker", "Anda menjauh dari loker atau pingsan; tampilan loker ditutup.", 4000);
        }
    }
    if (gPlayer[playerid][pShopOpen])
    {
        if (gPlayer[playerid][pKnockedDown] || IsPlayerInAnyVehicle(playerid) || !Shop_IsPlayerNearOpenShop(playerid))
        {
            Shop_Close(playerid);
            Hud_Notify(playerid, "warning", "Warung", "Anda menjauh dari warung atau pingsan; tampilan toko ditutup.", 4000);
        }
    }
}

CMD:tas(playerid, const params[])
{
    #pragma unused params
    if (!gPlayer[playerid][pLoggedIn])
    {
        Hud_Notify(playerid, "error", "Tas", "Anda harus masuk terlebih dahulu.", 3800);
        return 1;
    }
    if (!gPlayer[playerid][pCefReady])
    {
        Hud_Notify(playerid, "error", "Tas", "CEF belum siap.", 3800);
        return 1;
    }
    if (gPlayer[playerid][pInvOpen])
    {
        Storage_CloseForPlayer(playerid);
        CefBridge_CloseInventory(playerid);
    }
    else
    {
        if (gPlayer[playerid][pShopOpen]) Shop_Close(playerid);
        if (gPlayer[playerid][pBankOpen]) Bank_Close(playerid);
        if (gPlayer[playerid][pAdminPanelOpen]) CefBridge_CloseAdmin(playerid);
        if (gPlayer[playerid][pTicketOpen]) CefBridge_CloseTicket(playerid);
        if (gPlayer[playerid][pVehicleUiOpen]) CefBridge_CloseVehicle(playerid);
        if (gPlayer[playerid][pJobUiOpen]) CefBridge_CloseJob(playerid);
        if (gPlayer[playerid][pFactionUiOpen]) CefBridge_CloseFaction(playerid);
        if (gPlayer[playerid][pCreditsOpen]) CefBridge_CloseCredits(playerid);
        if (gPlayer[playerid][pPhoneOpen]) CefBridge_ClosePhone(playerid);
        if (gPlayer[playerid][pWardrobeOpen]) CefBridge_CloseWardrobe(playerid);
        if (gPlayer[playerid][pRadialOpen]) CefBridge_CloseRadial(playerid);
        Storage_CloseForPlayer(playerid);
        CefBridge_OpenInventory(playerid);
    }
    return 1;
}
alias:tas("inv", "inventory")

public Inv_ToggleTasHotkey(playerid)
{
    if (!gPlayer[playerid][pLoggedIn] || !gPlayer[playerid][pCefReady] || gPlayer[playerid][pKnockedDown]) return 0;
    if (gPlayer[playerid][pInvOpen])
    {
        Storage_CloseForPlayer(playerid);
        CefBridge_CloseInventory(playerid);
        return 1;
    }
    if (gPlayer[playerid][pShopOpen]) Shop_Close(playerid);
    if (gPlayer[playerid][pBankOpen]) Bank_Close(playerid);
    if (gPlayer[playerid][pAdminPanelOpen]) CefBridge_CloseAdmin(playerid);
    if (gPlayer[playerid][pTicketOpen]) CefBridge_CloseTicket(playerid);
    if (gPlayer[playerid][pVehicleUiOpen]) CefBridge_CloseVehicle(playerid);
    if (gPlayer[playerid][pJobUiOpen]) CefBridge_CloseJob(playerid);
    if (gPlayer[playerid][pFactionUiOpen]) CefBridge_CloseFaction(playerid);
    if (gPlayer[playerid][pCreditsOpen]) CefBridge_CloseCredits(playerid);
    if (gPlayer[playerid][pPhoneOpen]) CefBridge_ClosePhone(playerid);
    if (gPlayer[playerid][pWardrobeOpen]) CefBridge_CloseWardrobe(playerid);
    if (gPlayer[playerid][pRadialOpen]) CefBridge_CloseRadial(playerid);
    Storage_CloseForPlayer(playerid);
    CefBridge_OpenInventory(playerid);
    return 1;
}

// =========================================================================
// API & Perintah Admin Inventory Atomik:
//   - Inv_AdminGrantItem / /beriitem (INV_RS_ADMIN_GRANT = 17, Lv 2+)
//   - Inv_AdminClearInventory / /clearinv (INV_RS_CLEAR = 9, Lv 3+)
// =========================================================================
static stock Inv_AdminReply(adminid, bool:fromPanel, bool:ok, const message[])
{
    if (!IsPlayerConnected(adminid))
    {
        return;
    }
    Hud_Notify(adminid, ok ? "success" : "error", "Admin Item", message, 4200);
    if (fromPanel || gPlayer[adminid][pAdminPanelOpen])
    {
        AdminPanel_SendFeedback(adminid, ok, message);
    }
}

stock bool:Inv_AdminGrantItem(adminid, targetid, itemId, qty, const reason[], bool:fromPanel = false)
{
    if (itemId == INV_ITEM_CASH) return false;
    if (!Econ_DbIsConnected())
    {
        Inv_AdminReply(adminid, fromPanel, false, "Koneksi database transaksi sedang tidak aktif.");
        return false;
    }
    if (targetid == INVALID_PLAYER_ID || !IsPlayerConnected(targetid) || !gPlayer[targetid][pLoggedIn] || gPlayer[targetid][pCharId] <= 0)
    {
        Inv_AdminReply(adminid, fromPanel, false, "Target tidak ditemukan atau belum masuk kota.");
        return false;
    }
    if (Inv_IsTxBusy(targetid))
    {
        Inv_AdminReply(adminid, fromPanel, false, "Target sedang menjalankan transaksi item/ekonomi. Coba sesaat lagi.");
        return false;
    }
    if (itemId <= 0 || itemId >= INV_MAX_CATALOG || !gItemCatalog[itemId][eItemExists])
    {
        Inv_AdminReply(adminid, fromPanel, false, "ID item tidak ditemukan di katalog database.");
        return false;
    }
    new maxAllow = gItemCatalog[itemId][eItemMaxStack];
    if (maxAllow > INV_SHOP_MAX_QTY_PER_BUY) maxAllow = INV_SHOP_MAX_QTY_PER_BUY;
    if (qty < 1 || qty > maxAllow)
    {
        new msg[96];
        format(msg, sizeof(msg), "Jumlah item harus antara 1 hingga %d.", maxAllow);
        Inv_AdminReply(adminid, fromPanel, false, msg);
        return false;
    }
    if (Inv_CalcPlayerWeight(targetid) + (qty * gItemCatalog[itemId][eItemWeightGram]) > INV_MAX_WEIGHT_GRAM)
    {
        Inv_AdminReply(adminid, fromPanel, false, "Tas target akan melebihi batas berat 85,00 kg.");
        return false;
    }

    new dstSlot = Inv_PickBestSlotForItem(targetid, itemId, qty);
    if (dstSlot == -1)
    {
        Inv_AdminReply(adminid, fromPanel, false, "Tas target penuh atau tidak ada slot stack yang muat.");
        return false;
    }

    new targetCharId = gPlayer[targetid][pCharId];
    new targetSeq = gInvPlayer[targetid][invSessionSeq];
    new adminName[MAX_PLAYER_NAME + 1], targetName[MAX_PLAYER_NAME + 1];
    Player_GetRpName(adminid, adminName, sizeof(adminName));
    Player_GetRpName(targetid, targetName, sizeof(targetName));
    new summary[224];
    if (reason[0] != '\0')
    {
        format(summary, sizeof(summary), "Admin %s beri %dx %s (#%d) ke %s -> slot %d — Alasan: %s",
            adminName, qty, gItemCatalog[itemId][eItemName], itemId, targetName, dstSlot, reason);
    }
    else
    {
        format(summary, sizeof(summary), "Admin %s beri %dx %s (#%d) ke %s -> slot %d",
            adminName, qty, gItemCatalog[itemId][eItemName], itemId, targetName, dstSlot);
    }

    gInvPlayer[targetid][invTxBusy] = true;
    new enqueueTick = Econ_TxTrackStart();

    static q[2560];
    new MySQL:tx = Econ_GetTxHandle();
    mysql_format(tx, q, sizeof(q),
        "ROLLBACK;START TRANSACTION;" \
        "SET @char_lock=NULL,@g_item=NULL,@item_weight=0,@max_stack=0,@cur_weight=0,@dst_item=NULL,@dst_qty=0,@can_fit=0,@ins_ok=0,@upd_ok=0,@ok=0,@reason=0;" \
        "SELECT id INTO @char_lock FROM characters WHERE id=%d FOR UPDATE;" \
        "SELECT id,weight_gram,max_stack INTO @g_item,@item_weight,@max_stack FROM items WHERE id=%d;" \
        "SELECT COALESCE(SUM(ci.quantity*it.weight_gram),0) INTO @cur_weight FROM character_inventory ci JOIN items it ON it.id=ci.item_id WHERE ci.character_id=%d FOR UPDATE;" \
        "SELECT item_id,quantity INTO @dst_item,@dst_qty FROM character_inventory WHERE character_id=%d AND slot=%d FOR UPDATE;" \
        "SET @can_fit=IF(@char_lock IS NOT NULL AND @g_item IS NOT NULL AND %d>=1 AND %d>=0 AND %d<%d AND (@cur_weight+(%d*@item_weight))<=%d AND ((@dst_item IS NULL AND %d<=LEAST(@max_stack,1000000000)) OR (@dst_item=@g_item AND (@dst_qty+%d)<=LEAST(@max_stack,1000000000))),1,0);" \
        "SET @reason=IF(@can_fit=1,0,IF(@g_item IS NULL,1,IF((@cur_weight+(%d*@item_weight))>%d,2,3)));" \
        "INSERT INTO character_inventory (character_id,slot,item_id,quantity) SELECT %d,%d,@g_item,%d FROM DUAL WHERE @can_fit=1 AND @dst_item IS NULL AND @g_item IS NOT NULL;" \
        "SET @ins_ok=ROW_COUNT();" \
        "UPDATE character_inventory SET quantity=quantity+%d WHERE character_id=%d AND slot=%d AND item_id=@g_item AND quantity=@dst_qty AND @can_fit=1 AND @ins_ok=0 AND @dst_item=@g_item AND (quantity+%d)<=LEAST(@max_stack,1000000000);" \
        "SET @upd_ok=ROW_COUNT();" \
        "SET @ok=IF((@ins_ok+@upd_ok)=1,1,0);" \
        "INSERT INTO audit_logs (category,action,actor_user_id,actor_char_id,target_user_id,target_char_id,summary) SELECT 'admin','giveitem',NULLIF(%d,0),NULLIF(%d,0),NULLIF(%d,0),%d,'%e' FROM DUAL WHERE @ok=1;" \
        "COMMIT;" \
        "SELECT @ok AS ok,@reason AS reason;",
        targetCharId, itemId, targetCharId, targetCharId, dstSlot,
        qty, dstSlot, dstSlot, INV_MAX_SLOTS, qty, INV_MAX_WEIGHT_GRAM, qty, qty,
        qty, INV_MAX_WEIGHT_GRAM,
        targetCharId, dstSlot, qty,
        qty, targetCharId, dstSlot, qty,
        gPlayer[adminid][pUserId], gPlayer[adminid][pCharId], gPlayer[targetid][pUserId], targetCharId, summary
    );

    mysql_tquery(tx, q, "OnAdminGrantItemDone", "iiiiiiiii",
        adminid, gInvPlayer[adminid][invSessionSeq], targetid, targetSeq, targetCharId, enqueueTick, itemId, qty, fromPanel ? 1 : 0);
    return true;
}

forward OnAdminGrantItemDone(adminid, adminSeq, targetid, targetSeq, targetCharId, enqueueTick, itemId, qty, fromPanel);
public OnAdminGrantItemDone(adminid, adminSeq, targetid, targetSeq, targetCharId, enqueueTick, itemId, qty, fromPanel)
{
    Econ_TxTrackEnd("OnAdminGrantItemDone", enqueueTick);

    if (!Econ_AssertResultSet("OnAdminGrantItemDone", INV_RS_ADMIN_GRANT))
    {
        Inv_IssueRollback(targetid, targetSeq, "Pemberian item dibatalkan karena kesalahan database.");
        if (IsPlayerConnected(adminid) && gInvPlayer[adminid][invSessionSeq] == adminSeq)
        {
            Inv_AdminReply(adminid, fromPanel != 0, false, "Pemberian item gagal di database (di-rollback).");
        }
        return 1;
    }

    new ok = 0, reason = 0;
    cache_get_value_name_int(0, "ok", ok);
    cache_get_value_name_int(0, "reason", reason);

    if (IsPlayerConnected(targetid) && gInvPlayer[targetid][invSessionSeq] == targetSeq)
    {
        gInvPlayer[targetid][invTxBusy] = false;
    }
    new liveTarget = Econ_FindOnlineByCharId(targetCharId);
    if (liveTarget != INVALID_PLAYER_ID)
    {
        gInvPlayer[liveTarget][invTxBusy] = false;
        Inv_LoadFromDb(liveTarget);
    }

    if (ok == 1)
    {
        new msg[144];
        new targetName[MAX_PLAYER_NAME + 1];
        if (liveTarget != INVALID_PLAYER_ID) Player_GetRpName(liveTarget, targetName, sizeof(targetName));
        else format(targetName, sizeof(targetName), "Karakter #%d", targetCharId);

        if (IsPlayerConnected(adminid) && gInvPlayer[adminid][invSessionSeq] == adminSeq)
        {
            format(msg, sizeof(msg), "Berhasil memberikan %dx %s kepada %s.", qty, gItemCatalog[itemId][eItemName], targetName);
            Inv_AdminReply(adminid, fromPanel != 0, true, msg);
            if (fromPanel != 0 && liveTarget != INVALID_PLAYER_ID && gPlayer[adminid][pAdminPanelOpen])
            {
                AdminPanel_SendPlayerInfo(adminid, liveTarget, targetCharId);
            }
        }
        if (liveTarget != INVALID_PLAYER_ID && liveTarget != adminid)
        {
            format(msg, sizeof(msg), "Anda menerima %dx %s dari admin.", qty, gItemCatalog[itemId][eItemName]);
            Hud_Notify(liveTarget, "success", "Item Diterima", msg, 4200);
        }
    }
    else if (IsPlayerConnected(adminid) && gInvPlayer[adminid][invSessionSeq] == adminSeq)
    {
        if (reason == 2) Inv_AdminReply(adminid, fromPanel != 0, false, "Gagal: tas target melebihi batas berat 85,00 kg.");
        else Inv_AdminReply(adminid, fromPanel != 0, false, "Gagal: slot tujuan target penuh atau sudah berubah.");
    }
    return 1;
}

stock bool:Inv_AdminClearInventory(adminid, targetid, const reason[], bool:fromPanel = false)
{
    if (!Econ_DbIsConnected())
    {
        Inv_AdminReply(adminid, fromPanel, false, "Koneksi database transaksi sedang tidak aktif.");
        return false;
    }
    if (targetid == INVALID_PLAYER_ID || !IsPlayerConnected(targetid) || !gPlayer[targetid][pLoggedIn] || gPlayer[targetid][pCharId] <= 0)
    {
        Inv_AdminReply(adminid, fromPanel, false, "Target tidak ditemukan atau belum masuk kota.");
        return false;
    }
    if (Inv_IsTxBusy(targetid))
    {
        Inv_AdminReply(adminid, fromPanel, false, "Target sedang menjalankan transaksi item/ekonomi.");
        return false;
    }

    new targetCharId = gPlayer[targetid][pCharId];
    new targetSeq = gInvPlayer[targetid][invSessionSeq];
    new adminName[MAX_PLAYER_NAME + 1], targetName[MAX_PLAYER_NAME + 1];
    Player_GetRpName(adminid, adminName, sizeof(adminName));
    Player_GetRpName(targetid, targetName, sizeof(targetName));
    new summary[224];
    if (reason[0] != '\0')
    {
        format(summary, sizeof(summary), "Admin %s mengosongkan seluruh isi tas %s (#%d) — Alasan: %s",
            adminName, targetName, targetCharId, reason);
    }
    else
    {
        format(summary, sizeof(summary), "Admin %s mengosongkan seluruh isi tas %s (#%d)",
            adminName, targetName, targetCharId);
    }

    gInvPlayer[targetid][invTxBusy] = true;
    new enqueueTick = Econ_TxTrackStart();

    static q[1024];
    new MySQL:tx = Econ_GetTxHandle();
    mysql_format(tx, q, sizeof(q),
        "ROLLBACK;START TRANSACTION;" \
        "SET @char_lock=NULL,@cleared=0;" \
        "SELECT id INTO @char_lock FROM characters WHERE id=%d FOR UPDATE;" \
        "DELETE FROM character_inventory WHERE character_id=%d AND item_id<>112;" \
        "SET @cleared=ROW_COUNT();" \
        "INSERT INTO audit_logs (category,action,actor_user_id,actor_char_id,target_user_id,target_char_id,summary) SELECT 'admin','clearinv',NULLIF(%d,0),NULLIF(%d,0),NULLIF(%d,0),%d,'%e' FROM DUAL WHERE @char_lock IS NOT NULL;" \
        "COMMIT;" \
        "SELECT @cleared AS cleared;",
        targetCharId, targetCharId,
        gPlayer[adminid][pUserId], gPlayer[adminid][pCharId], gPlayer[targetid][pUserId], targetCharId, summary
    );

    mysql_tquery(tx, q, "OnAdminClearInvDone", "iiiiiii",
        adminid, gInvPlayer[adminid][invSessionSeq], targetid, targetSeq, targetCharId, enqueueTick, fromPanel ? 1 : 0);
    return true;
}

forward OnAdminClearInvDone(adminid, adminSeq, targetid, targetSeq, targetCharId, enqueueTick, fromPanel);
public OnAdminClearInvDone(adminid, adminSeq, targetid, targetSeq, targetCharId, enqueueTick, fromPanel)
{
    Econ_TxTrackEnd("OnAdminClearInvDone", enqueueTick);

    if (!Econ_AssertResultSet("OnAdminClearInvDone", INV_RS_CLEAR))
    {
        Inv_IssueRollback(targetid, targetSeq, "Pengosongan tas gagal di database (di-rollback).");
        if (IsPlayerConnected(adminid) && gInvPlayer[adminid][invSessionSeq] == adminSeq)
        {
            Inv_AdminReply(adminid, fromPanel != 0, false, "Pengosongan tas gagal di database (di-rollback).");
        }
        return 1;
    }

    new cleared = 0;
    cache_get_value_name_int(0, "cleared", cleared);

    if (IsPlayerConnected(targetid) && gInvPlayer[targetid][invSessionSeq] == targetSeq)
    {
        gInvPlayer[targetid][invTxBusy] = false;
    }
    new liveTarget = Econ_FindOnlineByCharId(targetCharId);
    if (liveTarget != INVALID_PLAYER_ID)
    {
        gInvPlayer[liveTarget][invTxBusy] = false;
        Inv_LoadFromDb(liveTarget);
        if (liveTarget != adminid)
        {
            Hud_Notify(liveTarget, "warning", "Tas Dikosongkan", "Seluruh isi tas Anda telah dikosongkan oleh admin.", 4500);
        }
    }
    if (IsPlayerConnected(adminid) && gInvPlayer[adminid][invSessionSeq] == adminSeq)
    {
        new targetName[MAX_PLAYER_NAME + 1], msg[144];
        if (liveTarget != INVALID_PLAYER_ID) Player_GetRpName(liveTarget, targetName, sizeof(targetName));
        else format(targetName, sizeof(targetName), "Karakter #%d", targetCharId);
        format(msg, sizeof(msg), "Tas %s dikosongkan (%d slot dihapus).", targetName, cleared);
        Inv_AdminReply(adminid, fromPanel != 0, true, msg);
        if (fromPanel != 0 && liveTarget != INVALID_PLAYER_ID && gPlayer[adminid][pAdminPanelOpen])
        {
            AdminPanel_SendPlayerInfo(adminid, liveTarget, targetCharId);
        }
    }
    return 1;
}

CMD:beriitem(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn])
    {
        Hud_Notify(playerid, "error", "Admin Item", "Anda harus masuk terlebih dahulu.", 3800);
        return 1;
    }
    if (!Admin_HasActionPerm(playerid, ACT_ITEM_PANEL))
    {
        Admin_LogAuthDenied(playerid, "cmd:beriitem");
        Hud_Notify(playerid, "error", "Akses Ditolak", "Perintah ini khusus Admin (min. Moderator / Level 2).", 3800);
        return 1;
    }

    // Dukung 2 format: `/beriitem [targetid/nama] [item_id] [qty]` dan shorthand M1 `/beriitem [item_id] [qty]` (untuk diri sendiri)
    new targetid = INVALID_PLAYER_ID, itemId = 0, qty = 0;
    if (sscanf(params, "uii", targetid, itemId, qty))
    {
        targetid = playerid;
        if (sscanf(params, "ii", itemId, qty))
        {
            Hud_Notify(playerid, "info", "Penggunaan /beriitem", "/beriitem [id/nama] [item_id 1-8] [jumlah] (atau /beriitem [item_id] [jumlah]).", 4500);
            return 1;
        }
    }

    if (targetid != playerid && IsPlayerConnected(targetid) && !Admin_CanActOn(playerid, targetid, true))
    {
        Admin_LogHierarchyDenied(playerid, targetid, "beriitem");
        Hud_Notify(playerid, "error", "Admin Item", "Tidak dapat memberikan item ke admin dengan level setara atau lebih tinggi.", 3800);
        return 1;
    }

    Inv_AdminGrantItem(playerid, targetid, itemId, qty, "", false);
    return 1;
}

CMD:clearinv(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn])
    {
        Hud_Notify(playerid, "error", "Admin Item", "Anda harus masuk terlebih dahulu.", 3800);
        return 1;
    }
    if (!Admin_HasActionPerm(playerid, ACT_CLEAR_INV))
    {
        Admin_LogAuthDenied(playerid, "cmd:clearinv");
        Hud_Notify(playerid, "error", "Akses Ditolak", "Perintah ini khusus Senior Admin (Level 3+).", 3800);
        return 1;
    }
    new targetid;
    if (sscanf(params, "u", targetid))
    {
        Hud_Notify(playerid, "info", "Penggunaan /clearinv", "/clearinv [id/nama]", 4000);
        return 1;
    }
    if (targetid != playerid && IsPlayerConnected(targetid) && !Admin_CanActOn(playerid, targetid, true))
    {
        Admin_LogHierarchyDenied(playerid, targetid, "clearinv");
        Hud_Notify(playerid, "error", "Admin Item", "Tidak dapat mengosongkan tas admin dengan level setara atau lebih tinggi.", 3800);
        return 1;
    }
    Inv_AdminClearInventory(playerid, targetid, "", false);
    return 1;
}

// =========================================================================
// API Atomik Job & Pasar (Inv_JobGrantItem RS=17 & Inv_JobConsumeItem RS=13)
//   - Kontrak callback: forward OnMyJobInvDone(charId, playerid, ok, extraArg);
//   - 100% atomik melalui gEconDbHandle (Econ_GetTxHandle), bebas duplikasi.
// =========================================================================
stock bool:Inv_JobGrantItem(playerid, itemId, qty, const reason[], const onDoneCb[] = "", extraArg = 0)
{
    if (itemId == INV_ITEM_CASH) return false;
    if (playerid < 0 || playerid >= MAX_PLAYERS || !IsPlayerConnected(playerid)
        || !gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pCharId] <= 0)
    {
        return false;
    }
    if (!Econ_DbIsConnected() || Inv_IsTxBusy(playerid))
    {
        return false;
    }
    if (itemId <= 0 || itemId >= INV_MAX_CATALOG || !gItemCatalog[itemId][eItemExists])
    {
        return false;
    }
    new maxStack = gItemCatalog[itemId][eItemMaxStack];
    if (maxStack > INV_MAX_SLOT_QTY) maxStack = INV_MAX_SLOT_QTY;
    if (qty < 1 || qty > maxStack)
    {
        return false;
    }
    if (Inv_CalcPlayerWeight(playerid) + (qty * gItemCatalog[itemId][eItemWeightGram]) > INV_MAX_WEIGHT_GRAM)
    {
        Hud_Notify(playerid, "warning", "Tas Penuh", "Berat tas melebihi 85,00 kg. Kosongkan atau jual barang di Pasar terlebih dahulu.", 4200);
        return false;
    }

    new dstSlot = Inv_PickBestSlotForItem(playerid, itemId, qty);
    if (dstSlot == -1)
    {
        Hud_Notify(playerid, "warning", "Tas Penuh", "Tidak ada slot kosong atau ruang tumpukan di tas Anda.", 4200);
        return false;
    }

    new charId = gPlayer[playerid][pCharId];
    new seq = gInvPlayer[playerid][invSessionSeq];
    new cleanReason[96], summary[160];
    Inv_SanitizeText(reason, cleanReason, sizeof(cleanReason));
    if (cleanReason[0] == '\0') format(cleanReason, sizeof(cleanReason), "Hasil pekerjaan");
    format(summary, sizeof(summary), "Job grant %dx %s (#%d) -> slot %d (%s)",
        qty, gItemCatalog[itemId][eItemName], itemId, dstSlot, cleanReason);

    gInvPlayer[playerid][invTxBusy] = true;
    new enqueueTick = Econ_TxTrackStart();

    static q[2560];
    new MySQL:tx = Econ_GetTxHandle();
    mysql_format(tx, q, sizeof(q),
        "ROLLBACK;START TRANSACTION;" \
        "SET @char_lock=NULL,@g_item=NULL,@item_weight=0,@max_stack=0,@cur_weight=0,@dst_item=NULL,@dst_qty=0,@can_fit=0,@ins_ok=0,@upd_ok=0,@ok=0,@reason=0;" \
        "SELECT id INTO @char_lock FROM characters WHERE id=%d FOR UPDATE;" \
        "SELECT id,weight_gram,max_stack INTO @g_item,@item_weight,@max_stack FROM items WHERE id=%d;" \
        "SELECT COALESCE(SUM(ci.quantity*it.weight_gram),0) INTO @cur_weight FROM character_inventory ci JOIN items it ON it.id=ci.item_id WHERE ci.character_id=%d FOR UPDATE;" \
        "SELECT item_id,quantity INTO @dst_item,@dst_qty FROM character_inventory WHERE character_id=%d AND slot=%d FOR UPDATE;" \
        "SET @can_fit=IF(@char_lock IS NOT NULL AND @g_item IS NOT NULL AND %d>=1 AND %d>=0 AND %d<%d AND (@cur_weight+(%d*@item_weight))<=%d AND ((@dst_item IS NULL AND %d<=LEAST(@max_stack,1000000000)) OR (@dst_item=@g_item AND (@dst_qty+%d)<=LEAST(@max_stack,1000000000))),1,0);" \
        "SET @reason=IF(@can_fit=1,0,IF(@g_item IS NULL,1,IF((@cur_weight+(%d*@item_weight))>%d,2,3)));" \
        "INSERT INTO character_inventory (character_id,slot,item_id,quantity) SELECT %d,%d,@g_item,%d FROM DUAL WHERE @can_fit=1 AND @dst_item IS NULL AND @g_item IS NOT NULL;" \
        "SET @ins_ok=ROW_COUNT();" \
        "UPDATE character_inventory SET quantity=quantity+%d WHERE character_id=%d AND slot=%d AND item_id=@g_item AND quantity=@dst_qty AND @can_fit=1 AND @ins_ok=0 AND @dst_item=@g_item AND (quantity+%d)<=LEAST(@max_stack,1000000000);" \
        "SET @upd_ok=ROW_COUNT();" \
        "SET @ok=IF((@ins_ok+@upd_ok)=1,1,0);" \
        "INSERT INTO audit_logs (category,action,actor_user_id,actor_char_id,target_user_id,target_char_id,summary) SELECT 'job','job_grant',NULLIF(%d,0),%d,NULL,NULL,'%e' FROM DUAL WHERE @ok=1;" \
        "COMMIT;" \
        "SELECT @ok AS ok,@reason AS reason;",
        charId, itemId, charId, charId, dstSlot,
        qty, dstSlot, dstSlot, INV_MAX_SLOTS, qty, INV_MAX_WEIGHT_GRAM, qty, qty,
        qty, INV_MAX_WEIGHT_GRAM,
        charId, dstSlot, qty,
        qty, charId, dstSlot, qty,
        gPlayer[playerid][pUserId], charId, summary
    );

    mysql_tquery(tx, q, "OnInvJobGrantDone", "iiiiis",
        charId, playerid, seq, enqueueTick, extraArg, onDoneCb);
    return true;
}

forward OnInvJobGrantDone(charId, origPid, seq, enqueueTick, extraArg, const onDoneCb[]);
public OnInvJobGrantDone(charId, origPid, seq, enqueueTick, extraArg, const onDoneCb[])
{
    Econ_TxTrackEnd("OnInvJobGrantDone", enqueueTick);
    new livePid = Econ_FindOnlineByCharId(charId);

    if (!Econ_AssertResultSet("OnInvJobGrantDone", INV_RS_JOB_GRANT))
    {
        Inv_IssueRollback(origPid, seq, "Gagal menambahkan hasil kerja karena kesalahan database.");
        if (onDoneCb[0] != '\0')
        {
            CallLocalFunction(onDoneCb, "iiii", charId, livePid, 0, extraArg);
        }
        return 1;
    }

    new ok = 0, reason = 0;
    cache_get_value_name_int(0, "ok", ok);
    cache_get_value_name_int(0, "reason", reason);

    if (origPid != INVALID_PLAYER_ID && IsPlayerConnected(origPid) && gInvPlayer[origPid][invSessionSeq] == seq)
    {
        gInvPlayer[origPid][invTxBusy] = false;
    }
    if (livePid != INVALID_PLAYER_ID)
    {
        gInvPlayer[livePid][invTxBusy] = false;
        Inv_LoadFromDb(livePid);
        if (ok != 1)
        {
            if (reason == 2) Hud_Notify(livePid, "warning", "Tas Penuh", "Gagal menerima item: batas berat 85,00 kg tercapai.", 4000);
            else Hud_Notify(livePid, "warning", "Tas Penuh", "Gagal menerima item: slot tas penuh atau berubah.", 4000);
        }
    }
    if (onDoneCb[0] != '\0')
    {
        CallLocalFunction(onDoneCb, "iiii", charId, livePid, (ok == 1) ? 1 : 0, extraArg);
    }
    return 1;
}

stock bool:Inv_JobConsumeItem(playerid, slot, itemId, qty, const reason[], const onDoneCb[] = "", extraArg = 0)
{
    if (itemId == INV_ITEM_CASH) return false;
    if (playerid < 0 || playerid >= MAX_PLAYERS || !IsPlayerConnected(playerid)
        || !gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pCharId] <= 0)
    {
        return false;
    }
    if (!Econ_DbIsConnected() || Inv_IsTxBusy(playerid))
    {
        return false;
    }
    if (slot < 0 || slot >= INV_MAX_SLOTS || itemId <= 0 || itemId >= INV_MAX_CATALOG || qty < 1)
    {
        return false;
    }
    if (gPlayerInv[playerid][slot][invItemId] != itemId || gPlayerInv[playerid][slot][invQty] < qty)
    {
        return false;
    }

    new charId = gPlayer[playerid][pCharId];
    new seq = gInvPlayer[playerid][invSessionSeq];
    new cleanReason[96], summary[160];
    Inv_SanitizeText(reason, cleanReason, sizeof(cleanReason));
    if (cleanReason[0] == '\0') format(cleanReason, sizeof(cleanReason), "Proses pekerjaan / pasar");
    format(summary, sizeof(summary), "Job consume %dx %s (#%d) slot %d (%s)",
        qty, gItemCatalog[itemId][eItemName], itemId, slot, cleanReason);

    gInvPlayer[playerid][invTxBusy] = true;
    new enqueueTick = Econ_TxTrackStart();

    static q[1792];
    new MySQL:tx = Econ_GetTxHandle();
    mysql_format(tx, q, sizeof(q),
        "ROLLBACK;START TRANSACTION;" \
        "SET @char_lock=NULL,@s_item=NULL,@s_qty=0,@del_ok=0,@upd_ok=0,@ok=0;" \
        "SELECT id INTO @char_lock FROM characters WHERE id=%d FOR UPDATE;" \
        "SELECT item_id,quantity INTO @s_item,@s_qty FROM character_inventory WHERE character_id=%d AND slot=%d FOR UPDATE;" \
        "DELETE FROM character_inventory WHERE character_id=%d AND slot=%d AND item_id=@s_item AND item_id=%d AND quantity=@s_qty AND quantity=%d;" \
        "SET @del_ok=ROW_COUNT();" \
        "UPDATE character_inventory SET quantity=quantity-%d WHERE character_id=%d AND slot=%d AND item_id=@s_item AND item_id=%d AND quantity=@s_qty AND quantity>%d AND @del_ok=0;" \
        "SET @upd_ok=ROW_COUNT();" \
        "SET @ok=IF((@del_ok+@upd_ok)=1,1,0);" \
        "INSERT INTO audit_logs (category,action,actor_user_id,actor_char_id,target_user_id,target_char_id,summary) SELECT 'job','job_consume',NULLIF(%d,0),%d,NULL,NULL,'%e' FROM DUAL WHERE @ok=1;" \
        "COMMIT;" \
        "SELECT @ok AS ok,COALESCE(@s_item,0) AS item_id;",
        charId, charId, slot,
        charId, slot, itemId, qty,
        qty, charId, slot, itemId, qty,
        gPlayer[playerid][pUserId], charId, summary
    );

    mysql_tquery(tx, q, "OnInvJobConsumeDone", "iiiiiiis",
        charId, playerid, seq, enqueueTick, slot, qty, extraArg, onDoneCb);
    return true;
}

forward OnInvJobConsumeDone(charId, origPid, seq, enqueueTick, slot, qty, extraArg, const onDoneCb[]);
public OnInvJobConsumeDone(charId, origPid, seq, enqueueTick, slot, qty, extraArg, const onDoneCb[])
{
    Econ_TxTrackEnd("OnInvJobConsumeDone", enqueueTick);
    new livePid = Econ_FindOnlineByCharId(charId);

    if (!Econ_AssertResultSet("OnInvJobConsumeDone", INV_RS_JOB_CONSUME))
    {
        Inv_IssueRollback(origPid, seq, "Gagal memproses item karena kesalahan database.");
        if (onDoneCb[0] != '\0')
        {
            CallLocalFunction(onDoneCb, "iiii", charId, livePid, 0, extraArg);
        }
        return 1;
    }

    new ok = 0;
    cache_get_value_name_int(0, "ok", ok);

    if (origPid != INVALID_PLAYER_ID && IsPlayerConnected(origPid) && gInvPlayer[origPid][invSessionSeq] == seq)
    {
        gInvPlayer[origPid][invTxBusy] = false;
    }
    if (livePid != INVALID_PLAYER_ID)
    {
        gInvPlayer[livePid][invTxBusy] = false;
        if (ok == 1 && slot >= 0 && slot < INV_MAX_SLOTS && gPlayerInv[livePid][slot][invQty] >= qty)
        {
            gPlayerInv[livePid][slot][invQty] -= qty;
            if (gPlayerInv[livePid][slot][invQty] <= 0)
            {
                gPlayerInv[livePid][slot][invItemId] = 0;
                gPlayerInv[livePid][slot][invQty] = 0;
            }
        }
        Inv_LoadFromDb(livePid);
    }
    if (onDoneCb[0] != '\0')
    {
        CallLocalFunction(onDoneCb, "iiii", charId, livePid, (ok == 1) ? 1 : 0, extraArg);
    }
    return 1;
}

public Inv_GrantCardItem(playerid, itemId)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS || !IsPlayerConnected(playerid) || !gPlayer[playerid][pLoggedIn]) return 0;
    if (itemId < INV_ITEM_CARD_KTP || itemId > INV_ITEM_CARD_HUNT) return 0;
    new idx = itemId - INV_ITEM_CARD_KTP;
    gInvPlayer[playerid][invCardSyncTried][idx] = false;
    if (Inv_CountItem(playerid, itemId) > 0) return 1;
    if (!Inv_IsTxBusy(playerid) && Econ_DbIsConnected())
    {
        gInvPlayer[playerid][invCardSyncTried][idx] = true;
        if (!Inv_JobGrantItem(playerid, itemId, 1, "Penerbitan Kartu Identitas", "", 0))
        {
            gInvPlayer[playerid][invCardSyncTried][idx] = false;
        }
    }
    else
    {
        Inv_LoadFromDb(playerid);
    }
    return 1;
}

public Inv_SyncIdentityCards(playerid)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS || !IsPlayerConnected(playerid) || !gPlayer[playerid][pLoggedIn]
        || gPlayer[playerid][pCharId] <= 0 || Inv_IsTxBusy(playerid) || !Econ_DbIsConnected())
    {
        return 0;
    }

    static const cardIds[4] = { INV_ITEM_CARD_KTP, INV_ITEM_CARD_SIM, INV_ITEM_CARD_BPJS, INV_ITEM_CARD_HUNT };
    new bool:owned[4];
    owned[0] = gPlayer[playerid][pHasKtp];
    owned[1] = gPlayer[playerid][pHasSim];
    owned[2] = gPlayer[playerid][pHasBpjs];
    owned[3] = gPlayer[playerid][pHasHuntLicense];

    for (new i = 0; i < 4; i++)
    {
        new cid = cardIds[i];
        if (!owned[i] || gInvPlayer[playerid][invCardSyncTried][i]) continue;
        if (!gItemCatalog[cid][eItemExists]) continue;
        if (Inv_CountItem(playerid, cid) > 0)
        {
            gInvPlayer[playerid][invCardSyncTried][i] = true;
            continue;
        }
        gInvPlayer[playerid][invCardSyncTried][i] = true;
        Inv_JobGrantItem(playerid, cid, 1, "Sinkron Kartu Identitas", "", 0);
        return 1;
    }
    return 1;
}
