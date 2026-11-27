#if defined _SRC_WORLD_GATES_BUTTONS_INC
    #endinput
#endif
#define _SRC_WORLD_GATES_BUTTONS_INC

// Sistem Gerbang Dinamis (`world_gates` — 5 gerbang) & Tombol Keypad Pintu (`world_buttons` — 21 tombol):
//   - Gerbang: /gate atau tekan H (saat mengemudi) dalam radius 9.0m.
//   - Tombol Keypad: tekan F / ENTER (KEY_SECONDARY_ATTACK) dalam radius 1.8m, atau /tombol.
//   - 0 %s di SQL, 0 mysql_query sinkron, 0 SendClientMessage notifikasi (100% Hud_Notify).

#define WORLD_MAX_GATES             32
#define WORLD_MAX_BUTTONS           64
#define WORLD_GATE_INTERACT_RANGE   9.0
#define WORLD_BTN_INTERACT_RANGE    1.8
#define WORLD_GATE_COOLDOWN_MS      1000
#define WORLD_BTN_SOUND_ID          1083
#define WORLD_GATE_SOUND_ID         1153

enum E_WORLD_GATE
{
    bool:wgActive,
    wgDbId,
    wgLabel[49],
    wgModel,
    wgFactionId,
    wgFamilyId,
    Float:wgSpeed,
    Float:wgCX, Float:wgCY, Float:wgCZ,
    Float:wgCRX, Float:wgCRY, Float:wgCRZ,
    Float:wgOX, Float:wgOY, Float:wgOZ,
    Float:wgORX, Float:wgORY, Float:wgORZ,
    wgInterior,
    wgVw,
    bool:wgIsOpen,
    STREAMER_TAG_OBJECT:wgObjId,
    STREAMER_TAG_3D_TEXT_LABEL:wgLabelId
};

enum E_WORLD_BUTTON
{
    bool:wbActive,
    wbDbId,
    wbFactionId,
    wbFaction2Id,
    wbFamilyId,
    wbDoorModel,
    wbInterior,
    wbVw,
    Float:wbSpeed,
    Float:wbBtnX, Float:wbBtnY, Float:wbBtnZ,
    Float:wbBtnRX, Float:wbBtnRY, Float:wbBtnRZ,
    Float:wbCX, Float:wbCY, Float:wbCZ,
    Float:wbCRX, Float:wbCRY, Float:wbCRZ,
    Float:wbOX, Float:wbOY, Float:wbOZ,
    Float:wbORX, Float:wbORY, Float:wbORZ,
    bool:wbIsOpen,
    STREAMER_TAG_OBJECT:wbBtnObjId,
    STREAMER_TAG_OBJECT:wbDoorObjId,
    STREAMER_TAG_3D_TEXT_LABEL:wbLabelId
};

new gWorldGates[WORLD_MAX_GATES][E_WORLD_GATE];
new gWorldGateCount = 0;

new gWorldButtons[WORLD_MAX_BUTTONS][E_WORLD_BUTTON];
new gWorldButtonCount = 0;

static gPlayerGateBtnCooldown[MAX_PLAYERS];

forward OnWorldGatesLoaded();
forward OnWorldButtonsLoaded();
forward OnWorldButtonSwipeDone(playerid, btnIdx);

stock WorldGatesButtons_InitState()
{
    for (new p = 0; p < MAX_PLAYERS; p++)
    {
        gPlayerGateBtnCooldown[p] = 0;
    }
    for (new i = 0; i < WORLD_MAX_GATES; i++)
    {
        gWorldGates[i][wgActive] = false;
        gWorldGates[i][wgObjId] = STREAMER_TAG_OBJECT:INVALID_STREAMER_ID;
        gWorldGates[i][wgLabelId] = STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID;
    }
    for (new i = 0; i < WORLD_MAX_BUTTONS; i++)
    {
        gWorldButtons[i][wbActive] = false;
        gWorldButtons[i][wbBtnObjId] = STREAMER_TAG_OBJECT:INVALID_STREAMER_ID;
        gWorldButtons[i][wbDoorObjId] = STREAMER_TAG_OBJECT:INVALID_STREAMER_ID;
        gWorldButtons[i][wbLabelId] = STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID;
    }
    gWorldGateCount = 0;
    gWorldButtonCount = 0;
}

