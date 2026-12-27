// seg000 debug code (/Zi) - split from egmain.c
#include "eg3dmap.h"
#include "eg3dview.h"
#include "egcode.h"
#include "egcombat.h"
#include "egflight.h"
#include "egdraw.h"
#include "egdata.h" /* what comes before it affects the order of variables with the same hash, see tools/link_hash.py */
#include "egframe.h"
#include "egkeys.h"
#include "egmath.h"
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
#include <conio.h> /* not needed, but without it the order of those variables changes */
#include <bios.h>
#include <stdlib.h>
#include <string.h>

/* The position of the player in the last frame, with unusedOldYSnap. Nothing reads it */
int16 unusedViewCopyXSnap;
/* Set at the start of a mission from the target slots, but nothing reads it */
int16 unusedFrameSeed;
int16 enemyThreatRating;
/* 1 to read from the shared world buffer, 0 to write to it. It is the worldBufLoaded of end */
int16 commWorldFarToNear;
/* Only written */
int16 deckCounter;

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

#define TABLES_EGAME
#include "shared/tables.h"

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
int16 radarPingColor = COLOR_BLACK;
/* Which of mapPlaneList the escorts keep formation with, always -1 (none) */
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

/* The Y of unusedViewCopyXSnap */
int16 unusedOldYSnap;
/* unusedEventFrameA in the two frames before */
int16 unusedEventFramesBeforeB;
int16 unusedEventsFlagOldestFrame;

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
        if (sig_was_ok && (uint16)s4 != COMM_MCB_VALUE_MAGIC1) {
            sig_was_ok = 0;
            LogError(("SIG CORRUPTED at frame %d: commonInfo-4(MCB)=%04x", frameTick, s4));
        }
    }
