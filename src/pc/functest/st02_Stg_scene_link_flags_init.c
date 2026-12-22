/* DATA-OK: test file, not game data (record offsets and synthetic values only). */
/* Equivalence test of the FAKEMATCH(D7) `Stg_scene_link_flags_init` of the st02 overlay (src/ovl/st02/opening_flight_scene.c; the C symbol of the PC build is st02__Stg_scene_link_flags_init): when the word at record +0x10
 * is 0 it sets up a state and starts an effect. The expectation comes from the original asm (the st02 split function at 0x80100694), read instruction by instruction and
 * written as `model()` over an image of ps1ram, independent of the C:
 *   byte St02_color_overlay_on := 0; the byte at +0x0D of the record whose address is the word St02_start_scene_effect := 0; halfwords D_800BBC3A := 0x80 and D_800BBCE2 := 0x100;
 *   bytes D_800BBAC8 := 0, D_800BBA90 := 0, D_800BBC18 := 3, D_800BBCC0 := 3, D_800BBCF0 := 1;
 *   then Stg_fx_follow_spawn(the word at record +0x30, 0x3E8, 0, -0x1F4): it takes the first free record of the 0x48-byte pool at Pool_class80_records (two banks of 32; in-use words
 *   Pool_class80_in_use and Pool_class80_in_use_high; Pool_take_small_effect: the record's bit is set, +2 halfword, +4, +8, +0xC and +0x10 words zeroed, byte +6 := 3), and when there is one sets byte +0 := 1,
 *   +2 := 7, +3 := 2, +6 |= 0x20, +0xC := 7, the words +0x28 := arg0, +0x2C := 0x3E8, +0x30 := 0, +0x34 := the sign-extended -0x1F4.
 * Both callees run for real (the allocator has its own test); the whole of ps1ram and the scratchpad are compared after each call. NOT covered: a record at St02_start_scene_effect that overlaps
 * the pool or the globals (the PC gcc assumes ps1ram-derived pointers do not alias named overlay globals). Flawed models run on the same cases and must each be rejected at least once. */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ovl/stgrec.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

void st02__Stg_scene_link_flags_init(StgHdlRec *h);

#define REC 0x00170000u
#define R2 0x00172000u /* the record at St02_start_scene_effect */
#define PSMASK 0x1FFFFFu
#define A5E4 0x0010A5E4u
#define A5D4 0x0010A5D4u
#define BC3A 0x000BBC3Au
#define BCE2 0x000BBCE2u
#define BAC8 0x000BBAC8u
#define BA90 0x000BBA90u
#define BC18 0x000BBC18u
#define BCC0 0x000BBCC0u
#define BCF0 0x000BBCF0u
#define POOL 0x000A3B40u
#define INUSE 0x00098838u

enum {
    F_GATEINV, F_NOA5E4, F_NOF0D, F_F0D_REC, F_C3A, F_CE2, F_NOAC8, F_NOA90, F_C18, F_CC0, F_CF0, F_ARG0, F_ARG1, F_ARG2, F_ARG3, F_ARG3U, F_NOCALL, F_NOKIND, F_F3, F_F06, F_NFLAW
};
static const char *const FLAW_NAME[F_NFLAW] = {
    "gate inverted", "St02_color_overlay_on not cleared", "f0D not cleared", "f0D cleared in the record at +0x30", "D_800BBC3A wrong", "D_800BBCE2 wrong", "D_800BBAC8 not cleared",
    "D_800BBA90 not cleared", "D_800BBC18 wrong", "D_800BBCC0 wrong", "D_800BBCF0 wrong", "arg0 not the word at +0x30", "arg1 0x3E7", "arg2 1", "arg3 +0x1F4", "arg3 zero-extended",
    "no call", "effect kind not set", "effect f3 wrong", "effect f06 not or'ed",
};

static u8 base_ram[PS1_RAM_SIZE], init_ram[PS1_RAM_SIZE], c_ram[PS1_RAM_SIZE], f_ram[PS1_RAM_SIZE], keep_ram[PS1_RAM_SIZE];
static u8 init_scr[PS1_SCRATCH_SIZE], keep_scr[PS1_SCRATCH_SIZE];
static unsigned rejected[F_NFLAW];
static int ncases, nlit, nrun, nfull;
static u32 rs = 0x6A09E667u;

