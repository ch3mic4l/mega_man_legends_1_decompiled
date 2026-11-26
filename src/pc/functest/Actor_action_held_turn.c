/* DATA-OK: test fixtures, not game data. The hex literals are record offsets and expected values derived by hand from the asm. */
/* Equivalence test of `Actor_action_held_turn` (FAKEMATCH(D12) since m7-mainfake1; restored from m7-userpath27 r1, dropped at the MATCHING promotion of 2026-11-11; src/main/game_8003BE40.c,
 * 248 bytes): action 4's handler of an actor record. The asm is Actor_action_held_turn.s of the matching build's split;
 * a0 = rec; s2/s1 hold the turn step:
 *
 *   - v0 = the byte +0xA and a1 = the halfword +0x11C (held) loaded first; v0 == 0: +0xA = 1, the halfword +0xB6 = 0, the byte +0x44D = 0;
 *   - the halfword +0x134 & held != 0: s2 = 2, s1 = 0x20, else s2 = 4, s1 = 0x48;
 *   - t = the signed byte +0x174; t & 0xC0 == 0: w = +0x128 and +0x12A (halfwords) ORed, held & (w | w2) == (w | w2) -> pick 0, else pick 0xD (two branches, one test of w & held, the same result: the
 *     two identical arms of the D12 device; the test counts both and rejects a model that changes either one alone, F_ARML / F_ARMR);
 *     else t & 0x80 -> 0x60, else 0x40;
 *   - Actor_anim_request(rec, pick, 0, 0), then Actor_turn_accel_from_input(rec, s2, s1).
 * Both callees are C in the same unit (FUNCTEST_DOUBLES in tools/pc/configure_pc.py): pc_functest's wrappers (wraps.c) run the observers (ft_obs_pre/ft_obs_post) and, with ft_skip_Actor_anim_request and
 * ft_skip_Actor_turn_accel_from_input set, nothing else. The observer logs the call (which of the two, the four arguments) and the record's first 0x460 bytes at the call (so the order of the stores to +0xA, +0xB6,
 * +0x44D and the calls is observed).
 *
 * Expectations: (1) literal rows (entry fields, the calls, the fields that change; hand-derived): the complete image (whole RAM and scratchpad) equals the entry image plus exactly those
 * stores, for the C and for `model()` (the asm in its order of access), and the call log is literal; (2) the model against the C on seeded random cases (images and logs); (3) the far-store
 * controls; (4) the flawed models (`F_*`), each rejected on at least three runs. The cases cover every branch (counted). */
#include "chain.h"
#include "fullmem.h"
#include "wraps.h"

#include "memmap.h"
#include "actorhelpers.h"

#include <stdint.h>
#include <stdlib.h>


#define REC CH_REC
#define WIN 0x460u
#define MAXEV 2

typedef struct {
    int n;
    int fn[MAXEV];
    long long a[MAXEV][4];
    u8 rec[MAXEV][WIN];
} Log;
static Log lg;

static void obs_pre(int fn, long long a[4]) {
    if ((fn != FTO_41DDC && fn != FTO_42044) || lg.n >= MAXEV)
        return;
    lg.fn[lg.n] = fn;
    memcpy(lg.a[lg.n], a, sizeof(lg.a[0]));
    lg.a[lg.n][0] = (long long)((u8 *)(intptr_t)a[0] - ps1ram);
    memcpy(lg.rec[lg.n], ps1ram + REC, WIN);
    lg.n++;
}
static void obs_post(int fn) {
    (void)fn;
}

static u32 r16u(u32 off) {
    return rd16u(ps1ram + REC + off);
}
static void w16(u32 off, u32 v) {
    wr16(ps1ram + REC, (s32)off, v);
}
static u8 r8(u32 off) {
    return ps1ram[REC + off];
}
static void w8(u32 off, u32 v) {
    ps1ram[REC + off] = (u8)v;
}

enum { F_NONE, F_ALWAYS, F_A2, F_NO44D, F_NOB6, F_BOTHW, F_BOTHAND, F_SWAPCALLS, F_BIT40, F_OFF136, F_PICKSWAP, F_STEP, F_C0, F_ARML, F_ARMR, F_NFLAW };
static int flaw;
#define FL(n) (flaw == (n))

typedef struct {
    unsigned first, again, step_a, step_b, c0, p60, p40, p0, pd, wmatch, pd_left, pd_right;
} Stat;

static void call_anim(u8 *rec, int pick) {
    Actor_anim_request(rec, (u8)pick, 0, 0);
}
static void call_step(u8 *rec, int a, int b) {
    (void)Actor_turn_accel_from_input(rec, a, b);
}

