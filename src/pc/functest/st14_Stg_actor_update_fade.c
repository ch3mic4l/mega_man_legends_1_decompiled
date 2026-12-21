/* DATA-OK: test fixtures, not game data. The hex literals are record offsets and values derived by hand from the asm. */
/* Equivalence test of the former FUNCTIONAL, now MATCHING `Stg_actor_update_fade` (`func_8010A5F8`) of the st14 overlay (src/ovl/st14/interactive_and_patrol_actors.c; the C symbol of the PC build is st14__Stg_actor_update_fade): an actor's update, 340 bytes.
 * The asm (func_8010A5F8.s of the matching build's split), in order, s0 = the record:
 *   - when the signed byte at +0xA6 is 0: halfword +0x382 = 0x20 (stored in the delay slot of the call), then Stg_chase_player_timed(rec) (the same overlay's turn step);
 *   - when the byte at +3 is 2: the colour fade of Stg_actor_face_player_fade (0x8010AA10) (the bytes b0, b1, b2 at +0x64, +0x65, +0x66; halfword 0x15E = (b0 & 0x1F) | ((b1 & 0x1F) << 5) | ((b2 & 0x1F) << 10) | 0x8000;
 *     byte 0x66 = b2 + 1; when that byte (signed) >= 0x10: bit 15 cleared, byte 0x66 = 0x10, and when the signed byte at 0x64 is not 0x10: +0x64 += 4, +0x65 = b1 + 4);
 *   - when the signed byte at +0xA7 is -1: with +3 == 2: byte +9 = 8, byte +0xA = 0; else byte +0xCA &= 0xFD, halfword +0x44 = 0x50, byte +9 = 0, halfword +0x382 = 0x10, byte +0x386 = 0x3C,
 *     byte +0xCA |= 0x80, byte +0xCB = 0.
 *
 * Expectations. (1) `model()`: the asm above in its order on an image of ps1ram. Stg_chase_player_timed is not modelled again: both the C and the model call the **production** Stg_chase_player_timed (a
 * function of the same translation unit, so it cannot be doubled) on the record, and its two callees Bearing_step_yaw and Actor_move_by_heading are **recording doubles** (wraps.h; test doubles of pc_functest
 * only) that log the arguments and a snapshot of the record. The C's call log and the whole of ps1ram must equal the model's. (2) By construction (independent of the model): literal rows of the
 * update. Model-only controls (each must differ from the asm model on at least three cases): the call not made when +0xA6 is 0 / made when it is not, +0x382 not set before the call, the fade
 * tested on +3 != 2, the fade bit 15 not set, bit 15 not cleared, byte 0x66 not held at 0x10, +0x65 not stepped, the limit test ">= 0x11", the exit tested on +0xA7 != -1, the state-2 exit byte
 * +9 = 9, the state byte not cleared, the else-arm without the +0xCA clear, +0x44 = 0x51, +9 not cleared, +0x382 = 0x11, +0x386 = 0x3D, +0xCA not set, +0xCB not cleared. */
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

void st14__Stg_actor_update_fade(StgRec *rec);
void st14__Stg_chase_player_timed(StgRec *rec);

#define REC 0x001F0000u /* the record */
#define SZ_R 0x400u
#define TURN_B 0x000B51C4u /* Player_work_pos as an offset into ps1ram */
#define NFLAW 18
#define MAXCALL 4

typedef struct {
    int kind; /* 1: Bearing_step_yaw, 2: Actor_move_by_heading */
    long long v[4];
    u8 rec[SZ_R];
} Call;
typedef struct {
    int n;
    Call c[MAXCALL];
} Log;

static Log mlog, clog;
static Log *cur_log;
static u8 pat_ram[PS1_RAM_SIZE], keep_ram[PS1_RAM_SIZE], img[PS1_RAM_SIZE], alt[PS1_RAM_SIZE];
static u8 keep_scr[PS1_SCRATCH_SIZE];
static s32 cur_ret;
static int cur_scr; /* -1: the double leaves +0x56 alone, else the halfword it writes there */

static u32 rd16(const u8 *p) { u16 h; memcpy(&h, p, 2); return h; }
static void wr16(u8 *p, u32 v) { u16 h = (u16)v; memcpy(p, &h, 2); }

static u32 hoff(const void *p) {
    const u8 *b = (const u8 *)p;

    return (b >= ps1ram && b < ps1ram + PS1_RAM_SIZE) ? (u32)(b - ps1ram) : 0xFFFFFFFFu;
}

