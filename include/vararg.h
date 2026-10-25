#ifndef VARARG_H
#define VARARG_H

#include "common.h"

/* The variadic-argument walk of the FUNCTIONAL game functions that take `...` (the debug-text formatter func_8001FE38). Every variadic argument the game
 * passes is one 32-bit word: an integer, or a PS1 address (PS1_A of an object in the PS1 RAM image; the callee turns it back with PS1_P). A caller
 * never passes a host pointer, a 64-bit value or a double through `...`.
 * PC: the host's <stdarg.h>. PS1 (the NON_MATCHING build under cc1 2.7.2 has no <stdarg.h>): the R3000 argument area is contiguous, the registers a2/a3 are
 * spilled to their home slots when the function is variadic, so the words follow the last named parameter's slot (`last` is a one-word parameter).
 * VA_S32 reads the next word, VA_U8 its low byte (on the PS1 a byte load of the slot), VA_LONG a `long` argument (`%l`): on the PS1 a `long` is the same
 * 32-bit word (the same load), and the PC build reads it as that word too (the game never passes a host `long`). */
#ifdef VERSION_PC
#include <stdarg.h>
typedef va_list VaList;
s32 pc_va_s32(VaList *ap); /* src/pc/runtime/vararg.c: `va_arg` names a type, which the lint's C parser (tools/pc/pc_check.py) cannot read in a game unit */
#define VA_START(ap, last) va_start(ap, last)
#define VA_S32(ap) pc_va_s32(&(ap))
#define VA_U8(ap) ((u8)pc_va_s32(&(ap)))
#define VA_LONG(ap) pc_va_s32(&(ap))
#define VA_END(ap) va_end(ap)
#else
typedef char *VaList;
#define VA_START(ap, last) ((ap) = (char *)&(last) + 4)
#define VA_S32(ap) (*(s32 *)((ap) += 4, (ap) - 4))
#define VA_U8(ap) (*(u8 *)((ap) += 4, (ap) - 4))
#define VA_LONG(ap) (*(long *)((ap) += 4, (ap) - 4))
#define VA_END(ap) ((void)0)
#endif

#endif /* VARARG_H */
