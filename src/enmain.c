/* enmain.c — main/init */
#include "slot.h"
#include <dos.h>
#include "offsets.h"
#include "log.h"
#include "shared/common.h"
#include <stdlib.h>
#include "endtypes.h"
#include "endata.h"
#include "enaward.h"
#include "endbrf.h"
#include "eninput.h"
#include "enworld.h"

int16 mcgaVgaDisplayOn;

/* Private helpers for this translation unit. */
void initGraphics(void);
void checkQuitFlag(void);

int main(void) {
    uint16 FAR *sharedPtr;
    int16 spriteSize, auxiliaryBufferSize;
    uint16 vgaSize; /* never used, VGA_BUF_SIZE is passed directly */
    uint8 waitLoop; /* never used, start has it for the splash screen */
    register int16 commSegment;

    (void)vgaSize;
    (void)waitLoop;

    log_set_app("end");
    FP_SEG(sharedPtr) = SEG_LOWMEM;
    FP_OFF(sharedPtr) = OFF_IACA_START;
    commSegment = *sharedPtr;
    FP_SEG(commonInfo) = commSegment;
    FP_OFF(commonInfo) = 0;
    FP_SEG(gameVars) = commSegment;
    FP_OFF(gameVars) = COMM_GAMEDATA_OFFSET;
    setupOverlaySlots(commonInfo->gfxOvlAddr);
    setupOverlaySlots(commonInfo->miscOvlAddr);
    misc_clearKeyFlags();
    clearKeybuf();
    hercMode = (char)commonInfo->setupMono;
    installCBreakHandler();
    initGraphics();
    if (commonInfo->setupUseJoy == 1) {
        loadJoystickData(commonInfo->joyData);
    } else {
        joyAxes[0] = joyAxes[1] = JOY_CENTER;
    }
    loadWorld();
    auxiliaryBufferSize = gfx_getAuxBufSize();
    spriteSize = gfx_getBufSize();
    auxGfxBufferSegment = allocBuffer(auxiliaryBufferSize);
    if (mcgaVgaDisplayOn == 1) {
        vgaBackSeg = allocBuffer(VGA_BUF_SIZE);
        vgaBackScreenSeg = vgaBackSeg;
        vgaBufOffset = 0;
    }
    spriteBitmapSegment = allocBuffer(spriteSize);
    endSide = 3;
    if (commonInfo->landingType == LANDING_EJECTED) {
        findEndTerritory();
    }
    clearKeybuf();
    runDebriefing();
    checkQuitFlag();
    clearKeybuf();
    showPostMissionAwards();
    restoreCBreakHandler();
    exit(EXIT_DEBRIEF);
}

void checkQuitFlag(void) {
    if (cbreakHit != 0) {
        cleanup();
        restoreCBreakHandler();
        exit(0);
    }
}

void initGraphics(void) {
    /* Never used. Their size fits the unused registers of start's initGraphics and the page segment
     * of egame's gfxInit. */
    union REGS regs;
    int16 pageSeg;

    (void)regs;
    (void)pageSeg;
    seedRandom();
    gfx_setPageN(0);
    gfx_allocPage(0);
    gfx_nop53(0);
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
    intDispatch(INT_VIDEO, &regs, &regs);
    misc_clearKeyFlags();
}
