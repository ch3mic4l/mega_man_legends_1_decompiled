/* Equivalence test of the FUNCTIONAL `Pool_reset_actor_pools` (src/main/game_8002E3D0.c): the actor-pool reset. Boot rung of `build/pc/fncov/default.json`.
 * The expectation comes from the original asm, read instruction by instruction (Pool_reset_actor_pools.s of the matching build's split):
 *
 *   - the player pool (Player_work) is reset only when the argument is nonzero (beqz on the whole word); the other seven pools always are;
 *   - a pool reset is: Memory_range_zero over the words from the pool's first word up to and including the last-word address (given as an offset in the
 *     asm: 0xBE4, 0x10BC, 0x3BFC, 0x168C, 0x217C, 0x11FC, 0x23C, 0x9FC), then a loop of N records (the bound is the sltiu: 2, 0x10, 0x10, 4, 0x20,
 *     0x40, 0x10, 0x20) that stores (kind | index) in the byte at +1 of each record, the record address stepping by the stride (0x5F4, 0x10C,
 *     0x3C0, 0x5A4, 0x10C, 0x48, 0x24, 0x50), the kind being 0x00, 0x10, 0x20, 0x40, 0x60, 0x80, 0xC0, 0xE0 in the order the pools come in;
 *   - between pools, words are zeroed: after the player pool nothing; after the first pool Pool_child_effect_in_use, Pool_child_effect_pending; after the second Pool_class20_in_use,
 *     Pool_class20_pending; after the third Pool_class40_in_use, Pool_class40_pending; after the fourth Pool_class60_in_use, Pool_class60_pending; after the fifth Pool_class80_in_use, Pool_class80_in_use_high,
 *     Pool_class80_pending, Pool_class80_pending_high (the zeroing of the sixth pool's words comes after its Memory_range_zero call in the asm; it does not matter, the words lie
 *     outside every pool); after the sixth Pool_classC0_in_use, Pool_classC0_pending; after the seventh Pool_classE0_in_use, Pool_classE0_pending;
 *   - last, three zeroings that do not depend on the argument: the words D_800BBA90 .. +0x264 inclusive, and the block from the low stage address
 *     0x15BC00 to 0x15BFFC inclusive.
 *
 * Two independent expectations: (1) by construction: a table of (pool, size in words, record count, stride, kind) applied to a copy of the window, the
 * words listed; (2) `asm_model()`, the asm's literal numbers in its own form (last-word offsets, loop bounds, a running record address). Neither calls
 * the C. Data: `ps1ram` windows (0x98000-0xC5400, and 0x15BB00-0x15C100) filled with random bytes, with all-ones and all-zero fills, and the whole of
 * both windows compared after each call, so a store outside the expected ranges (an extra word, a record byte one off) fails. The argument: zero and
 * the nonzero values 1, -1, 0x100, 0x10000, 0x80000000, 0x7FFFFFFF and random ones (a test of the full word, not the low byte). Every pool is disjoint
 * from the others in the original layout; the ranges between pools and the bytes at +0, +2.. of each record are random, so they check "left alone".
 * Reachability: the callers' asm is not audited (see the report). */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdio.h>
#include <string.h>

void Pool_reset_actor_pools(s32 with_players);

#define W1_LO 0x00098000u
#define W1_LEN 0x2D400u
#define W2_LO 0x0015BB00u
#define W2_LEN 0x600u
#define LOW_FIRST 0x0015BC00u /* the stage's low block, first word */
#define LOW_LAST 0x0015BFFCu

typedef struct {
    u32 base;  /* the pool's first byte, as an offset in ps1ram */
    u32 words; /* words zeroed */
    u32 count;
    u32 stride;
    u32 kind;
    int player; /* only with a nonzero argument */
} Pool;

