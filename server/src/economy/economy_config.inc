#if defined _SRC_ECONOMY_CONFIG_INC
    #endinput
#endif
#define _SRC_ECONOMY_CONFIG_INC

// Konfigurasi, konstanta result set (terverifikasi runtime MariaDB 10.4.32 + R41-4),
// state ekonomi per-pemain, parser nominal ketat, dan helper token transfer.

#define ECON_MAX_ATMS               64
#define ECON_ATM_MODEL              2942
#define ECON_ATM_RANGE              2.5

#define ECON_MIN_TX_AMOUNT          1
#define ECON_MAX_TX_AMOUNT          50000000
#define ECON_MAX_BALANCE            1000000000
#define ECON_MAX_PAYDAY_ACCRUED     5000000

#define ECON_PAYDAY_INTERVAL_MIN    60
#define ECON_PAYDAY_BASE_SALARY     1500
#define ECON_PAYDAY_MAX_INTEREST    25000

#define ECON_TX_COOLDOWN_MS         1500
#define ECON_LOOKUP_COOLDOWN_MS     500
#define ECON_HISTORY_COOLDOWN_MS    1000
#define ECON_TRANSFER_TOKEN_TTL_MS  30000
#define ECON_ACCOUNT_LEN            8
#define ECON_MAX_NOTE_LEN           64
#define ECON_MAX_HISTORY_ROWS       20
#define ECON_ACCOUNT_RETRY_MAX      3

// Konstanta jumlah result set per template SQL (SELECT selalu di indeks ECON_RS_* - 1)
#define ECON_RS_DEPOSIT             8
#define ECON_RS_WITHDRAW            8
#define ECON_RS_TRANSFER            12
#define ECON_RS_PAYDAY_ACCRUE       7
#define ECON_RS_PAYDAY_CLAIM        10
#define ECON_RS_API_MUTATE          8
#define ECON_RS_ADMIN_ADJUST        11
#define ECON_RS_CHARGE_SHOP_ITEM    24

#define ECON_SHOP_MAX_QTY           20
#define ECON_SLOW_TX_WARN_MS        150
#define ECON_QUEUE_WARN_DEPTH       6

enum E_ECON_WALLET
{
    ECON_WALLET_CASH = 0,
    ECON_WALLET_BANK = 1
};

// Jenis grant terstruktur untuk Econ_ChargeWithGrant (whitelist ketat, tanpa fragmen SQL mentah)
enum E_ECON_GRANT_KIND
{
    ECON_GRANT_SHOP_ITEM = 1
};

enum
{
    ECON_ACT_NONE = 0,
    ECON_ACT_DEPOSIT,
    ECON_ACT_WITHDRAW,
    ECON_ACT_TRANSFER,
    ECON_ACT_PAYDAY_CLAIM,
    ECON_ACT_PAYDAY_ACCRUE,
    ECON_ACT_API_CHARGE,
    ECON_ACT_API_CREDIT,
    ECON_ACT_ADMIN_SET,
    ECON_ACT_ADMIN_GIVE,
    ECON_ACT_ADMIN_SET_BANK,
    ECON_ACT_SHOP_BUY,
    ECON_ACT_GOPAY_TOPUP,
    ECON_ACT_GOPAY_PAY,
    ECON_ACT_RED_WASH,
    ECON_ACT_RED_ADJUST
};

enum E_ECON_PLAYER
{
    epSessionSeq,
    bool:epTxBusy,
    epLastTxTick,
    epLastLookupTick,
    epLastHistTick,
    epBankAccount[17],
    bool:epAccountAssigning,
    epPaydayMinutes,
    epPaydayAccrued,
    bool:epTransferTokenActive,
    epTransferToken[65],
    epTransferTokenCreatedMs,
    epTransferTargetCharId,
    epTransferTargetUserId,
    epTransferTargetAccount[17],
    epTransferTargetName[MAX_PLAYER_NAME + 1],
    epTransferAmount,
    epTransferNote[ECON_MAX_NOTE_LEN + 1]
};

new gEconPlayer[MAX_PLAYERS][E_ECON_PLAYER];
new gEconTokenSeq = 0;

