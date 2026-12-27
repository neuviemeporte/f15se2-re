/* Mission generation */
// offsets based on F-15 SE2 v451.03 start.exe (unpacked) MD5: 4dbb0b34cb26b030a7f62fd5067603e1
#include "struct.h"
#include "stcode.h"
#include "stdata.h"
#include "stgen.h"
#include "st3dload.h"
#include "stterr.h"
#include "pointers.h"
#include "comm.h"
#include "log.h"
#include "const.h"
#include "shared/common.h"

#include <memory.h>
#include <dos.h>
#include <stdarg.h>
#include <time.h>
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
void writeToWorldBuf(const void *ptr, int16 itemsz, int16 count, FILE *unused);
void closeWorldBuf(FILE *);
char *formatGridRef(int16, int16, int16);
int16 clampRange(int16, int16, int16);

/* Waypoints: halfway to the first target, both targets, and the base after the second one.
 * exportWorldToComm writes the first eight. */
int16 missionMidX = 0;
int16 missionMidY = 0;
uint16 missionTargetX = 0;
uint16 missionTargetY = 0;
int16 missionTarget2X = 0;
int16 missionTarget2Y = 0;
int16 missionBase2X = 0;
int16 missionBase2Y = 0;
#ifndef NO_ASM
int16 unusedWaypointX = 0;
int16 unusedWaypointY = 0;

/* start.exe contains tables of egame.exe that it doesn't use, see egdata.c */
const struct ThreatType unusedThreatTypes[] = {
    {"None", 0, 0, 0},
    {"SA-2", 200, 3, 0},
    {"SA-5", 350, 2, 0},
    {"SA-8B", 125, 5, 0},
    {"SA-10", 320, 7, 1},
    {"SA-11", 200, 5, 0},
    {"SA-12", 290, 6, 1},
    {"SA-13", 125, 3, 0},
    {"SA-N-4", 200, 4, 1},
    {"SA-N-5", 150, 3, 0},
    {"SA-N-6", 320, 6, 1},
    {"SA-N-7", 200, 5, 0},
    {"Hawk", 175, 6, 1},
    {"Rapier", 75, 8, 0},
    {"Tiger", 65, 4, 0},
    {"Seacat", 200, 2, 0},
    {"IL76", 200, 8, 3},
    {"", 50, 5, 0},
    {"", 70, 6, 0},
    {"", 80, 7, 1},
    {"", 100, 8, 1},
    {"OTH", 500, 5, 1},
    {"", 40, 3, 0},
};
#endif

/* start uses only the speed and the range */
extern const struct AircraftType aircraftTypes[19] = {
    {"MIG-23", " Flogger", 740, 560, 3, 17, 10, 2, 0},
    {"MIG-25", " Foxbat", 570, 700, 2, 18, 0, 2, 0},
    {"MIG-29", " Fulcrum", 700, 400, 5, 19, 20, 2, 0},
    {"F-1", " Mirage", 790, 930, 3, 20, 0, 2, 0},
    {"Su-27", " Flanker", 725, 715, 4, 19, 20, 2, 0},
    {"IL-76", " Mainstay", 400, 4000, 1, 16, 12, 2, 0},
    {"F-4E", " Phantom", 800, 520, 4, 18, 11, 2, 0},
    {"F-14", " Tomcat", 800, 800, 4, 19, 8, 2, 0},
    {"F-18", " Hornet", 660, 461, 5, -1, 0, 2, 0},
    {"An-72", " Coaler", 350, 620, 2, 0, 9, 2, 0},
    {"F-18", " Hornet", 660, 461, 5, -1, 4, 2, 0},
    {"MIG-23", " Flogger", 740, 560, 3, 0, 4, 2, 0},
    {"F-14", " Tomcat", 800, 800, 4, -1, 8, 2, 0},
    {"F-4E", " Phantom", 800, 520, 4, -1, 11, 2, 0},
    {"MIG-17", " Fresco", 550, 300, 3, 17, 16, 2, 0},
    {"Tu-95", " Bear", 410, 5100, 1, 0, 18, 2, 0},
    {"Mi-24", " Hind", 200, 300, 1, 17, 19, 2, 0},
    {"F-5", " Tiger", 500, 250, 3, 22, 22, 2, 0},
    {"767", " Boeing", 400, 1000, 1, -1, 18, 2, 0},
};

