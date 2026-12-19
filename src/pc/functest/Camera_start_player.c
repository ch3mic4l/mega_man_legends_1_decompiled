/* DATA-OK: test fixtures, not game data. The hex literals are RAM offsets of the symbols and expected values derived by hand from the asm. */
/* Equivalence test of `Camera_start_player` (src/main/game_80037534.c, 348 bytes): the camera's start on the player. The asm is Camera_start_player.s of the matching build's split; no argument:
 *
 *   - D_800A3959 = 2, the byte Camera_blend_ticks = 0x40; the 16 bytes Camera_follow_position..AF go to Camera_eye_target; Camera_follow_distance = Camera_move_destination_distance = 0x200; D_800A39B4 = 0x96; Camera_move_destination_pitch = 0x30; D_800A3961 = 0xFC;
 *   - a = Camera_yaw & 0xFFF; Camera_move_start_distance = the word D_800A3964; Camera_move_start_pitch = the word D_800A396C; Player_camera_probe_mode = 0; Camera_move_start_yaw = a;
 *   - the target: D_800A39E0 = (s16) Player_work_pos, D_800A39E4 = (s16) D_800B51C6 - 0x96, D_800A39E8 = (s16) D_800B51C8 (three words; D_800A39EC is not written);
 *   - y = ((s16) D_800B5206 + 0x800) & 0xFFF, Camera_move_destination_yaw = y; then, with y < a: if (y - (a - 0x1000)) < (a - y) the word Camera_move_destination_yaw = y + 0x1000; with y >= a: if (a - (y - 0x1000)) < (y - a) the word
 *     Camera_move_start_yaw = a + 0x1000.
 *
 * Expectations: (1) literal rows (hand-derived: the inputs and the stores that result; near, far, equal, and exactly half a turn apart, 0x800, where the asm's strict slt leaves both words alone); the complete image (whole RAM and scratchpad) equals the entry image plus exactly those stores, for the C and for
 * `model()` (the asm in its order of access, written from the listing); (2) the model against the C on seeded random cases; (3) the far-store controls; (4) the flawed models (`F_*`), each rejected on
 * at least three runs. The cases cover the three outcomes (counted). Synthetic data in `ps1ram`; no callee. */
#include "chain.h"
#include "fullmem.h"
#include "wraps.h"

#include "memmap.h"
#include "actorhelpers.h"

#include <stdint.h>
#include <stdlib.h>

#define B59 0x000A3959u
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
#define G2C 0x00097D2Cu /* Camera_follow_distance */
#define F55FD 0x000B55FDu
#define PX 0x000B51C4u
#define PY 0x000B51C6u
#define PZ 0x000B51C8u
#define TURN 0x000B5206u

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

enum { F_NONE, F_NOHALF, F_NOMASK, F_NOWRAP98, F_NOWRAP80, F_SWAPW, F_SUB95, F_B59, F_B61, F_W9C, F_NOCOPY, F_SWAP7C, F_ZRAW, F_G2C, F_W94, F_YU16, F_LEHALF, F_NFLAW };
static int flaw;
#define FL(n) (flaw == (n))

typedef struct {
    unsigned wrap98, wrap80, plain;
} Stat;

