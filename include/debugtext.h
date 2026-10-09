#ifndef DEBUGTEXT_H
#define DEBUGTEXT_H

#include "common.h"

/* The debug-text formatter (src/main/game_8001F23C.c): appends one record (position and colour packed in arg0, then the formatted text and a 0 byte) to the
 * buffer at D_800BEAD8 through the cursor D_8009893C. `fmt` is a host pointer to the format text (a literal or an object in the PS1 RAM image); every variadic
 * argument is one 32-bit word (include/vararg.h). */
void func_8001FE38(u32 arg0, const u8 *fmt, ...);

#endif /* DEBUGTEXT_H */
