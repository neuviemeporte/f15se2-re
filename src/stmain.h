#ifndef F15_SE2_STMAIN
#define F15_SE2_STMAIN
/* start-up, keyboard and picture helpers (stmain.c) */
#include "inttype.h"
#include "struct.h"

void initGraphics(void);
void clearKeybuf(void);
void waitForKeyOrJoy(void);
int16 pollKeyOrJoy(void);
void waitRetraces(int16 iter);
void drawLine(const struct PageDesc *page, int16 x1, int16 y1, int16 x2, int16 y2, int16 color);
void showPic640(const char *filename);

#endif /* F15_SE2_STMAIN */
