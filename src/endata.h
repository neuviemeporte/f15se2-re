#ifndef F15_SE2_ENDATA
#define F15_SE2_ENDATA
/* Public data globals defined in endata.c (debrief state, strings, sprites). */
#include "inttype.h"
#include "pointers.h"
#include "struct.h"
#include "comm.h"
#include "endtypes.h"
#include <dos.h>
#include <stdio.h>

extern uint8 timerHandlerInstalled;
extern uint8 timerCounter;
extern int16 lineX1;
extern int16 lineY1;
extern int16 lineX2;
extern int16 lineY2;
extern int16 clipMaxX;
extern int16 clipMaxY;
extern int16 legEndMapX;
extern int16 prevTrackX;
extern int16 legEndMapY;
extern int16 prevTrackY;
extern char eventPopupShown;
extern int32 totalPoints;
extern int16 eventPicX;
extern int16 eventPicY;
extern char reportString[];
extern TargetBlock targetData;
extern const int16 mapViewX1;
extern const int16 mapViewY1;
extern const int16 mapViewX2;
extern const int16 mapViewY2;
extern uint16 cursorTipPosX;
extern uint16 cursorTipPosY;
extern struct GameComm FAR *commonInfo;
extern uint8 cbreakHit;
extern uint8 timerCounter3;
extern uint8 timerCounter4;
extern char selectDone;
extern uint16 colorStyleTable[][7];
extern struct SpriteParams *spriteTargetBlink;
extern struct SpriteParams *spriteAircraftBlink;
extern struct SpriteParams *spriteObjectBlink;
extern struct SpriteParams *spriteDotBlink;
extern int16 trackReplayPosition;
extern char doReplayRestart;
extern const int16 popupSpriteY[];
extern const int16 popupSpriteX[];
extern struct SpriteParams *spriteTarget;
extern struct SpriteParams *spriteAircraft;
extern struct SpriteParams *spriteObject;
extern struct SpriteParams *spriteDot;
extern struct SpriteParams spriteMapAreaDef;
extern struct SpriteParams spriteStatusBarDef;
extern struct SpriteParams spriteTargetDef;
extern struct SpriteParams spriteTargetBlinkDef;
extern struct SpriteParams spriteAircraftDef;
extern struct SpriteParams spriteAircraftBlinkDef;
extern struct SpriteParams spriteObjectDef;
extern struct SpriteParams spriteObjectBlinkDef;
extern struct SpriteParams spriteBombDef;
extern struct SpriteParams spriteBombBlinkDef;
extern struct SpriteParams spriteDotDef;
extern struct SpriteParams spriteDotBlinkDef;
extern int16 *debriefPage;
extern int16 *debriefPage2;
extern struct SpriteParams *spriteMapArea;
extern struct SpriteParams *spriteStatusBar;
extern int16 *cursorBoundsPtr;
extern const char *theaterSprFiles[];
extern const char *debriefMenuStrings[];
extern MenuItem debriefMenuItems[];
extern int16 worldBufLoaded;
extern char *placeNames[];
extern char worldStrBuf[];
extern FILE *diskFilePtr;
extern struct WorldObject targetObjectTable[];
extern int16 mapFormatNumber;
extern int16 threatObjCount;
extern int16 firstBaseIndex;
extern uint8 mapPlaneList[];
extern uint8 worldUnitFlags[];
extern int16 routeDistOffset;
extern int16 escortAircraftSlot;
extern struct WeaponDataBlock weaponDataBlock;
extern uint16 mapObjTotal;
extern int16 mapPlanesNumber;
extern int16 totalEvents;
extern int16 debriefMenuItemArg;
extern char animExitRequested;

/* The flight recording read back from the COMM block is one contiguous 0x600
 * block. The DOS build viewed it as a 2-byte time head plus a FlightRecord
 * array and relied on the linker placing two separate globals back to back;
 * that adjacency is not guaranteed, so a single buffer backs both views.
 * flightTimeTable is the +0 (timestamp) view, flightRecords the +2
 * (FlightRecord) view — note record i's timestamp word is the two bytes just
 * before record i, i.e. flightTimeTable[i*3] == (int*)&flightRecords[i] - 1
 * (see endbrui.c). The views are constant-address expressions into one fixed
 * buffer, so they compile to the same direct accesses as before. */
extern uint8 replayDataBuf[0x600];
#define flightTimeTable ((int16 *)replayDataBuf)
#define flightRecords ((FlightRecord *)(replayDataBuf + 2))
extern struct PageDesc awardPageDesc;
extern int16 *awardPage;
extern char stringBuffer[];
extern const char *rankNames[];
extern const int32 promoThresholds[];
extern const char *medalNames[];
extern const int32 medalThresholds[];
extern int16 secondaryGoalBombed;
extern int16 primaryHits;
extern int16 ownTargetBombedTotal;
extern int16 enemyTargetBombedTotal;
extern int16 ownStructuresLost;
extern int16 ownPlanesDowned;
extern int16 enemyStructuresLost;
extern int16 enemyPlanesDowned;
extern char unitSideTable[];
extern char mapCellSides[];
extern struct Game FAR *gameVars;
extern char hercMode;
extern uint8 joyAxes[];
extern int16 mcgaVgaDisplayOn;
extern int16 auxGfxBufferSegment;
extern int16 vgaBackSeg;
extern int16 vgaBackScreenSeg;
extern int16 vgaBufOffset;
extern int16 spriteSheetBufPtr;
extern int16 endSide;
extern int16 curDebriefItem;

/* Named views into weaponDataBlock[] (offsets documented in endata.c):
 *   planeArray     +0x156  AircraftType[] — enemy aircraft specs
 *   samWeaponTable +0x3B6  Sam[]          — SAM/missile entries
 *   nightMission   +0x6DA  int16          — night-mission flag
 */
#define planeArray ((struct AircraftType *)((uint8 *)&weaponDataBlock + 0x156))
#define samWeaponTable ((struct WeaponSpec *)((uint8 *)&weaponDataBlock + 0x3B6))
#define nightMission (*(int16 *)((uint8 *)&weaponDataBlock + 0x6DA))

/* Award screen page descriptor views (awardPageDesc defined in endata.c) */
#define awardFont (awardPageDesc.font)
#define awardColor (awardPageDesc.color)

#endif /* F15_SE2_ENDATA */
