#if defined _SRC_FACTIONS_PHASE2C_INC
    #endinput
#endif
#define _SRC_FACTIONS_PHASE2C_INC

// Upgrade 8 Faksi Fase 2C:
//   - SAPD: /taser (8s non-lethal), /togsiren (18646), /flare & /destroyflare (18728), /callsign,
//           barikade fisik /cone (1238), /roadblock (1422), /spike (2899 ban bocor), /melt (pemusnahan bukti),
//           /trace [hp|plat] (GPS kuning), /makeskck, /takeskck, /makegunlic, /takegunlic, MDC Lanjutan
//   - EMS:  /tandu (1997 + Ambulance 416), /makesks, damage_logs (throttled), /dlog & /adlog
//   - Pemerintah: /ubahnamaktp, /makekta (#109), /takektp
//   - Pedagang / Lounge: 18 resep resmi (brankas faksi #5 / tas) + Progress Bar Universal
//   - Blacklist Faksi: /blacklist, /unblacklist, tab CEF Blacklist + blokir otomatis /invite
// Invarian: 0 mysql_query, 0 gettime(), 0 %s SQL, 0 mutasi pCash/pBank langsung, 0 SendClientMessage.

#define FAC2C_MAX_FLARES            24
#define FAC2C_MAX_BARRICADES        48
#define FAC2C_LOUNGE_RECIPE_COUNT   18

#define FAC2C_MODEL_SIREN           18646
#define FAC2C_MODEL_FLARE           18728
#define FAC2C_MODEL_CONE            1238
#define FAC2C_MODEL_ROADBLOCK       1422
#define FAC2C_MODEL_SPIKE           2899
#define FAC2C_MODEL_FIRE            18691
#define FAC2C_MODEL_TANDU           1997

// Koordinat Tungku Pemusnahan Barang Bukti SAPD (exact GM lama)
#define FAC2C_MELT_X                2614.9600
#define FAC2C_MELT_Y                2831.0700
#define FAC2C_MELT_Z                13.7900
#define FAC2C_MELT_DURATION_MS      5000

// Tarif resmi dokumen faksi (lewat Econ_Charge)
#define FAC2C_FEE_SKCK              500
#define FAC2C_FEE_GUNLIC            2500
#define FAC2C_FEE_SKS               300
#define FAC2C_FEE_KTA               250
#define FAC2C_FEE_RENAME_KTP        1500
#define FAC2C_ITEM_CARD_KTA         109

enum E_FAC_BARRICADE
{
    bool:fbActive,
    fbModel,
    fbOwnerPid,
    Float:fbX,
    Float:fbY,
    Float:fbZ,
    STREAMER_TAG_OBJECT:fbObjId
};

enum E_FAC_FLARE
{
    bool:flActive,
    flOwnerPid,
    Float:flX,
    Float:flY,
    Float:flZ,
    STREAMER_TAG_OBJECT:flObjId
};

enum E_LOUNGE_RECIPE
{
    lrOutItemId,
    lrOutQty,
    lrName[32],
    lrCategory[12],
    lrIngCount,
    lrIngId[4],
    lrIngQty[4]
};

static const gLoungeRecipes[FAC2C_LOUNGE_RECIPE_COUNT][E_LOUNGE_RECIPE] =
{
    {  2, 1, "Nasi Goreng",          "makanan", 3, { 29, 31, 28,  0 }, { 1, 1, 1, 0 } },
    { 33, 1, "Bakso Hangat",         "makanan", 3, { 60, 28, 31,  0 }, { 1, 1, 1, 0 } },
    { 35, 1, "Nasi Pecel",           "makanan", 3, { 29, 28, 31,  0 }, { 1, 1, 1, 0 } },
    { 34, 1, "Bubur Pedas",          "makanan", 3, { 29, 28, 54,  0 }, { 1, 1, 1, 0 } },
    { 64, 1, "Susu Murni",           "minuman", 2, { 30, 63,  0,  0 }, { 1, 1, 0, 0 } },
    { 42, 1, "Kopi Susu",            "minuman", 2, { 30,  1,  0,  0 }, { 1, 1, 0, 0 } },
    { 41, 1, "Choco Matcha",         "minuman", 2, { 30, 64,  0,  0 }, { 1, 1, 0, 0 } },
    { 39, 1, "Es Teh Manis",         "minuman", 2, { 30,  1,  0,  0 }, { 1, 1, 0, 0 } },
    { 36, 1, "Nasi Uduk",            "makanan", 3, { 29, 31, 60,  0 }, { 1, 1, 1, 0 } },
    { 37, 1, "Kebab A5 Spesial",     "makanan", 3, { 19, 28, 31,  0 }, { 1, 1, 1, 0 } },
    { 38, 1, "Tahu Bulat",           "makanan", 2, { 31, 57,  0,  0 }, { 1, 1, 0, 0 } },
    {  6, 1, "Burger Ayam",          "makanan", 3, { 60, 28, 31,  0 }, { 1, 1, 1, 0 } },
    { 40, 1, "Es Teh Jeruk",         "minuman", 2, { 30,  1,  0,  0 }, { 1, 1, 0, 0 } },
    { 43, 1, "Jus Apel Segar",       "minuman", 3, { 30,  1, 64,  0 }, { 1, 1, 1, 0 } },
    { 44, 1, "Bir Dingin",           "minuman", 3, { 29, 30,  1,  0 }, { 1, 1, 1, 0 } },
    { 46, 1, "Anggur Merah (Wine)",  "minuman", 2, { 30,  1,  0,  0 }, { 1, 1, 0, 0 } },
    { 45, 1, "Vodka",                "minuman", 4, { 29, 30,  1, 32 }, { 1, 1, 1, 1 } },
    { 47, 1, "Tequila",              "minuman", 3, { 30, 31,  1,  0 }, { 1, 1, 1, 0 } }
};

enum E_FAC2C_PLAYER
{
    fp2cSessionSeq,
    bool:fp2cTaserArmed,
    fp2cTaserStunSec,
    fp2cLastDmgLogTick,
    fp2cLastSpikeTick,
    fp2cCarryPatient,
    fp2cCarriedBy,
    STREAMER_TAG_OBJECT:fp2cTanduObj,
    bool:fp2cMeltActive,
    fp2cMeltTimer,
    bool:fp2cCookActive,
    fp2cCookRecipeIdx,
    bool:fp2cCookFromVault,
    fp2cCookStorageId,
    fp2cCookTimer,
    fp2cPendOfficerPid,
    fp2cPendDocType,
    fp2cPendRenameTarget,
    fp2cPendRenameNewName[MAX_PLAYER_NAME + 1]
};

new gFacP2C[MAX_PLAYERS][E_FAC2C_PLAYER];
new gFacBarricades[FAC2C_MAX_BARRICADES][E_FAC_BARRICADE];
new gFacFlares[FAC2C_MAX_FLARES][E_FAC_FLARE];
new STREAMER_TAG_OBJECT:gVehSirenObj[MAX_VEHICLES];
new STREAMER_TAG_3D_TEXT_LABEL:gVehCallsignLbl[MAX_VEHICLES];
new STREAMER_TAG_OBJECT:gMeltFireObjs[4];
new STREAMER_TAG_3D_TEXT_LABEL:gMeltLabel = STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID;

// Forward callbacks
forward Docs_IssueOfficial(targetCharId, targetid, const docType[], const title[], const issuerName[], const issuerJob[], const body[], const fieldsJson[], const signature[], validDays);
forward Docs_RevokeOfficial(targetCharId, const docType[], targetid);
forward FacP2C_OnEconDbErrorRecovery();
forward OnFac2CMeltTimer(playerid, seq);
forward OnFac2CDocFeePaid(charId, targetid, ok, officerPid);
forward OnFac2CRenameCheckDone(officerid, seq, targetid, targetCharId, const newName[]);
forward OnFac2CRenameFeePaid(charId, targetid, ok, officerid);
forward OnFac2CMdcWarrantsLoaded(playerid, seq);
forward OnFac2CMdcChargesLoaded(playerid, seq);
forward OnFac2CMdcBulletinsLoaded(playerid, seq);
forward OnFac2CMdcBroadcastsLoaded(playerid, seq);
forward OnFac2CDlogLoaded(viewerid, seq, targetid, targetCharId);
forward OnFac2CBlacklistLoaded(playerid, seq, fid);
forward OnFac2CInviteBlacklistChecked(leaderid, leaderSeq, targetid, targetCharId, fid);
forward OnFac2CLoungeVaultChecked(playerid, seq, recipeIdx);
forward OnFac2CLoungeCookTimer(playerid, seq);
forward OnFac2CLoungeVaultDeducted(playerid, seq, recipeIdx, storageId);

stock FacP2C_GetBodypartName(bodypart, dest[], len)
{
    switch (bodypart)
    {
        case 3: format(dest, len, "Torso / Dada");
        case 4: format(dest, len, "Selangkangan");
        case 5: format(dest, len, "Lengan Kiri");
        case 6: format(dest, len, "Lengan Kanan");
        case 7: format(dest, len, "Kaki Kiri");
        case 8: format(dest, len, "Kaki Kanan");
        case 9: format(dest, len, "Kepala");
        default: format(dest, len, "Tubuh (#%d)", bodypart);
    }
}

stock bool:FacP2C_IsIllegalEvidenceItem(itemId)
{
    switch (itemId)
    {
        case 15, 16, 17, 18, 72, 73, 93, 94, 95, 97, 98, 99, INV_ITEM_RED_MONEY: return true;
    }
    return false;
}

stock FacP2C_InitAll()
{
    for (new i = 0; i < FAC2C_MAX_BARRICADES; i++)
    {
        gFacBarricades[i][fbActive] = false;
        gFacBarricades[i][fbObjId] = STREAMER_TAG_OBJECT:INVALID_STREAMER_ID;
    }
    for (new i = 0; i < FAC2C_MAX_FLARES; i++)
    {
        gFacFlares[i][flActive] = false;
        gFacFlares[i][flObjId] = STREAMER_TAG_OBJECT:INVALID_STREAMER_ID;
    }
    for (new v = 0; v < MAX_VEHICLES; v++)
    {
        gVehSirenObj[v] = STREAMER_TAG_OBJECT:INVALID_STREAMER_ID;
        gVehCallsignLbl[v] = STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID;
    }
    for (new p = 0; p < MAX_PLAYERS; p++)
    {
        gFacP2C[p][fp2cTanduObj] = STREAMER_TAG_OBJECT:INVALID_STREAMER_ID;
        gFacP2C[p][fp2cMeltTimer] = -1;
        gFacP2C[p][fp2cCookTimer] = -1;
        FacP2C_ResetPlayer(p);
    }

    // 4 Api Tungku Pemusnahan Barang Bukti SAPD (exact GM lama)
    static const Float:firePos[4][3] =
    {
        { 2619.1800, 2830.8700, 10.5900 },
        { 2618.0000, 2830.8700, 10.5900 },
        { 2618.3700, 2830.0400, 10.5900 },
        { 2618.3700, 2831.5000, 10.5900 }
    };
    for (new f = 0; f < 4; f++)
    {
        gMeltFireObjs[f] = CreateDynamicObject(FAC2C_MODEL_FIRE, firePos[f][0], firePos[f][1], firePos[f][2], 0.0, 0.0, 0.0, 0, 0, -1, 80.0, 80.0);
    }
    gMeltLabel = CreateDynamic3DTextLabel(
        "{EF4444}[TUNGKU PEMUSNAHAN BUKTI SAPD]\n{FFFFFF}Bidik Tungku (ALT + RMB) atau ketik /melt",
        0xFFFFFFFF, FAC2C_MELT_X, FAC2C_MELT_Y, FAC2C_MELT_Z + 0.6, 15.0,
        INVALID_PLAYER_ID, INVALID_VEHICLE_ID, 1, 0, 0);
}

stock FacP2C_DestroyAll()
{
    for (new i = 0; i < FAC2C_MAX_BARRICADES; i++)
    {
        if (gFacBarricades[i][fbActive] && IsValidDynamicObject(gFacBarricades[i][fbObjId]))
            DestroyDynamicObject(gFacBarricades[i][fbObjId]);
        gFacBarricades[i][fbActive] = false;
        gFacBarricades[i][fbObjId] = STREAMER_TAG_OBJECT:INVALID_STREAMER_ID;
    }
    for (new i = 0; i < FAC2C_MAX_FLARES; i++)
    {
        if (gFacFlares[i][flActive] && IsValidDynamicObject(gFacFlares[i][flObjId]))
            DestroyDynamicObject(gFacFlares[i][flObjId]);
        gFacFlares[i][flActive] = false;
        gFacFlares[i][flObjId] = STREAMER_TAG_OBJECT:INVALID_STREAMER_ID;
    }
    for (new v = 0; v < MAX_VEHICLES; v++)
    {
        FacP2C_CleanupVehicleVisuals(v);
    }
    for (new f = 0; f < 4; f++)
    {
        if (IsValidDynamicObject(gMeltFireObjs[f])) DestroyDynamicObject(gMeltFireObjs[f]);
        gMeltFireObjs[f] = STREAMER_TAG_OBJECT:INVALID_STREAMER_ID;
    }
    if (gMeltLabel != STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID)
    {
        DestroyDynamic3DTextLabel(gMeltLabel);
        gMeltLabel = STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID;
    }
}

stock FacP2C_CleanupVehicleVisuals(vid)
{
    if (vid <= 0 || vid >= MAX_VEHICLES) return;
    if (IsValidDynamicObject(gVehSirenObj[vid]))
    {
        DestroyDynamicObject(gVehSirenObj[vid]);
    }
    gVehSirenObj[vid] = STREAMER_TAG_OBJECT:INVALID_STREAMER_ID;
    if (gVehCallsignLbl[vid] != STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID)
    {
        DestroyDynamic3DTextLabel(gVehCallsignLbl[vid]);
    }
    gVehCallsignLbl[vid] = STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID;
}

stock FacP2C_ReleaseTandu(emsPid)
{
    if (emsPid < 0 || emsPid >= MAX_PLAYERS) return;
    new pat = gFacP2C[emsPid][fp2cCarryPatient];
    if (pat != INVALID_PLAYER_ID && pat >= 0 && pat < MAX_PLAYERS)
    {
        if (gFacP2C[pat][fp2cCarriedBy] == emsPid) gFacP2C[pat][fp2cCarriedBy] = INVALID_PLAYER_ID;
        if (IsPlayerConnected(pat) && !gPlayer[pat][pKnockedDown])
        {
            ClearAnimations(pat);
            TogglePlayerControllable(pat, true);
        }
    }
    gFacP2C[emsPid][fp2cCarryPatient] = INVALID_PLAYER_ID;
    if (IsValidDynamicObject(gFacP2C[emsPid][fp2cTanduObj]))
    {
        DestroyDynamicObject(gFacP2C[emsPid][fp2cTanduObj]);
    }
    gFacP2C[emsPid][fp2cTanduObj] = STREAMER_TAG_OBJECT:INVALID_STREAMER_ID;
}

stock FacP2C_ResetPlayer(playerid)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS) return;
    if (gFacP2C[playerid][fp2cMeltTimer] != -1)
    {
        KillTimer(gFacP2C[playerid][fp2cMeltTimer]);
        gFacP2C[playerid][fp2cMeltTimer] = -1;
    }
    if (gFacP2C[playerid][fp2cCookTimer] != -1)
    {
        KillTimer(gFacP2C[playerid][fp2cCookTimer]);
        gFacP2C[playerid][fp2cCookTimer] = -1;
    }
    FacP2C_ReleaseTandu(playerid);
    new carrier = gFacP2C[playerid][fp2cCarriedBy];
    if (carrier != INVALID_PLAYER_ID && carrier >= 0 && carrier < MAX_PLAYERS && gFacP2C[carrier][fp2cCarryPatient] == playerid)
    {
        FacP2C_ReleaseTandu(carrier);
    }
    gFacP2C[playerid][fp2cSessionSeq]++;
    gFacP2C[playerid][fp2cTaserArmed] = false;
    gFacP2C[playerid][fp2cTaserStunSec] = 0;
    gFacP2C[playerid][fp2cLastDmgLogTick] = 0;
    gFacP2C[playerid][fp2cLastSpikeTick] = 0;
    gFacP2C[playerid][fp2cCarryPatient] = INVALID_PLAYER_ID;
    gFacP2C[playerid][fp2cCarriedBy] = INVALID_PLAYER_ID;
    gFacP2C[playerid][fp2cMeltActive] = false;
    gFacP2C[playerid][fp2cCookActive] = false;
    gFacP2C[playerid][fp2cCookRecipeIdx] = -1;
    gFacP2C[playerid][fp2cCookFromVault] = false;
    gFacP2C[playerid][fp2cCookStorageId] = 0;
    gFacP2C[playerid][fp2cPendOfficerPid] = INVALID_PLAYER_ID;
    gFacP2C[playerid][fp2cPendDocType] = 0;
    gFacP2C[playerid][fp2cPendRenameTarget] = INVALID_PLAYER_ID;
    gFacP2C[playerid][fp2cPendRenameNewName][0] = '\0';
}

