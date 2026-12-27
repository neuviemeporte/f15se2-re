// seg000 debug code (/Zi)
#include "eg3dcam.h"
#include "eg3dgrid.h"
#include "eg3dmap.h"
#include "eg3dproj.h"
#include "egcode.h"
#include "egdata.h"
#include "egtypes.h"
#include "offsets.h"
#include "pointers.h"
#include "log.h"
#include "slot.h"
#include "const.h"
#include "comm.h"

#include <dos.h>
#include <conio.h>
#include <bios.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* The object being drawn, relative to the camera */
static int16 objLocalX;
static int16 objLocalY;
static int16 objLocalZ;

/* Projection vertex-offset table for lookupGridCell LOD expansion (eg3dproj),
   nine entries for each direction. The high detail loop takes 15, so it reads on into the next one. */
extern const int16 dirGridOffsets[192] = {
    -1, 1, 0, -1, 1, 0, -1, 1, 0, 2, 1, 2,
    0, 2, 1, 0, 1, 0, 2, 2, 2, 1, 1, 1,
    0, 0, 0, 2, 2, 1, 2, 0, 1, 1, 0, 0,
    1, -1, 0, 1, -1, 0, 1, -1, 0, -2, -1, -2,
    0, -2, -1, 0, -1, 0, -2, -2, -2, -1, -1, -1,
    0, 0, 0, -2, -2, -1, -2, 0, -1, -1, 0, 0,
    -2, 2, -1, 1, 0, -2, 2, -1, 1, 0, -2, 2,
    -1, 1, 0, 2, 1, 2, 0, 2, 1, -1, 2, 0,
    1, -2, 2, -1, 1, 0, 2, 2, 2, 2, 2, 1,
    1, 1, 1, 1, 0, 0, 0, 0, 0, 2, 2, 1,
    2, 0, 1, 2, -1, 1, 0, 2, -2, 1, -1, 0,
    2, -2, 1, -1, 0, 2, -2, 1, -1, 0, 2, -2,
    1, -1, 0, -2, -1, -2, 0, -2, -1, 1, -2, 0,
    -1, 2, -2, 1, -1, 0, -2, -2, -2, -2, -2, -1,
    -1, -1, -1, -1, 0, 0, 0, 0, 0, -2, -2, -1,
    -2, 0, -1, -2, 1, -1, -2, 2, -1, 1, 0, 0};
#define DIR_GRID ((const int16(*)[9])dirGridOffsets)

struct NeighborSampling neighborSampling = {
    {-1, 1, 1, -1, 0, 1, 0, -1, 0},
    {1, 1, -1, -1, 1, 0, -1, 0, 0, -8192, -4096},
    {0, 0x1000, 0x2000}};
/* lodEnabled: per-LOD enable flag for the secondary 3D grid, indexed by LOD
   level (0..4); every level is enabled. */
extern const int16 lodEnabled[5] = {1, 1, 1, 1, 1};
int16 objColorBase = 0;

/* From egscene.asm. Declaring it in egcode.h changes the order of uninitialised variables. */
int16 FAR transformAndCullObjectFar(int16, int16, int16);

