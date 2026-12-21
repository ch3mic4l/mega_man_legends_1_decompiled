/* DATA-OK: test fixtures, not game data. The hex literals are record offsets and values derived by hand from the asm. */
/* Equivalence test of the FUNCTIONAL `Stg_jump_toward_player_step` of the st09 overlay (src/ovl/st09/slam_and_throwables.c; the C symbol of the PC build is st09__Stg_jump_toward_player_step): a three-state actor that is
 * thrown towards a point derived from the player (the same function as st00 Stg_jump_toward_player_step).
 * The asm (Stg_jump_toward_player_step.s of the matching build's split, 0x344 bytes), in order, s0 = the record, pl = Player_work (0x800B51B0), tail = the sub-record at +0xBC:
 *   - state (byte +0xA): 0 runs the first block and falls into the second, 1 runs the second block, 2 runs the third, any other value returns at once;
 *   - first block: byte +0xA = 1; 8 bytes pl+0x14 -> G0 (St09_jump_step_saved_player_position), 16 bytes at Player_work_fix (pl+0x1C) -> G1 (St09_jump_step_saved_player_fixed_position); rot = lhu D_800B5206; halfwords +0x54 = 0, +0x58 = 0xC00;
 *     D_800B5206 = Bearing_between_svec(pl+0x14, rec+0x14); Actor_move_by_heading(pl, 0, 0, byte +0xE bit 6 ? 0x800 : -0x800); halfword +0x56 = Bearing_between_svec(rec+0x14, pl+0x14);
 *     halfword +0x44 = (pl.x - rec.x) / 32 and +0x48 = (pl.z - rec.z) / 32 (signed, rounded towards zero; the halfwords +0x14, +0x18 of both positions);
 *     then 8 bytes G0 -> pl+0x14, 16 bytes G1 -> pl+0x1C, halfword D_800B5206 = rot; tail: halfword +0xC0 = 0x15, byte +0xC4 = 0, halfword +0xBC = (it & 0xFFEF) | 0x40;
 *   - second block: t = (lhu tail+4) - 1 stored as a halfword; halfword +0x46 = (0x10 - t) * 2; the halfwords +0x14, +0x16, +0x18 += +0x44, +0x46, +0x48;
 *     the words +0x1C, +0x20, +0x24 = those halfwords (signed) << 16; r = Contact_move_actor(rec); when (r & 0x3F00) == 0 and the word +0xD0 has no bit 0x02000000 (read after the call) it returns;
 *     else byte +0xA = 2 and the third block runs;
 *   - third block: e = Pool_take_small_effect(); when e is not 0: e[0] = 7, e[2] = 0x80, e[3] = 0, Actor_move_by_heading(rec, 0x1000, 0, 0), 8 bytes rec+0x14 -> e+0x38 (after the call);
 *     always: byte +0 &= 0xFD, byte +0xE |= 1, halfword +0xBC = (it | 1) & 0xFFA1.
 *
 * Expectations. (1) `model()`: the asm above in its order on an image of ps1ram, the four callees as **recording doubles** (wraps.h: ft_hook_Bearing_between_svec, ft_hook_Actor_move_by_heading,
 * ft_hook_Contact_move_actor and ft_hook_debris for the allocator; test doubles of pc_functest only): one log record per call (arguments as RAM offsets and values, a snapshot of the record, the player,
 * G0/G1 and the effect record at the call); the bearing doubles return the case's values, the move double may overwrite the player's position, fix and rot.y and the record's x (to show the
 * saved copies are restored and the copy to the effect record comes after the call), the probe double may overwrite the word +0xD0 (to show it is read after the call). The C's call log and the
 * whole of ps1ram must equal the model's. (2) By construction (independent of the model): literal rows of the division, the counter, the states and the final masks. Model-only controls (each must
 * differ from the asm model on at least three cases): no restore of the fix, of rot.y or of the position, rot read after the first bearing, divisor 16, an arithmetic shift for the division,
 * x for z, f58 = 0x800, the counter 0x14, (0x11 - t) * 2, no shift of the words, the f14 test dropped, the f14 mask 0x04000000, f14 read before the call, no state byte 2, no fall-through from
 * state 0, the move sign inverted, the bearing arguments swapped, effect kind 8, e[3] = 1, byte +0 &= 0xFE, no f0E bit, mask 0xFFA3, the effect position copied before the call. */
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

