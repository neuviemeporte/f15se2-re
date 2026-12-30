/*
 * driver.c - runs the graphics driver on fixed input, and prints what comes out
 *
 * This is linked twice. One loads the original MGRAPHIC.EXE, the other has the C version from noasm/ in it, and both
 * have to print the same. A line has the test, the number of the case, and a sum of the page that was drawn on.
 *
 * The slots are called like the game does it: in the data segment and on the stack of another program. That program is
 * a block of memory here, which holds the arguments. A part of it that no slot should touch is checked after every call.
 *
 * These are different on purpose, and not compared:
 *   - lines that leave the page, which the C version clips
 *   - the text modes that are only for other graphics cards
 *   - the blanking of the screen in slots 0x45 and 0x46
 *   - the slots that no program uses
 */
#include "inttype.h"
#include "pointers.h"
#include "struct.h"
#include <conio.h>
#include <dos.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef NO_ASM
#include "noasm/gfx_impl.h"
#endif

#define ORIGINAL_DRIVER "e:mgraphic.exe"
#define DRIVER_PARAGRAPHS 0x400

#define PAGE_WIDTH 320
#define PAGE_HEIGHT 200
#define PAGE_WORDS 32000
#define PAGE_PARAGRAPHS 4000
#define VGA_SEG 0xA000

struct SlotCall {
    uint16 ax, bx, cx, dx, si, di, bp, es;
    uint16 sp; /* the flags afterwards */
    uint16 ss; /* DS afterwards */
    uint16 targetOff, targetSeg;
};

int16 loadDriver(const char *filename, uint16 segment);
void callSlot(struct SlotCall *call);
void fillPattern(uint16 segment, uint16 offset, uint16 words, uint16 seed);
uint32 sumWords(uint16 segment, uint16 offset, uint16 words);
uint16 firstSetWord(uint16 segment, uint16 words);

/* ===================================================================== */
/* The program that calls the driver                                      */
/* ===================================================================== */

/* Offsets in its segment. The first half is only there to be checked. */
#define GUARD_WORDS 0x4000
#define ARG_TEXT 0x8000
#define ARG_STRING 0x8100
#define ARG_SPRITE 0x8300
#define ARG_SPANS 0x8400
#define ARG_ROW 0x9000
#define STACK_TOP 0xF000

#define SPAN_ROWS 220

/* In ES, to see if a slot keeps it. */
#define OTHER_SEG 0x1234

static uint16 driverSeg, callerSeg, backPage, picturePage;
static uint32 guardSum;
static struct SlotCall regs;

static void FAR *callerData(uint16 offset) {
    return MK_FP(callerSeg, offset);
}

static uint16 allocate(uint16 paragraphs) {
    union REGS in, out;
    in.h.ah = 0x48;
    in.x.bx = paragraphs;
    intdos(&in, &out);
    if (out.x.cflag) {
        printf("no memory\n");
        exit(1);
    }
    return out.x.ax;
}

/* Fill in what a slot shouldn't depend on. */
static void clearRegs(void) {
    regs.ax = 0x1111;
    regs.bx = 0x2222;
    regs.cx = 0x3333;
    regs.dx = 0x4444;
    regs.si = 0x5555;
    regs.di = 0x6666;
    regs.bp = 0x7777;
    regs.es = OTHER_SEG;
}

/* Call a slot with the registers in regs, and up to 8 words on the stack. */
static uint16 callWith(int16 slot, const int16 *args, int16 argCount) {
    uint16 FAR *stack = (uint16 FAR *)callerData(STACK_TOP);
    int16 i;

    regs.sp = STACK_TOP;
    regs.ss = callerSeg;
    regs.targetSeg = *(uint16 FAR *)MK_FP(driverSeg, 0x18);
    regs.targetOff = *(uint16 FAR *)MK_FP(driverSeg, 0x24 + slot * 2);
    for (i = 0; i < 8; i++) stack[i] = i < argCount ? args[i] : 0x5a5a;
    callSlot(&regs);
    if (regs.ss != callerSeg) printf("slot %x changes DS\n", slot);
    if (regs.sp & 0x400) printf("slot %x leaves the direction flag set\n", slot);
    if (sumWords(callerSeg, 0, GUARD_WORDS) != guardSum) {
        printf("slot %x writes to the data of the program\n", slot);
        guardSum = sumWords(callerSeg, 0, GUARD_WORDS);
    }
    return regs.ax;
}

