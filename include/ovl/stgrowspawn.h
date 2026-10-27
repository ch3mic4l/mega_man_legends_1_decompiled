#ifndef OVL_STGROWSPAWN_H
#define OVL_STGROWSPAWN_H

#include "common.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"

/* The records of the stage's spawn-row walker (st13 func_80108090, st0e func_8010C968, st14 func_80104058: three 700-byte functions with the same asm). The walker takes a list of rows
 * of 0x14 bytes (the caller's table entry for the stage: PS1_P of its address) and makes one object for each row of the kinds 0x20, 0x60 and 0xE0 (PS1-layout: offsets in the comments). */

/* A spawn row. The list ends with the row whose first byte is -1 (the first row is not tested). `kind` picks the pool the object comes from (0x20: func_80031418, 0x60: func_80031518,
 * 0xE0: func_80031734); `f02` is a sub-kind (0x35 in a 0x20 row and 0x2A in a 0x60 row make the spawn depend on a scene flag). */
typedef struct {
    s8 f00;         /* 0x00 */
    u8 kind;        /* 0x01 */
    u8 f02, f03, f04, f05, f06, f07; /* 0x02..0x07 */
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
    u8 f02, f03, f04, f05; /* 0x02..0x05 */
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
    u8 f02, f03, f04, f05; /* 0x02..0x05 */
    u8 pad06[6];
    u8 f0C, f0D, f0E, f0F; /* 0x0C..0x0F */
    u8 pad10[0x28];
    u16 f38, f3A, f3C; /* 0x38, 0x3A, 0x3C */
} StgRowRec;
PS1_LAYOUT(StgRowRec, 0x3E);

#ifdef NON_MATCHING
u8 *func_80031418(void);
u8 *func_80031518(void);
u8 *func_80031734(void);
s32 Sce_flag_test(u32 flag);
void func_8001DCD0(u32 flag);

/* The walker (FUNCTIONAL in the three overlays, equivalence checked by the functest src/pc/functest/st13_func_80108090.c). `rec` is the stage record whose words +0x2C, +0x30 and +0x34 are the
 * three scene flag numbers of its stage (set by its caller, func_80107DDC and its copies), `table` the address of the row list. For each row, by its kind:
 *   - 0x20: a spawn from func_80031418. A row of sub-kind 0x35 is skipped, and so is every later 0x20 row up to the next row of another kind, when the scene flag f34 is set; before the
 *     object is made scene flag 0x60C is cleared if it is set;
 *   - 0x60: a spawn from func_80031518. A row of sub-kind 0x2A is skipped when its selector f08 is 2 and the flag f2C is set, or f08 is 1 and the flag f30 is set (the skip of the last
 *     0x20 row does not carry over: any other kind starts with it cleared);
 *   - 0xE0: a spawn from func_80031734, no flags.
 * The new object (when the pool had one) gets the row's bytes 0, 2..5 and 8..0xB and its halfwords 0xC, 0xE, 0x10: the pool slots of the kinds 0x20 and 0x60 take them at +0x14, +0x16, +0x18
 * and as 16.16 words at +0x1C, +0x20, +0x24 and the byte 7 shifted left by 4 at +0x56; the records of 0xE0 at +0x38, +0x3A and +0x3C. */
static inline void Stg_row_spawn_walk(StgRec *rec, u32 table) {
    StgSpawnRow14 *row = PS1_P(StgSpawnRow14, table);
    u32 skip = 0; /* kept from row to row only across 0x20 rows */

    do {
        StgRowObj *obj;

        if (row->kind == 0x20) {
            if (row->f02 == 0x35 && Sce_flag_test(rec->f34) != 0) {
                skip = 1;
            }
            if (skip != 0) {
                continue;
            }
            if (Sce_flag_test(0x60C) != 0) {
                func_8001DCD0(0x60C);
            }
            obj = (StgRowObj *)func_80031418();
        } else {
            skip = 0;
            if (row->kind == 0x60) {
                if (row->f02 == 0x2A) {
                    if (row->f08 == 2) {
                        skip = Sce_flag_test(rec->f2C) != 0;
                    } else if (row->f08 == 1) {
                        if (Sce_flag_test(rec->f30) != 0) {
                            skip = 1;
                        }
                    }
                }
                if (skip != 0) {
                    continue;
                }
                obj = (StgRowObj *)func_80031518();
            } else if (row->kind == 0xE0) {
                StgRowRec *r = (StgRowRec *)func_80031734();

                if (r != NULL) {
                    r->f00 = row->f00;
                    r->f02 = row->f02;
                    r->f03 = row->f03;
                    r->f04 = row->f04;
                    r->f05 = row->f05;
                    r->f0C = row->f08;
                    r->f0D = row->f09;
                    r->f0E = row->f0A;
                    r->f0F = row->f0B;
                    r->f38 = row->f0C;
                    r->f3A = row->f0E;
                    r->f3C = row->f10;
                }
                continue;
            } else {
                continue;
            }
        }
        if (obj != NULL) {
            obj->f00 = row->f00;
            obj->f02 = row->f02;
            obj->f03 = row->f03;
            obj->f04 = row->f04;
            obj->f05 = row->f05;
            obj->f56 = row->f07 << 4;
            obj->f0C = row->f08;
            obj->f0D = row->f09;
            obj->f0E = row->f0A;
            obj->f0F = row->f0B;
            obj->f14 = row->f0C;
            obj->f16 = row->f0E;
            obj->f1C = (s32)((u32)(s32)obj->f14 << 16);
            obj->f18 = row->f10;
            obj->f20 = (s32)((u32)(s32)obj->f16 << 16);
            obj->f24 = (s32)((u32)(s32)obj->f18 << 16);
        }
    } while ((++row)->f00 != -1);
}
#endif /* NON_MATCHING */

#endif /* OVL_STGROWSPAWN_H */