static void model(Stat *st) {
    u8 *r = ps1ram;
    s32 a, y, d;
    u32 v64, v6c;

    r[B59] = FL(F_B59) ? 1 : 2;
    r[B62] = 0x40;
    if (!FL(F_NOCOPY))
        memcpy(r + VC0, r + VA0, 16);
    wr32(G2C, FL(F_G2C) ? 0x1FF : 0x200);
    wr32(W94, FL(F_W94) ? 0x190 : 0x200);
    v64 = rd32(W64);
    wr32(WB4, 0x96);
    wr32(W9C, FL(F_W9C) ? 0x2F : 0x30);
    r[B61] = FL(F_B61) ? 0x08 : 0xFC;
    a = (s32)(rd32(W68) & (FL(F_NOMASK) ? 0xFFFFu : 0xFFFu));
    wr32(W7C, v64);
    v6c = rd32(W6C);
    wr32(VE0, (u32)rds16(PX));
    r[F55FD] = 0;
    wr32(W80, (u32)a);
    wr32(W84, FL(F_SWAP7C) ? v64 : v6c);
    wr32(VE0 + 4, (u32)(rds16(PY) - (FL(F_SUB95) ? 0x95 : 0x96)));
    wr32(VE0 + 8, FL(F_ZRAW) ? (u32)(u16)rds16(PZ) : (u32)rds16(PZ));
    y = (rds16(TURN) + (FL(F_NOHALF) ? 0 : 0x800)) & 0xFFF;
    if (FL(F_YU16))
        y = (s32)((u32)(rds16(TURN) + 0x800) & 0x7FFu);
    wr32(W98, (u32)y);
    if (y < a) {
        d = a - y;
        if (FL(F_LEHALF) ? (y - (a - 0x1000)) <= d : (y - (a - 0x1000)) < d) {
            if (!FL(F_NOWRAP98))
                wr32(FL(F_SWAPW) ? W80 : W98, (u32)(y + 0x1000));
            st->wrap98++;
        } else {
            st->plain++;
        }
        return;
    }
    d = y - a;
    if (FL(F_LEHALF) ? (a - (y - 0x1000)) <= d : (a - (y - 0x1000)) < d) {
        if (!FL(F_NOWRAP80))
            wr32(W80, (u32)(a + 0x1000));
        st->wrap80++;
    } else {
        st->plain++;
    }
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
    Camera_start_player();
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
    Pk set[14];
    Pk want[20];
} Row;

#define B1(o, v) {o, 1, v}
#define W4(o, v) {o, 4, v}
#define H2(o, v) {o, 2, (u32)(v) & 0xFFFFu}

/* common stores: the defaults, the copy of the 16 bytes A0.. to C0.., the words from the inputs */
#define COMMON(w64, w6c, a, va)                                                                                                                                              \
    B1(B59, 2), B1(B62, 0x40), W4(VC0, va), W4(VC0 + 4, va + 1), W4(VC0 + 8, va + 2), W4(VC0 + 12, va + 3), W4(G2C, 0x200), W4(W94, 0x200), W4(WB4, 0x96), W4(W9C, 0x30), B1(B61, 0xFC), \
        W4(W7C, w64), W4(W84, w6c), B1(F55FD, 0)

