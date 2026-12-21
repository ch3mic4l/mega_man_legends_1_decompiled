/* DATA-OK: test file, not game data (scratchpad offsets and synthetic values only). */
/* Equivalence test of `Moji_sub_00_frame_unfold` (MATCHING since m7-lane6big16; src/main/collide_moji_hud.c; asm: asm/us/main/nonmatchings/collide_moji_hud/Moji_sub_00_frame_unfold.s of the matching build's
 * split): the message window's open/close animation step, in three states of the byte +0x7D of the text slot (the play path's tutorial window, m7-userpath14).
 * The expectation comes from the asm, read instruction by instruction (R = the slot, B4 = the halfword +0xB4, B6 = +0xB6, step = the byte +0x85, Q0..Q7 = the
 * halfwords +0x88..+0x96, saved = the word +0x80):
 *   - the byte +0x7D is loaded once at the top: 0, 1 and 2 go to their state, anything else returns (nothing is written);
 *   - state 0, in the asm's order: step := 8; flags |= 0x14000000 (stored); saved := that & 0x08000000; the flags loaded AGAIN, |= 0x08000000, stored; the parse
 *     position +0x6C loaded and the byte two past it read (**after all four of those stores**: a position inside the slot sees them); b7D + 1 stored; the strips
 *     Q1, Q3, Q5, Q7 := 6 * hcells (+0x7F, reloaded for each), B4 := margin; Q0 := -B4 (B4 read back as an unsigned halfword), Q2 := B4 + 12 * wcells (+0x7E),
 *     B6 := margin, Q4 := -B4, Q6 := B4 + 12 * wcells;
 *   - state 1: flags |= 0x10000000 first; Q1, Q3 -= step; Q5, Q7 += step (step reloaded for each); then, with y the signed halfword +0xA and Q1 read back signed:
 *     returns when (y - B6) < (y + Q1) (B6 unsigned); else D_80098A58 |= 0x200000, Q0 := -B4, Q1 := -B6, b7D + 1, Q3 := -B6, Q4 := -B4, flags |= 0x12000000
 *     then flags := (flags & 0xF7FFFFFF) | saved, the parse position + 3, Q2 := B4 + 12 * wcells, Q5 := B6 + 12 * hcells, Q6 := Q2, Q7 := Q5;
 *   - state 2: flags |= 0x10000000; Q1, Q3 += step; Q5, Q7 -= step; if the signed Q5 < the signed Q1 (both read back): flags &= 0xF9FFFFFF.
 * Two independent expectations: (1) the literal rows (hand-derived complete images, no model); (2) `model()`, the asm's sequence on a shadow image of the windows,
 * with the sweep's random fill. Neither calls the C. The model is itself checked against every literal row, and the C against both. ALL of ps1ram and ALL of the
 * scratchpad are compared after every call (sf_diff, whose stray-byte controls go through the same detection function and must return the exact offset); the rows
 * add a collateral-store control inside the slot and in the scratchpad. 29 flawed models (one change each: a constant, a sign, a comparison, an order, a state)
 * must each be rejected by the literal rows and by the sweep.
 * `Moji_sub_08_frame_unfold` is a second copy of the same asm (src/main/collide_moji_hud.c, the same C, MATCHING too): every row and every sweep case runs through each of the two entries.
 * Fixture bounds (what is NOT varied): the slot is always one of the five at Moji_work; the parse position points into a 0x40-byte script window at 0x130000
 * (the margin at +2 of it), or into the slot itself (any byte: the function's own earlier stores are what the margin read sees), or into another slot; the
 * neighbours of the slot and of D_80098A58 are random data it must not touch; the scratchpad holds random bytes it must not touch. */
#include "functest.h"
#include "screenfix.h"
#include "mojislot.h"

#include <stdlib.h>

void Moji_sub_00_frame_unfold(MojiSlot *m);
void Moji_sub_08_frame_unfold(MojiSlot *m); /* a second copy of the same asm (src/main/collide_moji_hud.c): every other call goes through it */

#define SCR 0x00130000u /* the script the parse position points into */
#define SCR_LEN 0x40u
#define O_FLAGS 0x00u
#define O_Y 0x0Au
#define O_W6C 0x6Cu
#define O_B7D 0x7Du
#define O_WC 0x7Eu
#define O_HC 0x7Fu
#define O_SAVED 0x80u
#define O_STEP 0x85u
#define O_Q 0x88u
#define O_B4 0xB4u
#define O_B6 0xB6u
#define FLAW_MAX 29

static u32 c_s0, c_s1d, c_s1n, c_s2c, c_s2n, c_other, c_own, c_eq1, c_eq2, c_sp_ctl, c_wrap;

static void add_windows(SfImg *m) {
    sf_add(m, SF_REC - 0x20u, 5u * SF_RECLEN + 0x40u);
    sf_add(m, SCR, SCR_LEN);
    sf_add(m, 0x00098A40u, 0x30u); /* D_80098A58 with neighbours */
}

