/* DATA-OK: synthetic record images and scripted callee effects, derived by hand from the asm; no game data. */
/* Equivalence test of st06's func_80111EE4 (text_8011146C.c, FUNCTIONAL): the record set-up. Modelled from the asm, in its order:
 * lbu/ori 2/sb +0; jal func_8002F9C4(rec, 0); sw 0x021A021A at +0x158, sw 0x21A at +0x15C, sh 0x4210 at +0x15E, sh 2 at +0x348,
 * sw 0 at +0x34C; the words +0x1C..+0x28 (read after the call) stored to D_8012BA50; 8 bytes +0x14..+0x1B copied to +0x354;
 * jal func_8002FFC4(rec + 0x354, D_8012BA50, lh +0x56, 0x100, 0, 0); then lbu +3 (reloaded after the call), sh 0x80 at +0x6E/+0xB0/
 * +0xB2, sw &D_80125384 at +0x78, sh 0 at +0x352/+0x54/+0x58, sw 0 at +0x44/+0x48, sw &D_80125390 at +0x10, sb (f03 != 0) at +9,
 * sb 1 at +8, sh 0 at +0xA; jal func_800322A8(rec, 0, 0); jal func_8011201C(rec). All four callees are recording doubles (order,
 * arguments, the record at each call; func_8002FFC4 through its own hook, which also copies D_8012BA50); func_8002F9C4 rewrites the
 * fields read after it (+0x14..+0x2B, +0x56, +3) and func_8002FFC4 rewrites +3 again, so a read hoisted above a call shows.
 * Cases: f03 zero and non-zero (and flipped by each call), angle signs, the 16-byte copy's ends. */
#include "ftcov.h"
#include "common.h"
#include "ovl/stgrec.h"

void st06__func_80111EE4(StgRec *);
#define REC 0x1a0000u
#define BA50 0x12BA50u /* D_8012BA50 (overlay data lives in ps1ram) */

enum { K_FFC4 = FTG_N };
static u8 e14[0x18], e03a, e03b;
static u16 e56;
static s32 ffc4_a, ffc4_b, ffc4_c;
static u8 ffc4_fix[16];

static long long effect(unsigned n, int kind, long long a, long long b, long long c) {
    u8 *r = ps1ram + REC;
    (void)a; (void)b; (void)c;
    if (n == 0 && kind == FTG_F9C4) {
        /* PS1-layout: the fields read after the call: +0x14..+0x2B, +0x56, +3 */
        memcpy(r + 0x14, e14, sizeof e14);
        ftc_put16(r, 0x56, e56);
        r[3] = e03a;
    } else if (n == 1 && kind == K_FFC4) {
        r[3] = e03b; /* PS1-layout: +3, read after the call */
    }
    return 0;
}

static void h_ffc4(s16 *pos, s32 *fix, s32 ang, s32 a, s32 b, s32 c) {
    ffc4_a = a;
    ffc4_b = b;
    ffc4_c = c;
    memcpy(ffc4_fix, ps1ram + BA50, sizeof ffc4_fix);
    ftc_hook(K_FFC4, (long long)(intptr_t)pos, (long long)(intptr_t)fix, ang);
}

void functest_st06_func_80111EE4(void) {
    static const u16 hv[] = {0, 1, 0x7fff, 0x8000, 0xffff, 0x1234};
    static const u8 f03s[] = {0, 1, 0x80, 0xff};
    u8 saved[FTC_SNAP], init[FTC_SNAP], at1[FTC_SNAP], at2[FTC_SNAP], ex[FTC_SNAP], bsave[16];
    u8 *r = ps1ram + REC;
    unsigned i, j, k, n = 0;
    memcpy(saved, r, sizeof saved);
    memcpy(bsave, ps1ram + BA50, sizeof bsave);
    ft_hook_func_8002FFC4 = h_ffc4;
    for (i = 0; i < 6; i++) for (j = 0; j < 4; j++) for (k = 0; k < 2; k++, n++) {
        for (unsigned q = 0; q < sizeof e14; q++) e14[q] = (u8)(0x31 * n + 7 * q + 1);
        e56 = hv[i];
        e03a = f03s[j];
        e03b = k ? f03s[(j + 1) & 3] : f03s[j ^ 1]; /* the value the asm reads: it differs in zero-ness from e03a in most cases */
        ftc_fill(ps1ram + BA50, 16, n + 9);
        ftc_fill(init, sizeof init, n);
        init[3] = (u8)~e03b; /* PS1-layout */
        memcpy(at1, init, sizeof at1);
        at1[0] |= 2;
        memcpy(at2, at1, sizeof at2); /* the record as func_8002F9C4 leaves it, then the stores before func_8002FFC4 */
        memcpy(at2 + 0x14, e14, sizeof e14);
        ftc_put16(at2, 0x56, e56);
        at2[3] = e03a;
        ftc_put32(at2, 0x158, 0x021A021Au);
        ftc_put32(at2, 0x15C, 0x21Au);
        ftc_put16(at2, 0x15E, 0x4210u);
        ftc_put16(at2, 0x348, 2);
        ftc_put32(at2, 0x34C, 0);
        memcpy(at2 + 0x354, e14, 8);
        memcpy(ex, at2, sizeof ex);
        ex[3] = e03b;
        ftc_put16(ex, 0x6E, 0x80);
        ftc_put16(ex, 0xB0, 0x80);
        ftc_put16(ex, 0xB2, 0x80);
        ftc_put32(ex, 0x78, PS1_A(ps1ram + 0x125384u)); /* &D_80125384 */
        ftc_put16(ex, 0x352, 0);
        ftc_put16(ex, 0x54, 0);
        ftc_put16(ex, 0x58, 0);
        ftc_put32(ex, 0x44, 0);
        ftc_put32(ex, 0x48, 0);
        ftc_put32(ex, 0x10, PS1_A(ps1ram + 0x125390u)); /* &D_80125390 */
        ex[9] = e03b != 0;
        ex[8] = 1;
        ftc_put16(ex, 0xA, 0);
        memcpy(r, init, sizeof init);
        ffc4_a = ffc4_b = ffc4_c = -1;
        ftc_begin(REC);
        ftc_effect = effect;
        st06__func_80111EE4((StgRec *)r);
        ftc_end();
        FT_CHECK(ftc_n == 4);
        FT_CHECK(ftc_is(0, FTG_F9C4, ftc_p(REC), 0, 0));
        FT_CHECK(ftc_is(1, K_FFC4, ftc_p(REC + 0x354), ftc_p(BA50), (s16)e56));
        FT_CHECK(ffc4_a == 0x100 && ffc4_b == 0 && ffc4_c == 0);
        FT_CHECK(memcmp(ffc4_fix, e14 + 8, 16) == 0);
        FT_CHECK(ftc_is(2, FTG_22A8, ftc_p(REC), 0, 0));
        FT_CHECK(ftc_is(3, FTG_ST06_201C, ftc_p(REC), 0, 0));
        FT_CHECK(memcmp(ftc_log[0].snap, at1, sizeof at1) == 0);
        FT_CHECK(memcmp(ftc_log[1].snap, at2, sizeof at2) == 0);
        FT_CHECK(memcmp(ftc_log[2].snap, ex, sizeof ex) == 0);
        FT_CHECK(memcmp(ftc_log[3].snap, ex, sizeof ex) == 0);
        FT_CHECK(memcmp(r, ex, sizeof ex) == 0);
    }
    ft_hook_func_8002FFC4 = NULL;
    memcpy(r, saved, sizeof saved);
    memcpy(ps1ram + BA50, bsave, sizeof bsave);
}
