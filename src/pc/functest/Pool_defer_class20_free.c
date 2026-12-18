/* Equivalence test of the FUNCTIONAL `Pool_defer_class20_free` (src/main/game_80031618.c): returns slot `arg0` of the 0x3C0-byte pool at D_8009F108 to
 * the pool: its bit goes into the pending word Pool_class20_pending, which is then masked by the in-use word Pool_class20_in_use, and its first byte is cleared.
 * The expectation comes from the original asm, read instruction by instruction (Pool_defer_class20_free.s of the matching build's split):
 *
 *   - x = arg0 - D_8009F108 (a 32-bit subtract); the slot index is the high word of x * 0x88888889 (unsigned multiply), shifted right by 9: that
 *     is x / 960 (0x3C0) for every 32-bit x, so an address inside a slot (any byte offset of it) names that slot;
 *   - the bit is 0x80000000 shifted right by the index (the variable shift uses the low 5 bits of the index: the test keeps the index below
 *     32, where the shift is plain); slot k is bit 31 - k;
 *   - the pending word is loaded and stored with the bit or'ed in (store 1), then and'ed with the in-use word loaded before the first store
 *     and stored again (store 2): pending = (pending | bit) & in_use; the in-use word is only read;
 *   - the byte at arg0 is set to zero in the return's delay slot: a byte store at the given address, nothing else of the slot.
 *
 * Two independent expectations per call: (1) by construction: the slot k is named by its address (base + 0x3C0 * k + a byte offset 0, 1 or
 * 0x3BF), the expected pending word is (old | 1 << (31 - k)) & in_use written as a formula, the expected image is the snapshot with that word
 * and that one byte changed; (2) `asm_model()`, the asm's multiply, shift and masks on a shadow copy of the words. Neither calls the C. Edges:
 * every slot 0..31, in-use words 0 / all ones / only the slot's bit / all but it / random, pending words 0 / all ones / random. Synthetic data in
 * `ps1ram` at the symbols' offsets.
 *
 * The address 0 (`run_case_zero`): st05 `St05_free_actor_and_companion` calls it with `PS1_P_LOW(u8, 0)`, the start of the RAM image, when the companion's allocation
 * failed. The original's numeric address is 0, so x = 0 - 0x8009F108 = 0x7FF60EF8 and the index 2,236,283: the variable shift uses its low five
 * bits, count 27, bit 0x10 (not the 0x04 that the host address 0x80000000 would give); the byte store clears low RAM offset 0. Expected image and
 * pending word come from a model of the numeric address, in-use word is only read. */
#include "functest.h"

#include "common.h"
#include "actorhelpers.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>


#define POOL_OFF 0x0009F108u    /* D_8009F108: 16 slots of 0x3C0 bytes (the test also uses indices 16..31) */
#define PENDING_OFF 0x0009880Cu /* Pool_class20_pending */
#define INUSE_OFF 0x000987E8u   /* Pool_class20_in_use */
#define AREA_LO 0x00098700u     /* the filled area: the words around the two pool words ... */
#define AREA_LO_LEN 0x200u
#define AREA_HI 0x0009F000u     /* ... and the pool (32 slots) with a margin */
#define AREA_HI_LEN 0x8000u

static u8 snapshot[AREA_LO_LEN];
static u8 snapshot_hi[AREA_HI_LEN];

static u32 rng_state = 0x31824u;
static u32 rng(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}

static u32 rd(u32 off) {
    u32 v;
    memcpy(&v, ps1ram + off, 4);
    return v;
}

static void wr(u32 off, u32 v) {
    memcpy(ps1ram + off, &v, 4);
}

/* the asm: the new pending word for the argument's RAM offset */
static u32 asm_pending(u32 arg_off, u32 pending, u32 in_use) {
    u32 x = arg_off - POOL_OFF;
    u32 hi = (u32)(((uint64_t)x * 0x88888889u) >> 32);
    u32 idx = hi >> 9;
    u32 bit = (1u << 31) >> (idx & 31);

    pending |= bit;
    pending &= in_use;
    return pending;
}

