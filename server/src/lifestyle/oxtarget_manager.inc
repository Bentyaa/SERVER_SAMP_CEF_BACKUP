#if defined _SRC_LIFESTYLE_OXTARGET_MANAGER_INC
    #endinput
#endif
#define _SRC_LIFESTYLE_OXTARGET_MANAGER_INC

// =============================================================================
// Sistem In-Game ox_target Manager & Inspector (Khusus Admin Lv.5 / Owner)
// =============================================================================
// - Hybrid DB override & custom rule cache (0 query DB di dalam scan/tick!)
// - Whitelist action_key terpusat + whitelist ikon offline rp_ui/
// - Inspeksi live per-player via CreatePlayer3DTextLabel (/oxdebug, max 18 label)
// - Semua command & dialog WAJIB memverifikasi users.role >= 5 server-side.
// - Non-destruktif: saat tabel ox_target_rules kosong, seluruh 72 model & 6 NPC
//   bawaan bekerja 100% identik seperti sebelumnya.
// =============================================================================

#define OXMGR_MAX_RULES             128
#define OXMGR_MAX_RULE_ACTORS       48
#define OXMGR_DEBUG_MAX_LABELS      18
#define OXMGR_DEBUG_INTERVAL_MS     1000
#define OXMGR_DEBUG_DEFAULT_RADIUS  15.0
#define OXMGR_DEBUG_MAX_RADIUS      40.0
#define OXMGR_MIN_RADIUS            1.0
#define OXMGR_MAX_RADIUS            10.0
#define OXMGR_MAX_OFFSET            5.0
#define OXMGR_EXPORT_MAX_BYTES      16384
#define OXMGR_PAGE_SIZE             15

// Dialog ID khusus ox_target Manager (tidak ada ShowPlayerDialog lain di repo)
#define DIALOG_OXMGR_MAIN           18500
#define DIALOG_OXMGR_LIST           18501
#define DIALOG_OXMGR_INSPECT        18502
#define DIALOG_OXMGR_ACTIONS        18503
#define DIALOG_OXMGR_RULE_DETAIL    18504
#define DIALOG_OXMGR_EDIT_LABEL     18505
#define DIALOG_OXMGR_EDIT_RADIUS    18506
#define DIALOG_OXMGR_EDIT_ACTION    18507
#define DIALOG_OXMGR_EDIT_ICON      18508
#define DIALOG_OXMGR_ADD_MODEL      18509
#define DIALOG_OXMGR_ADD_POINT      18510
#define DIALOG_OXMGR_ADD_NPC        18511
#define DIALOG_OXMGR_SEARCH         18512
#define DIALOG_OXMGR_NEAR           18513
#define DIALOG_OXMGR_CONFIRM_RESET  18514
#define DIALOG_OXMGR_CONFIRM_DEL    18515

enum E_OXMGR_SOURCE
{
    OXSRC_BUILTIN = 0,
    OXSRC_CUSTOM
};

enum E_OXMGR_TYPE
{
    OXTYPE_MODEL = 0,
    OXTYPE_OBJECT,
    OXTYPE_POINT,
    OXTYPE_NPC,
    OXTYPE_VEHICLE_MODEL
};

enum E_OXMGR_RULE
{
    bool:orUsed,
    orId,
    orKey[65],
    E_OXMGR_SOURCE:orSource,
    E_OXMGR_TYPE:orType,
    bool:orHasModel,
    orModelId,
    Float:orX,
    Float:orY,
    Float:orZ,
    Float:orOffX,
    Float:orOffY,
    Float:orOffZ,
    Float:orRadius,
    orVw,
    orInt,
    bool:orHasNpcRef,
    orNpcRef,
    orLabel[65],
    orIcon[25],
    orActionKey[33],
    orActionParam[97],
    orPriority,
    bool:orEnabled,
    orUpdatedBy,
    STREAMER_TAG_ACTOR:orActorHandle
};

enum E_OXMGR_ACTION_DEF
{
    oaKey[25],
    oaCategory[16],
    oaDefaultIcon[16],
    oaDefaultLabel[48],
    bool:oaNeedsEntity
};

enum E_OXMGR_ZONE_DEF
{
    ozCode,
    ozTitle[40],
    ozAction[25]
};

enum E_OXMGR_DEBUG_STATE
{
    bool:odActive,
    Float:odRadius,
    odTimer,
    bool:odTimerActive,
    PlayerText3D:odLabels[OXMGR_DEBUG_MAX_LABELS],
    odLabelCount,
    // Konteks dialog admin
    odSelectedKey[65],
    odListMode[16],
    odListFilter[32],
    odListPage,
    odListCount
};

// Whitelist ikon offline (sinkron 1-ke-1 dengan ICON_GLYPHS di ui/src/pages/oxtarget/oxtarget.js)
static const gOxMgrValidIcons[][16] =
{
    "person", "cash", "medical", "heart", "car", "door", "lock", "trunk",
    "bank", "shop", "docs", "bag", "wrench", "badge", "carry", "music", "default"
};

// Whitelist action_key resmi dari oxtarget_system.inc + prop_core.inc
static const gOxMgrActions[][E_OXMGR_ACTION_DEF] =
{
    // Ekonomi & Layanan Umum
    {"open_bank",          "Ekonomi",   "bank",    "Buka Teller Kantor Bank",         false},
    {"open_atm",           "Ekonomi",   "bank",    "Akses Mesin ATM (Tarik)",         false},
    {"open_payday",        "Ekonomi",   "cash",    "Buka Loket Klaim Payday",         false},
    {"open_shop",          "Ekonomi",   "shop",    "Open Shop",                       false},
    {"open_pasar",         "Ekonomi",   "shop",    "Jual Hasil Kerja di Pasar",       false},
    {"open_disnaker",      "Ekonomi",   "docs",    "Buka Panel Disnaker & KTP",       false},
    {"open_loker_pub",     "Ekonomi",   "trunk",   "Open Stash",                      false},
    {"loker_open",         "Ekonomi",   "bag",     "Open Stash",                      false},
    {"craft_open",         "Ekonomi",   "wrench",  "Buka Meja Crafting",              false},
    // Kendaraan & SPBU
    {"open_showroom",      "Kendaraan", "car",     "Buka Showroom",                   false},
    {"open_garage",        "Kendaraan", "car",     "Buka Garasi Umum",                false},
    {"open_rental",        "Kendaraan", "car",     "Sewa Kendaraan Rental",           false},
    {"open_insurance",     "Kendaraan", "docs",    "Klaim Asuransi Kendaraan",        false},
    {"spbu_refuel",        "Kendaraan", "car",     "Isi Bensin Kendaraan",            false},
    {"spbu_jerrycan",      "Kendaraan", "bag",     "Isi Jerigen Bensin",              false},
    {"impound_open",       "Kendaraan", "car",     "Tebus Kendaraan Sitaan",          false},
    {"mech_repair",        "Kendaraan", "wrench",  "Perbaiki Kendaraan",              false},
    {"veh_lock",           "Kendaraan", "lock",    "Kunci / Buka Kendaraan",          true},
    {"veh_open_trunk",     "Kendaraan", "trunk",   "Buka Bagasi Kendaraan",           true},
    {"veh_door_fl",        "Kendaraan", "door",    "Buka/Tutup Pintu Depan Kiri",     true},
    {"veh_door_fr",        "Kendaraan", "door",    "Buka/Tutup Pintu Depan Kanan",    true},
    {"veh_door_rl",        "Kendaraan", "door",    "Buka/Tutup Pintu Belakang Kiri",  true},
    {"veh_door_rr",        "Kendaraan", "door",    "Buka/Tutup Pintu Belakang Kanan", true},
    {"veh_trunk",          "Kendaraan", "trunk",   "Buka/Tutup Bagasi",               true},
    {"veh_hood",           "Kendaraan", "wrench",  "Buka/Tutup Kap Mesin",            true},
    {"veh_modshop",        "Kendaraan", "wrench",  "Buka Modshop Kendaraan",          true},
    {"veh_impound",        "Kendaraan", "badge",   "Sita / Impound Kendaraan",        true},
    {"veh_cs_lockpick",    "Kendaraan", "lock",    "Bobol Kendaraan Kontrak",         true},
    {"veh_sell_hint",      "Kendaraan", "cash",    "Info Jual Kendaraan P2P",         true},
    // Pekerjaan Aktif (Penambang #1, Tukang Kayu #2, Kurir Paket, Petani #10)
    {"miner_mine",         "Job",       "wrench",  "Gali Batu Tambang",               false},
    {"miner_lebur",        "Job",       "wrench",  "Lebur 2x Batu Bersih",            false},
    {"lumber_chop",        "Job",       "wrench",  "Tebang Pohon Kayu",               false},
    {"lumber_proc",        "Job",       "wrench",  "Olah & Kemas 2x Kayu",            false},
    {"deliv_start",        "Job",       "bag",     "Mulai Shift Kurir Paket",         false},
    {"deliv_carry_box",    "Job",       "bag",     "Ambil/Taruh Paket Kurir",         false},
    {"farm_buy_padi",      "Petani",    "bag",     "Beli 2x Bibit Padi ($40)",        false},
    {"farm_buy_cabe",      "Petani",    "bag",     "Beli 2x Bibit Cabe ($50)",        false},
    {"farm_buy_tebu",      "Petani",    "bag",     "Beli 2x Bibit Tebu ($45)",        false},
    {"farm_plant",         "Petani",    "wrench",  "Tanam Bibit di Ladang",           false},
    {"farm_harvest",       "Petani",    "wrench",  "Panen Tanaman Ladang",            false},
    {"lumbung_deposit",    "Petani",    "cash",    "Setor 2x Hasil Panen (+$240)",    false},
    {"lumbung_withdraw",   "Petani",    "bag",     "Ambil 2x Stok Panen Lumbung",     false},
    // Faksi & Layanan Kota
    {"open_faction",       "Faksi",     "badge",   "Buka Panel Duty",                 false},
    {"open_brankas",       "Faksi",     "lock",    "Buka Brankas Faksi",              false},
    {"buy_comp",           "Faksi",     "wrench",  "Beli 5x Komponen ($250)",         false},
    {"world_berobat",      "Faksi",     "medical", "Berobat ke Dokter RS ($150)",     false},
    {"world_door",         "Umum",      "door",    "Masuk / Keluar Pintu",            false},
    {"world_button",       "Umum",      "door",    "Buka / Tutup Pintu Keypad",       false},
    {"sapd_del_barricade", "Faksi",     "badge",   "Bongkar Barikade SAPD",           false},
    {"sapd_melt",          "Faksi",     "badge",   "Musnahkan Barang Bukti (/melt)",  false},
    {"sapd_cuff",          "Faksi",     "badge",   "Borgol / Lepas Borgol",           true},
    {"sapd_frisk",         "Faksi",     "badge",   "Geledah Warga",                   true},
    {"ems_revive",         "Faksi",     "medical", "Revive / Tolong Warga",           true},
    {"ems_heal",           "Faksi",     "medical", "Obati Warga",                     true},
    {"ems_dlog",           "Faksi",     "docs",    "Cek Riwayat Luka",                true},
    {"ems_tandu",          "Faksi",     "medical", "Gunakan Tandu EMS",               true},
    // Crime & Family
    {"crime_blackmarket",  "Crime",     "cash",    "Jual Barang Pasar Gelap",         false},
    {"crime_rob",          "Crime",     "lock",    "Bobol Brankas Toko",              false},
    {"crime_ladang",       "Crime",     "wrench",  "Panen Daun Kanabis",              false},
    {"crime_olah_kanabis", "Crime",     "wrench",  "Olah 2x Daun Kanabis",            false},
    {"crime_uranium",      "Crime",     "wrench",  "Ambil Bijih Uranium",             false},
    {"crime_olah_uranium", "Crime",     "wrench",  "Proses 2x Bijih Uranium",         false},
    {"carsteal_start",     "Crime",     "car",     "Ambil Kontrak Car Steal",         false},
    {"carsteal_info",      "Crime",     "docs",    "Cek Status Kontrak",              false},
    {"carsteal_tool",      "Crime",     "lock",    "Beli Kunci T ($1.000)",           false},
    {"fam_door",           "Family",    "door",    "Masuk / Keluar Markas Gang",      false},
    {"fam_panel",          "Family",    "badge",   "Panel Gang / Families",           false},
    {"fam_vault",          "Family",    "lock",    "Buka Brankas Gang",               false},
    {"fam_garage",         "Family",    "car",     "Buka Garasi Gang",                false},
    {"fam_wash",           "Family",    "cash",    "Cuci Semua RedMoney (Rate 85%)",  false},
    // Properti
    {"prop_info",          "Properti",  "docs",    "Info & Kelola Properti",          false},
    {"prop_enter",         "Properti",  "door",    "Masuk Properti",                  false},
    {"prop_exit",          "Properti",  "door",    "Keluar Properti",                 false},
    {"prop_lock",          "Properti",  "lock",    "Kunci / Buka Kunci",              false},
    {"prop_vault",         "Properti",  "bag",     "Buka Brankas Penyimpanan",        false},
    {"prop_garage_open",   "Properti",  "car",     "Buka Garasi Pribadi",             false},
    // Warga
    {"give_cash_ui",       "Warga",     "cash",    "Buka Tas / Berikan Uang",         false},
    {"give_cash_prompt",   "Warga",     "cash",    "Berikan Uang Tunai",              true},
    {"carry_start",        "Warga",     "carry",   "Gendong Warga",                   true},
    {"carry_stop",         "Warga",     "carry",   "Turunkan Warga",                  true},
    {"sync_emote",         "Warga",     "music",   "Ikut Emote Warga",                true},
    {"check_phys",         "Warga",     "heart",   "Cek Kondisi Fisik",               true}
};

// Referensi zona bawaan untuk /oxlist builtin, /oxtp, dan inspeksi
static const gOxMgrZones[][E_OXMGR_ZONE_DEF] =
{
    {1,  "Kantor Bank Kota",        "open_bank"},
    {2,  "Loket Payday Balai Kota", "open_payday"},
    {3,  "Mesin ATM",               "open_atm"},
    {4,  "Showroom Kendaraan",      "open_showroom"},
    {5,  "Garasi Umum",             "open_garage"},
    {6,  "Toko / Warung",           "open_shop"},
    {7,  "Panel Duty Faksi",        "open_faction"},
    {8,  "Disnaker Kota",           "open_disnaker"},
    {9,  "Batu Tambang",            "miner_mine"},
    {11, "Tungku Peleburan",        "miner_lebur"},
    {12, "NPC Asuransi Kendaraan",  "open_insurance"},
    {13, "Loker Penyimpanan",       "open_loker_pub"},
    {14, "Pasar Kota",              "open_pasar"},
    {15, "Pengolahan Kayu",         "lumber_proc"},
    {16, "Brankas Faksi",           "open_brankas"},
    {17, "Toko Komponen Bengkel",   "buy_comp"},
    {18, "Pengepul Pasar Gelap",    "crime_blackmarket"},
    {19, "NPC Rental Kendaraan",    "open_rental"},
    {20, "Pompa SPBU",              "spbu_refuel"},
    {21, "Pohon Kayu",              "lumber_chop"},
    {22, "Depot Kurir Paket",       "deliv_start"},
    {23, "Brankas Perampokan",      "crime_rob"},
    {24, "Tanaman Kanabis",         "crime_ladang"},
    {25, "Pengolahan Kanabis",      "crime_olah_kanabis"},
    {26, "Bijih Uranium",           "crime_uranium"},
    {27, "Mixer Uranium",           "crime_olah_uranium"},
    {28, "Dokter Rumah Sakit",      "world_berobat"},
    {29, "Pintu Masuk Bangunan",    "world_door"},
    {30, "Pintu Keluar Bangunan",   "world_door"},
    {31, "Keypad Pintu",            "world_button"},
    {32, "Pintu Properti (Luar)",   "prop_enter"},
    {33, "Pintu Properti (Dalam)",  "prop_exit"},
    {34, "Lemari Brankas Properti", "prop_vault"},
    {35, "Garasi Pribadi",          "prop_garage_open"},
    {37, "Loket Impound SAPD",      "impound_open"},
    {38, "Meja Kerja Crafting",     "craft_open"},
    {39, "Broker Car Steal",        "carsteal_start"},
    {40, "Pintu Masuk Markas Gang", "fam_door"},
    {41, "Pintu Keluar Markas",     "fam_door"},
    {42, "Brankas Markas Gang",     "fam_vault"},
    {43, "Garasi Markas Gang",      "fam_garage"},
    {44, "Cuci RedMoney",           "fam_wash"},
    {45, "Insinerator Bukti SAPD",  "sapd_melt"},
    {58, "Tanaman Ladang (Petani)", "farm_harvest"},
    {59, "Lumbung Tani Flint",      "lumbung_deposit"}
};

static gOxRules[OXMGR_MAX_RULES][E_OXMGR_RULE];
static gOxRuleCount = 0;
static gOxMgrNextSeq = 1;
static gOxMgrDebug[MAX_PLAYERS][E_OXMGR_DEBUG_STATE];
static gOxMgrListKeys[MAX_PLAYERS][OXMGR_PAGE_SIZE][65];
static bool:gOxMgrLoaded = false;

stock bool:OxTargetMgr_IsLoaded()
{
    return gOxMgrLoaded;
}

forward OnOxMgrRulesLoaded(notifyPlayerId);
forward OnOxMgrDebugTick(playerid);

