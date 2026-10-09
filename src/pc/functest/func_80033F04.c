/* DATA-OK: test file, not game data (synthetic vectors; the rows' numbers are hand-derived). */
/* Equivalence test of the FUNCTIONAL `func_80033F04` (src/main/game_800320B8.c; asm: asm/us/main/nonmatchings/game_800320B8/func_80033F04.s of the matching build's
 * split, 0x2B8 bytes): func_80033F04(out, dir, cur, a, b) steers the direction dir towards cur (halfword vectors) and returns out. From the asm:
 *   - dot = dir . cur from three halfword multiplies, added in 32 bits, shifted left by 4; **signed** `slt dot, b`: with dot >= b the 8 bytes of dir are copied to out
 *     (the pad halfword too, lwl/lwr/swl/swr) and nothing else is touched;
 *   - else the scratch globals are written in the asm's order: the matrix column 2 (the halfwords D_80098580/86/8C = cur), the 32-bit vectors D_8009860C = dir and
 *     D_8009861C = cur (sw of the sign-extended halfwords), P = D_8009863C = OuterProduct12(dir, cur), Q = D_8009864C = OuterProduct12(cur, P); the SVECTORs
 *     D_800985FC = (a, 0, hi) and D_80098604 = (-a, 0, hi) with hi = the high halfword of b (srl 16, stored as a halfword); the matrix columns 1 and 0 = the halfwords
 *     of P and Q (the low halves of the words; D_8009857E, 84, 8A and D_8009857C, 82, 88); ApplyMatrix(D_8009857C, D_800985FC, D_8009860C), dot1 = dir . D_8009860C (32-bit
 *     products and sum), ApplyMatrix(D_8009857C, D_80098604, D_8009861C), dot2 = dir . D_8009861C; **dot2 < dot1 (signed): D_8009860C else D_8009861C** goes to
 *     VectorNormalS(., D_800985FC), and out gets the 8 bytes of D_800985FC (the pad halfword at +6 stays whatever it was).
 * The libgte HLEs (OuterProduct12, ApplyMatrix, VectorNormalS) run for real, in both the C and the model (they are checked against Redux by `make pc-gtemat`); the
 * scratch globals live in `ps1ram` (window WLO..+WLEN, filled with a pattern or random bytes), dir, cur and out in host memory.
 * Two independent expectations: (1) the literal rows (hand-derived: the changes to the window pattern, the output vector; no model; exits and steering cases built
 * from axis vectors whose products, outer products and normalisations are exact); (2) `model()`, the asm's sequence on a shadow copy of the window, access by access, with
 * the flaws FLAW_MAX flawed variants (one change each) that must each be rejected by the literal rows and by the seeded sweep. Compared after every call: the output vector,
 * the dir and cur vectors (changed only where out aliases them), the window, ALL of ps1ram outside the window and ALL of the scratchpad against the state before the call, the
 * returned pointer. A case with an input the library cannot normalise (a zero or beyond-31-bit sum of squares: the PC stops there as the original never returns) is not
 * generated. */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"
#include "runtime.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

SVECTOR *func_80033F04(SVECTOR *out, SVECTOR *dir, SVECTOR *cur, s32 a, s32 b);

#define WLO 0x00098570u
#define WLEN 0x100u
#define MAT 0x0009857Cu
#define VA 0x000985FCu
#define VB 0x00098604u
#define V0W 0x0009860Cu
#define V1W 0x0009861Cu
#define PW 0x0009863Cu
#define QW 0x0009864Cu
#define FLAW_MAX 10

typedef struct {
    SVECTOR dir, cur, out;
} Buf;

typedef struct {
    u8 win[WLEN];
    SVECTOR dir, cur, out;
} Res;

static u32 ld32(const u8 *sh, u32 a) {
    u32 v;

    memcpy(&v, sh + (a - WLO), 4);
    return v;
}
static void st16(u8 *sh, u32 a, u32 v) {
    u16 h = (u16)v;

    memcpy(sh + (a - WLO), &h, 2);
}
static void st32(u8 *sh, u32 a, u32 v) {
    memcpy(sh + (a - WLO), &v, 4);
}

/* a vector the library can normalise: the sum of the squares of its low halfwords is in 1 .. 2^31 - 1 */
static int norm_ok(const VECTOR *v) {
    int64_t s = (int64_t)(s16)v->vx * (s16)v->vx + (int64_t)(s16)v->vy * (s16)v->vy + (int64_t)(s16)v->vz * (s16)v->vz;

    return s > 0 && s < ((int64_t)1 << 31);
}

