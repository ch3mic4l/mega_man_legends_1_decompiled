/* DATA-OK: test fixtures, not game data. The hex literals are RAM offsets and values read by hand from the asm. */
/* Equivalence test of the FUNCTIONAL `f(i)` pair st19 Stg_select_script_pair (src/ovl/st19/text_801106C4.c) and st17 Stg_select_script_pair (src/ovl/st17/air_battle_timeline.c; identical asm
 * but for the addresses: the run_cases below). The asm, with a cursor block G (St19_script_pair_first_value / D_80122B68) and tables T1 (St19_script_pair_first_scripts / St17_script_pair_first_scripts) and T2 (St19_script_pair_second_scripts / St17_script_pair_second_scripts):
 *   bytes G+2, G+1, G+0 = 0; v = the word T1[i] (i shifted left by 2, so signed); bytes G+5, G+4, G+3 = 0; word G+8 = v; word G+0xC = the word T2[i].
 * Expectations: `model()` replays the asm on a copy of ps1ram; the whole image must equal the C's. Model-only controls (each must differ from the asm on at least three
 * cases): G+0 left alone, G+5 left alone, the word from T1[i + 1], word G+0xC from T1[i], the word stored at G+0x10, i scaled by 2.
 * Index range: st19 uses every entry 0..25 of its two 26-word arrays; st17
 * uses every entry 0..2 of its two 3-word arrays. First cases cover all
 * boundaries deterministically. Neighbour bytes are synthetic guard noise;
 * no negative or extended-table production input is claimed.
 * The six model-only mutations are synthetic controls; game-body mutants
 * are recorded separately. The complete shared RAM image is restored and
 * checked after every case and before releasing the saved image. */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

void st19__Stg_select_script_pair(s32);
void st17__Stg_select_script_pair(s32);

extern s8 St19_script_pair_first_value, D_80122B68;
extern u32 St19_script_pair_first_scripts[26], St19_script_pair_second_scripts[26];
extern s32 St17_script_pair_first_scripts[3], St17_script_pair_second_scripts[3];

#define NFLAW 7
#define NCASE 400

typedef void CursorFn(s32 i);

static u32 rd32(const u8 *p) {
    u32 v;

    memcpy(&v, p, 4);
    return v;
}

static void wr32(u8 *p, u32 v) {
    memcpy(p, &v, 4);
}

static u32 off(const void *p) {
    return (u32)((const u8 *)p - ps1ram);
}

/* the asm on the image `ram`, flaw 0 = the asm; g, t1, t2 are ps1ram offsets */
static void model(u8 *ram, u32 g, u32 t1, u32 t2, s32 i, int flaw) {
    ptrdiff_t k = (ptrdiff_t)i * (flaw == 6 ? 2 : 4);
    u32 v;

    ram[g + 2] = 0;
    ram[g + 1] = 0;
    if (flaw != 1)
        ram[g + 0] = 0;
    v = rd32(ram + t1 + k + (flaw == 3 ? 4 : 0));
    if (flaw != 2)
        ram[g + 5] = 0;
    ram[g + 4] = 0;
    ram[g + 3] = 0;
    wr32(ram + g + (flaw == 5 ? 0x10 : 8), v);
    wr32(ram + g + 0xC, rd32(ram + (flaw == 4 ? t1 : t2) + k));
}

static void run_case(CursorFn *fn, const void *gp, const void *t1p, const void *t2p, u32 nindex, u32 seed) {
    u8 *saved = malloc(PS1_RAM_SIZE), *exp = malloc(PS1_RAM_SIZE), *fl = malloc(PS1_RAM_SIZE);
    u32 g = off(gp), t1 = off(t1p), t2 = off(t2p);
    u32 s = seed;
    int diff[NFLAW] = {0};
    int c, f, k;

    FT_CHECK(saved != NULL && exp != NULL && fl != NULL);
    FT_CHECK(g < PS1_RAM_SIZE - 0x100u && t1 < PS1_RAM_SIZE - 0x100u && t2 < PS1_RAM_SIZE - 0x100u);
    if (saved == NULL || exp == NULL || fl == NULL || g >= PS1_RAM_SIZE - 0x100u || t1 >= PS1_RAM_SIZE - 0x100u || t2 >= PS1_RAM_SIZE - 0x100u) {
        free(saved);
        free(exp);
        free(fl);
        return;
    }
    memcpy(saved, ps1ram, PS1_RAM_SIZE);
    for (c = 0; c < NCASE; c++) {
        s32 i;

        for (k = -24; k < (int)nindex * 4 + 8; k++) { /* whole true table plus synthetic guards */
            s = s * 1664525u + 1013904223u;
            ps1ram[t1 + (ptrdiff_t)k] = (u8)(s >> 16);
            s = s * 1664525u + 1013904223u;
            ps1ram[t2 + (ptrdiff_t)k] = (u8)(s >> 16);
        }
        for (k = 0; k < 0x18; k++) {
            s = s * 1664525u + 1013904223u;
            ps1ram[g + (u32)k] = (u8)(s >> 16) | 1; /* never zero, so a skipped clear shows */
        }
        s = s * 1664525u + 1013904223u;
        i = c < (int)nindex ? c : (s32)((s >> 16) % nindex);

        memcpy(exp, ps1ram, PS1_RAM_SIZE);
        model(exp, g, t1, t2, i, 0);
        for (f = 1; f < NFLAW; f++) {
            memcpy(fl, ps1ram, PS1_RAM_SIZE);
            model(fl, g, t1, t2, i, f);
            if (memcmp(fl, exp, PS1_RAM_SIZE) != 0)
                diff[f]++;
        }

        fn(i);
        FT_CHECK(memcmp(ps1ram, exp, PS1_RAM_SIZE) == 0);
        memcpy(ps1ram, saved, PS1_RAM_SIZE);
        FT_CHECK(memcmp(ps1ram, saved, PS1_RAM_SIZE) == 0);
    }
    for (f = 1; f < NFLAW; f++)
        FT_CHECK(diff[f] >= 3);
    memcpy(ps1ram, saved, PS1_RAM_SIZE);
    FT_CHECK(memcmp(ps1ram, saved, PS1_RAM_SIZE) == 0);
    free(saved);
    free(exp);
    free(fl);
}

void functest_st19_Stg_select_script_pair(void) { run_case(st19__Stg_select_script_pair, &St19_script_pair_first_value, St19_script_pair_first_scripts, St19_script_pair_second_scripts, 26u, 0x111C08u); }
void functest_st17_Stg_select_script_pair(void) { run_case(st17__Stg_select_script_pair, &D_80122B68, St17_script_pair_first_scripts, St17_script_pair_second_scripts, 3u, 0x117AA4u); }
