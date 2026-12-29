#if defined _SRC_LIFESTYLE_WARDROBE_INC
    #endinput
#endif
#define _SRC_LIFESTYLE_WARDROBE_INC

// Sistem Wardrobe, 16 Custom Skin 0.3.DL, 6 Toko Baju, 3 Toko Aksesoris (Toys 4 Slot + EditAttachedObject),
// & Senjata di Badan (Slot 4..8) — BROWSER_ID_WARDROBE = 1014.

forward OnClothShopsLoaded();
forward OnPlayerToysLoaded(playerid, seq);
forward OnWardrobeOwnedLoaded(playerid, seq);
forward OnWardrobeSkinPaid(charId, playerid, ok, extraArg);
forward OnWardrobeToyPaid(charId, playerid, ok, extraArg);
forward OnCefWardrobeUiReady(playerid, browserid);
forward OnCefWardrobeClose(playerid, browserid);
forward OnCefWardrobeBuySkin(playerid, browserid, skinId, const label[]);
forward OnCefWardrobeWearSkin(playerid, browserid, skinId);
forward OnCefWardrobeBuyToy(playerid, browserid, presetId, slot);
forward OnCefWardrobeToggleToy(playerid, browserid, slot);
forward OnCefWardrobeEditToy(playerid, browserid, slot);
forward OnCefWardrobeRemoveToy(playerid, browserid, slot);
forward OnCefWardrobeToggleWeapons(playerid, browserid);

stock Wardrobe_RegisterCustomSkins()
{
    new registered = 0;
    for (new i = 0; i < LIFE_CUSTOM_SKIN_COUNT; i++)
    {
        // open.mp may have already loaded the skin from models/artconfig.txt.
        if (IsValidCustomModel(gCustomSkins[i][csNewId])
            || AddCharModel(gCustomSkins[i][csBaseId], gCustomSkins[i][csNewId], gCustomSkins[i][csDff], gCustomSkins[i][csTxd]))
        {
            registered++;
        }
    }
    printf("[LIFESTYLE] Mendaftarkan %d/%d Custom Skin 0.3.DL (ID 20001..20016).", registered, LIFE_CUSTOM_SKIN_COUNT);
}

stock Wardrobe_InitHandles()
{
    gClothShopCount = 0;
    for (new i = 0; i < LIFE_MAX_CLOTH_SHOPS; i++)
    {
        gClothShops[i][csActive] = false;
        gClothShops[i][csLbl] = STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID;
        gClothShops[i][csPickup] = STREAMER_TAG_PICKUP:INVALID_STREAMER_ID;
        gClothShops[i][csIcon] = STREAMER_TAG_MAP_ICON:INVALID_STREAMER_ID;
    }
}

stock Wardrobe_DestroyAll()
{
    for (new i = 0; i < LIFE_MAX_CLOTH_SHOPS; i++)
    {
        if (gClothShops[i][csLbl] != STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID)
        {
            DestroyDynamic3DTextLabel(gClothShops[i][csLbl]);
            gClothShops[i][csLbl] = STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID;
        }
        if (gClothShops[i][csPickup] != STREAMER_TAG_PICKUP:INVALID_STREAMER_ID)
        {
            DestroyDynamicPickup(gClothShops[i][csPickup]);
            gClothShops[i][csPickup] = STREAMER_TAG_PICKUP:INVALID_STREAMER_ID;
        }
        if (gClothShops[i][csIcon] != STREAMER_TAG_MAP_ICON:INVALID_STREAMER_ID)
        {
            DestroyDynamicMapIcon(gClothShops[i][csIcon]);
            gClothShops[i][csIcon] = STREAMER_TAG_MAP_ICON:INVALID_STREAMER_ID;
        }
        gClothShops[i][csActive] = false;
    }
    gClothShopCount = 0;
}

stock Wardrobe_LoadShopsFromDb()
{
    if (!Db_IsConnected()) return;
    mysql_tquery(gDbHandle,
        "SELECT id, shop_type, label, pos_x, pos_y, pos_z, interior, virtual_world FROM clothing_shops WHERE active=1 ORDER BY id ASC",
        "OnClothShopsLoaded", "");
}

