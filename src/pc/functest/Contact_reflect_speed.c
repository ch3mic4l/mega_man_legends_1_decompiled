/* DATA-OK: test fixtures, not game data. The hex literals are masks, vector placements and expected values derived by hand from the asm. */
/* Equivalence test of `Contact_reflect_speed` (src/main/collide_moji_hud.c, 508 bytes, MATCHING since m7-mainpromo6, the play path's stop after Actor_action_jump_land, m7-userpath22): the bounce of a speed vector. The
 * asm is Contact_reflect_speed.s of the matching build's split: a0 is the vector of three halfwords (x at +0, y at +2, z at +4, a fourth halfword +6 not used), a1 the hit mask:
 *
 *   - the x group (mask & 0x300) and the z group (mask & 0xC00) both set (the diagonal): the vector's eight bytes are copied to the stack first (lwl/lwr), then x = -|z| when
 *     bit 0x100 is set, else |z|, and z = -|x| when bit 0x400 is set, else |x|, both from the COPY (the speeds are exchanged);
 *   - only the x group: x = -|x| (bit 0x100) or |x|; only the z group: z = -|z| (bit 0x400) or |z|;
 *   - the y group (mask & 0x3000): y = -|y| (bit 0x1000) or |y|; every group independent of the others;
 *   - the result is 1 when any of the three groups was set, else 0. The other bits of the mask (0x200, 0x800, 0x2000 select |.|, the bits outside 0x3F00) have no effect.
 * |-0x8000| is 0x8000 and the halfword store keeps 0x8000, so -0x8000 stays.
 * It is a leaf: the asm has no `jal`/`jalr`, so there is no helper call to observe (the review of m7-userpath22 r1 asked for call boundaries only where a function calls a helper, as
 * Actor_action_jump_land's test has them); the arguments are the test's own literals, and the only memory it reads or writes is the vector (and the copy on its stack).
 *
 * Expectations: (1) the literal rows `fixtures` (a hand-derived table: mask, input x/y/z, output x/y/z, result): the complete image (the whole RAM and scratchpad) = the entry image plus
 * only the three halfword changes, the pad halfword +6 kept; (2) `model()`, the asm instruction by instruction on the same bytes, and the C run on the same input: model == literal == C over
 * the whole RAM and scratchpad, and equal return values; (3) the collateral-store control (`fi_control` on the window and the far-store controls at RAM +0x1F0010 and scratchpad +0x1F00, applied
 * to both results, must be rejected by the literal comparison); (4) the flawed asm-order models (`F_*`), each must differ from the C on at least three runs; (5) seeded random cases (all groups and
 * edges of the values) at three placements, with the paths counted. */
#include "chain.h"
#include "fullmem.h"

#include "actorhelpers.h"

#define VP_A (CH_REC + 0x44u) /* the vector in a record, 4 byte aligned */
#define VP_B 0x00130002u      /* only 2 byte aligned */
#define VP_C 0x001FFFF8u      /* the last eight bytes of the RAM */

static u32 V = VP_A;

/* the deliberately flawed models: each is the model with one access order or test changed the way a careless reading of the asm would */
enum {
    F_NONE,
    F_NOCOPY,      /* the diagonal reads x after it stored it (no copy of the vector) */
    F_NOSWAP,      /* the diagonal keeps z from the old z instead of the old x */
    F_BIT200,      /* the x sign tested with bit 0x200 */
    F_BIT800,      /* the z sign tested with bit 0x800 */
    F_BIT2000,     /* the y sign tested with bit 0x2000 */
    F_RET_NOY,     /* the result ignores the y group */
    F_RET_NOX,     /* the result ignores the x-only case */
    F_DIAG_400,    /* the diagonal is taken for the z bit 0x400 only (not 0x800) */
    F_PAD,         /* the diagonal writes the vector back as a whole, the pad halfword zeroed */
    F_ABS_SIGN,    /* the sign of the diagonal's x is the z bit */
    F_Y_ABS_ONLY,  /* y = |y| for both signs */
    F_X_ABS_ONLY,  /* x-only: |x| for both signs */
    F_NFLAW
};
static int flaw;
#define FL(n) (flaw == (n))

typedef struct {
    unsigned diag, xonly, zonly, ygrp, none, ret1;
    unsigned diag_s[4];
} Stat;

static s32 ab(s32 v) {
    return v < 0 ? -v : v;
}

