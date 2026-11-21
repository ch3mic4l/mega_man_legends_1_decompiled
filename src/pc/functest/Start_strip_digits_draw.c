/* DATA-OK: test fixtures, not game data. The hex literals are primitive words, flag bits and expected values derived by hand from the asm. */
/* Equivalence test of the FUNCTIONAL `Start_strip_digits_draw` (src/main/game_8005ECE0.c, 240 bytes, the number drawer, m7-userpath32): Start_strip_digits_draw(prim, xy, value, flags) makes (flags & 0xFF) digit
 * sprites, 5 words each, from prim on, from the right (the units digit first, then the tens, ...) and returns the address after the last one. The asm is Start_strip_digits_draw.s of the matching build's split:
 *
 *   - n = (flags & 0xFF) - 1; for i = n down to 0 (nothing when n < 0): digit = value - 10 * (value / 10) (the C remainder: negative for a negative value); the digit is skipped when
 *     (i != n or flags & 0x200) and value == 0 and flags & 0x100 (the zeros to the left of the number, the units digit too with 0x200); else the sprite at prim: [+0] = ((prim + 0x14) & 0xFFFFFF) | 0x04000000,
 *     [+4] = 0x64808080, [+8] = xy + 7 * i, [+0x10] = 0x80008, [+0xC] = 0x3E75B000 | (digit * 8 + 0x60), prim += 0x14; then value = value / 10 (truncated towards zero) whether the digit was drawn or not.
 *
 * Expectations: (1) the literal rows `rows` (hand-derived sprites for each case of the skip rule, the negative value, the widest number, no digit at all): the whole RAM and scratchpad after the call = the
 * entry image plus exactly the row's words, the return value the row's, and the far-store controls (RAM +0x1F0010, scratchpad +0x1F00) rejected; (2) `model()` (the asm in its order) against the C on seeded
 * random cases (widths 0 to 255, every flag combination with random other bits, values from 0 through the 32-bit edges, negative ones, prims at any word-aligned address): the return value and the words of the
 * region the calls may touch equal, the bytes around it unchanged (the whole image every 20th case); (3) the flawed models F_* (each reads or tests the way a careless reading of the asm would), each
 * differing from the C on at least three runs. */
#include "chain.h"
#include "fullmem.h"

#include "gamehelpers.h"
#include "memmap.h"
#include "psyq/libgpu.h"
#include "tagword.h"
#include "wraps.h"

/* the number drawer (include/gamehelpers.h): (prim, xy, value, flags) -> the address after the digits; the hook type of its double is the same function type */
_Static_assert(FT_SAME_TYPE(Start_strip_digits_draw, u32(u32, u32, s32, s32)), "Start_strip_digits_draw vs the number drawer's signature");
_Static_assert(FT_SAME_TYPE(FtNumDraw, Start_strip_digits_draw), "FtNumDraw vs Start_strip_digits_draw");

#define REGION 0x3000u /* the bytes from prim a call may write: 255 sprites of 20 bytes, and the flawed 511 */
#define GUARD 64u
#define ROW_PRIM 0x00124000u

#define PS1(off) ((u32)PS1_KSEG0_BASE | (off))

enum {
    F_NONE,
    F_WIDTH9,        /* width flags & 0x1FF */
    F_NO_MINUS1,     /* n = flags & 0xFF */
    F_REM_FLOOR,     /* the remainder of a negative value rounded down */
    F_DIV_FLOOR,     /* value / 10 rounded down */
    F_SKIP_NO_100,   /* leading zeros skipped whatever bit 0x100 says */
    F_SKIP_100_ONLY, /* 0x200 ignored: the units digit always drawn */
    F_SKIP_200_ALL,  /* the units digit skipped at value 0 whatever bit 0x200 says */
    F_SKIP_OR,       /* (i != n) || 0x200 || value == 0 (skip on any) */
    F_SKIP_NZ,       /* skips when the digit is 0, not the value */
    F_X_STEP6,       /* x = xy + 6 i */
    F_X_REVERSED,    /* x = xy + 7 (n - i) */
    F_TEX_BASE,      /* digit * 8 + 0x68 */
    F_TEX_MUL,       /* digit * 4 + 0x60 */
    F_LINK_NEXT2,    /* the link points two sprites on */
    F_LINK_NEXT0,    /* the link points at the sprite itself */
    F_LEN3,          /* tag length 3 */
    F_CODE,          /* code word 0x65808080 */
    F_SIZE,          /* size word 0x90008 */
    F_SKIP_NEXT,     /* the zero test on value / 10 */
    F_RET_START,     /* returns prim */
    F_RET_PLUS,      /* returns the address after one more sprite */
    F_NFLAW
};
static int flaw;
#define FL(n) (flaw == (n))