void st09__Stg_jump_toward_player_step(StgRec *rec);

#define REC 0x001F0000u /* the record */
#define EFX 0x001F8000u /* the effect record the allocator returns */
#define PLW 0x000B51B0u /* Player_work */
#define ROT 0x000B5206u /* D_800B5206 = Player_work + 0x56 */
#define FIX 0x000B51CCu /* Player_work_fix = Player_work + 0x1C */
#define G0 0x0011E9A0u  /* St09_jump_step_saved_player_position (8 bytes), St09_jump_step_saved_player_fixed_position follows (16 bytes) */
#define G1 0x0011E9A8u
#define SZ_R 0x100u
#define SZ_P 0x60u
#define SZ_G 0x20u
#define SZ_E 0x60u
#define NFLAW 24
/* field of the record view r / e (offsets are the PS1 record layout) */
#define R(o) (r + (o))
#define E(o) (e + (o))
#define MAXCALL 8

typedef struct {
    long long v[5]; /* kind (1 bearing, 2 move, 3 probe, 4 allocator), then the arguments */
    u8 rec[SZ_R], pl[SZ_P], g[SZ_G], fx[SZ_E];
} Call;
typedef struct {
    int n;
    Call c[MAXCALL];
} Log;

static Log mlog, clog;
static u8 pat_ram[PS1_RAM_SIZE], keep_ram[PS1_RAM_SIZE], img[PS1_RAM_SIZE], alt[PS1_RAM_SIZE];
static u8 keep_scr[PS1_SCRATCH_SIZE];
static s32 cur_ret[3]; /* the two bearings, then the probe */
static int cur_scr;    /* -1: the move and probe doubles leave the memory alone, else the value they scribble */
static u32 cur_w;      /* the word the probe double writes to +0xD0 */
static u32 cur_fx;     /* the allocator's result (a RAM offset, 0 for none) */
static int bear_calls;

static u32 rd16(const u8 *p) { u16 h; memcpy(&h, p, 2); return h; }
static void wr16(u8 *p, u32 v) { u16 h = (u16)v; memcpy(p, &h, 2); }
static u32 rd32(const u8 *p) { u32 w; memcpy(&w, p, 4); return w; }
static void wr32(u8 *p, u32 v) { memcpy(p, &v, 4); }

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
        memcpy(r->pl, ram + PLW, SZ_P);
        memcpy(r->g, ram + G0, SZ_G);
        memcpy(r->fx, ram + EFX, SZ_E);
    }
    l->n++;
}

/* what the move and probe doubles do to the memory (shared by the C's doubles and the model) */
static void fx(u8 *ram, int kind) {
    int i;

    if (cur_scr < 0)
        return;
    if (kind == 2) {
        for (i = 0; i < 24; i++)
            ram[PLW + 0x14 + i] = (u8)(cur_scr + i * 7 + 1); /* PS1-layout: Player_work position, fix */
        wr16(ram + PLW + 0x56, (u32)cur_scr * 3u);          /* PS1-layout */
        wr16(ram + REC + 0x14, (u32)cur_scr ^ 0x5A5Au);     /* PS1-layout */
    } else {
        wr32(ram + REC + 0xD0, cur_w); /* PS1-layout */
    }
}

/* the C's callees */
static s32 h_bear(SVECTOR *a, SVECTOR *b) {
    log_call(&clog, ps1ram, 1, hoff(a), hoff(b), 0, 0);
    return cur_ret[bear_calls++ & 1];
}

static void h_move(u8 *rec, s32 a, s32 b, s32 c) {
    log_call(&clog, ps1ram, 2, hoff(rec), a, b, c);
    fx(ps1ram, 2);
}