/* the asm */
static s32 model(u8 *p, s32 mask, Stat *st) {
    s32 hit = 0, x;
    s16 cp[4];

    if (mask & 0x300) {
        if (mask & (FL(F_DIAG_400) ? 0x400 : 0xC00)) {
            memcpy(cp, p, 8);
            hit = 1;
            st->diag++;
            st->diag_s[((mask & 0x100) ? 2 : 0) + ((mask & 0x400) ? 1 : 0)]++;
            x = ab(cp[2]);
            if (FL(F_ABS_SIGN) ? (mask & 0x400) : (mask & 0x100))
                x = -x;
            wr16(p, 0, (u32)x);
            x = ab(FL(F_NOCOPY) ? rd16s(p) : cp[0]);
            if (FL(F_NOSWAP))
                x = ab(cp[2]);
            if (mask & 0x400)
                x = -x;
            wr16(p, 4, (u32)x);
            if (FL(F_PAD))
                wr16(p, 6, 0);
        } else {
            hit = FL(F_RET_NOX) ? 0 : 1;
            st->xonly++;
            x = ab(rd16s(p));
            if (FL(F_X_ABS_ONLY) ? 0 : (mask & (FL(F_BIT200) ? 0x200 : 0x100)))
                x = -x;
            wr16(p, 0, (u32)x);
        }
    }
    if (mask & 0xC00) {
        if (!(mask & 0x300) || (FL(F_DIAG_400) && !(mask & 0x400))) {
            hit = 1;
            st->zonly += !(mask & 0x300);
            x = ab(rd16s(p + 4)); /* PS1-layout: z at +4 */
            if (mask & (FL(F_BIT800) ? 0x800 : 0x400))
                x = -x;
            wr16(p, 4, (u32)x);
        } else {
            hit = 1;
        }
    }
    if (mask & 0x3000) {
        hit = FL(F_RET_NOY) ? hit : 1;
        st->ygrp++;
        x = ab(rd16s(p + 2)); /* PS1-layout: y at +2 */
        if (FL(F_Y_ABS_ONLY) ? 0 : (mask & (FL(F_BIT2000) ? 0x2000 : 0x1000)))
            x = -x;
        wr16(p, 2, (u32)x);
    }
    if (hit == 0)
        st->none++;
    st->ret1 += hit;
    return hit;
}

typedef struct {
    u16 mask;
    s16 in[3];
    s16 out[3];
    u8 ret;
} Fx;

