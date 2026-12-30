/* eg3dload.c - loading the 3D models, terrain tiles and map grids of a theater */
#include "eg3dload.h"
#include "egdata.h"
#include "egdraw.h"
#include "egtypes.h"
#include "pointers.h"
#include "slot.h"
#include "const.h"
#include "comm.h"

#include <dos.h>
#include <conio.h>
#include <bios.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* The objects of the map tiles */
uint8 terrainObjBuf[MAX_TILE_DATA];
#define TILE_OBJECT_AT(byteOffset) ((struct TileSceneObject *)(terrainObjBuf + (byteOffset)))
int16 modelsSignatureFound;
/* How many offsets photoPartOffsets got from the last photo file */
size_t photoEntries;

size_t regionShapeCount = 1;

/* 3D-loader buffers/sizes. regionShapeOffsets: shape->offset table, fread up to regionShapeCount
 * words. tileCounts: per-LOD vertex counts (5 entries, each <=0x20). tileObjectCounts:
 * 5 LODs x 32 vertex words. */
uint16 regionShapeOffsets[100] = {0};
uint16 shapeDataSize = 0;
int16 tileFileSignature = SIGNATURE_3DT;
uint16 tileCounts[5] = {32, 32, 32, 32, 32};
uint16 tileObjectCounts[5][32] = {{0}};
/* Where each part of the last photo file starts. The file gives photoEntries offsets,
   then photoPartOffsets[photoEntries] gets the terminating size; section sizes are the
   successive differences photoPartOffsets[i+1] - photoPartOffsets[i]. */
int16 photoPartOffsets[32] = {0};
size_t coordCountX = 0;
size_t coordCountY = 0;
size_t coordCountZ = 0;
size_t sharedVertexCount = 0;
int16 gridFileSignature = SIGNATURE_3DG;

