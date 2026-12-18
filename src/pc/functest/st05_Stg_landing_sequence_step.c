/* DATA-OK: test fixtures, not game data. The hex literals are record offsets, the constants and the expected stores of the truth table (written from the asm's description, no bytes read from the disc or the EXE). */
/* Equivalence test of `Stg_landing_sequence_step` (MATCHING since m7-fableswarm2) of the st05 overlay (src/ovl/st05/text_8011A194.c; the C symbol of the PC build is st05__Stg_landing_sequence_step; m7-card-t9zl): entry 3 of the mode table
 * St05_attack_actor_shadow_handlers, the state machine of a stage object by its byte f09. The expectation comes from the original asm (Stg_landing_sequence_step.s of the matching build's split), read instruction by instruction: the
 * state f09 (unsigned byte) is looked up in a table of eight (8 or more: nothing happens); s1 = the record + 0x440 (the flag halfword at +0, the halfword counter at +4); the states:
 *
 *   0       nothing
 *   1       byte +0xAC = 0x10; when the byte +0xA4 is 4: counter (+0x444) = 0x78, flags &= 0xFFEF, f09 = f09 + 1
 *   2       when the counter (lhu) is odd, St05_spawn_kind3_fx_at_four_points(record); then the counter is **read again** (the call may change it), decremented and stored; when the result as a signed halfword is 2 the
 *           flags |= 0x10; the counter is read again (lh): when it is 0, halfword +0x46 = 0xF000 and f09 = f09 + 1; at the end the halfword +0x56 = (+0x56 + 6) & 0xFFF
 *   3       byte +0xAC = 0x11; v = halfword +0x46 + 0x80, stored back (halfword) and passed sign-extended: Actor_move_by_heading(record, 0, (s16)v, 0); then the signed halfword +0x16 (read after the call)
 *           << 16 is stored to the word +0x20; when the byte +0xA is not 0, the 14 halfwords at record + 0x186 + 8 * i (i = 0 .. 13) = 0x2108
 *   4       flags = (flags & 0xFE7F) | 0x10; halfwords +0x14 = 0x800, +0x16 = 0xFFFF, +0x18 = 0x2A00, +0x46 = 0xEC00; f09 = 3; byte +0xAD = 0; halfword +0x56 = 0; word +0x1C = (s16 +0x14) << 16,
 *           word +0x24 = (s16 +0x18) << 16, word +0x20 = (s16 +0x16) << 16
 *   5       flags |= 0x180; halfwords +0x14 = 0x400, +0x16 = 0xD800, +0x18 = 0x2100; f09 = 3; byte +0xA = 1; byte +0xAD = 0; halfword +0x46 = 0; words +0x1C, +0x24, +0x20 as in state 4; the 14 halfwords
 *           at +0x186 (stride 8) = 0x2108
 *   6       v = halfword +0x46 + 0x80 stored back and passed sign-extended: Actor_move_by_heading(record, 0, (s16)v, 0); then, when the signed halfword +0x16 (read after the call) is **not below 0**: +0x16 = 0xFFFF,
 *           halfwords +0x48, +0x46, +0x44 = 0, byte +0xAC = 0x13, byte f09 = 0 (stored in the delay slot of the call, so the callee sees it), St05_spawn_kind3_fx_at_four_points(record), and the halfword +0x16 is read again after it;
 *           in either case the word +0x20 = (that halfword, signed) << 16
 *   7       flags &= 0xFE7F; f09 = 0
 *
 * The two callees are **recording doubles** (wraps.h: ft_hook_Actor_move_by_heading, ft_hook_st05_8011CF8C; test doubles of pc_functest only): one log entry per call (callee, the arguments, the record as a RAM
 * offset), then the case's scripted effect (a halfword stored by the callee: the height +0x16 after the move, the counter +0x444 and/or the height after St05_spawn_kind3_fx_at_four_points). Three readings of every row: the
 * literal row (the call log and the stores written by hand from the table above; the expected image is the initial image plus exactly those stores, so every other byte of the whole 2 MiB RAM must stay as it
 * was), `model()` (the asm's control flow on a shadow copy of the RAM, with the same scripted effects) and the C: model == literal == C is required of each row. A seeded sweep compares model and C on random
 * records (every state, every branch is counted). Controls: each of 13 flawed models must fail at least one row or sweep case. */
