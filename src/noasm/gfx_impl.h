/*
 * gfx_impl.h — Header for pure-C MGRAPHIC.EXE replacement
 *
 * When NO_ASM is defined, gfx_impl.c provides implementations for all
 * slot functions declared in slot.h. This header provides supporting
 * type definitions and documentation.
 */

#ifndef GFX_IMPL_H
#define GFX_IMPL_H

#include "inttype.h"
#include "pointers.h"

/* Byte offset of GfxState within the virtual overlay block */
#define GFX_STATE_OFFSET 0x2EC

/* The state of the driver, in the virtual overlay block. */
typedef struct {
    uint16 curPageSeg; /* page to draw on */
    uint16 blitOffset; /* offset in it of the current window */
    uint8 fillColor;
    uint8 dacCounter;    /* frames left to shake the screen */
    uint16 pageSegs[16]; /* page 0 is the screen */
    uint16 f15DataSeg;   /* DGROUP of f15.exe, for the driver's own tables */
    uint8 displayPage;   /* page that frames are drawn on before they are shown */
    uint16 dacPhase;     /* random state of gfx_dacCycle */
} GfxState;

/* Near function pointer type for the gfx slot table */
typedef int16 (*GfxSlotFn)(void);

/* Far function pointer type for the slot trampoline table */
typedef int16(FAR *GfxFarFn)(void);

/* Build the virtual overlay block at ovlSeg: write OvlHeader-compatible fields,
 * fill slot_offsets[] with FP_OFF of each gfx function, init GfxState. */
void gfx_buildVirtualOverlay(uint16 ovlSeg);

/* Build stub MISC (slots 0x5a-0x5f) and SOUND (slots 0x64-0x6d) overlays from
 * f15.exe — removes the dependency on MISC.EXE / NSOUND.EXE. Sound is a no-op
 * (no DOS audio); misc is a placeholder (input reports nothing pending). */
void gfx_buildMiscOverlay(uint16 ovlSeg);
void gfx_buildSoundOverlay(uint16 ovlSeg);

/* Interrupts without the C library, which would store errno in the data of the
 * program that called the overlay. In regshim.asm. */
uint16 biosVideo(uint16 ax, uint16 bx, uint16 cx, const void FAR *esdx); /* INT 10h, returns AX */
int16 biosReadKey(void);                                                 /* INT 16h, waits for a key */
uint16 dosAlloc(uint16 paragraphs);                                      /* INT 21h, returns the segment or 0 */
uint16 dosLargestBlock(void);                                            /* INT 21h, returns paragraphs */

/* The spans of gfx_dirtyRect: the first and last X to fill on each row. */
typedef struct {
    uint16 minX[220];
    uint16 maxX[220];
} DirtyRectBuf;

#endif /* GFX_IMPL_H */