stock WorldGatesButtons_DestroyAll()
{
    for (new i = 0; i < WORLD_MAX_GATES; i++)
    {
        if (gWorldGates[i][wgActive])
        {
            if (IsValidDynamicObject(gWorldGates[i][wgObjId])) DestroyDynamicObject(gWorldGates[i][wgObjId]);
            if (IsValidDynamic3DTextLabel(gWorldGates[i][wgLabelId])) DestroyDynamic3DTextLabel(gWorldGates[i][wgLabelId]);
            gWorldGates[i][wgObjId] = STREAMER_TAG_OBJECT:INVALID_STREAMER_ID;
            gWorldGates[i][wgLabelId] = STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID;
            gWorldGates[i][wgActive] = false;
        }
    }
    for (new i = 0; i < WORLD_MAX_BUTTONS; i++)
    {
        if (gWorldButtons[i][wbActive])
        {
            if (IsValidDynamicObject(gWorldButtons[i][wbBtnObjId])) DestroyDynamicObject(gWorldButtons[i][wbBtnObjId]);
            if (IsValidDynamicObject(gWorldButtons[i][wbDoorObjId])) DestroyDynamicObject(gWorldButtons[i][wbDoorObjId]);
            if (IsValidDynamic3DTextLabel(gWorldButtons[i][wbLabelId])) DestroyDynamic3DTextLabel(gWorldButtons[i][wbLabelId]);
            gWorldButtons[i][wbBtnObjId] = STREAMER_TAG_OBJECT:INVALID_STREAMER_ID;
            gWorldButtons[i][wbDoorObjId] = STREAMER_TAG_OBJECT:INVALID_STREAMER_ID;
            gWorldButtons[i][wbLabelId] = STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID;
            gWorldButtons[i][wbActive] = false;
        }
    }
    gWorldGateCount = 0;
    gWorldButtonCount = 0;
}

stock WorldGatesButtons_LoadFromDb()
{
    if (!Db_IsConnected())
    {
        print("[WORLD][GATES] DB belum terhubung; melewati pemuatan world_gates & world_buttons.");
        return 0;
    }
    mysql_tquery(
        gDbHandle,
        "SELECT id, label, model, faction_id, family_id, speed, " \
        "closed_x, closed_y, closed_z, closed_rx, closed_ry, closed_rz, " \
        "open_x, open_y, open_z, open_rx, open_ry, open_rz, interior, virtual_world " \
        "FROM world_gates ORDER BY id ASC",
        "OnWorldGatesLoaded"
    );
    mysql_tquery(
        gDbHandle,
        "SELECT id, faction_id, faction2_id, family_id, door_model, interior, virtual_world, speed, " \
        "btn_x, btn_y, btn_z, btn_rx, btn_ry, btn_rz, " \
        "door_cx, door_cy, door_cz, door_crx, door_cry, door_crz, " \
        "door_ox, door_oy, door_oz, door_orx, door_ory, door_orz " \
        "FROM world_buttons ORDER BY id ASC",
        "OnWorldButtonsLoaded"
    );
    return 1;
}

