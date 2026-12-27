// seg000 debug code (/Zi)
#include "eg3dmap.h"
#include "eg3dview.h"
#include "egcode.h"
#include "egcombat.h"
#include "egdata.h"
#include "egframe.h"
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

/* Private helpers for this translation unit. */
void drawStringOnPage(int16 *, const char *, int16, int16, int16);
int16 mapXToScreen(int16 mapX);
int16 mapYToScreen(int16 mapY);
void drawMapLine(int16 x1, int16 y1, int16 x2, int16 y2);
void drawColorPoint(int16, int16, int16);
void drawPanelText(int16, const char *, int16);
void drawCenteredLabelBox(int16 panel, const char *text);
int16 readScreenPixel(int16 screenX, int16 screenY);

/* X position of the ammo count for each of the three weapons. */
int16 ammoCountX[3] = {65, 26, 101};
/* The lamps on the panel, see switchIndicatorColor(). Only the first four are used. */
struct PanelIndicator panelIndicators[20] = {
    {163, 191, 169, 197, 3},
    {180, 191, 186, 197, 3},
    {214, 191, 220, 197, 3},
    {197, 191, 203, 197, 3},
    {2, 133, 16, 138, 0},
    {287, 133, 297, 138, 0},
    {287, 144, 297, 149, 0},
    {287, 155, 297, 160, 0},
    {152, 114, 168, 117, 3},
    {152, 180, 168, 183, 3},
    {10, 116, 16, 120, 10},
    {19, 116, 25, 120, 10},
    {28, 116, 35, 120, 10},
    {10, 121, 16, 124, 10},
    {19, 121, 25, 124, 10},
    {28, 121, 35, 124, 10},
    {10, 125, 16, 128, 10},
    {19, 125, 25, 128, 10},
    {28, 125, 35, 128, 10},
    {4, 2, 30, 21, 13}};
int16 unusedIndicatorWords[39] = {
    7, 55, 35, 59, 7, 89, 35, 80, 37, 101, 57, 47, 38,
    74, 54, 17, 46, 54, 66, 5, 54, 31, 71, 22, 29, 74,
    33, 3, 25, 6, 26, 52, 26, 65, 27, 4, 16, 8, 20};
int16 pageDescFront[11] = {0, 2, 2, 0, 0, 0, 1, 0, 0x60, 0, 0x13F};
/* The three gfx page/viewport descriptors (11-word records): [0]=page id,
   [1]=color/mode, [2]=fill color, [7..10]=clip rect, [8]=page base/height
   select. pageFront, pageBack and pageOffscreen are the pointers the rendering code
   reads them through. */
int16 *pageFront = pageDescFront;
int16 pageDescBack[11] = {1, 2, 2, 0, 0, 0, 1, 0, 0x60, 0, 0x13F};
int16 *pageBack = pageDescBack;
int16 pageDescOffscreen[11] = {2, 2, 2, 0, 0, 0, 0, 0, 0xC7, 0, 0x13F};
int16 *pageOffscreen = pageDescOffscreen;
int16 viewParamsMap[11] = {0, 2, 2, 0, 0, 0, 1, 0x70, 0xA8, 0x18, 0x60};
int16 *mapViewParams = viewParamsMap;
int16 unusedPageDesc2[11] = {0, 2, 2, 0, 0, 0, 1, 124, 196, 176, 280};
int16 *unusedPage = unusedPageDesc2;
int16 viewParamsTarget[11] = {0, 2, 2, 0, 0, 0, 1, 0x80, 0xB8, 0xE8, 0x130};
int16 *targetViewParams = viewParamsTarget;

/* blitScopeSymbol() sprite descriptor. */
struct SpriteParams gaugeSpriteParams = {
    0, 0, 0, 0, 0, 0, 7, 7, /* bufPtr,srcX,srcY,page,dstX,dstY,width,height */
    {0x68, 0},
    0xAF,
    {0, 0x78, 0},
    0xC7,
    0x00,                          /* +0x10..0x17 config bytes */
    0x10,                          /* flags */
    {0x01, 0x01, 0x00, 0x01, 0x00} /* pad19 */
};

