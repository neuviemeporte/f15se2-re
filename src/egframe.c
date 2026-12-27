// seg000 debug code (/Zi) - split from egmain.c
#include "eg3dmap.h"
#include "eg3dview.h"
#include "egcode.h"
#include "egcombat.h"
#include "egdata.h"
#include "egflight.h"
#include "egframe.h"
#include "egkeys.h"
#include "egmath.h"
#include "egtacmap.h"
#include "egthreat.h"
#include "egtypes.h"
#include "egui.h"
#include "offsets.h"
#include "pointers.h"
#include "log.h"
#include "slot.h"
#include "const.h"
#include "comm.h"

#include <dos.h>
#include <conio.h>
#include <bios.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* How many events g_missionTracks holds */
static int16 g_eventLogCount;
/* Where moveNearFar is in the shared world buffer */
static uint8 FAR *farPointer;

/* Private helpers for this translation unit. */
void dispatchKeyScancode();
void tickMessageTimers();
void updateBulletsAndFire();
void updateTracerParticles();
void applyGravityFall();
void initFrameRandom();
void generateRandomRadioMessage();
void findWaypointFeatures();
void moveStuff();
void moveNearFar(void *nearPtr, int16 count);
int16 setCommWorldbufPtr();

/* waypoints: 4 navigation/target waypoints (map X/Y). [0] steerpoint, [3] threat. */
struct Waypoint waypoints[4] = {0};
int16 waypointIndex = 0;
/* g_unusedWaypointTail: a standalone word just past waypointIndex; only ever
   zeroed, never read. */
int16 g_unusedWaypointTail = 0;

/* g_threatTypes[23]: threat/weapon lethality table indexed by threat type — name,
 * lethality (base lethality/range), dangerTier (damage tier), flags
 * (bit 0 read by egthreat.c). Used to score incoming-threat danger. */
const struct ThreatType g_threatTypes[23] = {
    {"None", 0, 0, 0},
    {"SA-2", 200, 3, 0},
    {"SA-5", 350, 2, 0},
    {"SA-8B", 125, 5, 0},
    {"SA-10", 320, 7, 1},
    {"SA-11", 200, 5, 0},
    {"SA-12", 290, 6, 1},
    {"SA-13", 125, 3, 0},
    {"SA-N-4", 200, 4, 1},
    {"SA-N-5", 150, 3, 0},
    {"SA-N-6", 320, 6, 1},
    {"SA-N-7", 200, 5, 0},
    {"Hawk", 175, 6, 1},
    {"Rapier", 75, 8, 0},
    {"Tiger", 65, 4, 0},
    {"Seacat", 200, 2, 0},
    {"IL76", 200, 8, 3},
    {"", 50, 5, 0},
    {"", 70, 6, 0},
    {"", 80, 7, 1},
    {"", 100, 8, 1},
    {"OTH", 500, 5, 1},
    {"", 40, 3, 0},
};

/* aircraftTypes[19]: enemy/AI aircraft catalogue indexed by SimObject.spec —
 * name (+0), altName (" "+NATO reporting name, +7), then speed/turn/model fields.
 * modelId == -1 marks a type with no 3D model; viewModelId/viewModelIdFar are
 * read as a 2-element pair (egtarget.c). */
struct AircraftType aircraftTypes[19] = {
    {"MIG-23", " Flogger", 740, 560, 3, 17, 10, 2, 0},
    {"MIG-25", " Foxbat", 570, 700, 2, 18, 0, 2, 0},
    {"MIG-29", " Fulcrum", 700, 400, 5, 19, 20, 2, 0},
    {"F-1", " Mirage", 790, 930, 3, 20, 0, 2, 0},
    {"Su-27", " Flanker", 725, 715, 4, 19, 20, 2, 0},
    {"IL-76", " Mainstay", 400, 4000, 1, 16, 12, 2, 0},
    {"F-4E", " Phantom", 800, 520, 4, 18, 11, 2, 0},
    {"F-14", " Tomcat", 800, 800, 4, 19, 8, 2, 0},
    {"F-18", " Hornet", 660, 461, 5, -1, 0, 2, 0},
    {"An-72", " Coaler", 350, 620, 2, 0, 9, 2, 0},
    {"F-18", " Hornet", 660, 461, 5, -1, 4, 2, 0},
    {"MIG-23", " Flogger", 740, 560, 3, 0, 4, 2, 0},
    {"F-14", " Tomcat", 800, 800, 4, -1, 8, 2, 0},
    {"F-4E", " Phantom", 800, 520, 4, -1, 11, 2, 0},
    {"MIG-17", " Fresco", 550, 300, 3, 17, 16, 2, 0},
    {"Tu-95", " Bear", 410, 5100, 1, 0, 18, 2, 0},
    {"Mi-24", " Hind", 200, 300, 1, 17, 19, 2, 0},
    {"F-5", " Tiger", 500, 250, 3, 22, 22, 2, 0},
    {"767", " Boeing", 400, 1000, 1, -1, 18, 2, 0},
};

/* sams[39]: threat/weapon spec table — name, lockRange (radar/detect range),
 * maxSpeed (projectile speed term), weaponClass (WCLASS_*), turnRate, modelId
 * (category). Indexed by threat/weapon id. */
struct Sam sams[39] = {
    {"None", 0, 0, WCLASS_HEAT_REAR, 1, 19},
    {"SA-2", 125, 2000, WCLASS_RADAR_1, 4, 19},
    {"SA-5", 150, 1800, WCLASS_RADAR_1, 1, 19},
    {"SA-8B", 65, 1200, WCLASS_RADAR_2, 3, 19},
    {"SA-10", 125, 1800, WCLASS_RADAR_3, 2, 19},
    {"SA-11", 100, 1500, WCLASS_RADAR_2, 3, 19},
    {"SA-12", 150, 2000, WCLASS_RADAR_3, 2, 19},
    {"SA-13", 65, 900, WCLASS_HEAT_REAR, 4, 19},
    {"SA-N-4", 30, 1200, WCLASS_RADAR_2, 3, 19},
    {"SA-N-5", 30, 900, WCLASS_HEAT, 4, 19},
    {"SA-N-6", 125, 1800, WCLASS_RADAR_3, 2, 19},
    {"SA-N-7", 100, 1500, WCLASS_RADAR_2, 3, 19},
    {"Hawk", 125, 900, WCLASS_RADAR_2, 3, 19},
    {"Rapier", 65, 1200, WCLASS_RADAR_2, 4, 19},
    {"Tiger", 30, 900, WCLASS_RADAR_1, 3, 19},
    {"Seacat", 30, 900, WCLASS_RADAR_1, 3, 19},
    {"AA-2", 14, 1500, WCLASS_HEAT, 4, 19},
    {"AA-8", 12, 1800, WCLASS_HEAT_REAR, 5, 19},
    {"AA-6", 50, 2400, WCLASS_RADAR_2, 2, 19},
    {"AA-7", 34, 1800, WCLASS_RADAR_2, 2, 19},
    {"AA-9", 82, 2000, WCLASS_RADAR_2, 3, 19},
    {"AA-10", 64, 2000, WCLASS_RADAR_3, 4, 19},
    {"AIM120", 32, 2400, WCLASS_AIR_TO_AIR, 4, 1},
    {"AIM-9", 17, 2000, WCLASS_AIR_TO_AIR, 8, 1},
    {"HARM", 20, 1200, WCLASS_ANTI_RADAR, 2, 1},
    {"Penguin", 32, 500, WCLASS_ANTI_SHIP, 2, 19},
    {"Harpoon", 60, 500, WCLASS_ANTI_SHIP, 2, 19},
    {"AGM-65", 32, 800, WCLASS_AIR_TO_GROUND, 2, 13},
    {"LGBOMB", 10, 0, WCLASS_GUIDED_BOMB, 2, 15},
    {"RTBOMB", 0, 0, WCLASS_RETARDED_BOMB, 2, 15},
    {"FFBOMB", 0, 0, WCLASS_FREE_FALL_BOMB, 2, 15},
    {"AIM-7W", 44, 2400, WCLASS_RADAR_2, 4, 1},
    {"AIM-9W", 12, 2000, WCLASS_HEAT_REAR, 5, 1},
    {"SA-14", 16, 900, WCLASS_HEAT_REAR, 5, 1},
    {"AA-6", 50, 2400, WCLASS_HEAT, 2, 19},
    {"AA-7", 34, 1800, WCLASS_HEAT, 2, 19},
    {"AA-9", 82, 2000, WCLASS_HEAT, 3, 19},
    {"AA-10", 64, 2000, WCLASS_HEAT_REAR, 4, 19},
    {"Equip.", 0, 0, WCLASS_RETARDED_BOMB, 0, 14},
};
int16 g_bombDamageMask = 4;
int16 g_fuelRemaining = 5000;

