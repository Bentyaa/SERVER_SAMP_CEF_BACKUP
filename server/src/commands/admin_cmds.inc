#if defined _SRC_COMMANDS_ADMIN_CMDS_INC
    #endinput
#endif
#define _SRC_COMMANDS_ADMIN_CMDS_INC

// Perintah Admin Inti & Moderasi (Fase M1)

stock static bool:Admin_HasLevel(playerid, minLevel)
{
    if (IsPlayerAdmin(playerid))
    {
        return true;
    }
    return (gPlayer[playerid][pAdminLevel] >= minLevel);
}

forward OnDelayedKick(playerid);
public OnDelayedKick(playerid)
{
    if (IsPlayerConnected(playerid))
    {
        Kick(playerid);
    }
    return 1;
}

stock static Admin_ScheduleKick(playerid)
{
    SetTimerEx("OnDelayedKick", 350, false, "i", playerid);
}

CMD:ahelp(playerid, const params[])
{
    #pragma unused params
    if (!Admin_HasLevel(playerid, 1))
    {
        SendClientMessage(playerid, COLOR_ERROR, "Anda tidak memiliki akses admin.");
        return 1;
    }
    SendClientMessage(playerid, COLOR_ADMIN, "=== Daftar Perintah Admin (M1) ===");
    SendClientMessage(playerid, COLOR_INFO, "[Lv 1+] /kick, /goto, /gethere, /revive");
    SendClientMessage(playerid, COLOR_INFO, "[Lv 2+] /ban, /sethp, /setneeds, /beriitem");
    SendClientMessage(playerid, COLOR_INFO, "[Lv 3+] /setmoney, /givemoney");
    SendClientMessage(playerid, COLOR_INFO, "[Lv 5 / RCON] /makeadmin");
    return 1;
}

CMD:makeadmin(playerid, const params[])
{
    if (!Admin_HasLevel(playerid, 5))
    {
        SendClientMessage(playerid, COLOR_ERROR, "Perintah ini khusus Owner (level 5) atau RCON admin.");
        return 1;
    }

    new targetid, level;
    if (sscanf(params, "ui", targetid, level))
    {
        SendClientMessage(playerid, COLOR_INFO, "Penggunaan: /makeadmin [id/nama] [level 0-5]");
        return 1;
    }
    if (targetid == INVALID_PLAYER_ID || !IsPlayerConnected(targetid) || !gPlayer[targetid][pAccountAuthed])
    {
        SendClientMessage(playerid, COLOR_ERROR, "Target belum terhubung atau belum masuk dengan akun database.");
        return 1;
    }
    if (level < 0 || level > 5)
    {
        SendClientMessage(playerid, COLOR_ERROR, "Level admin harus antara 0 hingga 5.");
        return 1;
    }

    gPlayer[targetid][pAdminLevel] = level;

    if (Db_IsConnected() && gPlayer[targetid][pUserId] > 0)
    {
        new query[128];
        mysql_format(gDbHandle, query, sizeof(query), "UPDATE users SET role=%d WHERE id=%d", level, gPlayer[targetid][pUserId]);
        mysql_tquery(gDbHandle, query);
    }

    new summary[128], msg[128];
    format(summary, sizeof(summary), "Mengubah role admin '%s' menjadi level %d", gPlayer[targetid][pAccountName], level);
    Db_AuditLog("admin", "makeadmin", gPlayer[playerid][pUserId], gPlayer[playerid][pCharId], gPlayer[targetid][pUserId], gPlayer[targetid][pCharId], summary);

    format(msg, sizeof(msg), "[ADMIN] Role admin akun %s diubah menjadi level %d.", gPlayer[targetid][pAccountName], level);
    SendClientMessage(playerid, COLOR_SUCCESS, msg);
    format(msg, sizeof(msg), "[ADMIN] Level admin Anda telah diubah menjadi %d.", level);
    SendClientMessage(targetid, COLOR_ADMIN, msg);
    return 1;
}

