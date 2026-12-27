// seg000 optimized code (/Ot)
#include "eg3dmap.h"
#include "egcombat.h"
#include "egdata.h"
#include "egframe.h"
#include "egkeys.h"
#include "egmath.h"
#include "egtacmap.h"
#include "egtarget.h"
#include "egthreat.h"
#include "egtypes.h"
#include "offsets.h"
#include "pointers.h"
#include "log.h"
#include "slot.h"
#include "const.h"
#include "comm.h"

#include <dos.h>
#include <memory.h>
#include <conio.h>
#include <bios.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* The range and heading of the target the seeker checks */
static int16 acqRange;
static int16 g_acqAimY;
static int16 unusedCombatA;
static int16 unusedCombatB;
static int16 unusedCombatC;

/* Private helpers for this translation unit. */
int16 samCanAcquireTarget(int16 slot, int16 targetX, int16 targetY, int16 targetAlt, int16 mode);
int16 markTargetReached(int16 targetIdx);

// ==== seg000:0x79ee ====
void updateThreatTargeting(void) {
    int16 mode, scan, unusedA, bestIdx;
    uint16 bestDist, impactDist;
    int16 samType, turnBy, unused, unusedJ, groundNum, smokeNum, bear, unusedI, siteY, bestAlt, seekerLocked, quarryPosY;
    char unusedN[6];
    int16 newBearing, locked, flatRange, rocketNo, siteX, quarryPosX;

    (void)unusedN;
    (void)unused;
    (void)unusedA;
    (void)unusedI;
    (void)unusedJ;

    switchIndicatorColor(0, COLOR_DARKGRAY);
    switchIndicatorColor(1, COLOR_DARKGRAY);
    if (mapEvents[0].ttl != 0) {
        quarryPosX = mapEvents[0].mapX;
        quarryPosY = mapEvents[0].mapY;
    } else {
        quarryPosX = playerPlaneTacmapX;
        quarryPosY = playerMapYNow;
    }

    for (rocketNo = 0; rocketNo < 12; rocketNo++) {
        if (g_projectiles[rocketNo].ttl != 0) {
            samType = g_projectiles[rocketNo].specIdx;
            locked = 0;
            newBearing = 0;
            mode = sams[samType].weaponClass;

            /* Enemy missiles home on the player, unless a flare or chaff draws them away or the launcher
               stops tracking. */
            if (rocketNo < 8) {
                rocketNo = rocketNo; /* needed to match */

                // BUGFIX: the original leaves out the last argument, so whether the missile is plotted as
                // one pixel or as a 2x2 block depends on what happens to be on the stack.
#ifdef BUGFIX
                plotMapObject(g_projectiles[rocketNo].mapX, g_projectiles[rocketNo].mapY, g_projectiles[rocketNo].targetLock, 0);
#else
                plotMapObject(g_projectiles[rocketNo].mapX, g_projectiles[rocketNo].mapY, g_projectiles[rocketNo].targetLock);
#endif
                bestAlt = g_playerViewAlt;
                locked = samCanAcquireTarget(rocketNo, quarryPosX, quarryPosY, g_playerViewAlt, mode);
                bestDist = acqRange;
                newBearing = g_acqAimY;
                scan = 1;
                do {
                    if ((mapEvents[scan].type == DECOY_FLARE && mode <= WCLASS_HEAT_REAR) ||
                        (mapEvents[scan].type == DECOY_CHAFF &&
                         (mode == WCLASS_RADAR_1 || mode == WCLASS_RADAR_2 ||
                          (mode == WCLASS_RADAR_3 &&
                           -(g_difficulty * 12 - 0x40) >
                               abs(abs((int16)(newBearing - g_ourHead) >> 8) - 0x40))))) {
                        seekerLocked = samCanAcquireTarget(rocketNo, mapEvents[scan].mapX,
                                                           mapEvents[scan].mapY, g_playerViewAlt, mode);
                        if (seekerLocked != 0) {
                            newBearing = seekerLocked;
                            locked = 0;
                        }
                    }
                    scan++;
                } while (scan < 4);

                if (bestDist > 0x200) {
                    if (g_projectiles[rocketNo].targetRef > 2 &&
                        !(targetObjectTable[g_projectiles[rocketNo].targetRef].flags & TARGETF_TRACKING))
                        locked = 0;
                    if (g_projectiles[rocketNo].targetRef <= 0 &&
                        !(mapPlaneList[-g_projectiles[rocketNo].targetRef].flags.b[0] & AIRCRAFTF_TRACKING))
                        locked = 0;
                }
                if (g_projectiles[rocketNo].speed < (sams[samType].maxSpeed >> 6) && (frameTick & 1))
                    g_projectiles[rocketNo].speed++;
            } else {
                bestDist = 0x7fff;
                /* The player's air-to-air missiles go for the nearest aircraft they can see. */
                if (mode == WCLASS_AIR_TO_AIR) {
                    for (scan = 0; scan < mapPlanesNumber; scan++) {
                        if ((mapPlaneList[scan].flags.b[0] & AIRCRAFTF_PRESENT) &&
                            mapPlaneList[scan].speed != 0) {
                            seekerLocked = samCanAcquireTarget(rocketNo, mapPlaneList[scan].posX,
                                                               mapPlaneList[scan].posY,
                                                               mapPlaneList[scan].alt, mode);
                            if (acqRange < bestDist && seekerLocked != 0) {
                                newBearing = g_acqAimY;
                                bestDist = acqRange;
                                bestIdx = scan;
                                bestAlt = mapPlaneList[scan].alt;
                                locked = 1;
                                if (bestDist < 0x180) {
                                    mapPlaneList[scan].flags.b[0] |= AIRCRAFTF_NEAR_MISS;
                                    scheduleEventCheck(scan + VIEWOBJ_AIRCRAFT, 1);
                                }
                            }
                        }
                    }
                }
                if (g_projectiles[rocketNo].speed < (sams[samType].maxSpeed >> 6) && (frameTick & 1)) {
                    g_projectiles[rocketNo].speed++;
                    newBearing = g_projectiles[rocketNo].heading;
                }
                /* Ground weapons go for the locked target, or else the nearest suitable one. */
                if (mode == WCLASS_ANTI_RADAR || mode == WCLASS_AIR_TO_GROUND || mode == WCLASS_ANTI_SHIP || mode == WCLASS_GUIDED_BOMB) {
                    if (g_projectiles[rocketNo].targetLock == -1) {
                        for (scan = 0; scan < mapObjTotal; scan++) {
                            if ((mode != WCLASS_ANTI_RADAR || targetObjectTable[scan].active != 0) &&
                                (((mode == WCLASS_ANTI_SHIP || mode == WCLASS_AIR_TO_GROUND) && (targetObjectTable[scan].flags & TARGETF_BOAT)) ||
                                 (mode != WCLASS_ANTI_SHIP && !(targetObjectTable[scan].flags & TARGETF_BOAT))) &&
                                (seekerLocked = samCanAcquireTarget(rocketNo, targetObjectTable[scan].mapX,
                                                                    targetObjectTable[scan].mapY, 0, mode),
                                 acqRange < bestDist && seekerLocked != 0)) {
                                newBearing = g_acqAimY;
                                bestDist = acqRange;
                                bestIdx = scan;
                                bestAlt = 0;
                                locked = 1;
                            }
                        }
                    } else {
                        scan = g_projectiles[rocketNo].targetLock;
                        seekerLocked = samCanAcquireTarget(rocketNo, targetObjectTable[scan].mapX,
                                                           targetObjectTable[scan].mapY, 0, mode);
                        if (seekerLocked != 0) {
                            newBearing = g_acqAimY;
                            bestDist = acqRange;
                            bestIdx = scan;
                            bestAlt = 0;
                            locked = 1;
                            if (bestDist < 0xc0)
                                scheduleEventCheck(scan + VIEWOBJ_TARGET, 1);
                        }
                    }
                }
            }

            /* Cockpit warning lights and sound. */
            if (locked != 0 && rocketNo < 8 &&
                abs(g_acqAimY - g_projectiles[rocketNo].heading) < 0x1000 && mapEvents[0].ttl == 0) {
                if (mode <= WCLASS_HEAT_REAR && (frameTick & 2))
                    switchIndicatorColor(1, COLOR_LIGHTRED);
                if (mode != WCLASS_HEAT_REAR && !(frameTick & 2))
                    switchIndicatorColor(0, COLOR_YELLOW);
                if ((frameTick & 3) == 0 && bestDist < (uint16)(g_projectiles[rocketNo].speed << 5)) {
                    makeSound(SOUND_MISSILE_CLOSE, 1);
                    scheduleEventCheck(rocketNo, 2);
                }
            }

            /* Turn towards the target, within the turn rate. */
            // BUGFIX: 0 is a valid bearing (due north), so a missile isn't steered while its target is exactly north
            // of it. Only locked should be checked.
            if (newBearing != 0 && locked != 0) {
                turnBy = newBearing - g_projectiles[rocketNo].heading;
                if (rocketNo < 8)
                    turnBy = clampRange(turnBy, -(g_difficulty + 1) << 8,
                                        (g_difficulty + 1) << 8);
                turnBy = clampRange(turnBy, -(sams[samType].turnRate * 0x80),
                                    sams[samType].turnRate * 0x80);
                g_projectiles[rocketNo].heading += (turnBy << 2) / g_frameRateScaling;
                g_projectiles[rocketNo].bank = turnBy << 1;
                if (rocketNo < 8 && bestDist < 0x400) {
                    newBearing = computeBearing((bestAlt - g_projectiles[rocketNo].alt) >> 4, abs((int16)bestDist));
                } else {
                    newBearing = computeBearing(((bestAlt - g_projectiles[rocketNo].alt) >> 5) +
                                                    (abs((int16)bestDist) > 0x140 ? abs((int16)bestDist) >> 3 : 0),
                                                abs((int16)bestDist));
                }
                bear = newBearing - g_projectiles[rocketNo].pitch;
                bear = clampRange(bear, -(sams[samType].turnRate << 0xb),
                                  sams[samType].turnRate << 9);
                g_projectiles[rocketNo].pitch += (bear << 2) / g_frameRateScaling;
            } else {
                if (g_projectiles[rocketNo].pitch > 0 && mode != WCLASS_FREE_FALL_BOMB)
                    g_projectiles[rocketNo].pitch -=
                        (signOf(g_projectiles[rocketNo].pitch) << 0xc) / g_frameRateScaling;
            }

            if (mode == WCLASS_GUIDED_BOMB && g_projectiles[rocketNo].pitch > -0x800)
                g_projectiles[rocketNo].pitch = -0x800;
            if (mode == WCLASS_FREE_FALL_BOMB || g_projectiles[rocketNo].alt == 1) {
                if ((g_projectiles[rocketNo].pitch -= 0x800 / g_frameRateScaling) <
                    g_projectiles[rocketNo].targetRef)
                    g_projectiles[rocketNo].pitch = g_projectiles[rocketNo].targetRef;
            }

            flatRange = (cosMul(g_projectiles[rocketNo].pitch, g_projectiles[rocketNo].speed) << 3) / g_frameRateScaling;
            if (mode == WCLASS_FREE_FALL_BOMB) {
                flatRange /= 2;
                g_projectiles[rocketNo].alt += sinMul(g_projectiles[rocketNo].pitch,
                                                      (g_projectiles[rocketNo].speed << 7) / g_frameRateScaling);
            } else {
                g_projectiles[rocketNo].alt += sinMul(g_projectiles[rocketNo].pitch,
                                                      (int16)(*(uint8 *)&g_projectiles[rocketNo].speed << 8) / g_frameRateScaling);
            }
            g_projectiles[rocketNo].mapX += sinMul(g_projectiles[rocketNo].heading, flatRange);
            g_projectiles[rocketNo].mapY -= cosMul(g_projectiles[rocketNo].heading, flatRange);
            (g_projectiles + rocketNo)->ttl--;
            if (rocketNo < 8) {
                if (locked == 0)
                    *(uint8 *)&g_projectiles[rocketNo].alt &= 0xfe;
                else
                    *(uint8 *)&g_projectiles[rocketNo].alt |= 1;
            }
            *(char *)&g_posVisibleFlag = 0;
            if ((rocketNo & 3) == (frameTick & 3))
                testWorldPosVisible(g_projectiles[rocketNo].mapX, g_projectiles[rocketNo].mapY, g_projectiles[rocketNo].alt);

            /* Hit the ground or an object. Bombs still destroy a target that is close enough. */
            if (g_projectiles[rocketNo].alt < 0 || *(int8 *)&g_posVisibleFlag != 0) {
                ourHitGridX = g_projectiles[rocketNo].mapX;
                g_lastHitSitePosY = g_projectiles[rocketNo].mapY;
                g_hitSiteAlt = g_projectiles[rocketNo].alt;
                explosionShakeTimer = 0xfffd;
                g_lastShotTimeLeft = g_projectiles[rocketNo].ttl;
                (g_projectiles + rocketNo)->ttl = 0;
                strcpy(stringBuffer,
                       missiles[g_projectiles[rocketNo].weaponIdx].longName);
                if (mode == WCLASS_FREE_FALL_BOMB || mode == WCLASS_RETARDED_BOMB || mode == WCLASS_GUIDED_BOMB) {
                    scheduleTimedEvent(VIEW_COCKPIT, 1);
                    makeSound(SOUND_EXPLOSION, 2);
                    strcat(stringBuffer, " misses ");
                    impactDist = rangeApprox(ourHitGridX - targetObjectTable[bombTargetIdx].mapX,
                                             g_lastHitSitePosY - targetObjectTable[bombTargetIdx].mapY);
                    if (impactDist < (uint16)(0x100 / (g_difficulty + 1))) {
                        destroyGroundTarget(bombTargetIdx);
                        strcat(stringBuffer, " destroyed by ");
                        strcat(stringBuffer,
                               missiles[g_projectiles[rocketNo].weaponIdx].longName);
                        explosionShakeTimer = 8;
                        g_hitSiteAlt = 0;
                    } else {
                        groundNum = findWaypointEntry(ourHitGridX, g_lastHitSitePosY);
                        if (groundNum == -1 || (targetObjectTable[groundNum].flags & TARGETF_DESTROYED))
                            goto msg_done;
                        siteX = (int16)(placedTileResult->x >> 5);
                        siteY = -((int16)(placedTileResult->y >> 5) - 0x8000);
                        impactDist = rangeApprox(ourHitGridX - siteX, g_lastHitSitePosY - siteY);
                        if (impactDist >= (uint16)(0x180 / (g_difficulty + 2)))
                            goto msg_done;
                        destroyGroundTarget(groundNum);
                        strcat(stringBuffer, " destroyed by ");
                        strcat(stringBuffer,
                               missiles[g_projectiles[rocketNo].weaponIdx].longName);
                        explosionShakeTimer = 8;
                        g_hitSiteAlt = 0;
                    }
                msg_done:
                    hudMessage(stringBuffer);
                } else if (rocketNo >= 8 && g_projectiles[rocketNo].ttl > g_frameRateScaling * 2) {
                    strcat(stringBuffer, " ground impact");
                    hudMessage(stringBuffer);
                }
            }

            /* Hit the target. */
            if ((uint16)((abs(bestAlt - g_projectiles[rocketNo].alt) >> 5) + bestDist) <
                    (uint16)((g_projectiles[rocketNo].speed << 4) / g_frameRateScaling) &&
                locked != 0) {
                ourHitGridX = g_projectiles[rocketNo].mapX;
                rocketNo = rocketNo; /* needed to match */
                g_lastHitSitePosY = g_projectiles[rocketNo].mapY;
                g_hitSiteAlt = g_projectiles[rocketNo].alt;
                explosionShakeTimer = 8;
                if (g_projectiles[rocketNo].ttl != 0)
                    g_lastShotTimeLeft = g_projectiles[rocketNo].ttl;
                g_projectiles[rocketNo].ttl = 0;
                if (rocketNo < 8) {
                    if (mapEvents[0].ttl == 0) {
                        strcpy(stringBuffer, "Hit by ");
                        strcat(stringBuffer, sams[samType].name);
                        hudMessage(stringBuffer);
                        bombTarget();
                        smokeNum = (frameTick >> 1) & 7;
                        g_particles[smokeNum].posX = ourHitGridX;
                        g_particles[smokeNum].posY = g_lastHitSitePosY;
                        g_particles[smokeNum].alt = g_hitSiteAlt;
                        if (!(ownAircraftFlags & PLAYERF_TRAINING))
                            appendMapEvent(5, samType);
                    }
                } else {
                    if (mode == WCLASS_AIR_TO_AIR) {
                        destroyAircraft(bestIdx);
                        smokeNum = (frameTick >> 1) & 7;
                        g_particles[smokeNum].posX = ourHitGridX =
                            mapPlaneList[bestIdx].posX;
                        g_particles[smokeNum].posY = g_lastHitSitePosY =
                            mapPlaneList[bestIdx].posY;
                        bestIdx = bestIdx;   /* needed to match */
                        smokeNum = smokeNum; /* needed to match */
                        g_particles[smokeNum].alt = g_hitSiteAlt =
                            mapPlaneList[bestIdx].alt;
                    } else {
                        if (missileTargetCompat(g_projectiles[rocketNo].weaponIdx, bestIdx) >
                                randomRange(4) ||
                            (uint16)(g_frameRateScaling * 10) <= g_lastShotTimeLeft) {
                            destroyGroundTarget(bestIdx);
                        } else {
                            strcpy(stringBuffer, "Ineffective");
                        }
                        g_projectiles[rocketNo].ttl = 0;
                        g_threatActiveTimer = g_dangerWarningFrames;
                        aimPointX = ourHitGridX;
                        aimPointY = g_lastHitSitePosY;
                        aimPointZ = 3000;
                    }
                    strcat(stringBuffer, " hit by ");
                    strcat(stringBuffer, sams[samType].name);
                    hudMessage(stringBuffer);
                }
            }

            if (rocketNo < 8 && g_projectiles[rocketNo].ttl != 0) {
                g_projectiles[rocketNo].targetLock =
                    readMapPixelColor(g_projectiles[rocketNo].mapX, g_projectiles[rocketNo].mapY);
                if (frameTick & 1)
                // BUGFIX: the last argument is missing here too, see above.
#ifdef BUGFIX
                    plotMapObject(g_projectiles[rocketNo].mapX, g_projectiles[rocketNo].mapY, 0xe, 0);
#else
                    plotMapObject(g_projectiles[rocketNo].mapX, g_projectiles[rocketNo].mapY, 0xe);
#endif
            }
        }
    }
}