// =============================================================================
// Utilitas & Validasi Keamanan Server-Side
// =============================================================================
static stock bool:OxTargetMgr_CheckOwner(playerid, const context[] = "oxtarget_mgr")
{
    if (playerid < 0 || playerid >= MAX_PLAYERS || !IsPlayerConnected(playerid))
    {
        return false;
    }
    if (!gPlayer[playerid][pLoggedIn] || !gPlayer[playerid][pAccountAuthed]
        || gPlayer[playerid][pUserId] <= 0 || Admin_GetLevel(playerid) < 5)
    {
        Admin_LogAuthDenied(playerid, context);
        Hud_Notify(playerid, "error", "Akses Ditolak", "Sistem ox_target Manager khusus Admin Lv.5 / Owner.", 3500);
        return false;
    }
    return true;
}

static stock Float:OxTargetMgr_ClampRadius(Float:r)
{
    if (r < OXMGR_MIN_RADIUS) return OXMGR_MIN_RADIUS;
    if (r > OXMGR_MAX_RADIUS) return OXMGR_MAX_RADIUS;
    return r;
}

static stock Float:OxTargetMgr_ClampOffset(Float:v)
{
    if (v < -OXMGR_MAX_OFFSET) return -OXMGR_MAX_OFFSET;
    if (v > OXMGR_MAX_OFFSET) return OXMGR_MAX_OFFSET;
    return v;
}

static stock bool:OxTargetMgr_IsValidIcon(const icon[])
{
    for (new i = 0; i < sizeof(gOxMgrValidIcons); i++)
    {
        if (!strcmp(icon, gOxMgrValidIcons[i], true)) return true;
    }
    return false;
}

static stock OxTargetMgr_FindActionIdx(const actionKey[])
{
    for (new i = 0; i < sizeof(gOxMgrActions); i++)
    {
        if (!strcmp(actionKey, gOxMgrActions[i][oaKey], true)) return i;
    }
    return -1;
}

static stock OxTargetMgr_TypeToStr(E_OXMGR_TYPE:t, dest[], len)
{
    switch (t)
    {
        case OXTYPE_MODEL:         format(dest, len, "model");
        case OXTYPE_OBJECT:        format(dest, len, "object");
        case OXTYPE_POINT:         format(dest, len, "point");
        case OXTYPE_NPC:           format(dest, len, "npc");
        case OXTYPE_VEHICLE_MODEL: format(dest, len, "vehicle_model");
        default:                   format(dest, len, "point");
    }
}

static stock E_OXMGR_TYPE:OxTargetMgr_StrToType(const s[])
{
    if (!strcmp(s, "model", true))         return OXTYPE_MODEL;
    if (!strcmp(s, "object", true))        return OXTYPE_OBJECT;
    if (!strcmp(s, "npc", true))           return OXTYPE_NPC;
    if (!strcmp(s, "vehicle_model", true)) return OXTYPE_VEHICLE_MODEL;
    return OXTYPE_POINT;
}

static stock OxTargetMgr_FindRuleByKey(const key[])
{
    for (new i = 0; i < OXMGR_MAX_RULES; i++)
    {
        if (gOxRules[i][orUsed] && !strcmp(gOxRules[i][orKey], key, true)) return i;
    }
    return -1;
}

static stock OxTargetMgr_AllocRuleSlot()
{
    for (new i = 0; i < OXMGR_MAX_RULES; i++)
    {
        if (!gOxRules[i][orUsed]) return i;
    }
    return -1;
}

static stock OxTargetMgr_DestroyRuleActors()
{
    for (new i = 0; i < OXMGR_MAX_RULES; i++)
    {
        if (gOxRules[i][orActorHandle] != STREAMER_TAG_ACTOR:INVALID_STREAMER_ID)
        {
            if (IsValidDynamicActor(gOxRules[i][orActorHandle]))
            {
                DestroyDynamicActor(gOxRules[i][orActorHandle]);
            }
            gOxRules[i][orActorHandle] = STREAMER_TAG_ACTOR:INVALID_STREAMER_ID;
        }
    }
}

static stock OxTargetMgr_SpawnRuleActor(slot)
{
    if (slot < 0 || slot >= OXMGR_MAX_RULES || !gOxRules[slot][orUsed]) return 0;
    if (gOxRules[slot][orActorHandle] != STREAMER_TAG_ACTOR:INVALID_STREAMER_ID)
    {
        if (IsValidDynamicActor(gOxRules[slot][orActorHandle]))
        {
            DestroyDynamicActor(gOxRules[slot][orActorHandle]);
        }
        gOxRules[slot][orActorHandle] = STREAMER_TAG_ACTOR:INVALID_STREAMER_ID;
    }
    if (gOxRules[slot][orSource] != OXSRC_CUSTOM || gOxRules[slot][orType] != OXTYPE_NPC || !gOxRules[slot][orEnabled])
    {
        return 0;
    }
    new skin = gOxRules[slot][orHasNpcRef] ? gOxRules[slot][orNpcRef] : gOxRules[slot][orModelId];
    if (skin < 0 || skin > 311) skin = 171;
    gOxRules[slot][orActorHandle] = CreateDynamicActor(
        skin,
        gOxRules[slot][orX] + gOxRules[slot][orOffX],
        gOxRules[slot][orY] + gOxRules[slot][orOffY],
        gOxRules[slot][orZ] + gOxRules[slot][orOffZ],
        0.0, true, 100.0,
        gOxRules[slot][orVw], gOxRules[slot][orInt], -1, 50.0
    );
    return 1;
}

static stock OxTargetMgr_WriteAudit(adminUserId, const action[], const targetKey[], const beforeSum[], const afterSum[])
{
    if (!Db_IsConnected()) return 0;
    static q[1280];
    mysql_format(gDbHandle, q, sizeof(q),
        "INSERT INTO ox_target_audit (admin_user_id, action, target_key, before_summary, after_summary) VALUES (%d, '%e', '%e', '%e', '%e')",
        adminUserId, action, targetKey, beforeSum, afterSum);
    mysql_tquery(gDbHandle, q);
    return 1;
}

static stock OxTargetMgr_SummarizeRule(slot, dest[], len)
{
    if (slot < 0 || slot >= OXMGR_MAX_RULES || !gOxRules[slot][orUsed])
    {
        format(dest, len, "KOSONG");
        return;
    }
    new tStr[16];
    OxTargetMgr_TypeToStr(gOxRules[slot][orType], tStr, sizeof(tStr));
    format(dest, len, "src=%s type=%s model=%d r=%.1f act=%s param=%s en=%d lbl=%s",
        (gOxRules[slot][orSource] == OXSRC_BUILTIN) ? "builtin" : "custom",
        tStr, gOxRules[slot][orModelId], gOxRules[slot][orRadius],
        gOxRules[slot][orActionKey], gOxRules[slot][orActionParam],
        gOxRules[slot][orEnabled] ? 1 : 0, gOxRules[slot][orLabel]);
}

static stock OxTargetMgr_RefreshAllPlayers()
{
    for (new idx = 0; idx < gConnectedCount; idx++)
    {
        new p = gConnectedPlayers[idx];
        if (IsPlayerConnected(p)) OxTarget_ForceRefreshPlayer(p);
    }
}

static stock OxTargetMgr_SanitizeText(const raw[], dest[], len)
{
    new out = 0;
    for (new i = 0; raw[i] != '\0' && out < len - 1; i++)
    {
        new ch = raw[i] & 0xFF;
        if (ch < 32 || ch == 127 || ch == '"' || ch == '\\' || ch == '\'') continue;
        dest[out++] = ch;
    }
    dest[out] = '\0';
}

static stock OxTargetMgr_GetDefaultZoneTitle(zoneCode, title[], titleLen, action[], actionLen)
{
    for (new i = 0; i < sizeof(gOxMgrZones); i++)
    {
        if (gOxMgrZones[i][ozCode] == zoneCode)
        {
            format(title, titleLen, "%s", gOxMgrZones[i][ozTitle]);
            format(action, actionLen, "%s", gOxMgrZones[i][ozAction]);
            return 1;
        }
    }
    format(title, titleLen, "Zona #%d", zoneCode);
    action[0] = '\0';
    return 0;
}

static stock OxTargetMgr_GetRuleKeyForModel(modelId, E_OXMODEL_KIND:kind, key[], len)
{
    if (kind == OXMODEL_KIND_PED) format(key, len, "builtin:ped:%d", modelId);
    else format(key, len, "builtin:model:%d", modelId);
}

static stock Float:OxTargetMgr_Dist3D(Float:x1, Float:y1, Float:z1, Float:x2, Float:y2, Float:z2)
{
    new Float:dx = x1 - x2, Float:dy = y1 - y2, Float:dz = z1 - z2;
    return floatsqroot((dx * dx) + (dy * dy) + (dz * dz));
}

// =============================================================================
// Siklus Hidup & Pemuatan Cache DB (1x saat startup + saat /oxreload / edit)
// =============================================================================
stock OxTargetMgr_Init()
{
    for (new i = 0; i < OXMGR_MAX_RULES; i++)
    {
        gOxRules[i][orUsed] = false;
        gOxRules[i][orActorHandle] = STREAMER_TAG_ACTOR:INVALID_STREAMER_ID;
    }
    for (new p = 0; p < MAX_PLAYERS; p++)
    {
        gOxMgrDebug[p][odActive] = false;
        gOxMgrDebug[p][odRadius] = OXMGR_DEBUG_DEFAULT_RADIUS;
        gOxMgrDebug[p][odTimer] = -1;
        gOxMgrDebug[p][odTimerActive] = false;
        gOxMgrDebug[p][odLabelCount] = 0;
        gOxMgrDebug[p][odListCount] = 0;
        for (new l = 0; l < OXMGR_DEBUG_MAX_LABELS; l++)
        {
            gOxMgrDebug[p][odLabels][l] = PlayerText3D:INVALID_3DTEXT_ID;
        }
    }
    gOxRuleCount = 0;
    gOxMgrLoaded = false;
    OxTargetMgr_LoadFromDB(INVALID_PLAYER_ID);
    return 1;
}

stock OxTargetMgr_Shutdown()
{
    for (new p = 0; p < MAX_PLAYERS; p++)
    {
        OxTargetMgr_StopDebug(p, false);
    }
    OxTargetMgr_DestroyRuleActors();
    return 1;
}

stock OxTargetMgr_OnDisconnect(playerid)
{
    OxTargetMgr_StopDebug(playerid, false);
    gOxMgrDebug[playerid][odSelectedKey][0] = '\0';
    gOxMgrDebug[playerid][odListCount] = 0;
    return 1;
}

stock OxTargetMgr_OnDeath(playerid)
{
    OxTargetMgr_StopDebug(playerid, false);
    return 1;
}

stock OxTargetMgr_LoadFromDB(notifyPlayerId = INVALID_PLAYER_ID)
{
    if (!Db_IsConnected())
    {
        print("[OXMGR] DB tidak terhubung; memakai definisi bawaan ox_target (0 override).");
        return 0;
    }
    new q[512];
    mysql_format(gDbHandle, q, sizeof(q),
        "SELECT id, target_key, source_type, target_type, COALESCE(model_id, -99999) AS model_id_n, world_x, world_y, world_z, offset_x, offset_y, offset_z, radius, virtual_world, interior, COALESCE(npc_ref, -99999) AS npc_ref_n, label, icon, action_key, action_param, priority, is_enabled, updated_by FROM ox_target_rules ORDER BY priority DESC, id ASC LIMIT %d",
        OXMGR_MAX_RULES);
    mysql_tquery(gDbHandle, q, "OnOxMgrRulesLoaded", "i", notifyPlayerId);
    return 1;
}

public OnOxMgrRulesLoaded(notifyPlayerId)
{
    OxTargetMgr_DestroyRuleActors();
    for (new i = 0; i < OXMGR_MAX_RULES; i++)
    {
        gOxRules[i][orUsed] = false;
        gOxRules[i][orActorHandle] = STREAMER_TAG_ACTOR:INVALID_STREAMER_ID;
    }
    gOxRuleCount = 0;

    new rows = cache_num_rows();
    new loaded = 0, customActors = 0, disabledCount = 0;
    for (new i = 0; i < rows && loaded < OXMGR_MAX_RULES; i++)
    {
        new srcStr[16], typeStr[20], mId = -99999, npcRef = -99999, enInt = 1;
        cache_get_value_name_int(i, "id", gOxRules[loaded][orId]);
        cache_get_value_name(i, "target_key", gOxRules[loaded][orKey], 65);
        cache_get_value_name(i, "source_type", srcStr, sizeof(srcStr));
        cache_get_value_name(i, "target_type", typeStr, sizeof(typeStr));
        cache_get_value_name_int(i, "model_id_n", mId);
        cache_get_value_name_float(i, "world_x", gOxRules[loaded][orX]);
        cache_get_value_name_float(i, "world_y", gOxRules[loaded][orY]);
        cache_get_value_name_float(i, "world_z", gOxRules[loaded][orZ]);
        cache_get_value_name_float(i, "offset_x", gOxRules[loaded][orOffX]);
        cache_get_value_name_float(i, "offset_y", gOxRules[loaded][orOffY]);
        cache_get_value_name_float(i, "offset_z", gOxRules[loaded][orOffZ]);
        cache_get_value_name_float(i, "radius", gOxRules[loaded][orRadius]);
        cache_get_value_name_int(i, "virtual_world", gOxRules[loaded][orVw]);
        cache_get_value_name_int(i, "interior", gOxRules[loaded][orInt]);
        cache_get_value_name_int(i, "npc_ref_n", npcRef);
        cache_get_value_name(i, "label", gOxRules[loaded][orLabel], 65);
        cache_get_value_name(i, "icon", gOxRules[loaded][orIcon], 25);
        cache_get_value_name(i, "action_key", gOxRules[loaded][orActionKey], 33);
        cache_get_value_name(i, "action_param", gOxRules[loaded][orActionParam], 97);
        cache_get_value_name_int(i, "priority", gOxRules[loaded][orPriority]);
        cache_get_value_name_int(i, "is_enabled", enInt);
        cache_get_value_name_int(i, "updated_by", gOxRules[loaded][orUpdatedBy]);

        if (gOxRules[loaded][orId] >= gOxMgrNextSeq)
        {
            gOxMgrNextSeq = gOxRules[loaded][orId] + 1;
        }
        gOxRules[loaded][orSource] = (!strcmp(srcStr, "builtin", true)) ? OXSRC_BUILTIN : OXSRC_CUSTOM;
        gOxRules[loaded][orType] = OxTargetMgr_StrToType(typeStr);
        gOxRules[loaded][orHasModel] = (mId != -99999);
        gOxRules[loaded][orModelId] = gOxRules[loaded][orHasModel] ? mId : 0;
        gOxRules[loaded][orHasNpcRef] = (npcRef != -99999);
        gOxRules[loaded][orNpcRef] = gOxRules[loaded][orHasNpcRef] ? npcRef : 0;
        gOxRules[loaded][orRadius] = OxTargetMgr_ClampRadius(gOxRules[loaded][orRadius]);
        gOxRules[loaded][orOffX] = OxTargetMgr_ClampOffset(gOxRules[loaded][orOffX]);
        gOxRules[loaded][orOffY] = OxTargetMgr_ClampOffset(gOxRules[loaded][orOffY]);
        gOxRules[loaded][orOffZ] = OxTargetMgr_ClampOffset(gOxRules[loaded][orOffZ]);
        if (!OxTargetMgr_IsValidIcon(gOxRules[loaded][orIcon]))
        {
            format(gOxRules[loaded][orIcon], 25, "default");
        }
        gOxRules[loaded][orEnabled] = (enInt != 0);
        gOxRules[loaded][orUsed] = true;

        if (!gOxRules[loaded][orEnabled]) disabledCount++;
        if (OxTargetMgr_SpawnRuleActor(loaded)) customActors++;
        loaded++;
    }

    gOxRuleCount = loaded;
    gOxMgrLoaded = true;
    OxTargetMgr_RefreshAllPlayers();
    printf("[OXMGR] Cache dimuat: %d aturan DB (%d nonaktif, %d NPC kustom aktif).", loaded, disabledCount, customActors);

    if (notifyPlayerId != INVALID_PLAYER_ID && IsPlayerConnected(notifyPlayerId))
    {
        new msg[128];
        format(msg, sizeof(msg), "Reload cache selesai: %d aturan DB (%d NPC kustom, %d nonaktif).", loaded, customActors, disabledCount);
        Hud_Notify(notifyPlayerId, "success", "ox_target Reload", msg, 3500);
    }
    return 1;
}

