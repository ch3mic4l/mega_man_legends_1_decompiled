/* DATA-OK: test fixtures, not game data. The hex literals are RAM offsets of the fixture, record offsets, masks and values derived by hand from the asm. */
/* Equivalence test of the FUNCTIONAL `Stg_enemy_shot_fly_aimed` of the st1a overlay (src/ovl/st1a/boss_and_shots.c; the C symbol of the PC build is st1a__Stg_enemy_shot_fly_aimed): the per-tick step of an effect
 * object. The asm (Stg_enemy_shot_fly_aimed.s of the matching build's split), in its order, on the record r (r+N = the byte offset N):
 *   - copies the four words r+0x1C..0x28 to r+0x34..0x40 and the eight bytes r+0x14..0x1B to r+0x2C..0x33 (lwl/lwr, swl/swr);
 *   - r+0xB := r+0xB - 1 (a byte); when the byte is 0 it calls Pool_defer_class60_free(r) and goes on at the hit section below, else:
 *   - v0 := r+0xA (a byte); v0 := (v0 == 6) ? 0 : v0 + 2; r+0xA := v0; r+0x96 := D_801330A4[v0 & 0xFF]; the state is read again; the halfword r+0x9A := (r+0x9A + 8) & 0x3F; r+0x97 := D_801330A5[state];
 *   - r+0x1C += (s16 r+0x44 + s16 r+0x4C) << 16; r+0x20 += s16 r+0x46 << 16; r+0x24 += (s16 r+0x48 + s16 r+0x50) << 16 (the last store sits in the delay slot of the call); Math_round_fixed_to_s16(r+0x1C, r+0x14);
 *   - the signed byte r+0xE: when it is 0 the trail effect is made, else it is counted down (stored) and the effect is made when the new byte is 0; the effect: Pool_take_small_effect() and, for a non-NULL fx,
 *     fx+0 := 1, fx+2 := 0xF, fx+3 := 4, fx+0xC := 0, the halfwords fx+0x1C / 0x1E / 0x20 := r+0x90 / 0x92 / 0x94, r+0xE := 2;
 *   - the halfwords r+0x90 / 0x92 / 0x94 := r+0x14 / 0x16 / 0x18 (the position the move just made);
 *   - the hit section, always: Contact_probe_actor(r); when it returns nonzero or the word r+0x9C has bit 0x02000000: r+0x8 := 4, r+0x96 := 0, r+0x97 := 0x40; else when r+0 & 1:
 *     Nearobj_append_single(r+0x14, lhu r+0x98 + 0x10, 0, 0xA000, lbu r+1, r+0x9C, (lb r+0xD) | 0x08000000, 0, 0x80); finally the word r+0x9C := 0.
 *
 * Every callee is a **recording double** (wraps.h; test doubles of pc_functest only): Math_round_fixed_to_s16 through the generic hook (FTG_30150), Pool_defer_class60_free through ft_hook_pool (FTP_18D8), Pool_take_small_effect
 * through ft_hook_debris (FTG_31618), Contact_probe_actor through ft_hook_Contact_probe_actor (wraps.c, added with this test) and Nearobj_append_single through ft_hook_Nearobj_append_single. A double logs one entry at its call: the
 * callee, its arguments (a pointer as the RAM offset it points to) and a snapshot of the record (0xA0 bytes), then applies the case's scripted effect (Math_round_fixed_to_s16 writes the case's three position
 * halfwords at r+0x14; Pool_take_small_effect returns the case's fx record or NULL; Contact_probe_actor returns the case's value).
 *
 * Expectations. (1) `lits`: literal rows written by hand: the start image, the expected call list and the expected stores as numbers; the expected complete image is the start image plus those stores and
 * must equal the C's result byte for byte (so must the asm model's). (2) `model()`: the asm above on the same start image, called with the same doubles; the C's call log (with the record snapshots, so
 * the order of the stores against the calls) and its whole image (RAM and scratchpad) must equal the model's. Model-only controls: each flawed copy of the model must differ from the asm model on at
 * least three random cases (the controls are listed in FLAW_NAME). Placements: the record at three RAM offsets (one not 8-aligned). */
#include "functest.h"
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

void st1a__Stg_enemy_shot_fly_aimed(StgRec *record);

#define TAB4 0x001330A4u /* D_801330A4 */
#define TAB5 0x001330A5u /* D_801330A5 */
#define TAB_LEN 16u
#define FX 0x001F1000u
#define SZ_R 0xA0u
#define FX_LEN 0x24u
#define MAXCALL 6

enum { K_END = 1, K_MOVE, K_ALLOC, K_HIT, K_FX };

typedef struct {
    int kind;
    long long v[9];
    u8 rec[SZ_R];
} Call;

typedef struct {
    u32 n;
    Call c[MAXCALL];
} Log;

