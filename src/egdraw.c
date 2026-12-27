// seg000 debug code (/Zi)
#include "egcode.h"
#include "egdata.h"
#include "egdraw.h"
#include "egtacmap.h"
#include "egtypes.h"
#include "slot.h"
#include "const.h"

#include <dos.h>
#include <stdlib.h>
#include <string.h>

/* Private helpers for this translation unit. */
void drawStringOnPage(struct PageDesc *, const char *, int16, int16, int16);
void drawCenteredLabelBox(int16 panel, const char *text);

// ==== seg000:0x9c84 ====
void drawClippedLineRegion(int16 x1, int16 y1, int16 x2, int16 y2, int16 clipLeft, int16 clipRight, int16 clipTop, int16 clipBottom, int16 drawBothPages) {
    int16 clipHeight, clipWidth;
    clipWidth = clipRight - clipLeft + 1;
    clipHeight = clipBottom - clipTop + 1;
    gfx_setBlitOffset(gfx_calcRowAddr(clipLeft, clipTop));
    clipMaxX = clipWidth - 1;
    clipMaxY = clipHeight - 1;
    gfx_setColor(pageFront->color);
    lineX1 = x1 - clipLeft;
    lineY1 = y1 - clipTop;
    lineX2 = x2 - clipLeft;
    lineY2 = y2 - clipTop;
    drawClipLineGlobal();
    gfx_nop23();
    if (drawBothPages != 0) {
        currentBufPage = gfx_getDisplayPage();
        gfx_setPageN(currentBufPage == 0);
        gfx_setColor(pageFront->color);
        lineX1 = x1 - clipLeft;
        lineY1 = y1 - clipTop;
        lineX2 = x2 - clipLeft;
        lineY2 = y2 - clipTop;
        drawClipLineGlobal();
        gfx_setPageN(currentBufPage != 0);
        gfx_nop23();
    }
    clipMaxX = SCREEN_MAXX;
    clipMaxY = SCREEN_MAXY;
    gfx_setBlitOffset(0);
}

// ==== seg000:0x9d86 ====
void drawScreenLineOnePage(int16 x1, int16 y1, int16 x2, int16 y2) {
    drawClippedLineRegion(x1, y1, x2, y2, 0, SCREEN_MAXX, 0, SCREEN_MAXY, 0);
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
    pageFront->color = color;
    pageBack->color = color;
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
        if (panel == MAP_PANEL) {
            drawStringBothPages(text, column * 4 + 40, row * 6 + 124, color);
        }
        if (panel == SCOPE_PANEL) {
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
    if (panelId == MAP_PANEL) {
        fillRectBoth(MAP_PANEL_X1, MAP_PANEL_Y1, MAP_PANEL_X2, MAP_PANEL_Y2);
    }
    if (panelId == SCOPE_PANEL) {
        fillRectBoth(SCOPE_PANEL_X1, SCOPE_PANEL_Y1, SCOPE_PANEL_X2, SCOPE_PANEL_Y2);
    }
    if (panelId == TARGET_PANEL) {
        fillRectBoth(TARGET_PANEL_X1, TARGET_PANEL_Y1, TARGET_PANEL_X2, TARGET_PANEL_Y2);
    }
}

// ==== seg000:0xa030 ====
/* Turned off in the original, which jumps over the code */
void drawCenteredLabelBox(int16 panel, const char *text) {
#ifndef NO_ASM
    int16 x, y, right;
    return;
    if (strlen(text) == 0 || cockpitVisible == 0) return;
    if (panel == MAP_PANEL) {
        x = MAP_PANEL_X1;
        right = MAP_PANEL_X2;
        y = MAP_PANEL_Y1;
    } else {
        x = SCOPE_PANEL_X1;
        right = SCOPE_PANEL_X2;
        y = SCOPE_PANEL_Y1;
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
void drawStringOnPage(struct PageDesc *page, const char *text, int16 screenX, int16 screenY, int16 color) {
    page->font = 0;
    page->x = screenX;
    page->y = screenY;
    page->color = color;
#ifdef STRICT_TYPES
    gfx_drawString(page, strupr((char *)text));
#else
    gfx_drawString(page, strupr((char *)text), strlen(text));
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
    int86(INT_VIDEO, &callRegsSet, &callRegsSet);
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
    return targetCompatTable[weaponIdx][unitSideTable[targetObjectTable[targetIdx].objectIdx & OBJECT_ID_MASK] & UNITSIDE_KIND_MASK];
}
