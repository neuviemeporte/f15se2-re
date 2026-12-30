/* endbrui.c — debrief UI */
#include "slot.h"
#include <dos.h>
#include "const.h"
#include "shared/common.h"
#include "endtypes.h"
#include "endata.h"
#include "endbrui.h"
#include <string.h>

/* Menu input and its color animation */
static uint16 *colorStylesPtr;
static char inputChanged;
static int16 colorAnimIdx;
static int16 colorAnimEnabled;
static char joyRepeating;
static char spriteToggle;
static char animationDone;

/* What the pilot has hit: planes, structures of the map (EVENT_OBJECT_DESTROYED), and entries of
 * targetObjectTable (EVENT_TARGET_DESTROYED) */
int16 enemyPlanesDowned;
int16 ownPlanesDowned;
int16 enemyStructuresLost;
int16 ownStructuresLost;
int16 primaryHits;
int16 secondaryGoalBombed;
int16 enemyTargetBombedTotal;
int16 ownTargetBombedTotal;
int16 curDebriefItem;
char selectDone;
int16 legEndMapX;
int16 legEndMapY;
int16 prevTrackX;
int16 prevTrackY;
uint16 cursorTipPosX;
uint16 cursorTipPosY;
char eventPopupShown;
/* Where the event popup is on the screen */
int16 eventPicX;
int16 eventPicY;

/* Private helpers for this translation unit. */
uint16 cellYToScreen(uint8 mapCell);
uint16 cellXToScreen(uint8 mapCell);
void drawClippedLineEx(int16 x1, int16 y1, int16 x2, int16 y2, int16 clipLeft, int16 clipRight, int16 clipTop, int16 clipBottom, int16 drawBothPages);
void drawClippedLine(int16 x1, int16 y1, int16 x2, int16 y2);
void drawEventSprite(int16 recordIdx);
void drawMapPixel(int16 x, int16 y, int16 color);
int16 isCursorOnItem(const struct MenuItem *p);
void toggleItemHighlight(MenuItem *item, struct PageDesc *gfxPage);
uint16 drawFlightPath(struct PageDesc *gfxPage, uint16 maxRecord);
void showEventPopup(void);
void drawFlightLine(int16 x1, int16 y1, int16 x2, int16 y2);
char *formatFlightTime(uint16 timeValue, char *buffer);
void plotMapPoint(int16 x, int16 y, int16 color, int16 big);
void waitForMenuInput(const struct CursorBounds *cursorBounds, const MenuItem *menuItem, struct PageDesc *gfxPage);
void drawDebriefPanel(const MenuItem *items, uint16 index, struct PageDesc *gfxPage);

/* The menu routines leave two bytes after each blue and black code on the
 * stack. Treat them as part of the buffers. drawDebriefPanel has this space
 * only after the black code.
 * textBuffer is never used, it has the size of numBuf in replayToNextEvent. */
void initMenu(MenuItem *items, int16 unused, int16 itemCount, int16 cursorStartX, int16 cursorStartY, struct PageDesc *gfxPage) {
    char crCode[2];
    char blueCode[4];
    char purpleCode[2];
    int16 idx;
    char blackCode[4];
    char textBuffer[22];
    (void)unused;
    (void)textBuffer;
    crCode[0] = 0x0d;
    crCode[1] = 0;
    blueCode[0] = TEXT_COLOR_CODE | COLOR_LIGHTBLUE;
    blueCode[1] = 0;
    purpleCode[0] = TEXT_COLOR_CODE | COLOR_PANEL_TITLE;
    purpleCode[1] = 0;
    blackCode[0] = TEXT_COLOR_CODE | COLOR_BLACK;
    blackCode[1] = 0;
    for (idx = 0; idx < itemCount; idx++) {
        if (items[idx].state == MENUSTATE_INITIAL) {
            curDebriefItem = idx;
            items[idx].state = MENUSTATE_NORMAL;
            toggleItemHighlight(&items[idx], gfxPage);
            drawDebriefPanel(items, idx, gfxPage);
        } else if (items[idx].state != MENUSTATE_KEEP) {
            items[idx].state = MENUSTATE_NORMAL;
        }
    }
    cursorTipPosX = cursorStartX;
    cursorTipPosY = cursorStartY;
}

