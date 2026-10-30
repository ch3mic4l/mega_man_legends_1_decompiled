/* DATA-OK: test fixtures, not game data. The hex literals are RAM offsets and values derived by hand from the asm. */
/* Equivalence test of the FUNCTIONAL `func_80109A38` of the st19 overlay (src/ovl/st19/text_80107898.c; the C symbol of the PC build is st19__func_80109A38): four iterations i = 0..3 over a
 * stage record `arg0` (s3, stepped by 8) and the byte pairs D_80118044[2i] (x) and D_80118045[2i] (y). Each takes a primitive p = func_8002D464() (the real one: the cursor at scratchpad 0x70,
 * the count D_800988FC, the list D_800BE6D8; with the queue full it returns the RAM address 0) and stores, in the asm's order:
 *   p[1] = 0x2E808080; p[2] = word at arg0 + 8i + 0xD4; p[3] = x | y << 8 | 0x3D480000; p[4] = word at arg0 + 8i + 0xD8; p[5] = (x + 0x1F) | y << 8 | 0x2E0000; p[6] = 0x14;
 *   p[7] = x | (y + 0x1F) << 8; p[9] = (x + 0x1F) | (y + 0x1F) << 8 (the sums are plain ints: no byte wrap). p[0] and p[8] are not written.
 *
 * Expectations. `model()` replays that on the synthetic image as a log of word writes (the queue bookkeeping of func_8002D464 included: list[count] = cursor, count + 1, cursor + 0x28, unless
 * count >= 0x100 unsigned, then p = 0); the log is applied to a copy of ps1ram and the whole of ps1ram and the scratchpad must equal the C's afterwards. Model-only controls (each must differ from the
 * asm model on at least three cases): x and y swapped, the two entry words swapped, entry stride 4, table stride 1, no +0x1F in p[5], +0x20 in p[7], p[1] off by one, p[6] = 0x15, p[9] omitted,
 * a store to p[8], three iterations, (x + 0x1F) narrowed to a byte, y << 9 in p[3]. */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void st19__func_80109A38(u8 *arg0);

#define COUNT 0x000988FCu /* D_800988FC */
#define LIST 0x000BE6D8u  /* D_800BE6D8 */
#define TAB 0x00118044u   /* D_80118044 (x) and D_80118045 (y) */
#define CUR_OFF 0x70u     /* the cursor in the scratchpad */
#define REC 0x001F0000u   /* the record arg0 */
#define PRIM 0x001F4000u  /* the first primitive */
#define NFLAW 14
#define MAXLOG 128

typedef struct {
    u32 off;
    u32 val;
} Wr;
typedef struct {
    int n;
    Wr w[MAXLOG];
} Log;

static u32 rd32(const u8 *p) {
    u32 v;
    memcpy(&v, p, 4);
    return v;
}

static void wr32(u8 *p, u32 v) {
    memcpy(p, &v, 4);
}

static void put(Log *l, u32 off, u32 val) {
    l->w[l->n].off = off;
    l->w[l->n].val = val;
    l->n++;
}

/* the asm on the image `img` (ps1ram offsets), flaw 0 = the asm; the cursor value `cur` is a PS1 address (KSEG0 base + offset) */
static void model(const u8 *img, u32 rec, u32 cur, u32 count, int flaw, Log *l) {
    int i, iters = flaw == 11 ? 3 : 4;
    u32 cursor = cur, n = count;

    l->n = 0;
    for (i = 0; i < iters; i++) {
        u32 j = flaw == 4 ? (u32)i : 2u * (u32)i;
        u32 x = img[TAB + j], y = img[TAB + 1 + j], p, e0, e1;
        u32 stride = flaw == 3 ? 4u : 8u;

        if (flaw == 1) {
            u32 t = x;
            x = y;
            y = t;
        }
        if (n < 0x100u) {
            p = cursor - PS1_KSEG0_BASE;
            put(l, LIST + 4 * n, cursor);
            n++;
            cursor += 0x28;
        } else {
            p = 0;
        }
        e0 = rd32(img + rec + 0xD4 + stride * (u32)i);
        e1 = rd32(img + rec + 0xD8 + stride * (u32)i);
        if (flaw == 2) {
            u32 t = e0;
            e0 = e1;
            e1 = t;
        }
        put(l, p + 4, flaw == 7 ? 0x2E808081u : 0x2E808080u);
        put(l, p + 8, e0);
        put(l, p + 12, x | (y << (flaw == 13 ? 9 : 8)) | 0x3D480000u);
        put(l, p + 16, e1);
        put(l, p + 20, (flaw == 5 ? x : (flaw == 12 ? ((x + 0x1Fu) & 0xFFu) : x + 0x1Fu)) | (y << 8) | 0x2E0000u);
        put(l, p + 24, flaw == 8 ? 0x15u : 0x14u);
        put(l, p + 28, x | ((y + (flaw == 6 ? 0x20u : 0x1Fu)) << 8));
        if (flaw == 10) {
            put(l, p + 32, 0);
        }
        if (flaw != 9) {
            put(l, p + 36, (x + 0x1Fu) | ((y + 0x1Fu) << 8));
        }
    }
    put(l, COUNT, n);
    put(l, PS1_SCRATCH_BASE + CUR_OFF, cursor); /* scratchpad: applied below */
}

