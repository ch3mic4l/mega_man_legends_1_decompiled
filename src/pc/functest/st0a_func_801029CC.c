/* DATA-OK: test fixtures, not game data. The hex literals are RAM offsets of the fixture, record offsets and values derived by hand from the asm. */
/* Equivalence test of the FUNCTIONAL `func_801029CC(rec)` of the st0a overlay (src/ovl/st0a/text.c; the C symbol of the PC build is st0a__func_801029CC): a stage record's steering step. The asm, in its
 * order, on the record r (r+N = the byte offset N), P = the player position (Player_work + 0x14):
 *   - state r[0xA]: 0 sets r[0xA] := 1, halfword r+0x44 := 0xC0, halfword r+0x66 := 0x18, r[0xAC] := 9 and steers; 1 steers; any other value returns with nothing written;
 *   - steer: t := func_80031BEC(P, r+0x14, halfword r+0x56, 0x18); halfword r+0x56 := (r+0x56 read after the call + t) & 0xFFF; func_8002FEA4(r, halfword r+0x44 read after the turn call, 0, 0);
 *     hit := func_8004B414(r); d := func_80048E6C(r); halfword r+0x16 := d; word r+0x20 := d << 16;
 *   - turn if (hit & 0xF00) != 0, else if |halfword r+0x16 - halfword r+0x2E (read after the height call)| >= 0x11: copy 8 bytes r+0x2C -> r+0x14, 16 bytes r+0x34 -> r+0x1C,
 *     halfword r+0x56 := (r+0x56 + 0x800) & 0xFFF;
 *   - last (every path through steer, and the state-0 path): when (halfword r+0x34A & 0x1FF) == 0, r[9] := 1 and the halfword r+0xA := 0 (state and r[0xB]).
 * The four callees are replaced by recording doubles (the hooks of wraps.h): each logs its arguments and the whole window at the call, then "scribbles" the halfwords the asm reads after the call (r+0x44 after the turn, r+0x2E and r+0x34A after the height) and returns a scripted value; hook and model apply the same scribble. `model()` replays the asm on a copy of the window (the first SZ_WIN bytes)
 * and builds the expected call log; the C runs on the same start snapshot. Window, call log and the whole RAM image must come out equal to the model's. Model-only controls: each flawed copy of the model
 * must differ from the asm model (window or call log) on at least three cases (see FLAW below). */
#include "functest.h"
#include "actorhelpers.h"
#include "stgmove.h"
#include "stgturn.h"
#include "wraps.h"

#include "common.h"
#include "memmap.h"
#include "ovl/stgrec.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void st0a__func_801029CC(StgRec *rec);

_Static_assert(FT_SAME_TYPE(*ft_hook_func_80031BEC, func_80031BEC), "the turn hook has the declaration of func_80031BEC");
_Static_assert(FT_SAME_TYPE(*ft_hook_func_8002FEA4, func_8002FEA4), "the move hook has the declaration of func_8002FEA4");
_Static_assert(FT_SAME_TYPE(*ft_hook_func_8004B414, func_8004B414), "the probe hook has the declaration of func_8004B414");
_Static_assert(FT_SAME_TYPE(*ft_hook_func_80048E6C, func_80048E6C), "the height hook has the declaration of func_80048E6C");

#define REC 0x001F0000u
#define SZ_WIN 0x400u
#define PLPOS 0x000B51C4u /* Player_work + 0x14, the first argument of the turn call (RAM offset) */
#define MAXEV 6
#define NFLAW 40

typedef struct {
    u8 win[SZ_WIN];
    s32 turn, hit, height; /* the scripted returns of the three callees */
    u16 sc44, sc2e, sc34a; /* the scribbles */
} Case;

typedef struct {
    int kind; /* 1 turn, 2 move, 3 probe, 4 height */
    s32 p[4];
    u8 w[SZ_WIN];
} Ev;

typedef struct {
    Ev e[MAXEV];
    unsigned n;
} Log;

static const Case *g_c;
static Log *g_log;

static u32 rdu16(const u8 *p) {
    u16 v;
    memcpy(&v, p, 2);
    return v;
}

static void wr16(u8 *p, u32 v) {
    u16 h = (u16)v;
    memcpy(p, &h, 2);
}

/* xor a halfword of the window at a byte offset */
static void bump16(u8 *w, u32 off, u32 x) {
    wr16(w + off, rdu16(w + off) ^ x);
}

