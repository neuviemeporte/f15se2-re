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
   through the g_viewParams/567/568 near-pointers; same field layout as the g_pageFront
   descriptors ([1]=mode, [2]=fill color, [7..10]=clip rect / page base). */
int16 buf6data_4[11] = {0, 2, 2, 0, 0, 0, 1, 0, 111, 0, 319};
int16 *g_viewParams = buf6data_4;

/* g_renderPageToggle: a one-byte toggle flag (eg3dview flips it each call). */
uint8 g_renderPageToggle = 0;
/* g_colorPalettes: four 16-entry colour-remap palettes; loadColorPalette(idx) copies
   the idx'th 16-byte record into colorLut[0..15]. */
extern const uint8 g_colorPalettes[64] = {
    0x0, 0x1, 0x2, 0x3, 0x4, 0x0, 0x6, 0x7, 0x8, 0x9, 0xA, 0xB, 0xC, 0xD, 0xE, 0xF,
    0xF, 0x1, 0x8, 0x0, 0x0, 0x3, 0x0, 0x8, 0x8, 0x9, 0x7, 0x7, 0x7, 0xD, 0x7, 0x3,
    0xC, 0x0, 0x6, 0x0, 0x4, 0x0, 0x4, 0x6, 0x6, 0x0, 0xC, 0xC, 0xC, 0xD, 0xC, 0xC,
    0x4, 0x3, 0x4, 0x4, 0x4, 0x4, 0x4, 0x4, 0x4, 0x4, 0x3, 0x4, 0x4, 0x4, 0x4, 0x4};

void loadRegion3D() {
    load3DAll();
}

// ==== seg000:0x21ca ====
//
void render3DView(int16 camX, int16 camY, int16 camZ, int32 worldX, int32 worldY, int32 worldZ, int16 clipLeft, int16 clipTop, int16 clipWidth, int16 clipHeight) {
    g_viewParams[7] = clipTop;
    g_viewParams[8] = clipTop + clipHeight - 1;
    g_viewParams[9] = clipLeft;
    g_viewParams[10] = clipLeft + clipWidth - 1;
    *g_viewParams = gfx_getDisplayPage() & 0xFF;
    waitFrameSync(g_frameSyncWait);
    g_viewParams[2] = colorLut[skyFillNo];
    setup3DTransform(g_viewParams, camX, camY, camZ, 0, 0, (int16)worldZ, 1);
    projectObjects(camX, camY, worldX, worldY, worldZ);
    updateTargetLock();
    rasterize3DWorld();
    drawHudWorldOverlay();
    g_renderPageToggle ^= 1;
}

// ==== seg000:0x2278 ====
void waitFrameSync(int16 frames) {
    uint8 targetTick;
    if (frames > 0) {
        targetTick = (uint8)frames + g_timerTickByte;
#ifdef DEBUG
        {
            uint32 spins = 0;
            uint8 start = g_timerTickByte;
            while (targetTick != g_timerTickByte) {
                if (++spins > 3000000UL) {
                    LogWarn(("12278: SPIN TIMEOUT arg=%d want=%d cur=%d start=%d (ISR frozen?)", frames, (int16)targetTick, (int16)g_timerTickByte, (int16)start));
                    break;
                }
            }
        }
#else
        while (targetTick != g_timerTickByte) {}
#endif
    }
}

// ==== seg000:0x229a loadColorPalette ====
void loadColorPalette(int16 idx) {
    memcpy(colorLut, g_colorPalettes + idx * 16, 16);
}

// ==== seg000:0x3224 ====
