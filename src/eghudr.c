/*
 * eghudr.c - the HUD of the NO_ASM / noasm-egame build: a C reimplementation of
 * the instrument gauges in eghud.asm.
 *
 * It has its own far code segment, as _TEXT is full. The memory model has to be
 * medium (/AM) so that the compiler far-calls its `long` math helpers.
 *
 * The original also has a layout for a smaller HUD, for when halfScaleRender
 * is set. The game never does that, so it isn't implemented here.
 */
#include "egtypes.h"
#include "egcode.h"
#include "egdata.h"
#include "const.h"
#include "inttype.h"
#include "struct.h"
#include "slot.h"
#include "pointers.h"

/* ===================================================================== */
/* Variables shared with the rest of the game                             */
/* ===================================================================== */

/* Draws the world, targets and gauges smaller, for a view that doesn't fill the screen. Never set. */
char halfScaleRender = 0;
uint8 hudDrawnFlag = 0;

/* ===================================================================== */
/* Layout                                                                 */
/* ===================================================================== */

/* Where to place a label next to the end of a rung of the pitch ladder, for 64 steps of roll:
 * x and y, then the same for the wider labels below the horizon. */
static int16 rungLabelOffsets[4][64] = {
    {2, 2, 2, 2, 2, 1, 1, 1, 0, 0, 0, 0, -1, -1, -2, -2,
     -3, -4, -4, -5, -5, -6, -6, -7, -7, -8, -8, -8, -9, -9, -9, -9,
     -9, -9, -9, -9, -9, -8, -8, -8, -7, -7, -6, -6, -5, -5, -4, -4,
     -3, -2, -2, -1, -1, 0, 0, 0, 0, 1, 1, 1, 2, 2, 2, 2},
    {-1, -2, -2, -3, -3, -4, -4, -5, -5, -6, -6, -6, -7, -7, -7, -7,
     -7, -7, -7, -7, -7, -6, -6, -6, -5, -5, -4, -4, -3, -3, -2, -2,
     -1, 0, 0, 0, 0, 1, 1, 2, 2, 3, 3, 3, 4, 4, 4, 4,
     4, 4, 4, 4, 4, 3, 3, 3, 2, 2, 1, 1, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0, -1, -1, -2, -2, -3, -3, -4, -4,
     -5, -6, -6, -7, -7, -8, -8, -9, -9, -10, -10, -10, -11, -11, -11, -11,
     -11, -11, -11, -11, -11, -10, -10, -10, -9, -9, -8, -8, -7, -7, -6, -6,
     -5, -4, -4, -3, -3, -2, -2, -1, -1, 0, 0, 0, 0, 0, 0, 0},
    {-1, -2, -2, -3, -3, -4, -4, -5, -5, -6, -6, -6, -7, -7, -7, -7,
     -7, -7, -7, -7, -7, -6, -6, -6, -5, -5, -4, -4, -3, -3, -2, -2,
     -1, 0, 0, 0, 0, 1, 1, 2, 2, 3, 3, 3, 4, 4, 4, 4,
     4, 4, 4, 4, 4, 3, 3, 3, 2, 2, 1, 1, 0, 0, 0, 0}};

