/* Equivalence test of `Pool_take_class40_actor` (src/main/pool_alloc.c, MATCHING since m7-userpath24 r3, the test stays): takes the first free record of the 4-record pool Pool_class40_records (records of
 * 0x5A4 bytes), in-use word Pool_class40_in_use: the first record whose bit is clear is marked in use and its header fields are cleared, its address is
 * returned; 0 when all 4 are in use.
 * The expectation comes from the original asm, read instruction by instruction (Pool_take_class40_actor.s of the matching build's split):
 *
 *   - the in-use word is loaded once before the loop; the index i runs 0..3 and the record cursor starts at Pool_class40_records, advancing 0x5A4 per index
 *     (in the delay slot of the loop branch, so after the compare);
 *   - record i is free when the loaded word shifted left by i (variable shift) is not negative (signed branch on the sign): bit 31 - i clear; the
 *     bits 27..0 of the word are never looked at, and set bits above a clear one do not matter;
 *   - on a free record: the words at +0x10 and +0x78 are zeroed first, then the in-use word is loaded again, 0x80000000 >> i is or'ed in and it
 *     is stored (the other bits, the low ones included, keep their value), then the halfword at +2, the words at +4, +0xC and +8 are zeroed, the
 *     byte at +6 gets 3 and the word at +0x74 is zeroed (in the delay slot of the jump to the return); the record's address is returned;
 *   - after 4 used records the return value is zero and nothing has been written (no store happens before a free record is found).
 *
 * Two independent expectations per call: (1) by construction: the expected slot is found by testing bit 31 - i of the word with a mask (no
 * shifted-sign trick), the expected image is the snapshot with the fields of that slot written and the in-use word with its bit set (for a full
 * word, nothing at all); (2) `asm_model()` runs the asm's loop on shadow copies. Neither calls the C. The return is a native pointer into
 * `ps1ram`. Synthetic data at the symbols' offsets; every byte of the two areas (the words around the in-use word and the pool with a margin on
 * both sides) is a sentinel that is neither 0 nor 3, so a stray, missing or misplaced store shows in the full-image compare.
 * The slot loop of a 4-record pool needs the top four bits only: the cases below also put every pattern in the low 28 bits. */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdio.h>
#include <string.h>

u8 *Pool_take_class40_actor(void);

#define NSLOT 4
#define STRIDE 0x5A4u
#define POOL_OFF 0x000C3580u       /* Pool_class40_records: 4 records of 0x5A4 bytes */
#define POOL_LEN (NSLOT * STRIDE)
#define INUSE_OFF 0x00098B20u     /* Pool_class40_in_use */
#define AREA_LO (INUSE_OFF & ~0xFFu) /* the words around the in-use word */
#define AREA_LO_LEN 0x200u
#define AREA_HI ((POOL_OFF - 0x100u) & ~0xFu) /* the pool with margins on both sides */
#define AREA_HI_LEN (POOL_LEN + 0x220u)

static u8 shadow_lo[AREA_LO_LEN];
static u8 shadow_hi[AREA_HI_LEN];
static u8 want_lo[AREA_LO_LEN];
static u8 want_hi[AREA_HI_LEN];

static u32 rng_state = 0x31498u;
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

