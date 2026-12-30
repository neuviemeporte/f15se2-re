/* egthreat.c - enemy radar and missile sites, and enemy aircraft: detection, tracking, flying and launching */
#include "egcombat.h"
#include "egdata.h"
#include "egframe.h"
#include "egkeys.h"
#include "egmath.h"
#include "egdraw.h"
#include "egtacmap.h"
#include "egthreat.h"
#include "egtypes.h"
#include "egscope.h"
#include "log.h"
#include "const.h"
#include "comm.h"

#include <dos.h>
#include <stdlib.h>
#include <string.h>

/* Only written */
int16 prevHeading;
int16 pursuersNear;
/* How far the arc of a radar sweep reaches on the map */
int16 scopePingDist;
int16 scopeArcEndsAt;
int16 scopeArcStartEdge;
/* Never set, so always 0 */
int16 previousScopeRangeShown;
int16 siteIsRadar;

static int16 planeSpec;
static int16 pursuerCount;

/* Private helpers for this translation unit. */
void updateSiteTracking(int16 targetIdx);
void updateAircraftTracking(int16 objIdx);

void updateThreatSites() {
    int16 sweepRange, siteIdx;
    /* Never used. updateSiteTracking() has the same four in the same order */
    int16 sectorHeading;
    uint16 siteRange;
    int16 threatType, score;

    (void)sectorHeading;
    (void)siteRange;
    (void)threatType;
    (void)score;

    if ((scopeSweepTimer == 0 || previousScopeRangeShown != threatScopeRange) && cockpitVisible != 0) {
        if (scopeSweepTimer == 0 && leftScreenDisplayState == MAPMODE_MAP) {
            restoreMapPanelBothPages();
            scopeArcStartEdge = 0;
            scopeArcEndsAt = 0x100;
        }
    }

    for (siteIdx = 0; siteIdx < threatObjCount; siteIdx++) {
        if (targetObjectTable[siteIdx].threatType != 0 &&
            !(targetObjectTable[siteIdx].flags & TARGETF_DESTROYED) &&
            ((siteIdx * (frameTick >> 10) * 7 & 7) <= 7 ||
             targetObjectTable[siteIdx].use.radar.alertLevel != 0 ||
             (targetObjectTable[siteIdx].flags & TARGETF_NEUTRAL) != 0)) {
            targetObjectTable[siteIdx].use.radar.timer -= 1;
            if (targetObjectTable[siteIdx].use.radar.timer <= 0) {
                targetObjectTable[siteIdx].use.radar.timer =
                    (framesPerSecond << 8) /
                        ((targetObjectTable[siteIdx].use.radar.alertLevel >> 3) + 0x20) +
                    siteIdx / 2;
            }
            if (targetObjectTable[siteIdx].use.radar.timer == 4 && scopeSweepTimer < 0) {
                updateSiteTracking(siteIdx);
                targetObjectTable[siteIdx].flags |= TARGETF_UNUSED_SWEEP;
            }
        } else {
            targetObjectTable[siteIdx].flags &= ~TARGETF_UNUSED_SWEEP;
        }
    }

    if (commonInfo->gfxModeNum == 0) {
        arcLineColor = COLOR_BLACK;
    }

    if (leftScreenDisplayState == MAPMODE_MAP && scopeSweepTimer > 0 && cockpitVisible != 0 && scopePingDist > 1) {
        if (graphicsDetails != DETAIL_LOW && commonInfo->gfxModeNum != 0) {
            restoreMapPanelActivePage();
            sweepRange = (int16)((int32)clampRange(framesPerSecond - scopeSweepTimer, 1, framesPerSecond) * (int32)scopePingDist / (int32)framesPerSecond) << 6;
        } else {
            sweepRange = scopePingDist << 6;
            scopePingDist = 0;
        }
        if (arcLabelTarget >= 0) {
            drawMapRangeArc(targetObjectTable[arcLabelTarget].mapX,
                            targetObjectTable[arcLabelTarget].mapY,
                            sweepRange, arcLineColor, siteIsRadar,
                            scopeArcStartEdge, scopeArcEndsAt);
        }
    }

    scopeSweepTimer--;
}

