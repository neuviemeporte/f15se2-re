/* eg3dproj.c - drawing the terrain tiles around the camera and the objects on them */
#include "eg3dcam.h"
#include "eg3dgrid.h"
#include "eg3dmap.h"
#include "eg3dproj.h"
#include "egcode.h"
#include "egdata.h"
#include "egtypes.h"
#include "comm.h"

#include <dos.h>
#include <bios.h>

/* What drawTerrainObjects projects, in world coordinates */
struct Proj3d projectedViewpoint;

/* The object being drawn, relative to the camera */
static int16 objLocalX;
static int16 objLocalY;
static int16 objLocalZ;

/* The cells around the viewer in the order they are drawn, far to near, for each of the 8 directions. These are the X
   offsets, the Y offsets are those of the direction two further on. */
/* clang-format off */
const int16 dirGridOffsets[8][9] = {
    {-1,  1,  0, -1,  1,  0, -1,  1,  0},
    { 2,  1,  2,  0,  2,  1,  0,  1,  0},
    { 2,  2,  2,  1,  1,  1,  0,  0,  0},
    { 2,  2,  1,  2,  0,  1,  1,  0,  0},
    { 1, -1,  0,  1, -1,  0,  1, -1,  0},
    {-2, -1, -2,  0, -2, -1,  0, -1,  0},
    {-2, -2, -2, -1, -1, -1,  0,  0,  0},
    {-2, -2, -1, -2,  0, -1, -1,  0,  0}};
/* clang-format on */
/* The same for the 15 cells of the high detail loop. The original never uses it, see drawTerrainObjects(). */
/* clang-format off */
const int16 dirGridOffsetsHigh[8][15] = {
    {-2,  2, -1,  1,  0, -2,  2, -1,  1,  0, -2,  2, -1,  1,  0},
    { 2,  1,  2,  0,  2,  1, -1,  2,  0,  1, -2,  2, -1,  1,  0},
    { 2,  2,  2,  2,  2,  1,  1,  1,  1,  1,  0,  0,  0,  0,  0},
    { 2,  2,  1,  2,  0,  1,  2, -1,  1,  0,  2, -2,  1, -1,  0},
    { 2, -2,  1, -1,  0,  2, -2,  1, -1,  0,  2, -2,  1, -1,  0},
    {-2, -1, -2,  0, -2, -1,  1, -2,  0, -1,  2, -2,  1, -1,  0},
    {-2, -2, -2, -2, -2, -1, -1, -1, -1, -1,  0,  0,  0,  0,  0},
// BUGFIX: the 10th value, a 0, is missing, so those after it are one place too early and the last one is filled with 0
#ifdef BUGFIX
    {-2, -2, -1, -2,  0, -1, -2,  1, -1,  0, -2,  2, -1,  1,  0}};
#else
    {-2, -2, -1, -2,  0, -1, -2,  1, -1, -2,  2, -1,  1,  0,  0}};
#endif
/* clang-format on */

/* The cell itself, which is the last one, and its neighbours */
const int16 neighborX[9] = {-1, 1, 1, -1, 0, 1, 0, -1, 0};
const int16 neighborY[9] = {1, 1, -1, -1, 1, 0, -1, 0, 0};
/* How far away a neighbour is, by neighborX or neighborY + 2 */
const int16 neighborOffset[5] = {-0x2000, -0x1000, 0, 0x1000, 0x2000};
/* lodEnabled: per-LOD enable flag for the secondary 3D grid, indexed by LOD
   level (0..4); every level is enabled. */
const int16 lodEnabled[5] = {1, 1, 1, 1, 1};
int16 objColorBase = 0;