// ==== seg000:0x85be ====
int16 samCanAcquireTarget(int16 slot, int16 targetX, int16 targetY, int16 targetAlt, int16 mode) {
    int16 bearDiff, targetDist, dx, dy;
    dx = targetX - g_projectiles[slot].mapX;
    dy = targetY - g_projectiles[slot].mapY;
    targetDist = rangeApprox(dx, dy);
    g_acqAimY = computeBearing(dx, -dy);
    if (g_projectiles[slot].speed * 24 / g_frameRateScaling > targetDist) {
        acqRange = targetDist;
        return 1;
    }
    bearDiff = abs((int16)(g_acqAimY - g_projectiles[slot].heading));
    if (bearDiff > 0x1000 && mode != WCLASS_RADAR_3) {
        if (bearDiff > 0x6000 && slot < 8) {
            if ((g_projectiles[slot].speed << 4) / g_frameRateScaling < targetDist) {
                g_projectiles[slot].ttl = clampRange(g_projectiles[slot].ttl, 0, g_frameRateScaling << 4);
            }
        }
        return 0;
    }
    if (mode == WCLASS_HEAT_REAR) {
        if (abs((int16)(g_projectiles[slot].heading - g_ourHead)) > 0x2000) {
            return 0;
        }
    }
    if (mode == WCLASS_HEAT_REAR) {
        acqRange = targetDist;
        return 1;
    }
    bearDiff = abs((int16)(g_projectiles[slot].heading - g_ourHead));
    if (abs(bearDiff - 0x4000) >= 0x2000 - g_difficulty * 2048) {
        acqRange = targetDist;
        return 1;
    }
    return 0;
}

