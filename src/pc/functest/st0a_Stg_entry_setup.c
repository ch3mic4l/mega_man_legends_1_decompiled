/* DATA-OK: test fixtures, not game data. The hex literals are RAM offsets of the symbols, scratchpad offsets and values derived by hand from the asm. */
/* Equivalence test of `Stg_entry_setup(void)` of the st0a overlay (src/ovl/st0a/text.c, FUNCTIONAL after m7-stagerule1-r2; the C symbol of the PC build is st0a__Stg_entry_setup):
 * the stage entry set-up. The asm, in its order (idx = the signed byte D_800C1B61, place = the signed byte D_800C356D, rows of the rect table at
 * 0x80164004 are 8 bytes: x, y, w, h, word):
 *   - func_80022FD4(the table at the word D_8011499C[idx]);
 *   - idx and place are read again; row = idx*8; the halfword sp+0x44 := w, sp+0x46 := h, the bytes sp+0x40 := x, sp+0x42 := w+x, sp+0x41 := y, sp+0x43 := h+y
 *     (sp = the scratchpad; the sums are stored as bytes); D_800B55FE := 1; the words sp+0x4C := 0x8015C000, sp+0x48 := the row's word,
 *     sp+0x50 := D_80114A14[idx];
 *   - func_8002EA50(the list at the word D_801149C8[idx], place);
 *   - idx is read a third time; func_800371A0(0x80114A40 + 8*D_80114AD8[idx], 0x80114A18 + 40*idx); func_8005DC10(0); func_801004E4().
 *
 * Expectations. `model()` replays that on a copy of the state and logs the five callee calls with a snapshot of sp+0x40..0x53, D_800B55FE, idx and place,
 * so the order of the stores against the calls and the reloads of idx and place show. The C runs with typed hooks (wraps.h) for the four main-code callees
 * and a recording double (ft_gen_hook, FTG_ST0A_04E4) for the overlay's func_801004E4. The hooks of func_80022FD4 and func_8002EA50 change idx and place
 * the way the real callees' side effects could, so a cached idx or place is caught. The call logs, the whole scratchpad and the whole RAM image must
 * be equal. Model-only controls: each flawed copy of the model must differ from the asm model on at least three cases (see FLAW below). */
#include "functest.h"
#include "wraps.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void st0a__Stg_entry_setup(void);
void st01__Stg_entry_setup(void);
void st02__Stg_entry_setup(void);
void st07__Stg_entry_setup(void);

/* Related entry variants, independently read from each overlay's asm. st01/st02
 * omit the player flag and overlay tail call; st07 omits just the player flag.
 * Table and record offsets are PS1 RAM offsets, never host addresses. */
typedef struct {
    void (*run)(void);
    u32 tab22, tabea, tabx, tabw, block, record;
    int player_flag, tail;
} Layout;
static const Layout layouts[] = {
    {st0a__Stg_entry_setup, 0x11499C, 0x1149C8, 0x114A14, 0x114AD8, 0x114A40, 0x114A18, 1, FTG_ST0A_04E4},
    {st01__Stg_entry_setup, 0x100D5C, 0x100D88, 0x100DA4, 0x100EF8, 0x100E20, 0x100DA8, 0, 0},
    {st02__Stg_entry_setup, 0x1068E0, 0x106940, 0x106968, 0x106C18, 0x106A18, 0x106978, 0, 0},
    {st07__Stg_entry_setup, 0x105658, 0x105728, 0x105760, 0x105B00, 0x1058C0, 0x105780, 0, FTG_ST07_020C}
};
static const Layout *layout = &layouts[0];

