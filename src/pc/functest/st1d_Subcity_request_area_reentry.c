/* DATA-OK: test fixtures, not game data. The hex literals are RAM offsets and values read by hand from the asm. */
/* Equivalence test of the FUNCTIONAL `Subcity_request_area_reentry(rec)` of the st1d overlay (src/ovl/st1d/text_801108AC.c; the C symbol of the PC build is st1d__Subcity_request_area_reentry). The asm:
 *   byte +9 == 0: D_800C356C = 1, Stage_request_stage = 0x1D; t = (s8)D_800C1B61 * 10; halfwords D_800C3560 = Subcity_reentry_x[t], D_800C3562 = Subcity_reentry_y[t], D_800C3564 = Subcity_reentry_z[t],
 *     D_800C356A = Subcity_reentry_angle[t] (byte offsets); v = the byte Subcity_reentry_entry[t]; D_800C3571 = 0xFF, D_800C356D = 0, D_800C3570 = 2, Stage_request_entry = v; byte +9 += 1; return;
 *   otherwise, when (s8)D_800C356C == 2: D_800C356C = 3 (stored before the call), Actor_work_clear(&Player_work), byte +8 = 2 (after the call).
 * Actor_work_clear is a recording double (wraps.c FTG_42314 via ft_gen_hook); it logs its argument and the bytes D_800C356C and +8 seen at the call.
 * Expectations: `model()` replays the asm on a copy of ps1ram; the whole image and the call log must equal the C's. Model-only controls (each must differ from the asm on at least three
 * cases): the test on +9 inverted, row stride 8, Stage_request_stage = 0x1C, D_800C3570 = 0xFF, Stage_request_entry from the row byte +9, +9 not stepped, the 2-test as 3, D_800C356C stored after
 * the call, +8 = 3, D_800C1B61 read unsigned. */
#include "functest.h"
#include "wraps.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ovl/stgrec.h"
void st1d__Subcity_request_area_reentry(StgRec *rec);

#define REC 0x001F0000u
#define TAB 0x00115258u /* Subcity_reentry_x..Subcity_reentry_entry: rows of 10 bytes */
#define G 0x000C3560u   /* D_800C3560..D_800C3571 */
#define O_1B61 0x000C1B61u
#define O_PLAYER 0x000B51B0u
#define NFLAW 11
#define NCASE 3000

typedef struct {
    int n;
    long long a, b, c;
} Log;

static Log got;

static u32 rd16(const u8 *p) {
    u16 v;

    memcpy(&v, p, 2);
    return v;
}

static void wr16(u8 *p, u32 v) {
    u16 x = (u16)v;

    memcpy(p, &x, 2);
}

static long long gen(int kind, long long a, long long b, long long c) {
    (void)b;
    (void)c;
    if (kind == FTG_42314) {
        got.n++;
        got.a = (long long)((const u8 *)(intptr_t)a - ps1ram);
        got.b = ps1ram[G + 0xC];
        got.c = ps1ram[REC + 8];
    } else {
        got.n += 100; /* no other callee */
    }
    return 0;
}

/* the asm on the image `ram`, flaw 0 = the asm */
static void model(u8 *ram, int flaw, Log *lg) {
    lg->n = 0;
    lg->a = lg->b = lg->c = 0;
    if ((ram[REC + 9] == 0) != (flaw == 1)) {
        s32 idx = flaw == 10 ? (s32)ram[O_1B61] : (s32)(s8)ram[O_1B61];
        s32 t = idx * (flaw == 2 ? 8 : 10);
        u32 v = ram[TAB + (flaw == 5 ? 9 : 8) + t];

        ram[G + 0xC] = 1;
        ram[G + 0xE] = flaw == 3 ? 0x1C : 0x1D;
        wr16(ram + G + 0, rd16(ram + TAB + 0 + (ptrdiff_t)t));
        wr16(ram + G + 2, rd16(ram + TAB + 2 + (ptrdiff_t)t));
        wr16(ram + G + 4, rd16(ram + TAB + 4 + (ptrdiff_t)t));
        wr16(ram + G + 0xA, rd16(ram + TAB + 6 + (ptrdiff_t)t));
        ram[G + 0x11] = 0xFF;
        ram[G + 0xD] = 0;
        ram[G + 0x10] = flaw == 4 ? 0xFF : 2;
        ram[G + 0xF] = (u8)v;
        if (flaw != 6)
            ram[REC + 9]++;
        return;
    }
    if ((s8)ram[G + 0xC] == (flaw == 7 ? 3 : 2)) {
        u32 nv = (u8)(ram[G + 0xC] + 1);

        if (flaw != 8)
            ram[G + 0xC] = (u8)nv;
        lg->n = 1;
        lg->a = O_PLAYER;
        lg->b = ram[G + 0xC];
        lg->c = ram[REC + 8];
        if (flaw == 8)
            ram[G + 0xC] = (u8)nv;
        ram[REC + 8] = flaw == 9 ? 3 : 2;
    }
}