/* ammoNumX[3]: screen x-coordinate of the ammo-count readout for each
 * missileSpecIndex (0..2). */
extern const int16 ammoNumX[3] = {65, 26, 101};

// ==== seg000:0x86f8 ====
void destroyAircraft(int16 objIdx) {
    int16 eventType;

    if (!(mapPlaneList[objIdx].flags.b[0] & AIRCRAFTF_SHOT_DOWN)) {
        aircraftTypes[mapPlaneList[objIdx].spec].killCount += 1;
        if (mapPlaneList[objIdx].flags.w & 0x800) {
            enemyAirTotal--;
        }
        if (objIdx == g_padlockAircraft) {
            g_padlockAircraft = -1;
        }
        mapPlaneList[objIdx].flags.b[0] |= AIRCRAFTF_SHOT_DOWN;
        g_smokeSourceIdx = -1;
        g_shotDownMapX = mapPlaneList[objIdx].posX;
        g_shotDownMapY = mapPlaneList[objIdx].posY;
        shotDownPosAlt = mapPlaneList[objIdx].alt;
        g_currentWreckFallVel = 0x80;
        eventType = 3;
        appendMapEvent(eventType, (mapPlaneList[objIdx].flags.w & AIRCRAFTF_DETECTED_PLAYER ? 0x80 : 0) + mapPlaneList[objIdx].spec);
        if (mapPlaneList[objIdx].speed != 0) goto done;
        mapPlaneList[objIdx].flags.w &= AIRCRAFTF_PERSISTENT;
    done:;
    }
    strcpy(stringBuffer, aircraftTypes[mapPlaneList[objIdx].spec].name);
    makeSound(SOUND_EXPLOSION, 2);
    if (g_activeWeaponId == WEAPONTYPE_AIR_TO_AIR && objIdx == g_airTargetLock) {
        g_lockedTargetWasKilled = 1;
    }
}