/* The numbers of the compass, and after 132 bytes the letters */
static uint8 compassTapeBuf[516] = {
    0x20, 0x34, 0x20, 0x35, 0x20, 0x36, 0x20, 0x37, 0x20, 0x38, 0x20, 0x39, 0x31, 0x30, 0x31, 0x31,
    0x31, 0x32, 0x31, 0x33, 0x31, 0x34, 0x31, 0x35, 0x31, 0x36, 0x31, 0x37, 0x31, 0x38, 0x31, 0x39,
    0x32, 0x30, 0x32, 0x31, 0x32, 0x32, 0x32, 0x33, 0x32, 0x34, 0x32, 0x35, 0x32, 0x36, 0x32, 0x37,
    0x32, 0x38, 0x32, 0x39, 0x33, 0x30, 0x33, 0x31, 0x33, 0x32, 0x33, 0x33, 0x33, 0x34, 0x33, 0x35,
    0x33, 0x36, 0x33, 0x37, 0x33, 0x38, 0x33, 0x39, 0x34, 0x30, 0x34, 0x31, 0x34, 0x32, 0x34, 0x33,
    0x34, 0x34, 0x34, 0x35, 0x34, 0x36, 0x34, 0x37, 0x34, 0x38, 0x34, 0x39, 0x35, 0x30, 0x35, 0x31,
    0x35, 0x32, 0x35, 0x33, 0x35, 0x34, 0x35, 0x35, 0x35, 0x36, 0x35, 0x37, 0x35, 0x38, 0x35, 0x39,
    0x36, 0x30, 0x36, 0x31, 0x36, 0x32, 0x36, 0x33, 0x36, 0x34, 0x36, 0x35, 0x36, 0x36, 0x36, 0x37,
    0x36, 0x38, 0x36, 0x39, 0x30, 0x30, 0x30, 0x00, 0x20, 0x20, 0x20, 0x00, 0x30, 0x34, 0x35, 0x00,
    0x20, 0x20, 0x20, 0x00, 0x30, 0x39, 0x30, 0x00, 0x20, 0x20, 0x20, 0x00, 0x31, 0x33, 0x35, 0x00,
    0x20, 0x20, 0x20, 0x00, 0x31, 0x38, 0x30, 0x00, 0x20, 0x20, 0x20, 0x00, 0x32, 0x32, 0x35, 0x00,
    0x20, 0x20, 0x20, 0x00, 0x32, 0x37, 0x30, 0x00, 0x20, 0x20, 0x20, 0x00, 0x33, 0x31, 0x35, 0x00,
    0x20, 0x20, 0x20, 0x00, 0x1b, 0x00, 0x18, 0x00, 0x15, 0x00, 0x12, 0x00, 0x0f, 0x00, 0x0c, 0x00,
    0x09, 0x00, 0x06, 0x00, 0x03, 0x00, 0x00, 0x00, 0x20, 0x00, 0x1e, 0x00, 0x24, 0x00, 0x22, 0x00,
    0x0f, 0x00, 0x0c, 0x00, 0x09, 0x00, 0x06, 0x00, 0x03, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00};

/* Labels of the pitch ladder, 4 bytes each */
static uint8 pitchLabelTable[92] = {
    0x2d, 0x37, 0x30, 0x00, 0x2d, 0x38, 0x30, 0x00, 0x2d, 0x39, 0x30, 0x00, 0x2d, 0x38, 0x30, 0x00,
    0x2d, 0x37, 0x30, 0x00, 0x2d, 0x36, 0x30, 0x00, 0x2d, 0x35, 0x30, 0x00, 0x2d, 0x34, 0x30, 0x00,
    0x2d, 0x33, 0x30, 0x00, 0x2d, 0x32, 0x30, 0x00, 0x2d, 0x31, 0x30, 0x00, 0x30, 0x30, 0x00, 0x00,
    0x31, 0x30, 0x00, 0x00, 0x32, 0x30, 0x00, 0x00, 0x33, 0x30, 0x00, 0x00, 0x34, 0x30, 0x00, 0x00,
    0x35, 0x30, 0x00, 0x00, 0x36, 0x30, 0x00, 0x00, 0x37, 0x30, 0x00, 0x00, 0x38, 0x30, 0x00, 0x00,
    0x39, 0x30, 0x00, 0x00, 0x38, 0x30, 0x00, 0x00, 0x37, 0x30, 0x00, 0x00};

static int16 tapeText0[11] = {0, 2, 0x0f, 0, 0, 0, 0, 0x40, 0x5e, 0, 0x140};
static int16 tapeText1[11] = {0, 2, 0x0f, 0, 0, 0x0a, 0, 0, 0xc8, 0x5a, 0xe6};
static int16 tapeText2[11] = {0, 2, 0x07, 0, 0, 0, 0, 0x14, 0x5f, 0x4e, 0xf1};
static int16 tapeText3[11] = {0, 2, 0x0f, 0, 0, 0x10, 0, 0x14, 0x6b, 0x4e, 0x186};
static int16 tapeSprite0[15] = {0, 0, 0, 0, 0x5a, 0x10, 0x8d, 3, 0, 0xc7, 0, 0x136, 0xf01, 7, 7};
static int16 tapeSprite1[15] = {0, 0, 0x29, 0, 0x93, 0x2e, 0x19, 0x11, 0, 0xc7, 0, 0x136, 0xf01, 7, 7};

/* The text descriptor of the gfx driver. clipRight is exclusive. */
struct TextParams {
    int16 page;
    int16 unused2;
    int16 color;
    int16 unused6;
    int16 x, y;
    int16 font;
    int16 clipTop, clipBottom;
    int16 clipLeft, clipRight;
};
#define tapeText ((struct TextParams *)tapeText0)
#define compassText ((struct TextParams *)tapeText1)
#define ladderText ((struct TextParams *)tapeText2)
#define geeText ((struct TextParams *)tapeText3)
#define compassScale ((struct SpriteParams *)tapeSprite0)
#define gunSight ((struct SpriteParams *)tapeSprite1)

