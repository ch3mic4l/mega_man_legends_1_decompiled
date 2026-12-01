/* DATA-OK: test fixtures, not game data. The hex literals are record offsets and expected values derived by hand from the asm. */
/* Equivalence test of `Actor_aim_turn_step` (src/main/game_8003BE40.c, 192 bytes): the R2 turn step of an actor record. The asm is Actor_aim_turn_step.s of the matching build's split;
 * a0 = rec, a1, a2 = the step and its limit, a3 = force:
 *
 *   - held = the halfword +0x11C, right = the halfword +0x12A | the halfword +0x12E, left = the halfword +0x128 | the halfword +0x12C (all zero-extended; the OR is a 32-bit word);
 *   - when (held & right) == 0 differs from (held & left) == 0 (exactly one of the two meets the buttons): result = Actor_turn_accel(rec, a1, a2, right), then with force != 0
 *     Actor_anim_request(rec, 0xD, 0, 0); return result;
 *   - else: with force != 0 Actor_anim_request(rec, 0, 0, 0); the halfword +0xB4 = 0 (after the call); return 0.
 * Actor_anim_request and Actor_turn_accel are C in the same unit: pc_functest's wrappers (wraps.c, FUNCTEST_DOUBLES) log the calls here (ft_obs_pre; ft_skip_Actor_anim_request, so nothing else runs)
 * and, for Actor_turn_accel, a hook that logs the four arguments and returns a scripted value (ft_hook_Actor_turn_accel). Both log the record's 0x200 bytes at the call (so the order of the
 * +0xB4 store and the calls is observed).
 *
 * Expectations: (1) literal rows (entry fields, the calls, the fields that change; hand-derived): the complete image (whole RAM and scratchpad) equals the entry image plus exactly those
 * stores, for the C and for `model()` (the asm in its order of access), the call log is literal and the result is the scripted one; (2) the model against the C on seeded random cases
 * (images, logs and results); (3) the far-store controls; (4) the flawed models (`F_*`), each rejected on at least three runs. The cases cover every branch (counted). */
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
#define MAXEV 3

enum { K_STEP = 1, K_ANIM }; /* Actor_turn_accel, Actor_anim_request */

typedef struct {
    int n;
    int kind[MAXEV];
    long long a[MAXEV][4];
    u8 rec[MAXEV][WIN];
    long long result;
} Log;
static Log lg;
static s32 scripted; /* what the Actor_turn_accel hook returns */

static s32 r16(u32 off) {
    return rd16s(ps1ram + REC + off);
}
static void w16(u32 off, s32 v) {
    wr16(ps1ram + REC, (s32)off, (u32)v);
}

static void log_call(int kind, long long a0, long long a1, long long a2, long long a3) {
    if (lg.n >= MAXEV)
        return;
    lg.kind[lg.n] = kind;
    lg.a[lg.n][0] = a0;
    lg.a[lg.n][1] = a1;
    lg.a[lg.n][2] = a2;
    lg.a[lg.n][3] = a3;
    memcpy(lg.rec[lg.n], ps1ram + REC, WIN);
    lg.n++;
}

static void obs_pre(int fn, long long a[4]) {
    if (fn != FTO_41DDC)
        return;
    log_call(K_ANIM, (long long)((u8 *)(intptr_t)a[0] - ps1ram), a[1], a[2], a[3]);
}
static void obs_post(int fn) {
    (void)fn;
}
static s32 hook_step(u8 *rec, s32 a1, s32 a2, s32 a3) {
    log_call(K_STEP, (long long)(rec - ps1ram), a1, a2, (long long)(u32)a3);
    return scripted;
}

enum { F_NONE, F_EQ, F_NO12E, F_NO12C, F_A3_12A, F_FORCE_THEN, F_ANIM_THEN, F_ANIM_ELSE, F_B4_KEEP, F_ORDER, F_RET_ELSE, F_FORCE_BIT0, F_B4_THEN, F_NFLAW };
static int flaw;
#define FL(n) (flaw == (n))

typedef struct {
    unsigned thenf, thenn, elsef, elsen, via12e, via12c, bothzero, bothmeet;
} Stat;

