/* Equivalence test of the FUNCTIONAL `func_80031EF0` (src/main/game_80031618.c, include/bearing.h): is the bearing from a to b (`func_80031198(a, b)`, 0..0xFFF) inside two
 * windows modulo 0x1000? The arguments are a, base1, w1, b, base2, w2 (the last two on the caller's stack). The expectation comes from the original asm,
 * read instruction by instruction (func_80031EF0.s of the matching build's split):
 *
 *   - t = func_80031198(a, b) (a1 = a3 = b); the result register v0 starts at 0;
 *   - the second distance is computed first: s0 = w2 + (t - (base2 - 0x800)), all in 32 bits, masked with 0xFFF only after the first test;
 *   - the first distance is v1 = (w1 + (t - base1)) & 0xFFF; the first limit is the halfword of w1 (sll 16, sra 15: (s16)w1 * 2, signed);
 *   - slt limit1 < v1: set -> the result stays 0 and nothing else is tested; clear -> result = !(limit2 < s0) with limit2 = (s16)w2 * 2 (signed).
 *
 * Two independent expectations per call: (1) by construction: both distances reduced modulo 4096 in 64-bit arithmetic, the limits the signed halfwords doubled,
 * "inside" as distance <= limit (a negative limit contains nothing); (2) `asm_model()` with the asm's registers. Both take the bearing t the call saw (not a second call).
 *
 * The callee func_80031198 is replaced for the whole test by a recording double (wraps.c, FUNCTEST_DOUBLES: it lives in the caller's translation unit, so `--wrap` cannot
 * reach the call; pc_functest links a -fno-inline, weakened copy with the production body kept as `__real_func_80031198`). The double checks, for every call under test:
 * exactly one call, the pointer arguments (a is the first, b the second, exactly the pointers handed to func_80031EF0), and the halfwords it reads (the x, y, z and fourth
 * halfwords of both records, which the test fills with distinct random values, equal the bytes placed in ps1ram). It either forwards to the production body (the cases
 * "real": the literal rows, the four-bearing sweep, half of the random calls, run over the real `catan` HLE) or returns a scripted bearing (the cases "scripted": any t in
 * 0..0xFFF, so that every distance is aimed exactly). The literal rows pin the real bearing by hand (table zero: dz > 0: 0x800; dz < 0: 0; dz == 0: 0xC00 for dx >= 0,
 * 0x400 below). The real callee reads its arctangent words (D_80092B64) from ps1ram, zero in the test: the literal rows run with the table left at zero (catan is 0 for every
 * input), the sweep and the random calls with the words written from the formula as Player_hit_react's test does; the words are restored afterwards.
 *
 * No write: all of PS1 RAM and the whole scratchpad are compared byte for byte before and after the call for the literal rows, every sweep call and one random call in 32; the
 * other calls compare the 0x108 bytes around the records only (a conditional stray store is reached by the rows and the sweeps, which take every branch). The check is shown
 * to see a stray store by seven controls, a byte flipped by the double during the call: the first and the last byte of RAM, a far byte (0x1F0000), the bytes just before
 * and after the compared window, the first and the last byte of the scratchpad. The cases: 16 literal rows (every branch, d == limit and d == limit + 1 of both windows, upper
 * garbage bits and the sign bit in w1 and w2, a wrapped base), a boundary sweep (both windows, four real bearings and seven scripted ones, w in a list, the other window made
 * to pass) and 40,000 seeded random calls (random positions and words, half of them with the bases aimed at a boundary, a quarter scripted). Flawed models (the first window tested with the second's limit, the 0x800
 * dropped, the limits unsigned, the halfword not taken, a and b swapped, the first window ignored, the second ignored, strict `<`) must each be rejected by the
 * sweep. */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"
#include "psyq/libgte.h"
#include "bearing.h"
#include "wraps.h"

#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

s32 __real_func_80031198(SVECTOR *a, SVECTOR *b);
extern s32 D_80092B64[12];