static void model(Stat *st) {
    u8 *rec = ps1ram + REC;
    u32 v0 = r8(0xA), held = r16u(0x11C), a, b, w, both;
    s32 t;
    int pick;

    if (FL(F_ALWAYS) ? 1 : v0 == 0) {
        st->first++;
        w8(0xA, FL(F_A2) ? 2 : v0 + 1);
        if (!FL(F_NOB6))
            w16(0xB6, 0);
        if (!FL(F_NO44D))
            w8(0x44D, 0);
    } else {
        st->again++;
    }
    if ((r16u(FL(F_OFF136) ? 0x136 : 0x134) & held) != 0) {
        st->step_a++;
        a = 2;
        b = 0x20;
    } else {
        st->step_b++;
        a = 4;
        b = 0x48;
    }
    if (FL(F_STEP)) {
        u32 s = a;

        a = b;
        b = s;
    }
    t = (s8)r8(0x174);
    if (FL(F_C0) ? (t & 0x80) == 0 : FL(F_BIT40) ? (t & 0x40) == 0 : (t & 0xC0) == 0) {
        st->c0++;
        w = r16u(0x128);
        both = FL(F_BOTHW) ? w : w | r16u(0x12A);
        if (FL(F_BOTHAND) ? (held & both) != 0 : (held & both) == both) {
            st->wmatch++;
            pick = FL(F_PICKSWAP) ? 0xD : 0;
            st->p0++;
        } else if ((held & w) != 0) { /* the first of the two identical arms (beqz not taken) */
            pick = FL(F_PICKSWAP) ? 0 : FL(F_ARML) ? 0xC : 0xD;
            st->pd++;
            st->pd_left++;
        } else { /* the second arm (beqz taken) */
            pick = FL(F_PICKSWAP) ? 0 : FL(F_ARMR) ? 0xC : 0xD;
            st->pd++;
            st->pd_right++;
        }
    } else if ((t & 0x80) != 0) {
        st->p60++;
        pick = 0x60;
    } else {
        st->p40++;
        pick = 0x40;
    }
    if (FL(F_SWAPCALLS)) {
        call_step(rec, (int)a, (int)b);
        call_anim(rec, pick);
    } else {
        call_anim(rec, pick);
        call_step(rec, (int)a, (int)b);
    }
}

/* ---- running both ---- */
static FmImg im_base, im_entry, im_c, im_m, im_want, im_f;
static Log log_c, log_m, log_f;
static unsigned fx_fail, rej[F_NFLAW], flawruns[F_NFLAW], n_far, n_far_ok, n_cases, n_bad;
static Stat tot;

static void run_both(Stat *st) {
    fm_save(&im_entry);
    flaw = F_NONE;
    memset(&lg, 0, sizeof(lg));
    memset(st, 0, sizeof(*st));
    model(st);
    log_m = lg;
    fm_save(&im_m);
    fm_load(&im_entry);
    memset(&lg, 0, sizeof(lg));
    Actor_action_held_turn(ps1ram + REC);
    log_c = lg;
    fm_save(&im_c);
    fm_load(&im_entry);
}

static void run_flawed(int f) {
    Stat junk;

    flaw = f;
    memset(&lg, 0, sizeof(lg));
    memset(&junk, 0, sizeof(junk));
    model(&junk);
    log_f = lg;
    flaw = F_NONE;
    fm_save(&im_f);
    fm_load(&im_entry);
    flawruns[f]++;
    if (!fm_equal(&im_f, &im_c) || memcmp(&log_f, &log_c, sizeof(Log)) != 0)
        rej[f]++;
}

/* ---- the literal rows ---- */
typedef struct {
    u32 off, size, val;
} Pk; /* a byte or halfword of the record */
typedef struct {
    const char *name;
    Pk set[10];
    long long pick, a, b; /* the arguments of the two calls */
    Pk want[4];           /* the changes */
    u32 at0xA, at44D, atB6; /* the record's +0xA, +0x44D, +0xB6 at the first call */
} Row;

#define B1(o, v) {o, 1, v}
#define H2(o, v) {o, 2, (u32)(v) & 0xFFFFu}

