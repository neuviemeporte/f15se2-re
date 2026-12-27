/* enmain.c — main/init */
#include "slot.h"
#include <dos.h>
#include "offsets.h"
#include "pointers.h"
#include "log.h"
#include "shared/common.h"
#include <stdlib.h>
#include "endtypes.h"
#include "endata.h"
#include "enaward.h"
#include "enbrief.h"
#include "endbrf.h"
#include "eninput.h"
#include "enworld.h"

/* Private helpers for this translation unit. */
void initGraphics(void);
void checkQuitFlag(void);

int main(void) {
    int16 spriteSize, unused, auxBufSize;
    uint16 FAR *lowmemPtr;
    register int16 commSeg;
    int16 unusedI;

    (void)unused;
    (void)unusedI;

    log_set_app("end");
    FP_SEG(lowmemPtr) = SEG_LOWMEM;
    FP_OFF(lowmemPtr) = OFF_IACA_START;
    commSeg = *lowmemPtr;
    FP_SEG(commonInfo) = commSeg;
    FP_OFF(commonInfo) = 0;
    FP_SEG(gameVars) = commSeg;
    FP_OFF(gameVars) = COMM_GAMEDATA_OFFSET;
    setupOverlaySlots(commonInfo->gfxOvlAddr);
    setupOverlaySlots(commonInfo->miscOvlAddr);
    misc_clearKeyFlags();
    clearKeybuf();
    hercMode = (char)commonInfo->setupMono;
    installCBreakHandler();
    initGraphics();
    if (commonInfo->setupUseJoy == 1) {
        copyJoystickData(commonInfo->joyData);
    } else {
        joyAxes[0] = joyAxes[1] = JOY_CENTER;
    }
    loadWorldStrings();
    auxBufSize = gfx_getAuxBufSize();
    spriteSize = gfx_getBufSize();
    auxGfxBufferSegment = allocBuffer(auxBufSize);
    if (mcgaVgaDisplayOn == 1) {
        vgaBackSeg = allocBuffer(VGA_BUF_SIZE);
        vgaBackScreenSeg = vgaBackSeg;
        vgaBufOffset = 0;
    }
    spriteSheetBufPtr = allocBuffer(spriteSize);
    flightResult = 3;
    if (commonInfo->setupDone == 2) {
        computeMissionResult();
    }
    clearKeybuf();
    debriefMainLoop();
    checkQuitFlag();
    clearKeybuf();
    showPostMissionAwards();
    restoreCbreakHandler();
    exit(EXIT_DEBRIEF);
}

void checkQuitFlag(void) {
    if (cbreakHit != 0) {
        cleanup();
        restoreCbreakHandler();
        exit(0);
    }
}

void initGraphics(void) {
    int16 a, b, c, d, e, f, g, h;
    (void)a;
    (void)b;
    (void)c;
    (void)d;
    (void)e;
    (void)f;
    (void)g;
    (void)h;
    seedRandom();
    gfx_setPageN(0);
    gfx_allocPage(0);
    gfx_getCurPage(0);
    gfx_setMonoFlag(commonInfo->setupMono);
    gfx_setDac(1);
    gfx_storeBufPtr(commonInfo->gfxInitResult, 1);
}

void cleanup(void) {
    union REGS regs;
    if (timerHandlerInstalled == 1) {
        restoreTimerIrqHandler();
    }
    regs.h.ah = 0; // func 0
    regs.h.al = 3; // mode 3 (80x25)
    intDispatch(IRQ_VIDEO, &regs, &regs);
    misc_clearKeyFlags();
}
