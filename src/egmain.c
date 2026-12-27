// seg000 debug code (/Zi)
#include "eg3dview.h"
#include "egcode.h"
#include "egdata.h"
#include "egframe.h"
#include "egmath.h"
#include "egtypes.h"
#include "offsets.h"
#include "pointers.h"
#include "log.h"
#include "slot.h"
#include "const.h"
#include "comm.h"

#include <dos.h>
#include <conio.h>
#include <bios.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

uint8 g_dacSupported = 0;
uint8 exitCode = 0x81;
int16 gfxModeUnset = 0;
uint16 f15DgtlResult = 0;
/* The world's files. egame copies the name of the theater's over the first. */
char *regnStr = (char *)"regn.xxx";
const char *scenarioPlh[8] = {
    "lb.xxx", "pg.xxx", "vn.xxx", "me.xxx",
    "nc.xxx", "ce.xxx", "jp.xxx", "na.xxx"};

/* Private helpers for this translation unit. */
void drawCockpit();
void runGameSession();
void gfxInit();

// ==== seg000:0x10 ====
int main(void) {
    uint16 FAR *commPtr;
    int16 unused;

    (void)unused;

    log_set_app("egame");
    FP_SEG(commPtr) = SEG_LOWMEM;
    FP_OFF(commPtr) = OFF_IACA_START;
#ifdef DEBUG
    /* DEBUG-only: normalize commonInfo to (commSeg-1):0x10 -- physically IDENTICAL
       to commSeg:0 for every field access, but makes the copy-prot reads at
       commonInfo-4 / commonInfo-2 alias the durable COMM MCB magic that f15.com
       writes at (commSeg-1):0x0C / 0x0E (see f15.c). With the release form
       (FP_OFF=0) those reads wrap to commSeg:0xFFFC, which egame clobbers during
       init, so the in-game copy-prot check fails ~frame 256+ and kills the game.
       Release keeps the original form (adding the -1 would break verify). */
    FP_SEG(commonInfo) = *commPtr - 1;
    FP_OFF(commonInfo) = 0x10;
#else
    FP_SEG(commonInfo) = *commPtr;
    FP_OFF(commonInfo) = 0;
#endif
    FP_SEG(gameVars) = *commPtr;
    FP_OFF(gameVars) = COMM_GAMEDATA_OFFSET;
    Log(("main: commonInfo=%04x:%04x gameVars=%04x:%04x", FP_SEG(commonInfo), FP_OFF(commonInfo), FP_SEG(gameVars), FP_OFF(gameVars)));
    LogInfo(("SIG@startup: commonInfo-4/-2 (=MCB magic now) = %04x/%04x",
             *(int16 FAR *)((char FAR *)commonInfo - 4), *(int16 FAR *)((char FAR *)commonInfo - 2)));
    setupOverlaySlots(commonInfo->gfxOvlAddr);
    setupOverlaySlots(commonInfo->miscOvlAddr);
    setupOverlaySlots(commonInfo->sndOvlAddr);
    hercMode = commonInfo->setupMono;
    gfxModeUnset = commonInfo->gfxModeNum == 0;
    installCBreakHandler();
    if (commonInfo->setupUseJoy == 1) {
        copyJoystickData(commonInfo->joyData);
    } else {
        joyAxes[0] = joyAxes[1] = 0x80;
    }
    gfxInit();
    gfx_initOverlay();
    gfx_setMonoFlag(commonInfo->setupMono);
    if (gameVars->theater < THEATER_VIETNAM) {
        gfx_setFadeSteps(12);
    } else {
        gfx_setFadeSteps(16);
    }
    gfxBufSeg = commonInfo->gfxInitResult;
    setupInstrumentLayoutFar();
    drawCockpit();
    runGameSession();
    if (commonInfo->setupUseJoy == 1) {
        saveJoystickData(commonInfo->joyData);
    }
    restoreCbreakHandler();
    if (exitCode == 0) {
        callRegsSet.h.ah = 0;
        callRegsSet.h.al = 3;
        int86(IRQ_VIDEO, &callRegsSet, &callRegsSet);
    }
    LogInfo(("main: EXITING with code %d, tick=%d", exitCode, frameTick));
    exit(exitCode);
}

// ==== seg000:0x147 ====
void drawCockpit() {
    initMissionStrings();
    load15Flt3d3();
    strcpy(regnStr, scenarioPlh[gameVars->theater]);
    loadRegion3D();
    f15DgtlResult = loadF15DgtlBin();
    g_horizonGroundColor = g_world3dData[47];
    if ((g_dacSupported = gfx_getModeFlag()) != 0) {
        setupDac();
    }
    gfx_setDac(1);
    gfx_waitRetrace();
    if (gfx_getModecode() == GFX_MODE_VGA) {
        openShowPic("256pit.PIC", 1);
    } else {
        openShowPic("cockpit.PIC", 1);
    }
    gfx_copyRect(1, 0, 96, 0, 0, 96, 320, 104);
    gfx_copyRect(1, 0, 96, 2, 0, 96, 320, 104);
}

// ==== seg000:0x211 ====
void runGameSession() {
    FP_OFF(g_disketteMotorOffPtr) = OFF_BDA_FLOPPYMOTOR; // floppy motor runtime in bda???
    FP_SEG(g_disketteMotorOffPtr) = 0;
    if (*g_disketteMotorOffPtr > 1) {
        *g_disketteMotorOffPtr = 1;
    }
    audio_shutdown();
    audio_setup(*(int16 FAR *)(OFF_IACA_UNK), f15DgtlResult);
#ifdef NO_ASM
    /* The shared C timer ISR has no built-in per-tick game work; register
     * egAdvanceFrameTick (frame-pacing tick + DAC colour-cycle) before
     * installing it. shared/timer.asm does this inline, so verify-only. */
    setTimerTickHook(egAdvanceFrameTick);
#endif
    setTimerIrqHandler();
    if (commonInfo->setupUseJoy == 0) {
        setInt9Handler();
    }
    runGameLoop();
    moveDataFar();
    if (commonInfo->setupUseJoy == 0) {
        restoreInt9Handler();
    }
    gfx_setDacAnimCount(1);
    waitFrameSync(2);
    restoreTimerIrqHandler();
    audio_shutdown();
}

#ifndef NO_ASM
/* These replace the library's, which would split the command line and copy the environment */
// ==== seg000:0x0294 ====
void _setargv(void) {
}

// ==== seg000:0x0297 ====
void _setenvp(void) {
}
#endif

// ==== seg000:0x29a ====
void gfxInit() {
    int16 var_2;
    gfx_allocPage(0);
    var_2 = gfx_allocPage(1);
    gfx_storeBufPtr(var_2, 1);
    gfx_storeBufPtr(commonInfo->gfxInitResult, 2);
}
