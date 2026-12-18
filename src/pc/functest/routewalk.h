/* DATA-OK: test fixtures, not game data. The hex literals are record offsets and values derived by hand from the asm. */
/* Equivalence test of the route actor's walk step Stg_route_walk_to_point (352 B, eight copies; m7-stgapply64 r1): one shared body, instantiated per overlay by a small
 * entry file (st03_Stg_route_walk_to_point.c, ... define RW_SYM, RW_NAME, RW_TAB, RW_STEP, RW_ENTRY and include this file). The asm, s0 = rec, s1 = rec + 0x14, s2 = RW_TAB:
 *   if (s16)+0x44 != (s16)+0xEA: +0x44 = +0x44 + +0x4C (halfword store). Actor_move_by_heading(rec, (s16)+0x44, 0, 0); the step callee(rec).
 *   +0xE0 = word +0xDC (stored in the delay slot of the call); d = Math_distance_3s16_rec(rec + 0x14, RW_TAB + byte(+0xEC) * 8); +0xDC = d.
 *   if word +0xE0 (read after the call) < d (signed): byte +0xEC += 1 (stored); when it is then 0xD: byte +9 = 3, +0x4C = 0x200, Sound_queue_command_at(0x180, rec + 0x14), return.
 *   otherwise byte +9 = 2; a = Bearing_between_svec(rec + 0x14, RW_TAB + byte(+0xEC) * 8) & 0xFFF; +0xE4 = a; t = |(s16)+0x56 (read after the call) - a| & 0xFFF;
 *   +0xE6 = t, then 0x1000 - t when t >= 0x800; +0xE8 = (s16)+0xE6 / 2 (rounded toward zero).
 *
 * Expectations. (1) `model()`: the asm above in its order on an image of ps1ram, the callees as **recording doubles** (ft_hook_Actor_move_by_heading, the step callee through
 * ft_gen_hook, Math_distance_3s16_rec through ft_hook_solsw105, ft_hook_Bearing_between_svec, ft_hook_Sound_queue_command_at_word): one log record per call (callee, arguments with pointers as RAM
 * offsets, the value it returns, a snapshot of the record at the call). Each double may then **scribble** on record fields the asm reads after that call (+0xDC, +0xE0,
 * +0xEC, +0x56), so a read moved across a call shows. The C's call log and the whole of ps1ram afterwards equal the model's. (2) By construction (independent of the
 * model): the calls and their order, their arguments, +0xDC = the distance, the end-point and bearing fields. (Reading +0x56 unsigned, or dropping the |.|, is
 * an equivalent mutant here: the 0x800 fold maps t and 0x1000 - t to the same +0xE6, so neither is a control.) Model-only controls (each must differ from the asm model on
 * at least three cases), numbered as in model(): see the flaw list there. */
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

void RW_SYM(StgRec *rec);

#define REC 0x001F0000u
#define TAB RW_TAB /* the route points, 8 bytes each */
#define SZ_R 0x100u
#define NFLAW 20
#define MAXCALL 6
#define K_MOVE 1
#define K_STEP 2
#define K_DIST 3
#define K_BEAR 4
#define K_SND 5

typedef struct {
    int kind;
    long long v[3];
    u8 rec[SZ_R];
} Call;
typedef struct {
    int n;
    Call c[MAXCALL];
} Log;

static Log mlog, clog;
static Log *curlog;
static u8 img[PS1_RAM_SIZE], keep_ram[PS1_RAM_SIZE], alt[PS1_RAM_SIZE];
static u8 keep_scr[PS1_SCRATCH_SIZE];
static s32 ret_bear, dist_delta;
static u8 sc[4][4]; /* per callee kind (K_MOVE..K_BEAR, less 1): the XOR scribble bytes */

static u32 rd16(const u8 *p) { u16 h; memcpy(&h, p, 2); return h; }
static void wr16(u8 *p, u32 v) { u16 h = (u16)v; memcpy(p, &h, 2); }
static u32 rd32(const u8 *p) { u32 w; memcpy(&w, p, 4); return w; }
static void wr32(u8 *p, u32 v) { memcpy(p, &v, 4); }