static void copyb(u8 *w, u32 dst, u32 src, u32 n) {
    memmove(w + dst, w + src, n);
}

static void wr32(u8 *p, u32 v) {
    memcpy(p, &v, 4);
}

static void ev_add(Log *L, int kind, s32 p0, s32 p1, s32 p2, s32 p3, const u8 *w) {
    if (L->n < MAXEV) {
        Ev *e = &L->e[L->n];

        memset(e, 0, sizeof(*e));
        e->kind = kind;
        e->p[0] = p0;
        e->p[1] = p1;
        e->p[2] = p2;
        e->p[3] = p3;
        memcpy(e->w, w, SZ_WIN);
    }
    L->n++;
}

static int log_eq(const Log *a, const Log *b) {
    unsigned i;

    if (a->n != b->n || a->n > MAXEV) {
        return 0;
    }
    for (i = 0; i < a->n; i++) {
        if (memcmp(&a->e[i], &b->e[i], sizeof(Ev)) != 0) {
            return 0;
        }
    }
    return 1;
}

/* what the doubles do to the window after their call (shared by the hooks and the model) */
static void scr_turn(u8 *w, const Case *c) { /* only +0x44: C leaves the order of the +0x56 read and the call in one expression unspecified */
    bump16(w, 0x44, c->sc44);
}

static void scr_height(u8 *w, const Case *c) {
    bump16(w, 0x2E, c->sc2e);
    bump16(w, 0x34A, c->sc34a);
}

static s32 h_turn(SVECTOR *a, SVECTOR *b, s16 base, s32 lim) {
    u8 *w = ps1ram + REC;

    ev_add(g_log, 1, (s32)((u8 *)a - ps1ram), (s32)((u8 *)b - w), base, lim, w);
    scr_turn(w, g_c);
    return g_c->turn;
}

static void h_move(u8 *rec, s32 a, s32 b, s32 c) {
    ev_add(g_log, 2, (s32)(rec - (ps1ram + REC)), a, b, c, ps1ram + REC);
}

static s32 h_probe(u8 *rec) {
    ev_add(g_log, 3, (s32)(rec - (ps1ram + REC)), 0, 0, 0, ps1ram + REC);
    return g_c->hit;
}

static s32 h_height(u8 *rec) {
    u8 *w = ps1ram + REC;

    ev_add(g_log, 4, (s32)(rec - w), 0, 0, 0, w);
    scr_height(w, g_c);
    return g_c->height;
}

/* The asm on the window `w`; flaw 0 is the asm, 1..NFLAW are the flawed controls:
 *  1 f44 set to 0x80   2 f66 set to 0x10   3 fAC set to 8   4 state set to 2   5 turn limit 0x10   6 f56 stored unmasked   7 f56 mask 0xFFE   8 move argument from +0x66   9 move argument zero-extended
 *  10 move second argument 1   11 pos.y stored at +0x18   12 f20 = d << 15   13 hit mask 0x700   14 hit mask 0x1F00   15 positive threshold 0x10   16 negative threshold 0x12
 *  17 negative side never turns   18 pos2.y read before the height call   19 second copy 12 bytes   20 first copy 4 bytes   21 pos.y and f20 stored again after the copy   22 turn adds 0x400
 *  23 turn add mask 0xFFFF   24 turn skips the add   25 tail mask 0xFF   26 tail mask 0x3FF   27 r[9] := 2   28 tail clears only the state byte   29 +0x34A read before the height call
 *  30 tail tests +0x348   31 tail only on the non-turn path   32 state 1 returns   33 other states steer   34 pos2.y read unsigned   35 f56 gets minus the turn result   36 f44 read before the turn call
 *  37 fAC := 9 on every steer   38 the hit test needs all of 0xF00   39 probe logged before the move   40 positive side never turns */