public OnWorldGatesLoaded()
{
    for (new i = 0; i < WORLD_MAX_GATES; i++)
    {
        if (gWorldGates[i][wgActive])
        {
            if (IsValidDynamicObject(gWorldGates[i][wgObjId])) DestroyDynamicObject(gWorldGates[i][wgObjId]);
            if (IsValidDynamic3DTextLabel(gWorldGates[i][wgLabelId])) DestroyDynamic3DTextLabel(gWorldGates[i][wgLabelId]);
            gWorldGates[i][wgObjId] = STREAMER_TAG_OBJECT:INVALID_STREAMER_ID;
            gWorldGates[i][wgLabelId] = STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID;
            gWorldGates[i][wgActive] = false;
        }
    }

    new rows = cache_num_rows();
    new loaded = 0;
    for (new r = 0; r < rows && loaded < WORLD_MAX_GATES; r++)
    {
        gWorldGates[loaded][wgActive] = true;
        gWorldGates[loaded][wgIsOpen] = false;
        cache_get_value_name_int(r, "id", gWorldGates[loaded][wgDbId]);
        cache_get_value_name(r, "label", gWorldGates[loaded][wgLabel], 49);
        cache_get_value_name_int(r, "model", gWorldGates[loaded][wgModel]);
        cache_get_value_name_int(r, "faction_id", gWorldGates[loaded][wgFactionId]);
        cache_get_value_name_int(r, "family_id", gWorldGates[loaded][wgFamilyId]);
        cache_get_value_name_float(r, "speed", gWorldGates[loaded][wgSpeed]);
        if (gWorldGates[loaded][wgSpeed] <= 0.1) gWorldGates[loaded][wgSpeed] = 2.0;

        cache_get_value_name_float(r, "closed_x", gWorldGates[loaded][wgCX]);
        cache_get_value_name_float(r, "closed_y", gWorldGates[loaded][wgCY]);
        cache_get_value_name_float(r, "closed_z", gWorldGates[loaded][wgCZ]);
        cache_get_value_name_float(r, "closed_rx", gWorldGates[loaded][wgCRX]);
        cache_get_value_name_float(r, "closed_ry", gWorldGates[loaded][wgCRY]);
        cache_get_value_name_float(r, "closed_rz", gWorldGates[loaded][wgCRZ]);
        cache_get_value_name_float(r, "open_x", gWorldGates[loaded][wgOX]);
        cache_get_value_name_float(r, "open_y", gWorldGates[loaded][wgOY]);
        cache_get_value_name_float(r, "open_z", gWorldGates[loaded][wgOZ]);
        cache_get_value_name_float(r, "open_rx", gWorldGates[loaded][wgORX]);
        cache_get_value_name_float(r, "open_ry", gWorldGates[loaded][wgORY]);
        cache_get_value_name_float(r, "open_rz", gWorldGates[loaded][wgORZ]);
        cache_get_value_name_int(r, "interior", gWorldGates[loaded][wgInterior]);
        cache_get_value_name_int(r, "virtual_world", gWorldGates[loaded][wgVw]);

        gWorldGates[loaded][wgObjId] = CreateDynamicObject(
            gWorldGates[loaded][wgModel],
            gWorldGates[loaded][wgCX], gWorldGates[loaded][wgCY], gWorldGates[loaded][wgCZ],
            gWorldGates[loaded][wgCRX], gWorldGates[loaded][wgCRY], gWorldGates[loaded][wgCRZ],
            gWorldGates[loaded][wgVw], gWorldGates[loaded][wgInterior], -1, 120.0, 120.0
        );
        new lbl[112];
        format(lbl, sizeof(lbl), "{F59E0B}%s\n{38BDF8}/gate{CBD5E1} atau {38BDF8}[H]{CBD5E1} Buka/Tutup", gWorldGates[loaded][wgLabel]);
        gWorldGates[loaded][wgLabelId] = CreateDynamic3DTextLabel(
            lbl, 0xF8FAFCFF,
            gWorldGates[loaded][wgCX], gWorldGates[loaded][wgCY], gWorldGates[loaded][wgCZ] + 1.2,
            12.0, INVALID_PLAYER_ID, INVALID_VEHICLE_ID, 1,
            gWorldGates[loaded][wgVw], gWorldGates[loaded][wgInterior]
        );
        loaded++;
    }

    gWorldGateCount = loaded;
    printf("[WORLD][GATES] Memuat %d gerbang dinamis dari MariaDB.", loaded);
    return 1;
}