/* The terrain of each theater, load3DG() copies one of them into gridResWorld */
const uint8 theaterGrids[8][64] = {
    {0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10,
     0x10, 0x10, 0x00, 0x01, 0x02, 0x03, 0x10, 0x10, 0x10, 0x10, 0x04, 0x05, 0x06, 0x07, 0x10, 0x10,
     0x10, 0x10, 0x08, 0x09, 0x0A, 0x0B, 0x11, 0x11, 0x11, 0x11, 0x0C, 0x0D, 0x0E, 0x0F, 0x11, 0x11,
     0x11, 0x11, 0x11, 0x11, 0x11, 0x10, 0x10, 0x10, 0x11, 0x10, 0x10, 0x11, 0x11, 0x10, 0x10, 0x10},
    {0x10, 0x10, 0x10, 0x10, 0x10, 0x11, 0x11, 0x11, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x11, 0x11,
     0x10, 0x10, 0x00, 0x01, 0x02, 0x03, 0x11, 0x11, 0x10, 0x10, 0x04, 0x05, 0x06, 0x07, 0x10, 0x10,
     0x10, 0x10, 0x08, 0x09, 0x0A, 0x0B, 0x10, 0x10, 0x10, 0x10, 0x0C, 0x0D, 0x0E, 0x0F, 0x10, 0x10,
     0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10},
    {0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x11,
     0x11, 0x11, 0x00, 0x01, 0x02, 0x03, 0x11, 0x11, 0x10, 0x11, 0x04, 0x05, 0x06, 0x07, 0x11, 0x10,
     0x10, 0x11, 0x08, 0x09, 0x0A, 0x0B, 0x11, 0x11, 0x10, 0x10, 0x0C, 0x0D, 0x0E, 0x0F, 0x10, 0x10,
     0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10},
    {0x11, 0x11, 0x11, 0x11, 0x11, 0x10, 0x11, 0x10, 0x11, 0x11, 0x11, 0x11, 0x10, 0x10, 0x10, 0x10,
     0x10, 0x11, 0x00, 0x01, 0x02, 0x03, 0x10, 0x10, 0x10, 0x11, 0x04, 0x05, 0x06, 0x07, 0x10, 0x10,
     0x10, 0x10, 0x08, 0x09, 0x0A, 0x0B, 0x10, 0x10, 0x10, 0x10, 0x0C, 0x0D, 0x0E, 0x0F, 0x10, 0x10,
     0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10},
    {0x11, 0x11, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x11, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10,
     0x10, 0x10, 0x00, 0x01, 0x02, 0x03, 0x10, 0x10, 0x10, 0x10, 0x04, 0x05, 0x06, 0x07, 0x10, 0x10,
     0x11, 0x10, 0x08, 0x09, 0x0A, 0x0B, 0x11, 0x11, 0x11, 0x11, 0x0C, 0x0D, 0x0E, 0x0F, 0x11, 0x11,
     0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x11},
    {0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10,
     0x10, 0x10, 0x00, 0x01, 0x02, 0x03, 0x10, 0x10, 0x10, 0x10, 0x04, 0x05, 0x06, 0x07, 0x10, 0x10,
     0x11, 0x11, 0x08, 0x09, 0x0A, 0x0B, 0x10, 0x10, 0x11, 0x11, 0x0C, 0x0D, 0x0E, 0x0F, 0x10, 0x10,
     0x10, 0x11, 0x11, 0x10, 0x11, 0x11, 0x11, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x11, 0x10, 0x10},
    {0x10, 0x11, 0x11, 0x11, 0x10, 0x10, 0x10, 0x10, 0x11, 0x11, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10,
     0x11, 0x10, 0x00, 0x01, 0x02, 0x03, 0x10, 0x10, 0x11, 0x10, 0x04, 0x05, 0x06, 0x07, 0x11, 0x11,
     0x10, 0x10, 0x08, 0x09, 0x0A, 0x0B, 0x10, 0x10, 0x10, 0x10, 0x0C, 0x0D, 0x0E, 0x0F, 0x10, 0x10,
     0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x11, 0x10, 0x10, 0x11, 0x11, 0x10, 0x10, 0x10},
    {0x11, 0x11, 0x11, 0x10, 0x10, 0x11, 0x11, 0x10, 0x11, 0x11, 0x11, 0x11, 0x10, 0x11, 0x11, 0x11,
     0x11, 0x11, 0x00, 0x01, 0x02, 0x03, 0x11, 0x11, 0x11, 0x11, 0x04, 0x05, 0x06, 0x07, 0x10, 0x10,
     0x11, 0x10, 0x08, 0x09, 0x0A, 0x0B, 0x10, 0x10, 0x11, 0x11, 0x0C, 0x0D, 0x0E, 0x0F, 0x10, 0x10,
     0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x10, 0x10, 0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x10}};

/* unusedLoadDoneFlag: cleared to 0 at the end of load3DAll; never read (dead). */
int16 unusedLoadDoneFlag = 0;
int16 unusedLoadFlag = 0;

/* Private helpers for this translation unit. */
void load3D3(char *);
void load3DT(char *);
void load3DG();

void load3DAll() {
    load3DG();
    load3DT(regionFileName);
    load3D3(regionFileName);
    unusedLoadDoneFlag = 0;
}