/* A slot that is called from C, which has to keep these registers. */
static uint16 call(int16 slot, int16 argCount, int16 a, int16 b, int16 c, int16 d, int16 e, int16 f, int16 g, int16 h) {
    int16 args[8];
    args[0] = a;
    args[1] = b;
    args[2] = c;
    args[3] = d;
    args[4] = e;
    args[5] = f;
    args[6] = g;
    args[7] = h;
    clearRegs();
    callWith(slot, args, argCount);
    if (regs.si != 0x5555 || regs.di != 0x6666 || regs.bp != 0x7777) printf("slot %x changes SI, DI or BP\n", slot);
    return regs.ax;
}
#define call0(slot) call(slot, 0, 0, 0, 0, 0, 0, 0, 0, 0)
#define call1(slot, a) call(slot, 1, a, 0, 0, 0, 0, 0, 0, 0)
#define call2(slot, a, b) call(slot, 2, a, b, 0, 0, 0, 0, 0, 0)

/* ===================================================================== */
/* Output                                                                  */
/* ===================================================================== */

static const char *testName;
static int16 caseNo;
static uint16 randomState;

static void beginTest(const char *name) {
    testName = name;
    caseNo = 0;
    randomState = 1;
}

static int16 randomTo(int16 limit) {
    randomState = randomState * 25173u + 13849u;
    return (int16)((randomState >> 4) % (limit + 1));
}

static void label(void) {
    printf("%s %d", testName, ++caseNo);
}

/* The sum of a page, and where the first pixel is that isn't 0. */
static void printPage(uint16 segment) {
    uint16 first = firstSetWord(segment, PAGE_WORDS);
    label();
    printf(" sum %08lx from %d,%d\n", sumWords(segment, 0, PAGE_WORDS), first % PAGE_WIDTH, first / PAGE_WIDTH);
}

static void clearBack(void) {
    fillPattern(backPage, 0, PAGE_WORDS, 0);
}

/* ===================================================================== */
/* Tests                                                                   */
/* ===================================================================== */

static void printDac(int16 first, int16 count, int16 step) {
    label();
    for (; count > 0; count--, first += step) {
        outp(0x3C7, first);
        printf(" %02x", inp(0x3C9));
        printf("%02x", inp(0x3C9));
        printf("%02x", inp(0x3C9));
    }
    printf("\n");
}

static void testConstants(void) {
    static const uint8 slots[] = {0x17, 0x1c, 0x1d, 0x31, 0x3f, 0x42, 0x43, 0x4c, 0x4d, 0x4e};
    uint32 mouseVector;
    int16 i;

    beginTest("constant");
    for (i = 0; i < sizeof(slots); i++) {
        label();
        printf(" slot %x: %u\n", slots[i], call0(slots[i]));
    }
    label();
    printf(" free memory: %u\n", call0(0x32) >= 0x100);

    /* these don't store it in the interrupt vectors */
    mouseVector = *(uint32 FAR *)MK_FP(0, 0xcc);
    call1(0x40, 111);
    call1(0x41, 319);
    label();
    printf(" vector kept %d\n", *(uint32 FAR *)MK_FP(0, 0xcc) == mouseVector);
}

static void testPalette(void) {
    int16 i;

    beginTest("palette");
    for (i = 0; i < 5; i++) {
        call1(0x44, i);
        printDac(0, 16, 1);
    }

    beginTest("cycle");
    for (i = 0; i < 24; i++) {
        if (i == 8) call1(0x4f, 9);
        call0(0x2e);
        printDac(0x0d, 16, 0x10);
        outp(0x3D4, 0x0D);
        label();
        printf(" shake %d\n", inp(0x3D5));
    }
}