/* (1) by construction */
static const Pool pools[] = {
    {0x000B51B0u, 0xBE8u / 4, 2, 0x5F4, 0x00, 1}, {0x000BFB20u, 0x10C0u / 4, 0x10, 0x10C, 0x10, 0}, {0x0009F108u, 0x3C00u / 4, 0x10, 0x3C0, 0x20, 0},
    {0x000C3580u, 0x1690u / 4, 4, 0x5A4, 0x40, 0},    {0x0009CF88u, 0x2180u / 4, 0x20, 0x10C, 0x60, 0},  {0x000A3B40u, 0x1200u / 4, 0x40, 0x48, 0x80, 0},
    {0x000A2D08u, 0x240u / 4, 0x10, 0x24, 0xC0, 0},   {0x000BF118u, 0xA00u / 4, 0x20, 0x50, 0xE0, 0},
};
/* the words zeroed outside the pools */
static const u32 zwords[] = {
    0x000989F0u, 0x00098A60u, 0x000987E8u, 0x0009880Cu, 0x00098B20u, 0x00098B64u, 0x000987CCu, 0x00098808u,
    0x00098838u, 0x0009883Cu, 0x000988C8u, 0x000988CCu, 0x000987ECu, 0x00098818u, 0x000989CCu, 0x00098A4Cu,
};

static u32 rng_state = 0x2E7A8u;
static u32 rng(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}

static u8 img1[W1_LEN], img2[W2_LEN];
static u8 want1[W1_LEN], want2[W2_LEN];
static u8 am1[W1_LEN], am2[W2_LEN];

static void zero_range(u8 *w1, u8 *w2, u32 first, u32 bytes) {
    if (first >= W1_LO && first + bytes <= W1_LO + W1_LEN)
        memset(w1 + (first - W1_LO), 0, bytes);
    else if (first >= W2_LO && first + bytes <= W2_LO + W2_LEN)
        memset(w2 + (first - W2_LO), 0, bytes);
    else
        FT_CHECK(!"range outside the windows");
}

static void by_construction(u8 *w1, u8 *w2, s32 arg0) {
    u32 i, j;

    for (i = 0; i < sizeof(pools) / sizeof(pools[0]); i++) {
        const Pool *p = &pools[i];

        if (p->player && arg0 == 0)
            continue;
        zero_range(w1, w2, p->base, p->words * 4u);
        for (j = 0; j < p->count; j++)
            w1[p->base + 1u + j * p->stride - W1_LO] = (u8)(p->kind | j);
    }
    for (i = 0; i < sizeof(zwords) / sizeof(zwords[0]); i++)
        zero_range(w1, w2, zwords[i], 4);
    zero_range(w1, w2, 0x000BBA90u, 0x268u);
    zero_range(w1, w2, LOW_FIRST, LOW_LAST + 4u - LOW_FIRST);
}

