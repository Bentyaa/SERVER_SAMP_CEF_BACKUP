#if defined _SRC_COMMANDS_RP_CHAT_INC
    #endinput
#endif
#define _SRC_COMMANDS_RP_CHAT_INC

// Sistem Chat Roleplay & Komunikasi Inti (Fase M1)

stock RpChat_SendProximity(playerid, Float:radius, color, const message[])
{
    new Float:px, Float:py, Float:pz;
    GetPlayerPos(playerid, px, py, pz);
    new interior = GetPlayerInterior(playerid);
    new vw = GetPlayerVirtualWorld(playerid);

    for (new idx = 0; idx < gConnectedCount; idx++)
    {
        new i = gConnectedPlayers[idx];
        if (!IsPlayerConnected(i) || !gPlayer[i][pLoggedIn])
        {
            continue;
        }
        if (GetPlayerInterior(i) != interior || GetPlayerVirtualWorld(i) != vw)
        {
            continue;
        }
        if (IsPlayerInRangeOfPoint(i, radius, px, py, pz))
        {
            SendClientMessage(i, color, message);
        }
    }
}

static stock bool:RpChat_BlockIfMuted(playerid)
{
    if (gAdminState[playerid][asMuted] && gAdminState[playerid][asMuteRemSec] > 0)
    {
        new rem = gAdminState[playerid][asMuteRemSec];
        new mins = rem / 60;
        new secs = rem % 60;
        new msg[192];
        if (gAdminState[playerid][asMuteReason][0] != '\0')
        {
            format(msg, sizeof(msg), "Anda sedang dibisukan (sisa %d menit %d detik). Alasan: %s",
                mins, secs, gAdminState[playerid][asMuteReason]);
        }
        else
        {
            format(msg, sizeof(msg), "Anda sedang dibisukan (sisa %d menit %d detik). Alasan: Pelanggaran chat",
                mins, secs);
        }
        Hud_Notify(playerid, "error", "Chat Dibisukan", msg, 4500);
        return true;
    }
    return false;
}

stock RpChat_HandlePlayerText(playerid, const text[])
{
    if (!gPlayer[playerid][pLoggedIn])
    {
        Hud_Notify(playerid, "error", "Chat", "Anda harus memilih karakter sebelum berbicara.", 3500);
        return 0;
    }
    if (RpChat_BlockIfMuted(playerid))
    {
        return 0;
    }

    if (gPlayer[playerid][pKnockedDown])
    {
        Hud_Notify(playerid, "warning", "Kondisi Pingsan", "Anda sedang pingsan dan tidak dapat berbicara keras (gunakan /do atau /b).", 4000);
        return 0;
    }

    new rpName[MAX_PLAYER_NAME + 1];
    new out[144];
    Player_GetRpName(playerid, rpName, sizeof(rpName));
    format(out, sizeof(out), "%s berkata: %s", rpName, text);
    RpChat_SendProximity(playerid, 20.0, COLOR_CHAT_IC, out);
    return 0;
}

CMD:me(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn])
    {
        Hud_Notify(playerid, "error", "Chat", "Anda harus masuk ke kota terlebih dahulu.", 3500);
        return 1;
    }
    if (RpChat_BlockIfMuted(playerid)) return 1;
    if (params[0] == '\0')
    {
        Hud_Notify(playerid, "info", "Penggunaan", "/me [aksi roleplay]", 3500);
        return 1;
    }

    new rpName[MAX_PLAYER_NAME + 1];
    new out[144];
    Player_GetRpName(playerid, rpName, sizeof(rpName));
    format(out, sizeof(out), "* %s %s", rpName, params);
    RpChat_SendProximity(playerid, 20.0, COLOR_RP_ACTION, out);
    return 1;
}

CMD:do(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn])
    {
        Hud_Notify(playerid, "error", "Chat", "Anda harus masuk ke kota terlebih dahulu.", 3500);
        return 1;
    }
    if (RpChat_BlockIfMuted(playerid)) return 1;
    if (params[0] == '\0')
    {
        Hud_Notify(playerid, "info", "Penggunaan", "/do [deskripsi situasi]", 3500);
        return 1;
    }

    new rpName[MAX_PLAYER_NAME + 1];
    new out[144];
    Player_GetRpName(playerid, rpName, sizeof(rpName));
    format(out, sizeof(out), "* %s (( %s ))", params, rpName);
    RpChat_SendProximity(playerid, 20.0, COLOR_RP_ACTION, out);
    return 1;
}

CMD:b(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn])
    {
        Hud_Notify(playerid, "error", "Chat", "Anda harus masuk ke kota terlebih dahulu.", 3500);
        return 1;
    }
    if (RpChat_BlockIfMuted(playerid)) return 1;
    if (params[0] == '\0')
    {
        Hud_Notify(playerid, "info", "Penggunaan", "/b [pesan OOC lokal]", 3500);
        return 1;
    }

    new rpName[MAX_PLAYER_NAME + 1];
    new out[144];
    Player_GetRpName(playerid, rpName, sizeof(rpName));
    format(out, sizeof(out), "(( [OOC] %s (%d): %s ))", rpName, playerid, params);
    RpChat_SendProximity(playerid, 20.0, COLOR_OOC_LOCAL, out);
    return 1;
}

