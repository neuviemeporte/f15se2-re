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

/* drawClipLine - draw a line.
 * The original does Cohen-Sutherland clipping on the lineX1..lineY2 globals,
 * then passes the (clipped) endpoints to slot 0x1f in registers. The C slot
 * takes them by value, so marshal the globals here. (No clipping yet; the menu
 * lines are already on-screen.) */
void drawClipLine(void) {
    gfx_drawLine((uint16)lineX1, (uint16)lineY1, (uint16)lineX2, (uint16)lineY2);
}

/* clearRect - clear a rectangular region */
/* Parameters: pageDesc, x1, y1, x2, y2 (absolute coordinates) */
/* NOTE: The original clearRect uses the dirty rect system and operates on
 * curPageSeg. We use the page index from the page descriptor to look up
 * the correct segment directly, matching gfx_switchColor's approach. */
void clearRect(struct PageDesc *pageDesc, int16 x1, int16 y1, int16 x2, int16 y2) {
    uint8 color;
    uint16 pageSeg;
    uint8 FAR *page;
    int16 row, col;

    color = (uint8)pageDesc->bgColor;
    gfx_setPageN(pageDesc->page);
    /* slot 0x10 (getCurPageSeg2) is the no-arg getter; slot 0x0f is a setter. */
    pageSeg = (uint16)gfx_getCurPageSeg();
    page = (uint8 FAR *)MK_FP(pageSeg, 0);
    if (x2 > SCREEN_MAXX) x2 = SCREEN_MAXX;
    if (y2 > SCREEN_MAXY) y2 = SCREEN_MAXY;
    for (row = y1; row <= y2; row++) {
        uint16 off = (uint16)(row * 320) + (uint16)x1;
        for (col = x1; col <= x2; col++) {
            page[off++] = color;
        }
    }
}
