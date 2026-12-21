/* DATA-OK: test fixtures, not game data. The hex literals are RAM offsets, record offsets, state numbers and the expected positions derived by hand from the asm. */
/* Equivalence test of the FUNCTIONAL `Hud_step` (src/main/collide_moji_hud.c): the HUD's per-frame step over the six 0x24-byte records of Hud_work (include/hud.h). The expectation
 * comes from the original asm (Hud_step.s of the matching build's split), read instruction by instruction:
 *
 *   - Hud_weapon_charge_dispatch(record 1) first. Then the halfwords +0x1C and +0x1E of record 0 (lh, signed), each lowered by 1 when above 0 (read after the call).
 *   - lbu the scene byte D_800C4C48, lw the word Hud_slide_scene_byte (the old scene), the word Hud_drawn_gauges := 0. When the two differ: the state Hud_slide_step := 3 if the OLD scene is nonzero, else 0.
 *     Then Hud_slide_scene_byte := the scene byte (lbu again, zero-extended).
 *   - The state (lw, unsigned against 6; 6 and beyond take entry 0's code):
 *       0: the count Hud_slide_frames := 10; the bytes +0xE of the six records := 1; record 0 (x, y) = (8, 0x88), 1 (0x118, 0xBE), 2..4 (0x120, 0x10), 5 (0, 0x18) (halfwords +0x14 / +0x16);
 *          Map_marker_x := 8, the state := 1, Map_marker_y := 0x60, Hud_slide_positions_set := 1.
 *       1: c = the count, count := c - 1; c nonzero: the slide with a = (10 - (c - 1)) * 8; else the state := 2.
 *       2: returns at once (nothing below runs).
 *       3: the count := 10, the state := 4; the six +0xE bytes := 1; record 0 (-0x48, 0x88), 1 (0x168, 0xBE), 2..4 (0x170, 0x10), 5 (-0x50, 0x18); Map_marker_x := -0x48.
 *       4: c = the count, count := c - 1; c nonzero: the slide with a = (c - 1) * 8; else the state := 5.
 *       5: the six +0xE bytes := 0; Hud_slide_positions_set := 0.
 *     The slide (32-bit sums, halfword stores): x1 = a + 0x118, x2..x4 = a + 0x120, x0 = 8 - a, x5 = -a; the word Map_marker_x := 8 - a.
 *   - Then (every state but 2), each flag byte read again after the call before it: record 0 bit 0 -> Hud_life_gauge_dispatch(record 0); record 0 bit 1 -> Hud_draw_life_gauge(record 0); the byte D_800B5321 (lb)
 *     nonzero and record 1 bit 1 -> Hud_draw_weapon_gauge(record 1); for records 2, 3, 4: bit 0 -> Hud_row_update(record), bit 1 -> Hud_draw_object_bar(record); record 5 bit 1 -> Hud_draw_stage_health_bar(record 5).
 *
 * The seven callees are recording doubles (wraps.h, the generic hook; FUNCTEST_DOUBLES: C in the same unit): each call logs its kind and record and the HUD block, the step's words, the scene byte and
 * D_800B5321 as they are AT the call, then (cases with `pert`) writes pseudo-random bytes into those windows, so that a read made too early (or a value kept across a call) is seen; the model replays the
 * same writes. The compare is the whole of ps1ram and the scratchpad after the run.
 *
 * Expectations: (1) the literal rows, written down by hand from the list above (the bytes changed, the calls); (2) `model()`, the asm above over ps1ram with the same doubles: model == the literal rows,
 * C == model on the whole image, the call list (with the windows at each call); the model-only controls (`g_wrong` 1..N, each rejected by a literal row and by a seeded case); (3) seeded random cases
 * with the paths counted. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "memmap.h"
#include "runtime.h"
#include "hud.h"
#include "scene.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* the rows list the fields they set (the others are zero) */
#pragma GCC diagnostic ignored "-Wmissing-field-initializers"

_Static_assert(FT_SAME_TYPE(Hud_step, void (void)), "Hud_step takes nothing and returns nothing");
_Static_assert(FT_SAME_TYPE(Hud_life_gauge_dispatch, void (u8 *)), "Hud_life_gauge_dispatch (include/hud.h)");

#define HUD 0x000BBD78u /* Hud_work: six records of 0x24 bytes */
#define SGN (1u << 31) /* the sign bit of a 32-bit count or state (a value, not an address: no literal 0x8... in this file) */
#define RECSZ 0x24u
#define HUDSZ (6u * RECSZ)
#define REC(i) (HUD + (u32)(i) * RECSZ)
#define F_VIS 0x0Eu
#define F_X 0x14u
#define F_Y 0x16u
#define F_C0 0x1Cu /* record 0's two countdowns */
#define F_C1 0x1Eu
#define G008 0x00098008u /* the old scene */
#define G00C 0x0009800Cu /* the state */
#define G010 0x00098010u /* the slide count */
#define G014 0x00098014u
#define G018 0x00098018u
#define G01C 0x0009801Cu
#define GB18 0x00098B18u
#define SCENE 0x000C4C48u /* D_800C4C48, Scene_work's first byte */
#define P321 0x000B5321u  /* D_800B5321 */

#define GWIN 0x18u /* the words G008 .. G01C and the guard after them */
#define SNAPSZ (HUDSZ + GWIN + 4u + 2u)
#define MAXEV 16

typedef struct {
    int kind;
    long long a;
    u8 snap[SNAPSZ];
} Ev;
typedef struct {
    Ev e[MAXEV];
    unsigned n;
} Log;

