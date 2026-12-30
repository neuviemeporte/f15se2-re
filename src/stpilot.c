/* stpilot.c - the pilot roster: selecting, naming, loading and saving pilots */
#include "stcode.h"
#include "stdata.h"
#include "stmain.h"
#include "stmissn.h"
#include "stpilot.h"
#include "stsprit.h"
#include "sttypes.h"
#include "const.h"
#include "slot.h"
#include "comm.h"
#include "shared/common.h"
#include "log.h"

#include <stdio.h>
#include <dos.h>
#include <string.h>

int16 selectedPilotNo;
struct Pilot hallOfFame[8];

/* Private helpers for this translation unit. */
void updateHallfame();
void drawPilotRoster(void);
void drawPilotEntry(int16);
void processPilotInput();
void gameDataToPilot(struct Pilot *pilot);
void pilotToGameData(const struct Pilot *pilot);
void inputPilotName(struct PageDesc *page, int16 maxLength, int16 charWidth, int16 height, struct Pilot *pilot);
void loadHallfame(void);
void saveHallfame();
int16 isKeyOrJoyPending();
int16 readKeyOrJoy();

uint8 pilotSelectFlag = 0;

/* The screen, and the same with the font of the line at the bottom */
struct PageDesc screenDesc = {
    0,                    /* page */
    TEXTMODE_TRANSPARENT, /* textMode */
    COLOR_LIGHTGRAY,      /* color */
    COLOR_BLACK,          /* bgColor */
    0, 0,                 /* x, y */
    FONT_NORMAL,          /* font */
    0, 0, 0, 0            /* clipTop, clipBottom, clipLeft, clipRight */
};
struct PageDesc *screenBuf = &screenDesc;
struct PageDesc pageNumPageDesc = {
    0,                    /* page */
    TEXTMODE_TRANSPARENT, /* textMode */
    COLOR_LIGHTRED,       /* color */
    COLOR_BLACK,          /* bgColor */
    0, 0,                 /* x, y */
    FONT_TINY,            /* font */
    0, 0, 0, 0            /* clipTop, clipBottom, clipLeft, clipRight */
};
struct PageDesc *pageNumPtr = &pageNumPageDesc;
#ifndef NO_ASM
int16 unusedPageFlag = 0;
#endif

const char *ranks[] = {"2nd Lt. ", "1st Lt. ", "Capt. ", "Major ", "Lt Col. ", "Colonel ", "Gen. "};

/* Where the seven medals are in the sprites, they are all 16 high */
const uint8 medalSpriteX[] = {130, 113, 129, 112, 111, 161, 159};
const uint8 medalSpriteY[] = {128, 128, 179, 179, 145, 145, 162};
const uint8 medalWidth[] = {9, 11, 11, 13, 47, 11, 15};

void selectPilot(int16 needSplash) {
    char stackSpace[2];

    (void)stackSpace;
    gfx_waitRetrace();
    loadHallfame();
    if (needSplash == 0) {
        updateHallfame();
    }
    gfx_setFadeSteps(4);
    loadPic("ArmPiece.Pic", spriteBitmapSegment);
    gfx_setFadeSteps(7);
    openShowPic("HiScore.Pic", screenBuf->page);
    drawPilotRoster();
    gfx_setDac(1);
    gfx_flipPage();
    processPilotInput();
    Log(("selectPilot(): processed pilot input, selected %d", selectedPilotNo));
    pilotToGameData(&hallOfFame[selectedPilotNo]);
    screenBuf->bgColor = 0;
    clearRect(screenBuf, 0, 0, SCREEN_MAXX, SCREEN_MAXY);
}