/* the asm, in its order, on the image; flawed variants change one thing each. Temporaries are the asm's registers; every load is at its original point */
static void model(SfImg *m, u32 r, int fl) {
    u32 st = sf_ld8(m, r + O_B7D); /* the lbu of the top */
    u32 v0, v1, a0, a1, mg = 0, p1;

    if (st == 0) {
        sf_st8(m, r + O_STEP, (u8)(fl == 1 ? 7u : 8u));
        if (fl == 5) { /* a flawed order: the margin read before the flags stores */
            mg = sf_ld8(m, sf_ld32(m, r + O_W6C) - PS1_KSEG0_BASE + 2u);
        }
        v0 = sf_ld32(m, r + O_FLAGS);
        v1 = fl == 2 ? 0x10000000u : 0x14000000u;
        a0 = 0x08000000u;
        v0 |= v1;
        sf_st32(m, r + O_FLAGS, v0);
        sf_st32(m, r + O_SAVED, v0 & (fl == 3 ? 0x04000000u : a0));
        v0 = sf_ld32(m, r + O_FLAGS);
        p1 = sf_ld32(m, r + O_W6C);
        v0 |= a0;
        sf_st32(m, r + O_FLAGS, v0);
        if (fl != 5 && fl != 11) {
            mg = sf_ld8(m, p1 - PS1_KSEG0_BASE + (fl == 4 ? 1u : 2u)); /* lbu $a0, 2($v1) */
        }
        v0 = sf_ld8(m, r + O_B7D);
        v1 = sf_ld8(m, r + (fl == 8 ? O_WC : O_HC));
        sf_st8(m, r + O_B7D, (u8)(v0 + (fl == 10 ? 2u : 1u)));
        if (fl == 11) { /* a flawed order: the margin read after the byte is stored */
            mg = sf_ld8(m, p1 - PS1_KSEG0_BASE + 2u);
        }
        v0 = v1 * 6u;
        v1 = sf_ld8(m, r + (fl == 8 ? O_WC : O_HC));
        sf_st16(m, r + O_Q + 2, (u16)v0);
        sf_st16(m, r + O_B4, (u16)mg);
        v0 = v1 * 6u;
        v1 = sf_ld8(m, r + (fl == 8 ? O_WC : O_HC));
        sf_st16(m, r + O_Q + 6, (u16)v0);
        v0 = v1 * 6u;
        v1 = sf_ld8(m, r + (fl == 8 ? O_WC : O_HC));
        sf_st16(m, r + O_Q + 10, (u16)v0);
        v0 = v1 * 6u;
        sf_st16(m, r + O_Q + 14, (u16)v0);
        v0 = sf_ld16(m, r + O_B4);
        v1 = sf_ld8(m, r + O_WC);
        v0 = fl == 7 ? v0 : 0u - v0;
        sf_st16(m, r + O_Q, (u16)v0);
        v0 = v1 * 12u;
        if (fl == 9) {
            v0 = sf_ld8(m, r + O_HC) * 12u;
        }
        v1 = sf_ld16(m, r + O_B4);
        v1 += v0;
        v0 = sf_ld16(m, r + O_B4);
        sf_st16(m, r + O_B6, (u16)(fl == 6 ? 0u : mg));
        sf_st16(m, r + O_Q + 4, (u16)v1);
        v1 = sf_ld8(m, r + O_WC);
        v0 = 0u - v0;
        sf_st16(m, r + O_Q + 8, (u16)v0);
        v0 = v1 * 12u;
        v1 = sf_ld16(m, r + O_B4);
        v1 += v0;
        sf_st16(m, r + O_Q + 12, (u16)v1);
    } else if (st == 1) {
        v1 = 0x10000000u;
        v0 = sf_ld32(m, r + O_FLAGS);
        a0 = sf_ld8(m, r + O_STEP);
        a1 = sf_ld8(m, r + O_STEP);
        v0 |= fl == 22 ? 0x04000000u : v1;
        sf_st32(m, r + O_FLAGS, v0);
        v0 = sf_ld16(m, r + O_Q + 2);
        v1 = sf_ld16(m, r + O_Q + 6);
        v0 = fl == 12 ? v0 + a0 : v0 - a0;
        a0 = sf_ld8(m, r + O_STEP);
        v1 -= a1;
        sf_st16(m, r + O_Q + 2, (u16)v0);
        v0 = sf_ld16(m, r + O_Q + 10);
        a1 = sf_ld8(m, r + O_STEP);
        sf_st16(m, r + O_Q + 6, (u16)v1);
        v1 = sf_ld16(m, r + O_Q + 14);
        v0 = fl == 13 ? v0 - a0 : v0 + a0;
        sf_st16(m, r + O_Q + 10, (u16)v0);
        v0 = (u32)(s32)(s16)sf_ld16(m, r + O_Y);
        v1 += a1;
        sf_st16(m, r + O_Q + 14, (u16)v1);
        v1 = fl == 15 ? sf_ld16(m, r + O_Q + 2) : (u32)(s32)(s16)sf_ld16(m, r + O_Q + 2);
        a0 = sf_ld16(m, r + O_B6);
        v1 = v0 + v1;
        v0 = v0 - a0;
        if (fl == 14 ? (s32)v0 <= (s32)v1 : (s32)v0 < (s32)v1) {
            return;
        }
        a0 = 0xF7FFFFFFu;
        if (fl == 20) {
            a0 = 0xFBFFFFFFu;
        }
        v0 = sf_ld32(m, SF_FLAGS);
        v1 = 0x200000u;
        a1 = v0; /* the loaded word, for the flawed variant that stores it back unchanged */
        v0 |= v1;
        sf_st32(m, SF_FLAGS, fl == 16 ? a1 : v0);
        v0 = sf_ld16(m, r + O_B4);
        v1 = sf_ld16(m, r + O_B6);
        a1 = sf_ld8(m, r + O_B7D);
        v0 = 0u - v0;
        sf_st16(m, r + O_Q, (u16)v0);
        v0 = sf_ld16(m, r + O_B6);
        v1 = 0u - v1;
        sf_st16(m, r + O_Q + 2, (u16)v1);
        v1 = sf_ld16(m, r + O_B4);
        a1 += 1u;
        sf_st8(m, r + O_B7D, (u8)(fl == 19 ? a1 - 1u : a1));
        v0 = 0u - v0;
        sf_st16(m, r + O_Q + 6, (u16)v0);
        v0 = sf_ld32(m, r + O_FLAGS);
        v1 = 0u - v1;
        sf_st16(m, r + O_Q + 8, (u16)v1);
        v1 = fl == 23 ? 0x10000000u : 0x12000000u;
        v0 |= v1;
        sf_st32(m, r + O_FLAGS, v0);
        v0 &= a0;
        a0 = sf_ld32(m, r + O_SAVED);
        v1 = sf_ld32(m, r + O_W6C);
        v0 |= fl == 18 ? 0u : a0;
        sf_st32(m, r + O_FLAGS, v0);
        v0 = sf_ld8(m, r + O_WC);
        a0 = sf_ld8(m, r + O_HC);
        v1 += fl == 17 ? 2u : 3u;
        sf_st32(m, r + O_W6C, v1);
        v1 = v0 * 12u;
        v0 = sf_ld16(m, r + O_B4);
        v0 += v1;
        v1 = a0 * 12u;
        sf_st16(m, r + O_Q + 4, (u16)v0);
        v0 = sf_ld16(m, r + (fl == 21 ? O_B4 : O_B6));
        a0 = sf_ld8(m, r + O_WC);
        v0 += v1;
        v1 = a0 * 12u;
        sf_st16(m, r + O_Q + 10, (u16)v0);
        v0 = sf_ld16(m, r + O_B4);
        a0 = sf_ld8(m, r + O_HC);
        v0 += v1;
        sf_st16(m, r + O_Q + 12, (u16)v0);
        v0 = a0 * 12u;
        v1 = sf_ld16(m, r + O_B6);
        v1 += v0;
        sf_st16(m, r + O_Q + 14, (u16)v1);
    } else if (st == 2 || (fl == 29 && st == 3)) {
        u32 s5, s1;

        v0 = sf_ld32(m, r + O_FLAGS);
        a1 = sf_ld8(m, r + O_STEP);
        v1 = sf_ld16(m, r + O_Q + 2);
        v0 |= 0x10000000u;
        a0 = sf_ld8(m, r + O_STEP);
        v1 += fl == 28 ? 0u - a1 : a1;
        sf_st32(m, r + O_FLAGS, v0);
        v0 = sf_ld16(m, r + O_Q + 6);
        a1 = sf_ld8(m, r + O_STEP);
        sf_st16(m, r + O_Q + 2, (u16)v1);
        v1 = sf_ld16(m, r + O_Q + 10);
        v0 += a0;
        a0 = sf_ld8(m, r + O_STEP);
        v1 = fl == 24 ? v1 + a1 : v1 - a1;
        sf_st16(m, r + O_Q + 6, (u16)v0);
        v0 = sf_ld16(m, r + O_Q + 14);
        a1 = (u32)(s32)(s16)sf_ld16(m, r + O_Q + 2);
        sf_st16(m, r + O_Q + 10, (u16)v1);
        s5 = sf_ld16(m, r + O_Q + 10);
        s1 = a1;
        v0 -= a0;
        sf_st16(m, r + O_Q + 14, (u16)v0);
        if (fl == 27 ? (s32)(s16)s5 >= (s32)s1 : fl == 25 ? s5 < (u16)s1 : (s32)(s16)s5 < (s32)s1) {
            v0 = sf_ld32(m, r + O_FLAGS);
            sf_st32(m, r + O_FLAGS, v0 & (fl == 26 ? 0xFBFFFFFFu : 0xF9FFFFFFu));
        }
    }
}

