/* DATA-OK: test fixtures, not game data. The hex literals are a record offset and angle limits read from the asm. */
/* Equivalence test (MATCHING again since m7-stagerule1) of `Stg_step_angle_away(rec, target, cur)` and `Stg_step_angle_toward(rec, target, cur)` of the st0a overlay (src/ovl/st0a/text_80108794.c; the C symbols of the
 * PC build are st0a__Stg_step_angle_away and st0a__Stg_step_angle_toward). Both store one halfword at rec + 0x328 and touch nothing else. The asm of Stg_step_angle_away: d = |(s16)target - (s16)cur|;
 * if d < 0x21 the halfword is target; else it is cur - 0x20 when cur < target (signed 16-bit compare), cur + 0x20 otherwise; Stg_step_angle_toward is the mirror (cur + 0x20 when cur < target,
 * cur - 0x20 otherwise). The expectation is that model over the whole of ps1ram (the record region is noise first, so every store is seen; the rest of RAM and the scratchpad must be
 * unchanged). Model-only controls (each must differ from the asm model on at least three cases): the limit 0x20 and 0x22, the direction flipped, the sign of the step flipped, the
 * step 0x1F, the store of cur in the near case, the store of target in the far case, a word store. */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void st0a__Stg_step_angle_away(u8 *rec, s16 target, s16 cur);
void st0a__Stg_step_angle_toward(u8 *rec, s16 target, s16 cur);

#define REC 0x001F0000u
#define F328 0x328u
#define NFLAW 8
#define NCASE 4000

/* which = 0: Stg_step_angle_away, 1: Stg_step_angle_toward; flaw 0 = the asm */
static void model(u8 *ram, int which, s16 target, s16 cur, int flaw) {
    s32 d = (s32)target - (s32)cur;
    s32 lim = 0x21, step = 0x20;
    int up = (cur < target) == (which == 1); /* 8010B768: cur + step when cur < target */
    s32 v;
    u16 h;

    if (d < 0) {
        d = -d;
    }
    if (flaw == 1) {
        lim = 0x20;
    } else if (flaw == 2) {
        lim = 0x22;
    } else if (flaw == 3) {
        up = !up;
    } else if (flaw == 5) {
        step = 0x1F;
    }
    if (d >= lim) {
        if (flaw == 4) {
            step = -step;
        }
        v = up ? cur + step : cur - step;
        if (flaw == 7) {
            v = target;
        }
    } else {
        v = target;
        if (flaw == 6) {
            v = cur;
        }
    }
    h = (u16)v;
    if (flaw == 8) {
        u32 w = (u32)(s32)(s16)h;
        memcpy(ram + REC + F328, &w, 4);
        return;
    }
    memcpy(ram + REC + F328, &h, 2);
}

void functest_st0a_Stg_step_angle_away(void) {
    u8 *saved = malloc(PS1_RAM_SIZE), *exp = malloc(PS1_RAM_SIZE), *fl = malloc(PS1_RAM_SIZE);
    u8 saved_scr[PS1_SCRATCH_SIZE];
    u32 s = 0x10B710u;
    int diff[2][NFLAW + 1] = {{0}};
    int c, f, w;

    FT_CHECK(saved != NULL && exp != NULL && fl != NULL);
    if (saved == NULL || exp == NULL || fl == NULL) {
        free(saved);
        free(exp);
        free(fl);
        return;
    }
    memcpy(saved, ps1ram, PS1_RAM_SIZE);
    memcpy(saved_scr, g_scratch, PS1_SCRATCH_SIZE);

    for (c = 0; c < NCASE; c++) {
        s16 target, cur;
        int k;

        s = s * 1664525u + 1013904223u;
        target = (s16)(s >> 8);
        s = s * 1664525u + 1013904223u;
        if ((c & 3) == 0) { /* near the limit, both signs, with the s16 wrap at the ends */
            static const s16 dd[] = {0, 1, 0x1F, 0x20, 0x21, 0x22, -1, -0x1F, -0x20, -0x21, -0x22, 0x7FFF, -0x8000};
            cur = (s16)((s32)target + dd[(s >> 8) % 13u]);
        } else {
            cur = (s16)(s >> 8);
        }
        for (k = 0; k < 0x30; k += 4) { /* noise over the record words around +0x328 */
            u32 n;

            s = s * 1664525u + 1013904223u;
            n = s;
            memcpy(ps1ram + REC + F328 - 0x10 + k, &n, 4);
        }
        memcpy(fl, ps1ram, PS1_RAM_SIZE);
        for (w = 0; w < 2; w++) {
            memcpy(ps1ram, fl, PS1_RAM_SIZE);
            model(ps1ram, w, target, cur, 0);
            memcpy(exp, ps1ram, PS1_RAM_SIZE);
            for (f = 1; f <= NFLAW; f++) {
                memcpy(ps1ram, fl, PS1_RAM_SIZE);
                model(ps1ram, w, target, cur, f);
                if (memcmp(ps1ram, exp, PS1_RAM_SIZE) != 0) {
                    diff[w][f]++;
                }
            }
            memcpy(ps1ram, fl, PS1_RAM_SIZE);
            if (w == 0) {
                st0a__Stg_step_angle_away(ps1ram + REC, target, cur);
            } else {
                st0a__Stg_step_angle_toward(ps1ram + REC, target, cur);
            }
            FT_CHECK(memcmp(ps1ram, exp, PS1_RAM_SIZE) == 0);
            FT_CHECK(memcmp(g_scratch, saved_scr, PS1_SCRATCH_SIZE) == 0);
        }
        memcpy(ps1ram, saved, PS1_RAM_SIZE);
    }
    for (w = 0; w < 2; w++) {
        for (f = 1; f <= NFLAW; f++) {
            FT_CHECK(diff[w][f] >= 3 || (w == 1 && f == 1)); /* Stg_step_angle_toward steps toward target: at d == 0x20 cur +- 0x20 is target, so the limit 0x20 is an equivalent variant there */
        }
    }
    memcpy(ps1ram, saved, PS1_RAM_SIZE);
    free(saved);
    free(exp);
    free(fl);
}
