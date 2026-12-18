/* DATA-OK: test file, not game data (record offsets and synthetic values only). */
/* Equivalence test of the FUNCTIONAL `Stg_scaling_object_init` of the st00 overlay (src/ovl/st00/text_80111718.c; the C symbol of the PC build is st00__Stg_scaling_object_init): the init of the
 * scaling object. The expectation comes from the original asm (Stg_scaling_object_init.s of the matching build's split), read instruction by instruction and written as `model()` over an image of ps1ram,
 * independent of the C:
 *   byte +0 |= 6; Table_lookup_entry_stage(rec, rec + 3) (the entry lookup, run for real: the entry table at 0x8016C000 holds the one entry class 0x10, byte 1 = 5, byte 2 = the key, which
 *   a hit stores as its word +4 into the word +0x88 of the record); k := the byte +3;
 *   halfwords +0x38, +0x3A, +0x3C := the halfwords at St00_scaling_object_point_x + 6k, +2, +4; byte +0x0D := 100; word +0x40 := 0x2C808080; the words +0x18, +0x20, +0x28 := 0x1000 and
 *   +0x1C, +0x24, +0x2C, +0x30, +0x34 := 0; byte +8 := byte +8 + 1 (wraps at 0x100).
 * Every other byte of ps1ram stays as it was (all of it is compared after each call), and the scratchpad is untouched. Flawed models run on the same cases and must each be rejected at least once. */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ovl/stgrec.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

void st00__Stg_scaling_object_init(StgRec *obj);

#define REC 0x00170000u
#define TAB 0x0011C940u
#define ENT 0x0016C000u /* ENTRY_TABLE_STAGE: the count word */
#define PSMASK 0x1FFFFFu

enum { F_NOFLAG, F_FLAG4, F_NOINC, F_INC2, F_IDX2, F_SWAPYZ, F_SCALE, F_COLOUR, F_MATWORD, F_KEEPW13, F_KEEPW7, F_SIZE, F_NFLAW };
static const char *const FLAW_NAME[F_NFLAW] = {
    "flags not set", "flags |= 4", "f08 not advanced", "f08 advanced by 2", "table index k * 2", "y and z swapped", "scale kind 0x64 -> 0x46", "colour word 0x2C808081",
    "matrix word +0x24 = 0x1000", "word +0x34 kept", "word +0x1C kept", "f08 stored as a halfword",
};

static u8 base_ram[PS1_RAM_SIZE], init_ram[PS1_RAM_SIZE], c_ram[PS1_RAM_SIZE], m_ram[PS1_RAM_SIZE], f_ram[PS1_RAM_SIZE], keep_ram[PS1_RAM_SIZE];
static u8 init_scr[PS1_SCRATCH_SIZE], keep_scr[PS1_SCRATCH_SIZE];
static unsigned rejected[F_NFLAW];
static int ncases;
static u32 rs = 0x801129D4u;

static u32 rng(void) {
    rs ^= rs << 13;
    rs ^= rs >> 17;
    rs ^= rs << 5;
    return rs;
}

static u16 rd16(const u8 *ram, u32 a) {
    u16 v;

    memcpy(&v, ram + (a & PSMASK), 2); /* PS1-layout */
    return v;
}

static void wr16(u8 *ram, u32 a, u16 v) {
    memcpy(ram + (a & PSMASK), &v, 2); /* PS1-layout */
}

static u32 rd32(const u8 *ram, u32 a) {
    u32 v;

    memcpy(&v, ram + (a & PSMASK), 4); /* PS1-layout */
    return v;
}

static void wr32(u8 *ram, u32 a, u32 v) {
    memcpy(ram + (a & PSMASK), &v, 4); /* PS1-layout */
}