static u32 lit_detect[FLAW_MAX + 1];
static u32 ncalls;

static void scratch_random(void) {
    u32 i;

    for (i = 0; i < PS1_SCRATCH_SIZE; i += 4) {
        u32 v = sf_rng();

        memcpy(g_scratch + i, &v, 4);
    }
    sf_snapshot_scratch();
}

static void report(const char *what, u32 d) {
    fprintf(stderr, "Moji_sub_00_frame_unfold: %s: %s differs at 0x%X\n", what, d > PS1_RAM_SIZE ? "the scratchpad" : "ps1ram",
            d > PS1_RAM_SIZE ? d - 1 - PS1_RAM_SIZE : d - 1);
}

/* entry 0 is Moji_sub_00_frame_unfold, entry 1 its twin Moji_sub_08_frame_unfold (the same asm) */
static void call(u32 r, u32 entry) {
    if (entry != 0) {
        Moji_sub_08_frame_unfold((MojiSlot *)(ps1ram + r));
    } else {
        Moji_sub_00_frame_unfold((MojiSlot *)(ps1ram + r));
    }
}

/* one case: the image, the call, the complete-RAM and scratchpad comparison, once through each entry; `fl` selects a flawed model (the comparison then must fail somewhere) */
static int run_case(SfImg *pre, u32 slot, int fl) {
    SfImg want;
    u32 r = SF_REC + slot * SF_RECLEN, d, at, e;
    int bad = 0;

    want = *pre;
    model(&want, r, fl);
    if (fl != 0) {
        sf_to_ram(pre);
        call(r, 0);
        return sf_diff(&want) != 0;
    }
    for (e = 0; e < 2; e++) {
        sf_to_ram(pre);
        call(r, e);
        ncalls++;
        d = sf_diff(&want);
        if (d != 0) {
            char what[32];

            snprintf(what, sizeof(what), "slot %u entry %u", slot, e);
            report(what, d);
            bad = 1;
        }
        if ((ncalls & 63u) == 0) { /* a collateral store into the scratchpad after the call: the complete comparison must reject it */
            sf_to_ram(pre);
            call(r, e);
            at = sf_rng() % PS1_SCRATCH_SIZE;
            g_scratch[at] ^= 0x10u;
            FT_CHECK(sf_diff(&want) == PS1_RAM_SIZE + at + 1u);
            c_sp_ctl++;
        }
    }
    return bad;
}

