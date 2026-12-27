#ifndef F15_SE2_EGDATA
#define F15_SE2_EGDATA
/* egame's globals. Uninitialised ones are in egdata.c, others in the file that uses them. */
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
#ifdef BUGFIX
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
extern struct BulletTrack tracerTrailList[20];
extern uint8 dacSupported;
extern uint8 exitCode;
extern int16 gfxModeUnset;
extern uint16 voiceDataSize;
extern char *regionFileName;
extern const char *theaterFiles[];
extern int16 allocSize;
extern int16 horizonFillColor;
extern int16 viewCenterX;
extern int16 viewCenterY;
extern const int16 horizonSkyRadiuses[16];
extern struct Waypoint waypoints[4];
extern int16 waypointIndex;
extern int16 unusedWaypointTail;
extern const struct ThreatType threatTypes[];
extern struct AircraftType aircraftTypes[]; /* 32-byte type records */
extern struct WeaponSpec weaponSpecs[39];
extern int16 playerDamageMask;
extern int16 fuelRemaining;
extern int16 decoyCount[];
extern struct WeaponSlot weaponSlots[];
extern int16 weaponSlotIndex;
extern int16 gunAmmo;
extern int16 autopilotAltitude;
extern int16 difficulty;
extern int16 difficultyTier;
extern int16 nightMode;
extern int16 inputDisabled;
extern int16 cockpitVisible;
extern int16 framesPerSecond;
extern struct PlayerWeapon playerWeapons[20];
extern struct Decoy decoys[];
extern struct Particle particles[8];
extern int16 smokeParticleSlot;
extern const int16 maneuverTable[3][8][8];
extern struct Projectile projectiles[];
extern int16 threatScopeRange;
extern int16 unusedTrackedEnemyIdx;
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
extern int16 prevLandingBaseIndex;
extern int16 inLandingCorridor;
extern int16 render3DTiles;
extern int16 landingDoneFlag;
extern uint16 frameRateAccum;
extern uint16 timeAccelMode;
extern int16 directorEventDeadline;
extern int16 directorMode;
extern int16 resupplyCount;
extern int16 autoLandingActive;
extern int16 landingTimer;
extern const int16 weaponMarkerBoxX[];
extern int16 weaponMarkerSel;
extern uint8 unusedRenderToggle;
extern const uint8 colorPalettes[4][16];
extern const int16 dirGridOffsets[8][9];
extern struct NeighborSampling neighborSampling;
extern const int16 lodEnabled[];
extern const int16 lodGridDim[];
extern size_t regionShapeCount;
extern uint16 regionShapeOffsets[];
extern uint16 shapeDataSize;
extern int16 tileFileSignature;
extern uint16 tileCounts[];
extern uint16 tileObjectCounts[5][32];
extern int16 photoPartOffsets[];
extern size_t coordCountX;
extern size_t coordCountY;
extern size_t coordCountZ;
extern size_t sharedVertexCount;
extern int16 gridFileSignature;
extern const uint8 theaterGrids[8][64];
extern int16 unusedLoadDoneFlag;
extern const int16 mapTileLodTable[];
extern uint8 horizonGroundColor;
extern uint8 colorLut[16];
extern int16 lodDistances[8], cullDistances[8];
extern int16 cullPaddingTableX[];
extern int16 cullPaddingTableY[];
extern int16 objSizeClass;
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
extern const uint8 rollGeeTable[];
extern int16 orientMatrix[];
extern int16 yawMatrix[9];
extern int16 pitchMatrix[9];
extern int16 rollMatrix[9];
extern int16 matrixScratch[];
extern int16 ourHeading;
extern int16 ourPitch;
extern int16 ourRoll;
extern uint16 scaledAltitude;
extern uint16 altitude;
extern char orientationDirty;
extern int16 throttle;
extern int16 joyCalibTimer;
extern int16 hudBottomY;
extern const int16 rearViewShape[];
extern ViewMode prevCameraViewKind;
extern const int16 ammoCountX2[];
extern int16 ammoCountX[3];
extern struct PanelIndicator panelIndicators[20];
extern struct PageDesc *pageFront;
extern struct PageDesc *pageBack;
extern struct PageDesc *pageOffscreen;
extern int16 mapZoomLevel;
extern char rollWasNonzero;
extern int16 rotationCounter;
extern int16 lastSpawnTick;
extern int16 radarScopeRange;
extern int16 mapCenterX;
extern int16 mapCenterY;
extern int16 topMessageTimer;
extern int16 bottomMessageTimer;
extern uint8 extraScaleShift;
extern char aircraftModelFile[];
extern int16 buttonKeys[];
extern int16 soundReduction;
extern const uint16 voiceCueThresholds[];
extern int16 unusedFrameSeed;
extern int16 arcLineColor;
extern char stringBuffer[];
extern int16 flightPathPitchOffset;
extern int16 negSinOfRoll;
extern int16 unusedMapAreaExtentX;
extern int16 unusedMapAreaExtentY;
extern int16 chaseViewPitch;
extern char geeLoadMsg[];
extern int16 totalAccelX16;
extern int16 graphicsDetails;
extern int16 missionFrameTick;
extern int16 arrestingWireSnagged;
extern uint8 FAR *bdaDisketteMotorCountdown;
extern FILE *diskFilePtr;
extern int16 shotFiredFlag;
extern int16 playerHitReceivedFlag;
extern int16 prevHeading;
extern int16 nearestBaseRangeFound;
extern struct Game FAR *gameVars;
extern int16 enemyThreatRating;
extern int16 tileItemsUsed;
extern int16 threatObjCount;
extern int16 landingStripHalfSizeX;
extern uint8 gridRes0[];
extern int16 ownAircraftFlags;
extern int16 landingStripHalfSizeY;
extern uint8 gridRes1[];
extern int16 targetPanelShown;
extern int16 detonationAnimTimer;
extern int16 trackedTargetIsKilled;
extern uint8 gridRes2[];
extern struct TileObject *placedTileResult;
extern uint8 gridRes3[];
extern char viewInSolidFlag;
extern int16 escortsAlertTimerFloor;
extern uint8 terrainObjBuf[]; // #define MAX_TILE_DATA
extern uint16 stallSpeedScaled;
extern uint8 gridResWorld[];
extern int16 firedMissileSlot;
extern uint16 airspeed;
extern int16 pursuersNear;
extern int16 camOrientMatrix[];
extern struct ViewSnapshot oldSnapshotsRing[];
extern int16 currentSpeedKnots;
extern int16 unusedViewCopyXSnap;
extern struct MapTarget targetObjectTable[75];
extern uint8 objectPointXSlots[];
extern int16 bulletEntryCount;
extern int16 jetThrottleSpeed;
extern uint8 mapCellSides[MAP_GRID_SIZE][MAP_GRID_SIZE];
extern int16 unusedOldYSnap;
extern int16 startYDirection;
extern int16 alertStateFrames;
extern uint8 objectPointYSlots[];
extern struct Target targetData[2];
extern uint8 objectPointZSlots[];
extern int32 camWorldX;
extern struct Aircraft mapPlaneList[];
extern int16 autoLockPauseFrames;
extern int32 camWorldY;
extern int16 aimPointX;
extern uint16 trimAngleOfAttack;
extern int16 debrisClimbRate;
extern int16 camWorldZ;
extern int16 aimPointY;
extern uint8 hercMode;
extern int16 currentViewBank;
extern struct DynTileOverride addedTileList[];
extern int16 aimPointZ;
extern int32 playerJetFinePosX;
extern uint16 lastProjectileHitTimeLeft;
extern struct TileObject hitTileObject;
extern struct ReplayEvent missionTrackRecords[256];
extern int32 playerJetFinePosY;
extern int16 pointVertPoolOfX[];
extern int16 ejected;
extern int16 pointVertPoolOfY[];
extern int16 scopePingDist;
extern uint8 pointVertPoolOfZ[];
extern ViewMode curViewNo;
extern int16 navBearingAngle;
extern int16 lookPitchAngle;
extern int16 arcLabelTarget;
extern uint8 skyFillNo;
extern int16 horizonRadiuses[];
extern int16 recentBlastSiteXPos;
extern int16 jetCoarsePosX;
extern int16 surfaceGroundHeight;
extern uint16 shotDownPlaneX;
extern char waterWreckShape[];
extern int16 recentBlastSiteYPos;
extern int16 modelsSignatureFound;
extern int16 gameStartup;
extern int16 recentBlastSiteZPos;
extern int16 mapObjTotal;
extern int16 jetCoarsePosY;
extern int16 unusedEventFrameA;
extern uint16 shotDownPlaneY;
extern uint8 worldUnitFlags[0x64];
extern int16 scopeArcEndsAt;
extern int16 scopeArcStartEdge;
extern char viewMessageText[80];
extern int16 gunDamageTally;
extern union REGS callRegsSet;
extern int16 shotDownPlaneHeight;
extern int16 unusedEventFramesBeforeB;
extern int8 unitSideTable[OBJECT_KIND_COUNT];
extern int16 flightPathCueRow;
extern int16 lockHeldFlag;
extern int16 routeDistOffset;
extern int16 stickRollDemand;
extern int16 commWorldFarToNear;
extern int16 unusedEventsFlagOldestFrame;
extern uint16 lastKeyPress;
extern int16 screenProjectedDist;
extern int16 scopeClipBoundXMin;
extern int16 scopeClipBoundYMin;
extern int32 lookTargetWorldX;
extern int16 bombTargetIdx;
extern int16 pilotViewXMap;
extern int32 lookTargetWorldY;
extern char groundWreckageObjectShape[];
extern int16 lookTargetWorldZ;
extern char intStringTmp[];
extern int16 viewTargetObj;
extern int16 pilotViewYCoord;
extern int16 previousScopeRangeShown;
extern int16 pilotViewZMap;
extern int16 tacmapZoomShiftBits;
extern int16 enemyAirTotal;
extern int16 mapPlanesNumber;
extern int16 enemyGroundTargetTotals;
extern char hudMsgShown[80];
extern int16 leftScreenDisplayState;
extern int16 enemyWarningState;
extern int16 rightPanelState;
extern int16 deckCounter;
extern char *placeNames[];
extern int16 landingBaseIndex;
extern int16 mapDetailLevel;
extern char worldStrBuf[0x2EE];
extern int16 curCombatMode;
extern int16 scopeClipBoundXMax;
extern struct TileSceneObject *terrainTileStarts[5][32];
extern char currentBufPage;
extern int16 scopeLimitBoundYMax;
extern int16 slowestLevelAirspeed;
extern int16 joyElevatorDemand;
extern struct TileSceneObject *nextTileObj;
extern int16 lookHeadingAngle;
extern int16 *curPaddingX;
extern int16 firstBaseIndex;
extern uint8 pitchLadderVisible[];
extern int16 *curPaddingY;
extern int16 missileSeekerCirclePosX;
extern struct GameComm FAR *commonInfo;
extern int16 siteIsRadar;
extern int16 missileSeekerCirclePosY;
extern int16 ticksOfFrame;
extern uint8 missionDoneSignal[];
extern int16 eyeDirectionDelta;
extern int16 gfxBufSeg;
extern int16 climbRateY;
extern struct Proj3d projectedViewpoint;
extern size_t photoEntries;
extern int16 viewPosX;
extern int16 viewPosY;
extern const int8 targetCompatTable[20][13];
extern int16 viewPosZ;
extern struct PageDesc *mapViewParams;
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
extern int16 unusedHudFlag;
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
extern int16 insideObjectCount;
extern uint8 skipSharedVertices;

#endif /* F15_SE2_EGDATA */
