#if defined _SRC_WORLD_DOKTER_INC
    #endinput
#endif
#define _SRC_WORLD_DOKTER_INC

// Sistem Layanan Medis Lokal (Kota Impian Roleplay):
//   1. /dokterlokal (/dokterloc, /panggildokter): Paramedis darurat saat pemain pingsan (biaya $500 via Econ_Charge).
//      Bekerja aman di outdoor maupun interior (memakai CreateDynamicActor di Int/VW pemain).
//   2. /berobat (/healrs): Meja layanan dokter di Lobby Rumah Sakit Baru & Interior RS (biaya $150 via Econ_Charge).
//   - 0 mutasi uang langsung (100% Econ_Charge), 0 SendClientMessage notifikasi (100% Hud_Notify).

#define WORLD_DOKTER_REVIVE_FEE         500
#define WORLD_DOKTER_HEAL_FEE           150
#define WORLD_DOKTER_COOLDOWN_MS        60000
#define WORLD_DOKTER_DESK_RANGE         3.5

// Lokasi meja rawat RS (exact GM-HOPE-3.0: Lobby RS Baru & Counter Interior RS)
#define WORLD_RS_EXT_X                  325.7004
#define WORLD_RS_EXT_Y                  -1515.1147
#define WORLD_RS_EXT_Z                  36.0325
#define WORLD_RS_INT_X                  875.7240
#define WORLD_RS_INT_Y                  718.2220
#define WORLD_RS_INT_Z                  5005.0370
#define WORLD_RS_INT_ID                 5
#define WORLD_RS_INT_VW                 5

enum E_DOKTER_PLAYER
{
    bool:dkActive,
    bool:dkPayBusy,
    dkStage,
    dkTimer,
    dkLastCallTick,
    dkSessionSeq,
    STREAMER_TAG_ACTOR:dkActorId,
    STREAMER_TAG_3D_TEXT_LABEL:dkRpLabel
};

static gDokterState[MAX_PLAYERS][E_DOKTER_PLAYER];
static STREAMER_TAG_PICKUP:gRsDeskPickup[2];
static STREAMER_TAG_3D_TEXT_LABEL:gRsDeskLabel[2];

forward OnDokterLokalFeeCharged(charId, playerid, bool:ok, extraArg);
forward OnDokterDeskHealCharged(charId, playerid, bool:ok, extraArg);
forward OnDokterLokalStep(playerid, seq);

stock WorldDokter_Init()
{
    for (new p = 0; p < MAX_PLAYERS; p++)
    {
        gDokterState[p][dkActive] = false;
        gDokterState[p][dkPayBusy] = false;
        gDokterState[p][dkStage] = 0;
        gDokterState[p][dkTimer] = -1;
        gDokterState[p][dkLastCallTick] = 0;
        gDokterState[p][dkSessionSeq] = 0;
        gDokterState[p][dkActorId] = STREAMER_TAG_ACTOR:INVALID_STREAMER_ID;
        gDokterState[p][dkRpLabel] = STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID;
    }

    gRsDeskPickup[0] = CreateDynamicPickup(1240, 23, WORLD_RS_EXT_X, WORLD_RS_EXT_Y, WORLD_RS_EXT_Z, 0, 0, -1, 45.0);
    gRsDeskLabel[0] = CreateDynamic3DTextLabel(
        "{22C55E}[Layanan Dokter RS Baru]\n{FFFFFF}Biaya Rawat: {F59E0B}$150\n{38BDF8}/berobat{CBD5E1} untuk memulihkan kesehatan",
        0xF8FAFCFF, WORLD_RS_EXT_X, WORLD_RS_EXT_Y, WORLD_RS_EXT_Z + 0.72,
        10.0, INVALID_PLAYER_ID, INVALID_VEHICLE_ID, 1, 0, 0
    );

    gRsDeskPickup[1] = CreateDynamicPickup(1240, 23, WORLD_RS_INT_X, WORLD_RS_INT_Y, WORLD_RS_INT_Z, WORLD_RS_INT_VW, WORLD_RS_INT_ID, -1, 45.0);
    gRsDeskLabel[1] = CreateDynamic3DTextLabel(
        "{22C55E}[Meja Rawat Interior RS]\n{FFFFFF}Biaya Rawat: {F59E0B}$150\n{38BDF8}/berobat{CBD5E1} untuk memulihkan kesehatan",
        0xF8FAFCFF, WORLD_RS_INT_X, WORLD_RS_INT_Y, WORLD_RS_INT_Z + 0.72,
        10.0, INVALID_PLAYER_ID, INVALID_VEHICLE_ID, 1, WORLD_RS_INT_VW, WORLD_RS_INT_ID
    );
}