/* ---- the literal rows: hand-derived images, written without the model ---- */
typedef struct {
    u32 slot, b7d, wc, hc, y;
    u32 own, ptr_off, margin; /* own: the parse position is slot + ptr_off; else SCR + ptr_off with the margin byte at +2 of it */
    u32 flags_in, saved_in, step_in, d58_in;
    u32 qin[8], b4in, b6in;
    u32 flags_out, saved_out, step_out, b7d_out;
    u32 qout[8], b4out, b6out, ptr_delta, d58_out;
} Row;

#define P16 0xA5A5u
#define P32 0xA5A5A5A5u
#define U16(x) ((u32)(u16)(x))

static const Row rows[] = {
    /* 0: state 0, margin 5, 3 x 2 cells: B4 = B6 = 5; Q = (-5, 12) (41, 12) (-5, 12) (41, 12); flags 1 -> 0x1C000001; saved = 0x14000001 & 0x08000000 = 0 */
    {0, 0, 3, 2, P16, 0, 4, 5, 0x00000001u, P32, 0xA5u, 0x10u, {P16, P16, P16, P16, P16, P16, P16, P16}, P16, P16,
     0x1C000001u, 0, 8, 1, {U16(-5), 12, 41, 12, U16(-5), 12, 41, 12}, 5, 5, 0, 0x10u},
    /* 1: margin 0xFF, 0 x 255 cells: 6 * 255 = 1530; flags 0x08000000 -> 0x1C000000, saved 0x08000000 */
    {3, 0, 0, 255, P16, 0, 0, 0xFF, 0x08000000u, P32, 0, 0, {P16, P16, P16, P16, P16, P16, P16, P16}, P16, P16,
     0x1C000000u, 0x08000000u, 8, 1, {U16(-255), 1530, 255, 1530, U16(-255), 1530, 255, 1530}, 255, 255, 0, 0},
    /* 2: margin 0, 255 x 0 cells: 12 * 255 = 3060; flags all ones: saved 0x08000000 */
    {4, 0, 255, 0, P16, 0, 9, 0, 0xFFFFFFFFu, P32, 0x77, 0x200000u, {P16, P16, P16, P16, P16, P16, P16, P16}, P16, P16,
     0xFFFFFFFFu, 0x08000000u, 8, 1, {0, 0, 3060, 0, 0, 0, 3060, 0}, 0, 0, 0, 0x200000u},
    /* 3: the position is slot + 1: the margin byte is the flags' byte 3 after BOTH stores: 0x14 | 0x08 = 0x1C = 28; 1 x 1 cells */
    {1, 0, 1, 1, P16, 1, 1, 0, 0x00000001u, P32, 0xA5u, 0, {P16, P16, P16, P16, P16, P16, P16, P16}, P16, P16,
     0x1C000001u, 0, 8, 1, {U16(-28), 6, 40, 6, U16(-28), 6, 40, 6}, 28, 28, 0, 0},
    /* 4: the position is slot + 0x83: the margin byte is the step byte (+0x85) just stored: 8; 2 x 3 cells: Q1 = 18, x1 = 8 + 24 = 32 */
    {2, 0, 2, 3, P16, 1, 0x83, 0, 0x00000000u, P32, 0xA5u, 0, {P16, P16, P16, P16, P16, P16, P16, P16}, P16, P16,
     0x1C000000u, 0, 8, 1, {U16(-8), 18, 32, 18, U16(-8), 18, 32, 18}, 8, 8, 0, 0},
    /* 5: the position is slot + 0x7E: the margin byte is the low byte of the saved word (+0x80) just stored: 0 */
    {0, 0, 0, 0, P16, 1, 0x7E, 0, 0xFFFFFFFFu, P32, 0xA5u, 0, {P16, P16, P16, P16, P16, P16, P16, P16}, P16, P16,
     0xFFFFFFFFu, 0x08000000u, 8, 1, {0, 0, 0, 0, 0, 0, 0, 0}, 0, 0, 0, 0},
    /* 6: the position is slot + 0x7B: the margin byte is b7D before its increment: 0 (not 1); 1 x 1 cells */
    {3, 0, 1, 1, P16, 1, 0x7B, 0, 0x00000000u, P32, 0xA5u, 0, {P16, P16, P16, P16, P16, P16, P16, P16}, P16, P16,
     0x1C000000u, 0, 8, 1, {0, 6, 12, 6, 0, 6, 12, 6}, 0, 0, 0, 0},
    /* 7: the position is slot + 0xB2: the margin byte is the low byte of B4 before its store (0x37 = 55); 1 x 1 cells */
    {4, 0, 1, 1, P16, 1, 0xB2, 0, 0x00000000u, P32, 0xA5u, 0, {P16, P16, P16, P16, P16, P16, P16, P16}, 0x37u, P16,
     0x1C000000u, 0, 8, 1, {U16(-55), 6, 67, 6, U16(-55), 6, 67, 6}, 55, 55, 0, 0},
    /* 8: the position is slot + 0x86: the margin byte is the low byte of Q0 before its store (0x0123 -> 0x23 = 35); 0 x 0 cells */
    {0, 0, 0, 0, P16, 1, 0x86, 0, 0x00000000u, P32, 0xA5u, 0, {0x0123u, P16, P16, P16, P16, P16, P16, P16}, P16, P16,
     0x1C000000u, 0, 8, 1, {U16(-35), 0, 35, 0, U16(-35), 0, 35, 0}, 35, 35, 0, 0},
    /* 9: state 1, not done: y 100, step 8, Q1 = Q3 = 12 -> 4, Q5 = Q7 = 12 -> 20; y - B6 = 95 >= y + 4 = 104? no: returns; flags 2 -> 0x10000002 */
    {1, 1, 3, 2, 100, 0, 4, 5, 0x00000002u, 0x08000000u, 8, 0x10u, {U16(-7), 12, 41, 12, U16(-7), 12, 41, 12}, 7, 5,
     0x10000002u, 0x08000000u, 8, 1, {U16(-7), 4, 41, 4, U16(-7), 20, 41, 20}, 7, 5, 0, 0x10u},
    /* 10: state 1, done: Q1 = -2 -> -10, 95 >= 90: D_80098A58 0x10 -> 0x200010; Q0 = -7, Q1 = Q3 = -5, Q4 = -7, b7D 1 -> 2; flags 0x08000000 | 0x10000000 |
     * 0x12000000 = 0x1A000000, & 0xF7FFFFFF = 0x12000000, | saved 0; w6C + 3; Q2 = Q6 = 7 + 36 = 43, Q5 = Q7 = 5 + 24 = 29 */
    {2, 1, 3, 2, 100, 0, 4, 5, 0x08000000u, 0, 8, 0x10u, {U16(-7), U16(-2), 41, U16(-2), U16(-7), 12, 41, 12}, 7, 5,
     0x12000000u, 0, 8, 2, {U16(-7), U16(-5), 43, U16(-5), U16(-7), 29, 43, 29}, 7, 5, 3, 0x200010u},
    /* 11: state 1, done on equality (y - 5 >= y + Q1 with Q1 = -2 - 3 = -5), y = -16, saved all ones -> flags all ones; D_80098A58 (1<<31)|1 -> (1<<31)|0x200001 */
    {3, 1, 3, 2, U16(-16), 0, 8, 5, 0x00000000u, 0xFFFFFFFFu, 3, ((1u << 31) | 1u), {U16(-7), U16(-2), 41, U16(-2), U16(-7), 40, 41, 40}, 7, 5,
     0xFFFFFFFFu, 0xFFFFFFFFu, 3, 2, {U16(-7), U16(-5), 43, U16(-5), U16(-7), 29, 43, 29}, 7, 5, 3, ((1u << 31) | 0x200001u)},
    /* 12: state 1, one short of equality: Q1 = -1 -> -4 > -5: 1000 - 5 >= 1000 - 4? no; flags 0xE0000000 -> 0xF0000000 */
    {4, 1, 3, 2, 1000, 0, 0, 5, 0xE0000000u, 0x08000000u, 3, 0, {U16(-7), U16(-1), 41, U16(-1), U16(-7), 50, 41, 50}, 7, 5,
     0xF0000000u, 0x08000000u, 3, 1, {U16(-7), U16(-4), 41, U16(-4), U16(-7), 53, 41, 53}, 7, 5, 0, 0},
    /* 13: state 1, step 255, not done, Q5 wraps: 32767 + 255 = 33022 -> -32514 as a signed halfword; Q1 = 32767 - 255 = 32512; flags 0 -> 0x10000000 */
    {0, 1, 3, 2, 0, 0, 4, 5, 0x00000000u, 0, 255, 0x10u, {U16(-7), 32767, 41, 32767, U16(-7), 32767, 41, 32767}, 7, 5,
     0x10000000u, 0, 255, 1, {U16(-7), 32512, 41, 32512, U16(-7), U16(-32514), 41, U16(-32514)}, 7, 5, 0, 0x10u},
    /* 14: state 1, done with a negative Q1 read signed (-10), y 100 (as in 10) but the other cells 1 x 4: Q2 = 7 + 12, Q5 = 5 + 48 */
    {1, 1, 1, 4, 100, 0, 4, 5, 0x00000000u, 0x00000004u, 8, 0, {U16(-7), U16(-2), 41, U16(-2), U16(-7), 12, 41, 12}, 7, 5,
     0x12000004u, 0x00000004u, 8, 2, {U16(-7), U16(-5), 19, U16(-5), U16(-7), 53, 19, 53}, 7, 5, 3, 0x200000u},
    /* 15: state 2, no crossing: Q1 = Q3 = 10 -> 13, Q5 = Q7 = 20 -> 17; 17 < 13? no; flags 1 -> 0x10000001 */
    {1, 2, 3, 2, P16, 0, 4, 5, 0x00000001u, P32, 3, 0x10u, {U16(-7), 10, 41, 10, U16(-7), 20, 41, 20}, 7, 5,
     0x10000001u, P32, 3, 2, {U16(-7), 13, 41, 13, U16(-7), 17, 41, 17}, 7, 5, 0, 0x10u},
    /* 16: state 2, crossing: Q5 = 12 -> 9 < 13: flags 0xFFFFFFFF -> 0xF9FFFFFF */
    {2, 2, 3, 2, P16, 0, 4, 5, 0xFFFFFFFFu, P32, 3, 0, {U16(-7), 10, 41, 10, U16(-7), 12, 41, 12}, 7, 5,
     0xF9FFFFFFu, P32, 3, 2, {U16(-7), 13, 41, 13, U16(-7), 9, 41, 9}, 7, 5, 0, 0},
    /* 17: state 2, equality: Q1 = 13, Q5 = 13: not less: flags 0x06000000 -> 0x16000000 */
    {3, 2, 3, 2, P16, 0, 4, 5, 0x06000000u, P32, 3, 0, {U16(-7), 10, 41, 10, U16(-7), 16, 41, 16}, 7, 5,
     0x16000000u, P32, 3, 2, {U16(-7), 13, 41, 13, U16(-7), 13, 41, 13}, 7, 5, 0, 0},
    /* 18: state 2, signed: Q5 = -32765 - 3 = -32768 (0x8000) < Q1 = 3: flags 0x06000000 -> 0x10000000 */
    {4, 2, 3, 2, P16, 0, 4, 5, 0x06000000u, P32, 3, 0, {U16(-7), 0, 41, 0, U16(-7), U16(-32765), 41, U16(-32765)}, 7, 5,
     0x10000000u, P32, 3, 2, {U16(-7), 3, 41, 3, U16(-7), 0x8000u, 41, 0x8000u}, 7, 5, 0, 0},
    /* 19: state 2, step 255: Q1 = 0 -> 255, Q5 = 300 -> 45 < 255: flags 0x0E000000 -> 0x18000000 */
    {0, 2, 3, 2, P16, 0, 4, 5, 0x0E000000u, P32, 255, 0, {U16(-7), 0, 41, 0, U16(-7), 300, 41, 300}, 7, 5,
     0x18000000u, P32, 255, 2, {U16(-7), 255, 41, 255, U16(-7), 45, 41, 45}, 7, 5, 0, 0},
    /* 20: state 3 and 0xFF and 0x80: nothing changes */
    {1, 3, 3, 2, 100, 0, 4, 5, 0x12345678u, 0x08000000u, 8, 0x10u, {U16(-7), U16(-2), 41, U16(-2), U16(-7), 12, 41, 12}, 7, 5,
     0x12345678u, 0x08000000u, 8, 3, {U16(-7), U16(-2), 41, U16(-2), U16(-7), 12, 41, 12}, 7, 5, 0, 0x10u},
    {2, 0xFF, 3, 2, 100, 0, 4, 5, 0x12345678u, 0x08000000u, 8, 0x10u, {U16(-7), U16(-2), 41, U16(-2), U16(-7), 12, 41, 12}, 7, 5,
     0x12345678u, 0x08000000u, 8, 0xFF, {U16(-7), U16(-2), 41, U16(-2), U16(-7), 12, 41, 12}, 7, 5, 0, 0x10u},
    {4, 0x80, 3, 2, 100, 0, 4, 5, 0x12345678u, 0x08000000u, 8, 0x10u, {U16(-7), U16(-2), 41, U16(-2), U16(-7), 12, 41, 12}, 7, 5,
     0x12345678u, 0x08000000u, 8, 0x80, {U16(-7), U16(-2), 41, U16(-2), U16(-7), 12, 41, 12}, 7, 5, 0, 0x10u},
};