CMD:kick(playerid, const params[])
{
    if (!Admin_HasLevel(playerid, 1))
    {
        SendClientMessage(playerid, COLOR_ERROR, "Anda tidak memiliki izin (min. Admin level 1).");
        return 1;
    }

    new targetid, reason[96];
    if (sscanf(params, "us[96]", targetid, reason))
    {
        SendClientMessage(playerid, COLOR_INFO, "Penggunaan: /kick [id/nama] [alasan]");
        return 1;
    }
    if (targetid == INVALID_PLAYER_ID || !IsPlayerConnected(targetid))
    {
        SendClientMessage(playerid, COLOR_ERROR, "Pemain tujuan tidak ditemukan.");
        return 1;
    }

    new adminName[MAX_PLAYER_NAME + 1], targetName[MAX_PLAYER_NAME + 1];
    Player_GetRpName(playerid, adminName, sizeof(adminName));
    Player_GetRpName(targetid, targetName, sizeof(targetName));

    new summary[160], notice[144];
    format(summary, sizeof(summary), "Kick %s (%s): %s", targetName, gPlayer[targetid][pAccountName], reason);
    Db_AuditLog("admin", "kick", gPlayer[playerid][pUserId], gPlayer[playerid][pCharId], gPlayer[targetid][pUserId], gPlayer[targetid][pCharId], summary);

    format(notice, sizeof(notice), "[ADMIN] %s mengeluarkan %s dari server. Alasan: %s", adminName, targetName, reason);
    SendClientMessageToAll(COLOR_ADMIN, notice);
    Admin_ScheduleKick(targetid);
    return 1;
}

CMD:ban(playerid, const params[])
{
    if (!Admin_HasLevel(playerid, 2))
    {
        SendClientMessage(playerid, COLOR_ERROR, "Anda tidak memiliki izin (min. Admin level 2).");
        return 1;
    }

    new targetid, days, reason[96];
    if (sscanf(params, "uis[96]", targetid, days, reason))
    {
        SendClientMessage(playerid, COLOR_INFO, "Penggunaan: /ban [id/nama] [hari (0=permanen)] [alasan]");
        return 1;
    }
    if (targetid == INVALID_PLAYER_ID || !IsPlayerConnected(targetid))
    {
        SendClientMessage(playerid, COLOR_ERROR, "Pemain tujuan tidak ditemukan.");
        return 1;
    }
    if (days < 0 || days > 3650)
    {
        SendClientMessage(playerid, COLOR_ERROR, "Durasi hari harus 0 (permanen) hingga 3650.");
        return 1;
    }

    new adminName[MAX_PLAYER_NAME + 1], targetName[MAX_PLAYER_NAME + 1], ip[45];
    Player_GetRpName(playerid, adminName, sizeof(adminName));
    Player_GetRpName(targetid, targetName, sizeof(targetName));
    GetPlayerIp(targetid, ip, sizeof(ip));

    if (Db_IsConnected())
    {
        new query[512];
        new targetUserStr[16], adminUserStr[16], expExpr[48];
        if (gPlayer[targetid][pUserId] > 0) format(targetUserStr, sizeof(targetUserStr), "%d", gPlayer[targetid][pUserId]); else format(targetUserStr, sizeof(targetUserStr), "NULL");
        if (gPlayer[playerid][pUserId] > 0) format(adminUserStr, sizeof(adminUserStr), "%d", gPlayer[playerid][pUserId]); else format(adminUserStr, sizeof(adminUserStr), "NULL");

        if (days > 0) format(expExpr, sizeof(expExpr), "DATE_ADD(NOW(), INTERVAL %d DAY)", days);
        else format(expExpr, sizeof(expExpr), "NULL");

        new uname[MAX_PLAYER_NAME + 1];
        if (gPlayer[targetid][pAccountName][0] != '\0') format(uname, sizeof(uname), "%s", gPlayer[targetid][pAccountName]);
        else GetPlayerName(targetid, uname, sizeof(uname));

        mysql_format(
            gDbHandle, query, sizeof(query),
            "INSERT INTO bans (user_id, username, ip, admin_user_id, admin_name, reason, expires_at, active) VALUES (%s, '%e', '%e', %s, '%e', '%e', %s, 1)",
            targetUserStr, uname, ip, adminUserStr, adminName, reason, expExpr
        );
        mysql_tquery(gDbHandle, query);
    }

    new summary[180], notice[144];
    format(summary, sizeof(summary), "Ban %s (%d hari): %s", targetName, days, reason);
    Db_AuditLog("admin", "ban", gPlayer[playerid][pUserId], gPlayer[playerid][pCharId], gPlayer[targetid][pUserId], gPlayer[targetid][pCharId], summary);

    if (days > 0)
    {
        format(notice, sizeof(notice), "[ADMIN] %s memblokir %s selama %d hari. Alasan: %s", adminName, targetName, days, reason);
    }
    else
    {
        format(notice, sizeof(notice), "[ADMIN] %s memblokir %s secara permanen. Alasan: %s", adminName, targetName, reason);
    }
    SendClientMessageToAll(COLOR_ADMIN, notice);
    Admin_ScheduleKick(targetid);
    return 1;
}