/* the asm on a shadow window; *bad is set when a vector the asm would hand to VectorNormalS cannot be normalised (or the other one cannot: the case is not used) */
static void model(int flaw, u8 *sh, SVECTOR *out, SVECTOR *dir, SVECTOR *cur, s32 a, s32 b, int *bad) {
    u32 t, dot1, dot2, hi;
    s32 p0, p1, p2;
    VECTOR *v0 = (VECTOR *)(sh + (V0W - WLO));
    VECTOR *v1 = (VECTOR *)(sh + (V1W - WLO));
    VECTOR *pv = (VECTOR *)(sh + (PW - WLO));
    VECTOR *qv = (VECTOR *)(sh + (QW - WLO));
    MATRIX *mat = (MATRIX *)(sh + (MAT - WLO));
    SVECTOR *va = (SVECTOR *)(sh + (VA - WLO));
    SVECTOR *vb = (SVECTOR *)(sh + (VB - WLO));
    int steer;

    *bad = 0;
    p0 = dir->vx * cur->vx;
    p1 = dir->vy * cur->vy;
    p2 = dir->vz * cur->vz;
    t = (u32)p0 + (u32)p1 + (u32)p2;
    t <<= (flaw == 1) ? 3 : 4;
    if (flaw == 2) {
        steer = t < (u32)b;
    } else if (flaw == 7) {
        steer = (s32)t <= b;
    } else {
        steer = (s32)t < b;
    }
    if (!steer) {
        memcpy(out, dir, flaw == 10 ? 6 : 8);
        return;
    }
    st16(sh, MAT + 4, (u16)cur->vx);
    st16(sh, MAT + 10, (u16)cur->vy);
    st16(sh, MAT + 16, (u16)cur->vz);
    st32(sh, V0W, (u32)(s32)dir->vx);
    st32(sh, V0W + 4, (u32)(s32)dir->vy);
    st32(sh, V0W + 8, (u32)(s32)dir->vz);
    st32(sh, V1W, (u32)(s32)cur->vx);
    st32(sh, V1W + 4, (u32)(s32)cur->vy);
    st32(sh, V1W + 8, (u32)(s32)cur->vz);
    OuterProduct12(v0, v1, pv);
    OuterProduct12(v1, pv, qv);
    hi = (flaw == 4) ? ((u32)b >> 15) : ((u32)b >> 16);
    {
        u32 pa = (flaw == 6) ? QW : PW, pb = (flaw == 6) ? PW : QW;

        st16(sh, VA, (u32)a);
        st16(sh, VB, (flaw == 8) ? (u32)a : (u32)(-a));
        st16(sh, VB + 2, 0);
        st16(sh, VA + 2, 0);
        st16(sh, VB + 4, hi);
        st16(sh, VA + 4, hi);
        st16(sh, MAT + 2, ld32(sh, pa));
        st16(sh, MAT + 8, ld32(sh, pa + 4));
        st16(sh, MAT + 14, ld32(sh, pa + 8));
        st16(sh, MAT + 0, ld32(sh, pb));
        st16(sh, MAT + 6, ld32(sh, pb + 4));
        st16(sh, MAT + 12, ld32(sh, pb + 8));
    }
    ApplyMatrix(mat, va, v0);
    dot1 = (u32)(dir->vx * v0->vx) + (u32)(dir->vy * v0->vy) + (u32)(dir->vz * v0->vz);
    ApplyMatrix(mat, vb, v1);
    {
        const VECTOR *w = (flaw == 9) ? v0 : v1; /* flaw 9: the second dot product over the first vector */

        dot2 = (u32)(dir->vx * w->vx) + (u32)(dir->vy * w->vy) + (u32)(dir->vz * w->vz);
    }
    if (!norm_ok(v0) || !norm_ok(v1)) {
        *bad = 1;
        return;
    }
    if (flaw == 3) {
        VectorNormalS((s32)dot2 > (s32)dot1 ? v0 : v1, va);
    } else {
        VectorNormalS((s32)dot2 < (s32)dot1 ? v0 : v1, va);
    }
    memcpy(out, va, 8);
    if (flaw == 5) {
        out->pad = 0;
    }
}

/* ---- running one input ---- */
typedef struct {
    s16 dir[3], cur[3];
    s16 dpad;
    s32 a, b;
    int alias; /* 0: three buffers, 1: out is dir, 2: out is cur */
} In;

