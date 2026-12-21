#ifndef DEBUGTEXT_H
#define DEBUGTEXT_H

#include "common.h"

/* The debug-text formatter (src/main/debug_text_append.c): appends one record (position and colour packed in header, then the formatted text and a 0 byte) to the
 * buffer at Debug_text_queue through the cursor Debug_text_queue_end. `format` is a host pointer to the format text (a literal or an object in the PS1 RAM image); pass each variadic
 * argument as s32 (include/vararg.h). */
void Debug_text_append(u32 header, const u8 *format, ...);

#endif /* DEBUGTEXT_H */
