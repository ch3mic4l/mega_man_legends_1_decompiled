/* DATA-OK: test fixtures, not game data. The hex literals are RAM offsets of the fixture, derived by hand from the asm. */
/* Equivalence test of the MATCHING `Stg_step_waypoint_box_tour` of the st04 overlay (src/ovl/st04/gate_tour_actors.c; the C symbol of the PC build is st04__Stg_step_waypoint_box_tour): the asm (552 bytes), step by step.
 * s0 = the record, s1 = s0 + 0x348 (the tail); the tables are St04_tour_waypoint_x, _z, _widths and _depths: entries of 8 bytes, the index counts entries (index * 4 halfwords).
 *   - state = byte 0xA. 0: state = 1, byte 0xAC = 1, halfword 0x44 = 0x31; i = lhu 0x384; halfword 0x37C = x[i] + ((s16)w[i] >> 1), halfword 0x37E = 0, halfword 0x380 = z[i] + ((s16)d[i] >> 1),
 *     halfword 0x350 = 0; then state 1's body. 1: the body alone. Any other state: nothing happens.
 *   - body: halfword 0x56 = (0x56 + Bearing_step_yaw(rec + 0x14, rec + 0x37C, (s16)0x56, 8)) & 0xFFF; Actor_move_by_heading(rec, (s16)0x44, 0, 0); hit = Contact_move_actor(rec); y = Record_height_probe(rec);
 *     halfword 0x16 = y; word 0x20 = y << 16; d = (s16)0x16 - (s16)0x2E. |d| >= 0x21: halfword 0x56 = (0x56 + 0x800) & 0xFFF, halfword 0x16 = lhu 0x2E, word 0x20 = lw 0x38, return.
 *     Else hit & 0xF00: halfword 0x56 = (0x56 + 0x800) & 0xFFF. Then i = lhu 0x384; (u32)((s16)0x14 - (s16)x[i]) < (u32)(s16)w[i] and (u32)((s16)0x18 - (s16)z[i]) < (u32)(s16)d[i]:
 *     i + 1 stored at 0x384 (0 when it reaches 4), halfword 0x348 |= 1.
 *
 * Expectations. (1) `lits`: literal rows written by hand. (2) `model()`: the asm on a copy of ps1ram, its four callees through the same recording doubles as the C run (a log of each call's arguments and
 * a hash of the record at the call); the whole of ps1ram, the scratchpad and the logs of the C's run must equal the model's. The height double also xors halfword 0x2E after its call (a value
 * the body reads only later). Model-only controls (each must differ from the asm model on at least three cases): the mask 0xE00, the threshold 0x20, the sign of d dropped, no wrap of the index,
 * the wrap at 3, flags |= 2, flags not set, a signed x compare, the z bound from w, the init's x without the shift, the init's z from w, 0x350 / 0x37E not cleared, state 2, byte 0xAC = 0,
 * halfword 0x44 = 0x30, the mask 0x7FF on 0x56, the lim 4, the early return not restoring halfword 0x16, word 0x20 = y << 15, state 0 not falling into the body, the hit path adding 0x400. */
#include "functest.h"

#include "actorhelpers.h"
#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"
#include "stgturn.h"
#include "wraps.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ovl/stgrec.h"
void st04__Stg_step_waypoint_box_tour(StgRec *actor);
void Actor_move_by_heading(u8 *rec, s32 a, s32 b, s32 c);

_Static_assert(FT_SAME_TYPE(*ft_hook_Bearing_step_yaw, Bearing_step_yaw), "turn hook type");
_Static_assert(FT_SAME_TYPE(*ft_hook_Contact_move_actor, Contact_move_actor), "probe hook type");
_Static_assert(FT_SAME_TYPE(*ft_hook_Record_height_probe, Record_height_probe), "height hook type");

#define O_ARG 0x001F0000u /* the record passed in */
#define O_TX 0x0010CA7Cu  /* the tables: x, z, w, d of entry i at O_TX + 8 * i + 0, 2, 4, 6 */
#define NENT 8

#define NFLAW 22

static u8 keep_ram[PS1_RAM_SIZE], pat_ram[PS1_RAM_SIZE], model_ram[PS1_RAM_SIZE];
static u8 keep_scr[PS1_SCRATCH_SIZE];

