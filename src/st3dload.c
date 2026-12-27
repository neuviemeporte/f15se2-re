/* st3dload.c - loading the terrain tiles and map grids of a theater */
#include "stdata.h"
#include "st3dload.h"
#include "stgen.h"
#include "const.h"

#include <stdio.h>
#include <conio.h>
#include <string.h>

struct TileSceneObject terrainObjBuf[500];

/* Private helpers for this translation unit. */
void load3DT(char *filename);
void load3DG();
int16 showMsgWaitKey(const char *);
void replaceExtension(char *dest, const char *extension);

#ifndef NO_ASM
/* There is room for this between picdec and unpack, so it is either from here or from stterr.c */
static int16 unusedStatic;
#endif

int16 tileFileSignature = SIGNATURE_3DT;
/* How many tiles there are at each scale, and how many objects each tile has */
uint16 tileCounts[5] = {32, 32, 32, 32, 32};
uint16 tileObjectCounts[5][32] = {{0}};
int16 gridFileSignature = SIGNATURE_3DG;
#ifndef NO_ASM
int16 unusedGridValue = -1;
#endif
int16 terrainDirtyFlag = 0;
int16 gridValidFlag = 0;

void load3DAll(void) {
    load3DG();
    load3DT(regionFileName);
    terrainDirtyFlag = 0;
}

void load3DT(char *filename) {
    int16 tileIdx, level, dataPos;
    uint16 tileNum;
    int16 tile;
    replaceExtension(filename, ".3dT");
    if ((diskFilePtr = fopen(filename, "rb")) == 0) {
        showMsgWaitKey("Open Error on *.3DT, assuming new file !");
    } else {
        fread(&tileFileSignature, 2, 1, diskFilePtr);
        if (tileFileSignature != SIGNATURE_3DT) {
            showMsgWaitKey("Bad Tile file format.");
        } else {
            fread(tileCounts, 2, 5, diskFilePtr);
            for (level = 0; level < 5; level++) {
                if (tileCounts[level] > 32) {
                    // BUGFIX: the file isn't closed.
                    showMsgWaitKey("Too many tiles.");
                    return;
                }
                fread(tileObjectCounts[level], 2, tileCounts[level], diskFilePtr);
            }
            dataPos = 0;
            for (level = 0; level < 5; level = level + 1) {
                for (tile = 0; tileCounts[level] > tile; tile++) {
                    terrainTileStarts[level][tile] = (struct TileSceneObject *)((uint8 *)terrainObjBuf + dataPos);
                    for (tileNum = 0; tileNum < tileObjectCounts[level][tile]; tileNum++) {
                        if (dataPos > 3500) {
                            // BUGFIX: the file isn't closed here either.
                            showMsgWaitKey("Too much tile data");
                            return;
                        }
                        fread(&((struct TileSceneObject *)((uint8 *)terrainObjBuf + dataPos))->x, 2, 1, diskFilePtr);
                        fread(&((struct TileSceneObject *)((uint8 *)terrainObjBuf + dataPos))->y, 2, 1, diskFilePtr);
                        fread(&((struct TileSceneObject *)((uint8 *)terrainObjBuf + dataPos))->z, 2, 1, diskFilePtr);
                        fread(&tileIdx, 2, 1, diskFilePtr);
                        ((struct TileSceneObject *)((uint8 *)terrainObjBuf + dataPos))->shape = tileIdx;
                        dataPos += sizeof(struct TileSceneObject);
                    }
                }
            }
        }
        fclose(diskFilePtr);
    }
}

void load3DG() {
    char unusedA[4];
    int16 idx;

    (void)unusedA;

    replaceExtension(regionFileName, ".3dG");
    if ((diskFilePtr = fopen(regionFileName, "rb")) == 0) {
        showMsgWaitKey("Open Error on *.3DG, assuming new file !");
        for (idx = 0; idx < 16; idx++) {
            gridResWorld[idx] = idx;
        }
        memset(gridRes3, 0, 0x100);
        memset(gridRes2, 0, 0x200);
        memset(gridRes1, 0, 0x200);
        memset(gridRes0, 0, 0x200);
        gridValidFlag = 0;
        return;
    }
    fread(&gridFileSignature, 2, 1, diskFilePtr);
    if (gridFileSignature != SIGNATURE_3DG) {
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
    drawMessageStub(msg, 0, 96, COLOR_WHITE);
    return getch();
}

void replaceExtension(char *path, const char *extension) {
    int8 ch;
    while ((ch = *path) != '.' && ch != 0) {
        path++;
    }
    strcpy(path, extension);
}