/* the asm's new pending word for the numeric PS1 address of the argument (the whole 32 bits: 0 for the low-RAM base, 0x8009F108 + ... for a slot) */
static u32 asm_pending_addr(u32 addr, u32 pending, u32 in_use) {
    u32 x = addr - (PS1_KSEG0_BASE + POOL_OFF);
    u32 hi = (u32)(((uint64_t)x * 0x88888889u) >> 32);
    u32 idx = hi >> 9;
    u32 bit = (1u << 31) >> (idx & 31);

    return (pending | bit) & in_use;
}

static void fill(u32 tag) {
    u32 i;
    /* every byte nonzero (the byte store must show) and distinct per case */
    for (i = 0; i < AREA_LO_LEN; i++)
        ps1ram[AREA_LO + i] = (u8)(((i * 0x2F + tag * 0x51) & 0x7F) | 0x80);
    for (i = 0; i < AREA_HI_LEN; i++)
        ps1ram[AREA_HI + i] = (u8)(((i * 0x2B + tag * 0x35) & 0x7F) | 0x80);
}

static void run_case(u32 slot, u32 byte_off, u32 pending, u32 in_use, u32 tag) {
    u32 arg_off = POOL_OFF + 0x3C0u * slot + byte_off;
    u32 want_pending = (pending | ((1u << 31) >> slot)) & in_use; /* by construction: bit 31 - slot */
    int ok;

    fill(tag);
    wr(PENDING_OFF, pending);
    wr(INUSE_OFF, in_use);
    memcpy(snapshot, ps1ram + AREA_LO, sizeof(snapshot));
    memcpy(snapshot_hi, ps1ram + AREA_HI, sizeof(snapshot_hi));

    Pool_defer_class20_free(ps1ram + arg_off);

    /* the asm's arithmetic gives the same word as the formula */
    FT_CHECK(asm_pending(arg_off, pending, in_use) == want_pending);
    FT_CHECK(rd(PENDING_OFF) == want_pending);
    FT_CHECK(rd(INUSE_OFF) == in_use);

    /* everything else is the snapshot: the one byte at the argument is zero, the pending word is the new one */
    snapshot[PENDING_OFF - AREA_LO] = (u8)want_pending;
    snapshot[PENDING_OFF - AREA_LO + 1] = (u8)(want_pending >> 8);
    snapshot[PENDING_OFF - AREA_LO + 2] = (u8)(want_pending >> 16);
    snapshot[PENDING_OFF - AREA_LO + 3] = (u8)(want_pending >> 24);
    snapshot_hi[arg_off - AREA_HI] = 0;
    ok = memcmp(snapshot, ps1ram + AREA_LO, sizeof(snapshot)) == 0 && memcmp(snapshot_hi, ps1ram + AREA_HI, sizeof(snapshot_hi)) == 0;
    if (!ok)
        fprintf(stderr, "Pool_defer_class20_free(slot %u +0x%X, pending 0x%08X, in use 0x%08X): memory differs from the expected image\n", slot, byte_off, pending,
                in_use);
    FT_CHECK(ok);
    FT_CHECK(ps1ram[arg_off] == 0);
}

/* The argument of address 0 (PS1_P_LOW(u8, 0): the start of the RAM image; a companion whose allocation failed, st05 St05_free_actor_and_companion): the original
 * subtracts the pool base from the numeric 0, so x = 0x7FF60EF8, index x / 960 = 2236283, shift count 27 (the low five bits), bit 0x10; the
 * byte store goes to low RAM offset 0. The model uses the numeric address 0, not the host pointer's PS1 address 0x80000000. */
