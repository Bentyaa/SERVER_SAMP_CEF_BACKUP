#if defined _SRC_ADMIN_CONFIG_INC
    #endinput
#endif
#define _SRC_ADMIN_CONFIG_INC

// Konfigurasi terpusat sistem admin — SATU sumber kebenaran matriks hak akses
// (digunakan oleh penegakan server Admin_HasActionPerm sekaligus pembangkit capabilities UI).

#define ADMIN_MAX_LEVEL                 5
#define ADMIN_LOCKED_LEVEL              99

#define ADMIN_REASON_MIN_LEN            10
#define ADMIN_REASON_MAX_LEN            120
#define ADMIN_DM_MIN_LEN                5
#define ADMIN_DM_MAX_LEN                160
#define ADMIN_CHAT_MAX_LEN              128

// Batas durasi ban (menit) — selaras seed tabel admin_ranks di 003c1
#define ADMIN_BAN_MAX_MIN_LV2           1440        // 24 jam
#define ADMIN_BAN_MAX_MIN_LV3           20160       // 14 hari
#define ADMIN_BAN_CONFIRM_MIN           1440        // > 24 jam (atau permanen) wajib konfirmasi 2 langkah

// Batas durasi mute, jail, & note (Irisan 3 + Revisi detik/menit — waktu DB)
#define ADMIN_MUTE_MAX_MIN_LV1          60          // Helper maks 60 menit
#define ADMIN_MUTE_MAX_MIN_LV2          1440        // Moderator+ maks 24 jam
#define ADMIN_MUTE_MIN_SEC              10          // Minimal 10 detik
#define ADMIN_MUTE_MAX_SEC_LV1          3600        // Helper maks 60 menit (3600 detik)
#define ADMIN_MUTE_MAX_SEC_LV2          86400       // Moderator+ maks 24 jam (86400 detik)
#define ADMIN_JAIL_MAX_MIN              1440        // Maks 24 jam per aksi
#define ADMIN_JAIL_MIN_SEC              10          // Minimal 10 detik
#define ADMIN_JAIL_MAX_SEC              86400       // Maks 24 jam (86400 detik)
#define ADMIN_NOTE_MIN_LEN              5
#define ADMIN_NOTE_MAX_LEN              250

// Konstanta Tab Main & Pengumuman (Irisan 4)
#define ADMIN_ANN_MIN_LEN               5
#define ADMIN_ANN_MAX_LEN               180
#define ADMIN_CLEAR_AREA_MAX_RADIUS     100.0
#define ADMIN_IDS_RANGE                 40.0
#define ADMIN_IDS_MAX_VIEWERS           24
#define ADMIN_IDS_MAX_LABELS            48

// Konstanta NoClip, Tiket Report/Ask, & Utilitas (Irisan 5)
#define ADMIN_REPORT_MIN_LEN            8
#define ADMIN_REPORT_MAX_LEN            220
#define ADMIN_REPORT_REPLY_MIN_LEN      5
#define ADMIN_REPORT_COOLDOWN_MS        30000
#define ADMIN_REPORT_MAX_OPEN           1
#define ADMIN_REPORT_TIMEOUT_SEC        600         // 10 menit auto-close bila belum di-claim admin
#define ADMIN_DISCONNECT_MARKER_MAX     32
#define ADMIN_DISCONNECT_MARKER_MS      30000       // 30 detik penanda 3D lokasi disconnect/crash
#define ADMIN_NOCLIP_CAM_MODEL          19300
#define ADMIN_NOCLIP_MOVE_SPEED         24.0
#define ADMIN_NOCLIP_FAST_SPEED         72.0
#define ADMIN_NOCLIP_SLOW_SPEED         7.0
#define ADMIN_NOCLIP_STEP_DIST          30.0
#define ADMIN_MAX_CHAR_LEVEL            100
#define ADMIN_MAX_MT_MINUTES            60

// Koordinat sel Admin Jail (Interior 6 LSPD) & titik bebas
#define ADMIN_JAIL_POS_X                264.6288
#define ADMIN_JAIL_POS_Y                77.5742
#define ADMIN_JAIL_POS_Z                1001.0391
#define ADMIN_JAIL_POS_A                270.0
#define ADMIN_JAIL_INTERIOR             6
#define ADMIN_JAIL_VW_BASE              9000
#define ADMIN_JAIL_RELEASE_X            1552.4500
#define ADMIN_JAIL_RELEASE_Y            -1675.6000
#define ADMIN_JAIL_RELEASE_Z            16.1953
#define ADMIN_JAIL_RELEASE_A            90.0

