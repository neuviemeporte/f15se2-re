/*
 * gfx_blit.c - the pixel loops of the C gfx driver (gfx_impl.c).
 *
 * Built for the compact memory model (/AC): there memset and memcpy take far
 * pointers, and as intrinsics they compile to `rep stosb` and `rep movsw`.
 * The data segment is that of the calling program, so nothing here may use
 * static data.
 */
#include "gfx_blit.h"
#include <memory.h>
#if defined(MSDOS)
#pragma intrinsic(memset, memcpy)
#endif

void clearPagePixels(uint8 FAR *page) {
    memset(page, 0, PAGE_SIZE);
}

void copyRowPixels(uint8 FAR *dst, const uint8 NEAR *src) {
    memcpy(dst, src, PAGE_WIDTH);
}

void fillSpans(uint8 FAR *row, const uint16 NEAR *minX, const uint16 NEAR *maxX, int16 rows, uint8 color) {
    register uint16 left, right;

    for (; rows > 0; rows--, row += PAGE_WIDTH) {
        left = *minX++;
        right = *maxX++;
        /* an untouched row has 0xffff to 0 */
        if (right < left || left >= PAGE_WIDTH) continue;
        /* a single pixel at the side is from an edge that only touches the window */
        if (right == left && (left == 0 || left == PAGE_WIDTH - 1)) continue;
        if (right >= PAGE_WIDTH) right = PAGE_WIDTH - 1;
        memset(row + left, color, right - left + 1);
    }
}

void copyOpaquePixels(uint8 FAR *dst, const uint8 FAR *src, int16 width, int16 height) {
    register int16 column;
    uint8 pixel;

    for (; height > 0; height--) {
        for (column = width; column > 0; column--) {
            pixel = *src++;
            if (pixel) *dst = pixel;
            dst++;
        }
        src += PAGE_WIDTH - width;
        dst += PAGE_WIDTH - width;
    }
}
