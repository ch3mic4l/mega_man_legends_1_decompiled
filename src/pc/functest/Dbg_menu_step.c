/* DATA-OK: test fixtures, not game data. The hex literals are RAM offsets, pad masks, flag words and the expected values derived by hand from the asm. */
/*
 * Dbg_menu_step_normal_weapon, Dbg_menu_step_headgear, Dbg_menu_step_pad_layout, Dbg_menu_step_size_choice: the four cursor-menu steps of the debug menu (one pattern, four sub-records
 * of the menu record at 0x1F0000, each with its own two-row table of flag words and 12-byte texts). The functest models the asm: a
 * state byte (0: set the checked row from a synced byte of the player work and fall into 2; 2: take the cursor from the record's
 * selection; 1: the menu body; 3: copy the checked row back to the synced byte, with a call of Actor_pad_masks_load (variant 2) or of
 * Stage_sync_player_sounds and Cd_wait_idle (the others); any other state: nothing). The body blanks both marks, and when the record's hold
 * byte has the variant's value it moves the cursor by the pad (0x10 up, 0x40 down, wrapping) or checks the row of the cursor (0x2000),
 * copies the cursor to the selection and marks the cursor row; then both rows are printed with Debug_text_append, which runs for real:
 * the compare covers the whole RAM image and scratchpad, so the debug-text buffer and its cursor are checked as well.
 * The callees Stage_sync_player_sounds, Cd_wait_idle and Actor_pad_masks_load are doubles that record their arguments (and may overwrite the sub-record's
 * checked-row halfword, as another task would).
 * Literal rows give the expected edits by hand; the model must also match them. Flawed models (one deviation each) must be rejected
 * by a row and by the seeded sweep.
 */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "memmap.h"
#include "runtime.h"
#include "dbgmenu.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* the rows list the fields they set (the others are zero) */
#pragma GCC diagnostic ignored "-Wmissing-field-initializers"

_Static_assert(FT_SAME_TYPE(Dbg_menu_step_normal_weapon, s32 (DbgMenuRec *)), "Dbg_menu_step_normal_weapon takes the menu record and returns s32");
_Static_assert(FT_SAME_TYPE(Dbg_menu_step_headgear, s32 (DbgMenuRec *)), "Dbg_menu_step_headgear takes the menu record and returns s32");
_Static_assert(FT_SAME_TYPE(Dbg_menu_step_pad_layout, s32 (DbgMenuRec *)), "Dbg_menu_step_pad_layout takes the menu record and returns s32");
_Static_assert(FT_SAME_TYPE(Dbg_menu_step_size_choice, s32 (DbgMenuRec *)), "Dbg_menu_step_size_choice takes the menu record and returns s32");

#define REC 0x1F0000u /* the menu record */
#define TF(v, r) (0x8DCD4u + 0x20u * (v) + 16u * (r)) /* flag word of row r of variant v */
#define TM(v, r) (TF(v, r) + 4u) /* its text (the mark is byte 0) */
#define SB(v) (REC + 0x18u + 8u * (v)) /* the variant's sub-record */
#define BUFSTART 0xBEAD8u
#define BUFEND 0xBEF88u
#define KB ((u32)PS1_KSEG0_BASE)
#define SNAPSZ 5 /* bytes at B531A, B531B, B5321, B5323, C1B64 */
#define MAXEV 8
#define NFLAW 10

typedef struct {
    int var;
    u8 state;
    u16 btn;
    s8 hold, sel, cu;
    u16 prev;
    u8 plb[4]; /* B531A, B531B, B5321, B5323 */
    u8 c1b64;
    u32 curoff; /* the debug-text cursor, from the buffer start */
    u32 a58x;   /* the debug-text switch word, xor 0x400000 (zero: the gate is closed) */
    u32 g824;
    u8 d4, dc;
    u32 flags[2];
    u8 txt[2][12];
    int bg;   /* random bytes around the tables and the record */
    int pert; /* 1: a random halfword into the sub-record's checked row after each double, 2: pv */
    u16 pv;
    u32 seed;
} Case;

typedef struct {
    s32 (*fn)(DbgMenuRec *);
    s8 hold;
    u32 sync;
    int also23; /* also writes B5323 */
    int call;   /* calls Actor_pad_masks_load, with unsigned row compares */
} Var;

