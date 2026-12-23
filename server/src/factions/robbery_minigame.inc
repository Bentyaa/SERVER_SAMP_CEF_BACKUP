// Sesi perampokan bersama untuk brankas toko dan kontrak Car Steal.
// Browser mengirim langkah, sedangkan Pawn memegang papan dan menentukan hasil.
#define ROBBERY_SAFE (1)
#define ROBBERY_VEHICLE (2)
#define ROBBERY_MODES (8)
#define ROBBERY_BOARD (88)
#define ROBBERY_LOAD_MS (8000)

enum E_ROBBERY_SESSION
{
    rsAttempt,
    rsKind,
    rsTarget,
    rsCharId,
    rsLastMode,
    rsMode,
    rsTimer,
    rsStarted,
    bool:rsReady,
    rsRevision,
    rsRound,
    rsMoves,
    rsSeen,
    rsPrompt,
    rsAnswer,
    rsBoard[ROBBERY_BOARD]
};
static gRobberySession[MAX_PLAYERS][E_ROBBERY_SESSION];
static gRobberyAttempt;

forward bool:Crime_ValidRobberyTarget(playerid, node);
forward bool:CarSteal_ValidRobberyTarget(playerid, vid);
forward OnRobberyTimeout(playerid, attempt);

public bool:Robbery_Active(playerid, kind)
{
    return gRobberySession[playerid][rsAttempt] != 0
        && (!kind || gRobberySession[playerid][rsKind] == kind);
}

stock Robbery_ResetChoice(playerid)
{
    gRobberySession[playerid][rsLastMode] = 0;
}

// Dipanggil juga dari jalur penutupan modal CEF (ESC native).
stock Robbery_Clear(playerid)
{
    if (!Robbery_Active(playerid, 0)) return;
    KillTimer(gRobberySession[playerid][rsTimer]);
    gRobberySession[playerid][rsAttempt] = 0;
}

static stock Robbery_End(playerid, const message[])
{
    CefBridge_CloseMinigame(playerid);
    if (message[0]) Hud_Notify(playerid, "warning", "Perampokan", message, 3800);
}

stock Robbery_Cancel(playerid, kind = 0)
{
    if (Robbery_Active(playerid, kind)) Robbery_End(playerid, "");
}

static stock bool:Robbery_Valid(playerid)
{
    if (!IsPlayerConnected(playerid) || !gPlayer[playerid][pLoggedIn]
        || gRobberySession[playerid][rsCharId] != gPlayer[playerid][pCharId]
        || !gPlayer[playerid][pCefReady] || GetPlayerState(playerid) != PLAYER_STATE_ONFOOT
        || gPlayer[playerid][pKnockedDown] || gFactionPlayer[playerid][fpCuffed]) return false;

    new target = gRobberySession[playerid][rsTarget];
    if (gRobberySession[playerid][rsKind] == ROBBERY_SAFE) return Crime_ValidRobberyTarget(playerid, target);
    return CarSteal_ValidRobberyTarget(playerid, target);
}

stock Robbery_Check(playerid)
{
    if (Robbery_Active(playerid, 0) && !Robbery_Valid(playerid))
        Robbery_End(playerid, "Percobaan dibatalkan karena kondisi atau target berubah.");
}

#define RB(%0) gRobberySession[playerid][rsBoard][%0]

static stock Robbery_Duration(playerid)
{
    return gRobberySession[playerid][rsMode] == 0 ? 10000 : 30000;
}

static stock bool:Robbery_Neighbor(a, b, width)
{
    new delta = a > b ? a - b : b - a;
    return (a / width == b / width && delta == 1) || delta == width;
}

static stock Robbery_Flip(playerid, cell)
{
    for (new i = 0; i < 25; i++)
        if (i == cell || Robbery_Neighbor(i, cell, 5)) RB(i) ^= 1;
}

// Only the top left tile belongs to the region before the first move.
static stock Robbery_FloodMask(playerid, mask, color)
{
    new previous;
    do
    {
        previous = mask;
        for (new i = 0; i < 25; i++)
        {
            if ((mask & (1 << i)) || RB(i) != color) continue;
            if ((i % 5 && (mask & (1 << (i - 1)))) || (i % 5 < 4 && (mask & (1 << (i + 1))))
                || (i >= 5 && (mask & (1 << (i - 5)))) || (i < 20 && (mask & (1 << (i + 5)))))
                mask |= 1 << i;
        }
    } while (mask != previous);
    return mask;
}

