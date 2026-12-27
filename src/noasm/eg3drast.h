#ifndef F15_SE2_EG3DRAST
#define F15_SE2_EG3DRAST
#include "inttype.h"

/* The leftmost and rightmost X of a polygon on each row. The two arrays are one
 * contiguous block: MGRAPHIC's dirtyRect slot assumes maxX sits 0x1b8 bytes
 * after minX. */
struct SpanBuffers {
    int16 minX[220]; /* per-scanline left edge  (reset to 0xFFFF) */
    int16 maxX[220]; /* per-scanline right edge (reset to 0) */
};
extern struct SpanBuffers spanBuf;

#endif /* F15_SE2_EG3DRAST */
