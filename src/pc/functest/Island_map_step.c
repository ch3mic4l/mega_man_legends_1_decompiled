/* DATA-OK: test fixtures, not game data. The hex literals are RAM offsets, sound and CD ids, pad masks and the expected values derived by hand from the asm. */
/* Equivalence test of `Island_map_reset` and `Island_map_step` (both MATCHING since m7-swfix23; src/main/island_map_debug.c): the SELECT menu's reset and step machine (main state 8, include/islandmap.h). The expectation
 * comes from the original asm (Island_map_reset.s, Island_map_step.s of the matching build's split), read instruction by instruction:
 *
 *   - Island_map_reset (64 B): lb D_800C1B62 (the game byte b52); a word 0 to Island_map_work; a word 0 to D_800987F4; then a byte to D_800987F4: 0 when the byte is below 9 (slti, signed), else 1.
 *     So the eight bytes Island_map_work..F7 are 0 except byte +4, the mode. Nothing is called.
 *   - Island_map_step (508 B): lb the step Island_map_work and lhu the pad Pad_state_port1_edge, both at entry. Step 1 -> the step-1 arm; a step below 2 that is not 0 (negative) -> returns 0; step 2 -> the step-2 arm;
 *     every other step (3 .. 0x7F) returns 0. Nothing is stored for those.
 *       step 0: Island_map_marker_draw(); Island_map_draw(); then pad & 0x1009 (the pad of the ENTRY): Sound_queue_command(0x83, 1, 0), returns 1 (the step stays). Else with a = (pad & 0x4828) == 0 and
 *       b = (pad & 0x480) == 0: a == b returns 0 at once (no sound, no store); b set (a clear): the cursor D_800987F5 (lbu) + 1 stored; the mode D_800987F4 (lb) above 0: the sign-extended
 *       cursor 3 or more clears it, else (mode 0 or below) 2 or more; b clear (a set): the cursor - 1 stored, and when it is negative (as a signed byte) it becomes 2 when the mode (lb) is above
 *       0, else 1. Both then Sound_queue_command(0x82, 1, 0) and the step byte (lbu, read AFTER the calls) + 1, returns 0.
 *       step 1: the mode (lb) zero: Cd_enqueue_6 of the halfword (lh) Island_map_page_files_mode0[(s8)cursor], else of Island_map_page_files[(s8)cursor]; then the step (read after) + 1; returns 0.
 *       step 2: Cd_is_busy() zero: the step byte := 0; returns 0 either way (the delay slot of the branch clears v0 after the test).
 *
 * The callees are recording doubles (wraps.h, the generic hook): each call logs its kind and arguments and the menu bytes and the pad as they are AT the call, then WRITES (cases with `pert`): two
 * pseudo-random bytes into the menu bytes and the pad halfword, so that an early read of the step, the cursor, the mode or the pad is seen (the model replays the same writes). The compare is
 * the whole of ps1ram and the scratchpad after the run (an image that the model leaves, stray bytes anywhere differ), with controls that the compare rejects a changed byte inside and outside the windows.
 *
 * What the callees read: Island_map_marker_draw and Island_map_draw draw into the scratchpad's primitive list and read Game_work (b50, b51); Sound_queue_command queues a sound; Cd_enqueue_6 / Cd_is_busy the CD queue:
 * state this caller never writes. The windows are the menu bytes (and the guards around them), the pad, the game byte, the two tables; every other byte is checked by the final compare.
 *
 * Expectations: (1) the literal rows, written down by hand from the list above: the bytes changed, the events (kind and arguments), the answer; (2) `model_*()`, the asm above over ps1ram with the
 * same doubles: model == the literal rows, C == model on the whole of ps1ram and the scratchpad, the event list (with the bytes at each call) and the answer; the model-only controls (`g_wrong`
 * 1..N, each rejected by a literal row and by a seeded case); (3) seeded random cases with the paths counted. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "memmap.h"
#include "runtime.h"
#include "islandmap.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* the rows list the fields they set (the others are zero) */
#pragma GCC diagnostic ignored "-Wmissing-field-initializers"

_Static_assert(FT_SAME_TYPE(Island_map_reset, void (void)), "Island_map_reset takes nothing and returns nothing");
_Static_assert(FT_SAME_TYPE(Island_map_step, s32 (void)), "Island_map_step takes nothing and returns int");
_Static_assert(FT_SAME_TYPE(Island_map_marker_draw, void (void)), "Island_map_marker_draw (include/islandmap.h)");
_Static_assert(FT_SAME_TYPE(Island_map_draw, void (void)), "Island_map_draw (include/islandmap.h)");

#define MENU 0x000987F0u /* Island_map_work: +0 the step, +4 the mode, +5 the cursor */
#define PADA 0x000C0C2Au /* Pad_state_port1_edge */
#define STG 0x000C1B62u  /* D_800C1B62: the game byte b52 */
#define T28 0x0008DB28u  /* Island_map_page_files_mode0: the halfwords of the mode-0 list */
#define T2C 0x0008DB2Cu  /* Island_map_page_files: the mode-1 list (the tables overlap: the cursor is signed) */

#define SNAPSZ 10 /* the menu bytes and the pad halfword at a call */
#define MAXEV 8

typedef struct {
    int kind;
    long long a, b, c;
    u8 snap[SNAPSZ];
} Ev;
typedef struct {
    Ev e[MAXEV];
    unsigned n;
} Log;

