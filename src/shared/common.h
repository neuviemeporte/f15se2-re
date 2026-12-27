/*
 * common.h - Declarations for functions shared between start.exe, egame.exe and end.exe
 */
#ifndef COMMON_H
#define COMMON_H

#include "../inttype.h"
#include "../const.h"
#include "../pointers.h"
#include "../struct.h"
#include <dos.h>

/* program teardown - stmain.c, enmain.c */
void cleanup(void);

/* text, numbers, waiting - text.c */
void drawStringAt(struct PageDesc *page, const char *str, int16 x, int16 y);
void drawWrappedText(struct PageDesc *page, char *str, uint16 maxWidth, int16 x, int16 y, int16 lineHeight);
void drawStringCentered(struct PageDesc *page, const char *str, int16 startx, int16 y, int16 endx);
int16 stringWidth(struct PageDesc *page, const char *str);
void formatLong(int32 value, char *buf);
void formatInt(int16 value, char *buf);
void timerWait(uint16 ticks);
void seedRandom(void);
int16 randomBelow(uint16 limit);

/* strings and memory - strmem.asm */
void strcpyFromFar(char *dst, const char FAR *src);
void memcpyFromFar(void *dst, const void FAR *src, int16 count);
void intDispatch(int16 intNum, union REGS *inRegs, union REGS *outRegs);
void dos_printstring(const char *str);

/* overlays - ovlload.asm */
uint16 loadOverlay(const char *filename);
void setupOverlaySlots(uint16 segment);

/* rectangles and lines - draw2d.asm */
void clearRect(struct PageDesc *page, int16 x1, int16 y1, int16 x2, int16 y2);
void drawClipLine(void);

/* joystick - joystick.asm */
void FAR centerJoystick(void);
void FAR pollJoystick(void);
void FAR saveJoystickData(uint8 FAR *data);
void FAR loadJoystickData(uint8 FAR *data);

/* Ctrl+Break - cbreak.asm */
void installCBreakHandler(void);
void restoreCBreakHandler(void);

/* files - files.c, fileio.asm */
int16 openFileWrapper(const char *filename, int16 mode);
void closeFileWrapper(int16 handle);
int16 openFile(const char *filename, int16 mode);
int16 createFile(const char *filename, int16 attributes);
void closeFile(int16 handle);
int16 readFile(int16 handle, uint16 count, void *buf);
int16 readFileFar(int16 handle, uint16 count, void FAR *buf);
int16 writeFileFar(int16 handle, uint16 count, const void FAR *buf, int16 offset);

/* pictures - pictures.c, picshow.asm */
#ifdef STRICT_TYPES
void openShowPic(const char *filename, int16 page);
void showPicFile(int16 handle, int16 pageNum);
#else
void openShowPic(const char *filename, int16 page, int16 garbage);
void showPicFile(int16 handle, int16 pageNum, int16 garbage);
#endif
void loadPic(const char *filename, uint16 segment);
void decodePic(int16 handle, int16 segment);
void decodePicRaw(int16 handle, uint16 segment);

/* memory - memory.c, dosmem.asm */
uint16 allocBuffer(int16 size);
void freeBuffer(uint16 segment);
uint16 dos_alloc(int16 size);
int16 dos_free(int16 segment);

/* timer - timer.asm */
void setTimerIrqHandler(void);
void restoreTimerIrqHandler(void);
int16 getTimeOfDay(void);

#endif /* COMMON_H */
