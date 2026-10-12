/* DATA-OK: test fixtures, not game data. The hex literals are RAM offsets of the symbols and expected values derived by hand from the asm. */
/* Equivalence test of the FUNCTIONAL `func_80039630` (src/main/game_80037534.c, 440 bytes): the camera's start-up on a new target. The asm is func_80039630.s of the matching build's split;
 * a0 (arg0) is copied to a2 first, a1 is never read:
 *
 *   - lock byte D_800A395E (lbu) nonzero: the word D_800A396C = arg0 and nothing else;
 *   - else D_800A3959 (lbu) nonzero: nothing; else with s = D_800A3960 (lbu):
 *   - s == 0: v1 = the word D_800A3964 and a0 = the word D_800A396C are loaded first; the byte D_800A3962 = 0x40; D_80097D2C = 0x200; D_800A397C = the old D_800A3964; D_800A3984 = the old D_800A396C;
 *     the 16 bytes D_800A39A0..AF go to D_800A39C0 (two word pairs); D_800A3994 = 0x190; D_800A399C = arg0; the same 16 bytes go to D_800A39E0; then y = (s16) D_800B51C6 loaded, D_800A39B4 = 0xD2,
 *     v1 = the word D_800A3968, D_800A39E4 = y - 0xD2 (a word, of the value just copied over: it replaces the copied word), D_800A3960 = 3, D_800A3961 = 0xF8 (-8), D_800A3998 = D_800A3980 = D_800A3968;
 *   - s == 3: D_800A396C = D_800A399C = arg0; with the signed byte D_800A3962 (lb) <= 0: x = (s16) D_800B51C4, D_800B51C8 and the word D_800A39B4 and y = (s16) D_800B51C6 are loaded, D_800A39A0 = x,
 *     D_800A39A8 = z and D_800A39A4 = y - D_800A39B4 (words, signed halfwords);
 *   - any other s: nothing.
 *
 * Expectations: (1) literal rows (hand-derived: the inputs and the stores that result); the complete image (whole RAM and scratchpad) equals the entry image plus exactly those stores, for the C
 * and for `model()` (the asm in its order of access, written from the listing); (2) the model against the C on seeded random cases; (3) the far-store controls; (4) the flawed models (`F_*`), each
 * rejected on at least three runs. The cases cover every branch (counted). Synthetic data in `ps1ram`; no callee. */
#include "chain.h"
#include "fullmem.h"
#include "wraps.h"

#include "memmap.h"

#include <stdint.h>
#include <stdlib.h>

void func_80039630(s32 arg0, s32 arg1);

#define LOCK 0x000A395Eu  /* D_800A395E */
#define HOLD 0x000A3959u  /* D_800A3959 */
#define STATE 0x000A3960u /* D_800A3960 */
#define B61 0x000A3961u
#define B62 0x000A3962u
#define W64 0x000A3964u
#define W68 0x000A3968u
#define W6C 0x000A396Cu
#define W7C 0x000A397Cu
#define W80 0x000A3980u
#define W84 0x000A3984u
#define W94 0x000A3994u
#define W98 0x000A3998u
#define W9C 0x000A399Cu
#define VA0 0x000A39A0u
#define WB4 0x000A39B4u
#define VC0 0x000A39C0u
#define VE0 0x000A39E0u
#define DIST 0x00097D2Cu /* D_80097D2C */
#define PX 0x000B51C4u
#define PY 0x000B51C6u
#define PZ 0x000B51C8u

static u32 rd32(u32 off) {
    u32 v;

    memcpy(&v, ps1ram + off, 4);
    return v;
}
static void wr32(u32 off, u32 v) {
    memcpy(ps1ram + off, &v, 4);
}
static s32 rds16(u32 off) {
    return (s32)(s16)(ps1ram[off] | (ps1ram[off + 1] << 8));
}

enum { F_NONE, F_LOCK_MORE, F_SWAP, F_B4OLD, F_STATE2, F_SIGN, F_YRAW, F_UNSIGNED, F_COPYE0, F_NOSUB, F_NFLAW };
static int flaw;
#define FL(n) (flaw == (n))

typedef struct {
    unsigned lock, hold, init, st3, st3pos, st3follow, other;
} Stat;

