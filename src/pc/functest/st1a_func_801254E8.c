/* DATA-OK: test fixtures, not game data. The hex literals are RAM offsets and values derived by hand from the asm. */
/* Equivalence test of the FUNCTIONAL `func_801254E8(obj, partner)` of the st1a overlay (src/ovl/st1a/text_80124060.c; the C symbol of the PC build is st1a__func_801254E8): it
 * takes a primitive p = func_8002D464() (the real one: the cursor at scratchpad 0x70, the count D_800988FC, the list D_800BE6D8; with the queue full it returns the RAM address 0)
 * and stores, with step = (partner->f10 - 5) & 0xFF and x, y, z the halfwords at obj + 0x38, 0x3A, 0x3C:
 *   p[1] = 0x2E000000 | step * 8 (step < 0x10), 0x2E000000 | (0x30 - step) * 8 (step >= 0x21), else 0x2E000080;  p[2] = (x - 0x18) & 0xFFFF | (y + 0x24) << 16;
 *   p[3] = 0x3D4860A0;  p[4] = z (signed) - 0x10;  p[5] = 0x2E60BF;  p[6] = 8;  p[7] = 0x7FA0;  p[8] = 8;  p[9] = 0x7FBF.  p[0] is not written.
 *
 * Expectations. `model()` replays that on the synthetic image as a log of writes (the queue bookkeeping of func_8002D464 included: list[count] = cursor, count + 1, cursor + 0x28,
 * unless count >= 0x100 unsigned, then p = 0); the log is applied to a copy of ps1ram and the whole of ps1ram and the scratchpad must equal the C's afterwards. The cases walk the
 * step edges (0x0F/0x10/0x20/0x21/0x30/0x31, the wrap of (f10 - 5) & 0xFF, bits above 8), the halfword edges of x, y, z (sign bit, 0x18, 0x24) and the queue counts around 0x100.
 * Model-only controls (each must differ from the asm model on at least three cases): the thresholds 0x0F and 0x22 (0x11 and 0x20 are equivalent: the ramp is continuous there), 0x31 - step, 0x2E000081, x not masked, y shifted by 15, the
 * offsets 0x17, 0x25 and 0x11, 0x7FA1, p[8] = 9, p[7] omitted, step masked with 0x7F, step * 4, 0x3D4860A1, x and y swapped, z zero-extended, 0x2D in p[1], f10 - 4. */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"
#include "ovl/stgrec.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void st1a__func_801254E8(StgRec *obj, StgRec *partner);

#define COUNT 0x000988FCu /* D_800988FC */
#define LIST 0x000BE6D8u  /* D_800BE6D8 */
#define CUR_OFF 0x70u     /* the cursor in the scratchpad */
#define OBJ 0x001F0000u   /* the record obj */
#define PART 0x001F1000u  /* the record partner */
#define PRIM 0x001F4000u  /* the first primitive */
#define NFLAW 19
#define MAXLOG 32

typedef struct {
    u32 off;
    u32 size;
    u32 val;
} Wr;
typedef struct {
    int n;
    Wr w[MAXLOG];
} Log;

static u32 rd16(const u8 *p) {
    u16 v;
    memcpy(&v, p, 2);
    return v;
}

static u32 rd32(const u8 *p) {
    u32 v;
    memcpy(&v, p, 4);
    return v;
}

static void wr16(u8 *p, u32 v) {
    u16 h = (u16)v;
    memcpy(p, &h, 2);
}

static void wr32(u8 *p, u32 v) {
    memcpy(p, &v, 4);
}

static void put(Log *l, u32 off, u32 val) {
    l->w[l->n].off = off;
    l->w[l->n].size = 4;
    l->w[l->n].val = val;
    l->n++;
}

/* the asm on the image `img` (ps1ram offsets), flaw 0 = the asm; the cursor value `cur` is a PS1 address (KSEG0 base + offset) */
static void model(const u8 *img, u32 cur, u32 count, int flaw, Log *l) {
    u32 cursor = cur, n = count, p, step, w1, x, y, z;

    l->n = 0;
    step = (rd32(img + PART + 0x10) - (flaw == 18 ? 4u : 5u)) & (flaw == 12 ? 0x7Fu : 0xFFu);
    if (n < 0x100u) {
        p = cursor - PS1_KSEG0_BASE;
        put(l, LIST + 4 * n, cursor);
        n++;
        cursor += 0x28;
    } else {
        p = 0;
    }
    if (step < (flaw == 1 ? 0x0Fu : 0x10u)) {
        w1 = (step * (flaw == 13 ? 4u : 8u)) | 0x2E000000u;
    } else if (step >= (flaw == 2 ? 0x22u : 0x21u)) {
        w1 = ((flaw == 3 ? 0x31u : 0x30u) - step) * 8u | 0x2E000000u;
    } else {
        w1 = flaw == 4 ? 0x2E000081u : 0x2E000080u;
    }
    if (flaw == 17) {
        w1 = (w1 & 0x00FFFFFFu) | 0x2D000000u;
    }
    x = rd16(img + OBJ + 0x38);
    y = rd16(img + OBJ + 0x3A);
    z = rd16(img + OBJ + 0x3C);
    if (flaw == 14) {
        u32 t = x;
        x = y;
        y = t;
    }
    put(l, p + 4, w1);
    put(l, p + 8, ((x - (flaw == 6 ? 0x17u : 0x18u)) & (flaw == 5 ? 0xFFFFFFFFu : 0xFFFFu)) | ((y + (flaw == 7 ? 0x25u : 0x24u)) << (flaw == 15 ? 15 : 16)));
    put(l, p + 12, flaw == 16 ? 0x3D4860A1u : 0x3D4860A0u);
    put(l, p + 16, (flaw == 19 ? z : (u32)(s32)(s16)z) - (flaw == 8 ? 0x11u : 0x10u));
    put(l, p + 20, 0x2E60BFu);
    put(l, p + 24, 8);
    if (flaw != 11) {
        put(l, p + 28, flaw == 9 ? 0x7FA1u : 0x7FA0u);
    }
    put(l, p + 32, flaw == 10 ? 9u : 8u);
    put(l, p + 36, 0x7FBFu);
    put(l, COUNT, n);
    put(l, PS1_SCRATCH_BASE + CUR_OFF, cursor); /* scratchpad: applied below */
}

