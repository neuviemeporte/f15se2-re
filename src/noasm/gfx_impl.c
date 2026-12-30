/*
 * gfx_impl.c - C replacement for MGRAPHIC.EXE, the MCGA graphics driver
 * (mode 13h: 320x200 pixels of a byte each).
 *
 * f15.exe provides these functions to start.exe, egame.exe and end.exe as an
 * overlay: a table of slots that they far-call into. That means:
 *   - DS is the data segment of the caller. Near pointers from the caller work,
 *     but the static data of this file has to be reached with F15_DATA.
 *   - The C library's static data can't be reached at all, so don't call functions
 *     that use it. int86, intdos and the like store errno, which would end up in
 *     the data of the caller. Use biosVideo, biosReadKey and dosAlloc instead.
 *   - The state has to be in the overlay block, where every program can find it.
 *   - Slots that take their arguments in registers are entered through
 *     regshim.asm, which calls the function here that is named *_impl.
 */

#include "gfx_impl.h"
#include "gfx_blit.h"
#include "const.h"
#include "struct.h"
#include "slot.h"
#include <dos.h>
#include <stdio.h>

#include "fontdata.h"

#define VGA_SEG 0xA000
#define PAGE_COUNT 16

/* Low memory has the segment of the block that the programs communicate through,
 * and that has the segment of the gfx overlay. */
#define COMM_SEG_PTR ((uint16 FAR *)MK_FP(0, 0x4f0))
#define COMM_GFX_OVERLAY 0x1a

static GfxState FAR *gfx_getState(void) {
    uint16 overlaySeg = *(uint16 FAR *)MK_FP(*COMM_SEG_PTR, COMM_GFX_OVERLAY);
    return (GfxState FAR *)MK_FP(overlaySeg, GFX_STATE_OFFSET);
}

/* Far pointer to static data of f15.exe, given its near address. */
#define F15_DATA(type, state, var) ((const type FAR *)MK_FP((state)->f15DataSeg, PTR_OFF(var)))

/* Far pointer to a pixel. Coordinates outside the page wrap within the segment. */
static uint8 FAR *pixelAt(uint16 seg, int16 x, int16 y) {
    return (uint8 FAR *)MK_FP(seg, (uint16)(y * PAGE_WIDTH + x));
}

/* ===================================================================== */
/* Video mode and palette                                                 */
/* ===================================================================== */

/* Slot 0x3c */
void FAR CDECL gfx_setMode13(int16 monoFlag) {
    GfxState FAR *s;
    (void)monoFlag;

    /* Turn off summing to gray first, or the BIOS may load a gray palette. */
    biosVideo(0x1201, 0x0033, 0, 0);
    biosVideo(0x0013, 0, 0, 0);

    /* check that the mode is supported */
    if ((biosVideo(0x0F00, 0, 0, 0) & 0xFF) != 0x13) return;

    s = gfx_getState();
    s->pageSegs[0] = VGA_SEG;
    s->curPageSeg = s->pageSegs[1];
    s->modeFlag = 1;
}

/* Slot 0x45 */
void FAR CDECL gfx_waitRetrace(void) {
    while (inp(0x3DA) & 0x08) {}
    while (!(inp(0x3DA) & 0x08)) {}
}

/* Slot 0x46. MGRAPHIC blanks the screen in slot 0x45 and shows it again here, */
/* also in sync with the retrace. There is no page to flip.                    */
void FAR CDECL gfx_flipPage(void) {
    gfx_waitRetrace();
}

/* clang-format off */
static const uint8 palettes[5][48] = {
    /* Palette 0: standard VGA 16-color */
    {
        0x00, 0x00, 0x00,  0x00, 0x00, 0x2a,  0x00, 0x2a, 0x00,  0x00, 0x2a, 0x2a,
        0x2a, 0x00, 0x00,  0x2a, 0x00, 0x2a,  0x2a, 0x15, 0x00,  0x2a, 0x2a, 0x2a,
        0x15, 0x15, 0x15,  0x15, 0x15, 0x3f,  0x15, 0x3f, 0x15,  0x15, 0x3f, 0x3f,
        0x3f, 0x15, 0x15,  0x3f, 0x15, 0x3f,  0x3f, 0x3f, 0x15,  0x3f, 0x3f, 0x3f
    },
    /* Palette 1: magenta darkened */
    {
        0x00, 0x00, 0x00,  0x00, 0x00, 0x2a,  0x00, 0x2a, 0x00,  0x00, 0x2a, 0x2a,
        0x2a, 0x00, 0x00,  0x00, 0x00, 0x00,  0x2a, 0x15, 0x00,  0x2a, 0x2a, 0x2a,
        0x15, 0x15, 0x15,  0x15, 0x15, 0x3f,  0x15, 0x3f, 0x15,  0x15, 0x3f, 0x3f,
        0x3f, 0x15, 0x15,  0x3f, 0x15, 0x3f,  0x3f, 0x3f, 0x15,  0x3f, 0x3f, 0x3f
    },
    /* Palette 2: bright red/yellow zeroed */
    {
        0x00, 0x00, 0x00,  0x00, 0x00, 0x2a,  0x00, 0x2a, 0x00,  0x00, 0x2a, 0x2a,
        0x2a, 0x00, 0x00,  0x2a, 0x00, 0x2a,  0x2a, 0x15, 0x00,  0x2a, 0x2a, 0x2a,
        0x15, 0x15, 0x15,  0x15, 0x15, 0x3f,  0x15, 0x3f, 0x15,  0x15, 0x3f, 0x3f,
        0x3f, 0x15, 0x15,  0x00, 0x00, 0x00,  0x3f, 0x3f, 0x15,  0x3f, 0x3f, 0x3f
    },
    /* Palette 3: all black (fade out) */
    {
        0x00, 0x00, 0x00,  0x00, 0x00, 0x00,  0x00, 0x00, 0x00,  0x00, 0x00, 0x00,
        0x00, 0x00, 0x00,  0x00, 0x00, 0x00,  0x00, 0x00, 0x00,  0x00, 0x00, 0x00,
        0x00, 0x00, 0x00,  0x00, 0x00, 0x00,  0x00, 0x00, 0x00,  0x00, 0x00, 0x00,
        0x00, 0x00, 0x00,  0x00, 0x00, 0x00,  0x00, 0x00, 0x00,  0x00, 0x00, 0x00
    },
    /* Palette 4: green zeroed */
    {
        0x00, 0x00, 0x00,  0x00, 0x00, 0x2a,  0x00, 0x00, 0x00,  0x00, 0x2a, 0x2a,
        0x2a, 0x00, 0x00,  0x2a, 0x00, 0x2a,  0x2a, 0x15, 0x00,  0x2a, 0x2a, 0x2a,
        0x15, 0x15, 0x15,  0x15, 0x15, 0x3f,  0x00, 0x00, 0x00,  0x15, 0x3f, 0x3f,
        0x3f, 0x15, 0x15,  0x3f, 0x15, 0x3f,  0x3f, 0x3f, 0x15,  0x3f, 0x3f, 0x3f
    }
};
/* clang-format on */

