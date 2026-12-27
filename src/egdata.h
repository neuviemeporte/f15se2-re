#ifndef F15_SE2_EGDATA
#define F15_SE2_EGDATA
/* The globals that more than one file of egame uses. Uninitialised ones are in egdata.c, others in one of those files.
 * Globals that only one file uses are in that file, and not declared here. */
#include "inttype.h"
#include "struct.h"
#include "comm.h"
#include "pointers.h"
#include <stdio.h>
#include "egtypes.h"

/*
 * The 3D world data lives in one contiguous far buffer. The aircraft-model region
 * (aircraftModels) sits AIRCRAFT_MODELS_OFFSET bytes into the region/object buffer
 * (world3dData): shapeDataOffset() (egmath.c) addresses models as the offset
 * difference &aircraftModels[off] - world3dData and drawWorldObject() re-adds it, so the
 * round-trip only resolves at that exact spacing.
 *
 * Reference build (asm): world3dData and aircraftModels are two distinct symbols pinned
 * at the right offsets by egfarbu2.asm, matching the original's codegen (which loads
 * the model segment dynamically because the two symbols are independent).
 *
 * Asm-free builds (NO_ASM / 64-bit): world3dData is a single contiguous buffer
 * (egfarbuf.c) and aircraftModels is a view into it at the fixed offset. The spacing is
 * then guaranteed by construction and is correct under both the 16-bit far model and
 * the flat 64-bit layout, with no dependence on linker placement.
 */
#ifdef STRICT_TYPES
extern char FAR world3dData[];
#else
extern uint8 FAR world3dData[];
#endif
#ifdef NO_ASM
#define aircraftModels (world3dData + AIRCRAFT_MODELS_OFFSET)
#else
extern char FAR aircraftModels[];
#endif

extern struct SpriteParams gaugeSpriteParams;
extern struct SpriteParams blitSpriteParams;
extern uint8 dacSupported;
extern uint8 exitCode;
extern uint16 voiceDataSize;
extern char *regionFileName;
extern int16 allocSize;
extern int16 viewCenterX;
extern int16 viewCenterY;
extern struct Waypoint waypoints[4];
extern int16 waypointIndex;
extern const struct ThreatType threatTypes[];
extern struct AircraftType aircraftTypes[]; /* 32-byte type records */
extern struct WeaponSpec weaponSpecs[39];
extern int16 playerDamageMask;
extern int16 fuelRemaining;
extern struct WeaponSlot weaponSlots[];
extern int16 weaponSlotIndex;
extern int16 autopilotAltitude;
extern int16 difficulty;
extern int16 difficultyTier;
extern int16 nightMode;
extern int16 inputDisabled;
extern int16 cockpitVisible;
extern char viewInSolidFlag;
extern int16 framesPerSecond;
extern struct PlayerWeapon playerWeapons[20];
extern struct Decoy decoys[];
extern struct Particle particles[8];
extern int16 smokeParticleSlot;
extern const int16 maneuverTable[3][8][8];
extern struct Projectile projectiles[];
extern int16 threatScopeRange;
extern int16 frameTick;
extern int16 demoMode;
extern int16 gearAutoRaiseArmed;
extern int16 destroyedCueDeadline;
extern int16 alertTimer;
extern int16 airTargetLock;
extern int16 groundTargetLock;
extern int16 smokeSourceIdx;
extern int16 scopeSweepTimer;
extern int16 radarPingColor;
extern int16 escortAircraftSlot;
extern int16 externalCamDist;
extern int16 inLandingCorridor;
extern int16 render3DTiles;
extern uint16 timeAccelMode;
extern int16 directorEventDeadline;
extern int16 directorMode;
extern int16 autoLandingActive;
extern const int16 neighborX[9];
extern const int16 neighborY[9];
extern const int16 neighborOffset[5];
extern size_t regionShapeCount;
extern uint16 regionShapeOffsets[];
extern uint16 tileObjectCounts[5][32];
extern size_t coordCountX;
extern size_t coordCountY;
extern size_t coordCountZ;
extern size_t sharedVertexCount;
extern uint8 horizonGroundColor;
extern uint8 colorLut[16];
extern int16 lodDistances[8], cullDistances[8];

/* egmodel.asm reserves words for both objSizeClass and insideObjectCount.
 * Some scene operations read or write only the low byte. */
union SceneWord {
    int16 word;
    uint8 lo;
};

