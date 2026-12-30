/* egcombat.c - missiles and bombs in flight, firing weapons, and damage to aircraft, targets and the player */
#include "eg3dmap.h"
#include "egcombat.h"
#include "egdata.h"
#include "egframe.h"
#include "egkeys.h"
#include "egmath.h"
#include "egdraw.h"
#include "egtacmap.h"
#include "egtarget.h"
#include "egthreat.h"
#include "egtypes.h"
#include "log.h"
#include "const.h"
#include "comm.h"

#include <dos.h>
#include <bios.h>
#include <stdlib.h>
#include <string.h>

uint16 lastProjectileHitTimeLeft;
int16 bombTargetIdx;
/* Only written */
int16 enemyAirTotal;
/* Only written */
int16 enemyGroundTargetTotals;

/* The range of the target the seeker checks, and its bearing from the missile */
static int16 acqRange;
static int16 seekerTargetBearing;
static int16 unusedCombatA;
static int16 unusedCombatB;
static int16 unusedCombatC;

/* Private helpers for this translation unit. */
int16 projectileCanTrack(int16 slot, int16 targetX, int16 targetY, int16 targetAlt, int16 weaponClass);
int16 markObjectiveDone(int16 objective);

void updateProjectiles(void) {
    int16 seekerLocked;
    uint16 bestDist, impactDist;
    char stackGapAfterNewBearing[6];
    int16 newBearing, locked, bestIdx, specIndex, turnBy;
    char stackGapAfterFlatRange[2];
    int16 flatRange, mode, scan;
    char stackGapAfterRocketNo[2];
    int16 rocketNo, bear;
    int16 siteX, siteY;
    int16 quarryPosX, groundNum, smokeNum, bestAlt, quarryPosY;
    int16 unusedPosX, unusedPosY; /* never used, most likely another position */

    (void)stackGapAfterNewBearing;
    (void)stackGapAfterFlatRange;
    (void)stackGapAfterRocketNo;
    (void)unusedPosX;
    (void)unusedPosY;

    switchIndicatorColor(LAMP_RADAR_MISSILE, COLOR_DARKGRAY);
    switchIndicatorColor(LAMP_HEAT_MISSILE, COLOR_DARKGRAY);
    if (decoys[0].ttl != 0) {
        quarryPosX = decoys[0].mapX;
        quarryPosY = decoys[0].mapY;
    } else {
        quarryPosX = jetCoarsePosX;
        quarryPosY = jetCoarsePosY;
    }

    for (rocketNo = 0; rocketNo < PROJECTILE_COUNT; rocketNo++) {
        if (projectiles[rocketNo].ttl != 0) {
            specIndex = projectiles[rocketNo].specIdx;
            locked = 0;
            newBearing = 0;
            mode = weaponSpecs[specIndex].weaponClass;
            DEBUG_CHECK();

            /* Enemy missiles home on the player, unless a flare or chaff draws them away or the launcher
               stops tracking. */
            if (rocketNo < PROJECTILE_ENEMY_COUNT) {
                // BUGFIX: the original leaves out the last argument, so whether the missile is plotted as
                // one pixel or as a 2x2 block depends on what happens to be on the stack.
#ifdef BUGFIX
                plotMapObject(projectiles[rocketNo].mapX, projectiles[rocketNo].mapY, projectiles[rocketNo].targetLock, 0);
#else
                plotMapObject(projectiles[rocketNo].mapX, projectiles[rocketNo].mapY, projectiles[rocketNo].targetLock);
#endif
                bestAlt = scaledAltitude;
                locked = projectileCanTrack(rocketNo, quarryPosX, quarryPosY, scaledAltitude, mode);
                bestDist = acqRange;
                newBearing = seekerTargetBearing;
                for (scan = 1; scan < 4; scan++) {
                    if ((decoys[scan].type == DECOY_FLARE && mode <= WCLASS_HEAT_REAR) ||
                        (decoys[scan].type == DECOY_CHAFF &&
                         (mode == WCLASS_RADAR_1 || mode == WCLASS_RADAR_2 ||
                          (mode == WCLASS_RADAR_3 &&
                           0x40 - difficulty * 12 >
                               abs(abs((int16)(newBearing - ourHeading) >> 8) - 0x40))))) {
                        seekerLocked = projectileCanTrack(rocketNo, decoys[scan].mapX,
                                                          decoys[scan].mapY, scaledAltitude, mode);
                        if (seekerLocked != 0) {
                            // BUGFIX: this stores the 1 of "can track", it should be seekerTargetBearing. The missile
                            // isn't steered with it as locked is 0, but the check for the next chaff above uses it.
                            newBearing = seekerLocked;
                            locked = 0;
                        }
                    }
                }

                if (bestDist > 0x200) {
                    if (projectiles[rocketNo].targetRef > FIRST_REAL_ITEM - 1 &&
                        !(targetObjectTable[projectiles[rocketNo].targetRef].flags & TARGETF_TRACKING))
                        locked = 0;
                    if (projectiles[rocketNo].targetRef <= 0 &&
                        !(mapPlaneList[-projectiles[rocketNo].targetRef].flags & AIRCRAFTF_TRACKING))
                        locked = 0;
                }
                if (projectiles[rocketNo].speed < (weaponSpecs[specIndex].maxSpeed >> 6) && (frameTick & 1))
                    projectiles[rocketNo].speed++;
            } else {
                bestDist = 0x7fff;
                /* The player's air-to-air missiles go for the nearest aircraft they can see. */
                if (mode == WCLASS_AIR_TO_AIR) {
                    for (scan = 0; scan < mapPlanesNumber; scan++) {
                        if ((mapPlaneList[scan].flags & AIRCRAFTF_PRESENT) &&
                            mapPlaneList[scan].speed != 0) {
                            seekerLocked = projectileCanTrack(rocketNo, mapPlaneList[scan].mapX,
                                                              mapPlaneList[scan].mapY,
                                                              mapPlaneList[scan].alt, mode);
                            if (acqRange < bestDist && seekerLocked != 0) {
                                newBearing = seekerTargetBearing;
                                bestDist = acqRange;
                                bestIdx = scan;
                                bestAlt = mapPlaneList[scan].alt;
                                locked = 1;
                                if (bestDist < 0x180) {
                                    mapPlaneList[scan].flags |= AIRCRAFTF_NEAR_MISS;
                                    directorViewObject(scan + VIEWOBJ_AIRCRAFT, 1);
                                }
                            }
                        }
                    }
                }
                if (projectiles[rocketNo].speed < (weaponSpecs[specIndex].maxSpeed >> 6) && (frameTick & 1)) {
                    projectiles[rocketNo].speed++;
                    newBearing = projectiles[rocketNo].heading;
                }
                /* Ground weapons go for the locked target, or else the nearest suitable one. */
                if (mode == WCLASS_ANTI_RADAR || mode == WCLASS_AIR_TO_GROUND || mode == WCLASS_ANTI_SHIP || mode == WCLASS_GUIDED_BOMB) {
                    if (projectiles[rocketNo].targetLock == -1) {
                        for (scan = 0; scan < mapObjTotal; scan++) {
                            if ((mode != WCLASS_ANTI_RADAR || targetObjectTable[scan].threatType != 0) &&
                                (((mode == WCLASS_ANTI_SHIP || mode == WCLASS_AIR_TO_GROUND) && (targetObjectTable[scan].flags & TARGETF_BOAT)) ||
                                 (mode != WCLASS_ANTI_SHIP && !(targetObjectTable[scan].flags & TARGETF_BOAT)))) {
                                seekerLocked = projectileCanTrack(rocketNo, targetObjectTable[scan].mapX,
                                                                  targetObjectTable[scan].mapY, 0, mode);
                                if (acqRange < bestDist && seekerLocked != 0) {
                                    newBearing = seekerTargetBearing;
                                    bestDist = acqRange;
                                    bestIdx = scan;
                                    bestAlt = 0;
                                    locked = 1;
                                }
                            }
                        }
                    } else {
                        scan = projectiles[rocketNo].targetLock;
                        seekerLocked = projectileCanTrack(rocketNo, targetObjectTable[scan].mapX,
                                                          targetObjectTable[scan].mapY, 0, mode);
                        if (seekerLocked != 0) {
                            newBearing = seekerTargetBearing;
                            bestDist = acqRange;
                            bestIdx = scan;
                            bestAlt = 0;
                            locked = 1;
                            if (bestDist < 0xc0)
                                directorViewObject(scan + VIEWOBJ_TARGET, 1);
                        }
                    }
                }
            }

            /* Cockpit warning lights and sound. */
            if (locked != 0 && rocketNo < PROJECTILE_ENEMY_COUNT &&
                abs(seekerTargetBearing - projectiles[rocketNo].heading) < 0x1000 && decoys[0].ttl == 0) {
                if (mode <= WCLASS_HEAT_REAR && (frameTick & 2))
                    switchIndicatorColor(LAMP_HEAT_MISSILE, COLOR_LIGHTRED);
                if (mode != WCLASS_HEAT_REAR && !(frameTick & 2))
                    switchIndicatorColor(LAMP_RADAR_MISSILE, COLOR_YELLOW);
                if ((frameTick & 3) == 0 && bestDist < (uint16)(projectiles[rocketNo].speed << 5)) {
                    makeSound(SOUND_MISSILE_CLOSE, 1);
                    directorViewObject(rocketNo, 2);
                }
            }

            /* Turn towards the target, within the turn rate. */
            // BUGFIX: 0 is a valid bearing (due north), so a missile isn't steered while its target is exactly north
            // of it. Only locked should be checked.
            if (newBearing != 0 && locked != 0) {
                turnBy = newBearing - projectiles[rocketNo].heading;
                if (rocketNo < PROJECTILE_ENEMY_COUNT)
                    turnBy = clampRange(turnBy, -(difficulty + 1) << 8,
                                        (difficulty + 1) << 8);
                turnBy = clampRange(turnBy, -(weaponSpecs[specIndex].turnRate * 0x80),
                                    weaponSpecs[specIndex].turnRate * 0x80);
                projectiles[rocketNo].heading += (turnBy << 2) / framesPerSecond;
                projectiles[rocketNo].bank = turnBy << 1;
                if (rocketNo < PROJECTILE_ENEMY_COUNT && bestDist < 0x400) {
                    newBearing = computeBearing((bestAlt - projectiles[rocketNo].alt) >> 4, abs((int16)bestDist));
                } else {
                    newBearing = computeBearing(((bestAlt - projectiles[rocketNo].alt) >> WORLD_COORD_SHIFT) +
                                                    (abs((int16)bestDist) > 0x140 ? abs((int16)bestDist) >> 3 : 0),
                                                abs((int16)bestDist));
                }
                bear = newBearing - projectiles[rocketNo].pitch;
                bear = clampRange(bear, -(weaponSpecs[specIndex].turnRate << 0xb),
                                  weaponSpecs[specIndex].turnRate << 9);
                projectiles[rocketNo].pitch += (bear << 2) / framesPerSecond;
            } else {
                if (projectiles[rocketNo].pitch > 0 && mode != WCLASS_FREE_FALL_BOMB)
                    projectiles[rocketNo].pitch -=
                        (signOf(projectiles[rocketNo].pitch) << 0xc) / framesPerSecond;
            }

            if (mode == WCLASS_GUIDED_BOMB && projectiles[rocketNo].pitch > -0x800)
                projectiles[rocketNo].pitch = -0x800;
            if (mode == WCLASS_FREE_FALL_BOMB || projectiles[rocketNo].alt == 1) {
                projectiles[rocketNo].pitch -= 0x800 / framesPerSecond;
                if (projectiles[rocketNo].pitch < projectiles[rocketNo].targetRef)
                    projectiles[rocketNo].pitch = projectiles[rocketNo].targetRef;
            }

            flatRange = (cosMul(projectiles[rocketNo].pitch, projectiles[rocketNo].speed) << 3) / framesPerSecond;
            if (mode == WCLASS_FREE_FALL_BOMB) {
                flatRange /= 2;
                projectiles[rocketNo].alt += sinMul(projectiles[rocketNo].pitch,
                                                    (projectiles[rocketNo].speed << 7) / framesPerSecond);
            } else {
                projectiles[rocketNo].alt += sinMul(projectiles[rocketNo].pitch,
                                                    (int16)(projectiles[rocketNo].speed << 8) / framesPerSecond);
            }
            projectiles[rocketNo].mapX += sinMul(projectiles[rocketNo].heading, flatRange);
            projectiles[rocketNo].mapY -= cosMul(projectiles[rocketNo].heading, flatRange);
            projectiles[rocketNo].ttl--;
            DEBUG_CHECK();
            if (rocketNo < PROJECTILE_ENEMY_COUNT) {
                if (locked == 0)
                    projectiles[rocketNo].alt &= ~1;
                else
                    projectiles[rocketNo].alt |= 1;
            }
            insideObjectCount.lo = 0;
            if ((rocketNo & 3) == (frameTick & 3))
                testInsideObject(projectiles[rocketNo].mapX, projectiles[rocketNo].mapY, projectiles[rocketNo].alt);

            /* Hit the ground or an object. Bombs still destroy a target that is close enough. */
            if (projectiles[rocketNo].alt < 0 || insideObjectCount.lo != 0) {
                recentBlastSiteXPos = projectiles[rocketNo].mapX;
                recentBlastSiteYPos = projectiles[rocketNo].mapY;
                recentBlastSiteZPos = projectiles[rocketNo].alt;
                detonationAnimTimer = -3;
                lastProjectileHitTimeLeft = projectiles[rocketNo].ttl;
                projectiles[rocketNo].ttl = 0;
                DEBUG_CHECK();
                strcpy(stringBuffer,
                       playerWeapons[projectiles[rocketNo].weaponIdx].longName);
                if (mode == WCLASS_FREE_FALL_BOMB || mode == WCLASS_RETARDED_BOMB || mode == WCLASS_GUIDED_BOMB) {
                    setDirectorView(VIEW_COCKPIT, 1);
                    makeSound(SOUND_EXPLOSION, 2);
                    strcat(stringBuffer, " misses ");
                    // BUGFIX: bombTargetIdx is only set for free-fall bombs, the other two are compared with the target
                    // of the last one of those, or with entry 0. If that was dropped without a lock it is -1, which
                    // reads in front of targetObjectTable.
                    impactDist = rangeApprox(recentBlastSiteXPos - targetObjectTable[bombTargetIdx].mapX,
                                             recentBlastSiteYPos - targetObjectTable[bombTargetIdx].mapY);
                    if (impactDist < (uint16)(0x100 / (difficulty + 1))) {
                        destroyGroundTarget(bombTargetIdx);
                        strcat(stringBuffer, " destroyed by ");
                        strcat(stringBuffer,
                               playerWeapons[projectiles[rocketNo].weaponIdx].longName);
                        detonationAnimTimer = 8;
                        recentBlastSiteZPos = 0;
                    } else {
                        groundNum = findOrPlaceTarget(recentBlastSiteXPos, recentBlastSiteYPos);
                        if (groundNum != -1 && !(targetObjectTable[groundNum].flags & TARGETF_DESTROYED)) {
                            siteX = (int16)(placedTileResult->x >> WORLD_COORD_SHIFT);
                            siteY = MAP_SIZE - (int16)(placedTileResult->y >> WORLD_COORD_SHIFT);
                            impactDist = rangeApprox(recentBlastSiteXPos - siteX, recentBlastSiteYPos - siteY);
                            if (impactDist < (uint16)(0x180 / (difficulty + 2))) {
                                destroyGroundTarget(groundNum);
                                strcat(stringBuffer, " destroyed by ");
                                strcat(stringBuffer,
                                       playerWeapons[projectiles[rocketNo].weaponIdx].longName);
                                detonationAnimTimer = 8;
                                recentBlastSiteZPos = 0;
                            }
                        }
                    }
                    showTopMessage(stringBuffer);
                } else if (rocketNo >= PROJECTILE_ENEMY_COUNT && projectiles[rocketNo].ttl > framesPerSecond * 2) {
                    strcat(stringBuffer, " ground impact");
                    showTopMessage(stringBuffer);
                }
            }

            /* Hit the target. */
            if ((uint16)((abs(bestAlt - projectiles[rocketNo].alt) >> WORLD_COORD_SHIFT) + bestDist) <
                    (uint16)((projectiles[rocketNo].speed << 4) / framesPerSecond) &&
                locked != 0) {
                recentBlastSiteXPos = projectiles[rocketNo].mapX;
                DEBUG_CHECK();
                recentBlastSiteYPos = projectiles[rocketNo].mapY;
                recentBlastSiteZPos = projectiles[rocketNo].alt;
                detonationAnimTimer = 8;
                if (projectiles[rocketNo].ttl != 0)
                    lastProjectileHitTimeLeft = projectiles[rocketNo].ttl;
                projectiles[rocketNo].ttl = 0;
                if (rocketNo < PROJECTILE_ENEMY_COUNT) {
                    if (decoys[0].ttl == 0) {
                        strcpy(stringBuffer, "Hit by ");
                        strcat(stringBuffer, weaponSpecs[specIndex].name);
                        showTopMessage(stringBuffer);
                        damagePlayer();
                        smokeNum = (frameTick >> 1) & 7;
                        particles[smokeNum].mapX = recentBlastSiteXPos;
                        particles[smokeNum].mapY = recentBlastSiteYPos;
                        particles[smokeNum].alt = recentBlastSiteZPos;
                        if (!(ownAircraftFlags & PLAYERF_TRAINING))
                            logMissionEvent(EVENT_HIT_BY_MISSILE, specIndex);
                    }
                } else {
                    if (mode == WCLASS_AIR_TO_AIR) {
                        destroyAircraft(bestIdx);
                        smokeNum = (frameTick >> 1) & 7;
                        particles[smokeNum].mapX = recentBlastSiteXPos =
                            mapPlaneList[bestIdx].mapX;
                        particles[smokeNum].mapY = recentBlastSiteYPos =
                            mapPlaneList[bestIdx].mapY;
                        DEBUG_CHECK();
                        particles[smokeNum].alt = recentBlastSiteZPos =
                            mapPlaneList[bestIdx].alt;
                    } else {
                        if (weaponEffectOnTarget(projectiles[rocketNo].weaponIdx, bestIdx) >
                                randomRange(4) ||
                            framesPerSecond * 10 <= lastProjectileHitTimeLeft) {
                            destroyGroundTarget(bestIdx);
                        } else {
                            strcpy(stringBuffer, "Ineffective");
                        }
                        projectiles[rocketNo].ttl = 0;
                        alertTimer = alertStateFrames;
                        aimPointX = recentBlastSiteXPos;
                        aimPointY = recentBlastSiteYPos;
                        aimPointZ = 3000;
                    }
                    strcat(stringBuffer, " hit by ");
                    strcat(stringBuffer, weaponSpecs[specIndex].name);
                    showTopMessage(stringBuffer);
                }
            }

            if (rocketNo < PROJECTILE_ENEMY_COUNT && projectiles[rocketNo].ttl != 0) {
                projectiles[rocketNo].targetLock =
                    readMapPixelColor(projectiles[rocketNo].mapX, projectiles[rocketNo].mapY);
                if (frameTick & 1)
                // BUGFIX: the last argument is missing here too, see above.
#ifdef BUGFIX
                    plotMapObject(projectiles[rocketNo].mapX, projectiles[rocketNo].mapY, 0xe, 0);
#else
                    plotMapObject(projectiles[rocketNo].mapX, projectiles[rocketNo].mapY, 0xe);
#endif
            }
        }
    }
}