typedef struct {
    const char *name;
    u32 rec;        /* the record's RAM offset */
    u8 f00, f01, f08, state, f0B;
    s8 f0D;
    u8 f0E;
    u16 pos[4];     /* +0x14..0x1B (the fourth is copied with the others) */
    u32 fix[4];     /* +0x1C..0x28 */
    s16 v44, v46, v48, v4C, v50;
    u16 prev[3];    /* +0x90, +0x92, +0x94 */
    u8 b96, b97;
    u16 h98, h9A;
    u32 w9C;
    u8 tab[TAB_LEN];
    u16 after[3];   /* what Math_round_fixed_to_s16 leaves in the position */
    u32 fx;         /* Pool_take_small_effect's result: a RAM offset, 0 for NULL */
    s32 hit;        /* Contact_probe_actor's result */
} Case;

typedef struct {
    int kind;
    long long v[9];
    u32 nv;
} Ex;
typedef unsigned long long U64;
typedef struct {
    u32 off, len;
    U64 val;
    int rel; /* 1: relative to the record, 0: absolute RAM offset */
} St;
typedef struct {
    Case cs;
    u32 nex;
    Ex ex[MAXCALL];
    u32 nst;
    St st[28];
} Lit;

static u8 pat_ram[PS1_RAM_SIZE], init_ram[PS1_RAM_SIZE], m_ram[PS1_RAM_SIZE], exp_ram[PS1_RAM_SIZE];
static u8 init_scr[PS1_SCRATCH_SIZE];
static Log c_log, m_log;
static const Case *cur;
static Log *curlog;

/* -- the image ------------------------------------------------------------------------------------------------------------- */
static u32 rd8(u32 off) { return ps1ram[off]; }
static s32 rds8(u32 off) { return (s8)ps1ram[off]; }
static u32 rd16(u32 off) { return ps1ram[off] | (u32)ps1ram[off + 1] << 8; }
static s32 rds16(u32 off) { return (s16)rd16(off); }
static u32 rd32(u32 off) { return rd16(off) | rd16(off + 2) << 16; }
static void wr8(u32 off, u32 v) { ps1ram[off] = (u8)v; }
static void wr16(u32 off, u32 v) { wr8(off, v); wr8(off + 1, v >> 8); }
static void wr32(u32 off, u32 v) { wr16(off, v); wr16(off + 2, v >> 16); }

/* -- the doubles ------------------------------------------------------------------------------------------------------------ */
static void log_call(int kind, const long long *args, u32 n) {
    Call *c;

    FT_CHECK(curlog->n < MAXCALL);
    if (curlog->n >= MAXCALL)
        return;
    c = &curlog->c[curlog->n++];
    memset(c, 0, sizeof *c);
    c->kind = kind;
    if (n != 0)
        memcpy(c->v, args, n * sizeof args[0]);
    memcpy(c->rec, ps1ram + cur->rec, SZ_R);
}

static u32 off_of(long long host) { return (u32)((u8 *)(intptr_t)host - ps1ram); }

static void d_end(u32 rec) {
    long long a[1] = {rec};

    log_call(K_END, a, 1);
}
static void d_move(u32 fix, u32 pos) {
    long long a[2] = {fix, pos};

    log_call(K_MOVE, a, 2);
    wr16(pos, cur->after[0]);
    wr16(pos + 2, cur->after[1]);
    wr16(pos + 4, cur->after[2]);
}
static u32 d_alloc(void) {
    log_call(K_ALLOC, NULL, 0);
    return cur->fx;
}
static s32 d_hit(u32 rec) {
    long long a[1] = {rec};

    log_call(K_HIT, a, 1);
    return cur->hit;
}
static void d_fx(u32 pos, s32 b, s32 c, s32 d, s32 e, u32 f, s32 g, s32 h, s32 i) {
    long long a[9] = {pos, b, c, d, e, f, g, h, i};

    log_call(K_FX, a, 9);
}

static long long gen_hook(int kind, long long a, long long b, long long c) {
    (void)c;
    FT_CHECK(kind == FTG_30150);
    if (kind == FTG_30150)
        d_move(off_of(a), off_of(b));
    return 0;
}
static void pool_hook(int kind, long long a) {
    FT_CHECK(kind == FTP_18D8);
    if (kind == FTP_18D8)
        d_end(off_of(a));
}
static long long debris_hook(int kind, long long a, long long b, long long c) {
    u32 fx;

    (void)a;
    (void)b;
    (void)c;
    FT_CHECK(kind == FTG_31618);
    fx = d_alloc();
    return fx != 0 ? (long long)(intptr_t)(ps1ram + fx) : 0;
}
static s32 hit_hook(u8 *rec) { return d_hit((u32)(rec - ps1ram)); }
static s32 fx_hook(u8 *a, s32 b, s32 c, s32 d, s32 e, u8 *f, s32 g, s32 h, s32 i) {
    d_fx((u32)(a - ps1ram), b, c, d, e, (u32)(f - ps1ram), g, h, i);
    return 0;
}

