#ifndef DEBUGTEXT_H
#define DEBUGTEXT_H

#include "common.h"

/* The debug-text formatter (src/main/game_8001FE38.c): appends one record (position and colour packed in header, then the formatted text and a 0 byte) to the
 * buffer at D_800BEAD8 through the cursor D_8009893C. `format` is a host pointer to the format text (a literal or an object in the PS1 RAM image); pass each variadic
 * argument as s32 (include/vararg.h). */
void Debug_text_append(u32 header, const u8 *format, ...);

#endif /* DEBUGTEXT_H */