static void apply(u8 *img, u8 *scr, const Log *l) {
    int i;
    for (i = 0; i < l->n; i++) {
        if (l->w[i].off >= PS1_SCRATCH_BASE) {
            wr32(scr + (l->w[i].off - PS1_SCRATCH_BASE), l->w[i].val);
        } else {
            wr32(img + l->w[i].off, l->w[i].val);
        }
    }
}

static int same_log(const Log *a, const Log *b) {
    return a->n == b->n && memcmp(a->w, b->w, sizeof(Wr) * (size_t)a->n) == 0;
}

void functest_st19_func_80109A38(void) {
    u8 *saved = malloc(PS1_RAM_SIZE), *exp = malloc(PS1_RAM_SIZE);
    u8 saved_scr[PS1_SCRATCH_SIZE], exp_scr[PS1_SCRATCH_SIZE];
    u32 s = 0x109A38u;
    int diff[NFLAW] = {0};
    int c, f;

    FT_CHECK(saved != NULL && exp != NULL);
    if (saved == NULL || exp == NULL) {
        free(saved);
        free(exp);
        return;
    }
    memcpy(saved, ps1ram, PS1_RAM_SIZE);
    memcpy(saved_scr, g_scratch, PS1_SCRATCH_SIZE);

    for (c = 0; c < 300; c++) {
        static const u32 counts[] = {0, 1, 0x7F, 0xF0, 0xFC, 0xFD, 0xFE, 0xFF, 0x100, 0x101, 1u << 31, 0xFFFFFFFFu};
        u32 count = counts[(u32)c % 12u];
        u32 cur = PS1_KSEG0_BASE + PRIM + 0x40u * (u32)(c % 7);
        Log lg, ml;
        int k;

        for (k = 0; k < 0x100; k += 4) { /* noise over the record (and the entries) */
            s = s * 1664525u + 1013904223u;
            wr32(ps1ram + REC + k, s);
        }
        for (k = 0; k < 8; k++) { /* the byte pairs: noise, with the extremes in */
            s = s * 1664525u + 1013904223u;
            ps1ram[TAB + k] = (c % 5 == 0 && k < 4) ? 0xFFu : (c % 5 == 1 ? (u8)(0xE0u + (u32)k) : (u8)(s >> 16));
        }
        wr32(ps1ram + COUNT, count);
        wr32(g_scratch + CUR_OFF, cur);
        memcpy(exp, ps1ram, PS1_RAM_SIZE);
        memcpy(exp_scr, g_scratch, PS1_SCRATCH_SIZE);

        model(ps1ram, REC, cur, count, 0, &lg);
        apply(exp, exp_scr, &lg);
        for (f = 1; f < NFLAW; f++) {
            model(ps1ram, REC, cur, count, f, &ml);
            if (!same_log(&lg, &ml)) {
                diff[f]++;
            }
        }

        st19__func_80109A38(ps1ram + REC);
        FT_CHECK(memcmp(ps1ram, exp, PS1_RAM_SIZE) == 0);
        FT_CHECK(memcmp(g_scratch, exp_scr, PS1_SCRATCH_SIZE) == 0);
        memcpy(ps1ram, saved, PS1_RAM_SIZE);
        memcpy(g_scratch, saved_scr, PS1_SCRATCH_SIZE);
    }
    for (f = 1; f < NFLAW; f++) {
        FT_CHECK(diff[f] >= 3);
    }
    memcpy(ps1ram, saved, PS1_RAM_SIZE);
    memcpy(g_scratch, saved_scr, PS1_SCRATCH_SIZE);
    free(saved);
    free(exp);
}
