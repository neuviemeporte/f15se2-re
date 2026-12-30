/* stgen.c - reading the .wld file, generating the mission, and passing the world on to egame */
#include "struct.h"
#include "stdata.h"
#include "stgen.h"
#include "st3dload.h"
#include "stterr.h"
#include "sttypes.h"
#include "comm.h"
#include "log.h"
#include "const.h"
#include "shared/common.h"

#include <memory.h>
#include <dos.h>
#include <string.h>
#include <stdio.h>

/* Private helpers for this translation unit. */
void generateMission();
int16 findOrPlaceTarget(int16, int16, int16);
int16 targetDistance(int16, int16);
void placePlaneAtObject(int16, int16);
int16 rangeApprox(int16, int16);
void loadWorldFile(const char *);
int16 computeBearing(int16, int16);
int16 openWorldBuf(const char *filename, const char *mode);
void writeToWorldBuf(const void *ptr, int16 itemsz, int16 count, FILE *stream);
void closeWorldBuf(FILE *stream);
char *formatGridRef(int16, int16, int16);
int16 clampRange(int16, int16, int16);

#define TABLES_START
#include "shared/tables.h"

/* The files of each theater. loadWorldAndGenerateMission copies one of theaterFiles to regionFileName,
 * and the parser replaces the extension. */
char *regionFileName = (char *)"regn.xxx";
const char *theaterFiles[] = {"lb.xxx", "pg.xxx", "vn.xxx", "me.xxx", "nc.xxx", "ce.xxx", "jp.xxx", "na.xxx"};
const char *worldFiles[] = {"Libya.wld", "gulf.wld", "vn.wld", "me.wld", "nc.wld", "ce.wld", "jp.wld", "na.wld"};
#ifndef NO_ASM
char unusedGridRef[] = "XY00";
#endif

/* Targets of the historical missions, one is picked at random */
const int16 scudBustingX[2] = {15808, 9664};
const int16 scudBustingY[2] = {17344, 15296};
const int16 commandControlX[2] = {9920, 10048};
const int16 commandControlY[2] = {8512, 8640};
const int16 bridgesToNowhereX[8] = {18624, 4288, 16576, 17600, 9408, 3776, 4800, 20672};
const int16 bridgesToNowhereY[8] = {10560, 8512, 9536, 9536, 8512, 2880, 1856, 13632};
const int16 babyMilkFactoryX[4] = {12032, 6912, 15616, 5376};
const int16 babyMilkFactoryY[4] = {11008, 4864, 11520, 13568};
const int16 stopTheSpillX = 23232;
const int16 stopTheSpillY = 15040;
const int16 noNukesX[3] = {8448, 2304, 4352};
const int16 noNukesY[3] = {8960, 2304, 1280};
const int16 republicanGuardsX[3] = {19776, 19520, 19776};
const int16 republicanGuardsY[3] = {14656, 14784, 14784};
const int16 saddamsEyesX[3] = {17856, 15680, 3520};
const int16 saddamsEyesY[3] = {15552, 17216, 9408};
const int16 scudBustingSecondaryX[4] = {15552, 15424, 9408, 9280};
const int16 scudBustingSecondaryY[4] = {16960, 17088, 14912, 15040};
/* The third weapon to load for each missionPick, index into playerWeapons[] */
const uint8 historicalWeapon[8] = {
    PLAYERWEAPON_HARM, PLAYERWEAPON_PAVEWAY, PLAYERWEAPON_MAVERICK, PLAYERWEAPON_PAVEWAY,
    PLAYERWEAPON_PAVEWAY, PLAYERWEAPON_PAVEWAY, PLAYERWEAPON_PAVEWAY, PLAYERWEAPON_ROCKEYE_II};

/* The coordinates for each missionPick */
const int16 *targetCoordsXPtrs[8] = {
    saddamsEyesX, commandControlX, scudBustingX, noNukesX,
    babyMilkFactoryX, &stopTheSpillX, bridgesToNowhereX, republicanGuardsX};
const int16 *targetCoordsYPtrs[8] = {
    saddamsEyesY, commandControlY, scudBustingY, noNukesY,
    babyMilkFactoryY, &stopTheSpillY, bridgesToNowhereY, republicanGuardsY};
const int16 targetCoordsCount[9] = {3, 2, 2, 3, 4, 1, 8, 3, 0};

