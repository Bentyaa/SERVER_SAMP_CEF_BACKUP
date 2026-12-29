#if defined _SRC_VEHICLES_ADVANCED_INC
    #endinput
#endif
#define _SRC_VEHICLES_ADVANCED_INC

// Sistem Kendaraan Lanjutan (Fase 2B):
//   - Jual Kendaraan P2P (`/sellveh` + modal konfirmasi CEF `vehicle` 1010 + transfer kepemilikan & dana atomik `Econ_*`).
//   - Impound SAPD (`/impound` + `ox_target` hitbox kendaraan + NPC Loket Impound + tebus via UI Garasi `1017` `Econ_Charge`).
//   - Plat Nomor Resmi SAPD (`/giveplate` dengan `plate_expires_at` 30 hari).
//   - Utilitas: `/eject`, `/windows`, `/createpv`, `/deletepv`, `/setfuel`, `/gotoimpound`.
//   - 0 SendClientMessage, 0 %s di mysql_format, 0 mysql_query sinkron, 0 gettime(), 0 marker kerucut merah.

#define VEH_SELL_MIN_PRICE          100
#define VEH_SELL_MAX_PRICE          50000000
#define VEH_SELL_OFFER_TIMEOUT_MS   90000
#define VEH_IMPOUND_MIN_FEE         250
#define VEH_IMPOUND_MAX_FEE         25000

enum E_VEH_SELL_OFFER
{
    bool:soActive,
    soSeq,
    soSellerPid,
    soSellerCharId,
    soSellerName[33],
    soVehDbId,
    soSampVehId,
    soModel,
    soVehName[49],
    soPlate[17],
    soPrice,
    soEngineUpg,
    soBodyUpg,
    soNeon,
    soModCount,
    soCreatedTick,
    bool:soTxBusy,
    E_ECON_WALLET:soWallet
};

enum E_VEH_IMPOUND_PEND
{
    bool:ipBusy,
    ipVehDbId,
    ipFee,
    ipReason[161]
};

static gSellOffer[MAX_PLAYERS][E_VEH_SELL_OFFER];
static gImpoundPend[MAX_PLAYERS][E_VEH_IMPOUND_PEND];
static bool:gImpoundReleaseBusy[MAX_PLAYERS];
static gImpoundReleaseVehId[MAX_PLAYERS];
static gImpoundReleaseFee[MAX_PLAYERS];

static STREAMER_TAG_ACTOR:gImpoundNpcActor = STREAMER_TAG_ACTOR:INVALID_STREAMER_ID;
static STREAMER_TAG_3D_TEXT_LABEL:gImpoundNpcLabel = STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID;

forward OnVehImpoundProgressDone(playerid, vid, vehDbId);
forward OnVehImpoundReleasePaid(charId, playerid, bool:ok, vehDbId);
forward OnVehSellBuyerCharged(charId, playerid, bool:ok, offerSeq);
forward OnVehSellDbTransferred(buyerPid, buyerCharId, sellerPid, sellerCharId, vehDbId, price, E_ECON_WALLET:wallet);
forward OnAdminCreatePvInserted(adminid, targetPid, targetCharId, model, c1, c2, const vName[]);
forward VehAdv_OnEconDbErrorRecovery();

// =========================================================================
// 1. Inisialisasi NPC Loket Impound SAPD & Reset Player
// =========================================================================
stock VehAdv_InitAll()
{
    for (new p = 0; p < MAX_PLAYERS; p++)
    {
        VehAdv_ResetPlayer(p);
    }

    gImpoundNpcActor = CreateDynamicActor(
        VEH_IMPOUND_NPC_SKIN,
        VEH_IMPOUND_NPC_X, VEH_IMPOUND_NPC_Y, VEH_IMPOUND_NPC_Z, VEH_IMPOUND_NPC_A,
        true, 100.0, 0, 0, -1, 50.0
    );
    gImpoundNpcLabel = CreateDynamic3DTextLabel(
        "{38BDF8}LOKET IMPOUND SAPD\n{F8FAFC}Petugas Penyitaan Kendaraan\n{CBD5E1}Tahan ALT dan klik kanan pada petugas atau /tebusimpound",
        0xF8FAFCFF,
        VEH_IMPOUND_NPC_X, VEH_IMPOUND_NPC_Y, VEH_IMPOUND_NPC_Z + 1.05,
        14.0, INVALID_PLAYER_ID, INVALID_VEHICLE_ID, 0, 0, 0
    );
}

stock VehAdv_DestroyAll()
{
    if (gImpoundNpcActor != STREAMER_TAG_ACTOR:INVALID_STREAMER_ID)
    {
        DestroyDynamicActor(gImpoundNpcActor);
        gImpoundNpcActor = STREAMER_TAG_ACTOR:INVALID_STREAMER_ID;
    }
    if (gImpoundNpcLabel != STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID)
    {
        DestroyDynamic3DTextLabel(gImpoundNpcLabel);
        gImpoundNpcLabel = STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID;
    }
}

stock VehAdv_ResetPlayer(playerid)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS) return;
    gSellOffer[playerid][soActive] = false;
    gSellOffer[playerid][soSeq]++;
    gSellOffer[playerid][soSellerPid] = INVALID_PLAYER_ID;
    gSellOffer[playerid][soSellerCharId] = 0;
    gSellOffer[playerid][soSellerName][0] = '\0';
    gSellOffer[playerid][soVehDbId] = 0;
    gSellOffer[playerid][soSampVehId] = INVALID_VEHICLE_ID;
    gSellOffer[playerid][soPrice] = 0;
    gSellOffer[playerid][soTxBusy] = false;

    gImpoundPend[playerid][ipBusy] = false;
    gImpoundPend[playerid][ipVehDbId] = 0;
    gImpoundPend[playerid][ipFee] = 0;
    gImpoundPend[playerid][ipReason][0] = '\0';

    gImpoundReleaseBusy[playerid] = false;
    gImpoundReleaseVehId[playerid] = 0;
    gImpoundReleaseFee[playerid] = 0;
}

stock VehAdv_OnPlayerDisconnect(playerid)
{
    // Batalkan penawaran jual yang dikirim oleh pemain yang disconnect
    for (new idx = 0; idx < gConnectedCount; idx++)
    {
        new other = gConnectedPlayers[idx];
        if (other != playerid && IsPlayerConnected(other) && gSellOffer[other][soActive] && gSellOffer[other][soSellerPid] == playerid)
        {
            gSellOffer[other][soActive] = false;
            if (gPlayer[other][pVehicleUiOpen] && gVehPlayer[other][vpUiMode] == VEH_UI_SELL_OFFER)
            {
                CefBridge_CloseVehicle(other);
            }
            Hud_Notify(other, "warning", "Penawaran Batal", "Penjual kendaraan terputus dari server; penawaran dibatalkan.", 4000);
        }
    }
    VehAdv_ResetPlayer(playerid);
}

public VehAdv_OnEconDbErrorRecovery()
{
    for (new i = 0; i < MAX_PLAYERS; i++)
    {
        if (gSellOffer[i][soTxBusy])
        {
            gSellOffer[i][soTxBusy] = false;
            gSellOffer[i][soActive] = false;
            if (IsPlayerConnected(i))
            {
                Veh_SendUiFeedback(i, false, "Transaksi jual beli kendaraan dibatalkan karena pemulihan koneksi database.");
            }
        }
        if (gImpoundReleaseBusy[i])
        {
            gImpoundReleaseBusy[i] = false;
            if (IsPlayerConnected(i))
            {
                Veh_SendUiFeedback(i, false, "Transaksi tebus Impound dibatalkan karena pemulihan koneksi database.");
            }
        }
    }
    return 1;
}

