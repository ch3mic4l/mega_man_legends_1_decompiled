/* DATA-OK: test fixtures, not game data. The hex literals are RAM offsets and values derived by hand from the asm. */
/* Equivalence test of the FUNCTIONAL `func_801067CC(arg0)` of the st06 overlay (src/ovl/st06/text_80106618.c; the C symbol of the PC build is st06__func_801067CC), the stage init:
 *   func_8001E6C0(0, 0, 0);  D_800BC7F0 = &D_80124484;  *(u32 *)(arg0 + 0xA4) = &D_801245B0;
 *   twice (rec = &D_80124434, then rec + 0x14): p = func_8001EAE8(rec); p[6] &= 0xDF;
 *   D_800B51B8 = 3 (byte);  D_800B51B9 = 1 (byte);  D_800B51BC = 0 (word).
 *
 * Expectations. Both main-EXE callees are observed through the generic recording hook (ft_gen_hook with ft_st1a_wrap set): the hook logs each call (kind and arguments, the record as an offset
 * into ps1ram) and makes func_8001EAE8 return a record of the test's choosing (ft_eae8_ret; the two spawned records are sometimes the same one). `model()` replays the asm as the call trace plus
 * a log of writes; the log is applied to a copy of ps1ram and the whole of it must equal the C's afterwards, and the traces must be equal. Model-only controls (each must differ from the asm
 * model on at least three cases): mask 0xEF, mask 0xDE, one iteration, three iterations, stride 0x15, stride 0x10, the table start +4, D_800B51B8 = 2, D_800B51B9 = 0, D_800B51BC = 1, the two
 * bytes swapped, D_800BC7F0 from D_801245B0, +0xA4 from D_80124484, func_8001E6C0(0, 0, 1), func_8001E6C0 after the loop, only the first record cleared, only the second cleared, byte +7 cleared. */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"
#include "ovl/stgrec.h"
#include "wraps.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void st06__func_801067CC(StgHdlRec *arg0);

#define TBL 0x00124434u   /* D_80124434: the first record */
#define TBL_A 0x00124484u /* D_80124484 */
#define TBL_B 0x001245B0u /* D_801245B0 */
#define BC7F0 0x000BC7F0u
#define B51B8 0x000B51B8u
#define B51B9 0x000B51B9u
#define B51BC 0x000B51BCu
#define ARG 0x001F0000u
#define SPAWN 0x001F4000u /* the records func_8001EAE8 hands back */
#define NFLAW 18
#define MAXLOG 16
#define MAXEV 8

typedef struct {
    u32 off;
    u32 size;
    u32 val;
} Wr;
typedef struct {
    int n;
    Wr w[MAXLOG];
} Log;
typedef struct {
    int kind;
    long long a, b, c;
} Ev;
typedef struct {
    int n;
    Ev e[MAXEV];
} Trace;

static u32 spawn[3]; /* the records the next calls of func_8001EAE8 return (ps1ram offsets) */
static int n_eae;
static Trace got;

static void wr32(u8 *p, u32 v) {
    memcpy(p, &v, 4);
}

static void put(Log *l, u32 off, u32 size, u32 val) {
    l->w[l->n].off = off;
    l->w[l->n].size = size;
    l->w[l->n].val = val;
    l->n++;
}

static void ev(Trace *t, int kind, long long a, long long b, long long c) {
    memset(&t->e[t->n], 0, sizeof(Ev));
    t->e[t->n].kind = kind;
    t->e[t->n].a = a;
    t->e[t->n].b = b;
    t->e[t->n].c = c;
    t->n++;
}

static long long hook(int kind, long long a, long long b, long long c) {
    if (kind == FTG_E6C0) {
        ev(&got, kind, a, b, c);
    } else if (kind == FTG_EAE8) {
        ev(&got, kind, a - (long long)(intptr_t)ps1ram, b, c);
        ft_eae8_ret = ps1ram + spawn[n_eae < 2 ? n_eae : 2];
        n_eae++;
    } else {
        ev(&got, -1, a, b, c);
    }
    return 0;
}

