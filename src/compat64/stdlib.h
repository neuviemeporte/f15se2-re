#pragma once
// stdlib.h for 64-bit native builds: the one of the system, plus the min and max of MSC

#include_next <stdlib.h>

#ifndef _STDLIB_H_COMPAT64
#define _STDLIB_H_COMPAT64

#ifndef max
#define max(a, b) (((a) > (b)) ? (a) : (b))
#endif
#ifndef min
#define min(a, b) (((a) < (b)) ? (a) : (b))
#endif

#endif // _STDLIB_H_COMPAT64
