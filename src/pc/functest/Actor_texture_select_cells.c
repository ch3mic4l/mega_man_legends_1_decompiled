/* Equivalence test of `Actor_texture_select_cells` (MATCHING since m7-swfix24) (src/main/game_8002D004.c): offsets the two shift blocks by arg1 and arg2, each value x split into
 * x / 6 (rows) and x % 6 (columns). Title rung of `build/pc/fncov/default.json`. It calls `Actor_texture_apply_uv_offset` (MATCHING C, tested by its own file).
 * The expectation comes from the original asm, read instruction by instruction (Actor_texture_select_cells.s of the matching build's split):
 *
 *   - a0 is overwritten with the address of the first block (0x800F7820) at once: the first argument is never used; a1 is the first value, a2 is saved in s1;
 *   - x / 6 is the high word of x times 0xAAAAAAAB (an unsigned multiply), shifted right by 2; x % 6 is x minus six times that quotient;
 *   - the offset passed on is ((x / 6) * 51) << 8 (the quotient times 17 times 3, as shift-and-add, then shifted) OR'ed with (x % 6) * 42 (also shift-and-add); the
 *     two parts cannot overlap (the remainder part is at most 210, below bit 8); the products wrap at 32 bits;
 *   - the first value goes with the block at 0x800F7820, the second with the block at 0x800F7830, in that order, through `Actor_texture_apply_uv_offset`, whose
 *     second argument is the offset (the call is a `jal`; the arguments are in a0, a1; a2 and a3 are dead for it).
 *
 * Two independent expectations per call: (1) by construction: the offset of a value x computed with a 64-bit division (the quotient and remainder by
 * repeated subtraction below 600), every destination word of the two blocks' arrays equal to its source word plus that offset, every other byte unchanged;
 * (2) `asm_model()`: the multiply-high sequence and then the model of `Actor_texture_apply_uv_offset` on a shadow image. Neither calls the C. The blocks are small (one record of
 * each kind in each block) so the offset can be read back as destination minus source for 14 words per block. Synthetic data in `ps1ram`: the blocks at
 * their fixed addresses (the data symbols' offsets), four arrays of random words. */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"

#define SIGN_BIT (1u << 31)

#include <stdio.h>
#include <string.h>

void Actor_texture_select_cells(s32 unused_actor_addr, u32 cell_a, u32 cell_b);

#define BLOCK_A_OFF 0x000F7820u /* 0x800F7820 */
#define BLOCK_B_OFF 0x000F7830u /* 0x800F7830 */
#define BLOCKS_LO 0x000F7800u
#define BLOCKS_LEN 0x60u
#define ARR_LEN 0x200u /* a record of each kind: 2 * (0x44 + 0x54) = 0x130 bytes with the sources, plus margin */

static const u32 ARR[4] = {0x00100000u, 0x00101000u, 0x00102000u, 0x00103000u}; /* block A's array A and B, block B's array A and B */

static u8 shadow[PS1_RAM_SIZE];
static u8 want[PS1_RAM_SIZE];

static u32 rng_state = 0x2D004u;
static u32 rng(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}

static u32 rd32(const u8 *img, u32 off) {
    u32 v;
    memcpy(&v, img + off, 4);
    return v;
}
static void wr32(u8 *img, u32 off, u32 v) {
    memcpy(img + off, &v, 4);
}
static u32 strip(u32 a) {
    return a & PS1_RAM_MASK;
}

/* the model of Actor_texture_apply_uv_offset (read from its asm, see that test) */
static void model_d0d0(u8 *img, u32 blk, u32 a1) {
    u32 a2 = rd32(img, blk), t5 = rd32(img, blk + 4);
    u32 t2 = a2 & 0xFFu, t3 = (a2 >> 8) & 0xFFu;
    u32 t4 = t5 + t2 * 0x44u + t3 * 0x54u, t0, t1, j, k;
    static const u32 WA[3] = {3, 5, 7}, WB[4] = {3, 5, 7, 9};

    for (t0 = 0, t1 = 0; t0 < t2; t0++, t1 += 0x11)
        for (j = 0; j < 2; j++)
            for (k = 0; k < 3; k++) {
                u32 idx = t1 + 8u * j + WA[k];
                wr32(img, strip(t5 + idx * 4u), rd32(img, strip(t4 + idx * 4u)) + a1);
            }
    t4 = rd32(img, blk + 8);
    {
        u32 src = t4 + t2 * 0x44u + t3 * 0x54u;
        for (t0 = 0, t1 = 0; t0 < t3; t0++, t1 += 0x15)
            for (j = 0; j < 2; j++)
                for (k = 0; k < 4; k++) {
                    u32 idx = t1 + 10u * j + WB[k];
                    wr32(img, strip(t4 + idx * 4u), rd32(img, strip(src + idx * 4u)) + a1);
                }
    }
}

