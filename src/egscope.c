// seg000 optimized code (/Ot)
#include "egcode.h"
#include "egdata.h"
#include "egmath.h"
#include "egdraw.h"
#include "egtypes.h"
#include "egscope.h"
#include "slot.h"
#include "const.h"

#include <dos.h>
#include <bios.h>

/* Private helpers for this translation unit. */
void drawScopeMarkerBox(int16 centerX, int16 centerY, int16 color);
void projectScopePoint(int16 mapX, int16 mapY);
void blitScopeSymbol(int16 srcCol, int16 srcRow, int16 destX, int16 destY);

void drawRadarScope(char page) {
    int16 symbolNum, startX, altClass, startY, altDiff, n, gridX, gridCount, minLo, scopeZoom, gridY;
    scopeZoom = radarScopeRange + 1;
    setDrawColor(COLOR_BLACK);
    fillSpanRect(page == 0 ? pageFront : pageBack, SCOPE_PANEL_X1, SCOPE_PANEL_Y1, SCOPE_PANEL_X2, SCOPE_PANEL_Y2);
    setDrawColor(COLOR_DARKGRAY);
    gridCount = 1;
    if (radarScopeRange < 2 && graphicsDetails != 0) {
        gridCount = (1 << (2 - radarScopeRange)) + 1;
    }
    minLo = 1 - gridCount;
    gridX = jetCoarsePosX & 0xf800;
    gridY = jetCoarsePosY & 0xf800;
    n = minLo * 2;
    while (gridCount * 2 >= n) {
        projectScopePoint(n * 0x400 + gridX, gridY + 0x1c00);
        startX = vtxScratch.vproj.x.lo;
        startY = vtxScratch.vproj.y.lo;
        projectScopePoint(n * 0x400 + gridX, gridY - 0x1800);
        drawClippedLineRegion(startX, startY, vtxScratch.vproj.x.lo, vtxScratch.vproj.y.lo, SCOPE_PANEL_X1, SCOPE_PANEL_X2, SCOPE_PANEL_Y1, SCOPE_PANEL_Y2, 0);
        n += 2;
    }
    n = minLo * 2;
    while (gridCount * 2 >= n) {
        projectScopePoint(gridX + 0x1c00, n * 0x400 + gridY);
        startX = vtxScratch.vproj.x.lo;
        startY = vtxScratch.vproj.y.lo;
        projectScopePoint(gridX - 0x1800, n * 0x400 + gridY);
        drawClippedLineRegion(startX, startY, vtxScratch.vproj.x.lo, vtxScratch.vproj.y.lo, SCOPE_PANEL_X1, SCOPE_PANEL_X2, SCOPE_PANEL_Y1, SCOPE_PANEL_Y2, 0);
        n += 2;
    }
    for (n = 0; n < mapPlanesNumber; n++) {
        if ((mapPlaneList[n].flags & AIRCRAFTF_PRESENT) && mapPlaneList[n].speed != 0) {
            projectScopePoint(mapPlaneList[n].mapX, mapPlaneList[n].mapY);
            if (screenProjectedDist != -1) {
                if (curCombatMode == WEAPONTYPE_AIR_TO_AIR && n == airTargetLock) {
                    drawScopeMarkerBox(vtxScratch.vproj.x.lo, vtxScratch.vproj.y.lo, COLOR_LIGHTGRAY);
                }
                if (scopeSweepTimer > 0 && n == 0xffff - arcLabelTarget) {
                    drawScopeMarkerBox(vtxScratch.vproj.x.lo, vtxScratch.vproj.y.lo, arcLineColor);
                }
                symbolNum = mapPlaneList[n].heading - ourHeading + 0x800;
                altDiff = mapPlaneList[n].alt - scaledAltitude;
                altClass = 0;
                if (altDiff < -1000) {
                    altClass = 1;
                }
                if (altDiff > 1000) {
                    altClass = 2;
                }
                blitScopeSymbol((symbolNum >> 12) & 0xf, altClass, vtxScratch.vproj.x.lo, vtxScratch.vproj.y.lo);
            }
        }
    }
    for (n = 0; n < PROJECTILE_COUNT; n++) {
        if (projectiles[n].ttl != 0) {
            projectScopePoint(projectiles[n].mapX, projectiles[n].mapY);
            if (screenProjectedDist != -1) {
                if (weaponSpecs[projectiles[n].specIdx].weaponClass <= WCLASS_HEAT_REAR) {
                    setDrawColor(COLOR_LIGHTRED);
                } else {
                    setDrawColor(COLOR_YELLOW);
                }
                if (weaponSpecs[projectiles[n].specIdx].weaponClass == WCLASS_RADAR_3) {
                    setDrawColor((uint8)gfxModeUnset != 0 ? COLOR_DARKGRAY : COLOR_FLAMING);
                }
                if (!(projectiles[n].alt & 1)) {
                    setDrawColor(COLOR_LIGHTGRAY);
                }
                if (n >= PROJECTILE_ENEMY_COUNT) {
                    setDrawColor(COLOR_WHITE);
                }
                symbolNum = projectiles[n].heading - ourHeading;
                drawScreenLineOnePage(vtxScratch.vproj.x.lo, vtxScratch.vproj.y.lo, vtxScratch.vproj.x.lo - sinMul(symbolNum, scopeZoom), cosMul(symbolNum, scopeZoom) + vtxScratch.vproj.y.lo);
            }
        }
    }
    for (n = 0; n < mapObjTotal; n++) {
        if (!(targetObjectTable[n].flags & TARGETF_DESTROYED)) {
            projectScopePoint(targetObjectTable[n].mapX, targetObjectTable[n].mapY);
            if (screenProjectedDist != -1) {
                if (curCombatMode == WEAPONTYPE_AIR_TO_GROUND && n == groundTargetLock) {
                    drawScopeMarkerBox(vtxScratch.vproj.x.lo, vtxScratch.vproj.y.lo, COLOR_LIGHTGRAY);
                }
                symbolNum = 5;
                if (targetObjectTable[n].flags & (TARGETF_AIRFIELD | TARGETF_CARRIER)) {
                    symbolNum = (((-ourHeading + 0x1000) >> 13) & 3) + 8;
                }
                if (targetObjectTable[n].threatType != 0) {
                    symbolNum = 1;
                }
                if (targetObjectTable[n].flags & TARGETF_BOAT) {
                    symbolNum = 7;
                }
                if (n == targetData[0].targetIdx || n == targetData[1].targetIdx) {
                    symbolNum = 6;
                }
                blitScopeSymbol(symbolNum, 3, vtxScratch.vproj.x.lo, vtxScratch.vproj.y.lo);
            }
        }
    }
    projectScopePoint(jetCoarsePosX, jetCoarsePosY);
    if (screenProjectedDist != -1) {
        blitScopeSymbol(0, 3, vtxScratch.vproj.x.lo, vtxScratch.vproj.y.lo);
    }
    for (n = 0; n < 4; n++) {
        if (decoys[n].ttl != 0) {
            projectScopePoint(decoys[n].mapX, decoys[n].mapY);
            if (screenProjectedDist != -1) {
                switch (decoys[n].type) {
                case DECOY_FLARE:
                    blitScopeSymbol(2, 3, vtxScratch.vproj.x.lo, vtxScratch.vproj.y.lo);
                    break;
                case DECOY_CHAFF:
                    blitScopeSymbol(3, 3, vtxScratch.vproj.x.lo, vtxScratch.vproj.y.lo);
                    break;
                }
            }
        }
    }
}

