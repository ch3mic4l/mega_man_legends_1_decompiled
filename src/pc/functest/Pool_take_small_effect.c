/* Equivalence test of the `Pool_take_small_effect` (MATCHING since m7-farmperm4) (src/main/game_80031618.c): takes the first free record of the two banks of 32 records of
 * 0x48 bytes at Pool_class80_records, in-use words Pool_class80_in_use (bank 0) and Pool_class80_in_use_high (bank 1): the first record whose bit is clear (bank 0 first) is
 * marked in use and its header fields are cleared, its address is returned; 0 when all 64 are in use.
 * The expectation comes from the original asm, read instruction by instruction (Pool_take_small_effect.s of the matching build's split):
 *
 *   - the bank counter runs 0..1 with the word pointer starting at Pool_class80_in_use and advancing 4 per bank (in the delay slot of the bank loop's
 *     branch, so the second bank's word is the next word); at the start of a bank the word is loaded once and the index i runs 0..31 against
 *     that copy;
 *   - record i of the bank is free when the loaded word shifted left by i (variable shift, the low 5 bits of i) is not negative: bit 31 - i
 *     clear; all 32 bits of each word are used;
 *   - the record is the base plus (i + 32 * bank) * 0x48 (the sum is multiplied by 9 as shift-and-add, then by 8): bank 1's record 0 is record 32;
 *   - on a free record: the bank's word is loaded again (from the word pointer), 0x80000000 >> i is or'ed in and it is stored back to that
 *     same word, then the halfword at +2, the words at +4, +0xC and +8 are zeroed, the byte at +6 gets 3 and the word at +0x10 is zeroed (in the
 *     delay slot of the jump to the return); nothing else of the 0x48-byte record is written (no +0x74 / +0x78); the record's address is returned;
 *   - when both words are full the return value is zero and nothing has been written (no store happens before a free record is found); a
 *     full bank 0 does not stop the search: bank 1 is looked at next, and bank 1's word is never touched while bank 0 has a free record.
 *
 * Two independent expectations per call: (1) by construction: the expected record is found by testing bit 31 - i of each word with a mask (bank 0's
 * word first, no shifted-sign trick), the expected image is the snapshot with the six fields of that record written and the one word with its bit
 * set (for two full words, nothing at all); (2) `asm_model()` runs the asm's two loops on shadow copies. Neither calls the C. The return is a native
 * pointer into `ps1ram`. Synthetic data at the symbols' offsets; every byte of the areas (the two words and their neighbours, the 64 records with
 * a margin on both sides) is a sentinel that is neither 0 nor 3, so a stray, missing or misplaced store shows in the full-image compare. */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdio.h>
#include <string.h>

u8 *Pool_take_small_effect(void);

#define POOL_OFF 0x000A3B40u /* Pool_class80_records: 2 banks of 32 records of 0x48 bytes */
#define STRIDE 0x48u
#define POOL_LEN (64u * STRIDE)
#define W0_OFF 0x00098838u   /* Pool_class80_in_use: bank 0's in-use word; bank 1's is the next word, Pool_class80_in_use_high */
#define AREA_LO 0x00098800u  /* the words around the two in-use words */
#define AREA_LO_LEN 0x100u
#define AREA_HI 0x000A3A00u  /* the pool with margins on both sides */
#define AREA_HI_LEN (POOL_LEN + 0x200u)

static u8 shadow_lo[AREA_LO_LEN];
static u8 shadow_hi[AREA_HI_LEN];
static u8 want_lo[AREA_LO_LEN];
static u8 want_hi[AREA_HI_LEN];

static u32 rng_state = 0x31618u;
static u32 rng(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}

static void put32(u8 *img, u32 off, u32 v) {
    memcpy(img + off, &v, 4);
}

static u32 get32(const u8 *img, u32 off) {
    u32 v;
    memcpy(&v, img + off, 4);
    return v;
}

