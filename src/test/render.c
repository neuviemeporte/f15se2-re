/*
 * render.c - runs the 3D renderer on fixed input, and prints what comes out
 *
 * This is linked twice, with the assembly and with the C versions in noasm/, and both have to print the same. The
 * objects are the ones that go into the game. Instead of drawing, the graphics slots print their arguments, see
 * gfxlog.asm.
 *
 * Every line starts with the test and the number of the case, so that a difference tells where to look.
 */
#include "egtypes.h"
#include "egcode.h"
#include "egdata.h"
#include "slot.h"
#include <stdio.h>
#include <string.h>
#ifdef NO_ASM
#include "noasm/gfx_impl.h"
#endif

/* ===================================================================== */
/* Variables that belong to files of the game that aren't linked           */
/* ===================================================================== */

uint8 dacSupported = 0;
int16 viewCenterX = 160;
int16 viewCenterY = 56;
int16 nightMode = 0;
int16 cockpitVisible = 0;
char halfScaleRender = 0;
uint8 extraScaleShift = 0;
size_t coordCountX = 0;
size_t coordCountY = 0;
size_t coordCountZ = 0;
size_t sharedVertexCount = 0;
int16 objColorBase = 0;

/* ===================================================================== */
/* Output                                                                  */
/* ===================================================================== */

static const char *testName;
static int16 caseNo;

static void beginTest(const char *name) {
    testName = name;
    caseNo = 0;
}

static void beginCase(void) {
    caseNo++;
}

static void label(const char *what) {
    printf("%s %d %s", testName, caseNo, what);
}

static void printWords(const char *what, const int16 *values, int16 count) {
    label(what);
    while (count-- > 0) printf(" %d", *values++);
    printf("\n");
}

/* The graphics slots, called by gfxlog.asm */

void logPage(int16 page) {
    label("page");
    printf(" %d\n", page);
}

void logPageSeg(uint16 segment) {
    label("page segment");
    printf(" %x\n", segment);
}

void logLine(int16 x1, int16 y1, int16 x2, int16 y2) {
    label("line");
    printf(" %d,%d %d,%d\n", x1, y1, x2, y2);
}

void logColor(int16 color) {
    label("color");
    printf(" %d\n", color);
}

/* Rows with the same span as the one above are only counted */
void logSpans(const int16 *spans, int16 top, int16 bottom) {
    int16 row, same = 0;
    const int16 *maxX = spans + 220;
    label("spans");
    printf(" %d-%d:", top, bottom);
    if (top >= 0 && bottom < 220) {
        for (row = top; row <= bottom; row++) {
            if (row > top && spans[row] == spans[row - 1] && maxX[row] == maxX[row - 1]) {
                same++;
                continue;
            }
            if (same) printf("*%d", same + 1);
            same = 0;
            printf(" %d-%d", spans[row], maxX[row]);
        }
        if (same) printf("*%d", same + 1);
    }
    printf("\n");
}

extern void FAR logSetPage1(void);
extern void FAR logSetPageN(void);
extern void FAR logSetCurPageSeg(void);
extern void FAR logGetCurPageSeg(void);
extern void FAR logDrawLine(void);
extern void FAR logSetDrawColor(void);
extern void FAR logSetColor(void);
extern void FAR logDirtyRect(void);
extern void FAR logNothing(void);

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
    SET_SLOT(0x21, gfx_setColor, logSetColor);
    SET_SLOT(0x22, gfx_nop22, logNothing);
    SET_SLOT(0x25, gfx_dirtyRect, logDirtyRect);
    SET_SLOT(0x28, gfx_dirtyRect2, logDirtyRect);
}

/* ===================================================================== */
/* Input                                                                   */
/* ===================================================================== */

static uint32 randomState;

static uint16 randomWord(void) {
    randomState = randomState * 1103515245L + 12345;
    return (uint16)(randomState >> 16);
}

/* From -limit to limit */
static int16 randomAround(int16 limit) {
    return (int16)(randomWord() % (2 * (uint16)limit + 1)) - limit;
}

static int16 randomBelowLimit(int16 limit) {
    return (int16)(randomWord() % (uint16)limit);
}

/* Values where a calculation is likely to go wrong */
static const int16 edgeValues[] = {0, 1, -1, 2, 255, 256, -256, 0x3fff, 0x4000, -0x4000, -0x4001, 0x7ffe, 0x7fff, -0x7fff, -0x7fff - 1};
#define EDGE_VALUES (sizeof(edgeValues) / sizeof(edgeValues[0]))