#ifndef NO_ASM
const struct WeaponSpec unusedSams[39] = {
    {"None", 0, 0, WCLASS_HEAT_REAR, 1, 19},
    {"SA-2", 125, 2000, WCLASS_RADAR_1, 4, 19},
    {"SA-5", 150, 1800, WCLASS_RADAR_1, 1, 19},
    {"SA-8B", 65, 1200, WCLASS_RADAR_2, 3, 19},
    {"SA-10", 125, 1800, WCLASS_RADAR_3, 2, 19},
    {"SA-11", 100, 1500, WCLASS_RADAR_2, 3, 19},
    {"SA-12", 150, 2000, WCLASS_RADAR_3, 2, 19},
    {"SA-13", 65, 900, WCLASS_HEAT_REAR, 4, 19},
    {"SA-N-4", 30, 1200, WCLASS_RADAR_2, 3, 19},
    {"SA-N-5", 30, 900, WCLASS_HEAT, 4, 19},
    {"SA-N-6", 125, 1800, WCLASS_RADAR_3, 2, 19},
    {"SA-N-7", 100, 1500, WCLASS_RADAR_2, 3, 19},
    {"Hawk", 125, 900, WCLASS_RADAR_2, 3, 19},
    {"Rapier", 65, 1200, WCLASS_RADAR_2, 4, 19},
    {"Tiger", 30, 900, WCLASS_RADAR_1, 3, 19},
    {"Seacat", 30, 900, WCLASS_RADAR_1, 3, 19},
    {"AA-2", 14, 1500, WCLASS_HEAT, 4, 19},
    {"AA-8", 12, 1800, WCLASS_HEAT_REAR, 5, 19},
    {"AA-6", 50, 2400, WCLASS_RADAR_2, 2, 19},
    {"AA-7", 34, 1800, WCLASS_RADAR_2, 2, 19},
    {"AA-9", 82, 2000, WCLASS_RADAR_2, 3, 19},
    {"AA-10", 64, 2000, WCLASS_RADAR_3, 4, 19},
    {"AIM120", 32, 2400, WCLASS_AIR_TO_AIR, 4, 1},
    {"AIM-9", 17, 2000, WCLASS_AIR_TO_AIR, 8, 1},
    {"HARM", 20, 1200, WCLASS_ANTI_RADAR, 2, 1},
    {"Penguin", 32, 500, WCLASS_ANTI_SHIP, 2, 19},
    {"Harpoon", 60, 500, WCLASS_ANTI_SHIP, 2, 19},
    {"AGM-65", 32, 800, WCLASS_AIR_TO_GROUND, 2, 13},
    {"LGBOMB", 10, 0, WCLASS_GUIDED_BOMB, 2, 15},
    {"RTBOMB", 0, 0, WCLASS_RETARDED_BOMB, 2, 15},
    {"FFBOMB", 0, 0, WCLASS_FREE_FALL_BOMB, 2, 15},
    {"AIM-7W", 44, 2400, WCLASS_RADAR_2, 4, 1},
    {"AIM-9W", 12, 2000, WCLASS_HEAT_REAR, 5, 1},
    {"SA-14", 16, 900, WCLASS_HEAT_REAR, 5, 1},
    {"AA-6", 50, 2400, WCLASS_HEAT, 2, 19},
    {"AA-7", 34, 1800, WCLASS_HEAT, 2, 19},
    {"AA-9", 82, 2000, WCLASS_HEAT, 3, 19},
    {"AA-10", 64, 2000, WCLASS_HEAT_REAR, 4, 19},
    {"Equip.", 0, 0, WCLASS_RETARDED_BOMB, 0, 14},
};
#endif

/* What the unit at a target is replaced with to make the mission harder or easier */
extern const struct UnitTypeRemap unitTypeRemapTable[] = {
    {0, 0},
    {2, 0},
    {6, 1},
    {7, 3},
    {6, 2},
    {5, 7},
    {4, 2},
    {5, 3},
    {8, 0},
    {8, 0},
    {10, 11},
    {11, 9},
    {12, 13},
    {12, 14},
    {13, 14},
    {15, 0},
    {4, 5000},
    {0, 12},
    {18, 3},
    {0, 4},
    {1, 4},
    {5, 6},
    {0, 0},
};

#ifndef NO_ASM
int16 unusedSpecIndex = 0;
int16 unusedGunAmmo = 650;
int16 unusedAltitude = 0;
#endif
int16 difficultySaved = 1;
#ifndef NO_ASM
int16 unusedDifficulty = 1;
#endif
int16 nightMissionFlag = 0;
#ifndef NO_ASM
int16 unusedInputFlag = 0;
int16 unusedViewFlag = 1;
int16 unusedHudFlag = 1;
int16 unusedFrameRate = 4;
#endif

/* start uses only the quantity */
extern const struct PlayerWeapon playerWeapons[20] = {
    {"AIM-9M", "Sidewinder", 23, 4},
    {"AIM-120", "AMRAAM ", 22, 4},
    {"AGM-88A", "HARM", 24, 4},
    {"AIM-7M", "Sparrow", 22, 4},
    {"AGM-86A", "Harpoon", 26, 1},
    {"AGM-65D", "Maverick", 27, 6},
    {"GBU-12", "Paveway", 28, 8},
    {"Mk 20", "Rockeye", 29, 2},
    {"Dndl", "Durandal", 29, 2},
    {"Mk 82-0", "Slick", 30, 3},
    {"Mk 82-1", "Snakeye", 29, 3},
    {"Mk 20", "Rockeye II", 28, 4},
    {"Mk 122", "Fireeye", 30, 2},
    {"CBU-72", "Fuel-Air", 28, 2},
    {"Mk 35", "IN Cluster", 29, 2},
    {"ISC B-1", "Minelets", 29, 1},
    {"135 mm", "Camera", -1, 1},
    {"1900lbs", "Extra Fuel", -2, 1},
    {"20 mm", "Guns", 0, 1},
    {"Special", "Equip", 38, 1},
};

