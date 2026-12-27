/* egvga.c - unused functions to clear the screen and to copy EGA memory */
#include "inttype.h"
#include "slot.h"

#include <conio.h>
#include <memory.h>

/* Nothing calls these, so only the reference build has them. */

void clearScreen(void) {
    gfx_clearVga();
}

/* Copy between two places in EGA memory, all four planes at once: with the bit
 * mask at 0, each byte written stores what the last read left in the latches. */
void copyVgaLatched(uint16 srcSeg, uint16 srcOff, uint16 dstSeg, uint16 dstOff, uint16 size) {
    outp(0x3C4, 2);
    outp(0x3C5, 0x0F);
    outp(0x3CE, 8);
    outp(0x3CF, 0);
    movedata(srcSeg, srcOff, dstSeg, dstOff, size);
    outp(0x3CF, 0xFF);
}