void updateHallfame() {
    int16 shiftIdx;
    if (gameVars->missionScore != 0) {
        for (selectedPilotNo = HALLFAME_SLOTS - 2; selectedPilotNo >= 0; selectedPilotNo--) {
            if (hallOfFame[selectedPilotNo].totalScore >= gameVars->totalScore) break;
        }
        selectedPilotNo++;
        for (shiftIdx = gameVars->pilotIdx - 1; shiftIdx >= selectedPilotNo; shiftIdx--) {
            hallOfFame[shiftIdx + 1] = hallOfFame[shiftIdx];
        }
    } else {
        selectedPilotNo = gameVars->pilotIdx;
    }
    gameDataToPilot(&hallOfFame[selectedPilotNo]);
    if (checkDiskALabel() != 0) {
        saveHallfame();
        return;
    }
    screenBuf->bgColor = 0;
    clearRect(screenBuf, 0, 0, SCREEN_MAXX, SCREEN_MAXY);
    gfx_commitPage();
    screenBuf->color = COLOR_WHITE;
    drawStringCentered(screenBuf, "Original Disk in drive.  Roster will not be saved.", 0, 100, SCREEN_WIDTH);
    drawStringCentered(screenBuf, "Press a key to continue.", 0, 150, SCREEN_WIDTH);
    screenBuf->color = COLOR_LIGHTGRAY;
    gfx_flipPage();
    misc_getKey();
    gfx_waitRetrace();
}

void drawPilotRoster(void) {
    int16 pilotIdx;
    screenBuf->bgColor = 0;
    for (pilotIdx = 0; pilotIdx < HALLFAME_SLOTS; pilotIdx++) {
        Log(("drawPilotRoster(): iteration %d", pilotIdx));
        drawPilotEntry(pilotIdx);
    }
    screenDesc.color = COLOR_WHITE;
    drawStringCentered(pageNumPtr, "Use SELECTOR to choose pilot,  ESC to enter new pilot.", 0, 192, SCREEN_WIDTH);
    gfx_commitPage();
}

void drawPilotEntry(int16 pilotIdx) {
    struct Pilot *pilot;
    int16 xPos, yPos, medalIndex, medalsExtent;
    pilot = &hallOfFame[pilotIdx];
    xPos = (pilotIdx < PILOTS_PER_COLUMN) ? PILOT_COL_LEFT : PILOT_COL_RIGHT;
    yPos = ((pilotIdx & (PILOTS_PER_COLUMN - 1)) * PILOT_ROW_HEIGHT) + PILOT_TOP_MARGIN;
    clearRect(screenBuf, xPos, yPos - 1, xPos + PILOT_ENTRY_WIDTH, yPos + 32);
    screenDesc.color = (pilotIdx == selectedPilotNo) ? COLOR_WHITE : COLOR_LIGHTGRAY;
    strcpy(stringBuffer, ranks[pilot->rank & 0xf]);
    Log(("drawPilotEntry(): strcpy %s", stringBuffer));
    strcat(stringBuffer, pilot->name);
    Log(("drawPilotEntry(): strcat %s", stringBuffer));
    drawStringCentered(screenBuf, stringBuffer, xPos, yPos, 144);
    Log(("drawPilotEntry(): drawn string %s", stringBuffer));
    screenDesc.color = COLOR_LIGHTRED;
    screenDesc.font = FONT_SMALL;
    formatLong(pilot->totalScore, stringBuffer);
    Log(("drawPilotEntry(): ltoa 1 %ld -> %s, about to cat %s", pilot->totalScore, stringBuffer, " ("));
    strcat(stringBuffer, " (");
    Log(("drawPilotEntry(): strcat2 %s", stringBuffer));
    formatInt(pilot->bestScore, &stringBuffer[strlen(stringBuffer)]);
    strcat(stringBuffer, ")");
    Log(("drawPilotEntry(): strcat3 %s", stringBuffer));
    drawStringCentered(screenBuf, stringBuffer, xPos, yPos + 9, 144);
    screenDesc.font = FONT_NORMAL;
    for (medalIndex = 0, medalsExtent = 0; medalIndex < 7; medalIndex++) {
        if ((pilot->medals & (1 << medalIndex)) != 0) {
            medalsExtent += medalWidth[medalIndex] + 4;
        }
    }
    Log(("drawPilotEntry(): past loop 1, totalMedalWidth = %d", medalsExtent));
    xPos += (144 - medalsExtent) / 2;
    yPos += 17;
    // display medals
    for (medalIndex = 0; medalIndex < 7; medalIndex++) {
        if ((pilot->medals & (1 << medalIndex)) != 0) {
            showSprite(screenBuf->page, xPos, yPos, medalSpriteX[medalIndex], medalSpriteY[medalIndex], medalWidth[medalIndex], 16);
            xPos += medalWidth[medalIndex] + 4;
        }
    }
}