#ifndef NO_ASM
const int8 unusedTargetCompat[20][13] = {
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 2, 6, 2, 0, 2, 5},
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 6},
    {2, 1, 2, 2, 3, 4, 3, 3, 4, 4, 4, 1, 2},
    {4, 1, 2, 4, 5, 5, 4, 4, 5, 4, 4, 1, 3},
    {0, 0, 4, 4, 0, 0, 5, 5, 4, 4, 5, 0, 4},
    {0, 8, 0, 0, 2, 1, 0, 0, 0, 0, 0, 0, 0},
    {3, 1, 3, 4, 1, 1, 4, 2, 3, 3, 4, 0, 3},
    {0, 1, 4, 4, 0, 0, 4, 0, 2, 0, 4, 0, 0},
    {1, 1, 4, 4, 1, 1, 4, 4, 4, 4, 4, 1, 3},
    {2, 0, 4, 4, 0, 2, 5, 3, 3, 2, 5, 1, 3},
    {4, 0, 0, 6, 0, 5, 0, 0, 0, 4, 0, 5, 2},
    {1, 0, 6, 4, 0, 0, 6, 6, 3, 6, 6, 0, 3},
    {0, 6, 0, 3, 0, 0, 2, 3, 0, 0, 3, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
    {3, 0, 4, 4, 0, 2, 4, 4, 3, 4, 5, 0, 3},
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
};
struct Decoy unusedMapEvents[4] = {{0}};
struct Particle unusedParticles[8] = {{0}};
int16 unusedParticleSlot = 0;
const int16 unusedManeuverTable[3][8][8] = {
    {
        {3, 3, 2, 1, 0, -1, -2, -1},
        {3, 2, 2, 2, 1, 1, 1, 2},
        {3, 3, 3, 2, 2, 2, 3, 3},
        {3, 3, 3, 3, 3, -3, -3, -3},
        {3, 3, 3, -3, -3, -3, -3, -3},
        {-3, -3, -2, -2, -2, -3, -3, -3},
        {-2, -1, -1, -1, -2, -2, -2, -3},
        {1, 2, 1, 0, -1, -2, -3, -3},
    },
    {
        {2, 3, 2, 2, 1, 1, 1, -2},
        {4, 4, 3, 2, 1, 4, 4, 4},
        {4, 4, 4, 4, -2, 4, 4, 4},
        {4, 4, -4, -4, 4, 4, 4, 4},
        {-4, -4, -4, -4, 4, 4, -4, -4},
        {-4, -4, -4, 2, -4, -4, -4, -4},
        {-4, -4, -4, -1, -3, -4, -4, -4},
        {2, -1, -1, -1, -2, -2, -3, -1},
    },
    {
        {2, 3, 2, 2, 1, 1, -1, -2},
        {4, 4, 3, 2, 1, 4, -4, 4},
        {4, 4, 4, 4, 0x0100, 4, 0x0100, 0x0100},
        {0x0100, 4, -4, -4, 0x0200, 4, 0x0100, 0x0100},
        {0x0100, 0x0100, -4, 0x0200, 4, 4, -4, 0x0100},
        {0x0100, 0x0100, -4, 4, -4, -4, -4, -4},
        {-4, 4, 0x0100, -1, -3, -4, -4, -4},
        {2, 1, -1, -1, -2, -2, -3, -1},
    },
};
struct Projectile unusedProjectiles[12] = {{0}};
#endif

