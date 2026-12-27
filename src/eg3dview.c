// seg000 optimized code (/Ot)
#include "eg3dload.h"
#include "eg3dmap.h"
#include "eg3dproj.h"
#include "eg3dview.h"
#include "egdata.h"
#include "egtarget.h"
#include "egtypes.h"
#include "offsets.h"
#include "pointers.h"
#include "log.h"
#include "slot.h"
#include "const.h"

#include <dos.h>
#include <memory.h>

int16 unusedViewState[3] = {0, 0, 0};
/* Three more 11-word page/viewport descriptors (sub-window regions) reached
   through viewParams, mapViewParams and targetViewParams; same field layout as the
   pageFront descriptors ([1]=mode, [2]=fill color, [7..10]=clip rect / page base). */
int16 viewParamsMain[11] = {0, 2, 2, 0, 0, 0, 1, 0, 111, 0, 319};
int16 *viewParams = viewParamsMain;

/* unusedRenderToggle: a one-byte toggle flag (eg3dview flips it each call). */
uint8 unusedRenderToggle = 0;
/* colorPalettes: four 16-entry colour-remap palettes; selectColorLut(idx) copies
   the idx'th 16-byte record into colorLut[0..15]. */
extern const uint8 colorPalettes[64] = {
    0x0, 0x1, 0x2, 0x3, 0x4, 0x0, 0x6, 0x7, 0x8, 0x9, 0xA, 0xB, 0xC, 0xD, 0xE, 0xF,
    0xF, 0x1, 0x8, 0x0, 0x0, 0x3, 0x0, 0x8, 0x8, 0x9, 0x7, 0x7, 0x7, 0xD, 0x7, 0x3,
    0xC, 0x0, 0x6, 0x0, 0x4, 0x0, 0x4, 0x6, 0x6, 0x0, 0xC, 0xC, 0xC, 0xD, 0xC, 0xC,
    0x4, 0x3, 0x4, 0x4, 0x4, 0x4, 0x4, 0x4, 0x4, 0x4, 0x3, 0x4, 0x4, 0x4, 0x4, 0x4};

void loadRegion3D() {
    load3DAll();
}

// ==== seg000:0x21ca ====
//
void render3DView(int16 heading, int16 pitch, int16 bank, int32 worldX, int32 worldY, int32 worldZ, int16 clipLeft, int16 clipTop, int16 clipWidth, int16 clipHeight) {
    viewParams[7] = clipTop;
    viewParams[8] = clipTop + clipHeight - 1;
    viewParams[9] = clipLeft;
    viewParams[10] = clipLeft + clipWidth - 1;
    *viewParams = gfx_getDisplayPage() & 0xFF;
    waitTimerTicks(frameSyncWait);
    viewParams[2] = colorLut[skyFillNo];
    beginScene(viewParams, heading, pitch, bank, 0, 0, (int16)worldZ, 1);
    drawTerrainObjects(heading, pitch, worldX, worldY, worldZ);
    updateTargetsAndDrawObjects();
    drawQueuedObjects();
    drawHudAndResolveGunfire();
    unusedRenderToggle ^= 1;
}

// ==== seg000:0x2278 ====
void waitTimerTicks(int16 frames) {
    uint8 targetTick;
    if (frames > 0) {
        targetTick = (uint8)frames + timerTickByte;
#ifdef DEBUG
        {
            uint32 spins = 0;
            uint8 start = timerTickByte;
            while (targetTick != timerTickByte) {
                if (++spins > 3000000UL) {
                    LogWarn(("12278: SPIN TIMEOUT arg=%d want=%d cur=%d start=%d (ISR frozen?)", frames, (int16)targetTick, (int16)timerTickByte, (int16)start));
                    break;
                }
            }
        }
#else
        while (targetTick != timerTickByte) {}
#endif
    }
}

// ==== seg000:0x229a selectColorLut ====
void selectColorLut(int16 idx) {
    memcpy(colorLut, colorPalettes + idx * 16, 16);
}

// ==== seg000:0x3224 ====