static const Var vars[4] = {
    {Dbg_menu_step_normal_weapon, 0, 0xB5321u, 1, 0},
    {Dbg_menu_step_headgear, 2, 0xB531Au, 0, 0},
    {Dbg_menu_step_pad_layout, 3, 0xC1B64u, 0, 1},
    {Dbg_menu_step_size_choice, 4, 0xB531Bu, 0, 0},
};

typedef struct { int kind; long long a, b, c; u8 snap[SNAPSZ]; } Ev;
typedef struct { Ev e[MAXEV]; unsigned n; } Log;

typedef struct { u32 off; u32 val; int w; } Ed;
typedef struct { int kind; long long a, b; } Want;
typedef struct { const char *name; Case in; Ed ed[20]; unsigned nev; Want ev[2]; } Row;

static int g_wrong; static unsigned fx_fail; static Log lg[2]; static Log *cur; static const Case *cs; static u32 rng; static unsigned g_seen[16]; static unsigned g_checks;
#define W(n) (g_wrong == (n))
#define RK(c) do { g_checks++; if (!(c)) { fx_fail++; if (!g_wrong) { fprintf(stderr, "Dbg_menu_step (%s): check failed: %s (line %d)\n", what, #c, __LINE__); } } } while (0)

static u8 ram_save[PS1_RAM_SIZE], sp_save[PS1_SCRATCH_SIZE], ram_base[PS1_RAM_SIZE], ram_model[PS1_RAM_SIZE], sp_model[PS1_SCRATCH_SIZE];
static u8 ram_got[PS1_RAM_SIZE], sp_got[PS1_SCRATCH_SIZE];
static u32 sr;

static u8 rd8(u32 off) { return ps1ram[off]; }
static void wr8(u32 off, u32 v) { ps1ram[off] = (u8)v; }
static u16 rd16(u32 off) { u16 v; memcpy(&v, ps1ram + off, 2); return v; }
static void wr16(u32 off, u32 v) { u16 x = (u16)v; memcpy(ps1ram + off, &x, 2); }
static u32 rd32(u32 off) { u32 v; memcpy(&v, ps1ram + off, 4); return v; }
static void wr32(u32 off, u32 v) { memcpy(ps1ram + off, &v, 4); }
static u32 nextr(void) { rng = rng * 1664525u + 1013904223u; return rng >> 8; }

static long long ev_record(int kind, long long a, long long b, long long c)
{
    if (cur->n < MAXEV) {
        Ev *e = &cur->e[cur->n];
        e->kind = kind;
        e->a = a;
        e->b = b;
        e->c = c;
        e->snap[0] = rd8(0xB531Au);
        e->snap[1] = rd8(0xB531Bu);
        e->snap[2] = rd8(0xB5321u);
        e->snap[3] = rd8(0xB5323u);
        e->snap[4] = rd8(0xC1B64u);
    }
    cur->n++;
    if (cs->pert == 1) {
        wr16(SB(cs->var) + 6u, nextr());
    } else if (cs->pert == 2) {
        wr16(SB(cs->var) + 6u, cs->pv);
    }
    return 0;
}

static long long gen(int kind, long long a, long long b, long long c) { return ev_record(kind, a, b, c); }

/* the checked row of the variant's sub-record as a row index: unsigned for the call variant, else signed */
static int row_idx(int var, u16 prev) { return vars[var].call ? (int)prev : (int)(s16)prev; }

/* Debug_text_append as the asm does it (for the model): gates, 4 header bytes, the text, a 0; the cursor moves on */
static void model_fe38(u32 arg0, u32 fmt)
{
    u32 c, p;
    u8 b;

    if (!W(10) && (rd32(0x98A58u) & 0x400000u) != 0) {
        return;
    }
    if (rd32(0x98824u) != 0) {
        return;
    }
    if ((s8)rd8(0x987D4u) != 0 && (s8)rd8(0x987D4u) != (s8)rd8(0x987DCu)) {
        return;
    }
    c = rd32(0x9893Cu);
    if (c >= KB + BUFEND) {
        return;
    }
    p = c - KB;
    wr8(p++, (arg0 & 0x100u) >> 8);
    wr8(p++, arg0);
    wr8(p++, arg0 >> 9);
    wr8(p++, (arg0 >> 17) & 7u);
    do {
        b = rd8(fmt++);
        wr8(p++, b);
    } while (b != 0);
    wr32(0x9893Cu, KB + p);
}