/* The driver's glyph slots, by what they clip to the bounds in the descriptor. */
#define CLIP_ROWS 1
#define CLIP_RIGHT 2
#define CLIP_LEFT 3
#define CLIP_NONE 4
#define CLIP_ALL 6

/* These call driver slots that take their arguments in registers (egregsh.asm). */
extern void FAR CDECL gfx_drawGlyphStr(int16 *text, const char *string, int16 slot);
extern void FAR CDECL gfx_drawTapeTicks(int16 startRow, int16 firstLabel, int16 smallHud, int16 side);
#define TICKS_LEFT 0
#define TICKS_RIGHT 2

static void NEAR drawText(struct TextParams *text, const char *string, int16 slot) {
    gfx_drawGlyphStr((int16 *)text, string, slot);
}

/* The same as sine() in eg3dmath.c, which is out of reach for near calls. */
static int16 NEAR sineOf(int16 angle) {
    const int16 *entry = &sineTable[(uint16)angle >> 8];
    return entry[0] + (int16)(((int32)(entry[1] - entry[0]) * (angle & 0xff) + 0x80) >> 8);
}

void FAR setupHudLayoutFar(void) {
    halfScaleRender = 0;

    tapeText->font = compassText->font = ladderText->font = geeText->font = 0;
    tapeText->clipTop = 26;
    tapeText->clipBottom = 86;
    compassText->y = 10;
    compassText->clipLeft = 90;
    compassText->clipRight = 230;
    ladderText->clipTop = 20;
    ladderText->clipLeft = 78;
    ladderText->clipRight = 241;
    geeText->y = 16;

    compassScale->bufPtr = gunSight->bufPtr = gfxBufSeg;
    compassScale->dstX = 90;
    compassScale->dstY = 16;
    compassScale->width = 141;
    compassScale->height = 3;
    gunSight->srcX = 130;
    gunSight->srcY = 38;
    gunSight->dstX = 147;
    gunSight->dstY = 48;
    gunSight->width = 25;
    gunSight->height = 15;
}

/* ===================================================================== */
/* Speed and altitude tapes                                               */
/* ===================================================================== */

/* The tapes have 4 labels, 20 rows apart, from the bottom up. */
#define TAPE_LABELS 4
#define TAPE_LABEL_ROWS 20
#define TAPE_BOTTOM 94
#define TAPE_TICKS_BOTTOM 77

static void NEAR drawSpeedTape(void) {
    int16 label = currentSpeedKnots / 50 - 1; /* they are 50 knots apart */
    int16 firstLabel = label;
    int16 offset = currentSpeedKnots % 50 * 2 / 5;
    int16 ticksRow = TAPE_TICKS_BOTTOM + offset;
    int16 count;
    char string[5];

    string[0] = ' ';
    string[3] = '0';
    string[4] = 0;
    tapeText->y = TAPE_BOTTOM + offset;
    for (count = TAPE_LABELS; count > 0; count--, label++) {
        tapeText->y -= TAPE_LABEL_ROWS;
        /* Start again from 0.                                                     */
        /* BUGFIX: from 900 to 949 knots this is on the 4th label, and the original */
        /* then misses the end of the loop and goes on for another 255 labels.      */
        if (label < 0 || label >= 20) {
            label = -1;
            ticksRow -= TAPE_LABEL_ROWS;
            continue;
        }
        tapeText->x = 49; /* drawing moves it */
        string[1] = '0' + label / 2;
        string[2] = (label & 1) ? '5' : '0';
        drawText(tapeText, string, CLIP_ROWS);
    }
    gfx_drawTapeTicks(ticksRow, firstLabel, 0, TICKS_LEFT);
}

