/* DATA-OK: test fixtures, not game data. The hex literals are record offsets and values derived by hand from the asm. */
/* Equivalence test of `Stg_timed_turn_to_player` of the st09 overlay (st09 0x801110E8, was `func_801110E8`; MATCHING now, FUNCTIONAL when this test was written) (src/ovl/st09/ground_objects.c; the C symbol of the PC build is st09__Stg_timed_turn_to_player): a two-state turn of an actor record towards the player.
 * The asm (st09 func_801110E8, the split's func_801110E8.s before its C matched, 304 bytes), in order, s0 = the record, s1 = the sub-record at +0x4E0:
 *   - state (byte +0xA): 0 runs the first block and falls into the second, 1 runs the second block, any other value returns at once;
 *   - first block: byte +0xA = 1, byte +0xAC = 3; r = Bearing_step_yaw(rec + 0x14, Player_work_pos, lh +0x56, 0x800); halfword +0x4E4 = 0xC, halfword +0x4E8 = 0;
 *     t = (s16)(r / 12) (the multiply by 0x2AAAAAAB, rounded towards zero); halfword +0x66 = |t| (negu on the sign-extended value);
 *   - second block: halfword +0x4E4 = (lhu +0x4E4) - 1; when the new value, taken as a signed halfword, is <= 0: halfword +0x4E0 |= 1;
 *     r = Bearing_step_yaw(rec + 0x14, Player_work_pos, lh +0x56, lh +0x66); halfword +0x56 = (lhu +0x56 read AFTER the call, + r) & 0xFFF;
 *     when byte +0xA4 has bit 0: Sound_queue_command_at(0xC8, rec + 0x14).
 *
 * Expectations. (1) `model()`: the asm above in its order on an image of ps1ram, Bearing_step_yaw and Sound_queue_command_at as **recording doubles** (wraps.h: ft_hook_Bearing_step_yaw, ft_hook_Sound_queue_command_at;
 * test doubles of pc_functest only): one log record per call (arguments as RAM offsets and values, a snapshot of the record at the call); the turn double returns the case's value (one per call) and may
 * overwrite +0x56 on every call (to show the halfword is read after the call). The C's call log and the whole of ps1ram must equal the model's. (2) By construction (independent of the model):
 * literal rows of the division, the absolute value, the counter and the flag. Model-only controls (each must differ from the asm model on at least three cases): the divisor 6, no absolute value,
 * the counter started at 0xB, +0x4E8 set to 1, the test "< 0", the unsigned test, +0x56 read before the call, mask 0x7FF, the sound test inverted, the sound id 0xC9, no fall-through from state 0,
 * state 2 running the second block, the base argument zero-extended, +0xAC set to 2, flag 2 instead of 1, no halfword cast of the quotient, the sound position rec + 0x10. */
#include "functest.h"
#include "wraps.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"
#include "ovl/stgrec.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void st09__Stg_timed_turn_to_player(StgRec *rec);

#define REC 0x001F0000u /* the record */
#define SZ_R 0x600u
#define TURN_B 0x000B51C4u /* Player_work_pos as an offset into ps1ram */
#define NFLAW 17
#define MAXCALL 4

typedef struct {
    long long v[5]; /* kind (1 turn, 2 sound), then the arguments */
    u8 rec[SZ_R];
} Call;
typedef struct {
    int n;
    Call c[MAXCALL];
} Log;

static Log mlog, clog;
static u8 pat_ram[PS1_RAM_SIZE], keep_ram[PS1_RAM_SIZE], img[PS1_RAM_SIZE], alt[PS1_RAM_SIZE];
static u8 keep_scr[PS1_SCRATCH_SIZE];
static s32 cur_ret[2];
static int cur_scr; /* -1: the turn calls leave +0x56 alone, else the halfword each one writes there */
static int turn_calls;

static u32 rd16(const u8 *p) { u16 h; memcpy(&h, p, 2); return h; }
static void wr16(u8 *p, u32 v) { u16 h = (u16)v; memcpy(p, &h, 2); }

static u32 hoff(const void *p) {
    const u8 *b = (const u8 *)p;

    return (b >= ps1ram && b < ps1ram + PS1_RAM_SIZE) ? (u32)(b - ps1ram) : 0xFFFFFFFFu;
}

static void log_call(Log *l, const u8 *ram, long long k, long long a, long long b, long long c, long long d) {
    if (l->n < MAXCALL) {
        Call *r = &l->c[l->n];

        memset(r, 0, sizeof *r);
        r->v[0] = k;
        r->v[1] = a;
        r->v[2] = b;
        r->v[3] = c;
        r->v[4] = d;
        memcpy(r->rec, ram + REC, SZ_R);
    }
    l->n++;
}