#define O_IDX 0x000C1B61u    /* D_800C1B61 */
#define O_PLACE 0x000C356Du  /* D_800C356D */
#define O_55FE 0x000B55FEu   /* D_800B55FE */
#define O_T4 0x00164004u     /* the rect table, 8-byte rows */
#define O_TAB22 (layout->tab22)
#define O_TABEA (layout->tabea)
#define O_TABX (layout->tabx)
#define O_TABW (layout->tabw)
#define SPAN_LO O_TAB22
#define SPAN_HI (O_TABW + NROW * 4u)
#define NROW 5
#define NFLAW 39
#define MAXCALL 6
#define WIN 0x14 /* sp+0x40..0x53 */

enum { K_22 = 1, K_EA, K_71, K_DC, K_E4 };

typedef struct {
    int kind;
    long long v[2];
    u8 snap[WIN + 3];
} Call;

typedef struct {
    u32 n;
    Call c[MAXCALL];
} Log;

typedef struct {
    u8 scr[PS1_SCRATCH_SIZE];
    u8 b55, idx, place;
} St;

typedef struct {
    u8 idx0, idx1, idx2, place0, place1, b55;
    u8 rect[NROW][8];
    u32 t22[NROW], tea[NROW], tx[NROW], tw[NROW];
    u8 junk[PS1_SCRATCH_SIZE];
} Case;

static Log *g_log;
static const Case *g_case;

static u32 rd32(const u8 *p) {
    u32 v;
    memcpy(&v, p, 4);
    return v;
}

static void wr32(u8 *p, u32 v) {
    memcpy(p, &v, 4);
}

static void wr16(u8 *p, u32 v) {
    u16 h = (u16)v;
    memcpy(p, &h, 2);
}

static u32 hoff(const void *p) {
    const u8 *b = (const u8 *)p;

    if (b == NULL) {
        return 0;
    }
    return (b >= ps1ram && b < ps1ram + PS1_RAM_SIZE) ? (u32)(b - ps1ram) : 0xFFFFFFFFu;
}

static u32 poff(u32 word) {
    return word & 0x1FFFFFu;
}

static void log_call(Log *l, int kind, long long a, long long b, const u8 *scr, u8 b55, u8 idx, u8 place) {
    if (l->n < MAXCALL) {
        Call *k = &l->c[l->n];

        k->kind = kind;
        k->v[0] = a;
        k->v[1] = b;
        memcpy(k->snap, scr + 0x40, WIN); /* PS1-layout */
        k->snap[WIN] = b55;
        k->snap[WIN + 1] = idx;
        k->snap[WIN + 2] = place;
    }
    l->n++;
}

/* the production side: the real memory at the time of the call */
static void rlog(int kind, long long a, long long b) {
    log_call(g_log, kind, a, b, g_scratch, ps1ram[O_55FE], ps1ram[O_IDX], ps1ram[O_PLACE]);
}

static void h_22(u32 *t) {
    rlog(K_22, hoff(t), 0);
    ps1ram[O_IDX] = g_case->idx1;
    ps1ram[O_PLACE] = g_case->place1;
}

static void h_ea(u8 *l, s32 place) {
    rlog(K_EA, hoff(l), place);
    ps1ram[O_IDX] = g_case->idx2;
}

static void h_71(u8 *s, u8 *p) {
    rlog(K_71, hoff(s), hoff(p));
}

static void h_dc(s32 a) {
    rlog(K_DC, a, 0);
}

static long long gen(int kind, long long a, long long b, long long c) {
    (void)a;
    (void)b;
    (void)c;
    if (kind == layout->tail && layout->tail) {
        rlog(K_E4, 0, 0);
    }
    return 0;
}

static void install(void) {
    ft_hook_func_80022FD4 = h_22;
    ft_hook_func_8002EA50 = h_ea;
    ft_hook_func_800371A0 = h_71;
    ft_hook_func_8005DC10 = h_dc;
    ft_gen_hook = gen;
}

static void uninstall(void) {
    ft_hook_func_80022FD4 = NULL;
    ft_hook_func_8002EA50 = NULL;
    ft_hook_func_800371A0 = NULL;
    ft_hook_func_8005DC10 = NULL;
    ft_gen_hook = NULL;
}

