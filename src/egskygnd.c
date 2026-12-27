// seg000 optimized code (/Ot)
#include "egcode.h"
#include "egdata.h"
#include "egskygnd.h"
#include "egtypes.h"
#include "offsets.h"
#include "pointers.h"
#include "log.h"
#include "slot.h"
#include "const.h"

#include <dos.h>
#include <memory.h>

int16 unusedPageDesc[11] = {1, 0, 0, 319, 199, 0, 15, 4, 0, 0, 0};
int16 horizonFillColor = 0xC4;
int16 viewCenterX = 160;
int16 viewCenterY = 100;
/* How far each ring of the sky is above the horizon. Those of the ground depend on the altitude. */
extern const int16 horizonSkyRadiuses[16] = {
    0, 2, 3, 4, 6, 8, 0x0B, 0x0F, 0x14, 0x1B, 0x24, 0x30, 0x40, 0x57, 0x77, 0xA4};
int16 unusedHorizonState[2] = {0, 0};

// ==== seg000:0x0334 ====
void drawHorizonGradient(int16 skyColor) {
    int16 radiusScale; // where the horizon is on the screen, from the pitch
    int16 ringIx;      // ring/loop index
    // The two endpoints of each ring's projected silhouette edge, one entry
    // per ring boundary. (rearX,rearY) and (foreX,foreY) are paired into quads.
    int16 rearX[17];  // edge endpoint A, X screen coords
    int16 rearY[17];  // edge endpoint A, Y screen coords
    int16 foreX[17];  // edge endpoint B, X screen coords
    int16 foreY[17];  // edge endpoint B, Y screen coords
    int16 facePts[8]; // 4-point quad buffer for fillPolygon
    int16 ringRad;    // ring radius temp

    if ((char)graphicsDetails < DETAIL_VGA) {
        drawFlatHorizon(skyColor);
        return;
    }
    for (ringIx = 0; ringIx < 16; ringIx++)
        horizonRadiuses[ringIx] = horizonSkyRadiuses[ringIx];
    negSinOfRoll = -rotSinRoll;
    radiusScale = (int16)(((int32)rotSinPitch << 8) / (int32)(rotCosPitch < 0x200 ? 0x200 : rotCosPitch));
    if (extraScaleShift != 0) {
        radiusScale <<= extraScaleShift;
    }
    if (halfScaleRender != 0) {
        radiusScale >>= 1;
    }
    {
        register int16 i;
        register int16 j;
        for (ringIx = 0; ringIx < 17; ringIx++) {
            if (ringIx < 16) {
                ringRad = horizonRadiuses[ringIx] + radiusScale;
            } else {
                ringRad = 0x5848;
            }
            i = fixedMulQ15Round(-0x5848, rotCosRoll);
            j = fixedMulQ15Round(ringRad, negSinOfRoll);
            rearX[ringIx] = (viewCenterX + i) - j;
            foreX[ringIx] = -i + viewCenterX - j;
            i = fixedMulQ15Round(ringRad, rotCosRoll);
            j = fixedMulQ15Round(-0x5848, negSinOfRoll);
            rearY[ringIx] = -(i - ((i + j) >> 2) + j) + viewCenterY;
            foreY[ringIx] = (((i - j) >> 2) + viewCenterY) - i + j;
        }
    }
    ringIx = 0;
    do {
        facePts[0] = rearX[ringIx];
        facePts[1] = rearY[ringIx];
        facePts[2] = foreX[ringIx];
        facePts[3] = foreY[ringIx];
        facePts[4] = foreX[ringIx + 1];
        facePts[5] = foreY[ringIx + 1];
        facePts[6] = rearX[ringIx + 1];
        facePts[7] = rearY[ringIx + 1];
        fillPolygon(horizonFillColor, 4, facePts, ringIx + 0x60);
        ringIx++;
    } while (ringIx < 16);
    horizonRadiuses[0] = viewPosZ / 0x200;
    ringIx = 1;
    do {
        horizonRadiuses[ringIx] = viewPosZ / ((16 - ringIx) * 0x20) - horizonRadiuses[0];
        ringIx++;
    } while (ringIx < 16);
    horizonRadiuses[0] = 0;
    {
        register int16 i;
        register int16 j;
        for (ringIx = 0; ringIx < 17; ringIx++) {
            if (ringIx < 16) {
                ringRad = radiusScale - horizonRadiuses[ringIx];
            } else {
                ringRad = -0x5848;
            }
            i = fixedMulQ15Round(-0x5848, rotCosRoll);
            j = fixedMulQ15Round(ringRad, negSinOfRoll);
            rearX[ringIx] = (viewCenterX + i) - j;
            foreX[ringIx] = -i + viewCenterX - j;
            i = fixedMulQ15Round(ringRad, rotCosRoll);
            j = fixedMulQ15Round(-0x5848, negSinOfRoll);
            rearY[ringIx] = -(i - ((i + j) >> 2) + j) + viewCenterY;
            foreY[ringIx] = (((i - j) >> 2) + viewCenterY) - i + j;
        }
    }
    ringIx = 0;
    do {
        facePts[0] = rearX[ringIx];
        facePts[1] = rearY[ringIx];
        facePts[2] = foreX[ringIx];
        facePts[3] = foreY[ringIx];
        facePts[4] = foreX[ringIx + 1];
        facePts[5] = foreY[ringIx + 1];
        facePts[6] = rearX[ringIx + 1];
        facePts[7] = rearY[ringIx + 1];
        fillPolygon(horizonFillColor, 4, facePts, ringIx + 0x70);
        ringIx++;
    } while (ringIx < 16);
}
