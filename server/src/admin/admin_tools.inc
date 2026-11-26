#if defined _SRC_ADMIN_TOOLS_INC
    #endinput
#endif
#define _SRC_ADMIN_TOOLS_INC

// Modul Utilitas Lanjutan Admin & Pemain (Irisan 5):
//   - Publik (Lv 0): /id
//   - Helper (Lv 1+): /fixes, /near, /slap
//   - Moderator (Lv 2+): /setint, /setvw, /setarmour (/setam), /setskin
//   - Senior Admin (Lv 3+): /ahide, /stafflist, /changegender
//   - Head Admin (Lv 4+, re-check DB async): /setlevel, /achangename, /schedulemt (/smt)
//   - Owner (Lv 5 users.role=5, re-check DB async, bukan RCON polos):
//     /setbankmoney (/setbmoney via Econ_AdminSetBank), /aresign (/makeadminoff demosi offline)
//   - Nol %s di mysql_format, nol mysql_query sinkron, nol gettime() Pawn, nol mutasi cash/bank langsung.

forward AdminTools_ExecuteSetLevelNow(adminid, targetid, targetUserId, targetCharId, newLevel, const reason[]);
forward AdminTools_ExecuteChangeNameNow(adminid, targetid, targetUserId, targetCharId, const newName[], const reason[]);
forward OnAdminChangeNameChecked(adminid, adminSeq, targetid, targetCharId, const newName[], const reason[]);
forward AdminTools_ExecuteScheduleMtNow(adminid, minutes, const reason[]);
forward AdminTools_ExecuteDemoteOfflineNow(adminid, const username[], const reason[]);
forward OnAdminDemoteOfflineLoaded(adminid, seq, const username[], const reason[]);
forward AdminTools_ExecuteSetCharSlotNow(adminid, targetid, targetUserId, targetCharId, newSlots, const reason[]);

// State countdown maintenance terkelola (tanpa SendRconCommand("gmx"))
static bool:gAdminMtActive = false;
static gAdminMtRemSec = 0;
static gAdminMtReason[ADMIN_REASON_MAX_LEN + 1];
static gAdminMtByName[MAX_PLAYER_NAME + 1];

public AdminTools_SecondTick()
{
    if (!gAdminMtActive) return 1;

    if (gAdminMtRemSec > 0)
    {
        gAdminMtRemSec--;
    }

    if (gAdminMtRemSec == 0)
    {
        gAdminMtActive = false;
        new msg[224];
        format(msg, sizeof(msg),
            "Waktu tunggu selesai! Mohon keluar kota dengan tertib agar perawatan oleh %s berjalan aman. (%s)",
            gAdminMtByName, gAdminMtReason);
        for (new idx = 0; idx < gConnectedCount; idx++)
        {
            new p = gConnectedPlayers[idx];
            if (IsPlayerConnected(p) && gPlayer[p][pLoggedIn])
            {
                Player_Save(p);
                Hud_SendBanner(p, "danger", "MAINTENANCE DIMULAI", msg, 9000, true);
            }
        }
        return 1;
    }

    if ((gAdminMtRemSec >= 60 && (gAdminMtRemSec % 60) == 0)
        || gAdminMtRemSec == 30 || gAdminMtRemSec == 10 || gAdminMtRemSec == 5)
    {
        new msg[224];
        if (gAdminMtRemSec >= 60)
        {
            format(msg, sizeof(msg), "Server akan masuk perawatan dalam %d menit. Alasan: %s",
                gAdminMtRemSec / 60, gAdminMtReason);
        }
        else
        {
            format(msg, sizeof(msg), "Server akan masuk perawatan dalam %d detik! Simpan aktivitas RP Anda.",
                gAdminMtRemSec);
        }
        for (new idx = 0; idx < gConnectedCount; idx++)
        {
            new p = gConnectedPlayers[idx];
            if (IsPlayerConnected(p) && gPlayer[p][pLoggedIn])
            {
                Hud_SendBanner(p, "warning", "JADWAL MAINTENANCE", msg, 6500, true);
            }
        }
    }
    return 1;
}

// Toggle /ahide (dipakai oleh CMD:ahide maupun panel /tx Tab Main)
stock bool:AdminTools_ToggleHide(playerid, bool:fromPanel = false)
{
    if (!Admin_HasActionPerm(playerid, ACT_AHIDE_STAFF))
    {
        Admin_LogAuthDenied(playerid, "ahide");
        Hud_Notify(playerid, "error", "Mode Sembunyi", "Mode sembunyi (/ahide) khusus Senior Admin (Level 3+).", 4000);
        if (fromPanel) AdminPanel_SendFeedback(playerid, false, "Mode sembunyi khusus Senior Admin (Level 3+).");
        return false;
    }

    gPlayer[playerid][pAdminHidden] = !gPlayer[playerid][pAdminHidden];
    new hiddenVal = gPlayer[playerid][pAdminHidden] ? 1 : 0;

    if (Db_IsConnected() && gPlayer[playerid][pUserId] > 0)
    {
        new query[160];
        mysql_format(gDbHandle, query, sizeof(query),
            "UPDATE users SET admin_hidden = %d WHERE id = %d", hiddenVal, gPlayer[playerid][pUserId]);
        mysql_tquery(gDbHandle, query);
    }

    Db_AuditLog("admin", "ahide_toggle", gPlayer[playerid][pUserId], gPlayer[playerid][pCharId], 0, 0,
        hiddenVal ? "Mengaktifkan status sembunyi dari /admins publik" : "Menonaktifkan status sembunyi (/admins)");

    new msg[128];
    format(msg, sizeof(msg), "Status sembunyi (/ahide): %s (staf Lv 3+ tetap melihat di /stafflist).",
        hiddenVal ? "AKTIF" : "NONAKTIF");
    Hud_Notify(playerid, "info", "Mode Sembunyi", msg, 4500);
    if (fromPanel)
    {
        AdminPanel_SendInit(playerid);
        AdminPanel_SendFeedback(playerid, true, msg);
    }
    return true;
}

// =========================================================================
// Publik (Lv 0): /id
// =========================================================================
CMD:id(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn])
    {
        Hud_Notify(playerid, "error", "Cari Pemain", "Anda harus masuk ke karakter terlebih dahulu.", 3500);
        return 1;
    }
    new token[32];
    if (sscanf(params, "s[32]", token))
    {
        Hud_Notify(playerid, "info", "Penggunaan", "/id [ID pemain atau sebagian nama karakter]", 4000);
        return 1;
    }

    new bool:allDigits = (token[0] != '\0');
    for (new k = 0; token[k] != '\0'; k++)
    {
        if (token[k] < '0' || token[k] > '9') { allDigits = false; break; }
    }

    new found = 0;
    if (allDigits)
    {
        new tid = strval(token);
        if (tid >= 0 && tid < MAX_PLAYERS && IsPlayerConnected(tid) && gPlayer[tid][pLoggedIn])
        {
            new rpName[MAX_PLAYER_NAME + 1], line[128];
            Player_GetRpName(tid, rpName, sizeof(rpName));
            format(line, sizeof(line), "[ID] (ID: %d) %s | Level: %d", tid, rpName, gPlayer[tid][pLevel]);
            SendClientMessage(playerid, COLOR_INFO, line);
            return 1;
        }
    }

    for (new idx = 0; idx < gConnectedCount && found < 10; idx++)
    {
        new p = gConnectedPlayers[idx];
        if (!IsPlayerConnected(p) || !gPlayer[p][pLoggedIn]) continue;

        new rpName[MAX_PLAYER_NAME + 1];
        Player_GetRpName(p, rpName, sizeof(rpName));
        if (strfind(rpName, token, true) != -1 || strfind(gPlayer[p][pCharName], token, true) != -1)
        {
            new line[128];
            format(line, sizeof(line), "[ID] (ID: %d) %s | Level: %d", p, rpName, gPlayer[p][pLevel]);
            SendClientMessage(playerid, COLOR_INFO, line);
            found++;
        }
    }

    if (found == 0)
    {
        Hud_Notify(playerid, "warning", "Cari Pemain", "Tidak ditemukan pemain online yang cocok.", 3500);
    }
    return 1;
}

