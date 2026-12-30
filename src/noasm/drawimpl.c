/*
 * drawimpl.c - C implementations of shared graphics helper routines
 *              from draw2d.asm (NO_ASM build only)
 */

#include "const.h"
#include "inttype.h"
#include "pointers.h"
#include "slot.h"
#include <dos.h>

/* Line drawing variables */
extern int16 lineX1, lineY1, lineX2, lineY2;

extern void FAR CDECL gfx_setCurPageSegReg(uint16 seg); /* egregsh.asm */

/* drawClipLine - draw a line.
 * The original does Cohen-Sutherland clipping on the lineX1..lineY2 globals,
 * then passes the (clipped) endpoints to slot 0x1f in registers. The C slot
 * takes them by value, so marshal the globals here. This doesn't clip: the lines
 * in the menus and on the map of the debriefing are always inside the window. */
void drawClipLine(void) {
    gfx_drawLine((uint16)lineX1, (uint16)lineY1, (uint16)lineX2, (uint16)lineY2);
}

/* The segment of a page. There is no slot for that which C can call, so this selects it for a moment. */
uint16 pageSegment(int16 page) {
    int16 current = gfx_getCurPageSeg();
    uint16 segment;

    gfx_setPageN(page);
    segment = (uint16)gfx_getCurPageSeg();
    gfx_setCurPageSegReg(current);
    return segment;
}

/* Fill a rectangle with bgColor. The original does this with gfx_dirtyRect2(). */
void clearRect(struct PageDesc *pageDesc, int16 x1, int16 y1, int16 x2, int16 y2) {
    uint8 color;
    uint8 FAR *page;
    int16 row, col;

    color = (uint8)pageDesc->bgColor;
    page = (uint8 FAR *)MK_FP(pageSegment(pageDesc->page), 0);
    if (x2 > SCREEN_MAXX) x2 = SCREEN_MAXX;
    if (y2 > SCREEN_MAXY) y2 = SCREEN_MAXY;
    for (row = y1; row <= y2; row++) {
        uint16 off = (uint16)(row * 320) + (uint16)x1;
        for (col = x1; col <= x2; col++) {
            page[off++] = color;
        }
    }
}
