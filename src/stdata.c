/* stdata.c - the uninitialised globals that more than one file of start.exe uses, and unused ones */
#include "inttype.h"

/* Has to be declared before auxGfxBufferSegment, which has the same linker hash */
uint8 reservedPastHallOfFame[2];

#define GLOBALS_START
#define GLOBAL
#include "shared/globals.h"

uint8 reservedAt4590[2];
/* For putting texts together */
char stringBuffer[100];
uint8 reservedPastStringBuffer[2];
uint8 reservedPastDiskFilePtr[2];
/* The whole map in 4 x 4 cells */
uint8 gridResWorld[16];
uint8 reservedPastGridResWorld[1];
uint8 reservedPastTargetData[8];
/* What kind of target each 3D object is, compared with missionTable */
char objTargetKind[100];
uint8 reservedPastMissionTrackRecords[10];
uint8 reservedPastMapPlanesNumber[2];
uint8 reservedPastWorldStrBuf[2];
uint8 reservedPastFirstBaseIndex[4];
