/* egtarget.c — target lock, HUD overlay, world->HUD projection and range/bearing helpers */
#include "eg3dmap.h"
#include "eg3dview.h"
#include "egcode.h"
#include "egcombat.h"
#ifndef BUGFIX
#define G_PLAYERVIEWALT_UNSIGNED /* this TU views g_playerViewAlt as uint16 */
#endif
#include "egdata.h"
#include "egflight.h"
#include "egframe.h"
#include "egmath.h"
#include "egtacmap.h"
#include "egtarget.h"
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
#include <memory.h>

static int16 g_lockToneFlag;
static int16 targetRange;
static int16 g_projX;
static int16 g_targetBearing;
static int16 g_prevKillMarker;
static int16 g_leadDist;
static int16 g_axisStickInput1;

int16 unusedTargetState[2] = {0, 0};
int16 g_unusedHudFlag = 0;

/* Private helpers for this translation unit. */
int32 rotateVectorComponent(int16 axis, int16 vecX, int16 vecY, int16 vecZ);
void drawTargetBox(int16, int16, int16, int16);
void drawMissileLock(void);
void drawTargetLabel(const char *, int16, int16);
void buildRangeString(int16 rangeRaw);

void updateTargetLock(void) {
    int16 depthShift, unusedO00, candNo, targetScore;
    char unusedJ[6];
    int16 deckAltitude, unusedO0;
    char unusedL[14], unusedO[8];
    int16 maxRange;
    char unused[6];
    int16 best;

    (void)unusedL;
    (void)unusedO;
    (void)unusedO00;
    (void)unused;
    (void)unusedJ;

    unusedO0 = 0;

    /* The target view draws the player's plane here instead of further down. */
    if (g_cameraViewKind == VIEW_TARGET) {
        drawWorldObject(6, (int32)g_playerWorldX, 0x01000000L - g_playerPlaneWorldNorth,
                        g_playerViewAlt + 0x10, g_ourHead, g_ourPitch, g_ourRoll, 2);
    }

    if (g_missileTonePause != 0) {
        g_missileTonePause--;
    }

    /* Select a ground target: searches when there is no lock or the next one was asked for (bit 0x80),
       and renews an automatic lock every 16th step. */
    if (((g_groundTargetLock & 0x80) || (!(frameTick & 0x0f) && g_aamLockOnFlag == 0)) &&
        g_infoDisplayKind == PANEL_TRACKCAM && g_missileTonePause == 0 &&
        g_activeWeaponId != WEAPONTYPE_AIR_TO_AIR && !(g_cameraViewKind & VIEWF_EXTERNAL)) {
        if (!(g_groundTargetLock & 0x80)) {
            g_groundTargetLock = best = -1;
        }

        maxRange = 100 << (6 - (uint8)g_nightMode);

        if (g_groundTargetLock != -1) {
            candNo = g_groundTargetLock - 0x80;
            targetScore = computeMapTargetRange(candNo) - 1;
            if (targetObjectTable[candNo].active != 0) {
                targetScore -= 0x280;
            }
            if (candNo < 3) {
                targetScore -= 0x0a00;
            }
            if (abs((int16)(g_ourHead + g_viewDirectionOffset - g_targetBearing)) > 0x2000) {
                targetScore = -32000;
            } else {
                g_aamLockOnFlag = 1;
            }
        } else {
            g_aamLockOnFlag = 0;
            targetScore = -32000;
        }

        best = -1;
        for (candNo = 1; candNo < mapObjTotal; candNo++) {
            computeMapTargetRange(candNo);
            if (abs((int16)(g_ourHead + g_viewDirectionOffset - g_targetBearing)) < 0x1800 &&
                candNo + 0x80 != g_groundTargetLock && !(targetObjectTable[candNo].flags & TARGETF_DESTROYED)) {
                if (targetObjectTable[candNo].active != 0) {
                    targetRange -= 0x280;
                }
                if (candNo == targetData[0].targetIndex || candNo == targetData[1].targetIndex) {
                    targetRange -= 0x0a00;
                }
                if (maxRange > targetRange && targetScore < targetRange) {
                    best = candNo;
                    maxRange = targetRange;
                }
            }
        }

        if (best & 0x80) {
            if (g_groundTargetLock == -1) {
                g_missileTonePause = 4;
            } else {
                g_groundTargetLock = -1;
            }
        } else {
            g_groundTargetLock = best;
            g_lockedTargetWasKilled = 0;
        }
    }

    /* Smoke */
    for (candNo = 0; candNo < 8; candNo++) {
        if (g_particles[candNo].posX != 0) {
            projectWorldToHud(g_particles[candNo].posX,
                              g_particles[candNo].posY,
                              g_particles[candNo].alt);
            if (g_pointDepth < 0 && g_pointDepth > -0x100) {
                drawWorldObject(
                    (uint8)(((uint8)g_smokeParticleSlot - (uint8)candNo) & 7) < 4 ? 3 : 17,
                    (int32)(uint16)g_particles[candNo].posX << 5,
                    (int32)(uint16)g_particles[candNo].posY << 5,
                    g_particles[candNo].alt, 0,
                    g_particles[candNo].spin, 0, 0);
            }
        }
    }

    /* Select an air target and draw the aircraft */
    maxRange = 0x4b << (6 - (uint8)g_nightMode);

    depthShift = (g_hudVisible != 0 && (uint16)(g_friendlyBaseDistance + g_playerViewAlt) > 1500) ? 1 : 0;
    if (g_hudVisible != 0 && (uint16)(g_friendlyBaseDistance + g_playerViewAlt) > 4000) {
        depthShift = 2;
    }

    /* Asked for the next target: only look further away than the current one */
    if ((g_airTargetLock & 0x80) && g_airTargetLock != -1) {
        candNo = g_airTargetLock - 0x80;
        targetScore = computeTargetBearing(mapPlaneList[candNo].posX, mapPlaneList[candNo].posY, 1);
        if (abs((int16)(g_ourHead + g_viewDirectionOffset - g_targetBearing)) > 0x2000) {
            targetScore = 0;
        }
    } else {
        targetScore = 0;
    }

    best = -1;
    for (candNo = 0; candNo < mapPlanesNumber; candNo++) {
        if ((mapPlaneList[candNo].flags & AIRCRAFTF_PRESENT) &&
            (computeSimObjectRange(candNo) < 4800 || g_directorMode != 0)) {
            if (maxRange > targetRange && targetScore < targetRange && !(g_cameraViewKind & VIEWF_EXTERNAL) &&
                !(mapPlaneList[candNo].flags & AIRCRAFTF_SHOT_DOWN) &&
                mapPlaneList[candNo].speed != 0) {
                computeTargetBearing(mapPlaneList[candNo].posX, mapPlaneList[candNo].posY, 1);
                if (abs((int16)(g_ourHead + g_viewDirectionOffset - g_targetBearing)) < 0x2000) {
                    maxRange = targetRange;
                    best = candNo;
                }
            }

            projectWorldToHud(mapPlaneList[candNo].posX, mapPlaneList[candNo].posY, mapPlaneList[candNo].alt);

            if (g_pointDepth < 0) {
                g_pointDepth >>= depthShift;

                if (g_pointDepth > -0x20) {
                    if (mapPlaneList[candNo].alt < 999 && g_nightMode == 0) {
                        deckAltitude = 0;
                        if ((targetObjectTable[landingBaseIndex].flags & TARGETF_CARRIER) &&
                            abs(mapPlaneList[candNo].posX - targetObjectTable[landingBaseIndex].mapX) < landingSizeX >> 5 &&
                            abs(mapPlaneList[candNo].posY - targetObjectTable[landingBaseIndex].mapY) < g_runwayRangeY >> 5) {
                            deckAltitude = 0x80;
                        }
                        if (g_playerViewAlt != 0x80 || deckAltitude == 0x80) {
                            drawWorldObject(5, mapPlaneList[candNo].worldX, mapPlaneList[candNo].worldY,
                                            deckAltitude, mapPlaneList[candNo].heading, 0, 0,
                                            2 - signOf(depthShift));
                        }
                    }

                    /* Draw the target */
                    drawWorldObject(
                        (&aircraftTypes[mapPlaneList[candNo].spec].viewModelId)[(g_pointDepth > -0x10) ? 0 : 1],
                        mapPlaneList[candNo].worldX, mapPlaneList[candNo].worldY, mapPlaneList[candNo].alt,
                        mapPlaneList[candNo].heading, mapPlaneList[candNo].pitch,
                        mapPlaneList[candNo].bank, 2 - depthShift);
                } else {
                    setDrawColor(COLOR_WHITE);
                    drawViewportLine(vtxScratch.vproj.x.lo, vtxScratch.vproj.y.lo, vtxScratch.vproj.x.lo, vtxScratch.vproj.y.lo);
                }
            }
        }
    }

    if (best != -1) {
        g_airTargetLock = best;
        g_lockedTargetWasKilled = 0;
    }
    if (g_airTargetLock & 0x80) {
        g_airTargetLock = -1;
    }

    /* Missiles and bombs */
    for (candNo = 0; candNo < 12; candNo++) {
        if (g_projectiles[candNo].ttl != 0) {
            projectWorldToHud(g_projectiles[candNo].mapX, g_projectiles[candNo].mapY, g_projectiles[candNo].alt);

            if (vtxScratch.vproj.x.lo != -1) {
                if (g_pointDepth > -0x20) {
                    drawWorldObject(sams[g_projectiles[candNo].specIdx].modelId,
                                    (int32)g_projectiles[candNo].mapX << 5,
                                    (int32)g_projectiles[candNo].mapY << 5,
                                    g_projectiles[candNo].alt,
                                    g_projectiles[candNo].heading, g_projectiles[candNo].pitch,
                                    g_projectiles[candNo].bank + 0x2000,
                                    ((g_cameraViewKind & VIEWF_EXTERNAL) && g_cameraViewKind != VIEW_TARGET) ? 3 : 1);
                } else {
                    setDrawColor(candNo < 8 ? COLOR_LIGHTRED : COLOR_FLAMING);
                    drawViewportLine(vtxScratch.vproj.x.lo, vtxScratch.vproj.y.lo, vtxScratch.vproj.x.lo, vtxScratch.vproj.y.lo);
                }
            }
        }
    }

    /* The falling wreck */
    if (shotDownPosAlt > 0) {
        projectWorldToHud(g_shotDownMapX, g_shotDownMapY, shotDownPosAlt);
        if (g_pointDepth < 0 && g_pointDepth > -0x100) {
            drawWorldObject(14,
                            (int32)(uint16)g_shotDownMapX << 5,
                            (int32)(uint16)g_shotDownMapY << 5,
                            shotDownPosAlt, 0, 0, 0,
                            g_currentWreckFallVel > 0 ? 4 : 3);
        }
    }

    /* The player's aircraft and its shadow */
    if (!(g_cameraViewKind & VIEWF_EXTERNAL)) return;
    if (g_cameraViewKind == VIEW_TARGET) return;
    if (g_playerViewAlt == 0 && g_ejectSequence != 0) return;

    drawWorldObject(((ownAircraftFlags & PLAYERF_GEAR_UP) == 0) + 6, (int32)g_playerWorldX,
                    0x01000000L - g_playerPlaneWorldNorth, g_playerViewAlt + 0x10, g_ourHead, g_ourPitch, g_ourRoll,
                    2 - depthShift);

    if ((uint16)g_playerViewAlt < 1000 && g_nightMode == 0) {
        drawWorldObject(21, (int32)g_playerWorldX, 0x01000000L - g_playerPlaneWorldNorth,
                        surfaceGroundHeight, g_ourHead, 0, 0, 2);
    }
}

