#if defined _SRC_INVENTORY_CONFIG_INC
    #endinput
#endif
#define _SRC_INVENTORY_CONFIG_INC

// Konfigurasi, konstanta result set (terverifikasi runtime MariaDB 10.4.32 + R41-4),
// state transaksi per-pemain, dan helper rollback/recovery inventory.

#define INV_MAX_SLOTS               MAX_INVENTORY_SLOTS
#define INV_MAX_WEIGHT_GRAM         85000
#define INV_MAX_SLOT_QTY            1000000000
#define INV_MAX_CATALOG             MAX_ITEM_CATALOG
#define INV_INTERACT_RANGE          2.5
#define INV_GIVE_RANGE              3.0

#define INV_DROP_EXPIRE_MIN         30
#define INV_MAX_DROPS_PER_CHAR      50
#define INV_MAX_DROPPED             256
#define INV_DROP_CLEANUP_MS         60000

#define INV_MAX_STORAGES            128
#define INV_STORAGE_MAX_SLOTS       50
#define INV_MAX_SHOPS               64
#define INV_MAX_SHOP_ITEMS          512
#define INV_SHOP_MAX_QTY_PER_BUY    ECON_SHOP_MAX_QTY

#define INV_MOVE_COOLDOWN_MS        300
#define INV_USE_COOLDOWN_MS         600
#define INV_DROP_COOLDOWN_MS        800
#define INV_GIVE_COOLDOWN_MS        800
#define INV_STORAGE_COOLDOWN_MS     500
#define INV_SHOP_COOLDOWN_MS        1200

// Konstanta jumlah result set per template SQL (SELECT di indeks INV_RS_* - 1)
#define INV_RS_USE                  12
#define INV_RS_CLEAR                9
#define INV_RS_MOVE                 20
#define INV_RS_PICKUP               24
#define INV_RS_GIVE                 23
#define INV_RS_STORAGE_DEPOSIT      24
#define INV_RS_STORAGE_WITHDRAW     24
#define INV_RS_ADMIN_GRANT          17
#define INV_RS_JOB_GRANT            17
#define INV_RS_JOB_CONSUME          13

// Item ID kartu identitas fisik di tas (010_revisi_ui_cards.sql)
#define INV_ITEM_CARD_KTP           22
#define INV_ITEM_CARD_SIM           23
#define INV_ITEM_CARD_BPJS          24
#define INV_ITEM_CARD_HUNT          25
#define INV_ITEM_JERIGEN_KOSONG     26
#define INV_ITEM_JERIGEN_BENSIN     27
#define INV_ITEM_CASH               112
#define INV_ITEM_RED_MONEY          110

enum E_INV_PLAYER
{
    invSessionSeq,
    bool:invHasSnapshot,
    bool:invTxBusy,
    invLastMoveTick,
    invLastUseTick,
    invLastDropTick,
    invLastGiveTick,
    invLastStorageTick,
    invLastShopTick,
    invNearbyTickCount,
    invLockerId,
    invLockerUntil,
    bool:invLockerOffer,
    invOpenStorageId,
    invGloveboxDbId,
    invOpenStorageAnchorIdx,
    invOpenStorageVehId,
    invOpenStorageFactionId,
    invOpenStorageFamilyId,
    invOpenStoragePropType,
    invOpenStoragePropDbId,
    invOpenShopIdx,
    bool:invCardSyncTried[4]
};

new gInvPlayer[MAX_PLAYERS][E_INV_PLAYER];

// Forward declarations untuk integrasi lintas-modul inventory/storage/shop/CEF
forward Inv_OnEconDbErrorRecovery();
forward Inv_LoadFromDb(playerid);
forward Inv_SendFeedback(playerid, bool:ok, const message[]);
forward Inv_SendNearbyPlayersToCef(playerid);
forward Drop_SendNearbyToCef(playerid);
forward Storage_BroadcastRefresh(storageId);
forward Shop_SendState(playerid);
forward Inv_SyncIdentityCards(playerid);
forward Inv_GrantCardItem(playerid, itemId);
forward Inv_ToggleTasHotkey(playerid);

stock Inv_Browser(playerid)
{
    return gPlayer[playerid][pShopOpen] ? BROWSER_ID_SHOP : BROWSER_ID_INVENTORY;
}

stock bool:Inv_HasPanel(playerid)
{
    return gPlayer[playerid][pInvOpen] || gPlayer[playerid][pShopOpen];
}