CMD:o(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn])
    {
        Hud_Notify(playerid, "error", "Chat", "Anda harus masuk ke kota terlebih dahulu.", 3500);
        return 1;
    }
    if (RpChat_BlockIfMuted(playerid)) return 1;
    if (gAdminOocDisabled && Admin_GetLevel(playerid) < 1)
    {
        Hud_Notify(playerid, "warning", "Global OOC", "Chat Global OOC (/o) sedang dinonaktifkan sementara oleh admin.", 4000);
        return 1;
    }
    if (params[0] == '\0')
    {
        Hud_Notify(playerid, "info", "Penggunaan", "/o [pesan OOC global]", 3500);
        return 1;
    }

    new now = GetTickCount();
    if (gPlayer[playerid][pAdminLevel] == 0 && (now - gPlayer[playerid][pLastOocTick]) < 5000)
    {
        Hud_Notify(playerid, "warning", "Cooldown OOC", "Tunggu 5 detik sebelum mengirim chat /o lagi.", 3500);
        return 1;
    }
    gPlayer[playerid][pLastOocTick] = now;

    new rpName[MAX_PLAYER_NAME + 1];
    new out[144];
    Player_GetRpName(playerid, rpName, sizeof(rpName));
    format(out, sizeof(out), "(( [Global OOC] %s (%d): %s ))", rpName, playerid, params);

    for (new idx = 0; idx < gConnectedCount; idx++)
    {
        new i = gConnectedPlayers[idx];
        if (IsPlayerConnected(i) && gPlayer[i][pLoggedIn])
        {
            SendClientMessage(i, COLOR_OOC_GLOBAL, out);
        }
    }
    return 1;
}

CMD:pm(playerid, const params[])
{
    if (!gPlayer[playerid][pLoggedIn])
    {
        Hud_Notify(playerid, "error", "PM", "Anda harus masuk ke kota terlebih dahulu.", 3500);
        return 1;
    }
    if (RpChat_BlockIfMuted(playerid)) return 1;

    new targetid, msg[112];
    if (sscanf(params, "us[112]", targetid, msg))
    {
        Hud_Notify(playerid, "info", "Penggunaan", "/pm [id/nama] [pesan]", 3500);
        return 1;
    }
    if (targetid == INVALID_PLAYER_ID || !IsPlayerConnected(targetid) || !gPlayer[targetid][pLoggedIn])
    {
        Hud_Notify(playerid, "error", "PM", "Pemain tujuan tidak ditemukan atau belum masuk ke kota.", 3500);
        return 1;
    }
    if (targetid == playerid)
    {
        Hud_Notify(playerid, "warning", "PM", "Anda tidak dapat mengirim PM ke diri sendiri.", 3500);
        return 1;
    }

    new senderName[MAX_PLAYER_NAME + 1], targetName[MAX_PLAYER_NAME + 1];
    new outToTarget[144], outToSender[144];
    Player_GetRpName(playerid, senderName, sizeof(senderName));
    Player_GetRpName(targetid, targetName, sizeof(targetName));

    format(outToTarget, sizeof(outToTarget), "[PM dari %s (%d)]: %s", senderName, playerid, msg);
    format(outToSender, sizeof(outToSender), "[PM ke %s (%d)]: %s", targetName, targetid, msg);

    SendClientMessage(targetid, COLOR_PM, outToTarget);
    SendClientMessage(playerid, COLOR_PM, outToSender);
    return 1;
}

CMD:stats(playerid, const params[])
{
    #pragma unused params
    if (!gPlayer[playerid][pLoggedIn])
    {
        Hud_Notify(playerid, "error", "Statistik", "Anda harus masuk ke kota terlebih dahulu.", 3500);
        return 1;
    }

    new rpName[MAX_PLAYER_NAME + 1];
    Player_GetRpName(playerid, rpName, sizeof(rpName));

    new accDisplay[17];
    if (gEconPlayer[playerid][epBankAccount][0] != '\0')
    {
        format(accDisplay, sizeof(accDisplay), "%s", gEconPlayer[playerid][epBankAccount]);
    }
    else
    {
        format(accDisplay, sizeof(accDisplay), "-");
    }

    new line1[144], line2[144], line3[144];
    format(line1, sizeof(line1), "[STATS] Karakter: %s (ID: %d) | Akun: %s | Level: %d | Role Admin: %d",
        rpName, playerid, gPlayer[playerid][pAccountName], gPlayer[playerid][pLevel], gPlayer[playerid][pAdminLevel]);
    format(line2, sizeof(line2), "[STATS] Tunai: $%d | Bank: $%d (Rek: %s) | Payday: $%d | Kelamin: %s",
        gPlayer[playerid][pCash], gPlayer[playerid][pBank],
        accDisplay,
        gEconPlayer[playerid][epPaydayAccrued],
        gPlayer[playerid][pGender] == 2 ? "Perempuan" : "Laki-laki");
    format(line3, sizeof(line3), "[STATS] Lapar: %d%% | Haus: %d%% | Stres: %d%% | Jam Main: %d menit | Kondisi: %s",
        gPlayer[playerid][pHunger], gPlayer[playerid][pThirst], gPlayer[playerid][pStress],
        gPlayer[playerid][pPlaytimeSec] / 60,
        gPlayer[playerid][pKnockedDown] ? "Pingsan" : "Sehat");

    SendClientMessage(playerid, COLOR_INFO, line1);
    SendClientMessage(playerid, COLOR_INFO, line2);
    SendClientMessage(playerid, COLOR_INFO, line3);
    return 1;
}