/* The missions there are for each kind of target */
extern const struct MissionTableEntry missionTable[56] = {
    {0x0F, 7, 4, 1, 0x2F, 0},
    {0x0F, 7, 4, 1, 0x2F, 0},
    {0x0F, 1, 3, 1, 0x3A, 0},
    {0x0F, 6, 3, 1, 0x3A, 0},
    {0x0F, 3, 1, 2, 0, 0},
    {0x0F, 6, 2, 2, 0, 0},
    {0x0F, 6, 2, 3, 0, 1},
    {0x0F, 7, 1, 4, 0, 0},
    {0x0F, 6, 2, 4, 0, 0},
    {0x0F, 1, 1, 5, 0, 0},
    {0x0F, 7, 2, 5, 0, 0},
    {0x0F, 7, 1, 6, 0, 9},
    {0x0F, 4, 2, 6, 0, 9},
    {0x0F, 3, 1, 7, 0, 4},
    {0x0F, 7, 2, 7, 0, 4},
    {0x0F, 7, 1, 22, 0, 5},
    {0x0F, 7, 2, 22, 0, 5},
    {0x0F, 7, 1, 22, 0, 6},
    {0x0F, 7, 2, 22, 0, 6},
    {0x0F, 3, 1, 22, 0x22, 6},
    {0x0F, 7, 2, 22, 0x22, 6},
    {0x03, 3, 1, 23, 0, 11},
    {0x03, 7, 2, 23, 0x02, 11},
    {0x0F, 1, 1, 10, 0, 3},
    {0x0F, 6, 2, 10, 0, 3},
    {0x0F, 7, 1, 12, 0, 7},
    {0x03, 7, 2, 12, 0x02, 7},
    {0x03, 7, 2, 12, 0, 7},
    {0x03, 7, 1, 13, 0, 1},
    {0x03, 7, 2, 13, 0, 1},
    {0x02, 3, 1, 14, 0, 8},
    {0x02, 7, 2, 14, 0, 8},
    {0x03, 3, 1, 15, 0, 2},
    {0x03, 7, 2, 15, 0, 2},
    {0x0F, 3, 1, 16, 0, 0},
    {0x0F, 6, 2, 16, 0, 0},
    {0x0F, 3, 1, 17, 0x22, 0},
    {0x03, 7, 2, 17, 0x22, 0},
    {0x0F, 3, 1, 18, 0, 0},
    {0x0F, 6, 2, 18, 0, 0},
    {0x0F, 1, 1, 19, 0, 0},
    {0x0F, 7, 2, 19, 0, 0},
    {0x0B, 7, 1, 9, 0, 0},
    {0x0B, 7, 2, 9, 0, 0},
    {0x0C, 6, 2, 9, 0x02, 0},
    {0x0F, 6, 1, 20, 0, 0},
    {0x0F, 6, 2, 20, 0, 0},
    {0x0C, 6, 5, 21, 0, 0},
    {0x03, 7, 5, 21, 0, 0},
    {0x0C, 6, 7, 21, 0, 0},
    {0x03, 3, 7, 21, 0, 0},
    {0x0B, 1, 7, 21, 0, 0},
    {0x0F, 3, 6, 21, 0, -15},
    {0x0C, 6, 8, 21, 0, -15},
    {0x0D, 6, 8, 21, 0, -5},
    {0x0F, 7, 8, 21, 0, -2},
};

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
extern const int16 bridgesToNowhereX[8] = {18624, 4288, 16576, 17600, 9408, 3776, 4800, 20672};
extern const int16 bridgesToNowhereY[8] = {10560, 8512, 9536, 9536, 8512, 2880, 1856, 13632};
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
extern const int16 scudBustingSecondaryX[4] = {15552, 15424, 9408, 9280};
extern const int16 scudBustingSecondaryY[4] = {16960, 17088, 14912, 15040};
extern const uint8 historicalWeapon[8] = {2, 6, 5, 6, 6, 6, 6, 11};

/* Pointer arrays: target coordinates per mission pick index */
const int16 *targetCoordsXPtrs[8] = {
    saddamsEyesX, commandControlX, scudBustingX, noNukesX,
    babyMilkFactoryX, &stopTheSpillX, bridgesToNowhereX, republicanGuardsX};
const int16 *targetCoordsYPtrs[8] = {
    saddamsEyesY, commandControlY, scudBustingY, noNukesY,
    babyMilkFactoryY, &stopTheSpillY, bridgesToNowhereY, republicanGuardsY};
extern const int16 targetCoordsCount[9] = {3, 2, 2, 3, 4, 1, 8, 3, 0};

static int16 isCampaignMissionCopy; /* not used */
static int16 theaterMapSaved;       /* the last two bits of the theater; more means more planes at the bases */
static uint8 FAR *worldBuf;         /* where to read or write next */
/* "<column letter><row letter><column digit><row digit>" */
static char gridRefStr[5];

void loadWorldAndGenerateMission() {
    difficultySaved = gameVars->difficulty;
    theaterMapSaved = gameVars->theater & 3;
    isCampaignMissionCopy = gameVars->isCampaignMission;
    Log(("loadWorldAndGenerateMission(): parsing world %s", worldFiles[gameVars->theater]));
    loadWorldFile(worldFiles[gameVars->theater]);
    strcpy(regionFileName, theaterFiles[gameVars->theater]);
    load3DAll();
    generateMission();
}

