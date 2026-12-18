/* DATA-OK: test fixtures, not game data. The hex literals are record offsets and values derived by hand from the asm. */
/* Equivalence test of a walker's heading step, the 424 B family (m7-stageasm17 r1; dupes family 110): one shared body, instantiated per overlay by a small wrapper
 * (st03_Stg_route_turn_advance.c, st12_Stg_route_turn_advance.c, ... define WK_SYM, WK_NAME, WK_TAB, WK_SNAP, WK_STEP, WK_ENTRY and include this file). 424 bytes of asm, s0 = rec, s1 = rec + 0xCC (the route block: heading +0xE4, +0xE6, +0xE8, point byte +0xEC):
 *   a = (s16)+0x56, h = (s16)+0xE4. |a - h| >= 0x800 (far): if h < a: n = (a + 0x14) & 0xFFF, else n = (a - 0x14) & 0xFFF; +0x56 = n; snap when |n - h| < 0x800 and
 *     (h < a ? !(n < h) : !(h < n)).
 *   near: if h < a: n = (a - 0x14) & 0xFFF, snap when !(h < n); else n = (a + 0x14) & 0xFFF, snap when !(n < h); +0x56 = n.
 *   snap: +0x56 = h; byte +9 = 3; the snap callee(rec).
 *   then: if (s16)+0xE8 < (s16)+0xE6: +0x44 = +0x44 - +0x4C, else +0x44 + +0x4C (halfword stores); Actor_move_by_heading(rec, (s16)+0x44, 0, 0); the step callee(rec);
 *   +0xE4 = Bearing_between_svec(rec + 0x14, the route table (WK_TAB) + byte(+0xEC) * 8) & 0xFFF.
 *
 * Expectations. (1) `model()`: the asm above in its order on an image of ps1ram, the callees as **recording doubles** (wraps.h: ft_hook_Actor_move_by_heading, ft_hook_Bearing_between_svec, and
 * ft_gen_hook for the snap callee and the step callee): one log record per call (callee, arguments with pointers as RAM offsets, a snapshot of the record at the call). The C's call
 * log and the whole of ps1ram afterwards equal the model's. (2) By construction (independent of the model): the calls and their order, the heading the function ends with, the
 * snapped fields. Model-only controls (each must differ from the asm model on at least three cases): step 0x15; mask 0xFFFF; far threshold 0x7FF; the far directions swapped;
 * the +0xE6/+0xE8 test swapped; +0x44 sent unsigned; the point shifted by 2; the new heading masked 0xFFFF; +9 = 2; the near snap test strict; the far arm without the gap
 * re-check; the new heading not stored; +0x56 read unsigned; no snap callee call; always adding +0x4C. */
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

void WK_SYM(StgRec *rec);

#define REC 0x001F0000u
#define TAB WK_TAB /* the route points, 8 bytes each */
#define SZ_R 0x100u
#define NFLAW 15
#define MAXCALL 6
#define K_SNAP 1
#define K_MOVE 2
#define K_STEP 3
#define K_BEAR 4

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
static s32 ret_bear;

static u32 rd16(const u8 *p) { u16 h; memcpy(&h, p, 2); return h; }
static void wr16(u8 *p, u32 v) { u16 h = (u16)v; memcpy(p, &h, 2); }

static u32 hoff(const void *p) {
    const u8 *b = (const u8 *)p;

    if (b == NULL)
        return 0;
    return (b >= ps1ram && b < ps1ram + PS1_RAM_SIZE) ? (u32)(b - ps1ram) : 0xFFFFFFFFu;
}

static void event(Log *l, const u8 *ram, int kind, long long a, long long b, long long c) {
    Call *k;

    if (l->n < MAXCALL) {
        k = &l->c[l->n];
        memset(k, 0, sizeof *k);
        k->kind = kind;
        k->v[0] = a; k->v[1] = b; k->v[2] = c;
        memcpy(k->rec, ram + REC, SZ_R);
    }
    l->n++;
}