/* -- the asm on the image; flaw 0 is the asm, 1.. the model-only controls ---------------------------------------------------- */
enum {
    F_NONE, F_NO_FIX2, F_POS2_WORD, F_TIMER_OLD, F_END_RETURNS, F_WRAP_GE6, F_STEP_1, F_TAB_SWAP, F_TAB_OLDSTATE, F_PHASE_1F, F_PHASE_4, F_NO_F4C, F_NO_F50, F_Y_F48,
    F_SHIFT8, F_MOVE_SWAP, F_NO_DEC, F_TRAIL_3, F_FX_KIND2, F_PREV_EARLY, F_PREV_Y_X, F_HIT_01, F_HIT_NO_BYTES, F_HIT_F08_3, F_F00_2, F_ARG_NO_10, F_ARG_D_UNSIGNED, F_ARG_F01_SIGNED,
    F_NO_CLEAR, F_STRAY, F_ARG_98, F_SET2_ALWAYS, F_TRAIL_NOZERO, F_NFLAW
};
static const char *const FLAW_NAME[F_NFLAW] = {
    "none", "fix2 not copied", "pos2 copied as one word", "timer tested before the decrement", "no hit section after the end", "state wrap at >= 6", "state step 1",
    "tables swapped", "tables indexed by the old state", "phase mask 0x1F", "phase step 4", "no f4C in x", "no f50 in z", "y velocity from f48", "shift 8", "move arguments swapped",
    "trail counter not counted down", "trail counter set to 3", "trail kind 2", "previous position before the effect", "previous y from x", "hit flag 0x01000000", "no 0x96 / 0x97 on a hit",
    "state 3 on a hit", "flag f00 & 2", "frame argument without + 0x10", "f0D zero-extended", "f01 sign-extended", "f9C not cleared", "stray RAM store", "address of +0x98 for +0x9C",
    "trail counter 2 even without an effect record", "trail counter 0 never spawns"};