/* Countermeasure ammo counters, indexed by DECOY_*. g_decoyCount[0] is unused. */
int16 g_decoyCount[4] = {0, 12, 18, 3};

/* missleSpec[4]: per-loadout-slot {weaponIdx, ammo}; populated at mission start
 * from commonInfo, indexed by missileSpecIndex. */
struct MissileSpec missleSpec[4] = {{0, 4}, {1, 4}, {5, 6}, {0, 0}};
int16 missileSpecIndex = 0;
int16 g_gunAmmo = 650;
int16 g_autopilotAltitude = 0;
int16 g_difficulty = 1;
int16 g_difficultyTier = 1;
int16 g_nightMode = 0;
int16 g_inputDisabled = 0;
int16 unusedSetting = 1;
int16 g_hudVisible = 1;
int16 g_frameRateScaling = 4;

/* missiles[20]: player weapon catalogue — shortName (designation; egame never
 * reads it — hit reports take their short name from sams[].name), longName (the
 * name shown in all missiles[] weapon messages), specIndex (signed sams[] index,
 * -1/-2 = non-threat stores), quantity. */
struct Missile missiles[20] = {
    {"AIM-9M", "Sidewinder", 0x17, 4},
    {"AIM-120", "AMRAAM ", 0x16, 4},
    {"AGM-88A", "HARM", 0x18, 4},
    {"AIM-7M", "Sparrow", 0x16, 4},
    {"AGM-86A", "Harpoon", 0x1A, 1},
    {"AGM-65D", "Maverick", 0x1B, 6},
    {"GBU-12", "Paveway", 0x1C, 8},
    {"Mk 20", "Rockeye", 0x1D, 2},
    {"Dndl", "Durandal", 0x1D, 2},
    {"Mk 82-0", "Slick", 0x1E, 3},
    {"Mk 82-1", "Snakeye", 0x1D, 3},
    {"Mk 20", "Rockeye II", 0x1C, 4},
    {"Mk 122", "Fireeye", 0x1E, 2},
    {"CBU-72", "Fuel-Air", 0x1C, 2},
    {"Mk 35", "IN Cluster", 0x1D, 2},
    {"ISC B-1", "Minelets", 0x1D, 1},
    {"135 mm", "Camera", -1, 1},
    {"1900lbs", "Extra Fuel", -2, 1},
    {"20 mm", "Guns", 0, 1},
    {"Special", "Equip", 0x26, 1},
};
/* g_targetCompatTable: weapon/target compatibility matrix, 20 weapons x 13 target
   categories, read as g_targetCompatTable[weaponIdx*13 + (unitSideTable[..] & 0xf)] by
   missileTargetCompat (egtacmap.c). Rows w0/w1 (Sidewinder/AMRAAM) and
   w16/w17/w19 are all zero; type-1 weapons do not use it. */