stock OxTargetMgr_PersistRule(slot)
{
    if (!Db_IsConnected() || slot < 0 || slot >= OXMGR_MAX_RULES || !gOxRules[slot][orUsed]) return 0;
    new srcStr[12], typeStr[16];
    static q[1792];
    format(srcStr, sizeof(srcStr), "%s", (gOxRules[slot][orSource] == OXSRC_BUILTIN) ? "builtin" : "custom");
    OxTargetMgr_TypeToStr(gOxRules[slot][orType], typeStr, sizeof(typeStr));

    mysql_format(gDbHandle, q, sizeof(q),
        "INSERT INTO ox_target_rules (target_key,source_type,target_type,model_id,world_x,world_y,world_z,offset_x,offset_y,offset_z,radius,virtual_world,interior,npc_ref,label,icon,action_key,action_param,priority,is_enabled,updated_by) VALUES ('%e','%e','%e',NULLIF(%d,-99999),%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.2f,%d,%d,NULLIF(%d,-99999),'%e','%e','%e','%e',%d,%d,%d) ON DUPLICATE KEY UPDATE source_type=VALUES(source_type),target_type=VALUES(target_type),model_id=VALUES(model_id),world_x=VALUES(world_x),world_y=VALUES(world_y),world_z=VALUES(world_z),offset_x=VALUES(offset_x),offset_y=VALUES(offset_y),offset_z=VALUES(offset_z),radius=VALUES(radius),virtual_world=VALUES(virtual_world),interior=VALUES(interior),npc_ref=VALUES(npc_ref),label=VALUES(label),icon=VALUES(icon),action_key=VALUES(action_key),action_param=VALUES(action_param),priority=VALUES(priority),is_enabled=VALUES(is_enabled),updated_by=VALUES(updated_by)",
        gOxRules[slot][orKey], srcStr, typeStr,
        gOxRules[slot][orHasModel] ? gOxRules[slot][orModelId] : -99999,
        gOxRules[slot][orX], gOxRules[slot][orY], gOxRules[slot][orZ],
        gOxRules[slot][orOffX], gOxRules[slot][orOffY], gOxRules[slot][orOffZ],
        gOxRules[slot][orRadius], gOxRules[slot][orVw], gOxRules[slot][orInt],
        gOxRules[slot][orHasNpcRef] ? gOxRules[slot][orNpcRef] : -99999,
        gOxRules[slot][orLabel], gOxRules[slot][orIcon], gOxRules[slot][orActionKey],
        gOxRules[slot][orActionParam], gOxRules[slot][orPriority],
        gOxRules[slot][orEnabled] ? 1 : 0, gOxRules[slot][orUpdatedBy]);
    mysql_tquery(gDbHandle, q);
    return 1;
}

static stock OxTargetMgr_EnsureBuiltinRule(const key[], adminUserId)
{
    new slot = OxTargetMgr_FindRuleByKey(key);
    if (slot != -1) return slot;

    slot = OxTargetMgr_AllocRuleSlot();
    if (slot == -1) return -1;

    new E_OXMGR_TYPE:t = OXTYPE_POINT;
    new bool:hasModel = false, modelId = 0, bool:hasNpc = false, npcRef = 0;
    new Float:rad = 3.8, lbl[65], act[33], ico[25];
    lbl[0] = '\0'; act[0] = '\0'; format(ico, sizeof(ico), "default");

    if (!strcmp(key, "builtin:model:", true, 14))
    {
        modelId = strval(key[14]);
        hasModel = true;
        t = OXTYPE_MODEL;
        new bCount = OxTarget_GetBuiltinModelCount();
        for (new i = 0; i < bCount; i++)
        {
            new bm, E_OXMODEL_KIND:bk, bz, Float:bd, bt[48], ba[24], bl[48], bi[16];
            if (!OxTarget_GetBuiltinModelInfo(i, bm, bk, bz, bd, bt, sizeof(bt), ba, sizeof(ba), bl, sizeof(bl), bi, sizeof(bi))) continue;
            if (bk == OXMODEL_KIND_OBJECT && bm == modelId)
            {
                rad = bd;
                format(lbl, sizeof(lbl), "%s", bl);
                format(act, sizeof(act), "%s", ba);
                format(ico, sizeof(ico), "%s", bi);
                break;
            }
        }
    }
    else if (!strcmp(key, "builtin:ped:", true, 12))
    {
        modelId = strval(key[12]);
        hasModel = true; hasNpc = true; npcRef = modelId;
        t = OXTYPE_NPC;
        new bCount = OxTarget_GetBuiltinModelCount();
        for (new i = 0; i < bCount; i++)
        {
            new bm, E_OXMODEL_KIND:bk, bz, Float:bd, bt[48], ba[24], bl[48], bi[16];
            if (!OxTarget_GetBuiltinModelInfo(i, bm, bk, bz, bd, bt, sizeof(bt), ba, sizeof(ba), bl, sizeof(bl), bi, sizeof(bi))) continue;
            if (bk == OXMODEL_KIND_PED && bm == modelId)
            {
                rad = bd;
                format(lbl, sizeof(lbl), "%s", bl);
                format(act, sizeof(act), "%s", ba);
                format(ico, sizeof(ico), "%s", bi);
                break;
            }
        }
    }
    else if (!strcmp(key, "builtin:zone:", true, 13))
    {
        new zCode = strval(key[13]);
        t = OXTYPE_POINT;
        rad = 4.2;
        OxTargetMgr_GetDefaultZoneTitle(zCode, lbl, sizeof(lbl), act, sizeof(act));
    }
    else
    {
        return -1;
    }

    gOxRules[slot][orUsed] = true;
    gOxRules[slot][orId] = 0;
    format(gOxRules[slot][orKey], 65, "%s", key);
    gOxRules[slot][orSource] = OXSRC_BUILTIN;
    gOxRules[slot][orType] = t;
    gOxRules[slot][orHasModel] = hasModel;
    gOxRules[slot][orModelId] = modelId;
    gOxRules[slot][orX] = 0.0; gOxRules[slot][orY] = 0.0; gOxRules[slot][orZ] = 0.0;
    gOxRules[slot][orOffX] = 0.0; gOxRules[slot][orOffY] = 0.0; gOxRules[slot][orOffZ] = 0.0;
    gOxRules[slot][orRadius] = OxTargetMgr_ClampRadius(rad);
    gOxRules[slot][orVw] = 0; gOxRules[slot][orInt] = 0;
    gOxRules[slot][orHasNpcRef] = hasNpc;
    gOxRules[slot][orNpcRef] = npcRef;
    format(gOxRules[slot][orLabel], 65, "%s", lbl);
    format(gOxRules[slot][orIcon], 25, "%s", "default");
    if (OxTargetMgr_IsValidIcon(ico)) format(gOxRules[slot][orIcon], 25, "%s", ico);
    format(gOxRules[slot][orActionKey], 33, "%s", act);
    gOxRules[slot][orActionParam][0] = '\0';
    gOxRules[slot][orPriority] = 0;
    gOxRules[slot][orEnabled] = true;
    gOxRules[slot][orUpdatedBy] = adminUserId;
    gOxRules[slot][orActorHandle] = STREAMER_TAG_ACTOR:INVALID_STREAMER_ID;
    gOxRuleCount++;
    return slot;
}

// =============================================================================
// Public Bridge Hooks (dipanggil oxtarget_system.inc — 100% RAM cache, 0 SQL!)
// =============================================================================
public bool:OxTargetMgr_IsModelEnabled(modelId, E_OXMODEL_KIND:kind)
{
    if (gOxRuleCount == 0) return true;
    new key[48];
    OxTargetMgr_GetRuleKeyForModel(modelId, kind, key, sizeof(key));
    new slot = OxTargetMgr_FindRuleByKey(key);
    if (slot == -1) return true;
    return gOxRules[slot][orEnabled];
}

public bool:OxTargetMgr_IsZoneEnabled(zoneCode)
{
    if (gOxRuleCount == 0) return true;
    new key[32];
    format(key, sizeof(key), "builtin:zone:%d", zoneCode);
    new slot = OxTargetMgr_FindRuleByKey(key);
    if (slot == -1) return true;
    return gOxRules[slot][orEnabled];
}

public bool:OxTargetMgr_ApplyModelOverride(
    modelId, E_OXMODEL_KIND:kind, title[], titleLen, &Float:maxDist,
    action0[], actionLen, label0[], labelLen, icon0[], iconLen, &overrideParam)
{
    if (gOxRuleCount == 0) return false;
    new key[48];
    OxTargetMgr_GetRuleKeyForModel(modelId, kind, key, sizeof(key));
    new slot = OxTargetMgr_FindRuleByKey(key);
    if (slot == -1 || !gOxRules[slot][orEnabled]) return false;

    maxDist = gOxRules[slot][orRadius];
    if (gOxRules[slot][orLabel][0] != '\0')
    {
        format(title, titleLen, "%s", gOxRules[slot][orLabel]);
        format(label0, labelLen, "%s", gOxRules[slot][orLabel]);
    }
    if (gOxRules[slot][orIcon][0] != '\0' && OxTargetMgr_IsValidIcon(gOxRules[slot][orIcon]))
    {
        format(icon0, iconLen, "%s", gOxRules[slot][orIcon]);
    }
    if (gOxRules[slot][orActionKey][0] != '\0' && OxTargetMgr_FindActionIdx(gOxRules[slot][orActionKey]) != -1)
    {
        format(action0, actionLen, "%s", gOxRules[slot][orActionKey]);
    }
    if (gOxRules[slot][orActionParam][0] != '\0')
    {
        overrideParam = strval(gOxRules[slot][orActionParam]);
    }
    return true;
}

public bool:OxTargetMgr_ApplyZoneOverride(
    zoneCode, title[], titleLen, &Float:maxDist,
    &bool:hasLabel, label[], labelLen, &bool:hasIcon, icon[], iconLen,
    &bool:hasAction, action[], actionLen, &overrideParam)
{
    #pragma unused title, titleLen
    hasLabel = false; hasIcon = false; hasAction = false;
    if (gOxRuleCount == 0) return false;
    new key[32];
    format(key, sizeof(key), "builtin:zone:%d", zoneCode);
    new slot = OxTargetMgr_FindRuleByKey(key);
    if (slot == -1 || !gOxRules[slot][orEnabled]) return false;

    maxDist = gOxRules[slot][orRadius];
    if (gOxRules[slot][orLabel][0] != '\0')
    {
        hasLabel = true;
        format(label, labelLen, "%s", gOxRules[slot][orLabel]);
    }
    if (gOxRules[slot][orIcon][0] != '\0' && OxTargetMgr_IsValidIcon(gOxRules[slot][orIcon]))
    {
        hasIcon = true;
        format(icon, iconLen, "%s", gOxRules[slot][orIcon]);
    }
    if (gOxRules[slot][orActionKey][0] != '\0' && OxTargetMgr_FindActionIdx(gOxRules[slot][orActionKey]) != -1)
    {
        hasAction = true;
        format(action, actionLen, "%s", gOxRules[slot][orActionKey]);
    }
    if (gOxRules[slot][orActionParam][0] != '\0')
    {
        overrideParam = strval(gOxRules[slot][orActionParam]);
    }
    return true;
}

public bool:OxTargetMgr_MatchCustomNative(
    playerid, pInt, pVw, E_OXNATIVE_HIT_KIND:kind, modelId,
    Float:hx, Float:hy, Float:hz, Float:hitDist, &outRuleSlot)
{
    #pragma unused playerid
    if (gOxRuleCount == 0) return false;
    new bestSlot = -1, bestPrio = -2147483647;
    for (new i = 0; i < OXMGR_MAX_RULES; i++)
    {
        if (!gOxRules[i][orUsed] || !gOxRules[i][orEnabled] || gOxRules[i][orSource] != OXSRC_CUSTOM) continue;
        new E_OXMGR_TYPE:t = gOxRules[i][orType];
        if (kind == OXRAY_PED && t != OXTYPE_NPC) continue;
        if ((kind == OXRAY_BUILDING || kind == OXRAY_OBJECT) && t != OXTYPE_MODEL && t != OXTYPE_OBJECT) continue;
        if (!gOxRules[i][orHasModel] || gOxRules[i][orModelId] != modelId) continue;
        if (hitDist > gOxRules[i][orRadius]) continue;

        if (t == OXTYPE_NPC || t == OXTYPE_OBJECT)
        {
            if (gOxRules[i][orInt] != pInt || gOxRules[i][orVw] != pVw) continue;
            new Float:tx = gOxRules[i][orX] + gOxRules[i][orOffX];
            new Float:ty = gOxRules[i][orY] + gOxRules[i][orOffY];
            new Float:tz = gOxRules[i][orZ] + gOxRules[i][orOffZ];
            if (OxTargetMgr_Dist3D(hx, hy, hz, tx, ty, tz) > (gOxRules[i][orRadius] + 1.5)) continue;
        }
        if (gOxRules[i][orPriority] > bestPrio)
        {
            bestPrio = gOxRules[i][orPriority];
            bestSlot = i;
        }
    }
    if (bestSlot == -1) return false;
    outRuleSlot = bestSlot;
    return true;
}

public bool:OxTargetMgr_ScanCustomPoints(
    playerid, pInt, pVw,
    Float:cx, Float:cy, Float:cz, Float:fx, Float:fy, Float:fz,
    bool:useOcclusion, Float:camHitDist,
    &Float:bestScore, &outRuleSlot, &Float:outX, &Float:outY, &Float:outZ)
{
    if (gOxRuleCount == 0) return false;
    new bool:found = false;
    new Float:maxCamDist = camHitDist + 1.15;

    for (new i = 0; i < OXMGR_MAX_RULES; i++)
    {
        if (!gOxRules[i][orUsed] || !gOxRules[i][orEnabled] || gOxRules[i][orSource] != OXSRC_CUSTOM) continue;
        if (gOxRules[i][orType] != OXTYPE_POINT && gOxRules[i][orType] != OXTYPE_NPC) continue;
        if (gOxRules[i][orInt] != pInt || gOxRules[i][orVw] != pVw) continue;

        new Float:px = gOxRules[i][orX] + gOxRules[i][orOffX];
        new Float:py = gOxRules[i][orY] + gOxRules[i][orOffY];
        new Float:pz = gOxRules[i][orZ] + gOxRules[i][orOffZ];
        new Float:rad = gOxRules[i][orRadius];
        if (GetPlayerDistanceFromPoint(playerid, px, py, pz) > rad) continue;
        if (useOcclusion && OxTargetMgr_Dist3D(cx, cy, cz, px, py, pz) > maxCamDist) continue;

        // Proyeksi sinar kamera ke silinder titik
        new Float:ox = px - cx, Float:oy = py - cy, Float:oz = pz - cz;
        new Float:proj = (ox * fx) + (oy * fy) + (oz * fz);
        if (proj <= 0.1 || proj > rad + 1.0) continue;
        new Float:dx = ox - (fx * proj), Float:dy = oy - (fy * proj), Float:dz = oz - (fz * proj);
        new Float:perp = floatsqroot((dx * dx) + (dy * dy) + (dz * dz));
        if (perp > 0.85) continue;

        new Float:score = perp + (proj * 0.08);
        if (score < bestScore)
        {
            bestScore = score;
            outRuleSlot = i;
            outX = px; outY = py; outZ = pz;
            found = true;
        }
    }
    return found;
}

public bool:OxTargetMgr_GetCustomRuleForEmit(
    ruleSlot, title[], titleLen, action[], actionLen,
    label[], labelLen, icon[], iconLen, &Float:maxDist, &actionParam)
{
    if (ruleSlot < 0 || ruleSlot >= OXMGR_MAX_RULES || !gOxRules[ruleSlot][orUsed] || !gOxRules[ruleSlot][orEnabled])
    {
        return false;
    }
    if (OxTargetMgr_FindActionIdx(gOxRules[ruleSlot][orActionKey]) == -1) return false;

    format(title, titleLen, "%s", gOxRules[ruleSlot][orLabel]);
    format(action, actionLen, "%s", gOxRules[ruleSlot][orActionKey]);
    format(label, labelLen, "%s", gOxRules[ruleSlot][orLabel]);
    format(icon, iconLen, "%s", "default");
    if (OxTargetMgr_IsValidIcon(gOxRules[ruleSlot][orIcon])) format(icon, iconLen, "%s", gOxRules[ruleSlot][orIcon]);
    maxDist = gOxRules[ruleSlot][orRadius];
    actionParam = (gOxRules[ruleSlot][orActionParam][0] != '\0') ? strval(gOxRules[ruleSlot][orActionParam]) : 0;
    return true;
}

public bool:OxTargetMgr_GetVehModelRule(
    vehModelId, action[], actionLen, label[], labelLen,
    icon[], iconLen, &Float:maxDist, &actionParam)
{
    if (gOxRuleCount == 0 || vehModelId < 400 || vehModelId > 611) return false;
    for (new i = 0; i < OXMGR_MAX_RULES; i++)
    {
        if (!gOxRules[i][orUsed] || !gOxRules[i][orEnabled]) continue;
        if (gOxRules[i][orType] != OXTYPE_VEHICLE_MODEL || !gOxRules[i][orHasModel] || gOxRules[i][orModelId] != vehModelId) continue;
        if (OxTargetMgr_FindActionIdx(gOxRules[i][orActionKey]) == -1) continue;
        format(action, actionLen, "%s", gOxRules[i][orActionKey]);
        format(label, labelLen, "%s", gOxRules[i][orLabel]);
        format(icon, iconLen, "%s", "car");
        if (OxTargetMgr_IsValidIcon(gOxRules[i][orIcon])) format(icon, iconLen, "%s", gOxRules[i][orIcon]);
        maxDist = gOxRules[i][orRadius];
        actionParam = (gOxRules[i][orActionParam][0] != '\0') ? strval(gOxRules[i][orActionParam]) : 0;
        return true;
    }
    return false;
}

// =============================================================================
// Sistem /oxdebug (Per-Player CreatePlayer3DTextLabel, Hemat Slot & Bebas Leak)
// =============================================================================
static stock OxTargetMgr_ClearDebugLabels(playerid)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS) return;
    new bool:conn = IsPlayerConnected(playerid);
    for (new i = 0; i < OXMGR_DEBUG_MAX_LABELS; i++)
    {
        if (gOxMgrDebug[playerid][odLabels][i] != PlayerText3D:INVALID_3DTEXT_ID)
        {
            if (conn) DeletePlayer3DTextLabel(playerid, gOxMgrDebug[playerid][odLabels][i]);
            gOxMgrDebug[playerid][odLabels][i] = PlayerText3D:INVALID_3DTEXT_ID;
        }
    }
    gOxMgrDebug[playerid][odLabelCount] = 0;
}