static void model(const Case *cs, int fl) {
    u32 r = cs->rec, fx, v0, v1, a2, a3, t0;
    int ended = 0;

    cur = cs;
    if (fl != F_NO_FIX2) {
        u32 w0 = rd32(r + 0x1C), w1 = rd32(r + 0x20), w2 = rd32(r + 0x24), w3 = rd32(r + 0x28);

        wr32(r + 0x34, w0);
        wr32(r + 0x38, w1);
        wr32(r + 0x3C, w2);
        wr32(r + 0x40, w3);
    }
    {
        u32 lo = rd32(r + 0x14), hi = rd32(r + 0x18);

        wr32(r + 0x2C, lo);
        if (fl != F_POS2_WORD)
            wr32(r + 0x30, hi);
    }
    v0 = rd8(r + 0xB);
    if (fl == F_TIMER_OLD) {
        wr8(r + 0xB, v0 - 1);
        ended = v0 == 0;
    } else {
        v0 = v0 - 1;
        wr8(r + 0xB, v0);
        ended = (v0 & 0xFF) == 0;
    }
    if (ended) {
        d_end(r);
        if (fl == F_END_RETURNS)
            return;
    } else {
        v1 = rd8(r + 0xA);
        if (fl == F_WRAP_GE6)
            v0 = v1 >= 6 ? 0 : v1 + 2;
        else if (fl == F_STEP_1)
            v0 = v1 != 6 ? v1 + 1 : 0;
        else
            v0 = v1 != 6 ? v1 + 2 : 0;
        wr8(r + 0xA, v0);
        t0 = v1; /* the old state, for the control */
        v0 = rd8((fl == F_TAB_SWAP ? TAB5 : TAB4) + ((fl == F_TAB_OLDSTATE ? t0 : v0) & 0xFF));
        v1 = rd8(r + 0xA);
        a2 = (u32)rds16(r + 0x4C);
        a3 = (u32)rds16(r + 0x50);
        wr8(r + 0x96, v0);
        v0 = rd16(r + 0x9A);
        t0 = rd8((fl == F_TAB_SWAP ? TAB4 : TAB5) + v1);
        v1 = (u32)rds16(r + 0x44);
        v0 = (v0 + (fl == F_PHASE_4 ? 4 : 8)) & (fl == F_PHASE_1F ? 0x1Fu : 0x3Fu);
        if (fl != F_NO_F4C)
            v1 += a2;
        wr16(r + 0x9A, v0);
        v0 = rd32(r + 0x1C);
        a2 = (u32)rds16(fl == F_Y_F48 ? r + 0x48 : r + 0x46);
        v1 <<= fl == F_SHIFT8 ? 8 : 16;
        wr8(r + 0x97, t0);
        v0 += v1;
        a2 <<= 16;
        wr32(r + 0x1C, v0);
        v0 = rd32(r + 0x20);
        v1 = (u32)rds16(r + 0x48);
        v0 += a2;
        if (fl != F_NO_F50)
            v1 += a3;
        wr32(r + 0x20, v0);
        v0 = rd32(r + 0x24);
        v1 <<= 16;
        v0 += v1;
        wr32(r + 0x24, v0);
        if (fl == F_MOVE_SWAP)
            d_move(r + 0x14, r + 0x1C);
        else
            d_move(r + 0x1C, r + 0x14);
        if (fl == F_PREV_EARLY) {
            wr16(r + 0x90, rd16(r + 0x14));
            wr16(r + 0x92, rd16(r + 0x16));
            wr16(r + 0x94, rd16(r + 0x18));
        }
        v0 = (u32)rds8(r + 0xE);
        if (v0 != 0) {
            v0 = v0 - 1;
            if (fl != F_NO_DEC)
                wr8(r + 0xE, v0); /* the control tests the counted-down value but does not store it */
        } else if (fl == F_TRAIL_NOZERO) {
            v0 = 1;
        }
        if ((v0 << 24) == 0) {
            fx = d_alloc();
            if (fx != 0) {
                wr8(fx + 0, fl == F_FX_KIND2 ? 2 : 1);
                wr8(fx + 2, 0xF);
                wr8(fx + 3, 4);
                wr8(fx + 0xC, 0);
                wr16(fx + 0x1C, rd16(r + 0x90));
                wr16(fx + 0x1E, rd16(r + 0x92));
                wr16(fx + 0x20, rd16(r + 0x94));
                wr8(r + 0xE, fl == F_TRAIL_3 ? 3 : 2);
            } else if (fl == F_SET2_ALWAYS) {
                wr8(r + 0xE, 2);
            }
        }
        wr16(r + 0x90, rd16(r + 0x14));
        wr16(r + 0x92, rd16(fl == F_PREV_Y_X ? r + 0x14 : r + 0x16));
        wr16(r + 0x94, rd16(r + 0x18));
    }
    v0 = (u32)d_hit(r);
    if (v0 != 0 || (rd32(r + 0x9C) & (fl == F_HIT_01 ? 0x01000000u : 0x02000000u))) {
        wr8(r + 0x8, fl == F_HIT_F08_3 ? 3 : 4);
        if (fl != F_HIT_NO_BYTES) {
            wr8(r + 0x96, 0);
            wr8(r + 0x97, 0x40);
        }
    } else if (rd8(r + 0) & (fl == F_F00_2 ? 2u : 1u)) {
        d_fx(r + 0x14, (s32)rd16(r + 0x98) + (fl == F_ARG_NO_10 ? 0 : 0x10), 0, 0xA000, fl == F_ARG_F01_SIGNED ? rds8(r + 1) : (s32)rd8(r + 1), r + (fl == F_ARG_98 ? 0x98 : 0x9C),
             (fl == F_ARG_D_UNSIGNED ? (s32)rd8(r + 0xD) : rds8(r + 0xD)) | 0x08000000, 0, 0x80);
    }
    if (fl != F_NO_CLEAR)
        wr32(r + 0x9C, 0);
    if (fl == F_STRAY)
        wr8(r + 0x7F, 0x55);
}

/* -- the start image ---------------------------------------------------------------------------------------------------------- */
static void setup(const Case *cs) {
    u32 r = cs->rec, i;

    memcpy(ps1ram, pat_ram, PS1_RAM_SIZE);
    memset(g_scratch, 0x6B, PS1_SCRATCH_SIZE);
    wr8(r + 0, cs->f00);
    wr8(r + 1, cs->f01);
    wr8(r + 8, cs->f08);
    wr8(r + 0xA, cs->state);
    wr8(r + 0xB, cs->f0B);
    wr8(r + 0xD, (u8)cs->f0D);
    wr8(r + 0xE, cs->f0E);
    for (i = 0; i < 4; i++) {
        wr16(r + 0x14 + 2 * i, cs->pos[i]);
        wr32(r + 0x1C + 4 * i, cs->fix[i]);
    }
    wr16(r + 0x44, (u16)cs->v44);
    wr16(r + 0x46, (u16)cs->v46);
    wr16(r + 0x48, (u16)cs->v48);
    wr16(r + 0x4C, (u16)cs->v4C);
    wr16(r + 0x50, (u16)cs->v50);
    for (i = 0; i < 3; i++)
        wr16(r + 0x90 + 2 * i, cs->prev[i]);
    wr8(r + 0x96, cs->b96);
    wr8(r + 0x97, cs->b97);
    wr16(r + 0x98, cs->h98);
    wr16(r + 0x9A, cs->h9A);
    wr32(r + 0x9C, cs->w9C);
    for (i = 0; i < TAB_LEN; i++)
        wr8(TAB4 + i, cs->tab[i]);
}