typedef struct {
    u8 menu[8];
    u16 pad;
    s8 stage;
    s32 busy;
    u32 seed;
    int pert; /* the pseudo-random writes after each call */
    int tplant; /* a halfword planted at T28 + 2 * tplant (when tval_on), on top of the background */
    u16 tval;
    int tval_on;
    int sw_after; /* a scripted byte write after the call with this index (from 0), when sw_on: ps1ram[sw_off] := sw_val */
    u32 sw_off;
    u8 sw_val;
    int sw_on;
} Case;

static int g_wrong;
static unsigned fx_fail;
static Log lg[2];
static Log *cur;
static const Case *cs;
static u32 rng;
static unsigned g_seen[16];
static unsigned g_checks;

#define W(n) (g_wrong == (n))
#define RK(c) do { g_checks++; if (!(c)) { fx_fail++; if (!g_wrong) { fprintf(stderr, "Island_map_step (%s): check failed: %s (line %d)\n", what, #c, __LINE__); } } } while (0)

static u8 rd8(u32 off) {
    return ps1ram[off];
}
static void wr8(u32 off, u32 v) {
    ps1ram[off] = (u8)v;
}
static u16 rd16(u32 off) {
    u16 v;
    memcpy(&v, ps1ram + off, 2);
    return v;
}
static void wr16(u32 off, u32 v) {
    u16 x = (u16)v;
    memcpy(ps1ram + off, &x, 2);
}
static u32 nextr(void) {
    rng = rng * 1664525u + 1013904223u;
    return rng >> 8;
}

/* the doubles: the same function logs for the C (through the generic hook) and for the model (called directly) */
static long long ev_record(int kind, long long a, long long b, long long c) {
    if (cur->n < MAXEV) {
        Ev *e = &cur->e[cur->n];

        e->kind = kind;
        e->a = a;
        e->b = b;
        e->c = c;
        memcpy(e->snap, ps1ram + MENU, 8);
        memcpy(e->snap + 8, ps1ram + PADA, 2);
    }
    cur->n++;
    if (cs->sw_on && (int)cur->n - 1 == cs->sw_after) {
        wr8(cs->sw_off, cs->sw_val);
    }
    if (cs->pert) {
        unsigned k;

        for (k = 0; k < 2; k++) {
            u32 r = nextr();
            u32 t = (r >> 8) % 10u;
            u8 v = (u8)r;

            if (t < 8) {
                wr8(MENU + t, v);
            } else {
                wr8(PADA + (t - 8), v);
            }
        }
    }
    return kind == FTG_CDBUSY ? cs->busy : 0;
}
static long long gen(int kind, long long a, long long b, long long c) {
    return ev_record(kind, a, b, c);
}

/* the asm of Island_map_reset */
static void model_259C(void) {
    s32 stage = (s8)rd8(STG);

    if (W(21)) {
        stage = rd8(STG); /* unsigned byte */
    }
    if (W(22)) {
        wr8(MENU, 0); /* byte stores only: the spare bytes stay */
        wr8(MENU + 4, 0);
    } else {
        /* 24..27: the first word (PS1_SET_BYTE_QUAD over step, spare1, spare2, spare3) as a partial store: byte 0..3 left as it was */
        u32 left = g_wrong >= 24 && g_wrong <= 27 ? (u32)g_wrong - 24u : 0u;
        u8 was = rd8(MENU + left);

        memset(ps1ram + MENU, 0, 8);
        if (g_wrong >= 24 && g_wrong <= 27) {
            wr8(MENU + left, was);
        }
    }
    wr8(MENU + 4, (W(23) ? stage <= 9 : stage < 9) ? 0 : 1);
}

/* the asm of Island_map_step, label by label */
static s32 model_25DC(void) {
    s32 step = (s8)rd8(MENU);
    u32 pad = rd16(PADA);
    s32 a, b;
    u32 v;
    s32 mode;

    if (step == 1) {
        goto step1;
    }
    if (step < 2) {
        if (step == 0) {
            goto step0;
        }
        return W(10) ? 1 : 0;
    }
    if (step == 2 || (W(11) && step >= 2)) {
        goto step2;
    }
    return 0;
step0:
    ev_record(FTG_62880, 0, 0, 0);
    ev_record(FTG_627D8, 0, 0, 0);
    if (W(1)) {
        pad = rd16(PADA); /* the pad re-read after the calls */
    }
    if (pad & (W(2) ? 0x1008u : 0x1009u)) {
        ev_record(FTG_A008, W(4) ? 0x82 : 0x83, 1, 0);
        return W(3) ? 0 : 1;
    }
    a = (pad & (W(17) ? 0x4808u : 0x4828u)) == 0;
    b = (pad & (W(18) ? 0x400u : 0x480u)) == 0;
    if (a == b) {
        if (W(14)) {
            goto advance;
        }
        return 0;
    }
    if (b) { /* the cursor up the list */
        s32 cmp, lim;

        v = (rd8(MENU + 5) + 1) & 0xFF;
        mode = (s8)rd8(MENU + 4);
        wr8(MENU + 5, v);
        cmp = W(16) ? (s32)v : (s32)(s8)v;
        lim = mode > 0 ? (W(5) ? 2 : 3) : 2;
        if (cmp < lim) {
            goto sound;
        }
        wr8(MENU + 5, 0);
        goto sound;
    }
    v = rd8(MENU + 5); /* the cursor down the list */
    v = (v - 1) & 0xFF;
    wr8(MENU + 5, v);
    if (W(15) || (s8)v >= 0) {
        goto sound;
    }
    mode = (s8)rd8(MENU + 4);
    wr8(MENU + 5, (W(6) ? mode <= 0 : mode > 0) ? 2 : 1);
sound:
    ev_record(FTG_A008, W(19) ? 0x83 : 0x82, 1, 0);
advance:
    wr8(MENU, W(13) ? (u32)(step + 1) : (u32)(rd8(MENU) + 1)); /* lbu .. sb, after the calls */
    return 0;
step1:
    mode = (s8)rd8(MENU + 4);
    {
        s32 cur8 = W(9) ? (s32)rd8(MENU + 5) : (s32)(s8)rd8(MENU + 5);
        s32 arg;

        if (W(7) ? mode != 0 : mode == 0) {
            arg = W(8) ? (s32)(u16)rd16((u32)((s32)T28 + 2 * cur8)) : (s32)(s16)rd16((u32)((s32)T28 + 2 * cur8));
        } else {
            arg = W(8) ? (s32)(u16)rd16((u32)((s32)T2C + 2 * cur8)) : (s32)(s16)rd16((u32)((s32)T2C + 2 * cur8));
        }
        ev_record(FTG_ENQ6, arg, 0, 0);
    }
    goto advance;
step2:
    {
        s32 busy = (s32)ev_record(FTG_CDBUSY, 0, 0, 0);

        if (W(20) ? (s16)busy == 0 : busy == 0) {
            wr8(MENU, 0);
            return W(12) ? 1 : 0;
        }
    }
    return 0;
}