stock bool:VehAdv_IsNearImpoundLot(playerid, Float:range = 4.8)
{
    if (GetPlayerInterior(playerid) != 0 || GetPlayerVirtualWorld(playerid) != 0) return false;
    return IsPlayerInRangeOfPoint(playerid, range, VEH_IMPOUND_NPC_X, VEH_IMPOUND_NPC_Y, VEH_IMPOUND_NPC_Z);
}

stock bool:VehAdv_OpenImpoundUi(playerid)
{
    if (!VehAdv_IsNearImpoundLot(playerid, 6.0))
    {
        Hud_Notify(playerid, "warning", "Loket Impound SAPD", "Datangi Petugas Impound di halaman Kantor Polisi SAPD Verona.", 4200);
        return false;
    }
    return VehCef_OpenMode(playerid, VEH_UI_IMPOUND, -1);
}

// =========================================================================
// 2. Impound SAPD (Penyitaan via /impound atau ox_target + Tebus Atomik)
// =========================================================================
stock bool:VehAdv_StartImpound(officerid, vid, fee, const reason[])
{
    if (!gPlayer[officerid][pLoggedIn] || gPlayer[officerid][pKnockedDown]) return false;
    if (gPlayer[officerid][pFactionId] != FACTION_SAPD || !gFactionPlayer[officerid][fpDuty])
    {
        Hud_Notify(officerid, "error", "Impound SAPD", "Hanya petugas Kepolisian SAPD yang sedang On-Duty dapat menyita kendaraan.", 4200);
        return false;
    }
    if (IsPlayerInAnyVehicle(officerid))
    {
        Hud_Notify(officerid, "warning", "Impound SAPD", "Turun dari kendaraan terlebih dahulu untuk mendata penyitaan.", 3800);
        return false;
    }
    if (ProgressBar_IsActive(officerid) || gImpoundPend[officerid][ipBusy])
    {
        Hud_Notify(officerid, "warning", "Impound SAPD", "Selesaikan aktivitas Anda sebelumnya terlebih dahulu.", 3600);
        return false;
    }
    if (vid <= 0 || vid >= MAX_VEHICLES || !gVehRuntime[vid][vrActive] || !IsValidVehicle(vid))
    {
        Hud_Notify(officerid, "warning", "Impound SAPD", "Tidak ada kendaraan valid di dekat Anda.", 3800);
        return false;
    }
    if (gVehRuntime[vid][vrType] != VEH_TYPE_OWNED || gVehRuntime[vid][vrDbId] <= 0)
    {
        Hud_Notify(officerid, "warning", "Impound SAPD", "Hanya kendaraan pribadi warga yang dapat dimasukkan ke Impound SAPD.", 4200);
        return false;
    }
    new Float:px, Float:py, Float:pz;
    GetPlayerPos(officerid, px, py, pz);
    if (GetVehicleDistanceFromPoint(vid, px, py, pz) > 6.0)
    {
        Hud_Notify(officerid, "warning", "Impound SAPD", "Dekati kendaraan target (maksimal 6 meter).", 3600);
        return false;
    }
    if (fee < VEH_IMPOUND_MIN_FEE || fee > VEH_IMPOUND_MAX_FEE)
    {
        new msg[96];
        format(msg, sizeof(msg), "Biaya tebus Impound harus antara $%d sampai $%d.", VEH_IMPOUND_MIN_FEE, VEH_IMPOUND_MAX_FEE);
        Hud_Notify(officerid, "error", "Impound SAPD", msg, 4000);
        return false;
    }
    if (strlen(reason) < 3 || strlen(reason) > 120)
    {
        Hud_Notify(officerid, "error", "Impound SAPD", "Alasan penyitaan wajib diisi (3-120 karakter).", 4000);
        return false;
    }

    gImpoundPend[officerid][ipBusy] = true;
    gImpoundPend[officerid][ipVehDbId] = gVehRuntime[vid][vrDbId];
    gImpoundPend[officerid][ipFee] = fee;
    format(gImpoundPend[officerid][ipReason], 161, "%s", reason);

    ApplyAnimation(officerid, "COP_AMBIENT", "Copbrowse_loop", 4.1, true, false, false, false, 0, SYNC_ALL);
    ProgressBar_Start(officerid, "Mendata & Menyita Kendaraan (Impound SAPD)...", 5000, "OnVehImpoundProgressDone", vid, gVehRuntime[vid][vrDbId], true);
    return true;
}

public OnVehImpoundProgressDone(playerid, vid, vehDbId)
{
    gImpoundPend[playerid][ipBusy] = false;
    if (!IsPlayerConnected(playerid) || gPlayer[playerid][pKnockedDown]) return 1;
    ClearAnimations(playerid, SYNC_ALL);

    if (vid <= 0 || vid >= MAX_VEHICLES || !gVehRuntime[vid][vrActive] || gVehRuntime[vid][vrDbId] != vehDbId || !IsValidVehicle(vid))
    {
        Hud_Notify(playerid, "warning", "Impound SAPD", "Kendaraan target sudah tidak tersedia.", 3800);
        return 1;
    }
    new Float:px, Float:py, Float:pz;
    GetPlayerPos(playerid, px, py, pz);
    if (GetVehicleDistanceFromPoint(vid, px, py, pz) > 8.5)
    {
        Hud_Notify(playerid, "warning", "Impound SAPD", "Anda terlalu jauh dari kendaraan saat penyitaan selesai.", 3800);
        return 1;
    }

    new fee = gImpoundPend[playerid][ipFee];
    new reason[161];
    format(reason, sizeof(reason), "%s", gImpoundPend[playerid][ipReason]);
    new ownerPid = gVehRuntime[vid][vrOwnerPid];
    new ownerCharId = gVehRuntime[vid][vrOwnerCharId];
    new vName[49], plate[17];
    Veh_GetModelName(gVehRuntime[vid][vrModel], vName, sizeof(vName));
    format(plate, sizeof(plate), "%s", gVehRuntime[vid][vrPlate]);

    // Keluarkan penumpang bila masih ada
    for (new idx = 0; idx < gConnectedCount; idx++)
    {
        new p = gConnectedPlayers[idx];
        if (IsPlayerConnected(p) && IsPlayerInVehicle(p, vid))
        {
            RemovePlayerFromVehicle(p);
        }
    }

    // Simpan status impound ke DB & despawn kendaraan fisik
    if (Db_IsConnected())
    {
        new q[512];
        mysql_format(gDbHandle, q, sizeof(q),
            "UPDATE vehicles SET is_impounded=1, impound_reason='%e', impound_fee=%d, impounded_at=NOW(), parked_garage_id=NULL WHERE id=%d AND sold_at IS NULL",
            reason, fee, vehDbId);
        mysql_tquery(gDbHandle, q);
    }

    DestroyVehicle(vid);
    Veh_ClearRuntime(vid);

    if (ownerPid >= 0 && ownerPid < MAX_PLAYERS && IsPlayerConnected(ownerPid) && gPlayer[ownerPid][pCharId] == ownerCharId)
    {
        new slot = Veh_FindOwnedSlotByDbId(ownerPid, vehDbId);
        if (slot != -1)
        {
            gPlayerOwnedVeh[ownerPid][slot][ovImpounded] = true;
            format(gPlayerOwnedVeh[ownerPid][slot][ovImpoundReason], 161, "%s", reason);
            gPlayerOwnedVeh[ownerPid][slot][ovImpoundFee] = fee;
            gPlayerOwnedVeh[ownerPid][slot][ovParkedGarageId] = 0;
            gPlayerOwnedVeh[ownerPid][slot][ovSampVehId] = INVALID_VEHICLE_ID;
        }
        new oMsg[200];
        format(oMsg, sizeof(oMsg), "%s [%s] Anda disita SAPD! Alasan: %s · Biaya tebus: $%d di Loket Impound Kantor Polisi.", vName, plate, reason, fee);
        Hud_Notify(ownerPid, "error", "Kendaraan Disita (Impound)", oMsg, 7000);
    }

    new summary[192], pdMsg[160];
    format(summary, sizeof(summary), "Impound %s [%s] (DB #%d) biaya $%d: %s", vName, plate, vehDbId, fee, reason);
    Db_AuditLog("faction", "sapd_impound", gPlayer[playerid][pUserId], gPlayer[playerid][pCharId], 0, ownerCharId, summary);
    FactionCore_LogDutyActivity(FACTION_SAPD, playerid, "impound", summary);

    format(pdMsg, sizeof(pdMsg), "Berhasil menyita %s [%s] ke Impound SAPD (tebus $%d).", vName, plate, fee);
    Hud_Notify(playerid, "success", "Impound SAPD", pdMsg, 4500);
    return 1;
}

