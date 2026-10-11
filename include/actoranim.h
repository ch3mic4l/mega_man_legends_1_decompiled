#ifndef ACTORANIM_H
#define ACTORANIM_H

#include "common.h"

/* The animation tick of an actor record (src/main/game_800320B8.c; the records are PS1-layout, callers pass a StgRec, a SeekRec or
 * a bare byte pointer, so the parameter is `void *`). */
void func_80032488(void *rec);

/* The same tick without the second pose reload (func_8003346C). */
void func_80032538(void *rec);

/* Starts animation arg1 (entry arg2) of an actor record, and the phase-stepped variant (src/main/game_800320B8.c; `void *` and the unsigned/signed
 * argument types are the definitions'). */
void func_800320B8(void *rec, u32 arg1, s32 arg2);
void func_800321C8(void *rec, s32 arg1, u32 arg2, s32 arg3);
/* The 11-argument call of func_80043E78 (src/main/game_800320B8.c, asm: the types are the call's). */
void func_8003430C(u8 *, s32, u8 *, s32, s32, s32, s32, u8 *, s32, s32, s32);

#endif