void drawHudWorldOverlay(void) {
    int16 unusedM000, missileSpec, unusedM00, throwRange;
    char unusedM0[4];
    int16 samNum, isHit, tmp, pointX, burstSpan, planeSlot, pointY, trackNo, dist, targetNo, canFit, gunSize, prevX, prevY, unusedL, unusedM, featureIdx, targetFlag, prevDist;

    (void)unusedL;
    (void)unusedM;
    (void)unusedM0;
    (void)unusedM00;
    (void)unusedM000;

    g_prevKillMarker = g_targetVisibleNow;
    g_targetVisibleNow = 0;

    for (trackNo = 0; trackNo < 12; trackNo++) {
        if (g_projectiles[trackNo].ttl != 0) {
            projectWorldToHud(g_projectiles[trackNo].mapX, g_projectiles[trackNo].mapY, g_projectiles[trackNo].alt);
            if (vtxScratch.vproj.x.lo != -1) {
                setDrawColor(trackNo < 8 ? COLOR_YELLOW : COLOR_LIGHTGREEN);
                drawTargetBox(vtxScratch.vproj.x.lo, vtxScratch.vproj.y.lo, 6, 0);
            }
        }
    }

    gunSize = 0x200 / isqrt(g_frameRateScaling * 4 + 8);

    for (trackNo = 0; trackNo < bulletEntryCount + 4; trackNo++) {
        if (tracerTrailList[trackNo].posX != 0) {

            projectWorldToHud(tracerTrailList[trackNo].posX,
                              tracerTrailList[trackNo].posY,
                              tracerTrailList[trackNo].alt);
            prevX = vtxScratch.vproj.x.lo;
            prevY = vtxScratch.vproj.y.lo;
            prevDist = g_pointDepth;

            projectWorldToHud((tracerTrailList[trackNo].velX >> 1) + tracerTrailList[trackNo].posX,
                              (tracerTrailList[trackNo].velY >> 1) + tracerTrailList[trackNo].posY,
                              (tracerTrailList[trackNo].velZ >> 1) + tracerTrailList[trackNo].alt);

            // BUGFIX: hits are only tested for rounds that are on screen, so all others pass through everything,
            // including enemy rounds that come from behind. The test should not depend on what is drawn.
            if (vtxScratch.vproj.x.lo != -1) {
                if (prevX != -1) {

                    dist = ((frameTick >> 1) - trackNo) & 7;

                    setDrawColor(trackNo < bulletEntryCount ? COLOR_FLAMING : COLOR_LIGHTRED);
                    drawViewportLine(vtxScratch.vproj.x.lo, vtxScratch.vproj.y.lo, prevX, prevY);

                    isHit = 0;

                    if (trackNo < bulletEntryCount) {
                        for (planeSlot = 0; planeSlot < mapPlanesNumber; planeSlot++) {
                            if ((mapPlaneList[planeSlot].flags & (AIRCRAFTF_PRESENT | AIRCRAFTF_SHOT_DOWN)) == AIRCRAFTF_PRESENT) {

                                dist = (abs(tracerTrailList[trackNo].alt -
                                            mapPlaneList[planeSlot].alt) >>
                                        5) +
                                       abs(tracerTrailList[trackNo].posX -
                                           mapPlaneList[planeSlot].posX) +
                                       abs(tracerTrailList[trackNo].posY -
                                           mapPlaneList[planeSlot].posY);
                                dist = abs(dist);

                                if (dist < gunSize / (g_difficulty + 1)) {

                                    isHit = 1;
                                    mapPlaneList[planeSlot].flags |= AIRCRAFTF_NEAR_MISS;
                                    explosionShakeTimer = 1;

                                    if (dist * 2 < gunSize / (g_difficulty + 1)) {
                                        destroyAircraft(planeSlot);
                                        strcat(stringBuffer, " destroyed by gunfire");
                                        hudMessage(stringBuffer);
                                        explosionShakeTimer = 8;
                                        tracerTrailList[trackNo].posX = 0;
                                    }
                                }
                            }
                        }
                    } else {
                        dist = (abs(tracerTrailList[trackNo].alt - g_playerViewAlt) >> 5) + abs(tracerTrailList[trackNo].posX - playerPlaneTacmapX) + abs(tracerTrailList[trackNo].posY - playerMapYNow);
                        dist = abs(dist);
                        if (dist < 0x20) {
                            isHit = 1;
                            hudMessage("Hit by gunfire");
                            if (0x20 / (4 - g_difficulty) > dist) {
                                bombTarget();
                            }
                        }
                    }

                    // BUGFIX: this also replaces the 8 set above when an aircraft is destroyed, so that explosion only lasts
                    // one frame.
                    if (isHit) {
                        ourHitGridX = tracerTrailList[trackNo].posX;
                        g_lastHitSitePosY = tracerTrailList[trackNo].posY;
                        g_hitSiteAlt = tracerTrailList[trackNo].alt;
                        explosionShakeTimer = -1;
                    }

                    if (tracerTrailList[trackNo].alt < 0) {
                        if (explosionShakeTimer <= 0) {
                            ourHitGridX = tracerTrailList[trackNo].posX;
                            g_lastHitSitePosY = tracerTrailList[trackNo].posY;
                            g_hitSiteAlt = tracerTrailList[trackNo].alt;
                            explosionShakeTimer = -1;
                        }
                        tracerTrailList[trackNo].posX = 0;

                        featureIdx = findWaypointEntry(ourHitGridX, g_lastHitSitePosY);
                        if (featureIdx != -1 && !(targetObjectTable[featureIdx].flags & TARGETF_DESTROYED)) {
                            pointX = (int16)(placedTileResult->x >> 5);
                            pointY = 0x8000 - (int16)(placedTileResult->y >> 5);

                            if (rangeApprox(ourHitGridX - pointX, g_lastHitSitePosY - pointY) < 24 / (g_difficulty + 2) &&
                                (targetObjectTable[featureIdx].nameIndex & 0x7f) != *(uint8 *)groundObjectShape) {
                                destroyGroundTarget(featureIdx);
                                strcat(stringBuffer, " destroyed by gunfire");
                                hudMessage(stringBuffer);
                                explosionShakeTimer = 8;
                                g_hitSiteAlt = 0;
                            }
                        }
                    }
                }
            }
        }
    }

    if (explosionShakeTimer != 0) {
        projectWorldToHud(ourHitGridX, g_lastHitSitePosY, g_hitSiteAlt);
        if (vtxScratch.vproj.x.lo != -1) {
            burstSpan = abs(0x100 / g_pointDepth);
            for (trackNo = 0; trackNo < 8; trackNo++) {
                setDrawColor(randomRange(4) + COLOR_LIGHTRED);
                if (g_hitSiteAlt > 0) {
                    drawViewportLine(vtxScratch.vproj.x.lo, vtxScratch.vproj.y.lo,
                                     randomRange(burstSpan << 1) - burstSpan + vtxScratch.vproj.x.lo,
                                     randomRange(burstSpan << 1) - burstSpan + vtxScratch.vproj.y.lo);
                } else {
                    tmp = randomRange(0x6000) - 0x3000;
                    if (g_hudVisible != 0) {
                        tmp -= g_ourRoll;
                    }
                    prevDist = randomRange(burstSpan);
                    prevX = sinMul(tmp, prevDist) + vtxScratch.vproj.x.lo;
                    prevY = vtxScratch.vproj.y.lo - cosMul(tmp, prevDist);
                    drawViewportLine(vtxScratch.vproj.x.lo, vtxScratch.vproj.y.lo, prevX, prevY);
                }
            }
        }
        explosionShakeTimer -= signOf(explosionShakeTimer);
    } else {
        g_lockedTargetWasKilled = 0;
    }

    if (g_hudVisible == 0) return;

    if (g_unusedHudFlag != 0) {
        g_unusedHudFlag = 0;
    }

    loadColorPalette(g_nightMode != 0 ? 2 : g_nightMode);
    setDrawColor(COLOR_WHITE);
    drawFullscreenLine(319, 199, 319, 199);
    g_lockToneFlag = 0;

    /* Box on the locked ground target, and whether the selected weapon can hit it. */
    if (g_activeWeaponId == WEAPONTYPE_AIR_TO_GROUND) {
        if (g_cameraViewKind == VIEW_COCKPIT) {
            if (g_groundTargetLock >= 0) {

                projectWorldToHud(targetObjectTable[g_groundTargetLock].mapX, targetObjectTable[g_groundTargetLock].mapY, 0);

                missileSpec = missiles[missleSpec[missileSpecIndex].weaponIdx].specIndex;

                if (missileSpec == SAM_IDX_LGBOMB && computeMapTargetRange(g_groundTargetLock) < (g_playerViewAlt >> 5) * 5 && g_pointDepth < 0) {
                    g_lockToneFlag = 1;
                }

                if (vtxScratch.vproj.x.lo != -1) {

                    setDrawColor(g_nightMode != 0 ? COLOR_DARKGRAY : COLOR_BLACK);
                    targetFlag = 0;

                    canFit = missileTargetCompat(missleSpec[missileSpecIndex].weaponIdx, g_groundTargetLock) != 0 ? 4 : 0;

                    // BUGFIX: this compares the sams[] index, and 4 is the SA-10, which the player never carries.
                    // It should probably be sams[missileSpec].weaponClass != WCLASS_ANTI_RADAR, as the HARM
                    // only homes in on active targets.
                    if (canFit != 0 && (missileSpec != 4 || targetObjectTable[g_groundTargetLock].active != 0)) {
                        if (missleSpec[missileSpecIndex].ammo != 0) {
                            setDrawColor(COLOR_WHITE);
                            if ((rangeApprox(vtxScratch.vproj.x.lo - 160, vtxScratch.vproj.y.lo - 56) < 48 || g_lockToneFlag != 0) &&
                                -g_pointDepth / 7 < sams[missileSpec].lockRange &&
                                sams[missileSpec].weaponClass != WCLASS_AIR_TO_AIR) {
                                if (sams[missileSpec].weaponClass != WCLASS_GUIDED_BOMB || g_lockToneFlag != 0) {
                                    g_lockToneFlag = 1;
                                    targetFlag = 1;
                                    if (sams[missileSpec].lockRange > (-g_pointDepth >> 1 >> 1)) {
                                        setDrawColor((uint8)gfxModeUnset != 0 ? COLOR_BLACK : COLOR_LIGHTRED);
                                    }
                                }
                            } else {
                                g_lockToneFlag = 0;
                            }
                        }
                    } else {
                        if (missileSpec != -1) {
                            setDrawColor(g_nightMode != 0 ? COLOR_DARKGRAY : COLOR_BLACK);
                        }
                        g_lockToneFlag = 0;
                    }

                    drawTargetBox(vtxScratch.vproj.x.lo, vtxScratch.vproj.y.lo, canFit != 0 ? canFit + 5 : 9, targetFlag);
                }
            }
        }
    }

    if (g_scopeSweepTimer > 0 && arcLabelTarget >= 0) {
        projectWorldToHud(targetObjectTable[arcLabelTarget].mapX, targetObjectTable[arcLabelTarget].mapY, 0);
        drawTargetLabel(placeNames[targetObjectTable[arcLabelTarget].placeIndex], g_scopeLineColor, g_frameRateScaling - g_scopeSweepTimer);
    }

    ownAircraftFlags &= ~0x200;
    g_pageFront[1] = 4;
    g_pageBack[1] = 4;

    if (g_infoDisplayKind == PANEL_TRACKCAM) {
        if (g_activeWeaponId == WEAPONTYPE_AIR_TO_GROUND || g_activeWeaponId == WEAPONTYPE_UNUSED) {
            if (g_groundTargetLock != -1) {

                targetNo = g_groundTargetLock & 0x7f;

                drawTargetView(getTargetSymbol(targetNo), targetObjectTable[targetNo].mapX, targetObjectTable[targetNo].mapY,
                               0, 0, 0, 0, 1, -1);
                drawMissileLock();
                buildRangeString(computeMapTargetRange(targetNo));
                drawStringActivePage(stringBuffer, 244, 170, COLOR_WHITE);

                strcpy(stringBuffer, placeNames[targetObjectTable[targetNo].nameIndex & 0x7f]);
                drawStringActivePage(stringBuffer, 268 - (int16)strlen(stringBuffer) * 2, 130, COLOR_WHITE);

                if ((int16)strlen(placeNames[targetObjectTable[targetNo].placeIndex]) != 0) {
                    strcpy(stringBuffer,
                           strlen(placeNames[targetObjectTable[targetNo].nameIndex & 0x7f]) != 0 ? " at " : "");
                    strcat(stringBuffer, placeNames[targetObjectTable[targetNo].placeIndex]);
                    drawStringActivePage(stringBuffer, 268 - (int16)strlen(stringBuffer) * 2, 136, COLOR_WHITE);
                }

                if (g_activeWeaponId == WEAPONTYPE_UNUSED) {
                    projectWorldToHud(targetObjectTable[g_groundTargetLock].mapX, targetObjectTable[g_groundTargetLock].mapY, 0);
                    setDrawColor(COLOR_WHITE);
                    drawTargetBox(vtxScratch.vproj.x.lo, vtxScratch.vproj.y.lo, 8, 0);
                } else if (targetData[0].targetIndex == g_groundTargetLock) {
                    drawStringActivePage("Primary Target", 236, 142, COLOR_WHITE);
                } else if (targetData[1].targetIndex == g_groundTargetLock) {
                    drawStringActivePage("Secondary Target", 236, 142, COLOR_WHITE);
                } else if (!(frameTick & 1) &&
                           ((g_difficultyTier < 2 && (unitSideTable[targetObjectTable[targetNo].nameIndex & 0x7f] & 0xc0) != 0) ||
                            (targetObjectTable[targetNo].flags & (TARGETF_NEUTRAL | TARGETF_FRIENDLY)) != 0 ||
                            (mapCellSides[((uint16)targetObjectTable[targetNo].mapX >> 11) +
                                          ((uint16)targetObjectTable[targetNo].mapY >> 11) * 16] &
                             1) != 0)) {
                    drawStringActivePage("No Target", 252, 142, COLOR_WHITE);
                }

                if (abs((int16)((g_ourHead + g_viewDirectionOffset) - g_targetBearing)) > 0x2000) {
                    g_groundTargetLock = -1;
                }
            }
        }
    }

    g_axisStickInput1 = readAxisInput(1);

    /* Box on the locked aircraft, and whether the selected weapon can hit it. */
    if (g_activeWeaponId == WEAPONTYPE_AIR_TO_AIR) {
        if (g_cameraViewKind == VIEW_COCKPIT) {
            if (!(g_airTargetLock & 0x80)) {

                projectWorldToHud(mapPlaneList[g_airTargetLock].posX,
                                  mapPlaneList[g_airTargetLock].posY,
                                  mapPlaneList[g_airTargetLock].alt);

                if (vtxScratch.vproj.x.lo != -1) {

                    setDrawColor(g_nightMode != 0 ? COLOR_DARKGRAY : COLOR_BLACK);
                    targetFlag = 0;

                    missileSpec = missiles[missleSpec[missileSpecIndex].weaponIdx].specIndex;

                    if (missleSpec[missileSpecIndex].ammo != 0 && sams[missileSpec].weaponClass == WCLASS_AIR_TO_AIR) {
                        setDrawColor(COLOR_WHITE);
                        if (rangeApprox(vtxScratch.vproj.x.lo - 160, vtxScratch.vproj.y.lo - 56) < 48) {
                            if (-g_pointDepth >> 3 < sams[missileSpec].lockRange) {
                                g_lockToneFlag = 1;
                                targetFlag = 1;
                                if (-g_pointDepth >> 1 >> 1 < sams[missileSpec].lockRange) {
                                    setDrawColor((uint8)gfxModeUnset != 0 ? COLOR_BLACK : COLOR_LIGHTRED);
                                }
                            }
                        }
                    }
                    drawTargetBox(vtxScratch.vproj.x.lo, vtxScratch.vproj.y.lo, 9, targetFlag);
                }
            }
        }
    }

    if (g_infoDisplayKind == PANEL_TRACKCAM && g_activeWeaponId == WEAPONTYPE_AIR_TO_AIR && g_airTargetLock != -1) {
        targetNo = g_airTargetLock & 0x7f;

        drawTargetView(aircraftTypes[mapPlaneList[targetNo].spec].viewModelId,
                       mapPlaneList[targetNo].posX,
                       mapPlaneList[targetNo].posY,
                       mapPlaneList[targetNo].alt,
                       mapPlaneList[targetNo].heading,
                       mapPlaneList[targetNo].pitch,
                       mapPlaneList[targetNo].bank,
                       1, 1);
        drawMissileLock();
        buildRangeString(rangeApprox(playerPlaneTacmapX - mapPlaneList[targetNo].posX,
                                     playerMapYNow - mapPlaneList[targetNo].posY));
        drawStringActivePage(stringBuffer, 244, 170, COLOR_WHITE);

        trackNo = mapPlaneList[targetNo].spec;
        strcpy(stringBuffer, aircraftTypes[trackNo].name);
        strcat(stringBuffer, aircraftTypes[trackNo].altName);
        drawStringActivePage(stringBuffer, 248, 134, COLOR_WHITE);

        if (aircraftTypes[trackNo].modelId == -1 && !(frameTick & 1)) {
            drawStringActivePage("No Target", 252, 140, COLOR_WHITE);
        }

        if (g_currentDetailValue != DETAIL_LOW && (frameTick & 1)) {
            g_leadDist = (int16)(((uint32)(uint16)(0x8000 - mapPlaneList[targetNo].pitch) *
                                  (int32)mapPlaneList[targetNo].speed) >>
                                 15);
            g_leadDist -= abs(sinMul(mapPlaneList[targetNo].bank, g_leadDist)) >> 1;
        }
    }

    g_pageFront[1] = 2;
    g_pageBack[1] = 2;

    if (g_scopeSweepTimer > 0 && arcLabelTarget < 0) {
        trackNo = -1 - arcLabelTarget;
        projectWorldToHud(mapPlaneList[trackNo].posX,
                          mapPlaneList[trackNo].posY,
                          mapPlaneList[trackNo].alt);
        drawTargetLabel(aircraftTypes[mapPlaneList[trackNo].spec].name,
                        g_scopeLineColor, g_frameRateScaling - g_scopeSweepTimer);
    }

    /* Bomb sight: impact point, and range bars that close in on the locked target. */
    if (g_activeWeaponId == WEAPONTYPE_AIR_TO_GROUND && g_cameraViewKind == VIEW_COCKPIT) {
        samNum = missiles[missleSpec[missileSpecIndex].weaponIdx].specIndex;

        // BUGFIX: pointX and pointY are only set when banked less than 45 degrees, but the range bars below always
        // use them. The impact point should be computed regardless of the bank.
        if (samNum == SAM_IDX_FFBOMB && abs((int16)g_ourRoll) < 0x2000) {
            tmp = computeLoftAngle();
            throwRange = cosMul(tmp, g_altitude) / (sinMul(-tmp, 0x20) + 1);
            pointX = sinMul(g_ourHead, throwRange) + playerPlaneTacmapX;
            pointY = playerMapYNow - cosMul(g_ourHead, throwRange);
            projectWorldToHud(pointX, pointY, 0);
            if (vtxScratch.vproj.x.lo == -1) {
                vtxScratch.vproj.x.lo = (sinMul(g_ourRoll, 96 - g_glidePathSymbolRow) << 2) / 3 + 160;
                vtxScratch.vproj.y.lo = 96;
            } else {
                setDrawColor(COLOR_LIGHTRED);
                drawTargetBox(vtxScratch.vproj.x.lo, vtxScratch.vproj.y.lo, 5, 1);
            }
            setDrawColor(COLOR_WHITE);
            drawHudViewLine(160, g_glidePathSymbolRow, vtxScratch.vproj.x.lo, vtxScratch.vproj.y.lo);
        }

        if ((samNum == SAM_IDX_FFBOMB || samNum == SAM_IDX_RTBOMB) && g_groundTargetLock >= 0) {
            projectWorldToHud(targetObjectTable[g_groundTargetLock].mapX + sinMul(g_ourHead, 0x80),
                              targetObjectTable[g_groundTargetLock].mapY - cosMul(g_ourHead, 0x80),
                              g_playerViewAlt);

            if (vtxScratch.vproj.x.lo != -1) {
                if (samNum == SAM_IDX_FFBOMB) {
                    g_pointDepth = clampRange(
                        rangeApprox(pointX - targetObjectTable[g_groundTargetLock].mapX,
                                    pointY - targetObjectTable[g_groundTargetLock].mapY) >>
                            3,
                        0x0000, 0x0040);
                } else {
                    g_pointDepth = clampRange(computeMapTargetRange(g_groundTargetLock) >> 3, 0x0000, 0x0040);
                }
                setDrawColor(COLOR_LIGHTRED);
                drawViewportLine(159 - g_pointDepth, 33, 159 - g_pointDepth, 30);
                drawViewportLine(g_pointDepth + 160, 33, g_pointDepth + 160, 30);
                drawViewportLine(159 - g_pointDepth, 30, g_pointDepth + 160, 30);
                setDrawColor(COLOR_WHITE);
                drawHudViewLine(vtxScratch.vproj.x.lo - 4, vtxScratch.vproj.y.lo, vtxScratch.vproj.x.lo, vtxScratch.vproj.y.lo - 4);
                drawHudViewLine(vtxScratch.vproj.x.lo, vtxScratch.vproj.y.lo - 4, vtxScratch.vproj.x.lo + 4, vtxScratch.vproj.y.lo);
                drawHudViewLine(vtxScratch.vproj.x.lo + 4, vtxScratch.vproj.y.lo, vtxScratch.vproj.x.lo, vtxScratch.vproj.y.lo + 4);
                drawHudViewLine(vtxScratch.vproj.x.lo, vtxScratch.vproj.y.lo + 4, vtxScratch.vproj.x.lo - 4, vtxScratch.vproj.y.lo);
            }
        }
    }

    if (explosionShakeTimer != 0 && g_infoDisplayKind == PANEL_TRACKCAM && g_lockedTargetWasKilled != 0 && g_targetVisibleNow != 0) {
        blitSprite(252, 140, (abs(explosionShakeTimer) - 8) * -32, 0x3f, 32, 32, 0);
    }

    if (g_infoDisplayKind == PANEL_TRACKCAM && g_prevKillMarker != 0 && g_targetVisibleNow == 0) {
        fillPanelBox(3, 3);
    }
}

