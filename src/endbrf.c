/* endebrief.c — debrief main loop, compiled with /Gs */
#include "slot.h"
#include <stdio.h>
#include "shared/common.h"
#include "endata.h"
#include "endbrui.h"
#include "endbrf.h"

char animExitRequested;
int16 debriefMenuItemArg;

struct PageDesc pageStruct = {
    0,                    /* page */
    TEXTMODE_TRANSPARENT, /* textMode */
    2,                    /* color */
    0x0F,                 /* bgColor */
    0, 0,                 /* x, y */
    1,                    /* font */
    0, 0, 0, 0            /* clipTop, clipBottom, clipLeft, clipRight */
};
struct PageDesc *debriefPage = &pageStruct;

struct PageDesc pageStruct2 = {
    0,                    /* page */
    TEXTMODE_TRANSPARENT, /* textMode */
    0,                    /* color */
    0x0F,                 /* bgColor */
    0, 0,                 /* x, y */
    3,                    /* font */
    0, 0, 0, 0            /* clipTop, clipBottom, clipLeft, clipRight */
};
struct PageDesc *debriefPage2 = &pageStruct2;

/* Map area, status bar and the map symbols. The blinking ones are drawn in turn with the others. */
struct SpriteParams spriteMapAreaDef = {
    0, 0, 0, 0, 8, 0x0A, 0xE0, 0xA8, {0, 0}, 0xC7, {0, 0, 0}, 0x36, 0x01, 0x09, {0, 0, 0, 0, 0}};
struct SpriteParams *spriteMapArea = &spriteMapAreaDef;

struct SpriteParams spriteStatusBarDef = {
    0, 0, 0xB2, 0, 0, 0xB2, 0x140, 0x15, {0, 0}, 0xC7, {0, 0, 0}, 0x36, 0x01, 0x09, {0, 0, 0, 0, 0}};
struct SpriteParams *spriteStatusBar = &spriteStatusBarDef;

struct SpriteParams spriteTargetDef = {
    0, 0x12D, 0, 0, 0, 0, 5, 5, {0, 0}, 0xC7, {0, 0, 0}, 0x36, 0x01, 0x09, {0, 0, 0, 0, 0}};
struct SpriteParams *spriteTarget = &spriteTargetDef;

struct SpriteParams spriteTargetBlinkDef = {
    0, 0x12D, 5, 0, 0, 0, 5, 5, {0, 0}, 0xC7, {0, 0, 0}, 0x36, 0x01, 0x09, {0, 0, 0, 0, 0}};
struct SpriteParams *spriteTargetBlink = &spriteTargetBlinkDef;

struct SpriteParams spriteAircraftDef = {
    0, 0x123, 0, 0, 0, 0, 5, 5, {0, 0}, 0xC7, {0, 0, 0}, 0x36, 0x01, 0x09, {0, 0, 0, 0, 0}};
struct SpriteParams *spriteAircraft = &spriteAircraftDef;

struct SpriteParams spriteAircraftBlinkDef = {
    0, 0x123, 5, 0, 0, 0, 5, 5, {0, 0}, 0xC7, {0, 0, 0}, 0x36, 0x01, 0x09, {0, 0, 0, 0, 0}};
struct SpriteParams *spriteAircraftBlink = &spriteAircraftBlinkDef;

struct SpriteParams spriteObjectDef = {
    0, 0x117, 0, 0, 0, 0, 5, 5, {0, 0}, 0xC7, {0, 0, 0}, 0x36, 0x01, 0x09, {0, 0, 0, 0, 0}};
struct SpriteParams *spriteObject = &spriteObjectDef;

struct SpriteParams spriteObjectBlinkDef = {
    0, 0x117, 5, 0, 0, 0, 5, 5, {0, 0}, 0xC7, {0, 0, 0}, 0x36, 0x01, 0x09, {0, 0, 0, 0, 0}};
struct SpriteParams *spriteObjectBlink = &spriteObjectBlinkDef;

struct SpriteParams spriteBombDef = {
    0, 0x11E, 0, 0, 0, 0, 5, 5, {0, 0}, 0xC7, {0, 0, 0}, 0x36, 0x01, 0x09, {0, 0, 0, 0, 0}};
struct SpriteParams *spriteBomb = &spriteBombDef;