public OnClothShopsLoaded()
{
    new rows = cache_num_rows();
    gClothShopCount = 0;
    for (new r = 0; r < rows && gClothShopCount < LIFE_MAX_CLOTH_SHOPS; r++)
    {
        new idx = gClothShopCount++;
        gClothShops[idx][csActive] = true;
        cache_get_value_name_int(r, "id", gClothShops[idx][csId]);
        cache_get_value_name_int(r, "shop_type", gClothShops[idx][csType]);
        cache_get_value_name(r, "label", gClothShops[idx][csLabel], 65);
        cache_get_value_name_float(r, "pos_x", gClothShops[idx][csX]);
        cache_get_value_name_float(r, "pos_y", gClothShops[idx][csY]);
        cache_get_value_name_float(r, "pos_z", gClothShops[idx][csZ]);
        cache_get_value_name_int(r, "interior", gClothShops[idx][csInt]);
        cache_get_value_name_int(r, "virtual_world", gClothShops[idx][csVw]);

        new lbl[160];
        if (gClothShops[idx][csType] == 2)
        {
            format(lbl, sizeof(lbl), "{F5C842}[TOKO AKSESORIS & FASHION]\n{FFFFFF}%s", gClothShops[idx][csLabel]);
        }
        else
        {
            format(lbl, sizeof(lbl), "{F5C842}[TOKO BAJU & WARDROBE 0.3.DL]\n{FFFFFF}%s", gClothShops[idx][csLabel]);
        }
        gClothShops[idx][csLbl] = CreateDynamic3DTextLabel(
            lbl, 0xFFFFFFFF, gClothShops[idx][csX], gClothShops[idx][csY], gClothShops[idx][csZ] + 0.5, 14.0,
            INVALID_PLAYER_ID, INVALID_VEHICLE_ID, 1, gClothShops[idx][csVw], gClothShops[idx][csInt]
        );
        gClothShops[idx][csPickup] = CreateDynamicPickup(1275, 1, gClothShops[idx][csX], gClothShops[idx][csY], gClothShops[idx][csZ], gClothShops[idx][csVw], gClothShops[idx][csInt]);
        if (gClothShops[idx][csInt] == 0 && gClothShops[idx][csVw] == 0)
        {
            gClothShops[idx][csIcon] = CreateDynamicMapIcon(gClothShops[idx][csX], gClothShops[idx][csY], gClothShops[idx][csZ], 45, 0, 0, 0, -1, 200.0, MAPICON_LOCAL);
        }
    }
    printf("[LIFESTYLE] Memuat %d titik Toko Baju & Toko Aksesoris.", gClothShopCount);
    return 1;
}

stock bool:Wardrobe_IsValidSkin(skinId)
{
    if (skinId >= 1 && skinId <= 299 && skinId != 74) return true;
    for (new i = 0; i < LIFE_CUSTOM_SKIN_COUNT; i++)
    {
        if (skinId == gCustomSkins[i][csNewId]) return true;
    }
    return false;
}

stock bool:Wardrobe_IsNearAnyShop(playerid)
{
    new pInt = GetPlayerInterior(playerid), pVw = GetPlayerVirtualWorld(playerid);
    for (new i = 0; i < gClothShopCount; i++)
    {
        if (!gClothShops[i][csActive]) continue;
        if (gClothShops[i][csInt] != pInt || gClothShops[i][csVw] != pVw) continue;
        if (IsPlayerInRangeOfPoint(playerid, 4.5, gClothShops[i][csX], gClothShops[i][csY], gClothShops[i][csZ]))
        {
            return true;
        }
    }
    return false;
}

// =========================================================================
// Toys / Aksesoris Badan (Slot 0..3) + Weapon Holster (Slot 4..8)
// =========================================================================
stock Wardrobe_ResetPlayerToys(playerid)
{
    for (new s = 0; s < LIFE_MAX_TOY_SLOTS; s++)
    {
        gPlayerToys[playerid][s][ptModel] = 0;
        gPlayerToys[playerid][s][ptBone] = 2;
        gPlayerToys[playerid][s][ptAttached] = false;
        gPlayerToys[playerid][s][ptX] = 0.0;
        gPlayerToys[playerid][s][ptY] = 0.0;
        gPlayerToys[playerid][s][ptZ] = 0.0;
        gPlayerToys[playerid][s][ptRx] = 0.0;
        gPlayerToys[playerid][s][ptRy] = 0.0;
        gPlayerToys[playerid][s][ptRz] = 0.0;
        gPlayerToys[playerid][s][ptSx] = 1.0;
        gPlayerToys[playerid][s][ptSy] = 1.0;
        gPlayerToys[playerid][s][ptSz] = 1.0;
        gPlayerToys[playerid][s][ptLabel][0] = '\0';
    }
}

stock Wardrobe_ApplyPlayerToys(playerid, mask = -1)
{
    if (!IsPlayerConnected(playerid) || !gPlayer[playerid][pSpawned]) return;
    for (new s = 0; s < LIFE_MAX_TOY_SLOTS; s++)
    {
        if (gPlayerToys[playerid][s][ptModel] > 0 && (mask == -1 ? gPlayerToys[playerid][s][ptAttached] : ((mask & (1 << s)) != 0)))
        {
            SetPlayerAttachedObject(playerid, s,
                gPlayerToys[playerid][s][ptModel], gPlayerToys[playerid][s][ptBone],
                gPlayerToys[playerid][s][ptX], gPlayerToys[playerid][s][ptY], gPlayerToys[playerid][s][ptZ],
                gPlayerToys[playerid][s][ptRx], gPlayerToys[playerid][s][ptRy], gPlayerToys[playerid][s][ptRz],
                gPlayerToys[playerid][s][ptSx], gPlayerToys[playerid][s][ptSy], gPlayerToys[playerid][s][ptSz]);
        }
        else if (IsPlayerAttachedObjectSlotUsed(playerid, s))
        {
            RemovePlayerAttachedObject(playerid, s);
        }
    }
}

stock Wardrobe_LoadPlayerToys(playerid)
{
    if (!Db_IsConnected() || gPlayer[playerid][pCharId] <= 0) return;
    new q[256];
    mysql_format(gDbHandle, q, sizeof(q),
        "SELECT slot, model_id, bone, attached, pos_x, pos_y, pos_z, rot_x, rot_y, rot_z, scale_x, scale_y, scale_z, label " \
        "FROM character_toys WHERE char_id=%d ORDER BY slot ASC",
        gPlayer[playerid][pCharId]);
    mysql_tquery(gDbHandle, q, "OnPlayerToysLoaded", "ii", playerid, gLifePlayer[playerid][lpSessionSeq]);
}