stock OxTargetMgr_StopDebug(playerid, bool:notify = true)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS) return 0;
    if (gOxMgrDebug[playerid][odTimerActive])
    {
        KillTimer(gOxMgrDebug[playerid][odTimer]);
        gOxMgrDebug[playerid][odTimerActive] = false;
    }
    gOxMgrDebug[playerid][odTimer] = -1;
    gOxMgrDebug[playerid][odActive] = false;
    OxTargetMgr_ClearDebugLabels(playerid);
    if (notify && IsPlayerConnected(playerid))
    {
        Hud_Notify(playerid, "info", "ox_target Debug", "Overlay 3D /oxdebug dimatikan & seluruh label dibersihkan.", 2800);
    }
    return 1;
}

static stock OxTargetMgr_GetModelDebugStatus(modelId, E_OXMODEL_KIND:kind, statusStr[], statusLen, actionStr[], actionLen)
{
    new key[48];
    OxTargetMgr_GetRuleKeyForModel(modelId, kind, key, sizeof(key));
    new rSlot = OxTargetMgr_FindRuleByKey(key);
    new bCount = OxTarget_GetBuiltinModelCount();
    new bool:isBuiltin = false;
    actionStr[0] = '\0';

    for (new i = 0; i < bCount; i++)
    {
        new bm, E_OXMODEL_KIND:bk, bz, Float:bd, bt[48], ba[24], bl[48], bi[16];
        if (!OxTarget_GetBuiltinModelInfo(i, bm, bk, bz, bd, bt, sizeof(bt), ba, sizeof(ba), bl, sizeof(bl), bi, sizeof(bi))) continue;
        if (bm == modelId && bk == kind)
        {
            isBuiltin = true;
            format(actionStr, actionLen, "%s", ba);
            break;
        }
    }

    if (rSlot != -1)
    {
        if (!gOxRules[rSlot][orEnabled]) format(statusStr, statusLen, "[NONAKTIF]");
        else format(statusStr, statusLen, "[OVERRIDE]");
        if (gOxRules[rSlot][orActionKey][0] != '\0') format(actionStr, actionLen, "%s", gOxRules[rSlot][orActionKey]);
        return (gOxRules[rSlot][orEnabled]) ? 2 : 0;
    }
    if (isBuiltin)
    {
        format(statusStr, statusLen, "[BAWAAN]");
        return 1;
    }
    // Cek custom rule model/npc
    for (new i = 0; i < OXMGR_MAX_RULES; i++)
    {
        if (!gOxRules[i][orUsed] || gOxRules[i][orSource] != OXSRC_CUSTOM) continue;
        if (gOxRules[i][orHasModel] && gOxRules[i][orModelId] == modelId)
        {
            format(actionStr, actionLen, "%s", gOxRules[i][orActionKey]);
            format(statusStr, statusLen, gOxRules[i][orEnabled] ? "[CUSTOM]" : "[NONAKTIF]");
            return gOxRules[i][orEnabled] ? 3 : 0;
        }
    }
    format(statusStr, statusLen, "[BELUM]");
    format(actionStr, actionLen, "-");
    return -1;
}

public OnOxMgrDebugTick(playerid)
{
    if (!IsPlayerConnected(playerid) || !gOxMgrDebug[playerid][odActive]
        || !gPlayer[playerid][pLoggedIn] || Admin_GetLevel(playerid) < 5)
    {
        OxTargetMgr_StopDebug(playerid, false);
        return 1;
    }

    OxTargetMgr_ClearDebugLabels(playerid);

    new Float:px, Float:py, Float:pz;
    GetPlayerPos(playerid, px, py, pz);
    new pInt = GetPlayerInterior(playerid);
    new pVw = GetPlayerVirtualWorld(playerid);
    new Float:rad = gOxMgrDebug[playerid][odRadius];

    OxTargetMgr_RenderDebugLabels(playerid, px, py, pz, pInt, pVw, rad);
    return 1;
}

static stock OxTargetMgr_RenderDebugLabels(playerid, Float:px, Float:py, Float:pz, pInt, pVw, Float:rad)
{
    static dList[OXMGR_DEBUG_MAX_LABELS];
    static tList[OXMGR_DEBUG_MAX_LABELS][128];
    static cList[OXMGR_DEBUG_MAX_LABELS];
    static Float:xList[OXMGR_DEBUG_MAX_LABELS];
    static Float:yList[OXMGR_DEBUG_MAX_LABELS];
    static Float:zList[OXMGR_DEBUG_MAX_LABELS];
    new count = 0;

    new maxObj = Streamer_GetUpperBound(STREAMER_TYPE_OBJECT);
    if (maxObj > 4500) maxObj = 4500;
    for (new oid = 1; oid <= maxObj; oid++)
    {
        if (!IsValidDynamicObject(STREAMER_TAG_OBJECT:oid)) continue;
        new oVw = Streamer_GetIntData(STREAMER_TYPE_OBJECT, STREAMER_TAG_OBJECT:oid, E_STREAMER_WORLD_ID);
        new oInt = Streamer_GetIntData(STREAMER_TYPE_OBJECT, STREAMER_TAG_OBJECT:oid, E_STREAMER_INTERIOR_ID);
        if ((oVw != -1 && oVw != pVw) || (oInt != -1 && oInt != pInt)) continue;
        new Float:ox, Float:oy, Float:oz;
        GetDynamicObjectPos(STREAMER_TAG_OBJECT:oid, ox, oy, oz);
        new Float:d = OxTargetMgr_Dist3D(px, py, pz, ox, oy, oz);
        if (d > rad) continue;
        new mId = Streamer_GetIntData(STREAMER_TYPE_OBJECT, STREAMER_TAG_OBJECT:oid, E_STREAMER_MODEL_ID);
        new stStr[16], actStr[28], txt[128];
        new stCode = OxTargetMgr_GetModelDebugStatus(mId, OXMODEL_KIND_OBJECT, stStr, sizeof(stStr), actStr, sizeof(actStr));
        new col = (stCode == 0) ? 0xEF4444FF : ((stCode > 0) ? 0x22C55EFF : 0xFBBF24FF);
        format(txt, sizeof(txt), "[DYN_OBJ] ID:%d | Model:%d\n%.1fm %s %s", oid, mId, d, stStr, actStr);
        new dMm = floatround(d * 100.0);
        new pos = -1;
        if (count < OXMGR_DEBUG_MAX_LABELS) pos = count++;
        else
        {
            new worst = 0;
            for (new j = 1; j < OXMGR_DEBUG_MAX_LABELS; j++) if (dList[j] > dList[worst]) worst = j;
            if (dMm < dList[worst]) pos = worst;
        }
        if (pos != -1)
        {
            dList[pos] = dMm; format(tList[pos], 128, "%s", txt); cList[pos] = col;
            xList[pos] = ox; yList[pos] = oy; zList[pos] = oz + 0.65;
        }
    }

    new wCount = OxTarget_GetWorldActorCount();
    for (new i = 0; i < wCount; i++)
    {
        new STREAMER_TAG_ACTOR:aid = OxTarget_GetWorldActorHandle(i);
        if (!IsValidDynamicActor(aid)) continue;
        new aVw = Streamer_GetIntData(STREAMER_TYPE_ACTOR, aid, E_STREAMER_WORLD_ID);
        new aInt = Streamer_GetIntData(STREAMER_TYPE_ACTOR, aid, E_STREAMER_INTERIOR_ID);
        if ((aVw != -1 && aVw != pVw) || (aInt != -1 && aInt != pInt)) continue;
        new Float:ax, Float:ay, Float:az;
        GetDynamicActorPos(aid, ax, ay, az);
        new Float:d = OxTargetMgr_Dist3D(px, py, pz, ax, ay, az);
        if (d > rad) continue;
        new skin = Streamer_GetIntData(STREAMER_TYPE_ACTOR, aid, E_STREAMER_MODEL_ID);
        new stStr[16], actStr[28], txt[128];
        OxTargetMgr_GetModelDebugStatus(skin, OXMODEL_KIND_PED, stStr, sizeof(stStr), actStr, sizeof(actStr));
        format(txt, sizeof(txt), "[NPC] Actor:%d | Skin:%d\n%.1fm %s %s", _:aid, skin, d, stStr, actStr);
        new dMm = floatround(d * 100.0);
        new pos = -1;
        if (count < OXMGR_DEBUG_MAX_LABELS) pos = count++;
        else
        {
            new worst = 0;
            for (new j = 1; j < OXMGR_DEBUG_MAX_LABELS; j++) if (dList[j] > dList[worst]) worst = j;
            if (dMm < dList[worst]) pos = worst;
        }
        if (pos != -1)
        {
            dList[pos] = dMm; format(tList[pos], 128, "%s", txt); cList[pos] = 0x38BDF8FF;
            xList[pos] = ax; yList[pos] = ay; zList[pos] = az + 1.15;
        }
    }

    for (new i = 0; i < OXMGR_MAX_RULES; i++)
    {
        if (!gOxRules[i][orUsed] || gOxRules[i][orSource] != OXSRC_CUSTOM) continue;
        if (gOxRules[i][orType] != OXTYPE_POINT && gOxRules[i][orType] != OXTYPE_NPC && gOxRules[i][orType] != OXTYPE_OBJECT) continue;
        if (gOxRules[i][orInt] != pInt || gOxRules[i][orVw] != pVw) continue;
        new Float:rx = gOxRules[i][orX] + gOxRules[i][orOffX];
        new Float:ry = gOxRules[i][orY] + gOxRules[i][orOffY];
        new Float:rz = gOxRules[i][orZ] + gOxRules[i][orOffZ];
        new Float:d = OxTargetMgr_Dist3D(px, py, pz, rx, ry, rz);
        if (d > rad) continue;
        new txt[128];
        format(txt, sizeof(txt), "[CUSTOM] %s\n%.1fm %s %s",
            gOxRules[i][orKey], d, gOxRules[i][orEnabled] ? "[AKTIF]" : "[NONAKTIF]", gOxRules[i][orActionKey]);
        new dMm = floatround(d * 100.0);
        new pos = -1;
        if (count < OXMGR_DEBUG_MAX_LABELS) pos = count++;
        else
        {
            new worst = 0;
            for (new j = 1; j < OXMGR_DEBUG_MAX_LABELS; j++) if (dList[j] > dList[worst]) worst = j;
            if (dMm < dList[worst]) pos = worst;
        }
        if (pos != -1)
        {
            dList[pos] = dMm; format(tList[pos], 128, "%s", txt);
            cList[pos] = gOxRules[i][orEnabled] ? 0xA855F7FF : 0xEF4444FF;
            xList[pos] = rx; yList[pos] = ry; zList[pos] = rz + 0.9;
        }
    }

    for (new v = 1; v < MAX_VEHICLES; v++)
    {
        new vm = GetVehicleModel(v);
        if (vm == 0 || GetVehicleVirtualWorld(v) != pVw) continue;
        new Float:vx, Float:vy, Float:vz;
        GetVehiclePos(v, vx, vy, vz);
        new Float:d = OxTargetMgr_Dist3D(px, py, pz, vx, vy, vz);
        if (d > rad) continue;
        new txt[128];
        format(txt, sizeof(txt), "[VEH] ID:%d | Model:%d\n%.1fm [AKTIF] veh_lock/trunk", v, vm, d);
        new dMm = floatround(d * 100.0);
        new pos = -1;
        if (count < OXMGR_DEBUG_MAX_LABELS) pos = count++;
        else
        {
            new worst = 0;
            for (new j = 1; j < OXMGR_DEBUG_MAX_LABELS; j++) if (dList[j] > dList[worst]) worst = j;
            if (dMm < dList[worst]) pos = worst;
        }
        if (pos != -1)
        {
            dList[pos] = dMm; format(tList[pos], 128, "%s", txt); cList[pos] = 0x94A3B8FF;
            xList[pos] = vx; yList[pos] = vy; zList[pos] = vz + 1.25;
        }
    }

    for (new i = 0; i < count; i++)
    {
        gOxMgrDebug[playerid][odLabels][i] = CreatePlayer3DTextLabel(
            playerid, tList[i], cList[i], xList[i], yList[i], zList[i], rad + 4.0,
            INVALID_PLAYER_ID, INVALID_VEHICLE_ID, false
        );
    }
    gOxMgrDebug[playerid][odLabelCount] = count;
}

// =============================================================================
// Dialog Helpers (SA-MP Native Dialogs — 100% stabil & tanpa perubahan CEF)
// =============================================================================
static stock OxTargetMgr_ShowMainMenu(playerid)
{
    new body[640];
    format(body, sizeof(body),
        "1. Cari / Filter Aturan\n\
        2. Inspeksi Target di Depan (/oxinspect)\n\
        3. Daftar Target Terdekat (/oxnear)\n\
        4. Daftar Semua Aturan (DB: %d | Bawaan: %d Model)\n\
        5. Daftar Whitelist Action Key (%d aksi)\n\
        6. Tambah Aturan Model ID\n\
        7. Tambah Aturan Titik (Posisi Sekarang)\n\
        8. Tambah NPC Kustom (Posisi Sekarang)\n\
        9. Toggle Overlay 3D /oxdebug (%s)\n\
        10. Reload Cache DB (/oxreload)\n\
        11. Export Backup JSON (/oxexport)",
        gOxRuleCount, OxTarget_GetBuiltinModelCount(), sizeof(gOxMgrActions),
        gOxMgrDebug[playerid][odActive] ? "ON" : "OFF");
    ShowPlayerDialog(playerid, DIALOG_OXMGR_MAIN, DIALOG_STYLE_LIST,
        "{38BDF8}ox_target Manager & Inspector {FFFFFF}(Owner Lv.5)", body, "Pilih", "Tutup");
}

static stock OxTargetMgr_ShowActionsDialog(playerid, const categoryFilter[] = "")
{
    static body[3072];
    body[0] = '\0';
    format(body, sizeof(body), "Action Key\tKategori\tIkon\tLabel Default\n");
    for (new i = 0; i < sizeof(gOxMgrActions); i++)
    {
        if (categoryFilter[0] != '\0' && strfind(gOxMgrActions[i][oaCategory], categoryFilter, true) == -1
            && strfind(gOxMgrActions[i][oaKey], categoryFilter, true) == -1) continue;
        new line[128];
        format(line, sizeof(line), "%s\t%s\t%s\t%s\n",
            gOxMgrActions[i][oaKey], gOxMgrActions[i][oaCategory],
            gOxMgrActions[i][oaDefaultIcon], gOxMgrActions[i][oaDefaultLabel]);
        if (strlen(body) + strlen(line) >= sizeof(body) - 16) break;
        strcat(body, line, sizeof(body));
    }
    ShowPlayerDialog(playerid, DIALOG_OXMGR_ACTIONS, DIALOG_STYLE_TABLIST_HEADERS,
        "{38BDF8}Whitelist Action Key ox_target", body, "Kembali", "Tutup");
}