static s32 model_step(int var)
{
    const Var *v = &vars[var];
    u32 sb = SB(var);
    u32 t = 0x8DCD4u + 0x20u * (u32)var;
    int hold = (W(2) && var == 3) ? 3 : v->hold;
    int idx, r, k;
    u16 prev;
    s8 st = (s8)rd8(sb);

    switch (st) {
    case 0:
        if (W(8)) {
            prev = (u16)(s16)(s8)rd8(v->sync);
            idx = row_idx(var, prev);
            wr32(t + 16u * (u32)idx, rd32(t + 16u * (u32)idx) | 0x40000u);
        }
        for (r = 0; r < 2; r++) {
            wr32(t + 16u * (u32)r, rd32(t + 16u * (u32)r) & 0xFFFBFFFFu);
        }
        prev = (u16)(s16)(s8)rd8(v->sync);
        wr16(sb + 6u, prev);
        idx = row_idx(var, prev);
        if (!W(8)) {
            wr32(t + 16u * (u32)idx, rd32(t + 16u * (u32)idx) | 0x40000u);
        }
        /* fall through */
    case 2:
        k = (s8)rd8(REC + 0xDu);
        if (W(4) ? (k <= 2) : (k < 2)) {
            wr8(sb + 4u, (u8)k);
        } else {
            wr8(sb + 4u, 1);
        }
        wr8(sb, 1);
        /* fall through */
    case 1:
        wr8(t + 4u, 0x20);
        wr8(t + 4u + 16u, 0x20);
        if ((s8)rd8(REC + 0xCu) == hold) {
            u8 cu = rd8(sb + 4u);

            switch (rd16(REC + 4u)) {
            case 0x10:
                cu = (u8)(cu - 1);
                if ((s8)cu < 0) {
                    cu = 1;
                }
                break;
            case 0x40:
                cu = (u8)(cu + 1);
                if ((s8)cu >= (W(6) ? 3 : 2)) {
                    cu = 0;
                }
                break;
            case 0x2000:
                wr8(sb + 4u, cu);
                prev = rd16(sb + 6u);
                idx = row_idx(var, prev);
                if (!W(7)) {
                    wr32(t + 16u * (u32)idx, rd32(t + 16u * (u32)idx) & 0xFFFBFFFFu);
                }
                wr32(t + 16u * (u32)(s32)(s8)cu, rd32(t + 16u * (u32)(s32)(s8)cu) | 0x40000u);
                wr16(sb + 6u, (u16)(s16)(s8)cu);
                break;
            default:
                break;
            }
            wr8(sb + 4u, cu);
            wr8(REC + 0xDu, cu);
            wr8(t + 4u + 16u * (u32)(s32)(s8)cu, 0x3E);
        }
        for (r = 0; r < (W(5) ? 1 : 2); r++) {
            wr8(0x987D4u, 0);
            model_fe38(rd32(TF(var, r)), TM(var, r));
        }
        return 0;
    case 3:
        prev = rd16(sb + 6u);
        {
            int cmp = v->call ? (W(1) ? (int)(s16)prev : (int)prev) : (int)(s16)prev;

            if (cmp != (s8)rd8(v->sync)) {
                if (v->call) {
                    ev_record(FTG_425FC, (long long)(intptr_t)(ps1ram + 0xB51B0u), (long long)prev, 0);
                    if (!W(9)) {
                        prev = rd16(sb + 6u);
                    }
                    wr8(v->sync, (u8)prev);
                } else {
                    wr8(v->sync, (u8)prev);
                    if (v->also23) {
                        wr8(0xB5323u, (u8)prev);
                    }
                    if (!W(3)) {
                        ev_record(FTG_1F5E4, 0, 0, 0);
                    }
                    ev_record(FTG_IDLE, 0, 0, 0);
                }
            }
        }
        return 0;
    default:
        return 0;
    }
}

