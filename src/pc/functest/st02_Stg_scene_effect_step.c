/* DATA-OK: test file, not game data (record offsets and synthetic values only). */
/* Equivalence test of the FAKEMATCH `Stg_scene_effect_step` of the st02 overlay (src/ovl/st02/opening_flight_scene.c; the C symbol of the PC build is st02__Stg_scene_effect_step): a stage object's state handler.
 * The expectation comes from the original asm (Stg_scene_effect_step.s of the matching build's split), read instruction by instruction and written as `model()` over ps1ram, independent of the C:
 *   if the word +0x10 of the object is 0: St02_request_stage_2_entry(0); r := the record at the word +0x30; byte r+9 := 1; words r+0x1C, +0x20, +0x24 := 0; byte r+0xA := 0;
 *   D_800BBBE0 := 3; D_800BBAC8, D_800BBA90 := 0; D_800BBBE8, D_800BBBE4 := 0 (words); halfword D_800BBC02 := -0x200; then the bytes at the addresses held in the words +0x24, +0x28,
 *   +0x2C, +0x34 (loaded after the stores above) &= 0xFD, and the byte at the address in the word +0x30 |= 2.
 *   always: halfword D_800BBC02 -= 6; if the scratchpad halfword at 2 has its low three bits all set: Stg_fx7_spawn(word +0x30, 0x190, -0x64, 0x12C, 1).
 * St02_request_stage_2_entry and Stg_fx7_spawn are overlay-local, so the model runs the production ones in place (Stg_fx7_spawn draws two rand values and takes a pool record from Pool_take_small_effect: rand is
 * seeded the same way before the C run and before each model run, the pool's in-use words are cleared). The image of ps1ram and the scratchpad are compared after each call. Flawed models
 * run on the same cases and must each be rejected at least once. */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ovl/stgrec.h"
#include "ps1ptr.h"
#include "runtime.h"
#include "kernel.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

void st02__Stg_scene_effect_step(StgHdlRec *h);
void st02__St02_request_stage_2_entry(s8 entry_index);
StgFx *st02__Stg_fx7_spawn(u32 parent_address, s32 offset_x, s32 offset_y, s32 offset_z, u8 subtype);

#define H 0x00170000u /* the object */
#define PSMASK 0x1FFFFFu
#define KSEG 0x80000000u
#define G_E0 0x000BBBE0u
#define G_E4 0x000BBBE4u
#define G_E8 0x000BBBE8u
#define G_C02 0x000BBC02u
#define G_AC8 0x000BBAC8u
#define G_A90 0x000BBA90u
#define POOL0 0x00098838u

enum {
    F_MASKFE, F_NOMASK28, F_NOMASK34, F_NOSET2, F_C02INIT, F_DELTA5, F_SKIPE4, F_COND3, F_ARG190, F_ARGY, F_ARGZ, F_ARGLAST, F_NOCALL1, F_ARG1, F_ALWAYSINIT, F_REC09, F_DELTAINIT,
    F_E0, F_MASKF30, F_NOCALL2, F_REC0A, F_SKIPAC8, F_NOSTORE24, F_NFLAW
};
static const char *const FLAW_NAME[F_NFLAW] = {
    "mask 0xFE", "no mask on f28", "no mask on f34", "no |= 2 on f30", "D_800BBC02 := -0x100", "delta -5", "D_800BBBE4 kept", "scratchpad test & 3", "arg 0x191", "arg y -0x63", "arg z 0x12D",
    "last arg 2", "no St02_request_stage_2_entry", "St02_request_stage_2_entry(1)", "init always", "byte 9 := 3", "delta only in init", "D_800BBBE0 := 2", "f30 masked instead of set", "no Stg_fx7_spawn",
    "byte A kept", "D_800BBAC8 kept", "word +0x24 kept",
};

static u8 base_ram[PS1_RAM_SIZE], init_ram[PS1_RAM_SIZE], c_ram[PS1_RAM_SIZE], m_ram[PS1_RAM_SIZE], keep_ram[PS1_RAM_SIZE];
static u8 init_scr[PS1_SCRATCH_SIZE], c_scr[PS1_SCRATCH_SIZE], keep_scr[PS1_SCRATCH_SIZE];
static unsigned rejected[F_NFLAW];
static int ncases, ncalls, ninit;
static u32 rs = 0x80100F88u;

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

