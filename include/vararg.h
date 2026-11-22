#ifndef VARARG_H
#define VARARG_H

#include "common.h"

/* The variadic-argument walk for the debug-text formatter. The formatter reads each variadic argument as an s32 word. Callers
 * pass integers and PS1 addresses in this form, and the formatter translates addresses with PS1_P.
 * PC: the host's <stdarg.h>. PS1: the walk starts at the word after the last named argument's home slot in the R3000 argument
 * area; the compiler spills the argument registers to their home slots for the variadic function. Debug_text_append sets it by hand
 * as `(char *)&format + 4` (FAKEMATCH ps1-varargs, user 2026-11-19), so the PS1 side has no VA_START.
 * VA_S32 reads the next word, VA_U8 its low byte (on the PS1 a byte load of the slot), VA_LONG consumes the same 32-bit word for the formatter
 * form with a length modifier. */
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
#define VA_S32(ap) (*(s32 *)((ap) += 4, (ap) - 4))
#define VA_U8(ap) (*(u8 *)((ap) += 4, (ap) - 4))
#define VA_LONG(ap) VA_S32(ap)
#define VA_END(ap) ((void)0)
#endif

#endif /* VARARG_H */
