/* DATA-OK: test fixtures, not game data. The hex literals are bearings, windows and result words derived by hand from the asm. */
/* Equivalence test of the FUNCTIONAL `Bearing_turn_quadrant` (src/main/game_80031618.c, a stop of the stage 9 contact code seen by the seeded walks of m7-stops9): the quadrant of the bearing
 * between two positions against an angle. Arguments a, b (two SVECTOR pointers), angle (a halfword), flag (a word, only its low 16 bits count). The asm (Bearing_turn_quadrant.s of the matching
 * build's split), in its order:
 *   - the result s0 = 0; the halfword at b + 6 is read: when its bit 0 is CLEAR the call is Bearing_between_svec(b, &Bearing_default_target), else Bearing_between_svec(a, b); t = the callee's result (the full word);
 *   - flag & 0xFFFF == 0: bearing = (s16)t, d = bearing - (s16)angle; ((d + 0x400) & 0xFFF) < 0x800: result = (bearing + 0x800) & 0xFFF, else result = (t & 0xFFF) | 0x10000;
 *   - otherwise bearing and d the same, the windows in order: ((d + 0x200) & 0xFFF) < 0x400: (bearing + 0x800) & 0xFFF; ((d + 0x600) & 0xFFF) < 0x400: ((bearing - 0x400) & 0xFFF) | 0x30000;
 *     ((d + 0xA00) & 0xFFF) < 0x400: (t & 0xFFF) | 0x10000; ((d + 0xE00) & 0xFFF) < 0x400: ((bearing + 0x400) & 0xFFF) | 0x20000; none: 0 (the four windows cover all of d modulo 0x1000, so
 *     none cannot happen).
 * Independent of the model: (1) the literal rows (a bearing, an angle, a flag, a pad halfword and the result word as numbers, derived by hand from the windows above); (2) `construct()`, the
 * result by sector of (bearing - angle) modulo 0x1000 (A [0xE00, 0x1FF], D [0x200, 0x5FF], C [0x600, 0x9FF], B [0xA00, 0xDFF]); (3) `model()`, the asm's code with its registers. The callee
 * Bearing_between_svec is a recording double (wraps.c: ft_hook_Bearing_between_svec) that returns the case's scripted word and logs its two pointers, which must be (a, b) or (b, Bearing_default_target) by the pad bit.
 * Nothing may be written: all of PS1 RAM is compared before and after. The sweep: every bearing 0..0xFFF against a list of angles and the flags, the boundaries of every window, scripted words with
 * bits above 0xFFF, random cases. Flawed models run on the same cases and must each be rejected at least once. */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"
#include "psyq/libgte.h"
#include "bearing.h"
#include "wraps.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

s32 Bearing_turn_quadrant(SVECTOR *a, SVECTOR *b, s16 angle, s32 flag);

#define POS_A 0x000C0000u
#define POS_B 0x000C0100u
extern u8 Bearing_default_target[]; /* the static position the callee gets when b's pad bit 0 is clear: compared by address (a data symbol of the build) */

static u32 rng_state = 0x31F84u;
static u32 rng(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}

enum { OK, F_PAD_INVERTED, F_ARGS_SWAPPED, F_FLAG32, F_NO_MASK_T, F_C_D_SWAPPED, F_B_30000, F_A_NO_800, F_FLAG0_WINDOW, F_WINDOW_STRICT, F_PAD_BIT1, FLAWS };
static const char *const flaw_name[FLAWS] = {"", "pad bit tested inverted", "callee arguments swapped", "flag tested as a whole word", "t not masked in the 0x10000 results",
                                             "windows C and D with each other's result words", "window B with 0x20000", "window A without the 0x800", "flag 0 window 0x400 wide", "windows <=", "pad bit 1 tested"};

static struct {
    int calls;
    SVECTOR *a, *b;
    s32 t;
} rec;

static s32 bearing_double(SVECTOR *a, SVECTOR *b) {
    rec.calls++;
    rec.a = a;
    rec.b = b;
    return rec.t;
}