static s32 h_probe(u8 *rec) {
    log_call(&clog, ps1ram, 3, hoff(rec), 0, 0, 0);
    fx(ps1ram, 3);
    return cur_ret[2];
}

static long long h_alloc(int kind, long long a, long long b, long long c) {
    (void)a;
    (void)b;
    (void)c;
    FT_CHECK(kind == FTG_31618);
    log_call(&clog, ps1ram, 4, 0, 0, 0, 0);
    return cur_fx != 0 ? (long long)(intptr_t)(ps1ram + cur_fx) : 0;
}

/* the asm on the image `im`; flaw 0 is the asm, 1.. the model-only controls */
static void model(u8 *im, Log *l, unsigned flaw) {
    u8 *r = im + REC;
    unsigned st = (*R(0xA));  /* PS1-layout */
    int bc = 0;
    u32 rot = 0;
    s32 pr;
    u32 f14pre;

    if (st > 2)
        return;
    if (st == 0) {
        s32 dx, dz;

        (*R(0xA)) = 1;                                   /* PS1-layout */
        memcpy(im + G0, im + PLW + 0x14, 8);          /* PS1-layout */
        memcpy(im + G1, im + FIX, 16);                /* PS1-layout */
        rot = rd16(im + ROT);                         /* PS1-layout */
        wr16(R(0x54), 0);                            /* PS1-layout */
        wr16(R(0x58), flaw == 7 ? 0x800 : 0xC00);    /* PS1-layout */
        if (flaw == 18)
            log_call(l, im, 1, REC + 0x14, PLW + 0x14, 0, 0);
        else
            log_call(l, im, 1, PLW + 0x14, REC + 0x14, 0, 0);
        wr16(im + ROT, (u32)cur_ret[bc++ & 1]);       /* PS1-layout */
        if (flaw == 5)
            rot = rd16(im + ROT);                     /* PS1-layout */
        {
            int neg = ((*R(0xE)) & 0x40) != 0; /* PS1-layout */

            if (flaw == 17)
                neg = !neg;
            log_call(l, im, 2, PLW, 0, 0, neg ? 0x800 : -0x800);
        }
        fx(im, 2);
        log_call(l, im, 1, REC + 0x14, PLW + 0x14, 0, 0);
        wr16(R(0x56), (u32)cur_ret[bc++ & 1]);       /* PS1-layout */
        dx = (s16)rd16(im + PLW + 0x14) - (s16)rd16(R(0x14)); /* PS1-layout */
        dz = (s16)rd16(im + PLW + 0x18) - (s16)rd16(R(0x18)); /* PS1-layout */
        if (flaw == 8)
            dz = dx;
        if (flaw == 4) {
            wr16(R(0x44), (u32)(dx >> 5)); /* PS1-layout */
            wr16(R(0x48), (u32)(dz >> 5)); /* PS1-layout */
        } else {
            wr16(R(0x44), (u32)(dx / (flaw == 3 ? 16 : 32))); /* PS1-layout */
            wr16(R(0x48), (u32)(dz / (flaw == 3 ? 16 : 32))); /* PS1-layout */
        }
        if (flaw != 2)
            memcpy(im + PLW + 0x14, im + G0, 8); /* PS1-layout */
        if (flaw != 1)
            memcpy(im + FIX, im + G1, 16);       /* PS1-layout */
        if (flaw != 6)
            wr16(im + ROT, rot);                 /* PS1-layout */
        wr16(R(0xC0), flaw == 9 ? 0x14 : 0x15); /* PS1-layout */
        (*R(0xC4)) = 0;                             /* PS1-layout */
        wr16(R(0xBC), (rd16(R(0xBC)) & 0xFFEFu) | 0x40u); /* PS1-layout */
        if (flaw == 15)
            return;
    }
    if (st <= 1) {
        s32 t = (s32)rd16(R(0xC0)) - 1; /* PS1-layout */

        wr16(R(0xC0), (u32)t);                                          /* PS1-layout */
        wr16(R(0x46), (u32)(((flaw == 10 ? 0x11 : 0x10) - t) * 2));    /* PS1-layout */
        wr16(R(0x14), rd16(R(0x14)) + rd16(R(0x44)));                /* PS1-layout */
        wr16(R(0x16), rd16(R(0x16)) + rd16(R(0x46)));                /* PS1-layout */
        wr16(R(0x18), rd16(R(0x18)) + rd16(R(0x48)));                /* PS1-layout */
        wr32(R(0x1C), flaw == 11 ? (u32)(s32)(s16)rd16(R(0x14)) : (u32)(s32)(s16)rd16(R(0x14)) << 16); /* PS1-layout */
        wr32(R(0x20), flaw == 11 ? (u32)(s32)(s16)rd16(R(0x16)) : (u32)(s32)(s16)rd16(R(0x16)) << 16); /* PS1-layout */
        wr32(R(0x24), flaw == 11 ? (u32)(s32)(s16)rd16(R(0x18)) : (u32)(s32)(s16)rd16(R(0x18)) << 16); /* PS1-layout */
        f14pre = rd32(R(0xD0)); /* PS1-layout */
        log_call(l, im, 3, REC, 0, 0, 0);
        pr = cur_ret[2];
        fx(im, 3);
        {
            int hit = (pr & 0x3F00) != 0;

            if (!hit && flaw != 12)
                hit = ((flaw == 14 ? f14pre : rd32(R(0xD0))) & (flaw == 13 ? 0x04000000u : 0x02000000u)) != 0; /* PS1-layout */
            if (!hit)
                return;
        }
        if (flaw != 16)
            (*R(0xA)) = 2; /* PS1-layout */
    }
    {
        u8 *e;

        log_call(l, im, 4, 0, 0, 0, 0);
        if (cur_fx != 0) {
            e = im + cur_fx;
            e[0] = flaw == 19 ? 8 : 7;  /* PS1-layout */
            e[2] = 0x80;                /* PS1-layout */
            e[3] = flaw == 20 ? 1 : 0;  /* PS1-layout */
            if (flaw == 24)
                memcpy(E(0x38), R(0x14), 8); /* PS1-layout */
            log_call(l, im, 2, REC, 0x1000, 0, 0);
            fx(im, 2);
            if (flaw != 24)
                memcpy(E(0x38), R(0x14), 8); /* PS1-layout */
        }
        r[0] &= flaw == 21 ? 0xFE : 0xFD;                          /* PS1-layout */
        (*R(0xE)) |= flaw == 22 ? 0 : 1;                              /* PS1-layout */
        wr16(R(0xBC), (rd16(R(0xBC)) | 1u) & (flaw == 23 ? 0xFFA3u : 0xFFA1u)); /* PS1-layout */
    }
}

