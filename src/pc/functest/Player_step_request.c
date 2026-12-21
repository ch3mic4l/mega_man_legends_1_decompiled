/* DATA-OK: test fixtures, not game data. The hex literals are RAM offsets of the symbols, request bytes and values derived by hand from the asm. */
/* Coverage of `Player_step_request` (src/main/request_screen_fx.c, FUNCTIONAL: its body matches with the D1 amendment of 2026-11-19, but the extent of Player_request_hold_bits
 * under its u8 index is unproven, so the PC body reads the table word through the RAM image; m7-ubfree2fix r1). It steps the two-phase request in the block at D_800987B0 (+0 active, +1 flags, +2 phase, +4/+5 the arguments of Moji_start_stage_message) on the first player's record:
 *   - active byte 0 (a signed lb): nothing happens; phase (a signed lb) 0 / 1 / 2 / 3 select the four steps, any other value does nothing;
 *   - phase 0: record +9 = 0x10, +0xA = 0, +0x184 = 0 (a word), +0x44D = 0, phase = 1, Moji_start_stage_message(+4, +5), then +0x449 = 1 when flag 0x10;
 *   - phase 2: +0x184 = 0, +0x44D = 0, phase = 3, Moji_start_stage_message(+4, +5);
 *   - phase 1 / 3: bit 1 of record +0 is cleared when flag 1 else set; Moji_work_stop_all when record +9 is 0xB or 0xC; while D_80098A58 & Player_request_hold_bits[+4] holds the request off
 *     nothing more happens (the active byte stays); otherwise phase 1 sets bit 1 again unless flag 4, adds 1 to +0xA when +9 == 0x10 unless flag 8, clears +0x449 on flag 0x10;
 *     phase 3 sets bit 1; both clear the active byte.
 * The model is Player_step_request.s transcribed in its order (registers named as the asm names them) over a copy of the touched RAM; the two callees are recording doubles (the generic
 * hook), so the run also checks the call log (callee, arguments, order). Literal rows give the values hand-derived from the asm; a sweep of 12288 generated states compares
 * the whole touched RAM and the call log against the model; flawed models must be told apart from the C by the same sweep. */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"
#include "wraps.h"

#include <stdio.h>
#include <string.h>

void Player_step_request(void);

#define Q 0x000987B0u   /* D_800987B0, the request record (16 bytes taken) */
#define PL 0x000B51B0u  /* Player_work, the first player's record */
#define PLN 0x5F4u      /* its size */
#define MASK 0x00098A58u /* D_80098A58 */
#define TBL 0x0008DD54u /* Player_request_hold_bits, one word per request */
#define TBLN 256u

typedef struct {
    u8 q[16];
    u8 pl[PLN];
    u32 mask;
    u32 tbl[TBLN];
} Img;

enum { C_NONE = 0, C_53A08 = 1, C_53A30 = 2 };
typedef struct {
    int kind;
    u32 a, b;
} Call;
#define CALLS_MAX 8
typedef struct {
    int n;
    Call c[CALLS_MAX];
} Log;

static Log clog;
static int active;

static long long h_gen(int kind, long long a, long long b, long long c) {
    (void)c;
    FT_CHECK(active);
    if (clog.n >= CALLS_MAX) {
        FT_CHECK(0 && "too many callee calls");
        return 0;
    }
    switch (kind) {
    case FTG_53A08: clog.c[clog.n].kind = C_53A08; clog.c[clog.n].a = (u32)a; clog.c[clog.n].b = (u32)b; clog.n++; break;
    case FTG_53A30: clog.c[clog.n].kind = C_53A30; clog.c[clog.n].a = 0; clog.c[clog.n].b = 0; clog.n++; break;
    default: FT_CHECK(0 && "a callee this test does not expect"); break;
    }
    return 0;
}

