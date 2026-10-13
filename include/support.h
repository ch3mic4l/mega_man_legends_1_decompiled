#ifndef SUPPORT_H
#define SUPPORT_H

#include "common.h"

/* The two entries of the SUPPORT overlay (src/ovl/support/text.c) that main's state 5 (Support_screen_state, src/main/game_800155A4.c) calls: one declaration of each type, included by
 * the overlay's definitions, by main's callers and by the PC hooks (src/pc/runtime/hooks.c, which call the overlay through the addresses SUPPORT_INIT_FN / SUPPORT_FRAME_FN in memmap.h).
 * The per-frame step returns the destination the screen chose (positive: a destination, negative: back, 0: stay); the type is s32 so that main's call needs no sign extension
 * (the overlay's value is the sign-extended halfword D_801DC210). */
typedef void Support_init_fn(void);
typedef s32 Support_frame_fn(void);

Support_init_fn Support_init;
Support_frame_fn func_801D816C;

#endif
