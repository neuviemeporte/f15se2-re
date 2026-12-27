/* Pilot selection and display */
#include "stcode.h"
#include "stdata.h"
#include "stgen.h"
#include "stmain.h"
#include "stmissn.h"
#include "stpilot.h"
#include "stsprit.h"
#include "sttypes.h"
#include "const.h"
#include "gfx.h"
#include "slot.h"
#include "comm.h"
#include "offsets.h"
#include "shared/common.h"
#include "log.h"

#include <stdio.h>
#include <dos.h>
#include <string.h>

/* Private helpers for this translation unit. */
void updateHallfame();
void displayPilots(void);
void printPilot(int16);
void processPilotInput();
void gameDataToPilot(struct Pilot *pilot);
void pilotToGameData(const uint8 *pilotData);
void pilotNameInput(int16 *, int16, int16, int16, struct Pilot *);
void loadHallfame(void);
void saveHallfame();
int16 getJoyKey();
int16 readInputKey();

uint8 pilotSelectFlag = 0;

/* The screen, and the same with the font of the line at the bottom */
struct PageDesc screenDesc = {
    0,                       /* pageNum */
    {0, 0},                  /* pad1 */
    7,                       /* color */
    0,                       /* byte6 */
    {0, 0, 0, 0, 0},         /* pad2 */
    1,                       /* font */
    {0, 0, 0, 0, 0, 0, 0, 0} /* pad3 */
};
int16 *screenBuf = (int16 *)&screenDesc;
struct PageDesc pageNumPageDesc = {
    0,                       /* pageNum */
    {0, 0},                  /* pad1 */
    0x0C,                    /* color */
    0,                       /* byte6 */
    {0, 0, 0, 0, 0},         /* pad2 */
    3,                       /* font */
    {0, 0, 0, 0, 0, 0, 0, 0} /* pad3 */
};
int16 *pageNumPtr = (int16 *)&pageNumPageDesc;
#ifndef NO_ASM
int16 unusedPageFlag = 0;
#endif

const char *ranks[] = {"2nd Lt. ", "1st Lt. ", "Capt. ", "Major ", "Lt Col. ", "Colonel ", "Gen. "};

/* Where the seven medals are in the sprites, they are all 16 high */
extern const uint8 medalSpriteX[] = {130, 113, 129, 112, 111, 161, 159};
extern const uint8 medalSpriteY[] = {128, 128, 179, 179, 145, 145, 162};
extern const uint8 medalWidth[] = {9, 11, 11, 13, 47, 11, 15};

void pilotSelect(int16 needSplash) {
    int16 unused;
    gfx_waitRetrace();
    loadHallfame();
    if (needSplash == 0) {
        updateHallfame();
    }
    gfx_setFadeSteps(4);
    loadPic("ArmPiece.Pic", menuSpritesSeg);
    gfx_setFadeSteps(7);
    openShowPic("HiScore.Pic", *screenBuf);
    displayPilots();
    gfx_setDac(1);
    gfx_flipPage();
    processPilotInput();
    Log(("pilotSelect(): processed pilot input, selected %d", selectedPilotNo));
    pilotToGameData((uint8 *)&hallOfFame[selectedPilotNo]);
    screenBuf[3] = 0;
    clearRect(screenBuf, 0, 0, SCREEN_MAXX, SCREEN_MAXY);
}

void updateHallfame() {
    int16 shiftIdx;
    if (gameVars->hallOfFameEligible != 0) {
        selectedPilotNo = HALLFAME_SLOTS - 2;
        for (; selectedPilotNo >= 0; selectedPilotNo--) {
            if (hallOfFame[selectedPilotNo].total_score >= gameVars->totalScore) break;
        }
        selectedPilotNo++;
        for (shiftIdx = gameVars->pilotIdx - 1; shiftIdx >= selectedPilotNo; shiftIdx--) {
            hallOfFame[shiftIdx + 1] = hallOfFame[shiftIdx];
        }
    } else {
        selectedPilotNo = gameVars->pilotIdx;
    }
    gameDataToPilot(&hallOfFame[selectedPilotNo]);
    if (doFcbSearch() != 0) {
        saveHallfame();
        return;
    }
    screenBuf[3] = 0;
    clearRect(screenBuf, 0, 0, SCREEN_MAXX, SCREEN_MAXY);
    gfx_commitPage();
    screenBuf[2] = COLOR_WHITE;
    drawStringCentered(screenBuf, "Original Disk in drive.  Roster will not be saved.", 0, 100, 320);
    drawStringCentered(screenBuf, "Press a key to continue.", 0, 150, 320);
    screenBuf[2] = COLOR_LIGHTGRAY;
    gfx_flipPage();
    misc_getKey();
    gfx_waitRetrace();
}

