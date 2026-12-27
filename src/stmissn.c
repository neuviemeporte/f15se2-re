#include "inttype.h"
#include "comm.h"
#include "shared/common.h"
#include "slot.h"
#include "const.h"

#include "log.h"
#include "stdata.h"
#include "stgen.h"
#include "stmain.h"
#include "stmissn.h"
#include "stpilot.h"
#include "stsprit.h"
#include "sttypes.h"

#include <stdio.h>
#include <dos.h>
#include <string.h>

/* Set for the rows of the mission menu that are not shown */
char menuRowMissing[5];

/* Private helpers for this translation unit. */
int16 selectMissionMenuItem(const char **names, const char **desc, const char *title, int16 s);
void animateArm(int16 from, int16 to);
void clearBriefing(void);

/* What the menus are drawn on: page 1, and page 2 with a copy without the arm */
struct PageDesc page1Desc = {
    1,                    /* page */
    TEXTMODE_TRANSPARENT, /* textMode */
    COLOR_BLACK,          /* color */
    COLOR_LIGHTCYAN,      /* bgColor */
    0, 0,                 /* x, y */
    FONT_NORMAL,          /* font */
    0, 0, 0, 0            /* clipTop, clipBottom, clipLeft, clipRight */
};
struct PageDesc *page1NumPtr = &page1Desc;
struct PageDesc page2Desc = {
    2,                    /* page */
    TEXTMODE_TRANSPARENT, /* textMode */
    COLOR_BLACK,          /* color */
    COLOR_LIGHTCYAN,      /* bgColor */
    0, 0,                 /* x, y */
    FONT_NORMAL,          /* font */
    0, 0, 0, 0            /* clipTop, clipBottom, clipLeft, clipRight */
};
struct PageDesc *page2NumPtr = &page2Desc;
struct PageDesc page3Desc = {
    3,                    /* page */
    TEXTMODE_TRANSPARENT, /* textMode */
    COLOR_BLACK,          /* color */
    COLOR_LIGHTCYAN,      /* bgColor */
    0, 0,                 /* x, y */
    FONT_NORMAL,          /* font */
    0, 0, 0, 0            /* clipTop, clipBottom, clipLeft, clipRight */
};
struct PageDesc *page3NumPtr = &page3Desc;

/* The rows of the mission menus and what is below them */
const char *missTheaNames[] = {"Libya", "Persian Gulf", "Vietnam", "Middle East", "Other Areas"};
const char *missTheaDesc[] = {"Across the \"Line of Death\"", "Keeping the Sea Lanes Open", "America's Longest Air War", "Eagles vs MiGs", "Insert your scenario disk"};
const char *missDiffLevels[] = {"Rookie", "Pilot", "Veteran", "Ace", "Demo"};
const char *missDiffDesc[] = {"Get off to a good start", "For the casual player", "For more serious players", "The Ultimate Challenge", "Let's see what this thing can do"};
const char *scenarioCodePtr[] = {"nc", "ce", "jp", "na"};
const char *missScenarioNames[] = {"North Cape", "Central Europe", "Desert Storm", "North Atlantic", "Other Areas"};
const char *missScenarioDesc[] = {"Into the Soviet's Backyard", "Red Storm Raging", "The Fight for Kuwait", "Defending the Iceland-UK Gap", "Select a built-in area"};
const char *missTypeNames[] = {"Historical Missions", "General Air Strikes", "", "", ""};
const char *missTypeDesc[] = {"Reenact history", "The core of the Air Campaign", "", "", ""};
const char *missHistorical1Names[] = {"Saddam's Eyes", "Command and Control", "Scud Busting", "No Nukes", "more historical missions"};
const char *missHistorical1Desc[] = {"Iraq's Early Warning Radar", "Iraqi Defense Nerve Center", "Stop Saddam's Terror Weapon", "Nuclear Research Facility", ""};
const char *missHistorical2Names[] = {"'Baby Milk Factory'", "Stop the Spill", "Bridges to Nowhere", "Republican Guards", "more historical missions"};
const char *missHistorical2Desc[] = {"Chemical/Biological Weapons Plant", "Sever the Oil Pumping Manifold", "Saddam's Elite Armored Units", "Cut the Supply Lines", ""};
const char *missionStr = "MISSION";

