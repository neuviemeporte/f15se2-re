/*
 * text.c - drawing text, formatting numbers, waiting and random numbers;
 *          shared between start.exe and end.exe
 */

#include "common.h"

#include "../pointers.h"
#include "../slot.h"
#include <dos.h>
#include <stdlib.h>
#include <string.h>

extern uint8 timerCounter;

#ifndef NO_ASM
/* not used, only drawStringAtFar calls it */
void drawStringFar(struct PageDesc *page, const char FAR *str);

/* not used */
void drawStringAtFar(struct PageDesc *page, const char FAR *str, int16 x, int16 y) {
    page->x = x;
    page->y = y;
    drawStringFar(page, str);
}
#endif

void drawStringAt(struct PageDesc *page, const char *str, int16 x, int16 y) {
    page->x = x;
    page->y = y;
    gfx_drawString(page, str);
}

#ifndef NO_ASM
void drawStringFar(struct PageDesc *page, const char FAR *str) {
    char buf[200];
    strcpyFromFar(buf, str);
    gfx_drawString(page, buf);
}

/* not used */
void drawWrappedTextFar(struct PageDesc *page, char FAR *str, uint16 maxWidth, int16 x, int16 y, int16 lineHeight) {
    int16 fontId;
    char FAR *lineStart;
    char FAR *strStart;
    char FAR *extraPointerSlot; /* never used, 4 bytes here and 2 in drawWrappedText() like the other pointers */
    int16 charCount;
    char FAR *scanPos;
    uint16 lineWidth;
    int8 moreText;
    char buf[500];

    (void)extraPointerSlot;

    strStart = str;
    lineStart = str;
    scanPos = str;
    fontId = page->font;
    page->y = y;
    moreText = 1;
    while (moreText != 0) {
        lineWidth = charCount = 0;
        while (lineWidth < maxWidth && *scanPos != '\0' && *scanPos != '\r' && *scanPos != '\n') {
            lineWidth += gfx_charWidth(*scanPos++, fontId);
            charCount++;
        }
        if (lineWidth >= maxWidth) {
            scanPos--;
            charCount--;
        }
        while (*scanPos != ' ' && *scanPos != '\0' &&
               *scanPos != '\r' && *scanPos != '\n' && *scanPos != '-' &&
               scanPos > strStart) {
            scanPos--;
            charCount--;
        }
        if (*scanPos == '-') {
            charCount++;
        }
        // BUGFIX: charCount still counts the spaces skipped here, so the line
        // ends with as many characters of the next one
        while (*lineStart == ' ') {
            lineStart++;
        }
        if (*scanPos == '\0') {
            moreText = 0;
        }
        if (charCount != 0) {
            memcpyFromFar(buf, lineStart, charCount);
            buf[charCount] = 0;
            page->x = x;
            gfx_drawString(page, buf);
            page->y += lineHeight;
            if (*scanPos == '\r') {
                page->y += 2;
            }
        }
        scanPos++;
        lineStart = scanPos;
    }
}
#endif

void drawWrappedText(struct PageDesc *page, char *str, uint16 maxWidth, int16 x, int16 y, int16 lineHeight) {
    int16 fontId;
    char *lineStart;
    char *strStart;
    char *extraPointerSlot;
    int16 charCount;
#ifdef STRICT_TYPES
    char *scanPos;
#else
    uint8 *scanPos;
#endif
    uint16 lineWidth;
    int8 moreText;
    char buf[1000];

    (void)extraPointerSlot;

    strStart = str;
    lineStart = str;
    scanPos = str;
    fontId = page->font;
    page->y = y;
    moreText = 1;
    while (moreText != 0) {
        lineWidth = charCount = 0;
        while (lineWidth < maxWidth && *scanPos != '\0' && *scanPos != '\r' && *scanPos != '\n') {
            lineWidth += gfx_charWidth(*scanPos++, fontId);
            charCount++;
        }
        if (lineWidth >= maxWidth) {
            scanPos--;
            charCount--;
        }
        while (*scanPos != ' ' && *scanPos != '\0' &&
               *scanPos != '\r' && *scanPos != '\n' && *scanPos != '-' &&
               scanPos > strStart) {
            scanPos--;
            charCount--;
        }
        if (*scanPos == '-') {
            charCount++;
        }
        if (*scanPos == '\0') {
            moreText = 0;
        }
        if (charCount != 0) {
            memcpy(buf, lineStart, charCount);
            buf[charCount] = 0;
            page->x = x;
            gfx_drawString(page, buf);
            page->y += lineHeight;
            if (*scanPos == '\r') {
                page->y += 2;
            }
        }
        scanPos++;
        lineStart = scanPos;
    }
}

