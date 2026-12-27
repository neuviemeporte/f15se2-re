// seg000 optimized code (/Ot)
#include "inttype.h"
#include "eg3dcam.h"
#include "eg3dload.h"
#include "eg3dmap.h"
#include "egcode.h"
#include "egdata.h"
#include "egmath.h"
#include "egdraw.h"
#include "egtypes.h"
#include "pointers.h"
#include "log.h"
#include "slot.h"
#include "const.h"

#include <dos.h>
#include <memory.h>

/* Never set, so always 0 */
int16 chaseViewPitch;

/* 15FLT.3D3 starts with a word nobody needs and the offsets of its shapes */
static int16 fileHeaderWord;
static int16 sharedShapeOffsets[32];
static size_t offsetCount;
/* The camera that follows a target */
static int16 trkRange;
static int16 trackBearing;
static int16 trackSize;
static int16 trackCamRollAngle;
static int16 trackCamPitch;
static int16 trackZoom;
static int16 seedNumber;

uint8 extraScaleShift = 0;
char aircraftModelFile[] = "15FLT.xxx";

// ==== seg000:0xc8de ====

void loadAircraftModels() {
    int16 bytesLeft, chunkSize;
    struct SREGS segs;
    char FAR *modelPtr;
    replaceExtension(aircraftModelFile, ".3D3");
    diskFilePtr = fopen(aircraftModelFile, "rb");
    if (diskFilePtr == NULL) {
        showLoadError("Open Error on *.3D3");
        return;
    }
    fread(&fileHeaderWord, 2, 1, diskFilePtr);
    fread(&offsetCount, 2, 1, diskFilePtr);
    fread(sharedShapeOffsets, 2, offsetCount, diskFilePtr);
    fread(&bytesLeft, 2, 1, diskFilePtr);
    segread(&segs);
    modelPtr = aircraftModels;
    Log(("loadAircraftModels: DS=%04x dest=%04x:%04x", segs.ds, FP_SEG(modelPtr), FP_OFF(modelPtr)));
    while (bytesLeft > 0) {
        chunkSize = bytesLeft <= 0x800 ? bytesLeft : 0x800;
        fread(scratchBuf, 1, chunkSize, diskFilePtr);
        movedata(segs.ds, PTR_OFF(scratchBuf), FP_SEG(modelPtr), FP_OFF(modelPtr), chunkSize);
        bytesLeft -= 0x800;
        FP_OFF(modelPtr) += 0x800;
    }
    fclose(diskFilePtr);
}

void drawWorldObject(int16 shapeId, int32 worldX, int32 worldY, int16 altitude, int16 objYaw, int16 objPitch, int16 objRoll, int16 scaleShift) {
    int16 dataOff;
    struct PageDesc *drawPg;
    int32 relX;
    char rightShift;
    int16 relHeight;
    int32 relY;
    dataOff = shapeDataOffset(shapeId);
    drawPg = (currentBufPage == 0) ? pageFront : pageBack;
    relX = worldX - playerJetFinePosX;
    relY = worldY + playerJetFinePosY - DRAW_WORLD_SIZE;
    relHeight = altitude - scaledAltitude;
    if ((curViewNo & VIEWF_EXTERNAL) != 0) {
        relX += playerJetFinePosX - camWorldX;
        relY += camWorldY - playerJetFinePosY;
        relHeight += scaledAltitude - camWorldZ;
    }
    scaleShift = (halfScaleRender != 0) ? (scaleShift - 2) : (scaleShift - 3);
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
            drawOrQueueObject(world3dData + dataOff, -objYaw, objPitch, objRoll, (int16)relX, -(int16)relY, altitude != 0);
        }
    }
}