/* the background of the tables: a halfword per address that tells it apart from its neighbours */
static u16 tbg(u32 addr) {
    return (u16)(addr * 0x2F5u + 0x1357u);
}

static u8 ram_save[PS1_RAM_SIZE];
static u8 sp_save[PS1_SCRATCH_SIZE];
static u8 ram_base[PS1_RAM_SIZE]; /* the image the cases are set up on */
static u8 ram_model[PS1_RAM_SIZE];

static void setup(const Case *c) {
    u32 a;

    memcpy(ps1ram, ram_base, PS1_RAM_SIZE);
    memset(g_scratch, 0xC3, PS1_SCRATCH_SIZE);
    for (a = T28 - 0x100u; a < T2C + 0x100u + 2u; a += 2) {
        wr16(a, tbg(a));
    }
    if (c->tval_on) {
        wr16(T28 + 2u * (u32)c->tplant, c->tval);
    }
    memcpy(ps1ram + MENU, c->menu, 8);
    wr8(MENU - 1, 0x5A);  /* guards */
    wr8(MENU + 8, 0xA5);
    wr8(MENU - 4, 0x3C);
    wr8(MENU + 11, 0xC3);
    wr16(PADA, c->pad);
    wr8(PADA - 1, 0x77);
    wr8(PADA + 2, 0x88);
    wr8(STG, (u8)c->stage);
    wr8(STG - 1, 0x66);
    wr8(STG + 1, 0x99);
}

typedef struct {
    s32 ret;
    Log log;
} Out;

/* one run of the C (is_model == 0) or the model on a fresh setup: the answer and the log */
static void run_one(const Case *c, int which, int is_model, Out *out) {
    setup(c);
    cs = c;
    rng = c->seed;
    cur = &lg[which];
    cur->n = 0;
    if (is_model) {
        out->ret = which == 0 ? (model_259C(), 0) : model_25DC();
    } else {
        ft_gen_hook = gen;
        out->ret = which == 0 ? (Island_map_reset(), 0) : Island_map_step();
        ft_gen_hook = NULL;
    }
    out->log = *cur;
}

static int same_log(const Log *x, const Log *y) {
    unsigned i;

    if (x->n != y->n || x->n > MAXEV) {
        return 0;
    }
    for (i = 0; i < x->n; i++) {
        if (x->e[i].kind != y->e[i].kind || x->e[i].a != y->e[i].a || x->e[i].b != y->e[i].b || x->e[i].c != y->e[i].c || memcmp(x->e[i].snap, y->e[i].snap, SNAPSZ) != 0) {
            return 0;
        }
    }
    return 1;
}

/* the first differing byte of ps1ram and the scratchpad against the model's image: 0 none, else offset + 1 (the scratchpad after the RAM) */
static u32 image_diff(const u8 *ram, const u8 *sp, const u8 *ram2, const u8 *sp2) {
    u32 i;

    if (memcmp(ram, ram2, PS1_RAM_SIZE) != 0) {
        for (i = 0; i < PS1_RAM_SIZE; i++) {
            if (ram[i] != ram2[i]) {
                return i + 1;
            }
        }
    }
    for (i = 0; i < PS1_SCRATCH_SIZE; i++) {
        if (sp[i] != sp2[i]) {
            return PS1_RAM_SIZE + i + 1;
        }
    }
    return 0;
}

static u8 sp_model[PS1_SCRATCH_SIZE];