void drawStringCentered(struct PageDesc *page, const char *str, int16 startx, int16 y, int16 endx) {
    int16 width;
    width = stringWidth(page, str);
    drawStringAt(page, str, (endx - width) / 2 + startx, y);
}

int16 stringWidth(struct PageDesc *page, const char *str) {
    int16 strWidth;
#ifdef STRICT_TYPES
    const char *ptr;
#else
    const uint8 *ptr;
#endif
    int16 fontId;
    ptr = str;
    fontId = page->font;
    strWidth = 0;
    while (*ptr != '\0') {
        strWidth += gfx_charWidth(*(ptr++), fontId);
    }
    return strWidth;
}

void formatLong(int32 value, char *buf) {
    int8 hasDigit, digitNo;
#ifdef STRICT_TYPES
    char *out;
#else
    int8 *out;
#endif
    int8 digits[6];
    out = buf;
    if (value < 0) {
        value = -value;
        *out = '-';
        out++;
    }
    digits[0] = value % 10;
    value /= 10;
    digits[1] = value % 10;
    value /= 10;
    digits[2] = value % 10;
    value /= 10;
    digits[3] = value % 10;
    value /= 10;
    digits[4] = value % 10;
    value /= 10;
    digits[5] = value % 10;
    hasDigit = 0;
    for (digitNo = 5; digitNo > 0; digitNo--) {
        if (digits[digitNo] != 0) break;
    }
    do {
        if (digitNo == 2 && hasDigit == 1) {
            *out = ',';
            out++;
        }
        *out = digits[digitNo] + '0';
        hasDigit = 1;
        out++;
    } while (--digitNo >= 0);
    *out = '\0';
}

void formatInt(int16 value, char *buf) {
    int8 digits[6];
    int8 hasDigit, digitNo;
    char *out;
    out = buf;
    if (value < 0) {
        value = -value;
        *out = '-';
        out++;
    }
    digits[0] = value % 10;
    value /= 10;
    digits[1] = value % 10;
    value /= 10;
    digits[2] = value % 10;
    value /= 10;
    digits[3] = value % 10;
    value /= 10;
    digits[4] = value % 10;
    value /= 10;
    digits[5] = value % 10;
    hasDigit = 0;
    for (digitNo = 5; digitNo > 0; digitNo--) {
        if (digits[digitNo] != 0) break;
    }
    do {
        if (digitNo == 2 && hasDigit == 1) {
            *out = ',';
            out++;
        }
        *out = digits[digitNo] + '0';
        hasDigit = 1;
        out++;
    } while (--digitNo >= 0);
    *out = '\0';
}

/* not used. Wait for more than this many timer ticks */
void timerWait(uint16 ticks) {
    timerCounter = 0;
    setTimerIrqHandler();
    while (ticks >= timerCounter);
    restoreTimerIrqHandler();
}

void seedRandom(void) {
    srand(getTimeOfDay());
}

/* A random number from 0 to limit - 1 */
int16 randomBelow(uint16 limit) {
    return (rand() * (int32)limit) >> 0xf;
}
