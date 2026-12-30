/*
 * eg3drast.c — the 3D renderer of the NO_ASM / noasm-egame build: a C
 * reimplementation of egclip, eghoriz, egscene, egmodel and egraster.asm.
 *
 *   scene     drawOrQueueObject culls each object and queues it by depth;
 *             renderSortedListFar draws the queue, farthest first
 *   object    face visibility, vertex transform, edge projection, display list
 *   polygon   edges are walked into per-row spans, which the gfx driver fills
 *   clipping  model edges by bisection, everything else by clipToWindow
 *   horizon   the flat horizon of the lower detail levels
 *
 * Everything has to stay inside the window, 0, 0 to clipMaxX, clipMaxY: the
 * cockpit around it isn't drawn again every frame, so damage to it stays. The
 * driver only clips lines to the whole page.
 *
 * Built in its own far code segment, as _TEXT is full. The memory model has to
 * be medium (/AM) so that the compiler far-calls its `long` math helpers; every
 * function shared with the rest of the game is explicitly FAR, and the ones
 * private to this file are NEAR.
 */
#include "const.h"
#include "egtypes.h"
#include "egcode.h"
#include "egdata.h"
#include "eg3drast.h"
#include "struct.h"
#include "slot.h"
#include "inttype.h"
#include "pointers.h"

#include <memory.h>
#if defined(MSDOS)
#pragma intrinsic(memset, memcpy)
#endif

/* ===================================================================== */
/* Variables shared with the rest of the game                             */
/* ===================================================================== */

uint8 horizonGroundColor = 6;

/* What is drawn with a color, by its number. selectColorLut replaces it for smoke, fire and the like. */
uint8 colorLut[16] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15};
/* setupLodDistances sets most of these. */
int16 lodDistances[8] = {128, 256, 512, 1024, 2048, 4096, 8192, 16384};
int16 cullDistances[8] = {10000, 10000, 10000, 10000, 10000, 10000, 10000, 10000};
/* How far behind the camera an object can be and still show, by render mode */
static const int16 nearClipDistances[8] = {-1, -23, -91, -182, -363, -725, -1450, -2900};
uint8 objShade = 0;

/* The next byte of the model that is being read */
char FAR *modelStreamPtr = 0;
int16 objRelX = 0;
int16 objRelY = 0;
int16 objTransform[4] = {0, 0, 0, 0};
union SceneWord insideObjectCount = {0};
uint8 skipSharedVertices = 0;
struct VtxScratch vtxScratch = {0};
uint8 objHasRotation = 0;
int16 objDistance = 0;
union SceneWord objSizeClass = {0};
int16 viewPosX = 0;
int16 viewPosY = 0;
int16 viewPosZ = 0;
static int16 rotSinYaw = 0;
static int16 rotCosYaw = 0;
int16 rotSinPitch = 0;
int16 rotCosPitch = 0;
int16 rotSinRoll = 0;
int16 rotCosRoll = 0;
int16 viewRotMatrix[9] = {0};
int16 sortedObjCount = 0;
int16 modelVtxCount = 0;
int16 modelPlaneCount = 0;
uint8 modelWidePlaneMasks = 0;
int16 visiblePlanesLo = 0;
int16 visiblePlanesHi = 0;
int16 spinAngle = 0;
/* The edges of the model being drawn, and the file buffer while loading */
uint8 scratchBuf[0x1040] = {0};

/* The area to draw in goes from 0, 0 to here. */
int16 clipMaxX = SCREEN_MAXX;
int16 clipMaxY = 111;
/* The ends of the line to draw */
int16 lineX1 = 0;
int16 lineX2 = 0;
int16 lineY1 = 0;
int16 lineY2 = 0;

/* sets the current page by segment (egregsh.asm) */
extern void FAR CDECL gfx_setCurPageSegReg(uint16 seg);

/* ===================================================================== */
/* Fixed-point helpers. Fractions are Q15: 0x7fff is just below 1.        */
/* ===================================================================== */

/* The high word of a 32-bit variable, without shifting. */
#define HI16(lv) (((int16 *)&(lv))[1])

/* v >> 8, by moving bytes: the compiler shifts longs one bit at a time. */
static int32 NEAR shiftRight8(int32 v) {
    int16 hi = HI16(v);
    return ((int32)(hi >> 8) << 16) | (uint16)((hi << 8) | ((uint16)v >> 8));
}

/* a * b */
static int16 NEAR mulQ15(int16 a, int16 b) {
    int32 p = ((int32)a * b) << 1;
    return HI16(p);
}

/* a * b + c * d */
static int16 NEAR mulAddQ15(int16 a, int16 b, int16 c, int16 d) {
    int32 p = ((int32)a * b + (int32)c * d) << 1;
    return HI16(p);
}

/* a * b - c * d */
static int16 NEAR mulSubQ15(int16 a, int16 b, int16 c, int16 d) {
    int32 p = ((int32)a * b - (int32)c * d) << 1;
    return HI16(p);
}

/* The high word of v, rounded. */
static int16 NEAR roundHigh(int32 v) {
    return HI16(v) + ((uint16)v >> 15);
}

/* (x, z, y) times one column of a 3x3 matrix, as a 16.16 fraction. */
static int32 NEAR dotColumn(const int16 *column, int16 x, int16 z, int16 y) {
    return ((int32)column[0] * x + (int32)column[3] * z + (int32)column[6] * y) << 1;
}

/* (x, z, y) times one row of a 3x3 matrix, as a 16.16 fraction. */
static int32 NEAR dotRow(const int16 *row, int16 x, int16 z, int16 y) {
    return ((int32)row[0] * x + (int32)row[1] * z + (int32)row[2] * y) << 1;
}

/* a * b / d, limited to +-0x7f00. Rounds to nearest, but like the original it */
/* takes a remainder of just under half a divisor as half when d is odd.       */
/* The original lets the division overflow, and sets the limit in a handler for */
/* the divide error interrupt.                                                  */
static int16 NEAR mulDivRound(int16 a, int16 b, int16 d) {
    int32 product = (int32)a * b;
    int16 negative = (HI16(product) ^ d) < 0;
    uint16 divisor = d < 0 ? -d : d;
    int32 quotient;
    uint16 result = 0x7f00, remainder = 0;

    if (product < 0) product = -product;
    if (divisor != 0) {
        quotient = product / (int32)divisor;
        if (quotient <= 0x7fffL) {
            result = (uint16)quotient;
            remainder = (uint16)product - result * divisor;
        }
    }
    if (d < 0 ? remainder > (divisor + 1) >> 1 : remainder >= divisor >> 1) result++;
    return negative ? -(int16)result : (int16)result;
}

/* Sine by table lookup and linear interpolation: the same as sine() in         */
/* eg3dmath.c, which is out of reach for near calls. 0x4000 is 90 degrees.      */
static int16 NEAR sineOf(int16 angle) {
    const int16 *entry = &sineTable[(uint16)angle >> 8];
    int32 step = (int32)(entry[1] - entry[0]) * (angle & 0xff) + 0x80;
    return entry[0] + (int16)shiftRight8(step);
}