#define POS_A 0x000C0000u
#define POS_B 0x000C0100u
#define WIN 0x108u /* the bytes from POS_A that every call compares: both records and the gap between them */

static u32 rng_state = 0x31EF0u;
static u32 rng(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}

static void put_pos(u32 off, s32 x, s32 y, s32 z) {
    s16 v[4];
    v[0] = (s16)x;
    v[1] = (s16)y;
    v[2] = (s16)z;
    v[3] = (s16)rng();
    memcpy(ps1ram + off, v, 8);
}

#define PA ((SVECTOR *)(ps1ram + POS_A))
#define PB ((SVECTOR *)(ps1ram + POS_B))

enum { OK, FLAW_LIM2_FOR_1, FLAW_NO_0x800, FLAW_UNSIGNED, FLAW_NO_HALFWORD, FLAW_SWAP_AB, FLAW_IGNORE_1, FLAW_IGNORE_2, FLAW_STRICT, FLAWS };
static const char *const flaw_name[FLAWS] = {"", "first window tested with the second's limit", "0x800 dropped", "limits unsigned", "halfword not taken",
                                             "a and b swapped", "first window ignored", "second window ignored", "strict <"};

/* the recording double of func_80031198 (wraps.c: ft_hook_func_80031198) */
enum { CTL_NONE, CTL_RAM_FIRST, CTL_RAM_LAST, CTL_RAM_FAR, CTL_BEFORE_WINDOW, CTL_AFTER_WINDOW, CTL_SCR_FIRST, CTL_SCR_LAST, CTLS };
static const char *const ctl_name[CTLS] = {"", "first byte of RAM", "last byte of RAM", "far byte 0x1F0000", "byte before the window", "byte after the window",
                                           "first byte of the scratchpad", "last byte of the scratchpad"};

static struct {
    int calls;
    SVECTOR *a, *b;
    s16 av[4], bv[4];
    int scripted; /* 1: return `t`, 0: the production body */
    s32 t;
    int ctl; /* a stray store the double makes during the call, to show the no-write check sees it */
} rec;

static void flip(int ctl) {
    switch (ctl) {
    case CTL_RAM_FIRST: ps1ram[0] ^= 0x5A; break;
    case CTL_RAM_LAST: ps1ram[PS1_RAM_SIZE - 1] ^= 0x5A; break;
    case CTL_RAM_FAR: ps1ram[0x1F0000] ^= 0x5A; break;
    case CTL_BEFORE_WINDOW: ps1ram[POS_A - 1] ^= 0x5A; break;
    case CTL_AFTER_WINDOW: ps1ram[POS_A + WIN] ^= 0x5A; break;
    case CTL_SCR_FIRST: g_scratch[0] ^= 0x5A; break;
    case CTL_SCR_LAST: g_scratch[PS1_SCRATCH_SIZE - 1] ^= 0x5A; break;
    default: break;
    }
}

static s32 bearing_double(SVECTOR *a, SVECTOR *b) {
    rec.calls++;
    rec.a = a;
    rec.b = b;
    rec.av[0] = a->vx;
    rec.av[1] = a->vy;
    rec.av[2] = a->vz;
    rec.av[3] = a->pad;
    rec.bv[0] = b->vx;
    rec.bv[1] = b->vy;
    rec.bv[2] = b->vz;
    rec.bv[3] = b->pad;
    flip(rec.ctl);
    return rec.scripted ? rec.t : __real_func_80031198(a, b);
}

/* before/after images: the window always, all of RAM and the scratchpad when `full` */
static u8 ram_snap[PS1_RAM_SIZE], scr_snap[PS1_SCRATCH_SIZE], win_snap[WIN];
static int snap_full;

static void snapshot(int full) {
    snap_full = full;
    memcpy(win_snap, ps1ram + POS_A, WIN);
    if (full) {
        memcpy(ram_snap, ps1ram, PS1_RAM_SIZE);
        memcpy(scr_snap, g_scratch, PS1_SCRATCH_SIZE);
    }
}

