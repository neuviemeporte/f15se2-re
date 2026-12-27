/*
 * egdata.c - the uninitialised globals that more than one file of egame.exe uses, and unused ones
 */
#include "egtypes.h"
#include "inttype.h"

#define GLOBALS_EGAME
#define GLOBAL
#include "shared/globals.h"

int16 arcLineColor;
/* For putting texts together */
char stringBuffer[80];
int16 flightPathPitchOffset;
int16 unusedWordT;
/* The G meter reading, "<g>.<tenths>G" */
char geeLoadMsg[10];
int16 graphicsDetails;
int16 arrestingWireSnagged;
int16 missionFrameTick;
int16 shotFiredFlag;
int16 playerHitReceivedFlag;
int16 nearestBaseRangeFound;
int16 unusedIntFY;
int16 ownAircraftFlags;
int16 targetPanelShown;
int16 trackedTargetIsKilled;
int16 detonationAnimTimer;
int16 unusedIntIS[40];
char viewInSolidFlag;
/* Escorts and AWACS only react to an alert while alertTimer is above this */
int16 escortsAlertTimerFloor;
/* The whole map in 8 x 8 cells */
uint8 gridResWorld[64];
int16 firedMissileSlot;
int16 unusedIntKV;
uint16 airspeed;
int16 camOrientMatrix[9];
int16 currentSpeedKnots;
/* The points of a 3D object, as indexes into the lists of coordinates below */
uint8 objectPointXSlots[0x96];
int16 bulletEntryCount;
/* The way the player takes off: 1 is north, -1 south */
int16 startYDirection;
/* How long an alert lasts, the start value of alertTimer */
int16 alertStateFrames;
uint8 objectPointYSlots[0x96];
uint8 objectPointZSlots[0x96];
int32 camWorldX;
int32 camWorldY;
/* aimPointX, Y and Z: where alerted enemy aircraft fly to, the last place the player was seen or a decoy */
int16 aimPointX;
int16 debrisClimbRate;
int16 camWorldZ;
int16 aimPointY;
int16 aimPointZ;
int16 unusedIntOZ;
/* The coordinates the points of 3D objects are made of */
int16 pointVertPoolOfX[32];
/* 0 until the pilot ejects, then it counts up each frame */
int16 ejected;
int16 pointVertPoolOfY[32];
uint8 pointVertPoolOfZ[0x10];
ViewMode curViewNo;
int16 navBearingAngle;
int16 arcLabelTarget;
uint8 skyFillNo;
int16 unusedIntRX;
/* recentBlastSiteXPos, YPos and ZPos: where the last weapon exploded, or an aircraft crashed */
int16 recentBlastSiteXPos;
int16 surfaceGroundHeight;
/* jetCoarsePosX and Y: position of the player in map units, see playerJetFinePosX */
int16 jetCoarsePosX;
uint16 shotDownPlaneX;
/* The shape of a destroyed target on water. This and groundWreckageObjectShape are the first two bytes of the .wld file,
 * and only their first element is used */
char waterWreckShape[4];
int16 recentBlastSiteYPos;
int16 gameStartup;
int16 recentBlastSiteZPos;
int16 jetCoarsePosY;
/* 0xFF while something happens. egframe.c keeps the values of the last two frames, but nothing reads them */
int16 unusedEventFrameA;
uint16 shotDownPlaneY;
/* The message at the top of the view, set by showTopMessage(). hudMsgShown is the one at the bottom, set by showBottomMessage() */
char viewMessageText[80];
/* Hits the player has taken, each one lowers the highest throttle setting */
int16 gunDamageTally;
int16 shotDownPlaneHeight;
int16 flightPathCueRow;
uint16 lastKeyPress;
/* Depth of the last projected point, negative when it is visible. For the radar scope it is 0, or -1 when outside */
int16 screenProjectedDist;
int16 unusedAP;
/* pilotViewXMap, pilotViewYCoord and pilotViewZMap: where the camera stays after the pilot has ejected.
 * No names that only differ in the axis have hashes that fit all three places */
int16 pilotViewXMap;
/* The shape of a destroyed target on land, see waterWreckShape */
char groundWreckageObjectShape[2];
int16 viewTargetObj;
/* For putting numbers into texts */
char intStringTmp[10];
int16 pilotViewYCoord;
int16 unusedAW;
int16 pilotViewZMap;
char hudMsgShown[80];
int16 leftScreenDisplayState;
/* Only written */
int16 enemyWarningState;
int16 rightPanelState;
int16 landingBaseIndex;
/* Which of the grid scales the map view is drawn from */
int16 mapDetailLevel;
/* WEAPONTYPE_*: the weapon mode, not a weapon */
int16 curCombatMode;
/* The page that is not shown */
char currentBufPage;
int16 slowestLevelAirspeed;
int16 *curPaddingX;
uint8 pitchLadderVisible[1];
int16 *curPaddingY;
int16 missileSeekerCirclePosX;
int16 missileSeekerCirclePosY;
int16 ticksOfFrame;
uint8 missionDoneSignal[2];
int16 eyeDirectionDelta;
int16 gfxBufSeg;
int16 climbRateY;
int16 unusedWordA[5];