static s32 construct(s32 t, s32 angle, s32 flag) {
    s32 bearing = (s16)t;
    s32 d = (bearing - (s16)angle) & 0xFFF;

    if ((flag & 0xFFFF) == 0) {
        return (d >= 0xC00 || d < 0x400) ? ((bearing + 0x800) & 0xFFF) : ((t & 0xFFF) | 0x10000);
    }
    if (d >= 0xE00 || d <= 0x1FF) {
        return (bearing + 0x800) & 0xFFF;
    }
    if (d >= 0x200 && d <= 0x5FF) {
        return ((bearing + 0x400) & 0xFFF) | 0x20000;
    }
    if (d >= 0x600 && d <= 0x9FF) {
        return (t & 0xFFF) | 0x10000;
    }
    return ((bearing - 0x400) & 0xFFF) | 0x30000;
}

/* the asm, with its registers (the flaws change one step); returns the result and the pointers the callee gets through *pa, *pb */
static s32 model(int flaw, s32 t, s32 angle, s32 flag, u32 pad, int *swap_args) {
    s32 s0 = 0, s1 = flag, s2 = angle, v0, v1, a0, a1;
    int pad_clear = flaw == F_PAD_INVERTED ? (pad & 1) != 0 : flaw == F_PAD_BIT1 ? (pad & 2) == 0 : (pad & 1) == 0;

    *swap_args = flaw == F_ARGS_SWAPPED ? !pad_clear : pad_clear;
    v1 = t;
    v0 = (flaw == F_FLAG32 ? s1 : (s1 & 0xFFFF));
    if (v0 == 0) {
        a0 = (s32)((u32)v1 << 16) >> 16;
        v0 = (s32)((u32)s2 << 16) >> 16;
        v0 = a0 - v0;
        v0 += flaw == F_FLAG0_WINDOW ? 0x200 : 0x400;
        v0 &= 0xFFF;
        if (flaw == F_WINDOW_STRICT ? v0 <= 0x800 : v0 < 0x800) {
            return (a0 + (flaw == F_A_NO_800 ? 0 : 0x800)) & 0xFFF;
        }
        v1 = flaw == F_NO_MASK_T ? v1 : (v1 & 0xFFF);
        return v1 | 0x10000;
    }
    a1 = (s32)((u32)v1 << 16) >> 16;
    v0 = (s32)((u32)s2 << 16) >> 16;
    a0 = a1 - v0;
    v0 = (a0 + 0x200) & 0xFFF;
    if (flaw == F_WINDOW_STRICT ? v0 <= 0x400 : v0 < 0x400) {
        return (a1 + (flaw == F_A_NO_800 ? 0 : 0x800)) & 0xFFF;
    }
    v0 = (a0 + 0x600) & 0xFFF;
    if (v0 < 0x400) {
        return ((a1 - 0x400) & 0xFFF) | (flaw == F_B_30000 ? 0x20000 : 0x30000);
    }
    v0 = (a0 + 0xA00) & 0xFFF;
    v1 = flaw == F_NO_MASK_T ? v1 : (v1 & 0xFFF);
    if (v0 < 0x400) {
        return flaw == F_C_D_SWAPPED ? (v1 | 0x20000) : (v1 | 0x10000);
    }
    v0 = (a0 + 0xE00) & 0xFFF;
    if (v0 < 0x400) {
        return ((a1 + 0x400) & 0xFFF) | (flaw == F_C_D_SWAPPED ? 0x10000 : 0x20000);
    }
    return s0;
}

static u8 ram_snap[PS1_RAM_SIZE];
static int calls, fails;
static int seen[FLAWS];

