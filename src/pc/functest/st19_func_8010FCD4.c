/* DATA-OK: test fixtures, not game data. The hex literals are RAM offsets and values derived by hand from the asm. */
/* Equivalence test of the FUNCTIONAL `func_8010FCD4(rec)` of the st19 overlay (src/ovl/st19/text_8010F628.c; the C symbol of the PC build is st19__func_8010FCD4): sixteen iterations
 * i = 0..15 over the counter bytes rec[0x28 + 2i]. Each steps its counter (b < 0x80 ? b + 1 : 0 = nb, stored back), then takes a primitive p = func_8002D464() (the real one: the cursor at
 * scratchpad 0x70, the count D_800988FC, the list D_800BE6D8; with the queue full it returns the RAM address 0) and stores, in the asm's order:
 *   c = (0x40 - (nb >> 3 << 2)) & 0xFF;  r = (rsin((rec[0x0E] & 0x7F) << 5) * 0x3C >> 12) + 0x50;
 *   p[1] = 0x2E000000 | c << 16 | c << 8 | c;  p[2] = x | y << 16 with x = lhu rec+0x1C + (rsin(nb << 3) * r >> 12) and y = lhu rec+0x1E - (nb << 2) (both low halfwords);
 *   p[3] = 0x3D480040;  the halfword at p + 0x10 = lhu rec+0x20 (p[4]'s high half is stack garbage in the asm and the C alike: not checked);  p[5] = 0x2E005F;
 *   p[6] = (nb >> 1) + 0x14;  p[7] = 0x1F40;  p[8] = 0;  p[9] = 0x1F5F. p[0] is not written.
 *
 * Expectations. `model()` replays that on the synthetic image as a log of writes (the queue bookkeeping of func_8002D464 included: list[count] = cursor, count + 1, cursor + 0x28, unless
 * count >= 0x100 unsigned, then p = 0), calling the real rsin on a quarter-wave table the test fills with a ramp plus noise; the log is applied to a copy of ps1ram and the whole of ps1ram
 * and the scratchpad must equal the C's afterwards (except the unchecked halfword above). Model-only controls (each must differ from the asm model on at least three cases): the counter
 * threshold 0x81, the reset value 1, c from nb >> 2, c from 0x48, the first rsin angle << 4, 0x3D for 0x3C, 0x4F for 0x50, x shifted by 11, x from rsin(nb << 2), y from
 * nb << 3, 0x2D in p[1], p[6] + 0x15, p[6] from nb >> 2, fifteen iterations, the halfword from rec + 0x22, x and y swapped, 0x3D480041, 0x1F41, p[9] omitted, the counter not stored back,
 * p[8] = 1, 0x2E005E, x and y from the old counter. */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void st19__func_8010FCD4(u8 *arg0);
s32 rsin(s32 a);

#define COUNT 0x000988FCu /* D_800988FC */
#define LIST 0x000BE6D8u  /* D_800BE6D8 */
#define SINTAB 0x00092348u /* D_80092348: the quarter-wave table the PC's rsin reads (1,025 halfwords) */
#define CUR_OFF 0x70u     /* the cursor in the scratchpad */
#define REC 0x001F0000u   /* the record arg0 */
#define PRIM 0x001F4000u  /* the first primitive */
#define NFLAW 25
#define MAXLOG 256

typedef struct {
    u32 off;
    u32 size;
    u32 val;
} Wr;
typedef struct {
    int n;
    Wr w[MAXLOG];
    u32 hole[16]; /* the p + 0x12 offsets (the unchecked halves) */
    int nholes;
} Log;

static u32 rd16(const u8 *p) {
    u16 v;
    memcpy(&v, p, 2);
    return v;
}

static void wr16(u8 *p, u32 v) {
    u16 h = (u16)v;
    memcpy(p, &h, 2);
}

static void wr32(u8 *p, u32 v) {
    memcpy(p, &v, 4);
}

