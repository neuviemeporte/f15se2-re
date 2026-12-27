/* eninput.c — input handling */
#include "slot.h"
#include <dos.h>
#include "pointers.h"
#include "log.h"
#include "endata.h"
#include "eninput.h"
#include "shared/common.h"

void clearKeybuf(void) {
    while (misc_checkKeyBuf() == 0) {
        misc_getKey();
    }
}

void waitForKeyOrJoy(void) {
    int16 key;
    if (commonInfo->setupUseJoy == 1) {
        do {
            if (misc_checkKeyBuf() == 0) {
                break;
            }
        } while (misc_readJoyButton(0) == 0);
        if (misc_checkKeyBuf() != 0) {
            // BUGFIX: key is not set when the joystick ends the wait, so what is left on the stack can be taken for Alt-Q.
#ifdef BUGFIX
            key = 0;
#endif
        } else {
            key = misc_getKey();
        }
    } else {
        key = misc_getKey();
    }
    if (key == KEYCODE_ALTQ || cbreakHit != 0) {
        cleanup();
        if (cbreakHit != 0) {
            restoreCBreakHandler();
        }
        exit(0);
    }
}
