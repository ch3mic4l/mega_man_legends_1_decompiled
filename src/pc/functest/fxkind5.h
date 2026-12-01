/* DATA-OK: synthetic fixtures. Shared test of the family-571 effect spawner (m7-stgunblock1 r1; st06 Stg_fx_spawn_kind5_at_point
 * and Stg_fx_spawn_kind5_at_point_b, st14 Stg_fx_spawn_kind5_at_point: 108 B, the same asm in all three). The asm:
 * v0 = Pool_take_class80_object(); when it is NULL,
 * return; else sb 5 at +0, sb 0x80 at +2, sb 0x42 at +3, then per axis lhu vec+0/+2/+4 and sh it at +0x38/+0x3A/+0x3C,
 * load and store interleaved. The allocator is the ft_hook_debris double: it returns NULL in every fourth case, else
 * the effect record in ps1ram. Vector placements: apart from the record, and inside it at +0x36, +0x3A, +0x3C and +0
 * (an earlier store is then read back: the per-axis order and the byte stores before the copies are observed).
 * Every RAM byte is compared with the model, which follows the asm by byte offsets (not StgFx), and the allocator
 * must be called exactly once. A flawed model (all three loads before the stores) must be rejected at least once.
 * A test file defines FK_SYM (the C symbol of the PC build) and FK_ENTRY, then includes this header. */
#ifndef FXKIND5_H
#define FXKIND5_H
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "runtime.h"
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

void FK_SYM(StgPos *vec);

#define FK_FX 0x1D0000u

static unsigned fk_calls;
static long long fk_ret;

static long long fk_alloc(int k, long long a, long long b, long long c) {
    (void)a; (void)b; (void)c;
    FT_CHECK(k == FTG_31618);
    fk_calls++;
    return fk_ret;
}

static void fk_copy_axis(unsigned char *im, u32 vec, unsigned i) {
    unsigned short h;
    memcpy(&h, im + vec + 2 * i, 2);
    memcpy(im + FK_FX + 0x38 + 2 * i, &h, 2);
}

/* flawed != 0: the three loads before the three stores (the order the asm does not have) */
static void fk_model(unsigned char *im, u32 vec, int got, int flawed) {
    unsigned char *f = im + FK_FX;
    unsigned short h[3];
    unsigned i;
    if (!got) return;
    f[0] = 5;
    f[2] = 0x80;
    f[3] = 0x42;
    if (!flawed) {
        for (i = 0; i < 3; i++) fk_copy_axis(im, vec, i);
        return;
    }
    memcpy(h, im + vec, 6);
    memcpy(f + 0x38, h, 6);
}

void FK_ENTRY(void) {
    static const u32 vecs[] = {0x1E0000u, FK_FX + 0x36, FK_FX + 0x3A, FK_FX + 0x3C, FK_FX, 0x1E0012u};
    unsigned char *keep = malloc(PS1_RAM_SIZE), *want = malloc(PS1_RAM_SIZE), *bad = malloc(PS1_RAM_SIZE);
    FtGenHook *old = ft_hook_debris;
    unsigned cs, j, rejected = 0;
    FT_CHECK(keep && want && bad);
    if (!keep || !want || !bad) { free(keep); free(want); free(bad); return; }
    memcpy(keep, ps1ram, PS1_RAM_SIZE);
    for (cs = 0; cs < 48; cs++) {
        u32 vec = vecs[cs % 6];
        int got = cs % 4 != 3;
        for (j = 0; j < 0x60; j++) ps1ram[FK_FX + j] = (j * 59 + cs * 23 + 7) & 255;
        for (j = 0; j < 0x20; j++) ps1ram[0x1E0000u + j] = (j * 41 + cs * 13 + 3) & 255;
        memcpy(want, ps1ram, PS1_RAM_SIZE);
        memcpy(bad, ps1ram, PS1_RAM_SIZE);
        fk_model(want, vec, got, 0);
        fk_model(bad, vec, got, 1);
        if (memcmp(want, bad, PS1_RAM_SIZE) != 0) rejected++;
        fk_ret = got ? (long long)(intptr_t)(ps1ram + FK_FX) : 0;
        fk_calls = 0;
        ft_hook_debris = fk_alloc;
        FK_SYM((StgPos *)(ps1ram + vec));
        ft_hook_debris = old;
        FT_CHECK(fk_calls == 1);
        FT_CHECK(memcmp(ps1ram, want, PS1_RAM_SIZE) == 0);
    }
    FT_CHECK(rejected > 0);
    memcpy(ps1ram, keep, PS1_RAM_SIZE);
    free(keep); free(want); free(bad);
}
#endif
