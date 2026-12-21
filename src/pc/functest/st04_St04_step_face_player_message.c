/* DATA-OK: test fixtures, not game data. The hex literals are RAM offsets of the fixture, derived by hand from the asm. */
/* Equivalence test of `St04_step_face_player_message` (MATCHING, test kept) of the st04 overlay (src/ovl/st04/gate_tour_actors.c; the C symbol of the PC build is st04__St04_step_face_player_message): the asm (744 bytes), step by step.
 * R = the record, pl = the player record (0xB51B0), P = byte D_800A395A (a counter), Q = byte D_800A395B. state = byte R+0xA; any state above 3: nothing happens.
 *   - 0: R+0xA = 1, byte R+0xAC = 1; v = Bearing_step_yaw(R+0x14, pl+0x14, (s16)R+0x56, 0x800), called twice: the second call's result is used, negated when the first was negative;
 *     halfword R+0x64 = v >> 3 (logical); halfword R+0x386 = 0; a = P, P = 0x10, b = Q, Q = 0xF0; pl.byte0 &= 0xFD; Camera_follow_blend_position = (s16)R+0x180; St04_saved_camera_f02 = a; St04_saved_camera_f03 = b;
 *     D_800A39D4 = (s16)R+0x182; D_800A3988 = 0x100; D_800A39D8 = (s16)R+0x184; Camera_follow_blend_yaw = Bearing_between_svec(pl+0x14, R+0x14) + 0x800; Camera_follow_blend_pitch = D_800A396C.
 *   - 1: P != 0: P--; v = Bearing_step_yaw(R+0x14, pl+0x14, (s16)R+0x56, (s16)R+0x64); R+0x56 = (R+0x56 + v) & 0xFFF; (s16)v == 0 and P == 1: R+0xA = 2, R+0xAC = 8,
 *     Moji_start_stage_message(0, (s8)R+0xD), halfword R+0x34C = 0x78.
 *   - 2: h = R+0x34C - 1 stored; (s16)h < 0: byte R+0xAD = 0xFF, R+0x34C = 0x78; D_80098A58 & 0x08000000 == 0: R+0xA = 3.
 *   - 3: P < 0x10: P++; else D_800B5334 = 0, P = St04_saved_camera_f02, Q = St04_saved_camera_f03, D_800A3988 = D_800A3964, byte D_800B526D &= 0x7F, pl.byte0 |= 2, halfword R+0x348 |= 0x11.
 *
 * Expectations. (1) `lits`: literal rows written by hand. (2) `model()`: the asm on a copy of ps1ram, its callees through the same recording doubles as the C run (a log of each call's arguments and
 * a hash of the record, the player and the globals at the call, so the order of the stores before a call is observable); the whole of ps1ram, the scratchpad and the logs of the C's run must equal
 * the model's. Model-only controls (each must differ from the asm model on at least three cases): see the numbered `flaw ==` sites in model(). */
#include "functest.h"

#include "actorhelpers.h"
#include "bearing.h"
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
void st04__St04_step_face_player_message(StgRec *obj);

_Static_assert(FT_SAME_TYPE(*ft_hook_Bearing_step_yaw, Bearing_step_yaw), "turn hook type");
_Static_assert(FT_SAME_TYPE(*ft_hook_Bearing_between_svec, Bearing_between_svec), "bearing hook type");

#define O_ARG 0x001F0000u /* the record passed in */
#define O_PL 0x000B51B0u  /* the player record */
#define O_P 0x000A395Au
#define O_Q 0x000A395Bu
#define O_3964 0x000A3964u
#define O_3988 0x000A3988u
#define O_398C 0x000A398Cu
#define O_3990 0x000A3990u
#define O_396C 0x000A396Cu
#define O_39D0 0x000A39D0u
#define O_39D4 0x000A39D4u
#define O_39D8 0x000A39D8u
#define O_B526D 0x000B526Du
#define O_B5334 0x000B5334u
#define O_FLG 0x00098A58u
#define O_SP 0x00111D60u /* the saved P, Q at +0, +4 */

#define NFLAW 26

static u8 keep_ram[PS1_RAM_SIZE], pat_ram[PS1_RAM_SIZE], model_ram[PS1_RAM_SIZE];
static u8 keep_scr[PS1_SCRATCH_SIZE];

typedef struct {
    u32 n;
    u32 e[8][6]; /* kind, a, b, c, hash, 0 */
} Log;

