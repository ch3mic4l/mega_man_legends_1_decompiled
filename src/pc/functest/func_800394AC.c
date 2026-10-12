/* DATA-OK: test fixtures, not game data. The hex literals are RAM offsets of the symbols and expected values derived by hand from the asm. */
/* Equivalence test of the FUNCTIONAL `func_800394AC` (src/main/game_80037534.c, 316 bytes): the camera's turn-around. The asm is func_800394AC.s of the matching build's split; no argument:
 *
 *   - s = D_800A3960 (lbu) nonzero: b = D_800A3962 (lbu, unsigned), then the words D_800A3964 and D_800A396C are loaded; the byte D_800A3962 = 0x40 - b; D_800A397C = the old D_800A3964;
 *     D_800A3984 = the old D_800A396C; the 16 bytes D_800A39A0..AF go to D_800A39C0 (two word pairs); D_800A3994 = 0x200; D_800A399C = 0x30; the same 16 bytes go to D_800A39E0; then
 *     y = (s16) D_800B51C6 loaded, D_800A39B4 = 0x96, v = the word D_800A3968, D_800A3960 = 0, D_800A39E4 = y - 0x96 (a word, of the value just copied over: it replaces the copied word),
 *     D_800A3961 = 0xF8 (-8), D_800A3998 = D_800A3980 = v;
 *   - s == 0: D_800A396C = 0x30, D_800A3964 = 0x200, the byte D_800A3962 = 0 and nothing else.
 *
 * Expectations: (1) literal rows (hand-derived: the inputs and the stores that result); the complete image (whole RAM and scratchpad) equals the entry image plus exactly those stores, for the C
 * and for `model()` (the asm in its order of access, written from the listing); (2) the model against the C on seeded random cases; (3) the far-store controls; (4) the flawed models (`F_*`), each
 * rejected on at least three runs. The cases cover both branches (counted). Synthetic data in `ps1ram`; no callee. */
#include "chain.h"
#include "fullmem.h"
#include "wraps.h"

#include "memmap.h"
#include "actorhelpers.h"

#include <stdint.h>
#include <stdlib.h>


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
#define PY 0x000B51C6u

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

enum { F_NONE, F_SWAP, F_NOSUB, F_COPYC0, F_COPYE0, F_STATEKEEP, F_YRAW, F_SUBOFF, F_W94, F_W9C, F_B61, F_W98, F_W80, F_IDLE6C, F_IDLE64, F_IDLE62, F_NFLAW };
static int flaw;
#define FL(n) (flaw == (n))

typedef struct {
    unsigned turn, idle;
} Stat;

static void model(Stat *st) {
    u8 *r = ps1ram;
    u32 a0, a1, v1, y;

    if (r[STATE] != 0) {
        st->turn++;
        v1 = r[B62]; /* unsigned or signed makes no difference to the stored byte */
        a0 = rd32(W64);
        a1 = rd32(W6C);
        r[B62] = FL(F_NOSUB) ? 0x40 : (u8)(0x40 - v1);
        wr32(W7C, FL(F_SWAP) ? a1 : a0);
        wr32(W84, FL(F_SWAP) ? a0 : a1);
        if (!FL(F_COPYC0))
            memcpy(r + VC0, r + VA0, 16);
        wr32(W94, FL(F_W94) ? 0x190 : 0x200);
        wr32(W9C, FL(F_W9C) ? 0x2F : 0x30);
        if (!FL(F_COPYE0))
            memcpy(r + VE0, r + VA0, 16);
        y = (u32)(FL(F_YRAW) ? (s32)(u16)rds16(PY) : rds16(PY));
        wr32(WB4, 0x96);
        v1 = rd32(W68);
        if (!FL(F_STATEKEEP))
            r[STATE] = 0;
        wr32(VE0 + 4, y - (FL(F_SUBOFF) ? 0x95u : 0x96u));
        r[B61] = FL(F_B61) ? 0x08 : 0xF8;
        if (!FL(F_W98))
            wr32(W98, v1);
        if (!FL(F_W80))
            wr32(W80, v1);
        return;
    }
    st->idle++;
    wr32(W6C, FL(F_IDLE6C) ? 0x31 : 0x30);
    wr32(W64, FL(F_IDLE64) ? 0x201 : 0x200);
    r[B62] = FL(F_IDLE62) ? 1 : 0;
}

/* ---- running both ---- */
static FmImg im_base, im_entry, im_c, im_m, im_want, im_f;
static unsigned fx_fail, rej[F_NFLAW], flawruns[F_NFLAW], n_far, n_far_ok, n_cases, n_bad;
static Stat tot;

