/* DATA-OK: test fixtures, not game data. The hex literals are RAM offsets of the fixture, record offsets and values derived by hand from the asm. */
/* Equivalence test of the FUNCTIONAL `Stg_near_mode2_pick(rec)` of the st0a overlay (src/ovl/st0a/text_80103168.c; the C symbol of the PC build is st0a__Stg_near_mode2_pick): a stage record's random
 * behaviour picker. The asm, in its order, on the record r (r+N = the byte offset N), S = the 16 bytes St0a_near_mode2_action_choices, R = the rows St0a_near_mode2_delays (3 rows of 16 bytes):
 *   - sel := S[rand() & 0xF] (one lbu); the three callees below are C in the same overlay file and run for real in the test (they have no side effects):
 *   - sel == 0: r[0xA] += (halfword r+0x35E == 0) ? 1 : 2; if (r[0xD] & 8) { halfword r+0x44 := Stg_near_move_speed(r, 2), r[0xAC] := 2 }
 *               else { halfword r+0x44 := Stg_near_move_speed(r, 1), r[0xAC] := Stg_near_walk_anim(r[2]) }; row 0;
 *   - sel == 1: r[0xAC] := Stg_near_stand_anim(r[2]); r[0xA] += 3; row 1;
 *   - sel == 2: r[0xAC] := Stg_near_walk_anim(r[2]); halfword r+0x364 := (halfword r+0x56 + 0x800) & 0xFFF; r[0xA] += 4; row 2;
 *   - any other sel: nothing, row 0;
 *   - last: halfword r+0x350 := the byte row[rand() & 0xF] (lbu, so never negative).
 * `model()` replays that on a copy of the record (the first SZ_WIN bytes) and the three callees' own rules (their asm, read by hand: 107330 gives 0x40 / 0x140 / 0x180 by r[2] when its second
 * argument is not 1, else the byte St0a_near_walk_speeds[r[2]]; 801072F0 gives 0 for r[2] in {0x39, 0x4C, 0x4D} else 1; 801072E0 gives r[2] == 0x11). rand() is a scripted queue of two draws (the generic
 * hook, FTG_RAND; sequenced: the selector draw is the first). The C runs on the same start snapshot. The whole RAM image must come out equal to the model's (the record changed as the asm does,
 * everything else untouched), and exactly two draws are consumed. Model-only controls: each flawed copy of the model must differ from the asm model on at least three cases (see FLAW below). */
#include "functest.h"
#include "wraps.h"

#include "common.h"
#include "memmap.h"
#include "ovl/stgrec.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void st0a__Stg_near_mode2_pick(StgRec *rec);

#define REC 0x001F0000u
#define SZ_WIN 0x400u
#define SELT 0x00116028u /* St0a_near_mode2_action_choices: 16 selector bytes, then St0a_near_mode2_delays: 3 rows of 16 bytes (contiguous) */
#define SELSZ 0x40u
#define BTAB 0x00115E74u /* St0a_near_walk_speeds: 256 bytes, indexed by r[2] */
#define NFLAW 26

typedef struct {
    u8 junk;
    u8 sel[16], row[3][16], btab[256];
    u8 st, f02, f0D;
    u16 f35E, f56;
    u32 r1, r2; /* the two rand() draws */
} Case;

static u32 qv[2];
static int qn, qi, rand_bad;

static long long gen(int kind, long long a, long long b, long long c) {
    (void)a;
    (void)b;
    (void)c;
    if (kind != FTG_RAND || qi >= qn) {
        rand_bad++;
        return 0;
    }
    return (long long)(s32)qv[qi++];
}

static u32 rdu16(const u8 *p) {
    u16 v;
    memcpy(&v, p, 2);
    return v;
}

static void wr16(u8 *p, u32 v) {
    u16 h = (u16)v;
    memcpy(p, &h, 2);
}

static void write_fixture(u8 *img, const Case *c) {
    memcpy(img + SELT, c->sel, 16);
    memcpy(img + SELT + 16, c->row, 48);
    memcpy(img + BTAB, c->btab, 256);
}

static void load(u8 *w, const Case *c) {
    memset(w, c->junk, SZ_WIN);
    w[0xA] = c->st;          /* PS1-layout */
    w[2] = c->f02;           /* PS1-layout */
    w[0xD] = c->f0D;         /* PS1-layout */
    wr16(w + 0x35E, c->f35E); /* PS1-layout */
    wr16(w + 0x56, c->f56);  /* PS1-layout */
}