CMD:goto(playerid, const params[])
{
    if (!Admin_HasLevel(playerid, 1))
    {
        SendClientMessage(playerid, COLOR_ERROR, "Anda tidak memiliki izin (min. Admin level 1).");
        return 1;
    }

    new targetid;
    if (sscanf(params, "u", targetid))
    {
        SendClientMessage(playerid, COLOR_INFO, "Penggunaan: /goto [id/nama]");
        return 1;
    }
    if (targetid == INVALID_PLAYER_ID || !IsPlayerConnected(targetid) || !gPlayer[targetid][pLoggedIn])
    {
        SendClientMessage(playerid, COLOR_ERROR, "Target tidak ditemukan atau belum masuk kota.");
        return 1;
    }

    new Float:x, Float:y, Float:z;
    GetPlayerPos(targetid, x, y, z);
    SetPlayerInterior(playerid, GetPlayerInterior(targetid));
    SetPlayerVirtualWorld(playerid, GetPlayerVirtualWorld(targetid));
    SetPlayerPos(playerid, x + 1.5, y, z + 0.5);

    new msg[96], targetName[MAX_PLAYER_NAME + 1];
    Player_GetRpName(targetid, targetName, sizeof(targetName));
    format(msg, sizeof(msg), "[ADMIN] Anda berpindah ke lokasi %s (%d).", targetName, targetid);
    SendClientMessage(playerid, COLOR_SUCCESS, msg);
    return 1;
}

CMD:gethere(playerid, const params[])
{
    if (!Admin_HasLevel(playerid, 1))
    {
        SendClientMessage(playerid, COLOR_ERROR, "Anda tidak memiliki izin (min. Admin level 1).");
        return 1;
    }

    new targetid;
    if (sscanf(params, "u", targetid))
    {
        SendClientMessage(playerid, COLOR_INFO, "Penggunaan: /gethere [id/nama]");
        return 1;
    }
    if (targetid == INVALID_PLAYER_ID || !IsPlayerConnected(targetid) || !gPlayer[targetid][pLoggedIn])
    {
        SendClientMessage(playerid, COLOR_ERROR, "Target tidak ditemukan atau belum masuk kota.");
        return 1;
    }

    new Float:x, Float:y, Float:z;
    GetPlayerPos(playerid, x, y, z);
    SetPlayerInterior(targetid, GetPlayerInterior(playerid));
    SetPlayerVirtualWorld(targetid, GetPlayerVirtualWorld(playerid));
    SetPlayerPos(targetid, x + 1.5, y, z + 0.5);

    new msg[96], targetName[MAX_PLAYER_NAME + 1];
    Player_GetRpName(targetid, targetName, sizeof(targetName));
    format(msg, sizeof(msg), "[ADMIN] Memindahkan %s (%d) ke posisi Anda.", targetName, targetid);
    SendClientMessage(playerid, COLOR_SUCCESS, msg);
    SendClientMessage(targetid, COLOR_INFO, "[ADMIN] Anda dipindahkan oleh admin.");
    return 1;
}