/* blitSprite() sprite descriptor. */
struct SpriteParams blitSpriteParams = {
    0, 0, 0, 0, 0, 0, 0, 0, /* bufPtr,srcX,srcY,page,dstX,dstY,width,height */
    {0, 0},
    0x61,
    {0, 0, 0},
    0x3F,
    0x01,                          /* +0x10..0x17 config bytes */
    0x01,                          /* flags */
    {0x01, 0x01, 0x00, 0x01, 0x00} /* pad19[0] init */
};

/* mapZoomLevel: tactical-map zoom level (declared dw, used as a small int). */
int16 mapZoomLevel = 8;

/* radarScopeRange: radar range. mapCenterX/590: standalone int16 scalars.
 * topMessageTimer/bottomMessageTimer: tacmap blink/dwell countdown timers. */
int16 radarScopeRange = 1;
int16 mapCenterX = 0;
int16 mapCenterY = 0;
int16 topMessageTimer = 0;
int16 bottomMessageTimer = 0;

// ==== seg000:0x8e38 ====

void clearRadarPanel(void) {
    drawPanelText(2, "", 0);
}

// ==== seg000:0x8e50 ====
void renderHudFrame(int16 unused) {
    int16 pointX, wayIconX, rawBearing, climbMarkerY, pointY, stepAngle, speedBarLen, prevX, prevY, markerX, markerY, seekerDx, seekerDy;
    char seekerShift;
    currentBufPage = gfx_getDisplayPage();
    // probably x,y
    seekerDx = waypoints[waypointIndex].mapX - jetCoarsePosX;
    seekerDy = waypoints[waypointIndex].mapY - jetCoarsePosY;
    navBearingAngle = computeBearing(seekerDx, -seekerDy);
    if (cockpitVisible != 0) {
        if (playerHitReceivedFlag != 0) {
            playerHitReceivedFlag = 0;
            if (!(curViewNo & VIEWF_EXTERNAL)) {
                setDrawColor(COLOR_FLAMING);
                fillRectBoth(0, 0, 319, 96);
                gfx_setDacAnimCount(60);
            }
        }
        hudDrawnFlag = 1;
        if (curViewNo == VIEW_COCKPIT && halfScaleRender == 0) {
            // draw stick position indicator
            if (!commonInfo->setupUseJoy) {
                setDrawColor(COLOR_BLACK);
                drawViewportLine(277, 83, 293, 83);
                drawViewportLine(293, 83, 293, 95);
                drawViewportLine(293, 95, 277, 95);
                drawViewportLine(277, 95, 277, 83);
                drawViewportLine(285, 89, 285, 89);
                setDrawColor(COLOR_WHITE);
                markerX = ((int16)(joyAxes[0] - 120) >> 4) + 285;
                markerY = ((int16)((joyAxes[1] * 3) - 360) >> 6) + 89;
                drawViewportLine(markerX - 1, markerY, markerX + 1, markerY);
                drawViewportLine(markerX, markerY + 1, markerX, markerY - 1);
            }
            if (ownAircraftFlags & 0x200) {
                setDrawColor(COLOR_WHITE);
                drawViewportLine(156, 89, 164, 89);
                drawViewportLine(160, 86, 160, 92);
            }
            setDrawColor(nightMode != 0 ? COLOR_RED : COLOR_BLACK);
            speedBarLen = clampRange((((slowestLevelAirspeed - currentSpeedKnots) * 2) / 5) + 29, 0, 61);
            if (speedBarLen) drawViewportLine(72, 85 - speedBarLen, 72, 85);
            drawViewportLine(247, 56, 247, clampRange(56 - (climbRateY >> 4), 20, 85));
            if ((ownAircraftFlags & PLAYERF_GEAR_UP) == 0 && (frameTick & 1) != 0 && gameVars->flightRealism != 0 && climbRateY < 0) {
                climbMarkerY = (((targetObjectTable[landingBaseIndex].flags & TARGETF_CARRIER ? 0x100 : 0x80) / gameVars->flightRealism) >> 4) + 56;
                setDrawColor(COLOR_WHITE);
                drawViewportLine(242, climbMarkerY - 2, 244, climbMarkerY);
                drawViewportLine(242, climbMarkerY + 2, 244, climbMarkerY);
            }
            // stall warning display
            if (currentSpeedKnots < slowestLevelAirspeed && surfaceGroundHeight != scaledAltitude && frameTick & 1) {
                drawStringActivePage("stall warning", 132, 30, COLOR_WHITE);
            }
            if (curCombatMode == WEAPONTYPE_UNUSED || curCombatMode == WEAPONTYPE_AIR_TO_GROUND) {
                setDrawColor(COLOR_LIGHTGRAY);
                flightPathCueRow = (flightPathPitchOffset >> 6) + 56;
                if (flightPathCueRow > 10 && flightPathCueRow < 111) {
                    blitSprite(154, flightPathCueRow - 4, 0x94, 21, 11, 7, 0xf);
                }
            }
            if (curCombatMode == WEAPONTYPE_AIR_TO_AIR) {
                seekerShift = halfScaleRender + 4;
                markerX = (missileSeekerCirclePosX >> seekerShift) + 159;
                markerY = (missileSeekerCirclePosY >> seekerShift) + 56;
                if (markerX > 10 && markerX < 309 && markerY > 8 && markerY < 91) {
                    blitSprite(markerX - 6, markerY - 5, 0x91, 0x4, 0xd, 0xb, 0xe);
                }
                if (weaponSpecs[playerWeapons[weaponSlots[weaponSlotIndex].weaponIdx].specIndex].weaponClass == WCLASS_AIR_TO_AIR) {
                    setDrawColor((uint8)gfxModeUnset != 0 ? COLOR_WHITE : COLOR_LIGHTGRAY);
                    for (stepAngle = 0; stepAngle <= 0x100; stepAngle += 0x10) {
                        rawBearing = stepAngle << 8;
                        pointX = sinMul(rawBearing, 40) + 159;
                        pointY = 56 - cosMul(rawBearing, 35);
                        if (stepAngle != 0) drawViewportLine(pointX, pointY, prevX, prevY);
                        prevX = pointX;
                        prevY = pointY;
                    }
                }
            }
            drawNumber(currentSpeedKnots, 80, 54, COLOR_WHITE);
            if (altitude <= 20000) {
                drawNumber(altitude < 100 ? altitude : (altitude / 5) * 5, 228, 54, COLOR_WHITE);
            }
            if ((int16)timeAccelMode > 1) {
                drawStringBothPages("ACCEL", 150, 4, COLOR_WHITE);
            }
            if (ownAircraftFlags & PLAYERF_TRAINING) {
                drawStringBothPages("TRAINING", 234, 16, COLOR_WHITE);
            }
            if (autopilotAltitude != 0) {
                drawStringBothPages("AUTOPILOT", 236, 90, COLOR_WHITE);
            }
            wayIconX = clampRange((((int16)(navBearingAngle - ourHeading) >> 6) / 3) + 159, 89, 229);
            setDrawColor(COLOR_LIGHTCYAN);
            drawViewportLine(wayIconX - 2, 15, wayIconX, 17);
            drawViewportLine(wayIconX, 17, wayIconX + 2, 15);
            drawViewportLine(wayIconX - 2, 15, wayIconX + 2, 15);
        } else {
        }
        drawRadarScope(currentBufPage);
    }
    if (topMessageTimer != 0 && ((curViewNo == VIEW_COCKPIT && halfScaleRender == 0) || (directorMode != 0))) {
        drawStringActivePage(viewMessageText, (40 - ((int16)strlen(viewMessageText) >> 1)) * 4, 24, COLOR_WHITE);
        topMessageTimer--;
        if (demoMode == 1) {
            drawStringActivePage("Press any key to play", 120, 1, nightMode != 0 ? 0xe : 0);
        }
    }
    if (bottomMessageTimer != 0 && curViewNo == VIEW_COCKPIT && halfScaleRender == 0) {
        drawStringActivePage(hudMsgShown, (40 - ((int16)strlen(hudMsgShown) >> 1)) * 4, 90, COLOR_WHITE);
        bottomMessageTimer--;
    }
}