/* the callees' rules (their asm, read by hand) */
static u32 callee_h(const u8 *btab, u32 f02, u32 arg, int flaw) {
    if ((arg & 0xFF) != 1) {
        return f02 == 0x2A ? 0x40u : f02 == 5 ? 0x140u : 0x180u;
    }
    return btab[flaw == 21 ? (f02 + 1) & 0xFF : f02];
}

static u32 callee_f0(u32 f02) {
    return (f02 == 0x39 || f02 == 0x4C || f02 == 0x4D) ? 0u : 1u;
}

/* The asm on the window `w`; flaw 0 is the asm, 1..NFLAW are the flawed controls:
 *  1 case 0 adds 2 when f35E == 0   2 case 0 adds 1 when f35E != 0   3 case 1 adds 2   4 case 2 adds 3   5 the bit test is 4 for 8   6 the bit-8 path calls Stg_near_move_speed with 1
 *  7 the bit-8 path sets 1   8 the other path leaves r[0xAC] alone   9 case 1 tests 0x12   10 case 2 adds 0x400   11 case 2 masks 0x7FF   12 case 2 takes row 1   13 case 1 takes row 2
 *  14 case 0 takes row 1   15 an unlisted sel takes row 1   16 the two draws swapped   17 the row index masked with 7   18 the byte stored sign-extended   19 the result stored at +0x352
 *  20 the selector index masked with 7   21 the table indexed by r[2] + 1   22 case 0 also sets +0x364   23 f35E read as a byte   24 the callees take r[0xD] for r[2]
 *  25 case 1 leaves the state alone   26 the state byte stored through a halfword (carry into r[0xB]) */
static void model(u8 *w, const u8 *img, int flaw, const u32 *q) {
    const u8 *S = img + SELT, *btab = img + BTAB;
    u32 d1 = flaw == 16 ? q[1] : q[0], d2 = flaw == 16 ? q[0] : q[1];
    u32 sel = S[d1 & (flaw == 20 ? 7u : 0xFu)];
    u32 row = 0;
    u32 f02 = flaw == 24 ? w[0xD] : w[2], i; /* PS1-layout */
    u8 st0 = w[0xA]; /* PS1-layout */

    if (sel == 0) {
        u32 z = flaw == 23 ? (w[0x35E] == 0) : (rdu16(w + 0x35E) == 0); /* PS1-layout */
        u32 inc = flaw == 1 ? (z ? 2u : 2u) : flaw == 2 ? (z ? 1u : 1u) : (z ? 1u : 2u);

        w[0xA] = (u8)(w[0xA] + inc); /* PS1-layout */
        if (w[0xD] & (flaw == 5 ? 4 : 8)) { /* PS1-layout */
            wr16(w + 0x44, callee_h(btab, f02, flaw == 6 ? 1 : 2, flaw)); /* PS1-layout */
            w[0xAC] = flaw == 7 ? 1 : 2; /* PS1-layout */
        } else {
            wr16(w + 0x44, callee_h(btab, f02, 1, flaw)); /* PS1-layout */
            if (flaw != 8) {
                w[0xAC] = (u8)callee_f0(f02); /* PS1-layout */
            }
        }
        if (flaw == 22) {
            wr16(w + 0x364 /* PS1-layout */, (rdu16(w + 0x56 /* PS1-layout */) + 0x800) & 0xFFF); /* PS1-layout */
        }
        row = flaw == 14 ? 1 : 0;
    } else if (sel == 1) {
        w[0xAC] = (u8)(f02 == (flaw == 9 ? 0x12u : 0x11u)); /* PS1-layout */
        if (flaw != 25) {
            w[0xA] = (u8)(w[0xA] + (flaw == 3 ? 2 : 3)); /* PS1-layout */
        }
        row = flaw == 13 ? 2 : 1;
    } else if (sel == 2) {
        w[0xAC] = (u8)callee_f0(f02); /* PS1-layout */
        wr16(w + 0x364 /* PS1-layout */, (rdu16(w + 0x56 /* PS1-layout */) + (flaw == 10 ? 0x400u : 0x800u)) & (flaw == 11 ? 0x7FFu : 0xFFFu)); /* PS1-layout */
        w[0xA] = (u8)(w[0xA] + (flaw == 4 ? 3 : 4)); /* PS1-layout */
        row = flaw == 12 ? 1 : 2;
    } else {
        row = flaw == 15 ? 1 : 0;
    }
    i = img[SELT + 16 + row * 16 + (d2 & (flaw == 17 ? 7u : 0xFu))];
    if (flaw == 18) {
        i = (u32)(s32)(s8)i;
    }
    wr16(w + (flaw == 19 ? 0x352 : 0x350), i);
    if (flaw == 26 && w[0xA] < st0) { /* PS1-layout */
        w[0xB]++; /* a carry out of r[0xA] into r[0xB] */ /* PS1-layout */
    }
}