static void NEAR drawAltitudeTape(void) {
    int16 thousands = altitude / 1000;
    int16 feet = altitude % 1000;
    int16 label, firstLabel, offset, ticksRow, count, number;
    char string[4];

    /* the labels are hundreds of feet up to 900, and then thousands */
    if (thousands == 0) {
        label = feet / 100 - 1;
        firstLabel = label;
        offset = feet % 100 * 2 / 10;
    } else {
        label = thousands + 8;
        firstLabel = 2;
        offset = feet * 2 / 100;
    }
    ticksRow = TAPE_TICKS_BOTTOM + offset;

    string[3] = 0;
    tapeText->y = TAPE_BOTTOM + offset;
    for (count = TAPE_LABELS; count > 0; count--, label++) {
        tapeText->y -= TAPE_LABEL_ROWS;
        if (label < 0) {
            ticksRow -= TAPE_LABEL_ROWS;
            continue;
        }
        tapeText->x = 255;
        if (label < 10) {
            string[0] = '0' + label;
            string[1] = string[2] = '0';
        } else {
            number = label - 9;
            string[0] = number < 10 ? ' ' : '0' + number / 10;
            string[1] = '0' + number % 10;
            string[2] = 'K';
        }
        drawText(tapeText, string, CLIP_ROWS);
    }
    gfx_drawTapeTicks(ticksRow, firstLabel, 0, TICKS_RIGHT);
}

/* ===================================================================== */
/* Compass                                                                */
/* ===================================================================== */

#define COMPASS_LABEL_COLUMNS 45 /* a label every 45 degrees */
#define COMPASS_LABEL(n) ((const char *)&compassTapeBuf[132 + ((n) & 7) * 8])

static void NEAR drawCompass(void) {
    uint16 heading = ourHeading - 0x2000; /* at the left end */
    int16 label = heading >> 13;
    int16 offset = ((heading >> 7) & 0x3f) * COMPASS_LABEL_COLUMNS >> 6;
    int16 scale = offset;

    compassText->x = 109 - offset;
    drawText(compassText, COMPASS_LABEL(label), CLIP_RIGHT);
    compassText->x = 109 - offset + COMPASS_LABEL_COLUMNS;
    drawText(compassText, COMPASS_LABEL(label + 1), CLIP_NONE);
    compassText->x = 109 - offset + COMPASS_LABEL_COLUMNS * 2;
    drawText(compassText, COMPASS_LABEL(label + 2), CLIP_NONE);
    compassText->x = 109 - offset + COMPASS_LABEL_COLUMNS * 3;
    drawText(compassText, COMPASS_LABEL(label + 3), CLIP_LEFT);

    /* there is a picture of the scale for each of the 10 columns between ticks, */
    /* 3 rows each from the bottom up                                            */
    if (ourHeading & 0x2000) scale += 5;
    compassScale->srcY = 27 - scale % 10 * 3;
    gfx_blitSprite(compassScale);
}

/* ===================================================================== */
/* Pitch ladder                                                           */
/* ===================================================================== */

/* The ladder has 5 rungs, 10 degrees and 52 rows apart, relative to the centre. */
#define RUNGS 5
#define RUNG_ROWS 52
#define RUNG_LEFT (-60)
#define RUNG_RIGHT 60
#define GAP_LEFT (-15) /* rungs below the horizon have a gap */
#define GAP_RIGHT 16
#define RUNG_TIP 5 /* the ends point to the horizon */

#define MAX_LADDER_POINTS (RUNGS * 6)
static struct LadderPoint {
    int16 x, y;
    int16 isLine; /* draw a line to it from the previous point */
} ladder[MAX_LADDER_POINTS];
static int16 ladderPointCount;

/* Returns the number of the point. */
static int16 NEAR addLadderPoint(int16 x, int16 y, int16 isLine) {
    struct LadderPoint *point = &ladder[ladderPointCount];
    point->x = x;
    point->y = y;
    point->isLine = isLine;
    return ladderPointCount++;
}

/* Rotate the ladder by the roll. Pixels are not square, so Y is scaled by 3/4. */
static void NEAR rotateLadder(void) {
    int16 cosRoll = sineOf(0x4000 - ourRoll);
    int16 sinRoll = sineOf(-ourRoll);
    struct LadderPoint *point = ladder;
    int16 count, x, y;

    for (count = ladderPointCount; count > 0; count--, point++) {
        x = point->x;
        y = point->y;
        point->x = (int16)(((int32)cosRoll * x << 1) >> 16) - (int16)(((int32)sinRoll * y << 1) >> 16);
        point->y = ((int16)((int32)cosRoll * y * 3 >> 16) >> 1) + ((int16)((int32)sinRoll * x * 3 >> 16) >> 1);
    }
}