typedef struct {
    u32 n;
    u32 e[8][6]; /* kind, a, b, c, hash of the record, 0 */
} Log;

typedef struct {
    u8 state;
    u16 f56, f44, idx, flags, f350, f2E, f16, x, z;
    u32 f38;
    s16 tab[NENT][4];
    s32 turn, hit, delta, hi;
    u16 sc2e;
} Case;

static Case cs;
static Log *cur_log;

static u16 r16(const u8 *ram, u32 o) {
    return (u16)(ram[o] | (u32)ram[o + 1] << 8);
}

static void w16(u8 *ram, u32 o, u16 v) {
    ram[o] = (u8)v;
    ram[o + 1] = (u8)(v >> 8);
}

static void w32(u8 *ram, u32 o, u32 v) {
    w16(ram, o, (u16)v);
    w16(ram, o + 2, (u16)(v >> 16));
}

static u32 r32(const u8 *ram, u32 o) {
    return (u32)r16(ram, o) | (u32)r16(ram, o + 2) << 16;
}

static u32 hash_rec(const u8 *ram) {
    u32 h = 2166136261u, k;

    for (k = 0; k < 0x400; k++)
        h = (h ^ ram[O_ARG + k]) * 16777619u;
    return h;
}

/* the shared double: logs the call, returns the case's value; the height double also xors halfword 0x2E after the call */
static s32 do_hook(u8 *ram, u32 kind, u32 a, u32 b, u32 c) {
    Log *lg = cur_log;
    u32 *e;
    s32 ret = 0;

    if (lg->n < 8) {
        e = lg->e[lg->n];
        e[0] = kind;
        e[1] = a;
        e[2] = b;
        e[3] = c;
        e[4] = hash_rec(ram);
    }
    lg->n++;
    switch (kind) {
    case 1:
        ret = cs.turn;
        break;
    case 3:
        ret = cs.hit;
        break;
    case 4:
        ret = (s32)(s16)r16(ram, O_ARG + 0x2E) + cs.delta + cs.hi;
        w16(ram, O_ARG + 0x2E, (u16)(r16(ram, O_ARG + 0x2E) ^ cs.sc2e));
        break;
    }
    return ret;
}

static s32 h_turn(SVECTOR *a, SVECTOR *b, s16 base, s32 lim) {
    return do_hook(ps1ram, 1, (u32)((u8 *)a - ps1ram), (u32)((u8 *)b - ps1ram), (u16)base | (u32)lim << 16);
}

static void h_move(u8 *rec, s32 a, s32 b, s32 c) {
    do_hook(ps1ram, 2, (u32)(rec - ps1ram), (u32)a, (u32)b | (u32)c << 16);
}

static s32 h_probe(u8 *rec) {
    return do_hook(ps1ram, 3, (u32)(rec - ps1ram), 0, 0);
}

static s32 h_height(u8 *rec) {
    return do_hook(ps1ram, 4, (u32)(rec - ps1ram), 0, 0);
}