typedef struct {
    u8 st, rec0, f0E;
    s16 rx, ry, rz, px, pz, f44, f46, f48;
    u16 f04, tf00;
    u32 f14;
    s32 b0, b1, pr;
    int scr;
    u32 cw, fx;
} In;

static int run_case(const char *what, u32 seed, const In *in, unsigned seen[NFLAW + 2]) {
    int ok = 1;
    unsigned f;
    u32 k;

    memcpy(ps1ram, pat_ram, PS1_RAM_SIZE);
    for (k = 0; k < SZ_R; k++)
        ps1ram[REC + k] = (u8)((k * 29u + seed) >> 2);
    ps1ram[REC + 0xA] = in->st;                  /* PS1-layout */
    ps1ram[REC + 0] = in->rec0;                  /* PS1-layout */
    ps1ram[REC + 0xE] = in->f0E;                 /* PS1-layout */
    wr16(ps1ram + REC + 0x14, (u32)in->rx);      /* PS1-layout */
    wr16(ps1ram + REC + 0x16, (u32)in->ry);      /* PS1-layout */
    wr16(ps1ram + REC + 0x18, (u32)in->rz);      /* PS1-layout */
    wr16(ps1ram + REC + 0x44, (u32)in->f44);     /* PS1-layout */
    wr16(ps1ram + REC + 0x46, (u32)in->f46);     /* PS1-layout */
    wr16(ps1ram + REC + 0x48, (u32)in->f48);     /* PS1-layout */
    wr16(ps1ram + REC + 0xC0, in->f04);          /* PS1-layout */
    wr16(ps1ram + REC + 0xBC, in->tf00);         /* PS1-layout */
    wr32(ps1ram + REC + 0xD0, in->f14);          /* PS1-layout */
    wr16(ps1ram + PLW + 0x14, (u32)in->px);      /* PS1-layout */
    wr16(ps1ram + PLW + 0x18, (u32)in->pz);      /* PS1-layout */
    memcpy(keep_ram, ps1ram, PS1_RAM_SIZE);
    memset(g_scratch, 0x6B, PS1_SCRATCH_SIZE);
    memcpy(keep_scr, g_scratch, PS1_SCRATCH_SIZE);
    cur_ret[0] = in->b0;
    cur_ret[1] = in->b1;
    cur_ret[2] = in->pr;
    cur_scr = in->scr;
    cur_w = in->cw;
    cur_fx = in->fx;

    memcpy(img, keep_ram, PS1_RAM_SIZE);
    mlog.n = 0;
    model(img, &mlog, 0);

    clog.n = 0;
    bear_calls = 0;
    ft_hook_Bearing_between_svec = h_bear;
    ft_hook_Actor_move_by_heading = h_move;
    ft_hook_Contact_move_actor = h_probe;
    ft_hook_debris = h_alloc;
    st09__Stg_jump_toward_player_step((StgRec *)(ps1ram + REC));
    ft_hook_Bearing_between_svec = NULL;
    ft_hook_Actor_move_by_heading = NULL;
    ft_hook_Contact_move_actor = NULL;
    ft_hook_debris = NULL;

    if (clog.n != mlog.n || memcmp(clog.c, mlog.c, sizeof(Call) * (size_t)(mlog.n < MAXCALL ? mlog.n : MAXCALL)) != 0) {
        fprintf(stderr, "st09 Stg_jump_toward_player_step (%s): the call log differs (%d calls, model %d)\n", what, clog.n, mlog.n);
        ok = 0;
    }
    if (memcmp(ps1ram, img, PS1_RAM_SIZE) != 0) {
        for (k = 0; k < PS1_RAM_SIZE; k++)
            if (ps1ram[k] != img[k]) {
                fprintf(stderr, "st09 Stg_jump_toward_player_step (%s): first difference at ram 0x%X: got 0x%02X, want 0x%02X\n", what, k, ps1ram[k], img[k]);
                break;
            }
        ok = 0;
    }
    if (memcmp(keep_scr, g_scratch, PS1_SCRATCH_SIZE) != 0) {
        fprintf(stderr, "st09 Stg_jump_toward_player_step (%s): a scratchpad store\n", what);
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
    u8 ost, orec0;
    s16 of44, of48, of46, ox;
    u16 of04, otf00;
    int ofx0; /* the effect record's byte 0 after the call, -1: no check */
    int ncalls;
} Lit;

#define NS (-1)
static const Lit lits[] = {
    /* st, rec0, f0E, rx, ry, rz, px, pz, f44, f46, f48, f04, tf00, f14, b0, b1, pr, scr, cw, fx */
    /* state 0, bit 6 set: f44 = (100 + 60) / 32 = 5, f48 = -70 / 32 = -2, counter 0x15 - 1, f46 = (0x10 - 0x14) * 2 = -8, x += 5; four calls */
    {{0, 0x0F, 0x40, -60, 10, 0, 100, -70, 0x1111, 0x2222, 0x3333, 0x30, 0xFFFF, 0, 7, 9, 0, NS, 0, 0}, 1, 0x0F, 5, -2, -8, -55, 0x14, 0xFFEF, -1, 4},
    /* the same without the bit: same results (the move argument is only in the log) */
    {{0, 0x0F, 0x00, -60, 10, 0, 100, -70, 0x1111, 0x2222, 0x3333, 0x30, 0xFFFF, 0, 7, 9, 0, NS, 0, 0}, 1, 0x0F, 5, -2, -8, -55, 0x14, 0xFFEF, -1, 4},
    /* -45 / 32 rounds towards zero: -1; 32 / 32 = 1; the mask: (0x0000 & 0xFFEF) | 0x40 */
    {{0, 0x0F, 0x40, 40, 10, 1, -5, 33, 0x1111, 0x2222, 0x3333, 0x30, 0x0000, 0, 7, 9, 0, NS, 0, 0}, 1, 0x0F, -1, 1, -8, 39, 0x14, 0x0040, -1, 4},
    /* state 1 with a probe hit: the counter 0x10 - 1 = 0xF, f46 = 2, x += 3, state 2, no effect record: two calls; (0x1234 | 1) & 0xFFA1 = 0x1221, byte 0 0xFF & 0xFD */
    {{1, 0xFF, 0x00, 100, 200, 300, 0, 0, 3, 0x2222, -4, 0x10, 0x1234, 0, 7, 9, 0x100, NS, 0, 0}, 2, 0xFD, 3, -4, 2, 103, 0x0F, 0x1221, -1, 2},
    /* state 1, the probe has no hit but the word has bit 0x02000000: state 2 with an effect record (kind 7), three calls; counter 1 - 1 = 0, f46 = 0x20 */
    {{1, 0xFF, 0x00, 100, 200, 300, 0, 0, 3, 0x2222, -4, 0x01, 0x1234, 0x02000000, 7, 9, 0, NS, 0, EFX}, 2, 0xFD, 3, -4, 0x20, 103, 0x00, 0x1221, 7, 3},
    /* state 1, no hit, bit clear: stays in state 1 (one call), the record's other bytes unchanged */
    {{1, 0xFF, 0x00, 100, 200, 300, 0, 0, 3, 0x2222, -4, 0x10, 0x1234, 0x01FFFFFF, 7, 9, 0, NS, 0, EFX}, 1, 0xFF, 3, -4, 2, 103, 0x0F, 0x1234, -1, 1},
    /* the counter 0 wraps to 0xFFFF, f46 = (0x10 + 1) * 2 = 0x22 */
    {{1, 0xFF, 0x00, 100, 200, 300, 0, 0, 3, 0x2222, -4, 0x00, 0x1234, 0x01FFFFFF, 7, 9, 0, NS, 0, 0}, 1, 0xFF, 3, -4, 0x22, 103, 0xFFFF, 0x1234, -1, 1},
    /* state 2: only the third block; counter and f44 untouched */
    {{2, 0xFF, 0x00, 100, 200, 300, 0, 0, 3, 0x2222, -4, 0x05, 0xFFFF, 0, 7, 9, 0, NS, 0, EFX}, 2, 0xFD, 3, -4, 0x2222, 100, 0x05, 0xFFA1, 7, 2},
    /* another state: untouched, no calls */
    {{5, 0xFF, 0x00, 100, 200, 300, 0, 0, 3, 0x2222, -4, 0x05, 0x1234, 0, 7, 9, 0x100, NS, 0, EFX}, 5, 0xFF, 3, -4, 0x2222, 100, 0x05, 0x1234, -1, 0},
};

static u32 rnd_next(u32 *s) {
    *s = *s * 1664525u + 1013904223u;
    return *s >> 8;
}

void functest_st09_Stg_jump_toward_player_step(void) {
    u8 *old_ram = malloc(PS1_RAM_SIZE);
    u8 old_scr[PS1_SCRATCH_SIZE];
    unsigned i, f, seen[NFLAW + 2] = {0};
    u32 k, s = 0x2B7E1516u;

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
        if ((*R(0xA)) != lits[i].ost || r[0] != lits[i].orec0 || (s16)rd16(R(0x44)) != lits[i].of44 || (s16)rd16(R(0x48)) != lits[i].of48 || (s16)rd16(R(0x46)) != lits[i].of46 /* PS1-layout */
            || (s16)rd16(R(0x14)) != lits[i].ox || rd16(R(0xC0)) != lits[i].of04 || rd16(R(0xBC)) != lits[i].otf00 /* PS1-layout */
            || (lits[i].ofx0 >= 0 && ps1ram[EFX] != (u8)lits[i].ofx0) || mlog.n != lits[i].ncalls) {
            fprintf(stderr, "st09 Stg_jump_toward_player_step (%s): by construction: state %u want %u, f44 %d want %d, f48 %d want %d, f46 %d want %d, x %d want %d, count %04X want %04X, tail %04X want %04X, calls %d want %d\n", name, /* PS1-layout */
                    (*R(0xA)), lits[i].ost, (s16)rd16(R(0x44)), lits[i].of44, (s16)rd16(R(0x48)), lits[i].of48, (s16)rd16(R(0x46)), lits[i].of46, (s16)rd16(R(0x14)), lits[i].ox, /* PS1-layout */
                    rd16(R(0xC0)), lits[i].of04, rd16(R(0xBC)), lits[i].otf00, mlog.n, lits[i].ncalls); /* PS1-layout */
            FT_CHECK(0);
        }
    }
    for (i = 0; i < 4000; i++) {
        char name[32];
        In in;

#define NEXT() rnd_next(&s)
#define SPOS() ((s16)(NEXT() % 3u == 0 ? NEXT() : (u32)((s32)(NEXT() % 400u) - 200)))
        {
            u32 pick = NEXT() % 8u;

            in.st = pick < 3 ? 0 : pick < 6 ? 1 : pick == 6 ? 2 : (u8)(3 + NEXT() % 250u);
        }
        in.rec0 = (u8)NEXT();
        in.f0E = (u8)NEXT();
        in.rx = SPOS();
        in.ry = SPOS();
        in.rz = SPOS();
        in.px = SPOS();
        in.pz = SPOS();
        in.f44 = SPOS();
        in.f46 = SPOS();
        in.f48 = SPOS();
        {
            u32 pick = NEXT() % 6u;

            in.f04 = pick == 0 ? 0 : pick == 1 ? 1 : pick == 2 ? 0x16 : (u16)NEXT();
        }
        in.tf00 = (u16)NEXT();
        {
            u32 pick = NEXT() % 4u;

            in.f14 = pick == 0 ? 0 : pick == 1 ? 0x02000000u : pick == 2 ? (NEXT() << 8) & 0x06000000u : NEXT() << 8;
        }
        {
            u32 val = NEXT() << 4;
            u32 sh = NEXT() % 24u;

            in.b0 = (s32)val >> sh;
        }
        {
            u32 val = NEXT() << 4;
            u32 sh = NEXT() % 24u;

            in.b1 = (s32)val >> sh;
        }
        {
            u32 pick = NEXT() % 6u;

            if (pick < 3) {
                in.pr = 0;
            } else if (pick < 5) {
                in.pr = (s32)((NEXT() << 8) & 0x3F00u);
            } else {
                u32 val = NEXT() << 4;
                u32 sh = NEXT() % 24u;

                in.pr = (s32)val >> sh;
            }
        }
        in.scr = NEXT() % 3u == 0 ? (int)(NEXT() & 0xFFFFu) : NS;
        in.cw = NEXT() << 8;
        in.fx = NEXT() % 3u == 0 ? 0 : EFX;
        snprintf(name, sizeof name, "random %u", i);
        FT_CHECK(run_case(name, (u32)NEXT(), &in, seen));
#undef SPOS
#undef NEXT
    }
    for (f = 1; f <= NFLAW; f++) {
        if (seen[f] < 3)
            fprintf(stderr, "st09 Stg_jump_toward_player_step: the model-only control %u differs from the asm on %u cases\n", f, seen[f]);
        FT_CHECK(seen[f] >= 3);
    }
    memcpy(ps1ram, old_ram, PS1_RAM_SIZE);
    memcpy(g_scratch, old_scr, PS1_SCRATCH_SIZE);
    FT_CHECK(memcmp(ps1ram, old_ram, PS1_RAM_SIZE) == 0);
    FT_CHECK(memcmp(g_scratch, old_scr, PS1_SCRATCH_SIZE) == 0);
    free(old_ram);
}