static int16 isCampaignMissionCopy; /* not used */
static int16 theaterMapSaved;       /* the last two bits of the theater; more means more planes at the bases */
static uint8 FAR *worldBuf;         /* where to read or write next */
/* "<column letter><row letter><column digit><row digit>" */
static char gridRefStr[5];

void loadWorldAndGenerateMission() {
    difficulty = gameVars->difficulty;
    theaterMapSaved = gameVars->theater & 3;
    isCampaignMissionCopy = gameVars->isCampaignMission;
    Log(("loadWorldAndGenerateMission(): parsing world %s", worldFiles[gameVars->theater]));
    loadWorldFile(worldFiles[gameVars->theater]);
    strcpy(regionFileName, theaterFiles[gameVars->theater]);
    load3DAll();
    generateMission();
}

void generateMission() {
    int16 randChoice, homeAngle, waypointIdx, unusedL, dayBits, legBearing, sumDistance, passCount, tmp, maxRange, minDist, randIdx, threatType, retryCount, curDist, subIdx, candCount, item, gridY;
    char stackGapAfterBaseDist[2];
    int16 baseDist[2];

    (void)stackGapAfterBaseDist;

    passCount = routeDistOffset = 0;
    minDist = 250;
pickTargets:
    do {
        Log(("generateMission(): outer, %d", passCount));
        passCount++;
        if (passCount > 999) goto setWaypoints;
        do {
            // BUGFIX: findOrPlaceTarget() can return -1 for the fixed coordinates too (for both targets), but
            // that is only checked for the random ones. It then reads targetObjectTable[-1], and should draw
            // again instead.
            if (missionPick != HISTORICAL_NONE) {
                randIdx = randomBelow(targetCoordsCount[missionPick]);
                targetData[0].targetIdx = findOrPlaceTarget(targetCoordsXPtrs[missionPick][randIdx],
                                                            targetCoordsYPtrs[missionPick][randIdx], 1);
            } else {
                do {
                    do {
                        randIdx = randomBelow(224) * 0x80 + 0x840;
                        gridY = randomBelow(224) * 0x80 + 0x840;
                    } while ((mapCellSides[gridY >> MAP_CELL_SHIFT][randIdx >> MAP_CELL_SHIFT] & MAPCELL_SIDE_MASK) != 0);
                } while ((uint16)(targetData[0].targetIdx = findOrPlaceTarget(randIdx, gridY, 1)) == 0xffffu);
            }
            if (missionPick == HISTORICAL_REPUBLICAN_GUARDS) {
                targetData[1].targetIdx = findOrPlaceTarget(targetCoordsXPtrs[missionPick][randIdx],
                                                            targetCoordsYPtrs[missionPick][randIdx] + 40, 2);
            } else if (missionPick == HISTORICAL_SCUD_BUSTING) {
                randIdx = randIdx * 2 + randomBelow(2);
                targetData[1].targetIdx = findOrPlaceTarget(scudBustingSecondaryX[randIdx], scudBustingSecondaryY[randIdx], 2);
            } else if (missionPick == HISTORICAL_BRIDGES_TO_NOWHERE) {
                randIdx = (randomBelow(6) + randIdx + 1) & 7;
                targetData[1].targetIdx = findOrPlaceTarget(bridgesToNowhereX[randIdx], bridgesToNowhereY[randIdx], 2);
            } else {
                do {
                    do {
                        randIdx = randomBelow(224) * 0x80 + 0x840;
                        gridY = randomBelow(224) * 0x80 + 0x840;
                    } while ((mapCellSides[gridY >> MAP_CELL_SHIFT][randIdx >> MAP_CELL_SHIFT] & MAPCELL_SIDE_MASK) != 0);
                    targetData[1].targetIdx = findOrPlaceTarget(randIdx, gridY, 2);
                } while ((targetData[1].targetIdx == -1) || ((missionPick == HISTORICAL_SADDAMS_EYES && (targetObjectTable[targetData[1].targetIdx].threatType == 0))));
            }
        } while ((targetData[0].targetIdx == targetData[1].targetIdx) || (targetDistance(targetData[0].targetIdx, targetData[1].targetIdx) >> 6) > 200);
    } while ((gameVars->theater != THEATER_DESERT_STORM) && (targetObjectTable[targetData[0].targetIdx].objectIdx == targetObjectTable[targetData[1].targetIdx].objectIdx));
    for (subIdx = 0; subIdx < 2; subIdx++) {
        baseDist[subIdx] = 0x7fff;
        for (item = firstBaseIndex; item < mapObjTotal; item++) {
            if (((targetObjectTable[item].flags & (TARGETF_NEUTRAL | TARGETF_FRIENDLY)) != 0) && ((targetObjectTable[item].flags & (TARGETF_AIRFIELD | TARGETF_CARRIER)) != 0) && ((targetObjectTable[item].flags & TARGETF_AIRSTRIP) == 0)) {
                curDist = clampRange(targetDistance(targetData[subIdx].targetIdx, item) + ((targetObjectTable[item].flags & TARGETF_NEUTRAL) != 0 ? randomBelow(100) * 0x40 + 0xc80 : 0), 0, 0x7fff);
                if ((curDist < 0x7000) && (randomBelow(0x500) + curDist < baseDist[subIdx])) {
                    targetData[subIdx].baseIdx = item;
                    baseDist[subIdx] = curDist;
                }
            }
        }
    }
    // BUGFIX: a target without a base in range keeps the old baseIdx. This is only handled for the first target
    // in Desert Storm. It should use the other target's base in all cases, and start over if neither has one.
    if (gameVars->theater != THEATER_DESERT_STORM) {
        sumDistance = (targetDistance(targetData[0].targetIdx, targetData[1].targetIdx) >> 6) + (baseDist[0] >> 6) + (baseDist[1] >> 6);
        if (((passCount + 740 < sumDistance) || (sumDistance < minDist)) && ((targetObjectTable[targetData[0].baseIdx].flags & TARGETF_CARRIER) == 0)) {
            minDist -= 5 - difficulty;
            goto pickTargets;
        }
    } else {
        if (baseDist[0] == 0x7fff) {
            if (baseDist[1] == 0x7fff) goto pickTargets;
            baseDist[0] = baseDist[1];
            targetData[0].baseIdx = targetData[1].baseIdx;
        }
    }
    for (item = 0; item < 2; item++) {
        targetData[item].missionType = MISSION_NONE;
        for (retryCount = 0; retryCount < 2; retryCount++) {
            candCount = 0;
            for (subIdx = 0; subIdx < 56; subIdx++) {
                // BUGFIX: placeNames goes by kind of object, not by target, so this never finds "POW Camp" and one can be
                // picked as a target to destroy or photograph. The index should be the same as for objTargetKind.
                if (objTargetKind[targetObjectTable[targetData[item].targetIdx].objectIdx & OBJECT_ID_MASK] == missionTable[subIdx].objectKind && strcmp(placeNames[targetData[item].targetIdx], "POW Camp") != 0) {
                    if ((retryCount != 0) && (candCount == randChoice)) {
                        targetData[item].missionType = missionTable[subIdx].missionType;
                        targetData[item].missionNum = subIdx;
                        targetData[item].missionCode = missionTable[subIdx].missionCode;
                        if (missionTable[subIdx].special > 0) {
                            targetData[item].missionCode += (missionTable[subIdx].special << 8);
                        }
                    }
                    candCount++;
                }
            }
            randChoice = randomBelow(candCount);
        }
    }
    if ((targetData[0].missionType == MISSION_NONE) || (targetData[1].missionType == MISSION_NONE)) {
        goto pickTargets;
    }
    if ((baseDist[0] < baseDist[1]) && (missionPick == HISTORICAL_NONE)) {
        tmp = targetData[0].targetIdx;
        targetData[0].targetIdx = targetData[1].targetIdx;
        targetData[1].targetIdx = tmp;
        tmp = targetData[0].missionType;
        targetData[0].missionType = targetData[1].missionType;
        targetData[1].missionType = tmp;
        tmp = targetData[0].baseIdx;
        targetData[0].baseIdx = targetData[1].baseIdx;
        targetData[1].baseIdx = tmp;
        tmp = targetData[0].missionNum;
        targetData[0].missionNum = targetData[1].missionNum;
        targetData[1].missionNum = tmp;
        tmp = targetData[0].missionCode;
        targetData[0].missionCode = targetData[1].missionCode;
        targetData[1].missionCode = tmp;
        tmp = baseDist[0];
        baseDist[0] = baseDist[1];
        baseDist[1] = tmp;
    }
    if (targetData[0].missionType == MISSION_LANDING) {
        goto pickTargets;
    }
    escortAircraftSlot = -1;
    if (missionTable[targetData[0].missionNum].special < 0) {
        mapPlaneList[0].spec = -missionTable[targetData[0].missionNum].special;
    }
    if (escortAircraftSlot == 0) {
        mapPlaneList[0].fuel = DEFAULT_FUEL;
    }
    for (item = 0; item < 2; item++) {
        strcpy(targetData[item].coord, getTargetCoordStr(targetData[item].targetIdx));
        if (targetData[item].targetIdx < FIRST_REAL_ITEM) {
            tmp = 0x7fff;
            for (subIdx = FIRST_REAL_ITEM; subIdx < mapObjTotal; subIdx++) {
                if ((targetObjectTable[subIdx].flags & (TARGETF_NEUTRAL | TARGETF_FRIENDLY)) == 0 && targetDistance(subIdx, targetData[item].targetIdx) < tmp && targetObjectTable[subIdx].placeIdx != 0) {
                    tmp = targetDistance(subIdx, targetData[item].targetIdx);
                    targetObjectTable[targetData[item].targetIdx].placeIdx = targetObjectTable[subIdx].placeIdx;
                }
            }
        }
    }
    targetData[0].distance = routeDistOffset >> 4;
setWaypoints:
    playerJetFinePosX = (uint32)(targetObjectTable[targetData[0].baseIdx].mapX) << WORLD_COORD_SHIFT;
    /* Flip y, scale it up, and subtract 1800 unless the base is a carrier.
     * Example: mapY 17088 -> 32768 - 17088 = 15680 -> 15680 << 5 = 501760 -> 501760 - 1800 = 499960 */
    playerJetFinePosY = ((MAP_SIZE - (int32)(targetObjectTable[targetData[0].baseIdx].mapY)) << WORLD_COORD_SHIFT) - (int32)((targetObjectTable[targetData[0].baseIdx].flags & TARGETF_CARRIER) ? 0 : 1800);
    waypoints[WAYPT_PRIMARY].mapX = targetObjectTable[targetData[0].targetIdx].mapX;
    waypoints[WAYPT_PRIMARY].mapY = targetObjectTable[targetData[0].targetIdx].mapY;
    waypoints[WAYPT_START].mapX = (targetObjectTable[targetData[0].baseIdx].mapX / 2) + (waypoints[WAYPT_PRIMARY].mapX / 2);
    waypoints[WAYPT_START].mapY = (targetObjectTable[targetData[0].baseIdx].mapY / 2) + (waypoints[WAYPT_PRIMARY].mapY / 2);
    waypoints[WAYPT_BASE].mapX = targetObjectTable[targetData[1].baseIdx].mapX;
    waypoints[WAYPT_BASE].mapY = targetObjectTable[targetData[1].baseIdx].mapY;
    waypoints[WAYPT_SECONDARY].mapX = targetObjectTable[targetData[1].targetIdx].mapX;
    waypoints[WAYPT_SECONDARY].mapY = targetObjectTable[targetData[1].targetIdx].mapY;
    if (missionPick == HISTORICAL_SCUD_BUSTING) {
        waypoints[WAYPT_SECONDARY].mapX += (rand() & 0x1000) - 0x800;
        waypoints[WAYPT_SECONDARY].mapY += (rand() & 0x1000) - 0x800;
    }
    if (targetData[0].missionCode & 0x10) {
        waypoints[WAYPT_PRIMARY].mapX = ((waypoints[WAYPT_PRIMARY].mapX >> 0xa) << 0xa) + 0x200;
        waypoints[WAYPT_PRIMARY].mapY = ((waypoints[WAYPT_PRIMARY].mapY >> 0xa) << 0xa) + 0x200;
    }
    for (item = 0; item < mapPlanesNumber - LANDING_BASE_AIRCRAFT; item++) {
        if ((mapPlaneList[item].flags & AIRCRAFTF_PATROL) != 0) {
            maxRange = (baseDist[0] / 4) * (4 - difficulty);
            if ((mapPlaneList[item].flags & AIRCRAFTF_AWACS) != 0) {
                maxRange = baseDist[0] << 1;
            }
            do {
                curDist = randomBelow(firstBaseIndex - FIRST_REAL_ITEM) + FIRST_REAL_ITEM;
            } while ((targetObjectTable[curDist].flags & TARGETF_NEUTRAL) || rangeApprox(waypoints[WAYPT_START].mapX - targetObjectTable[curDist].mapX, waypoints[WAYPT_START].mapY - targetObjectTable[curDist].mapY) > (maxRange += 0x10));
            placePlaneAtObject(item, curDist);
            maxRange = 0x3000;
            homeAngle = computeBearing(targetObjectTable[targetData[0].baseIdx].mapX - mapPlaneList[item].mapX, mapPlaneList[item].mapY - targetObjectTable[targetData[0].baseIdx].mapY);
            for (subIdx = 0; subIdx < 8; subIdx++) {
                waypointIdx = randomBelow(firstBaseIndex) + 1;
                if ((targetObjectTable[waypointIdx].flags & TARGETF_FRIENDLY) == 0) {
                    legBearing = computeBearing(targetObjectTable[waypointIdx].mapX - mapPlaneList[item].mapX, mapPlaneList[item].mapY - targetObjectTable[waypointIdx].mapY);
                    if (abs(homeAngle - legBearing) < maxRange) {
                        maxRange = abs(homeAngle - legBearing);
                        mapPlaneList[item].destIdx = waypointIdx;
                        break;
                    }
                }
            }
        }
        if (((mapPlaneList[item].flags & AIRCRAFTF_ESCORT) != 0) && (escortAircraftSlot != -1)) {
            placePlaneAtObject(item, escortStartSiteIndex);
            mapPlaneList[item].fuel = DEFAULT_FUEL;
        }
        if (item != 0) {
            curDist = 0;
            do {
                waypointIdx = randomBelow(firstBaseIndex - FIRST_REAL_ITEM) + FIRST_REAL_ITEM;
            } while ((((targetObjectTable[waypointIdx].flags & (TARGETF_AIRFIELD | TARGETF_AIRSTRIP)) != TARGETF_AIRFIELD) || (targetObjectTable[waypointIdx].use.airfield.aircraftCount != 0)) && curDist++ < 20);
            targetObjectTable[waypointIdx].use.airfield.aircraftType = mapPlaneList[item].spec;
            targetObjectTable[waypointIdx].use.airfield.aircraftCount = randomBelow(theaterMapSaved + 1) + 1;
        }
    }
    for (item = 0; item < threatObjCount; item++) {
        threatType = targetObjectTable[item].threatType;
        if ((threatType != 0) && (threatType != THREATTYPE_OTH)) {
            switch ((gameVars->isCampaignMission != 0) + randomBelow(5) + difficulty) {
            case 0:
            case 1:
            case 3:
                threatType = unitTypeRemapTable[threatType].downgrade;
            case 2:
            case 4:
            case 6:
                break;
            case 5:
            case 7:
            case 8:
                threatType = unitTypeRemapTable[threatType].upgrade;
                break;
            }
            targetObjectTable[item].threatType = threatType;
            if (((targetObjectTable[item].flags & TARGETF_BOAT) != 0) && gameVars->isCampaignMission + difficulty + 2 < randomBelow(10)) {
                targetObjectTable[item].threatType = 0;
            }
        }
    }
    for (randIdx = 0; randIdx < MAP_GRID_SIZE; randIdx++) {
        for (gridY = 0; gridY < MAP_GRID_SIZE; gridY++) {
            if (((mapCellSides[randIdx][gridY] & MAPCELL_UNUSED) != 0) && randomBelow(5) >= difficulty) {
                mapCellSides[randIdx][gridY] &= ~MAPCELL_UNUSED;
            }
        }
    }
    commonInfo->weaponType[1] = PLAYERWEAPON_AMRAAM;
    commonInfo->weaponType[2] = PLAYERWEAPON_MAVERICK;
    commonInfo->weaponType[0] = PLAYERWEAPON_SIDEWINDER;
    if (gameVars->theater == THEATER_DESERT_STORM) {
        commonInfo->weaponType[1] = PLAYERWEAPON_SPARROW;
        if (missionPick != HISTORICAL_NONE) {
            commonInfo->weaponType[2] = historicalWeapon[missionPick];
        }
    }
    unusedL = 0;
    for (item = 0; item < 3; item++) {
        commonInfo->weaponCount[item] = playerWeapons[commonInfo->weaponType[item]].quantity;
    }
    dayBits = targetData[0].missionNum + targetData[1].missionNum;
    nightMode = (dayBits & 3) == 0;
    dayBits = (dayBits & 0xf) << 8;
    if ((targetData[0].missionType == MISSION_PHOTOGRAPH) || (targetData[1].missionType == MISSION_PHOTOGRAPH)) {
        nightMode = 0;
    }
    if ((targetData[0].missionType == MISSION_LANDING) || (targetData[1].missionType == MISSION_LANDING)) {
        nightMode = 1;
    }
    routeDistOffset -= (dayBits + routeDistOffset) % 150;
}

