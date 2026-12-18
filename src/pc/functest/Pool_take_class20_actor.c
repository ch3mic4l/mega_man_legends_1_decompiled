/* Equivalence test of `Pool_take_class20_actor` (src/main/pool_alloc.c, MATCHING since m7-userpath24 r3, the test stays): allocates a slot of the 16-slot pool D_8009F108 (slots of
 * 0x3C0 bytes): the first one whose bit in the in-use word Pool_class20_in_use is clear is marked in use and initialised, and its address is returned;
 * 0 when all 16 are in use.
 * The expectation comes from the original asm, read instruction by instruction (Pool_take_class20_actor.s of the matching build's split):
 *
 *   - the in-use word is loaded once; the loop index i runs 0..15 and the slot cursor starts at D_8009F108, advancing 0x3C0 per index;
 *   - slot i is free when the in-use word shifted left by i is not negative (a signed test of the shifted word), i.e. bit 31 - i is clear: the
 *     low 16 bits of the word are never looked at, and the bits that are set make the loop skip, whatever the bits below them;
 *   - on a free slot: the in-use word is loaded again, 0x80000000 >> i is or'ed in and the word stored; then the slot gets zero words at +0x10,
 *     +0x78, +4, +0xC, +8, +0x74, a zero halfword at +2 and the byte 3 at +6; the slot's address is returned;
 *   - after 16 used slots the return value is zero and nothing has been written (no store happens before a free slot is found).
 *
 * Two independent expectations per call: (1) by construction: the expected slot is found by testing bit 31 - i of the word with a mask (no
 * shifted-sign trick), the expected image is the snapshot with the eight fields of that slot written and the in-use word with its bit set (for
 * the full word, nothing at all); (2) `asm_model()` runs the asm's loop on a shadow copy. Neither calls the C. The return is a native pointer
 * into `ps1ram`. Synthetic data at the symbols' offsets; the bytes around the fields of every slot are sentinels (a stray store shows). */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdio.h>
#include <string.h>

u8 *Pool_take_class20_actor(void);

#define POOL_OFF 0x0009F108u /* D_8009F108: 16 slots of 0x3C0 bytes */
#define POOL_LEN 0x3C00u
#define INUSE_OFF 0x000987E8u /* Pool_class20_in_use */
#define AREA_LO 0x00098700u   /* the words around the in-use word (the other pools' words are there) */
#define AREA_LO_LEN 0x200u
#define AREA_HI 0x0009F000u   /* the pool with margins on both sides */
#define AREA_HI_LEN 0x3E00u

static u8 shadow_lo[AREA_LO_LEN];
static u8 shadow_hi[AREA_HI_LEN];
static u8 want_lo[AREA_LO_LEN];
static u8 want_hi[AREA_HI_LEN];