static int16 NEAR cosineOf(int16 angle) { return sineOf(angle + 0x4000); }

/* ===================================================================== */
/* Rotation matrices                                                      */
/* ===================================================================== */

/* The horizon and the sky sphere also use these terms of the view rotation. */
static void NEAR setRotationTerms(int16 yaw, int16 pitch, int16 roll) {
    rotSinYaw = sineOf(yaw);
    rotCosYaw = cosineOf(yaw);
    rotSinPitch = sineOf(pitch);
    rotCosPitch = cosineOf(pitch);
    rotSinRoll = sineOf(roll);
    rotCosRoll = cosineOf(roll);
}

int16 FAR buildRotationMatrixFar(int16 *matrix, int16 yaw, int16 pitch, int16 roll) {
    int16 pitchSinRoll, pitchCosRoll;

    setRotationTerms(yaw, pitch, roll);
    pitchSinRoll = mulQ15(rotSinPitch, rotSinRoll);
    pitchCosRoll = mulQ15(rotSinPitch, rotCosRoll);

    matrix[0] = mulAddQ15(pitchSinRoll, rotSinYaw, rotCosYaw, rotCosRoll);
    matrix[1] = mulSubQ15(pitchCosRoll, rotSinYaw, rotCosYaw, rotSinRoll);
    matrix[2] = mulQ15(rotSinYaw, rotCosPitch);
    matrix[3] = mulQ15(rotSinRoll, rotCosPitch);
    matrix[4] = mulQ15(rotCosRoll, rotCosPitch);
    matrix[5] = -rotSinPitch;
    matrix[6] = mulSubQ15(pitchSinRoll, rotCosYaw, rotSinYaw, rotCosRoll);
    matrix[7] = mulAddQ15(pitchCosRoll, rotCosYaw, rotSinYaw, rotSinRoll);
    matrix[8] = mulQ15(rotCosYaw, rotCosPitch);
    return 0;
}

/* The orientation of an object, for combining with the view matrix. */
static void NEAR buildObjectMatrix(int16 *matrix, int16 yaw, int16 pitch, int16 roll) {
    int16 pitchSinRoll, pitchCosRoll;

    setRotationTerms(yaw, pitch, roll);
    pitchSinRoll = mulQ15(rotSinPitch, rotSinRoll);
    pitchCosRoll = mulQ15(rotSinPitch, rotCosRoll);

    matrix[0] = mulSubQ15(rotCosYaw, rotCosRoll, pitchSinRoll, rotSinYaw);
    matrix[1] = -mulQ15(rotSinRoll, rotCosPitch);
    matrix[2] = mulAddQ15(pitchSinRoll, rotCosYaw, rotSinYaw, rotCosRoll);
    matrix[3] = mulAddQ15(pitchCosRoll, rotSinYaw, rotCosYaw, rotSinRoll);
    matrix[4] = mulQ15(rotCosRoll, rotCosPitch);
    matrix[5] = mulSubQ15(rotSinYaw, rotSinRoll, pitchCosRoll, rotCosYaw);
    matrix[6] = -mulQ15(rotSinYaw, rotCosPitch);
    matrix[7] = rotSinPitch;
    matrix[8] = mulQ15(rotCosYaw, rotCosPitch);
}

int16 FAR multiplyMatrix3x3Far(const int16 *matA, const int16 *matB, int16 *result) {
    int16 row, col;
    int32 sum;
    for (row = 0; row < 3; row++) {
        for (col = 0; col < 3; col++) {
            sum = dotColumn(matB + col, matA[0], matA[1], matA[2]);
            // BUGFIX: this wraps around just past 1.0 and -1.0, see multiplyMatrix3x3 in egmodel.asm.
            *result++ = HI16(sum);
        }
        matA += 3;
    }
    return 0;
}

/* ===================================================================== */
/* Spans: the part of each screen row that a polygon covers               */
/* ===================================================================== */

struct SpanBuffers spanBuf;

#define SPAN_ROWS (sizeof(spanBuf.minX) / sizeof(spanBuf.minX[0]))

/* Rows touched in spanBuf. It starts out as zeros, so the first resetScanlineSpans has to do all of it. */
static int16 dirtyRectMinY = 0;
static int16 dirtyRectMaxY = SPAN_ROWS - 1;

int16 FAR resetScanlineSpans(void) {
    int16 bytes;
    if (dirtyRectMinY >= 0) {
        bytes = (dirtyRectMaxY - dirtyRectMinY + 1) * sizeof(spanBuf.minX[0]);
        memset(&spanBuf.minX[dirtyRectMinY], 0xff, bytes);
        memset(&spanBuf.maxX[dirtyRectMinY], 0, bytes);
        dirtyRectMinY = -1;
        dirtyRectMaxY = 0;
    }
    return 0;
}

int16 FAR fillScanlineSpans(void) {
    gfx_dirtyRect(spanBuf.minX, dirtyRectMinY, dirtyRectMaxY);
    return 0;
}

/* No rows touched is a minimum of -1, which is above any row when unsigned. */
static void NEAR touchRows(int16 top, int16 bottom) {
    if ((uint16)top < (uint16)dirtyRectMinY) dirtyRectMinY = top;
    if (bottom > dirtyRectMaxY) dirtyRectMaxY = bottom;
}

/* Extend the spans to the left or right side of the window between two rows,  */
/* where the polygon continues outside of it. Does nothing for any other x.    */
static void NEAR fillWindowSide(int16 x, int16 y1, int16 y2) {
    register int16 *span;
    register int16 count;
    int16 top = y1, bottom = y2;

    if (x == 0)
        span = spanBuf.minX;
    else if (x == clipMaxX)
        span = spanBuf.maxX;
    else
        return;

    if (top > bottom) {
        top = y2;
        bottom = y1;
    }
    if (top < 0) top = 0;
    if (bottom > clipMaxY) bottom = clipMaxY;
    touchRows(top, bottom);

    span += top;
    for (count = bottom - top; count >= 0; count--) *span++ = x;
}

/* The same for whichever side x is outside of, if any. */
static void NEAR fillOutsideColumn(int16 x, int16 y1, int16 y2) {
    if (x < 0)
        fillWindowSide(0, y1, y2);
    else if (x > clipMaxX)
        fillWindowSide(clipMaxX, y1, y2);
}