/* one call: pad is the halfword at b + 6; the result must equal the literal (when want >= 0), construct() and model(); the double saw exactly one call with the right pointers; nothing was written */
static void run_case(const char *tag, s32 t, s32 angle, s32 flag, u32 pad, int64_t want, int full) {
    s32 got, exp, mod;
    int one_call, args, wrote = 0, swap, f, sw2;

    {
        u16 h = (u16)pad;

        memcpy(ps1ram + POS_B + 6, &h, 2);
    }
    if (full) {
        memcpy(ram_snap, ps1ram, PS1_RAM_SIZE);
    }
    memset(&rec, 0, sizeof(rec));
    rec.t = t;
    got = Bearing_turn_quadrant((SVECTOR *)(ps1ram + POS_A), (SVECTOR *)(ps1ram + POS_B), (s16)angle, flag);
    if (full) {
        wrote = memcmp(ram_snap, ps1ram, PS1_RAM_SIZE) != 0;
    }
    exp = construct(t, angle, flag);
    mod = model(OK, t, angle, flag, pad, &swap);
    one_call = rec.calls == 1;
    if ((pad & 1) == 0) {
        args = rec.a == (SVECTOR *)(ps1ram + POS_B) && rec.b == (SVECTOR *)Bearing_default_target;
    } else {
        args = rec.a == (SVECTOR *)(ps1ram + POS_A) && rec.b == (SVECTOR *)(ps1ram + POS_B);
    }
    calls++;
    if (got != exp || got != mod || (want >= 0 && got != want) || wrote || !one_call || !args) {
        fails++;
        if (fails < 20) {
            fprintf(stderr, "Bearing_turn_quadrant(%s: t 0x%X angle 0x%X flag 0x%X pad 0x%X): got 0x%X, construction 0x%X, model 0x%X, literal %lld; wrote %d, calls %d, pointers %d\n", tag, (u32)t,
                    (u32)angle, (u32)flag, pad, (u32)got, (u32)exp, (u32)mod, (long long)want, wrote, rec.calls, args);
        }
    }
    FT_CHECK(got == exp);
    FT_CHECK(got == mod);
    FT_CHECK(!wrote);
    FT_CHECK(one_call);
    FT_CHECK(args);
    if (want >= 0) {
        FT_CHECK(got == want);
    }
    for (f = 1; f < FLAWS; f++) {
        s32 r = model(f, t, angle, flag, pad, &sw2);

        if (r != exp || sw2 != swap) {
            seen[f]++;
        }
    }
}

typedef struct {
    s32 t, angle, flag;
    u32 pad;
    int64_t want;
} Row;

/* flag 0: windows [0xC00, 0x3FF] of d give (bearing + 0x800) & 0xFFF, the rest (t & 0xFFF) | 0x10000. flag != 0: A [0xE00, 0x1FF] (bearing + 0x800) & 0xFFF, D [0x200, 0x5FF] ((bearing + 0x400) & 0xFFF) | 0x20000,
 * C [0x600, 0x9FF] (t & 0xFFF) | 0x10000, B [0xA00, 0xDFF] ((bearing - 0x400) & 0xFFF) | 0x30000; d = (bearing - angle) modulo 0x1000 */
static const Row rows[] = {
    {0x000, 0, 0, 1, 0x800},          /* flag 0: d = 0 */
    {0x800, 0, 0, 1, 0x10800},        /* d = 0x800 */
    {0x3FF, 0, 0, 1, 0xBFF},          /* d = 0x3FF: the last of the first window */
    {0x400, 0, 0, 1, 0x10400},        /* d = 0x400: the first of the other */
    {0xC00, 0, 0, 1, 0x400},          /* d = 0xC00: the first of the first window again ((0xC00 + 0x400) & 0xFFF = 0 < 0x800); (0xC00 + 0x800) & 0xFFF = 0x400 */
    {0xBFF, 0, 0, 1, 0x10BFF},        /* d = 0xBFF */
    {0x123, 0x123, 0, 1, 0x923},      /* equal angle */
    {0x10123, 0x123, 0, 1, 0x923},    /* bit 16 of t: (s16)t = 0x123 */
    {0x18123, 0x123, 0, 1, 0x923},    /* (s16)t = -0x7EDD: d = -0x8000, (d + 0x400) & 0xFFF = 0x400: the first window, (-0x7EDD + 0x800) & 0xFFF */
    {0x000, 0, 1, 1, 0x800},          /* flag != 0: d = 0 in A */
    {0x1FF, 0, 1, 1, 0x9FF},          /* the last of A */
    {0x200, 0, 1, 1, 0x20600},        /* the first of D */
    {0x5FF, 0, 1, 1, 0x209FF},        /* the last of D */
    {0x600, 0, 1, 1, 0x10600},        /* the first of C */
    {0x9FF, 0, 1, 1, 0x109FF},        /* the last of C */
    {0xA00, 0, 1, 1, 0x30600},        /* the first of B */
    {0xDFF, 0, 1, 1, 0x309FF},        /* the last of B */
    {0xE00, 0, 1, 1, 0x600},          /* the first of A again */
    {0x000, 0, 0x10000, 1, 0x800},    /* a flag with the low half zero is flag 0 */
    {0x200, 0, 0x10001, 1, 0x20600},  /* a flag with the low half 1 is not */
    {0x200, 0, 0xFFFF, 1, 0x20600},
    {0x200, 0, 0, 0, 0xA00},          /* pad bit clear: the callee gets (b, Bearing_default_target); flag 0, d = 0x200 */
    {0x000, 0, 1, 0xFFFE, 0x800},     /* pad bit 0 clear, the other bits set */
    {0x600, 0, 1, 2, 0x10600},        /* pad bit 1 set only: bit 0 clear */
    {0x600, 0, 1, 3, 0x10600},        /* pad bit 0 set */
    {0x400, (s16)0x8000, 1, 1, 0x20800}, /* angle -0x8000: d = 0x8400, 0x400 modulo 0x1000: D */
};