void updateSiteTracking(int16 targetIdx) {
    int16 sectorHeading;
    uint16 siteRange;
    char reserved[20];
    /* Never used, probably for showing clampedRange, which nothing reads either */
    char rangeText[6];
    int16 clampedRange, threatType;
    /* relX and relY are never used, computeDetectionRange() has them before its score as well */
    int16 score, relX, relY;
    int16 missileIdx;

    (void)reserved;
    (void)rangeText;
    (void)relX;
    (void)relY;

    threatType = targetObjectTable[targetIdx].threatType;
    score = computeDetectionRange(targetObjectTable[targetIdx].mapX, targetObjectTable[targetIdx].mapY, 0, threatType, &sectorHeading, &siteRange);
    radarPingColor = COLOR_BLACK;
    if (score > 0) {
        clampedRange = score;
        if (clampedRange > 99) {
            clampedRange = 99;
        }
        radarPingColor = COLOR_RED;
        if (score + threatScopeRange > 50) {
            radarPingColor = COLOR_LIGHTRED;
        }
        if (score + threatScopeRange > 100) {
            radarPingColor = COLOR_YELLOW;
        }
        scopePingDist = score;
        scopeSweepTimer = framesPerSecond;
        arcLabelTarget = targetIdx;
        siteIsRadar = threatTypes[threatType].flags & 1;
        if (targetObjectTable[targetIdx].use.radar.alertLevel != 0) {
            scopeArcStartEdge = (sectorHeading >> 8) - 0x20;
            scopeArcEndsAt = (sectorHeading >> 8) + 0x20;
        }
        arcLineColor = radarPingColor;
        if (!(targetObjectTable[targetIdx].flags & TARGETF_UNUSED_REACHED)) {
            targetObjectTable[targetIdx].flags |= TARGETF_UNUSED_REACHED;
        }
    }
    if (score > siteRange) {
        targetObjectTable[targetIdx].use.radar.alertLevel += (difficultyTier + difficulty) * 32 + 32;
        if (targetObjectTable[targetIdx].use.radar.alertLevel > ALERT_MAX) {
            targetObjectTable[targetIdx].use.radar.alertLevel = ALERT_MAX;
        }
        if (!(targetObjectTable[targetIdx].flags & TARGETF_NEUTRAL) && decoys[0].ttl == 0 &&
            targetObjectTable[targetIdx].use.radar.alertLevel > 0x7f) {
            raiseAlert();
        }
        if (pursuersNear <= difficulty &&
            targetObjectTable[targetIdx].use.radar.alertLevel > ALERT_FIRE &&
            threatType != THREATTYPE_OTH &&
            nearestBaseRangeFound > 0x500 &&
            (uint16)(20 - difficulty * 3) < siteRange) {
            enemyWarningState++;
            if (targetObjectTable[targetIdx].use.radar.alertLevel >= 250) {
                missileIdx = (difficulty != 0) ? targetIdx % difficulty : 0;
                if (projectiles[missileIdx].ttl == 0 && weaponSpecs[threatType].lockRange > siteRange) {
                    projectiles[missileIdx].mapX = targetObjectTable[targetIdx].mapX + 8;
                    DEBUG_CHECK();
                    projectiles[missileIdx].mapY = targetObjectTable[targetIdx].mapY;
                    projectiles[missileIdx].alt = 0;
                    projectiles[missileIdx].speed = 1;
                    projectiles[missileIdx].heading = sectorHeading;
                    projectiles[missileIdx].pitch = 0x4000;
                    projectiles[missileIdx].ttl = (int16)((((int32)weaponSpecs[threatType].lockRange << 3) * (int32)framesPerSecond) / (int32)(weaponSpecs[threatType].maxSpeed >> 6));
                    projectiles[missileIdx].specIdx = threatType;
                    projectiles[missileIdx].targetRef = targetIdx;

                    buildTargetLabel(targetIdx);
                    strcat(stringBuffer, " firing ");
                    strcat(stringBuffer, weaponSpecs[threatType].name);
                    showTopMessage(stringBuffer);
                    makeSound(SOUND_ENEMY_LAUNCH, 2);
                    directorViewObject(targetIdx + VIEWOBJ_TARGET, 2);
                    commonInfo->enemyMissilesLaunched++;
                }
            }
        }
        targetObjectTable[targetIdx].flags |= TARGETF_TRACKING;
    } else {
        targetObjectTable[targetIdx].flags &= ~TARGETF_TRACKING;
        targetObjectTable[targetIdx].use.radar.alertLevel -= 0x10;
        if (targetObjectTable[targetIdx].use.radar.alertLevel < 0) {
            targetObjectTable[targetIdx].use.radar.alertLevel = 0;
        }
    }
}

uint16 computeDetectionRange(int16 threatX, int16 threatY, int16 threatAlt, int16 threatType, int16 *outBearing, uint16 *outRange) {
    int16 threatBearing;
    uint16 mapDist;
    int16 score, relX, relY;
    char reserved[4];

    (void)reserved;

    if (threatType == 0 || threatType == -1) {
        return 0;
    }
    relX = jetCoarsePosX - threatX;
    relY = jetCoarsePosY - threatY;
    mapDist = (uint16)rangeApprox(relX, relY) >> 6;
    threatBearing = computeBearing(relX, -relY);
    score = (threatTypes[threatType].dangerTier + difficulty * 2 + 3) * threatTypes[threatType].lethality / 16;
    score = score * ((scaledAltitude >> 6) + 0x40) >> 7;
    *outBearing = threatBearing;
    *outRange = mapDist;
    return score;
}