/* 1 when anything the snapshot covers changed */
static int changed(void) {
    if (memcmp(win_snap, ps1ram + POS_A, WIN) != 0)
        return 1;
    return snap_full && (memcmp(ram_snap, ps1ram, PS1_RAM_SIZE) != 0 || memcmp(scr_snap, g_scratch, PS1_SCRATCH_SIZE) != 0);
}

/* the asm, with its registers (the flaws change one step); t is the bearing the call saw, tswap what the bearing of (b, a) is */
static s32 asm_model(int flaw, s32 t, s32 tswap, s32 base1, s32 w1, s32 base2, s32 w2) {
    s32 s0, s1, s3, v0, v1, lim2;

    v1 = flaw == FLAW_SWAP_AB ? tswap : t;
    v0 = 0;
    s3 = w2;
    s0 = base2 + (flaw == FLAW_NO_0x800 ? 0 : -0x800);
    s0 = v1 - s0;
    s0 = s3 + s0;
    v1 = v1 - base1;
    v1 = w1 + v1;
    v1 &= 0xFFF;
    s1 = flaw == FLAW_NO_HALFWORD ? w1 * 2 : (s32)((u32)w1 << 16) >> 15;
    lim2 = flaw == FLAW_NO_HALFWORD ? s3 * 2 : (s32)((u32)s3 << 16) >> 15;
    if (flaw == FLAW_LIM2_FOR_1)
        s1 = lim2;
    if (flaw != FLAW_IGNORE_1) {
        int slt = flaw == FLAW_UNSIGNED ? (u32)s1 < (u32)v1 : flaw == FLAW_STRICT ? s1 <= v1 : s1 < v1;
        if (slt)
            return v0;
    }
    s0 &= 0xFFF;
    if (flaw == FLAW_IGNORE_2)
        return 1;
    v0 = flaw == FLAW_UNSIGNED ? (u32)lim2 < (u32)s0 : flaw == FLAW_STRICT ? lim2 <= s0 : lim2 < s0;
    return v0 ^ 1;
}

/* by construction: modular distances in 64-bit arithmetic, signed halfword limits */
static s32 by_construction(s32 t, s32 base1, s32 w1, s32 base2, s32 w2) {
    int64_t d1 = ((int64_t)(u32)w1 + t - (int64_t)(u32)base1) % 4096;
    int64_t d2 = ((int64_t)(u32)w2 + t - (int64_t)(u32)base2 + 0x800) % 4096;
    int64_t l1 = (int64_t)(s16)w1 * 2, l2 = (int64_t)(s16)w2 * 2;

    if (d1 < 0)
        d1 += 4096;
    if (d2 < 0)
        d2 += 4096;
    if (!(d1 <= l1))
        return 0;
    return d2 <= l2;
}

static int calls, fails;

/* the call under test, with the double installed: the result is checked against both expectations (and `want`, when the case has a literal result); the double saw exactly
 * one call with exactly (PA, PB) and the halfwords placed in ps1ram; nothing was written (all of RAM and the scratchpad when `full`). `scripted`: the bearing is `t_script`. */