void destroyGroundTarget(int16 targetIdx) {
    int16 missionSlot, eventType, symbol;
    placeString(targetIdx);
    eventType = 1;
    if ((targetObjectTable[targetIdx].flags & TARGETF_DESTROYED) == 0) {
        if (targetObjectTable[targetIdx].flags & 0x1000) {
            g_foeGroundNumber--;
        }

        placedTileResult = findNearestTileObject(
            (int32)targetObjectTable[targetIdx].mapX << 5,
            (0x8000L - (int32)targetObjectTable[targetIdx].mapY) << 5);

        if (targetIdx != 0) {
            if (targetObjectTable[targetIdx].active == 0) {
                eventType = 12;
            }
            *((uint8 *)&targetObjectTable[targetIdx].flags) |= TARGETF_DESTROYED;
            targetObjectTable[targetIdx].active = 0;
            for (missionSlot = 0; missionSlot < 2; missionSlot++) {
                if (targetData[missionSlot].targetIndex == targetIdx) {
                    markTargetReached(missionSlot);
                    eventType |= (missionSlot != 0 ? 0x40 : 0x80);
                    g_destroyedCueDeadline = frameTick + g_frameRateScaling;
                    makeSound(SOUND_BIG_EXPLOSION, 2);
                }
            }
            appendMapEvent(eventType, targetIdx);
            symbol = getTargetSymbol(targetIdx);
        } else {
            if (isTargetOverWater(targetIdx) != 0) {
                symbol = (int16)(char)waterHitName[0];
            } else {
                symbol = (int16)(char)groundObjectShape[0];
            }
            if (symbol != placedTileResult->id) {
                worldUnitFlags[placedTileResult->id]++;
                appendMapEvent(2, placedTileResult->id);
            }
            *(((uint8 *)&symbol) + 1) |= 1;
            targetObjectTable[targetIdx].nameIndex = symbol;
        }

        if (placedTileResult != 0) {
            addTileEntry(placedTileResult, shapeDataOffset(symbol), symbol);
        }
    }

    g_smokeSourceIdx = targetIdx;
    makeSound(SOUND_EXPLOSION, 2);
    if (g_activeWeaponId == WEAPONTYPE_AIR_TO_GROUND && targetIdx == g_groundTargetLock) {
        g_lockedTargetWasKilled = 1;
    }
    if (g_leftMfdDisplayPage == MAPMODE_MAP) {
        redrawTacMap(playerPlaneTacmapX, playerMapYNow);
    }
    if (g_difficulty < DIFFICULTY_VETERAN) {
        updateThreatAlert();
    }
}

