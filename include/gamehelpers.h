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

/* One item of the lit-model lists (src/main/game_80037534.c; func_8003A538 and func_8003A744 hand it each eight-byte entry) */
void func_8003A918(u8 *item);

/* The type of the stage-load step routines (the tables D_80082140 and D_800821BC, called through PS1_FN) */
typedef void ModeFn(void);

/* Two loading-screen steps (entries 5 and 8 of D_800821BC; src/main/game_80017618.c, FUNCTIONAL; their tests include this header and compare the types) */
ModeFn func_80019210;
ModeFn func_8001840C;

/* The lit-model list's walk over the six header words at DRAW_LIST_FIRST (src/main/game_80037534.c) */
void func_8003A744(void);

#endif
