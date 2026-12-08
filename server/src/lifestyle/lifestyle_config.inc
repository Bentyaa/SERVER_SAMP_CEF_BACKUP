#if defined _SRC_LIFESTYLE_CONFIG_INC
    #endinput
#endif
#define _SRC_LIFESTYLE_CONFIG_INC

// Konfigurasi Terpusat Fase M7 — Smartphone CEF, Wardrobe/0.3.DL Skin, Toys/Aksesoris,
// Senjata di Badan & Radial Menu/Emotes (Kota Impian Roleplay).
// Invarian: 0 SendClientMessage, 0 %s SQL, 0 mysql_query sinkron, 0 gettime() DB, uang via Econ_*.

#define LIFE_SKIN_PRICE             150
#define LIFE_TOY_PRICE              250
#define LIFE_AD_PRICE               100
#define LIFE_MAX_CLOTH_SHOPS        16
#define LIFE_MAX_TOY_SLOTS          4
#define LIFE_CUSTOM_SKIN_COUNT      16
#define LIFE_TOY_PRESET_COUNT       12
#define LIFE_EMOTE_COUNT            32

#define LIFE_CALL_IDLE              0
#define LIFE_CALL_RINGING_OUT       1
#define LIFE_CALL_RINGING_IN        2
#define LIFE_CALL_ACTIVE            3

enum E_CUSTOM_SKIN_DEF
{
    csBaseId,
    csNewId,
    csDff[32],
    csTxd[32],
    csLabel[40]
};

// 16 Custom Skin 0.3.DL (exact aset GM-HOPE-3.0 -> server/models/)
stock const gCustomSkins[LIFE_CUSTOM_SKIN_COUNT][E_CUSTOM_SKIN_DEF] =
{
    { 280, 20001, "police.dff",   "police.txd",   "Polisi Taktis 0.3.DL" },
    { 299, 20002, "claude.dff",   "claude.txd",   "Claude Street 0.3.DL" },
    { 105, 20003, "gengster.dff", "gengster.txd", "Gangster Kota 0.3.DL" },
    { 299, 20004, "skin_1.dff",   "skin_1.txd",   "Fashion Kustom #01" },
    { 299, 20005, "skin_2.dff",   "skin_2.txd",   "Fashion Kustom #02" },
    { 299, 20006, "skin_3.dff",   "skin_3.txd",   "Fashion Kustom #03" },
    { 299, 20007, "skin_5.dff",   "skin_5.txd",   "Fashion Kustom #05" },
    { 299, 20008, "skin_6.dff",   "skin_6.txd",   "Fashion Kustom #06" },
    { 299, 20009, "skin_7.dff",   "skin_7.txd",   "Fashion Kustom #07" },
    { 299, 20010, "skin_8.dff",   "skin_8.txd",   "Fashion Kustom #08" },
    { 299, 20011, "skin_9.dff",   "skin_9.txd",   "Fashion Kustom #09" },
    { 299, 20012, "skin_10.dff",  "skin_10.txd",  "Fashion Kustom #10" },
    { 299, 20013, "skin_11.dff",  "skin_11.txd",  "Fashion Kustom #11" },
    { 299, 20014, "skin_12.dff",  "skin_12.txd",  "Fashion Kustom #12" },
    { 299, 20015, "skin_13.dff",  "skin_13.txd",  "Fashion Kustom #13" },
    { 299, 20016, "skin_14.dff",  "skin_14.txd",  "Fashion Kustom #14" }
};

enum E_TOY_PRESET
{
    tpId,
    tpModel,
    tpBone,
    Float:tpX,
    Float:tpY,
    Float:tpZ,
    Float:tpRx,
    Float:tpRy,
    Float:tpRz,
    Float:tpSx,
    Float:tpSy,
    Float:tpSz,
    tpLabel[36]
};

