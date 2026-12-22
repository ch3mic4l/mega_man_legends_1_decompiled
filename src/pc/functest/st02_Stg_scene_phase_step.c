/* DATA-OK: test file, not game data (record offsets and synthetic values only). */
/* Equivalence test of the FUNCTIONAL `Stg_scene_phase_step` of the st02 overlay (src/ovl/st02/opening_flight_scene.c; the C symbol of the PC build is st02__Stg_scene_phase_step): a stage object's state handler.
 * The expectation comes from the original asm (Stg_scene_phase_step.s of the matching build's split), read instruction by instruction and written as `model()` over ps1ram, independent of the C:
 *   if the word +0x10 of the object h is 0: D_800BBA90 and D_800BBAC8 := 3 (bytes), D_800BBB00 := 0 (byte), D_800BBA98 and D_800BBAD0 := 0x00F00000, then r := the record at the word h+0x30 and
 *   D_8010A5D8 := 0x00500000, St02_start_scene_effect_f1E_accum := 0xFF060000, byte r+9 := 6, words r+0x1C, +0x20, +0x24 := 0, byte r+0xA := 0, halfword r+0x15E := 0x4210; then (St02_start_scene_effect loaded after those stores)
 *   byte St02_start_scene_effect->0xD := 1 and St02_color_overlay_on := 1.
 *   then, with the word +0x10 read again, if it is below 0xB4 (signed): D_800BBA98, D_800BBAD0 -= 0x15555; a := St02_start_scene_effect_f1E_accum + 0x15555; halfword St02_start_scene_effect->0x1E := a >> 16; the word +0x10 is read
 *   once more (the halfword store may have changed it); St02_start_scene_effect_f1E_accum := a; St02_color_overlay_on, St02_color_overlay_blend_mode := 1; St02_color_overlay_b, EC, E8 := (+0x10) * 96 / 180 (signed, toward zero).
 * Cases put the stage records over the globals and over the object itself, so the store order and the reloads of +0x10 are observable. The image of ps1ram is compared after each call.
 * Flawed models run on the same cases and must each be rejected at least once. */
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

void st02__Stg_scene_phase_step(StgHdlRec *h);

#define H 0x00170000u /* the object */
#define PSMASK 0x1FFFFFu
#define KSEG 0x80000000u
#define G_A90 0x000BBA90u
#define G_A98 0x000BBA98u
#define G_AC8 0x000BBAC8u
#define G_AD0 0x000BBAD0u
#define G_B00 0x000BBB00u
#define G_D4 0x0010A5D4u
#define G_D8 0x0010A5D8u
#define G_DC 0x0010A5DCu
#define G_E4 0x0010A5E4u
#define G_E8 0x0010A5E8u
#define G_EC 0x0010A5ECu
#define G_F0 0x0010A5F0u
#define G_F4 0x0010A5F4u

enum {
    F_A90, F_AC8, F_B00, F_A98INIT, F_AD0INIT, F_D8, F_DC, F_R09, F_R0A, F_R1C, F_R24, F_R15E, F_D4F0D, F_E4INIT, F_NORELOAD, F_THRESH, F_UNSIGNED, F_A98SIGN, F_AD0KEPT, F_DCDELTA,
    F_NOSH, F_SHLOW, F_NOE4, F_NOF4, F_MUL95, F_FLOOR, F_CACHED, F_NOF0, F_NOEC, F_NOE8, F_NFLAW
};
static const char *const FLAW_NAME[F_NFLAW] = {
    "A90 := 2", "AC8 := 0", "B00 kept", "A98 init 0xF10000", "AD0 init kept", "D8 0x510000", "DC init 0xFF050000", "byte 9 := 7", "byte A kept", "f1C kept", "f24 kept", "f15E := 0x4211",
    "D4->0xD := 0", "E4 init kept", "second test on the cached +0x10", "threshold 0xB5", "unsigned compare", "A98 += ", "AD0 kept", "DC delta 0x15556", "no halfword store", "low half stored",
    "E4 kept", "F4 kept", "*95", "floor division", "multiply uses the cached +0x10", "F0 kept", "EC kept", "E8 kept"
};