/* the asm on a ram copy; flaw 0 is the asm, 1.. the model-only controls */
static void model(u8 *ram, unsigned flaw) {
    u32 R = O_ARG;
    u32 tx = O_TX;
    u32 state = ram[R + 0xA];
    s32 y, d, hit, i, dx, dz;

    if (state != 0 && state != 1)
        return;
    if (state == 0) {
        i = r16(ram, R + 0x384);
        ram[R + 0xA] = flaw == 14 ? 2 : 1;
        ram[R + 0xAC] = flaw == 15 ? 0 : 1;
        w16(ram, R + 0x44, flaw == 16 ? 0x30 : 0x31);
        w16(ram, R + 0x37C, (u16)(r16(ram, tx + i * 8) + (flaw == 10 ? 0 : ((s16)r16(ram, tx + i * 8 + 4) >> 1))));
        if (flaw != 13)
            w16(ram, R + 0x37E, 0);
        w16(ram, R + 0x380, (u16)(r16(ram, tx + i * 8 + 2) + ((s16)r16(ram, tx + i * 8 + (flaw == 11 ? 4 : 6)) >> 1)));
        if (flaw != 12)
            w16(ram, R + 0x350, 0);
        if (flaw == 21)
            return;
    }
    {
        s32 t = do_hook(ram, 1, R + 0x14, R + 0x37C, (u16)(s16)r16(ram, R + 0x56) | (u32)(flaw == 18 ? 4 : 8) << 16);

        w16(ram, R + 0x56, (u16)((r16(ram, R + 0x56) + t) & (flaw == 17 ? 0x7FF : 0xFFF)));
    }
    do_hook(ram, 2, R, (u32)(s32)(s16)r16(ram, R + 0x44), 0);
    hit = do_hook(ram, 3, R, 0, 0);
    y = do_hook(ram, 4, R, 0, 0);
    w16(ram, R + 0x16, (u16)y);
    w32(ram, R + 0x20, (u32)y << (flaw == 20 ? 15 : 16));
    d = (s32)(s16)r16(ram, R + 0x16) - (s32)(s16)r16(ram, R + 0x2E);
    if (flaw == 3 ? d >= 0x21 : (d < 0 ? -d : d) >= (flaw == 2 ? 0x20 : 0x21)) {
        w16(ram, R + 0x56, (u16)((r16(ram, R + 0x56) + 0x800) & 0xFFF));
        if (flaw != 19)
            w16(ram, R + 0x16, r16(ram, R + 0x2E));
        w32(ram, R + 0x20, r32(ram, R + 0x38));
        return;
    }
    if (hit & (flaw == 1 ? 0xE00 : 0xF00))
        w16(ram, R + 0x56, (u16)((r16(ram, R + 0x56) + (flaw == 22 ? 0xC00 : 0x800)) & 0xFFF));
    i = r16(ram, R + 0x384);
    dx = (s32)(s16)r16(ram, R + 0x14) - (s32)(s16)r16(ram, tx + i * 8);
    dz = (s32)(s16)r16(ram, R + 0x18) - (s32)(s16)r16(ram, tx + i * 8 + 2);
    if (flaw == 8 ? dx < (s32)(s16)r16(ram, tx + i * 8 + 4) : (u32)dx < (u32)(s32)(s16)r16(ram, tx + i * 8 + 4)) {
        if ((u32)dz < (u32)(s32)(s16)r16(ram, tx + i * 8 + (flaw == 9 ? 4 : 6))) {
            u32 n = (u16)(i + 1);

            w16(ram, R + 0x384, (u16)n);
            if (flaw != 4 && n >= (flaw == 5 ? 3u : 4u))
                w16(ram, R + 0x384, 0);
            if (flaw != 7)
                w16(ram, R + 0x348, (u16)(r16(ram, R + 0x348) | (flaw == 6 ? 2 : 1)));
        }
    }
}

/* the fixture of one case onto a ram image */
static void setup(u8 *ram, const Case *c) {
    u32 R = O_ARG, e, k;

    ram[R + 0xA] = c->state;
    w16(ram, R + 0x56, c->f56);
    w16(ram, R + 0x44, c->f44);
    w16(ram, R + 0x384, c->idx);
    w16(ram, R + 0x348, c->flags);
    w16(ram, R + 0x350, c->f350);
    w16(ram, R + 0x2E, c->f2E);
    w16(ram, R + 0x16, c->f16);
    w16(ram, R + 0x14, c->x);
    w16(ram, R + 0x18, c->z);
    w32(ram, R + 0x38, c->f38);
    for (e = 0; e < NENT; e++)
        for (k = 0; k < 4; k++)
            w16(ram, O_TX + e * 8 + k * 2, (u16)c->tab[e][k]);
}