public OnPlayerToysLoaded(playerid, seq)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS || !IsPlayerConnected(playerid) || gLifePlayer[playerid][lpSessionSeq] != seq) return 1;
    Wardrobe_ResetPlayerToys(playerid);
    new rows = cache_num_rows();
    for (new r = 0; r < rows; r++)
    {
        new s = -1, att = 0;
        cache_get_value_name_int(r, "slot", s);
        if (s < 0 || s >= LIFE_MAX_TOY_SLOTS) continue;
        cache_get_value_name_int(r, "model_id", gPlayerToys[playerid][s][ptModel]);
        cache_get_value_name_int(r, "bone", gPlayerToys[playerid][s][ptBone]);
        cache_get_value_name_int(r, "attached", att);
        gPlayerToys[playerid][s][ptAttached] = (att != 0);
        cache_get_value_name_float(r, "pos_x", gPlayerToys[playerid][s][ptX]);
        cache_get_value_name_float(r, "pos_y", gPlayerToys[playerid][s][ptY]);
        cache_get_value_name_float(r, "pos_z", gPlayerToys[playerid][s][ptZ]);
        cache_get_value_name_float(r, "rot_x", gPlayerToys[playerid][s][ptRx]);
        cache_get_value_name_float(r, "rot_y", gPlayerToys[playerid][s][ptRy]);
        cache_get_value_name_float(r, "rot_z", gPlayerToys[playerid][s][ptRz]);
        cache_get_value_name_float(r, "scale_x", gPlayerToys[playerid][s][ptSx]);
        cache_get_value_name_float(r, "scale_y", gPlayerToys[playerid][s][ptSy]);
        cache_get_value_name_float(r, "scale_z", gPlayerToys[playerid][s][ptSz]);
        cache_get_value_name(r, "label", gPlayerToys[playerid][s][ptLabel], 49);
    }
    Wardrobe_ApplyPlayerToys(playerid);
    return 1;
}

stock Wardrobe_SaveToySlot(playerid, slot)
{
    if (!Db_IsConnected() || gPlayer[playerid][pCharId] <= 0 || slot < 0 || slot >= LIFE_MAX_TOY_SLOTS) return;
    static q[768];
    mysql_format(gDbHandle, q, sizeof(q),
        "INSERT INTO character_toys (char_id, slot, model_id, bone, attached, pos_x, pos_y, pos_z, rot_x, rot_y, rot_z, scale_x, scale_y, scale_z, label) " \
        "VALUES (%d, %d, %d, %d, %d, %f, %f, %f, %f, %f, %f, %f, %f, %f, '%e') " \
        "ON DUPLICATE KEY UPDATE model_id=VALUES(model_id), bone=VALUES(bone), attached=VALUES(attached), " \
        "pos_x=VALUES(pos_x), pos_y=VALUES(pos_y), pos_z=VALUES(pos_z), rot_x=VALUES(rot_x), rot_y=VALUES(rot_y), rot_z=VALUES(rot_z), " \
        "scale_x=VALUES(scale_x), scale_y=VALUES(scale_y), scale_z=VALUES(scale_z), label=VALUES(label)",
        gPlayer[playerid][pCharId], slot,
        gPlayerToys[playerid][slot][ptModel], gPlayerToys[playerid][slot][ptBone],
        gPlayerToys[playerid][slot][ptAttached] ? 1 : 0,
        gPlayerToys[playerid][slot][ptX], gPlayerToys[playerid][slot][ptY], gPlayerToys[playerid][slot][ptZ],
        gPlayerToys[playerid][slot][ptRx], gPlayerToys[playerid][slot][ptRy], gPlayerToys[playerid][slot][ptRz],
        gPlayerToys[playerid][slot][ptSx], gPlayerToys[playerid][slot][ptSy], gPlayerToys[playerid][slot][ptSz],
        gPlayerToys[playerid][slot][ptLabel]);
    mysql_tquery(gDbHandle, q);
}

stock Wardrobe_OnEditAttachedObject(playerid, response, index, modelid, boneid, Float:fOffsetX, Float:fOffsetY, Float:fOffsetZ, Float:fRotX, Float:fRotY, Float:fRotZ, Float:fScaleX, Float:fScaleY, Float:fScaleZ)
{
    #pragma unused modelid, boneid
    if (index < 0 || index >= LIFE_MAX_TOY_SLOTS) return;
    gLifePlayer[playerid][lpEditToySlot] = -1;
    if (response == 1)
    {
        gPlayerToys[playerid][index][ptX] = fOffsetX;
        gPlayerToys[playerid][index][ptY] = fOffsetY;
        gPlayerToys[playerid][index][ptZ] = fOffsetZ;
        gPlayerToys[playerid][index][ptRx] = fRotX;
        gPlayerToys[playerid][index][ptRy] = fRotY;
        gPlayerToys[playerid][index][ptRz] = fRotZ;
        gPlayerToys[playerid][index][ptSx] = fScaleX;
        gPlayerToys[playerid][index][ptSy] = fScaleY;
        gPlayerToys[playerid][index][ptSz] = fScaleZ;
        gPlayerToys[playerid][index][ptAttached] = true;
        Wardrobe_ApplyPlayerToys(playerid);
        Wardrobe_SaveToySlot(playerid, index);
        Hud_Notify(playerid, "success", "Aksesoris Disimpan", "Posisi, rotasi, dan ukuran aksesoris telah disimpan permanen!", 4000);
    }
    else
    {
        Wardrobe_ApplyPlayerToys(playerid);
        Hud_Notify(playerid, "info", "Edit Dibatalkan", "Posisi aksesoris dikembalikan ke setelan sebelumnya.", 3500);
    }
}