static void literal_rows(void) {
    SfImg pre, want, mi;
    u32 i, k, r, d, fl, pos;

    for (i = 0; i < sizeof(rows) / sizeof(rows[0]); i++) {
        const Row *w = &rows[i];

        sf_reset(&pre);
        add_windows(&pre);
        memset(pre.buf, 0xA5, pre.used); /* a known pattern everywhere: a collateral store shows */
        if (i == 0) {
            memset(g_scratch, 0x5A, PS1_SCRATCH_SIZE);
        }
        r = SF_REC + w->slot * SF_RECLEN;
        pos = w->own ? r + w->ptr_off : SCR + w->ptr_off;
        sf_st8(&pre, r + O_B7D, (u8)w->b7d);
        sf_st8(&pre, r + O_WC, (u8)w->wc);
        sf_st8(&pre, r + O_HC, (u8)w->hc);
        sf_st16(&pre, r + O_Y, (u16)w->y);
        sf_st32(&pre, r + O_FLAGS, w->flags_in);
        sf_st32(&pre, r + O_SAVED, w->saved_in);
        sf_st8(&pre, r + O_STEP, (u8)w->step_in);
        sf_st32(&pre, SF_FLAGS, w->d58_in);
        for (k = 0; k < 8; k++) {
            sf_st16(&pre, r + O_Q + 2u * k, (u16)w->qin[k]);
        }
        sf_st16(&pre, r + O_B4, (u16)w->b4in);
        sf_st16(&pre, r + O_B6, (u16)w->b6in);
        if (!w->own) {
            sf_st8(&pre, pos + 2u, (u8)w->margin);
        }
        sf_st32(&pre, r + O_W6C, PS1_KSEG0_BASE + pos);
        want = pre;
        sf_st32(&want, r + O_FLAGS, w->flags_out);
        sf_st32(&want, r + O_SAVED, w->saved_out);
        sf_st8(&want, r + O_STEP, (u8)w->step_out);
        sf_st8(&want, r + O_B7D, (u8)w->b7d_out);
        for (k = 0; k < 8; k++) {
            sf_st16(&want, r + O_Q + 2u * k, (u16)w->qout[k]);
        }
        sf_st16(&want, r + O_B4, (u16)w->b4out);
        sf_st16(&want, r + O_B6, (u16)w->b6out);
        sf_st32(&want, r + O_W6C, PS1_KSEG0_BASE + pos + w->ptr_delta);
        sf_st32(&want, SF_FLAGS, w->d58_out);
        if (i == 0) {
            sf_snapshot();
        }
        /* the model against the literal row: the asm-order model and the hand-derived image must agree on every window byte */
        mi = pre;
        model(&mi, r, 0);
        if (sf_diff_img(&mi, &want) != 0) {
            fprintf(stderr, "Moji_sub_00_frame_unfold: model differs from literal row %u at 0x%X\n", i, sf_diff_img(&mi, &want) - 1u);
        }
        FT_CHECK(sf_diff_img(&mi, &want) == 0);
        for (k = 0; k < 2; k++) { /* each entry: Moji_sub_00_frame_unfold, then its twin Moji_sub_08_frame_unfold */
            sf_to_ram(&pre);
            call(r, k);
            d = sf_diff(&want);
            if (d != 0) {
                char what[32];

                snprintf(what, sizeof(what), "literal row %u entry %u", i, k);
                report(what, d);
            }
            FT_CHECK(d == 0);
        }
        /* the collateral-store controls: one stray byte inside the slot, and three in the scratchpad, each rejected by the complete comparison */
        sf_to_ram(&pre);
        call(r, 0);
        ps1ram[r + 0x30u] ^= 0x01u;
        FT_CHECK(sf_diff(&want) == r + 0x30u + 1u);
        for (k = 0; k < 3; k++) {
            static const u32 SP_AT[3] = {0, 0x40, 0x1FFF};

            sf_to_ram(&pre);
            call(r, 0);
            g_scratch[SP_AT[k]] ^= 0x01u;
            FT_CHECK(sf_diff(&want) == PS1_RAM_SIZE + SP_AT[k] + 1u);
            c_sp_ctl++;
        }
        for (fl = 1; fl <= FLAW_MAX; fl++) {
            sf_to_ram(&pre);
            call(r, 0);
            {
                SfImg fw = pre;

                model(&fw, r, (int)fl);
                if (sf_diff(&fw) != 0) {
                    lit_detect[fl]++;
                }
            }
        }
    }
}