static u32 rnd(u32 *s) {
    *s = *s * 1664525u + 1013904223u;
    return *s >> 8;
}

void functest_st0a_Stg_near_mode2_pick(void) {
    u8 *saved = malloc(PS1_RAM_SIZE);
    u8 *exp = malloc(SZ_WIN), *tmp = malloc(SZ_WIN);
    Case *cs = malloc(sizeof(Case));
    u32 s = 0x1056F0u;
    int diff[NFLAW + 1] = {0};
    int c, f, ok = saved && exp && tmp && cs;

    FT_CHECK(ok);
    if (!ok) {
        goto out;
    }
    memcpy(saved, ps1ram, PS1_RAM_SIZE);
    for (c = 0; c < 500; c++) {
        static const u8 SPEC[] = {0x2A, 5, 0x39, 0x4C, 0x4D, 0x11, 0x12, 0x80};
        int i;
        u32 k, ra, rb;

        memset(cs, 0, sizeof(*cs));
        cs->junk = (u8)rnd(&s);
        for (i = 0; i < 16; i++) {
            cs->sel[i] = (u8)(rnd(&s) % 5u);
        }
        for (i = 0; i < 48; i++) {
            cs->row[i / 16][i % 16] = (u8)rnd(&s);
        }
        for (i = 0; i < 256; i++) {
            cs->btab[i] = (u8)rnd(&s);
        }
        cs->st = rnd(&s) % 3u == 0 ? (u8)(0xFC + rnd(&s) % 4u) : (u8)rnd(&s);
        k = rnd(&s) % 3u;
        cs->f02 = k == 0 ? SPEC[rnd(&s) % 8u] : (u8)rnd(&s);
        cs->f0D = (u8)rnd(&s);
        k = rnd(&s) % 6u;
        cs->f35E = k < 2 ? 0 : k == 2 ? (u16)(0x100u * (1 + rnd(&s) % 255u)) : (u16)rnd(&s);
        cs->f56 = (u16)rnd(&s);
        /* one draw per statement: the evaluation order of two calls in one expression is unspecified */
        ra = rnd(&s);
        rb = rnd(&s);
        cs->r1 = ra * 7u + (rb << 12);
        ra = rnd(&s);
        rb = rnd(&s);
        cs->r2 = ra * 11u + (rb << 12);

        qv[0] = cs->r1;
        qv[1] = cs->r2;
        write_fixture(ps1ram, cs);
        load(exp, cs);
        model(exp, ps1ram, 0, qv);
        for (f = 1; f <= NFLAW; f++) {
            load(tmp, cs);
            model(tmp, ps1ram, f, qv);
            if (memcmp(tmp, exp, SZ_WIN) != 0) {
                diff[f]++;
            }
        }

        load(ps1ram + REC, cs);
        qn = 2;
        qi = 0;
        rand_bad = 0;
        ft_gen_hook = gen;
        st0a__Stg_near_mode2_pick((StgRec *)(ps1ram + REC));
        ft_gen_hook = NULL;
        FT_CHECK(qi == 2 && rand_bad == 0);
        FT_CHECK(memcmp(ps1ram + REC, exp, SZ_WIN) == 0);
        memcpy(ps1ram + REC, saved + REC, SZ_WIN);
        memcpy(ps1ram + SELT, saved + SELT, SELSZ);
        memcpy(ps1ram + BTAB, saved + BTAB, 256);
        FT_CHECK(memcmp(ps1ram, saved, PS1_RAM_SIZE) == 0);
    }
    for (f = 1; f <= NFLAW; f++) {
        FT_CHECK(diff[f] >= 3);
    }
    memcpy(ps1ram, saved, PS1_RAM_SIZE);
out:
    free(saved);
    free(exp);
    free(tmp);
    free(cs);
}
