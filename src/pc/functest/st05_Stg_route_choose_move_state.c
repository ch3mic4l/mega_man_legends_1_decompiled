/* DATA-OK: test fixtures, not game data. The hex literals are record offsets, the constants and the expected stores of the truth table (written from the asm's description, no bytes read from the disc or the EXE). */
/* Equivalence test of the FUNCTIONAL `Stg_route_choose_move_state` of the st05 overlay (src/ovl/st05/stage_objects.c; the C symbol of the PC build is st05__Stg_route_choose_move_state; m7-card-t9zp): the object's next
 * move by its state f09, which St05_step_landing_actor_states calls while bit 0 of the flag halfword f440 is set. The expectation comes from the original asm (Stg_route_choose_move_state.s of the matching build's split),
 * read instruction by instruction. E = the record + 0x440; the table T = St05_dash_route_points (8-byte entries x, y, z, w); the player's position PL = Player_work + 0x14. The halfword E+4 (+0x444) is cleared
 * first (in the delay slot of the range test). f09 outside 1..10: nothing more. The states by f09:
 *
 *   1   wanted = byte E+0xEE, cur = byte E+0xED; equal: done. Else a = ((cur - wanted + 4) << 10, + 0x800 when wanted is 3) & 0xFFF; h = the signed halfword +0x56; around = a - (h - 0x1000), gap = a - h;
 *       gap below 0: a += 0x1000 when around < h - a; otherwise a += 0x1000 when around < gap. Then the 8 bytes at +0x14 go to E+0xB8, the 8 bytes T[cur] to E+0xC0, the halfword E+0xC6 = a, the
 *       halfword E+0xBE = +0x56; at T[cur].x == the halfword +0x14 and T[cur].z == the halfword +0x18: f09 = 3, else f09 = 5, byte E+0xE8 = 0, the halfword E+0 |= 0x40.
 *   3   E+4 = 10, then St05_step_actor_response_transition(record) (a double here).
 *   5   E+0 has bit 0x40: f09 = 3 and the bit is cleared; else f09 = 1 and E+4 = 0x1E.
 *   6   f09 = 1, E+4 = 0xF.   7   f09 = 1, E+4 = 0x1E.   8   f09 = 1, E+4 = 0x5A.
 *   9   E+0 has bit 0x200 and the halfwords +0x14, +0x18 are T[1].x, T[1].z: f09 = 1, the halfword +0xA = 0, E+4 = 10, done. Else the 8 bytes at +0x14 go to E+0xB8, T[byte E+0xEE] to E+0xC0, the
 *       bearing Bearing_between_svec(E+0xC0, PL) (a double) is stored as a halfword at E+0xC6, the halfword +0x56 (read after the call) at E+0xBE, byte E+0xE8 = 0, f09 = 5.
 *  10   E+0 &= 0xFFBF; the signed halfword +0x6E at 0 or less: E+0 &= 0xFF3F, f09 = 0xB, +0xA = 0, done; the bytes E+0xED and E+0xEE equal: f09 = 1, +0xA = 0, E+4 = 1, done; else as state 9's turn
 *       but with the entry T[byte E+0xED].
 *
 * The two callees are **recording doubles** (wraps.h: ft_hook_Bearing_between_svec and the FTG_ST05_D6F8 entry of the generic hook; test doubles of pc_functest only): one log entry per call (the kind,
 * the argument offsets, and the turn block, f09, E+0xE8, E+4 and the heading as they are at the call, so the order of the stores against the call is pinned), then the case's scripted effect (the
 * value the bearing returns, a heading stored after it, the state and the +0xA halfword the turn step sets). Three readings of every row: the literal row (written by hand from the table above:
 * the call log by kind and arguments, and the stores; the expected image is the initial image plus exactly those stores, so every other byte of the whole 2 MiB RAM must stay as it was),
 * `model()` (the asm's control flow on a shadow copy of the RAM) and the C: model == literal == C is required of each row. A seeded sweep compares model and C on random records (the branches
 * are counted). Controls: each of the flawed models must fail at least one case. */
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

void st05__Stg_route_choose_move_state(StgRec *obj);
_Static_assert(FT_SAME_TYPE(st05__Stg_route_choose_move_state, Stg_route_choose_move_state), "st05__Stg_route_choose_move_state vs Stg_route_choose_move_state");

#define R 0x000C9000u  /* the record's place in RAM */
#define TB 0x00131A14u /* St05_dash_route_points */
#define PL 0x000B51C4u /* Player_work + 0x14, the player's position */
#define E (R + 0x440u)
#define RLO 0x000C8000u /* the windows the cases write: the record and the table */
#define RLEN 0x4000u
#define TLO 0x00131A00u
#define TLEN 0x900u
#define MAXEV 4

typedef unsigned long long U64;
typedef struct {
    int kind; /* 1: the bearing (a, b = the argument offsets), 2: the turn step St05_step_actor_response_transition (a = the record offset) */
    long long a, b;
    U64 blk_b8, blk_c0;
    int f09, e8, hw4, h56;
} Ev;
typedef struct {
    int n;
    Ev e[MAXEV];
} Evs;
typedef struct {
    u32 off, len;
    U64 val;
} St;
typedef struct {
    s32 bear_ret;
    int h56_set;
    u16 h56;
    int d6_set;
    u8 d6_f09;
    u16 d6_a;
} Fx; /* the scripted effects of the doubles */

