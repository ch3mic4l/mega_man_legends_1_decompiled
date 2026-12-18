/* Equivalence test of `Stg_spawn_effect_rows` of the st00 overlay (MATCHING since m7-farmperm3) (src/ovl/st00/text_80111718.c; the C symbol of the PC build is st00__Stg_spawn_effect_rows):
 * the effect burst that `St00_spawn_effect_rows_twice_then_advance` runs every fourth call. The expectation comes from the original asm, read instruction by instruction
 * (Stg_spawn_effect_rows.s of the matching build's split):
 *
 *   - the loop counter i (a halfword, 0..0x17) takes a record from `Pool_take_small_effect` (the pool of 64 records of 0x48 bytes at Pool_class80_records, in-use
 *     bits Pool_class80_in_use[0..1], bit 31 - n = slot n of the bank) each pass; a missing record (v0 == 0) skips the pass before any rand() call;
 *   - a record gets byte 0 = 3, byte 2 = 4, byte 0xC = 4, byte 0xD = 1, byte 3 = 0, then (i < 12): rand A -> halfword 0x20 = lhu(a + 0x20) +
 *     ((A & 0xF) - 0x40) - 7 and rand B -> byte 0xE = 7 - (B & 0xF); (i >= 12): halfword 0x20 = lhu(a + 0x20) + (A & 0xF) + 0x40 - 7 and byte
 *     0xE = (B & 7) + 8 (the byte is stored in the delay slot of the next jal rand);
 *   - rand C -> halfword 0x1C = lhu(a + 0x1C) + (i % 12) * 64 + 0x40 + (C & 0x3F) - 0x180 - 0x1F (the sign shift is the multiply-by-reciprocal
 *     0x2AAAAAAB, i.e. i / 12); halfword 0x1E = lhu(a + 0x1E); words 0x14 = 0x3D48002E and 0x18 = 0x2E403028; byte 0x22 = D_8011CDCC[0]; byte 0x23 = 0;
 *   - rand D -> halfword 0x24 = (D & 7) + 0x1D; byte 8 = 0; rand E -> byte 9 = D_8011CDCC[2] + (E & 3); byte 0xA = 0 (stored before the add).
 *
 * The allocator (Pool_take_small_effect, asm read too) takes the first clear bit, bank 0 bit 31 first, sets it and stores 0 at halfword 2, words 4, 8,
 * 0xC and 0x10, then byte 6 = 3. Two independent expectations per call: (1) by construction: the number of records taken is min(24, free
 * slots), they are the first free slots in order, the bits of exactly those are set, and for each taken record (index i by order) the fields stay in
 * the ranges the formulas allow (for i < 12 f20 within -0x47..-0x38 of the effect's, f0E within 7-15..7; for i >= 12 f20 within +0x39..+0x48, f0E
 * 8..15; f1C within the slot's column plus 0..0x3F), the constants are exact, and every other byte of the pool keeps its sentinel; (2)
 * `asm_model()`, the asm's passes over a shadow copy of the pool, drawing the random numbers from a second generator seeded alike, in the asm's
 * order. Neither calls the C. The pool, the bits and the byte table D_8011CDCC are synthetic data in `ps1ram` at the symbols' offsets. */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"
#include "kernel.h"

#include <stdio.h>
#include <string.h>

void st00__Stg_spawn_effect_rows(void *a);

#define POOL_OFF 0x000A3B40u /* the data symbol Pool_class80_records: 64 records of 0x48 bytes */
#define BITS_OFF 0x00098838u /* Pool_class80_in_use: two in-use words */
#define TBL_OFF 0x0011CDCCu  /* D_8011CDCC: the byte table (the overlay window, as the symbol maps it) */
#define EFF_OFF 0x001F0000u  /* the effect record `a`, outside any of these */
#define REC 0x48u
#define NREC 64u
#define TAIL 8 /* draws compared after the call: pins the generator's state */

static u8 shadow[NREC * REC];

static u32 rd32(const u8 *p) {
    u32 v;
    memcpy(&v, p, 4);
    return v;
}
static void wr32(u8 *p, u32 v) {
    memcpy(p, &v, 4);
}
static u16 rd16(const u8 *p) {
    u16 v;
    memcpy(&v, p, 2);
    return v;
}
static void wr16(u8 *p, u16 v) {
    memcpy(p, &v, 2);
}