// Batas nominal per aksi untuk /setmoney & /givemoney (Lv 5, lewat Econ_* API)
#define ADMIN_MAX_SETMONEY_CAP          50000000    // $50.000.000
#define ADMIN_MAX_GIVEMONEY_DELTA       10000000    // +/-$10.000.000

// Masa berlaku konfirmasi 2 langkah di chat (ms)
#define ADMIN_CONFIRM_TTL_MS            30000

// Batas laju (rate limit) per kategori aksi (ms)
#define ADMIN_RL_ACTION_MS              1000
#define ADMIN_RL_DM_MS                  3000
#define ADMIN_RL_BAN_MS                 3000
#define ADMIN_RL_HEAVY_MS               5000
#define ADMIN_RL_ANNOUNCE_MS            10000
#define ADMIN_RL_CLEAR_AREA_MS          30000
#define ADMIN_RL_HEAL_ALL_MS            60000
#define ADMIN_RL_WINDOW_MS              30000
#define ADMIN_RL_AUDIT_THRESHOLD        5

#define COLOR_ADMIN_CHAT                0x38BDF8FF
#define COLOR_ADMIN_DM                  0xFBBF24FF
#define COLOR_ADMIN_DUTY                0xFB7185FF
#define COLOR_PLAYER_DEFAULT            0xF8FAFCFF

// Matriks aksi admin terpusat (1-ke-1 dengan docs/port/ADMIN.md §5.3)
enum E_ADMIN_ACTION
{
    ACT_OPEN_PANEL = 0,
    ACT_ADUTY,
    ACT_ADMIN_CHAT,
    ACT_VIEW_DASHBOARD,
    ACT_VIEW_PLAYERS,
    ACT_GOTO,
    ACT_BRING,
    ACT_SPECTATE,
    ACT_HEAL_PLAYER,
    ACT_HEAL_SELF,
    ACT_DM_PLAYER,
    ACT_FREEZE,
    ACT_WARN,
    ACT_MUTE,
    ACT_KICK,
    ACT_VIEW_HISTORY,
    ACT_NOTES_VIEW_ADD,
    ACT_TOGGLE_IDS,
    ACT_TP_WAYPOINT,
    ACT_COPY_COORDS,
    ACT_REPORTS_HANDLE,
    ACT_JAIL,
    ACT_UNWARN,
    ACT_BAN_24H,
    ACT_UNBAN_OWN,
    ACT_VIEW_BANS,
    ACT_VIEW_LOGS,
    ACT_ANNOUNCE,
    ACT_TP_COORDS,
    ACT_SET_HP_NEEDS,
    ACT_GOD_MODE,
    ACT_VEH_FIX_DEL,
    ACT_BAN_14D,
    ACT_UNBAN_ANY,
    ACT_CLEAR_AREA,
    ACT_AHIDE_STAFF,
    ACT_NOCLIP,
    ACT_BAN_PERM,
    ACT_HEAL_ALL,
    ACT_VIEW_SEC_LOGS,
    ACT_CLEAR_WARN_TOOLS,
    ACT_MONEY_ADJUST,
    ACT_VIEW_IDENTIFIERS,
    ACT_SET_ADMIN,
    ACT_ITEM_PANEL,
    ACT_CLEAR_INV,
    ACT_SET_FACTION
};