struct SpriteParams spriteBombBlinkDef = {
    0, 0x11E, 5, 0, 0, 0, 5, 5, {0, 0}, 0xC7, {0, 0, 0}, 0x36, 0x01, 0x09, {0, 0, 0, 0, 0}};
struct SpriteParams *spriteBombBlink = &spriteBombBlinkDef;

struct SpriteParams spriteDotDef = {
    0, 0x12A, 0, 0, 0, 0, 1, 1, {0, 0}, 0xC7, {0, 0, 0}, 0x36, 0x01, 0x09, {0, 0, 0, 0, 0}};
struct SpriteParams *spriteDot = &spriteDotDef;

struct SpriteParams spriteDotBlinkDef = {
    0, 0x12A, 5, 0, 0, 0, 1, 1, {0, 0}, 0xC7, {0, 0, 0}, 0x36, 0x01, 0x09, {0, 0, 0, 0, 0}};
struct SpriteParams *spriteDotBlink = &spriteDotBlinkDef;

MenuItem debriefMenuItems[2] = {
    {
        0xEC, 0x96, 0x13C, 0x9F, /* hit rect */
        0xEC,
        0x96,
        0x13C,
        0x9F, /* color rect */
        0,
        0x69,                         /* colorTableIdx, colorPair */
        {0x98, 0x08, 0x111, 0x39, 7}, /* labelData1 */
        &pageStruct2,                 /* pagePtr */
        {0x1A, 7, 0xFA, 0x3C},        /* labelData2 */
        &spriteTargetDef,             /* spriteNormal */
        &spriteTargetBlinkDef,        /* spriteBlink */
        0,                            /* groupId */
        0,                            /* state */
        MENUITEM_SPRITE_BLINK | MENUITEM_HAS_SPRITE | MENUITEM_SELECTABLE /* flags */
    },
    {
        0xEC, 0xA0, 0x13C, 0xA9, /* hit rect */
        0xEC,
        0xA0,
        0x13C,
        0xA9, /* color rect */
        0,
        0x69,                         /* colorTableIdx, colorPair */
        {0x98, 0x08, 0x111, 0x39, 7}, /* labelData1 */
        &pageStruct2,                 /* pagePtr */
        {0x1A, 7, 0xFA, 0x3C},        /* labelData2 */
        &spriteTargetDef,             /* spriteNormal */
        &spriteTargetBlinkDef,        /* spriteBlink */
        0,                            /* groupId */
        0,                            /* state */
        MENUITEM_HAS_SPRITE | MENUITEM_SELECTABLE | MENUITEM_TYPE_EXIT /* flags */
    }};

struct CursorBounds cursorBoundsDef = {
    0, 10,    /* stepX, stepY */
    250, 250, /* minX, maxX */
    151, 161  /* minY, maxY */
};
struct CursorBounds *cursorBoundsPtr = &cursorBoundsDef;

/* Theater sprite filename pointer table (8 entries) */
const char *theaterSprFiles[] = {
    "libya.spr",
    "persian.spr",
    "vn.spr",
    "me.spr",
    "ncape.spr",
    "ceurope.spr",
    "jp.spr",
    "na.spr"};

/* Debrief menu string pointer table (2 entries) */
const char *debriefMenuStrings[] = {
    "Review Mission",
    "Exit Debriefing"};