static stock OxTargetMgr_ShowRuleList(playerid, const mode[] = "all", const filter[] = "", page = 0)
{
    if (page < 0) page = 0;
    format(gOxMgrDebug[playerid][odListMode], 16, "%s", mode);
    format(gOxMgrDebug[playerid][odListFilter], 32, "%s", filter);
    gOxMgrDebug[playerid][odListPage] = page;
    gOxMgrDebug[playerid][odListCount] = 0;

    static body[2560];
    format(body, sizeof(body), "Target Key\tTipe\tModel\tStatus\tAksi\n");
    new skipped = 0, needSkip = page * OXMGR_PAGE_SIZE, shown = 0;

    // 1. Aturan DB (custom + builtin override)
    if (strcmp(mode, "builtin", true) != 0)
    {
        for (new i = 0; i < OXMGR_MAX_RULES && shown < OXMGR_PAGE_SIZE; i++)
        {
            if (!gOxRules[i][orUsed]) continue;
            if (!strcmp(mode, "custom", true) && gOxRules[i][orSource] != OXSRC_CUSTOM) continue;
            if (!strcmp(mode, "override", true) && gOxRules[i][orSource] != OXSRC_BUILTIN) continue;
            if (!strcmp(mode, "disabled", true) && gOxRules[i][orEnabled]) continue;
            if (!strcmp(mode, "model", true) && gOxRules[i][orType] != OXTYPE_MODEL && gOxRules[i][orType] != OXTYPE_VEHICLE_MODEL) continue;
            if (!strcmp(mode, "npc", true) && gOxRules[i][orType] != OXTYPE_NPC) continue;
            if (!strcmp(mode, "point", true) && gOxRules[i][orType] != OXTYPE_POINT) continue;
            if (filter[0] != '\0' && strfind(gOxRules[i][orKey], filter, true) == -1
                && strfind(gOxRules[i][orLabel], filter, true) == -1
                && strfind(gOxRules[i][orActionKey], filter, true) == -1) continue;

            if (skipped < needSkip) { skipped++; continue; }
            new tStr[16], line[160];
            OxTargetMgr_TypeToStr(gOxRules[i][orType], tStr, sizeof(tStr));
            format(line, sizeof(line), "%s\t%s\t%d\t%s\t%s\n",
                gOxRules[i][orKey], tStr, gOxRules[i][orModelId],
                gOxRules[i][orEnabled] ? ((gOxRules[i][orSource] == OXSRC_CUSTOM) ? "CUSTOM" : "OVERRIDE") : "NONAKTIF",
                gOxRules[i][orActionKey]);
            if (strlen(body) + strlen(line) >= sizeof(body) - 16) break;
            strcat(body, line, sizeof(body));
            format(gOxMgrListKeys[playerid][shown], 65, "%s", gOxRules[i][orKey]);
            shown++;
        }
    }

    // 2. Builtin models yang belum dioverride (saat mode all / builtin / model / npc)
    if (!strcmp(mode, "all", true) || !strcmp(mode, "builtin", true) || !strcmp(mode, "model", true) || !strcmp(mode, "npc", true))
    {
        new bCount = OxTarget_GetBuiltinModelCount();
        for (new i = 0; i < bCount && shown < OXMGR_PAGE_SIZE; i++)
        {
            new bm, E_OXMODEL_KIND:bk, bz, Float:bd, bt[48], ba[24], bl[48], bi[16];
            if (!OxTarget_GetBuiltinModelInfo(i, bm, bk, bz, bd, bt, sizeof(bt), ba, sizeof(ba), bl, sizeof(bl), bi, sizeof(bi))) continue;
            if (!strcmp(mode, "model", true) && bk != OXMODEL_KIND_OBJECT) continue;
            if (!strcmp(mode, "npc", true) && bk != OXMODEL_KIND_PED) continue;
            new key[48];
            OxTargetMgr_GetRuleKeyForModel(bm, bk, key, sizeof(key));
            if (OxTargetMgr_FindRuleByKey(key) != -1 && !strcmp(mode, "all", true)) continue;
            if (filter[0] != '\0' && strfind(key, filter, true) == -1 && strfind(bl, filter, true) == -1 && strfind(ba, filter, true) == -1) continue;
            if (skipped < needSkip) { skipped++; continue; }
            new line[160];
            format(line, sizeof(line), "%s\t%s\t%d\tBAWAAN\t%s\n",
                key, (bk == OXMODEL_KIND_PED) ? "npc" : "model", bm, ba);
            if (strlen(body) + strlen(line) >= sizeof(body) - 16) break;
            strcat(body, line, sizeof(body));
            format(gOxMgrListKeys[playerid][shown], 65, "%s", key);
            shown++;
        }
    }

    gOxMgrDebug[playerid][odListCount] = shown;
    if (shown == 0)
    {
        Hud_Notify(playerid, "info", "ox_target List", "Tidak ada aturan yang cocok dengan filter tersebut.", 3000);
        return 0;
    }

    new dlgTitle[96];
    format(dlgTitle, sizeof(dlgTitle), "{38BDF8}ox_target List {FFFFFF}(%s | hal %d)", mode, page + 1);
    ShowPlayerDialog(playerid, DIALOG_OXMGR_LIST, DIALOG_STYLE_TABLIST_HEADERS, dlgTitle, body, "Detail", "Tutup");
    return 1;
}

static stock OxTargetMgr_ShowRuleDetail(playerid, const key[])
{
    format(gOxMgrDebug[playerid][odSelectedKey], 65, "%s", key);
    new slot = OxTargetMgr_FindRuleByKey(key);
    new body[640], tStr[16];
    if (slot != -1)
    {
        OxTargetMgr_TypeToStr(gOxRules[slot][orType], tStr, sizeof(tStr));
        format(body, sizeof(body),
            "Edit Label (Saat ini: %s)\n\
            Edit Radius (Saat ini: %.2f m)\n\
            Edit Action Key (Saat ini: %s)\n\
            Edit Ikon (Saat ini: %s)\n\
            Pindahkan ke Posisi Saya (VW:%d Int:%d)\n\
            Toggle Aktif / Nonaktif (Saat ini: %s)\n\
            Teleport ke Target (/oxtp)\n\
            %s",
            gOxRules[slot][orLabel], gOxRules[slot][orRadius],
            gOxRules[slot][orActionKey], gOxRules[slot][orIcon],
            gOxRules[slot][orVw], gOxRules[slot][orInt],
            gOxRules[slot][orEnabled] ? "AKTIF" : "NONAKTIF",
            (gOxRules[slot][orSource] == OXSRC_BUILTIN) ? "Reset ke Default Bawaan (/oxreset)" : "Hapus Aturan Kustom (/oxdel)");
    }
    else
    {
        format(body, sizeof(body),
            "Edit Label (Buat Override DB)\n\
            Edit Radius (Buat Override DB)\n\
            Edit Action Key (Buat Override DB)\n\
            Edit Ikon (Buat Override DB)\n\
            -\n\
            Nonaktifkan Bawaan (/oxtoggle)\n\
            Teleport ke Target (/oxtp)\n\
            Kembali");
    }
    new title[96];
    format(title, sizeof(title), "{38BDF8}Detail: {FFFFFF}%s", key);
    ShowPlayerDialog(playerid, DIALOG_OXMGR_RULE_DETAIL, DIALOG_STYLE_LIST, title, body, "Pilih", "Kembali");
}

static stock OxTargetMgr_RunInspect(playerid)
{
    new bool:hasClient = false, ageMs = 999999, E_OXNATIVE_HIT_KIND:rKind = OXRAY_NONE, rModel = 0;
    new Float:hx, Float:hy, Float:hz, Float:rDist, Float:ex, Float:ey, Float:ez;
    new bool:freshNative = OxTarget_GetLastNativeRay(playerid, hasClient, ageMs, rKind, rModel, hx, hy, hz, rDist, ex, ey, ez);

    new info[1024], stStr[20], actStr[32], foundKey[65];
    foundKey[0] = '\0';

    if (freshNative && ageMs <= 2500 && rModel > 0 && (rKind == OXRAY_BUILDING || rKind == OXRAY_OBJECT || rKind == OXRAY_PED || rKind == OXRAY_VEHICLE))
    {
        new kName[16];
        switch (rKind)
        {
            case OXRAY_BUILDING: format(kName, sizeof(kName), "BUILDING_GTA");
            case OXRAY_OBJECT:   format(kName, sizeof(kName), "OBJECT_MAP");
            case OXRAY_PED:      format(kName, sizeof(kName), "PED/NPC");
            case OXRAY_VEHICLE:  format(kName, sizeof(kName), "VEHICLE");
            default:             format(kName, sizeof(kName), "UNKNOWN");
        }
        new E_OXMODEL_KIND:mk = (rKind == OXRAY_PED) ? OXMODEL_KIND_PED : OXMODEL_KIND_OBJECT;
        OxTargetMgr_GetModelDebugStatus(rModel, mk, stStr, sizeof(stStr), actStr, sizeof(actStr));
        OxTargetMgr_GetRuleKeyForModel(rModel, mk, foundKey, sizeof(foundKey));
        format(info, sizeof(info),
            "{38BDF8}Sumber:{FFFFFF} Native 3D Raycast (client.dll, usia %dms)\n\
            {38BDF8}Tipe Entitas:{FFFFFF} %s\n\
            {38BDF8}Model ID:{FFFFFF} %d\n\
            {38BDF8}Target Key:{FFFFFF} %s\n\
            {38BDF8}Jarak:{FFFFFF} %.2f m\n\
            {38BDF8}Hit Pos:{FFFFFF} %.2f, %.2f, %.2f\n\
            {38BDF8}Entity Pos:{FFFFFF} %.2f, %.2f, %.2f\n\
            {38BDF8}Status ox_target:{FFFFFF} %s | Action: %s\n\
            {94A3B8}Klik 'Kelola' untuk edit/toggle atau /oxaddmodel %d <action> 3.5 <label>",
            ageMs, kName, rModel, foundKey, rDist, hx, hy, hz, ex, ey, ez, stStr, actStr, rModel);
        format(gOxMgrDebug[playerid][odSelectedKey], 65, "%s", foundKey);
        ShowPlayerDialog(playerid, DIALOG_OXMGR_INSPECT, DIALOG_STYLE_MSGBOX,
            "{38BDF8}ox_target Inspector", info, "Kelola", "Tutup");
        return 1;
    }

    // Fallback: kamera cylinder scan atas dynamic objects, NPC, dan custom points
    new Float:cx, Float:cy, Float:cz, Float:fx, Float:fy, Float:fz;
    GetPlayerCameraPos(playerid, cx, cy, cz);
    GetPlayerCameraFrontVector(playerid, fx, fy, fz);
    new Float:fl = floatsqroot((fx * fx) + (fy * fy) + (fz * fz));
    if (fl < 0.001) return 0;
    fx /= fl; fy /= fl; fz /= fl;
    new pInt = GetPlayerInterior(playerid), pVw = GetPlayerVirtualWorld(playerid);

    new Float:bestPerp = 1.6, bestId = -1, bestModel = 0, Float:bx, Float:by, Float:bz, Float:bDist = 0.0;
    new bestKind = 0; // 1=dyn_obj, 2=actor, 3=rule

    new maxObj = Streamer_GetUpperBound(STREAMER_TYPE_OBJECT);
    if (maxObj > 4500) maxObj = 4500;
    for (new oid = 1; oid <= maxObj; oid++)
    {
        if (!IsValidDynamicObject(STREAMER_TAG_OBJECT:oid)) continue;
        new oVw = Streamer_GetIntData(STREAMER_TYPE_OBJECT, STREAMER_TAG_OBJECT:oid, E_STREAMER_WORLD_ID);
        new oInt = Streamer_GetIntData(STREAMER_TYPE_OBJECT, STREAMER_TAG_OBJECT:oid, E_STREAMER_INTERIOR_ID);
        if ((oVw != -1 && oVw != pVw) || (oInt != -1 && oInt != pInt)) continue;
        new Float:ox, Float:oy, Float:oz;
        GetDynamicObjectPos(STREAMER_TAG_OBJECT:oid, ox, oy, oz);
        new Float:dx = ox - cx, Float:dy = oy - cy, Float:dz = oz - cz;
        new Float:proj = (dx * fx) + (dy * fy) + (dz * fz);
        if (proj <= 0.2 || proj > 15.0) continue;
        new Float:rx = dx - (fx * proj), Float:ry = dy - (fy * proj), Float:rz = dz - (fz * proj);
        new Float:perp = floatsqroot((rx * rx) + (ry * ry) + (rz * rz));
        if (perp < bestPerp)
        {
            bestPerp = perp; bestKind = 1; bestId = oid;
            bestModel = Streamer_GetIntData(STREAMER_TYPE_OBJECT, STREAMER_TAG_OBJECT:oid, E_STREAMER_MODEL_ID);
            bx = ox; by = oy; bz = oz; bDist = GetPlayerDistanceFromPoint(playerid, ox, oy, oz);
        }
    }

    new wCount = OxTarget_GetWorldActorCount();
    for (new i = 0; i < wCount; i++)
    {
        new STREAMER_TAG_ACTOR:aid = OxTarget_GetWorldActorHandle(i);
        if (!IsValidDynamicActor(aid)) continue;
        new Float:ax, Float:ay, Float:az;
        GetDynamicActorPos(aid, ax, ay, az);
        new Float:dx = ax - cx, Float:dy = ay - cy, Float:dz = az - cz;
        new Float:proj = (dx * fx) + (dy * fy) + (dz * fz);
        if (proj <= 0.2 || proj > 15.0) continue;
        new Float:rx = dx - (fx * proj), Float:ry = dy - (fy * proj), Float:rz = dz - (fz * proj);
        new Float:perp = floatsqroot((rx * rx) + (ry * ry) + (rz * rz));
        if (perp < bestPerp)
        {
            bestPerp = perp; bestKind = 2; bestId = _:aid;
            bestModel = Streamer_GetIntData(STREAMER_TYPE_ACTOR, aid, E_STREAMER_MODEL_ID);
            bx = ax; by = ay; bz = az; bDist = GetPlayerDistanceFromPoint(playerid, ax, ay, az);
        }
    }

    for (new i = 0; i < OXMGR_MAX_RULES; i++)
    {
        if (!gOxRules[i][orUsed] || gOxRules[i][orSource] != OXSRC_CUSTOM || gOxRules[i][orInt] != pInt || gOxRules[i][orVw] != pVw) continue;
        new Float:tx = gOxRules[i][orX] + gOxRules[i][orOffX];
        new Float:ty = gOxRules[i][orY] + gOxRules[i][orOffY];
        new Float:tz = gOxRules[i][orZ] + gOxRules[i][orOffZ];
        new Float:dx = tx - cx, Float:dy = ty - cy, Float:dz = tz - cz;
        new Float:proj = (dx * fx) + (dy * fy) + (dz * fz);
        if (proj <= 0.2 || proj > 15.0) continue;
        new Float:rx = dx - (fx * proj), Float:ry = dy - (fy * proj), Float:rz = dz - (fz * proj);
        new Float:perp = floatsqroot((rx * rx) + (ry * ry) + (rz * rz));
        if (perp < bestPerp)
        {
            bestPerp = perp; bestKind = 3; bestId = i; bestModel = gOxRules[i][orModelId];
            bx = tx; by = ty; bz = tz; bDist = GetPlayerDistanceFromPoint(playerid, tx, ty, tz);
        }
    }

    if (bestKind == 0)
    {
        Hud_Notify(playerid, "warning", "ox_target Inspect", "Tidak ada objek/NPC terdeteksi di depan kamera. Tahan ALT menghadap target lalu coba /oxinspect lagi.", 4500);
        return 1;
    }

    if (bestKind == 1)
    {
        OxTargetMgr_GetModelDebugStatus(bestModel, OXMODEL_KIND_OBJECT, stStr, sizeof(stStr), actStr, sizeof(actStr));
        OxTargetMgr_GetRuleKeyForModel(bestModel, OXMODEL_KIND_OBJECT, foundKey, sizeof(foundKey));
        format(info, sizeof(info),
            "{38BDF8}Sumber:{FFFFFF} Camera Raycast (Streamer Dynamic Object)\n\
            {38BDF8}Object ID:{FFFFFF} %d | {38BDF8}Model ID:{FFFFFF} %d\n\
            {38BDF8}Target Key:{FFFFFF} %s\n\
            {38BDF8}Jarak:{FFFFFF} %.2f m | {38BDF8}Pos:{FFFFFF} %.2f, %.2f, %.2f\n\
            {38BDF8}VW/Int:{FFFFFF} %d / %d\n\
            {38BDF8}Status:{FFFFFF} %s | Action: %s\n\
            {94A3B8}Tip: Tahan ALT menghadap bangunan GTA statis untuk Model ID presisi.",
            bestId, bestModel, foundKey, bDist, bx, by, bz, pVw, pInt, stStr, actStr);
    }
    else if (bestKind == 2)
    {
        OxTargetMgr_GetModelDebugStatus(bestModel, OXMODEL_KIND_PED, stStr, sizeof(stStr), actStr, sizeof(actStr));
        OxTargetMgr_GetRuleKeyForModel(bestModel, OXMODEL_KIND_PED, foundKey, sizeof(foundKey));
        format(info, sizeof(info),
            "{38BDF8}Sumber:{FFFFFF} Camera Raycast (NPC Layanan)\n\
            {38BDF8}Actor ID:{FFFFFF} %d | {38BDF8}Skin/Model ID:{FFFFFF} %d\n\
            {38BDF8}Target Key:{FFFFFF} %s\n\
            {38BDF8}Jarak:{FFFFFF} %.2f m | {38BDF8}Pos:{FFFFFF} %.2f, %.2f, %.2f\n\
            {38BDF8}Status:{FFFFFF} %s | Action: %s",
            bestId, bestModel, foundKey, bDist, bx, by, bz, stStr, actStr);
    }
    else
    {
        format(foundKey, sizeof(foundKey), "%s", gOxRules[bestId][orKey]);
        format(info, sizeof(info),
            "{38BDF8}Sumber:{FFFFFF} Aturan Kustom DB\n\
            {38BDF8}Target Key:{FFFFFF} %s | {38BDF8}Model ID:{FFFFFF} %d\n\
            {38BDF8}Label:{FFFFFF} %s\n\
            {38BDF8}Jarak:{FFFFFF} %.2f m | {38BDF8}Radius:{FFFFFF} %.2f m\n\
            {38BDF8}Pos:{FFFFFF} %.2f, %.2f, %.2f\n\
            {38BDF8}Status:{FFFFFF} %s | Action: %s",
            foundKey, bestModel, gOxRules[bestId][orLabel], bDist, gOxRules[bestId][orRadius],
            bx, by, bz, gOxRules[bestId][orEnabled] ? "[AKTIF]" : "[NONAKTIF]", gOxRules[bestId][orActionKey]);
    }
    format(gOxMgrDebug[playerid][odSelectedKey], 65, "%s", foundKey);
    ShowPlayerDialog(playerid, DIALOG_OXMGR_INSPECT, DIALOG_STYLE_MSGBOX,
        "{38BDF8}ox_target Inspector", info, "Kelola", "Tutup");
    return 1;
}