static const Row rows[] = {
    {"first, bit shared, no 0xC0, both words held",
     {B1(0xA, 0), H2(0xB6, 0x1234), B1(0x44D, 7), H2(0x11C, 0x0F), H2(0x134, 0x01), B1(0x174, 0x03), H2(0x128, 0x05), H2(0x12A, 0x0A)},
     0, 2, 0x20, {B1(0xA, 1), H2(0xB6, 0), B1(0x44D, 0)}, 1, 0, 0},
    {"again, no bit, no 0xC0, words not held",
     {B1(0xA, 3), H2(0xB6, 0x1234), B1(0x44D, 7), H2(0x11C, 0x04), H2(0x134, 0x01), B1(0x174, 0x00), H2(0x128, 0x05), H2(0x12A, 0x0A)},
     0xD, 4, 0x48, {}, 3, 7, 0x1234},
    {"again, the second word only held (the second 0xD arm)",
     {B1(0xA, 4), H2(0xB6, 0x2468), H2(0x11C, 0x02), H2(0x134, 0x01), B1(0x174, 0x3F), H2(0x128, 0x01), H2(0x12A, 0x02), B1(0x44D, 5)},
     0xD, 4, 0x48, {}, 4, 5, 0x2468},
    {"again, w held only in part",
     {B1(0xA, 0xFF), H2(0xB6, 0x4321), H2(0x11C, 0x01), H2(0x134, 0x80), B1(0x174, 0x3F), H2(0x128, 0x01), H2(0x12A, 0x02), B1(0x44D, 9)},
     0xD, 4, 0x48, {}, 0xFF, 9, 0x4321},
    {"0x40 set", {B1(0xA, 1), H2(0xB6, 0x55), B1(0x44D, 0x66), H2(0x11C, 0x8000), H2(0x134, 0x8000), B1(0x174, 0x40), H2(0x128, 0x0), H2(0x12A, 0x0)}, 0x40, 2, 0x20, {}, 1, 0x66, 0x55},
    {"0x80 set (negative byte)", {B1(0xA, 1), H2(0xB6, 0x77), B1(0x44D, 0x88), H2(0x11C, 0), H2(0x134, 0xFFFF), B1(0x174, 0x80), H2(0x128, 0x0), H2(0x12A, 0x0)}, 0x60, 4, 0x48, {}, 1, 0x88, 0x77},
    {"0xC0 set", {B1(0xA, 0), H2(0xB6, 0x99), B1(0x44D, 0xAA), H2(0x11C, 0xFFFF), H2(0x134, 0x0001), B1(0x174, 0xC1), H2(0x128, 0x0), H2(0x12A, 0x0)}, 0x60, 2, 0x20,
     {B1(0xA, 1), H2(0xB6, 0), B1(0x44D, 0)}, 1, 0, 0},
    {"no words: the empty set is held", {B1(0xA, 2), H2(0xB6, 0xBB), B1(0x44D, 0xCC), H2(0x11C, 0x0000), H2(0x134, 0x0000), B1(0x174, 0x00), H2(0x128, 0x0), H2(0x12A, 0x0)}, 0, 4, 0x48, {}, 2, 0xCC, 0xBB},
};

static void count_far(void) {
    n_far_ok += (unsigned)fm_far_controls(&im_want, &im_c, &im_m, &n_far);
}

static void put(FmImg *im, const Pk *k) {
    u32 b;

    for (b = 0; b < k->size; b++)
        im->ram[REC + k->off + b] = (u8)(k->val >> (8 * b));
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
                w8(r->set[k].off + b, r->set[k].val >> (8 * b));
        }
    run_both(&st);
    fm_copy(&im_want, &im_entry);
    for (k = 0; k < sizeof(r->want) / sizeof(r->want[0]); k++)
        if (r->want[k].size != 0)
            put(&im_want, &r->want[k]);
    ok = !fm_cmp(r->name, "the C", &im_want, &im_c) && !fm_cmp(r->name, "the model", &im_want, &im_m);
    ok = ok && log_c.n == 2 && log_m.n == 2;
    if (ok) {
        ok = log_c.fn[0] == FTO_41DDC && log_c.fn[1] == FTO_42044;
        ok = ok && log_c.a[0][0] == (long long)REC && log_c.a[0][1] == r->pick && log_c.a[0][2] == 0 && log_c.a[0][3] == 0;
        ok = ok && log_c.a[1][0] == (long long)REC && log_c.a[1][1] == r->a && log_c.a[1][2] == r->b;
        ok = ok && log_c.rec[0][0xA] == r->at0xA && log_c.rec[0][0x44D] == r->at44D && rd16u(log_c.rec[0] + 0xB6) == r->atB6;
    }
    ok = ok && memcmp(&log_c, &log_m, sizeof(Log)) == 0;
    if (!ok) {
        fx_fail++;
        fprintf(stderr, "Actor_action_held_turn: row %u (%s) failed\n", idx + 1, r->name);
    }
    FT_CHECK(ok);
    FT_CHECK(fi_control(im_want.ram + REC, im_c.ram + REC, im_m.ram + REC, WIN));
    count_far();
    for (f = F_NONE + 1; f < F_NFLAW; f++)
        run_flawed(f);
    return ok;
}

/* ---- the random cases ---- */
static u32 pick16(void) {
    u32 t = rng() % 6;

    return t == 0 ? 0 : t == 1 ? 0xFFFF : t == 2 ? (1u << (rng() % 16)) : rng() & 0xFFFF;
}