public OnWorldButtonsLoaded()
{
    for (new i = 0; i < WORLD_MAX_BUTTONS; i++)
    {
        if (gWorldButtons[i][wbActive])
        {
            if (IsValidDynamicObject(gWorldButtons[i][wbBtnObjId])) DestroyDynamicObject(gWorldButtons[i][wbBtnObjId]);
            if (IsValidDynamicObject(gWorldButtons[i][wbDoorObjId])) DestroyDynamicObject(gWorldButtons[i][wbDoorObjId]);
            if (IsValidDynamic3DTextLabel(gWorldButtons[i][wbLabelId])) DestroyDynamic3DTextLabel(gWorldButtons[i][wbLabelId]);
            gWorldButtons[i][wbBtnObjId] = STREAMER_TAG_OBJECT:INVALID_STREAMER_ID;
            gWorldButtons[i][wbDoorObjId] = STREAMER_TAG_OBJECT:INVALID_STREAMER_ID;
            gWorldButtons[i][wbLabelId] = STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID;
            gWorldButtons[i][wbActive] = false;
        }
    }

    new rows = cache_num_rows();
    new loaded = 0;
    for (new r = 0; r < rows && loaded < WORLD_MAX_BUTTONS; r++)
    {
        gWorldButtons[loaded][wbActive] = true;
        gWorldButtons[loaded][wbIsOpen] = false;
        cache_get_value_name_int(r, "id", gWorldButtons[loaded][wbDbId]);
        cache_get_value_name_int(r, "faction_id", gWorldButtons[loaded][wbFactionId]);
        cache_get_value_name_int(r, "faction2_id", gWorldButtons[loaded][wbFaction2Id]);
        cache_get_value_name_int(r, "family_id", gWorldButtons[loaded][wbFamilyId]);
        cache_get_value_name_int(r, "door_model", gWorldButtons[loaded][wbDoorModel]);
        cache_get_value_name_int(r, "interior", gWorldButtons[loaded][wbInterior]);
        cache_get_value_name_int(r, "virtual_world", gWorldButtons[loaded][wbVw]);
        cache_get_value_name_float(r, "speed", gWorldButtons[loaded][wbSpeed]);
        if (gWorldButtons[loaded][wbSpeed] <= 0.1) gWorldButtons[loaded][wbSpeed] = 3.0;

        cache_get_value_name_float(r, "btn_x", gWorldButtons[loaded][wbBtnX]);
        cache_get_value_name_float(r, "btn_y", gWorldButtons[loaded][wbBtnY]);
        cache_get_value_name_float(r, "btn_z", gWorldButtons[loaded][wbBtnZ]);
        cache_get_value_name_float(r, "btn_rx", gWorldButtons[loaded][wbBtnRX]);
        cache_get_value_name_float(r, "btn_ry", gWorldButtons[loaded][wbBtnRY]);
        cache_get_value_name_float(r, "btn_rz", gWorldButtons[loaded][wbBtnRZ]);

        cache_get_value_name_float(r, "door_cx", gWorldButtons[loaded][wbCX]);
        cache_get_value_name_float(r, "door_cy", gWorldButtons[loaded][wbCY]);
        cache_get_value_name_float(r, "door_cz", gWorldButtons[loaded][wbCZ]);
        cache_get_value_name_float(r, "door_crx", gWorldButtons[loaded][wbCRX]);
        cache_get_value_name_float(r, "door_cry", gWorldButtons[loaded][wbCRY]);
        cache_get_value_name_float(r, "door_crz", gWorldButtons[loaded][wbCRZ]);

        cache_get_value_name_float(r, "door_ox", gWorldButtons[loaded][wbOX]);
        cache_get_value_name_float(r, "door_oy", gWorldButtons[loaded][wbOY]);
        cache_get_value_name_float(r, "door_oz", gWorldButtons[loaded][wbOZ]);
        cache_get_value_name_float(r, "door_orx", gWorldButtons[loaded][wbORX]);
        cache_get_value_name_float(r, "door_ory", gWorldButtons[loaded][wbORY]);
        cache_get_value_name_float(r, "door_orz", gWorldButtons[loaded][wbORZ]);

        gWorldButtons[loaded][wbBtnObjId] = CreateDynamicObject(
            2886,
            gWorldButtons[loaded][wbBtnX], gWorldButtons[loaded][wbBtnY], gWorldButtons[loaded][wbBtnZ],
            gWorldButtons[loaded][wbBtnRX], gWorldButtons[loaded][wbBtnRY], gWorldButtons[loaded][wbBtnRZ],
            gWorldButtons[loaded][wbVw], gWorldButtons[loaded][wbInterior], -1, 45.0, 45.0
        );
        if (gWorldButtons[loaded][wbDoorModel] > 0)
        {
            gWorldButtons[loaded][wbDoorObjId] = CreateDynamicObject(
                gWorldButtons[loaded][wbDoorModel],
                gWorldButtons[loaded][wbCX], gWorldButtons[loaded][wbCY], gWorldButtons[loaded][wbCZ],
                gWorldButtons[loaded][wbCRX], gWorldButtons[loaded][wbCRY], gWorldButtons[loaded][wbCRZ],
                gWorldButtons[loaded][wbVw], gWorldButtons[loaded][wbInterior], -1, 100.0, 100.0
            );
        }
        gWorldButtons[loaded][wbLabelId] = CreateDynamic3DTextLabel(
            "{38BDF8}[F / /tombol]{CBD5E1} Akses Pintu", 0xF8FAFCFF,
            gWorldButtons[loaded][wbBtnX], gWorldButtons[loaded][wbBtnY], gWorldButtons[loaded][wbBtnZ] + 0.35,
            4.0, INVALID_PLAYER_ID, INVALID_VEHICLE_ID, 1,
            gWorldButtons[loaded][wbVw], gWorldButtons[loaded][wbInterior]
        );
        loaded++;
    }

    gWorldButtonCount = loaded;
    printf("[WORLD][BUTTONS] Memuat %d tombol pintu keypad dari MariaDB.", loaded);
    return 1;
}