// ==== seg000:0xa740 ====
void drawScopeMarkerBox(int16 centerX, int16 centerY, int16 color) {
    setDrawColor(color);
    drawScreenLineOnePage(vtxScratch.vproj.x.lo - 4, vtxScratch.vproj.y.lo - 3, vtxScratch.vproj.x.lo + 4, vtxScratch.vproj.y.lo - 3);
    drawScreenLineOnePage(vtxScratch.vproj.x.lo + 4, vtxScratch.vproj.y.lo - 3, vtxScratch.vproj.x.lo + 4, vtxScratch.vproj.y.lo + 3);
    drawScreenLineOnePage(vtxScratch.vproj.x.lo + 4, vtxScratch.vproj.y.lo + 3, vtxScratch.vproj.x.lo - 4, vtxScratch.vproj.y.lo + 3);
    drawScreenLineOnePage(vtxScratch.vproj.x.lo - 4, vtxScratch.vproj.y.lo + 3, vtxScratch.vproj.x.lo - 4, vtxScratch.vproj.y.lo - 3);
}

// ==== seg000:0xa7c4 ====

void projectScopePoint(int16 mapX, int16 mapY) {
    int16 scaledX, scaledY;
    char shift;
    screenProjectedDist = 0;
    shift = 7 - radarScopeRange;
    scaledX = (mapX - jetCoarsePosX) >> shift;
    scaledY = (jetCoarsePosY - mapY) >> shift;
    vtxScratch.vproj.x.lo = cosMul(ourHeading, scaledX) - sinMul(ourHeading, scaledY);
    vtxScratch.vproj.y.lo = cosMul(ourHeading, scaledY) + sinMul(ourHeading, scaledX);
    vtxScratch.vproj.x.lo += 160;
    vtxScratch.vproj.y.lo = -vtxScratch.vproj.y.lo + 152;
    if (vtxScratch.vproj.x.lo < 124 || vtxScratch.vproj.x.lo > 195) {
        screenProjectedDist = -1;
    }
    if (vtxScratch.vproj.y.lo < 107 || vtxScratch.vproj.y.lo > 172) {
        screenProjectedDist = -1;
    }
}