// ==== seg000:0xcb42 ====
void drawTargetView(int16 shapeId, int16 mapX, int16 mapY, int16 altitude, int16 objYaw, int16 objPitch, int16 objRoll, int16 mode, int16 shift) {
    int16 horizonY, radius, horizonColor, modelOffset, pitch, objGroup, vertOffset, viewRange, bearing, headingDelta, relX, relY, relZ;
    char modelGroup;
    int16 unusedL;

    (void)unusedL;

    targetPanelShown = 1;
    if (mode == 1 && graphicsDetails == DETAIL_LOW && (uint8)gfxModeUnset != 0 && (frameTick & 3) != 0) {
        return;
    }

    modelOffset = shapeDataOffset(shapeId);
    if (currentBufPage == 0) {
        targetViewParams->page = 0;
    } else {
        targetViewParams->page = 1;
    }

    if (mode < 2) {
        trackCamRollAngle = 0;
        relX = mapX - jetCoarsePosX;
        relY = mapY - jetCoarsePosY;
        relZ = (int16)(altitude - scaledAltitude) >> WORLD_COORD_SHIFT;
        bearing = computeBearing(relX, -relY);
        pitch = computeBearing(relZ, rangeApprox(relX, relY));
        viewRange = rangeApprox(relZ, rangeApprox(relX, relY));

        if (mode == 1) {
            trkRange = viewRange;
            trackSize = (viewRange >> 4) + 400;
            trackZoom = (trackSize << 5) / (viewRange + 1);
            viewRange = trackSize << 2;
            trackBearing = bearing;
            trackCamPitch = pitch;
        } else {
            trackZoom = (trkRange << 5) / (viewRange + 1);
            if (trackZoom > 0x100) {
                trackZoom = 0x100;
            }
            if (trackZoom < 4) {
                trackZoom = 4;
            }
            headingDelta = ((bearing - trackBearing) >> 5) * trackZoom;
            vertOffset = ((pitch - trackCamPitch) >> 5) * trackZoom;
            if (abs(headingDelta) > 0x1000) {
                return;
            }
            if (abs(vertOffset) > 0x1000) {
                return;
            }
            bearing = (headingDelta << 2) + trackBearing;
            pitch = (vertOffset << 2) + trackCamPitch;
            viewRange = (trackSize << 5) / trackZoom << 2;
        }

        radius = cosMul(pitch, viewRange);
        extraScaleShift = 2;
        if (shift < 0) {
            extraScaleShift = shift + 2;
            shift = 0;
        }
        relX = sinMul(bearing, radius) >> shift;
        relY = -(cosMul(bearing, radius)) >> shift;
        relZ = sinMul(pitch, viewRange) >> shift;
    } else {
        relX = (mapX - jetCoarsePosX) << 4;
        relY = (mapY - jetCoarsePosY) << 4;
        relZ = (int16)(altitude - scaledAltitude) >> 1;
        trackBearing = ourHeading;
        trackCamPitch = chaseViewPitch;
        trackCamRollAngle = ourRoll;
        trackZoom = 0x20;
        extraScaleShift = 2;
    }
    if (mode == 1 || mode == 3) {
        horizonY = (int16)((int32)trackZoom * (int32)(trackCamPitch >> 2) >> 5) + 156;
        if (horizonY < TARGET_PANEL_Y1 || trackCamPitch < (int16)0xe800) {
            horizonY = TARGET_PANEL_Y1;
        }
        if (horizonY > TARGET_PANEL_Y2 || trackCamPitch > 0x1800) {
            horizonY = TARGET_PANEL_Y2;
        }
        targetViewParams->color = colorLut[COLOR_CYAN];
        if (horizonY != TARGET_PANEL_Y1) {
            fillSpanRect(targetViewParams, TARGET_PANEL_X1, TARGET_PANEL_Y1, TARGET_PANEL_X2, horizonY);
        }
        horizonColor = world3dData[GROUND_COLOR_OFFSET];
        objGroup = unitSideTable[shapeId & OBJECT_ID_MASK];
        if (objGroup & UNITSIDE_PAVED) {
            horizonColor = COLOR_DARKGRAY;
        }
        modelGroup = objGroup & UNITSIDE_KIND_MASK;
        if (modelGroup == TARGETKIND_SHIP || modelGroup == TARGETKIND_OIL_RIG || modelGroup == TARGETKIND_SUB_PEN) {
            horizonColor = COLOR_BLUE;
        }
        targetViewParams->color = colorLut[horizonColor];
        if (horizonY != TARGET_PANEL_Y2) {
            fillSpanRect(targetViewParams, TARGET_PANEL_X1, horizonY, TARGET_PANEL_X2, TARGET_PANEL_Y2);
        }
    }

    skipSharedVertices = 1;
    beginScene(targetViewParams, -trackBearing, trackCamPitch, trackCamRollAngle, 0, 0, 0, 0);
    drawOrQueueObject(world3dData + modelOffset, -objYaw, objPitch, objRoll, relX, -relY, relZ);
    drawQueuedObjects();
    skipSharedVertices = 0;

    if (mode == 1) {
        strcpy(stringBuffer, "BRG ");
        strcat(stringBuffer, itoa((uint16)trackBearing / 0xb6, intStringTmp, 10));
        drawStringActivePage(stringBuffer, 248, 176, COLOR_WHITE);
    }
    extraScaleShift = 0;
}

// ==== seg000:0xcf32 ====
int16 shapeDataOffset(int16 shapeId) {
    if (shapeId & SHAPEF_REGION) {
        return regionShapeOffsets[shapeId & OBJECT_ID_MASK];
    }
    return (int16)(&aircraftModels[sharedShapeOffsets[shapeId]] - world3dData);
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
        if (deltaY > 0) return BEARING_NORTH;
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
    /* Sine table values are fixed-point; fixedMulQ15Round applies the scale. */
    return fixedMulQ15Round(sine(angle), value);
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
    if (inputDisabled == 0) {
        seedNumber = getTimeOfDay();
    }
    srand(seedNumber);
}

#define RAND_SCALE_SHIFT 15

// ==== seg000:0xd200 randomRange ====
int16 randomRange(int16 maxVal) { /* Original: rnd(Max). Deterministic ((int32)Max * rand()) >> 15 range scaling. */
    return (int16)(((int32)rand() * (int32)maxVal) >> RAND_SCALE_SHIFT);
}

// ==== seg000:0xd21e ====
int16 readButton(int16 button) {
    int16 value;

    if (inputDisabled) {
        value = 0;
    } else {
        value = ((commonInfo->setupUseJoy) ? misc_readJoyButton(button) : 0) + buttonKeys[button];
    }
    return value;
}
