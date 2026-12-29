/* eg3dmap.c - map objects (finding, replacing and hitting them), the terrain of the map displays, and drawing a 3D scene */
#include "eg3dcam.h"
#include "eg3dgrid.h"
#include "eg3dmap.h"
#include "eg3dproj.h"
#include "eg3dvp.h"
#include "egcode.h"
#include "egdata.h"
#include "egskygnd.h"
#include "egtypes.h"
#include "log.h"
#include "slot.h"

#include "comm.h"

#include <dos.h>
#include <memory.h>
#include <bios.h>
#include <stdlib.h>
#include <string.h>

int16 tileItemsUsed;
int16 tacmapZoomShiftBits;

static int16 addedTileIdx;
static int16 tileSize;
static int16 tilesPerSide;
static int16 mapPixelX;
static int16 mapPixelY;
static int16 lodBit;
static int16 passNo;

int16 unusedMapSettings[2] = {1, 0};
/* mapTileLodTable: LOD level selected per object pass, indexed by passNo (0..4) in
   the tile-object draw loop; feeds mapDetailLevel / lookupGridCell. */
const int16 mapTileLodTable[5] = {3, 4, 2, 3, 4};

/* Private helpers for this translation unit. */
void drawMapTiles(int16 originX, int16 originY, int16 zoomShift);
void computeTileBounds(int16 *, int16 *, int16 *, int16 *);
void screenToTileIndex(int16, int16, int16 *, int16 *);
void drawMapTileObject(char FAR *, int16, int16);
void drawModelPoint(int16 x, int16 y);
void findPlanesFacingUp(int16 screenX, int16 screenY);
void projectModelVertices(int16 screenX, int16 screenY);
int16 aspectScaleY(int16 screenY);

struct TileObject *findNearestTileObject(uint32 worldX, uint32 worldY) {
    /* In the order of the stack, which follows the hashes of the names (see tools/msc_hash.py). */
    int16 offsetX, tileNum;
    uint32 scaledPos;
    int16 gridRow, relY, tileCol, relX, curShape, entryIdx, ringIdx, fracY, lodIdx, fracX, gridDy, tileDist, gridDx, offsetY;

    hitTileObject.dist = 0x7fff;
    for (lodIdx = 1; lodIdx <= 2; lodIdx++) {
        for (ringIdx = 0; ringIdx < 9; ringIdx++) {
            scaledPos = scaleCoordToLod(lodIdx, worldX);
            tileCol = scaledPos >> 12;
            fracX = scaledPos & 0xfff;
            scaledPos = scaleCoordToLod(lodIdx, worldY);
            gridRow = scaledPos >> 12;
            fracY = scaledPos & 0xfff;
            gridDx = neighborX[ringIdx];
            gridDy = neighborY[ringIdx];
            offsetX = neighborOffset[gridDx + 2] - fracX + 0x800;
            offsetY = neighborOffset[gridDy + 2] - fracY + 0x800;
            tileNum = lookupGridCell(lodIdx, tileCol += gridDx, gridRow += gridDy);
            if (tileNum != -1) {
                nextTileObj = terrainTileStarts[lodIdx][tileNum];
                for (entryIdx = 0; entryIdx < tileObjectCounts[lodIdx][tileNum]; entryIdx++) {
                    if (unitSideTable[nextTileObj->shape & OBJECT_ID_MASK] != 0) {
                        relX = offsetX + nextTileObj->x;
                        relY = nextTileObj->y + offsetY;
                        tileDist = abs(relX) + abs(relY);
                        if (lodIdx == 1) {
                            tileDist >>= 2;
                        } else {
                            relX <<= 2;
                            relY <<= 2;
                        }
                        // BUGFIX: TILESHAPE_REPLACED is set for the tile type, so it is also seen in other cells that use the same
                        // tile. Nothing is found for those and curShape keeps the bit, which reads past the end of regionShapeOffsets and
                        // stores a wrong hitTileObject.id. It should be masked with OBJECT_ID_MASK.
                        curShape = nextTileObj->shape;
                        if ((nextTileObj->shape & TILESHAPE_REPLACED) != 0 &&
                            findReplacedTileObject(lodIdx, entryIdx, tileCol, gridRow) != 0) {
                            curShape = addedTileList[addedTileIdx].shape;
                        }
                        if (tileDist < hitTileObject.dist) {
                            modelStreamPtr = world3dData + regionShapeOffsets[curShape];
                            if (*(int16 FAR *)modelStreamPtr != 0 ||
                                *(modelStreamPtr + 2) != 0 ||
                                render3DTiles != 0) {
                                hitTileObject.lod = (uint8)lodIdx;
                                hitTileObject.subIndex = (uint8)entryIdx;
                                hitTileObject.tileX = (uint8)tileCol;
                                hitTileObject.tileY = (uint8)gridRow;
                                hitTileObject.entry = nextTileObj;
                                hitTileObject.id = curShape;
                                hitTileObject.dist = tileDist;
                                hitTileObject.x = worldX + (int32)relX;
                                hitTileObject.y = worldY + (int32)relY;
                            }
                        }
                    }
                    nextTileObj++;
                }
            }
        }
    }
    if (hitTileObject.dist != 0x7fff) {
        return &hitTileObject;
    }
    return 0;
}

