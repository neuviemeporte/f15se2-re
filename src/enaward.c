/* enaward.c — awards */
#include "slot.h"
#include "pointers.h"
#include "log.h"
#include "endata.h"
#include "enaward.h"
#include "eninput.h"
#include "shared/common.h"
#include <string.h>

/* The pages the award screens are drawn on, passed to the graphics overlay */
struct PageDesc awardPageDesc = {
    0,                       /* pageNum */
    {0, 0},                  /* pad1 */
    7,                       /* color (awardColor) */
    0,                       /* byte6 */
    {0, 0, 0, 0, 0},         /* pad2 */
    1,                       /* font (awardFont) */
    {0, 0, 0, 0, 0, 0, 0, 0} /* pad3 */
};
int16 *awardPage = (int16 *)&awardPageDesc;

struct PageDesc awardPageDesc2 = {
    0,                       /* pageNum */
    {0, 0},                  /* pad1 */
    9,                       /* color */
    0,                       /* byte6 */
    {0, 0, 0, 0, 0},         /* pad2 */
    3,                       /* font */
    {0, 0, 0, 0, 0, 0, 0, 0} /* pad3 */
};
int16 *awardPage2 = (int16 *)&awardPageDesc2;

/* Rank name pointer table (index 0 = empty, 1-6 = promotable ranks) */
const char *rankNames[] = {
    "",
    "1st Lieutenant.",
    "Captain.",
    "Major.",
    "Lt Colonel.",
    "Colonel.",
    "General."};

/* Promotion score thresholds, indexed by current rank (0..5) in the
 * showPostMissionAwards promotion check. */
extern const int32 promoThresholds[] = {1500L, 6000L, 12000L, 25000L, 50000L, 100000L};

/* Medal name pointer table */
const char *medalNames[] = {
    "Air Force Commendation Medal.",
    "Distinguished Flying Cross.",
    "Silver Star.",
    "Air Force Cross.",
    "Congressional Medal of Honor."};

/* Medal score thresholds, one per entry in medalNames[] (5: AFCM..CMOH), in
 * ascending order so the idx=4..0 scan in showPostMissionAwards awards the
 * highest medal whose threshold is met. */
extern const int32 medalThresholds[] = {1000L, 2500L, 4000L, 6400L, 7800L};

/* not used */
const uint8 medalTrailingData[] = {4, 3, 3, 2, 7, 5, 3, 2, 8, 7, 4, 2, 8, 6, 5, 3};

/* colorStyleTable - color/style table (16 int16 entries) */
int16 colorStyleTable[] = {
    0x0006, 0x009D, 0x00DB, 0x00BD, 0x00D9, 0x0093, 0x0039, 0x0002,
    0x0078, 0x0087, 0x0000, 0x0000, 0x0000, 0x0000, 0x008D, 0x0000};

/* Map view bounds */
extern const int16 mapViewX1 = 8;
extern const int16 mapViewY1 = 10;
extern const int16 mapViewX2 = 232;
extern const int16 mapViewY2 = 178;

// 1e78
void showPostMissionAwards(void) {
    int16 idx;
    awardPage[3] = 0;
    if (commonInfo->trainingFlag == 0) {
        if (gameVars->campaignProgress == 1) {
            gfx_setFadeSteps(3);
            openShowPic("desk.pic", *awardPage);
            drawStringCentered(awardPage, "After ditching three very expensive aircraft,", 36, 179, 250);
            drawStringCentered(awardPage, "you are assigned a desk job.", 36, 188, 250);
            // 1ef4
            awardFont = 4;
            awardColor = 0;
            // 1f05
            for (idx = 0; (stringBuffer[idx] = gameVars->pilotName[idx]) != 0; idx++) {}
            drawStringCentered(awardPage, stringBuffer, 193, 153, 95);
            awardColor = 7;
            awardFont = 1;
        } else if (gameVars->campaignProgress == 2) {
            gfx_setFadeSteps(2);
            openShowPic("death.pic", *awardPage);
            drawStringCentered(awardPage, "In the wake of the horrible crash,", 36, 173, 250);
            drawStringCentered(awardPage, "your family and friends mourn your loss.", 36, 182, 250);
        } else {
            // 1fa8
            if (((uint16)gameVars->rank < 6) && (promoThresholds[gameVars->rank] < gameVars->totalScore)) {
                gfx_setFadeSteps(6);
                openShowPic("promo.pic", *awardPage);
                awardColor = 1;
                drawStringCentered(awardPage, "For your consistently successful missions,", 36, 174, 250);
                strcpy(stringBuffer, "you have been promoted to ");
                strcat(stringBuffer, rankNames[++gameVars->rank]);
                drawStringCentered(awardPage, stringBuffer, 36, 183, 250);
                gfx_commitPage();
                gfx_flipPage();
                waitForKeyOrJoy();
            }
            for (idx = 4; idx >= 0; idx--) {
                if (totalPoints > medalThresholds[idx])
                    break;
            }
            if (idx < 0 || gameVars->medals & (1 << (char)idx))
                goto done;
            gfx_waitRetrace();
            gfx_setFadeSteps(10);
            openShowPic("medal.pic", *awardPage);
            awardColor = 0x0f;
            drawStringCentered(awardPage, "For your outstanding performance, you receive", 36, 174, 250);
            strcpy(stringBuffer, "the ");
            strcat(stringBuffer, medalNames[idx]);
            drawStringCentered(awardPage, stringBuffer, 36, 183, 250);
            gameVars->medals |= (1 << (char)idx);
        }
        gfx_commitPage();
        gfx_flipPage();
        waitForKeyOrJoy();
    }
done:
    clearRect(awardPage, 0, 0, 319, 199);
    gfx_flipPage();
}

void computeMissionResult(void) {
    uint16 gridX, gridY;

    gridX = commonInfo->worldX >> 0x0b;
    gridY = commonInfo->worldY >> 0x0b;
    flightResult = mapCellSides[gridX + gridY * 16] & 3;
}