/* the C's callees */
static s32 h_turn(SVECTOR *a, SVECTOR *b, s16 base, s32 lim) {
    int i = turn_calls++;

    log_call(&clog, ps1ram, 1, hoff(a), hoff(b), base, lim);
    if (cur_scr >= 0)
        wr16(ps1ram + REC + 0x56, (u32)cur_scr); /* PS1-layout */
    return cur_ret[i & 1];
}

static void h_sound(s16 id, void *pos) {
    log_call(&clog, ps1ram, 2, id, hoff(pos), 0, 0);
}

/* the asm on the image `im`; flaw 0 is the asm, 1.. the model-only controls */
static void model(u8 *im, Log *l, unsigned flaw) {
    u8 *r = im + REC;
    int tc = 0;
    u32 f56pre;
    s32 base, v;
    unsigned st = r[0xA]; /* PS1-layout */

    if (st != 0 && !(st == 1 || (flaw == 12 && st == 2)))
        return;
    if (st == 0) {
        s32 rv, q, t;

        r[0xA] = 1;                  /* PS1-layout */
        r[0xAC] = flaw == 14 ? 2 : 3; /* PS1-layout */
        base = (s16)rd16(r + 0x56);  /* PS1-layout */
        log_call(l, im, 1, REC + 0x14, TURN_B, flaw == 13 ? (long long)(u16)base : base, 0x800);
        rv = cur_ret[tc++ & 1];
        if (cur_scr >= 0)
            wr16(r + 0x56, (u32)cur_scr); /* PS1-layout */
        q = (s32)(((long long)rv * 0x2AAAAAAB) >> 32) >> 1;
        q -= rv >> 31;
        if (flaw == 1)
            q = rv / 6;
        t = flaw == 16 ? q : (s16)q;
        wr16(r + 0x4E4, flaw == 3 ? 0xB : 0xC); /* PS1-layout */
        wr16(r + 0x4E8, flaw == 4 ? 1 : 0);     /* PS1-layout */
        if (flaw != 2 && t < 0)
            t = -t;
        wr16(r + 0x66, (u32)t); /* PS1-layout */
        if (flaw == 11)
            return;
    }
    v = (s32)(rd16(r + 0x4E4) - 1u) & 0xFFFF; /* PS1-layout */
    wr16(r + 0x4E4, (u32)v);                  /* PS1-layout */
    /* PS1-layout: the actor record offsets +0x4E0, +0x56 and +0x66 of the next statements */
    if (flaw == 5 ? ((s16)v < 0) : flaw == 6 ? (v == 0) : ((s16)v <= 0))
        wr16(r + 0x4E0, rd16(r + 0x4E0) | (flaw == 15 ? 2u : 1u)); /* PS1-layout */
    f56pre = rd16(r + 0x56);                                       /* PS1-layout */
    log_call(l, im, 1, REC + 0x14, TURN_B, (s16)rd16(r + 0x56), (s16)rd16(r + 0x66)); /* PS1-layout */
    if (cur_scr >= 0)
        wr16(r + 0x56, (u32)cur_scr); /* PS1-layout */
    wr16(r + 0x56, ((flaw == 7 ? f56pre : rd16(r + 0x56)) + (u32)cur_ret[tc & 1]) & (flaw == 8 ? 0x7FFu : 0xFFFu)); /* PS1-layout */
    if (flaw == 9 ? !(r[0xA4] & 1) : (r[0xA4] & 1)) /* PS1-layout */
        log_call(l, im, 2, flaw == 10 ? 0xC9 : 0xC8, flaw == 17 ? REC + 0x10 : REC + 0x14, 0, 0);
}

typedef struct {
    u8 st, fa4;
    s32 ret0, ret1;
    int scr;
    u16 count, flags, f56;
    s16 f66;
} In;