/* Slot 0x44: load one of the palettes into the first 16 DAC registers. */
void FAR CDECL gfx_setDac(uint16 palIdx) {
    if (palIdx > 4) return;

    /* set a block of DAC registers */
    biosVideo(0x1012, 0, 16, F15_DATA(uint8, gfx_getState(), palettes[palIdx]));
    gfx_waitRetrace();
}

/* Slot 0x4f: shake the screen for a number of frames. */
void FAR CDECL gfx_setDacAnimCount(uint16 count) {
    gfx_getState()->dacCounter = (uint8)count;
}

/* clang-format off */
static const uint8 dacFirePalette[16][3] = {
    {0x00, 0x00, 0x00}, {0x00, 0x00, 0x2a}, {0x00, 0x2a, 0x00}, {0x00, 0x2a, 0x2a},
    {0x2a, 0x00, 0x00}, {0x2a, 0x00, 0x2a}, {0x2a, 0x15, 0x00}, {0x2a, 0x2a, 0x2a},
    {0x15, 0x15, 0x15}, {0x15, 0x15, 0x3f}, {0x15, 0x3f, 0x15}, {0x15, 0x3f, 0x3f},
    {0x3f, 0x15, 0x15}, {0x3f, 0x15, 0x3f}, {0x3f, 0x3f, 0x15}, {0x3f, 0x3f, 0x3f}
};
/* clang-format on */
static const uint8 dacFireIndex[4] = {0x0c, 0x04, 0x0c, 0x0e};

/* Slot 0x2e: once per frame, move on the colour that fire and warnings blink in, */
/* and the screen shake.                                                          */
void FAR CDECL gfx_dacCycle(void) {
    GfxState FAR *s = gfx_getState();
    uint16 phase = s->dacPhase * 5 + 1;
    const uint8 FAR *color = F15_DATA(uint8, s, dacFireIndex);
    uint8 reg, jitter;

    s->dacPhase = phase;
    color = F15_DATA(uint8, s, dacFirePalette[0]) + color[phase & 3] * 3;

    /* the same colour in each of the 8 shades (0x8d to 0xfd), and the plain one */
    reg = 0x8d;
    do {
        outp(0x3C8, reg);
        outp(0x3C9, color[0]);
        outp(0x3C9, color[1]);
        outp(0x3C9, color[2]);
        reg += 0x10;
    } while (reg != 0x1d);

    if (s->dacCounter != 0) {
        jitter = (uint8)((phase >> 8) & 3);
        if (--s->dacCounter == 0) jitter = 0;
        outp(0x3D4, 0x0D); /* low byte of the CRTC start address */
        outp(0x3D5, jitter);
    }
}

/* ===================================================================== */
/* Pages                                                                  */
/* ===================================================================== */

/* Slot 0x00: allocate 64K for a page. Page 0 stays the screen once that is set up. */
int16 FAR CDECL gfx_allocPage(int16 n) {
    GfxState FAR *s = gfx_getState();
    uint16 seg;

    if (s->pageSegs[0] == 0) gfx_setMode13(0);
    seg = dosAlloc(0x1000);
    if (n != 0 || s->pageSegs[0] != VGA_SEG) s->pageSegs[n] = seg;
    return (int16)seg;
}

/* Slot 0x4b: use memory that is already allocated for a page. */
void FAR CDECL gfx_storeBufPtr(uint16 seg, int16 pageIdx) {
    if (pageIdx >= 0 && pageIdx < PAGE_COUNT) gfx_getState()->pageSegs[pageIdx] = seg;
}

/* Slot 0x0c */
void FAR CDECL gfx_initOverlay(void) {
    GfxState FAR *s = gfx_getState();
    s->curPageSeg = s->pageSegs[1];
}

/* Slot 0x0e: select the page to draw on. */
void FAR CDECL gfx_setPageN(uint16 pageNum) {
    GfxState FAR *s = gfx_getState();
    if (s->pageSegs[0] == 0) gfx_setMode13(0);
    s->curPageSeg = s->pageSegs[pageNum];
}

/* Slot 0x38: the same, with SI = page. Returns its segment. */
int16 gfx_getPageSeg_impl(uint16 page) {
    GfxState FAR *s = gfx_getState();
    if (page < PAGE_COUNT) s->curPageSeg = s->pageSegs[page];
    return (int16)s->curPageSeg;
}

/* Slot 0x0d: the same, with AX = page. */
int16 gfx_setPage1_impl(uint16 page) {
    return gfx_getPageSeg_impl(page);
}

/* Slot 0x0f: AX = segment of the page to draw on */
void gfx_setCurPageSeg_impl(uint16 seg) {
    gfx_getState()->curPageSeg = seg;
}

/* Slot 0x10 */
int16 gfx_getCurPageSeg_impl(void) {
    return (int16)gfx_getState()->curPageSeg;
}

/* Slot 0x2d: the number of the page that frames are drawn on. MGRAPHIC fills spans
 * on the page of the current view, but here that is always the page that was last
 * selected. The cockpit pictures of the side views leave that on the screen, so
 * select the display page again; render3DView calls this before it draws. */
