/* Equivalence test of `Camera_yaw_limit` (src/main/game_80037534.c, MATCHING since m7-swfix17): the camera's yaw limiter. It takes a target yaw `arg0`, the camera's
 * own yaw word Camera_yaw, a margin `arg1` and the largest step `arg2` and returns the angle to use. Stage rung of `build/pc/fncov/default.json`.
 * The expectation comes from the original asm, read instruction by instruction (Camera_yaw_limit.s of the matching build's split):
 *
 *   - the camera word is loaded whole; both it and arg0 are masked with 0xFFF (a = arg0 & 0xFFF, c = camera & 0xFFF); arg1 and arg2 are whole signed
 *     32-bit registers and every compare below is signed;
 *   - a < c: down = c - a, up = a - (c - 0x1000); if up < down (a is ahead of c across the wrap): when arg2 < up the result is a - arg2; otherwise
 *     v = c + arg1 and the flag is (a + 0x1000) < v. If up >= down: when arg2 < down the result is a + arg2; otherwise v = c - arg1 and the flag is
 *     v < a. With the flag set the result is a, else v;
 *   - a >= c: down = a - c, t1 = a - 0x1000, up = c - t1; if up < down (a is behind c across the wrap): when arg2 < up the result is a + arg2;
 *     otherwise v = c - arg1 and the flag is v < t1 (flag set: a, else v). If up >= down: when arg2 < down the result is a - arg2; otherwise the
 *     result is a, unless c + arg1 <= a, when it is c + arg1 (a signed compare "a < c + arg1" keeps a);
 *   - so a tie (down == up, 0x800 apart) takes the "up >= down" branches, and no result is normalised to 0..0xFFF: the arithmetic is on raw
 *     integers, so the wrap cases return values outside that range (and a negative arg2 moves a away).
 *
 * Two independent expectations per call: (1) by construction, in terms of what the function is for: s = a's signed offset from c on the circle of
 * 0x1000 (in -0x7FF..0x800: a tie is +0x800 for a >= c and -0x800 for a < c), t = |s|; the result is "a stepped toward c by arg2" (a - sgn(s) * arg2)
 * when arg2 < t, else "a unless it is within the margin of c on the far side" (a when t < arg1, else the margin point c + sgn(s) * arg1, kept in
 * the representation of the branch it was reached in, which is the raw c +- arg1); (2) `asm_model()`, the asm's branches on 32-bit registers.
 * Neither calls the C. Every pair (a, c) of a grid that contains the edges and a prime-stride sweep, and for each, arg1 and arg2 at t - 1, t, t + 1,
 * 0, +-1 and larger values, with the unmasked bits of arg0 and the camera word random. An argument of 2^30 or more in magnitude can make a sum
 * leave 32 bits, where the "by construction" value is not the register's: there the asm model (32-bit wrap, like the PC build's -fwrapv) is the
 * only expectation. */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdio.h>
#include <string.h>

#define SIGN_BIT (1u << 31) /* a 32-bit value, not an address */

s32 Camera_yaw_limit(s32 yaw, s32 margin, s32 step);

#define YAW_OFF 0x000A3968u /* Camera_yaw: the camera yaw word */

static u32 rng_state = 0x3A154u;
static u32 rng(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}

static void set_yaw(u32 v) {
    memcpy(ps1ram + YAW_OFF, &v, 4);
}

/* the asm, register for register (a0 a, a3 c, a1 arg1, a2 arg2) */
static s32 asm_model(s32 arg0, u32 word, s32 a1, s32 a2) {
    s32 a0 = arg0 & 0xFFF, a3 = (s32)(word & 0xFFF);
    s32 t0, t1, v0, v1;

    if (a0 < a3) {
        t0 = a3 - a0;
        v1 = a0 - (a3 - 0x1000);
        if (v1 < t0) {
            if (a2 < v1)
                return a0 - a2;
            v0 = a3 + a1;
            v1 = (a0 + 0x1000) < v0;
        } else {
            if (a2 < t0)
                return a0 + a2;
            v0 = a3 - a1;
            v1 = v0 < a0;
        }
        return v1 ? a0 : v0;
    }
    t0 = a0 - a3;
    t1 = a0 - 0x1000;
    v1 = a3 - t1;
    if (v1 < t0) {
        if (a2 < v1)
            return a0 + a2;
        v0 = a3 - a1;
        v1 = v0 < t1;
        return v1 ? a0 : v0;
    }
    if (a2 < t0)
        return a0 - a2;
    v0 = a0;
    a1 = a3 + a1;
    if (v0 < a1)
        return v0;
    return a1;
}