public VehAdv_ReleaseImpound(playerid, vehDbId, E_ECON_WALLET:wallet)
{
    if (!VehAdv_IsNearImpoundLot(playerid, 6.5))
    {
        Veh_SendUiFeedback(playerid, false, "Anda harus berada di dekat Loket Impound SAPD.");
        return 0;
    }
    if (gImpoundReleaseBusy[playerid])
    {
        Veh_SendUiFeedback(playerid, false, "Transaksi tebus Impound sebelumnya masih diproses.");
        return 0;
    }
    new slot = Veh_FindOwnedSlotByDbId(playerid, vehDbId);
    if (slot == -1 || !gPlayerOwnedVeh[playerid][slot][ovImpounded])
    {
        Veh_SendUiFeedback(playerid, false, "Kendaraan tersebut tidak sedang berada di Impound SAPD.");
        return 0;
    }

    new fee = gPlayerOwnedVeh[playerid][slot][ovImpoundFee];
    if (fee < 0) fee = 0;

    if (fee == 0)
    {
        VehAdv_CompleteImpoundRelease(playerid, slot, vehDbId, 0);
        return 1;
    }

    new avail = (wallet == ECON_WALLET_BANK) ? gPlayer[playerid][pBank] : gPlayer[playerid][pCash];
    if (avail < fee)
    {
        new msg[128];
        format(msg, sizeof(msg), "Saldo %s tidak cukup untuk menebus Impound ($%d).",
            (wallet == ECON_WALLET_BANK) ? "Rekening Bank" : "Uang Tunai", fee);
        Veh_SendUiFeedback(playerid, false, msg);
        return 0;
    }

    gImpoundReleaseBusy[playerid] = true;
    gImpoundReleaseVehId[playerid] = vehDbId;
    gImpoundReleaseFee[playerid] = fee;

    new reason[96];
    format(reason, sizeof(reason), "Tebus Impound %s [%s]", gPlayerOwnedVeh[playerid][slot][ovName], gPlayerOwnedVeh[playerid][slot][ovPlate]);
    if (!Econ_Charge(playerid, wallet, fee, "impound_release", "SAPD Impound", reason, "OnVehImpoundReleasePaid", vehDbId))
    {
        gImpoundReleaseBusy[playerid] = false;
        Veh_SendUiFeedback(playerid, false, "Gagal memulai transaksi pembayaran Impound.");
        return 0;
    }
    return 1;
}

public OnVehImpoundReleasePaid(charId, playerid, bool:ok, vehDbId)
{
    #pragma unused charId
    if (playerid == INVALID_PLAYER_ID || !IsPlayerConnected(playerid)) return 1;
    gImpoundReleaseBusy[playerid] = false;

    if (!ok)
    {
        Veh_SendUiFeedback(playerid, false, "Pembayaran tebus Impound ditolak (saldo tidak mencukupi).");
        return 1;
    }

    new slot = Veh_FindOwnedSlotByDbId(playerid, vehDbId);
    if (slot == -1)
    {
        Veh_SendUiFeedback(playerid, false, "Data kendaraan berubah saat penebusan.");
        return 1;
    }
    VehAdv_CompleteImpoundRelease(playerid, slot, vehDbId, gImpoundReleaseFee[playerid]);
    return 1;
}

static stock VehAdv_CompleteImpoundRelease(playerid, slot, vehDbId, feePaid)
{
    gPlayerOwnedVeh[playerid][slot][ovImpounded] = false;
    gPlayerOwnedVeh[playerid][slot][ovImpoundReason][0] = '\0';
    gPlayerOwnedVeh[playerid][slot][ovImpoundFee] = 0;
    gPlayerOwnedVeh[playerid][slot][ovParkedGarageId] = 0;

    if (Db_IsConnected())
    {
        new q[384];
        mysql_format(gDbHandle, q, sizeof(q),
            "UPDATE vehicles SET is_impounded=0, impound_reason='', impound_fee=0, impounded_at=NULL, parked_garage_id=NULL, " \
            "pos_x=%f, pos_y=%f, pos_z=%f, pos_a=%f, interior=0, virtual_world=0 WHERE id=%d AND owner_char_id=%d AND sold_at IS NULL",
            VEH_IMPOUND_SPAWN_X, VEH_IMPOUND_SPAWN_Y, VEH_IMPOUND_SPAWN_Z, VEH_IMPOUND_SPAWN_A,
            vehDbId, gPlayer[playerid][pCharId]);
        mysql_tquery(gDbHandle, q);
    }

    new vid = Veh_SpawnOwnedSlot(playerid, slot, VEH_IMPOUND_SPAWN_X, VEH_IMPOUND_SPAWN_Y, VEH_IMPOUND_SPAWN_Z, VEH_IMPOUND_SPAWN_A, 0, 0);
    if (vid != INVALID_VEHICLE_ID)
    {
        CefBridge_CloseGarage(playerid);
        PutPlayerInVehicle(playerid, vid, 0);
        Hud_SyncPlayer(playerid, true);
    }

    new msg[160];
    format(msg, sizeof(msg), "%s [%s] berhasil ditebus dari Impound SAPD (-$%d).",
        gPlayerOwnedVeh[playerid][slot][ovName], gPlayerOwnedVeh[playerid][slot][ovPlate], feePaid);
    Hud_Notify(playerid, "success", "Impound Ditebus", msg, 5000);
}

