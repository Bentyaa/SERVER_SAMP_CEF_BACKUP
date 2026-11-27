// Kincir Ria Santa Maria Beach (Ferris Wheel) — Port open.mp dari GM-HOPE-3.0
// Asal: FerrisWheels.pwn (Kye 2011), disesuaikan untuk open.mp tanpa ketergantungan gl_common.inc.
#define FILTERSCRIPT

#include <open.mp>

#define NUM_FERRIS_CAGES        10
#define FERRIS_WHEEL_ID         18877
#define FERRIS_CAGE_ID          18879
#define FERRIS_BASE_ID          18878
#define FERRIS_DRAW_DISTANCE    300.0
#define FERRIS_WHEEL_SPEED      0.01
#define FERRIS_WHEEL_Z_ANGLE    90.0

static Float:gFerrisOrigin[3];

static const Float:gFerrisCageOffsets[NUM_FERRIS_CAGES][3] = {
    {  0.0699,  0.0600, -11.7500 },
    { -6.9100, -0.0899,  -9.5000 },
    { 11.1600,  0.0000,  -3.6300 },
    {-11.1600, -0.0399,   3.6499 },
    { -6.9100, -0.0899,   9.4799 },
    {  0.0699,  0.0600,  11.7500 },
    {  6.9599,  0.0100,  -9.5000 },
    {-11.1600, -0.0399,  -3.6300 },
    { 11.1600,  0.0000,   3.6499 },
    {  7.0399, -0.0200,   9.3600 }
};

static gFerrisWheel = INVALID_OBJECT_ID;
static gFerrisBase = INVALID_OBJECT_ID;
static gFerrisCages[NUM_FERRIS_CAGES] = { INVALID_OBJECT_ID, ... };
static gFerrisTimer = -1;
static Float:gCurrentTargetYAngle = 0.0;
static gWheelTransAlternate = 0;

forward RotateWheel();

static stock UpdateWheelTarget()
{
    gCurrentTargetYAngle += 36.0; // 10 kabin = 360 / 10
    if (gCurrentTargetYAngle >= 360.0)
    {
        gCurrentTargetYAngle = 0.0;
    }
    gWheelTransAlternate = !gWheelTransAlternate;
}

public RotateWheel()
{
    gFerrisTimer = -1;
    if (gFerrisWheel == INVALID_OBJECT_ID)
    {
        return 1;
    }
    UpdateWheelTarget();

    new Float:fModifyWheelZPos = gWheelTransAlternate ? 0.05 : 0.0;
    MoveObject(
        gFerrisWheel,
        gFerrisOrigin[0], gFerrisOrigin[1], gFerrisOrigin[2] + fModifyWheelZPos,
        FERRIS_WHEEL_SPEED,
        0.0, gCurrentTargetYAngle, FERRIS_WHEEL_Z_ANGLE
    );
    return 1;
}

public OnFilterScriptInit()
{
    gFerrisOrigin[0] = 389.773;
    gFerrisOrigin[1] = -2028.500;
    gFerrisOrigin[2] = 22.109;

    gFerrisWheel = CreateObject(
        FERRIS_WHEEL_ID,
        gFerrisOrigin[0], gFerrisOrigin[1], gFerrisOrigin[2],
        0.0, 0.0, FERRIS_WHEEL_Z_ANGLE,
        FERRIS_DRAW_DISTANCE
    );

    gFerrisBase = CreateObject(
        FERRIS_BASE_ID,
        gFerrisOrigin[0], gFerrisOrigin[1], gFerrisOrigin[2],
        0.0, 0.0, FERRIS_WHEEL_Z_ANGLE,
        FERRIS_DRAW_DISTANCE
    );

    for (new x = 0; x < NUM_FERRIS_CAGES; x++)
    {
        gFerrisCages[x] = CreateObject(
            FERRIS_CAGE_ID,
            gFerrisOrigin[0], gFerrisOrigin[1], gFerrisOrigin[2],
            0.0, 0.0, FERRIS_WHEEL_Z_ANGLE,
            FERRIS_DRAW_DISTANCE
        );
        AttachObjectToObject(
            gFerrisCages[x], gFerrisWheel,
            gFerrisCageOffsets[x][0], gFerrisCageOffsets[x][1], gFerrisCageOffsets[x][2],
            0.0, 0.0, FERRIS_WHEEL_Z_ANGLE,
            false
        );
    }

    gFerrisTimer = SetTimer("RotateWheel", 3000, false);
    print("[MAP] Kincir Ria Santa Maria Beach (ferris_wheels) berhasil dimuat (12 objek).");
    return 1;
}

public OnFilterScriptExit()
{
    if (gFerrisTimer != -1)
    {
        KillTimer(gFerrisTimer);
        gFerrisTimer = -1;
    }
    if (gFerrisWheel != INVALID_OBJECT_ID)
    {
        DestroyObject(gFerrisWheel);
        gFerrisWheel = INVALID_OBJECT_ID;
    }
    if (gFerrisBase != INVALID_OBJECT_ID)
    {
        DestroyObject(gFerrisBase);
        gFerrisBase = INVALID_OBJECT_ID;
    }
    for (new x = 0; x < NUM_FERRIS_CAGES; x++)
    {
        if (gFerrisCages[x] != INVALID_OBJECT_ID)
        {
            DestroyObject(gFerrisCages[x]);
            gFerrisCages[x] = INVALID_OBJECT_ID;
        }
    }
    return 1;
}

public OnObjectMoved(objectid)
{
    if (objectid != gFerrisWheel)
    {
        return 0;
    }
    gFerrisTimer = SetTimer("RotateWheel", 3000, false);
    return 1;
}