// =========================================================================
// Helper (Lv 1+): /fixes, /near, /slap
// =========================================================================
CMD:fixes(playerid, const params[])
{
    #pragma unused params
    if (!gPlayer[playerid][pLoggedIn]) return 1;
    if (!Admin_HasActionPerm(playerid, ACT_OPEN_PANEL))
    {
        Admin_LogAuthDenied(playerid, "cmd:fixes");
        Hud_Notify(playerid, "error", "Fixes", "Anda tidak memiliki izin menggunakan /fixes (min. Helper / Level 1).", 4000);
        return 1;
    }
    if (Admin_IsSpectating(playerid) || AdminNoClip_IsActive(playerid))
    {
        Hud_Notify(playerid, "error", "Fixes", "Hentikan mode Spectate/NoClip terlebih dahulu sebelum menggunakan /fixes.", 4000);
        return 1;
    }
    if (gPlayer[playerid][pKnockedDown])
    {
        Hud_Notify(playerid, "error", "Fixes", "Tidak dapat menggunakan /fixes saat pingsan.", 4000);
        return 1;
    }

    ClearAnimations(playerid);
    SetCameraBehindPlayer(playerid);
    if (!gAdminState[playerid][asFrozen])
    {
        TogglePlayerControllable(playerid, true);
    }
    SetPlayerInterior(playerid, GetPlayerInterior(playerid));
    SetPlayerVirtualWorld(playerid, GetPlayerVirtualWorld(playerid));
    Hud_SyncPlayer(playerid, true);

    Hud_Notify(playerid, "success", "Fixes", "Kamera, animasi, dan sinkronisasi tampilan Anda telah diperbaiki.", 4000);
    return 1;
}

CMD:near(playerid, const params[])
{
    #pragma unused params
    if (!gPlayer[playerid][pLoggedIn]) return 1;
    if (!Admin_HasActionPerm(playerid, ACT_OPEN_PANEL))
    {
        Admin_LogAuthDenied(playerid, "cmd:near");
        Hud_Notify(playerid, "error", "Entitas Terdekat", "Anda tidak memiliki izin menggunakan /near (min. Helper / Level 1).", 4000);
        return 1;
    }

    new Float:px, Float:py, Float:pz;
    GetPlayerPos(playerid, px, py, pz);
    new pInt = GetPlayerInterior(playerid);
    new pVw = GetPlayerVirtualWorld(playerid);

    new hdr[128];
    format(hdr, sizeof(hdr), "=== ENTITAS TERDEKAT (Pos: %.1f, %.1f, %.1f | Int:%d VW:%d) ===", px, py, pz, pInt, pVw);
    SendClientMessage(playerid, COLOR_ADMIN, hdr);

    // 1. ATM terdekat (radius <= 50m)
    new atmFound = 0;
    for (new i = 0; i < ECON_MAX_ATMS && atmFound < 5; i++)
    {
        if (!gAtms[i][atmUsed]) continue;
        if (gAtms[i][atmInterior] != pInt || gAtms[i][atmVw] != pVw) continue;
        new Float:d = floatsqroot(
            (gAtms[i][atmX] - px) * (gAtms[i][atmX] - px)
            + (gAtms[i][atmY] - py) * (gAtms[i][atmY] - py)
            + (gAtms[i][atmZ] - pz) * (gAtms[i][atmZ] - pz)
        );
        if (d <= 50.0)
        {
            new line[128];
            format(line, sizeof(line), "  [ATM #%d] %s (%.1fm)", gAtms[i][atmDbId], gAtms[i][atmLabel], d);
            SendClientMessage(playerid, COLOR_INFO, line);
            atmFound++;
        }
    }

    // 2. Kendaraan terdekat (radius <= 30m)
    new vehFound = 0;
    for (new vid = 1; vid < MAX_VEHICLES && vehFound < 5; vid++)
    {
        new mdl = GetVehicleModel(vid);
        if (mdl == 0) continue;
        if (GetVehicleVirtualWorld(vid) != pVw) continue;
        new Float:d = GetVehicleDistanceFromPoint(vid, px, py, pz);
        if (d <= 30.0)
        {
            new Float:vhp = 0.0;
            GetVehicleHealth(vid, vhp);
            new line[128];
            format(line, sizeof(line), "  [VEH #%d] Model %d | HP %.0f (%.1fm)", vid, mdl, vhp, d);
            SendClientMessage(playerid, COLOR_INFO, line);
            vehFound++;
        }
    }

    // 3. Pemain terdekat (radius <= 30m)
    new plrFound = 0;
    for (new idx = 0; idx < gConnectedCount && plrFound < 6; idx++)
    {
        new p = gConnectedPlayers[idx];
        if (p == playerid || !IsPlayerConnected(p) || !gPlayer[p][pLoggedIn]) continue;
        if (GetPlayerInterior(p) != pInt || GetPlayerVirtualWorld(p) != pVw) continue;
        new Float:d = GetPlayerDistanceFromPoint(p, px, py, pz);
        if (d <= 30.0)
        {
            new rpName[MAX_PLAYER_NAME + 1], line[128];
            Player_GetRpName(p, rpName, sizeof(rpName));
            format(line, sizeof(line), "  [PLAYER ID:%d] %s (%.1fm)", p, rpName, d);
            SendClientMessage(playerid, COLOR_INFO, line);
            plrFound++;
        }
    }

    if (atmFound == 0 && vehFound == 0 && plrFound == 0)
    {
        SendClientMessage(playerid, COLOR_INFO, "Tidak ada ATM (<=50m), kendaraan, atau pemain lain (<=30m) di sekitar Anda.");
    }
    return 1;
}