int16 FAR CDECL gfx_getDisplayPage(void) {
    GfxState FAR *s = gfx_getState();
    if (s->displayPage < PAGE_COUNT && s->pageSegs[0] == VGA_SEG)
        s->curPageSeg = s->pageSegs[s->displayPage];
    return (int16)s->displayPage;
}

/* Slot 0x2c: show the finished frame. */
void FAR CDECL gfx_dacAnimate(void) {
    GfxState FAR *s = gfx_getState();
    movedata(s->pageSegs[1], 0, s->pageSegs[0], 0, PAGE_SIZE);
    s->displayPage = 1;
}

/* Slot 0x50: end.exe calls this when a screen is finished. */
void FAR CDECL gfx_commitPage(void) {
    GfxState FAR *s = gfx_getState();
    if (s->pageSegs[0] != VGA_SEG && s->pageSegs[0] != 0)
        movedata(s->pageSegs[0], 0, VGA_SEG, 0, PAGE_SIZE);
}

/* Slot 0x3b: ES = segment of the page to clear, which is also selected */
void gfx_clearPage_impl(uint16 seg) {
    gfx_getState()->curPageSeg = seg;
    clearPagePixels(pixelAt(seg, 0, 0));
}

/* Slot 0x2b */
void FAR CDECL gfx_clearVga(void) {
    clearPagePixels(pixelAt(VGA_SEG, 0, 0));
}

/* ===================================================================== */
/* Copying                                                                */
/* ===================================================================== */

/* Slot 0x3a: DI = row, returns its offset in the page */
int16 gfx_getRowOffset_impl(int16 y) {
    return y * PAGE_WIDTH;
}

/* Slots 0x33 and 0x34: DI = offset in the page, BP = row of a picture, BX = its number */
void gfx_fillRow_impl(uint16 rowOffset, uint16 srcBuf, uint16 rowNum) {
    (void)rowNum;
    copyRowPixels((uint8 FAR *)MK_FP(gfx_getState()->curPageSeg, rowOffset), (const uint8 NEAR *)(size_t)srcBuf);
}

/* Slot 0x35: DI = offset. fillRow has already put the row on the page. */
void gfx_copyRow_impl(uint16 rowOffset) {
    (void)rowOffset;
}

/* Slot 0x2a */
void FAR CDECL gfx_copyRect(int16 srcPage, uint16 srcX, uint16 srcY,
                            int16 dstPage, uint16 dstX, uint16 dstY,
                            int16 width, int16 height) {
    GfxState FAR *s = gfx_getState();
    uint16 srcSeg = s->pageSegs[srcPage], dstSeg = s->pageSegs[dstPage];
    uint16 srcOffset = srcY * PAGE_WIDTH + srcX;
    uint16 dstOffset = dstY * PAGE_WIDTH + dstX;

    for (; height > 0; height--) {
        movedata(srcSeg, srcOffset, dstSeg, dstOffset, (uint16)width);
        srcOffset += PAGE_WIDTH;
        dstOffset += PAGE_WIDTH;
    }
}

/* Slot 0x30: copy a whole page, given by segment, to the current one. */
void FAR CDECL gfx_blitToCurrent(int16 pagePtr) {
    movedata((uint16)pagePtr, 0, gfx_getState()->curPageSeg, 0, PAGE_SIZE);
}

/* Slots 0x12 and 0x4a: BP = sprite. Colour 0 is transparent. */
void gfx_blitCore_impl(struct SpriteParams *sprite) {
    if (!sprite || sprite->page < 0 || sprite->page >= PAGE_COUNT) return;
    copyOpaquePixels(pixelAt(gfx_getState()->pageSegs[sprite->page], sprite->dstX, sprite->dstY),
                     pixelAt((uint16)sprite->bufPtr, sprite->srcX, sprite->srcY),
                     sprite->width, sprite->height);
}

/* Slots 0x11, 0x47 and 0x49 */
int16 FAR CDECL gfx_blitSprite(struct SpriteParams *sprite) {
    gfx_blitCore_impl(sprite);
    return 0;
}

/* Slot 0x29: replace a colour within a rectangle. */
void FAR CDECL gfx_switchColor(struct PageDesc *pageDesc, int16 x1, int16 y1,
                               int16 x2, int16 y2, int16 oldColor, int16 newColor) {
    uint8 FAR *pixel = pixelAt(gfx_getState()->pageSegs[pageDesc->page], x1, y1);
    int16 width = x2 - x1 + 1;
    int16 col;

    for (; y1 <= y2; y1++) {
        for (col = width; col > 0; col--) {
            if (*pixel == (uint8)oldColor) *pixel = (uint8)newColor;
            pixel++;
        }
        pixel += PAGE_WIDTH - width;
    }
}

/* ===================================================================== */
/* Lines and filled shapes                                                */
/* ===================================================================== */

/* Slot 0x21 */
void FAR CDECL gfx_setColor(int16 color) {
    gfx_getState()->fillColor = (uint8)color;
}

/* Slot 0x20: AH = colour */
void gfx_setFillColor_impl(uint16 color) {
    gfx_getState()->fillColor = (uint8)color;
}

/* Slots 0x1a and, with it in AX, 0x1b: the offset in the page of the window that lines and spans are relative to. */
void FAR CDECL gfx_setBlitOffset(int16 offset) {
    gfx_getState()->blitOffset = (uint16)offset;
}

/* Slots 0x18 and 0x19 */
void FAR CDECL gfx_setBlitOffset2(void) {
    gfx_getState()->blitOffset = 0;
}

/* Slot 0x1e */
int16 FAR CDECL gfx_getBlitOffset(void) {
    return (int16)gfx_getState()->blitOffset;
}

/* Slot 0x3e: the offset of a pixel, for gfx_setBlitOffset. The column comes first. */
int16 FAR CDECL gfx_calcRowAddr(int16 col, int16 row) {
    return row * PAGE_WIDTH + col;
}