public FacP2C_OnEconDbErrorRecovery()
{
    for (new idx = 0; idx < gConnectedCount; idx++)
    {
        new p = gConnectedPlayers[idx];
        if (IsPlayerConnected(p))
        {
            gFacP2C[p][fp2cPendOfficerPid] = INVALID_PLAYER_ID;
            gFacP2C[p][fp2cPendDocType] = 0;
        }
    }
    return 1;
}

// =========================================================================
// Hook OnPlayerTakeDamage (Taser Stun 8s Non-Lethal + Damage Logs Throttled)
// =========================================================================
stock FacP2C_OnPlayerTakeDamage(playerid, issuerid, Float:amount, WEAPON:weaponid, bodypart)
{
    if (!IsPlayerConnected(playerid) || !gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pCharId] <= 0) return 0;

    // 1. Cek SAPD Taser (WEAPON_SILENCED = 23, non-lethal stun 8 detik)
    if (issuerid != INVALID_PLAYER_ID && IsPlayerConnected(issuerid)
        && gPlayer[issuerid][pFactionId] == FACTION_SAPD && gFactionPlayer[issuerid][fpDuty]
        && gFacP2C[issuerid][fp2cTaserArmed] && weaponid == WEAPON_SILENCED)
    {
        new Float:ix, Float:iy, Float:iz;
        GetPlayerPos(issuerid, ix, iy, iz);
        if (IsPlayerInRangeOfPoint(playerid, 14.5, ix, iy, iz) && !IsPlayerInAnyVehicle(playerid))
        {
            // Kembalikan HP yang hilang (non-lethal)
            new Float:curHp;
            GetPlayerHealth(playerid, curHp);
            new Float:restored = curHp + amount;
            if (restored > 100.0) restored = 100.0;
            if (restored < 15.0) restored = 15.0;
            SetPlayerHealth(playerid, restored);

            gFacP2C[playerid][fp2cTaserStunSec] = 8;
            TogglePlayerControllable(playerid, false);
            ApplyAnimation(playerid, "CRACK", "crckdeth4", 4.1, true, false, false, true, 0, SYNC_ALL);

            new tName[MAX_PLAYER_NAME + 1], oName[MAX_PLAYER_NAME + 1], msg[128];
            Player_GetRpName(playerid, tName, sizeof(tName));
            Player_GetRpName(issuerid, oName, sizeof(oName));
            format(msg, sizeof(msg), "%s berhasil dilumpuhkan dengan Taser (8 detik).", tName);
            Hud_SendToast(issuerid, "success", "SAPD Taser", msg, 3800);
            format(msg, sizeof(msg), "Anda terkena tembakan Taser oleh %s! Lumpuh selama 8 detik.", oName);
            Hud_Notify(playerid, "warning", "Sengatan Taser", msg, 4500);
            return 1;
        }
    }

    // 2. Rekam damage_logs (throttle 1500ms per korban agar bebas spam DB)
    if (Db_IsConnected() && amount >= 1.0)
    {
        new now = GetTickCount();
        if (now - gFacP2C[playerid][fp2cLastDmgLogTick] >= 1500)
        {
            gFacP2C[playerid][fp2cLastDmgLogTick] = now;
            new issuerCid = 0, issuerName[33];
            if (issuerid != INVALID_PLAYER_ID && IsPlayerConnected(issuerid) && gPlayer[issuerid][pLoggedIn])
            {
                issuerCid = gPlayer[issuerid][pCharId];
                Player_GetRpName(issuerid, issuerName, sizeof(issuerName));
            }
            else
            {
                format(issuerName, sizeof(issuerName), "Lingkungan");
            }
            static q[320];
            mysql_format(gDbHandle, q, sizeof(q),
                "INSERT INTO damage_logs (victim_char_id, issuer_char_id, issuer_name, weapon_id, body_part, damage_amount) " \
                "VALUES (%d, NULLIF(%d, 0), '%e', %d, %d, %f)",
                gPlayer[playerid][pCharId], issuerCid, issuerName, _:weaponid, bodypart, amount);
            mysql_tquery(gDbHandle, q);
        }
    }
    return 0;
}

// =========================================================================
// Tick 1 Detik (Taser Stun Release + Tandu Sync) & Tick 250ms (Spike Strip)
// =========================================================================
stock FacP2C_OnSecondTick()
{
    for (new idx = 0; idx < gConnectedCount; idx++)
    {
        new p = gConnectedPlayers[idx];
        if (!IsPlayerConnected(p) || !gPlayer[p][pLoggedIn]) continue;

        if (gFacP2C[p][fp2cTaserStunSec] > 0)
        {
            gFacP2C[p][fp2cTaserStunSec]--;
            if (gFacP2C[p][fp2cTaserStunSec] <= 0)
            {
                if (!gPlayer[p][pKnockedDown] && !gFactionPlayer[p][fpCuffed])
                {
                    ClearAnimations(p);
                    TogglePlayerControllable(p, true);
                }
                Hud_SendToast(p, "info", "Taser", "Efek sengatan Taser telah mereda.", 2800);
            }
        }

        // Sinkron posisi pasien yang sedang ditandu petugas EMS
        new pat = gFacP2C[p][fp2cCarryPatient];
        if (pat != INVALID_PLAYER_ID)
        {
            if (!IsPlayerConnected(pat) || !gPlayer[pat][pLoggedIn] || IsPlayerInAnyVehicle(p) || gPlayer[p][pKnockedDown])
            {
                FacP2C_ReleaseTandu(p);
            }
            else
            {
                new Float:ex, Float:ey, Float:ez, Float:ea;
                GetPlayerPos(p, ex, ey, ez);
                GetPlayerFacingAngle(p, ea);
                new Float:px = ex + (1.15 * floatsin(-ea, degrees));
                new Float:py = ey + (1.15 * floatcos(-ea, degrees));
                SetPlayerInterior(pat, GetPlayerInterior(p));
                SetPlayerVirtualWorld(pat, GetPlayerVirtualWorld(p));
                SetPlayerPos(pat, px, py, ez + 0.15);
                SetPlayerFacingAngle(pat, ea);
                ApplyAnimation(pat, "BEACH", "bather", 4.1, true, false, false, true, 0, SYNC_ALL);
                if (IsValidDynamicObject(gFacP2C[p][fp2cTanduObj]))
                {
                    SetDynamicObjectPos(gFacP2C[p][fp2cTanduObj], px, py, ez - 0.55);
                    SetDynamicObjectRot(gFacP2C[p][fp2cTanduObj], 0.0, 0.0, ea);
                }
            }
        }
    }
}

stock FacP2C_CheckSpikes(playerid)
{
    if (!IsPlayerConnected(playerid) || GetPlayerState(playerid) != PLAYER_STATE_DRIVER) return;
    new now = GetTickCount();
    if (now - gFacP2C[playerid][fp2cLastSpikeTick] < 3000) return;
    new vid = GetPlayerVehicleID(playerid);
    if (vid <= 0 || vid >= MAX_VEHICLES) return;

    new Float:vx, Float:vy, Float:vz;
    GetVehiclePos(vid, vx, vy, vz);
    for (new i = 0; i < FAC2C_MAX_BARRICADES; i++)
    {
        if (!gFacBarricades[i][fbActive] || gFacBarricades[i][fbModel] != FAC2C_MODEL_SPIKE) continue;
        if (VectorSize(vx - gFacBarricades[i][fbX], vy - gFacBarricades[i][fbY], vz - gFacBarricades[i][fbZ]) <= 2.6)
        {
            gFacP2C[playerid][fp2cLastSpikeTick] = now;
            new VEHICLE_PANEL_STATUS:panels, VEHICLE_DOOR_STATUS:doors, VEHICLE_LIGHT_STATUS:lights, VEHICLE_TYRE_STATUS:tires;
            GetVehicleDamageStatus(vid, panels, doors, lights, tires);
            UpdateVehicleDamageStatus(vid, panels, doors, lights, VEHICLE_TYRE_STATUS:15);
            Hud_Notify(playerid, "error", "Spike Strip SAPD", "Kendaraan Anda melindas Spike Strip polisi! Seluruh ban bocor.", 4200);
            break;
        }
    }
}

// =========================================================================
// Barikade Fisik SAPD (/cone, /roadblock, /spike + ox_target removal)
// =========================================================================
static stock bool:FacP2C_SpawnBarricade(playerid, modelId, const label[])
{
    if (gPlayer[playerid][pFactionId] != FACTION_SAPD || !gFactionPlayer[playerid][fpDuty])
    {
        Hud_Notify(playerid, "error", "Barikade SAPD", "Khusus petugas SAPD yang sedang ON DUTY.", 3600);
        return false;
    }
    if (IsPlayerInAnyVehicle(playerid) || GetPlayerInterior(playerid) != 0)
    {
        Hud_Notify(playerid, "warning", "Barikade SAPD", "Turun dari kendaraan di jalan terbuka untuk memasang barikade.", 3600);
        return false;
    }
    new freeIdx = -1;
    for (new i = 0; i < FAC2C_MAX_BARRICADES; i++)
    {
        if (!gFacBarricades[i][fbActive]) { freeIdx = i; break; }
    }
    if (freeIdx == -1)
    {
        Hud_Notify(playerid, "error", "Barikade SAPD", "Batas maksimal barikade aktif (48) telah tercapai.", 3800);
        return false;
    }

    new Float:px, Float:py, Float:pz, Float:pa;
    GetPlayerPos(playerid, px, py, pz);
    GetPlayerFacingAngle(playerid, pa);
    new Float:ox = px + (1.4 * floatsin(-pa, degrees));
    new Float:oy = py + (1.4 * floatcos(-pa, degrees));
    new Float:oz = (modelId == FAC2C_MODEL_SPIKE) ? (pz - 0.92) : (pz - 0.65);

    gFacBarricades[freeIdx][fbActive] = true;
    gFacBarricades[freeIdx][fbModel] = modelId;
    gFacBarricades[freeIdx][fbOwnerPid] = playerid;
    gFacBarricades[freeIdx][fbX] = ox;
    gFacBarricades[freeIdx][fbY] = oy;
    gFacBarricades[freeIdx][fbZ] = pz;
    gFacBarricades[freeIdx][fbObjId] = CreateDynamicObject(modelId, ox, oy, oz, 0.0, 0.0, pa, GetPlayerVirtualWorld(playerid), 0, -1, 90.0, 90.0);

    new msg[128];
    format(msg, sizeof(msg), "%s berhasil dipasang. Bidik objek (ALT + RMB) atau ketik /delbarricade untuk membongkar.", label);
    Hud_SendToast(playerid, "success", "Barikade SAPD", msg, 3800);
    return true;
}

stock bool:FacP2C_RemoveNearestBarricade(playerid, Float:hx = 0.0, Float:hy = 0.0, Float:hz = 0.0, bool:useHitPos = false)
{
    if (gPlayer[playerid][pFactionId] != FACTION_SAPD || !gFactionPlayer[playerid][fpDuty])
    {
        Hud_Notify(playerid, "error", "Barikade SAPD", "Hanya petugas SAPD ON DUTY yang dapat membongkar barikade.", 3600);
        return false;
    }
    new Float:refX, Float:refY, Float:refZ;
    if (useHitPos) { refX = hx; refY = hy; refZ = hz; }
    else GetPlayerPos(playerid, refX, refY, refZ);

    new best = -1, Float:bestD = 5.0;
    for (new i = 0; i < FAC2C_MAX_BARRICADES; i++)
    {
        if (!gFacBarricades[i][fbActive]) continue;
        new Float:d = VectorSize(refX - gFacBarricades[i][fbX], refY - gFacBarricades[i][fbY], refZ - gFacBarricades[i][fbZ]);
        if (d < bestD) { bestD = d; best = i; }
    }
    if (best == -1)
    {
        Hud_Notify(playerid, "warning", "Barikade SAPD", "Tidak ada barikade polisi di sekitar Anda.", 3400);
        return false;
    }
    if (IsValidDynamicObject(gFacBarricades[best][fbObjId])) DestroyDynamicObject(gFacBarricades[best][fbObjId]);
    gFacBarricades[best][fbObjId] = STREAMER_TAG_OBJECT:INVALID_STREAMER_ID;
    gFacBarricades[best][fbActive] = false;
    Hud_SendToast(playerid, "info", "Barikade SAPD", "Barikade berhasil dibongkar.", 2800);
    return true;
}

// =========================================================================
// Pemusnahan Barang Bukti SAPD (/melt & ox_target Tungku Insinerator)
// =========================================================================
stock bool:FacP2C_StartMeltEvidence(playerid)
{
    if (gPlayer[playerid][pFactionId] != FACTION_SAPD || !gFactionPlayer[playerid][fpDuty])
    {
        Hud_Notify(playerid, "error", "Pemusnahan Bukti", "Khusus petugas SAPD yang sedang ON DUTY.", 3800);
        return false;
    }
    if (!IsPlayerInRangeOfPoint(playerid, 6.0, FAC2C_MELT_X, FAC2C_MELT_Y, FAC2C_MELT_Z))
    {
        Hud_Notify(playerid, "warning", "Pemusnahan Bukti", "Dekati Tungku Insinerator SAPD terlebih dahulu.", 3800);
        return false;
    }
    if (gFacP2C[playerid][fp2cMeltActive] || gPlayer[playerid][pProgressActive] || Inv_IsTxBusy(playerid))
    {
        Hud_Notify(playerid, "warning", "Pemusnahan Bukti", "Tunggu proses sebelumnya selesai.", 3200);
        return false;
    }

    new illegalCount = 0;
    for (new s = 0; s < INV_MAX_SLOTS; s++)
    {
        new iid = gPlayerInv[playerid][s][invItemId];
        if (iid > 0 && gPlayerInv[playerid][s][invQty] > 0 && FacP2C_IsIllegalEvidenceItem(iid))
        {
            illegalCount += gPlayerInv[playerid][s][invQty];
        }
    }
    if (illegalCount <= 0)
    {
        Hud_Notify(playerid, "info", "Pemusnahan Bukti", "Tidak ada barang bukti ilegal di dalam tas Anda untuk dimusnahkan.", 4000);
        return false;
    }

    gFacP2C[playerid][fp2cMeltActive] = true;
    ApplyAnimation(playerid, "BOMBER", "BOM_Plant", 4.1, true, false, false, false, 0, SYNC_ALL);
    Hud_StartProgress(playerid, "Memusnahkan Barang Bukti Ilegal...", FAC2C_MELT_DURATION_MS, false);
    gFacP2C[playerid][fp2cMeltTimer] = SetTimerEx("OnFac2CMeltTimer", FAC2C_MELT_DURATION_MS, false,
        "ii", playerid, gFacP2C[playerid][fp2cSessionSeq]);
    return true;
}

