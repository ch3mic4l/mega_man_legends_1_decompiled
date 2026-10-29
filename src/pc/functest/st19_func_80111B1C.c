/* DATA-OK: test fixtures, not game data. The hex literals are RAM offsets and values derived by hand from the asm. */
/* Equivalence test of the FUNCTIONAL `func_80111B1C(arg0, arg1)` of the st19 overlay (src/ovl/st19/text_801106C4.c; the C symbol of the PC build is st19__func_80111B1C). It copies the
 * 24-byte table D_80100468 (3 entries of 4 halfwords) and stores, in ram: D_800C356C = 0xFF, D_800C356D = 0, D_800C356E = 0x19, D_800C356F = (u8)arg1, D_800C3570 = D_800C3571 = 0xFF,
 * and from entry arg0 of the table: halfword 0 to D_800C3560, 1 to D_800C3562, 2 to D_800C3564, 3 to D_800C356A. Nothing else is written; arg0 is 0, 1 or 2 (the callers' range).
 *
 * Expectations. `model()` replays that on the synthetic image as a log of writes; the log is applied to a copy of ps1ram and the whole of ps1ram must equal the C's afterwards. Model-only
 * controls (each must differ from the asm model on at least three cases): entries 1 and 2 swapped, halfwords 1 and 2 swapped, D_800C356A from halfword 2, D_800C356C = 0, D_800C356E = 0x18,
 * D_800C356F = 0, D_800C356F = arg1 & 0x7F, D_800C356D = 1, D_800C3570 = 0, D_800C3571 = 0, D_800C3560 as a byte store, D_800C3562 omitted. */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void st19__func_80111B1C(s32 arg0, s32 arg1);

#define TAB 0x00100468u /* D_80100468 */
#define G 0x000C3560u   /* D_800C3560..D_800C3571 */
#define NFLAW 13
#define MAXLOG 16

typedef struct {
    u32 off;
    u32 size;
    u32 val;
} Wr;
typedef struct {
    int n;
    Wr w[MAXLOG];
} Log;

static u16 rd16(const u8 *p) {
    u16 v;
    memcpy(&v, p, 2);
    return v;
}

static void wr16(u8 *p, u16 v) {
    memcpy(p, &v, 2);
}

static void put(Log *l, u32 off, u32 size, u32 val) {
    l->w[l->n].off = off;
    l->w[l->n].size = size;
    l->w[l->n].val = val;
    l->n++;
}

/* the asm on the image `img`, flaw 0 = the asm */
static void model(const u8 *img, s32 arg0, s32 arg1, int flaw, Log *l) {
    u32 ent = (u32)arg0;
    u32 h[4];
    int i;

    l->n = 0;
    if (flaw == 1 && ent != 0) {
        ent = 3 - ent;
    }
    for (i = 0; i < 4; i++) {
        h[i] = rd16(img + TAB + 8 * ent + 2 * (u32)i);
    }
    if (flaw == 2) {
        u32 t = h[1];
        h[1] = h[2];
        h[2] = t;
    }
    put(l, G + 0xC, 1, flaw == 4 ? 0 : 0xFF);
    put(l, G + 0xE, 1, flaw == 5 ? 0x18 : 0x19);
    put(l, G + 0xF, 1, flaw == 6 ? 0 : (flaw == 7 ? ((u32)arg1 & 0x7F) : (u32)arg1 & 0xFF));
    put(l, G + 0xD, 1, flaw == 8 ? 1 : 0);
    put(l, G + 0x11, 1, flaw == 10 ? 0 : 0xFF);
    put(l, G + 0x10, 1, flaw == 9 ? 0 : 0xFF);
    if (flaw == 11) {
        put(l, G + 0, 1, h[0] & 0xFF);
    } else {
        put(l, G + 0, 2, h[0]);
    }
    if (flaw != 12) {
        put(l, G + 2, 2, h[1]);
    }
    put(l, G + 4, 2, h[2]);
    put(l, G + 0xA, 2, flaw == 3 ? h[2] : h[3]);
}

static void apply(u8 *img, const Log *l) {
    int i;
    for (i = 0; i < l->n; i++) {
        if (l->w[i].size == 1) {
            img[l->w[i].off] = (u8)l->w[i].val;
        } else {
            wr16(img + l->w[i].off, (u16)l->w[i].val);
        }
    }
}

static int same_log(const Log *a, const Log *b) {
    return a->n == b->n && memcmp(a->w, b->w, sizeof(Wr) * (size_t)a->n) == 0;
}

void functest_st19_func_80111B1C(void) {
    u8 *saved = malloc(PS1_RAM_SIZE), *exp = malloc(PS1_RAM_SIZE);
    u32 s = 0x80111B1Cu;
    int diff[NFLAW] = {0};
    int c, f;

    FT_CHECK(saved != NULL && exp != NULL);
    if (saved == NULL || exp == NULL) {
        free(saved);
        free(exp);
        return;
    }
    memcpy(saved, ps1ram, PS1_RAM_SIZE);

    for (c = 0; c < 300; c++) {
        static const s32 args[] = {0, 1, 2, 0x7F, 0x80, 0xFF, 0x100, 0x12345678, -1, 0x19};
        s32 arg0 = c % 3, arg1 = args[(u32)(c / 3) % 10u];
        Log lg, ml;
        int k;

        for (k = 0; k < 24; k += 2) { /* the table: noise */
            s = s * 1664525u + 1013904223u;
            wr16(ps1ram + TAB + k, (u16)(s >> 12));
        }
        for (k = 0; k < 0x14; k++) { /* the target bytes: noise */
            s = s * 1664525u + 1013904223u;
            ps1ram[G + k] = (u8)(s >> 16);
        }
        memcpy(exp, ps1ram, PS1_RAM_SIZE);

        model(ps1ram, arg0, arg1, 0, &lg);
        apply(exp, &lg);
        for (f = 1; f < NFLAW; f++) {
            model(ps1ram, arg0, arg1, f, &ml);
            if (!same_log(&lg, &ml)) {
                diff[f]++;
            }
        }

        st19__func_80111B1C(arg0, arg1);
        FT_CHECK(memcmp(ps1ram, exp, PS1_RAM_SIZE) == 0);
        memcpy(ps1ram, saved, PS1_RAM_SIZE);
    }
    for (f = 1; f < NFLAW; f++) {
        FT_CHECK(diff[f] >= 3);
    }
    memcpy(ps1ram, saved, PS1_RAM_SIZE);
    free(saved);
    free(exp);
}