stock WorldDokter_DestroyAll()
{
    for (new p = 0; p < MAX_PLAYERS; p++)
    {
        WorldDokter_CleanupPlayer(p);
    }
    for (new i = 0; i < 2; i++)
    {
        if (IsValidDynamicPickup(gRsDeskPickup[i])) DestroyDynamicPickup(gRsDeskPickup[i]);
        if (IsValidDynamic3DTextLabel(gRsDeskLabel[i])) DestroyDynamic3DTextLabel(gRsDeskLabel[i]);
        gRsDeskPickup[i] = STREAMER_TAG_PICKUP:INVALID_STREAMER_ID;
        gRsDeskLabel[i] = STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID;
    }
}

stock WorldDokter_CleanupPlayer(playerid)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS) return;
    if (gDokterState[playerid][dkTimer] != -1)
    {
        KillTimer(gDokterState[playerid][dkTimer]);
        gDokterState[playerid][dkTimer] = -1;
    }
    if (IsValidDynamicActor(gDokterState[playerid][dkActorId]))
    {
        DestroyDynamicActor(gDokterState[playerid][dkActorId]);
    }
    if (IsValidDynamic3DTextLabel(gDokterState[playerid][dkRpLabel]))
    {
        DestroyDynamic3DTextLabel(gDokterState[playerid][dkRpLabel]);
    }
    gDokterState[playerid][dkActorId] = STREAMER_TAG_ACTOR:INVALID_STREAMER_ID;
    gDokterState[playerid][dkRpLabel] = STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID;
    gDokterState[playerid][dkActive] = false;
    gDokterState[playerid][dkPayBusy] = false;
    gDokterState[playerid][dkStage] = 0;
    gDokterState[playerid][dkSessionSeq]++;
}

static stock WorldDokter_UpdateRpLabel(playerid, const text[])
{
    if (!IsValidDynamicActor(gDokterState[playerid][dkActorId])) return;
    if (IsValidDynamic3DTextLabel(gDokterState[playerid][dkRpLabel]))
    {
        DestroyDynamic3DTextLabel(gDokterState[playerid][dkRpLabel]);
        gDokterState[playerid][dkRpLabel] = STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID;
    }

    new Float:ax, Float:ay, Float:az;
    GetDynamicActorPos(gDokterState[playerid][dkActorId], ax, ay, az);
    new pInt = GetPlayerInterior(playerid);
    new pVw = GetPlayerVirtualWorld(playerid);
    gDokterState[playerid][dkRpLabel] = CreateDynamic3DTextLabel(
        text, 0xC2A2DAFF, ax, ay, az + 1.05, 18.0,
        INVALID_PLAYER_ID, INVALID_VEHICLE_ID, 0, pVw, pInt
    );
}

CMD:dokterlokal(playerid, const params[])
{
    #pragma unused params
    if (!gPlayer[playerid][pLoggedIn] || !gPlayer[playerid][pSpawned])
    {
        Hud_Notify(playerid, "error", "Dokter Lokal", "Anda harus masuk ke karakter terlebih dahulu.", 3500);
        return 1;
    }
    if (!gPlayer[playerid][pKnockedDown])
    {
        Hud_Notify(playerid, "info", "Dokter Lokal", "Dokter darurat hanya dapat dipanggil saat Anda pingsan. Untuk berobat biasa, gunakan /berobat di Rumah Sakit.", 4500);
        return 1;
    }
    if (gAdminState[playerid][asJailed] || gAdminState[playerid][pAdminSpectating] || gAdminState[playerid][pAdminNoClip])
    {
        Hud_Notify(playerid, "error", "Dokter Lokal", "Layanan dokter lokal tidak tersedia pada status Anda saat ini.", 3800);
        return 1;
    }
    if (gDokterState[playerid][dkActive] || gDokterState[playerid][dkPayBusy])
    {
        Hud_Notify(playerid, "warning", "Dokter Lokal", "Tim dokter lokal sudah dalam proses menangani Anda.", 3800);
        return 1;
    }

    new now = GetTickCount();
    if (gDokterState[playerid][dkLastCallTick] != 0 && (now - gDokterState[playerid][dkLastCallTick]) >= 0
        && (now - gDokterState[playerid][dkLastCallTick]) < WORLD_DOKTER_COOLDOWN_MS)
    {
        new rem = ((WORLD_DOKTER_COOLDOWN_MS - (now - gDokterState[playerid][dkLastCallTick])) + 999) / 1000;
        new msg[96];
        format(msg, sizeof(msg), "Tunggu %d detik sebelum memanggil dokter lokal lagi.", rem);
        Hud_Notify(playerid, "warning", "Dokter Lokal", msg, 3800);
        return 1;
    }

    if (gPlayer[playerid][pCash] < WORLD_DOKTER_REVIVE_FEE)
    {
        new msg[112];
        format(msg, sizeof(msg), "Uang tunai Anda tidak mencukupi biaya dokter darurat ($%d).", WORLD_DOKTER_REVIVE_FEE);
        Hud_Notify(playerid, "error", "Dokter Lokal", msg, 4200);
        return 1;
    }

    gDokterState[playerid][dkPayBusy] = true;
    if (!Econ_Charge(playerid, ECON_WALLET_CASH, WORLD_DOKTER_REVIVE_FEE, "dokter_lokal", "Dokter Lokal RS", "Pertolongan medis darurat", "OnDokterLokalFeeCharged", 0))
    {
        gDokterState[playerid][dkPayBusy] = false;
        Hud_Notify(playerid, "error", "Dokter Lokal", "Gagal memproses pembayaran layanan dokter (transaksi lain sibuk).", 4000);
    }
    return 1;
}
alias:dokterlokal("dokterloc", "panggildokter")