// 12 Aksesoris / Toys Populer dengan posisi default siap pakai + dapat diedit via EditAttachedObject
stock const gToyPresets[LIFE_TOY_PRESET_COUNT][E_TOY_PRESET] =
{
    {  1, 18645, 2,  0.07,  0.01,  0.00,  0.0,  0.0,  0.0, 1.00, 1.00, 1.00, "Helm Motor Balap" },
    {  2, 18928, 2,  0.14,  0.00,  0.00,  0.0,  0.0,  0.0, 1.00, 1.00, 1.00, "Topi Kupluk Hitam" },
    {  3, 18939, 2,  0.14,  0.02,  0.00,  0.0,  0.0,  0.0, 1.00, 1.00, 1.00, "Topi Snapback Street" },
    {  4, 19099, 2,  0.14,  0.01,  0.00,  0.0,  0.0,  0.0, 1.00, 1.00, 1.00, "Topi Petugas Polisi" },
    {  5, 19006, 2,  0.09,  0.04,  0.00, 90.0, 90.0,  0.0, 1.00, 1.00, 1.00, "Kacamata Hitam Aviator" },
    {  6, 19030, 2,  0.09,  0.04,  0.00, 90.0, 90.0,  0.0, 1.00, 1.00, 1.00, "Kacamata Gaya Klasik" },
    {  7, 18912, 2,  0.08,  0.04,  0.00,  0.0, 90.0, 90.0, 1.00, 1.00, 1.00, "Masker Bandana Hitam" },
    {  8, 19424, 2,  0.06,  0.00,  0.00,  0.0, 90.0, 90.0, 1.00, 1.00, 1.00, "Headset Audio Pro" },
    {  9,  3026, 1, -0.14, -0.05,  0.00,  0.0,  0.0,  0.0, 1.00, 1.00, 1.00, "Tas Ransel Petualang" },
    { 10, 19042, 6,  0.04,  0.01,  0.00,  0.0,  0.0,  0.0, 1.00, 1.00, 1.00, "Jam Tangan Emas" },
    { 11, 19317, 1,  0.08, -0.14,  0.00,  0.0, 35.0,  0.0, 0.90, 0.90, 0.90, "Gitar Punggung Akustik" },
    { 12, 19559, 1, -0.05, -0.11,  0.00,  0.0, 90.0,  0.0, 0.85, 0.85, 0.85, "Tas Ransel Sekolah" }
};

enum E_EMOTE_DEF
{
    emCmd[24],
    emLabel[32],
    emLib[24],
    emName[28],
    bool:emLoop,
    bool:emFreeze,
    emSpecial
};