/* Slots 0x25 and 0x28: BX = leftmost X of each row, AX = first row, CX = last row */
void gfx_dirtyRectFill_impl(uint16 minBufOff, uint16 yMin, uint16 yMax) {
    GfxState FAR *s = gfx_getState();
    const DirtyRectBuf NEAR *spans = (const DirtyRectBuf NEAR *)(size_t)minBufOff;
    int16 firstRow = (int16)yMin, lastRow = (int16)yMax;

    if (firstRow < 0) return;
    if (lastRow >= PAGE_HEIGHT) lastRow = PAGE_HEIGHT - 1;
    fillSpans((uint8 FAR *)MK_FP(s->curPageSeg, (uint16)(s->blitOffset + firstRow * PAGE_WIDTH)),
              &spans->minX[firstRow], &spans->maxX[firstRow], lastRow - firstRow + 1, s->fillColor);
}

#define OUT_LEFT 1
#define OUT_RIGHT 2
#define OUT_TOP 4
#define OUT_BOTTOM 8

static int16 pageOutcode(int16 x, int16 y) {
    int16 outcode = 0;
    if (x < 0)
        outcode = OUT_LEFT;
    else if (x >= PAGE_WIDTH)
        outcode = OUT_RIGHT;
    if (y < 0)
        outcode |= OUT_TOP;
    else if (y >= PAGE_HEIGHT)
        outcode |= OUT_BOTTOM;
    return outcode;
}

struct Line {
    int16 x1, y1, x2, y2;
};

/* Clip a line to the page. Returns 0 if it is outside. */
static int16 clipLineToPage(struct Line *line) {
    int16 out1 = pageOutcode(line->x1, line->y1);
    int16 out2 = pageOutcode(line->x2, line->y2);
    int16 outcode, x, y;
    int32 deltaX, deltaY;

    while (out1 | out2) {
        if (out1 & out2) return 0;
        deltaX = (int32)line->x2 - line->x1;
        deltaY = (int32)line->y2 - line->y1;
        outcode = out1 ? out1 : out2;
        if (outcode & (OUT_TOP | OUT_BOTTOM)) {
            y = (outcode & OUT_TOP) ? 0 : PAGE_HEIGHT - 1;
            x = line->x1 + (int16)(deltaX * (y - line->y1) / deltaY);
        } else {
            x = (outcode & OUT_LEFT) ? 0 : PAGE_WIDTH - 1;
            y = line->y1 + (int16)(deltaY * (x - line->x1) / deltaX);
        }
        if (out1) {
            line->x1 = x;
            line->y1 = y;
            out1 = pageOutcode(x, y);
        } else {
            line->x2 = x;
            line->y2 = y;
            out2 = pageOutcode(x, y);
        }
    }
    return 1;
}

/* Slot 0x1f: AX, BX = one end, CX, DX = the other */
/* MGRAPHIC doesn't clip: it lets lines that leave the page wrap around.        */
void gfx_drawLine_impl(uint16 x1, uint16 y1, uint16 x2, uint16 y2) {
    GfxState FAR *s = gfx_getState();
    uint8 FAR *pixel;
    register int16 error, count;
    int16 deltaX, deltaY, rowStep = PAGE_WIDTH;
    uint8 color = s->fillColor;
    struct Line line;

    line.x1 = s->blitOffset % PAGE_WIDTH;
    line.y1 = s->blitOffset / PAGE_WIDTH;
    line.x2 = line.x1 + x2;
    line.y2 = line.y1 + y2;
    line.x1 += x1;
    line.y1 += y1;
    if (!clipLineToPage(&line)) return;

    /* Bresenham, always from left to right */
    deltaX = line.x2 - line.x1;
    deltaY = line.y2 - line.y1;
    if (deltaX < 0) {
        pixel = pixelAt(s->curPageSeg, line.x2, line.y2);
        deltaX = -deltaX;
        deltaY = -deltaY;
    } else {
        pixel = pixelAt(s->curPageSeg, line.x1, line.y1);
    }
    if (deltaY < 0) {
        deltaY = -deltaY;
        rowStep = -PAGE_WIDTH;
    }
    if (deltaX >= deltaY) {
        error = -((deltaX + 1) >> 1);
        for (count = deltaX; count >= 0; count--) {
            *pixel++ = color;
            error += deltaY;
            if (error >= 0) {
                error -= deltaX;
                pixel += rowStep;
            }
        }
    } else {
        error = -((deltaY + 1) >> 1);
        for (count = deltaY; count >= 0; count--) {
            *pixel = color;
            pixel += rowStep;
            error += deltaX;
            if (error >= 0) {
                error -= deltaY;
                pixel++;
            }
        }
    }
}

/* First and last row, and column, of the scales next to the HUD tapes: left and
 * right, for the full and for the small HUD. */
struct TapeScale {
    uint16 column, firstRow, lastRow;
};
static const struct TapeScale tapeScales[4] = {
    {71, 26, 86}, {248, 26, 86}, {120, 68, 98}, {200, 68, 98}};

/* Slot 0x0b: draw the ticks of a scale, 2 rows apart and upwards. Every 5th is 2
 * pixels wide and every 10th 3. BX = row to start from, which may be below the
 * scale, DL = first label of the tape, CL = whether the HUD is small, SI = 0 for
 * the left scale and 2 for the right one */
void gfx_complexRender_impl(int16 startRow, int16 firstLabel, int16 smallHud, int16 side) {
    GfxState FAR *s = gfx_getState();
    const struct TapeScale FAR *scale = F15_DATA(struct TapeScale, s, tapeScales);
    uint8 FAR *pixel;
    uint16 row = startRow - 1;
    uint16 firstRow, skipped, tick = 0;
    int16 outward = side ? 1 : -1;

    smallHud &= 0xff;
    if (side) scale++;
    if (smallHud) {
        scale += 2;
        row++;
    }
    if ((int8)firstLabel >= 1) row += 20;

    if (row > scale->lastRow) {
        skipped = row - scale->lastRow;
        skipped = (skipped >> 1) + (skipped & 1);
        row -= skipped * 2;
        tick = skipped % 10;
    }
    firstRow = scale->firstRow;
    pixel = pixelAt(s->curPageSeg, scale->column, row);
    for (; row >= firstRow; row -= 2) {
        pixel[0] = 15;
        if (tick == 0 || tick == 5) pixel[outward] = 15;
        if (tick == 0 && !smallHud) pixel[outward * 2] = 15;
        if (++tick == 10) tick = 0;
        pixel -= PAGE_WIDTH * 2;
    }
}

