// seg000 debug code (/Zi)
#include "eg3dload.h"
#include "egdata.h"
#include "egtacmap.h"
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

size_t size3d3 = 1;

/* 3D-loader buffers/sizes. buf3d3: shape->offset table, fread up to size3d3
 * words. sizes3dt: per-LOD vertex counts (5 entries, each <=0x20). matrix3dt:
 * 5 LODs x 32 vertex words. */
uint16 buf3d3[100] = {0};
uint16 size3d3_2 = 0;
int16 sign3dt = 0x3131;
uint16 sizes3dt[5] = {32, 32, 32, 32, 32};
uint16 matrix3dt[5][32] = {{0}};
/* g_modelOffsetTable: 32-word scratch buffer for the secondary photo/3D model loader
   (eg3dload.c). fread fills g_modelOffsetTable[0..size3d3_7-1] with per-section offsets,
   then g_modelOffsetTable[photoEntries] gets the terminating size; section sizes are the
   successive differences g_modelOffsetTable[i+1] - g_modelOffsetTable[i]. */
int16 g_modelOffsetTable[32] = {0};
size_t size3d3_4 = 0;
size_t size3d3_5 = 0;
size_t size3d3_6 = 0;
size_t size3d3_3 = 0;
int16 sign3dg = 0x3232;

/* g_theaterGrids: 8-theater terrain-type table ([514] = 8*64 + 2 pad), read via
 * memcpy(gridResWorld, g_theaterGrids + (theater&7)*64, 64). */
extern const uint8 g_theaterGrids[512] = {
    0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10,
    0x10, 0x10, 0x00, 0x01, 0x02, 0x03, 0x10, 0x10, 0x10, 0x10, 0x04, 0x05, 0x06, 0x07, 0x10, 0x10,
    0x10, 0x10, 0x08, 0x09, 0x0A, 0x0B, 0x11, 0x11, 0x11, 0x11, 0x0C, 0x0D, 0x0E, 0x0F, 0x11, 0x11,
    0x11, 0x11, 0x11, 0x11, 0x11, 0x10, 0x10, 0x10, 0x11, 0x10, 0x10, 0x11, 0x11, 0x10, 0x10, 0x10,
    0x10, 0x10, 0x10, 0x10, 0x10, 0x11, 0x11, 0x11, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x11, 0x11,
    0x10, 0x10, 0x00, 0x01, 0x02, 0x03, 0x11, 0x11, 0x10, 0x10, 0x04, 0x05, 0x06, 0x07, 0x10, 0x10,
    0x10, 0x10, 0x08, 0x09, 0x0A, 0x0B, 0x10, 0x10, 0x10, 0x10, 0x0C, 0x0D, 0x0E, 0x0F, 0x10, 0x10,
    0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10,
    0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x11,
    0x11, 0x11, 0x00, 0x01, 0x02, 0x03, 0x11, 0x11, 0x10, 0x11, 0x04, 0x05, 0x06, 0x07, 0x11, 0x10,
    0x10, 0x11, 0x08, 0x09, 0x0A, 0x0B, 0x11, 0x11, 0x10, 0x10, 0x0C, 0x0D, 0x0E, 0x0F, 0x10, 0x10,
    0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10,
    0x11, 0x11, 0x11, 0x11, 0x11, 0x10, 0x11, 0x10, 0x11, 0x11, 0x11, 0x11, 0x10, 0x10, 0x10, 0x10,
    0x10, 0x11, 0x00, 0x01, 0x02, 0x03, 0x10, 0x10, 0x10, 0x11, 0x04, 0x05, 0x06, 0x07, 0x10, 0x10,
    0x10, 0x10, 0x08, 0x09, 0x0A, 0x0B, 0x10, 0x10, 0x10, 0x10, 0x0C, 0x0D, 0x0E, 0x0F, 0x10, 0x10,
    0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10,
    0x11, 0x11, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x11, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10,
    0x10, 0x10, 0x00, 0x01, 0x02, 0x03, 0x10, 0x10, 0x10, 0x10, 0x04, 0x05, 0x06, 0x07, 0x10, 0x10,
    0x11, 0x10, 0x08, 0x09, 0x0A, 0x0B, 0x11, 0x11, 0x11, 0x11, 0x0C, 0x0D, 0x0E, 0x0F, 0x11, 0x11,
    0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x11,
    0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10,
    0x10, 0x10, 0x00, 0x01, 0x02, 0x03, 0x10, 0x10, 0x10, 0x10, 0x04, 0x05, 0x06, 0x07, 0x10, 0x10,
    0x11, 0x11, 0x08, 0x09, 0x0A, 0x0B, 0x10, 0x10, 0x11, 0x11, 0x0C, 0x0D, 0x0E, 0x0F, 0x10, 0x10,
    0x10, 0x11, 0x11, 0x10, 0x11, 0x11, 0x11, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x11, 0x10, 0x10,
    0x10, 0x11, 0x11, 0x11, 0x10, 0x10, 0x10, 0x10, 0x11, 0x11, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10,
    0x11, 0x10, 0x00, 0x01, 0x02, 0x03, 0x10, 0x10, 0x11, 0x10, 0x04, 0x05, 0x06, 0x07, 0x11, 0x11,
    0x10, 0x10, 0x08, 0x09, 0x0A, 0x0B, 0x10, 0x10, 0x10, 0x10, 0x0C, 0x0D, 0x0E, 0x0F, 0x10, 0x10,
    0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x11, 0x10, 0x10, 0x11, 0x11, 0x10, 0x10, 0x10,
    0x11, 0x11, 0x11, 0x10, 0x10, 0x11, 0x11, 0x10, 0x11, 0x11, 0x11, 0x11, 0x10, 0x11, 0x11, 0x11,
    0x11, 0x11, 0x00, 0x01, 0x02, 0x03, 0x11, 0x11, 0x11, 0x11, 0x04, 0x05, 0x06, 0x07, 0x10, 0x10,
    0x11, 0x10, 0x08, 0x09, 0x0A, 0x0B, 0x10, 0x10, 0x11, 0x11, 0x0C, 0x0D, 0x0E, 0x0F, 0x10, 0x10,
    0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x10, 0x10, 0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x10};