/* Arm animation sprite tables (8 entries each) */
const int16 armSrcX[] = {1, 83, 217, 164, 1, 1, 191, 266};
const int16 armSrcY[] = {0, 0, 0, 46, 62, 124, 106, 83};
const int16 armBlitX[] = {62, 62, 61, 62, 62, 62, 63, 62};
const int16 armBlitY[] = {28, 47, 53, 54, 55, 56, 57, 56};
const int16 armBlitW[] = {82, 93, 102, 102, 104, 92, 75, 53};
const int16 armBlitH[] = {62, 46, 37, 45, 62, 75, 93, 116};
int16 enableHighlight = 1;
/* Scenario to look for on the disk, its first two letters are filled in */
char *plh3d3Ptr = (char *)"xx.3d3";
int16 missionPick = HISTORICAL_NONE;
#ifndef NO_ASM
int16 unusedPick = -1;
#endif
const int16 armSpriteIndex[] = {1, 2, 3, 4, 5, 6, 7};

/* Where the arm points, and what it covers */
static int16 armPosition;
static int16 prevArmX;
static int16 prevArmY;
static int16 prevArmWidth;
static int16 prevArmHeight;

void selectMission() {
    int16 index, count;
    gfx_setDac(1);
    gfx_setFadeSteps(0);
    openShowPic("Wall.Pic", page1NumPtr->page);
    clearBriefing();
    memset(menuRowMissing, 0, sizeof(menuRowMissing));
    gameVars->difficulty = selectMissionMenuItem(missDiffLevels, missDiffDesc, "DIFFICULTY", gameVars->difficulty);
    Log(("selectMission(): selected difficulty: %d", gameVars->difficulty));
selectTheater:
    if (gameVars->theater > THEATER_OTHER)
        gameVars->theater = THEATER_OTHER;
    checkDiskA();
    memset(menuRowMissing, 0, sizeof(menuRowMissing));
    gameVars->theater = selectMissionMenuItem(missTheaNames, missTheaDesc, "THEATER", gameVars->theater);
    if (gameVars->theater == THEATER_OTHER) {            // other scenario selected
        for (count = 4, index = 0; index < 4; index++) { // find extra scenarios
            plh3d3Ptr[0] = *scenarioCodePtr[index];
            plh3d3Ptr[1] = *(scenarioCodePtr[index] + 1);

            if ((menuRowMissing[index] = ((diskFilePtr = fopen(plh3d3Ptr, "rb")) == NULL))) count--;
            fclose(diskFilePtr);
        }
        if (count == 0) { // no scenarios found, print message and go back to previous screen
            clearBriefing();
            drawStringCentered(page1NumPtr, "No scenario files found", BOARD_LEFT, 60, BOARD_WIDTH);
            drawStringCentered(page1NumPtr, "See Technical Supplement", BOARD_LEFT, 72, BOARD_WIDTH);
            enableHighlight = 0;
            timerCounter3 = 6;
            animateArm(armPosition, armPosition);
            waitForKeyOrJoy();
            goto selectTheater;
        }
        gameVars->theater = selectMissionMenuItem(missScenarioNames, missScenarioDesc, "THEATER", 0) + THEATER_NORTH_CAPE;
        if (gameVars->theater == THEATER_OTHER_BACK) {
            goto selectTheater;
        }
    }

    // show mission type dialog for desert storm
    if (gameVars->theater == THEATER_DESERT_STORM && gameVars->difficulty != DIFFICULTY_DEMO) {
        menuRowMissing[0] = menuRowMissing[1] = 0;
        menuRowMissing[2] = menuRowMissing[3] = menuRowMissing[4] = 1;
        if (selectMissionMenuItem(missTypeNames, missTypeDesc, "MISSION TYPE", 0) == 0) {
            memset(menuRowMissing, 0, sizeof(menuRowMissing));

            do {
                if ((missionPick = selectMissionMenuItem(missHistorical1Names, missHistorical1Desc, missionStr, 4)) != 4) break;
            } while ((missionPick = selectMissionMenuItem(missHistorical2Names, missHistorical2Desc, missionStr, 4) + 4) == 8);
        }
    }
}

