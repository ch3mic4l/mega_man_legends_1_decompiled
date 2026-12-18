#ifndef OVL_STGROWSPAWN_H
#define OVL_STGROWSPAWN_H

#include "common.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"

/* The records of the stage's spawn-row walker (st13 Stg_row_spawn_walk, st0e Stg_row_spawn_walk, st14 Stg_row_spawn_walk: three 700-byte functions with the same asm). The walker takes a list of rows
 * of 0x14 bytes (the caller's table entry for the stage: PS1_P of its address) and makes one object for each row of the kinds 0x20, 0x60 and 0xE0 (PS1-layout: offsets in the comments). */

/* A spawn row. The list ends with the row whose first byte is -1 (the first row is not tested). `kind` picks the pool the object comes from (0x20: Pool_take_class20_actor, 0x60: Pool_take_class60_actor,
 * 0xE0: Pool_take_classE0_object); `obj_kind` is the object's kind (0x35 in a 0x20 row and 0x2A in a 0x60 row make the spawn depend on a scene flag). */
typedef struct {
    s8 flag;        /* 0x00, the new object's flag byte (ObjHdr.flag); -1 ends the list */
    u8 kind;        /* 0x01 */
    u8 obj_kind;    /* 0x02, the new object's kind (its byte +2, ObjHdr.kind) */
    u8 f03;         /* 0x03 */
    u8 sub;         /* 0x04, the new object's sub-kind (its byte +4, ObjHdr.sub) */
    u8 f05, f06;    /* 0x05..0x06 */
    u8 heading;     /* 0x07, the heading / 16: the walker stores it << 4 at the object's +0x56 */
    s8 flag_select; /* 0x08 (the flag selector of a 0x2A row: 1 or 2); also copied to the object's +0x0C */
    u8 f09, f0A, f0B; /* 0x09..0x0B */
    u16 pos_x, pos_y, pos_z; /* 0x0C, 0x0E, 0x10: the spawn position (the object's +0x14..+0x18) */
    u8 pad12[2];
} StgSpawnRow14;
PS1_LAYOUT(StgSpawnRow14, 0x14);

/* The object of a row of the kind 0x20 or 0x60 (the head of a 0x3C0- or 0x10C-byte pool slot): bytes copied from the row, a halfword pair and a third halfword with their copies
 * as 16.16 words (the halfword << 16). */
typedef struct {
    u8 flag;        /* 0x00 (ObjHdr.flag) */
    u8 pad01;
    u8 kind;        /* 0x02 (ObjHdr.kind) */
    u8 f03;         /* 0x03 */
    u8 sub;         /* 0x04 (ObjHdr.sub) */
    u8 f05;         /* 0x05 */
    u8 pad06[6];
    u8 f0C, f0D, f0E, f0F; /* 0x0C..0x0F */
    u8 pad10[4];
    s16 pos_x, pos_y, pos_z; /* 0x14, 0x16, 0x18: the position (StgRec pos) */
    u8 pad1A[2];
    s32 fix_x, fix_y, fix_z; /* 0x1C, 0x20, 0x24: the position as 16.16 (StgRec f1C, f20, f24) */
    u8 pad28[0x2E];
    s16 heading;    /* 0x56, the heading (StgRec f56) */
} StgRowObj;
PS1_LAYOUT(StgRowObj, 0x58);

/* The object of a row of the kind 0xE0 (a 0x50-byte record of the pool Pool_classE0_records): the same bytes, then the three halfwords as they are. */
typedef struct {
    u8 flag;        /* 0x00 (ObjHdr.flag) */
    u8 pad01;
    u8 kind;        /* 0x02 (ObjHdr.kind) */
    u8 f03;         /* 0x03 */
    u8 sub;         /* 0x04 (ObjHdr.sub) */
    u8 f05;         /* 0x05 */
    u8 pad06[6];
    u8 f0C, f0D, f0E, f0F; /* 0x0C..0x0F */
    u8 pad10[0x28];
    u16 pos_x, pos_y, pos_z; /* 0x38, 0x3A, 0x3C: the row's spawn position */
} StgRowRec;
PS1_LAYOUT(StgRowRec, 0x3E);

/* The three scene-flag words at +0x2C, +0x30 and +0x34 of the stage record (StgRec f2C, f30, f34; PS1-layout), as the walker reads them through one
 * pointer (the asm keeps rec + 0x2C in s3). */
typedef struct {
    u32 flag_select_2; /* 0x00 (StgRec f2C): a 0x2A row of selector 2 is skipped while this scene flag is set */
    u32 flag_select_1; /* 0x04 (StgRec f30): the same for selector 1 */
    u32 flag_latch;    /* 0x08 (StgRec f34): a 0x20 row of sub-kind 0x35 sets the skip latch while this scene flag is set */
} StgSpawnFlags2C;
PS1_LAYOUT(StgSpawnFlags2C, 0xC);

/* The walker (FAKEMATCH(narrow-latch) in the three overlays, C in both builds; the functest src/pc/functest/st13_Stg_row_spawn_walk.c runs all three). `rec` is the stage record whose words +0x2C, +0x30 and +0x34 are the
 * three scene flag numbers of its stage (set by its caller, `Stg_flag_tally_spawn_rows` and its copies), `table` the address of the row list. For each row, by its kind:
 *   - 0x20: a spawn from Pool_take_class20_actor. A row of sub-kind 0x35 sets the latch when the scene flag `flag_latch` is set, and a 0x20 row with the latch set is skipped; before the
 *     object is made scene flag 0x60C is cleared if it is set;
 *   - 0x60: a spawn from Pool_take_class60_actor. A row of sub-kind 0x2A is skipped when its selector `flag_select` is 2 and the flag `flag_select_2` is set, or 1 and `flag_select_1` is set;
 *   - 0xE0: a spawn from Pool_take_classE0_object, no flags.
 * The skip is one latch: a 0x20 row inherits the latch of the row before it, whatever its kind; every other kind clears it on entry, and a 0x60 row that a flag blocks sets it again,
 * so it then also skips the 0x20 rows that follow (up to the next row of another kind).
 * The new object (when the pool had one) gets the row's bytes 0, 2..5 and 8..0xB and its halfwords 0xC, 0xE, 0x10: the pool slots of the kinds 0x20 and 0x60 take them at +0x14, +0x16, +0x18
 * and as 16.16 words at +0x1C, +0x20, +0x24 and the byte 7 shifted left by 4 at +0x56; the records of 0xE0 at +0x38, +0x3A and +0x3C. */

#endif /* OVL_STGROWSPAWN_H */
