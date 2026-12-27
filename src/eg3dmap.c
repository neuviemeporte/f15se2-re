// seg000 optimized code (/Ot)
#include "eg3dcam.h"
#include "eg3dgrid.h"
#include "eg3dmap.h"
#include "eg3dproj.h"
#include "eg3dvp.h"
#include "egcode.h"
#include "egdata.h"
#include "egsphere.h"
#include "egtypes.h"
#include "offsets.h"
#include "pointers.h"
#include "log.h"
#include "slot.h"
#include "const.h"

#include "comm.h"

#include <dos.h>
#include <memory.h>
#include <conio.h>
#include <bios.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int16 g_tileEntryIdx;
static int16 tileSize;
static int16 g_gridMapDim;
static int16 g_mapOriginX;
static int16 g_mapOriginY;
static int16 g_modelOddBit;
static int16 g_mapLodIndex;

int16 unusedMapSettings[2] = {1, 0};
/* g_mapTileLodTable: LOD level selected per object pass, indexed by g_mapLodIndex (0..4) in
   the tile-object draw loop; feeds mapDetailLevel / process3dg. */
extern const int16 g_mapTileLodTable[5] = {3, 4, 2, 3, 4};

/* Private helpers for this translation unit. */
void drawMapTiles(int16 originX, int16 originY, int16 zoomShift);
void computeTileBounds(int16 *, int16 *, int16 *, int16 *);
void worldToTileIndex(int16, int16, int16 *, int16 *);
void drawMapTileObject(char FAR *, int16, int16);
void drawModelPoint(int16 x, int16 y);
void buildVertexSignMask(int16 screenX, int16 screenY);
void projectModelVertices(int16 screenX, int16 screenY);
int16 aspectScaleY(int16 screenY);

// ==== seg000:0x2fda ====

struct TileObject *findNearestTileObject(uint32 worldX, uint32 worldY) {
    // These locals keep single-letter names on purpose: MSC 5.1 hashes each
    // name to a fixed stack-frame slot, and this frame (18 scalars, with two
    // hash collisions and an int16-aliased-as-long scratch) only byte-matches the
    // original with this exact layout. Renaming to descriptive names shifts the
    // slots and breaks the match. See drawNearestTileObject() below for the same
    // algorithm with readable names. Legend:
    //   c = lod (detail level 1..2)      e = neighbour sample index 0..8
    //   m = scratch, aliased as long for scaleCoordToLod() (m & n hold the long)
    //   i = tileX     k = tileY          r = fracX     d = fracY  (query point)
    //   a = neighbour col delta          b = neighbour row delta
    //   o = baseDx    p = baseDy         (query point -> neighbour cell offset)
    //   n = tile block index (process3dg)    f = entry index within the block
    //   g = shape id/bits
    //   h = objDx     j = objDy          (query point -> candidate object)
    //   q = distance metric (best-so-far compare)    l = unused frame padding
    int16 p, q, a, r, b, c, d, e, f, g, h, i, j, k, l, m, n, o;

    foundTile.dist = 0x7fff;
    for (c = 1; c <= 2; c++) {
        for (e = 0; e < 9; e++) {
            *(int32 *)&m = scaleCoordToLod(c, worldX);
            i = *(uint32 *)&m >> 0xc;
            r = m & 0xfff;
            *(int32 *)&m = scaleCoordToLod(c, worldY);
            k = *(uint32 *)&m >> 0xc;
            d = m & 0xfff;
            a = g_neighborSampling.gridX[e];
            b = g_neighborSampling.gridY[e];
            o = g_neighborSampling.lut[a] - r + 0x800;
            p = g_neighborSampling.lut[b] - d + 0x800;
            n = process3dg(c, i += a, k += b);
            if (n != -1) {
                nextTileObj = terrainTileStarts[c][n];
                for (f = 0; matrix3dt[c][n] > f; f++) {
                    if (unitSideTable[nextTileObj->shape & 0x7f] != 0) {
                        h = o + nextTileObj->x;
                        j = nextTileObj->y + p;
                        q = abs(h) + abs(j);
                        if (c == 1) {
                            q >>= 2;
                        } else {
                            h <<= 2;
                            j <<= 2;
                        }
                        // BUGFIX: bit 0x80 is set for the tile type, so it is also seen in other cells that use the same
                        // tile. Nothing is found for those and g keeps the bit, which reads past the end of buf3d3 and
                        // stores a wrong foundTile.id. It should be masked with 0x7f.
                        g = nextTileObj->shape;
                        if ((nextTileObj->shape & 0x80) != 0 &&
                            lookupTileEntry(c, f, i, k) != 0) {
                            g = addedTileList[g_tileEntryIdx].shape;
                        }
                        if (q < foundTile.dist) {
                            g_modelStreamPtr = (char FAR *)(g_world3dData + buf3d3[g]);
                            if (*(int16 FAR *)g_modelStreamPtr != 0 ||
                                *((char FAR *)g_modelStreamPtr + 2) != 0 ||
                                g_render3DTiles != 0) {
                                foundTile.lod = (uint8)c;
                                foundTile.subIndex = (uint8)f;
                                foundTile.tileX = (uint8)i;
                                foundTile.tileY = (uint8)k;
                                foundTile.entry = nextTileObj;
                                foundTile.id = g;
                                foundTile.dist = q;
                                foundTile.x = worldX + (int32)h;
                                foundTile.y = worldY + (int32)j;
                            }
                        }
                    }
                    nextTileObj++;
                }
            }
        }
    }
    if (foundTile.dist != 0x7fff) {
        return &foundTile;
    }
    return 0;
}