stock bool:WorldGates_TryToggleNearest(playerid, bool:silentIfNone = true)
{
    if (!gPlayer[playerid][pLoggedIn] || !gPlayer[playerid][pSpawned] || gPlayer[playerid][pKnockedDown]) return false;

    new now = GetTickCount();
    if (gPlayerGateBtnCooldown[playerid] != 0 && (now - gPlayerGateBtnCooldown[playerid]) >= 0
        && (now - gPlayerGateBtnCooldown[playerid]) < WORLD_GATE_COOLDOWN_MS)
    {
        return false;
    }

    new pInt = GetPlayerInterior(playerid);
    new pVw = GetPlayerVirtualWorld(playerid);

    for (new i = 0; i < WORLD_MAX_GATES; i++)
    {
        if (!gWorldGates[i][wgActive]) continue;
        if (gWorldGates[i][wgInterior] != -1 && gWorldGates[i][wgInterior] != pInt) continue;
        if (gWorldGates[i][wgVw] != -1 && gWorldGates[i][wgVw] != pVw) continue;
        if (!IsPlayerInRangeOfPoint(playerid, WORLD_GATE_INTERACT_RANGE, gWorldGates[i][wgCX], gWorldGates[i][wgCY], gWorldGates[i][wgCZ])) continue;

        gPlayerGateBtnCooldown[playerid] = now;
        gWorldGates[i][wgIsOpen] = !gWorldGates[i][wgIsOpen];
        if (gWorldGates[i][wgIsOpen])
        {
            MoveDynamicObject(gWorldGates[i][wgObjId],
                gWorldGates[i][wgOX], gWorldGates[i][wgOY], gWorldGates[i][wgOZ], gWorldGates[i][wgSpeed],
                gWorldGates[i][wgORX], gWorldGates[i][wgORY], gWorldGates[i][wgORZ]);
        }
        else
        {
            MoveDynamicObject(gWorldGates[i][wgObjId],
                gWorldGates[i][wgCX], gWorldGates[i][wgCY], gWorldGates[i][wgCZ], gWorldGates[i][wgSpeed],
                gWorldGates[i][wgCRX], gWorldGates[i][wgCRY], gWorldGates[i][wgCRZ]);
        }
        PlayerPlaySound(playerid, WORLD_GATE_SOUND_ID, 0.0, 0.0, 0.0);

        new msg[96];
        format(msg, sizeof(msg), "%s %s.", gWorldGates[i][wgLabel], gWorldGates[i][wgIsOpen] ? "dibuka" : "ditutup");
        Hud_Notify(playerid, "info", "Gerbang", msg, 2800);
        return true;
    }

    if (!silentIfNone)
    {
        Hud_Notify(playerid, "info", "Gerbang", "Tidak ada gerbang dinamis dalam radius 9 meter.", 3200);
    }
    return false;
}

