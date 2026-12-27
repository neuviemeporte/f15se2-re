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

#endif /* F15_SE2_STCODE */