public OnFac2CMeltTimer(playerid, seq)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS) return 1;
    gFacP2C[playerid][fp2cMeltTimer] = -1;
    if (!IsPlayerConnected(playerid) || gFacP2C[playerid][fp2cSessionSeq] != seq || !gFacP2C[playerid][fp2cMeltActive]) return 1;

    gFacP2C[playerid][fp2cMeltActive] = false;
    ClearAnimations(playerid);
    Hud_StopProgress(playerid, false);

    if (!IsPlayerInRangeOfPoint(playerid, 6.5, FAC2C_MELT_X, FAC2C_MELT_Y, FAC2C_MELT_Z) || gPlayer[playerid][pKnockedDown])
    {
        Hud_Notify(playerid, "warning", "Pemusnahan Bukti", "Proses dibatalkan karena Anda menjauh dari tungku.", 3800);
        return 1;
    }

    new destroyed = 0;
    for (new s = 0; s < INV_MAX_SLOTS; s++)
    {
        new iid = gPlayerInv[playerid][s][invItemId];
        if (iid > 0 && gPlayerInv[playerid][s][invQty] > 0 && FacP2C_IsIllegalEvidenceItem(iid))
        {
            destroyed += gPlayerInv[playerid][s][invQty];
            gPlayerInv[playerid][s][invItemId] = 0;
            gPlayerInv[playerid][s][invQty] = 0;
        }
    }
    if (destroyed <= 0) return 1;

    if (Db_IsConnected() && gPlayer[playerid][pCharId] > 0)
    {
        new q[320];
        mysql_format(gDbHandle, q, sizeof(q),
            "DELETE FROM character_inventory WHERE character_id = %d AND item_id IN (15,16,17,18,72,73,93,94,95,97,98,99,110)",
            gPlayer[playerid][pCharId]);
        mysql_tquery(gDbHandle, q);
        Inv_LoadFromDb(playerid);
    }

    new pName[MAX_PLAYER_NAME + 1], sum[160], msg[144];
    Player_GetRpName(playerid, pName, sizeof(pName));
    format(sum, sizeof(sum), "Memusnahkan %d unit barang bukti ilegal di Tungku Insinerator SAPD", destroyed);
    gFactionPlayer[playerid][fpShiftActionCount]++;
    FactionCore_LogDutyActivity(FACTION_SAPD, playerid, "service", sum, 0);
    Db_AuditLog("faction", "sapd_melt", gPlayer[playerid][pUserId], gPlayer[playerid][pCharId], 0, 0, sum);
    format(msg, sizeof(msg), "%d unit barang bukti ilegal berhasil dimusnahkan dan tercatat di audit SAPD.", destroyed);
    Hud_Notify(playerid, "success", "Pemusnahan Bukti", msg, 5000);
    return 1;
}

// =========================================================================
// MDC Lanjutan (Warrants, Charges, Bulletins, Crime Broadcasts)
// =========================================================================
stock FacP2C_PushCrimeBroadcast(const title[], const message[], const severity[], Float:x = 0.0, Float:y = 0.0, Float:z = 0.0)
{
    if (!Db_IsConnected()) return;
    new cleanTitle[96], cleanMsg[220], cleanSev[16];
    Econ_SanitizeText(title, cleanTitle, sizeof(cleanTitle));
    Econ_SanitizeText(message, cleanMsg, sizeof(cleanMsg));
    Econ_SanitizeText(severity, cleanSev, sizeof(cleanSev));
    if (cleanSev[0] == '\0') format(cleanSev, sizeof(cleanSev), "high");

    static q[512];
    mysql_format(gDbHandle, q, sizeof(q),
        "INSERT INTO mdc_crime_broadcasts (title, message, severity, pos_x, pos_y, pos_z) VALUES ('%e', '%e', '%e', %f, %f, %f)",
        cleanTitle, cleanMsg, cleanSev, x, y, z);
    mysql_tquery(gDbHandle, q);
}

stock FacP2C_SendMdcAll(playerid)
{
    if (!IsPlayerConnected(playerid) || !gPlayer[playerid][pFactionUiOpen] || !Db_IsConnected()) return;
    new seq = gFacP2C[playerid][fp2cSessionSeq];
    mysql_tquery(gDbHandle,
        "SELECT id, target_char_id, target_name, issuer_name, reason, status, DATE_FORMAT(created_at, '%%d/%%m %%H:%%i') AS ts " \
        "FROM mdc_warrants WHERE status = 'active' ORDER BY id DESC LIMIT 10",
        "OnFac2CMdcWarrantsLoaded", "ii", playerid, seq);
    mysql_tquery(gDbHandle,
        "SELECT id, target_name, issuer_name, description, fine_amount, jail_minutes, DATE_FORMAT(created_at, '%%d/%%m %%H:%%i') AS ts " \
        "FROM mdc_charges WHERE active = 1 ORDER BY id DESC LIMIT 10",
        "OnFac2CMdcChargesLoaded", "ii", playerid, seq);
    mysql_tquery(gDbHandle,
        "SELECT id, issuer_name, suspect_name, title, LEFT(content, 120) AS body, DATE_FORMAT(created_at, '%%d/%%m %%H:%%i') AS ts " \
        "FROM mdc_bulletins WHERE active = 1 ORDER BY id DESC LIMIT 8",
        "OnFac2CMdcBulletinsLoaded", "ii", playerid, seq);
    mysql_tquery(gDbHandle,
        "SELECT id, title, LEFT(message, 120) AS msg, severity, pos_x, pos_y, pos_z, DATE_FORMAT(created_at, '%%d/%%m %%H:%%i') AS ts " \
        "FROM mdc_crime_broadcasts ORDER BY id DESC LIMIT 8",
        "OnFac2CMdcBroadcastsLoaded", "ii", playerid, seq);
}

public OnFac2CMdcWarrantsLoaded(playerid, seq)
{
    if (!IsPlayerConnected(playerid) || gFacP2C[playerid][fp2cSessionSeq] != seq || !gPlayer[playerid][pFactionUiOpen]) return 1;
    static json[2400];
    format(json, sizeof(json), "{\"items\":[");
    new rows = cache_num_rows();
    for (new r = 0; r < rows; r++)
    {
        new id, tcid, tName[33], iName[33], rsn[160], ts[20];
        new escT[48], escI[48], escR[192], row[320];
        cache_get_value_name_int(r, "id", id);
        cache_get_value_name_int(r, "target_char_id", tcid);
        cache_get_value_name(r, "target_name", tName, sizeof(tName));
        cache_get_value_name(r, "issuer_name", iName, sizeof(iName));
        cache_get_value_name(r, "reason", rsn, sizeof(rsn));
        cache_get_value_name(r, "ts", ts, sizeof(ts));
        Admin_JsonEscape(tName, escT, sizeof(escT));
        Admin_JsonEscape(iName, escI, sizeof(escI));
        Admin_JsonEscape(rsn, escR, sizeof(escR));
        format(row, sizeof(row), "%s{\"id\":%d,\"cid\":%d,\"target\":\"%s\",\"issuer\":\"%s\",\"reason\":\"%s\",\"ts\":\"%s\"}",
            r > 0 ? "," : "", id, tcid, escT, escI, escR, ts);
        if (strlen(json) + strlen(row) + 6 >= sizeof(json)) break;
        strcat(json, row, sizeof(json));
    }
    strcat(json, "]}", sizeof(json));
    CEF_EmitEvent(playerid, BROWSER_ID_FACTION, "faction:mdc_warrants", CEF_STR(json));
    return 1;
}

public OnFac2CMdcChargesLoaded(playerid, seq)
{
    if (!IsPlayerConnected(playerid) || gFacP2C[playerid][fp2cSessionSeq] != seq || !gPlayer[playerid][pFactionUiOpen]) return 1;
    static json[2400];
    format(json, sizeof(json), "{\"items\":[");
    new rows = cache_num_rows();
    for (new r = 0; r < rows; r++)
    {
        new id, fine, jail, tName[33], iName[33], desc[160], ts[20];
        new escT[48], escI[48], escD[192], row[320];
        cache_get_value_name_int(r, "id", id);
        cache_get_value_name_int(r, "fine_amount", fine);
        cache_get_value_name_int(r, "jail_minutes", jail);
        cache_get_value_name(r, "target_name", tName, sizeof(tName));
        cache_get_value_name(r, "issuer_name", iName, sizeof(iName));
        cache_get_value_name(r, "description", desc, sizeof(desc));
        cache_get_value_name(r, "ts", ts, sizeof(ts));
        Admin_JsonEscape(tName, escT, sizeof(escT));
        Admin_JsonEscape(iName, escI, sizeof(escI));
        Admin_JsonEscape(desc, escD, sizeof(escD));
        format(row, sizeof(row), "%s{\"id\":%d,\"target\":\"%s\",\"issuer\":\"%s\",\"desc\":\"%s\",\"fine\":%d,\"jail\":%d,\"ts\":\"%s\"}",
            r > 0 ? "," : "", id, escT, escI, escD, fine, jail, ts);
        if (strlen(json) + strlen(row) + 6 >= sizeof(json)) break;
        strcat(json, row, sizeof(json));
    }
    strcat(json, "]}", sizeof(json));
    CEF_EmitEvent(playerid, BROWSER_ID_FACTION, "faction:mdc_charges", CEF_STR(json));
    return 1;
}

public OnFac2CMdcBulletinsLoaded(playerid, seq)
{
    if (!IsPlayerConnected(playerid) || gFacP2C[playerid][fp2cSessionSeq] != seq || !gPlayer[playerid][pFactionUiOpen]) return 1;
    static json[2400];
    format(json, sizeof(json), "{\"items\":[");
    new rows = cache_num_rows();
    for (new r = 0; r < rows; r++)
    {
        new id, iName[33], susp[49], title[97], body[128], ts[20];
        new escI[48], escS[64], escT[120], escB[160], row[384];
        cache_get_value_name_int(r, "id", id);
        cache_get_value_name(r, "issuer_name", iName, sizeof(iName));
        cache_get_value_name(r, "suspect_name", susp, sizeof(susp));
        cache_get_value_name(r, "title", title, sizeof(title));
        cache_get_value_name(r, "body", body, sizeof(body));
        cache_get_value_name(r, "ts", ts, sizeof(ts));
        Admin_JsonEscape(iName, escI, sizeof(escI));
        Admin_JsonEscape(susp, escS, sizeof(escS));
        Admin_JsonEscape(title, escT, sizeof(escT));
        Admin_JsonEscape(body, escB, sizeof(escB));
        format(row, sizeof(row), "%s{\"id\":%d,\"issuer\":\"%s\",\"suspect\":\"%s\",\"title\":\"%s\",\"body\":\"%s\",\"ts\":\"%s\"}",
            r > 0 ? "," : "", id, escI, escS, escT, escB, ts);
        if (strlen(json) + strlen(row) + 6 >= sizeof(json)) break;
        strcat(json, row, sizeof(json));
    }
    strcat(json, "]}", sizeof(json));
    CEF_EmitEvent(playerid, BROWSER_ID_FACTION, "faction:mdc_bulletins", CEF_STR(json));
    return 1;
}

public OnFac2CMdcBroadcastsLoaded(playerid, seq)
{
    if (!IsPlayerConnected(playerid) || gFacP2C[playerid][fp2cSessionSeq] != seq || !gPlayer[playerid][pFactionUiOpen]) return 1;
    static json[2400];
    format(json, sizeof(json), "{\"items\":[");
    new rows = cache_num_rows();
    for (new r = 0; r < rows; r++)
    {
        new id, title[97], msg[128], sev[16], ts[20];
        new Float:bx, Float:by, Float:bz;
        new escT[120], escM[160], escS[24], row[384];
        cache_get_value_name_int(r, "id", id);
        cache_get_value_name(r, "title", title, sizeof(title));
        cache_get_value_name(r, "msg", msg, sizeof(msg));
        cache_get_value_name(r, "severity", sev, sizeof(sev));
        cache_get_value_name_float(r, "pos_x", bx);
        cache_get_value_name_float(r, "pos_y", by);
        cache_get_value_name_float(r, "pos_z", bz);
        cache_get_value_name(r, "ts", ts, sizeof(ts));
        Admin_JsonEscape(title, escT, sizeof(escT));
        Admin_JsonEscape(msg, escM, sizeof(escM));
        Admin_JsonEscape(sev, escS, sizeof(escS));
        format(row, sizeof(row), "%s{\"id\":%d,\"title\":\"%s\",\"msg\":\"%s\",\"severity\":\"%s\",\"x\":%.1f,\"y\":%.1f,\"z\":%.1f,\"ts\":\"%s\"}",
            r > 0 ? "," : "", id, escT, escM, escS, bx, by, bz, ts);
        if (strlen(json) + strlen(row) + 6 >= sizeof(json)) break;
        strcat(json, row, sizeof(json));
    }
    strcat(json, "]}", sizeof(json));
    CEF_EmitEvent(playerid, BROWSER_ID_FACTION, "faction:mdc_broadcasts", CEF_STR(json));
    return 1;
}

// =========================================================================
// Inspeksi Luka Medis (damage_logs -> CEF Faction Tab dlog)
// =========================================================================
stock FacP2C_OpenDamageLogs(viewerid, targetid)
{
    if (!IsPlayerConnected(viewerid) || !gPlayer[viewerid][pLoggedIn] || !Db_IsConnected()) return 0;
    if (targetid < 0 || targetid >= MAX_PLAYERS || !IsPlayerConnected(targetid) || !gPlayer[targetid][pLoggedIn] || gPlayer[targetid][pCharId] <= 0)
    {
        Hud_Notify(viewerid, "error", "Inspeksi Luka", "Target warga tidak ditemukan atau belum masuk kota.", 3800);
        return 0;
    }
    CallLocalFunction("FactionCef_OpenDlogTab", "ii", viewerid, targetid);
    return 1;
}

stock FacP2C_FetchDamageLogs(viewerid, targetid)
{
    if (!IsPlayerConnected(viewerid) || !gPlayer[viewerid][pFactionUiOpen] || !Db_IsConnected()) return;
    if (targetid < 0 || targetid >= MAX_PLAYERS || !IsPlayerConnected(targetid) || gPlayer[targetid][pCharId] <= 0) return;
    new q[256];
    mysql_format(gDbHandle, q, sizeof(q),
        "SELECT id, issuer_name, weapon_id, body_part, damage_amount, DATE_FORMAT(created_at, '%%d/%%m %%H:%%i') AS ts " \
        "FROM damage_logs WHERE victim_char_id = %d ORDER BY id DESC LIMIT 12",
        gPlayer[targetid][pCharId]);
    mysql_tquery(gDbHandle, q, "OnFac2CDlogLoaded", "iiii",
        viewerid, gFacP2C[viewerid][fp2cSessionSeq], targetid, gPlayer[targetid][pCharId]);
}

public OnFac2CDlogLoaded(viewerid, seq, targetid, targetCharId)
{
    if (!IsPlayerConnected(viewerid) || gFacP2C[viewerid][fp2cSessionSeq] != seq || !gPlayer[viewerid][pFactionUiOpen]) return 1;
    new tName[MAX_PLAYER_NAME + 1] = "Warga", escT[48], Float:hp = 100.0, Float:ap = 0.0, bool:ko = false;
    if (targetid >= 0 && targetid < MAX_PLAYERS && IsPlayerConnected(targetid) && gPlayer[targetid][pCharId] == targetCharId)
    {
        Player_GetRpName(targetid, tName, sizeof(tName));
        GetPlayerHealth(targetid, hp);
        GetPlayerArmour(targetid, ap);
        ko = gPlayer[targetid][pKnockedDown];
    }
    Admin_JsonEscape(tName, escT, sizeof(escT));

    static json[2600];
    format(json, sizeof(json), "{\"targetPid\":%d,\"targetName\":\"%s\",\"hp\":%d,\"ap\":%d,\"ko\":%s,\"logs\":[",
        targetid, escT, floatround(hp), floatround(ap), ko ? "true" : "false");
    new rows = cache_num_rows();
    for (new r = 0; r < rows; r++)
    {
        new id, wid, bp, Float:dmg, iName[33], ts[20], bpName[28], wName[32], escI[48], escW[48], row[240];
        cache_get_value_name_int(r, "id", id);
        cache_get_value_name(r, "issuer_name", iName, sizeof(iName));
        cache_get_value_name_int(r, "weapon_id", wid);
        cache_get_value_name_int(r, "body_part", bp);
        cache_get_value_name_float(r, "damage_amount", dmg);
        cache_get_value_name(r, "ts", ts, sizeof(ts));
        FacP2C_GetBodypartName(bp, bpName, sizeof(bpName));
        if (wid == 0) format(wName, sizeof(wName), "Tangan Kosong");
        else if (wid == 49) format(wName, sizeof(wName), "Tabrakan Kendaraan");
        else if (wid == 54) format(wName, sizeof(wName), "Terjatuh");
        else GetWeaponName(WEAPON:wid, wName, sizeof(wName));
        if (wName[0] == '\0') format(wName, sizeof(wName), "Senjata #%d", wid);
        Admin_JsonEscape(iName, escI, sizeof(escI));
        Admin_JsonEscape(wName, escW, sizeof(escW));
        format(row, sizeof(row), "%s{\"id\":%d,\"issuer\":\"%s\",\"weapon\":\"%s\",\"part\":\"%s\",\"dmg\":%.1f,\"ts\":\"%s\"}",
            r > 0 ? "," : "", id, escI, escW, bpName, dmg, ts);
        if (strlen(json) + strlen(row) + 6 >= sizeof(json)) break;
        strcat(json, row, sizeof(json));
    }
    strcat(json, "]}", sizeof(json));
    CEF_EmitEvent(viewerid, BROWSER_ID_FACTION, "faction:dlog_state", CEF_STR(json));
    return 1;
}