static void call_anim(u8 *rec, int anim) {
    log_call(K_ANIM, (long long)(rec - ps1ram), anim, 0, 0);
}

/* the asm in its order of access */
static s32 model(Stat *st, s32 a1, s32 a2, s32 force) {
    u8 *rec = ps1ram + REC;
    u32 w12a = (u32)r16(0x12A) & 0xFFFFu, w12e = (u32)r16(0x12E) & 0xFFFFu;
    u32 w128 = (u32)r16(0x128) & 0xFFFFu, w12c = (u32)r16(0x12C) & 0xFFFFu;
    u32 held = (u32)r16(0x11C) & 0xFFFFu;
    u32 right = FL(F_NO12E) ? w12a : (w12a | w12e);
    u32 left = FL(F_NO12C) ? w128 : (w128 | w12c);
    s32 result = 0;
    int differs = FL(F_EQ) ? (((held & right) == 0) == ((held & left) == 0)) : (((held & right) == 0) != ((held & left) == 0));
    int anim = FL(F_FORCE_BIT0) ? (force & 1) != 0 : force != 0;

    if (differs) {
        if (FL(F_ORDER) && anim)
            call_anim(rec, 0xD);
        log_call(K_STEP, (long long)(rec - ps1ram), a1, a2, FL(F_A3_12A) ? (long long)w12a : (long long)right);
        result = scripted;
        if (!FL(F_ORDER) && (FL(F_FORCE_THEN) || anim))
            call_anim(rec, FL(F_ANIM_THEN) ? 0xC : 0xD);
        if (FL(F_B4_THEN))
            w16(0xB4, 0);
        if (force != 0)
            st->thenf++;
        else
            st->thenn++;
        if ((held & w12a) == 0 && (held & w12e) != 0)
            st->via12e++;
        if ((held & w128) == 0 && (held & w12c) != 0)
            st->via12c++;
    } else {
        if (anim)
            call_anim(rec, FL(F_ANIM_ELSE) ? 1 : 0);
        if (!FL(F_B4_KEEP))
            w16(0xB4, 0);
        if (FL(F_RET_ELSE))
            result = 1;
        if (force != 0)
            st->elsef++;
        else
            st->elsen++;
        if ((held & right) == 0)
            st->bothzero++;
        else
            st->bothmeet++;
    }
    return result;
}

/* ---- running both ---- */
static FmImg im_base, im_entry, im_c, im_m, im_want, im_f;
static Log log_c, log_m, log_f;
static unsigned fx_fail, rej[F_NFLAW], flawruns[F_NFLAW], n_far, n_far_ok, n_cases, n_bad;
static Stat tot;

static void run_both(Stat *st, s32 a1, s32 a2, s32 force) {
    s32 res;

    fm_save(&im_entry);
    flaw = F_NONE;
    memset(&lg, 0, sizeof(lg));
    memset(st, 0, sizeof(*st));
    res = model(st, a1, a2, force);
    lg.result = res;
    log_m = lg;
    fm_save(&im_m);
    fm_load(&im_entry);
    memset(&lg, 0, sizeof(lg));
    res = Actor_aim_turn_step(ps1ram + REC, a1, a2, force);
    lg.result = res;
    log_c = lg;
    fm_save(&im_c);
    fm_load(&im_entry);
}

static void run_flawed(int f, s32 a1, s32 a2, s32 force) {
    Stat junk;

    flaw = f;
    memset(&lg, 0, sizeof(lg));
    memset(&junk, 0, sizeof(junk));
    lg.result = model(&junk, a1, a2, force);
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
    int kind;
    long long a1, a2, a3;
} Ev; /* an expected call: the record is REC; for K_ANIM a1 = the animation, a2 = a3 = 0 */
typedef struct {
    const char *name;
    s32 a1, a2, force, ret;
    Pk set[6];
    int ncalls;
    Ev ev[2];
    Pk want[1];
} Row;