static void apply(u8 *img, u8 *scr, const Log *l) {
    int i;
    for (i = 0; i < l->n; i++) {
        u8 *dst = l->w[i].off >= PS1_SCRATCH_BASE ? scr + (l->w[i].off - PS1_SCRATCH_BASE) : img + l->w[i].off;

        wr32(dst, l->w[i].val);
    }
}

static int same_log(const Log *a, const Log *b) {
    return a->n == b->n && memcmp(a->w, b->w, sizeof(Wr) * (size_t)a->n) == 0;
}

void functest_st1a_func_801254E8(void) {
    u8 *saved = malloc(PS1_RAM_SIZE), *exp = malloc(PS1_RAM_SIZE);
    u8 saved_scr[PS1_SCRATCH_SIZE], exp_scr[PS1_SCRATCH_SIZE];
    u32 s = 0x1254E8u;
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

    for (c = 0; c < 700; c++) {
        static const u32 counts[] = {0, 1, 0x7F, 0xE8, 0xF0, 0xF5, 0xF8, 0xFC, 0xFE, 0xFF, 0x100, 0x101, 1u << 31, 0xFFFFFFFFu};
        static const u32 steps[] = {0, 1, 0x0E, 0x0F, 0x10, 0x11, 0x1F, 0x20, 0x21, 0x22, 0x2F, 0x30, 0x31, 0x80, 0xFF};
        static const u32 halves[] = {0, 1, 0x17, 0x18, 0x19, 0x23, 0x24, 0x25, 0x7FFF, 0x8000, 0xFFE8, 0xFFDC, 0xFFFF, 0xFFF0};
        u32 count = counts[(u32)c % 14u];
        u32 cur = PS1_KSEG0_BASE + PRIM + 0x40u * (u32)(c % 7);
        u32 f10;
        Log lg, ml;
        int k;

        for (k = 0; k < 0x40; k += 4) { /* noise over both records */
            s = s * 1664525u + 1013904223u;
            wr32(ps1ram + OBJ + k, s);
            s = s * 1664525u + 1013904223u;
            wr32(ps1ram + PART + k, s);
        }
        s = s * 1664525u + 1013904223u;
        f10 = 5u + steps[(u32)c % 15u];
        if (c % 4 == 3) { /* bits above the low byte, and plain noise */
            f10 += (s >> 8) << 8;
        } else if (c % 4 == 2) {
            f10 = s;
        }
        if (c < 5) {
            f10 = (1u << 31) + (u32)c;
        }
        wr32(ps1ram + PART + 0x10, f10);
        for (k = 0; k < 3; k++) {
            s = s * 1664525u + 1013904223u;
            wr16(ps1ram + OBJ + 0x38 + 2 * (u32)k, c % 5 == 4 ? s >> 16 : halves[(s >> 16) % 14u]);
        }
        wr32(ps1ram + COUNT, count);
        wr32(g_scratch + CUR_OFF, cur);
        memcpy(exp, ps1ram, PS1_RAM_SIZE);
        memcpy(exp_scr, g_scratch, PS1_SCRATCH_SIZE);

        model(ps1ram, cur, count, 0, &lg);
        apply(exp, exp_scr, &lg);
        for (f = 1; f <= NFLAW; f++) {
            model(ps1ram, cur, count, f, &ml);
            if (!same_log(&lg, &ml)) {
                diff[f]++;
            }
        }

        st1a__func_801254E8((StgRec *)(ps1ram + OBJ), (StgRec *)(ps1ram + PART));
        FT_CHECK(memcmp(ps1ram, exp, PS1_RAM_SIZE) == 0);
        FT_CHECK(memcmp(g_scratch, exp_scr, PS1_SCRATCH_SIZE) == 0);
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