static void log_call(Log *l, int kind, long long a, long long b, long long c, long long d) {
    if (l->n < MAXCALL) {
        Call *r = &l->c[l->n];

        memset(r, 0, sizeof *r);
        r->kind = kind;
        r->v[0] = a;
        r->v[1] = b;
        r->v[2] = c;
        r->v[3] = d;
        memcpy(r->rec, ps1ram + REC, SZ_R);
    }
    l->n++;
}

/* the callees of Stg_chase_player_timed, for both the C and the model */
static s32 h_turn(SVECTOR *a, SVECTOR *b, s16 base, s32 lim) {
    log_call(cur_log, 1, hoff(a), hoff(b), base, lim);
    if (cur_scr >= 0)
        wr16(ps1ram + REC + 0x56, (u32)cur_scr); /* PS1-layout */
    return cur_ret;
}
static void h_move(u8 *rec, s32 a, s32 b, s32 c) { log_call(cur_log, 2, hoff(rec), a, b, c); }

/* the production Stg_chase_player_timed on the image `im`'s record (it works on ps1ram: the record bytes go in and out, ps1ram's own are put back) */
static void call_callee(u8 *im, Log *l) {
    static u8 save[SZ_R];

    if (im != ps1ram) {
        memcpy(save, ps1ram + REC, SZ_R);
        memcpy(ps1ram + REC, im + REC, SZ_R);
    }
    cur_log = l;
    ft_hook_Bearing_step_yaw = h_turn;
    ft_hook_Actor_move_by_heading = h_move;
    st14__Stg_chase_player_timed((StgRec *)(ps1ram + REC));
    ft_hook_Bearing_step_yaw = NULL;
    ft_hook_Actor_move_by_heading = NULL;
    if (im != ps1ram) {
        memcpy(im + REC, ps1ram + REC, SZ_R);
        memcpy(ps1ram + REC, save, SZ_R);
    }
}

/* the asm on the image `im`; flaw 0 is the asm, 1.. the model-only controls */
static void model(u8 *im, Log *l, unsigned flaw) {
    u8 *r = im + REC;
    u32 b0, b1, b2, v1, packed, nb2;

    if (flaw == 1 ? ((s8)r[0xA6] != 0) : ((s8)r[0xA6] == 0)) { /* PS1-layout */
        if (flaw != 2)
            wr16(r + 0x382, 0x20); /* PS1-layout */
        call_callee(im, l);
    }
    if (flaw == 3 ? (r[3] != 2) : (r[3] == 2)) { /* PS1-layout */
        b0 = r[0x64]; /* PS1-layout */
        b1 = r[0x65]; /* PS1-layout */
        b2 = r[0x66]; /* PS1-layout */
        nb2 = (b2 + 1) & 0xFF;
        packed = (b0 & 0x1F) | ((b1 & 0x1F) << 5) | ((b2 & 0x1F) << 10);
        v1 = (packed | (flaw == 4 ? 0u : 0x8000u)) & 0xFFFF;
        r[0x66] = (u8)nb2; /* PS1-layout */
        wr16(r + 0x15E, v1); /* PS1-layout */
        if (flaw == 8 ? ((s8)nb2 >= 0x11) : ((s8)nb2 >= 0x10)) {
            wr16(r + 0x15E, flaw == 5 ? v1 : (v1 & 0x7FFF)); /* PS1-layout */
            if (flaw != 6)
                r[0x66] = 0x10; /* PS1-layout */
            if ((s8)r[0x64] != 0x10) { /* PS1-layout */
                r[0x64] = (u8)((s8)r[0x64] + 4); /* PS1-layout */
                if (flaw != 7)
                    r[0x65] = (u8)(b1 + 4); /* PS1-layout */
            }
        }
    }
    if (flaw == 9 ? ((s8)r[0xA7] != -1) : ((s8)r[0xA7] == -1)) { /* PS1-layout */
        if (r[3] == 2) { /* PS1-layout */
            r[9] = flaw == 10 ? 9 : 8; /* PS1-layout */
            if (flaw != 11)
                r[0xA] = 0; /* PS1-layout */
        } else {
            if (flaw != 12)
                r[0xCA] &= 0xFD; /* PS1-layout */
            wr16(r + 0x44, flaw == 13 ? 0x51 : 0x50); /* PS1-layout */
            if (flaw != 14)
                r[9] = 0; /* PS1-layout */
            wr16(r + 0x382, flaw == 15 ? 0x11 : 0x10); /* PS1-layout */
            r[0x386] = flaw == 16 ? 0x3D : 0x3C; /* PS1-layout */
            if (flaw != 17)
                r[0xCA] |= 0x80; /* PS1-layout */
            if (flaw != 18)
                r[0xCB] = 0; /* PS1-layout */
        }
    }
}