// =========================================================================
// 3. Jual Kendaraan P2P (`/sellveh` + Modal Konfirmasi CEF `vehicle` 1010)
// =========================================================================
stock bool:VehAdv_SendSellOffer(sellerid, buyerid, price)
{
    if (!gPlayer[sellerid][pLoggedIn] || gPlayer[sellerid][pKnockedDown]) return false;
    if (buyerid < 0 || buyerid >= MAX_PLAYERS || buyerid == sellerid || !IsPlayerConnected(buyerid) || !gPlayer[buyerid][pLoggedIn] || gPlayer[buyerid][pKnockedDown])
    {
        Hud_Notify(sellerid, "error", "Jual Kendaraan", "Pemain pembeli tidak ditemukan atau sedang tidak tersedia.", 3800);
        return false;
    }
    if (price < VEH_SELL_MIN_PRICE || price > VEH_SELL_MAX_PRICE)
    {
        new msg[96];
        format(msg, sizeof(msg), "Harga jual kendaraan harus antara $%d sampai $%d.", VEH_SELL_MIN_PRICE, VEH_SELL_MAX_PRICE);
        Hud_Notify(sellerid, "error", "Jual Kendaraan", msg, 4000);
        return false;
    }

    new Float:bx, Float:by, Float:bz;
    GetPlayerPos(buyerid, bx, by, bz);
    if (GetPlayerInterior(sellerid) != GetPlayerInterior(buyerid) || GetPlayerVirtualWorld(sellerid) != GetPlayerVirtualWorld(buyerid)
        || !IsPlayerInRangeOfPoint(sellerid, 5.5, bx, by, bz))
    {
        Hud_Notify(sellerid, "warning", "Jual Kendaraan", "Pemain pembeli harus berada dalam jarak 5.5 meter dari Anda.", 3800);
        return false;
    }

    new vid = Veh_FindNearestControllable(sellerid, 7.5);
    if (vid == INVALID_VEHICLE_ID || !gVehRuntime[vid][vrActive] || gVehRuntime[vid][vrType] != VEH_TYPE_OWNED
        || gVehRuntime[vid][vrOwnerCharId] != gPlayer[sellerid][pCharId])
    {
        Hud_Notify(sellerid, "warning", "Jual Kendaraan", "Berada di dekat atau di dalam kendaraan pribadi milik Anda yang aktif di jalan.", 4200);
        return false;
    }

    new sSlot = Veh_FindOwnedSlotByDbId(sellerid, gVehRuntime[vid][vrDbId]);
    if (sSlot == -1 || gPlayerOwnedVeh[sellerid][sSlot][ovInInsurance] || gPlayerOwnedVeh[sellerid][sSlot][ovImpounded])
    {
        Hud_Notify(sellerid, "error", "Jual Kendaraan", "Kendaraan ini tidak memenuhi syarat untuk dijual saat ini.", 4000);
        return false;
    }

    if (Veh_CountOwned(buyerid) >= VEH_MAX_OWNED_PER_CHAR)
    {
        Hud_Notify(sellerid, "error", "Jual Kendaraan", "Slot kendaraan pembeli sudah penuh (maksimal 5 unit).", 4000);
        return false;
    }
    if (gSellOffer[buyerid][soActive] && gSellOffer[buyerid][soTxBusy])
    {
        Hud_Notify(sellerid, "warning", "Jual Kendaraan", "Pembeli sedang menyelesaikan transaksi kendaraan lain.", 3800);
        return false;
    }

    new modCnt = 0;
    for (new m = 0; m < VEH_MOD_SLOTS; m++)
    {
        if (gVehRuntime[vid][vrMods][m] > 0) modCnt++;
    }

    new sName[MAX_PLAYER_NAME + 1], bName[MAX_PLAYER_NAME + 1];
    Player_GetRpName(sellerid, sName, sizeof(sName));
    Player_GetRpName(buyerid, bName, sizeof(bName));

    gSellOffer[buyerid][soActive] = true;
    gSellOffer[buyerid][soSeq]++;
    gSellOffer[buyerid][soSellerPid] = sellerid;
    gSellOffer[buyerid][soSellerCharId] = gPlayer[sellerid][pCharId];
    format(gSellOffer[buyerid][soSellerName], 33, "%s", sName);
    gSellOffer[buyerid][soVehDbId] = gVehRuntime[vid][vrDbId];
    gSellOffer[buyerid][soSampVehId] = vid;
    gSellOffer[buyerid][soModel] = gVehRuntime[vid][vrModel];
    format(gSellOffer[buyerid][soVehName], 49, "%s", gPlayerOwnedVeh[sellerid][sSlot][ovName]);
    format(gSellOffer[buyerid][soPlate], 17, "%s", gVehRuntime[vid][vrPlate]);
    gSellOffer[buyerid][soPrice] = price;
    gSellOffer[buyerid][soEngineUpg] = gVehRuntime[vid][vrEngineUpgrade];
    gSellOffer[buyerid][soBodyUpg] = gVehRuntime[vid][vrBodyUpgrade];
    gSellOffer[buyerid][soNeon] = gVehRuntime[vid][vrNeonColor];
    gSellOffer[buyerid][soModCount] = modCnt;
    gSellOffer[buyerid][soCreatedTick] = GetTickCount();
    gSellOffer[buyerid][soTxBusy] = false;

    VehCef_OpenMode(buyerid, VEH_UI_SELL_OFFER, -1);

    new msg[160];
    format(msg, sizeof(msg), "Penawaran %s [%s] seharga $%d telah dikirim ke %s [ID %d]. Menunggu konfirmasi.",
        gSellOffer[buyerid][soVehName], gSellOffer[buyerid][soPlate], price, bName, buyerid);
    Hud_Notify(sellerid, "info", "Penawaran Terkirim", msg, 5000);
    return true;
}

public VehAdv_BuildSellOfferJson(playerid, dest[], len)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS || !gSellOffer[playerid][soActive])
    {
        format(dest, len, "null");
        return 0;
    }
    new escSeller[64], escVeh[72], escPlate[32];
    Admin_JsonEscape(gSellOffer[playerid][soSellerName], escSeller, sizeof(escSeller));
    Admin_JsonEscape(gSellOffer[playerid][soVehName], escVeh, sizeof(escVeh));
    Admin_JsonEscape(gSellOffer[playerid][soPlate], escPlate, sizeof(escPlate));
    format(dest, len,
        "{\"sellerName\":\"%s\",\"vehId\":%d,\"model\":%d,\"vehName\":\"%s\",\"plate\":\"%s\"," \
        "\"price\":%d,\"engineUpgrade\":%d,\"bodyUpgrade\":%d,\"neonColor\":%d,\"modCount\":%d}",
        escSeller, gSellOffer[playerid][soVehDbId], gSellOffer[playerid][soModel], escVeh, escPlate,
        gSellOffer[playerid][soPrice], gSellOffer[playerid][soEngineUpg],
        gSellOffer[playerid][soBodyUpg], gSellOffer[playerid][soNeon], gSellOffer[playerid][soModCount]);
    return 1;
}