static void testPages(void) {
    int16 page, row;

    beginTest("page");
    label();
    printf(" screen %x\n", call1(0x00, 0));
    call2(0x4b, backPage, 1);
    call2(0x4b, picturePage, 2);
    for (page = 0; page < 3; page++) {
        call1(0x0e, page);
        clearRegs();
        label();
        printf(" select %d\n", callWith(0x10, NULL, 0) == (page == 0 ? VGA_SEG : page == 1 ? backPage
                                                                                           : picturePage));
        clearRegs();
        regs.ax = 2 - page;
        callWith(0x0d, NULL, 0);
        label();
        printf(" keeps BX %d ES %d", regs.bx == 0x2222, regs.es == OTHER_SEG);
        clearRegs();
        printf(" select %d\n", callWith(0x10, NULL, 0) == (page == 2 ? VGA_SEG : page == 1 ? backPage
                                                                                           : picturePage));
    }
    clearRegs();
    regs.ax = picturePage;
    callWith(0x0f, NULL, 0);
    clearRegs();
    label();
    printf(" segment %d\n", callWith(0x10, NULL, 0) == picturePage);
    call1(0x3c, 0); /* the video mode doesn't change the page */
    clearRegs();
    label();
    printf(" segment %d\n", callWith(0x10, NULL, 0) == picturePage);
    call0(0x0c);
    clearRegs();
    label();
    printf(" back %d\n", callWith(0x10, NULL, 0) == backPage);

    /* a picture is copied row by row, as in picshow.asm */
    beginTest("picture");
    call1(0x0e, 0);
    fillPattern(backPage, 0, PAGE_WORDS, 77);
    for (page = 0; page < 3; page++) {
        clearRegs();
        regs.si = page;
        callWith(0x38, NULL, 0);
        label();
        printf(" page %d\n", regs.es == (page == 0 ? VGA_SEG : page == 1 ? backPage
                                                                         : picturePage));
    }
    clearRegs();
    regs.si = 1;
    callWith(0x38, NULL, 0);
    callWith(0x3b, NULL, 0);
    printPage(backPage);
    for (row = 0; row < PAGE_HEIGHT; row += 33) {
        fillPattern(callerSeg, ARG_ROW, PAGE_WIDTH / 2, row + 1);
        clearRegs();
        regs.di = row;
        regs.es = backPage;
        callWith(0x3a, NULL, 0);
        label();
        printf(" offset %u %u\n", regs.ax, regs.di);
        regs.di = regs.ax;
        regs.bp = ARG_ROW;
        regs.bx = row;
        regs.es = backPage;
        callWith(row & 1 ? 0x33 : 0x34, NULL, 0);
        printPage(backPage);
    }

    clearRegs();
    label();
    printf(" still on the screen %d\n", callWith(0x10, NULL, 0) == VGA_SEG);

    beginTest("present");
    fillPattern(backPage, 0, PAGE_WORDS, 5);
    call0(0x2c);
    printPage(VGA_SEG);
    label();
    printf(" display page %d\n", call0(0x2d) & 0xff);
    clearRegs();
    label();
    printf(" still on the screen %d\n", callWith(0x10, NULL, 0) == VGA_SEG);
    call0(0x2b);
    printPage(VGA_SEG);
    fillPattern(picturePage, 0, PAGE_WORDS, 6);
    call1(0x0e, 1);
    call1(0x30, picturePage);
    printPage(backPage);
}

static void testCopy(void) {
    static const int16 rects[][6] = {
        /* source, target, size */
        {0, 0, 0, 0, 320, 200},
        {0, 0, 319, 199, 1, 1},
        {10, 20, 31, 41, 17, 9},
        {11, 100, 8, 0, 64, 50},
        {300, 180, 0, 100, 20, 20},
        {100, 10, 101, 90, 219, 3}};
    int16 i;

    beginTest("copy");
    fillPattern(picturePage, 0, PAGE_WORDS, 1234);
    for (i = 0; i < sizeof(rects) / sizeof(rects[0]); i++) {
        clearBack();
        call(0x2a, 8, 2, rects[i][0], rects[i][1], 1, rects[i][2], rects[i][3], rects[i][4], rects[i][5]);
        printPage(backPage);
    }

    beginTest("switch color");
    *(int16 FAR *)callerData(ARG_TEXT) = 1;
    for (i = 0; i < 10; i++) {
        int16 x = randomTo(300), y = randomTo(180);
        fillPattern(backPage, 0, PAGE_WORDS, i + 1);
        call(0x29, 7, ARG_TEXT, x, y, x + randomTo(319 - x), y + randomTo(199 - y), randomTo(7), 0x40 + i, 0);
        printPage(backPage);
    }
}