// BUGFIX: there is no check for a full list. The 31st replaced object is written past the end of
// addedTileList, over the variables that follow it.
void replaceTileObject(struct TileObject *rec, int16 value, char tag) {
    rec->shapeOff = value;
    rec->flag = tag;
    memcpy(&addedTileList[tileItemsUsed++], &rec->lod, 8);
    rec->entry->shape |= TILESHAPE_REPLACED;
}

int16 findReplacedTileObject(int16 lod, int16 subIndex, int16 tileX, int16 tileY) {
    for (addedTileIdx = tileItemsUsed - 1; addedTileIdx >= 0; addedTileIdx--) {
        if (addedTileList[addedTileIdx].lod == lod &&
            addedTileList[addedTileIdx].subIndex == subIndex &&
            addedTileList[addedTileIdx].tileX == tileX &&
            addedTileList[addedTileIdx].tileY == tileY) {
            return addedTileList[addedTileIdx].value;
        }
    }
    return 0;
}

void testInsideNearestObject(uint32 worldX, uint32 worldY, uint32 worldZ) {
    int16 offsetX, tileNum;
    uint32 scaledPos;
    int16 gridRow, relY, tileCol, relX, entryIdx, ringIdx, fracY, lodIdx, fracX, offsetY;

    /* Likely left over from findNearestTileObject(). Here only the current tile is searched. */
    (void)ringIdx;

    insideObjectCount.lo = 0;
    hitTileObject.dist = 0x7fff;
    lodIdx = 4;
    scaledPos = scaleCoordToLod(lodIdx, worldX);
    tileCol = (int16)(scaledPos >> 12);
    fracX = scaledPos & 0xfff;
    scaledPos = scaleCoordToLod(lodIdx, worldY);
    gridRow = (int16)(scaledPos >> 12);
    fracY = scaledPos & 0xfff;
    viewPosZ = (int16)scaleCoordToLod(lodIdx, worldZ);
    offsetX = 0x800 - fracX;
    offsetY = 0x800 - fracY;
    viewPosX = fracX - 0x800;
    viewPosY = fracY - 0x800;
    tileNum = lookupGridCell(lodIdx, tileCol, gridRow);
    if (tileNum != -1) {
        nextTileObj = terrainTileStarts[lodIdx][tileNum];
        // BUGFIX: this counts from 1 but starts at the first object, so the last one is never tested. The first is
        // the ground, but in most tiles with mountains the last is one of them, and can be flown through.
        for (entryIdx = 1; entryIdx < tileObjectCounts[lodIdx][tileNum]; entryIdx++) {
            relX = nextTileObj->x + offsetX;
            relY = nextTileObj->y + offsetY;
            objDistance = abs(relX) + abs(relY);
            if (hitTileObject.dist > objDistance) {
                hitTileObject.entry = nextTileObj;
                hitTileObject.dist = objDistance;
            }
            nextTileObj++;
        }
    }
    if (hitTileObject.dist != 0x7fff) {
        nextTileObj = hitTileObject.entry;
        modelStreamPtr = world3dData + regionShapeOffsets[hitTileObject.entry->shape];
        objRelX = nextTileObj->x - viewPosX;
        objRelY = nextTileObj->y - viewPosY;
        objTransform[0] = nextTileObj->z - viewPosZ;
        modelStreamPtr++;
        objSizeClass.lo = 0;
        objDistance = 0;
        advanceModelPointerLod();
        if (*modelStreamPtr & MODELF_RAISED) {
            objHasRotation = 0;
            findVisiblePlanesFar();
        }
    }
}