#include "functest.h"
#include "wraps.h"

#include "common.h"
#include "memmap.h"
#include "ovl/st05obj.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

void st05__Stg_landing_sequence_step(StgRec *obj);
/* the target has the production type (include/ovl/st05obj.h) and the dispatch type of the state tables */
_Static_assert(FT_SAME_TYPE(st05__Stg_landing_sequence_step, Stg_landing_sequence_step), "st05__Stg_landing_sequence_step vs Stg_landing_sequence_step");
_Static_assert(FT_SAME_TYPE(st05__Stg_landing_sequence_step, StgFn), "st05__Stg_landing_sequence_step vs StgFn");

#define R 0x000C9000u /* the record's place in RAM */
#define RSZ 0x500u    /* the record's bytes the function can touch: up to 0x440 + 8, and 0x186 + 8 * 14 */
#define MAXEV 8

enum { EV_MOVE = 1, EV_CF };
typedef struct {
    int kind;
    long long a, b, c; /* EV_MOVE: record offset, (a << 32 | c), the angle; EV_CF: record offset, 0, the byte f09 at the call */
} Ev;
typedef struct {
    int n;
    Ev e[MAXEV];
} Evs;

typedef struct {
    int mv_y_set, cf_cnt_set, cf_y_set; /* scripted effects: the move stores mv_y at +0x16; St05_spawn_kind3_fx_at_four_points stores cf_cnt at +0x444 and/or cf_y at +0x16 */
    s16 mv_y, cf_cnt, cf_y;
} Fx;

typedef unsigned long long U64;
typedef struct {
    u32 off, len;
    U64 val;
} St;

static u8 base_ram[PS1_RAM_SIZE], keep_ram[PS1_RAM_SIZE], c_ram[PS1_RAM_SIZE], m_ram[PS1_RAM_SIZE], exp_ram[PS1_RAM_SIZE];
static Evs c_ev, m_ev, w_ev;
static const Fx *cur_fx;

static void put(u8 *ram, u32 off, u32 len, U64 v) {
    u32 k;

    for (k = 0; k < len; k++) {
        ram[off + k] = (u8)(v >> (8 * k));
    }
}
static U64 get(const u8 *ram, u32 off, u32 len) {
    U64 v = 0;
    u32 k;

    for (k = 0; k < len; k++) {
        v |= (U64)ram[off + k] << (8 * k);
    }
    return v;
}

static void ev_add(Evs *l, int kind, long long a, long long b, long long c) {
    if (l->n < MAXEV) {
        l->e[l->n].kind = kind;
        l->e[l->n].a = a;
        l->e[l->n].b = b;
        l->e[l->n].c = c;
        l->n++;
    } else {
        l->n = MAXEV + 1; /* overflow: never equal to a model's list */
    }
}

static int ev_equal(const Evs *x, const Evs *y) {
    int k;

    if (x->n != y->n || x->n > MAXEV) {
        return 0;
    }
    for (k = 0; k < x->n; k++) {
        if (x->e[k].kind != y->e[k].kind || x->e[k].a != y->e[k].a || x->e[k].b != y->e[k].b || x->e[k].c != y->e[k].c) {
            return 0;
        }
    }
    return 1;
}

static void ev_report(const char *what, const Evs *g, const Evs *w) {
    int k;

    fprintf(stderr, "Stg_landing_sequence_step(%s): %d calls, want %d\n", what, g->n, w->n);
    for (k = 0; k < g->n && k < w->n && k < MAXEV; k++) {
        if (g->e[k].kind != w->e[k].kind || g->e[k].a != w->e[k].a || g->e[k].b != w->e[k].b || g->e[k].c != w->e[k].c) {
            fprintf(stderr, "  call %d: kind %d (0x%llX, 0x%llX, 0x%llX), want kind %d (0x%llX, 0x%llX, 0x%llX)\n", k, g->e[k].kind, (unsigned long long)g->e[k].a,
                    (unsigned long long)g->e[k].b, (unsigned long long)g->e[k].c, w->e[k].kind, (unsigned long long)w->e[k].a, (unsigned long long)w->e[k].b, (unsigned long long)w->e[k].c);
            break;
        }
    }
}

