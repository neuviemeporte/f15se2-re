#ifndef F15_SE2_EGDRAW
#define F15_SE2_EGDRAW
#include "inttype.h"
/* lines, boxes, text and messages (egdraw.c) */

void drawClippedLineRegion(int16 x1, int16 y1, int16 x2, int16 y2, int16 clipLeft, int16 clipRight, int16 clipTop, int16 clipBottom, int16 drawBothPages);
void drawScreenLineOnePage(int16 x1, int16 y1, int16 x2, int16 y2);
void drawHudViewLine(int16, int16, int16, int16);
void setDrawColor(int16);
void fillRectBoth(int16 x1, int16 y1, int16 x2, int16 y2);
void drawColorPoint(int16, int16, int16);
void switchIndicatorColor(int16 indicatorIdx, int16 color);
void drawPanelText(int16, const char *, int16);
void fillPanelBox(int16, int16);
void drawStringBothPages(const char *, int16, int16, int16);
void drawStringActivePage(const char *, int16, int16, int16);
void drawNumber(int16, int16, int16, int16);
int16 readScreenPixel(int16 screenX, int16 screenY);
void showTopMessage(const char *src);
void showBottomMessage(char *message);
int16 weaponEffectOnTarget(int16 weaponIdx, int16 targetIdx);

/* egmain.c has it as an int16, but the other files only use the low byte */
extern char gfxModeUnset;

#endif /* F15_SE2_EGDRAW */