stock Wardrobe_ToggleHelmet(playerid)
{
    gLifePlayer[playerid][lpHelmetOn] = !gLifePlayer[playerid][lpHelmetOn];
    if (gLifePlayer[playerid][lpHelmetOn])
    {
        SetPlayerAttachedObject(playerid, 9, 18645, 2, 0.07, 0.01, 0.0, 0.0, 0.0, 0.0, 1.0, 1.0, 1.0);
        Hud_Notify(playerid, "success", "Helm Dipasang", "Helm pengaman terpasang di kepala Anda.", 3500);
    }
    else
    {
        if (IsPlayerAttachedObjectSlotUsed(playerid, 9)) RemovePlayerAttachedObject(playerid, 9);
        Hud_Notify(playerid, "info", "Helm Dilepas", "Helm pengaman telah dilepas.", 3200);
    }
}

static stock Wardrobe_GetWeaponModel(WEAPON:wid)
{
    switch (_:wid)
    {
        case 22..29: return 324 + _:wid;
        case 30: return 355;
        case 31: return 356;
        case 32: return 372;
        case 33..34: return 324 + _:wid;
    }
    return 0;
}

stock Wardrobe_SyncWeaponAttachments(playerid, bool:force = false)
{
    if (!IsPlayerConnected(playerid) || !gPlayer[playerid][pLoggedIn] || !gPlayer[playerid][pSpawned]) return;
    new WEAPON:held = GetPlayerWeapon(playerid);
    if (!force && held == gLifePlayer[playerid][lpLastHeldWeapon]) return;
    gLifePlayer[playerid][lpLastHeldWeapon] = held;

    // Bersihkan slot senjata 4..8 terlebih dahulu
    for (new s = 4; s <= 8; s++)
    {
        if (IsPlayerAttachedObjectSlotUsed(playerid, s)) RemovePlayerAttachedObject(playerid, s);
    }
    if (gPlayer[playerid][pHideWeapons] || gPlayer[playerid][pKnockedDown]) return;

    for (new ws = 2; ws <= 6; ws++)
    {
        new WEAPON:w = WEAPON_FIST, ammo = 0;
        GetPlayerWeaponData(playerid, WEAPON_SLOT:ws, w, ammo);
        if (w == WEAPON_FIST || ammo <= 0 || w == held) continue;
        new model = Wardrobe_GetWeaponModel(w);
        if (model <= 0) continue;
        new attachSlot = ws + 2; // ws 2..6 -> slot 4..8
        if (ws == 2) // Handgun di pinggang kanan
        {
            SetPlayerAttachedObject(playerid, attachSlot, model, 8, 0.0, -0.04, 0.14, 0.0, 90.0, 0.0, 1.0, 1.0, 1.0);
        }
        else // Senjata laras panjang di punggung
        {
            SetPlayerAttachedObject(playerid, attachSlot, model, 1, -0.116, -0.16, 0.088, 0.0, 44.5, 0.0, 1.0, 1.0, 1.0);
        }
    }
}

// =========================================================================
// Wardrobe & Fashion CEF (BROWSER_ID_WARDROBE = 1014)
// =========================================================================
stock bool:Wardrobe_OpenUi(playerid)
{
    if (!gPlayer[playerid][pLoggedIn] || !gPlayer[playerid][pCefReady] || gPlayer[playerid][pKnockedDown]) return false;
    Lifestyle_CloseCompetingModals(playerid, BROWSER_ID_WARDROBE);
    if (gPlayer[playerid][pWardrobeOpen])
    {
        Wardrobe_SendUiState(playerid);
        return true;
    }
    return (CefBridge_OpenWardrobe(playerid) != 0);
}

stock Wardrobe_SendFeedback(playerid, bool:ok, const msg[])
{
    if (gPlayer[playerid][pWardrobeOpen])
    {
        CEF_EmitEvent(playerid, BROWSER_ID_WARDROBE, "wardrobe:feedback", CEF_BOOL(ok), CEF_STR(msg));
    }
    else
    {
        Hud_Notify(playerid, ok ? "success" : "warning", "Wardrobe & Fashion", msg, 4000);
    }
}

#include "character/studio.inc"

stock Wardrobe_SendUiState(playerid)
{
    if (!IsPlayerConnected(playerid) || !gPlayer[playerid][pWardrobeOpen] || !Db_IsConnected() || gPlayer[playerid][pCharId] <= 0) return;
    new q[192];
    mysql_format(gDbHandle, q, sizeof(q),
        "SELECT skin_id, label FROM character_wardrobe WHERE char_id=%d ORDER BY id DESC LIMIT 18",
        gPlayer[playerid][pCharId]);
    mysql_tquery(gDbHandle, q, "OnWardrobeOwnedLoaded", "ii", playerid, gLifePlayer[playerid][lpSessionSeq]);
}

