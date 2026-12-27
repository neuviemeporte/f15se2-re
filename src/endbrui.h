#ifndef F15_SE2_ENDBRUI
#define F15_SE2_ENDBRUI
#include "inttype.h"
#include "endtypes.h"
/* debrief briefing/scoring/menu (endbrui.c) */

void replayToNextEvent(int16 *gfxPage);
int32 calcMissionScore(uint16 lastRecord);
void initMenu(MenuItem *items, int16 unused, int16 itemCount, int16 cursorStartX, int16 cursorStartY, int16 *gfxPage);
int16 selectMenuItem(MenuItem *items, int16 unused, int16 itemCount, int16 *inputState, int16 *gfxPage);

#endif /* F15_SE2_ENDBRUI */