// 32 Emote & Animasi RP Populer (diadaptasi dari GM-HOPE-3.0 systems_emote.inc)
stock const gEmoteDefs[LIFE_EMOTE_COUNT][E_EMOTE_DEF] =
{
    // Sapaan & Gestur (0..7)
    { "lambai",   "Lambai Tangan",      "ON_LOOKERS",  "wave_loop",       true,  false, 0 },
    { "hormat",   "Hormat Tegas",       "GHANDS",      "gsign5LH",        false, false, 0 },
    { "angguk",   "Mengangguk",         "COP_AMBIENT", "Copbrowse_nod",   true,  true,  0 },
    { "tawa",     "Tertawa Lepas",      "RAPPING",     "Laugh_01",        false, true,  0 },
    { "salam",    "Sapaan Hangat",      "KISSING",     "gfwave2",         false, false, 0 },
    { "chat",     "Ngobrol Santai",     "GANGS",       "prtial_gngtlkA",  true,  false, 0 },
    { "nangis",   "Menangis",           "GRAVEYARD",   "mrnF_loop",       true,  true,  0 },
    { "sorak",    "Sorak Gembira",      "ON_LOOKERS",  "shout_01",        false, false, 0 },
    // Duduk & Santai (8..15)
    { "duduk",    "Duduk Santai",       "PED",         "SEAT_idle",       true,  true,  0 },
    { "duduk2",   "Duduk Ngobrol",      "MISC",        "Seat_talk_01",    true,  false, 0 },
    { "santai",   "Rebahan Pantai",     "BEACH",       "Lay_Bac_Loop",    true,  true,  0 },
    { "santai2",  "Duduk Taman",        "BEACH",       "ParkSit_M_loop",  true,  true,  0 },
    { "turu",     "Tidur Pulas",        "CRACK",       "crckidle4",       true,  true,  0 },
    { "lelah",    "Kelelahan",          "PED",         "IDLE_tired",      true,  false, 0 },
    { "pikir",    "Berpikir Keras",     "COP_AMBIENT", "Coplook_think",   true,  true,  0 },
    { "tunggu",   "Menunggu",           "COP_AMBIENT", "Coplook_out",     true,  true,  0 },
    // Gaya & Sikap (16..22)
    { "liptang",  "Lipat Tangan",       "COP_AMBIENT", "Coplook_loop",    true,  true,  0 },
    { "liptang2", "Berdiri Santai",     "DEALER",      "DEALER_IDLE",     true,  true,  0 },
    { "rokok",    "Merokok Santai",     "SMOKING",     "M_smklean_loop",  true,  true,  0 },
    { "jam",      "Lihat Jam Tangan",   "COP_AMBIENT", "Coplook_watch",   false, false, 0 },
    { "garuk",    "Menggaruk",          "SCRATCHING",  "scdldlp",         true,  false, 0 },
    { "mabok",    "Jalan Sempoyongan",  "PED",         "WALK_drunk",      true,  false, 0 },
    { "muntah",   "Mual / Muntah",      "FOOD",        "EAT_Vomit_P",     false, false, 0 },
    // Olahraga & Tari (23..28)
    { "yoga",     "Tai Chi / Yoga",     "PARK",        "Tai_Chi_Loop",    true,  false, 0 },
    { "olahraga", "Shadow Boxing",      "GYMNASIUM",   "GYMshadowbox",    true,  false, 0 },
    { "rap",      "Gaya Rap 1",         "RAPPING",     "RAP_A_Loop",      true,  false, 0 },
    { "rap2",     "Gaya Rap 2",         "RAPPING",     "RAP_B_Loop",      true,  false, 0 },
    { "dansa",    "Dansa Pesta 1",      "DANCING",     "dance_loop",      true,  false, 0 },
    { "dansa2",   "Dansa Pesta 2",      "DANCING",     "dnce_M_a",        true,  false, 0 },
    // Aksi RP (29..31)
    { "handsup",  "Angkat Tangan",      "",            "",                false, false, 1 },
    { "periksa",  "Jongkok Periksa",    "BOMBER",      "BOM_Plant",       false, false, 0 },
    { "tulis",    "Mencatat Dokumen",   "COP_AMBIENT", "Coplook_in",      false, false, 0 }
};

enum E_CLOTH_SHOP
{
    bool:csActive,
    csId,
    csType,
    csLabel[65],
    Float:csX,
    Float:csY,
    Float:csZ,
    csInt,
    csVw,
    STREAMER_TAG_3D_TEXT_LABEL:csLbl,
    STREAMER_TAG_PICKUP:csPickup,
    STREAMER_TAG_MAP_ICON:csIcon
};

enum E_PLAYER_TOY
{
    ptModel,
    ptBone,
    bool:ptAttached,
    Float:ptX,
    Float:ptY,
    Float:ptZ,
    Float:ptRx,
    Float:ptRy,
    Float:ptRz,
    Float:ptSx,
    Float:ptSy,
    Float:ptSz,
    ptLabel[49]
};

enum E_LIFE_PLAYER
{
    lpSessionSeq,
    bool:lpTxBusy,
    lpLastActionTick,
    lpLastPostTick,
    lpEditToySlot,
    bool:lpHelmetOn,
    lpRadialOpenMode,
    // Pending async buy (skin / toy / iklan)
    lpPendInt1,
    lpPendInt2,
    lpPendStr[160],
    // State telepon antar-warga
    lpCallState,
    lpCallPeerPid,
    lpCallPeerNumber[16],
    lpCallPeerName[MAX_PLAYER_NAME + 1],
    // Cache senjata di tangan agar attach senjata punggung tidak spam
    WEAPON:lpLastHeldWeapon,
    // State emote/dansa aktif pemain (untuk Coordinate Dance / Ikut Emote via ox_target)
    lpActiveEmoteIdx,
    lpActiveEmoteTick
};

new gClothShops[LIFE_MAX_CLOTH_SHOPS][E_CLOTH_SHOP];
new gClothShopCount = 0;
new gPlayerToys[MAX_PLAYERS][LIFE_MAX_TOY_SLOTS][E_PLAYER_TOY];
new gLifePlayer[MAX_PLAYERS][E_LIFE_PLAYER];