static void NEAR drawRungLabel(int16 rung, int16 point, uint16 roll) {
    int16 label = rung + 11;
    int16 step = roll >> 10;

    if (label < 0 || label >= (int16)sizeof(pitchLabelTable) / 4) return;
    ladderText->x = ladder[point].x + 159 + (rung < 0 ? rungLabelOffsets[2] : rungLabelOffsets[0])[step];
    ladderText->y = ladder[point].y + 56 + rungLabelOffsets[1][step];
    drawText(ladderText, (const char *)&pitchLabelTable[label * 4], CLIP_ALL);
}

static void NEAR drawPitchLadder(void) {
    uint16 pitch = ourPitch < 0 ? -ourPitch : ourPitch;
    uint16 quarterDegrees = (uint16)((uint32)(pitch >> 6) * 360 >> 8);
    int16 centerRung = quarterDegrees / 40;
    int16 y = quarterDegrees % 40 * RUNG_ROWS / 40;
    int16 leftEnd[RUNGS], rightEnd[RUNGS];
    int16 firstRung, rung, i, tip, savedMaxX, savedMaxY;

    if (ourPitch < 0) {
        centerRung = -centerRung - 1;
        y = RUNG_ROWS - y;
    }
    firstRung = centerRung - 2;
    y += 2 * RUNG_ROWS;

    ladderPointCount = 0;
    for (i = 0; i < RUNGS; i++) {
        rung = firstRung + i;
        if (rung == 0 || rung == 9 || rung == -9)
            tip = 0;
        else if (rung < -9 || (rung > 0 && rung < 9))
            tip = RUNG_TIP;
        else
            tip = -RUNG_TIP;

        if (tip) addLadderPoint(RUNG_LEFT, y + tip, 0);
        leftEnd[i] = addLadderPoint(RUNG_LEFT, y, tip);
        if (rung <= 0) {
            addLadderPoint(GAP_LEFT, y, 1);
            addLadderPoint(GAP_RIGHT, y, 0);
        }
        rightEnd[i] = addLadderPoint(RUNG_RIGHT, y, 1);
        if (tip) addLadderPoint(RUNG_RIGHT, y + tip, 1);
        y -= RUNG_ROWS;
    }
    rotateLadder();

    savedMaxX = clipMaxX;
    savedMaxY = clipMaxY;
    clipMaxX = 160;
    clipMaxY = 76;
    gfx_setBlitOffset(gfx_getPresetOffset2()); /* the window starts at 80, 20 */
    gfx_setColor(gfxModeUnset != 0 ? COLOR_BLACK : COLOR_LIGHTGRAY);
    for (i = 1; i < ladderPointCount; i++) {
        if (!ladder[i].isLine) continue;
        lineX1 = ladder[i - 1].x + 79;
        lineY1 = ladder[i - 1].y + 36;
        lineX2 = ladder[i].x + 79;
        lineY2 = ladder[i].y + 36;
        drawClipLineGlobal();
    }
    gfx_setBlitOffset(0);
    clipMaxX = savedMaxX;
    clipMaxY = savedMaxY;

    for (i = 0; i < RUNGS; i++) {
        drawRungLabel(firstRung + i, leftEnd[i], ourRoll + 0x8000);
        drawRungLabel(firstRung + i, rightEnd[i], ourRoll);
    }
}

/* ===================================================================== */

void FAR drawHudTapesFar(void) {
    int16 page = gfx_getDisplayPage() & 0xff;
    tapeText->page = compassText->page = ladderText->page = geeText->page = page;
    compassScale->page = gunSight->page = page;
    gfx_setBlitOffset(0);

    drawSpeedTape();
    drawAltitudeTape();

    /* markers for the current speed, altitude and heading */
    gfx_setColor(COLOR_WHITE);
    gfx_drawLine(73, 56, 76, 56);
    gfx_drawLine(243, 56, 246, 56);
    gfx_drawLine(159, 20, 159, 22);

    drawCompass();

    /* the frame of the glass */
    gfx_drawLine(46, 96, 46, 15);
    gfx_drawLine(274, 96, 274, 15);
    gfx_setColor(COLOR_DARKGRAY);
    gfx_drawLine(45, 96, 45, 15);
    gfx_drawLine(275, 96, 275, 15);
    gfx_drawLine(275, 15, 232, 3);
    gfx_drawLine(232, 3, 90, 3);
    gfx_drawLine(45, 15, 89, 3);

    if (hudDrawnFlag != 0) gfx_blitSprite(gunSight);
    geeText->x = 60;
    drawText(geeText, geeLoadMsg, CLIP_NONE);
    if (pitchLadderVisible[0] != 0) drawPitchLadder();
}