/* ===================================================================== */
/* Text                                                                   */
/* ===================================================================== */

/* Advance width of the characters from 0x20 on. */
static const uint8 font0_widths[96] = {
    4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4,
    4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4,
    4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4};
static const uint8 font1_widths[96] = {
    5, 2, 4, 7, 6, 8, 8, 2, 3, 3, 6, 6, 3, 4, 2, 8, 8, 3, 6, 6, 7, 6, 6, 6, 6, 6, 2, 3, 5, 5, 5, 6,
    8, 8, 6, 7, 8, 6, 6, 8, 8, 2, 6, 6, 6, 8, 8, 8, 6, 8, 6, 6, 6, 6, 6, 8, 8, 8, 8, 4, 8, 4, 6, 8,
    2, 6, 6, 5, 6, 6, 4, 6, 6, 2, 3, 6, 2, 8, 6, 6, 6, 6, 5, 6, 4, 6, 6, 8, 6, 6, 6, 4, 2, 4, 5, 8};
static const uint8 font3_widths[96] = {
    3, 2, 4, 5, 4, 5, 5, 2, 3, 3, 6, 4, 3, 4, 2, 4, 5, 3, 5, 5, 5, 5, 5, 5, 5, 5, 2, 3, 4, 4, 4, 5,
    5, 5, 5, 5, 5, 5, 5, 5, 5, 2, 5, 5, 5, 6, 5, 5, 5, 5, 5, 5, 4, 5, 6, 6, 6, 6, 6, 3, 6, 3, 4, 5,
    2, 4, 4, 4, 4, 4, 3, 4, 4, 2, 3, 4, 2, 6, 4, 4, 4, 4, 4, 4, 4, 4, 4, 6, 4, 4, 4, 4, 2, 3, 3, 5};
static const uint8 font4_widths[96] = {
    4, 2, 4, 6, 4, 7, 6, 2, 3, 4, 4, 4, 3, 5, 2, 7, 5, 3, 5, 5, 6, 5, 5, 5, 5, 5, 2, 3, 4, 5, 4, 5,
    7, 6, 5, 6, 6, 5, 5, 7, 7, 2, 5, 5, 5, 6, 6, 7, 5, 7, 5, 5, 4, 5, 6, 8, 7, 8, 7, 3, 7, 3, 6, 6,
    2, 5, 5, 4, 5, 5, 3, 5, 5, 2, 3, 5, 2, 8, 5, 5, 5, 5, 5, 5, 4, 5, 6, 8, 5, 5, 5, 4, 2, 4, 5, 7};
static const uint8 font5_widths[96] = {
    3, 2, 4, 5, 4, 5, 5, 2, 3, 3, 6, 4, 3, 4, 2, 4, 5, 3, 5, 5, 5, 5, 5, 5, 5, 5, 2, 3, 4, 4, 4, 5,
    5, 5, 5, 5, 5, 5, 5, 5, 5, 2, 5, 5, 5, 6, 5, 5, 5, 5, 5, 5, 4, 5, 6, 6, 6, 6, 6, 3, 6, 3, 4, 5,
    2, 4, 4, 4, 4, 4, 3, 4, 4, 2, 3, 4, 2, 6, 4, 4, 4, 4, 4, 4, 4, 4, 4, 6, 4, 4, 4, 4, 2, 3, 3, 5};

/* Each row of a glyph is a byte, the leftmost pixel in the highest bit. */
struct Font {
    const uint8 *widths;
    const uint8 *bitmaps;
    int16 height;
};
static const struct Font fonts[8] = {
    {font0_widths, (const uint8 *)font0_bitmaps, 5}, /* the HUD */
    {font1_widths, (const uint8 *)font1_bitmaps, 8},
    {NULL, NULL, 0},
    {font3_widths, (const uint8 *)font3_bitmaps, 6},
    {font4_widths, (const uint8 *)font4_bitmaps, 7},
    {font5_widths, (const uint8 *)font5_bitmaps, 6},
    {NULL, NULL, 0},
    {NULL, NULL, 0}};
#define NO_GLYPH_WIDTH 8

/* Slot 0x2f: the width of a character. */
int16 FAR CDECL gfx_charWidth(uint16 ch, uint16 fontIdx) {
    GfxState FAR *s = gfx_getState();
    const struct Font FAR *font = F15_DATA(struct Font, s, fonts) + fontIdx;
    if (fontIdx >= 8) return NO_GLYPH_WIDTH;
    if (ch >= TEXT_COLOR_CODE) return 0; /* changes the colour */
    if (ch < 0x20 || !font->widths) return NO_GLYPH_WIDTH;
    return F15_DATA(uint8, s, font->widths)[ch - 0x20];
}