/* the asm on shadow images; returns the record's RAM offset or 0 */
static u32 asm_model(u8 *lo, u8 *hi) {
    u32 word = W0_OFF - AREA_LO; /* the word pointer, in the low image */
    u32 bank, i;

    for (bank = 0; bank < 2; bank++, word += 4) {
        u32 t1 = get32(lo, word); /* loaded once per bank */

        for (i = 0; i < 0x20; i++) {
            if ((s32)(t1 << i) >= 0) {
                u32 slot = POOL_OFF + ((i + (bank << 5)) * 8 + (i + (bank << 5))) * 8; /* x9 as shift-and-add, then x8 */
                u8 *s = hi + (slot - AREA_HI);
                u32 v = get32(lo, word); /* loaded again */

                v |= (1u << 31) >> i;
                put32(lo, word, v);
                /* PS1-layout: effect header at +2, +4, +6, +8, +0xC and +0x10 */
                memset(s + 2, 0, 2);
                put32(s, 4, 0);
                put32(s, 0xC, 0);
                put32(s, 8, 0);
                s[6] = 3;
                put32(s, 0x10, 0);
                return slot;
            }
        }
    }
    return 0;
}

/* every byte of the area nonzero and not 3, distinct per case */
static void fill(u32 tag) {
    u32 i;
    for (i = 0; i < AREA_LO_LEN; i++)
        ps1ram[AREA_LO + i] = (u8)(((i * 0x2F + tag * 0x51) & 0x3F) | 0x40);
    for (i = 0; i < AREA_HI_LEN; i++)
        ps1ram[AREA_HI + i] = (u8)(((i * 0x2B + tag * 0x35) & 0x3F) | 0x40);
}

static void run_case(u32 w0, u32 w1, u32 tag) {
    int ok;
    int want_rec = -1; /* 0..63 */
    unsigned k;
    u8 *ret;

    fill(tag);
    put32(ps1ram, W0_OFF, w0);
    put32(ps1ram, W0_OFF + 4, w1);
    memcpy(shadow_lo, ps1ram + AREA_LO, sizeof(shadow_lo));
    memcpy(shadow_hi, ps1ram + AREA_HI, sizeof(shadow_hi));
    memcpy(want_lo, shadow_lo, sizeof(want_lo));
    memcpy(want_hi, shadow_hi, sizeof(want_hi));

    /* by construction: the first clear bit of bank 0's word, then of bank 1's */
    for (k = 0; k < 64; k++) {
        u32 w = k < 32 ? w0 : w1;
        if (!(w & ((1u << 31) >> (k & 31)))) {
            want_rec = (int)k;
            break;
        }
    }
    if (want_rec >= 0) {
        u8 *s = want_hi + (POOL_OFF + STRIDE * (u32)want_rec - AREA_HI);
        u32 off = W0_OFF - AREA_LO + (want_rec < 32 ? 0u : 4u);

        put32(want_lo, off, (want_rec < 32 ? w0 : w1) | ((1u << 31) >> (want_rec & 31)));
        /* PS1-layout: effect header at +2, +4, +6, +8, +0xC and +0x10 */
        memset(s + 2, 0, 2);
        memset(s + 4, 0, 4);
        memset(s + 0xC, 0, 4);
        memset(s + 8, 0, 4);
        s[6] = 3;
        memset(s + 0x10, 0, 4);
    }

    /* the asm model on its own copy gives the same image and record */
    {
        u32 slot = asm_model(shadow_lo, shadow_hi);
        FT_CHECK((want_rec < 0 && slot == 0) || (want_rec >= 0 && slot == POOL_OFF + STRIDE * (u32)want_rec));
        FT_CHECK(memcmp(shadow_lo, want_lo, sizeof(want_lo)) == 0 && memcmp(shadow_hi, want_hi, sizeof(want_hi)) == 0);
    }

    ret = Pool_take_small_effect();

    if (want_rec < 0)
        FT_CHECK(ret == NULL);
    else
        FT_CHECK(ret == ps1ram + POOL_OFF + STRIDE * (u32)want_rec);

    ok = memcmp(ps1ram + AREA_LO, want_lo, sizeof(want_lo)) == 0 && memcmp(ps1ram + AREA_HI, want_hi, sizeof(want_hi)) == 0;
    if (!ok) {
        u32 j;
        fprintf(stderr, "Pool_take_small_effect(words 0x%08X 0x%08X): memory differs from the expected image (record %d)\n", w0, w1, want_rec);
        for (j = 0; j < AREA_LO_LEN; j++)
            if (ps1ram[AREA_LO + j] != want_lo[j]) {
                fprintf(stderr, "  in-use area +0x%X: got 0x%02X want 0x%02X\n", j, ps1ram[AREA_LO + j], want_lo[j]);
                break;
            }
        for (j = 0; j < AREA_HI_LEN; j++)
            if (ps1ram[AREA_HI + j] != want_hi[j]) {
                fprintf(stderr, "  record area +0x%X: got 0x%02X want 0x%02X\n", j, ps1ram[AREA_HI + j], want_hi[j]);
                break;
            }
    }
    FT_CHECK(ok);
}