static FmImg im_base, im_entry, im_c, im_m, im_want, saved;
static unsigned fx_fail, rej[F_NFLAW], flawruns[F_NFLAW], n_far, n_far_ok, n_cases, n_bad, n_whole;
static unsigned st_zero, st_neg, st_skipped, st_drawn, st_none, st_wide;

typedef struct {
    u32 prim, xy;
    s32 value, flags;
} Args;

/* the model writes the sprites into `ram` (a RAM-sized view: ps1ram itself or a region copy) and returns the next address */
static u32 model(Args a, u8 *ram) {
    u32 p = a.prim;
    s32 value = a.value, n = FL(F_WIDTH9) ? (a.flags & 0x1FF) - 1 : (a.flags & 0xFF) - 1, i;

    if (FL(F_NO_MINUS1))
        n = a.flags & 0xFF;
    for (i = n; i >= 0; i--) {
        s32 q = FL(F_DIV_FLOOR) ? (value >= 0 ? value / 10 : -((-(value + 1)) / 10) - 1) : value / 10;
        s32 digit = FL(F_REM_FLOOR) ? ((value % 10) + 10) % 10 : value - q * 10;
        int zero_run = FL(F_SKIP_NZ) ? digit == 0 : FL(F_SKIP_NEXT) ? q == 0 : value == 0;
        int skip;

        if (FL(F_SKIP_OR))
            skip = (i != n || (a.flags & 0x200) || zero_run) && (a.flags & 0x100);
        else if (FL(F_SKIP_NO_100))
            skip = (i != n || (a.flags & 0x200)) && zero_run;
        else if (FL(F_SKIP_100_ONLY))
            skip = i != n && zero_run && (a.flags & 0x100);
        else if (FL(F_SKIP_200_ALL))
            skip = zero_run && (a.flags & 0x100);
        else
            skip = (i != n || (a.flags & 0x200)) && zero_run && (a.flags & 0x100);
        if (!skip) {
            u32 w[5];

            w[0] = tw_make(FL(F_LEN3) ? 3 : 4, FL(F_LINK_NEXT0) ? p : (FL(F_LINK_NEXT2) ? p + 0x28 : p + 0x14));
            w[1] = FL(F_CODE) ? 0x65808080u : 0x64808080u;
            w[2] = a.xy + (FL(F_X_STEP6) ? 6 : 7) * (u32)(FL(F_X_REVERSED) ? n - i : i);
            w[3] = 0x3E75B000u | (u32)(FL(F_TEX_MUL) ? digit * 4 + 0x60 : digit * 8 + (FL(F_TEX_BASE) ? 0x68 : 0x60));
            w[4] = FL(F_SIZE) ? 0x90008u : 0x80008u;
            memcpy(ram + (p & 0x1FFFFFu), w, 20);
            p += 0x14;
        }
        value = q;
    }
    return FL(F_RET_START) ? a.prim : FL(F_RET_PLUS) ? p + 0x14 : p;
}

/* ---- the literal rows ---- */
typedef struct {
    s32 i; /* the digit's place from the left */
    u32 tex;
} Spr;
typedef struct {
    const char *name;
    u32 xy;
    s32 value, flags;
    unsigned ns;
    Spr s[11]; /* in memory order: the units digit first */
} Row;

#define XY 0x240106u
static const Row rows[] = {
    {"123 in three places", XY, 123, 3, 3, {{2, 0x3E75B078}, {1, 0x3E75B070}, {0, 0x3E75B068}}},
    {"5 with the zeros left out", XY, 5, 0x103, 1, {{2, 0x3E75B088}}},
    {"0 with the zeros left out: the units digit stays", XY, 0, 0x103, 1, {{2, 0x3E75B060}}},
    {"0 with bit 0x200 too: nothing", XY, 0, 0x303, 0, {{0, 0}}},
    {"0 in three places", XY, 0, 3, 3, {{2, 0x3E75B060}, {1, 0x3E75B060}, {0, 0x3E75B060}}},
    {"-12: the remainders are negative", XY, -12, 2, 2, {{1, 0x3E75B050}, {0, 0x3E75B058}}},
    {"width 0", XY, 99, 0, 0, {{0, 0}}},
    {"width 0 with bit 0x100", XY, 99, 0x100, 0, {{0, 0}}},
    {"1000 in two places: the low digits", XY, 1000, 2, 2, {{1, 0x3E75B060}, {0, 0x3E75B060}}},
    {"600 in five places with the zeros left out", XY, 600, 0x105, 3, {{4, 0x3E75B060}, {3, 0x3E75B060}, {2, 0x3E75B090}}},
    {"2147483647 in ten places", XY, 0x7FFFFFFF, 0x10A, 10,
     {{9, 0x3E75B098}, {8, 0x3E75B080}, {7, 0x3E75B090}, {6, 0x3E75B078}, {5, 0x3E75B0A0}, {4, 0x3E75B080}, {3, 0x3E75B098}, {2, 0x3E75B080}, {1, 0x3E75B068}}},
    {"the width mask ignores the other flag bits", XY, 7, 0xFC02, 2, {{1, 0x3E75B098}, {0, 0x3E75B060}}},
};

