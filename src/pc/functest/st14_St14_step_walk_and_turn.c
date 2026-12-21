/* DATA-OK: test fixtures, not game data. The hex literals are record offsets and values derived by hand from the asm. */
/* Equivalence test of the FUNCTIONAL `St14_step_walk_and_turn` of the st14 overlay (src/ovl/st14/boss_and_lake_group.c; the C symbol of the PC build is st14__St14_step_walk_and_turn): an actor's state machine, 1,076 bytes.
 * The asm (St14_step_walk_and_turn.s of the matching build's split), in order, s0 = the record, g = the group at +0x328; a switch on the byte at +0xB (11 states, any other value does nothing):
 *   - 0: byte +0xAC = 1; x = halfword +0x14: x < -0x200 ? (x < -0x800 ? state 5, t = 0xC00 : state 1, t = 0x400) : (x > 0x400 ? state 5, t = 0x400 : state 1, t = 0xC00);
 *     g+0x3A = t, g+0x38 = halfword +0x56, g+0xA = g+8 = 0x1E; when t - g+0x38 >= 0x800 then g+0x38 += 0x1000, else when g+0x38 - t >= 0x800 then g+0x3A += 0x1000;
 *   - 1 and 5: a = g+8 - 1 (a halfword), g+8 = a, halfword +0x56 = (a * g+0x38 + (g+0xA - a) * g+0x3A) / g+0xA; when g+8 == 0: +0x56 = (g+0x3A & 0xFFF), +0x44 = 0x200, state 2 (from 1) or 6 (from 5);
 *   - 2: Actor_move_by_heading(rec, +0x44, 0, 0), then x < -0x200 ? (x < -0xA00 : byte +0xAC = 2, state 3) : (x > 0x600 : the same);
 *   - 3: when the signed byte +0xA7 is -1: state 4;
 *   - 4: +0xAC = 1, state 6, +0x56 = (+0x56 + 0x800) & 0xFFF;
 *   - 6: Actor_move_by_heading(rec, +0x44, 0, 0), then x < -0x200 ? (x >= -0x7FF : +0xAC = 8, state 7) : (x < 0x400 : the same);
 *   - 7: Actor_move_by_heading(rec, +0x44, 0, 0); when +0xA7 == -1: +0xAC = 9, state 8;
 *   - 8: Actor_move_by_heading(rec, +0x44, 0, 0); when +0xA7 == -1: +0xAC = 0xA, state 9, halfword +0x46 = 0;
 *   - 9: +0x46 += 0x40 (stored before the call), Actor_move_by_heading(rec, +0x44, +0x46, 0); when the halfword y at +0x16 >= -1: x = -0x200, y = -1, +0xAC = 0xB, state 0xA, +0x46 = 0, word +0x48 = 0, word +0x1C = x << 16, word +0x20 = y << 16;
 *   - 10: +0x44 -= 0x20 (stored before the call), Actor_move_by_heading(rec, +0x44, 0, 0); when +0x44 == 0: +0xAC = 0, halfword g+4 |= 1.
 *
 * Expectations. (1) `model()`: the asm above in its order on an image of ps1ram. Actor_move_by_heading is a **recording double** (wraps.h; a test double of pc_functest only) that logs the arguments and a snapshot of the record.
 * The C's call log and the whole of ps1ram must equal the model's. (2) By construction (independent of the model): literal rows of the state machine. The cases keep the division defined (g+0xA != 0, small
 * products). Model-only controls (each must differ from the asm model on at least three cases): the x > 0x400 test as >=, the x < -0x800 test as <=, the first wrap test as > 0x800, the second as > 0x800, the
 * zero test of g+8 as <= 0, the mask 0x7FF, state 5 ending in state 2, the x < -0xA00 test as <=, the x >= -0x7FF test as >, the x < 0x400 test as <=, the +0xA7 test as < 0, +0x800 as +0x400,
 * +0x40 as +0x41, the y >= -1 test as > -1, g+4 |= 2, -0x20 as -0x10, +0x46 not cleared in state 8, the word +0x48 not cleared, the word +0x20 left alone. */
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

