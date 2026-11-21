/* DATA-OK: test fixture, not game data (formula and seeded bytes, offsets only). */
/* Equivalence test of `Save_image_seal` (MATCHING) (src/main/game_80064060.c): the checksums of the save image. The image is the 0x1F00 bytes of Cd_sector_ring
 * (Save_image_build packs it); this function puts a random word at each of six seed positions of the ring (offsets 0x170, 0x1B0, 0x1F0, 0x370, 0x1D30, 0x1EE0: two
 * BIOS `rand` calls each, the first the high half, `rand() << 16 | rand()`, in that order), folds six ranges of the ring's words into three sums each and
 * stores the three results after each seed word, then combines the results into the four words at 0x1EF0..0x1EFC. Read from the asm
 * (Save_image_seal.s of the matching build's split), instruction by instruction:
 *   - a block [first, end) (word indices) with the seed S = the word at 4 * end: s10 += rotate-left-16(w), and by the parity of the word index i: odd
 *     s14 += w ^ (S + i), even s18 += w ^ (S + i); the three sums start at 0; the stores: word 4*end+4 = (S ^ m0) + s10 (m0 = 0 or 0xFFFFFFFF, ~S being the
 *     second), 4*end+8 = (S ^ m1) + s14, 4*end+0xC = (S ^ m2) + s18;
 *   - blocks: [0, 0x5C) m0 = 0 (S + s10), m1 = 0xE1E1E1E1, m2 = 0x57575757; [0x60, 0x6C) m0 = ~, 0x33333333, 0xCCCCCCCC; [0x70, 0x7C) m0 = 0x69696969, 0x2B2B2B2B,
 *     0xB8B8B8B8; [0x80, 0xDC) m0 = 0, 0x1E1E1E1E, 0x75757575; [0xE0, 0x74C) m0 = ~, 0x33333333, 0xCCCCCCCC; [0x750, 0x7B8) m0 = 0x96969696, 0xB2B2B2B2, 0x8B8B8B8B;
 *     the words of a block include the earlier blocks' results where they lie in its range (the ranges are laid so that they do not: the gaps 0x5C..0x5F,
 *     0x6C..0x6F, 0x7C..0x7F, 0xDC..0xDF, 0x74C..0x74F hold seed and results);
 *   - 0x1EF4 = ((w174 + w1B4) ^ w170) + ((w1F4 + w374) ^ w1F0) + ((w1D34 + w1EE4) ^ w1D30); 0x1EF8 = ((w178 + w1B8) ^ w1B0) + ((w1F8 + w378) ^ w370) +
 *     ((w1D38 + w1EE8) ^ w1EE0); 0x1EFC = ((w17C + w1BC) ^ w170) + ((w1FC + w37C) ^ w1B0) + ((w1D3C + w1EEC) ^ w1F0); 0x1EF0 = ~w1EF4 + (w1EF8 ^ 0xAAAAAAAA) +
 *     (w1EFC ^ 0x55555555).
 * Three independent expectations (savesum.h, its head says how each was made):
 *   (1) LITERAL IMAGES: for 18 nonzero payloads (kinds 'F', 'G', 'S': every word distinct with differing halves; only the gap words nonzero; one word nonzero at the
 *       first and last word of each block) the 28 words the pack stores and the next `rand` value, produced by running the original asm (Save_image_seal.s) on a small
 *       R3000 interpreter, not by any C. Both the C and the model must leave the pre-image plus exactly those 28 words in ALL of ps1ram (the 2 MiB), and the rand
 *       generator at the literal state. A rotation by 8 instead of 16, a block one word too long or too short, swapped parity or a masks swap each changes a literal;
 *   (2) the model `ss_pack`: the six blocks written out one by one with literal bounds, in the asm's load/store order, sharing nothing with the production C's
 *       block table and summing routine; rand taken the way the asm takes it;
 *   (3) by construction on zero payloads: the sums in closed form (arithmetic series over the odd and the even indices), no loop over words.
 * The comparison of the 400 seeded worlds runs the model on the world, restores it, runs the C and compares ALL of ps1ram and the next rand value (twelve rand calls
 * exactly). Worlds: random, all-zero, all-ones, and sparse payloads with seeded rand state; flawed-model controls (each defect must show, both against the C on the
 * seeded worlds and against the literal images). Controls of the comparison itself: a stray store outside the image (the last RAM byte 0x1EFFFF and the byte past the
 * image in the ring), a changed one of the 28 words and a changed rand state must each be rejected. Not covered: the contents of ps1ram outside the ring are the
 * pattern 0xA5 (the whole RAM is compared; the function must not touch them). */
#include "functest.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "common.h"
#include "memmap.h"
#include "runtime.h"
#include "savesum.h"

void Save_image_seal(void);

#define RING SS_RING
#define RW(o) SS_W(o)

