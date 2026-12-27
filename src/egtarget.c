/* egtarget.c — target lock, HUD overlay, world->HUD projection and range/bearing helpers */
#include "eg3dmap.h"
#include "eg3dview.h"
#include "egcode.h"
#include "egcombat.h"
#include "egdata.h"
#include "egflight.h"
#include "egmath.h"
#include "egdraw.h"
#include "egtacmap.h"
#include "egtarget.h"
#include "egtypes.h"
#include "egscope.h"
#include "const.h"

#include "comm.h"

#include <dos.h>
#include <bios.h>
#include <stdlib.h>
#include <string.h>

int16 autoLockPauseFrames;
/* Set when the player asked for the next ground target, which stops the automatic search */
int16 lockHeldFlag;

static int16 hasLock;
static int16 targetRange;
static int16 projX;
static int16 targetDir;
/* targetPanelShown of the previous frame */
static int16 targetPanelWasShown;
static int16 leadOffset;
static int16 buttonPressed;

int16 unusedTargetState[2] = {0, 0};
int16 unusedHudFlag = 0;

/* Private helpers for this translation unit. */
int32 rotateVectorComponent(int16 axis, int16 vecX, int16 vecY, int16 vecZ);
void drawTargetBox(int16, int16, int16, int16);
void drawMissileLock(void);
void drawTargetLabel(const char *, int16, int16);
void buildRangeString(int16 rangeRaw);