static u8 base_ram[PS1_RAM_SIZE], init_ram[PS1_RAM_SIZE], c_ram[PS1_RAM_SIZE], keep_ram[PS1_RAM_SIZE];
static unsigned rejected[F_NFLAW];
static int ncases, ninit, nsecond;
static u32 rs = 0x80100524u;

static u32 rng(void) {
    rs ^= rs << 13;
    rs ^= rs >> 17;
    rs ^= rs << 5;
    return rs;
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

/* the asm, over ps1ram; flaw < 0: the real thing */
static void model(int flaw) {
    u32 r, r2, a, f10;
    s32 q;
    u32 first10;

    first10 = rd32(ps1ram, H + 0x10);
    if (first10 == 0) {
        ps1ram[G_A90] = flaw == F_A90 ? 2 : 3;
        if (flaw != F_AC8) {
            ps1ram[G_AC8] = 3;
        }
        if (flaw != F_B00) {
            ps1ram[G_B00] = 0;
        }
        wr32(ps1ram, G_A98, flaw == F_A98INIT ? 0x00F10000u : 0x00F00000u);
        if (flaw != F_AD0INIT) {
            wr32(ps1ram, G_AD0, 0x00F00000u);
        }
        r = rd32(ps1ram, H + 0x30);
        wr32(ps1ram, G_D8, flaw == F_D8 ? 0x00510000u : 0x00500000u);
        wr32(ps1ram, G_DC, flaw == F_DC ? 0xFF050000u : 0xFF060000u);
        ps1ram[(r + 9) & PSMASK] = flaw == F_R09 ? 7 : 6;
        if (flaw != F_R1C) {
            wr32(ps1ram, r + 0x1C, 0);
        }
        wr32(ps1ram, r + 0x20, 0);
        if (flaw != F_R24) {
            wr32(ps1ram, r + 0x24, 0);
        }
        if (flaw != F_R0A) {
            ps1ram[(r + 0xA) & PSMASK] = 0;
        }
        wr16(ps1ram, r + 0x15E, flaw == F_R15E ? 0x4211 : 0x4210);
        r2 = rd32(ps1ram, G_D4);
        ps1ram[(r2 + 0xD) & PSMASK] = flaw == F_D4F0D ? 0 : 1;
        if (flaw != F_E4INIT) {
            ps1ram[G_E4] = 1;
        }
    }
    f10 = flaw == F_NORELOAD ? first10 : rd32(ps1ram, H + 0x10);
    if (flaw == F_UNSIGNED ? f10 < 0xB4u : flaw == F_THRESH ? (s32)f10 < 0xB5 : (s32)f10 < 0xB4) {
        nsecond++;
        if (flaw == F_A98SIGN) {
            wr32(ps1ram, G_A98, rd32(ps1ram, G_A98) + 0x15555u);
        } else {
            wr32(ps1ram, G_A98, rd32(ps1ram, G_A98) - 0x15555u);
        }
        if (flaw != F_AD0KEPT) {
            wr32(ps1ram, G_AD0, rd32(ps1ram, G_AD0) - 0x15555u);
        }
        a = rd32(ps1ram, G_DC) + (flaw == F_DCDELTA ? 0x15556u : 0x15555u);
        r2 = rd32(ps1ram, G_D4);
        if (flaw != F_NOSH) {
            wr16(ps1ram, r2 + 0x1E, (u16)(flaw == F_SHLOW ? a : a >> 16));
        }
        wr32(ps1ram, G_DC, a);
        if (flaw != F_NOE4) {
            ps1ram[G_E4] = 1;
        }
        if (flaw != F_NOF4) {
            ps1ram[G_F4] = 1;
        }
        q = (s32)(flaw == F_CACHED ? f10 : rd32(ps1ram, H + 0x10)) * (flaw == F_MUL95 ? 95 : 96);
        q = flaw == F_FLOOR ? (q >= 0 ? q / 180 : -((-q + 179) / 180)) : q / 180;
        if (flaw != F_NOF0) {
            ps1ram[G_F0] = (u8)q;
        }
        if (flaw != F_NOEC) {
            ps1ram[G_EC] = (u8)q;
        }
        if (flaw != F_NOE8) {
            ps1ram[G_E8] = (u8)q;
        }
    }
}

static void run_case(void) {
    int f;

    memcpy(init_ram, ps1ram, PS1_RAM_SIZE);
    st02__Stg_scene_phase_step((StgHdlRec *)(ps1ram + H));
    memcpy(c_ram, ps1ram, PS1_RAM_SIZE);

    memcpy(ps1ram, init_ram, PS1_RAM_SIZE);
    model(-1);
    if (memcmp(c_ram, ps1ram, PS1_RAM_SIZE) != 0) {
        u32 o;

        for (o = 0; o < PS1_RAM_SIZE; o++) {
            if (c_ram[o] != ps1ram[o]) {
                fprintf(stderr, "case %d (f10 %08x f30 %08x d4 %08x): byte %05x C %02x model %02x\n", ncases, rd32(init_ram, H + 0x10), rd32(init_ram, H + 0x30), rd32(init_ram, G_D4), o, c_ram[o], ps1ram[o]);
                break;
            }
        }
    }
    FT_CHECK(memcmp(c_ram, ps1ram, PS1_RAM_SIZE) == 0);
    ninit += rd32(init_ram, H + 0x10) == 0;

    for (f = 0; f < F_NFLAW; f++) {
        memcpy(ps1ram, init_ram, PS1_RAM_SIZE);
        model(f);
        if (memcmp(c_ram, ps1ram, PS1_RAM_SIZE) != 0) {
            rejected[f]++;
        }
    }
    memcpy(ps1ram, base_ram, PS1_RAM_SIZE);
    ncases++;
}

/* The stage record of +0x30 never lies over the globals D_8010A5Dx in the game, so cases with it there (which the PC build's alias analysis does not honour either) are left out; the order
 * of those stores against the record's is then not observable. */
/* an address in the record area, 4-byte aligned, clear of the object */
static u32 rec_addr(void) {
    return KSEG | (0x00180000u + (rng() & 0xFFFu) * 4);
}

void functest_st02_Stg_scene_phase_step(void) {
    static const s32 F10[] = {0, 1, -1, -5, 0xB3, 0xB4, 0xB5, 179, 90, 0x100, 0x7FFFFFFF};
    static const u32 DC[] = {0, 0xFFFEAAAB, 0xFFFFEAAB, 0x1234FFFF, 0x80000000};
    unsigned i, j, k;

    memcpy(keep_ram, ps1ram, PS1_RAM_SIZE);
    for (i = 0; i < PS1_RAM_SIZE; i += 4) {
        u32 w = rng();

        memcpy(base_ram + i, &w, 4);
    }
    memcpy(ps1ram, base_ram, PS1_RAM_SIZE);
    for (i = 0; i < sizeof DC / sizeof DC[0]; i++) {
        for (j = 0; j < sizeof F10 / sizeof F10[0]; j++) {
            for (k = 0; k < 4; k++) {
                u32 f30 = rec_addr();
                u32 d4 = rec_addr();

                switch (k) {
                case 1: /* the sh at 0x15E hits the high half of the +0x10 word of the object (the record stays 4-byte aligned) */
                    f30 = KSEG | (H + 0x12 - 0x15E);
                    break;
                case 2: /* the sh through St02_start_scene_effect changes the high half of +0x10 */
                    d4 = KSEG | (H + 0x12 - 0x1E);
                    break;
                case 3: /* the sb through St02_start_scene_effect sets byte 1 of +0x10 */
                    d4 = KSEG | (H + 4);
                    break;
                default:
                    break;
                }
                wr32(ps1ram, H + 0x10, (u32)F10[j]);
                wr32(ps1ram, H + 0x30, f30);
                wr32(ps1ram, G_D4, d4);
                wr32(ps1ram, G_DC, DC[i]);
                run_case();
            }
        }
    }
    printf("Stg_scene_phase_step: %d cases (%d init, %d second branch); flawed models rejected:", ncases, ninit, nsecond);
    for (i = 0; i < F_NFLAW; i++) {
        printf(" %u", rejected[i]);
    }
    printf("\n");
    for (i = 0; i < F_NFLAW; i++) {
        if (rejected[i] == 0) {
            fprintf(stderr, "Stg_scene_phase_step: the flawed model \"%s\" was never rejected\n", FLAW_NAME[i]);
        }
        FT_CHECK(rejected[i] > 0);
    }
    memcpy(ps1ram, keep_ram, PS1_RAM_SIZE);
}
