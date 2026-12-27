// seg000 debug code (/Zi)
#include "eg3dmap.h"
#include "eg3dview.h"
#include "egcode.h"
#include "egdata.h"
#include "egframe.h"
#include "egmath.h"
#include "egdraw.h"
#include "egtacmap.h"
#include "egtypes.h"
#include "egscope.h"
#include "log.h"
#include "slot.h"
#include "const.h"
#include "comm.h"

#include <dos.h>
#include <bios.h>
#include <string.h>

int16 unusedMapAreaExtentX;
int16 unusedMapAreaExtentY;
int16 scopeClipBoundXMin;
int16 scopeClipBoundYMin;
int16 scopeClipBoundXMax;
int16 scopeLimitBoundYMax;

/* Private helpers for this translation unit. */
int16 mapXToScreen(int16 mapX);
int16 mapYToScreen(int16 mapY);
void drawMapLine(int16 x1, int16 y1, int16 x2, int16 y2);

/* X position of the ammo count for each of the three weapons. The original has the same values again in
 * egcombat.c, as ammoCountX2. */
int16 ammoCountX[3] = {65, 26, 101};
/* The lamps on the panel, see LAMP_*. Only the first four are used. */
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
/* The two pages that are shown in turn, a third one to keep copies on, and the views
   in the panels. The code only uses the pointers. */
struct PageDesc pageDescFront = {0, TEXTMODE_VIEW, 2, 0, 0, 0, 1, 0, VIEW_BOTTOM, 0, SCREEN_MAXX};
struct PageDesc *pageFront = &pageDescFront;
struct PageDesc pageDescBack = {1, TEXTMODE_VIEW, 2, 0, 0, 0, 1, 0, VIEW_BOTTOM, 0, SCREEN_MAXX};
struct PageDesc *pageBack = &pageDescBack;
struct PageDesc pageDescOffscreen = {2, TEXTMODE_VIEW, 2, 0, 0, 0, 0, 0, SCREEN_MAXY, 0, SCREEN_MAXX};
struct PageDesc *pageOffscreen = &pageDescOffscreen;
struct PageDesc viewParamsMap = {0, TEXTMODE_VIEW, 2, 0, 0, 0, 1, MAP_PANEL_Y1, MAP_PANEL_Y2, MAP_PANEL_X1, MAP_PANEL_X2};
struct PageDesc *mapViewParams = &viewParamsMap;
struct PageDesc unusedPageDesc2 = {0, TEXTMODE_VIEW, 2, 0, 0, 0, 1, 124, 196, 176, 280};
struct PageDesc *unusedPage = &unusedPageDesc2;
struct PageDesc viewParamsTarget = {0, TEXTMODE_VIEW, 2, 0, 0, 0, 1, TARGET_PANEL_Y1, TARGET_PANEL_Y2, TARGET_PANEL_X1, TARGET_PANEL_X2};
struct PageDesc *targetViewParams = &viewParamsTarget;

/* blitScopeSymbol() sprite descriptor. */
struct SpriteParams gaugeSpriteParams = {
    0, 0, 0, 0, 0, 0, 7, 7, /* bufPtr,srcX,srcY,page,dstX,dstY,width,height */
    {0x68, 0},
    0xAF,
    {0, 0x78, 0},
    0xC7,
    0x00,                    /* +0x10..0x17 config bytes */
    0x10,                    /* flags */
    0x01,                    /* transparent */
    {0x01, 0x00, 0x01, 0x00} /* pad1A */
};