stock Lifestyle_EscapeJson(const src[], dest[], maxLen)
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

stock Lifestyle_CloseCompetingModals(playerid, excludeBrowserId = 0)
{
    if (excludeBrowserId != BROWSER_ID_BANK && gPlayer[playerid][pBankOpen]) Bank_Close(playerid);
    if (excludeBrowserId != BROWSER_ID_SHOP && gPlayer[playerid][pShopOpen]) Shop_Close(playerid);
    if (excludeBrowserId != BROWSER_ID_INVENTORY && gPlayer[playerid][pInvOpen])
    {
        Storage_CloseForPlayer(playerid);
        CefBridge_CloseInventory(playerid);
    }
    if (excludeBrowserId != BROWSER_ID_ADMIN && gPlayer[playerid][pAdminPanelOpen]) CefBridge_CloseAdmin(playerid);
    if (excludeBrowserId != BROWSER_ID_TICKET && gPlayer[playerid][pTicketOpen]) CefBridge_CloseTicket(playerid);
    if (excludeBrowserId != BROWSER_ID_VEHICLE && gPlayer[playerid][pVehicleUiOpen]) CefBridge_CloseVehicle(playerid);
    if (excludeBrowserId != BROWSER_ID_JOB && gPlayer[playerid][pJobUiOpen]) CefBridge_CloseJob(playerid);
    if (excludeBrowserId != BROWSER_ID_FACTION && gPlayer[playerid][pFactionUiOpen]) CefBridge_CloseFaction(playerid);
    if (excludeBrowserId != BROWSER_ID_CREDITS && gPlayer[playerid][pCreditsOpen]) CefBridge_CloseCredits(playerid);
    if (excludeBrowserId != BROWSER_ID_PHONE && gPlayer[playerid][pPhoneOpen]) CefBridge_ClosePhone(playerid);
    if (excludeBrowserId != BROWSER_ID_WARDROBE && gPlayer[playerid][pWardrobeOpen]) CefBridge_CloseWardrobe(playerid);
    if (excludeBrowserId != BROWSER_ID_RADIAL && gPlayer[playerid][pRadialOpen]) CefBridge_CloseRadial(playerid);
    if (excludeBrowserId != BROWSER_ID_VEHCTRL && gPlayer[playerid][pVehCtrlOpen]) CefBridge_CloseVehCtrl(playerid);
    if (excludeBrowserId != BROWSER_ID_GARAGE && gPlayer[playerid][pGarageUiOpen]) CefBridge_CloseGarage(playerid);
    if (excludeBrowserId != BROWSER_ID_DOCS && gPlayer[playerid][pDocsOpen]) CefBridge_CloseDocs(playerid);
    if (excludeBrowserId != BROWSER_ID_BILLING && gPlayer[playerid][pBillingOpen]) CefBridge_CloseBilling(playerid);
    if (excludeBrowserId != BROWSER_ID_PAYDAY && gPlayer[playerid][pPaydayUiOpen]) CefBridge_ClosePayday(playerid);
    if (excludeBrowserId != BROWSER_ID_PROPERTY && gPlayer[playerid][pPropertyOpen]) CefBridge_CloseProperty(playerid);
    if (excludeBrowserId != BROWSER_ID_MODSHOP && gPlayer[playerid][pModshopOpen]) CefBridge_CloseModshop(playerid);
    if (excludeBrowserId != BROWSER_ID_CRAFTING && gPlayer[playerid][pCraftingOpen]) CefBridge_CloseCrafting(playerid);
    if (excludeBrowserId != BROWSER_ID_OXTARGET && gPlayer[playerid][pOxTargetFocused]) CallLocalFunction("OxTarget_ForceClose", "i", playerid);
    if (excludeBrowserId != BROWSER_ID_PAUSE && gPlayer[playerid][pPauseMenuOpen]) CefBridge_ClosePause(playerid);
    if (gPlayer[playerid][pChatUiFocused]) CefBridge_FocusChat(playerid, false);
}

forward Lifestyle_OnCharLoaded(playerid);
forward Lifestyle_OnSecondTick();