/* by construction, from what the limiter is for */
static s32 by_construction(s32 arg0, u32 word, s32 arg1, s32 arg2) {
    s32 a = arg0 & 0xFFF, c = (s32)(word & 0xFFF);
    s32 d = a - c; /* a's plain offset from c */
    s32 s, t, sgn;

    if (d >= 0)
        s = d <= 0x800 ? d : d - 0x1000;
    else
        s = -d <= 0x800 ? d : d + 0x1000;
    sgn = s >= 0 ? 1 : -1;
    t = s >= 0 ? s : -s;
    if (arg2 < t)
        return a - sgn * arg2; /* a step toward c */
    if (t < arg1)
        return a; /* the margin point lies beyond a: a is kept */
    return c + sgn * arg1; /* the margin point on a's side of c */
}

#define BIG 0x40000000 /* |argument| of 2^30 and more: the exact "by construction" sum may leave 32 bits */

static int small(s32 v) {
    return v > -BIG && v < BIG;
}

static int check(s32 arg0, u32 word, s32 arg1, s32 arg2) {
    s32 want = asm_model(arg0, word, arg1, arg2);

    set_yaw(word);
    /* where no sum can leave 32 bits the construction must agree with the asm's registers; outside, the asm's wrapped sums (like the PC build's
     * -fwrapv) are the expectation */
    if (small(arg1) && small(arg2) && by_construction(arg0, word, arg1, arg2) != want)
        return 0;
    return Camera_yaw_limit(arg0, arg1, arg2) == want;
}

static void pin(s32 arg0, u32 word, s32 arg1, s32 arg2, s32 want) {
    set_yaw(word);
    FT_CHECK(Camera_yaw_limit(arg0, arg1, arg2) == want);
    FT_CHECK(asm_model(arg0, word, arg1, arg2) == want);
    FT_CHECK(by_construction(arg0, word, arg1, arg2) == want);
}

/* every argument pair around the thresholds of one (a, c) pair; returns 0 on the first wrong one (and says which) */
static int pair(u32 a, u32 c) {
    s32 d = (s32)a - (s32)c;
    s32 t = d < 0 ? -d : d;
    s32 base;
    int i, j;
    s32 args[15];

    t = t > 0x800 ? 0x1000 - t : t;
    base = t;
    args[0] = base - 1;
    args[1] = base;
    args[2] = base + 1;
    args[3] = 0;
    args[4] = 1;
    args[5] = -1;
    args[6] = 0x18;
    args[7] = 0x200;
    args[8] = 0x800;
    args[9] = 0x1000;
    args[10] = -0x1000;
    args[11] = 0x3FFFFFFF;
    args[12] = 0x7FFFFFFF;
    args[13] = (s32)SIGN_BIT;
    args[14] = -0x40000000;
    for (i = 0; i < 15; i++)
        for (j = 0; j < 15; j++) {
            s32 arg0 = (s32)(a | (rng() << 12));
            u32 word = c | (rng() << 12);

            if (!check(arg0, word, args[i], args[j])) {
                fprintf(stderr, "Camera_yaw_limit: a 0x%03X c 0x%03X arg1 %d arg2 %d: got %d, want %d\n", a, c, args[i], args[j],
                        Camera_yaw_limit(arg0, args[i], args[j]), asm_model(arg0, word, args[i], args[j]));
                return 0;
            }
        }
    return 1;
}