void raiseAlert(void) {
    int16 siteIdx;
    alertTimer = alertStateFrames;
    if (decoys[0].ttl != 0) {
        aimPointX = decoys[0].mapX;
        aimPointY = decoys[0].mapY;
    } else {
        aimPointX = jetCoarsePosX;
        aimPointY = jetCoarsePosY;
    }
    aimPointZ = scaledAltitude;
    prevHeading = ourHeading;
    unusedEventFrameA = 0xFF;
    for (siteIdx = 0; siteIdx < firstBaseIndex; siteIdx++) {
        if (targetObjectTable[siteIdx].threatType != 0) {
            targetObjectTable[siteIdx].use.radar.alertLevel = clampRange(targetObjectTable[siteIdx].use.radar.alertLevel, ((difficulty + difficultyTier) << 4) - 16, ALERT_MAX);
        }
    }
}

int16 computeThreatScore(void) {
    int16 siteIdx, threatType, score;
    score = 0;
    for (siteIdx = 0; siteIdx < threatObjCount; siteIdx++) {
        threatType = targetObjectTable[siteIdx].threatType;
        if (threatType != 0) {
            score += threatTypes[threatType].lethality * threatTypes[threatType].dangerTier * (difficulty + 2) / 64;
        }
    }
    score /= 100;
    return score;
}

int16 lastSpawnTick = 0;

