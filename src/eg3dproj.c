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
static int16 g_objLocalX;
static int16 g_objLocalY;
static int16 g_objLocalZ;

/* Projection vertex-offset table for process3dg LOD expansion (eg3dproj),
   nine entries for each direction. The high detail loop takes 15, so it reads on into the next one. */
extern const int16 g_dirGridOffsets[192] = {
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
#define DIR_GRID ((const int16(*)[9])g_dirGridOffsets)

struct NeighborSampling g_neighborSampling = {
    {-1, 1, 1, -1, 0, 1, 0, -1, 0},
    {1, 1, -1, -1, 1, 0, -1, 0, 0, -8192, -4096},
    {0, 0x1000, 0x2000}};
/* g_lodObjectCount: per-LOD enable flag for the secondary 3D grid, indexed by LOD
   level (0..4); every level is enabled. */
extern const int16 g_lodObjectCount[5] = {1, 1, 1, 1, 1};
int16 g_objColorBase = 0;

/* From egscene.asm. Declaring it in egcode.h changes the order of uninitialised variables. */
int16 FAR transformAndCullObjectFar(int16, int16, int16);

void projectObjects(int16 heading, int16 rangeGate, int32 worldX, int32 worldY, int32 worldZ) {
    uint16 facingOctant;
    int16 ofsX, ofsY, itemIdx, fracX, unusedA, ringIdx, tileX, tileY, unusedJ;
    int32 scaled;
    int16 fracY, tileNum;

    (void)unusedA;
    (void)unusedJ;

    g_proj3d.x = worldX;
    g_proj3d.y = worldY;
    g_proj3d.z = worldZ;
    worldX = g_proj3d.x;
    worldY = g_proj3d.y;
    worldZ = g_proj3d.z;
    facingOctant = (uint16)(-heading + 0x1000) >> 13;
    mapDetailLevel = (g_currentDetailValue != DETAIL_LOW) ? 4 : 3;
    /* The start value needs its own line: relocations are ordered per 52 lines with code. */
    for (; mapDetailLevel >= 1; mapDetailLevel--) {
        if (g_lodObjectCount[mapDetailLevel] != 0) {
            scaled = scaleCoordToLod(mapDetailLevel, worldX);
            tileX = (uint32)scaled >> 12;
            fracX = (int16)scaled & 0xfff;
            scaled = scaleCoordToLod(mapDetailLevel, worldY);
            tileY = (uint32)scaled >> 12;
            fracY = (int16)scaled & 0xfff;
            scaled = scaleCoordToLod(mapDetailLevel, worldZ);
            if ((uint32)scaled < 0x7fff) {
                g_objLocalZ = (int16)(((uint32)scaled < 2UL) ? 2UL : (uint32)scaled);
                for (ringIdx = 0;; ringIdx++) {
                    if (mapDetailLevel == 4 && g_currentDetailValue >= DETAIL_HIGH) {
                        if (ringIdx == 15) {
                            break;
                        }
                        ofsX = DIR_GRID[facingOctant][ringIdx];
                        ofsY = DIR_GRID[(facingOctant + 2) & 7][ringIdx];
                        g_objLocalX = fracX - (ofsX << 12) - 0x800;
                        g_objLocalY = fracY - (ofsY << 12) - 0x800;
                        g_objRenderMode = 7;
                        if (transformAndCullObjectFar(-g_objLocalX, -g_objLocalY, -g_objLocalZ) != 0) {
                            goto next_iter;
                        }
                    } else {
                        if (ringIdx == 9) {
                            break;
                        }
                        if (mapDetailLevel != 4 && g_currentDetailValue < DETAIL_HIGH && ringIdx < 4) {
                            goto next_iter;
                        }
                        if (rangeGate < (int16)0xd555) {
                            ofsX = g_neighborSampling.gridX[ringIdx];
                            ofsY = g_neighborSampling.gridY[ringIdx];
                        } else {
                            ofsX = DIR_GRID[facingOctant][ringIdx];
                            ofsY = DIR_GRID[(facingOctant + 2) & 7][ringIdx];
                        }
                        g_objLocalX = fracX - (ofsX << 12) - 0x800;
                        g_objLocalY = fracY - (ofsY << 12) - 0x800;
                    }
                    setViewPosition(g_objLocalX, g_objLocalY, g_objLocalZ);
                    tileNum = process3dg(mapDetailLevel, tileX + ofsX, tileY + ofsY);
                    if (tileNum == -1) {
                        goto next_iter;
                    }
                    if (ringIdx >= 4 || g_currentDetailValue >= DETAIL_HIGH) {
                        g_objColorBase = (g_currentDetailValue == DETAIL_HIGH) ? 0 : ((uint8)mapDetailLevel << 8);
                        nextTileObj = terrainTileStarts[mapDetailLevel][tileNum];
                        for (itemIdx = 0; itemIdx < matrix3dt[mapDetailLevel][tileNum]; itemIdx++) {
                            if (nextTileObj->shape & 0x80) {
                                g_modelStreamPtr = g_world3dData + lookupTileEntry(mapDetailLevel, itemIdx, tileX + ofsX, tileY + ofsY);
                                if (g_modelStreamPtr == (char FAR *)g_world3dData) {
                                    g_modelStreamPtr = g_world3dData + buf3d3[nextTileObj->shape & 0x7f];
                                }
                            } else {
                                g_modelStreamPtr = g_world3dData + buf3d3[nextTileObj->shape];
                            }
                            projectSceneObject(g_modelStreamPtr, 0, 0, 0,
                                               nextTileObj->x,
                                               nextTileObj->y,
                                               nextTileObj->z);
                            nextTileObj++;
                            g_objColorBase++;
                        }
                    } else {
                        if (mapDetailLevel == 4) {
                            nextTileObj = terrainTileStarts[mapDetailLevel][tileNum];
                            g_modelStreamPtr = g_world3dData + buf3d3[nextTileObj->shape];
                            g_objColorBase = 0x400;
                            projectSceneObject(g_modelStreamPtr, 0, 0, 0,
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