extern const int8 g_targetCompatTable[260] = {
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 2, 6, 2, 0, 2, 5,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 6,
    2, 1, 2, 2, 3, 4, 3, 3, 4, 4, 4, 1, 2,
    4, 1, 2, 4, 5, 5, 4, 4, 5, 4, 4, 1, 3,
    0, 0, 4, 4, 0, 0, 5, 5, 4, 4, 5, 0, 4,
    0, 8, 0, 0, 2, 1, 0, 0, 0, 0, 0, 0, 0,
    3, 1, 3, 4, 1, 1, 4, 2, 3, 3, 4, 0, 3,
    0, 1, 4, 4, 0, 0, 4, 0, 2, 0, 4, 0, 0,
    1, 1, 4, 4, 1, 1, 4, 4, 4, 4, 4, 1, 3,
    2, 0, 4, 4, 0, 2, 5, 3, 3, 2, 5, 1, 3,
    4, 0, 0, 6, 0, 5, 0, 0, 0, 4, 0, 5, 2,
    1, 0, 6, 4, 0, 0, 6, 6, 3, 6, 6, 0, 3,
    0, 6, 0, 3, 0, 0, 2, 3, 0, 0, 3, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    3, 0, 4, 4, 0, 2, 4, 4, 3, 4, 5, 0, 3,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
/* mapEvents: 4 tactical-map marker slots (flare/chaff/lock markers). A slot is
   free when ttl == 0; entries are aged down by tickMessageTimers. */
struct MapEvent mapEvents[4] = {0};

/* g_particles: 8-entry ring of short-lived world effect markers (smoke trails,
 * weapon-hit sparks, flight markers); see struct Particle (8-byte record). */
struct Particle g_particles[8] = {0};
int16 g_smokeParticleSlot = 0;

/* g_maneuverTable[3][8][8]: terrain/threat lookup, read as [a][r][t].
 * g_targetVisibleNow: scalar flag (compared against 0/1). */
extern const int16 g_maneuverTable[3][8][8] = {
    {
        {3, 3, 2, 1, 0, -1, -2, -1},
        {3, 2, 2, 2, 1, 1, 1, 2},
        {3, 3, 3, 2, 2, 2, 3, 3},
        {3, 3, 3, 3, 3, -3, -3, -3},
        {3, 3, 3, -3, -3, -3, -3, -3},
        {-3, -3, -2, -2, -2, -3, -3, -3},
        {-2, -1, -1, -1, -2, -2, -2, -3},
        {1, 2, 1, 0, -1, -2, -3, -3},
    },
    {
        {2, 3, 2, 2, 1, 1, 1, -2},
        {4, 4, 3, 2, 1, 4, 4, 4},
        {4, 4, 4, 4, -2, 4, 4, 4},
        {4, 4, -4, -4, 4, 4, 4, 4},
        {-4, -4, -4, -4, 4, 4, -4, -4},
        {-4, -4, -4, 2, -4, -4, -4, -4},
        {-4, -4, -4, -1, -3, -4, -4, -4},
        {2, -1, -1, -1, -2, -2, -3, -1},
    },
    {
        {2, 3, 2, 2, 1, 1, -1, -2},
        {4, 4, 3, 2, 1, 4, -4, 4},
        {4, 4, 4, 4, 0x0100, 4, 0x0100, 0x0100},
        {0x0100, 4, -4, -4, 0x0200, 4, 0x0100, 0x0100},
        {0x0100, 0x0100, -4, 0x0200, 4, 4, -4, 0x0100},
        {0x0100, 0x0100, -4, 4, -4, -4, -4, -4},
        {-4, 4, 0x0100, -1, -3, -4, -4, -4},
        {2, 1, -1, -1, -2, -2, -3, -1},
    },
};

/* g_projectiles: in-flight projectile/missile table (player rounds + threat
 * shots), 12 entries. g_camSnapshots: 16-entry camera/view replay snapshot ring. */
struct Projectile g_projectiles[12] = {0};
int16 g_threatScopeRange = 4;
int16 g_trackedEnemyIdx = -1;
int16 frameTick = 0;
int16 g_autopilotEngaged = 0;
int16 g_gearDownArmed = 1;
int16 g_destroyedCueDeadline = 0;
int16 g_threatActiveTimer = 0;
int16 g_airTargetLock = -1;
int16 g_groundTargetLock = -1;
int16 g_smokeSourceIdx = -1;
int16 g_scopeSweepTimer = 1;
int16 g_threatToneLevel = 0;
int16 g_padlockAircraft = -1;
int16 g_externalCamDist = 4;
int16 g_prevThreatIndex = -1;
int16 g_inLandingCorridor = 1;
int16 g_render3DTiles = 1;
int16 g_landingDoneFlag = 1;
uint16 g_frameRateAccum = 0;
/* g_timeAccelMode: time-compression toggle (ALT+A). 1 = real time,
   2 = accelerated (halves g_frameRateScaling so mission time advances
   twice as fast; the tac map shows "ACCEL"). */
uint16 g_timeAccelMode = 1;
int16 g_directorEventDeadline = -1;
int16 g_directorMode = 0;
int16 g_resupplyCount = 1;
int16 g_autoLandingActive = 0;
int16 g_landingTimer = 0;

// ==== seg000:0x0720 ====
void updateFrame(void) {
    int16 unusedM;
    uint16 val;
    int16 i;
    uint16 screenY;
    int16 unitNo, tmp;

    (void)unusedM;
#ifdef DEBUG
    {
        static int16 sig_was_ok = 1;
        int16 s4 = *(int16 FAR *)((char FAR *)commonInfo - 4);
        if (sig_was_ok && (uint16)s4 != 0xca01) {
            sig_was_ok = 0;
            LogError(("SIG CORRUPTED at frame %d: commonInfo-4(MCB)=%04x", frameTick, s4));
        }
    }
#endif

    playerPlaneTacmapX = (int16)((g_playerWorldX + 0x10L) >> 5);
    playerMapYNow = -((int16)((g_playerPlaneWorldNorth + 0x10L) >> 5) - 0x8000);

    if (g_startState == 1) {
        ownAircraftFlags = 0;
        if (gameVars->difficulty == DIFFICULTY_DEMO) {
            gameVars->difficulty = DIFFICULTY_VETERAN;
            g_autopilotEngaged = 1;
            ownAircraftFlags |= PLAYERF_TRAINING;
            *(char FAR *)&commonInfo->trainingFlag |= 1;
        }
        i = (uint8)commonInfo->sndOvlName[0];
        if (i == 0x69 || i == 0x49) {
            g_axisInputAccum[2] = 1;
        }
        findWaypointFeatures();
        g_threatActiveTimer = 0;
        g_scopeSweepTimer = 1;
        g_airTargetLock = g_groundTargetLock = -1;
        g_fireCooldown = g_bombDamageMask = missileSpecIndex = g_autopilotAltitude = waypointIndex = g_unusedWaypointTail = 0;
        landingBaseIndex = g_unusedFlagHistoryA = g_unusedEventPrevB = g_unusedEventHistOldest = (int8)(g_halfScaleRender = 0);
        aimPointX = aimPointY = aimPointZ = 0;
        g_prevThreatIndex = g_smokeSourceIdx = -1;
        g_fuelRemaining = 10000;
        gunDamageTally = 0;
        waypointIndex = 1;
        g_activeWeaponId = WEAPONTYPE_AIR_TO_AIR;
        drawWeaponSelectMarker(0);
        g_frameTimingAccum = 12;
        g_frameRateScaling = 4;
        recalcTimeScale();
        g_mapZoomLevel = 1;
        g_radarScopeRange = 1;
        tmp = g_takeoffNorthDir = (gameVars->theater == THEATER_DESERT_STORM) ? 1 : (gameVars->theater & 1) ? 1
                                                                                                            : -1;

        if (((targetObjectTable[targetData[0].viewIndex].flags) & TARGETF_CARRIER) != 0) {
            g_playerWorldX -= (int32)(tmp * 0x80);
            *(char *)&ownAircraftFlags |= PLAYERF_BRAKES;
        } else {
            g_playerPlaneWorldNorth -= (int32)(1800 * g_takeoffNorthDir);
        }
        initFrameRandom();
        appendMapEvent(8, 0);
        initTacMapView();
        switchIndicatorColor(3, COLOR_LIGHTGREEN);
        setActivePanel(PANEL_TRACKCAM);
        g_groundTargetLock = g_airTargetLock = -1;
        g_difficultyTier = 2;
        g_difficulty = gameVars->difficulty;
        gameVars->flightRealism = 1;
        g_currentDetailValue = commonInfo->setupDetail;
        setupLodDistances();
        commonInfo->landingType = 1;
        g_gunAmmo = 1000;
        /* Rookie and demo missions start in the air, the first one with aircraft ahead of the player. */
        if (g_difficulty == DIFFICULTY_ROOKIE || g_autopilotEngaged != 0) {
            g_takeoffNorthDir = ((uint16)(playerMapYNow - waypoints[1].mapY) < 0x8000u) ? 1 : -1;
            g_altitude = 2000;
            airspeed = 8100;
            g_setThrust = 100;
            UpdateThrottleState();
            *(char *)&ownAircraftFlags |= PLAYERF_GEAR_UP;
            *(char *)&ownAircraftFlags &= ~PLAYERF_BRAKES;
            if (gameVars->totalScore == 0 && gameVars->theater != THEATER_DESERT_STORM) {
                for (i = 0; i < mapPlanesNumber - 4; i++) {
                    if ((i & 1) == 0) {
                        mapPlaneList[i].flags.b[0] |= AIRCRAFTF_PRESENT;
                        mapPlaneList[i].alt = 2200;
                        mapPlaneList[i].speed = 300;
                        mapPlaneList[i].posX = i * 12 + playerPlaneTacmapX - 36;
                        mapPlaneList[i].posY = playerMapYNow - (i * 0x20 + 150) * g_takeoffNorthDir;
                        mapPlaneList[i].worldX = (int32)mapPlaneList[i].posX * 32;
                        mapPlaneList[i].worldY = (int32)mapPlaneList[i].posY * 32;
                        mapPlaneList[i].heading.w = g_ourHead + 0x8000;
                    }
                }
            }
        }
        if (gameVars->theater != THEATER_DESERT_STORM) {
            mapPlaneList[1].flags.b[0] |= AIRCRAFTF_PRESENT;
            mapPlaneList[1].alt = 2100;
            mapPlaneList[1].speed = 700;
            mapPlaneList[1].posX = playerPlaneTacmapX;
            mapPlaneList[1].posY = 80 * g_takeoffNorthDir + playerMapYNow;
            mapPlaneList[1].worldX = (int32)mapPlaneList[1].posX * 32;
            mapPlaneList[1].worldY = (int32)mapPlaneList[1].posY * 32;
            mapPlaneList[1].heading.w = g_ourHead;
        }
        g_takeoffNorthDir = tmp;
        initWeaponLoadout();
        g_startState = 2;
        gfx_flipPage();
        enemyThreatRating = computeThreatScore();
    }

    val = clampRange(playerPlaneTacmapX, 0x100, 0x7e00);
    if (val != playerPlaneTacmapX) {
        playerPlaneTacmapX = val;
        g_playerWorldX = (int32)val << 5;
    }
    val = clampRange(playerMapYNow, 0x200, 0x7d00);
    if (val != playerMapYNow) {
        playerMapYNow = val;
        g_playerPlaneWorldNorth = (int32)(0x8000 - playerMapYNow) << 5;
    }

    *MAKEFAR(char, SEG_LOWMEM, OFF_BDA_KEYFLAGS) &= 0xf;
    updateThreatSites();
    updateObjects();
    updateThreatTargeting();
    tickMessageTimers();
    updateBulletsAndFire();
    updateTracerParticles();
    applyGravityFall();

    if (objectToScreen(playerPlaneTacmapX, playerMapYNow, (int16 *)&val, (int16 *)&screenY) != 0) {
        g_currentDrawPage = -(gfx_getDisplayPage() - 1);
        gfx_copyRect(2, val - 3, screenY - 3, g_currentDrawPage, val - 3, screenY - 3, 6, 6);
        blitSprite(val - 1, screenY - 1, ((g_ourHead + 0x1000) >> 0xd & 7) * 4 + 164, 4, 4, 4, 0);
        g_currentDrawPage = 1 - g_currentDrawPage;
        if (((int16)val < 32 || (int16)val > 88 || (int16)screenY < 118 || (int16)screenY > 162) && g_mapZoomLevel > 2) {
            g_mapZoomLevel--;
            redrawTacMap(playerPlaneTacmapX, playerMapYNow);
        }
    } else {
        redrawTacMap(playerPlaneTacmapX, playerMapYNow);
    }

    unusedViewCopyXSnap = playerPlaneTacmapX;
    g_unusedPositionY = playerMapYNow;

    if (frameTick == g_directorEventDeadline) {
        if (g_autopilotEngaged == 0) {
            g_cameraViewKind = VIEW_COCKPIT;
        }
        g_directorEventDeadline = -1;
    }
    if (g_threatActiveTimer != 0) {
        g_threatActiveTimer--;
    }
    if (g_destroyedCueDeadline != 0 && frameTick == g_destroyedCueDeadline) {
        g_destroyedCueDeadline = 0;
        playVoiceCue(2);
    }

    if ((frameTick & 7) != 0) goto skip_target_section;

    /* The nearest friendly or neutral base becomes the landing waypoint. */
    g_prevThreatIndex = landingBaseIndex;
    g_friendlyBaseDistance = 0x7fff;
    for (i = 0; i < mapObjTotal; i++) {
        if ((targetObjectTable[i].flags & (TARGETF_AIRFIELD | TARGETF_CARRIER)) != 0 &&
            (targetObjectTable[i].flags & (TARGETF_NEUTRAL | TARGETF_FRIENDLY)) != 0 &&
            (targetObjectTable[i].flags & TARGETF_AIRSTRIP) == 0) {
            tmp = rangeApprox(playerPlaneTacmapX - targetObjectTable[i].mapX, playerMapYNow - targetObjectTable[i].mapY);
            if (tmp < g_friendlyBaseDistance) {
                g_friendlyBaseDistance = tmp;
                landingBaseIndex = i;
            }
        }
    }
    if (g_prevThreatIndex != landingBaseIndex) {
        targetData[1].viewIndex = landingBaseIndex;
        waypoints[3].mapX = targetObjectTable[landingBaseIndex].mapX;
        waypoints[3].mapY = targetObjectTable[landingBaseIndex].mapY;
    }

    /* Magic signature check, only done when the plane is moving? */
    if ((char)frameTick == 0 && frameTick != 0) {
        if (*((int32 HUGE *)commonInfo - 1) != COMM_MCB_VALUE_MAGIC) {
            finalizeMission(1);
            exitCode = 0;
        }
    }

    /* Populate a newly chosen landing base: two patrol slots and two parked aircraft. */
    if (g_prevThreatIndex != landingBaseIndex && (targetObjectTable[landingBaseIndex].flags & TARGETF_AIRSTRIP) == 0) {
        for (i = 1; i <= 2; i++) {
            mapPlaneList[mapPlanesNumber - i].flags.b[0] &= ~AIRCRAFTF_PRESENT;
            mapPlaneList[mapPlanesNumber - i].spec = targetObjectTable[landingBaseIndex].flags & TARGETF_FRIENDLY ? 13 : 0;
            if (targetObjectTable[landingBaseIndex].flags & TARGETF_NEUTRAL) {
                mapPlaneList[mapPlanesNumber - i].spec = 18;
            }
            mapPlaneList[mapPlanesNumber - i].objType = landingBaseIndex;
        }
        for (i = 3; i <= 4; i++) {
            unitNo = mapPlanesNumber - i;
            mapPlaneList[unitNo].flags.b[0] |= AIRCRAFTF_PRESENT;
            mapPlaneList[unitNo].posX = targetObjectTable[landingBaseIndex].mapX;
            mapPlaneList[unitNo].posY = targetObjectTable[landingBaseIndex].mapY;
            if ((targetObjectTable[landingBaseIndex].flags & TARGETF_CARRIER) != 0) {
                mapPlaneList[unitNo].posX += g_takeoffNorthDir * 5;
                mapPlaneList[unitNo].posY += (i & 1) * g_takeoffNorthDir * 0x10;
                mapPlaneList[unitNo].alt = 132;
            } else {
                mapPlaneList[unitNo].posX += 10;
                mapPlaneList[unitNo].posY += ((i + landingBaseIndex) & 3) * 0x10;
                mapPlaneList[unitNo].alt = 4;
            }
            mapPlaneList[unitNo].worldX = (int32)mapPlaneList[unitNo].posX << 5;
            mapPlaneList[unitNo].worldY = (int32)mapPlaneList[unitNo].posY << 5;
            mapPlaneList[unitNo].heading.w = -randomRange(0x4000);
            mapPlaneList[unitNo].spec = targetObjectTable[landingBaseIndex].flags & TARGETF_FRIENDLY ? 8 : 11;
            if (targetObjectTable[landingBaseIndex].flags & TARGETF_NEUTRAL) {
                mapPlaneList[unitNo].spec = 9;
            }
        }
    }

    /* Send in one of the base's patrol aircraft if its slot is free. */
    if ((frameTick & 0x7f) == 0) {
        if ((targetObjectTable[landingBaseIndex].flags & TARGETF_AIRSTRIP) == 0) {
            unitNo = frameTick & 0x80 ? mapPlanesNumber - 1 : mapPlanesNumber - 2;
            if ((mapPlaneList[unitNo].flags.b[0] & AIRCRAFTF_PRESENT) == 0) {
                spawnEnemyAircraft(unitNo, landingBaseIndex);
                mapPlaneList[unitNo].flags.w = AIRCRAFTF_IN_USE | AIRCRAFTF_PRESENT | AIRCRAFTF_RETURNING | AIRCRAFTF_APPROACH;
                mapPlaneList[unitNo].alt = 1000;
                mapPlaneList[unitNo].speed = 250;
                mapPlaneList[unitNo].worldY += g_takeoffNorthDir * 0x3000;
            }
        }
        g_unusedEventHistOldest = g_unusedEventPrevB;
        g_unusedEventPrevB = g_unusedFlagHistoryA;
        g_unusedFlagHistoryA = 0;
    }

skip_target_section:
    /* Find out if there is a runway or deck under the aircraft. */
    if (g_friendlyBaseDistance < 0x200 || surfaceGroundHeight == g_playerViewAlt) {
        surfaceGroundHeight = 0;
        landingSizeX = 0xa0;
        g_runwayRangeY = 0x800;
        if (targetObjectTable[landingBaseIndex].flags & TARGETF_AIRSTRIP) {
            g_runwayRangeY = 0x400;
        }
        if (targetObjectTable[landingBaseIndex].flags & TARGETF_CARRIER) {
            surfaceGroundHeight = 0x80;
            landingSizeX = 0x100;
            g_runwayRangeY = 0x3c0;
            /* The arresting wires stop the aircraft. */
            if (g_playerViewAlt == 0x80 && g_flightKnots > 0x50) {
                if ((uint16)(playerMapYNow - targetObjectTable[landingBaseIndex].mapY) * g_takeoffNorthDir >= 0x10 && (uint16)(playerMapYNow - targetObjectTable[landingBaseIndex].mapY) * g_takeoffNorthDir <= 0x14) {
                    if (abs((int16)(g_ourHead - ((1 - g_takeoffNorthDir) << 0xe))) < 0x2000) {
                        abandonedPlaneNoseDown = 1;
                        makeSound(SOUND_DECOY, 2);
                    }
                }
            }
        }
        if (gameVars->flightRealism == 1) {
            landingSizeX += 0x100;
            g_runwayRangeY += 0x200;
        }
        if (abs(playerPlaneTacmapX - targetObjectTable[landingBaseIndex].mapX) > (landingSizeX >> 5) ||
            (abs(playerMapYNow - targetObjectTable[landingBaseIndex].mapY) > (g_runwayRangeY >> 5))) {
            surfaceGroundHeight = 0;
            g_inLandingCorridor = 0;
        } else {
            g_inLandingCorridor = 1;
            /* Stopped at a base: ends the mission if both targets are done, otherwise rearms. */
            if ((g_flightKnots <= 1) && ((frameTick & 7) == 0) && targetObjectTable[landingBaseIndex].flags & (TARGETF_NEUTRAL | TARGETF_FRIENDLY) && g_landingTimer != 0 && !(targetObjectTable[landingBaseIndex].flags & TARGETF_AIRSTRIP)) {
                g_gearDownArmed = 1;
                g_landingDoneFlag = 1;
                if (g_landingTimer++ == 1) {
                    hudMessage("Safe Landing");
                    g_autopilotAltitude = 0;
                    g_autoLandingActive = 0;
                    playVoiceCue(4);
                }
                if ((ownAircraftFlags & (PLAYERF_SECONDARY_DONE | PLAYERF_PRIMARY_DONE)) == (PLAYERF_SECONDARY_DONE | PLAYERF_PRIMARY_DONE)) {
                    if (g_landingTimer > g_frameRateScaling) {
                        finalizeMission(0);
                    }
                } else {
                    if (g_landingTimer == 2) {
                        g_resupplyCount++;
                        appendMapEvent(10, landingBaseIndex);
                    }
                    if (g_landingTimer > g_frameRateScaling) {
                        initWeaponLoadout();
                        if (frameTick & 8) {
                            hudMessage("Ready for takeoff");
                        } else {
                            hudMessage("Weapons replenished");
                        }
                    }
                }
            }
        }
    end_landing_check:
        /* Rookies are landed automatically once a target is done. */
        if ((g_landingDoneFlag == 0) && (g_difficulty == DIFFICULTY_ROOKIE) && ownAircraftFlags & (PLAYERF_SECONDARY_DONE | PLAYERF_PRIMARY_DONE)) {
            if (abs(playerPlaneTacmapX - targetObjectTable[landingBaseIndex].mapX) < 0x10 && abs(playerMapYNow - targetObjectTable[landingBaseIndex].mapY) < 0x10) {
                g_setThrust = airspeed = g_altitude = 0;
                g_playerWorldX = (int32)targetObjectTable[landingBaseIndex].mapX << 5;
                g_playerPlaneWorldNorth = (int32)(0x8000 - targetObjectTable[landingBaseIndex].mapY) << 5;
            } else {
                hudMessage("Automatic Landing Engaged");
                g_autoLandingActive = 1;
                i = g_frameRateScaling * 2;
                if (i > 14) {
                    i = 14;
                }
                airspeed = 5400;
                g_altitude -= (g_altitude - surfaceGroundHeight) / i;
                if (g_altitude < surfaceGroundHeight + 5) {
                    g_altitude = surfaceGroundHeight + 5;
                }
                g_playerWorldX -= (g_playerWorldX - ((int32)targetObjectTable[landingBaseIndex].mapX << 5)) / (int32)i;
                g_playerPlaneWorldNorth -= (g_playerPlaneWorldNorth - ((int32)(0x8000 - targetObjectTable[landingBaseIndex].mapY) << 5)) / (int32)i;
            }
        }
    } else {
        g_landingDoneFlag = 0;
        g_inLandingCorridor = 0;
    }

skip_autopilot:
    /* Hitting the ground away from a runway. */
    if (g_inLandingCorridor == 0) {
        if (g_playerViewAlt == 0) {
            if ((gameVars->flightRealism != 0 || gunDamageTally > 4 || g_fuelRemaining == 0) &&
                g_ejectSequence == 0 && g_flightKnots > 50) {
                LogInfo(("DEATH: altitude-zero crash, tick=%d var547=%d 3AA5A=%d", frameTick, g_playerViewAlt, g_flightKnots));
                makeSound(SOUND_BIG_EXPLOSION, 2);
                setDrawColor(COLOR_BLACK);
                fillRectBoth(0, 0, 319, 199);
                waitFrameSync(120);
                finalizeMission(1);
            }
        } else {
            g_landingTimer = 1;
        }
    }

    /* Flying into an object. */
    if (previousPositionShown != 0 && (g_cameraViewKind & VIEWF_EXTERNAL) == 0) {
        LogInfo(("DEATH-path collision: previousPositionShown=%d flightRealism=%d var548=%d tick=%d", previousPositionShown, gameVars->flightRealism, g_altitude, frameTick));
        if (gameVars->flightRealism != 0 && g_altitude != 0) {
            makeSound(SOUND_BIG_EXPLOSION, 2);
            gfx_waitRetrace();
            waitFrameSync(120);
            finalizeMission(2);
        } else {
            g_altitude += 500;
            g_autopilotAltitude = 0;
        }
    }

    g_deckLandingAngle = (targetObjectTable[landingBaseIndex].flags & TARGETF_CARRIER && g_friendlyBaseDistance < 0x500) ? (((g_takeoffNorthDir << 8) / g_frameRateScaling) + g_deckLandingAngle) & 0xfff : 0;

    frameTick++;
    if (frameTick % g_frameRateScaling == 0) {
        missionFrameTick++;
        if ((missionFrameTick & 0x1f) == 0) {
            appendMapEvent(9, 0);
        }
        if (missionFrameTick == 1) {
            playVoiceCue(0);
            updateEngineSound();
        }
        if (g_autopilotEngaged != 0 && (missionFrameTick & 3) == 0) {
            generateRandomRadioMessage();
        }
    }

    if (++g_frameRateAccum >= g_frameRateScaling * 4) {
        g_ticksPerFrame = g_frameTimingAccum / g_frameRateScaling;
        g_frameTimingAccum -= (g_frameSyncWait * 2 - 1) * g_frameRateScaling * 2;
        if (g_frameTimingAccum < 4) {
            g_frameTimingAccum = 4;
        }
        val = clampRange(((g_frameRateScaling * 0x3c0) / (g_frameTimingAccum * g_timeAccelMode)), 1, 0xff);
        g_frameRateAccum = g_frameTimingAccum = 0;
        if (abs(g_frameRateScaling * 4 - val) > 3) {
            g_frameRateScaling = (int16)(val + 2) >> 2;
            recalcTimeScale();
        }
        /* Set while a site or an aircraft is about to fire. */
        enemyWarningState = 0;
        for (i = 3; i < threatObjCount; i++) {
            if (targetObjectTable[i].alertLevel > 0xc0 &&
                (targetObjectTable[i].flags & TARGETF_DESTROYED) == 0) {
                enemyWarningState++;
                break;
            }
        }
        for (i = 0; i < mapPlanesNumber; i++) {
            if (mapPlaneList[i].damage > 0xc0 &&
                (mapPlaneList[i].flags.b[0] & AIRCRAFTF_PRESENT) != 0) {
                enemyWarningState++;
                break;
            }
        }
    }
    dispatchKeyScancode();
}

// ==== seg000:0x14e8 ====
void dispatchKeyScancode(void) {
    int16 unused0, unused1, unused2, unused3, unused4, unused5, unused6, unused7;
#ifdef DEBUG
    if (lastKeyPress != 0)
        LogInfo(("KEY scancode=%04x  dot joyAxes[0/1]=%d/%d  ISR raw axes=%d/%d",
                 (uint16)lastKeyPress, (int16)joyAxes[0], (int16)joyAxes[1], (int16)g_joyRawX, (int16)g_joyRawY));
#endif
    keyDispatch(lastKeyPress);
}

// ==== seg000:0x14fc ====
void countermeasures(int16 eventType) {
    const char *name;
    int16 decoyIdx, i;
    decoyIdx = -1;
    if ((g_decoyCount[eventType])-- <= 0) {
        g_decoyCount[eventType] = 0;
        hudMessage("Stores exhausted");
    } else {
        for (i = 1; i < 4; i++) {
            if (mapEvents[i].ttl == 0)
                decoyIdx = i;
        }
        if (decoyIdx != -1) {
            mapEvents[decoyIdx].mapX = playerPlaneTacmapX;
            mapEvents[decoyIdx].mapY = playerMapYNow;
            mapEvents[decoyIdx].type = eventType;
            mapEvents[decoyIdx].ttl =
                -(g_difficulty * 3 - 15) * g_frameRateScaling;
            switch (eventType) {
            case DECOY_FLARE:
                name = "Flare";
                break;
            case DECOY_CHAFF:
                name = "Chaff";
                break;
            }
            strcpy(stringBuffer, name);
            strcat(stringBuffer, " released");
            hudMessage(stringBuffer);
            strcpy(stringBuffer, name);
            strcat(stringBuffer, ":");
            strcat(stringBuffer, itoa(g_decoyCount[eventType], g_numericTextScratch, 10));
            setTimedMessage(stringBuffer);
        }
        makeSound(SOUND_DECOY, 2);
    }
}

// ==== seg000:0x1636 ====
void tickMessageTimers(void) {
    int16 i;
    for (i = 0; i < 4; i++) {
        if (mapEvents[i].ttl != 0) {
            (mapEvents[i].ttl)--;
            if (mapEvents[i].ttl == 0) {
                mapEvents[i].type = 0;
            }
        }
    }
}

void updateBulletsAndFire(void) {
    int16 k, triggerPressed;
    register int16 off;
    int16 bulletIdx, shotVelocity, unused;

    (void)unused;

    for (k = 0; k < bulletEntryCount + 4; k++) {
        off = k * 12;
        if (*((int16 *)((char *)&tracerTrailList[0].posX + off)) != 0) {
            *((int16 *)((char *)&tracerTrailList[0].posX + off)) += *((int16 *)((char *)&tracerTrailList[0].velX + off));
            *((int16 *)((char *)&tracerTrailList[0].posY + off)) += *((int16 *)((char *)&tracerTrailList[0].velY + off));
            *((int16 *)((char *)&tracerTrailList[0].alt + off)) += *((int16 *)((char *)&tracerTrailList[0].velZ + off));
        }
    }
    if (!(frameTick & 1)) {
        return;
    }
    bulletIdx = (frameTick >> 1) % bulletEntryCount;
    triggerPressed = readAxisInput(0);
    if (!triggerPressed) goto no_fire;
    if (g_gunAmmo <= 0) goto no_fire;
    if (g_ejectSequence != 0) goto no_fire;
    g_gunAmmo = clampRange(g_gunAmmo - 40 / g_frameRateScaling, 0, 1000);
    makeSound(SOUND_GUN, 2);
    shotVelocity = 186 / g_frameRateScaling;
    *((int16 *)((char *)&tracerTrailList[0].velZ + bulletIdx * 12)) = sinMul(g_ourPitch, shotVelocity) << 5;
    shotVelocity = cosMul(g_ourPitch, shotVelocity);
    *((int16 *)((char *)&tracerTrailList[0].velX + bulletIdx * 12)) = sinMul(g_ourHead, shotVelocity);
    *((int16 *)((char *)&tracerTrailList[0].velY + bulletIdx * 12)) = -cosMul(g_ourHead, shotVelocity);
    off = bulletIdx * 12;
    *((int16 *)((char *)&tracerTrailList[0].posX + off)) = *((int16 *)((char *)&tracerTrailList[0].velX + off)) + playerPlaneTacmapX;
    *((int16 *)((char *)&tracerTrailList[0].posY + off)) = *((int16 *)((char *)&tracerTrailList[0].velY + off)) + playerMapYNow;
    *((int16 *)((char *)&tracerTrailList[0].alt + off)) = *((int16 *)((char *)&tracerTrailList[0].velZ + off)) + g_playerViewAlt - 2;
    shotFiredFlag = 1;
    goto done_fire;
no_fire:
    *((int16 *)((char *)&tracerTrailList[0].posX + bulletIdx * 12)) = 0;
    shotFiredFlag = 0;
done_fire:
    if (triggerPressed) {
        strcpy(stringBuffer, "GUN:");
        strcat(stringBuffer, itoa(g_gunAmmo, g_numericTextScratch, 10));
        setTimedMessage(stringBuffer);
    }
}

// ==== seg000:0x1841 ====
void updateTracerParticles() {
    int16 particleIdx, i;
    if (g_smokeSourceIdx != -1) {
        for (i = 0; i < 8; i++) {
            g_particles[i].alt += 10;
            g_particles[i].posY += g_particles[i].alt >> 9;
            *(((char *)&g_particles[i].spin) + 1) += 6;
        }
        if (!((char)frameTick & 0x0f)) {
            particleIdx = (frameTick >> 4) & 7;
            g_particles[particleIdx].posX = targetObjectTable[g_smokeSourceIdx].mapX;
            g_particles[particleIdx].posY = targetObjectTable[g_smokeSourceIdx].mapY;
            g_particles[particleIdx].alt = 0x80;
            g_particles[particleIdx].spin = randomRange(0x100) << 8;
            g_smokeParticleSlot = particleIdx;
        }
    }
}

// ==== seg000:0x18d5 ====
void applyGravityFall() {
    if (shotDownPosAlt > 0) {
        if (g_currentWreckFallVel > -16) {
            g_currentWreckFallVel -= 12;
        }
        shotDownPosAlt += g_currentWreckFallVel;
    }
}

// ==== seg000:0x18f6 ====
void initFrameRandom(void) {
    char unusedB[6];
    int16 seedSum;

    (void)unusedB;

    seedRng();
    clearStatusPanel();
    frameTick = randomRange(0x1000) & 0x7ff8;
    seedSum = targetData[0].seedNoise + targetData[1].seedNoise;
    g_nightMode = (gameVars->theater == THEATER_DESERT_STORM ? 5 : 9) < randomRange(0x10);
    if (g_nightMode && g_dacSupported) {
        setupDac();
    }
    unusedFrameSeed = (seedSum & 0xF) << 8;
    missionFrameTick = 0;
}

// ==== seg000:0x1971 ====
void resetSimObjectLocks() {
    int16 i;
    for (i = 0; i < mapPlanesNumber; i++) {
        mapPlaneList[i].terrainColor = -1;
    }
    g_trackedEnemyIdx = -1;
}

// ==== seg000:0x19a3 ====
void initWeaponLoadout() {
    int16 i;

    i = gunDamageTally = g_bombDamageMask = 0;
    for (; i < 3; i++) {
        missleSpec[i].weaponIdx = commonInfo->weaponType[i];
        missleSpec[i].ammo = commonInfo->weaponCount[i];
    }
    g_gunAmmo = 1000;
    g_fuelRemaining = 10000;
    g_decoyCount[DECOY_CHAFF] = 18;
    g_decoyCount[DECOY_FLARE] = 12;
    drawWeaponAmmo();
    drawFuelGauge();
    UpdateThrottleState();
}

// ==== seg000:0x1a18 ====
void drawWeaponAmmo() {
    int16 x, i;

    if (g_hudVisible == 0) {
        return;
    }
    for (i = 0; i < 3; i++) {
        setDrawColor(COLOR_BLACK);
        x = g_tacmapIndicators[i];
        fillRectBoth(x - 1, 190, x + 2, 194);
        drawNumber(missleSpec[i].ammo, x, 190, COLOR_LIGHTRED);
    }
}

/* g_weaponMarkerBoxX: 3 weapon-indicator box X-coordinates, read as g_weaponMarkerBoxX[weaponIdx]. */
extern const int16 g_weaponMarkerBoxX[3] = {76, 40, 115};
int16 g_weaponMarkerSel = 0;

// ==== seg000:0x1a88 ====
void drawWeaponSelectMarker(int16 weaponIdx) {
    if (g_hudVisible == 0) return;
    g_pageFront[2] = 0;
    drawFullscreenLine(g_weaponMarkerBoxX[g_weaponMarkerSel], 196, g_weaponMarkerBoxX[g_weaponMarkerSel] + 6, 196);
    g_pageFront[2] = 7;
    drawFullscreenLine(g_weaponMarkerBoxX[g_weaponMarkerSel], 197, g_weaponMarkerBoxX[g_weaponMarkerSel] + 6, 197);
    g_pageFront[2] = 0x0c;
    drawFullscreenLine(g_weaponMarkerBoxX[weaponIdx], 196, g_weaponMarkerBoxX[weaponIdx] + 6, 196);
    g_pageFront[2] = 4;
    drawFullscreenLine(g_weaponMarkerBoxX[weaponIdx], 197, g_weaponMarkerBoxX[weaponIdx] + 6, 197);
    g_weaponMarkerSel = weaponIdx;
}

// ==== seg000:0x1b37 ====
void finalizeMission(int16 outcome) {
    LogInfo(("DEATH/END finalizeMission: outcome=%d, g_ejectSequence=%d, tick=%d", outcome, g_ejectSequence, frameTick));
    if (g_ejectSequence != 0 && outcome != 0) {
        return;
    }
    g_flightOverFlag[0] = 1;
    commonInfo->continueFlag = outcome;
    if (outcome == 0 && g_ejectSequence == 0) {
        commonInfo->setupDone = 3;
    }
    commonInfo->worldX = playerPlaneTacmapX;
    commonInfo->worldY = playerMapYNow;
    commonInfo->bombDamage = g_bombDamageMask;
    commonInfo->gunHits = gunDamageTally;
    commonInfo->weaponCount[0] = enemyThreatRating;
    commonInfo->weaponCount[1] = g_resupplyCount;
    appendMapEvent(8, 0);
}

// ==== seg000:0x1bc3 ====
void scheduleEventCheck(int16 eventObjIdx, uint16 priority) {
    if (priority > (uint16)g_directorMode) return;
    if (g_directorEventDeadline != -1) return;
    viewTargetObj = eventObjIdx;
    scheduleTimedEvent(VIEW_MISSILE, g_directorMode == 1 ? 3 : 4);
}

// ==== seg000:0x1bfd scheduleTimedEvent ====
void scheduleTimedEvent(ViewMode viewMode, int16 delay) {
    if (g_directorMode == 0) {
        return;
    }
    g_cameraViewKind = viewMode;
    g_directorEventDeadline = delay * g_frameRateScaling + frameTick;
}

// ==== seg000:0x1c21 ====
void generateRandomRadioMessage(void) {
    int16 idx;

    if (g_directorEventDeadline != -1) {
        return;
    }
    g_autopilotAltitude = 500;
    g_directorMode = 2;
    switch (randomRange(3)) {
    case 0:
        idx = randomRange(mapObjTotal - 3) + 3;
        viewTargetObj = idx + VIEWOBJ_TARGET;
        g_cameraViewKind = VIEW_MISSILE;
        placeString(idx);
        hudMessage(stringBuffer);
        break;
    case 1:
        do {
            idx = randomRange(mapPlanesNumber);
        } while (mapPlaneList[idx].speed == 0);
        viewTargetObj = idx + VIEWOBJ_AIRCRAFT;
        g_cameraViewKind = VIEW_MISSILE;
        strcpy(stringBuffer, aircraftTypes[mapPlaneList[idx].spec].name);
        strcat(stringBuffer, " on patrol");
        hudMessage(stringBuffer);
        break;
    case 2:
        g_cameraViewKind = VIEW_EXT_FOLLOW;
        hudMessage("F15 Strike Eagle");
        break;
    }
}

// ==== seg000:0x1d10 ====
void appendMapEvent(int16 eventType, int16 eventArg) {
    if (g_eventLogCount >= 255) {
        return;
    }
    g_missionTracks[g_eventLogCount].coord = missionFrameTick;
    g_missionTracks[g_eventLogCount].screenX = (uint16)playerPlaneTacmapX >> 7;
    g_missionTracks[g_eventLogCount].screenY = (uint16)playerMapYNow >> 7;
    g_missionTracks[g_eventLogCount].type = eventType;
    g_missionTracks[g_eventLogCount].arg = eventArg;
    g_eventLogCount++;
    g_missionTracks[g_eventLogCount].type = 0;
}

// ==== seg000:0x1d6e placeString ====
void placeString(int16 waypointIdx) {
    strcpy(stringBuffer, placeNames[(targetObjectTable[waypointIdx].nameIndex) & 0x7f]);
    if (strlen(placeNames[targetObjectTable[waypointIdx].placeIndex])) {
        if (strlen(placeNames[(targetObjectTable[waypointIdx].nameIndex) & 0x7f])) {
            strcat(stringBuffer, " at ");
        }
        strcat(stringBuffer, placeNames[targetObjectTable[waypointIdx].placeIndex]);
    }
    if ((int16)strlen(stringBuffer) > 25) {
        stringBuffer[24] = '.';
        stringBuffer[25] = 0;
    }
}

// ==== seg000:0x1e0e ====
void initMissionStrings() {
    int16 nameIdx, i;
    setCommWorldbufPtr();
    commWorldFarToNear = 1;
    moveStuff();
    placeNames[0] = worldStrBuf;
    nameIdx = 1;
    for (i = 0; i < 750; ++i) {
        if (worldStrBuf[i] == 0 && nameIdx < 100) {
            placeNames[nameIdx++] = &worldStrBuf[i + 1];
        }
    }
    if (gameVars->difficulty != DIFFICULTY_ROOKIE) { // 1e6c
        g_playerWorldX = ((int32)(targetObjectTable[targetData[0].viewIndex].mapX) << 5) + 2;
        g_playerPlaneWorldNorth = (0x8000 - (int32)(targetObjectTable[targetData[0].viewIndex].mapY)) << 5;
    } else {
        g_playerWorldX = ((int32)waypoints[0].mapX << 5) + 2;
        g_playerPlaneWorldNorth = (0x8000 - (int32)waypoints[0].mapY) << 5;
    }
    playerPlaneTacmapX = (g_playerWorldX + 0x10) >> 5;
    playerMapYNow = 0x8000 - ((g_playerPlaneWorldNorth + 0x10) >> 5);
}

// ==== seg000:0x1f3e ====
void findWaypointFeatures() {
    int16 nameIdx, slot;

    nameIdx = size3d3;
    for (slot = 0; slot < 2; slot++) {
        if (targetData[slot].flags >> 8 != 0) {
            placedTileResult = findNearestTileObject(
                (uint32)(uint16)targetObjectTable[targetData[slot].targetIndex].mapX << 5,
                (0x8000L - (uint32)(uint16)targetObjectTable[targetData[slot].targetIndex].mapY) << 5);
            if (placedTileResult != 0) {
                unitSideTable[nameIdx] = unitSideTable[placedTileResult->id];
                strcpy(placeNames[nameIdx], placeNames[placedTileResult->id]);
                placeNames[nameIdx + 1] = placeNames[nameIdx] + strlen(placeNames[nameIdx]) + 1;
                addTileEntry(placedTileResult, shapeDataOffset(nameIdx + 0x100), nameIdx + 0x100);
            }
            targetObjectTable[targetData[slot].targetIndex].nameIndex = nameIdx + 0x100;
            nameIdx++;
        }
    }
    g_render3DTiles = 0;
}

// ==== seg000:0x2049 ====
void moveDataFar() {
    int16 unused1, unused2;
    setCommWorldbufPtr();
    commWorldFarToNear = 0;
    moveStuff();
    moveNearFar(g_missionTracks, sizeof(g_missionTracks));
}

// ==== seg000:0x206d ====
void moveStuff() {
    moveNearFar(groundObjectShape, 1);
    moveNearFar(waterHitName, 1);
    moveNearFar(&mapObjTotal, 2);
    moveNearFar(&threatObjCount, 2);
    moveNearFar(&firstBaseIndex, 2);
    moveNearFar(targetObjectTable, mapObjTotal * (int16)sizeof(struct MapTarget));
    moveNearFar(&mapPlanesNumber, 2);
    moveNearFar(mapPlaneList, mapPlanesNumber * (int16)sizeof(struct SimObject));
    moveNearFar(unitSideTable, sizeof(unitSideTable));
    moveNearFar(worldUnitFlags, sizeof(worldUnitFlags));
    moveNearFar(worldStrBuf, sizeof(worldStrBuf));
    moveNearFar(mapCellSides, sizeof(mapCellSides));
    moveNearFar(&routeDistOffset, 2);
    moveNearFar(&g_padlockAircraft, 2);
    moveNearFar(waypoints, sizeof(waypoints));
    moveNearFar(targetData, sizeof(targetData));
}

// ==== seg000:0x215c ====
void moveNearFar(void *nearPtr, int16 count) {
    void FAR *farPtr = nearPtr;
    if (commWorldFarToNear != 0) {
        movedata(FP_SEG(farPointer), FP_OFF(farPointer), FP_SEG(farPtr), FP_OFF(farPtr), count);
    } else {
        movedata(FP_SEG(farPtr), FP_OFF(farPtr), FP_SEG(farPointer), FP_OFF(farPointer), count);
    }
    farPointer += count;
}

// ==== seg000:0x21a9 ====
int16 setCommWorldbufPtr() {
    farPointer = (uint8 FAR *)&commonInfo->worldBuf;
    return 0;
}
