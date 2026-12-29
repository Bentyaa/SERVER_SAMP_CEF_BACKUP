#if defined _SRC_CORE_CONFIG_INC
    #endinput
#endif
#define _SRC_CORE_CONFIG_INC

#define SERVER_DISPLAY_NAME         "EVOSTATE Roleplay"
#define SERVER_GAMEMODE_TEXT        "EVOSTATE Roleplay v0.1"
#define SERVER_ADDRESS_DISPLAY      "127.0.0.1:7777"
#define SERVER_DISCORD_TEXT         ""

#define CEF_RESOURCE_NAME           "rp_ui"
#define CEF_URL_LOADING             "http://cef/rp_ui/pages/loading/index.html"
#define CEF_URL_LOGIN               "http://cef/rp_ui/pages/login/index.html"
#define CEF_URL_CHARSELECT          "http://cef/rp_ui/pages/charselect/index.html"
#define CEF_URL_HUD                 "http://cef/rp_ui/pages/hud/index.html"
#define CEF_URL_INVENTORY           "http://cef/rp_ui/pages/inventory/index.html"
#define CEF_URL_CREDITS             "http://cef/rp_ui/pages/credits/index.html"
#define CEF_URL_BANK                "http://cef/rp_ui/pages/bank/index.html"
#define CEF_URL_SHOP                "http://cef/rp_ui/pages/inventory/index.html#shop"
#define CEF_URL_ADMIN               "http://cef/rp_ui/pages/adminpanel/index.html"
#define CEF_URL_TICKET              "http://cef/rp_ui/pages/ticket/index.html"
#define CEF_URL_VEHICLE             "http://cef/rp_ui/pages/vehicle/index.html"
#define CEF_URL_JOB                 "http://cef/rp_ui/pages/job/index.html"
#define CEF_URL_FACTION             "http://cef/rp_ui/pages/faction/index.html"
#define CEF_URL_PHONE               "http://cef/rp_ui/pages/phone_default/index.html"
#define CEF_URL_PHONE_DEFAULT       "http://cef/rp_ui/pages/phone_default/index.html"
#define CEF_URL_PHONE_SKY           "http://cef/rp_ui/pages/phone_sky/index.html"
#define CEF_URL_PHONE_Y             "http://cef/rp_ui/pages/phone_y/index.html"
#define CEF_URL_WARDROBE            "http://cef/rp_ui/pages/wardrobe/index.html"
#define CEF_URL_RADIAL              "http://cef/rp_ui/pages/radial/index.html"
#define CEF_URL_VEHCTRL             "http://cef/rp_ui/pages/vehctrl/index.html"
#define CEF_URL_GARAGE              "http://cef/rp_ui/pages/garage/index.html"
#define CEF_URL_DOCS                "http://cef/rp_ui/pages/documents/index.html"
#define CEF_URL_BILLING             "http://cef/rp_ui/pages/billing/index.html"
#define CEF_URL_PAYDAY              "http://cef/rp_ui/pages/payday/index.html"
#define CEF_URL_CHAT                "http://cef/rp_ui/pages/chat/index.html"
#define CEF_URL_OXTARGET            "http://cef/rp_ui/pages/oxtarget/index.html"
#define CEF_URL_RPBUBBLE            "http://cef/rp_ui/pages/rpbubble/index.html"
#define CEF_URL_PAUSE               "http://cef/rp_ui/pages/pause/index.html"
#define CEF_URL_PROPERTY            "http://cef/rp_ui/pages/property/index.html"
#define CEF_URL_MODSHOP             "http://cef/rp_ui/pages/modshop/index.html"
#define CEF_URL_CRAFTING            "http://cef/rp_ui/pages/crafting/index.html"
#define CEF_URL_ROBBERY             "http://cef/rp_ui/pages/robbery/index.html"
#define CEF_URL_MINIGAME            "http://cef/rp_ui/pages/minigame/index.html"
#define CEF_URL_RADIO               "http://cef/rp_ui/pages/radio/index.html"

#define BROWSER_ID_LOADING          1000
#define BROWSER_ID_LOGIN            1001
#define BROWSER_ID_HUD              1002
#define BROWSER_ID_INVENTORY        1003
#define BROWSER_ID_CREDITS          1004
#define BROWSER_ID_CHARSELECT       1005
#define BROWSER_ID_BANK             1006
#define BROWSER_ID_SHOP             1007
#define BROWSER_ID_ADMIN            1008
#define BROWSER_ID_TICKET           1009
#define BROWSER_ID_VEHICLE          1010
#define BROWSER_ID_JOB              1011
#define BROWSER_ID_FACTION          1012
#define BROWSER_ID_PHONE            1013
#define BROWSER_ID_WARDROBE         1014
#define BROWSER_ID_RADIAL           1015
#define BROWSER_ID_VEHCTRL          1016
#define BROWSER_ID_GARAGE           1017
#define BROWSER_ID_DOCS             1018
#define BROWSER_ID_BILLING          1019
#define BROWSER_ID_PAYDAY           1020
#define BROWSER_ID_CHAT             1021
#define BROWSER_ID_OXTARGET         1022
#define BROWSER_ID_PAUSE            1023
#define BROWSER_ID_PROPERTY         1024
#define BROWSER_ID_MODSHOP          1025
#define BROWSER_ID_CRAFTING         1026
#define BROWSER_ID_MINIGAME         1028
#define BROWSER_ID_RADIO            1029
#define BROWSER_ID_RPBUBBLE_BASE    5000

#define LOADING_SCREEN_DURATION_MS  90000
#define LOADING_SCREEN_FALLBACK_MS  420000 // Timeout tanpa membuka login
// #define EVO_LOCAL_TEST // Local DB fixture only. Never enable in a release.
#define LOADING_LOCAL_BYPASS       0 // Hanya untuk build tes loopback
#define DEFAULT_PLAYER_MAX_CHARS    1
#define MAX_CHARS_PER_ACCOUNT       3
#define NEEDS_TICK_INTERVAL_MS      60000
#define KNOCKDOWN_RECOVERY_SEC      60

#define DEFAULT_SPAWN_SKIN          299
#define DEFAULT_SPAWN_X             1698.4928
#define DEFAULT_SPAWN_Y             -2329.6863
#define DEFAULT_SPAWN_Z             13.5469
#define DEFAULT_SPAWN_A             49.2119
#define DEFAULT_START_CASH          5000
#define DEFAULT_START_BANK          25000

#define MAX_INVENTORY_SLOTS         50
#define MAX_ITEM_CATALOG            256

#define COLOR_INFO                  0x38BDF8FF
#define COLOR_SUCCESS               0x22C55EFF
#define COLOR_WARNING               0xF59E0BFF
#define COLOR_ERROR                 0xEF4444FF
#define COLOR_RP_ACTION             0xC2A2DAFF
#define COLOR_OOC_LOCAL             0xCBD5E1FF
#define COLOR_OOC_GLOBAL            0x7DD3FCFF
#define COLOR_PM                    0xFDE047FF
#define COLOR_ADMIN                 0xFB7185FF
#define COLOR_CHAT_IC               0xF8FAFCFF