/* ---- the seeded sweep ---- */
static u32 pick(const u32 *v, u32 n) {
    return v[sf_rng() % n];
}

static void random_case(SfImg *pre, u32 slot, u32 st) {
    static const u32 STEPS[] = {0, 1, 2, 3, 8, 255, 127, 128};
    u32 r = SF_REC + slot * SF_RECLEN, step, kind, pos, b6, y, q1f, delta, k;
    static const s32 DELTAS[] = {-2, -1, 0, 0, 1, 2};

    sf_random(pre);
    scratch_random();
    step = sf_rng() % 3u == 0 ? sf_rng() & 0xFFu : pick(STEPS, 8);
    sf_st8(pre, r + O_B7D, (u8)st);
    sf_st8(pre, r + O_STEP, (u8)step);
    if (sf_rng() % 4u != 0) { /* cells: mostly small */
        sf_st8(pre, r + O_WC, (u8)(sf_rng() & 7u));
        sf_st8(pre, r + O_HC, (u8)(sf_rng() & 7u));
    }
    kind = sf_rng() % 10u;
    if (kind < 6u) {
        pos = SCR + (sf_rng() % 0x3Cu);
    } else if (kind < 8u) { /* inside its own slot: any byte the function writes or reads */
        pos = r + (sf_rng() % (SF_RECLEN - 2u));
        if (st == 0) {
            c_own++;
        }
    } else { /* inside another slot */
        pos = SF_REC + ((slot + 1u + sf_rng() % 4u) % 5u) * SF_RECLEN + (sf_rng() % (SF_RECLEN - 2u));
    }
    if (st == 0 && sf_rng() % 2u == 0) { /* aimed at the margin read's order: the byte is one the function writes (flags, saved, step, b7D, the corners, B4) */
        static const u32 TARGETS[] = {0, 1, 2, 3, 0x7D, 0x80, 0x81, 0x82, 0x83, 0x85, 0x88, 0x89, 0x8A, 0x8B, 0x8E, 0x90, 0x94, 0x96, 0x97, 0xB4, 0xB5};

        pos = r + pick(TARGETS, sizeof(TARGETS) / sizeof(TARGETS[0])) - 2u;
        c_own++;
    }
    sf_st32(pre, r + O_W6C, PS1_KSEG0_BASE + pos);
    if (sf_rng() % 3u == 0) {
        sf_st32(pre, SF_FLAGS, pick((const u32[]){0, 0xFFFFFFFFu, 0x200000u, (1u << 31)}, 4));
    }
    if (sf_rng() % 3u == 0) {
        sf_st32(pre, r + O_FLAGS, pick((const u32[]){0, 0xFFFFFFFFu, 0x08000000u, 0x06000000u, 0x10000000u, 0xF7FFFFFFu}, 6));
    }
    if (sf_rng() % 3u == 0) {
        sf_st32(pre, r + O_SAVED, pick((const u32[]){0, 0xFFFFFFFFu, 0x08000000u}, 3));
    }
    if (st == 1) {
        /* aimed at the comparison: Q1 after the step = -B6 + delta (delta -2..2), so equality and both neighbours are common */
        b6 = sf_rng() % 3u == 0 ? sf_rng() & 0xFFFFu : sf_rng() % 300u;
        y = sf_rng() & 0xFFFFu;
        delta = (u32)DELTAS[sf_rng() % 6u];
        q1f = (0u - b6 + delta) & 0xFFFFu;
        sf_st16(pre, r + O_B6, (u16)b6);
        sf_st16(pre, r + O_Y, (u16)y);
        if (sf_rng() % 4u != 0 && b6 < 3000u) {
            sf_st16(pre, r + O_Q + 2, (u16)(q1f + step));
            if (((s32)(s16)q1f + (s32)b6) == 0) {
                c_eq1++;
            }
        }
        if (sf_rng() % 8u == 0) { /* near the 16-bit edges: wrap and sign */
            sf_st16(pre, r + O_Q + 10, (u16)pick((const u32[]){0x7FFFu, 0x8000u, 0xFFFFu, 0, 0x7F00u}, 5));
            c_wrap++;
        }
    } else if (st == 2) {
        /* aimed at the crossing: Q5 after = Q1 after + delta */
        u32 q1 = sf_rng() & 0xFFFFu;

        delta = (u32)DELTAS[sf_rng() % 6u];
        if (sf_rng() % 4u != 0) {
            sf_st16(pre, r + O_Q + 2, (u16)q1);
            sf_st16(pre, r + O_Q + 10, (u16)(q1 + 2u * step + delta));
            if (delta == 0) {
                c_eq2++;
            }
        }
        if (sf_rng() % 8u == 0) {
            k = pick((const u32[]){0x7FFFu, 0x8000u, 0xFFFFu, 0, 0x7F00u}, 5);
            sf_st16(pre, r + O_Q + 10, (u16)k);
            sf_st16(pre, r + O_Q + 2, (u16)(k ^ 0x8000u));
            c_wrap++;
        }
    }
    if (sf_rng() % 3u != 0 && pos >= SCR && pos < SCR + SCR_LEN) {
        sf_st8(pre, pos + 2u, (u8)(sf_rng() % 4u == 0 ? 0 : sf_rng()));
    }
}

