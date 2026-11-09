/* DATA-OK: test fixtures, not game data. The hex literals are RAM offsets and values read by hand from the asm. */
/* Equivalence test of the FUNCTIONAL `func_80101350(value)` of the st0c overlay (src/ovl/st0c/text.c; the C symbol of the PC build is st0c__func_80101350). The asm:
 *   v = the byte Game_stage (D_800C1B60, loaded first); D_800C356C = 0xFF; D_800C356F = (u8)value; D_800C356D = 0; D_800C3571 = 0xFF; D_800C3570 = 0xFF; D_800C356E = v.
 * Expectations: `model()` replays the asm on a copy of ps1ram; the whole image must equal the C's. Model-only controls (each must differ from the asm on at least three
 * cases): D_800C356C = 0, D_800C356F from value >> 8, D_800C356D left alone, D_800C3571 = 0, D_800C3570 = 2, D_800C356E from the byte after Game_stage. */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

void st0c__func_80101350(s32);

#define G 0x000C3560u     /* D_800C3560..D_800C3577 */
#define STAGE 0x000C1B60u /* Game_stage */
#define NFLAW 7
#define NCASE 400

/* the asm on the image `ram`, flaw 0 = the asm */
static void model(u8 *ram, u32 value, int flaw) {
    u8 v = ram[STAGE + (flaw == 6 ? 1 : 0)];

    ram[G + 0xC] = flaw == 1 ? 0 : 0xFF;
    ram[G + 0xF] = (u8)(flaw == 2 ? value >> 8 : value);
    if (flaw != 3)
        ram[G + 0xD] = 0;
    ram[G + 0x11] = flaw == 4 ? 0 : 0xFF;
    ram[G + 0x10] = flaw == 5 ? 2 : 0xFF;
    ram[G + 0xE] = v;
}

void functest_st0c_func_80101350(void) {
    u8 *saved = malloc(PS1_RAM_SIZE), *exp = malloc(PS1_RAM_SIZE), *fl = malloc(PS1_RAM_SIZE);
    u32 s = 0x101350u;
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
        u32 value;

        for (k = 0; k < 0x18; k++) {
            s = s * 1664525u + 1013904223u;
            ps1ram[G + (u32)k] = (u8)(s >> 16) | 1; /* never zero, so a skipped clear shows */
        }
        s = s * 1664525u + 1013904223u;
        ps1ram[STAGE] = (u8)(s >> 16);
        s = s * 1664525u + 1013904223u;
        ps1ram[STAGE + 1] = (u8)(s >> 16);
        s = s * 1664525u + 1013904223u;
        value = s;

        memcpy(exp, ps1ram, PS1_RAM_SIZE);
        model(exp, value, 0);
        for (f = 1; f < NFLAW; f++) {
            memcpy(fl, ps1ram, PS1_RAM_SIZE);
            model(fl, value, f);
            if (memcmp(fl, exp, PS1_RAM_SIZE) != 0)
                diff[f]++;
        }

        st0c__func_80101350((s32)value);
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