void drawTargetBox(int16 centerX, int16 centerY, int16 size, int16 mode) {
    int16 halfHeight, left, boxTop, boxBottom, right;
    if (g_hudVisible == 0) {
        return;
    }
    if (g_halfScaleRender != 0) {
        size >>= 1;
    }
    halfHeight = size - (size >> 2);
    right = centerX + size;
    left = centerX - size;
    boxBottom = centerY + halfHeight;
    boxTop = centerY - halfHeight;
    if (mode == 0) {
        drawHudViewLine(left, boxTop, left, boxBottom);
        drawHudViewLine(left, boxBottom, right, boxBottom);
        drawHudViewLine(right, boxBottom, right, boxTop);
        drawHudViewLine(right, boxTop, left, boxTop);
    } else {
        drawHudViewLine(centerX, boxTop, right, centerY - (halfHeight >> 1));
        drawHudViewLine(right, centerY - (halfHeight >> 1), right, centerY + (halfHeight >> 1));
        drawHudViewLine(right, (halfHeight >> 1) + centerY, centerX, boxBottom);
        drawHudViewLine(centerX, boxBottom, left, (halfHeight >> 1) + centerY);
        drawHudViewLine(left, centerY + (halfHeight >> 1), left, centerY - (halfHeight >> 1));
        drawHudViewLine(left, centerY - (halfHeight >> 1), centerX, boxTop);
    }
}