void updateAircraft(void) {
    char stackGapAfterSmokeNum[2];
    int16 goalHeading, newPitch, relSector, viewBearing, skillTier, baseBearing;
    uint16 targetRange;
    char stackGapAfterLedDir[4];
    int16 ledDir, noseDir, siteNum, tgtIdx, fireTime, planeIdx, flownLen, mode, wantedCmd, leastScore, tgtX, routeX, tiltDelta, trackSlot, horizStep, vel, tgtY, routeY, smokeNum, tgtZ, fuelRadius;

    (void)stackGapAfterSmokeNum;
    (void)stackGapAfterLedDir;

    if ((frameTick & 1) == 0 && smokeSourceIdx == -1) {
        particles[(frameTick >> 1) & 7].mapX = 0;
    }

    tracerTrailList[((frameTick >> 2) & 3) + bulletEntryCount].mapX = 0;

    pursuersNear = pursuerCount;
    pursuerCount = 0;
    for (planeIdx = 0; planeIdx < mapPlanesNumber; planeIdx++) {
        if (mapPlaneList[planeIdx].flags & AIRCRAFTF_IN_USE) {
            planeSpec = mapPlaneList[planeIdx].spec;
            if ((mapPlaneList[planeIdx].flags & AIRCRAFTF_PRESENT) && mapPlaneList[planeIdx].speed != 0) {
                mode = FLIGHT_NONE;
                if (!(mapPlaneList[planeIdx].flags & AIRCRAFTF_RETURNING)) {
                    /* Alerted: go for the place where the player was last seen, or the decoy. */
                    if (alertTimer != 0 && (!(mapPlaneList[planeIdx].flags & (AIRCRAFTF_AWACS | AIRCRAFTF_ESCORT)) || alertTimer > escortsAlertTimerFloor)) {
                        tgtX = aimPointX;
                        tgtY = aimPointY;
                        tgtZ = aimPointZ;
                        mode = FLIGHT_ATTACK;
                        if (decoys[0].ttl != 0) {
                            tgtX = decoys[0].mapX;
                            tgtY = decoys[0].mapY;
                            tgtZ = clampRange(scaledAltitude, 1000, 30000);
                        }
                    } else {
                        mode = FLIGHT_PATROL;
                        if ((mapPlaneList[planeIdx].flags & AIRCRAFTF_ESCORT) && escortAircraftSlot != -1) {
                            tgtX = sinMul((planeIdx & 7) * 0x800 + mapPlaneList[escortAircraftSlot].heading - 0x1800,
                                          mapPlaneList[escortAircraftSlot].speed) +
                                   mapPlaneList[escortAircraftSlot].mapX;

                            tgtY = mapPlaneList[escortAircraftSlot].mapY -
                                   cosMul((planeIdx & 7) * 0x800 + mapPlaneList[escortAircraftSlot].heading - 0x1800,
                                          mapPlaneList[escortAircraftSlot].speed);

                            tgtZ = mapPlaneList[escortAircraftSlot].alt + (planeIdx & 7) * 0x40;
                        } else {
                            /* Now and then pick a new place to patrol, preferably in the direction of the player. */
                            if (!((planeIdx * 8 + missionFrameTick) & 0xbf) && !(mapPlaneList[planeIdx].flags & AIRCRAFTF_AWACS)) {
                                leastScore = 0x7fff;
                                viewBearing = computeBearing(jetCoarsePosX - mapPlaneList[planeIdx].mapX,
                                                             mapPlaneList[planeIdx].mapY - jetCoarsePosY);
                                for (siteNum = 0; siteNum < 8; siteNum++) {
                                    // BUGFIX: this can give mapObjTotal, one past the last target. It should probably be
                                    // randomRange(mapObjTotal - 1) + 1.
                                    tgtIdx = randomRange(mapObjTotal) + 1;
                                    if (!(targetObjectTable[tgtIdx].flags & TARGETF_FRIENDLY)) {
                                        baseBearing = computeBearing(targetObjectTable[tgtIdx].mapX - mapPlaneList[planeIdx].mapX,
                                                                     mapPlaneList[planeIdx].mapY - targetObjectTable[tgtIdx].mapY);
                                        if (abs(viewBearing - baseBearing) < leastScore) {
                                            leastScore = abs(viewBearing - baseBearing);
                                            mapPlaneList[planeIdx].destIdx = tgtIdx;
                                            if (0x4000 - difficulty * 0x1000 > leastScore) break;
                                        }
                                    }
                                }
                                if ((uint16)rangeApprox(jetCoarsePosX - mapPlaneList[planeIdx].mapX,
                                                        jetCoarsePosY - mapPlaneList[planeIdx].mapY) >>
                                        6 > 350 &&
                                    planeIdx != 0) {
                                    mapPlaneList[planeIdx].flags &= AIRCRAFTF_PERSISTENT;
                                    mapPlaneList[planeIdx].fuel = 0;
                                }
                            }

                            tgtIdx = mapPlaneList[planeIdx].destIdx;
                            tgtX = targetObjectTable[tgtIdx].mapX;
                            tgtY = targetObjectTable[tgtIdx].mapY;
                            tgtZ = clampRange(scaledAltitude + 1000, 5000, 20000);
                        }
                    }
                } else {
                    /* Returning: fly to a point off the end of the runway, then along it. */
                    tgtX = targetObjectTable[mapPlaneList[planeIdx].destIdx].mapX;
                    if (mapPlaneList[planeIdx].flags & AIRCRAFTF_APPROACH) {
                        tgtZ = mapPlaneList[planeIdx].mapX - tgtX;
                        tgtY = targetObjectTable[mapPlaneList[planeIdx].destIdx].mapY;
                        tgtX = tgtX - tgtZ * 2;
                        // BUGFIX: the distance is added to the flags before the test, so an aircraft can get the height
                        // for a carrier at an airbase, and the other way around. Only the flags should be tested.
                        tgtZ = ((targetObjectTable[mapPlaneList[planeIdx].destIdx].flags + abs(tgtZ)) & TARGETF_CARRIER)
                                   ? CARRIER_DECK_ALTITUDE + 12
                                   : 12;
                    } else {
                        tgtY = targetObjectTable[mapPlaneList[planeIdx].destIdx].mapY + startYDirection * 0x500;
                        tgtZ = rangeApprox(mapPlaneList[planeIdx].mapX - tgtX,
                                           mapPlaneList[planeIdx].mapY - tgtY) +
                               2000;
                    }
                    mode = FLIGHT_RETURN;
                }

                if (mode == FLIGHT_PATROL && (mapPlaneList[planeIdx].flags & AIRCRAFTF_TRACKING)) {
                    tgtX = jetCoarsePosX;
                    tgtY = jetCoarsePosY;
                    tgtZ = mapPlaneList[planeIdx].alt;
                }
                routeX = tgtX - mapPlaneList[planeIdx].mapX;
                routeY = tgtY - mapPlaneList[planeIdx].mapY;
                goalHeading = computeBearing(routeX, -routeY);
                targetRange = rangeApprox(routeX, routeY);
                newPitch = computeBearing((tgtZ - mapPlaneList[planeIdx].alt) >> WORLD_COORD_SHIFT, targetRange);
                newPitch = clampRange(newPitch, -0x2000, 0x1000);
                if (mode == FLIGHT_ATTACK && targetRange < 0x600) {
                    pursuerCount++;
                    if (targetRange < 0x400 && !(frameTick & 3) &&
                        abs(mapPlaneList[planeIdx].heading - goalHeading) < 0x800 &&
                        abs(mapPlaneList[planeIdx].pitch - newPitch) < 0x800) {
                        trackSlot = ((frameTick >> 2) & 3) + bulletEntryCount;
                        vel = 312 / framesPerSecond;
                        tracerTrailList[trackSlot].velZ = sinMul(-mapPlaneList[planeIdx].pitch, vel) << WORLD_COORD_SHIFT;
                        vel = cosMul(mapPlaneList[planeIdx].pitch, vel);
                        tracerTrailList[trackSlot].velX = sinMul(mapPlaneList[planeIdx].heading, vel);
                        tracerTrailList[trackSlot].velY = -cosMul(mapPlaneList[planeIdx].heading, vel);
                        tracerTrailList[trackSlot].mapX = mapPlaneList[planeIdx].mapX;
                        tracerTrailList[trackSlot].mapY = mapPlaneList[planeIdx].mapY;
                        tracerTrailList[trackSlot].alt = mapPlaneList[planeIdx].alt;
                    }

                    /* Dogfight: the maneuver depends on where the player is and which way both are heading. */
                    skillTier = clampRange((planeIdx & 3) + difficulty, 0, 2);
                    if (planeIdx == 0) skillTier = 1;
                    ledDir = mapPlaneList[planeIdx].heading;
                    if (abs(mapPlaneList[planeIdx].bank) < 0x4000) {
                        ledDir += mapPlaneList[planeIdx].bank >> 2;
                    }
                    relSector = (int16)(goalHeading - ledDir) >> 13 & 7;
                    ledDir = ourHeading;
                    if (abs(ourRoll) < 0x4000) {
                        ledDir += ourRoll >> 1;
                    }
                    noseDir = (((mapPlaneList[planeIdx].heading - ledDir) >> 13) + 4) & 7;
                    wantedCmd = (maneuverTable[skillTier][relSector][noseDir] & 0xf) << 12;
                    if (maneuverTable[skillTier][relSector][noseDir] == MANEUVER_LOOP_UP) {
                        newPitch = 0x6000;
                        wantedCmd = (((frameTick >> 8) & 8) - 4) * 0x1000;
                    }
                    if (maneuverTable[skillTier][relSector][noseDir] == MANEUVER_LOOP_DOWN) {
                        newPitch = (int16)0xa000;
                        wantedCmd = (4 - ((frameTick >> 8) & 8)) * 0x1000;
                    }
                    if (newPitch == (int16)0xa000 && 3000 - (mapPlaneList[planeIdx].pitch >> 3) > mapPlaneList[planeIdx].alt) {
                        newPitch = mapPlaneList[planeIdx].pitch + 0x1000;
                    }
                    if (abs(mapPlaneList[planeIdx].bank) > 0x4000) {
                        newPitch = wantedCmd = 0;
                    }
                } else {
                    wantedCmd = clampRange(goalHeading - mapPlaneList[planeIdx].heading, -0x3000, 0x3000) << 1;
                    if (mode == FLIGHT_ATTACK && difficulty + 1 <= pursuersNear) {
                        wantedCmd = 0x3000;
                    }
                }

                if (mode == FLIGHT_ATTACK && (targetObjectTable[landingBaseIndex].flags & TARGETF_FRIENDLY) && nearestBaseRangeFound < 0x780) {
                    wantedCmd = 0x3000;
                }

                /* Bank, turn and pitch within what the type can do. */
                wantedCmd = clampRange(wantedCmd, -aircraftTypes[planeSpec].maneuverability * 0x1000,
                                       aircraftTypes[planeSpec].maneuverability * 0x1000);
                wantedCmd = clampRange(wantedCmd - mapPlaneList[planeIdx].bank,
                                       -aircraftTypes[planeSpec].maneuverability * 256,
                                       aircraftTypes[planeSpec].maneuverability * 256);

                if (mapPlaneList[planeIdx].flags & AIRCRAFTF_TAKEOFF) {
                    if (mapPlaneList[planeIdx].speed < 150) {
                        mapPlaneList[planeIdx].pitch = 0;
                    } else {
                        mapPlaneList[planeIdx].pitch += 0x100;
                    }
                    wantedCmd = 0;
                    if (mapPlaneList[planeIdx].speed < aircraftTypes[planeSpec].maxSpeed) {
                        mapPlaneList[planeIdx].speed += 60 / framesPerSecond;
                    } else if (mapPlaneList[planeIdx].alt > 300) {
                        mapPlaneList[planeIdx].flags &= ~AIRCRAFTF_TAKEOFF;
                    }
                }

                if (mapPlaneList[planeIdx].flags & (AIRCRAFTF_NEAR_MISS | AIRCRAFTF_SHOT_DOWN)) {
                    wantedCmd = 0x400;
                }

                if ((planeIdx & 3) == (frameTick & 3)) {
                    testInsideObject(mapPlaneList[planeIdx].mapX,
                                     mapPlaneList[planeIdx].mapY,
                                     mapPlaneList[planeIdx].alt);
                    if (insideObjectCount.lo != 0) {
                        mapPlaneList[planeIdx].flags |= AIRCRAFTF_PULL_UP;
                    } else {
                        mapPlaneList[planeIdx].flags &= ~AIRCRAFTF_PULL_UP;
                    }
                }

                if (mapPlaneList[planeIdx].flags & AIRCRAFTF_PULL_UP) {
                    newPitch = 0x3000;
                }

                if (missionFrameTick < 10) {
                    wantedCmd >>= 2;
                }

                mapPlaneList[planeIdx].bank += (wantedCmd * (difficulty + 2)) / framesPerSecond;
                mapPlaneList[planeIdx].heading += (mapPlaneList[planeIdx].bank >> 3) / framesPerSecond;

                tiltDelta = newPitch - mapPlaneList[planeIdx].pitch;
                if (mapPlaneList[planeIdx].flags & AIRCRAFTF_SHOT_DOWN) {
                    tiltDelta = -0x200;
                    if (!(frameTick & 3)) {
                        smokeNum = (frameTick >> 1) & 7;
                        particles[smokeNum].mapX = mapPlaneList[planeIdx].mapX;
                        DEBUG_CHECK();
                        particles[smokeNum].mapY = mapPlaneList[planeIdx].mapY;
                        particles[smokeNum].alt = mapPlaneList[planeIdx].alt;
                        particles[smokeNum].spin = randomRange(32) << 11;
                        smokeParticleSlot = smokeNum;
                    }
                }

                if (mapPlaneList[planeIdx].pitch < 0 &&
                    200 - sinMul(mapPlaneList[planeIdx].pitch, 2000) > mapPlaneList[planeIdx].alt &&
                    (mapPlaneList[planeIdx].flags & (AIRCRAFTF_SHOT_DOWN | AIRCRAFTF_APPROACH)) == 0) {
                    tiltDelta = 0x400;
                }

                tiltDelta = clampRange(tiltDelta, -0x400, 0x400);
                mapPlaneList[planeIdx].pitch += (tiltDelta << 2) / framesPerSecond;
                if (abs(mapPlaneList[planeIdx].pitch) > 0x4000) {
                    mapPlaneList[planeIdx].heading += BEARING_SOUTH;
                    mapPlaneList[planeIdx].bank += 0x8000;
                    mapPlaneList[planeIdx].pitch = (int16)0x8000 - mapPlaneList[planeIdx].pitch;
                }

                mapPlaneList[planeIdx].flags &= ~AIRCRAFTF_NEAR_MISS;

                flownLen = (uint32)(uint16)(0x8000 - mapPlaneList[planeIdx].pitch / 2) * mapPlaneList[planeIdx].speed >> 14;
                flownLen -= abs(sinMul(mapPlaneList[planeIdx].bank, flownLen)) >> 1;
                flownLen = flownLen * 4 / framesPerSecond;
                flownLen >>= 2;

                horizStep = cosMul(mapPlaneList[planeIdx].pitch, flownLen);

                mapPlaneList[planeIdx].worldX += (int32)sinMul(mapPlaneList[planeIdx].heading, horizStep);
                mapPlaneList[planeIdx].worldY -= (int32)cosMul(mapPlaneList[planeIdx].heading, horizStep);

                mapPlaneList[planeIdx].alt += sinMul(mapPlaneList[planeIdx].pitch, flownLen);

                mapPlaneList[planeIdx].mapX = (int16)(mapPlaneList[planeIdx].worldX >> WORLD_COORD_SHIFT);
                mapPlaneList[planeIdx].mapY = (int16)(mapPlaneList[planeIdx].worldY >> WORLD_COORD_SHIFT);

                if (mapPlaneList[planeIdx].alt > 30000) {
                    DEBUG_CHECK();
                    mapPlaneList[planeIdx].pitch = 0;
                }

                if (mapPlaneList[planeIdx].alt < 0) {
                    mapPlaneList[planeIdx].flags &= (planeIdx != 0) ? AIRCRAFTF_PERSISTENT : 0;
                    recentBlastSiteXPos = mapPlaneList[planeIdx].mapX;
                    recentBlastSiteYPos = mapPlaneList[planeIdx].mapY;
                    recentBlastSiteZPos = mapPlaneList[planeIdx].alt;
                    detonationAnimTimer = -8;
                    if (planeIdx == airTargetLock) {
                        airTargetLock = -1;
                    }
                }

                if (targetRange < 0x10 && mode == FLIGHT_RETURN) {
                    if (mapPlaneList[planeIdx].flags & AIRCRAFTF_APPROACH) {
                        mapPlaneList[planeIdx].flags |= AIRCRAFTF_LANDED;
                    } else {
                        mapPlaneList[planeIdx].flags |= AIRCRAFTF_APPROACH;
                    }
                }

                /* Roll out on the runway, then free the slot. The landing base's own aircraft take off again. */
                if (mapPlaneList[planeIdx].flags & AIRCRAFTF_LANDED) {
                    mapPlaneList[planeIdx].bank = mapPlaneList[planeIdx].pitch = 0;
                    mapPlaneList[planeIdx].heading = (startYDirection == 1) ? BEARING_NORTH : (int16)BEARING_SOUTH;
                    mapPlaneList[planeIdx].alt = (targetObjectTable[landingBaseIndex].flags & TARGETF_CARRIER) ? CARRIER_DECK_ALTITUDE + 12 : 12;
                    if (mapPlaneList[planeIdx].speed > 0) {
                        mapPlaneList[planeIdx].speed -= 120 / framesPerSecond;
                    } else {
                        mapPlaneList[planeIdx].flags &= AIRCRAFTF_PERSISTENT;
                        if (planeIdx == 0 && targetData[0].missionType >= MISSION_AIRBASE_5) {
                            mapPlaneList[planeIdx].flags = 0;
                        }
                    }
                    if (planeIdx >= mapPlanesNumber - LANDING_BASE_AIRCRAFT && mapPlaneList[planeIdx].speed < 100) {
                        mapPlaneList[planeIdx].flags &= AIRCRAFTF_PERSISTENT;
                        mapPlaneList[planeIdx].flags |= AIRCRAFTF_PRESENT | AIRCRAFTF_RETURNING | AIRCRAFTF_TAKEOFF;
                    }
                }

                /* Low on fuel: return to the nearest enemy airfield. */
                if (--mapPlaneList[planeIdx].fuel == 0) {
                    mapPlaneList[planeIdx].flags |= AIRCRAFTF_RETURNING;
                    leastScore = 0x7fff;
                    for (siteNum = FIRST_REAL_ITEM; siteNum < firstBaseIndex; siteNum++) {
                        if ((targetObjectTable[siteNum].flags & (TARGETF_AIRFIELD | TARGETF_NEUTRAL)) == TARGETF_AIRFIELD) {
                            smokeNum = rangeApprox(mapPlaneList[planeIdx].mapX - targetObjectTable[siteNum].mapX,
                                                   mapPlaneList[planeIdx].mapY - targetObjectTable[siteNum].mapY);
                            if (smokeNum < leastScore) {
                                mapPlaneList[planeIdx].destIdx = siteNum;
                                leastScore = smokeNum;
                            }
                        }
                    }
                }

                mapPlaneList[planeIdx].terrainColor = readMapPixelColor(
                    mapPlaneList[planeIdx].mapX,
                    mapPlaneList[planeIdx].mapY);

                if (mapPlaneList[planeIdx].flags & AIRCRAFTF_PRESENT) {
                    fireTime = ((planeIdx & 8) >> 3) + (planeIdx & 7) * 2;
                    if (frameTick % (framesPerSecond << 4) == fireTime * framesPerSecond &&
                        !(mapPlaneList[planeIdx].flags & AIRCRAFTF_SHOT_DOWN)) {
                        updateAircraftTracking(planeIdx);
                    }
                }
            } else {
                /* Free slot: launch an aircraft from an airfield within range of the alert. */
                if ((planeIdx & 7) == ((missionFrameTick >> 4) & 7) &&
                    planeIdx < mapPlanesNumber - LANDING_BASE_AIRCRAFT &&
                    planeIdx != 0 &&
                    224 / (difficulty + 2) < missionFrameTick - lastSpawnTick) {
                    tgtIdx = randomRange(firstBaseIndex);
                    if ((alertTimer != 0 || (mapPlaneList[planeIdx].flags & AIRCRAFTF_PATROL)) &&
                        (targetObjectTable[tgtIdx].flags & (TARGETF_AIRFIELD | TARGETF_DESTROYED | TARGETF_NEUTRAL)) == TARGETF_AIRFIELD &&
                        mapPlaneList[planeIdx].spec == targetObjectTable[tgtIdx].use.airfield.aircraftType &&
                        difficulty * 2 >= pursuersNear) {
                        routeX = aimPointX - targetObjectTable[tgtIdx].mapX;
                        routeY = aimPointY - targetObjectTable[tgtIdx].mapY;
                        targetRange = (uint16)rangeApprox(routeX, routeY) >> 6;
                        fuelRadius = aircraftTypes[planeSpec].range;
                        if (fuelRadius / 2 > targetRange) {
                            lastSpawnTick = missionFrameTick;
                            launchAircraft(planeIdx, tgtIdx);
                            directorViewObject(planeIdx + VIEWOBJ_AIRCRAFT, 2);
                        }
                    }
                }
            }
        }
    }
}