static void run_both(Stat *st) {
    fm_save(&im_entry);
    flaw = F_NONE;
    memset(st, 0, sizeof(*st));
    model(st);
    fm_save(&im_m);
    fm_load(&im_entry);
    func_800394AC();
    fm_save(&im_c);
    fm_load(&im_entry);
}

static void run_flawed(int f) {
    Stat junk;

    flaw = f;
    memset(&junk, 0, sizeof(junk));
    model(&junk);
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
    Pk set[12];
    Pk want[20];
} Row;

#define B1(o, v) {o, 1, v}
#define W4(o, v) {o, 4, v}
#define H2(o, v) {o, 2, (u32)(v) & 0xFFFFu}

static const Row rows[] = {
    {"turn",
     {B1(STATE, 3), B1(B62, 0x10), W4(W64, 0x111), W4(W6C, 0x222), W4(W68, 0x333), H2(PY, -300), W4(VA0, 0xA0), W4(VA0 + 4, 0xA4), W4(VA0 + 8, 0xA8), W4(VA0 + 12, 0xAC)},
     {B1(B62, 0x30), W4(W7C, 0x111), W4(W84, 0x222), W4(VC0, 0xA0), W4(VC0 + 4, 0xA4), W4(VC0 + 8, 0xA8), W4(VC0 + 12, 0xAC), W4(W94, 0x200), W4(W9C, 0x30), W4(VE0, 0xA0), W4(VE0 + 8, 0xA8),
      W4(VE0 + 12, 0xAC), W4(WB4, 0x96), W4(VE0 + 4, (u32)(-300 - 0x96)), B1(STATE, 0), B1(B61, 0xF8), W4(W98, 0x333), W4(W80, 0x333)}},
    {"turn, byte 0x80 (unsigned)",
     {B1(STATE, 1), B1(B62, 0x80), W4(W64, 5), W4(W6C, 6), W4(W68, 7), H2(PY, 0x7FFF), W4(VA0, 80), W4(VA0 + 4, 80+1), W4(VA0 + 8, 80+2), W4(VA0 + 12, 80+3)},
     {B1(B62, 0xC0), W4(W7C, 5), W4(W84, 6), W4(VC0, 80), W4(VC0 + 4, 80+1), W4(VC0 + 8, 80+2), W4(VC0 + 12, 80+3), W4(W94, 0x200), W4(W9C, 0x30), W4(VE0, 80), W4(VE0 + 8, 80+2), W4(VE0 + 12, 80+3), W4(WB4, 0x96), W4(VE0 + 4, (u32)(0x7FFF - 0x96)), B1(STATE, 0), B1(B61, 0xF8), W4(W98, 7), W4(W80, 7)}},
    {"turn, byte 0xFF",
     {B1(STATE, 255), B1(B62, 0xFF), W4(W64, 4096), W4(W6C, 8192), W4(W68, 12288), H2(PY, -0x8000), W4(VA0, 96), W4(VA0 + 4, 96+1), W4(VA0 + 8, 96+2), W4(VA0 + 12, 96+3)},
     {B1(B62, 0x41), W4(W7C, 4096), W4(W84, 8192), W4(VC0, 96), W4(VC0 + 4, 96+1), W4(VC0 + 8, 96+2), W4(VC0 + 12, 96+3), W4(W94, 0x200), W4(W9C, 0x30), W4(VE0, 96), W4(VE0 + 8, 96+2), W4(VE0 + 12, 96+3), W4(WB4, 0x96), W4(VE0 + 4, (u32)(-0x8000 - 0x96)), B1(STATE, 0), B1(B61, 0xF8), W4(W98, 12288), W4(W80, 12288)}},
    {"turn, byte 0x41",
     {B1(STATE, 2), B1(B62, 0x41), W4(W64, 57005), W4(W6C, 48879), W4(W68, 4660), H2(PY, 0), W4(VA0, 112), W4(VA0 + 4, 112+1), W4(VA0 + 8, 112+2), W4(VA0 + 12, 112+3)},
     {B1(B62, 0xFF), W4(W7C, 57005), W4(W84, 48879), W4(VC0, 112), W4(VC0 + 4, 112+1), W4(VC0 + 8, 112+2), W4(VC0 + 12, 112+3), W4(W94, 0x200), W4(W9C, 0x30), W4(VE0, 112), W4(VE0 + 8, 112+2), W4(VE0 + 12, 112+3), W4(WB4, 0x96), W4(VE0 + 4, (u32)(0 - 0x96)), B1(STATE, 0), B1(B61, 0xF8), W4(W98, 4660), W4(W80, 4660)}},
    {"turn, byte 0x40",
     {B1(STATE, 128), B1(B62, 0x40), W4(W64, 0), W4(W6C, 4294967295), W4(W68, 2147483648), H2(PY, 0x96), W4(VA0, 128), W4(VA0 + 4, 128+1), W4(VA0 + 8, 128+2), W4(VA0 + 12, 128+3)},
     {B1(B62, 0), W4(W7C, 0), W4(W84, 4294967295), W4(VC0, 128), W4(VC0 + 4, 128+1), W4(VC0 + 8, 128+2), W4(VC0 + 12, 128+3), W4(W94, 0x200), W4(W9C, 0x30), W4(VE0, 128), W4(VE0 + 8, 128+2), W4(VE0 + 12, 128+3), W4(WB4, 0x96), W4(VE0 + 4, (u32)(0x96 - 0x96)), B1(STATE, 0), B1(B61, 0xF8), W4(W98, 2147483648), W4(W80, 2147483648)}},
    {"idle", {B1(STATE, 0), B1(B62, 0x55), W4(W64, 1), W4(W6C, 2), W4(W68, 3)}, {W4(W6C, 0x30), W4(W64, 0x200), B1(B62, 0)}},
    {"idle, byte 0", {B1(STATE, 0), B1(B62, 0), W4(W64, 0x200), W4(W6C, 0x30)}, {}},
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
            u32 b;

            for (b = 0; b < r->set[k].size; b++)
                ps1ram[r->set[k].off + b] = (u8)(r->set[k].val >> (8 * b));
        }
    run_both(&st);
    fm_copy(&im_want, &im_entry);
    for (k = 0; k < sizeof(r->want) / sizeof(r->want[0]); k++)
        if (r->want[k].size != 0)
            apply_img(&im_want, &r->want[k]);
    ok = !fm_cmp(r->name, "the C", &im_want, &im_c) && !fm_cmp(r->name, "the model", &im_want, &im_m);
    if (!ok) {
        fx_fail++;
        fprintf(stderr, "func_800394AC: row %u (%s) failed\n", idx + 1, r->name);
    }
    FT_CHECK(ok);
    count_far();
    for (f = F_NONE + 1; f < F_NFLAW; f++)
        run_flawed(f);
    return ok;
}

