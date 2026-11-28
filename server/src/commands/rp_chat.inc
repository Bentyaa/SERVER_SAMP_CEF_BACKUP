#if defined _SRC_COMMANDS_RP_CHAT_INC
    #endinput
#endif
#define _SRC_COMMANDS_RP_CHAT_INC

// Sistem Chat Roleplay & Komunikasi Inti (Fase M1 + 3D Bubble Karakter /me, /do, /oocl)

#define RP_BUBBLE_DURATION_MS   6500
#define RP_BUBBLE_RANGE         20.0

static STREAMER_TAG_3D_TEXT_LABEL:gRpBubbleLabel[MAX_PLAYERS];
static gRpBubbleTimer[MAX_PLAYERS];

forward OnRpBubbleExpire(playerid);

stock RpChat_Init()
{
    for (new i = 0; i < MAX_PLAYERS; i++)
    {
        gRpBubbleLabel[i] = STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID;
        gRpBubbleTimer[i] = -1;
    }
}

stock RpChat_ClearBubble(playerid)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS) return;
    if (gRpBubbleTimer[playerid] != -1)
    {
        KillTimer(gRpBubbleTimer[playerid]);
        gRpBubbleTimer[playerid] = -1;
    }
    if (IsValidDynamic3DTextLabel(gRpBubbleLabel[playerid]))
    {
        DestroyDynamic3DTextLabel(gRpBubbleLabel[playerid]);
    }
    gRpBubbleLabel[playerid] = STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID;
}

stock RpChat_DestroyAll()
{
    for (new i = 0; i < MAX_PLAYERS; i++)
    {
        RpChat_ClearBubble(i);
    }
}

stock RpChat_OnPlayerDisconnect(playerid)
{
    RpChat_ClearBubble(playerid);
}

public OnRpBubbleExpire(playerid)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS) return 1;
    gRpBubbleTimer[playerid] = -1;
    if (IsValidDynamic3DTextLabel(gRpBubbleLabel[playerid]))
    {
        DestroyDynamic3DTextLabel(gRpBubbleLabel[playerid]);
    }
    gRpBubbleLabel[playerid] = STREAMER_TAG_3D_TEXT_LABEL:INVALID_STREAMER_ID;
    return 1;
}

// Bungkus teks panjang di sekitar batas 48 karakter agar rapi di atas kepala/tubuh karakter
static stock RpChat_WrapLine(const src[], dest[], destLen)
{
    new len = strlen(src);
    if (len <= 48)
    {
        format(dest, destLen, "%s", src);
        return;
    }
    new splitAt = -1;
    for (new i = 48; i >= 24; i--)
    {
        if (src[i] == ' ')
        {
            splitAt = i;
            break;
        }
    }
    if (splitAt == -1) splitAt = 48;
    new part1[64];
    strmid(part1, src, 0, splitAt, sizeof(part1));
    format(dest, destLen, "%s\n%s", part1, src[splitAt + (src[splitAt] == ' ' ? 1 : 0)]);
}

// Menampilkan bubble 3D menempel pada karakter (terlihat oleh diri sendiri & pemain sekitar 20m)
stock RpChat_ShowCharacterBubble(playerid, const kind[], const rawText[])
{
    if (playerid < 0 || playerid >= MAX_PLAYERS || !IsPlayerConnected(playerid) || !gPlayer[playerid][pLoggedIn]) return;
    if (GetPlayerState(playerid) == PLAYER_STATE_SPECTATING || gAdminState[playerid][pAdminNoClip]) return;

    RpChat_ClearBubble(playerid);

    new wrapped[144], display[192];
    RpChat_WrapLine(rawText, wrapped, sizeof(wrapped));

    new baseColor = 0xFFFFFFFF;
    if (!strcmp(kind, "me", true))
    {
        format(display, sizeof(display), "{C2A2DA}* %s", wrapped);
        baseColor = COLOR_RP_ACTION;
    }
    else if (!strcmp(kind, "do", true))
    {
        format(display, sizeof(display), "{F5C842}[DO]\n{FEF3C7}%s", wrapped);
        baseColor = 0xF5C842FF;
    }
    else
    {
        format(display, sizeof(display), "{94A3B8}(( OOC ))\n{E2E8F0}%s", wrapped);
        baseColor = COLOR_OOC_LOCAL;
    }

    new interior = GetPlayerInterior(playerid);
    new vw = GetPlayerVirtualWorld(playerid);
    gRpBubbleLabel[playerid] = CreateDynamic3DTextLabel(
        display,
        baseColor,
        0.0, 0.0, 0.36,
        RP_BUBBLE_RANGE,
        playerid,
        INVALID_VEHICLE_ID,
        1,
        vw,
        interior
    );
    gRpBubbleTimer[playerid] = SetTimerEx("OnRpBubbleExpire", RP_BUBBLE_DURATION_MS, false, "i", playerid);
}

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
    RpChat_ShowCharacterBubble(playerid, "me", params);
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
    RpChat_ShowCharacterBubble(playerid, "do", params);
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
        Hud_Notify(playerid, "info", "Penggunaan", "/oocl atau /b [pesan OOC lokal]", 3500);
        return 1;
    }

    new rpName[MAX_PLAYER_NAME + 1];
    new out[144];
    Player_GetRpName(playerid, rpName, sizeof(rpName));
    format(out, sizeof(out), "(( [OOC] %s (%d): %s ))", rpName, playerid, params);
    RpChat_SendProximity(playerid, 20.0, COLOR_OOC_LOCAL, out);
    RpChat_ShowCharacterBubble(playerid, "oocl", params);
    return 1;
}
alias:b("oocl")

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