static stock OxTargetMgr_TeleportToRule(playerid, const key[])
{
    new slot = OxTargetMgr_FindRuleByKey(key);
    if (slot != -1 && (gOxRules[slot][orType] == OXTYPE_POINT || gOxRules[slot][orType] == OXTYPE_NPC || gOxRules[slot][orType] == OXTYPE_OBJECT))
    {
        if (gOxRules[slot][orX] != 0.0 || gOxRules[slot][orY] != 0.0 || gOxRules[slot][orZ] != 0.0)
        {
            AdminWorld_SaveBackPos(playerid);
            SetPlayerInterior(playerid, gOxRules[slot][orInt]);
            SetPlayerVirtualWorld(playerid, gOxRules[slot][orVw]);
            SetPlayerPos(playerid, gOxRules[slot][orX], gOxRules[slot][orY], gOxRules[slot][orZ] + 0.5);
            new msg[128];
            format(msg, sizeof(msg), "Teleport ke %s (VW:%d Int:%d).", key, gOxRules[slot][orVw], gOxRules[slot][orInt]);
            Hud_Notify(playerid, "success", "ox_target TP", msg, 3000);
            return 1;
        }
    }
    // Cek NPC layanan bawaan bila key = builtin:ped:<skin>
    if (!strcmp(key, "builtin:ped:", true, 12))
    {
        new skin = strval(key[12]);
        new wCount = OxTarget_GetWorldActorCount();
        for (new i = 0; i < wCount; i++)
        {
            new STREAMER_TAG_ACTOR:aid = OxTarget_GetWorldActorHandle(i);
            if (!IsValidDynamicActor(aid)) continue;
            if (Streamer_GetIntData(STREAMER_TYPE_ACTOR, aid, E_STREAMER_MODEL_ID) != skin) continue;
            new Float:ax, Float:ay, Float:az;
            GetDynamicActorPos(aid, ax, ay, az);
            new aVw = Streamer_GetIntData(STREAMER_TYPE_ACTOR, aid, E_STREAMER_WORLD_ID);
            new aInt = Streamer_GetIntData(STREAMER_TYPE_ACTOR, aid, E_STREAMER_INTERIOR_ID);
            AdminWorld_SaveBackPos(playerid);
            SetPlayerInterior(playerid, (aInt < 0) ? 0 : aInt);
            SetPlayerVirtualWorld(playerid, (aVw < 0) ? 0 : aVw);
            SetPlayerPos(playerid, ax + 1.2, ay, az + 0.3);
            Hud_Notify(playerid, "success", "ox_target TP", "Teleport ke NPC layanan bawaan.", 3000);
            return 1;
        }
    }
    Hud_Notify(playerid, "warning", "ox_target TP", "Target ini bertipe Model global (tanpa koordinat tunggal) atau tidak ditemukan.", 3800);
    return 0;
}

static stock OxTargetMgr_ExportToFile(playerid, const fmt[] = "json")
{
    new fname[96];
    format(fname, sizeof(fname), "oxtarget_export_%d.%s", GetTickCount(), (!strcmp(fmt, "sql", true)) ? "sql" : "json");
    new File:fh = fopen(fname, io_write);
    if (!fh)
    {
        Hud_Notify(playerid, "error", "ox_target Export", "Gagal membuka file export di scriptfiles/.", 3500);
        return 0;
    }

    new exported = 0;
    if (!strcmp(fmt, "sql", true))
    {
        fwrite(fh, "-- Export ox_target_rules (non-secret)\n");
        for (new i = 0; i < OXMGR_MAX_RULES; i++)
        {
            if (!gOxRules[i][orUsed]) continue;
            new line[512], tStr[16];
            OxTargetMgr_TypeToStr(gOxRules[i][orType], tStr, sizeof(tStr));
            format(line, sizeof(line),
                "INSERT INTO ox_target_rules (target_key,source_type,target_type,model_id,world_x,world_y,world_z,offset_x,offset_y,offset_z,radius,virtual_world,interior,npc_ref,label,icon,action_key,action_param,priority,is_enabled) VALUES ('%s','%s','%s',%d,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.2f,%d,%d,%d,'%s','%s','%s','%s',%d,%d);\n",
                gOxRules[i][orKey], (gOxRules[i][orSource] == OXSRC_BUILTIN) ? "builtin" : "custom", tStr,
                gOxRules[i][orModelId], gOxRules[i][orX], gOxRules[i][orY], gOxRules[i][orZ],
                gOxRules[i][orOffX], gOxRules[i][orOffY], gOxRules[i][orOffZ],
                gOxRules[i][orRadius], gOxRules[i][orVw], gOxRules[i][orInt], gOxRules[i][orNpcRef],
                gOxRules[i][orLabel], gOxRules[i][orIcon], gOxRules[i][orActionKey], gOxRules[i][orActionParam],
                gOxRules[i][orPriority], gOxRules[i][orEnabled] ? 1 : 0);
            fwrite(fh, line);
            exported++;
        }
    }
    else
    {
        fwrite(fh, "[\n");
        for (new i = 0; i < OXMGR_MAX_RULES; i++)
        {
            if (!gOxRules[i][orUsed]) continue;
            new line[512], tStr[16];
            OxTargetMgr_TypeToStr(gOxRules[i][orType], tStr, sizeof(tStr));
            format(line, sizeof(line),
                "  %s{\"target_key\":\"%s\",\"source\":\"%s\",\"type\":\"%s\",\"model_id\":%d,\"x\":%.3f,\"y\":%.3f,\"z\":%.3f,\"off_x\":%.3f,\"off_y\":%.3f,\"off_z\":%.3f,\"radius\":%.2f,\"vw\":%d,\"int\":%d,\"label\":\"%s\",\"icon\":\"%s\",\"action_key\":\"%s\",\"action_param\":\"%s\",\"enabled\":%d}\n",
                (exported > 0) ? "," : "",
                gOxRules[i][orKey], (gOxRules[i][orSource] == OXSRC_BUILTIN) ? "builtin" : "custom", tStr,
                gOxRules[i][orModelId], gOxRules[i][orX], gOxRules[i][orY], gOxRules[i][orZ],
                gOxRules[i][orOffX], gOxRules[i][orOffY], gOxRules[i][orOffZ],
                gOxRules[i][orRadius], gOxRules[i][orVw], gOxRules[i][orInt],
                gOxRules[i][orLabel], gOxRules[i][orIcon], gOxRules[i][orActionKey], gOxRules[i][orActionParam],
                gOxRules[i][orEnabled] ? 1 : 0);
            fwrite(fh, line);
            exported++;
        }
        fwrite(fh, "]\n");
    }
    fclose(fh);
    new msg[160];
    format(msg, sizeof(msg), "Export %d aturan selesai ke server/scriptfiles/%s", exported, fname);
    Hud_Notify(playerid, "success", "ox_target Export", msg, 4500);
    return 1;
}

// =============================================================================
// Handler Dialog Response (Verifikasi Admin Lv.5 Ulang di Server!)
// =============================================================================
stock bool:OxTargetMgr_OnDialogResponse(playerid, dialogid, response, listitem, const inputtext[])
{
    if (dialogid < DIALOG_OXMGR_MAIN || dialogid > DIALOG_OXMGR_CONFIRM_DEL) return false;
    if (!OxTargetMgr_CheckOwner(playerid, "oxtarget_dialog")) return true;

    switch (dialogid)
    {
        case DIALOG_OXMGR_MAIN:
        {
            if (!response) return true;
            switch (listitem)
            {
                case 0: ShowPlayerDialog(playerid, DIALOG_OXMGR_SEARCH, DIALOG_STYLE_INPUT, "{38BDF8}Cari Aturan ox_target", "Masukkan kata kunci (target_key / label / action_key):", "Cari", "Kembali");
                case 1: OxTargetMgr_RunInspect(playerid);
                case 2: PC_EmulateCommand(playerid, "/oxnear 15");
                case 3: OxTargetMgr_ShowRuleList(playerid, "all", "", 0);
                case 4: OxTargetMgr_ShowActionsDialog(playerid);
                case 5: ShowPlayerDialog(playerid, DIALOG_OXMGR_ADD_MODEL, DIALOG_STYLE_INPUT, "{38BDF8}Tambah Model ID", "Format: <model_id> <action_key> <radius> <label>\nContoh: 1215 open_shop 3.5 Toko Keren", "Simpan", "Kembali");
                case 6: ShowPlayerDialog(playerid, DIALOG_OXMGR_ADD_POINT, DIALOG_STYLE_INPUT, "{38BDF8}Tambah Titik (Posisi Sekarang)", "Format: <action_key> <radius> <label>\nContoh: open_atm 3.5 ATM Khusus", "Simpan", "Kembali");
                case 7: ShowPlayerDialog(playerid, DIALOG_OXMGR_ADD_NPC, DIALOG_STYLE_INPUT, "{38BDF8}Tambah NPC Kustom", "Format: <skin_id> <action_key> <radius> <label>\nContoh: 171 open_rental 4.0 Sewa Cepat", "Simpan", "Kembali");
                case 8: PC_EmulateCommand(playerid, gOxMgrDebug[playerid][odActive] ? "/oxdebug off" : "/oxdebug on");
                case 9: PC_EmulateCommand(playerid, "/oxreload");
                case 10: OxTargetMgr_ExportToFile(playerid, "json");
            }
            return true;
        }
        case DIALOG_OXMGR_SEARCH:
        {
            if (!response) { OxTargetMgr_ShowMainMenu(playerid); return true; }
            OxTargetMgr_ShowRuleList(playerid, "all", inputtext, 0);
            return true;
        }
        case DIALOG_OXMGR_ACTIONS:
        {
            if (response) OxTargetMgr_ShowMainMenu(playerid);
            return true;
        }
        case DIALOG_OXMGR_LIST:
        {
            if (!response) return true;
            if (listitem >= 0 && listitem < gOxMgrDebug[playerid][odListCount])
            {
                OxTargetMgr_ShowRuleDetail(playerid, gOxMgrListKeys[playerid][listitem]);
            }
            return true;
        }
        case DIALOG_OXMGR_INSPECT:
        {
            if (response && gOxMgrDebug[playerid][odSelectedKey][0] != '\0')
            {
                OxTargetMgr_ShowRuleDetail(playerid, gOxMgrDebug[playerid][odSelectedKey]);
            }
            return true;
        }
        case DIALOG_OXMGR_RULE_DETAIL:
        {
            if (!response) { OxTargetMgr_ShowMainMenu(playerid); return true; }
            new key[65];
            format(key, sizeof(key), "%s", gOxMgrDebug[playerid][odSelectedKey]);
            switch (listitem)
            {
                case 0: ShowPlayerDialog(playerid, DIALOG_OXMGR_EDIT_LABEL, DIALOG_STYLE_INPUT, "{38BDF8}Edit Label", "Masukkan label baru (maks 60 karakter):", "Simpan", "Batal");
                case 1: ShowPlayerDialog(playerid, DIALOG_OXMGR_EDIT_RADIUS, DIALOG_STYLE_INPUT, "{38BDF8}Edit Radius", "Masukkan radius baru (1.0 - 10.0 meter):", "Simpan", "Batal");
                case 2: ShowPlayerDialog(playerid, DIALOG_OXMGR_EDIT_ACTION, DIALOG_STYLE_INPUT, "{38BDF8}Edit Action Key", "Format: <action_key> [action_param]\nCek daftar resmi via /oxactions", "Simpan", "Batal");
                case 3: ShowPlayerDialog(playerid, DIALOG_OXMGR_EDIT_ICON, DIALOG_STYLE_INPUT, "{38BDF8}Edit Ikon Offline", "Pilih: person, cash, medical, heart, car, door, lock, trunk, bank, shop, docs, bag, wrench, badge, carry, music, default", "Simpan", "Batal");
                case 4: { new c[96]; format(c, sizeof(c), "/oxmove %s", key); PC_EmulateCommand(playerid, c); }
                case 5: { new c[96]; format(c, sizeof(c), "/oxtoggle %s", key); PC_EmulateCommand(playerid, c); }
                case 6: { new c[96]; format(c, sizeof(c), "/oxtp %s", key); PC_EmulateCommand(playerid, c); }
                case 7:
                {
                    new slot = OxTargetMgr_FindRuleByKey(key);
                    if (slot != -1 && gOxRules[slot][orSource] == OXSRC_BUILTIN)
                    {
                        ShowPlayerDialog(playerid, DIALOG_OXMGR_CONFIRM_RESET, DIALOG_STYLE_MSGBOX,
                            "{FBBF24}Konfirmasi Reset Default", "Reset override ini kembali ke konfigurasi bawaan kode Pawn?", "Reset", "Batal");
                    }
                    else if (slot != -1)
                    {
                        ShowPlayerDialog(playerid, DIALOG_OXMGR_CONFIRM_DEL, DIALOG_STYLE_MSGBOX,
                            "{EF4444}Konfirmasi Hapus Aturan", "Hapus aturan kustom ini dari database?", "Hapus", "Batal");
                    }
                    else OxTargetMgr_ShowMainMenu(playerid);
                }
            }
            return true;
        }
        case DIALOG_OXMGR_EDIT_LABEL:
        {
            if (!response) return true;
            new c[160]; format(c, sizeof(c), "/oxsetlabel %s %s", gOxMgrDebug[playerid][odSelectedKey], inputtext);
            PC_EmulateCommand(playerid, c);
            return true;
        }
        case DIALOG_OXMGR_EDIT_RADIUS:
        {
            if (!response) return true;
            new c[128]; format(c, sizeof(c), "/oxsetradius %s %s", gOxMgrDebug[playerid][odSelectedKey], inputtext);
            PC_EmulateCommand(playerid, c);
            return true;
        }
        case DIALOG_OXMGR_EDIT_ACTION:
        {
            if (!response) return true;
            new c[160]; format(c, sizeof(c), "/oxsetaction %s %s", gOxMgrDebug[playerid][odSelectedKey], inputtext);
            PC_EmulateCommand(playerid, c);
            return true;
        }
        case DIALOG_OXMGR_EDIT_ICON:
        {
            if (!response) return true;
            new c[128]; format(c, sizeof(c), "/oxseticon %s %s", gOxMgrDebug[playerid][odSelectedKey], inputtext);
            PC_EmulateCommand(playerid, c);
            return true;
        }
        case DIALOG_OXMGR_ADD_MODEL:
        {
            if (!response) return true;
            new c[192]; format(c, sizeof(c), "/oxaddmodel %s", inputtext);
            PC_EmulateCommand(playerid, c);
            return true;
        }
        case DIALOG_OXMGR_ADD_POINT:
        {
            if (!response) return true;
            new c[192]; format(c, sizeof(c), "/oxaddpoint %s", inputtext);
            PC_EmulateCommand(playerid, c);
            return true;
        }
        case DIALOG_OXMGR_ADD_NPC:
        {
            if (!response) return true;
            new c[192]; format(c, sizeof(c), "/oxaddnpc %s", inputtext);
            PC_EmulateCommand(playerid, c);
            return true;
        }
        case DIALOG_OXMGR_CONFIRM_RESET:
        {
            if (!response) return true;
            new c[96]; format(c, sizeof(c), "/oxreset %s", gOxMgrDebug[playerid][odSelectedKey]);
            PC_EmulateCommand(playerid, c);
            return true;
        }
        case DIALOG_OXMGR_CONFIRM_DEL:
        {
            if (!response) return true;
            new c[96]; format(c, sizeof(c), "/oxdel %s", gOxMgrDebug[playerid][odSelectedKey]);
            PC_EmulateCommand(playerid, c);
            return true;
        }
    }
    return true;
}

// =============================================================================
// Perintah Inspeksi Admin Lv.5 (/oxdebug, /oxnear, /oxinspect, /oxlist, /oxactions, /oxtp)
// =============================================================================
CMD:oxdebug(playerid, const params[])
{
    if (!OxTargetMgr_CheckOwner(playerid, "cmd_oxdebug")) return 1;
    new arg[16];
    if (sscanf(params, "s[16]", arg))
    {
        if (gOxMgrDebug[playerid][odActive]) OxTargetMgr_StopDebug(playerid, true);
        else
        {
            gOxMgrDebug[playerid][odActive] = true;
            gOxMgrDebug[playerid][odRadius] = OXMGR_DEBUG_DEFAULT_RADIUS;
            if (gOxMgrDebug[playerid][odTimerActive]) KillTimer(gOxMgrDebug[playerid][odTimer]);
            gOxMgrDebug[playerid][odTimer] = SetTimerEx("OnOxMgrDebugTick", OXMGR_DEBUG_INTERVAL_MS, true, "i", playerid);
            gOxMgrDebug[playerid][odTimerActive] = true;
            OnOxMgrDebugTick(playerid);
            Hud_Notify(playerid, "success", "ox_target Debug", "Overlay 3D aktif (radius 15.0m, maks 18 label). Ketik /oxdebug off untuk mematikan.", 3500);
        }
        return 1;
    }

    if (!strcmp(arg, "off", true) || !strcmp(arg, "0", true))
    {
        OxTargetMgr_StopDebug(playerid, true);
        return 1;
    }
    new Float:r = OXMGR_DEBUG_DEFAULT_RADIUS;
    if (!strcmp(arg, "on", true) || !strcmp(arg, "1", true)) r = OXMGR_DEBUG_DEFAULT_RADIUS;
    else
    {
        r = floatstr(arg);
        if (r < 5.0) r = 5.0;
        if (r > OXMGR_DEBUG_MAX_RADIUS) r = OXMGR_DEBUG_MAX_RADIUS;
    }
    gOxMgrDebug[playerid][odActive] = true;
    gOxMgrDebug[playerid][odRadius] = r;
    if (gOxMgrDebug[playerid][odTimerActive]) KillTimer(gOxMgrDebug[playerid][odTimer]);
    gOxMgrDebug[playerid][odTimer] = SetTimerEx("OnOxMgrDebugTick", OXMGR_DEBUG_INTERVAL_MS, true, "i", playerid);
    gOxMgrDebug[playerid][odTimerActive] = true;
    OnOxMgrDebugTick(playerid);
    new msg[128];
    format(msg, sizeof(msg), "Overlay 3D aktif (radius %.1fm, maks %d label).", r, OXMGR_DEBUG_MAX_LABELS);
    Hud_Notify(playerid, "success", "ox_target Debug", msg, 3200);
    return 1;
}