CMD:slap(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn]) return 1;
    if (!Admin_HasActionPerm(playerid, ACT_FREEZE))
    {
        Admin_LogAuthDenied(playerid, "cmd:slap");
        Hud_Notify(playerid, "error", "Slap", "Anda tidak memiliki izin menggunakan /slap (min. Helper / Level 1).", 4000);
        return 1;
    }

    new targetid;
    if (sscanf(params, "u", targetid))
    {
        Hud_Notify(playerid, "info", "Penggunaan", "/slap [id/nama]", 3500);
        return 1;
    }
    if (targetid == INVALID_PLAYER_ID || !IsPlayerConnected(targetid) || !gPlayer[targetid][pLoggedIn])
    {
        Hud_Notify(playerid, "error", "Slap", "Target tidak ditemukan atau belum masuk kota.", 4000);
        return 1;
    }
    if (!Admin_CanActOn(playerid, targetid, false))
    {
        Admin_LogHierarchyDenied(playerid, targetid, "slap");
        Hud_Notify(playerid, "error", "Slap", "Tidak dapat menindak admin dengan level setara atau lebih tinggi.", 4500);
        return 1;
    }
    if (!Admin_CheckRateLimit(playerid, ADMIN_RL_ACTION, "slap")) return 1;

    new Float:x, Float:y, Float:z;
    GetPlayerPos(targetid, x, y, z);
    SetPlayerPos(targetid, x, y, z + 5.0);

    new adminName[MAX_PLAYER_NAME + 1], targetName[MAX_PLAYER_NAME + 1], summary[160], msg[128];
    Player_GetRpName(playerid, adminName, sizeof(adminName));
    Player_GetRpName(targetid, targetName, sizeof(targetName));
    format(summary, sizeof(summary), "Slap %s (ID:%d) oleh %s", targetName, targetid, adminName);
    Db_AuditLog("admin", "slap", gPlayer[playerid][pUserId], gPlayer[playerid][pCharId],
        gPlayer[targetid][pUserId], gPlayer[targetid][pCharId], summary);

    format(msg, sizeof(msg), "Anda melakukan slap kepada %s.", targetName);
    Hud_Notify(playerid, "success", "Slap", msg, 3500);
    Hud_Notify(targetid, "warning", "Slap Admin", "Anda di-slap oleh staff.", 3500);
    return 1;
}

// =========================================================================
// Moderator (Lv 2+): /setint, /setvw, /setarmour (/setam), /setskin
// =========================================================================
CMD:setint(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn]) return 1;
    if (!Admin_HasActionPerm(playerid, ACT_SET_HP_NEEDS))
    {
        Admin_LogAuthDenied(playerid, "cmd:setint");
        Hud_Notify(playerid, "error", "Set Interior", "Perintah /setint khusus Moderator (Level 2+).", 4000);
        return 1;
    }

    new targetid, interior;
    if (sscanf(params, "ud", targetid, interior))
    {
        Hud_Notify(playerid, "info", "Penggunaan", "/setint [id/nama] [interior 0-255]", 4000);
        return 1;
    }
    if (targetid == INVALID_PLAYER_ID || !IsPlayerConnected(targetid) || !gPlayer[targetid][pLoggedIn])
    {
        Hud_Notify(playerid, "error", "Set Interior", "Target tidak ditemukan atau belum masuk kota.", 4000);
        return 1;
    }
    if (!Admin_CanActOn(playerid, targetid, true))
    {
        Admin_LogHierarchyDenied(playerid, targetid, "setint");
        Hud_Notify(playerid, "error", "Set Interior", "Tidak dapat mengubah interior admin dengan level setara atau lebih tinggi.", 4500);
        return 1;
    }
    if (interior < 0 || interior > 255)
    {
        Hud_Notify(playerid, "error", "Set Interior", "ID Interior harus 0 hingga 255.", 4000);
        return 1;
    }

    SetPlayerInterior(targetid, interior);
    gPlayer[targetid][pInterior] = interior;

    new targetName[MAX_PLAYER_NAME + 1], summary[160], msg[128];
    Player_GetRpName(targetid, targetName, sizeof(targetName));
    format(summary, sizeof(summary), "Set interior %s menjadi %d", targetName, interior);
    Db_AuditLog("admin", "setint", gPlayer[playerid][pUserId], gPlayer[playerid][pCharId],
        gPlayer[targetid][pUserId], gPlayer[targetid][pCharId], summary);

    format(msg, sizeof(msg), "Interior %s diatur ke %d.", targetName, interior);
    Hud_Notify(playerid, "success", "Set Interior", msg, 3500);
    return 1;
}

CMD:setvw(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn]) return 1;
    if (!Admin_HasActionPerm(playerid, ACT_SET_HP_NEEDS))
    {
        Admin_LogAuthDenied(playerid, "cmd:setvw");
        Hud_Notify(playerid, "error", "Set Virtual World", "Perintah /setvw khusus Moderator (Level 2+).", 4000);
        return 1;
    }

    new targetid, vw;
    if (sscanf(params, "ud", targetid, vw))
    {
        Hud_Notify(playerid, "info", "Penggunaan", "/setvw [id/nama] [virtual world 0-1000000]", 4000);
        return 1;
    }
    if (targetid == INVALID_PLAYER_ID || !IsPlayerConnected(targetid) || !gPlayer[targetid][pLoggedIn])
    {
        Hud_Notify(playerid, "error", "Set Virtual World", "Target tidak ditemukan atau belum masuk kota.", 4000);
        return 1;
    }
    if (!Admin_CanActOn(playerid, targetid, true))
    {
        Admin_LogHierarchyDenied(playerid, targetid, "setvw");
        Hud_Notify(playerid, "error", "Set Virtual World", "Tidak dapat mengubah virtual world admin dengan level setara atau lebih tinggi.", 4500);
        return 1;
    }
    if (vw < 0 || vw > 1000000)
    {
        Hud_Notify(playerid, "error", "Set Virtual World", "Virtual World harus 0 hingga 1000000.", 4000);
        return 1;
    }

    SetPlayerVirtualWorld(targetid, vw);
    gPlayer[targetid][pVirtualWorld] = vw;

    new targetName[MAX_PLAYER_NAME + 1], summary[160], msg[128];
    Player_GetRpName(targetid, targetName, sizeof(targetName));
    format(summary, sizeof(summary), "Set virtual world %s menjadi %d", targetName, vw);
    Db_AuditLog("admin", "setvw", gPlayer[playerid][pUserId], gPlayer[playerid][pCharId],
        gPlayer[targetid][pUserId], gPlayer[targetid][pCharId], summary);

    format(msg, sizeof(msg), "Virtual World %s diatur ke %d.", targetName, vw);
    Hud_Notify(playerid, "success", "Set Virtual World", msg, 3500);
    return 1;
}

CMD:setarmour(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn]) return 1;
    if (!Admin_HasActionPerm(playerid, ACT_SET_HP_NEEDS))
    {
        Admin_LogAuthDenied(playerid, "cmd:setarmour");
        Hud_Notify(playerid, "error", "Set Armour", "Perintah /setarmour khusus Moderator (Level 2+).", 4000);
        return 1;
    }

    new targetid, Float:armour;
    if (sscanf(params, "uf", targetid, armour))
    {
        Hud_Notify(playerid, "info", "Penggunaan", "/setarmour [id/nama] [0-100]", 4000);
        return 1;
    }
    if (targetid == INVALID_PLAYER_ID || !IsPlayerConnected(targetid) || !gPlayer[targetid][pLoggedIn])
    {
        Hud_Notify(playerid, "error", "Set Armour", "Target tidak ditemukan atau belum masuk kota.", 4000);
        return 1;
    }
    if (!Admin_CanActOn(playerid, targetid, true))
    {
        Admin_LogHierarchyDenied(playerid, targetid, "setarmour");
        Hud_Notify(playerid, "error", "Set Armour", "Tidak dapat mengubah armour admin dengan level setara atau lebih tinggi.", 4500);
        return 1;
    }
    if (armour < 0.0 || armour > 100.0)
    {
        Hud_Notify(playerid, "error", "Set Armour", "Nilai armour harus antara 0 hingga 100.", 4000);
        return 1;
    }

    SetPlayerArmour(targetid, armour);
    gPlayer[targetid][pArmour] = armour;
    Hud_SyncPlayer(targetid, false);

    new targetName[MAX_PLAYER_NAME + 1], summary[160], msg[128];
    Player_GetRpName(targetid, targetName, sizeof(targetName));
    format(summary, sizeof(summary), "Set armour %s menjadi %.1f", targetName, armour);
    Db_AuditLog("admin", "setarmour", gPlayer[playerid][pUserId], gPlayer[playerid][pCharId],
        gPlayer[targetid][pUserId], gPlayer[targetid][pCharId], summary);

    format(msg, sizeof(msg), "Armour %s diatur ke %.1f.", targetName, armour);
    Hud_Notify(playerid, "success", "Set Armour", msg, 3500);
    return 1;
}
alias:setarmour("setam")

