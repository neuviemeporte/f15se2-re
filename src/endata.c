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

/* Which entry of missionTrackRecords is shown */
int16 trackReplayPosition;
int16 totalEvents;
uint8 reservedPastCurDebriefItem[4];
/* Whose territory an ejected pilot came down in: 0 for the enemy's, see mapCellSides. 3 if the pilot didn't eject */
int16 endSide;
uint8 reservedPastEndSide[1];
/* The next event to show is the first one again */
char doReplayRestart;
uint8 reservedPastCursorTipPosX[2];
int32 totalPoints;
uint8 reservedRange5ABC[2];