CMD:oxnear(playerid, const params[])
{
    if (!OxTargetMgr_CheckOwner(playerid, "cmd_oxnear")) return 1;
    new Float:rad = 15.0;
    if (!sscanf(params, "f", rad))
    {
        if (rad < 2.0) rad = 2.0;
        if (rad > 50.0) rad = 50.0;
    }
    new Float:px, Float:py, Float:pz;
    GetPlayerPos(playerid, px, py, pz);
    new pInt = GetPlayerInterior(playerid), pVw = GetPlayerVirtualWorld(playerid);

    static body[3072];
    format(body, sizeof(body), "Tipe\tID/Model\tJarak\tStatus\tKoordinat\n");
    new shown = 0;

    new maxObj = Streamer_GetUpperBound(STREAMER_TYPE_OBJECT);
    if (maxObj > 4500) maxObj = 4500;
    for (new oid = 1; oid <= maxObj && shown < 22; oid++)
    {
        if (!IsValidDynamicObject(STREAMER_TAG_OBJECT:oid)) continue;
        new oVw = Streamer_GetIntData(STREAMER_TYPE_OBJECT, STREAMER_TAG_OBJECT:oid, E_STREAMER_WORLD_ID);
        new oInt = Streamer_GetIntData(STREAMER_TYPE_OBJECT, STREAMER_TAG_OBJECT:oid, E_STREAMER_INTERIOR_ID);
        if ((oVw != -1 && oVw != pVw) || (oInt != -1 && oInt != pInt)) continue;
        new Float:ox, Float:oy, Float:oz;
        GetDynamicObjectPos(STREAMER_TAG_OBJECT:oid, ox, oy, oz);
        new Float:d = OxTargetMgr_Dist3D(px, py, pz, ox, oy, oz);
        if (d > rad) continue;
        new mId = Streamer_GetIntData(STREAMER_TYPE_OBJECT, STREAMER_TAG_OBJECT:oid, E_STREAMER_MODEL_ID);
        new stStr[16], actStr[28], line[128];
        OxTargetMgr_GetModelDebugStatus(mId, OXMODEL_KIND_OBJECT, stStr, sizeof(stStr), actStr, sizeof(actStr));
        format(line, sizeof(line), "OBJ\t%d/%d\t%.1fm\t%s\t%.1f, %.1f, %.1f\n", oid, mId, d, stStr, ox, oy, oz);
        if (strlen(body) + strlen(line) >= sizeof(body) - 16) break;
        strcat(body, line, sizeof(body));
        shown++;
    }

    new wCount = OxTarget_GetWorldActorCount();
    for (new i = 0; i < wCount && shown < 28; i++)
    {
        new STREAMER_TAG_ACTOR:aid = OxTarget_GetWorldActorHandle(i);
        if (!IsValidDynamicActor(aid)) continue;
        new Float:ax, Float:ay, Float:az;
        GetDynamicActorPos(aid, ax, ay, az);
        new Float:d = OxTargetMgr_Dist3D(px, py, pz, ax, ay, az);
        if (d > rad) continue;
        new skin = Streamer_GetIntData(STREAMER_TYPE_ACTOR, aid, E_STREAMER_MODEL_ID);
        new stStr[16], actStr[28], line[128];
        OxTargetMgr_GetModelDebugStatus(skin, OXMODEL_KIND_PED, stStr, sizeof(stStr), actStr, sizeof(actStr));
        format(line, sizeof(line), "NPC\t%d/%d\t%.1fm\t%s\t%.1f, %.1f, %.1f\n", _:aid, skin, d, stStr, ax, ay, az);
        if (strlen(body) + strlen(line) >= sizeof(body) - 16) break;
        strcat(body, line, sizeof(body));
        shown++;
    }

    for (new i = 0; i < OXMGR_MAX_RULES && shown < 34; i++)
    {
        if (!gOxRules[i][orUsed] || gOxRules[i][orSource] != OXSRC_CUSTOM || gOxRules[i][orInt] != pInt || gOxRules[i][orVw] != pVw) continue;
        new Float:rx = gOxRules[i][orX] + gOxRules[i][orOffX];
        new Float:ry = gOxRules[i][orY] + gOxRules[i][orOffY];
        new Float:rz = gOxRules[i][orZ] + gOxRules[i][orOffZ];
        new Float:d = OxTargetMgr_Dist3D(px, py, pz, rx, ry, rz);
        if (d > rad) continue;
        new line[128];
        format(line, sizeof(line), "CUSTOM\t%s\t%.1fm\t%s\t%.1f, %.1f, %.1f\n",
            gOxRules[i][orKey], d, gOxRules[i][orEnabled] ? "AKTIF" : "NONAKTIF", rx, ry, rz);
        if (strlen(body) + strlen(line) >= sizeof(body) - 16) break;
        strcat(body, line, sizeof(body));
        shown++;
    }

    if (shown == 0)
    {
        Hud_Notify(playerid, "info", "ox_target Near", "Tidak ada objek/NPC/titik kustom dalam radius tersebut.", 3200);
        return 1;
    }
    new title[80];
    format(title, sizeof(title), "{38BDF8}Target Terdekat (radius %.1fm, %d hasil)", rad, shown);
    ShowPlayerDialog(playerid, DIALOG_OXMGR_NEAR, DIALOG_STYLE_TABLIST_HEADERS, title, body, "Tutup", "");
    return 1;
}

CMD:oxinspect(playerid, const params[])
{
    #pragma unused params
    if (!OxTargetMgr_CheckOwner(playerid, "cmd_oxinspect")) return 1;
    OxTargetMgr_RunInspect(playerid);
    return 1;
}

CMD:oxlist(playerid, const params[])
{
    if (!OxTargetMgr_CheckOwner(playerid, "cmd_oxlist")) return 1;
    new mode[16], filter[32];
    if (sscanf(params, "s[16]S()[32]", mode, filter))
    {
        format(mode, sizeof(mode), "all");
        filter[0] = '\0';
    }
    OxTargetMgr_ShowRuleList(playerid, mode, filter, 0);
    return 1;
}

CMD:oxactions(playerid, const params[])
{
    if (!OxTargetMgr_CheckOwner(playerid, "cmd_oxactions")) return 1;
    OxTargetMgr_ShowActionsDialog(playerid, params);
    return 1;
}

CMD:oxtp(playerid, const params[])
{
    if (!OxTargetMgr_CheckOwner(playerid, "cmd_oxtp")) return 1;
    if (params[0] == '\0')
    {
        Hud_Notify(playerid, "info", "Penggunaan", "/oxtp <target_key>  (contoh: /oxtp builtin:ped:171 atau custom:pt:1)", 4000);
        return 1;
    }
    OxTargetMgr_TeleportToRule(playerid, params);
    return 1;
}

// =============================================================================
// Perintah Manager Admin Lv.5 (/oxtarget, /oxadd*, /oxset*, /oxmove, /oxtoggle, /oxreset, /oxdel, /oxreload, /oxexport)
// =============================================================================
CMD:oxtarget(playerid, const params[])
{
    #pragma unused params
    if (!OxTargetMgr_CheckOwner(playerid, "cmd_oxtarget")) return 1;
    OxTargetMgr_ShowMainMenu(playerid);
    return 1;
}

CMD:oxaddmodel(playerid, const params[])
{
    if (!OxTargetMgr_CheckOwner(playerid, "cmd_oxaddmodel")) return 1;
    new modelRaw[16], actKey[33], Float:rad, rawLbl[65];
    if (sscanf(params, "s[16]s[33]fS()[65]", modelRaw, actKey, rad, rawLbl))
    {
        Hud_Notify(playerid, "info", "Penggunaan", "/oxaddmodel <model_id | v:model_id> <action_key> <radius> <label>", 4500);
        return 1;
    }
    if (OxTargetMgr_FindActionIdx(actKey) == -1)
    {
        Hud_Notify(playerid, "error", "Action Tidak Valid", "action_key tidak ada di whitelist. Cek daftar via /oxactions.", 4000);
        return 1;
    }
    new bool:isVeh = (!strcmp(modelRaw, "v:", true, 2));
    new modelId = isVeh ? strval(modelRaw[2]) : strval(modelRaw);
    if (isVeh && (modelId < 400 || modelId > 611))
    {
        Hud_Notify(playerid, "error", "Model Kendaraan", "Model kendaraan harus antara 400..611.", 3500);
        return 1;
    }
    if (!isVeh && (modelId <= 0 || modelId > 25000))
    {
        Hud_Notify(playerid, "error", "Model ID", "Model ID objek harus antara 1..25000.", 3500);
        return 1;
    }

    new key[65], lbl[65], before[192], after[192];
    format(key, sizeof(key), isVeh ? "custom:veh:%d" : "custom:model:%d", modelId);
    new slot = OxTargetMgr_FindRuleByKey(key);
    new bool:isNew = (slot == -1);
    if (isNew) slot = OxTargetMgr_AllocRuleSlot();
    if (slot == -1)
    {
        Hud_Notify(playerid, "error", "Kapasitas Penuh", "Batas maksimum aturan ox_target (128) telah tercapai.", 3500);
        return 1;
    }
    OxTargetMgr_SummarizeRule(slot, before, sizeof(before));
    OxTargetMgr_SanitizeText(rawLbl, lbl, sizeof(lbl));
    new aIdx = OxTargetMgr_FindActionIdx(actKey);
    if (lbl[0] == '\0') format(lbl, sizeof(lbl), "%s", gOxMgrActions[aIdx][oaDefaultLabel]);

    gOxRules[slot][orUsed] = true;
    format(gOxRules[slot][orKey], 65, "%s", key);
    gOxRules[slot][orSource] = OXSRC_CUSTOM;
    gOxRules[slot][orType] = isVeh ? OXTYPE_VEHICLE_MODEL : OXTYPE_MODEL;
    gOxRules[slot][orHasModel] = true;
    gOxRules[slot][orModelId] = modelId;
    gOxRules[slot][orRadius] = OxTargetMgr_ClampRadius(rad);
    format(gOxRules[slot][orLabel], 65, "%s", lbl);
    format(gOxRules[slot][orIcon], 25, "%s", gOxMgrActions[aIdx][oaDefaultIcon]);
    format(gOxRules[slot][orActionKey], 33, "%s", gOxMgrActions[aIdx][oaKey]);
    gOxRules[slot][orActionParam][0] = '\0';
    gOxRules[slot][orEnabled] = true;
    gOxRules[slot][orUpdatedBy] = gPlayer[playerid][pUserId];
    if (isNew) gOxRuleCount++;

    OxTargetMgr_PersistRule(slot);
    OxTargetMgr_SummarizeRule(slot, after, sizeof(after));
    OxTargetMgr_WriteAudit(gPlayer[playerid][pUserId], isNew ? "add" : "edit", key, before, after);
    OxTargetMgr_RefreshAllPlayers();

    new msg[160];
    format(msg, sizeof(msg), "Aturan %s tersimpan (model=%d, action=%s, r=%.1fm).", key, modelId, gOxRules[slot][orActionKey], gOxRules[slot][orRadius]);
    Hud_Notify(playerid, "success", "ox_target Saved", msg, 4000);
    return 1;
}

CMD:oxaddpoint(playerid, const params[])
{
    if (!OxTargetMgr_CheckOwner(playerid, "cmd_oxaddpoint")) return 1;
    new actKey[33], Float:rad, rawLbl[65];
    if (sscanf(params, "s[33]fS()[65]", actKey, rad, rawLbl))
    {
        Hud_Notify(playerid, "info", "Penggunaan", "/oxaddpoint <action_key> <radius> <label>", 4000);
        return 1;
    }
    new aIdx = OxTargetMgr_FindActionIdx(actKey);
    if (aIdx == -1)
    {
        Hud_Notify(playerid, "error", "Action Tidak Valid", "action_key tidak ada di whitelist. Cek /oxactions.", 4000);
        return 1;
    }
    new slot = OxTargetMgr_AllocRuleSlot();
    if (slot == -1)
    {
        Hud_Notify(playerid, "error", "Kapasitas Penuh", "Batas maksimum aturan ox_target (128) tercapai.", 3500);
        return 1;
    }

    new Float:px, Float:py, Float:pz;
    GetPlayerPos(playerid, px, py, pz);
    new key[65], lbl[65], after[192];
    format(key, sizeof(key), "custom:pt:%d", gOxMgrNextSeq++);
    OxTargetMgr_SanitizeText(rawLbl, lbl, sizeof(lbl));
    if (lbl[0] == '\0') format(lbl, sizeof(lbl), "%s", gOxMgrActions[aIdx][oaDefaultLabel]);

    gOxRules[slot][orUsed] = true;
    format(gOxRules[slot][orKey], 65, "%s", key);
    gOxRules[slot][orSource] = OXSRC_CUSTOM;
    gOxRules[slot][orType] = OXTYPE_POINT;
    gOxRules[slot][orHasModel] = false;
    gOxRules[slot][orModelId] = 0;
    gOxRules[slot][orX] = px; gOxRules[slot][orY] = py; gOxRules[slot][orZ] = pz;
    gOxRules[slot][orOffX] = 0.0; gOxRules[slot][orOffY] = 0.0; gOxRules[slot][orOffZ] = 0.0;
    gOxRules[slot][orRadius] = OxTargetMgr_ClampRadius(rad);
    gOxRules[slot][orVw] = GetPlayerVirtualWorld(playerid);
    gOxRules[slot][orInt] = GetPlayerInterior(playerid);
    gOxRules[slot][orHasNpcRef] = false;
    gOxRules[slot][orNpcRef] = 0;
    format(gOxRules[slot][orLabel], 65, "%s", lbl);
    format(gOxRules[slot][orIcon], 25, "%s", gOxMgrActions[aIdx][oaDefaultIcon]);
    format(gOxRules[slot][orActionKey], 33, "%s", gOxMgrActions[aIdx][oaKey]);
    gOxRules[slot][orActionParam][0] = '\0';
    gOxRules[slot][orPriority] = 10;
    gOxRules[slot][orEnabled] = true;
    gOxRules[slot][orUpdatedBy] = gPlayer[playerid][pUserId];
    gOxRuleCount++;

    OxTargetMgr_PersistRule(slot);
    OxTargetMgr_SummarizeRule(slot, after, sizeof(after));
    OxTargetMgr_WriteAudit(gPlayer[playerid][pUserId], "add", key, "BARU", after);
    OxTargetMgr_RefreshAllPlayers();

    new msg[160];
    format(msg, sizeof(msg), "Titik %s dibuat di posisi Anda (r=%.1fm, action=%s).", key, gOxRules[slot][orRadius], gOxRules[slot][orActionKey]);
    Hud_Notify(playerid, "success", "ox_target Saved", msg, 4200);
    return 1;
}

CMD:oxaddnpc(playerid, const params[])
{
    if (!OxTargetMgr_CheckOwner(playerid, "cmd_oxaddnpc")) return 1;
    new skinId, actKey[33], Float:rad, rawLbl[65];
    if (sscanf(params, "is[33]fS()[65]", skinId, actKey, rad, rawLbl))
    {
        Hud_Notify(playerid, "info", "Penggunaan", "/oxaddnpc <skin_id> <action_key> <radius> <label>", 4000);
        return 1;
    }
    if (skinId < 0 || skinId > 311)
    {
        Hud_Notify(playerid, "error", "Skin ID", "Skin NPC harus antara 0..311.", 3500);
        return 1;
    }
    new aIdx = OxTargetMgr_FindActionIdx(actKey);
    if (aIdx == -1)
    {
        Hud_Notify(playerid, "error", "Action Tidak Valid", "action_key tidak ada di whitelist. Cek /oxactions.", 4000);
        return 1;
    }
    new slot = OxTargetMgr_AllocRuleSlot();
    if (slot == -1)
    {
        Hud_Notify(playerid, "error", "Kapasitas Penuh", "Batas maksimum aturan ox_target (128) tercapai.", 3500);
        return 1;
    }

    new Float:px, Float:py, Float:pz;
    GetPlayerPos(playerid, px, py, pz);
    new key[65], lbl[65], after[192];
    format(key, sizeof(key), "custom:npc:%d", gOxMgrNextSeq++);
    OxTargetMgr_SanitizeText(rawLbl, lbl, sizeof(lbl));
    if (lbl[0] == '\0') format(lbl, sizeof(lbl), "%s", gOxMgrActions[aIdx][oaDefaultLabel]);

    gOxRules[slot][orUsed] = true;
    format(gOxRules[slot][orKey], 65, "%s", key);
    gOxRules[slot][orSource] = OXSRC_CUSTOM;
    gOxRules[slot][orType] = OXTYPE_NPC;
    gOxRules[slot][orHasModel] = true;
    gOxRules[slot][orModelId] = skinId;
    gOxRules[slot][orX] = px; gOxRules[slot][orY] = py; gOxRules[slot][orZ] = pz;
    gOxRules[slot][orOffX] = 0.0; gOxRules[slot][orOffY] = 0.0; gOxRules[slot][orOffZ] = 0.0;
    gOxRules[slot][orRadius] = OxTargetMgr_ClampRadius(rad);
    gOxRules[slot][orVw] = GetPlayerVirtualWorld(playerid);
    gOxRules[slot][orInt] = GetPlayerInterior(playerid);
    gOxRules[slot][orHasNpcRef] = true;
    gOxRules[slot][orNpcRef] = skinId;
    format(gOxRules[slot][orLabel], 65, "%s", lbl);
    format(gOxRules[slot][orIcon], 25, "%s", gOxMgrActions[aIdx][oaDefaultIcon]);
    format(gOxRules[slot][orActionKey], 33, "%s", gOxMgrActions[aIdx][oaKey]);
    gOxRules[slot][orActionParam][0] = '\0';
    gOxRules[slot][orPriority] = 10;
    gOxRules[slot][orEnabled] = true;
    gOxRules[slot][orUpdatedBy] = gPlayer[playerid][pUserId];
    gOxRuleCount++;

    OxTargetMgr_SpawnRuleActor(slot);
    OxTargetMgr_PersistRule(slot);
    OxTargetMgr_SummarizeRule(slot, after, sizeof(after));
    OxTargetMgr_WriteAudit(gPlayer[playerid][pUserId], "add", key, "BARU", after);
    OxTargetMgr_RefreshAllPlayers();

    new msg[160];
    format(msg, sizeof(msg), "NPC %s (skin %d) di-spawn & disimpan (action=%s).", key, skinId, gOxRules[slot][orActionKey]);
    Hud_Notify(playerid, "success", "ox_target Saved", msg, 4200);
    return 1;
}