/* Slots 0x01 to 0x04 and 0x06: BP = text descriptor, BX = string. */
/* The bounds to clip to can be in either order. textMode isn't supported, the game only */
/* uses the values that are transparent on VGA.                                          */
/* clipFlags: 1 = clip to the window in X, 2 = in Y                */
void gfx_drawStringClipped_impl(struct PageDesc *text, const char *string, int16 clipFlags) {
    GfxState FAR *s = gfx_getState();
    const struct Font FAR *font;
    const uint8 FAR *widths;
    const uint8 FAR *glyph;
    uint8 FAR *rowPixels;
    uint8 FAR *pixel;
    int16 left = 0, right = PAGE_WIDTH - 1, top = 0, bottom = PAGE_HEIGHT - 1;
    int16 x, row, firstRow, rowCount, length, ch;
    uint8 color, bits, visibleColumns;

    if (!text || !string) return;
    if (clipFlags & 1) {
        left = text->clipLeft;
        right = text->clipRight;
        if (left > right) {
            left = right;
            right = text->clipLeft;
        }
        if (left < 0) left = 0;
        right--;
        if (right >= PAGE_WIDTH) right = PAGE_WIDTH - 1;
    }
    if (clipFlags & 2) {
        top = text->clipTop;
        bottom = text->clipBottom;
        if (top > bottom) {
            top = bottom;
            bottom = text->clipTop;
        }
        if (top < 0) top = 0;
        if (bottom >= PAGE_HEIGHT) bottom = PAGE_HEIGHT - 1;
    }

    font = F15_DATA(struct Font, s, fonts) + (text->font & 7);
    widths = F15_DATA(uint8, s, font->widths);
    color = (uint8)text->color;
    x = text->x;

    /* the rows of the glyphs that are visible */
    firstRow = top - text->y;
    if (firstRow < 0) firstRow = 0;
    rowCount = bottom - text->y + 1;
    if (rowCount > font->height) rowCount = font->height;
    rowCount -= firstRow;
    rowPixels = pixelAt(s->pageSegs[text->page], 0, text->y + firstRow);

    for (length = 0; length < 256 && (ch = (uint8)*string) != 0; length++, string++) {
        if (ch & TEXT_COLOR_CODE) {
            color = ch & ~TEXT_COLOR_CODE;
            continue;
        }
        if (x > right) break;
        if (ch < 0x20 || !font->widths) {
            x += NO_GLYPH_WIDTH;
            continue;
        }
        ch -= 0x20;
        if (x > left - 8) {
            visibleColumns = 0xff;
            if (x < left) visibleColumns >>= left - x;
            if (x > right - 7) visibleColumns &= 0xff << (x - (right - 7));
            glyph = F15_DATA(uint8, s, font->bitmaps) + ch * font->height + firstRow;
            pixel = rowPixels + x;
            for (row = rowCount; row > 0; row--) {
                uint8 FAR *dst = pixel;
                for (bits = *glyph++ & visibleColumns; bits != 0; bits <<= 1) {
                    if (bits & 0x80) *dst = color;
                    dst++;
                }
                pixel += PAGE_WIDTH;
            }
        }
        x += widths[ch];
    }

    /* the next string continues from here */
    text->x = x;
    text->color = color;
}

/* Slot 0x05 */
void FAR CDECL gfx_drawString(struct PageDesc *text, const char *string) {
    gfx_drawStringClipped_impl(text, string, 0);
}

/* ===================================================================== */
/* Constants and settings                                                 */
/* ===================================================================== */

/* Slot 0x17 */
int16 FAR CDECL gfx_getBufSize(void) { return (int16)PAGE_SIZE; }

/* Slot 0x3f: MCGA */
int16 FAR CDECL gfx_getModecode(void) { return 3; }

/* Slot 0x1c: gfx_calcRowAddr(128, 68) */
int16 FAR CDECL gfx_getPresetOffset1(void) { return 0x5580; }

/* Slot 0x1d: gfx_calcRowAddr(80, 20) */
int16 FAR CDECL gfx_getPresetOffset2(void) { return 0x1950; }

/* Slot 0x31 */
int16 FAR CDECL gfx_getAuxBufSize(void) { return 0x1950; }

/* Slot 0x32: MGRAPHIC returns the size of the largest free block of memory. */
int16 FAR CDECL gfx_getFreeMem(void) { return 0; }

/* Slots 0x40 and 0x41 write to the vector of an interrupt that isn't used. */
void FAR CDECL gfx_setOvlVal1(int16 val) { *(int16 FAR *)MK_FP(0, 0xCC) = val; }
void FAR CDECL gfx_setOvlVal2(int16 val) { *(int16 FAR *)MK_FP(0, 0xCE) = val; }

/* Slots 0x4c and 0x42 */
int16 FAR CDECL gfx_getModeFlag(void) { return gfx_getState()->modeFlag; }
int16 FAR CDECL gfx_getModeFlag2(void) { return gfx_getState()->modeFlag; }

/* Slot 0x43 */
int16 FAR CDECL gfx_getConst1(void) { return 1; }

/* Slots 0x4e and 0x4d */
int16 FAR CDECL gfx_getVal(uint16 val) { return (int16)val; }
int16 FAR CDECL gfx_getVal2(uint16 val) { return (int16)val; }

/* ===================================================================== */
/* The overlay                                                            */
/* ===================================================================== */

#define GFX_SLOT_COUNT 0x54

/* A slot that does nothing. */
int16 FAR CDECL ovl_nop(void) { return 0; }

/* The slots that aren't set here do nothing in MGRAPHIC either, or are not used by
 * the game. They are filled in at run time, as the compiler doesn't allow casts in
 * initializers. */
static GfxSlotFn gfxSlotTable[GFX_SLOT_COUNT];