static const Fx fixtures[] = {
    {0x0000, {5, 6, -7}, {5, 6, -7}, 0},
    {0x0100, {-5, -6, 7}, {-5, -6, 7}, 1},
    {0x0200, {-3, 4, -9}, {3, 4, -9}, 1},
    {0x0300, {0, 0, 0}, {0, 0, 0}, 1},
    {0x0400, {-32768, -32768, -32768}, {-32768, -32768, -32768}, 1},
    {0x0800, {32767, 32767, 32767}, {32767, 32767, 32767}, 1},
    {0x0C00, {2, -32768, 32767}, {2, -32768, -32767}, 1},
    {0x1000, {-1, 1, -1}, {-1, -1, -1}, 1},
    {0x2000, {5, 6, -7}, {5, 6, -7}, 1},
    {0x3000, {-5, -6, 7}, {-5, -6, 7}, 1},
    {0x0500, {-3, 4, -9}, {-9, 4, -3}, 1},
    {0x0900, {0, 0, 0}, {0, 0, 0}, 1},
    {0x0600, {-32768, -32768, -32768}, {-32768, -32768, -32768}, 1},
    {0x0A00, {32767, 32767, 32767}, {32767, 32767, 32767}, 1},
    {0x0501, {2, -32768, 32767}, {-32767, -32768, -2}, 1},
    {0x1500, {-1, 1, -1}, {-1, -1, -1}, 1},
    {0x2A00, {5, 6, -7}, {7, 6, 5}, 1},
    {0x3F00, {-5, -6, 7}, {-7, -6, -5}, 1},
    {0x4000, {-3, 4, -9}, {-3, 4, -9}, 0},
    {0x8000, {0, 0, 0}, {0, 0, 0}, 0},
    {0xC000, {-32768, -32768, -32768}, {-32768, -32768, -32768}, 0},
    {0x00FF, {32767, 32767, 32767}, {32767, 32767, 32767}, 0},
    {0xC000, {2, -32768, 32767}, {2, -32768, 32767}, 0},
    {0x1F1F, {-1, 1, -1}, {-1, -1, -1}, 1},
    {0xFFFF, {5, 6, -7}, {-7, -6, -5}, 1},
    {0x7000, {-5, -6, 7}, {-5, -6, 7}, 1},
    {0x3C00, {-3, 4, -9}, {-3, -4, -9}, 1},
    {0x0F00, {0, 0, 0}, {0, 0, 0}, 1},
    {0x0500, {5, 6, -7}, {-7, 6, -5}, 1},
    {0x0500, {-5, -6, 7}, {-7, -6, -5}, 1},
    {0x0500, {0, 0, 0}, {0, 0, 0}, 1},
    {0x0500, {-32768, -32768, -32768}, {-32768, -32768, -32768}, 1},
    {0x0500, {32767, 32767, 32767}, {-32767, 32767, -32767}, 1},
    {0x0500, {2, -32768, 32767}, {-32767, -32768, -2}, 1},
    {0x0500, {-1, 1, -1}, {-1, 1, -1}, 1},
    {0x0900, {5, 6, -7}, {-7, 6, 5}, 1},
    {0x0900, {-5, -6, 7}, {-7, -6, 5}, 1},
    {0x0900, {-3, 4, -9}, {-9, 4, 3}, 1},
    {0x0900, {-32768, -32768, -32768}, {-32768, -32768, -32768}, 1},
    {0x0900, {32767, 32767, 32767}, {-32767, 32767, 32767}, 1},
    {0x0900, {2, -32768, 32767}, {-32767, -32768, 2}, 1},
    {0x0900, {-1, 1, -1}, {-1, 1, 1}, 1},
    {0x0600, {5, 6, -7}, {7, 6, -5}, 1},
    {0x0600, {-5, -6, 7}, {7, -6, -5}, 1},
    {0x0600, {-3, 4, -9}, {9, 4, -3}, 1},
    {0x0600, {0, 0, 0}, {0, 0, 0}, 1},
    {0x0600, {32767, 32767, 32767}, {32767, 32767, -32767}, 1},
    {0x0600, {2, -32768, 32767}, {32767, -32768, -2}, 1},
    {0x0600, {-1, 1, -1}, {1, 1, -1}, 1},
    {0x0A00, {5, 6, -7}, {7, 6, 5}, 1},
    {0x0A00, {-5, -6, 7}, {7, -6, 5}, 1},
    {0x0A00, {-3, 4, -9}, {9, 4, 3}, 1},
    {0x0A00, {0, 0, 0}, {0, 0, 0}, 1},
    {0x0A00, {-32768, -32768, -32768}, {-32768, -32768, -32768}, 1},
    {0x0A00, {2, -32768, 32767}, {32767, -32768, 2}, 1},
    {0x0A00, {-1, 1, -1}, {1, 1, 1}, 1},
    {0x0100, {5, 6, -7}, {-5, 6, -7}, 1},
    {0x0100, {-3, 4, -9}, {-3, 4, -9}, 1},
    {0x0100, {0, 0, 0}, {0, 0, 0}, 1},
    {0x0100, {-32768, -32768, -32768}, {-32768, -32768, -32768}, 1},
    {0x0100, {32767, 32767, 32767}, {-32767, 32767, 32767}, 1},
    {0x0100, {2, -32768, 32767}, {-2, -32768, 32767}, 1},
    {0x0100, {-1, 1, -1}, {-1, 1, -1}, 1},
    {0x0400, {5, 6, -7}, {5, 6, -7}, 1},
    {0x0400, {-5, -6, 7}, {-5, -6, -7}, 1},
    {0x0400, {-3, 4, -9}, {-3, 4, -9}, 1},
    {0x0400, {0, 0, 0}, {0, 0, 0}, 1},
    {0x0400, {32767, 32767, 32767}, {32767, 32767, -32767}, 1},
    {0x0400, {2, -32768, 32767}, {2, -32768, -32767}, 1},
    {0x0400, {-1, 1, -1}, {-1, 1, -1}, 1},
    {0x1000, {5, 6, -7}, {5, -6, -7}, 1},
    {0x1000, {-5, -6, 7}, {-5, -6, 7}, 1},
    {0x1000, {-3, 4, -9}, {-3, -4, -9}, 1},
    {0x1000, {0, 0, 0}, {0, 0, 0}, 1},
    {0x1000, {-32768, -32768, -32768}, {-32768, -32768, -32768}, 1},
    {0x1000, {32767, 32767, 32767}, {32767, -32767, 32767}, 1},
    {0x1000, {2, -32768, 32767}, {2, -32768, 32767}, 1},
    {0x3F00, {5, 6, -7}, {-7, -6, -5}, 1},
    {0x3F00, {-3, 4, -9}, {-9, -4, -3}, 1},
    {0x3F00, {0, 0, 0}, {0, 0, 0}, 1},
    {0x3F00, {-32768, -32768, -32768}, {-32768, -32768, -32768}, 1},
    {0x3F00, {32767, 32767, 32767}, {-32767, -32767, -32767}, 1},
    {0x3F00, {2, -32768, 32767}, {-32767, -32768, -2}, 1},
    {0x3F00, {-1, 1, -1}, {-1, -1, -1}, 1},
};