int16 selectMissionMenuItem(const char **names, const char **desc, const char *title, int16 selection) {
    int16 yPos, row, input;
    Log(("selectMissionMenuItem(): entering, selection %d", selection));
    enableHighlight = 1;
    page1Desc.color = COLOR_BLUE;
    drawStringCentered(page1NumPtr, title, BOARD_LEFT, 14, BOARD_WIDTH);
    drawLine(page1NumPtr, 173, 22, 235, 22, 1);
    Log(("selectMissionMenuItem(): drawn title %s", title));
    yPos = 26;
    for (row = 0; row < 5; row++) {
        if (menuRowMissing[row] == 0) {
            page1Desc.color = COLOR_BLUE;
            drawStringCentered(page1NumPtr, names[row], BOARD_LEFT, yPos, BOARD_WIDTH);
            page1Desc.font = FONT_SMALL;
            page1Desc.color = COLOR_BRIEF_DESC_NORMAL;
            drawStringCentered(page1NumPtr, desc[row], BOARD_LEFT, yPos + 8, BOARD_WIDTH);
            Log(("selectMissionMenuItem(): drawn item %s/%s", names[row], desc[row]));
            page1Desc.font = FONT_NORMAL;
        }
        yPos += 21;
    }
    Log(("selectMissionMenuItem(): items drawn: %d", row));
    setTimerIrqHandler();
    timerCounter3 = 6;
    animateArm(-1, 6);
    for (row = 5; row >= selection; row--) {
        animateArm(row + 1, row);
    }
    do {
        while ((input = readMenuInput()) != KEYCODE_ENTER) {
            if (input == KEYCODE_UPARROW) {
                if (selection > 0) {
                    timerCounter3 = 6;
                    animateArm(selection, selection - 1);
                    selection--;
                }
            } else if (input == KEYCODE_DNARROW && selection < 4) {
                timerCounter3 = 6;
                animateArm(selection, selection + 1);
                selection++;
            }
        }
    } while (menuRowMissing[selection] != 0);
    timerCounter3 = 6;
    // animation to lower the arm after accepting?
    for (row = selection + 1; row <= 6; row++) {
        animateArm(row - 1, row);
    }
    restoreTimerIrqHandler();
    clearBriefing();
    return selection;
}

void animateArm(int16 from, int16 to) {
    int16 spriteIdx;
    while (timerCounter3 < 6) {}
    timerCounter3 = 0;
    armPosition = to;
    spriteIdx = armSpriteIndex[to];
    if (from == -1) {
        gfx_copyRect(page1NumPtr->page, 0, 0, page2NumPtr->page, 0, 0, SCREEN_WIDTH, SCREEN_HEIGHT);
    }
    if (to != -1) {
        if (to < 5 && enableHighlight != 0) {
            gfx_switchColor(page1NumPtr, BOARD_LEFT, to * 21 + 34, BOARD_RIGHT, to * 21 + 42, COLOR_BRIEF_DESC_NORMAL, COLOR_BRIEF_DESC_HL);
        }
        showSprite(page1NumPtr->page, armBlitX[spriteIdx], armBlitY[spriteIdx], armSrcX[spriteIdx], armSrcY[spriteIdx], armBlitW[spriteIdx], armBlitH[spriteIdx]);
    }
    if (commonInfo->gfxModeNum == GFX_MODE_MDA || commonInfo->gfxModeNum == GFX_MODE_EGA) { // mda or cga?
        gfx_nop53(page1NumPtr->page);
        waitRetraces(1);
        page1NumPtr->page ^= 1;
        if (from == -1) {
            gfx_copyRect(page2NumPtr->page, 0, 0, page1NumPtr->page, 0, 0, SCREEN_WIDTH, SCREEN_HEIGHT);
        } else {
            gfx_copyRect(page2NumPtr->page, prevArmX, prevArmY, page1NumPtr->page, prevArmX, prevArmY, prevArmWidth, prevArmHeight);
            if (from < 5 && enableHighlight != 0) {
                gfx_switchColor(page1NumPtr, BOARD_LEFT, (21 * from) + 34, BOARD_RIGHT, (21 * from) + 42, COLOR_BRIEF_DESC_HL, COLOR_BRIEF_DESC_NORMAL);
            }
        }
        prevArmX = armBlitX[spriteIdx];
        prevArmY = armBlitY[spriteIdx];
        prevArmWidth = armBlitW[spriteIdx];
        prevArmHeight = armBlitH[spriteIdx];
    } else {
        gfx_setPageN(0);
        gfx_blitToCurrent(backSeg);
        prevArmX = armBlitX[spriteIdx];
        prevArmY = armBlitY[spriteIdx];
        prevArmWidth = armBlitW[spriteIdx];
        prevArmHeight = armBlitH[spriteIdx];
        gfx_copyRect(page2NumPtr->page, prevArmX, prevArmY, page1NumPtr->page, prevArmX, prevArmY, prevArmWidth, prevArmHeight);
        if (to < 5 && enableHighlight != 0) {
            gfx_switchColor(page1NumPtr, BOARD_LEFT, to * 21 + 34, BOARD_RIGHT, to * 21 + 42, COLOR_BRIEF_DESC_HL, COLOR_BRIEF_DESC_NORMAL);
        }
    }
}