int16 projectileCanTrack(int16 slot, int16 targetX, int16 targetY, int16 targetAlt, int16 weaponClass) {
    int16 bearDiff, targetDist, dx, dy;
    dx = targetX - projectiles[slot].mapX;
    dy = targetY - projectiles[slot].mapY;
    targetDist = rangeApprox(dx, dy);
    seekerTargetBearing = computeBearing(dx, -dy);
    if (projectiles[slot].speed * 24 / framesPerSecond > targetDist) {
        acqRange = targetDist;
        return 1;
    }
    bearDiff = abs((int16)(seekerTargetBearing - projectiles[slot].heading));
    if (bearDiff > 0x1000 && weaponClass != WCLASS_RADAR_3) {
        if (bearDiff > 0x6000 && slot < PROJECTILE_ENEMY_COUNT && (projectiles[slot].speed << 4) / framesPerSecond < targetDist) {
            projectiles[slot].ttl = clampRange(projectiles[slot].ttl, 0, framesPerSecond << 4);
        }
        return 0;
    }
    if (weaponClass == WCLASS_HEAT_REAR && abs((int16)(projectiles[slot].heading - ourHeading)) > 0x2000) {
        return 0;
    }
    if (weaponClass == WCLASS_HEAT_REAR) {
        acqRange = targetDist;
        return 1;
    }
    bearDiff = abs((int16)(projectiles[slot].heading - ourHeading));
    if (abs(bearDiff - 0x4000) >= 0x2000 - difficulty * 2048) {
        acqRange = targetDist;
        return 1;
    }
    return 0;
}