static void fillSlotTable(void) {
    int16 i;
    for (i = 0; i < GFX_SLOT_COUNT; i++)
        gfxSlotTable[i] = (GfxSlotFn)ovl_nop;
    gfxSlotTable[0x00] = (GfxSlotFn)gfx_allocPage;
    gfxSlotTable[0x01] = (GfxSlotFn)gfx_fillDirty;
    gfxSlotTable[0x02] = (GfxSlotFn)gfx_blitTransparent;
    gfxSlotTable[0x03] = (GfxSlotFn)gfx_blitVariant;
    gfxSlotTable[0x04] = (GfxSlotFn)gfx_copyBlock;
    gfxSlotTable[0x05] = (GfxSlotFn)gfx_drawString;
    gfxSlotTable[0x06] = (GfxSlotFn)gfx_drawStringUnclipped;
    gfxSlotTable[0x0b] = (GfxSlotFn)gfx_complexRender;
    gfxSlotTable[0x0c] = (GfxSlotFn)gfx_initOverlay;
    gfxSlotTable[0x0d] = (GfxSlotFn)gfx_setPage1;
    gfxSlotTable[0x0e] = (GfxSlotFn)gfx_setPageN;
    gfxSlotTable[0x0f] = (GfxSlotFn)gfx_setCurPageSeg;
    gfxSlotTable[0x10] = (GfxSlotFn)gfx_getCurPageSeg;
    gfxSlotTable[0x11] = (GfxSlotFn)gfx_blitSprite;
    gfxSlotTable[0x12] = (GfxSlotFn)gfx_blitCore;
    gfxSlotTable[0x17] = (GfxSlotFn)gfx_getBufSize;
    gfxSlotTable[0x18] = (GfxSlotFn)gfx_setBlitOffset2;
    gfxSlotTable[0x19] = (GfxSlotFn)gfx_setBlitOffset2;
    gfxSlotTable[0x1a] = (GfxSlotFn)gfx_setBlitOffset;
    gfxSlotTable[0x1b] = (GfxSlotFn)gfx_setBlitOffsetReg;
    gfxSlotTable[0x1c] = (GfxSlotFn)gfx_getPresetOffset1;
    gfxSlotTable[0x1d] = (GfxSlotFn)gfx_getPresetOffset2;
    gfxSlotTable[0x1e] = (GfxSlotFn)gfx_getBlitOffset;
    gfxSlotTable[0x1f] = (GfxSlotFn)gfx_drawLine;
    gfxSlotTable[0x20] = (GfxSlotFn)gfx_setDrawColor;
    gfxSlotTable[0x21] = (GfxSlotFn)gfx_setColor;
    gfxSlotTable[0x25] = (GfxSlotFn)gfx_dirtyRect2;
    gfxSlotTable[0x28] = (GfxSlotFn)gfx_dirtyRect2;
    gfxSlotTable[0x29] = (GfxSlotFn)gfx_switchColor;
    gfxSlotTable[0x2a] = (GfxSlotFn)gfx_copyRect;
    gfxSlotTable[0x2b] = (GfxSlotFn)gfx_clearVga;
    gfxSlotTable[0x2c] = (GfxSlotFn)gfx_dacAnimate;
    gfxSlotTable[0x2d] = (GfxSlotFn)gfx_getDisplayPage;
    gfxSlotTable[0x2e] = (GfxSlotFn)gfx_dacCycle;
    gfxSlotTable[0x2f] = (GfxSlotFn)gfx_charWidth;
    gfxSlotTable[0x30] = (GfxSlotFn)gfx_blitToCurrent;
    gfxSlotTable[0x31] = (GfxSlotFn)gfx_getAuxBufSize;
    gfxSlotTable[0x32] = (GfxSlotFn)gfx_getFreeMem;
    gfxSlotTable[0x33] = (GfxSlotFn)gfx_fillRow;
    gfxSlotTable[0x34] = (GfxSlotFn)gfx_fillRow;
    gfxSlotTable[0x35] = (GfxSlotFn)gfx_copyRow;
    gfxSlotTable[0x38] = (GfxSlotFn)gfx_getPageSeg;
    gfxSlotTable[0x3a] = (GfxSlotFn)gfx_getRowOffset;
    gfxSlotTable[0x3b] = (GfxSlotFn)gfx_clearPage;
    gfxSlotTable[0x3c] = (GfxSlotFn)gfx_setMode13;
    gfxSlotTable[0x3e] = (GfxSlotFn)gfx_calcRowAddr;
    gfxSlotTable[0x3f] = (GfxSlotFn)gfx_getModecode;
    gfxSlotTable[0x40] = (GfxSlotFn)gfx_setOvlVal1;
    gfxSlotTable[0x41] = (GfxSlotFn)gfx_setOvlVal2;
    gfxSlotTable[0x42] = (GfxSlotFn)gfx_getModeFlag2;
    gfxSlotTable[0x43] = (GfxSlotFn)gfx_getConst1;
    gfxSlotTable[0x44] = (GfxSlotFn)gfx_setDac;
    gfxSlotTable[0x45] = (GfxSlotFn)gfx_waitRetrace;
    gfxSlotTable[0x46] = (GfxSlotFn)gfx_flipPage;
    gfxSlotTable[0x47] = (GfxSlotFn)gfx_blitSprite;
    gfxSlotTable[0x49] = (GfxSlotFn)gfx_blitSprite;
    gfxSlotTable[0x4a] = (GfxSlotFn)gfx_blitCore;
    gfxSlotTable[0x4b] = (GfxSlotFn)gfx_storeBufPtr;
    gfxSlotTable[0x4c] = (GfxSlotFn)gfx_getModeFlag;
    gfxSlotTable[0x4d] = (GfxSlotFn)gfx_getVal2;
    gfxSlotTable[0x4e] = (GfxSlotFn)gfx_getVal;
    gfxSlotTable[0x4f] = (GfxSlotFn)gfx_setDacAnimCount;
    gfxSlotTable[0x50] = (GfxSlotFn)gfx_commitPage;
}

/* ---- Build the virtual overlay block ---- */
/* OvlHeader-compatible block so setupOverlaySlots (ovlload.asm) can patch
 * start/end slot stubs to far-jump into f15.exe's gfx functions. */
void gfx_buildVirtualOverlay(uint16 ovlSeg) {
    uint16 codeSeg;
    int16 i;
    uint16 FAR *base;
    GfxState FAR *s;

    /* Populate slot table */
    fillSlotTable();

    /* Get f15.exe's code segment via a far pointer to a FAR-declared gfx function.
     * In small model, FAR functions still reside in the one code segment (CS),
     * so FP_SEG of any FAR function pointer gives CS. */
    {
        typedef int16(FAR * FarFn)(void);
        FarFn fp = (FarFn)gfx_allocPage;
        codeSeg = FP_SEG(fp);
    }

    /* Zero the entire 80-paragraph (1280-byte) block */
    base = (uint16 FAR *)MK_FP(ovlSeg, 0);
    for (i = 0; i < 640; i++)
        base[i] = 0;

    /* OvlHeader fields read by setupOverlaySlots (ovlload.asm) */
    *(uint16 FAR *)MK_FP(ovlSeg, 0x18) = codeSeg;        /* OVL_HDR_CODESEG  */
    *(uint16 FAR *)MK_FP(ovlSeg, 0x1C) = 0;              /* OVL_HDR_FIRSTIDX */
    *(uint16 FAR *)MK_FP(ovlSeg, 0x22) = GFX_SLOT_COUNT; /* OVL_HDR_SLOTCOUNT */

    /* Slot offset table at 0x24 (immediately after slotCount@0x22): one uint16
     * per slot. This is where the ASM setupOverlaySlots (ovlload.asm reads
     * `mov si,24h`) expects it — NOT 0x244. */
    for (i = 0; i < GFX_SLOT_COUNT; i++)
        *(uint16 FAR *)MK_FP(ovlSeg, 0x24 + i * 2) = PTR_OFF(gfxSlotTable[i]);

    /* Initialize GfxState defaults */
    s = (GfxState FAR *)MK_FP(ovlSeg, GFX_STATE_OFFSET);
    s->modeFlag = 1;
    s->displayPage = 1;
    s->dacPhase = 0x4d2;
    for (i = 0; i < 16; i++) {
        s->pageSegs[i] = 0;
    }
    /* This runs in f15.exe, so DS is that of f15.exe. FP_SEG needs an lvalue. */
    {
        void FAR *anchorFp = (void FAR *)fonts;
        s->f15DataSeg = FP_SEG(anchorFp);
    }
}