void runDebriefing(void) {
    char crCode[2];
    int16 scenarioSeg, keepRunning, entryIdx;
    char tabNewline[3];
    int16 entryY, itemNo;
    char whiteCode[2], lightYellowCode[2];

    crCode[0] = 0x0d;
    crCode[1] = 0;
    tabNewline[0] = 9;
    tabNewline[1] = 0x0a;
    tabNewline[2] = 0;
    lightYellowCode[0] = 0x8e;
    lightYellowCode[1] = 0;
    whiteCode[0] = 0x8f;
    whiteCode[1] = 0;

    while (!(diskFilePtr = fopen(theaterSprFiles[gameVars->theater], "rb"))) {
        clearRect(debriefPage, 0, 0, 319, 199);
        drawStringCentered(debriefPage, "Please insert scenario disk", 0, 90, 319);
        debriefPage->font = FONT_SMALL;
        drawStringCentered(debriefPage, "<Press a key when ready>", 0, 100, 319);
        debriefPage->font = FONT_NORMAL;
        gfx_flipPage();
        misc_getKey();
    }

    gfx_waitRetrace();
    fclose(diskFilePtr);
    gfx_setFadeSteps(9);
    spriteSheetBufPtr = allocBuffer(gfx_getBufSize());
    loadPic(theaterSprFiles[gameVars->theater], spriteSheetBufPtr);
    scenarioSeg = spriteSheetBufPtr;

    while (!(diskFilePtr = fopen("dbicons.spr", "rb"))) {
        clearRect(debriefPage, 0, 0, 319, 199);
        drawStringCentered(debriefPage, "Please insert F15 Disk A", 0, 90, 319);
        debriefPage->font = FONT_SMALL;
        drawStringCentered(debriefPage, "<Press a key when ready>", 0, 100, 319);
        debriefPage->font = FONT_NORMAL;
        gfx_flipPage();
        misc_getKey();
    }

    gfx_waitRetrace();
    fclose(diskFilePtr);
    gfx_setFadeSteps(8);
    openShowPic("dbicons.spr", 1);

    spriteMapAreaDef.bufPtr = scenarioSeg;
    spriteStatusBarDef.bufPtr = scenarioSeg;
    spriteTargetDef.bufPtr = scenarioSeg;
    spriteTargetBlinkDef.bufPtr = scenarioSeg;
    spriteAircraftDef.bufPtr = scenarioSeg;
    spriteAircraftBlinkDef.bufPtr = scenarioSeg;
    spriteObjectDef.bufPtr = scenarioSeg;
    spriteObjectBlinkDef.bufPtr = scenarioSeg;
    spriteBombDef.bufPtr = scenarioSeg;
    spriteBombBlinkDef.bufPtr = scenarioSeg;
    spriteDotDef.bufPtr = scenarioSeg;
    spriteDotBlinkDef.bufPtr = scenarioSeg;

    gfx_waitRetrace();
    clearRect(debriefPage, 0, 0, 319, 199);
    gfx_blitSprite(spriteMapArea);
    gfx_blitSprite(spriteStatusBar);

    debriefPage->color = 0;
    drawStringAt(debriefPage, "  MISSION DEBRIEFING\0", 106, 1);
    debriefPage->color = 6;

    entryY = 150;
    for (entryIdx = 0; entryIdx < 2; entryIdx++) {
        drawStringAt(debriefPage, debriefMenuStrings[entryIdx], 236, entryY);
        entryY += 10;
    }

    itemNo = 0;
    doReplayRestart = 1;
    trackReplayPosition = 0;
    gfx_commitPage();
    gfx_flipPage();
    setTimerIrqHandler();
    keepRunning = 1;

    do {
        debriefMenuItems[itemNo].state = 2;
        initMenu(debriefMenuItems, debriefMenuItemArg, 2, 250, itemNo * 10 + 151, debriefPage2);
        itemNo = selectMenuItem(debriefMenuItems, debriefMenuItemArg, 2, cursorBoundsPtr, debriefPage2);

        switch (itemNo) {
        case 0:
            replayToNextEvent(debriefPage2);
            if (animExitRequested == 1) {
                itemNo = 1;
            }
            break;
        case 1:
            keepRunning = 0;
            break;
        }

        if (commonInfo->setupUseJoy == 1) {
            while (misc_readJoyButton(0));
            timerCounter = 0;
            while (timerCounter <= 5);
            while (misc_readJoyButton(0));
        }
    } while (keepRunning);

    restoreTimerIrqHandler();
    gfx_waitRetrace();
    totalPoints = calcMissionScore(totalEvents);

    gameVars->missionScore = 0;

    /* Training missions don't count for the pilot's record. */
    if (commonInfo->trainingFlag == 0) {
        gameVars->missionScore = totalPoints;

        if ((uint32)gameVars->bestScore < (uint32)totalPoints) {
            gameVars->bestScore = totalPoints;
        }

        gameVars->totalScore += totalPoints;

        if (commonInfo->landingType == 1) {
            gameVars->careerState = 2;
        }

        if (commonInfo->landingType == 2 && commonInfo->missionOutcome == 0) {
            if (++gameVars->timesEjected >= 3) {
                gameVars->careerState = 1;
            }
        }
    }

    freeBuffer(spriteSheetBufPtr);
}