void drawTerrainObjects(int16 heading, int16 pitch, int32 worldX, int32 worldY, int32 worldZ) {
    uint16 facingOctant;
    int16 tileNumber;
    uint32 coord;
    int16 ofsX, ofsY, itemIdx, fracX, ringIdx, tileX, tileY, tileZ;
    int16 fracY, fracZ;

    /* Only X and Y are split into tile and fractional coordinates. */
    (void)fracZ;
    (void)tileZ;

    projectedViewpoint.x = worldX;
    projectedViewpoint.y = worldY;
    projectedViewpoint.z = worldZ;
    worldX = projectedViewpoint.x;
    worldY = projectedViewpoint.y;
    worldZ = projectedViewpoint.z;
    facingOctant = (uint16)(-heading + 0x1000) >> 13;
    for (mapDetailLevel = (graphicsDetails != DETAIL_LOW) ? 4 : 3; mapDetailLevel >= 1; mapDetailLevel--) {
        if (lodEnabled[mapDetailLevel] != 0) {
            coord = scaleCoordToLod(mapDetailLevel, worldX);
            tileX = coord >> 12;
            fracX = coord & 0xfff;
            coord = scaleCoordToLod(mapDetailLevel, worldY);
            tileY = coord >> 12;
            fracY = coord & 0xfff;
            coord = scaleCoordToLod(mapDetailLevel, worldZ);
            if (coord < 0x7fff) {
                objLocalZ = (int16)((coord < 2UL) ? 2UL : coord);
                for (ringIdx = 0;; ringIdx++) {
                    if (mapDetailLevel == 4 && graphicsDetails >= DETAIL_HIGH) {
                        if (ringIdx == 15) {
                            break;
                        }
                        // BUGFIX: this should use dirGridOffsetsHigh[]. With 9 entries for each direction the last 6 of
                        // the 15 come from the next direction, so only 11 or 12 different cells are drawn. The rest are
                        // repeats, the cells furthest to the sides are missing, and the order is not far to near.
#ifdef BUGFIX
                        ofsX = dirGridOffsetsHigh[facingOctant][ringIdx];
                        ofsY = dirGridOffsetsHigh[(facingOctant + 2) & 7][ringIdx];
#else
                        ofsX = dirGridOffsets[facingOctant][ringIdx];
                        ofsY = dirGridOffsets[(facingOctant + 2) & 7][ringIdx];
#endif
                        objLocalX = fracX - (ofsX << 12) - 0x800;
                        objLocalY = fracY - (ofsY << 12) - 0x800;
                        objSizeClass.word = 7;
                        if (transformAndCullObjectFar(-objLocalX, -objLocalY, -objLocalZ) != 0) {
                            goto next_iter;
                        }
                    } else {
                        if (ringIdx == 9) {
                            break;
                        }
                        if (mapDetailLevel != 4) {
                            if (graphicsDetails < DETAIL_HIGH) {
                                if (ringIdx < 4) {
                                    goto next_iter;
                                }
                            }
                        }
                        if (pitch < (int16)0xd555) {
                            ofsX = neighborX[ringIdx];
                            ofsY = neighborY[ringIdx];
                        } else {
                            ofsX = dirGridOffsets[facingOctant][ringIdx];
                            ofsY = dirGridOffsets[(facingOctant + 2) & 7][ringIdx];
                        }
                        objLocalX = fracX - (ofsX << 12) - 0x800;
                        objLocalY = fracY - (ofsY << 12) - 0x800;
                    }
                    setViewPosition(objLocalX, objLocalY, objLocalZ);
                    tileNumber = lookupGridCell(mapDetailLevel, tileX + ofsX, tileY + ofsY);
                    if (tileNumber != -1) {
                        if (ringIdx >= 4 || graphicsDetails >= DETAIL_HIGH) {
                            objColorBase = (graphicsDetails == DETAIL_HIGH) ? 0 : (mapDetailLevel << 8);
                            nextTileObj = terrainTileStarts[mapDetailLevel][tileNumber];
                            for (itemIdx = 0; itemIdx < tileObjectCounts[mapDetailLevel][tileNumber]; itemIdx++) {
                                if (nextTileObj->shape & TILESHAPE_REPLACED) {
                                    modelStreamPtr = world3dData + findReplacedTileObject(mapDetailLevel, itemIdx, tileX + ofsX, tileY + ofsY);
                                    if (modelStreamPtr == (char FAR *)world3dData) {
                                        modelStreamPtr = world3dData + regionShapeOffsets[nextTileObj->shape & OBJECT_ID_MASK];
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
                                nextTileObj = terrainTileStarts[mapDetailLevel][tileNumber];
                                modelStreamPtr = world3dData + regionShapeOffsets[nextTileObj->shape];
                                objColorBase = 0x400;
                                drawOrQueueObject(modelStreamPtr, 0, 0, 0,
                                                  nextTileObj->x,
                                                  nextTileObj->y,
                                                  nextTileObj->z);
                            }
                        }
                    }
                next_iter:;
                }
            }
        }
    }
}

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