// =========================================================================
// Blacklist Faksi (`faction_blacklists` + Auto-Block Invite)
// =========================================================================
stock FacP2C_SendBlacklist(playerid)
{
    if (!IsPlayerConnected(playerid) || !gPlayer[playerid][pFactionUiOpen] || !Db_IsConnected()) return;
    new fid = gPlayer[playerid][pFactionId];
    if (fid < 1 || fid > FACTION_MAX_ID) return;
    new q[512];
    mysql_format(gDbHandle, q, sizeof(q),
        "SELECT fb.id, fb.char_id, c.name AS target_name, fb.issuer_name, fb.reason, " \
        "IF(fb.expires_at IS NULL, 'Permanen', DATE_FORMAT(fb.expires_at, '%%d/%%m/%%Y %%H:%%i')) AS exp_str " \
        "FROM faction_blacklists fb JOIN characters c ON c.id = fb.char_id " \
        "WHERE fb.faction_id = %d AND fb.active = 1 AND (fb.expires_at IS NULL OR fb.expires_at > NOW()) " \
        "ORDER BY fb.id DESC LIMIT 12",
        fid);
    mysql_tquery(gDbHandle, q, "OnFac2CBlacklistLoaded", "iii", playerid, gFacP2C[playerid][fp2cSessionSeq], fid);
}

public OnFac2CBlacklistLoaded(playerid, seq, fid)
{
    if (!IsPlayerConnected(playerid) || gFacP2C[playerid][fp2cSessionSeq] != seq || !gPlayer[playerid][pFactionUiOpen] || gPlayer[playerid][pFactionId] != fid) return 1;
    static json[2600];
    format(json, sizeof(json), "{\"items\":[");
    new rows = cache_num_rows();
    for (new r = 0; r < rows; r++)
    {
        new id, cid, tName[33], iName[33], rsn[160], expStr[32];
        new escT[48], escI[48], escR[192], escE[48], row[340];
        cache_get_value_name_int(r, "id", id);
        cache_get_value_name_int(r, "char_id", cid);
        cache_get_value_name(r, "target_name", tName, sizeof(tName));
        cache_get_value_name(r, "issuer_name", iName, sizeof(iName));
        cache_get_value_name(r, "reason", rsn, sizeof(rsn));
        cache_get_value_name(r, "exp_str", expStr, sizeof(expStr));
        for (new k = 0; tName[k] != '\0'; k++) if (tName[k] == '_') tName[k] = ' ';
        Admin_JsonEscape(tName, escT, sizeof(escT));
        Admin_JsonEscape(iName, escI, sizeof(escI));
        Admin_JsonEscape(rsn, escR, sizeof(escR));
        Admin_JsonEscape(expStr, escE, sizeof(escE));
        format(row, sizeof(row), "%s{\"id\":%d,\"cid\":%d,\"target\":\"%s\",\"issuer\":\"%s\",\"reason\":\"%s\",\"expires\":\"%s\"}",
            r > 0 ? "," : "", id, cid, escT, escI, escR, escE);
        if (strlen(json) + strlen(row) + 6 >= sizeof(json)) break;
        strcat(json, row, sizeof(json));
    }
    strcat(json, "]}", sizeof(json));
    CEF_EmitEvent(playerid, BROWSER_ID_FACTION, "faction:blacklist", CEF_STR(json));
    return 1;
}

stock bool:FacP2C_AddBlacklist(issuerid, targetid, days, const rawReason[])
{
    new fid = gPlayer[issuerid][pFactionId];
    if (fid < 1 || fid > FACTION_MAX_ID || gPlayer[issuerid][pFactionRank] < FACTION_LEADER_RANK)
    {
        Faction_SendUiFeedback(issuerid, false, "Hanya Pimpinan Faksi (Rank 5+) yang dapat menambah Blacklist.");
        return false;
    }
    if (targetid < 0 || targetid >= MAX_PLAYERS || !IsPlayerConnected(targetid) || !gPlayer[targetid][pLoggedIn] || targetid == issuerid)
    {
        Faction_SendUiFeedback(issuerid, false, "Target warga tidak ditemukan atau tidak valid.");
        return false;
    }
    new cleanRsn[160];
    Econ_SanitizeText(rawReason, cleanRsn, sizeof(cleanRsn));
    if (strlen(cleanRsn) < 4)
    {
        Faction_SendUiFeedback(issuerid, false, "Alasan blacklist wajib minimal 4 karakter.");
        return false;
    }
    if (days < 0) days = 0;
    if (days > 365) days = 365;

    new issuerName[MAX_PLAYER_NAME + 1], targetName[MAX_PLAYER_NAME + 1];
    Player_GetRpName(issuerid, issuerName, sizeof(issuerName));
    Player_GetRpName(targetid, targetName, sizeof(targetName));

    // Keluarkan target jika masih berada di faksi ini
    if (gPlayer[targetid][pFactionId] == fid)
    {
        FactionCore_SetMemberFaction(targetid, FACTION_NONE, 0);
    }

    static q[512];
    if (days > 0)
    {
        mysql_format(gDbHandle, q, sizeof(q),
            "INSERT INTO faction_blacklists (char_id, faction_id, issuer_char_id, issuer_name, issuer_rank, reason, expires_at, active) " \
            "VALUES (%d, %d, %d, '%e', %d, '%e', DATE_ADD(NOW(), INTERVAL %d DAY), 1)",
            gPlayer[targetid][pCharId], fid, gPlayer[issuerid][pCharId], issuerName, gPlayer[issuerid][pFactionRank], cleanRsn, days);
    }
    else
    {
        mysql_format(gDbHandle, q, sizeof(q),
            "INSERT INTO faction_blacklists (char_id, faction_id, issuer_char_id, issuer_name, issuer_rank, reason, expires_at, active) " \
            "VALUES (%d, %d, %d, '%e', %d, '%e', NULL, 1)",
            gPlayer[targetid][pCharId], fid, gPlayer[issuerid][pCharId], issuerName, gPlayer[issuerid][pFactionRank], cleanRsn);
    }
    mysql_tquery(gDbHandle, q);

    new msg[180], sum[180];
    format(msg, sizeof(msg), "%s dimasukkan ke Blacklist %s (%d hari | 0=Permanen). Alasan: %s", targetName, gFactions[fid][fdTag], days, cleanRsn);
    format(sum, sizeof(sum), "Blacklist %s di faksi #%d (%d hari): %s", targetName, fid, days, cleanRsn);
    Db_AuditLog("faction", "blacklist_add", gPlayer[issuerid][pUserId], gPlayer[issuerid][pCharId], gPlayer[targetid][pUserId], gPlayer[targetid][pCharId], sum);
    Faction_SendUiFeedback(issuerid, true, msg);
    format(msg, sizeof(msg), "Anda masuk daftar Blacklist Faksi %s. Alasan: %s", gFactions[fid][fdName], cleanRsn);
    Hud_Notify(targetid, "error", "Blacklist Faksi", msg, 6000);
    if (gPlayer[issuerid][pFactionUiOpen]) FacP2C_SendBlacklist(issuerid);
    return true;
}

stock bool:FacP2C_RevokeBlacklist(issuerid, blId)
{
    new fid = gPlayer[issuerid][pFactionId];
    if (fid < 1 || fid > FACTION_MAX_ID || gPlayer[issuerid][pFactionRank] < FACTION_LEADER_RANK)
    {
        Faction_SendUiFeedback(issuerid, false, "Hanya Pimpinan Faksi (Rank 5+) yang dapat mencabut Blacklist.");
        return false;
    }
    if (blId <= 0 || !Db_IsConnected()) return false;
    new q[224];
    mysql_format(gDbHandle, q, sizeof(q),
        "UPDATE faction_blacklists SET active = 0, revoked_at = NOW(), revoked_by_char_id = %d WHERE id = %d AND faction_id = %d AND active = 1",
        gPlayer[issuerid][pCharId], blId, fid);
    mysql_tquery(gDbHandle, q);
    Faction_SendUiFeedback(issuerid, true, "Status Blacklist warga telah dicabut.");
    if (gPlayer[issuerid][pFactionUiOpen]) FacP2C_SendBlacklist(issuerid);
    return true;
}

// Dipanggil dari CMD:invite -> menolak rekrutmen otomatis jika target sedang ter-blacklist aktif
stock FacP2C_TryInviteWithBlacklistCheck(leaderid, targetid, fid)
{
    if (!Db_IsConnected())
    {
        FactionCore_SetMemberFaction(targetid, fid, FACTION_MIN_RANK);
        return 1;
    }
    new q[448];
    mysql_format(gDbHandle, q, sizeof(q),
        "SELECT id, reason, IF(expires_at IS NULL, 'Permanen', DATE_FORMAT(expires_at, '%%d/%%m/%%Y %%H:%%i')) AS exp_str " \
        "FROM faction_blacklists WHERE char_id = %d AND faction_id = %d AND active = 1 AND (expires_at IS NULL OR expires_at > NOW()) " \
        "ORDER BY id DESC LIMIT 1",
        gPlayer[targetid][pCharId], fid);
    mysql_tquery(gDbHandle, q, "OnFac2CInviteBlacklistChecked", "iiiii",
        leaderid, gFacP2C[leaderid][fp2cSessionSeq], targetid, gPlayer[targetid][pCharId], fid);
    return 1;
}

public OnFac2CInviteBlacklistChecked(leaderid, leaderSeq, targetid, targetCharId, fid)
{
    if (!IsPlayerConnected(leaderid) || gFacP2C[leaderid][fp2cSessionSeq] != leaderSeq) return 1;
    if (!IsPlayerConnected(targetid) || !gPlayer[targetid][pLoggedIn] || gPlayer[targetid][pCharId] != targetCharId)
    {
        Hud_Notify(leaderid, "error", "Rekrutmen Faksi", "Target sudah keluar dari kota.", 3600);
        return 1;
    }
    if (cache_num_rows() > 0)
    {
        new rsn[160], expStr[32], msg[220];
        cache_get_value_name(0, "reason", rsn, sizeof(rsn));
        cache_get_value_name(0, "exp_str", expStr, sizeof(expStr));
        format(msg, sizeof(msg), "Rekrutmen DITOLAK! Target sedang dalam Blacklist %s (Berakhir: %s) — Alasan: %s",
            gFactions[fid][fdTag], expStr, rsn);
        Hud_Notify(leaderid, "error", "Diblokir Blacklist", msg, 6200);
        Hud_SendToast(targetid, "error", "Blacklist Faksi", msg, 5500);
        return 1;
    }
    if (gPlayer[targetid][pFactionId] != FACTION_NONE)
    {
        Hud_Notify(leaderid, "warning", "Faksi", "Pemain tersebut sudah tergabung di faksi lain.", 3800);
        return 1;
    }

    FactionCore_SetMemberFaction(targetid, fid, FACTION_MIN_RANK);
    new tName[MAX_PLAYER_NAME + 1], msg[144];
    Player_GetRpName(targetid, tName, sizeof(tName));
    format(msg, sizeof(msg), "%s resmi bergabung ke %s (Rank 1).", tName, gFactions[fid][fdName]);
    Hud_Notify(leaderid, "success", "Rekrutmen Faksi", msg, 4200);
    format(msg, sizeof(msg), "Selamat! Anda diterima di %s. Ketik /faksi untuk membuka panel & GPS markas.", gFactions[fid][fdName]);
    Hud_Notify(targetid, "success", "Diterima Faksi", msg, 5200);
    return 1;
}

// =========================================================================
// 18 Resep Lounge Pedagang (Cek Tas atau Brankas Faksi #5 + Progress Bar)
// =========================================================================
stock bool:FacP2C_StartLoungeCook(playerid, recipeIdx)
{
    if (gPlayer[playerid][pFactionId] != FACTION_PEDAGANG || !gFactionPlayer[playerid][fpDuty])
    {
        Faction_SendUiFeedback(playerid, false, "Dapur Lounge khusus Pedagang yang sedang ON DUTY.");
        return false;
    }
    if (recipeIdx < 0 || recipeIdx >= FAC2C_LOUNGE_RECIPE_COUNT)
    {
        Faction_SendUiFeedback(playerid, false, "Resep Lounge tidak valid (0..17).");
        return false;
    }
    if (!IsPlayerInRangeOfPoint(playerid, 24.0, gFactions[FACTION_PEDAGANG][fdDutyX], gFactions[FACTION_PEDAGANG][fdDutyY], gFactions[FACTION_PEDAGANG][fdDutyZ])
        && !IsPlayerInRangeOfPoint(playerid, 24.0, FACTION_PEDAGANG_KITCHEN_X, FACTION_PEDAGANG_KITCHEN_Y, FACTION_PEDAGANG_KITCHEN_Z))
    {
        Faction_SendUiFeedback(playerid, false, "Beradalah di area Dapur Restoran / Lounge Pedagang (<= 24m).");
        return false;
    }
    if (gFacP2C[playerid][fp2cCookActive] || gPlayer[playerid][pProgressActive] || Inv_IsTxBusy(playerid))
    {
        Faction_SendUiFeedback(playerid, false, "Tunggu proses meracik sebelumnya selesai.");
        return false;
    }

    // 1. Cek apakah semua bahan tersedia di Tas pribadi terlebih dahulu
    new bool:bagReady = true;
    for (new i = 0; i < gLoungeRecipes[recipeIdx][lrIngCount]; i++)
    {
        if (Inv_CountItem(playerid, gLoungeRecipes[recipeIdx][lrIngId][i]) < gLoungeRecipes[recipeIdx][lrIngQty][i])
        {
            bagReady = false;
            break;
        }
    }

    if (bagReady)
    {
        FacP2C_BeginLoungeCookTimer(playerid, recipeIdx, false, 0);
        return true;
    }

    // 2. Jika kurang di tas, periksa ketersediaan di Brankas Faksi Pedagang (owner_type='faction', owner_id=5)
    if (!Db_IsConnected())
    {
        Faction_SendUiFeedback(playerid, false, "Bahan masakan di tas Anda belum mencukupi.");
        return false;
    }
    new q[384];
    mysql_format(gDbHandle, q, sizeof(q),
        "SELECT s.id AS sid, si.item_id, SUM(si.quantity) AS qty " \
        "FROM storages s LEFT JOIN storage_items si ON si.storage_id = s.id " \
        "WHERE s.owner_type = 'faction' AND s.owner_id = %d GROUP BY s.id, si.item_id",
        FACTION_PEDAGANG);
    mysql_tquery(gDbHandle, q, "OnFac2CLoungeVaultChecked", "iii", playerid, gFacP2C[playerid][fp2cSessionSeq], recipeIdx);
    return true;
}

public OnFac2CLoungeVaultChecked(playerid, seq, recipeIdx)
{
    if (!IsPlayerConnected(playerid) || gFacP2C[playerid][fp2cSessionSeq] != seq || recipeIdx < 0 || recipeIdx >= FAC2C_LOUNGE_RECIPE_COUNT) return 1;
    new rows = cache_num_rows(), sid = 0;
    new ingHave[4];
    for (new r = 0; r < rows; r++)
    {
        new curSid = 0, iid = 0, qty = 0;
        cache_get_value_name_int(r, "sid", curSid);
        if (curSid > 0) sid = curSid;
        new bool:isNull = false;
        cache_is_value_name_null(r, "item_id", isNull);
        if (!isNull)
        {
            cache_get_value_name_int(r, "item_id", iid);
            cache_get_value_name_int(r, "qty", qty);
            for (new i = 0; i < gLoungeRecipes[recipeIdx][lrIngCount]; i++)
            {
                if (gLoungeRecipes[recipeIdx][lrIngId][i] == iid) ingHave[i] += qty;
            }
        }
    }
    new bool:vaultReady = (sid > 0);
    for (new i = 0; i < gLoungeRecipes[recipeIdx][lrIngCount]; i++)
    {
        if (ingHave[i] < gLoungeRecipes[recipeIdx][lrIngQty][i]) { vaultReady = false; break; }
    }
    if (!vaultReady)
    {
        Faction_SendUiFeedback(playerid, false, "Stok bahan di Tas maupun Brankas Pedagang tidak mencukupi untuk resep ini.");
        return 1;
    }
    FacP2C_BeginLoungeCookTimer(playerid, recipeIdx, true, sid);
    return 1;
}