int16 selectMenuItem(MenuItem *items, int16 unused, int16 itemCount, const struct CursorBounds *cursorBounds, struct PageDesc *gfxPage) {
    char crCode[2];
    int16 toColor;
    char blueCode[4];
    char purpleCode[2];
    int16 fromColor;
    int16 otherIdx;
    char blackCode[4];
    char textBuffer[22];
    int16 curIdx;
    (void)unused;
    (void)textBuffer;
    crCode[0] = 0x0d;
    crCode[1] = 0;
    blueCode[0] = TEXT_COLOR_CODE | COLOR_LIGHTBLUE;
    blueCode[1] = 0;
    purpleCode[0] = TEXT_COLOR_CODE | COLOR_PANEL_TITLE;
    purpleCode[1] = 0;
    blackCode[0] = TEXT_COLOR_CODE | COLOR_BLACK;
    blackCode[1] = 0;
    gfx_commitPage();
    colorAnimEnabled = 0;
    curIdx = 0;
    while (isCursorOnItem(&items[curIdx]) == 0 && curIdx < itemCount) {
        curIdx++;
    }
    joyRepeating = 0;
    for (;;) {
        do {
            gfx_commitPage();
            if ((items[curIdx].flags & MENUITEM_ENABLED) == 0) {
                colorAnimEnabled = 1;
            }
            waitForMenuInput(cursorBounds, &items[curIdx], gfxPage);
        } while (inputChanged == 0 && selectDone == 0);
        if (selectDone != 0) {
            if (curIdx != curDebriefItem) {
                curIdx = 0;
                while (isCursorOnItem(&items[curIdx]) == 0 && curIdx < itemCount) {
                    curIdx++;
                }
            }
            if (items[curDebriefItem].colorTableIdx == 0) {
                fromColor = COLOR_LIGHTCYAN;
                toColor = COLOR_LIGHTBLUE;
                gfx_switchColor(gfxPage, items[curDebriefItem].colorX1, items[curDebriefItem].colorY1, items[curDebriefItem].colorX2, items[curDebriefItem].colorY2, fromColor, toColor);
                fromColor = COLOR_CYAN;
                gfx_switchColor(gfxPage, items[curDebriefItem].colorX1, items[curDebriefItem].colorY1, items[curDebriefItem].colorX2, items[curDebriefItem].colorY2, fromColor, toColor);
                fromColor = COLOR_PANEL_TITLE;
                gfx_switchColor(gfxPage, items[curDebriefItem].colorX1, items[curDebriefItem].colorY1, items[curDebriefItem].colorX2, items[curDebriefItem].colorY2, fromColor, toColor);
            }
            break;
        } else {
            curIdx = 0;
            while (isCursorOnItem(&items[curIdx]) == 0 && curIdx < itemCount) {
                curIdx++;
            }
            if (curIdx != curDebriefItem) {
                if ((items[curIdx].flags & MENUITEM_SELECTABLE) != 0) {
                    for (otherIdx = 0; otherIdx < itemCount; otherIdx++) {
                        if (items[otherIdx].state != MENUSTATE_NORMAL &&
                            items[curIdx].groupId == items[otherIdx].groupId) {
                            toggleItemHighlight(&items[otherIdx], gfxPage);
                        }
                    }
                    if (items[curDebriefItem].colorTableIdx == 0) {
                        fromColor = COLOR_LIGHTBLUE;
                        toColor = COLOR_MENU_NORMAL;
                        gfx_switchColor(gfxPage, items[curDebriefItem].colorX1, items[curDebriefItem].colorY1, items[curDebriefItem].colorX2, items[curDebriefItem].colorY2, fromColor, toColor);
                        fromColor = COLOR_CYAN;
                        gfx_switchColor(gfxPage, items[curDebriefItem].colorX1, items[curDebriefItem].colorY1, items[curDebriefItem].colorX2, items[curDebriefItem].colorY2, fromColor, toColor);
                        fromColor = COLOR_PANEL_TITLE;
                        gfx_switchColor(gfxPage, items[curDebriefItem].colorX1, items[curDebriefItem].colorY1, items[curDebriefItem].colorX2, items[curDebriefItem].colorY2, fromColor, toColor);
                        fromColor = COLOR_LIGHTCYAN;
                        gfx_switchColor(gfxPage, items[curDebriefItem].colorX1, items[curDebriefItem].colorY1, items[curDebriefItem].colorX2, items[curDebriefItem].colorY2, fromColor, toColor);
                    }
                    if (items[curDebriefItem].colorTableIdx == 1) {
                        fromColor = COLOR_DARKGRAY;
                        toColor = COLOR_LIGHTGRAY;
                        gfx_switchColor(gfxPage, items[curDebriefItem].colorX1, items[curDebriefItem].colorY1, items[curDebriefItem].colorX2, items[curDebriefItem].colorY2, fromColor, toColor);
                    }
                    toggleItemHighlight(&items[curIdx], gfxPage);
                }
                curDebriefItem = curIdx;
                drawDebriefPanel(items, curIdx, gfxPage);
            }
        }
    }
    return curIdx;
}

void toggleItemHighlight(MenuItem *item, struct PageDesc *gfxPage) {
    char stackGapAfterToColor[2];
    int16 toColor;
    char stackGapAfterFromColor[2];
    int16 fromColor;

    (void)stackGapAfterToColor;
    (void)stackGapAfterFromColor;
    if (item->state == MENUSTATE_NORMAL) {
        item->state = MENUSTATE_HIGHLIGHTED;
        fromColor = (uint16)item->colorPair >> 4;
        toColor = item->colorPair & 0xF;
        if (item->colorPair != 0) {
            gfx_switchColor(gfxPage, item->colorX1, item->colorY1, item->colorX2, item->colorY2, fromColor, toColor);
        }
    } else {
        item->state = MENUSTATE_NORMAL;
        fromColor = item->colorPair & 0xF;
        toColor = (uint16)item->colorPair >> 4;
    }
    if (item->colorPair != 0) {
        gfx_switchColor(gfxPage, item->colorX1, item->colorY1, item->colorX2, item->colorY2, fromColor, toColor);
    }
}

int16 isCursorOnItem(const MenuItem *p) {
    if (p->hitX1 <= cursorTipPosX && p->hitX2 >= cursorTipPosX && p->hitY1 <= cursorTipPosY && p->hitY2 >= cursorTipPosY)
        return 1;
    else
        return 0;
}

