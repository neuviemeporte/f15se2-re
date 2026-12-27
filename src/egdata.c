/*
 * egdata.c - the uninitialised globals of egame.exe
 */
#include "egtypes.h"
#include "inttype.h"
#include "pointers.h"
#include "struct.h"
#include "comm.h"
#include <stdio.h>
#include <dos.h>

/* Set at the start of a mission from the target slots, but nothing reads it */
int16 unusedFrameSeed;
int16 arcLineColor;
/* For putting texts together */
char stringBuffer[80];
int16 flightPathPitchOffset;
int16 negSinOfRoll;
int16 unusedMapAreaExtentX;
int16 unusedWordT;
int16 unusedMapAreaExtentY;
/* Never set, so always 0 */
int16 chaseViewPitch;
/* The G meter reading, "<g>.<tenths>G" */
char geeLoadMsg[10];
int16 totalAccelX16;
int16 graphicsDetails;
int16 arrestingWireSnagged;
int16 missionFrameTick;
uint8 FAR *bdaDisketteMotorCountdown;
FILE *diskFilePtr;
int16 shotFiredFlag;
int16 playerHitReceivedFlag;
/* Only written */
int16 prevHeading;
int16 nearestBaseRangeFound;
/* The saved game, shared with start and end */
struct Game FAR *gameVars;
int16 unusedIntFY;
int16 enemyThreatRating;
int16 tileItemsUsed;
/* The first entries of targetObjectTable, which can have a SAM or gun */
int16 threatObjCount;
/* landingStripHalfSizeX and landingStripHalfSizeY: half the size of the area that counts as the landing base */
int16 landingStripHalfSizeX;
/* The map grid at each scale, gridRes0 is the finest. gridResWorld is the whole map in 8 x 8 cells */
uint8 gridRes0[0x200];
int16 ownAircraftFlags;
int16 landingStripHalfSizeY;
uint8 gridRes1[0x200];
int16 targetPanelShown;
int16 trackedTargetIsKilled;
int16 detonationAnimTimer;
uint8 gridRes2[0x200];
/* What findNearestTileObject found, points to hitTileObject */
struct TileObject *placedTileResult;
int16 unusedIntIS[40];
uint8 gridRes3[0x100];
char viewInSolidFlag;
int16 escortsAlertTimerFloor;
/* The objects of the map tiles */
uint8 terrainObjBuf[4000];
uint16 stallSpeedScaled;
uint8 gridResWorld[64];
int16 firedMissileSlot;
int16 unusedIntKV;
uint16 airspeed;
int16 pursuersNear;
int16 camOrientMatrix[9];
/* Where the camera was in the last frames, for the delayed view */
struct ViewSnapshot oldSnapshotsRing[16];
int16 currentSpeedKnots;
/* Ground sites, bases and ships. The first is an extra point on the map */
struct MapTarget targetObjectTable[75];
/* The position of the player in the last frame, nothing reads it */
int16 unusedViewCopyXSnap;
/* The points of a 3D object, as indexes into the lists of coordinates below */
uint8 objectPointXSlots[0x96];
int16 bulletEntryCount;
int16 jetThrottleSpeed;
int16 startYDirection;
/* See above */
int16 unusedOldYSnap;
/* The map cells as [y][x], bits 0 and 1 are set where vehicles are friendly */
uint8 mapCellSides[MAP_GRID_SIZE][MAP_GRID_SIZE];
/* How long an alert lasts, the start value of alertTimer */
int16 alertStateFrames;
uint8 objectPointYSlots[0x96];
struct Target targetData[2];
uint8 objectPointZSlots[0x96];
int32 camWorldX;
/* Aircraft. The first two fly with the player */
struct Aircraft mapPlaneList[20];
int16 autoLockPauseFrames;
int32 camWorldY;
/* aimPointX, Y and Z: where alerted enemy aircraft fly to, the last place the player was seen or a decoy */
int16 aimPointX;
uint16 trimAngleOfAttack;
int16 debrisClimbRate;
int16 camWorldZ;
int16 aimPointY;
uint8 hercMode;
int16 currentViewBank;
/* Objects that replace the ones of the map */
struct DynTileOverride addedTileList[30];
int16 aimPointZ;
int16 unusedIntOZ;
/* playerJetFinePosX and Y: position of the player in world units, 32 to a map unit. Y grows to the north, unlike on the map.
 * jetCoarsePosX and jetCoarsePosY: the same in map units */