stock bool:Inv_IsTxBusy(playerid)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS)
    {
        return false;
    }
    return (gInvPlayer[playerid][invTxBusy] || gEconPlayer[playerid][epTxBusy]);
}

stock Inv_ResetTxPlayerState(playerid)
{
    gInvPlayer[playerid][invSessionSeq]++;
    gInvPlayer[playerid][invHasSnapshot] = false;
    gInvPlayer[playerid][invTxBusy] = false;
    gInvPlayer[playerid][invLastMoveTick] = 0;
    gInvPlayer[playerid][invLastUseTick] = 0;
    gInvPlayer[playerid][invLastDropTick] = 0;
    gInvPlayer[playerid][invLastGiveTick] = 0;
    gInvPlayer[playerid][invLastStorageTick] = 0;
    gInvPlayer[playerid][invLastShopTick] = 0;
    gInvPlayer[playerid][invNearbyTickCount] = 0;
    gInvPlayer[playerid][invOpenStorageId] = 0;
    gInvPlayer[playerid][invLockerId] = 0;
    gInvPlayer[playerid][invLockerUntil] = 0;
    gInvPlayer[playerid][invLockerOffer] = false;
    gInvPlayer[playerid][invGloveboxDbId] = 0;
    gInvPlayer[playerid][invOpenStorageAnchorIdx] = -1;
    gInvPlayer[playerid][invOpenStorageVehId] = 0;
    gInvPlayer[playerid][invOpenStorageFactionId] = 0;
    gInvPlayer[playerid][invOpenStorageFamilyId] = 0;
    gInvPlayer[playerid][invOpenStoragePropType] = 0;
    gInvPlayer[playerid][invOpenStoragePropDbId] = 0;
    gInvPlayer[playerid][invOpenShopIdx] = -1;
    for (new ci = 0; ci < 4; ci++)
    {
        gInvPlayer[playerid][invCardSyncTried][ci] = false;
    }
}

stock Inv_SanitizeText(const src[], dest[], maxLen)
{
    Econ_SanitizeText(src, dest, maxLen);
}

stock Inv_IssueRollback(playerid, seq, const reason[])
{
    new MySQL:tx = Econ_GetTxHandle();
    if (tx == MYSQL_INVALID_HANDLE)
    {
        if (playerid != INVALID_PLAYER_ID && IsPlayerConnected(playerid) && gInvPlayer[playerid][invSessionSeq] == seq)
        {
            gInvPlayer[playerid][invTxBusy] = false;
        }
        return 0;
    }
    mysql_tquery(tx, "ROLLBACK;", "OnInvRollbackDone", "iis", playerid, seq, reason);
    return 1;
}

forward OnInvRollbackDone(playerid, seq, const reason[]);
public OnInvRollbackDone(playerid, seq, const reason[])
{
    if (playerid != INVALID_PLAYER_ID && IsPlayerConnected(playerid) && gInvPlayer[playerid][invSessionSeq] == seq)
    {
        gInvPlayer[playerid][invTxBusy] = false;
        if (gPlayer[playerid][pInvOpen])
        {
            Inv_SendFeedback(playerid, false, reason);
        }
        else if (gPlayer[playerid][pShopOpen])
        {
            CEF_EmitEvent(playerid, BROWSER_ID_SHOP, "shop:result", CEF_BOOL(false), CEF_STR(reason));
        }
        else
        {
            Hud_Notify(playerid, "error", "Tas & Item", reason, 4200);
        }
        Inv_LoadFromDb(playerid);
    }
    return 1;
}

// Dipanggil otomatis dari OnEconInitRollbackDone & OnEconErrorRollbackDone
public Inv_OnEconDbErrorRecovery()
{
    for (new idx = 0; idx < gConnectedCount; idx++)
    {
        new i = gConnectedPlayers[idx];
        if (IsPlayerConnected(i) && gInvPlayer[i][invTxBusy])
        {
            gInvPlayer[i][invTxBusy] = false;
            if (gPlayer[i][pInvOpen])
            {
                Inv_SendFeedback(i, false, "Operasi item dibatalkan karena kesalahan database. Memuat ulang tas...");
                Inv_LoadFromDb(i);
            }
            else if (gPlayer[i][pShopOpen])
            {
                CEF_EmitEvent(i, BROWSER_ID_SHOP, "shop:result", CEF_BOOL(false), CEF_STR("Transaksi dibatalkan karena kesalahan database."));
                Inv_LoadFromDb(i);
            }
        }
    }
    return 1;
}
