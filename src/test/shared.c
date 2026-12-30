/*
 * shared.c - runs the shared picture and drawing routines on fixed input, and prints what comes out
 *
 * This is linked twice, with the assembly from shared/ and with the C versions in noasm/, and both have to print the
 * same. The pictures are made here, from random codes that a compressor could have written.
 *
 * Not in here:
 *   - the string functions, which the NOASM build takes from the C library
 *   - unpackString() and decodePicFromMemory(), which nothing calls
 *   - lines that leave the window: only the assembly clips them, and the game doesn't draw any
 */
#include "inttype.h"
#include "pointers.h"
#include "struct.h"
#include "slot.h"
#include "shared/common.h"
#include <dos.h>
#include <stdio.h>
#include <stdlib.h>
#ifdef NO_ASM
#include "noasm/gfx_impl.h"
#endif

#define PAGE_WIDTH 320
#define PAGE_HEIGHT 200
#define PAGE_WORDS 32000
#define PAGE_PARAGRAPHS 4000
#define PAGES 2

extern int16 lineX1, lineX2, lineY1, lineY2;
extern uint16 logCurPageSeg, logPageSegs[PAGES];

void fillPattern(uint16 segment, uint16 offset, uint16 words, uint16 seed);
uint32 sumWords(uint16 segment, uint16 offset, uint16 words);

static uint8 color;
static const char *testName;
static int16 caseNo;
static uint32 randomState;

static void beginTest(const char *name) {
    testName = name;
    caseNo = 0;
    randomState = 1;
}

static void label(void) {
    printf("%s %d", testName, ++caseNo);
}

static uint16 randomTo(uint16 limit) {
    randomState = randomState * 1103515245L + 12345;
    return (uint16)(randomState >> 16) % (limit + 1);
}

static void printPage(uint16 segment) {
    label();
    printf(" sum %08lx\n", sumWords(segment, 0, PAGE_WORDS));
}

/* ===================================================================== */
/* The graphics slots, called by gfxlog.asm                               */
/* ===================================================================== */

void logPage(int16 page) {
    logCurPageSeg = logPageSegs[page];
}

void logPageSeg(uint16 segment) {
    logCurPageSeg = segment;
}

void logColor(int16 newColor) {
    color = (uint8)newColor;
}

void logLine(int16 x1, int16 y1, int16 x2, int16 y2) {
    label();
    printf(" line %d,%d %d,%d\n", x1, y1, x2, y2);
}

void logSpans(const uint16 *minX, int16 firstRow, int16 lastRow) {
    const uint16 *maxX = minX + 220;
    int16 row;
    uint16 x;

    for (row = firstRow; row <= lastRow; row++) {
        for (x = minX[row]; x <= maxX[row]; x++) *(uint8 FAR *)MK_FP(logCurPageSeg, row * PAGE_WIDTH + x) = color;
    }
}

extern void FAR logSetPage1(void);
extern void FAR logSetPageN(void);
extern void FAR logSetCurPageSeg(void);
extern void FAR logGetCurPageSeg(void);
extern void FAR logDrawLine(void);
extern void FAR logSetDrawColor(void);
extern void FAR logDirtyRect(void);
extern void FAR logNothing(void);
extern void FAR logGetPageSeg(void);
extern void FAR logGetRowOffset(void);
extern void FAR logClearPage(void);
extern void FAR logFillRow(void);

#ifdef NO_ASM
extern GfxFarFn gfxFarTableExported[84];
#define SET_SLOT(number, name, function) gfxFarTableExported[number] = (GfxFarFn)(function)
#else
/* Each slot is a far jump, with the address after the opcode */
#define SET_SLOT(number, name, function) *(void(FAR *FAR *)(void))((char FAR *)(name) + 1) = (function)
#endif

static void setupSlots(void) {
    SET_SLOT(0x0d, gfx_setPage1, logSetPage1);
    SET_SLOT(0x0e, gfx_setPageN, logSetPageN);
    SET_SLOT(0x0f, gfx_setCurPageSeg, logSetCurPageSeg);
    SET_SLOT(0x10, gfx_getCurPageSeg, logGetCurPageSeg);
    SET_SLOT(0x1f, gfx_drawLine, logDrawLine);
    SET_SLOT(0x20, gfx_setDrawColor, logSetDrawColor);
    SET_SLOT(0x22, gfx_nop22, logNothing);
    SET_SLOT(0x25, gfx_dirtyRect, logDirtyRect);
    SET_SLOT(0x28, gfx_dirtyRect2, logDirtyRect);
    SET_SLOT(0x33, gfx_fillRow, logFillRow);
    SET_SLOT(0x34, gfx_fillRow2, logFillRow);
    SET_SLOT(0x35, gfx_copyRow, logNothing);
    SET_SLOT(0x36, gfx_nop36, logNothing);
    SET_SLOT(0x37, gfx_nop37, logNothing);
    SET_SLOT(0x38, gfx_getPageSeg, logGetPageSeg);
    SET_SLOT(0x3a, gfx_getRowOffset, logGetRowOffset);
    SET_SLOT(0x3b, gfx_clearPage, logClearPage);
    SET_SLOT(0x51, gfx_nop51, logNothing);
}

/* ===================================================================== */
/* Pictures                                                                */
/* ===================================================================== */