#ifndef NO_ASM
/* Nothing calls this */
// ==== seg000:0x9485 ====
void setMapMode(int16 mapMode) {
    if (cockpitVisible == 0) {
        return;
    }
    switch (mapMode) {
    case 0:
        redrawTacMap(jetCoarsePosX, jetCoarsePosY);
        break;
    case 1:
        drawPanelText(1, "Tac", 0);
        break;
    }
    leftScreenDisplayState = mapMode;
}
#endif

// ==== seg000:0x94d0 ====
void setActivePanel(int16 panelId) {
    int16 unused[10];

    (void)unused;
    if (cockpitVisible == 0) {
        return;
    }
    switch (panelId) {
    case PANEL_TRACKCAM:
        strcpy(stringBuffer, "TrackCam ");
        switch (eyeDirectionDelta) {
        case 0:
            strcat(stringBuffer, "Ahead");
            break;
        case (int16)0x8000:
            strcat(stringBuffer, "Rear");
            break;
        case 0x4000:
            strcat(stringBuffer, "Right");
            break;
        case (int16)0xC000:
            strcat(stringBuffer, "Left");
            break;
        }
        drawPanelText(2, stringBuffer, 3);
        break;
    }
    rightPanelState = panelId;
}

// ==== seg000:0x957a ====
void refreshActivePanel(int16 panelId) {
    int16 unused;

    (void)unused;
    if (panelId == rightPanelState) {
        setActivePanel(panelId);
    }
}