static void put(FmImg *im, u32 off, u32 v) {
    memcpy(im->ram + off, &v, 4);
}

static int row_run(const Row *r, unsigned idx) {
    u32 prim = PS1(ROW_PRIM), want_ret, got;
    unsigned k, nsp = r->ns;
    int ok;

    if (r->value == 0x7FFFFFFF)
        nsp = 10;
    fm_load(&im_base);
    fm_save(&im_entry);
    ft_hook_Start_strip_digits_draw = NULL;
    got = Start_strip_digits_draw(prim, r->xy, r->value, r->flags);
    fm_save(&im_c);
    fm_copy(&im_want, &im_entry);
    for (k = 0; k < nsp; k++) {
        u32 at = ROW_PRIM + 0x14 * k, tex = r->s[k].tex;

        if (r->value == 0x7FFFFFFF) {
            static const u32 digits[10] = {7, 4, 6, 3, 8, 4, 7, 4, 1, 2};

            tex = 0x3E75B000u + digits[k] * 8 + 0x60;
        }
        put(&im_want, at, 0x04000000u | (ROW_PRIM + 0x14 * (k + 1))); /* the length 4 above the link (the row's address is below 0x1000000) */
        put(&im_want, at + 4, 0x64808080u);
        put(&im_want, at + 8, r->xy + 7 * (u32)(r->value == 0x7FFFFFFF ? 9 - (s32)k : r->s[k].i));
        put(&im_want, at + 12, tex);
        put(&im_want, at + 16, 0x80008u);
    }
    want_ret = prim + 0x14 * nsp;
    ok = !fm_cmp(r->name, "the C", &im_want, &im_c) && got == want_ret;
    if (!ok) {
        fx_fail++;
        fprintf(stderr, "Start_strip_digits_draw: row %u (%s) failed (returned 0x%08X, want 0x%08X)\n", idx + 1, r->name, got, want_ret);
    }
    FT_CHECK(ok);
    {
        /* the model on the same row, against the literal image */
        Args a = {prim, r->xy, r->value, r->flags};
        u32 mret;

        fm_load(&im_entry);
        mret = model(a, ps1ram);
        fm_save(&im_m);
        FT_CHECK(!fm_cmp(r->name, "the model", &im_want, &im_m) && mret == want_ret);
    }
    n_far_ok += (unsigned)(fm_far_controls(&im_want, &im_c, &im_m, &n_far) == 2);
    return ok;
}

/* ---- the random cases ---- */
static s32 pick_value(void) {
    static const s32 edge[] = {0, 1, 9, 10, 11, 99, 100, 999999, 1000000, 0x7FFFFFFF, -0x7FFFFFFF - 1, -1, -9, -10, -11, 0x10000, 65535, 108000};

    switch (rng() % 6) {
    case 0: return edge[rng() % (sizeof(edge) / sizeof(edge[0]))];
    case 1: return (s32)(rng() % 1000);
    case 2: return (s32)(rng() % 100) * 10 * (s32)(1 + rng() % 5);
    case 3: return -(s32)(rng() % 100000);
    case 4: return rng() % 3 == 0 ? 0 : (s32)(rng() % 10);
    default: return (s32)rng();
    }
}

static s32 pick_flags(void) {
    u32 w = rng() % 12;
    u32 f;

    f = w == 0 ? 0 : w < 9 ? w : w == 9 ? 255 : w == 10 ? 1 : rng() % 256;
    f |= (u32)(rng() % 4) << 8;
    if (rng() % 4 == 0)
        f |= (rng() & 0xFC00u) | (rng() % 4 == 0 ? 0x7F0000u : 0);
    return (s32)f;
}