#define NOP {0, 0}
static const Row rows[] = {
    /* the right turn meets the buttons: Actor_turn_accel with the OR of +0x12A and +0x12E, +0xB4 untouched */
    {"right 12A, no force", 4, 0x48, 0, 2, {{0x11C, 0x10}, {0x12A, 0x10}, {0xB4, 0x33}, NOP, NOP, NOP}, 1, {{K_STEP, 4, 0x48, 0x10}, {0, 0, 0, 0}}, {NOP}},
    {"right 12E, force", 4, 0x48, 5, 1, {{0x11C, 0x20}, {0x12E, 0x20}, {0xB4, 0x33}, NOP, NOP, NOP}, 2, {{K_STEP, 4, 0x48, 0x20}, {K_ANIM, 0xD, 0, 0}}, {NOP}},
    {"right both words", -3, 0x7FFFFFFF, TMIN, 2, {{0x11C, 0x8001}, {0x12A, 0x8000}, {0x12E, 0x0001}, NOP, NOP, NOP}, 2, {{K_STEP, -3, 0x7FFFFFFF, 0x8001}, {K_ANIM, 0xD, 0, 0}}, {NOP}},
    {"right word is 16 bits", 1, 2, 1, 1, {{0x11C, 0x8000}, {0x12A, 0xFFFF}, {0x12E, 0xFFFF}, NOP, NOP, NOP}, 2, {{K_STEP, 1, 2, 0xFFFF}, {K_ANIM, 0xD, 0, 0}}, {NOP}},
    /* the left turn meets them (and the right does not): the same call with the right word (0 here), and the animation */
    {"left 128, force", 7, 8, 1, 2, {{0x11C, 0x01}, {0x128, 0x01}, {0x12A, 0x02}, {0xB4, 0x44}, NOP, NOP}, 2, {{K_STEP, 7, 8, 0x02}, {K_ANIM, 0xD, 0, 0}}, {NOP}},
    {"left 12C, no force", 7, 8, 0, 1, {{0x11C, 0x04}, {0x12C, 0x04}, {0xB4, 0x44}, NOP, NOP, NOP}, 1, {{K_STEP, 7, 8, 0}, {0, 0, 0, 0}}, {NOP}},
    /* the same on both or on neither: +0xB4 = 0, the standing animation with force, result 0 */
    {"both meet, no force", 9, 9, 0, 2, {{0x11C, 0x03}, {0x12A, 0x01}, {0x128, 0x02}, {0xB4, 0x55}, NOP, NOP}, 0, {{0, 0, 0, 0}, {0, 0, 0, 0}}, {{0xB4, 0}}},
    {"neither meets, force", 9, 9, 1, 2, {{0x11C, 0x100}, {0x12A, 0x01}, {0x128, 0x02}, {0xB4, 0x55}, NOP, NOP}, 1, {{K_ANIM, 0, 0, 0}, {0, 0, 0, 0}}, {{0xB4, 0}}},
    {"buttons zero, force", 9, 9, 7, 2, {{0xB4, 0x55}, {0x12A, 0x01}, NOP, NOP, NOP, NOP}, 1, {{K_ANIM, 0, 0, 0}, {0, 0, 0, 0}}, {{0xB4, 0}}},
    {"both meet through 12E / 12C", 9, 9, 0, 2, {{0x11C, 0x30}, {0x12E, 0x10}, {0x12C, 0x20}, {0xB4, 0x55}, NOP, NOP}, 0, {{0, 0, 0, 0}, {0, 0, 0, 0}}, {{0xB4, 0}}},
};

static void count_far(void) {
    n_far_ok += (unsigned)fm_far_controls(&im_want, &im_c, &im_m, &n_far);
}

static int ev_ok(const Log *l, const Row *r) {
    int k;

    for (k = 0; k < r->ncalls; k++) {
        const Ev *e = &r->ev[k];

        if (l->kind[k] != e->kind || l->a[k][0] != (long long)REC)
            return 0;
        if (e->kind == K_STEP ? (l->a[k][1] != e->a1 || l->a[k][2] != e->a2 || l->a[k][3] != e->a3) : (l->a[k][1] != e->a1 || l->a[k][2] != 0 || l->a[k][3] != 0))
            return 0;
    }
    return 1;
}