stock bool:WorldButtons_TryPressNearest(playerid, bool:silentIfNone = true)
{
    if (!gPlayer[playerid][pLoggedIn] || !gPlayer[playerid][pSpawned] || gPlayer[playerid][pKnockedDown]) return false;
    if (GetPlayerState(playerid) != PLAYER_STATE_ONFOOT) return false;
    if (gPlayer[playerid][pAdminPanelOpen] || gPlayer[playerid][pBankOpen] || gPlayer[playerid][pShopOpen]
        || gPlayer[playerid][pInvOpen] || gPlayer[playerid][pTicketOpen])
    {
        return false;
    }

    new now = GetTickCount();
    if (gPlayerGateBtnCooldown[playerid] != 0 && (now - gPlayerGateBtnCooldown[playerid]) >= 0
        && (now - gPlayerGateBtnCooldown[playerid]) < WORLD_GATE_COOLDOWN_MS)
    {
        return false;
    }

    new pInt = GetPlayerInterior(playerid);
    new pVw = GetPlayerVirtualWorld(playerid);

    for (new i = 0; i < WORLD_MAX_BUTTONS; i++)
    {
        if (!gWorldButtons[i][wbActive] || gWorldButtons[i][wbDoorModel] <= 0) continue;
        if (gWorldButtons[i][wbInterior] != pInt || gWorldButtons[i][wbVw] != pVw) continue;
        if (!IsPlayerInRangeOfPoint(playerid, WORLD_BTN_INTERACT_RANGE, gWorldButtons[i][wbBtnX], gWorldButtons[i][wbBtnY], gWorldButtons[i][wbBtnZ])) continue;

        gPlayerGateBtnCooldown[playerid] = now;
        ApplyAnimation(playerid, "HEIST9", "Use_SwipeCard", 4.1, false, false, false, false, 0);
        SetTimerEx("OnWorldButtonSwipeDone", 450, false, "ii", playerid, i);
        return true;
    }

    if (!silentIfNone)
    {
        Hud_Notify(playerid, "info", "Tombol Pintu", "Tidak ada keypad tombol pintu dalam jarak dekat.", 3200);
    }
    return false;
}

public OnWorldButtonSwipeDone(playerid, btnIdx)
{
    if (btnIdx < 0 || btnIdx >= WORLD_MAX_BUTTONS || !gWorldButtons[btnIdx][wbActive]) return 1;

    gWorldButtons[btnIdx][wbIsOpen] = !gWorldButtons[btnIdx][wbIsOpen];
    if (gWorldButtons[btnIdx][wbIsOpen])
    {
        MoveDynamicObject(gWorldButtons[btnIdx][wbDoorObjId],
            gWorldButtons[btnIdx][wbOX], gWorldButtons[btnIdx][wbOY], gWorldButtons[btnIdx][wbOZ], gWorldButtons[btnIdx][wbSpeed],
            gWorldButtons[btnIdx][wbORX], gWorldButtons[btnIdx][wbORY], gWorldButtons[btnIdx][wbORZ]);
    }
    else
    {
        MoveDynamicObject(gWorldButtons[btnIdx][wbDoorObjId],
            gWorldButtons[btnIdx][wbCX], gWorldButtons[btnIdx][wbCY], gWorldButtons[btnIdx][wbCZ], gWorldButtons[btnIdx][wbSpeed],
            gWorldButtons[btnIdx][wbCRX], gWorldButtons[btnIdx][wbCRY], gWorldButtons[btnIdx][wbCRZ]);
    }

    if (IsPlayerConnected(playerid))
    {
        PlayerPlaySound(playerid, WORLD_BTN_SOUND_ID, 0.0, 0.0, 0.0);
        new msg[80];
        format(msg, sizeof(msg), "Pintu keypad #%d %s.", gWorldButtons[btnIdx][wbDbId], gWorldButtons[btnIdx][wbIsOpen] ? "dibuka" : "ditutup");
        Hud_Notify(playerid, "info", "Keypad Pintu", msg, 2600);
    }
    return 1;
}