static stock Robbery_FloodBudget(playerid)
{
    new mask = 1, budget = 5;
    while (mask != 33554431)
    {
        new best = mask, largest;
        for (new color = 1; color <= 6; color++)
        {
            new candidate = Robbery_FloodMask(playerid, mask, color), count;
            for (new bits = candidate; bits; bits &= bits - 1) count++;
            if (count > largest) largest = count, best = candidate;
        }
        mask = best;
        budget++;
    }
    return budget;
}

static stock Robbery_Word(playerid)
{
    new count = gRobberySession[playerid][rsSeen];
    if (count > 1 && !gRobberySession[playerid][rsAnswer] && random(2))
    {
        gRobberySession[playerid][rsPrompt] = RB(random(count));
        gRobberySession[playerid][rsAnswer] = 1;
        return;
    }
    new word = random(109166);
    for (new i = 0; i < count; i++)
        if (word == RB(i)) word = random(109166), i = -1;
    gRobberySession[playerid][rsPrompt] = word;
    gRobberySession[playerid][rsAnswer] = 0;
    RB(count) = word;
    gRobberySession[playerid][rsSeen]++;
}

static stock Robbery_Fish(playerid)
{
    new size = gRobberySession[playerid][rsRound] ? 3 + random(5) : 3;
    gRobberySession[playerid][rsPrompt] = size;
    for (new i = 0; i < size * size; i++) RB(i) = random(3);
    RB(size * size / 2) = random(2);
    for (new i = 0; i < size; i++)
    {
        new row, col;
        for (new j = 0; j < size; j++)
        {
            if (RB(i * size + j) != 2) row++;
            if (RB(j * size + i) != 2) col++;
        }
        if (!row) RB(i * size + random(size)) = random(2);
        if (!col) RB(random(size) * size + i) = random(2);
    }
    gRobberySession[playerid][rsAnswer] = RB(size * size / 2);
}

// Coordinates occupy 0..11. The remaining pairs identify edges.
static stock Robbery_Turn(playerid, a, b, c)
{
    return (RB(2*b) - RB(2*a)) * (RB(2*c+1) - RB(2*a+1))
        - (RB(2*b+1) - RB(2*a+1)) * (RB(2*c) - RB(2*a));
}

static stock Robbery_Crossings(playerid)
{
    new count;
    for (new i = 12; i < gRobberySession[playerid][rsPrompt]; i += 2)
    {
        new a = RB(i), b = RB(i+1);
        for (new j = 0; j < 6; j++)
        {
            if (j != a && j != b && !Robbery_Turn(playerid, a, b, j)
                && (RB(2*j)-RB(2*a))*(RB(2*j)-RB(2*b)) + (RB(2*j+1)-RB(2*a+1))*(RB(2*j+1)-RB(2*b+1)) <= 0)
                count++;
        }
        for (new j = 12; j < i; j += 2)
        {
            new c = RB(j), d = RB(j+1);
            if (a == c || a == d || b == c || b == d) continue;
            if ((Robbery_Turn(playerid,a,b,c) > 0) != (Robbery_Turn(playerid,a,b,d) > 0)
                && (Robbery_Turn(playerid,c,d,a) > 0) != (Robbery_Turn(playerid,c,d,b) > 0)) count++;
        }
    }
    return count;
}