/* Extend the spans to include a line inside the window (Bresenham). */
static void NEAR rasterizeEdge(int16 x1, int16 y1, int16 x2, int16 y2) {
    register uint16 *span; /* the row's minX; its maxX is SPAN_ROWS further on */
    register uint16 x;
    int16 deltaX, deltaY, error, count, rowStep = 1;

    if ((uint16)y1 >= SPAN_ROWS || (uint16)y2 >= SPAN_ROWS) return;

    if (x2 < x1) {
        count = x1;
        x1 = x2;
        x2 = count;
        count = y1;
        y1 = y2;
        y2 = count;
    }
    deltaX = x2 - x1;
    deltaY = y2 - y1;
    if (deltaY < 0) {
        deltaY = -deltaY;
        rowStep = -1;
        touchRows(y2, y1);
    } else {
        touchRows(y1, y2);
    }

    x = x1;
    span = (uint16 *)&spanBuf.minX[y1];
    if (deltaY < deltaX) {
        /* shallow: only the first and last x of each row matter */
        error = -((deltaX + 1) >> 1);
        if (x < *span) *span = x;
        for (count = deltaX; count > 0; count--) {
            error += deltaY;
            if (error >= 0) {
                if (x > span[SPAN_ROWS]) span[SPAN_ROWS] = x;
                error -= deltaX;
                span += rowStep;
                x++;
                if (x < *span) *span = x;
            } else {
                x++;
            }
        }
        if (x > span[SPAN_ROWS]) span[SPAN_ROWS] = x;
    } else {
        /* steep: one x per row */
        error = -((deltaY + 1) >> 1);
        for (count = deltaY; count >= 0; count--) {
            if (x < *span) *span = x;
            if (x > span[SPAN_ROWS]) span[SPAN_ROWS] = x;
            span += rowStep;
            error += deltaX;
            if (error >= 0) {
                error -= deltaY;
                x++;
            }
        }
    }
}

/* ===================================================================== */
/* Clipping to the window, [0, clipMaxX] x [0, clipMaxY]               */
/* ===================================================================== */

#define OUT_RIGHT 1
#define OUT_BOTTOM 2
#define OUT_TOP 4
#define OUT_LEFT 8

static int16 NEAR windowOutcode(int16 x, int16 y) {
    int16 outcode = 0;
    if (x < 0)
        outcode = OUT_LEFT;
    else if (x > clipMaxX)
        outcode = OUT_RIGHT;
    if (y < 0)
        outcode |= OUT_TOP;
    else if (y > clipMaxY)
        outcode |= OUT_BOTTOM;
    return outcode;
}

/* Clip the line lineX1..lineY2 in place. Returns 0 if it misses the window. */
/* fillSides is for polygon edges: the parts of the edge that are cut off at the */
/* left and right still bound the polygon, so they go to the side of the window. */
static int16 NEAR clipToWindow(int16 fillSides) {
    int16 keepX = lineX1, keepY = lineY1; /* the end that is not being clipped */
    int16 cutX = lineX2, cutY = lineY2;
    int16 keepOut = windowOutcode(keepX, keepY);
    int16 cutOut = windowOutcode(cutX, cutY);
    int16 deltaX, deltaY, x, y, swap;
    int32 longX, longY;

    if (cutOut == 0) {
        if (keepOut == 0) return 1;
        cutX = keepX;
        cutY = keepY;
        cutOut = keepOut;
        lineX1 = keepX = lineX2;
        lineY1 = keepY = lineY2;
        keepOut = 0;
    }
    if (keepOut & cutOut) {
        if (fillSides && !(keepOut & cutOut & (OUT_TOP | OUT_BOTTOM))) fillOutsideColumn(keepX, cutY, keepY);
        return 0;
    }

    /* the rings of the sky reach so far that a difference may not fit in 16 bits; only the ratio matters */
    longX = (int32)cutX - keepX;
    longY = (int32)cutY - keepY;
    deltaX = (int16)longX;
    deltaY = (int16)longY;
    if (deltaX != longX || deltaY != longY) {
        deltaX = (int16)(longX >> 1);
        deltaY = (int16)(longY >> 1);
    }

    for (;;) {
        /* where the line crosses the left or right side */
        y = 0;
        if (cutOut & (OUT_LEFT | OUT_RIGHT)) {
            x = cutX < 0 ? 0 : clipMaxX;
            y = keepY + mulDivRound(x - keepX, deltaY, deltaX);
        }
        if (!(cutOut & (OUT_LEFT | OUT_RIGHT)) || y < 0 || y > clipMaxY) {
            /* beyond the corner: where it crosses the top or bottom */
            y = (y >= 0 && cutY > clipMaxY) ? clipMaxY : 0;
            x = keepX + mulDivRound(y - keepY, deltaX, deltaY);
            if (x < 0 || x > clipMaxX) {
                if (fillSides) fillOutsideColumn(x, cutY, keepY);
                return 0;
            }
        }
        if (fillSides) fillWindowSide(x, y, cutY);

        if (keepOut == 0) {
            lineX2 = x;
            lineY2 = y;
            return 1;
        }
        /* now the other end */
        lineX1 = x;
        lineY1 = y;
        swap = keepX;
        keepX = cutX;
        cutX = swap;
        swap = keepY;
        keepY = cutY;
        cutY = swap;
        cutOut = keepOut;
        keepOut = 0;
    }
}

int16 FAR clipAndRasterizeEdge(void) {
    if (clipToWindow(1)) rasterizeEdge(lineX1, lineY1, lineX2, lineY2);
    return 0;
}

/* Fill a rectangle with the colour of the page descriptor. */
int16 FAR fillSpanRect(const struct PageDesc *pageDesc, int16 left, int16 top, int16 right, int16 bottom) {
    int16 row;
    int16 savedPage = gfx_getCurPageSeg();

    gfx_setPageN(pageDesc->page);
    gfx_setColor((uint8)pageDesc->color);
    resetScanlineSpans();
    touchRows(top, bottom);
    for (row = top; row <= bottom; row++) {
        spanBuf.minX[row] = left;
        spanBuf.maxX[row] = right;
    }
    fillScanlineSpans();
    gfx_setCurPageSegReg(savedPage);
    return 0;
}

/* Returns 0 if the line is not in the window. */
static int16 NEAR drawClippedLine(void) {
    if (!clipToWindow(0)) return 0;
    gfx_drawLine(lineX1, lineY1, lineX2, lineY2);
    return 1;
}

int16 FAR drawClipLineGlobal(void) {
    drawClippedLine();
    return 0;
}

int16 FAR fillPolygon(int16 fillColor, int16 pointCount, int16 *points, int16 edgeColor) {
    int16 *point = points;
    (void)fillColor; /* not used by the original either */

    gfx_setColor(edgeColor);
    resetScanlineSpans();
    while (pointCount-- > 0) {
        /* clipping changes the globals, so start each edge from the point itself */
        lineX1 = point[0];
        lineY1 = point[1];
        point = pointCount == 0 ? points : point + 2;
        lineX2 = point[0];
        lineY2 = point[1];
        clipAndRasterizeEdge();
    }
    fillScanlineSpans();
    gfx_nop22();
    return 0;
}

/* ===================================================================== */
/* Model edges                                                            */
/* ===================================================================== */

struct ClipPoint {
    int32 x, y;
};