void generateMission() {
    int16 randChoice, homeAngle, waypointIdx, unusedL, dayBits, legBearing, sumDistance, passCount, tmp, maxRange, minDist, randIdx, threatType, retryCount, curDist, subIdx, candCount, item, gridY, unusedK, baseDist[2];

    (void)unusedK;

    passCount = routeDistOffset = 0;
    minDist = 250;
restart_40a8:
    do {
        Log(("generateMission(): outer, %d", passCount));
        passCount = passCount + 1;
        if (999 < passCount) goto counterMore1k;
        do {
            // BUGFIX: findOrPlaceTarget() can return -1 for the fixed coordinates too (for both targets), but
            // that is only checked for the random ones. It then reads targetObjectTable[-1], and should draw
            // again instead.
            if (missionPick != -1) {
                randIdx = randomBelow(targetCoordsCount[missionPick]);
                targetData[0].targetIdx = findOrPlaceTarget(targetCoordsXPtrs[missionPick][randIdx],
                                                          targetCoordsYPtrs[missionPick][randIdx], 1);
            } else {
                do {
                    do {
                        randIdx = randomBelow(224) * 0x80 + 0x840;
                        gridY = randomBelow(224) * 0x80 + 0x840;
                    } while ((mapCellSides[(randIdx >> 0xb) + ((gridY >> 0xb) * 16)] & 3) != 0);
                } while ((uint16)(targetData[0].targetIdx = findOrPlaceTarget(randIdx, gridY, 1)) == 0xffffu);
            }
            if (missionPick == 7) {
                targetData[1].targetIdx = findOrPlaceTarget(targetCoordsXPtrs[missionPick][randIdx],
                                                          targetCoordsYPtrs[missionPick][randIdx] + 40, 2);
            } else if (missionPick == 2) {
                randIdx = randIdx * 2 + randomBelow(2);
                targetData[1].targetIdx = findOrPlaceTarget(scudBustingSecondaryX[randIdx], scudBustingSecondaryY[randIdx], 2);
            } else if (missionPick == 6) {
                randIdx = (randomBelow(6) + randIdx + 1) & 7;
                targetData[1].targetIdx = findOrPlaceTarget(bridgesToNowhereX[randIdx], bridgesToNowhereY[randIdx], 2);
            } else {
                do {
                    do {
                        randIdx = randomBelow(224) * 0x80 + 0x840;
                        gridY = randomBelow(224) * 0x80 + 0x840;
                    } while ((mapCellSides[(randIdx >> 0xb) + (gridY >> 0xb) * 16] & 3) != 0);
                    targetData[1].targetIdx = findOrPlaceTarget(randIdx, gridY, 2);
                } while ((targetData[1].targetIdx == -1) || ((missionPick == 0 && (targetObjectTable[targetData[1].targetIdx].unitType == 0))));
            }
        } while ((targetData[0].targetIdx == targetData[1].targetIdx) || (targetDistance(targetData[0].targetIdx, targetData[1].targetIdx) >> 6) > 200);
    } while ((gameVars->theater != THEATER_DESERT_STORM) && (targetObjectTable[targetData[0].targetIdx].objectIdx == targetObjectTable[targetData[1].targetIdx].objectIdx));
    for (subIdx = 0; subIdx < 2; subIdx++) {
        baseDist[subIdx] = 0x7fff;
        for (item = firstBaseIndex; item < mapObjTotal; item++) {
            if (((targetObjectTable[item].targetFlags & (TARGETF_NEUTRAL | TARGETF_FRIENDLY)) != 0) && ((targetObjectTable[item].targetFlags & (TARGETF_AIRFIELD | TARGETF_CARRIER)) != 0) && ((targetObjectTable[item].targetFlags & TARGETF_AIRSTRIP) == 0)) {
                curDist = clampRange(targetDistance(targetData[subIdx].targetIdx, item) + ((targetObjectTable[item].targetFlags & TARGETF_NEUTRAL) != 0 ? randomBelow(100) * 0x40 + 0xc80 : 0), 0, 0x7fff);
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
        if (((passCount + 740 < sumDistance) || (sumDistance < minDist)) && ((targetObjectTable[targetData[0].baseIdx].targetFlags & TARGETF_CARRIER) == 0)) {
            minDist -= 5 - difficultySaved;
            goto restart_40a8;
        }
    } else {
        if (baseDist[0] == 0x7fff) {
            if (baseDist[1] == 0x7fff) goto restart_40a8;
            baseDist[0] = baseDist[1];
            targetData[0].baseIdx = targetData[1].baseIdx;
        }
    }
    for (item = 0; item < 2; item++) {
        targetData[item].missionType = 0;
        for (retryCount = 0; retryCount < 2; retryCount++) {
            candCount = 0;
            for (subIdx = 0; subIdx < 56; subIdx++) {
                if (objTargetKind[targetObjectTable[targetData[item].targetIdx].objectIdx & 0x7f] == missionTable[subIdx].objectKind && strcmp(placeNames[targetData[item].targetIdx], "POW Camp") != 0) {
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
    if ((targetData[0].missionType == 0) || (targetData[1].missionType == 0)) {
        goto restart_40a8;
    }
    if ((baseDist[0] < baseDist[1]) && (missionPick == -1)) {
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
    if (targetData[0].missionType == 4) {
        goto restart_40a8;
    }
    escortAircraftSlot = 0xffff;
    if (missionTable[targetData[0].missionNum].special < 0) { // 459e
        mapPlaneList[0].planeType = -missionTable[targetData[0].missionNum].special;
    }
    if (escortAircraftSlot == 0) {
        mapPlaneList[0].fuel = DEFAULT_FUEL;
    }
    for (item = 0; item < 2; item++) {
        strcpy(targetData[item].coord, getTargetCoordStr(targetData[item].targetIdx));
        if (targetData[item].targetIdx < FIRST_REAL_ITEM) {
            tmp = 0x7fff;
            for (subIdx = FIRST_REAL_ITEM; subIdx < mapObjTotal; subIdx++) {
                if ((targetObjectTable[subIdx].targetFlags & (TARGETF_NEUTRAL | TARGETF_FRIENDLY)) == 0 && targetDistance(subIdx, targetData[item].targetIdx) < tmp && targetObjectTable[subIdx].unitRef != 0) {
                    tmp = targetDistance(subIdx, targetData[item].targetIdx);
                    targetObjectTable[targetData[item].targetIdx].unitRef = targetObjectTable[subIdx].unitRef;
                }
            }
        }
    }
    targetData[0].distance = routeDistOffset >> 4;
counterMore1k:
    playerJetFinePosX = (uint32)(targetObjectTable[targetData[0].baseIdx].mapX) << WORLD_COORD_SHIFT;
    /* Flip y, scale it up, and subtract 1800 unless the base is a carrier.
     * Example: mapY 17088 -> 32768 - 17088 = 15680 -> 15680 << 5 = 501760 -> 501760 - 1800 = 499960 */
    playerJetFinePosY = ((0x8000 - (int32)(targetObjectTable[targetData[0].baseIdx].mapY)) << WORLD_COORD_SHIFT) - (int32)((targetObjectTable[targetData[0].baseIdx].targetFlags & TARGETF_CARRIER) ? 0 : 0x708);
    missionTargetX = targetObjectTable[targetData[0].targetIdx].mapX;
    missionTargetY = targetObjectTable[targetData[0].targetIdx].mapY;
    missionMidX = (targetObjectTable[targetData[0].baseIdx].mapX / 2) + (missionTargetX / 2);
    missionMidY = (targetObjectTable[targetData[0].baseIdx].mapY / 2) + (missionTargetY / 2);
    missionBase2X = targetObjectTable[targetData[1].baseIdx].mapX;
    missionBase2Y = targetObjectTable[targetData[1].baseIdx].mapY;
    missionTarget2X = targetObjectTable[targetData[1].targetIdx].mapX;
    missionTarget2Y = targetObjectTable[targetData[1].targetIdx].mapY;
    if (missionPick == 2) {
        missionTarget2X += (rand() & 0x1000) - 0x800;
        missionTarget2Y += (rand() & 0x1000) - 0x800;
    }
    if (targetData[0].missionCode & 0x10) {
        missionTargetX = ((missionTargetX >> 0xa) << 0xa) + 0x200;
        missionTargetY = ((missionTargetY >> 0xa) << 0xa) + 0x200;
    }
    for (item = 0; item < mapPlanesNumber - 4; item++) {
        if ((mapPlaneList[item].flags & AIRCRAFTF_PATROL) != 0) {
            maxRange = (baseDist[0] / 4) * (4 - difficultySaved);
            if ((mapPlaneList[item].flags & AIRCRAFTF_AWACS) != 0) {
                maxRange = baseDist[0] << 1;
            }
            do {
                curDist = randomBelow(firstBaseIndex - FIRST_REAL_ITEM) + FIRST_REAL_ITEM;
            } while ((targetObjectTable[curDist].targetFlags & TARGETF_NEUTRAL) || rangeApprox(missionMidX - targetObjectTable[curDist].mapX, missionMidY - targetObjectTable[curDist].mapY) > (maxRange += 0x10));
            placePlaneAtObject(item, curDist);
            maxRange = 0x3000;
            homeAngle = computeBearing(targetObjectTable[targetData[0].baseIdx].mapX - mapPlaneList[item].x, mapPlaneList[item].y - targetObjectTable[targetData[0].baseIdx].mapY);
            for (subIdx = 0; subIdx < 8; subIdx++) {
                waypointIdx = randomBelow(firstBaseIndex) + 1;
                if ((targetObjectTable[waypointIdx].targetFlags & TARGETF_FRIENDLY) == 0) {
                    legBearing = computeBearing(targetObjectTable[waypointIdx].mapX - mapPlaneList[item].x, mapPlaneList[item].y - targetObjectTable[waypointIdx].mapY);
                    if (abs(homeAngle - legBearing) < maxRange) {
                        maxRange = abs(homeAngle - legBearing);
                        mapPlaneList[item].waypointIdx = waypointIdx;
                        break;
                    }
                }
            }
        }
        if (((mapPlaneList[item].flags & AIRCRAFTF_ESCORT) != 0) && (escortAircraftSlot != -1)) {
            placePlaneAtObject(item, escortHomeLocation);
            mapPlaneList[item].fuel = DEFAULT_FUEL;
        }
        if (item != 0) {
            curDist = 0;
            do {
                waypointIdx = randomBelow(firstBaseIndex - FIRST_REAL_ITEM) + FIRST_REAL_ITEM;
            } while ((((targetObjectTable[waypointIdx].targetFlags & (TARGETF_AIRFIELD | TARGETF_AIRSTRIP)) != TARGETF_AIRFIELD) || (targetObjectTable[waypointIdx].patrolCount != 0)) && curDist++ < 20);
            targetObjectTable[waypointIdx].occupantType = mapPlaneList[item].planeType;
            targetObjectTable[waypointIdx].patrolCount = randomBelow(theaterMapSaved + 1) + 1;
        }
    }
    for (item = 0; item < threatObjCount; item++) {
        threatType = targetObjectTable[item].unitType;
        if ((threatType != 0) && (threatType != 21)) {
            switch ((gameVars->isCampaignMission != 0) + randomBelow(5) + difficultySaved) {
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
            targetObjectTable[item].unitType = threatType;
            if (((targetObjectTable[item].targetFlags & TARGETF_BOAT) != 0) && gameVars->isCampaignMission + difficultySaved + 2 < randomBelow(10)) {
                targetObjectTable[item].unitType = 0;
            }
        }
    }
    for (randIdx = 0; randIdx < 16; randIdx++) {
        for (gridY = 0; gridY < 16; gridY++) {
            if (((mapCellSides[gridY + randIdx * 16] & 0x10) != 0) && randomBelow(5) >= difficultySaved) {
                mapCellSides[gridY + randIdx * 16] &= 0xef;
            }
        }
    }
    commonInfo->weaponType[1] = 1;
    commonInfo->weaponType[2] = 5;
    commonInfo->weaponType[0] = 0;
    if (gameVars->theater == THEATER_DESERT_STORM) {
        commonInfo->weaponType[1] = 3;
        if (missionPick != -1) {
            commonInfo->weaponType[2] = historicalWeapon[missionPick];
        }
    }
    unusedL = 0;
    for (item = 0; item < 3; item++) {
        commonInfo->weaponCount[item] = playerWeapons[commonInfo->weaponType[item]].quantity;
    }
    dayBits = targetData[0].missionNum + targetData[1].missionNum;
    nightMissionFlag = (dayBits & 3) == 0;
    dayBits = (dayBits & 0xf) << 8;
    if ((targetData[0].missionType == 1) || (targetData[1].missionType == 1)) {
        nightMissionFlag = 0;
    }
    if ((targetData[0].missionType == 4) || (targetData[1].missionType == 4)) {
        nightMissionFlag = 1;
    }
    routeDistOffset -= (dayBits + routeDistOffset) % 150;
}

int16 findOrPlaceTarget(int16 wx, int16 wy, int16 slot) {
    int16 objIdx;
    if ((placedTileResult = findNearestTileObject((int32)wx << WORLD_COORD_SHIFT, (0x8000 - (int32)wy) << WORLD_COORD_SHIFT)) != NULL) {
        wx = placedTileResult->worldX >> WORLD_COORD_SHIFT;
        wy = 0x8000 - (placedTileResult->worldY >> WORLD_COORD_SHIFT);
        for (objIdx = FIRST_REAL_ITEM; objIdx < mapObjTotal; objIdx++) {
            if (wx == targetObjectTable[objIdx].mapX && wy == targetObjectTable[objIdx].mapY) return objIdx;
        }
        targetObjectTable[slot].mapX = wx;
        targetObjectTable[slot].mapY = wy;
        targetObjectTable[slot].objectIdx = placedTileResult->objectType + 0x100;
        return slot;
    }
    return -1;
}

// debugcom: manhattan distance
int16 targetDistance(int16 idx1, int16 idx2) {
    return rangeApprox(targetObjectTable[idx1].mapX - targetObjectTable[idx2].mapX,
                       targetObjectTable[idx1].mapY - targetObjectTable[idx2].mapY);
}

void placePlaneAtObject(int16 unit, int16 loc) {
    int16 planeType;
    planeType = mapPlaneList[unit].planeType;
    mapPlaneList[unit].x = targetObjectTable[loc].mapX + 9;
    mapPlaneList[unit].y = targetObjectTable[loc].mapY - 12;
    mapPlaneList[unit].xPrecise = (int32)mapPlaneList[unit].x << WORLD_COORD_SHIFT;
    mapPlaneList[unit].yPrecise = (int32)mapPlaneList[unit].y << WORLD_COORD_SHIFT;
    mapPlaneList[unit].altitude = targetObjectTable[loc].targetFlags & TARGETF_CARRIER ? 140 : 12;
    mapPlaneList[unit].maxSpeed = aircraftTypes[planeType].maxSpeed;
    mapPlaneList[unit].heading = 0xfc00;
    mapPlaneList[unit].pitch = 0;
    mapPlaneList[unit].roll = 0;
    mapPlaneList[unit].flags |= AIRCRAFTF_IN_USE | AIRCRAFTF_PRESENT | AIRCRAFTF_TAKEOFF;
    mapPlaneList[unit].waypointIdx = loc;
    mapPlaneList[unit].fuel = ((int32)aircraftTypes[planeType].range << 0xd) / mapPlaneList[unit].maxSpeed;
}

// debugcom: custom_manhattan_distance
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
    fread(targetObjectTable, WORLDOBJECT_SIZE, mapObjTotal, diskFilePtr);
    fread(&mapPlanesNumber, 2, 1, diskFilePtr);
    fread(mapPlaneList, FLIGHTUNIT_SIZE, mapPlanesNumber, diskFilePtr);
    fread(unitSideTable, OBJECT_KIND_COUNT, 1, diskFilePtr);
    fread(worldUnitFlags, OBJECT_KIND_COUNT, 1, diskFilePtr);
    fread(objTargetKind, OBJECT_KIND_COUNT, 1, diskFilePtr);
    fread(mapCellSides, 1, MAP_CELL_COUNT, diskFilePtr);
    fread(worldStrBuf, 1, WORLD_BUFSZ, diskFilePtr);
    fclose(diskFilePtr);
    placeNames[0] = worldStrBuf;
    nameIdx = 1;
    // iterate over the place name strings in the world data, find null bytes, build char pointer table
    for (i = 0; i < WORLD_BUFSZ; i++) {
        if (worldStrBuf[i] == 0 && nameIdx < 100) {
            placeNames[nameIdx++] = worldStrBuf + i + 1;
        }
    }
}

void exportWorldToComm(const char *filename) {
    int16 unused;
    if ((diskFilePtr = (FILE *)openWorldBuf(filename, "wb")) == NULL) return;
    writeToWorldBuf(&mapFormatNumber, 2, 1, diskFilePtr);
    writeToWorldBuf(&mapObjTotal, 2, 1, diskFilePtr);
    writeToWorldBuf(&threatObjCount, 2, 1, diskFilePtr);
    writeToWorldBuf(&firstBaseIndex, 2, 1, diskFilePtr);
    writeToWorldBuf(targetObjectTable, 16, mapObjTotal, diskFilePtr);
    writeToWorldBuf(&mapPlanesNumber, 2, 1, diskFilePtr);
    writeToWorldBuf(mapPlaneList, 36, mapPlanesNumber, diskFilePtr);
    writeToWorldBuf(unitSideTable, 100, 1, diskFilePtr);
    writeToWorldBuf(worldUnitFlags, 100, 1, diskFilePtr);
    writeToWorldBuf(worldStrBuf, 1, WORLD_BUFSZ, diskFilePtr);
    writeToWorldBuf(mapCellSides, 1, 0x100, diskFilePtr);
    writeToWorldBuf(&routeDistOffset, 2, 1, diskFilePtr);
    writeToWorldBuf(&escortAircraftSlot, 2, 1, diskFilePtr);
    writeToWorldBuf(&missionMidX, 4, 4, diskFilePtr);
    writeToWorldBuf(targetData, 18, 2, diskFilePtr);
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
        return (dy > 0) ? 0 : BEARING_SOUTH;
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
/* not used, end.exe calls its own */
void readFromWorldBuf(void *ptr, int16 itemsz, int16 count, FILE *unused) {
    void FAR *farptr;
    farptr = ptr;
    movedata(FP_SEG(worldBuf), FP_OFF(worldBuf), FP_SEG(farptr), FP_OFF(farptr), itemsz * count);
    worldBuf += itemsz * count;
}
#endif

void writeToWorldBuf(const void *ptr, int16 itemsz, int16 count, FILE *unused) {
    const void FAR *farptr;
    farptr = ptr;
    movedata(FP_SEG(farptr), FP_OFF(farptr), FP_SEG(worldBuf), FP_OFF(worldBuf), itemsz * count);
    worldBuf += itemsz * count;
}

void closeWorldBuf(FILE *handle) {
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
    strcpy(stringBuffer, placeNames[targetObjectTable[idx].objectIdx & 0x7f]);
    if (strlen(placeNames[targetObjectTable[idx].unitRef]) != 0) {
        if (strlen(placeNames[targetObjectTable[idx].objectIdx & 0x7f]) != 0) {
            strcat(stringBuffer, " at ");
        }
        strcat(stringBuffer, placeNames[targetObjectTable[idx].unitRef]);
    }
    if ((int16)strlen(stringBuffer) > 30) {
        stringBuffer[29] = '.';
        stringBuffer[30] = 0;
    }
}
