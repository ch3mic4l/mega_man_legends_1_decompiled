/* DATA-OK: test fixtures, not game data. The hex literals are RAM offsets of the fixture, derived by hand from the asm. */
/* Equivalence test of the MATCHING `Stg_test_flag529_scene_zero` of the st14 overlay (src/ovl/st14/boss_and_lake_group.c; the C symbol of the PC build is st14__Stg_test_flag529_scene_zero): the asm
 * (Stg_test_flag529_scene_zero.s of the matching build's split, 60 bytes), step by step:
 *   - a frame of 0x18, ra saved; v0 = Sce_flag_test(0x529) (scene flag 0x529: Sce_flag byte 0xA5, mask 0x40), copied to v1; v0 = 0 (delay slot of the branch on v1 == 0);
 *   - v1 == 0: the result is 0. Else v0 = lbu D_800C4C48 [the scene record's first byte]; the result is v0 < 1 unsigned (sltiu), i.e. 1 when the byte is 0, else 0.
 * The function stores nothing.
 *
 * Expectations. (1) `lits`: literal rows (flag byte, scene byte -> result) written by hand from the description above. (2) `model()`: the asm on a register copy, reading the flag array and the
 * scene byte from RAM; the C's result must equal the model's, and the whole of ps1ram and the scratchpad must be as they were. Model-only controls (each must differ from the asm model on at least
 * three cases): the flag 0x52A, the flag 0x528, the flag's bit not masked (any bit of the byte), the scene's second byte, the result inverted, the scene byte ignored (the flag alone), the flag
 * ignored (the scene byte alone), "<= 1" for the scene byte. */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ovl/stgrec.h"
s32 st14__Stg_test_flag529_scene_zero(StgRec *rec);

#define O_FLAGS 0x000BE378u /* Sce_flag */
#define O_SCENE 0x000C4C48u /* D_800C4C48 */

static u8 keep_ram[PS1_RAM_SIZE], pat_ram[PS1_RAM_SIZE];
static u8 keep_scr[PS1_SCRATCH_SIZE];

/* the asm on a register copy; flaw 0 is the asm, 1.. the model-only controls */
static s32 sf_model(const u8 *ram, unsigned flaw) {
    u32 n = flaw == 1 ? 0x52Au : flaw == 2 ? 0x528u : 0x529u;
    s32 v1 = (ram[O_FLAGS + (n >> 3)] & (0x80 >> (n & 7))) != 0;
    s32 v0 = 0;

    if (flaw == 3)
        v1 = (ram[O_FLAGS + (n >> 3)] & 0xFF) != 0;
    if (flaw == 6)
        return v1;
    if (flaw == 7)
        v1 = 1;
    if (v1 != 0) {
        u32 b = ram[O_SCENE + (flaw == 4 ? 1 : 0)];

        v0 = flaw == 8 ? b <= 1u : b < 1u;
    }
    if (flaw == 5)
        v0 = !v0;
    return v0;
}

#define NFLAW 8

typedef struct {
    u8 flags; /* Sce_flag byte 0xA5 (flag 0x529 is its mask 0x40) */
    u8 scene; /* D_800C4C48 */
    s32 want;
} Lit;

/* written by hand */
static const Lit lits[] = {
    {0x40, 0x00, 1}, /* flag set, scene byte 0 */
    {0x40, 0x01, 0}, /* flag set, scene byte 1 */
    {0x40, 0xFF, 0}, /* flag set, scene byte 0xFF */
    {0x00, 0x00, 0}, /* flag clear */
    {0xBF, 0x00, 0}, /* every other bit of the byte set, flag clear */
    {0xFF, 0x00, 1}, /* all set */
    {0x80, 0x00, 0}, /* the neighbouring flag 0x528 alone */
    {0x20, 0x00, 0}, /* the neighbouring flag 0x52A alone */
};

static int sf_run(const char *what, const u8 *flagrow, u8 scene, s32 want, unsigned seen[NFLAW + 1]) {
    s32 got, w0;
    int ok = 1;
    unsigned f;

    memcpy(ps1ram, pat_ram, PS1_RAM_SIZE);
    memset(g_scratch, 0x6B, PS1_SCRATCH_SIZE);
    memcpy(ps1ram + O_FLAGS + 0xA4, flagrow, 3);
    ps1ram[O_SCENE] = scene;
    ps1ram[O_SCENE + 1] = (u8)~scene;
    memcpy(keep_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(keep_scr, g_scratch, PS1_SCRATCH_SIZE);
    w0 = sf_model(ps1ram, 0);
    got = st14__Stg_test_flag529_scene_zero((StgRec *)(ps1ram + 0x1F0000));
    if (got != w0 || (want >= 0 && got != want)) {
        /* PS1-layout: the three flag bytes Sce_flag[0xA4..0xA6] */
        fprintf(stderr, "st14 Stg_test_flag529_scene_zero(%s) flags %02X %02X %02X scene %02X: got %d, model %d, row %d\n", what, flagrow[0], flagrow[1], flagrow[2], scene, got, w0, want);
        ok = 0;
    }
    if (memcmp(keep_ram, ps1ram, PS1_RAM_SIZE) != 0 || memcmp(keep_scr, g_scratch, PS1_SCRATCH_SIZE) != 0) {
        fprintf(stderr, "st14 Stg_test_flag529_scene_zero(%s): a store\n", what);
        ok = 0;
    }
    if (seen)
        for (f = 1; f <= NFLAW; f++)
            if (sf_model(ps1ram, f) != w0)
                seen[f]++;
    return ok;
}

void functest_st14_Stg_test_flag529_scene_zero(void) {
    u8 *old_ram = malloc(PS1_RAM_SIZE);
    u8 old_scr[PS1_SCRATCH_SIZE];
    unsigned i, f, seen[NFLAW + 1] = {0};
    u32 k, s = 0x1F3D5B79u;

    FT_CHECK(old_ram != NULL);
    memcpy(old_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(old_scr, g_scratch, PS1_SCRATCH_SIZE);
    for (k = 0; k < PS1_RAM_SIZE; k++)
        pat_ram[k] = (u8)((k * 131u + 7u) >> 3);
    for (i = 0; i < sizeof lits / sizeof lits[0]; i++) {
        char name[32];
        u8 row[3] = {0x55, lits[i].flags, 0xAA};

        snprintf(name, sizeof name, "row %u", i);
        FT_CHECK(sf_run(name, row, lits[i].scene, lits[i].want, NULL));
    }
    for (i = 0; i < 4000; i++) {
        u8 row[3], scene;
        char name[32];

#define NEXT() (s = s * 1664525u + 1013904223u, s >> 8)
        for (k = 0; k < 3; k++)
            row[k] = (u8)NEXT();
        scene = (u8)(NEXT() % 3u); /* 0, 1 or 2, so that the boundary of the byte < 1 is hit */
        if (NEXT() % 4u == 0)
            scene = (u8)NEXT();
#undef NEXT
        snprintf(name, sizeof name, "random %u", i);
        FT_CHECK(sf_run(name, row, scene, -1, seen));
    }
    for (f = 1; f <= NFLAW; f++) {
        if (seen[f] < 3)
            fprintf(stderr, "st14 Stg_test_flag529_scene_zero: the model-only control %u differs from the asm on %u cases\n", f, seen[f]);
        FT_CHECK(seen[f] >= 3);
    }
    memcpy(ps1ram, old_ram, PS1_RAM_SIZE);
    memcpy(g_scratch, old_scr, PS1_SCRATCH_SIZE);
    free(old_ram);
}
