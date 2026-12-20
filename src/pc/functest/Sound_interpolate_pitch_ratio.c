/* Equivalence test of the FUNCTIONAL `Sound_interpolate_pitch_ratio` (src/main/game_80017618.c): linear interpolation between Sound_pitch_step_ratio(arg0) and
 * Sound_pitch_step_ratio(arg0 + 1), `arg1` out of 128 (Sound_pitch_step_ratio is C in both builds: the pitch ratio 2^(n/12) with 12 fractional bits, from two 12-entry tables of 16.16 factors).
 * The expectation comes from the original asm of both functions, read instruction by instruction (Sound_interpolate_pitch_ratio.s, Sound_pitch_step_ratio.s):
 *
 *   Sound_pitch_step_ratio(n): the start value is 0x1000. A negative n takes the negative branch (a signed branch on the sign): n is negated, otherwise it is
 *     used as is. q = n / 12 and r = n - 12 q come from the multiply-high by 0x2AAAAAAB (corrected by the sign of n, which is not negative here);
 *     the table word is Sound_pitch_up_ratios[r] (non-negative n) or Sound_pitch_down_ratios[r] (negated n), loaded at a word stride of 4. The start value is shifted left by
 *     q (variable shift, low 5 bits of q) for n >= 0 and shifted right arithmetically by q for n < 0, multiplied by the table word (low 32 bits of the
 *     product) and shifted right arithmetically by 16.
 *   Sound_interpolate_pitch_ratio(n, w): a = f(n), b = f(n + 1); the difference b - a is multiplied by w (low 32 bits); a negative product gets 0x7F added before an
 *     arithmetic shift right by 7 (a division by 128 that rounds toward zero), a non-negative one is shifted as is; the result is a plus that, 32-bit.
 *
 * Two independent expectations per call: (1) by construction, with tables of the form 0x10000 + 16 * offset, so that f(n) is a formula in the
 * offsets: f(n) = (0x1000 << q) + offset * 2^q for n >= 0 and f(n) = (0x1000 >> q) + floor(offset / 2^q) for n < 0 (exact while no 32-bit wrap:
 * q <= 2 up, q <= 12 down), and the interpolation is a + (the 64-bit product of the difference and w divided by 128 toward zero, written as
 * sign and magnitude); (2) `asm_model()`, the asm's steps on 32-bit registers, for random tables, wraps included. The shift amounts stay below
 * 32 in the C (a shift by more is undefined there: positive n up to 227, negative down to -383). Neither calls the C. Synthetic tables in `ps1ram`
 * at the two symbols' offsets. */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

s32 Sound_interpolate_pitch_ratio(s32 semitones, s32 fraction);

#define UP_OFF 0x00082C70u /* Sound_pitch_up_ratios: 12 words, the ratios going up */
#define DN_OFF 0x00082CA0u /* Sound_pitch_down_ratios: 12 words, the ratios going down */

static u32 rng_state = 0x1A6DCu;
static u32 rng(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}

static u32 up[12], dn[12];

static void load_tables(void) {
    memcpy(ps1ram + UP_OFF, up, sizeof(up));
    memcpy(ps1ram + DN_OFF, dn, sizeof(dn));
}

/* Sound_pitch_step_ratio on 32-bit registers (the multiply-high division as the asm does it) */
static s32 asm_63c(s32 a0) {
    u32 a1 = 0x1000;
    s32 neg = a0 < 0;
    s32 v0, v1, a2;
    u32 mul;

    if (neg)
        a0 = (s32)(0u - (u32)a0);
    a2 = (s32)(((int64_t)a0 * (int64_t)0x2AAAAAAB) >> 32); /* mfhi */
    v0 = a0 >> 31;                                 /* the sign of the (already non-negative) value */
    v1 = (a2 >> 1) - v0;                           /* q */
    v0 = (s32)((((u32)v1 << 1) + (u32)v1) << 2);   /* 12 q */
    v0 = a0 - v0;                                  /* r */
    mul = neg ? dn[v0] : up[v0];
    if (neg)
        a1 = (u32)((s32)a1 >> (v1 & 31));
    else
        a1 = a1 << (v1 & 31);
    return (s32)((u32)a1 * mul) >> 16;
}

static s32 asm_6dc(s32 n, s32 w) {
    s32 s2 = asm_63c(n);
    s32 v0 = asm_63c(n + 1);
    u32 prod = ((u32)v0 - (u32)s2) * (u32)w;
    s32 p = (s32)prod;

    if (p < 0)
        p += 0x7F;
    return (s32)((u32)s2 + (u32)(p >> 7));
}

/* by construction, tables of the form 0x10000 + 16 * offset (offset in off_up / off_dn) */
static s32 off_up[12], off_dn[12];

static s32 floor_div_pow2(s32 v, unsigned q) {
    s32 d = 1 << q;
    s32 r = v / d;
    return (v % d < 0) ? r - 1 : r;
}

static s32 ref_f(s32 n) {
    if (n >= 0) {
        unsigned q = (unsigned)(n / 12);
        return (0x1000 << q) + off_up[n % 12] * (1 << q);
    } else {
        s32 m = -n;
        unsigned q = (unsigned)(m / 12);
        return (0x1000 >> q) + floor_div_pow2(off_dn[m % 12], q);
    }
}

static s32 ref_interp(s32 n, s32 w) {
    s32 a = ref_f(n), b = ref_f(n + 1);
    int64_t p = (int64_t)(b - a) * (int64_t)w;
    int64_t mag = p < 0 ? -p : p;
    int64_t q = mag / 128; /* the magnitude's division: toward zero */

    return (s32)(a + (p < 0 ? -q : q));
}