public VehAdv_HandleSellOfferResponse(playerid, bool:accept, const walletStr[])
{
    if (!gSellOffer[playerid][soActive])
    {
        Veh_SendUiFeedback(playerid, false, "Penawaran pembelian kendaraan sudah tidak aktif.");
        CefBridge_CloseVehicle(playerid);
        return 0;
    }
    if (gSellOffer[playerid][soTxBusy])
    {
        Veh_SendUiFeedback(playerid, false, "Transaksi pembelian sedang diproses.");
        return 0;
    }

    new sellerid = gSellOffer[playerid][soSellerPid];
    new sellerCharId = gSellOffer[playerid][soSellerCharId];
    new bName[MAX_PLAYER_NAME + 1];
    Player_GetRpName(playerid, bName, sizeof(bName));

    if (!accept)
    {
        gSellOffer[playerid][soActive] = false;
        CefBridge_CloseVehicle(playerid);
        Hud_Notify(playerid, "info", "Penawaran Ditolak", "Anda menolak penawaran pembelian kendaraan.", 3600);
        if (sellerid >= 0 && sellerid < MAX_PLAYERS && IsPlayerConnected(sellerid) && gPlayer[sellerid][pCharId] == sellerCharId)
        {
            new sMsg[128];
            format(sMsg, sizeof(sMsg), "%s menolak penawaran pembelian kendaraan Anda.", bName);
            Hud_Notify(sellerid, "warning", "Penawaran Ditolak", sMsg, 4200);
        }
        return 1;
    }

    if ((GetTickCount() - gSellOffer[playerid][soCreatedTick]) > VEH_SELL_OFFER_TIMEOUT_MS)
    {
        gSellOffer[playerid][soActive] = false;
        Veh_SendUiFeedback(playerid, false, "Penawaran sudah kedaluwarsa (melebihi 90 detik).");
        CefBridge_CloseVehicle(playerid);
        return 0;
    }

    if (sellerid < 0 || sellerid >= MAX_PLAYERS || !IsPlayerConnected(sellerid) || gPlayer[sellerid][pCharId] != sellerCharId)
    {
        gSellOffer[playerid][soActive] = false;
        Veh_SendUiFeedback(playerid, false, "Penjual sudah tidak berada di kota.");
        CefBridge_CloseVehicle(playerid);
        return 0;
    }

    new Float:sx, Float:sy, Float:sz;
    GetPlayerPos(sellerid, sx, sy, sz);
    if (!IsPlayerInRangeOfPoint(playerid, 8.0, sx, sy, sz))
    {
        Veh_SendUiFeedback(playerid, false, "Anda terlalu jauh dari penjual kendaraan (maksimal 8 meter).");
        return 0;
    }

    if (Veh_CountOwned(playerid) >= VEH_MAX_OWNED_PER_CHAR)
    {
        Veh_SendUiFeedback(playerid, false, "Slot kendaraan pribadi Anda sudah penuh (maksimal 5 unit).");
        return 0;
    }

    new sSlot = Veh_FindOwnedSlotByDbId(sellerid, gSellOffer[playerid][soVehDbId]);
    if (sSlot == -1 || gPlayerOwnedVeh[sellerid][sSlot][ovImpounded] || gPlayerOwnedVeh[sellerid][sSlot][ovInInsurance])
    {
        gSellOffer[playerid][soActive] = false;
        Veh_SendUiFeedback(playerid, false, "Kendaraan sudah tidak dimiliki penjual.");
        CefBridge_CloseVehicle(playerid);
        return 0;
    }

    new E_ECON_WALLET:wallet = (!strcmp(walletStr, "bank", true)) ? ECON_WALLET_BANK : ECON_WALLET_CASH;
    new price = gSellOffer[playerid][soPrice];
    new avail = (wallet == ECON_WALLET_BANK) ? gPlayer[playerid][pBank] : gPlayer[playerid][pCash];
    if (avail < price)
    {
        new msg[128];
        format(msg, sizeof(msg), "Saldo %s Anda tidak cukup (butuh $%d).",
            (wallet == ECON_WALLET_BANK) ? "Rekening Bank" : "Uang Tunai", price);
        Veh_SendUiFeedback(playerid, false, msg);
        return 0;
    }

    gSellOffer[playerid][soTxBusy] = true;
    gSellOffer[playerid][soWallet] = wallet;

    new reason[112];
    format(reason, sizeof(reason), "Beli P2P %s [%s] dari %s",
        gSellOffer[playerid][soVehName], gSellOffer[playerid][soPlate], gSellOffer[playerid][soSellerName]);
    if (!Econ_Charge(playerid, wallet, price, "veh_p2p_buy", gSellOffer[playerid][soSellerName], reason, "OnVehSellBuyerCharged", gSellOffer[playerid][soSeq]))
    {
        gSellOffer[playerid][soTxBusy] = false;
        Veh_SendUiFeedback(playerid, false, "Gagal memulai transaksi pembayaran kendaraan.");
        return 0;
    }
    return 1;
}

public OnVehSellBuyerCharged(charId, playerid, bool:ok, offerSeq)
{
    if (playerid == INVALID_PLAYER_ID || !IsPlayerConnected(playerid) || gSellOffer[playerid][soSeq] != offerSeq)
    {
        return 1;
    }
    if (!ok)
    {
        gSellOffer[playerid][soTxBusy] = false;
        Veh_SendUiFeedback(playerid, false, "Pembayaran ditolak (saldo tidak mencukupi).");
        return 1;
    }

    new sellerid = gSellOffer[playerid][soSellerPid];
    new sellerCharId = gSellOffer[playerid][soSellerCharId];
    new vehDbId = gSellOffer[playerid][soVehDbId];
    new price = gSellOffer[playerid][soPrice];
    new E_ECON_WALLET:wallet = gSellOffer[playerid][soWallet];

    new bool:sellerValid = (sellerid >= 0 && sellerid < MAX_PLAYERS && IsPlayerConnected(sellerid)
        && gPlayer[sellerid][pCharId] == sellerCharId
        && Veh_FindOwnedSlotByDbId(sellerid, vehDbId) != -1);

    if (!sellerValid || !Db_IsConnected())
    {
        gSellOffer[playerid][soTxBusy] = false;
        gSellOffer[playerid][soActive] = false;
        Econ_Credit(playerid, wallet, price, "veh_p2p_refund", "Sistem", "Refund gagal transfer kendaraan P2P");
        Veh_SendUiFeedback(playerid, false, "Penjual/kendaraan berubah saat transaksi. Dana Anda dikembalikan otomatis.");
        CefBridge_CloseVehicle(playerid);
        return 1;
    }

    new q[256];
    mysql_format(gDbHandle, q, sizeof(q),
        "UPDATE vehicles SET owner_char_id=%d, locked=0, parked_garage_id=NULL WHERE id=%d AND owner_char_id=%d AND sold_at IS NULL",
        charId, vehDbId, sellerCharId);
    mysql_tquery(gDbHandle, q, "OnVehSellDbTransferred", "iiiiiii",
        playerid, charId, sellerid, sellerCharId, vehDbId, price, _:wallet);
    return 1;
}

public OnVehSellDbTransferred(buyerPid, buyerCharId, sellerPid, sellerCharId, vehDbId, price, E_ECON_WALLET:wallet)
{
    new affected = cache_affected_rows();
    if (affected <= 0)
    {
        if (IsPlayerConnected(buyerPid))
        {
            gSellOffer[buyerPid][soTxBusy] = false;
            gSellOffer[buyerPid][soActive] = false;
            Econ_Credit(buyerPid, wallet, price, "veh_p2p_refund", "Sistem", "Refund batal transfer kepemilikan DB");
            Veh_SendUiFeedback(buyerPid, false, "Kepemilikan kendaraan berubah di database. Dana dikembalikan otomatis.");
            CefBridge_CloseVehicle(buyerPid);
        }
        return 1;
    }

    new vName[49] = "Kendaraan", plate[17] = "-", buyerName[33] = "Pembeli", sellerName[33] = "Penjual";
    if (IsPlayerConnected(buyerPid))
    {
        Player_GetRpName(buyerPid, buyerName, sizeof(buyerName));
        format(vName, sizeof(vName), "%s", gSellOffer[buyerPid][soVehName]);
        format(plate, sizeof(plate), "%s", gSellOffer[buyerPid][soPlate]);
        format(sellerName, sizeof(sellerName), "%s", gSellOffer[buyerPid][soSellerName]);
        gSellOffer[buyerPid][soTxBusy] = false;
        gSellOffer[buyerPid][soActive] = false;
        CefBridge_CloseVehicle(buyerPid);
    }

    // Kreditkan dana ke penjual melalui Econ_Credit atomik
    if (sellerPid >= 0 && sellerPid < MAX_PLAYERS && IsPlayerConnected(sellerPid) && gPlayer[sellerPid][pCharId] == sellerCharId)
    {
        new reason[112];
        format(reason, sizeof(reason), "Jual P2P %s [%s] ke %s", vName, plate, buyerName);
        Econ_Credit(sellerPid, wallet, price, "veh_p2p_sell", buyerName, reason);

        // Pindahkan cache slot dari penjual ke pembeli tanpa despawn kendaraan fisik!
        new sSlot = Veh_FindOwnedSlotByDbId(sellerPid, vehDbId);
        if (sSlot != -1)
        {
            new vid = gPlayerOwnedVeh[sellerPid][sSlot][ovSampVehId];
            if (IsPlayerConnected(buyerPid) && gPlayer[buyerPid][pCharId] == buyerCharId)
            {
                new bSlot = Veh_FindFreeOwnedSlot(buyerPid);
                if (bSlot != -1)
                {
                    gPlayerOwnedVeh[buyerPid][bSlot] = gPlayerOwnedVeh[sellerPid][sSlot];
                    gPlayerOwnedVeh[buyerPid][bSlot][ovLocked] = false;
                    gPlayerOwnedVeh[buyerPid][bSlot][ovParkedGarageId] = 0;
                }
            }
            if (vid != INVALID_VEHICLE_ID && vid > 0 && vid < MAX_VEHICLES && gVehRuntime[vid][vrActive])
            {
                gVehRuntime[vid][vrOwnerCharId] = buyerCharId;
                gVehRuntime[vid][vrOwnerPid] = buyerPid;
                gVehRuntime[vid][vrLocked] = false;
                Veh_ApplyParams(vid);
            }
            gPlayerOwnedVeh[sellerPid][sSlot][ovUsed] = false;
            gPlayerOwnedVeh[sellerPid][sSlot][ovSampVehId] = INVALID_VEHICLE_ID;
        }

        new sMsg[160];
        format(sMsg, sizeof(sMsg), "%s [%s] terjual kepada %s seharga $%d!", vName, plate, buyerName, price);
        Hud_Notify(sellerPid, "success", "Kendaraan Terjual", sMsg, 5500);
    }

    if (IsPlayerConnected(buyerPid) && gPlayer[buyerPid][pCharId] == buyerCharId)
    {
        new bMsg[160];
        format(bMsg, sizeof(bMsg), "Selamat! Anda resmi membeli %s [%s] dari %s seharga $%d.", vName, plate, sellerName, price);
        Hud_Notify(buyerPid, "success", "Kendaraan Dibeli", bMsg, 5500);
    }

    new summary[192];
    format(summary, sizeof(summary), "P2P sell DB #%d (%s [%s]) dari char %d ke char %d seharga $%d", vehDbId, vName, plate, sellerCharId, buyerCharId, price);
    Db_AuditLog("vehicle", "veh_p2p_trade", 0, sellerCharId, 0, buyerCharId, summary);
    return 1;
}