/* g_unusedLoadDoneFlag: cleared to 0 at the end of load3DAll; never read (dead). */
int16 g_unusedLoadDoneFlag = 0;
int16 unusedLoadFlag = 0;

/* Private helpers for this translation unit. */
void load3D3(char *);
void load3DT(char *);
void load3DG();

// ==== seg000:0x2874 ====
void load3DAll() {
    load3DG();
    load3DT(regnStr);
    load3D3(regnStr);
    g_unusedLoadDoneFlag = 0;
}

// ==== seg000:0x2898 ====
void load3D3(char *fileName) {
    int16 partIdx;
    char FAR *writePos;
    struct SREGS sregs;
    int16 targetIdx, photoIdx;
    char FAR *objDataEnd;
    int16 chunk;
    strcpyFromDot(fileName, ".3D3");
    if ((diskFilePtr = fopen(fileName, "rb")) == NULL) {
        printError("Open Error on *.3D3");
        return;
    }
    fread(&g_modelFormatMagic, 2, 1, diskFilePtr);
    if (g_modelFormatMagic != SIGNATURE_3D3) {
        printError("Bad Obj file format.");
        fclose(diskFilePtr);
        return;
    }
    fread(&size3d3, 2, 1, diskFilePtr);
    fread(buf3d3, 2, size3d3, diskFilePtr);
    fread(&size3d3_2, 2, 1, diskFilePtr);
    if (size3d3_2 > 0xadd4) {
        printError("Object data too big.");
        fclose(diskFilePtr);
        return;
    }
    objDataEnd = g_world3dData + size3d3_2;
    buf3d3[size3d3] = size3d3_2;
    segread(&sregs);
    for (writePos = g_world3dData; size3d3_2 != 0; size3d3_2 -= chunk, writePos += 0x800) {
        chunk = (size3d3_2 >= 0x800) ? 0x800 : size3d3_2;
        fread(flt15_buf2, 1, chunk, diskFilePtr);
        movedata(sregs.ds, PTR_OFF(flt15_buf2), FP_SEG(writePos), FP_OFF(writePos), chunk);
    }
    fread(&size3d3_3, 1, 1, diskFilePtr);
    if (size3d3_3 != 0) {
        fread(objectPointXSlots, 1, size3d3_3, diskFilePtr);
        fread(objectPointYSlots, 1, size3d3_3, diskFilePtr);
        fread(shapePoolZIndices, 1, size3d3_3, diskFilePtr);
        fread(&size3d3_4, 1, 1, diskFilePtr);
        fread(g_shapeVertValuesX, 2, size3d3_4, diskFilePtr);
        fread(&size3d3_5, 1, 1, diskFilePtr);
        fread(g_modelCornerYTable, 2, size3d3_5, diskFilePtr);
        fread(&size3d3_6, 1, 1, diskFilePtr);
        fread(g_modelCornerPoolZ, 2, size3d3_6, diskFilePtr);
    }
    fclose(diskFilePtr);
    // BUGFIX: this file is never closed, it is opened again below.
    while ((diskFilePtr = fopen("photo.3d3", "rb")) == NULL) {
        setDrawColor(COLOR_BLACK);
        fillRectBoth(0, 40, 319, 45);
        drawStringBothPages("Please insert F15 Disk B", 108, 40, COLOR_WHITE);
        gfx_flipPage();
        misc_getKey();
    }
    gfx_waitRetrace();
    for (targetIdx = 0; targetIdx < 2; targetIdx++) {
        if ((photoIdx = targetData[targetIdx].flags >> 8) != 0) {
            diskFilePtr = fopen("photo.3d3", "rb");
            fread(&g_modelFormatMagic, 2, 1, diskFilePtr);
            fread(&photoEntries, 2, 1, diskFilePtr);
            fread(g_modelOffsetTable, 2, photoEntries, diskFilePtr);
            fread(&size3d3_2, 2, 1, diskFilePtr);
            g_modelOffsetTable[photoEntries] = size3d3_2;
            for (partIdx = 0; partIdx <= photoIdx; partIdx++) {
                chunk = g_modelOffsetTable[partIdx + 1] - g_modelOffsetTable[partIdx];
                // BUGFIX: a part over 0x800 bytes is read over itself, so only what is left after the last full
                // 0x800 bytes gets copied. PHOTO.3D3 has two of these, parts 3 and 12. Each chunk should be
                // copied as it is read.
                while (chunk > 0x800) {
                    fread(flt15_buf2, 1, 0x800, diskFilePtr);
                    chunk -= 0x800;
                }
                segread(&sregs);
                fread(flt15_buf2, 1, chunk, diskFilePtr);
                movedata(sregs.ds, PTR_OFF(flt15_buf2), FP_SEG(objDataEnd), FP_OFF(objDataEnd), chunk);
            }
            objDataEnd += chunk;
            if (targetIdx == 0) {
                buf3d3[size3d3 + 1] = buf3d3[size3d3] + chunk;
            }
            fclose(diskFilePtr);
        }
    }
    if (objDataEnd - g_world3dData > 0xadd4) {
        printError("ObjData overflow");
    }
}

