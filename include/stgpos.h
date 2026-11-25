#ifndef STGPOS_H
#define STGPOS_H

#include "ps1ptr.h"

/* Four halfwords: position (x, y, z) and a fourth, as the stage-object record keeps them at 0x14 (PS1-layout, 8 bytes). */
typedef struct { s16 x, y, z, w; } StgPos;
STATIC_ASSERT(sizeof(StgPos) == 8, stgpos_size);

/* R1 (user 2026-11-19), incompatible-view: PS1 passes the original address to a read-only SVECTOR consumer.
 * PC copies the four halfwords into an SVECTOR that lives through the call.
 * ps1-split macros: PS1_STGPOS_VECTOR_ARG */
#ifdef VERSION_PC
#define PS1_STGPOS_VECTOR_ARG(position) (&(SVECTOR){ (position).x, (position).y, (position).z, (position).w })
#else
#define PS1_STGPOS_VECTOR_ARG(position) ((SVECTOR *)&(position))
#endif

/* The display position of a stage-object record (at 0x90): x, y, z and the two size bytes where StgPos keeps its fourth halfword (PS1-layout, 8 bytes). */
typedef struct { s16 x, y, z; u8 u, v; } StgPosUV;
PS1_LAYOUT(StgPosUV, 8);

/* The same four values as words (the 16.16 positions at 0x1C and 0x34 of the stage-object record; PS1-layout, 16 bytes). */
typedef struct { s32 x, y, z, w; } StgPos32;
STATIC_ASSERT(sizeof(StgPos32) == 16, stgpos32_size);

/* Array views of the same positions for callees that index all three coordinates. */
typedef union {
    StgPos point;
    s16 values[4];
} StgPosArr;
typedef union {
    StgPos32 point;
    s32 values[4];
} StgPos32Arr;
PS1_LAYOUT(StgPosArr, 8);
PS1_LAYOUT(StgPos32Arr, 16);
#ifndef VERSION_PC
STATIC_ASSERT((long)&((StgPosArr *)0)->values == 0, stgposarr_values);
STATIC_ASSERT((long)&((StgPos32Arr *)0)->values == 0, stgpos32arr_values);
#endif

/* The original rewrites these position halfwords unchanged after its velocity step (lhu/sh of one field). Allowed by the user's 2026-11-08 ruling for the
 * Stg_integrate_clamped_velocity family (nine overlay copies) only (a bare `x = x;` stays refused, devicelint D2): use it in no other function. */
#define STG_REWRITE_HALF(field) ((field) = (field))

/* The original loads the flags byte at +0 (StgRec f00) and stores it back unchanged (lbu/sb of one field). Allowed by the user's 2026-11-10
 * ruling (question 25) for shl_05 Shl05_initialize_shot (0x800D8928), st05 Stg_run_turn_countdown and st17 St17_step_cursor_effect_group only: use it in no other function. */
#define STG_REWRITE_FLAGS(field) ((field) = (field))

/* The part of an actor record that holds its position (three halfwords at +0x14): the view main Actor_position_distance reads in both of its
 * arguments, the player record and stage records alike (PS1-layout, 0x1A bytes). */
typedef struct {
    u8 pad[0x14];
    s16 x, y, z;
} Pos14;
PS1_LAYOUT(Pos14, 0x1A);

/* main: the distance between the positions of two actor records (one declaration for main and every overlay caller). */
s32 Actor_position_distance(Pos14 *a, Pos14 *b);

#endif
