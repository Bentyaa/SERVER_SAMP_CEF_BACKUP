#if defined _SRC_WORLD_TOLLS_INC
    #endinput
#endif
#define _SRC_WORLD_TOLLS_INC

// Sistem Gerbang Tol Otomatis (`world_tolls` — 10 jalur exact GM-HOPE-3.0):
//   - Interaksi: klakson (H / KEY_CROUCH) saat mengemudi dalam radius 10.0m, atau /tol.
//   - Pembayaran $100 WAJIB lewat API ekonomi atomik Econ_Charge (nol mutasi pCash langsung!).
//   - Palang model 968 terbuka halus lalu menutup otomatis setelah 10 detik.
//   - 0 %s di SQL, 0 mysql_query sinkron, 0 SendClientMessage notifikasi (100% Hud_Notify).

#define WORLD_MAX_TOLLS             16
#define WORLD_TOLL_INTERACT_RANGE   10.0
#define WORLD_TOLL_BARRIER_SPEED    0.01
#define WORLD_TOLL_AUTOCLOSE_MS     10000
#define WORLD_TOLL_SOUND_OPEN       1052

enum E_WORLD_TOLL
{
    bool:wtActive,
    wtDbId,
    wtLabel[49],
    wtFee,
    Float:wtPosX,
    Float:wtPosY,
    Float:wtPosZ,
    Float:wtPosA,
    Float:wtLabelX,
    Float:wtLabelY,
    Float:wtLabelZ,
    bool:wtIsOpen,
    bool:wtPayBusy,
    wtCloseTimer,
    STREAMER_TAG_OBJECT:wtBarrierObj,
    STREAMER_TAG_3D_TEXT_LABEL:wtLabelObj
};

new gWorldTolls[WORLD_MAX_TOLLS][E_WORLD_TOLL];
new gWorldTollCount = 0;

forward OnWorldTollsLoaded();
forward OnWorldTollFeeCharged(charId, playerid, bool:ok, tollIdx);
forward OnWorldTollAutoClose(tollIdx);

stock WorldTolls_InitState()
{
    for (new i = 0; i < WORLD_MAX_TOLLS; i++)
    {
        gWorldTolls[i][wtActive] = false;
        gWorldTolls[i][wtIsOpen] = false;
        gWorldTolls[i][wtPayBusy] = false;
        gWorldTolls[i][wtCloseTimer] = -1;
        gWorldTolls[i][wtBarrierObj] = STREAMER_TAG_OBJECT:INVALID_STREAMER_ID;
        gWorldTolls[i][wtLabelObj] = STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID;
    }
    gWorldTollCount = 0;
}

stock WorldTolls_DestroyAll()
{
    for (new i = 0; i < WORLD_MAX_TOLLS; i++)
    {
        if (gWorldTolls[i][wtCloseTimer] != -1)
        {
            KillTimer(gWorldTolls[i][wtCloseTimer]);
            gWorldTolls[i][wtCloseTimer] = -1;
        }
        if (gWorldTolls[i][wtActive])
        {
            if (IsValidDynamicObject(gWorldTolls[i][wtBarrierObj])) DestroyDynamicObject(gWorldTolls[i][wtBarrierObj]);
            if (IsValidDynamic3DTextLabel(gWorldTolls[i][wtLabelObj])) DestroyDynamic3DTextLabel(gWorldTolls[i][wtLabelObj]);
            gWorldTolls[i][wtBarrierObj] = STREAMER_TAG_OBJECT:INVALID_STREAMER_ID;
            gWorldTolls[i][wtLabelObj] = STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID;
            gWorldTolls[i][wtActive] = false;
            gWorldTolls[i][wtIsOpen] = false;
            gWorldTolls[i][wtPayBusy] = false;
        }
    }
    gWorldTollCount = 0;
}