/* A projected and clipped edge of the current model. */
struct Edge {
    int16 x1, y1, x2, y2;       /* the part inside the window */
    int16 outsideY1, outsideY2; /* rows of the ends before clipping, limited to the window */
    struct ClipPoint nearCut;   /* EDGE_NEAR_CUT: where it crosses the near plane */
    int16 flags;
};
#define EDGE_HIDDEN 0x80   /* no part is inside the window */
#define EDGE_NEAR_CUT 0x40 /* one end is behind the viewer */
#define EDGE_SIDE1 0x20    /* the first end was clipped to another row */
#define EDGE_SIDE2 0x10    /* the second end was */

/* The edges of the current model */
#define edges ((struct Edge *)scratchBuf)

/* 32-bit version of windowOutcode, as points near the viewer project far away. */
static int16 NEAR clipComputeOutcode(const struct ClipPoint *p) {
    int16 outcode = 0;
    if (p->x < 0)
        outcode = OUT_LEFT;
    else if (p->x > clipMaxX)
        outcode = OUT_RIGHT;
    if (p->y < 0)
        outcode |= OUT_TOP;
    else if (p->y > clipMaxY)
        outcode |= OUT_BOTTOM;
    return outcode;
}

/* Too far away to add two of them in 16 bits. */
static int16 NEAR isFarPoint(const struct ClipPoint *p) {
    return p->x < -0x4000L || p->x >= 0x4000L || p->y < -0x4000L || p->y >= 0x4000L;
}

static int16 NEAR pointOnWindowBorder(int16 x, int16 y) {
    if (x == 0 || x == clipMaxX) return y >= 0 && y <= clipMaxY;
    if (y == 0 || y == clipMaxY) return x >= 0 && x <= clipMaxX;
    return 0;
}

/* Find by bisection where the line from an outside point to an inside one */
/* crosses the border of the window.                                       */
static void NEAR findBorderCrossing(struct ClipPoint outside, const struct ClipPoint *inside,
                                    int16 steps, int16 *crossX, int16 *crossY) {
    struct ClipPoint longMid;
    register int16 x, y;
    int16 outX, outY;
    int16 inX = (int16)inside->x, inY = (int16)inside->y;

    while (isFarPoint(&outside)) {
        longMid.x = (outside.x + inX) >> 1;
        longMid.y = (outside.y + inY) >> 1;
        x = (int16)longMid.x;
        y = (int16)longMid.y;
        if (isFarPoint(&longMid) || !pointOnWindowBorder(x, y)) {
            if (--steps == 0) goto giveUp;
            if (clipComputeOutcode(&longMid)) {
                outside = longMid;
            } else {
                inX = x;
                inY = y;
            }
        } else {
            goto found;
        }
    }

    outX = (int16)outside.x;
    outY = (int16)outside.y;
    for (;;) {
        x = (outX + inX) >> 1;
        y = (outY + inY) >> 1;
        if (pointOnWindowBorder(x, y)) goto found;
        if (--steps == 0) goto giveUp;
        if (x < 0 || x > clipMaxX || y < 0 || y > clipMaxY) {
            outX = x;
            outY = y;
        } else {
            inX = x;
            inY = y;
        }
    }

giveUp:
    x = inX;
    y = inY;
found:
    *crossX = x;
    *crossY = y;
}

/* Both ends are outside: look for a point of the line that is inside. Returns 0 */
/* when there is one, else the outcode of the last point tried.                  */
static int16 NEAR findInsidePoint(const struct ClipPoint *p1, int16 outcode1,
                                  const struct ClipPoint *p2, int16 outcode2,
                                  int16 steps, struct ClipPoint *mid) {
    struct ClipPoint from, to;
    int16 outcode;

    from = *p2;
    to = *p1;
    for (;;) {
        mid->x = (from.x + to.x) >> 1;
        mid->y = (from.y + to.y) >> 1;
        outcode = clipComputeOutcode(mid);
        if (outcode == 0 || --steps == 0) return outcode;
        if ((outcode1 & outcode) == 0)
            from = *mid;
        else if ((outcode2 & outcode) == 0)
            to = *mid;
        else
            return outcode;
    }
}

/* The row of a point, moved to the window if it is above or below. */
static int16 NEAR limitRow(int16 outcode, int32 y) {
    if (outcode & OUT_TOP) return 0;
    if (outcode & OUT_BOTTOM) return clipMaxY;
    return (int16)y;
}

/* Clip the line p1-p2 into the edge. */
static void NEAR clipEdge(struct Edge *edge, const struct ClipPoint *p1, const struct ClipPoint *p2) {
    struct ClipPoint between;
    const struct ClipPoint *inside1 = p2, *inside2 = p1;
    int16 outcode1 = clipComputeOutcode(p1);
    int16 outcode2 = clipComputeOutcode(p2);
    int16 outcode, steps;

    edge->x1 = (int16)p1->x;
    edge->y1 = (int16)p1->y;
    edge->x2 = (int16)p2->x;
    edge->y2 = (int16)p2->y;
    if ((outcode1 | outcode2) == 0) return;

    if (outcode1) edge->outsideY1 = limitRow(outcode1, p1->y);
    if (outcode2) edge->outsideY2 = limitRow(outcode2, p2->y);

    outcode = outcode1 & outcode2;
    if (outcode) {
        outcode = outcode2;
    } else {
        steps = ((outcode1 && isFarPoint(p1)) || (outcode2 && isFarPoint(p2))) ? 32 : 16;
        if (outcode1 && outcode2) {
            outcode = findInsidePoint(p1, outcode1, p2, outcode2, steps, &between);
            inside1 = inside2 = &between;
        }
    }
    if (outcode) {
        /* misses the window: only its extent along a side is left */
        edge->flags |= EDGE_HIDDEN;
        edge->y1 = edge->outsideY2;
        if (outcode & (OUT_LEFT | OUT_RIGHT)) {
            edge->x1 = (outcode & OUT_LEFT) ? 0 : clipMaxX;
            if (edge->y1 != edge->outsideY1) edge->flags |= EDGE_SIDE1;
        }
        return;
    }
    if (outcode1) {
        findBorderCrossing(*p1, inside1, steps, &edge->x1, &edge->y1);
        if (edge->y1 != edge->outsideY1) edge->flags |= EDGE_SIDE1;
    }
    if (outcode2) {
        findBorderCrossing(*p2, inside2, steps, &edge->x2, &edge->y2);
        if (edge->y2 != edge->outsideY2) edge->flags |= EDGE_SIDE2;
    }
}

static void NEAR addEdgeToSpans(const struct Edge *edge) {
    if (!(edge->flags & EDGE_HIDDEN)) rasterizeEdge(edge->x1, edge->y1, edge->x2, edge->y2);
    if (edge->flags & EDGE_SIDE1) fillWindowSide(edge->x1, edge->y1, edge->outsideY1);
    if (edge->flags & EDGE_SIDE2) fillWindowSide(edge->x2, edge->y2, edge->outsideY2);
}

