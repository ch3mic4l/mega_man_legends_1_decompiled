/* DATA-OK: test fixtures, not game data. The hex literals are RAM offsets, pad masks, flag words and the expected values derived by hand from the asm. */
/*
 * Dbg_menu_step_special_weapon: the 14-row cursor step of the debug menu (the menu record at 0x1F0000, its sub-record at +0x10; a table of 14 rows of a
 * flag word and a 12-byte text at 0x8DBF4). The functest models the asm: a state byte (0: set the checked row from Player_work f170 and
 * fall into 2; 2: take the cursor from the record's selection, capped at 13; 1: the menu body; 3: copy a changed checked row to f170 and
 * f172, set f44F when it is not 0, then call Stage_sync_player_sounds and Cd_wait_idle; any other state: nothing). The body blanks the 14 marks;
 * when the record's active byte is 1 it checks the cursor row (0x2000), moves the cursor up (0x10) or down (0x40), or repeats a held
 * key (0x100000 / 0x400000 without the press bit) once the counter at 0x98700 has reached 16, wraps the cursor, copies it to the
 * selection and marks its row; then the 14 rows are printed with Debug_text_append, which runs for real: the compare covers the whole RAM
 * image and scratchpad, so the debug-text buffer and its cursor are checked as well.
 * The callees Stage_sync_player_sounds and Cd_wait_idle are doubles that record the call and the synced bytes (and may overwrite the sub-record's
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

_Static_assert(FT_SAME_TYPE(Dbg_menu_step_special_weapon, s32 (ModeMenuRec *)), "Dbg_menu_step_special_weapon takes the menu record and returns s32");

#define REC 0x1F0000u      /* the menu record */
#define SUB (REC + 0x10u)  /* its sub-record */
#define TF(r) (0x8DBF4u + 16u * (u32)(r)) /* flag word of row r */
#define TM(r) (TF(r) + 4u) /* its text (the mark is byte 0) */
#define CNT 0x98700u       /* the key-repeat counter */
#define F170 0xB5320u
#define F172 0xB5322u
#define F44F 0xB55FFu
#define BUFSTART 0xBEAD8u
#define BUFEND 0xBEF88u
#define KB ((u32)PS1_KSEG0_BASE)
#define NROW 14
#define SNAPSZ 3 /* bytes at B5320, B5322, B55FF */
#define MAXEV 8
#define NFLAW 11

typedef struct {
    u8 state;
    u32 btn; /* the pad word at rec+4 (the low half is the buttons halfword) */
    s8 active, sel, cu;
    u16 prev;
    u32 cnt;
    u8 f170, f172, f44f;
    u32 curoff; /* the debug-text cursor, from the buffer start */
    u32 a58x;   /* the debug-text switch word, xor 0x400000 (zero: the gate is closed) */
    u32 g824;
    u8 d4, dc;
    u32 flags[NROW];
    u8 txt[NROW][12];
    int bg;   /* random bytes around the table and the record */
    int pert; /* 1: a random halfword into the sub-record's checked row after each double, 2: pv */
    u16 pv;
    u32 seed;
} Case;

typedef struct { int kind; long long a, b, c; u8 snap[SNAPSZ]; } Ev;
typedef struct { Ev e[MAXEV]; unsigned n; } Log;

typedef struct { u32 off; u32 val; int w; } Ed;
typedef struct { int kind; long long a, b; } Want;
typedef struct { const char *name; Case in; Ed ed[48]; unsigned nev; Want ev[2]; } Row;

static int g_wrong; static unsigned fx_fail; static Log lg[2]; static Log *cur; static const Case *cs; static u32 rng; static unsigned g_seen[16]; static unsigned g_checks;
#define W(n) (g_wrong == (n))
#define RK(c) do { g_checks++; if (!(c)) { fx_fail++; if (!g_wrong) { fprintf(stderr, "Mode_menu_step (%s): check failed: %s (line %d)\n", what, #c, __LINE__); } } } while (0)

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
        e->snap[0] = rd8(F170);
        e->snap[1] = rd8(F172);
        e->snap[2] = rd8(F44F);
    }
    cur->n++;
    if (cs->pert == 1) {
        wr16(SUB + 6u, nextr());
    } else if (cs->pert == 2) {
        wr16(SUB + 6u, cs->pv);
    }
    return 0;
}