static int log_eq(const Log *a, const Log *b) {
    u32 i;

    if (a->n != b->n)
        return 0;
    for (i = 0; i < a->n; i++)
        if (a->c[i].kind != b->c[i].kind || memcmp(a->c[i].v, b->c[i].v, sizeof a->c[i].v) != 0 || memcmp(a->c[i].rec, b->c[i].rec, SZ_R) != 0)
            return 0;
    return 1;
}

static int same_log(const char *what, const Log *a, const Log *b) {
    u32 i;

    if (a->n != b->n) {
        fprintf(stderr, "st1a Stg_enemy_shot_fly_aimed(%s): %u calls, %u expected\n", what, a->n, b->n);
        return 0;
    }
    for (i = 0; i < a->n; i++) {
        if (a->c[i].kind != b->c[i].kind || memcmp(a->c[i].v, b->c[i].v, sizeof a->c[i].v) != 0) {
            fprintf(stderr, "st1a Stg_enemy_shot_fly_aimed(%s): call %u differs (kind %d / %d)\n", what, i, a->c[i].kind, b->c[i].kind);
            return 0;
        }
        if (memcmp(a->c[i].rec, b->c[i].rec, SZ_R) != 0) {
            u32 k;

            for (k = 0; k < SZ_R && a->c[i].rec[k] == b->c[i].rec[k]; k++)
                ;
            fprintf(stderr, "st1a Stg_enemy_shot_fly_aimed(%s): call %u sees a different record, first byte +0x%X (%02X, model %02X)\n", what, i, k, a->c[i].rec[k], b->c[i].rec[k]);
            return 0;
        }
    }
    return 1;
}

static void first_diff(const char *what, const char *who, const u8 *a, const u8 *b) {
    u32 k;

    for (k = 0; k < PS1_RAM_SIZE && a[k] == b[k]; k++)
        ;
    fprintf(stderr, "st1a Stg_enemy_shot_fly_aimed(%s): %s differs from the expectation at RAM 0x%X (%02X, expected %02X)\n", what, who, k, a[k], b[k]);
}