void processPilotInput() {
    char stackGapAfterPilotSlot[2];
    int16 prevIdx, pilotSlot, yPos, xPos;

    (void)stackGapAfterPilotSlot;

    pilotSelectFlag = 1;
    setTimerIrqHandler();
    for (;;) {
        prevIdx = selectedPilotNo;
        switch (readMenuInput()) {
        case KEYCODE_ENTER:
            if ((hallOfFame[selectedPilotNo].medals & PILOT_CAREER_OVER) == 0) {
                restoreTimerIrqHandler();
                pilotSelectFlag = 0;
                Log(("processPilotInput(): accepted %d", selectedPilotNo));
                return;
            }
            putch(CHAR_BELL);
            continue;
        case KEYCODE_ESC:
            hallOfFame[selectedPilotNo].theater = hallOfFame[selectedPilotNo].difficulty = hallOfFame[selectedPilotNo].totalScore = hallOfFame[selectedPilotNo].bestScore = hallOfFame[selectedPilotNo].medals = hallOfFame[selectedPilotNo].rank = 0;
            inputPilotName(screenBuf, MAX_PILOT_NAME_LEN, PILOT_NAME_MAX_CHAR_WIDTH, PILOT_NAME_HEIGHT, &hallOfFame[selectedPilotNo]);
            pilotToGameData(&hallOfFame[selectedPilotNo]);
            for (pilotSlot = selectedPilotNo; pilotSlot < HALLFAME_SLOTS - 1; pilotSlot++) {
                hallOfFame[pilotSlot] = hallOfFame[pilotSlot + 1];
            }
            gameDataToPilot(&hallOfFame[HALLFAME_SLOTS - 1]);
            selectedPilotNo = HALLFAME_SLOTS - 1;
            drawPilotRoster();
            if (checkDiskALabel() != 0) {
                saveHallfame();
            }
            continue;
        case KEYCODE_UPARROW:
            selectedPilotNo--;
            goto handleArrow;
        case KEYCODE_DNARROW:
            selectedPilotNo++;
            goto handleArrow;
        case KEYCODE_LEFTARROW:
            selectedPilotNo -= PILOTS_PER_COLUMN;
            goto handleArrow;
        case KEYCODE_RIGHTARROW:
            selectedPilotNo += PILOTS_PER_COLUMN;
        handleArrow:
            selectedPilotNo &= HALLFAME_SLOTS - 1;
            xPos = (prevIdx < PILOTS_PER_COLUMN) ? PILOT_COL_LEFT : PILOT_COL_RIGHT;
            yPos = ((prevIdx & (PILOTS_PER_COLUMN - 1)) * PILOT_ROW_HEIGHT) + PILOT_TOP_MARGIN;
            gfx_switchColor(screenBuf, xPos, yPos, xPos + PILOT_ENTRY_WIDTH, yPos + PILOT_NAME_HEIGHT, COLOR_WHITE, COLOR_LIGHTGRAY);
            xPos = (selectedPilotNo < PILOTS_PER_COLUMN) ? PILOT_COL_LEFT : PILOT_COL_RIGHT;
            yPos = ((selectedPilotNo & (PILOTS_PER_COLUMN - 1)) * PILOT_ROW_HEIGHT) + PILOT_TOP_MARGIN;
            gfx_switchColor(screenBuf, xPos, yPos, xPos + PILOT_ENTRY_WIDTH, yPos + PILOT_NAME_HEIGHT, COLOR_LIGHTGRAY, COLOR_WHITE);
        }
    }
    Log(("processPilotInput(): returning, selected %d", selectedPilotNo));
}

