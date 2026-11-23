/* DATA-OK: test fixtures, not game data. The hex literals are record offsets and expected values derived by hand from the asm. */
/* Equivalence test of `Actor_turn_heading` (MATCHING since m7-swfix21; src/main/game_8003BE40.c, 156 bytes): turn the heading of an actor record towards its bearing. The asm is Actor_turn_heading.s of the
 * matching build's split; a0 = rec, a1 = turn (the heading minus the bearing), a2 = flag:
 *
 *   - mag = |turn| (negu of a negative); mag < 0x80 (slti, signed): v = the halfword +0x10A (loaded first), +0xB4 = 0, +0x56 = v, and with flag != 0
 *     Actor_anim_request(rec, 0, 0, 0);
 *   - else: v = turn > 0 ? -0x80 : 0x80 -> the halfword +0xB4, with flag != 0 Actor_anim_request(rec, 0xD, 0, 0), then +0x56 = +0x56 + +0xB4, both READ AFTER the call (halfword store).
 * Actor_anim_request is C in the same unit: pc_functest's wrapper (wraps.c, FUNCTEST_DOUBLES) runs the observers (ft_obs_pre/ft_obs_post) and, with ft_skip_Actor_anim_request set, nothing else. The
 * observer logs the four arguments and the record's 0x200 bytes at the call (so the order of the +0xB4 store and the call is observed). The production callee writes only +0xAC, +0xAD and +0xA4, never +0xB4 or +0x56, and the
 * compiler knows it (same unit), so the asm's re-read of both after the call equals the stored values: a scribble of them by the double is outside the callee's contract and is not tested.
 *
 * Expectations: (1) literal rows (entry fields, the call, the fields that change; hand-derived): the complete image (whole RAM and scratchpad) equals the entry image plus exactly those
 * stores, for the C and for `model()` (the asm in its order of access), and the call log is literal; (2) the model against the C on seeded random cases (images and logs); (3) the far-store
 * controls; (4) the flawed models (`F_*`), each rejected on at least three runs. The cases cover every branch (counted).
 * The domain of turn: its one caller, Actor_action_aim_target, passes the difference of two halfwords (|turn| <= 0xFFFF), so turn is never -0x80000000. That value is left out:
 * the asm's negu leaves it negative (a snap), but the MATCHING C's `turn < 0 ? -turn : turn` is folded to an abs by the host compiler even with -fwrapv, which
 * treats it as large (a move); since m7-swfix21. */
#include "chain.h"
#include "fullmem.h"
#include "wraps.h"

#include "memmap.h"
#include "actorhelpers.h"

#include <stdint.h>
#include <stdlib.h>

#define TMIN (-0x7FFFFFFF - 1)


#define REC CH_REC
#define WIN 0x200u
#define MAXEV 4

typedef struct {
    int n;
    long long a[MAXEV][4];
    u8 rec[MAXEV][WIN];
} Log;
static Log lg;

static s32 r16(u32 off) {
    return rd16s(ps1ram + REC + off);
}
static void w16(u32 off, s32 v) {
    wr16(ps1ram + REC, (s32)off, (u32)v);
}

static void obs_pre(int fn, long long a[4]) {
    if (fn != FTO_41DDC || lg.n >= MAXEV)
        return;
    memcpy(lg.a[lg.n], a, sizeof(lg.a[0]));
    lg.a[lg.n][0] = (long long)((u8 *)(intptr_t)a[0] - ps1ram);
    memcpy(lg.rec[lg.n], ps1ram + REC, WIN);
    lg.n++;
}
static void obs_post(int fn) {
    (void)fn;
}

enum { F_NONE, F_THR, F_SIGN, F_FLAG0, F_ANIM, F_B4_KEEP, F_HEAD, F_NOABS, F_CALL_FIRST, F_FLAG_SNAP, F_NFLAW };
static int flaw;
#define FL(n) (flaw == (n))

typedef struct {
    unsigned snap, move, pos, neg, callsnap, callmove, noflag, edge, lowhead;
} Stat;