// =========================================================================
// 4. Perintah Pemain, SAPD & Admin: /sellveh, /impound, /tebusimpound,
//    /giveplate, /eject, /windows, /createpv, /deletepv, /setfuel, /gotoimpound
// =========================================================================
CMD:sellveh(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pKnockedDown]) return 1;
    new targetid, price;
    if (sscanf(params, "ud", targetid, price))
    {
        Hud_Notify(playerid, "info", "Penggunaan /sellveh", "Format: /sellveh [ID/Nama Pembeli] [Harga] (berdiri dekat kendaraan pribadi Anda)", 4500);
        return 1;
    }
    VehAdv_SendSellOffer(playerid, targetid, price);
    return 1;
}
alias:sellveh("jualkendaraan")

CMD:impound(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pKnockedDown]) return 1;
    new fee = 1000, reason[121] = "";
    if (sscanf(params, "ds[121]", fee, reason))
    {
        Hud_Notify(playerid, "info", "Penggunaan /impound", "Format: /impound [Biaya $250-$25.000] [Alasan Penyitaan]", 4500);
        return 1;
    }
    new vid = Veh_FindNearestAny(playerid, 6.0);
    VehAdv_StartImpound(playerid, vid, fee, reason);
    return 1;
}

CMD:tebusimpound(playerid, const params[])
{
    #pragma unused params
    if (!gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pKnockedDown]) return 1;
    VehAdv_OpenImpoundUi(playerid);
    return 1;
}
alias:tebusimpound("impoundlot")

CMD:giveplate(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pKnockedDown]) return 1;
    if (gPlayer[playerid][pFactionId] != FACTION_SAPD || !gFactionPlayer[playerid][fpDuty])
    {
        Hud_Notify(playerid, "error", "Plat Nomor SAPD", "Perintah /giveplate khusus anggota SAPD yang sedang On-Duty.", 4000);
        return 1;
    }
    new vid = Veh_FindNearestAny(playerid, 5.0);
    if (vid == INVALID_VEHICLE_ID || !gVehRuntime[vid][vrActive] || gVehRuntime[vid][vrType] != VEH_TYPE_OWNED || gVehRuntime[vid][vrDbId] <= 0)
    {
        Hud_Notify(playerid, "warning", "Plat Nomor SAPD", "Berdirilah dalam jarak 5 meter dari kendaraan pribadi yang ingin diberi plat.", 4000);
        return 1;
    }

    new newPlate[17];
    if (params[0] != '\0')
    {
        new len = strlen(params);
        if (len < 3 || len > 12)
        {
            Hud_Notify(playerid, "error", "Plat Nomor SAPD", "Panjang plat kustom wajib 3 sampai 12 karakter (kosongkan untuk acak resmi).", 4200);
            return 1;
        }
        for (new i = 0; i < len; i++)
        {
            new ch = params[i];
            if (ch >= 'a' && ch <= 'z') ch -= 32;
            if (!((ch >= 'A' && ch <= 'Z') || (ch >= '0' && ch <= '9') || ch == '-' || ch == ' '))
            {
                Hud_Notify(playerid, "error", "Plat Nomor SAPD", "Plat nomor hanya boleh berisi huruf, angka, spasi, atau tanda hubung (-).", 4200);
                return 1;
            }
            newPlate[i] = ch;
        }
        newPlate[len] = '\0';
    }
    else
    {
        format(newPlate, sizeof(newPlate), "EVO %04d %c%c", 1000 + random(9000), 'A' + random(26), 'A' + random(26));
    }

    new dbId = gVehRuntime[vid][vrDbId];
    format(gVehRuntime[vid][vrPlate], 17, "%s", newPlate);
    SetVehicleNumberPlate(vid, newPlate);

    new ownerPid = gVehRuntime[vid][vrOwnerPid];
    if (ownerPid >= 0 && ownerPid < MAX_PLAYERS && IsPlayerConnected(ownerPid))
    {
        new slot = Veh_FindOwnedSlotByDbId(ownerPid, dbId);
        if (slot != -1)
        {
            format(gPlayerOwnedVeh[ownerPid][slot][ovPlate], 17, "%s", newPlate);
            format(gPlayerOwnedVeh[ownerPid][slot][ovPlateExpires], 32, "Aktif 30 Hari");
        }
        new oMsg[128];
        format(oMsg, sizeof(oMsg), "Petugas SAPD menerbitkan plat resmi [%s] (berlaku 30 hari) untuk kendaraan Anda.", newPlate);
        Hud_Notify(ownerPid, "success", "Plat Nomor Resmi", oMsg, 5000);
    }

    if (Db_IsConnected())
    {
        new q[256];
        mysql_format(gDbHandle, q, sizeof(q),
            "UPDATE vehicles SET plate='%e', plate_expires_at=DATE_ADD(NOW(), INTERVAL 30 DAY) WHERE id=%d AND sold_at IS NULL",
            newPlate, dbId);
        mysql_tquery(gDbHandle, q);
    }

    new pdMsg[128], summary[128];
    format(pdMsg, sizeof(pdMsg), "Plat resmi [%s] (berlaku 30 hari) berhasil dipasang pada kendaraan #%d.", newPlate, dbId);
    Hud_Notify(playerid, "success", "Plat Nomor SAPD", pdMsg, 4500);
    format(summary, sizeof(summary), "SAPD terbitkan plat '%s' untuk kendaraan DB #%d", newPlate, dbId);
    Db_AuditLog("faction", "sapd_giveplate", gPlayer[playerid][pUserId], gPlayer[playerid][pCharId], 0, gVehRuntime[vid][vrOwnerCharId], summary);
    return 1;
}

