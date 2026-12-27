// seg000 optimized code (/Ot)
#include "inttype.h"
#include "eg3dcam.h"
#include "eg3dload.h"
#include "eg3dmap.h"
#include "egcode.h"
#include "egdata.h"
#include "egframe.h"
#include "egmath.h"
#include "egtacmap.h"
#include "egthreat.h"
#include "egtypes.h"
#include "offsets.h"
#include "pointers.h"
#include "log.h"
#include "slot.h"
#include "const.h"

#include <dos.h>
#include <memory.h>

/* 15FLT.3D3 starts with a word nobody needs and the offsets of its shapes */
static int16 fileHeaderWord;
static int16 flt15Offsets[32];
static size_t offsetCount;
/* The camera that follows a target */
static int16 trkRange;
static int16 g_trkBearing;
static int16 g_trkSizeNow;
static int16 g_trkRoll;
static int16 trkPitchAngle;
static int16 g_trkZoomNow;
static int16 g_rngSeedWord;

uint8 g_extraScaleShift = 0;
char a15flt_xxx[] = "15FLT.xxx";

// ==== seg000:0xc8de ====

void load15Flt3d3() {
    int16 bytesLeft, chunkSize;
    struct SREGS segs;
    char FAR *modelPtr;
    strcpyFromDot(a15flt_xxx, ".3D3");
    diskFilePtr = fopen(a15flt_xxx, "rb");
    if (diskFilePtr == NULL) {
        printError("Open Error on *.3D3");
        return;
    }
    fread(&fileHeaderWord, 2, 1, diskFilePtr);
    fread(&offsetCount, 2, 1, diskFilePtr);
    fread(flt15Offsets, 2, offsetCount, diskFilePtr);
    fread(&bytesLeft, 2, 1, diskFilePtr);
    segread(&segs);
    modelPtr = g_aircraftModels;
    Log(("load15Flt3d3: DS=%04x dest=%04x:%04x", segs.ds, FP_SEG(modelPtr), FP_OFF(modelPtr)));
    while (bytesLeft > 0) {
        chunkSize = bytesLeft <= 0x800 ? bytesLeft : 0x800;
        fread(flt15_buf2, 1, chunkSize, diskFilePtr);
        movedata(segs.ds, PTR_OFF(flt15_buf2), FP_SEG(modelPtr), FP_OFF(modelPtr), chunkSize);
        bytesLeft -= 0x800;
        FP_OFF(modelPtr) += 0x800;
    }
    fclose(diskFilePtr);
}

void drawWorldObject(int16 shapeId, int32 worldX, int32 worldY, int16 altitude, int16 objYaw, int16 objPitch, int16 objRoll, int16 scaleShift) {
    int16 dataOff, *drawPg;
    int32 relX;
    char rightShift;
    int16 relHeight;
    int32 relY;
    dataOff = shapeDataOffset(shapeId);
    drawPg = (g_currentDrawPage == 0) ? g_pageFront : g_pageBack;
    relX = worldX - g_playerWorldX;
    relY = worldY + g_playerPlaneWorldNorth - 0x01000000L;
    relHeight = altitude - g_playerViewAlt;
    if ((g_cameraViewKind & VIEWF_EXTERNAL) != 0) {
        relX += g_playerWorldX - camEyeX;
        relY += camWorldY - g_playerPlaneWorldNorth;
        relHeight += g_playerViewAlt - camWorldZ;
    }
    scaleShift = (g_halfScaleRender != 0) ? (scaleShift - 2) : (scaleShift - 3);
    if (scaleShift > 0) {
        relX <<= scaleShift;
        relY <<= scaleShift;
        relHeight <<= scaleShift;
    }
    if (scaleShift < 0) {
        rightShift = -scaleShift;
        relX >>= rightShift;
        relY >>= rightShift;
        relHeight >>= rightShift;
    }
    // BUGFIX: labs() was used without <stdlib.h>, so only the low 16 bits of its result are compared. An object that is
    // too far away can pass, and is then drawn in the wrong place.
    if ((int16)labs(relX) < 0x7FFFL) {
        if ((int16)labs(relY) < 0x7FFFL) {
            setViewPosition(0, 0, -relHeight);
            mapDetailLevel = 1;
            projectSceneObject(g_world3dData + dataOff, -objYaw, objPitch, objRoll, (int16)relX, -(int16)relY, altitude != 0);
        }
    }
}

