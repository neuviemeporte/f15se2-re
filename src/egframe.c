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
#include "egdraw.h"
#include "egtacmap.h"
#include "egthreat.h"
#include "egtypes.h"
#include "egscope.h"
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

/* How many events missionTrackRecords holds */
static int16 eventCount;
static uint8 FAR *worldBuf; /* where to read or write next */

/* Private helpers for this translation unit. */
void handleLastKey();
void tickDecoyTimers();
void updateBulletsAndFire();
void updateSmoke();
void updateWreckFall();
void initMissionRandom();
void pickDemoView();
void installTargetPhotoModels();
void transferWorldState();
void transferWorldData(void *ptr, int16 size);
int16 openWorldBuf();

/* Where the mission starts, the primary and secondary targets (WAYPT_*), and the landing base */
struct Waypoint waypoints[4] = {0};
int16 waypointIndex = 0;
/* unusedWaypointTail: a standalone word just past waypointIndex; only ever
   zeroed, never read. */
int16 unusedWaypointTail = 0;

/* threatTypes[23]: threat/weapon lethality table indexed by threat type — name,
 * lethality (base lethality/range), dangerTier (damage tier), flags
 * (bit 0 read by egthreat.c). Used to score incoming-threat danger. */
const struct ThreatType threatTypes[23] = {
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
 * radarType is the threatTypes entry of its radar, -1 for friendly types; viewModelId is
 * the model when near and when far. */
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

/* weaponSpecs[39]: threat/weapon spec table — name, lockRange (radar/detect range),
 * maxSpeed (projectile speed term), weaponClass (WCLASS_*), turnRate, modelId
 * (category). Indexed by threat/weapon id. */
struct WeaponSpec weaponSpecs[39] = {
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
int16 playerDamageMask = 4;
int16 fuelRemaining = 5000;

/* Countermeasure ammo counters, indexed by DECOY_*. decoyCount[0] is unused. */
int16 decoyCount[4] = {0, 12, 18, 3};

/* weaponSlots[4]: per-loadout-slot {weaponIdx, ammo}; populated at mission start
 * from commonInfo, indexed by weaponSlotIndex. */
struct WeaponSlot weaponSlots[4] = {{0, 4}, {1, 4}, {5, 6}, {0, 0}};
int16 weaponSlotIndex = 0;
int16 gunAmmo = 650;
int16 autopilotAltitude = 0;
int16 difficulty = 1;
int16 difficultyTier = 1;
int16 nightMode = 0;
int16 inputDisabled = 0;
int16 unusedSetting = 1;
int16 cockpitVisible = 1;
int16 framesPerSecond = 4;

/* playerWeapons[20]: player weapon catalogue — shortName (designation; egame never
 * reads it — hit reports take their short name from weaponSpecs[].name), longName (the
 * name shown in all playerWeapons[] weapon messages), specIndex (signed weaponSpecs[] index,
 * -1/-2 = non-threat stores), quantity. */
struct PlayerWeapon playerWeapons[20] = {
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
/* targetCompatTable: weapon/target compatibility matrix, 20 weapons x 13 target
   categories, read as targetCompatTable[weaponIdx*13 + (unitSideTable[..] & 0xf)] by
   weaponEffectOnTarget (egdraw.c). Rows w0/w1 (Sidewinder/AMRAAM) and
   w16/w17/w19 are all zero; type-1 weapons do not use it. */
extern const int8 targetCompatTable[260] = {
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
/* decoys: 4 tactical-map marker slots (flare/chaff/lock markers). A slot is
   free when ttl == 0; entries are aged down by tickDecoyTimers. */
struct Decoy decoys[4] = {0};

/* particles: 8-entry ring of short-lived world effect markers (smoke trails,
 * weapon-hit sparks, flight markers); see struct Particle (8-byte record). */
struct Particle particles[8] = {0};
int16 smokeParticleSlot = 0;

/* What an enemy aircraft does, by [skill tier][sector the player is in][where its nose points]. */
extern const int16 maneuverTable[3][8][8] = {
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

/* projectiles: in-flight projectile/missile table (player rounds + threat
 * shots), 12 entries. oldSnapshotsRing: 16-entry camera/view replay snapshot ring. */
struct Projectile projectiles[12] = {0};
int16 threatScopeRange = 4;
int16 unusedTrackedEnemyIdx = -1;
int16 frameTick = 0;
int16 demoMode = 0;
int16 gearAutoRaiseArmed = 1;
int16 destroyedCueDeadline = 0;
int16 alertTimer = 0;
int16 airTargetLock = -1;
int16 groundTargetLock = -1;
int16 smokeSourceIdx = -1;
int16 scopeSweepTimer = 1;
int16 radarPingColor = 0;
int16 escortAircraftSlot = -1;
int16 externalCamDist = 4;
int16 prevLandingBaseIndex = -1;
int16 inLandingCorridor = 1;
int16 render3DTiles = 1;
int16 landingDoneFlag = 1;
uint16 frameRateAccum = 0;
/* timeAccelMode: time-compression toggle (ALT+A). 1 = real time,
   2 = accelerated (halves framesPerSecond so mission time advances
   twice as fast; the tac map shows "ACCEL"). */
uint16 timeAccelMode = 1;
int16 directorEventDeadline = -1;
int16 directorMode = 0;
int16 resupplyCount = 1;
int16 autoLandingActive = 0;
int16 landingTimer = 0;

// ==== seg000:0x0720 ====
void updateMission(void) {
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

    jetCoarsePosX = (int16)((playerJetFinePosX + 0x10L) >> 5);
    jetCoarsePosY = 0x8000 - (int16)((playerJetFinePosY + 0x10L) >> 5);

    if (gameStartup == 1) {
        ownAircraftFlags = 0;
        if (gameVars->difficulty == DIFFICULTY_DEMO) {
            gameVars->difficulty = DIFFICULTY_VETERAN;
            demoMode = 1;
            ownAircraftFlags |= PLAYERF_TRAINING;
            commonInfo->trainingFlag |= 1;
        }
        i = (uint8)commonInfo->sndOvlName[0];
        if (i == 0x69 || i == 0x49) {
            buttonKeys[2] = 1;
        }
        installTargetPhotoModels();
        alertTimer = 0;
        scopeSweepTimer = 1;
        airTargetLock = groundTargetLock = -1;
        fireCooldown = playerDamageMask = weaponSlotIndex = autopilotAltitude = waypointIndex = unusedWaypointTail = 0;
        landingBaseIndex = unusedEventFrameA = unusedEventFramesBeforeB = unusedEventsFlagOldestFrame = halfScaleRender = 0;
        aimPointX = aimPointY = aimPointZ = 0;
        prevLandingBaseIndex = smokeSourceIdx = -1;
        fuelRemaining = 10000;
        gunDamageTally = 0;
        waypointIndex = 1;
        curCombatMode = WEAPONTYPE_AIR_TO_AIR;
        drawWeaponSelectMarker(0);
        frameTimingAccum = 12;
        framesPerSecond = 4;
        recalcTimeScale();
        mapZoomLevel = 1;
        radarScopeRange = 1;
        tmp = startYDirection = (gameVars->theater == THEATER_DESERT_STORM) ? 1 : (gameVars->theater & 1) ? 1
                                                                                                            : -1;

        if (((targetObjectTable[targetData[0].viewIndex].flags) & TARGETF_CARRIER) != 0) {
            playerJetFinePosX -= (int32)(tmp * 0x80);
            ownAircraftFlags |= PLAYERF_BRAKES;
        } else {
            playerJetFinePosY -= (int32)(1800 * startYDirection);
        }
        initMissionRandom();
        logMissionEvent(8, 0);
        initTacMapView();
        switchIndicatorColor(3, COLOR_LIGHTGREEN);
        setActivePanel(PANEL_TRACKCAM);
        groundTargetLock = airTargetLock = -1;
        difficultyTier = 2;
        difficulty = gameVars->difficulty;
        gameVars->flightRealism = 1;
        graphicsDetails = commonInfo->setupDetail;
        setupLodDistances();
        commonInfo->landingType = 1;
        gunAmmo = 1000;
        /* Rookie and demo missions start in the air, the first one with aircraft ahead of the player. */
        if (difficulty == DIFFICULTY_ROOKIE || demoMode != 0) {
            startYDirection = ((uint16)(jetCoarsePosY - waypoints[1].mapY) < 0x8000u) ? 1 : -1;
            altitude = 2000;
            airspeed = 8100;
            throttle = 100;
            drawThrottleGauge();
            ownAircraftFlags |= PLAYERF_GEAR_UP;
            ownAircraftFlags &= ~PLAYERF_BRAKES;
            if (gameVars->totalScore == 0 && gameVars->theater != THEATER_DESERT_STORM) {
                for (i = 0; i < mapPlanesNumber - 4; i++) {
                    if ((i & 1) == 0) {
                        mapPlaneList[i].flags |= AIRCRAFTF_PRESENT;
                        mapPlaneList[i].alt = 2200;
                        mapPlaneList[i].speed = 300;
                        mapPlaneList[i].mapX = i * 12 + jetCoarsePosX - 36;
                        mapPlaneList[i].mapY = jetCoarsePosY - (i * 0x20 + 150) * startYDirection;
                        mapPlaneList[i].worldX = (int32)mapPlaneList[i].mapX * 32;
                        mapPlaneList[i].worldY = (int32)mapPlaneList[i].mapY * 32;
                        mapPlaneList[i].heading = ourHeading + 0x8000;
                    }
                }
            }
        }
        if (gameVars->theater != THEATER_DESERT_STORM) {
            mapPlaneList[1].flags |= AIRCRAFTF_PRESENT;
            mapPlaneList[1].alt = 2100;
            mapPlaneList[1].speed = 700;
            mapPlaneList[1].mapX = jetCoarsePosX;
            mapPlaneList[1].mapY = 80 * startYDirection + jetCoarsePosY;
            mapPlaneList[1].worldX = (int32)mapPlaneList[1].mapX * 32;
            mapPlaneList[1].worldY = (int32)mapPlaneList[1].mapY * 32;
            mapPlaneList[1].heading = ourHeading;
        }
        startYDirection = tmp;
        resupplyAircraft();
        gameStartup = 2;
        gfx_flipPage();
        enemyThreatRating = computeThreatScore();
    }

    val = clampRange(jetCoarsePosX, 0x100, 0x7e00);
    if (val != jetCoarsePosX) {
        jetCoarsePosX = val;
        playerJetFinePosX = (int32)val << 5;
    }
    val = clampRange(jetCoarsePosY, 0x200, 0x7d00);
    if (val != jetCoarsePosY) {
        jetCoarsePosY = val;
        playerJetFinePosY = (int32)(0x8000 - jetCoarsePosY) << 5;
    }

    *MAKEFAR(char, SEG_LOWMEM, OFF_BDA_KEYFLAGS) &= 0xf;
    updateThreatSites();
    updateAircraft();
    updateProjectiles();
    tickDecoyTimers();
    updateBulletsAndFire();
    updateSmoke();
    updateWreckFall();

    if (objectToScreen(jetCoarsePosX, jetCoarsePosY, (int16 *)&val, (int16 *)&screenY) != 0) {
        currentBufPage = 1 - gfx_getDisplayPage();
        gfx_copyRect(2, val - 3, screenY - 3, currentBufPage, val - 3, screenY - 3, 6, 6);
        blitSprite(val - 1, screenY - 1, ((ourHeading + 0x1000) >> 0xd & 7) * 4 + 164, 4, 4, 4, 0);
        currentBufPage = 1 - currentBufPage;
        if (((int16)val < 32 || (int16)val > 88 || (int16)screenY < 118 || (int16)screenY > 162) && mapZoomLevel > 2) {
            mapZoomLevel--;
            redrawTacMap(jetCoarsePosX, jetCoarsePosY);
        }
    } else {
        redrawTacMap(jetCoarsePosX, jetCoarsePosY);
    }

    unusedViewCopyXSnap = jetCoarsePosX;
    unusedOldYSnap = jetCoarsePosY;

    if (frameTick == directorEventDeadline) {
        if (demoMode == 0) {
            curViewNo = VIEW_COCKPIT;
        }
        directorEventDeadline = -1;
    }
    if (alertTimer != 0) {
        alertTimer--;
    }
    if (destroyedCueDeadline != 0 && frameTick == destroyedCueDeadline) {
        destroyedCueDeadline = 0;
        playVoiceCue(2);
    }

    if ((frameTick & 7) == 0) {
        /* The nearest friendly or neutral base becomes the landing waypoint. */
        prevLandingBaseIndex = landingBaseIndex;
        nearestBaseRangeFound = 0x7fff;
        for (i = 0; i < mapObjTotal; i++) {
            if ((targetObjectTable[i].flags & (TARGETF_AIRFIELD | TARGETF_CARRIER)) != 0 &&
                (targetObjectTable[i].flags & (TARGETF_NEUTRAL | TARGETF_FRIENDLY)) != 0 &&
                (targetObjectTable[i].flags & TARGETF_AIRSTRIP) == 0) {
                tmp = rangeApprox(jetCoarsePosX - targetObjectTable[i].mapX, jetCoarsePosY - targetObjectTable[i].mapY);
                if (tmp < nearestBaseRangeFound) {
                    nearestBaseRangeFound = tmp;
                    landingBaseIndex = i;
                }
            }
        }
        if (prevLandingBaseIndex != landingBaseIndex) {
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
        if (prevLandingBaseIndex != landingBaseIndex && (targetObjectTable[landingBaseIndex].flags & TARGETF_AIRSTRIP) == 0) {
            for (i = 1; i <= 2; i++) {
                mapPlaneList[mapPlanesNumber - i].flags &= ~AIRCRAFTF_PRESENT;
                mapPlaneList[mapPlanesNumber - i].spec = targetObjectTable[landingBaseIndex].flags & TARGETF_FRIENDLY ? 13 : 0;
                if (targetObjectTable[landingBaseIndex].flags & TARGETF_NEUTRAL) {
                    mapPlaneList[mapPlanesNumber - i].spec = 18;
                }
                mapPlaneList[mapPlanesNumber - i].objType = landingBaseIndex;
            }
            for (i = 3; i <= 4; i++) {
                unitNo = mapPlanesNumber - i;
                mapPlaneList[unitNo].flags |= AIRCRAFTF_PRESENT;
                mapPlaneList[unitNo].mapX = targetObjectTable[landingBaseIndex].mapX;
                mapPlaneList[unitNo].mapY = targetObjectTable[landingBaseIndex].mapY;
                if ((targetObjectTable[landingBaseIndex].flags & TARGETF_CARRIER) != 0) {
                    mapPlaneList[unitNo].mapX += startYDirection * 5;
                    mapPlaneList[unitNo].mapY += (i & 1) * startYDirection * 0x10;
                    mapPlaneList[unitNo].alt = 132;
                } else {
                    mapPlaneList[unitNo].mapX += 10;
                    mapPlaneList[unitNo].mapY += ((i + landingBaseIndex) & 3) * 0x10;
                    mapPlaneList[unitNo].alt = 4;
                }
                mapPlaneList[unitNo].worldX = (int32)mapPlaneList[unitNo].mapX << 5;
                mapPlaneList[unitNo].worldY = (int32)mapPlaneList[unitNo].mapY << 5;
                mapPlaneList[unitNo].heading = -randomRange(0x4000);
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
                if ((mapPlaneList[unitNo].flags & AIRCRAFTF_PRESENT) == 0) {
                    launchAircraft(unitNo, landingBaseIndex);
                    mapPlaneList[unitNo].flags = AIRCRAFTF_IN_USE | AIRCRAFTF_PRESENT | AIRCRAFTF_RETURNING | AIRCRAFTF_APPROACH;
                    mapPlaneList[unitNo].alt = 1000;
                    mapPlaneList[unitNo].speed = 250;
                    mapPlaneList[unitNo].worldY += startYDirection * 0x3000;
                }
            }
            unusedEventsFlagOldestFrame = unusedEventFramesBeforeB;
            unusedEventFramesBeforeB = unusedEventFrameA;
            unusedEventFrameA = 0;
        }
    }

    /* Find out if there is a runway or deck under the aircraft. */
    if (nearestBaseRangeFound < 0x200 || surfaceGroundHeight == scaledAltitude) {
        surfaceGroundHeight = 0;
        landingStripHalfSizeX = 0xa0;
        landingStripHalfSizeY = 0x800;
        if (targetObjectTable[landingBaseIndex].flags & TARGETF_AIRSTRIP) {
            landingStripHalfSizeY = 0x400;
        }
        if (targetObjectTable[landingBaseIndex].flags & TARGETF_CARRIER) {
            surfaceGroundHeight = 0x80;
            landingStripHalfSizeX = 0x100;
            landingStripHalfSizeY = 0x3c0;
            /* The arresting wires stop the aircraft. */
            if (scaledAltitude == 0x80 && currentSpeedKnots > 0x50) {
                if ((uint16)(jetCoarsePosY - targetObjectTable[landingBaseIndex].mapY) * startYDirection >= 0x10 && (uint16)(jetCoarsePosY - targetObjectTable[landingBaseIndex].mapY) * startYDirection <= 0x14) {
                    if (abs((int16)(ourHeading - ((1 - startYDirection) << 0xe))) < 0x2000) {
                        arrestingWireSnagged = 1;
                        makeSound(SOUND_DECOY, 2);
                    }
                }
            }
        }
        if (gameVars->flightRealism == 1) {
            landingStripHalfSizeX += 0x100;
            landingStripHalfSizeY += 0x200;
        }
        if (abs(jetCoarsePosX - targetObjectTable[landingBaseIndex].mapX) > (landingStripHalfSizeX >> 5) ||
            (abs(jetCoarsePosY - targetObjectTable[landingBaseIndex].mapY) > (landingStripHalfSizeY >> 5))) {
            surfaceGroundHeight = 0;
            inLandingCorridor = 0;
        } else {
            inLandingCorridor = 1;
            /* Stopped at a base: ends the mission if both targets are done, otherwise rearms. */
            if ((currentSpeedKnots <= 1) && ((frameTick & 7) == 0) && targetObjectTable[landingBaseIndex].flags & (TARGETF_NEUTRAL | TARGETF_FRIENDLY) && landingTimer != 0 && !(targetObjectTable[landingBaseIndex].flags & TARGETF_AIRSTRIP)) {
                gearAutoRaiseArmed = 1;
                landingDoneFlag = 1;
                if (landingTimer++ == 1) {
                    showTopMessage("Safe Landing");
                    autopilotAltitude = 0;
                    autoLandingActive = 0;
                    playVoiceCue(4);
                }
                if ((ownAircraftFlags & (PLAYERF_SECONDARY_DONE | PLAYERF_PRIMARY_DONE)) == (PLAYERF_SECONDARY_DONE | PLAYERF_PRIMARY_DONE)) {
                    if (landingTimer > framesPerSecond) {
                        finalizeMission(0);
                    }
                } else {
                    if (landingTimer == 2) {
                        resupplyCount++;
                        logMissionEvent(10, landingBaseIndex);
                    }
                    if (landingTimer > framesPerSecond) {
                        resupplyAircraft();
                        if (frameTick & 8) {
                            showTopMessage("Ready for takeoff");
                        } else {
                            showTopMessage("Weapons replenished");
                        }
                    }
                }
            }
        }
        /* Rookies are landed automatically once a target is done. */
        if ((landingDoneFlag == 0) && (difficulty == DIFFICULTY_ROOKIE) && ownAircraftFlags & (PLAYERF_SECONDARY_DONE | PLAYERF_PRIMARY_DONE)) {
            if (abs(jetCoarsePosX - targetObjectTable[landingBaseIndex].mapX) < 0x10 && abs(jetCoarsePosY - targetObjectTable[landingBaseIndex].mapY) < 0x10) {
                throttle = airspeed = altitude = 0;
                playerJetFinePosX = (int32)targetObjectTable[landingBaseIndex].mapX << 5;
                playerJetFinePosY = (int32)(0x8000 - targetObjectTable[landingBaseIndex].mapY) << 5;
            } else {
                showTopMessage("Automatic Landing Engaged");
                autoLandingActive = 1;
                i = framesPerSecond * 2;
                if (i > 14) {
                    i = 14;
                }
                airspeed = 5400;
                altitude -= (altitude - surfaceGroundHeight) / i;
                if (altitude < surfaceGroundHeight + 5) {
                    altitude = surfaceGroundHeight + 5;
                }
                playerJetFinePosX -= (playerJetFinePosX - ((int32)targetObjectTable[landingBaseIndex].mapX << 5)) / (int32)i;
                playerJetFinePosY -= (playerJetFinePosY - ((int32)(0x8000 - targetObjectTable[landingBaseIndex].mapY) << 5)) / (int32)i;
            }
        }
    } else {
        landingDoneFlag = 0;
        inLandingCorridor = 0;
    }

    /* Hitting the ground away from a runway. */
    if (inLandingCorridor == 0) {
        if (scaledAltitude == 0) {
            if ((gameVars->flightRealism != 0 || gunDamageTally > 4 || fuelRemaining == 0) &&
                ejected == 0 && currentSpeedKnots > 50) {
                LogInfo(("DEATH: altitude-zero crash, tick=%d var547=%d 3AA5A=%d", frameTick, scaledAltitude, currentSpeedKnots));
                makeSound(SOUND_BIG_EXPLOSION, 2);
                setDrawColor(COLOR_BLACK);
                fillRectBoth(0, 0, 319, 199);
                waitTimerTicks(120);
                finalizeMission(1);
            }
        } else {
            landingTimer = 1;
        }
    }

    /* Flying into an object. */
    if (viewInSolidFlag != 0 && (curViewNo & VIEWF_EXTERNAL) == 0) {
        LogInfo(("DEATH-path collision: viewInSolidFlag=%d flightRealism=%d var548=%d tick=%d", viewInSolidFlag, gameVars->flightRealism, altitude, frameTick));
        if (gameVars->flightRealism != 0 && altitude != 0) {
            makeSound(SOUND_BIG_EXPLOSION, 2);
            gfx_waitRetrace();
            waitTimerTicks(120);
            finalizeMission(2);
        } else {
            altitude += 500;
            autopilotAltitude = 0;
        }
    }

    deckCounter = (targetObjectTable[landingBaseIndex].flags & TARGETF_CARRIER && nearestBaseRangeFound < 0x500) ? (((startYDirection << 8) / framesPerSecond) + deckCounter) & 0xfff : 0;

    frameTick++;
    if (frameTick % framesPerSecond == 0) {
        missionFrameTick++;
        if ((missionFrameTick & 0x1f) == 0) {
            logMissionEvent(9, 0);
        }
        if (missionFrameTick == 1) {
            playVoiceCue(0);
            updateEngineSound();
        }
        if (demoMode != 0 && (missionFrameTick & 3) == 0) {
            pickDemoView();
        }
    }

    if (++frameRateAccum >= framesPerSecond * 4) {
        ticksOfFrame = frameTimingAccum / framesPerSecond;
        frameTimingAccum -= (frameSyncWait * 2 - 1) * framesPerSecond * 2;
        if (frameTimingAccum < 4) {
            frameTimingAccum = 4;
        }
        val = clampRange(((framesPerSecond * 0x3c0) / (frameTimingAccum * timeAccelMode)), 1, 0xff);
        frameRateAccum = frameTimingAccum = 0;
        if (abs(framesPerSecond * 4 - val) > 3) {
            framesPerSecond = (int16)(val + 2) >> 2;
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
            if (mapPlaneList[i].lockLevel > 0xc0 &&
                (mapPlaneList[i].flags & AIRCRAFTF_PRESENT) != 0) {
                enemyWarningState++;
                break;
            }
        }
    }
    handleLastKey();
}

// ==== seg000:0x14e8 ====
void handleLastKey(void) {
    int16 unused0, unused1, unused2, unused3, unused4, unused5, unused6, unused7;
#ifdef DEBUG
    if (lastKeyPress != 0)
        LogInfo(("KEY scancode=%04x  dot joyAxes[0/1]=%d/%d  ISR raw axes=%d/%d",
                 (uint16)lastKeyPress, (int16)joyAxes[0], (int16)joyAxes[1], (int16)joyRawX, (int16)joyRawY));
#endif
    handleControls(lastKeyPress);
}

// ==== seg000:0x14fc ====
void releaseDecoy(int16 decoyType) {
    const char *name;
    int16 decoyIdx, i;
    decoyIdx = -1;
    if ((decoyCount[decoyType])-- <= 0) {
        decoyCount[decoyType] = 0;
        showTopMessage("Stores exhausted");
    } else {
        for (i = 1; i < 4; i++) {
            if (decoys[i].ttl == 0)
                decoyIdx = i;
        }
        if (decoyIdx != -1) {
            decoys[decoyIdx].mapX = jetCoarsePosX;
            decoys[decoyIdx].mapY = jetCoarsePosY;
            decoys[decoyIdx].type = decoyType;
            decoys[decoyIdx].ttl =
                (15 - difficulty * 3) * framesPerSecond;
            switch (decoyType) {
            case DECOY_FLARE:
                name = "Flare";
                break;
            case DECOY_CHAFF:
                name = "Chaff";
                break;
            }
            strcpy(stringBuffer, name);
            strcat(stringBuffer, " released");
            showTopMessage(stringBuffer);
            strcpy(stringBuffer, name);
            strcat(stringBuffer, ":");
            strcat(stringBuffer, itoa(decoyCount[decoyType], intStringTmp, 10));
            showBottomMessage(stringBuffer);
        }
        makeSound(SOUND_DECOY, 2);
    }
}

// ==== seg000:0x1636 ====
void tickDecoyTimers(void) {
    int16 i;
    for (i = 0; i < 4; i++) {
        if (decoys[i].ttl != 0) {
            (decoys[i].ttl)--;
            if (decoys[i].ttl == 0) {
                decoys[i].type = 0;
            }
        }
    }
}

void updateBulletsAndFire(void) {
    int16 k, triggerPressed;
    int16 bulletIdx, shotVelocity, unused, unusedG;

    (void)unused;
    (void)unusedG;

    for (k = 0; k < bulletEntryCount + 4; k++) {
        if (tracerTrailList[k].mapX != 0) {
            tracerTrailList[k].mapX += tracerTrailList[k].velX;
            tracerTrailList[k].mapY += tracerTrailList[k].velY;
            tracerTrailList[k].alt += tracerTrailList[k].velZ;
        }
    }
    if (!(frameTick & 1)) {
        return;
    }
    bulletIdx = (frameTick >> 1) % bulletEntryCount;
    triggerPressed = readButton(0);
    if (triggerPressed && gunAmmo > 0 && ejected == 0) {
        gunAmmo = clampRange(gunAmmo - 40 / framesPerSecond, 0, 1000);
        makeSound(SOUND_GUN, 2);
        shotVelocity = 186 / framesPerSecond;
        tracerTrailList[bulletIdx].velZ = sinMul(ourPitch, shotVelocity) << 5;
        shotVelocity = cosMul(ourPitch, shotVelocity);
        tracerTrailList[bulletIdx].velX = sinMul(ourHeading, shotVelocity);
        tracerTrailList[bulletIdx].velY = -cosMul(ourHeading, shotVelocity);
        tracerTrailList[bulletIdx].mapX = tracerTrailList[bulletIdx].velX + jetCoarsePosX;
        tracerTrailList[bulletIdx].mapY = tracerTrailList[bulletIdx].velY + jetCoarsePosY;
        tracerTrailList[bulletIdx].alt = tracerTrailList[bulletIdx].velZ + scaledAltitude - 2;
        shotFiredFlag = 1;
    } else {
        tracerTrailList[bulletIdx].mapX = 0;
        shotFiredFlag = 0;
    }
    if (triggerPressed) {
        strcpy(stringBuffer, "GUN:");
        strcat(stringBuffer, itoa(gunAmmo, intStringTmp, 10));
        showBottomMessage(stringBuffer);
    }
}

// ==== seg000:0x1841 ====
void updateSmoke() {
    int16 particleIdx, i;
    if (smokeSourceIdx != -1) {
        for (i = 0; i < 8; i++) {
            particles[i].alt += 10;
            particles[i].mapY += particles[i].alt >> 9;
            particles[i].spin += 0x600;
        }
        if (!(frameTick & 0x0f)) {
            particleIdx = (frameTick >> 4) & 7;
            particles[particleIdx].mapX = targetObjectTable[smokeSourceIdx].mapX;
            particles[particleIdx].mapY = targetObjectTable[smokeSourceIdx].mapY;
            particles[particleIdx].alt = 0x80;
            particles[particleIdx].spin = randomRange(0x100) << 8;
            smokeParticleSlot = particleIdx;
        }
    }
}

// ==== seg000:0x18d5 ====
void updateWreckFall() {
    if (shotDownPlaneHeight > 0) {
        if (debrisClimbRate > -16) {
            debrisClimbRate -= 12;
        }
        shotDownPlaneHeight += debrisClimbRate;
    }
}

// ==== seg000:0x18f6 ====
void initMissionRandom(void) {
    char unusedB[6];
    int16 seedSum;

    (void)unusedB;

    seedRng();
    clearRadarPanel();
    frameTick = randomRange(0x1000) & 0x7ff8;
    seedSum = targetData[0].missionNum + targetData[1].missionNum;
    nightMode = (gameVars->theater == THEATER_DESERT_STORM ? 5 : 9) < randomRange(0x10);
    if (nightMode && dacSupported) {
        setupDac();
    }
    unusedFrameSeed = (seedSum & 0xF) << 8;
    missionFrameTick = 0;
}

// ==== seg000:0x1971 ====
void resetAircraftTerrainColors() {
    int16 i;
    for (i = 0; i < mapPlanesNumber; i++) {
        mapPlaneList[i].terrainColor = -1;
    }
    unusedTrackedEnemyIdx = -1;
}

// ==== seg000:0x19a3 ====
void resupplyAircraft() {
    int16 i;

    gunDamageTally = playerDamageMask = 0;
    for (i = 0; i < 3; i++) {
        weaponSlots[i].weaponIdx = commonInfo->weaponType[i];
        weaponSlots[i].ammo = commonInfo->weaponCount[i];
    }
    gunAmmo = 1000;
    fuelRemaining = 10000;
    decoyCount[DECOY_CHAFF] = 18;
    decoyCount[DECOY_FLARE] = 12;
    drawWeaponAmmo();
    drawFuelGauge();
    drawThrottleGauge();
}

// ==== seg000:0x1a18 ====
void drawWeaponAmmo() {
    int16 x, i;

    if (cockpitVisible == 0) {
        return;
    }
    for (i = 0; i < 3; i++) {
        setDrawColor(COLOR_BLACK);
        x = ammoCountX[i];
        fillRectBoth(x - 1, 190, x + 2, 194);
        drawNumber(weaponSlots[i].ammo, x, 190, COLOR_LIGHTRED);
    }
}

/* weaponMarkerBoxX: 3 weapon-indicator box X-coordinates, read as weaponMarkerBoxX[weaponIdx]. */
extern const int16 weaponMarkerBoxX[3] = {76, 40, 115};
int16 weaponMarkerSel = 0;

// ==== seg000:0x1a88 ====
void drawWeaponSelectMarker(int16 weaponIdx) {
    if (cockpitVisible == 0) return;
    pageFront[2] = 0;
    drawScreenLineBothPages(weaponMarkerBoxX[weaponMarkerSel], 196, weaponMarkerBoxX[weaponMarkerSel] + 6, 196);
    pageFront[2] = 7;
    drawScreenLineBothPages(weaponMarkerBoxX[weaponMarkerSel], 197, weaponMarkerBoxX[weaponMarkerSel] + 6, 197);
    pageFront[2] = 0x0c;
    drawScreenLineBothPages(weaponMarkerBoxX[weaponIdx], 196, weaponMarkerBoxX[weaponIdx] + 6, 196);
    pageFront[2] = 4;
    drawScreenLineBothPages(weaponMarkerBoxX[weaponIdx], 197, weaponMarkerBoxX[weaponIdx] + 6, 197);
    weaponMarkerSel = weaponIdx;
}

// ==== seg000:0x1b37 ====
void finalizeMission(int16 outcome) {
    LogInfo(("DEATH/END finalizeMission: outcome=%d, ejected=%d, tick=%d", outcome, ejected, frameTick));
    if (ejected != 0 && outcome != 0) {
        return;
    }
    missionDoneSignal[0] = 1;
    commonInfo->missionOutcome = outcome;
    if (outcome == 0 && ejected == 0) {
        commonInfo->landingType = 3;
    }
    commonInfo->mapX = jetCoarsePosX;
    commonInfo->mapY = jetCoarsePosY;
    commonInfo->bombDamage = playerDamageMask;
    commonInfo->gunHits = gunDamageTally;
    commonInfo->weaponCount[0] = enemyThreatRating;
    commonInfo->weaponCount[1] = resupplyCount;
    logMissionEvent(8, 0);
}

// ==== seg000:0x1bc3 ====
void directorViewObject(int16 viewObj, uint16 priority) {
    if (priority > directorMode) return;
    if (directorEventDeadline != -1) return;
    viewTargetObj = viewObj;
    setDirectorView(VIEW_MISSILE, directorMode == 1 ? 3 : 4);
}

// ==== seg000:0x1bfd setDirectorView ====
void setDirectorView(ViewMode viewMode, int16 delay) {
    if (directorMode == 0) {
        return;
    }
    curViewNo = viewMode;
    directorEventDeadline = delay * framesPerSecond + frameTick;
}

// ==== seg000:0x1c21 ====
void pickDemoView(void) {
    int16 idx;

    if (directorEventDeadline != -1) {
        return;
    }
    autopilotAltitude = 500;
    directorMode = 2;
    switch (randomRange(3)) {
    case 0:
        idx = randomRange(mapObjTotal - 3) + 3;
        viewTargetObj = idx + VIEWOBJ_TARGET;
        curViewNo = VIEW_MISSILE;
        buildTargetLabel(idx);
        showTopMessage(stringBuffer);
        break;
    case 1:
        do {
            idx = randomRange(mapPlanesNumber);
        } while (mapPlaneList[idx].speed == 0);
        viewTargetObj = idx + VIEWOBJ_AIRCRAFT;
        curViewNo = VIEW_MISSILE;
        strcpy(stringBuffer, aircraftTypes[mapPlaneList[idx].spec].name);
        strcat(stringBuffer, " on patrol");
        showTopMessage(stringBuffer);
        break;
    case 2:
        curViewNo = VIEW_EXT_FOLLOW;
        showTopMessage("F15 Strike Eagle");
        break;
    }
}

// ==== seg000:0x1d10 ====
void logMissionEvent(int16 eventType, int16 eventArg) {
    if (eventCount >= 255) {
        return;
    }
    missionTrackRecords[eventCount].tick = missionFrameTick;
    missionTrackRecords[eventCount].mapCellX = (uint16)jetCoarsePosX >> 7;
    missionTrackRecords[eventCount].mapCellY = (uint16)jetCoarsePosY >> 7;
    missionTrackRecords[eventCount].type = eventType;
    missionTrackRecords[eventCount].arg = eventArg;
    eventCount++;
    missionTrackRecords[eventCount].type = 0;
}

// ==== seg000:0x1d6e buildTargetLabel ====
void buildTargetLabel(int16 targetIdx) {
    strcpy(stringBuffer, placeNames[(targetObjectTable[targetIdx].nameIndex) & 0x7f]);
    if (strlen(placeNames[targetObjectTable[targetIdx].placeIndex])) {
        if (strlen(placeNames[(targetObjectTable[targetIdx].nameIndex) & 0x7f])) {
            strcat(stringBuffer, " at ");
        }
        strcat(stringBuffer, placeNames[targetObjectTable[targetIdx].placeIndex]);
    }
    if ((int16)strlen(stringBuffer) > 25) {
        stringBuffer[24] = '.';
        stringBuffer[25] = 0;
    }
}

// ==== seg000:0x1e0e ====
void loadMissionWorld() {
    int16 nameIdx, i;
    openWorldBuf();
    commWorldFarToNear = 1;
    transferWorldState();
    placeNames[0] = worldStrBuf;
    nameIdx = 1;
    for (i = 0; i < 750; ++i) {
        if (worldStrBuf[i] == 0 && nameIdx < 100) {
            placeNames[nameIdx++] = &worldStrBuf[i + 1];
        }
    }
    if (gameVars->difficulty != DIFFICULTY_ROOKIE) { // 1e6c
        playerJetFinePosX = ((int32)(targetObjectTable[targetData[0].viewIndex].mapX) << 5) + 2;
        playerJetFinePosY = (0x8000 - (int32)(targetObjectTable[targetData[0].viewIndex].mapY)) << 5;
    } else {
        playerJetFinePosX = ((int32)waypoints[0].mapX << 5) + 2;
        playerJetFinePosY = (0x8000 - (int32)waypoints[0].mapY) << 5;
    }
    jetCoarsePosX = (playerJetFinePosX + 0x10) >> 5;
    jetCoarsePosY = 0x8000 - ((playerJetFinePosY + 0x10) >> 5);
}

// ==== seg000:0x1f3e ====
void installTargetPhotoModels() {
    int16 nameIdx, slot;

    nameIdx = regionShapeCount;
    for (slot = 0; slot < 2; slot++) {
        if (targetData[slot].flags >> 8 != 0) {
            placedTileResult = findNearestTileObject(
                (uint32)targetObjectTable[targetData[slot].targetIndex].mapX << 5,
                (0x8000L - (uint32)targetObjectTable[targetData[slot].targetIndex].mapY) << 5);
            if (placedTileResult != 0) {
                unitSideTable[nameIdx] = unitSideTable[placedTileResult->id];
                strcpy(placeNames[nameIdx], placeNames[placedTileResult->id]);
                placeNames[nameIdx + 1] = placeNames[nameIdx] + strlen(placeNames[nameIdx]) + 1;
                replaceTileObject(placedTileResult, shapeDataOffset(nameIdx + 0x100), nameIdx + 0x100);
            }
            targetObjectTable[targetData[slot].targetIndex].nameIndex = nameIdx + 0x100;
            nameIdx++;
        }
    }
    render3DTiles = 0;
}

// ==== seg000:0x2049 ====
void saveMissionWorld() {
    int16 unused1, unused2;
    openWorldBuf();
    commWorldFarToNear = 0;
    transferWorldState();
    transferWorldData(missionTrackRecords, sizeof(missionTrackRecords));
}

// ==== seg000:0x206d ====
void transferWorldState() {
    transferWorldData(groundWreckageObjectShape, 1);
    transferWorldData(waterWreckShape, 1);
    transferWorldData(&mapObjTotal, 2);
    transferWorldData(&threatObjCount, 2);
    transferWorldData(&firstBaseIndex, 2);
    transferWorldData(targetObjectTable, mapObjTotal * (int16)sizeof(struct MapTarget));
    transferWorldData(&mapPlanesNumber, 2);
    transferWorldData(mapPlaneList, mapPlanesNumber * (int16)sizeof(struct SimObject));
    transferWorldData(unitSideTable, sizeof(unitSideTable));
    transferWorldData(worldUnitFlags, sizeof(worldUnitFlags));
    transferWorldData(worldStrBuf, sizeof(worldStrBuf));
    transferWorldData(mapCellSides, sizeof(mapCellSides));
    transferWorldData(&routeDistOffset, 2);
    transferWorldData(&escortAircraftSlot, 2);
    transferWorldData(waypoints, sizeof(waypoints));
    transferWorldData(targetData, sizeof(targetData));
}

// ==== seg000:0x215c ====
void transferWorldData(void *ptr, int16 size) {
    void FAR *farptr = ptr;
    if (commWorldFarToNear != 0) {
        movedata(FP_SEG(worldBuf), FP_OFF(worldBuf), FP_SEG(farptr), FP_OFF(farptr), size);
    } else {
        movedata(FP_SEG(farptr), FP_OFF(farptr), FP_SEG(worldBuf), FP_OFF(worldBuf), size);
    }
    worldBuf += size;
}

// ==== seg000:0x21a9 ====
int16 openWorldBuf() {
    worldBuf = (uint8 FAR *)&commonInfo->worldBuf;
    return 0;
}
