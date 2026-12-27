/* endata.c — the data that no single file of end.exe owns */
#include "inttype.h"
#include "pointers.h"
#include "struct.h"
#include "endtypes.h"
#include "comm.h"
#include <dos.h>
#include <stdio.h>

#define TABLES_END
#include "shared/tables.h"
#ifndef NO_ASM
int16 unusedAfterTables[2] = {0, 0};
#endif

/* Uninitialised globals */
char stringBuffer[100];
/* Loaded, but nothing reads it */
int16 escortAircraftSlot;
int16 unusedWordU;
FILE *diskFilePtr;
struct Game FAR *gameVars;
int16 unusedIntV;
/* Loaded, but nothing reads it */
int16 threatObjCount;
int16 unusedIntW;
char animExitRequested;
int16 mapFormatNumber;
/* What the pilot has hit: planes, vehicles (surface) and buildings (objects) */
int16 enemyPlanesDowned;
int16 ownPlanesDowned;
int16 unusedIntMT;
struct MapTarget targetObjectTable[75];
int16 unusedIntMW;
/* The map cells as [y][x], bits 0 and 1 are set where vehicles are friendly */
char mapCellSides[MAP_GRID_SIZE][MAP_GRID_SIZE];
struct Target targetData[2];
char reportString[512];
int16 mcgaVgaDisplayOn;
int16 unusedIntNW;
/* Which entry of missionTrackRecords is shown */
int16 trackReplayPosition;
struct Aircraft mapPlaneList[20];
char hercMode;
int16 unusedIntOX;
int16 unusedIntPU;
int16 totalEvents;
/* What happened during the flight, egame writes it as g_missionTracks */
struct ReplayEvent missionTrackRecords[256];
int16 curDebriefItem;
int32 unusedIntRS;
int16 enemyStructuresLost;
int16 ownStructuresLost;
int16 endSide;
char unusedAB;
char selectDone;
/* How many of targetObjectTable are loaded */
uint16 mapObjTotal;
uint8 worldUnitFlags[100];
int16 unusedBE;
/* Bit 6 is set for friendly units */
char unitSideTable[100];
int16 debriefMenuItemArg;
int16 routeDistOffset;
int16 worldBufLoaded;
char unusedBK[12];
char doReplayRestart;
int16 legEndMapX;
int16 prevTrackX;
uint16 cursorTipPosX;
int16 unusedBR;
int16 legEndMapY;
uint16 cursorTipPosY;
int16 prevTrackY;
char eventPopupShown;
int16 primaryHits;
int16 mapPlanesNumber;
int32 unusedA;
/* The strings in worldStrBuf */
char *placeNames[100];
char worldStrBuf[750];
int32 totalPoints;
int16 secondaryGoalBombed;
char unusedV[240];
int16 firstBaseIndex;
struct GameComm FAR *commonInfo;
int16 enemyTargetBombedTotal;
int16 unusedWordBN;
int16 ownTargetBombedTotal;
int16 auxGfxBufferSegment;
/* Where the event popup is on the screen */
int16 eventPicX;
int16 eventPicY;
int16 spriteSheetBufPtr;
int16 vgaBackSeg;
int16 vgaBufOffset;
int16 vgaBackScreenSeg;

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