// ==== seg000:0xcb42 ====
void drawTargetView(int16 shapeId, int16 worldX, int16 worldY, int16 altitude, int16 objYaw, int16 objPitch, int16 objRoll, int16 mode, int16 shift) {
    int16 horizonY, radius, horizonColor, modelOffset, pitch, objGroup, vertOffset, viewRange, bearing, headingDelta, relX, relY, relZ;
    char modelGroup;
    int16 unusedL;

    (void)unusedL;

    g_targetVisibleNow = 1;
    if (mode == 1 && g_currentDetailValue == DETAIL_LOW && (uint8)gfxModeUnset != 0 && (frameTick & 3) != 0) {
        return;
    }

    modelOffset = shapeDataOffset(shapeId);
    if (g_currentDrawPage == 0) {
        *g_targetViewParams = 0;
    } else {
        *g_targetViewParams = 1;
    }

    if (mode < 2) {
        g_trkRoll = 0;
        relX = worldX - playerPlaneTacmapX;
        relY = worldY - playerMapYNow;
        relZ = (int16)(altitude - g_playerViewAlt) >> 5;
        bearing = computeBearing(relX, -relY);
        pitch = computeBearing(relZ, rangeApprox(relX, relY));
        viewRange = rangeApprox(relZ, rangeApprox(relX, relY));

        if (mode == 1) {
            trkRange = viewRange;
            g_trkSizeNow = (viewRange >> 4) + 400;
            g_trkZoomNow = (g_trkSizeNow << 5) / (viewRange + 1);
            viewRange = g_trkSizeNow << 2;
            g_trkBearing = bearing;
            trkPitchAngle = pitch;
        } else {
            g_trkZoomNow = (trkRange << 5) / (viewRange + 1);
            if (g_trkZoomNow > 0x100) {
                g_trkZoomNow = 0x100;
            }
            if (g_trkZoomNow < 4) {
                g_trkZoomNow = 4;
            }
            headingDelta = ((bearing - g_trkBearing) >> 5) * g_trkZoomNow;
            vertOffset = ((pitch - trkPitchAngle) >> 5) * g_trkZoomNow;
            if (abs(headingDelta) > 0x1000) {
                return;
            }
            if (abs(vertOffset) > 0x1000) {
                return;
            }
            bearing = (headingDelta << 2) + g_trkBearing;
            pitch = (vertOffset << 2) + trkPitchAngle;
            viewRange = (g_trkSizeNow << 5) / g_trkZoomNow << 2;
        }

        radius = cosMul(pitch, viewRange);
        g_extraScaleShift = 2;
        if (shift < 0) {
            g_extraScaleShift = shift + 2;
            shift = 0;
        }
        relX = sinMul(bearing, radius) >> shift;
        relY = -(cosMul(bearing, radius)) >> shift;
        relZ = sinMul(pitch, viewRange) >> shift;
    } else {
        relX = (worldX - playerPlaneTacmapX) << 4;
        relY = (worldY - playerMapYNow) << 4;
        relZ = (int16)(altitude - g_playerViewAlt) >> 1;
        g_trkBearing = g_ourHead;
        trkPitchAngle = chaseViewPitch;
        g_trkRoll = g_ourRoll;
        g_trkZoomNow = 0x20;
        g_extraScaleShift = 2;
    }
    if (mode == 1 || mode == 3) {
        horizonY = (int16)((int32)g_trkZoomNow * (int32)(trkPitchAngle >> 2) >> 5) + 156;
        if (horizonY < 128 || trkPitchAngle < (int16)0xe800) {
            horizonY = 128;
        }
        if (horizonY > 184 || trkPitchAngle > 0x1800) {
            horizonY = 184;
        }
        g_targetViewParams[2] = colorLut[3];
        if (horizonY != 128) {
            fillSpanRect(g_targetViewParams, 232, 128, 304, horizonY);
        }
        horizonColor = g_world3dData[0x2f];
        objGroup = unitSideTable[shapeId & 0x7f];
        if (objGroup & 0x10) {
            horizonColor = 8;
        }
        modelGroup = objGroup & 0xf;
        if (modelGroup == 12 || modelGroup == 9 || modelGroup == 11) {
            horizonColor = 1;
        }
        g_targetViewParams[2] = colorLut[horizonColor];
        if (horizonY != 184) {
            fillSpanRect(g_targetViewParams, 232, horizonY, 304, 184);
        }
    }

    g_offscreenRender = 1;
    setup3DTransform(g_targetViewParams, -g_trkBearing, trkPitchAngle, g_trkRoll, 0, 0, 0, 0);
    projectSceneObject(g_world3dData + modelOffset, -objYaw, objPitch, objRoll, relX, -relY, relZ);
    rasterize3DWorld();
    g_offscreenRender = 0;

    if (mode == 1) {
        strcpy(stringBuffer, "BRG ");
        strcat(stringBuffer, itoa((uint16)g_trkBearing / 0xb6, g_numericTextScratch, 10));
        drawStringActivePage(stringBuffer, 248, 176, 0xf);
    }
    g_extraScaleShift = 0;
}

// ==== seg000:0xcf32 ====
int16 shapeDataOffset(int16 shapeId) {
    if (shapeId & 0x100) {
        return buf3d3[shapeId & 0x7f];
    }
    return (int16)(&g_aircraftModels[flt15Offsets[shapeId]] - g_world3dData);
}