/* (2) the asm's numbers in its form: first word, last-word offset, record bound, stride, kind; a running address */
static void asm_zero(u8 *w1, u8 *w2, u32 first, u32 last_off) {
    u32 a;

    for (a = first; a <= first + last_off; a += 4)
        zero_range(w1, w2, a, 4);
}
static void asm_pool(u8 *w1, u32 first, u32 last_off, u32 bound, u32 stride, u32 kind, u8 *w2) {
    u32 v1, a0;

    asm_zero(w1, w2, first, last_off);
    for (v1 = 0, a0 = 0; v1 < bound; v1++, a0 += stride)
        w1[first + 1u + a0 - W1_LO] = (u8)(kind | v1);
}
static void asm_model(u8 *w1, u8 *w2, s32 arg0) {
    if (arg0 != 0)
        asm_pool(w1, 0x000B51B0u, 0xBE4, 2, 0x5F4, 0x00, w2);
    zero_range(w1, w2, 0x000989F0u, 4);
    zero_range(w1, w2, 0x00098A60u, 4);
    asm_pool(w1, 0x000BFB20u, 0x10BC, 0x10, 0x10C, 0x10, w2);
    zero_range(w1, w2, 0x000987E8u, 4);
    zero_range(w1, w2, 0x0009880Cu, 4);
    asm_pool(w1, 0x0009F108u, 0x3BFC, 0x10, 0x3C0, 0x20, w2);
    zero_range(w1, w2, 0x00098B20u, 4);
    zero_range(w1, w2, 0x00098B64u, 4);
    asm_pool(w1, 0x000C3580u, 0x168C, 4, 0x5A4, 0x40, w2);
    zero_range(w1, w2, 0x000987CCu, 4);
    zero_range(w1, w2, 0x00098808u, 4);
    asm_pool(w1, 0x0009CF88u, 0x217C, 0x20, 0x10C, 0x60, w2);
    zero_range(w1, w2, 0x00098838u, 4);
    zero_range(w1, w2, 0x0009883Cu, 4);
    zero_range(w1, w2, 0x000988C8u, 4);
    zero_range(w1, w2, 0x000988CCu, 4);
    asm_pool(w1, 0x000A3B40u, 0x11FC, 0x40, 0x48, 0x80, w2);
    zero_range(w1, w2, 0x000987ECu, 4);
    zero_range(w1, w2, 0x00098818u, 4);
    asm_pool(w1, 0x000A2D08u, 0x23C, 0x10, 0x24, 0xC0, w2);
    zero_range(w1, w2, 0x000989CCu, 4);
    zero_range(w1, w2, 0x00098A4Cu, 4);
    asm_pool(w1, 0x000BF118u, 0x9FC, 0x20, 0x50, 0xE0, w2);
    asm_zero(w1, w2, 0x000BBA90u, 0x264);
    asm_zero(w1, w2, 0x0015BC00u, 0x3FC);
}

static int nplayer, nnoplayer;

static void run_case(s32 arg0, int fill) {
    u32 i;

    for (i = 0; i < W1_LEN; i++)
        img1[i] = fill == 0 ? (u8)rng() : fill == 1 ? 0xFF : (u8)((i * 7u) | 1u);
    for (i = 0; i < W2_LEN; i++)
        img2[i] = fill == 0 ? (u8)rng() : fill == 1 ? 0xFF : (u8)((i * 5u) | 1u);
    memcpy(want1, img1, W1_LEN);
    memcpy(want2, img2, W2_LEN);
    memcpy(am1, img1, W1_LEN);
    memcpy(am2, img2, W2_LEN);
    by_construction(want1, want2, arg0);
    asm_model(am1, am2, arg0);
    FT_CHECK(memcmp(want1, am1, W1_LEN) == 0 && memcmp(want2, am2, W2_LEN) == 0);
    memcpy(ps1ram + W1_LO, img1, W1_LEN);
    memcpy(ps1ram + W2_LO, img2, W2_LEN);
    Pool_reset_actor_pools(arg0);
    {
        int ok = memcmp(ps1ram + W1_LO, want1, W1_LEN) == 0 && memcmp(ps1ram + W2_LO, want2, W2_LEN) == 0;

        if (!ok) {
            u32 d = 0;

            while (d < W1_LEN && ps1ram[W1_LO + d] == want1[d])
                d++;
            fprintf(stderr, "Pool_reset_actor_pools(%d, fill %d): memory differs from the expected image (first window-1 difference %s at offset 0x%X)\n", arg0, fill,
                    d < W1_LEN ? "found" : "none", W1_LO + d);
        }
        FT_CHECK(ok);
    }
    if (arg0 != 0)
        nplayer++;
    else
        nnoplayer++;
}

void functest_Pool_reset_actor_pools(void) {
    static const s32 args[] = {0, 1, -1, 0x100, 0x10000, (s32)(1u << 31), 0x7FFFFFFF, 0x1000000, 2, 0xFF};
    u32 i, k;

    nplayer = nnoplayer = 0;
    for (i = 0; i < sizeof(args) / sizeof(args[0]); i++)
        for (k = 0; k < 3; k++)
            run_case(args[i], (int)k);
    for (i = 0; i < 40; i++)
        run_case(i % 4 == 0 ? 0 : (s32)rng(), 0);
    FT_CHECK(nplayer > 20);
    FT_CHECK(nnoplayer > 10);
}