static void run_case(void) {
    static u8 reg_c[REGION + 2 * GUARD], reg_m[REGION + 2 * GUARD], ent[REGION + 2 * GUARD];
    Args a;
    u32 base, got, mret;
    int ok, f, whole = n_cases % 20 == 0;
    unsigned wd;

    a.value = pick_value();
    a.flags = pick_flags();
    a.xy = rng() % 5 == 0 ? rng() : (rng() % 3 == 0 ? 0x2400A4u : XY + (rng() % 40));
    base = (GUARD + (rng() % (0x1E0000u / 4)) * 4);
    a.prim = PS1(base);
    wd = (unsigned)(a.flags & 0xFF);
    st_zero += a.value == 0;
    st_neg += a.value < 0;
    st_none += wd == 0;
    st_wide += wd > 11;

    fm_load(&im_base);
    memcpy(ent, ps1ram + base - GUARD, sizeof(ent));
    if (whole)
        fm_save(&im_entry);
    ft_hook_Start_strip_digits_draw = NULL;
    got = Start_strip_digits_draw(a.prim, a.xy, a.value, a.flags);
    memcpy(reg_c, ps1ram + base - GUARD, sizeof(reg_c));
    if (whole)
        fm_save(&im_c);
    memcpy(ps1ram + base - GUARD, ent, sizeof(ent));
    mret = model(a, ps1ram);
    memcpy(reg_m, ps1ram + base - GUARD, sizeof(reg_m));
    ok = got == mret && memcmp(reg_c, reg_m, sizeof(reg_c)) == 0;
    /* the C touched nothing outside the model's reach: the guards still hold the entry words */
    ok = ok && memcmp(reg_c, ent, GUARD) == 0 && memcmp(reg_c + GUARD + REGION, ent + GUARD + REGION, GUARD) == 0;
    if (whole) {
        n_whole++;
        fm_load(&im_entry);
        (void)model(a, ps1ram);
        fm_save(&im_want);
        ok = ok && fm_equal(&im_want, &im_c);
    }
    if (!ok) {
        fprintf(stderr, "Start_strip_digits_draw: random case %u (value %d flags 0x%X xy 0x%X prim 0x%X): the C returned 0x%X, the model 0x%X, or the images differ\n", n_cases, a.value, a.flags, a.xy, a.prim, got, mret);
        n_bad++;
    }
    FT_CHECK(ok);
    st_drawn += (got - a.prim) / 0x14;
    st_skipped += wd - (got - a.prim) / 0x14;
    for (f = F_NONE + 1; f < F_NFLAW; f++) {
        u32 fret;
        int diff;

        fm_load(&im_base);
        flaw = f;
        fret = model(a, ps1ram);
        flaw = F_NONE;
        diff = fret != got || memcmp(ps1ram + base - GUARD, reg_c, sizeof(reg_c)) != 0;
        flawruns[f]++;
        rej[f] += diff;
    }
    n_cases++;
}

void functest_Start_strip_digits_draw(void) {
    unsigned i, nrows = (unsigned)(sizeof(rows) / sizeof(rows[0]));
    int f;

    fm_save(&saved);
    fm_pattern();
    fm_save(&im_base);
    for (i = 0; i < nrows; i++)
        row_run(&rows[i], i);
    FT_CHECK(fx_fail == 0);
    FT_CHECK(n_far == 2 * nrows && n_far_ok == nrows);
    ch_seed(0x62028u);
    for (i = 0; i < 4000; i++)
        run_case();
    if (getenv("FT_COUNTS") != NULL)
        fprintf(stderr, "80062028 counts: cases %u zero %u neg %u width0 %u wide %u drawn %u skipped %u whole %u\n", n_cases, st_zero, st_neg, st_none, st_wide, st_drawn, st_skipped, n_whole);
    FT_CHECK(n_bad == 0);
    FT_CHECK(st_zero > 300 && st_neg > 800 && st_none > 200 && st_wide > 300 && st_drawn > 5000 && st_skipped > 3000 && n_whole >= 200);
    for (f = F_NONE + 1; f < F_NFLAW; f++) {
        if (rej[f] < 3)
            fprintf(stderr, "Start_strip_digits_draw: the flawed model %d was rejected only %u times in %u runs\n", f, rej[f], flawruns[f]);
        FT_CHECK(rej[f] >= 3);
    }
    printf("Start_strip_digits_draw: %u rows + %u cases; %u far-store controls; flawed models rejected:", nrows, n_cases, n_far);
    for (f = F_NONE + 1; f < F_NFLAW; f++)
        printf(" %u/%u", rej[f], flawruns[f]);
    printf("\n");
    fm_load(&saved);
}