public OnDokterLokalFeeCharged(charId, playerid, bool:ok, extraArg)
{
    #pragma unused charId, extraArg
    if (playerid == INVALID_PLAYER_ID || !IsPlayerConnected(playerid)) return 1;
    gDokterState[playerid][dkPayBusy] = false;

    if (!ok)
    {
        Hud_Notify(playerid, "error", "Dokter Lokal", "Pembayaran dokter lokal ($500) gagal.", 4000);
        return 1;
    }

    new Float:px, Float:py, Float:pz, Float:pa;
    GetPlayerPos(playerid, px, py, pz);
    GetPlayerFacingAngle(playerid, pa);
    new pInt = GetPlayerInterior(playerid);
    new pVw = GetPlayerVirtualWorld(playerid);

    new Float:ax = px + (floatsin(-pa, degrees) * 0.9);
    new Float:ay = py + (floatcos(-pa, degrees) * 0.9);

    gDokterState[playerid][dkActive] = true;
    gDokterState[playerid][dkStage] = 1;
    gDokterState[playerid][dkLastCallTick] = GetTickCount();
    gDokterState[playerid][dkSessionSeq]++;

    gDokterState[playerid][dkActorId] = CreateDynamicActor(274, ax, ay, pz, pa + 180.0, true, 100.0, pVw, pInt, -1, 50.0);
    ApplyDynamicActorAnimation(gDokterState[playerid][dkActorId], "MEDIC", "CPR", 4.1, 1, 0, 0, 0, 0);
    WorldDokter_UpdateRpLabel(playerid, "* Dokter Lokal membuka kotak P3K dan memeriksa denyut nadi...");
    PlayerPlaySound(playerid, 1054, px, py, pz);

    Hud_Notify(playerid, "info", "Dokter Lokal", "Biaya $500 dibayar. Paramedis sedang memberikan pertolongan darurat...", 4500);
    gDokterState[playerid][dkTimer] = SetTimerEx("OnDokterLokalStep", 4000, false, "ii", playerid, gDokterState[playerid][dkSessionSeq]);
    return 1;
}

public OnDokterLokalStep(playerid, seq)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS) return 1;
    gDokterState[playerid][dkTimer] = -1;
    if (!IsPlayerConnected(playerid) || !gDokterState[playerid][dkActive] || gDokterState[playerid][dkSessionSeq] != seq)
    {
        return 1;
    }

    if (gDokterState[playerid][dkStage] == 1)
    {
        gDokterState[playerid][dkStage] = 2;
        WorldDokter_UpdateRpLabel(playerid, "* Dokter Lokal melakukan teknik CPR dan memberi suntikan penstabil...");
        gDokterState[playerid][dkTimer] = SetTimerEx("OnDokterLokalStep", 4000, false, "ii", playerid, seq);
        return 1;
    }
    if (gDokterState[playerid][dkStage] == 2)
    {
        gDokterState[playerid][dkStage] = 3;
        WorldDokter_UpdateRpLabel(playerid, "* Pasien mulai sadar kembali dan kondisi dinyatakan stabil.");
        gDokterState[playerid][dkTimer] = SetTimerEx("OnDokterLokalStep", 3500, false, "ii", playerid, seq);
        return 1;
    }

    // Tahap selesai: pulihkan karakter dari knockdown secara aman
    Needs_SetKnockdown(playerid, false);
    if (gAdminState[playerid][asFrozen])
    {
        TogglePlayerControllable(playerid, false);
    }
    SetPlayerHealth(playerid, 100.0);
    gPlayer[playerid][pHealth] = 100.0;
    if (gPlayer[playerid][pHunger] < 40) gPlayer[playerid][pHunger] = 40;
    if (gPlayer[playerid][pThirst] < 40) gPlayer[playerid][pThirst] = 40;
    if (gPlayer[playerid][pStress] > 30) gPlayer[playerid][pStress] -= 20;
    Hud_SyncPlayer(playerid, true);

    new Float:px, Float:py, Float:pz;
    GetPlayerPos(playerid, px, py, pz);
    PlayerPlaySound(playerid, 1056, px, py, pz);

    WorldDokter_CleanupPlayer(playerid);
    Hud_Notify(playerid, "success", "Dokter Lokal", "Anda berhasil dipulihkan oleh Dokter Lokal. Jaga kesehatan Anda!", 4500);
    return 1;
}

