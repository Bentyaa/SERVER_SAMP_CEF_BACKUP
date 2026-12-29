#if defined _SRC_WORLD_PROPS_INC
    #endinput
#endif
#define _SRC_WORLD_PROPS_INC

// Sistem Elemen Dunia Statis dari DB:
//   - `world_actors`    (7 NPC exact GM-HOPE-3.0, direbrand EVOSTATE)
//   - `world_labels`    (23 papan teks 3D bergaya FiveM)
//   - `world_map_icons` (15 ikon radar peta kota)
//   - 0 %s di SQL, 0 mysql_query sinkron, 0 SendClientMessage notifikasi (100% Hud_Notify).

#define WORLD_MAX_ACTORS            32
#define WORLD_MAX_LABELS            64
#define WORLD_MAX_MAP_ICONS         64

enum E_WORLD_ACTOR
{
    bool:waActive,
    waDbId,
    waName[49],
    waSkin,
    waAnimIndex,
    Float:waPosX,
    Float:waPosY,
    Float:waPosZ,
    Float:waPosA,
    waInterior,
    waVw,
    STREAMER_TAG_ACTOR:waActorObj,
    STREAMER_TAG_3D_TEXT_LABEL:waLabelObj
};

enum E_WORLD_LABEL
{
    bool:wlActive,
    wlDbId,
    wlText[129],
    Float:wlPosX,
    Float:wlPosY,
    Float:wlPosZ,
    Float:wlRotX,
    Float:wlRotY,
    Float:wlRotZ,
    wlInterior,
    wlVw,
    STREAMER_TAG_OBJECT:wlObjId
};

enum E_WORLD_MAP_ICON
{
    bool:wmActive,
    wmDbId,
    wmIconType,
    Float:wmPosX,
    Float:wmPosY,
    Float:wmPosZ,
    wmInterior,
    wmVw,
    STREAMER_TAG_MAP_ICON:wmIconObj
};

new gWorldActors[WORLD_MAX_ACTORS][E_WORLD_ACTOR];
new gWorldActorCount = 0;

new gWorldLabels[WORLD_MAX_LABELS][E_WORLD_LABEL];
new gWorldLabelCount = 0;

new gWorldMapIcons[WORLD_MAX_MAP_ICONS][E_WORLD_MAP_ICON];
new gWorldMapIconCount = 0;

forward OnWorldActorsLoaded();
forward OnWorldLabelsLoaded();
forward OnWorldMapIconsLoaded();

stock WorldProps_InitState()
{
    for (new i = 0; i < WORLD_MAX_ACTORS; i++)
    {
        gWorldActors[i][waActive] = false;
        gWorldActors[i][waActorObj] = STREAMER_TAG_ACTOR:INVALID_STREAMER_ID;
        gWorldActors[i][waLabelObj] = STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID;
    }
    for (new i = 0; i < WORLD_MAX_LABELS; i++)
    {
        gWorldLabels[i][wlActive] = false;
        gWorldLabels[i][wlObjId] = STREAMER_TAG_OBJECT:INVALID_STREAMER_ID;
    }
    for (new i = 0; i < WORLD_MAX_MAP_ICONS; i++)
    {
        gWorldMapIcons[i][wmActive] = false;
        gWorldMapIcons[i][wmIconObj] = STREAMER_TAG_MAP_ICON:INVALID_STREAMER_ID;
    }
    gWorldActorCount = 0;
    gWorldLabelCount = 0;
    gWorldMapIconCount = 0;
}

stock WorldProps_DestroyAll()
{
    for (new i = 0; i < WORLD_MAX_ACTORS; i++)
    {
        if (gWorldActors[i][waActive])
        {
            if (IsValidDynamicActor(gWorldActors[i][waActorObj])) DestroyDynamicActor(gWorldActors[i][waActorObj]);
            if (IsValidDynamic3DTextLabel(gWorldActors[i][waLabelObj])) DestroyDynamic3DTextLabel(gWorldActors[i][waLabelObj]);
            gWorldActors[i][waActorObj] = STREAMER_TAG_ACTOR:INVALID_STREAMER_ID;
            gWorldActors[i][waLabelObj] = STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID;
            gWorldActors[i][waActive] = false;
        }
    }
    for (new i = 0; i < WORLD_MAX_LABELS; i++)
    {
        if (gWorldLabels[i][wlActive])
        {
            if (IsValidDynamicObject(gWorldLabels[i][wlObjId])) DestroyDynamicObject(gWorldLabels[i][wlObjId]);
            gWorldLabels[i][wlObjId] = STREAMER_TAG_OBJECT:INVALID_STREAMER_ID;
            gWorldLabels[i][wlActive] = false;
        }
    }
    for (new i = 0; i < WORLD_MAX_MAP_ICONS; i++)
    {
        if (gWorldMapIcons[i][wmActive])
        {
            if (IsValidDynamicMapIcon(gWorldMapIcons[i][wmIconObj])) DestroyDynamicMapIcon(gWorldMapIcons[i][wmIconObj]);
            gWorldMapIcons[i][wmIconObj] = STREAMER_TAG_MAP_ICON:INVALID_STREAMER_ID;
            gWorldMapIcons[i][wmActive] = false;
        }
    }
    gWorldActorCount = 0;
    gWorldLabelCount = 0;
    gWorldMapIconCount = 0;
}