static void put(Log *l, u32 off, u32 size, u32 val) {
    l->w[l->n].off = off;
    l->w[l->n].size = size;
    l->w[l->n].val = val;
    l->n++;
}

/* the asm on the image `img` (ps1ram offsets), flaw 0 = the asm; the cursor value `cur` is a PS1 address (KSEG0 base + offset) */
static void model(const u8 *img, u32 rec, u32 cur, u32 count, int flaw, Log *l) {
    int i, iters = flaw == 15 ? 15 : 16;
    u32 cursor = cur, n = count;

    l->n = 0;
    l->nholes = 0;
    for (i = 0; i < iters; i++) {
        u32 b = img[rec + 0x28 + 2 * (u32)i], nb, c, r, x, y, lo, s3, p;
        s32 a1 = (s32)(((u32)img[rec + 0x0E] & (flaw == 6 ? 0xFFu : 0x7Fu)) << (flaw == 5 ? 4 : 5));
        u32 xb;

        nb = b < (flaw == 1 ? 0x81u : 0x80u) ? b + 1 : (flaw == 2 ? 1u : 0u);
        if (flaw != 22) {
            put(l, rec + 0x28 + 2 * (u32)i, 1, nb);
        }
        c = ((flaw == 4 ? 0x48u : 0x40u) - (((nb >> (flaw == 3 ? 2 : 3))) << 2)) & 0xFFu;
        r = (u32)(((rsin(a1) * (flaw == 7 ? 0x3D : 0x3C)) >> 12) + (flaw == 8 ? 0x4F : 0x50)) & 0xFFFFu;
        xb = flaw == 25 || flaw == 24 ? b : nb;
        x = (rd16(img + rec + 0x1C) + (u32)((rsin((s32)(xb << (flaw == 10 ? 2 : 3))) * (s32)r) >> (flaw == 9 ? 11 : 12))) & 0xFFFFu;
        y = (rd16(img + rec + 0x1E) - ((flaw == 25 ? b : nb) << (flaw == 11 ? 3 : 2))) & 0xFFFFu;
        lo = rd16(img + rec + (flaw == 16 ? 0x22u : 0x20u));
        s3 = ((flaw == 14 ? nb >> 2 : nb >> 1) + (flaw == 13 ? 0x15u : 0x14u)) & 0xFFFFu;
        if (flaw == 17) {
            u32 t = x;
            x = y;
            y = t;
        }
        if (n < 0x100u) {
            p = cursor - PS1_KSEG0_BASE;
            put(l, LIST + 4 * n, 4, cursor);
            n++;
            cursor += 0x28;
        } else {
            p = 0;
        }
        put(l, p + 4, 4, (flaw == 12 ? 0x2D000000u : 0x2E000000u) | c << 16 | c << 8 | c);
        put(l, p + 8, 4, x | y << 16);
        put(l, p + 12, 4, flaw == 18 ? 0x3D480041u : 0x3D480040u);
        put(l, p + 16, 2, lo);
        if (l->nholes < 16) {
            l->hole[l->nholes++] = p + 18;
        }
        put(l, p + 20, 4, flaw == 23 ? 0x2E005Eu : 0x2E005Fu);
        put(l, p + 24, 4, s3);
        put(l, p + 28, 4, flaw == 19 ? 0x1F41u : 0x1F40u);
        put(l, p + 32, 4, flaw == 21 ? 1u : 0u);
        if (flaw != 20) {
            put(l, p + 36, 4, 0x1F5Fu);
        }
    }
    put(l, COUNT, 4, n);
    put(l, PS1_SCRATCH_BASE + CUR_OFF, 4, cursor); /* scratchpad: applied below */
}