CMD:setskin(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn]) return 1;
    if (!Admin_HasActionPerm(playerid, ACT_SET_HP_NEEDS))
    {
        Admin_LogAuthDenied(playerid, "cmd:setskin");
        Hud_Notify(playerid, "error", "Set Skin", "Perintah /setskin khusus Moderator (Level 2+).", 4000);
        return 1;
    }

    new targetid, skinId;
    if (sscanf(params, "ud", targetid, skinId))
    {
        Hud_Notify(playerid, "info", "Penggunaan", "/setskin [id/nama] [skin ID 0-311]", 4000);
        return 1;
    }
    if (targetid == INVALID_PLAYER_ID || !IsPlayerConnected(targetid) || !gPlayer[targetid][pLoggedIn])
    {
        Hud_Notify(playerid, "error", "Set Skin", "Target tidak ditemukan atau belum masuk kota.", 4000);
        return 1;
    }
    if (!Admin_CanActOn(playerid, targetid, true))
    {
        Admin_LogHierarchyDenied(playerid, targetid, "setskin");
        Hud_Notify(playerid, "error", "Set Skin", "Tidak dapat mengubah skin admin dengan level setara atau lebih tinggi.", 4500);
        return 1;
    }
    if (skinId < 0 || skinId > 311 || skinId == 74)
    {
        Hud_Notify(playerid, "error", "Set Skin", "ID Skin tidak valid (harus 0-311, kecuali 74).", 4000);
        return 1;
    }

    gPlayer[targetid][pSkin] = skinId;
    SetPlayerSkin(targetid, skinId);

    if (Db_IsConnected() && gPlayer[targetid][pCharId] > 0)
    {
        new query[160];
        mysql_format(gDbHandle, query, sizeof(query),
            "UPDATE characters SET skin = %d WHERE id = %d", skinId, gPlayer[targetid][pCharId]);
        mysql_tquery(gDbHandle, query);
    }

    new targetName[MAX_PLAYER_NAME + 1], summary[160], msg[128];
    Player_GetRpName(targetid, targetName, sizeof(targetName));
    format(summary, sizeof(summary), "Set skin %s menjadi #%d", targetName, skinId);
    Db_AuditLog("admin", "setskin", gPlayer[playerid][pUserId], gPlayer[playerid][pCharId],
        gPlayer[targetid][pUserId], gPlayer[targetid][pCharId], summary);

    format(msg, sizeof(msg), "Skin %s diatur ke #%d.", targetName, skinId);
    Hud_Notify(playerid, "success", "Set Skin", msg, 3500);
    return 1;
}

// =========================================================================
// Senior Admin (Lv 3+): /ahide, /stafflist, /changegender
// =========================================================================
CMD:ahide(playerid, const params[])
{
    #pragma unused params
    if (!gPlayer[playerid][pLoggedIn]) return 1;
    AdminTools_ToggleHide(playerid, false);
    return 1;
}

CMD:stafflist(playerid, const params[])
{
    #pragma unused params
    if (!gPlayer[playerid][pLoggedIn]) return 1;
    if (!Admin_HasActionPerm(playerid, ACT_AHIDE_STAFF))
    {
        Admin_LogAuthDenied(playerid, "cmd:stafflist");
        Hud_Notify(playerid, "error", "Daftar Staff", "Daftar staff lengkap (/stafflist) khusus Senior Admin (Level 3+).", 4000);
        return 1;
    }

    SendClientMessage(playerid, COLOR_ADMIN, "=== DAFTAR STAFF ONLINE LENGKAP (TERMASUK HIDDEN) ===");
    new count = 0;
    for (new idx = 0; idx < gConnectedCount; idx++)
    {
        new i = gConnectedPlayers[idx];
        if (!IsPlayerConnected(i) || !gPlayer[i][pLoggedIn]) continue;
        new lvl = Admin_GetLevel(i);
        if (lvl < 1) continue;

        new rpName[MAX_PLAYER_NAME + 1], rankName[33], tags[64], line[192];
        Player_GetRpName(i, rpName, sizeof(rpName));
        Admin_GetRankName(lvl, rankName, sizeof(rankName));
        tags[0] = '\0';
        strcat(tags, Admin_IsDuty(i) ? "[DUTY]" : "[OFF]", sizeof(tags));
        if (gPlayer[i][pAdminHidden]) strcat(tags, " [HIDDEN]", sizeof(tags));
        if (gAdminState[i][asGodMode]) strcat(tags, " [GOD]", sizeof(tags));
        if (AdminNoClip_IsActive(i)) strcat(tags, " [NOCLIP]", sizeof(tags));
        if (Admin_IsSpectating(i)) strcat(tags, " [SPEC]", sizeof(tags));

        format(line, sizeof(line), "  [%s Lv %d] %s (%s, ID:%d) — %s",
            rankName, lvl, rpName, gPlayer[i][pAccountName], i, tags);
        SendClientMessage(playerid, COLOR_INFO, line);
        count++;
    }
    if (count == 0)
    {
        SendClientMessage(playerid, COLOR_INFO, "Tidak ada staff online saat ini.");
    }
    return 1;
}