/* ---- the doubles of the C run ---- */
static void h_move(u8 *rec, s32 a, s32 b, s32 c) {
    ev_add(&c_ev, EV_MOVE, (long long)(rec - ps1ram), (long long)((unsigned long long)(u32)a << 32) | (u32)c, b);
    if (cur_fx->mv_y_set) {
        put(ps1ram, R + 0x16, 2, (u16)cur_fx->mv_y);
    }
}
static void h_cf(u8 *rec) {
    ev_add(&c_ev, EV_CF, (long long)(rec - ps1ram), 0, ps1ram[R + 9]);
    if (cur_fx->cf_cnt_set) {
        put(ps1ram, R + 0x444, 2, (u16)cur_fx->cf_cnt);
    }
    if (cur_fx->cf_y_set) {
        put(ps1ram, R + 0x16, 2, (u16)cur_fx->cf_y);
    }
}

typedef enum {
    F_NONE,
    F_CNT_BEFORE,   /* state 2: the counter is read before the call */
    F_ODD_ZERO,     /* state 2: the call when the counter is nonzero */
    F_LE2,          /* state 2: flag 0x10 when the result is at most 2 */
    F_ANG_UNSIGNED, /* states 3 and 6: the angle passed unsigned (zero-extended) */
    F_HEIGHT_EARLY, /* states 3 and 6: the height word from the halfword read before the call */
    F_STATE_BYTE,   /* state 3: the loop when the byte +0xB is not 0 (instead of +0xA) */
    F_LOOP13,       /* the 14 halfwords as 13 */
    F_A4_GE,        /* state 1: fA4 at least 4 */
    F_MASK_7FF,     /* state 2: f56 masked with 0x7FF */
    F_CALL_FIRST,   /* state 6: f09 cleared after the call */
    F_GT0,          /* state 6: pos.y above 0 (instead of not below) */
    F_NO_10,        /* state 4: the flag 0x10 not set */
    F_WRAP8,        /* the state taken modulo 8 */
    F_NFLAW
} Flaw;

