#ifndef F15_SE2_STDATA
#define F15_SE2_STDATA
/* The globals that more than one file of start uses. Uninitialised ones are in stdata.c, others in one of those files.
 * Globals that only one file uses are in that file, and not declared here. */
#include "inttype.h"
#include "struct.h"
#include "comm.h"
#include "pointers.h"
#include <dos.h>
#include <stdio.h>

#define GLOBALS_START
#include "shared/globals.h"

extern struct PageDesc *bufPtr;
extern int16 missionPick;
extern uint8 timerHandlerInstalled;
extern uint8 timerCounter;
extern uint8 timerCounter3;
extern uint8 joyAxes[];
extern int16 lineX1;
extern int16 lineX2;
extern int16 lineY1;
extern int16 lineY2;
extern uint8 cbreakHit;
extern uint16 tileObjectCounts[5][32];
extern int16 difficulty;
extern char *regionFileName;
extern char stringBuffer[];
extern int16 backSeg;
extern uint8 gridResWorld[];
extern char objTargetKind[];
extern uint16 menuSpritesSeg;

#endif /* F15_SE2_STDATA */