#define PICTURE_FILE "shared.pic"
#define PICTURE_CODES 50000u
#define RUN_CODE 0x90 /* followed by the number of pixels, or 0 for a pixel of this value */
#define FIRST_FREE_CODE 256

/* The first and last value of what each code stands for. */
static uint8 firstValue[2048 + 1], lastValue[2048 + 1];

static FILE *picture;
static uint32 bits;
static int16 bitCount;

static void writeCode(uint16 code, int16 width) {
    bits |= (uint32)code << bitCount;
    bitCount += width;
    while (bitCount >= 8) {
        putc((int)(bits & 0xff), picture);
        bits >>= 8;
        bitCount -= 8;
    }
}

/* Codes that are always in the dictionary, or the next one to go in, which stands for the last string and its first
 * character again. The width grows with the dictionary, and it starts over when that would need more than maxWidth. */
static void makePicture(int16 header, int16 maxWidth, int16 runs) {
    uint16 count, code, previous = 0, lastCode = FIRST_FREE_CODE * 2 - 1, nextCode = FIRST_FREE_CODE;
    int16 width = 9;

    picture = fopen(PICTURE_FILE, "wb");
    putc(header, picture);
    bits = 0;
    bitCount = 0;
    for (code = 0; code < FIRST_FREE_CODE; code++) firstValue[code] = lastValue[code] = (uint8)code;
    for (count = 0; count < PICTURE_CODES; count++) {
        switch (randomTo(15)) {
        case 0:
            code = nextCode;
            break;
        case 1:
            code = runs ? RUN_CODE : 7;
            break;
        case 2:
        case 3:
            code = randomTo(12);
            break;
        default:
            code = randomTo(nextCode - 1);
        }
        /* the first string in an empty dictionary continues one from before, which isn't there anymore */
        if (code == FIRST_FREE_CODE) code = 3;
        /* a run of 1 isn't worth it, and the assembly makes it one of 256 */
        firstValue[nextCode] = firstValue[previous];
        if (lastValue[previous] == RUN_CODE && firstValue[code] == 1) code = 5;
        lastValue[nextCode] = firstValue[code];
        previous = code;
        writeCode(code, width);
        if (++nextCode > lastCode) {
            width++;
            lastCode = lastCode * 2 + 1;
            if (width > maxWidth) {
                width = 9;
                lastCode = FIRST_FREE_CODE * 2 - 1;
                nextCode = FIRST_FREE_CODE;
            }
        }
    }
    writeCode(0, 15);
    fclose(picture);
}

static void showPicture(void) {
    int16 handle;

    fillPattern(logPageSegs[0], 0, PAGE_WORDS, 1);
    handle = openFile(PICTURE_FILE, 0);
    decodePic(handle, logPageSegs[0]);
    closeFile(handle);
    printPage(logPageSegs[0]);

    fillPattern(logPageSegs[1], 0, PAGE_WORDS, 1);
    handle = openFile(PICTURE_FILE, 0);
#ifdef STRICT_TYPES
    showPicFile(handle, 1);
#else
    showPicFile(handle, 1, 0);
#endif
    closeFile(handle);
    printPage(logPageSegs[1]);
    label();
    printf(" page kept %d\n", logCurPageSeg == logPageSegs[0]);
}

static void testPictures(void) {
    int16 width, i;

    beginTest("picture");
    logCurPageSeg = logPageSegs[0];
    for (width = 9; width <= 11; width++) {
        for (i = 0; i < 4; i++) {
            /* two pixels in a byte, or one */
            makePicture(i & 1 ? -width : width, width, i & 2);
            showPicture();
        }
    }
}

/* ===================================================================== */
/* Rectangles and lines                                                    */
/* ===================================================================== */

static void testRectangles(void) {
    static struct PageDesc page = {1, 0, 5, 9, 0, 0, 1, 0, 199, 0, 319};
    int16 i;

    beginTest("rectangle");
    logCurPageSeg = logPageSegs[0];
    for (i = 0; i < 40; i++) {
        int16 x1 = i ? randomTo(310) : 0, y1 = i ? randomTo(199) : 0;
        int16 x2 = i ? x1 + 1 + randomTo(318 - x1) : 319, y2 = i ? y1 + randomTo(199 - y1) : 199;
        fillPattern(logPageSegs[1], 0, PAGE_WORDS, i + 1);
        page.bgColor = i + 1;
        clearRect(&page, x1, y1, x2, y2);
        printPage(logPageSegs[1]);
        label();
        printf(" page kept %d\n", logCurPageSeg == logPageSegs[0]);
    }

    beginTest("line");
    for (i = 0; i < 40; i++) {
        lineX1 = randomTo(319);
        lineY1 = randomTo(111);
        lineX2 = i & 1 ? lineX1 : randomTo(319);
        lineY2 = i & 2 ? lineY1 : randomTo(111);
        drawClipLine();
    }
}

int main(void) {
    int16 i;

    for (i = 0; i < PAGES; i++) {
        union REGS in, out;
        in.h.ah = 0x48;
        in.x.bx = PAGE_PARAGRAPHS;
        intdos(&in, &out);
        if (out.x.cflag) {
            printf("no memory\n");
            return 1;
        }
        logPageSegs[i] = out.x.ax;
    }
    setupSlots();
    testPictures();
    testRectangles();
    remove(PICTURE_FILE);
    printf("done\n");
    return 0;
}