/* the asm over a shadow RAM; records its calls in `out`; the same scripted effects as the C run */
static void model(u8 *m, const Fx *fx, Flaw f, Evs *out) {
    u32 st = get(m, R + 9, 1);
    u32 s1 = R + 0x440;
    int i, n;
    s32 v;

    out->n = 0;
    if (f == F_WRAP8) {
        st &= 7;
    }
    if (st >= 8) {
        return;
    }
    switch (st) {
    case 0:
        break;
    case 1:
        put(m, R + 0xAC, 1, 0x10);
        if (f == F_A4_GE ? get(m, R + 0xA4, 1) >= 4 : get(m, R + 0xA4, 1) == 4) {
            put(m, s1 + 4, 2, 0x78);
            put(m, s1, 2, get(m, s1, 2) & 0xFFEF);
            put(m, R + 9, 1, get(m, R + 9, 1) + 1);
        }
        break;
    case 2: {
        u32 pre = get(m, s1 + 4, 2);

        if (f == F_ODD_ZERO ? pre != 0 : (pre & 1) != 0) {
            ev_add(out, EV_CF, R, 0, get(m, R + 9, 1));
            if (fx->cf_cnt_set) {
                put(m, R + 0x444, 2, (u16)fx->cf_cnt);
            }
            if (fx->cf_y_set) {
                put(m, R + 0x16, 2, (u16)fx->cf_y);
            }
        }
        v = (s32)(f == F_CNT_BEFORE ? pre : get(m, s1 + 4, 2)) - 1;
        put(m, s1 + 4, 2, (u16)v);
        if (f == F_LE2 ? (s16)v <= 2 : (s16)v == 2) {
            put(m, s1, 2, get(m, s1, 2) | 0x10);
        }
        if ((s16)get(m, s1 + 4, 2) == 0) {
            put(m, R + 0x46, 2, 0xF000);
            put(m, R + 9, 1, get(m, R + 9, 1) + 1);
        }
        put(m, R + 0x56, 2, (get(m, R + 0x56, 2) + 6) & (f == F_MASK_7FF ? 0x7FF : 0xFFF));
        break;
    }
    case 3:
    case 6: {
        u32 pre_y;

        if (st == 3) {
            put(m, R + 0xAC, 1, 0x11);
        }
        v = (s32)get(m, R + 0x46, 2) + 0x80;
        put(m, R + 0x46, 2, (u16)v);
        ev_add(out, EV_MOVE, R, 0, f == F_ANG_UNSIGNED ? (long long)(u16)v : (long long)(s16)v);
        pre_y = get(m, R + 0x16, 2);
        if (fx->mv_y_set) {
            put(m, R + 0x16, 2, (u16)fx->mv_y);
        }
        if (st == 3) {
            put(m, R + 0x20, 4, (u32)(s32)(s16)(f == F_HEIGHT_EARLY ? pre_y : get(m, R + 0x16, 2)) << 16);
            if (f == F_STATE_BYTE ? get(m, R + 0xB, 1) != 0 : get(m, R + 0xA, 1) != 0) {
                n = f == F_LOOP13 ? 13 : 14;
                for (i = 0; i < n; i++) {
                    put(m, R + 0x186 + 8 * i, 2, 0x2108);
                }
            }
        } else {
            int ge = (s16)get(m, R + 0x16, 2) >= 0;

            if (f == F_GT0) {
                ge = (s16)get(m, R + 0x16, 2) > 0;
            }
            if (ge) {
                put(m, R + 0x16, 2, 0xFFFF);
                put(m, R + 0x48, 2, 0);
                put(m, R + 0x46, 2, 0);
                put(m, R + 0x44, 2, 0);
                put(m, R + 0xAC, 1, 0x13);
                if (f != F_CALL_FIRST) {
                    put(m, R + 9, 1, 0);
                }
                ev_add(out, EV_CF, R, 0, get(m, R + 9, 1));
                if (f == F_CALL_FIRST) {
                    put(m, R + 9, 1, 0);
                }
                if (fx->cf_cnt_set) {
                    put(m, R + 0x444, 2, (u16)fx->cf_cnt);
                }
                if (fx->cf_y_set) {
                    put(m, R + 0x16, 2, (u16)fx->cf_y);
                }
            }
            put(m, R + 0x20, 4, (u32)(s32)(s16)get(m, R + 0x16, 2) << 16);
        }
        break;
    }
    case 4:
    case 5: {
        int five = st == 5;

        if (five) {
            put(m, s1, 2, get(m, s1, 2) | 0x180);
        } else {
            put(m, s1, 2, (get(m, s1, 2) & 0xFE7F) | (f == F_NO_10 ? 0 : 0x10));
        }
        put(m, R + 0x14, 2, five ? 0x400 : 0x800);
        put(m, R + 0x16, 2, five ? 0xD800 : 0xFFFF);
        put(m, R + 0x18, 2, five ? 0x2100 : 0x2A00);
        if (!five) {
            put(m, R + 0x46, 2, 0xEC00);
        }
        put(m, R + 9, 1, 3);
        if (five) {
            put(m, R + 0xA, 1, 1);
        }
        put(m, R + 0xAD, 1, 0);
        if (five) {
            put(m, R + 0x46, 2, 0);
        } else {
            put(m, R + 0x56, 2, 0);
        }
        put(m, R + 0x1C, 4, (u32)(s32)(s16)get(m, R + 0x14, 2) << 16);
        put(m, R + 0x24, 4, (u32)(s32)(s16)get(m, R + 0x18, 2) << 16);
        put(m, R + 0x20, 4, (u32)(s32)(s16)get(m, R + 0x16, 2) << 16);
        if (five) {
            for (i = 0; i < 14; i++) {
                put(m, R + 0x186 + 8 * i, 2, 0x2108);
            }
        }
        break;
    }
    case 7:
        put(m, s1, 2, get(m, s1, 2) & 0xFE7F);
        put(m, R + 9, 1, 0);
        break;
    }
}