/* ===================================================================== */
/* Vertices                                                               */
/* ===================================================================== */

/* Camera-space position and screen position of each vertex of the model. */
#define VTX_X(vtx) vtxScratch.head.cam.x[vtx]
#define VTX_Y(vtx) vtxScratch.head.cam.y[vtx]
#define VTX_DEPTH(vtx) (*(int32 *)&vtxScratch.vproj.in[vtx])
#define VTX_DEPTH_HI(vtx) vtxScratch.vproj.in[vtx].div
#define SCREEN_X(vtx) vtxScratch.vproj.x.v[vtx]
#define SCREEN_Y(vtx) vtxScratch.vproj.y.v[vtx]
#define SHARED vtxScratch.vproj.scratch.shared

#define NEAR_CUT_VTX 120 /* spare vertex for the point where an edge is cut */
#define BEHIND_VIEWER ((int32)0x80008000L)

/* Position of a vertex of the region's shared pool. */
#define POOL_X(vtx) pointVertPoolOfX[objectPointXSlots[vtx]]
#define POOL_Y(vtx) ((const int16 *)pointVertPoolOfY)[objectPointYSlots[vtx]]
#define POOL_Z(vtx) ((const int16 *)pointVertPoolOfZ)[objectPointZSlots[vtx]]

/* The current object: its origin in camera space, and its matrices. */
struct CamPoint {
    int32 x, y, depth;
};
static struct CamPoint origin;
static int16 objOrientMatrix[9];   /* object rotation */
static int16 objCombinedMatrix[9]; /* object rotation * view rotation */

/* The model data being decoded. The far entry points continue from, and hand */
/* back, modelStreamPtr.                                                    */
static const uint8 FAR *stream;
#define NEXT_BYTE() (*stream++)
#define NEXT_WORD() (stream += 2, *(const int16 FAR *)(stream - 2))

/* A quotient that needs more than 16 bits loses its lowest 8. The original divides again */
/* without those in a handler for the divide error interrupt.                              */
static int32 NEAR divideByDepth(int32 value, int16 depth) {
    int32 quotient = value / depth;
    if (quotient != (int16)quotient) quotient = (shiftRight8(value) / depth) << 8;
    return quotient;
}

/* Perspective divide. */
static void NEAR projectVertex(int16 vtx) {
    int32 scaledY;
    int16 depth = VTX_DEPTH_HI(vtx);

    if (halfScaleRender) depth <<= 1;
    if (extraScaleShift) depth >>= extraScaleShift;
    if (depth <= 0) {
        SCREEN_X(vtx) = SCREEN_Y(vtx) = BEHIND_VIEWER;
        return;
    }
    SCREEN_X(vtx) = divideByDepth(shiftRight8(VTX_X(vtx)), depth) + viewCenterX;
    scaledY = shiftRight8(VTX_Y(vtx));
    scaledY = (scaledY >> 2) - scaledY; /* pixels are not square: 3/4, and Y goes down */
    SCREEN_Y(vtx) = divideByDepth(scaledY, depth) + viewCenterY;
}

/* Project a vertex given relative to the object. */
static void NEAR transformVertex(int16 vtx, int16 x, int16 y, int16 z) {
    VTX_X(vtx) = dotColumn(objCombinedMatrix, x, z, y) + origin.x;
    VTX_Y(vtx) = dotColumn(objCombinedMatrix + 1, x, z, y) + origin.y;
    VTX_DEPTH(vtx) = dotColumn(objCombinedMatrix + 2, x, z, y) + origin.depth;
    projectVertex(vtx);
}

/* Project a vertex of the shared pool, which rotateSharedVerticesFar has */
/* already rotated.                                                         */
static void NEAR projectSharedVertex(int16 vtx, int16 shared) {
    VTX_X(vtx) = SHARED.x[shared] + origin.x;
    VTX_Y(vtx) = SHARED.y[shared] + origin.y;
    VTX_DEPTH(vtx) = SHARED.depth[shared] + origin.depth;
    projectVertex(vtx);
}

/* Rotate the shared vertex pool. The coordinates come from three small tables, */
/* so multiply those by the matrix once and only add for each vertex.           */
int16 FAR rotateSharedVerticesFar(void) {
    const int16 *m = viewRotMatrix;
    int16 i, x, y, z, value;

    if (sharedVertexCount == 0) return 0;
    for (i = 0; i < (int16)coordCountX; i++) {
        value = pointVertPoolOfX[i];
        SHARED.alongX.x[i] = ((int32)m[0] * value) << 1;
        SHARED.alongX.y[i] = ((int32)m[1] * value) << 1;
        SHARED.alongX.depth[i] = ((int32)m[2] * value) << 1;
    }
    for (i = 0; i < (int16)coordCountZ; i++) {
        value = ((const int16 *)pointVertPoolOfZ)[i];
        SHARED.alongZ.x[i] = ((int32)m[3] * value) << 1;
        SHARED.alongZ.y[i] = ((int32)m[4] * value) << 1;
        SHARED.alongZ.depth[i] = ((int32)m[5] * value) << 1;
    }
    for (i = 0; i < (int16)coordCountY; i++) {
        value = ((const int16 *)pointVertPoolOfY)[i];
        SHARED.alongY.x[i] = ((int32)m[6] * value) << 1;
        SHARED.alongY.y[i] = ((int32)m[7] * value) << 1;
        SHARED.alongY.depth[i] = ((int32)m[8] * value) << 1;
    }
    for (i = 0; i < (int16)sharedVertexCount; i++) {
        x = objectPointXSlots[i];
        y = objectPointYSlots[i];
        z = objectPointZSlots[i];
        SHARED.x[i] = SHARED.alongX.x[x] + SHARED.alongZ.x[z] + SHARED.alongY.x[y];
        SHARED.y[i] = SHARED.alongX.y[x] + SHARED.alongZ.y[z] + SHARED.alongY.y[y];
        SHARED.depth[i] = SHARED.alongX.depth[x] + SHARED.alongZ.depth[z] + SHARED.alongY.depth[y];
    }
    return 0;
}

/* ===================================================================== */
/* Model decoding                                                         */
/* ===================================================================== */

/* A model starts with the planes of its faces. Everything after that is tagged  */
/* with the planes it belongs to, one bit each, and is only processed when one of */
/* those faces the viewer: visiblePlanesLo/Hi hold the planes that do.            */
static const uint16 planeBit[16] = {
    0x0001, 0x0002, 0x0004, 0x0008, 0x0010, 0x0020, 0x0040, 0x0080,
    0x0100, 0x0200, 0x0400, 0x0800, 0x1000, 0x2000, 0x4000, 0x8000};

static int16 NEAR isPlaneVisible(int16 plane) {
    return ((plane & 16 ? visiblePlanesHi : visiblePlanesLo) & planeBit[plane & 15]) != 0;
}