static void model(Stat *st, s32 arg0) {
    u8 *r = ps1ram;
    u32 a0, v1, y;
    s32 b62;

    if (r[LOCK] != 0) {
        st->lock++;
        wr32(W6C, (u32)arg0);
        if (FL(F_LOCK_MORE))
            wr32(W9C, (u32)arg0);
        return;
    }
    if (r[HOLD] != 0) {
        st->hold++;
        return;
    }
    if (r[STATE] == 0) {
        st->init++;
        v1 = rd32(W64);
        a0 = rd32(W6C);
        r[B62] = 0x40;
        wr32(DIST, 0x200);
        wr32(W7C, FL(F_SWAP) ? a0 : v1);
        wr32(W84, FL(F_SWAP) ? v1 : a0);
        memcpy(r + VC0, r + VA0, 16);
        wr32(W94, 0x190);
        wr32(W9C, (u32)arg0);
        if (!FL(F_COPYE0))
            memcpy(r + VE0, r + VA0, 16);
        y = (u32)(FL(F_YRAW) ? (s32)(u16)rds16(PY) : rds16(PY));
        wr32(WB4, FL(F_B4OLD) ? rd32(WB4) : 0xD2);
        v1 = rd32(W68);
        wr32(VE0 + 4, FL(F_NOSUB) ? y : y - 0xD2);
        r[STATE] = 3;
        r[B61] = 0xF8;
        wr32(W98, v1);
        wr32(W80, v1);
        return;
    }
    if (FL(F_STATE2) ? r[STATE] != 2 : r[STATE] != 3) {
        st->other++;
        return;
    }
    st->st3++;
    b62 = (s32)(s8)r[B62];
    wr32(W6C, (u32)arg0);
    wr32(W9C, (u32)arg0);
    if (FL(F_UNSIGNED) ? (u8)b62 == 0 : FL(F_SIGN) ? b62 < 0 : b62 <= 0) {
        st->st3pos++;
        y = (u32)rds16(PY);
        v1 = rd32(WB4);
        wr32(VA0, (u32)rds16(PX));
        wr32(VA0 + 8, (u32)rds16(PZ));
        wr32(VA0 + 4, y - v1);
    } else {
        st->st3follow++;
    }
}

/* ---- running both ---- */
static FmImg im_base, im_entry, im_c, im_m, im_want, im_f;
static unsigned fx_fail, rej[F_NFLAW], flawruns[F_NFLAW], n_far, n_far_ok, n_cases, n_bad;
static Stat tot;

static void run_both(Stat *st, s32 arg0, s32 arg1) {
    fm_save(&im_entry);
    flaw = F_NONE;
    memset(st, 0, sizeof(*st));
    model(st, arg0);
    fm_save(&im_m);
    fm_load(&im_entry);
    func_80039630(arg0, arg1);
    fm_save(&im_c);
    fm_load(&im_entry);
}

static void run_flawed(int f, s32 arg0) {
    Stat junk;

    flaw = f;
    memset(&junk, 0, sizeof(junk));
    model(&junk, arg0);
    flaw = F_NONE;
    fm_save(&im_f);
    fm_load(&im_entry);
    flawruns[f]++;
    if (!fm_equal(&im_f, &im_c))
        rej[f]++;
}

static void count_far(void) {
    n_far_ok += (unsigned)fm_far_controls(&im_want, &im_c, &im_m, &n_far);
}

/* ---- the literal rows ---- */
typedef struct {
    u32 off, size, val;
} Pk;
typedef struct {
    const char *name;
    s32 arg0;
    Pk set[12];
    Pk want[20];
} Row;

#define B1(o, v) {o, 1, v}
#define W4(o, v) {o, 4, v}
#define H2(o, v) {o, 2, (u32)(v) & 0xFFFFu}