/* the multiply-high division and the offset formed from it */
static u32 asm_offset(u32 x) {
    u32 hi = (u32)(((unsigned long long)x * 0xAAAAAAABull) >> 32);
    u32 q = hi >> 2;
    u32 v0 = (q << 1) + q;           /* q * 3 */
    u32 rem = x - (v0 << 1);         /* x - 6 q */
    u32 v1 = v0 + (v0 << 4);         /* q * 51 */
    u32 a1 = (((rem << 2) + rem) << 2) + rem; /* rem * 21 */
    a1 <<= 1;                        /* rem * 42 */
    return (v1 << 8) | a1;
}

static void asm_model(u8 *img, u32 a1, u32 a2) {
    model_d0d0(img, BLOCK_A_OFF, asm_offset(a1));
    model_d0d0(img, BLOCK_B_OFF, asm_offset(a2));
}

/* by construction: quotient and remainder of a plain division, written without the multiply-high trick */
static u32 construct_offset(u32 x) {
    unsigned long long q, r;
    if (x < 600u) {
        q = 0;
        r = x;
        while (r >= 6) {
            r -= 6;
            q++;
        }
    } else {
        q = (unsigned long long)x / 6u;
        r = (unsigned long long)x - q * 6u;
    }
    return (u32)((q * 0x3300ull) & 0xFFFFFFFFull) | (u32)(r * 0x2Aull);
}

static void construct(u8 *img, u32 off_a, u32 off_b) {
    static const u32 WA[3] = {0xC, 0x14, 0x1C}, WB[4] = {0xC, 0x14, 0x1C, 0x24};
    u32 blk, g, w;

    for (blk = 0; blk < 2; blk++) {
        u32 off = blk ? off_b : off_a;
        u32 pa = ARR[2 * blk], pb = ARR[2 * blk + 1];
        u32 sa = pa + 0x44u + 0x54u, sb = pb + 0x44u + 0x54u; /* one record of each: the sources 0x98 bytes on */
        for (g = 0; g < 2; g++)
            for (w = 0; w < 3; w++)
                wr32(img, pa + g * 0x20u + WA[w], rd32(img, sa + g * 0x20u + WA[w]) + off);
        for (g = 0; g < 2; g++)
            for (w = 0; w < 4; w++)
                wr32(img, pb + g * 0x28u + WB[w], rd32(img, sb + g * 0x28u + WB[w]) + off);
    }
}