/* The name of the selected pilot changes between these */
const int16 blinkColors[] = {COLOR_LIGHTGRAY, COLOR_WHITE};
int16 blinkColorIdx = 0;

void blinkPilot() {
    int16 xPos, yPos;
    if (pilotSelectFlag == 0) return;
    waitRetraces(6);
    xPos = selectedPilotNo < PILOTS_PER_COLUMN ? PILOT_COL_LEFT : PILOT_COL_RIGHT;
    yPos = ((selectedPilotNo & (PILOTS_PER_COLUMN - 1)) * PILOT_ROW_HEIGHT) + PILOT_TOP_MARGIN;
    gfx_switchColor(screenBuf, xPos, yPos, xPos + PILOT_ENTRY_WIDTH, yPos + PILOT_NAME_HEIGHT, blinkColors[blinkColorIdx], blinkColors[blinkColorIdx ^ 1]);
    blinkColorIdx ^= 1;
}

void gameDataToPilot(struct Pilot *pilot) {
    int16 charIdx;
    for (charIdx = 0; (pilot->name[charIdx] = gameVars->pilotName[charIdx]); charIdx++) {
    }
    pilot->totalScore = gameVars->totalScore;
    pilot->bestScore = gameVars->bestScore;
    pilot->theater = gameVars->theater;
    pilot->difficulty = gameVars->difficulty;
    pilot->rank = (gameVars->timesEjected * 64) + gameVars->rank;
    pilot->medals = ((gameVars->careerState == CAREER_DEAD) ? PILOT_DEAD : 0) + ((gameVars->careerState == CAREER_DESK_JOB) ? PILOT_DESK_JOB : 0) + gameVars->medals;
}

void pilotToGameData(const struct Pilot *pilot) {
    int16 charIdx;
    for (charIdx = 0; (gameVars->pilotName[charIdx] = pilot->name[charIdx]) != '\0'; charIdx++) {
    }
    gameVars->totalScore = pilot->totalScore;
    gameVars->bestScore = pilot->bestScore;
    gameVars->theater = pilot->theater;
    gameVars->difficulty = pilot->difficulty;
    gameVars->rank = pilot->rank & 0xf;
    gameVars->medals = pilot->medals & 0x1f;
    gameVars->timesEjected = pilot->rank >> 6;
    gameVars->careerState = CAREER_ACTIVE;
    gameVars->pilotIdx = selectedPilotNo;
}

/* The cursor changes between these */
const int16 pilotNameInputColors[] = {COLOR_BLACK, COLOR_DARKGRAY};

