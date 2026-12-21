/* Equivalence test of `Contact_clear_carry_links` (src/main/collide_moji_hud.c, MATCHING since m7-swfix18): for every slot in use of the four actor pools it calls Contact_clear_carry_link(arg0, slot).
 * Title rung of `build/pc/fncov/default.json`. The callee is C (matching) and is run for real: the slot's flag byte at +0x76, when nonzero, and its word at
 * +0xC0, when equal to arg0, are both cleared; nothing else.
 * The expectation comes from the original asm, read instruction by instruction (Contact_clear_carry_links.s of the matching build's split):
 *
 *   - four passes in this order, each with its own in-use word loaded once, just before that pass's loop (the first pass's word at the function's start): pool 1
 *     is the 2 players' records of Player_work (0x5F4 bytes apart) with the word Pool_player_in_use; pool 2 the 16 records at D_8009F108 (0x3C0 apart) with
 *     Pool_class20_in_use; pool 3 the 4 records at Pool_class40_records (0x5A4 apart) with Pool_class40_in_use; pool 4 the 32 records at Pool_class60_records (0x10C apart) with Pool_class60_in_use;
 *   - in a pass the record index i runs from 0 to the count minus 1; the word is shifted left by i (a variable shift: only the low 5 bits of the count
 *     matter, and i is below 32) and a SIGNED test of the result for negative picks the record: bit 31 - i of the word. Record i is passed to the callee
 *     with arg0 unchanged (a 32-bit value) as its first argument and the record's address as its second; the bits above the pool's count (the word's low
 *     bits for the 2, 4 and 16 record pools) are never looked at;
 *   - nothing is written by the function itself: no word of the in-use set changes.
 *
 * Two independent expectations per case: (1) by construction, a record is touched iff its bit (31 - i) of its pool's word is set, and a touched record
 * is changed iff its byte +0x76 is not 0 and its word +0xC0 equals arg0; (2) `asm_model()`, the asm's shift-and-test loops with the callee's two
 * conditions inline. Neither calls the C. Synthetic data in `ps1ram`: the pools' records are random bytes (with the flag bytes and the +0xC0 words
 * set by the case so that some match, some are off by one bit, some are zero), margins before and after the pools are sentinels, and every byte but
 * the cleared flag bytes and words must stay unchanged. */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdio.h>
#include <string.h>

void Contact_clear_carry_links(s32 object_addr);

typedef struct {
    u32 off;    /* the pool's PS1 offset */
    u32 stride; /* bytes per record */
    u32 n;      /* records */
    u32 bits;   /* offset of the in-use word */
} Pool;

static const Pool POOLS[4] = {
    {0x000B51B0u, 0x5F4u, 2, 0x0009888Cu}, /* Player_work, Pool_player_in_use */
    {0x0009F108u, 0x3C0u, 16, 0x000987E8u}, /* D_8009F108, Pool_class20_in_use */
    {0x000C3580u, 0x5A4u, 4, 0x00098B20u},  /* Pool_class40_records, Pool_class40_in_use */
    {0x0009CF88u, 0x10Cu, 32, 0x000987CCu}, /* Pool_class60_records, Pool_class60_in_use */
};

#define MARGIN 0x40u
#define FLAG_OFF 0x76u
#define WORD_OFF 0xC0u

/* three windows: pools 3 and 1 and their gap are contiguous in RAM (0x9CF88 + 32 * 0x10C = 0x9F108), pool 0 and pool 2 each have their own */
typedef struct {
    u32 lo, len;
} Win;

static const Win WINS[3] = {
    {0x0009CF88u - MARGIN, 32u * 0x10Cu + 16u * 0x3C0u + 2u * MARGIN}, /* pool 4 then pool 2 (in the order of the layout) */
    {0x000B51B0u - MARGIN, 2u * 0x5F4u + 2u * MARGIN},
    {0x000C3580u - MARGIN, 4u * 0x5A4u + 2u * MARGIN},
};

#define WMAX 0x5E00u
static u8 before[3][WMAX], exp_c[3][WMAX], exp_m[3][WMAX];

static u32 rng_state = 0x52528u;
static u32 rng(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}

static u32 get32(const u8 *img, u32 off) {
    u32 v;

    memcpy(&v, img + off, 4);
    return v;
}

static void put32(u8 *img, u32 off, u32 v) {
    memcpy(img + off, &v, 4);
}