// ==== seg000:0x2c82 ====
void load3DT(char *fileName) {
    int16 shape, cat, dataPos, tile, itemNum;
    strcpyFromDot(fileName, ".3dT");
    if ((diskFilePtr = fopen(fileName, "rb")) == NULL) {
        printError("Open Error on *.3DT");
        return;
    }
    fread(&sign3dt, 2, 1, diskFilePtr);
    if (sign3dt != SIGNATURE_3DT) {
        printError("Bad Tile file format.");
        fclose(diskFilePtr);
        return;
    }
    fread(sizes3dt, 2, 5, diskFilePtr);
    for (cat = 0; cat < 5; cat++) {
        if (sizes3dt[cat] > 32) {
            printError("Too many tiles.");
            return;
        }
        fread(matrix3dt[cat], 2, sizes3dt[cat], diskFilePtr);
    }
    dataPos = 0;
#define GET_MATRIX(BYTE_OFFSET) ((struct TileSceneObject *)(terrainObjBuf + BYTE_OFFSET))
    for (cat = 0; cat < 5; cat++) {
        for (tile = 0; sizes3dt[cat] > tile; tile++) {
            terrainTileStarts[cat][tile] = GET_MATRIX(dataPos);
            for (itemNum = 0; matrix3dt[cat][tile] > itemNum; itemNum++) {
                if (dataPos > MAX_TILE_DATA) {
                    printError("Too much tile data");
                    return;
                }
                fread(&GET_MATRIX(dataPos)->x, 2, 1, diskFilePtr);
                fread(&GET_MATRIX(dataPos)->y, 2, 1, diskFilePtr);
                fread(&GET_MATRIX(dataPos)->z, 2, 1, diskFilePtr);
                fread(&shape, 2, 1, diskFilePtr);
                GET_MATRIX(dataPos)->shape = (uint8)shape;
                dataPos += sizeof(struct TileSceneObject);
            }
        }
    }
    fclose(diskFilePtr);
}

// ==== seg000:0x2e54 ====
void load3DG() {
    int16 unused_1, unused_2, unused_3;
    strcpyFromDot(regnStr, ".3dG");
    while ((diskFilePtr = fopen(regnStr, "rb")) == NULL) {
        drawStringBothPages("Please insert scenario disk", 104, 40, COLOR_WHITE);
        drawStringBothPages("  Press a key when ready", 104, 50, COLOR_WHITE);
        gfx_flipPage();
        misc_getKey();
    }
    gfx_waitRetrace();
    fread(&sign3dg, 2, 1, diskFilePtr);
    if (sign3dg != SIGNATURE_3DG) {
        printError("Bad Grid file format.");
        fclose(diskFilePtr);
        return;
    }
    fread(gridRes3, 1, 16, diskFilePtr);
    fread(gridRes3, 1, 0x100, diskFilePtr);
    fread(gridRes2, 1, 0x200, diskFilePtr);
    fread(gridRes1, 1, 0x200, diskFilePtr);
    fread(gridRes0, 1, 0x200, diskFilePtr);
    fclose(diskFilePtr);
    memcpy(gridResWorld, g_theaterGrids + ((gameVars->theater & 7) * 64), 64);
}

// ==== seg000:0x2f8c ====
void printError(const char *msg) {
    gfx_flipPage();
    drawStringBothPages(msg, 0, 96, COLOR_WHITE);
    getch();
}

// ==== seg000:0x2faf ====
void strcpyFromDot(char *dst, const char *src) {
    char ch;
    while ((ch = *dst) != '.' && ch != 0) {
        dst++;
    }
    strcpy(dst, src);
}