CMD:oxsetlabel(playerid, const params[])
{
    if (!OxTargetMgr_CheckOwner(playerid, "cmd_oxsetlabel")) return 1;
    new key[65], rawLbl[65], lbl[65], before[192], after[192];
    if (sscanf(params, "s[65]s[65]", key, rawLbl))
    {
        Hud_Notify(playerid, "info", "Penggunaan", "/oxsetlabel <target_key> <label baru>", 3500);
        return 1;
    }
    new slot = OxTargetMgr_FindRuleByKey(key);
    if (slot == -1) slot = OxTargetMgr_EnsureBuiltinRule(key, gPlayer[playerid][pUserId]);
    if (slot == -1)
    {
        Hud_Notify(playerid, "error", "Tidak Ditemukan", "target_key tidak valid atau kapasitas penuh.", 3500);
        return 1;
    }
    OxTargetMgr_SummarizeRule(slot, before, sizeof(before));
    OxTargetMgr_SanitizeText(rawLbl, lbl, sizeof(lbl));
    if (lbl[0] == '\0')
    {
        Hud_Notify(playerid, "error", "Label Kosong", "Label tidak boleh kosong.", 3000);
        return 1;
    }
    format(gOxRules[slot][orLabel], 65, "%s", lbl);
    gOxRules[slot][orUpdatedBy] = gPlayer[playerid][pUserId];
    OxTargetMgr_PersistRule(slot);
    OxTargetMgr_SummarizeRule(slot, after, sizeof(after));
    OxTargetMgr_WriteAudit(gPlayer[playerid][pUserId], "edit", key, before, after);
    OxTargetMgr_RefreshAllPlayers();
    Hud_Notify(playerid, "success", "ox_target Updated", "Label berhasil diperbarui & disimpan ke DB.", 3000);
    return 1;
}

CMD:oxsetradius(playerid, const params[])
{
    if (!OxTargetMgr_CheckOwner(playerid, "cmd_oxsetradius")) return 1;
    new key[65], Float:rad, before[192], after[192];
    if (sscanf(params, "s[65]f", key, rad))
    {
        Hud_Notify(playerid, "info", "Penggunaan", "/oxsetradius <target_key> <1.0 - 10.0>", 3500);
        return 1;
    }
    new slot = OxTargetMgr_FindRuleByKey(key);
    if (slot == -1) slot = OxTargetMgr_EnsureBuiltinRule(key, gPlayer[playerid][pUserId]);
    if (slot == -1)
    {
        Hud_Notify(playerid, "error", "Tidak Ditemukan", "target_key tidak valid.", 3200);
        return 1;
    }
    OxTargetMgr_SummarizeRule(slot, before, sizeof(before));
    gOxRules[slot][orRadius] = OxTargetMgr_ClampRadius(rad);
    gOxRules[slot][orUpdatedBy] = gPlayer[playerid][pUserId];
    OxTargetMgr_PersistRule(slot);
    OxTargetMgr_SummarizeRule(slot, after, sizeof(after));
    OxTargetMgr_WriteAudit(gPlayer[playerid][pUserId], "edit", key, before, after);
    OxTargetMgr_RefreshAllPlayers();
    new msg[96];
    format(msg, sizeof(msg), "Radius %s diatur ke %.2f m.", key, gOxRules[slot][orRadius]);
    Hud_Notify(playerid, "success", "ox_target Updated", msg, 3000);
    return 1;
}

CMD:oxsetoffset(playerid, const params[])
{
    if (!OxTargetMgr_CheckOwner(playerid, "cmd_oxsetoffset")) return 1;
    new key[65], Float:ox, Float:oy, Float:oz, before[192], after[192];
    if (sscanf(params, "s[65]fff", key, ox, oy, oz))
    {
        Hud_Notify(playerid, "info", "Penggunaan", "/oxsetoffset <target_key> <ox> <oy> <oz> (batas -5.0..5.0)", 3800);
        return 1;
    }
    new slot = OxTargetMgr_FindRuleByKey(key);
    if (slot == -1) slot = OxTargetMgr_EnsureBuiltinRule(key, gPlayer[playerid][pUserId]);
    if (slot == -1)
    {
        Hud_Notify(playerid, "error", "Tidak Ditemukan", "target_key tidak valid.", 3200);
        return 1;
    }
    OxTargetMgr_SummarizeRule(slot, before, sizeof(before));
    gOxRules[slot][orOffX] = OxTargetMgr_ClampOffset(ox);
    gOxRules[slot][orOffY] = OxTargetMgr_ClampOffset(oy);
    gOxRules[slot][orOffZ] = OxTargetMgr_ClampOffset(oz);
    gOxRules[slot][orUpdatedBy] = gPlayer[playerid][pUserId];
    OxTargetMgr_SpawnRuleActor(slot);
    OxTargetMgr_PersistRule(slot);
    OxTargetMgr_SummarizeRule(slot, after, sizeof(after));
    OxTargetMgr_WriteAudit(gPlayer[playerid][pUserId], "edit", key, before, after);
    OxTargetMgr_RefreshAllPlayers();
    Hud_Notify(playerid, "success", "ox_target Updated", "Offset posisi berhasil disimpan.", 3000);
    return 1;
}

CMD:oxsetaction(playerid, const params[])
{
    if (!OxTargetMgr_CheckOwner(playerid, "cmd_oxsetaction")) return 1;
    new key[65], actKey[33], rawParam[97], before[192], after[192];
    if (sscanf(params, "s[65]s[33]S()[97]", key, actKey, rawParam))
    {
        Hud_Notify(playerid, "info", "Penggunaan", "/oxsetaction <target_key> <action_key> [param]", 3800);
        return 1;
    }
    new aIdx = OxTargetMgr_FindActionIdx(actKey);
    if (aIdx == -1)
    {
        Hud_Notify(playerid, "error", "Action Tidak Valid", "action_key tidak terdaftar di whitelist. Cek /oxactions.", 4000);
        return 1;
    }
    new slot = OxTargetMgr_FindRuleByKey(key);
    if (slot == -1) slot = OxTargetMgr_EnsureBuiltinRule(key, gPlayer[playerid][pUserId]);
    if (slot == -1)
    {
        Hud_Notify(playerid, "error", "Tidak Ditemukan", "target_key tidak valid.", 3200);
        return 1;
    }
    OxTargetMgr_SummarizeRule(slot, before, sizeof(before));
    format(gOxRules[slot][orActionKey], 33, "%s", gOxMgrActions[aIdx][oaKey]);
    OxTargetMgr_SanitizeText(rawParam, gOxRules[slot][orActionParam], 97);
    gOxRules[slot][orUpdatedBy] = gPlayer[playerid][pUserId];
    OxTargetMgr_PersistRule(slot);
    OxTargetMgr_SummarizeRule(slot, after, sizeof(after));
    OxTargetMgr_WriteAudit(gPlayer[playerid][pUserId], "edit", key, before, after);
    OxTargetMgr_RefreshAllPlayers();
    Hud_Notify(playerid, "success", "ox_target Updated", "Action key & parameter berhasil disimpan.", 3200);
    return 1;
}

CMD:oxseticon(playerid, const params[])
{
    if (!OxTargetMgr_CheckOwner(playerid, "cmd_oxseticon")) return 1;
    new key[65], ico[25], before[192], after[192];
    if (sscanf(params, "s[65]s[25]", key, ico))
    {
        Hud_Notify(playerid, "info", "Penggunaan", "/oxseticon <target_key> <icon>", 3500);
        return 1;
    }
    if (!OxTargetMgr_IsValidIcon(ico))
    {
        Hud_Notify(playerid, "error", "Ikon Tidak Valid", "Ikon valid: person, cash, medical, heart, car, door, lock, trunk, bank, shop, docs, bag, wrench, badge, carry, music, default.", 5000);
        return 1;
    }
    new slot = OxTargetMgr_FindRuleByKey(key);
    if (slot == -1) slot = OxTargetMgr_EnsureBuiltinRule(key, gPlayer[playerid][pUserId]);
    if (slot == -1)
    {
        Hud_Notify(playerid, "error", "Tidak Ditemukan", "target_key tidak valid.", 3200);
        return 1;
    }
    OxTargetMgr_SummarizeRule(slot, before, sizeof(before));
    format(gOxRules[slot][orIcon], 25, "%s", ico);
    gOxRules[slot][orUpdatedBy] = gPlayer[playerid][pUserId];
    OxTargetMgr_PersistRule(slot);
    OxTargetMgr_SummarizeRule(slot, after, sizeof(after));
    OxTargetMgr_WriteAudit(gPlayer[playerid][pUserId], "edit", key, before, after);
    OxTargetMgr_RefreshAllPlayers();
    Hud_Notify(playerid, "success", "ox_target Updated", "Ikon offline berhasil diperbarui.", 3000);
    return 1;
}

CMD:oxmove(playerid, const params[])
{
    if (!OxTargetMgr_CheckOwner(playerid, "cmd_oxmove")) return 1;
    if (params[0] == '\0')
    {
        Hud_Notify(playerid, "info", "Penggunaan", "/oxmove <target_key>", 3200);
        return 1;
    }
    new slot = OxTargetMgr_FindRuleByKey(params);
    if (slot == -1 || gOxRules[slot][orSource] != OXSRC_CUSTOM || (gOxRules[slot][orType] != OXTYPE_POINT && gOxRules[slot][orType] != OXTYPE_NPC && gOxRules[slot][orType] != OXTYPE_OBJECT))
    {
        Hud_Notify(playerid, "warning", "ox_target Move", "Hanya aturan custom point/npc/object yang dapat dipindahkan posisinya.", 3800);
        return 1;
    }
    new before[192], after[192];
    OxTargetMgr_SummarizeRule(slot, before, sizeof(before));
    GetPlayerPos(playerid, gOxRules[slot][orX], gOxRules[slot][orY], gOxRules[slot][orZ]);
    gOxRules[slot][orVw] = GetPlayerVirtualWorld(playerid);
    gOxRules[slot][orInt] = GetPlayerInterior(playerid);
    gOxRules[slot][orUpdatedBy] = gPlayer[playerid][pUserId];
    OxTargetMgr_SpawnRuleActor(slot);
    OxTargetMgr_PersistRule(slot);
    OxTargetMgr_SummarizeRule(slot, after, sizeof(after));
    OxTargetMgr_WriteAudit(gPlayer[playerid][pUserId], "edit", params, before, after);
    OxTargetMgr_RefreshAllPlayers();
    Hud_Notify(playerid, "success", "ox_target Moved", "Posisi target dipindahkan ke lokasi Anda sekarang.", 3200);
    return 1;
}

CMD:oxtoggle(playerid, const params[])
{
    if (!OxTargetMgr_CheckOwner(playerid, "cmd_oxtoggle")) return 1;
    if (params[0] == '\0')
    {
        Hud_Notify(playerid, "info", "Penggunaan", "/oxtoggle <target_key>", 3200);
        return 1;
    }
    new slot = OxTargetMgr_FindRuleByKey(params);
    if (slot == -1) slot = OxTargetMgr_EnsureBuiltinRule(params, gPlayer[playerid][pUserId]);
    if (slot == -1)
    {
        Hud_Notify(playerid, "error", "Tidak Ditemukan", "target_key tidak valid.", 3200);
        return 1;
    }
    new before[192], after[192];
    OxTargetMgr_SummarizeRule(slot, before, sizeof(before));
    gOxRules[slot][orEnabled] = !gOxRules[slot][orEnabled];
    gOxRules[slot][orUpdatedBy] = gPlayer[playerid][pUserId];
    OxTargetMgr_SpawnRuleActor(slot);
    OxTargetMgr_PersistRule(slot);
    OxTargetMgr_SummarizeRule(slot, after, sizeof(after));
    OxTargetMgr_WriteAudit(gPlayer[playerid][pUserId], "toggle", params, before, after);
    OxTargetMgr_RefreshAllPlayers();
    new msg[128];
    format(msg, sizeof(msg), "Status %s kini: %s", params, gOxRules[slot][orEnabled] ? "AKTIF" : "NONAKTIF");
    Hud_Notify(playerid, "success", "ox_target Toggle", msg, 3200);
    return 1;
}

CMD:oxreset(playerid, const params[])
{
    if (!OxTargetMgr_CheckOwner(playerid, "cmd_oxreset")) return 1;
    if (params[0] == '\0')
    {
        Hud_Notify(playerid, "info", "Penggunaan", "/oxreset <builtin_target_key>", 3200);
        return 1;
    }
    new slot = OxTargetMgr_FindRuleByKey(params);
    if (slot == -1 || gOxRules[slot][orSource] != OXSRC_BUILTIN)
    {
        Hud_Notify(playerid, "warning", "ox_target Reset", "Override bawaan tidak ditemukan. Untuk aturan custom gunakan /oxdel.", 3800);
        return 1;
    }
    new before[192];
    OxTargetMgr_SummarizeRule(slot, before, sizeof(before));
    gOxRules[slot][orUsed] = false;
    if (gOxRuleCount > 0) gOxRuleCount--;

    if (Db_IsConnected())
    {
        new q[256];
        mysql_format(gDbHandle, q, sizeof(q),
            "DELETE FROM ox_target_rules WHERE target_key='%e' AND source_type='builtin'", params);
        mysql_tquery(gDbHandle, q);
    }
    OxTargetMgr_WriteAudit(gPlayer[playerid][pUserId], "reset", params, before, "KEMBALI_KE_DEFAULT");
    OxTargetMgr_RefreshAllPlayers();
    Hud_Notify(playerid, "success", "ox_target Reset", "Override dihapus; target kembali ke pengaturan bawaan Pawn.", 3500);
    return 1;
}

CMD:oxdel(playerid, const params[])
{
    if (!OxTargetMgr_CheckOwner(playerid, "cmd_oxdel")) return 1;
    if (params[0] == '\0')
    {
        Hud_Notify(playerid, "info", "Penggunaan", "/oxdel <custom_target_key>", 3200);
        return 1;
    }
    new slot = OxTargetMgr_FindRuleByKey(params);
    if (slot == -1)
    {
        Hud_Notify(playerid, "error", "Tidak Ditemukan", "target_key tidak ada di cache DB.", 3200);
        return 1;
    }
    if (gOxRules[slot][orSource] == OXSRC_BUILTIN)
    {
        Hud_Notify(playerid, "warning", "Ditolak", "Target bawaan tidak boleh dihapus; gunakan /oxtoggle atau /oxreset.", 3800);
        return 1;
    }
    new before[192];
    OxTargetMgr_SummarizeRule(slot, before, sizeof(before));
    if (gOxRules[slot][orActorHandle] != STREAMER_TAG_ACTOR:INVALID_STREAMER_ID)
    {
        if (IsValidDynamicActor(gOxRules[slot][orActorHandle])) DestroyDynamicActor(gOxRules[slot][orActorHandle]);
        gOxRules[slot][orActorHandle] = STREAMER_TAG_ACTOR:INVALID_STREAMER_ID;
    }
    gOxRules[slot][orUsed] = false;
    if (gOxRuleCount > 0) gOxRuleCount--;

    if (Db_IsConnected())
    {
        new q[256];
        mysql_format(gDbHandle, q, sizeof(q),
            "DELETE FROM ox_target_rules WHERE target_key='%e' AND source_type='custom'", params);
        mysql_tquery(gDbHandle, q);
    }
    OxTargetMgr_WriteAudit(gPlayer[playerid][pUserId], "delete", params, before, "DIHAPUS");
    OxTargetMgr_RefreshAllPlayers();
    Hud_Notify(playerid, "success", "ox_target Deleted", "Aturan kustom dihapus dari cache & DB.", 3200);
    return 1;
}

CMD:oxreload(playerid, const params[])
{
    #pragma unused params
    if (!OxTargetMgr_CheckOwner(playerid, "cmd_oxreload")) return 1;
    OxTargetMgr_WriteAudit(gPlayer[playerid][pUserId], "reload", "ALL", "-", "RELOAD_CACHE");
    OxTargetMgr_LoadFromDB(playerid);
    return 1;
}

CMD:oxexport(playerid, const params[])
{
    if (!OxTargetMgr_CheckOwner(playerid, "cmd_oxexport")) return 1;
    OxTargetMgr_ExportToFile(playerid, params);
    return 1;
}