static int row_run(const Row *r, unsigned idx) {
    static Stat st;
    unsigned k;
    int ok, f;

    fm_load(&im_base);
    /* the base image is patterned: the five button words are zero unless the row sets them */
    w16(0x11C, 0);
    w16(0x128, 0);
    w16(0x12A, 0);
    w16(0x12C, 0);
    w16(0x12E, 0);
    for (k = 0; k < sizeof(r->set) / sizeof(r->set[0]); k++)
        if (r->set[k].off != 0)
            w16(r->set[k].off, (s32)r->set[k].val);
    scripted = r->ret;
    run_both(&st, r->a1, r->a2, r->force);
    fm_copy(&im_want, &im_entry);
    for (k = 0; k < sizeof(r->want) / sizeof(r->want[0]); k++)
        if (r->want[k].off != 0) {
            im_want.ram[REC + r->want[k].off] = (u8)r->want[k].val;
            im_want.ram[REC + r->want[k].off + 1] = (u8)(r->want[k].val >> 8);
        }
    ok = !fm_cmp(r->name, "the C", &im_want, &im_c) && !fm_cmp(r->name, "the model", &im_want, &im_m);
    ok = ok && log_c.n == r->ncalls && log_m.n == r->ncalls && ev_ok(&log_c, r) && ev_ok(&log_m, r);
    ok = ok && log_c.result == (r->ncalls > 0 && r->ev[0].kind == K_STEP ? r->ret : 0) && log_m.result == log_c.result;
    /* the else branch's call comes before the +0xB4 store: the record it sees still has the entry value */
    if (ok && r->ncalls == 1 && r->ev[0].kind == K_ANIM)
        ok = rd16u(log_c.rec[0] + 0xB4) == rd16u(im_entry.ram + REC + 0xB4) && rd16u(log_m.rec[0] + 0xB4) == rd16u(im_entry.ram + REC + 0xB4);
    ok = ok && memcmp(&log_c, &log_m, sizeof(Log)) == 0;
    if (!ok) {
        fx_fail++;
        fprintf(stderr, "Actor_aim_turn_step: row %u (%s) failed (calls C %d model %d, results %lld %lld, first call C %d %lld %lld %lld %lld)\n", idx + 1, r->name, log_c.n, log_m.n, log_c.result, log_m.result,
                log_c.kind[0], log_c.a[0][0], log_c.a[0][1], log_c.a[0][2], log_c.a[0][3]);
    }
    FT_CHECK(ok);
    FT_CHECK(fi_control(im_want.ram + REC, im_c.ram + REC, im_m.ram + REC, WIN));
    count_far();
    for (f = F_NONE + 1; f < F_NFLAW; f++)
        run_flawed(f, r->a1, r->a2, r->force);
    return ok;
}

/* ---- the random cases ---- */
static u32 bits(void) {
    u32 t = rng() % 5;

    return t == 0 ? 0 : t == 1 ? (1u << (rng() % 16)) : t == 2 ? (rng() & 0xFFFFu) : t == 3 ? ((1u << (rng() % 16)) | (1u << (rng() % 16))) : 0xFFFFu;
}