CMD:eject(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pKnockedDown]) return 1;
    if (GetPlayerState(playerid) != PLAYER_STATE_DRIVER)
    {
        Hud_Notify(playerid, "warning", "Keluarkan Penumpang", "Hanya pengemudi kendaraan yang dapat menggunakan /eject.", 3600);
        return 1;
    }
    new targetid;
    if (sscanf(params, "u", targetid) || targetid == playerid || !IsPlayerConnected(targetid))
    {
        Hud_Notify(playerid, "info", "Penggunaan /eject", "Format: /eject [ID/Nama Penumpang]", 3600);
        return 1;
    }
    new vid = GetPlayerVehicleID(playerid);
    if (!IsPlayerInVehicle(targetid, vid))
    {
        Hud_Notify(playerid, "warning", "Keluarkan Penumpang", "Pemain tersebut tidak berada di dalam kendaraan Anda.", 3600);
        return 1;
    }
    RemovePlayerFromVehicle(targetid);
    new tName[MAX_PLAYER_NAME + 1], msg[128];
    Player_GetRpName(targetid, tName, sizeof(tName));
    format(msg, sizeof(msg), "Anda mengeluarkan %s dari kendaraan.", tName);
    Hud_Notify(playerid, "success", "Penumpang Dikeluarkan", msg, 3600);
    Hud_Notify(targetid, "warning", "Dikeluarkan", "Pengemudi mengeluarkan Anda dari kendaraan.", 3800);
    return 1;
}

CMD:windows(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pKnockedDown]) return 1;
    if (GetPlayerState(playerid) != PLAYER_STATE_DRIVER)
    {
        Hud_Notify(playerid, "warning", "Jendela Kendaraan", "Hanya pengemudi mobil yang dapat mengatur jendela (/windows).", 3600);
        return 1;
    }
    new vid = GetPlayerVehicleID(playerid);
    if (!VehMod_IsFourWheelModdable(GetVehicleModel(vid)))
    {
        Hud_Notify(playerid, "warning", "Jendela Kendaraan", "Kendaraan ini tidak memiliki jendela kabin.", 3500);
        return 1;
    }

    new driver, passenger, backleft, backright;
    GetVehicleParamsCarWindows(vid, driver, passenger, backleft, backright);

    new opt[16] = "all";
    sscanf(params, "S(all)[16]", opt);

    if (!strcmp(opt, "0", true) || !strcmp(opt, "fl", true))
    {
        driver = (driver == 0) ? 1 : 0;
        SetVehicleParamsCarWindows(vid, driver, passenger, backleft, backright);
        Hud_Notify(playerid, "info", "Jendela", (driver == 0) ? "Jendela pengemudi DIBUKA." : "Jendela pengemudi DITUTUP.", 2800);
    }
    else if (!strcmp(opt, "1", true) || !strcmp(opt, "fr", true))
    {
        passenger = (passenger == 0) ? 1 : 0;
        SetVehicleParamsCarWindows(vid, driver, passenger, backleft, backright);
        Hud_Notify(playerid, "info", "Jendela", (passenger == 0) ? "Jendela depan kanan DIBUKA." : "Jendela depan kanan DITUTUP.", 2800);
    }
    else if (!strcmp(opt, "2", true) || !strcmp(opt, "rl", true))
    {
        backleft = (backleft == 0) ? 1 : 0;
        SetVehicleParamsCarWindows(vid, driver, passenger, backleft, backright);
        Hud_Notify(playerid, "info", "Jendela", (backleft == 0) ? "Jendela belakang kiri DIBUKA." : "Jendela belakang kiri DITUTUP.", 2800);
    }
    else if (!strcmp(opt, "3", true) || !strcmp(opt, "rr", true))
    {
        backright = (backright == 0) ? 1 : 0;
        SetVehicleParamsCarWindows(vid, driver, passenger, backleft, backright);
        Hud_Notify(playerid, "info", "Jendela", (backright == 0) ? "Jendela belakang kanan DIBUKA." : "Jendela belakang kanan DITUTUP.", 2800);
    }
    else
    {
        new nextState = (driver == 0) ? 1 : 0;
        SetVehicleParamsCarWindows(vid, nextState, nextState, nextState, nextState);
        Hud_Notify(playerid, "info", "Jendela", (nextState == 0) ? "Semua jendela mobil DIBUKA." : "Semua jendela mobil DITUTUP.", 2800);
    }
    return 1;
}
alias:windows("jendela")

CMD:createpv(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn]) return 1;
    if (Admin_GetLevel(playerid) < 4)
    {
        Admin_LogAuthDenied(playerid, "cmd:createpv");
        Hud_Notify(playerid, "error", "Admin Kendaraan", "Perintah /createpv khusus Admin Level 4+.", 3600);
        return 1;
    }
    new targetid, model, c1 = 1, c2 = 1;
    if (sscanf(params, "udI(1)I(1)", targetid, model, c1, c2) || !IsPlayerConnected(targetid) || !gPlayer[targetid][pLoggedIn]
        || model < 400 || model > 611)
    {
        Hud_Notify(playerid, "info", "Penggunaan /createpv", "Format: /createpv [ID/Nama Target] [Model 400-611] [Warna1] [Warna2]", 4500);
        return 1;
    }
    if (Veh_CountOwned(targetid) >= VEH_MAX_OWNED_PER_CHAR)
    {
        Hud_Notify(playerid, "error", "Admin Kendaraan", "Slot kendaraan pribadi target sudah penuh (5/5).", 4000);
        return 1;
    }
    if (c1 < 0 || c1 > 255) c1 = 1;
    if (c2 < 0 || c2 > 255) c2 = 1;

    new vName[49];
    Veh_GetModelName(model, vName, sizeof(vName));
    new Float:px, Float:py, Float:pz, Float:pa;
    GetPlayerPos(playerid, px, py, pz);
    GetPlayerFacingAngle(playerid, pa);
    new Float:sx = px + (3.2 * floatsin(-pa, degrees));
    new Float:sy = py + (3.2 * floatcos(-pa, degrees));

    new trunkSlots = Veh_IsBicycle(model) ? 0 : (Veh_IsMotorbike(model) ? 6 : 15);
    new trunkWeight = Veh_IsBicycle(model) ? 0 : (Veh_IsMotorbike(model) ? 10000 : 35000);

    new q[512];
    mysql_format(gDbHandle, q, sizeof(q),
        "INSERT INTO vehicles (owner_char_id, model, name, plate, color1, color2, fuel, health, pos_x, pos_y, pos_z, pos_a, interior, virtual_world, " \
        "locked, parked_garage_id, in_insurance, insurance_slots, purchase_price, trunk_slots, trunk_weight_gram) " \
        "VALUES (%d, %d, '%e', 'PENDING', %d, %d, 100, 1000.0, %f, %f, %f, %f, 0, 0, 0, NULL, 0, 3, 10000, %d, %d)",
        gPlayer[targetid][pCharId], model, vName, c1, c2, sx, sy, pz + 0.3, pa, trunkSlots, trunkWeight);
    mysql_tquery(gDbHandle, q, "OnAdminCreatePvInserted", "iiiiiis",
        playerid, targetid, gPlayer[targetid][pCharId], model, c1, c2, vName);
    return 1;
}