typedef struct {
    u32 state, count, old;
    u8 scene;
    s16 c0, c1;
    u8 flags[6];
    u8 p321;
    u32 seed;      /* the HUD block's background (0: the fixed pattern) */
    u32 pseed;     /* the perturbation's generator */
    int pert;      /* the pseudo-random writes after each call */
    int sw_after;  /* a scripted byte write after the call with this index (from 0), when sw_on: ps1ram[sw_off] := sw_val */
    u32 sw_off;
    u8 sw_val;
    int sw_on;
} Case;

static int g_wrong;
static unsigned fx_fail;
static Log lg;
static Log *cur;
static const Case *cs;
static u32 rng;
static unsigned g_seen[24];

#define W(n) (g_wrong == (n))
/* one counted check (functest_check prints a failure with its line; `what` names the case) */
#define RK(c) do { int ok_ = (c) != 0; functest_check(ok_, #c, __FILE__, __LINE__); if (!ok_) { fx_fail++; fprintf(stderr, "Hud_step (%s): the check above failed\n", what); } } while (0)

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
static u32 rd32(u32 off) {
    u32 v;
    memcpy(&v, ps1ram + off, 4);
    return v;
}
static void wr32(u32 off, u32 v) {
    memcpy(ps1ram + off, &v, 4);
}
static u32 nextr(void) {
    rng = rng * 1664525u + 1013904223u;
    return rng >> 8;
}

static void snap(u8 *dst) {
    memcpy(dst, ps1ram + HUD, HUDSZ);
    memcpy(dst + HUDSZ, ps1ram + G008, GWIN);
    memcpy(dst + HUDSZ + GWIN, ps1ram + GB18, 4);
    dst[HUDSZ + GWIN + 4] = rd8(SCENE);
    dst[HUDSZ + GWIN + 5] = rd8(P321);
}

/* the doubles: the same function logs for the C (through the generic hook) and for the model (called directly) */
static long long ev_record(int kind, long long a, long long b, long long c) {
    (void)b;
    (void)c;
    if (cur->n < MAXEV) {
        Ev *e = &cur->e[cur->n];

        e->kind = kind;
        e->a = a;
        snap(e->snap);
    }
    cur->n++;
    if (cs->sw_on && (int)cur->n - 1 == cs->sw_after) {
        wr8(cs->sw_off, cs->sw_val);
    }
    if (cs->pert) {
        unsigned k;

        for (k = 0; k < 3; k++) {
            u32 r = nextr();
            u32 t = (r >> 8) % 16u;
            u8 v = (u8)r;

            if (t < 6) {
                wr8(REC(t), v); /* a flag byte */
            } else if (t < 9) {
                wr8(HUD + (r >> 12) % HUDSZ, v); /* any byte of the block */
            } else if (t < 13) {
                wr8(G008 + (r >> 12) % GWIN, v); /* the step's words */
            } else if (t < 15) {
                wr8(P321, v);
            } else {
                wr8(SCENE, v);
            }
        }
    }
    return 0;
}
static long long gen(int kind, long long a, long long b, long long c) {
    return ev_record(kind, a, b, c);
}
static void call(int kind, u32 rec) {
    ev_record(kind, (long long)(intptr_t)(ps1ram + rec), 0, 0);
}

static void slide(u32 a) {
    wr16(REC(1) + F_X, a + 0x118u);
    wr16(REC(2) + F_X, a + (W(14) ? 0x118u : 0x120u));
    wr16(REC(3) + F_X, a + 0x120u);
    wr16(REC(4) + F_X, a + 0x120u);
    wr16(REC(0) + F_X, 8u - a);
    wr16(REC(5) + F_X, 0u - a);
    wr32(G014, W(15) ? 0u - a : 8u - a);
}
static void vis_all(u32 v) {
    unsigned i;

    for (i = 0; i < 6; i++) {
        wr8(REC(i) + F_VIS, v);
    }
}