static void mk(Buf *bf, const In *in, SVECTOR **o, SVECTOR **d, SVECTOR **c) {
    bf->dir = (SVECTOR){in->dir[0], in->dir[1], in->dir[2], in->dpad};
    bf->cur = (SVECTOR){in->cur[0], in->cur[1], in->cur[2], 0x2345};
    bf->out = (SVECTOR){0x5151, 0x5252, 0x5353, 0x7777};
    *d = &bf->dir;
    *c = &bf->cur;
    *o = in->alias == 1 ? &bf->dir : in->alias == 2 ? &bf->cur : &bf->out;
}
static void res_of(Res *r, const u8 *win, const Buf *bf) {
    memcpy(r->win, win, WLEN);
    r->dir = bf->dir;
    r->cur = bf->cur;
    r->out = bf->out;
}

static const char *same(const Res *a, const Res *b) {
    static char buf[96];
    u32 k;

    for (k = 0; k < WLEN; k++)
        if (a->win[k] != b->win[k]) {
            snprintf(buf, sizeof(buf), "window byte 0x%X (0x%02X vs 0x%02X)", WLO + k, a->win[k], b->win[k]);
            return buf;
        }
    if (memcmp(&a->dir, &b->dir, 8) != 0)
        return "the dir vector";
    if (memcmp(&a->cur, &b->cur, 8) != 0)
        return "the cur vector";
    if (memcmp(&a->out, &b->out, 8) != 0)
        return "the out vector";
    return NULL;
}

static u8 pre_ram[PS1_RAM_SIZE];
static u8 pre_sp[PS1_SCRATCH_SIZE];