static u8 keep_ram[PS1_RAM_SIZE], base_ram[PS1_RAM_SIZE], c_ram[PS1_RAM_SIZE], m_ram[PS1_RAM_SIZE], exp_ram[PS1_RAM_SIZE], fl_ram[PS1_RAM_SIZE];
static Evs c_ev, m_ev, w_ev, fl_ev;
static Fx fx;
static int pos_ok;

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
static s32 gets16(const u8 *ram, u32 off) {
    return (s16)get(ram, off, 2);
}
static void copy8(u8 *ram, u32 from, u32 to) {
    u8 t[8];

    memcpy(t, ram + from, 8);
    memcpy(ram + to, t, 8);
}

static void ev_add(Evs *l, const u8 *ram, int kind, long long a, long long b) {
    if (l->n < MAXEV) {
        Ev *e = &l->e[l->n];

        memset(e, 0, sizeof *e);
        e->kind = kind;
        e->a = a;
        e->b = b;
        e->blk_b8 = get(ram, E + 0xB8, 8);
        e->blk_c0 = get(ram, E + 0xC0, 8);
        e->f09 = (int)get(ram, R + 9, 1);
        e->e8 = (int)get(ram, E + 0xE8, 1);
        e->hw4 = (int)get(ram, E + 4, 2);
        e->h56 = (int)get(ram, R + 0x56, 2);
        l->n++;
    } else {
        l->n = MAXEV + 1;
    }
}
static int ev_equal(const Evs *x, const Evs *y) {
    int k;

    if (x->n != y->n || x->n > MAXEV) {
        return 0;
    }
    for (k = 0; k < x->n; k++) {
        if (memcmp(&x->e[k], &y->e[k], sizeof(Ev)) != 0) {
            return 0;
        }
    }
    return 1;
}
/* the literal rows pin the kind and the arguments */
static int ev_equal_lit(const Evs *x, const Evs *y) {
    int k;

    if (x->n != y->n || x->n > MAXEV) {
        return 0;
    }
    for (k = 0; k < x->n; k++) {
        if (x->e[k].kind != y->e[k].kind || x->e[k].a != y->e[k].a || x->e[k].b != y->e[k].b) {
            return 0;
        }
    }
    return 1;
}
static void ev_report(const char *what, const Evs *g, const Evs *w) {
    int k;

    fprintf(stderr, "Stg_route_choose_move_state(%s): %d calls, want %d\n", what, g->n, w->n);
    for (k = 0; k < g->n && k < w->n && k < MAXEV; k++) {
        if (memcmp(&g->e[k], &w->e[k], sizeof(Ev)) != 0) {
            fprintf(stderr, "  call %d: kind %d a 0x%llX b 0x%llX f09 %d e8 %d hw4 %d h56 0x%X, want kind %d a 0x%llX b 0x%llX f09 %d e8 %d hw4 %d h56 0x%X\n", k, g->e[k].kind, g->e[k].a,
                    g->e[k].b, g->e[k].f09, g->e[k].e8, g->e[k].hw4, g->e[k].h56, w->e[k].kind, w->e[k].a, w->e[k].b, w->e[k].f09, w->e[k].e8, w->e[k].hw4, w->e[k].h56);
            break;
        }
    }
}

/* the effects a double has after its call */
static void apply_bear_fx(u8 *ram) {
    if (fx.h56_set) {
        put(ram, R + 0x56, 2, fx.h56);
    }
}
static void apply_d6_fx(u8 *ram) {
    if (fx.d6_set) {
        put(ram, R + 9, 1, fx.d6_f09);
        put(ram, R + 0xA, 2, fx.d6_a);
    }
}

/* The PS1 passes the addresses E+0xC0 and PL; the C passes both through PS1_STGPOS_VECTOR_ARG, which on the PC hands the double
 * copies of the eight bytes (R1, 2026-11-19). So the double checks what it is given against E+0xC0 and PL at the call, byte for byte,
 * and logs those two offsets only when both agree. */
static s32 h_bearing(SVECTOR *a, SVECTOR *b) {
    int same = memcmp(a, ps1ram + R + 0x500, 8) == 0 && memcmp(b, ps1ram + PL, 8) == 0;

    pos_ok &= same;
    ev_add(&c_ev, ps1ram, 1, same ? (long long)(R + 0x500) : -1, same ? (long long)PL : -1);
    apply_bear_fx(ps1ram);
    return fx.bear_ret;
}
static long long h_gen(int kind, long long a, long long b, long long c) {
    (void)b;
    (void)c;
    if (kind == FTG_ST05_D6F8) {
        pos_ok &= (u8 *)(intptr_t)a == ps1ram + R;
        ev_add(&c_ev, ps1ram, 2, (long long)((u8 *)(intptr_t)a - ps1ram), 0);
        apply_d6_fx(ps1ram);
    }
    return 0;
}