stock WorldProps_LoadFromDb()
{
    if (!Db_IsConnected())
    {
        print("[WORLD][PROPS] DB belum terhubung; melewati pemuatan actors/labels/map_icons.");
        return 0;
    }
    mysql_tquery(
        gDbHandle,
        "SELECT id, name, skin, anim_index, pos_x, pos_y, pos_z, pos_a, interior, virtual_world FROM world_actors ORDER BY id ASC",
        "OnWorldActorsLoaded"
    );
    mysql_tquery(
        gDbHandle,
        "SELECT id, label_text, pos_x, pos_y, pos_z, rot_x, rot_y, rot_z, interior, virtual_world FROM world_labels ORDER BY id ASC",
        "OnWorldLabelsLoaded"
    );
    mysql_tquery(
        gDbHandle,
        "SELECT id, icon_type, pos_x, pos_y, pos_z, interior, virtual_world FROM world_map_icons ORDER BY id ASC",
        "OnWorldMapIconsLoaded"
    );
    return 1;
}

public OnWorldActorsLoaded()
{
    for (new i = 0; i < WORLD_MAX_ACTORS; i++)
    {
        if (gWorldActors[i][waActive])
        {
            if (IsValidDynamicActor(gWorldActors[i][waActorObj])) DestroyDynamicActor(gWorldActors[i][waActorObj]);
            if (IsValidDynamic3DTextLabel(gWorldActors[i][waLabelObj])) DestroyDynamic3DTextLabel(gWorldActors[i][waLabelObj]);
            gWorldActors[i][waActorObj] = STREAMER_TAG_ACTOR:INVALID_STREAMER_ID;
            gWorldActors[i][waLabelObj] = STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID;
            gWorldActors[i][waActive] = false;
        }
    }

    new rows = cache_num_rows();
    new loaded = 0;
    new animLib[32], animName[32], lbl[80];
    for (new r = 0; r < rows && loaded < WORLD_MAX_ACTORS; r++)
    {
        gWorldActors[loaded][waActive] = true;
        cache_get_value_name_int(r, "id", gWorldActors[loaded][waDbId]);
        cache_get_value_name(r, "name", gWorldActors[loaded][waName], 49);
        cache_get_value_name_int(r, "skin", gWorldActors[loaded][waSkin]);
        cache_get_value_name_int(r, "anim_index", gWorldActors[loaded][waAnimIndex]);
        cache_get_value_name_float(r, "pos_x", gWorldActors[loaded][waPosX]);
        cache_get_value_name_float(r, "pos_y", gWorldActors[loaded][waPosY]);
        cache_get_value_name_float(r, "pos_z", gWorldActors[loaded][waPosZ]);
        cache_get_value_name_float(r, "pos_a", gWorldActors[loaded][waPosA]);
        cache_get_value_name_int(r, "interior", gWorldActors[loaded][waInterior]);
        cache_get_value_name_int(r, "virtual_world", gWorldActors[loaded][waVw]);

        gWorldActors[loaded][waActorObj] = CreateDynamicActor(
            Ped_Actor(gWorldActors[loaded][waSkin]),
            gWorldActors[loaded][waPosX], gWorldActors[loaded][waPosY], gWorldActors[loaded][waPosZ],
            gWorldActors[loaded][waPosA],
            true, 100.0,
            gWorldActors[loaded][waVw], gWorldActors[loaded][waInterior], -1, 60.0
        );

        format(lbl, sizeof(lbl), "{F59E0B}[NPC] {FFFFFF}%s", gWorldActors[loaded][waName]);
        gWorldActors[loaded][waLabelObj] = CreateDynamic3DTextLabel(
            lbl, 0xF8FAFCFF,
            gWorldActors[loaded][waPosX], gWorldActors[loaded][waPosY], gWorldActors[loaded][waPosZ] + 1.05,
            12.0, INVALID_PLAYER_ID, INVALID_VEHICLE_ID, 1,
            gWorldActors[loaded][waVw], gWorldActors[loaded][waInterior]
        );

        if (gWorldActors[loaded][waAnimIndex] >= 1 && gWorldActors[loaded][waAnimIndex] <= 1812)
        {
            animLib[0] = '\0';
            animName[0] = '\0';
            GetAnimationName(gWorldActors[loaded][waAnimIndex], animLib, sizeof(animLib), animName, sizeof(animName));
            if (animLib[0] != '\0' && animName[0] != '\0')
            {
                ApplyDynamicActorAnimation(gWorldActors[loaded][waActorObj], animLib, animName, 4.1, 1, 0, 0, 1, 0);
            }
        }
        loaded++;
    }

    gWorldActorCount = loaded;
    printf("[WORLD][ACTORS] Memuat %d NPC statis dari MariaDB.", loaded);
    return 1;
}