public OnAdminCreatePvInserted(adminid, targetPid, targetCharId, model, c1, c2, const vName[])
{
    new dbId = cache_insert_id();
    if (dbId <= 0)
    {
        if (IsPlayerConnected(adminid)) Hud_Notify(adminid, "error", "Admin Kendaraan", "Gagal menyimpan kendaraan pribadi baru ke database.", 4000);
        return 1;
    }

    new plate[17];
    format(plate, sizeof(plate), "EVO-%04d", dbId % 10000);
    new q[192];
    mysql_format(gDbHandle, q, sizeof(q), "UPDATE vehicles SET plate='%e' WHERE id=%d", plate, dbId);
    mysql_tquery(gDbHandle, q);

    if (IsPlayerConnected(targetPid) && gPlayer[targetPid][pCharId] == targetCharId)
    {
        Veh_DespawnPlayerVehicles(targetPid, true);
        Veh_LoadPlayerOwned(targetPid);
        new tMsg[144];
        format(tMsg, sizeof(tMsg), "Admin memberikan kendaraan pribadi permanen: %s [%s].", vName, plate);
        Hud_Notify(targetPid, "success", "Kendaraan Pribadi Baru", tMsg, 5500);
    }
    if (IsPlayerConnected(adminid))
    {
        new aMsg[144], summary[160];
        format(aMsg, sizeof(aMsg), "Berhasil membuat kendaraan pribadi DB #%d (%s [%s]) untuk char #%d.", dbId, vName, plate, targetCharId);
        Hud_Notify(adminid, "success", "Admin /createpv", aMsg, 5000);
        format(summary, sizeof(summary), "Admin createpv DB #%d (%s model %d) untuk char #%d", dbId, vName, model, targetCharId);
        Db_AuditLog("admin", "createpv", gPlayer[adminid][pUserId], gPlayer[adminid][pCharId], 0, targetCharId, summary);
    }
    return 1;
}

CMD:deletepv(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn]) return 1;
    if (Admin_GetLevel(playerid) < 4)
    {
        Admin_LogAuthDenied(playerid, "cmd:deletepv");
        Hud_Notify(playerid, "error", "Admin Kendaraan", "Perintah /deletepv khusus Admin Level 4+.", 3600);
        return 1;
    }
    new dbId = 0;
    sscanf(params, "I(0)", dbId);

    new targetVid = INVALID_VEHICLE_ID;
    if (dbId <= 0)
    {
        targetVid = Veh_FindNearestAny(playerid, 6.0);
        if (targetVid != INVALID_VEHICLE_ID && gVehRuntime[targetVid][vrActive] && gVehRuntime[targetVid][vrType] == VEH_TYPE_OWNED)
        {
            dbId = gVehRuntime[targetVid][vrDbId];
        }
    }
    else
    {
        for (new v = 1; v < MAX_VEHICLES; v++)
        {
            if (gVehRuntime[v][vrActive] && gVehRuntime[v][vrType] == VEH_TYPE_OWNED && gVehRuntime[v][vrDbId] == dbId)
            {
                targetVid = v;
                break;
            }
        }
    }

    if (dbId <= 0)
    {
        Hud_Notify(playerid, "info", "Penggunaan /deletepv", "Format: /deletepv [DB ID] atau berdiri dekat kendaraan pribadi.", 4200);
        return 1;
    }

    // Hapus fisik & bersihkan cache pemilik jika sedang online
    if (targetVid != INVALID_VEHICLE_ID && IsValidVehicle(targetVid))
    {
        new ownerPid = gVehRuntime[targetVid][vrOwnerPid];
        if (ownerPid >= 0 && ownerPid < MAX_PLAYERS && IsPlayerConnected(ownerPid))
        {
            new slot = Veh_FindOwnedSlotByDbId(ownerPid, dbId);
            if (slot != -1)
            {
                gPlayerOwnedVeh[ownerPid][slot][ovUsed] = false;
                gPlayerOwnedVeh[ownerPid][slot][ovSampVehId] = INVALID_VEHICLE_ID;
            }
            Hud_Notify(ownerPid, "warning", "Kendaraan Dihapus Admin", "Salah satu kendaraan pribadi Anda telah dihapus permanen oleh Admin.", 5000);
        }
        DestroyVehicle(targetVid);
        Veh_ClearRuntime(targetVid);
    }

    // Soft-delete (sold_at = NOW()) demi menjaga integritas FK & jejak audit
    if (Db_IsConnected())
    {
        new q[256];
        mysql_format(gDbHandle, q, sizeof(q),
            "UPDATE vehicles SET sold_at=NOW(), parked_garage_id=NULL, is_impounded=0, in_insurance=0 WHERE id=%d AND sold_at IS NULL",
            dbId);
        mysql_tquery(gDbHandle, q);
    }

    new msg[128], summary[128];
    format(msg, sizeof(msg), "Kendaraan pribadi DB #%d telah dihapus (soft-delete) dari server.", dbId);
    Hud_Notify(playerid, "success", "Admin /deletepv", msg, 4500);
    format(summary, sizeof(summary), "Admin deletepv DB #%d", dbId);
    Db_AuditLog("admin", "deletepv", gPlayer[playerid][pUserId], gPlayer[playerid][pCharId], 0, 0, summary);
    return 1;
}

CMD:setfuel(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn]) return 1;
    if (!Admin_HasActionPerm(playerid, ACT_VEH_FIX_DEL))
    {
        Admin_LogAuthDenied(playerid, "cmd:setfuel");
        Hud_Notify(playerid, "error", "Admin BBM", "Perintah /setfuel khusus Moderator (Level 2+).", 3600);
        return 1;
    }
    new amount = 100;
    if (sscanf(params, "I(100)", amount) || amount < 0 || amount > 100)
    {
        Hud_Notify(playerid, "info", "Penggunaan /setfuel", "Format: /setfuel [0-100]", 3800);
        return 1;
    }
    new vid = GetPlayerVehicleID(playerid);
    if (vid <= 0 || vid >= MAX_VEHICLES || !IsValidVehicle(vid))
    {
        vid = Veh_FindNearestAny(playerid, 5.0);
    }
    if (vid == INVALID_VEHICLE_ID || vid <= 0)
    {
        Hud_Notify(playerid, "warning", "Admin /setfuel", "Berada di dalam atau di dekat kendaraan (maks 5 meter).", 3800);
        return 1;
    }
    if (!gVehRuntime[vid][vrActive])
    {
        gVehRuntime[vid][vrActive] = true;
        Veh_TrackActive(vid);
        gVehRuntime[vid][vrType] = VEH_TYPE_ADMIN;
        gVehRuntime[vid][vrModel] = GetVehicleModel(vid);
    }
    gVehRuntime[vid][vrFuel] = amount;
    if (gVehRuntime[vid][vrType] == VEH_TYPE_OWNED)
    {
        Veh_SaveOwnedRuntime(vid, false);
    }
    Veh_SyncOccupantsHud(vid);

    new msg[96];
    format(msg, sizeof(msg), "Bahan bakar kendaraan (VID %d) diatur menjadi %d%%.", vid, amount);
    Hud_Notify(playerid, "success", "Admin /setfuel", msg, 3800);
    return 1;
}

CMD:gotoimpound(playerid, const params[])
{
    #pragma unused params
    if (!gPlayer[playerid][pLoggedIn]) return 1;
    if (!Admin_HasActionPerm(playerid, ACT_GOTO))
    {
        Admin_LogAuthDenied(playerid, "cmd:gotoimpound");
        Hud_Notify(playerid, "error", "Akses Ditolak", "Minimal Helper (Level 1).", 3500);
        return 1;
    }
    AdminWorld_SaveBackPos(playerid);
    SetPlayerInterior(playerid, 0);
    SetPlayerVirtualWorld(playerid, 0);
    SetPlayerPos(playerid, VEH_IMPOUND_NPC_X - 2.2, VEH_IMPOUND_NPC_Y, VEH_IMPOUND_NPC_Z + 0.5);
    Hud_Notify(playerid, "success", "Teleport", "Berpindah ke Loket Impound SAPD Verona.", 3500);
    return 1;
}