static u32 hoff(const void *p) {
    const u8 *b = (const u8 *)p;

    if (b == NULL)
        return 0;
    return (b >= ps1ram && b < ps1ram + PS1_RAM_SIZE) ? (u32)(b - ps1ram) : 0xFFFFFFFFu;
}

/* one call of a callee on the image `ram`: the log record (snapshot before the scribble), the scribble, the value it returns */
static long long callee(u8 *ram, Log *l, int kind, long long a, long long b, long long c) {
    u8 *r = ram + REC;
    long long ret = 0;
    Call *k = NULL;

    if (l->n < MAXCALL) {
        k = &l->c[l->n];
        memset(k, 0, sizeof *k);
        k->kind = kind;
        k->v[0] = a; k->v[1] = b; k->v[2] = c;
        memcpy(k->rec, r, SZ_R);
    }
    l->n++;
    switch (kind) { /* PS1-layout: rec +0xDC, +0xE0, +0xEC, +0x56 */
    case K_MOVE: r[0xDC] ^= sc[0][0]; r[0xEC] ^= sc[0][1]; r[0x56] ^= sc[0][2]; break;
    case K_STEP: r[0xDD] ^= sc[1][0]; r[0xEC] ^= sc[1][1]; r[0x57] ^= sc[1][2]; break;
    case K_DIST:
        r[0xE0] ^= sc[2][0]; r[0xE3] ^= sc[2][1]; r[0xEC] ^= sc[2][2]; r[0x56] ^= sc[2][3];
        ret = (s32)(rd32(r + 0xE0) + (u32)dist_delta);
        break;
    case K_BEAR: r[0x56] ^= sc[3][0]; r[0x57] ^= sc[3][1]; r[0xEC] ^= sc[3][2]; ret = ret_bear; break;
    default: break;
    }
    if (k != NULL && (kind == K_DIST || kind == K_BEAR))
        k->v[2] = ret;
    return ret;
}

static void h_move(u8 *rec, s32 a, s32 b, s32 c) { (void)callee(ps1ram, curlog, K_MOVE, hoff(rec), a, (long long)(((unsigned long long)(u32)b << 32) | (u32)c)); }
static s32 h_bear(SVECTOR *a, SVECTOR *b) { return (s32)callee(ps1ram, curlog, K_BEAR, hoff(a), hoff(b), 0); }
static void h_snd(s32 id, void *pos) { (void)callee(ps1ram, curlog, K_SND, id, hoff(pos), 0); }
static long long h_gen(int kind, long long a, long long b, long long c) {
    (void)b;
    (void)c;
    if (kind == RW_STEP)
        return callee(ps1ram, curlog, K_STEP, hoff((const void *)(uintptr_t)a), 0, 0);
    FT_CHECK(0 && "a callee this test does not expect");
    return 0;
}
static long long h_dist(int kind, long long a, long long b, long long c) {
    (void)c;
    if (kind == FTG_302E4)
        return callee(ps1ram, curlog, K_DIST, hoff((const void *)(uintptr_t)a), hoff((const void *)(uintptr_t)b), 0);
    FT_CHECK(0 && "a callee this test does not expect");
    return 0;
}

/* the asm, on the image `ram`, with the model-only control `flaw`:
 *  1 always adds +0x4C; 2 tests +0x44 against +0xE8; 3 passes +0x44 unsigned; 4 no +0xE0 copy; 5 `<=` for `<`; 6 end point 0xC; 7 sound 0x17F; 8 +9 = 2 at the end;
 *  9 +0x4C = 0x100 at the end; 10 threshold 0x7FF; 11 +0xE8 not halved; 12 the fold stores 0xFFF - t; 13 bearing masked 0xFFFF; 14 +0x56 read before the bearing call;
 * 15 bearing aimed at the point byte read before the increment; 16 no step callee; 17 +0xE0 read before the distance call; 18 the point byte not stored back;
 * 19 the move called before the +0x44 update; 20 +0xDC not stored. */