/* Read a plane mask and test it. Models with over 16 planes have 32-bit masks. */
static int16 NEAR nextIsVisible(void) {
    int16 visible = NEXT_WORD() & visiblePlanesLo;
    if (modelWidePlaneMasks) visible |= NEXT_WORD() & visiblePlanesHi;
    return visible;
}

/* Models have alternatives by distance: skip to the one to use. */
static void NEAR selectLod(void) {
    int16 distance = objDistance >> extraScaleShift;
    while (*stream & 0x80) {
        if (distance <= lodDistances[*stream & 7])
            stream += 3;
        else
            stream += *(const int16 FAR *)(stream + 1);
    }
}

int16 FAR advanceModelPointerLod(void) {
    stream = (const uint8 FAR *)modelStreamPtr;
    selectLod();
    modelStreamPtr = (char FAR *)stream;
    return 0;
}

/* Read the model's planes and find the ones that face the viewer. */
static void NEAR findVisiblePlanes(void) {
    int16 x = -objRelX, y = -objRelY, z = -objTransform[0]; /* the viewer, from the object */
    int16 toViewerX = x, toViewerY = y, toViewerZ = z;
    int16 plane, planeCount, hiddenCount = 0;
    const int16 FAR *normal;

    if (objHasRotation) {
        toViewerX = roundHigh(dotRow(objOrientMatrix, x, z, y));
        toViewerZ = roundHigh(dotRow(objOrientMatrix + 3, x, z, y));
        toViewerY = roundHigh(dotRow(objOrientMatrix + 6, x, z, y));
    }

    planeCount = NEXT_BYTE() & 0x1f;
    modelPlaneCount = planeCount;
    modelWidePlaneMasks = planeCount > 16;
    visiblePlanesLo = -1;
    visiblePlanesHi = -1;
    normal = (const int16 FAR *)stream;
    for (plane = 0; plane < planeCount; plane++) {
        if ((int32)normal[0] * toViewerX + (int32)normal[1] * toViewerY + (int32)normal[2] * toViewerZ < normal[3]) {
            if (plane & 16)
                visiblePlanesHi ^= planeBit[plane & 15];
            else
                visiblePlanesLo ^= planeBit[plane];
            hiddenCount++;
        }
        normal += 4;
    }
    stream = (const uint8 FAR *)normal;
    if (planeCount >= 4 && hiddenCount == planeCount) insideObjectCount.word++;
}

int16 FAR findVisiblePlanesFar(void) {
    stream = (const uint8 FAR *)modelStreamPtr;
    findVisiblePlanes();
    modelStreamPtr = (char FAR *)stream;
    return 0;
}

/* Read the model's vertices and project the visible ones. They are either */
/* numbers of shared vertices, or coordinates.                             */
static void NEAR transformVertices(void) {
    int16 vtx, shared, visible;
    int16 count = NEXT_BYTE();

    if (count & MODELF_SHARED_VERTICES) {
        count &= 0x7f;
        for (vtx = 0; vtx < count; vtx++) {
            visible = nextIsVisible();
            shared = NEXT_BYTE();
            if (!visible) continue;
            if (skipSharedVertices)
                transformVertex(vtx, POOL_X(shared), POOL_Y(shared), POOL_Z(shared));
            else
                projectSharedVertex(vtx, shared);
        }
    } else {
        for (vtx = 0; vtx < count; vtx++) {
            const int16 FAR *pos;
            visible = nextIsVisible();
            pos = (const int16 FAR *)stream;
            stream += 6;
            if (visible) transformVertex(vtx, pos[0], pos[1], pos[2]);
        }
    }
}

/* Cut an edge at the near plane, a depth of 1, leaving the point in NEAR_CUT_VTX. */
static void NEAR cutAtNearPlane(int16 behind, int16 front) {
    /* how far along the edge the cut is: 0 at the front vertex, 0x7fff at the other */
    uint16 depth = VTX_DEPTH_HI(front) - VTX_DEPTH_HI(behind);
    int32 distance = VTX_DEPTH(front) - 0x10000L;
    int16 fraction = (int16)((distance / (int32)depth) >> 1);

    int32 delta = VTX_X(front) - VTX_X(behind);
    VTX_X(NEAR_CUT_VTX) = VTX_X(front) - (((int32)roundHigh(delta) * fraction) << 1);
    delta = VTX_Y(front) - VTX_Y(behind);
    VTX_Y(NEAR_CUT_VTX) = VTX_Y(front) - (((int32)roundHigh(delta) * fraction) << 1);
    VTX_DEPTH(NEAR_CUT_VTX) = 0x10000L;
    projectVertex(NEAR_CUT_VTX);
}

/* Read the model's edges, and project and clip the visible ones. */
static void NEAR projectEdges(void) {
    struct Edge *edge = edges;
    struct ClipPoint p1, p2;
    int16 count, vtx1, vtx2, visible;

    for (count = NEXT_BYTE(); count > 0; count--, edge++) {
        visible = nextIsVisible();
        vtx1 = NEXT_BYTE();
        vtx2 = NEXT_BYTE();
        if (!visible) continue;

        edge->flags = 0;
        if (VTX_DEPTH_HI(vtx1) < 1 || VTX_DEPTH_HI(vtx2) < 1) {
            if (VTX_DEPTH_HI(vtx1) < 1) {
                if (VTX_DEPTH_HI(vtx2) < 1) {
                    edge->flags = EDGE_HIDDEN;
                    continue;
                }
                cutAtNearPlane(vtx1, vtx2);
            } else {
                cutAtNearPlane(vtx2, vtx1);
                vtx2 = vtx1;
            }
            vtx1 = NEAR_CUT_VTX;
            edge->flags = EDGE_NEAR_CUT;
            edge->nearCut.x = SCREEN_X(NEAR_CUT_VTX);
            edge->nearCut.y = SCREEN_Y(NEAR_CUT_VTX);
        }
        p1.x = SCREEN_X(vtx1);
        p1.y = SCREEN_Y(vtx1);
        p2.x = SCREEN_X(vtx2);
        p2.y = SCREEN_Y(vtx2);
        clipEdge(edge, &p1, &p2);
    }
}

int16 FAR projectModelEdgesFar(void) {
    stream = (const uint8 FAR *)modelStreamPtr;
    projectEdges();
    modelStreamPtr = (char FAR *)stream;
    return 0;
}

/* ===================================================================== */
/* Display lists                                                          */
/* ===================================================================== */

static void NEAR setModelColor(int16 color) {
    gfx_setColor((uint8)(colorLut[color] + objShade));
}