/* the C against the model on one case, whole images: returns nonzero when they differ (answer, log, any byte) */
static int differ(const Case *c, int which, const char *what) {
    Out m, k;
    u32 d;

    run_one(c, which, 1, &m);
    memcpy(ram_model, ps1ram, PS1_RAM_SIZE);
    memcpy(sp_model, g_scratch, PS1_SCRATCH_SIZE);
    run_one(c, which, 0, &k);
    d = image_diff(ps1ram, g_scratch, ram_model, sp_model);
    if (d != 0 && !g_wrong) {
        fprintf(stderr, "Island_map_step (%s): the image differs at %s 0x%X\n", what, d > PS1_RAM_SIZE ? "scratchpad" : "ps1ram", d > PS1_RAM_SIZE ? d - 1 - PS1_RAM_SIZE : d - 1);
    }
    return d != 0 || m.ret != k.ret || !same_log(&m.log, &k.log);
}

/* ---------- the literal rows ---------- */
typedef struct {
    int kind;
    long long a, b, c;
} Want;
typedef struct {
    const char *name;
    int fn;    /* 0 Island_map_reset, 1 Island_map_step */
    Case in;
    s32 ret;
    u8 menu[8]; /* the eight bytes after */
    u8 nev;
    Want ev[4];
} Row;

#define NOEV 0, { { 0, 0, 0, 0 } }
#define DRAW { FTG_62880, 0, 0, 0 }, { FTG_627D8, 0, 0, 0 }
#define SND82 { FTG_A008, 0x82, 1, 0 }
#define SND83 { FTG_A008, 0x83, 1, 0 }
/* a step-0 row: menu {step 0, 0, 0, 0, mode, cursor, 0, 0}, pad, answer, menu after, events */
#define S0(NAME, MODE, CUR, PAD, RET, STEPAFTER, CURAFTER, NEV, ...) \
    { NAME, 1, { { 0, 0, 0, 0, MODE, CUR, 0, 0 }, PAD, 0, 0, 1, 0, 0, 0, 0 }, RET, { STEPAFTER, 0, 0, 0, MODE, CURAFTER, 0, 0 }, NEV, { __VA_ARGS__ } }

