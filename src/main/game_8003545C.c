#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "gte.h"
#include "psyq/libgte.h"
#include "psyq/libetc.h"
#include "psyq/libc.h"
#include "actoranim.h"
#include "playerpos.h"
#include "movecheck.h"
#include "actorhelpers.h"
#include "plwork.h"
#include "nearobj.h"

extern s32 D_80098798; /* -G0 file: reached by lui/lw per access, not $gp-relative */

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by the native test src/pc/functest/func_8003545C.c (pc_functest). Not matched after the 45 minute box and a 20 minute permuter run (best
 * score 230 of the 330 the first form had): the C has the asm's frame-less shape and instruction order, the registers differ (the original keeps `fx` in a3 and the mask word in a0,
 * this C the mask word in v1, the index in a3 and `fx` in a0).
 *
 * Takes one slot of the near-object table for the record `fx` (func_80035724 passes the effect record it just made): finds the first clear bit among the top 24 of D_80098798 (bit 31 is
 * slot 0), sets it there, sets the same bit in the word at row address + 4 (`addr`, a KUSEG address with its top bits masked: the row of D_800A2F50, whose word +4 is a mask of the slots
 * its objects use), stores the record's PS1 address in D_800BE478[slot] and returns the slot. When the top 24 bits are all set it returns -1 without a store. The row word is read
 * before the mask store and written after it, the table entry last (a row over the entry loses its mask bit to the record address).
 * Proposed name: Nearobj_slot_take (the twin of Nearobj_mask_clear, which gives a slot back). */