/* A filled polygon: the numbers of its edges, and a colour. */
static void NEAR drawFace(int16 plane) {
    int16 edgeCount = NEXT_BYTE();
    const uint8 FAR *edgeNumber = stream;
    int16 color = edgeNumber[edgeCount];
    int16 cutCount = 0;
    struct ClipPoint cuts[2];
    struct Edge closing;
    const struct Edge *edge;

    stream += edgeCount + 1;
    if (!isPlaneVisible(plane) || color == 0xff) return;
    if (objColorBase == 0x400 && color != 1) return;

    setModelColor(color);
    resetScanlineSpans();
    do {
        edge = &edges[*edgeNumber++];
        /* a face that is partly behind the viewer has two edges that are cut */
        if (edge->flags & EDGE_NEAR_CUT) cuts[cutCount++ != 0] = edge->nearCut;
        addEdgeToSpans(edge);
    } while (--edgeCount != 0);

    if (cutCount >= 2) {
        /* close it with a line between the cuts */
        closing.flags = 0;
        clipEdge(&closing, &cuts[0], &cuts[1]);
        addEdgeToSpans(&closing);
    }
    fillScanlineSpans();
}

/* A line: plane mask, edge number and colour. */
static void NEAR drawModelLine(void) {
    int16 visible = nextIsVisible();
    const struct Edge *edge = &edges[NEXT_BYTE()];
    int16 color = NEXT_BYTE();

    if (!visible || (edge->flags & EDGE_HIDDEN)) return;
    setModelColor(color);
    gfx_drawLine(edge->x1, edge->y1, edge->x2, edge->y2);
}

static void NEAR drawPrimitives(int16 count) {
    int16 opcode;
    while (count-- > 0) {
        opcode = NEXT_BYTE();
        if ((opcode & 3) == 1)
            drawFace(opcode >> 3);
        else
            drawModelLine();
    }
}

/* Larger models are a binary space partition tree with a node for each plane. */
static const uint8 FAR *nodeChildren; /* two nodes each: in front of the plane, behind it */
static const int16 FAR *nodeOffsets;  /* of the primitives in the plane */
static const uint8 FAR *nodeCounts;   /* number of primitives in the plane */
static const uint8 FAR *nodePrimitives;
#define NO_NODE 0xff

/* Draw the far side of the plane, then the plane, then the near side. */
static void NEAR drawNode(int16 node) {
    int16 farSide = isPlaneVisible(node) ? 1 : 0;
    int16 child = nodeChildren[node * 2 + farSide];
    if (child != NO_NODE) drawNode(child);

    stream = nodePrimitives + nodeOffsets[node];
    drawPrimitives(nodeCounts[node]);

    child = nodeChildren[node * 2 + 1 - farSide];
    if (child != NO_NODE) drawNode(child);
}

static void NEAR drawDisplayList(void) {
    int16 count = NEXT_BYTE();
    if (count != 0xff) {
        drawPrimitives(count);
    } else {
        count = NEXT_BYTE(); /* the root node */
        nodeChildren = stream;
        nodeOffsets = (const int16 FAR *)(nodeChildren + modelPlaneCount * 2);
        nodeCounts = (const uint8 FAR *)(nodeOffsets + modelPlaneCount);
        nodePrimitives = nodeCounts + modelPlaneCount;
        drawNode(count);
    }
}

int16 FAR drawModelDisplayList(void) {
    stream = (const uint8 FAR *)modelStreamPtr;
    drawDisplayList();
    return 0;
}

/* ===================================================================== */
/* Scene objects                                                          */
/* ===================================================================== */

/* Draw the projected vertex 0 as a point. */
static void NEAR drawPoint(void) {
    lineX1 = lineX2 = (int16)SCREEN_X(0);
    lineY1 = lineY2 = (int16)SCREEN_Y(0);
    drawClippedLine();
}

/* A model that is a single point. */
static void NEAR drawPointObject(void) {
    if (HI16(origin.depth) < 1) return;
    stream++;
    setModelColor(NEXT_BYTE());
    VTX_X(0) = origin.x;
    VTX_Y(0) = origin.y;
    VTX_DEPTH(0) = origin.depth;
    projectVertex(0);
    drawPoint();
}

/* A model that is a number of shared vertices, drawn as points. */
static void NEAR drawPointCloud(void) {
    int16 count, shared, depth;
    int32 longDepth;

    stream += 2;
    count = NEXT_BYTE();
    do {
        shared = NEXT_BYTE();
        if (skipSharedVertices) {
            transformVertex(0, POOL_X(shared), POOL_Y(shared), POOL_Z(shared));
            depth = VTX_DEPTH_HI(0);
        } else {
            longDepth = SHARED.depth[shared] + origin.depth;
            depth = HI16(longDepth);
            if (depth < 1) continue;
            projectSharedVertex(0, shared);
        }
        gfx_setColor(colorLut[depth > 5000 ? 8 : depth > 2500 ? 7
                                                              : 15]);
        drawPoint();
    } while (--count != 0);
}

/* Draw the object described by modelStreamPtr, origin, objRelX/Y and */
/* objTransform.                                                          */
static void NEAR drawSceneObject(void) {
    int16 shade;

    /* objects fade into the distance: the palette has 8 shades of each colour */
    objShade = 0;
    if (dacSupported) {
        shade = origin.depth < 0 ? 0 : HI16(origin.depth) >> 9;
        if (shade > 7) shade = 7;
        objShade = (uint8)((shade << 4) + 0x80);
    }

    stream = (const uint8 FAR *)modelStreamPtr;
    switch (*stream & MODELTYPE_MASK) {
    case MODELTYPE_POINT:
        drawPointObject();
        return;
    case MODELTYPE_POINT_CLOUD:
        drawPointCloud();
        return;
    }

    objHasRotation = (objTransform[1] | objTransform[2] | objTransform[3]) != 0;
    if (objHasRotation) {
        buildObjectMatrix(objOrientMatrix, objTransform[1], objTransform[2], objTransform[3]);
        multiplyMatrix3x3Far(objOrientMatrix, viewRotMatrix, objCombinedMatrix);
    } else {
        memcpy(objCombinedMatrix, viewRotMatrix, sizeof(objCombinedMatrix));
    }
    findVisiblePlanes();
    transformVertices();
    projectEdges();
    drawDisplayList();
}

/* The objects that are waiting to be drawn, and their order: farthest first. */
#define MAX_QUEUED 35
struct QueuedObject {
    int32 sortDepth;
    char FAR *model;
    int16 relX, relY;
    int16 transform[4];
    struct CamPoint origin;
};
static struct QueuedObject queue[MAX_QUEUED];
static int16 queueOrder[MAX_QUEUED];

static void NEAR queueObject(void) {
    struct QueuedObject *object;
    int16 slot = sortedObjCount;
    int16 i;

    if (sortedObjCount >= MAX_QUEUED) {
        /* drop the farthest */
        slot = queueOrder[0];
        sortedObjCount--;
        for (i = 0; i < sortedObjCount; i++) queueOrder[i] = queueOrder[i + 1];
    }

    object = &queue[slot];
    object->sortDepth = origin.depth >> (8 - 2 * mapDetailLevel); /* each LOD has its own scale */
    if (mapDetailLevel == 2 && objSizeClass.word == 5) object->sortDepth += 0x200000L;
    object->model = modelStreamPtr;
    object->relX = objRelX;
    object->relY = objRelY;
    memcpy(object->transform, objTransform, sizeof(object->transform));
    object->origin = origin;

    for (i = sortedObjCount++; i > 0; i--) {
        if (object->sortDepth <= queue[queueOrder[i - 1]].sortDepth) break;
        queueOrder[i] = queueOrder[i - 1];
    }
    queueOrder[i] = slot;
}