static void setup(const Case *c)
{
    u32 s = SB(c->var);
    u32 r;

    memcpy(ps1ram, ram_base, PS1_RAM_SIZE);
    memset(g_scratch, 0xC3, PS1_SCRATCH_SIZE);
    if (c->bg) {
        u32 x = c->seed * 2654435761u + 1u;
        u32 i;

        for (i = 0x8DC00u; i < 0x8DE00u; i++) {
            x = x * 1664525u + 1013904223u;
            ps1ram[i] = (u8)(x >> 24);
        }
        for (i = REC - 16u; i < REC + 0x38u + 16u; i++) {
            x = x * 1664525u + 1013904223u;
            ps1ram[i] = (u8)(x >> 24);
        }
    }
    wr16(REC + 4u, c->btn);
    wr8(REC + 0xCu, (u8)c->hold);
    wr8(REC + 0xDu, (u8)c->sel);
    wr8(s, c->state);
    wr8(s + 4u, (u8)c->cu);
    wr16(s + 6u, c->prev);
    wr8(0xB531Au, c->plb[0]);
    wr8(0xB531Bu, c->plb[1]);
    wr8(0xB5321u, c->plb[2]);
    wr8(0xB5323u, c->plb[3]);
    wr8(0xC1B64u, c->c1b64);
    wr32(0x98A58u, c->a58x ^ 0x400000u);
    wr32(0x98824u, c->g824);
    wr8(0x987D4u, c->d4);
    wr8(0x987DCu, c->dc);
    wr32(0x9893Cu, KB + BUFSTART + c->curoff);
    for (r = 0; r < 2; r++) {
        wr32(TF(c->var, r), c->flags[r]);
        memcpy(ps1ram + TM(c->var, r), c->txt[r], 12);
    }
}

static s32 run_one(const Case *c, int is_model)
{
    s32 ret;

    setup(c);
    cs = c;
    rng = c->seed;
    cur = &lg[is_model ? 0 : 1];
    cur->n = 0;
    if (is_model) {
        ret = model_step(c->var);
    } else {
        ft_gen_hook = gen;
        ret = vars[c->var].fn((DbgMenuRec *)(ps1ram + REC));
        ft_gen_hook = NULL;
    }
    return ret;
}

static int same_log(const Log *x, const Log *y)
{
    unsigned i;

    if (x->n != y->n || x->n > MAXEV) {
        return 0;
    }
    for (i = 0; i < x->n; i++) {
        if (x->e[i].kind != y->e[i].kind || x->e[i].a != y->e[i].a || x->e[i].b != y->e[i].b || x->e[i].c != y->e[i].c
            || memcmp(x->e[i].snap, y->e[i].snap, SNAPSZ) != 0) {
            return 0;
        }
    }
    return 1;
}

static unsigned image_diff(const u8 *ram, const u8 *sp, const u8 *ram2, const u8 *sp2)
{
    unsigned i;

    if (memcmp(ram, ram2, PS1_RAM_SIZE) != 0) {
        for (i = 0; i < PS1_RAM_SIZE; i++) {
            if (ram[i] != ram2[i]) {
                return i + 1;
            }
        }
    }
    if (memcmp(sp, sp2, PS1_SCRATCH_SIZE) != 0) {
        for (i = 0; i < PS1_SCRATCH_SIZE; i++) {
            if (sp[i] != sp2[i]) {
                return PS1_RAM_SIZE + i + 1;
            }
        }
    }
    return 0;
}

static int differ(const Case *c, const char *what)
{
    s32 r1, r2;
    unsigned d;
    int bad;

    r1 = run_one(c, 1);
    memcpy(ram_model, ps1ram, PS1_RAM_SIZE);
    memcpy(sp_model, g_scratch, PS1_SCRATCH_SIZE);
    r2 = run_one(c, 0);
    d = image_diff(ps1ram, g_scratch, ram_model, sp_model);
    bad = d != 0 || r1 != r2 || !same_log(&lg[0], &lg[1]);
    if (bad && !g_wrong) {
        fprintf(stderr, "Dbg_menu_step (%s): var %d state %d diverged (image %u, ret %d/%d, events %u/%u)\n", what, c->var, (s8)c->state, d, (int)r1,
                (int)r2, lg[0].n, lg[1].n);
    }
    return bad;
}

static int log_matches(const Log *l, unsigned nev, const Want *w)
{
    unsigned i;

    if (l->n != nev) {
        return 0;
    }
    for (i = 0; i < nev; i++) {
        long long a = (w[i].kind == FTG_425FC && w[i].a == 1) ? (long long)(intptr_t)(ps1ram + 0xB51B0u) : w[i].a;

        if (l->e[i].kind != w[i].kind || l->e[i].a != a || l->e[i].b != w[i].b) {
            return 0;
        }
    }
    return 1;
}