static stock Robbery_Generate(playerid)
{
    for (new i = 0; i < ROBBERY_BOARD; i++) RB(i) = 0;
    gRobberySession[playerid][rsAnswer] = 0;
    switch (gRobberySession[playerid][rsMode])
    {
        case 0: for (new i = 0; i < 15; i++) RB(i) = random(7);
        case 1: Robbery_Fish(playerid);
        case 2: Robbery_Word(playerid);
        case 3:
        {
            // Slots 0..35 contain targets, 36..71 the rotated rings with decoys.
            for (new level = 0; level < 36; level += 12)
            {
                new offset = 2 + random(9), required = 4 + random(6);
                new total = required + 1 + random(11 - required);
                for (new j = 0; j < total; j++)
                {
                    new pos, slot;
                    do
                    {
                        pos = random(12);
                        slot = level + 36 + (pos + offset) % 12;
                    } while (RB(slot));
                    RB(slot) = 1 + random(3);
                    if (j < required) RB(level + pos) = RB(slot);
                }
            }
        }
        case 4:
        {
            // Construct planar links on unique grid points, then scramble onto a circle.
            new degree[6], distance[6], used[36];
            do
            {
                for (new i = 0; i < 36; i++) used[i] = 0;
                for (new i = 0; i < 6; i++)
                {
                    new pos;
                    do { pos = random(36); } while (used[pos]);
                    used[pos] = 1;
                    degree[i] = 0;
                    RB(2*i) = pos % 6;
                    RB(2*i+1) = pos / 6;
                }
                new end = 12;
                for (new i = 0; i < 5; i++)
                {
                    for (new j = i+1; j < 6; j++)
                    {
                        new dx = RB(2*i)-RB(2*j), dy = RB(2*i+1)-RB(2*j+1);
                        distance[j] = dx*dx + dy*dy;
                    }
                    while (degree[i] < 4)
                    {
                        new nearest = -1;
                        for (new j = i+1; j < 6; j++)
                        {
                            if (degree[j] == 4 || !distance[j]) continue;
                            if (nearest == -1 || distance[j] < distance[nearest]) nearest = j;
                        }
                        if (nearest == -1) break;
                        distance[nearest] = 0;
                        RB(end) = i;
                        RB(end+1) = nearest;
                        gRobberySession[playerid][rsPrompt] = end+2;
                        if (Robbery_Crossings(playerid)) continue;
                        degree[i]++;
                        degree[nearest]++;
                        end += 2;
                    }
                }
                gRobberySession[playerid][rsPrompt] = end;
                new Float:radius = float(160 + random(107));
                for (new i = 0; i < 6; i++)
                {
                    RB(2*i) = 320 + floatround(radius * floatcos(float(i*60), degrees));
                    RB(2*i+1) = 320 + floatround(radius * floatsin(float(i*60), degrees));
                }
            } while (!degree[0] || !degree[1] || !degree[2] || !degree[3] || !degree[4] || !degree[5]
                || Robbery_Crossings(playerid) < 5);
        }
        case 5: for (new i = 0; i < 88; i++) RB(i) = 1 + random(3);
        case 6:
        {
            for (new i = 0; i < 25; i++) RB(i) = 1 + random(6);
            gRobberySession[playerid][rsSeen] = 1;
            gRobberySession[playerid][rsPrompt] = Robbery_FloodBudget(playerid);
        }
        case 7:
        {
            new count;
            do
            {
                count = 0;
                for (new i = 0; i < 25; i++) if (random(2)) Robbery_Flip(playerid, i);
                for (new i = 0; i < 25; i++) count += RB(i);
            } while (count <= 5);
        }
    }
}

static stock Robbery_Send(playerid)
{
    new board[200], cell[6], payload[384];
    static const lengths[] = {15,49,0,72,30,88,25,25};
    new length = gRobberySession[playerid][rsMode] == 4 ? gRobberySession[playerid][rsPrompt] : lengths[gRobberySession[playerid][rsMode]];
    for (new i = 0; i < length; i++)
    {
        format(cell, sizeof(cell), "%s%d", i ? "," : "", gRobberySession[playerid][rsBoard][i]);
        strcat(board, cell);
    }
    format(payload, sizeof(payload),
        "{\"attempt\":%d,\"kind\":%d,\"mode\":%d,\"revision\":%d,\"prompt\":%d,\"round\":%d,\"moves\":%d,\"ms\":%d,\"board\":[%s]}",
        gRobberySession[playerid][rsAttempt], gRobberySession[playerid][rsKind],
        gRobberySession[playerid][rsMode], gRobberySession[playerid][rsRevision],
        gRobberySession[playerid][rsPrompt], gRobberySession[playerid][rsRound], gRobberySession[playerid][rsMoves],
        Robbery_Duration(playerid) - (GetTickCount() - gRobberySession[playerid][rsStarted]), board);
    CEF_EmitEvent(playerid, BROWSER_ID_MINIGAME, "robbery:state", CEF_STR(payload));
}