static void run_case(s32 a0, u32 x1, u32 x2, u32 tag, u32 expect_a, u32 expect_b, int pinned) {
    u32 i, k, bad = 0;
    int ok = 1;

    for (i = 0; i < BLOCKS_LEN; i++)
        ps1ram[BLOCKS_LO + i] = (u8)(0xC0 | (i & 0xF));
    for (k = 0; k < 4; k++)
        for (i = 0; i < ARR_LEN; i++)
            ps1ram[ARR[k] + i] = (u8)(rng() | 1u);
    for (k = 0; k < 2; k++) {
        u32 blk = k ? BLOCK_B_OFF : BLOCK_A_OFF;
        wr32(ps1ram, blk + 0, 1u | (1u << 8)); /* one record of each kind */
        wr32(ps1ram, blk + 4, PS1_KSEG0_BASE + ARR[2 * k]);
        wr32(ps1ram, blk + 8, PS1_KSEG0_BASE + ARR[2 * k + 1]);
    }
    memcpy(shadow + BLOCKS_LO, ps1ram + BLOCKS_LO, BLOCKS_LEN);
    memcpy(want + BLOCKS_LO, ps1ram + BLOCKS_LO, BLOCKS_LEN);
    for (k = 0; k < 4; k++) {
        memcpy(shadow + ARR[k], ps1ram + ARR[k], ARR_LEN);
        memcpy(want + ARR[k], ps1ram + ARR[k], ARR_LEN);
    }
    asm_model(shadow, x1, x2);
    construct(want, construct_offset(x1), construct_offset(x2));
    FT_CHECK(construct_offset(x1) == asm_offset(x1) && construct_offset(x2) == asm_offset(x2));
    if (pinned)
        FT_CHECK(construct_offset(x1) == expect_a && construct_offset(x2) == expect_b);
    for (k = 0; k < 4; k++)
        FT_CHECK(memcmp(shadow + ARR[k], want + ARR[k], ARR_LEN) == 0);

    Actor_texture_select_cells(a0, x1, x2);

    for (k = 0; k < 4; k++)
        if (memcmp(ps1ram + ARR[k], want + ARR[k], ARR_LEN) != 0) {
            ok = 0;
            for (i = 0; i < ARR_LEN; i++)
                if (ps1ram[ARR[k] + i] != want[ARR[k] + i]) {
                    bad = i;
                    break;
                }
            fprintf(stderr, "Actor_texture_select_cells: case %u (x1 %u x2 %u): array %u +0x%X: got 0x%02X want 0x%02X\n", tag, x1, x2, k, bad, ps1ram[ARR[k] + bad],
                    want[ARR[k] + bad]);
            break;
        }
    if (ok && memcmp(ps1ram + BLOCKS_LO, want + BLOCKS_LO, BLOCKS_LEN) != 0) {
        ok = 0;
        fprintf(stderr, "Actor_texture_select_cells: case %u: a block word changed\n", tag);
    }
    FT_CHECK(ok);
}

void functest_Actor_texture_select_cells(void) {
    static const u32 EDGE[] = {0u, 1u, 2u, 5u, 6u, 7u, 11u, 12u, 13u, 35u, 36u, 0xFFu, 0x100u, 0x3FFu, 0x7FFFu, 0xFFFFu, 0x10000u, 0x7FFFFFFFu, SIGN_BIT,
                               0xAAAAAAA9u, 0xAAAAAAAAu, 0xAAAAAAABu, 0xFFFFFFFAu, 0xFFFFFFFBu, 0xFFFFFFFCu, 0xFFFFFFFDu, 0xFFFFFFFEu, 0xFFFFFFFFu};
    enum { NEDGE = sizeof(EDGE) / sizeof(EDGE[0]) };
    u32 tag = 1, i, j;

    /* hand-derived offsets (x / 6) * 0x3300 | (x % 6) * 0x2A: 0 -> 0, 1 -> 0x2A, 5 -> 0xD2, 6 -> 0x3300, 7 -> 0x332A, 11 -> 0x33D2, 12 -> 0x6600, 35 -> 0xFFD2 */
    run_case(0, 0, 1, tag++, 0x0u, 0x2Au, 1);
    run_case(0, 5, 6, tag++, 0xD2u, 0x3300u, 1);
    run_case(0, 7, 11, tag++, 0x332Au, 0x33D2u, 1);
    run_case(0, 12, 35, tag++, 0x6600u, 5u * 0x3300u + 5u * 0x2Au, 1);
    run_case(0, 36, 0xFFFFFFFFu, tag++, 6u * 0x3300u, 0u, 0); /* the last is left to the two computations */

    /* every pair of edge values, the first argument varying */
    for (i = 0; i < NEDGE; i++)
        for (j = 0; j < NEDGE; j++)
            run_case((s32)(rng() ^ (i * 977u + j)), EDGE[i], EDGE[j], tag++, 0, 0, 0);

    /* every x below 700 against the other block's value: the remainder cycles 0..5 */
    for (i = 0; i < 700; i++)
        run_case(0, i, 699u - i, tag++, 0, 0, 0);

    /* random 32-bit values */
    for (i = 0; i < 600; i++)
        run_case((s32)rng(), rng(), rng(), tag++, 0, 0, 0);
}