typedef enum {
    F_NONE,
    F_NO_CLR4,     /* E+4 not cleared first */
    F_EQ_PROCEED,  /* state 1: equal indices do not return */
    F_W3_IS_2,     /* the +0x800 for wanted 2 */
    F_NO_800,      /* no +0x800 */
    F_NO_MASK,     /* the angle not masked with 0xFFF */
    F_NO_FLIP,     /* never +0x1000 */
    F_ARM_SWAP,    /* the two angle arms' tests exchanged */
    F_H_UNSIGNED,  /* the heading read unsigned */
    F_NO_POSCOPY1, /* state 1: the position copy missing */
    F_IDX_EE_1,    /* state 1: the entry of the wanted index */
    F_CMP_X_ONLY,  /* state 1: the x test only */
    F_CMP_Y,       /* state 1: y instead of z */
    F_C1_NO_FLAG,  /* state 1: flag 0x40 not set */
    F_C1_NO_E8,    /* state 1: E+0xE8 kept */
    F_C1_EQ_5,     /* state 1: an equal position gives 5 */
    F_C1_NO_H56,   /* state 1: E+0xBE not stored */
    F_C3_NO_CALL,  /* state 3: no call */
    F_C3_HW4_LATE, /* state 3: E+4 = 10 after the call */
    F_C5_NO_CLR,   /* state 5: the flag kept */
    F_C5_ELSE,     /* state 5: the else counter 0xF */
    F_C6_IS_7,     /* state 6 counts 0x1E */
    F_C8_COUNT,    /* state 8 counts 0x3C */
    F_C9_NO_FLAG,  /* state 9: the 0x200 test dropped */
    F_C9_ENTRY0,   /* state 9: the position is compared with T[0] */
    F_C9_X_ONLY,   /* state 9: the x test only */
    F_C9_NO_CLR_A, /* state 9: +0xA kept */
    F_C9_HW4_0,    /* state 9: E+4 stays 0 */
    F_C9_IDX_ED,   /* state 9: the turn to the current entry */
    F_C10_NO_CLR40,/* state 10: flag 0x40 kept */
    F_C10_LT0,     /* state 10: leaves only below 0 */
    F_C10_FFBF,    /* state 10: the leave clears only 0x40 */
    F_C10_F09,     /* state 10: the leave state 0xA */
    F_C10_NO_CLR_A,/* state 10: the leave keeps +0xA */
    F_C10_IDX_EE,  /* state 10: the turn to the wanted entry */
    F_C10_HW4_0,   /* state 10: the equal case keeps E+4 = 0 */
    F_H56_EARLY,   /* the turn reads the heading before the call */
    F_RET_WORD,    /* the bearing stored as a word */
    F_TURN_F09,    /* the turn ends in f09 = 4 */
    F_TURN_E8,     /* the turn keeps E+0xE8 */
    F_RANGE_11,    /* f09 = 11 acts as 7 */
    F_RANGE_0,     /* f09 = 0 acts as 7 */
    F_NFLAW
} Flaw;

/* the turn tail shared by the states 9 and 10 (the asm's L500): the entry, the bearing call, the stores */
static void turn_tail(u8 *m, Flaw f, u32 idx, Evs *out) {
    u32 pre_h56 = (u32)get(m, R + 0x56, 2);
    s32 r;
    u32 h;

    copy8(m, TB + 8 * idx, E + 0xC0);
    ev_add(out, m, 1, E + 0xC0, PL);
    apply_bear_fx(m);
    r = fx.bear_ret;
    if (f == F_RET_WORD) {
        put(m, E + 0xC6, 4, (u32)r);
    } else {
        put(m, E + 0xC6, 2, (u32)r);
    }
    h = f == F_H56_EARLY ? pre_h56 : (u32)get(m, R + 0x56, 2);
    if (f != F_TURN_E8) {
        put(m, E + 0xE8, 1, 0);
    }
    put(m, E + 0xBE, 2, h);
    put(m, R + 9, 1, f == F_TURN_F09 ? 4 : 5);
}