static u32 addr_word(u32 off, u32 mirror) {
    return (mirror ? 0xA0000000u : (u32)PS1_KSEG0_BASE) | off;
}

static void write_fixture(u8 *img, const Case *c) {
    int i;

    for (i = 0; i < NROW; i++) {
        memcpy(img + O_T4 + i * 8, c->rect[i], 8);
        wr32(img + O_TAB22 + i * 4, c->t22[i]);
        wr32(img + O_TABEA + i * 4, c->tea[i]);
        wr32(img + O_TABX + i * 4, c->tx[i]);
        wr32(img + O_TABW + i * 4, c->tw[i]);
    }
    img[O_IDX] = c->idx0;
    img[O_PLACE] = c->place0;
    img[O_55FE] = c->b55;
}

static void load(St *s, const Case *c) {
    memcpy(s->scr, c->junk, PS1_SCRATCH_SIZE);
    s->b55 = c->b55;
    s->idx = c->idx0;
    s->place = c->place0;
}

/* the asm on the state s (the tables read from ps1ram); flaw 0 = the asm */
static void model(const Case *c, int flaw, St *s, Log *l) {
    u8 *sp = s->scr;
    int i0 = (s8)s->idx;
    int e, eR, eA, eX, eW, pl, row;
    u32 wd, x50, ww;
    u32 w;
    u8 x, y, wv, hv;
    int late48 = flaw == 29, late4c = flaw == 30, late55 = flaw == 31;
    u32 a22;

    l->n = 0;
    memset(l->c, 0, sizeof(l->c));
    a22 = poff(rd32(ps1ram + (flaw == 36 ? O_TABEA : O_TAB22) + (flaw == 18 ? i0 + 1 : i0) * 4));
    log_call(l, K_22, a22, 0, sp, s->b55, s->idx, s->place);
    s->idx = c->idx1;
    s->place = c->place1;

    e = (s8)s->idx;
    pl = flaw == 5 ? (int)s->place : (int)(s8)s->place;
    if (flaw == 4) {
        pl = (s8)c->place0;
    }
    eR = flaw == 1 ? i0 : e;
    eA = flaw == 2 ? i0 : e;
    eX = flaw == 3 ? i0 : e;
    row = (flaw == 39 ? eR * 4 : eR * 8);
    x = ps1ram[O_T4 + row];
    y = ps1ram[O_T4 + row + 1];
    wv = ps1ram[O_T4 + row + 2];
    hv = ps1ram[O_T4 + row + 3];
    wd = rd32(ps1ram + O_T4 + row + 4);

    /* PS1-layout: the scratchpad words and bytes at sp+0x40..0x50 (the asm's own stores) */
    if (flaw == 27) {
        sp[0x44] = wv; /* PS1-layout */
    } else {
        wr16(sp + 0x44, flaw == 8 ? hv : wv); /* PS1-layout */
    }
    if (flaw == 28) {
        sp[0x46] = hv; /* PS1-layout */
    } else {
        wr16(sp + 0x46, flaw == 8 ? wv : hv); /* PS1-layout */
    }
    sp[0x40] = (u8)(flaw == 26 ? x + 1 : x); /* PS1-layout */
    sp[0x42] = (u8)(flaw == 9 ? wv : flaw == 11 ? x + y : wv + x); /* PS1-layout */
    sp[0x41] = flaw == 12 ? x : y; /* PS1-layout */
    sp[0x43] = (u8)(flaw == 10 ? hv : hv + y); /* PS1-layout */
    w = 0;
    (void)w;
    if (layout->player_flag && !late55 && flaw != 16) {
        s->b55 = flaw == 17 ? 2 : 1;
    }
    /* PS1-layout: sp+0x4C, 0x48, 0x50 */
    if (!late4c) {
        wr32(sp + 0x4C, flaw == 15 ? (PS1_KSEG0_BASE | 0x15C004u) : (PS1_KSEG0_BASE | 0x15C000u)); /* PS1-layout */
    }
    if (!late48) {
        wr32(sp + 0x48, wd); /* PS1-layout */
    }
    x50 = rd32(ps1ram + (flaw == 37 ? O_TABEA : O_TABX) + eX * 4);
    if (flaw == 14) {
        x50 = wd;
    }
    if (flaw != 13) {
        wr32(sp + 0x50, x50); /* PS1-layout */
    }

    ww = rd32(ps1ram + (flaw == 35 ? O_TAB22 : O_TABEA) + eA * 4);
    log_call(l, K_EA, poff(ww), pl, sp, s->b55, s->idx, s->place);
    if (layout->player_flag && late55) {
        s->b55 = 1;
    }
    /* PS1-layout: sp+0x4C, 0x48 stored late by the flawed copies */
    if (late4c) {
        wr32(sp + 0x4C, (PS1_KSEG0_BASE | 0x15C000u)); /* PS1-layout */
    }
    if (late48) {
        wr32(sp + 0x48, wd); /* PS1-layout */
    }
    s->idx = c->idx2;
    e = flaw == 6 ? (s8)c->idx1 : (s8)s->idx;
    eW = flaw == 7 ? i0 : e;
    {
        u32 word = rd32(ps1ram + (flaw == 38 ? O_TABX : O_TABW) + e * 4);
        u32 a0 = layout->block;
        u32 a1 = layout->record;

        a0 += word * (flaw == 23 ? 4u : 8u);
        a1 += (u32)eW * (flaw == 24 ? 36u : 40u);
        if (flaw == 19) {
            log_call(l, K_DC, 0, 0, sp, s->b55, s->idx, s->place);
        }
        log_call(l, K_71, a0, a1, sp, s->b55, s->idx, s->place);
    }
    if (layout->tail && flaw == 20) {
        log_call(l, K_E4, 0, 0, sp, s->b55, s->idx, s->place);
    }
    if (flaw != 19 && flaw != 21) {
        log_call(l, K_DC, flaw == 22 ? 1 : 0, 0, sp, s->b55, s->idx, s->place);
    }
    if (layout->tail && flaw != 20 && flaw != 25) {
        log_call(l, K_E4, 0, 0, sp, s->b55, s->idx, s->place);
    }
    if (flaw == 32) {
        sp[0x54] = 1; /* PS1-layout */
    }
    if (flaw == 33) {
        s->idx = 0;
    }
    if (flaw == 34) {
        s->place = 0;
    }
    (void)eR;
}

