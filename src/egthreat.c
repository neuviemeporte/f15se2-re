// seg000 non-debug code (/Gs, no /Zi)
// Functions whose block scheduling only matches when compiled without /Zi.
#include "egcombat.h"
#include "egdata.h"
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

static int16 g_threatSpec;
static int16 g_activeThreatCount;

/* Private helpers for this translation unit. */
void fireGroundThreat(int16 targetIdx);
void fireAirThreat(int16 objIdx);

// ==== seg000:0x6172 ====
void updateThreatSites() {
    int16 arcRange, siteIdx, unusedL;
    char unused[4];
    int16 unusedJ;

    (void)unusedL;
    (void)unused;
    (void)unusedJ;

    if ((g_scopeSweepTimer == 0 || g_prevScopeZoom != g_threatScopeRange) && g_hudVisible != 0) {
        if (g_scopeSweepTimer == 0 && g_leftMfdDisplayPage == MAPMODE_MAP) {
            restoreScopePanel();
            g_ringScopeBegin = 0;
            g_threatScopeRingEndAngle = 0x100;
        }
    }

    for (siteIdx = 0; siteIdx < threatObjCount; siteIdx++) {
        if (targetObjectTable[siteIdx].active != 0 &&
            !(targetObjectTable[siteIdx].flags & TARGETF_DESTROYED) &&
            ((siteIdx * (frameTick >> 10) * 7 & 7) <= 7 ||
             targetObjectTable[siteIdx].alertLevel != 0 ||
             (targetObjectTable[siteIdx].flags & TARGETF_NEUTRAL) != 0)) {
            targetObjectTable[siteIdx].threatTimer -= 1;
            if (targetObjectTable[siteIdx].threatTimer <= 0) {
                targetObjectTable[siteIdx].threatTimer =
                    ((int16)(char)g_frameRateScaling << 8) /
                        ((targetObjectTable[siteIdx].alertLevel >> 3) + 0x20) +
                    siteIdx / 2;
            }
            if (targetObjectTable[siteIdx].threatTimer == 4 && g_scopeSweepTimer < 0) {
                fireGroundThreat(siteIdx);
                targetObjectTable[siteIdx].flags |= 0x02;
            }
        } else {
            targetObjectTable[siteIdx].flags &= ~0x02;
        }
    }

    if (commonInfo->gfxModeNum == 0) {
        g_scopeLineColor = 0;
    }

    if (g_leftMfdDisplayPage == MAPMODE_MAP && g_scopeSweepTimer > 0 && g_hudVisible != 0 && g_scopeRangeArcDistance > 1) {
        if (g_currentDetailValue != DETAIL_LOW && commonInfo->gfxModeNum != 0) {
            captureScopePanel();
            arcRange = (int16)((int32)clampRange(g_frameRateScaling - g_scopeSweepTimer, 1, g_frameRateScaling) * (int32)g_scopeRangeArcDistance / (int32)g_frameRateScaling) << 6;
        } else {
            arcRange = g_scopeRangeArcDistance << 6;
            g_scopeRangeArcDistance = 0;
        }
        if (arcLabelTarget >= 0) {
            drawMapRangeArc(targetObjectTable[arcLabelTarget].mapX,
                            targetObjectTable[arcLabelTarget].mapY,
                            arcRange, g_scopeLineColor, threatRadarMode,
                            g_ringScopeBegin, g_threatScopeRingEndAngle);
        }
    }

    g_scopeSweepTimer--;
}

