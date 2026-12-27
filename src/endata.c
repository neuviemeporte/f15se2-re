/* endata.c — the data that no single file of end.exe owns */
#include "inttype.h"
#include "struct.h"

#define TABLES_END
#include "shared/tables.h"
#ifndef NO_ASM
int16 unusedAfterTables[2] = {0, 0};
#endif

/* Uninitialised globals */
#define GLOBALS_END
#define GLOBAL
#include "shared/globals.h"

int16 unusedIntV;
int16 unusedIntW;
int16 unusedIntMT;
int16 unusedIntNW;
/* Which entry of missionTrackRecords is shown */
int16 trackReplayPosition;
int16 unusedIntPU;
int16 totalEvents;
int32 unusedIntRS;
/* Whose territory an ejected pilot came down in: 0 for the enemy's, see mapCellSides. 3 if the pilot didn't eject */
int16 endSide;
char unusedAB;
/* The next event to show is the first one again */
char doReplayRestart;
int16 unusedBR;
int32 unusedA;
int32 totalPoints;
int16 unusedWordBN;
int16 spriteSheetBufPtr;