int16 FAR renderSortedListFar(void) {
    int16 i;
    for (i = 0; i < sortedObjCount; i++) {
        const struct QueuedObject *object = &queue[queueOrder[i]];
        modelStreamPtr = object->model;
        objRelX = object->relX;
        objRelY = object->relY;
        memcpy(objTransform, object->transform, sizeof(object->transform));
        origin = object->origin;
        drawSceneObject();
    }
    sortedObjCount = 0;
    return 0;
}

/* Set origin and objDistance for an object at a position relative to the */
/* viewer. Returns 1 if it is out of view.                                     */
int16 FAR transformAndCullObjectFar(int16 relX, int16 relY, int16 relZ) {
    int16 depth, distance, sideways, limit;

    /* most objects are behind the viewer or too far away: check that first */
    origin.depth = dotColumn(viewRotMatrix + 2, relX, relZ, relY);
    depth = HI16(origin.depth);
    if (depth > cullDistances[0] || depth < nearClipDistances[objSizeClass.word]) return 1;
    if (depth < 0) depth = -depth;

    /* the overlay centres are how far the largest object of each kind sticks out */
    origin.x = dotColumn(viewRotMatrix, relX, relZ, relY);
    limit = depth + curPaddingX[objSizeClass.word];
    if (!halfScaleRender) limit >>= 1;
    limit += limit >> 2;
    sideways = HI16(origin.x);
    if (sideways < 0) sideways = -sideways;
    if (sideways > limit) return 1;
    distance = sideways;

    origin.y = dotColumn(viewRotMatrix + 1, relX, relZ, relY);
    limit = depth + curPaddingY[objSizeClass.word];
    if (!halfScaleRender) limit >>= 1;
    if (cockpitVisible) limit = ((limit >> 3) + limit) >> 1;
    sideways = HI16(origin.y);
    if (sideways < 0) sideways = -sideways;
    if (sideways > limit) return 1;
    distance += sideways;

    objDistance = (distance >> 2) + depth;
    return objDistance > cullDistances[0];
}

/* Add an object to the scene, if it is in view. */
void FAR drawOrQueueObject(char FAR *model, int16 yaw, int16 pitch, int16 roll,
                           int16 posX, int16 posY, int16 posZ) {
    int16 opcode;

    objTransform[0] = posZ - viewPosZ;
    objTransform[1] = yaw;
    objTransform[2] = pitch;
    objTransform[3] = roll;
    objRelX = posX - viewPosX;
    objRelY = posY - viewPosY;
    stream = (const uint8 FAR *)model;
    objSizeClass.lo = NEXT_BYTE();
    if (transformAndCullObjectFar(objRelX, objRelY, objTransform[0])) return;

    selectLod();
    /* the first model of the region is only drawn at DETAIL_HIGH */
    if (*(uint16 *)&stream == 1 && graphicsDetails != DETAIL_HIGH) return;
    opcode = *stream;
    if ((opcode & 0x60) == 0x60) { /* spins around one axis */
        objTransform[opcode & 3] = spinAngle;
        stream++;
    }
    modelStreamPtr = (char FAR *)stream;

    /* what lies flat on the ground can't cover anything, so it goes first */
    if (!(opcode & MODELF_RAISED) && objTransform[0] == -viewPosZ)
        drawSceneObject();
    else
        queueObject();
}

/* ===================================================================== */
/* The flat horizon, for the detail levels without a shaded sky           */
/* ===================================================================== */

/* Fill the window on one side of the horizon, which is in lineX1..lineY2. */
/* That part has the row nearY; an end on farY moves to the corner at sideX.   */
static void NEAR fillHorizonSide(int16 sideX, int16 nearY, int16 farY) {
    rasterizeEdge(lineX1, lineY1, lineX2, lineY2);
    if (lineY1 != nearY) fillWindowSide(lineY1 == farY ? sideX : lineX1, lineY1, nearY);
    if (lineY2 != nearY) fillWindowSide(lineY2 == farY ? sideX : lineX2, lineY2, nearY);
    fillScanlineSpans();
}

int16 FAR drawFlatHorizon(int16 skyColor) {
    int16 height, tilt = -rotSinRoll;
    int16 halfX, halfY;

    /* distance from the centre of the view to the horizon */
    if (rotCosPitch > 0x1f0b) {
        height = (int16)((int32)rotSinPitch * 256 / rotCosPitch);
        if (graphicsDetails == DETAIL_HIGH) {
            uint16 altitude = (uint16)viewPosZ >> 8;
            height -= ((altitude + (altitude >> 1)) >> 3) + 4;
        }
    } else {
        height = 0x3ff;
    }
    height <<= extraScaleShift;
    if (halfScaleRender) height >>= 1;

    /* a line through that point, with the ends outside the window */
    halfX = 2 * viewCenterX;
    lineX1 = viewCenterX + roundHigh(((int32)halfX * rotCosRoll - (int32)height * tilt) << 1);
    lineX2 = viewCenterX - roundHigh(((int32)halfX * rotCosRoll + (int32)height * tilt) << 1);
    halfY = roundHigh(((int32)height * rotCosRoll + (int32)halfX * tilt) << 1);
    lineY1 = viewCenterY - (halfY - (halfY >> 2));
    halfY = roundHigh(((int32)halfX * tilt - (int32)height * rotCosRoll) << 1);
    lineY2 = viewCenterY + (halfY - (halfY >> 2));

    gfx_setColor((uint8)skyColor);
    resetScanlineSpans();
    if (drawClippedLine() && (lineY1 != lineY2 || (lineY1 != 0 && lineY1 != clipMaxY))) {
        int16 skyX = tilt < 0 ? clipMaxX : 0;
        int16 skyY = rotCosRoll < 0 ? clipMaxY : 0;
        fillHorizonSide(skyX, skyY, clipMaxY - skyY);
        if (graphicsDetails != DETAIL_HIGH) {
            gfx_setColor(horizonGroundColor);
            resetScanlineSpans();
            fillHorizonSide(clipMaxX - skyX, clipMaxY - skyY, skyY);
        }
    } else {
        /* only sky or only ground */
        if (rotSinPitch >= 0) {
            gfx_setColor(horizonGroundColor);
            if (graphicsDetails == DETAIL_HIGH) return 0;
        }
        fillWindowSide(0, 0, clipMaxY);
        fillWindowSide(clipMaxX, 0, clipMaxY);
        fillScanlineSpans();
    }
    gfx_nop22();
    return 0;
}