void waitForMenuInput(const struct CursorBounds *cursorBounds, const MenuItem *menuItem, struct PageDesc *gfxPage) {
    char reserved[2];
    int16 toColor, fromColor, joyBtn0, joyBtn1;
    char stackGapAfterRepeatActive[2];
    char repeatActive;
    int16 keyPressed;

    (void)reserved;
    (void)stackGapAfterRepeatActive;

    colorStylesPtr = colorStyleTable[menuItem->colorTableIdx];
    timerCounter3 = 0;
    joyBtn0 = joyBtn1 = 0;
    inputChanged = selectDone = animationDone = repeatActive = 0;
    if (joyRepeating == 1) {
        timerCounter = 0;
        repeatActive = 1;
    }

    /* pre-loop joystick read */
    if (commonInfo->setupUseJoy == 1) {
        joyBtn0 = misc_readJoyButton(0);
        joyBtn1 = misc_readJoyButton(1);
        pollJoystick();
    }

    /* main loop */
    while (((char)misc_checkKeyBuf() != 0 && joyBtn0 == 0 && joyBtn1 == 0 && joyAxes[0] >= JOY_DEADZONE_LO && joyAxes[0] <= JOY_DEADZONE_HI && joyAxes[1] >= JOY_DEADZONE_LO && joyAxes[1] <= JOY_DEADZONE_HI) || repeatActive == 1) {
        /* joystick repeat handling */
        if (joyRepeating == 1) {
            if (timerCounter > 15) {
                repeatActive = 0;
                joyRepeating = 0;
            }
        }

        /* re-read joystick */
        if (commonInfo->setupUseJoy == 1) {
            joyBtn0 = misc_readJoyButton(0);
            joyBtn1 = misc_readJoyButton(1);
            pollJoystick();
        }

        /* quit check */
        if (cbreakHit != 0) {
            cleanup();
            restoreCBreakHandler();
            exit(0);
        }

        /* animation */
        if (colorAnimEnabled == 1) {
            if (timerCounter3 > 6) {
                timerCounter3 = 0;
                fromColor = colorStylesPtr[colorAnimIdx + 1] >> 4;
                toColor = colorStylesPtr[colorAnimIdx + 1] & 0xF;
                gfx_switchColor(gfxPage, menuItem->colorX1, menuItem->colorY1, menuItem->colorX2, menuItem->colorY2, fromColor, toColor);
                colorAnimIdx++;
                colorAnimIdx = (uint16)colorAnimIdx % *colorStylesPtr;
            }
        }

        /* sprite section */
        if ((menuItem->flags & MENUITEM_HAS_SPRITE) && (menuItem->flags & MENUITEM_SPRITE_BLINK) && timerCounter4 > 18) {
            timerCounter4 = 0;
            if (spriteToggle != 0) {
                switch (missionTrackRecords[trackReplayPosition].type & STATUS_TYPE_MASK) {
                case EVENT_TARGET_DESTROYED:
                case EVENT_UNARMED_TARGET_DESTROYED:
                    spriteTargetBlink->dstX = cellXToScreen(missionTrackRecords[trackReplayPosition].mapCellX) + mapViewX1 - 2;
                    spriteTargetBlink->dstY = cellYToScreen(missionTrackRecords[trackReplayPosition].mapCellY) + mapViewY1 - 2;
                    if (targetObjectTable[missionTrackRecords[trackReplayPosition].arg & UNIT_ID_MASK].flags & TARGETF_BOAT) {
                        spriteTargetBlink->srcX = 286;
                    } else {
                        spriteTargetBlink->srcX = 301;
                    }
                    gfx_blitSprite(spriteTargetBlink);
                    break;
                case EVENT_AIRCRAFT_SHOT_DOWN:
                    spriteAircraftBlink->dstX = cellXToScreen(missionTrackRecords[trackReplayPosition].mapCellX) + mapViewX1 - 2;
                    spriteAircraftBlink->dstY = cellYToScreen(missionTrackRecords[trackReplayPosition].mapCellY) + mapViewY1 - 2;
                    gfx_blitSprite(spriteAircraftBlink);
                    break;
                case EVENT_OBJECT_DESTROYED:
                    spriteObjectBlink->dstX = cellXToScreen(missionTrackRecords[trackReplayPosition].mapCellX) + mapViewX1 - 2;
                    spriteObjectBlink->dstY = cellYToScreen(missionTrackRecords[trackReplayPosition].mapCellY) + mapViewY1 - 2;
                    gfx_blitSprite(spriteObjectBlink);
                    break;
                case EVENT_HIT_BY_MISSILE:
                    spriteDotBlink->dstX = cellXToScreen(missionTrackRecords[trackReplayPosition].mapCellX) + mapViewX1;
                    spriteDotBlink->dstY = cellYToScreen(missionTrackRecords[trackReplayPosition].mapCellY) + mapViewY1;
                    gfx_blitSprite(spriteDotBlink);
                    break;
                case EVENT_MISSION_START_END:
                    spriteAircraftBlink->dstX = cellXToScreen(missionTrackRecords[trackReplayPosition].mapCellX) + mapViewX1 - 2;
                    spriteAircraftBlink->dstY = cellYToScreen(missionTrackRecords[trackReplayPosition].mapCellY) + mapViewY1 - 2;
                    gfx_blitSprite(spriteAircraftBlink);
                    break;
                case EVENT_RESUPPLIED:
                    spriteDotBlink->dstX = cellXToScreen(missionTrackRecords[trackReplayPosition].mapCellX) + mapViewX1;
                    spriteDotBlink->dstY = cellYToScreen(missionTrackRecords[trackReplayPosition].mapCellY) + mapViewY1;
                    gfx_blitSprite(spriteDotBlink);
                    break;
                }
            } else {
                /* Moving this gap to function scope changes the relocation order. */
                char stackGapAfterKeyPressed[2];

                (void)stackGapAfterKeyPressed;
                drawEventSprite(trackReplayPosition);
            }
            spriteToggle = (spriteToggle == 0);
        }
    }

    /* post-loop input handling */
    if ((char)misc_checkKeyBuf() == 0) {
        keyPressed = misc_getKey();
    } else {
        if (joyBtn0 == 1) {
            keyPressed = KEYCODE_ENTER;
        } else if (joyBtn1 == 1) {
            keyPressed = KEYCODE_ESC;
        } else if (joyAxes[0] < JOY_DEADZONE_LO) {
            keyPressed = KEYCODE_LEFTARROW;
            joyRepeating = 1;
        } else if (joyAxes[0] > JOY_DEADZONE_HI) {
            keyPressed = KEYCODE_RIGHTARROW;
            joyRepeating = 1;
        } else if (joyAxes[1] < JOY_DEADZONE_LO) {
            keyPressed = KEYCODE_UPARROW;
            joyRepeating = 1;
        } else if (joyAxes[1] > JOY_DEADZONE_HI) {
            keyPressed = KEYCODE_DNARROW;
            joyRepeating = 1;
        }
    }

    /* process key */
    if ((char)keyPressed == KEYCODE_ENTER) {
        selectDone = 1;
    }
    if (keyPressed == KEYCODE_ALTQ) {
        cbreakHit = 1;
        selectDone = 1;
    }
    if (keyPressed == KEYCODE_UPARROW) {
        cursorTipPosY -= cursorBounds->stepY;
        if (cursorBounds->minY > (int16)cursorTipPosY) {
            cursorTipPosY = cursorBounds->minY;
        }
        inputChanged = 1;
    }
    if (keyPressed == KEYCODE_DNARROW) {
        cursorTipPosY += cursorBounds->stepY;
        if (cursorTipPosY > cursorBounds->maxY) {
            cursorTipPosY = cursorBounds->maxY;
        }
        inputChanged = 1;
    }
    if (keyPressed == KEYCODE_RIGHTARROW) {
        cursorTipPosX += cursorBounds->stepX;
        if (cursorTipPosX > cursorBounds->maxX) {
            cursorTipPosX = cursorBounds->maxX;
        }
        inputChanged = 1;
    }
    if (keyPressed == KEYCODE_LEFTARROW) {
        cursorTipPosX -= cursorBounds->stepX;
        if (cursorBounds->minX > (int16)cursorTipPosX) {
            cursorTipPosX = cursorBounds->minX;
        }
        if (cursorBounds->minY > (int16)cursorTipPosY) {
            cursorTipPosX += cursorBounds->stepX;
        }
        inputChanged = 1;
    }

    /* final cleanup */
    if (menuItem->flags & MENUITEM_HAS_SPRITE) {
        if (menuItem->flags & MENUITEM_SPRITE_BLINK) {
            drawEventSprite(trackReplayPosition);
        }
    }
}