/* the asm, over `ram`; flaw < 0: the real thing */
static void model(u8 *ram, int flaw) {
    u32 k, idx;
    unsigned i;
    static const u32 W[8] = {0x1000, 0, 0x1000, 0, 0x1000, 0, 0, 0};

    wr32(ram, REC + 0x88, rd32(ram, ENT + 8)); /* the lookup's hit */
    ram[REC] = (u8)(flaw == F_NOFLAG ? ram[REC] : ram[REC] | (flaw == F_FLAG4 ? 4 : 6));
    k = ram[REC + 3];
    idx = flaw == F_IDX2 ? k * 2 : k * 3;
    if (flaw == F_SWAPYZ) {
        wr16(ram, REC + 0x38, rd16(ram, TAB + idx * 2));
        wr16(ram, REC + 0x3A, rd16(ram, TAB + idx * 2 + 4));
        wr16(ram, REC + 0x3C, rd16(ram, TAB + idx * 2 + 2));
    } else {
        wr16(ram, REC + 0x38, rd16(ram, TAB + idx * 2));
        wr16(ram, REC + 0x3A, rd16(ram, TAB + idx * 2 + 2));
        wr16(ram, REC + 0x3C, rd16(ram, TAB + idx * 2 + 4));
    }
    ram[REC + 0x0D] = flaw == F_SCALE ? 0x46 : 100;
    wr32(ram, REC + 0x40, flaw == F_COLOUR ? 0x2C808081u : 0x2C808080u);
    for (i = 0; i < 8; i++) {
        u32 w = W[i];

        if (flaw == F_MATWORD && i == 3) {
            w = 0x1000;
        }
        if (flaw == F_KEEPW13 && i == 7) {
            continue;
        }
        if (flaw == F_KEEPW7 && i == 1) {
            continue;
        }
        wr32(ram, REC + 0x18 + i * 4, w);
    }
    if (flaw == F_SIZE) {
        wr16(ram, REC + 8, (u16)(rd16(ram, REC + 8) + 1));
    } else if (flaw != F_NOINC) {
        ram[REC + 8] = (u8)(ram[REC + 8] + (flaw == F_INC2 ? 2 : 1));
    }
}

static void run_case(void) {
    int f;

    ps1ram[REC + 1] = 0x10; /* class 0x10 */
    ps1ram[REC + 2] = 5;
    wr32(ps1ram, ENT, 1);
    ps1ram[ENT + 4] = 0x10;
    ps1ram[ENT + 5] = 5;
    ps1ram[ENT + 6] = ps1ram[REC + 3];
    memcpy(init_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(init_scr, g_scratch, PS1_SCRATCH_SIZE);

    st00__Stg_scaling_object_init((StgRec *)(ps1ram + REC));
    memcpy(c_ram, ps1ram, PS1_RAM_SIZE);
    FT_CHECK(memcmp(g_scratch, init_scr, PS1_SCRATCH_SIZE) == 0);

    memcpy(m_ram, init_ram, PS1_RAM_SIZE);
    model(m_ram, -1);
    FT_CHECK(memcmp(c_ram, m_ram, PS1_RAM_SIZE) == 0);

    for (f = 0; f < F_NFLAW; f++) {
        memcpy(f_ram, init_ram, PS1_RAM_SIZE);
        model(f_ram, f);
        if (memcmp(c_ram, f_ram, PS1_RAM_SIZE) != 0) {
            rejected[f]++;
        }
    }
    memcpy(ps1ram, base_ram, PS1_RAM_SIZE);
    ncases++;
}

void functest_st00_Stg_scaling_object_init(void) {
    static const u8 KS[] = {0, 1, 2, 7, 0x7F, 0x80, 0xFF};
    static const u8 F08[] = {0, 1, 0x7F, 0xFE, 0xFF};
    unsigned i, j, k;

    memcpy(keep_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(keep_scr, g_scratch, PS1_SCRATCH_SIZE);
    for (i = 0; i < PS1_RAM_SIZE; i += 4) {
        u32 w = rng();

        memcpy(base_ram + i, &w, 4);
    }
    memcpy(ps1ram, base_ram, PS1_RAM_SIZE);
    for (i = 0; i < sizeof KS; i++) {
        for (j = 0; j < sizeof F08; j++) {
            ps1ram[REC + 3] = KS[i];
            ps1ram[REC + 8] = F08[j];
            ps1ram[REC] = (u8)(i * 5 + j * 3);
            run_case();
        }
    }
    for (k = 0; k < 300; k++) {
        ps1ram[REC + 3] = (u8)rng();
        ps1ram[REC + 8] = (u8)rng();
        ps1ram[REC] = (u8)rng();
        run_case();
    }
    printf("Stg_scaling_object_init: %d cases; flawed models rejected:", ncases);
    for (i = 0; i < F_NFLAW; i++) {
        printf(" %u", rejected[i]);
    }
    printf("\n");
    for (i = 0; i < F_NFLAW; i++) {
        if (rejected[i] == 0) {
            fprintf(stderr, "Stg_scaling_object_init: the flawed model \"%s\" was never rejected\n", FLAW_NAME[i]);
        }
        FT_CHECK(rejected[i] > 0);
    }
    memcpy(ps1ram, keep_ram, PS1_RAM_SIZE);
    memcpy(g_scratch, keep_scr, PS1_SCRATCH_SIZE);
}
