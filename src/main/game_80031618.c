#include "common.h"
#include "ps1ptr.h"
#include "vararg.h"
#include "debugtext.h"
#include "objhdr.h"
#include "memmap.h"
#include "psyq/libgpu.h"
#include "psyq/libgte.h"
#include "stgturn.h"
#include "stgmove.h"
#include "psyq/libetc.h"
#include "gte.h"
#include "playerpos.h"
#include "bearing.h"
#include "meshdraw.h"
#include "scene.h"
#include "actorhelpers.h"
#include "plwork.h"
#include "actorhit.h"

/* DATA-OK: code, not data. The hex literals here are field offsets, scratchpad addresses, masks and GTE register numbers; the unit passed the
 * hygiene check's 1024-literal limit as more of its functions became C. */

extern u8 D_8009F108[], D_800C3580[], D_800BFB20[], D_8009CF88[], D_800A3B40[], D_800BF118[]; /* the pools, as bytes */
extern u32 D_800987E8, D_80098B20, D_800989F0, D_800987CC, D_800989CC; /* each pool's in-use bits (bit 31 - n: slot n) */
extern u32 D_80098A60, D_80098B64, D_80098808; /* pending bits */
extern s32 D_80098838[]; /* the 64-record pool's two in-use words */

/* Takes the first free record of the two banks of 32 records of 0x48 bytes at D_800A3B40 (in-use bits D_80098838[0] and [1]): marks it used,
 * clears its header fields and returns it (0 when all 64 are used).
 * MATCHING (m7-farmperm4, a farm permuter form); its pc_functest test stays as the equivalence test. codegen: the bank's in-use word is read once into `word` ahead of the
 * scan, and the record address is computed after the bit is set. */
u8 *func_80031618(void) {
    u32 word;
    s32 bank, i;

    for (bank = 0; bank < 2; bank++) {
        word = D_80098838[bank];
        for (i = 0; i < 0x20; i++) {
            if ((s32)(word << i) >= 0) {
                u8 *slot;

                D_80098838[bank] |= (1u << 31) >> i;
                slot = D_800A3B40 + (i + ((u32)bank << 5)) * 0x48;
                *(s16 *)(slot + 2) = 0; /* PS1-layout */
                *(u32 *)(slot + 4) = 0;
                *(u32 *)(slot + 0xC) = 0;
                *(u32 *)(slot + 8) = 0;
                slot[6] = 3;
                *(u32 *)(slot + 0x10) = 0;
                return slot;
            }
        }
    }
    return 0;
}

extern u8 D_800A2D08[]; /* 16 slots of 0x24 bytes (the pool func_8002E7A8 empties) */
extern u32 D_800987EC; /* the pool's in-use bits (bit 31 - n: slot n) */

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand, by make nonmatching-check and by the native test src/pc/functest/func_800316BC.c (pc_functest: the 16-slot pool: first-free slot of every word, the low 16 bits ignored and kept, the six fields); the title-rung RAM compare (M7) is pending.
 * Matching stopped at a loop the compiler strength-reduces differently (not attempted further). */