static int run_case(const char *what, u32 seed, const In *in, unsigned seen[NFLAW + 2]) {
    int ok = 1;
    unsigned f;
    u32 k;

    memcpy(ps1ram, pat_ram, PS1_RAM_SIZE);
    for (k = 0; k < SZ_R; k++)
        ps1ram[REC + k] = (u8)((k * 29u + seed) >> 2);
    ps1ram[REC + 0xA] = in->st;           /* PS1-layout */
    ps1ram[REC + 0xA4] = in->fa4;         /* PS1-layout */
    wr16(ps1ram + REC + 0x4E4, in->count); /* PS1-layout */
    wr16(ps1ram + REC + 0x4E0, in->flags); /* PS1-layout */
    wr16(ps1ram + REC + 0x56, in->f56);    /* PS1-layout */
    wr16(ps1ram + REC + 0x66, (u32)in->f66); /* PS1-layout */
    memcpy(keep_ram, ps1ram, PS1_RAM_SIZE);
    memset(g_scratch, 0x6B, PS1_SCRATCH_SIZE);
    memcpy(keep_scr, g_scratch, PS1_SCRATCH_SIZE);
    cur_ret[0] = in->ret0;
    cur_ret[1] = in->ret1;
    cur_scr = in->scr;

    memcpy(img, keep_ram, PS1_RAM_SIZE);
    mlog.n = 0;
    model(img, &mlog, 0);

    clog.n = 0;
    turn_calls = 0;
    ft_hook_Bearing_step_yaw = h_turn;
    ft_hook_Sound_queue_command_at = h_sound;
    st09__Stg_timed_turn_to_player((StgRec *)(ps1ram + REC));
    ft_hook_Bearing_step_yaw = NULL;
    ft_hook_Sound_queue_command_at = NULL;

    if (clog.n != mlog.n || memcmp(clog.c, mlog.c, sizeof(Call) * (size_t)(mlog.n < MAXCALL ? mlog.n : MAXCALL)) != 0) {
        fprintf(stderr, "st09 Stg_timed_turn_to_player (%s): the call log differs (%d calls, model %d)\n", what, clog.n, mlog.n);
        ok = 0;
    }
    if (memcmp(ps1ram, img, PS1_RAM_SIZE) != 0) {
        for (k = 0; k < PS1_RAM_SIZE; k++)
            if (ps1ram[k] != img[k]) {
                fprintf(stderr, "st09 Stg_timed_turn_to_player (%s): first difference at ram 0x%X: got 0x%02X, want 0x%02X\n", what, k, ps1ram[k], img[k]);
                break;
            }
        ok = 0;
    }
    if (memcmp(keep_scr, g_scratch, PS1_SCRATCH_SIZE) != 0) {
        fprintf(stderr, "st09 Stg_timed_turn_to_player (%s): a scratchpad store\n", what);
        ok = 0;
    }

    if (seen)
        for (f = 1; f <= NFLAW; f++) {
            Log al;

            al.n = 0;
            memcpy(alt, keep_ram, PS1_RAM_SIZE);
            model(alt, &al, f);
            if (memcmp(alt, img, PS1_RAM_SIZE) != 0 || al.n != mlog.n || memcmp(al.c, mlog.c, sizeof(Call) * (size_t)(mlog.n < MAXCALL ? mlog.n : MAXCALL)) != 0)
                seen[f]++;
        }
    return ok;
}

/* written by hand from the description above */
typedef struct {
    In in;
    u8 ost;
    u16 ocount, oflags, o56;
    s16 of66;
    int ncalls;
} Lit;

#define NS (-1)
static const Lit lits[] = {
    /* st, fa4, ret0, ret1, scr, count, flags, f56, f66 */
    {{0, 0, 120, 0, NS, 0x77, 0, 0x100, 0x55}, 1, 0xB, 0, 0x100, 10, 2},      /* 120 / 12 = 10; counter 0xC, then 0xB; no flag */
    {{0, 0, -120, 0, NS, 0x77, 0, 0x100, 0x55}, 1, 0xB, 0, 0x100, 10, 2},     /* the quotient is made positive */
    {{0, 0, -25, 0, NS, 0x77, 0, 0x100, 0x55}, 1, 0xB, 0, 0x100, 2, 2},      /* -25 / 12 rounds towards zero: -2 */
    {{0, 0, 11, 0, NS, 0x77, 0, 0x100, 0x55}, 1, 0xB, 0, 0x100, 0, 2},       /* 11 / 12 = 0 */
    {{0, 0, 0x7FFFFFFF, 0, NS, 0x77, 0, 0x100, 0x55}, 1, 0xB, 0, 0x100, 21846, 2}, /* 0x0AAAAAAA taken as a halfword is -21846, made positive */
    {{1, 0, 5, 0, NS, 1, 0, 0x100, 0x33}, 1, 0, 1, 0x105, 0x33, 1},          /* the counter reaches 0: the flag is set */
    {{1, 0, 5, 0, NS, 2, 0, 0x100, 0x33}, 1, 1, 0, 0x105, 0x33, 1},          /* 1 left: no flag */
    {{1, 0, 5, 0, NS, 0, 0, 0x100, 0x33}, 1, 0xFFFF, 1, 0x105, 0x33, 1},     /* -1 as a signed halfword: the flag */
    {{1, 0, 5, 0, 0x0200, 3, 0, 0x100, 0x33}, 1, 2, 0, 0x205, 0x33, 1},      /* +0x56 read after the call */
    {{1, 0, 0xFFF, 0, NS, 3, 0, 0x100, 0x33}, 1, 2, 0, 0x0FF, 0x33, 1},      /* masked to 12 bits */
    {{1, 1, 5, 0, NS, 3, 0, 0x100, 0x33}, 1, 2, 0, 0x105, 0x33, 2},          /* bit 0 of +0xA4: the sound */
    {{1, 0xFE, 5, 0, NS, 3, 0, 0x100, 0x33}, 1, 2, 0, 0x105, 0x33, 1},       /* other bits: none */
    {{2, 1, 7, 5, NS, 3, 0, 0x100, 0x33}, 2, 3, 0, 0x100, 0x33, 0},          /* another state: untouched, no calls */
};