// ==== seg000:0x9595 ====
void initTacMapView(void) {
    leftScreenDisplayState = MAPMODE_MAP;
    scopeClipBoundXMin = 24;
    scopeClipBoundXMax = 96;
    scopeClipBoundYMin = 112;
    scopeLimitBoundYMax = 168;
    unusedMapAreaExtentX = 72;
    unusedMapAreaExtentY = 56;
    zoomIn();
}

// ==== seg000:0x95c9 ====
void redrawTacMap(int16 centerX, int16 centerY) {
    int16 screenX, screenY;
    char unusedH0[6];
    int16 oldPage, unusedH, targetIdx;

    (void)unusedH;
    (void)unusedH0;

    leftScreenDisplayState = MAPMODE_MAP;
    if (cockpitVisible == 0) {
        return;
    }
    drawPanelText(1, "Map", 0);
    targetIdx = 72 << (9 - mapZoomLevel);
    mapCenterX = clampRange(sinMul(ourHeading, 0x4000 >> mapZoomLevel) + centerX, targetIdx, 0x7fff - targetIdx);
    targetIdx = (56 << (9 - mapZoomLevel)) / 3 * 4;
    mapCenterY = clampRange(centerY - cosMul(ourHeading, 0x4000 >> mapZoomLevel), targetIdx, 0x7fff - targetIdx);
    selectColorLut(commonInfo->gfxModeNum != 0 ? 0 : 3);
    gfx_setFadeSteps(19);
    renderMapTerrain(mapViewParams, mapCenterX / 2, 0x4000 - mapCenterY / 2, 9 - mapZoomLevel);
    if (gameVars->theater < THEATER_VIETNAM) {
        gfx_setFadeSteps(12);
    } else {
        gfx_setFadeSteps(16);
    }
    oldPage = currentBufPage;
    currentBufPage = gfx_getDisplayPage();
    for (targetIdx = 1; targetIdx < mapObjTotal; targetIdx++) {
        if (targetObjectTable[targetIdx].threatType != 0 && !(targetObjectTable[targetIdx].flags & TARGETF_DESTROYED) &&
            objectToScreen(targetObjectTable[targetIdx].mapX, targetObjectTable[targetIdx].mapY, &screenX, &screenY)) {
            blitSprite(screenX - 1, screenY - 1, 0xa4, 0, 4, 4, 0);
        }
        if (((targetObjectTable[targetIdx].flags & (TARGETF_AIRFIELD | TARGETF_DESTROYED | TARGETF_FRIENDLY)) == (TARGETF_AIRFIELD | TARGETF_FRIENDLY) || (targetObjectTable[targetIdx].flags & TARGETF_CARRIER)) &&
            objectToScreen(targetObjectTable[targetIdx].mapX, targetObjectTable[targetIdx].mapY, &screenX, &screenY)) {
            blitSprite(screenX - 1, screenY - 1, (uint8)gfxModeUnset != 0 ? 0xac : 0xb0, 0, 4, 4, 0);
        }
    }
    for (targetIdx = 0; targetIdx < 2; targetIdx++) {
        if (!(ownAircraftFlags & (PLAYERF_PRIMARY_DONE >> targetIdx)) &&
            objectToScreen(waypoints[targetIdx + 1].mapX, waypoints[targetIdx + 1].mapY, &screenX, &screenY)) {
            blitSprite(screenX - 1, screenY - 1, (uint8)gfxModeUnset != 0 ? 0xb4 : 0xa8, 0, 4, 4, 0);
        }
    }
    currentBufPage = oldPage;
    if ((char)gfx_getDisplayPage() == 0) {
        saveMapPanel();
    } else {
        gfx_copyRect(*pageBack, 24, 112, *pageOffscreen, 24, 112, 72, 56);
    }
    restoreMapPanelBothPages();
    resetAircraftTerrainColors();
}