void renderMapTerrain(const struct PageDesc *viewParams, int16 mapX, int16 mapY, int16 zoomShift) {
    int16 tmp0, tmp1;
    objShade = 0;
    beginScene(viewParams, 0, 0, 0, 0, 0, 0, 0);
    gfx_setBlitOffset(gfx_calcRowAddr(viewParams->clipLeft, viewParams->clipTop));
    drawMapTiles(mapX, mapY, zoomShift);
    drawQueuedObjects();
}

void drawMapTiles(int16 originX, int16 originY, int16 zoomShift) {
    int16 dotY, endY, minTileX, objNum, minTileY, tileNum, gridRow, col, dotX, endX;
    mapPixelX = originX >> zoomShift;
    mapPixelY = originY >> zoomShift;
    for (passNo = 4; passNo >= 0; passNo--) {
        mapDetailLevel = mapTileLodTable[passNo];
        lodBit = (passNo <= 1) ? MODELF_RAISED : 0;
        tacmapZoomShiftBits = zoomShift - mapDetailLevel * 2 + 8;
        tileSize = 0x1000 >> tacmapZoomShiftBits;
        if (tileSize > 16) {
            tilesPerSide = 4 << (8 - mapTileLodTable[passNo] * 2);
            computeTileBounds(&minTileX, &endX, &minTileY, &endY);
            for (gridRow = minTileY; gridRow <= endY; gridRow++) {
                for (col = minTileX; col <= endX; col++) {
                    dotX = col * tileSize - mapPixelX + (tileSize >> 1);
                    dotY = gridRow * tileSize - mapPixelY + (tileSize >> 1);
                    tileNum = lookupGridCell(mapDetailLevel, col, gridRow);
                    if (tileNum != -1) {
                        nextTileObj = terrainTileStarts[mapDetailLevel][tileNum];
                        for (objNum = 0; objNum < tileObjectCounts[mapDetailLevel][tileNum]; objNum++) {
                            if (nextTileObj->z == 0) {
                                // BUGFIX: shape needs & OBJECT_ID_MASK, as in drawTerrainObjects(). TILESHAPE_REPLACED is set once something in
                                // this type of tile has been destroyed, and then this reads past the end of regionShapeOffsets.
                                modelStreamPtr = world3dData + regionShapeOffsets[nextTileObj->shape];
                                drawMapTileObject(modelStreamPtr,
                                                  (nextTileObj->x >> tacmapZoomShiftBits) + dotX,
                                                  (nextTileObj->y >> tacmapZoomShiftBits) + dotY);
                            }
                            nextTileObj++;
                        }
                    }
                }
            }
        }
    }
}

void computeTileBounds(int16 *minTileX, int16 *maxTileX, int16 *minTileY, int16 *maxTileY) {
    screenToTileIndex(0, 0, minTileX, minTileY);
    if (*minTileX < 0) {
        *minTileX = 0;
    }
    if (*minTileY < 0) {
        *minTileY = 0;
    }
    screenToTileIndex(clipMaxX, clipMaxY, maxTileX, maxTileY);
    if (*maxTileX >= tilesPerSide) {
        *maxTileX = tilesPerSide - 1;
    }
    if (*maxTileY >= tilesPerSide) {
        *maxTileY = tilesPerSide - 1;
    }
}

void screenToTileIndex(int16 screenX, int16 screenY, int16 *outCol, int16 *outRow) {
    *outCol = (screenX - viewCenterX + mapPixelX) / tileSize;
    *outRow = ((screenY - viewCenterY) * 4 / 3 + mapPixelY) / tileSize;
}

void drawMapTileObject(char FAR *modelData, int16 screenX, int16 screenY) {
    modelStreamPtr = modelData;
    modelStreamPtr++;
    objDistance = 0;
    advanceModelPointerLod();
    if (mapDetailLevel >= 3) {
        if ((*modelStreamPtr & MODELF_RAISED) != lodBit)
            return;
    }
    switch ((uint8)*modelStreamPtr & MODELTYPE_MASK) {
    case MODELTYPE_POINT_CLOUD:
        return;
    case MODELTYPE_POINT:
        // BUGFIX: the original leaves out the arguments, so where the point is drawn depends on what happens to be on
        // the stack.
#ifdef BUGFIX
        drawModelPoint(screenX, screenY);
#else
        drawModelPoint();
#endif
        return;
    }
    findPlanesFacingUp(screenX, screenY);
    projectModelVertices(screenX, screenY);
    projectModelEdgesFar();
    drawModelDisplayList();
}