enum { FLAW_MAX = 9 };
#define STRAY_LAST (PS1_RAM_SIZE - 1u) /* 0x1FFFFF, the last byte of RAM */
static u32 rs;
static u32 rnd(void) {
    rs ^= rs << 13;
    rs ^= rs >> 17;
    rs ^= rs << 5;
    return rs;
}

static u8 pre[PS1_RAM_SIZE], after_m[PS1_RAM_SIZE], want[PS1_RAM_SIZE], work[PS1_RAM_SIZE];
static int ncase;

static void world(u32 kind, u32 seed) {
    u32 i;

    rs = seed * 2654435761u + 99u;
    memset(ps1ram, 0xA5, PS1_RAM_SIZE);
    for (i = 0; i < 0x2000; i++) {
        u8 v;

        switch (kind) {
        case 0: v = (u8)rnd(); break;
        case 1: v = 0; break;
        case 2: v = 0xFF; break;
        default: v = (rnd() % 7u == 0) ? (u8)rnd() : 0; break;
        }
        ps1ram[RING + i] = v;
    }
}

/* closed forms for a zero payload: the odd and the even indices of [a, b) summed as arithmetic series */
static u32 odd_even(u32 a, u32 b, u32 seed, int odd) {
    u32 first = a, n, last, sum;

    if ((first & 1u) != (odd ? 1u : 0u)) {
        first++;
    }
    if (first >= b) {
        return 0;
    }
    n = (b - 1 - first) / 2 + 1;
    last = first + 2 * (n - 1);
    sum = n * seed + (u32)((((uint64_t)first + last) * n) / 2);
    return sum;
}

static void by_construction_zero(u32 seed) {
    static const struct {
        u32 a, b, m0, m1, m2;
    } B[6] = {{0, 0x5C, 0, 0xE1E1E1E1u, 0x57575757u},     {0x60, 0x6C, ~0u, 0x33333333u, 0xCCCCCCCCu}, {0x70, 0x7C, 0x69696969u, 0x2B2B2B2Bu, 0xB8B8B8B8u},
              {0x80, 0xDC, 0, 0x1E1E1E1Eu, 0x75757575u}, {0xE0, 0x74C, ~0u, 0x33333333u, 0xCCCCCCCCu}, {0x750, 0x7B8, 0x96969696u, 0xB2B2B2B2u, 0x8B8B8B8Bu}};
    u32 k, S[6], w[0x7C0 + 4];
    int i;

    /* the seeds the BIOS generator gives */
    psyq_srand(seed);
    for (i = 0; i < 6; i++) {
        u32 hi = (u32)psyq_rand();
        u32 lo = (u32)psyq_rand();

        S[i] = (hi << 16) | lo;
    }
    memset(w, 0, sizeof(w));
    for (i = 0; i < 6; i++) {
        w[B[i].b] = S[i];
        /* zero payload: s10 = 0, s14 = sum over the odd i of (0 ^ (S + i)), s18 over the even i */
        w[B[i].b + 1] = (S[i] ^ B[i].m0) + 0;
        w[B[i].b + 2] = (S[i] ^ B[i].m1) + odd_even(B[i].a, B[i].b, S[i], 1);
        w[B[i].b + 3] = (S[i] ^ B[i].m2) + odd_even(B[i].a, B[i].b, S[i], 0);
    }
    w[0x7BC] = 0; /* 0x1EF0 */
    w[0x7BD] = ((w[0x5D] + w[0x6D]) ^ w[0x5C]) + ((w[0x7D] + w[0xDD]) ^ w[0x7C]) + ((w[0x74D] + w[0x7B9]) ^ w[0x74C]);
    w[0x7BE] = ((w[0x5E] + w[0x6E]) ^ w[0x6C]) + ((w[0x7E] + w[0xDE]) ^ w[0xDC]) + ((w[0x74E] + w[0x7BA]) ^ w[0x7B8]);
    w[0x7BF] = ((w[0x5F] + w[0x6F]) ^ w[0x5C]) + ((w[0x7F] + w[0xDF]) ^ w[0x6C]) + ((w[0x74F] + w[0x7BB]) ^ w[0x7C]);
    w[0x7BC] = ~w[0x7BD] + (w[0x7BE] ^ 0xAAAAAAAAu) + (w[0x7BF] ^ 0x55555555u);
    world(1, 1);
    psyq_srand(seed);
    Save_image_seal();
    for (k = 0; k < 0x7C0; k++) {
        if (w[k] != RW(4 * k) && (k == 0x5C || k == 0x6C || k == 0x7C || k == 0xDC || k == 0x74C || k == 0x7B8 || (k >= 0x5D && k < 0x60) ||
                                  (k >= 0x6D && k < 0x70) || (k >= 0x7D && k < 0x80) || (k >= 0xDD && k < 0xE0) || (k >= 0x74D && k < 0x750) ||
                                  (k >= 0x7B9 && k < 0x7C0))) {
            fprintf(stderr, "Save_image_seal: closed form differs at word 0x%X\n", k);
            FT_CHECK(0);
        }
    }
}