static int win_of(u32 pool) {
    return pool == 3 ? 0 : pool == 1 ? 0 : pool == 0 ? 1 : 2;
}

static u32 rec_in_win(u32 pool, u32 i) { /* the record's offset inside its window image */
    return POOLS[pool].off + i * POOLS[pool].stride - WINS[win_of(pool)].lo;
}

/* the asm's loops: (word << i) < 0, callee conditions inline */
static void asm_model(s32 arg0, const u32 bits[4], u8 img[3][WMAX]) {
    u32 p, i;
    /* the order of the passes: pool 0 (players), 1, 2, 3 */
    for (p = 0; p < 4; p++) {
        s32 s2 = (s32)bits[p];

        for (i = 0; i < POOLS[p].n; i++) {
            s32 v0 = (s32)((u32)s2 << (i & 31));

            if (v0 >= 0)
                continue;
            {
                u8 *slot = img[win_of(p)] + rec_in_win(p, i);

                if (slot[FLAG_OFF] != 0 && (s32)get32(slot, WORD_OFF) == arg0) {
                    slot[FLAG_OFF] = 0;
                    put32(slot, WORD_OFF, 0);
                }
            }
        }
    }
}

/* by construction: bit (31 - i) selects the record */
static void by_construction(s32 arg0, const u32 bits[4], u8 img[3][WMAX]) {
    u32 p, i;

    for (p = 0; p < 4; p++)
        for (i = 0; i < POOLS[p].n; i++) {
            u8 *slot = img[win_of(p)] + rec_in_win(p, i);
            int in_use = (int)((bits[p] >> (31u - i)) & 1u);

            if (in_use && slot[FLAG_OFF] != 0 && get32(slot, WORD_OFF) == (u32)arg0) {
                slot[FLAG_OFF] = 0;
                put32(slot, WORD_OFF, 0);
            }
        }
}

static int ncalls, ncleared;

/* record states for a case: 0 flag zero and word = arg0, 1 flag set and word = arg0, 2 flag set and word off by one bit, 3 random, 4 flag 0xFF word = arg0 */
static void fill_case(s32 arg0, int mode) {
    u32 w, p, i;

    for (w = 0; w < 3; w++)
        for (i = 0; i < WINS[w].len; i++)
            before[w][i] = (u8)(0xA0 | ((i * 5 + w) & 0xF) | (rng() & 0x50));
    for (p = 0; p < 4; p++)
        for (i = 0; i < POOLS[p].n; i++) {
            u8 *slot = before[win_of(p)] + rec_in_win(p, i);
            u32 k = mode >= 0 ? (u32)mode : (rng() % 5);

            switch (k) {
            case 0:
                slot[FLAG_OFF] = 0;
                put32(slot, WORD_OFF, (u32)arg0);
                break;
            case 1:
                slot[FLAG_OFF] = 1;
                put32(slot, WORD_OFF, (u32)arg0);
                break;
            case 2:
                slot[FLAG_OFF] = 0x80;
                put32(slot, WORD_OFF, (u32)arg0 ^ (1u << (rng() & 31)));
                break;
            case 3:
                slot[FLAG_OFF] = (u8)rng();
                put32(slot, WORD_OFF, rng());
                break;
            default:
                slot[FLAG_OFF] = 0xFF;
                put32(slot, WORD_OFF, (u32)arg0);
                break;
            }
        }
}

static void run_case(s32 arg0, const u32 bits[4]) {
    u32 w, p;
    int ok;

    memcpy(exp_c, before, sizeof(before));
    memcpy(exp_m, before, sizeof(before));
    by_construction(arg0, bits, exp_c);
    asm_model(arg0, bits, exp_m);
    for (w = 0; w < 3; w++)
        FT_CHECK(memcmp(exp_c[w], exp_m[w], WINS[w].len) == 0);
    for (w = 0; w < 3; w++)
        memcpy(ps1ram + WINS[w].lo, before[w], WINS[w].len);
    for (p = 0; p < 4; p++)
        put32(ps1ram, POOLS[p].bits, bits[p]);

    Contact_clear_carry_links(arg0);

    ncalls++;
    ok = 1;
    for (w = 0; w < 3; w++) {
        if (memcmp(ps1ram + WINS[w].lo, exp_c[w], WINS[w].len) != 0)
            ok = 0;
        if (memcmp(before[w], exp_c[w], WINS[w].len) != 0)
            ncleared++;
    }
    for (p = 0; p < 4; p++)
        if (get32(ps1ram, POOLS[p].bits) != bits[p])
            ok = 0;
    if (!ok)
        fprintf(stderr, "Contact_clear_carry_links: arg0 0x%X bits 0x%08X 0x%08X 0x%08X 0x%08X: memory differs\n", (u32)arg0, bits[0], bits[1], bits[2], bits[3]);
    FT_CHECK(ok);
}

