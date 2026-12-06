#ifndef JOINTDRAW_H
#define JOINTDRAW_H

#include "common.h"
#include "ps1ptr.h"
#include "memmap.h"
#include "gte.h"

/* The jointed model drawers Model_draw_jointed_st17, Model_draw_jointed (src/main/game_800203A8.c) and Model_draw_jointed_unflagged (src/main/model_jointed_unflagged.c): the head of the
 * model blocks they hand to their block drawers, and the two GTE sequences they share. */

/* The head of a model block (PS1-layout; the view's extent up to the vertex pointer, not the size of the block). */
typedef struct {
    u8 ntri, nquad, nvert, pad;
    u32 tri;  /* address of the ntri 12-byte triangle records */
    u32 quad; /* address of the nquad 12-byte quad records */
    u32 w;    /* the high half is or-ed into the first texture word of every primitive, the low half into the second */
    u32 vtx;  /* address of the nvert 8-byte vertices */
} ModelHead;
PS1_LAYOUT(ModelHead, 0x14);

/* The colour word of the 5-bit-per-channel halfword c into the scratchpad word 0xE4. */
#define JOINT_COLOR_WORD(c) \
    (*(u32 *)MEMMAP_PTR(SCRATCHPAD(0xE4)) = (((c) & 0x1F) << 3) | (((c) & 0x3E0) << 6) | (((c) & 0x7C00) << 9) | (((c) & 0x8000) << 10))
/* The colour word at scratchpad 0xE4 run through DPCS (the far colour mixes in by IR0), back into 0xE4. */
#define JOINT_COLOR_DPCS()                                \
    gte_lwc2(6, MEMMAP_PTR(SCRATCHPAD(0xE4)), 0);         \
    gte_ld_wait();                                        \
    gte_dpcs();                                           \
    gte_swc2(22, MEMMAP_PTR(SCRATCHPAD(0xE4)), 0)
/* The joint matrix at mt (halfwords) turned by the world rotation (scratchpad 0x08), column by column, into the rotation of the scratchpad
 * matrix 0xC0. */
#define JOINT_TURN(mt)                                    \
    gte_ctc2_rt(MEMMAP_PTR(SCRATCHPAD(0x08)));            \
    gte_mtc2_ircol((mt));                                 \
    gte_ld_wait();                                        \
    gte_rtir12();                                         \
    gte_mfc2_ircol(MEMMAP_PTR(SCRATCHPAD(0xC0)));         \
    gte_mtc2_ircol((mt) + 2);                             \
    gte_ld_wait();                                        \
    gte_rtir12();                                         \
    gte_mfc2_ircol(MEMMAP_PTR(SCRATCHPAD(0xC2)));         \
    gte_mtc2_ircol((mt) + 4);                             \
    gte_ld_wait();                                        \
    gte_rtir12();                                         \
    gte_mfc2_ircol(MEMMAP_PTR(SCRATCHPAD(0xC4)))

#endif