// ==== seg000:0xC2F8 ====
void drawMissileLock(void) {
    int16 markX, markY;
    if (g_lockToneFlag != 0 && g_hudVisible != 0) {
        if (g_currentDrawPage != 0) {
            drawStringActivePage("Missile Lock", 244, 150, COLOR_YELLOW);
        }
        setDrawColor(COLOR_YELLOW);
        markX = 268;
        markY = 156;
        drawFullscreenLine(258, 156, 278, 156);
        drawFullscreenLine(markX, markY - 8, markX, markY + 8);
    }
}

// ==== seg000:0xc371 ====
void drawTargetLabel(const char *text, int16 color, int16 size) {
    if (vtxScratch.vproj.x.lo == -1) {
        return;
    }
    setDrawColor(color);
    if (size < vtxScratch.vproj.x.lo && 319 - size > vtxScratch.vproj.x.lo &&
        size < vtxScratch.vproj.y.lo && 88 - size > vtxScratch.vproj.y.lo) {
        drawTargetBox(vtxScratch.vproj.x.lo, vtxScratch.vproj.y.lo, size, 1);
    }
    if (vtxScratch.vproj.x.lo > 20 && vtxScratch.vproj.x.lo < 280 &&
        vtxScratch.vproj.y.lo > 0 && vtxScratch.vproj.y.lo < 82) {
        drawStringActivePage(text, vtxScratch.vproj.x.lo - (int16)strlen(text) * 2, vtxScratch.vproj.y.lo + 5, g_scopeLineColor);
    }
}