int16 findOrPlaceTarget(int16 wx, int16 wy, int16 slot) {
    int16 objIdx;
    if ((placedTileResult = findNearestTileObject((int32)wx << WORLD_COORD_SHIFT, (MAP_SIZE - (int32)wy) << WORLD_COORD_SHIFT)) != NULL) {
        wx = placedTileResult->x >> WORLD_COORD_SHIFT;
        wy = MAP_SIZE - (placedTileResult->y >> WORLD_COORD_SHIFT);
        for (objIdx = FIRST_REAL_ITEM; objIdx < mapObjTotal; objIdx++) {
            if (wx == targetObjectTable[objIdx].mapX && wy == targetObjectTable[objIdx].mapY) return objIdx;
        }
        targetObjectTable[slot].mapX = wx;
        targetObjectTable[slot].mapY = wy;
        targetObjectTable[slot].objectIdx = placedTileResult->id + SHAPEF_REGION;
        return slot;
    }
    return -1;
}

/* Approximate distance between two entries of targetObjectTable */
int16 targetDistance(int16 idx1, int16 idx2) {
    return rangeApprox(targetObjectTable[idx1].mapX - targetObjectTable[idx2].mapX,
                       targetObjectTable[idx1].mapY - targetObjectTable[idx2].mapY);
}