static void take(Img *im) {
    memcpy(im->q, ps1ram + Q, sizeof im->q);
    memcpy(im->pl, ps1ram + PL, PLN);
    memcpy(&im->mask, ps1ram + MASK, 4);
    memcpy(im->tbl, ps1ram + TBL, sizeof im->tbl);
}
static void put(const Img *im) {
    memcpy(ps1ram + Q, im->q, sizeof im->q);
    memcpy(ps1ram + PL, im->pl, PLN);
    memcpy(ps1ram + MASK, &im->mask, 4);
    memcpy(ps1ram + TBL, im->tbl, sizeof im->tbl);
}
static int same(const Img *x, const Img *y) {
    return memcmp(x, y, sizeof *x) == 0;
}
static int same_log(const Log *x, const Log *y) {
    int i;

    if (x->n != y->n) {
        return 0;
    }
    for (i = 0; i < x->n; i++) {
        if (x->c[i].kind != y->c[i].kind || x->c[i].a != y->c[i].a || x->c[i].b != y->c[i].b) {
            return 0;
        }
    }
    return 1;
}

enum { F_NONE, F_NOHOLD, F_P3_AS_P1, F_STOP_B_ONLY, F_NO_F09_CHECK, F_F449_ALWAYS, F_ACTIVE_KEPT, F_WRONG_ARG, F_N };
static int flaw;

static void mcall(Log *lg, int kind, u32 a, u32 b) {
    lg->c[lg->n].kind = kind;
    lg->c[lg->n].a = a;
    lg->c[lg->n].b = b;
    lg->n++;
}

/* Player_step_request.s, in its order. s1 = D_800987B0, s0 = the player record */
static void model(Img *im, Log *lg) {
    u8 *s1 = im->q, *s0 = im->pl;
    s32 a0, v0, v1;
    u32 a, b;

    lg->n = 0;
    if ((s8)s1[0] == 0) { /* PS1-layout */
        return;
    }
    a0 = (s8)s1[2]; /* PS1-layout */
    v1 = a0;
    if (a0 == 1) {
        goto L_p1;
    }
    if (a0 < 2) {
        if (a0 == 0) {
            v1 = v1 + 1;
            goto L_p0;
        }
        return;
    }
    if (a0 == 2) {
        goto L_p2;
    }
    if (a0 == 3) {
        goto L_p3;
    }
    return;

L_p0:
    a = s1[4]; /* PS1-layout */
    b = s1[5]; /* PS1-layout */
    s0[9] = 0x10; /* PS1-layout */
    s0[0xA] = 0; /* PS1-layout */
    memset(s0 + 0x184, 0, 4); /* PS1-layout */
    s0[0x44D] = 0; /* PS1-layout */
    s1[2] = (u8)v1; /* PS1-layout */
    mcall(lg, C_53A08, flaw == F_WRONG_ARG ? b : a, flaw == F_WRONG_ARG ? a : b);
    if ((s1[1] & 0x10) != 0 || flaw == F_F449_ALWAYS) { /* PS1-layout */
        s0[0x449] = 1; /* PS1-layout */
    }
    return;

L_p2:
    a = s1[4]; /* PS1-layout */
    b = s1[5]; /* PS1-layout */
    v0 = v1 + 1;
    memset(s0 + 0x184, 0, 4); /* PS1-layout */
    s0[0x44D] = 0; /* PS1-layout */
    s1[2] = (u8)v0; /* PS1-layout */
    mcall(lg, C_53A08, a, b);
    return;

L_p1:
L_p3:
    v0 = s1[1] & 1; /* PS1-layout */
    if (v0 != 0) {
        v0 = s0[0] & 0xFD; /* PS1-layout */
    } else {
        v0 = s0[0] | 2; /* PS1-layout */
    }
    s0[0] = (u8)v0; /* PS1-layout */
    v0 = s0[9]; /* PS1-layout */
    v0 = (u32)(v0 - 0xB) < 2;
    if (flaw == F_STOP_B_ONLY) {
        v0 = s0[9] == 0xB; /* PS1-layout */
    }
    if (v0 != 0) {
        mcall(lg, C_53A30, 0, 0);
    }
    {
        u32 w, t;

        v0 = s1[4]; /* PS1-layout */
        w = im->mask;
        t = im->tbl[v0];
        if ((w & t) != 0 && flaw != F_NOHOLD) {
            return;
        }
    }
    if (a0 == 3 && flaw != F_P3_AS_P1) {
        v0 = s0[0]; /* PS1-layout */
        if (flaw != F_ACTIVE_KEPT) {
            s1[0] = 0; /* PS1-layout */
        }
        s0[0] = (u8)(v0 | 2); /* PS1-layout */
        return;
    }
    if ((s1[1] & 4) == 0) { /* PS1-layout */
        s0[0] = (u8)(s0[0] | 2); /* PS1-layout */
    }
    if ((s1[1] & 8) == 0 && (s0[9] == 0x10 || flaw == F_NO_F09_CHECK)) { /* PS1-layout */
        s0[0xA] = (u8)(s0[0xA] + 1); /* PS1-layout */
    }
    if ((s1[1] & 0x10) != 0) { /* PS1-layout */
        s0[0x449] = 0; /* PS1-layout */
    }
    if (flaw != F_ACTIVE_KEPT) {
        s1[0] = 0; /* PS1-layout */
    }
}