/* The same values as ammoCountX in egtacmap.c, for the count after firing. The original has both. */
const int16 ammoCountX2[3] = {65, 26, 101};

void destroyAircraft(int16 objIdx) {
    int16 eventType;

    if (!(mapPlaneList[objIdx].flags & AIRCRAFTF_SHOT_DOWN)) {
        aircraftTypes[mapPlaneList[objIdx].spec].killCount += 1;
        if (mapPlaneList[objIdx].flags & AIRCRAFTF_UNUSED_COUNTED) {
            enemyAirTotal--;
        }
        if (objIdx == escortAircraftSlot) {
            escortAircraftSlot = -1;
        }
        mapPlaneList[objIdx].flags |= AIRCRAFTF_SHOT_DOWN;
        smokeSourceIdx = -1;
        shotDownPlaneX = mapPlaneList[objIdx].mapX;
        shotDownPlaneY = mapPlaneList[objIdx].mapY;
        shotDownPlaneHeight = mapPlaneList[objIdx].alt;
        debrisClimbRate = 0x80;
        eventType = EVENT_AIRCRAFT_SHOT_DOWN;
        logMissionEvent(eventType, (mapPlaneList[objIdx].flags & AIRCRAFTF_DETECTED_PLAYER ? EVENT_ARG_DETECTED_PLAYER : 0) + mapPlaneList[objIdx].spec);
        if (mapPlaneList[objIdx].speed != 0) {
            /* A moving aircraft falls down first. */
        } else {
            mapPlaneList[objIdx].flags &= AIRCRAFTF_PERSISTENT;
        }
    }
    strcpy(stringBuffer, aircraftTypes[mapPlaneList[objIdx].spec].name);
    makeSound(SOUND_EXPLOSION, 2);
    if (curCombatMode == WEAPONTYPE_AIR_TO_AIR && objIdx == airTargetLock) {
        trackedTargetIsKilled = 1;
    }
}