static int same_log(const Log *a, const Log *b) {
    return a->n == b->n && memcmp(a->c, b->c, sizeof(a->c)) == 0;
}

static int same_state(const St *s, const u8 *scr) {
    return memcmp(s->scr, scr, PS1_SCRATCH_SIZE) == 0;
}

static u32 rnd(u32 *s) {
    *s = *s * 1664525u + 1013904223u;
    return *s >> 8;
}

static void random_case(Case *c, u32 *s) {
    int i, j;
    u32 a, b;

    memset(c, 0, sizeof(*c));
    c->idx0 = (u8)(rnd(s) % NROW);
    c->idx1 = (u8)(rnd(s) % NROW);
    c->idx2 = (u8)(rnd(s) % NROW);
    c->place0 = (u8)rnd(s);
    c->place1 = (u8)rnd(s);
    c->b55 = (u8)rnd(s);
    for (i = 0; i < NROW; i++) {
        for (j = 0; j < 8; j++) {
            c->rect[i][j] = (u8)rnd(s);
        }
        /* one draw per statement: the evaluation order of two calls in one expression is unspecified */
        a = rnd(s);
        b = rnd(s);
        c->t22[i] = addr_word(0x1F0000u + (a % 0x1000u) * 16u, b & 1u);
        a = rnd(s);
        b = rnd(s);
        c->tea[i] = addr_word(0x1F0000u + (a % 0x1000u) * 16u, b & 1u);
        a = rnd(s);
        b = rnd(s);
        c->tx[i] = a * 977u + b;
        c->tw[i] = rnd(s) % 31u;
    }
    for (i = 0; i < PS1_SCRATCH_SIZE; i++) {
        c->junk[i] = (u8)rnd(s);
    }
}