void inputPilotName(struct PageDesc *page, int16 maxLength, int16 charWidth, int16 height, struct Pilot *pilot) {
    int16 yPos, xPos, cursorOn, nameSize;
    uint16 keyCode;
    int16 nameWidth, cursorX, cursorY;

    /* Never read, probably the width of a character */
    (void)charWidth;
    /* Likely a pair. Only cursorX is set, and neither coordinate is read. */
    (void)cursorY;

    cursorOn = 0;
    Log(("inputPilotName(): entering with page = %d, maxLength = %d, height = %d, pilot: %s", page->page, maxLength, height, pilot->name));
    xPos = (selectedPilotNo < PILOTS_PER_COLUMN) ? PILOT_COL_LEFT : PILOT_COL_RIGHT;
    yPos = ((selectedPilotNo & (PILOTS_PER_COLUMN - 1)) * PILOT_ROW_HEIGHT) + PILOT_TOP_MARGIN;
    clearRect(page, xPos, yPos, xPos + PILOT_ENTRY_WIDTH, yPos + 35);
    drawStringAt(page, ranks[0], xPos, yPos);
    xPos += (nameWidth = stringWidth(page, ranks[0]));
    nameWidth = PILOT_ENTRY_WIDTH - nameWidth;
    screenBuf->bgColor = 0;
    clearRect(page, 15, 192, 303, 197);
    drawStringCentered(pageNumPtr, TEXT_LIGHTRED "ENTER YOUR NAME !", 15, 192, 289);
    misc_clearKeyFlags();
    keyCode = KEYCODE_CTRLX;
    while (keyCode != KEYCODE_ENTER) {
        Log(("inputPilotName(): loop iter, keyCode = 0x%x", keyCode));
        switch (keyCode) {
        case KEYCODE_CTRLX:
            nameSize = 0;
            pilot->name[0] = '\0';
            clearRect(page, xPos, yPos, xPos + nameWidth, yPos + height);
            drawStringAt(page, pilot->name, xPos, yPos);
            cursorX = page->x;
            break;
        case KEYCODE_BACKSPACE:
            if (nameSize > 0) {
                nameSize--;
                pilot->name[nameSize] = '\0';
                clearRect(page, xPos, yPos, xPos + nameWidth, yPos + height);
                drawStringAt(page, pilot->name, xPos, yPos);
                cursorX = page->x;
            }
            break;
        default:
            if (keyCode >= 0x20 && keyCode <= 0x7f && nameSize < maxLength && stringWidth(page, pilot->name) <= 144) {
                Log(("inputPilotName(): case default condition true, nameLen = %d", nameSize));
                pilot->name[nameSize++] = keyCode;
                pilot->name[nameSize] = '\0';
                clearRect(page, xPos, yPos, xPos + nameWidth, yPos + height);
                drawStringAt(page, pilot->name, xPos, yPos);
                cursorX = page->x;
            }
            break;
        }
        while (isKeyOrJoyPending() == 0) {
            waitRetraces(3);
            gfx_switchColor(page, xPos, yPos - 1, xPos + nameWidth, yPos + height,
                            pilotNameInputColors[cursorOn], pilotNameInputColors[cursorOn ^ 1]);
            cursorOn ^= 1;
            page->bgColor = pilotNameInputColors[cursorOn];
        }
        keyCode = readKeyOrJoy();
        if ((keyCode & 0xff) != 0) {
            keyCode &= 0xff;
        }
        Log(("inputPilotName(): after readKeyOrJoy, keyCode = 0x%x", keyCode));
    }
    screenBuf->bgColor = 0;
    clearRect(page, 15, 192, 303, 197);
}

void loadHallfame(void) {
    int16 pilotIdx;
    FILE *handle;
    Log(("loadHallfame(): reading from %s", "HallFame"));
    handle = fopen("HallFame", "rb");
    fread(&selectedPilotNo, 2, 1, handle);
    Log(("loadHallfame(): count = %d", selectedPilotNo));
    for (pilotIdx = 0; pilotIdx < HALLFAME_SLOTS; pilotIdx++) {
        fread(&hallOfFame[pilotIdx], sizeof(struct Pilot), 1, handle);
    }
    fclose(handle);
}

void saveHallfame() {
    FILE *fp;
    int16 slotIdx;
    fp = fopen("HallFame", "wb");
    fwrite(&selectedPilotNo, 2, 1, fp);
    for (slotIdx = 0; slotIdx < HALLFAME_SLOTS; slotIdx++) {
        fwrite(&hallOfFame[slotIdx], sizeof(struct Pilot), 1, fp);
    }
    fclose(fp);
}

int16 isKeyOrJoyPending() {
    if (commonInfo->setupUseJoy == 1) {
        if (misc_readJoyButton(0) != 0) return 1;
    }
    if (cbreakHit != 0) {
        cleanup();
        restoreCBreakHandler();
        exit(0);
    }
    return misc_checkKeyBuf() == 0;
}

int16 readKeyOrJoy() {
    int16 key;
    if (commonInfo->setupUseJoy == 1) {
        while (misc_checkKeyBuf() != 0 && misc_readJoyButton(0) == 0) {
        }
        if (misc_checkKeyBuf() != 0) {
            key = KEYCODE_ENTER;
        } else {
            key = misc_getKey();
        }
    } else {
        key = misc_getKey();
    }
    if (key == KEYCODE_ALTQ || cbreakHit != 0) {
        cleanup();
        if (cbreakHit != 0) restoreCBreakHandler();
        exit(0);
    }
    return key;
}