/* Now and then an extreme value, else one near the window, or any */
static int16 randomCoordinate(void) {
    switch (randomBelowLimit(8)) {
    case 0:
        return edgeValues[randomBelowLimit(EDGE_VALUES)];
    case 1:
        return (int16)randomWord();
    case 2:
        return randomAround(5000);
    default:
        return randomAround(500);
    }
}

/* The windows of the cockpit view, the full screen and one of the small displays */
static void setWindow(int16 number) {
    static const int16 windows[3][2] = {{319, 111}, {319, 199}, {87, 63}};
    clipMaxX = windows[number][0];
    clipMaxY = windows[number][1];
    viewCenterX = (clipMaxX + 1) / 2;
    viewCenterY = (clipMaxY + 1) / 2;
}

/* ===================================================================== */
/* Calculations                                                            */
/* ===================================================================== */

static void testTrigonometry(void) {
    int16 i, angle, line[8];
    beginTest("sine");
    for (i = 0; i < 512; i++) {
        beginCase();
        /* all entries of the table, with different fractions */
        angle = (i << 7) + (i * 37 & 0x7f);
        line[0] = angle;
        line[1] = sine(angle);
        line[2] = cosine(angle);
        printWords("angle, sine, cosine", line, 3);
    }

    beginTest("multiply");
    for (i = 0; i < EDGE_VALUES * EDGE_VALUES; i++) {
        beginCase();
        line[0] = edgeValues[i / EDGE_VALUES];
        line[1] = edgeValues[i % EDGE_VALUES];
        line[2] = fixedMulQ15Round(line[0], line[1]);
        line[3] = randomWord();
        line[4] = randomWord();
        line[5] = fixedMulQ15Round(line[3], line[4]);
        printWords("a, b, product", line, 6);
    }
}

static void testMatrices(void) {
    int16 i, a[9], b[9], result[9], terms[4];
    beginTest("matrix");
    for (i = 0; i < 200; i++) {
        beginCase();
        if (i < 64) { /* quarter turns */
            buildRotationMatrixFar(a, i << 14, (i >> 2) << 14, (i >> 4) << 14);
        } else {
            buildRotationMatrixFar(a, randomWord(), randomWord(), randomWord());
        }
        terms[0] = rotSinPitch;
        terms[1] = rotCosPitch;
        terms[2] = rotSinRoll;
        terms[3] = rotCosRoll;
        printWords("terms", terms, 4);
        printWords("matrix", a, 9);
        buildRotationMatrixFar(b, randomWord(), randomWord(), randomWord());
        multiplyMatrix3x3Far(a, b, result);
        printWords("product", result, 9);
    }
}

static int16 paddingX[8] = {0, 10, 40, 90, 180, 360, 720, 1450};
static int16 paddingY[8] = {0, 8, 30, 70, 150, 300, 600, 1200};

static void testCulling(void) {
    int16 i, result;
    beginTest("cull");
    curPaddingX = paddingX;
    curPaddingY = paddingY;
    for (i = 0; i < 600; i++) {
        beginCase();
        buildRotationMatrixFar(viewRotMatrix, randomWord(), randomWord(), randomWord());
        objSizeClass.word = randomBelowLimit(8);
        halfScaleRender = (char)(i & 1);
        cockpitVisible = i >> 1 & 1;
        result = transformAndCullObjectFar(randomAround(i < 300 ? 3000 : 32767), randomAround(3000), randomAround(3000));
        label("hidden");
        printf(" %d", result);
        if (!result) printf(" distance %d", objDistance);
        printf("\n");
    }
    halfScaleRender = 0;
    cockpitVisible = 0;
}

/* ===================================================================== */
/* Clipping, polygons and the horizon                                      */
/* ===================================================================== */

static void randomLine(void) {
    lineX1 = randomCoordinate();
    lineY1 = randomCoordinate();
    lineX2 = randomCoordinate();
    lineY2 = randomCoordinate();
    label("from");
    printf(" %d,%d %d,%d\n", lineX1, lineY1, lineX2, lineY2);
}

static void testLines(void) {
    int16 i;
    beginTest("line");
    for (i = 0; i < 1500; i++) {
        beginCase();
        setWindow(i % 3);
        randomLine();
        drawClipLineGlobal();
    }

    beginTest("edge");
    for (i = 0; i < 1500; i++) {
        beginCase();
        setWindow(i % 3);
        randomLine();
        resetScanlineSpans();
        clipAndRasterizeEdge();
        fillScanlineSpans();
    }
}