static const Row rows[] = {
    /* y = (0x100 + 0x800) = 0x900 > a = 0x200: a - (y - 0x1000) = 0x200 + 0x700 = 0x900 < y - a = 0x700? no: 0x900 < 0x700 false, plain */
    {"y above a, near",
     {W4(W64, 0x111), W4(W6C, 0x222), W4(W68, 0xABC00200), H2(PX, 100), H2(PY, -300), H2(PZ, 7), H2(TURN, 0x100), W4(VA0, 0xA0), W4(VA0 + 4, 0xA1), W4(VA0 + 8, 0xA2), W4(VA0 + 12, 0xA3)},
     {COMMON(0x111, 0x222, 0x200, 0xA0), W4(W80, 0x200), W4(W98, 0x900), W4(VE0, 100), W4(VE0 + 4, (u32)(-300 - 0x96)), W4(VE0 + 8, 7)}},
    /* y = 0xF00, a = 0x100: a - (y - 0x1000) = 0x100 + 0x100 = 0x200 < y - a = 0xE00: wraps, a = 0x1100 */
    {"y above a, far: a wraps",
     {W4(W64, 5), W4(W6C, 6), W4(W68, 0x100), H2(PX, -1), H2(PY, 0), H2(PZ, -2), H2(TURN, 0x700), W4(VA0, 0xB0), W4(VA0 + 4, 0xB1), W4(VA0 + 8, 0xB2), W4(VA0 + 12, 0xB3)},
     {COMMON(5, 6, 0x100, 0xB0), W4(W80, 0x1100), W4(W98, 0xF00), W4(VE0, 0xFFFFFFFFu), W4(VE0 + 4, (u32)(0 - 0x96)), W4(VE0 + 8, 0xFFFFFFFEu)}},
    /* y = 0x100, a = 0xF00: y - (a - 0x1000) = 0x100 + 0x100 = 0x200 < a - y = 0xE00: wraps, W98 = 0x1100 */
    {"y below a, far: y wraps",
     {W4(W64, 7), W4(W6C, 8), W4(W68, 0x5F00), H2(PX, 3), H2(PY, 0x7FFF), H2(PZ, -0x8000), H2(TURN, 0xF900), W4(VA0, 0xC0), W4(VA0 + 4, 0xC1), W4(VA0 + 8, 0xC2), W4(VA0 + 12, 0xC3)},
     {COMMON(7, 8, 0xF00, 0xC0), W4(W80, 0xF00), W4(W98, 0x1100), W4(VE0, 3), W4(VE0 + 4, (u32)(0x7FFF - 0x96)), W4(VE0 + 8, 0xFFFF8000u)}},
    /* y = 0x600, a = 0x700: y - (a - 0x1000) = 0x600 + 0x900 = 0xF00 < a - y = 0x100? no: plain */
    {"y below a, near",
     {W4(W64, 9), W4(W6C, 10), W4(W68, 0x700), H2(PX, 0), H2(PY, 0x96), H2(PZ, 0), H2(TURN, 0xFE00), W4(VA0, 0xD0), W4(VA0 + 4, 0xD1), W4(VA0 + 8, 0xD2), W4(VA0 + 12, 0xD3)},
     {COMMON(9, 10, 0x700, 0xD0), W4(W80, 0x700), W4(W98, 0x600), W4(VE0, 0), W4(VE0 + 4, 0), W4(VE0 + 8, 0)}},
    /* y == a: the else path; a - (y - 0x1000) = 0x1000 < 0 false: plain */
    {"y equals a",
     {W4(W64, 11), W4(W6C, 12), W4(W68, 0x400), H2(PX, 1), H2(PY, 2), H2(PZ, 3), H2(TURN, 0xFC00), W4(VA0, 0xE0), W4(VA0 + 4, 0xE1), W4(VA0 + 8, 0xE2), W4(VA0 + 12, 0xE3)},
     {COMMON(11, 12, 0x400, 0xE0), W4(W80, 0x400), W4(W98, 0x400), W4(VE0, 1), W4(VE0 + 4, (u32)(2 - 0x96)), W4(VE0 + 8, 3)}},
    /* exactly half a turn apart (0x800): the asm's slt is strict, so neither word wraps (a `<=` would wrap one) */
    /* a = 0, y = 0x800: a - (y - 0x1000) = 0x800 < y - a = 0x800 is false: plain, W80 stays 0, W98 = 0x800 */
    {"half a turn, y above a",
     {W4(W64, 0x31), W4(W6C, 0x32), W4(W68, 0xABC00000), H2(PX, 4), H2(PY, 5), H2(PZ, 6), H2(TURN, 0), W4(VA0, 0xF0), W4(VA0 + 4, 0xF1), W4(VA0 + 8, 0xF2), W4(VA0 + 12, 0xF3)},
     {COMMON(0x31, 0x32, 0, 0xF0), W4(W80, 0), W4(W98, 0x800), W4(VE0, 4), W4(VE0 + 4, (u32)(5 - 0x96)), W4(VE0 + 8, 6)}},
    /* a = 0x800, y = (0x800 + 0x800) & 0xFFF = 0: y - (a - 0x1000) = 0x800 < a - y = 0x800 is false: plain, W80 = 0x800, W98 = 0 */
    {"half a turn, y below a",
     {W4(W64, 0x33), W4(W6C, 0x34), W4(W68, 0x800), H2(PX, 7), H2(PY, 8), H2(PZ, 9), H2(TURN, 0x800), W4(VA0, 0xF4), W4(VA0 + 4, 0xF5), W4(VA0 + 8, 0xF6), W4(VA0 + 12, 0xF7)},
     {COMMON(0x33, 0x34, 0x800, 0xF4), W4(W80, 0x800), W4(W98, 0), W4(VE0, 7), W4(VE0 + 4, (u32)(8 - 0x96)), W4(VE0 + 8, 9)}},
    /* the same with a non-zero a: a = 0x123, y = 0x923 (turn 0x123); a = 0x923, y = 0x123 (turn -0x6DD) */
    {"half a turn, y above a (0x123)",
     {W4(W64, 0x35), W4(W6C, 0x36), W4(W68, 0x123), H2(PX, 10), H2(PY, 11), H2(PZ, 12), H2(TURN, 0x123), W4(VA0, 0xF8), W4(VA0 + 4, 0xF9), W4(VA0 + 8, 0xFA), W4(VA0 + 12, 0xFB)},
     {COMMON(0x35, 0x36, 0x123, 0xF8), W4(W80, 0x123), W4(W98, 0x923), W4(VE0, 10), W4(VE0 + 4, (u32)(11 - 0x96)), W4(VE0 + 8, 12)}},
    {"half a turn, y below a (0x923)",
     {W4(W64, 0x37), W4(W6C, 0x38), W4(W68, 0x923), H2(PX, 13), H2(PY, 14), H2(PZ, 15), H2(TURN, 0xF923), W4(VA0, 0xFC), W4(VA0 + 4, 0xFD), W4(VA0 + 8, 0xFE), W4(VA0 + 12, 0xFF)},
     {COMMON(0x37, 0x38, 0x923, 0xFC), W4(W80, 0x923), W4(W98, 0x123), W4(VE0, 13), W4(VE0 + 4, (u32)(14 - 0x96)), W4(VE0 + 8, 15)}},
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
        fprintf(stderr, "Camera_start_player: row %u (%s) failed\n", idx + 1, r->name);
    }
    FT_CHECK(ok);
    count_far();
    for (f = F_NONE + 1; f < F_NFLAW; f++)
        run_flawed(f);
    return ok;
}