void updateAircraftTracking(int16 objIdx) {
    /* The same locals as in updateSiteTracking(), but only that one sets clampedRange */
    int16 threatBearing;
    uint16 acqRange;
    char reserved[8], rangeText[4];
    int16 clampedRange, threatType;
    /* relX, relY and relZ are never used, see updateSiteTracking() */
    int16 score, relX, relY, relZ;
    int16 missileIdx;

    (void)reserved;
    (void)rangeText;
    (void)clampedRange;
    (void)relX;
    (void)relY;
    (void)relZ;

    threatType = aircraftTypes[planeSpec].radarType;

    score = computeDetectionRange(
        mapPlaneList[objIdx].mapX,
        mapPlaneList[objIdx].mapY,
        mapPlaneList[objIdx].alt,
        threatType,
        &threatBearing, &acqRange);

    radarPingColor = COLOR_RED;

    if (score > acqRange) {
        /* close enough — increment heat */
        mapPlaneList[objIdx].lockLevel += ((difficultyTier + difficulty) * 16 + 0x20) >> ((ownAircraftFlags & 0x10) != 0);

        if (mapPlaneList[objIdx].lockLevel > ALERT_FIRE) {
            enemyWarningState++;
            mapPlaneList[objIdx].flags |= AIRCRAFTF_DETECTED_PLAYER;
            raiseAlert();

            missileIdx = objIdx % (difficulty + 1);

            if (difficulty * 2 >= pursuersNear &&
                projectiles[missileIdx].ttl == 0 &&
                acqRange > 8 &&
                abs(threatBearing - mapPlaneList[objIdx].heading) < 0x1800) {

                threatType = mapPlaneList[objIdx].weaponType;

                if (weaponSpecs[threatType].lockRange > (acqRange >> 1) &&
                    (uint16)(0x10 - difficulty * 3) < acqRange &&
                    acqRange < 0x1000 &&
                    threatType != 0) {
                    /* launch the missile */
                    projectiles[missileIdx].mapX = mapPlaneList[objIdx].mapX;
                    projectiles[missileIdx].mapY = mapPlaneList[objIdx].mapY;
                    DEBUG_CHECK();
                    projectiles[missileIdx].alt = mapPlaneList[objIdx].alt - 25;
                    projectiles[missileIdx].speed = weaponSpecs[threatType].maxSpeed >> 6;
                    projectiles[missileIdx].heading = mapPlaneList[objIdx].heading;
                    projectiles[missileIdx].pitch = mapPlaneList[objIdx].pitch - 0x400;
                    projectiles[missileIdx].bank = mapPlaneList[objIdx].bank;
                    projectiles[missileIdx].ttl = (int16)((((int32)weaponSpecs[threatType].lockRange << 3) * (int32)framesPerSecond) / (int32)projectiles[missileIdx].speed);
                    projectiles[missileIdx].specIdx = threatType;
                    DEBUG_CHECK();
                    projectiles[missileIdx].targetRef = -objIdx;

                    strcpy(stringBuffer, weaponSpecs[threatType].name);
                    strcat(stringBuffer, " fired by ");
                    strcat(stringBuffer, aircraftTypes[planeSpec].name);
                    showTopMessage(stringBuffer);

                    makeSound(SOUND_ENEMY_LAUNCH, 2);
                    commonInfo->enemyMissilesLaunched++;
                    directorViewObject(objIdx + VIEWOBJ_AIRCRAFT, 2);

                    if (randomRange(4) == 0) {
                        mapPlaneList[objIdx].flags |= AIRCRAFTF_RETURNING;
                    }
                }
            }
        }
        mapPlaneList[objIdx].flags |= AIRCRAFTF_TRACKING;
    } else {
        mapPlaneList[objIdx].flags &= ~AIRCRAFTF_TRACKING;
        mapPlaneList[objIdx].lockLevel -= 0x20;
    }

    mapPlaneList[objIdx].lockLevel =
        clampRange(mapPlaneList[objIdx].lockLevel, 0, ALERT_MAX);
}

