#include "inttype.h"
#include "offsets.h"
#include "pointers.h"
#include "comm.h"
#include "gfx.h"
#include "slot.h"
#include "const.h"
#include "log.h"
#include "stcode.h"
#include "stdata.h"
#include "stgen.h"
#include "stmain.h"
#include "stmissn.h"
#include "stpilot.h"
#include "sttypes.h"
#include "shared/common.h"

#include <dos.h>

/* The screen, as passed to the graphics overlay */
struct PageDesc bufPageDesc = {
    0,                    /* page */
    TEXTMODE_TRANSPARENT, /* textMode */
    0x0F,                 /* color */
    0,                    /* bgColor */
    0, 0,                 /* x, y */
    1,                    /* font */
    0, 0, 0, 0            /* clipTop, clipBottom, clipLeft, clipRight */
};
struct PageDesc *bufPtr = &bufPageDesc;

#ifndef NO_ASM
/* not used */
struct PageDesc unusedPageDesc = {
    0,                    /* page */
    TEXTMODE_TRANSPARENT, /* textMode */
    9,                    /* color */
    0,                    /* bgColor */
    0, 0,                 /* x, y */
    1,                    /* font */
    0, 0, 0, 0            /* clipTop, clipBottom, clipLeft, clipRight */
};
struct PageDesc *unusedPagePtr = &unusedPageDesc;
#endif