/* does the model (is_model) or the C leave exactly the row's edits on the input image, with the row's events? */
static int row_ok(const Row *row, int is_model)
{
    s32 ret = run_one(&row->in, is_model);
    const Log *l = &lg[is_model ? 0 : 1];
    unsigned i;

    memcpy(ram_got, ps1ram, PS1_RAM_SIZE);
    memcpy(sp_got, g_scratch, PS1_SCRATCH_SIZE);
    setup(&row->in);
    for (i = 0; i < 20 && row->ed[i].w != 0; i++) {
        if (row->ed[i].w == 1) {
            wr8(row->ed[i].off, row->ed[i].val);
        } else if (row->ed[i].w == 2) {
            wr16(row->ed[i].off, row->ed[i].val);
        } else {
            wr32(row->ed[i].off, row->ed[i].val);
        }
    }
    return ret == 0 && image_diff(ram_got, sp_got, ps1ram, g_scratch) == 0 && log_matches(l, row->nev, row->ev);
}

#define E1(o, v) {(o), (v), 1}
#define E2(o, v) {(o), (v), 2}
#define E4(o, v) {(o), (v), 4}

static const Row rows[] = {
    /* A: variant 0, up from row 0 wraps to row 1; the print gate is closed */
    {"A up wrap",
     {.var = 0, .state = 1, .btn = 0x10, .hold = 0, .cu = 0},
     {E1(SB(0) + 4u, 1), E1(REC + 0xDu, 1), E1(TM(0, 0), 0x20), E1(TM(0, 1), 0x3E)},
     0,
     {{0}}},
    /* B: variant 1 (hold 2), down from row 1 wraps to row 0 */
    {"B down wrap",
     {.var = 1, .state = 1, .btn = 0x40, .hold = 2, .sel = 5, .cu = 1},
     {E1(SB(1) + 4u, 0), E1(REC + 0xDu, 0), E1(TM(1, 0), 0x3E), E1(TM(1, 1), 0x20)},
     0,
     {{0}}},
    /* C: variant 2 (hold 3), the A button moves the check from row 1 to row 0 */
    {"C check",
     {.var = 2, .state = 1, .btn = 0x2000, .hold = 3, .cu = 0, .prev = 1, .flags = {1, 0x40005}},
     {E4(TF(2, 1), 5), E4(TF(2, 0), 0x40001), E2(SB(2) + 6u, 0), E1(TM(2, 0), 0x3E), E1(TM(2, 1), 0x20)},
     0,
     {{0}}},
    /* D: variant 3 (hold 4), up from row 1 */
    {"D hold 4",
     {.var = 3, .state = 1, .btn = 0x10, .hold = 4, .sel = 9, .cu = 1},
     {E1(SB(3) + 4u, 0), E1(REC + 0xDu, 0), E1(TM(3, 0), 0x3E), E1(TM(3, 1), 0x20)},
     0,
     {{0}}},
    /* D2: variant 3 with hold 3: only the marks */
    {"D2 hold mismatch",
     {.var = 3, .state = 1, .btn = 0x10, .hold = 3, .cu = 1},
     {E1(TM(3, 0), 0x20), E1(TM(3, 1), 0x20)},
     0,
     {{0}}},
    /* E: variant 0, state 0: the flags are cleared, the checked row 2 is outside the two rows (the word at 0x8DCF4), the selection 2 gives the cursor 1 */
    {"E state 0",
     {.var = 0, .state = 0, .hold = 1, .sel = 2, .plb = {0, 0, 2, 0}, .flags = {0x40007, 0x40007}},
     {E4(TF(0, 0), 7), E4(TF(0, 1), 7), E4(0x8DCF4u, 0x40000), E2(SB(0) + 6u, 2), E1(SB(0) + 4u, 1), E1(SB(0), 1), E1(TM(0, 0), 0x20), E1(TM(0, 1), 0x20)},
     0,
     {{0}}},
    /* E2: state 0, checked row 1 */
    {"E2 state 0 row 1",
     {.var = 0, .state = 0, .hold = 1, .plb = {0, 0, 1, 0}},
     {E4(TF(0, 1), 0x40000), E2(SB(0) + 6u, 1), E1(SB(0), 1), E1(TM(0, 0), 0x20), E1(TM(0, 1), 0x20)},
     0,
     {{0}}},
    /* F: state 3 of variant 0 with a different row: both bytes follow, then the two calls */
    {"F sync",
     {.var = 0, .state = 3, .prev = 3, .plb = {0, 0, 7, 9}},
     {E1(0xB5321u, 3), E1(0xB5323u, 3)},
     2,
     {{FTG_1F5E4, 0, 0}, {FTG_IDLE, 0, 0}}},
    /* G: state 3 of variant 2: the row 0xFFFF is unsigned, so it differs from the byte 0xFF (-1): the call is made, nothing changes */
    {"G unsigned compare",
     {.var = 2, .state = 3, .prev = 0xFFFF, .c1b64 = 0xFF},
     {{0}},
     1,
     {{FTG_425FC, 1, 0xFFFF}}},
    /* G2: the row is read again after the call (another task wrote 9) */
    {"G2 reload",
     {.var = 2, .state = 3, .prev = 5, .c1b64 = 7, .pert = 2, .pv = 9},
     {E2(SB(2) + 6u, 9), E1(0xC1B64u, 9)},
     1,
     {{FTG_425FC, 1, 5}}},
    /* H: equal: nothing; H2: signed halfword compare differs, the byte stays */
    {"H equal", {.var = 1, .state = 3, .prev = 2, .plb = {2, 0, 0, 0}}, {{0}}, 0, {{0}}},
    {"H2 differ",
     {.var = 1, .state = 3, .prev = 0x102, .plb = {2, 0, 0, 0}},
     {{0}},
     2,
     {{FTG_1F5E4, 0, 0}, {FTG_IDLE, 0, 0}}},
    /* I: other states do nothing */
    {"I1 state 7", {.var = 3, .state = 7, .btn = 0x10, .hold = 4}, {{0}}, 0, {{0}}},
    {"I2 state 0xFF", {.var = 3, .state = 0xFF, .btn = 0x10, .hold = 4}, {{0}}, 0, {{0}}},
    {"I3 state 4", {.var = 3, .state = 4, .btn = 0x10, .hold = 4}, {{0}}, 0, {{0}}},
    /* J: the print gate is open: row 0 then row 1 go into the buffer, the cursor moves on by 14 */
    {"J print",
     {.var = 0, .state = 1, .hold = 1, .a58x = 0x400000, .flags = {0x00060100, 0x00020000}, .txt = {{0x7F, 'A', 'B'}, {0x7F}}},
     {E1(BUFSTART + 0u, 1), E1(BUFSTART + 3u, 3), E1(BUFSTART + 4u, 0x20), E1(BUFSTART + 5u, 'A'), E1(BUFSTART + 6u, 'B'), E1(BUFSTART + 11u, 1),
      E1(BUFSTART + 12u, 0x20), E4(0x9893Cu, KB + BUFSTART + 14u), E1(TM(0, 0), 0x20), E1(TM(0, 1), 0x20)},
     0,
     {{0}}},
    /* K: the cursor is at the end of the buffer: nothing is printed */
    {"K buffer full",
     {.var = 0, .state = 1, .hold = 1, .a58x = 0x400000, .curoff = 0x4B0, .flags = {0x00060100, 0x00020000}, .txt = {{0x7F, 'A', 'B'}, {0x7F}}},
     {E1(TM(0, 0), 0x20), E1(TM(0, 1), 0x20)},
     0,
     {{0}}},
};