void displayPilots(void) {
    int16 pilotIdx;
    screenBuf[3] = 0;
    pilotIdx = 0;
    do {
        Log(("displayPilots(): iteration %d", pilotIdx));
        printPilot(pilotIdx);
    } while (++pilotIdx < HALLFAME_SLOTS);
    screenDesc.color = COLOR_WHITE;
    drawStringCentered(pageNumPtr, "Use SELECTOR to choose pilot,  ESC to enter new pilot.", 0, 192, 320);
    gfx_commitPage();
}

void printPilot(int16 pilotIdx) {
    struct Pilot *pilot;
    int16 xPos, yPos, medalIndex, medalsExtent;
    pilot = &hallOfFame[pilotIdx];
    xPos = (pilotIdx < PILOTS_PER_COLUMN) ? PILOT_COL_LEFT : PILOT_COL_RIGHT;
    yPos = ((pilotIdx & (PILOTS_PER_COLUMN - 1)) * PILOT_ROW_HEIGHT) + PILOT_TOP_MARGIN;
    clearRect(screenBuf, xPos, yPos - 1, xPos + PILOT_ENTRY_WIDTH, yPos + 32);
    screenDesc.color = (pilotIdx == selectedPilotNo) ? COLOR_WHITE : COLOR_LIGHTGRAY;
    strcpy(stringBuffer, ranks[pilot->rank & 0xf]);
    Log(("printPilot(): strcpy %s", stringBuffer));
    strcat(stringBuffer, pilot->name);
    Log(("printPilot(): strcat %s", stringBuffer));
    drawStringCentered(screenBuf, stringBuffer, xPos, yPos, 144);
    Log(("printPilot(): drawn string %s", stringBuffer));
    screenDesc.color = COLOR_LIGHTRED;
    screenDesc.font = 4;
    my_ltoa(pilot->total_score, stringBuffer);
    Log(("printPilot(): ltoa 1 %ld -> %s, about to cat %s", pilot->total_score, stringBuffer, " ("));
    strcat(stringBuffer, " (");
    Log(("printPilot(): strcat2 %s", stringBuffer));
    my_itoa(pilot->last_score, &stringBuffer[strlen(stringBuffer)]);
    strcat(stringBuffer, ")");
    Log(("printPilot(): strcat3 %s", stringBuffer));
    drawStringCentered(screenBuf, stringBuffer, xPos, yPos + 9, 144);
    screenDesc.font = 1;
    for (medalIndex = 0, medalsExtent = 0; medalIndex < 7; medalIndex++) {
        if ((pilot->medals & (1 << medalIndex)) == 0) continue;
        medalsExtent += medalWidth[medalIndex] + 4;
    }
    Log(("printPilot(): past loop 1, totalMedalWidth = %d", medalsExtent));
    xPos += (144 - medalsExtent) / 2;
    yPos += 17;
    medalIndex = 0;
    // display medals
    do {
        if ((pilot->medals & (1 << medalIndex)) == 0) continue;
        showSprite(screenBuf[0], xPos, yPos, medalSpriteX[medalIndex], medalSpriteY[medalIndex], medalWidth[medalIndex], 16);
        xPos += medalWidth[medalIndex] + 4;
    } while (++medalIndex < 7);
}