void functest_Camera_yaw_limit(void) {
    static const u32 EDGE[] = {0, 1, 2, 0x7FE, 0x7FF, 0x800, 0x801, 0x802, 0xFFD, 0xFFE, 0xFFF, 0x400, 0xC00, 0x100, 0xF00, 0x555, 0xAAA};
    enum { NEDGE = sizeof(EDGE) / sizeof(EDGE[0]) };
    u32 i, j, a, c;

    /* hand-derived pins (a, camera, arg1 margin, arg2 step -> result), one per branch of the listing */
    pin(0x100, 0x200, 0x10, 0x40, 0x140);  /* a < c, down 0x100 <= up 0xF00: arg2 < down: a + arg2 */
    pin(0x100, 0x200, 0x10, 0x100, 0x1F0); /* the step reaches c (arg2 >= down): v = c - arg1 = 0x1F0, not < a: v */
    pin(0x1F8, 0x200, 0x10, 0x100, 0x1F8); /* down 8: v = 0x1F0 < a: a is inside the margin: a */
    pin(0xF00, 0x100, 0x10, 0x40, 0xF40);  /* a >= c, up 0x200 < down 0xE00 (across the wrap): arg2 < up: a + arg2 */
    pin(0x300, 0x100, 0x10, 0x40, 0x2C0);  /* a >= c, down 0x200 <= up: arg2 < down: a - arg2 */
    pin(0x300, 0x100, 0x10, 0x200, 0x110); /* the step reaches c: a = 0x300 is not below c + arg1 = 0x110: 0x110 */
    pin(0x105, 0x100, 0x10, 0x200, 0x105); /* ... and a = 0x105 is below c + arg1 = 0x110: a */
    pin(0x100, 0xF00, 0x10, 0x40, 0xC0);   /* a < c across the wrap (up 0x200 < down 0xE00): a - arg2 */
    pin(0x100, 0xF00, 0x10, 0x200, 0xF10); /* the step reaches c: v = c + arg1 = 0xF10, and a + 0x1000 = 0x1100 < v is false: v (raw, not wrapped) */
    pin(0x100, 0xF00, 0x300, 0x200, 0x100); /* v = 0x1200 and 0x1100 < 0x1200: the flag: a */
    pin(0xF00, 0x100, 0x10, 0x200, 0x0F0); /* a >= c across the wrap, the step reaches c: v = c - arg1 = 0xF0, t1 = -0x100: v < t1 no: v */
    pin(0xF00, 0x100, 0x300, 0x200, 0xF00); /* v = 0x100 - 0x300 = -0x200 < t1 = -0x100: the flag: a */
    pin(0x700, 0x700, 5, -3, 0x703);       /* a == c: arg2 -3 < down 0: a - arg2 = a + 3 */
    pin(0, 0x800, 1, 0, 0);                /* tie, a < c: the "up >= down" side; arg2 0 < down 0x800: a + arg2 */
    pin(0, 0x800, 1, 0x800, 0x7FF);        /* ... arg2 0x800 is not < down: v = c - 1 = 0x7FF, not < a: v */
    pin(0x800, 0, 1, 0, 0x800);            /* tie, a >= c: the down side: arg2 0 < 0x800: a - 0 */
    pin(0x800, 0, 1, 0x800, 1);            /* ... not < down: min(a, c + arg1) = 1 */

    /* every pair of the edge values, with the full set of argument values */
    for (i = 0; i < NEDGE; i++)
        for (j = 0; j < NEDGE; j++)
            FT_CHECK(pair(EDGE[i], EDGE[j]));

    /* a prime-stride sweep of both angles */
    for (a = 0; a < 0x1000; a += 61)
        for (c = 0; c < 0x1000; c += 67)
            FT_CHECK(pair(a, c));

    /* the whole circle of offsets from a few camera values: every a, with a margin of 0x18..0x80 and a step of 0x200 (chosen values; the callers' arguments were not audited) */
    for (c = 0; c < 0x1000; c += 0x155)
        for (a = 0; a < 0x1000; a++) {
            s32 arg1 = 0x18 + (s32)((a * 7) % 0x69);
            int ok = check((s32)a, c, arg1, 0x200) && check((s32)(a | 0xABC000), c | 0x12345000u, arg1, 0x200);

            if (!ok)
                fprintf(stderr, "Camera_yaw_limit: a 0x%03X c 0x%03X arg1 %d arg2 0x200 wrong\n", a, c, arg1);
            FT_CHECK(ok);
        }

    /* random arguments, large ones included (some of them over 2^30, judged by the asm model) */
    for (i = 0; i < 20000; i++) {
        s32 arg0 = (s32)rng();
        u32 word = rng();
        s32 arg1 = i % 5 == 0 ? (s32)rng() : (s32)(rng() % SIGN_BIT) % 0x40000000 * ((i & 1) ? 1 : -1);
        s32 arg2 = i % 7 == 0 ? (s32)rng() : (s32)(rng() % SIGN_BIT) % (i % 3 ? 0x1000 : 0x40000000) * ((i & 2) ? 1 : -1);

        FT_CHECK(check(arg0, word, arg1, arg2));
    }
}
