#ifndef F15_SE2_STMISSN
#define F15_SE2_STMISSN
/* mission select/decode (stmissn.c) */
#include "inttype.h"

void selectMission(void);
int16 askRepeatMission(void);
void checkDiskA(void);
void showDecodingMessage(void);
void showMissionBriefing(void);
int16 readMenuInput();

#endif /* F15_SE2_STMISSN */