/* clip: top, bottom, left, right. Slot 0x47 is the only one that uses it. */
static void drawSprite(int16 slot, int16 x, int16 y, int16 width, int16 height, const int16 *clip) {
    int16 FAR *sprite = (int16 FAR *)callerData(ARG_SPRITE);
    int16 i;

    fillPattern(backPage, 0, PAGE_WORDS, 7); /* not empty, to see what is transparent */
    sprite[0] = picturePage;
    sprite[1] = randomTo(320 - width);
    sprite[2] = randomTo(200 - height);
    sprite[3] = 1;
    sprite[4] = x;
    sprite[5] = y;
    sprite[6] = width;
    sprite[7] = height;
    for (i = 0; i < 4; i++) sprite[8 + i] = clip[i];
    if (slot == 0x12 || slot == 0x4a) {
        clearRegs();
        regs.bp = ARG_SPRITE;
        callWith(slot, NULL, 0);
        if (regs.bp != ARG_SPRITE || regs.es != OTHER_SEG) printf("slot %x changes BP or ES\n", slot);
    } else {
        call1(slot, ARG_SPRITE);
    }
    printPage(backPage);

    /* only the position may change, the game sets that each time */
    label();
    printf(" size %d %d\n", sprite[6], sprite[7]);
}

static void testSprites(void) {
    static const int16 slots[] = {0x11, 0x12, 0x49, 0x4a, 0x47};
    static const int16 everything[4] = {0, 199, 0, 319};
    static const int16 view[4] = {0, 97, 0, 319};
    static const int16 scope[4] = {104, 175, 120, 199};
    int16 i, x, y;

    beginTest("sprite");
    fillPattern(picturePage, 0, PAGE_WORDS, 4321);
    for (i = 0; i < sizeof(slots) / sizeof(slots[0]); i++) {
        drawSprite(slots[i], 0, 0, 16, 16, everything);
        drawSprite(slots[i], 303, 183, 17, 17, everything);
        drawSprite(slots[i], 101, 63, 1, 1, everything);
        drawSprite(slots[i], 77, 33, 50, 21, everything);
    }

    /* over each side of the window, and each corner */
    beginTest("clipped sprite");
    for (y = 101; y <= 179; y += 3) {
        for (x = 114; x <= 202; x += y > 107 && y < 166 ? 11 : 4) drawSprite(0x47, x, y, 7, 7, scope);
    }
    drawSprite(0x47, 100, 90, 120, 100, scope);
    drawSprite(0x47, -9, 40, 20, 20, view);
    drawSprite(0x47, 310, -5, 20, 20, view);
    drawSprite(0x47, 100, 85, 32, 20, view);
    drawSprite(0x47, 100, 97, 32, 20, view);
    drawSprite(0x47, 100, 98, 32, 20, view);
}

static void setColor(int16 color) {
    if (color & 1) {
        call1(0x21, color);
    } else {
        clearRegs();
        regs.ax = color << 8;
        callWith(0x20, NULL, 0);
        /* the 3D code keeps the edge it is about to draw in BX */
        if (regs.bx != 0x2222 || regs.es != OTHER_SEG) printf("slot 20 changes BX or ES\n");
    }
}

static void drawLine(int16 x1, int16 y1, int16 x2, int16 y2) {
    clearBack();
    clearRegs();
    regs.ax = x1;
    regs.bx = y1;
    regs.cx = x2;
    regs.dx = y2;
    callWith(0x1f, NULL, 0);
    if (regs.es != OTHER_SEG) printf("slot 1f changes ES\n");
    printPage(backPage);
}