// ==== seg000:0x89aa ====
int16 markTargetReached(int16 targetIdx) {
    if (ownAircraftFlags & (PLAYERF_PRIMARY_DONE >> targetIdx)) {
        return 0;
    }
    if (targetData[targetIdx].state == 4 || targetData[targetIdx].state == 3) {
        appendMapEvent((targetIdx != 0 ? 0x40 : 0x80) + 0x0b, 0);
    }
    if (targetIdx != 0) {
        strcpy(stringBuffer, "Second. target");
        waypointIndex = 1;
        ownAircraftFlags |= PLAYERF_SECONDARY_DONE;
    } else {
        strcpy(stringBuffer, "Primary target");
        waypointIndex = 2;
        ownAircraftFlags |= PLAYERF_PRIMARY_DONE;
    }
    if ((ownAircraftFlags & (PLAYERF_SECONDARY_DONE | PLAYERF_PRIMARY_DONE)) == (PLAYERF_SECONDARY_DONE | PLAYERF_PRIMARY_DONE)) {
        waypointIndex = 3;
    }
    return 1;
}

void bombTarget(void) {
    int16 hit;
    if (!(ownAircraftFlags & PLAYERF_TRAINING) && g_autopilotEngaged != -1) {
        hit = 0;
        goto check;
        do {
            g_bombDamageMask |= (1 << randomRange(8));
            gunDamageTally++;
            hit++;
        check:;
        } while (hit <= g_difficulty);
        refreshActivePanel(PANEL_DAMAGE);
        playerHitReceivedFlag = 1;
        makeSound(SOUND_BIG_EXPLOSION, 2);
    }
}

