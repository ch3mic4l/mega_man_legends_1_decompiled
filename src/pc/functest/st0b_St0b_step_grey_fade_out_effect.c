/* DATA-OK: test fixtures, not game data. The hex literals are RAM offsets of the fixture, record offsets and masks derived by hand from the asm. */
/* Equivalence test of the FUNCTIONAL `St0b_step_grey_fade_out_effect` of the st0b overlay (src/ovl/st0b/effects_and_shots.c; the C symbol of the PC build is st0b__St0b_step_grey_fade_out_effect): the per-frame step of an effect record
 * of the 0x48-byte pool (Pool_class80_records). The expectation comes from the original asm, read instruction by instruction (St0b_step_grey_fade_out_effect.s of the matching build's split, 144 bytes):
 *   - byte 9 = lbu 9 + 1 (wraps at 0x100), a = (lbu 0xA - 1) & 0xFF, byte 0xA = the low byte of that;
 *   - a == 0: Pool_release_small_effect(rec) (the pool's free: the record's bit goes into the pending word of its bank, masked by the bank's in-use word, byte 0 = 0), and nothing else;
 *   - else: if byte 3 == 4, byte 9 is loaded again (the incremented value) and halfwords 0x28 and 0x18 = (byte 9 + 0xC) << 6, truncated to 16 bits;
 *     then word 0x40 = (a << 19) | (a << 11) | 0x02000000 | (a << 3), for every a != 0, whatever byte 3 is.
 *
 * Expectations. (1) By construction (neither the C nor the model): for a record whose byte 0xA is 1, the record's byte 0 is 0 and the pending word of its bank is (old | bit) & in-use word, with the
 * bit 0x80000000 >> (index & 31); for any other byte 0xA the pool's pending words and the record's byte 0 are as before. (2) `sp_model()`: the asm on a shadow of the image; after the call the whole of
 * ps1ram and the scratchpad must equal the model's. Model-only controls (each must differ from the asm model on at least three cases): byte 9 not incremented before the size, the shift 5, the kind test
 * inverted, byte 0xA not masked, the OR of 0x02000000 dropped, only the 0x18 store, only the 0x28 store, the size + 0xD, the word shifted by 18 instead of 19, no free, the free without the in-use mask,
 * the word also written for a == 0. */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void st0b__St0b_step_grey_fade_out_effect(void *fx);

#define POOL_OFF 0x000A3B40u /* Pool_class80_records: 64 records of 0x48 bytes */
#define BITS_OFF 0x00098838u /* Pool_class80_in_use: two in-use words */
#define PEND_OFF 0x000988C8u /* Pool_class80_pending: two pending words */
#define REC 0x48u
#define NREC 64u
#define NFLAW 12

static u8 keep_ram[PS1_RAM_SIZE], exp_ram[PS1_RAM_SIZE];
static u8 keep_scr[PS1_SCRATCH_SIZE];

static u32 rd32(const u8 *p) { u32 v; memcpy(&v, p, 4); return v; }
static void wr32(u8 *p, u32 v) { memcpy(p, &v, 4); }
static void wr16(u8 *p, u16 v) { memcpy(p, &v, 2); }

/* the asm on the image; flaw 0 is the asm, 1.. the model-only controls */
static void sp_model(u8 *img, u32 off, unsigned flaw) {
    u8 *e = img + off;
    u32 a, v;

    /* PS1-layout: the effect record's bytes 3, 9, 0xA, halfwords 0x18, 0x28, word 0x40 */
    e[9] = (u8)(e[9] + 1);
    v = (u32)e[0xA] - 1;
    a = flaw == 4 ? v : (v & 0xFFu);
    e[0xA] = (u8)v;
    if (a == 0) {
        if (flaw == 10)
            return;
        {
            u32 index = (off - POOL_OFF) / REC, bank_off = (off - POOL_OFF) / 2304u * 4u;
            u32 bits = rd32(img + PEND_OFF + bank_off) | ((1u << 31) >> (index & 0x1F));

            wr32(img + PEND_OFF + bank_off, flaw == 11 ? bits : (bits & rd32(img + BITS_OFF + bank_off)));
            e[0] = 0; /* PS1-layout */
        }
        if (flaw == 12)
            wr32(e + 0x40, /* PS1-layout */ (a << 19) | (a << 11) | 0x02000000u | (a << 3));
        return;
    }
    /* PS1-layout: e[3] kind, e[9] count, +0x18/+0x28 sizes, +0x40 word */
    if (flaw == 3 ? e[3] != 4 : e[3] == 4) {
        u32 size = ((u32)(flaw == 1 ? (u8)(e[9] - 1) : e[9]) + (flaw == 8 ? 0xDu : 0xCu)) << (flaw == 2 ? 5 : 6); /* PS1-layout */

        if (flaw != 6)
            wr16(e + 0x28, (u16)size); /* PS1-layout */
        if (flaw != 7)
            wr16(e + 0x18, (u16)size); /* PS1-layout */
    }
    /* PS1-layout: the record's word at +0x40 */
    wr32(e + 0x40, (a << (flaw == 9 ? 18 : 19)) | (a << 11) | (flaw == 5 ? 0u : 0x02000000u) | (a << 3));
}

