/* stdata.c - the uninitialised globals that more than one file of start.exe uses, and unused ones */
#include "inttype.h"

#define GLOBALS_START
#define GLOBAL
#include "shared/globals.h"

int16 unusedWordF;
/* For putting texts together */
char stringBuffer[100];
int16 unusedWordO;
int16 unusedWordZ;
/* The segment of page 1 */
int16 backSeg;
/* The whole map in 4 x 4 cells */
uint8 gridResWorld[16];
char unusedIntJX;
int16 unusedIntKZ;
char unusedIntMZ[8];
/* What kind of target each 3D object is, compared with missionTable */
char objTargetKind[100];
char unusedIntQZ[10];
int16 unusedJZ;
int16 unusedF;
int32 unusedZ;
int32 unusedWordAU;
uint16 menuSpritesSeg;
char unusedWordBY[20];
