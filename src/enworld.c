/* enworld.c — world data reading, compiled with /Gs /Oas */
#include "pointers.h"
#include <dos.h>
#include <memory.h>
#include "endata.h"
#include "enworld.h"

/* Private helpers for this translation unit. */
void transferWorldState(void);
int16 openWorldBuf(void);
void transferWorldData(void *ptr, int16 size);
void readFromWorldBuf(void *dest, int16 size, int16 count, FILE *bufHandle);
void writeToWorldBuf(void *dest, int16 size, int16 count, FILE *bufHandle);

static uint8 FAR *worldBuf; /* where to read or write next */

#ifndef NO_ASM
/* These replace the library's, which would split the command line and copy the environment */
void _setargv(void) {
}

void _setenvp(void) {
}
#endif

void loadWorld(void) {
    int16 nameIdx, i;
    openWorldBuf();
    worldBufLoaded = 1;
    transferWorldState();
    placeNames[0] = worldStrBuf;
    nameIdx = 1;
    i = 0;
    while (i < 750) {
        if (worldStrBuf[i] == '\0' && nameIdx < 100) {
            placeNames[nameIdx++] = &worldStrBuf[i + 1];
        }
        i++;
    }
}

void transferWorldState(void) {
    transferWorldData(&mapFormatNumber, 2);
    transferWorldData(&mapObjTotal, 2);
    transferWorldData(&threatObjCount, 2);
    transferWorldData(&firstBaseIndex, 2);
    transferWorldData(targetObjectTable, mapObjTotal << 4);
    transferWorldData(&mapPlanesNumber, 2);
    transferWorldData(mapPlaneList, 36 * mapPlanesNumber);
    transferWorldData(unitSideTable, 100);
    transferWorldData(worldUnitFlags, 100);
    transferWorldData(worldStrBuf, 750);
    transferWorldData(mapCellSides, 0x100);
    transferWorldData(&routeDistOffset, 2);
    transferWorldData(&escortAircraftSlot, 2);
    transferWorldData(&weaponDataBlock, 16);
    transferWorldData(&targetData, 36);
    transferWorldData(replayDataBuf, 0x600);
}

void transferWorldData(void *ptr, int16 size) {
    if (worldBufLoaded != 0) {
        readFromWorldBuf(ptr, size, 1, diskFilePtr);
    } else {
        writeToWorldBuf(ptr, size, 1, diskFilePtr);
    }
}

int16 openWorldBuf(void) {
    worldBuf = (uint8 FAR *)(&commonInfo->worldBuf);
    return 1;
}

void readFromWorldBuf(void *dest, int16 size, int16 count, FILE *bufHandle) {
    char FAR *farDest;
    farDest = (char FAR *)dest;
    movedata(FP_SEG(worldBuf), FP_OFF(worldBuf), FP_SEG(farDest), FP_OFF(farDest), size * count);
    worldBuf += size * count;
}

void writeToWorldBuf(void *dest, int16 size, int16 count, FILE *bufHandle) {
    char FAR *farDest;
    farDest = (char FAR *)dest;
    movedata(FP_SEG(farDest), FP_OFF(farDest), FP_SEG(worldBuf), FP_OFF(worldBuf), size * count);
    worldBuf += size * count;
}

#ifndef NO_ASM
/* not used, start.exe calls its own */
void closeWorldBuf(void) {
}
#endif