public OnWardrobeOwnedLoaded(playerid, seq)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS || !IsPlayerConnected(playerid)
        || gLifePlayer[playerid][lpSessionSeq] != seq || !gPlayer[playerid][pWardrobeOpen]) return 1;

    for (new i; i < 18; i++) Studio[playerid][stOwned][i] = 0;
    static ownedJson[2304];
    ownedJson[0] = '\0';
    strcat(ownedJson, "[", sizeof(ownedJson));
    new rows = cache_num_rows();
    new row[144], lbl[49], escLbl[100];
    for (new r = 0; r < rows && r < 18; r++)
    {
        new sid = 0;
        cache_get_value_name_int(r, "skin_id", sid);
        Studio[playerid][stOwned][r] = sid;
        cache_get_value_name(r, "label", lbl, sizeof(lbl));
        Lifestyle_EscapeJson(lbl, escLbl, sizeof(escLbl));
        format(row, sizeof(row), "%s{\"skinId\":%d,\"label\":\"%s\"}", r > 0 ? "," : "", sid, escLbl);
        if (strlen(ownedJson) + strlen(row) + 4 >= sizeof(ownedJson)) break;
        strcat(ownedJson, row, sizeof(ownedJson));
    }
    strcat(ownedJson, "]", sizeof(ownedJson));

    static toysJson[640];
    toysJson[0] = '\0';
    strcat(toysJson, "[", sizeof(toysJson));
    for (new s = 0; s < LIFE_MAX_TOY_SLOTS; s++)
    {
        Lifestyle_EscapeJson(gPlayerToys[playerid][s][ptLabel], escLbl, sizeof(escLbl));
        format(row, sizeof(row), "%s{\"slot\":%d,\"model\":%d,\"attached\":%s,\"label\":\"%s\"}",
            s > 0 ? "," : "", s, gPlayerToys[playerid][s][ptModel],
            gPlayerToys[playerid][s][ptAttached] ? "true" : "false", escLbl);
        strcat(toysJson, row, sizeof(toysJson));
    }
    strcat(toysJson, "]", sizeof(toysJson));

    static payload[3600];
    format(payload, sizeof(payload),
        "{\"currentSkin\":%d,\"cash\":%d,\"nearShop\":%s,\"hideWeapons\":%s,\"helmetOn\":%s," \
        "\"skinPrice\":%d,\"toyPrice\":%d,\"ownedSkins\":%s,\"toys\":%s}",
        gPlayer[playerid][pSkin], gPlayer[playerid][pCash],
        Wardrobe_IsNearAnyShop(playerid) ? "true" : "false",
        gPlayer[playerid][pHideWeapons] ? "true" : "false",
        gLifePlayer[playerid][lpHelmetOn] ? "true" : "false",
        LIFE_SKIN_PRICE, LIFE_TOY_PRICE,
        ownedJson, toysJson);
    CEF_EmitEvent(playerid, BROWSER_ID_WARDROBE, "wardrobe:state", CEF_STR(payload));
    return 1;
}

public OnCefWardrobeUiReady(playerid, browserid)
{
    if (browserid != BROWSER_ID_WARDROBE || !gPlayer[playerid][pLoggedIn] || !gPlayer[playerid][pWardrobeOpen]) return 1;
    Wardrobe_SendUiState(playerid);
    return 1;
}

public OnCefWardrobeClose(playerid, browserid)
{
    if (browserid != BROWSER_ID_WARDROBE) return 1;
    CefBridge_CloseWardrobe(playerid);
    return 1;
}

public OnCefWardrobeBuySkin(playerid, browserid, skinId, const label[])
{
    if (!gPlayer[playerid][pWardrobeOpen] || Studio[playerid][stOpen] || Studio[playerid][stPending]) return 1;
    if (browserid != BROWSER_ID_WARDROBE || !gPlayer[playerid][pLoggedIn] || !gPlayer[playerid][pWardrobeOpen]) return 1;
    if (!Wardrobe_IsValidSkin(skinId) || !Ped_Civilian(skinId) || Ped_Resolve(playerid, skinId) != skinId || Studio_Owns(playerid,skinId))
    {
        Wardrobe_SendFeedback(playerid, false, "ID Skin tidak valid (1..299 atau skin kustom aktif).");
        return 1;
    }
    if (!Wardrobe_IsNearAnyShop(playerid))
    {
        Wardrobe_SendFeedback(playerid, false, "Pembelian skin baru harus dilakukan di salah satu Toko Baju (/gotobaju).");
        return 1;
    }
    if (gLifePlayer[playerid][lpTxBusy] || Inv_IsTxBusy(playerid))
    {
        Wardrobe_SendFeedback(playerid, false, "Tunggu transaksi sebelumnya selesai.");
        return 1;
    }
    if (gPlayer[playerid][pCash] < LIFE_SKIN_PRICE)
    {
        Wardrobe_SendFeedback(playerid, false, "Uang tunai Anda tidak cukup ($150 dibutuhkan).");
        return 1;
    }

    gLifePlayer[playerid][lpTxBusy] = true;
    gLifePlayer[playerid][lpPendInt1] = skinId;
    #pragma unused label
    format(gLifePlayer[playerid][lpPendStr], 48, "Skin #%d", skinId);

    if (!Econ_Charge(playerid, ECON_WALLET_CASH, LIFE_SKIN_PRICE, "buy_skin", "Toko Baju EVOSTATE", gLifePlayer[playerid][lpPendStr], "OnWardrobeSkinPaid", gLifePlayer[playerid][lpSessionSeq]))
    {
        gLifePlayer[playerid][lpTxBusy] = false;
        Wardrobe_SendFeedback(playerid, false, "Gagal memulai transaksi pembelian pakaian.");
    }
    return 1;
}

