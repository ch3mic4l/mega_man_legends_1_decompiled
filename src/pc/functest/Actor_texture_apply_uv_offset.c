/* Equivalence test of `Actor_texture_apply_uv_offset` (MATCHING since m7-swfix25) (src/main/game_8002D004.c): adds an offset to the position words of two arrays of records, copying them from
 * the pristine copies stored behind each array. Title rung of `build/pc/fncov/default.json` (a leaf: no call).
 * The expectation comes from the original asm, read instruction by instruction (Actor_texture_apply_uv_offset.s of the matching build's split):
 *
 *   - the block has three words: the header (low byte n1, the next byte n2, the upper 16 bits ignored), the address of array A, the address of array B.
 *     The header and A's address are loaded first; B's address is loaded again only AFTER the first loop;
 *   - the source of each array is its own address plus n1 * 0x44 + n2 * 0x54 (the multiplications are shift-and-add; the sums wrap at 32 bits);
 *   - loop A, skipped when n1 is 0: for record r < n1 (the base advances 0x11 words) and each of its two groups (8 words apart): the words 3, 5 and 7 of the
 *     group are loaded from the source (load, add the offset, store, three times in order) and stored at the same index of the array;
 *   - loop B, skipped when n2 is 0: for record r < n2 (0x15 words each) and its two groups (0xA words apart): the words 3, 5, 7 and 9 of the group;
 *   - the offset (the second argument) is added as a 32-bit wrapping sum; nothing else is written.
 *
 * Two independent expectations per call: (1) by construction, with byte offsets (a destination word is its source word plus the offset; A's words at
 * 0xC / 0x14 / 0x1C + 0x20 g in a record of 0x44 bytes, B's at 0xC / 0x14 / 0x1C / 0x24 + 0x28 g in 0x54 bytes), every other byte of the windows keeps its sentinel;
 * (2) `asm_model()`, the asm's word indices and its re-read of B's address, on a shadow image. Neither calls the C. Synthetic data in `ps1ram`; both arrays
 * and their sources are random words.
 *
 * Reading B's address late matters only when loop A overwrites the block's third word, which needs the block to lie inside array A. The C reads it after
 * loop A, as the asm does (fixed by task aliasorder; before, the C read it once, before loop A, and this case was a probe run only with
 * PC_FUNCTEST_PROBE_ALIAS=1, now removed): `alias_block()` runs in every default run. The only caller (a script over the asm tree: two jal, both in
 * Actor_texture_select_cells) passes the two fixed blocks at 0x800F7820 / 0x800F7830. */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"

#define SIGN_BIT (1u << 31)

#include <stdio.h>
#include <string.h>

void Actor_texture_apply_uv_offset(u8 *block, u32 offset);

#define PA 0x00100000u
#define PB 0x00140000u
#define BLK 0x00180000u
#define EXTENT_MAX 0x14000u /* 2 * (255 * 0x44 + 255 * 0x54) rounded up: fits PA..PB */
#define MARGIN 0x40u

static u8 shadow[PS1_RAM_SIZE];
static u8 want[PS1_RAM_SIZE];

static u32 rng_state = 0x2D0D0u;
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

/* the asm over a RAM image */
static void asm_model(u8 *img, u32 blk, u32 a1) {
    u32 a2 = rd32(img, blk + 0);
    u32 t5 = rd32(img, blk + 4);
    u32 t2 = a2 & 0xFFu;
    u32 t3 = (a2 >> 8) & 0xFFu;
    u32 t4 = t5 + t2 * 0x44u + t3 * 0x54u;
    u32 t0, t1, j, k;

    if (t2 != 0) {
        for (t0 = 0, t1 = 0; t0 < t2; t0++, t1 += 0x11)
            for (j = 0; j < 2; j++) {
                u32 a3 = t1 + 8u * j;
                static const u32 W[3] = {3, 5, 7};
                for (k = 0; k < 3; k++) {
                    u32 v = rd32(img, strip(t4 + (a3 + W[k]) * 4u)) + a1;
                    wr32(img, strip(t5 + (a3 + W[k]) * 4u), v);
                }
            }
    }
    t4 = rd32(img, blk + 8); /* B's address, read now */
    {
        u32 src = t4 + t2 * 0x44u + t3 * 0x54u;
        if (t3 != 0) {
            for (t0 = 0, t1 = 0; t0 < t3; t0++, t1 += 0x15)
                for (j = 0; j < 2; j++) {
                    u32 a3 = t1 + 10u * j;
                    static const u32 W[4] = {3, 5, 7, 9};
                    for (k = 0; k < 4; k++) {
                        u32 v = rd32(img, strip(src + (a3 + W[k]) * 4u)) + a1;
                        wr32(img, strip(t4 + (a3 + W[k]) * 4u), v);
                    }
                }
        }
    }
}