static u32 rng(void) {
    rs ^= rs << 13;
    rs ^= rs >> 17;
    rs ^= rs << 5;
    return rs;
}

static u32 rd32(const u8 *ram, u32 a) {
    u32 v;

    memcpy(&v, ram + (a & PSMASK), 4); /* PS1-layout */
    return v;
}

static void wr8(u8 *ram, u32 a, u8 v) {
    ram[a & PSMASK] = v;
}

static void wr16(u8 *ram, u32 a, u16 v) {
    memcpy(ram + (a & PSMASK), &v, 2); /* PS1-layout */
}

static void wr32(u8 *ram, u32 a, u32 v) {
    memcpy(ram + (a & PSMASK), &v, 4); /* PS1-layout */
}

/* Pool_take_small_effect + Stg_fx_follow_spawn's tail, from the asm; returns nothing, writes the effect record when a slot is free */
static void alloc_fx(u8 *ram, int flaw, u32 a0, u32 a1, u32 a2, u32 a3) {
    unsigned bank, i;

    for (bank = 0; bank < 2; bank++) {
        u32 w = rd32(ram, INUSE + bank * 4);

        for (i = 0; i < 32; i++) {
            if ((w & (0x80000000u >> i)) == 0) {
                u32 s = POOL + (i + bank * 32) * 0x48;

                wr32(ram, INUSE + bank * 4, w | (0x80000000u >> i));
                wr16(ram, s + 2, 0);
                wr32(ram, s + 4, 0);
                wr32(ram, s + 0xC, 0);
                wr32(ram, s + 8, 0);
                wr8(ram, s + 6, 3);
                wr32(ram, s + 0x10, 0);
                if (flaw != F_NOKIND) {
                    wr8(ram, s, 1);
                }
                wr8(ram, s + 2, 7);
                wr8(ram, s + 3, flaw == F_F3 ? 3 : 2);
                wr8(ram, s + 6, flaw == F_F06 ? 0x20 : (u8)(ram[(s + 6) & PSMASK] | 0x20));
                wr8(ram, s + 0xC, 7);
                wr32(ram, s + 0x28, a0);
                wr32(ram, s + 0x2C, a1);
                wr32(ram, s + 0x30, a2);
                wr32(ram, s + 0x34, a3);
                return;
            }
        }
    }
}

/* the asm, over `ram`; flaw < 0: the real thing */
static void model(u8 *ram, int flaw) {
    int gate = rd32(ram, REC + 0x10) == 0;
    u32 a0, a1 = 0x3E8, a2 = 0, a3 = 0xFFFFFE0Cu;

    if (flaw == F_GATEINV) {
        gate = !gate;
    }
    if (!gate) {
        return;
    }
    a0 = rd32(ram, REC + 0x30);
    if (flaw != F_NOA5E4) {
        wr8(ram, A5E4, 0);
    }
    if (flaw == F_F0D_REC) {
        wr8(ram, a0 + 0x0D, 0);
    } else if (flaw != F_NOF0D) {
        wr8(ram, rd32(ram, A5D4) + 0x0D, 0);
    }
    wr16(ram, BC3A, flaw == F_C3A ? 0x100 : 0x80);
    wr16(ram, BCE2, flaw == F_CE2 ? 0x80 : 0x100);
    if (flaw != F_NOAC8) {
        wr8(ram, BAC8, 0);
    }
    if (flaw != F_NOA90) {
        wr8(ram, BA90, 0);
    }
    wr8(ram, BC18, flaw == F_C18 ? 1 : 3);
    wr8(ram, BCC0, flaw == F_CC0 ? 0 : 3);
    wr8(ram, BCF0, flaw == F_CF0 ? 3 : 1);
    if (flaw == F_ARG0) {
        a0 = 0;
    }
    if (flaw == F_ARG1) {
        a1 = 0x3E7;
    }
    if (flaw == F_ARG2) {
        a2 = 1;
    }
    if (flaw == F_ARG3) {
        a3 = 0x1F4;
    }
    if (flaw == F_ARG3U) {
        a3 = 0xFE0Cu;
    }
    if (flaw != F_NOCALL) {
        alloc_fx(ram, flaw, a0, a1, a2, a3);
    }
}