static void run_case_zero(u32 pending, u32 in_use, u32 tag) {
    u32 want_pending = asm_pending_addr(0, pending, in_use);
    u32 old_pending;
    int ok;

    fill(tag);
    memset(ps1ram, (int)(0x80 | (tag & 0x7F)), AREA_LO_LEN); /* the low RAM around the byte: every byte nonzero */
    wr(PENDING_OFF, pending);
    wr(INUSE_OFF, in_use);
    old_pending = rd(PENDING_OFF);
    memcpy(snapshot, ps1ram + AREA_LO, sizeof(snapshot));
    memcpy(snapshot_hi, ps1ram + AREA_HI, sizeof(snapshot_hi));
    {
        static u8 low[AREA_LO_LEN];
        memcpy(low, ps1ram, sizeof(low));

        Pool_defer_class20_free(ps1ram);

        FT_CHECK(old_pending == pending);
        FT_CHECK(rd(PENDING_OFF) == want_pending);
        FT_CHECK(rd(INUSE_OFF) == in_use);
        /* the bit of the numeric 0 is 0x10 (count 27), not the 0x80000000 base's 0x04 (count 29) */
        FT_CHECK(((1u << 31) >> ((0u - (PS1_KSEG0_BASE + POOL_OFF)) / 960 & 31)) == 0x10u);
        low[0] = 0; /* the one byte store, at RAM offset 0 */
        ok = memcmp(low, ps1ram, sizeof(low)) == 0;
        if (!ok)
            fprintf(stderr, "Pool_defer_class20_free(address 0, pending 0x%08X, in use 0x%08X): low RAM differs from the expected image\n", pending, in_use);
        FT_CHECK(ok);
    }
    snapshot[PENDING_OFF - AREA_LO] = (u8)want_pending;
    snapshot[PENDING_OFF - AREA_LO + 1] = (u8)(want_pending >> 8);
    snapshot[PENDING_OFF - AREA_LO + 2] = (u8)(want_pending >> 16);
    snapshot[PENDING_OFF - AREA_LO + 3] = (u8)(want_pending >> 24);
    ok = memcmp(snapshot, ps1ram + AREA_LO, sizeof(snapshot)) == 0 && memcmp(snapshot_hi, ps1ram + AREA_HI, sizeof(snapshot_hi)) == 0;
    if (!ok)
        fprintf(stderr, "Pool_defer_class20_free(address 0, pending 0x%08X, in use 0x%08X): memory differs from the expected image\n", pending, in_use);
    FT_CHECK(ok);
    FT_CHECK(ps1ram[0] == 0);
}

void functest_Pool_defer_class20_free(void) {
    static const u32 OFFS[] = {0, 1, 0x3BF};
    static const u32 WORDS[] = {0u, 0xFFFFFFFFu, (1u << 31), 0x00000001u, 0xAAAAAAAAu, 0x55555555u, 0xFFFF0000u, 0x0000FFFFu};
    unsigned s, o, p, i, k;
    u32 tag = 1;

    memset(ps1ram + AREA_LO, 0, AREA_LO_LEN);
    memset(ps1ram + AREA_HI, 0, AREA_HI_LEN);

    /* every slot 0..31 at three byte offsets, against the edge words for both the pending and the in-use word */
    for (s = 0; s < 32; s++)
        for (o = 0; o < 3; o++)
            for (p = 0; p < sizeof(WORDS) / sizeof(WORDS[0]); p++) {
                run_case(s, OFFS[o], WORDS[p], 0xFFFFFFFFu, tag++);
                run_case(s, OFFS[o], WORDS[p], 0u, tag++);
                run_case(s, OFFS[o], WORDS[p], WORDS[(p + 3) % (sizeof(WORDS) / sizeof(WORDS[0]))], tag++);
            }

    /* the slot's own bit in the in-use word: only it / everything but it */
    for (s = 0; s < 32; s++) {
        u32 own = (1u << 31) >> s;
        run_case(s, 0, 0u, own, tag++);
        run_case(s, 0, 0u, ~own, tag++);
        run_case(s, 0, 0xFFFFFFFFu, own, tag++);
        run_case(s, 0, 0xFFFFFFFFu, ~own, tag++);
    }

    /* the address 0 (a failed allocation): pending / in-use words as above, in-use words with and without the bits 0x10 and 0x04, and random ones */
    for (p = 0; p < sizeof(WORDS) / sizeof(WORDS[0]); p++)
        for (i = 0; i < sizeof(WORDS) / sizeof(WORDS[0]); i++)
            run_case_zero(WORDS[p], WORDS[i], tag++);
    run_case_zero(0u, 0x10u, tag++);
    run_case_zero(0u, 0x04u, tag++);
    run_case_zero(0u, ~0x10u, tag++);
    run_case_zero(0xFFFFFFFFu, 0x14u, tag++);
    for (i = 0; i < 100; i++)
        run_case_zero(rng(), rng(), tag++);

    /* random pending / in-use words and offsets */
    for (i = 0; i < 400; i++) {
        k = rng() % 32;
        run_case(k, rng() % 0x3C0, rng(), rng(), tag++);
    }
}