CMD:changegender(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn]) return 1;
    if (!Admin_HasActionPerm(playerid, ACT_AHIDE_STAFF))
    {
        Admin_LogAuthDenied(playerid, "cmd:changegender");
        Hud_Notify(playerid, "error", "Ubah Gender", "Perintah /changegender khusus Senior Admin (Level 3+).", 4000);
        return 1;
    }

    new targetid, gender;
    if (sscanf(params, "ud", targetid, gender))
    {
        Hud_Notify(playerid, "info", "Penggunaan", "/changegender [id/nama] [1=Laki-laki | 2=Perempuan]", 4000);
        return 1;
    }
    if (targetid == INVALID_PLAYER_ID || !IsPlayerConnected(targetid) || !gPlayer[targetid][pLoggedIn])
    {
        Hud_Notify(playerid, "error", "Ubah Gender", "Target tidak ditemukan atau belum masuk kota.", 4000);
        return 1;
    }
    if (!Admin_CanActOn(playerid, targetid, true))
    {
        Admin_LogHierarchyDenied(playerid, targetid, "changegender");
        Hud_Notify(playerid, "error", "Ubah Gender", "Tidak dapat mengubah data admin dengan level setara atau lebih tinggi.", 4500);
        return 1;
    }
    if (gender != 1 && gender != 2)
    {
        Hud_Notify(playerid, "error", "Ubah Gender", "Gender hanya 1 (Laki-laki) atau 2 (Perempuan).", 4000);
        return 1;
    }

    gPlayer[targetid][pGender] = gender;
    if (Db_IsConnected() && gPlayer[targetid][pCharId] > 0)
    {
        new query[160];
        mysql_format(gDbHandle, query, sizeof(query),
            "UPDATE characters SET gender = %d WHERE id = %d", gender, gPlayer[targetid][pCharId]);
        mysql_tquery(gDbHandle, query);
    }

    new targetName[MAX_PLAYER_NAME + 1], summary[160], msg[128];
    Player_GetRpName(targetid, targetName, sizeof(targetName));
    format(summary, sizeof(summary), "Ubah gender %s menjadi %s", targetName, (gender == 1) ? "Laki-laki" : "Perempuan");
    Db_AuditLog("admin", "changegender", gPlayer[playerid][pUserId], gPlayer[playerid][pCharId],
        gPlayer[targetid][pUserId], gPlayer[targetid][pCharId], summary);

    format(msg, sizeof(msg), "Jenis kelamin %s diubah menjadi %s.", targetName, (gender == 1) ? "Laki-laki" : "Perempuan");
    Hud_Notify(playerid, "success", "Ubah Gender", msg, 3500);
    return 1;
}

// =========================================================================
// Head Admin (Lv 4+, re-check DB async): /setlevel, /achangename, /schedulemt
// =========================================================================
public AdminTools_ExecuteSetLevelNow(adminid, targetid, targetUserId, targetCharId, newLevel, const reason[])
{
    if (!IsPlayerConnected(adminid) || !IsPlayerConnected(targetid)
        || gPlayer[targetid][pUserId] != targetUserId || gPlayer[targetid][pCharId] != targetCharId)
    {
        return 0;
    }
    if (!Admin_CanActOn(adminid, targetid, true))
    {
        Admin_LogHierarchyDenied(adminid, targetid, "setlevel");
        Hud_Notify(adminid, "error", "Set Level", "Tidak dapat mengubah level admin setara/lebih tinggi.", 4500);
        return 0;
    }

    new oldLvl = gPlayer[targetid][pLevel];
    gPlayer[targetid][pLevel] = newLevel;
    SetPlayerScore(targetid, newLevel);

    if (Db_IsConnected())
    {
        new query[160];
        mysql_format(gDbHandle, query, sizeof(query),
            "UPDATE characters SET level = %d WHERE id = %d", newLevel, targetCharId);
        mysql_tquery(gDbHandle, query);
    }

    new targetName[MAX_PLAYER_NAME + 1], summary[224], msg[144];
    Player_GetRpName(targetid, targetName, sizeof(targetName));
    format(summary, sizeof(summary), "Set level %s: %d -> %d | Alasan: %s", targetName, oldLvl, newLevel, reason);
    Db_AuditLog("admin", "setlevel", gPlayer[adminid][pUserId], gPlayer[adminid][pCharId],
        targetUserId, targetCharId, summary);

    format(msg, sizeof(msg), "Level karakter %s diubah dari %d ke %d.", targetName, oldLvl, newLevel);
    Hud_Notify(adminid, "success", "Set Level", msg, 4500);
    Hud_Notify(targetid, "info", "Level Karakter", msg, 4500);
    return 1;
}

CMD:setlevel(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn]) return 1;
    if (!Admin_HasActionPerm(playerid, ACT_CLEAR_WARN_TOOLS))
    {
        Admin_LogAuthDenied(playerid, "cmd:setlevel");
        Hud_Notify(playerid, "error", "Set Level", "Perintah /setlevel khusus Head Admin (Level 4+).", 4000);
        return 1;
    }

    new targetid, newLvl, rawReason[ADMIN_REASON_MAX_LEN + 1];
    if (sscanf(params, "uds[121]", targetid, newLvl, rawReason))
    {
        Hud_Notify(playerid, "info", "Penggunaan", "/setlevel [id/nama] [level 1-100] [alasan min 10 karakter]", 4500);
        return 1;
    }
    if (targetid == INVALID_PLAYER_ID || !IsPlayerConnected(targetid) || !gPlayer[targetid][pLoggedIn])
    {
        Hud_Notify(playerid, "error", "Set Level", "Target tidak ditemukan atau belum masuk kota.", 4000);
        return 1;
    }
    if (!Admin_CanActOn(playerid, targetid, true))
    {
        Admin_LogHierarchyDenied(playerid, targetid, "setlevel");
        Hud_Notify(playerid, "error", "Set Level", "Tidak dapat mengubah level admin setara atau lebih tinggi.", 4500);
        return 1;
    }
    if (newLvl < 1 || newLvl > ADMIN_MAX_CHAR_LEVEL)
    {
        Hud_Notify(playerid, "error", "Set Level", "Level karakter harus 1 hingga 100.", 4000);
        return 1;
    }
    new cleanReason[ADMIN_REASON_MAX_LEN + 1];
    if (!Admin_ValidateReason(rawReason, cleanReason, sizeof(cleanReason)))
    {
        Hud_Notify(playerid, "error", "Set Level", "Alasan wajib diisi minimal 10 karakter.", 4500);
        return 1;
    }
    if (!Admin_CheckRateLimit(playerid, ADMIN_RL_HEAVY, "setlevel")) return 1;

    Admin_BeginDbRoleVerify(playerid, ACT_CLEAR_WARN_TOOLS, ADMIN_PEND_SETLEVEL,
        targetid, gPlayer[targetid][pCharId], gPlayer[targetid][pUserId], newLvl, cleanReason);
    return 1;
}

public AdminTools_ExecuteChangeNameNow(adminid, targetid, targetUserId, targetCharId, const newName[], const reason[])
{
    if (!IsPlayerConnected(adminid) || !IsPlayerConnected(targetid)
        || gPlayer[targetid][pUserId] != targetUserId || gPlayer[targetid][pCharId] != targetCharId)
    {
        return 0;
    }
    if (!Admin_CanActOn(adminid, targetid, true))
    {
        Admin_LogHierarchyDenied(adminid, targetid, "achangename");
        Hud_Notify(adminid, "error", "Ganti Nama", "Tidak dapat mengubah nama admin setara/lebih tinggi.", 4500);
        return 0;
    }
    if (!Db_IsConnected()) return 0;

    new query[256];
    mysql_format(gDbHandle, query, sizeof(query),
        "SELECT id FROM characters WHERE name = '%e' LIMIT 1", newName);
    mysql_tquery(gDbHandle, query, "OnAdminChangeNameChecked", "iiiiss",
        adminid, gAdminState[adminid][asSessionSeq], targetid, targetCharId, newName, reason);
    return 1;
}