void drawDebriefPanel(const MenuItem *items, uint16 index, struct PageDesc *gfxPage) {
    char newline[2];
    char blueCode[2];
    char purpleCode[2];
    char blackCode[4];
    int16 eventPic; /* never used, showEventPopup() has it */
    uint16 unitId;
    char numBuf[20];

    (void)eventPic;
    newline[0] = 0x0a;
    newline[1] = 0;
    blueCode[0] = TEXT_COLOR_CODE | COLOR_LIGHTBLUE;
    blueCode[1] = 0;
    purpleCode[0] = TEXT_COLOR_CODE | COLOR_PANEL_TITLE;
    purpleCode[1] = 0;
    blackCode[0] = TEXT_COLOR_CODE | COLOR_BLACK;
    blackCode[1] = 0;
    if ((items[index].flags & MENUITEM_HAS_SPRITE) != 0) {
        if ((items[index].flags & MENUITEM_TYPE_MASK) == MENUITEM_TYPE_EXIT) {
            /* Section 1: mission complete display */
            clearRect(gfxPage, 235, 10, SCREEN_MAXX, 149);
            gfxPage->color = 0;
            strcpy(reportString, blueCode);
            strcat(reportString, "Press Selector to exit Debriefing");
            drawWrappedText(gfxPage, reportString, 80, 240, 130, 8);
            clearRect(gfxPage, 240, 100, 300, 126);
            if (eventPopupShown == 1) {
                gfx_copyRect(1, 0, POPUP_SAVE_Y, 0, eventPicX, eventPicY, POPUP_WIDTH, POPUP_HEIGHT);
                eventPopupShown = 0;
            }
            trackReplayPosition = 0;
            totalEvents = drawFlightPath(gfxPage, ALL_RECORDS);
            totalPoints = calcMissionScore(totalEvents);
            strcpy(reportString, TEXT_PANEL_TITLE);
            strcat(reportString, "OVERALL");
            drawStringCentered(gfxPage, reportString, 232, 70, 87);
            strcpy(reportString, "MISSION RATING");
            drawStringCentered(gfxPage, reportString, 232, 78, 87);
            strcpy(reportString, TEXT_BLACK);
            formatLong(totalPoints, numBuf);
            strcat(reportString, numBuf);
            drawStringCentered(gfxPage, reportString, 232, 86, 87);
            if (commonInfo->trainingFlag != 0) {
                drawStringCentered(gfxPage, TEXT_RED "Training Score", 232, 96, 87);
                drawStringCentered(gfxPage, "NOT Recorded !", 232, 104, 87);
            } else {
                strcpy(reportString, TEXT_PANEL_TITLE);
                strcat(reportString, "CAREER TOTAL");
                drawStringCentered(gfxPage, reportString, 232, 108, 87);
                strcpy(reportString, TEXT_BLACK);
                formatLong(gameVars->totalScore + totalPoints, numBuf);
                strcat(reportString, numBuf);
                drawStringCentered(gfxPage, reportString, 232, 116, 87);
            }
            gfxPage->color = COLOR_PANEL_TITLE;
            strcpy(reportString, "MISSION SUMMARY");
            drawStringCentered(gfxPage, reportString, 232, 20, 87);
            gfxPage->color = 0;
            strcpy(reportString, "Pri/Sec Targets");
            drawStringAt(gfxPage, reportString, 240, 30);
            formatInt(primaryHits + secondaryGoalBombed, reportString);
            drawStringAt(gfxPage, reportString, 305, 30);
            strcpy(reportString, "Other Targets");
            drawStringAt(gfxPage, reportString, 240, 38);
            formatInt(enemyStructuresLost + enemyTargetBombedTotal - primaryHits - secondaryGoalBombed, reportString);
            drawStringAt(gfxPage, reportString, 305, 38);
            strcpy(reportString, "Enemy Planes");
            drawStringAt(gfxPage, reportString, 240, 46);
            formatInt(enemyPlanesDowned, reportString);
            drawStringAt(gfxPage, reportString, 305, 46);
            strcpy(reportString, "Friendly Targets");
            drawStringAt(gfxPage, reportString, 240, 54);
            formatInt(ownStructuresLost + ownTargetBombedTotal + ownPlanesDowned, reportString);
            drawStringAt(gfxPage, reportString, 305, 54);
            doReplayRestart = 1;
        }
        if ((items[index].flags & MENUITEM_SPRITE_BLINK) == 0)
            return;
        if (doReplayRestart == 1) {
            doReplayRestart = 0;
            eventPopupShown = 0;
            gfx_blitSprite(spriteMapArea);
            trackReplayPosition = prevTrackX = prevTrackY = 0;
            clearRect(gfxPage, 235, 10, SCREEN_MAXX, 149);
            totalPoints = calcMissionScore(SCORE_ALL_EVENTS);
            strcpy(reportString, TEXT_PANEL_TITLE);
            strcat(reportString, "OVERALL");
            drawStringCentered(gfxPage, reportString, 232, 100, 87);
            strcpy(reportString, "MISSION RATING");
            drawStringCentered(gfxPage, reportString, 232, 108, 87);
            strcpy(reportString, TEXT_BLACK);
            formatLong(totalPoints, numBuf);
            strcat(reportString, numBuf);
            drawStringCentered(gfxPage, reportString, 232, 116, 87);
        }
        clearRect(gfxPage, 235, 10, SCREEN_MAXX, 99);
        gfxPage->color = COLOR_PANEL_TITLE;
        strcpy(reportString, "MISSION EVENT");
        drawStringCentered(gfxPage, reportString, 232, 20, 87);
        strcpy(reportString, "TIME: " TEXT_BLACK);
        strcat(reportString, formatFlightTime(missionTrackRecords[trackReplayPosition].tick, numBuf));
        drawStringAt(gfxPage, reportString, 240, 30);
        unitId = missionTrackRecords[trackReplayPosition].arg & UNIT_ID_MASK;
        switch (missionTrackRecords[trackReplayPosition].type & STATUS_TYPE_MASK) {
        case EVENT_TARGET_DESTROYED:
        case EVENT_UNARMED_TARGET_DESTROYED:
            if (targetObjectTable[unitId].placeIdx != 0) {
                strcpy(reportString, placeNames[targetObjectTable[unitId].placeIdx]);
                strcat(reportString, " ");
                strcat(reportString, placeNames[targetObjectTable[unitId].objectIdx & OBJECT_ID_MASK]);
                strcat(reportString, " destroyed");
            } else {
                strcpy(reportString, placeNames[targetObjectTable[unitId].objectIdx & OBJECT_ID_MASK]);
                strcat(reportString, " destroyed");
            }
            break;
        case EVENT_AIRCRAFT_SHOT_DOWN:
            strcpy(reportString, aircraftTypes[unitId].name);
            strcat(reportString, " ");
            strcat(reportString, aircraftTypes[unitId].altName);
            strcat(reportString, " shot down");
            break;
        case EVENT_OBJECT_DESTROYED:
            strcpy(reportString, placeNames[unitId]);
            strcat(reportString, " destroyed");
            break;
        case EVENT_RESUPPLIED:
            if (targetObjectTable[unitId].placeIdx != 0) {
                strcpy(reportString, placeNames[targetObjectTable[unitId].placeIdx]);
                strcat(reportString, " ");
                strcat(reportString, placeNames[targetObjectTable[unitId].objectIdx & OBJECT_ID_MASK]);
                strcat(reportString, " - Rearmed/Refueled");
            } else {
                strcpy(reportString, placeNames[targetObjectTable[unitId].objectIdx & OBJECT_ID_MASK]);
                strcat(reportString, " - Rearmed/Refueled");
            }
            break;
        case EVENT_HIT_BY_MISSILE:
            strcpy(reportString, "Hit by ");
            strcat(reportString, weaponSpecs[unitId].name);
            strcat(reportString, " missile");
            break;
        case EVENT_MISSION_START_END:
            if (trackReplayPosition == 0) {
                strcpy(reportString, "Takeoff point:");
                if (targetObjectTable[targetData[0].baseIdx].placeIdx != 0) {
                    strcat(reportString, placeNames[targetObjectTable[targetData[0].baseIdx].placeIdx]);
                } else {
                    strcat(reportString, placeNames[(uint8)targetObjectTable[targetData[0].baseIdx].objectIdx]);
                }
            } else {
                strcpy(reportString, "Mission end:\n");
                switch (commonInfo->landingType) {
                case LANDING_CRASHED:
                    strcat(reportString, "Crashed");
                    break;
                case LANDING_EJECTED:
                    if (commonInfo->missionOutcome == OUTCOME_SURVIVED && endSide != 0) {
                        strcat(reportString, "Good Bailout");
                    } else if (commonInfo->missionOutcome == OUTCOME_SURVIVED && endSide == 0) {
                        strcat(reportString, "Captured");
                    } else {
                        strcat(reportString, "Bailed & Died");
                    }
                    break;
                case LANDING_SAFE:
                    strcat(reportString, "Good Landing");
                    break;
                }
            }
            break;
        }
        drawWrappedText(gfxPage, reportString, 80, 240, 38, 8);
        if (missionTrackRecords[trackReplayPosition].type & STATUS_PRIMARY_HIT) {
            strcpy(reportString, TEXT_LIGHTRED
                   "PRIMARY OBJECTIVE");
            drawStringCentered(gfxPage, reportString, 232, gfxPage->y, 87);
        }
        if (missionTrackRecords[trackReplayPosition].type & STATUS_SECONDARY_HIT) {
            strcpy(reportString, TEXT_LIGHTRED
                   "SECNDRY OBJECTIVE");
            drawStringCentered(gfxPage, reportString, 232, gfxPage->y, 87);
        }
        totalPoints = calcMissionScore(trackReplayPosition);
        strcpy(reportString, TEXT_PANEL_TITLE);
        strcat(reportString, "CUMULATIVE");
        drawStringCentered(gfxPage, reportString, 232, 70, 87);
        strcpy(reportString, "MISSION RATING");
        drawStringCentered(gfxPage, reportString, 232, 78, 87);
        strcpy(reportString, TEXT_BLACK);
        formatLong(totalPoints, numBuf);
        strcat(reportString, numBuf);
        drawStringCentered(gfxPage, reportString, 232, 86, 87);
        showEventPopup();
        strcpy(reportString, blueCode);
        strcat(reportString, "Press Selector for next mission event");
        drawWrappedText(gfxPage, reportString, 80, 240, 130, 8);
    }
}