static void call(u8 *rec, int anim) {
    Actor_anim_request(rec, (u8)anim, 0, 0);
}

static void model(Stat *st, s32 turn, s32 flag) {
    u8 *rec = ps1ram + REC;
    s32 mag = turn;
    s32 v;

    if (!FL(F_NOABS) && mag < 0)
        mag = (s32)(0u - (u32)mag);
    if (FL(F_THR) ? mag <= 0x80 : mag < 0x80) {
        st->snap++;
        v = r16(0x10A);
        if (!FL(F_B4_KEEP))
            w16(0xB4, 0);
        if (!FL(F_HEAD))
            w16(0x56, v);
        if (FL(F_FLAG_SNAP) ? 1 : flag != 0) {
            st->callsnap++;
            call(rec, 0);
        } else {
            st->noflag++;
        }
    } else {
        st->move++;
        if (FL(F_SIGN) ? turn < 0 : turn > 0) {
            st->pos++;
            v = -0x80;
        } else {
            st->neg++;
            v = 0x80;
        }
        if (FL(F_CALL_FIRST) && flag != 0)
            call(rec, 0xD);
        w16(0xB4, v);
        if (!FL(F_CALL_FIRST) && (FL(F_FLAG0) ? 1 : flag != 0)) {
            st->callmove++;
            call(rec, FL(F_ANIM) ? 0xC : 0xD);
        } else if (!flag) {
            st->noflag++;
        }
        w16(0x56, r16(0x56) + r16(0xB4));
    }
    if (turn == TMIN || turn == 0x7FFFFFFF || turn == 0x80 || turn == -0x80 || turn == 0x7F || turn == -0x7F)
        st->edge++;
    if (r16(0x10A) < 0)
        st->lowhead++;
}

/* ---- running both ---- */
static FmImg im_base, im_entry, im_c, im_m, im_want, im_f;
static Log log_c, log_m, log_f;
static unsigned fx_fail, rej[F_NFLAW], flawruns[F_NFLAW], n_far, n_far_ok, n_cases, n_bad;
static Stat tot;

static void run_both(Stat *st, s32 turn, s32 flag) {
    fm_save(&im_entry);
    flaw = F_NONE;
    memset(&lg, 0, sizeof(lg));
    memset(st, 0, sizeof(*st));
    model(st, turn, flag);
    log_m = lg;
    fm_save(&im_m);
    fm_load(&im_entry);
    memset(&lg, 0, sizeof(lg));
    Actor_turn_heading(ps1ram + REC, turn, flag);
    log_c = lg;
    fm_save(&im_c);
    fm_load(&im_entry);
}

static void run_flawed(int f, s32 turn, s32 flag) {
    Stat junk;

    flaw = f;
    memset(&lg, 0, sizeof(lg));
    memset(&junk, 0, sizeof(junk));
    model(&junk, turn, flag);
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
    u32 off;
    u32 val;
} Pk; /* a halfword of the record */
typedef struct {
    const char *name;
    s32 turn, flag;
    Pk set[4];
    int ncalls;
    long long anim;
    u32 cb4, c56; /* the record's +0xB4 and +0x56 at the call */
    Pk want[3];
} Row;

