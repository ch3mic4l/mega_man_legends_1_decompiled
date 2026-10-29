/* DATA-OK: test fixtures, not game data. The hex literals are record offsets read off the asm and ps1ram offsets of scratch buffers; every value is generated. */
/* Equivalence test of the FUNCTIONAL `func_80123878` of the st05 overlay (src/ovl/st05/text_8011A194.c; the C symbol of the PC build is st05__func_80123878). The expectation is a model written
 * from the original asm. r = the stage record, cur = the halfword r+0x56, tgt = the halfword r+0xE4:
 *
 *   - d = |cur - tgt|. d >= 0x800 (the short way round crosses the 0/0xFFF seam): tgt < cur steps cur up, else down, by 0x14, masked 0xFFF; tgt is reloaded, d = |new - tgt| and the record snaps
 *     only when d < 0x800 and the step did not pass tgt (up: new >= tgt, down: tgt >= new). d < 0x800: tgt < cur steps down, else up, and snaps when the step did not pass tgt (down: tgt >= new, up: new >= tgt);
 *   - a snap sets r+0x56 = tgt, byte r+0x09 = 3 and calls func_80123A20(r) (a recording double that also bumps the byte r+0x0A, so a store of it after the call shows);
 *   - then r+0x44 -= (u16)r+0x4C when the halfword r+0xE8 < r+0xE6, else += (a halfword store); func_8002FEA4(r, (s16)r+0x44, 0, 0), func_80123F4C(r), and
 *     r+0xE4 = func_80031198(r + 0x14, D_801321F0 + (byte r+0xEC) * 8) & 0xFFF.
 *
 * Every call logs its arguments and the whole record at the call. The paths counted: the four arms, each with and without the snap. */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ovl/stgrec.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"
#include "runtime.h"
#include "wraps.h"

#include <stdint.h>
#include <string.h>

void st05__func_80123878(StgRec *);
extern u8 D_801321F0[];

#define REC 0x001F0000u
#define REC_LEN 0x400u
#define GUARD 0x100u /* bytes around the record, checked unchanged */
#define TAB_LEN 0x800u /* the 256 eight-byte entries of D_801321F0 */
#define MAXEV 8

enum { EV_SNAP = 1, EV_MOVE, EV_F4C, EV_BEAR };
typedef struct {
    int kind;
    s32 a, b, c;
    u8 rec[REC_LEN];
} Ev;

static u32 seed;
static Ev g_ev[MAXEV];
static unsigned g_n, g_bad;
static s32 g_ret; /* what the double of func_80031198 returns */

static u32 rnd(void) {
    seed = seed * 1664525u + 1013904223u;
    return seed >> 8;
}

static s16 rd16(const u8 *m, u32 off) {
    s16 v;

    memcpy(&v, m + off, 2);
    return v;
}
static void wr16(u8 *m, u32 off, s32 v) {
    s16 h = (s16)v;

    memcpy(m + off, &h, 2);
}

static s32 off_of(const void *p) { return (s32)((const u8 *)p - ps1ram); }

static void log_ev(Ev *e, int kind, s32 a, s32 b, s32 c, const u8 *rec) {
    e->kind = kind;
    e->a = a;
    e->b = b;
    e->c = c;
    memcpy(e->rec, rec, REC_LEN);
}

static long long h_gen(int kind, long long a, long long b, long long c) {
    (void)b;
    (void)c;
    if (g_n >= MAXEV || (kind != FTG_ST05_3A20 && kind != FTG_ST05_3F4C)) {
        g_bad++;
        return 0;
    }
    log_ev(&g_ev[g_n++], kind == FTG_ST05_3A20 ? EV_SNAP : EV_F4C, off_of((void *)(intptr_t)a) - (s32)REC, 0, 0, ps1ram + REC);
    if (kind == FTG_ST05_3A20) {
        ps1ram[REC + 0x0A]++;
    }
    return 0;
}
static void h_move(u8 *rec, s32 a, s32 b, s32 c) {
    if (g_n >= MAXEV) {
        g_bad++;
        return;
    }
    log_ev(&g_ev[g_n++], EV_MOVE, off_of(rec) - (s32)REC, a, b | (s32)((u32)c << 8), ps1ram + REC);
}
static s32 h_bear(SVECTOR *a, SVECTOR *b) {
    if (g_n >= MAXEV) {
        g_bad++;
        return 0;
    }
    log_ev(&g_ev[g_n++], EV_BEAR, off_of(a) - (s32)REC, off_of(b), 0, ps1ram + REC);
    return g_ret;
}

/* the model's own log of the calls (the same fields) */
static Ev w_ev[MAXEV];
static unsigned w_n;

static void w_log(u8 *m, int kind, s32 a, s32 b, s32 c) { log_ev(&w_ev[w_n++], kind, a, b, c, m); }