// Forward declarations untuk integrasi lintas-file ekonomi & HUD
forward Econ_ResetPlayer(playerid);
forward Econ_GetPaydayMinutes(playerid);
forward Econ_OnQueryError(errorid, const error[], const callback[], MySQL:handle);
forward Bank_Open(playerid);
forward Bank_Close(playerid);
forward Bank_SendState(playerid);
forward Bank_SendResult(playerid, bool:ok, const action[], const message[]);
forward Bank_FetchHistory(playerid);
forward bool:Atm_IsPlayerNearAny(playerid);
forward Hud_SendToast(playerid, const tone[], const title[], const message[], durationMs);

stock bool:Econ_HasAdminLevel(playerid, minLevel)
{
    if (IsPlayerAdmin(playerid))
    {
        return true;
    }
    return (gPlayer[playerid][pAdminLevel] >= minLevel);
}

stock Econ_ClearTransferToken(playerid)
{
    gEconPlayer[playerid][epTransferTokenActive] = false;
    gEconPlayer[playerid][epTransferToken][0] = '\0';
    gEconPlayer[playerid][epTransferTokenCreatedMs] = 0;
    gEconPlayer[playerid][epTransferTargetCharId] = 0;
    gEconPlayer[playerid][epTransferTargetUserId] = 0;
    gEconPlayer[playerid][epTransferTargetAccount][0] = '\0';
    gEconPlayer[playerid][epTransferTargetName][0] = '\0';
    gEconPlayer[playerid][epTransferAmount] = 0;
    gEconPlayer[playerid][epTransferNote][0] = '\0';
}

public Econ_ResetPlayer(playerid)
{
    gEconPlayer[playerid][epSessionSeq]++;
    gEconPlayer[playerid][epTxBusy] = false;
    gEconPlayer[playerid][epLastTxTick] = 0;
    gEconPlayer[playerid][epLastLookupTick] = 0;
    gEconPlayer[playerid][epLastHistTick] = 0;
    gEconPlayer[playerid][epBankAccount][0] = '\0';
    gEconPlayer[playerid][epAccountAssigning] = false;
    gEconPlayer[playerid][epPaydayMinutes] = 0;
    gEconPlayer[playerid][epPaydayAccrued] = 0;
    Econ_ClearTransferToken(playerid);
    return 1;
}

public Econ_GetPaydayMinutes(playerid)
{
    return gEconPlayer[playerid][epPaydayMinutes];
}

stock Econ_FindOnlineByCharId(charId)
{
    if (charId <= 0)
    {
        return INVALID_PLAYER_ID;
    }
    for (new idx = 0; idx < gConnectedCount; idx++)
    {
        new i = gConnectedPlayers[idx];
        if (IsPlayerConnected(i) && gPlayer[i][pLoggedIn] && gPlayer[i][pCharId] == charId)
        {
            return i;
        }
    }
    return INVALID_PLAYER_ID;
}

// Parser nominal ketat: hanya digit ASCII '0'..'9', panjang 1..9 (anti overflow 32-bit, anti minus/desimal/spasi)
stock bool:Econ_ParsePositiveInt(const str[], &outVal)
{
    outVal = 0;
    new len = strlen(str);
    if (len < 1 || len > 9)
    {
        return false;
    }

    new acc = 0;
    for (new i = 0; i < len; i++)
    {
        new c = str[i];
        if (c < '0' || c > '9')
        {
            return false;
        }
        new digit = c - '0';
        // Cegah overflow sebelum perkalian (maks 999_999_999 < INT_MAX)
        if (acc > 214748364 || (acc == 214748364 && digit > 7))
        {
            return false;
        }
        acc = (acc * 10) + digit;
    }

    if (acc < ECON_MIN_TX_AMOUNT)
    {
        return false;
    }
    outVal = acc;
    return true;
}

// Rekening bank wajib tepat 8 digit ASCII
stock bool:Econ_IsValidAccountNumber(const str[])
{
    if (strlen(str) != ECON_ACCOUNT_LEN)
    {
        return false;
    }
    for (new i = 0; i < ECON_ACCOUNT_LEN; i++)
    {
        if (str[i] < '0' || str[i] > '9')
        {
            return false;
        }
    }
    return true;
}