// BUGFIX: there is no check for a full list. The 31st replaced object is written past the end of
// addedTileList, over the variables that follow it.
void addTileEntry(struct TileObject *rec, int16 value, char tag) {
    rec->shapeOff = value;
    rec->flag = tag;
    memcpy(&addedTileList[tileItemsUsed++], &rec->lod, 8);
    rec->entry->shape |= 0x80;
}

// ==== seg000:0x3266 ====
int16 lookupTileEntry(int16 lod, int16 subIndex, int16 tileX, int16 tileY) {
    for (g_tileEntryIdx = tileItemsUsed - 1; g_tileEntryIdx >= 0; g_tileEntryIdx--) {
        if (addedTileList[g_tileEntryIdx].lod == lod &&
            addedTileList[g_tileEntryIdx].subIndex == subIndex &&
            addedTileList[g_tileEntryIdx].tileX == tileX &&
            addedTileList[g_tileEntryIdx].tileY == tileY) {
            return addedTileList[g_tileEntryIdx].value;
        }
    }
    return 0;
}

void drawNearestTileObject(uint32 coord1, uint32 coord2, uint32 coord3) {
    int16 lodIdx, fracX, yOff, fracY, relX, objNum, relY, nearTileX, nearTileY, tileNum, offsetX;
    uint32 scaledPos;
    int16 unusedG;

    (void)unusedG;

    *(char *)&g_posVisibleFlag = 0;
    foundTile.dist = 0x7fff;
    lodIdx = 4;
    scaledPos = scaleCoordToLod(lodIdx, coord1);
    nearTileX = (int16)(scaledPos >> 12);
    fracX = (int16)scaledPos & 0xfff;
    scaledPos = scaleCoordToLod(lodIdx, coord2);
    nearTileY = (int16)(scaledPos >> 12);
    fracY = (int16)scaledPos & 0xfff;
    g_viewPosZ = (int16)scaleCoordToLod(lodIdx, coord3);
    offsetX = 0x800 - fracX;
    yOff = 0x800 - fracY;
    g_viewPosX = fracX - 0x800;
    g_viewPosY = fracY - 0x800;
    tileNum = process3dg(lodIdx, nearTileX, nearTileY);
    if (tileNum != -1) {
        nextTileObj = terrainTileStarts[lodIdx][tileNum];
        for (objNum = 1; objNum < matrix3dt[lodIdx][tileNum]; objNum++) {
            relX = nextTileObj->x + offsetX;
            relY = nextTileObj->y + yOff;
            g_objDistance = abs(relX) + abs(relY);
            if (foundTile.dist > g_objDistance) {
                foundTile.entry = nextTileObj;
                foundTile.dist = g_objDistance;
            }
            nextTileObj++;
        }
    }
    if (foundTile.dist != 0x7fff) {
        nextTileObj = foundTile.entry;
        g_modelStreamPtr = (char FAR *)(g_world3dData + buf3d3[foundTile.entry->shape]);
        g_objRelX = nextTileObj->x - g_viewPosX;
        g_objRelY = nextTileObj->y - g_viewPosY;
        g_objTransform[0] = nextTileObj->z - g_viewPosZ;
        FP_OFF(g_modelStreamPtr)
        ++;
        *(uint8 *)&g_objRenderMode = 0;
        g_objDistance = 0;
        advanceModelPointerLod();
        if (*g_modelStreamPtr & 0x40) {
            g_objHasRotation = 0;
            rotatePoint3dFar();
        }
    }
}

