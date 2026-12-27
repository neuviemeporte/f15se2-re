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
int16 g_scopeLineColor;
/* For putting texts together */
char stringBuffer[80];
int16 rollPitchTrim;
int16 sphereAngleZ;
int16 g_radarMiddleX;
int16 unusedWordT;
int16 g_scopeMapCenterY;
int16 chaseViewPitch;
/* The G meter reading, "<g>.<tenths>G" */
char g_geesLabelBuf[10];
int16 g_currentGeeLoad;
int16 g_currentDetailValue;
int16 abandonedPlaneNoseDown;
int16 missionFrameTick;
uint8 FAR *g_disketteMotorOffPtr;
FILE *diskFilePtr;
int16 shotFiredFlag;
int16 playerHitReceivedFlag;
int16 threatRefHeadNow;
int16 g_friendlyBaseDistance;
/* The saved game, shared with start and end */
struct Game FAR *gameVars;
int16 unusedIntFY;
int16 enemyThreatRating;
int16 tileItemsUsed;
/* The first entries of targetObjectTable, which can have a SAM or gun */
int16 threatObjCount;
int16 landingSizeX;
/* The map grid at each scale, gridRes0 is the finest. gridResWorld is the whole map in 8 x 8 cells */
uint8 gridRes0[0x200];
int16 ownAircraftFlags;
int16 g_runwayRangeY;
uint8 gridRes1[0x200];
int16 g_targetVisibleNow;
int16 g_lockedTargetWasKilled;
int16 explosionShakeTimer;
uint8 gridRes2[0x200];
/* What findNearestTileObject found, points to foundTile */
struct TileObject *placedTileResult;
int16 unusedIntIS[40];
uint8 gridRes3[0x100];
char previousPositionShown;
int16 g_samShowTtl;
/* The objects of the map tiles */
uint8 terrainObjBuf[4000];
uint16 stallSpeedScaled;
uint8 gridResWorld[64];
int16 firedMissileSlot;
int16 unusedIntKV;
uint16 airspeed;
int16 g_enemyAircraftCount;
int16 camOrientMatrix[9];
/* Where the camera was in the last frames, for the delayed view */
struct ViewSnapshot g_camSnapshots[16];
int16 g_flightKnots;
/* Ground sites, bases and ships. The first is an extra point on the map */
struct MapTarget targetObjectTable[75];
/* The position of the player in the last frame, nothing reads it */
int16 unusedViewCopyXSnap;
/* The points of a 3D object, as indexes into the lists of coordinates below */
uint8 objectPointXSlots[0x96];
int16 bulletEntryCount;
int16 g_curThrustVal;
int16 g_takeoffNorthDir;
/* See above */
int16 g_unusedPositionY;
/* 16 x 16 map cells, bits 0 and 1 are set where vehicles are friendly */
uint8 mapCellSides[0x100];
int16 g_dangerWarningFrames;
uint8 objectPointYSlots[0x96];
struct TargetSlot targetData[2];
uint8 shapePoolZIndices[0x96];
int32 camEyeX;
/* Aircraft. The first two fly with the player */
struct SimObject mapPlaneList[20];
int16 g_missileTonePause;
int32 camWorldY;
int16 aimPointX;
uint16 g_ourLiftForce;
int16 g_currentWreckFallVel;
int16 camWorldZ;
int16 aimPointY;
uint8 hercMode;
int16 currentViewBank;
/* Objects that replace the ones of the map */
struct DynTileOverride addedTileList[30];
int16 aimPointZ;
int16 unusedIntOZ;
int32 g_playerWorldX;
uint16 g_lastShotTimeLeft;
/* Filled by findNearestTileObject */
struct TileObject foundTile;
int16 unusedIntQU;
int32 g_playerPlaneWorldNorth;
/* What happened in the mission, for the debriefing */
struct ReplayEvent g_missionTracks[256];
/* The coordinates the points of 3D objects are made of */
int16 g_shapeVertValuesX[32];
int16 g_ejectSequence;
int16 g_modelCornerYTable[32];
int16 g_scopeRangeArcDistance;
uint8 g_modelCornerPoolZ[0x10];
ViewMode g_cameraViewKind;
int16 g_waypointAngle;
int16 lookPitchAngle;
int16 arcLabelTarget;
uint8 skyFillNo;
int16 unusedIntRX;
int16 g_globeBufferRadii[16];
int16 ourHitGridX;
int16 surfaceGroundHeight;
int16 playerPlaneTacmapX;
uint16 g_shotDownMapX;
/* Object numbers of destroyed targets, by what they stood on */
char waterHitName[4];
int16 g_lastHitSitePosY;
int16 g_modelFormatMagic;
int16 g_startState;
int16 g_hitSiteAlt;
int16 playerMapYNow;
/* How many of targetObjectTable are loaded */
int16 mapObjTotal;
/* 0xFF while something happens. The three are shifted down each frame, but nothing reads them */
int16 g_unusedFlagHistoryA;
uint16 g_shotDownMapY;
uint8 worldUnitFlags[0x64];
int16 g_ringScopeBegin;
int16 g_threatScopeRingEndAngle;
/* The messages at the top and bottom of the view */
char viewMessageText[80];
int16 gunDamageTally;
/* For int 10h and 16h */
union REGS callRegsSet;
int16 g_unusedEventPrevB;
int16 shotDownPosAlt;
/* What each kind of unit is */
int8 unitSideTable[UNIT_STATE_COUNT];
int16 g_glidePathSymbolRow;
int16 g_aamLockOnFlag;
int16 routeDistOffset;
int16 stickRollDemand;
int16 commWorldFarToNear;
uint16 lastKeyPress;
int16 g_unusedEventHistOldest;
int16 g_pointDepth;
int16 scopeClipBoundXMin;
int16 scopeClipBoundYMin;
int32 g_viewTargetX;
int16 bombTargetIdx;
int16 unusedAP;
int32 g_viewTargetY;
int16 crashViewpointMapX;
char groundObjectShape[2];
int16 g_viewTargetZ;
int16 viewTargetObj;
/* For putting numbers into texts */
char g_numericTextScratch[10];
int16 g_crashCameraPosY;
int16 unusedAW;
int16 g_prevScopeZoom;
int16 g_crashCameraPosZ;
int16 tacmapZoomShiftBits;
int16 enemyAirTotal;
int16 mapPlanesNumber;
int16 g_foeGroundNumber;
char hudMsgShown[80];
int16 g_leftMfdDisplayPage;
int16 enemyWarningState;
int16 g_infoDisplayKind;
int16 g_deckLandingAngle;
/* The strings in worldStrBuf */
char *placeNames[100];
int16 landingBaseIndex;
int16 mapDetailLevel;
char worldStrBuf[0x2EE];
int16 g_activeWeaponId;
int16 g_scopeLimitRight;
/* Where the objects of each tile start in terrainObjBuf */
struct TileSceneObject *terrainTileStarts[5][32];
/* The page that is not shown */
char g_currentDrawPage;
int16 g_lineBoundYMax;
int16 g_stickPitchUp;
int16 g_minimumSafeSpeed;
struct TileSceneObject *nextTileObj;
int16 g_eyeHeadingAngle;
struct BulletTrack tracerTrailList[20];
int16 *g_drawBoundsX;
/* The bases follow the other entries of targetObjectTable */
int16 firstBaseIndex;
uint8 ladderGeeFlag[1];
int16 *g_viewLimitY;
int16 g_seekerCirclePosX;
/* The memory that start, egame and end share */
struct GameComm FAR *commonInfo;
int16 threatRadarMode;
int16 airMissileSeekerY;
int16 g_ticksPerFrame;
uint8 g_flightOverFlag[2];
int16 g_viewDirectionOffset;
int16 gfxBufSeg;
int16 g_climbDescentRate;
/* What projectObjects projects, in world coordinates */
struct Proj3d g_proj3d;
/* How many offsets g_modelOffsetTable got from the last photo file */
size_t photoEntries;
int16 unusedWordA[5];