static int same(const Log *x, const Log *y) {
    return x->n == y->n && x->a == y->a && x->b == y->b && x->c == y->c;
}

void functest_st1d_Subcity_request_area_reentry(void) {
    u8 *saved = malloc(PS1_RAM_SIZE), *exp = malloc(PS1_RAM_SIZE), *fl = malloc(PS1_RAM_SIZE);
    u32 s = 0x111C1Cu;
    int diff[NFLAW] = {0};
    int c, f, k, paths[3] = {0};

    FT_CHECK(saved != NULL && exp != NULL && fl != NULL);
    if (saved == NULL || exp == NULL || fl == NULL) {
        free(saved);
        free(exp);
        free(fl);
        return;
    }
    memcpy(saved, ps1ram, PS1_RAM_SIZE);
    for (c = 0; c < NCASE; c++) {
        static const u8 f9s[] = {0, 0, 0, 1, 2, 0x80, 0xFF};
        static const u8 f6cs[] = {2, 2, 2, 0, 1, 3, 0x82, 0xFE};
        Log ml, fml;

        for (k = -40; k < 200; k++) { /* the table rows idx -4..19: noise */
            s = s * 1664525u + 1013904223u;
            ps1ram[TAB + (u32)k] = (u8)(s >> 16);
        }
        for (k = 0; k < 0x14; k++) {
            s = s * 1664525u + 1013904223u;
            ps1ram[G + (u32)k] = (u8)(s >> 16);
        }
        for (k = 0; k < 0x10; k++) {
            s = s * 1664525u + 1013904223u;
            ps1ram[REC + (u32)k] = (u8)(s >> 16);
        }
        s = s * 1664525u + 1013904223u;
        ps1ram[REC + 9] = f9s[(s >> 8) % sizeof f9s];
        ps1ram[G + 0xC] = f6cs[(s >> 12) % sizeof f6cs];
        ps1ram[O_1B61] = (u8)(s8)((s32)((s >> 20) % 24u) - 4);

        memcpy(exp, ps1ram, PS1_RAM_SIZE);
        model(exp, 0, &ml);
        for (f = 1; f < NFLAW; f++) {
            memcpy(fl, ps1ram, PS1_RAM_SIZE);
            model(fl, f, &fml);
            if (!same(&ml, &fml) || memcmp(fl, exp, PS1_RAM_SIZE) != 0)
                diff[f]++;
        }
        paths[ps1ram[REC + 9] == 0 ? 0 : (s8)ps1ram[G + 0xC] == 2 ? 1 : 2]++;

        memset(&got, 0, sizeof got);
        ft_gen_hook = gen;
        st1d__Subcity_request_area_reentry((StgRec *)(ps1ram + REC));
        ft_gen_hook = NULL;
        FT_CHECK(same(&got, &ml));
        FT_CHECK(memcmp(ps1ram, exp, PS1_RAM_SIZE) == 0);
        memcpy(ps1ram, saved, PS1_RAM_SIZE);
    }
    for (f = 1; f < NFLAW; f++)
        FT_CHECK(diff[f] >= 3);
    for (k = 0; k < 3; k++)
        FT_CHECK(paths[k] >= 100);
    memcpy(ps1ram, saved, PS1_RAM_SIZE);
    free(saved);
    free(exp);
    free(fl);
}
