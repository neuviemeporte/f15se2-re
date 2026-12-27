// seg000 optimized code (/Ot)
#include "egcode.h"
#include "egdata.h"
#include "egsphere.h"
#include "egtypes.h"
#include "offsets.h"
#include "pointers.h"
#include "log.h"
#include "slot.h"
#include "const.h"

#include <dos.h>
#include <memory.h>

int16 unusedPageDesc[11] = {1, 0, 0, 319, 199, 0, 15, 4, 0, 0, 0};
int16 g_sphereColor = 0xC4;
int16 g_viewCenterX = 160;
int16 g_viewCenterY = 100;
/* g_sphereRingTable: 16-entry seed table copied into g_globeBufferRadii and then offset to
   drive the 3D-sphere/horizon ring radii (egsphere.c). */
extern const int16 g_sphereRingTable[16] = {
    0, 2, 3, 4, 6, 8, 0x0B, 0x0F, 0x14, 0x1B, 0x24, 0x30, 0x40, 0x57, 0x77, 0xA4};
int16 unusedSphereState[2] = {0, 0};

// ==== seg000:0x0334 ====
void drawProjectionSphere(int16 skyColor) {
    int16 radiusScale; // on-screen radius scale of the sphere
    int16 ringIx;      // ring/loop index
    // The two endpoints of each ring's projected silhouette edge, one entry
    // per ring boundary. (rearX,rearY) and (foreX,foreY) are paired into quads.
    int16 rearX[17];  // edge endpoint A, X screen coords
    int16 rearY[17];  // edge endpoint A, Y screen coords
    int16 foreX[17];  // edge endpoint B, X screen coords
    int16 foreY[17];  // edge endpoint B, Y screen coords
    int16 facePts[8]; // 4-point quad buffer for drawPolygonOutline
    int16 ringRad;    // ring radius temp

    if ((char)g_currentDetailValue < DETAIL_VGA) {
        drawFlatHorizon(skyColor);
        return;
    }
    for (ringIx = 0; ringIx < 16; ringIx++)
        g_globeBufferRadii[ringIx] = g_sphereRingTable[ringIx];
    sphereAngleZ = -g_spherePitch;
    radiusScale = (int16)(((int32)g_sphereRadius << 8) / (int32)(g_sphereDistZ < 0x200 ? 0x200 : g_sphereDistZ));
    if (g_extraScaleShift != 0) {
        radiusScale <<= g_extraScaleShift;
    }
    if (g_halfScaleRender != 0) {
        radiusScale >>= 1;
    }
    {
        register int16 i;
        register int16 j;
        for (ringIx = 0; ringIx < 17; ringIx++) {
            if (ringIx < 16) {
                ringRad = g_globeBufferRadii[ringIx] + radiusScale;
            } else {
                ringRad = 0x5848;
            }
            i = fixedMulQ14(-0x5848, g_sphereRoll);
            j = fixedMulQ14(ringRad, sphereAngleZ);
            rearX[ringIx] = (g_viewCenterX + i) - j;
            foreX[ringIx] = -i + g_viewCenterX - j;
            i = fixedMulQ14(ringRad, g_sphereRoll);
            j = fixedMulQ14(-0x5848, sphereAngleZ);
            rearY[ringIx] = -(i - ((i + j) >> 2) + j) + g_viewCenterY;
            foreY[ringIx] = (((i - j) >> 2) + g_viewCenterY) - i + j;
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
        drawPolygonOutline(g_sphereColor, 4, facePts, ringIx + 0x60);
        ringIx++;
    } while (ringIx < 16);
    g_globeBufferRadii[0] = g_viewPosZ / 0x200;
    ringIx = 1;
    do {
        g_globeBufferRadii[ringIx] = g_viewPosZ / ((16 - ringIx) * 0x20) - g_globeBufferRadii[0];
        ringIx++;
    } while (ringIx < 16);
    g_globeBufferRadii[0] = 0;
    {
        register int16 i;
        register int16 j;
        for (ringIx = 0; ringIx < 17; ringIx++) {
            if (ringIx < 16) {
                ringRad = radiusScale - g_globeBufferRadii[ringIx];
            } else {
                ringRad = -0x5848;
            }
            i = fixedMulQ14(-0x5848, g_sphereRoll);
            j = fixedMulQ14(ringRad, sphereAngleZ);
            rearX[ringIx] = (g_viewCenterX + i) - j;
            foreX[ringIx] = -i + g_viewCenterX - j;
            i = fixedMulQ14(ringRad, g_sphereRoll);
            j = fixedMulQ14(-0x5848, sphereAngleZ);
            rearY[ringIx] = -(i - ((i + j) >> 2) + j) + g_viewCenterY;
            foreY[ringIx] = (((i - j) >> 2) + g_viewCenterY) - i + j;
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
        drawPolygonOutline(g_sphereColor, 4, facePts, ringIx + 0x70);
        ringIx++;
    } while (ringIx < 16);
}