/* run the real function on `in`, give the result image and the call log */
static void run_c(const Img *in, Img *out, Log *lg) {
    put(in);
    clog.n = 0;
    Player_step_request();
    take(out);
    *lg = clog;
}

static void fill_junk(Img *im) {
    u32 i;

    for (i = 0; i < PLN; i++) {
        im->pl[i] = (u8)(0xA5 ^ (i * 7));
    }
    for (i = 0; i < TBLN; i++) {
        im->tbl[i] = 0;
    }
    memset(im->q, 0xC3, sizeof im->q);
    im->mask = 0;
}

typedef struct {
    const char *name;
    u8 active, flags, phase, a4, a5;
    u8 f00, f09, f0A;
    u32 mask, tbl4;
    /* expected: */
    u8 e_active, e_phase, e_f00, e_f09, e_f0A, e_f449, e_f44D;
    u32 e_f184;
    int n;
    Call c[3];
} Row;

#define RECORD_JUNK_449 0xEE /* what the fixture holds in +0x449 / +0x44D / +0x184 before the call */

static const Row rows[] = {
    /* name              act fl   ph  a4  a5   f00  f09 f0A      mask tbl4  | e: act ph f00  f09 f0A f449 f44D f184 */
    {"inactive",           0, 0x1F, 0, 3, 7, 0x00, 0x0B, 5, 0, 0,          0, 0, 0x00, 0x0B, 5, RECORD_JUNK_449, RECORD_JUNK_449, 0xEEEEEEEEu, 0, {{0}}},
    {"phase 0, flag 0x10", 1, 0x10, 0, 3, 7, 0x00, 0x77, 5, 0, 0,          1, 1, 0x00, 0x10, 0, 1, 0, 0, 1, {{C_53A08, 3, 7}}},
    {"phase 0, no 0x10",   1, 0x00, 0, 4, 9, 0x00, 0x77, 5, 0, 0,          1, 1, 0x00, 0x10, 0, RECORD_JUNK_449, 0, 0, 1, {{C_53A08, 4, 9}}},
    {"phase 2",            1, 0x1F, 2, 5, 6, 0x00, 0x77, 5, 0, 0,          1, 3, 0x00, 0x77, 5, RECORD_JUNK_449, 0, 0, 1, {{C_53A08, 5, 6}}},
    /* phase 1, held off: bit 1 of f00 cleared by flag 1, stop_all (f09 = 0xB) */
    {"p1 held, flag 1",    1, 0x01, 1, 2, 0, 0xFF, 0x0B, 5, 0x40000000u, 0x40000000u, 1, 1, 0xFD, 0x0B, 5, RECORD_JUNK_449, RECORD_JUNK_449, 0xEEEEEEEEu, 1, {{C_53A30, 0, 0}}},
    /* phase 1, free (mask & table = 0): flag 0x1D: bit 1 set again? flag 4 is set, so no; flag 8 set: no +0xA; flag 0x10 clears +0x449; f09 = 0x10 */
    {"p1 free, 0x1D",      1, 0x1D, 1, 2, 0, 0x00, 0x10, 5, 0x40000000u, 0x00000000u, 0, 1, 0x00, 0x10, 5, 0, RECORD_JUNK_449, 0xEEEEEEEEu, 0, {{0}}},
    {"p1 free, flags 0",   1, 0x00, 1, 2, 0, 0x00, 0x10, 5, 0,          0,          0, 1, 0x02, 0x10, 6, RECORD_JUNK_449, RECORD_JUNK_449, 0xEEEEEEEEu, 0, {{0}}},
    {"p1 free, f09 0x11",  1, 0x00, 1, 2, 0, 0x00, 0x11, 5, 0,          0,          0, 1, 0x02, 0x11, 5, RECORD_JUNK_449, RECORD_JUNK_449, 0xEEEEEEEEu, 0, {{0}}},
    /* phase 3 */
    {"p3 held, f09 0xC",   1, 0x00, 3, 7, 0, 0x00, 0x0C, 5, 0x00000100u, 0x00000100u, 1, 3, 0x02, 0x0C, 5, RECORD_JUNK_449, RECORD_JUNK_449, 0xEEEEEEEEu, 1, {{C_53A30, 0, 0}}},
    {"p3 free, flag 1",    1, 0x0D, 3, 7, 0, 0xFF, 0x0A, 9, 0x00000100u, 0x00000001u, 0, 3, 0xFF, 0x0A, 9, RECORD_JUNK_449, RECORD_JUNK_449, 0xEEEEEEEEu, 0, {{0}}},
    {"p3 free, flag 0",    1, 0x00, 3, 7, 0, 0x00, 0x10, 9, 0,          0,          0, 3, 0x02, 0x10, 9, RECORD_JUNK_449, RECORD_JUNK_449, 0xEEEEEEEEu, 0, {{0}}},
    /* phase 4, 0x80 (negative) and 0xFF: nothing */
    {"phase 4",            1, 0x1F, 4, 3, 7, 0x00, 0x0B, 5, 0, 0,          1, 4, 0x00, 0x0B, 5, RECORD_JUNK_449, RECORD_JUNK_449, 0xEEEEEEEEu, 0, {{0}}},
    {"phase 0x80",         0x80, 0x1F, 0x80, 3, 7, 0x00, 0x0B, 5, 0, 0,    0x80, 0x80, 0x00, 0x0B, 5, RECORD_JUNK_449, RECORD_JUNK_449, 0xEEEEEEEEu, 0, {{0}}},
    {"phase 0xFF",         0xFF, 0x1F, 0xFF, 3, 7, 0x00, 0x0B, 5, 0, 0,    0xFF, 0xFF, 0x00, 0x0B, 5, RECORD_JUNK_449, RECORD_JUNK_449, 0xEEEEEEEEu, 0, {{0}}},
    /* the active byte is a signed byte: 0x80 is nonzero, so phase 1 runs and clears it */
    {"active 0x80, p1",    0x80, 0x00, 1, 2, 0, 0x00, 0x10, 5, 0, 0,        0, 1, 0x02, 0x10, 6, RECORD_JUNK_449, RECORD_JUNK_449, 0xEEEEEEEEu, 0, {{0}}},
};