static const Row rows[] = {
    {"lock", 0x1234, {B1(LOCK, 1), B1(HOLD, 0), B1(STATE, 0), W4(W6C, 7), W4(W9C, 8)}, {W4(W6C, 0x1234)}},
    {"lock, state 3", -5, {B1(LOCK, 0x80), B1(STATE, 3), B1(B62, 0), W4(W6C, 7)}, {W4(W6C, 0xFFFFFFFBu)}},
    {"hold", 0x55, {B1(LOCK, 0), B1(HOLD, 0xFF), B1(STATE, 0), W4(W6C, 7)}, {}},
    {"start-up",
     0x4321,
     {B1(LOCK, 0), B1(HOLD, 0), B1(STATE, 0), W4(W64, 0x111), W4(W6C, 0x222), W4(W68, 0x333), H2(PY, -300), W4(VA0, 0xA0), W4(VA0 + 4, 0xA4), W4(VA0 + 8, 0xA8), W4(VA0 + 12, 0xAC)},
     {B1(B62, 0x40), W4(DIST, 0x200), W4(W7C, 0x111), W4(W84, 0x222), W4(VC0, 0xA0), W4(VC0 + 4, 0xA4), W4(VC0 + 8, 0xA8), W4(VC0 + 12, 0xAC), W4(W94, 0x190), W4(W9C, 0x4321),
      W4(VE0, 0xA0), W4(VE0 + 8, 0xA8), W4(VE0 + 12, 0xAC), W4(WB4, 0xD2), W4(VE0 + 4, (u32)(-300 - 0xD2)), B1(STATE, 3), B1(B61, 0xF8), W4(W98, 0x333), W4(W80, 0x333)}},
    {"state 3, follow",
     9,
     {B1(LOCK, 0), B1(HOLD, 0), B1(STATE, 3), B1(B62, 0x40), W4(W6C, 1), W4(W9C, 2), W4(VA0, 0x77)},
     {W4(W6C, 9), W4(W9C, 9)}},
    {"state 3, p <= 0",
     -2,
     {B1(LOCK, 0), B1(HOLD, 0), B1(STATE, 3), B1(B62, 0xFF), W4(WB4, 0x96), H2(PX, -7), H2(PY, 500), H2(PZ, 0x7FFF)},
     {W4(W6C, 0xFFFFFFFEu), W4(W9C, 0xFFFFFFFEu), W4(VA0, 0xFFFFFFF9u), W4(VA0 + 8, 0x7FFF), W4(VA0 + 4, 500 - 0x96)}},
    {"state 3, p == 0", 3, {B1(LOCK, 0), B1(HOLD, 0), B1(STATE, 3), B1(B62, 0), W4(WB4, 0x10), H2(PX, 0x1234), H2(PY, 0x10), H2(PZ, -1)},
     {W4(W6C, 3), W4(W9C, 3), W4(VA0, 0x1234), W4(VA0 + 8, 0xFFFFFFFFu), W4(VA0 + 4, 0)}},
    {"other state", 3, {B1(LOCK, 0), B1(HOLD, 0), B1(STATE, 2), B1(B62, 0), W4(W6C, 1)}, {}},
    {"other state 4", 3, {B1(LOCK, 0), B1(HOLD, 0), B1(STATE, 4), B1(B62, 0), W4(W6C, 1)}, {}},
};

static void apply_img(FmImg *im, const Pk *k) {
    u32 b;

    for (b = 0; b < k->size; b++)
        im->ram[k->off + b] = (u8)(k->val >> (8 * b));
}

static int row_run(const Row *r, unsigned idx) {
    static Stat st;
    unsigned k;
    int ok, f;

    fm_load(&im_base);
    for (k = 0; k < sizeof(r->set) / sizeof(r->set[0]); k++)
        if (r->set[k].size != 0) {
            FmImg *dummy = NULL;
            u32 b;

            (void)dummy;
            for (b = 0; b < r->set[k].size; b++)
                ps1ram[r->set[k].off + b] = (u8)(r->set[k].val >> (8 * b));
        }
    run_both(&st, r->arg0, 0x15E);
    fm_copy(&im_want, &im_entry);
    for (k = 0; k < sizeof(r->want) / sizeof(r->want[0]); k++)
        if (r->want[k].size != 0)
            apply_img(&im_want, &r->want[k]);
    ok = !fm_cmp(r->name, "the C", &im_want, &im_c) && !fm_cmp(r->name, "the model", &im_want, &im_m);
    if (!ok) {
        fx_fail++;
        fprintf(stderr, "func_80039630: row %u (%s) failed\n", idx + 1, r->name);
    }
    FT_CHECK(ok);
    count_far();
    for (f = F_NONE + 1; f < F_NFLAW; f++)
        run_flawed(f, r->arg0);
    return ok;
}