// ==== seg000:0x9875 ====
void zoomIn(void) {
    if (curViewNo & VIEWF_EXTERNAL) {
        externalCamDist--;
    } else {
        if (leftScreenDisplayState == MAPMODE_MAP && mapZoomLevel < 9) {
            mapZoomLevel++;
            redrawTacMap(jetCoarsePosX, jetCoarsePosY);
        }
        if (leftScreenDisplayState == MAPMODE_RADAR) {
            radarScopeRange++;
        }
    }
}

// ==== seg000:0x98b1 ====
void zoomOut(void) {
    if (curViewNo & VIEWF_EXTERNAL) {
        externalCamDist++;
    } else {
        if (leftScreenDisplayState == MAPMODE_MAP && mapZoomLevel > 2) {
            mapZoomLevel--;
            redrawTacMap(jetCoarsePosX, jetCoarsePosY);
        }
        if (leftScreenDisplayState == MAPMODE_RADAR && radarScopeRange != 0) {
            radarScopeRange--;
        }
    }
}

// ==== seg000:0x98fa ====
int16 mapXToScreen(int16 mapX) {
    return ((mapX - mapCenterX) >> (10 - mapZoomLevel)) + 60;
}

// ==== seg000:0x9915 ====
int16 mapYToScreen(int16 mapY) {
    return (((mapY - mapCenterY) >> (10 - mapZoomLevel)) * 3 >> 1 >> 1) + 140;
}

// ==== seg000:0x993a ====
int16 plotMapObject(int16 mapX, int16 mapY, int16 color, int16 big) {
    int16 screenX, screenY;
    if (leftScreenDisplayState != MAPMODE_MAP || cockpitVisible == 0) {
        return 0;
    }
    screenX = mapXToScreen(mapX);
    screenY = mapYToScreen(mapY);
    if (color != -1 && screenX >= scopeClipBoundXMin && screenX < scopeClipBoundXMax - 1 && screenY >= scopeClipBoundYMin && screenY < scopeLimitBoundYMax - 1) {
        drawColorPoint(screenX, screenY, color);
        if (big != 0) {
            drawColorPoint(screenX + 1, screenY, color);
            drawColorPoint(screenX, screenY + 1, color);
            drawColorPoint(screenX + 1, screenY + 1, color);
        }
        return 0;
    } else {
        return 1;
    }
}