static void h_move(u8 *rec, s32 a, s32 b, s32 c) { event(curlog, ps1ram, K_MOVE, hoff(rec), a, (long long)(((unsigned long long)(u32)b << 32) | (u32)c)); }
static s32 h_bear(SVECTOR *a, SVECTOR *b) {
#ifdef WK_LOCAL_BEARING
    /* This copy passes independent, correctly typed values to the value-only
     * bearing routine. Verify both complete vectors before normalizing the log. */
    u32 point = ps1ram[REC + 0xEC];
    FT_CHECK(memcmp(a, ps1ram + REC + 0x14, sizeof *a) == 0);
    FT_CHECK(memcmp(b, ps1ram + TAB + point * 8, sizeof *b) == 0);
    event(curlog, ps1ram, K_BEAR, REC + 0x14, TAB + point * 8, 0);
#else
    event(curlog, ps1ram, K_BEAR, hoff(a), hoff(b), 0);
#endif
    return ret_bear;
}
static long long h_gen(int kind, long long a, long long b, long long c) {
    (void)b;
    (void)c;
    switch (kind) {
    case WK_SNAP: event(curlog, ps1ram, K_SNAP, hoff((const void *)(uintptr_t)a), 0, 0); break;
    case WK_STEP: event(curlog, ps1ram, K_STEP, hoff((const void *)(uintptr_t)a), 0, 0); break;
    default: FT_CHECK(0 && "a callee this test does not expect"); break;
    }
    return 0;
}

static s32 iabs(s32 v) { return v < 0 ? -v : v; }

/* the asm, on the image `ram`, with the model-only control `flaw` */
static void model(u8 *ram, Log *l, int flaw) {
    u8 *r = ram + REC;
    s32 a = flaw == 13 ? (s32)rd16(r + 0x56) : (s16)rd16(r + 0x56); /* PS1-layout: rec +0x56 */
    s32 h = flaw == 13 ? (s32)rd16(r + 0xE4) : (s16)rd16(r + 0xE4); /* PS1-layout: rec +0xE4 */
    s32 n, f44, lim = flaw == 3 ? 0x7FF : 0x800, step = flaw == 1 ? 0x15 : 0x14;
    u32 mask = flaw == 2 ? 0xFFFFu : 0xFFFu;
    int snap = 0, far = iabs(a - h) >= lim;
    u32 pt;

    l->n = 0;
    if (far) {
        int up = flaw == 4 ? !(h < a) : (h < a);

        n = (s32)((up ? (u32)(a + step) : (u32)(a - step)) & mask);
        wr16(r + 0x56, (u32)n); /* PS1-layout */
        if (flaw == 11 || iabs((s16)n - h) < lim)
            snap = h < a ? !((s16)n < h) : !(h < (s16)n);
    } else if (h < a) {
        n = (s32)((u32)(a - step) & mask);
        wr16(r + 0x56, (u32)n); /* PS1-layout */
        snap = flaw == 10 ? !(h < (s16)n) && (s16)n != h : !(h < (s16)n);
    } else {
        n = (s32)((u32)(a + step) & mask);
        wr16(r + 0x56, (u32)n); /* PS1-layout */
        snap = flaw == 10 ? !((s16)n < h) && (s16)n != h : !((s16)n < h);
    }
    if (snap) {
        wr16(r + 0x56, (u32)h); /* PS1-layout */
        r[9] = (u8)(flaw == 9 ? 2 : 3); /* PS1-layout */
        if (flaw != 14)
            event(l, ram, K_SNAP, REC, 0, 0);
    }
    /* PS1-layout: rec +0xE6, +0xE8, +0x44, +0x4C */
    {
        s16 e6 = (s16)rd16(r + 0xE6); /* PS1-layout */
        s16 e8 = (s16)rd16(r + 0xE8); /* PS1-layout */
        int sub = flaw == 5 ? e6 < e8 : e8 < e6;

        if (flaw == 15)
            sub = 0;
        f44 = (s32)(sub ? rd16(r + 0x44) - rd16(r + 0x4C) : rd16(r + 0x44) + rd16(r + 0x4C)); /* PS1-layout */
        wr16(r + 0x44, (u32)f44); /* PS1-layout */
    }
    event(l, ram, K_MOVE, REC, flaw == 6 ? (long long)rd16(r + 0x44) : (long long)(s16)rd16(r + 0x44), 0); /* PS1-layout */
    event(l, ram, K_STEP, REC, 0, 0);
    pt = r[0xEC]; /* PS1-layout */
    event(l, ram, K_BEAR, REC + 0x14, TAB + (flaw == 7 ? pt * 4 : pt * 8), 0);
    if (flaw != 12)
        wr16(r + 0xE4, (u32)ret_bear & (flaw == 8 ? 0xFFFFu : 0xFFFu)); /* PS1-layout */
}