void functest_Pool_take_small_effect(void) {
    static const u32 EDGE[] = {0u, (1u << 31), 0xC0000000u, 0xFFFFFFFFu, 0x7FFFFFFFu, 0x00000001u, 0xFFFFFFFEu, 0xAAAAAAAAu, 0x55555555u,
                               0xFFFF0000u, 0x0000FFFFu, ((1u << 31) | 1u)};
    unsigned i, j, k;
    u32 tag = 1;

    memset(ps1ram + AREA_LO, 0, AREA_LO_LEN);
    memset(ps1ram + AREA_HI, 0, AREA_HI_LEN);

    /* edge words in both banks, every pair */
    for (i = 0; i < sizeof(EDGE) / sizeof(EDGE[0]); i++)
        for (j = 0; j < sizeof(EDGE) / sizeof(EDGE[0]); j++)
            run_case(EDGE[i], EDGE[j], tag++);

    /* bank 0 full (all 32 used) with bank 1 the first n used, then free: record 32 + n (nothing for n == 32) */
    for (i = 0; i <= 32; i++) {
        u32 top = i == 0 ? 0u : (i >= 32 ? 0xFFFFFFFFu : ~(0xFFFFFFFFu >> i));
        run_case(0xFFFFFFFFu, top, tag++);
        run_case(0xFFFFFFFFu, top | (i < 32 ? 0x12345678u >> i : 0u), tag++);
        run_case(top, 0xFFFFFFFFu, tag++); /* the same prefix in bank 0, bank 1 full: record i (or none) */
        run_case(top, 0u, tag++);          /* bank 1 free, never touched while bank 0 has a free record */
    }

    /* only record k free among the 64, and only record k used */
    for (k = 0; k < 64; k++) {
        u32 own = (1u << 31) >> (k & 31);
        u32 w0 = 0xFFFFFFFFu, w1 = 0xFFFFFFFFu;

        if (k < 32)
            w0 &= ~own;
        else
            w1 &= ~own;
        run_case(w0, w1, tag++);
        w0 = 0;
        w1 = 0;
        if (k < 32)
            w0 = own;
        else
            w1 = own;
        run_case(w0, w1, tag++);
    }

    /* random pairs, some with bank 0 full, some mostly full */
    for (k = 0; k < 300; k++) {
        u32 a = rng(), b = rng();
        run_case(k % 4 == 0 ? 0xFFFFFFFFu : a, b, tag++);
    }
    for (k = 0; k < 200; k++)
        run_case(rng() | rng() | rng() | rng(), rng() | rng() | rng() | rng(), tag++);
}