static u32 srand32(void) { sr = sr * 1103515245u + 12345u; return sr >> 8; }

static u8 pick8(void)
{
    static const u8 sp[11] = {0, 1, 2, 3, 0x7E, 0x7F, 0x80, 0x81, 0xFD, 0xFE, 0xFF};

    if (srand32() % 3u != 0) {
        return sp[srand32() % 11u];
    }
    return (u8)srand32();
}

static u8 *sync_slot(Case *c)
{
    switch (c->var) {
    case 0:
        return &c->plb[2];
    case 1:
        return &c->plb[0];
    case 2:
        return &c->c1b64;
    default:
        return &c->plb[1];
    }
}

static void gen_case(Case *c)
{
    static const u8 st4[4] = {4, 7, 0x80, 0xFF};
    static const u16 bt[9] = {0x10, 0x40, 0x2000, 0x10, 0x40, 0x2000, 0, 0x4010, 0};
    static const u16 pv[8] = {0, 1, 2, 3, 0xFFFF, 0xFFFE, 0x8000, 0x7FFF};
    u32 r;
    unsigned i, k, len;

    memset(c, 0, sizeof *c);
    c->var = (int)(srand32() & 3u);
    r = srand32() % 12u;
    c->state = r < 2 ? 0 : r < 7 ? 1 : r < 9 ? 2 : r < 11 ? 3 : st4[srand32() & 3u];
    c->hold = (srand32() % 3u != 0) ? vars[c->var].hold : (s8)pick8();
    c->btn = (srand32() % 10u == 0) ? (u16)srand32() : bt[srand32() % 9u];
    c->sel = (s8)pick8();
    c->cu = (s8)pick8();
    c->prev = (srand32() % 3u != 0) ? pv[srand32() & 7u] : (u16)srand32();
    for (i = 0; i < 4; i++) {
        c->plb[i] = pick8();
    }
    c->c1b64 = pick8();
    if (srand32() & 1u) {
        *sync_slot(c) = (u8)c->prev;
    }
    c->curoff = (srand32() % 4u != 0) ? srand32() % 0x21u : (BUFEND - 24u - BUFSTART) + srand32() % 36u;
    r = srand32() & ~0x400000u;
    if (srand32() % 6u == 0) {
        r |= 0x400000u;
    }
    c->a58x = r ^ 0x400000u;
    c->g824 = (srand32() % 8u == 0) ? srand32() | 1u : 0;
    c->d4 = pick8();
    c->dc = pick8();
    for (i = 0; i < 2; i++) {
        c->flags[i] = srand32() ^ (srand32() << 8);
        c->txt[i][0] = (u8)srand32();
        len = srand32() % 11u;
        for (k = 1; k <= len; k++) {
            u8 ch = (u8)(0x21u + srand32() % 0x5Eu);

            c->txt[i][k] = (ch == '%' || ch == '$') ? 'x' : ch;
        }
    }
    c->bg = 1;
    c->pert = (srand32() % 3u == 0) ? 1 : 0;
    c->seed = srand32();
}