int16 askRepeatMission() {
    char keycode;
    page1Desc.color = COLOR_BRIEF_DESC_HL;
    drawStringCentered(page1NumPtr, "Repeat last mission ? (y/n)", BOARD_LEFT, 66, BOARD_WIDTH);
    enableHighlight = 0;
    timerCounter3 = 6;
    animateArm(armPosition, armPosition);
    clearBriefing();
    keycode = misc_getKey();
    if (keycode == 'Y' || keycode == 'y') {
        return 1;
    }
    return 0;
}

void checkDiskA() {
    while ((diskFilePtr = fopen("F15.spr", "rb")) == NULL) {
        clearBriefing();
        drawStringCentered(page1NumPtr, "Please reinsert F15 Disk A", BOARD_LEFT, 61, BOARD_WIDTH);
        page1NumPtr->font = FONT_SMALL;
        drawStringCentered(page1NumPtr, "<Press selector when ready>", BOARD_LEFT, 73, BOARD_WIDTH);
        page1NumPtr->font = FONT_NORMAL;
        enableHighlight = 0;
        timerCounter3 = 6;
        animateArm(armPosition, armPosition);
        waitForKeyOrJoy();
    }
    fclose(diskFilePtr);
    clearBriefing();
}

void showDecodingMessage() {
    page1Desc.color = COLOR_BRIEF_DESC_NORMAL;
    drawStringCentered(page1NumPtr, "decoding mission...", BOARD_LEFT, 66, BOARD_WIDTH);
    enableHighlight = 0;
    timerCounter3 = 6;
    animateArm(armPosition, armPosition);
}

void showMissionBriefing() {
    int16 armStep;
    clearBriefing();
    page1Desc.color = COLOR_BLUE;
    drawStringCentered(page1NumPtr, "TODAY'S MISSION", BOARD_LEFT, 14, BOARD_WIDTH);
    drawLine(page1NumPtr, 160, 22, 249, 22, 1);
    drawStringAt(page1NumPtr, "Takeoff from:", 130, 32);
    page1Desc.color = COLOR_BRIEF_DESC_HL;
    buildTargetLabel(targetData[0].baseIdx);
    drawStringCentered(page1NumPtr, stringBuffer, BOARD_LEFT, 42, BOARD_WIDTH);
    strcpy(stringBuffer, "ONC ");
    strcat(stringBuffer, getTargetCoordStr(targetData[0].baseIdx));
    page1Desc.font = FONT_SMALL;
    page1Desc.color = COLOR_CYAN;
    drawStringCentered(page1NumPtr, stringBuffer, BOARD_LEFT, 52, BOARD_WIDTH);
    page1Desc.font = FONT_NORMAL;
    page1Desc.color = COLOR_BLUE;
    drawStringAt(page1NumPtr, "Primary Target:", 130, 64);
    page1Desc.color = COLOR_BRIEF_DESC_HL;
    buildTargetLabel(targetData[0].targetIdx);
    drawStringCentered(page1NumPtr, stringBuffer, BOARD_LEFT, 74, BOARD_WIDTH);
    page1Desc.font = FONT_SMALL;
    page1Desc.color = COLOR_CYAN;
    strcpy(stringBuffer, "ONC ");
    strcat(stringBuffer, targetData[0].coord);
    drawStringCentered(page1NumPtr, stringBuffer, BOARD_LEFT, 84, BOARD_WIDTH);
    page1Desc.font = FONT_NORMAL;
    page1Desc.color = COLOR_BLUE;
    drawStringAt(page1NumPtr, "Secondary Target:", 130, 96);
    page1Desc.color = COLOR_BRIEF_DESC_HL;
    buildTargetLabel(targetData[1].targetIdx);
    drawStringCentered(page1NumPtr, stringBuffer, BOARD_LEFT, 106, BOARD_WIDTH);
    page1Desc.font = FONT_SMALL;
    page1Desc.color = COLOR_CYAN;
    strcpy(stringBuffer, "ONC ");
    strcat(stringBuffer, targetData[1].coord);
    drawStringCentered(page1NumPtr, stringBuffer, BOARD_LEFT, 116, BOARD_WIDTH);
    page1Desc.font = FONT_NORMAL;
    enableHighlight = 0;
    setTimerIrqHandler();
    timerCounter3 = 6;
    animateArm(-1, 6);
    for (armStep = 5; armStep >= 0; armStep--) {
        animateArm(armStep + 1, armStep);
    }
    timerCounter = 0;
    armStep++;
    while (pollKeyOrJoy() == 0) {
        if (timerCounter >= PRINTMISS_TIMESTEP) {
            timerCounter = 0;
            if (armStep < 5) {
                animateArm(armStep, armStep + 1);
                if (++armStep != 3) {
                    animateArm(armStep, armStep + 1);
                }
                armStep++;
            }
        }
    }
    for (; armStep <= 5; armStep++) {
        animateArm(armStep, armStep + 1);
    }

    restoreTimerIrqHandler();
    enableHighlight = 1;
}

