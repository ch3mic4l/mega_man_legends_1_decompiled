#ifndef OVL_STGRING_H
#define OVL_STGRING_H

#include "ovl/stgrec.h"

/* The expanding packet ring's record (the effect that st0a, st0b, st17 and st19 Stg_ring_rows_emit_expand draw; PS1-layout): the
 * generic StgRec fields with the ring's own fields at 0x90..0x9B in place of f90..f98. Its init stores the saved position halfwords
 * f90/f92/f94 and the bytes f96/f97, and sets the halfword f98 to 8; the expand step adds 8 to f98 each time a row ends.
 * A kind type (docs/record-kinds.md, form 2): handlers keep their StgRec * and cast at the kind's own access. */
typedef struct {
    STG_REC_HEAD_PREFIX
    u8 f0F;         /* 0x0F */
    STG_REC_010_A
    STG_REC_048_GENERIC
    s16 f4C;        /* 0x4C */
    STG_REC_04E_TO_090
    s16 f90;        /* 0x90 */
    s16 f92;        /* 0x92 */
    s16 f94;        /* 0x94 */
    u8 f96;         /* 0x96 */
    u8 f97;         /* 0x97 */
    u16 f98;        /* 0x98 */
    u8 pad9A[0x2];
    u32 f9C;        /* 0x9C */
    u32 fA0;        /* 0xA0 */
    u8 fA4;         /* 0xA4 */
    u8 fA5;         /* 0xA5 */
    s8 fA6;         /* 0xA6 */
    s8 fA7;         /* 0xA7 */
    u32 fA8;        /* 0xA8 */
    STG_REC_0AC_GENERIC
} StgRingRec;
PS1_LAYOUT(StgRingRec, 0xC4);
STATIC_ASSERT(STG_OFF(StgRingRec, f90) == 0x90, stgring_off_f90);
STATIC_ASSERT(STG_OFF(StgRingRec, f98) == 0x98, stgring_off_f98);
STATIC_ASSERT(STG_OFF(StgRingRec, f9C) == 0x9C, stgring_off_f9C);
STATIC_ASSERT(STG_OFF(StgRingRec, anim_id) == 0xAC, stgring_off_anim_id);
STATIC_ASSERT(STG_OFF(StgRingRec, fBC) == 0xBC, stgring_off_fBC);

#endif