static void model(u8 *ram, Log *l, int flaw) {
    u8 *r = ram + REC;
    s32 f44 = (s16)rd16(r + 0x44); /* PS1-layout */
    s32 d, e0, a, t, f56pre;
    u32 old, i;

    l->n = 0;
    if (flaw == 19)
        (void)callee(ram, l, K_MOVE, REC, (s16)rd16(r + 0x44), 0); /* PS1-layout */
    if (flaw == 1 || f44 != (s16)rd16(r + (flaw == 2 ? 0xE8 : 0xEA))) /* PS1-layout */
        wr16(r + 0x44, (u32)f44 + rd16(r + 0x4C)); /* PS1-layout */
    if (flaw != 19)
        (void)callee(ram, l, K_MOVE, REC, flaw == 3 ? (long long)rd16(r + 0x44) : (long long)(s16)rd16(r + 0x44), 0); /* PS1-layout */
    if (flaw != 16)
        (void)callee(ram, l, K_STEP, REC, 0, 0);
    if (flaw != 4)
        wr32(r + 0xE0, rd32(r + 0xDC)); /* PS1-layout */
    e0 = (s32)rd32(r + 0xE0); /* PS1-layout */
    d = (s32)callee(ram, l, K_DIST, REC + 0x14, TAB + (u32)r[0xEC] * 8, 0); /* PS1-layout */
    if (flaw != 20)
        wr32(r + 0xDC, (u32)d); /* PS1-layout */
    if (flaw != 17)
        e0 = (s32)rd32(r + 0xE0); /* PS1-layout */
    if (!(flaw == 5 ? e0 <= d : e0 < d))
        return;
    old = r[0xEC]; /* PS1-layout */
    i = (old + 1) & 0xFF;
    if (flaw != 18)
        r[0xEC] = (u8)i; /* PS1-layout */
    if (i == (flaw == 6 ? 0xCu : 0xDu)) {
        r[9] = (u8)(flaw == 8 ? 2 : 3); /* PS1-layout */
        wr16(r + 0x4C, flaw == 9 ? 0x100 : 0x200); /* PS1-layout */
        (void)callee(ram, l, K_SND, flaw == 7 ? 0x17F : 0x180, REC + 0x14, 0);
        return;
    }
    r[9] = 2; /* PS1-layout */
    f56pre = (s16)rd16(r + 0x56); /* PS1-layout */
    a = (s32)((u32)callee(ram, l, K_BEAR, REC + 0x14, TAB + (flaw == 15 ? old : (u32)r[0xEC]) * 8, 0) & (flaw == 13 ? 0xFFFFu : 0xFFFu)); /* PS1-layout */
    wr16(r + 0xE4, (u32)a); /* PS1-layout */
    t = (flaw == 14 ? f56pre : (s32)(s16)rd16(r + 0x56)) - a; /* PS1-layout */
    t = (t < 0 ? -t : t) & 0xFFF;
    wr16(r + 0xE6, (u32)t); /* PS1-layout */
    if (t >= (flaw == 10 ? 0x7FF : 0x800))
        wr16(r + 0xE6, (u32)((flaw == 12 ? 0xFFF : 0x1000) - t)); /* PS1-layout */
    wr16(r + 0xE8, flaw == 11 ? rd16(r + 0xE6) : (u32)((s16)rd16(r + 0xE6) / 2)); /* PS1-layout */
}

typedef void StepFn(StgRec *);

static u32 nxt(u32 *s) {
    *s = *s * 1664525u + 1013904223u;
    return *s >> 8;
}

#define PICK(tbl) (tbl)[nxt(&s) % (sizeof(tbl) / sizeof((tbl)[0]))]