void functest_Bearing_turn_quadrant(void) {
    static const s32 angles[] = {0, 1, 0x1FF, 0x200, 0x400, 0x5FF, 0x600, 0x800, 0x9FF, 0xA00, 0xC00, 0xDFF, 0xE00, 0xFFF, 0x1000, 0x7FFF, 0x8000, 0xFFFF, 0x1234, -0x400, -1};
    static const s32 flags[] = {0, 1, 0x10000, 0xFFFF, 0x12340000, 0x12340001, (s32)(1u << 31), 0x7FFF};
    static const u32 pads[] = {0, 1, 2, 3, 0xFFFE, 0xFFFF, 0x8000, 0x0100};
    u32 i, n;
    int f, a;

    ft_hook_Bearing_between_svec = bearing_double;
    for (i = 0; i < 0x200; i += 4) {
        u32 w = rng();

        memcpy(ps1ram + POS_A + i, &w, 4);
    }
    for (i = 0; i < sizeof(rows) / sizeof(rows[0]); i++) {
        run_case("row", rows[i].t, rows[i].angle, rows[i].flag, rows[i].pad, rows[i].want, 1);
    }
    /* every bearing against every angle and flag (the pad alternates) */
    for (n = 0; n < 0x1000; n++) {
        for (a = 0; a < (int)(sizeof(angles) / sizeof(angles[0])); a++) {
            for (f = 0; f < (int)(sizeof(flags) / sizeof(flags[0])); f++) {
                run_case("sweep", (s32)n, angles[a], flags[f], pads[(n + (u32)a + (u32)f) % 8u], -1, (n & 0x3FF) == 0 && f == 0);
            }
        }
    }
    /* words above 0xFFF (the real callee gives 0..0xFFF; the asm does not assume it) and random cases */
    for (n = 0; n < 30000; n++) {
        s32 t = (s32)rng();
        s32 angle = (s32)rng();
        s32 flag = (n & 1) ? (s32)rng() : (s32)(rng() << 16);

        run_case("random", t, angle, flag, pads[rng() % 8u], -1, (n & 0x7FF) == 0);
    }
    for (f = 1; f < FLAWS; f++) {
        if (seen[f] == 0) {
            fprintf(stderr, "Bearing_turn_quadrant: the flawed model \"%s\" was never rejected\n", flaw_name[f]);
        }
        FT_CHECK(seen[f] > 0);
    }
    /* the no-write check sees a stray store (a flipped byte between the snapshot and the compare) */
    memcpy(ram_snap, ps1ram, PS1_RAM_SIZE);
    ps1ram[0x1F0000] ^= 0x5A;
    FT_CHECK(memcmp(ram_snap, ps1ram, PS1_RAM_SIZE) != 0);
    ps1ram[0x1F0000] ^= 0x5A;
    ft_hook_Bearing_between_svec = NULL;
    printf("Bearing_turn_quadrant: %d calls, %d failures\n", calls, fails);
}