static void setup_row(const Row *r, Img *im) {
    fill_junk(im);
    memset(im->pl + 0x449, RECORD_JUNK_449, 1);
    memset(im->pl + 0x44D, RECORD_JUNK_449, 1);
    memset(im->pl + 0x184, 0xEE, 4);
    im->q[0] = r->active;
    im->q[1] = r->flags;
    im->q[2] = r->phase;
    im->q[4] = r->a4;
    im->q[5] = r->a5;
    im->pl[0] = r->f00;
    im->pl[9] = r->f09;
    im->pl[0xA] = r->f0A;
    im->mask = r->mask;
    im->tbl[r->a4] = r->tbl4;
}

static void check_row(const Row *r) {
    Img in, out, m;
    Log lc, lm;
    u32 f184;
    int i;

    setup_row(r, &in);
    run_c(&in, &out, &lc);
    f184 = (u32)out.pl[0x184] | (u32)out.pl[0x185] << 8 | (u32)out.pl[0x186] << 16 | (u32)out.pl[0x187] << 24;
    if (!(out.q[0] == r->e_active && out.q[2] == r->e_phase && out.pl[0] == r->e_f00 && out.pl[9] == r->e_f09 && out.pl[0xA] == r->e_f0A &&
          out.pl[0x449] == r->e_f449 && out.pl[0x44D] == r->e_f44D && f184 == r->e_f184 && lc.n == r->n)) {
        fprintf(stderr, "row \"%s\": active %02X phase %02X f00 %02X f09 %02X f0A %02X f449 %02X f44D %02X f184 %08X calls %d\n", r->name, out.q[0], out.q[2], out.pl[0],
                out.pl[9], out.pl[0xA], out.pl[0x449], out.pl[0x44D], f184, lc.n);
        FT_CHECK(0 && "literal row");
    }
    for (i = 0; i < r->n && i < lc.n; i++) {
        if (lc.c[i].kind != r->c[i].kind || lc.c[i].a != r->c[i].a || lc.c[i].b != r->c[i].b) {
            fprintf(stderr, "row \"%s\": call %d is (%d, %u, %u)\n", r->name, i, lc.c[i].kind, lc.c[i].a, lc.c[i].b);
            FT_CHECK(0 && "literal row call");
        }
    }
    /* the same row through the asm model, and nothing else touched */
    m = in;
    flaw = F_NONE;
    model(&m, &lm);
    FT_CHECK(same(&m, &out));
    FT_CHECK(same_log(&lm, &lc));
}