/* the asm over a shadow RAM */
static void model(u8 *m, Flaw f, Evs *out) {
    u32 st, flags, wanted, cur;
    s32 ang, h, gap, around;

    out->n = 0;
    if (f != F_NO_CLR4) {
        put(m, E + 4, 2, 0);
    }
    st = (u32)get(m, R + 9, 1);
    if (f == F_RANGE_11 && st == 11) {
        st = 7;
    }
    if (f == F_RANGE_0 && st == 0) {
        st = 7;
    }
    switch (st) {
    case 1:
        wanted = (u32)get(m, E + 0xEE, 1);
        cur = (u32)get(m, E + 0xED, 1);
        if (cur == wanted && f != F_EQ_PROCEED) {
            return;
        }
        ang = (s32)((cur - wanted + 4) << 10);
        if (f == F_W3_IS_2 ? wanted == 2 : f == F_NO_800 ? 0 : wanted == 3) {
            ang += 0x800;
        }
        if (f != F_NO_MASK) {
            ang &= 0xFFF;
        }
        h = f == F_H_UNSIGNED ? (s32)(u16)get(m, R + 0x56, 2) : gets16(m, R + 0x56);
        around = ang - (h - 0x1000);
        gap = ang - h;
        if (f != F_NO_FLIP) {
            if (f == F_ARM_SWAP ? gap < 0 : gap >= 0) {
                if (around < gap) {
                    ang += 0x1000;
                }
            } else {
                if (around < h - ang) {
                    ang += 0x1000;
                }
            }
        }
        if (f != F_NO_POSCOPY1) {
            copy8(m, R + 0x14, E + 0xB8);
        }
        {
            u32 ti = f == F_IDX_EE_1 ? wanted : cur;

            copy8(m, TB + 8 * ti, E + 0xC0);
            put(m, E + 0xC6, 2, (u32)ang);
            if (f != F_C1_NO_H56) {
                put(m, E + 0xBE, 2, get(m, R + 0x56, 2));
            }
            if (gets16(m, R + 0x14) == gets16(m, TB + 8 * ti) && (f == F_CMP_X_ONLY || gets16(m, R + (f == F_CMP_Y ? 0x16 : 0x18)) == gets16(m, TB + 8 * ti + (f == F_CMP_Y ? 2 : 4)))) {
                put(m, R + 9, 1, f == F_C1_EQ_5 ? 5 : 3);
            } else {
                put(m, R + 9, 1, 5);
                if (f != F_C1_NO_E8) {
                    put(m, E + 0xE8, 1, 0);
                }
                if (f != F_C1_NO_FLAG) {
                    put(m, E, 2, get(m, E, 2) | 0x40);
                }
            }
        }
        return;
    case 3:
        if (f != F_C3_HW4_LATE) {
            put(m, E + 4, 2, 10);
        }
        if (f != F_C3_NO_CALL) {
            ev_add(out, m, 2, R, 0);
            apply_d6_fx(m);
        }
        if (f == F_C3_HW4_LATE) {
            put(m, E + 4, 2, 10);
        }
        return;
    case 5:
        if (get(m, E, 2) & 0x40) {
            put(m, R + 9, 1, 3);
            if (f != F_C5_NO_CLR) {
                put(m, E, 2, get(m, E, 2) & 0xFFBF);
            }
        } else {
            put(m, R + 9, 1, 1);
            put(m, E + 4, 2, f == F_C5_ELSE ? 0xF : 0x1E);
        }
        return;
    case 6:
        put(m, R + 9, 1, 1);
        put(m, E + 4, 2, f == F_C6_IS_7 ? 0x1E : 0xF);
        return;
    case 7:
        put(m, R + 9, 1, 1);
        put(m, E + 4, 2, 0x1E);
        return;
    case 8:
        put(m, R + 9, 1, 1);
        put(m, E + 4, 2, f == F_C8_COUNT ? 0x3C : 0x5A);
        return;
    case 9: {
        u32 te = f == F_C9_ENTRY0 ? TB : TB + 8;

        if ((f == F_C9_NO_FLAG || (get(m, E, 2) & 0x200)) && gets16(m, R + 0x14) == gets16(m, te) && (f == F_C9_X_ONLY || gets16(m, R + 0x18) == gets16(m, te + 4))) {
            put(m, R + 9, 1, 1);
            if (f != F_C9_NO_CLR_A) {
                put(m, R + 0xA, 2, 0);
            }
            put(m, E + 4, 2, f == F_C9_HW4_0 ? 0 : 10);
            return;
        }
        copy8(m, R + 0x14, E + 0xB8);
        turn_tail(m, f, f == F_C9_IDX_ED ? (u32)get(m, E + 0xED, 1) : (u32)get(m, E + 0xEE, 1), out);
        return;
    }
    case 10:
        flags = (u32)get(m, E, 2);
        if (f != F_C10_NO_CLR40) {
            put(m, E, 2, flags & 0xFFBF);
        }
        if (f == F_C10_LT0 ? gets16(m, R + 0x6E) < 0 : gets16(m, R + 0x6E) <= 0) {
            put(m, E, 2, f == F_C10_FFBF ? flags & 0xFFBF : flags & 0xFF3F);
            put(m, R + 9, 1, f == F_C10_F09 ? 0xA : 0xB);
            if (f != F_C10_NO_CLR_A) {
                put(m, R + 0xA, 2, 0);
            }
            return;
        }
        if (get(m, E + 0xED, 1) == get(m, E + 0xEE, 1)) {
            put(m, R + 9, 1, 1);
            put(m, R + 0xA, 2, 0);
            put(m, E + 4, 2, f == F_C10_HW4_0 ? 0 : 1);
            return;
        }
        copy8(m, R + 0x14, E + 0xB8);
        turn_tail(m, f, f == F_C10_IDX_EE ? (u32)get(m, E + 0xEE, 1) : (u32)get(m, E + 0xED, 1), out);
        return;
    default:
        return;
    }
}

static int rej[F_NFLAW];

static void load_window(u8 *dst, const u8 *src) {
    memcpy(dst + RLO, src + RLO, RLEN);
    memcpy(dst + TLO, src + TLO, TLEN);
}

static int cmp_all(const char *what, const char *which, const u8 *want, const u8 *got) {
    u32 k;

    for (k = 0; k < PS1_RAM_SIZE; k++) {
        if (want[k] != got[k]) {
            fprintf(stderr, "Stg_route_choose_move_state(%s): %s differs at RAM 0x%X: 0x%02X, want 0x%02X\n", what, which, k, got[k], want[k]);
            return 1;
        }
    }
    return 0;
}

static int branch_seen[16];