/* runs the model (flaw 0) and the C on the case; `lit` (or NULL) adds the hand-written expectation */
static int run(const Case *cs, const Lit *lit, unsigned seen[F_NFLAW]) {
    int ok = 1;
    unsigned f;

    setup(cs);
    memcpy(init_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(init_scr, g_scratch, PS1_SCRATCH_SIZE);
    /* the model */
    memset(&m_log, 0, sizeof m_log);
    curlog = &m_log;
    model(cs, 0);
    memcpy(m_ram, ps1ram, PS1_RAM_SIZE);
    /* the C */
    memcpy(ps1ram, init_ram, PS1_RAM_SIZE);
    memset(&c_log, 0, sizeof c_log);
    curlog = &c_log;
    cur = cs;
    ft_gen_hook = gen_hook;
    ft_hook_pool = pool_hook;
    ft_hook_debris = debris_hook;
    ft_hook_Contact_probe_actor = hit_hook;
    ft_hook_Nearobj_append_single = fx_hook;
    st1a__Stg_enemy_shot_fly_aimed((StgRec *)(ps1ram + cs->rec));
    ft_gen_hook = NULL;
    ft_hook_pool = NULL;
    ft_hook_debris = NULL;
    ft_hook_Contact_probe_actor = NULL;
    ft_hook_Nearobj_append_single = NULL;
    if (!same_log(cs->name, &c_log, &m_log))
        ok = 0;
    if (memcmp(ps1ram, m_ram, PS1_RAM_SIZE) != 0) {
        first_diff(cs->name, "the C's image", ps1ram, m_ram);
        ok = 0;
    }
    if (memcmp(g_scratch, init_scr, PS1_SCRATCH_SIZE) != 0) {
        fprintf(stderr, "st1a Stg_enemy_shot_fly_aimed(%s): the scratchpad changed\n", cs->name);
        ok = 0;
    }
    if (lit != NULL) {
        u32 i, k;

        /* the hand-written call list */
        if (c_log.n != lit->nex) {
            fprintf(stderr, "st1a Stg_enemy_shot_fly_aimed(%s): %u calls, the row has %u\n", cs->name, c_log.n, lit->nex);
            ok = 0;
        }
        for (i = 0; i < c_log.n && i < lit->nex; i++) {
            if (c_log.c[i].kind != lit->ex[i].kind || memcmp(c_log.c[i].v, lit->ex[i].v, lit->ex[i].nv * sizeof(long long)) != 0) {
                fprintf(stderr, "st1a Stg_enemy_shot_fly_aimed(%s): call %u differs from the row (kind %d, row %d)\n", cs->name, i, c_log.c[i].kind, lit->ex[i].kind);
                ok = 0;
            }
        }
        /* the hand-written stores on the start image */
        memcpy(exp_ram, init_ram, PS1_RAM_SIZE);
        for (i = 0; i < lit->nst; i++) {
            const St *s = &lit->st[i];
            u32 base = (s->rel ? cs->rec : 0) + s->off;

            for (k = 0; k < s->len; k++)
                exp_ram[base + k] = (u8)(s->val >> (8 * k));
        }
        if (memcmp(ps1ram, exp_ram, PS1_RAM_SIZE) != 0) {
            first_diff(cs->name, "the C's image", ps1ram, exp_ram);
            ok = 0;
        }
        if (memcmp(m_ram, exp_ram, PS1_RAM_SIZE) != 0) {
            first_diff(cs->name, "the model's image", m_ram, exp_ram);
            ok = 0;
        }
    }
    /* the model-only controls */
    if (seen != NULL) {
        for (f = 1; f < F_NFLAW; f++) {
            memcpy(ps1ram + cs->rec, init_ram + cs->rec, SZ_R);
            memcpy(ps1ram + FX, init_ram + FX, FX_LEN);
            memset(&c_log, 0, sizeof c_log);
            curlog = &c_log;
            model(cs, (int)f);
            if (memcmp(ps1ram + cs->rec, m_ram + cs->rec, SZ_R) != 0 || memcmp(ps1ram + FX, m_ram + FX, FX_LEN) != 0 || !log_eq(&c_log, &m_log))
                seen[f]++;
        }
    }
    return ok;
}

/* -- the literal rows ---------------------------------------------------------------------------------------------------------- */
#define REC0 0x001F0000u
#define R(o, l, v) {(o), (l), (v), 1}
#define A(o, l, v) {(o), (l), (v), 0}
#define TAB_A0 {0xA0, 0xA1, 0xA2, 0xA3, 0xA4, 0xA5, 0xA6, 0xA7, 0xA8, 0xA9, 0xAA, 0xAB, 0xAC, 0xAD, 0xAE, 0xAF}

/* The expected values are worked out by hand from the description in the header: the tables read D_801330A4[i] = 0xA0 + i and D_801330A5[i] = 0xA1 + i. */
static const Lit lits[] = {
    /* a plain tick: state 2 -> 4, the tables' entries 4, the phase 0x3C + 8 = 0x44 & 0x3F = 4, the velocity added to the fixed-point position (x: (0x10 + 0x20) << 16; y: -1 << 16 wraps to
     * 0x00010000; z: (0x100 + 0x200) << 16), the move's result stored in the position and the previous position, the trail counter 5 -> 4 (no effect), no hit and no frame flag */
    {{"tick", REC0, 0, 0x12, 1, 2, 5, 3, 5, {0x0100, 0x0200, 0x0300, 0x0400}, {0x00010000, 0x00020000, 0x00030000, 0x00040000}, 0x10, -1, 0x100, 0x20, 0x200, {0x1111, 0x2222, 0x3333}, 0xEE, 0xEF,
      0x20, 0x3C, 0, TAB_A0, {0x0111, 0x0222, 0x0333}, 0, 0},
     2, {{K_MOVE, {REC0 + 0x1C, REC0 + 0x14}, 2}, {K_HIT, {REC0}, 1}},
     17, {R(0x34, 4, 0x00010000), R(0x38, 4, 0x00020000), R(0x3C, 4, 0x00030000), R(0x40, 4, 0x00040000), R(0x2C, 8, 0x0400030002000100ull), R(0x0B, 1, 4), R(0x0A, 1, 4),
          R(0x96, 1, 0xA4), R(0x97, 1, 0xA5), R(0x9A, 2, 4), R(0x1C, 4, 0x00310000), R(0x20, 4, 0x00010000), R(0x24, 4, 0x03030000), R(0x14, 6, 0x033302220111ull), R(0x0E, 1, 4),
          R(0x90, 6, 0x033302220111ull), R(0x9C, 4, 0)}},
    /* the timer runs out (1 -> 0): Pool_defer_class60_free, then the hit section alone (Contact_probe_actor returns 1): the state 4, the bytes 0 / 0x40, no frame effect although f00 & 1; f9C is cleared */
    {{"end", REC0, 1, 0x34, 9, 4, 1, 1, 7, {0x0100, 0x0200, 0x0300, 0x0400}, {0x00010000, 0x00020000, 0x00030000, 0x00040000}, 1, 2, 3, 4, 5, {0x1111, 0x2222, 0x3333}, 0xEE, 0xEF,
      0x20, 0x3C, 5, TAB_A0, {0x0111, 0x0222, 0x0333}, 0, 1},
     2, {{K_END, {REC0}, 1}, {K_HIT, {REC0}, 1}},
     10, {R(0x34, 4, 0x00010000), R(0x38, 4, 0x00020000), R(0x3C, 4, 0x00030000), R(0x40, 4, 0x00040000), R(0x2C, 8, 0x0400030002000100ull), R(0x0B, 1, 0), R(0x08, 1, 4),
          R(0x96, 1, 0), R(0x97, 1, 0x40), R(0x9C, 4, 0)}},
    /* the state 6 wraps to 0, the trail counter 0 makes the effect at once (fx at 0x1F1000: kind 1, +2 = 0xF, +3 = 4, +0xC = 0, the halfwords the previous position held), the counter becomes
     * 2, the phase 0x3F + 8 = 0x47 & 0x3F = 7, no hit: the frame effect with f01 = 0x85, lhu 0xFFF0 + 0x10 = 0x10000, f0D = 0x12 -> 0x08000012 */
    {{"trail", REC0, 1, 0x85, 1, 6, 2, 0x12, 0, {0x0100, 0x0200, 0x0300, 0x0400}, {0x00010000, 0x00020000, 0x00030000, 0x00040000}, 0, 0, 0, 0, 0, {0x1111, 0x2222, 0x3333}, 0xEE, 0xEF,
      0xFFF0, 0x3F, 0, TAB_A0, {0x0111, 0x0222, 0x0333}, FX, 0},
     4, {{K_MOVE, {REC0 + 0x1C, REC0 + 0x14}, 2}, {K_ALLOC, {0}, 0}, {K_HIT, {REC0}, 1}, {K_FX, {REC0 + 0x14, 0x10000, 0, 0xA000, 0x85, REC0 + 0x9C, 0x08000012, 0, 0x80}, 9}},
     19, {R(0x34, 4, 0x00010000), R(0x38, 4, 0x00020000), R(0x3C, 4, 0x00030000), R(0x40, 4, 0x00040000), R(0x2C, 8, 0x0400030002000100ull), R(0x0B, 1, 1), R(0x0A, 1, 0),
          R(0x96, 1, 0xA0), R(0x97, 1, 0xA1), R(0x9A, 2, 7), R(0x14, 6, 0x033302220111ull), A(FX + 0, 1, 1), A(FX + 2, 1, 0xF), A(FX + 3, 1, 4), A(FX + 0xC, 1, 0),
          A(FX + 0x1C, 6, 0x333322221111ull), R(0x0E, 1, 2), R(0x90, 6, 0x033302220111ull), R(0x9C, 4, 0)}},
    /* the timer 0 wraps to 0xFF (no end); the state 3 -> 5; negative velocities (x: -0xD0 << 16 added to 0x00500000 gives 0xFF800000; y: 0x4000 << 16 onto 0x00020000; z: (-0x100 - 0x200) << 16 = 0xFD000000
     * onto 0x30000000 wraps to 0x2D000000); the trail counter 1 -> 0 makes the effect, which gets no record (NULL): the counter stays 0; the flag
     * 0x02000000 of f9C is a hit by itself (Contact_probe_actor returns 0): state 4, 0 / 0x40 over the table bytes */
    {{"flag", REC0, 1, 0x01, 1, 3, 0, -2, 1, {0x0100, 0x0200, 0x0300, 0x0400}, {0x00500000, 0x00020000, 0x30000000, 0x00040000}, -0x100, 0x4000, -0x100, 0x30, -0x200, {0x1111, 0x2222, 0x3333}, 0xEE, 0xEF,
      0x20, 0, 0x02000005, TAB_A0, {0x0111, 0x0222, 0x0333}, 0, 0},
     3, {{K_MOVE, {REC0 + 0x1C, REC0 + 0x14}, 2}, {K_ALLOC, {0}, 0}, {K_HIT, {REC0}, 1}},
     18, {R(0x34, 4, 0x00500000), R(0x38, 4, 0x00020000), R(0x3C, 4, 0x30000000), R(0x40, 4, 0x00040000), R(0x2C, 8, 0x0400030002000100ull), R(0x0B, 1, 0xFF), R(0x0A, 1, 5),
          R(0x9A, 2, 8), R(0x1C, 4, 0xFF800000), R(0x20, 4, 0x40020000), R(0x24, 4, 0x2D000000), R(0x14, 6, 0x033302220111ull), R(0x0E, 1, 0), R(0x90, 6, 0x033302220111ull),
          R(0x08, 1, 4), R(0x96, 1, 0), R(0x97, 1, 0x40), R(0x9C, 4, 0)}},
    /* the state byte 0xFF is not 6: 0xFF + 2 = 0x101 is stored as the byte 1 and indexes the tables (A4[1] = 0xA1, A5[1] = 0xA2); the signed counter 0x80 = -128 counts down to 0x7F (no effect);
     * the frame effect with f01 = 0xF0 (unsigned), lhu 5 + 0x10 = 0x15 and f0D = -2 (signed: -2 | 0x08000000 = -2) */
    {{"wrap", REC0, 3, 0xF0, 1, 0xFF, 3, -2, 0x80, {0x0100, 0x0200, 0x0300, 0x0400}, {0x00010000, 0x00020000, 0x00030000, 0x00040000}, 0, 0, 0, 0, 0, {0x1111, 0x2222, 0x3333}, 0xEE, 0xEF,
      5, 0x39, 0x00FFFFFF, TAB_A0, {0x0111, 0x0222, 0x0333}, 0, 0},
     3, {{K_MOVE, {REC0 + 0x1C, REC0 + 0x14}, 2}, {K_HIT, {REC0}, 1}, {K_FX, {REC0 + 0x14, 0x15, 0, 0xA000, 0xF0, REC0 + 0x9C, -2, 0, 0x80}, 9}},
     14, {R(0x34, 4, 0x00010000), R(0x38, 4, 0x00020000), R(0x3C, 4, 0x00030000), R(0x40, 4, 0x00040000), R(0x2C, 8, 0x0400030002000100ull), R(0x0B, 1, 2), R(0x0A, 1, 1),
          R(0x96, 1, 0xA1), R(0x97, 1, 0xA2), R(0x9A, 2, 1), R(0x14, 6, 0x033302220111ull), R(0x0E, 1, 0x7F), R(0x90, 6, 0x033302220111ull), R(0x9C, 4, 0)}},
};

/* -- the random cases ---------------------------------------------------------------------------------------------------------- */
static u32 rng_state = 0x11FFACu;
static u32 rng(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}

static void random_case(Case *cs, u32 n) {
    static const u32 recs[3] = {0x001F0000u, 0x001E0004u, 0x00180100u};
    static const u8 states[5] = {0, 2, 4, 6, 0};
    static const u8 timers[4] = {0, 1, 2, 0};
    static const u8 trails[6] = {0, 1, 2, 0x80, 0x81, 0};
    static const u32 w9c[4] = {0, 0x02000000u, 0, 0x02000000u};
    u32 i;

    memset(cs, 0, sizeof *cs);
    cs->name = "random";
    cs->rec = recs[n % 3];
    cs->f00 = (u8)rng();
    cs->f01 = (u8)rng();
    cs->f08 = (u8)rng();
    cs->state = rng() % 3 == 0 ? (u8)rng() : states[rng() % 5];
    cs->f0B = rng() % 3 == 0 ? (u8)rng() : timers[rng() % 4];
    cs->f0D = (s8)rng();
    cs->f0E = rng() % 3 == 0 ? (u8)rng() : trails[rng() % 6];
    for (i = 0; i < 4; i++) {
        cs->pos[i] = (u16)rng();
        cs->fix[i] = rng();
    }
    if (rng() % 4 != 0) {
        cs->v44 = (s16)rng();
        cs->v46 = (s16)rng();
        cs->v48 = (s16)rng();
        cs->v4C = (s16)rng();
        cs->v50 = (s16)rng();
    }
    for (i = 0; i < 3; i++) {
        cs->prev[i] = (u16)rng();
        cs->after[i] = (u16)rng();
    }
    cs->b96 = (u8)rng();
    cs->b97 = (u8)rng();
    cs->h98 = (u16)rng();
    cs->h9A = (u16)rng();
    cs->w9C = rng() % 3 == 0 ? rng() : w9c[rng() % 4];
    for (i = 0; i < TAB_LEN; i++)
        cs->tab[i] = (u8)rng();
    cs->fx = rng() % 3 == 0 ? 0 : FX;
    cs->hit = rng() % 4 == 0 ? (s32)(rng() | 1u) : 0;
}

void functest_st1a_Stg_enemy_shot_fly_aimed(void) {
    u8 *old_ram = malloc(PS1_RAM_SIZE);
    u8 old_scr[PS1_SCRATCH_SIZE];
    FtGenHook *old_gen = ft_gen_hook;
    unsigned i, f, seen[F_NFLAW] = {0};
    u32 k;

    FT_CHECK(old_ram != NULL);
    if (old_ram == NULL)
        return;
    memcpy(old_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(old_scr, g_scratch, PS1_SCRATCH_SIZE);
    for (k = 0; k < PS1_RAM_SIZE; k++)
        pat_ram[k] = (u8)((k * 131u + 7u) >> 3);
    for (i = 0; i < sizeof lits / sizeof lits[0]; i++)
        FT_CHECK(run(&lits[i].cs, &lits[i], NULL));
    for (i = 0; i < 1500; i++) {
        Case cs;

        random_case(&cs, i);
        FT_CHECK(run(&cs, NULL, seen));
    }
    /* the controls also run on the literal rows (a row alone may be the only one to show a flaw) */
    for (i = 0; i < sizeof lits / sizeof lits[0]; i++)
        FT_CHECK(run(&lits[i].cs, NULL, seen));
    for (f = 1; f < F_NFLAW; f++) {
        if (seen[f] < 3)
            fprintf(stderr, "st1a Stg_enemy_shot_fly_aimed: the model-only control \"%s\" differs from the asm on %u cases\n", FLAW_NAME[f], seen[f]);
        FT_CHECK(seen[f] >= 3);
    }
    ft_gen_hook = old_gen;
    memcpy(ps1ram, old_ram, PS1_RAM_SIZE);
    memcpy(g_scratch, old_scr, PS1_SCRATCH_SIZE);
    free(old_ram);
}