public OnWardrobeSkinPaid(charId, playerid, ok, extraArg)
{
    #pragma unused charId
    if (playerid == INVALID_PLAYER_ID || !IsPlayerConnected(playerid) || gLifePlayer[playerid][lpSessionSeq] != extraArg) return 1;
    gLifePlayer[playerid][lpTxBusy] = false;
    if (ok != 1)
    {
        Wardrobe_SendFeedback(playerid, false, "Pembelian skin gagal: saldo tunai tidak mencukupi.");
        return 1;
    }
    new skinId = gLifePlayer[playerid][lpPendInt1];
    gPlayer[playerid][pSkin] = skinId;
    if (!gFactionPlayer[playerid][fpDuty])
    {
        SetPlayerSkin(playerid, Ped_Resolve(playerid, skinId));
    }
    if (Db_IsConnected() && gPlayer[playerid][pCharId] > 0)
    {
        new q[256];
        mysql_format(gDbHandle, q, sizeof(q), "UPDATE characters SET skin=%d WHERE id=%d", skinId, gPlayer[playerid][pCharId]);
        mysql_tquery(gDbHandle, q);
        mysql_format(gDbHandle, q, sizeof(q),
            "INSERT INTO character_wardrobe (char_id, skin_id, label) VALUES (%d, %d, '%e') ON DUPLICATE KEY UPDATE label=VALUES(label)",
            gPlayer[playerid][pCharId], skinId, gLifePlayer[playerid][lpPendStr]);
        mysql_tquery(gDbHandle, q);
    }
    new msg[128];
    format(msg, sizeof(msg), "Skin #%d (%s) berhasil dibeli ($150), dipakai, dan disimpan di Lemari Baju!", skinId, gLifePlayer[playerid][lpPendStr]);
    Wardrobe_SendFeedback(playerid, true, msg);
    Wardrobe_SendUiState(playerid);
    return 1;
}

public OnCefWardrobeWearSkin(playerid, browserid, skinId)
{
    if (!gPlayer[playerid][pWardrobeOpen] || Studio[playerid][stOpen] || Studio[playerid][stPending]) return 1;
    if (browserid != BROWSER_ID_WARDROBE || !gPlayer[playerid][pLoggedIn] || !gPlayer[playerid][pWardrobeOpen]) return 1;
    new now = GetTickCount();
    if (Studio[playerid][stLast] && now - Studio[playerid][stLast] < 350) return 1;
    Studio[playerid][stLast] = now;
    if (!Studio_Owns(playerid,skinId))
    {
        Wardrobe_SendFeedback(playerid, false, "ID Skin tidak valid.");
        return 1;
    }
    gPlayer[playerid][pSkin] = skinId;
    if (!gFactionPlayer[playerid][fpDuty]) SetPlayerSkin(playerid, Ped_Resolve(playerid, skinId));
    if (Db_IsConnected() && gPlayer[playerid][pCharId] > 0)
    {
        new q[160];
        mysql_format(gDbHandle, q, sizeof(q), "UPDATE characters SET skin=%d WHERE id=%d", skinId, gPlayer[playerid][pCharId]);
        mysql_tquery(gDbHandle, q);
    }
    new msg[96];
    format(msg, sizeof(msg), "Pakaian diganti ke Skin #%d (Gratis dari Lemari Baju).", skinId);
    Wardrobe_SendFeedback(playerid, true, msg);
    Wardrobe_SendUiState(playerid);
    return 1;
}

public OnCefWardrobeBuyToy(playerid, browserid, presetId, slot)
{
    if (!gPlayer[playerid][pWardrobeOpen] || Studio[playerid][stOpen] || Studio[playerid][stPending]) return 1;
    if (browserid != BROWSER_ID_WARDROBE || !gPlayer[playerid][pLoggedIn] || !gPlayer[playerid][pWardrobeOpen]) return 1;
    if (presetId == 4)
    {
        Wardrobe_SendFeedback(playerid,false,"Aksesori khusus petugas.");
        return 1;
    }
    if (slot < 0 || slot >= LIFE_MAX_TOY_SLOTS)
    {
        Wardrobe_SendFeedback(playerid, false, "Pilih slot aksesoris 1 hingga 4.");
        return 1;
    }
    new pIdx = -1;
    for (new i = 0; i < LIFE_TOY_PRESET_COUNT; i++)
    {
        if (gToyPresets[i][tpId] == presetId) { pIdx = i; break; }
    }
    if (pIdx == -1)
    {
        Wardrobe_SendFeedback(playerid, false, "Aksesoris tidak ditemukan di katalog.");
        return 1;
    }
    if (gLifePlayer[playerid][lpTxBusy] || Inv_IsTxBusy(playerid))
    {
        Wardrobe_SendFeedback(playerid, false, "Tunggu transaksi sebelumnya selesai.");
        return 1;
    }
    if (gPlayer[playerid][pCash] < LIFE_TOY_PRICE)
    {
        Wardrobe_SendFeedback(playerid, false, "Uang tunai Anda kurang ($250 dibutuhkan).");
        return 1;
    }

    gLifePlayer[playerid][lpTxBusy] = true;
    gLifePlayer[playerid][lpPendInt1] = pIdx;
    gLifePlayer[playerid][lpPendInt2] = slot;
    if (!Econ_Charge(playerid, ECON_WALLET_CASH, LIFE_TOY_PRICE, "buy_toy", "Toko Fashion Kota", gToyPresets[pIdx][tpLabel], "OnWardrobeToyPaid", gLifePlayer[playerid][lpSessionSeq]))
    {
        gLifePlayer[playerid][lpTxBusy] = false;
        Wardrobe_SendFeedback(playerid, false, "Gagal memulai transaksi aksesoris.");
    }
    return 1;
}

