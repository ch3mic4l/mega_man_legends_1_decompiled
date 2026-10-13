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

INCLUDE_ASM("asm/us/main/nonmatchings/game_8003545C", func_8003545C);

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by src/pc/functest/func_800354E0.c. Matches byte for byte at -G0 with a scalar `extern s32 D_80098798` (lui/lw and
 * lui/sw per access, 40 bytes); the -G0 file around it is the D1 amendment 2026-10-12 (docs/compiler.md). Takes one slot out of the near-object mask: clears bit (31 - n) of D_80098798 (the 24 top bits select
 * near objects, func_800341BC reads the mask), n the signed byte the caller passes (the object's id, the byte +0xD of a stage record); the shift uses the low 5 bits. */
void func_800354E0(s8 n) {
    D_80098798 &= ~((1u << 31) >> (n & 31));
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_8003545C", func_800354E0);
#endif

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

INCLUDE_ASM("asm/us/main/nonmatchings/game_8003545C", func_800355F0);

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