public OnAdminChangeNameChecked(adminid, adminSeq, targetid, targetCharId, const newName[], const reason[])
{
    if (!IsPlayerConnected(adminid) || gAdminState[adminid][asSessionSeq] != adminSeq) return 1;
    if (!IsPlayerConnected(targetid) || gPlayer[targetid][pCharId] != targetCharId)
    {
        Hud_Notify(adminid, "error", "Ganti Nama", "Target sudah keluar/berganti sesi; ganti nama dibatalkan.", 4500);
        return 1;
    }
    if (cache_num_rows() > 0)
    {
        Hud_Notify(adminid, "error", "Ganti Nama", "Nama karakter tersebut sudah digunakan di database.", 4500);
        return 1;
    }

    new oldName[MAX_PLAYER_NAME + 1];
    format(oldName, sizeof(oldName), "%s", gPlayer[targetid][pCharName]);
    format(gPlayer[targetid][pCharName], MAX_PLAYER_NAME + 1, "%s", newName);
    SetPlayerName(targetid, newName);

    new query[320];
    mysql_format(gDbHandle, query, sizeof(query),
        "UPDATE characters SET name = '%e' WHERE id = %d", newName, targetCharId);
    mysql_tquery(gDbHandle, query);

    new summary[224], msg[160];
    format(summary, sizeof(summary), "Ganti nama karakter #%d: %s -> %s | Alasan: %s", targetCharId, oldName, newName, reason);
    Db_AuditLog("admin", "achangename", gPlayer[adminid][pUserId], gPlayer[adminid][pCharId],
        gPlayer[targetid][pUserId], targetCharId, summary);

    format(msg, sizeof(msg), "Nama karakter diubah: %s -> %s.", oldName, newName);
    Hud_Notify(adminid, "success", "Ganti Nama", msg, 4500);
    Hud_Notify(targetid, "info", "Nama Karakter Diubah", msg, 5500);
    return 1;
}

CMD:achangename(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn]) return 1;
    if (!Admin_HasActionPerm(playerid, ACT_CLEAR_WARN_TOOLS))
    {
        Admin_LogAuthDenied(playerid, "cmd:achangename");
        Hud_Notify(playerid, "error", "Ganti Nama", "Perintah /achangename khusus Head Admin (Level 4+).", 4000);
        return 1;
    }

    new targetid, newName[MAX_PLAYER_NAME + 1], rawReason[ADMIN_REASON_MAX_LEN + 1];
    if (sscanf(params, "us[25]s[121]", targetid, newName, rawReason))
    {
        Hud_Notify(playerid, "info", "Penggunaan", "/achangename [id/nama] [Nama_Baru] [alasan min 10 karakter]", 4500);
        return 1;
    }
    if (targetid == INVALID_PLAYER_ID || !IsPlayerConnected(targetid) || !gPlayer[targetid][pLoggedIn])
    {
        Hud_Notify(playerid, "error", "Ganti Nama", "Target tidak ditemukan atau belum masuk kota.", 4000);
        return 1;
    }
    if (!Admin_CanActOn(playerid, targetid, true))
    {
        Admin_LogHierarchyDenied(playerid, targetid, "achangename");
        Hud_Notify(playerid, "error", "Ganti Nama", "Tidak dapat mengubah nama admin setara atau lebih tinggi.", 4500);
        return 1;
    }
    if (!Char_IsValidRpName(newName))
    {
        Hud_Notify(playerid, "error", "Ganti Nama", "Format nama wajib Roleplay 'Nama_Belakang' (5-24 huruf, awalan kapital).", 4500);
        return 1;
    }
    new cleanReason[ADMIN_REASON_MAX_LEN + 1];
    if (!Admin_ValidateReason(rawReason, cleanReason, sizeof(cleanReason)))
    {
        Hud_Notify(playerid, "error", "Ganti Nama", "Alasan wajib diisi minimal 10 karakter.", 4500);
        return 1;
    }
    if (!Admin_CheckRateLimit(playerid, ADMIN_RL_HEAVY, "achangename")) return 1;

    new prompt[192];
    format(prompt, sizeof(prompt), "Ubah nama karakter %s -> %s | Alasan: %s", gPlayer[targetid][pCharName], newName, cleanReason);
    if (!Admin_ConsumeOrArmConfirm(playerid, ADMIN_PEND_CHANGENAME, targetid, gPlayer[targetid][pCharId], gPlayer[targetid][pUserId], 0, cleanReason, prompt))
    {
        return 1;
    }

    Admin_BeginDbRoleVerify(playerid, ACT_CLEAR_WARN_TOOLS, ADMIN_PEND_CHANGENAME,
        targetid, gPlayer[targetid][pCharId], gPlayer[targetid][pUserId], 0, cleanReason, newName);
    return 1;
}

public AdminTools_ExecuteScheduleMtNow(adminid, minutes, const reason[])
{
    if (!IsPlayerConnected(adminid)) return 0;

    new adminName[MAX_PLAYER_NAME + 1];
    Player_GetRpName(adminid, adminName, sizeof(adminName));

    if (minutes <= 0)
    {
        gAdminMtActive = false;
        gAdminMtRemSec = 0;
        new summary[224], notice[192];
        format(summary, sizeof(summary), "Jadwal maintenance dibatalkan oleh %s — Alasan: %s", adminName, reason);
        Db_AuditLog("admin", "schedulemt_cancel", gPlayer[adminid][pUserId], gPlayer[adminid][pCharId], 0, 0, summary);
        format(notice, sizeof(notice), "Jadwal maintenance server dibatalkan oleh %s. (%s)", adminName, reason);
        for (new idx = 0; idx < gConnectedCount; idx++)
        {
            new p = gConnectedPlayers[idx];
            if (IsPlayerConnected(p) && gPlayer[p][pLoggedIn])
            {
                Hud_SendBanner(p, "gold", "MAINTENANCE DIBATALKAN", notice, 6500, true);
            }
        }
        return 1;
    }

    gAdminMtActive = true;
    gAdminMtRemSec = minutes * 60;
    format(gAdminMtReason, sizeof(gAdminMtReason), "%s", reason);
    format(gAdminMtByName, sizeof(gAdminMtByName), "%s", adminName);

    new summary[224], notice[224];
    format(summary, sizeof(summary), "Jadwal maintenance %d menit oleh %s — Alasan: %s", minutes, adminName, reason);
    Db_AuditLog("admin", "schedulemt", gPlayer[adminid][pUserId], gPlayer[adminid][pCharId], 0, 0, summary);

    format(notice, sizeof(notice), "Perawatan server dijadwalkan dalam %d menit oleh %s. Alasan: %s",
        minutes, adminName, reason);
    for (new idx = 0; idx < gConnectedCount; idx++)
    {
        new p = gConnectedPlayers[idx];
        if (IsPlayerConnected(p) && gPlayer[p][pLoggedIn])
        {
            Hud_SendBanner(p, "warning", "JADWAL MAINTENANCE", notice, 8000, true);
        }
    }
    return 1;
}