void drawModelPoint(int16 x, int16 y) {
    lineX2 = lineX1 = x + viewCenterX;
    lineY2 = lineY1 = -y + viewCenterY;
    ++modelStreamPtr;
    gfx_setColor((uint8)*modelStreamPtr++);
    drawClipLineGlobal();
}

void findPlanesFacingUp(int16 screenX, int16 screenY) {
    int16 edgeIdx;
    int32 vertexMask;
    vertexMask = 1L;
    modelPlaneCount = (uint8)*modelStreamPtr++ & 0x1f;
    visiblePlanesLo = -1;
    visiblePlanesHi = -1;
    modelWidePlaneMasks = (modelPlaneCount > 16) ? 1 : 0;
    for (edgeIdx = 0; edgeIdx < modelPlaneCount; edgeIdx++) {
        modelStreamPtr += 4;
        if (*(*(int16 FAR **)&modelStreamPtr)++ < 0) {
            /* Lo:Hi are an adjacent int16 pair forming one 32-bit sign mask;
             * access as int32 — native `long` would over-read 4 bytes past Hi. */
            *(int32 *)&visiblePlanesLo ^= vertexMask;
        }
        modelStreamPtr += 2;
        vertexMask <<= 1;
    }
}

void projectModelVertices(int16 screenX, int16 screenY) {
    int16 vtxIdx, packed, vertexData, screenVtxX, screenVtxY;
    packed = (uint8)*modelStreamPtr & MODELF_SHARED_VERTICES;
    modelVtxCount = (uint8)*modelStreamPtr++ & 0x7F;
    for (vtxIdx = 0; vtxIdx < modelVtxCount; vtxIdx++) {
        modelStreamPtr += modelWidePlaneMasks * 2 + 2;
        if (packed != 0) {
            vertexData = (uint8)*modelStreamPtr++;
            screenVtxX = (pointVertPoolOfX[objectPointXSlots[vertexData]] >> tacmapZoomShiftBits) + screenX;
            screenVtxY = (pointVertPoolOfY[objectPointYSlots[vertexData]] >> tacmapZoomShiftBits) + screenY;
        } else {
            screenVtxX = (*(*(int16 FAR **)&modelStreamPtr)++ >> tacmapZoomShiftBits) + screenX;
            screenVtxY = (*(*(int16 FAR **)&modelStreamPtr)++ >> tacmapZoomShiftBits) + screenY;
            modelStreamPtr += 2;
        }
        vtxScratch.vproj.in[vtxIdx].num = 1;
        vtxScratch.vproj.in[vtxIdx].div = 1;
        vtxScratch.vproj.x.v[vtxIdx] = screenVtxX + viewCenterX;
        vtxScratch.vproj.y.v[vtxIdx] = -aspectScaleY(screenVtxY) + viewCenterY;
    }
}

int16 aspectScaleY(int16 screenY) {
    return screenY - (screenY >> 2);
}

void beginScene(const struct PageDesc *viewParams, int16 heading, int16 pitch, int16 bank, int16 posX, int16 posY, int16 posZ, int16 renderScene) {
    setupViewport(viewParams);
    setViewRotation(heading, pitch, bank);
    setViewPosition(posX, posY, posZ);
    if (renderScene != 0) {
        insideObjectCount.word = 0;
        if (graphicsDetails == DETAIL_LOW) {
            skipSharedVertices = 1;
        }
        if (skipSharedVertices == 0) {
            rotateSharedVerticesFar();
        }
#ifdef DEBUG
        {
            uint32 spins = 0;
            while (frameSyncPending != 0) {
                if (++spins > 3000000UL) {
                    LogWarn(("beginScene: SPIN TIMEOUT - timer ISR not clearing frameSyncPending"));
                    frameSyncPending = 0;
                    break;
                }
            }
        }
#else
        while (frameSyncPending != 0);
#endif
        drawHorizonGradient(viewParams->color);
    }
    sortedObjCount = 0;
    spinAngle -= 0x3000 / framesPerSecond;
}

void drawQueuedObjects(void) {
    renderSortedListFar();
    gfx_setBlitOffset2();
    gfx_nop23();
    skipSharedVertices = 0;
}