// Level minimal per aksi — SATU sumber kebenaran
stock const gAdminActionMinLevel[E_ADMIN_ACTION] =
{
    1,  // ACT_OPEN_PANEL
    1,  // ACT_ADUTY
    1,  // ACT_ADMIN_CHAT
    1,  // ACT_VIEW_DASHBOARD
    1,  // ACT_VIEW_PLAYERS
    1,  // ACT_GOTO
    1,  // ACT_BRING
    1,  // ACT_SPECTATE
    1,  // ACT_HEAL_PLAYER
    1,  // ACT_HEAL_SELF
    1,  // ACT_DM_PLAYER        (diputuskan Lv 1)
    1,  // ACT_FREEZE
    1,  // ACT_WARN
    1,  // ACT_MUTE
    1,  // ACT_KICK
    1,  // ACT_VIEW_HISTORY
    1,  // ACT_NOTES_VIEW_ADD
    1,  // ACT_TOGGLE_IDS
    1,  // ACT_TP_WAYPOINT
    1,  // ACT_COPY_COORDS
    1,  // ACT_REPORTS_HANDLE
    2,  // ACT_JAIL
    2,  // ACT_UNWARN
    2,  // ACT_BAN_24H          (maks 24 jam)
    2,  // ACT_UNBAN_OWN
    2,  // ACT_VIEW_BANS
    2,  // ACT_VIEW_LOGS
    2,  // ACT_ANNOUNCE
    2,  // ACT_TP_COORDS
    2,  // ACT_SET_HP_NEEDS
    2,  // ACT_GOD_MODE
    2,  // ACT_VEH_FIX_DEL
    3,  // ACT_BAN_14D          (maks 14 hari)
    3,  // ACT_UNBAN_ANY
    3,  // ACT_CLEAR_AREA
    3,  // ACT_AHIDE_STAFF
    3,  // ACT_NOCLIP
    4,  // ACT_BAN_PERM         (permanen / >14 hari, re-check DB)
    4,  // ACT_HEAL_ALL         (re-check DB)
    4,  // ACT_VIEW_SEC_LOGS
    4,  // ACT_CLEAR_WARN_TOOLS (re-check DB)
    5,  // ACT_MONEY_ADJUST     (users.role=5 + re-check DB, bukan RCON polos)
    5,  // ACT_VIEW_IDENTIFIERS (users.role=5 + re-check DB, bukan RCON polos)
    5,  // ACT_SET_ADMIN        (users.role=5 + re-check DB, bukan RCON polos)
    2,  // ACT_ITEM_PANEL       (Give Item — Moderator+, selaras /beriitem)
    3,  // ACT_CLEAR_INV        (Clear Inv — Senior Admin+, selaras /clearinv)
    3   // ACT_SET_FACTION      (Set Faksi — Senior Admin+, selaras /setfaction)
};

// Aksi destruktif Lv 4+ yang WAJIB membaca ulang users.role dari DB (async) sebelum eksekusi
stock const bool:gAdminActionNeedsDbCheck[E_ADMIN_ACTION] =
{
    false, false, false, false, false, false, false, false, false, false,
    false, false, false, false, false, false, false, false, false, false,
    false, false, false, false, false, false, false, false, false, false,
    false, false, false, false, false, false, false,
    true,  // ACT_BAN_PERM
    true,  // ACT_HEAL_ALL
    false, // ACT_VIEW_SEC_LOGS
    true,  // ACT_CLEAR_WARN_TOOLS
    true,  // ACT_MONEY_ADJUST
    true,  // ACT_VIEW_IDENTIFIERS
    true,  // ACT_SET_ADMIN
    false, // ACT_ITEM_PANEL
    false, // ACT_CLEAR_INV
    false  // ACT_SET_FACTION
};

// Aksi sensitif Lv 5 yang TIDAK BOLEH mengandalkan RCON polos (wajib akun users.role = 5)
stock const bool:gAdminActionForbidsRconOnly[E_ADMIN_ACTION] =
{
    false, false, false, false, false, false, false, false, false, false,
    false, false, false, false, false, false, false, false, false, false,
    false, false, false, false, false, false, false, false, false, false,
    false, false, false, false, false, false, false,
    false, false, false, false,
    true,  // ACT_MONEY_ADJUST
    true,  // ACT_VIEW_IDENTIFIERS
    true,  // ACT_SET_ADMIN
    false, // ACT_ITEM_PANEL
    false, // ACT_CLEAR_INV
    false  // ACT_SET_FACTION
};

enum E_ADMIN_RL_BUCKET
{
    ADMIN_RL_ACTION = 0,
    ADMIN_RL_DM,
    ADMIN_RL_BAN,
    ADMIN_RL_HEAVY,
    ADMIN_RL_ANNOUNCE,
    ADMIN_RL_CLEAR_AREA,
    ADMIN_RL_HEAL_ALL
};

enum E_ADMIN_PENDING_KIND
{
    ADMIN_PEND_NONE = 0,
    ADMIN_PEND_BAN,
    ADMIN_PEND_SETMONEY,
    ADMIN_PEND_GIVEMONEY,
    ADMIN_PEND_MAKEADMIN,
    ADMIN_PEND_VIEW_IDS,
    ADMIN_PEND_CLEARWARNS,
    ADMIN_PEND_BAN_OFFLINE,
    ADMIN_PEND_BAN_IP,
    ADMIN_PEND_UNBAN_IP,
    ADMIN_PEND_HEAL_ALL,
    ADMIN_PEND_SETBANKMONEY,
    ADMIN_PEND_SETLEVEL,
    ADMIN_PEND_CHANGENAME,
    ADMIN_PEND_SCHEDULEMT,
    ADMIN_PEND_DEMOTE_OFF,
    ADMIN_PEND_SETCHARSLOT
};

