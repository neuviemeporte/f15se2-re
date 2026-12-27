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
 * (g_aircraftModels) sits AIRCRAFT_MODELS_OFFSET bytes into the region/object buffer
 * (g_world3dData): shapeDataOffset() (egmath.c) addresses models as the offset
 * difference &g_aircraftModels[off] - g_world3dData and drawWorldObject() re-adds it, so the
 * round-trip only resolves at that exact spacing.
 *
 * Reference build (asm): g_world3dData and g_aircraftModels are two distinct symbols pinned
 * at the right offsets by egfarbu2.asm, matching the original's codegen (which loads
 * the model segment dynamically because the two symbols are independent).
 *
 * Asm-free builds (NO_ASM / 64-bit): g_world3dData is a single contiguous buffer
 * (egfarbuf.c) and g_aircraftModels is a view into it at the fixed offset. The spacing is
 * then guaranteed by construction and is correct under both the 16-bit far model and
 * the flat 64-bit layout, with no dependence on linker placement.
 */
#ifdef BUGFIX
extern char FAR g_world3dData[];
#else
extern uint8 FAR g_world3dData[];
#endif
#ifdef NO_ASM
#define g_aircraftModels (g_world3dData + AIRCRAFT_MODELS_OFFSET)
#else
extern char FAR g_aircraftModels[];
#endif

extern struct SpriteParams gaugeSpriteParams;
extern struct SpriteParams blitSpriteParams;
extern struct BulletTrack tracerTrailList[20];
extern uint8 g_dacSupported;
extern uint8 exitCode;
extern int16 gfxModeUnset;
extern int16 f15DgtlResult;
extern char *regnStr;
extern const char *scenarioPlh[];
extern int16 allocSize;
extern int16 g_sphereColor;
extern int16 g_viewCenterX;
extern int16 g_viewCenterY;
extern const int16 g_sphereRingTable[16];
extern struct Waypoint waypoints[4];
extern int16 waypointIndex;
extern int16 g_unusedWaypointTail;
extern const struct ThreatType g_threatTypes[];
extern struct AircraftType aircraftTypes[]; /* 32-byte type records */
extern struct Sam sams[39];
extern int16 g_bombDamageMask;
extern int16 g_fuelRemaining;
extern int16 g_decoyCount[];
extern struct MissileSpec missleSpec[];
extern int16 missileSpecIndex;
extern int16 g_gunAmmo;
extern int16 g_autopilotAltitude;
extern int16 g_difficulty;
extern int16 g_difficultyTier;
extern int16 g_nightMode;
extern int16 g_inputDisabled;
extern int16 g_hudVisible;
extern int16 g_frameRateScaling;
extern struct Missile missiles[20];
extern struct MapEvent mapEvents[]; /* 12-byte marker records */
extern struct Particle g_particles[8];
extern int16 g_smokeParticleSlot;
extern const int16 g_maneuverTable[3][8][8];
extern struct Projectile g_projectiles[];
extern int16 g_threatScopeRange;
extern int16 g_trackedEnemyIdx;
extern int16 frameTick;
extern int16 g_autopilotEngaged;
extern int16 g_gearDownArmed;
extern int16 g_destroyedCueDeadline;
extern int16 g_threatActiveTimer;
extern int16 g_airTargetLock;
extern int16 g_groundTargetLock;
extern int16 g_smokeSourceIdx;
extern int16 g_scopeSweepTimer;
extern int16 g_threatToneLevel;
extern int16 g_padlockAircraft;
extern int16 g_externalCamDist;
extern int16 g_prevThreatIndex;
extern int16 g_inLandingCorridor;
extern int16 g_render3DTiles;
extern int16 g_landingDoneFlag;
extern uint16 g_frameRateAccum;
extern uint16 g_timeAccelMode;
extern int16 g_directorEventDeadline;
extern int16 g_directorMode;
extern int16 g_resupplyCount;
extern int16 g_autoLandingActive;
extern int16 g_landingTimer;
extern const int16 g_weaponMarkerBoxX[];
extern int16 g_weaponMarkerSel;
extern uint8 g_renderPageToggle;
extern const uint8 g_colorPalettes[];
extern const int16 g_dirGridOffsets[];
extern struct NeighborSampling g_neighborSampling;
extern const int16 g_lodObjectCount[];
extern const int16 g_lodGridDim[];
extern size_t size3d3;
extern uint16 buf3d3[];
extern uint16 size3d3_2;
extern int16 sign3dt;
extern uint16 sizes3dt[];
extern uint16 matrix3dt[5][32];
extern int16 g_modelOffsetTable[];
extern size_t size3d3_4;
extern size_t size3d3_5;
extern size_t size3d3_6;
extern size_t size3d3_3;
extern int16 sign3dg;
extern const uint8 g_theaterGrids[];
extern int16 g_unusedLoadDoneFlag;
extern const int16 g_mapTileLodTable[];
extern uint8 g_horizonGroundColor;
extern uint8 colorLut[16];
extern int16 g_lodDistances[8], g_cullDistances[8];
extern int16 g_overlayBaseX[];
extern int16 g_overlayBaseY[];
extern int16 g_objRenderMode;
extern int16 g_viewRotMatrix[9];
extern struct VtxScratch vtxScratch;
extern uint8 flt15_buf2[];
extern const int16 g_angleLut[];
extern int16 g_clipMaxX;
extern int16 g_clipMaxY;
extern int16 g_lineX1;
extern int16 g_lineX2;
extern int16 g_lineY1;
extern int16 g_lineY2;
extern uint8 g_frameSyncPending;
extern uint8 g_timerTickByte;
extern char g_halfScaleRender;
extern uint8 g_hudDrawnFlag;
extern uint8 joyAxes[4];
extern uint8 g_joyRawX;
extern uint8 g_joyRawY;
extern const uint8 g_rollGeeTable[];
extern int16 g_orientMatrix[];
extern int16 g_yawMatrix[9];
extern int16 g_pitchMatrix[9];
extern int16 g_rollMatrix[9];
extern int16 g_matrixScratch[];
extern int16 g_ourHead;
extern int16 g_ourPitch;
extern int16 g_ourRoll;
/* g_playerViewAlt: compressed player altitude. int16 for most TUs; egtarget.c reads the same storage
   as uint16 (it #defines G_PLAYERVIEWALT_UNSIGNED before including this header). */
