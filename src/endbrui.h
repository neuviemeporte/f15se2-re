#ifndef F15_SE2_ENDBRUI
#define F15_SE2_ENDBRUI
#include "inttype.h"
#include "endtypes.h"
/* debrief briefing/scoring/menu (endbrui.c) */

void replayToNextEvent(struct PageDesc *gfxPage);
int32 calcMissionScore(uint16 lastRecord);
void initMenu(MenuItem *items, int16 unused, int16 itemCount, int16 cursorStartX, int16 cursorStartY, struct PageDesc *gfxPage);
int16 selectMenuItem(MenuItem *items, int16 unused, int16 itemCount, const struct CursorBounds *cursorBounds, struct PageDesc *gfxPage);

#endif /* F15_SE2_ENDBRUI */