void processPilotInput() {
    int16 prevIdx, unusedF, pilotSlot, yPos, xPos;

    (void)unusedF;

    pilotSelectFlag = 1;
    setTimerIrqHandler();
    for (;;) {
        prevIdx = selectedPilotNo;
        switch (pollMenuInput()) {
        case KEYCODE_ENTER:
            if ((hallOfFame[selectedPilotNo].medals & 0x60) == 0) {
                restoreTimerIrqHandler();
                pilotSelectFlag = 0;
                Log(("processPilotInput(): accepted %d", selectedPilotNo));
                return;
            }
            putch(CHAR_BELL);
            continue;
        case KEYCODE_ESC:
            hallOfFame[selectedPilotNo].theater = hallOfFame[selectedPilotNo].difficulty = hallOfFame[selectedPilotNo].total_score = hallOfFame[selectedPilotNo].last_score = hallOfFame[selectedPilotNo].medals = hallOfFame[selectedPilotNo].rank = 0;
            pilotNameInput(screenBuf, MAX_PILOT_NAME_LEN, PILOT_NAME_HEIGHT, PILOT_NAME_HEIGHT, &hallOfFame[selectedPilotNo]);
            pilotToGameData((uint8 *)&hallOfFame[selectedPilotNo]);
            pilotSlot = selectedPilotNo;
            while (pilotSlot < HALLFAME_SLOTS - 1) {
                hallOfFame[pilotSlot] = hallOfFame[pilotSlot + 1];
                pilotSlot++;
            }
            gameDataToPilot(&hallOfFame[HALLFAME_SLOTS - 1]);
            selectedPilotNo = HALLFAME_SLOTS - 1;
            displayPilots();
            if (doFcbSearch() != 0) {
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
            // looks like ChangeColor() from library.h?
            gfx_switchColor(screenBuf, xPos, yPos, xPos + PILOT_ENTRY_WIDTH, yPos + PILOT_NAME_HEIGHT, COLOR_WHITE, COLOR_LIGHTGRAY);
            xPos = (selectedPilotNo < PILOTS_PER_COLUMN) ? PILOT_COL_LEFT : PILOT_COL_RIGHT;
            yPos = ((selectedPilotNo & (PILOTS_PER_COLUMN - 1)) * PILOT_ROW_HEIGHT) + PILOT_TOP_MARGIN;
            gfx_switchColor(screenBuf, xPos, yPos, xPos + PILOT_ENTRY_WIDTH, yPos + PILOT_NAME_HEIGHT, COLOR_LIGHTGRAY, COLOR_WHITE);
        }
    }
    Log(("processPilotInput(): returning, selected %d", selectedPilotNo));
}

/* The name of the selected pilot changes between these */
extern const int16 blinkColors[] = {7, 0x0F};
int16 blinkColorIdx = 0;

void blinkPilot() {
    int16 xPos, yPos;
    if (pilotSelectFlag == 0) return;
    waitMdaCgaStatus(6);
    xPos = selectedPilotNo < PILOTS_PER_COLUMN ? PILOT_COL_LEFT : PILOT_COL_RIGHT;
    yPos = ((selectedPilotNo & (PILOTS_PER_COLUMN - 1)) * PILOT_ROW_HEIGHT) + PILOT_TOP_MARGIN;
    gfx_switchColor(screenBuf, xPos, yPos, xPos + PILOT_ENTRY_WIDTH, yPos + PILOT_NAME_HEIGHT, blinkColors[blinkColorIdx], blinkColors[blinkColorIdx ^ 1]);
    blinkColorIdx ^= 1;
}

void gameDataToPilot(struct Pilot *pilot) {
    int16 charIdx;
    for (charIdx = 0; (pilot->name[charIdx] = gameVars->pilotName[charIdx]); charIdx++) {
    }
    pilot->total_score = gameVars->totalScore;
    pilot->last_score = gameVars->lastScore;
    pilot->theater = gameVars->theater;
    pilot->difficulty = gameVars->difficulty;
    pilot->rank = (gameVars->rankHigh * 64) + gameVars->rank;
    pilot->medals = (uint8)((gameVars->campaignProgress == 2) ? 0x20 : 0) + (uint8)((gameVars->campaignProgress == 1) ? 0x40 : 0) + gameVars->medals;
}

// TODO: change argument to struct Pilot
void pilotToGameData(const uint8 *pilotData) {
    int16 charIdx;
    for (charIdx = 0; 1; charIdx++) {
        if ((gameVars->pilotName[charIdx] = pilotData[charIdx]) == '\0') break;
    }
    gameVars->totalScore = *(const uint32 *)(pilotData + ROSTER_SCORE_LO);
    gameVars->lastScore = *(const uint16 *)(pilotData + ROSTER_LASTSCORE);
    gameVars->theater = *(pilotData + ROSTER_THEATER);
    gameVars->difficulty = *(pilotData + ROSTER_DIFFICULTY);
    gameVars->rank = *(pilotData + ROSTER_UNK1) & 0xf;
    gameVars->medals = *(pilotData + ROSTER_UNK2) & 0x1f;
    gameVars->rankHigh = *(pilotData + ROSTER_UNK1) >> 6;
    gameVars->campaignProgress = 0;
    gameVars->pilotIdx = selectedPilotNo;
}

/* The cursor changes between these */
extern const int16 pilotNameInputColors[] = {0, 8};

void pilotNameInput(int16 *page, int16 a, int16 b, int16 c, struct Pilot *pilot) {
    int16 yPos, xPos, cursorOn, nameSize, unusedB;
    uint16 keyCode;
    int16 nameWidth, cursorX;

    (void)unusedB;

    cursorOn = 0;
    Log(("pilotNameInput(): entering with page = %d, abc = %d/%d/%d, pilot: %s", *page, a, b, c, pilot->name));
    xPos = (selectedPilotNo < PILOTS_PER_COLUMN) ? PILOT_COL_LEFT : PILOT_COL_RIGHT;
    yPos = ((selectedPilotNo & (PILOTS_PER_COLUMN - 1)) * PILOT_ROW_HEIGHT) + PILOT_TOP_MARGIN;
    clearRect(page, xPos, yPos, xPos + PILOT_ENTRY_WIDTH, yPos + 35);
    drawStringAt(page, ranks[0], xPos, yPos);
    xPos += (nameWidth = stringWidth(page, ranks[0]));
    nameWidth = PILOT_ENTRY_WIDTH - nameWidth;
    screenBuf[3] = 0;
    clearRect(page, 15, 192, 303, 197);
    drawStringCentered(pageNumPtr, "\214ENTER YOUR NAME !", 15, 192, 289);
    misc_clearKeyFlags();
    keyCode = KEYCODE_CTRLX;
    do {
        Log(("pilotNameInput(): loop iter, keyCode = 0x%x", keyCode));
        switch (keyCode) {
        case KEYCODE_CTRLX:
            nameSize = 0;
            pilot->name[0] = '\0';
            clearRect(page, xPos, yPos, xPos + nameWidth, yPos + c);
            drawStringAt(page, pilot->name, xPos, yPos);
            cursorX = page[4];
            break;
        case 8: // backspace
            if (nameSize > 0) {
                nameSize--;
                pilot->name[nameSize] = '\0';
                // 2403 - duplicate code block coalesced with above
                clearRect(page, xPos, yPos, xPos + nameWidth, yPos + c);
                drawStringAt(page, pilot->name, xPos, yPos);
                cursorX = page[4];
            }
            break;
        default:
            if (keyCode >= 0x20 && keyCode <= 0x7f && nameSize < a && stringWidth(page, pilot->name) <= 144) {
                Log(("pilotNameInput(): case default condition true, nameLen = %d", nameSize));
                pilot->name[nameSize++] = keyCode;
                pilot->name[nameSize] = '\0';
                clearRect(page, xPos, yPos, xPos + nameWidth, yPos + c);
                drawStringAt(page, pilot->name, xPos, yPos);
                cursorX = page[4];
            }
            break;
        }
        while (getJoyKey() == 0) {
            waitMdaCgaStatus(3);
            gfx_switchColor(page, xPos, yPos - 1, xPos + nameWidth, yPos + c,
                            pilotNameInputColors[cursorOn], pilotNameInputColors[cursorOn ^ 1]);
            cursorOn ^= 1;
            page[3] = pilotNameInputColors[cursorOn];
        }
        keyCode = readInputKey();
        if ((keyCode & 0xff) != 0) {
            keyCode &= 0xff;
        }
        Log(("pilotNameInput(): after readInputKey, keyCode = 0x%x", keyCode));
        if (keyCode == KEYCODE_ENTER) {
            screenBuf[3] = 0;
            clearRect(page, 15, 192, 303, 197);
            return;
        }
    } while (true);
}

void loadHallfame(void) {
    int16 pilotIdx;
    FILE *handle;
    Log(("loadHallfame(): reading from %s", "HallFame"));
    handle = fopen("HallFame", "rb");
    fread(&selectedPilotNo, 2, 1, handle);
    Log(("loadHallfame(): count = %d", selectedPilotNo));
    pilotIdx = 0;
    do {
        fread(hallOfFame + pilotIdx, HALLFAME_RECORDSZ, 1, handle);
        pilotIdx++;
    } while (pilotIdx < HALLFAME_SLOTS);
    fclose(handle);
}

void saveHallfame() {
    FILE *fp;
    int16 slotIdx;
    fp = fopen("HallFame", "wb");
    fwrite(&selectedPilotNo, 2, 1, fp);
    slotIdx = 0;
    do {
        fwrite(&hallOfFame[slotIdx], HALLFAME_RECORDSZ, 1, fp);
    } while (++slotIdx < HALLFAME_SLOTS);
    fclose(fp);
}

int16 getJoyKey() {
    if (commonInfo->setupUseJoy == 1) {
        if (misc_readJoystick(0) != 0) return 1;
    }
    if (cbreakHit != 0) {
        cleanup();
        restoreCbreakHandler();
        exit(0);
    }
    return misc_checkKeyBuf() == 0;
}

int16 readInputKey() {
    int16 key;
    if (commonInfo->setupUseJoy == 1) {
        do {
            if (misc_checkKeyBuf() == 0) break;
        } while (misc_readJoystick(0) == 0);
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
        if (cbreakHit != 0) restoreCbreakHandler();
        exit(0);
    }
    return key;
}