static void testLines(void) {
    int16 i;

    beginTest("line");
    call1(0x0e, 1);
    call0(0x18);
    setColor(15);
    drawLine(0, 0, 319, 199);
    drawLine(319, 0, 0, 199);
    drawLine(0, 0, 0, 0);
    drawLine(319, 199, 319, 199);
    drawLine(5, 10, 5, 90);
    drawLine(5, 90, 5, 10);
    drawLine(9, 50, 300, 50);
    drawLine(300, 50, 9, 50);
    drawLine(10, 10, 60, 60);
    drawLine(10, 60, 60, 10);
    for (i = 0; i < 60; i++) {
        setColor(i + 1);
        drawLine(randomTo(319), randomTo(199), randomTo(319), randomTo(199));
    }

    /* relative to a window */
    for (i = 0; i < 20; i++) {
        int16 x = randomTo(200), y = randomTo(100);
        uint16 offset = call2(0x3e, x, y);
        if (i & 1) {
            call1(0x1a, offset);
        } else {
            clearRegs();
            regs.ax = offset;
            callWith(0x1b, NULL, 0);
            if (regs.es != OTHER_SEG) printf("slot 1b changes ES\n");
        }
        label();
        printf(" offset %u %u\n", offset, call0(0x1e));
        drawLine(randomTo(319 - x), randomTo(199 - y), randomTo(319 - x), randomTo(199 - y));
    }
    call0(0x19);
    label();
    printf(" offset %u\n", call0(0x1e));
}

static void fillSpans(int16 slot, int16 firstRow, int16 lastRow) {
    clearRegs();
    regs.ax = firstRow;
    regs.cx = lastRow;
    regs.bx = ARG_SPANS;
    callWith(slot, NULL, 0);
    /* the 3D code reads the model through ES */
    if (regs.es != OTHER_SEG) printf("slot %x changes ES\n", slot);
    printPage(backPage);
}

static void testSpans(void) {
    uint16 FAR *minX = (uint16 FAR *)callerData(ARG_SPANS);
    uint16 FAR *maxX = minX + SPAN_ROWS;
    int16 i, row;

    beginTest("spans");
    for (i = 0; i < 30; i++) {
        clearBack();
        setColor(i + 1);
        for (row = 0; row < SPAN_ROWS; row++) {
            int16 kind = randomTo(9);
            minX[row] = randomTo(319);
            maxX[row] = minX[row] + randomTo(319 - minX[row]);
            if (kind == 0) {
                minX[row] = 0xffff; /* nothing on this row */
                maxX[row] = 0;
            } else if (kind == 1) {
                maxX[row] = minX[row];
            } else if (kind == 2) {
                minX[row] = maxX[row] = 0;
            } else if (kind == 3) {
                minX[row] = maxX[row] = 319;
            } else if (kind == 4) {
                minX[row] = 0;
            }
        }
        row = randomTo(199);
        fillSpans(i & 1 ? 0x25 : 0x28, row, row + randomTo(199 - row));
    }
    clearBack();
    fillSpans(0x28, 0, 199);
    clearBack();
    fillSpans(0x28, -1, 10);
    fillSpans(0x28, -1, 0);

    /* relative to a window */
    call1(0x1a, call2(0x3e, 0, 40));
    clearBack();
    fillSpans(0x25, 3, 90);
    call0(0x18);
}

static void testTicks(void) {
    int16 row, kind;

    beginTest("ticks");
    for (kind = 0; kind < 8; kind++) {
        for (row = 20; row < 125; row += kind & 1 ? 3 : 1) {
            clearBack();
            clearRegs();
            regs.bx = row;
            regs.dx = kind & 1 ? 0 : 7;
            regs.cx = kind >> 1 & 1;
            regs.si = kind & 4 ? 2 : 0;
            callWith(0x0b, NULL, 0);
            printPage(backPage);
        }
    }
}

static void drawText(int16 slot, int16 font, int16 mode, int16 color, int16 x, int16 y, const char *string, const int16 *clip) {
    int16 FAR *text = (int16 FAR *)callerData(ARG_TEXT);
    char FAR *copy = (char FAR *)callerData(ARG_STRING);
    int16 i;

    clearBack();
    text[0] = 1;
    text[1] = mode;
    text[2] = color;
    text[3] = 0;
    text[4] = x;
    text[5] = y;
    text[6] = font;
    for (i = 0; i < 4; i++) text[7 + i] = clip ? clip[i] : 0;
    while ((*copy++ = *string++) != 0) {}
    if (slot == 5) {
        call2(slot, ARG_TEXT, ARG_STRING);
    } else {
        clearRegs();
        regs.bp = ARG_TEXT;
        regs.bx = ARG_STRING;
        callWith(slot, NULL, 0);
        if (regs.bp != ARG_TEXT || regs.es != OTHER_SEG) printf("slot %x changes BP or ES\n", slot);
    }
    printPage(backPage);
    if (slot == 5) {
        /* the next string continues from here */
        label();
        printf(" x %d color %d\n", text[4], text[2]);
    }
}