/* by construction: byte offsets; `pa`, `pb` are the arrays' (stripped) addresses as the block holds them */
static void construct(u8 *img, u32 hdr, u32 pa, u32 pb, u32 off) {
    u32 n1 = hdr & 0xFFu, n2 = (hdr >> 8) & 0xFFu, r, g, w;
    u32 sa = pa + n1 * 0x44u + n2 * 0x54u;
    u32 sb = pb + n1 * 0x44u + n2 * 0x54u;
    static const u32 WA[3] = {0xC, 0x14, 0x1C};
    static const u32 WB[4] = {0xC, 0x14, 0x1C, 0x24};

    for (r = 0; r < n1; r++)
        for (g = 0; g < 2; g++)
            for (w = 0; w < 3; w++) {
                u32 at = r * 0x44u + g * 0x20u + WA[w];
                wr32(img, strip(pa + at), rd32(img, strip(sa + at)) + off);
            }
    for (r = 0; r < n2; r++)
        for (g = 0; g < 2; g++)
            for (w = 0; w < 4; w++) {
                u32 at = r * 0x54u + g * 0x28u + WB[w];
                wr32(img, strip(pb + at), rd32(img, strip(sb + at)) + off);
            }
}

typedef struct {
    u32 hdr, pa, pb; /* the block's three words */
    u32 off;
} Case;

/* the three areas copied for a case: the block and the two arrays with their sources */
static u32 extent_of(const Case *c) {
    u32 n1 = c->hdr & 0xFFu, n2 = (c->hdr >> 8) & 0xFFu;
    return 2u * (n1 * 0x44u + n2 * 0x54u) + MARGIN;
}

static void run_case(const Case *c, u32 tag, int by_construction) {
    u32 ext = extent_of(c), i, bad = 0;
    u32 pa = strip(c->pa), pb = strip(c->pb);
    int ok = 1;

    for (i = 0; i < ext; i++) {
        ps1ram[pa + i] = (u8)(rng() | 1u);
        ps1ram[pb + i] = (u8)(rng() | 1u);
    }
    for (i = 0; i < 0x10; i++)
        ps1ram[BLK + i] = (u8)(0xA0 | i);
    wr32(ps1ram, BLK + 0, c->hdr);
    wr32(ps1ram, BLK + 4, c->pa);
    wr32(ps1ram, BLK + 8, c->pb);

    memcpy(shadow + pa, ps1ram + pa, ext);
    memcpy(shadow + pb, ps1ram + pb, ext);
    memcpy(shadow + BLK, ps1ram + BLK, 0x10);
    asm_model(shadow, BLK, c->off);
    if (by_construction) {
        memcpy(want + pa, ps1ram + pa, ext);
        memcpy(want + pb, ps1ram + pb, ext);
        memcpy(want + BLK, ps1ram + BLK, 0x10);
        construct(want, c->hdr, pa, pb, c->off);
        FT_CHECK(memcmp(shadow + pa, want + pa, ext) == 0 && memcmp(shadow + pb, want + pb, ext) == 0);
    } else {
        memcpy(want + pa, shadow + pa, ext);
        memcpy(want + pb, shadow + pb, ext);
        memcpy(want + BLK, shadow + BLK, 0x10);
    }

    Actor_texture_apply_uv_offset(ps1ram + BLK, c->off);

    if (memcmp(ps1ram + pa, want + pa, ext) != 0) {
        ok = 0;
        for (i = 0; i < ext; i++)
            if (ps1ram[pa + i] != want[pa + i]) {
                bad = i;
                break;
            }
        fprintf(stderr, "Actor_texture_apply_uv_offset: case %u: array A +0x%X: got 0x%02X want 0x%02X (hdr 0x%X off 0x%X)\n", tag, bad, ps1ram[pa + bad], want[pa + bad], c->hdr, c->off);
    } else if (memcmp(ps1ram + pb, want + pb, ext) != 0 && pb != pa) {
        ok = 0;
        for (i = 0; i < ext; i++)
            if (ps1ram[pb + i] != want[pb + i]) {
                bad = i;
                break;
            }
        fprintf(stderr, "Actor_texture_apply_uv_offset: case %u: array B +0x%X: got 0x%02X want 0x%02X (hdr 0x%X off 0x%X)\n", tag, bad, ps1ram[pb + bad], want[pb + bad], c->hdr, c->off);
    } else if (memcmp(ps1ram + BLK, want + BLK, 0x10) != 0) {
        ok = 0;
        fprintf(stderr, "Actor_texture_apply_uv_offset: case %u: the block changed\n", tag);
    }
    FT_CHECK(ok);
}