// ==== seg000:0x99ec ====
int16 objectToScreen(int16 mapX, int16 mapY, int16 *outScreenX, int16 *outScreenY) {
    if (cockpitVisible == 0) {
        return 0;
    }
    *outScreenX = mapXToScreen(mapX);
    *outScreenY = mapYToScreen(mapY);
    if (scopeClipBoundXMin < *outScreenX && scopeClipBoundXMax - 1 > *outScreenX &&
        scopeClipBoundYMin < *outScreenY && scopeLimitBoundYMax - 1 > *outScreenY) {
        return 1;
    } else {
        return 0;
    }
}

// ==== seg000:0x9a4d ====
int16 readMapPixelColor(int16 mapX, int16 mapY) {
    int16 screenX, screenY, color;
    if (leftScreenDisplayState != MAPMODE_MAP) return 0;
    screenX = mapXToScreen(mapX);
    screenY = mapYToScreen(mapY);
    screenX = clampRange(screenX, scopeClipBoundXMin, scopeClipBoundXMax);
    screenY = clampRange(screenY, scopeClipBoundYMin, scopeLimitBoundYMax);
    color = -1;
    if (screenX > scopeClipBoundXMin && screenX < scopeClipBoundXMax && screenY > scopeClipBoundYMin && screenY < scopeLimitBoundYMax) {
        color = readScreenPixel(screenX, screenY);
    }
    return color;
}

// ==== seg000:0x9adb ====
void drawMapRangeArc(int16 centerX, int16 centerY, int16 radius, int16 color, int16 connectLines, int16 startAngle, int16 endAngle) {
    int16 angleFixed, dashX, dashBearing, x, dashY, unusedE, y;

    (void)unusedE;

    if (endAngle < startAngle) {
        startAngle += 0x100;
    }
    setDrawColor(color);
    for (dashBearing = startAngle; dashBearing <= endAngle; dashBearing += 0x10) {
        angleFixed = dashBearing << 8;
        x = sinMul(angleFixed, radius) + centerX;
        y = centerY - cosMul(angleFixed, radius);
        if ((uint16)x > 0xC000u) {
            x = 0;
        }
        if ((uint16)y > 0xC000u) {
            y = 0;
        }
        if (dashBearing != startAngle && connectLines != 0) {
            drawMapLine(x, y, dashX, dashY);
        } else {
            plotMapObject(x, y, color, 0);
        }
        dashX = x;
        dashY = y;
    }
}

// ==== seg000:0x9b98 ====
void drawMapLine(int16 x1, int16 y1, int16 x2, int16 y2) {
    drawClippedLineRegion(mapXToScreen(x1), mapYToScreen(y1), mapXToScreen(x2), mapYToScreen(y2), scopeClipBoundXMin, scopeClipBoundXMax, scopeClipBoundYMin, scopeLimitBoundYMax, 1);
}

// ==== seg000:0x9be1 ====
void drawScreenLineBothPages(int16 x1, int16 y1, int16 x2, int16 y2) {
    drawClippedLineRegion(x1, y1, x2, y2, 0, 319, 0, 199, 1);
}

// ==== seg000:0x9c0c ====
void drawViewportLine(int16 x1, int16 y1, int16 x2, int16 y2) {
    int16 viewHeight, viewWidth;
    viewWidth = pageFront[10] - pageFront[9] + 1;
    viewHeight = pageFront[8] - pageFront[7] + 1;
    gfx_setBlitOffset(gfx_calcRowAddr(pageFront[9], pageFront[7]));
    clipMaxX = viewWidth - 1;
    clipMaxY = viewHeight - 1;
    gfx_setColor(pageFront[2]);
    lineX1 = x1;
    lineY1 = y1;
    lineX2 = x2;
    lineY2 = y2;
    drawClipLineGlobal();
    gfx_nop23();
}