#endif

    jetCoarsePosX = (int16)((playerJetFinePosX + 0x10L) >> WORLD_COORD_SHIFT);
    jetCoarsePosY = MAP_SIZE - (int16)((playerJetFinePosY + 0x10L) >> WORLD_COORD_SHIFT);

    if (gameStartup == 1) {
        ownAircraftFlags = 0;
        if (gameVars->difficulty == DIFFICULTY_DEMO) {
            gameVars->difficulty = DIFFICULTY_VETERAN;
            demoMode = 1;
            ownAircraftFlags |= PLAYERF_TRAINING;
            commonInfo->trainingFlag |= 1;
        }
        i = (uint8)commonInfo->sndOvlName[0];
        if (i == 'i' || i == 'I') {
            soundReduction = 1;
        }
        installTargetPhotoModels();
        alertTimer = 0;
        scopeSweepTimer = 1;
        airTargetLock = groundTargetLock = -1;
        fireCooldown = playerDamageMask = weaponSlotIndex = autopilotAltitude = waypointIndex = unusedWaypointTail = 0;
        landingBaseIndex = unusedEventFrameA = unusedEventFramesBeforeB = unusedEventsFlagOldestFrame = halfScaleRender = 0;
        aimPointX = aimPointY = aimPointZ = 0;
        prevLandingBaseIndex = smokeSourceIdx = -1;
        fuelRemaining = FULL_FUEL;
        gunDamageTally = 0;
        waypointIndex = WAYPT_PRIMARY;
        curCombatMode = WEAPONTYPE_AIR_TO_AIR;
        drawWeaponSelectMarker(0);
        frameTimingAccum = 12;
        framesPerSecond = 4;
        recalcTimeScale();
        mapZoomLevel = 1;
        radarScopeRange = 1;
        tmp = startYDirection = (gameVars->theater == THEATER_DESERT_STORM) ? 1 : (gameVars->theater & 1) ? 1
                                                                                                            : -1;

        if (((targetObjectTable[targetData[0].baseIdx].flags) & TARGETF_CARRIER) != 0) {
            playerJetFinePosX -= (int32)(tmp * 0x80);
            ownAircraftFlags |= PLAYERF_BRAKES;
        } else {
            playerJetFinePosY -= (int32)(1800 * startYDirection);
        }
        initMissionRandom();
        logMissionEvent(EVENT_MISSION_START_END, 0);
        initTacMapView();
        switchIndicatorColor(LAMP_GEAR, COLOR_LIGHTGREEN);
        setActivePanel(PANEL_TRACKCAM);
        groundTargetLock = airTargetLock = -1;
        difficultyTier = 2;
        difficulty = gameVars->difficulty;
        gameVars->flightRealism = 1;
        graphicsDetails = commonInfo->setupDetail;
        setupLodDistances();
        commonInfo->landingType = LANDING_CRASHED;
        gunAmmo = FULL_GUN_AMMO;
        /* Rookie and demo missions start in the air, the first one with aircraft ahead of the player. */
        if (difficulty == DIFFICULTY_ROOKIE || demoMode != 0) {
            startYDirection = ((uint16)(jetCoarsePosY - waypoints[WAYPT_PRIMARY].mapY) < 0x8000u) ? 1 : -1;
            altitude = 2000;
            airspeed = 300 * AIRSPEED_PER_KNOT;
            throttle = 100;
            drawThrottleGauge();
            ownAircraftFlags |= PLAYERF_GEAR_UP;
            ownAircraftFlags &= ~PLAYERF_BRAKES;
            if (gameVars->totalScore == 0 && gameVars->theater != THEATER_DESERT_STORM) {
                for (i = 0; i < mapPlanesNumber - LANDING_BASE_AIRCRAFT; i++) {
                    if ((i & 1) == 0) {
                        mapPlaneList[i].flags |= AIRCRAFTF_PRESENT;
                        mapPlaneList[i].alt = 2200;
                        mapPlaneList[i].speed = 300;
                        mapPlaneList[i].mapX = i * 12 + jetCoarsePosX - 36;
                        mapPlaneList[i].mapY = jetCoarsePosY - (i * 0x20 + 150) * startYDirection;
                        mapPlaneList[i].worldX = (int32)mapPlaneList[i].mapX << WORLD_COORD_SHIFT;
                        mapPlaneList[i].worldY = (int32)mapPlaneList[i].mapY << WORLD_COORD_SHIFT;
                        mapPlaneList[i].heading = ourHeading + BEARING_SOUTH;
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
            mapPlaneList[1].worldX = (int32)mapPlaneList[1].mapX << WORLD_COORD_SHIFT;
            mapPlaneList[1].worldY = (int32)mapPlaneList[1].mapY << WORLD_COORD_SHIFT;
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
        playerJetFinePosX = (int32)val << WORLD_COORD_SHIFT;
    }
    val = clampRange(jetCoarsePosY, 0x200, 0x7d00);
    if (val != jetCoarsePosY) {
        jetCoarsePosY = val;
        playerJetFinePosY = (int32)(MAP_SIZE - jetCoarsePosY) << WORLD_COORD_SHIFT;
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
        playVoiceCue(VOICECUE_TARGET_DESTROYED);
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
            targetData[1].baseIdx = landingBaseIndex;
            waypoints[WAYPT_BASE].mapX = targetObjectTable[landingBaseIndex].mapX;
            waypoints[WAYPT_BASE].mapY = targetObjectTable[landingBaseIndex].mapY;
        }

        /* Magic signature check, only done when the plane is moving? */
        if ((char)frameTick == 0 && frameTick != 0) {
            if (*((int32 HUGE *)commonInfo - 1) != COMM_MCB_VALUE_MAGIC) {
                finalizeMission(OUTCOME_CRASHED);
                exitCode = 0;
            }
        }

        /* Populate a newly chosen landing base: two patrol slots and two parked aircraft. */
        if (prevLandingBaseIndex != landingBaseIndex && (targetObjectTable[landingBaseIndex].flags & TARGETF_AIRSTRIP) == 0) {
            for (i = 1; i <= 2; i++) {
                mapPlaneList[mapPlanesNumber - i].flags &= ~AIRCRAFTF_PRESENT;
                mapPlaneList[mapPlanesNumber - i].spec = targetObjectTable[landingBaseIndex].flags & TARGETF_FRIENDLY ? AIRCRAFTTYPE_F4E_FRIENDLY : AIRCRAFTTYPE_MIG23;
                if (targetObjectTable[landingBaseIndex].flags & TARGETF_NEUTRAL) {
                    mapPlaneList[mapPlanesNumber - i].spec = AIRCRAFTTYPE_767;
                }
                mapPlaneList[mapPlanesNumber - i].destIdx = landingBaseIndex;
            }
            for (i = 3; i <= 4; i++) {
                unitNo = mapPlanesNumber - i;
                mapPlaneList[unitNo].flags |= AIRCRAFTF_PRESENT;
                mapPlaneList[unitNo].mapX = targetObjectTable[landingBaseIndex].mapX;
                mapPlaneList[unitNo].mapY = targetObjectTable[landingBaseIndex].mapY;
                if ((targetObjectTable[landingBaseIndex].flags & TARGETF_CARRIER) != 0) {
                    mapPlaneList[unitNo].mapX += startYDirection * 5;
                    mapPlaneList[unitNo].mapY += (i & 1) * startYDirection * 0x10;
                    mapPlaneList[unitNo].alt = CARRIER_DECK_ALTITUDE + 4;
                } else {
                    mapPlaneList[unitNo].mapX += 10;
                    mapPlaneList[unitNo].mapY += ((i + landingBaseIndex) & 3) * 0x10;
                    mapPlaneList[unitNo].alt = 4;
                }
                mapPlaneList[unitNo].worldX = (int32)mapPlaneList[unitNo].mapX << WORLD_COORD_SHIFT;
                mapPlaneList[unitNo].worldY = (int32)mapPlaneList[unitNo].mapY << WORLD_COORD_SHIFT;
                mapPlaneList[unitNo].heading = -randomRange(0x4000);
                mapPlaneList[unitNo].spec = targetObjectTable[landingBaseIndex].flags & TARGETF_FRIENDLY ? AIRCRAFTTYPE_F18 : AIRCRAFTTYPE_MIG23_UNARMED;
                if (targetObjectTable[landingBaseIndex].flags & TARGETF_NEUTRAL) {
                    mapPlaneList[unitNo].spec = AIRCRAFTTYPE_AN72;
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
            surfaceGroundHeight = CARRIER_DECK_ALTITUDE;
            landingStripHalfSizeX = 0x100;
            landingStripHalfSizeY = 0x3c0;
            /* The arresting wires stop the aircraft. */
            if (scaledAltitude == CARRIER_DECK_ALTITUDE && currentSpeedKnots > 80) {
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
        if (abs(jetCoarsePosX - targetObjectTable[landingBaseIndex].mapX) > (landingStripHalfSizeX >> WORLD_COORD_SHIFT) ||
            (abs(jetCoarsePosY - targetObjectTable[landingBaseIndex].mapY) > (landingStripHalfSizeY >> WORLD_COORD_SHIFT))) {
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
                    playVoiceCue(VOICECUE_SAFE_LANDING);
                }
                if ((ownAircraftFlags & (PLAYERF_SECONDARY_DONE | PLAYERF_PRIMARY_DONE)) == (PLAYERF_SECONDARY_DONE | PLAYERF_PRIMARY_DONE)) {
                    if (landingTimer > framesPerSecond) {
                        finalizeMission(OUTCOME_SURVIVED);
                    }
                } else {
                    if (landingTimer == 2) {
                        resupplyCount++;
                        logMissionEvent(EVENT_RESUPPLIED, landingBaseIndex);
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
                playerJetFinePosX = (int32)targetObjectTable[landingBaseIndex].mapX << WORLD_COORD_SHIFT;
                playerJetFinePosY = (int32)(MAP_SIZE - targetObjectTable[landingBaseIndex].mapY) << WORLD_COORD_SHIFT;
            } else {
                showTopMessage("Automatic Landing Engaged");
                autoLandingActive = 1;
                i = framesPerSecond * 2;
                if (i > 14) {
                    i = 14;
                }
                airspeed = 200 * AIRSPEED_PER_KNOT;
                altitude -= (altitude - surfaceGroundHeight) / i;
                if (altitude < surfaceGroundHeight + 5) {
                    altitude = surfaceGroundHeight + 5;
                }
                playerJetFinePosX -= (playerJetFinePosX - ((int32)targetObjectTable[landingBaseIndex].mapX << WORLD_COORD_SHIFT)) / (int32)i;
                playerJetFinePosY -= (playerJetFinePosY - ((int32)(MAP_SIZE - targetObjectTable[landingBaseIndex].mapY) << WORLD_COORD_SHIFT)) / (int32)i;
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
                fillRectBoth(0, 0, SCREEN_MAXX, SCREEN_MAXY);
                waitTimerTicks(120);
                finalizeMission(OUTCOME_CRASHED);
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
            finalizeMission(OUTCOME_COLLISION);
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
            logMissionEvent(EVENT_TIMESTAMP, 0);
        }
        if (missionFrameTick == 1) {
            playVoiceCue(VOICECUE_MISSION_START);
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
        val = clampRange(((framesPerSecond * 960) / (frameTimingAccum * timeAccelMode)), 1, 0xff);
        frameRateAccum = frameTimingAccum = 0;
        if (abs(framesPerSecond * 4 - val) > 3) {
            framesPerSecond = (int16)(val + 2) >> 2;
            recalcTimeScale();
        }
        /* Set while a site or an aircraft is about to fire. */
        enemyWarningState = 0;
        for (i = FIRST_REAL_ITEM; i < threatObjCount; i++) {
            if (targetObjectTable[i].use.radar.alertLevel > ALERT_FIRE &&
                (targetObjectTable[i].flags & TARGETF_DESTROYED) == 0) {
                enemyWarningState++;
                break;
            }
        }
        for (i = 0; i < mapPlanesNumber; i++) {
            if (mapPlaneList[i].lockLevel > ALERT_FIRE &&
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
        gunAmmo = clampRange(gunAmmo - 40 / framesPerSecond, 0, FULL_GUN_AMMO);
        makeSound(SOUND_GUN, 2);
        shotVelocity = 186 / framesPerSecond;
        tracerTrailList[bulletIdx].velZ = sinMul(ourPitch, shotVelocity) << WORLD_COORD_SHIFT;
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
    gunAmmo = FULL_GUN_AMMO;
    fuelRemaining = FULL_FUEL;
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
const int16 weaponMarkerBoxX[3] = {76, 40, 115};
int16 weaponMarkerSel = 0;

// ==== seg000:0x1a88 ====
void drawWeaponSelectMarker(int16 weaponIdx) {
    if (cockpitVisible == 0) return;
    pageFront->color = COLOR_BLACK;
    drawScreenLineBothPages(weaponMarkerBoxX[weaponMarkerSel], 196, weaponMarkerBoxX[weaponMarkerSel] + 6, 196);
    pageFront->color = COLOR_LIGHTGRAY;
    drawScreenLineBothPages(weaponMarkerBoxX[weaponMarkerSel], 197, weaponMarkerBoxX[weaponMarkerSel] + 6, 197);
    pageFront->color = COLOR_LIGHTRED;
    drawScreenLineBothPages(weaponMarkerBoxX[weaponIdx], 196, weaponMarkerBoxX[weaponIdx] + 6, 196);
    pageFront->color = COLOR_RED;
    drawScreenLineBothPages(weaponMarkerBoxX[weaponIdx], 197, weaponMarkerBoxX[weaponIdx] + 6, 197);
    weaponMarkerSel = weaponIdx;
}

// ==== seg000:0x1b37 ====
void finalizeMission(int16 outcome) {
    LogInfo(("DEATH/END finalizeMission: outcome=%d, ejected=%d, tick=%d", outcome, ejected, frameTick));
    if (ejected != 0 && outcome != OUTCOME_SURVIVED) {
        return;
    }
    missionDoneSignal[0] = 1;
    commonInfo->missionOutcome = outcome;
    if (outcome == OUTCOME_SURVIVED && ejected == 0) {
        commonInfo->landingType = LANDING_SAFE;
    }
    commonInfo->mapX = jetCoarsePosX;
    commonInfo->mapY = jetCoarsePosY;
    commonInfo->bombDamage = playerDamageMask;
    commonInfo->gunHits = gunDamageTally;
    commonInfo->weaponCount[WEAPONCOUNT_THREAT_RATING] = enemyThreatRating;
    commonInfo->weaponCount[WEAPONCOUNT_LOADS] = resupplyCount;
    logMissionEvent(EVENT_MISSION_START_END, 0);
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
    strcpy(stringBuffer, placeNames[(targetObjectTable[targetIdx].objectIdx) & OBJECT_ID_MASK]);
    if (strlen(placeNames[targetObjectTable[targetIdx].placeIdx])) {
        if (strlen(placeNames[(targetObjectTable[targetIdx].objectIdx) & OBJECT_ID_MASK])) {
            strcat(stringBuffer, " at ");
        }
        strcat(stringBuffer, placeNames[targetObjectTable[targetIdx].placeIdx]);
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
    for (i = 0; i < WORLD_BUFSZ; ++i) {
        if (worldStrBuf[i] == 0 && nameIdx < PLACE_NAME_COUNT) {
            placeNames[nameIdx++] = &worldStrBuf[i + 1];
        }
    }
    if (gameVars->difficulty != DIFFICULTY_ROOKIE) { // 1e6c
        playerJetFinePosX = ((int32)(targetObjectTable[targetData[0].baseIdx].mapX) << WORLD_COORD_SHIFT) + 2;
        playerJetFinePosY = (MAP_SIZE - (int32)(targetObjectTable[targetData[0].baseIdx].mapY)) << WORLD_COORD_SHIFT;
    } else {
        playerJetFinePosX = ((int32)waypoints[WAYPT_START].mapX << WORLD_COORD_SHIFT) + 2;
        playerJetFinePosY = (MAP_SIZE - (int32)waypoints[WAYPT_START].mapY) << WORLD_COORD_SHIFT;
    }
    jetCoarsePosX = (playerJetFinePosX + 0x10) >> WORLD_COORD_SHIFT;
    jetCoarsePosY = MAP_SIZE - ((playerJetFinePosY + 0x10) >> WORLD_COORD_SHIFT);
}

// ==== seg000:0x1f3e ====
void installTargetPhotoModels() {
    int16 nameIdx, slot;

    nameIdx = regionShapeCount;
    for (slot = 0; slot < 2; slot++) {
        if (targetData[slot].missionCode >> 8 != 0) {
            placedTileResult = findNearestTileObject(
                (uint32)targetObjectTable[targetData[slot].targetIdx].mapX << WORLD_COORD_SHIFT,
                (MAP_SIZE - (uint32)targetObjectTable[targetData[slot].targetIdx].mapY) << WORLD_COORD_SHIFT);
            if (placedTileResult != 0) {
                unitSideTable[nameIdx] = unitSideTable[placedTileResult->id];
                strcpy(placeNames[nameIdx], placeNames[placedTileResult->id]);
                placeNames[nameIdx + 1] = placeNames[nameIdx] + strlen(placeNames[nameIdx]) + 1;
                replaceTileObject(placedTileResult, shapeDataOffset(nameIdx + SHAPEF_REGION), nameIdx + SHAPEF_REGION);
            }
            targetObjectTable[targetData[slot].targetIdx].objectIdx = nameIdx + SHAPEF_REGION;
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
    transferWorldData(mapPlaneList, mapPlanesNumber * (int16)sizeof(struct Aircraft));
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