static u32 rnd_next(u32 *s) {
    *s = *s * 1664525u + 1013904223u;
    return *s >> 8;
}

void functest_st09_Stg_timed_turn_to_player(void) {
    u8 *old_ram = malloc(PS1_RAM_SIZE);
    u8 old_scr[PS1_SCRATCH_SIZE];
    unsigned i, f, seen[NFLAW + 2] = {0};
    u32 k, s = 0x3C6EF35Fu;

    FT_CHECK(old_ram != NULL);
    memcpy(old_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(old_scr, g_scratch, PS1_SCRATCH_SIZE);
    for (k = 0; k < PS1_RAM_SIZE; k++)
        pat_ram[k] = (u8)((k * 131u + 7u) >> 3);
    for (i = 0; i < sizeof lits / sizeof lits[0]; i++) {
        char name[32];
        const u8 *r = ps1ram + REC;

        snprintf(name, sizeof name, "row %u", i);
        FT_CHECK(run_case(name, 0x40u + i, &lits[i].in, NULL));
        if (r[0xA] != lits[i].ost || rd16(r + 0x4E4) != lits[i].ocount || rd16(r + 0x4E0) != lits[i].oflags || rd16(r + 0x56) != lits[i].o56 || (s16)rd16(r + 0x66) != lits[i].of66 || mlog.n != lits[i].ncalls) { /* PS1-layout */
            fprintf(stderr, "st09 Stg_timed_turn_to_player (%s): by construction: state %u want %u, count %04X want %04X, flags %04X want %04X, f56 %04X want %04X, f66 %d want %d, calls %d want %d\n", name, /* PS1-layout */
                    /* PS1-layout: r +0xA, 0x4E4, 0x4E0, 0x56, 0x66 */
                    r[0xA], lits[i].ost, rd16(r + 0x4E4), lits[i].ocount, rd16(r + 0x4E0), lits[i].oflags, rd16(r + 0x56), lits[i].o56, (s16)rd16(r + 0x66), lits[i].of66, mlog.n, lits[i].ncalls); /* PS1-layout */
            FT_CHECK(0);
        }
    }
    for (i = 0; i < 4000; i++) {
        char name[32];
        In in;

#define NEXT() rnd_next(&s)
        {
            u32 pick = NEXT() % 8u;

            in.st = pick < 3 ? 0 : pick < 6 ? 1 : pick == 6 ? 2 : (u8)NEXT();
        }
        in.fa4 = (u8)NEXT();
        {
            u32 val = NEXT() << 4;
            u32 sh = NEXT() % 24u;

            in.ret0 = (s32)val >> sh;
        }
        {
            u32 val = NEXT() << 4;
            u32 sh = NEXT() % 24u;

            in.ret1 = (s32)val >> sh;
        }
        in.scr = NEXT() % 3u == 0 ? (int)(NEXT() & 0xFFFFu) : NS;
        {
            u32 pick = NEXT() % 6u;

            in.count = pick == 0 ? 0 : pick == 1 ? 1 : pick == 2 ? 2 : pick == 3 ? 0x8000 : (u16)NEXT();
        }
        in.flags = (u16)NEXT();
        in.f56 = (u16)NEXT();
        in.f66 = (s16)NEXT();
        snprintf(name, sizeof name, "random %u", i);
        FT_CHECK(run_case(name, (u32)NEXT(), &in, seen));
#undef NEXT
    }
    for (f = 1; f <= NFLAW; f++) {
        if (seen[f] < 3)
            fprintf(stderr, "st09 Stg_timed_turn_to_player: the model-only control %u differs from the asm on %u cases\n", f, seen[f]);
        FT_CHECK(seen[f] >= 3);
    }
    memcpy(ps1ram, old_ram, PS1_RAM_SIZE);
    memcpy(g_scratch, old_scr, PS1_SCRATCH_SIZE);
    free(old_ram);
}