void drawEventSprite(int16 recordIdx) {
    switch (missionTrackRecords[recordIdx].type & STATUS_TYPE_MASK) {
    case EVENT_TARGET_DESTROYED:
    case EVENT_UNARMED_TARGET_DESTROYED:
        spriteTarget->dstX = cellXToScreen(missionTrackRecords[recordIdx].mapCellX) + mapViewX1 - 2;
        spriteTarget->dstY = cellYToScreen(missionTrackRecords[recordIdx].mapCellY) + mapViewY1 - 2;
        // BUGFIX: this looks at the event being replayed instead of recordIdx, so when the whole flight is drawn all
        // destroyed targets get the same symbol, ship or ground.
        if (targetObjectTable[missionTrackRecords[trackReplayPosition].arg & UNIT_ID_MASK].flags & TARGETF_BOAT) {
            spriteTarget->srcX = 286;
        } else {
            spriteTarget->srcX = 301;
        }
        gfx_blitSprite(spriteTarget);
        break;
    case EVENT_AIRCRAFT_SHOT_DOWN:
        spriteAircraft->dstX = cellXToScreen(missionTrackRecords[recordIdx].mapCellX) + mapViewX1 - 2;
        spriteAircraft->dstY = cellYToScreen(missionTrackRecords[recordIdx].mapCellY) + mapViewY1 - 2;
        gfx_blitSprite(spriteAircraft);
        break;
    case EVENT_OBJECT_DESTROYED:
        spriteObject->dstX = cellXToScreen(missionTrackRecords[recordIdx].mapCellX) + mapViewX1 - 2;
        spriteObject->dstY = cellYToScreen(missionTrackRecords[recordIdx].mapCellY) + mapViewY1 - 2;
        gfx_blitSprite(spriteObject);
        break;
    case EVENT_HIT_BY_MISSILE:
        spriteDot->dstX = cellXToScreen(missionTrackRecords[recordIdx].mapCellX) + mapViewX1;
        spriteDot->dstY = cellYToScreen(missionTrackRecords[recordIdx].mapCellY) + mapViewY1;
        gfx_blitSprite(spriteDot);
        break;
    case EVENT_MISSION_START_END:
        spriteAircraft->dstX = cellXToScreen(missionTrackRecords[recordIdx].mapCellX) + mapViewX1 - 2;
        spriteAircraft->dstY = cellYToScreen(missionTrackRecords[recordIdx].mapCellY) + mapViewY1 - 2;
        gfx_blitSprite(spriteAircraft);
        break;
    case EVENT_RESUPPLIED:
        spriteDot->dstX = cellXToScreen(missionTrackRecords[recordIdx].mapCellX) + mapViewX1;
        spriteDot->dstY = cellYToScreen(missionTrackRecords[recordIdx].mapCellY) + mapViewY1;
        gfx_blitSprite(spriteDot);
        break;
    }
}