stock bool:Robbery_Open(playerid, kind, target)
{
    if (!gPlayer[playerid][pCefReady] || !gPlayer[playerid][pLoggedIn] || Robbery_Active(playerid, 0)
        || ProgressBar_IsActive(playerid) || GetPlayerState(playerid) != PLAYER_STATE_ONFOOT
        || gPlayer[playerid][pKnockedDown] || gFactionPlayer[playerid][fpCuffed]) return false;

    CallLocalFunction("OxTarget_ForceClose", "i", playerid);
    if (CefBridge_IsAnyModalOpen(playerid) || CEF_IsChatInputOpen(playerid)) return false;
    CallLocalFunction("Hud_ForceHideHelpText", "i", playerid);

    new last = gRobberySession[playerid][rsLastMode] - 1;
    new mode = random(last < 0 ? ROBBERY_MODES : ROBBERY_MODES - 1);
    if (last >= 0 && mode >= last) mode++;
    if (++gRobberyAttempt <= 0) gRobberyAttempt = 1;
    gRobberySession[playerid][rsAttempt] = gRobberyAttempt;
    gRobberySession[playerid][rsMode] = mode;
    gRobberySession[playerid][rsLastMode] = mode + 1;
    gRobberySession[playerid][rsKind] = kind;
    gRobberySession[playerid][rsTarget] = target;
    gRobberySession[playerid][rsCharId] = gPlayer[playerid][pCharId];
    gRobberySession[playerid][rsRevision] = 0;
    gRobberySession[playerid][rsRound] = 0;
    gRobberySession[playerid][rsMoves] = 0;
    gRobberySession[playerid][rsSeen] = 0;
    gRobberySession[playerid][rsPrompt] = 0;
    gRobberySession[playerid][rsReady] = false;
    Robbery_Generate(playerid);

    gRobberySession[playerid][rsTimer] = SetTimerEx("OnRobberyTimeout", ROBBERY_LOAD_MS, false, "ii", playerid, gRobberyAttempt);
    gPlayer[playerid][pMinigameOpen] = true;
    CEF_CreateBrowser(playerid, BROWSER_ID_MINIGAME, CEF_URL_ROBBERY, true, true, 0.0, 0.0);
    CEF_SetBrowserLayer(playerid, BROWSER_ID_MINIGAME, 66);
    CefBridge_SyncEscapeCapture(playerid);
    return true;
}

forward OnRobberyReady(playerid, browserid);
public OnRobberyReady(playerid, browserid)
{
    if (browserid != BROWSER_ID_MINIGAME || !Robbery_Active(playerid, 0) || gRobberySession[playerid][rsReady] || gRobberySession[playerid][rsRevision]) return 1;
    if (!Robbery_Valid(playerid))
    {
        Robbery_Cancel(playerid);
        return 1;
    }
    KillTimer(gRobberySession[playerid][rsTimer]);
    gRobberySession[playerid][rsStarted] = GetTickCount();
    gRobberySession[playerid][rsReady] = true;
    gRobberySession[playerid][rsTimer] = SetTimerEx("OnRobberyTimeout", Robbery_Duration(playerid), false, "ii", playerid, gRobberySession[playerid][rsAttempt]);
    CEF_FocusBrowser(playerid, BROWSER_ID_MINIGAME, true);
    Robbery_Send(playerid);
    return 1;
}

public OnRobberyTimeout(playerid, attempt)
{
    if (Robbery_Active(playerid, 0) && attempt == gRobberySession[playerid][rsAttempt])
        Robbery_End(playerid, "Waktu habis. Mulai lagi untuk mencoba minigame lain.");
    return 1;
}

// -1 = salah, 0 = berlanjut, 1 = selesai.
static stock Robbery_Same(playerid, action)
{
    if (action < 0 || action >= 88) return -1;
    new color = RB(action);
    if (!color) return 0;
    new queue[88], count = 1;
    queue[0] = action;
    RB(action) = 0;
    for (new i = 0; i < count; i++)
    {
        for (new j = 0; j < 88; j++)
        {
            if (RB(j) != color || !Robbery_Neighbor(queue[i], j, 11)) continue;
            queue[count++] = j;
            RB(j) = 0;
        }
    }
    if (count == 1)
    {
        RB(action) = color;
        return 0;
    }
    new column;
    for (new x = 0; x < 11; x++)
    {
        new row = 7;
        for (new y = 7; y >= 0; y--)
        {
            new cell = y * 11 + x;
            color = RB(cell);
            RB(cell) = 0;
            if (color) RB(row-- * 11 + column) = color;
        }
        if (row != 7) column++;
    }
    if (!column) return 1;
    for (new i = 0; i < 88; i++)
    {
        if (!RB(i)) continue;
        if ((i % 11 && RB(i) == RB(i-1)) || (i >= 11 && RB(i) == RB(i-11))) return 0;
    }
    return -1;
}