void destroyGroundTarget(int16 targetIdx) {
    int16 missionSlot, eventType, symbol;
    buildTargetLabel(targetIdx);
    eventType = EVENT_TARGET_DESTROYED;
    if ((targetObjectTable[targetIdx].flags & TARGETF_DESTROYED) == 0) {
        if (targetObjectTable[targetIdx].flags & TARGETF_UNUSED_COUNTED) {
            enemyGroundTargetTotals--;
        }

        placedTileResult = findNearestTileObject(
            (int32)targetObjectTable[targetIdx].mapX << WORLD_COORD_SHIFT,
            (MAP_SIZE - (int32)targetObjectTable[targetIdx].mapY) << WORLD_COORD_SHIFT);

        if (targetIdx != 0) {
            if (targetObjectTable[targetIdx].threatType == 0) {
                eventType = EVENT_UNARMED_TARGET_DESTROYED;
            }
            targetObjectTable[targetIdx].flags |= TARGETF_DESTROYED;
            targetObjectTable[targetIdx].threatType = 0;
            for (missionSlot = 0; missionSlot < 2; missionSlot++) {
                if (targetData[missionSlot].targetIdx == targetIdx) {
                    markObjectiveDone(missionSlot);
                    eventType |= (missionSlot != 0 ? STATUS_SECONDARY_HIT : STATUS_PRIMARY_HIT);
                    destroyedCueDeadline = frameTick + framesPerSecond;
                    makeSound(SOUND_BIG_EXPLOSION, 2);
                }
            }
            logMissionEvent(eventType, targetIdx);
            symbol = getTargetShape(targetIdx);
        } else {
            if (isTargetOverWater(targetIdx) != 0) {
                symbol = waterWreckShape;
            } else {
                symbol = groundWreckageObjectShape;
            }
            if (symbol != placedTileResult->id) {
                worldUnitFlags[placedTileResult->id]++;
                logMissionEvent(EVENT_OBJECT_DESTROYED, placedTileResult->id);
            }
            symbol |= SHAPEF_REGION;
            targetObjectTable[targetIdx].objectIdx = symbol;
        }

        if (placedTileResult != 0) {
            replaceTileObject(placedTileResult, shapeDataOffset(symbol), symbol);
        }
    }

    smokeSourceIdx = targetIdx;
    makeSound(SOUND_EXPLOSION, 2);
    if (curCombatMode == WEAPONTYPE_AIR_TO_GROUND && targetIdx == groundTargetLock) {
        trackedTargetIsKilled = 1;
    }
    if (leftScreenDisplayState == MAPMODE_MAP) {
        redrawTacMap(jetCoarsePosX, jetCoarsePosY);
    }
    if (difficulty < DIFFICULTY_VETERAN) {
        raiseAlert();
    }
}

