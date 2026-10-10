#ifndef SCENE_H
#define SCENE_H

#include "common.h"

/* Main's scene control (src/main/game_80017618.c). Shared by the definitions and every caller, so that all see the one type. */

/* Sets scene flag n (and the flags that follow from it). */
void func_8001DA8C(u32 n);

/* Starts scene arg0 (the record at D_800C4C48; only its low byte is stored, so the callers pass it unnarrowed, as the original does). */
void func_8001DDE4(s32 arg0);

/* Scene flag n (a bit of the table at Sce_flag); nonzero when set. */
s32 func_8001DA58(u32 n);

/* Applies the pairs of bytes of the table a, the flag parameters taken from the matching entries of the table b, up to the first zero byte of a. */
void func_8001E4C4(u8 *a, u8 *b);

#endif