public OnWorldLabelsLoaded()
{
    for (new i = 0; i < WORLD_MAX_LABELS; i++)
    {
        if (gWorldLabels[i][wlActive])
        {
            if (IsValidDynamicObject(gWorldLabels[i][wlObjId])) DestroyDynamicObject(gWorldLabels[i][wlObjId]);
            gWorldLabels[i][wlObjId] = STREAMER_TAG_OBJECT:INVALID_STREAMER_ID;
            gWorldLabels[i][wlActive] = false;
        }
    }

    new rows = cache_num_rows();
    new loaded = 0;
    for (new r = 0; r < rows && loaded < WORLD_MAX_LABELS; r++)
    {
        gWorldLabels[loaded][wlActive] = true;
        cache_get_value_name_int(r, "id", gWorldLabels[loaded][wlDbId]);
        cache_get_value_name(r, "label_text", gWorldLabels[loaded][wlText], 129);
        cache_get_value_name_float(r, "pos_x", gWorldLabels[loaded][wlPosX]);
        cache_get_value_name_float(r, "pos_y", gWorldLabels[loaded][wlPosY]);
        cache_get_value_name_float(r, "pos_z", gWorldLabels[loaded][wlPosZ]);
        cache_get_value_name_float(r, "rot_x", gWorldLabels[loaded][wlRotX]);
        cache_get_value_name_float(r, "rot_y", gWorldLabels[loaded][wlRotY]);
        cache_get_value_name_float(r, "rot_z", gWorldLabels[loaded][wlRotZ]);
        cache_get_value_name_int(r, "interior", gWorldLabels[loaded][wlInterior]);
        cache_get_value_name_int(r, "virtual_world", gWorldLabels[loaded][wlVw]);

        gWorldLabels[loaded][wlObjId] = CreateDynamicObject(
            19482,
            gWorldLabels[loaded][wlPosX], gWorldLabels[loaded][wlPosY], gWorldLabels[loaded][wlPosZ],
            gWorldLabels[loaded][wlRotX], gWorldLabels[loaded][wlRotY], gWorldLabels[loaded][wlRotZ],
            gWorldLabels[loaded][wlVw], gWorldLabels[loaded][wlInterior], -1, 200.0, 200.0
        );
        SetDynamicObjectMaterialText(
            gWorldLabels[loaded][wlObjId], 0, gWorldLabels[loaded][wlText],
            OBJECT_MATERIAL_SIZE_512x256, "Arial", 35, 1, 0xFFFFFFFF, 0x00000000, 1
        );
        loaded++;
    }

    gWorldLabelCount = loaded;
    printf("[WORLD][LABELS] Memuat %d papan label 3D dari MariaDB.", loaded);
    return 1;
}

public OnWorldMapIconsLoaded()
{
    for (new i = 0; i < WORLD_MAX_MAP_ICONS; i++)
    {
        if (gWorldMapIcons[i][wmActive])
        {
            if (IsValidDynamicMapIcon(gWorldMapIcons[i][wmIconObj])) DestroyDynamicMapIcon(gWorldMapIcons[i][wmIconObj]);
            gWorldMapIcons[i][wmIconObj] = STREAMER_TAG_MAP_ICON:INVALID_STREAMER_ID;
            gWorldMapIcons[i][wmActive] = false;
        }
    }

    new rows = cache_num_rows();
    new loaded = 0;
    for (new r = 0; r < rows && loaded < WORLD_MAX_MAP_ICONS; r++)
    {
        gWorldMapIcons[loaded][wmActive] = true;
        cache_get_value_name_int(r, "id", gWorldMapIcons[loaded][wmDbId]);
        cache_get_value_name_int(r, "icon_type", gWorldMapIcons[loaded][wmIconType]);
        cache_get_value_name_float(r, "pos_x", gWorldMapIcons[loaded][wmPosX]);
        cache_get_value_name_float(r, "pos_y", gWorldMapIcons[loaded][wmPosY]);
        cache_get_value_name_float(r, "pos_z", gWorldMapIcons[loaded][wmPosZ]);
        cache_get_value_name_int(r, "interior", gWorldMapIcons[loaded][wmInterior]);
        cache_get_value_name_int(r, "virtual_world", gWorldMapIcons[loaded][wmVw]);

        gWorldMapIcons[loaded][wmIconObj] = CreateDynamicMapIcon(
            gWorldMapIcons[loaded][wmPosX], gWorldMapIcons[loaded][wmPosY], gWorldMapIcons[loaded][wmPosZ],
            gWorldMapIcons[loaded][wmIconType], 0,
            gWorldMapIcons[loaded][wmVw], gWorldMapIcons[loaded][wmInterior], -1, 220.0
        );
        loaded++;
    }

    gWorldMapIconCount = loaded;
    printf("[WORLD][ICONS] Memuat %d ikon radar peta kota dari MariaDB.", loaded);
    return 1;
}