stock WorldTolls_LoadFromDb()
{
    if (!Db_IsConnected())
    {
        print("[WORLD][TOLLS] DB belum terhubung; melewati pemuatan world_tolls.");
        return 0;
    }
    mysql_tquery(
        gDbHandle,
        "SELECT id, label, fee, pos_x, pos_y, pos_z, pos_a, label_x, label_y, label_z FROM world_tolls ORDER BY id ASC",
        "OnWorldTollsLoaded"
    );
    return 1;
}

public OnWorldTollsLoaded()
{
    WorldTolls_DestroyAll();
    new rows = cache_num_rows();
    new loaded = 0;

    for (new r = 0; r < rows && loaded < WORLD_MAX_TOLLS; r++)
    {
        gWorldTolls[loaded][wtActive] = true;
        gWorldTolls[loaded][wtIsOpen] = false;
        gWorldTolls[loaded][wtPayBusy] = false;
        gWorldTolls[loaded][wtCloseTimer] = -1;

        cache_get_value_name_int(r, "id", gWorldTolls[loaded][wtDbId]);
        cache_get_value_name(r, "label", gWorldTolls[loaded][wtLabel], 49);
        cache_get_value_name_int(r, "fee", gWorldTolls[loaded][wtFee]);
        cache_get_value_name_float(r, "pos_x", gWorldTolls[loaded][wtPosX]);
        cache_get_value_name_float(r, "pos_y", gWorldTolls[loaded][wtPosY]);
        cache_get_value_name_float(r, "pos_z", gWorldTolls[loaded][wtPosZ]);
        cache_get_value_name_float(r, "pos_a", gWorldTolls[loaded][wtPosA]);
        cache_get_value_name_float(r, "label_x", gWorldTolls[loaded][wtLabelX]);
        cache_get_value_name_float(r, "label_y", gWorldTolls[loaded][wtLabelY]);
        cache_get_value_name_float(r, "label_z", gWorldTolls[loaded][wtLabelZ]);

        // Palang tol model 968 dalam posisi tertutup (rotY = 90.0)
        gWorldTolls[loaded][wtBarrierObj] = CreateDynamicObject(
            968,
            gWorldTolls[loaded][wtPosX], gWorldTolls[loaded][wtPosY], gWorldTolls[loaded][wtPosZ] + 0.75,
            0.0, 90.0, gWorldTolls[loaded][wtPosA] + 180.0,
            0, 0, -1, 150.0, 150.0
        );

        new lbl[160];
        format(lbl, sizeof(lbl), "{F59E0B}[%s]\n{FFFFFF}Tarif: {22C55E}$%d\n{38BDF8}Klakson (H){CBD5E1} atau {38BDF8}/tol",
            gWorldTolls[loaded][wtLabel], gWorldTolls[loaded][wtFee]);
        gWorldTolls[loaded][wtLabelObj] = CreateDynamic3DTextLabel(
            lbl, 0xF8FAFCFF,
            gWorldTolls[loaded][wtLabelX], gWorldTolls[loaded][wtLabelY], gWorldTolls[loaded][wtLabelZ] + 0.55,
            12.0, INVALID_PLAYER_ID, INVALID_VEHICLE_ID, 1, 0, 0
        );
        loaded++;
    }

    gWorldTollCount = loaded;
    printf("[WORLD][TOLLS] Memuat %d jalur gerbang tol otomatis dari MariaDB.", loaded);
    return 1;
}

static stock WorldTolls_FindNearest(playerid)
{
    if (GetPlayerInterior(playerid) != 0 || GetPlayerVirtualWorld(playerid) != 0)
    {
        return -1;
    }
    new Float:px, Float:py, Float:pz;
    GetPlayerPos(playerid, px, py, pz);

    new bestIdx = -1;
    new Float:bestDist = WORLD_TOLL_INTERACT_RANGE + 0.01;
    for (new i = 0; i < WORLD_MAX_TOLLS; i++)
    {
        if (!gWorldTolls[i][wtActive]) continue;
        new Float:dx = px - gWorldTolls[i][wtPosX];
        new Float:dy = py - gWorldTolls[i][wtPosY];
        new Float:dz = pz - gWorldTolls[i][wtPosZ];
        new Float:dist = floatsqroot(dx * dx + dy * dy + dz * dz);
        if (dist < bestDist)
        {
            bestDist = dist;
            bestIdx = i;
        }
    }
    return bestIdx;
}