static const s32 ARGS[] = {0, 1, -1, (s32)(1u << 31), 0x7FFFFFFF, 0x1234, 0x100, (s32)0xDEADBEEFu};

void functest_Contact_clear_carry_links(void) {
    u32 a, b, p, i, m;
    u32 bits[4];

    ncalls = ncleared = 0;

    /* hand-derived pins: every record matches (flag 1, word = arg0) so exactly the records whose bit is set are cleared; a word of 0x80000000 picks record 0 of
     * every pool, 0x40000000 record 1, 0x00000001 record 31 (only the 32-record pool has one: the other pools never look at the low bits) */
    fill_case(0x1234, 1);
    {
        u32 one[4] = {(1u << 31), (1u << 31), (1u << 31), (1u << 31)};
        u8 tmp[3][WMAX];

        memcpy(tmp, before, sizeof(before));
        by_construction(0x1234, one, tmp);
        /* pool 0 record 0 cleared, record 1 not */
        FT_CHECK(get32(tmp[1], rec_in_win(0, 0) + WORD_OFF) == 0);
        FT_CHECK(get32(tmp[1], rec_in_win(0, 1) + WORD_OFF) == 0x1234u);
        FT_CHECK(tmp[0][rec_in_win(3, 0) + FLAG_OFF] == 0 && tmp[0][rec_in_win(3, 1) + FLAG_OFF] == 1);
        FT_CHECK(tmp[2][rec_in_win(2, 0) + FLAG_OFF] == 0 && tmp[2][rec_in_win(2, 3) + FLAG_OFF] == 1);
        FT_CHECK(tmp[0][rec_in_win(1, 0) + FLAG_OFF] == 0 && tmp[0][rec_in_win(1, 15) + FLAG_OFF] == 1);
        run_case(0x1234, one);
        {
            u32 low[4] = {0x00000001u, 0x00000001u, 0x00000001u, 0x00000001u}; /* only the 32-record pool has a record 31 */
            memcpy(tmp, before, sizeof(before));
            by_construction(0x1234, low, tmp);
            FT_CHECK(tmp[0][rec_in_win(3, 31) + FLAG_OFF] == 0);
            FT_CHECK(tmp[0][rec_in_win(3, 30) + FLAG_OFF] == 1);
            FT_CHECK(tmp[1][rec_in_win(0, 0) + FLAG_OFF] == 1 && tmp[1][rec_in_win(0, 1) + FLAG_OFF] == 1);
            run_case(0x1234, low);
        }
    }

    /* every single bit and its complement, in every pool in turn and in all pools at once, every record state, the interesting arg0 values */
    for (a = 0; a < sizeof(ARGS) / sizeof(ARGS[0]); a++)
        for (m = 0; m < 5; m++) {
            fill_case(ARGS[a], (int)m);
            for (b = 0; b < 32; b++) {
                for (p = 0; p < 4; p++) {
                    memset(bits, 0, sizeof(bits));
                    bits[p] = 1u << b;
                    run_case(ARGS[a], bits);
                    bits[p] = ~(1u << b);
                    run_case(ARGS[a], bits);
                }
                for (p = 0; p < 4; p++)
                    bits[p] = 1u << b;
                run_case(ARGS[a], bits);
            }
            for (p = 0; p < 4; p++)
                bits[p] = 0xFFFFFFFFu;
            run_case(ARGS[a], bits);
            memset(bits, 0, sizeof(bits));
            run_case(ARGS[a], bits);
        }

    /* seeded random in-use words and record states */
    for (i = 0; i < 12000; i++) {
        s32 arg0 = (i & 3) ? ARGS[rng() % 8] : (s32)rng();

        fill_case(arg0, -1);
        for (p = 0; p < 4; p++)
            bits[p] = (rng() & 1) ? rng() : (rng() & 1 ? 0xFFFFFFFFu : (1u << 31) >> (rng() & 31));
        run_case(arg0, bits);
    }
    FT_CHECK(ncalls > 5000);
    FT_CHECK(ncleared > 3000);
}
