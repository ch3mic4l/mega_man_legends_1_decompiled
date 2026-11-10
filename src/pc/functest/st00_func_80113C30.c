/* DATA-OK: test fixtures, not game data. The hex literals are record offsets and values read by hand from the asm. */
/* Equivalence test of the FUNCTIONAL `func_80113C30(rec)` of the st00 overlay (src/ovl/st00/text_80111718.c; the PC symbol is st00__func_80113C30). The asm
 * (func_80113C30.s): fx = func_80031618(); null: nothing. Else bytes fx+0 := 1, +2 := 4, +3 := 0, +0xC := 4, +0xD := 0; halfwords +0x1E := 0, +0x1C := the
 * halfword rec+0x38; +0x20 := the halfword rec+0x3C; bytes +8 := 0, +9 := 0. Nothing else is written. `model()` replays that on a copy of ps1ram; the whole image
 * must equal the C's, and the allocator (the debris hook's FTG_31618, no other call) runs exactly once. Model-only flaws must each be rejected at least 3 times. */
#include "functest.h"
#include "ovl/stgrec.h"
#include "runtime.h"
#include "wraps.h"

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

void st00__func_80113C30(StgRec *rec);

#define REC 0x001D0000u
#define FX 0x001D1000u
#define SPAN 0x60u
#define NFLAW 7
#define NCASE 300

static int has_fx, allocs, others;

static long long debris(int kind, long long a, long long b, long long c) {
    (void)a;
    (void)b;
    (void)c;
    if (kind == FTG_31618) {
        allocs++;
        return has_fx ? (long long)(intptr_t)(ps1ram + FX) : 0;
    }
    others++;
    return 0;
}

static void cp16(u8 *ram, u32 dst, u32 src) {
    memcpy(ram + dst, ram + src, 2); /* PS1-layout */
}

/* the asm on the image `ram`, flaw 0 = the asm */
static void model(u8 *ram, int fx, int flaw) {
    if (!fx)
        return;
    ram[FX + 0x0] = flaw == 1 ? 0 : 1;
    ram[FX + 0x2] = 4;
    ram[FX + 0x3] = 0;
    ram[FX + 0xC] = flaw == 2 ? 0 : 4;
    ram[FX + 0xD] = 0;
    if (flaw != 3)
        memset(ram + FX + 0x1E, 0, 2);
    cp16(ram, FX + 0x1C, REC + (flaw == 4 ? 0x3A : 0x38));
    cp16(ram, FX + 0x20, REC + (flaw == 5 ? 0x38 : 0x3C));
    ram[FX + 0x8] = 0;
    if (flaw != 6)
        ram[FX + 0x9] = 0;
}

void functest_st00_func_80113C30(void) {
    u8 *saved = malloc(PS1_RAM_SIZE), *exp = malloc(PS1_RAM_SIZE), *fl = malloc(PS1_RAM_SIZE);
    u32 s = 0x113C30u;
    int diff[NFLAW] = {0};
    int c, f, k;

    FT_CHECK(saved != NULL && exp != NULL && fl != NULL);
    if (saved == NULL || exp == NULL || fl == NULL) {
        free(saved);
        free(exp);
        free(fl);
        return;
    }
    memcpy(saved, ps1ram, PS1_RAM_SIZE);
    for (c = 0; c < NCASE; c++) {
        for (k = 0; k < (int)SPAN; k++) {
            s = s * 1664525u + 1013904223u;
            ps1ram[REC + (u32)k] = (u8)(s >> 16);
            s = s * 1664525u + 1013904223u;
            ps1ram[FX + (u32)k] = (u8)(s >> 16) | 1; /* never zero, so a skipped clear shows */
        }
        has_fx = (c % 4) != 0;

        memcpy(exp, ps1ram, PS1_RAM_SIZE);
        model(exp, has_fx, 0);
        for (f = 1; f < NFLAW; f++) {
            memcpy(fl, ps1ram, PS1_RAM_SIZE);
            model(fl, has_fx, f);
            if (memcmp(fl, exp, PS1_RAM_SIZE) != 0)
                diff[f]++;
        }

        allocs = others = 0;
        ft_hook_debris = debris;
        st00__func_80113C30((StgRec *)(ps1ram + REC));
        ft_hook_debris = NULL;
        FT_CHECK(allocs == 1 && others == 0);
        FT_CHECK(memcmp(ps1ram, exp, PS1_RAM_SIZE) == 0);
        memcpy(ps1ram, saved, PS1_RAM_SIZE);
    }
    for (f = 1; f < NFLAW; f++)
        FT_CHECK(diff[f] >= 3);
    memcpy(ps1ram, saved, PS1_RAM_SIZE);
    free(saved);
    free(exp);
    free(fl);
}