void fireGroundThreat(int16 targetIdx) {
    int16 sectorHeading[11];
    uint16 siteRange[4];
    int16 clampedRange, threatType;
    char unusedG[4];
    int16 score, missileIdx;

    (void)unusedG;

    threatType = targetObjectTable[targetIdx].active;
    score = computeThreatRangeBearing(targetObjectTable[targetIdx].mapX, targetObjectTable[targetIdx].mapY, 0, threatType, sectorHeading, (int16 *)siteRange);
    g_threatToneLevel = 0;
    if (score > 0) {
        clampedRange = score;
        if (clampedRange > 99) {
            clampedRange = 99;
        }
        g_threatToneLevel = 4;
        if (score + g_threatScopeRange > 50) {
            g_threatToneLevel = 12;
        }
        if (score + g_threatScopeRange > 100) {
            g_threatToneLevel = 14;
        }
        g_scopeRangeArcDistance = score;
        g_scopeSweepTimer = g_frameRateScaling;
        arcLabelTarget = targetIdx;
        threatRadarMode = g_threatTypes[threatType].flags & 1;
        if (targetObjectTable[targetIdx].alertLevel != 0) {
            g_ringScopeBegin = (sectorHeading[0] >> 8) - 0x20;
            g_threatScopeRingEndAngle = (sectorHeading[0] >> 8) + 0x20;
        }
        g_scopeLineColor = g_threatToneLevel;
        if (!(*(uint8 *)&targetObjectTable[targetIdx].flags & 4)) {
            *(uint8 *)&targetObjectTable[targetIdx].flags |= 4;
        }
    }
    if (score > siteRange[0]) {
        targetObjectTable[targetIdx].alertLevel += (g_difficultyTier + g_difficulty) * 32 + 32;
        if (targetObjectTable[targetIdx].alertLevel > 255) {
            targetObjectTable[targetIdx].alertLevel = 255;
        }
        if (!(targetObjectTable[targetIdx].flags & TARGETF_NEUTRAL) && mapEvents[0].ttl == 0 &&
            targetObjectTable[targetIdx].alertLevel > 0x7f) {
            updateThreatAlert();
        }
        if (g_enemyAircraftCount <= g_difficulty) {
            if (targetObjectTable[targetIdx].alertLevel > 0xc0) {
                if (threatType != 21) {
                    if (g_friendlyBaseDistance > 0x500) {
                        if ((uint16) - (g_difficulty * 3 - 20) < siteRange[0]) {
                            enemyWarningState++;
                            if (targetObjectTable[targetIdx].alertLevel >= 250) {
                                missileIdx = (g_difficulty != 0) ? targetIdx % g_difficulty : 0;
                                if (g_projectiles[missileIdx].ttl == 0) {
                                    if (sams[threatType].lockRange > (uint16)siteRange[0]) {
                                        threatType = threatType; /* needed to match */
                                        g_projectiles[missileIdx].mapX = targetObjectTable[targetIdx].mapX + 8;
                                        missileIdx = missileIdx; /* needed to match */
                                        targetIdx = targetIdx;   /* needed to match */
                                        g_projectiles[missileIdx].mapY = targetObjectTable[targetIdx].mapY;
                                        g_projectiles[missileIdx].alt = 0;
                                        g_projectiles[missileIdx].speed = 1;
                                        g_projectiles[missileIdx].heading = sectorHeading[0];
                                        g_projectiles[missileIdx].pitch = 0x4000;
                                        g_projectiles[missileIdx].ttl = (int16)((((int32)sams[threatType].lockRange << 3) * (int32)g_frameRateScaling) / (int32)(sams[threatType].maxSpeed >> 6));
                                        g_projectiles[missileIdx].specIdx = threatType;
                                        g_projectiles[missileIdx].targetRef = targetIdx;

                                        placeString(targetIdx);
                                        strcat(stringBuffer, " firing ");
                                        strcat(stringBuffer, (char *)&sams[threatType]);
                                        hudMessage(stringBuffer);
                                        makeSound(SOUND_ENEMY_LAUNCH, 2);
                                        scheduleEventCheck(targetIdx + VIEWOBJ_TARGET, 2);
                                        commonInfo->restartFlag++;
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
        *(uint8 *)&targetObjectTable[targetIdx].flags |= TARGETF_TRACKING;
    } else {
        *(uint8 *)&targetObjectTable[targetIdx].flags &= ~TARGETF_TRACKING;
        targetObjectTable[targetIdx].alertLevel -= 0x10;
        if (targetObjectTable[targetIdx].alertLevel < 0) {
            targetObjectTable[targetIdx].alertLevel = 0;
        }
    }
}

// ==== seg000:0x660e ====
int16 computeThreatRangeBearing(int16 threatX, int16 threatY, int16 threatAlt, int16 threatType, int16 *outBearing, int16 *outRange) {
    int16 threatBearing, deltaX, mapDist, deltaY;
    uint16 score;
    char unusedL[4];

    (void)unusedL;

    if (threatType == 0 || threatType == -1) {
        return 0;
    }
    deltaX = playerPlaneTacmapX - threatX;
    deltaY = playerMapYNow - threatY;
    mapDist = (uint16)rangeApprox(deltaX, deltaY) >> 6;
    threatBearing = computeBearing(deltaX, -deltaY);
    score = (score = (g_threatTypes[threatType].dangerTier + g_difficulty * 2 + 3) * g_threatTypes[threatType].lethality / 16) * (((uint16)g_playerViewAlt >> 6) + 0x40) >> 7;
    *outBearing = threatBearing;
    *outRange = mapDist;
    return score;
}

// ==== seg000:0x66be ====
void updateThreatAlert(void) {
    int16 siteIdx;
    g_threatActiveTimer = g_dangerWarningFrames;
    if (mapEvents[0].ttl != 0) {
        aimPointX = mapEvents[0].mapX;
        aimPointY = mapEvents[0].mapY;
    } else {
        aimPointX = playerPlaneTacmapX;
        aimPointY = playerMapYNow;
    }
    aimPointZ = g_playerViewAlt;
    threatRefHeadNow = g_ourHead;
    g_unusedFlagHistoryA = 0xFF;
    for (siteIdx = 0; siteIdx < firstBaseIndex; siteIdx++) {
        if (targetObjectTable[siteIdx].active != 0) {
            targetObjectTable[siteIdx].alertLevel = clampRange(targetObjectTable[siteIdx].alertLevel, ((g_difficulty + g_difficultyTier) << 4) - 16, 0xFF);
        }
    }
}

// ==== seg000:0x6742 ====
int16 computeThreatScore(void) {
    int16 siteIdx, threatType, score;
    score = 0;
    for (siteIdx = 0; siteIdx < threatObjCount; siteIdx++) {
        threatType = targetObjectTable[siteIdx].active;
        if (threatType != 0) {
            score += g_threatTypes[threatType].lethality * g_threatTypes[threatType].dangerTier * (g_difficulty + 2) / 64;
        }
    }
    score /= 100;
    return score;
}

int16 g_lastSpawnTick = 0;

// ==== seg000:0x67b4 ====
void updateObjects(void) {
    int16 goalHeading, newPitch, relSector, viewBearing, skillTier, baseBearing, targetRange;
    char unused[4];
    int16 ledDir, noseDir, siteNum, tgtIdx, fireTime, planeIdx, flownLen, mode, wantedCmd, leastScore, tgtX, routeX, tiltDelta, trackSlot, horizStep, vel, tgtY, routeY, smokeNum, tgtZ, fuelRadius;

    (void)unused;

    if ((frameTick & 1) == 0 && g_smokeSourceIdx == -1) {
        g_particles[(frameTick >> 1) & 7].posX = 0;
    }

    tracerTrailList[((frameTick >> 2) & 3) + bulletEntryCount].posX = 0;

    g_enemyAircraftCount = g_activeThreatCount;
    g_activeThreatCount = 0;
    for (planeIdx = 0; planeIdx < mapPlanesNumber; planeIdx++) {
        if (mapPlaneList[planeIdx].flags.b[0] & AIRCRAFTF_IN_USE) {
            g_threatSpec = mapPlaneList[planeIdx].spec;
            if ((mapPlaneList[planeIdx].flags.b[0] & AIRCRAFTF_PRESENT) && mapPlaneList[planeIdx].speed != 0) {
                mode = 0;
                if (!(mapPlaneList[planeIdx].flags.b[0] & AIRCRAFTF_RETURNING)) {
                    /* Alerted: go for the place where the player was last seen, or the decoy. */
                    if (g_threatActiveTimer != 0 && (!((mapPlaneList[planeIdx].flags.w) & (AIRCRAFTF_AWACS | AIRCRAFTF_ESCORT)) || g_threatActiveTimer > g_samShowTtl)) {
                        tgtX = aimPointX;
                        tgtY = aimPointY;
                        tgtZ = aimPointZ;
                        mode = 1;
                        if (mapEvents[0].ttl != 0) goto padlock_target;
                        goto got_target;
                    }

                    mode = 3;
                    if ((mapPlaneList[planeIdx].flags.w) & AIRCRAFTF_ESCORT) {
                        if (g_padlockAircraft != -1) {
                            tgtX = sinMul((planeIdx & 7) * 0x800 + mapPlaneList[g_padlockAircraft].heading.w - 0x1800,
                                          mapPlaneList[g_padlockAircraft].speed) +
                                   mapPlaneList[g_padlockAircraft].posX;

                            tgtY = mapPlaneList[g_padlockAircraft].posY -
                                   cosMul((planeIdx & 7) * 0x800 + mapPlaneList[g_padlockAircraft].heading.w - 0x1800,
                                          mapPlaneList[g_padlockAircraft].speed);

                            tgtZ = mapPlaneList[g_padlockAircraft].alt + (planeIdx & 7) * 0x40;
                            goto set_target_alt;
                        }
                    }

                    /* Now and then pick a new place to patrol, preferably in the direction of the player. */
                    if (((uint8)planeIdx * 8 + (uint8)missionFrameTick) & 0xbf) goto after_retarget;
                    if (!(mapPlaneList[planeIdx].flags.b[0] & AIRCRAFTF_AWACS)) {
                        leastScore = 0x7fff;
                        viewBearing = computeBearing(playerPlaneTacmapX - mapPlaneList[planeIdx].posX,
                                                     mapPlaneList[planeIdx].posY - playerMapYNow);
                        for (siteNum = 0; siteNum < 8; siteNum++) {
                            // BUGFIX: this can give mapObjTotal, one past the last target. It should probably be
                            // randomRange(mapObjTotal - 1) + 1.
                            tgtIdx = randomRange(mapObjTotal) + 1;
                            if (!(targetObjectTable[tgtIdx].flags & TARGETF_FRIENDLY)) {
                                baseBearing = computeBearing(targetObjectTable[tgtIdx].mapX - mapPlaneList[planeIdx].posX,
                                                             mapPlaneList[planeIdx].posY - targetObjectTable[tgtIdx].mapY);
                                if (abs(viewBearing - baseBearing) < leastScore) {
                                    leastScore = abs(viewBearing - baseBearing);
                                    mapPlaneList[planeIdx].objType = tgtIdx;
                                    if (-(g_difficulty * 0x1000 - 0x4000) > leastScore) break;
                                }
                            }
                        }
                        if ((uint16)rangeApprox(playerPlaneTacmapX - mapPlaneList[planeIdx].posX,
                                                playerMapYNow - mapPlaneList[planeIdx].posY) >>
                                6 > 350 &&
                            planeIdx != 0) {
                            (mapPlaneList[planeIdx].flags.w) &= AIRCRAFTF_PERSISTENT;
                            mapPlaneList[planeIdx].timer = 0;
                        }
                    }

                after_retarget:
                    tgtIdx = mapPlaneList[planeIdx].objType;
                    tgtX = targetObjectTable[tgtIdx].mapX;
                    tgtY = targetObjectTable[tgtIdx].mapY;
                    tgtZ = clampRange(g_playerViewAlt + 1000, 5000, 20000);
                set_target_alt:
                    tgtZ = tgtZ; /* needed to match */
                    goto got_target;
                padlock_target:
                    tgtX = mapEvents[0].mapX;
                    tgtY = mapEvents[0].mapY;
                    tgtZ = clampRange(g_playerViewAlt, 1000, 30000);
                    goto got_target;
                }

                /* Returning: fly to a point off the end of the runway, then along it. */
                tgtX = targetObjectTable[mapPlaneList[planeIdx].objType].mapX;
                if ((mapPlaneList[planeIdx].flags.w) & AIRCRAFTF_APPROACH) {
                    tgtZ = mapPlaneList[planeIdx].posX - tgtX;
                    tgtY = targetObjectTable[mapPlaneList[planeIdx].objType].mapY;
                    tgtX = tgtX - tgtZ * 2;
                    tgtZ = ((targetObjectTable[mapPlaneList[planeIdx].objType].flags + abs(tgtZ)) & TARGETF_CARRIER)
                               ? 140
                               : 12;
                } else {
                    tgtY = targetObjectTable[mapPlaneList[planeIdx].objType].mapY + g_takeoffNorthDir * 0x500;
                    tgtZ = rangeApprox(mapPlaneList[planeIdx].posX - tgtX,
                                       mapPlaneList[planeIdx].posY - tgtY) +
                           2000;
                }
                mode = 2;

            got_target:
                if (mode == 3 && (mapPlaneList[planeIdx].flags.b[0] & AIRCRAFTF_TRACKING)) {
                    tgtX = playerPlaneTacmapX;
                    tgtY = playerMapYNow;
                    tgtZ = mapPlaneList[planeIdx].alt;
                }
                routeX = tgtX - mapPlaneList[planeIdx].posX;
                routeY = tgtY - mapPlaneList[planeIdx].posY;
                goalHeading = computeBearing(routeX, -routeY);
                targetRange = rangeApprox(routeX, routeY);
                newPitch = computeBearing((tgtZ - mapPlaneList[planeIdx].alt) >> 5, targetRange);
                newPitch = clampRange(newPitch, -0x2000, 0x1000);
                if (mode == 1 && (uint16)targetRange < 0x600) {
                    g_activeThreatCount++;
                    if ((uint16)targetRange >= 0x400) goto after_missile_table;
                    if (frameTick & 3) goto after_missile_table;
                    if (abs(mapPlaneList[planeIdx].heading.w - goalHeading) >= 0x800) goto after_missile_table;
                    if (abs(mapPlaneList[planeIdx].pitch - newPitch) >= 0x800) goto after_missile_table;

                    trackSlot = ((frameTick >> 2) & 3) + bulletEntryCount;
                    vel = 312 / g_frameRateScaling;
                    tracerTrailList[trackSlot].velZ = sinMul(-mapPlaneList[planeIdx].pitch, vel) << 5;
                    vel = cosMul(mapPlaneList[planeIdx].pitch, vel);
                    tracerTrailList[trackSlot].velX = sinMul(mapPlaneList[planeIdx].heading.w, vel);
                    tracerTrailList[trackSlot].velY = -cosMul(mapPlaneList[planeIdx].heading.w, vel);
                    tracerTrailList[trackSlot].posX = mapPlaneList[planeIdx].posX;
                    tracerTrailList[trackSlot].posY = mapPlaneList[planeIdx].posY;
                    tracerTrailList[trackSlot].alt = mapPlaneList[planeIdx].alt;

                after_missile_table:
                    /* Dogfight: the maneuver depends on where the player is and which way both are heading. */
                    skillTier = clampRange((planeIdx & 3) + g_difficulty, 0, 2);
                    if (planeIdx == 0) skillTier = 1;
                    ledDir = mapPlaneList[planeIdx].heading.w;
                    if (abs(mapPlaneList[planeIdx].bank.w) < 0x4000) {
                        ledDir += mapPlaneList[planeIdx].bank.w >> 2;
                    }
                    relSector = (int16)(goalHeading - ledDir) >> 13 & 7;
                    ledDir = g_ourHead;
                    if (abs(g_ourRoll) < 0x4000) {
                        ledDir += (int16)g_ourRoll >> 1;
                    }
                    noseDir = (((mapPlaneList[planeIdx].heading.w - ledDir) >> 13) + 4) & 7;
                    {
                        register int16 maneuver;
                        maneuver = g_maneuverTable[skillTier][relSector][noseDir];
                        wantedCmd = (maneuver & 0xf) << 12;
                        if (maneuver == 0x100) {
                            newPitch = 0x6000;
                            wantedCmd = ((frameTick >> 8) & 8) * 0x1000 - 0x4000;
                        }
                    }
                    if (g_maneuverTable[skillTier][relSector][noseDir] == 0x200) {
                        newPitch = (int16)0xa000;
                        wantedCmd = (((frameTick >> 8) & 8) - 4) * -0x1000;
                    }
                    if (newPitch == (int16)0xa000) {
                        if (-((mapPlaneList[planeIdx].pitch >> 3) - 3000) > mapPlaneList[planeIdx].alt) {
                            newPitch = mapPlaneList[planeIdx].pitch + 0x1000;
                        }
                    }
                    if (abs(mapPlaneList[planeIdx].bank.w) > 0x4000) {
                        newPitch = wantedCmd = 0;
                    }
                    goto after_accel;
                }

                wantedCmd = clampRange(goalHeading - mapPlaneList[planeIdx].heading.w, -0x3000, 0x3000) << 1;
                if (mode == 1 && g_difficulty + 1 <= g_enemyAircraftCount) {
                    wantedCmd = 0x3000;
                }

            after_accel:
                if (mode == 1 && (targetObjectTable[landingBaseIndex].flags & TARGETF_FRIENDLY) && g_friendlyBaseDistance < 0x780) {
                    wantedCmd = 0x3000;
                }

                /* Bank, turn and pitch within what the type can do. */
                wantedCmd = clampRange(wantedCmd, -aircraftTypes[g_threatSpec].maneuverability * 0x1000,
                                       aircraftTypes[g_threatSpec].maneuverability * 0x1000);
                wantedCmd = clampRange(wantedCmd - mapPlaneList[planeIdx].bank.w,
                                       -aircraftTypes[g_threatSpec].maneuverability * 256,
                                       aircraftTypes[g_threatSpec].maneuverability * 256);

                if ((mapPlaneList[planeIdx].flags.w) & AIRCRAFTF_TAKEOFF) {
                    if (mapPlaneList[planeIdx].speed < 150) {
                        mapPlaneList[planeIdx].pitch = 0;
                    } else {
                        mapPlaneList[planeIdx].pitch += 0x100;
                    }
                    wantedCmd = 0;
                    if (mapPlaneList[planeIdx].speed < aircraftTypes[g_threatSpec].maxSpeed) {
                        mapPlaneList[planeIdx].speed += 60 / g_frameRateScaling;
                    } else if (mapPlaneList[planeIdx].alt > 300) {
                        mapPlaneList[planeIdx].flags.b[1] &= ~(AIRCRAFTF_TAKEOFF >> 8);
                    }
                }

                if (mapPlaneList[planeIdx].flags.b[0] & (AIRCRAFTF_NEAR_MISS | AIRCRAFTF_SHOT_DOWN)) {
                    wantedCmd = 0x400;
                }

                if (((uint8)planeIdx & 3) == (frameTick & 3)) {
                    testWorldPosVisible(mapPlaneList[planeIdx].posX,
                                        mapPlaneList[planeIdx].posY,
                                        mapPlaneList[planeIdx].alt);
                    if (*(int8 *)&g_posVisibleFlag != 0) {
                        mapPlaneList[planeIdx].flags.b[1] |= AIRCRAFTF_PULL_UP >> 8;
                    } else {
                        mapPlaneList[planeIdx].flags.b[1] &= ~(AIRCRAFTF_PULL_UP >> 8);
                    }
                }

                if ((mapPlaneList[planeIdx].flags.w) & AIRCRAFTF_PULL_UP) {
                    newPitch = 0x3000;
                }

                if (missionFrameTick < 10) {
                    wantedCmd >>= 2;
                }

                {
                    register int16 u = planeIdx * (int16)sizeof(struct SimObject);
                    mapPlaneList[planeIdx].bank.w += (wantedCmd * (g_difficulty + 2)) / g_frameRateScaling;
                    mapPlaneList[planeIdx].heading.w += (mapPlaneList[planeIdx].bank.w >> 3) / g_frameRateScaling;

                    tiltDelta = newPitch - mapPlaneList[planeIdx].pitch;
                    if (!(mapPlaneList[planeIdx].flags.b[0] & AIRCRAFTF_SHOT_DOWN)) goto no_smoke;
                    tiltDelta = -0x200;
                    if (frameTick & 3) goto no_smoke;
                    smokeNum = (frameTick >> 1) & 7;
                    g_particles[smokeNum].posX = *(int16 *)((char *)mapPlaneList + u + 2);
                }
                {
                    register int16 t = smokeNum * (int16)sizeof(struct Particle);
                    register int16 v = planeIdx * (int16)sizeof(struct SimObject);
                    /* g_particles[smokeNum] via register offset t: idiomatic g_particles[smokeNum].posX
                       recomputes the offset and shifts register allocation (verify mismatch). */
                    *(int16 *)((char *)g_particles + t + 2) = *(int16 *)((char *)mapPlaneList + v + 4);
                    *(int16 *)((char *)g_particles + t + 4) = *(int16 *)((char *)mapPlaneList + v + 6);
                    *(int16 *)((char *)g_particles + t + 6) = randomRange(32) << 11;
                    g_smokeParticleSlot = smokeNum;
                }
            no_smoke:

                if (mapPlaneList[planeIdx].pitch < 0 &&
                    -(sinMul(mapPlaneList[planeIdx].pitch, 2000) - 200) > mapPlaneList[planeIdx].alt &&
                    ((mapPlaneList[planeIdx].flags.w) & (AIRCRAFTF_SHOT_DOWN | AIRCRAFTF_APPROACH)) == 0) {
                    tiltDelta = 0x400;
                }

                tiltDelta = clampRange(tiltDelta, -0x400, 0x400);
                mapPlaneList[planeIdx].pitch += (tiltDelta << 2) / g_frameRateScaling;
                if (abs(mapPlaneList[planeIdx].pitch) > 0x4000) {
                    mapPlaneList[planeIdx].heading.b[1] += (char)0x80;
                    mapPlaneList[planeIdx].bank.b[1] += (char)0x80;
                    mapPlaneList[planeIdx].pitch = (int16)0x8000 - mapPlaneList[planeIdx].pitch;
                }

                mapPlaneList[planeIdx].flags.b[0] &= ~AIRCRAFTF_NEAR_MISS;

                flownLen = (int16)((uint32)(uint16)(-(mapPlaneList[planeIdx].pitch / 2 + (int16)0x8000)) * (int32)mapPlaneList[planeIdx].speed >> 14);
                flownLen -= abs(sinMul(mapPlaneList[planeIdx].bank.w, flownLen)) >> 1;
                flownLen = flownLen * 4 / g_frameRateScaling;
                flownLen >>= 2;

                horizStep = cosMul(mapPlaneList[planeIdx].pitch, flownLen);

                mapPlaneList[planeIdx].worldX += (int32)sinMul(mapPlaneList[planeIdx].heading.w, horizStep);
                mapPlaneList[planeIdx].worldY -= (int32)cosMul(mapPlaneList[planeIdx].heading.w, horizStep);

                mapPlaneList[planeIdx].alt += sinMul(mapPlaneList[planeIdx].pitch, flownLen);

                mapPlaneList[planeIdx].posX = (int16)(mapPlaneList[planeIdx].worldX >> 5);
                mapPlaneList[planeIdx].posY = (int16)(mapPlaneList[planeIdx].worldY >> 5);

                if (mapPlaneList[planeIdx].alt <= 30000) goto alt_ok;
                mapPlaneList[planeIdx].pitch = 0;
            alt_ok:

                if (mapPlaneList[planeIdx].alt < 0) {
                    (mapPlaneList[planeIdx].flags.w) &= (planeIdx != 0) ? 0x1c1 : 0;
                    ourHitGridX = mapPlaneList[planeIdx].posX;
                    g_lastHitSitePosY = mapPlaneList[planeIdx].posY;
                    g_hitSiteAlt = mapPlaneList[planeIdx].alt;
                    explosionShakeTimer = -8;
                    if (planeIdx == g_airTargetLock) {
                        g_airTargetLock = -1;
                    }
                }

                if ((uint16)targetRange < 0x10 && mode == 2) {
                    if ((mapPlaneList[planeIdx].flags.w) & AIRCRAFTF_APPROACH) {
                        (mapPlaneList[planeIdx].flags.w) |= AIRCRAFTF_LANDED;
                    } else {
                        (mapPlaneList[planeIdx].flags.w) |= AIRCRAFTF_APPROACH;
                    }
                }

                /* Roll out on the runway, then free the slot. The landing base's own aircraft take off again. */
                if ((mapPlaneList[planeIdx].flags.w) & AIRCRAFTF_LANDED) {
                    mapPlaneList[planeIdx].bank.w = mapPlaneList[planeIdx].pitch = 0;
                    mapPlaneList[planeIdx].heading.w = (g_takeoffNorthDir == 1) ? 0 : (int16)0x8000;
                    mapPlaneList[planeIdx].alt = (targetObjectTable[landingBaseIndex].flags & TARGETF_CARRIER) ? 140 : 12;
                    if (mapPlaneList[planeIdx].speed > 0) {
                        mapPlaneList[planeIdx].speed -= 120 / g_frameRateScaling;
                    } else {
                        (mapPlaneList[planeIdx].flags.w) &= AIRCRAFTF_PERSISTENT;
                        if (planeIdx == 0 && targetData[0].state >= 5) {
                            (mapPlaneList[planeIdx].flags.w) = 0;
                        }
                    }
                    if (planeIdx >= mapPlanesNumber - 4 && mapPlaneList[planeIdx].speed < 100) {
                        (mapPlaneList[planeIdx].flags.w) &= AIRCRAFTF_PERSISTENT;
                        (mapPlaneList[planeIdx].flags.w) |= AIRCRAFTF_PRESENT | AIRCRAFTF_RETURNING | AIRCRAFTF_TAKEOFF;
                    }
                }

                /* Low on fuel: return to the nearest enemy airfield. */
                if (--mapPlaneList[planeIdx].timer == 0) {
                    mapPlaneList[planeIdx].flags.b[0] |= AIRCRAFTF_RETURNING;
                    leastScore = 0x7fff;
                    for (siteNum = 3; siteNum < firstBaseIndex; siteNum++) {
                        if ((targetObjectTable[siteNum].flags & (TARGETF_AIRFIELD | TARGETF_NEUTRAL)) == TARGETF_AIRFIELD) {
                            smokeNum = rangeApprox(mapPlaneList[planeIdx].posX - targetObjectTable[siteNum].mapX,
                                                   mapPlaneList[planeIdx].posY - targetObjectTable[siteNum].mapY);
                            if (smokeNum < leastScore) {
                                mapPlaneList[planeIdx].objType = siteNum;
                                leastScore = smokeNum;
                            }
                        }
                    }
                }

                mapPlaneList[planeIdx].terrainColor = readMapPixelColor(
                    mapPlaneList[planeIdx].posX,
                    mapPlaneList[planeIdx].posY);

                if ((mapPlaneList[planeIdx].flags.b[0] & AIRCRAFTF_PRESENT) &&
                    (fireTime = (((uint8)planeIdx & 8) >> 3) + (planeIdx & 7) * 2,
                     frameTick % (g_frameRateScaling << 4) == fireTime * g_frameRateScaling) &&
                    !(mapPlaneList[planeIdx].flags.b[0] & AIRCRAFTF_SHOT_DOWN)) {
                    fireAirThreat(planeIdx);
                }
            } else {
                /* Free slot: launch an aircraft from an airfield within range of the alert. */
                if (((uint8)planeIdx & 7) == (((uint8)(missionFrameTick >> 4)) & 7)) {
                    if (planeIdx < mapPlanesNumber - 4) {
                        if (planeIdx != 0) {
                            if (224 / (g_difficulty + 2) < missionFrameTick - g_lastSpawnTick) {
                                tgtIdx = randomRange(firstBaseIndex);
                                if (g_threatActiveTimer != 0 || (mapPlaneList[planeIdx].flags.b[0] & AIRCRAFTF_PATROL)) {
                                    if ((targetObjectTable[tgtIdx].flags & (TARGETF_AIRFIELD | TARGETF_DESTROYED | TARGETF_NEUTRAL)) == TARGETF_AIRFIELD) {
                                        if (mapPlaneList[planeIdx].spec == targetObjectTable[tgtIdx].alertLevel) {
                                            if (g_difficulty * 2 >= g_enemyAircraftCount) {
                                                routeX = aimPointX - targetObjectTable[tgtIdx].mapX;
                                                routeY = aimPointY - targetObjectTable[tgtIdx].mapY;
                                                targetRange = (uint16)rangeApprox(routeX, routeY) >> 6;
                                                fuelRadius = aircraftTypes[g_threatSpec].range;
                                                if ((uint16)(fuelRadius / 2) > (uint16)targetRange) {
                                                    g_lastSpawnTick = missionFrameTick;
                                                    spawnEnemyAircraft(planeIdx, tgtIdx);
                                                    scheduleEventCheck(planeIdx + VIEWOBJ_AIRCRAFT, 2);
                                                }
                                            }
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }
}

// ==== seg000:0x7594 ====
void fireAirThreat(int16 objIdx) {
    char unusedL0[4];
    uint16 acqRange;
    int16 idx, missileSlot, range, threatBearing;
    char unusedL[8];
    int16 unused;
    char unusedG[4];
    int16 unusedJ;

    (void)unusedL;
    (void)unusedL0;
    (void)unused;
    (void)unusedG;
    (void)unusedJ;

    idx = aircraftTypes[g_threatSpec].modelId;

    range = computeThreatRangeBearing(
        mapPlaneList[objIdx].posX,
        mapPlaneList[objIdx].posY,
        mapPlaneList[objIdx].alt,
        idx,
        &threatBearing, (int16 *)&acqRange);

    g_threatToneLevel = 4;

    if ((uint16)range > acqRange) {
        /* close enough — increment heat */
        mapPlaneList[objIdx].damage += ((g_difficultyTier + g_difficulty) * 16 + 0x20) >> ((ownAircraftFlags & 0x10) != 0);

        if (mapPlaneList[objIdx].damage > 0xc0) {
            enemyWarningState++;
            mapPlaneList[objIdx].flags.b[1] |= AIRCRAFTF_DETECTED_PLAYER >> 8;
            updateThreatAlert();

            missileSlot = objIdx % (g_difficulty + 1);

            if (g_difficulty * 2 >= g_enemyAircraftCount &&
                g_projectiles[missileSlot].ttl == 0 &&
                acqRange > 8 &&
                abs(threatBearing - mapPlaneList[objIdx].heading.w) < 0x1800) {

                idx = mapPlaneList[objIdx].weaponType;

                if (sams[idx].lockRange > (acqRange >> 1)) {
                    if ((uint16)(-(g_difficulty * 3 - 0x10)) < acqRange) {
                        if (acqRange < 0x1000) {
                            if (idx != 0) {

                                /* launch the missile */
                                g_projectiles[missileSlot].mapX = mapPlaneList[objIdx].posX;
                                g_projectiles[missileSlot].mapY = mapPlaneList[objIdx].posY;
                                do { /* the block only makes the compiler calculate the addresses again */
                                    g_projectiles[missileSlot].alt = mapPlaneList[objIdx].alt - 25;
                                    g_projectiles[missileSlot].speed = sams[idx].maxSpeed >> 6;
                                    g_projectiles[missileSlot].heading = mapPlaneList[objIdx].heading.w;
                                    g_projectiles[missileSlot].pitch = mapPlaneList[objIdx].pitch - 0x400;
                                    g_projectiles[missileSlot].bank = mapPlaneList[objIdx].bank.w;
                                    g_projectiles[missileSlot].ttl = (int16)((((int32)sams[idx].lockRange << 3) * (int32)g_frameRateScaling) / (int32)g_projectiles[missileSlot].speed);
                                    g_projectiles[missileSlot].specIdx = idx;
                                } while (0);
                                g_projectiles[missileSlot].targetRef = -objIdx;

                                strcpy(stringBuffer, sams[idx].name);
                                strcat(stringBuffer, " fired by ");
                                strcat(stringBuffer, aircraftTypes[g_threatSpec].name);
                                hudMessage(stringBuffer);

                                makeSound(SOUND_ENEMY_LAUNCH, 2);
                                commonInfo->restartFlag++;
                                scheduleEventCheck(objIdx + VIEWOBJ_AIRCRAFT, 2);

                                if (randomRange(4) == 0) {
                                    mapPlaneList[objIdx].flags.b[0] |= AIRCRAFTF_RETURNING;
                                }
                            }
                        }
                    }
                }
            }
        }
        mapPlaneList[objIdx].flags.b[0] |= AIRCRAFTF_TRACKING;
    } else {
        mapPlaneList[objIdx].flags.b[0] &= ~AIRCRAFTF_TRACKING;
        mapPlaneList[objIdx].damage -= 0x20;
    }

    mapPlaneList[objIdx].damage =
        clampRange(mapPlaneList[objIdx].damage, 0, 0xff);
}

// ==== seg000:0x783A ====
void spawnEnemyAircraft(int16 slot, int16 objType) {
    int16 spec;

    spec = mapPlaneList[slot].spec;
    mapPlaneList[slot].heading.w = (g_takeoffNorthDir == 1) ? 0 : (int16)0x8000;
    if (targetObjectTable[objType].flags & TARGETF_CARRIER) {
        mapPlaneList[slot].posX = g_takeoffNorthDir * 3 + targetObjectTable[objType].mapX;
        mapPlaneList[slot].posY = targetObjectTable[objType].mapY - g_takeoffNorthDir * 12;
        mapPlaneList[slot].alt = 140;
        mapPlaneList[slot].speed = 100;
        mapPlaneList[slot].heading.b[1] += 0xfc;
    } else {
        mapPlaneList[slot].posX = targetObjectTable[objType].mapX;
        mapPlaneList[slot].posY = 30 * g_takeoffNorthDir + targetObjectTable[objType].mapY;
        mapPlaneList[slot].alt = 12;
        mapPlaneList[slot].speed = 10;
    }
    mapPlaneList[slot].worldX = (int32)(uint16)mapPlaneList[slot].posX << 5;
    mapPlaneList[slot].worldY = (int32)(uint16)mapPlaneList[slot].posY << 5;
    mapPlaneList[slot].pitch = 0;
    mapPlaneList[slot].bank.w = 0;
    mapPlaneList[slot].flags.w |= AIRCRAFTF_IN_USE | AIRCRAFTF_PRESENT | AIRCRAFTF_TAKEOFF;
    mapPlaneList[slot].objType = objType;
    mapPlaneList[slot].timer = (int16)(((int32)aircraftTypes[spec].range << 11) * (int32)g_frameRateScaling / (int32)aircraftTypes[spec].maxSpeed);
    mapPlaneList[slot].terrainColor = readMapPixelColor(targetObjectTable[objType].mapX, targetObjectTable[objType].mapY);
    if (g_padlockAircraft == -1) {
        mapPlaneList[slot].flags.b[1] &= ~(AIRCRAFTF_ESCORT >> 8);
    }
    placeString(objType);
    strcat(stringBuffer, " - ");
    strcat(stringBuffer, aircraftTypes[mapPlaneList[slot].spec].name);
    strcat(stringBuffer, " taking off");
    if (slot < mapPlanesNumber - 4) {
        hudMessage(stringBuffer);
    }
}