/* ===================================================================
 * Stub MISC and SOUND overlays — provided by f15.exe itself so the
 * pure-DOS build does not depend on the original MISC.EXE / NSOUND.EXE.
 *
 *   - Sound is intentionally absent under DOS (roadmap: real audio only
 *     on non-DOS targets), so every audio slot is a no-op.
 *   - Misc is a placeholder: keyboard/joystick report "nothing pending"
 *     so the splash auto-advances. Its real behaviour must be replicated
 *     for a functional game.
 *
 * These reuse the same OvlHeader-compatible layout as the gfx overlay
 * (codeSeg@0x18, firstIdx@0x1C, slotCount@0x22, offsets@0x24), so the
 * child's ASM setupOverlaySlots patches them just like the real overlays.
 * =================================================================== */

/* Misc/input slots (0x5a-0x5f), reimplemented faithfully from MISC.EXE so the
 * pure-DOS build has working keyboard input without loading MISC.EXE.
 *
 * Original MISC.EXE disassembly:
 *   0x5a keybuf: mov ah,1; int 16h; jz empty; sub ax,ax; retf  (0 = key avail)
 *                empty: sub ax,ax; not ax; retf                (0xFFFF = empty)
 *   0x5b getkey: sub ah,ah; int 16h; retf  (raw BIOS AX: AH=scan, AL=ascii;
 *                callers in readMenuInput mask &0xff when AL!=0)
 *   0x5e clearKeyFlags: zero the low nibble of BDA 0040:0417 (shift state) */

/* Slot 0x5a: 0 if a key is waiting, 0xFFFF if the buffer is empty. INT 16h
 * AH=01h sets ZF when empty, which C can't see, so test the BIOS keyboard buffer head/tail (0040:001A / 0040:001C), which is exactly
 * what AH=01h inspects (equal => empty). */
int16 FAR CDECL miscStub_keybuf(void) {
    uint16 FAR *head = (uint16 FAR *)MK_FP(0x40, 0x1a);
    uint16 FAR *tail = (uint16 FAR *)MK_FP(0x40, 0x1c);
    return (*head == *tail) ? (int16)0xFFFF : 0;
}

/* Slot 0x5b: return the raw BIOS keystroke (AH=scancode, AL=ascii). Blocks
 * until a key is available, matching the original. */
int16 FAR CDECL miscStub_getkey(void) {
    return biosReadKey();
}

int16 FAR CDECL miscStub_readJoy(void) { return 0; }

/* Slot 0x5e: clear the active-modifier low nibble of the BDA shift-flags byte. */
int16 FAR CDECL miscStub_clearKeyFlags(void) {
    uint8 FAR *flags = (uint8 FAR *)MK_FP(0x40, 0x17);
    *flags &= 0xf0;
    return 0;
}

/* Write an OvlHeader-compatible stub overlay covering `count` slots starting
 * at `firstIdx`, pointing each at the corresponding fn (an f15.exe offset). */
static void buildStubOverlay(uint16 ovlSeg, uint16 firstIdx, uint16 count,
                             const GfxSlotFn *fns) {
    uint16 codeSeg;
    uint16 i;
    uint16 FAR *base;
    {
        typedef int16(FAR * FarFn)(void);
        FarFn fp = (FarFn)ovl_nop;
        codeSeg = FP_SEG(fp);
    }
    /* zero the header region (0x00..0x23) plus the offset table */
    base = (uint16 FAR *)MK_FP(ovlSeg, 0);
    for (i = 0; i < (uint16)(0x12 + count); i++)
        base[i] = 0;
    *(uint16 FAR *)MK_FP(ovlSeg, 0x18) = codeSeg;
    *(uint16 FAR *)MK_FP(ovlSeg, 0x1C) = firstIdx;
    *(uint16 FAR *)MK_FP(ovlSeg, 0x22) = count;
    for (i = 0; i < count; i++)
        *(uint16 FAR *)MK_FP(ovlSeg, 0x24 + i * 2) = PTR_OFF(fns[i]);
}

void gfx_buildMiscOverlay(uint16 ovlSeg) {
    GfxSlotFn fns[6];
    fns[0] = (GfxSlotFn)miscStub_keybuf;        /* 0x5a */
    fns[1] = (GfxSlotFn)miscStub_getkey;        /* 0x5b */
    fns[2] = (GfxSlotFn)ovl_nop;                /* 0x5c */
    fns[3] = (GfxSlotFn)miscStub_readJoy;       /* 0x5d */
    fns[4] = (GfxSlotFn)miscStub_clearKeyFlags; /* 0x5e */
    fns[5] = (GfxSlotFn)ovl_nop;                /* 0x5f */
    buildStubOverlay(ovlSeg, 0x5a, 6, fns);
}

void gfx_buildSoundOverlay(uint16 ovlSeg) {
    GfxSlotFn fns[10]; /* slots 0x64-0x6d, all no-op (no sound) */
    int16 i;
    for (i = 0; i < 10; i++)
        fns[i] = (GfxSlotFn)ovl_nop;
    buildStubOverlay(ovlSeg, 0x64, 10, fns);
}