/* ---- the random cases ---- */
static u8 pickb(const u8 *set, unsigned n) {
    return rng() % 4 == 0 ? (u8)rng() : set[rng() % n];
}

static void run_case(void) {
    static Stat st;
    static const u8 stateset[] = {0, 0, 3, 3, 1, 2, 4, 0xFF};
    static const u8 b62set[] = {0, 1, 0xFF, 0x7F, 0x80, 0x40, 0x41};
    int ok, f, i;

    fm_load(&im_base);
    ps1ram[STATE] = pickb(stateset, 8);
    ps1ram[B62] = pickb(b62set, 7);
    for (i = 0; i < 4; i++)
        wr32(VA0 + 4 * i, rng());
    wr32(W64, rng());
    wr32(W68, rng());
    wr32(W6C, rng());
    ps1ram[PY] = (u8)rng();
    ps1ram[PY + 1] = (u8)rng();
    run_both(&st);
    ok = fm_equal(&im_c, &im_m);
    if (!ok) {
        fprintf(stderr, "func_800394AC: random case %u: the C and the model differ\n", n_cases);
        (void)fm_cmp("random case", "the C", &im_m, &im_c);
        n_bad++;
    }
    FT_CHECK(ok);
    tot.turn += st.turn;
    tot.idle += st.idle;
    if (n_cases % 8 == 0) {
        fm_copy(&im_want, &im_m);
        count_far();
    }
    for (f = F_NONE + 1; f < F_NFLAW; f++)
        run_flawed(f);
    n_cases++;
}

void functest_func_800394AC(void) {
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
    ch_seed(0x394ACu);
    for (i = 0; i < 6000; i++)
        run_case();
    if (getenv("FT_COUNTS") != NULL)
        fprintf(stderr, "800394AC counts: cases %u turn %u idle %u\n", n_cases, tot.turn, tot.idle);
    FT_CHECK(n_bad == 0);
    FT_CHECK(tot.turn > 1000 && tot.idle > 1000);
    FT_CHECK(n_far > 700 && n_far_ok == n_far);
    for (f = F_NONE + 1; f < F_NFLAW; f++) {
        if (rej[f] < 3)
            fprintf(stderr, "func_800394AC: the flawed model %d was rejected only %u times in %u runs\n", f, rej[f], flawruns[f]);
        FT_CHECK(rej[f] >= 3);
    }
    printf("func_800394AC: %u rows + %u cases; %u far-store controls (all rejected); flawed models rejected:", nrows, n_cases, n_far);
    for (f = F_NONE + 1; f < F_NFLAW; f++)
        printf(" %u/%u", rej[f], flawruns[f]);
    printf("\n");
    fm_load(&saved);
}