// ==== seg000:0xcf64 ====
int16 clampRange(int16 value, int16 minVal, int16 maxVal) { /* Original: rng(x,a,b). Clamp value, preserving the <= -0x4000 wrap-to-max case. */
    enum { RNG_WRAP_FLOOR = -0x4000 };
    /* Unlike a plain clamp, very negative wrapped angles select the high end. */
    if (value > maxVal) {
        return maxVal;
    }
    if (value >= minVal) {
        return value;
    }
    if (value <= RNG_WRAP_FLOOR) {
        return maxVal;
    }
    return minVal;
}

// ==== seg000:0xcf8e ====
int16 clampValue(int16 value, int16 minVal, int16 maxVal) { /* Original: rng2(x,a,b). Plain clamp between min and max. */
    if (value > maxVal) {
        return maxVal;
    }
    if (value < minVal) {
        return minVal;
    }
    return value;
}

#define XYDIST_MAX 0x7FFF

// ==== seg000:0xcfa6 ====
int16 rangeApprox(int16 deltaX, int16 deltaY) { /* Original: xydist(x,y). Fast 2D distance approximation capped at 0x7fff. */
    int32 dist;
    deltaX = abs(deltaX);
    deltaY = abs(deltaY);
    /* Fast 2D distance approximation: max(abs) + half of min(abs). */
    if (deltaX > deltaY)
        dist = (int32)(deltaY >> 1) + (int32)deltaX;
    else
        dist = (int32)(deltaX >> 1) + (int32)deltaY;
    if (dist > XYDIST_MAX) dist = XYDIST_MAX;
    return (int16)dist;
}

// ==== seg000:0xd008 ====
int16 computeBearing(int16 deltaX, int16 deltaY) {
    int16 angle, bearing;
    int32 scaled;
    int16 isSteep, larger, ratio;
    if (deltaX == 0) {
        if (deltaY > 0) return 0;
        return BEARING_SOUTH;
    }
    if (deltaY == 0) {
        if (deltaX > 0) return BEARING_EAST;
        return BEARING_WEST;
    }
    if (abs(deltaX) > abs(deltaY)) {
        scaled = (int32)abs(deltaY) << 0xe;
        larger = abs(deltaX);
        isSteep = 1;
    } else {
        scaled = (int32)abs(deltaX) << 0xe;
        larger = abs(deltaY);
        isSteep = 0;
    }
    ratio = scaled / (int32)larger;
    angle = ((0x2800L - (((int32)abs(0x1333 - ratio) * 0xB00L) >> 0xe)) * (int32)ratio) >> 0xe;
    if (deltaX > 0) {
        if (deltaY > 0)
            bearing = isSteep ? BEARING_EAST - angle : angle;
        else
            bearing = isSteep ? angle + BEARING_EAST : BEARING_SOUTH - angle;
    } else {
        if (deltaY > 0)
            bearing = isSteep ? angle + BEARING_WEST : -angle;
        else
            bearing = isSteep ? BEARING_WEST - angle : angle + BEARING_SOUTH;
    }
    return bearing;
}

// ==== seg000:0xd178 sinMul ====
int16 sinMul(int16 angle, int16 value) { /* Original: sinX(angle,x). Fixed-point sine lookup multiplied by value. */
    /* Sine table values are fixed-point; fixedMulQ14 applies the scale. */
    return fixedMulQ14(sine(angle), value);
}

// ==== seg000:0xd190 cosMul ====
int16 cosMul(int16 angle, int16 value) { /* Original: cosX(angle,x). Cosine via sine phase shift. */
    enum { WORD_DEGREES_QUARTER_TURN = 0x4000 };
    return sinMul(angle + WORD_DEGREES_QUARTER_TURN, value);
}

#ifndef NO_ASM
/* Nothing calls this */
// ==== seg000:0xd1a6 ====
int16 signExtendByte(int16 value) {
    if ((uint8)value < 0x80) {
        value = (uint8)value;
    } else {
        value = (uint8)value - 0x100;
    }
    return value;
}
#endif

// ==== seg000:0xd1c8 ====
int16 signOf(int16 value) { /* Original: sgn(x). Return -1, 0, or 1. */
    if (value == 0) {
        return 0;
    }
    if (value > 0) {
        return 1;
    }
    return -1;
}

void seedRng(void) {
    if (g_inputDisabled == 0) {
        g_rngSeedWord = getTimeOfDay();
    }
    srand(g_rngSeedWord);
}

#define RAND_SCALE_SHIFT 15

// ==== seg000:0xd200 randomRange ====
int16 randomRange(int16 maxVal) { /* Original: rnd(Max). Deterministic ((int32)Max * rand()) >> 15 range scaling. */
    return (int16)(((int32)rand() * (int32)maxVal) >> RAND_SCALE_SHIFT);
}

// ==== seg000:0xd21e ====
int16 readAxisInput(int16 axisIdx) {
    int16 value;

    if (g_inputDisabled) {
        value = 0;
    } else {
        value = ((commonInfo->setupUseJoy) ? misc_readJoystick(axisIdx) : 0) + g_axisInputAccum[axisIdx];
    }
    return value;
}