CMD:gate(playerid, const params[])
{
    #pragma unused params
    WorldGates_TryToggleNearest(playerid, false);
    return 1;
}
alias:gate("gerbang")

CMD:tombol(playerid, const params[])
{
    #pragma unused params
    WorldButtons_TryPressNearest(playerid, false);
    return 1;
}

CMD:gotogate(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn]) return 1;
    if (!Admin_HasActionPerm(playerid, ACT_TP_COORDS))
    {
        Admin_LogAuthDenied(playerid, "cmd:gotogate");
        Hud_Notify(playerid, "error", "Akses Ditolak", "Perintah /gotogate minimal Moderator (Level 2).", 3800);
        return 1;
    }
    new gateId = 0;
    if (sscanf(params, "d", gateId))
    {
        Hud_Notify(playerid, "info", "Penggunaan /gotogate", "/gotogate [id 1-5]", 3800);
        return 1;
    }
    for (new i = 0; i < WORLD_MAX_GATES; i++)
    {
        if (gWorldGates[i][wgActive] && gWorldGates[i][wgDbId] == gateId)
        {
            AdminWorld_SaveBackPos(playerid);
            new tInt = gWorldGates[i][wgInterior] >= 0 ? gWorldGates[i][wgInterior] : 0;
            new tVw = gWorldGates[i][wgVw] >= 0 ? gWorldGates[i][wgVw] : 0;
            SetPlayerInterior(playerid, tInt);
            SetPlayerVirtualWorld(playerid, tVw);
            SetPlayerPos(playerid, gWorldGates[i][wgCX], gWorldGates[i][wgCY] + 2.5, gWorldGates[i][wgCZ] + 0.5);
            Streamer_UpdateEx(playerid, gWorldGates[i][wgCX], gWorldGates[i][wgCY] + 2.5, gWorldGates[i][wgCZ] + 0.5, tVw, tInt, STREAMER_TYPE_OBJECT, -1, 0);
            new msg[96];
            format(msg, sizeof(msg), "Teleport ke Gerbang #%d (%s).", gateId, gWorldGates[i][wgLabel]);
            Hud_Notify(playerid, "success", "Teleport Gerbang", msg, 3500);
            return 1;
        }
    }
    Hud_Notify(playerid, "error", "Gerbang", "ID gerbang tidak ditemukan.", 3500);
    return 1;
}

CMD:gotobutton(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn]) return 1;
    if (!Admin_HasActionPerm(playerid, ACT_TP_COORDS))
    {
        Admin_LogAuthDenied(playerid, "cmd:gotobutton");
        Hud_Notify(playerid, "error", "Akses Ditolak", "Perintah /gotobutton minimal Moderator (Level 2).", 3800);
        return 1;
    }
    new btnId = 0;
    if (sscanf(params, "d", btnId))
    {
        Hud_Notify(playerid, "info", "Penggunaan /gotobutton", "/gotobutton [id 1-21]", 3800);
        return 1;
    }
    for (new i = 0; i < WORLD_MAX_BUTTONS; i++)
    {
        if (gWorldButtons[i][wbActive] && gWorldButtons[i][wbDbId] == btnId)
        {
            AdminWorld_SaveBackPos(playerid);
            SetPlayerInterior(playerid, gWorldButtons[i][wbInterior]);
            SetPlayerVirtualWorld(playerid, gWorldButtons[i][wbVw]);
            SetPlayerPos(playerid, gWorldButtons[i][wbBtnX], gWorldButtons[i][wbBtnY], gWorldButtons[i][wbBtnZ]);
            Streamer_UpdateEx(playerid, gWorldButtons[i][wbBtnX], gWorldButtons[i][wbBtnY], gWorldButtons[i][wbBtnZ],
                gWorldButtons[i][wbVw], gWorldButtons[i][wbInterior], STREAMER_TYPE_OBJECT, -1, 0);
            new msg[96];
            format(msg, sizeof(msg), "Teleport ke Tombol Pintu #%d.", btnId);
            Hud_Notify(playerid, "success", "Teleport Tombol", msg, 3500);
            return 1;
        }
    }
    Hud_Notify(playerid, "error", "Tombol Pintu", "ID tombol tidak ditemukan.", 3500);
    return 1;
}