/* the production C on the case; the RAM and scratchpad must be as the model says */
static void run_case(const Case *c, const u8 *saved, const u8 *saved_scr, int check, Log *lg, St *ex, Log *cl) {
    write_fixture(ps1ram, c);
    memcpy(g_scratch, c->junk, PS1_SCRATCH_SIZE);
    memset(cl, 0, sizeof(*cl));
    g_log = cl;
    g_case = c;
    install();
    layout->run();
    uninstall();
    if (check) {
        FT_CHECK(same_log(lg, cl));
        FT_CHECK(same_state(ex, g_scratch));
        FT_CHECK(ps1ram[O_55FE] == ex->b55);
        FT_CHECK(ps1ram[O_IDX] == ex->idx);
        FT_CHECK(ps1ram[O_PLACE] == ex->place);
    }
    memcpy(ps1ram + O_T4, saved + O_T4, NROW * 8);
    memcpy(ps1ram + SPAN_LO, saved + SPAN_LO, SPAN_HI - SPAN_LO);
    ps1ram[O_IDX] = saved[O_IDX];
    ps1ram[O_PLACE] = saved[O_PLACE];
    ps1ram[O_55FE] = saved[O_55FE];
    memcpy(g_scratch, saved_scr, PS1_SCRATCH_SIZE);
    if (check) {
        FT_CHECK(memcmp(ps1ram, saved, PS1_RAM_SIZE) == 0);
    }
}