#ifdef G_PLAYERVIEWALT_UNSIGNED
extern uint16 g_playerViewAlt;
#else
extern int16 g_playerViewAlt;
#endif
extern uint16 g_altitude;
extern char g_orientationDirty;
extern int16 g_setThrust;
extern int16 g_joyCalibTimer;
extern int16 g_hudBottomY;
extern const int16 g_rearViewShape[];
extern ViewMode g_lastViewKey;
extern const int16 ammoNumX[];
extern int16 g_ammoCountX[3];
extern struct PanelIndicator g_tacmapIndicators[20];
extern int16 *g_pageFront;
extern int16 *g_pageBack;
extern int16 *g_pageOffscreen;
extern int16 g_mapZoomLevel;
extern char g_rollWasNonzero;
extern int16 g_rotationCounter;
extern int16 g_lastSpawnTick;
extern int16 g_radarScopeRange;
extern int16 g_mapCenterX;
extern int16 g_mapCenterY;
extern int16 g_hudMsgTimer;
extern int16 g_dirMsgTimer;
extern uint8 g_extraScaleShift;
extern char a15flt_xxx[];
extern int16 g_axisInputAccum[];
extern const int16 voiceCueThresholds[];
extern int16 unusedFrameSeed;
extern int16 g_scopeLineColor;
extern char stringBuffer[];
extern int16 rollPitchTrim;
extern int16 sphereAngleZ;
extern int16 g_radarMiddleX;
extern int16 g_scopeMapCenterY;
extern int16 chaseViewPitch;
extern char g_geesLabelBuf[];
extern int16 g_currentGeeLoad;
extern int16 g_currentDetailValue;
extern int16 missionFrameTick;
extern int16 abandonedPlaneNoseDown;
extern uint8 FAR *g_disketteMotorOffPtr;
extern FILE *diskFilePtr;
extern int16 shotFiredFlag;
extern int16 playerHitReceivedFlag;
extern int16 threatRefHeadNow;
extern int16 g_friendlyBaseDistance;
extern struct Game FAR *gameVars;
extern int16 enemyThreatRating;
extern int16 tileItemsUsed;
extern int16 threatObjCount;
extern int16 landingSizeX;
extern uint8 gridRes0[];
extern int16 ownAircraftFlags;
extern int16 g_runwayRangeY;
extern uint8 gridRes1[];
extern int16 g_targetVisibleNow;
extern int16 explosionShakeTimer;
extern int16 g_lockedTargetWasKilled;
extern uint8 gridRes2[];
extern struct TileObject *placedTileResult;
extern uint8 gridRes3[];
extern char previousPositionShown;
extern int16 g_samShowTtl;
extern uint8 terrainObjBuf[]; // #define MAX_TILE_DATA
extern int16 stallSpeedScaled;
extern uint8 gridResWorld[];
extern int16 firedMissileSlot;
extern int16 airspeed;
extern int16 g_enemyAircraftCount;
extern int16 camOrientMatrix[];
extern struct ViewSnapshot g_camSnapshots[];
extern int16 g_flightKnots;
extern int16 unusedViewCopyXSnap;
extern struct MapTarget targetObjectTable[75];
extern uint8 objectPointXSlots[];
extern int16 bulletEntryCount;
extern int16 g_curThrustVal;
extern uint8 mapCellSides[0x100];
extern int16 g_unusedPositionY;
extern int16 g_takeoffNorthDir;
extern int16 g_dangerWarningFrames;
extern uint8 objectPointYSlots[];
extern struct TargetSlot targetData[2];
extern uint8 shapePoolZIndices[];
extern int32 camEyeX;
extern struct SimObject mapPlaneList[];
extern int16 g_missileTonePause;
extern int32 camWorldY;
extern int16 aimPointX;
extern int16 g_ourLiftForce;
extern int16 g_currentWreckFallVel;
extern int16 camWorldZ;
extern int16 aimPointY;
extern uint8 hercMode;
extern int16 currentViewBank;
extern struct DynTileOverride addedTileList[];
extern int16 aimPointZ;
extern int32 g_playerWorldX;
extern int16 g_lastShotTimeLeft;
extern struct TileObject foundTile;
extern struct ReplayEvent g_missionTracks[256];
extern int32 g_playerPlaneWorldNorth;
extern int16 g_shapeVertValuesX[];
extern int16 g_ejectSequence;
extern uint8 g_modelCornerYTable[];
extern int16 g_scopeRangeArcDistance;
extern uint8 g_modelCornerPoolZ[];
extern ViewMode g_cameraViewKind;
extern int16 g_waypointAngle;
extern int16 lookPitchAngle;
extern int16 arcLabelTarget;
extern int16 skyFillNo;
extern int16 g_globeBufferRadii[];
extern int16 ourHitGridX;
extern int16 surfaceGroundHeight;
extern int16 playerPlaneTacmapX;
extern int16 g_shotDownMapX;
extern uint8 waterHitName[];
extern int16 g_lastHitSitePosY;
extern int16 g_modelFormatMagic;
extern int16 g_startState;
extern int16 g_hitSiteAlt;
extern int16 g_unusedFlagHistoryA;
extern int16 mapObjTotal;
extern int16 playerMapYNow;
extern int16 g_shotDownMapY;
extern uint8 worldUnitFlags[0x64];
extern int16 g_threatScopeRingEndAngle;
extern int16 g_ringScopeBegin;
extern char viewMessageText[80];
extern int16 gunDamageTally;
extern union REGS callRegsSet;
extern int16 shotDownPosAlt;
extern int16 g_unusedEventPrevB;
extern uint8 unitSideTable[UNIT_STATE_COUNT];
extern int16 g_glidePathSymbolRow;
extern int16 g_aamLockOnFlag;
extern int16 routeDistOffset;
extern int16 stickRollDemand;
extern int16 commWorldFarToNear;
extern int16 g_unusedEventHistOldest;
extern uint16 lastKeyPress;
extern int16 g_pointDepth;
extern int16 scopeClipBoundXMin;
extern int16 scopeClipBoundYMin;
extern int32 g_viewTargetX;
extern int16 bombTargetIdx;
extern int16 crashViewpointMapX;
extern int32 g_viewTargetY;
extern uint8 groundObjectShape[];
extern int16 g_viewTargetZ;
extern char g_numericTextScratch[];
extern int16 viewTargetObj;
extern int16 g_crashCameraPosY;
extern int16 g_prevScopeZoom;
extern int16 g_crashCameraPosZ;
extern int16 tacmapZoomShiftBits;
extern int16 enemyAirTotal;
extern int16 mapPlanesNumber;
extern int16 g_foeGroundNumber;
extern char hudMsgShown[80];
extern int16 g_leftMfdDisplayPage;
extern int16 enemyWarningState;
extern int16 g_infoDisplayKind;
extern int16 g_deckLandingAngle;
extern char *placeNames[];
extern int16 landingBaseIndex;
extern int16 mapDetailLevel;
extern char worldStrBuf[0x2EE];
extern int16 g_activeWeaponId;
extern int16 g_scopeLimitRight;
extern struct TileSceneObject *terrainTileStarts[5][32];
extern char g_currentDrawPage;
extern int16 g_lineBoundYMax;
extern int16 g_minimumSafeSpeed;
extern int16 g_stickPitchUp;
extern struct TileSceneObject *nextTileObj;
extern int16 g_eyeHeadingAngle;
extern int16 *g_drawBoundsX;
extern int16 firstBaseIndex;
extern uint8 ladderGeeFlag[];
extern int16 *g_viewLimitY;
extern int16 g_seekerCirclePosX;
extern struct GameComm FAR *commonInfo;
extern int16 threatRadarMode;
extern int16 airMissileSeekerY;
extern int16 g_ticksPerFrame;
extern uint8 g_flightOverFlag[];
extern int16 g_viewDirectionOffset;
extern int16 gfxBufSeg;
extern int16 g_climbDescentRate;
extern struct Proj3d g_proj3d;
extern size_t photoEntries;
extern int16 g_viewPosX;
extern int16 g_viewPosY;
extern const int8 g_targetCompatTable[];
extern int16 g_viewPosZ;
extern int16 *g_mapTerrainMode;
extern uint16 g_frameTimingAccum;
extern int16 *g_viewParams;
extern int16 g_sphereRadius;
extern int16 g_sphereDistZ;
extern int16 g_spherePitch;
extern int16 g_sphereRoll;
extern int16 g_frameSyncWait;
extern int16 g_kbdSensitivity;
extern int16 g_fireCooldown;
extern int16 g_objColorBase;
extern int16 g_unusedHudFlag;
extern int16 *g_targetViewParams;
extern uint8 g_objShade;
extern char FAR *g_modelStreamPtr;
extern int16 g_objRelX;
extern int16 g_objRelY;
extern int16 g_objTransform[4];
extern uint8 g_objHasRotation;
extern int16 g_objDistance;
extern int16 g_modelVtxCount;
extern int16 g_modelEdgeCount;
extern uint8 g_modelWideVtxFlag;
extern int16 g_vtxSignMaskLo;
extern int16 g_vtxSignMaskHi;
extern int16 g_sortedObjCount;
extern int16 g_spinAngle;
extern int16 g_posVisibleFlag;
extern uint8 g_offscreenRender;

#endif /* F15_SE2_EGDATA */
