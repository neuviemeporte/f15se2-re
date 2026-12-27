/*
 * Wrapper for Ghidra's "Parse C Source" feature.
 * Defines MSDOS so inttype.h uses plain typedefs instead of <cstdint>.
 *
 * Usage: In Ghidra, Data Type Manager -> right-click -> "Parse C Source"
 *        -> clear the file list, add this file, then Parse.
 */
#define MSDOS 1
#define far
#define near
#define __far
#define __near
#define __cdecl
#define __int32 long
#define __int8 char

#include "../src/struct.h"
#include "../src/comm.h"
#include "../src/egtypes.h"