public OnWardrobeToyPaid(charId, playerid, ok, extraArg)
{
    #pragma unused charId
    if (playerid == INVALID_PLAYER_ID || !IsPlayerConnected(playerid) || gLifePlayer[playerid][lpSessionSeq] != extraArg) return 1;
    gLifePlayer[playerid][lpTxBusy] = false;
    if (ok != 1)
    {
        Wardrobe_SendFeedback(playerid, false, "Pembelian aksesoris gagal: saldo tunai tidak mencukupi.");
        return 1;
    }
    new pIdx = gLifePlayer[playerid][lpPendInt1];
    new s = gLifePlayer[playerid][lpPendInt2];
    if (pIdx >= 0 && pIdx < LIFE_TOY_PRESET_COUNT && s >= 0 && s < LIFE_MAX_TOY_SLOTS)
    {
        gPlayerToys[playerid][s][ptModel] = gToyPresets[pIdx][tpModel];
        gPlayerToys[playerid][s][ptBone] = gToyPresets[pIdx][tpBone];
        gPlayerToys[playerid][s][ptAttached] = true;
        gPlayerToys[playerid][s][ptX] = gToyPresets[pIdx][tpX];
        gPlayerToys[playerid][s][ptY] = gToyPresets[pIdx][tpY];
        gPlayerToys[playerid][s][ptZ] = gToyPresets[pIdx][tpZ];
        gPlayerToys[playerid][s][ptRx] = gToyPresets[pIdx][tpRx];
        gPlayerToys[playerid][s][ptRy] = gToyPresets[pIdx][tpRy];
        gPlayerToys[playerid][s][ptRz] = gToyPresets[pIdx][tpRz];
        gPlayerToys[playerid][s][ptSx] = gToyPresets[pIdx][tpSx];
        gPlayerToys[playerid][s][ptSy] = gToyPresets[pIdx][tpSy];
        gPlayerToys[playerid][s][ptSz] = gToyPresets[pIdx][tpSz];
        format(gPlayerToys[playerid][s][ptLabel], 49, "%s", gToyPresets[pIdx][tpLabel]);
        Wardrobe_ApplyPlayerToys(playerid);
        Wardrobe_SaveToySlot(playerid, s);
        new msg[128];
        format(msg, sizeof(msg), "%s dipasang di Slot #%d! Klik 'Edit Posisi' bila ingin menyesuaikan letak.", gToyPresets[pIdx][tpLabel], s + 1);
        Wardrobe_SendFeedback(playerid, true, msg);
        Wardrobe_SendUiState(playerid);
    }
    return 1;
}

public OnCefWardrobeToggleToy(playerid, browserid, slot)
{
    if (!gPlayer[playerid][pWardrobeOpen] || Studio[playerid][stOpen] || Studio[playerid][stPending]) return 1;
    if (browserid != BROWSER_ID_WARDROBE || !gPlayer[playerid][pLoggedIn] || slot < 0 || slot >= LIFE_MAX_TOY_SLOTS) return 1;
    if (gPlayerToys[playerid][slot][ptModel] <= 0)
    {
        Wardrobe_SendFeedback(playerid, false, "Slot aksesoris ini masih kosong.");
        return 1;
    }
    gPlayerToys[playerid][slot][ptAttached] = !gPlayerToys[playerid][slot][ptAttached];
    Wardrobe_ApplyPlayerToys(playerid);
    Wardrobe_SaveToySlot(playerid, slot);
    Wardrobe_SendFeedback(playerid, true, gPlayerToys[playerid][slot][ptAttached] ? "Aksesoris dipasang." : "Aksesoris disembunyikan sementara.");
    Wardrobe_SendUiState(playerid);
    return 1;
}

public OnCefWardrobeEditToy(playerid, browserid, slot)
{
    if (!gPlayer[playerid][pWardrobeOpen] || Studio[playerid][stOpen] || Studio[playerid][stPending]) return 1;
    if (browserid != BROWSER_ID_WARDROBE || !gPlayer[playerid][pLoggedIn] || slot < 0 || slot >= LIFE_MAX_TOY_SLOTS) return 1;
    if (gPlayerToys[playerid][slot][ptModel] <= 0)
    {
        Wardrobe_SendFeedback(playerid, false, "Slot aksesoris kosong; beli aksesoris terlebih dahulu.");
        return 1;
    }
    gPlayerToys[playerid][slot][ptAttached] = true;
    Wardrobe_ApplyPlayerToys(playerid);
    CefBridge_CloseWardrobe(playerid);
    gLifePlayer[playerid][lpEditToySlot] = slot;
    EditAttachedObject(playerid, slot);
    Hud_Notify(playerid, "info", "Edit Aksesoris", "Geser panah 3D untuk atur posisi/rotasi/skala, lalu klik ikon Simpan (disket).", 5500);
    return 1;
}