void placePlaneAtObject(int16 unit, int16 loc) {
    int16 planeType;
    planeType = mapPlaneList[unit].spec;
    mapPlaneList[unit].mapX = targetObjectTable[loc].mapX + 9;
    mapPlaneList[unit].mapY = targetObjectTable[loc].mapY - 12;
    mapPlaneList[unit].worldX = (int32)mapPlaneList[unit].mapX << WORLD_COORD_SHIFT;
    mapPlaneList[unit].worldY = (int32)mapPlaneList[unit].mapY << WORLD_COORD_SHIFT;
    mapPlaneList[unit].alt = targetObjectTable[loc].flags & TARGETF_CARRIER ? CARRIER_DECK_ALTITUDE + 12 : 12;
    mapPlaneList[unit].speed = aircraftTypes[planeType].maxSpeed;
    mapPlaneList[unit].heading = 0xfc00;
    mapPlaneList[unit].pitch = 0;
    mapPlaneList[unit].bank = 0;
    mapPlaneList[unit].flags |= AIRCRAFTF_IN_USE | AIRCRAFTF_PRESENT | AIRCRAFTF_TAKEOFF;
    mapPlaneList[unit].destIdx = loc;
    mapPlaneList[unit].fuel = ((int32)aircraftTypes[planeType].range << 0xd) / mapPlaneList[unit].speed;
}