static const Row rows[] = {
    /* Island_map_reset: the byte b52 against 9, signed; all eight bytes cleared first (the menu starts full of 0x55 + the guards) */
    {"259C stage 0", 0, { { 1, 0x55, 0x55, 0x55, 0x55, 0x55, 0x55, 0x55 }, 0, 0, 0, 1, 0, 0, 0, 0 }, 0, { 0, 0, 0, 0, 0, 0, 0, 0 }, NOEV},
    {"259C stage 8", 0, { { 1, 0x55, 0x55, 0x55, 0x55, 0x55, 0x55, 0x55 }, 0, 8, 0, 1, 0, 0, 0, 0 }, 0, { 0, 0, 0, 0, 0, 0, 0, 0 }, NOEV},
    {"259C stage 9", 0, { { 1, 0x55, 0x55, 0x55, 0x55, 0x55, 0x55, 0x55 }, 0, 9, 0, 1, 0, 0, 0, 0 }, 0, { 0, 0, 0, 0, 1, 0, 0, 0 }, NOEV},
    {"259C stage 10", 0, { { 1, 0x55, 0x55, 0x55, 0x55, 0x55, 0x55, 0x55 }, 0, 10, 0, 1, 0, 0, 0, 0 }, 0, { 0, 0, 0, 0, 1, 0, 0, 0 }, NOEV},
    {"259C stage 127", 0, { { 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF }, 0, 127, 0, 1, 0, 0, 0, 0 }, 0, { 0, 0, 0, 0, 1, 0, 0, 0 }, NOEV},
    {"259C stage -1", 0, { { 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF }, 0, -1, 0, 1, 0, 0, 0, 0 }, 0, { 0, 0, 0, 0, 0, 0, 0, 0 }, NOEV},
    {"259C stage -128", 0, { { 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF }, 0, -128, 0, 1, 0, 0, 0, 0 }, 0, { 0, 0, 0, 0, 0, 0, 0, 0 }, NOEV},
    /* step 0, the buttons that leave: 0x1 0x8 0x1000 (0x1009 = bits 0x1000, 0x8, 0x1), the step stays 0 */
    S0("press 0x8", 1, 1, 0x0008, 1, 0, 1, 3, DRAW, SND83),
    S0("press 0x1", 0, 0, 0x0001, 1, 0, 0, 3, DRAW, SND83),
    S0("press 0x1000", 1, 2, 0x1000, 1, 0, 2, 3, DRAW, SND83),
    S0("press 0xFFFF", 1, 2, 0xFFFF, 1, 0, 2, 3, DRAW, SND83),
    S0("press 0x4008 (0x8 wins)", 1, 1, 0x4008, 1, 0, 1, 3, DRAW, SND83),
    S0("press 0x0481 (0x1 wins)", 1, 1, 0x0481, 1, 0, 1, 3, DRAW, SND83),
    /* no move: none of the groups, or both */
    S0("pad 0", 1, 1, 0x0000, 0, 0, 1, 2, DRAW),
    S0("pad 0x0100", 1, 1, 0x0100, 0, 0, 1, 2, DRAW),
    S0("pad 0x4480 both groups", 1, 1, 0x4480, 0, 0, 1, 2, DRAW),
    S0("pad 0x0420 both groups", 0, 0, 0x0420, 0, 0, 0, 2, DRAW),
    S0("pad 0x8000", 1, 1, 0x8000, 0, 0, 1, 2, DRAW),
    /* the cursor up (0x4000, 0x800, 0x20): +1, wraps to 0 at 3 (mode above 0) or 2 */
    S0("up 0x4000 mode1 0", 1, 0, 0x4000, 0, 1, 1, 3, DRAW, SND82),
    S0("up 0x0800 mode1 1", 1, 1, 0x0800, 0, 1, 2, 3, DRAW, SND82),
    S0("up 0x0020 mode1 2", 1, 2, 0x0020, 0, 1, 0, 3, DRAW, SND82),
    S0("up 0x4000 mode0 0", 0, 0, 0x4000, 0, 1, 1, 3, DRAW, SND82),
    S0("up 0x4000 mode0 1", 0, 1, 0x4000, 0, 1, 0, 3, DRAW, SND82),
    S0("up mode0 cursor 2 (>= 2)", 0, 2, 0x0800, 0, 1, 0, 3, DRAW, SND82),
    S0("up mode 2 (above 0) cursor 2", 2, 2, 0x0020, 0, 1, 0, 3, DRAW, SND82),
    S0("up mode -1 cursor 1", (u8)-1, 1, 0x0020, 0, 1, 0, 3, DRAW, SND82),
    S0("up mode 0x80 cursor 0", 0x80, 0, 0x0020, 0, 1, 1, 3, DRAW, SND82),
    S0("up mode1 cursor -1", 1, 0xFF, 0x4000, 0, 1, 0, 3, DRAW, SND82),
    S0("up mode1 cursor 0x7F (-> -128 stays)", 1, 0x7F, 0x4000, 0, 1, 0x80, 3, DRAW, SND82),
    S0("up mode0 cursor 0x7F (-> -128 stays)", 0, 0x7F, 0x4000, 0, 1, 0x80, 3, DRAW, SND82),
    S0("up mode1 cursor 0x80 (-> -127)", 1, 0x80, 0x4000, 0, 1, 0x81, 3, DRAW, SND82),
    S0("up mode1 cursor 3 (-> 4 wraps)", 1, 3, 0x4000, 0, 1, 0, 3, DRAW, SND82),
    /* the cursor down (0x80, 0x400): -1, when negative it becomes 2 (mode above 0) or 1 */
    S0("down 0x0080 mode1 2", 1, 2, 0x0080, 0, 1, 1, 3, DRAW, SND82),
    S0("down 0x0400 mode1 1", 1, 1, 0x0400, 0, 1, 0, 3, DRAW, SND82),
    S0("down 0x0080 mode1 0 (wraps to 2)", 1, 0, 0x0080, 0, 1, 2, 3, DRAW, SND82),
    S0("down 0x0400 mode0 0 (wraps to 1)", 0, 0, 0x0400, 0, 1, 1, 3, DRAW, SND82),
    S0("down mode 0x80 cursor 0 (mode <= 0: 1)", 0x80, 0, 0x0080, 0, 1, 1, 3, DRAW, SND82),
    S0("down mode 2 cursor 0 (mode > 0: 2)", 2, 0, 0x0400, 0, 1, 2, 3, DRAW, SND82),
    S0("down mode1 cursor 0x80 (-> 0x7F kept)", 1, 0x80, 0x0080, 0, 1, 0x7F, 3, DRAW, SND82),
    S0("down mode0 cursor 0x80 (-> 0x7F kept)", 0, 0x80, 0x0400, 0, 1, 0x7F, 3, DRAW, SND82),
    S0("down mode1 cursor 0xFF (-> -2 wraps to 2)", 1, 0xFF, 0x0400, 0, 1, 2, 3, DRAW, SND82),
    S0("down mode1 cursor 0x81 (-> -128 wraps to 2)", 1, 0x81, 0x0400, 0, 1, 2, 3, DRAW, SND82),
    S0("down mode1 cursor 0x7F", 1, 0x7F, 0x0400, 0, 1, 0x7E, 3, DRAW, SND82),
    /* the step byte: +1 after the calls (a step of 0 only here: one of the rows moves it on to 1) */
    /* a step that does nothing: negative, 3 and above */
    {"step 0x80", 1, { { 0x80, 1, 2, 3, 1, 2, 5, 6 }, 0x4000, 0, 0, 1, 0, 0, 0, 0 }, 0, { 0x80, 1, 2, 3, 1, 2, 5, 6 }, NOEV},
    {"step 0xFF", 1, { { 0xFF, 1, 2, 3, 1, 2, 5, 6 }, 0x0008, 0, 0, 1, 0, 0, 0, 0 }, 0, { 0xFF, 1, 2, 3, 1, 2, 5, 6 }, NOEV},
    {"step 3", 1, { { 3, 1, 2, 3, 1, 2, 5, 6 }, 0x0008, 0, 0, 1, 0, 0, 0, 0 }, 0, { 3, 1, 2, 3, 1, 2, 5, 6 }, NOEV},
    {"step 0x7F", 1, { { 0x7F, 1, 2, 3, 1, 2, 5, 6 }, 0x4000, 0, 0, 1, 0, 0, 0, 0 }, 0, { 0x7F, 1, 2, 3, 1, 2, 5, 6 }, NOEV},
    /* step 1: Cd_enqueue_6 of the halfword at the mode's table, indexed by the signed cursor; the planted halfword sits at T28 + 2 * tplant */
    {"step1 mode0 cursor0 -> T28[0]", 1, { { 1, 0, 0, 0, 0, 0, 0, 0 }, 0x4000, 0, 0, 1, 0, 0, 0x0021, 1 }, 0, { 2, 0, 0, 0, 0, 0, 0, 0 }, 1, { { FTG_ENQ6, 0x21, 0, 0 } }},
    {"step1 mode0 cursor1 -> T28[1] (negative halfword)", 1, { { 1, 0, 0, 0, 0, 1, 0, 0 }, 0, 0, 0, 1, 0, 1, 0xFFFE, 1 }, 0, { 2, 0, 0, 0, 0, 1, 0, 0 }, 1, { { FTG_ENQ6, -2, 0, 0 } }},
    {"step1 mode1 cursor2 -> T2C[2] = T28[4]", 1, { { 1, 0, 0, 0, 1, 2, 0, 0 }, 0, 0, 0, 1, 0, 4, 0x7FFE, 1 }, 0, { 2, 0, 0, 0, 1, 2, 0, 0 }, 1, { { FTG_ENQ6, 0x7FFE, 0, 0 } }},
    {"step1 mode1 cursor0 -> T2C[0] = T28[2]", 1, { { 1, 0, 0, 0, 1, 0, 0, 0 }, 0, 0, 0, 1, 0, 2, 0x8001, 1 }, 0, { 2, 0, 0, 0, 1, 0, 0, 0 }, 1, { { FTG_ENQ6, -0x7FFF, 0, 0 } }},
    {"step1 mode0 cursor -1 -> T28[-1]", 1, { { 1, 0, 0, 0, 0, 0xFF, 0, 0 }, 0, 0, 0, 1, 0, -1, 0x1234, 1 }, 0, { 2, 0, 0, 0, 0, 0xFF, 0, 0 }, 1, { { FTG_ENQ6, 0x1234, 0, 0 } }},
    {"step1 mode0 cursor -128 -> T28[-128]", 1, { { 1, 0, 0, 0, 0, 0x80, 0, 0 }, 0, 0, 0, 1, 0, -128, 0x2345, 1 }, 0, { 2, 0, 0, 0, 0, 0x80, 0, 0 }, 1, { { FTG_ENQ6, 0x2345, 0, 0 } }},
    {"step1 mode1 cursor 127 -> T2C[127] = T28[129]", 1, { { 1, 0, 0, 0, 1, 0x7F, 0, 0 }, 0, 0, 0, 1, 0, 129, 0x3456, 1 }, 0, { 2, 0, 0, 0, 1, 0x7F, 0, 0 }, 1, { { FTG_ENQ6, 0x3456, 0, 0 } }},
    {"step1 mode 0x80 (nonzero) cursor 1 -> T2C[1] = T28[3]", 1, { { 1, 0, 0, 0, 0x80, 1, 0, 0 }, 0, 0, 0, 1, 0, 3, 0x4567, 1 }, 0, { 2, 0, 0, 0, 0x80, 1, 0, 0 }, 1, { { FTG_ENQ6, 0x4567, 0, 0 } }},
    /* reads that must come after the calls (or before): a scripted write after call n */
    {"pad is the entry's (write 0x08 into the pad after the draws)", 1, { { 0, 0, 0, 0, 1, 2, 0, 0 }, 0x0080, 0, 0, 1, 0, 0, 0, 0, 1, PADA, 0x08, 1 }, 0, { 1, 0, 0, 0, 1, 1, 0, 0 }, 3, { DRAW, SND82 }},
    {"cursor is read after the draws (write 1 after the first)", 1, { { 0, 0, 0, 0, 1, 0, 0, 0 }, 0x4000, 0, 0, 1, 0, 0, 0, 0, 0, MENU + 5, 1, 1 }, 0, { 1, 0, 0, 0, 1, 2, 0, 0 }, 3, { DRAW, SND82 }},
    {"mode is read after the draws (write 1 after the second)", 1, { { 0, 0, 0, 0, 0, 1, 0, 0 }, 0x0020, 0, 0, 1, 0, 0, 0, 0, 1, MENU + 4, 1, 1 }, 0, { 1, 0, 0, 0, 1, 2, 0, 0 }, 3, { DRAW, SND82 }},
    {"step is read after the sound (write 5 after the first draw)", 1, { { 0, 0, 0, 0, 1, 1, 0, 0 }, 0x4000, 0, 0, 1, 0, 0, 0, 0, 0, MENU, 5, 1 }, 0, { 6, 0, 0, 0, 1, 2, 0, 0 }, 3, { DRAW, SND82 }},
    {"step is read after Cd_enqueue_6 (write 7 after it)", 1, { { 1, 0, 0, 0, 0, 0, 0, 0 }, 0, 0, 0, 1, 0, 0, 0x0021, 1, 0, MENU, 7, 1 }, 0, { 8, 0, 0, 0, 0, 0, 0, 0 }, 1, { { FTG_ENQ6, 0x21, 0, 0 } }},
    {"press leaves the step as the draws left it (write 4)", 1, { { 0, 0, 0, 0, 1, 1, 0, 0 }, 0x0008, 0, 0, 1, 0, 0, 0, 0, 1, MENU, 4, 1 }, 1, { 4, 0, 0, 0, 1, 1, 0, 0 }, 3, { DRAW, SND83 }},
    /* step 2: the CD busy (any nonzero 32-bit answer) leaves the step; idle clears it */
    {"step2 busy 1", 1, { { 2, 1, 2, 3, 1, 2, 5, 6 }, 0, 0, 1, 0, 0, 0, 0, 0 }, 0, { 2, 1, 2, 3, 1, 2, 5, 6 }, 1, { { FTG_CDBUSY, 0, 0, 0 } }},
    {"step2 busy -1", 1, { { 2, 1, 2, 3, 1, 2, 5, 6 }, 0, 0, -1, 0, 0, 0, 0, 0 }, 0, { 2, 1, 2, 3, 1, 2, 5, 6 }, 1, { { FTG_CDBUSY, 0, 0, 0 } }},
    {"step2 busy 0x10000", 1, { { 2, 1, 2, 3, 1, 2, 5, 6 }, 0, 0, 0x10000, 0, 0, 0, 0, 0 }, 0, { 2, 1, 2, 3, 1, 2, 5, 6 }, 1, { { FTG_CDBUSY, 0, 0, 0 } }},
    {"step2 busy 0x100", 1, { { 2, 1, 2, 3, 1, 2, 5, 6 }, 0, 0, 0x100, 0, 0, 0, 0, 0 }, 0, { 2, 1, 2, 3, 1, 2, 5, 6 }, 1, { { FTG_CDBUSY, 0, 0, 0 } }},
    {"step2 idle", 1, { { 2, 1, 2, 3, 1, 2, 5, 6 }, 0, 0, 0, 1, 0, 0, 0, 0 }, 0, { 0, 1, 2, 3, 1, 2, 5, 6 }, 1, { { FTG_CDBUSY, 0, 0, 0 } }},
};
#define NROWS ((unsigned)(sizeof(rows) / sizeof(rows[0])))

