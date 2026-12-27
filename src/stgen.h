#ifndef F15_SE2_STGEN
#define F15_SE2_STGEN
/* mission generator (stgen.c) */
#include "inttype.h"
#include <string.h>

void loadWorldAndGenerateMission(void);
void exportWorldToComm(const char *filename);
char *getTargetCoordStr(int16);
void buildTargetLabel(int16 idx);
void drawMessageStub(const char *msg, int16 x, int16 y, int16 color);

#endif /* F15_SE2_STGEN */