/* which paths of the asm the case reaches (every counter must be hit more than 30 times) */
static void count_path(const Case *c)
{
    const Var *v = &vars[c->var];
    Case t = *c;
    s8 st = (s8)c->state;
    int body = st >= 0 && st <= 2;
    int hit = body && c->hold == v->hold;
    int open = (c->a58x & 0x400000u) != 0 && c->g824 == 0;
    int differs = (v->call ? (int)c->prev : (int)(s16)c->prev) != (s8)*sync_slot(&t);

    if (body) {
        g_seen[st]++;
    }
    if (st == 3) {
        g_seen[differs ? 3 : 4]++;
    }
    if (!body && st != 3) {
        g_seen[5]++;
    }
    if (hit && c->btn == 0x10) {
        g_seen[6]++;
    }
    if (hit && c->btn == 0x40) {
        g_seen[7]++;
    }
    if (hit && c->btn == 0x2000) {
        g_seen[8]++;
    }
    if (body && open && c->curoff < BUFEND - BUFSTART) {
        g_seen[9]++;
    }
    if (st == 3 && v->call && differs) {
        g_seen[10]++;
    }
    if (st == 1 && hit && c->btn == 0x10 && (s8)(u8)(c->cu - 1) < 0) {
        g_seen[11]++;
    }
    if (st == 1 && hit && c->btn == 0x40 && (s8)(u8)(c->cu + 1) >= 2) {
        g_seen[12]++;
    }
    if ((st == 0 || st == 2) && c->sel >= 2) {
        g_seen[13]++;
    }
    if (body && open && c->curoff >= BUFEND - BUFSTART) {
        g_seen[14]++;
    }
}