/* Approximate distance: the longer side plus half of the shorter one */
int16 rangeApprox(int16 dx, int16 dy) {
    int32 dist;
    dx = abs(dx);
    dy = abs(dy);
    dist = (dx > dy) ? (int32)(dy >> 1) + (int32)dx : (int32)(dx >> 1) + (int32)dy;
    if (dist > 0x7fff) {
        dist = 0x7fff;
    }
    return dist;
}

void loadWorldFile(const char *filename) {
    int16 nameIdx, i;
    if ((diskFilePtr = fopen(filename, "rb")) == NULL) return;
    // fread(buffer, size, count, stream)
    fread(&mapFormatNumber, 2, 1, diskFilePtr);
    fread(&mapObjTotal, 2, 1, diskFilePtr);
    fread(&threatObjCount, 2, 1, diskFilePtr);
    fread(&firstBaseIndex, 2, 1, diskFilePtr);
    fread(targetObjectTable, sizeof(struct MapTarget), mapObjTotal, diskFilePtr);
    fread(&mapPlanesNumber, 2, 1, diskFilePtr);
    fread(mapPlaneList, sizeof(struct Aircraft), mapPlanesNumber, diskFilePtr);
    fread(unitSideTable, sizeof(unitSideTable), 1, diskFilePtr);
    fread(worldUnitFlags, sizeof(worldUnitFlags), 1, diskFilePtr);
    fread(objTargetKind, OBJECT_KIND_COUNT, 1, diskFilePtr);
    fread(mapCellSides, 1, sizeof(mapCellSides), diskFilePtr);
    fread(worldStrBuf, 1, sizeof(worldStrBuf), diskFilePtr);
    fclose(diskFilePtr);
    placeNames[0] = worldStrBuf;
    nameIdx = 1;
    // iterate over the place name strings in the world data, find null bytes, build char pointer table
    for (i = 0; i < WORLD_BUFSZ; i++) {
        if (worldStrBuf[i] == 0 && nameIdx < PLACE_NAME_COUNT) {
            placeNames[nameIdx++] = worldStrBuf + i + 1;
        }
    }
}