void replayToNextEvent(struct PageDesc *gfxPage) {
    char numBuf[22];

    if (eventPopupShown == 1) {
        gfx_copyRect(1, 0, POPUP_SAVE_Y, 0, eventPicX, eventPicY, POPUP_WIDTH, POPUP_HEIGHT);
        eventPopupShown = 0;
    }
    clearRect(gfxPage, 233, 30, SCREEN_MAXX, 69);
    drawStringAt(gfxPage, TEXT_BLACK "In-Flight",
                 240, 38);
    while ((missionTrackRecords[++trackReplayPosition].type & STATUS_TYPE_MASK) != 0 && (missionTrackRecords[trackReplayPosition].type & STATUS_TYPE_MASK) == EVENT_TIMESTAMP) {
        /* Moving this gap to function scope changes the relocation order. */
        char stackGapAfterNumBuf[2];

        (void)stackGapAfterNumBuf;
        clearRect(gfxPage, 240, 30, SCREEN_MAXX, 37);
        strcpy(reportString, TEXT_PANEL_TITLE
               "TIME: " TEXT_BLACK);
        strcat(reportString, formatFlightTime(missionTrackRecords[trackReplayPosition].tick, numBuf));
        drawStringAt(gfxPage, reportString, 240, 30);
        gfx_setColor(COLOR_BLACK);
        if (prevTrackX == 0 && prevTrackY == 0) {
            drawFlightLine(missionTrackRecords[0].mapCellX, missionTrackRecords[0].mapCellY, missionTrackRecords[trackReplayPosition].mapCellX, missionTrackRecords[trackReplayPosition].mapCellY);
            prevTrackX = missionTrackRecords[trackReplayPosition].mapCellX;
            prevTrackY = missionTrackRecords[trackReplayPosition].mapCellY;
        } else {
            legEndMapX = missionTrackRecords[trackReplayPosition].mapCellX;
            legEndMapY = missionTrackRecords[trackReplayPosition].mapCellY;
            drawFlightLine(legEndMapX, legEndMapY, prevTrackX, prevTrackY);
            prevTrackX = legEndMapX;
            prevTrackY = legEndMapY;
        }
        totalPoints = calcMissionScore(trackReplayPosition);
        strcpy(reportString, TEXT_BLACK);
        formatLong(totalPoints, numBuf);
        strcat(reportString, numBuf);
        clearRect(gfxPage, 232, 86, SCREEN_MAXX, 94);
        drawStringCentered(gfxPage, reportString, 232, 86, 87);
        timerCounter = 0;
        while (timerCounter <= 5) {
        }
    }
    if (!(missionTrackRecords[trackReplayPosition].type & STATUS_TYPE_MASK)) {
        trackReplayPosition--;
    }
    gfx_setColor(COLOR_BLACK);
    if (prevTrackX == 0 && prevTrackY == 0) {
        drawFlightLine(missionTrackRecords[0].mapCellX, missionTrackRecords[0].mapCellY, missionTrackRecords[trackReplayPosition].mapCellX, missionTrackRecords[trackReplayPosition].mapCellY);
        prevTrackX = missionTrackRecords[trackReplayPosition].mapCellX;
        prevTrackY = missionTrackRecords[trackReplayPosition].mapCellY;
    } else {
        legEndMapX = missionTrackRecords[trackReplayPosition].mapCellX;
        legEndMapY = missionTrackRecords[trackReplayPosition].mapCellY;
        drawFlightLine(legEndMapX, legEndMapY, prevTrackX, prevTrackY);
        prevTrackX = legEndMapX;
        prevTrackY = legEndMapY;
    }
}

uint16 drawFlightPath(struct PageDesc *gfxPage, uint16 maxRecord) {
    uint16 recordIdx;
    int16 currX, currY, prevX, prevY;
    char numBuf[20]; /* never used, it has the size of the one in drawDebriefPanel */

    (void)numBuf;
    recordIdx = -1;
    while ((missionTrackRecords[++recordIdx].type & STATUS_TYPE_MASK) != 0 && recordIdx <= maxRecord) {
        gfx_setColor(COLOR_BLACK);
        if (recordIdx == 0) {
            plotMapPoint(missionTrackRecords[0].mapCellX, missionTrackRecords[0].mapCellY, 0, 0);
            prevX = missionTrackRecords[0].mapCellX;
            prevY = missionTrackRecords[0].mapCellY;
        } else {
            currX = missionTrackRecords[recordIdx].mapCellX;
            currY = missionTrackRecords[recordIdx].mapCellY;
            drawFlightLine(currX, currY, prevX, prevY);
            prevX = currX;
            prevY = currY;
        }
    }
    recordIdx = -1;
    while ((missionTrackRecords[++recordIdx].type & STATUS_TYPE_MASK) != 0 && recordIdx <= maxRecord) {
        if ((missionTrackRecords[recordIdx].type & STATUS_TYPE_MASK) != EVENT_TIMESTAMP) {
            drawEventSprite(recordIdx);
        }
    }
    recordIdx--;
    return recordIdx;
}