void launchAircraft(int16 slot, int16 baseIdx) {
    int16 spec;

    spec = mapPlaneList[slot].spec;
    mapPlaneList[slot].heading = (startYDirection == 1) ? BEARING_NORTH : (int16)BEARING_SOUTH;
    if (targetObjectTable[baseIdx].flags & TARGETF_CARRIER) {
        mapPlaneList[slot].mapX = startYDirection * 3 + targetObjectTable[baseIdx].mapX;
        mapPlaneList[slot].mapY = targetObjectTable[baseIdx].mapY - startYDirection * 12;
        mapPlaneList[slot].alt = CARRIER_DECK_ALTITUDE + 12;
        mapPlaneList[slot].speed = 100;
        mapPlaneList[slot].heading += -0x400;
    } else {
        mapPlaneList[slot].mapX = targetObjectTable[baseIdx].mapX;
        mapPlaneList[slot].mapY = 30 * startYDirection + targetObjectTable[baseIdx].mapY;
        mapPlaneList[slot].alt = 12;
        mapPlaneList[slot].speed = 10;
    }
    mapPlaneList[slot].worldX = (int32)(uint16)mapPlaneList[slot].mapX << WORLD_COORD_SHIFT;
    mapPlaneList[slot].worldY = (int32)(uint16)mapPlaneList[slot].mapY << WORLD_COORD_SHIFT;
    mapPlaneList[slot].pitch = 0;
    mapPlaneList[slot].bank = 0;
    mapPlaneList[slot].flags |= AIRCRAFTF_IN_USE | AIRCRAFTF_PRESENT | AIRCRAFTF_TAKEOFF;
    mapPlaneList[slot].destIdx = baseIdx;
    mapPlaneList[slot].fuel = (int16)(((int32)aircraftTypes[spec].range << 11) * (int32)framesPerSecond / (int32)aircraftTypes[spec].maxSpeed);
    mapPlaneList[slot].terrainColor = readMapPixelColor(targetObjectTable[baseIdx].mapX, targetObjectTable[baseIdx].mapY);
    if (escortAircraftSlot == -1) {
        mapPlaneList[slot].flags &= ~AIRCRAFTF_ESCORT;
    }
    buildTargetLabel(baseIdx);
    strcat(stringBuffer, " - ");
    strcat(stringBuffer, aircraftTypes[mapPlaneList[slot].spec].name);
    strcat(stringBuffer, " taking off");
    if (slot < mapPlanesNumber - LANDING_BASE_AIRCRAFT) {
        showTopMessage(stringBuffer);
    }
}
