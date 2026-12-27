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
/* The main view. mapViewParams and targetViewParams are the ones of the panels. */
struct PageDesc viewParamsMain = {0, TEXTMODE_VIEW, 2, 0, 0, 0, 1, 0, 111, 0, 319};
struct PageDesc *viewParams = &viewParamsMain;

/* unusedRenderToggle: a one-byte toggle flag (eg3dview flips it each call). */
uint8 unusedRenderToggle = 0;
/* Colour-remap palettes, selectColorLut() copies one of them into colorLut */
extern const uint8 colorPalettes[4][16] = {
    {0x0, 0x1, 0x2, 0x3, 0x4, 0x0, 0x6, 0x7, 0x8, 0x9, 0xA, 0xB, 0xC, 0xD, 0xE, 0xF},
    {0xF, 0x1, 0x8, 0x0, 0x0, 0x3, 0x0, 0x8, 0x8, 0x9, 0x7, 0x7, 0x7, 0xD, 0x7, 0x3},
    {0xC, 0x0, 0x6, 0x0, 0x4, 0x0, 0x4, 0x6, 0x6, 0x0, 0xC, 0xC, 0xC, 0xD, 0xC, 0xC},
    {0x4, 0x3, 0x4, 0x4, 0x4, 0x4, 0x4, 0x4, 0x4, 0x4, 0x3, 0x4, 0x4, 0x4, 0x4, 0x4}};

void loadRegion3D() {
    load3DAll();
}

// ==== seg000:0x21ca ====
//
void render3DView(int16 heading, int16 pitch, int16 bank, int32 worldX, int32 worldY, int32 worldZ, int16 clipLeft, int16 clipTop, int16 clipWidth, int16 clipHeight) {
    viewParams->clipTop = clipTop;
    viewParams->clipBottom = clipTop + clipHeight - 1;
    viewParams->clipLeft = clipLeft;
    viewParams->clipRight = clipLeft + clipWidth - 1;
    viewParams->page = gfx_getDisplayPage() & 0xFF;
    waitTimerTicks(frameSyncWait);
    viewParams->color = colorLut[skyFillNo];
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
    memcpy(colorLut, colorPalettes[idx], 16);
}

// ==== seg000:0x3224 ====