char *formatFlightTime(uint16 timeValue, char *buffer) {
    int16 timeBits, hours, minutes, seconds;

    timeBits = targetData[0].missionNum + targetData[1].missionNum;
    nightMode = (timeBits & 3) == 0;
    if (targetData[0].missionType == MISSION_PHOTOGRAPH || targetData[1].missionType == MISSION_PHOTOGRAPH) {
        nightMode = 0;
    }
    if (targetData[0].missionType == MISSION_LANDING || targetData[1].missionType == MISSION_LANDING) {
        nightMode = 1;
    }
    timeValue += (timeBits & 0xF) << 8;
    strcpy(buffer, "00:00:00");
    hours = timeValue / 1800;
    buffer[0] += nightMode + 1;
    buffer[1] += hours % 10;
    minutes = (timeValue / 30) % 60;
    buffer[3] += minutes / 10;
    buffer[4] += minutes % 10;
    seconds = (timeValue * 2) % 60;
    buffer[6] += seconds / 10;
    buffer[7] += seconds % 10;
    return buffer;
}

uint16 cellXToScreen(uint8 mapCell) {
    return (mapCell << 7) / MAP_SCALE_X;
}

uint16 cellYToScreen(uint8 mapCell) {
    return (mapCell << 7) / MAP_SCALE_Y;
}

/* egame's plotMapObject() draws a square of 2 x 2 for big */
void plotMapPoint(int16 x, int16 y, int16 color, int16 big) {
    uint16 sx, sy;
    (void)big;
    sx = cellXToScreen(x);
    sy = cellYToScreen(y);
    if (color != -1 &&
        sx >= mapViewX1 &&
        sx < mapViewX2 &&
        sy >= mapViewY1 &&
        sy < mapViewY2) {
        drawMapPixel(sx, sy, color);
    }
}

void drawFlightLine(int16 x1, int16 y1, int16 x2, int16 y2) {
    drawClippedLineEx(cellXToScreen(x1), cellYToScreen(y1), cellXToScreen(x2), cellYToScreen(y2), mapViewX1, mapViewX2, mapViewY1, mapViewY2, 1);
}

void drawClippedLine(int16 x1, int16 y1, int16 x2, int16 y2) {
    drawClippedLineEx(x1, y1, x2, y2, mapViewX1, mapViewX2, mapViewY1, mapViewY2, 1);
}

/* The same as drawClippedLineRegion() of egame, but without drawing on both pages */
void drawClippedLineEx(int16 x1, int16 y1, int16 x2, int16 y2, int16 clipLeft, int16 clipRight, int16 clipTop, int16 clipBottom, int16 drawBothPages) {
    int16 viewHeight, viewWidth;
    (void)drawBothPages;
    viewWidth = clipRight - clipLeft;
    viewHeight = clipBottom - clipTop;
    gfx_setBlitOffset(gfx_calcRowAddr(clipLeft, clipTop));
    clipMaxX = viewWidth - 1;
    clipMaxY = viewHeight - 1;
    gfx_setOvlVal1(clipMaxY);
    gfx_setOvlVal2(clipMaxX);
    lineX1 = x1;
    lineY1 = y1;
    lineX2 = x2;
    lineY2 = y2;
    drawClipLine();
    gfx_nop23();
    clipMaxX = SCREEN_MAXX;
    clipMaxY = SCREEN_MAXY;
    gfx_setOvlVal1(SCREEN_MAXY);
    gfx_setOvlVal2(clipMaxX);
    gfx_setBlitOffset(0);
}

void drawMapPixel(int16 x, int16 y, int16 color) {
    (void)color;
    drawClippedLine(x, y, x, y);
}

int32 calcMissionScore(uint16 lastRecord) {
    char stackGapAfterEnemyThreatValue[2];
    int16 enemyThreatValue, missionEndSeen;
    uint16 recordIdx;
    int32 score;
    int16 unitId, weaponLoadsUsed;

    (void)stackGapAfterEnemyThreatValue;

    enemyPlanesDowned = enemyStructuresLost = ownPlanesDowned = ownStructuresLost = enemyTargetBombedTotal = ownTargetBombedTotal = primaryHits = secondaryGoalBombed = missionEndSeen = 0;
    weaponLoadsUsed = 1;
    score = 0;

    enemyThreatValue = commonInfo->weaponCount[WEAPONCOUNT_THREAT_RATING];
    if (enemyThreatValue > 15) {
        enemyThreatValue = 15;
    }

    for (recordIdx = 0; recordIdx <= lastRecord && missionTrackRecords[recordIdx].type; recordIdx++) {
        unitId = missionTrackRecords[recordIdx].arg;
        switch (missionTrackRecords[recordIdx].type & STATUS_TYPE_MASK) {
        case EVENT_MISSION_START_END:
            if (recordIdx != 0) {
                missionEndSeen = 1;
            }
            break;
        case EVENT_TARGET_DESTROYED:
        case EVENT_UNARMED_TARGET_DESTROYED:
            if (missionTrackRecords[recordIdx].type & STATUS_PRIMARY_HIT) {
                primaryHits = 1;
                enemyTargetBombedTotal++;
            } else if (missionTrackRecords[recordIdx].type & STATUS_SECONDARY_HIT) {
                secondaryGoalBombed = 1;
                enemyTargetBombedTotal++;
                // BUGFIX: unitId is an index into targetObjectTable here, but unitSideTable goes by kind of object, so
                // the side of an unrelated object decides if the target is friendly. The index should be
                // targetObjectTable[unitId].objectIdx & OBJECT_ID_MASK.
            } else if (unitSideTable[unitId & UNIT_ID_MASK] & UNITSIDE_FRIENDLY) {
                ownTargetBombedTotal++;
            } else if (!(targetObjectTable[unitId].flags & (TARGETF_NEUTRAL | TARGETF_FRIENDLY))) {
                enemyTargetBombedTotal++;
            } else {
                ownTargetBombedTotal++;
            }
            break;
        case EVENT_AIRCRAFT_SHOT_DOWN:
            if (missionTrackRecords[recordIdx].type & STATUS_PRIMARY_HIT) {
                primaryHits = 1;
                enemyPlanesDowned++;
            } else if (missionTrackRecords[recordIdx].type & STATUS_SECONDARY_HIT) {
                secondaryGoalBombed = 1;
                enemyPlanesDowned++;
            } else if (aircraftTypes[unitId & UNIT_ID_MASK].radarType == -1) {
                ownPlanesDowned++;
            } else {
                enemyPlanesDowned++;
            }
            break;
        case EVENT_OBJECT_DESTROYED:
            if (missionTrackRecords[recordIdx].type & STATUS_PRIMARY_HIT) {
                primaryHits = 1;
                enemyStructuresLost++;
            } else if (missionTrackRecords[recordIdx].type & STATUS_SECONDARY_HIT) {
                secondaryGoalBombed = 1;
                enemyStructuresLost++;
            } else if (unitSideTable[unitId & UNIT_ID_MASK] & UNITSIDE_FRIENDLY) {
                ownStructuresLost++;
            } else {
                if (!(mapCellSides[(uint8)missionTrackRecords[recordIdx].mapCellY >> 4][(uint8)missionTrackRecords[recordIdx].mapCellX >> 4] & MAPCELL_SIDE_MASK)) {
                    enemyStructuresLost++;
                } else {
                    ownStructuresLost++;
                }
            }
            break;
        case EVENT_RESUPPLIED:
            weaponLoadsUsed++;
            break;
        }
    }

    score = (int32)((enemyTargetBombedTotal - ownTargetBombedTotal * 2) * enemyThreatValue * 25) + (int32)((enemyPlanesDowned - ownPlanesDowned * 2) * (gameVars->difficulty + 1) * 50) + (int32)((enemyStructuresLost - ownStructuresLost * 2) * enemyThreatValue * 20) + (int32)(enemyThreatValue * primaryHits * 200) + (int32)(enemyThreatValue * secondaryGoalBombed * 100);

    score = score * 2 / (weaponLoadsUsed + 1);

    if (missionEndSeen != 0) {
        if (score < 0) {
            score = 0;
        }
        switch (commonInfo->landingType) {
        case LANDING_CRASHED:
            score /= 2;
            break;
        case LANDING_EJECTED:
            score = score * 3 / 4;
            break;
        }
    }

    return score;
}