void load3D3(char *fileName) {
    int16 partIdx;
    char FAR *writePos;
    struct SREGS sregs;
    int16 targetIdx, photoIdx;
    char FAR *objDataEnd;
    int16 chunk;
    replaceExtension(fileName, ".3D3");
    if ((diskFilePtr = fopen(fileName, "rb")) == NULL) {
        showLoadError("Open Error on *.3D3");
        return;
    }
    fread(&modelsSignatureFound, 2, 1, diskFilePtr);
    if (modelsSignatureFound != SIGNATURE_3D3) {
        showLoadError("Bad Obj file format.");
        fclose(diskFilePtr);
        return;
    }
    fread(&regionShapeCount, 2, 1, diskFilePtr);
    fread(regionShapeOffsets, 2, regionShapeCount, diskFilePtr);
    fread(&shapeDataSize, 2, 1, diskFilePtr);
    if (shapeDataSize > AIRCRAFT_MODELS_OFFSET) {
        showLoadError("Object data too big.");
        fclose(diskFilePtr);
        return;
    }
    objDataEnd = world3dData + shapeDataSize;
    regionShapeOffsets[regionShapeCount] = shapeDataSize;
    segread(&sregs);
    for (writePos = world3dData; shapeDataSize != 0; shapeDataSize -= chunk, writePos += 0x800) {
        chunk = (shapeDataSize >= 0x800) ? 0x800 : shapeDataSize;
        fread(scratchBuf, 1, chunk, diskFilePtr);
        movedata(sregs.ds, PTR_OFF(scratchBuf), FP_SEG(writePos), FP_OFF(writePos), chunk);
    }
    fread(&sharedVertexCount, 1, 1, diskFilePtr);
    if (sharedVertexCount != 0) {
        fread(objectPointXSlots, 1, sharedVertexCount, diskFilePtr);
        fread(objectPointYSlots, 1, sharedVertexCount, diskFilePtr);
        fread(objectPointZSlots, 1, sharedVertexCount, diskFilePtr);
        fread(&coordCountX, 1, 1, diskFilePtr);
        fread(pointVertPoolOfX, 2, coordCountX, diskFilePtr);
        fread(&coordCountY, 1, 1, diskFilePtr);
        fread(pointVertPoolOfY, 2, coordCountY, diskFilePtr);
        fread(&coordCountZ, 1, 1, diskFilePtr);
        fread(pointVertPoolOfZ, 2, coordCountZ, diskFilePtr);
    }
    fclose(diskFilePtr);
    // BUGFIX: this file is never closed, it is opened again below.
    while ((diskFilePtr = fopen("photo.3d3", "rb")) == NULL) {
        setDrawColor(COLOR_BLACK);
        fillRectBoth(0, 40, SCREEN_MAXX, 45);
        drawStringBothPages("Please insert F15 Disk B", 108, 40, COLOR_WHITE);
        gfx_flipPage();
        misc_getKey();
    }
    gfx_waitRetrace();
    for (targetIdx = 0; targetIdx < 2; targetIdx++) {
        if ((photoIdx = targetData[targetIdx].missionCode >> 8) != 0) {
            diskFilePtr = fopen("photo.3d3", "rb");
            fread(&modelsSignatureFound, 2, 1, diskFilePtr);
            fread(&photoEntries, 2, 1, diskFilePtr);
            fread(photoPartOffsets, 2, photoEntries, diskFilePtr);
            fread(&shapeDataSize, 2, 1, diskFilePtr);
            photoPartOffsets[photoEntries] = shapeDataSize;
            for (partIdx = 0; partIdx <= photoIdx; partIdx++) {
                chunk = photoPartOffsets[partIdx + 1] - photoPartOffsets[partIdx];
                // BUGFIX: a part over 0x800 bytes is read over itself, so only what is left after the last full
                // 0x800 bytes gets copied. PHOTO.3D3 has two of these, parts 3 and 12. Each chunk should be
                // copied as it is read.
                while (chunk > 0x800) {
                    fread(scratchBuf, 1, 0x800, diskFilePtr);
                    chunk -= 0x800;
                }
                segread(&sregs);
                fread(scratchBuf, 1, chunk, diskFilePtr);
                movedata(sregs.ds, PTR_OFF(scratchBuf), FP_SEG(objDataEnd), FP_OFF(objDataEnd), chunk);
            }
            objDataEnd += chunk;
            if (targetIdx == 0) {
                regionShapeOffsets[regionShapeCount + 1] = regionShapeOffsets[regionShapeCount] + chunk;
            }
            fclose(diskFilePtr);
        }
    }
    if (objDataEnd - world3dData > AIRCRAFT_MODELS_OFFSET) {
        showLoadError("ObjData overflow");
    }
}