typedef struct {
    u8 state, p, q, f0D, fb526d, pl0;
    u16 f56, f64, f348, f34C;
    s16 v180[3];
    s32 turn, turn2, bear;
    u32 flg, g3964, g396c, sp0, sp1, g3988;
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

static u32 hash_range(u32 h, const u8 *ram, u32 o, u32 n) {
    u32 k;

    for (k = 0; k < n; k++)
        h = (h ^ ram[o + k]) * 16777619u;
    return h;
}

/* the record, the player's head, the globals the function writes */
static u32 hash_all(const u8 *ram) {
    u32 h = 2166136261u;

    h = hash_range(h, ram, O_ARG, 0x400);
    h = hash_range(h, ram, O_PL, 0x40);
    h = hash_range(h, ram, 0xA3950, 0x90);
    h = hash_range(h, ram, O_SP, 8);
    h = hash_range(h, ram, O_B526D, 1);
    h = hash_range(h, ram, O_B5334, 4);
    return h;
}

/* the shared double: logs the call, returns the case's value */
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
        e[4] = hash_all(ram);
    }
    switch (kind) {
    case 1:
        ret = lg->n == 0 ? cs.turn : cs.turn2;
        break;
    case 2:
        ret = cs.bear;
        break;
    }
    lg->n++;
    return ret;
}

static s32 h_turn(SVECTOR *a, SVECTOR *b, s16 base, s32 lim) {
    return do_hook(ps1ram, 1, (u32)((u8 *)a - ps1ram), (u32)((u8 *)b - ps1ram), (u16)base | (u32)lim << 16);
}

static s32 h_bear(SVECTOR *a, SVECTOR *b) {
    return do_hook(ps1ram, 2, (u32)((u8 *)a - ps1ram), (u32)((u8 *)b - ps1ram), 0);
}

static long long h_gen(int kind, long long a, long long b, long long c) {
    (void)c;
    if (kind == FTG_53A08)
        do_hook(ps1ram, 3, (u32)a, (u32)(s32)b, 0);
    return 0;
}

/* the asm on a ram copy; flaw 0 is the asm, 1.. the model-only controls */
static void model(u8 *ram, unsigned flaw) {
    u32 R = O_ARG;
    u32 pl = O_PL;
    u32 state = ram[R + 0xA];
    s32 v, t;
    u32 a, b;
    u16 h;

    switch (state) {
    case 0:
        ram[R + 0xA] = 1;
        if (flaw != 14)
            ram[R + 0xAC] = 1;
        t = do_hook(ram, 1, R + 0x14, pl + 0x14, (u16)(s16)r16(ram, R + 0x56) | 0x800u << 16);
        if (flaw == 14)
            ram[R + 0xAC] = 1;
        v = do_hook(ram, 1, R + 0x14, pl + 0x14, (u16)(s16)r16(ram, R + 0x56) | 0x800u << 16);
        if (t < 0 && flaw != 1)
            v = -v;
        w16(ram, R + 0x64, (u16)((u32)v >> (flaw == 2 ? 2 : 3)));
        if (flaw != 22)
            w16(ram, R + 0x386, 0);
        a = ram[O_P];
        ram[O_P] = flaw == 16 ? 0xF : 0x10;
        b = ram[O_Q];
        ram[O_Q] = 0xF0;
        ram[pl] = (u8)(ram[pl] & (flaw == 26 ? 0xFB : 0xFD));
        w32(ram, O_39D0, (u32)(s32)(s16)r16(ram, R + 0x180));
        w32(ram, O_SP, flaw == 17 ? (u32)b : (u32)a);
        w32(ram, O_SP + 4, flaw == 17 ? (u32)a : (u32)b);
        w32(ram, O_39D4, (u32)(s32)(s16)r16(ram, R + 0x182));
        w32(ram, O_3988, 0x100);
        w32(ram, O_39D8, (u32)(s32)(s16)r16(ram, R + 0x184));
        t = do_hook(ram, 2, pl + 0x14, R + 0x14, 0);
        w32(ram, O_398C, (u32)t + (flaw == 18 ? 0u : 0x800u));
        w32(ram, O_3990, r32(ram, flaw == 19 ? O_3988 : O_396C));
        break;
    case 1:
        if (flaw != 3 && ram[O_P] != 0)
            ram[O_P]--;
        v = do_hook(ram, 1, R + 0x14, pl + 0x14, (u16)(s16)r16(ram, R + 0x56) | (u32)(s32)(s16)r16(ram, R + 0x64) << 16);
        w16(ram, R + 0x56, (u16)((r16(ram, R + 0x56) + v) & (flaw == 20 ? 0x7FF : 0xFFF)));
        if (flaw == 21 ? v == 0 : (s16)v == 0) {
            if (ram[O_P] == (flaw == 4 ? 2 : 1)) {
                if (flaw == 15) {
                    do_hook(ram, 3, 0, (u32)(s32)(s8)ram[R + 0xD], 0);
                    ram[R + 0xA] = 2;
                    ram[R + 0xAC] = 8;
                } else {
                    ram[R + 0xA] = 2;
                    ram[R + 0xAC] = flaw == 5 ? 0 : 8;
                    do_hook(ram, 3, 0, (u32)(s32)(s8)ram[R + 0xD], 0);
                }
                w16(ram, R + 0x34C, flaw == 6 ? 0x70 : 0x78);
            }
        }
        break;
    case 2:
        h = (u16)(r16(ram, R + 0x34C) - 1);
        w16(ram, R + 0x34C, h);
        if (flaw == 23 ? (s16)h <= 0 : (s16)h < 0) {
            ram[R + 0xAD] = flaw == 8 ? 0xFE : 0xFF;
            w16(ram, R + 0x34C, flaw == 7 ? 0x70 : 0x78);
        }
        if ((r32(ram, O_FLG) & (flaw == 9 ? 0x04000000u : 0x08000000u)) == 0)
            ram[R + 0xA] = 3;
        break;
    case 3:
        if (ram[O_P] < (flaw == 10 ? 0xFu : 0x10u))
            ram[O_P]++;
        else {
            if (flaw != 24)
                w32(ram, O_B5334, 0);
            ram[O_P] = ram[O_SP];
            ram[O_Q] = ram[O_SP + 4];
            if (flaw != 25)
                w32(ram, O_3988, r32(ram, O_3964));
            ram[O_B526D] = (u8)(ram[O_B526D] & (flaw == 12 ? 0x3F : 0x7F));
            ram[pl] = (u8)(ram[pl] | (flaw == 11 ? 1 : 2));
            w16(ram, R + 0x348, (u16)(r16(ram, R + 0x348) | (flaw == 13 ? 0x10 : 0x11)));
        }
        break;
    }
}