static u8 sentinel(u32 k) {
    return (u8)(0xA5u ^ (k * 0x2Fu) ^ (k >> 8));
}

static u8 *pool(void) {
    return ps1ram + POOL_OFF;
}

static void fill_pool(void) {
    u32 k;
    for (k = 0; k < NREC * REC; k++)
        pool()[k] = sentinel(k);
}

/* the asm of Pool_take_small_effect on the shadow image: bits[] are the two in-use words; returns the slot's offset or -1 */
static int asm_alloc(u8 *img, u32 bits[2]) {
    u32 bank, i;
    for (bank = 0; bank < 2; bank++)
        for (i = 0; i < 32; i++) {
            if ((int)(bits[bank] << i) >= 0) { /* bltz on the shifted word: bit 31 - i clear */
                u32 off = (i + (bank << 5)) * REC;
                bits[bank] |= (1u << 31) >> i;
                wr16(img + off + 2, 0);
                wr32(img + off + 4, 0);
                wr32(img + off + 0xC, 0);
                wr32(img + off + 8, 0);
                img[off + 6] = 3;
                wr32(img + off + 0x10, 0);
                return (int)off;
            }
        }
    return -1;
}

/* the asm of Stg_spawn_effect_rows; `rnd` draws from the generator seeded alike. Returns the number of records taken. */
static int asm_model(u8 *img, u32 bits[2], const u8 *eff, const u8 *tbl, int (*rnd)(void)) {
    int i, n = 0;
    for (i = 0; i < 0x18; i++) {
        int off = asm_alloc(img, bits);
        u8 *e;
        u32 A, B, C, D, E;
        if (off < 0)
            continue;
        n++;
        e = img + off;
        e[0] = 3; /* PS1-layout */
        e[2] = 4; /* PS1-layout */
        e[0xC] = 4; /* PS1-layout */
        e[0xD] = 1; /* PS1-layout */
        e[3] = 0; /* PS1-layout */
        if (i < 12) {
            A = (u32)rnd();
            wr16(e + 0x20 /* PS1-layout */, (u16)(rd16(eff + 0x20) + ((A & 0xF) - 0x40) - 7)); /* PS1-layout */
            B = (u32)rnd();
            e[0xE] = (u8)(7 - (B & 0xF)); /* PS1-layout */
        } else {
            A = (u32)rnd();
            wr16(e + 0x20 /* PS1-layout */, (u16)(rd16(eff + 0x20) + (A & 0xF) + 0x40 - 7)); /* PS1-layout */
            B = (u32)rnd();
            e[0xE] = (u8)((B & 7) + 8); /* PS1-layout */
        }
        C = (u32)rnd();
        wr16(e + 0x1C /* PS1-layout */, (u16)(rd16(eff + 0x1C) + (u32)(i % 12) * 64 + 0x40 + (C & 0x3F) - 0x180 - 0x1F)); /* PS1-layout */
        wr16(e + 0x1E /* PS1-layout */, rd16(eff + 0x1E)); /* PS1-layout */
        wr32(e + 0x14, 0x3D48002Eu); /* PS1-layout */
        wr32(e + 0x18, 0x2E403028u); /* PS1-layout */
        e[0x22] = tbl[0]; /* PS1-layout */
        e[0x23] = 0; /* PS1-layout */
        D = (u32)rnd();
        wr16(e + 0x24, (u16)((D & 7) + 0x1D)); /* PS1-layout */
        e[8] = 0; /* PS1-layout */
        E = (u32)rnd();
        e[0xA] = 0; /* PS1-layout */
        e[9] = (u8)(tbl[2] + (E & 3)); /* PS1-layout */
    }
    return n;
}

static int model_rnd(void) {
    int value = psyq_rand();
    return value;
}