void load3DT(char *fileName) {
    int16 shape, cat, dataPos, tile, itemNum;
    replaceExtension(fileName, ".3dT");
    if ((diskFilePtr = fopen(fileName, "rb")) == NULL) {
        showLoadError("Open Error on *.3DT");
        return;
    }
    fread(&tileFileSignature, 2, 1, diskFilePtr);
    if (tileFileSignature != SIGNATURE_3DT) {
        showLoadError("Bad Tile file format.");
        fclose(diskFilePtr);
        return;
    }
    fread(tileCounts, 2, 5, diskFilePtr);
    for (cat = 0; cat < 5; cat++) {
        if (tileCounts[cat] > 32) {
            // BUGFIX: the file isn't closed.
            showLoadError("Too many tiles.");
            return;
        }
        fread(tileObjectCounts[cat], 2, tileCounts[cat], diskFilePtr);
    }
    dataPos = 0;
    for (cat = 0; cat < 5; cat++) {
        for (tile = 0; tile < tileCounts[cat]; tile++) {
            terrainTileStarts[cat][tile] = TILE_OBJECT_AT(dataPos);
            for (itemNum = 0; itemNum < tileObjectCounts[cat][tile]; itemNum++) {
                // BUGFIX: this only looks at where the object starts, so the last one can be written up to 4 bytes past the
                // end of terrainObjBuf.
                if (dataPos > MAX_TILE_DATA) {
                    // BUGFIX: the file isn't closed here either.
                    showLoadError("Too much tile data");
                    return;
                }
                fread(&TILE_OBJECT_AT(dataPos)->x, 2, 1, diskFilePtr);
                fread(&TILE_OBJECT_AT(dataPos)->y, 2, 1, diskFilePtr);
                fread(&TILE_OBJECT_AT(dataPos)->z, 2, 1, diskFilePtr);
                fread(&shape, 2, 1, diskFilePtr);
                TILE_OBJECT_AT(dataPos)->shape = (uint8)shape;
                dataPos += sizeof(struct TileSceneObject);
            }
        }
    }
    fclose(diskFilePtr);
}

void load3DG() {
    /* Both loaders reserve four bytes below idx. Only start uses idx. */
    char stackGapAfterIdx[4];
    int16 idx;

    (void)stackGapAfterIdx;
    (void)idx;

    replaceExtension(regionFileName, ".3dG");
    while ((diskFilePtr = fopen(regionFileName, "rb")) == NULL) {
        drawStringBothPages("Please insert scenario disk", 104, 40, COLOR_WHITE);
        drawStringBothPages("  Press a key when ready", 104, 50, COLOR_WHITE);
        gfx_flipPage();
        misc_getKey();
    }
    gfx_waitRetrace();
    fread(&gridFileSignature, 2, 1, diskFilePtr);
    if (gridFileSignature != SIGNATURE_3DG) {
        showLoadError("Bad Grid file format.");
        fclose(diskFilePtr);
        return;
    }
    fread(gridRes3, 1, 16, diskFilePtr);
    fread(gridRes3, 1, 0x100, diskFilePtr);
    fread(gridRes2, 1, 0x200, diskFilePtr);
    fread(gridRes1, 1, 0x200, diskFilePtr);
    fread(gridRes0, 1, 0x200, diskFilePtr);
    fclose(diskFilePtr);
    memcpy(gridResWorld, theaterGrids[gameVars->theater & 7], 64);
}

void showLoadError(const char *msg) {
    gfx_flipPage();
    drawStringBothPages(msg, 0, 96, COLOR_WHITE);
    getch();
}

void replaceExtension(char *path, const char *extension) {
    char ch;
    while ((ch = *path) != '.' && ch != 0) {
        path++;
    }
    strcpy(path, extension);
}