static stock FacP2C_BeginLoungeCookTimer(playerid, recipeIdx, bool:fromVault, storageId)
{
    gFacP2C[playerid][fp2cCookActive] = true;
    gFacP2C[playerid][fp2cCookRecipeIdx] = recipeIdx;
    gFacP2C[playerid][fp2cCookFromVault] = fromVault;
    gFacP2C[playerid][fp2cCookStorageId] = storageId;
    ApplyAnimation(playerid, "INT_HOUSE", "wash_up", 4.1, true, false, false, false, 0, SYNC_ALL);
    new lbl[64];
    format(lbl, sizeof(lbl), "Meracik %s...", gLoungeRecipes[recipeIdx][lrName]);
    Hud_StartProgress(playerid, lbl, 4000, false);
    gFacP2C[playerid][fp2cCookTimer] = SetTimerEx("OnFac2CLoungeCookTimer", 4000, false,
        "ii", playerid, gFacP2C[playerid][fp2cSessionSeq]);
}

public OnFac2CLoungeCookTimer(playerid, seq)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS) return 1;
    gFacP2C[playerid][fp2cCookTimer] = -1;
    if (!IsPlayerConnected(playerid) || gFacP2C[playerid][fp2cSessionSeq] != seq || !gFacP2C[playerid][fp2cCookActive]) return 1;

    new rIdx = gFacP2C[playerid][fp2cCookRecipeIdx];
    new bool:fromVault = gFacP2C[playerid][fp2cCookFromVault];
    new sid = gFacP2C[playerid][fp2cCookStorageId];
    gFacP2C[playerid][fp2cCookActive] = false;
    gFacP2C[playerid][fp2cCookRecipeIdx] = -1;
    ClearAnimations(playerid);
    Hud_StopProgress(playerid, false);

    if (rIdx < 0 || rIdx >= FAC2C_LOUNGE_RECIPE_COUNT || gPlayer[playerid][pKnockedDown]) return 1;

    if (!fromVault)
    {
        for (new i = 0; i < gLoungeRecipes[rIdx][lrIngCount]; i++)
        {
            new sl = Inv_FindSlotWithItem(playerid, gLoungeRecipes[rIdx][lrIngId][i], gLoungeRecipes[rIdx][lrIngQty][i]);
            if (sl == -1)
            {
                Faction_SendUiFeedback(playerid, false, "Bahan masakan di tas berkurang sebelum selesai meracik.");
                return 1;
            }
        }
        for (new i = 0; i < gLoungeRecipes[rIdx][lrIngCount]; i++)
        {
            new sl = Inv_FindSlotWithItem(playerid, gLoungeRecipes[rIdx][lrIngId][i], gLoungeRecipes[rIdx][lrIngQty][i]);
            if (sl != -1) Inv_JobConsumeItem(playerid, sl, gLoungeRecipes[rIdx][lrIngId][i], gLoungeRecipes[rIdx][lrIngQty][i], "Dapur Lounge Pedagang", "", 0);
        }
        Inv_JobGrantItem(playerid, gLoungeRecipes[rIdx][lrOutItemId], gLoungeRecipes[rIdx][lrOutQty], "Dapur Lounge Pedagang", "", 0);
        new logSum[128], msg[128];
        format(logSum, sizeof(logSum), "Meracik %s (bahan tas)", gLoungeRecipes[rIdx][lrName]);
        gFactionPlayer[playerid][fpShiftActionCount]++;
        FactionCore_LogDutyActivity(FACTION_PEDAGANG, playerid, "service", logSum, 0);
        format(msg, sizeof(msg), "1x %s selesai diracik dan masuk ke tas Anda!", gLoungeRecipes[rIdx][lrName]);
        Faction_SendUiFeedback(playerid, true, msg);
        return 1;
    }

    // Potong bahan dari Brankas Pedagang secara atomik pada gEconDbHandle
    new MySQL:tx = Econ_GetTxHandle();
    if (tx == MYSQL_INVALID_HANDLE || sid <= 0)
    {
        Faction_SendUiFeedback(playerid, false, "Koneksi transaksi brankas tidak tersedia.");
        return 1;
    }
    static q[1280], step[256];
    format(q, sizeof(q), "ROLLBACK;START TRANSACTION;SET @ok = 1;");
    for (new i = 0; i < gLoungeRecipes[rIdx][lrIngCount]; i++)
    {
        mysql_format(tx, step, sizeof(step),
            "UPDATE storage_items SET quantity = quantity - %d WHERE storage_id = %d AND item_id = %d AND quantity >= %d AND @ok = 1 LIMIT 1;" \
            "SET @ok = IF(@ok = 1 AND ROW_COUNT() = 1, 1, 0);",
            gLoungeRecipes[rIdx][lrIngQty][i], sid, gLoungeRecipes[rIdx][lrIngId][i], gLoungeRecipes[rIdx][lrIngQty][i]);
        strcat(q, step, sizeof(q));
    }
    mysql_format(tx, step, sizeof(step),
        "DELETE FROM storage_items WHERE storage_id = %d AND quantity <= 0 AND @ok = 1;COMMIT;SELECT @ok AS ok;", sid);
    strcat(q, step, sizeof(q));
    mysql_tquery(tx, q, "OnFac2CLoungeVaultDeducted", "iiii", playerid, seq, rIdx, sid);
    return 1;
}

public OnFac2CLoungeVaultDeducted(playerid, seq, recipeIdx, storageId)
{
    new rs = cache_num_results(), ok = 0;
    if (rs > 0)
    {
        cache_set_result(rs - 1);
        if (cache_num_rows() > 0) cache_get_value_name_int(0, "ok", ok);
    }
    if (!IsPlayerConnected(playerid) || gFacP2C[playerid][fp2cSessionSeq] != seq || recipeIdx < 0 || recipeIdx >= FAC2C_LOUNGE_RECIPE_COUNT) return 1;
    if (ok != 1)
    {
        Faction_SendUiFeedback(playerid, false, "Stok bahan di Brankas Pedagang sudah terpakai pihak lain.");
        return 1;
    }
    Storage_BroadcastRefresh(storageId);
    Inv_JobGrantItem(playerid, gLoungeRecipes[recipeIdx][lrOutItemId], gLoungeRecipes[recipeIdx][lrOutQty], "Dapur Lounge (Brankas)", "", 0);
    new logSum[128], msg[128];
    format(logSum, sizeof(logSum), "Meracik %s (bahan Brankas Pedagang)", gLoungeRecipes[recipeIdx][lrName]);
    gFactionPlayer[playerid][fpShiftActionCount]++;
    FactionCore_LogDutyActivity(FACTION_PEDAGANG, playerid, "service", logSum, 0);
    format(msg, sizeof(msg), "1x %s selesai diracik memakai stok Brankas Pedagang!", gLoungeRecipes[recipeIdx][lrName]);
    Faction_SendUiFeedback(playerid, true, msg);
    return 1;
}

// =========================================================================
// Penerbitan Dokumen Resmi Berbayar (SKCK, GunLic, SKS, KTA) + /ubahnamaktp
// =========================================================================
static stock bool:FacP2C_BeginOfficialDocIssue(officerid, targetid, docCode, fee, const docTitle[])
{
    if (targetid < 0 || targetid >= MAX_PLAYERS || !IsPlayerConnected(targetid) || !gPlayer[targetid][pLoggedIn] || targetid == officerid)
    {
        Hud_Notify(officerid, "error", docTitle, "Warga target tidak ditemukan atau tidak valid.", 3800);
        return false;
    }
    new Float:ox, Float:oy, Float:oz;
    GetPlayerPos(officerid, ox, oy, oz);
    if (!IsPlayerInRangeOfPoint(targetid, 6.0, ox, oy, oz))
    {
        Hud_Notify(officerid, "warning", docTitle, "Warga target harus berada dekat Anda (<= 6 meter).", 3800);
        return false;
    }
    if (gPlayer[targetid][pCash] < fee)
    {
        new msg[128];
        format(msg, sizeof(msg), "Uang tunai warga kurang (biaya administrasi resmi $%d).", fee);
        Hud_Notify(officerid, "error", docTitle, msg, 4200);
        Hud_Notify(targetid, "warning", docTitle, msg, 4200);
        return false;
    }
    gFacP2C[targetid][fp2cPendOfficerPid] = officerid;
    gFacP2C[targetid][fp2cPendDocType] = docCode;
    if (!Econ_Charge(targetid, ECON_WALLET_CASH, fee, "doc_fee", docTitle, "Biaya Penerbitan Dokumen Resmi", "OnFac2CDocFeePaid", officerid))
    {
        gFacP2C[targetid][fp2cPendOfficerPid] = INVALID_PLAYER_ID;
        gFacP2C[targetid][fp2cPendDocType] = 0;
        Hud_Notify(officerid, "error", docTitle, "Target sedang melakukan transaksi keuangan lain.", 3800);
        return false;
    }
    return true;
}

public OnFac2CDocFeePaid(charId, targetid, ok, officerPid)
{
    if (targetid == INVALID_PLAYER_ID || !IsPlayerConnected(targetid)) return 1;
    new docCode = gFacP2C[targetid][fp2cPendDocType];
    gFacP2C[targetid][fp2cPendOfficerPid] = INVALID_PLAYER_ID;
    gFacP2C[targetid][fp2cPendDocType] = 0;

    if (!ok || docCode <= 0)
    {
        if (officerPid >= 0 && officerPid < MAX_PLAYERS && IsPlayerConnected(officerPid))
            Hud_Notify(officerPid, "error", "Dokumen Resmi", "Pembayaran biaya administrasi warga gagal.", 4000);
        return 1;
    }

    new officerName[MAX_PLAYER_NAME + 1] = "Petugas Kota", targetName[MAX_PLAYER_NAME + 1];
    if (officerPid >= 0 && officerPid < MAX_PLAYERS && IsPlayerConnected(officerPid))
        Player_GetRpName(officerPid, officerName, sizeof(officerName));
    Player_GetRpName(targetid, targetName, sizeof(targetName));

    new q[256], body[192], msg[144];
    switch (docCode)
    {
        case 1: // SKCK (SAPD, 30 hari)
        {
            gPlayer[targetid][pHasSkck] = true;
            mysql_format(gDbHandle, q, sizeof(q), "UPDATE characters SET has_skck = 1, skck_expires_at = DATE_ADD(NOW(), INTERVAL 30 DAY) WHERE id = %d", charId);
            mysql_tquery(gDbHandle, q);
            format(body, sizeof(body), "Surat Keterangan Catatan Kepolisian resmi atas nama %s. Berlaku 30 hari sejak tanggal penerbitan.", targetName);
            Docs_IssueOfficial(charId, targetid, "skck", "SKCK — Surat Keterangan Catatan Kepolisian", officerName, "SAPD", body, "[]", officerName, 30);
            format(msg, sizeof(msg), "SKCK resmi untuk %s berhasil diterbitkan (Biaya $%d).", targetName, FAC2C_FEE_SKCK);
            Hud_Notify(targetid, "success", "SKCK Diterbitkan", "SKCK Anda telah aktif (30 hari) dan tersimpan di Arsip Dokumen (/docs).", 5000);
        }
        case 2: // Lisensi Senjata (SAPD, 30 hari)
        {
            gPlayer[targetid][pHasGunlic] = true;
            mysql_format(gDbHandle, q, sizeof(q), "UPDATE characters SET has_gunlic = 1, gunlic_expires_at = DATE_ADD(NOW(), INTERVAL 30 DAY) WHERE id = %d", charId);
            mysql_tquery(gDbHandle, q);
            format(body, sizeof(body), "Lisensi Kepemilikan Senjata Api resmi atas nama %s. Berlaku 30 hari sejak tanggal penerbitan.", targetName);
            Docs_IssueOfficial(charId, targetid, "gunlic", "Lisensi Senjata Api Resmi (SAPD)", officerName, "SAPD", body, "[]", officerName, 30);
            format(msg, sizeof(msg), "Lisensi Senjata untuk %s berhasil diterbitkan (Biaya $%d).", targetName, FAC2C_FEE_GUNLIC);
            Hud_Notify(targetid, "success", "Lisensi Senjata", "Lisensi Senjata Anda telah aktif (30 hari) dan tersimpan di /docs.", 5000);
        }
        case 3: // SKS (EMS, 14 hari)
        {
            gPlayer[targetid][pHasSks] = true;
            mysql_format(gDbHandle, q, sizeof(q), "UPDATE characters SET has_sks = 1, sks_expires_at = DATE_ADD(NOW(), INTERVAL 14 DAY) WHERE id = %d", charId);
            mysql_tquery(gDbHandle, q);
            format(body, sizeof(body), "Surat Keterangan Sehat Jasmani & Rohani atas nama %s oleh RS Kota Impian. Berlaku 14 hari.", targetName);
            Docs_IssueOfficial(charId, targetid, "sks", "SKS — Surat Keterangan Sehat (EMS)", officerName, "EMS", body, "[]", officerName, 14);
            format(msg, sizeof(msg), "Surat Keterangan Sehat untuk %s berhasil diterbitkan (Biaya $%d).", targetName, FAC2C_FEE_SKS);
            Hud_Notify(targetid, "success", "SKS Diterbitkan", "Surat Keterangan Sehat Anda aktif (14 hari) dan tersimpan di /docs.", 5000);
        }
        case 4: // KTA (Pemerintah + Item #109)
        {
            Inv_GrantCardItem(targetid, FAC2C_ITEM_CARD_KTA);
            format(body, sizeof(body), "Kartu Tanda Anggota resmi instansi/pemerintahan Kota Impian atas nama %s.", targetName);
            Docs_IssueOfficial(charId, targetid, "kta", "KTA — Kartu Tanda Anggota Resmi", officerName, "PEMDA", body, "[]", officerName, 60);
            format(msg, sizeof(msg), "KTA resmi & kartu fisik (#109) berhasil diterbitkan untuk %s (Biaya $%d).", targetName, FAC2C_FEE_KTA);
            Hud_Notify(targetid, "success", "KTA Diterbitkan", "Kartu Tanda Anggota resmi telah masuk Tas & Arsip Dokumen (/docs).", 5000);
        }
    }
    if (officerPid >= 0 && officerPid < MAX_PLAYERS && IsPlayerConnected(officerPid))
    {
        Hud_Notify(officerPid, "success", "Dokumen Resmi", msg, 4800);
    }
    return 1;
}