CMD:gotoactor(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn]) return 1;
    if (!Admin_HasActionPerm(playerid, ACT_TP_COORDS))
    {
        Admin_LogAuthDenied(playerid, "cmd:gotoactor");
        Hud_Notify(playerid, "error", "Akses Ditolak", "Perintah /gotoactor minimal Moderator (Level 2).", 3800);
        return 1;
    }
    new actorId = 0;
    if (sscanf(params, "d", actorId))
    {
        Hud_Notify(playerid, "info", "Penggunaan /gotoactor", "/gotoactor [id 1-7]", 3800);
        return 1;
    }
    for (new i = 0; i < WORLD_MAX_ACTORS; i++)
    {
        if (gWorldActors[i][waActive] && gWorldActors[i][waDbId] == actorId)
        {
            AdminWorld_SaveBackPos(playerid);
            SetPlayerInterior(playerid, gWorldActors[i][waInterior]);
            SetPlayerVirtualWorld(playerid, gWorldActors[i][waVw]);
            SetPlayerPos(playerid, gWorldActors[i][waPosX] + 1.5, gWorldActors[i][waPosY], gWorldActors[i][waPosZ] + 0.3);
            Streamer_UpdateEx(playerid, gWorldActors[i][waPosX] + 1.5, gWorldActors[i][waPosY], gWorldActors[i][waPosZ] + 0.3,
                gWorldActors[i][waVw], gWorldActors[i][waInterior], STREAMER_TYPE_OBJECT, -1, 0);
            new msg[96];
            format(msg, sizeof(msg), "Teleport ke NPC #%d (%s).", actorId, gWorldActors[i][waName]);
            Hud_Notify(playerid, "success", "Teleport NPC", msg, 3500);
            return 1;
        }
    }
    Hud_Notify(playerid, "error", "NPC", "ID NPC tidak ditemukan.", 3500);
    return 1;
}

CMD:gotolabel(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn]) return 1;
    if (!Admin_HasActionPerm(playerid, ACT_TP_COORDS))
    {
        Admin_LogAuthDenied(playerid, "cmd:gotolabel");
        Hud_Notify(playerid, "error", "Akses Ditolak", "Perintah /gotolabel minimal Moderator (Level 2).", 3800);
        return 1;
    }
    new labelId = 0;
    if (sscanf(params, "d", labelId))
    {
        Hud_Notify(playerid, "info", "Penggunaan /gotolabel", "/gotolabel [id 1-23]", 3800);
        return 1;
    }
    for (new i = 0; i < WORLD_MAX_LABELS; i++)
    {
        if (gWorldLabels[i][wlActive] && gWorldLabels[i][wlDbId] == labelId)
        {
            AdminWorld_SaveBackPos(playerid);
            SetPlayerInterior(playerid, gWorldLabels[i][wlInterior]);
            SetPlayerVirtualWorld(playerid, gWorldLabels[i][wlVw]);
            SetPlayerPos(playerid, gWorldLabels[i][wlPosX], gWorldLabels[i][wlPosY], gWorldLabels[i][wlPosZ] + 0.5);
            Streamer_UpdateEx(playerid, gWorldLabels[i][wlPosX], gWorldLabels[i][wlPosY], gWorldLabels[i][wlPosZ] + 0.5,
                gWorldLabels[i][wlVw], gWorldLabels[i][wlInterior], STREAMER_TYPE_OBJECT, -1, 0);
            new msg[96];
            format(msg, sizeof(msg), "Teleport ke Papan Label #%d.", labelId);
            Hud_Notify(playerid, "success", "Teleport Label", msg, 3500);
            return 1;
        }
    }
    Hud_Notify(playerid, "error", "Label 3D", "ID label tidak ditemukan.", 3500);
    return 1;
}