static void apply(u8 *img, u8 *scr, const Log *l) {
    int i;
    for (i = 0; i < l->n; i++) {
        u8 *dst = l->w[i].off >= PS1_SCRATCH_BASE ? scr + (l->w[i].off - PS1_SCRATCH_BASE) : img + l->w[i].off;

        if (l->w[i].size == 1) {
            *dst = (u8)l->w[i].val;
        } else if (l->w[i].size == 2) {
            wr16(dst, l->w[i].val);
        } else {
            wr32(dst, l->w[i].val);
        }
    }
}

static int same_log(const Log *a, const Log *b) {
    return a->n == b->n && memcmp(a->w, b->w, sizeof(Wr) * (size_t)a->n) == 0;
}

void functest_st19_func_8010FCD4(void) {
    u8 *saved = malloc(PS1_RAM_SIZE), *exp = malloc(PS1_RAM_SIZE);
    u8 saved_scr[PS1_SCRATCH_SIZE], exp_scr[PS1_SCRATCH_SIZE];
    u32 s = 0x10FCD4u;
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

    for (c = 0; c < 300; c++) {
        static const u32 counts[] = {0, 1, 0x7F, 0xE8, 0xF0, 0xF5, 0xF8, 0xFC, 0xFE, 0xFF, 0x100, 0x101, 1u << 31, 0xFFFFFFFFu};
        static const u8 edge[] = {0x7E, 0x7F, 0x80, 0x81, 0xFF, 0x00, 0x01, 0x40};
        u32 count = counts[(u32)c % 14u];
        u32 cur = PS1_KSEG0_BASE + PRIM + 0x40u * (u32)(c % 7);
        Log lg, ml;
        int k;

        for (k = 0; k < 1025; k++) { /* the quarter-wave table: a ramp with noise (0..4099) */
            s = s * 1664525u + 1013904223u;
            wr16(ps1ram + SINTAB + 2 * (u32)k, 4u * (u32)k + ((s >> 16) & 3u));
        }
        for (k = 0; k < 0x50; k += 4) { /* noise over the record */
            s = s * 1664525u + 1013904223u;
            wr32(ps1ram + REC + k, s);
        }
        for (k = 0; k < 16; k++) { /* the counter bytes: noise, the edges in on most cases */
            s = s * 1664525u + 1013904223u;
            if (c % 3 != 2) {
                ps1ram[REC + 0x28 + 2 * (u32)k] = edge[(s >> 20) & 7u];
            }
        }
        wr32(ps1ram + COUNT, count);
        wr32(g_scratch + CUR_OFF, cur);
        memcpy(exp, ps1ram, PS1_RAM_SIZE);
        memcpy(exp_scr, g_scratch, PS1_SCRATCH_SIZE);

        model(ps1ram, REC, cur, count, 0, &lg);
        apply(exp, exp_scr, &lg);
        for (f = 1; f <= NFLAW; f++) {
            model(ps1ram, REC, cur, count, f, &ml);
            if (!same_log(&lg, &ml)) {
                diff[f]++;
            }
        }

        st19__func_8010FCD4(ps1ram + REC);
        for (k = 0; k < lg.nholes; k++) { /* the unchecked halfword: take the C's */
            memcpy(exp + lg.hole[k], ps1ram + lg.hole[k], 2);
        }
        FT_CHECK(memcmp(ps1ram, exp, PS1_RAM_SIZE) == 0);
        FT_CHECK(memcmp(g_scratch, exp_scr, PS1_SCRATCH_SIZE) == 0);
        memcpy(ps1ram, saved, PS1_RAM_SIZE);
        memcpy(g_scratch, saved_scr, PS1_SCRATCH_SIZE);
    }
    for (f = 1; f <= NFLAW; f++) {
        if (f != 6) { /* flaw 6 (no & 0x7F) is equivalent: rsin masks the angle to 12 bits, and 0x80 << 5 is 0x1000 */
            FT_CHECK(diff[f] >= 3);
        }
    }
    memcpy(ps1ram, saved, PS1_RAM_SIZE);
    memcpy(g_scratch, saved_scr, PS1_SCRATCH_SIZE);
    free(saved);
    free(exp);
}