int32 playerJetFinePosX;
uint16 lastProjectileHitTimeLeft;
/* Filled by findNearestTileObject */
struct TileObject hitTileObject;
int16 unusedIntQQ;
int32 playerJetFinePosY;
/* What happened in the mission, for the debriefing */
struct ReplayEvent missionTrackRecords[256];
/* The coordinates the points of 3D objects are made of */
int16 pointVertPoolOfX[32];
int16 ejected;
int16 pointVertPoolOfY[32];
int16 scopePingDist;
uint8 pointVertPoolOfZ[0x10];
ViewMode curViewNo;
int16 navBearingAngle;
int16 lookPitchAngle;
int16 arcLabelTarget;
uint8 skyFillNo;
int16 unusedIntRX;
int16 horizonRadiuses[16];
/* recentBlastSiteXPos, recentBlastSiteYPos and Z: where the last weapon exploded, or an aircraft crashed */
int16 recentBlastSiteXPos;
int16 surfaceGroundHeight;
int16 jetCoarsePosX;
uint16 shotDownPlaneX;
/* Object numbers of destroyed targets, by what they stood on */
char waterWreckShape[4];
int16 recentBlastSiteYPos;
int16 modelsSignatureFound;
int16 gameStartup;
int16 recentBlastSiteZPos;
int16 jetCoarsePosY;
/* How many of targetObjectTable are loaded */
int16 mapObjTotal;
/* 0xFF while something happens. The three are shifted down each frame, but nothing reads them */
int16 unusedEventFrameA;
uint16 shotDownPlaneY;
uint8 worldUnitFlags[0x64];
int16 scopeArcStartEdge;
int16 scopeArcEndsAt;
/* The message at the top of the view, set by showTopMessage(). hudMsgShown is the one at the bottom, set by showBottomMessage() */
char viewMessageText[80];
/* Hits the player has taken, each one lowers the highest throttle setting */
int16 gunDamageTally;
/* For int 10h and 16h */
union REGS callRegsSet;
int16 unusedEventFramesBeforeB;
int16 shotDownPlaneHeight;
/* What each kind of unit is */
int8 unitSideTable[OBJECT_KIND_COUNT];
int16 flightPathCueRow;
int16 lockHeldFlag;
int16 routeDistOffset;
int16 stickRollDemand;
int16 commWorldFarToNear;
uint16 lastKeyPress;
int16 unusedEventsFlagOldestFrame;
int16 screenProjectedDist;
int16 scopeClipBoundXMin;
int16 scopeClipBoundYMin;
int32 lookTargetWorldX;
int16 bombTargetIdx;
int16 unusedAP;
int32 lookTargetWorldY;
/* pilotViewXMap, pilotViewYCoord and pilotViewZMap: where the camera stays after the pilot has ejected */
int16 pilotViewXMap;
/* Object number of a destroyed target on land, see waterWreckShape */
char groundWreckageObjectShape[2];
int16 lookTargetWorldZ;
int16 viewTargetObj;
/* For putting numbers into texts */
char intStringTmp[10];
int16 pilotViewYCoord;
int16 unusedAW;
/* Never set, so always 0 */
int16 previousScopeRangeShown;
int16 pilotViewZMap;
int16 tacmapZoomShiftBits;
/* Only written */
int16 enemyAirTotal;
int16 mapPlanesNumber;
/* Only written */
int16 enemyGroundTargetTotals;
char hudMsgShown[80];
int16 leftScreenDisplayState;
/* Only written */
int16 enemyWarningState;
int16 rightPanelState;
/* Only written */
int16 deckCounter;
/* The strings in worldStrBuf */
char *placeNames[100];
int16 landingBaseIndex;
/* Which of the grid scales the map view is drawn from */
int16 mapDetailLevel;
char worldStrBuf[0x2EE];
/* WEAPONTYPE_*: the weapon mode, not a weapon */
int16 curCombatMode;
int16 scopeClipBoundXMax;
/* Where the objects of each tile start in terrainObjBuf */
struct TileSceneObject *terrainTileStarts[5][32];
/* The page that is not shown */
char currentBufPage;
int16 scopeLimitBoundYMax;
int16 joyElevatorDemand;
int16 slowestLevelAirspeed;
struct TileSceneObject *nextTileObj;
int16 lookHeadingAngle;
struct BulletTrack tracerTrailList[20];
int16 *curPaddingX;
/* The bases follow the other entries of targetObjectTable */
int16 firstBaseIndex;
uint8 pitchLadderVisible[1];
int16 *curPaddingY;
int16 missileSeekerCirclePosX;
/* The memory that start, egame and end share */
struct GameComm FAR *commonInfo;
int16 siteIsRadar;
int16 missileSeekerCirclePosY;
int16 ticksOfFrame;
uint8 missionDoneSignal[2];
int16 eyeDirectionDelta;
int16 gfxBufSeg;
int16 climbRateY;
/* What drawTerrainObjects projects, in world coordinates */
struct Proj3d projectedViewpoint;
/* How many offsets photoPartOffsets got from the last photo file */
size_t photoEntries;
int16 unusedWordA[5];