/* one case: the model on the world, then the C on the same world; 0 equal */
static int one(u32 kind, u32 seed) {
    int bad = 0;
    u32 rm, rc;

    world(kind, seed);
    memcpy(pre, ps1ram, PS1_RAM_SIZE);
    psyq_srand(seed * 7u + 1u);
    ss_pack();
    rm = (u32)psyq_rand();
    memcpy(after_m, ps1ram, PS1_RAM_SIZE);
    memcpy(ps1ram, pre, PS1_RAM_SIZE);
    psyq_srand(seed * 7u + 1u);
    Save_image_seal();
    rc = (u32)psyq_rand();
    ncase++;
    if (memcmp(ps1ram, after_m, PS1_RAM_SIZE) != 0 || rc != rm) {
        bad = 1;
    }
    if (ss_flaw == 0) {
        if (bad) {
            fprintf(stderr, "Save_image_seal: kind %u seed %u differs\n", kind, seed);
        }
        FT_CHECK(!bad);
    }
    return bad;
}

/* the first differing byte of ps1ram against `want` (offset + 1), 0 equal */
static u32 first_diff(const u8 *got, const u8 *exp) {
    u32 i;

    for (i = 0; i < PS1_RAM_SIZE; i++) {
        if (got[i] != exp[i]) {
            return i + 1;
        }
    }
    return 0;
}

static unsigned lit_flawed_fail[FLAW_MAX + 1];

/* one literal row: the pre-image, the C, the model (with the current flaw), both against the literal image and the rand state; with a flaw only the model runs.
 * Returns 1 when the model differs from the literal image (flawed-model controls). */
static int lit_row(const SsLit *l, int run_c) {
    u32 d, rc, rm;
    int model_bad = 0;

    ss_lit_pre(l);
    memcpy(pre, ps1ram, PS1_RAM_SIZE);
    ss_lit_expect(l, want);
    if (run_c) {
        psyq_srand(l->srand_seed);
        Save_image_seal();
        rc = (u32)psyq_rand();
        d = first_diff(ps1ram, want);
        if (d != 0) {
            fprintf(stderr, "Save_image_seal: literal %c/%u: C differs from the literal image at ps1ram offset 0x%X\n", l->kind, (u32)l->param, d - 1);
        }
        FT_CHECK(d == 0);
        FT_CHECK(rc == l->next_rand);
        /* the comparison sees what it must: a stray store outside the image, a stray store past the image in the ring, a changed literal word, a changed rand state */
        memcpy(work, ps1ram, PS1_RAM_SIZE);
        work[STRAY_LAST] ^= 1;
        FT_CHECK(first_diff(work, want) == STRAY_LAST + 1);
        work[STRAY_LAST] ^= 1;
        work[SS_RING + 0x1F00] ^= 1;
        FT_CHECK(first_diff(work, want) == SS_RING + 0x1F00 + 1);
        work[SS_RING + 0x1F00] ^= 1;
        work[SS_RING + 4u * l->w[27].idx] ^= 0x80;
        FT_CHECK(first_diff(work, want) == SS_RING + 4u * l->w[27].idx + 1);
        memcpy(ps1ram, pre, PS1_RAM_SIZE);
    }
    psyq_srand(l->srand_seed);
    ss_pack();
    rm = (u32)psyq_rand();
    if (first_diff(ps1ram, want) != 0 || rm != l->next_rand) {
        model_bad = 1;
    }
    if (ss_flaw == 0) {
        FT_CHECK(!model_bad);
    }
    return model_bad;
}

static void literal_rows(void) {
    u32 i;

    for (i = 0; i < SS_NLIT; i++) {
        lit_row(&ss_lit[i], 1);
    }
}

void functest_Save_image_seal(void) {
    u32 i;
    int bad;

    ss_flaw = 0;
    ncase = 0;
    literal_rows();
    by_construction_zero(1);
    by_construction_zero(0x12345u);
    by_construction_zero(0xFFFFFFFFu);
    for (i = 0; i < 400; i++) {
        one(i % 4u, i);
    }
    FT_CHECK(ncase == 400);
    for (i = 1; i <= FLAW_MAX; i++) {
        ss_flaw = i;
        bad = 0;
        {
            u32 j;

            for (j = 0; j < 16; j++) {
                bad += one(j % 4u, 1000u + j);
            }
        }
        if (bad == 0) {
            fprintf(stderr, "Save_image_seal: flaw %u not detected\n", i);
        }
        FT_CHECK(bad > 0);
        /* and against the literal images (the model alone: the C is not the flawed one) */
        {
            u32 j;

            bad = 0;
            for (j = 0; j < SS_NLIT; j++) {
                bad += lit_row(&ss_lit[j], 0);
            }
            lit_flawed_fail[i] = (unsigned)bad;
            if (bad == 0) {
                fprintf(stderr, "Save_image_seal: flaw %u not detected by the literal images\n", i);
            }
            FT_CHECK(bad > 0);
        }
    }
    ss_flaw = 0;
}