typedef void StepFn(StgRec *);

static u32 nxt(u32 *s) {
    *s = *s * 1664525u + 1013904223u;
    return *s >> 8;
}

static int run_case(const char *what, const char *fn, StepFn *step, u32 seed, unsigned seen[NFLAW + 1]) {
    u32 k, s = seed * 2654435761u + 977u;
    int ok = 1;
    unsigned f;
    static const s32 delta[] = {0, 1, -1, 0x13, -0x13, 0x14, -0x14, 0x15, -0x15, 0x7F0, -0x7F0, 0x7FF, -0x7FF, 0x800, -0x800, 0x801, -0x801, 0x3E8, 0xFFF, -0xFFF, 0x7EC, -0x7EC, 0x814, -0x814, 0x7FC, -0x7FC, 0x804, -0x804, 0x17EC, -0x17EC, 0x17EB, -0x17EB, 0x17ED, -0x17ED};
    static const u32 base[] = {0, 1, 0x13, 0x14, 0x7FF, 0x800, 0xFEC, 0xFFF, 0x400, 0xC00};
    static const s32 bearing[] = {0, 1, 0x7FFF, 0x8000, 0xFFFF, 0x12345, 0xFFF, 0x1000, -1, 0x123};
    u32 a, h, e6, e8;

    memcpy(ps1ram, keep_ram, PS1_RAM_SIZE);
    for (k = 0; k < SZ_R; k++)
        ps1ram[REC + k] = (u8)nxt(&s);
    a = (nxt(&s) & 3) == 0 ? nxt(&s) & 0xFFFFu : base[nxt(&s) % (sizeof base / sizeof base[0])];
    h = (u32)((s32)a + delta[nxt(&s) % (sizeof delta / sizeof delta[0])]);
    if ((nxt(&s) & 7) == 0)
        h = nxt(&s) & 0xFFFFu;
    #ifdef WK_LOCAL_BEARING
    /* Explicit below/equal/above cases for both the half-turn and step limits. */
    if (seed >= 0x7000u && seed < 0x7000u + 12u * 7u) {
        static const s32 gaps[] = {0x7FF, 0x800, 0x801, -0x7FF, -0x800, -0x801,
                                  0x13, 0x14, 0x15, -0x13, -0x14, -0x15};
        a = 0x400;
        h = a + gaps[(seed - 0x7000u) / 7u];
    }
#endif
    wr16(ps1ram + REC + 0x56, a);
    wr16(ps1ram + REC + 0xE4, h);
    e6 = nxt(&s) & 0xFFFFu;
    e8 = (nxt(&s) & 3) == 0 ? e6 : nxt(&s) & 0xFFFFu;
    wr16(ps1ram + REC + 0xE6, e6);
    wr16(ps1ram + REC + 0xE8, e8);
    ret_bear = bearing[nxt(&s) % (sizeof bearing / sizeof bearing[0])];
    memcpy(keep_ram, ps1ram, PS1_RAM_SIZE);
    memset(g_scratch, 0x6B, PS1_SCRATCH_SIZE);
    memcpy(keep_scr, g_scratch, PS1_SCRATCH_SIZE);

    memcpy(img, keep_ram, PS1_RAM_SIZE);
    curlog = &mlog;
    model(img, &mlog, 0);

    clog.n = 0;
    curlog = &clog;
    ft_hook_Actor_move_by_heading = h_move;
    ft_hook_Bearing_between_svec = h_bear;
    ft_gen_hook = h_gen;
#ifdef WK_LOCAL_BEARING
    ft_st0c_walker_wrap = 1;
#endif
    step((StgRec *)(ps1ram + REC));
#ifdef WK_LOCAL_BEARING
    ft_st0c_walker_wrap = 0;
#endif
    ft_hook_Actor_move_by_heading = NULL;
    ft_hook_Bearing_between_svec = NULL;
    ft_gen_hook = NULL;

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
        const u8 *r = ps1ram + REC, *o = keep_ram + REC;
        /* PS1-layout: rec +0x56, +0xE4 */
        s32 a0 = (s16)rd16(o + 0x56), h0 = (s16)rd16(o + 0xE4);
        int snap = clog.n == 4;
        int good = clog.n == 3 || clog.n == 4;

        if (good) {
            const Call *mv = &clog.c[snap], *st = &clog.c[snap + 1], *br = &clog.c[snap + 2];

            good = mv->kind == K_MOVE && st->kind == K_STEP && br->kind == K_BEAR && br->v[0] == REC + 0x14 && /* PS1-layout */
                   br->v[1] == TAB + (u32)o[0xEC] * 8 && rd16(r + 0xE4) == ((u32)ret_bear & 0xFFF) && /* PS1-layout */
                   mv->v[1] == (s16)rd16(r + 0x44) && /* PS1-layout */
                   (snap ? clog.c[0].kind == K_SNAP && clog.c[0].rec[9] == 3 && (s16)rd16(clog.c[0].rec + 0x56) == h0 && (s16)rd16(r + 0x56) == h0 && r[9] == 3 /* PS1-layout */
                         : (rd16(r + 0x56) == (((u32)a0 + 0x14) & 0xFFF) || rd16(r + 0x56) == (((u32)a0 - 0x14) & 0xFFF)) && r[9] == o[9]); /* PS1-layout */
        }
        if (!good) {
            fprintf(stderr, "%s (%s, seed %u): by construction: a field is wrong (+0x56 0x%X, +0xE4 0x%X)\n", fn, what, seed, (u32)a0 & 0xFFFF, (u32)h0 & 0xFFFF);
            ok = 0;
        }
    }

    if (seen)
        for (f = 1; f <= NFLAW; f++) {
            static Log al;

            memcpy(alt, keep_ram, PS1_RAM_SIZE);
            curlog = &al;
            model(alt, &al, (int)f);
            if (memcmp(alt, img, PS1_RAM_SIZE) != 0 || al.n != mlog.n || memcmp(al.c, mlog.c, sizeof(Call) * (size_t)(mlog.n < MAXCALL ? mlog.n : MAXCALL)) != 0)
                seen[f]++;
        }
    return ok;
}