#define SEED 0x1234u

/* the asm, over ps1ram; flaw < 0: the real thing */
static void model(int flaw) {
    u32 f30, f24, f28, f2C, f34;
    u32 w;

    psyq_srand(SEED);
    if (flaw == F_ALWAYSINIT || rd32(ps1ram, H + 0x10) == 0) {
        if (flaw != F_NOCALL1) {
            st02__St02_request_stage_2_entry(flaw == F_ARG1 ? 1 : 0);
        }
        f30 = rd32(ps1ram, H + 0x30);
        ps1ram[(f30 + 9) & PSMASK] = flaw == F_REC09 ? 3 : 1;
        wr32(ps1ram, f30 + 0x1C, 0);
        wr32(ps1ram, f30 + 0x20, 0);
        if (flaw != F_NOSTORE24) {
            wr32(ps1ram, f30 + 0x24, 0);
        }
        if (flaw != F_REC0A) {
            ps1ram[(f30 + 0xA) & PSMASK] = 0;
        }
        ps1ram[G_E0] = flaw == F_E0 ? 2 : 3;
        if (flaw != F_SKIPAC8) {
            ps1ram[G_AC8] = 0;
        }
        ps1ram[G_A90] = 0;
        wr32(ps1ram, G_E8, 0);
        if (flaw != F_SKIPE4) {
            wr32(ps1ram, G_E4, 0);
        }
        wr16(ps1ram, G_C02, (u16)(flaw == F_C02INIT ? -0x100 : -0x200));
        f24 = rd32(ps1ram, H + 0x24);
        f28 = rd32(ps1ram, H + 0x28);
        f2C = rd32(ps1ram, H + 0x2C);
        f34 = rd32(ps1ram, H + 0x34);
        f30 = rd32(ps1ram, H + 0x30);
        w = flaw == F_MASKFE ? 0xFE : 0xFD;
        ps1ram[f24 & PSMASK] &= (u8)w;
        if (flaw != F_NOMASK28) {
            ps1ram[f28 & PSMASK] &= (u8)w;
        }
        ps1ram[f2C & PSMASK] &= (u8)w;
        if (flaw != F_NOMASK34) {
            ps1ram[f34 & PSMASK] &= (u8)w;
        }
        if (flaw == F_MASKF30) {
            ps1ram[f30 & PSMASK] &= 0xFD;
        } else if (flaw != F_NOSET2) {
            ps1ram[f30 & PSMASK] |= 2;
        }
    } else if (flaw == F_DELTAINIT) {
        return;
    }
    wr16(ps1ram, G_C02, (u16)(rd16(ps1ram, G_C02) - (flaw == F_DELTA5 ? 5 : 6)));
    w = *(const u16 *)(g_scratch + 2); /* PS1-layout */
    if ((flaw == F_COND3 ? (w & 3) == 3 : (w & 7) == 7) && flaw != F_NOCALL2) {
        st02__Stg_fx7_spawn(rd32(ps1ram, H + 0x30), flaw == F_ARG190 ? 0x191 : 0x190, flaw == F_ARGY ? -0x63 : -0x64, flaw == F_ARGZ ? 0x12D : 0x12C, flaw == F_ARGLAST ? 2 : 1);
    }
}