// ==== seg000:0x9c84 ====
void drawClippedLineRegion(int16 x1, int16 y1, int16 x2, int16 y2, int16 clipLeft, int16 clipRight, int16 clipTop, int16 clipBottom, int16 drawBothPages) {
    int16 clipHeight, clipWidth;
    clipWidth = clipRight - clipLeft + 1;
    clipHeight = clipBottom - clipTop + 1;
    gfx_setBlitOffset(gfx_calcRowAddr(clipLeft, clipTop));
    clipMaxX = clipWidth - 1;
    clipMaxY = clipHeight - 1;
    gfx_setColor(pageFront[2]);
    lineX1 = x1 - clipLeft;
    lineY1 = y1 - clipTop;
    lineX2 = x2 - clipLeft;
    lineY2 = y2 - clipTop;
    drawClipLineGlobal();
    gfx_nop23();
    if (drawBothPages != 0) {
        currentBufPage = gfx_getDisplayPage();
        gfx_setPageN(currentBufPage == 0);
        gfx_setColor(pageFront[2]);
        lineX1 = x1 - clipLeft;
        lineY1 = y1 - clipTop;
        lineX2 = x2 - clipLeft;
        lineY2 = y2 - clipTop;
        drawClipLineGlobal();
        gfx_setPageN(currentBufPage != 0);
        gfx_nop23();
    }
    clipMaxX = 319;
    clipMaxY = 199;
    gfx_setBlitOffset(0);
}

// ==== seg000:0x9d86 ====
void drawScreenLineOnePage(int16 x1, int16 y1, int16 x2, int16 y2) {
    drawClippedLineRegion(x1, y1, x2, y2, 0, 319, 0, 199, 0);
}

// ==== seg000:0x9db0 ====
void drawHudViewLine(int16 x1, int16 y1, int16 x2, int16 y2) {
    if (halfScaleRender != 0) {
        if (gameVars->flightRealism < 2) {
            drawViewportLine(x1, y1, x2, y2);
        } else {
            drawClippedLineRegion(x1, y1, x2, y2, 104, 216, 62, 96, 0);
        }
    } else if (difficulty != DIFFICULTY_ROOKIE) {
        drawClippedLineRegion(x1, y1, x2, y2, 48, 271, 15, 96, 0);
    } else {
        drawViewportLine(x1, y1, x2, y2);
    }
}

// ==== seg000:0x9e44 ====
void setDrawColor(int16 color) {
    pageFront[2] = color;
    pageBack[2] = color;
}

// ==== seg000:0x9e5d ====
void fillRectBoth(int16 x1, int16 y1, int16 x2, int16 y2) {
    fillSpanRect(pageFront, x1, y1, x2, y2);
    fillSpanRect(pageBack, x1, y1, x2, y2);
}

// ==== seg000:0x9e94 ====
void drawColorPoint(int16 screenX, int16 screenY, int16 color) {
    setDrawColor(color);
    drawScreenLineBothPages(screenX, screenY, screenX, screenY);
}

// ==== seg000:0x9eb6 ====
void switchIndicatorColor(int16 indicatorIdx, int16 color) {
    if (cockpitVisible == 0) return;
    if (panelIndicators[indicatorIdx].color != color) {
        gfx_switchColor(pageFront, panelIndicators[indicatorIdx].x1, panelIndicators[indicatorIdx].y1, panelIndicators[indicatorIdx].x2, panelIndicators[indicatorIdx].y2, panelIndicators[indicatorIdx].color, color);
        gfx_switchColor(pageBack, panelIndicators[indicatorIdx].x1, panelIndicators[indicatorIdx].y1, panelIndicators[indicatorIdx].x2, panelIndicators[indicatorIdx].y2, panelIndicators[indicatorIdx].color, color);
        panelIndicators[indicatorIdx].color = color;
    }
}