/* a row against the C (is_model 0) or the model: the answer, the eight bytes, the events (kind and arguments), every other byte of every window unchanged, no write outside */
static int row_ok(const Row *r, int is_model) {
    Out o;
    unsigned i;
    u32 a;
    int ok = 1;
    static u8 img[PS1_RAM_SIZE];

    setup(&r->in);
    memcpy(img, ps1ram, PS1_RAM_SIZE);
    run_one(&r->in, r->fn, is_model, &o);
    if (o.ret != r->ret) {
        ok = 0;
    }
    if (memcmp(ps1ram + MENU, r->menu, 8) != 0) {
        ok = 0;
    }
    if (o.log.n != r->nev || o.log.n > MAXEV) {
        return 0;
    }
    for (i = 0; i < r->nev; i++) {
        if (o.log.e[i].kind != r->ev[i].kind || o.log.e[i].a != r->ev[i].a || o.log.e[i].b != r->ev[i].b || o.log.e[i].c != r->ev[i].c) {
            ok = 0;
        }
    }
    /* every byte but the eight is as set up (the windows included) */
    for (a = 0; a < PS1_RAM_SIZE; a++) {
        if (a >= MENU && a < MENU + 8) {
            continue;
        }
        if (r->in.sw_on && a == r->in.sw_off) {
            continue; /* the scripted write's own byte (checked through the call log's snapshots and the model) */
        }
        if (ps1ram[a] != img[a]) {
            ok = 0;
            break;
        }
    }
    return ok;
}