int main(void) {
    char unusedK[6];
    int16 unusedI0;
    uint16 FAR *sharedPtr;
    int16 initialTheater;
    uint16 spritesSize;
    register bool isPcSpeaker;
    int16 unused, unusedF, unusedI;
    uint16 initialDifficulty;
    uint8 waitLoop;

    (void)unused;
    (void)unusedF;
    (void)unusedI;
    (void)unusedI0;
    (void)unusedK;

    log_set_app("start");
    FP_SEG(freshStart) = SEG_LOWMEM;
    FP_OFF(freshStart) = OFF_IACA_NEEDSPLASH;
    FP_SEG(graphicsInitFlagPtr) = SEG_LOWMEM;
    FP_OFF(graphicsInitFlagPtr) = OFF_IACA_FLAG2;
    FP_SEG(sharedPtr) = SEG_LOWMEM;
    FP_OFF(sharedPtr) = OFF_IACA_START;
    FP_SEG(commonInfo) = *sharedPtr;
    FP_OFF(commonInfo) = 0;
    FP_SEG(gameVars) = *sharedPtr;
    FP_OFF(gameVars) = COMM_GAMEDATA_OFFSET;
    installCBreakHandler();
    setupOverlaySlots(commonInfo->miscOvlAddr);
    setupOverlaySlots(commonInfo->gfxOvlAddr);
    setupOverlaySlots(commonInfo->sndOvlAddr);
    gfx_storeBufPtr(commonInfo->gfxInitResult, 2);
    hercMode = commonInfo->setupMono;
    initGraphics();
    audio_shutdown();
    audio_setup(0, 0);
#ifndef DEBUG_AUTOSTART
    if (*freshStart == 1) {
        gameVars->careerState = 1;
        gameVars->difficulty = 0xffff;
        gameVars->theater = 0xffff;
        gfx_setFadeSteps(5);
        openShowPic("labs.pic", 0);
        gfx_commitPage();
        setTimerIrqHandler();
        for (timerCounter = 0; timerCounter < MPS_TIMEOUT;) {
            if (misc_checkKeyBuf() == 0) {
                misc_getKey();
                break;
            }
        }
        if (timerCounter >= MPS_TIMEOUT) { // key was not pressed, show adv.pic
            gfx_waitRetrace();
            gfx_setFadeSteps(15);
            openShowPic("adv.pic", 0);
            gfx_commitPage();
            gfx_flipPage();
            for (waitLoop = 0; waitLoop < 2; waitLoop++) {
                for (timerCounter = 0; timerCounter < ADV_TIMEOUT;) {
                    if (misc_checkKeyBuf() == 0) {
                        misc_getKey();
                        goto checkEga;
                    }
                }
            }
        }

    checkEga:
        if (commonInfo->gfxModeNum >= GFX_MODE_EGA && (*MAKEFAR(uint8, SEG_BDA, OFF_BDA_EGASWITCH) & EGA_SWITCH_MASK) == EGA_SWITCH_VALUE) {
            if (commonInfo->gfxModeNum != GFX_MODE_EGA) {
                setupOverlaySlots(loadOverlay("egraphic.exe"));
            }
            gfx_waitRetrace();
            showPic640("Title640.Pic");
        } else {
            gfx_setFadeSteps(1);
            gfx_waitRetrace();
            openShowPic("title16.pic", 0);
            gfx_commitPage();
            gfx_setDac(commonInfo->gfxModeNum >= GFX_MODE_VGA ? 4 : 3);
        }
        waitRetraces(4);
        isPcSpeaker = commonInfo->sndOvlName[0] == 'I' || commonInfo->sndOvlName[0] == 'i';
        if (isPcSpeaker != 0) restoreTimerIrqHandler();
        audio_playIntro();
        if (isPcSpeaker == 0) restoreTimerIrqHandler();
        if (commonInfo->gfxModeNum >= GFX_MODE_EGA && (*MAKEFAR(uint8, SEG_BDA, OFF_BDA_EGASWITCH) & EGA_SWITCH_MASK) == EGA_SWITCH_VALUE) {
            gfx_setDac(2);
            getch();
            setupOverlaySlots(commonInfo->gfxOvlAddr); /* restore temporarily shadowed overlay? */
            gfx_waitRetrace();
            gfx_setMode13(commonInfo->setupMono);
        } else {
            gfx_setDac(0);
            getch();
        }
    }
#endif /* !DEBUG_AUTOSTART */

#ifdef DEBUG_AUTOSTART
    /* Auto-start: skip UI, set hardcoded difficulty/theater, go straight to egame */
    /* f15.com normally writes copy-protection magic into the COMM MCB; replicate here */
    *(int16 FAR *)((char FAR *)commonInfo - 4) = COMM_MCB_VALUE_MAGIC1;
    *(int16 FAR *)((char FAR *)commonInfo - 2) = COMM_MCB_VALUE_MAGIC2;
    gameVars->difficulty = DIFFICULTY_ROOKIE; /* starts in the air */
    gameVars->theater = THEATER_LIBYA;
    gameVars->missionReady = 1;
    gameVars->isCampaignMission = 0;
    gameVars->careerState = 0;
    gameVars->rand = 12345;
    commonInfo->startDone = 1;
    joyAxes[0] = joyAxes[1] = JOY_CENTER;
    srand(gameVars->rand);
    loadWorldAndGenerateMission();
#else
    initialDifficulty = gameVars->difficulty;
    initialTheater = gameVars->theater;
    /* A flown mission moves the pilot on to the next theater. After the last one the tour starts over
       at a higher difficulty. */
    if (commonInfo->trainingFlag == 0 && gameVars->careerState == 0 && gameVars->theater < NUM_THEATERS &&
        ++(gameVars->theater) == NUM_THEATERS) {
        gameVars->theater = THEATER_LIBYA;
        if (gameVars->difficulty < MAX_DIFFICULTY) {
            gameVars->difficulty++;
        }
    }

    clearKeybuf();
    if (commonInfo->setupUseJoy == 1) {
        /*
            This data of length 0x14 is copied in su.exe at seg0001(683):d1 from dseg(692):eb4 to COMM:48, then later this copies it from there onto the stack (???)
            1CC2:0CDE     6D 01 6D 01 00 00 00 00 73 01 73 01 00 00 00 00  m.m.....s.s.....\n            1CC2:0CEE     6E 01 6E 01 00 00 00 00 01 00 01 00 00 00 00 00  n.n.............\n        */
        loadJoystickData(commonInfo->joyData);
    } else {
        joyAxes[0] = joyAxes[1] = JOY_CENTER;
    }
    joyReadyDone[0] = 1;
    spritesSize = gfx_getBufSize();
    menuSpritesSeg = allocBuffer(spritesSize);
    selectPilot(*freshStart);
    selectMission();
    gameVars->missionReady = 1;
    gameVars->isCampaignMission = 1;
    gameVars->careerState = 0;
    commonInfo->startDone = 1;
    /* Check if same diff and thea picked as last time */
    if (gameVars->difficulty == initialDifficulty && gameVars->theater == initialTheater && missionPick == -1 && askRepeatMission() != 0)
        goto doSrand;
    gameVars->rand = rand();
doSrand:
    srand(gameVars->rand);
    showDecodingMessage();
    loadWorldAndGenerateMission();
#endif
#ifdef DEBUG_AUTOSTART
    /* Auto-start: skip ONLY the interactive screens (showMissionBriefing briefing and
       the checkDiskA disk prompt). Everything else must run exactly as the
       normal path below -- in particular the f15.spr sprite-sheet load into
       commonInfo->gfxInitResult, which egame reads as gfxBufPtr for the radar /
       tactical-map / HUD sprites. */
    returnStatus[0] = 12;
    restoreCBreakHandler();
    *freshStart = 0;
    gfx_setFadeSteps(8);
    if (gfx_getVal() == 0) {
        openShowPic("f15.spr", 2);
    } else {
        loadPic("f15.spr", commonInfo->gfxInitResult);
    }
    exportWorldToComm("temp.wld");
    commonInfo->landingType = 3;
    commonInfo->missionOutcome = 0;
    commonInfo->enemyMissilesLaunched = 0;
    if (gameVars->missionReady > 1) {
        commonInfo->trainingFlag = 1;
    } else {
        commonInfo->trainingFlag = 0;
    }
    misc_clearKeyFlags();
    clearRect(bufPtr, 0, 0, SCREEN_MAXX, SCREEN_MAXY);
    gfx_nop53(0);
    Log(("DEBUG_AUTOSTART - exiting with code %hd", returnStatus[0]));
#ifdef DEBUG
    log_close();
#endif
    exit(returnStatus[0]);
#else
    if (gameVars->difficulty != DIFFICULTY_DEMO) {
        showMissionBriefing();
    }
    checkDiskA();
    returnStatus[0] = 12;
    restoreCBreakHandler();
    *freshStart = 0;
    gfx_setFadeSteps(8);
    if (gfx_getVal() == 0) {
        openShowPic("f15.spr", 2);
    } else {
        loadPic("f15.spr", commonInfo->gfxInitResult);
    }
    exportWorldToComm("temp.wld");
    commonInfo->landingType = 3;
    commonInfo->missionOutcome = 0;
    commonInfo->enemyMissilesLaunched = 0;
    if (gameVars->missionReady > 1) {
        commonInfo->trainingFlag = 1;
    } else {
        commonInfo->trainingFlag = 0;
    }
    misc_clearKeyFlags();
    clearRect(bufPtr, 0, 0, SCREEN_MAXX, SCREEN_MAXY);
    gfx_nop53(0);
    Log(("exiting with code %hd", returnStatus[0]));
#ifdef DEBUG
    log_close();
#endif
    exit(returnStatus[0]);
#endif /* !DEBUG_AUTOSTART */
}

