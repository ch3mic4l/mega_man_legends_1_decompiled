/* Equivalence test of `Sce_flag_test` (FAKEMATCH(frame-pad) since m7-mainpromo5; src/main/game_80017618.c): whether scenario flag `flag` is set in
 * the bit area Sce_flag. The expectation comes from the original asm, read instruction by instruction (Sce_flag_test.s of the matching build's split):
 *
 *   - a1 = flag & 7; a0 = flag >> 3 (srl: a logical shift of the whole 32-bit argument); v1 = 0x80;
 *   - v0 = the byte Sce_flag[a0] (lbu: unsigned); v1 = 0x80 >> a1 (srav of a positive value: bit 7 - (flag & 7), so flag 8k is the byte's top bit);
 *   - returns sltu v0, zero, (v0 & v1): exactly 1 when that bit is set, else 0; nothing is written (the 8 B frame holds no store).
 *
 * Two independent expectations per call: (1) by construction: bit 7 - (flag % 8) of the byte flag / 8 of a snapshot, tested with a division and a
 * remainder; (2) `asm_model()`, the asm's steps (andi, srl, srav, and, sltu) on a shadow image. Neither calls the C. Synthetic data in `ps1ram` at the
 * symbol's offset (syms.ld binds Sce_flag to ps1ram + 0xBE378): the flag area with margins is filled with all zeros, all ones, one bit per byte
 * (every position) and random bytes; every argument 0..0xFFF (the game's flags are 0..0x7FF: Sce_flag is 0x100 bytes; 0x800..0xFFF read the next
 * bytes, the plain arithmetic of the asm) and random ones below 0x10000. The whole area is compared after each call, so a stray store shows.
 * Not called: arguments whose byte address (flag >> 3) leaves the 2 MiB of RAM (flag >= 0xA0E440): an unchecked access, as for Sce_flag_clear.
 * The flag area and the hook are saved first and restored exactly at the end (checked), so the tests that run after this one see what they saw before. */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"
#include "wraps.h"

#include <stdio.h>
#include <string.h>

s32 Sce_flag_test(u32 flag);

#define FLAG_OFF 0x000BE378u /* Sce_flag: the flag bits */
#define AREA_F 0x000BE300u   /* the flag area with margins; covers the byte of every argument below 0x10000 */
#define AREA_F_LEN 0x2100u

static u8 shadow_f[AREA_F_LEN];
static u8 saved_f[AREA_F_LEN];

static u32 rng_state = 0x1DA58u;
static u32 rng(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}

/* the asm on a shadow image */
static s32 asm_model(u32 a0, const u8 *f) {
    u32 a1 = a0 & 7;
    u32 v1 = 0x80;
    u32 v0;

    a0 = a0 >> 3;
    v0 = f[FLAG_OFF - AREA_F + a0];
    v1 = (u32)((s32)v1 >> a1);
    v0 = v0 & v1;
    return 0 < v0;
}

/* by construction: bit 7 - flag % 8 of byte flag / 8 */
static s32 by_construction(u32 flag, const u8 *f) {
    u32 byte = f[FLAG_OFF - AREA_F + flag / 8];
    u32 bitno = 7 - flag % 8;
    return (byte / (1u << bitno)) % 2;
}

static void run_one(u32 flag, int fill) {
    u8 *area = ps1ram + AREA_F;
    s32 got, want_asm, want_built;
    int same;

    want_asm = asm_model(flag, shadow_f);
    want_built = by_construction(flag, shadow_f);
    got = Sce_flag_test(flag);
    same = memcmp(area, shadow_f, AREA_F_LEN) == 0;
    if (got != want_asm || got != want_built || !same)
        fprintf(stderr, "Sce_flag_test(0x%X, fill %d): got %d, asm %d, by construction %d%s\n", flag, fill, got, want_asm, want_built,
                same ? "" : ", the flag area changed");
    FT_CHECK(got == want_asm);
    FT_CHECK(got == want_built);
    FT_CHECK(want_asm == want_built); /* a check of the test */
    FT_CHECK(same);                   /* only read */
}

void functest_Sce_flag_test(void) {
    u32 k, flag;
    int fill, rep, set_seen = 0, clear_seen = 0;
    FtFlagQuery *saved_hook = ft_hook_Sce_flag_test;

    memcpy(saved_f, ps1ram + AREA_F, AREA_F_LEN); /* the shared RAM window, restored exactly at the end */
    ft_hook_Sce_flag_test = NULL; /* the call reaches the production function through its --wrap (FUNCTEST_FIXED_WRAPS) */

    for (fill = 0; fill < 11; fill++) {
        for (k = 0; k < AREA_F_LEN; k++)
            shadow_f[k] = fill == 0 ? 0x00 : fill == 1 ? 0xFF : fill < 10 ? (u8)(1u << (fill - 2)) : (u8)rng();
        memcpy(ps1ram + AREA_F, shadow_f, AREA_F_LEN);
        for (flag = 0; flag < 0x1000; flag++) {
            run_one(flag, fill);
            if (by_construction(flag, shadow_f))
                set_seen++;
            else
                clear_seen++;
        }
        for (rep = 0; rep < 256; rep++)
            run_one(rng() & 0xFFFFu, fill);
    }
    /* every bit position read as set and as clear: the one-bit fills place the set bit at each position in turn */
    FT_CHECK(set_seen > 0 && clear_seen > 0);
    /* the flag 8k is the top bit of byte k: with only bit 7 set in every byte, exactly the flags 8k test set */
    for (k = 0; k < AREA_F_LEN; k++)
        shadow_f[k] = 0x80;
    memcpy(ps1ram + AREA_F, shadow_f, AREA_F_LEN);
    for (flag = 0; flag < 0x800; flag++)
        FT_CHECK(Sce_flag_test(flag) == ((flag & 7) == 0));
    memcpy(ps1ram + AREA_F, saved_f, AREA_F_LEN);
    ft_hook_Sce_flag_test = saved_hook;
    FT_CHECK(memcmp(ps1ram + AREA_F, saved_f, AREA_F_LEN) == 0 && ft_hook_Sce_flag_test == saved_hook);
}
