/*
 * pictures.c - load pictures by name; shared between start.exe, egame.exe and end.exe
 */

#include "common.h"
#include "../log.h"

#ifndef NO_ASM
long lseek(int handle, long offset, int origin); /* C library */
#endif

#ifdef STRICT_TYPES
void openShowPic(const char *filename, int16 page) /* Original chain: OpenFile + show/decode + CloseFile. Open, draw PIC to page, then close. */
#else
void openShowPic(const char *filename, int16 page, int16 garbage) /* Original chain: OpenFile + show/decode + CloseFile. Open, draw PIC to page, then close. */
#endif
{
    int16 fileHandle;
    Log(("openShowPic: opening file %s, page %d", filename, page));
    fileHandle = openFileWrapper(filename, 0);
    Log(("openShowPic: showing pic, handle %d", fileHandle));
#ifdef STRICT_TYPES
    showPicFile(fileHandle, page);
#else
    showPicFile(fileHandle, page, garbage);
#endif
    closeFileWrapper(fileHandle);
    Log(("openShowPic: file closed, returning"));
}

#ifndef NO_ASM
/* not used */
void loadPicRaw(const char *filename, uint16 segment) {
    int16 handle;
    handle = openFileWrapper(filename, 0);
    decodePicRaw(handle, segment);
    closeFileWrapper(handle);
}
#endif

void loadPic(const char *filename, uint16 segment) { /* Original chain: OpenFile + DecodePic(InSeg, OutSeg) + CloseFile. Load PIC into segment. */
    int16 handle;
    handle = openFileWrapper(filename, 0);
    Log(("loadPic(): opened %s, loading into segment 0x%x", filename, segment));
    decodePic(handle, segment);
    closeFileWrapper(handle);
}

#ifndef NO_ASM
/* not used: like loadPic, for a picture inside a file */
void loadPicAt(const char *filename, uint16 segment, int32 offset) {
    int16 handle;
    handle = openFileWrapper(filename, 0);
    lseek(handle, offset, 0);
    decodePic(handle, segment);
    closeFileWrapper(handle);
}
#endif