#ifndef NO_ASM
/* Nothing calls this */
// ==== seg000:0x9f47 ====
void drawPanelTextAt(int16 panel, int16 column, int16 row, const char *text, int16 color) {
    if (cockpitVisible != 0) {
        if (panel == 1) {
            drawStringBothPages(text, column * 4 + 40, row * 6 + 124, color);
        }
        if (panel == 2) {
            drawStringBothPages(text, column * 4 + 176, row * 6 + 124, color);
        }
    }
}
#endif

// ==== seg000:0x9fad ====
void drawPanelText(int16 panel, const char *text, int16 color) {
    fillPanelBox(panel, color);
    drawCenteredLabelBox(panel, text);
}

// ==== seg000:0x9fcc ====
void fillPanelBox(int16 panelId, int16 color) {
    setDrawColor(color);
    if (panelId == 1) {
        fillRectBoth(24, 112, 96, 168);
    }
    if (panelId == 2) {
        fillRectBoth(120, 104, 199, 175);
    }
    if (panelId == 3) {
        fillRectBoth(232, 128, 304, 184);
    }
}

// ==== seg000:0xa030 ====
/* Turned off in the original, which jumps over the code */
void drawCenteredLabelBox(int16 panel, const char *text) {
#ifndef NO_ASM
    int16 x, y, right;
    return;
    if (strlen(text) == 0 || cockpitVisible == 0) return;
    if (panel == 1) {
        x = 24;
        right = 96;
        y = 112;
    } else {
        x = 120;
        right = 199;
        y = 104;
    }
    y -= 8;
    setDrawColor(COLOR_DARKGRAY);
    fillRectBoth(x + 5, y, right - 5, y + 4);
    drawStringBothPages(text, ((x + right) >> 1) - strlen(text) * 2, y, COLOR_LIGHTCYAN);
#endif
}

// ==== seg000:0xa0cb ====
void drawStringBothPages(const char *text, int16 screenX, int16 screenY, int16 color) {
    drawStringOnPage(pageFront, text, screenX, screenY, color);
    drawStringOnPage(pageBack, text, screenX, screenY, color);
}

// ==== seg000:0xa0fe ====
void drawStringActivePage(const char *text, int16 screenX, int16 screenY, int16 color) {
    if (currentBufPage == 0) {
        drawStringOnPage(pageFront, text, screenX, screenY, color);
    } else {
        drawStringOnPage(pageBack, text, screenX, screenY, color);
    }
}

// ==== seg000:0xa13a ====
void drawStringOnPage(int16 *strStruct, const char *text, int16 screenX, int16 screenY, int16 color) {
    strStruct[6] = 0;
    strStruct[4] = screenX;
    strStruct[5] = screenY;
    strStruct[2] = color;
#ifdef BUGFIX
    gfx_drawString(strStruct, strupr((char *)text));
#else
    gfx_drawString(strStruct, strupr((char *)text), strlen(text));
#endif
}

// ==== seg000:0xa183 ====
void drawNumber(int16 value, int16 x, int16 y, int16 color) {
    char buf[20];
    itoa(value, buf, 10);
    drawStringBothPages(buf, x, y, color);
}

// ==== seg000:0xa1b1 ====
int16 readScreenPixel(int16 screenX, int16 screenY) {
    callRegsSet.h.ah = 0x0D;
    callRegsSet.x.cx = screenX;
    callRegsSet.x.dx = screenY;
    callRegsSet.h.bh = 0;
    int86(0x10, &callRegsSet, &callRegsSet);
    return callRegsSet.h.al;
}

// ==== seg000:0xa1e4 ====
void showTopMessage(const char *src) {
    strcpy(viewMessageText, src);
    topMessageTimer = framesPerSecond * 3;
}

// ==== seg000:0xa204 ====
void showBottomMessage(char *message) {
    strcpy(hudMsgShown, message);
    bottomMessageTimer = framesPerSecond * 3;
}

// ==== seg000:0xa224 ====
int16 weaponEffectOnTarget(int16 weaponIdx, int16 targetIdx) {
    return targetCompatTable[weaponIdx * 13 + (unitSideTable[targetObjectTable[targetIdx].nameIndex & 0x7f] & 0xf)];
}
