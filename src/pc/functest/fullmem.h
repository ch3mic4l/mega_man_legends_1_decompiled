/* Whole-memory images for the FUNCTIONAL equivalence tests (no game data): the complete RAM (ps1ram, 2 MiB) and the complete scratchpad (g_scratch, PS1_SCRATCH_SIZE) as one value. A test
 * snapshots both before the model, after the model, after the C, compares every byte against the literal image (the entry image plus exactly the stores the asm makes) and puts the entry image back
 * between the runs and the cases, so a stray store anywhere, or one case leaking into the next, is a difference.
 *
 * fm_pattern() gives the base image a non-uniform, position-dependent content, so that a stray store of 0 (or of any one constant) over an untouched byte still changes it.
 * fm_far_controls() is the negative control of the whole-image comparison: the same stray store far from everything the function touches (RAM +0x1F0010, scratchpad +0x1F00) applied to
 * both results, which then still equal each other; the literal comparison must reject each. */
#ifndef FULLMEM_H
#define FULLMEM_H

#include "common.h"
#include "memmap.h"
#include "runtime.h"
#include "functest.h"

#include <stdio.h>
#include <string.h>

typedef struct {
    u8 ram[PS1_RAM_SIZE];
    u8 scr[PS1_SCRATCH_SIZE];
} FmImg;

#define FM_FAR_RAM 0x1F0010u
#define FM_FAR_SCR 0x1F00u

static void fm_save(FmImg *d) {
    memcpy(d->ram, ps1ram, PS1_RAM_SIZE);
    memcpy(d->scr, g_scratch, PS1_SCRATCH_SIZE);
}
static void fm_load(const FmImg *s) {
    memcpy(ps1ram, s->ram, PS1_RAM_SIZE);
    memcpy(g_scratch, s->scr, PS1_SCRATCH_SIZE);
}
static void fm_copy(FmImg *d, const FmImg *s) {
    memcpy(d, s, sizeof(*d));
}
static int fm_equal(const FmImg *a, const FmImg *b) {
    return memcmp(a->ram, b->ram, PS1_RAM_SIZE) == 0 && memcmp(a->scr, b->scr, PS1_SCRATCH_SIZE) == 0;
}

/* a pseudo-random but fixed byte per address (never constant over a run of bytes) */
static u8 fm_pat(u32 i) {
    u32 x = i * 2654435761u;

    return (u8)((x >> 24) ^ (x >> 11) ^ i);
}
/* the live RAM and scratchpad get the pattern (a test calls this first, then installs its tables and fixtures) */
static void fm_pattern(void) {
    u32 i;

    for (i = 0; i < PS1_RAM_SIZE; i++)
        ps1ram[i] = fm_pat(i);
    for (i = 0; i < PS1_SCRATCH_SIZE; i++)
        g_scratch[i] = fm_pat(i + 0x300000u);
}

/* the first differing byte of `got` against `want` (reported); 1 when they differ */
static int fm_cmp(const char *what, const char *which, const FmImg *want, const FmImg *got) {
    u32 k;

    for (k = 0; k < PS1_RAM_SIZE; k++)
        if (want->ram[k] != got->ram[k]) {
            fprintf(stderr, "%s: %s differs from the literal image at RAM 0x%X: 0x%02X, want 0x%02X\n", what, which, k, got->ram[k], want->ram[k]);
            return 1;
        }
    for (k = 0; k < PS1_SCRATCH_SIZE; k++)
        if (want->scr[k] != got->scr[k]) {
            fprintf(stderr, "%s: %s differs from the literal image at scratchpad 0x%X: 0x%02X, want 0x%02X\n", what, which, k, got->scr[k], want->scr[k]);
            return 1;
        }
    return 0;
}

/* The far-store controls. `got_c` and `got_m` (equal to each other) get one stray byte store at RAM +FM_FAR_RAM, then at scratchpad +FM_FAR_SCR (each undone afterwards): they still equal
 * each other, and `want` must differ from both. Returns the number of controls rejected (2 when both stores are rejected in both results, else less); `n_run` counts the controls run. */
static int fm_far_controls(const FmImg *want, FmImg *got_c, FmImg *got_m, unsigned *n_run) {
    int rejected = 0, which;

    if (!fm_equal(got_c, got_m))
        return 0;
    for (which = 0; which < 2; which++) {
        u8 *c = which == 0 ? &got_c->ram[FM_FAR_RAM] : &got_c->scr[FM_FAR_SCR];
        u8 *m = which == 0 ? &got_m->ram[FM_FAR_RAM] : &got_m->scr[FM_FAR_SCR];
        int ok;

        *c ^= 0x5A;
        *m ^= 0x5A;
        ok = fm_equal(got_c, got_m) && !fm_equal(want, got_c) && !fm_equal(want, got_m);
        *c ^= 0x5A;
        *m ^= 0x5A;
        (*n_run)++;
        rejected += ok;
    }
    return rejected;
}

#endif