void functest_st0a_Stg_entry_setup(void) {
    u8 *saved = malloc(PS1_RAM_SIZE);
    u8 *saved_scr = malloc(PS1_SCRATCH_SIZE);
    Log *lg = malloc(sizeof(Log)), *ml = malloc(sizeof(Log)), *cl = malloc(sizeof(Log));
    St *ex = malloc(sizeof(St)), *ms = malloc(sizeof(St));
    Case *cs = malloc(sizeof(Case));
    u32 s = 0x10037Cu;
    int diff[NFLAW + 1] = {0};
    int n, f, ok = saved && saved_scr && lg && ml && cl && ex && ms && cs;

    FT_CHECK(ok);
    if (!ok) {
        goto out;
    }
    memcpy(saved, ps1ram, PS1_RAM_SIZE);
    memcpy(saved_scr, g_scratch, PS1_SCRATCH_SIZE);

    /* literal row, derived by hand from the asm: idx 1 for the whole set-up, place -2, row 1 of the rect table = x 5, y 7, w 0xF0, h 0x20, word 0x11223344 */
    memset(cs, 0, sizeof(*cs));
    cs->idx0 = 0;
    cs->idx1 = 1;
    cs->idx2 = 1;
    cs->place0 = 3;
    cs->place1 = 0xFE;
    cs->b55 = 0x77;
    cs->rect[1][0] = 5;
    cs->rect[1][1] = 7;
    cs->rect[1][2] = 0xF0;
    cs->rect[1][3] = 0x20;
    cs->rect[1][4] = 0x44;
    cs->rect[1][5] = 0x33;
    cs->rect[1][6] = 0x22;
    cs->rect[1][7] = 0x11;
    cs->t22[0] = (PS1_KSEG0_BASE | 0x100000u);
    cs->tea[1] = 0xA0100100u;
    cs->tx[1] = 0xCAFEF00Du;
    cs->tw[1] = 3;
    write_fixture(ps1ram, cs);
    memset(g_scratch, 0xEE, PS1_SCRATCH_SIZE);
    memset(cl, 0, sizeof(*cl));
    g_log = cl;
    g_case = cs;
    install();
    st0a__Stg_entry_setup();
    uninstall();
    FT_CHECK(cl->n == 5);
    FT_CHECK(cl->c[0].kind == K_22 && cl->c[0].v[0] == 0x100000);
    FT_CHECK(cl->c[1].kind == K_EA && cl->c[1].v[0] == 0x100100 && cl->c[1].v[1] == -2);
    FT_CHECK(cl->c[2].kind == K_71 && cl->c[2].v[0] == 0x114A40 + 3 * 8 && cl->c[2].v[1] == 0x114A18 + 40);
    FT_CHECK(cl->c[3].kind == K_DC && cl->c[3].v[0] == 0);
    FT_CHECK(cl->c[4].kind == K_E4);
    FT_CHECK(g_scratch[0x40] == 5 && g_scratch[0x41] == 7 && g_scratch[0x42] == 0xF5 && g_scratch[0x43] == 0x27);
    FT_CHECK(g_scratch[0x44] == 0xF0 && g_scratch[0x45] == 0 && g_scratch[0x46] == 0x20 && g_scratch[0x47] == 0);
    FT_CHECK(rd32(g_scratch + 0x48) == 0x11223344u && rd32(g_scratch + 0x4C) == (PS1_KSEG0_BASE | 0x15C000u) && rd32(g_scratch + 0x50) == 0xCAFEF00Du);
    FT_CHECK(ps1ram[O_55FE] == 1 && ps1ram[O_IDX] == 1 && ps1ram[O_PLACE] == 0xFE);
    FT_CHECK(g_scratch[0x3F] == 0xEE && g_scratch[0x54] == 0xEE);
    memcpy(ps1ram, saved, PS1_RAM_SIZE);
    memcpy(g_scratch, saved_scr, PS1_SCRATCH_SIZE);

    for (n = 0; n < 500; n++) {
        random_case(cs, &s);
        write_fixture(ps1ram, cs);
        load(ex, cs);
        model(cs, 0, ex, lg);
        for (f = 1; f <= NFLAW; f++) {
            load(ms, cs);
            model(cs, f, ms, ml);
            if (!same_log(lg, ml) || memcmp(ms->scr, ex->scr, PS1_SCRATCH_SIZE) != 0 || ms->b55 != ex->b55 || ms->idx != ex->idx
                || ms->place != ex->place) {
                diff[f]++;
            }
        }
        memcpy(ps1ram, saved, PS1_RAM_SIZE);
        run_case(cs, saved, saved_scr, 1, lg, ex, cl);
    }
    for (f = 1; f <= NFLAW; f++) {
        if (diff[f] < 3) {
            printf("st0a_Stg_entry_setup: flaw %d differs on only %d cases\n", f, diff[f]);
        }
        FT_CHECK(diff[f] >= 3);
    }
    /* Each new copy uses the same assembly-derived model and full-RAM guard.
     * A wrong final table (flaw 37) must be detected for every copy. */
    for (unsigned copy = 1; copy < sizeof(layouts) / sizeof(layouts[0]); copy++) {
        int killed = 0;
        layout = &layouts[copy];
        for (n = 0; n < 500; n++) {
            random_case(cs, &s);
            write_fixture(ps1ram, cs);
            load(ex, cs);
            model(cs, 0, ex, lg);
            load(ms, cs);
            model(cs, 37, ms, ml);
            killed += !same_log(lg, ml) || memcmp(ms->scr, ex->scr, PS1_SCRATCH_SIZE) != 0;
            memcpy(ps1ram, saved, PS1_RAM_SIZE);
            run_case(cs, saved, saved_scr, 1, lg, ex, cl);
        }
        FT_CHECK(killed == 500);
    }
    layout = &layouts[0];
    memcpy(ps1ram, saved, PS1_RAM_SIZE);
    memcpy(g_scratch, saved_scr, PS1_SCRATCH_SIZE);
out:
    free(saved);
    free(saved_scr);
    free(lg);
    free(ml);
    free(cl);
    free(ex);
    free(ms);
    free(cs);
}