/* ---------- the seeded cases ---------- */
static u32 sr;
static u32 srand32(void) {
    sr = sr * 1103515245u + 12345u;
    return sr >> 8;
}
static u8 pick8(void) {
    static const u8 sp[] = {0, 1, 2, 3, 0x7E, 0x7F, 0x80, 0x81, 0xFD, 0xFE, 0xFF};

    return srand32() % 3u ? sp[srand32() % (unsigned)sizeof(sp)] : (u8)srand32();
}
static u16 padpick(void) {
    static const u16 bits[] = {0x1, 0x8, 0x1000, 0x20, 0x800, 0x4000, 0x80, 0x400, 0x8000, 0x100, 0x2, 0x10, 0x40, 0x200, 0x2000};
    u16 p = 0;
    unsigned n = srand32() % 4u, i;

    for (i = 0; i < n; i++) {
        p |= bits[srand32() % (unsigned)(sizeof(bits) / sizeof(bits[0]))];
    }
    return srand32() % 12u ? p : (u16)srand32();
}

static void seeded(Case *c, unsigned i) {
    unsigned k;

    memset(c, 0, sizeof(*c));
    for (k = 0; k < 8; k++) {
        c->menu[k] = pick8();
    }
    if (srand32() % 5u) { /* the paths: step 0 .. 2 mostly */
        c->menu[0] = (u8)(srand32() % 4u);
    }
    if (srand32() % 2u) {
        c->menu[4] = (u8)(srand32() % 3u);
        c->menu[5] = (u8)(srand32() % 5u);
    }
    c->pad = padpick();
    c->stage = (s8)pick8();
    {
        static const s32 bz[] = {1, -1, 0x10000, 0x20000, 0x100, 0x8000, 0x7FFFFFFF, -0x7FFFFFFF - 1};

        c->busy = srand32() % 2u ? 0 : srand32() % 3u ? bz[srand32() % (unsigned)(sizeof(bz) / sizeof(bz[0]))] : (s32)srand32();
    }
    c->seed = srand32();
    c->pert = (int)(srand32() % 2u);
    (void)i;
}