static stock Robbery_Play(playerid, action)
{
    new step = gRobberySession[playerid][rsRound];
    switch (gRobberySession[playerid][rsMode])
    {
        case 0:
        {
            if (action != RB(step)) return -1;
            return ++gRobberySession[playerid][rsRound] == 15 ? 1 : 0;
        }
        case 1, 2:
        {
            if (action != gRobberySession[playerid][rsAnswer]) return -1;
            gRobberySession[playerid][rsRound]++;
            if (gRobberySession[playerid][rsMode] == 1)
            {
                if (step == 1) return 1;
                Robbery_Fish(playerid);
            }
            else
            {
                if (step == 5 || (step == 4 && action)) return 1;
                Robbery_Word(playerid);
            }
            return 0;
        }
        case 3:
        {
            if (action < 0 || action >= 12) return -1;
            for (new j = 0; j < 12; j++)
            {
                new target = RB(step*12+j);
                if (target && target != RB(36+step*12+(j+12-action)%12)) return -1;
            }
            gRobberySession[playerid][rsRound]++;
            return step == 2 ? 1 : 0;
        }
        case 4:
        {
            if (action < 0 || action >= 6000000) return -1;
            new index = action / 1000000 * 2, x = action / 1000 % 1000, y = action % 1000;
            if (x > 640 || y > 640) return -1;
            RB(index) = x;
            RB(index+1) = y;
            return Robbery_Crossings(playerid) ? 0 : 1;
        }
        case 5: return Robbery_Same(playerid, action);
        case 6:
        {
            if (action < 0 || action >= 25) return -1;
            new color = RB(action), mask = Robbery_FloodMask(playerid, gRobberySession[playerid][rsSeen], color);
            gRobberySession[playerid][rsSeen] = mask;
            for (new i = 0; i < 25; i++) if (mask & (1 << i)) RB(i) = color;
            if (mask == 33554431) return 1;
            return gRobberySession[playerid][rsMoves] >= gRobberySession[playerid][rsPrompt] ? -1 : 0;
        }
        case 7:
        {
            if (action < 0 || action >= 25) return -1;
            Robbery_Flip(playerid, action);
            for (new i = 0; i < 25; i++) if (RB(i)) return 0;
            return 1;
        }
    }
    return -1;
}
#undef RB

forward OnRobberyClose(playerid, browserid, attempt);
public OnRobberyClose(playerid, browserid, attempt)
{
    if (browserid == BROWSER_ID_MINIGAME && Robbery_Active(playerid, 0)
        && (attempt == gRobberySession[playerid][rsAttempt] || (!attempt && !gRobberySession[playerid][rsReady])))
        Robbery_Cancel(playerid);
    return 1;
}

forward OnRobberyInput(playerid, browserid, attempt, revision, action);
public OnRobberyInput(playerid, browserid, attempt, revision, action)
{
    if (browserid != BROWSER_ID_MINIGAME || !Robbery_Active(playerid, 0) || !gRobberySession[playerid][rsReady]
        || attempt != gRobberySession[playerid][rsAttempt] || revision != gRobberySession[playerid][rsRevision]) return 1;
    if (!Robbery_Valid(playerid))
    {
        Robbery_Cancel(playerid);
        return 1;
    }
    if (GetTickCount() - gRobberySession[playerid][rsStarted] >= Robbery_Duration(playerid))
        return OnRobberyTimeout(playerid, attempt);
    if (action == -2) // Timer UI mencapai nol; deadline tetap ditentukan server.
    {
        Robbery_Send(playerid);
        return 1;
    }
    if (action == -3)
    {
        Robbery_Cancel(playerid);
        return 1;
    }

    gRobberySession[playerid][rsMoves]++;
    gRobberySession[playerid][rsRevision]++;
    new result = Robbery_Play(playerid, action);
    if (!result)
    {
        Robbery_Send(playerid);
        return 1;
    }
    KillTimer(gRobberySession[playerid][rsTimer]);
    gRobberySession[playerid][rsReady] = false;
    CEF_EmitEvent(playerid, BROWSER_ID_MINIGAME, "robbery:result", CEF_INT(result));
    new resultDelay = gRobberySession[playerid][rsMode] == 0 ? 1000 : 250;
    gRobberySession[playerid][rsTimer] = SetTimerEx("OnRobberyResult", resultDelay, false, "iii", playerid, attempt, result);
    return 1;
}

forward OnRobberyResult(playerid, attempt, result);
public OnRobberyResult(playerid, attempt, result)
{
    if (!Robbery_Active(playerid, 0) || attempt != gRobberySession[playerid][rsAttempt]) return 1;
    if (result != 1 || !Robbery_Valid(playerid))
    {
        Robbery_End(playerid, "Percobaan gagal. Mulai lagi untuk mencoba minigame lain.");
        return 1;
    }
    new target = gRobberySession[playerid][rsTarget], kind = gRobberySession[playerid][rsKind];
    Robbery_End(playerid, "");
    if (kind == ROBBERY_SAFE) Crime_StartRobberyWork(playerid, target);
    else CarSteal_StartLockpickWork(playerid, target);
    return 1;
}