/* the block lies inside array A: loop A's store at the group's word 3 is the block's third word, so B's address is the one that store wrote */
static void alias_block(void) {
    u8 *img = ps1ram;
    u32 base = 0x00100000u; /* array A; the block is A + 4: words {A[1], A[2], A[3]} */
    u32 n1 = 1, n2 = 1, ext = 2u * (n1 * 0x44u + n2 * 0x54u) + MARGIN;
    u32 pb_old = 0x00140000u, pb_new = 0x00150000u, off = 0x1000u, i, bad = 0;
    u32 sa = base + n1 * 0x44u + n2 * 0x54u;
    int ok;

    for (i = 0; i < ext; i++) {
        img[base + i] = (u8)(rng() | 1u);
        img[pb_old + i] = (u8)(rng() | 1u);
        img[pb_new + i] = (u8)(rng() | 1u);
    }
    wr32(img, base + 4, n1 | (n2 << 8));       /* block word 0 */
    wr32(img, base + 8, PS1_KSEG0_BASE + base); /* block word 1: array A is at `base` */
    wr32(img, base + 12, PS1_KSEG0_BASE + pb_old); /* block word 2, which loop A is about to overwrite */
    wr32(img, sa + 12, PS1_KSEG0_BASE + pb_new - off); /* A's source of word 3: the new word 2 will be pb_new */
    memcpy(shadow + base, img + base, ext);
    memcpy(shadow + pb_old, img + pb_old, ext);
    memcpy(shadow + pb_new, img + pb_new, ext);
    asm_model(shadow, base + 4, off);
    /* by construction: loop A first (word 3 of record 0 becomes sa[3] + off, the block's third word), then B's array is the address now in that word */
    FT_CHECK(rd32(shadow, base + 12) == PS1_KSEG0_BASE + pb_new); /* the premise: loop A wrote B's address */
    Actor_texture_apply_uv_offset(img + base + 4, off);
    ok = memcmp(img + base, shadow + base, ext) == 0 && memcmp(img + pb_old, shadow + pb_old, ext) == 0 && memcmp(img + pb_new, shadow + pb_new, ext) == 0;
    if (!ok) {
        for (i = 0; i < ext; i++)
            if (img[pb_new + i] != shadow[pb_new + i]) {
                bad = i;
                break;
            }
        fprintf(stderr, "Actor_texture_apply_uv_offset: block inside array A: array B (the address loop A wrote) +0x%X: got 0x%02X want 0x%02X\n", bad, img[pb_new + bad], shadow[pb_new + bad]);
    }
    FT_CHECK(ok);
}

void functest_Actor_texture_apply_uv_offset(void) {
    static const u32 N[] = {0, 1, 2, 3, 5, 8, 16};
    static const u32 OFFS[] = {0u, 1u, 0xFFFFFFFFu, SIGN_BIT, 0x7FFFFFFFu, 0x3300u, 0x2Au, 0xFFFF0000u, 0x0000FFFFu};
    enum { NN = sizeof(N) / sizeof(N[0]), NO = sizeof(OFFS) / sizeof(OFFS[0]) };
    Case c;
    u32 tag = 1, i, j, k;

    /* every (n1, n2) of the small set with every offset edge; arrays at their KSEG0 addresses */
    for (i = 0; i < NN; i++)
        for (j = 0; j < NN; j++)
            for (k = 0; k < NO; k++) {
                c.hdr = N[i] | (N[j] << 8) | ((k & 1u) ? 0xABCD0000u : 0u); /* the upper 16 bits of the header are ignored */
                c.pa = PS1_KSEG0_BASE + PA;
                c.pb = PS1_KSEG0_BASE + PB;
                c.off = OFFS[k];
                run_case(&c, tag++, 1);
            }

    /* the arrays through KSEG1, and array B at an odd multiple of 4 */
    for (i = 0; i < 6; i++) {
        c.hdr = (i + 1) | ((6 - i) << 8);
        c.pa = ((i & 1u) ? PS1_KSEG1_BASE : PS1_KSEG0_BASE) + PA + 4u * i;
        c.pb = ((i & 2u) ? PS1_KSEG1_BASE : PS1_KSEG0_BASE) + PB + 4u * (7 - i);
        c.off = rng();
        run_case(&c, tag++, 1);
    }

    /* header bytes at their edges: 0xFF records of one kind with 0 or 1 of the other (the 8-bit counts do not wrap into each other) */
    {
        static const u32 H[] = {0x000000FFu, 0x0000FF00u, 0x000001FFu, 0x0000FF01u, 0x0000FFFFu, 0xFFFF0000u, 0xFFFF00FFu};
        for (i = 0; i < sizeof(H) / sizeof(H[0]); i++) {
            c.hdr = H[i];
            c.pa = PS1_KSEG0_BASE + PA;
            c.pb = PS1_KSEG0_BASE + PB;
            c.off = 0x01020304u * (i + 1);
            run_case(&c, tag++, 1);
        }
    }

    /* the two arrays are the same array: B's stores land on A's results and on A's sources; model only */
    for (i = 0; i < 12; i++) {
        c.hdr = (1 + i % 4) | ((1 + i / 4) << 8);
        c.pa = PS1_KSEG0_BASE + PA + (i % 3) * 0x24u;
        c.pb = c.pa + ((i % 5 == 0) ? 0 : 4u * (i % 7));
        c.off = rng();
        run_case(&c, tag++, 0);
    }

    /* random counts below 32 and random offsets */
    for (i = 0; i < 400; i++) {
        c.hdr = (rng() % 32) | ((rng() % 32) << 8) | (rng() & 0xFFFF0000u);
        c.pa = PS1_KSEG0_BASE + PA + 4u * (rng() % 16);
        c.pb = PS1_KSEG0_BASE + PB + 4u * (rng() % 16);
        c.off = rng();
        run_case(&c, tag++, 1);
    }

    /* the block inside array A: B's address is the word loop A wrote (the asm reads it after the loop) */
    alias_block();
}