/* the asm on shadow images; returns the slot's RAM offset or 0 */
static u32 asm_model(u8 *lo, u8 *hi) {
    u32 a2 = get32(lo, INUSE_OFF - AREA_LO); /* loaded once before the loop */
    u32 a1, slot = POOL_OFF;

    for (a1 = 0; a1 < NSLOT; a1++, slot += STRIDE) {
        if ((s32)(a2 << a1) >= 0) { /* the slot is free */
            u8 *s = hi + (slot - AREA_HI);
            u32 v = get32(lo, INUSE_OFF - AREA_LO); /* loaded again */

            v |= (1u << 31) >> a1;
            put32(s, 0x10, 0);
            put32(s, 0x78, 0);
            put32(lo, INUSE_OFF - AREA_LO, v);
            memset(s + 2, 0, 2); /* PS1-layout */
            put32(s, 4, 0);
            put32(s, 0xC, 0);
            put32(s, 8, 0);
            s[6] = 3; /* PS1-layout */
            put32(s, 0x74, 0);
            return slot;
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

static void run_case(u32 in_use, u32 tag) {
    int ok;
    int want_slot = -1;
    unsigned i;
    u8 *ret;

    fill(tag);
    put32(ps1ram, INUSE_OFF, in_use);
    memcpy(shadow_lo, ps1ram + AREA_LO, sizeof(shadow_lo));
    memcpy(shadow_hi, ps1ram + AREA_HI, sizeof(shadow_hi));
    memcpy(want_lo, shadow_lo, sizeof(want_lo));
    memcpy(want_hi, shadow_hi, sizeof(want_hi));

    /* by construction: the first clear bit among bits 31 .. 32 - NSLOT */
    for (i = 0; i < NSLOT; i++)
        if (!(in_use & ((1u << 31) >> i))) {
            want_slot = (int)i;
            break;
        }
    if (want_slot >= 0) {
        u8 *s = want_hi + (POOL_OFF + STRIDE * (u32)want_slot - AREA_HI);

        put32(want_lo, INUSE_OFF - AREA_LO, in_use | ((1u << 31) >> want_slot));
        memset(s + 0x10, 0, 4); /* PS1-layout */
        memset(s + 0x78, 0, 4); /* PS1-layout */
        memset(s + 0x74, 0, 4); /* PS1-layout */
        memset(s + 2, 0, 2); /* PS1-layout */
        memset(s + 4, 0, 4); /* PS1-layout */
        memset(s + 0xC, 0, 4); /* PS1-layout */
        memset(s + 8, 0, 4); /* PS1-layout */
        s[6] = 3; /* PS1-layout */
    }

    /* the asm model on its own copy gives the same image and slot */
    {
        u32 slot = asm_model(shadow_lo, shadow_hi);
        FT_CHECK((want_slot < 0 && slot == 0) || (want_slot >= 0 && slot == POOL_OFF + STRIDE * (u32)want_slot));
        FT_CHECK(memcmp(shadow_lo, want_lo, sizeof(want_lo)) == 0 && memcmp(shadow_hi, want_hi, sizeof(want_hi)) == 0);
    }

    ret = Pool_take_class40_actor();

    if (want_slot < 0)
        FT_CHECK(ret == NULL);
    else
        FT_CHECK(ret == ps1ram + POOL_OFF + STRIDE * (u32)want_slot);

    ok = memcmp(ps1ram + AREA_LO, want_lo, sizeof(want_lo)) == 0 && memcmp(ps1ram + AREA_HI, want_hi, sizeof(want_hi)) == 0;
    if (!ok) {
        u32 j;
        fprintf(stderr, "Pool_take_class40_actor(in use 0x%08X): memory differs from the expected image (slot %d)\n", in_use, want_slot);
        for (j = 0; j < AREA_LO_LEN; j++)
            if (ps1ram[AREA_LO + j] != want_lo[j]) {
                fprintf(stderr, "  in-use area +0x%X: got 0x%02X want 0x%02X\n", j, ps1ram[AREA_LO + j], want_lo[j]);
                break;
            }
        for (j = 0; j < AREA_HI_LEN; j++)
            if (ps1ram[AREA_HI + j] != want_hi[j]) {
                fprintf(stderr, "  pool area +0x%X: got 0x%02X want 0x%02X\n", j, ps1ram[AREA_HI + j], want_hi[j]);
                break;
            }
    }
    FT_CHECK(ok);
}

/* the word's bits 31 .. 32 - NSLOT, the ones the function looks at */
#define POOLBITS (NSLOT == 32 ? 0xFFFFFFFFu : (0xFFFFFFFFu << (32 - NSLOT)))

void functest_Pool_take_class40_actor(void) {
    static const u32 EDGE[] = {0u, (1u << 31), 0xC0000000u, 0xFFFFFFFFu, 0x7FFFFFFFu, 0x00000001u, 0x0000FFFFu, 0xFFFF0000u, 0xFFFFFFFEu,
                               0xAAAAAAAAu, 0x55555555u, 0xFFFE0000u, ((1u << 31) | 1u), 0xF0000000u, 0xFFFFFFF0u};
    unsigned i, k;
    u32 tag = 1;

    memset(ps1ram + AREA_LO, 0, AREA_LO_LEN);
    memset(ps1ram + AREA_HI, 0, AREA_HI_LEN);

    for (i = 0; i < sizeof(EDGE) / sizeof(EDGE[0]); i++)
        run_case(EDGE[i], tag++);

    /* the first i slots used (the top i bits set), then free: slot i (nothing for i == NSLOT); the low bits clear, set, and a pattern */
    for (i = 0; i <= NSLOT; i++) {
        u32 top = i == 0 ? 0u : (i >= 32 ? 0xFFFFFFFFu : ~(0xFFFFFFFFu >> i));
        run_case(top, tag++);
        run_case(top | ~POOLBITS, tag++);
        run_case(top | (i < 32 ? 0x12345678u >> i : 0u), tag++);
    }
    /* only slot i free among the NSLOT, and only slot i used */
    for (i = 0; i < NSLOT; i++) {
        u32 own = (1u << 31) >> i;
        run_case(POOLBITS & ~own, tag++);
        run_case((POOLBITS & ~own) | ~POOLBITS, tag++); /* the dropped low bits all set */
        run_case(own, tag++);
        run_case(own | ~POOLBITS, tag++);
    }

    /* random words, a third of them with the bits below the pool's all set, and mostly full ones */
    for (k = 0; k < 300; k++) {
        u32 w = rng();
        run_case(k % 3 == 0 ? w | ~POOLBITS : w, tag++);
    }
    for (k = 0; k < 100; k++)
        run_case(rng() | rng() | rng() | rng(), tag++);
}