// ==== seg000:0xc40b ====
void buildRangeString(int16 rangeRaw) {
    int16 p, a, b, c, d;

    strcpy(stringBuffer, "Range ");
    strcat(stringBuffer, itoa(rangeRaw >> 6, g_numericTextScratch, 10));
    strcat(stringBuffer, ".");
    strcat(stringBuffer, itoa((rangeRaw & 0x3f) * 2 / 13, g_numericTextScratch, 10));
    strcat(stringBuffer, " km");
}

// ==== seg000:0xc488 ====
void projectWorldToHud(int16 worldX, int16 worldY, int16 worldZ) {
    int32 eyeX;
    int16 relX;
    int32 eyeY;
    int16 relY;
    int32 eyeZ;
    int16 relZ;
    relX = playerPlaneTacmapX - worldX;
    relY = worldY - playerMapYNow;
    relZ = (int16)(worldZ - g_playerViewAlt) >> 5;

    if (g_cameraViewKind & VIEWF_EXTERNAL) {
        relX -= (int16)((g_playerWorldX - camEyeX) >> 5);
        relY -= (int16)((g_playerPlaneWorldNorth - camWorldY) >> 5);
        relZ -= (int16)(-((int32)(uint16)g_playerViewAlt - camWorldZ) >> 5);
    }

    eyeX = rotateVectorComponent(0, relX, relY, relZ);
    eyeY = rotateVectorComponent(1, relX, relY, relZ);
    eyeZ = rotateVectorComponent(2, relX, relY, relZ);

    if (eyeZ >= 0) {
        vtxScratch.vproj.x.lo = -1;
        return;
    }

    if (g_halfScaleRender) {
        eyeX >>= 1;
        eyeY >>= 1;
    }

    if (-eyeZ < eyeX || eyeX < eyeZ) {
        vtxScratch.vproj.x.lo = -1;
        return;
    }

    vtxScratch.vproj.x.lo = (int16)((eyeX << 8) / eyeZ) + 160;
    vtxScratch.vproj.y.lo = (int16)((eyeY << 8) / eyeZ);
    vtxScratch.vproj.y.lo -= vtxScratch.vproj.y.lo >> 1 >> 1;
    vtxScratch.vproj.y.lo += (g_pageFront[8] == 199) ? 100 : 56;

    g_pointDepth = (int16)(eyeZ >> 3);

    if (vtxScratch.vproj.x.lo < 0 || vtxScratch.vproj.x.lo > 319) {
        g_projX = vtxScratch.vproj.x.lo;
        vtxScratch.vproj.x.lo = -1;
    }
    if (vtxScratch.vproj.y.lo < 0 || g_pageFront[8] < vtxScratch.vproj.y.lo) {
        g_projX = vtxScratch.vproj.x.lo;
        vtxScratch.vproj.x.lo = -1;
    }
}