static void run_case(void) {
    static Stat st;
    static const u8 b174[] = {0x00, 0x3F, 0x40, 0x80, 0xC0, 0xFF, 0x41, 0x81};
    int ok, f;
    u32 held = pick16(), w = pick16(), w2 = pick16();

    fm_load(&im_base);
    w8(0xA, rng() % 3 == 0 ? 0 : (u8)rng());
    w16(0xB6, rng() & 0xFFFF);
    w8(0x44D, (u8)rng());
    w16(0x11C, held);
    w16(0x134, rng() % 3 == 0 ? held : pick16());
    w8(0x174, rng() % 4 == 0 ? (u8)rng() : b174[rng() % 8]);
    if (rng() % 3 == 0) { /* the words are held: held contains both */
        w = held & pick16();
        w2 = held & pick16();
    }
    if (rng() % 4 == 0) {
        w = w2 = 0;
    }
    w16(0x128, w);
    w16(0x12A, w2);
    w16(0x136, rng() & 0xFFFF);
    run_both(&st);
    ok = fm_equal(&im_c, &im_m) && memcmp(&log_c, &log_m, sizeof(Log)) == 0;
    if (!ok) {
        fprintf(stderr, "Actor_action_held_turn: random case %u: the C and the model differ\n", n_cases);
        (void)fm_cmp("random case", "the C", &im_m, &im_c);
        n_bad++;
    }
    FT_CHECK(ok);
    tot.first += st.first;
    tot.again += st.again;
    tot.step_a += st.step_a;
    tot.step_b += st.step_b;
    tot.c0 += st.c0;
    tot.p60 += st.p60;
    tot.p40 += st.p40;
    tot.p0 += st.p0;
    tot.pd += st.pd;
    tot.wmatch += st.wmatch;
    tot.pd_left += st.pd_left;
    tot.pd_right += st.pd_right;
    if (n_cases % 8 == 0) {
        fm_copy(&im_want, &im_m);
        count_far();
    }
    for (f = F_NONE + 1; f < F_NFLAW; f++)
        run_flawed(f);
    n_cases++;
}

void functest_Actor_action_held_turn(void) {
    static FmImg saved;
    unsigned i, nrows = (unsigned)(sizeof(rows) / sizeof(rows[0]));
    int f;

    fm_save(&saved);
    fm_pattern();
    fm_save(&im_base);
    ft_obs_pre = obs_pre;
    ft_obs_post = obs_post;
    ft_skip_Actor_anim_request = 1;
    ft_skip_Actor_turn_accel_from_input = 1;
    for (i = 0; i < nrows; i++)
        row_run(&rows[i], i);
    FT_CHECK(fx_fail == 0);
    FT_CHECK(n_far == 2 * nrows && n_far_ok == n_far);
    ch_seed(0x3D6DCu); /* the seed of the address-named test, kept */
    for (i = 0; i < 6000; i++)
        run_case();
    if (getenv("FT_COUNTS") != NULL)
        fprintf(stderr, "Actor_action_held_turn counts: cases %u first %u again %u step_a %u step_b %u c0 %u p60 %u p40 %u p0 %u pd %u (left %u right %u) wmatch %u\n", n_cases, tot.first, tot.again, tot.step_a,
                tot.step_b, tot.c0, tot.p60, tot.p40, tot.p0, tot.pd, tot.pd_left, tot.pd_right, tot.wmatch);
    FT_CHECK(n_bad == 0);
    FT_CHECK(tot.first > 500 && tot.again > 500 && tot.step_a > 500 && tot.step_b > 500 && tot.c0 > 500 && tot.p60 > 300 && tot.p40 > 300 && tot.p0 > 300 && tot.pd > 300 && tot.pd_left > 100 &&
             tot.pd_right > 100);
    FT_CHECK(n_far > 700 && n_far_ok == n_far);
    for (f = F_NONE + 1; f < F_NFLAW; f++) {
        if (rej[f] < 3)
            fprintf(stderr, "Actor_action_held_turn: the flawed model %d was rejected only %u times in %u runs\n", f, rej[f], flawruns[f]);
        FT_CHECK(rej[f] >= 3);
    }
    printf("Actor_action_held_turn: %u rows + %u cases; %u far-store controls (all rejected); flawed models rejected:", nrows, n_cases, n_far);
    for (f = F_NONE + 1; f < F_NFLAW; f++)
        printf(" %u/%u", rej[f], flawruns[f]);
    printf("\n");
    ft_obs_pre = NULL;
    ft_obs_post = NULL;
    ft_skip_Actor_anim_request = 0;
    ft_skip_Actor_turn_accel_from_input = 0;
    fm_load(&saved);
}