static u32 sweep(u32 n, int fl) {
    static const u32 STATES[] = {0, 1, 2, 3, 0xFF, 0x80, 4};
    u32 i, bad = 0;

    for (i = 0; i < n; i++) {
        u32 r = sf_rng();
        u32 st = (r & 7u) == 0 ? (sf_rng() & 0xFFu) : (r & 8u) ? (r >> 4) % 3u : STATES[(r >> 4) % 7u];
        u32 slot = (r >> 24) % 5u;
        SfImg pre;

        sf_reset(&pre);
        add_windows(&pre);
        random_case(&pre, slot, st);
        if (fl == 0) {
            if (st == 0) {
                c_s0++;
            } else if (st == 1) {
                /* done or not, from the image */
                u32 q = SF_REC + slot * SF_RECLEN;
                s32 y = (s16)sf_ld16(&pre, q + O_Y), q1 = (s16)(sf_ld16(&pre, q + O_Q + 2) - sf_ld8(&pre, q + O_STEP));

                if (y - (s32)sf_ld16(&pre, q + O_B6) >= y + q1) {
                    c_s1d++;
                } else {
                    c_s1n++;
                }
            } else if (st == 2) {
                u32 q = SF_REC + slot * SF_RECLEN, step = sf_ld8(&pre, q + O_STEP);
                s32 q1 = (s16)(sf_ld16(&pre, q + O_Q + 2) + step), q5 = (s16)(sf_ld16(&pre, q + O_Q + 10) - step);

                if (q5 < q1) {
                    c_s2c++;
                } else {
                    c_s2n++;
                }
            } else {
                c_other++;
            }
        }
        bad += (u32)run_case(&pre, slot, fl);
    }
    return bad;
}

