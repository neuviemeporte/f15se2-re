#ifndef F15_SE2_EGSCOPE
#define F15_SE2_EGSCOPE
#include "inttype.h"
/* public interface of egscope.c */

void drawRadarScope(char page);
void blitSprite(int16 destX, int16 destY, int16 srcX, int16 srcY, int16 spriteWidth, int16 spriteHeight, int16 transparent);
void saveMapPanel();
void restoreMapPanelBothPages();
void restoreMapPanelActivePage();

#endif /* F15_SE2_EGSCOPE */
