/* f15util.c - writing to far memory, and formatting sizes */
#include "f15util.h"
#include "pointers.h"

#include <stdio.h>

void strcpyFar(const char *src, char FAR *dest, size_t size) {
    while (size > 0 && *src != '\0') {
        *dest = *src;
        dest++;
        src++;
        size--;
    }
}

void writeWordFar(const uint16 segment, const uint16 offset, const uint16 value) {
    uint16 FAR *wordPtr = (uint16 FAR *)MK_FP(segment, offset);
    *wordPtr = value;
}

const char *sizeString(const size_t paragraphs) {
    static char buffer[128];
    const uint32 bytes = ((uint32)paragraphs) * 16;
    sprintf(buffer, "%lu (0x%x/%up)", (unsigned long)bytes, (unsigned int)paragraphs, (unsigned int)paragraphs);
    return buffer;
}