static int rej[F_NFLAW];

static int cmp_img(const char *what, const char *which, const u8 *want, const u8 *got) {
    u32 k;

    for (k = 0; k < PS1_RAM_SIZE; k++) {
        if (want[k] != got[k]) {
            fprintf(stderr, "Stg_landing_sequence_step(%s): %s differs at RAM 0x%X: 0x%02X, want 0x%02X\n", what, which, k, got[k], want[k]);
            return 1;
        }
    }
    return 0;
}

/* one case: the initial image is `base_ram`; `lit` (may be NULL) the literal expectation */
static void run_case(const char *what, const Fx *fx, const Evs *lit_ev, const St *post, int npost, int sweep) {
    static u8 fl_ram[PS1_RAM_SIZE];
    static Evs fl_ev;
    int ok = 1, f, k;

    cur_fx = fx;
    memcpy(ps1ram, base_ram, PS1_RAM_SIZE);
    c_ev.n = 0;
    st05__Stg_landing_sequence_step((StgRec *)(ps1ram + R));
    memcpy(c_ram, ps1ram, PS1_RAM_SIZE);

    memcpy(m_ram, base_ram, PS1_RAM_SIZE);
    model(m_ram, fx, F_NONE, &m_ev);
    if (!ev_equal(&c_ev, &m_ev)) {
        ev_report(what, &c_ev, &m_ev);
        ok = 0;
    }
    if (cmp_img(what, "the C against the model", m_ram, c_ram)) {
        ok = 0;
    }
    if (lit_ev != NULL) {
        memcpy(exp_ram, base_ram, PS1_RAM_SIZE);
        for (k = 0; k < npost; k++) {
            put(exp_ram, post[k].off, post[k].len, post[k].val);
        }
        if (!ev_equal(lit_ev, &m_ev)) {
            ev_report("the model against the literal row", &m_ev, lit_ev);
            ok = 0;
        }
        if (!ev_equal(lit_ev, &c_ev)) {
            ev_report("the literal row", &c_ev, lit_ev);
            ok = 0;
        }
        if (cmp_img(what, "the literal image against the C", exp_ram, c_ram) || cmp_img(what, "the literal image against the model", exp_ram, m_ram)) {
            ok = 0;
        }
    }
    FT_CHECK(ok);
    (void)sweep;
    for (f = F_NONE + 1; f < F_NFLAW; f++) {
        memcpy(fl_ram, base_ram, PS1_RAM_SIZE);
        model(fl_ram, fx, (Flaw)f, &fl_ev);
        if (!ev_equal(&fl_ev, &c_ev) || memcmp(fl_ram, c_ram, PS1_RAM_SIZE) != 0) {
            rej[f]++;
        }
    }
}

static u32 rng_state = 0x11B0B4u;
static u32 rng(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}

#define NOFX ((Fx){0, 0, 0, 0, 0, 0})
#define W(o, l, v) put(base_ram, R + (o), (l), (v))
#define P(o, l, v) \
    do {           \
        post[np].off = R + (o); \
        post[np].len = (l);     \
        post[np].val = (v);     \
        np++;                   \
    } while (0)

static void fresh(void) {
    memset(base_ram, 0x5A, PS1_RAM_SIZE);
}

static void row_events(Evs *e, int n, const Ev *list) {
    int k;

    e->n = n;
    for (k = 0; k < n; k++) {
        e->e[k] = list[k];
    }
}