enum E_ADMIN_RANK_INFO
{
    arCode[25],
    arDisplayName[33],
    arColorHex[8],
    arMaxBanMinutes,
    bool:arCanPermBan,
    bool:arCanOpenPanel
};

new gAdminRanks[ADMIN_MAX_LEVEL + 1][E_ADMIN_RANK_INFO] =
{
    {"player",       "Pemain",       "#94A3B8",          0, false, false},
    {"helper",       "Helper",       "#38BDF8",          0, false, true},
    {"moderator",    "Moderator",    "#22C55E",       1440, false, true},
    {"senior_admin", "Senior Admin", "#F59E0B",      20160, false, true},
    {"head_admin",   "Head Admin",   "#FB7185", 2147483647, true,  true},
    {"owner",        "Owner",        "#EAB308", 2147483647, true,  true}
};

enum E_ADMIN_PLAYER_STATE
{
    asSessionSeq,
    bool:asDuty,
    bool:asGodMode,
    bool:asWaypointTp,
    bool:asPlayerIdsOn,
    bool:asHasBackPos,
    Float:asBackX,
    Float:asBackY,
    Float:asBackZ,
    Float:asBackA,
    asBackInt,
    asBackVw,
    bool:asFrozen,
    bool:asJailed,
    asJailRemSec,
    asJailReason[161],
    bool:asMuted,
    asMuteRemSec,
    asMuteReason[161],
    asActiveWarnCount,
    asSerial[65],
    asSessionStartTick,
    asLastRefreshTick,
    asLastQueryTick,
    STREAMER_TAG_3D_TEXT_LABEL:asDutyLabel,
    // State Spectate Admin TERISOLASI dari charselect (tidak menyentuh pLoggedIn/pSpawned/pCharSelectOpen)
    bool:pAdminSpectating,
    pAdminSpecTarget,
    pAdminSpecTargetCharId,
    bool:pAdminSpecRestoring,
    Float:pAdminSpecOrigX,
    Float:pAdminSpecOrigY,
    Float:pAdminSpecOrigZ,
    Float:pAdminSpecOrigA,
    pAdminSpecOrigInt,
    pAdminSpecOrigVw,
    Float:pAdminSpecOrigHp,
    Float:pAdminSpecOrigArmour,
    pAdminSpecLastVehId,
    pAdminSpecLastInt,
    pAdminSpecLastVw,
    // State NoClip Admin TERISOLASI dari spectate & charselect (Irisan 5)
    bool:pAdminNoClip,
    bool:pAdminNoClipRestoring,
    pAdminNoClipObj,
    Float:pAdminNoClipOrigX,
    Float:pAdminNoClipOrigY,
    Float:pAdminNoClipOrigZ,
    Float:pAdminNoClipOrigA,
    pAdminNoClipOrigInt,
    pAdminNoClipOrigVw,
    Float:pAdminNoClipOrigHp,
    Float:pAdminNoClipOrigArmour,
    Float:pAdminNoClipLandX,
    Float:pAdminNoClipLandY,
    Float:pAdminNoClipLandZ,
    Float:pAdminNoClipLandA,
    pAdminNoClipLastTick,
    pAdminNoClipLastDir,
    asLastReportTick,
    asTicketDefaultKind[8],
    asTicketActiveId,
    asLastActionTick,
    asLastDmTick,
    asLastBanTick,
    asLastHeavyTick,
    asLastAnnounceTick,
    asLastClearAreaTick,
    asLastHealAllTick,
    asRlViolationCount,
    asRlWindowTick,
    // Konfirmasi 2 langkah untuk perintah destruktif
    bool:asConfirmActive,
    E_ADMIN_PENDING_KIND:asConfirmKind,
    asConfirmTargetId,
    asConfirmTargetCharId,
    asConfirmTargetUserId,
    asConfirmParam,
    asConfirmReason[ADMIN_REASON_MAX_LEN + 1],
    asConfirmExpiresTick,
    // State re-check DB async untuk aksi destruktif Lv 4+
    bool:asDbVerifyBusy,
    E_ADMIN_PENDING_KIND:asDbVerifyKind,
    E_ADMIN_ACTION:asDbVerifyAction,
    asDbVerifyTargetId,
    asDbVerifyTargetCharId,
    asDbVerifyTargetUserId,
    asDbVerifyParam,
    asDbVerifyStr[65],
    asDbVerifyReason[ADMIN_REASON_MAX_LEN + 1]
};

new gAdminState[MAX_PLAYERS][E_ADMIN_PLAYER_STATE];
new gAdminServerStartTick = 0;
new bool:gAdminOocDisabled = false;