static void load_construct(u32 seed) {
    unsigned i;
    u32 st = seed * 2654435761u + 1;
    for (i = 0; i < 12; i++) {
        st = st * 1664525u + 1013904223u;
        off_up[i] = (s32)((st >> 16) % 0x1E01) - 0xF00; /* -0xF00..+0xF00: the ratio a little below or above 1.0, no 32-bit wrap up to q = 2 */
        st = st * 1664525u + 1013904223u;
        off_dn[i] = (s32)((st >> 16) % 0x1E01) - 0xF00;
        up[i] = 0x10000u + 16u * (u32)off_up[i];
        dn[i] = 0x10000u + 16u * (u32)off_dn[i];
    }
    load_tables();
}

static void check_pair(s32 n, s32 w, int construct) {
    s32 got = Sound_interpolate_pitch_ratio(n, w);
    s32 want = asm_6dc(n, w);

    if (got != want)
        fprintf(stderr, "Sound_interpolate_pitch_ratio(%d, %d): got %d, the asm model gives %d\n", n, w, got, want);
    FT_CHECK(got == want);
    if (construct) {
        s32 c = ref_interp(n, w);
        if (got != c)
            fprintf(stderr, "Sound_interpolate_pitch_ratio(%d, %d): got %d, by construction %d\n", n, w, got, c);
        FT_CHECK(got == c);
    }
}

void functest_Sound_interpolate_pitch_ratio(void) {
    static const s32 WS[] = {0, 1, -1, 2, 63, 64, 65, 127, 128, 129, -127, -128, -129, -64, 255, 256, 1000, -1000, 0x7FFFFFFF, (s32)(1u << 31), -0x10000};
    unsigned i, k, t;
    s32 n;

    /* hand-derived rounding: tables with f(0) = 0x1000 and f(1) = 0x1000 + 1 (offset 0 and 1), so a = 0x1000 and b - a = 1 */
    for (i = 0; i < 12; i++) {
        up[i] = 0x10000u;
        dn[i] = 0x10000u;
    }
    up[1] = 0x10010u; /* f(1) = 0x1001 */
    load_tables();
    FT_CHECK(Sound_interpolate_pitch_ratio(0, 128) == 0x1001);  /* the whole step */
    FT_CHECK(Sound_interpolate_pitch_ratio(0, 127) == 0x1000);  /* 127 / 128 rounds down */
    FT_CHECK(Sound_interpolate_pitch_ratio(0, 0) == 0x1000);
    FT_CHECK(Sound_interpolate_pitch_ratio(0, 256) == 0x1002);  /* beyond the step: extrapolates */
    FT_CHECK(Sound_interpolate_pitch_ratio(0, -1) == 0x1000);   /* -1 / 128 rounds toward zero (0), not down (-1) */
    FT_CHECK(Sound_interpolate_pitch_ratio(0, -127) == 0x1000); /* still 0 */
    FT_CHECK(Sound_interpolate_pitch_ratio(0, -128) == 0x0FFF);
    FT_CHECK(Sound_interpolate_pitch_ratio(0, -129) == 0x0FFF); /* -129 / 128 = -1 */
    FT_CHECK(Sound_interpolate_pitch_ratio(0, -256) == 0x0FFE);
    /* n = 1 against n + 1 = 2: f(1) = 0x1001, f(2) = 0x1000, difference -1: the rounding of a negative difference times w */
    FT_CHECK(Sound_interpolate_pitch_ratio(1, 1) == 0x1001);    /* -1 / 128 -> 0 */
    FT_CHECK(Sound_interpolate_pitch_ratio(1, 128) == 0x1000);  /* -1 */
    FT_CHECK(Sound_interpolate_pitch_ratio(1, -128) == 0x1002); /* +1 */
    /* across the sign: n = -1 uses the down table at index 1 (0x10000: f = 0x1000) and n + 1 = 0 the up table at index 0 */
    FT_CHECK(Sound_interpolate_pitch_ratio(-1, 128) == 0x1000);

    /* by construction, tables of offsets: every n from -155 to 35 against edge weights */
    for (t = 0; t < 8; t++) {
        load_construct(t + 1);
        for (n = -155; n <= 34; n++) /* n + 1 <= 35: q <= 2 up; -n <= 155: q <= 12 down */
            for (i = 0; i < sizeof(WS) / sizeof(WS[0]); i++)
                if (WS[i] > -0x10000 && WS[i] < 0x10000) /* the by-construction product stays in 64 bits; the wide ones are for the model below */
                    check_pair(n, WS[i], 1);
    }
    /* the model alone, wide weights (the product wraps in 32 bits in both) */
    for (t = 0; t < 4; t++) {
        load_construct(100 + t);
        for (n = -155; n <= 34; n++)
            for (i = 0; i < sizeof(WS) / sizeof(WS[0]); i++)
                check_pair(n, WS[i], 0);
    }

    /* random tables (any 32-bit words), the whole range of n the C may take: shifts stay below 32 */
    for (k = 0; k < 40; k++) {
        for (i = 0; i < 12; i++) {
            up[i] = rng();
            dn[i] = rng();
        }
        load_tables();
        for (i = 0; i < 400; i++) {
            s32 nn = (s32)(rng() % (227 + 383 + 1)) - 383; /* -383 .. 227 */
            s32 w = (i % 4 == 0) ? WS[rng() % (sizeof(WS) / sizeof(WS[0]))] : (s32)rng();
            check_pair(nn, w, 0);
        }
        /* the ends of the range */
        check_pair(-383, 77, 0);
        check_pair(226, 77, 0);
        check_pair(-1, -77, 0);
        check_pair(0, 77, 0);
    }
}