int16 markObjectiveDone(int16 objective) {
    if (ownAircraftFlags & (PLAYERF_PRIMARY_DONE >> objective)) {
        return 0;
    }
    if (targetData[objective].missionType == MISSION_LANDING || targetData[objective].missionType == MISSION_SUPPLY_DROP) {
        logMissionEvent((objective != 0 ? STATUS_SECONDARY_HIT : STATUS_PRIMARY_HIT) + EVENT_DELIVERY_DONE, 0);
    }
    if (objective != 0) {
        strcpy(stringBuffer, "Second. target");
        waypointIndex = WAYPT_PRIMARY;
        ownAircraftFlags |= PLAYERF_SECONDARY_DONE;
    } else {
        strcpy(stringBuffer, "Primary target");
        waypointIndex = WAYPT_SECONDARY;
        ownAircraftFlags |= PLAYERF_PRIMARY_DONE;
    }
    if ((ownAircraftFlags & (PLAYERF_SECONDARY_DONE | PLAYERF_PRIMARY_DONE)) == (PLAYERF_SECONDARY_DONE | PLAYERF_PRIMARY_DONE)) {
        waypointIndex = WAYPT_BASE;
    }
    return 1;
}

void damagePlayer(void) {
    int16 hit;
    if (!(ownAircraftFlags & PLAYERF_TRAINING) && demoMode != -1) {
        for (hit = 0; hit <= difficulty; hit++) {
            playerDamageMask |= (1 << randomRange(8));
            gunDamageTally++;
        }
        refreshActivePanel(PANEL_DAMAGE);
        playerHitReceivedFlag = 1;
        makeSound(SOUND_BIG_EXPLOSION, 2);
    }
}