static void testPolygons(void) {
    int16 i, j, count, points[16];
    struct PageDesc page;
    beginTest("polygon");
    for (i = 0; i < 300; i++) {
        beginCase();
        setWindow(i % 3);
        count = 3 + randomBelowLimit(6);
        for (j = 0; j < count * 2; j++) points[j] = i < 150 ? randomAround(400) : randomCoordinate();
        printWords("points", points, count * 2);
        fillPolygon(i, count, points, i & 0xff);
    }

    beginTest("rectangle");
    memset(&page, 0, sizeof(page));
    for (i = 0; i < 40; i++) {
        beginCase();
        page.page = i & 3;
        page.color = i;
        page.bgColor = 99;
        j = randomBelowLimit(100);
        fillSpanRect(&page, randomBelowLimit(160), j, 160 + randomBelowLimit(160), j + randomBelowLimit(100));
    }
}

static void testHorizon(void) {
    int16 i;
    beginTest("horizon");
    for (i = 0; i < 700; i++) {
        beginCase();
        setWindow(i % 3);
        if (i < 64) {
            /* exactly level or upright, and close to it */
            buildRotationMatrixFar(viewRotMatrix, 0, ((i & 7) - 4) * 0x300, ((i >> 3) << 13) + (i & 1));
        } else {
            buildRotationMatrixFar(viewRotMatrix, randomWord(), i & 1 ? randomWord() : randomAround(0x1000), randomWord());
        }
        graphicsDetails = i % 5 % 3;
        extraScaleShift = (uint8)(randomBelowLimit(4) == 0 ? randomBelowLimit(4) : 0);
        halfScaleRender = (char)(randomBelowLimit(4) == 0);
        horizonGroundColor = (uint8)(i & 7);
        viewPosZ = randomWord();
        drawFlatHorizon(i & 15);
    }
    extraScaleShift = 0;
    halfScaleRender = 0;
    horizonGroundColor = 6;
}

/* ===================================================================== */
/* Models                                                                  */
/* ===================================================================== */

/*
 * A model starts with its size and the levels of detail. Then come the planes of its faces, the vertices, the edges
 * and the display list, see transformVertices, projectModelEdges and drawDisplayList in egmodel.asm.
 */
static uint8 modelBytes[4096];
static uint8 *modelEnd;

static void putByte(int16 value) {
    *modelEnd++ = (uint8)value;
}

static void putWord(int16 value) {
    putByte(value);
    putByte(value >> 8);
}

/* The planes that something belongs to. Above 16 planes the mask has 32 bits. */
static int16 planeCount;

static void putMask(uint32 mask) {
    putWord((int16)mask);
    if (planeCount > 16) putWord((int16)(mask >> 16));
}

#define SHARED_VERTICES 0x80
#define LOD_ENTRY 0x80
#define NO_NODE 0xff
#define DISPLAY_TREE 0xff

/* Corner n of a box has the x, y and z of side bit 0, 1 and 2 of n. Plane n is that of axis n / 2, on side n & 1. */
#define PLANE_OF(axis, side) (firstPlane + (axis) * 2 + (side))