static long long gen(int kind, long long a, long long b, long long c) { return ev_record(kind, a, b, c); }

/* Debug_text_append as the asm does it (for the model): gates, 4 header bytes, the text, a 0; the cursor moves on */
static void model_fe38(u32 arg0, u32 fmt)
{
    u32 c, p;
    u8 b;

    if (!W(NFLAW) && (rd32(0x98A58u) & 0x400000u) != 0) {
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

/* a held key: step the cursor once the counter has reached 16, else count */
static void model_repeat(int delta)
{
    u32 cnt = rd32(CNT);

    if (cnt >= (W(1) ? 15u : 16u)) {
        wr8(SUB + 4u, (u8)(rd8(SUB + 4u) + delta));
        if (W(9)) {
            wr32(CNT, 0);
        }
    } else {
        wr32(CNT, cnt + 1u);
    }
}

static s32 model_step(void)
{
    int r, k;
    s16 p;
    s8 st = (s8)rd8(SUB);

    switch (st) {
    case 0:
        for (r = 0; r < NROW; r++) {
            wr32(TF(r), rd32(TF(r)) & 0xFFFBFFFFu);
        }
        wr16(SUB + 6u, (u16)(s16)(s8)rd8(W(10) ? F172 : F170));
        p = (s16)rd16(SUB + 6u);
        wr32(TF(p), rd32(TF(p)) | 0x40000u);
        /* fall through */
    case 2:
        k = (s8)rd8(REC + 0xDu);
        if (W(8) ? (k <= 14) : (k < 14)) {
            wr8(SUB + 4u, (u8)k);
        } else {
            wr8(SUB + 4u, 13);
        }
        wr8(SUB, 1);
        /* fall through */
    case 1:
        for (r = NROW - 1; r >= 0; r--) {
            wr8(TM(r), 0x20);
        }
        if ((s8)rd8(REC + 0xCu) == 1) {
            u16 buttons = rd16(REC + 4u);
            u32 word = rd32(REC + 4u);
            s8 cu;

            if (buttons & 0x2000u) {
                p = (s16)rd16(SUB + 6u);
                wr32(TF(p), rd32(TF(p)) & 0xFFFBFFFFu);
                cu = (s8)rd8(SUB + 4u);
                wr32(TF(cu), rd32(TF(cu)) | 0x40000u);
                if (!W(7)) {
                    wr32(CNT, 0);
                }
                wr16(SUB + 6u, (u16)(s16)(s8)rd8(SUB + 4u));
            } else if (buttons & 0x10u) {
                wr8(SUB + 4u, (u8)(rd8(SUB + 4u) - 1u));
                wr32(CNT, 0);
            } else if ((word & 0x100010u) == 0x100000u) {
                model_repeat(-1);
            } else if (buttons & 0x40u) {
                wr8(SUB + 4u, (u8)(rd8(SUB + 4u) + 1u));
                wr32(CNT, 0);
            } else if ((word & 0x400040u) == 0x400000u) {
                model_repeat(1);
            }
            if ((s8)rd8(SUB + 4u) < 0) {
                wr8(SUB + 4u, W(2) ? 0 : 13);
            }
            if ((s8)rd8(SUB + 4u) >= 14) {
                wr8(SUB + 4u, 0);
            }
            wr8(REC + 0xDu, rd8(SUB + 4u));
            wr8(TM((s8)rd8(SUB + 4u)), 0x3E);
        }
        for (r = 0; r < (W(6) ? NROW - 1 : NROW); r++) {
            wr8(0x987D4u, 0);
            model_fe38(rd32(TF(r)), TM(r));
        }
        return 0;
    case 3:
        p = (s16)rd16(SUB + 6u);
        if (p != (s8)rd8(F170)) {
            if (!W(4)) {
                wr8(F172, (u8)p);
            }
            wr8(F170, (u8)p);
            if (!W(3) && (s8)rd8(F170) != 0) {
                wr8(F44F, 1);
            }
            ev_record(FTG_1F5E4, 0, 0, 0);
            if (!W(5)) {
                ev_record(FTG_IDLE, 0, 0, 0);
            }
        }
        return 0;
    default:
        return 0;
    }
}

static void setup(const Case *c)
{
    u32 r;

    memcpy(ps1ram, ram_base, PS1_RAM_SIZE);
    memset(g_scratch, 0xC3, PS1_SCRATCH_SIZE);
    if (c->bg) {
        u32 x = c->seed * 2654435761u + 1u;
        u32 i;

        for (i = 0x8DB00u; i < 0x8DE00u; i++) {
            x = x * 1664525u + 1013904223u;
            ps1ram[i] = (u8)(x >> 24);
        }
        for (i = REC - 16u; i < REC + 0x18u + 16u; i++) {
            x = x * 1664525u + 1013904223u;
            ps1ram[i] = (u8)(x >> 24);
        }
    }
    wr32(REC + 4u, c->btn);
    wr8(REC + 0xCu, (u8)c->active);
    wr8(REC + 0xDu, (u8)c->sel);
    wr8(SUB, c->state);
    wr8(SUB + 4u, (u8)c->cu);
    wr16(SUB + 6u, c->prev);
    wr32(CNT, c->cnt);
    wr8(F170, c->f170);
    wr8(F172, c->f172);
    wr8(F44F, c->f44f);
    wr32(0x98A58u, c->a58x ^ 0x400000u);
    wr32(0x98824u, c->g824);
    wr8(0x987D4u, c->d4);
    wr8(0x987DCu, c->dc);
    wr32(0x9893Cu, KB + BUFSTART + c->curoff);
    for (r = 0; r < NROW; r++) {
        wr32(TF(r), c->flags[r]);
        memcpy(ps1ram + TM(r), c->txt[r], 12);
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
        ret = model_step();
    } else {
        ft_gen_hook = gen;
        ret = Dbg_menu_step_special_weapon((ModeMenuRec *)(ps1ram + REC));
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
        fprintf(stderr, "Mode_menu_step (%s): state %d diverged (image %u, ret %d/%d, events %u/%u)\n", what, (s8)c->state, d, (int)r1, (int)r2,
                lg[0].n, lg[1].n);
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
        if (l->e[i].kind != w[i].kind || l->e[i].a != w[i].a || l->e[i].b != w[i].b) {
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
    for (i = 0; i < 48 && row->ed[i].w != 0; i++) {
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
/* every row of state 1 blanks the 14 marks; the edits list only the 0x3E mark (0x20 is written over the zero text) */
#define BLANKS E1(TM(0), 0x20), E1(TM(1), 0x20), E1(TM(2), 0x20), E1(TM(3), 0x20), E1(TM(4), 0x20), E1(TM(5), 0x20), E1(TM(6), 0x20), \
    E1(TM(7), 0x20), E1(TM(8), 0x20), E1(TM(9), 0x20), E1(TM(10), 0x20), E1(TM(11), 0x20), E1(TM(12), 0x20), E1(TM(13), 0x20)

/* row J: the k-th empty row (rows 2..13: four zero header bytes, the blank mark, the 0) */
#define EMPTY(k) E1(BUFSTART + 14u + 6u * (k) + 4u, 0x20)

static const Row rows[] = {
    /* A: up from row 0 wraps to row 13; the print gate is closed */
    {"A up wrap",
     {.state = 1, .btn = 0x10, .active = 1, .cu = 0, .cnt = 9},
     {BLANKS, E1(SUB + 4u, 13), E1(REC + 0xDu, 13), E1(TM(13), 0x3E), E4(CNT, 0)},
     0,
     {{0}}},
    /* B: down from row 13 wraps to row 0 */
    {"B down wrap",
     {.state = 1, .btn = 0x40, .active = 1, .sel = 5, .cu = 13, .cnt = 3},
     {BLANKS, E1(SUB + 4u, 0), E1(REC + 0xDu, 0), E1(TM(0), 0x3E), E4(CNT, 0)},
     0,
     {{0}}},
    /* C: the A button moves the check from row 1 to row 4 and clears the counter */
    {"C check",
     {.state = 1, .btn = 0x2010, .active = 1, .cu = 4, .prev = 1, .cnt = 7, .flags = {0, 0x40005, 0, 0, 1}},
     {BLANKS, E4(TF(1), 5), E4(TF(4), 0x40001), E2(SUB + 6u, 4), E1(REC + 0xDu, 4), E1(TM(4), 0x3E), E4(CNT, 0)},
     0,
     {{0}}},
    /* D: the up key held, the counter at 15: it counts to 16, the cursor stays */
    {"D repeat up count",
     {.state = 1, .btn = 0x100000, .active = 1, .cu = 6, .cnt = 15},
     {BLANKS, E4(CNT, 16), E1(REC + 0xDu, 6), E1(TM(6), 0x3E)},
     0,
     {{0}}},
    /* D2: the counter at 16: the cursor steps up, the counter stays */
    {"D2 repeat up step",
     {.state = 1, .btn = 0x100000, .active = 1, .cu = 6, .cnt = 16},
     {BLANKS, E1(SUB + 4u, 5), E1(REC + 0xDu, 5), E1(TM(5), 0x3E)},
     0,
     {{0}}},
    /* D3: the down key held at 15, then at 16 from row 13 (wraps to 0) */
    {"D3 repeat down count",
     {.state = 1, .btn = 0x400000, .active = 1, .cu = 2, .cnt = 15},
     {BLANKS, E4(CNT, 16), E1(REC + 0xDu, 2), E1(TM(2), 0x3E)},
     0,
     {{0}}},
    {"D4 repeat down step",
     {.state = 1, .btn = 0x400000, .active = 1, .cu = 13, .cnt = 16},
     {BLANKS, E1(SUB + 4u, 0), E1(REC + 0xDu, 0), E1(TM(0), 0x3E)},
     0,
     {{0}}},
    /* D5: inactive: only the marks */
    {"D5 inactive",
     {.state = 1, .btn = 0x10, .active = 2, .cu = 1},
     {BLANKS},
     0,
     {{0}}},
    /* E: state 0: the flags are cleared, f170 = 9 is checked, the selection 14 gives the cursor 13 */
    {"E state 0",
     {.state = 0, .active = 0, .sel = 14, .f170 = 9, .f172 = 3, .flags = {0x40007, 0x40007}},
     {BLANKS, E4(TF(0), 7), E4(TF(1), 7), E4(TF(9), 0x40000), E2(SUB + 6u, 9), E1(SUB + 4u, 13), E1(SUB, 1)},
     0,
     {{0}}},
    /* E2: state 2, the selection 13 is kept */
    {"E2 state 2",
     {.state = 2, .sel = 13, .cu = 2},
     {BLANKS, E1(SUB + 4u, 13), E1(SUB, 1)},
     0,
     {{0}}},
    /* F: state 3 with a different row: f170 and f172 follow, f44F is set, then the two calls */
    {"F sync",
     {.state = 3, .prev = 3, .f170 = 7, .f172 = 9},
     {E1(F170, 3), E1(F172, 3), E1(F44F, 1)},
     2,
     {{FTG_1F5E4, 0, 0}, {FTG_IDLE, 0, 0}}},
    /* F2: the new row is 0: no f44F */
    {"F2 sync 0",
     {.state = 3, .prev = 0, .f170 = 7, .f172 = 9},
     {E1(F170, 0), E1(F172, 0)},
     2,
     {{FTG_1F5E4, 0, 0}, {FTG_IDLE, 0, 0}}},
    /* H: equal: nothing */
    {"H equal", {.state = 3, .prev = 0xFFFF, .f170 = 0xFF}, {{0}}, 0, {{0}}},
    /* I: other states do nothing */
    {"I1 state 7", {.state = 7, .btn = 0x10, .active = 1}, {{0}}, 0, {{0}}},
    {"I2 state 0xFF", {.state = 0xFF, .btn = 0x10, .active = 1}, {{0}}, 0, {{0}}},
    /* J: the print gate is open: rows 0 and 1 go into the buffer, then the 12 empty rows (5 bytes each) */
    {"J print",
     {.state = 1, .active = 0, .a58x = 0x400000, .flags = {0x00060100, 0x00020000}, .txt = {{0x7F, 'A', 'B'}, {0x7F}}},
     {BLANKS, E1(BUFSTART + 0u, 1), E1(BUFSTART + 3u, 3), E1(BUFSTART + 4u, 0x20), E1(BUFSTART + 5u, 'A'), E1(BUFSTART + 6u, 'B'),
      E1(BUFSTART + 11u, 1), E1(BUFSTART + 12u, 0x20), EMPTY(0), EMPTY(1), EMPTY(2), EMPTY(3), EMPTY(4), EMPTY(5), EMPTY(6), EMPTY(7),
      EMPTY(8), EMPTY(9), EMPTY(10), EMPTY(11), E4(0x9893Cu, KB + BUFSTART + 14u + 12u * 6u)},
     0,
     {{0}}},
    /* K: the cursor is at the end of the buffer: nothing is printed */
    {"K buffer full",
     {.state = 1, .active = 0, .a58x = 0x400000, .curoff = 0x4B0, .flags = {0x00060100, 0x00020000}, .txt = {{0x7F, 'A', 'B'}, {0x7F}}},
     {BLANKS},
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

/* a row index: mostly 0..14 */
static s8 pick_row(void)
{
    return (srand32() % 4u != 0) ? (s8)(srand32() % 15u) : (s8)pick8();
}

static void gen_case(Case *c)
{
    static const u8 st4[4] = {4, 7, 0x80, 0xFF};
    static const u32 bt[12] = {0x10, 0x40, 0x2000, 0x100000, 0x400000, 0x100010, 0x400040, 0, 0x2010, 0x500000, 0x2400000, 0x40};
    static const u32 cn[6] = {0, 15, 16, 17, 0xFFFFFFFFu, 3};
    static const u16 pv[8] = {0, 1, 2, 13, 0xFFFF, 0xFFFE, 0x8000, 0x7FFF};
    u32 r;
    unsigned i, k, len;

    memset(c, 0, sizeof *c);
    r = srand32() % 12u;
    c->state = r < 2 ? 0 : r < 7 ? 1 : r < 9 ? 2 : r < 11 ? 3 : st4[srand32() & 3u];
    c->active = (srand32() % 4u != 0) ? 1 : (s8)pick8();
    c->btn = (srand32() % 10u == 0) ? (srand32() ^ (srand32() << 8)) : bt[srand32() % 12u];
    c->sel = pick_row();
    c->cu = pick_row();
    c->prev = (srand32() % 3u != 0) ? pv[srand32() & 7u] : (u16)srand32();
    c->cnt = (srand32() % 5u != 0) ? cn[srand32() % 6u] : srand32();
    c->f170 = (u8)pick_row();
    c->f172 = pick8();
    c->f44f = pick8();
    if (srand32() & 1u) {
        c->f170 = (u8)c->prev;
    }
    /* Rows the C uses as indexes into the 14-row tables stay 0..13 (a row outside is UB in C): state 0 checks the f170
     * row; the 0x2000 key of an active record clears the prev row and checks the cursor row (states 0 and 2 take the
     * cursor from sel, which is capped only from above). State 3 compares and copies without indexing: it keeps the
     * signed extremes. Folded with % so the rest of the stream is unchanged. */
    if (c->state == 0) {
        c->f170 %= NROW;
    }
    if (c->state <= 2 && c->active == 1 && (c->btn & 0x2000u)) {
        c->prev %= NROW;
        if (c->state == 1) {
            c->cu = (s8)((u8)c->cu % NROW);
        } else if (c->sel < 0) {
            c->sel = (s8)((u8)c->sel % NROW);
        }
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
    for (i = 0; i < NROW; i++) {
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
    s8 st = (s8)c->state;
    int body = st >= 0 && st <= 2;
    int hit = body && c->active == 1;
    int open = (c->a58x & 0x400000u) != 0 && c->g824 == 0;
    int differs = (s16)c->prev != (s8)c->f170;
    u16 b = (u16)c->btn;
    int up_rep = !(b & 0x2000u) && !(b & 0x10u) && (c->btn & 0x100010u) == 0x100000u;
    int dn_rep = !(b & 0x2000u) && !(b & 0x10u) && !up_rep && !(b & 0x40u) && (c->btn & 0x400040u) == 0x400000u;

    if (body) {
        g_seen[st]++;
    }
    if (st == 3) {
        g_seen[differs ? 3 : 4]++;
    }
    if (!body && st != 3) {
        g_seen[5]++;
    }
    if (hit && !(b & 0x2000u) && (b & 0x10u)) {
        g_seen[6]++;
    }
    if (hit && !(b & 0x2000u) && !(b & 0x10u) && !up_rep && (b & 0x40u)) {
        g_seen[7]++;
    }
    if (hit && (b & 0x2000u)) {
        g_seen[8]++;
    }
    if (body && open && c->curoff < BUFEND - BUFSTART) {
        g_seen[9]++;
    }
    if (hit && up_rep && c->cnt >= 16u) {
        g_seen[10]++;
    }
    if (hit && up_rep && c->cnt < 16u) {
        g_seen[11]++;
    }
    if (hit && dn_rep && c->cnt >= 16u) {
        g_seen[12]++;
    }
    if (hit && dn_rep && c->cnt < 16u) {
        g_seen[13]++;
    }
    if (st == 3 && differs && (s8)(u8)c->prev != 0) {
        g_seen[14]++;
    }
    if ((st == 0 || st == 2) && c->sel >= 14) {
        g_seen[15]++;
    }
}

void functest_Mode_menu_step(void)
{
    static const char *const what = "Mode_menu_step";
    static const u32 ctl[] = {BUFSTART, BUFSTART + 4u, 0x9893Cu, TM(0), TM(13), REC + 0xDu, SUB + 6u, CNT, F44F};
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
            fprintf(stderr, "Mode_menu_step: model differs from literal row '%s'\n", rows[i].name);
        }
        if (!row_ok(&rows[i], 0)) {
            fx_fail++;
            fprintf(stderr, "Mode_menu_step: C differs from literal row '%s'\n", rows[i].name);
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
        if (getenv("FT_COUNTS") != NULL) {
            fprintf(stderr, "Mode_menu_step flaw %u: rows %u, first seeded rejection at case %u of 3000\n", w, rej_row, i);
        }
        if (rej_row == 0 || rej_seed == 0) {
            fprintf(stderr, "Mode_menu_step: flawed model %u not rejected (rows %u, seeded %u)\n", w, rej_row, rej_seed);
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
        fprintf(stderr, "Mode_menu_step counts:");
        for (i = 0; i < 16; i++) {
            fprintf(stderr, " %u", g_seen[i]);
        }
        fprintf(stderr, "\n");
    }
    for (i = 0; i < 16; i++) {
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