/* one case: the initial image is `base_ram`; `lit_ev` (may be NULL) the literal expectation */
static void run_case(const char *what, const Evs *lit_ev, const St *post, int npost) {
    int ok = 1, f, k;

    load_window(ps1ram, base_ram);
    c_ev.n = 0;
    pos_ok = 1;
    st05__Stg_route_choose_move_state((StgRec *)(ps1ram + R));
    memcpy(c_ram, ps1ram, PS1_RAM_SIZE);
    load_window(ps1ram, keep_ram);

    memcpy(m_ram, keep_ram, PS1_RAM_SIZE);
    load_window(m_ram, base_ram);
    model(m_ram, F_NONE, &m_ev);
    if (!pos_ok) {
        fprintf(stderr, "Stg_route_choose_move_state(%s): a callee's argument is wrong\n", what);
        ok = 0;
    }
    if (!ev_equal(&c_ev, &m_ev)) {
        ev_report(what, &c_ev, &m_ev);
        ok = 0;
    }
    if (cmp_all(what, "the C against the model", m_ram, c_ram)) {
        ok = 0;
    }
    if (lit_ev != NULL) {
        memcpy(exp_ram, keep_ram, PS1_RAM_SIZE);
        load_window(exp_ram, base_ram);
        for (k = 0; k < npost; k++) {
            put(exp_ram, post[k].off, post[k].len, post[k].val);
        }
        if (!ev_equal_lit(lit_ev, &m_ev)) {
            ev_report("the model against the literal row", &m_ev, lit_ev);
            ok = 0;
        }
        if (!ev_equal_lit(lit_ev, &c_ev)) {
            ev_report("the literal row", &c_ev, lit_ev);
            ok = 0;
        }
        if (cmp_all(what, "the literal image against the C", exp_ram, c_ram) || cmp_all(what, "the literal image against the model", exp_ram, m_ram)) {
            ok = 0;
        }
    }
    FT_CHECK(ok);
    for (f = F_NONE + 1; f < F_NFLAW; f++) {
        memcpy(fl_ram, keep_ram, PS1_RAM_SIZE);
        load_window(fl_ram, base_ram);
        model(fl_ram, (Flaw)f, &fl_ev);
        if (!ev_equal(&fl_ev, &c_ev) || memcmp(fl_ram + RLO, c_ram + RLO, RLEN) != 0 || memcmp(fl_ram + TLO, c_ram + TLO, TLEN) != 0) {
            rej[f]++;
        }
    }
}

static u32 rng_state = 0x11D1E0u;
static u32 rng(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}

#define W(o, l, v) put(base_ram, R + (o), (l), (v))
#define P(o, l, v) \
    do {           \
        post[np].off = R + (o); \
        post[np].len = (l);     \
        post[np].val = (v);     \
        np++;                   \
    } while (0)
#define TX(i) (1000 + 10 * (i)) /* the table entry i: x, y, z, w */
#define TY(i) (2000 + (i))
#define TZ(i) (3000 + 7 * (i))
#define TW(i) (4000 + (i))

/* the window: filler 0x5A, the table of 256 entries, the player at (777, 888, 999, 0x1234), the state f09, the indices cur (+0xED) and wanted (+0xEE), the heading, the hit points */
static void fresh(u32 f09, u32 cur, u32 wanted, u32 h56, s32 hp) {
    u32 i;

    memcpy(base_ram, keep_ram, PS1_RAM_SIZE);
    memset(base_ram + RLO, 0x5A, RLEN);
    memset(base_ram + TLO, 0x5A, TLEN);
    for (i = 0; i < 256; i++) {
        put(base_ram, TB + 8 * i, 2, (u32)TX(i));
        put(base_ram, TB + 8 * i + 2, 2, (u32)TY(i));
        put(base_ram, TB + 8 * i + 4, 2, (u32)TZ(i));
        put(base_ram, TB + 8 * i + 6, 2, (u32)TW(i));
    }
    W(0x14, 2, 777);
    W(0x16, 2, 888);
    W(0x18, 2, 999);
    W(0x1A, 2, 0x1234);
    W(9, 1, f09);
    W(0x56, 2, h56);
    W(0x6E, 2, (u16)hp);
    W(0x440, 2, 0);
    W(0x52D, 1, cur);
    W(0x52E, 1, wanted);
    memset(&fx, 0, sizeof fx);
}

static void ev1(Evs *e, int n, const Ev *list) {
    int k;

    e->n = n;
    for (k = 0; k < n; k++) {
        e->e[k] = list[k];
    }
}

