#include "egtypes.h"
#include "egcode.h"
#include "egdata.h"
#include "inttype.h"
#include "struct.h"
#include "comm.h"
#include "pointers.h"
#include <stdio.h>
#include <dos.h>

int16 allocSize = 0;
int16 loadF15DgtlBin() { return 0; }

// === Joystick/Input Stubs ===
void FAR centerJoystick(void) {}
void FAR saveJoystickData(uint8 FAR *data) {}

/* setInt9Handler/restoreInt9Handler (the keyboard ISR) live in eginput.c. */

/* --- sound-driver slots with no shared C implementation (egame's sound asm;
   ovlimpl.c only covers audio_setup/audio_shutdown/audio_playIntro) --- */
int16 FAR CDECL audio_playSound(int16 a) { return 0; }
int16 FAR CDECL audio_engineDroneOn(void) { return 0; }
int16 FAR CDECL audio_engineDroneOff(void) { return 0; }
int16 FAR CDECL audio_playSample(int16 a) { return 0; }

/* --- Data symbols referenced by stepFlightModel. The DOS build defines these
   in ASM; the 64-bit stub build needs C definitions to link. --- */

int16 FAR CDECL audio_setEnginePitch(int16 knots, int16 thrust) { return 0; }

/* --- Data globals owned by the shared slot/basics impls. start/end define
   these in stdata.c/endata.c; in egame they belong to the assembly modules,
   so the C stand-in build provides them here. Types must match
   the extern declarations in shared/timer.c, gfximpl.c, picimpl.c. --- */
uint8 timerCounter = 0;
uint8 timerCounter2 = 0;
uint8 timerCounter3 = 0;
uint8 timerCounter4 = 0;
uint8 timerHandlerInstalled = 0;
uint8 frameSyncPending = 0;
uint16 frameTimingAccum = 0;
uint8 timerTickByte = 0;
uint8 joyAxes[4] = {0};
uint8 picDecodedRowBuf[320] = {0};