// =========================================================================
// Handler Aksi CEF Faksi Fase 2C (dipanggil dari faction_cef.inc)
// =========================================================================
stock bool:FacP2C_HandleCefAction(playerid, const panelMode[], const actionStr[], targetParam, numParam, const textParam[])
{
    new fid = gPlayer[playerid][pFactionId];
    new bool:isFamMode = !strcmp(panelMode, "family", true);
    new bool:isDlogMode = !strcmp(panelMode, "dlog", true);
    new bool:isFacMode = !isFamMode && !isDlogMode;

    // 1. Families Actions (HANYA di mode Panel Gang /myfam, /families, ox_target markas gang)
    if (!strcmp(actionStr, "fam_", true, 4))
    {
        if (!isFamMode)
        {
            Faction_SendUiFeedback(playerid, false, "Kelola Gang / Families melalui /myfam atau /families.");
            return true;
        }
        return Family_HandleCefAction(playerid, actionStr, targetParam, numParam, textParam);
    }

    // 2. Damage Log Refresh (EMS ON DUTY di panel EMS, atau Admin Lv 1+ di mode /adlog)
    if (!strcmp(actionStr, "dlog_req", true))
    {
        if ((isFacMode && fid == FACTION_EMS && gFactionPlayer[playerid][fpDuty]) || (isDlogMode && Admin_GetLevel(playerid) >= 1))
        {
            FacP2C_FetchDamageLogs(playerid, targetParam);
        }
        else Faction_SendUiFeedback(playerid, false, "Inspeksi Luka Medis khusus EMS ON DUTY atau /adlog Admin.");
        return true;
    }

    // Aksi di bawah ini wajib berada di Mode Panel Faksi Legal
    if (!isFacMode || fid < 1 || fid > FACTION_MAX_ID)
    {
        return false;
    }

    // 3. Blacklist Faksi
    if (!strcmp(actionStr, "bl_refresh", true)) { FacP2C_SendBlacklist(playerid); return true; }
    if (!strcmp(actionStr, "bl_add", true)) { FacP2C_AddBlacklist(playerid, targetParam, numParam, textParam); return true; }
    if (!strcmp(actionStr, "bl_revoke", true)) { FacP2C_RevokeBlacklist(playerid, targetParam); return true; }

    // 3b. Penerbitan & Pencabutan Surat Resmi Per-Faksi (Ketat Anti-Bypass)
    if (!strcmp(actionStr, "doc_skck_issue", true))
    {
        if (fid != FACTION_SAPD || !gFactionPlayer[playerid][fpDuty]) { Faction_SendUiFeedback(playerid, false, "Penerbitan SKCK khusus SAPD ON DUTY."); return true; }
        FacP2C_BeginOfficialDocIssue(playerid, targetParam, 1, FAC2C_FEE_SKCK, "SKCK SAPD");
        return true;
    }
    if (!strcmp(actionStr, "doc_skck_revoke", true))
    {
        if (fid != FACTION_SAPD || !gFactionPlayer[playerid][fpDuty]) { Faction_SendUiFeedback(playerid, false, "Pencabutan SKCK khusus SAPD ON DUTY."); return true; }
        if (targetParam < 0 || targetParam >= MAX_PLAYERS || !IsPlayerConnected(targetParam) || !gPlayer[targetParam][pLoggedIn])
        {
            Faction_SendUiFeedback(playerid, false, "Warga target tidak ditemukan."); return true;
        }
        gPlayer[targetParam][pHasSkck] = false;
        new q[192];
        mysql_format(gDbHandle, q, sizeof(q), "UPDATE characters SET has_skck = 0, skck_expires_at = NULL WHERE id = %d", gPlayer[targetParam][pCharId]);
        mysql_tquery(gDbHandle, q);
        Docs_RevokeOfficial(gPlayer[targetParam][pCharId], "skck", targetParam);
        Faction_SendUiFeedback(playerid, true, "SKCK warga berhasil dicabut.");
        Hud_Notify(targetParam, "warning", "SKCK Dicabut", "Petugas SAPD telah mencabut SKCK Anda.", 4200);
        return true;
    }
    if (!strcmp(actionStr, "doc_gunlic_issue", true))
    {
        if (fid != FACTION_SAPD || !gFactionPlayer[playerid][fpDuty] || gPlayer[playerid][pFactionRank] < 3)
        {
            Faction_SendUiFeedback(playerid, false, "Lisensi Senjata khusus SAPD ON DUTY (Rank 3+)."); return true;
        }
        FacP2C_BeginOfficialDocIssue(playerid, targetParam, 2, FAC2C_FEE_GUNLIC, "Lisensi Senjata SAPD");
        return true;
    }
    if (!strcmp(actionStr, "doc_gunlic_revoke", true))
    {
        if (fid != FACTION_SAPD || !gFactionPlayer[playerid][fpDuty] || gPlayer[playerid][pFactionRank] < 3)
        {
            Faction_SendUiFeedback(playerid, false, "Pencabutan Lisensi Senjata khusus SAPD ON DUTY (Rank 3+)."); return true;
        }
        if (targetParam < 0 || targetParam >= MAX_PLAYERS || !IsPlayerConnected(targetParam) || !gPlayer[targetParam][pLoggedIn])
        {
            Faction_SendUiFeedback(playerid, false, "Warga target tidak ditemukan."); return true;
        }
        gPlayer[targetParam][pHasGunlic] = false;
        new q[192];
        mysql_format(gDbHandle, q, sizeof(q), "UPDATE characters SET has_gunlic = 0, gunlic_expires_at = NULL WHERE id = %d", gPlayer[targetParam][pCharId]);
        mysql_tquery(gDbHandle, q);
        Docs_RevokeOfficial(gPlayer[targetParam][pCharId], "gunlic", targetParam);
        Faction_SendUiFeedback(playerid, true, "Lisensi Senjata warga berhasil dicabut.");
        Hud_Notify(targetParam, "warning", "Lisensi Senjata Dicabut", "Petugas SAPD telah mencabut Lisensi Senjata Anda.", 4200);
        return true;
    }
    if (!strcmp(actionStr, "doc_sks_issue", true))
    {
        if (fid != FACTION_EMS || !gFactionPlayer[playerid][fpDuty]) { Faction_SendUiFeedback(playerid, false, "Penerbitan SKS khusus EMS ON DUTY."); return true; }
        FacP2C_BeginOfficialDocIssue(playerid, targetParam, 3, FAC2C_FEE_SKS, "SKS Medis EMS");
        return true;
    }
    if (!strcmp(actionStr, "doc_kta_issue", true))
    {
        if (fid != FACTION_PEMERINTAH || !gFactionPlayer[playerid][fpDuty]) { Faction_SendUiFeedback(playerid, false, "Penerbitan KTA khusus Pemerintah ON DUTY."); return true; }
        FacP2C_BeginOfficialDocIssue(playerid, targetParam, 4, FAC2C_FEE_KTA, "KTA Pemerintah");
        return true;
    }
    if (!strcmp(actionStr, "doc_ktp_rename", true))
    {
        if (fid != FACTION_PEMERINTAH || !gFactionPlayer[playerid][fpDuty] || gPlayer[playerid][pFactionRank] < 3)
        {
            Faction_SendUiFeedback(playerid, false, "Ubah Nama KTP khusus Pemerintah ON DUTY (Rank 3+)."); return true;
        }
        if (targetParam < 0 || targetParam >= MAX_PLAYERS || !IsPlayerConnected(targetParam) || !gPlayer[targetParam][pLoggedIn])
        {
            Faction_SendUiFeedback(playerid, false, "Warga target tidak ditemukan."); return true;
        }
        if (!Char_IsValidRpName(textParam))
        {
            Faction_SendUiFeedback(playerid, false, "Format nama baru wajib Roleplay 'Nama_Belakang' (5-24 huruf)."); return true;
        }
        if (!Db_IsConnected()) return true;
        new q[256];
        mysql_format(gDbHandle, q, sizeof(q), "SELECT COUNT(*) AS cnt FROM characters WHERE name = '%e'", textParam);
        mysql_tquery(gDbHandle, q, "OnFac2CRenameCheckDone", "iiiis",
            playerid, gFacP2C[playerid][fp2cSessionSeq], targetParam, gPlayer[targetParam][pCharId], textParam);
        Faction_SendUiFeedback(playerid, true, "Memeriksa ketersediaan nama KTP baru...");
        return true;
    }
    if (!strcmp(actionStr, "doc_ktp_revoke", true))
    {
        if (fid != FACTION_PEMERINTAH || !gFactionPlayer[playerid][fpDuty] || gPlayer[playerid][pFactionRank] < 4)
        {
            Faction_SendUiFeedback(playerid, false, "Pencabutan KTP khusus Pemerintah ON DUTY (Rank 4+)."); return true;
        }
        if (targetParam < 0 || targetParam >= MAX_PLAYERS || !IsPlayerConnected(targetParam) || !gPlayer[targetParam][pLoggedIn])
        {
            Faction_SendUiFeedback(playerid, false, "Warga target tidak ditemukan."); return true;
        }
        gPlayer[targetParam][pHasKtp] = false;
        new q[160];
        mysql_format(gDbHandle, q, sizeof(q), "UPDATE characters SET has_ktp = 0 WHERE id = %d", gPlayer[targetParam][pCharId]);
        mysql_tquery(gDbHandle, q);
        Docs_RevokeOfficial(gPlayer[targetParam][pCharId], "ktp", targetParam);
        new slot = Inv_FindSlotWithItem(targetParam, INV_ITEM_CARD_KTP, 1);
        if (slot != -1) Inv_JobConsumeItem(targetParam, slot, INV_ITEM_CARD_KTP, 1, "Pencabutan KTP Pemerintah", "", 0);
        Faction_SendUiFeedback(playerid, true, "KTP warga berhasil dicabut.");
        Hud_Notify(targetParam, "warning", "KTP Dicabut", "Aparatur Pemerintah telah mencabut KTP Anda.", 4500);
        return true;
    }

    // 4. Lounge 18 Resep Pedagang (Khusus Pedagang ID 5)
    if (!strcmp(actionStr, "lounge_cook", true))
    {
        if (fid != FACTION_PEDAGANG) { Faction_SendUiFeedback(playerid, false, "Dapur Lounge khusus faksi Pedagang."); return true; }
        FacP2C_StartLoungeCook(playerid, numParam);
        return true;
    }

    // 5. MDC Lanjutan SAPD (Khusus SAPD ID 1)
    if (!strcmp(actionStr, "mdc_refresh", true))
    {
        if (fid == FACTION_SAPD) FacP2C_SendMdcAll(playerid);
        else Faction_SendUiFeedback(playerid, false, "Terminal MDC Lanjutan khusus anggota SAPD.");
        return true;
    }
    if (!strcmp(actionStr, "mdc_add_warrant", true))
    {
        if (fid != FACTION_SAPD || !gFactionPlayer[playerid][fpDuty]) { Faction_SendUiFeedback(playerid, false, "Khusus SAPD ON DUTY."); return true; }
        if (targetParam < 0 || targetParam >= MAX_PLAYERS || !IsPlayerConnected(targetParam) || !gPlayer[targetParam][pLoggedIn])
        {
            Faction_SendUiFeedback(playerid, false, "ID tersangka harus sedang online."); return true;
        }
        new cleanRsn[160], iName[MAX_PLAYER_NAME + 1], tName[MAX_PLAYER_NAME + 1];
        Econ_SanitizeText(textParam, cleanRsn, sizeof(cleanRsn));
        if (strlen(cleanRsn) < 4) { Faction_SendUiFeedback(playerid, false, "Alasan DPO/Warrant minimal 4 karakter."); return true; }
        Player_GetRpName(playerid, iName, sizeof(iName));
        Player_GetRpName(targetParam, tName, sizeof(tName));
        static q[448];
        mysql_format(gDbHandle, q, sizeof(q),
            "INSERT INTO mdc_warrants (target_char_id, target_name, issuer_char_id, issuer_name, reason, status) VALUES (%d, '%e', %d, '%e', '%e', 'active')",
            gPlayer[targetParam][pCharId], tName, gPlayer[playerid][pCharId], iName, cleanRsn);
        mysql_tquery(gDbHandle, q);
        Faction_SendUiFeedback(playerid, true, "Surat DPO / Warrant baru berhasil diterbitkan ke MDC!");
        FacP2C_SendMdcAll(playerid);
        return true;
    }
    if (!strcmp(actionStr, "mdc_close_warrant", true))
    {
        if (fid != FACTION_SAPD || !gFactionPlayer[playerid][fpDuty]) { Faction_SendUiFeedback(playerid, false, "Khusus SAPD ON DUTY."); return true; }
        if (targetParam <= 0) return true;
        new q[224];
        mysql_format(gDbHandle, q, sizeof(q),
            "UPDATE mdc_warrants SET status = '%e', resolved_at = NOW() WHERE id = %d AND status = 'active'",
            (numParam == 2) ? "cancelled" : "executed", targetParam);
        mysql_tquery(gDbHandle, q);
        Faction_SendUiFeedback(playerid, true, "Status Warrant berhasil diperbarui.");
        FacP2C_SendMdcAll(playerid);
        return true;
    }
    if (!strcmp(actionStr, "mdc_add_charge", true))
    {
        if (fid != FACTION_SAPD || !gFactionPlayer[playerid][fpDuty]) { Faction_SendUiFeedback(playerid, false, "Khusus SAPD ON DUTY."); return true; }
        if (targetParam < 0 || targetParam >= MAX_PLAYERS || !IsPlayerConnected(targetParam) || !gPlayer[targetParam][pLoggedIn])
        {
            Faction_SendUiFeedback(playerid, false, "ID tersangka harus sedang online."); return true;
        }
        new jailMin = 0, rawDesc[160], cleanDesc[160];
        if (sscanf(textParam, "p<|>is[160]", jailMin, rawDesc)) { jailMin = 0; format(rawDesc, sizeof(rawDesc), "%s", textParam); }
        Econ_SanitizeText(rawDesc, cleanDesc, sizeof(cleanDesc));
        if (strlen(cleanDesc) < 4) { Faction_SendUiFeedback(playerid, false, "Uraian pasal/dakwaan minimal 4 karakter."); return true; }
        if (numParam < 0) numParam = 0;
        if (jailMin < 0) jailMin = 0;
        new iName[MAX_PLAYER_NAME + 1], tName[MAX_PLAYER_NAME + 1];
        Player_GetRpName(playerid, iName, sizeof(iName));
        Player_GetRpName(targetParam, tName, sizeof(tName));
        static q[448];
        mysql_format(gDbHandle, q, sizeof(q),
            "INSERT INTO mdc_charges (target_char_id, target_name, issuer_char_id, issuer_name, description, fine_amount, jail_minutes, active) " \
            "VALUES (%d, '%e', %d, '%e', '%e', %d, %d, 1)",
            gPlayer[targetParam][pCharId], tName, gPlayer[playerid][pCharId], iName, cleanDesc, numParam, jailMin);
        mysql_tquery(gDbHandle, q);
        Faction_SendUiFeedback(playerid, true, "Catatan pasal/dakwaan resmi tersimpan ke MDC.");
        FacP2C_SendMdcAll(playerid);
        return true;
    }
    if (!strcmp(actionStr, "mdc_add_bulletin", true))
    {
        if (fid != FACTION_SAPD || !gFactionPlayer[playerid][fpDuty]) { Faction_SendUiFeedback(playerid, false, "Khusus SAPD ON DUTY."); return true; }
        new rawSusp[48], rawTitle[96], rawBody[180], cSusp[48], cTitle[96], cBody[180];
        if (sscanf(textParam, "p<|>s[48]s[96]s[180]", rawSusp, rawTitle, rawBody))
        {
            format(rawSusp, sizeof(rawSusp), "Umum");
            format(rawTitle, sizeof(rawTitle), "Buletin Patroli");
            format(rawBody, sizeof(rawBody), "%s", textParam);
        }
        Econ_SanitizeText(rawSusp, cSusp, sizeof(cSusp));
        Econ_SanitizeText(rawTitle, cTitle, sizeof(cTitle));
        Econ_SanitizeText(rawBody, cBody, sizeof(cBody));
        if (strlen(cBody) < 5) { Faction_SendUiFeedback(playerid, false, "Isi buletin minimal 5 karakter."); return true; }
        new iName[MAX_PLAYER_NAME + 1];
        Player_GetRpName(playerid, iName, sizeof(iName));
        static q[640];
        mysql_format(gDbHandle, q, sizeof(q),
            "INSERT INTO mdc_bulletins (issuer_char_id, issuer_name, suspect_name, title, content, active) VALUES (%d, '%e', '%e', '%e', '%e', 1)",
            gPlayer[playerid][pCharId], iName, cSusp, cTitle, cBody);
        mysql_tquery(gDbHandle, q);
        Faction_SendUiFeedback(playerid, true, "Buletin BOLO berhasil dipublikasikan di MDC.");
        FacP2C_SendMdcAll(playerid);
        return true;
    }
    if (!strcmp(actionStr, "mdc_del_bulletin", true))
    {
        if (fid != FACTION_SAPD || !gFactionPlayer[playerid][fpDuty] || targetParam <= 0) return true;
        new q[160];
        mysql_format(gDbHandle, q, sizeof(q), "UPDATE mdc_bulletins SET active = 0 WHERE id = %d", targetParam);
        mysql_tquery(gDbHandle, q);
        Faction_SendUiFeedback(playerid, true, "Buletin diarsipkan dari MDC.");
        FacP2C_SendMdcAll(playerid);
        return true;
    }
    if (!strcmp(actionStr, "mdc_broadcast", true))
    {
        if (fid != FACTION_SAPD || !gFactionPlayer[playerid][fpDuty]) { Faction_SendUiFeedback(playerid, false, "Khusus SAPD ON DUTY."); return true; }
        new rawSev[16], rawTitle[80], rawMsg[160];
        if (sscanf(textParam, "p<|>s[16]s[80]s[160]", rawSev, rawTitle, rawMsg))
        {
            format(rawSev, sizeof(rawSev), "high");
            format(rawTitle, sizeof(rawTitle), "Peringatan Keamanan");
            format(rawMsg, sizeof(rawMsg), "%s", textParam);
        }
        new Float:px, Float:py, Float:pz;
        GetPlayerPos(playerid, px, py, pz);
        FacP2C_PushCrimeBroadcast(rawTitle, rawMsg, rawSev, px, py, pz);
        new alert[192];
        format(alert, sizeof(alert), "[MDC BROADCAST · %s] %s", rawTitle, rawMsg);
        Faction_Broadcast(FACTION_SAPD, "warning", "MDC Crime Broadcast", alert, true, true);
        Faction_SendUiFeedback(playerid, true, "Crime Broadcast dikirim ke seluruh unit SAPD ON DUTY.");
        FacP2C_SendMdcAll(playerid);
        return true;
    }
    return false;
}