/* the asm of Hud_step, label by label */
static void model(void) {
    u32 scene, old, st, c;
    s16 h;
    unsigned i;

    if (W(2)) { /* the countdowns read before the first call */
        s16 h0 = (s16)rd16(REC(0) + F_C0);

        call(FTG_5C868, REC(1));
        if (h0 > 0) {
            wr16(REC(0) + F_C0, (u32)(h0 - 1));
        }
    } else {
        call(FTG_5C868, REC(1));
        h = (s16)rd16(REC(0) + F_C0);
        if (W(1) ? h >= 0 : W(22) ? (u16)h > 0 : h > 0) {
            wr16(REC(0) + F_C0, (u32)(h - 1));
        }
    }
    h = (s16)rd16(REC(0) + F_C1);
    if (!W(3) && h > 0) {
        wr16(REC(0) + F_C1, (u32)(h - 1));
    }
    scene = W(24) ? (u32)(s32)(s8)rd8(SCENE) : rd8(SCENE);
    old = rd32(G008);
    if (!W(5)) {
        wr32(GB18, 0);
    }
    if (old != scene) {
        wr32(G00C, (W(4) ? scene != 0 : old != 0) ? 3 : 0);
    }
    if (!W(6)) {
        wr32(G008, W(24) ? (u32)(s32)(s8)rd8(SCENE) : rd8(SCENE));
    }
    st = rd32(G00C);
    if (st >= 6) {
        if (W(7)) {
            return;
        }
        st = 0;
    }
    switch (st) {
    case 0:
        wr32(G010, 10);
        vis_all(1);
        wr16(REC(0) + F_X, 8);
        wr16(REC(0) + F_Y, 0x88);
        wr16(REC(1) + F_X, 0x118);
        wr16(REC(1) + F_Y, 0xBE);
        wr16(REC(2) + F_Y, 0x10);
        wr16(REC(3) + F_Y, 0x10);
        wr16(REC(4) + F_Y, 0x10);
        wr16(REC(5) + F_Y, W(23) ? 0x10 : 0x18);
        wr32(G014, 8);
        wr32(G00C, 1);
        wr16(REC(2) + F_X, 0x120);
        wr16(REC(3) + F_X, 0x120);
        wr16(REC(4) + F_X, 0x120);
        wr16(REC(5) + F_X, 0);
        wr32(G018, W(21) ? 0x50 : 0x60);
        wr32(G01C, 1);
        break;
    case 1:
        c = rd32(G010);
        if (!W(9) || c != 0) {
            wr32(G010, c - 1);
        }
        if (c != 0) {
            slide(W(8) ? (10u - c) * 8u : (10u - (c - 1u)) * 8u);
        } else {
            wr32(G00C, 2);
        }
        break;
    case 2:
        if (!W(11)) {
            return;
        }
        break;
    case 3:
        wr32(G010, 10);
        wr32(G00C, 4);
        vis_all(1);
        wr16(REC(0) + F_Y, 0x88);
        wr16(REC(1) + F_X, 0x168);
        wr16(REC(1) + F_Y, 0xBE);
        wr16(REC(2) + F_Y, 0x10);
        wr16(REC(3) + F_Y, 0x10);
        wr16(REC(4) + F_Y, 0x10);
        wr16(REC(5) + F_X, W(13) ? (u32)-0x48 : (u32)-0x50);
        wr16(REC(0) + F_X, (u32)-0x48);
        wr16(REC(2) + F_X, 0x170);
        wr16(REC(3) + F_X, 0x170);
        wr16(REC(4) + F_X, 0x170);
        wr16(REC(5) + F_Y, 0x18);
        wr32(G014, (u32)-0x48);
        break;
    case 4:
        c = rd32(G010);
        wr32(G010, c - 1);
        if (c != 0) {
            slide(W(10) ? c * 8u : (c - 1u) * 8u);
        } else {
            wr32(G00C, 5);
        }
        break;
    case 5:
        vis_all(0);
        if (!W(12)) {
            wr32(G01C, 0);
        }
        break;
    }
    {
        u8 f0 = rd8(REC(0));

        if (f0 & 1) {
            call(FTG_5C720, REC(0));
        }
        if ((W(16) ? f0 : rd8(REC(0))) & 2) {
            call(FTG_5C9BC, REC(0));
        }
    }
    if ((W(17) || (s8)rd8(P321) != 0) && (rd8(REC(1)) & 2)) {
        call(FTG_5CCF4, REC(1));
    }
    for (i = 0; i < (W(18) ? 2u : 3u); i++) {
        u8 f = rd8(REC(2 + i));

        if (f & 1) {
            call(FTG_5C978, REC(2 + i));
        }
        if ((W(19) ? f : rd8(REC(2 + i))) & 2) {
            call(FTG_5CEFC, REC(2 + i));
        }
    }
    if (rd8(REC(5)) & (W(20) ? 1 : 2)) {
        call(FTG_5D0FC, REC(5));
    }
}

static u8 ram_save[PS1_RAM_SIZE];
static u8 sp_save[PS1_SCRATCH_SIZE];
static u8 ram_model[PS1_RAM_SIZE];
static u8 sp_model[PS1_SCRATCH_SIZE];

/* the background of the HUD block: a byte per offset that tells it apart from its neighbours (seed 0), or seeded random bytes */
static u8 hbg(u32 off, u32 seed) {
    if (seed == 0) {
        return (u8)(off * 0x3Bu + 0x5Du);
    }
    seed ^= off * 0x9E3779B9u;
    seed ^= seed >> 15;
    seed *= 0x85EBCA6Bu;
    seed ^= seed >> 13;
    return (u8)seed;
}

static void setup(const Case *c) {
    u32 i;

    memset(ps1ram, 0, PS1_RAM_SIZE);
    memset(g_scratch, 0xC3, PS1_SCRATCH_SIZE);
    for (i = 0; i < HUDSZ; i++) {
        wr8(HUD + i, hbg(i, c->seed));
    }
    wr8(HUD - 1, 0x5A); /* guards */
    wr8(HUD + HUDSZ, 0xA5);
    for (i = 0; i < 6; i++) {
        wr8(REC(i), c->flags[i]);
    }
    wr16(REC(0) + F_C0, (u16)c->c0);
    wr16(REC(0) + F_C1, (u16)c->c1);
    wr32(G008 - 4, 0x11223344u);
    wr32(G008, c->old);
    wr32(G00C, c->state);
    wr32(G010, c->count);
    wr32(G014, 0x55667788u);
    wr32(G018, 0x99AABBCCu);
    wr32(G01C, 0xDDEEFF01u);
    wr32(G01C + 4, 0x12345678u);
    wr32(GB18, 0xCAFEF00Du);
    wr8(SCENE, c->scene);
    wr8(SCENE + 1, 0x66);
    wr8(P321, c->p321);
    wr8(P321 - 1, 0x77);
    wr8(P321 + 1, 0x88);
}

/* one run of the C (is_model == 0) or the model on a fresh setup: the log */
static void run_one(const Case *c, int is_model, Log *out) {
    setup(c);
    cs = c;
    rng = c->pseed;
    cur = &lg;
    cur->n = 0;
    if (is_model) {
        model();
    } else {
        ft_gen_hook = gen;
        Hud_step();
        ft_gen_hook = NULL;
    }
    *out = *cur;
}