/* A box, as a list or a tree of faces. The faces have a hole: a line instead, on one edge. */
static void putBox(int16 sizeX, int16 sizeY, int16 sizeZ, int16 firstPlane, int16 withTree, int16 shared, int16 flags) {
    int16 i, j, axis, side, edgeCount = 0;
    int16 edgeOf[8][3]; /* the edge from a corner along an axis */
    int16 size[3];
    int16 normal[3];
    int16 offsets[32];
    uint8 *offsetTable, *start;

    size[0] = sizeX;
    size[1] = sizeY;
    size[2] = sizeZ;
    planeCount = firstPlane + 6;
    putByte(planeCount | flags);
    for (i = 0; i < planeCount; i++) {
        normal[0] = normal[1] = normal[2] = 0;
        if (i < firstPlane) {
            /* a plane that nothing uses, but that is counted: visible or not */
            normal[i % 3] = 100 - i * 9;
            for (j = 0; j < 3; j++) putWord(normal[j]);
            putWord(50);
        } else {
            axis = (i - firstPlane) / 2;
            j = size[axis] > 127 ? 16 : 256;
            putWord(axis == 0 ? (i & 1) == (firstPlane & 1) ? -j : j : 0);
            putWord(axis == 1 ? (i & 1) == (firstPlane & 1) ? -j : j : 0);
            putWord(axis == 2 ? (i & 1) == (firstPlane & 1) ? -j : j : 0);
            putWord(size[axis] * j);
        }
    }

    putByte(8 | (shared ? SHARED_VERTICES : 0));
    for (i = 0; i < 8; i++) {
        putMask((1L << PLANE_OF(0, i & 1)) | (1L << PLANE_OF(1, i >> 1 & 1)) | (1L << PLANE_OF(2, i >> 2 & 1)));
        if (shared) {
            putByte(i + shared - 1);
        } else {
            for (axis = 0; axis < 3; axis++) putWord(i >> axis & 1 ? size[axis] : -size[axis]);
        }
    }

    putByte(12);
    for (axis = 0; axis < 3; axis++) {
        for (i = 0; i < 8; i++) {
            uint32 mask = 0;
            if (i >> axis & 1) continue;
            for (j = 0; j < 3; j++) {
                if (j != axis) mask |= 1L << PLANE_OF(j, i >> j & 1);
            }
            putMask(mask);
            putByte(i);
            putByte(i | 1 << axis);
            edgeOf[i][axis] = edgeOf[i | 1 << axis][axis] = edgeCount++;
        }
    }

    offsetTable = 0;
    if (withTree) {
        putByte(DISPLAY_TREE);
        putByte(firstPlane + 2); /* the root, with nodes on both sides */
        for (i = 0; i < planeCount; i++) {
            int16 front = NO_NODE, behind = NO_NODE;
            if (i == firstPlane + 2) {
                front = firstPlane;
                behind = firstPlane + 3;
            } else if (i == firstPlane || i == firstPlane + 3) {
                behind = i + 1;
            } else if (i == firstPlane + 4) {
                front = i + 1;
            }
            putByte(front);
            putByte(behind);
        }
        offsetTable = modelEnd;
        modelEnd += planeCount * 2;
        for (i = 0; i < planeCount; i++) putByte(i < firstPlane ? 0 : 2);
    } else {
        putByte(12);
    }

    start = modelEnd;
    for (i = 0; i < planeCount; i++) offsets[i] = 0;
    for (axis = 0; axis < 3; axis++) {
        int16 u = (axis + 1) % 3, v = (axis + 2) % 3;
        for (side = 0; side < 2; side++) {
            int16 corner = side << axis;
            offsets[PLANE_OF(axis, side)] = (int16)(modelEnd - start);
            putByte(1 | PLANE_OF(axis, side) << 3);
            putByte(4);
            putByte(edgeOf[corner][u]);
            putByte(edgeOf[corner | 1 << u][v]);
            putByte(edgeOf[corner | 1 << v][u]);
            putByte(edgeOf[corner][v]);
            /* one of the faces is not drawn */
            putByte(sizeX == 33 && axis == 1 ? 0xff : axis * 2 + side + 1);
            /* and a line on it */
            putByte(0);
            putMask(1L << PLANE_OF(axis, side));
            putByte(edgeOf[corner][u]);
            putByte(8 + axis);
        }
    }
    if (offsetTable) {
        for (i = 0; i < planeCount; i++) {
            offsetTable[i * 2] = (uint8)offsets[i];
            offsetTable[i * 2 + 1] = (uint8)(offsets[i] >> 8);
        }
    }
}

/* Where each of the models starts */
#define MODEL_COUNT 13
static uint8 *models[MODEL_COUNT];

static void startModel(int16 number, int16 sizeClass) {
    models[number] = modelEnd;
    putByte(sizeClass);
}