// ==== seg000:0xc661 ====
int32 rotateVectorComponent(int16 axis, int16 vecX, int16 vecY, int16 vecZ) {
    int32 sum;

    sum = (int32)fixedMulQ14(camOrientMatrix[axis], vecX);
    sum += (int32)fixedMulQ14(camOrientMatrix[3 + axis], vecZ);
    sum += (int32)fixedMulQ14(camOrientMatrix[6 + axis], vecY);
    return sum;
}

int16 findWaypointEntry(int16 mapX, int16 mapY) {
    int16 idx;

    if ((placedTileResult = findNearestTileObject((int32)mapX << 5, (0x8000L - (int32)mapY) << 5))) {
        mapX = placedTileResult->x >> 5;
        mapY = 0x8000 - (int16)(placedTileResult->y >> 5);
        for (idx = 1; idx < mapObjTotal; idx++) {
            if (targetObjectTable[idx].mapX == mapX && targetObjectTable[idx].mapY == mapY) {
                return idx;
            }
        }
        targetObjectTable[0].mapX = mapX;
        targetObjectTable[0].mapY = mapY;
        targetObjectTable[0].nameIndex = placedTileResult->id + 0x100;
        if (g_smokeSourceIdx == 0) {
            g_smokeSourceIdx = -1;
        }
        return 0;
    } else {
        return -1;
    }
}

