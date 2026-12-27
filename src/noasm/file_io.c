/*
 * file_io.c - C implementations of shared file I/O routines for NO_ASM build.
 */

#include "inttype.h"
#include "pointers.h"
#include <dos.h>

/* Allocate DOS memory. Callers pass BYTE count. */
uint16 dos_alloc(uint16 size) {
    union REGS r;
    r.h.ah = 0x48;
    /* Convert bytes to paragraphs (divide by 16, round up) */
    r.x.bx = size >> 4;
    if (size & 0x0F) r.x.bx++;
    intdos(&r, &r);
    if (r.x.cflag) return 0;
    return r.x.ax;
}

/* Close file handle */
void closeFile(int16 handle) {
    union REGS r;
    r.h.ah = 0x3E;
    r.x.bx = handle;
    intdos(&r, &r);
}

/* Open file, returns handle or -1 on error */
int16 openFile(const char *filename, int16 mode) {
    union REGS r;
    struct SREGS s;
    r.h.ah = 0x3D;
    r.h.al = (uint8)mode;
    segread(&s);
    r.x.dx = PTR_OFF(filename);
    intdosx(&r, &r, &s);
    if (r.x.cflag) return -1;
    return r.x.ax;
}

/* Print '$'-terminated string via DOS */
void dos_printstring(const char *str) {
    union REGS r;
    struct SREGS s;
    r.h.ah = 0x09;
    segread(&s);
    r.x.dx = PTR_OFF(str);
    intdosx(&r, &r, &s);
}

/* dos_free: Free DOS memory block (INT 21h/49h) */
int16 dos_free(int16 segment) {
    union REGS r;
    struct SREGS s;
    r.h.ah = 0x49;
    s.es = segment;
    intdosx(&r, &r, &s);
    if (r.x.cflag) return r.x.ax;
    return 0;
}
