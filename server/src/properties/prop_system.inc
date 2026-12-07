#if defined _SRC_PROPERTIES_SYSTEM_INC
    #endinput
#endif
#define _SRC_PROPERTIES_SYSTEM_INC

// Koordinator Sistem Properti Terpadu (Fase 2A — Kota Impian Roleplay):
//   - Rumah (`houses` + `house_keys`, VW 3000+id)
//   - Rusun (`rusuns`, 7 unit seeded East LS, VW 2000+id)
//   - Gudang (`gudangs`, 2 unit seeded Willowfield & Fort Carson, VW 5000+id)
//   - Garasi Pribadi (`private_garages`, terintegrasi CEF Garasi 1017 & tabel vehicles)
//   - CEF Modal `property` (`BROWSER_ID_PROPERTY = 1024`) + `ox_target` (Otot Mata 3D)

#include "properties/prop_config.inc"
#include "properties/prop_house.inc"
#include "properties/prop_rusun.inc"
#include "properties/prop_gudang.inc"
#include "properties/prop_garage.inc"
#include "properties/prop_core.inc"
#include "properties/prop_cef.inc"
#include "properties/prop_cmds.inc"