static void model(u8 *w, const Case *c, Log *L, int fl) {
    u32 st = w[0xA]; /* PS1-layout */
    u32 pre56, pre44, pre2e, pre34a, d, hv, mask, v;
    s32 a, b, df;
    int turn, steer;

    L->n = 0;
    steer = st == 0 || (st == 1 && fl != 32) || (st > 1 && fl == 33);
    if (st == 0) {
        w[0xA] = fl == 4 ? 2 : 1;                 /* PS1-layout */
        wr16(w + 0x44, fl == 1 ? 0x80 : 0xC0);     /* PS1-layout */
        wr16(w + 0x66, fl == 2 ? 0x10 : 0x18);     /* PS1-layout */
        w[0xAC] = fl == 3 ? 8 : 9;                 /* PS1-layout */
    }
    if (!steer) {
        return;
    }
    if (fl == 37) {
        w[0xAC] = 9; /* PS1-layout */
    }
    pre56 = rdu16(w + 0x56); /* PS1-layout */
    pre44 = rdu16(w + 0x44); /* PS1-layout */
    ev_add(L, 1, PLPOS, 0x14, (s16)pre56, fl == 5 ? 0x10 : 0x18, w);
    scr_turn(w, c);
    v = rdu16(w + 0x56) + (fl == 35 ? -(u32)c->turn : (u32)c->turn); /* PS1-layout */
    wr16(w + 0x56, v & (fl == 6 ? 0xFFFF : fl == 7 ? 0xFFE : 0xFFF)); /* PS1-layout */
    a = (s16)(fl == 36 ? pre44 : fl == 8 ? rdu16(w + 0x66) : rdu16(w + 0x44)); /* PS1-layout */
    if (fl == 9) {
        a = (s32)(u16)a;
    }
    if (fl == 39) {
        ev_add(L, 3, 0, 0, 0, 0, w);
    }
    ev_add(L, 2, 0, a, fl == 10 ? 1 : 0, 0, w);
    if (fl != 39) {
        ev_add(L, 3, 0, 0, 0, 0, w);
    }
    pre2e = rdu16(w + 0x2E);   /* PS1-layout */
    pre34a = rdu16(w + 0x34A); /* PS1-layout */
    ev_add(L, 4, 0, 0, 0, 0, w);
    scr_height(w, c);
    d = (u16)c->height;
    wr16(w + (fl == 11 ? 0x18 : 0x16), d); /* PS1-layout */
    wr32(w + 0x20, d << (fl == 12 ? 15 : 16)); /* PS1-layout */

    hv = (u32)c->hit;
    mask = fl == 13 ? 0x700u : fl == 14 ? 0x1F00u : 0xF00u;
    turn = fl == 38 ? (hv & mask) == mask : (hv & mask) != 0;
    if (!turn) {
        a = (s16)rdu16(w + 0x16); /* PS1-layout */
        b = fl == 18 ? (s16)pre2e : fl == 34 ? (s32)rdu16(w + 0x2E) : (s32)(s16)rdu16(w + 0x2E); /* PS1-layout */
        df = a - b;
        if (df >= 0) {
            turn = df >= (fl == 15 ? 0x10 : 0x11) && fl != 40;
        } else {
            turn = -df >= (fl == 16 ? 0x12 : 0x11) && fl != 17;
        }
    }
    if (turn) {
        copyb(w, 0x14, 0x2C, fl == 20 ? 4 : 8);
        copyb(w, 0x1C, 0x34, fl == 19 ? 12 : 16);
        if (fl == 21) {
            wr16(w + 0x16, d);       /* PS1-layout */
            wr32(w + 0x20, d << 16); /* PS1-layout */
        }
        if (fl != 24) {
            v = rdu16(w + 0x56) + (fl == 22 ? 0x400u : 0x800u); /* PS1-layout */
            wr16(w + 0x56, v & (fl == 23 ? 0xFFFFu : 0xFFFu));  /* PS1-layout */
        }
    }
    if (fl == 31 && turn) {
        return;
    }
    v = fl == 29 ? pre34a : fl == 30 ? rdu16(w + 0x348) : rdu16(w + 0x34A); /* PS1-layout */
    if ((v & (fl == 25 ? 0xFFu : fl == 26 ? 0x3FFu : 0x1FFu)) == 0) {
        w[9] = fl == 27 ? 2 : 1; /* PS1-layout */
        if (fl == 28) {
            w[0xA] = 0; /* PS1-layout */
        } else {
            wr16(w + 0xA, 0); /* PS1-layout */
        }
    }
}

static u32 rnd(u32 *s) {
    *s = *s * 1664525u + 1013904223u;
    return *s >> 8;
}