// =========================================================================
// Perintah SAPD, EMS, Pemerintah & Blacklist Fase 2C
// =========================================================================
CMD:taser(playerid, const params[])
{
    #pragma unused params
    if (!gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pFactionId] != FACTION_SAPD || !gFactionPlayer[playerid][fpDuty])
    {
        Hud_Notify(playerid, "error", "SAPD Taser", "Hanya petugas SAPD ON DUTY yang dapat mengaktifkan Taser.", 3600);
        return 1;
    }
    gFacP2C[playerid][fp2cTaserArmed] = !gFacP2C[playerid][fp2cTaserArmed];
    if (gFacP2C[playerid][fp2cTaserArmed])
    {
        GivePlayerWeapon(playerid, WEAPON_SILENCED, 99);
        Hud_Notify(playerid, "success", "Taser Aktif", "Mode Taser AKTIF (Silenced Pistol — non-lethal stun 8 detik).", 4000);
    }
    else
    {
        SetPlayerArmedWeapon(playerid, WEAPON_FIST);
        Hud_Notify(playerid, "info", "Taser Nonaktif", "Mode Taser dinonaktifkan.", 3200);
    }
    return 1;
}

CMD:togsiren(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn] || (gPlayer[playerid][pFactionId] != FACTION_SAPD && gPlayer[playerid][pFactionId] != FACTION_EMS) || !gFactionPlayer[playerid][fpDuty])
    {
        Hud_Notify(playerid, "error", "Siren Dinas", "Khusus SAPD/EMS yang sedang ON DUTY.", 3600);
        return 1;
    }
    if (!IsPlayerInAnyVehicle(playerid) || GetPlayerState(playerid) != PLAYER_STATE_DRIVER)
    {
        Hud_Notify(playerid, "warning", "Siren Dinas", "Anda harus menjadi pengemudi kendaraan dinas.", 3600);
        return 1;
    }
    new mode[16] = "roof";
    if (params[0] != '\0') sscanf(params, "s[16]", mode);
    new vid = GetPlayerVehicleID(playerid);

    if (!strcmp(mode, "off", true))
    {
        if (IsValidDynamicObject(gVehSirenObj[vid])) DestroyDynamicObject(gVehSirenObj[vid]);
        gVehSirenObj[vid] = STREAMER_TAG_OBJECT:INVALID_STREAMER_ID;
        Hud_SendToast(playerid, "info", "Siren Dinas", "Lampu sirene kendaraan dilepas.", 3000);
        return 1;
    }

    if (IsValidDynamicObject(gVehSirenObj[vid])) DestroyDynamicObject(gVehSirenObj[vid]);
    new Float:sx, Float:sy, Float:sz;
    GetVehicleModelInfo(GetVehicleModel(vid), VEHICLE_MODEL_INFO_SIZE, sx, sy, sz);
    new Float:ox = -0.35, Float:oy = 0.0, Float:oz = (sz * 0.5) - 0.05;
    if (!strcmp(mode, "dashboard", true)) { ox = 0.0; oy = (sy * 0.22); oz = (sz * 0.25); }
    else if (!strcmp(mode, "mid", true)) { ox = 0.0; oy = 0.0; oz = (sz * 0.5) - 0.05; }

    gVehSirenObj[vid] = CreateDynamicObject(FAC2C_MODEL_SIREN, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, GetVehicleVirtualWorld(vid), 0, -1, 100.0, 100.0);
    AttachDynamicObjectToVehicle(gVehSirenObj[vid], vid, ox, oy, oz, 0.0, 0.0, 0.0);
    new msg[96];
    format(msg, sizeof(msg), "Sirene dinas dipasang pada posisi '%s'. Ketik /togsiren off untuk melepas.", mode);
    Hud_SendToast(playerid, "success", "Siren Dinas", msg, 3600);
    return 1;
}

CMD:callsign(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn] || (gPlayer[playerid][pFactionId] != FACTION_SAPD && gPlayer[playerid][pFactionId] != FACTION_EMS) || !gFactionPlayer[playerid][fpDuty])
    {
        Hud_Notify(playerid, "error", "Callsign", "Khusus SAPD/EMS yang sedang ON DUTY.", 3600);
        return 1;
    }
    if (!IsPlayerInAnyVehicle(playerid))
    {
        Hud_Notify(playerid, "warning", "Callsign", "Anda harus berada di dalam kendaraan dinas.", 3600);
        return 1;
    }
    new vid = GetPlayerVehicleID(playerid);
    if (params[0] == '\0' || !strcmp(params, "off", true))
    {
        if (gVehCallsignLbl[vid] != STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID)
            DestroyDynamic3DTextLabel(gVehCallsignLbl[vid]);
        gVehCallsignLbl[vid] = STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID;
        Hud_SendToast(playerid, "info", "Callsign", "Callsign kendaraan dinas dihapus.", 3000);
        return 1;
    }
    new cleanCs[24], lbl[48];
    Econ_SanitizeText(params, cleanCs, sizeof(cleanCs));
    if (strlen(cleanCs) < 2)
    {
        Hud_Notify(playerid, "info", "Penggunaan /callsign", "/callsign [kode unit | off] (contoh: /callsign ADAM-12)", 4000);
        return 1;
    }
    if (gVehCallsignLbl[vid] != STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID)
        DestroyDynamic3DTextLabel(gVehCallsignLbl[vid]);
    format(lbl, sizeof(lbl), "{38BDF8}[%s]", cleanCs);
    gVehCallsignLbl[vid] = CreateDynamic3DTextLabel(lbl, 0xFFFFFFFF, -0.7, -1.9, -0.3, 18.0, INVALID_PLAYER_ID, vid, 1, GetVehicleVirtualWorld(vid), 0);
    Hud_SendToast(playerid, "success", "Callsign", "Callsign unit berhasil ditempel pada kendaraan dinas.", 3400);
    return 1;
}

CMD:flare(playerid, const params[])
{
    #pragma unused params
    if (!gPlayer[playerid][pLoggedIn] || (gPlayer[playerid][pFactionId] != FACTION_SAPD && gPlayer[playerid][pFactionId] != FACTION_EMS) || !gFactionPlayer[playerid][fpDuty])
    {
        Hud_Notify(playerid, "error", "Flare Jalan", "Khusus petugas SAPD/EMS ON DUTY.", 3600);
        return 1;
    }
    if (IsPlayerInAnyVehicle(playerid)) return 1;
    new freeIdx = -1;
    for (new i = 0; i < FAC2C_MAX_FLARES; i++) if (!gFacFlares[i][flActive]) { freeIdx = i; break; }
    if (freeIdx == -1) { Hud_Notify(playerid, "error", "Flare Jalan", "Batas maksimal flare (24) tercapai.", 3600); return 1; }
    new Float:px, Float:py, Float:pz;
    GetPlayerPos(playerid, px, py, pz);
    gFacFlares[freeIdx][flActive] = true;
    gFacFlares[freeIdx][flOwnerPid] = playerid;
    gFacFlares[freeIdx][flX] = px; gFacFlares[freeIdx][flY] = py; gFacFlares[freeIdx][flZ] = pz;
    gFacFlares[freeIdx][flObjId] = CreateDynamicObject(FAC2C_MODEL_FLARE, px, py, pz - 0.90, 0.0, 0.0, 0.0, GetPlayerVirtualWorld(playerid), GetPlayerInterior(playerid), -1, 90.0, 90.0);
    Hud_SendToast(playerid, "success", "Flare Jalan", "Flare penanda jalan dipasang. Ketik /destroyflare untuk menghapus.", 3500);
    return 1;
}

CMD:destroyflare(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn] || (gPlayer[playerid][pFactionId] != FACTION_SAPD && gPlayer[playerid][pFactionId] != FACTION_EMS) || !gFactionPlayer[playerid][fpDuty])
    {
        Hud_Notify(playerid, "error", "Flare Jalan", "Khusus petugas SAPD/EMS ON DUTY.", 3600);
        return 1;
    }
    if (!strcmp(params, "all", true) && gPlayer[playerid][pFactionRank] >= 4)
    {
        for (new i = 0; i < FAC2C_MAX_FLARES; i++)
        {
            if (gFacFlares[i][flActive] && IsValidDynamicObject(gFacFlares[i][flObjId])) DestroyDynamicObject(gFacFlares[i][flObjId]);
            gFacFlares[i][flActive] = false;
            gFacFlares[i][flObjId] = STREAMER_TAG_OBJECT:INVALID_STREAMER_ID;
        }
        Hud_SendToast(playerid, "info", "Flare Jalan", "Seluruh flare aktif di kota telah dibersihkan.", 3500);
        return 1;
    }
    new Float:px, Float:py, Float:pz, best = -1, Float:bestD = 5.0;
    GetPlayerPos(playerid, px, py, pz);
    for (new i = 0; i < FAC2C_MAX_FLARES; i++)
    {
        if (!gFacFlares[i][flActive]) continue;
        new Float:d = VectorSize(px - gFacFlares[i][flX], py - gFacFlares[i][flY], pz - gFacFlares[i][flZ]);
        if (d < bestD) { bestD = d; best = i; }
    }
    if (best == -1) { Hud_Notify(playerid, "warning", "Flare Jalan", "Tidak ada flare di sekitar Anda.", 3200); return 1; }
    if (IsValidDynamicObject(gFacFlares[best][flObjId])) DestroyDynamicObject(gFacFlares[best][flObjId]);
    gFacFlares[best][flActive] = false;
    gFacFlares[best][flObjId] = STREAMER_TAG_OBJECT:INVALID_STREAMER_ID;
    Hud_SendToast(playerid, "info", "Flare Jalan", "Flare terdekat berhasil dihapus.", 2800);
    return 1;
}

CMD:cone(playerid, const params[])
{
    #pragma unused params
    FacP2C_SpawnBarricade(playerid, FAC2C_MODEL_CONE, "Traffic Cone");
    return 1;
}

CMD:roadblock(playerid, const params[])
{
    #pragma unused params
    FacP2C_SpawnBarricade(playerid, FAC2C_MODEL_ROADBLOCK, "Roadblock SAPD");
    return 1;
}

CMD:spike(playerid, const params[])
{
    #pragma unused params
    FacP2C_SpawnBarricade(playerid, FAC2C_MODEL_SPIKE, "Spike Strip SAPD");
    return 1;
}

CMD:delbarricade(playerid, const params[])
{
    #pragma unused params
    FacP2C_RemoveNearestBarricade(playerid);
    return 1;
}

CMD:melt(playerid, const params[])
{
    #pragma unused params
    if (!gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pKnockedDown]) return 1;
    FacP2C_StartMeltEvidence(playerid);
    return 1;
}

CMD:trace(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pFactionId] != FACTION_SAPD || !gFactionPlayer[playerid][fpDuty])
    {
        Hud_Notify(playerid, "error", "SAPD Trace", "Pelacakan khusus petugas SAPD ON DUTY.", 3600);
        return 1;
    }
    new mode[12], val[32];
    if (sscanf(params, "s[12]s[32]", mode, val))
    {
        Hud_Notify(playerid, "info", "Penggunaan /trace", "/trace [hp|plat] [nomor HP / plat kendaraan]", 4200);
        return 1;
    }
    if (!strcmp(mode, "hp", true))
    {
        for (new idx = 0; idx < gConnectedCount; idx++)
        {
            new p = gConnectedPlayers[idx];
            if (IsPlayerConnected(p) && gPlayer[p][pLoggedIn] && !strcmp(gPlayer[p][pPhoneNumber], val, true))
            {
                if (GetPlayerInterior(p) != 0 || GetPlayerVirtualWorld(p) != 0)
                {
                    Hud_Notify(playerid, "warning", "SAPD Trace", "Sinyal HP terdeteksi berada di dalam ruangan/interior (tidak terlacak satelit).", 4500);
                    return 1;
                }
                new Float:tx, Float:ty, Float:tz;
                GetPlayerPos(p, tx, ty, tz);
                Minimap_SetJobCheckpoint(playerid, tx, ty, tz, 6.0);
                Hud_Notify(playerid, "success", "SAPD Trace", "Sinyal HP berhasil dilacak! Penanda GPS kuning aktif pada lokasi terakhir target.", 5000);
                return 1;
            }
        }
        Hud_Notify(playerid, "warning", "SAPD Trace", "Nomor HP tidak aktif atau pemilik sedang offline.", 4000);
        return 1;
    }
    if (!strcmp(mode, "plat", true))
    {
        for (new v = 1; v < MAX_VEHICLES; v++)
        {
            if (gVehRuntime[v][vrActive] && IsValidVehicle(v) && !strcmp(gVehRuntime[v][vrPlate], val, true))
            {
                new Float:vx, Float:vy, Float:vz;
                GetVehiclePos(v, vx, vy, vz);
                Minimap_SetJobCheckpoint(playerid, vx, vy, vz, 6.0);
                new msg[128];
                format(msg, sizeof(msg), "Kendaraan plat [%s] terdeteksi di jalan! GPS kuning diarahkan ke lokasi.", gVehRuntime[v][vrPlate]);
                Hud_Notify(playerid, "success", "SAPD Trace", msg, 5000);
                return 1;
            }
        }
        Hud_Notify(playerid, "warning", "SAPD Trace", "Plat kendaraan tidak sedang aktif di jalan raya.", 4000);
        return 1;
    }
    Hud_Notify(playerid, "info", "Penggunaan /trace", "Gunakan mode 'hp' atau 'plat'.", 3600);
    return 1;
}

CMD:makeskck(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pFactionId] != FACTION_SAPD || !gFactionPlayer[playerid][fpDuty])
    {
        Hud_Notify(playerid, "error", "SAPD SKCK", "Khusus petugas SAPD ON DUTY.", 3600); return 1;
    }
    new targetid;
    if (sscanf(params, "u", targetid)) { Hud_Notify(playerid, "info", "Penggunaan", "/makeskck [id/nama] (Biaya $500)", 3800); return 1; }
    FacP2C_BeginOfficialDocIssue(playerid, targetid, 1, FAC2C_FEE_SKCK, "SKCK SAPD");
    return 1;
}

CMD:takeskck(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pFactionId] != FACTION_SAPD || !gFactionPlayer[playerid][fpDuty])
    {
        Hud_Notify(playerid, "error", "SAPD SKCK", "Khusus petugas SAPD ON DUTY.", 3600); return 1;
    }
    new targetid;
    if (sscanf(params, "u", targetid) || !IsPlayerConnected(targetid) || !gPlayer[targetid][pLoggedIn])
    {
        Hud_Notify(playerid, "info", "Penggunaan", "/takeskck [id/nama]", 3600); return 1;
    }
    gPlayer[targetid][pHasSkck] = false;
    new q[160];
    mysql_format(gDbHandle, q, sizeof(q), "UPDATE characters SET has_skck = 0, skck_expires_at = NULL WHERE id = %d", gPlayer[targetid][pCharId]);
    mysql_tquery(gDbHandle, q);
    Docs_RevokeOfficial(gPlayer[targetid][pCharId], "skck", targetid);
    Hud_Notify(playerid, "success", "SAPD SKCK", "SKCK warga telah dicabut.", 3800);
    Hud_Notify(targetid, "warning", "SKCK Dicabut", "Petugas SAPD telah mencabut SKCK Anda.", 4500);
    return 1;
}

CMD:makegunlic(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pFactionId] != FACTION_SAPD || !gFactionPlayer[playerid][fpDuty])
    {
        Hud_Notify(playerid, "error", "SAPD Lisensi", "Khusus petugas SAPD ON DUTY.", 3600); return 1;
    }
    new targetid;
    if (sscanf(params, "u", targetid)) { Hud_Notify(playerid, "info", "Penggunaan", "/makegunlic [id/nama] (Biaya $2.500)", 3800); return 1; }
    FacP2C_BeginOfficialDocIssue(playerid, targetid, 2, FAC2C_FEE_GUNLIC, "Lisensi Senjata SAPD");
    return 1;
}

CMD:takegunlic(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pFactionId] != FACTION_SAPD || !gFactionPlayer[playerid][fpDuty])
    {
        Hud_Notify(playerid, "error", "SAPD Lisensi", "Khusus petugas SAPD ON DUTY.", 3600); return 1;
    }
    new targetid;
    if (sscanf(params, "u", targetid) || !IsPlayerConnected(targetid) || !gPlayer[targetid][pLoggedIn])
    {
        Hud_Notify(playerid, "info", "Penggunaan", "/takegunlic [id/nama]", 3600); return 1;
    }
    gPlayer[targetid][pHasGunlic] = false;
    new q[160];
    mysql_format(gDbHandle, q, sizeof(q), "UPDATE characters SET has_gunlic = 0, gunlic_expires_at = NULL WHERE id = %d", gPlayer[targetid][pCharId]);
    mysql_tquery(gDbHandle, q);
    Docs_RevokeOfficial(gPlayer[targetid][pCharId], "gunlic", targetid);
    Hud_Notify(playerid, "success", "SAPD Lisensi", "Lisensi Senjata warga telah dicabut.", 3800);
    Hud_Notify(targetid, "warning", "Lisensi Dicabut", "Petugas SAPD telah mencabut Lisensi Senjata Anda.", 4500);
    return 1;
}

