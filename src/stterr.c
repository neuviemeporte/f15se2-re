/* stterr.c - finding the map object nearest to a position */
#include "struct.h"
#include "stdata.h"
#include "stterr.h"
#include "comm.h"

#include <dos.h>
#include <stdio.h>

/* Private helpers for this translation unit. */
uint32 scaleCoordToLod(int16, uint32);
int16 lookupGridCell(int16, int16, int16);

/* The cell itself, which is the last one, and its neighbours */
const int16 neighborX[9] = {-1, 1, 1, -1, 0, 1, 0, -1, 0};
const int16 neighborY[9] = {1, 1, -1, -1, 1, 0, -1, 0, 0};
/* How far away a neighbour is, by neighborX or neighborY + 2 */
const int16 neighborOffset[5] = {-0x2000, -0x1000, 0, 0x1000, 0x2000};
/* How many cells wide and high the map is at each scale */
const int16 lodGridDim[5] = {0x400, 0x100, 0x40, 0x10, 4};

struct TileObject *findNearestTileObject(int32 worldX, int32 worldY) {
    int16 offsetY, dist, stepX, stepY, level, cellX, i, cellY, objNum, distY, terrainX, tileNum;
    uint32 fx;
    int16 offsetX, distX, terrainY;
    hitTileObject.dist = 0x7fff;
    for (level = 1; level <= 2; level++) {
        for (i = 0; i < 9; i++) {
            fx = scaleCoordToLod(level, worldX);
            terrainX = fx >> 0xc;
            cellX = (int16)fx & 0xfff;
            fx = scaleCoordToLod(level, worldY);
            terrainY = fx >> 0xc;
            cellY = (int16)fx & 0xfff;
            stepX = neighborX[i];
            stepY = neighborY[i];
            offsetX = neighborOffset[stepX + 2] - cellX + 0x800;
            offsetY = neighborOffset[stepY + 2] - cellY + 0x800;
            terrainY += stepY;
            tileNum = lookupGridCell(level, terrainX += stepX, terrainY);
            if (tileNum != -1) {
                nextTileObj = terrainTileStarts[level][tileNum];
                for (objNum = 0; objNum < tileObjectCounts[level][tileNum]; objNum++) {
                    if (objTargetKind[nextTileObj->shape] != 0) {
                        distX = nextTileObj->x + offsetX;
                        distY = nextTileObj->y + offsetY;
                        dist = abs(distX) + abs(distY);
                        if (level == 1) {
                            dist >>= 2;
                        } else {
                            distX <<= 2;
                            distY <<= 2;
                        }
                        if (dist < hitTileObject.dist) {
                            hitTileObject.lod = (int8)level;
                            hitTileObject.subIndex = (int8)objNum;
                            hitTileObject.tileX = (int8)terrainX;
                            hitTileObject.tileY = (int8)terrainY;
                            hitTileObject.entry = nextTileObj;
                            hitTileObject.id = hitTileObject.entry->shape;
                            hitTileObject.dist = dist;
                            hitTileObject.x = distX + worldX;
                            hitTileObject.y = distY + worldY;
                        }
                    }
                    nextTileObj++;
                }
            }
        }
    }
    if (hitTileObject.dist != 0x7fff) {
        return &hitTileObject;
    } else
        return NULL;
}

uint32 scaleCoordToLod(int16 level, uint32 coord) {
    switch (level) {
    case 4:
        return coord >> 6;
    case 3:
        return coord >> 4;
    case 2:
        return coord >> 2;
    case 1:
        return coord;
    case 0:
        return coord << 1;
    }
}

int16 lookupGridCell(int16 level, int16 col, int16 row) {
    if (col < 0 || row < 0 || col >= lodGridDim[level] || row >= lodGridDim[level])
        return -1;
    switch (level) {
    case 4:
        return gridResWorld[col + (row << 2)];
    case 3:
        return gridRes3[col + (row << 4)];
    case 2:
        return gridRes2[(col & 3) + (((row & 3) << 2) + (lookupGridCell(3, col >> 2, row >> 2) << 4))];
    case 1:
        return gridRes1[(col & 3) + (((row & 3) << 2) + (lookupGridCell(2, col >> 2, row >> 2) << 4))];
    case 0:
        return gridRes0[(col & 3) + (((row & 3) << 2) + (lookupGridCell(1, col >> 2, row >> 2) << 4))];
    }
}