// Sanitasi catatan/label: hapus karakter kontrol & pemisah payload CEF ('|', '~', '<', '>')
stock Econ_SanitizeText(const src[], dest[], maxLen)
{
    new outIdx = 0;
    new len = strlen(src);
    new start = 0;
    while (start < len && (src[start] == ' ' || src[start] == '\t'))
    {
        start++;
    }
    new end = len;
    while (end > start && (src[end - 1] == ' ' || src[end - 1] == '\t' || src[end - 1] == '\r' || src[end - 1] == '\n'))
    {
        end--;
    }

    for (new i = start; i < end && outIdx < (maxLen - 1); i++)
    {
        new c = src[i];
        if (c < 0x20 || c == 0x7F || c == '|' || c == '~' || c == '<' || c == '>')
        {
            continue;
        }
        dest[outIdx++] = c;
    }
    dest[outIdx] = '\0';
}

// Format deterministik identik dengan migrasi 003a: LPAD(10000000 + id, 8, '0')
stock Econ_FormatAccountFromId(charId, dest[], maxLen)
{
    format(dest, maxLen, "%08d", 10000000 + charId);
}

// Token konfirmasi transfer berentropi tinggi (64-hex / 256-bit SHA-256), sekali pakai
stock Econ_GenerateTransferToken(playerid, targetCharId, dest[], maxLen)
{
    gEconTokenSeq++;
    new seed[160], salt[64];
    format(seed, sizeof(seed), "%d:%d:%d:%d:%d:%d:%d:%d",
        gettime(),
        GetTickCount(),
        playerid,
        gPlayer[playerid][pCharId],
        targetCharId,
        gEconTokenSeq,
        random(0x7FFFFFFF),
        random(0x7FFFFFFF)
    );
    format(salt, sizeof(salt), "KI_XFER_%d_%d_%d",
        random(0x7FFFFFFF),
        random(0x7FFFFFFF),
        gEconPlayer[playerid][epSessionSeq]
    );
    SHA256_Hash(seed, salt, dest, maxLen);
}

stock Econ_ActionToName(actionCode, dest[], maxLen)
{
    switch (actionCode)
    {
        case ECON_ACT_DEPOSIT:       format(dest, maxLen, "deposit");
        case ECON_ACT_WITHDRAW:      format(dest, maxLen, "withdraw");
        case ECON_ACT_TRANSFER:      format(dest, maxLen, "transfer");
        case ECON_ACT_PAYDAY_CLAIM:  format(dest, maxLen, "payday");
        case ECON_ACT_PAYDAY_ACCRUE: format(dest, maxLen, "payday_accrue");
        case ECON_ACT_API_CHARGE:    format(dest, maxLen, "charge");
        case ECON_ACT_API_CREDIT:    format(dest, maxLen, "credit");
        case ECON_ACT_ADMIN_SET:      format(dest, maxLen, "setmoney");
        case ECON_ACT_ADMIN_GIVE:     format(dest, maxLen, "givemoney");
        case ECON_ACT_ADMIN_SET_BANK: format(dest, maxLen, "setbankmoney");
        case ECON_ACT_SHOP_BUY:       format(dest, maxLen, "shop_buy");
        case ECON_ACT_GOPAY_TOPUP:    format(dest, maxLen, "gopay_topup");
        case ECON_ACT_GOPAY_PAY:      format(dest, maxLen, "gopay_pay");
        case ECON_ACT_RED_WASH:       format(dest, maxLen, "red_wash");
        case ECON_ACT_RED_ADJUST:     format(dest, maxLen, "red_adjust");
        default:                      format(dest, maxLen, "economy");
    }
}

stock Econ_SyncPlayerMoney(playerid, cash, bank, paydayAccrued = -1)
{
    if (!IsPlayerConnected(playerid) || !gPlayer[playerid][pLoggedIn])
    {
        return 0;
    }

    if (cash != gPlayer[playerid][pCash]) CallLocalFunction("Inv_LoadFromDb", "i", playerid);
    gPlayer[playerid][pCash] = cash;
    gPlayer[playerid][pBank] = bank;
    if (paydayAccrued >= 0)
    {
        gEconPlayer[playerid][epPaydayAccrued] = paydayAccrued;
    }

    Player_ApplyMoney(playerid);
    Hud_SyncPlayer(playerid, false);

    if (gPlayer[playerid][pBankOpen])
    {
        Bank_SendState(playerid);
    }
    return 1;
}