/* one generated state */
static u32 rng = 0x1234567u;
static u32 next(void) {
    rng = rng * 1664525u + 1013904223u;
    return rng >> 8;
}

static const u8 act_v[] = {0, 1, 0x80, 0xFF};
static const u8 ph_v[] = {0, 1, 2, 3, 4, 0x7F, 0x80, 0xFF};
static const u8 f09_v[] = {0x0A, 0x0B, 0x0C, 0x0D, 0x10, 0x11};
static const u8 f00_v[] = {0x00, 0x02, 0xFD, 0xFF};
static const u8 f0a_v[] = {0, 5, 0xFF};
static const u8 a4_v[] = {0, 3, 0xFF};
static const u8 a5_v[] = {0, 7, 0xEE};

static unsigned long long n_state, n_by_phase[8], n_hold, n_free_p1, n_free_p3, n_stop, n_inc, n_f449_set, n_f449_clr, n_active_clr;
static unsigned long long n_flaw_diff[F_N];

static void one_state(u32 i, u32 pi, u32 fl, u32 fi, u32 hold, u32 ai) {
    Img in, out, m, mf;
    Log lc, lm, lf;
    u32 r = next();
    int f;

    fill_junk(&in);
    in.q[0] = act_v[ai];
    in.q[1] = (u8)fl | (u8)((i & 1) ? 0xE0 : 0);
    in.q[2] = ph_v[pi];
    in.q[4] = a4_v[r % 3];
    in.q[5] = a5_v[(r >> 3) % 3];
    in.pl[0] = f00_v[(r >> 6) & 3];
    in.pl[9] = f09_v[fi];
    in.pl[0xA] = f0a_v[(r >> 8) % 3];
    in.mask = 0x40000000u;
    in.tbl[in.q[4]] = hold ? 0x40000000u : 0;
    /* tables of the other requests hold the bit too, to catch an index slip */
    {
        u32 k;

        for (k = 0; k < TBLN; k++) {
            if (k != in.q[4]) {
                in.tbl[k] = hold ? 0 : 0x40000000u;
            }
        }
    }
    run_c(&in, &out, &lc);
    m = in;
    flaw = F_NONE;
    model(&m, &lm);
    if (!same(&m, &out) || !same_log(&lm, &lc)) {
        fprintf(stderr, "state %u: active %02X flags %02X phase %02X f09 %02X hold %u: C and model differ\n", i, in.q[0], in.q[1], in.q[2], in.pl[9], hold);
    }
    FT_CHECK(same(&m, &out));
    FT_CHECK(same_log(&lm, &lc));
    n_state++;
    if ((s8)in.q[0] != 0) {
        if ((s8)in.q[2] >= 0 && (s8)in.q[2] < 4) {
            n_by_phase[in.q[2]]++;
        } else {
            n_by_phase[4]++;
        }
        if ((in.q[2] == 1 || in.q[2] == 3) && hold) {
            n_hold++;
        }
        if (in.q[2] == 1 && !hold) {
            n_free_p1++;
        }
        if (in.q[2] == 3 && !hold) {
            n_free_p3++;
        }
        if ((in.q[2] == 1 || in.q[2] == 3) && (u8)(in.pl[9] - 0xB) < 2) {
            n_stop++;
        }
        if (out.pl[0xA] != in.pl[0xA] && in.q[2] == 1) {
            n_inc++;
        }
        if (out.pl[0x449] == 1 && in.q[2] == 0) {
            n_f449_set++;
        }
        if (out.pl[0x449] == 0 && in.q[2] == 1) {
            n_f449_clr++;
        }
        if (out.q[0] == 0) {
            n_active_clr++;
        }
    }
    /* flawed models: each must differ from the C on some state */
    for (f = F_NOHOLD; f < F_N; f++) {
        mf = in;
        flaw = f;
        model(&mf, &lf);
        if (!same(&mf, &out) || !same_log(&lf, &lc)) {
            n_flaw_diff[f]++;
        }
    }
    flaw = F_NONE;
}