void exportWorldToComm(const char *filename) {
    /* Likely copied from loadWorldFile(), like the two in saveMissionWorld() of egame */
    int16 i;

    (void)i;
    if ((diskFilePtr = (FILE *)openWorldBuf(filename, "wb")) == NULL) return;
    writeToWorldBuf(&mapFormatNumber, 2, 1, diskFilePtr);
    writeToWorldBuf(&mapObjTotal, 2, 1, diskFilePtr);
    writeToWorldBuf(&threatObjCount, 2, 1, diskFilePtr);
    writeToWorldBuf(&firstBaseIndex, 2, 1, diskFilePtr);
    writeToWorldBuf(targetObjectTable, sizeof(struct MapTarget), mapObjTotal, diskFilePtr);
    writeToWorldBuf(&mapPlanesNumber, 2, 1, diskFilePtr);
    writeToWorldBuf(mapPlaneList, sizeof(struct Aircraft), mapPlanesNumber, diskFilePtr);
    writeToWorldBuf(unitSideTable, sizeof(unitSideTable), 1, diskFilePtr);
    writeToWorldBuf(worldUnitFlags, sizeof(worldUnitFlags), 1, diskFilePtr);
    writeToWorldBuf(worldStrBuf, 1, sizeof(worldStrBuf), diskFilePtr);
    writeToWorldBuf(mapCellSides, 1, sizeof(mapCellSides), diskFilePtr);
    writeToWorldBuf(&routeDistOffset, 2, 1, diskFilePtr);
    writeToWorldBuf(&escortAircraftSlot, 2, 1, diskFilePtr);
    writeToWorldBuf(waypoints, sizeof(struct Waypoint), 4, diskFilePtr);
    writeToWorldBuf(targetData, sizeof(struct Target), 2, diskFilePtr);
    closeWorldBuf(diskFilePtr);
}