CMD:makesks(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pFactionId] != FACTION_EMS || !gFactionPlayer[playerid][fpDuty])
    {
        Hud_Notify(playerid, "error", "EMS SKS", "Khusus petugas EMS ON DUTY.", 3600); return 1;
    }
    new targetid;
    if (sscanf(params, "u", targetid)) { Hud_Notify(playerid, "info", "Penggunaan", "/makesks [id/nama] (Biaya $300)", 3800); return 1; }
    FacP2C_BeginOfficialDocIssue(playerid, targetid, 3, FAC2C_FEE_SKS, "SKS EMS");
    return 1;
}

stock bool:FacP2C_ToggleTandu(emsPid, targetid)
{
    if (gPlayer[emsPid][pFactionId] != FACTION_EMS || !gFactionPlayer[emsPid][fpDuty])
    {
        Hud_Notify(emsPid, "error", "EMS Tandu", "Khusus petugas EMS ON DUTY.", 3600); return false;
    }
    if (gFacP2C[emsPid][fp2cCarryPatient] != INVALID_PLAYER_ID)
    {
        FacP2C_ReleaseTandu(emsPid);
        Hud_SendToast(emsPid, "info", "EMS Tandu", "Pasien diturunkan dari tandu medis.", 3200);
        return true;
    }
    if (targetid < 0 || targetid >= MAX_PLAYERS || !IsPlayerConnected(targetid) || !gPlayer[targetid][pLoggedIn] || targetid == emsPid)
    {
        Hud_Notify(emsPid, "error", "EMS Tandu", "Pasien target tidak valid.", 3600); return false;
    }
    new Float:ex, Float:ey, Float:ez;
    GetPlayerPos(emsPid, ex, ey, ez);
    if (!IsPlayerInRangeOfPoint(targetid, 5.0, ex, ey, ez) || IsPlayerInAnyVehicle(targetid))
    {
        Hud_Notify(emsPid, "warning", "EMS Tandu", "Dekati pasien di luar kendaraan (<= 5 meter).", 3600); return false;
    }
    gFacP2C[emsPid][fp2cCarryPatient] = targetid;
    gFacP2C[targetid][fp2cCarriedBy] = emsPid;
    gFacP2C[emsPid][fp2cTanduObj] = CreateDynamicObject(FAC2C_MODEL_TANDU, ex, ey, ez - 0.55, 0.0, 0.0, 0.0, GetPlayerVirtualWorld(emsPid), GetPlayerInterior(emsPid), -1, 60.0, 60.0);
    TogglePlayerControllable(targetid, false);
    ApplyAnimation(targetid, "BEACH", "bather", 4.1, true, false, false, true, 0, SYNC_ALL);
    Hud_Notify(emsPid, "success", "EMS Tandu", "Pasien diletakkan di atas tandu. Ketik /tandu load dekat Ambulans atau /tandu drop untuk menurunkan.", 4800);
    Hud_Notify(targetid, "info", "Evakuasi Medis", "Petugas EMS mengevakuasi Anda menggunakan tandu medis.", 4200);
    return true;
}

CMD:tandu(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pFactionId] != FACTION_EMS || !gFactionPlayer[playerid][fpDuty])
    {
        Hud_Notify(playerid, "error", "EMS Tandu", "Khusus petugas EMS ON DUTY.", 3600); return 1;
    }
    if (!strcmp(params, "drop", true))
    {
        FacP2C_ReleaseTandu(playerid);
        Hud_SendToast(playerid, "info", "EMS Tandu", "Tandu dilepaskan.", 3000);
        return 1;
    }
    if (!strcmp(params, "load", true))
    {
        new pat = gFacP2C[playerid][fp2cCarryPatient];
        if (pat == INVALID_PLAYER_ID || !IsPlayerConnected(pat))
        {
            Hud_Notify(playerid, "warning", "EMS Tandu", "Anda tidak sedang membawa pasien di tandu.", 3600); return 1;
        }
        new vid = Veh_FindNearestAny(playerid, 7.0);
        if (vid == INVALID_VEHICLE_ID || GetVehicleModel(vid) != 416)
        {
            Hud_Notify(playerid, "warning", "EMS Tandu", "Dekati kendaraan Ambulans (model 416) untuk menaikkan pasien.", 3800); return 1;
        }
        FacP2C_ReleaseTandu(playerid);
        PutPlayerInVehicle(pat, vid, 2);
        Hud_Notify(playerid, "success", "EMS Tandu", "Pasien berhasil dimasukkan ke dalam Ambulans!", 3800);
        return 1;
    }
    new targetid;
    if (sscanf(params, "u", targetid))
    {
        Hud_Notify(playerid, "info", "Penggunaan /tandu", "/tandu [id/nama | load | drop]", 3800); return 1;
    }
    FacP2C_ToggleTandu(playerid, targetid);
    return 1;
}

CMD:dlog(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn]) return 1;
    if ((gPlayer[playerid][pFactionId] != FACTION_EMS || !gFactionPlayer[playerid][fpDuty]) && Admin_GetLevel(playerid) < 1)
    {
        Hud_Notify(playerid, "error", "Inspeksi Luka", "Perintah /dlog khusus EMS ON DUTY atau Admin.", 3800); return 1;
    }
    new targetid;
    if (sscanf(params, "u", targetid) || !IsPlayerConnected(targetid) || !gPlayer[targetid][pLoggedIn])
    {
        Hud_Notify(playerid, "info", "Penggunaan /dlog", "/dlog [id/nama]", 3600); return 1;
    }
    if (Admin_GetLevel(playerid) < 1)
    {
        new Float:px, Float:py, Float:pz;
        GetPlayerPos(playerid, px, py, pz);
        if (!IsPlayerInRangeOfPoint(targetid, 8.0, px, py, pz))
        {
            Hud_Notify(playerid, "warning", "Inspeksi Luka", "Dekati pasien (<= 8 meter) untuk memeriksa luka.", 3600); return 1;
        }
    }
    FacP2C_OpenDamageLogs(playerid, targetid);
    return 1;
}

CMD:adlog(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn] || Admin_GetLevel(playerid) < 1)
    {
        Hud_Notify(playerid, "error", "Akses Ditolak", "Perintah /adlog khusus Admin (Level 1+).", 3600); return 1;
    }
    new targetid;
    if (sscanf(params, "u", targetid) || !IsPlayerConnected(targetid) || !gPlayer[targetid][pLoggedIn])
    {
        Hud_Notify(playerid, "info", "Penggunaan /adlog", "/adlog [id/nama]", 3600); return 1;
    }
    FacP2C_OpenDamageLogs(playerid, targetid);
    return 1;
}

CMD:makekta(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pFactionId] != FACTION_PEMERINTAH || !gFactionPlayer[playerid][fpDuty])
    {
        Hud_Notify(playerid, "error", "Pemerintah KTA", "Khusus aparatur Pemerintah ON DUTY.", 3600); return 1;
    }
    new targetid;
    if (sscanf(params, "u", targetid)) { Hud_Notify(playerid, "info", "Penggunaan", "/makekta [id/nama] (Biaya $250)", 3800); return 1; }
    FacP2C_BeginOfficialDocIssue(playerid, targetid, 4, FAC2C_FEE_KTA, "KTA Pemerintah");
    return 1;
}

CMD:takektp(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn] || gPlayer[playerid][pFactionId] != FACTION_PEMERINTAH || !gFactionPlayer[playerid][fpDuty] || gPlayer[playerid][pFactionRank] < 4)
    {
        Hud_Notify(playerid, "error", "Pemerintah", "Khusus Aparatur Pemerintah ON DUTY (Rank 4+).", 3800); return 1;
    }
    new targetid;
    if (sscanf(params, "u", targetid) || !IsPlayerConnected(targetid) || !gPlayer[targetid][pLoggedIn])
    {
        Hud_Notify(playerid, "info", "Penggunaan", "/takektp [id/nama]", 3600); return 1;
    }
    gPlayer[targetid][pHasKtp] = false;
    new q[160];
    mysql_format(gDbHandle, q, sizeof(q), "UPDATE characters SET has_ktp = 0 WHERE id = %d", gPlayer[targetid][pCharId]);
    mysql_tquery(gDbHandle, q);
    Docs_RevokeOfficial(gPlayer[targetid][pCharId], "ktp", targetid);
    new slot = Inv_FindSlotWithItem(targetid, INV_ITEM_CARD_KTP, 1);
    if (slot != -1) Inv_JobConsumeItem(targetid, slot, INV_ITEM_CARD_KTP, 1, "Pencabutan KTP Pemerintah", "", 0);
    Hud_Notify(playerid, "success", "Pemerintah", "KTP warga telah dicabut.", 3800);
    Hud_Notify(targetid, "warning", "KTP Dicabut", "Aparatur Pemerintah telah mencabut KTP Anda.", 4500);
    return 1;
}

CMD:ubahnamaktp(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn]) return 1;
    new bool:isGov = (gPlayer[playerid][pFactionId] == FACTION_PEMERINTAH && gFactionPlayer[playerid][fpDuty] && gPlayer[playerid][pFactionRank] >= 3);
    new bool:isAdm = (Admin_GetLevel(playerid) >= 3);
    if (!isGov && !isAdm)
    {
        Hud_Notify(playerid, "error", "Ubah Nama KTP", "Khusus Aparatur Pemerintah (Rank 3+ ON DUTY) atau Admin Lv 3+.", 4000); return 1;
    }
    new targetid, newName[MAX_PLAYER_NAME + 1];
    if (sscanf(params, "us[25]", targetid, newName) || !IsPlayerConnected(targetid) || !gPlayer[targetid][pLoggedIn])
    {
        Hud_Notify(playerid, "info", "Penggunaan /ubahnamaktp", "/ubahnamaktp [id/nama] [Nama_Baru] (Biaya $1.500)", 4500); return 1;
    }
    if (!Char_IsValidRpName(newName))
    {
        Hud_Notify(playerid, "error", "Ubah Nama KTP", "Format nama baru wajib Roleplay 'Nama_Belakang' (5-24 huruf, awalan kapital).", 4500); return 1;
    }
    if (!Db_IsConnected()) return 1;

    new q[192];
    mysql_format(gDbHandle, q, sizeof(q), "SELECT COUNT(*) AS cnt FROM characters WHERE name = '%e'", newName);
    mysql_tquery(gDbHandle, q, "OnFac2CRenameCheckDone", "iiiis",
        playerid, gFacP2C[playerid][fp2cSessionSeq], targetid, gPlayer[targetid][pCharId], newName);
    return 1;
}

public OnFac2CRenameCheckDone(officerid, seq, targetid, targetCharId, const newName[])
{
    if (!IsPlayerConnected(officerid) || gFacP2C[officerid][fp2cSessionSeq] != seq) return 1;
    if (!IsPlayerConnected(targetid) || gPlayer[targetid][pCharId] != targetCharId)
    {
        Hud_Notify(officerid, "error", "Ubah Nama KTP", "Target sudah keluar dari kota.", 3600); return 1;
    }
    new cnt = 0;
    if (cache_num_rows() > 0) cache_get_value_name_int(0, "cnt", cnt);
    if (cnt > 0)
    {
        Hud_Notify(officerid, "error", "Ubah Nama KTP", "Nama karakter baru sudah digunakan oleh warga lain.", 4200); return 1;
    }

    format(gFacP2C[targetid][fp2cPendRenameNewName], MAX_PLAYER_NAME + 1, "%s", newName);
    gFacP2C[targetid][fp2cPendRenameTarget] = officerid;

    // Bebas biaya jika dilakukan oleh Admin Lv 3+
    if (Admin_GetLevel(officerid) >= 3 && gPlayer[officerid][pFactionId] != FACTION_PEMERINTAH)
    {
        OnFac2CRenameFeePaid(targetCharId, targetid, 1, officerid);
        return 1;
    }
    if (gPlayer[targetid][pCash] < FAC2C_FEE_RENAME_KTP)
    {
        Hud_Notify(officerid, "error", "Ubah Nama KTP", "Uang tunai warga kurang (biaya administrasi $1.500).", 4200);
        Hud_Notify(targetid, "warning", "Ubah Nama KTP", "Dibutuhkan uang tunai $1.500 untuk perubahan nama KTP.", 4200);
        return 1;
    }
    if (!Econ_Charge(targetid, ECON_WALLET_CASH, FAC2C_FEE_RENAME_KTP, "ktp_rename", "Pemerintah Kota Impian", "Biaya Ubah Nama KTP", "OnFac2CRenameFeePaid", officerid))
    {
        Hud_Notify(officerid, "error", "Ubah Nama KTP", "Target sedang menjalankan transaksi keuangan lain.", 3800);
    }
    return 1;
}

public OnFac2CRenameFeePaid(charId, targetid, ok, officerid)
{
    if (targetid == INVALID_PLAYER_ID || !IsPlayerConnected(targetid)) return 1;
    new newName[MAX_PLAYER_NAME + 1];
    format(newName, sizeof(newName), "%s", gFacP2C[targetid][fp2cPendRenameNewName]);
    gFacP2C[targetid][fp2cPendRenameNewName][0] = '\0';
    gFacP2C[targetid][fp2cPendRenameTarget] = INVALID_PLAYER_ID;

    if (!ok || newName[0] == '\0')
    {
        if (officerid >= 0 && officerid < MAX_PLAYERS && IsPlayerConnected(officerid))
            Hud_Notify(officerid, "error", "Ubah Nama KTP", "Pembayaran biaya ganti nama KTP gagal.", 4000);
        return 1;
    }

    new oldName[MAX_PLAYER_NAME + 1];
    format(oldName, sizeof(oldName), "%s", gPlayer[targetid][pCharName]);
    format(gPlayer[targetid][pCharName], MAX_PLAYER_NAME + 1, "%s", newName);
    SetPlayerName(targetid, newName);

    if (Db_IsConnected() && charId > 0)
    {
        new q[256];
        mysql_format(gDbHandle, q, sizeof(q), "UPDATE characters SET name = '%e' WHERE id = %d", newName, charId);
        mysql_tquery(gDbHandle, q);
        mysql_format(gDbHandle, q, sizeof(q), "UPDATE mdc_warrants SET target_name = '%e' WHERE target_char_id = %d", newName, charId);
        mysql_tquery(gDbHandle, q);
    }

    new sum[160], msg[160];
    format(sum, sizeof(sum), "Ubah nama KTP karakter #%d: %s -> %s", charId, oldName, newName);
    Db_AuditLog("faction", "ubahnamaktp",
        (officerid >= 0 && officerid < MAX_PLAYERS && IsPlayerConnected(officerid)) ? gPlayer[officerid][pUserId] : 0,
        (officerid >= 0 && officerid < MAX_PLAYERS && IsPlayerConnected(officerid)) ? gPlayer[officerid][pCharId] : 0,
        gPlayer[targetid][pUserId], charId, sum);

    format(msg, sizeof(msg), "Nama KTP Anda resmi diubah dari %s menjadi %s.", oldName, newName);
    Hud_Notify(targetid, "success", "Identitas Diperbarui", msg, 5500);
    if (officerid >= 0 && officerid < MAX_PLAYERS && IsPlayerConnected(officerid))
    {
        format(msg, sizeof(msg), "Nama KTP warga berhasil diubah: %s -> %s.", oldName, newName);
        Hud_Notify(officerid, "success", "Pemerintah · KTP", msg, 4800);
    }
    return 1;
}

CMD:blacklist(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn]) return 1;
    new targetid, days, reason[144];
    if (sscanf(params, "uis[144]", targetid, days, reason))
    {
        Hud_Notify(playerid, "info", "Penggunaan /blacklist", "/blacklist [id/nama] [hari | 0=permanen] [alasan]", 4500);
        return 1;
    }
    FacP2C_AddBlacklist(playerid, targetid, days, reason);
    return 1;
}

CMD:unblacklist(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn]) return 1;
    new blId;
    if (sscanf(params, "i", blId) || blId <= 0)
    {
        Hud_Notify(playerid, "info", "Penggunaan /unblacklist", "/unblacklist [id_blacklist] (lihat ID di tab Blacklist /faksi)", 4500);
        return 1;
    }
    FacP2C_RevokeBlacklist(playerid, blId);
    return 1;
}