static void run_case(const char *what, u32 seed, u32 b0, u32 b1, u16 x, u16 y, u16 z, u8 t0, u8 t2) {
    u8 *eff = ps1ram + EFF_OFF;
    u32 bits[2];
    u32 free_slots = 0, k, n_model, taken = 0, order = 0;
    int ok;
    u32 got0, got1;
    int tail_model[TAIL], tail_got[TAIL];

    fill_pool();
    memset(eff, 0x5A, 0x40);
    wr16(eff + 0x1C, x); /* PS1-layout */
    wr16(eff + 0x1E, y); /* PS1-layout */
    wr16(eff + 0x20, z); /* PS1-layout */
    ps1ram[TBL_OFF] = t0;
    ps1ram[TBL_OFF + 1] = 0x77;
    ps1ram[TBL_OFF + 2] = t2;
    wr32(ps1ram + BITS_OFF, b0);
    wr32(ps1ram + BITS_OFF + 4, b1);
    memcpy(shadow, pool(), sizeof(shadow));
    bits[0] = b0;
    bits[1] = b1;
    for (k = 0; k < 64; k++)
        if (!(((k < 32 ? b0 : b1) >> (31 - (k & 31))) & 1))
            free_slots++;

    /* (2) the asm model first (it needs its own copy of the generator's sequence) */
    psyq_srand(seed);
    n_model = (u32)asm_model(shadow, bits, eff, ps1ram + TBL_OFF, model_rnd);
    for (k = 0; k < TAIL; k++)
        tail_model[k] = psyq_rand();

    /* the call */
    psyq_srand(seed);
    st00__Stg_spawn_effect_rows(eff);
    for (k = 0; k < TAIL; k++)
        tail_got[k] = psyq_rand();

    /* the generator's state after the call: the draws that follow are the model's (no draw for a pass whose allocation fails) */
    if (memcmp(tail_got, tail_model, sizeof(tail_got)) != 0)
        fprintf(stderr, "st00 Stg_spawn_effect_rows (%s, seed %u): the generator's state after the call differs (next draw 0x%X, want 0x%X)\n", what, seed,
                (unsigned)tail_got[0], (unsigned)tail_model[0]);
    FT_CHECK(memcmp(tail_got, tail_model, sizeof(tail_got)) == 0);

    ok = memcmp(pool(), shadow, sizeof(shadow)) == 0;
    if (!ok) {
        for (k = 0; k < sizeof(shadow); k++)
            if (pool()[k] != shadow[k]) {
                fprintf(stderr, "st00 Stg_spawn_effect_rows (%s, seed %u): the asm's passes: first difference at pool offset 0x%X (slot %u +0x%X): got 0x%02X, want 0x%02X\n",
                        what, seed, k, k / REC, k % REC, pool()[k], shadow[k]);
                break;
            }
    }
    FT_CHECK(ok);

    got0 = rd32(ps1ram + BITS_OFF);
    got1 = rd32(ps1ram + BITS_OFF + 4);
    FT_CHECK(got0 == bits[0] && got1 == bits[1]);

    /* the effect record is read only */
    ok = 1;
    for (k = 0; k < 0x40; k++) {
        u8 want = 0x5A;
        if (k == 0x1C) want = (u8)x;
        else if (k == 0x1D) want = (u8)(x >> 8);
        else if (k == 0x1E) want = (u8)y;
        else if (k == 0x1F) want = (u8)(y >> 8);
        else if (k == 0x20) want = (u8)z;
        else if (k == 0x21) want = (u8)(z >> 8);
        if (eff[k] != want)
            ok = 0;
    }
    FT_CHECK(ok);

    /* (1) by construction */
    FT_CHECK(n_model == (free_slots < 24 ? free_slots : 24));
    ok = 1;
    for (k = 0; k < NREC; k++) {
        const u8 *r = pool() + k * REC;
        int fresh = r[0] == 3 && r[2] == 4 && r[0xC] == 4 && r[0xD] == 1 && rd32(r + 0x14) == 0x3D48002Eu && rd32(r + 0x18) == 0x2E403028u; /* PS1-layout */
        int was_free = !((((k < 32 ? b0 : b1) >> (31 - (k & 31))) & 1));
        int used_now = (((k < 32 ? got0 : got1) >> (31 - (k & 31))) & 1);
        if (was_free && used_now) {
            /* a taken record, the order-th taken: the first free slots in order */
            u32 i = order;
            s32 dz = (s32)(u16)(rd16(r + 0x20) - z); /* PS1-layout */
            s32 dx = (s32)(u16)(rd16(r + 0x1C) - x); /* PS1-layout */
            u32 col = (i % 12) * 64;
            u32 dxo = (col + 0x40 - 0x180 - 0x1F) & 0xFFFF; /* the offset plus a draw of 0..0x3F */
            order++;
            taken++;
            if (!fresh) ok = 0;
            if (i < 12) {
                if (!(((u16)dz) >= (u16)(-0x47) && ((u16)dz) <= (u16)(-0x38))) ok = 0;
                if (!(r[0xE] >= 0xF8 || r[0xE] <= 7)) ok = 0; /* PS1-layout */
            } else {
                if (!(dz >= 0x39 && dz <= 0x48)) ok = 0;
                if (!(r[0xE] >= 8 && r[0xE] <= 15)) ok = 0; /* PS1-layout */
            }
            if (!((((u32)dx - dxo) & 0xFFFFu) <= 0x3F)) ok = 0;
            if (rd16(r + 0x1E) != y) ok = 0; /* PS1-layout */
            if (r[0x22] != t0 || r[0x23] != 0) ok = 0; /* PS1-layout */
            if (rd16(r + 0x24) < 0x1D || rd16(r + 0x24) > 0x24) ok = 0; /* PS1-layout */
            if (r[8] != 0 || r[0xA] != 0) ok = 0; /* PS1-layout */
            if ((u8)(r[9] - t2) > 3) ok = 0; /* PS1-layout */
        } else {
            /* an untouched record (used before or not taken): all its bytes are the sentinel's */
            u32 j;
            for (j = 0; j < REC; j++)
                if (r[j] != sentinel(k * REC + j))
                    ok = 0;
        }
    }
    FT_CHECK(ok);
    FT_CHECK(taken == n_model);
}

