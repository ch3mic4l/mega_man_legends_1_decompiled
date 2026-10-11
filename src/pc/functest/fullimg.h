/* Full-image comparison helpers of the FUNCTIONAL equivalence tests (no game data). A test builds the expected memory image of a fixture row from the
 * initial snapshot plus the changes the asm makes, derived by hand from the asm (every other byte, the unchanged ones included, must stay as it was), and
 * compares the model and the C against that literal image, over the complete affected window. The model-equals-C comparison alone cannot see a store both
 * make wrongly; fi_control() shows that this comparison does (the collateral-store control: the same stray store applied to both results must be rejected). */
#ifndef FULLIMG_H
#define FULLIMG_H

#include "common.h"

#include <stdio.h>
#include <string.h>

/* the first differing byte of `got` against `want` over `len` bytes starting at the address `base` (reported); 1 when they differ, 0 when equal */
__attribute__((unused)) static int fi_cmp(const char *what, const char *which, const u8 *want, const u8 *got, u32 base, u32 len) {
    u32 k;

    for (k = 0; k < len; k++)
        if (want[k] != got[k]) {
            fprintf(stderr, "%s: %s differs from the literal image at 0x%X: 0x%02X, want 0x%02X\n", what, which, base + k, got[k], want[k]);
            return 1;
        }
    return 0;
}

/* the same, silent: 1 when the two differ */
__attribute__((unused)) static int fi_differs(const u8 *want, const u8 *got, u32 len) {
    return memcmp(want, got, len) != 0;
}

/* the collateral-store control: a copy of the C result and of the model result (equal to each other) get the same stray byte store in the middle of the
 * window; they still equal each other (a shared wrong change), and the literal comparison must reject both. Returns 1 when it does, else 0 */
__attribute__((unused)) static int fi_control(const u8 *want, const u8 *got_c, const u8 *got_m, u32 len) {
    u8 c[0x4000], m[0x4000];

    if (len > sizeof(c) || len == 0 || memcmp(got_c, got_m, len) != 0)
        return 0;
    memcpy(c, got_c, len);
    memcpy(m, got_m, len);
    c[len / 2] ^= 0x5A;
    m[len / 2] ^= 0x5A;
    return memcmp(c, m, len) == 0 && fi_differs(want, c, len) && fi_differs(want, m, len);
}

#endif
