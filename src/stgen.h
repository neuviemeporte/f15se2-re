#ifndef F15_SE2_STGEN
#define F15_SE2_STGEN
/* mission generator (stgen.c) */
#include "inttype.h"
#include <string.h>

void loadWorldAndGenerateMission(void);
void exportWorldToComm(const char *filename);
char *getTargetCoordStr(int16);
void buildTargetLabel(int16 idx);

#endif /* F15_SE2_STGEN */
