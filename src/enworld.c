/* enworld.c — world data reading, compiled with /Gs /Oas */
#include <dos.h>
#include <memory.h>
#include "endata.h"
#include "enworld.h"

/* Private helpers for this translation unit. */
void transferWorldState(void);
int16 openWorldBuf(void);
void transferWorldData(void *ptr, int16 size);
void readFromWorldBuf(void *ptr, int16 itemsz, int16 count, FILE *unused);
void writeToWorldBuf(const void *ptr, int16 itemsz, int16 count, FILE *unused);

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
    for (i = 0; i < WORLD_BUFSZ; i++) {
        if (worldStrBuf[i] == '\0' && nameIdx < PLACE_NAME_COUNT) {
            placeNames[nameIdx++] = &worldStrBuf[i + 1];
        }
    }
}

void transferWorldState(void) {
    transferWorldData(&mapFormatNumber, 2);
    transferWorldData(&mapObjTotal, 2);
    transferWorldData(&threatObjCount, 2);
    transferWorldData(&firstBaseIndex, 2);
    transferWorldData(targetObjectTable, mapObjTotal * (int16)sizeof(struct MapTarget));
    transferWorldData(&mapPlanesNumber, 2);
    transferWorldData(mapPlaneList, mapPlanesNumber * (int16)sizeof(struct Aircraft));
    transferWorldData(unitSideTable, sizeof(unitSideTable));
    transferWorldData(worldUnitFlags, sizeof(worldUnitFlags));
    transferWorldData(worldStrBuf, sizeof(worldStrBuf));
    transferWorldData(mapCellSides, sizeof(mapCellSides));
    transferWorldData(&routeDistOffset, 2);
    transferWorldData(&escortAircraftSlot, 2);
    transferWorldData(waypoints, sizeof(waypoints));
    transferWorldData(targetData, sizeof(targetData));
    transferWorldData(missionTrackRecords, sizeof(missionTrackRecords));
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

void readFromWorldBuf(void *ptr, int16 itemsz, int16 count, FILE *unused) {
    void FAR *farptr;
    farptr = ptr;
    movedata(FP_SEG(worldBuf), FP_OFF(worldBuf), FP_SEG(farptr), FP_OFF(farptr), itemsz * count);
    worldBuf += itemsz * count;
}

void writeToWorldBuf(const void *ptr, int16 itemsz, int16 count, FILE *unused) {
    const void FAR *farptr;
    farptr = ptr;
    movedata(FP_SEG(farptr), FP_OFF(farptr), FP_SEG(worldBuf), FP_OFF(worldBuf), itemsz * count);
    worldBuf += itemsz * count;
}

#ifndef NO_ASM
/* not used, see worldBuf in comm.h. Unlike the one of start it can't have the FILE * as a parameter, as that
 * gives it a stack frame here */
void closeWorldBuf(void) {
}
#endif
