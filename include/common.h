#ifndef COMMON_H
#define COMMON_H

#include "version.h"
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

#ifndef NULL
#define NULL ((void *)0)
#endif

/* Compile-time check: the array typedef has a negative size (a compile error) when cond is false. gcc 2.7.2
 * has no _Static_assert. name must be unique in the file and is only there to make the error readable. */
#define STATIC_ASSERT(cond, name) typedef char static_assert_##name[(cond) ? 1 : -1]

STATIC_ASSERT(sizeof(u32) == 4 && sizeof(u16) == 2, common_type_sizes);
#ifndef VERSION_PC
/* the PS1 has 4-byte pointers; the PC build has real 8-byte ones (docs/PLAN.md section 2.7) */
STATIC_ASSERT(sizeof(void *) == 4, common_pointer_size);
#endif

#endif /* COMMON_H */