static stock WorldTolls_OpenBarrier(tollIdx)
{
    if (tollIdx < 0 || tollIdx >= WORLD_MAX_TOLLS || !gWorldTolls[tollIdx][wtActive]) return;
    if (gWorldTolls[tollIdx][wtCloseTimer] != -1)
    {
        KillTimer(gWorldTolls[tollIdx][wtCloseTimer]);
        gWorldTolls[tollIdx][wtCloseTimer] = -1;
    }

    gWorldTolls[tollIdx][wtIsOpen] = true;
    // Delta posisi Z 0.05 dengan speed 0.01 membuat rotasi palang 90 -> 0 derajat halus di klien SA-MP
    MoveDynamicObject(
        gWorldTolls[tollIdx][wtBarrierObj],
        gWorldTolls[tollIdx][wtPosX], gWorldTolls[tollIdx][wtPosY], gWorldTolls[tollIdx][wtPosZ] + 0.70,
        WORLD_TOLL_BARRIER_SPEED,
        0.0, 0.0, gWorldTolls[tollIdx][wtPosA] + 180.0
    );
    gWorldTolls[tollIdx][wtCloseTimer] = SetTimerEx("OnWorldTollAutoClose", WORLD_TOLL_AUTOCLOSE_MS, false, "i", tollIdx);
}

public OnWorldTollAutoClose(tollIdx)
{
    if (tollIdx < 0 || tollIdx >= WORLD_MAX_TOLLS) return 1;
    gWorldTolls[tollIdx][wtCloseTimer] = -1;
    if (!gWorldTolls[tollIdx][wtActive]) return 1;

    gWorldTolls[tollIdx][wtIsOpen] = false;
    MoveDynamicObject(
        gWorldTolls[tollIdx][wtBarrierObj],
        gWorldTolls[tollIdx][wtPosX], gWorldTolls[tollIdx][wtPosY], gWorldTolls[tollIdx][wtPosZ] + 0.75,
        WORLD_TOLL_BARRIER_SPEED,
        0.0, 90.0, gWorldTolls[tollIdx][wtPosA] + 180.0
    );
    return 1;
}

stock bool:WorldTolls_TryPayNearest(playerid, bool:silentIfNone = true)
{
    if (!gPlayer[playerid][pLoggedIn] || !gPlayer[playerid][pSpawned] || gPlayer[playerid][pKnockedDown]) return false;

    new idx = WorldTolls_FindNearest(playerid);
    if (idx == -1)
    {
        if (!silentIfNone)
        {
            Hud_Notify(playerid, "info", "Gerbang Tol", "Anda tidak berada di dekat gerbang tol.", 3200);
        }
        return false;
    }

    if (gWorldTolls[idx][wtIsOpen])
    {
        Hud_Notify(playerid, "info", "Gerbang Tol", "Palang tol sedang terbuka. Silakan melintas dengan hati-hati.", 3000);
        return true;
    }
    if (gWorldTolls[idx][wtPayBusy])
    {
        Hud_Notify(playerid, "warning", "Gerbang Tol", "Gerbang tol sedang memproses pembayaran lain. Tunggu sesaat.", 3000);
        return true;
    }

    new fee = gWorldTolls[idx][wtFee];
    if (fee <= 0)
    {
        WorldTolls_OpenBarrier(idx);
        PlayerPlaySound(playerid, WORLD_TOLL_SOUND_OPEN, 0.0, 0.0, 0.0);
        Hud_Notify(playerid, "success", "Gerbang Tol", "Palang tol terbuka (bebas biaya). Menutup dalam 10 detik.", 3500);
        return true;
    }

    if (gPlayer[playerid][pCash] < fee)
    {
        new msg[112];
        format(msg, sizeof(msg), "Uang tunai tidak cukup untuk membayar tarif tol ($%d).", fee);
        Hud_Notify(playerid, "error", "Gerbang Tol", msg, 3800);
        return true;
    }

    gWorldTolls[idx][wtPayBusy] = true;
    if (!Econ_Charge(playerid, ECON_WALLET_CASH, fee, "toll_fee", gWorldTolls[idx][wtLabel], "Biaya melintas gerbang tol", "OnWorldTollFeeCharged", idx))
    {
        gWorldTolls[idx][wtPayBusy] = false;
        Hud_Notify(playerid, "error", "Gerbang Tol", "Transaksi tol gagal dimulai (transaksi lain sedang berjalan).", 3500);
    }
    return true;
}