// ==== seg000:0xc7a2 ====
int16 computeMapTargetRange(int16 targetIdx) {
    return computeTargetBearing(targetObjectTable[targetIdx].mapX, targetObjectTable[targetIdx].mapY, 1);
}

// ==== seg000:0xc7c6 ====
int16 computeSimObjectRange(int16 objIdx) {
    return computeTargetBearing(mapPlaneList[objIdx].posX, mapPlaneList[objIdx].posY, 0);
}

// ==== seg000:0xc7ea ====
int16 computeTargetBearing(int16 targetX, int16 targetY, int16 wantBearing) {
    int16 dx, dy;
    dx = playerPlaneTacmapX - targetX;
    dy = playerMapYNow - targetY;
    if (wantBearing != 0) {
        g_targetBearing = computeBearing(-dx, dy);
    }
    targetRange = rangeApprox(dx, dy);
    return targetRange;
}

// ==== seg000:0xc82d ====
int16 computeLoftAngle() {
    return (int16)((uint32)((int32)(0x4000 - abs(g_ourPitch)) << 12) / (uint32)(uint16)(g_playerViewAlt + 0x1000)) - 0x4000;
}

// ==== seg000:0xc864 ====
int16 getTargetSymbol(int16 wpIdx) {
    if (targetObjectTable[wpIdx].flags & TARGETF_DESTROYED) {
        return (isTargetOverWater(wpIdx) ? (int16)(char)waterHitName[0] : (int16)(char)groundObjectShape[0]) + 0x100;
    } else {
        return targetObjectTable[wpIdx].nameIndex;
    }
}

// ==== seg000:0xc8a4 ====
int16 isTargetOverWater(int16 wpIdx) {
    int16 category;

    category = ((char *)unitSideTable)[targetObjectTable[wpIdx].nameIndex & 0x7f] & 0x0f;
    return (category == 12 || category == 9 || category == 11) ? 1 : 0;
}