CMD:schedulemt(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn]) return 1;
    if (!Admin_HasActionPerm(playerid, ACT_CLEAR_WARN_TOOLS))
    {
        Admin_LogAuthDenied(playerid, "cmd:schedulemt");
        Hud_Notify(playerid, "error", "Jadwal Maintenance", "Jadwal maintenance (/schedulemt) khusus Head Admin (Level 4+).", 4000);
        return 1;
    }

    new tok[16], rawReason[ADMIN_REASON_MAX_LEN + 1];
    if (sscanf(params, "s[16]s[121]", tok, rawReason))
    {
        Hud_Notify(playerid, "info", "Penggunaan", "/schedulemt [menit 1-60 | cancel] [alasan min 10 karakter]", 4500);
        return 1;
    }
    new cleanReason[ADMIN_REASON_MAX_LEN + 1];
    if (!Admin_ValidateReason(rawReason, cleanReason, sizeof(cleanReason)))
    {
        Hud_Notify(playerid, "error", "Jadwal Maintenance", "Alasan wajib diisi minimal 10 karakter.", 4500);
        return 1;
    }

    new mins = 0;
    if (!strcmp(tok, "cancel", true))
    {
        if (!gAdminMtActive)
        {
            Hud_Notify(playerid, "info", "Jadwal Maintenance", "Tidak ada jadwal maintenance yang sedang aktif.", 4000);
            return 1;
        }
        mins = 0;
    }
    else
    {
        mins = strval(tok);
        if (mins < 1 || mins > ADMIN_MAX_MT_MINUTES)
        {
            Hud_Notify(playerid, "error", "Jadwal Maintenance", "Durasi countdown maintenance harus 1 hingga 60 menit (atau 'cancel').", 4500);
            return 1;
        }
    }

    if (!Admin_CheckRateLimit(playerid, ADMIN_RL_HEAVY, "schedulemt")) return 1;

    new prompt[192];
    if (mins == 0)
    {
        format(prompt, sizeof(prompt), "Batalkan jadwal maintenance aktif | Alasan: %s", cleanReason);
    }
    else
    {
        format(prompt, sizeof(prompt), "Jadwalkan countdown maintenance %d menit (tanpa gmx) | Alasan: %s", mins, cleanReason);
    }
    if (!Admin_ConsumeOrArmConfirm(playerid, ADMIN_PEND_SCHEDULEMT, INVALID_PLAYER_ID, 0, 0, mins, cleanReason, prompt))
    {
        return 1;
    }

    Admin_BeginDbRoleVerify(playerid, ACT_CLEAR_WARN_TOOLS, ADMIN_PEND_SCHEDULEMT,
        INVALID_PLAYER_ID, 0, 0, mins, cleanReason);
    return 1;
}
alias:schedulemt("smt")

// =========================================================================
// Owner (Lv 5 users.role = 5, re-check DB async, bukan RCON polos):
// /setbankmoney (/setbmoney) & /aresign (/makeadminoff)
// =========================================================================
CMD:setbankmoney(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn]) return 1;
    if (!Admin_HasActionPerm(playerid, ACT_MONEY_ADJUST))
    {
        Admin_LogAuthDenied(playerid, "cmd:setbankmoney");
        Hud_Notify(playerid, "error", "Set Bank Money", "Perintah /setbankmoney khusus Owner terautentikasi (users.role = 5). RCON polos tidak diizinkan.", 4500);
        return 1;
    }

    new targetid, amount, rawReason[ADMIN_REASON_MAX_LEN + 1];
    if (sscanf(params, "uds[121]", targetid, amount, rawReason))
    {
        Hud_Notify(playerid, "info", "Penggunaan", "/setbankmoney [id/nama] [jumlah 0..50000000] [alasan min 10 karakter]", 4500);
        return 1;
    }
    if (targetid == INVALID_PLAYER_ID || !IsPlayerConnected(targetid) || !gPlayer[targetid][pLoggedIn])
    {
        Hud_Notify(playerid, "error", "Set Bank Money", "Target tidak ditemukan atau belum masuk kota.", 4000);
        return 1;
    }
    if (amount < 0 || amount > ADMIN_MAX_SETMONEY_CAP)
    {
        Hud_Notify(playerid, "error", "Set Bank Money", "Batas nominal /setbankmoney per aksi adalah $0 hingga $50.000.000.", 4500);
        return 1;
    }
    new cleanReason[ADMIN_REASON_MAX_LEN + 1];
    if (!Admin_ValidateReason(rawReason, cleanReason, sizeof(cleanReason)))
    {
        Hud_Notify(playerid, "error", "Set Bank Money", "Alasan wajib diisi minimal 10 karakter.", 4500);
        return 1;
    }
    if (!Admin_CheckRateLimit(playerid, ADMIN_RL_HEAVY, "setbankmoney")) return 1;

    new targetName[MAX_PLAYER_NAME + 1], prompt[192];
    Player_GetRpName(targetid, targetName, sizeof(targetName));
    format(prompt, sizeof(prompt), "Set BANK %s menjadi $%d via Econ_AdminSetBank | Alasan: %s", targetName, amount, cleanReason);
    if (!Admin_ConsumeOrArmConfirm(playerid, ADMIN_PEND_SETBANKMONEY, targetid, gPlayer[targetid][pCharId], gPlayer[targetid][pUserId], amount, cleanReason, prompt))
    {
        return 1;
    }

    Admin_BeginDbRoleVerify(playerid, ACT_MONEY_ADJUST, ADMIN_PEND_SETBANKMONEY,
        targetid, gPlayer[targetid][pCharId], gPlayer[targetid][pUserId], amount, cleanReason);
    return 1;
}
alias:setbankmoney("setbmoney")

public AdminTools_ExecuteDemoteOfflineNow(adminid, const username[], const reason[])
{
    if (!IsPlayerConnected(adminid) || !Db_IsConnected()) return 0;

    new query[256];
    mysql_format(gDbHandle, query, sizeof(query),
        "SELECT id, username, role FROM users WHERE username = '%e' LIMIT 1", username);
    mysql_tquery(gDbHandle, query, "OnAdminDemoteOfflineLoaded", "iiss",
        adminid, gAdminState[adminid][asSessionSeq], username, reason);
    return 1;
}