static const Row rows[] = {
    /* snap: |turn| = 0x7F: +0xB4 = 0, +0x56 = +0x10A, no call without the flag */
    {"snap, no flag", 0x7F, 0, {{0x10A, 0x123}, {0x56, 0x456}, {0xB4, 0x77}}, 0, 0, 0, 0, {{0xB4, 0}, {0x56, 0x123}}},
    {"snap negative, flag", -0x7F, 1, {{0x10A, 0xFE00}, {0x56, 0x456}, {0xB4, 0x77}}, 1, 0, 0, 0xFE00, {{0xB4, 0}, {0x56, 0xFE00}}},
    {"snap, turn 0", 0, 5, {{0x10A, 0x80}, {0x56, 0x90}, {0xB4, 0x1}}, 1, 0, 0, 0x80, {{0xB4, 0}, {0x56, 0x80}}},
    /* move: |turn| = 0x80: step -0x80 for a positive turn, 0x80 for a negative one, +0x56 + step */
    {"move, positive, no flag", 0x80, 0, {{0x56, 0x400}, {0xB4, 0x11}}, 0, 0, 0, 0, {{0xB4, 0xFF80}, {0x56, 0x380}}},
    {"move, negative, flag", -0x80, 2, {{0x56, 0x400}, {0xB4, 0x11}}, 1, 0xD, 0x80, 0x400, {{0xB4, 0x80}, {0x56, 0x480}}},
    {"move wraps", 0x7FF, 1, {{0x56, 0x20}, {0xB4, 0}}, 1, 0xD, 0xFF80, 0x20, {{0xB4, 0xFF80}, {0x56, 0xFFA0}}},
    {"turn min of the domain", -0xFFFF, 1, {{0x10A, 0x222}, {0x56, 0x333}, {0xB4, 0x44}}, 1, 0xD, 0x80, 0x333, {{0xB4, 0x80}, {0x56, 0x3B3}}},
    {"turn max", 0x7FFFFFFF, 0, {{0x56, 0x1}, {0xB4, 0}}, 0, 0, 0, 0, {{0xB4, 0xFF80}, {0x56, 0xFF81}}},
};

static void count_far(void) {
    n_far_ok += (unsigned)fm_far_controls(&im_want, &im_c, &im_m, &n_far);
}

static int row_run(const Row *r, unsigned idx) {
    static Stat st;
    unsigned k;
    int ok, f;

    fm_load(&im_base);
    for (k = 0; k < sizeof(r->set) / sizeof(r->set[0]); k++)
        if (r->set[k].off != 0)
            w16(r->set[k].off, (s32)r->set[k].val);
    run_both(&st, r->turn, r->flag);
    fm_copy(&im_want, &im_entry);
    for (k = 0; k < sizeof(r->want) / sizeof(r->want[0]); k++)
        if (r->want[k].off != 0) {
            im_want.ram[REC + r->want[k].off] = (u8)r->want[k].val;
            im_want.ram[REC + r->want[k].off + 1] = (u8)(r->want[k].val >> 8);
        }
    ok = !fm_cmp(r->name, "the C", &im_want, &im_c) && !fm_cmp(r->name, "the model", &im_want, &im_m);
    ok = ok && log_c.n == r->ncalls && log_m.n == r->ncalls;
    if (ok && r->ncalls == 1) {
        ok = log_c.a[0][0] == (long long)REC && log_c.a[0][1] == r->anim && log_c.a[0][2] == 0 && log_c.a[0][3] == 0;
        ok = ok && rd16u(log_c.rec[0] + 0xB4) == r->cb4 && rd16u(log_c.rec[0] + 0x56) == r->c56;
    }
    ok = ok && memcmp(&log_c, &log_m, sizeof(Log)) == 0;
    if (!ok) {
        fx_fail++;
        fprintf(stderr, "Actor_turn_heading: row %u (%s) failed\n", idx + 1, r->name);
    }
    FT_CHECK(ok);
    FT_CHECK(fi_control(im_want.ram + REC, im_c.ram + REC, im_m.ram + REC, WIN));
    count_far();
    for (f = F_NONE + 1; f < F_NFLAW; f++)
        run_flawed(f, r->turn, r->flag);
    return ok;
}