/* Popup sprite coordinate tables (18 entries each, as int arrays) */
const int16 popupSpriteY[] = {0, 0, 0, 0, 0, 0, 40, 40, 40, 40, 40, 40, 80, 80, 80, 80, 80, 80};
const int16 popupSpriteX[] = {0, 48, 96, 144, 192, 240, 0, 48, 96, 144, 192, 240, 0, 48, 96, 144, 192, 240};

void showEventPopup(void) {
    uint16 unitId; /* never used, drawDebriefPanel() has it */
    int16 eventPic;

    (void)unitId;

    if (eventPopupShown == 1) {
        gfx_copyRect(1, 0, POPUP_SAVE_Y, 0, eventPicX, eventPicY, POPUP_WIDTH, POPUP_HEIGHT);
        eventPopupShown = 0;
    }
    eventPic = missionTrackRecords[trackReplayPosition].type & STATUS_TYPE_MASK;
    switch (eventPic) {
    case EVENT_TARGET_DESTROYED:
        if (targetObjectTable[missionTrackRecords[trackReplayPosition].arg & UNIT_ID_MASK].flags & TARGETF_BOAT) {
            eventPic = POPUP_PIC_SHIP_DESTROYED;
        } else {
            eventPic = POPUP_PIC_RADAR_DESTROYED;
        }
        break;
    case EVENT_UNARMED_TARGET_DESTROYED:
        eventPic = POPUP_PIC_EXPLOSION;
        break;
    case EVENT_AIRCRAFT_SHOT_DOWN:
        eventPic = POPUP_PIC_PLANE_SHOT_DOWN;
        break;
    case EVENT_OBJECT_DESTROYED:
        eventPic = POPUP_PIC_EXPLOSION;
        break;
    case EVENT_HIT_BY_MISSILE:
        eventPic = POPUP_PIC_HIT_BY_MISSILE;
        break;
    case EVENT_MISSION_START_END:
        if (trackReplayPosition == 0) {
            eventPic = POPUP_PIC_TAKEOFF;
        } else {
            if (commonInfo->landingType == LANDING_SAFE) {
                doReplayRestart = 1;
                eventPic = POPUP_PIC_LANDING;
            } else if (commonInfo->landingType == LANDING_CRASHED) {
                doReplayRestart = 1;
                eventPic = POPUP_PIC_CRASHED;
            } else if (endSide == 0) {
                doReplayRestart = 1;
                eventPic = POPUP_PIC_CAPTURED;
            } else {
                doReplayRestart = 1;
                eventPic = POPUP_PIC_EJECTED;
            }
        }
        break;
    case EVENT_RESUPPLIED:
        eventPic = POPUP_PIC_REARMING;
        break;
    }
    if ((cellXToScreen(missionTrackRecords[trackReplayPosition].mapCellX) + mapViewX1) < 115 &&
        (cellYToScreen(missionTrackRecords[trackReplayPosition].mapCellY) + mapViewY1) < 89) {
        eventPicX = cellXToScreen(missionTrackRecords[trackReplayPosition].mapCellX) + mapViewX1 + 10;
        eventPicY = cellYToScreen(missionTrackRecords[trackReplayPosition].mapCellY) + mapViewY1 + 10;
    } else if ((cellXToScreen(missionTrackRecords[trackReplayPosition].mapCellX) + mapViewX1) >= 115 &&
               (cellYToScreen(missionTrackRecords[trackReplayPosition].mapCellY) + mapViewY1) < 89) {
        eventPicX = cellXToScreen(missionTrackRecords[trackReplayPosition].mapCellX) + mapViewX1 - 58;
        eventPicY = cellYToScreen(missionTrackRecords[trackReplayPosition].mapCellY) + mapViewY1 + 10;
    } else if ((cellXToScreen(missionTrackRecords[trackReplayPosition].mapCellX) + mapViewX1) >= 115 &&
               (cellYToScreen(missionTrackRecords[trackReplayPosition].mapCellY) + mapViewY1) >= 89) {
        eventPicX = cellXToScreen(missionTrackRecords[trackReplayPosition].mapCellX) + mapViewX1 - 58;
        eventPicY = cellYToScreen(missionTrackRecords[trackReplayPosition].mapCellY) + mapViewY1 - 40;
    } else {
        eventPicX = cellXToScreen(missionTrackRecords[trackReplayPosition].mapCellX) + mapViewX1 + 10;
        eventPicY = cellYToScreen(missionTrackRecords[trackReplayPosition].mapCellY) + mapViewY1 - 40;
    }
    gfx_copyRect(0, eventPicX, eventPicY, 1, 0, POPUP_SAVE_Y, POPUP_WIDTH, POPUP_HEIGHT);
    gfx_copyRect(1, popupSpriteX[eventPic], popupSpriteY[eventPic], 0, eventPicX, eventPicY, POPUP_WIDTH, POPUP_HEIGHT);
    eventPopupShown = 1;
}