static void buildModels(void) {
    uint8 *lodStart;
    int16 i;
    modelEnd = modelBytes;

    startModel(0, 2);
    putBox(50, 50, 50, 0, 0, 0, MODELF_RAISED);
    startModel(1, 3);
    putBox(100, 40, 20, 0, 1, 0, MODELF_RAISED);
    startModel(2, 3); /* with a wide mask */
    putBox(33, 100, 60, 14, 0, 0, MODELF_RAISED);
    startModel(3, 4);
    putBox(120, 120, 10, 20, 1, 0, MODELF_RAISED);
    startModel(4, 3); /* on the ground */
    putBox(90, 90, 5, 0, 0, 0, 0);
    startModel(5, 1); /* shared vertices */
    putBox(80, 80, 80, 0, 0, 1, MODELF_RAISED);
    startModel(6, 2);
    putBox(60, 40, 90, 16, 1, 9, MODELF_RAISED);

    startModel(7, 1); /* two levels of detail: a box, and a point further away */
    lodStart = modelEnd;
    putByte(LOD_ENTRY | 2);
    putWord(0);
    putBox(30, 60, 60, 0, 0, 0, MODELF_RAISED);
    lodStart[1] = (uint8)(modelEnd - lodStart);
    lodStart[2] = (uint8)((modelEnd - lodStart) >> 8);
    putByte(MODELTYPE_POINT); /* no MODELF_RAISED, together those are a model that spins */
    putByte(11);

    startModel(8, 0); /* a point on the ground */
    putByte(MODELTYPE_POINT);
    putByte(5);
    startModel(9, 3);
    putByte(MODELTYPE_POINT_CLOUD);
    putByte(0);
    putByte(20);
    for (i = 0; i < 20; i++) putByte(i);

    /* the ones that spin: 0x60 and the axis, then the type of the model */
    startModel(10, 2);
    putByte(0x61);
    putBox(70, 10, 30, 0, 0, 0, MODELF_RAISED);
    startModel(11, 2);
    putByte(0x63);
    putBox(20, 100, 20, 0, 1, 0, MODELF_RAISED);

    startModel(12, 5); /* so large that parts of it are far to the side of a viewer next to it */
    putBox(1500, 900, 700, 0, 0, 0, MODELF_RAISED);

    if (modelEnd > modelBytes + sizeof(modelBytes)) {
        printf("modelBytes is too small\n");
    }
}

/* The shared vertices: 16 for the corners of two boxes, and some more for the points */
#define POOL_VERTICES 20
#define POOL_COORDS 8
static void buildVertexPool(void) {
    static const int16 values[POOL_COORDS] = {-80, 80, -60, 60, 0, 300, -200, 150};
    int16 i;
    for (i = 0; i < POOL_COORDS; i++) {
        pointVertPoolOfX[i] = values[i];
        ((int16 *)pointVertPoolOfY)[i] = values[i];
        ((int16 *)pointVertPoolOfZ)[i] = values[i];
    }
    for (i = 0; i < POOL_VERTICES; i++) {
        objectPointXSlots[i] = (uint8)(i < 8 ? i & 1 : i < 16 ? 2 + (i & 1)
                                                              : i - 12);
        objectPointYSlots[i] = (uint8)(i < 8 ? i >> 1 & 1 : i < 16 ? 2 + (i >> 1 & 1)
                                                                   : 19 - i);
        objectPointZSlots[i] = (uint8)(i < 8 ? i >> 2 & 1 : i < 16 ? 2 + (i >> 2 & 1)
                                                                   : i & 7);
    }
    coordCountX = coordCountY = coordCountZ = POOL_COORDS;
    sharedVertexCount = POOL_VERTICES;
}

/* Random objects in front of the camera, with every setting that the game changes. minDepth below 0 puts the viewer
 * between them. */