static int sf_run(const char *what, const Case *c, unsigned seen[NFLAW + 1]) {
    static Log clog, mlog;
    static u8 asmram[PS1_RAM_SIZE];
    int ok = 1;
    unsigned f;

    cs = *c;
    memcpy(ps1ram, pat_ram, PS1_RAM_SIZE);
    memset(g_scratch, 0x6B, PS1_SCRATCH_SIZE);
    setup(ps1ram, c);
    memcpy(keep_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(keep_scr, g_scratch, PS1_SCRATCH_SIZE);
    memcpy(model_ram, ps1ram, PS1_RAM_SIZE);
    memset(&mlog, 0, sizeof mlog);
    memset(&clog, 0, sizeof clog);
    cur_log = &mlog;
    model(model_ram, 0);
    cur_log = &clog;
    st04__Stg_step_waypoint_box_tour((StgRec *)(ps1ram + O_ARG));
    if (memcmp(model_ram, ps1ram, PS1_RAM_SIZE) != 0) {
        u32 k;

        for (k = 0; k < PS1_RAM_SIZE; k++)
            if (model_ram[k] != ps1ram[k]) {
                fprintf(stderr, "st04 Stg_step_waypoint_box_tour(%s): ram[%06X] got %02X, model %02X\n", what, k, ps1ram[k], model_ram[k]);
                break;
            }
        ok = 0;
    }
    if (memcmp(&mlog, &clog, sizeof mlog) != 0) {
        fprintf(stderr, "st04 Stg_step_waypoint_box_tour(%s): the callee log differs (calls %u, model %u)\n", what, clog.n, mlog.n);
        ok = 0;
    }
    if (memcmp(keep_scr, g_scratch, PS1_SCRATCH_SIZE) != 0) {
        fprintf(stderr, "st04 Stg_step_waypoint_box_tour(%s): a scratchpad store\n", what);
        ok = 0;
    }
    if (seen)
        for (f = 1; f <= NFLAW; f++) {
            Log flog;

            memcpy(model_ram, keep_ram, PS1_RAM_SIZE);
            memset(&flog, 0, sizeof flog);
            cur_log = &flog;
            model(model_ram, f);
            memcpy(asmram, keep_ram, PS1_RAM_SIZE);
            cur_log = &mlog;
            memset(&mlog, 0, sizeof mlog);
            model(asmram, 0);
            if (memcmp(asmram, model_ram, PS1_RAM_SIZE) != 0 || memcmp(&mlog, &flog, sizeof mlog) != 0)
                seen[f]++;
        }
    return ok;
}

/* written by hand: state, f56, idx, flags, pos offsets from the entry, the height double's delta, hit; the table is the same in every row */
typedef struct {
    u8 state;
    u16 idx, flags;
    s32 dx, dz, delta, hit;
} Lit;

static const Lit lits[] = {
    {0, 0, 0, 5, 5, 0, 0},      {1, 0, 0, 5, 5, 0, 0},      {1, 1, 0, 5, 5, 0, 0x100},  {1, 3, 1, 5, 5, 0, 0},  {1, 2, 0, -1, 5, 0, 0},
    {1, 2, 0, 5, -1, 0, 0},     {1, 2, 0, 0x30, 5, 0, 0},   {1, 2, 0, 5, 0x30, 0, 0},   {1, 2, 0, 5, 5, 0x20, 0},   {1, 2, 0, 5, 5, -0x20, 0},
    {1, 2, 0, 5, 5, 0x21, 0},   {1, 2, 0, 5, 5, -0x21, 0xF00}, {2, 0, 0, 5, 5, 0, 0},   {0xFF, 0, 0, 5, 5, 0, 0},  {0, 3, 0, 5, 5, 0x21, 0xE00},
};

static u32 rng = 0x4C9A2E57u;

static u32 nx(void) {
    rng = rng * 1664525u + 1013904223u;
    return rng >> 8;
}

static u32 nx_pair(void) {
    u32 low = nx();
    u32 high = nx();
    return low ^ (high << 12);
}

/* a case from the generator; `lit` fixes the hand-written fields */
static void gen_case(Case *c, const Lit *lit) {
    u32 e, k;
    u32 v;

    memset(c, 0, sizeof *c);
    for (e = 0; e < NENT; e++) {
        c->tab[e][0] = (s16)(nx() % 0x8001u - 0x4000);
        c->tab[e][1] = (s16)(nx() % 0x8001u - 0x4000);
        v = nx() % 8u;
        c->tab[e][2] = v == 0 ? (s16)(nx() % 0x60u - 0x30) : (s16)(nx() % 0x50u);
        v = nx() % 8u;
        c->tab[e][3] = v == 0 ? (s16)(nx() % 0x60u - 0x30) : (s16)(nx() % 0x50u);
    }
    if (lit) {
        for (e = 0; e < NENT; e++) {
            c->tab[e][0] = (s16)(0x100 * (e + 1));
            c->tab[e][1] = (s16)(-0x100 * (e + 1));
            c->tab[e][2] = (s16)(0x10 + e);
            c->tab[e][3] = (s16)(0x20 + e);
        }
        c->state = lit->state;
        c->idx = lit->idx;
        c->flags = lit->flags;
        c->f56 = 0x123;
        c->f44 = 0x40;
        c->f2E = 0x500;
        c->f16 = 0x11;
        c->f38 = 0xA5C3E1F0u;
        c->x = (u16)(c->tab[lit->idx & 7][0] + lit->dx);
        c->z = (u16)(c->tab[lit->idx & 7][1] + lit->dz);
        c->turn = 0x77;
        c->hit = lit->hit;
        c->delta = lit->delta;
        return;
    }
    v = nx() % 10u;
    c->state = v < 4 ? 1 : v < 8 ? 0 : (u8)(2 + nx() % 3u);
    if (v == 9)
        c->state = 0xFF;
    c->f56 = (u16)nx();
    c->f44 = (u16)nx();
    c->idx = (u16)(nx() % NENT);
    c->flags = (u16)nx();
    c->f350 = (u16)nx();
    c->f2E = (u16)nx();
    c->f16 = (u16)nx();
    c->f38 = nx_pair();
    k = c->idx;
    {
        s32 w = c->tab[k][2], d = c->tab[k][3];
        s32 dx = w > 0 ? (s32)(nx() % (u32)(w + 8)) - 4 : (s32)(nx() % 9u) - 4;
        s32 dz = d > 0 ? (s32)(nx() % (u32)(d + 8)) - 4 : (s32)(nx() % 9u) - 4;

        c->x = (u16)(c->tab[k][0] + dx);
        c->z = (u16)(c->tab[k][1] + dz);
    }
    c->turn = (s32)(nx() % 0x601u) - 0x300;
    v = nx() % 6u;
    c->hit = v == 0 ? 0 : v == 1 ? (s32)(nx() & 0xF00) : v == 2 ? (s32)(nx() & ~0xF00u) : (s32)nx();
    v = nx() % 4u;
    c->delta = v == 0 ? 0 : (s32)(nx() % 0x61u) - 0x30;
    v = nx() % 8u;
    c->hi = v == 0 ? 0x20000 : 0;
    v = nx() % 4u;
    c->sc2e = v == 0 ? (u16)(nx() % 0x40u) : 0;
}

void functest_st04_Stg_step_waypoint_box_tour(void) {
    u8 *old_ram = malloc(PS1_RAM_SIZE);
    u8 old_scr[PS1_SCRATCH_SIZE];
    unsigned i, f, seen[NFLAW + 1] = {0};
    u32 k;
    Case c;

    FT_CHECK(old_ram != NULL);
    memcpy(old_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(old_scr, g_scratch, PS1_SCRATCH_SIZE);
    for (k = 0; k < PS1_RAM_SIZE; k++)
        pat_ram[k] = (u8)nx();
    ft_hook_Bearing_step_yaw = h_turn;
    ft_hook_Actor_move_by_heading = h_move;
    ft_hook_Contact_move_actor = h_probe;
    ft_hook_Record_height_probe = h_height;
    for (i = 0; i < sizeof lits / sizeof lits[0]; i++) {
        char name[32];

        snprintf(name, sizeof name, "row %u", i);
        gen_case(&c, &lits[i]);
        FT_CHECK(sf_run(name, &c, seen));
    }
    for (i = 0; i < 600; i++) {
        char name[32];

        /* a fresh pattern for the record the function touches: both values of every bit */
        for (k = 0; k < 0x400; k++)
            pat_ram[O_ARG + k] = (u8)nx();
        gen_case(&c, NULL);
        snprintf(name, sizeof name, "random %u", i);
        FT_CHECK(sf_run(name, &c, seen));
    }
    ft_hook_Bearing_step_yaw = NULL;
    ft_hook_Actor_move_by_heading = NULL;
    ft_hook_Contact_move_actor = NULL;
    ft_hook_Record_height_probe = NULL;
    for (f = 1; f <= NFLAW; f++) {
        if (seen[f] < 3)
            fprintf(stderr, "st04 Stg_step_waypoint_box_tour: the model-only control %u differs from the asm on %u cases\n", f, seen[f]);
        FT_CHECK(seen[f] >= 3);
    }
    memcpy(ps1ram, old_ram, PS1_RAM_SIZE);
    memcpy(g_scratch, old_scr, PS1_SCRATCH_SIZE);
    free(old_ram);
}
