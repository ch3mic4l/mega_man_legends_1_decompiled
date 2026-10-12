#ifndef GAMEHELPERS_H
#define GAMEHELPERS_H

#include "common.h"

/* Two main helpers that func_80016798 (src/main/game_800155A4.c), func_80011C90's neighbours (src/main/game.c) and the pc_functest wrappers (src/pc/functest/wraps.c)
 * call: one declaration each, included by the definition, the callers and the wrapping unit. */

/* Starts a fade (src/main/game_80017618.c): the request number is unsigned (the definition's type; the overlay units include this header or declare it `u32` themselves) */
void func_80017C30(u32 arg0);

/* Zeroes the words from `first` up to and including `last` (src/main/game_80017618.c; docs/hard.md) */
void func_800177CC(void *first, void *last);

/* Clears the four 12-byte records at D_800C3528 (src/main/game_800485E4.c) */
void func_80063EF0(void);

/* Ends the running thread (src/main/game.c): frees its slot, closes it and switches to the main thread; the stage-load steps call it when they are done */
void func_80012ECC(void);

#endif