static void testScenes(const char *name, int16 scenes, int16 objects, int16 nearest, int16 farthest) {
    int16 i, j, number, distance, view[9], away[3];
    beginTest(name);
    curPaddingX = paddingX;
    curPaddingY = paddingY;
    for (i = 0; i < scenes; i++) {
        beginCase();
        setWindow(i % 3);
        graphicsDetails = randomBelowLimit(3);
        mapDetailLevel = randomBelowLimit(5);
        dacSupported = (uint8)(i & 1);
        cockpitVisible = i >> 1 & 1;
        halfScaleRender = (char)(randomBelowLimit(4) == 0);
        extraScaleShift = (uint8)(randomBelowLimit(4) == 0 ? randomBelowLimit(4) : 0);
        skipSharedVertices = (uint8)(randomBelowLimit(3) == 0);
        objColorBase = randomBelowLimit(8) == 0 ? 0x400 : 0;
        spinAngle = randomWord();
        insideObjectCount.word = 0;
        viewPosX = randomAround(8000);
        viewPosY = randomAround(8000);
        viewPosZ = i % 7 == 0 ? 0 : randomBelowLimit(600);
        buildRotationMatrixFar(viewRotMatrix, randomWord(), i & 1 ? randomAround(0x800) : randomWord(),
                               i & 2 ? 0 : randomWord());
        memcpy(view, viewRotMatrix, sizeof(view));
        if (!skipSharedVertices) rotateSharedVerticesFar();

        for (j = 0; j < objects; j++) {
            /* somewhere along the direction of the view, in the order x, z, y */
            distance = nearest + randomBelowLimit(farthest - nearest);
            away[0] = (int16)((int32)view[2] * distance >> 15) + randomAround(distance / 4 + 20);
            away[1] = (int16)((int32)view[5] * distance >> 15) + randomAround(distance / 4 + 20);
            away[2] = (int16)((int32)view[8] * distance >> 15) + randomAround(distance / 4 + 20);
            number = randomBelowLimit(MODEL_COUNT);
            if (number == 4 || number == 8) away[1] = -viewPosZ;
            drawOrQueueObject((char FAR *)models[number],
                              j % 3 == 0 ? 0 : randomWord(), j % 3 == 1 ? randomWord() : 0, j % 5 == 2 ? randomWord() : 0,
                              viewPosX + away[0], viewPosY + away[2], viewPosZ + away[1]);
        }
        if (i % 4 == 0) {
            /* two in the same place: the order in the queue decides */
            for (j = 0; j < 3; j++) {
                drawOrQueueObject((char FAR *)models[j], 0, 0, 0, viewPosX + away[0], viewPosY + away[2], viewPosZ + away[1]);
            }
        }
        label("queued");
        printf(" %d\n", sortedObjCount);
        renderSortedListFar();
        label("inside");
        printf(" %d\n", insideObjectCount.word);
    }
    graphicsDetails = 2;
    dacSupported = 0;
    halfScaleRender = 0;
    extraScaleShift = 0;
    skipSharedVertices = 0;
    objColorBase = 0;
}

/* At which distance a model changes to the next level of detail */
static void testLod(void) {
    int16 i;
    beginTest("lod");
    for (i = 0; i < 24; i++) {
        beginCase();
        extraScaleShift = (uint8)(i / 8);
        objDistance = (512 - 4 + (i & 7)) << extraScaleShift;
        modelStreamPtr = (char FAR *)(models[7] + 1);
        advanceModelPointerLod();
        label("skipped");
        printf(" %d\n", (int16)(modelStreamPtr - (char FAR *)models[7]));
    }
    extraScaleShift = 0;
}

/* The way that the map draws models, see drawMapTileObject(): it projects the vertices itself */
static void testMapModels(void) {
    static const int16 number[7] = {0, 1, 2, 3, 4, 10, 11};
    int16 i, vtx, maskSize, planes[2];
    beginTest("map");
    objHasRotation = 0;
    objShade = 0;
    objSizeClass.word = 0;
    for (i = 0; i < 280; i++) {
        beginCase();
        setWindow(i % 3);
        modelStreamPtr = (char FAR *)(models[number[i % 7]] + (i % 7 < 5 ? 1 : 2));
        objRelX = randomAround(600);
        objRelY = randomAround(600);
        objTransform[0] = randomAround(600);
        findVisiblePlanesFar();
        planes[0] = visiblePlanesLo;
        planes[1] = visiblePlanesHi;
        printWords("planes", planes, 2);

        maskSize = modelWidePlaneMasks ? 4 : 2;
        for (vtx = 0; vtx < 8; vtx++) {
            vtxScratch.vproj.in[vtx].div = 1000;
            vtxScratch.vproj.x.v[vtx] = viewCenterX + randomAround(i < 140 ? 100 : 800);
            vtxScratch.vproj.y.v[vtx] = viewCenterY + randomAround(i < 140 ? 100 : 800);
            if (i >= 210) vtxScratch.vproj.x.v[vtx] *= 1000L;
        }
        modelStreamPtr += 1 + 8 * (maskSize + 6);
        projectModelEdgesFar();
        drawModelDisplayList();
    }
}

int main(void) {
    static char outputBuffer[4096];
    setvbuf(stdout, outputBuffer, _IOFBF, sizeof(outputBuffer));
    randomState = 1;
    setupSlots();
    testTrigonometry();
    testMatrices();
    testCulling();
    testLines();
    testPolygons();
    testHorizon();
    buildModels();
    buildVertexPool();
    testScenes("far", 150, 6, 200, 4000);
    testScenes("near", 250, 6, 20, 400);
    testScenes("inside", 150, 4, -100, 100);
    testLod();
    testMapModels();
    testScenes("crowd", 10, 60, 200, 6000);
    printf("done\n");
    return 0;
}