public OnCefWardrobeRemoveToy(playerid, browserid, slot)
{
    if (!gPlayer[playerid][pWardrobeOpen] || Studio[playerid][stOpen] || Studio[playerid][stPending]) return 1;
    if (browserid != BROWSER_ID_WARDROBE || !gPlayer[playerid][pLoggedIn] || slot < 0 || slot >= LIFE_MAX_TOY_SLOTS) return 1;
    gPlayerToys[playerid][slot][ptModel] = 0;
    gPlayerToys[playerid][slot][ptAttached] = false;
    gPlayerToys[playerid][slot][ptLabel][0] = '\0';
    Wardrobe_ApplyPlayerToys(playerid);
    Wardrobe_SaveToySlot(playerid, slot);
    Wardrobe_SendFeedback(playerid, true, "Slot aksesoris dikosongkan.");
    Wardrobe_SendUiState(playerid);
    return 1;
}

public OnCefWardrobeToggleWeapons(playerid, browserid)
{
    if (!gPlayer[playerid][pWardrobeOpen] || Studio[playerid][stOpen] || Studio[playerid][stPending]) return 1;
    if (browserid != BROWSER_ID_WARDROBE || !gPlayer[playerid][pLoggedIn]) return 1;
    gPlayer[playerid][pHideWeapons] = !gPlayer[playerid][pHideWeapons];
    if (Db_IsConnected() && gPlayer[playerid][pCharId] > 0)
    {
        new q[160];
        mysql_format(gDbHandle, q, sizeof(q), "UPDATE characters SET hide_weapons=%d WHERE id=%d",
            gPlayer[playerid][pHideWeapons] ? 1 : 0, gPlayer[playerid][pCharId]);
        mysql_tquery(gDbHandle, q);
    }
    Wardrobe_SyncWeaponAttachments(playerid, true);
    Wardrobe_SendFeedback(playerid, true, gPlayer[playerid][pHideWeapons] ? "Visual senjata di punggung/pinggang disembunyikan." : "Visual senjata di punggung/pinggang diaktifkan.");
    Wardrobe_SendUiState(playerid);
    return 1;
}

CMD:baju(playerid, const params[])
{
    #pragma unused params
    if (!gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pKnockedDown]) return 1;
    Wardrobe_OpenUi(playerid);
    return 1;
}
alias:baju("wardrobe", "fashion", "toys")

public bool:Wardrobe_ToggleHotkey(playerid)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS || !IsPlayerConnected(playerid) || !gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pKnockedDown])
    {
        return false;
    }
    if (gPlayer[playerid][pWardrobeOpen])
    {
        CefBridge_CloseWardrobe(playerid);
        return true;
    }
    return Wardrobe_OpenUi(playerid);
}

CMD:helm(playerid, const params[])
{
    #pragma unused params
    if (!gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pKnockedDown]) return 1;
    Wardrobe_ToggleHelmet(playerid);
    return 1;
}

CMD:senjata(playerid, const params[])
{
    #pragma unused params
    if (!gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pKnockedDown]) return 1;
    gPlayer[playerid][pHideWeapons] = !gPlayer[playerid][pHideWeapons];
    if (Db_IsConnected() && gPlayer[playerid][pCharId] > 0)
    {
        new q[160];
        mysql_format(gDbHandle, q, sizeof(q), "UPDATE characters SET hide_weapons=%d WHERE id=%d",
            gPlayer[playerid][pHideWeapons] ? 1 : 0, gPlayer[playerid][pCharId]);
        mysql_tquery(gDbHandle, q);
    }
    Wardrobe_SyncWeaponAttachments(playerid, true);
    Hud_Notify(playerid, "info", "Visual Senjata", gPlayer[playerid][pHideWeapons] ? "Senjata di badan disembunyikan." : "Senjata di badan ditampilkan.", 3800);
    return 1;
}

CMD:gotobaju(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn] || !Admin_HasActionPerm(playerid, ACT_GOTO)) return 1;
    new id = 1;
    sscanf(params, "I(1)", id);
    for (new i = 0; i < gClothShopCount; i++)
    {
        if (gClothShops[i][csActive] && gClothShops[i][csId] == id)
        {
            AdminWorld_SaveBackPos(playerid);
            SetPlayerInterior(playerid, gClothShops[i][csInt]);
            SetPlayerVirtualWorld(playerid, gClothShops[i][csVw]);
            SetPlayerPos(playerid, gClothShops[i][csX], gClothShops[i][csY] + 1.5, gClothShops[i][csZ] + 0.4);
            new msg[96];
            format(msg, sizeof(msg), "Berpindah ke %s (#%d).", gClothShops[i][csLabel], id);
            Hud_Notify(playerid, "success", "Teleport Fashion", msg, 3600);
            return 1;
        }
    }
    Hud_Notify(playerid, "info", "Penggunaan", "/gotobaju [1..6 Toko Baju | 7..9 Toko Aksesoris]", 4000);
    return 1;
}
alias:gotobaju("gotofashion")