/* Takes the first free slot of the pool: marks it used, clears its header fields and returns it (0 when all 16 are used). */
u8 *func_800316BC(void) {
    s32 i;
    u8 *slot = D_800A2D08;

    for (i = 0; i < 16; i++, slot += 0x24) {
        if ((s32)(D_800987EC << i) >= 0) {
            *(u32 *)(slot + 0x10) = 0; /* PS1-layout */
            D_800987EC |= (1u << 31) >> i;
            *(s16 *)(slot + 2) = 0;
            *(u32 *)(slot + 4) = 0;
            *(u32 *)(slot + 0xC) = 0;
            *(u32 *)(slot + 8) = 0;
            slot[6] = 3;
            return slot;
        }
    }
    return 0;
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_80031618", func_800316BC);
#endif

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand, by make nonmatching-check and by the native test src/pc/functest/func_80031734.c (pc_functest: the 32-record pool: first-free record of every word, the whole word used, the six fields); the title-rung RAM compare (M7) is pending. Same
 * shape as func_80031418 (not attempted for a match). */
/* Takes the first free record of the pool D_800BF118 (32 records of 0x50 bytes, in-use bits D_800989CC): marks it used, clears its header
 * fields and returns it (0 when all 32 are used). */
u8 *func_80031734(void) {
    s32 i;
    u8 *slot = D_800BF118;

    for (i = 0; i < 0x20; i++, slot += 0x50) {
        if ((s32)(D_800989CC << i) >= 0) {
            *(u32 *)(slot + 0x10) = 0; /* PS1-layout */
            D_800989CC |= (1u << 31) >> i;
            *(s16 *)(slot + 2) = 0;
            *(u32 *)(slot + 4) = 0;
            *(u32 *)(slot + 0xC) = 0;
            *(u32 *)(slot + 8) = 0;
            slot[6] = 3;
            return slot;
        }
    }
    return 0;
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_80031618", func_80031734);
#endif

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked by the native test src/pc/functest/func_800317AC.c (pc_functest). Not matched: the asm addresses D_800989CC absolutely (lui/lw, lui/sw) where this -G32 file gives gp-relative accesses (4 differing lines, 112 vs 120 bytes; the array form, 5 lines, shares the address in a register). The sibling of func_80031734 for one given slot.
 * The slot arg0 (0..0x1F) of the 0x50-byte pool at D_800BF118 if its in-use bit is free: marks it used, clears its header fields and returns it (0 when arg0 is 0x20 or more, or the slot is in use). */
u8 *func_800317AC(s32 arg0) {
    extern u32 D_800989CC;
    u8 *slot;

    if (arg0 < 0x20) {
        if ((s32)(D_800989CC << arg0) >= 0) {
            slot = D_800BF118 + arg0 * 0x50;
            D_800989CC |= (1u << 31) >> arg0;
            *(s16 *)(slot + 2) = 0;
            *(u32 *)(slot + 4) = 0;
            *(u32 *)(slot + 0xC) = 0;
            *(u32 *)(slot + 8) = 0;
            slot[6] = 3;
            *(u32 *)(slot + 0x10) = 0; /* PS1-layout */
            return slot;
        }
        return 0;
    }
    return 0;
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_80031618", func_800317AC);
#endif

extern u32 D_8009880C;

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand, by make nonmatching-check and by the native test src/pc/functest/func_80031824.c
 * (pc_functest: every slot 0..31 at three byte offsets against edge and random pending / in-use words, and the address 0 of a failed
 * allocation (PS1_P_LOW) against a model of the original's numeric address). The
 * target addresses each use of the two pool words with its own lui (not reachable with plain externs). */
/* Returns the slot arg0 of the 0x3C0-byte pool to the pool: its bit goes into the pending word, which is then masked by the in-use bits.
 * Called with the pointer of address 0 too (a companion whose allocation failed, func_80112230): the index is then formed from the numeric
 * address as the original does (unsigned 32-bit subtraction; PS1_A_LOW keeps 0 at 0), and the variable shift uses its low five bits. */
void func_80031824(u8 *arg0) {
    u32 idx = (PS1_A_LOW(arg0) - PS1_A(D_8009F108)) / 960;

    D_8009880C |= (1u << 31) >> PS1_SHIFT_COUNT(idx);
    D_8009880C &= D_800987E8;
    *arg0 = 0;
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_80031618", func_80031824);
#endif

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check; the title-rung RAM compare (M7) is pending. The
 * sibling of func_80031824 for the 0x5A4-byte pool: the same code, and the same difference (8 lines: the target addresses each use of the
 * two pool words with its own lui, ours is gp-relative). */
/* Returns the slot arg0 of the 0x5A4-byte pool to the pool: its bit goes into the pending word, which is then masked by the in-use bits. */
void func_8003187C(u8 *arg0) {
    u32 idx = (u32)(arg0 - D_800C3580) / 0x5A4;

    D_80098B64 |= (1u << 31) >> idx;
    D_80098B64 &= D_80098B20;
    *arg0 = 0;
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_80031618", func_8003187C);
#endif

#ifdef NON_MATCHING
/* FUNCTIONAL: native test src/pc/functest/func_800318D8.c (pc_functest: every slot 0..31 at three byte offsets, the asm's magic-number division as the
 * model, literal images of the whole area). The siblings func_80031824 / func_8003187C do not match either: the target addresses each use of the two
 * pool words with its own lui. */
/* Returns the slot arg0 of the 32-slot pool at D_8009CF88 (0x10C bytes each) to the pool: its bit goes into the pending word D_80098808, which is
 * then masked by the in-use word D_800987CC, and the slot's first byte is cleared. */
void func_800318D8(u8 *arg0) {
    u32 idx = (u32)(arg0 - D_8009CF88) / 0x10C;

    D_80098808 |= (1u << 31) >> (idx & 31);
    D_80098808 &= D_800987CC;
    *arg0 = 0;
}

/* FUNCTIONAL: native test src/pc/functest/func_80031930.c, as func_800318D8. */
/* The same for the 16-slot pool at D_800BFB20 (0x10C bytes each) with the pending word D_80098A60 and the in-use word D_800989F0. */
void func_80031930(u8 *arg0) {
    u32 idx = (u32)(arg0 - D_800BFB20) / 0x10C;

    D_80098A60 |= (1u << 31) >> (idx & 31);
    D_80098A60 &= D_800989F0;
    *arg0 = 0;
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_80031618", func_800318D8);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80031618", func_80031930);
#endif

extern u8 D_800A3B40[]; /* extent unknown; incomplete array preserves absolute addressing */
extern s32 D_800988C8[]; /* extent unknown; incomplete array preserves absolute addressing */
extern s32 D_80098838[]; /* extent unknown; incomplete array preserves absolute addressing */

/* Returns record `rec` of the 0x48-byte record pool at D_800A3B40 (the one func_80031618 hands out; two banks of 32): its bit goes into the
 * pending word of its bank (D_800988C8 + 4 * bank), which is then masked by the bank's in-use word (D_80098838 + 4 * bank), and the record's
 * first byte is cleared. */
void func_80031988(u8 *rec) {
    s32 bank_off;
    s32 *pending;
    s32 bits;
    u32 index;

    index = (u32)(rec - D_800A3B40) / 72;
    bank_off = ((u32)(rec - D_800A3B40) / 2304) * 4;
    pending = (s32 *)((u8 *)D_800988C8 + bank_off);
    bits = *pending | (0x80000000U >> (index & 0x1F));
    *pending = bits;
    *pending = bits & *(s32 *)((u8 *)D_80098838 + bank_off);
    *rec = 0;
}


/* FUNCTIONAL: the two pool-free functions below, by the native tests src/pc/functest/func_800319F4.c and func_80031A4C.c (literal rows, each also through a model of the asm on the same input, and random sweeps). Match attempt (stopped, see docs/hard.md): the asm addresses the mask words absolutely and reloads the address at each access (lui/lw, lui at/sw), which this -G32 file only gets from sized/unsized extern arrays whose address cc1 then shares in a register (84 bytes, 14 differing lines at best; volatile 92). */
#ifdef NON_MATCHING
/* Frees a slot of the 0x24-byte pool at D_800A2D08: sets its bit in the free mask D_80098818 (from the top), masks it with D_800987EC, clears the slot's first byte. */
void func_800319F4(u8 *arg0) {
    extern u32 D_80098818, D_800987EC;
    u32 v;

    v = D_80098818 | ((1U << 31) >> ((u32)(arg0 - D_800A2D08) / 36));
    D_80098818 = v;
    D_80098818 = v & D_800987EC;
    *arg0 = 0;
}

/* The same for the 0x50-byte pool at D_800BF118 with the masks D_80098A4C and D_800989CC. */
void func_80031A4C(u8 *arg0) {
    extern u32 D_80098A4C, D_800989CC;
    u32 v;

    v = D_80098A4C | ((1U << 31) >> ((u32)(arg0 - D_800BF118) / 80));
    D_80098A4C = v;
    D_80098A4C = v & D_800989CC;
    *arg0 = 0;
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_80031618", func_800319F4);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80031618", func_80031A4C);
#endif

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check; by the native test src/pc/functest/func_80031AA4.c (pc_functest: the pending-bit words cleared and the in-use words and-not'ed pair by pair, every other byte kept). */
/* Matching stopped at 94 differing lines: every access of the target is a full address pair, nothing shared (docs/hard.md). */
/* D_800988C8 and D_80098838 are the first words of two bit-set arrays (declared above). */
extern u32 D_80098A60, D_8009880C, D_80098B64, D_80098808, D_800988CC, D_80098818, D_80098A4C; /* pending bits */
extern u32 D_800989F0, D_800987E8, D_80098B20, D_800987CC, D_8009883C, D_800987EC, D_800989CC;  /* the words they are cleared from */

/* Take the eight pending-bit words (clearing them) and clear those bits in the eight words they belong to. */
void func_80031AA4(void) {
    u32 p0 = D_80098A60, p1 = D_8009880C, p2 = D_80098B64, p3 = D_80098808;
    u32 p4 = D_800988C8[0], p5 = D_800988CC, p6 = D_80098818, p7 = D_80098A4C;

    D_80098A60 = 0;
    D_8009880C = 0;
    D_80098B64 = 0;
    D_80098808 = 0;
    D_800988C8[0] = 0;
    D_800988CC = 0;
    D_80098818 = 0;
    D_80098A4C = 0;
    D_800989F0 &= ~p0;
    D_800987E8 &= ~p1;
    D_80098B20 &= ~p2;
    D_800987CC &= ~p3;
    D_80098838[0] &= ~p4;
    D_8009883C &= ~p5;
    D_800987EC &= ~p6;
    D_800989CC &= ~p7;
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_80031618", func_80031AA4);
#endif

s32 func_80031BEC(SVECTOR *a, SVECTOR *b, s16 base, s32 lim) {
    s16 step = lim;
    u32 d = (func_80031198(a, b) - base) & 0xFFF;

    if (d < 0x800 && d < ((u32)(s16)lim << 1)) {
        step = d;
    } else if (d >= 0x800 && 0x1000 - d < ((u32)(s32)step << 1)) {
        step = 0x1000 - d;
    }
    if (d < 0x801) {
        return step;
    }
    return (s16)-step;
}

/* The pitch twin of func_80031BEC: the same limited turn, with the elevation func_8003129C(a, b) (0..0xFFF) in place of the bearing func_80031198, so the step to take from the
 * angle `base` toward the elevation of `b` seen from `a`, at most `lim`, signed. The result is a halfword. */
s32 func_80031CA4(SVECTOR *a, SVECTOR *b, s16 base, s16 lim) {
    s16 step = lim;
    u32 d = (func_8003129C(a, b) - base) & 0xFFF;

    if (d < 0x800 && d < (u32)(lim << 1)) {
        step = d;
    } else if (d >= 0x800 && 0x1000 - d < (u32)(step << 1)) {
        step = 0x1000 - d;
    }
    if (d < 0x801) {
        return step;
    }
    return (s16)-step;
}

#ifdef NON_MATCHING
/* FUNCTIONAL: not matched (the permuter reached score 25: the result sits in a3 instead of v1, nothing else differs). The signed step from the angle
 * arg1 to the angle arg0 (4096 = a full turn), limited by arg2: d = (arg0 - arg1) modulo 0x1000 as a signed halfword, then d itself when it is under
 * the limit (d under 0x800, the short way forwards), d - 0x1000 when the way back (0x1000 - d) is under the limit, else the limit with the sign of the
 * way (arg2 forwards, -arg2 backwards). The result is a sign-extended halfword in v0 (the asm ends in sll/sra), declared s32 as the callers use it
 * (some store the raw v0 without a second sll/sra). */
s32 func_80031D5C(s32 arg0, s32 arg1, s32 arg2) {
    s32 r = arg2;

    arg0 -= arg1;
    arg1 = arg0;
    if ((s16)arg0 < 0) {
        arg1 = arg0 + 0x1000;
    }
    arg0 = (s16)arg1;
    if (arg0 < 0x800) {
        if (arg0 < (s16)arg2) {
            r = arg1;
        }
    } else {
        s32 lim = (s16)arg2;

        r = arg1 - 0x1000;
        if (0x1000 - arg0 >= lim) {
            r = -arg2;
        }
    }
    return (s16)r;
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_80031618", func_80031D5C);
#endif

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by pc_functest (func_80031DCC); the stage-rung RAM compare (M7) is pending. Not matched: 10 differing lines at best (score 255; the permuter's
 * 30 minutes found nothing better that is the same code): the asm keeps the bearing in v1 and the result in v0 from the start (`move v0, zero` right after the call), cc1 keeps the bearing
 * in v0 and the result in v1, with one `move v0, v1` more at the end. Everything else is the asm's: `base2 - 0x800` kept unfolded in its own temp (the one-expression form folds it and
 * costs 22 lines), the second window's distance computed before the first test. */
/* Is the bearing from a to b (func_800310CC, 0..0xFFF, positions of 16.16 words) inside two windows modulo 0x1000? func_80031EF0's twin on word positions; the inequalities are the same
 * (bearing.h): ((w1 + t - base1) & 0xFFF) <= 2 * (s16)w1 and ((w2 + t - (base2 - 0x800)) & 0xFFF) <= 2 * (s16)w2. The sums are done on unsigned words (the original wraps). */
s32 func_80031DCC(VECTOR *a, s32 base1, s32 w1, VECTOR *b, s32 base2, s32 w2) {
    u32 ang = func_800310CC(a, b);
    u32 b2 = (u32)base2 - 0x800;
    u32 d2 = ((u32)w2 + (ang - b2)) & 0xFFF;
    u32 d1 = ((u32)w1 + (ang - (u32)base1)) & 0xFFF;

    return (s32)d1 <= (s32)((u32)w1 << 0x10) >> 0xF && (s32)d2 <= (s32)((u32)w2 << 0x10) >> 0xF;
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_80031618", func_80031DCC);
#endif

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by pc_functest (func_80031E60); not matched: 10 differing lines (score 255), the same ones as its twin func_80031DCC: the asm keeps the bearing in v1 and the
 * result in v0 from the start (`move v0, zero` right after the call), cc1 the bearing in v0 and the result in v1 with one `move v0, v1` more at the end (docs/hard-m7-stops9.md). */
/* Is the bearing from a to b (func_800310CC, 0..0xFFF, positions of 16.16 words) inside two windows modulo 0x1000? func_80031DCC's twin WITHOUT the 0x800 in the second window: the inequalities are
 * ((w1 + t - base1) & 0xFFF) <= 2 * (s16)w1 and ((w2 + t - base2) & 0xFFF) <= 2 * (s16)w2 (bearing.h). Callers: the contact code of the stage 9 effects (reached by the seeded walks of m7-stops9; not traced further).
 * The sums are done on unsigned words (the original wraps). Proposed name: Bearing_in_windows_vec (docs/naming.md). */
s32 func_80031E60(VECTOR *a, s32 base1, s32 w1, VECTOR *b, s32 base2, s32 w2) {
    u32 ang = func_800310CC(a, b);
    u32 d2 = ((u32)w2 + (ang - (u32)base2)) & 0xFFF;
    u32 d1 = ((u32)w1 + (ang - (u32)base1)) & 0xFFF;

    return (s32)d1 <= (s32)((u32)w1 << 0x10) >> 0xF && (s32)d2 <= (s32)((u32)w2 << 0x10) >> 0xF;
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_80031618", func_80031E60);
#endif

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by pc_functest (func_80031EF0); the stage-rung RAM compare (M7) is pending. Not matched: with `base2 - 0x800` in its own temp (as in its twin
 * func_80031DCC) the body, the unfolded `addiu -0x800` and the order of the two distances match; 10 differing lines remain (score 255), all register choice: the asm keeps the bearing in
 * v1 and the result in v0, cc1 the bearing in v0 and the result in v1 (then `move v0, v1`). hard-ptrorder.md, "func_80031EF0". */
/* Is the bearing from a to b (func_80031198, 0..0xFFF) inside two windows modulo 0x1000? The inequalities are in bearing.h: the first is
 * ((w1 + ang - base1) & 0xFFF) <= 2 * (s16)w1, the second ((w2 + ang - (base2 - 0x800)) & 0xFFF) <= 2 * (s16)w2, so the first window's modular origin is base1 - w1 and the
 * second's base2 - 0x800 - w2 (not base1 and base2 - 0x800). The sums and the shifts are done on unsigned words (the original wraps; a signed overflow or left shift would be undefined). */
s32 func_80031EF0(SVECTOR *a, s32 base1, s32 w1, SVECTOR *b, s32 base2, s32 w2) {
    u32 ang = func_80031198(a, b);
    u32 b2 = (u32)base2 - 0x800;
    u32 d2 = ((u32)w2 + (ang - b2)) & 0xFFF;
    u32 d1 = ((u32)w1 + (ang - (u32)base1)) & 0xFFF;

    return (s32)d1 <= (s32)((u32)w1 << 0x10) >> 0xF && (s32)d2 <= (s32)((u32)w2 << 0x10) >> 0xF;
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_80031618", func_80031EF0);
#endif

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by pc_functest (func_80031F84); not matched: 6 differing lines, all the order of the register saves in the prologue and the place of `result = 0`
 * (the asm sets it before the first branch and saves s0 first; cc1 puts the zero in the branch's delay slot). The permuter's best (score 25, 12 minutes local) was an `if (t)` around the
 * pad test with two identical arms, a device, and is not used (docs/hard-m7-stops9.md). */
/* The quadrant of the bearing between two positions against an angle (the bearing is func_80031198's, 0..0xFFF; `b` is the second position, `b->pad` bit 0 says it is a real position: when it is clear the bearing
 * is taken from b to the static position D_80097CF4 instead). With flag's low 16 bits zero the result is one of two halves, (bearing + 0x800) & 0xFFF when the bearing is within 0x400 either side
 * of the angle and the bearing with 0x10000 otherwise; otherwise the circle is cut into four windows of 0x400 around the angle: (bearing + 0x800) & 0xFFF, ((bearing + 0x400) & 0xFFF) | 0x20000, the bearing | 0x10000 and
 * ((bearing - 0x400) & 0xFFF) | 0x30000. Callers: the turn step of a stage 5 actor (func_8010AECC's, flag 0 and 1) and others; the meaning of the results is not decoded. Proposed name: Bearing_turn_quadrant (docs/naming.md). */
extern u8 D_80097CF4[]; /* not $gp in the asm: size over 32 or unsized */

s32 func_80031F84(SVECTOR *a, SVECTOR *b, s16 angle, s32 flag) {
    s32 result = 0;
    s32 t;

    if (!(b->pad & 1)) {
        a = b;
        b = (SVECTOR *)D_80097CF4;
    }
    t = func_80031198(a, b);
    if ((flag & 0xFFFF) == 0) {
        s32 bearing = (s16)t;

        if (((bearing - angle + 0x400) & 0xFFF) < 0x800) {
            result = (bearing + 0x800) & 0xFFF;
        } else {
            result = (t & 0xFFF) | 0x10000;
        }
    } else {
        s32 bearing = (s16)t;
        s32 d = bearing - angle;

        if (((d + 0x200) & 0xFFF) < 0x400) {
            result = (bearing + 0x800) & 0xFFF;
        } else if (((d + 0x600) & 0xFFF) < 0x400) {
            result = ((bearing - 0x400) & 0xFFF) | 0x30000;
        } else if (((d + 0xA00) & 0xFFF) < 0x400) {
            result = (t & 0xFFF) | 0x10000;
        } else if (((d + 0xE00) & 0xFFF) < 0x400) {
            result = ((bearing + 0x400) & 0xFFF) | 0x20000;
        }
    }
    return result;
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_80031618", func_80031F84);
#endif