void updateTargetsAndDrawObjects(void) {
    int16 depthShift, unusedO00, objIndex, targetScore;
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
    if (curViewNo == VIEW_TARGET) {
        drawWorldObject(MODEL_F15, (int32)playerJetFinePosX, DRAW_WORLD_SIZE - playerJetFinePosY,
                        scaledAltitude + 0x10, ourHeading, ourPitch, ourRoll, 2);
    }

    if (autoLockPauseFrames != 0) {
        autoLockPauseFrames--;
    }

    /* Select a ground target: searches when there is no lock or the next one was asked for,
       and renews an automatic lock every 16th step. */
    if (((groundTargetLock & TARGETLOCK_NEXT) || (!(frameTick & 0x0f) && lockHeldFlag == 0)) &&
        rightPanelState == PANEL_TRACKCAM && autoLockPauseFrames == 0 &&
        curCombatMode != WEAPONTYPE_AIR_TO_AIR && !(curViewNo & VIEWF_EXTERNAL)) {
        if (!(groundTargetLock & TARGETLOCK_NEXT)) {
            groundTargetLock = best = -1;
        }

        maxRange = 100 << (6 - nightMode);

        if (groundTargetLock != -1) {
            objIndex = groundTargetLock - TARGETLOCK_NEXT;
            targetScore = computeMapTargetRange(objIndex) - 1;
            if (targetObjectTable[objIndex].threatType != 0) {
                targetScore -= 0x280;
            }
            if (objIndex < FIRST_REAL_ITEM) {
                targetScore -= 0x0a00;
            }
            if (abs((int16)(ourHeading + eyeDirectionDelta - targetDir)) > 0x2000) {
                targetScore = -32000;
            } else {
                lockHeldFlag = 1;
            }
        } else {
            lockHeldFlag = 0;
            targetScore = -32000;
        }

        best = -1;
        for (objIndex = 1; objIndex < mapObjTotal; objIndex++) {
            computeMapTargetRange(objIndex);
            if (abs((int16)(ourHeading + eyeDirectionDelta - targetDir)) < 0x1800 &&
                objIndex + TARGETLOCK_NEXT != groundTargetLock && !(targetObjectTable[objIndex].flags & TARGETF_DESTROYED)) {
                if (targetObjectTable[objIndex].threatType != 0) {
                    targetRange -= 0x280;
                }
                if (objIndex == targetData[0].targetIdx || objIndex == targetData[1].targetIdx) {
                    targetRange -= 0x0a00;
                }
                if (maxRange > targetRange && targetScore < targetRange) {
                    best = objIndex;
                    maxRange = targetRange;
                }
            }
        }

        if (best & TARGETLOCK_NEXT) {
            if (groundTargetLock == -1) {
                autoLockPauseFrames = 4;
            } else {
                groundTargetLock = -1;
            }
        } else {
            groundTargetLock = best;
            trackedTargetIsKilled = 0;
        }
    }

    /* Smoke */
    for (objIndex = 0; objIndex < 8; objIndex++) {
        if (particles[objIndex].mapX != 0) {
            projectWorldToHud(particles[objIndex].mapX,
                              particles[objIndex].mapY,
                              particles[objIndex].alt);
            if (screenProjectedDist < 0 && screenProjectedDist > -0x100) {
                drawWorldObject(
                    ((smokeParticleSlot - objIndex) & 7) < 4 ? MODEL_SMOKE_NEW : MODEL_SMOKE_OLD,
                    (int32)particles[objIndex].mapX << WORLD_COORD_SHIFT,
                    (int32)particles[objIndex].mapY << WORLD_COORD_SHIFT,
                    particles[objIndex].alt, 0,
                    particles[objIndex].spin, 0, 0);
            }
        }
    }

    /* Select an air target and draw the aircraft */
    maxRange = 0x4b << (6 - nightMode);

    depthShift = (cockpitVisible != 0 && (uint16)(nearestBaseRangeFound + scaledAltitude) > 1500) ? 1 : 0;
    if (cockpitVisible != 0 && (uint16)(nearestBaseRangeFound + scaledAltitude) > 4000) {
        depthShift = 2;
    }

    /* Asked for the next target: only look further away than the current one */
    if ((airTargetLock & TARGETLOCK_NEXT) && airTargetLock != -1) {
        objIndex = airTargetLock - TARGETLOCK_NEXT;
        targetScore = computePlayerRange(mapPlaneList[objIndex].mapX, mapPlaneList[objIndex].mapY, 1);
        if (abs((int16)(ourHeading + eyeDirectionDelta - targetDir)) > 0x2000) {
            targetScore = 0;
        }
    } else {
        targetScore = 0;
    }

    best = -1;
    for (objIndex = 0; objIndex < mapPlanesNumber; objIndex++) {
        if ((mapPlaneList[objIndex].flags & AIRCRAFTF_PRESENT) &&
            (computeAircraftRange(objIndex) < 4800 || directorMode != 0)) {
            if (maxRange > targetRange && targetScore < targetRange && !(curViewNo & VIEWF_EXTERNAL) &&
                !(mapPlaneList[objIndex].flags & AIRCRAFTF_SHOT_DOWN) &&
                mapPlaneList[objIndex].speed != 0) {
                computePlayerRange(mapPlaneList[objIndex].mapX, mapPlaneList[objIndex].mapY, 1);
                if (abs((int16)(ourHeading + eyeDirectionDelta - targetDir)) < 0x2000) {
                    maxRange = targetRange;
                    best = objIndex;
                }
            }

            projectWorldToHud(mapPlaneList[objIndex].mapX, mapPlaneList[objIndex].mapY, mapPlaneList[objIndex].alt);

            if (screenProjectedDist < 0) {
                screenProjectedDist >>= depthShift;

                if (screenProjectedDist > -0x20) {
                    if (mapPlaneList[objIndex].alt < 999 && nightMode == 0) {
                        deckAltitude = 0;
                        if ((targetObjectTable[landingBaseIndex].flags & TARGETF_CARRIER) &&
                            abs(mapPlaneList[objIndex].mapX - targetObjectTable[landingBaseIndex].mapX) < landingStripHalfSizeX >> WORLD_COORD_SHIFT &&
                            abs(mapPlaneList[objIndex].mapY - targetObjectTable[landingBaseIndex].mapY) < landingStripHalfSizeY >> WORLD_COORD_SHIFT) {
                            deckAltitude = CARRIER_DECK_ALTITUDE;
                        }
                        if (scaledAltitude != CARRIER_DECK_ALTITUDE || deckAltitude == CARRIER_DECK_ALTITUDE) {
                            drawWorldObject(MODEL_AIRCRAFT_SHADOW, mapPlaneList[objIndex].worldX, mapPlaneList[objIndex].worldY,
                                            deckAltitude, mapPlaneList[objIndex].heading, 0, 0,
                                            2 - signOf(depthShift));
                        }
                    }

                    /* Draw the target */
                    drawWorldObject(
                        aircraftTypes[mapPlaneList[objIndex].spec].viewModelId[(screenProjectedDist > -0x10) ? 0 : 1],
                        mapPlaneList[objIndex].worldX, mapPlaneList[objIndex].worldY, mapPlaneList[objIndex].alt,
                        mapPlaneList[objIndex].heading, mapPlaneList[objIndex].pitch,
                        mapPlaneList[objIndex].bank, 2 - depthShift);
                } else {
                    setDrawColor(COLOR_WHITE);
                    drawViewportLine(vtxScratch.vproj.x.lo, vtxScratch.vproj.y.lo, vtxScratch.vproj.x.lo, vtxScratch.vproj.y.lo);
                }
            }
        }
    }

    if (best != -1) {
        airTargetLock = best;
        trackedTargetIsKilled = 0;
    }
    if (airTargetLock & TARGETLOCK_NEXT) {
        airTargetLock = -1;
    }

    /* Missiles and bombs */
    for (objIndex = 0; objIndex < PROJECTILE_COUNT; objIndex++) {
        if (projectiles[objIndex].ttl != 0) {
            projectWorldToHud(projectiles[objIndex].mapX, projectiles[objIndex].mapY, projectiles[objIndex].alt);

            if (vtxScratch.vproj.x.lo != -1) {
                if (screenProjectedDist > -0x20) {
                    drawWorldObject(weaponSpecs[projectiles[objIndex].specIdx].modelId,
                                    (int32)projectiles[objIndex].mapX << WORLD_COORD_SHIFT,
                                    (int32)projectiles[objIndex].mapY << WORLD_COORD_SHIFT,
                                    projectiles[objIndex].alt,
                                    projectiles[objIndex].heading, projectiles[objIndex].pitch,
                                    projectiles[objIndex].bank + 0x2000,
                                    ((curViewNo & VIEWF_EXTERNAL) && curViewNo != VIEW_TARGET) ? 3 : 1);
                } else {
                    setDrawColor(objIndex < PROJECTILE_ENEMY_COUNT ? COLOR_LIGHTRED : COLOR_FLAMING);
                    drawViewportLine(vtxScratch.vproj.x.lo, vtxScratch.vproj.y.lo, vtxScratch.vproj.x.lo, vtxScratch.vproj.y.lo);
                }
            }
        }
    }

    /* The parachute of the last aircraft that was shot down */
    if (shotDownPlaneHeight > 0) {
        projectWorldToHud(shotDownPlaneX, shotDownPlaneY, shotDownPlaneHeight);
        if (screenProjectedDist < 0 && screenProjectedDist > -0x100) {
            drawWorldObject(MODEL_PARACHUTE,
                            (int32)shotDownPlaneX << WORLD_COORD_SHIFT,
                            (int32)shotDownPlaneY << WORLD_COORD_SHIFT,
                            shotDownPlaneHeight, 0, 0, 0,
                            debrisClimbRate > 0 ? 4 : 3);
        }
    }

    /* The player's aircraft and its shadow */
    if (!(curViewNo & VIEWF_EXTERNAL)) return;
    if (curViewNo == VIEW_TARGET) return;
    if (scaledAltitude == 0 && ejected != 0) return;

    drawWorldObject(((ownAircraftFlags & PLAYERF_GEAR_UP) == 0) + MODEL_F15, (int32)playerJetFinePosX,
                    DRAW_WORLD_SIZE - playerJetFinePosY, scaledAltitude + 0x10, ourHeading, ourPitch, ourRoll,
                    2 - depthShift);

    if (scaledAltitude < 1000 && nightMode == 0) {
        drawWorldObject(MODEL_F15_SHADOW, (int32)playerJetFinePosX, DRAW_WORLD_SIZE - playerJetFinePosY,
                        surfaceGroundHeight, ourHeading, 0, 0, 2);
    }
}