CMD:setmoney(playerid, const params[])
{
    if (!Admin_HasLevel(playerid, 3))
    {
        SendClientMessage(playerid, COLOR_ERROR, "Anda tidak memiliki izin (min. Admin level 3).");
        return 1;
    }

    new targetid, amount;
    if (sscanf(params, "ui", targetid, amount))
    {
        SendClientMessage(playerid, COLOR_INFO, "Penggunaan: /setmoney [id/nama] [jumlah]");
        return 1;
    }
    if (targetid == INVALID_PLAYER_ID || !IsPlayerConnected(targetid) || !gPlayer[targetid][pLoggedIn])
    {
        SendClientMessage(playerid, COLOR_ERROR, "Target tidak ditemukan atau belum masuk kota.");
        return 1;
    }
    if (amount < 0 || amount > 100000000)
    {
        SendClientMessage(playerid, COLOR_ERROR, "Jumlah uang harus antara 0 hingga 100.000.000.");
        return 1;
    }

    gPlayer[targetid][pCash] = amount;
    Player_ApplyMoney(targetid);
    Hud_SyncPlayer(targetid, false);
    Player_Save(targetid);

    new summary[128], msg[128], targetName[MAX_PLAYER_NAME + 1];
    Player_GetRpName(targetid, targetName, sizeof(targetName));
    format(summary, sizeof(summary), "Set uang tunai %s menjadi $%d", targetName, amount);
    Db_AuditLog("admin", "setmoney", gPlayer[playerid][pUserId], gPlayer[playerid][pCharId], gPlayer[targetid][pUserId], gPlayer[targetid][pCharId], summary);

    format(msg, sizeof(msg), "[ADMIN] Uang tunai %s diatur menjadi $%d.", targetName, amount);
    SendClientMessage(playerid, COLOR_SUCCESS, msg);
    return 1;
}

CMD:givemoney(playerid, const params[])
{
    if (!Admin_HasLevel(playerid, 3))
    {
        SendClientMessage(playerid, COLOR_ERROR, "Anda tidak memiliki izin (min. Admin level 3).");
        return 1;
    }

    new targetid, delta;
    if (sscanf(params, "ui", targetid, delta))
    {
        SendClientMessage(playerid, COLOR_INFO, "Penggunaan: /givemoney [id/nama] [jumlah]");
        return 1;
    }
    if (targetid == INVALID_PLAYER_ID || !IsPlayerConnected(targetid) || !gPlayer[targetid][pLoggedIn])
    {
        SendClientMessage(playerid, COLOR_ERROR, "Target tidak ditemukan atau belum masuk kota.");
        return 1;
    }
    if (delta == 0 || delta < -50000000 || delta > 50000000)
    {
        SendClientMessage(playerid, COLOR_ERROR, "Jumlah perubahan uang tidak valid.");
        return 1;
    }

    gPlayer[targetid][pCash] += delta;
    if (gPlayer[targetid][pCash] < 0) gPlayer[targetid][pCash] = 0;
    Player_ApplyMoney(targetid);
    Hud_SyncPlayer(targetid, false);
    Player_Save(targetid);

    new summary[128], msg[128], targetName[MAX_PLAYER_NAME + 1];
    Player_GetRpName(targetid, targetName, sizeof(targetName));
    format(summary, sizeof(summary), "Give uang tunai %s sebesar %d (total $%d)", targetName, delta, gPlayer[targetid][pCash]);
    Db_AuditLog("admin", "givemoney", gPlayer[playerid][pUserId], gPlayer[playerid][pCharId], gPlayer[targetid][pUserId], gPlayer[targetid][pCharId], summary);

    format(msg, sizeof(msg), "[ADMIN] Uang tunai %s berubah %+d (sekarang $%d).", targetName, delta, gPlayer[targetid][pCash]);
    SendClientMessage(playerid, COLOR_SUCCESS, msg);
    return 1;
}