static void gen_case(Case *c, u32 *s) {
    u32 k, f2e, f34a, r1, r2;
    s32 delta;
    int i;

    for (i = 0; i < (int)SZ_WIN; i++) {
        c->win[i] = (u8)rnd(s);
    }
    k = rnd(s) % 20u;
    c->win[0xA] = k < 5 ? 0 : k < 12 ? 1 : (u8)(2 + rnd(s) % 254u); /* PS1-layout */

    k = rnd(s) % 10u;
    c->sc44 = k < 3 ? 0 : (u16)rnd(s);
    k = rnd(s) % 10u;
    c->sc2e = k < 3 ? 0 : (u16)rnd(s);
    k = rnd(s) % 10u;
    c->sc34a = k < 3 ? 0 : (u16)rnd(s);

    f2e = rnd(s) & 0xFFFFu;
    wr16(c->win + 0x2E, f2e ^ c->sc2e); /* PS1-layout */
    k = rnd(s) % 20u;
    f34a = k < 8 ? (rnd(s) & 0xFE00u) : k < 11 ? (0x100u | (rnd(s) & 0xFE00u)) : (rnd(s) & 0xFFFFu);
    wr16(c->win + 0x34A, f34a ^ c->sc34a); /* PS1-layout */

    k = rnd(s) % 10u;
    r1 = rnd(s);
    if (k < 3) {
        static const s32 edge[6] = {0x10, 0x11, 0x12, -0x10, -0x11, -0x12};

        delta = edge[r1 % 6u];
    } else {
        delta = k < 6 ? (s32)(r1 % 37u) - 0x12 : (s32)(r1 % 2001u) - 1000;
    }
    r2 = rnd(s);
    c->height = (s32)((u16)(f2e + (u32)delta) | ((r2 & 1u) ? (rnd(s) << 16) : 0u));

    k = rnd(s);
    c->hit = (s32)k;
    if (rnd(s) & 1u) {
        c->hit &= ~0xF00;
    }
    r1 = rnd(s);
    r2 = rnd(s);
    c->turn = (s32)(r1 * 7u + (r2 << 12));
}

void functest_st0a_func_801029CC(void) {
    u8 *saved = malloc(PS1_RAM_SIZE);
    u8 *exp = malloc(SZ_WIN), *tmp = malloc(SZ_WIN);
    Case *cs = malloc(sizeof(Case));
    Log *exlog = malloc(sizeof(Log)), *tlog = malloc(sizeof(Log)), *clog = malloc(sizeof(Log));
    u32 s = 0x1029CCu;
    int diff[NFLAW + 1] = {0};
    int c, f, ok = saved && exp && tmp && cs && exlog && tlog && clog;

    FT_CHECK(ok);
    if (!ok) {
        goto out;
    }
    memcpy(saved, ps1ram, PS1_RAM_SIZE);
    for (c = 0; c < 500; c++) {
        gen_case(cs, &s);

        memcpy(exp, cs->win, SZ_WIN);
        model(exp, cs, exlog, 0);
        for (f = 1; f <= NFLAW; f++) {
            memcpy(tmp, cs->win, SZ_WIN);
            model(tmp, cs, tlog, f);
            if (memcmp(tmp, exp, SZ_WIN) != 0 || !log_eq(tlog, exlog)) {
                diff[f]++;
            }
        }

        memcpy(ps1ram + REC, cs->win, SZ_WIN);
        clog->n = 0;
        g_c = cs;
        g_log = clog;
        ft_hook_func_80031BEC = h_turn;
        ft_hook_func_8002FEA4 = h_move;
        ft_hook_func_8004B414 = h_probe;
        ft_hook_func_80048E6C = h_height;
        st0a__func_801029CC((StgRec *)(ps1ram + REC));
        ft_hook_func_80031BEC = NULL;
        ft_hook_func_8002FEA4 = NULL;
        ft_hook_func_8004B414 = NULL;
        ft_hook_func_80048E6C = NULL;
        FT_CHECK(memcmp(ps1ram + REC, exp, SZ_WIN) == 0);
        FT_CHECK(log_eq(clog, exlog));
        memcpy(ps1ram + REC, saved + REC, SZ_WIN);
        FT_CHECK(memcmp(ps1ram, saved, PS1_RAM_SIZE) == 0);
    }
    for (f = 1; f <= NFLAW; f++) {
        FT_CHECK(diff[f] >= 3);
    }
    memcpy(ps1ram, saved, PS1_RAM_SIZE);
out:
    free(saved);
    free(exp);
    free(tmp);
    free(cs);
    free(exlog);
    free(tlog);
    free(clog);
}