/* the asm over an image m of the record; returns the arm (0 to 3) * 2 + snapped */
static int model(u8 *m) {
    s32 cur = rd16(m, 0x56);
    s32 tgt = rd16(m, 0xE4);
    s32 d = cur - tgt;
    s32 nw;
    int arm, snap = 0, step_up;
    s32 f44;

    if (d < 0) {
        d = -d;
    }
    if (d >= 0x800) {
        step_up = tgt < cur;
        arm = step_up ? 0 : 1;
        nw = (cur + (step_up ? 0x14 : -0x14)) & 0xFFF;
        wr16(m, 0x56, nw);
        d = nw - tgt;
        if (d < 0) {
            d = -d;
        }
        snap = d < 0x800 && (step_up ? nw >= tgt : tgt >= nw);
    } else {
        step_up = !(tgt < cur);
        arm = step_up ? 3 : 2;
        nw = (cur + (step_up ? 0x14 : -0x14)) & 0xFFF;
        wr16(m, 0x56, nw);
        snap = step_up ? nw >= tgt : tgt >= nw;
    }
    if (snap) {
        wr16(m, 0x56, tgt);
        m[0x09] = 3; /* PS1-layout: byte image of the record */
        w_log(m, EV_SNAP, 0, 0, 0);
        m[0x0A]++; /* PS1-layout: the double's effect */
    }
    f44 = rd16(m, 0x44);
    if (rd16(m, 0xE8) < rd16(m, 0xE6)) {
        f44 -= (u16)rd16(m, 0x4C);
    } else {
        f44 += (u16)rd16(m, 0x4C);
    }
    wr16(m, 0x44, f44);
    w_log(m, EV_MOVE, 0, (s16)f44, 0);
    w_log(m, EV_F4C, 0, 0, 0);
    /* PS1-layout: byte image of the record */
    w_log(m, EV_BEAR, 0x14, off_of(D_801321F0) + (s32)m[0xEC] * 8, 0);
    wr16(m, 0xE4, g_ret & 0xFFF);
    return arm * 2 + snap;
}

void functest_st05_func_80123878(void) {
    static u8 ram_save[PS1_RAM_SIZE];
    static u8 guard_save[REC_LEN + 2 * GUARD];
    u32 hits[8] = {0, 0, 0, 0, 0, 0, 0, 0};
    u32 c, i, k;

    FT_CHECK(off_of(D_801321F0) > 0 && off_of(D_801321F0) + (s32)TAB_LEN < PS1_RAM_SIZE);
    memcpy(ram_save, ps1ram, PS1_RAM_SIZE);
    ft_gen_hook = h_gen;
    ft_hook_func_8002FEA4 = h_move;
    ft_hook_func_80031198 = h_bear;
    seed = 7878;
    for (c = 0; c < 40000; c++) {
        u8 want[REC_LEN], got[REC_LEN];
        s32 cur, tgt;
        u32 mode = rnd() % 6;
        int arm;

        for (i = 0; i < TAB_LEN; i++) {
            D_801321F0[i] = (u8)rnd();
        }
        for (i = 0; i < REC_LEN + 2 * GUARD; i++) {
            ps1ram[REC - GUARD + i] = (u8)rnd();
        }
        cur = (s32)(rnd() & 0xFFF);
        if (mode == 0) {
            tgt = (cur + (s32)(rnd() % 0x61) - 0x30) & 0xFFF;
        } else if (mode == 1) {
            tgt = (s32)(rnd() & 0xFFF);
        } else if (mode >= 2 && mode <= 4) { /* both near the seam, either way round */
            cur = (s32)(rnd() % 0x40);
            tgt = 0x1000 - (s32)(rnd() % 0x40);
            if (rnd() & 1) {
                s32 t = cur;

                cur = tgt;
                tgt = t;
            }
        } else {
            cur = (s16)rnd();
            tgt = (s16)rnd();
        }
        wr16(ps1ram + REC, 0x56, cur);
        wr16(ps1ram + REC, 0xE4, tgt);
        if (rnd() & 1) { /* the +0x1A / +0x1C pair of the sub-record: both orders and equal */
            wr16(ps1ram + REC, 0xE6, (s32)(rnd() % 4));
            wr16(ps1ram + REC, 0xE8, (s32)(rnd() % 4));
        }
        g_ret = (s32)rnd() | (s32)(rnd() << 12);
        memcpy(guard_save, ps1ram + REC - GUARD, sizeof(guard_save));
        memcpy(want, ps1ram + REC, REC_LEN);
        g_n = 0;
        w_n = 0;
        arm = model(want);
        st05__func_80123878((StgRec *)(ps1ram + REC));
        memcpy(got, ps1ram + REC, REC_LEN);
        FT_CHECK(g_n == w_n);
        for (k = 0; k < g_n && k < w_n; k++) {
            FT_CHECK(g_ev[k].kind == w_ev[k].kind);
            FT_CHECK(g_ev[k].a == w_ev[k].a && g_ev[k].b == w_ev[k].b && g_ev[k].c == w_ev[k].c);
            FT_CHECK(memcmp(g_ev[k].rec, w_ev[k].rec, REC_LEN) == 0);
        }
        FT_CHECK(memcmp(got, want, REC_LEN) == 0);
        FT_CHECK(memcmp(ps1ram + REC - GUARD, guard_save, GUARD) == 0);
        FT_CHECK(memcmp(ps1ram + REC + REC_LEN, guard_save + GUARD + REC_LEN, GUARD) == 0);
        hits[arm]++;
    }
    FT_CHECK(g_bad == 0);
    for (i = 0; i < 8; i++) {
        FT_CHECK(hits[i] > 300);
    }
    ft_gen_hook = NULL;
    ft_hook_func_8002FEA4 = NULL;
    ft_hook_func_80031198 = NULL;
    memcpy(ps1ram, ram_save, PS1_RAM_SIZE);
}