void st14__St14_step_walk_and_turn(StgRec *rec);

#define REC 0x001F0000u /* the record */
#define SZ_R 0x400u
#define NFLAW 19
#define MAXCALL 4

typedef struct {
    int kind; /* 2: Actor_move_by_heading */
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

static u32 rd16(const u8 *p) { u16 h; memcpy(&h, p, 2); return h; }
static u32 rd32(const u8 *p) { u32 w; memcpy(&w, p, 4); return w; }
static void wr16(u8 *p, u32 v) { u16 h = (u16)v; memcpy(p, &h, 2); }
static void wr32(u8 *p, u32 v) { memcpy(p, &v, 4); }
static s32 rds(const u8 *p) { return (s16)rd16(p); }

static u32 hoff(const void *p) {
    const u8 *b = (const u8 *)p;

    return (b >= ps1ram && b < ps1ram + PS1_RAM_SIZE) ? (u32)(b - ps1ram) : 0xFFFFFFFFu;
}

/* `src` is the record's bytes at the time of the call (ps1ram's for the C, the image's for the model) */
static void log_call(Log *l, const u8 *src, long long a, long long b, long long c, long long d) {
    if (l->n < MAXCALL) {
        Call *r = &l->c[l->n];

        memset(r, 0, sizeof *r);
        r->kind = 2;
        r->v[0] = a;
        r->v[1] = b;
        r->v[2] = c;
        r->v[3] = d;
        memcpy(r->rec, src, SZ_R);
    }
    l->n++;
}

static void h_move(u8 *rec, s32 a, s32 b, s32 c) { log_call(cur_log, ps1ram + REC, hoff(rec), a, b, c); }

/* the asm on the image `im`; flaw 0 is the asm, 1.. the model-only controls */
static void model(u8 *im, Log *l, unsigned flaw) {
    u8 *r = im + REC;
    /* PS1-layout: the record bytes at the offsets of the asm, +0x328 the sub-record g */
    u8 *g = r + 0x328;
    s32 x = rds(r + 0x14), y = rds(r + 0x16), t, a, d, v;
    u32 st = r[0xB];

    switch (st) { /* PS1-layout */
    case 0:
        r[0xAC] = 1; /* PS1-layout */
        if (x < -0x200) {
            if (flaw == 2 ? x <= -0x800 : x < -0x800) {
                r[0xB] = 5; /* PS1-layout */
                t = 0xC00;
            } else {
                t = 0x400;
                r[0xB] = 1; /* PS1-layout */
            }
        } else if (flaw == 1 ? x >= 0x400 : x > 0x400) {
            r[0xB] = 5; /* PS1-layout */
            t = 0x400;
        } else {
            t = 0xC00;
            r[0xB] = 1; /* PS1-layout */
        }
        wr16(g + 0x3A, (u32)t);        /* PS1-layout */
        /* PS1-layout: the record bytes at the offsets of the asm, +0x328 the sub-record g */
        wr16(g + 0x38, rd16(r + 0x56)); /* PS1-layout */
        wr16(g + 0xA, 0x1E);            /* PS1-layout */
        wr16(g + 8, 0x1E);              /* PS1-layout */
        d = rds(g + 0x3A) - rds(g + 0x38); /* PS1-layout */
        if (flaw == 3 ? d > 0x800 : d >= 0x800) {
            /* PS1-layout: the record bytes at the offsets of the asm, +0x328 the sub-record g */
            wr16(g + 0x38, rd16(g + 0x38) + 0x1000); /* PS1-layout */
        } else {
            d = rds(g + 0x38) - rds(g + 0x3A); /* PS1-layout */
            if (flaw == 4 ? d > 0x800 : d >= 0x800)
                /* PS1-layout: the record bytes at the offsets of the asm, +0x328 the sub-record g */
                wr16(g + 0x3A, rd16(g + 0x3A) + 0x1000); /* PS1-layout */
        }
        break;
    case 1:
    case 5:
        a = (s16)(rd16(g + 8) - 1);  /* PS1-layout */
        wr16(g + 8, (u32)a);         /* PS1-layout */
        /* PS1-layout: the record bytes at the offsets of the asm, +0x328 the sub-record g */
        wr16(r + 0x56, (u32)((a * rds(g + 0x38) + (rds(g + 0xA) - a) * rds(g + 0x3A)) / rds(g + 0xA))); /* PS1-layout */
        if (flaw == 5 ? rds(g + 8) <= 0 : rds(g + 8) == 0) { /* PS1-layout */
            r[0xB] = (u8)(st == 1 || flaw == 7 ? 2 : 6);      /* PS1-layout */
            wr16(r + 0x44, 0x200);                            /* PS1-layout */
            /* PS1-layout: the record bytes at the offsets of the asm, +0x328 the sub-record g */
            wr16(r + 0x56, rd16(g + 0x3A) & (flaw == 6 ? 0x7FFu : 0xFFFu)); /* PS1-layout */
        }
        break;
    case 2:
        log_call(l, r, REC, rds(r + 0x44), 0, 0); /* PS1-layout */
        if (x < -0x200 ? (flaw == 8 ? x <= -0xA00 : x < -0xA00) : x > 0x600) {
            r[0xAC] = 2; /* PS1-layout */
            r[0xB] = 3;  /* PS1-layout */
        }
        break;
    case 3:
        if (flaw == 11 ? (s8)r[0xA7] < 0 : (s8)r[0xA7] == -1) /* PS1-layout */
            r[0xB] = 4; /* PS1-layout */
        break;
    case 4:
        r[0xAC] = 1; /* PS1-layout */
        r[0xB] = 6;  /* PS1-layout */
        /* PS1-layout: the record bytes at the offsets of the asm, +0x328 the sub-record g */
        wr16(r + 0x56, (rd16(r + 0x56) + (flaw == 12 ? 0x400u : 0x800u)) & 0xFFF); /* PS1-layout */
        break;
    case 6:
        log_call(l, r, REC, rds(r + 0x44), 0, 0); /* PS1-layout */
        if (x < -0x200 ? (flaw == 9 ? x > -0x7FF : x >= -0x7FF) : (flaw == 10 ? x <= 0x400 : x < 0x400)) {
            r[0xAC] = 8; /* PS1-layout */
            r[0xB] = 7;  /* PS1-layout */
        }
        break;
    case 7:
        log_call(l, r, REC, rds(r + 0x44), 0, 0); /* PS1-layout */
        if ((s8)r[0xA7] == -1) { /* PS1-layout */
            r[0xAC] = 9; /* PS1-layout */
            r[0xB] = 8;  /* PS1-layout */
        }
        break;
    case 8:
        log_call(l, r, REC, rds(r + 0x44), 0, 0); /* PS1-layout */
        if ((s8)r[0xA7] == -1) { /* PS1-layout */
            r[0xAC] = 0xA; /* PS1-layout */
            r[0xB] = 9;    /* PS1-layout */
            if (flaw != 17)
                wr16(r + 0x46, 0); /* PS1-layout */
        }
        break;
    case 9:
        v = (s16)(rd16(r + 0x46) + (flaw == 13 ? 0x41u : 0x40u)); /* PS1-layout */
        wr16(r + 0x46, (u32)v);                                    /* PS1-layout */
        log_call(l, r, REC, rds(r + 0x44), v, 0);                  /* PS1-layout */
        y = rds(r + 0x16);                                         /* PS1-layout */
        if (flaw == 14 ? y > -1 : y >= -1) {
            wr16(r + 0x14, 0xFE00); /* PS1-layout */
            wr16(r + 0x16, 0xFFFF); /* PS1-layout */
            r[0xAC] = 0xB;          /* PS1-layout */
            r[0xB] = 0xA;           /* PS1-layout */
            wr16(r + 0x46, 0);      /* PS1-layout */
            if (flaw != 18)
                wr32(r + 0x48, 0); /* PS1-layout */
            wr32(r + 0x1C, 0xFE000000u); /* PS1-layout */
            if (flaw != 19)
                wr32(r + 0x20, 0xFFFF0000u); /* PS1-layout */
        }
        break;
    case 10:
        v = (s16)(rd16(r + 0x44) - (flaw == 16 ? 0x10u : 0x20u)); /* PS1-layout */
        wr16(r + 0x44, (u32)v);                                    /* PS1-layout */
        log_call(l, r, REC, v, 0, 0);                              /* PS1-layout */
        if (rds(r + 0x44) == 0) { /* PS1-layout */
            r[0xAC] = 0; /* PS1-layout */
            /* PS1-layout: the record bytes at the offsets of the asm, +0x328 the sub-record g */
            wr16(g + 4, rd16(g + 4) | (flaw == 15 ? 2u : 1u)); /* PS1-layout */
        }
        break;
    default:
        break;
    }
    (void)y;
}

typedef struct {
    u8 st;
    s16 x, y;
    u16 f56, f44, f46;
    u8 fa7, fac;
    u16 g4, g8;
    s16 gA, g38, g3A;
} In;

static int run_case(const char *what, u32 seed, const In *in, unsigned seen[NFLAW + 2]) {
    int ok = 1;
    unsigned f;
    u32 k;

    memcpy(ps1ram, pat_ram, PS1_RAM_SIZE);
    for (k = 0; k < SZ_R; k++)
        ps1ram[REC + k] = (u8)((k * 29u + seed) >> 2);
    ps1ram[REC + 0xB] = in->st;             /* PS1-layout */
    wr16(ps1ram + REC + 0x14, (u16)in->x);  /* PS1-layout */
    wr16(ps1ram + REC + 0x16, (u16)in->y);  /* PS1-layout */
    wr16(ps1ram + REC + 0x56, in->f56);     /* PS1-layout */
    wr16(ps1ram + REC + 0x44, in->f44);     /* PS1-layout */
    wr16(ps1ram + REC + 0x46, in->f46);     /* PS1-layout */
    ps1ram[REC + 0xA7] = in->fa7;           /* PS1-layout */
    ps1ram[REC + 0xAC] = in->fac;           /* PS1-layout */
    wr16(ps1ram + REC + 0x328 + 4, in->g4); /* PS1-layout */
    wr16(ps1ram + REC + 0x328 + 8, in->g8); /* PS1-layout */
    wr16(ps1ram + REC + 0x328 + 0xA, (u16)in->gA);   /* PS1-layout */
    wr16(ps1ram + REC + 0x328 + 0x38, (u16)in->g38); /* PS1-layout */
    wr16(ps1ram + REC + 0x328 + 0x3A, (u16)in->g3A); /* PS1-layout */
    memcpy(keep_ram, ps1ram, PS1_RAM_SIZE);
    memset(g_scratch, 0x6B, PS1_SCRATCH_SIZE);
    memcpy(keep_scr, g_scratch, PS1_SCRATCH_SIZE);

    memcpy(img, keep_ram, PS1_RAM_SIZE);
    mlog.n = 0;
    model(img, &mlog, 0);
    FT_CHECK(memcmp(ps1ram, keep_ram, PS1_RAM_SIZE) == 0);

    clog.n = 0;
    cur_log = &clog;
    ft_hook_Actor_move_by_heading = h_move;
    st14__St14_step_walk_and_turn((StgRec *)(ps1ram + REC));
    ft_hook_Actor_move_by_heading = NULL;

    if (clog.n != mlog.n || memcmp(clog.c, mlog.c, sizeof(Call) * (size_t)(mlog.n < MAXCALL ? mlog.n : MAXCALL)) != 0) {
        fprintf(stderr, "st14 St14_step_walk_and_turn (%s): the call log differs (%d calls, model %d)\n", what, clog.n, mlog.n);
        ok = 0;
    }
    if (memcmp(ps1ram, img, PS1_RAM_SIZE) != 0) {
        for (k = 0; k < PS1_RAM_SIZE; k++)
            if (ps1ram[k] != img[k]) {
                fprintf(stderr, "st14 St14_step_walk_and_turn (%s): first difference at ram 0x%X: got 0x%02X, want 0x%02X\n", what, k, ps1ram[k], img[k]);
                break;
            }
        ok = 0;
    }
    if (memcmp(keep_scr, g_scratch, PS1_SCRATCH_SIZE) != 0) {
        fprintf(stderr, "st14 St14_step_walk_and_turn (%s): a scratchpad store\n", what);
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
    u8 o0B, oAC;
    u16 o56, o44, o46, og4, og8;
    s16 og38, og3A, ox, oy;
    int calls;
    int chk; /* 1: the words +0x1C, +0x20, +0x48 are checked too */
    u32 o1C, o20, o48;
} Lit;

static const Lit lits[] = {
    /* A: state 0, x = 0: t = 0xC00, state 1; g+0x38 = 0x100, t - 0x100 = 0xB00 >= 0x800: g+0x38 = 0x1100; +0xAC = 1; g+8 = g+0xA = 0x1E */
    {{0, 0, 5, 0x0100, 0x0222, 0x0333, 0, 7, 0x0010, 3, 9, 0x0555, 0x0666}, 1, 1, 0x0100, 0x0222, 0x0333, 0x0010, 0x1E, 0x1100, 0x0C00, 0, 5, 0, 0, 0, 0, 0},
    /* B: state 0, x = -0x300: t = 0x400, state 1; g+0x38 = 0xF00, 0xF00 - 0x400 = 0xB00 >= 0x800: g+0x3A = 0x1400 */
    {{0, -0x300, 5, 0x0F00, 0x0222, 0x0333, 0, 7, 0x0010, 3, 9, 0x0555, 0x0666}, 1, 1, 0x0F00, 0x0222, 0x0333, 0x0010, 0x1E, 0x0F00, 0x1400, -0x300, 5, 0, 0, 0, 0, 0},
    /* C: state 0, x = -0x900: t = 0xC00, state 5; no wrap */
    {{0, -0x900, 5, 0x0C00, 0x0222, 0x0333, 0, 7, 0x0010, 3, 9, 0x0555, 0x0666}, 5, 1, 0x0C00, 0x0222, 0x0333, 0x0010, 0x1E, 0x0C00, 0x0C00, -0x900, 5, 0, 0, 0, 0, 0},
    /* D: state 0, x = 0x500: t = 0x400, state 5; no wrap */
    {{0, 0x500, 5, 0x0400, 0x0222, 0x0333, 0, 7, 0x0010, 3, 9, 0x0555, 0x0666}, 5, 1, 0x0400, 0x0222, 0x0333, 0x0010, 0x1E, 0x0400, 0x0400, 0x500, 5, 0, 0, 0, 0, 0},
    /* E: state 1, g+8 = 3 (a = 2), g+0xA = 0x1E, g+0x38 = 0x100, g+0x3A = 0x400: +0x56 = (2 * 0x100 + 28 * 0x400) / 30 = 29184 / 30 = 972 = 0x3CC, state stays */
    {{1, 0, 5, 0x0100, 0x0222, 0x0333, 0, 7, 0x0010, 3, 0x1E, 0x0100, 0x0400}, 1, 7, 0x03CC, 0x0222, 0x0333, 0x0010, 2, 0x0100, 0x0400, 0, 5, 0, 0, 0, 0, 0},
    /* F: state 1, g+8 = 1 (a = 0): the quotient is g+0x3A; then +0x56 = 0x1400 & 0xFFF = 0x400, +0x44 = 0x200, state 2 */
    {{1, 0, 5, 0x0100, 0x0222, 0x0333, 0, 7, 0x0010, 1, 0x1E, 0x0100, 0x1400}, 2, 7, 0x0400, 0x0200, 0x0333, 0x0010, 0, 0x0100, 0x1400, 0, 5, 0, 0, 0, 0, 0},
    /* G: state 5, as F with g+0x3A = 0xC00: +0x56 = 0xC00, state 6 */
    {{5, 0, 5, 0x0100, 0x0222, 0x0333, 0, 7, 0x0010, 1, 0x1E, 0x0100, 0x0C00}, 6, 7, 0x0C00, 0x0200, 0x0333, 0x0010, 0, 0x0100, 0x0C00, 0, 5, 0, 0, 0, 0, 0},
    /* H: state 2, x = 0: one call (rec, 0x222, 0, 0); no change */
    {{2, 0, 5, 0x0100, 0x0222, 0x0333, 0, 7, 0x0010, 3, 9, 0x0555, 0x0666}, 2, 7, 0x0100, 0x0222, 0x0333, 0x0010, 3, 0x0555, 0x0666, 0, 5, 1, 0, 0, 0, 0},
    /* I: state 2, x = 0x601: +0xAC = 2, state 3 */
    {{2, 0x601, 5, 0x0100, 0x0222, 0x0333, 0, 7, 0x0010, 3, 9, 0x0555, 0x0666}, 3, 2, 0x0100, 0x0222, 0x0333, 0x0010, 3, 0x0555, 0x0666, 0x601, 5, 1, 0, 0, 0, 0},
    /* J: state 3, +0xA7 = -1: state 4 */
    {{3, 0, 5, 0x0100, 0x0222, 0x0333, 0xFF, 7, 0x0010, 3, 9, 0x0555, 0x0666}, 4, 7, 0x0100, 0x0222, 0x0333, 0x0010, 3, 0x0555, 0x0666, 0, 5, 0, 0, 0, 0, 0},
    /* K: state 3, +0xA7 = 0: no change */
    {{3, 0, 5, 0x0100, 0x0222, 0x0333, 0, 7, 0x0010, 3, 9, 0x0555, 0x0666}, 3, 7, 0x0100, 0x0222, 0x0333, 0x0010, 3, 0x0555, 0x0666, 0, 5, 0, 0, 0, 0, 0},
    /* L: state 4, +0x56 = 0x900: (0x900 + 0x800) & 0xFFF = 0x100, +0xAC = 1, state 6 */
    {{4, 0, 5, 0x0900, 0x0222, 0x0333, 0, 7, 0x0010, 3, 9, 0x0555, 0x0666}, 6, 1, 0x0100, 0x0222, 0x0333, 0x0010, 3, 0x0555, 0x0666, 0, 5, 0, 0, 0, 0, 0},
    /* M: state 6, x = -0x7FF: one call, +0xAC = 8, state 7 */
    {{6, -0x7FF, 5, 0x0100, 0x0222, 0x0333, 0, 7, 0x0010, 3, 9, 0x0555, 0x0666}, 7, 8, 0x0100, 0x0222, 0x0333, 0x0010, 3, 0x0555, 0x0666, -0x7FF, 5, 1, 0, 0, 0, 0},
    /* N: state 6, x = -0x800: one call, no change */
    {{6, -0x800, 5, 0x0100, 0x0222, 0x0333, 0, 7, 0x0010, 3, 9, 0x0555, 0x0666}, 6, 7, 0x0100, 0x0222, 0x0333, 0x0010, 3, 0x0555, 0x0666, -0x800, 5, 1, 0, 0, 0, 0},
    /* O: state 7, +0xA7 = -1: one call, +0xAC = 9, state 8 */
    {{7, 0, 5, 0x0100, 0x0222, 0x0333, 0xFF, 7, 0x0010, 3, 9, 0x0555, 0x0666}, 8, 9, 0x0100, 0x0222, 0x0333, 0x0010, 3, 0x0555, 0x0666, 0, 5, 1, 0, 0, 0, 0},
    /* P: state 8, +0xA7 = -1: one call, +0xAC = 0xA, state 9, +0x46 = 0 */
    {{8, 0, 5, 0x0100, 0x0222, 0x0333, 0xFF, 7, 0x0010, 3, 9, 0x0555, 0x0666}, 9, 0xA, 0x0100, 0x0222, 0, 0x0010, 3, 0x0555, 0x0666, 0, 5, 1, 0, 0, 0, 0},
    /* Q: state 9, +0x46 = 0x10, y = -1: +0x46 = 0x50 for the call (rec, 0x222, 0x50, 0), then the exit: x = -0x200, y = -1, +0xAC = 0xB, state 0xA, +0x46 = 0, +0x48 = 0, +0x1C = 0xFE000000, +0x20 = 0xFFFF0000 */
    {{9, 0x0123, -1, 0x0100, 0x0222, 0x0010, 0, 7, 0x0010, 3, 9, 0x0555, 0x0666}, 0xA, 0xB, 0x0100, 0x0222, 0, 0x0010, 3, 0x0555, 0x0666, -0x200, -1, 1, 1, 0xFE000000u, 0xFFFF0000u, 0},
    /* R: state 9, y = -2: the call, +0x46 = 0x50 stays, nothing else */
    {{9, 0x0123, -2, 0x0100, 0x0222, 0x0010, 0, 7, 0x0010, 3, 9, 0x0555, 0x0666}, 9, 7, 0x0100, 0x0222, 0x0050, 0x0010, 3, 0x0555, 0x0666, 0x0123, -2, 1, 0, 0, 0, 0},
    /* S: state 10, +0x44 = 0x20: +0x44 = 0, one call (rec, 0, 0, 0), +0xAC = 0, g+4 = 0x0010 | 1 */
    {{10, 0, 5, 0x0100, 0x0020, 0x0333, 0, 7, 0x0010, 3, 9, 0x0555, 0x0666}, 10, 0, 0x0100, 0, 0x0333, 0x0011, 3, 0x0555, 0x0666, 0, 5, 1, 0, 0, 0, 0},
    /* T: state 10, +0x44 = 0x30: +0x44 = 0x10, one call, no exit */
    {{10, 0, 5, 0x0100, 0x0030, 0x0333, 0, 7, 0x0010, 3, 9, 0x0555, 0x0666}, 10, 7, 0x0100, 0x0010, 0x0333, 0x0010, 3, 0x0555, 0x0666, 0, 5, 1, 0, 0, 0, 0},
    /* U: state 11: nothing is done (the switch bound) */
    {{11, 0, 5, 0x0100, 0x0222, 0x0333, 0xFF, 7, 0x0010, 3, 9, 0x0555, 0x0666}, 11, 7, 0x0100, 0x0222, 0x0333, 0x0010, 3, 0x0555, 0x0666, 0, 5, 0, 0, 0, 0, 0},
};

static u32 rnd_next(u32 *s) {
    *s = *s * 1664525u + 1013904223u;
    return *s >> 8;
}

void functest_st14_St14_step_walk_and_turn(void) {
    static const s16 xs[] = {-0x201, -0x200, -0x1FF, -0x7FF, -0x800, -0x801, -0xA00, -0x9FF, -0xA01, 0x400, 0x401, 0x3FF, 0x600, 0x601, 0x5FF, -0x7FE};
    u8 *old_ram = malloc(PS1_RAM_SIZE);
    u8 old_scr[PS1_SCRATCH_SIZE];
    unsigned i, f, seen[NFLAW + 2] = {0};
    u32 k, s = 0x5D3A91C7u;

    FT_CHECK(old_ram != NULL);
    memcpy(old_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(old_scr, g_scratch, PS1_SCRATCH_SIZE);
    for (k = 0; k < PS1_RAM_SIZE; k++)
        pat_ram[k] = (u8)((k * 131u + 7u) >> 3);
    for (i = 0; i < sizeof lits / sizeof lits[0]; i++) {
        char name[32];
        const u8 *r = ps1ram + REC;
        /* PS1-layout: the record bytes at the offsets of the asm, +0x328 the sub-record g */
        const u8 *g = r + 0x328;
        const Lit *L = &lits[i];
        int bad;

        snprintf(name, sizeof name, "row %u", i);
        FT_CHECK(run_case(name, 0x40u + i, &L->in, NULL));
        bad = r[0xB] != L->o0B || r[0xAC] != L->oAC || rd16(r + 0x56) != L->o56 || rd16(r + 0x44) != L->o44 || rd16(r + 0x46) != L->o46 /* PS1-layout */
              || rd16(g + 4) != L->og4 || rd16(g + 8) != L->og8 || rds(g + 0x38) != L->og38 || rds(g + 0x3A) != L->og3A /* PS1-layout */
              || rds(r + 0x14) != L->ox || rds(r + 0x16) != L->oy || clog.n != L->calls; /* PS1-layout */
        if (L->chk)
            bad = bad || rd32(r + 0x1C) != L->o1C || rd32(r + 0x20) != L->o20 || rd32(r + 0x48) != L->o48; /* PS1-layout */
        if (bad) {
            /* PS1-layout: the record bytes at the offsets of the asm, +0x328 the sub-record g */
            fprintf(stderr, "st14 St14_step_walk_and_turn (%s): by construction: state %02X/%02X, +AC %02X/%02X, f56 %04X/%04X, f44 %04X/%04X, f46 %04X/%04X, g4 %04X/%04X, g8 %04X/%04X, g38 %04X/%04X, g3A %04X/%04X, pos %d,%d / %d,%d, calls %d/%d (got/want)\n", name, /* PS1-layout */
                    r[0xB], L->o0B, r[0xAC], L->oAC, rd16(r + 0x56), L->o56, rd16(r + 0x44), L->o44, rd16(r + 0x46), L->o46, rd16(g + 4), L->og4, rd16(g + 8), L->og8, /* PS1-layout */
                    (unsigned)(u16)rds(g + 0x38), (unsigned)(u16)L->og38, (unsigned)(u16)rds(g + 0x3A), (unsigned)(u16)L->og3A, rds(r + 0x14), rds(r + 0x16), L->ox, L->oy, clog.n, L->calls); /* PS1-layout */
            FT_CHECK(0);
        }
    }
    for (i = 0; i < 4000; i++) {
        char name[32];
        In in;
        u32 pick;

#define NEXT() rnd_next(&s)
        in.st = (u8)(NEXT() % 13u);
        pick = NEXT() % 3u;
        in.x = pick == 0 ? xs[NEXT() % 16u] : pick == 1 ? (s16)NEXT() : (s16)((s32)(NEXT() % 0x1800u) - 0xC00);
        pick = NEXT() % 3u;
        if (i % 100u == 7u) { /* the x == -0xA00 edge of state 2 is too rare to draw */
            in.st = 2;
            in.x = -0xA00;
        }
        in.y = pick == 0 ? (s16)((s32)(NEXT() % 4u) - 2) : pick == 1 ? (s16)NEXT() : (s16)-1;
        pick = NEXT() % 3u;
        if (pick == 0) {
            u32 base = NEXT() % 2u == 0 ? 0xC00u : 0x400u;
            u32 off = NEXT() % 2u == 0 ? 0x800u : (u32)-0x800;
            u32 dlt = NEXT() % 3u;

            in.f56 = (u16)(base + off + dlt - 1u);
        } else {
            in.f56 = (u16)NEXT();
        }
        pick = NEXT() % 4u;
        in.f44 = pick == 0 ? 0x20 : pick == 1 ? (u16)(NEXT() % 0x40u) : (u16)NEXT();
        in.f46 = NEXT() % 4u == 0 ? 0xFFC0 : (u16)NEXT();
        in.fa7 = NEXT() % 3u == 0 ? 0xFF : (u8)NEXT();
        in.fac = (u8)NEXT();
        in.g4 = (u16)NEXT();
        pick = NEXT() % 4u;
        in.g8 = pick == 0 ? 1 : pick == 1 ? 0 : (u16)(NEXT() % 0x50u);
        in.gA = NEXT() % 4u == 0 ? (s16)(1u + NEXT() % 0x4000u) : (s16)(1u + NEXT() % 0x40u);
        in.g38 = (s16)NEXT();
        in.g3A = (s16)NEXT();
        snprintf(name, sizeof name, "random %u", i);
        FT_CHECK(run_case(name, (u32)NEXT(), &in, seen));
#undef NEXT
    }
    for (f = 1; f <= NFLAW; f++) {
        if (seen[f] < 3)
            fprintf(stderr, "st14 St14_step_walk_and_turn: the model-only control %u differs from the asm on %u cases\n", f, seen[f]);
        FT_CHECK(seen[f] >= 3);
    }
    memcpy(ps1ram, old_ram, PS1_RAM_SIZE);
    memcpy(g_scratch, old_scr, PS1_SCRATCH_SIZE);
    free(old_ram);
}
