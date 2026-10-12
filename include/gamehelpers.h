#ifndef GAMEHELPERS_H
#define GAMEHELPERS_H

#include "common.h"

/* Two main helpers that func_80016798 (src/main/game_800155A4.c), func_80011C90's neighbours (src/main/game.c) and the pc_functest wrappers (src/pc/functest/wraps.c)
 * call: one declaration each, included by the definition, the callers and the wrapping unit. */

/* Starts a fade (src/main/game_80017618.c): the request number is unsigned there (the definition's type; the overlays declare it the same way) */
void func_80017C30(u32 arg0);

/* Clears the four 12-byte records at D_800C3528 (src/main/game_800485E4.c) */
void func_80063EF0(void);

#endif