/* the fixture of one case onto a ram image */
static void setup(u8 *ram, const Case *c) {
    u32 R = O_ARG;

    ram[R + 0xA] = c->state;
    ram[R + 0xD] = c->f0D;
    w16(ram, R + 0x56, c->f56);
    w16(ram, R + 0x64, c->f64);
    w16(ram, R + 0x348, c->f348);
    w16(ram, R + 0x34C, c->f34C);
    w16(ram, R + 0x180, (u16)c->v180[0]);
    w16(ram, R + 0x182, (u16)c->v180[1]);
    w16(ram, R + 0x184, (u16)c->v180[2]);
    ram[O_P] = c->p;
    ram[O_Q] = c->q;
    ram[O_B526D] = c->fb526d;
    ram[O_PL] = c->pl0;
    w32(ram, O_FLG, c->flg);
    w32(ram, O_3964, c->g3964);
    w32(ram, O_396C, c->g396c);
    w32(ram, O_SP, c->sp0);
    w32(ram, O_SP + 4, c->sp1);
    w32(ram, O_3988, c->g3988);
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
    st04__St04_step_face_player_message((StgRec *)(ps1ram + O_ARG));
    if (memcmp(model_ram, ps1ram, PS1_RAM_SIZE) != 0) {
        u32 k;

        for (k = 0; k < PS1_RAM_SIZE; k++)
            if (model_ram[k] != ps1ram[k]) {
                fprintf(stderr, "st04 St04_step_face_player_message(%s): ram[%06X] got %02X, model %02X\n", what, k, ps1ram[k], model_ram[k]);
                break;
            }
        ok = 0;
    }
    if (memcmp(&mlog, &clog, sizeof mlog) != 0) {
        fprintf(stderr, "st04 St04_step_face_player_message(%s): the callee log differs (calls %u, model %u)\n", what, clog.n, mlog.n);
        ok = 0;
    }
    if (memcmp(keep_scr, g_scratch, PS1_SCRATCH_SIZE) != 0) {
        fprintf(stderr, "st04 St04_step_face_player_message(%s): a scratchpad store\n", what);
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

/* written by hand: state, P, the timer R+0x34C, D_80098A58's bit 27, the two turn results */
typedef struct {
    u8 state, p;
    u16 f34C;
    u32 flg;
    s32 turn, turn2;
} Lit;

static const Lit lits[] = {
    {0, 5, 0, 0, 5, 5},          {0, 5, 0, 0, -5, 5},         {0, 5, 0, 0, 0, -9},         {0, 0, 0, 0, 0x7FFF, 0x12345}, {1, 0, 0, 0, 0, 0},
    {1, 1, 0, 0, 0, 0},          {1, 2, 0, 0, 0, 0},          {1, 3, 0, 0, 0, 0},          {1, 2, 0, 0, 0x10000, 0},      {1, 2, 0, 0, 7, 0},
    {1, 0x10, 0, 0, 0x10000, 0}, {2, 0, 1, 0, 0, 0},          {2, 0, 0, 0x08000000u, 0, 0}, {2, 0, 5, 0x08000000u, 0, 0},  {2, 0, 0x8000, 0, 0, 0},
    {3, 0, 0, 0, 0, 0},          {3, 0xF, 0, 0, 0, 0},        {3, 0x10, 0, 0, 0, 0},       {3, 0x11, 0, 0, 0, 0},         {4, 0, 0, 0, 0, 0},
    {0xFF, 0, 0, 0, 0, 0},
};

static u32 rng = 0x4C9A2E57u;

static u32 nx(void) {
    rng = rng * 1664525u + 1013904223u;
    return rng >> 8;
}

static s32 pick_turn(void) {
    u32 v = nx() % 8u;

    if (v == 0)
        return 0;
    if (v == 1)
        return (s32)(nx() % 8u) << 16;
    if (v == 2)
        return -(s32)(nx() % 0x2000u);
    return (s32)(nx() % 0x4000u) - 0x1000;
}

static u32 nx_pair(void) {
    u32 low = nx();
    u32 high = nx();
    return low ^ (high << 12);
}

/* a case from the generator; `lit` fixes the hand-written fields */
static void gen_case(Case *c, const Lit *lit) {
    u32 v;

    memset(c, 0, sizeof *c);
    c->f0D = (u8)nx();
    c->f56 = (u16)nx();
    c->f64 = (u16)nx();
    c->f348 = (u16)nx();
    c->q = (u8)nx();
    c->fb526d = (u8)nx();
    c->pl0 = (u8)nx();
    c->v180[0] = (s16)nx();
    c->v180[1] = (s16)nx();
    c->v180[2] = (s16)nx();
    c->bear = (s32)nx() - 0x400000;
    c->g3964 = nx_pair();
    c->g396c = nx_pair();
    c->g3988 = nx_pair();
    c->sp0 = nx() & 0xFF;
    c->sp1 = nx() & 0xFF;
    if (lit) {
        c->state = lit->state;
        c->p = lit->p;
        c->f34C = lit->f34C;
        c->flg = lit->flg;
        c->turn = lit->turn;
        c->turn2 = lit->turn2;
        return;
    }
    v = nx() % 10u;
    c->state = v < 2 ? 0 : v < 5 ? 1 : v < 7 ? 2 : v < 9 ? 3 : (u8)(4 + nx() % 4u);
    v = nx() % 8u;
    c->p = v == 0 ? 0 : v == 1 ? 1 : v == 2 ? 2 : v == 3 ? 0xF : v == 4 ? 0x10 : v == 5 ? 0x11 : (u8)nx();
    v = nx() % 4u;
    c->f34C = v == 0 ? 1 : v == 1 ? 0 : (u16)nx();
    v = nx() % 3u;
    c->flg = v == 0 ? 0x08000000u : v == 1 ? 0 : (nx_pair());
    c->turn = pick_turn();
    c->turn2 = pick_turn();
}

void functest_st04_St04_step_face_player_message(void) {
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
    ft_hook_Bearing_between_svec = h_bear;
    ft_gen_hook = h_gen;
    for (i = 0; i < sizeof lits / sizeof lits[0]; i++) {
        char name[32];

        snprintf(name, sizeof name, "row %u", i);
        gen_case(&c, &lits[i]);
        FT_CHECK(sf_run(name, &c, seen));
    }
    for (i = 0; i < 800; i++) {
        char name[32];

        /* a fresh pattern for the record the function touches: both values of every bit */
        for (k = 0; k < 0x400; k++)
            pat_ram[O_ARG + k] = (u8)nx();
        gen_case(&c, NULL);
        snprintf(name, sizeof name, "random %u", i);
        FT_CHECK(sf_run(name, &c, seen));
    }
    ft_hook_Bearing_step_yaw = NULL;
    ft_hook_Bearing_between_svec = NULL;
    ft_gen_hook = NULL;
    for (f = 1; f <= NFLAW; f++) {
        if (seen[f] < 3)
            fprintf(stderr, "st04 St04_step_face_player_message: the model-only control %u differs from the asm on %u cases\n", f, seen[f]);
        FT_CHECK(seen[f] >= 3);
    }
    memcpy(ps1ram, old_ram, PS1_RAM_SIZE);
    memcpy(g_scratch, old_scr, PS1_SCRATCH_SIZE);
    free(old_ram);
}