// ==== seg000:0x345e ====
void renderMapTerrain(const int16 *transform, int16 mapX, int16 mapY, int16 zoomShift) {
    int16 tmp0, tmp1;
    g_objShade = 0;
    setup3DTransform(transform, 0, 0, 0, 0, 0, 0, 0);
    gfx_setBlitOffset(gfx_calcRowAddr(transform[9], transform[7]));
    drawMapTiles(mapX, mapY, zoomShift);
    rasterize3DWorld();
}

// ==== seg000:0x51f9 ====

void drawMapTiles(int16 originX, int16 originY, int16 zoomShift) {
    int16 dotY, endY, minTileX, objNum, minTileY, tileNum, gridRow, col, dotX, endX;
    g_mapOriginX = originX >> (char)zoomShift;
    g_mapOriginY = originY >> (char)zoomShift;
    for (g_mapLodIndex = 4; g_mapLodIndex >= 0; g_mapLodIndex--) {
        mapDetailLevel = g_mapTileLodTable[g_mapLodIndex];
        g_modelOddBit = (g_mapLodIndex <= 1) ? 0x40 : 0;
        tacmapZoomShiftBits = zoomShift - mapDetailLevel * 2 + 8;
        tileSize = 0x1000 >> (char)tacmapZoomShiftBits;
        if (tileSize > 16) {
            g_gridMapDim = 4 << (8 - (char)mapDetailLevel * 2);
            computeTileBounds(&minTileX, &endX, &minTileY, &endY);
            for (gridRow = minTileY; gridRow <= endY; gridRow++) {
                for (col = minTileX; col <= endX; col++) {
                    dotX = col * tileSize - g_mapOriginX + (tileSize >> 1);
                    dotY = gridRow * tileSize - g_mapOriginY + (tileSize >> 1);
                    tileNum = process3dg(mapDetailLevel, col, gridRow);
                    if (tileNum != -1) {
                        nextTileObj = terrainTileStarts[mapDetailLevel][tileNum];
                        for (objNum = 0; matrix3dt[mapDetailLevel][tileNum] > objNum; objNum++) {
                            if (nextTileObj->z == 0) {
                                // BUGFIX: shape needs & 0x7f, as in projectObjects(). Bit 0x80 is set once something in
                                // this type of tile has been destroyed, and then this reads past the end of buf3d3.
                                g_modelStreamPtr = (char FAR *)(g_world3dData + buf3d3[nextTileObj->shape]);
                                drawMapTileObject(g_modelStreamPtr,
                                                  (nextTileObj->x >> (char)tacmapZoomShiftBits) + dotX,
                                                  (nextTileObj->y >> (char)tacmapZoomShiftBits) + dotY);
                            }
                            nextTileObj++;
                        }
                    }
                }
            }
        }
    }
}

// ==== seg000:0x3638 ====
void computeTileBounds(int16 *minTileX, int16 *maxTileX, int16 *minTileY, int16 *maxTileY) {
    worldToTileIndex(0, 0, minTileX, minTileY);
    if (*minTileX < 0) {
        *minTileX = 0;
    }
    if (*minTileY < 0) {
        *minTileY = 0;
    }
    worldToTileIndex(g_clipMaxX, g_clipMaxY, maxTileX, maxTileY);
    if (*maxTileX >= g_gridMapDim) {
        *maxTileX = g_gridMapDim - 1;
    }
    if (*maxTileY >= g_gridMapDim) {
        *maxTileY = g_gridMapDim - 1;
    }
}

// ==== seg000:0x3694 ====
void worldToTileIndex(int16 worldX, int16 worldY, int16 *outCol, int16 *outRow) {
    *outCol = (worldX - g_viewCenterX + g_mapOriginX) / tileSize;
    *outRow = ((worldY - g_viewCenterY) * 4 / 3 + g_mapOriginY) / tileSize;
}

// ==== seg000:0x36d2 ====
void drawMapTileObject(char FAR *modelData, int16 screenX, int16 screenY) {
    *(char FAR **)&g_modelStreamPtr = modelData;
    g_modelStreamPtr++;
    g_objDistance = 0;
    advanceModelPointerLod();
    if (mapDetailLevel >= 3) {
        if ((**(char FAR **)&g_modelStreamPtr & 0x40) != g_modelOddBit)
            return;
    }
    switch ((uint16)(uint8) * *(char FAR **)&g_modelStreamPtr & 0x3f) {
    case 0x3e:
        return;
    case 0x3f:
#ifdef BUGFIX
        drawModelPoint(screenX, screenY);
#else
        drawModelPoint();
#endif
        return;
    }
    buildVertexSignMask(screenX, screenY);
    projectModelVertices(screenX, screenY);
    projectModelEdgesFar();
    drawModelDisplayList();
}

