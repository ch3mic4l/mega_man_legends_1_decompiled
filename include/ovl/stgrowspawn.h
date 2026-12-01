#ifndef OVL_STGROWSPAWN_H
#define OVL_STGROWSPAWN_H

#include "common.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"

/* The records of the stage's spawn-row walker (st13 Stg_row_spawn_walk, st0e Stg_row_spawn_walk, st14 Stg_row_spawn_walk: three 700-byte functions with the same asm). The walker takes a list of rows
 * of 0x14 bytes (the caller's table entry for the stage: PS1_P of its address) and makes one object for each row of the kinds 0x20, 0x60 and 0xE0 (PS1-layout: offsets in the comments). */

/* A spawn row. The list ends with the row whose first byte is -1 (the first row is not tested). `kind` picks the pool the object comes from (0x20: Pool_take_class20_actor, 0x60: func_80031518,
 * 0xE0: Pool_take_classE0_object); `f02` is a sub-kind (0x35 in a 0x20 row and 0x2A in a 0x60 row make the spawn depend on a scene flag). */
typedef struct {
    s8 f00;         /* 0x00 */
    u8 kind;        /* 0x01 */
    u8 f02;         /* 0x02 */
    u8 f03;         /* 0x03 */
    u8 f04;         /* 0x04 */
    u8 f05, f06;    /* 0x05..0x06 */
    u8 f07;         /* 0x07 */
    s8 f08;         /* 0x08 (the flag selector of a 0x2A row: 1 or 2) */
    u8 f09, f0A, f0B; /* 0x09..0x0B */
    u16 f0C, f0E, f10; /* 0x0C, 0x0E, 0x10 */
    u8 pad12[2];
} StgSpawnRow14;
PS1_LAYOUT(StgSpawnRow14, 0x14);

/* The object of a row of the kind 0x20 or 0x60 (the head of a 0x3C0- or 0x10C-byte pool slot): bytes copied from the row, a halfword pair and a third halfword with their copies
 * as 16.16 words (the halfword << 16). */
typedef struct {
    u8 f00;         /* 0x00 */
    u8 pad01;
    u8 f02;         /* 0x02 */
    u8 f03;         /* 0x03 */
    u8 f04;         /* 0x04 */
    u8 f05;         /* 0x05 */
    u8 pad06[6];
    u8 f0C, f0D, f0E, f0F; /* 0x0C..0x0F */
    u8 pad10[4];
    s16 f14, f16, f18; /* 0x14, 0x16, 0x18 */
    u8 pad1A[2];
    s32 f1C, f20, f24; /* 0x1C, 0x20, 0x24 */
    u8 pad28[0x2E];
    s16 f56;        /* 0x56 */
} StgRowObj;
PS1_LAYOUT(StgRowObj, 0x58);

/* The object of a row of the kind 0xE0 (a 0x50-byte record of the pool D_800BF118): the same bytes, then the three halfwords as they are. */
typedef struct {
    u8 f00;         /* 0x00 */
    u8 pad01;
    u8 f02;         /* 0x02 */
    u8 f03;         /* 0x03 */
    u8 f04;         /* 0x04 */
    u8 f05;         /* 0x05 */
    u8 pad06[6];
    u8 f0C, f0D, f0E, f0F; /* 0x0C..0x0F */
    u8 pad10[0x28];
    u16 f38, f3A, f3C; /* 0x38, 0x3A, 0x3C */
} StgRowRec;
PS1_LAYOUT(StgRowRec, 0x3E);

/* The three scene-flag words at +0x2C, +0x30 and +0x34 of the stage record (StgRec f2C, f30, f34; PS1-layout), as the walker reads them through one
 * pointer (the asm keeps rec + 0x2C in s3). */
typedef struct {
    u32 f0; /* 0x00 (StgRec f2C) */
    u32 f4; /* 0x04 (StgRec f30) */
    u32 f8; /* 0x08 (StgRec f34) */
} StgSpawnFlags2C;
PS1_LAYOUT(StgSpawnFlags2C, 0xC);

/* The walker (FUNCTIONAL in the three overlays, PS1 build INCLUDE_ASM; the functest src/pc/functest/st13_Stg_row_spawn_walk.c runs all three). `rec` is the stage record whose words +0x2C, +0x30 and +0x34 are the
 * three scene flag numbers of its stage (set by its caller, `Stg_flag_tally_spawn_rows` and its copies), `table` the address of the row list. For each row, by its kind:
 *   - 0x20: a spawn from Pool_take_class20_actor. A row of sub-kind 0x35 sets the latch when the scene flag f34 is set, and a 0x20 row with the latch set is skipped; before the
 *     object is made scene flag 0x60C is cleared if it is set;
 *   - 0x60: a spawn from func_80031518. A row of sub-kind 0x2A is skipped when its selector f08 is 2 and the flag f2C is set, or f08 is 1 and the flag f30 is set;
 *   - 0xE0: a spawn from Pool_take_classE0_object, no flags.
 * The skip is one latch: a 0x20 row inherits the latch of the row before it, whatever its kind; every other kind clears it on entry, and a 0x60 row that a flag blocks sets it again,
 * so it then also skips the 0x20 rows that follow (up to the next row of another kind).
 * The new object (when the pool had one) gets the row's bytes 0, 2..5 and 8..0xB and its halfwords 0xC, 0xE, 0x10: the pool slots of the kinds 0x20 and 0x60 take them at +0x14, +0x16, +0x18
 * and as 16.16 words at +0x1C, +0x20, +0x24 and the byte 7 shifted left by 4 at +0x56; the records of 0xE0 at +0x38, +0x3A and +0x3C. */

#endif /* OVL_STGROWSPAWN_H */