public OnWorldTollFeeCharged(charId, playerid, bool:ok, tollIdx)
{
    #pragma unused charId
    if (tollIdx >= 0 && tollIdx < WORLD_MAX_TOLLS)
    {
        gWorldTolls[tollIdx][wtPayBusy] = false;
    }
    if (!ok)
    {
        if (playerid != INVALID_PLAYER_ID && IsPlayerConnected(playerid))
        {
            Hud_Notify(playerid, "error", "Gerbang Tol", "Pembayaran tol gagal (saldo tunai tidak mencukupi).", 3800);
        }
        return 1;
    }

    if (tollIdx >= 0 && tollIdx < WORLD_MAX_TOLLS && gWorldTolls[tollIdx][wtActive])
    {
        WorldTolls_OpenBarrier(tollIdx);
        if (playerid != INVALID_PLAYER_ID && IsPlayerConnected(playerid))
        {
            PlayerPlaySound(playerid, WORLD_TOLL_SOUND_OPEN, 0.0, 0.0, 0.0);
            new msg[128];
            format(msg, sizeof(msg), "Tarif $%d dibayar di %s. Palang menutup dalam 10 detik.",
                gWorldTolls[tollIdx][wtFee], gWorldTolls[tollIdx][wtLabel]);
            Hud_Notify(playerid, "success", "Gerbang Tol", msg, 4000);
        }
    }
    return 1;
}

CMD:tol(playerid, const params[])
{
    #pragma unused params
    WorldTolls_TryPayNearest(playerid, false);
    return 1;
}
alias:tol("toll", "bayartol")

CMD:gototol(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn]) return 1;
    if (!Admin_HasActionPerm(playerid, ACT_TP_COORDS))
    {
        Admin_LogAuthDenied(playerid, "cmd:gototol");
        Hud_Notify(playerid, "error", "Akses Ditolak", "Perintah /gototol minimal Moderator (Level 2).", 3800);
        return 1;
    }
    new tollId = 0;
    if (sscanf(params, "d", tollId))
    {
        Hud_Notify(playerid, "info", "Penggunaan /gototol", "/gototol [id 1-10]", 3800);
        return 1;
    }
    for (new i = 0; i < WORLD_MAX_TOLLS; i++)
    {
        if (gWorldTolls[i][wtActive] && gWorldTolls[i][wtDbId] == tollId)
        {
            AdminWorld_SaveBackPos(playerid);
            SetPlayerInterior(playerid, 0);
            SetPlayerVirtualWorld(playerid, 0);
            SetPlayerPos(playerid, gWorldTolls[i][wtLabelX], gWorldTolls[i][wtLabelY], gWorldTolls[i][wtLabelZ] + 0.5);
            Streamer_UpdateEx(playerid, gWorldTolls[i][wtLabelX], gWorldTolls[i][wtLabelY], gWorldTolls[i][wtLabelZ] + 0.5, 0, 0, STREAMER_TYPE_OBJECT, -1, 0);
            new msg[96];
            format(msg, sizeof(msg), "Teleport ke Tol #%d (%s).", tollId, gWorldTolls[i][wtLabel]);
            Hud_Notify(playerid, "success", "Teleport Tol", msg, 3500);
            return 1;
        }
    }
    Hud_Notify(playerid, "error", "Gerbang Tol", "ID tol tidak ditemukan (1-10).", 3500);
    return 1;
}
