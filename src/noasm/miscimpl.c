/*
 * miscimpl.c - C implementations of shared miscellaneous routines.
 * Only compiled for the NO_ASM build.
 */

#include "inttype.h"
#include "pointers.h"
#include "const.h"
#include <dos.h>
#include <string.h>
#include <stdio.h>

extern uint8 joyAxes[];

static void miscdbg(const char *msg) {
    FILE *f = fopen("NOASM.LOG", "a");
    if (f) {
        fputs(msg, f);
        fputs("\r\n", f);
        fclose(f);
    }
}

void installCBreakHandler(void) {
}

void restoreCBreakHandler(void) {
}

/* No joystick support, so the stick is always centered */
void FAR pollJoystick(void) {
    joyAxes[0] = joyAxes[1] = JOY_CENTER;
}

void FAR loadJoystickData(uint8 FAR *ptr) {}

void intDispatch(int16 intnum, union REGS *inreg, union REGS *outreg) {
    int86(intnum, inreg, outreg);
}

int16 getTimeOfDay(void) {
    return 0;
}

uint16 loadOverlay(const char *filename) {
    return 0;
}

int16 checkDiskALabel(void) {
    return -1;
}

#if !defined(MSDOS)
uint16 dos_alloc(int16 size) {
    return 0;
}
#endif