int16 joyRepeatFlag = 0;

int16 readMenuInput() {
    uint16 key;
    int16 unusedD, joy1, joy0;
    char repeatHold;

    (void)unusedD;

    joy0 = joy1 = 0;
    repeatHold = 0;
    if (joyRepeatFlag == 1) {
        timerCounter = 0;
        repeatHold = 1;
    }
    if (commonInfo->setupUseJoy == 1) {
        joy0 = misc_readJoyButton(0);
        joy1 = misc_readJoyButton(1);
        pollJoystick();
    }
    while ((misc_checkKeyBuf() != 0 && joy0 == 0 && joy1 == 0 && joyAxes[0] >= JOY_DEADZONE_LO && joyAxes[0] <= JOY_DEADZONE_HI && joyAxes[1] >= JOY_DEADZONE_LO && joyAxes[1] <= JOY_DEADZONE_HI) || repeatHold == 1) {
        // XXX: case study for instruction skipping in mzdiff, change above while condition to true and uncomment, run mzdiff with refskip 1 tgtskip 2 to repro
        // if ((((((misc_checkKeyBuf() == 0) || (joy0 != 0)) || (joy1 != 0)) ||
        //     ((joyAxes[0] < JOY_DEADZONE_LO || (joyAxes[0] > JOY_DEADZONE_HI)))) ||
        //     ((joyAxes[1] < JOY_DEADZONE_LO || (joyAxes[1] > JOY_DEADZONE_HI)))) && (repeatHold != 1)) break;
        if ((joyRepeatFlag == 1) && (15 < timerCounter)) { // 113f
            repeatHold = 0;
            joyRepeatFlag = 0;
        }
        if (commonInfo->setupUseJoy == 1) {
            joy0 = misc_readJoyButton(0);
            joy1 = misc_readJoyButton(1);
            pollJoystick();
        }
        if (cbreakHit != 0) {
            cleanup();
            restoreCBreakHandler();
            exit(0);
        }
        // blink cursor on top of current pilot selection
        blinkPilot();
    }
    // BUGFIX: the second joystick button (joy1) also ends the wait, but nothing sets key for it, so what is
    // left on the stack is returned. It should probably be KEYCODE_ESC.
    if (misc_checkKeyBuf() == 0) {
        key = misc_getKey();
        Log(("readMenuInput(): got key 0x%x", key));
    } else if (joy0 == 1) {
        key = KEYCODE_ENTER;
    } else if (joyAxes[1] < JOY_DEADZONE_LO) {
        key = KEYCODE_UPARROW;
        joyRepeatFlag = 1;
    } else if (joyAxes[1] > JOY_DEADZONE_HI) {
        key = KEYCODE_DNARROW;
        joyRepeatFlag = 1;
    } else if (joyAxes[0] < JOY_DEADZONE_LO) {
        key = KEYCODE_LEFTARROW;
        joyRepeatFlag = 1;
    } else if (joyAxes[0] > JOY_DEADZONE_HI) {
        key = KEYCODE_RIGHTARROW;
        joyRepeatFlag = 1;
    }
    if (key & 0xff) {
        key = key & 0xff;
        Log(("readMenuInput(): anded to %u", key));
    }
    if (key == KEYCODE_ALTQ) {
        cleanup();
        restoreCBreakHandler();
        exit(0);
    }
    Log(("readMenuInput(): tail returning 0x%x", key));
    return key;
}

void clearBriefing(void) {
    // clear briefing board
    clearRect(page1NumPtr, BOARD_LEFT, 13, BOARD_RIGHT, 126);
}