// ==== seg000:0x374a ====
void drawModelPoint(int16 x, int16 y) {
    g_lineX2 = g_lineX1 = x + g_viewCenterX;
    g_lineY2 = g_lineY1 = -y + g_viewCenterY;
    ++g_modelStreamPtr;
    gfx_setColor((uint8)*g_modelStreamPtr++);
    drawClipLineGlobal();
}

// ==== seg000:0x378e ====
void buildVertexSignMask(int16 screenX, int16 screenY) {
    int16 edgeIdx;
    int32 vertexMask;
    vertexMask = 1L;
    g_modelEdgeCount = (int16)(uint8)(*((*(char FAR **)&g_modelStreamPtr)++)) & 0x1f;
    g_vtxSignMaskLo = -1;
    g_vtxSignMaskHi = -1;
    *(char *)&g_modelWideVtxFlag = (g_modelEdgeCount > 16) ? 1 : 0;
    edgeIdx = 0;
    while (edgeIdx < g_modelEdgeCount) {
        g_modelStreamPtr += 4;
        if (*(*(int16 FAR **)&g_modelStreamPtr)++ < 0) {
            /* Lo:Hi are an adjacent int16 pair forming one 32-bit sign mask;
             * access as int32 — native `long` would over-read 4 bytes past Hi. */
            *(int32 *)&g_vtxSignMaskLo ^= vertexMask;
        }
        g_modelStreamPtr += 2;
        vertexMask <<= 1;
        edgeIdx++;
    }
}

// ==== seg000:0x3816 ====
void projectModelVertices(int16 screenX, int16 screenY) {
    int16 vtxIdx, packed, vertexData, screenVtxX, screenVtxY;
    packed = (int16)(uint8) * *(char FAR **)&g_modelStreamPtr & 0x80;
    g_modelVtxCount = (int16)(uint8)(*(*(char FAR **)&g_modelStreamPtr)++) & 0x7F;
    for (vtxIdx = 0; vtxIdx < g_modelVtxCount; vtxIdx++) {
        g_modelStreamPtr += (uint8)g_modelWideVtxFlag * 2 + 2;
        if (packed != 0) {
            vertexData = (int16)(uint8)(*(*(char FAR **)&g_modelStreamPtr)++);
            screenVtxX = (g_shapeVertValuesX[objectPointXSlots[vertexData]] >> tacmapZoomShiftBits) + screenX;
            screenVtxY = (((int16 *)g_modelCornerYTable)[objectPointYSlots[vertexData]] >> tacmapZoomShiftBits) + screenY;
        } else {
            screenVtxX = (*(*(int16 FAR **)&g_modelStreamPtr)++ >> tacmapZoomShiftBits) + screenX;
            screenVtxY = (*(*(int16 FAR **)&g_modelStreamPtr)++ >> tacmapZoomShiftBits) + screenY;
            g_modelStreamPtr += 2;
        }
        vtxScratch.vproj.in[vtxIdx].num = 1;
        vtxScratch.vproj.in[vtxIdx].div = 1;
        vtxScratch.vproj.x.v[vtxIdx] = screenVtxX + g_viewCenterX;
        vtxScratch.vproj.y.v[vtxIdx] = -aspectScaleY(screenVtxY) + g_viewCenterY;
    }
}

// ==== seg000:0x3922 ====
int16 aspectScaleY(int16 screenY) {
    return screenY - (screenY >> 2);
}

// ==== seg000:0x3932 ====
void setup3DTransform(const int16 *model, int16 angleX, int16 angleY, int16 angleZ, int16 posX, int16 posY, int16 posZ, int16 renderScene) {
    setupViewport(model);
    setViewRotation(angleX, angleY, angleZ);
    setViewPosition(posX, posY, posZ);
    if (renderScene != 0) {
        g_posVisibleFlag = 0;
        if (g_currentDetailValue == DETAIL_LOW) {
            g_offscreenRender = 1;
        }
        if (g_offscreenRender == 0) {
            transformModelVerticesFar();
        }
#ifdef DEBUG
        {
            uint32 spins = 0;
            while (g_frameSyncPending != 0) {
                if (++spins > 3000000UL) {
                    LogWarn(("13932: SPIN TIMEOUT - timer ISR not clearing 378EE"));
                    g_frameSyncPending = 0;
                    break;
                }
            }
        }
#else
        while (g_frameSyncPending != 0);
#endif
        drawProjectionSphere(model[2]);
    }
    g_sortedObjCount = 0;
    g_spinAngle -= 0x3000 / g_frameRateScaling;
}

// ==== seg000:0x39aa ====
void rasterize3DWorld(void) {
    renderSortedListFar();
    gfx_setBlitOffset2();
    gfx_nop23();
    g_offscreenRender = 0;
}

// ==== seg000:0x3a6c ====