static int run_case(const char *what, const char *fn, StepFn *step, u32 seed, unsigned seen[NFLAW + 1]) {
    u32 k, s = seed * 2654435761u + 977u;
    int ok = 1;
    unsigned f, j;
    static const u8 points[] = {0xB, 0xC, 0xC, 0xC, 0xFF, 0x0, 0x5};
    static const s32 deltas[] = {-1, 0, 1, 0x10000, -0x10000, 0x40000000, -0x40000000, 2, -2};
    static const s32 bearing[] = {0, 1, 0x7FF, 0x800, 0xFFF, 0x1000, 0x12345, -1, 0x8000, 0xABC};
    static const s32 gaps[] = {0x7FF, 0x800, 0x801, -0x7FF, -0x800, -0x801, 0, 1, -1, 0xFFF, -0xFFF, 0x1000, 0x17FF, -0x17FF, 0x1801, -0x1801};
    u8 *r;

    memcpy(ps1ram, keep_ram, PS1_RAM_SIZE);
    r = ps1ram + REC;
    for (k = 0; k < SZ_R; k++)
        r[k] = (u8)nxt(&s);
    /* PS1-layout: rec +0x44, +0xEA, +0xEC, +0x56 */
    if ((nxt(&s) & 3) == 0)
        wr16(r + 0xEA, rd16(r + 0x44));
    r[0xEC] = (nxt(&s) & 1) ? PICK(points) : (u8)nxt(&s);
    dist_delta = PICK(deltas);
    ret_bear = PICK(bearing);
    if (nxt(&s) & 1)
        wr16(r + 0x56, (u32)((ret_bear & 0xFFF) + PICK(gaps)));
    memset(sc, 0, sizeof sc);
    if ((nxt(&s) & 3) == 0)
        for (f = 0; f < 4; f++)
            for (j = 0; j < 4; j++)
                sc[f][j] = (nxt(&s) & 1) ? (u8)nxt(&s) : 0;
    memcpy(keep_ram, ps1ram, PS1_RAM_SIZE);
    memset(g_scratch, 0x6B, PS1_SCRATCH_SIZE);
    memcpy(keep_scr, g_scratch, PS1_SCRATCH_SIZE);

    memcpy(img, keep_ram, PS1_RAM_SIZE);
    model(img, &mlog, 0);

    clog.n = 0;
    curlog = &clog;
    ft_hook_Actor_move_by_heading = h_move;
    ft_hook_Bearing_between_svec = h_bear;
    ft_hook_Sound_queue_command_at_word = h_snd;
    ft_gen_hook = h_gen;
    ft_hook_solsw105 = h_dist;
    step((StgRec *)(ps1ram + REC));
    ft_hook_Actor_move_by_heading = NULL;
    ft_hook_Bearing_between_svec = NULL;
    ft_hook_Sound_queue_command_at_word = NULL;
    ft_gen_hook = NULL;
    ft_hook_solsw105 = NULL;

    if (clog.n != mlog.n || memcmp(clog.c, mlog.c, sizeof(Call) * (size_t)(mlog.n < MAXCALL ? mlog.n : MAXCALL)) != 0) {
        fprintf(stderr, "%s (%s, seed %u): the call log differs (%d calls, model %d)\n", fn, what, seed, clog.n, mlog.n);
        ok = 0;
    }
    if (memcmp(ps1ram, img, PS1_RAM_SIZE) != 0) {
        for (k = 0; k < PS1_RAM_SIZE; k++)
            if (ps1ram[k] != img[k]) {
                fprintf(stderr, "%s (%s, seed %u): first difference at ram 0x%X: got 0x%02X, want 0x%02X\n", fn, what, seed, k, ps1ram[k], img[k]);
                break;
            }
        ok = 0;
    }
    if (memcmp(keep_scr, g_scratch, PS1_SCRATCH_SIZE) != 0) {
        fprintf(stderr, "%s (%s): a scratchpad store\n", fn, what);
        ok = 0;
    }

    /* (2) by construction, on the C's result (the initial image is keep_ram) */
    {
        const u8 *o = keep_ram + REC;
        const Call *mv = &clog.c[0], *st = &clog.c[1], *ds = &clog.c[2], *last = &clog.c[3];
        int good = (clog.n == 3 || clog.n == 4) && mv->kind == K_MOVE && st->kind == K_STEP && ds->kind == K_DIST;

        /* PS1-layout: rec +0x09, +0x44, +0x4C, +0xDC, +0xE0, +0xE4, +0xE6, +0xE8, +0xEC */
        good = good && mv->v[0] == REC && mv->v[1] == (s16)rd16(r + 0x44) && mv->v[2] == 0 && st->v[0] == REC &&
               ds->v[0] == REC + 0x14 && ds->v[1] == TAB + (u32)ds->rec[0xEC] * 8 && rd32(ds->rec + 0xE0) == rd32(ds->rec + 0xDC) &&
               rd32(r + 0xDC) == (u32)ds->v[2] &&
               ((s16)rd16(o + 0x44) == (s16)rd16(o + 0xEA) ? rd16(r + 0x44) == rd16(o + 0x44) : rd16(r + 0x44) == ((rd16(o + 0x44) + rd16(o + 0x4C)) & 0xFFFF));
        if (good && clog.n == 3)
            good = r[9] == o[9];
        if (good && clog.n == 4 && last->kind == K_SND)
            good = last->v[0] == 0x180 && last->v[1] == REC + 0x14 && last->rec[9] == 3 && rd16(last->rec + 0x4C) == 0x200 && last->rec[0xEC] == 0xD && r[9] == 3;
        else if (good && clog.n == 4)
            good = last->kind == K_BEAR && last->v[0] == REC + 0x14 && last->v[1] == TAB + (u32)last->rec[0xEC] * 8 && last->rec[9] == 2 &&
                   last->rec[0xEC] != 0xD && rd16(r + 0xE4) == ((u32)last->v[2] & 0xFFF) && rd16(r + 0xE6) <= 0x800 &&
                   rd16(r + 0xE8) == rd16(r + 0xE6) / 2;
        if (!good) {
            fprintf(stderr, "%s (%s, seed %u): by construction: a call or field is wrong (%d calls)\n", fn, what, seed, clog.n);
            ok = 0;
        }
    }

    if (seen)
        for (f = 1; f <= NFLAW; f++) {
            static Log al;

            memcpy(alt, keep_ram, PS1_RAM_SIZE);
            model(alt, &al, (int)f);
            if (memcmp(alt, img, PS1_RAM_SIZE) != 0 || al.n != mlog.n || memcmp(al.c, mlog.c, sizeof(Call) * (size_t)(mlog.n < MAXCALL ? mlog.n : MAXCALL)) != 0)
                seen[f]++;
        }
    return ok;
}