static void run_case(const char *tag, s32 base1, s32 w1, s32 base2, s32 w2, int want, int scripted, s32 t_script, int full, int *seen) {
    s16 pa[4], pb[4];
    s32 got, exp, model, t, tswap, f;
    int one_call, args, halfwords, wrote;

    memcpy(pa, ps1ram + POS_A, 8);
    memcpy(pb, ps1ram + POS_B, 8);
    if (scripted) {
        t = t_script;
        tswap = t_script ^ 0x555;
    } else {
        t = __real_func_80031198(PA, PB);
        tswap = __real_func_80031198(PB, PA);
    }
    snapshot(full);
    memset(&rec, 0, sizeof(rec));
    rec.scripted = scripted;
    rec.t = t;
    got = func_80031EF0(PA, base1, w1, PB, base2, w2);
    wrote = changed();
    one_call = rec.calls == 1;
    args = rec.a == PA && rec.b == PB;
    halfwords = memcmp(rec.av, pa, 8) == 0 && memcmp(rec.bv, pb, 8) == 0;
    exp = by_construction(t, base1, w1, base2, w2);
    model = asm_model(OK, t, tswap, base1, w1, base2, w2);
    calls++;
    if (got != exp || got != model || (want >= 0 && got != want) || wrote || !one_call || !args || !halfwords) {
        fails++;
        if (fails < 20)
            fprintf(stderr,
                    "func_80031EF0(%s: base1 0x%X w1 0x%X base2 0x%X w2 0x%X, t 0x%X): got %d, construction %d, model %d, literal %d; wrote %d, calls %d, pointers %d, halfwords %d\n",
                    tag, (u32)base1, (u32)w1, (u32)base2, (u32)w2, (u32)t, got, exp, model, want, wrote, rec.calls, args, halfwords);
    }
    FT_CHECK(got == exp);
    FT_CHECK(got == model);
    FT_CHECK(got == 0 || got == 1);
    FT_CHECK(!wrote);
    FT_CHECK(one_call);
    FT_CHECK(args);
    FT_CHECK(halfwords);
    if (want >= 0)
        FT_CHECK(got == want);
    if (seen != NULL)
        for (f = 1; f < FLAWS; f++)
            if (!(scripted && f == FLAW_SWAP_AB) && asm_model(f, t, tswap, base1, w1, base2, w2) != exp)
                seen[f]++;
}

typedef struct {
    s32 bx, bz;
    s32 base1, w1, base2, w2;
    int want;
} Row;

/* a is (0, 0) in all rows; the bearing t: (0, 0x100) -> 0x800, (0, -0x100) -> 0, (0, 0) and (0x100, 0) -> 0xC00, (-0x100, 0) -> 0x400.
 * d1 = (w1 + t - base1) & 0xFFF must be <= 2 * (s16)w1, d2 = (w2 + t - base2 + 0x800) & 0xFFF must be <= 2 * (s16)w2. With w = 0x10 the limit is 0x20. */
static const Row rows[] = {
    {0, 0x100, 0x800, 0x10, 0xFF0, 0x10, 1},  /* t 0x800: d1 = 0x10, d2 = 0x20 (== the limit) */
    {0, 0x100, 0x7F0, 0x10, 0xFF0, 0x10, 1},  /* d1 = 0x20 (== the limit) */
    {0, 0x100, 0x7EF, 0x10, 0xFF0, 0x10, 0},  /* d1 = 0x21: the first window fails */
    {0, 0x100, 0x800, 0x10, 0xFEF, 0x10, 0},  /* d2 = 0x21: the second window fails */
    {0, 0x100, 0x800, 0x8010, 0xFF0, 0x10, 0}, /* (s16)w1 = -0x7FF0: the limit is negative, nothing is inside */
    {0, 0x100, 0x800, 0x12340010, 0xFF0, 0x56780010, 1}, /* upper garbage bits of w1 and w2 are dropped by the halfword; d2 = 0x20 */
    {0, 0x100, 0x800, 0x10, 0xFF0, 0xFFF0, 0},         /* (s16)w2 = -0x10: negative limit */
    {0, 0x100, 0x123, 0x7FFF, 0x456, 0x7FFF, 1},       /* the largest positive halfword: the limit 0xFFFE contains every distance */
    {0, -0x100, 0x000, 0x10, 0x7F0, 0x10, 1},         /* t 0: d1 = 0x10, d2 = (0x10 + 0 - 0x7F0 + 0x800) = 0x20 */
    {0, -0x100, 0x000, 0x10, 0x7EF, 0x10, 0},         /* d2 = 0x21 */
    {0, 0, 0xC00, 0x10, 0x13F0, 0x10, 1},             /* t 0xC00 (the same point: dz == 0, dx >= 0): d1 = 0x10, d2 = 0x20 */
    {0x100, 0, 0xC00, 0x10, 0x13EF, 0x10, 0},         /* t 0xC00: d2 = 0x21 */
    {-0x100, 0, 0x400, 0x10, 0xBF0, 0x10, 1},         /* t 0x400 (dz == 0, dx < 0): d1 = 0x10, d2 = 0x20 */
    {-0x100, 0, 0x3EF, 0x10, 0xBF0, 0x10, 0},         /* t 0x400: d1 = 0x21 */
    {0, 0x100, (s32)(0x7F0u + (1u << 31)), 0x10, 0xFF0, 0x10, 1}, /* a base with the top bit set: 0x810 - (0x7F0 + 0x80000000) = 0x80000020 (32-bit), & 0xFFF = 0x20 (equal to the limit) */
    {0, 0x100, 0x900, 0x10, 0xFF0, 0x10, 0},          /* d1 = (0x810 - 0x900) & 0xFFF = 0xF10: the distance wraps below zero */
};