typedef struct {
    unsigned n_cases, diag, xonly, zonly, ygrp, none, ret1, diag_s[4], n_far, n_far_ok, n_place[3];
} Counts;
static Counts ct;
static unsigned fx_fail, rej[F_NFLAW], flawruns[F_NFLAW];

/* the whole RAM and scratchpad: the base (the pattern), the entry image of a run, the results of the C and the model, the literal image, a flawed model's result */
static FmImg im_base, im_entry, im_c, im_m, im_want, im_f;

/* runs the model, then the C, from the entry image (taken now); fills im_m and im_c and the two results; the entry image is put back after each run */
static void run_both(s32 mask, Stat *st, s32 *rm, s32 *rc) {
    fm_save(&im_entry);
    flaw = F_NONE;
    memset(st, 0, sizeof(*st));
    *rm = model(ps1ram + V, mask, st);
    fm_save(&im_m);
    fm_load(&im_entry);
    *rc = Contact_reflect_speed((SVECTOR *)(ps1ram + V), mask);
    fm_save(&im_c);
    fm_load(&im_entry);
}

/* a flawed model on the entry image: rejected when its result differs from the C's (image or return value) */
static void run_flawed(int f, s32 mask, s32 rc) {
    Stat junk;
    s32 r;

    flaw = f;
    memset(&junk, 0, sizeof(junk));
    r = model(ps1ram + V, mask, &junk);
    flaw = F_NONE;
    fm_save(&im_f);
    fm_load(&im_entry);
    flawruns[f]++;
    if (r != rc || !fm_equal(&im_f, &im_c))
        rej[f]++;
}

static void count_far(void) {
    ct.n_far_ok += (unsigned)fm_far_controls(&im_want, &im_c, &im_m, &ct.n_far);
}

static void put_vec(const s16 *v) {
    u32 k;

    for (k = 0; k < 3; k++)
        wr16(ps1ram + V, (s32)(2 * k), (u32)(u16)v[k]);
}

static void fx_run(const Fx *x) {
    static Stat st;
    s32 rm, rc;
    u32 k;
    int ok, f;

    V = VP_A;
    fm_load(&im_base);
    put_vec(x->in);
    run_both(x->mask, &st, &rm, &rc);
    fm_copy(&im_want, &im_entry);
    for (k = 0; k < 3; k++) {
        im_want.ram[V + 2 * k] = (u8)x->out[k];
        im_want.ram[V + 2 * k + 1] = (u8)((u16)x->out[k] >> 8);
    }
    ok = !fm_cmp("row", "the C", &im_want, &im_c) && !fm_cmp("row", "the model", &im_want, &im_m) && rm == x->ret && rc == x->ret;
    if (!ok)
        fx_fail++;
    FT_CHECK(ok);
    FT_CHECK(fi_control(im_want.ram + V, im_c.ram + V, im_m.ram + V, 8));
    count_far();
    for (f = F_NONE + 1; f < F_NFLAW; f++)
        run_flawed(f, x->mask, rc);
}

static s16 pickv(void) {
    static const s16 edge[] = {0, 1, -1, 2, -2, 0x7FFF, -0x8000, -0x7FFF, 0x4000, -0x4000, 0x100, -0x100};
    u32 r = rng();

    return r % 3 == 0 ? edge[(r >> 4) % (sizeof(edge) / sizeof(edge[0]))] : (s16)(rng() >> 7);
}

