/* DATA-OK: test fixture, not game data (formula and seeded bytes, offsets only). */
/* The model of the save image's checksums (func_80065384.c, func_80065E08.c; Group C of the card design), written from the asm (func_80065384.s,
 * func_80065E08.s of the matching build's split): the six blocks of the ring's words with their seed words, the sums by index parity, the result words
 * and the combined words at 0x1EF0..0x1EFC. `ss_pack` is what func_80065384 does (rand included, in the asm's order); `ss_verify` is func_80065E08's
 * checks in the asm's order (the first mismatch returns 3, all equal 0). `ss_flaw` selects a defect of the model for the flawed-model controls (0 = none). */
#ifndef SAVESUM_H
#define SAVESUM_H

#include "common.h"
#include "memmap.h"
#include "runtime.h"
#include "kernel.h"

#define SS_RING 0x000B5DB0u
#define SS_W(o) (*(u32 *)(ps1ram + SS_RING + (o)))

static unsigned ss_flaw;

typedef struct {
    u32 first, end, m0, m1, m2; /* words [first, end), the seed word at 4 * end, the masks of the three result words */
} SsBlock;

static const SsBlock ss_blocks[6] = {
    {0x00, 0x5C, 0x00000000u, 0xE1E1E1E1u, 0x57575757u}, {0x60, 0x6C, 0xFFFFFFFFu, 0x33333333u, 0xCCCCCCCCu}, {0x70, 0x7C, 0x69696969u, 0x2B2B2B2Bu, 0xB8B8B8B8u},
    {0x80, 0xDC, 0x00000000u, 0x1E1E1E1Eu, 0x75757575u}, {0xE0, 0x74C, 0xFFFFFFFFu, 0x33333333u, 0xCCCCCCCCu}, {0x750, 0x7B8, 0x96969696u, 0xB2B2B2B2u, 0x8B8B8B8Bu},
};

static u32 ss_rot16(u32 w) {
    return (w << 16) | (w >> 16);
}

static u32 ss_two_rand(void) {
    u32 hi = (u32)psyq_rand();
    u32 lo = (u32)psyq_rand();

    return ss_flaw == 1 ? (lo << 16) | hi : (hi << 16) | lo;
}

/* the sums of one block: s10 the rotated words, s14 over the odd and s18 over the even indices of w ^ (seed + index) */
static void ss_sums(const SsBlock *b, u32 *s10, u32 *s14, u32 *s18) {
    u32 i, w, seed = SS_W(4 * b->end);

    *s10 = *s14 = *s18 = 0;
    for (i = b->first; i < b->end; i++) {
        w = SS_W(4 * i);
        *s10 += ss_flaw == 2 ? w : ss_rot16(w);
        if (((i & 1u) != 0) != (ss_flaw == 7)) {
            *s14 += w ^ (seed + i);
        } else {
            *s18 += w ^ (seed + i);
        }
    }
}

/* the three words a block's sums give */
static void ss_results(const SsBlock *b, u32 out[3]) {
    u32 s10, s14, s18, seed = SS_W(4 * b->end);

    ss_sums(b, &s10, &s14, &s18);
    out[0] = (seed ^ (ss_flaw == 8 && b->first == 0x60 ? 0u : b->m0)) + s10;
    out[1] = (seed ^ (ss_flaw == 9 ? b->m2 : b->m1)) + s14;
    out[2] = (seed ^ (ss_flaw == 9 ? b->m1 : b->m2)) + s18;
}

/* the four combined words (0x1EF4, 0x1EF8, 0x1EFC, 0x1EF0) from the stored results */
static void ss_combined(u32 out[4]) {
    u32 a, b, c;

    a = ((SS_W(0x174) + SS_W(0x1B4)) ^ SS_W(0x170)) + ((SS_W(0x1F4) + SS_W(0x374)) ^ SS_W(0x1F0)) + ((SS_W(0x1D34) + SS_W(0x1EE4)) ^ SS_W(0x1D30));
    b = ((SS_W(0x178) + SS_W(0x1B8)) ^ SS_W(0x1B0)) + ((SS_W(0x1F8) + SS_W(0x378)) ^ SS_W(0x370)) + ((SS_W(0x1D38) + SS_W(0x1EE8)) ^ SS_W(0x1EE0));
    c = ((SS_W(0x17C) + SS_W(0x1BC)) ^ SS_W(0x170)) + ((SS_W(0x1FC) + SS_W(0x37C)) ^ SS_W(0x1B0)) + ((SS_W(0x1D3C) + SS_W(0x1EEC)) ^ SS_W(0x1F0));
    if (ss_flaw == 4) {
        c = ((SS_W(0x17C) + SS_W(0x1BC)) ^ SS_W(0x170)) + ((SS_W(0x1FC) + SS_W(0x37C)) ^ SS_W(0x1B0)) + ((SS_W(0x1D3C) + SS_W(0x1EEC)) ^ SS_W(0x1EE0));
    }
    out[0] = a;
    out[1] = ss_flaw == 5 ? b ^ 1u : b;
    out[2] = c;
    out[3] = ~a + (b ^ 0xAAAAAAAAu) + (c ^ (ss_flaw == 6 ? 0x5555555u : 0x55555555u));
}

/* func_80065384: the six seeds (two rand calls each, high half first), the six blocks, the combined words */
__attribute__((unused)) static void ss_pack(void) {
    static const u32 seed_off[6] = {0x170, 0x1B0, 0x1F0, 0x370, 0x1D30, 0x1EE0};
    u32 i, r[3], comb[4];

    for (i = 0; i < 6; i++) {
        SS_W(seed_off[i]) = ss_two_rand();
    }
    for (i = 0; i < 6; i++) {
        SsBlock b = ss_blocks[i];

        if (i == 4 && ss_flaw == 3) {
            b.end = 0x74B;
        }
        ss_results(&b, r);
        SS_W(4 * b.end + 4) = r[0];
        SS_W(4 * b.end + 8) = r[1];
        SS_W(4 * b.end + 12) = r[2];
    }
    ss_combined(comb);
    SS_W(0x1EF4) = comb[0];
    SS_W(0x1EF8) = comb[1];
    SS_W(0x1EFC) = comb[2];
    SS_W(0x1EF0) = comb[3];
}

/* func_80065E08: the checks in the asm's order; 3 at the first mismatch, else 0 */
__attribute__((unused)) static s32 ss_verify(void) {
    u32 i, r[3], comb[4];

    for (i = 0; i < (ss_flaw == 11 ? 5u : 6u); i++) {
        const SsBlock *b = &ss_blocks[i];

        ss_results(b, r);
        if (SS_W(4 * b->end + 4) != r[0] || SS_W(4 * b->end + 8) != r[1] || SS_W(4 * b->end + 12) != r[2]) {
            return 3;
        }
    }
    ss_combined(comb);
    if (SS_W(0x1EF4) != comb[0] || (ss_flaw != 12 && SS_W(0x1EF8) != comb[1]) || SS_W(0x1EFC) != comb[2]) {
        return 3;
    }
    if (ss_flaw != 10 && SS_W(0x1EF0) != comb[3]) {
        return 3;
    }
    return 0;
}

#endif