void functest_Moji_sub_00_frame_unfold(void) {
    static u8 ram_save[PS1_RAM_SIZE], sp_save[PS1_SCRATCH_SIZE];
    u32 fl, bad;

    memcpy(ram_save, ps1ram, PS1_RAM_SIZE);
    memcpy(sp_save, g_scratch, PS1_SCRATCH_SIZE);
    memset(lit_detect, 0, sizeof(lit_detect));
    c_s0 = c_s1d = c_s1n = c_s2c = c_s2n = c_other = c_own = c_eq1 = c_eq2 = c_sp_ctl = c_wrap = 0;
    ncalls = 0;
    literal_rows();
    sf_snapshot();
    for (fl = 1; fl <= FLAW_MAX; fl++) {
        if (lit_detect[fl] == 0) {
            fprintf(stderr, "Moji_sub_00_frame_unfold: flawed model %u is not rejected by any literal row\n", fl);
            FT_CHECK(0);
        }
    }
    FT_CHECK(sweep(6000, 0) == 0);
    FT_CHECK(ncalls >= 6000);
    FT_CHECK(c_sp_ctl > 90 + 24);
    if (getenv("FT_COUNTS") != NULL) {
        fprintf(stderr, "Moji_sub_00_frame_unfold: s0 %u s1d %u s1n %u s2c %u s2n %u other %u own %u eq1 %u eq2 %u wrap %u\n", c_s0, c_s1d, c_s1n, c_s2c, c_s2n, c_other,
                c_own, c_eq1, c_eq2, c_wrap);
    }
    FT_CHECK(c_s0 > 1000 && c_s1d > 500 && c_s1n > 500 && c_s2c > 300 && c_s2n > 300 && c_other > 1500 && c_own > 500 && c_eq1 > 150 && c_eq2 > 200 && c_wrap > 250);
    for (fl = 1; fl <= FLAW_MAX; fl++) {
        sf_quiet = 1;
        bad = sweep(600, (int)fl);
        sf_quiet = 0;
        if (bad == 0) {
            fprintf(stderr, "Moji_sub_00_frame_unfold: flaw %u not detected by the sweep\n", fl);
        }
        FT_CHECK(bad > 0);
    }
    memcpy(ps1ram, ram_save, PS1_RAM_SIZE);
    memcpy(g_scratch, sp_save, PS1_SCRATCH_SIZE);
}