/* ---- the random cases ---- */
static u8 pickb(const u8 *set, unsigned n) {
    return rng() % 4 == 0 ? (u8)rng() : set[rng() % n];
}

static void run_case(void) {
    static Stat st;
    static const u8 flagset[] = {0, 0, 1, 0xFF, 0x80};
    static const u8 stateset[] = {0, 0, 3, 3, 1, 2, 4, 0xFF};
    static const u8 b62set[] = {0, 1, 0xFF, 0x7F, 0x80, 0x40};
    s32 arg0 = rng() % 3 == 0 ? rnd(-9, 9) : (s32)rng();
    int ok, f, i;

    fm_load(&im_base);
    ps1ram[LOCK] = rng() % 6 == 0 ? pickb(flagset, 5) | 1 : 0;
    ps1ram[HOLD] = rng() % 5 == 0 ? pickb(flagset, 5) | 1 : 0;
    ps1ram[STATE] = pickb(stateset, 8);
    ps1ram[B62] = pickb(b62set, 6);
    for (i = 0; i < 4; i++)
        wr32(VA0 + 4 * i, rng());
    wr32(WB4, rng() % 3 ? rng() : (u32)rnd(-0x200, 0x200));
    wr32(W64, rng());
    wr32(W68, rng());
    wr32(W6C, rng());
    wr32(W9C, rng());
    ps1ram[PX] = (u8)rng();
    ps1ram[PX + 1] = (u8)rng();
    ps1ram[PY] = (u8)rng();
    ps1ram[PY + 1] = (u8)rng();
    ps1ram[PZ] = (u8)rng();
    ps1ram[PZ + 1] = (u8)rng();
    run_both(&st, arg0, (s32)rng());
    ok = fm_equal(&im_c, &im_m);
    if (!ok) {
        fprintf(stderr, "func_80039630: random case %u: the C and the model differ\n", n_cases);
        (void)fm_cmp("random case", "the C", &im_m, &im_c);
        n_bad++;
    }
    FT_CHECK(ok);
    tot.lock += st.lock;
    tot.hold += st.hold;
    tot.init += st.init;
    tot.st3 += st.st3;
    tot.st3pos += st.st3pos;
    tot.st3follow += st.st3follow;
    tot.other += st.other;
    if (n_cases % 8 == 0) {
        fm_copy(&im_want, &im_m);
        count_far();
    }
    for (f = F_NONE + 1; f < F_NFLAW; f++)
        run_flawed(f, arg0);
    n_cases++;
}

void functest_func_80039630(void) {
    static FmImg saved;
    unsigned i, nrows = (unsigned)(sizeof(rows) / sizeof(rows[0]));
    int f;

    fm_save(&saved);
    fm_pattern();
    fm_save(&im_base);
    for (i = 0; i < nrows; i++)
        row_run(&rows[i], i);
    FT_CHECK(fx_fail == 0);
    FT_CHECK(n_far == 2 * nrows && n_far_ok == n_far);
    ch_seed(0x39630u);
    for (i = 0; i < 6000; i++)
        run_case();
    if (getenv("FT_COUNTS") != NULL)
        fprintf(stderr, "80039630 counts: cases %u lock %u hold %u init %u st3 %u st3pos %u st3follow %u other %u\n", n_cases, tot.lock, tot.hold, tot.init, tot.st3, tot.st3pos, tot.st3follow, tot.other);
    FT_CHECK(n_bad == 0);
    FT_CHECK(tot.lock > 300 && tot.hold > 300 && tot.init > 300 && tot.st3 > 300 && tot.st3pos > 100 && tot.st3follow > 100 && tot.other > 300);
    FT_CHECK(n_far > 700 && n_far_ok == n_far);
    for (f = F_NONE + 1; f < F_NFLAW; f++) {
        if (rej[f] < 3)
            fprintf(stderr, "func_80039630: the flawed model %d was rejected only %u times in %u runs\n", f, rej[f], flawruns[f]);
        FT_CHECK(rej[f] >= 3);
    }
    printf("func_80039630: %u rows + %u cases; %u far-store controls (all rejected); flawed models rejected:", nrows, n_cases, n_far);
    for (f = F_NONE + 1; f < F_NFLAW; f++)
        printf(" %u/%u", rej[f], flawruns[f]);
    printf("\n");
    fm_load(&saved);
}
