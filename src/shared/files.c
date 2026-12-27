/*
 * files.c - file access through fileio.asm; shared between start.exe, egame.exe and end.exe
 */

#include "common.h"

#ifndef NO_ASM
/* not used, together with the wrappers only these call */
int16 createFileWrapper(const char *filename, int16 attributes);
int16 readFileWrapper(int16 handle, uint16 count, void *buf);
int16 readFileFarWrapper(int16 handle, uint16 count, void FAR *buf);
int16 writeFileFarWrapper(int16 handle, uint16 count, const void FAR *buf, int16 offset);

int16 loadFile(const char *filename, void *buf) {
    int16 size, handle;
    handle = openFileWrapper(filename, 0);
    size = readFileWrapper(handle, -1, buf);
    closeFileWrapper(handle);
    return size;
}

int16 loadFileFar(const char *filename, void FAR *buf) {
    int16 size, handle;
    handle = openFileWrapper(filename, 0);
    size = readFileFarWrapper(handle, -1, buf);
    closeFileWrapper(handle);
    return size;
}

int16 saveFileFar(const char *filename, const void FAR *buf, int16 offset, uint16 count) {
    int16 size, handle;
    handle = createFileWrapper(filename, 0);
    size = writeFileFarWrapper(handle, count, buf, offset);
    closeFileWrapper(handle);
    return size;
}
#endif

int16 openFileWrapper(const char *filename, int16 mode) {
    return openFile(filename, mode);
}

#ifndef NO_ASM
int16 createFileWrapper(const char *filename, int16 attributes) {
    return createFile(filename, attributes);
}
#endif

void closeFileWrapper(int16 handle) {
    closeFile(handle);
}

#ifndef NO_ASM
int16 readFileWrapper(int16 handle, uint16 count, void *buf) {
    return readFile(handle, count, buf);
}

int16 readFileFarWrapper(int16 handle, uint16 count, void FAR *buf) {
    return readFileFar(handle, count, buf);
}

int16 writeFileFarWrapper(int16 handle, uint16 count, const void FAR *buf, int16 offset) {
    return writeFileFar(handle, count, buf, offset);
}
#endif
