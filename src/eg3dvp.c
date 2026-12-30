/* eg3dvp.c - the size and centre of the 3D viewport, and the culling margins that go with it */
#include "eg3dvp.h"
#include "egdata.h"
#include "slot.h"
#include "const.h"

int16 cullPaddingTableX[16] = {2, 44, 172, 344, 685, 1368, 2736, 5472,
                               2, 30, 117, 233, 465, 929, 1857, 3714};
int16 cullPaddingTableY[32] = {3, 50, 197, 394, 786, 1570, 3139, 6278,
                               2, 26, 101, 202, 403, 805, 1609, 3217,
                               4, 83, 325, 650, 1297, 2590, 5179, 10358,
                               2, 31, 120, 240, 478, 955, 1910, 3820};

void setupViewport(const struct PageDesc *page) {
    int16 viewHeight, viewWidth;
    viewWidth = page->clipRight - page->clipLeft + 1;
    viewHeight = page->clipBottom - page->clipTop + 1;
    viewCenterX = ((viewWidth + 1) >> 1) - 1;
    viewCenterY = ((viewHeight + 1) >> 1) - 1;
    if (page->clipTop == 0) {
        viewCenterY = page->clipBottom == SCREEN_MAXY ? 100 : 56;
    }
    gfx_setOvlVal2(viewWidth - 1);
    gfx_setBlitOffset(gfx_calcRowAddr(page->clipLeft, page->clipTop));
    clipMaxX = viewWidth - 1;
    clipMaxY = viewHeight - 1;
    curPaddingX = cullPaddingTableX;
    curPaddingY = cullPaddingTableY;
    if (halfScaleRender != 0) {
        curPaddingX += 8;
        curPaddingY += 8;
    }
    if ((char)cockpitVisible != 0) {
        curPaddingY += 16;
    }
}