void functest_st00_Stg_spawn_effect_rows(void) {
    static const u32 SEEDS[] = {1u, 0x1234u, 0xDEADBEEFu};
    static const struct {
        u16 x, y, z;
    } EFFS[] = {{0, 0, 0}, {0x1000, 0x2000, 0x3000}, {0xFFF0, 0x8000, 0x0010}, {0x7FFF, 0xFFFF, 0x8001}};
    unsigned s, e, k;
    u32 rng = 0x17740u;

    /* every pool free, then each count of free slots from 0 to 30 (the first slots used up) */
    for (s = 0; s < sizeof(SEEDS) / sizeof(SEEDS[0]); s++)
        for (e = 0; e < sizeof(EFFS) / sizeof(EFFS[0]); e++) {
            run_case("all free", SEEDS[s], 0, 0, EFFS[e].x, EFFS[e].y, EFFS[e].z, 0x11, 0x20);
            run_case("table high", SEEDS[s], 0, 0, EFFS[e].x, EFFS[e].y, EFFS[e].z, 0xFE, 0xFE);
        }
    for (k = 0; k <= 64; k++) {
        /* the first (64 - k) slots used: bank 0 fills from bit 31 down */
        u32 used = 64 - k;
        u32 b0 = used >= 32 ? 0xFFFFFFFFu : (used == 0 ? 0u : (0xFFFFFFFFu << (32 - used)));
        u32 b1 = used <= 32 ? 0u : (used >= 64 ? 0xFFFFFFFFu : (0xFFFFFFFFu << (32 - (used - 32))));
        run_case("tail free", 7u + k, b0, b1, 0x0123, 0x4567, 0x89AB, 0x33, 0x44);
    }
    /* scattered bits, including the last slot of bank 0 and the first of bank 1 */
    for (k = 0; k < 80; k++) {
        u32 b0, b1;
        rng ^= rng << 13;
        rng ^= rng >> 17;
        rng ^= rng << 5;
        b0 = rng;
        rng ^= rng << 13;
        rng ^= rng >> 17;
        rng ^= rng << 5;
        b1 = rng;
        run_case("scattered", rng, b0, b1, (u16)(rng >> 3), (u16)(rng >> 11), (u16)(rng >> 5), (u8)rng, (u8)(rng >> 8));
    }
    run_case("bank 0 full", 3u, 0xFFFFFFFFu, 0x00FFFFFFu, 0x10, 0x20, 0x30, 1, 2);
    run_case("bank 0 hole at 31", 3u, 0xFFFFFFFEu, 0xFFFFFFFFu, 0x10, 0x20, 0x30, 1, 2);
    run_case("bank 1 hole at 0", 3u, 0xFFFFFFFFu, 0x7FFFFFFFu, 0x10, 0x20, 0x30, 1, 2);
    run_case("all used", 3u, 0xFFFFFFFFu, 0xFFFFFFFFu, 0x10, 0x20, 0x30, 1, 2);

    memset(pool(), 0, NREC * REC);
    wr32(ps1ram + BITS_OFF, 0);
    wr32(ps1ram + BITS_OFF + 4, 0);
}
