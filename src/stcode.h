#ifndef F15_SE2_STCODE
#define F15_SE2_STCODE
/* assembly routines in stcode.asm called from C */
#include "inttype.h"
#include "pointers.h"
#include <dos.h>
#include <string.h>

/* the rest is in shared/common.h */
void picBlit(int16 handle, int16 page);
int16 checkDiskALabel(void);
void drawMessageStub(const char *msg, int16 x, int16 y, int16 color);

#endif /* F15_SE2_STCODE */