void drawTerrainObjects(int16 heading, int16 pitch, int32 worldX, int32 worldY, int32 worldZ) {
    uint16 facingOctant;
    int16 ofsX, ofsY, itemIdx, fracX, unusedA, ringIdx, tileX, tileY, unusedJ;
    uint32 scaled;
    int16 fracY, tileNum;

    (void)unusedA;
    (void)unusedJ;

    projectedViewpoint.x = worldX;
    projectedViewpoint.y = worldY;
    projectedViewpoint.z = worldZ;
    worldX = projectedViewpoint.x;
    worldY = projectedViewpoint.y;
    worldZ = projectedViewpoint.z;
    facingOctant = (uint16)(-heading + 0x1000) >> 13;
    mapDetailLevel = (graphicsDetails != DETAIL_LOW) ? 4 : 3;
    /* The start value needs its own line: relocations are ordered per 52 lines with code. */
    for (; mapDetailLevel >= 1; mapDetailLevel--) {
        if (lodEnabled[mapDetailLevel] != 0) {
            scaled = scaleCoordToLod(mapDetailLevel, worldX);
            tileX = scaled >> 12;
            fracX = scaled & 0xfff;
            scaled = scaleCoordToLod(mapDetailLevel, worldY);
            tileY = scaled >> 12;
            fracY = scaled & 0xfff;
            scaled = scaleCoordToLod(mapDetailLevel, worldZ);
            if (scaled < 0x7fff) {
                objLocalZ = (int16)((scaled < 2UL) ? 2UL : scaled);
                for (ringIdx = 0;; ringIdx++) {
                    if (mapDetailLevel == 4 && graphicsDetails >= DETAIL_HIGH) {
                        if (ringIdx == 15) {
                            break;
                        }
                        ofsX = DIR_GRID[facingOctant][ringIdx];
                        ofsY = DIR_GRID[(facingOctant + 2) & 7][ringIdx];
                        objLocalX = fracX - (ofsX << 12) - 0x800;
                        objLocalY = fracY - (ofsY << 12) - 0x800;
                        objSizeClass = 7;
                        if (transformAndCullObjectFar(-objLocalX, -objLocalY, -objLocalZ) != 0) {
                            goto next_iter;
                        }
                    } else {
                        if (ringIdx == 9) {
                            break;
                        }
                        if (mapDetailLevel != 4 && graphicsDetails < DETAIL_HIGH && ringIdx < 4) {
                            goto next_iter;
                        }
                        if (pitch < (int16)0xd555) {
                            ofsX = neighborSampling.gridX[ringIdx];
                            ofsY = neighborSampling.gridY[ringIdx];
                        } else {
                            ofsX = DIR_GRID[facingOctant][ringIdx];
                            ofsY = DIR_GRID[(facingOctant + 2) & 7][ringIdx];
                        }
                        objLocalX = fracX - (ofsX << 12) - 0x800;
                        objLocalY = fracY - (ofsY << 12) - 0x800;
                    }
                    setViewPosition(objLocalX, objLocalY, objLocalZ);
                    tileNum = lookupGridCell(mapDetailLevel, tileX + ofsX, tileY + ofsY);
                    if (tileNum == -1) {
                        goto next_iter;
                    }
                    if (ringIdx >= 4 || graphicsDetails >= DETAIL_HIGH) {
                        objColorBase = (graphicsDetails == DETAIL_HIGH) ? 0 : (mapDetailLevel << 8);
                        nextTileObj = terrainTileStarts[mapDetailLevel][tileNum];
                        for (itemIdx = 0; itemIdx < tileObjectCounts[mapDetailLevel][tileNum]; itemIdx++) {
                            if (nextTileObj->shape & 0x80) {
                                modelStreamPtr = world3dData + findReplacedTileObject(mapDetailLevel, itemIdx, tileX + ofsX, tileY + ofsY);
                                if (modelStreamPtr == (char FAR *)world3dData) {
                                    modelStreamPtr = world3dData + regionShapeOffsets[nextTileObj->shape & 0x7f];
                                }
                            } else {
                                modelStreamPtr = world3dData + regionShapeOffsets[nextTileObj->shape];
                            }
                            drawOrQueueObject(modelStreamPtr, 0, 0, 0,
                                               nextTileObj->x,
                                               nextTileObj->y,
                                               nextTileObj->z);
                            nextTileObj++;
                            objColorBase++;
                        }
                    } else {
                        if (mapDetailLevel == 4) {
                            nextTileObj = terrainTileStarts[mapDetailLevel][tileNum];
                            modelStreamPtr = world3dData + regionShapeOffsets[nextTileObj->shape];
                            objColorBase = 0x400;
                            drawOrQueueObject(modelStreamPtr, 0, 0, 0,
                                               nextTileObj->x,
                                               nextTileObj->y,
                                               nextTileObj->z);
                        }
                    }
                next_iter:;
                }
            }
        }
    }
}
// Once implemented, try merging egame2.c + egame1e.c (if register spill doesn't affect codegen)

// ==== seg000:0x26b4 ====
uint32 scaleCoordToLod(int16 level, uint32 coord) {
    switch (level) {
    case 4:
        return (coord + 0x20) >> 6;
    case 3:
        return (coord + 8) >> 4;
    case 2:
        return (coord + 2) >> 2;
    case 1:
        return coord;
    case 0:
        return coord << 1;
    }
}