CMD:berobat(playerid, const params[])
{
    #pragma unused params
    if (!gPlayer[playerid][pLoggedIn] || !gPlayer[playerid][pSpawned])
    {
        Hud_Notify(playerid, "error", "Rumah Sakit", "Anda harus masuk ke karakter terlebih dahulu.", 3500);
        return 1;
    }
    if (gPlayer[playerid][pKnockedDown])
    {
        Hud_Notify(playerid, "info", "Rumah Sakit", "Anda sedang pingsan! Gunakan /dokterlokal untuk pertolongan darurat.", 4200);
        return 1;
    }

    new pInt = GetPlayerInterior(playerid);
    new pVw = GetPlayerVirtualWorld(playerid);
    new bool:nearDesk = false;
    if (pInt == 0 && pVw == 0 && IsPlayerInRangeOfPoint(playerid, WORLD_DOKTER_DESK_RANGE, WORLD_RS_EXT_X, WORLD_RS_EXT_Y, WORLD_RS_EXT_Z))
    {
        nearDesk = true;
    }
    else if (pInt == WORLD_RS_INT_ID && pVw == WORLD_RS_INT_VW
        && IsPlayerInRangeOfPoint(playerid, WORLD_DOKTER_DESK_RANGE, WORLD_RS_INT_X, WORLD_RS_INT_Y, WORLD_RS_INT_Z))
    {
        nearDesk = true;
    }

    if (!nearDesk)
    {
        Hud_Notify(playerid, "info", "Rumah Sakit", "Anda harus berada di meja layanan Dokter Rumah Sakit Baru atau Interior RS.", 4200);
        return 1;
    }

    new Float:hp = 100.0;
    GetPlayerHealth(playerid, hp);
    if (hp >= 99.0 && gPlayer[playerid][pStress] <= 0)
    {
        Hud_Notify(playerid, "info", "Rumah Sakit", "Kondisi kesehatan Anda sudah bugar sepenuhnya.", 3500);
        return 1;
    }
    if (gPlayer[playerid][pCash] < WORLD_DOKTER_HEAL_FEE)
    {
        new msg[96];
        format(msg, sizeof(msg), "Uang tunai tidak cukup untuk biaya berobat ($%d).", WORLD_DOKTER_HEAL_FEE);
        Hud_Notify(playerid, "error", "Rumah Sakit", msg, 3800);
        return 1;
    }

    if (!Econ_Charge(playerid, ECON_WALLET_CASH, WORLD_DOKTER_HEAL_FEE, "rs_treatment", "Rumah Sakit Kota Impian", "Biaya rawat jalan dokter RS", "OnDokterDeskHealCharged", 0))
    {
        Hud_Notify(playerid, "error", "Rumah Sakit", "Gagal memproses biaya berobat (transaksi lain sedang aktif).", 3800);
    }
    return 1;
}
alias:berobat("healrs")

public OnDokterDeskHealCharged(charId, playerid, bool:ok, extraArg)
{
    #pragma unused charId, extraArg
    if (playerid == INVALID_PLAYER_ID || !IsPlayerConnected(playerid)) return 1;

    if (!ok)
    {
        Hud_Notify(playerid, "error", "Rumah Sakit", "Pembayaran biaya berobat ($150) gagal.", 3800);
        return 1;
    }

    SetPlayerHealth(playerid, 100.0);
    gPlayer[playerid][pHealth] = 100.0;
    if (gPlayer[playerid][pStress] >= 25) gPlayer[playerid][pStress] -= 25;
    else gPlayer[playerid][pStress] = 0;
    Hud_SyncPlayer(playerid, true);

    new Float:px, Float:py, Float:pz;
    GetPlayerPos(playerid, px, py, pz);
    PlayerPlaySound(playerid, 1056, px, py, pz);
    Hud_Notify(playerid, "success", "Rumah Sakit", "Perawatan selesai (biaya $150). HP pulih 100% dan stres berkurang.", 4200);
    return 1;
}