/* Called with a message to show, but does nothing. egame has drawStringBothPages() in its place */
void drawMessageStub(const char *msg, int16 x, int16 y, int16 color) {
}

int16 computeBearing(int16 dx, int16 dy) {
    int16 angle, bearing;
    int32 scaled;
    int16 isSteep, larger, ratio;
    if (dx == 0) {
        return (dy > 0) ? BEARING_NORTH : BEARING_SOUTH;
    }
    if (dy == 0) {
        return (dx > 0) ? BEARING_EAST : BEARING_WEST;
    }
    if (abs(dx) > abs(dy)) {
        scaled = (int32)abs(dy) << 0xe;
        larger = abs(dx);
        isSteep = 1;
    } else {
        scaled = (int32)abs(dx) << 0xe;
        larger = abs(dy);
        isSteep = 0;
    }
    ratio = scaled / (int32)larger;
    angle = ((0x2800 - (((int32)abs((0x1333 - ratio)) * (int32)0xb00) >> 0xe)) * (int32)ratio) >> 0xe;
    if (dx > 0) {
        if (dy > 0) {
            bearing = isSteep != 0 ? BEARING_EAST - angle : angle;
        } else {
            bearing = (isSteep != 0) ? angle + BEARING_EAST : BEARING_SOUTH - angle;
        }
    } else {
        if (dy > 0) {
            bearing = (isSteep != 0) ? angle + BEARING_WEST : -angle;
        } else {
            bearing = (isSteep != 0) ? BEARING_WEST - angle : angle + BEARING_SOUTH;
        }
    }
    return bearing;
}