/* the C on the window `win` (written into ps1ram first); returns the result; checks the return value and everything outside the window */
static unsigned c_fails;
static void run_c(Res *r, const u8 *win, const In *in, const char *what) {
    Buf bf;
    SVECTOR *o, *d, *c, *ret;

    memcpy(ps1ram + WLO, win, WLEN);
    memcpy(pre_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(pre_sp, g_scratch, PS1_SCRATCH_SIZE);
    mk(&bf, in, &o, &d, &c);
    ret = func_80033F04(o, d, c, in->a, in->b);
    if (ret != o) {
        fprintf(stderr, "func_80033F04 %s: the returned pointer is not out\n", what);
        c_fails++;
    }
    res_of(r, ps1ram + WLO, &bf);
    if (memcmp(pre_ram, ps1ram, WLO) != 0 || memcmp(pre_ram + WLO + WLEN, ps1ram + WLO + WLEN, PS1_RAM_SIZE - WLO - WLEN) != 0) {
        fprintf(stderr, "func_80033F04 %s: ps1ram outside the window changed\n", what);
        c_fails++;
    }
    if (memcmp(pre_sp, g_scratch, PS1_SCRATCH_SIZE) != 0) {
        fprintf(stderr, "func_80033F04 %s: the scratchpad changed\n", what);
        c_fails++;
    }
}

static void run_m(Res *r, const u8 *win, const In *in, int flaw, int *bad) {
    Buf bf;
    SVECTOR *o, *d, *c;
    u8 sh[WLEN];

    memcpy(sh, win, WLEN);
    mk(&bf, in, &o, &d, &c);
    model(flaw, sh, o, d, c, in->a, in->b, bad);
    res_of(r, sh, &bf);
}

/* ---- the literal rows ---- */
typedef struct {
    u32 addr, size, val;
} Chg;

typedef struct {
    const char *name;
    In in;
    SVECTOR out; /* the expected output; .pad of a steering row is the pattern halfword at +6 of D_800985FC */
    const Chg *chg;
    unsigned nchg;
} Row;

static u8 pat(u32 i) {
    return (u8)(i * 37u + 11u);
}
static void pattern(u8 *w) {
    u32 i;

    for (i = 0; i < WLEN; i++)
        w[i] = pat(i);
}
static u16 init16(u32 addr) {
    u32 i = addr - WLO;

    return (u16)(pat(i) | (pat(i + 1) << 8));
}

/* R_s1 / R_s2 / R_s3: the matrix and the vectors after the steering of an axis pair, as hand-derived in the header of each row */
#define MAT_S1 {MAT + 0, 2, 0x1000}, {MAT + 2, 2, 0}, {MAT + 4, 2, 0}, {MAT + 6, 2, 0}, {MAT + 8, 2, 0}, {MAT + 10, 2, 0x1000}, {MAT + 12, 2, 0}, {MAT + 14, 2, 0x1000}, {MAT + 16, 2, 0}
/* dir (4096, 0, 0), cur (0, 4096, 0): P = dir x cur >> 12 = (0, 0, 4096), Q = cur x P >> 12 = (4096, 0, 0); the columns Q, P, cur */
#define PQ_S1 {PW, 4, 0}, {PW + 4, 4, 0}, {PW + 8, 4, 0x1000}, {QW, 4, 0x1000}, {QW + 4, 4, 0}, {QW + 8, 4, 0}
static const Chg c_s1[] = {
    MAT_S1, PQ_S1,
    /* a = 4096, hi = 0: (4096, 0, 0) -> the first column (4096, 0, 0), (-4096, 0, 0) -> (-4096, 0, 0); dot1 = +2^24, dot2 = -2^24: the first one, already of length 4096 */
    {V0W, 4, 0x1000}, {V0W + 4, 4, 0}, {V0W + 8, 4, 0}, {V1W, 4, 0xFFFFF000u}, {V1W + 4, 4, 0}, {V1W + 8, 4, 0},
    {VA, 2, 0x1000}, {VA + 2, 2, 0}, {VA + 4, 2, 0}, {VB, 2, 0xF000}, {VB + 2, 2, 0}, {VB + 4, 2, 0},
};
/* dir (-4096, 0, 0), cur (0, 4096, 0): P = (0, 0, -4096), Q = (-4096, 0, 0); the columns Q, P, cur; V0 = (-4096, 0, 0), V1 = (4096, 0, 0); dot1 = +2^24 > dot2 = -2^24: V0 */
static const Chg c_s2[] = {
    {MAT + 0, 2, 0xF000}, {MAT + 2, 2, 0}, {MAT + 4, 2, 0}, {MAT + 6, 2, 0}, {MAT + 8, 2, 0}, {MAT + 10, 2, 0x1000}, {MAT + 12, 2, 0}, {MAT + 14, 2, 0xF000}, {MAT + 16, 2, 0},
    {PW, 4, 0}, {PW + 4, 4, 0}, {PW + 8, 4, 0xFFFFF000u}, {QW, 4, 0xFFFFF000u}, {QW + 4, 4, 0}, {QW + 8, 4, 0},
    {V0W, 4, 0xFFFFF000u}, {V0W + 4, 4, 0}, {V0W + 8, 4, 0}, {V1W, 4, 0x1000}, {V1W + 4, 4, 0}, {V1W + 8, 4, 0},
    {VA, 2, 0xF000}, {VA + 2, 2, 0}, {VA + 4, 2, 0}, {VB, 2, 0xF000}, {VB + 2, 2, 0}, {VB + 4, 2, 0},
};
/* the s1 matrix again, a = 0, b = 0x10000000 (hi = 4096): both SVECTORs are (0, 0, 4096), which go to the third column (0, 4096, 0) of length 4096; a tie, both
 * vectors equal */
static const Chg c_s3[] = {
    MAT_S1, PQ_S1,
    {V0W, 4, 0}, {V0W + 4, 4, 0x1000}, {V0W + 8, 4, 0}, {V1W, 4, 0}, {V1W + 4, 4, 0x1000}, {V1W + 8, 4, 0},
    {VA, 2, 0}, {VA + 2, 2, 0x1000}, {VA + 4, 2, 0}, {VB, 2, 0}, {VB + 2, 2, 0}, {VB + 4, 2, 0x1000},
};

#define EXIT_ROW(nm, d0, d1, d2, c0, c1, c2, aa, bb, al) {nm, {{d0, d1, d2}, {c0, c1, c2}, 0x1234, aa, bb, al}, {d0, d1, d2, 0x1234}, NULL, 0}
static const Row rows[] = {
    /* dot << 4 = 2^28 = b: the equal case exits; the pad halfword of dir is copied */
    EXIT_ROW("exit-equal", 4096, 0, 0, 4096, 0, 0, 7, 0x10000000, 0),
    /* dot = -1, << 4 = -16 = b */
    EXIT_ROW("exit-negative", 1, 0, 0, -1, 0, 0, 3, -16, 0),
    /* 3 * 0x7FFF^2 = 0xBFFD0003, << 4 wraps to 0xFFD00030 = -0x2FFFD0 */
    EXIT_ROW("exit-wrap", 0x7FFF, 0x7FFF, 0x7FFF, 0x7FFF, 0x7FFF, 0x7FFF, 1, -0x2FFFD0, 0),
    /* dot = 0 >= b = -1 as signed values */
    EXIT_ROW("exit-signed", 4096, 0, 0, 0, 4096, 0, 5, -1, 0),
    /* 140000 << 4 = 2240000 = b; out is dir */
    EXIT_ROW("exit-alias-dir", 100, 200, 300, 100, 200, 300, 9, 2240000, 1),
    /* out is cur */
    EXIT_ROW("exit-alias-cur", 100, -200, 300, 50, 50, -300, 0, -50000000, 2),
    {"steer-first", {{4096, 0, 0}, {0, 4096, 0}, 0x1234, 4096, 1, 0}, {4096, 0, 0, 0}, c_s1, sizeof(c_s1) / sizeof(c_s1[0])},
    {"steer-first-alias-cur", {{4096, 0, 0}, {0, 4096, 0}, 0x1234, 4096, 1, 2}, {4096, 0, 0, 0}, c_s1, sizeof(c_s1) / sizeof(c_s1[0])},
    {"steer-second", {{-4096, 0, 0}, {0, 4096, 0}, 0x1234, 4096, 1, 0}, {-4096, 0, 0, 0}, c_s2, sizeof(c_s2) / sizeof(c_s2[0])},
    {"steer-second-alias-dir", {{-4096, 0, 0}, {0, 4096, 0}, 0x1234, 4096, 1, 1}, {-4096, 0, 0, 0}, c_s2, sizeof(c_s2) / sizeof(c_s2[0])},
    {"steer-hi", {{4096, 0, 0}, {0, 4096, 0}, 0x1234, 0, 0x10000000, 0}, {0, 4096, 0, 0}, c_s3, sizeof(c_s3) / sizeof(c_s3[0])},
};
#define NROWS (sizeof(rows) / sizeof(rows[0]))

static void want_of(Res *w, const Row *r) {
    Buf bf;
    SVECTOR *o, *d, *c;
    unsigned k;

    pattern(w->win);
    for (k = 0; k < r->nchg; k++) {
        u32 v = r->chg[k].val;

        if (r->chg[k].size == 2)
            st16(w->win, r->chg[k].addr, v);
        else
            st32(w->win, r->chg[k].addr, v);
    }
    mk(&bf, &r->in, &o, &d, &c);
    *o = r->out;
    if (r->nchg != 0 && o->pad == 0)
        o->pad = (s16)init16(VA + 6); /* a steering row: the pad halfword of D_800985FC is the pattern's */
    res_of(w, w->win, &bf);
}

static unsigned fails;

static void rows_run(unsigned *mismatch_per_flaw) {
    static Res cs, ms, want, cm, cc;
    unsigned i;
    int flaw, bad;
    u8 win[WLEN];

    for (i = 0; i < NROWS; i++) {
        const Row *r = &rows[i];
        const char *d;

        want_of(&want, r);
        pattern(win);
        run_c(&cs, win, &r->in, r->name);
        run_m(&ms, win, &r->in, 0, &bad);
        if (bad) {
            fprintf(stderr, "func_80033F04 %s: the model's vectors cannot be normalised\n", r->name);
            fails++;
        }
        if ((d = same(&cs, &want)) != NULL) {
            fprintf(stderr, "func_80033F04 %s: C differs from the literal row in the %s\n", r->name, d);
            fails++;
        }
        if ((d = same(&ms, &want)) != NULL) {
            fprintf(stderr, "func_80033F04 %s: model differs from the literal row in the %s\n", r->name, d);
            fails++;
        }
        /* the collateral-store control: the same stray store into both results agrees between them, the literal row must reject it */
        cm = ms;
        cc = cs;
        cm.win[0x80] ^= 0x5A;
        cc.win[0x80] ^= 0x5A;
        if (same(&cm, &cc) != NULL || same(&cm, &want) == NULL || same(&cc, &want) == NULL) {
            fprintf(stderr, "func_80033F04 %s: the collateral-store control was not rejected\n", r->name);
            fails++;
        }
        for (flaw = 1; flaw <= FLAW_MAX; flaw++) {
            run_m(&cm, win, &r->in, flaw, &bad);
            if (bad || same(&cm, &want) != NULL)
                mismatch_per_flaw[flaw]++;
        }
    }
}

/* ---- the seeded sweep ---- */
static u32 rng_state = 0x33F04u;
static u32 rng(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}
static s16 rcomp(int mode) {
    switch (mode) {
    case 0:
        return (s16)((int)(rng() % 8193u) - 4096);
    case 1:
        return (s16)rng();
    default: {
        static const s16 e[] = {0, 1, -1, 4096, -4096, 0x7FFF, -0x8000, 2048};

        return e[rng() % 8u];
    }
    }
}

void functest_func_80033F04(void) {
    static Res cs, ms, fm;
    static u8 win[WLEN];
    unsigned mism[FLAW_MAX + 1] = {0}, sweep_mism[FLAW_MAX + 1] = {0};
    unsigned k, i, valid = 0, early = 0, steered = 0, pick0 = 0, pick1 = 0, aliased = 0, negb = 0;
    int flaw, bad;
    const char *d;

    fails = c_fails = 0;
    rows_run(mism);
    for (flaw = 1; flaw <= FLAW_MAX; flaw++)
        if (mism[flaw] == 0) {
            fprintf(stderr, "func_80033F04: the flawed model %d was not rejected by the literal rows\n", flaw);
            fails++;
        }
    for (k = 0; k < 6000 && valid < 2500; k++) {
        In in;
        int mode = (int)(rng() % 3u);
        s32 dot;

        for (i = 0; i < 3; i++) {
            in.dir[i] = rcomp(mode);
            in.cur[i] = rcomp((int)(rng() % 3u));
        }
        in.dpad = (s16)rng();
        dot = (s32)((u32)(in.dir[0] * in.cur[0]) + (u32)(in.dir[1] * in.cur[1]) + (u32)(in.dir[2] * in.cur[2]));
        dot = (s32)((u32)dot << 4);
        in.a = (s32)(rng() % 140001u) - 70000;
        switch (rng() % 5u) {
        case 0:
            in.b = dot; /* the equal case */
            break;
        case 1:
            in.b = dot + 1;
            break;
        case 2:
            in.b = dot - 1;
            break;
        case 3:
            in.b = (s32)((rng() % 0x10u) << 24) + (s32)(rng() & 0xFFFFu);
            break;
        default:
            in.b = (s32)rng();
        }
        in.alias = (int)(rng() % 4u);
        if (in.alias == 3)
            in.alias = 0;
        for (i = 0; i < WLEN; i++)
            win[i] = (u8)rng();
        run_m(&ms, win, &in, 0, &bad);
        if (bad)
            continue;
        valid++;
        run_c(&cs, win, &in, "sweep");
        if ((d = same(&cs, &ms)) != NULL) {
            fprintf(stderr, "func_80033F04 sweep %u (dir %d %d %d cur %d %d %d a %d b %d alias %d): C differs from the model in the %s\n", k, in.dir[0], in.dir[1], in.dir[2],
                    in.cur[0], in.cur[1], in.cur[2], in.a, in.b, in.alias, d);
            fails++;
        }
        {
            if (dot >= in.b) {
                early++;
            } else {
                const VECTOR *v0 = (const VECTOR *)(ms.win + (V0W - WLO));
                const VECTOR *v1 = (const VECTOR *)(ms.win + (V1W - WLO));
                s32 d1 = (s32)((u32)(in.dir[0] * v0->vx) + (u32)(in.dir[1] * v0->vy) + (u32)(in.dir[2] * v0->vz));
                s32 d2 = (s32)((u32)(in.dir[0] * v1->vx) + (u32)(in.dir[1] * v1->vy) + (u32)(in.dir[2] * v1->vz));

                steered++;
                if (d2 < d1)
                    pick0++;
                else
                    pick1++;
            }
        }
        if (in.alias != 0)
            aliased++;
        if (in.b < 0)
            negb++;
        for (flaw = 1; flaw <= FLAW_MAX; flaw++) {
            run_m(&fm, win, &in, flaw, &bad);
            if (bad || same(&fm, &ms) != NULL)
                sweep_mism[flaw]++;
        }
    }
    FT_CHECK(fails == 0);
    FT_CHECK(c_fails == 0);
    for (flaw = 1; flaw <= FLAW_MAX; flaw++) {
        if (sweep_mism[flaw] == 0)
            fprintf(stderr, "func_80033F04: the flawed model %d was not rejected by the sweep\n", flaw);
        FT_CHECK(sweep_mism[flaw] != 0);
    }
    /* coverage */
    FT_CHECK(valid >= 2000);
    FT_CHECK(early >= 100 && steered >= 200);
    FT_CHECK(pick0 >= 50 && pick1 >= 50);
    FT_CHECK(aliased >= 200 && negb >= 200);
}
