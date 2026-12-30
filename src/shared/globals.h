/*
 * globals.h - the uninitialised globals that more than one of the programs has
 *
 * The file that includes this defines GLOBALS_START, GLOBALS_EGAME or GLOBALS_END. stdata.c,
 * egdata.c and endata.c also define GLOBAL as nothing, which makes these the definitions.
 *
 * start and end have variables here that they never use. Those were gaps with the size and place
 * of a variable of another program, which makes it likely, but not certain, that they are the same.
 *
 * The linker orders them by a hash of the name, see tools/link_hash.py. For some with an equal
 * hash the order of the declarations matters.
 */
#ifndef F15_SE2_GLOBALS
#define F15_SE2_GLOBALS
#include "inttype.h"
#include "pointers.h"
#include "struct.h"
#include "comm.h"
#include <dos.h>
#include <stdio.h>

#ifndef GLOBAL
#define GLOBAL extern
#endif

/* The memory that start, egame and end share */
GLOBAL struct GameComm FAR *commonInfo;
/* The saved game, shared like commonInfo */
GLOBAL struct Game FAR *gameVars;
#ifndef GLOBALS_START
/* Both egame and end have an unused word immediately after gameVars. */
GLOBAL int16 unusedIntFY;
#endif
/* Unused in all three, which may be a coincidence */
GLOBAL int16 unusedWordU;
GLOBAL FILE *diskFilePtr;
GLOBAL uint8 hercMode;

/* The world, which start passes on to egame, and egame to end */
/* How many of targetObjectTable are loaded */
GLOBAL int16 mapObjTotal;
/* The first entries of targetObjectTable, which can have a SAM or gun */
GLOBAL int16 threatObjCount;
/* The bases follow the other entries of targetObjectTable */
GLOBAL int16 firstBaseIndex;
/* Ground sites, bases and ships. The first is an extra point on the map */
GLOBAL struct MapTarget targetObjectTable[75];
GLOBAL struct Target targetData[2];
/* Aircraft. The first two fly with the player */
GLOBAL struct Aircraft mapPlaneList[20];
GLOBAL int16 mapPlanesNumber;
/* What each kind of unit is, see UNITSIDE_* */
GLOBAL int8 unitSideTable[OBJECT_KIND_COUNT];
GLOBAL uint8 worldUnitFlags[OBJECT_KIND_COUNT];
/* The map cells as [y][x], see MAPCELL_* */
GLOBAL char mapCellSides[MAP_GRID_SIZE][MAP_GRID_SIZE];
GLOBAL int16 routeDistOffset;
/* The strings in worldStrBuf */
GLOBAL char *placeNames[PLACE_NAME_COUNT];
GLOBAL char worldStrBuf[WORLD_BUFSZ];
/* What happened in the mission. egame writes it, end shows it */
GLOBAL struct ReplayEvent missionTrackRecords[256];

/* Only egame uses these two */
GLOBAL struct BulletTrack tracerTrailList[20];
/* How many entries of tracerTrailList are for the player's bullets. The last 4 are for the enemy's */
GLOBAL int16 bulletEntryCount;
/* The exit code of start. egame and end don't use it */
GLOBAL uint8 returnStatus;

#ifndef GLOBALS_END
/* The terrain */
/* The map grid at each scale, gridRes0 is the finest */
GLOBAL uint8 gridRes0[0x200];
GLOBAL uint8 gridRes1[0x200];
GLOBAL uint8 gridRes2[0x200];
GLOBAL uint8 gridRes3[0x100];
/* Where the objects of each tile start in terrainObjBuf */
GLOBAL struct TileSceneObject *terrainTileStarts[5][32];
GLOBAL struct TileSceneObject *nextTileObj;
/* Filled by findNearestTileObject */
GLOBAL struct TileObject hitTileObject;
/* What findNearestTileObject found, points to hitTileObject */
GLOBAL struct TileObject *placedTileResult;
/* Objects that replace the ones of the map. Only egame uses it */
GLOBAL struct DynTileOverride addedTileList[30];

/* Position of the player in world units, 32 to a map unit. Y grows to the north, unlike on the map.
 * start only sets it to the home base */
GLOBAL int32 playerJetFinePosX;
GLOBAL int32 playerJetFinePosY;
/* Half the size of the area that counts as the landing base. Only egame uses them */
GLOBAL int16 landingStripHalfSizeX;
GLOBAL int16 landingStripHalfSizeY;
/* For int 10h and 16h */
GLOBAL union REGS callRegsSet;
#endif

/* Only egame uses it */
GLOBAL int16 currentViewBank;

#ifndef GLOBALS_EGAME
/* The picture that the sprites are copied from */
GLOBAL uint16 spriteBitmapSegment;
/* Only end uses these four */
GLOBAL int16 auxGfxBufferSegment;
GLOBAL int16 vgaBackSeg;
GLOBAL int16 vgaBufOffset;
GLOBAL int16 vgaBackScreenSeg;
/* The segment of page 1. Only start uses it */
GLOBAL int16 backSeg;
/* The first word of the .wld file, only passed on. For egame it is groundWreckageObjectShape and waterWreckShape */
GLOBAL int16 mapFormatNumber;
/* Which of mapPlaneList the escorts keep formation with, always -1 (none) */
GLOBAL int16 escortAircraftSlot;
/* Index into targetObjectTable for placing escorts. Nothing sets it. */
GLOBAL int16 escortStartSiteIndex;
/* Only end uses these two */
GLOBAL char reportString[512];
GLOBAL int16 worldBufLoaded;
/* start sets the first byte once the joystick is set up, but nothing reads it */
GLOBAL uint8 joyReadyDone[4];
GLOBAL int16 unusedIntMT;
GLOBAL int16 unusedBE;
GLOBAL char unusedAL[12];
#endif

#endif /* F15_SE2_GLOBALS */
