#ifndef F15_SE2_GFX_BLIT
#define F15_SE2_GFX_BLIT
#include "inttype.h"
#include "pointers.h"

#define PAGE_WIDTH 320
#define PAGE_HEIGHT 200
#define PAGE_SIZE 64000u

/* Clear a whole page. */
void clearPagePixels(uint8 FAR *page);

/* Copy one row of a page from the caller's data segment. */
void copyRowPixels(uint8 FAR *dst, const uint8 NEAR *src);

/* Fill part of a number of rows, minX to maxX on each, starting with the one at `row`. */
void fillSpans(uint8 FAR *row, const uint16 NEAR *minX, const uint16 NEAR *maxX, int16 rows, uint8 color);

/* Copy a rectangle between pages, except for the pixels of colour 0. */
void copyOpaquePixels(uint8 FAR *dst, const uint8 FAR *src, int16 width, int16 height);

#endif /* F15_SE2_GFX_BLIT */