static void testText(void) {
    static const int16 fonts[] = {1, 3, 4, 5, 0}; /* 0 is that of the HUD, and doesn't have a table of widths */
    /* top, bottom, left, right; the compass, the pitch ladder, and the tapes of both sizes of the HUD */
    static const int16 windows[][4] = {{0, 200, 90, 230}, {20, 95, 78, 241}, {26, 86, 0, 320}, {68, 98, 0, 320}};
    char string[40];
    int16 i, ch, mode;

    beginTest("char width");
    for (i = 0; i < 4; i++) {
        label();
        for (ch = 0x20; ch < 0x100; ch++) printf(" %d", call2(0x2f, ch, fonts[i]));
        printf("\n");
    }

    beginTest("text");
    for (i = 0; i < sizeof(fonts) / sizeof(fonts[0]); i++) {
        string[1] = 0;
        for (ch = 0x20; ch < 0x80; ch++) {
            string[0] = (char)ch;
            drawText(5, fonts[i], 0, 1 + ch % 15, 100, 50, string, NULL);
        }
        drawText(5, fonts[i], 0, 15, 3, 0, "Strike Eagle II, 1989", NULL);
        drawText(5, fonts[i], 2, 15, 7, 190, "a \x8c red \x82green\x8f word", NULL);
        drawText(4, fonts[i], 0, 9, 8, 100, "MiG-29 [Fulcrum] {~}", NULL);
        drawText(5, fonts[i], 0, 9, 8, 100, "", NULL);
    }

    /* over the sides of a window, in the font of the HUD */
    beginTest("clipped text");
    for (mode = 0; mode < 4; mode += 2) {
        for (i = -16; i < 6; i++) {
            drawText(2, 0, mode, 15, 90 + i, 5, "090", windows[0]);
            drawText(3, 0, mode, 15, 230 - 6 + i, 5, "270", windows[0]);
            drawText(6, 0, mode, 7, 78 + i, 40, "-35", windows[1]);
            drawText(6, 0, mode, 7, 241 - 6 + i, 40, "-35", windows[1]);
        }
        for (i = -7; i < 7; i++) {
            drawText(1, 0, mode, 15, 49, 26 + i, "450", windows[2]);
            drawText(1, 0, mode, 15, 255, 86 + i, "12K", windows[2]);
            drawText(1, 0, mode, 15, 100, 68 + i, "900", windows[3]);
            drawText(1, 0, mode, 15, 100, 98 + i, "900", windows[3]);
            drawText(6, 0, mode, 7, 76, 20 + i, "-35", windows[1]);
            drawText(6, 0, mode, 7, 236, 95 + i, "-35", windows[1]);
        }
    }
}

int main(void) {
    uint16 commSeg = allocate(0x40);

    /* the programs and the C driver find the driver through this block */
    *(uint16 FAR *)MK_FP(0, 0x4f0) = commSeg;
    driverSeg = allocate(DRIVER_PARAGRAPHS);
    *(uint16 FAR *)MK_FP(commSeg, 0x1a) = driverSeg;
#ifdef NO_ASM
    gfx_buildVirtualOverlay(driverSeg);
#else
    if (loadDriver(ORIGINAL_DRIVER, driverSeg) != 0) {
        printf("can't load " ORIGINAL_DRIVER "\n");
        return 1;
    }
#endif
    callerSeg = allocate(0x1000);
    backPage = allocate(PAGE_PARAGRAPHS);
    picturePage = allocate(PAGE_PARAGRAPHS);
    fillPattern(callerSeg, 0, GUARD_WORDS, 99);
    guardSum = sumWords(callerSeg, 0, GUARD_WORDS);

    call1(0x3c, 0);
    testConstants();
    testPalette();
    testPages();
    testCopy();
    testSprites();
    testLines();
    testSpans();
    testTicks();
    testText();

    {
        union REGS in, out;
        in.x.ax = 3;
        int86(0x10, &in, &out);
    }
    printf("done\n");
    return 0;
}