static void count_path(const Case *c, int fn) {
    s32 step = (s8)c->menu[0];
    u16 pad = c->pad;

    if (fn == 0) {
        g_seen[(s8)c->stage < 9 ? 0 : 1]++;
        return;
    }
    if (step < 0 || step > 2) {
        g_seen[2]++;
    } else if (step == 1) {
        g_seen[(s8)c->menu[4] == 0 ? 3 : 4]++;
    } else if (step == 2) {
        g_seen[c->busy ? 5 : 6]++;
    } else if (pad & 0x1009) {
        g_seen[7]++;
    } else if (((pad & 0x4828) == 0) == ((pad & 0x480) == 0)) {
        g_seen[8]++;
    } else if ((pad & 0x480) == 0) {
        g_seen[(s8)c->menu[4] > 0 ? 9 : 10]++;
    } else {
        g_seen[(s8)c->menu[4] > 0 ? 11 : 12]++;
    }
}

void functest_Island_map_step(void) {
    static const char *const what = "Island_map_step";
    unsigned i, n, w;
    Case c;

    memcpy(ram_save, ps1ram, PS1_RAM_SIZE);
    memcpy(sp_save, g_scratch, PS1_SCRATCH_SIZE);
    memset(ps1ram, 0, PS1_RAM_SIZE);
    memcpy(ram_base, ps1ram, PS1_RAM_SIZE);

    /* the rows: the model and the C each equal the hand-written expectation */
    for (i = 0; i < NROWS; i++) {
        if (!row_ok(&rows[i], 1)) {
            fx_fail++;
            fprintf(stderr, "Island_map_step: model differs from literal row '%s'\n", rows[i].name);
        }
        if (!row_ok(&rows[i], 0)) {
            fx_fail++;
            fprintf(stderr, "Island_map_step: C differs from literal row '%s'\n", rows[i].name);
        }
        {
            Case rc = rows[i].in;

            RK(!differ(&rc, rows[i].fn, rows[i].name)); /* the C equals the model on the whole image */
        }
    }

    /* the image compare is itself checked: a changed byte inside and outside the windows is seen */
    {
        Out m;
        static const u32 offs[] = {MENU, MENU + 3, MENU + 8, MENU - 1, PADA, STG, T28, T28 - 0x100u, T2C + 0xFFu, 0x1000u, 0x7FFFFu, PS1_RAM_SIZE - 1u};
        const Case probe = {{2, 1, 2, 3, 1, 2, 5, 6}, 0, 0, 0, 1, 0, 0, 0, 0};

        run_one(&probe, 1, 1, &m);
        memcpy(ram_model, ps1ram, PS1_RAM_SIZE);
        memcpy(sp_model, g_scratch, PS1_SCRATCH_SIZE);
        for (i = 0; i < sizeof(offs) / sizeof(offs[0]); i++) {
            ram_model[offs[i]] ^= 0x10;
            RK(image_diff(ps1ram, g_scratch, ram_model, sp_model) == offs[i] + 1);
            ram_model[offs[i]] ^= 0x10;
        }
        sp_model[0x321] ^= 1;
        RK(image_diff(ps1ram, g_scratch, ram_model, sp_model) == PS1_RAM_SIZE + 0x321 + 1);
        sp_model[0x321] ^= 1;
        RK(image_diff(ps1ram, g_scratch, ram_model, sp_model) == 0);
    }

    /* the model-only controls: each flawed model must be rejected by a literal row (the ones about read order only by a row with a scripted write) and by a seeded case against the C */
    for (w = 1; w <= 27; w++) {
        unsigned rej_row = 0, rej_seed = 0;
        int fn = w >= 21 ? 0 : 1;

        g_wrong = (int)w;
        for (i = 0; i < NROWS; i++) {
            if (rows[i].fn == fn && !row_ok(&rows[i], 1)) {
                rej_row++;
            }
        }
        g_wrong = 0;
        sr = 0x1234567u + w;
        for (i = 0; i < 3000u && rej_seed == 0; i++) {
            Out fm, cm;
            u32 dd;

            seeded(&c, i);
            g_wrong = (int)w; /* the flawed model's run and image ... */
            run_one(&c, fn, 1, &fm);
            g_wrong = 0;
            memcpy(ram_model, ps1ram, PS1_RAM_SIZE);
            memcpy(sp_model, g_scratch, PS1_SCRATCH_SIZE);
            run_one(&c, fn, 0, &cm); /* ... against the C's */
            dd = image_diff(ps1ram, g_scratch, ram_model, sp_model);
            if (dd != 0 || fm.ret != cm.ret || !same_log(&fm.log, &cm.log)) {
                rej_seed++;
            }
        }
        if (rej_row == 0 || rej_seed == 0) {
            fprintf(stderr, "Island_map_step: flawed model %u not rejected (rows %u, seeded %u)\n", w, rej_row, rej_seed);
        }
        RK(rej_row > 0);
        RK(rej_seed > 0);
    }
    g_wrong = 0;

    /* the seeded sweep: C == model on the whole image, the paths counted */
    sr = 0xC0FFEEu;
    n = 6000;
    for (i = 0; i < n; i++) {
        int fn = (int)(srand32() % 5u == 0 ? 0 : 1);

        seeded(&c, i);
        count_path(&c, fn);
        RK(!differ(&c, fn, "seeded"));
    }
    /* every stage byte, both pads sets of the reset */
    for (i = 0; i < 256; i++) {
        seeded(&c, i);
        c.stage = (s8)i;
        RK(!differ(&c, 0, "stage sweep"));
    }
    if (getenv("FT_COUNTS") != NULL) {
        fprintf(stderr, "Island_map_step paths:");
        for (i = 0; i < 13; i++) {
            fprintf(stderr, " %u", g_seen[i]);
        }
        fprintf(stderr, "\n");
    }
    for (i = 0; i < 13; i++) {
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
