/* stdata.c - the uninitialised globals of start.exe */
#include "inttype.h"
#include "pointers.h"
#include "struct.h"
#include "comm.h"
#include <stdio.h>
#include <dos.h>

int16 unusedWordF;
/* For putting texts together */
char stringBuffer[100];
int16 unusedWordO;
/* Which of mapPlaneList the player escorts, always -1 (none) */
int16 escortAircraftSlot;
/* OFF_IACA_FLAG2: 1 once the graphics mode has been set */
int16 FAR *graphicsInitFlagPtr;
int16 unusedWordU;
FILE *diskFilePtr;
int16 unusedWordZ;
struct Game FAR *gameVars;
/* The first entries of targetObjectTable, which can have a SAM or gun */
int16 threatObjCount;
int16 unusedIntGX;
/* The map grid at each scale, gridRes0 is the finest. gridResWorld is the whole map in 4 x 4 cells */
uint8 gridRes0[0x200];
int16 unusedIntHV;
uint8 gridRes1[0x200];
/* The segment of page 1 */
int16 backSeg;
uint8 gridRes2[0x200];
struct NearestTerrain *placedTileResult;
uint8 gridRes3[0x100];
struct TileSceneObject terrainObjBuf[500];
/* The first word of the .wld file, nothing reads it */
int16 mapFormatNumber;
uint8 gridResWorld[16];
char unusedIntJX;
/* Set for the rows of the mission menu that are not shown */
char menuRowMissing[5];
int16 unusedIntKZ;
struct MapTarget targetObjectTable[75];
int16 unusedIntMW;
/* The map cells as [y][x], bits 0 and 1 are set where vehicles are friendly */
char mapCellSides[MAP_GRID_SIZE][MAP_GRID_SIZE];
/* OFF_IACA_NEEDSPLASH: 1 when the game starts, 0 after a mission */
int16 FAR *freshStart;
struct Target targetData[2];
char unusedIntMZ[520];
/* Nothing sets it */
int16 escortHomeLocation;
struct Aircraft mapPlaneList[20];
uint8 hercMode;
char unusedIntOX[242];
uint32 playerJetFinePosX;
struct NearestTerrain hitTileObject;
int32 unusedIntQQ;
uint8 returnStatus[2];
/* What kind of target each 3D object is, compared with missionTable */
char objTargetKind[100];
uint32 playerJetFinePosY;
char unusedIntQZ[1546];
/* How many of targetObjectTable are loaded */
int16 mapObjTotal;
uint8 worldUnitFlags[100];
int16 unusedBE;
union REGS callRegsSet;
uint8 unitSideTable[100];
int16 routeDistOffset;
int16 unusedAK;
int16 selectedPilotNo;
char unusedAL[12];
int16 mapPlanesNumber;
int16 unusedJZ;
uint8 joyReadyDone[4];
/* The strings in worldStrBuf */
char *placeNames[100];
char worldStrBuf[750];
int16 unusedF;
/* Where the objects of each tile start in terrainObjBuf */
struct TerrainPtrTable terrainTileStarts[5];
struct TileSceneObject *nextTileObj;
char unusedV[240];
/* The bases follow the other entries of targetObjectTable */
uint16 firstBaseIndex;
int32 unusedZ;
struct GameComm FAR *commonInfo;
struct Pilot hallOfFame[8];
int32 unusedWordAU;
uint16 menuSpritesSeg;
char unusedWordBY[20];

#ifdef NO_ASM
/* In the reference build these belong to the assembly modules */
uint8 cbreakHit = 0;
uint8 timerHandlerInstalled = 0;
uint8 timerCounter = 0;
uint8 timerCounter2 = 0;
uint8 timerCounter3 = 0;
uint8 timerCounter4 = 0;
uint8 joyAxes[4] = {0};
int16 lineX1 = 0;
int16 lineX2 = 0;
int16 lineY1 = 0;
int16 lineY2 = 0;
int16 clipMaxX = 319;
int16 clipMaxY = 111;
uint8 picDecodedRowBuf[320] = {0};
#endif