void functest_Player_step_request(void) {
    static Img saved;
    u32 i, pi, fl, fi, hold, ai;
    int f;
    size_t k;

    take(&saved);
    ft_gen_hook = h_gen;
    active = 1;

    for (k = 0; k < sizeof rows / sizeof rows[0]; k++) {
        check_row(&rows[k]);
    }

    i = 0;
    for (ai = 0; ai < sizeof act_v; ai++) {
        for (pi = 0; pi < sizeof ph_v; pi++) {
            for (fl = 0; fl < 32; fl++) {
                for (fi = 0; fi < sizeof f09_v; fi++) {
                    for (hold = 0; hold < 2; hold++) {
                        one_state(i++, pi, fl, fi, hold, ai);
                    }
                }
            }
        }
    }
    /* coverage: every step, both outcomes of the hold test, the stop call, the +0xA bump, both +0x449 writes, the active byte cleared */
    FT_CHECK(n_state >= 12000);
    for (k = 0; k < 5; k++) {
        FT_CHECK(n_by_phase[k] > 0);
    }
    FT_CHECK(n_hold > 0 && n_free_p1 > 0 && n_free_p3 > 0 && n_stop > 0 && n_inc > 0 && n_f449_set > 0 && n_f449_clr > 0 && n_active_clr > 0);
    for (f = F_NOHOLD; f < F_N; f++) {
        if (n_flaw_diff[f] == 0) {
            fprintf(stderr, "flaw %d is not told apart from the C\n", f);
        }
        FT_CHECK(n_flaw_diff[f] > 0);
    }

    active = 0;
    ft_gen_hook = NULL;
    put(&saved);
}
