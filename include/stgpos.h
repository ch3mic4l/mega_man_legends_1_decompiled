#ifndef STGPOS_H
#define STGPOS_H

#include "ps1ptr.h"

/* Four halfwords: position (x, y, z) and a fourth, as the stage-object record keeps them at 0x14 (PS1-layout, 8 bytes). */
typedef struct { s16 x, y, z, w; } StgPos;
STATIC_ASSERT(sizeof(StgPos) == 8, stgpos_size);

/* R1 (user 2026-11-19), incompatible-view: pass a StgPos to a read-only SVECTOR consumer without changing its address.
 * The four halfwords have the same order and alignment. On PC the consumer must read through the byte representation,
 * as func_80031198 does, so it can take either position type without reading a StgPos through an incompatible lvalue.
 * ps1-split macros: PS1_STGPOS_VECTOR_ARG */
#ifdef VERSION_PC
#define PS1_STGPOS_VECTOR_ARG(position) ((void *)&(position))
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
 * ruling (question 25) for shl_05 Shl05_initialize_shot (0x800D8928), st05 Stg_run_turn_countdown and st17 func_8010B7A4 only: use it in no other function. */
#define STG_REWRITE_FLAGS(field) ((field) = (field))

#endif