static void run_case(void) {
    static Stat st;
    static const s32 edge[] = {0, 1, -1, 0x48, 0x7FFFFFFF, TMIN};
    s32 a1 = rng() % 3 == 0 ? edge[rng() % (sizeof(edge) / sizeof(edge[0]))] : (s32)rng();
    s32 a2 = rng() % 3 == 0 ? edge[rng() % (sizeof(edge) / sizeof(edge[0]))] : (s32)rng();
    s32 force = rng() % 3 == 0 ? 0 : rng() % 3 == 0 ? 1 : rng() % 2 ? 2 : (s32)rng();
    u32 held = bits();
    int ok, f;

    fm_load(&im_base);
    w16(0x11C, (s32)held);
    /* make the meeting likely: a word shares a bit with `held` about half of the time */
    w16(0x12A, (s32)(rng() % 2 ? bits() : (held & rng())));
    w16(0x12E, (s32)(rng() % 2 ? bits() : (held & rng())));
    w16(0x128, (s32)(rng() % 2 ? bits() : (held & rng())));
    w16(0x12C, (s32)(rng() % 2 ? bits() : (held & rng())));
    w16(0xB4, (s32)(rng() & 0xFFFF) - 0x8000);
    scripted = rng() % 3 == 0 ? 0 : rng() % 2 ? 1 : 2;
    run_both(&st, a1, a2, force);
    ok = fm_equal(&im_c, &im_m) && memcmp(&log_c, &log_m, sizeof(Log)) == 0;
    if (!ok) {
        fprintf(stderr, "Actor_aim_turn_step: random case %u (a1 %d a2 %d force %d): the C and the model differ\n", n_cases, a1, a2, force);
        (void)fm_cmp("random case", "the C", &im_m, &im_c);
        n_bad++;
    }
    FT_CHECK(ok);
    tot.thenf += st.thenf;
    tot.thenn += st.thenn;
    tot.elsef += st.elsef;
    tot.elsen += st.elsen;
    tot.via12e += st.via12e;
    tot.via12c += st.via12c;
    tot.bothzero += st.bothzero;
    tot.bothmeet += st.bothmeet;
    if (n_cases % 8 == 0) {
        fm_copy(&im_want, &im_m);
        count_far();
    }
    for (f = F_NONE + 1; f < F_NFLAW; f++)
        run_flawed(f, a1, a2, force);
    n_cases++;
}

void functest_Actor_aim_turn_step(void) {
    static FmImg saved;
    FtObsPre *old_pre = ft_obs_pre;
    FtObsPost *old_post = ft_obs_post;
    FtStep *old_step = ft_hook_Actor_turn_accel;
    int old_skip = ft_skip_Actor_anim_request;
    unsigned i, nrows = (unsigned)(sizeof(rows) / sizeof(rows[0]));
    int f;

    fm_save(&saved);
    fm_pattern();
    fm_save(&im_base);
    ft_obs_pre = obs_pre;
    ft_obs_post = obs_post;
    ft_skip_Actor_anim_request = 1;
    ft_hook_Actor_turn_accel = hook_step;
    for (i = 0; i < nrows; i++)
        row_run(&rows[i], i);
    FT_CHECK(fx_fail == 0);
    FT_CHECK(n_far == 2 * nrows && n_far_ok == n_far);
    ch_seed(0x42094u);
    for (i = 0; i < 6000; i++)
        run_case();
    if (getenv("FT_COUNTS") != NULL)
        fprintf(stderr, "80042094 counts: cases %u thenf %u thenn %u elsef %u elsen %u via12e %u via12c %u bothzero %u bothmeet %u\n", n_cases, tot.thenf, tot.thenn, tot.elsef,
                tot.elsen, tot.via12e, tot.via12c, tot.bothzero, tot.bothmeet);
    FT_CHECK(n_bad == 0);
    FT_CHECK(tot.thenf > 300 && tot.thenn > 300 && tot.elsef > 300 && tot.elsen > 300 && tot.via12e > 100 && tot.via12c > 100 && tot.bothzero > 300 && tot.bothmeet > 300);
    FT_CHECK(n_far > 700 && n_far_ok == n_far);
    for (f = F_NONE + 1; f < F_NFLAW; f++) {
        if (rej[f] < 3)
            fprintf(stderr, "Actor_aim_turn_step: the flawed model %d was rejected only %u times in %u runs\n", f, rej[f], flawruns[f]);
        FT_CHECK(rej[f] >= 3);
    }
    printf("Actor_aim_turn_step: %u rows + %u cases; %u far-store controls (all rejected); flawed models rejected:", nrows, n_cases, n_far);
    for (f = F_NONE + 1; f < F_NFLAW; f++)
        printf(" %u/%u", rej[f], flawruns[f]);
    printf("\n");
    ft_obs_pre = old_pre;
    ft_obs_post = old_post;
    ft_skip_Actor_anim_request = old_skip;
    ft_hook_Actor_turn_accel = old_step;
    /* Restore borrowed memory from the entry snapshot. */
    fm_load(&saved);
}