void functest_st05_Stg_route_choose_move_state(void) {
    St post[40];
    Ev evl[4];
    int np, k, i;

    memcpy(keep_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(ps1ram, keep_ram, PS1_RAM_SIZE);
    ft_hook_Bearing_between_svec = h_bearing;
    ft_gen_hook = h_gen;
    memset(rej, 0, sizeof rej);
    memset(evl, 0, sizeof evl);

    /* 1. the literal rows. Nothing but E+4 := 0 for the states without a case */
    for (k = 0; k < 5; k++) {
        static const u32 st[5] = {0, 2, 4, 11, 0xFF};

        fresh(st[k], 1, 2, 0x100, 5);
        np = 0;
        P(0x444, 2, 0);
        w_ev.n = 0;
        run_case("no case", &w_ev, post, np);
    }
    /* state 1, equal indices: done */
    fresh(1, 2, 2, 0x100, 5);
    np = 0;
    P(0x444, 2, 0);
    w_ev.n = 0;
    run_case("1: equal", &w_ev, post, np);
    /* state 1, cur 2 wanted 1: a = (5 << 10) & 0xFFF = 0x400, h = 0x100: gap 0x300 and around 0x1300, no flip; the position is not T[2]: f09 5, E+0xE8 0, flag 0x40 */
    fresh(1, 2, 1, 0x100, 5);
    np = 0;
    P(0x444, 2, 0);
    P(0x4F8, 2, 777);
    P(0x4FA, 2, 888);
    P(0x4FC, 2, 999);
    P(0x4FE, 2, 0x100);
    P(0x500, 2, TX(2));
    P(0x502, 2, TY(2));
    P(0x504, 2, TZ(2));
    P(0x506, 2, 0x400);
    P(0x528, 1, 0);
    P(9, 1, 5);
    P(0x440, 2, 0x40);
    w_ev.n = 0;
    run_case("1: turn", &w_ev, post, np);
    /* the same at T[2].x and T[2].z: f09 3, E+0xE8 and the flag word untouched */
    fresh(1, 2, 1, 0x100, 5);
    W(0x14, 2, (u32)TX(2));
    W(0x18, 2, (u32)TZ(2));
    np = 0;
    P(0x444, 2, 0);
    P(0x4F8, 2, (u32)TX(2));
    P(0x4FA, 2, 888);
    P(0x4FC, 2, (u32)TZ(2));
    P(0x4FE, 2, 0x100);
    P(0x500, 2, TX(2));
    P(0x502, 2, TY(2));
    P(0x504, 2, TZ(2));
    P(0x506, 2, 0x400);
    P(9, 1, 3);
    w_ev.n = 0;
    run_case("1: arrived", &w_ev, post, np);
    /* x equal and z not: still on the way */
    fresh(1, 2, 1, 0x100, 5);
    W(0x14, 2, (u32)TX(2));
    np = 0;
    P(0x444, 2, 0);
    P(0x4F8, 2, (u32)TX(2));
    P(0x4FA, 2, 888);
    P(0x4FC, 2, 999);
    P(0x4FE, 2, 0x100);
    P(0x500, 2, TX(2));
    P(0x502, 2, TY(2));
    P(0x504, 2, TZ(2));
    P(0x506, 2, 0x400);
    P(0x528, 1, 0);
    P(9, 1, 5);
    P(0x440, 2, 0x40);
    w_ev.n = 0;
    run_case("1: x only", &w_ev, post, np);
    /* cur 4 wanted 0: a = (8 << 10) & 0xFFF = 0, h = 0xA00: gap -0xA00, around 0x600 < 0xA00: a = 0x1000 (the halfword) */
    fresh(1, 4, 0, 0xA00, 5);
    np = 0;
    P(0x444, 2, 0);
    P(0x4F8, 2, 777);
    P(0x4FA, 2, 888);
    P(0x4FC, 2, 999);
    P(0x4FE, 2, 0xA00);
    P(0x500, 2, TX(4));
    P(0x502, 2, TY(4));
    P(0x504, 2, TZ(4));
    P(0x506, 2, 0x1000);
    P(0x528, 1, 0);
    P(9, 1, 5);
    P(0x440, 2, 0x40);
    w_ev.n = 0;
    run_case("1: flip", &w_ev, post, np);
    /* h = 0x300: gap -0x300, around 0xD00: no flip, a = 0 */
    fresh(1, 4, 0, 0x300, 5);
    np = 0;
    P(0x444, 2, 0);
    P(0x4F8, 2, 777);
    P(0x4FA, 2, 888);
    P(0x4FC, 2, 999);
    P(0x4FE, 2, 0x300);
    P(0x500, 2, TX(4));
    P(0x502, 2, TY(4));
    P(0x504, 2, TZ(4));
    P(0x506, 2, 0);
    P(0x528, 1, 0);
    P(9, 1, 5);
    P(0x440, 2, 0x40);
    w_ev.n = 0;
    run_case("1: no flip", &w_ev, post, np);
    /* cur 0 wanted 3: (1 << 10) + 0x800 = 0xC00, h = 0xC00: gap 0 (not below 0): around 0x1000 is not below 0: a = 0xC00; the entry T[0] */
    fresh(1, 0, 3, 0xC00, 5);
    np = 0;
    P(0x444, 2, 0);
    P(0x4F8, 2, 777);
    P(0x4FA, 2, 888);
    P(0x4FC, 2, 999);
    P(0x4FE, 2, 0xC00);
    P(0x500, 2, TX(0));
    P(0x502, 2, TY(0));
    P(0x504, 2, TZ(0));
    P(0x506, 2, 0xC00);
    P(0x528, 1, 0);
    P(9, 1, 5);
    P(0x440, 2, 0x40);
    w_ev.n = 0;
    run_case("1: wanted 3", &w_ev, post, np);
    /* a negative heading: h = -0x100 (0xFF00): cur 2 wanted 1: a = 0x400, gap 0x500, around 0x1500: a = 0x400 */
    fresh(1, 2, 1, 0xFF00, 5);
    np = 0;
    P(0x444, 2, 0);
    P(0x4F8, 2, 777);
    P(0x4FA, 2, 888);
    P(0x4FC, 2, 999);
    P(0x4FE, 2, 0xFF00);
    P(0x500, 2, TX(2));
    P(0x502, 2, TY(2));
    P(0x504, 2, TZ(2));
    P(0x506, 2, 0x400);
    P(0x528, 1, 0);
    P(9, 1, 5);
    P(0x440, 2, 0x40);
    w_ev.n = 0;
    run_case("1: negative heading", &w_ev, post, np);
    /* state 3: E+4 = 10, the turn step runs (it sets f09 = 0x77 and +0xA = 0x1357 here) */
    fresh(3, 1, 2, 0x100, 5);
    fx.d6_set = 1;
    fx.d6_f09 = 0x77;
    fx.d6_a = 0x1357;
    np = 0;
    P(0x444, 2, 10);
    P(9, 1, 0x77);
    P(0xA, 2, 0x1357);
    evl[0] = (Ev){2, (long long)R, 0, 0, 0, 0, 0, 0, 0};
    ev1(&w_ev, 1, evl);
    run_case("3", &w_ev, post, np);
    /* state 5 with the flag 0x40: f09 3, the flag cleared (0x00FF -> 0x00BF), E+4 0 */
    fresh(5, 1, 2, 0x100, 5);
    W(0x440, 2, 0x00FF);
    np = 0;
    P(0x444, 2, 0);
    P(0x440, 2, 0xBF);
    P(9, 1, 3);
    w_ev.n = 0;
    run_case("5: flag", &w_ev, post, np);
    /* state 5 without it: f09 1, E+4 0x1E, the flags kept */
    fresh(5, 1, 2, 0x100, 5);
    W(0x440, 2, 0x0080);
    np = 0;
    P(0x444, 2, 0x1E);
    P(9, 1, 1);
    w_ev.n = 0;
    run_case("5: no flag", &w_ev, post, np);
    /* the states 6, 7, 8 */
    for (k = 0; k < 3; k++) {
        static const u32 stt[3] = {6, 7, 8};
        static const u32 cnt[3] = {0xF, 0x1E, 0x5A};

        fresh(stt[k], 1, 2, 0x100, 5);
        np = 0;
        P(0x444, 2, cnt[k]);
        P(9, 1, 1);
        w_ev.n = 0;
        run_case("6, 7, 8", &w_ev, post, np);
    }
    /* state 9 at T[1] with the flag 0x200: f09 1, +0xA 0, E+4 10 */
    fresh(9, 1, 2, 0x100, 5);
    W(0x440, 2, 0x200);
    W(0x14, 2, (u32)TX(1));
    W(0x18, 2, (u32)TZ(1));
    np = 0;
    P(0x444, 2, 10);
    P(9, 1, 1);
    P(0xA, 2, 0);
    w_ev.n = 0;
    run_case("9: arrived", &w_ev, post, np);
    /* state 9 without the flag at T[1]: the turn to T[wanted = 3]; the bearing returns 0x123456 (the halfword 0x3456) */
    fresh(9, 1, 3, 0x100, 5);
    W(0x14, 2, (u32)TX(1));
    W(0x18, 2, (u32)TZ(1));
    fx.bear_ret = 0x123456;
    np = 0;
    P(0x444, 2, 0);
    P(0x4F8, 2, (u32)TX(1));
    P(0x4FA, 2, 888);
    P(0x4FC, 2, (u32)TZ(1));
    P(0x4FE, 2, 0x100);
    P(0x500, 2, TX(3));
    P(0x502, 2, TY(3));
    P(0x504, 2, TZ(3));
    P(0x506, 2, 0x3456);
    P(0x528, 1, 0);
    P(9, 1, 5);
    evl[0] = (Ev){1, (long long)(R + 0x500), (long long)PL, 0, 0, 0, 0, 0, 0};
    ev1(&w_ev, 1, evl);
    run_case("9: turn", &w_ev, post, np);
    /* state 9 with the flag, away from T[1] (x differs): the turn; the call changes the heading to 0x555, which is stored (it is read after the call) */
    fresh(9, 1, 3, 0x100, 5);
    W(0x440, 2, 0x200);
    fx.bear_ret = (s32)0xFFFF8001;
    fx.h56_set = 1;
    fx.h56 = 0x555;
    np = 0;
    P(0x444, 2, 0);
    P(0x4F8, 2, 777);
    P(0x4FA, 2, 888);
    P(0x4FC, 2, 999);
    P(0x4FE, 2, 0x555);
    P(0x500, 2, TX(3));
    P(0x502, 2, TY(3));
    P(0x504, 2, TZ(3));
    P(0x506, 2, 0x8001);
    P(0x528, 1, 0);
    P(9, 1, 5);
    P(0x56, 2, 0x555);
    evl[0] = (Ev){1, (long long)(R + 0x500), (long long)PL, 0, 0, 0, 0, 0, 0};
    ev1(&w_ev, 1, evl);
    run_case("9: heading after the call", &w_ev, post, np);
    /* state 10, the hit points 0: flags 0x00FF -> 0x3F, f09 0xB, +0xA 0 */
    fresh(10, 1, 2, 0x100, 0);
    W(0x440, 2, 0x00FF);
    np = 0;
    P(0x444, 2, 0);
    P(0x440, 2, 0x3F);
    P(9, 1, 0xB);
    P(0xA, 2, 0);
    w_ev.n = 0;
    run_case("10: dead", &w_ev, post, np);
    /* state 10, alive and the indices equal: flags 0xC0 -> 0x80, f09 1, +0xA 0, E+4 1 */
    fresh(10, 1, 1, 0x100, 5);
    W(0x440, 2, 0x00C0);
    np = 0;
    P(0x444, 2, 1);
    P(0x440, 2, 0x80);
    P(9, 1, 1);
    P(0xA, 2, 0);
    w_ev.n = 0;
    run_case("10: equal", &w_ev, post, np);
    /* state 10, alive, cur 3 wanted 1: the turn to T[3] (the current entry), the bearing 0x7FFF8001 (halfword 0x8001) */
    fresh(10, 3, 1, 0x100, 5);
    W(0x440, 2, 0x00C0);
    fx.bear_ret = 0x7FFF8001;
    np = 0;
    P(0x444, 2, 0);
    P(0x440, 2, 0x80);
    P(0x4F8, 2, 777);
    P(0x4FA, 2, 888);
    P(0x4FC, 2, 999);
    P(0x4FE, 2, 0x100);
    P(0x500, 2, TX(3));
    P(0x502, 2, TY(3));
    P(0x504, 2, TZ(3));
    P(0x506, 2, 0x8001);
    P(0x528, 1, 0);
    P(9, 1, 5);
    evl[0] = (Ev){1, (long long)(R + 0x500), (long long)PL, 0, 0, 0, 0, 0, 0};
    ev1(&w_ev, 1, evl);
    run_case("10: turn", &w_ev, post, np);
    /* the hit points -1 (0xFFFF) and 1 */
    fresh(10, 1, 2, 0x100, -1);
    W(0x440, 2, 0x00C0);
    np = 0;
    P(0x444, 2, 0);
    P(0x440, 2, 0);
    P(9, 1, 0xB);
    P(0xA, 2, 0);
    w_ev.n = 0;
    run_case("10: below 0", &w_ev, post, np);

    /* 2. the seeded sweep */
    for (k = 0; k < 6000; k++) {
        u32 st = (rng() & 7) == 0 ? rng() & 0xFF : (rng() % 12);
        u32 cur = (rng() & 7) == 0 ? rng() & 0xFF : rng() % 5;
        u32 wanted = (rng() & 7) == 0 ? rng() & 0xFF : rng() % 5;
        u32 h56 = (rng() & 3) == 0 ? rng() & 0xFFFF : rng() & 0xFFF;
        s32 hp = (rng() & 3) == 0 ? (s32)(rng() % 5) - 2 : (s32)(s16)rng();
        u32 q;

        if ((rng() & 7) == 0) {
            wanted = cur;
        }
        fresh(st, cur, wanted, h56, hp);
        for (i = 0; i < 256; i++) {
            if ((rng() & 7) == 0) {
                put(base_ram, TB + 8 * i, 2, rng());
                put(base_ram, TB + 8 * i + 4, 2, rng());
            }
        }
        W(0x440, 2, (rng() & 1) ? ((rng() & 1) ? (rng() & 1 ? 0x40 : 0x200) | (rng() & 0xFFFF) : rng() & 0xFFFF) : 0);
        W(0xA, 2, rng() & 0xFFFF);
        W(0x528, 1, rng() & 0xFF);
        W(0x442, 2, rng() & 0xFFFF);
        /* the player's position: equal to an entry in x, in z, in both, or random */
        q = (rng() & 1) ? cur : (rng() & 1) ? wanted : 1;
        switch (rng() & 3) {
        case 0:
            W(0x14, 2, get(base_ram, TB + 8 * q, 2));
            W(0x18, 2, get(base_ram, TB + 8 * q + 4, 2));
            break;
        case 1:
            W(0x14, 2, get(base_ram, TB + 8 * q, 2));
            W(0x18, 2, rng() & 0xFFFF);
            break;
        case 2:
            W(0x14, 2, rng() & 0xFFFF);
            W(0x18, 2, get(base_ram, TB + 8 * q + 4, 2));
            break;
        default:
            W(0x14, 2, rng() & 0xFFFF);
            W(0x16, 2, rng() & 0xFFFF);
            W(0x18, 2, rng() & 0xFFFF);
            W(0x1A, 2, rng() & 0xFFFF);
            break;
        }
        fx.bear_ret = (s32)rng();
        fx.h56_set = (rng() & 1);
        fx.h56 = (u16)rng();
        fx.d6_set = (rng() & 1);
        fx.d6_f09 = (u8)rng();
        fx.d6_a = (u16)rng();
        run_case("sweep", NULL, NULL, 0);
    }

    for (i = F_NONE + 1; i < F_NFLAW; i++) {
        if (rej[i] == 0) {
            fprintf(stderr, "Stg_route_choose_move_state: flawed model %d was never rejected\n", i);
        }
        FT_CHECK(rej[i] > 0);
    }

    ft_hook_Bearing_between_svec = NULL;
    ft_gen_hook = NULL;
    memcpy(ps1ram, keep_ram, PS1_RAM_SIZE);
    (void)branch_seen;
}