void functest_Dbg_menu_step(void)
{
    static const char *const what = "Dbg_menu_step";
    static const u32 ctl[] = {BUFSTART, BUFSTART + 4u, 0x9893Cu, TM(0, 0), REC + 0xDu, REC + 0x1Cu, 0xC1B64u};
    unsigned i, w, n, rej_row, rej_seed, nrows = (unsigned)(sizeof rows / sizeof rows[0]);
    Case c, probe;

    memcpy(ram_save, ps1ram, PS1_RAM_SIZE);
    memcpy(sp_save, g_scratch, PS1_SCRATCH_SIZE);
    memset(ps1ram, 0, PS1_RAM_SIZE);
    memcpy(ram_base, ps1ram, PS1_RAM_SIZE);
    memset(g_seen, 0, sizeof g_seen);

    for (i = 0; i < nrows; i++) {
        if (!row_ok(&rows[i], 1)) {
            fx_fail++;
            fprintf(stderr, "Dbg_menu_step: model differs from literal row '%s'\n", rows[i].name);
        }
        if (!row_ok(&rows[i], 0)) {
            fx_fail++;
            fprintf(stderr, "Dbg_menu_step: C differs from literal row '%s'\n", rows[i].name);
        }
        c = rows[i].in;
        RK(!differ(&c, rows[i].name));
    }

    /* image_diff sees a changed byte in RAM or the scratchpad */
    probe = rows[15].in;
    run_one(&probe, 1);
    memcpy(ram_model, ps1ram, PS1_RAM_SIZE);
    memcpy(sp_model, g_scratch, PS1_SCRATCH_SIZE);
    for (i = 0; i < sizeof ctl / sizeof ctl[0]; i++) {
        ram_model[ctl[i]] ^= 0x10;
        RK(image_diff(ps1ram, g_scratch, ram_model, sp_model) == ctl[i] + 1);
        ram_model[ctl[i]] ^= 0x10;
    }
    sp_model[0x321] ^= 1;
    RK(image_diff(ps1ram, g_scratch, ram_model, sp_model) == PS1_RAM_SIZE + 0x321u + 1u);
    sp_model[0x321] ^= 1;
    RK(image_diff(ps1ram, g_scratch, ram_model, sp_model) == 0);

    /* each flawed model is rejected by a literal row and by the seeded cases */
    for (w = 1; w <= NFLAW; w++) {
        rej_row = 0;
        g_wrong = (int)w;
        for (i = 0; i < nrows; i++) {
            if (!row_ok(&rows[i], 1)) {
                rej_row++;
            }
        }
        g_wrong = 0;
        sr = 0x1234567u + w;
        rej_seed = 0;
        for (i = 0; i < 3000u && rej_seed == 0; i++) {
            unsigned dd;
            s32 fr, cr;

            gen_case(&c);
            g_wrong = (int)w;
            fr = run_one(&c, 1);
            g_wrong = 0;
            memcpy(ram_model, ps1ram, PS1_RAM_SIZE);
            memcpy(sp_model, g_scratch, PS1_SCRATCH_SIZE);
            cr = run_one(&c, 0);
            dd = image_diff(ps1ram, g_scratch, ram_model, sp_model);
            if (dd != 0 || fr != cr || !same_log(&lg[0], &lg[1])) {
                rej_seed++;
            }
        }
        if (rej_row == 0 || rej_seed == 0) {
            fprintf(stderr, "Dbg_menu_step: flawed model %u not rejected (rows %u, seeded %u)\n", w, rej_row, rej_seed);
        }
        RK(rej_row > 0);
        RK(rej_seed > 0);
    }
    g_wrong = 0;

    /* the seeded sweep */
    sr = 0xC0FFEEu;
    n = 6000;
    for (i = 0; i < n; i++) {
        gen_case(&c);
        count_path(&c);
        RK(!differ(&c, "seeded"));
    }
    if (getenv("FT_COUNTS") != NULL) {
        fprintf(stderr, "Dbg_menu_step counts:");
        for (i = 0; i < 15; i++) {
            fprintf(stderr, " %u", g_seen[i]);
        }
        fprintf(stderr, "\n");
    }
    for (i = 0; i < 15; i++) {
        RK(g_seen[i] > 30u);
    }

    FT_CHECK(fx_fail == 0);
    memcpy(ps1ram, ram_save, PS1_RAM_SIZE);
    memcpy(g_scratch, sp_save, PS1_SCRATCH_SIZE);
    ft_gen_hook = NULL;
    cur = NULL;
    cs = NULL;
    (void)g_checks;
}