/* the no-write check must see a stray store anywhere it claims to cover (the double flips one byte during the call) */
static void check_controls(void) {
    int ctl;

    for (ctl = 1; ctl < CTLS; ctl++) {
        int seen_changed, clean_after;

        put_pos(POS_A, 0, 5, 0);
        put_pos(POS_B, 0, 9, 0x100);
        snapshot(1);
        memset(&rec, 0, sizeof(rec));
        rec.scripted = 1;
        rec.t = 0x800;
        rec.ctl = ctl;
        func_80031EF0(PA, 0x800, 0x10, PB, 0xFF0, 0x10);
        seen_changed = changed();
        flip(ctl);
        clean_after = !changed();
        if (!seen_changed)
            fprintf(stderr, "func_80031EF0: the control \"%s\" was not seen by the no-write check\n", ctl_name[ctl]);
        FT_CHECK(seen_changed);
        FT_CHECK(clean_after);
    }
    /* the window-only check is blind to a store outside it (which is why the rows and sweeps use the full one) */
    put_pos(POS_A, 0, 5, 0);
    put_pos(POS_B, 0, 9, 0x100);
    snapshot(0);
    flip(CTL_RAM_FAR);
    FT_CHECK(!changed());
    flip(CTL_RAM_FAR);
}

void functest_func_80031EF0(void) {
    static const struct {
        s32 bx, bz;
    } bearing[4] = {{0, 0x100}, {0, -0x100}, {0x100, 0}, {-0x100, 0}};
    static const s32 tlist[] = {0x000, 0x001, 0x7FF, 0x800, 0xBFF, 0xC00, 0xFFF};
    static const s32 wlist[] = {0, 1, 0x10, 0x7FF, 0x800, 0x7FFF, 0x8000, 0x8001, 0xFFFF, 0x12340010, (s32)0xFFFF8123u};
    s32 old_table[12];
    int seen[FLAWS] = {0};
    int i, j, k, d, win;
    u32 n;

    ft_hook_func_80031198 = bearing_double;
    check_controls();
    memcpy(old_table, D_80092B64, sizeof(old_table));
    memset(D_80092B64, 0, sizeof(D_80092B64)); /* the literal rows: catan is 0 for every input, so t is the hand value */
    for (n = 0; n < sizeof(rows) / sizeof(rows[0]); n++) {
        const Row *r = &rows[n];
        put_pos(POS_A, 0, 5, 0);
        put_pos(POS_B, r->bx, 9, r->bz);
        run_case("row", r->base1, r->w1, r->base2, r->w2, r->want, 0, 0, 1, NULL);
    }

    for (i = 0; i < 12; i++)
        D_80092B64[i] = (s32)lround(4096.0 / (2.0 * M_PI) * atan(pow(2.0, -(double)i)));

    /* the boundary sweep: the distance of one window is limit - 1, limit, limit + 1, the other window is made to pass (distance 0); the bearing is the real one of four
     * position pairs, then each of seven scripted values over random records */
    for (k = 0; k < 4 + (int)(sizeof(tlist) / sizeof(tlist[0])); k++) {
        s32 t;
        int scripted = k >= 4;
        if (!scripted) {
            put_pos(POS_A, 0, 5, 0);
            put_pos(POS_B, bearing[k].bx, 9, bearing[k].bz);
            t = __real_func_80031198(PA, PB);
        } else {
            put_pos(POS_A, (s32)rng(), (s32)rng(), (s32)rng());
            put_pos(POS_B, (s32)rng(), (s32)rng(), (s32)rng());
            t = tlist[k - 4];
        }
        for (i = 0; i < (int)(sizeof(wlist) / sizeof(wlist[0])); i++) {
            for (j = 0; j < (int)(sizeof(wlist) / sizeof(wlist[0])); j++) {
                s32 w1 = wlist[i], w2 = wlist[j];
                int64_t l1 = (int64_t)(s16)w1 * 2, l2 = (int64_t)(s16)w2 * 2;
                for (win = 0; win < 2; win++)
                    for (d = -1; d <= 1; d++) {
                        int64_t target = (win == 0 ? l1 : l2) + d; /* the distance wanted in the window under test */
                        s32 b1, b2;
                        if (win == 0) {
                            b1 = (s32)((int64_t)(u32)w1 + t - target);
                            b2 = (s32)((int64_t)(u32)w2 + t + 0x800); /* d2 = 0 */
                        } else {
                            b1 = (s32)((int64_t)(u32)w1 + t); /* d1 = 0 */
                            b2 = (s32)((int64_t)(u32)w2 + t + 0x800 - target);
                        }
                        run_case("sweep", b1, w1, b2, w2, -1, scripted, t, 1, seen);
                    }
            }
        }
    }

    /* seeded random calls: a quarter with a scripted bearing */
    for (n = 0; n < 40000; n++) {
        s32 w1 = (s32)rng(), w2 = (s32)rng(), b1 = (s32)rng(), b2 = (s32)rng(), t;
        int scripted = (n & 0x18) == 0x18;

        if (n & 1) {
            put_pos(POS_A, (s32)rng(), (s32)rng(), (s32)rng());
            put_pos(POS_B, (s32)rng(), (s32)rng(), (s32)rng());
        } else { /* near each other, so that dz and dx are small and the quotient is not saturated */
            s32 ax = (s32)(rng() & 0x3FFF) - 0x2000, az = (s32)(rng() & 0x3FFF) - 0x2000;
            put_pos(POS_A, ax, (s32)rng(), az);
            put_pos(POS_B, ax + (s32)(rng() % 0x300) - 0x180, (s32)rng(), az + (s32)(rng() % 0x300) - 0x180);
        }
        t = scripted ? (s32)(rng() & 0xFFF) : __real_func_80031198(PA, PB);
        if ((n & 3) == 1) { /* the first window aimed at its limit +- 1, the second random or aimed at zero */
            b1 = (s32)((int64_t)(u32)w1 + t - ((int64_t)(s16)w1 * 2 + (s32)(rng() % 3) - 1));
            if (n & 4)
                b2 = (s32)((int64_t)(u32)w2 + t + 0x800 - (int64_t)((s16)w2 * 2 + (s32)(rng() % 3) - 1));
        } else if ((n & 3) == 3) {
            b1 = (s32)((int64_t)(u32)w1 + t - (int64_t)(rng() & 0xFF));
            b2 = (s32)((int64_t)(u32)w2 + t + 0x800 - ((int64_t)(s16)w2 * 2 + (s32)(rng() % 3) - 1));
        }
        run_case("random", b1, w1, b2, w2, -1, scripted, t, (n & 31) == 0, seen);
    }

    for (i = 1; i < FLAWS; i++) {
        if (seen[i] == 0)
            fprintf(stderr, "func_80031EF0: the flawed model \"%s\" was never rejected\n", flaw_name[i]);
        FT_CHECK(seen[i] > 0);
    }
    ft_hook_func_80031198 = NULL;
    memcpy(D_80092B64, old_table, sizeof(old_table));
    printf("func_80031EF0: %d calls, %d failures\n", calls, fails);
}
