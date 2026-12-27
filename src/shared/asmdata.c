/* asmdata.c - the data that start and end get from the assembly modules in the reference build.
 * egame has its own in egstubs.c. */
#include "const.h"
#include "inttype.h"

uint8 cbreakHit = 0;
uint8 timerHandlerInstalled = 0;
uint8 timerCounter = 0;
uint8 timerCounter2 = 0;
uint8 timerCounter3 = 0;
uint8 timerCounter4 = 0;
uint8 joyAxes[4] = {0};
int16 lineX1 = 0;
int16 lineX2 = 0;
int16 lineY1 = 0;
int16 lineY2 = 0;
int16 clipMaxX = SCREEN_MAXX;
int16 clipMaxY = 111;
uint8 picDecodedRowBuf[320] = {0};