static void run_case(void) {
    static Stat st;
    static const u16 xg[4] = {0, 0x100, 0x200, 0x300}, zg[4] = {0, 0x400, 0x800, 0xC00}, yg[4] = {0, 0x1000, 0x2000, 0x3000};
    s16 v[3];
    u32 pl, k, t;
    s32 mask, rm, rc;
    int ok, f;

    pl = rng() % 3;
    V = pl == 0 ? VP_A : pl == 1 ? VP_B : VP_C;
    fm_load(&im_base);
    mask = (s32)(xg[rng() % 4] | zg[rng() % 4] | yg[rng() % 4]);
    t = rng() % 4;
    if (t == 0)
        mask |= (s32)(rng() & 0xFFFFC0FFu); /* bits outside the three groups */
    else if (t == 1)
        mask = (s32)(rng() & 0xFFFFu);
    for (k = 0; k < 3; k++)
        v[k] = pickv();
    put_vec(v);
    run_both(mask, &st, &rm, &rc);
    ct.n_place[pl]++;
    ok = fm_equal(&im_c, &im_m) && rm == rc;
    if (!ok) {
        fprintf(stderr, "random case %u (mask 0x%X): the C and the model differ\n", ct.n_cases, (unsigned)mask);
        (void)fm_cmp("random case", "the C", &im_m, &im_c);
    }
    FT_CHECK(ok);
    ct.diag += st.diag > 0;
    ct.xonly += st.xonly > 0;
    ct.zonly += st.zonly > 0;
    ct.ygrp += st.ygrp > 0;
    ct.none += st.none > 0;
    ct.ret1 += st.ret1 > 0;
    for (k = 0; k < 4; k++)
        ct.diag_s[k] += st.diag_s[k] > 0;
    if (ct.n_cases % 8 == 0) {
        fm_copy(&im_want, &im_m); /* the model's image as the reference: the same far stray stores in both results must differ from it */
        count_far();
    }
    if (ct.n_cases < 3000)
        for (f = F_NONE + 1; f < F_NFLAW; f++)
            run_flawed(f, mask, rc);
    ct.n_cases++;
}

void functest_Contact_reflect_speed(void) {
    int i, f;
    static FmImg saved;
    unsigned nrows = (unsigned)(sizeof(fixtures) / sizeof(fixtures[0]));

    fm_save(&saved);
    fm_pattern();
    fm_save(&im_base);
    for (i = 0; i < (int)nrows; i++)
        fx_run(&fixtures[i]);
    FT_CHECK(fx_fail == 0);
    FT_CHECK(ct.n_far == 2 * nrows && ct.n_far_ok == ct.n_far);
    for (i = 0; i < 6000; i++)
        run_case();
    if (getenv("FT_COUNTS") != NULL)
        fprintf(stderr, "8004AC8C counts: cases %u diag %u xonly %u zonly %u y %u none %u ret1 %u diag_s %u %u %u %u place %u %u %u\n", ct.n_cases, ct.diag, ct.xonly, ct.zonly, ct.ygrp, ct.none,
                ct.ret1, ct.diag_s[0], ct.diag_s[1], ct.diag_s[2], ct.diag_s[3], ct.n_place[0], ct.n_place[1], ct.n_place[2]);
    FT_CHECK(ct.diag > 500 && ct.xonly > 200 && ct.zonly > 200 && ct.ygrp > 1000 && ct.none > 100 && ct.ret1 > 1000);
    for (i = 0; i < 4; i++)
        FT_CHECK(ct.diag_s[i] > 100);
    for (i = 0; i < 3; i++)
        FT_CHECK(ct.n_place[i] > 1000);
    FT_CHECK(ct.n_far > 700 && ct.n_far_ok == ct.n_far);
    for (f = F_NONE + 1; f < F_NFLAW; f++) {
        if (rej[f] < 3)
            fprintf(stderr, "Contact_reflect_speed: the flawed model %d was rejected only %u times in %u runs\n", f, rej[f], flawruns[f]);
        FT_CHECK(rej[f] >= 3);
    }
    printf("Contact_reflect_speed: %u rows + %u cases; %u far-store controls (all rejected); flawed models rejected:", nrows, ct.n_cases, ct.n_far);
    for (f = F_NONE + 1; f < F_NFLAW; f++)
        printf(" %u/%u", rej[f], flawruns[f]);
    printf("\n");
    V = VP_A;
    fm_load(&saved);
}
