/* DATA-OK: test fixture, not game data (formula and seeded bytes, offsets only). */
/* Equivalence test of the FUNCTIONAL `func_80065384` (src/main/game_80064060.c): the checksums of the save image. The image is the 0x1F00 bytes of Cd_sector_ring
 * (func_80065064 packs it); this function puts a random word at each of six seed positions of the ring (offsets 0x170, 0x1B0, 0x1F0, 0x370, 0x1D30, 0x1EE0: two
 * BIOS `rand` calls each, the first the high half, `rand() << 16 | rand()`, in that order), folds six ranges of the ring's words into three sums each and
 * stores the three results after each seed word, then combines the results into the four words at 0x1EF0..0x1EFC. Read from the asm
 * (func_80065384.s of the matching build's split), instruction by instruction:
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
 * Two independent expectations: (1) `asm_model`: the asm's blocks unrolled in the asm's order on ps1ram, rand taken the way the asm takes it; (2) by construction on
 * zero payloads: the sums in closed form (arithmetic series over the odd and the even indices), no loop over words. The comparison runs the model on the world, restores
 * it, runs the C and compares ALL of ps1ram and the next rand value (twelve rand calls exactly). Worlds: random, all-zero, all-ones, and sparse payloads with seeded rand
 * state; a flawed-model sweep (each defect must show). Not covered: the contents of ps1ram outside the ring (the whole RAM is compared; it holds only a pattern). */
#include "functest.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "common.h"
#include "memmap.h"
#include "runtime.h"
#include "savesum.h"

void func_80065384(void);

#define RING SS_RING
#define RW(o) SS_W(o)

enum { FLAW_MAX = 9 };
static u32 rs;
static u32 rnd(void) {
    rs ^= rs << 13;
    rs ^= rs >> 17;
    rs ^= rs << 5;
    return rs;
}

static u8 pre[PS1_RAM_SIZE], after_m[PS1_RAM_SIZE];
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
    func_80065384();
    for (k = 0; k < 0x7C0; k++) {
        if (w[k] != RW(4 * k) && (k == 0x5C || k == 0x6C || k == 0x7C || k == 0xDC || k == 0x74C || k == 0x7B8 || (k >= 0x5D && k < 0x60) ||
                                  (k >= 0x6D && k < 0x70) || (k >= 0x7D && k < 0x80) || (k >= 0xDD && k < 0xE0) || (k >= 0x74D && k < 0x750) ||
                                  (k >= 0x7B9 && k < 0x7C0))) {
            fprintf(stderr, "func_80065384: closed form differs at word 0x%X\n", k);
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
    func_80065384();
    rc = (u32)psyq_rand();
    ncase++;
    if (memcmp(ps1ram, after_m, PS1_RAM_SIZE) != 0 || rc != rm) {
        bad = 1;
    }
    if (ss_flaw == 0) {
        if (bad) {
            fprintf(stderr, "func_80065384: kind %u seed %u differs\n", kind, seed);
        }
        FT_CHECK(!bad);
    }
    return bad;
}

void functest_func_80065384(void) {
    u32 i;
    int bad;

    ss_flaw = 0;
    ncase = 0;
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
            fprintf(stderr, "func_80065384: flaw %u not detected\n", i);
        }
        FT_CHECK(bad > 0);
    }
    ss_flaw = 0;
}