void WK_ENTRY(void) {
    u8 *old_ram = malloc(PS1_RAM_SIZE);
    u8 old_scr[PS1_SCRATCH_SIZE];
    unsigned i, f, seen[NFLAW + 1] = {0};
    u32 k;

    FT_CHECK(old_ram != NULL);
    memcpy(old_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(old_scr, g_scratch, PS1_SCRATCH_SIZE);
    for (k = 0; k < PS1_RAM_SIZE; k++)
        keep_ram[k] = (u8)((k * 2654435761u) >> 24);
    for (i = 0; i < 1200; i++) {
        char name[32];

        snprintf(name, sizeof name, "case %u", i);
        FT_CHECK(run_case(name, WK_NAME, WK_SYM, 0x7000u + i * 7u, seen));
    }
    for (f = 1; f <= NFLAW; f++) {
        if (seen[f] < 3)
            fprintf(stderr, WK_NAME ": the model-only control %u differs from the asm on %u cases\n", f, seen[f]);
        FT_CHECK(seen[f] >= 3);
    }
    FT_CHECK(ft_hook_Actor_move_by_heading == NULL && ft_hook_Bearing_between_svec == NULL && ft_gen_hook == NULL);
    memcpy(ps1ram, old_ram, PS1_RAM_SIZE);
    memcpy(g_scratch, old_scr, PS1_SCRATCH_SIZE);
    free(old_ram);
}
