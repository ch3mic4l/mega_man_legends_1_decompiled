#ifndef COMMON_H
#define COMMON_H

#include "include_asm.h"

/* Capcom-style fixed-width types (docs/naming.md); s8..u32 are short aliases.
 * int and long are both 32 bits on this target, so plain int is used. */
typedef signed char sint8;
typedef unsigned char uint8;
typedef signed short sint16;
typedef unsigned short uint16;
typedef signed int sint32;
typedef unsigned int uint32;

typedef sint8 s8;
typedef uint8 u8;
typedef sint16 s16;
typedef uint16 u16;
typedef sint32 s32;
typedef uint32 u32;

#endif /* COMMON_H */