void drawHudAndResolveGunfire(void) {
    int16 unusedM000, missileSpec, unusedM00, throwRange;
    char unusedM0[4];
    int16 samNum, isHit, tmp, pointX, burstSpan, planeSlot, pointY, trackNo, dist, targetNo, canFit, gunSize, prevX, prevY, unusedL, unusedM, featureIdx, targetFlag, prevDist;

    (void)unusedL;
    (void)unusedM;
    (void)unusedM0;
    (void)unusedM00;
    (void)unusedM000;

    targetPanelWasShown = targetPanelShown;
    targetPanelShown = 0;

    for (trackNo = 0; trackNo < PROJECTILE_COUNT; trackNo++) {
        if (projectiles[trackNo].ttl != 0) {
            projectWorldToHud(projectiles[trackNo].mapX, projectiles[trackNo].mapY, projectiles[trackNo].alt);
            if (vtxScratch.vproj.x.lo != -1) {
                setDrawColor(trackNo < PROJECTILE_ENEMY_COUNT ? COLOR_YELLOW : COLOR_LIGHTGREEN);
                drawTargetBox(vtxScratch.vproj.x.lo, vtxScratch.vproj.y.lo, 6, 0);
            }
        }
    }

    gunSize = 0x200 / isqrt(framesPerSecond * 4 + 8);

    for (trackNo = 0; trackNo < bulletEntryCount + 4; trackNo++) {
        if (tracerTrailList[trackNo].mapX != 0) {

            projectWorldToHud(tracerTrailList[trackNo].mapX,
                              tracerTrailList[trackNo].mapY,
                              tracerTrailList[trackNo].alt);
            prevX = vtxScratch.vproj.x.lo;
            prevY = vtxScratch.vproj.y.lo;
            prevDist = screenProjectedDist;

            projectWorldToHud((tracerTrailList[trackNo].velX >> 1) + tracerTrailList[trackNo].mapX,
                              (tracerTrailList[trackNo].velY >> 1) + tracerTrailList[trackNo].mapY,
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
                                       abs(tracerTrailList[trackNo].mapX -
                                           mapPlaneList[planeSlot].mapX) +
                                       abs(tracerTrailList[trackNo].mapY -
                                           mapPlaneList[planeSlot].mapY);
                                dist = abs(dist);

                                if (dist < gunSize / (difficulty + 1)) {

                                    isHit = 1;
                                    mapPlaneList[planeSlot].flags |= AIRCRAFTF_NEAR_MISS;
                                    detonationAnimTimer = 1;

                                    if (dist * 2 < gunSize / (difficulty + 1)) {
                                        destroyAircraft(planeSlot);
                                        strcat(stringBuffer, " destroyed by gunfire");
                                        showTopMessage(stringBuffer);
                                        detonationAnimTimer = 8;
                                        tracerTrailList[trackNo].mapX = 0;
                                    }
                                }
                            }
                        }
                    } else {
                        dist = (abs(tracerTrailList[trackNo].alt - scaledAltitude) >> WORLD_COORD_SHIFT) + abs(tracerTrailList[trackNo].mapX - jetCoarsePosX) + abs(tracerTrailList[trackNo].mapY - jetCoarsePosY);
                        dist = abs(dist);
                        if (dist < 0x20) {
                            isHit = 1;
                            showTopMessage("Hit by gunfire");
                            if (0x20 / (4 - difficulty) > dist) {
                                damagePlayer();
                            }
                        }
                    }

                    // BUGFIX: this also replaces the 8 set above when an aircraft is destroyed, so that explosion only lasts
                    // one frame.
                    if (isHit) {
                        recentBlastSiteXPos = tracerTrailList[trackNo].mapX;
                        recentBlastSiteYPos = tracerTrailList[trackNo].mapY;
                        recentBlastSiteZPos = tracerTrailList[trackNo].alt;
                        detonationAnimTimer = -1;
                    }

                    if (tracerTrailList[trackNo].alt < 0) {
                        if (detonationAnimTimer <= 0) {
                            recentBlastSiteXPos = tracerTrailList[trackNo].mapX;
                            recentBlastSiteYPos = tracerTrailList[trackNo].mapY;
                            recentBlastSiteZPos = tracerTrailList[trackNo].alt;
                            detonationAnimTimer = -1;
                        }
                        tracerTrailList[trackNo].mapX = 0;

                        featureIdx = findOrPlaceTarget(recentBlastSiteXPos, recentBlastSiteYPos);
                        if (featureIdx != -1 && !(targetObjectTable[featureIdx].flags & TARGETF_DESTROYED)) {
                            pointX = (int16)(placedTileResult->x >> WORLD_COORD_SHIFT);
                            pointY = MAP_SIZE - (int16)(placedTileResult->y >> WORLD_COORD_SHIFT);

                            if (rangeApprox(recentBlastSiteXPos - pointX, recentBlastSiteYPos - pointY) < 24 / (difficulty + 2) &&
                                (targetObjectTable[featureIdx].objectIdx & OBJECT_ID_MASK) != (uint8)groundWreckageObjectShape[0]) {
                                destroyGroundTarget(featureIdx);
                                strcat(stringBuffer, " destroyed by gunfire");
                                showTopMessage(stringBuffer);
                                detonationAnimTimer = 8;
                                recentBlastSiteZPos = 0;
                            }
                        }
                    }
                }
            }
        }
    }

    if (detonationAnimTimer != 0) {
        projectWorldToHud(recentBlastSiteXPos, recentBlastSiteYPos, recentBlastSiteZPos);
        if (vtxScratch.vproj.x.lo != -1) {
            burstSpan = abs(0x100 / screenProjectedDist);
            for (trackNo = 0; trackNo < 8; trackNo++) {
                setDrawColor(randomRange(4) + COLOR_LIGHTRED);
                if (recentBlastSiteZPos > 0) {
                    drawViewportLine(vtxScratch.vproj.x.lo, vtxScratch.vproj.y.lo,
                                     randomRange(burstSpan << 1) - burstSpan + vtxScratch.vproj.x.lo,
                                     randomRange(burstSpan << 1) - burstSpan + vtxScratch.vproj.y.lo);
                } else {
                    tmp = randomRange(0x6000) - 0x3000;
                    if (cockpitVisible != 0) {
                        tmp -= ourRoll;
                    }
                    prevDist = randomRange(burstSpan);
                    prevX = sinMul(tmp, prevDist) + vtxScratch.vproj.x.lo;
                    prevY = vtxScratch.vproj.y.lo - cosMul(tmp, prevDist);
                    drawViewportLine(vtxScratch.vproj.x.lo, vtxScratch.vproj.y.lo, prevX, prevY);
                }
            }
        }
        detonationAnimTimer -= signOf(detonationAnimTimer);
    } else {
        trackedTargetIsKilled = 0;
    }

    if (cockpitVisible == 0) return;

    if (unusedHudFlag != 0) {
        unusedHudFlag = 0;
    }

    selectColorLut(nightMode != 0 ? 2 : nightMode);
    setDrawColor(COLOR_WHITE);
    drawScreenLineBothPages(SCREEN_MAXX, SCREEN_MAXY, SCREEN_MAXX, SCREEN_MAXY);
    hasLock = 0;

    /* Box on the locked ground target, and whether the selected weapon can hit it. */
    if (curCombatMode == WEAPONTYPE_AIR_TO_GROUND) {
        if (curViewNo == VIEW_COCKPIT) {
            if (groundTargetLock >= 0) {

                projectWorldToHud(targetObjectTable[groundTargetLock].mapX, targetObjectTable[groundTargetLock].mapY, 0);

                missileSpec = playerWeapons[weaponSlots[weaponSlotIndex].weaponIdx].specIndex;

                if (missileSpec == WEAPONSPEC_LGBOMB && computeMapTargetRange(groundTargetLock) < (scaledAltitude >> WORLD_COORD_SHIFT) * 5 && screenProjectedDist < 0) {
                    hasLock = 1;
                }

                if (vtxScratch.vproj.x.lo != -1) {

                    setDrawColor(nightMode != 0 ? COLOR_DARKGRAY : COLOR_BLACK);
                    targetFlag = 0;

                    canFit = weaponEffectOnTarget(weaponSlots[weaponSlotIndex].weaponIdx, groundTargetLock) != 0 ? 4 : 0;

                    // BUGFIX: this compares the weaponSpecs[] index, and 4 is the SA-10, which the player never carries.
                    // It should probably be weaponSpecs[missileSpec].weaponClass != WCLASS_ANTI_RADAR, as the HARM
                    // only homes in on active targets.
                    if (canFit != 0 && (missileSpec != 4 || targetObjectTable[groundTargetLock].threatType != 0)) {
                        if (weaponSlots[weaponSlotIndex].ammo != 0) {
                            setDrawColor(COLOR_WHITE);
                            if ((rangeApprox(vtxScratch.vproj.x.lo - 160, vtxScratch.vproj.y.lo - 56) < 48 || hasLock != 0) &&
                                -screenProjectedDist / 7 < weaponSpecs[missileSpec].lockRange &&
                                weaponSpecs[missileSpec].weaponClass != WCLASS_AIR_TO_AIR) {
                                if (weaponSpecs[missileSpec].weaponClass != WCLASS_GUIDED_BOMB || hasLock != 0) {
                                    hasLock = 1;
                                    targetFlag = 1;
                                    if (weaponSpecs[missileSpec].lockRange > (-screenProjectedDist >> 1 >> 1)) {
                                        setDrawColor((uint8)gfxModeUnset != 0 ? COLOR_BLACK : COLOR_LIGHTRED);
                                    }
                                }
                            } else {
                                hasLock = 0;
                            }
                        }
                    } else {
                        if (missileSpec != -1) {
                            setDrawColor(nightMode != 0 ? COLOR_DARKGRAY : COLOR_BLACK);
                        }
                        hasLock = 0;
                    }

                    drawTargetBox(vtxScratch.vproj.x.lo, vtxScratch.vproj.y.lo, canFit != 0 ? canFit + 5 : 9, targetFlag);
                }
            }
        }
    }

    if (scopeSweepTimer > 0 && arcLabelTarget >= 0) {
        projectWorldToHud(targetObjectTable[arcLabelTarget].mapX, targetObjectTable[arcLabelTarget].mapY, 0);
        drawTargetLabel(placeNames[targetObjectTable[arcLabelTarget].placeIdx], arcLineColor, framesPerSecond - scopeSweepTimer);
    }

    ownAircraftFlags &= ~0x200;
    pageFront->textMode = TEXTMODE_OPAQUE_CGA;
    pageBack->textMode = TEXTMODE_OPAQUE_CGA;

    if (rightPanelState == PANEL_TRACKCAM) {
        if (curCombatMode == WEAPONTYPE_AIR_TO_GROUND || curCombatMode == WEAPONTYPE_UNUSED) {
            if (groundTargetLock != -1) {

                targetNo = groundTargetLock & TARGETLOCK_MASK;

                drawTargetView(getTargetShape(targetNo), targetObjectTable[targetNo].mapX, targetObjectTable[targetNo].mapY,
                               0, 0, 0, 0, 1, -1);
                drawMissileLock();
                buildRangeString(computeMapTargetRange(targetNo));
                drawStringActivePage(stringBuffer, 244, 170, COLOR_WHITE);

                strcpy(stringBuffer, placeNames[targetObjectTable[targetNo].objectIdx & OBJECT_ID_MASK]);
                drawStringActivePage(stringBuffer, 268 - (int16)strlen(stringBuffer) * 2, 130, COLOR_WHITE);

                if ((int16)strlen(placeNames[targetObjectTable[targetNo].placeIdx]) != 0) {
                    strcpy(stringBuffer,
                           strlen(placeNames[targetObjectTable[targetNo].objectIdx & OBJECT_ID_MASK]) != 0 ? " at " : "");
                    strcat(stringBuffer, placeNames[targetObjectTable[targetNo].placeIdx]);
                    drawStringActivePage(stringBuffer, 268 - (int16)strlen(stringBuffer) * 2, 136, COLOR_WHITE);
                }

                if (curCombatMode == WEAPONTYPE_UNUSED) {
                    projectWorldToHud(targetObjectTable[groundTargetLock].mapX, targetObjectTable[groundTargetLock].mapY, 0);
                    setDrawColor(COLOR_WHITE);
                    drawTargetBox(vtxScratch.vproj.x.lo, vtxScratch.vproj.y.lo, 8, 0);
                } else if (targetData[0].targetIdx == groundTargetLock) {
                    drawStringActivePage("Primary Target", 236, 142, COLOR_WHITE);
                } else if (targetData[1].targetIdx == groundTargetLock) {
                    drawStringActivePage("Secondary Target", 236, 142, COLOR_WHITE);
                } else if (!(frameTick & 1) &&
                           ((difficultyTier < 2 && (unitSideTable[targetObjectTable[targetNo].objectIdx & OBJECT_ID_MASK] & (UNITSIDE_FRIENDLY | UNITSIDE_RESTRICTED)) != 0) ||
                            (targetObjectTable[targetNo].flags & (TARGETF_NEUTRAL | TARGETF_FRIENDLY)) != 0 ||
                            (mapCellSides[targetObjectTable[targetNo].mapY >> MAP_CELL_SHIFT][targetObjectTable[targetNo].mapX >> MAP_CELL_SHIFT] & MAPCELL_NO_TARGETS) != 0)) {
                    drawStringActivePage("No Target", 252, 142, COLOR_WHITE);
                }

                if (abs((int16)((ourHeading + eyeDirectionDelta) - targetDir)) > 0x2000) {
                    groundTargetLock = -1;
                }
            }
        }
    }

    buttonPressed = readButton(1);

    /* Box on the locked aircraft, and whether the selected weapon can hit it. */
    if (curCombatMode == WEAPONTYPE_AIR_TO_AIR) {
        if (curViewNo == VIEW_COCKPIT) {
            if (!(airTargetLock & TARGETLOCK_NEXT)) {

                projectWorldToHud(mapPlaneList[airTargetLock].mapX,
                                  mapPlaneList[airTargetLock].mapY,
                                  mapPlaneList[airTargetLock].alt);

                if (vtxScratch.vproj.x.lo != -1) {

                    setDrawColor(nightMode != 0 ? COLOR_DARKGRAY : COLOR_BLACK);
                    targetFlag = 0;

                    missileSpec = playerWeapons[weaponSlots[weaponSlotIndex].weaponIdx].specIndex;

                    if (weaponSlots[weaponSlotIndex].ammo != 0 && weaponSpecs[missileSpec].weaponClass == WCLASS_AIR_TO_AIR) {
                        setDrawColor(COLOR_WHITE);
                        if (rangeApprox(vtxScratch.vproj.x.lo - 160, vtxScratch.vproj.y.lo - 56) < 48) {
                            if (-screenProjectedDist >> 3 < weaponSpecs[missileSpec].lockRange) {
                                hasLock = 1;
                                targetFlag = 1;
                                if (-screenProjectedDist >> 1 >> 1 < weaponSpecs[missileSpec].lockRange) {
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

    if (rightPanelState == PANEL_TRACKCAM && curCombatMode == WEAPONTYPE_AIR_TO_AIR && airTargetLock != -1) {
        targetNo = airTargetLock & TARGETLOCK_MASK;

        drawTargetView(aircraftTypes[mapPlaneList[targetNo].spec].viewModelId[0],
                       mapPlaneList[targetNo].mapX,
                       mapPlaneList[targetNo].mapY,
                       mapPlaneList[targetNo].alt,
                       mapPlaneList[targetNo].heading,
                       mapPlaneList[targetNo].pitch,
                       mapPlaneList[targetNo].bank,
                       1, 1);
        drawMissileLock();
        buildRangeString(rangeApprox(jetCoarsePosX - mapPlaneList[targetNo].mapX,
                                     jetCoarsePosY - mapPlaneList[targetNo].mapY));
        drawStringActivePage(stringBuffer, 244, 170, COLOR_WHITE);

        trackNo = mapPlaneList[targetNo].spec;
        strcpy(stringBuffer, aircraftTypes[trackNo].name);
        strcat(stringBuffer, aircraftTypes[trackNo].altName);
        drawStringActivePage(stringBuffer, 248, 134, COLOR_WHITE);

        if (aircraftTypes[trackNo].radarType == -1 && !(frameTick & 1)) {
            drawStringActivePage("No Target", 252, 140, COLOR_WHITE);
        }

        if (graphicsDetails != DETAIL_LOW && (frameTick & 1)) {
            leadOffset = (int16)(((uint32)(uint16)(0x8000 - mapPlaneList[targetNo].pitch) *
                                  (int32)mapPlaneList[targetNo].speed) >>
                                 15);
            leadOffset -= abs(sinMul(mapPlaneList[targetNo].bank, leadOffset)) >> 1;
        }
    }

    pageFront->textMode = TEXTMODE_VIEW;
    pageBack->textMode = TEXTMODE_VIEW;

    if (scopeSweepTimer > 0 && arcLabelTarget < 0) {
        trackNo = -1 - arcLabelTarget;
        projectWorldToHud(mapPlaneList[trackNo].mapX,
                          mapPlaneList[trackNo].mapY,
                          mapPlaneList[trackNo].alt);
        drawTargetLabel(aircraftTypes[mapPlaneList[trackNo].spec].name,
                        arcLineColor, framesPerSecond - scopeSweepTimer);
    }

    /* Bomb sight: impact point, and range bars that close in on the locked target. */
    if (curCombatMode == WEAPONTYPE_AIR_TO_GROUND && curViewNo == VIEW_COCKPIT) {
        samNum = playerWeapons[weaponSlots[weaponSlotIndex].weaponIdx].specIndex;

        // BUGFIX: pointX and pointY are only set when banked less than 45 degrees, but the range bars below always
        // use them. The impact point should be computed regardless of the bank.
        if (samNum == WEAPONSPEC_FFBOMB && abs(ourRoll) < 0x2000) {
            tmp = computeBombFallPitch();
            throwRange = cosMul(tmp, altitude) / (sinMul(-tmp, 0x20) + 1);
            pointX = sinMul(ourHeading, throwRange) + jetCoarsePosX;
            pointY = jetCoarsePosY - cosMul(ourHeading, throwRange);
            projectWorldToHud(pointX, pointY, 0);
            if (vtxScratch.vproj.x.lo == -1) {
                vtxScratch.vproj.x.lo = (sinMul(ourRoll, 96 - flightPathCueRow) << 2) / 3 + 160;
                vtxScratch.vproj.y.lo = 96;
            } else {
                setDrawColor(COLOR_LIGHTRED);
                drawTargetBox(vtxScratch.vproj.x.lo, vtxScratch.vproj.y.lo, 5, 1);
            }
            setDrawColor(COLOR_WHITE);
            drawHudViewLine(160, flightPathCueRow, vtxScratch.vproj.x.lo, vtxScratch.vproj.y.lo);
        }

        if ((samNum == WEAPONSPEC_FFBOMB || samNum == WEAPONSPEC_RTBOMB) && groundTargetLock >= 0) {
            projectWorldToHud(targetObjectTable[groundTargetLock].mapX + sinMul(ourHeading, 0x80),
                              targetObjectTable[groundTargetLock].mapY - cosMul(ourHeading, 0x80),
                              scaledAltitude);

            if (vtxScratch.vproj.x.lo != -1) {
                if (samNum == WEAPONSPEC_FFBOMB) {
                    screenProjectedDist = clampRange(
                        rangeApprox(pointX - targetObjectTable[groundTargetLock].mapX,
                                    pointY - targetObjectTable[groundTargetLock].mapY) >>
                            3,
                        0x0000, 0x0040);
                } else {
                    screenProjectedDist = clampRange(computeMapTargetRange(groundTargetLock) >> 3, 0x0000, 0x0040);
                }
                setDrawColor(COLOR_LIGHTRED);
                drawViewportLine(159 - screenProjectedDist, 33, 159 - screenProjectedDist, 30);
                drawViewportLine(screenProjectedDist + 160, 33, screenProjectedDist + 160, 30);
                drawViewportLine(159 - screenProjectedDist, 30, screenProjectedDist + 160, 30);
                setDrawColor(COLOR_WHITE);
                drawHudViewLine(vtxScratch.vproj.x.lo - 4, vtxScratch.vproj.y.lo, vtxScratch.vproj.x.lo, vtxScratch.vproj.y.lo - 4);
                drawHudViewLine(vtxScratch.vproj.x.lo, vtxScratch.vproj.y.lo - 4, vtxScratch.vproj.x.lo + 4, vtxScratch.vproj.y.lo);
                drawHudViewLine(vtxScratch.vproj.x.lo + 4, vtxScratch.vproj.y.lo, vtxScratch.vproj.x.lo, vtxScratch.vproj.y.lo + 4);
                drawHudViewLine(vtxScratch.vproj.x.lo, vtxScratch.vproj.y.lo + 4, vtxScratch.vproj.x.lo - 4, vtxScratch.vproj.y.lo);
            }
        }
    }

    if (detonationAnimTimer != 0 && rightPanelState == PANEL_TRACKCAM && trackedTargetIsKilled != 0 && targetPanelShown != 0) {
        blitSprite(252, 140, (abs(detonationAnimTimer) - 8) * -32, 0x3f, 32, 32, 0);
    }

    if (rightPanelState == PANEL_TRACKCAM && targetPanelWasShown != 0 && targetPanelShown == 0) {
        fillPanelBox(TARGET_PANEL, COLOR_CYAN);
    }
}

void drawTargetBox(int16 centerX, int16 centerY, int16 size, int16 mode) {
    int16 halfHeight, left, boxTop, boxBottom, right;
    if (cockpitVisible == 0) {
        return;
    }
    if (halfScaleRender != 0) {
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
    if (hasLock != 0 && cockpitVisible != 0) {
        if (currentBufPage != 0) {
            drawStringActivePage("Missile Lock", 244, 150, COLOR_YELLOW);
        }
        setDrawColor(COLOR_YELLOW);
        markX = 268;
        markY = 156;
        drawScreenLineBothPages(258, 156, 278, 156);
        drawScreenLineBothPages(markX, markY - 8, markX, markY + 8);
    }
}

// ==== seg000:0xc371 ====
void drawTargetLabel(const char *text, int16 color, int16 size) {
    if (vtxScratch.vproj.x.lo == -1) {
        return;
    }
    setDrawColor(color);
    if (size < vtxScratch.vproj.x.lo && SCREEN_MAXX - size > vtxScratch.vproj.x.lo &&
        size < vtxScratch.vproj.y.lo && 88 - size > vtxScratch.vproj.y.lo) {
        drawTargetBox(vtxScratch.vproj.x.lo, vtxScratch.vproj.y.lo, size, 1);
    }
    if (vtxScratch.vproj.x.lo > 20 && vtxScratch.vproj.x.lo < 280 &&
        vtxScratch.vproj.y.lo > 0 && vtxScratch.vproj.y.lo < 82) {
        drawStringActivePage(text, vtxScratch.vproj.x.lo - (int16)strlen(text) * 2, vtxScratch.vproj.y.lo + 5, arcLineColor);
    }
}

// ==== seg000:0xc40b ====
void buildRangeString(int16 rangeRaw) {
    int16 unused[5];

    (void)unused;

    strcpy(stringBuffer, "Range ");
    strcat(stringBuffer, itoa(rangeRaw >> 6, intStringTmp, 10));
    strcat(stringBuffer, ".");
    strcat(stringBuffer, itoa((rangeRaw & 0x3f) * 2 / 13, intStringTmp, 10));
    strcat(stringBuffer, " km");
}

// ==== seg000:0xc488 ====
void projectWorldToHud(int16 mapX, int16 mapY, int16 alt) {
    int32 eyeX;
    int16 relX;
    int32 eyeY;
    int16 relY;
    int32 eyeZ;
    int16 relZ;
    relX = jetCoarsePosX - mapX;
    relY = mapY - jetCoarsePosY;
    relZ = (int16)(alt - scaledAltitude) >> WORLD_COORD_SHIFT;

    if (curViewNo & VIEWF_EXTERNAL) {
        relX -= (int16)((playerJetFinePosX - camWorldX) >> WORLD_COORD_SHIFT);
        relY -= (int16)((playerJetFinePosY - camWorldY) >> WORLD_COORD_SHIFT);
        relZ -= (int16)(-((int32)scaledAltitude - camWorldZ) >> WORLD_COORD_SHIFT);
    }

    eyeX = rotateVectorComponent(0, relX, relY, relZ);
    eyeY = rotateVectorComponent(1, relX, relY, relZ);
    eyeZ = rotateVectorComponent(2, relX, relY, relZ);

    if (eyeZ >= 0) {
        vtxScratch.vproj.x.lo = -1;
        return;
    }

    if (halfScaleRender) {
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
    vtxScratch.vproj.y.lo += (pageFront->clipBottom == SCREEN_MAXY) ? 100 : 56;

    screenProjectedDist = (int16)(eyeZ >> 3);

    if (vtxScratch.vproj.x.lo < 0 || vtxScratch.vproj.x.lo > SCREEN_MAXX) {
        projX = vtxScratch.vproj.x.lo;
        vtxScratch.vproj.x.lo = -1;
    }
    if (vtxScratch.vproj.y.lo < 0 || pageFront->clipBottom < vtxScratch.vproj.y.lo) {
        projX = vtxScratch.vproj.x.lo;
        vtxScratch.vproj.x.lo = -1;
    }
}

// ==== seg000:0xc661 ====
int32 rotateVectorComponent(int16 axis, int16 vecX, int16 vecY, int16 vecZ) {
    int32 sum;

    sum = (int32)fixedMulQ15Round(camOrientMatrix[axis], vecX);
    sum += (int32)fixedMulQ15Round(camOrientMatrix[3 + axis], vecZ);
    sum += (int32)fixedMulQ15Round(camOrientMatrix[6 + axis], vecY);
    return sum;
}

int16 findOrPlaceTarget(int16 mapX, int16 mapY) {
    int16 idx;

    if ((placedTileResult = findNearestTileObject((int32)mapX << WORLD_COORD_SHIFT, (MAP_SIZE - (int32)mapY) << WORLD_COORD_SHIFT))) {
        mapX = placedTileResult->x >> WORLD_COORD_SHIFT;
        mapY = MAP_SIZE - (int16)(placedTileResult->y >> WORLD_COORD_SHIFT);
        for (idx = 1; idx < mapObjTotal; idx++) {
            if (targetObjectTable[idx].mapX == mapX && targetObjectTable[idx].mapY == mapY) {
                return idx;
            }
        }
        targetObjectTable[0].mapX = mapX;
        targetObjectTable[0].mapY = mapY;
        targetObjectTable[0].objectIdx = placedTileResult->id + SHAPEF_REGION;
        if (smokeSourceIdx == 0) {
            smokeSourceIdx = -1;
        }
        return 0;
    } else {
        return -1;
    }
}

// ==== seg000:0xc7a2 ====
int16 computeMapTargetRange(int16 targetIdx) {
    return computePlayerRange(targetObjectTable[targetIdx].mapX, targetObjectTable[targetIdx].mapY, 1);
}

// ==== seg000:0xc7c6 ====
int16 computeAircraftRange(int16 objIdx) {
    return computePlayerRange(mapPlaneList[objIdx].mapX, mapPlaneList[objIdx].mapY, 0);
}

// ==== seg000:0xc7ea ====
int16 computePlayerRange(int16 targetX, int16 targetY, int16 wantBearing) {
    int16 dx, dy;
    dx = jetCoarsePosX - targetX;
    dy = jetCoarsePosY - targetY;
    if (wantBearing != 0) {
        targetDir = computeBearing(-dx, dy);
    }
    targetRange = rangeApprox(dx, dy);
    return targetRange;
}

// ==== seg000:0xc82d ====
int16 computeBombFallPitch() {
    return (int16)((uint32)((int32)(0x4000 - abs(ourPitch)) << 12) / (uint32)(uint16)(scaledAltitude + 0x1000)) - 0x4000;
}

// ==== seg000:0xc864 ====
int16 getTargetShape(int16 targetIdx) {
    if (targetObjectTable[targetIdx].flags & TARGETF_DESTROYED) {
        return (isTargetOverWater(targetIdx) ? waterWreckShape[0] : groundWreckageObjectShape[0]) + SHAPEF_REGION;
    } else {
        return targetObjectTable[targetIdx].objectIdx;
    }
}

// ==== seg000:0xc8a4 ====
int16 isTargetOverWater(int16 targetIdx) {
    int16 category;

    category = unitSideTable[targetObjectTable[targetIdx].objectIdx & OBJECT_ID_MASK] & UNITSIDE_KIND_MASK;
    return (category == TARGETKIND_SHIP || category == TARGETKIND_OIL_RIG || category == TARGETKIND_SUB_PEN) ? 1 : 0;
}