static int same_log(const Log *x, const Log *y) {
    unsigned i;

    if (x->n != y->n || x->n > MAXEV) {
        return 0;
    }
    for (i = 0; i < x->n; i++) {
        if (x->e[i].kind != y->e[i].kind || x->e[i].a != y->e[i].a || memcmp(x->e[i].snap, y->e[i].snap, SNAPSZ) != 0) {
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

/* the C against the model on one case, whole images: returns nonzero when they differ (log, any byte) */
static int differ(const Case *c, const char *what) {
    static Log m, k;
    u32 d;

    run_one(c, 1, &m);
    memcpy(ram_model, ps1ram, PS1_RAM_SIZE);
    memcpy(sp_model, g_scratch, PS1_SCRATCH_SIZE);
    run_one(c, 0, &k);
    d = image_diff(ps1ram, g_scratch, ram_model, sp_model);
    if (d != 0 && !g_wrong) {
        fprintf(stderr, "Hud_step (%s): the image differs at %s 0x%X\n", what, d > PS1_RAM_SIZE ? "scratchpad" : "ps1ram", d > PS1_RAM_SIZE ? d - 1 - PS1_RAM_SIZE : d - 1);
    }
    return d != 0 || !same_log(&m, &k);
}

/* ---------- the literal rows ---------- */
#define NONE 0x7FFF1234 /* a field the row leaves as set up (a value no row expects) */
typedef struct {
    int kind;
    int rec;
} Want;
typedef struct {
    const char *name;
    Case in;
    /* after: the words (NONE: unchanged), record 0's countdowns, the +0xE bytes (-1 unchanged), the six positions (NONE unchanged), the calls */
    s32 state, count, w014, w018, w01c;
    s32 c0, c1;
    int vis;
    s32 x[6], y[6];
    u8 nev;
    Want ev[MAXEV];
} Row;

#define XN { NONE, NONE, NONE, NONE, NONE, NONE }
#define SLIDE(a) { 8 - (a), (a) + 0x118, (a) + 0x120, (a) + 0x120, (a) + 0x120, -(a) }
#define IN_X { 8, 0x118, 0x120, 0x120, 0x120, 0 }
#define IN_Y { 0x88, 0xBE, 0x10, 0x10, 0x10, 0x18 }
#define OUT_X { -0x48, 0x168, 0x170, 0x170, 0x170, -0x50 }
#define E868 { FTG_5C868, 1 }
#define NOFLAGS { 0, 0, 0, 0, 0, 0 }
/* an input: state, count, old scene, scene, countdowns, D_800B5321, the six flag bytes */
#define IN(ST, CNT, OLD, SC, C0, C1, P, ...) { (u32)(ST), (u32)(CNT), (u32)(OLD), SC, C0, C1, __VA_ARGS__, P }
/* the slide-in set-up (entry 0) from any input with no flags */
#define START(NAME, ST, OLD, SC) { NAME, IN(ST, 3, OLD, SC, 0, 0, 0, NOFLAGS), 1, 10, 8, 0x60, 1, 0, 0, 1, IN_X, IN_Y, 1, { E868 } }

static const Row rows[] = {
    /* entry 0's code: states 0 and 6 and beyond (unsigned) */
    START("state 0", 0, 0, 0),
    START("state 6 (default)", 6, 0, 0),
    START("state 7", 7, 0, 0),
    START("state 0x80000000 (unsigned: default)", SGN, 0, 0),
    START("state -1 (unsigned: default)", 0xFFFFFFFFu, 0, 0),
    START("state 0x100 (unsigned: default)", 0x100, 4, 4),
    /* the scene compare: a change restarts the state (3 when the old scene is nonzero, else 0) */
    START("scene 0 -> 5 in state 2: state 0", 2, 0, 5),
    START("scene 0 -> 0xFF in state 4: state 0", 4, 0, 0xFF),
    {"scene 5 -> 0 in state 2: state 3", IN(2, 3, 5, 0, 0, 0, 0, NOFLAGS), 4, 10, -0x48, NONE, NONE, 0, 0, 1, OUT_X, IN_Y, 1, { E868 }},
    {"scene 5 -> 7 in state 1: state 3", IN(1, 3, 5, 7, 0, 0, 0, NOFLAGS), 4, 10, -0x48, NONE, NONE, 0, 0, 1, OUT_X, IN_Y, 1, { E868 }},
    {"old scene 0x105 vs scene 5 (word compare): state 3", IN(2, 3, 0x105, 5, 0, 0, 0, NOFLAGS), 4, 10, -0x48, NONE, NONE, 0, 0, 1, OUT_X, IN_Y, 1, { E868 }},
    {"scene 0x80 kept as 0x80 (lbu) in state 2", IN(2, 3, 0x80, 0x80, 0, 0, 0, NOFLAGS), NONE, NONE, NONE, NONE, NONE, 0, 0, -1, XN, XN, 1, { E868 }},
    {"old 0xFFFFFF80 vs scene 0x80 (lbu): state 3", IN(2, 3, 0xFFFFFF80u, 0x80, 0, 0, 0, NOFLAGS), 4, 10, -0x48, NONE, NONE, 0, 0, 1, OUT_X, IN_Y, 1, { E868 }},
    /* state 2: only the first call, the countdowns and the scene words; no update or draw even with every flag set */
    {"state 2 holds, flags ignored", IN(2, 3, 9, 9, 5, 0, 1, { 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF }), NONE, NONE, NONE, NONE, NONE, 4, 0, -1, XN, XN, 1, { E868 }},
    /* the countdowns (signed halfwords, lowered when above 0) */
    {"countdowns 1 and 0x7FFF", IN(2, 3, 9, 9, 1, 0x7FFF, 0, NOFLAGS), NONE, NONE, NONE, NONE, NONE, 0, 0x7FFE, -1, XN, XN, 1, { E868 }},
    {"countdowns 0 and -1 kept", IN(2, 3, 9, 9, 0, -1, 0, NOFLAGS), NONE, NONE, NONE, NONE, NONE, 0, -1, -1, XN, XN, 1, { E868 }},
    {"countdowns -0x8000 kept and 2", IN(2, 3, 9, 9, -0x8000, 2, 0, NOFLAGS), NONE, NONE, NONE, NONE, NONE, -0x8000, 1, -1, XN, XN, 1, { E868 }},
    /* state 1: the slide in (count c, a = (10 - (c - 1)) * 8) */
    {"state 1 count 10 (a = 8)", IN(1, 10, 0, 0, 0, 0, 0, NOFLAGS), NONE, 9, 0, NONE, NONE, 0, 0, -1, SLIDE(8), XN, 1, { E868 }},
    {"state 1 count 5 (a = 48)", IN(1, 5, 0, 0, 0, 0, 0, NOFLAGS), NONE, 4, 8 - 48, NONE, NONE, 0, 0, -1, SLIDE(48), XN, 1, { E868 }},
    {"state 1 count 1 (a = 80)", IN(1, 1, 0, 0, 0, 0, 0, NOFLAGS), NONE, 0, -72, NONE, NONE, 0, 0, -1, SLIDE(80), XN, 1, { E868 }},
    {"state 1 count 0: state 2, count -1", IN(1, 0, 0, 0, 0, 0, 0, NOFLAGS), 2, -1, NONE, NONE, NONE, 0, 0, -1, XN, XN, 1, { E868 }},
    {"state 1 count 11 (a = 0)", IN(1, 11, 0, 0, 0, 0, 0, NOFLAGS), NONE, 10, 8, NONE, NONE, 0, 0, -1, SLIDE(0), XN, 1, { E868 }},
    {"state 1 count 0x80000000 (a = 0x58, wraps)", IN(1, SGN, 0, 0, 0, 0, 0, NOFLAGS), NONE, 0x7FFFFFFF, 8 - 0x58, NONE, NONE, 0, 0, -1, SLIDE(0x58), XN, 1, { E868 }},
    {"state 1 count -1 (a = 96)", IN(1, 0xFFFFFFFFu, 0, 0, 0, 0, 0, NOFLAGS), NONE, -2, 8 - 96, NONE, NONE, 0, 0, -1, SLIDE(96), XN, 1, { E868 }},
    /* state 4: the slide out (a = (c - 1) * 8) */
    {"state 4 count 10 (a = 72)", IN(4, 10, 0, 0, 0, 0, 0, NOFLAGS), NONE, 9, -64, NONE, NONE, 0, 0, -1, SLIDE(72), XN, 1, { E868 }},
    {"state 4 count 1 (a = 0)", IN(4, 1, 0, 0, 0, 0, 0, NOFLAGS), NONE, 0, 8, NONE, NONE, 0, 0, -1, SLIDE(0), XN, 1, { E868 }},
    {"state 4 count 0: state 5, count -1", IN(4, 0, 0, 0, 0, 0, 0, NOFLAGS), 5, -1, NONE, NONE, NONE, 0, 0, -1, XN, XN, 1, { E868 }},
    {"state 4 count 0x10000 (halfwords truncate)", IN(4, 0x10000, 0, 0, 0, 0, 0, NOFLAGS), NONE, 0xFFFF, 8 - 0x7FFF8, NONE, NONE, 0, 0, -1,
     { 0x0010, 0x0110, 0x0118, 0x0118, 0x0118, 0x0008 }, XN, 1, { E868 }},
    {"state 4 count -0x7FFFFFFF (a = 0, wraps)", IN(4, (SGN + 1u), 0, 0, 0, 0, 0, NOFLAGS), NONE, (s32)SGN, 8, NONE, NONE, 0, 0, -1, SLIDE(0), XN, 1, { E868 }},
    /* state 3: the slide-out set-up; state 5: hidden */
    {"state 3", IN(3, 7, 0, 0, 0, 0, 0, NOFLAGS), 4, 10, -0x48, NONE, NONE, 0, 0, 1, OUT_X, IN_Y, 1, { E868 }},
    {"state 5", IN(5, 7, 0, 0, 0, 0, 0, NOFLAGS), NONE, NONE, NONE, NONE, 0, 0, 0, 0, XN, XN, 1, { E868 }},
    /* the update and draw calls (state 5 touches only the +0xE bytes and Hud_slide_positions_set) */
    {"rec0 bit 0", IN(5, 7, 0, 0, 0, 0, 0, { 1, 0, 0, 0, 0, 0 }), NONE, NONE, NONE, NONE, 0, 0, 0, 0, XN, XN, 2, { E868, { FTG_5C720, 0 } }},
    {"rec0 bit 1", IN(5, 7, 0, 0, 0, 0, 0, { 2, 0, 0, 0, 0, 0 }), NONE, NONE, NONE, NONE, 0, 0, 0, 0, XN, XN, 2, { E868, { FTG_5C9BC, 0 } }},
    {"rec0 bits 0 1", IN(5, 7, 0, 0, 0, 0, 0, { 3, 0, 0, 0, 0, 0 }), NONE, NONE, NONE, NONE, 0, 0, 0, 0, XN, XN, 3, { E868, { FTG_5C720, 0 }, { FTG_5C9BC, 0 } }},
    {"rec1 bit 1, D_800B5321 1", IN(5, 7, 0, 0, 0, 0, 1, { 0, 2, 0, 0, 0, 0 }), NONE, NONE, NONE, NONE, 0, 0, 0, 0, XN, XN, 2, { E868, { FTG_5CCF4, 1 } }},
    {"rec1 bit 1, D_800B5321 0x80", IN(5, 7, 0, 0, 0, 0, 0x80, { 0, 2, 0, 0, 0, 0 }), NONE, NONE, NONE, NONE, 0, 0, 0, 0, XN, XN, 2, { E868, { FTG_5CCF4, 1 } }},
    {"rec1 bit 1, D_800B5321 0", IN(5, 7, 0, 0, 0, 0, 0, { 0, 2, 0, 0, 0, 0 }), NONE, NONE, NONE, NONE, 0, 0, 0, 0, XN, XN, 1, { E868 }},
    {"rec1 bit 0 only (no update)", IN(5, 7, 0, 0, 0, 0, 1, { 0, 0xFD, 0, 0, 0, 0 }), NONE, NONE, NONE, NONE, 0, 0, 0, 0, XN, XN, 1, { E868 }},
    {"rows 2..4", IN(5, 7, 0, 0, 0, 0, 0, { 0, 0, 1, 2, 3, 0 }), NONE, NONE, NONE, NONE, 0, 0, 0, 0, XN, XN, 5,
     { E868, { FTG_5C978, 2 }, { FTG_5CEFC, 3 }, { FTG_5C978, 4 }, { FTG_5CEFC, 4 } }},
    {"rec5 bit 1", IN(5, 7, 0, 0, 0, 0, 0, { 0, 0, 0, 0, 0, 2 }), NONE, NONE, NONE, NONE, 0, 0, 0, 0, XN, XN, 2, { E868, { FTG_5D0FC, 5 } }},
    {"rec5 bit 0 (no update)", IN(5, 7, 0, 0, 0, 0, 0, { 0, 0, 0, 0, 0, 0xFD }), NONE, NONE, NONE, NONE, 0, 0, 0, 0, XN, XN, 1, { E868 }},
    {"every flag", IN(5, 7, 0, 0, 0, 0, 0xFF, { 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF }), NONE, NONE, NONE, NONE, 0, 0, 0, 0, XN, XN, 11,
     { E868, { FTG_5C720, 0 }, { FTG_5C9BC, 0 }, { FTG_5CCF4, 1 }, { FTG_5C978, 2 }, { FTG_5CEFC, 2 }, { FTG_5C978, 3 }, { FTG_5CEFC, 3 }, { FTG_5C978, 4 }, { FTG_5CEFC, 4 }, { FTG_5D0FC, 5 } }},
    {"every flag in state 1", IN(1, 10, 0, 0, 0, 0, 0xFF, { 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF }), NONE, 9, 0, NONE, NONE, 0, 0, -1, SLIDE(8), XN, 11,
     { E868, { FTG_5C720, 0 }, { FTG_5C9BC, 0 }, { FTG_5CCF4, 1 }, { FTG_5C978, 2 }, { FTG_5CEFC, 2 }, { FTG_5C978, 3 }, { FTG_5CEFC, 3 }, { FTG_5C978, 4 }, { FTG_5CEFC, 4 }, { FTG_5D0FC, 5 } }},
    /* reads that come after the calls (a scripted byte write after call n) */
    {"countdown read after the first call (written 3)", { 2, 3, 9, 9, 7, 0, NOFLAGS, 0, 0, 0, 0, 0, REC(0) + F_C0, 3, 1 }, NONE, NONE, NONE, NONE, NONE, 2, 0, -1, XN, XN, 1, { E868 }},
    {"state read after the first call (written 5)", { 2, 3, 9, 9, 0, 0, NOFLAGS, 0, 0, 0, 0, 0, G00C, 5, 1 }, NONE, NONE, NONE, NONE, 0, 0, 0, 0, XN, XN, 1, { E868 }},
    {"old scene read after the first call (written 1)", { 2, 3, 9, 9, 0, 0, NOFLAGS, 0, 0, 0, 0, 0, G008, 1, 1 }, 3 + 1, 10, -0x48, NONE, NONE, 0, 0, 1, OUT_X, IN_Y, 1, { E868 }},
    {"rec0 flags read again after the update (written 2)", { 5, 7, 0, 0, 0, 0, { 1, 0, 0, 0, 0, 0 }, 0, 0, 0, 0, 1, REC(0), 2, 1 }, NONE, NONE, NONE, NONE, 0, 0, 0, 0, XN, XN, 3,
     { E868, { FTG_5C720, 0 }, { FTG_5C9BC, 0 } }},
    {"D_800B5321 read after the gauge draw (written 1)", { 5, 7, 0, 0, 0, 0, { 2, 2, 0, 0, 0, 0 }, 0, 0, 0, 0, 1, P321, 1, 1 }, NONE, NONE, NONE, NONE, 0, 0, 0, 0, XN, XN, 3,
     { E868, { FTG_5C9BC, 0 }, { FTG_5CCF4, 1 } }},
    {"row flags read again after the update (written 2)", { 5, 7, 0, 0, 0, 0, { 0, 0, 1, 0, 0, 0 }, 0, 0, 0, 0, 1, REC(2), 2, 1 }, NONE, NONE, NONE, NONE, 0, 0, 0, 0, XN, XN, 3,
     { E868, { FTG_5C978, 2 }, { FTG_5CEFC, 2 } }},
    {"rec5 flags read after the rows (written 2)", { 5, 7, 0, 0, 0, 0, { 0, 0, 0, 0, 2, 0 }, 0, 0, 0, 0, 1, REC(5), 2, 1 }, NONE, NONE, NONE, NONE, 0, 0, 0, 0, XN, XN, 3,
     { E868, { FTG_5CEFC, 4 }, { FTG_5D0FC, 5 } }},
};
#define NROWS ((unsigned)(sizeof(rows) / sizeof(rows[0])))

/* a row against the C (is_model 0) or the model: the image the row describes (the setup with the row's changes), byte for byte over the whole RAM, and the calls (kind and record) */
static int row_ok(const Row *r, int is_model) {
    static u8 img[PS1_RAM_SIZE];
    static Log o;
    const Case *c = &r->in;
    unsigned i;

    setup(c);
    memcpy(img, ps1ram, PS1_RAM_SIZE);
    run_one(c, is_model, &o);
    if (c->sw_on) {
        img[c->sw_off] = c->sw_val; /* the scripted write lands in the image as well (the expectations below are what follows from it) */
    }
    /* the changes every state makes */
    memcpy(img + GB18, (const u32[]){0}, 4);
    {
        u32 sc = c->scene;

        memcpy(img + G008, &sc, 4);
    }
#define SETW(off, v) do { if ((v) != NONE) { u32 x_ = (u32)(v); memcpy(img + (off), &x_, 4); } } while (0)
#define SETH(off, v) do { if ((v) != NONE) { u16 x_ = (u16)(v); memcpy(img + (off), &x_, 2); } } while (0)
    SETW(G00C, r->state);
    SETW(G010, r->count);
    SETW(G014, r->w014);
    SETW(G018, r->w018);
    SETW(G01C, r->w01c);
    SETH(REC(0) + F_C0, r->c0);
    SETH(REC(0) + F_C1, r->c1);
    for (i = 0; i < 6; i++) {
        if (r->vis >= 0) {
            img[REC(i) + F_VIS] = (u8)r->vis;
        }
        SETH(REC(i) + F_X, r->x[i]);
        SETH(REC(i) + F_Y, r->y[i]);
    }
#undef SETW
#undef SETH
    if (memcmp(ps1ram, img, PS1_RAM_SIZE) != 0) {
        return 0;
    }
    if (o.n != r->nev || o.n > MAXEV) {
        return 0;
    }
    for (i = 0; i < r->nev; i++) {
        if (o.e[i].kind != r->ev[i].kind || o.e[i].a != (long long)(intptr_t)(ps1ram + REC(r->ev[i].rec))) {
            return 0;
        }
    }
    return 1;
}

/* ---------- the seeded cases ---------- */
static u32 sr;
static u32 srand32(void) {
    sr = sr * 1103515245u + 12345u;
    return sr >> 8;
}
static u32 pick32(void) {
    static const u32 sp[] = {0, 1, 2, 3, 4, 5, 6, 7, 9, 10, 11, 0x7F, 0x80, 0xFF, 0x100, 0xFFFF, 0x10000, 0x7FFFFFFF, SGN, (SGN + 1u), 0xFFFFFFFEu, 0xFFFFFFFFu};

    return srand32() % 4u ? sp[srand32() % (unsigned)(sizeof(sp) / sizeof(sp[0]))] : srand32() * 0x9E37u;
}
static s16 pick16(void) {
    static const s16 sp[] = {0, 1, 2, -1, -2, 0x7FFF, -0x8000, 0x100, 0xFF, 0x80};

    return srand32() % 3u ? sp[srand32() % (unsigned)(sizeof(sp) / sizeof(sp[0]))] : (s16)srand32();
}

static void seeded(Case *c) {
    unsigned k;

    memset(c, 0, sizeof(*c));
    c->state = srand32() % 5u ? srand32() % 8u : pick32();
    c->count = srand32() % 4u == 0 ? 0 : srand32() % 2u ? srand32() % 12u : pick32();
    c->scene = (u8)(srand32() % 3u ? srand32() % 4u : srand32());
    c->old = srand32() % 2u ? c->scene : srand32() % 2u ? srand32() % 4u : pick32();
    c->c0 = pick16();
    c->c1 = pick16();
    for (k = 0; k < 6; k++) {
        c->flags[k] = (u8)(srand32() % 2u ? srand32() % 4u : srand32());
    }
    c->p321 = (u8)(srand32() % 2u ? srand32() % 2u : srand32());
    c->seed = srand32() % 4u ? srand32() | 1u : 0;
    c->pseed = srand32();
    c->pert = (int)(srand32() % 2u);
}

static void count_path(const Case *c) {
    u32 st = c->state;

    if (c->old != c->scene) {
        st = c->old != 0 ? 3 : 0;
        g_seen[c->old != 0 ? 0 : 1]++;
    }
    if (st >= 6) {
        g_seen[2]++;
        st = 0;
    }
    g_seen[3 + st]++; /* 3 .. 8 */
    if ((st == 1 || st == 4) && c->count == 0) {
        g_seen[9 + (st == 4)]++;
    }
    if (st == 2) {
        return;
    }
    if (c->flags[0] & 1) {
        g_seen[11]++;
    }
    if (c->flags[0] & 2) {
        g_seen[12]++;
    }
    if (c->p321 != 0 && (c->flags[1] & 2)) {
        g_seen[13]++;
    }
    if (c->p321 == 0 && (c->flags[1] & 2)) {
        g_seen[14]++;
    }
    if ((c->flags[2] | c->flags[3] | c->flags[4]) & 1) {
        g_seen[15]++;
    }
    if ((c->flags[2] | c->flags[3] | c->flags[4]) & 2) {
        g_seen[16]++;
    }
    if (c->flags[5] & 2) {
        g_seen[17]++;
    }
    if (c->c0 > 0 || c->c1 > 0) {
        g_seen[18]++;
    }
    if (c->c0 < 0 || c->c1 < 0) {
        g_seen[19]++;
    }
}

#define NWRONG 24

void functest_Hud_step(void) {
    static const char *const what = "Hud_step";
    unsigned i, n, w;
    Case c;

    memcpy(ram_save, ps1ram, PS1_RAM_SIZE);
    memcpy(sp_save, g_scratch, PS1_SCRATCH_SIZE);

    /* m7-funcretry1: main's C reads the scene byte as Scene_work.f00 (main links the second link name too, config/link_aliases.us.txt),
     * while this test and main's older bodies use D_800C4C48 at ps1ram + SCENE: both names are one slot, and a byte written through one
     * reads back through the other (the cases below then vary the byte under the C's typed read). gcc takes ps1ram and Scene_work for two
     * objects in this one unit, so the four accesses are volatile: kept in this order and made. */
    FT_CHECK((u8 *)&Scene_work == ps1ram + SCENE);
    ((volatile u8 *)ps1ram)[SCENE] = 0xA5;
    FT_CHECK(*(volatile u8 *)&Scene_work.active == 0xA5);
    *(volatile u8 *)&Scene_work.active = 0x3C;
    FT_CHECK(((volatile u8 *)ps1ram)[SCENE] == 0x3C);
    memcpy(ps1ram, ram_save, PS1_RAM_SIZE);

    /* the rows: the model and the C each equal the hand-written expectation, and each other on the whole image */
    for (i = 0; i < NROWS; i++) {
        int okm = row_ok(&rows[i], 1), okc = row_ok(&rows[i], 0); /* the model == the row, the C == the row */

        if (!okm || !okc) {
            fprintf(stderr, "Hud_step: literal row '%s': model %s, C %s\n", rows[i].name, okm ? "ok" : "differs", okc ? "ok" : "differs");
        }
        RK(okm);
        RK(okc);
        RK(!differ(&rows[i].in, rows[i].name));
    }

    /* the image compare is itself checked: a changed byte inside and outside the windows is seen */
    {
        static Log m;
        static const u32 offs[] = {HUD, HUD + 0xE, HUD + HUDSZ - 1u, HUD + HUDSZ, HUD - 1u, G008, G01C + 3u, G01C + 4u, GB18, SCENE, P321, 0x1000u, PS1_RAM_SIZE - 1u};
        const Case probe = IN(5, 7, 0, 0, 0, 0, 0, NOFLAGS);

        run_one(&probe, 1, &m);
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

    /* the model-only controls: each flawed model must be rejected by a literal row and by a seeded case against the C */
    for (w = 1; w <= NWRONG; w++) {
        unsigned rej_row = 0, rej_seed = 0;

        g_wrong = (int)w;
        for (i = 0; i < NROWS; i++) {
            if (!row_ok(&rows[i], 1)) {
                rej_row++;
            }
        }
        g_wrong = 0;
        sr = 0x2B8u + w * 7919u;
        for (i = 0; i < 4000u && rej_seed == 0; i++) {
            static Log fm, cm;
            u32 dd;

            seeded(&c);
            g_wrong = (int)w; /* the flawed model's run and image ... */
            run_one(&c, 1, &fm);
            g_wrong = 0;
            memcpy(ram_model, ps1ram, PS1_RAM_SIZE);
            memcpy(sp_model, g_scratch, PS1_SCRATCH_SIZE);
            run_one(&c, 0, &cm); /* ... against the C's */
            dd = image_diff(ps1ram, g_scratch, ram_model, sp_model);
            if (dd != 0 || !same_log(&fm, &cm)) {
                rej_seed++;
            }
        }
        if (rej_row == 0 || rej_seed == 0) {
            fprintf(stderr, "Hud_step: flawed model %u not rejected (rows %u, seeded %u)\n", w, rej_row, rej_seed);
        }
        RK(rej_row > 0);
        RK(rej_seed > 0);
    }
    g_wrong = 0;

    /* the seeded sweep: C == model on the whole image, the paths counted */
    sr = 0x5C2B8u;
    n = 6000;
    for (i = 0; i < n; i++) {
        seeded(&c);
        count_path(&c);
        RK(!differ(&c, "seeded"));
    }
    if (getenv("FT_COUNTS") != NULL) {
        fprintf(stderr, "Hud_step paths:");
        for (i = 0; i < 20; i++) {
            fprintf(stderr, " %u", g_seen[i]);
        }
        fprintf(stderr, "\n");
    }
    for (i = 0; i < 20; i++) {
        RK(g_seen[i] > 30u);
    }

    FT_CHECK(fx_fail == 0);
    memcpy(ps1ram, ram_save, PS1_RAM_SIZE);
    memcpy(g_scratch, sp_save, PS1_SCRATCH_SIZE);
    ft_gen_hook = NULL;
    cur = NULL;
    cs = NULL;
}
