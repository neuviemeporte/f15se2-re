#ifndef F15_SE2_EG3DVIEW
#define F15_SE2_EG3DVIEW
#include "inttype.h"
/* public interface of eg3dview.c */

void loadRegion3D();
void render3DView(int16 heading, int16 pitch, int16 bank, int32 worldX, int32 worldY, int32 worldZ, int16 clipLeft, int16 clipTop, int16 clipWidth, int16 clipHeight);
void waitTimerTicks(int16 frames);
void selectColorLut(int16 idx);

#endif /* F15_SE2_EG3DVIEW */