static void run_case(void) {
    int f;

    memcpy(init_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(init_scr, g_scratch, PS1_SCRATCH_SIZE);
    st02__Stg_scene_link_flags_init((StgHdlRec *)(ps1ram + REC));
    memcpy(c_ram, ps1ram, PS1_RAM_SIZE);
    FT_CHECK(memcmp(g_scratch, init_scr, PS1_SCRATCH_SIZE) == 0);

    memcpy(f_ram, init_ram, PS1_RAM_SIZE);
    model(f_ram, -1);
    FT_CHECK(memcmp(c_ram, f_ram, PS1_RAM_SIZE) == 0);
    nrun += rd32(init_ram, REC + 0x10) == 0;
    nfull += rd32(init_ram, INUSE) == 0xFFFFFFFFu && rd32(init_ram, INUSE + 4) == 0xFFFFFFFFu;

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

/* f10 of the record, the two in-use words, the word at +0x30; the record at St02_start_scene_effect is R2 */
static void setup_case(u32 f10, u32 w0, u32 w1, u32 w30) {
    memcpy(ps1ram, base_ram, PS1_RAM_SIZE);
    wr32(ps1ram, REC + 0x10, f10);
    wr32(ps1ram, REC + 0x30, w30);
    wr32(ps1ram, A5D4, PS1_KSEG0_BASE | R2);
    wr32(ps1ram, INUSE, w0);
    wr32(ps1ram, INUSE + 4, w1);
}

static void literal_rows(void) {
    static const u32 F10[] = {0, 1, 0xFFFFFFFFu, 0x80000000u, 0x00010000u, 0x100u, 0xFFu};
    static const u32 W[] = {0, 0xFFFFFFFFu, 0x80000000u, 0x7FFFFFFFu, 0xFFFFFFFEu, 0x55555555u, 0xAAAAAAAAu};
    unsigned i, j, k;

    for (i = 0; i < sizeof F10 / sizeof F10[0]; i++) {
        for (j = 0; j < sizeof W / sizeof W[0]; j++) {
            for (k = 0; k < sizeof W / sizeof W[0]; k++) {
                setup_case(F10[i], W[j], W[k], (u32)rng());
                run_case();
                nlit++;
            }
        }
    }
}

static void sweep(unsigned count) {
    unsigned k;

    for (k = 0; k < count; k++) {
        u32 f10 = (rng() & 1) ? 0 : (u32)rng();
        u32 w0 = (rng() & 3) == 0 ? 0xFFFFFFFFu : (u32)rng();
        u32 w1 = (rng() & 3) == 0 ? 0xFFFFFFFFu : (u32)rng();

        setup_case(f10, w0, w1, (u32)rng());
        run_case();
    }
}

void functest_st02_Stg_scene_link_flags_init(void) {
    u32 i;

    memcpy(keep_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(keep_scr, g_scratch, PS1_SCRATCH_SIZE);
    for (i = 0; i < PS1_RAM_SIZE; i += 4) {
        u32 w = rng();

        memcpy(base_ram + i, &w, 4);
    }
    literal_rows();
    sweep(500);
    printf("Stg_scene_link_flags_init: %d cases (%d literal rows, %d run, %d with the pool full); flawed models rejected:", ncases, nlit, nrun, nfull);
    for (i = 0; i < F_NFLAW; i++) {
        printf(" %u", rejected[i]);
    }
    printf("\n");
    FT_CHECK(nrun > 0 && nfull > 0);
    for (i = 0; i < F_NFLAW; i++) {
        if (rejected[i] == 0) {
            fprintf(stderr, "Stg_scene_link_flags_init: the flawed model \"%s\" was never rejected\n", FLAW_NAME[i]);
        }
        FT_CHECK(rejected[i] > 0);
    }
    memcpy(ps1ram, keep_ram, PS1_RAM_SIZE);
    memcpy(g_scratch, keep_scr, PS1_SCRATCH_SIZE);
}