static u32 rng_state = 0x31418u;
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
static u32 asm_model(u8 *lo, u8 *hi, u32 in_use_reload) {
    u32 a2 = get32(lo, INUSE_OFF - AREA_LO); /* loaded once before the loop */
    u32 a1, slot = POOL_OFF;

    (void)in_use_reload;
    for (a1 = 0; a1 < 0x10; a1++, slot += 0x3C0) {
        if ((s32)(a2 << a1) >= 0) { /* the slot is free */
            u8 *s = hi + (slot - AREA_HI);
            u32 v = get32(lo, INUSE_OFF - AREA_LO); /* loaded again */

            v |= (1u << 31) >> a1;
            /* PS1-layout: the slot record's words +0x10, +0x78, +4, +0xC, +8, +0x74, halfword +2 and byte +6 */
            put32(s, 0x10, 0);
            put32(s, 0x78, 0);
            put32(lo, INUSE_OFF - AREA_LO, v);
            memset(s + 2, 0, 2);
            put32(s, 4, 0);
            put32(s, 0xC, 0);
            put32(s, 8, 0);
            s[6] = 3;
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
    int i;
    u8 *ret;

    fill(tag);
    put32(ps1ram, INUSE_OFF, in_use);
    memcpy(shadow_lo, ps1ram + AREA_LO, sizeof(shadow_lo));
    memcpy(shadow_hi, ps1ram + AREA_HI, sizeof(shadow_hi));
    memcpy(want_lo, shadow_lo, sizeof(want_lo));
    memcpy(want_hi, shadow_hi, sizeof(want_hi));

    /* by construction: the first clear bit among bits 31..16 */
    for (i = 0; i < 16; i++)
        if (!(in_use & ((1u << 31) >> i))) {
            want_slot = i;
            break;
        }
    if (want_slot >= 0) {
        u8 *s = want_hi + (POOL_OFF + 0x3C0u * (u32)want_slot - AREA_HI);

        put32(want_lo, INUSE_OFF - AREA_LO, in_use | ((1u << 31) >> want_slot));
        /* PS1-layout: the slot record's words +0x10, +0x78, +4, +0xC, +8, +0x74, halfword +2 and byte +6 */
        memset(s + 0x10, 0, 4);
        memset(s + 0x78, 0, 4);
        memset(s + 2, 0, 2);
        memset(s + 4, 0, 4);
        memset(s + 0xC, 0, 4);
        memset(s + 8, 0, 4);
        s[6] = 3;
        memset(s + 0x74, 0, 4);
    }

    /* the asm model on its own copy gives the same image and slot */
    {
        u32 slot = asm_model(shadow_lo, shadow_hi, in_use);
        FT_CHECK((want_slot < 0 && slot == 0) || (want_slot >= 0 && slot == POOL_OFF + 0x3C0u * (u32)want_slot));
        FT_CHECK(memcmp(shadow_lo, want_lo, sizeof(want_lo)) == 0 && memcmp(shadow_hi, want_hi, sizeof(want_hi)) == 0);
    }

    ret = Pool_take_class20_actor();

    if (want_slot < 0)
        FT_CHECK(ret == NULL);
    else
        FT_CHECK(ret == ps1ram + POOL_OFF + 0x3C0u * (u32)want_slot);

    ok = memcmp(ps1ram + AREA_LO, want_lo, sizeof(want_lo)) == 0 && memcmp(ps1ram + AREA_HI, want_hi, sizeof(want_hi)) == 0;
    if (!ok) {
        u32 j;
        fprintf(stderr, "Pool_take_class20_actor(in use 0x%08X): memory differs from the expected image (slot %d)\n", in_use, want_slot);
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

void functest_Pool_take_class20_actor(void) {
    static const u32 EDGE[] = {0u, (1u << 31), 0xC0000000u, 0xFFFE0000u, 0xFFFF0000u, 0xFFFFFFFFu, 0x0000FFFFu, 0x7FFFFFFFu, 0xAAAA0000u,
                               0x55550000u, 0x00010000u, 0x0000FFFFu | (1u << 31)};
    unsigned i, k;
    u32 tag = 1;

    memset(ps1ram + AREA_LO, 0, AREA_LO_LEN);
    memset(ps1ram + AREA_HI, 0, AREA_HI_LEN);

    for (i = 0; i < sizeof(EDGE) / sizeof(EDGE[0]); i++)
        run_case(EDGE[i], tag++);

    /* the first i slots used (the top i bits set), then free: slot i; and only slot i free among the 16 */
    for (i = 0; i < 17; i++) {
        u32 top = i == 0 ? 0u : (i >= 16 ? 0xFFFF0000u : (0xFFFF0000u << (16 - i)) & 0xFFFF0000u);
        run_case(top, tag++);
        run_case(top | 0x0000FFFFu, tag++);
        run_case(top | 0x12340000u >> i, tag++);
    }
    for (i = 0; i < 16; i++) {
        u32 own = (1u << 31) >> i;
        run_case(0xFFFF0000u & ~own, tag++);             /* only slot i free */
        run_case((0xFFFF0000u & ~own) | 0x0000A5A5u, tag++);
        run_case(own, tag++);                            /* only slot i used: slot 0 (or 1 for i == 0) */
    }

    /* random words: the low 16 bits never matter */
    for (k = 0; k < 300; k++)
        run_case(rng(), tag++);
    for (k = 0; k < 100; k++)
        run_case(rng() | rng() | 0xFFF00000u, tag++); /* mostly full */
}