CMD:sethp(playerid, const params[])
{
    if (!Admin_HasLevel(playerid, 2))
    {
        SendClientMessage(playerid, COLOR_ERROR, "Anda tidak memiliki izin (min. Admin level 2).");
        return 1;
    }

    new targetid, Float:hp;
    if (sscanf(params, "uf", targetid, hp))
    {
        SendClientMessage(playerid, COLOR_INFO, "Penggunaan: /sethp [id/nama] [1-100]");
        return 1;
    }
    if (targetid == INVALID_PLAYER_ID || !IsPlayerConnected(targetid) || !gPlayer[targetid][pLoggedIn])
    {
        SendClientMessage(playerid, COLOR_ERROR, "Target tidak ditemukan atau belum masuk kota.");
        return 1;
    }
    if (hp < 1.0) hp = 1.0;
    if (hp > 100.0) hp = 100.0;

    if (hp >= 20.0 && gPlayer[targetid][pKnockedDown])
    {
        Needs_SetKnockdown(targetid, false);
    }
    SetPlayerHealth(targetid, hp);
    Hud_SyncPlayer(targetid, false);

    new summary[128], msg[128], targetName[MAX_PLAYER_NAME + 1];
    Player_GetRpName(targetid, targetName, sizeof(targetName));
    format(summary, sizeof(summary), "Set HP %s menjadi %.1f", targetName, hp);
    Db_AuditLog("admin", "sethp", gPlayer[playerid][pUserId], gPlayer[playerid][pCharId], gPlayer[targetid][pUserId], gPlayer[targetid][pCharId], summary);

    format(msg, sizeof(msg), "[ADMIN] HP %s diatur menjadi %.1f.", targetName, hp);
    SendClientMessage(playerid, COLOR_SUCCESS, msg);
    return 1;
}

CMD:revive(playerid, const params[])
{
    if (!Admin_HasLevel(playerid, 1))
    {
        SendClientMessage(playerid, COLOR_ERROR, "Anda tidak memiliki izin (min. Admin level 1).");
        return 1;
    }

    new targetid;
    if (sscanf(params, "u", targetid))
    {
        targetid = playerid;
    }
    if (targetid == INVALID_PLAYER_ID || !IsPlayerConnected(targetid) || !gPlayer[targetid][pLoggedIn])
    {
        SendClientMessage(playerid, COLOR_ERROR, "Target tidak ditemukan atau belum masuk kota.");
        return 1;
    }

    Needs_SetKnockdown(targetid, false);
    SetPlayerHealth(targetid, 100.0);
    gPlayer[targetid][pHunger] = 100;
    gPlayer[targetid][pThirst] = 100;
    gPlayer[targetid][pStress] = 0;
    Hud_SyncPlayer(targetid, true);

    SendClientMessage(playerid, COLOR_SUCCESS, "[ADMIN] Target berhasil dipulihkan sepenuhnya.");
    SendClientMessage(targetid, COLOR_SUCCESS, "[ADMIN] Kondisi kesehatan Anda telah dipulihkan oleh admin.");
    return 1;
}

CMD:setneeds(playerid, const params[])
{
    if (!Admin_HasLevel(playerid, 2))
    {
        SendClientMessage(playerid, COLOR_ERROR, "Anda tidak memiliki izin (min. Admin level 2).");
        return 1;
    }

    new targetid, hunger, thirst, stress;
    if (sscanf(params, "uiii", targetid, hunger, thirst, stress))
    {
        SendClientMessage(playerid, COLOR_INFO, "Penggunaan: /setneeds [id/nama] [lapar 0-100] [haus 0-100] [stres 0-100]");
        return 1;
    }
    if (targetid == INVALID_PLAYER_ID || !IsPlayerConnected(targetid) || !gPlayer[targetid][pLoggedIn])
    {
        SendClientMessage(playerid, COLOR_ERROR, "Target tidak ditemukan atau belum masuk kota.");
        return 1;
    }

    if (hunger < 0) hunger = 0; else if (hunger > 100) hunger = 100;
    if (thirst < 0) thirst = 0; else if (thirst > 100) thirst = 100;
    if (stress < 0) stress = 0; else if (stress > 100) stress = 100;

    gPlayer[targetid][pHunger] = hunger;
    gPlayer[targetid][pThirst] = thirst;
    gPlayer[targetid][pStress] = stress;
    Hud_SyncPlayer(targetid, true);

    SendClientMessage(playerid, COLOR_SUCCESS, "[ADMIN] Status lapar/haus/stres target diperbarui.");
    return 1;
}