/* ---- the random cases ---- */
static void run_case(void) {
    static Stat st;
    int ok, f, i;

    fm_load(&im_base);
    for (i = 0; i < 4; i++)
        wr32(VA0 + 4 * i, rng());
    wr32(W64, rng());
    wr32(W68, rng());
    wr32(W6C, rng());
    for (i = 0; i < 2; i++) {
        ps1ram[PX + 2 * i] = (u8)rng();
        ps1ram[PX + 2 * i + 1] = (u8)rng();
    }
    ps1ram[PZ] = (u8)rng();
    ps1ram[PZ + 1] = (u8)rng();
    ps1ram[TURN] = (u8)rng();
    ps1ram[TURN + 1] = (u8)rng();
    run_both(&st);
    ok = fm_equal(&im_c, &im_m);
    if (!ok) {
        fprintf(stderr, "Camera_start_player: random case %u: the C and the model differ\n", n_cases);
        (void)fm_cmp("random case", "the C", &im_m, &im_c);
        n_bad++;
    }
    FT_CHECK(ok);
    tot.wrap98 += st.wrap98;
    tot.wrap80 += st.wrap80;
    tot.plain += st.plain;
    if (n_cases % 8 == 0) {
        fm_copy(&im_want, &im_m);
        count_far();
    }
    for (f = F_NONE + 1; f < F_NFLAW; f++)
        run_flawed(f);
    n_cases++;
}

void functest_Camera_start_player(void) {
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
    ch_seed(0x39E50u);
    for (i = 0; i < 6000; i++)
        run_case();
    if (getenv("FT_COUNTS") != NULL)
        fprintf(stderr, "80039E50 counts: cases %u wrap98 %u wrap80 %u plain %u\n", n_cases, tot.wrap98, tot.wrap80, tot.plain);
    FT_CHECK(n_bad == 0);
    FT_CHECK(tot.wrap98 > 500 && tot.wrap80 > 500 && tot.plain > 500);
    FT_CHECK(n_far > 700 && n_far_ok == n_far);
    for (f = F_NONE + 1; f < F_NFLAW; f++) {
        if (rej[f] < 3)
            fprintf(stderr, "Camera_start_player: the flawed model %d was rejected only %u times in %u runs\n", f, rej[f], flawruns[f]);
        FT_CHECK(rej[f] >= 3);
    }
    printf("Camera_start_player: %u rows + %u cases; %u far-store controls (all rejected); flawed models rejected:", nrows, n_cases, n_far);
    for (f = F_NONE + 1; f < F_NFLAW; f++)
        printf(" %u/%u", rej[f], flawruns[f]);
    printf("\n");
    fm_load(&saved);
}