/* blitSprite() sprite descriptor. */
struct SpriteParams blitSpriteParams = {
    0, 0, 0, 0, 0, 0, 0, 0, /* bufPtr,srcX,srcY,page,dstX,dstY,width,height */
    {0, 0},
    0x61,
    {0, 0, 0},
    0x3F,
    0x01,                    /* +0x10..0x17 config bytes */
    0x01,                    /* flags */
    0x01,                    /* transparent */
    {0x01, 0x00, 0x01, 0x00} /* pad1A */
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
    drawPanelText(SCOPE_PANEL, "", COLOR_BLACK);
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
                fillRectBoth(0, 0, SCREEN_MAXX, VIEW_BOTTOM);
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
                climbMarkerY = (((targetObjectTable[landingBaseIndex].flags & TARGETF_CARRIER ? MAX_SINK_RATE_CARRIER : MAX_SINK_RATE_RUNWAY) / gameVars->flightRealism) >> 4) + 56;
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
            DEBUG_CHECK();
        }
        drawRadarScope(currentBufPage);
    }
    if (topMessageTimer != 0 && ((curViewNo == VIEW_COCKPIT && halfScaleRender == 0) || (directorMode != 0))) {
        drawStringActivePage(viewMessageText, (40 - ((int16)strlen(viewMessageText) >> 1)) * 4, 24, COLOR_WHITE);
        topMessageTimer--;
        if (demoMode == 1) {
            drawStringActivePage("Press any key to play", 120, 1, nightMode != 0 ? COLOR_YELLOW : COLOR_BLACK);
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
    case MAPMODE_MAP:
        redrawTacMap(jetCoarsePosX, jetCoarsePosY);
        break;
    case MAPMODE_RADAR:
        drawPanelText(MAP_PANEL, "Tac", COLOR_BLACK);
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
        case BEARING_NORTH:
            strcat(stringBuffer, "Ahead");
            break;
        case (int16)BEARING_SOUTH:
            strcat(stringBuffer, "Rear");
            break;
        case BEARING_EAST:
            strcat(stringBuffer, "Right");
            break;
        case (int16)BEARING_WEST:
            strcat(stringBuffer, "Left");
            break;
        }
        drawPanelText(SCOPE_PANEL, stringBuffer, COLOR_CYAN);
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
    scopeClipBoundXMin = MAP_PANEL_X1;
    scopeClipBoundXMax = MAP_PANEL_X2;
    scopeClipBoundYMin = MAP_PANEL_Y1;
    scopeLimitBoundYMax = MAP_PANEL_Y2;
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
    drawPanelText(MAP_PANEL, "Map", COLOR_BLACK);
    targetIdx = 72 << (9 - mapZoomLevel);
    mapCenterX = clampRange(sinMul(ourHeading, 0x4000 >> mapZoomLevel) + centerX, targetIdx, MAP_SIZE - 1 - targetIdx);
    targetIdx = (56 << (9 - mapZoomLevel)) / 3 * 4;
    mapCenterY = clampRange(centerY - cosMul(ourHeading, 0x4000 >> mapZoomLevel), targetIdx, MAP_SIZE - 1 - targetIdx);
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
            objectToScreen(waypoints[targetIdx + WAYPT_PRIMARY].mapX, waypoints[targetIdx + WAYPT_PRIMARY].mapY, &screenX, &screenY)) {
            blitSprite(screenX - 1, screenY - 1, (uint8)gfxModeUnset != 0 ? 0xb4 : 0xa8, 0, 4, 4, 0);
        }
    }
    currentBufPage = oldPage;
    if ((char)gfx_getDisplayPage() == 0) {
        saveMapPanel();
    } else {
        gfx_copyRect(pageBack->page, MAP_PANEL_X1, MAP_PANEL_Y1, pageOffscreen->page, MAP_PANEL_X1, MAP_PANEL_Y1, MAP_PANEL_WIDTH - 1, MAP_PANEL_HEIGHT - 1);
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
    drawClippedLineRegion(x1, y1, x2, y2, 0, SCREEN_MAXX, 0, SCREEN_MAXY, 1);
}

// ==== seg000:0x9c0c ====
void drawViewportLine(int16 x1, int16 y1, int16 x2, int16 y2) {
    int16 viewHeight, viewWidth;
    viewWidth = pageFront->clipRight - pageFront->clipLeft + 1;
    viewHeight = pageFront->clipBottom - pageFront->clipTop + 1;
    gfx_setBlitOffset(gfx_calcRowAddr(pageFront->clipLeft, pageFront->clipTop));
    clipMaxX = viewWidth - 1;
    clipMaxY = viewHeight - 1;
    gfx_setColor(pageFront->color);
    lineX1 = x1;
    lineY1 = y1;
    lineX2 = x2;
    lineY2 = y2;
    drawClipLineGlobal();
    gfx_nop23();
}
