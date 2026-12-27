#ifndef F15_SE2_EGCODE
#define F15_SE2_EGCODE
/* assembly routines called from C */
#include "inttype.h"
#include "pointers.h"
#include "egtypes.h"
#include "shared/common.h"

int16 loadF15DgtlBin();
void setupDac();
int16 fixedMulQ15Round(int16 a, int16 b);
int16 cosine(int16 angle);
int16 sine(int16 angle);
void runGameLoop();
void gameMainLoop();
int16 FAR fillPolygon(int16 fillColor, int16 pointCount, int16 *points, int16 edgeColor);
int16 FAR drawFlatHorizon(int16);
int16 FAR transformAndCullObjectFar(int16, int16, int16);
int16 FAR advanceModelPointerLod();
int16 FAR renderSortedListFar();
int16 FAR findVisiblePlanesFar();
int16 FAR rotateSharedVerticesFar();
int16 FAR projectModelEdgesFar();
int16 FAR buildRotationMatrixFar(int16 *matrix, int16 angleX, int16 angleY, int16 angleZ);
int16 FAR multiplyMatrix3x3Far(const int16 *matA, const int16 *matB, int16 *result);
int16 FAR drawModelDisplayList();
int16 FAR fillSpanRect(const struct PageDesc *pageDesc, int16 left, int16 top, int16 right, int16 bottom);
int16 FAR drawClipLineGlobal();
int16 FAR fillScanlineSpans();
int16 FAR resetScanlineSpans();
int16 FAR clipAndRasterizeEdge();
void FAR setupHudLayoutFar();
void FAR drawHudTapesFar();
int16 FAR setInt9Handler();
int16 FAR restoreInt9Handler();
extern int32 _aNlmul(int32, int32);

#ifdef NO_ASM
/* per-tick game work + its registration hook (noasm/timer.c + egsys.c); the
 * verify ASM build runs shared/timer.asm instead, so this is NO_ASM. */
void setTimerTickHook(void(FAR *fn)(void));
void FAR advanceTimerTick(void);
#endif

#ifdef NO_ASM
void FAR drawOrQueueObject(char FAR *model, int16 yaw, int16 pitch, int16 roll, int16 posX, int16 posY, int16 posZ);
#else
void FAR drawOrQueueObject();
#endif
#if defined(MSDOS)
extern int16 rand();
#endif

#endif /* F15_SE2_EGCODE */
