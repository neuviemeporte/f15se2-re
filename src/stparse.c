/* Grid/terrain parsing entry point */
#include "stcode.h"
#include "stdata.h"
#include "stparse.h"
#include "const.h"
#include "shared/common.h"
#include "log.h"

#include <stdio.h>
#include <conio.h>
#include <string.h>

/* Private helpers for this translation unit. */
void parseTerrain(char *dest);
void parseGrid();
int16 showMsgWaitKey(const char *);
void replaceExtension(char *dest, const char *source);

#ifndef NO_ASM
/* There is room for this between picdec and unpack, so it is either from here or from stterr.c */
static int16 unusedStatic;
#endif

int16 terrainSignature = TERRAIN_MAGIC;
/* How many tiles there are at each scale, and how many objects each tile has */
uint16 terrainBuf1[5] = {32, 32, 32, 32, 32};
struct TerrainCountTable terrainTileCounts[5] = {{{0}}};
int16 gridSignature = GRID_MAGIC;
#ifndef NO_ASM
int16 unusedGridValue = -1;
#endif
int16 terrainDirtyFlag = 0;
int16 gridValidFlag = 0;

void parseGridTerrain(void) {
    parseGrid();
    parseTerrain(regnPlhPtr);
    terrainDirtyFlag = 0;
}

void parseTerrain(char *filename) {
    int16 tileIdx, level, dataPos;
    uint16 tileNum;
    int16 tile;
    replaceExtension(filename, ".3dT");
    if ((diskFilePtr = fopen(filename, "rb")) == 0) {
        showMsgWaitKey("Open Error on *.3DT, assuming new file !");
    } else {
        fread(&terrainSignature, 2, 1, diskFilePtr);
        if (terrainSignature != TERRAIN_MAGIC) {
            showMsgWaitKey("Bad Tile file format.");
        } else {
            fread(terrainBuf1, 2, 5, diskFilePtr);
            for (level = 0; level < 5; level++) {
                if (terrainBuf1[level] > 32) {
                    showMsgWaitKey("Too many tiles.");
                    return;
                }
                fread(&terrainTileCounts[level], 2, terrainBuf1[level], diskFilePtr);
            }
            dataPos = 0;
            for (level = 0; level < 5; level = level + 1) {
                for (tile = 0; terrainBuf1[level] > tile; tile++) {
                    terrainTileStarts[level].entries[tile] = (struct TerrainTile *)((uint8 *)terrainObjBuf + dataPos);
                    for (tileNum = 0; tileNum < terrainTileCounts[level].entries[tile]; tileNum++) {
                        if (dataPos > 3500) {
                            showMsgWaitKey("Too much tile data");
                            return;
                        }
                        fread(&((struct TerrainTile *)((uint8 *)terrainObjBuf + dataPos))->buf3, 2, 1, diskFilePtr);
                        fread(&((struct TerrainTile *)((uint8 *)terrainObjBuf + dataPos))->buf4, 2, 1, diskFilePtr);
                        fread(&((struct TerrainTile *)((uint8 *)terrainObjBuf + dataPos))->buf5, 2, 1, diskFilePtr);
                        fread(&tileIdx, 2, 1, diskFilePtr);
                        ((struct TerrainTile *)((uint8 *)terrainObjBuf + dataPos))->idx = tileIdx;
                        dataPos += sizeof(struct TerrainTile);
                    }
                }
            }
        }
        fclose(diskFilePtr);
    }
}

void parseGrid() {
    char unusedA[4];
    int16 idx;

    (void)unusedA;

    replaceExtension(regnPlhPtr, ".3dG");
    if ((diskFilePtr = fopen(regnPlhPtr, "rb")) == 0) {
        showMsgWaitKey("Open Error on *.3DG, assuming new file !");
        idx = 0;
        do {
            gridResWorld[idx] = idx;
            idx++;
        } while (idx < 16);
        memset(gridRes3, 0, 0x100);
        memset(gridRes2, 0, 0x200);
        memset(gridRes1, 0, 0x200);
        memset(gridRes0, 0, 0x200);
        gridValidFlag = 0;
        return;
    }
    fread(&gridSignature, 2, 1, diskFilePtr);
    if (gridSignature != GRID_MAGIC) {
        showMsgWaitKey("Bad Grid file format.");
    } else {
        fread(gridResWorld, 1, 16, diskFilePtr);
        fread(gridRes3, 1, 0x100, diskFilePtr);
        fread(gridRes2, 1, 0x200, diskFilePtr);
        fread(gridRes1, 1, 0x200, diskFilePtr);
        fread(gridRes0, 1, 0x200, diskFilePtr);
    }
    fclose(diskFilePtr);
}

int16 showMsgWaitKey(const char *msg) {
    doNothing2(msg, 0, 96, 0x0f);
    return getch();
}

void replaceExtension(char *path, const char *source) {
    int8 ch;
    while ((ch = *path) != '.' && ch != 0) {
        path++;
    }
    strcpy(path, source);
}