// ==== seg000:0x8aa6 ====

void fireMissile() {
    int16 spec, n, newIdx, weaponIdx;
    if (abs((int16)g_ourRoll) > 0x3000) return;
    if (g_inLandingCorridor != 0) return;
    if (g_ejectSequence != 0) return;

    weaponIdx = missleSpec[missileSpecIndex].weaponIdx;
    spec = missiles[weaponIdx].specIndex;

    if (missleSpec[missileSpecIndex].ammo == 0) {
        strcpy(stringBuffer, missiles[weaponIdx].longName);
        strcat(stringBuffer, ":0");
        setTimedMessage(stringBuffer);
        goto end;
    }

    if (spec == 0) return;
    if (spec == -1) return;

    // BUGFIX: the round is spent before looking for a free slot, so with four missiles already in flight it is
    // lost without being fired.
    missleSpec[missileSpecIndex].ammo--;

    if (g_hudVisible != 0) {
        setDrawColor(COLOR_BLACK);
        n = ammoNumX[missileSpecIndex];
        fillRectBoth(n - 1, 190, n + 2, 194);
        drawNumber(missleSpec[missileSpecIndex].ammo, n, 190, COLOR_LIGHTRED);
        strcpy(stringBuffer, missiles[weaponIdx].longName);
        strcat(stringBuffer, ":");
        strcat(stringBuffer, itoa(missleSpec[missileSpecIndex].ammo, g_numericTextScratch, 10));
        setTimedMessage(stringBuffer);
    }

    newIdx = -1;
    n = 8;
    do {
        if (g_projectiles[n].ttl == 0) {
            newIdx = n;
        }
        n++;
    } while (n < 12);

    if (newIdx == -1) goto check_end;

    g_projectiles[newIdx].mapX = playerPlaneTacmapX;
    g_projectiles[newIdx].mapY = playerMapYNow;
    g_projectiles[newIdx].alt = g_playerViewAlt - 20;
    g_projectiles[newIdx].speed = (uint16)airspeed >> 11;
    newIdx = newIdx; /* needed to match */
    g_projectiles[newIdx].heading = g_ourHead;
    g_projectiles[newIdx].pitch = g_ourPitch;
    g_projectiles[newIdx].bank = g_ourRoll;

    g_projectiles[newIdx].ttl = (int16)(((int32)sams[spec].lockRange << (6 - (sams[spec].weaponClass == WCLASS_AIR_TO_GROUND ? 3 : 2))) * (int32)g_frameRateScaling / (int32)((sams[spec].maxSpeed >> 6) + 1)) + 6;

    newIdx = newIdx; /* needed to match */
    if (g_projectiles[newIdx].ttl <= 6) {
        g_projectiles[newIdx].ttl = 999;
    }

    g_projectiles[newIdx].specIdx = spec;
    g_projectiles[newIdx].weaponIdx = weaponIdx;
    g_projectiles[newIdx].targetLock = -1;

    if (spec != SAM_IDX_FFBOMB) {
        g_projectiles[newIdx].pitch -= 0x1000;
    } else {
        g_projectiles[newIdx].targetRef = computeLoftAngle() - 0x400;
        bombTargetIdx = g_groundTargetLock;
    }

    if (g_groundTargetLock >= 0 && sams[spec].weaponClass == WCLASS_AIR_TO_GROUND) {
        g_projectiles[newIdx].targetLock = g_groundTargetLock;
    }

    if (g_groundTargetLock >= 0 && sams[spec].weaponClass == WCLASS_ANTI_SHIP && (targetObjectTable[g_groundTargetLock].flags & TARGETF_BOAT)) {
        g_projectiles[newIdx].targetLock = g_groundTargetLock;
    }

    if (spec == SAM_IDX_RTBOMB) {
        g_projectiles[newIdx].pitch = (int16)0xc000;
        g_projectiles[newIdx].speed = 1;
    }

    firedMissileSlot = newIdx;
    strcpy(stringBuffer, missiles[weaponIdx].longName);
    strcat(stringBuffer, " fired");
    hudMessage(stringBuffer);

    makeSound(sams[spec].lockRange != 0 ? SOUND_MISSILE_FIRED : SOUND_BOMB_RELEASED, 2);

    scheduleEventCheck(newIdx, 1);

check_end:
    if (g_infoDisplayKind == PANEL_WEAPONS) {
        refreshActivePanel(PANEL_WEAPONS);
    }
end:;
}

// ==== seg000:0x8df4 ====
void testWorldPosVisible(int16 worldX, int16 worldY, int16 worldZ) {
    *(char *)&g_posVisibleFlag = 0;
    drawNearestTileObject((int32)worldX << 5, -((int32)worldY - 0x8000L) << 5, (int32)worldZ);
}