/* ---- the random cases ---- */
static void run_case(void) {
    static Stat st;
    static const s32 edge[] = {0, 1, -1, 0x7F, -0x7F, 0x80, -0x80, 0x81, -0x81, 0x7FF, -0x7FF, 0x800, -0x800, 0x7FFFFFFF, -0xFFFF, (TMIN + 1)};
    u32 t = rng() % 8;
    s32 turn = t < 3 ? edge[rng() % (sizeof(edge) / sizeof(edge[0]))] : t < 5 ? rnd(-0x200, 0x200) : t == 5 ? rnd(-0x900, 0x900) : (s32)rng();
    s32 flag = rng() % 3 == 0 ? 0 : rng() % 2 ? 1 : (s32)rng();
    int ok, f;

    if (turn == TMIN) /* outside the domain (the header) */
        turn = TMIN + 1;

    fm_load(&im_base);
    w16(0x56, (s32)(rng() & 0xFFFF) - 0x8000);
    w16(0x10A, (s32)(rng() & 0xFFFF) - 0x8000);
    w16(0xB4, (s32)(rng() & 0xFFFF) - 0x8000);
    run_both(&st, turn, flag);
    ok = fm_equal(&im_c, &im_m) && memcmp(&log_c, &log_m, sizeof(Log)) == 0;
    if (!ok) {
        fprintf(stderr, "Actor_turn_heading: random case %u (turn %d flag %d): the C and the model differ\n", n_cases, turn, flag);
        (void)fm_cmp("random case", "the C", &im_m, &im_c);
        n_bad++;
    }
    FT_CHECK(ok);
    tot.snap += st.snap;
    tot.move += st.move;
    tot.pos += st.pos;
    tot.neg += st.neg;
    tot.callsnap += st.callsnap;
    tot.callmove += st.callmove;
    tot.noflag += st.noflag;
    tot.edge += st.edge;
    tot.lowhead += st.lowhead;
    if (n_cases % 8 == 0) {
        fm_copy(&im_want, &im_m);
        count_far();
    }
    for (f = F_NONE + 1; f < F_NFLAW; f++)
        run_flawed(f, turn, flag);
    n_cases++;
}

void functest_Actor_turn_heading(void) {
    static FmImg saved;
    unsigned i, nrows = (unsigned)(sizeof(rows) / sizeof(rows[0]));
    int f;

    fm_save(&saved);
    fm_pattern();
    fm_save(&im_base);
    ft_obs_pre = obs_pre;
    ft_obs_post = obs_post;
    ft_skip_Actor_anim_request = 1;
    for (i = 0; i < nrows; i++)
        row_run(&rows[i], i);
    FT_CHECK(fx_fail == 0);
    FT_CHECK(n_far == 2 * nrows && n_far_ok == n_far);
    ch_seed(0x3F188u);
    for (i = 0; i < 6000; i++)
        run_case();
    if (getenv("FT_COUNTS") != NULL)
        fprintf(stderr, "8003F188 counts: cases %u snap %u move %u pos %u neg %u callsnap %u callmove %u noflag %u edge %u lowhead %u\n", n_cases, tot.snap, tot.move, tot.pos, tot.neg,
                tot.callsnap, tot.callmove, tot.noflag, tot.edge, tot.lowhead);
    FT_CHECK(n_bad == 0);
    FT_CHECK(tot.snap > 500 && tot.move > 500 && tot.pos > 500 && tot.neg > 500 && tot.callsnap > 300 && tot.callmove > 300 && tot.noflag > 300 && tot.edge > 300 && tot.lowhead > 300);
    FT_CHECK(n_far > 700 && n_far_ok == n_far);
    for (f = F_NONE + 1; f < F_NFLAW; f++) {
        if (rej[f] < 3)
            fprintf(stderr, "Actor_turn_heading: the flawed model %d was rejected only %u times in %u runs\n", f, rej[f], flawruns[f]);
        FT_CHECK(rej[f] >= 3);
    }
    printf("Actor_turn_heading: %u rows + %u cases; %u far-store controls (all rejected); flawed models rejected:", nrows, n_cases, n_far);
    for (f = F_NONE + 1; f < F_NFLAW; f++)
        printf(" %u/%u", rej[f], flawruns[f]);
    printf("\n");
    ft_obs_pre = NULL;
    ft_obs_post = NULL;
    ft_skip_Actor_anim_request = 0;
    fm_load(&saved);
}