void RW_ENTRY(void) {
    u8 *old_ram = malloc(PS1_RAM_SIZE);
    u8 old_scr[PS1_SCRATCH_SIZE];
    unsigned i, f, seen[NFLAW + 1] = {0};
    u32 k;

    FT_CHECK(old_ram != NULL);
    memcpy(old_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(old_scr, g_scratch, PS1_SCRATCH_SIZE);
    for (k = 0; k < PS1_RAM_SIZE; k++)
        keep_ram[k] = (u8)((k * 2654435761u) >> 24);
    for (i = 0; i < 1500; i++) {
        char name[32];

        snprintf(name, sizeof name, "case %u", i);
        FT_CHECK(run_case(name, RW_NAME, RW_SYM, 0x5300u + i * 7u, seen));
    }
    for (f = 1; f <= NFLAW; f++) {
        if (seen[f] < 3)
            fprintf(stderr, RW_NAME ": the model-only control %u differs from the asm on %u cases\n", f, seen[f]);
        FT_CHECK(seen[f] >= 3);
    }
    FT_CHECK(ft_hook_Actor_move_by_heading == NULL && ft_hook_Bearing_between_svec == NULL && ft_hook_Sound_queue_command_at_word == NULL && ft_gen_hook == NULL && ft_hook_solsw105 == NULL);
    memcpy(ps1ram, old_ram, PS1_RAM_SIZE);
    memcpy(g_scratch, old_scr, PS1_SCRATCH_SIZE);
    free(old_ram);
}
