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

/* The scene's view set-up (proposed name Scene_view_draw; src/main/game_8001F23C.c, FUNCTIONAL, handwritten original; its test is src/pc/functest/func_80023728.c) that the SUPPORT screen's func_801D8524 calls every frame:
 * the camera focus (a pointer to four words, D_801DC214 there), the distance (D_801DC224), the yaw (D_801DC228) and the pitch (D_801DC22C); no result */
void func_80023728(s32 *focus, s32 dist, s32 yaw, s32 pitch);

/* Aims the scene camera at the vector vec (four words) from the distance a1 with the angles a2 (yaw) and a3 (pitch) (src/main/game_80037534.c; func_80023728 hands it its four arguments on) */
void func_80037FB4(s32 *vec, s32 a1, s32 a2, s32 a3);

/* Runs a model block of the form [header, n words, pairs...] (src/main/game_8001F23C.c; an entry of the ModelFn table D_80089890, depth is unused): func_80023728 runs the one at SCENE_MODEL_BLOCK */
void func_80024E94(u8 *data, s32 depth);

/* Draws one jointed model record (src/main/game_8001F23C.c, FUNCTIONAL); the SUPPORT screen's Support_draw_models hands it each of its two command buffers */
void func_80028F90(u8 *obj);

/* The lit-model list's walk over the six header words at DRAW_LIST_FIRST (src/main/game_80037534.c) */
void func_8003A744(void);

#endif