public OnAdminDemoteOfflineLoaded(adminid, seq, const username[], const reason[])
{
    if (!IsPlayerConnected(adminid) || gAdminState[adminid][asSessionSeq] != seq) return 1;
    if (cache_num_rows() <= 0)
    {
        Hud_Notify(adminid, "error", "Demosi Offline", "Akun pengguna tidak ditemukan di database.", 4000);
        return 1;
    }

    new targetUserId = 0, targetRole = 0, dbUsername[32];
    cache_get_value_name_int(0, "id", targetUserId);
    cache_get_value_name_int(0, "role", targetRole);
    cache_get_value_name(0, "username", dbUsername, sizeof(dbUsername));

    if (targetUserId == gPlayer[adminid][pUserId])
    {
        Hud_Notify(adminid, "error", "Demosi Offline", "Anda tidak dapat mendemosi akun Anda sendiri.", 4000);
        return 1;
    }
    if (targetRole <= 0)
    {
        Hud_Notify(adminid, "info", "Demosi Offline", "Akun tersebut sudah berstatus Pemain (Level 0).", 4000);
        return 1;
    }
    if (targetRole >= ADMIN_MAX_LEVEL)
    {
        Admin_LogAuthDenied(adminid, "demote_offline_owner");
        Hud_Notify(adminid, "error", "Demosi Offline", "Tidak dapat mendemosi akun Owner (Level 5) dari dalam game.", 4500);
        return 1;
    }

    new query[256];
    mysql_format(gDbHandle, query, sizeof(query),
        "UPDATE users SET role = 0, admin_hidden = 0 WHERE id = %d", targetUserId);
    mysql_tquery(gDbHandle, query);

    // Jika akun kebetulan sedang online, sinkronkan & tutup panel otomatis
    for (new idx = 0; idx < gConnectedCount; idx++)
    {
        new p = gConnectedPlayers[idx];
        if (IsPlayerConnected(p) && gPlayer[p][pUserId] == targetUserId)
        {
            new oldLvl = gPlayer[p][pAdminLevel];
            gPlayer[p][pAdminLevel] = 0;
            gPlayer[p][pAdminHidden] = false;
            Admin_OnLevelChanged(p, oldLvl, 0);
        }
    }

    new adminName[MAX_PLAYER_NAME + 1], summary[224], msg[160];
    Player_GetRpName(adminid, adminName, sizeof(adminName));
    format(summary, sizeof(summary), "Demosi offline akun %s (ID:%d, Lv %d -> 0) oleh %s — Alasan: %s",
        dbUsername, targetUserId, targetRole, adminName, reason);
    Db_AuditLog("admin", "demote_offline", gPlayer[adminid][pUserId], gPlayer[adminid][pCharId],
        targetUserId, 0, summary);

    format(msg, sizeof(msg), "Akun %s (sebelumnya Lv %d) berhasil didemosi ke Level 0 (Pemain).",
        dbUsername, targetRole);
    Hud_Notify(adminid, "success", "Demosi Offline", msg, 4500);
    return 1;
}

CMD:aresign(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn]) return 1;
    if (!Admin_HasActionPerm(playerid, ACT_SET_ADMIN))
    {
        Admin_LogAuthDenied(playerid, "cmd:aresign");
        Hud_Notify(playerid, "error", "Demosi Offline", "Demosi admin offline (/aresign) khusus Owner terautentikasi (users.role = 5).", 4500);
        return 1;
    }

    new username[32], rawReason[ADMIN_REASON_MAX_LEN + 1];
    if (sscanf(params, "s[32]s[121]", username, rawReason))
    {
        Hud_Notify(playerid, "info", "Penggunaan", "/aresign [username_akun] [alasan min 10 karakter]", 4500);
        return 1;
    }
    new cleanReason[ADMIN_REASON_MAX_LEN + 1];
    if (!Admin_ValidateReason(rawReason, cleanReason, sizeof(cleanReason)))
    {
        Hud_Notify(playerid, "error", "Demosi Offline", "Alasan wajib diisi minimal 10 karakter.", 4500);
        return 1;
    }
    if (!Admin_CheckRateLimit(playerid, ADMIN_RL_HEAVY, "aresign")) return 1;

    new prompt[192];
    format(prompt, sizeof(prompt), "Demosi OFFLINE akun '%s' ke Level 0 | Alasan: %s", username, cleanReason);
    if (!Admin_ConsumeOrArmConfirm(playerid, ADMIN_PEND_DEMOTE_OFF, INVALID_PLAYER_ID, 0, 0, 0, cleanReason, prompt))
    {
        return 1;
    }

    Admin_BeginDbRoleVerify(playerid, ACT_SET_ADMIN, ADMIN_PEND_DEMOTE_OFF,
        INVALID_PLAYER_ID, 0, 0, 0, cleanReason, username);
    return 1;
}
alias:aresign("makeadminoff")

// =========================================================================
// Izin Slot Karakter Tambahan (Poin #8 — Head Admin Lv 4+ + re-check DB)
// =========================================================================
public AdminTools_ExecuteSetCharSlotNow(adminid, targetid, targetUserId, targetCharId, newSlots, const reason[])
{
    if (!IsPlayerConnected(adminid) || !IsPlayerConnected(targetid)
        || gPlayer[targetid][pUserId] != targetUserId || gPlayer[targetid][pCharId] != targetCharId)
    {
        return 0;
    }
    new oldSlots = gPlayer[targetid][pMaxChars];
    gPlayer[targetid][pMaxChars] = newSlots;

    if (Db_IsConnected())
    {
        new query[160];
        mysql_format(gDbHandle, query, sizeof(query),
            "UPDATE users SET max_chars = %d WHERE id = %d", newSlots, targetUserId);
        mysql_tquery(gDbHandle, query);
    }

    new targetName[MAX_PLAYER_NAME + 1], summary[224], msg[160];
    Player_GetRpName(targetid, targetName, sizeof(targetName));
    format(summary, sizeof(summary), "Set slot karakter %s (%s): %d -> %d | Alasan: %s",
        targetName, gPlayer[targetid][pAccountName], oldSlots, newSlots, reason);
    Db_AuditLog("admin", "setcharslot", gPlayer[adminid][pUserId], gPlayer[adminid][pCharId],
        targetUserId, targetCharId, summary);

    format(msg, sizeof(msg), "Slot karakter %s diperbarui menjadi %d slot.", targetName, newSlots);
    Hud_Notify(adminid, "success", "Slot Karakter", msg, 4500);
    format(msg, sizeof(msg), "Batas slot karakter akun Anda kini diatur menjadi %d slot.", newSlots);
    Hud_Notify(targetid, "info", "Slot Karakter", msg, 5500);
    return 1;
}

CMD:setcharslot(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn]) return 1;
    if (!Admin_HasActionPerm(playerid, ACT_CLEAR_WARN_TOOLS))
    {
        Admin_LogAuthDenied(playerid, "cmd:setcharslot");
        Hud_Notify(playerid, "error", "Akses Ditolak", "Perintah /setcharslot khusus Head Admin (Level 4+).", 4000);
        return 1;
    }

    new targetid, slots, rawReason[ADMIN_REASON_MAX_LEN + 1];
    if (sscanf(params, "uds[121]", targetid, slots, rawReason))
    {
        Hud_Notify(playerid, "info", "Penggunaan", "/setcharslot [id/nama] [1-3] [alasan min 10 karakter]", 4500);
        return 1;
    }
    if (targetid == INVALID_PLAYER_ID || !IsPlayerConnected(targetid) || !gPlayer[targetid][pLoggedIn])
    {
        Hud_Notify(playerid, "error", "Slot Karakter", "Target tidak ditemukan atau belum masuk kota.", 4000);
        return 1;
    }
    if (slots < 1 || slots > MAX_CHARS_PER_ACCOUNT)
    {
        Hud_Notify(playerid, "error", "Slot Karakter", "Jumlah slot karakter harus 1 hingga 3.", 4000);
        return 1;
    }
    new cleanReason[ADMIN_REASON_MAX_LEN + 1];
    if (!Admin_ValidateReason(rawReason, cleanReason, sizeof(cleanReason)))
    {
        Hud_Notify(playerid, "error", "Slot Karakter", "Alasan wajib diisi minimal 10 karakter.", 4000);
        return 1;
    }
    if (!Admin_CheckRateLimit(playerid, ADMIN_RL_HEAVY, "setcharslot")) return 1;

    Admin_BeginDbRoleVerify(playerid, ACT_CLEAR_WARN_TOOLS, ADMIN_PEND_SETCHARSLOT,
        targetid, gPlayer[targetid][pCharId], gPlayer[targetid][pUserId], slots, cleanReason);
    return 1;
}