extern union SceneWord objSizeClass;
extern int16 viewRotMatrix[9];
extern struct VtxScratch vtxScratch;
extern uint8 scratchBuf[];
extern const int16 sineTable[];
extern int16 clipMaxX;
extern int16 clipMaxY;
extern int16 lineX1;
extern int16 lineX2;
extern int16 lineY1;
extern int16 lineY2;
extern uint8 frameSyncPending;
extern uint8 timerTickByte;
extern char halfScaleRender;
extern uint8 hudDrawnFlag;
extern uint8 joyAxes[4];
extern uint8 joyRawX;
extern uint8 joyRawY;
extern int16 ourHeading;
extern int16 ourPitch;
extern int16 ourRoll;
extern uint16 scaledAltitude;
extern uint16 altitude;
extern int16 throttle;
extern int16 ownAircraftFlags;
extern int16 hudBottomY;
extern int16 ammoCountX[3];
extern struct PanelIndicator panelIndicators[20];
extern struct PageDesc *pageFront;
extern struct PageDesc *pageBack;
extern struct PageDesc *pageOffscreen;
extern char currentBufPage;
extern int16 mapZoomLevel;
extern int16 radarScopeRange;
extern int16 topMessageTimer;
extern int16 bottomMessageTimer;
extern uint8 extraScaleShift;
extern int16 buttonKeys[];
extern int16 soundReduction;

#define GLOBALS_EGAME
#include "shared/globals.h"
extern int16 detonationAnimTimer;
extern int16 trackedTargetIsKilled;
extern int16 startYDirection;
extern uint8 objectPointYSlots[];
extern int16 alertStateFrames;
extern int16 jetCoarsePosY;
extern int16 gunDamageTally;
extern char viewMessageText[80];
extern int16 slowestLevelAirspeed;
extern int16 *curPaddingX;
extern int16 missileSeekerCirclePosX;

extern int16 unusedEventFrameA;

extern char stringBuffer[];
extern int16 arcLineColor;
extern int16 flightPathPitchOffset;
extern char geeLoadMsg[];
extern int16 graphicsDetails;
extern int16 missionFrameTick;
extern int16 arrestingWireSnagged;
extern int16 shotFiredFlag;
extern int16 playerHitReceivedFlag;
extern int16 nearestBaseRangeFound;
extern int16 targetPanelShown;
extern int16 escortsAlertTimerFloor;
extern uint8 gridResWorld[];
extern int16 firedMissileSlot;
extern uint16 airspeed;
extern int16 camOrientMatrix[];
extern int16 currentSpeedKnots;
extern int16 bulletEntryCount;
extern uint8 objectPointXSlots[];
extern uint8 objectPointZSlots[];
extern int32 camWorldX;
extern int16 aimPointX;
extern int32 camWorldY;
extern int16 debrisClimbRate;
extern int16 aimPointY;
extern int16 camWorldZ;
extern int16 aimPointZ;
extern int16 pointVertPoolOfX[];
extern int16 shotDownPlaneHeight;
extern int16 ejected;
extern int16 pointVertPoolOfY[];
extern uint8 pointVertPoolOfZ[];
extern ViewMode curViewNo;
extern int16 navBearingAngle;
extern uint8 skyFillNo;
extern int16 arcLabelTarget;
extern int16 jetCoarsePosX;
extern int16 surfaceGroundHeight;
extern int16 recentBlastSiteXPos;
extern uint16 shotDownPlaneX;
extern char waterWreckShape[];
extern int16 gameStartup;
extern int16 recentBlastSiteYPos;
extern int16 recentBlastSiteZPos;
extern uint16 shotDownPlaneY;
extern int16 flightPathCueRow;
extern uint16 lastKeyPress;
extern int16 screenProjectedDist;
extern char groundWreckageObjectShape[];
extern int16 pilotViewXMap;
extern char numberBuf[];
extern int16 viewTargetRef;
extern int16 pilotViewYMap;
extern int16 pilotViewZMap;
extern int16 enemyWarningState;
extern int16 leftScreenDisplayState;
extern char hudMsgShown[80];
extern int16 rightPanelState;
extern int16 landingBaseIndex;
extern int16 mapDetailLevel;
extern int16 curCombatMode;
extern int16 *curPaddingY;
extern uint8 pitchLadderVisible[];
extern int16 missileSeekerCirclePosY;
extern int16 ticksOfFrame;
extern uint8 missionDoneSignal[];
extern int16 eyeDirectionDelta;
extern int16 gfxBufSeg;
extern int16 climbRateY;
extern int16 viewPosX;
extern int16 viewPosY;
extern const int8 targetCompatTable[20][TARGETKIND_COUNT];
extern int16 viewPosZ;
extern uint16 frameTimingAccum;
extern struct PageDesc *viewParams;
extern int16 rotSinPitch;
extern int16 rotCosPitch;
extern int16 rotSinRoll;
extern int16 rotCosRoll;
extern int16 frameSyncWait;
extern int16 kbdSensitivity;
extern int16 fireCooldown;
extern int16 objColorBase;
extern struct PageDesc *targetViewParams;
extern uint8 objShade;
extern char FAR *modelStreamPtr;
extern int16 objRelX;
extern int16 objRelY;
extern int16 objTransform[4];
extern uint8 objHasRotation;
extern int16 objDistance;
extern int16 modelVtxCount;
extern int16 modelPlaneCount;
extern uint8 modelWidePlaneMasks;
extern int16 visiblePlanesLo;
extern int16 visiblePlanesHi;
extern int16 sortedObjCount;
extern int16 spinAngle;
extern union SceneWord insideObjectCount;
extern uint8 skipSharedVertices;

#endif /* F15_SE2_EGDATA */