void functest_st05_Stg_landing_sequence_step(void) {
    St post[40] = {{0, 0, 0}};
    Ev evl[4];
    Fx fx;
    int np, i, k;
    u32 base_state;

    memcpy(keep_ram, ps1ram, PS1_RAM_SIZE);
    ft_hook_Actor_move_by_heading = h_move;
    ft_hook_st05_8011CF8C = h_cf;
    memset(rej, 0, sizeof rej);

    /* 1. the literal rows */
    /* state 0, 8 and 0xFF: nothing */
    for (k = 0; k < 3; k++) {
        static const u8 st[3] = {0, 8, 0xFF};

        fresh();
        W(9, 1, st[k]);
        row_events(&w_ev, 0, evl);
        run_case("nothing", &(Fx){0, 0, 0, 0, 0, 0}, &w_ev, post, 0, 0);
    }

    /* state 1, fA4 = 3: only byte AC */
    fresh();
    W(9, 1, 1);
    W(0xA4, 1, 3);
    np = 0;
    P(0xAC, 1, 0x10);
    row_events(&w_ev, 0, evl);
    fx = NOFX;
    run_case("state 1, fA4 3", &fx, &w_ev, post, np, 0);

    /* state 1, fA4 = 4 */
    fresh();
    W(9, 1, 1);
    W(0xA4, 1, 4);
    W(0x440, 2, 0xFFFF);
    np = 0;
    P(0xAC, 1, 0x10);
    P(0x444, 2, 0x78);
    P(0x440, 2, 0xFFEF);
    P(9, 1, 2);
    run_case("state 1, fA4 4", &fx, &w_ev, post, np, 0);

    /* state 2, counter 3 (odd): the call, then 2: flag 0x10; f56 = 0xFFE + 6 & 0xFFF = 4 */
    fresh();
    W(9, 1, 2);
    W(0x444, 2, 3);
    W(0x440, 2, 0);
    W(0x56, 2, 0xFFE);
    np = 0;
    P(0x444, 2, 2);
    P(0x440, 2, 0x10);
    P(0x56, 2, 4);
    evl[0] = (Ev){EV_CF, R, 0, 2};
    row_events(&w_ev, 1, evl);
    run_case("state 2, counter 3", &fx, &w_ev, post, np, 0);

    /* state 2, counter 1: the call, 0: f46 = 0xF000, f09 = 3 */
    fresh();
    W(9, 1, 2);
    W(0x444, 2, 1);
    W(0x440, 2, 0x0180);
    W(0x56, 2, 0x100);
    np = 0;
    P(0x444, 2, 0);
    P(0x46, 2, 0xF000);
    P(9, 1, 3);
    P(0x56, 2, 0x106);
    run_case("state 2, counter 1", &fx, &w_ev, post, np, 0);

    /* state 2, counter 0 (even): no call, the counter wraps to 0xFFFF (-1: neither 2 nor 0) */
    fresh();
    W(9, 1, 2);
    W(0x444, 2, 0);
    W(0x56, 2, 0);
    np = 0;
    P(0x444, 2, 0xFFFF);
    P(0x56, 2, 6);
    row_events(&w_ev, 0, evl);
    run_case("state 2, counter 0", &fx, &w_ev, post, np, 0);

    /* state 2, counter 4 (even): 3, nothing else */
    fresh();
    W(9, 1, 2);
    W(0x444, 2, 4);
    np = 0;
    P(0x444, 2, 3);
    P(0x56, 2, (0x5A5A + 6) & 0xFFF);
    run_case("state 2, counter 4", &fx, &w_ev, post, np, 0);

    /* state 2, counter 3 and the callee sets it to 8 afterwards: the counter read after the call, 7 */
    fresh();
    W(9, 1, 2);
    W(0x444, 2, 3);
    W(0x56, 2, 0x10);
    fx = (Fx){0, 1, 0, 0, 8, 0};
    np = 0;
    P(0x444, 2, 7);
    P(0x56, 2, 0x16);
    evl[0] = (Ev){EV_CF, R, 0, 2};
    row_events(&w_ev, 1, evl);
    run_case("state 2, the call changes the counter", &fx, &w_ev, post, np, 0);

    /* state 2, counter 3 and the callee sets it to 1: after the decrement it is 0, f09 = 3 */
    fresh();
    W(9, 1, 2);
    W(0x444, 2, 3);
    W(0x56, 2, 0x10);
    fx = (Fx){0, 1, 0, 0, 1, 0};
    np = 0;
    P(0x444, 2, 0);
    P(0x46, 2, 0xF000);
    P(9, 1, 3);
    P(0x56, 2, 0x16);
    run_case("state 2, the call sets the counter to 1", &fx, &w_ev, post, np, 0);

    /* state 3, state byte 0: f46 = 0x7FC0 + 0x80 = 0x8040, passed as -0x7FC0; height 0x1234 << 16 */
    fresh();
    W(9, 1, 3);
    W(0x46, 2, 0x7FC0);
    W(0x16, 2, 0x1234);
    W(0xA, 1, 0);
    np = 0;
    P(0xAC, 1, 0x11);
    P(0x46, 2, 0x8040);
    P(0x20, 4, 0x12340000);
    evl[0] = (Ev){EV_MOVE, R, 0, -0x7FC0};
    row_events(&w_ev, 1, evl);
    fx = NOFX;
    run_case("state 3, no loop", &fx, &w_ev, post, np, 0);

    /* state 3 with the move setting the height to -0x10: the height word read after the call, 0xFFF00000; state byte 1: the 14 halfwords */
    fresh();
    W(9, 1, 3);
    W(0x46, 2, 0xFFFF);
    W(0x16, 2, 0x1234);
    W(0xA, 1, 1);
    fx = (Fx){1, 0, 0, -0x10, 0, 0};
    np = 0;
    P(0xAC, 1, 0x11);
    P(0x46, 2, 0x7F);
    P(0x16, 2, 0xFFF0);
    P(0x20, 4, 0xFFF00000);
    for (i = 0; i < 14; i++) {
        P(0x186 + 8 * i, 2, 0x2108);
    }
    evl[0] = (Ev){EV_MOVE, R, 0, 0x7F};
    row_events(&w_ev, 1, evl);
    run_case("state 3, loop", &fx, &w_ev, post, np, 0);

    /* state 4 */
    fresh();
    W(9, 1, 4);
    W(0x440, 2, 0x0180);
    np = 0;
    P(0x440, 2, 0x0010);
    P(0x14, 2, 0x800);
    P(0x16, 2, 0xFFFF);
    P(0x18, 2, 0x2A00);
    P(0x46, 2, 0xEC00);
    P(9, 1, 3);
    P(0xAD, 1, 0);
    P(0x56, 2, 0);
    P(0x1C, 4, 0x08000000);
    P(0x24, 4, 0x2A000000);
    P(0x20, 4, 0xFFFF0000);
    row_events(&w_ev, 0, evl);
    fx = NOFX;
    run_case("state 4", &fx, &w_ev, post, np, 0);

    /* state 5 */
    fresh();
    W(9, 1, 5);
    W(0x440, 2, 0x0001);
    np = 0;
    P(0x440, 2, 0x0181);
    P(0x14, 2, 0x400);
    P(0x16, 2, 0xD800);
    P(0x18, 2, 0x2100);
    P(9, 1, 3);
    P(0xA, 1, 1);
    P(0xAD, 1, 0);
    P(0x46, 2, 0);
    P(0x1C, 4, 0x04000000);
    P(0x24, 4, 0x21000000);
    P(0x20, 4, 0xD8000000);
    for (i = 0; i < 14; i++) {
        P(0x186 + 8 * i, 2, 0x2108);
    }
    run_case("state 5", &fx, &w_ev, post, np, 0);

    /* state 6, height -5: the move only; the word +0x20 = -5 << 16 */
    fresh();
    W(9, 1, 6);
    W(0x46, 2, 0x100);
    W(0x16, 2, 0xFFFB);
    np = 0;
    P(0x46, 2, 0x180);
    P(0x20, 4, 0xFFFB0000);
    evl[0] = (Ev){EV_MOVE, R, 0, 0x180};
    row_events(&w_ev, 1, evl);
    run_case("state 6, below 0", &fx, &w_ev, post, np, 0);

    /* state 6, height 0: the reset and the call; f09 = 0 first */
    fresh();
    W(9, 1, 6);
    W(0x46, 2, 0x100);
    W(0x16, 2, 0);
    np = 0;
    P(0x46, 2, 0);
    P(0x16, 2, 0xFFFF);
    P(0x48, 2, 0);
    P(0x44, 2, 0);
    P(0xAC, 1, 0x13);
    P(9, 1, 0);
    P(0x20, 4, 0xFFFF0000);
    evl[0] = (Ev){EV_MOVE, R, 0, 0x180};
    evl[1] = (Ev){EV_CF, R, 0, 0};
    row_events(&w_ev, 2, evl);
    run_case("state 6, at 0", &fx, &w_ev, post, np, 0);

    /* state 6, the move sets the height to 0x10 (not below 0 now) and the call sets it to 0x20: the word is 0x20 << 16 */
    fresh();
    W(9, 1, 6);
    W(0x46, 2, 0xFF80);
    W(0x16, 2, 0xFFF0);
    fx = (Fx){1, 0, 1, 0x10, 0, 0x20};
    np = 0;
    P(0x46, 2, 0);
    P(0x16, 2, 0x20);
    P(0x48, 2, 0);
    P(0x44, 2, 0);
    P(0xAC, 1, 0x13);
    P(9, 1, 0);
    P(0x20, 4, 0x00200000);
    evl[0] = (Ev){EV_MOVE, R, 0, 0};
    evl[1] = (Ev){EV_CF, R, 0, 0};
    row_events(&w_ev, 2, evl);
    run_case("state 6, effects", &fx, &w_ev, post, np, 0);

    /* state 7 */
    fresh();
    W(9, 1, 7);
    W(0x440, 2, 0xFFFF);
    np = 0;
    P(0x440, 2, 0xFE7F);
    P(9, 1, 0);
    row_events(&w_ev, 0, evl);
    fx = NOFX;
    run_case("state 7", &fx, &w_ev, post, np, 0);

    /* 2. the seeded sweep: random records, random scripted effects */
    for (k = 0; k < 600; k++) {
        u32 j;

        for (j = 0; j < PS1_RAM_SIZE; j += 4) {
            u32 r = rng();
            memcpy(base_ram + j, &r, 4);
        }
        base_state = k % 10;
        base_ram[R + 9] = (u8)(k % 25 < 20 ? base_state : rng());
        if ((rng() & 3) == 0) {
            base_ram[R + 0xA4] = 4;
        }
        if (rng() & 1) {
            put(base_ram, R + 0x444, 2, (rng() & 1) ? (rng() % 6) : rng());
        }
        if (rng() & 1) {
            put(base_ram, R + 0x16, 2, (rng() & 3) ? (u16)(rng() % 9 - 4) : rng());
        }
        if ((rng() & 3) == 0) {
            put(base_ram, R + 0x46, 2, 0x7F00 + (rng() & 0xFF));
        }
        base_ram[R + 0xA] = (rng() & 3) ? 0 : (u8)rng();
        base_ram[R + 0xB] = (u8)rng();
        fx = (Fx){(int)(rng() & 1), (int)(rng() & 1), (int)(rng() & 1), (s16)(rng() % 7 - 3), (s16)(rng() % 6), (s16)(rng() % 7 - 3)};
        run_case("sweep", &fx, NULL, NULL, 0, 1);
    }

    for (i = F_NONE + 1; i < F_NFLAW; i++) {
        if (rej[i] == 0) {
            fprintf(stderr, "Stg_landing_sequence_step: flawed model %d was never rejected\n", i);
        }
        FT_CHECK(rej[i] > 0);
    }

    ft_hook_Actor_move_by_heading = NULL;
    ft_hook_st05_8011CF8C = NULL;
    memcpy(ps1ram, keep_ram, PS1_RAM_SIZE);
}