// ==== seg000:0xa872 ====
void blitScopeSymbol(int16 srcCol, int16 srcRow, int16 destX, int16 destY) {
    gaugeSpriteParams.bufPtr = gfxBufSeg;
    gaugeSpriteParams.srcX = srcCol * 8 + 1;
    gaugeSpriteParams.srcY = srcRow * 8 + 31;
    gaugeSpriteParams.page = (currentBufPage != 0);
    gaugeSpriteParams.dstX = destX - 3;
    gaugeSpriteParams.dstY = destY - 3;
    gaugeSpriteParams.width = 7;
    gaugeSpriteParams.height = 7;
    gfx_blitSpriteClipped(&gaugeSpriteParams);
}

// ==== seg000:0xa8c8 ====
void blitSprite(int16 destX, int16 destY, int16 srcX, int16 srcY, int16 spriteWidth, int16 spriteHeight, int16 transparent) {
    blitSpriteParams.bufPtr = gfxBufSeg;
    blitSpriteParams.srcX = srcX;
    blitSpriteParams.srcY = srcY;
    blitSpriteParams.page = (currentBufPage != 0);
    blitSpriteParams.dstX = destX;
    blitSpriteParams.dstY = destY;
    blitSpriteParams.width = spriteWidth;
    blitSpriteParams.height = spriteHeight;
    blitSpriteParams.transparent = (uint8)transparent;
    if (transparent != 0) {
        blitSpriteParams.flags = 1;
        gfx_blitSpriteClipped(&blitSpriteParams);
        return;
    }
    blitSpriteParams.flags = 0x10;
    gfx_blitSpriteOpaque(&blitSpriteParams);
}

// ==== seg000:0xa934 ====
void saveMapPanel(void) {
    gfx_copyRect(pageFront->page, MAP_PANEL_X1, MAP_PANEL_Y1, pageOffscreen->page, MAP_PANEL_X1, MAP_PANEL_Y1, MAP_PANEL_WIDTH, MAP_PANEL_HEIGHT);
}

// ==== seg000:0xa962 ====
void restoreMapPanelBothPages(void) {
    gfx_copyRect(pageOffscreen->page, MAP_PANEL_X1, MAP_PANEL_Y1, pageFront->page, MAP_PANEL_X1, MAP_PANEL_Y1, MAP_PANEL_WIDTH, MAP_PANEL_HEIGHT);
    gfx_copyRect(pageFront->page, MAP_PANEL_X1, MAP_PANEL_Y1, pageBack->page, MAP_PANEL_X1, MAP_PANEL_Y1, MAP_PANEL_WIDTH, MAP_PANEL_HEIGHT);
}

// ==== seg000:0xa9bc ====
void restoreMapPanelActivePage(void) {
    gfx_copyRect(pageOffscreen->page, MAP_PANEL_X1, MAP_PANEL_Y1, currentBufPage ? pageBack->page : pageFront->page, MAP_PANEL_X1, MAP_PANEL_Y1, MAP_PANEL_WIDTH, MAP_PANEL_HEIGHT);
}