static int run_case(const char *what, u32 seed, u32 k, u8 f3, u8 f9, u8 fa, unsigned seen[NFLAW + 1]) {
    static u8 alt_ram[PS1_RAM_SIZE];
    u32 j, s = seed * 2654435761u + 12345u, off = POOL_OFF + k * REC, pend, bit, inuse;
    int ok = 1;
    unsigned f;

    for (j = 0; j < PS1_RAM_SIZE; j++) /* whole image: a pattern */
        ps1ram[j] = (u8)((j * 131u + 7u + seed) >> 3);
    for (j = 0; j < 0x10; j++) { /* the pool's words: random bits */
        s = s * 1664525u + 1013904223u;
        ps1ram[BITS_OFF + j] = (u8)(s >> 16);
        s = s * 1664525u + 1013904223u;
        ps1ram[PEND_OFF + j] = (u8)(s >> 16);
    }
    for (j = 0; j < REC; j++) {
        s = s * 1664525u + 1013904223u;
        ps1ram[off + j] = (u8)(s >> 16);
    }
    ps1ram[off + 3] = f3;
    ps1ram[off + 9] = f9;
    ps1ram[off + 0xA] = fa;
    memcpy(keep_ram, ps1ram, PS1_RAM_SIZE);
    memset(g_scratch, 0x6B, PS1_SCRATCH_SIZE);
    memcpy(keep_scr, g_scratch, PS1_SCRATCH_SIZE);

    memcpy(exp_ram, keep_ram, PS1_RAM_SIZE);
    sp_model(exp_ram, off, 0);

    st0b__St0b_step_grey_fade_out_effect(ps1ram + off);

    if (memcmp(ps1ram, exp_ram, PS1_RAM_SIZE) != 0) {
        for (j = 0; j < PS1_RAM_SIZE; j++)
            if (ps1ram[j] != exp_ram[j]) {
                fprintf(stderr, "st0b St0b_step_grey_fade_out_effect (%s, seed %u, rec %u f3 %02X f9 %02X fa %02X): first difference at ram 0x%X: got 0x%02X, want 0x%02X\n", what, seed, k, f3, f9, fa, j, ps1ram[j], exp_ram[j]);
                break;
            }
        ok = 0;
    }
    if (memcmp(keep_scr, g_scratch, PS1_SCRATCH_SIZE) != 0) {
        fprintf(stderr, "st0b St0b_step_grey_fade_out_effect (%s): a scratchpad store\n", what);
        ok = 0;
    }

    /* (1) by construction, on the C's result */
    bit = (1u << 31) >> (k & 0x1F);
    pend = rd32(keep_ram + PEND_OFF + (k / 32) * 4);
    inuse = rd32(keep_ram + BITS_OFF + (k / 32) * 4);
    if (fa == 1) {
        if (ps1ram[off] != 0 || rd32(ps1ram + PEND_OFF + (k / 32) * 4) != ((pend | bit) & inuse)) {
            fprintf(stderr, "st0b St0b_step_grey_fade_out_effect (%s, seed %u): by construction: the free of rec %u: byte 0 %02X, pending %08X want %08X\n", what, seed, k, ps1ram[off], rd32(ps1ram + PEND_OFF + (k / 32) * 4),
                    (pend | bit) & inuse);
            ok = 0;
        }
    } else if (ps1ram[off] != keep_ram[off] || rd32(ps1ram + PEND_OFF) != rd32(keep_ram + PEND_OFF) || rd32(ps1ram + PEND_OFF + 4) != rd32(keep_ram + PEND_OFF + 4)) {
        fprintf(stderr, "st0b St0b_step_grey_fade_out_effect (%s, seed %u): by construction: a free without byte 0xA reaching 0\n", what, seed);
        ok = 0;
    }

    if (seen)
        for (f = 1; f <= NFLAW; f++) {
            memcpy(alt_ram, keep_ram, PS1_RAM_SIZE);
            sp_model(alt_ram, off, f);
            if (memcmp(alt_ram, exp_ram, PS1_RAM_SIZE) != 0)
                seen[f]++;
        }
    return ok;
}

void functest_st0b_St0b_step_grey_fade_out_effect(void) {
    u8 *old_ram = malloc(PS1_RAM_SIZE);
    u8 old_scr[PS1_SCRATCH_SIZE];
    unsigned i, f, seen[NFLAW + 1] = {0};
    u32 s = 0x3C6EF372u;

    FT_CHECK(old_ram != NULL);
    memcpy(old_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(old_scr, g_scratch, PS1_SCRATCH_SIZE);
    for (i = 0; i < 1200; i++) {
        u32 seed, k;
        u8 f3, f9, fa;
        char name[32];

#define NEXT() (s = s * 1664525u + 1013904223u, s >> 8)
        seed = NEXT();
        k = NEXT() % NREC;
        f3 = (NEXT() & 1u) ? 4 : (u8)NEXT();
        f9 = (NEXT() % 6u == 0) ? (u8)(0xF4u + NEXT() % 12u) : (u8)NEXT(); /* some wrap past 0xFF */
        switch (NEXT() % 6u) {
        case 0: fa = 1; break;
        case 1: fa = 0; break; /* wraps to 0xFF */
        case 2: fa = 2; break;
        default: fa = (u8)NEXT(); break;
        }
#undef NEXT
        snprintf(name, sizeof name, "random %u", i);
        FT_CHECK(run_case(name, seed, k, f3, f9, fa, seen));
    }
    for (f = 1; f <= NFLAW; f++) {
        if (seen[f] < 3)
            fprintf(stderr, "st0b St0b_step_grey_fade_out_effect: the model-only control %u differs from the asm on %u cases\n", f, seen[f]);
        FT_CHECK(seen[f] >= 3);
    }
    memcpy(ps1ram, old_ram, PS1_RAM_SIZE);
    memcpy(g_scratch, old_scr, PS1_SCRATCH_SIZE);
    free(old_ram);
}