typedef struct {
    u16 f56;
    s32 ret;
    int scr;
    u8 fa6, fa7, f03, b9, bA, fca, fcb, b386;
    u16 f44, f382, f15e;
    u8 b0, b1, b2;
    int cond; /* +8 word masked with 0xFFFF00 = 0x60000 (the callee's first branch) */
} In;

static int run_case(const char *what, u32 seed, const In *in, unsigned seen[NFLAW + 2]) {
    int ok = 1;
    unsigned f;
    u32 k;

    memcpy(ps1ram, pat_ram, PS1_RAM_SIZE);
    for (k = 0; k < SZ_R; k++)
        ps1ram[REC + k] = (u8)((k * 29u + seed) >> 2);
    wr16(ps1ram + REC + 0x56, in->f56);   /* PS1-layout */
    ps1ram[REC + 0xA6] = in->fa6;         /* PS1-layout */
    ps1ram[REC + 0xA7] = in->fa7;         /* PS1-layout */
    ps1ram[REC + 3] = in->f03;            /* PS1-layout */
    ps1ram[REC + 9] = in->b9;             /* PS1-layout */
    ps1ram[REC + 0xA] = in->bA;           /* PS1-layout */
    ps1ram[REC + 0xCA] = in->fca;         /* PS1-layout */
    ps1ram[REC + 0xCB] = in->fcb;         /* PS1-layout */
    ps1ram[REC + 0x386] = in->b386;       /* PS1-layout */
    wr16(ps1ram + REC + 0x44, in->f44);   /* PS1-layout */
    wr16(ps1ram + REC + 0x382, in->f382); /* PS1-layout */
    wr16(ps1ram + REC + 0x15E, in->f15e); /* PS1-layout */
    ps1ram[REC + 0x64] = in->b0;          /* PS1-layout */
    ps1ram[REC + 0x65] = in->b1;          /* PS1-layout */
    ps1ram[REC + 0x66] = in->b2;          /* PS1-layout */
    if (in->cond) {
        ps1ram[REC + 9] = 0; /* PS1-layout */
        ps1ram[REC + 0xA] = 6;
    }
    memcpy(keep_ram, ps1ram, PS1_RAM_SIZE);
    memset(g_scratch, 0x6B, PS1_SCRATCH_SIZE);
    memcpy(keep_scr, g_scratch, PS1_SCRATCH_SIZE);
    cur_ret = in->ret;
    cur_scr = in->scr;

    memcpy(img, keep_ram, PS1_RAM_SIZE);
    mlog.n = 0;
    model(img, &mlog, 0);
    FT_CHECK(memcmp(ps1ram, keep_ram, PS1_RAM_SIZE) == 0);

    clog.n = 0;
    cur_log = &clog;
    ft_hook_Bearing_step_yaw = h_turn;
    ft_hook_Actor_move_by_heading = h_move;
    st14__Stg_actor_update_fade((StgRec *)(ps1ram + REC));
    ft_hook_Bearing_step_yaw = NULL;
    ft_hook_Actor_move_by_heading = NULL;

    if (clog.n != mlog.n || memcmp(clog.c, mlog.c, sizeof(Call) * (size_t)(mlog.n < MAXCALL ? mlog.n : MAXCALL)) != 0) {
        fprintf(stderr, "st14 Stg_actor_update_fade (%s): the call log differs (%d calls, model %d)\n", what, clog.n, mlog.n);
        ok = 0;
    }
    if (memcmp(ps1ram, img, PS1_RAM_SIZE) != 0) {
        for (k = 0; k < PS1_RAM_SIZE; k++)
            if (ps1ram[k] != img[k]) {
                fprintf(stderr, "st14 Stg_actor_update_fade (%s): first difference at ram 0x%X: got 0x%02X, want 0x%02X\n", what, k, ps1ram[k], img[k]);
                break;
            }
        ok = 0;
    }
    if (memcmp(keep_scr, g_scratch, PS1_SCRATCH_SIZE) != 0) {
        fprintf(stderr, "st14 Stg_actor_update_fade (%s): a scratchpad store\n", what);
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

/* written by hand from the description above; a row calls the callee only with fa6 == 0 (the two rows F and G, whose callee branch is the plain turn) */
typedef struct {
    In in;
    u16 o56, o382, o44, o15e;
    u8 o9, oA, oCA, oCB, o386, o0, o1, o2;
} Lit;

#define NS (-1)
static const Lit lits[] = {
    /* A: the exit, state != 2: +0xCA 0x03 -> 0x01 | 0x80, +0x44 = 0x50, +9 = 0, +0x382 = 0x10, +0x386 = 0x3C, +0xCB = 0 */
    {{0x0100, 0, NS, 1, 0xFF, 1, 3, 9, 0x03, 0x55, 0x11, 0x1234, 0x7777, 0x4321, 1, 2, 3, 0},
     0x0100, 0x0010, 0x0050, 0x4321, 0, 9, 0x81, 0, 0x3C, 1, 2, 3},
    /* B: the exit, state 2: +9 = 8, +0xA = 0; the fade ran first (1 | 2 << 5 | 3 << 10 = 0x0C41, | 0x8000; +0x66 = 4) */
    {{0x0100, 0, NS, 1, 0xFF, 2, 3, 9, 0x03, 0x55, 0x11, 0x1234, 0x7777, 0x4321, 1, 2, 3, 0},
     0x0100, 0x7777, 0x1234, 0x8C41, 8, 0, 0x03, 0x55, 0x11, 1, 2, 4},
    /* C: +0xA7 = -2, no exit; +0x66 + 1 = 0x10: bit 15 cleared, +0x66 held, +0x64 and +0x65 stepped by 4 */
    {{0x0100, 0, NS, 1, 0xFE, 2, 3, 9, 0x03, 0x55, 0x11, 0x1234, 0x7777, 0x4321, 5, 6, 0x0F, 0},
     0x0100, 0x7777, 0x1234, 0x3CC5, 3, 9, 0x03, 0x55, 0x11, 9, 10, 0x10},
    /* D: +0x64 already 0x10: no step */
    {{0x0100, 0, NS, 1, 0xFE, 2, 3, 9, 0x03, 0x55, 0x11, 0x1234, 0x7777, 0x4321, 0x10, 6, 0x0F, 0},
     0x0100, 0x7777, 0x1234, 0x3CD0, 3, 9, 0x03, 0x55, 0x11, 0x10, 6, 0x10},
    /* E: +0x66 + 1 = 0x80, negative as a signed byte: no limit, bit 15 stays */
    {{0x0100, 0, NS, 1, 0xFE, 2, 3, 9, 0x03, 0x55, 0x11, 0x1234, 0x7777, 0x4321, 5, 6, 0x7F, 0},
     0x0100, 0x7777, 0x1234, 0xFCC5, 3, 9, 0x03, 0x55, 0x11, 5, 6, 0x80},
    /* F: +0xA6 == 0, state 1, +0xA7 = 0: +0x382 = 0x20, then the turn: +0x56 = (0x100 + 5) & 0xFFF, nothing else changes */
    {{0x0100, 5, NS, 0, 0, 1, 3, 9, 0x03, 0x55, 0x11, 0x1234, 0x7777, 0x4321, 1, 2, 3, 0},
     0x0105, 0x0020, 0x1234, 0x4321, 3, 9, 0x03, 0x55, 0x11, 1, 2, 3},
    /* G: as F with +0xA7 = -1: the exit arm after the call sets +0x382 = 0x10 over the 0x20 */
    {{0x0100, 5, NS, 0, 0xFF, 1, 3, 9, 0x03, 0x55, 0x11, 0x1234, 0x7777, 0x4321, 1, 2, 3, 0},
     0x0105, 0x0010, 0x0050, 0x4321, 0, 9, 0x81, 0, 0x3C, 1, 2, 3},
    /* H: +0xA6 != 0 (negative as a signed byte), +0xA7 = 1: nothing is done */
    {{0x0100, 5, NS, 0x80, 1, 1, 3, 9, 0x03, 0x55, 0x11, 0x1234, 0x7777, 0x4321, 1, 2, 3, 0},
     0x0100, 0x7777, 0x1234, 0x4321, 3, 9, 0x03, 0x55, 0x11, 1, 2, 3},
};

static u32 rnd_next(u32 *s) {
    *s = *s * 1664525u + 1013904223u;
    return *s >> 8;
}

void functest_st14_Stg_actor_update_fade(void) {
    u8 *old_ram = malloc(PS1_RAM_SIZE);
    u8 old_scr[PS1_SCRATCH_SIZE];
    unsigned i, f, b, seen[NFLAW + 2] = {0};
    u32 k, s = 0x5D3A91C7u;

    FT_CHECK(old_ram != NULL);
    memcpy(old_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(old_scr, g_scratch, PS1_SCRATCH_SIZE);
    for (k = 0; k < PS1_RAM_SIZE; k++)
        pat_ram[k] = (u8)((k * 131u + 7u) >> 3);
    for (i = 0; i < sizeof lits / sizeof lits[0]; i++) {
        char name[32];
        const u8 *r = ps1ram + REC;
        const Lit *L = &lits[i];

        snprintf(name, sizeof name, "row %u", i);
        FT_CHECK(run_case(name, 0x40u + i, &L->in, NULL));
        if (rd16(r + 0x56) != L->o56 || rd16(r + 0x382) != L->o382 || rd16(r + 0x44) != L->o44 || rd16(r + 0x15E) != L->o15e || r[9] != L->o9 || r[0xA] != L->oA || r[0xCA] != L->oCA || r[0xCB] != L->oCB || r[0x386] != L->o386 || r[0x64] != L->o0 || r[0x65] != L->o1 || r[0x66] != L->o2) { /* PS1-layout */
            fprintf(stderr, "st14 Stg_actor_update_fade (%s): by construction: f56 %04X/%04X, f382 %04X/%04X, f44 %04X/%04X, f15E %04X/%04X, +9 %02X/%02X, +A %02X/%02X, +CA %02X/%02X, +CB %02X/%02X, +386 %02X/%02X, bytes %02X %02X %02X / %02X %02X %02X (got/want)\n", name, /* PS1-layout */
                    /* PS1-layout: r +0x56, 0x382, 0x44, 0x15E, 9, 0xA, 0xCA, 0xCB, 0x386, 0x64..0x66 */
                    rd16(r + 0x56), L->o56, rd16(r + 0x382), L->o382, rd16(r + 0x44), L->o44, rd16(r + 0x15E), L->o15e, r[9], L->o9, r[0xA], L->oA, r[0xCA], L->oCA, r[0xCB], L->oCB, r[0x386], L->o386, r[0x64], r[0x65], r[0x66], L->o0, L->o1, L->o2); /* PS1-layout */
            FT_CHECK(0);
        }
    }
    for (i = 0; i < 4000; i++) {
        char name[32];
        unsigned v[3];
        In in;

#define NEXT() rnd_next(&s)
        for (b = 0; b < 3; b++) {
            u32 pick = NEXT() % 6u;

            v[b] = pick == 0 ? 0x0Eu + NEXT() % 4u : pick == 1 ? 0x7Eu + NEXT() % 4u : pick == 2 ? 0xFCu + NEXT() % 4u : pick == 3 ? 0x0Cu + NEXT() % 8u : (u8)NEXT();
        }
        if (NEXT() % 4u == 0)
            v[2] = 0x0Fu;
        in.b0 = (u8)v[0];
        in.b1 = (u8)v[1];
        in.b2 = (u8)v[2];
        in.f56 = (u16)NEXT();
        in.ret = (s32)(NEXT() << 4) >> (NEXT() % 20u);
        in.scr = NEXT() % 3u == 0 ? (int)(NEXT() & 0xFFFFu) : NS;
        in.fa6 = NEXT() % 2u == 0 ? 0 : (u8)NEXT();
        in.fa7 = NEXT() % 3u == 0 ? 0xFFu : (u8)NEXT();
        in.f03 = NEXT() % 2u == 0 ? 2 : (u8)(NEXT() % 5u);
        in.b9 = (u8)NEXT();
        in.bA = (u8)NEXT();
        in.fca = (u8)NEXT();
        in.fcb = NEXT() % 3u == 0 ? (u8)(0xB0u + NEXT() % 8u) : (u8)(NEXT() % 0xB4u);
        in.b386 = (u8)NEXT();
        in.f44 = (u16)NEXT();
        in.f382 = (u16)NEXT();
        in.f15e = (u16)NEXT();
        in.cond = NEXT() % 3u == 0;
        snprintf(name, sizeof name, "random %u", i);
        FT_CHECK(run_case(name, (u32)NEXT(), &in, seen));
#undef NEXT
    }
    for (f = 1; f <= NFLAW; f++) {
        if (seen[f] < 3)
            fprintf(stderr, "st14 Stg_actor_update_fade: the model-only control %u differs from the asm on %u cases\n", f, seen[f]);
        FT_CHECK(seen[f] >= 3);
    }
    memcpy(ps1ram, old_ram, PS1_RAM_SIZE);
    memcpy(g_scratch, old_scr, PS1_SCRATCH_SIZE);
    free(old_ram);
}