int16 openWorldBuf(const char *filename, const char *mode) {
    worldBuf = (uint8 FAR *)(&commonInfo->worldBuf);
    return 1;
}

#ifndef NO_ASM
/* not used, see worldBuf in comm.h */
void readFromWorldBuf(void *ptr, int16 itemsz, int16 count, FILE *stream) {
    void FAR *farptr;
    farptr = ptr;
    movedata(FP_SEG(worldBuf), FP_OFF(worldBuf), FP_SEG(farptr), FP_OFF(farptr), itemsz * count);
    worldBuf += itemsz * count;
}
#endif

void writeToWorldBuf(const void *ptr, int16 itemsz, int16 count, FILE *stream) {
    const void FAR *farptr;
    farptr = ptr;
    movedata(FP_SEG(farptr), FP_OFF(farptr), FP_SEG(worldBuf), FP_OFF(worldBuf), itemsz * count);
    worldBuf += itemsz * count;
}

void closeWorldBuf(FILE *stream) {
}

char *getTargetCoordStr(int16 idx) {
    return formatGridRef(targetObjectTable[idx].mapX, targetObjectTable[idx].mapY, gameVars->theater);
}

char *formatGridRef(int16 wx, int16 wy, int16 theater) {
    int16 gridOffX, gridOffY;
    (void)theater;
    switch (gameVars->theater) {
    case THEATER_LIBYA:
        strcpy(gridRefStr, "TD00");
        gridOffX = 6;
        gridOffY = 4;
        break;
    case THEATER_PERSIAN_GULF:
        strcpy(gridRefStr, "JZ00");
        gridOffX = 0;
        gridOffY = 0;
        break;
    case THEATER_VIETNAM:
        strcpy(gridRefStr, "XV00");
        gridOffX = 0;
        gridOffY = 0;
        break;
    case THEATER_MIDDLE_EAST:
        strcpy(gridRefStr, "ES00");
        gridOffX = 0;
        gridOffY = 0;
        break;
    case THEATER_NORTH_CAPE:
        strcpy(gridRefStr, "WX00");
        gridOffX = 0;
        gridOffY = 0;
        break;
    case THEATER_CENTRAL_EUROPE:
        strcpy(gridRefStr, "CC00");
        gridOffX = 3;
        gridOffY = 5;
        break;
    case THEATER_DESERT_STORM:
        strcpy(gridRefStr, "HZ00");
        gridOffX = 0;
        gridOffY = 0;
        break;
    default:
        gridRefStr[0] = 0;
        return gridRefStr;
    }
    wx = (((wx >> WORLD_COORD_SHIFT) * 20) >> 0xa) + gridOffX;
    while (wx > 9) {
        wx -= 10;
        gridRefStr[0]++;
    }
    gridRefStr[2] += (int8)wx;
    wy = (((wy >> WORLD_COORD_SHIFT) * 20) >> 0xa) + gridOffY;
    while (wy > 9) {
        wy -= 10;
        gridRefStr[1]--;
    }
    gridRefStr[3] += 9 - (int8)wy;
    return gridRefStr;
}

int16 clampRange(int16 val, int16 lo, int16 hi) {
    if (val > hi) return hi;
    if (val >= lo) return val;
    if (val > -16384) return lo;
    return hi;
}

void buildTargetLabel(int16 idx) {
    strcpy(stringBuffer, placeNames[targetObjectTable[idx].objectIdx & OBJECT_ID_MASK]);
    if (strlen(placeNames[targetObjectTable[idx].placeIdx]) != 0) {
        if (strlen(placeNames[targetObjectTable[idx].objectIdx & OBJECT_ID_MASK]) != 0) {
            strcat(stringBuffer, " at ");
        }
        strcat(stringBuffer, placeNames[targetObjectTable[idx].placeIdx]);
    }
    if ((int16)strlen(stringBuffer) > 30) {
        stringBuffer[29] = '.';
        stringBuffer[30] = 0;
    }
}