s8 func_8003545C(u8 *fx, s32 addr) {
    s32 i = 0;
    u32 bit;
    u32 bits = D_80098798;

    if (bits >= (u32) -0x100) {
        return -1;
    }
    for (bit = 1u << 31; i < 0x18; i++, bit >>= 1) {
        if (!(bits & bit)) {
            u32 row = *PS1_KUSEG_P(u32, addr + 4);

            bits |= bit;
            D_80098798 = bits;
            *PS1_KUSEG_P(u32, addr + 4) = row | bit;
            D_800BE478[i] = PS1_A(fx);
            return i;
        }
    }
    return -1;
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_8003545C", func_8003545C);
#endif

/* Takes one slot out of the near-object mask: clears bit (31 - id) of D_80098798 (the 24 top bits select near objects, func_800341BC reads the mask), id the signed byte the caller
 * passes (the object's id, the byte +0xD of a stage record); the shift uses the low 5 bits (the PS1 instruction; PS1_SHIFT_COUNT masks the count on the host only, a count of 32 or
 * more or a negative one being undefined in C, and the test covers all 256 byte values). MATCHING at -G0 (lui/lw and lui/sw per access; at -G32 the scalar
 * would be $gp-relative); its pc_functest test stays as the equivalence test. */
void Nearobj_mask_clear(s8 id) {
    D_80098798 &= ~((1u << 31) >> PS1_SHIFT_COUNT(id));
}

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check; the title-rung RAM compare (M7) is pending. A
 * handwritten asm function (GTE), no C form was tried to match. */
/* Loads the GTE rotation matrix and control registers 0-7 from the eight scratchpad words at 0x08..0x24, then for each of the
 * 24 objects whose bit (31 - n of D_80098798, low byte ignored) is set transforms the vertex at object+0xBC with RTPS and clears the
 * two words at +0xBC and +0xC0. The original also leaves SZ3 / 4 and SXY2 in two dead stack slots; not kept. */
void func_80035508(void) {
    u32 *sp = MEMMAP_PTR(SCRATCHPAD(8));
    u32 bits;
    s32 i;

    gte_ctc2(0, sp[0]);
    gte_ctc2(1, sp[1]);
    gte_ctc2(2, sp[2]);
    gte_ctc2(3, sp[3]);
    gte_ctc2(4, sp[4]);
    gte_ctc2(5, sp[5]);
    gte_ctc2(6, sp[6]);
    gte_ctc2(7, sp[7]);
    bits = D_80098798 & ~0xFFu;
    if (bits == 0) {
        return;
    }
    for (i = 0; i < 0x18; i++, bits <<= 1) {
        if (bits > 0x7FFFFFFF) {
            u8 *obj = PS1_P(u8, D_800BE478[i]);

            gte_lwc2(0, obj, 0xBC);
            gte_lwc2(1, obj, 0xC0);
            gte_ld_wait();
            gte_rtps();
            *(s32 *)(obj + 0xBC) = 0; /* PS1-layout */
            *(s32 *)(obj + 0xC0) = 0;
        }
    }
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_8003545C", func_80035508);
#endif

extern u16 D_800B5206[], D_800B52C6[]; /* the player records' angle halfwords, 0x5F4 apart (PS1-layout) */

typedef struct {
    u32 w[8];
} Words32; /* aligned 32-byte copy unit */

/* Builds the view matrix of the player slot `slot` (records 0x5F4 bytes apart) for the heading `yaw`: the rotation is the transpose of the slot's turn (its own angle plus the base 0x800, and -yaw),
 * the translation is the slot's position (y raised by 0x96) negated and rotated by it. Writes the 32-byte matrix to `out` and returns it. */
MATRIX *func_800355F0(MATRIX *out, s32 slot, s32 yaw) {
    SVECTOR rot;
    VECTOR pos;
    MATRIX rotm;
    MATRIX inv;
    s32 off = slot * 0x5F4;

    rot.vx = -yaw & 0xFFF;
    rot.vy = (*(u16 *)((u8 *)D_800B5206 + off) + *(u16 *)((u8 *)D_800B52C6 + off) + 0x800) & 0xFFF; /* PS1-layout */
    rot.vz = 0;
    RotMatrixYXZ(&rot, &rotm);
    TransposeMatrix(&rotm, &inv);
    pos.vx = -*(s16 *)((u8 *)D_800B51C4 + off);
    pos.vy = 0x96 - *(s16 *)((u8 *)D_800B51C6 + off);
    pos.vz = -*(s16 *)((u8 *)D_800B51C8 + off);
    ApplyMatrixLV(&inv, &pos, (VECTOR *)&inv.t[0]);
    *(Words32 *)out = *(Words32 *)&inv;
    return out;
}

#ifdef NON_MATCHING
/* FUNCTIONAL: the best straight form compiles to 432 bytes against the original's 452 with 15 differing lines (`diff.py --nonmatching`): gcc cross-jumps the common tail of the two
 * `side` arms (the lhu/sh copies of the position and the hit-slot address), the original keeps both arms whole and shares only the hit-slot test; a 32 minute permuter run found
 * nothing nearer. Test `src/pc/functest/func_80035724.c`.
 *
 * Starts the effect record of one hit of the actor `rec` (the caller func_80035508 passes the two sides, 0 and 1, of the hit found for `index`, -1 for none): the record comes from
 * func_80031598 (0 when the pool is full: nothing is done). Its byte +3 is cleared; for `index` >= 0 the animation lookup func_8003545C(fx, row address) gives the signed byte +0xD,
 * and +3 becomes 0x80 when that is not negative. Byte +0 is 1. By the side (the signed index idx is the byte +0x170 of the actor for side 1, +0x171 for side 0): byte +2 is the byte
 * D_80089A8B[idx * 12], the three halfwords +0x14/+0x16/+0x18 the actor's position halfwords (+0x3C8.. for side 1, +0x3E0.. for side 0) and the hit counter, the halfword at
 * actor + idx * 8 + 0x4FA, goes down by one unless it is 0x7FFF or idx is 4, 7, 0xC or 0xD. Last the side into the halfword +0x1A, the actor's byte +1 into +0xC, the three position
 * halfwords as the high halves of the words +0x1C/+0x20/+0x24 and the actor's halfword +0x56 into +0x64. The records are reached by byte offsets (PS1-layout). */
extern u32 D_800A2F50[]; /* 12-byte rows: the first word's low 23 bits are an address argument of func_8003545C */
extern u8 D_80089A8B[]; /* the 12-byte rows of D_80089A84, byte +7 */

void func_80035724(SVECTOR *vec, s32 found, u8 *rec, s32 index, s32 side) {
    u8 *fx = func_80031598();
    s32 idx;
    s32 hp;
    s8 r;
    u8 *slot;
    s32 sp10[4]; /* unused: the original's frame has these 16 bytes */

    if (fx != NULL) {
        fx[3] = 0;
        if (index >= 0) {
            r = func_8003545C(fx, D_800A2F50[index * 3] & 0x7FFFFF);
            fx[0xD] = r;
            if (r >= 0) {
                fx[3] = 0x80;
            }
        }
        fx[0] = 1;
        if (side != 0) {
            idx = *(s8 *)(rec + 0x170);
            fx[2] = D_80089A8B[idx * 12];
            *(u16 *)(fx + 0x14) = *(u16 *)(rec + 0x3C8);
            *(u16 *)(fx + 0x16) = *(u16 *)(rec + 0x3CA);
            *(u16 *)(fx + 0x18) = *(u16 *)(rec + 0x3CC);
            slot = rec + idx * 8;
        } else {
            idx = *(s8 *)(rec + 0x171);
            fx[2] = D_80089A8B[idx * 12];
            *(u16 *)(fx + 0x14) = *(u16 *)(rec + 0x3E0);
            *(u16 *)(fx + 0x16) = *(u16 *)(rec + 0x3E2);
            *(u16 *)(fx + 0x18) = *(u16 *)(rec + 0x3E4);
            slot = rec + idx * 8;
        }
        hp = *(s16 *)(slot + 0x4FA);
        if (hp != 0x7FFF && idx != 4 && idx != 7 && (u32)(idx - 0xC) >= 2) {
            *(s16 *)(slot + 0x4FA) = hp - 1;
        }
        *(s16 *)(fx + 0x1A) = side;
        fx[0xC] = rec[1];
        *(s32 *)(fx + 0x1C) = (s32)((u32)*(s16 *)(fx + 0x14) << 16);
        *(s32 *)(fx + 0x20) = (s32)((u32)*(s16 *)(fx + 0x16) << 16);
        *(s32 *)(fx + 0x24) = (s32)((u32)*(s16 *)(fx + 0x18) << 16);
        *(u16 *)(fx + 0x64) = *(u16 *)(rec + 0x56);
    }
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_8003545C", func_80035724);
#endif

void func_800358E8(void) {
}