#ifndef NO_ASM
/* not used */
void checkQuitFlag(void) {
    if (cbreakHit != 0) {
        cleanup();
        restoreCBreakHandler();
        exit(0);
    }
}
#endif

void initGraphics() {
    /* Never used, but the original makes room for it. */
    union REGS unused;
    seedRandom();
    gfx_setPageN(0);
    gfx_allocPage(0);
    /* 0x4c4 - see f14 gmain.c InitGraphicPages() */
    gfx_storeBufPtr(backSeg = gfx_allocPage(1), 1); // 64k framebuffer @ 2cc0:0
    if (*graphicsInitFlagPtr == 0) {
        /* looks like arg is unused inside driver function, maybe it was in an older version of the overlay? */
        gfx_setMode13(commonInfo->setupMono);
        /* 0x4f2, looks like a gfx mode set flag? */
        *graphicsInitFlagPtr = 1;
    }
    commonInfo->gfxModeNum = gfx_getModecode();
    misc_clearKeyFlags();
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

#ifndef NO_ASM
/* These replace the library's, which would split the command line and copy the environment */
void _setargv(void) {
}

void _setenvp(void) {
}
#endif

void clearKeybuf() {
    while (misc_checkKeyBuf() == 0) {
        misc_getKey();
    }
}

void waitForKeyOrJoy(void) {
    while (pollKeyOrJoy() == 0) {}
}

int16 pollKeyOrJoy() {
    if (commonInfo->setupUseJoy == 1) {
        if (misc_readJoyButton(0) != 0) {
            return 1;
        }
    }
    if (cbreakHit != 0) {
        cleanup();
        restoreCBreakHandler();
        exit(0);
    }
    if (misc_checkKeyBuf() != 0) {
        return 0;
    }
    // alt-q hit check
    if (misc_getKey() == KEYCODE_ALTQ) {
        cleanup();
        exit(0);
    }
    return 1;
}

void waitRetraces(int16 iter) {
    while (iter-- != 0) {
        if (commonInfo->setupMono != 0) {
            while ((inp(PORT_MDA_STATUS) & MDA_STATUS_RETRACE) == 0) {}
            while ((inp(PORT_MDA_STATUS) & MDA_STATUS_RETRACE) != 0) {}
        } else {
            while ((inp(PORT_CGA_STATUS) & CGA_STATUS_RETRACE) == 0) {}
            while ((inp(PORT_CGA_STATUS) & CGA_STATUS_RETRACE) != 0) {}
        }
    }
}

void drawLine(const struct PageDesc *page, int16 x1, int16 y1, int16 x2, int16 y2, int16 color) {
    gfx_setPageN(page->page);
    gfx_setColor(color);
    lineX1 = x1;
    lineY1 = y1;
    lineX2 = x2;
    lineY2 = y2;
    drawClipLine();
    gfx_nop23();
}

void showPic640(const char *filename) {
    int16 fileHandle;
    callRegsSet.h.ah = INT_VID_MODESET;
    callRegsSet.h.al = MODE_640_350;
    intDispatch(INT_VIDEO, &callRegsSet, &callRegsSet);
    gfx_setDac(4);
    fileHandle = openFileWrapper(filename, 0);
    picBlit(fileHandle, 0);
    closeFileWrapper(fileHandle);
}