/* the asm on the image `img` (ps1ram offsets), flaw 0 = the asm */
static void model(const u8 *img, u32 arg, int flaw, Log *l, Trace *t) {
    int i, iters = flaw == 2 ? 1 : flaw == 16 ? 3 : 2;
    u32 rec = TBL + (flaw == 10 ? 4u : 0u), stride = flaw == 3 ? 0x15u : flaw == 4 ? 0x10u : 0x14u;

    l->n = 0;
    t->n = 0;
    if (flaw != 15) {
        ev(t, FTG_E6C0, 0, 0, flaw == 13 ? 1 : 0);
    }
    put(l, BC7F0, 4, PS1_KSEG0_BASE + (flaw == 8 ? TBL_B : TBL_A));
    put(l, arg + 0xA4, 4, PS1_KSEG0_BASE + (flaw == 9 ? TBL_A : TBL_B));
    for (i = 0; i < iters; i++) {
        u32 p = spawn[i < 2 ? i : 2], bo = flaw == 18 ? 7u : 6u;
        u32 mask = flaw == 1 ? 0xEFu : flaw == 17 ? 0xDEu : 0xDFu;
        int clear = !(flaw == 14 && i == 0) && !(flaw == 12 && i == 1);

        ev(t, FTG_EAE8, rec, 0, 0);
        /* the load of the byte sees the earlier clear when both are the same record: the log is applied in order, so read the image plus the earlier log entries */
        {
            u32 cur = img[p + bo], k;

            for (k = 0; k < (u32)l->n; k++) {
                if (l->w[k].off == p + bo && l->w[k].size == 1) {
                    cur = l->w[k].val;
                }
            }
            if (clear) {
                put(l, p + bo, 1, cur & mask);
            }
        }
        rec += stride;
    }
    if (flaw == 15) {
        ev(t, FTG_E6C0, 0, 0, 0);
    }
    put(l, B51B8, 1, flaw == 5 ? 2u : flaw == 11 ? 1u : 3u);
    put(l, B51B9, 1, flaw == 6 ? 0u : flaw == 11 ? 3u : 1u);
    put(l, B51BC, 4, flaw == 7 ? 1u : 0u);
}

static void apply(u8 *img, const Log *l) {
    int i;
    for (i = 0; i < l->n; i++) {
        if (l->w[i].size == 1) {
            img[l->w[i].off] = (u8)l->w[i].val;
        } else {
            wr32(img + l->w[i].off, l->w[i].val);
        }
    }
}

static int same_log(const Log *a, const Log *b) {
    return a->n == b->n && memcmp(a->w, b->w, sizeof(Wr) * (size_t)a->n) == 0;
}

static int same_trace(const Trace *a, const Trace *b) {
    return a->n == b->n && memcmp(a->e, b->e, sizeof(Ev) * (size_t)a->n) == 0;
}

void functest_st06_func_801067CC(void) {
    u8 *saved = malloc(PS1_RAM_SIZE), *exp = malloc(PS1_RAM_SIZE);
    u8 saved_scr[PS1_SCRATCH_SIZE];
    u32 s = 0x1067CCu;
    int diff[NFLAW + 1] = {0};
    int c, f;

    FT_CHECK(saved != NULL && exp != NULL);
    if (saved == NULL || exp == NULL) {
        free(saved);
        free(exp);
        return;
    }
    memcpy(saved, ps1ram, PS1_RAM_SIZE);
    memcpy(saved_scr, g_scratch, PS1_SCRATCH_SIZE);

    for (c = 0; c < 200; c++) {
        Log lg;
        Trace mt, tr;
        int k;

        for (k = 0; k < 3; k++) {
            spawn[k] = SPAWN + 0x40u * (u32)k;
        }
        if (c % 4 == 1) { /* both calls return the same record */
            spawn[1] = spawn[0];
        }
        if (c % 4 == 2) { /* the second spawned record sits just after the first (a byte +6 / +7 neighbour) */
            spawn[1] = spawn[0] + 1;
        }
        for (k = 0; k < 0x180; k += 4) { /* noise over the spawned records, the argument and the stores' targets */
            s = s * 1664525u + 1013904223u;
            wr32(ps1ram + SPAWN + k, s);
        }
        for (k = 0; k < 0xA8; k += 4) {
            s = s * 1664525u + 1013904223u;
            wr32(ps1ram + ARG + k, s);
        }
        for (k = 0; k < 4; k++) {
            s = s * 1664525u + 1013904223u;
            wr32(ps1ram + BC7F0, s);
            wr32(ps1ram + B51B8, s ^ 0x5A5A5A5Au);
            wr32(ps1ram + B51BC, s * 7u);
        }
        memcpy(exp, ps1ram, PS1_RAM_SIZE);

        model(ps1ram, ARG, 0, &lg, &mt);
        apply(exp, &lg);
        for (f = 1; f <= NFLAW; f++) {
            Log fl;
            Trace ft;

            model(ps1ram, ARG, f, &fl, &ft);
            if (!same_log(&lg, &fl) || !same_trace(&mt, &ft)) {
                diff[f]++;
            }
        }

        got.n = 0;
        n_eae = 0;
        ft_st1a_wrap = 1;
        ft_gen_hook = hook;
        st06__func_801067CC((StgHdlRec *)(ps1ram + ARG));
        ft_gen_hook = NULL;
        ft_st1a_wrap = 0;
        ft_eae8_ret = NULL;
        tr = got;
        FT_CHECK(same_trace(&mt, &tr));
        FT_CHECK(memcmp(ps1ram, exp, PS1_RAM_SIZE) == 0);
        memcpy(ps1ram, saved, PS1_RAM_SIZE);
        memcpy(g_scratch, saved_scr, PS1_SCRATCH_SIZE);
    }
    for (f = 1; f <= NFLAW; f++) {
        FT_CHECK(diff[f] >= 3);
    }
    memcpy(ps1ram, saved, PS1_RAM_SIZE);
    memcpy(g_scratch, saved_scr, PS1_SCRATCH_SIZE);
    free(saved);
    free(exp);
}