void fireWeapon() {
    int16 spec, n, newIdx, weaponIdx;
    if (abs(ourRoll) > 0x3000 || inLandingCorridor != 0 || ejected != 0) return;

    weaponIdx = weaponSlots[weaponSlotIndex].weaponIdx;
    spec = playerWeapons[weaponIdx].specIndex;

    if (weaponSlots[weaponSlotIndex].ammo == 0) {
        strcpy(stringBuffer, playerWeapons[weaponIdx].longName);
        strcat(stringBuffer, ":0");
        showBottomMessage(stringBuffer);
        return;
    }

    if (spec == 0 || spec == -1) return;

    // BUGFIX: the round is spent before looking for a free slot, so with four missiles already in flight it is
    // lost without being fired.
    weaponSlots[weaponSlotIndex].ammo--;

    if (cockpitVisible != 0) {
        setDrawColor(COLOR_BLACK);
        n = ammoCountX2[weaponSlotIndex];
        fillRectBoth(n - 1, 190, n + 2, 194);
        drawNumber(weaponSlots[weaponSlotIndex].ammo, n, 190, COLOR_LIGHTRED);
        strcpy(stringBuffer, playerWeapons[weaponIdx].longName);
        strcat(stringBuffer, ":");
        strcat(stringBuffer, itoa(weaponSlots[weaponSlotIndex].ammo, numberBuf, 10));
        showBottomMessage(stringBuffer);
    }

    newIdx = -1;
    for (n = PROJECTILE_ENEMY_COUNT; n < PROJECTILE_COUNT; n++) {
        if (projectiles[n].ttl == 0) {
            newIdx = n;
        }
    }

    if (newIdx != -1) {
        projectiles[newIdx].mapX = jetCoarsePosX;
        projectiles[newIdx].mapY = jetCoarsePosY;
        projectiles[newIdx].alt = scaledAltitude - 20;
        projectiles[newIdx].speed = airspeed >> 11;
        DEBUG_CHECK();
        projectiles[newIdx].heading = ourHeading;
        projectiles[newIdx].pitch = ourPitch;
        projectiles[newIdx].bank = ourRoll;

        projectiles[newIdx].ttl = (int16)(((int32)weaponSpecs[spec].lockRange << (6 - (weaponSpecs[spec].weaponClass == WCLASS_AIR_TO_GROUND ? 3 : 2))) * (int32)framesPerSecond / (int32)((weaponSpecs[spec].maxSpeed >> 6) + 1)) + 6;
        DEBUG_CHECK();

        if (projectiles[newIdx].ttl <= 6) {
            projectiles[newIdx].ttl = 999;
        }

        projectiles[newIdx].specIdx = spec;
        projectiles[newIdx].weaponIdx = weaponIdx;
        projectiles[newIdx].targetLock = -1;

        if (spec != WEAPONSPEC_FFBOMB) {
            projectiles[newIdx].pitch -= 0x1000;
        } else {
            projectiles[newIdx].targetRef = computeBombFallPitch() - 0x400;
            bombTargetIdx = groundTargetLock;
        }

        if (groundTargetLock >= 0 && weaponSpecs[spec].weaponClass == WCLASS_AIR_TO_GROUND) {
            projectiles[newIdx].targetLock = groundTargetLock;
        }

        if (groundTargetLock >= 0 && weaponSpecs[spec].weaponClass == WCLASS_ANTI_SHIP && (targetObjectTable[groundTargetLock].flags & TARGETF_BOAT)) {
            projectiles[newIdx].targetLock = groundTargetLock;
        }

        if (spec == WEAPONSPEC_RTBOMB) {
            projectiles[newIdx].pitch = (int16)0xc000;
            projectiles[newIdx].speed = 1;
        }

        firedMissileSlot = newIdx;
        strcpy(stringBuffer, playerWeapons[weaponIdx].longName);
        strcat(stringBuffer, " fired");
        showTopMessage(stringBuffer);

        makeSound(weaponSpecs[spec].lockRange != 0 ? SOUND_MISSILE_FIRED : SOUND_BOMB_RELEASED, 2);

        directorViewObject(newIdx, 1);
    }

    if (rightPanelState == PANEL_WEAPONS) {
        refreshActivePanel(PANEL_WEAPONS);
    }
}

void testInsideObject(int16 mapX, int16 mapY, int16 alt) {
    insideObjectCount.lo = 0;
    testInsideNearestObject((int32)mapX << WORLD_COORD_SHIFT, ((int32)MAP_SIZE - mapY) << WORLD_COORD_SHIFT, (int32)alt);
}
