/* Equivalence test of the FUNCTIONAL `func_80031824` (src/main/game_8001F23C.c): returns slot `arg0` of the 0x3C0-byte pool at D_8009F108 to
 * the pool: its bit goes into the pending word D_8009880C, which is then masked by the in-use word D_800987E8, and its first byte is cleared.
 * The expectation comes from the original asm, read instruction by instruction (func_80031824.s of the matching build's split):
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
 * `ps1ram` at the symbols' offsets. */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

void func_80031824(u8 *arg0);

#define POOL_OFF 0x0009F108u    /* D_8009F108: 16 slots of 0x3C0 bytes (the test also uses indices 16..31) */
#define PENDING_OFF 0x0009880Cu /* D_8009880C */
#define INUSE_OFF 0x000987E8u   /* D_800987E8 */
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

    func_80031824(ps1ram + arg_off);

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
        fprintf(stderr, "func_80031824(slot %u +0x%X, pending 0x%08X, in use 0x%08X): memory differs from the expected image\n", slot, byte_off, pending,
                in_use);
    FT_CHECK(ok);
    FT_CHECK(ps1ram[arg_off] == 0);
}

void functest_func_80031824(void) {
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

    /* random pending / in-use words and offsets */
    for (i = 0; i < 400; i++) {
        k = rng() % 32;
        run_case(k, rng() % 0x3C0, rng(), rng(), tag++);
    }
}