static void run_case(void) {
    int f;

    wr32(ps1ram, POOL0, 0);
    wr32(ps1ram, POOL0 + 4, 0);
    memcpy(init_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(init_scr, g_scratch, PS1_SCRATCH_SIZE);

    psyq_srand(SEED);
    st02__Stg_scene_effect_step((StgHdlRec *)(ps1ram + H));
    memcpy(c_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(c_scr, g_scratch, PS1_SCRATCH_SIZE);

    memcpy(ps1ram, init_ram, PS1_RAM_SIZE);
    memcpy(g_scratch, init_scr, PS1_SCRATCH_SIZE);
    model(-1);
    memcpy(m_ram, ps1ram, PS1_RAM_SIZE);
    FT_CHECK(memcmp(c_ram, m_ram, PS1_RAM_SIZE) == 0);
    FT_CHECK(memcmp(c_scr, g_scratch, PS1_SCRATCH_SIZE) == 0);
    ninit += rd32(init_ram, H + 0x10) == 0;
    ncalls += (init_scr[2] & 7) == 7;

    for (f = 0; f < F_NFLAW; f++) {
        memcpy(ps1ram, init_ram, PS1_RAM_SIZE);
        memcpy(g_scratch, init_scr, PS1_SCRATCH_SIZE);
        model(f);
        if (memcmp(c_ram, ps1ram, PS1_RAM_SIZE) != 0 || memcmp(c_scr, g_scratch, PS1_SCRATCH_SIZE) != 0) {
            rejected[f]++;
        }
    }
    memcpy(ps1ram, base_ram, PS1_RAM_SIZE);
    memcpy(g_scratch, keep_scr, PS1_SCRATCH_SIZE);
    ncases++;
}

/* an address in the record area, 4-byte aligned, clear of the object */
static u32 rec_addr(void) {
    return KSEG | (0x00180000u + (rng() & 0xFFFu) * 4);
}

void functest_st02_Stg_scene_effect_step(void) {
    static const u16 SC[] = {0, 1, 3, 7, 0xF, 0x6, 0x5, 0xFFFF, 0xFFF8, 0x17};
    static const s32 F10[] = {0, 1, -1, 0x100};
    unsigned i, j, k;

    memcpy(keep_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(keep_scr, g_scratch, PS1_SCRATCH_SIZE);
    for (i = 0; i < PS1_RAM_SIZE; i += 4) {
        u32 w = rng();

        memcpy(base_ram + i, &w, 4);
    }
    memcpy(ps1ram, base_ram, PS1_RAM_SIZE);
    for (i = 0; i < sizeof SC / sizeof SC[0]; i++) {
        for (j = 0; j < sizeof F10 / sizeof F10[0]; j++) {
            for (k = 0; k < 6; k++) {
                u32 f30 = rec_addr();

                wr32(ps1ram, H + 0x10, (u32)F10[j]);
                wr32(ps1ram, H + 0x30, f30);
                wr32(ps1ram, H + 0x24, rec_addr());
                wr32(ps1ram, H + 0x28, rec_addr());
                wr32(ps1ram, H + 0x2C, rec_addr());
                wr32(ps1ram, H + 0x34, rec_addr());
                if (k == 1) { /* a mask target inside the f30 record's cleared bytes (byte 9 and byte 0xA are stored before the masks load) */
                    wr32(ps1ram, H + 0x28, f30 + 9);
                } else if (k == 2) {
                    wr32(ps1ram, H + 0x2C, f30 + 0xA);
                    wr32(ps1ram, H + 0x34, f30 + 0x24);
                } else if (k == 3) { /* the masked records all one place; f30 among them */
                    wr32(ps1ram, H + 0x24, f30);
                    wr32(ps1ram, H + 0x34, f30);
                } else if (k == 4) {
                    wr32(ps1ram, H + 0x24, f30 + 0x1C);
                    wr32(ps1ram, H + 0x28, f30 + 0x1C);
                }
                wr16(g_scratch, 2, SC[i]);
                wr16(ps1ram, G_C02, (u16)rng());
                run_case();
            }
        }
    }
    printf("Stg_scene_effect_step: %d cases (%d init, %d calls); flawed models rejected:", ncases, ninit, ncalls);
    for (i = 0; i < F_NFLAW; i++) {
        printf(" %u", rejected[i]);
    }
    printf("\n");
    for (i = 0; i < F_NFLAW; i++) {
        if (rejected[i] == 0) {
            fprintf(stderr, "Stg_scene_effect_step: the flawed model \"%s\" was never rejected\n", FLAW_NAME[i]);
        }
        FT_CHECK(rejected[i] > 0);
    }
    memcpy(ps1ram, keep_ram, PS1_RAM_SIZE);
    memcpy(g_scratch, keep_scr, PS1_SCRATCH_SIZE);
}
