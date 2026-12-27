#ifndef F15_SE2_ENDATA
#define F15_SE2_ENDATA
/* The globals that more than one file of end uses. Uninitialised ones are in endata.c, others in one of those files.
 * Globals that only one file uses are in that file, and not declared here. */
#include "inttype.h"
#include "pointers.h"
#include "struct.h"
#include "comm.h"
#include "endtypes.h"
#include <dos.h>
#include <stdio.h>

#define GLOBALS_END
#include "shared/globals.h"

extern uint8 timerHandlerInstalled;
extern uint8 timerCounter;
extern int16 lineX1;
extern int16 lineY1;
extern int16 lineX2;
extern int16 lineY2;
extern int16 clipMaxX;
extern int16 clipMaxY;
extern int32 totalPoints;
extern const int16 mapViewX1;
extern const int16 mapViewY1;
extern const int16 mapViewX2;
extern const int16 mapViewY2;
extern uint8 cbreakHit;
extern uint8 timerCounter3;
extern uint8 timerCounter4;
extern uint16 colorStyleTable[][7];
extern struct SpriteParams *spriteTargetBlink;
extern struct SpriteParams *spriteAircraftBlink;
extern struct SpriteParams *spriteObjectBlink;
extern struct SpriteParams *spriteDotBlink;
extern int16 trackReplayPosition;
extern char doReplayRestart;
extern struct SpriteParams *spriteTarget;
extern struct SpriteParams *spriteAircraft;
extern struct SpriteParams *spriteObject;
extern struct SpriteParams *spriteDot;
extern struct SpriteParams *spriteMapArea;
extern struct Waypoint waypoints[4];
extern struct AircraftType aircraftTypes[];
extern struct WeaponSpec weaponSpecs[];
extern int16 nightMode;
extern int16 totalEvents;
extern uint8 joyAxes[];
extern int16 spriteSheetBufPtr;
extern int16 endSide;

#endif /* F15_SE2_ENDATA */
