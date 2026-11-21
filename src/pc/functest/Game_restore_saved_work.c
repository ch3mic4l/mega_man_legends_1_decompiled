/* DATA-OK: test file, not game data (addresses, widths and seeded synthetic bytes only). */
/* Equivalence test of `Game_restore_saved_work` (MATCHING since m7-swfix23) (src/main/game_80064060.c; asm: asm/us/main/nonmatchings/game_80064060/Game_restore_saved_work.s, 864 bytes): the load's
 * unpacker, which copies fields of the loaded save image (the areas 0x000B5ED8..0x000B5FB7 and 0x000B7AB0..0x000B7AD2) into Game_work (0x000C1B1C..0x000C1B8D, the
 * stage Game_stage 0x000C1B60 among them) and the bytes at 0x000C356A..0x000C3570 (m7-card-t9a). The expectation is the asm's every data load and store, in the asm's
 * order, on an image of ps1ram (`model`: the helpers ld8/ld16/ld32 and st8/st16/st32 and one temporary per register the asm uses, no memmove and no table):
 *   - group 1, loads: 0x000B5ED8 w, 0x000B5EDC w, 0x000B5EE0 h, 0x000B5EE2 h, 0x000B5F30..0x000B5F3C (4 w), 0x000B7AB0..0x000B7AC4 (6 w), 0x000B7AC8/CA/CC h;
 *     stores: 0x000C1B20 w, 0x000C1B24 w, 0x000C1B28 h, 0x000C1B2A h, 0x000C1B1C w, 0x000C1B2C..0x000C1B34 (3 w), 0x000C1B38..0x000C1B4C (6 w), 0x000C1B50/52/54 h;
 *   - group 2, loads: 0x000B7ACE/D0/D2 h, 0x000B5F40 w, 0x000B5F44..47 (4 bytes), 0x000B5F80 h, 0x000B5FB4..B7, B0, B1 (6 bytes), 0x000B5F82 h; stores: 0x000C1B56/58/5A h,
 *     0x000C1B5C w, then the byte at 0x000B5F44 stored twice (0x000C356E, Game_stage 0x000C1B60: one load, two stores), the byte at 0x000B5F45 twice (0x000C356F, 0x000C1B61),
 *     0x000C1B62, 0x000C1B63, 0x000C1B70 h, 0x000C1B88..8B, 0x000C1B8C, 0x000C1B8D (bytes), 0x000C1B72 h;
 *   - the word at 0x000B5F90 is loaded and stored at 0x000C1B74; the byte at 0x000C1B76 (the third byte of that word) is loaded NEXT, then the halfword 0 is stored at
 *     0x000C1B74, then the loaded byte is compared (>= 0x18, unsigned) and 0x000C1B76 zeroed; only then the byte at 0x000C1B77 (the fourth) is loaded and zeroed when >= 6;
 *   - the eight bytes at 0x000B5F70 are loaded (lwl/lwr pairs: at these aligned addresses two words, both loaded before either is stored) and stored at 0x000C3560;
 *   - group 3, loads: 0x000B5F48, 49, 4A, 4C, 4D, 4E, 4F (bytes), 0x000B5F78 h; stores: 0x000C3570 := 2, 0x000C356D := 0, then 0x000C1B64, 65, 66, 68, 69, 6A, 6B (bytes),
 *     0x000C356A h.
 * Parts: (1) seeded worlds: ps1ram filled with a formula/seeded pattern, the function run, ALL of ps1ram compared with the model's image (so a store anywhere else
 * shows); (2) the two thresholds on the third and fourth byte of the 0x000B5F90 word at every byte value (0..255 each, the other one fixed), the model gives the
 * result; (3) controls: the model is compared with seven flawed models (a wrong source, a missing store, a wrong threshold, a store of the wrong width, the
 * stage not stored, 0x000C3570 not set, a swapped pair of sources) over the worlds of part 1: each must differ from the C there.
 * Counters: > 400 worlds, 512 threshold cases. */
#include "functest.h"

#include <stdio.h>
#include <string.h>

#include "common.h"
#include "memmap.h"
#include "runtime.h"

void Game_restore_saved_work(void);

#define A(x) ((x) & 0x1FFFFFu)

enum { FLAW_N = 7 };

static u8 world[PS1_RAM_SIZE], want[PS1_RAM_SIZE];
static u32 rs;
static u32 rnd(void) {
    rs ^= rs << 13;
    rs ^= rs >> 17;
    rs ^= rs << 5;
    return rs;
}

/* the model's image accesses: the loads and stores of the asm, one helper per width (no alignment is assumed by the helpers; every address used is aligned) */
static u32 ld32(const u8 *m, u32 a) {
    u32 v;
    memcpy(&v, m + A(a), 4);
    return v;
}
static u32 ld16(const u8 *m, u32 a) {
    u16 v;
    memcpy(&v, m + A(a), 2);
    return v;
}
static u32 ld8(const u8 *m, u32 a) {
    return m[A(a)];
}
static void st32(u8 *m, u32 a, u32 v) {
    memcpy(m + A(a), &v, 4);
}
static void st16(u8 *m, u32 a, u32 v) {
    u16 h = (u16)v;
    memcpy(m + A(a), &h, 2);
}
static void st8(u8 *m, u32 a, u32 v) {
    m[A(a)] = (u8)v;
}

/* the model; `flaw` 0 = faithful, 1..7 = a defect (the controls). The temporaries are the asm's registers, loaded where the asm loads them. */
static void model(u8 *m, unsigned flaw) {
    u32 v0, v1, a0, a1, a2, a3, t0, t1, t2, t3, t4, t5, t6, t7, s0, s1, s2;

    /* group 1 */
    v0 = ld32(m, 0x000B5ED8);
    v1 = ld32(m, 0x000B5EDC);
    a0 = ld16(m, 0x000B5EE0);
    a1 = ld16(m, 0x000B5EE2);
    a2 = ld32(m, 0x000B5F30);
    a3 = ld32(m, 0x000B5F34);
    t0 = ld32(m, 0x000B5F38);
    t1 = ld32(m, 0x000B5F3C);
    t2 = ld32(m, 0x000B7AB0);
    t3 = ld32(m, 0x000B7AB4);
    t4 = ld32(m, 0x000B7AB8);
    t5 = ld32(m, 0x000B7ABC);
    t6 = ld32(m, 0x000B7AC0);
    t7 = ld32(m, 0x000B7AC4);
    s0 = ld16(m, 0x000B7AC8);
    s1 = ld16(m, 0x000B7ACA);
    s2 = ld16(m, 0x000B7ACC);
    if (flaw == 1) {
        t4 = ld32(m, 0x000B7AB4); /* a wrong source */
    }
    if (flaw == 7) {
        v1 = v0; /* the first two words read from the same source */
    }
    st32(m, 0x000C1B20, v0);
    st32(m, 0x000C1B24, v1);
    st16(m, 0x000C1B28, a0);
    st16(m, 0x000C1B2A, a1);
    st32(m, 0x000C1B1C, a2);
    st32(m, 0x000C1B2C, a3);
    st32(m, 0x000C1B30, t0);
    st32(m, 0x000C1B34, t1);
    st32(m, 0x000C1B38, t2);
    st32(m, 0x000C1B3C, t3);
    st32(m, 0x000C1B40, t4);
    st32(m, 0x000C1B44, t5);
    st32(m, 0x000C1B48, t6);
    st32(m, 0x000C1B4C, t7);
    if (flaw == 4) {
        st8(m, 0x000C1B50, s0); /* a store of the wrong width */
    } else {
        st16(m, 0x000C1B50, s0);
    }
    st16(m, 0x000C1B52, s1);
    st16(m, 0x000C1B54, s2);

    /* group 2 */
    a0 = ld16(m, 0x000B7ACE);
    a1 = ld16(m, 0x000B7AD0);
    a2 = ld16(m, 0x000B7AD2);
    a3 = ld32(m, 0x000B5F40);
    v0 = ld8(m, 0x000B5F44);
    v1 = ld8(m, 0x000B5F45);
    t0 = ld8(m, 0x000B5F46);
    t1 = ld8(m, 0x000B5F47);
    t2 = ld16(m, 0x000B5F80);
    t3 = ld8(m, 0x000B5FB4);
    t4 = ld8(m, 0x000B5FB5);
    t5 = ld8(m, 0x000B5FB6);
    t6 = ld8(m, 0x000B5FB7);
    t7 = ld8(m, 0x000B5FB0);
    s0 = ld8(m, 0x000B5FB1);
    s1 = ld16(m, 0x000B5F82);
    st16(m, 0x000C1B56, a0);
    st16(m, 0x000C1B58, a1);
    st16(m, 0x000C1B5A, a2);
    if (flaw != 2) {
        st32(m, 0x000C1B5C, a3); /* (flaw 2: a missing store) */
    }
    st8(m, 0x000C356E, v0);
    if (flaw != 5) {
        st8(m, 0x000C1B60, v0); /* (flaw 5: the stage not stored) */
    }
    st8(m, 0x000C356F, v1);
    st8(m, 0x000C1B61, v1);
    st8(m, 0x000C1B62, t0);
    st8(m, 0x000C1B63, t1);
    st16(m, 0x000C1B70, t2);
    st8(m, 0x000C1B88, t3);
    st8(m, 0x000C1B89, t4);
    st8(m, 0x000C1B8A, t5);
    st8(m, 0x000C1B8B, t6);
    st8(m, 0x000C1B8C, t7);
    st8(m, 0x000C1B8D, s0);
    st16(m, 0x000C1B72, s1);

    /* the word, then the counters: the third byte is loaded before the halfword store clears the low half, the fourth after the third is handled */
    v0 = ld32(m, 0x000B5F90);
    st32(m, 0x000C1B74, v0);
    v0 = ld8(m, 0x000C1B76);
    st16(m, 0x000C1B74, 0);
    if (v0 >= (flaw == 3 ? 0x19u : 0x18u)) {
        st8(m, 0x000C1B76, 0);
    }
    v0 = ld8(m, 0x000C1B77);
    if (v0 >= 6) {
        st8(m, 0x000C1B77, 0);
    }

    /* the eight-byte copy (lwl/lwr x2, swl/swr x2): both words loaded, then both stored */
    v0 = ld32(m, 0x000B5F70);
    v1 = ld32(m, 0x000B5F74);
    st32(m, 0x000C3560, v0);
    st32(m, 0x000C3564, v1);

    /* group 3 */
    v1 = ld8(m, 0x000B5F48);
    a0 = ld8(m, 0x000B5F49);
    a1 = ld8(m, 0x000B5F4A);
    a2 = ld8(m, 0x000B5F4C);
    a3 = ld8(m, 0x000B5F4D);
    t0 = ld8(m, 0x000B5F4E);
    t1 = ld8(m, 0x000B5F4F);
    t2 = ld16(m, 0x000B5F78);
    if (flaw != 6) {
        st8(m, 0x000C3570, 2);
    }
    st8(m, 0x000C356D, 0);
    st8(m, 0x000C1B64, v1);
    st8(m, 0x000C1B65, a0);
    st8(m, 0x000C1B66, a1);
    st8(m, 0x000C1B68, a2);
    st8(m, 0x000C1B69, a3);
    st8(m, 0x000C1B6A, t0);
    st8(m, 0x000C1B6B, t1);
    st16(m, 0x000C356A, t2);
}

static void fill_world(u32 seed, unsigned kind) {
    u32 i;

    rs = seed * 2654435761u + 11u;
    for (i = 0; i < PS1_RAM_SIZE; i++) {
        world[i] = kind == 0 ? (u8)rnd() : (kind == 1 ? 0x00 : (kind == 2 ? 0xFF : (u8)(i * 7 + seed)));
    }
}

static unsigned c_world, c_thr;
static unsigned differ[FLAW_N + 1];

static void run_world(void) {
    unsigned f;
    static u8 m[PS1_RAM_SIZE];

    memcpy(ps1ram, world, PS1_RAM_SIZE);
    memcpy(want, world, PS1_RAM_SIZE);
    model(want, 0);
    Game_restore_saved_work();
    if (memcmp(ps1ram, want, PS1_RAM_SIZE) != 0) {
        size_t i;
        for (i = 0; i < PS1_RAM_SIZE; i++) {
            if (ps1ram[i] != want[i]) {
                fprintf(stderr, "Game_restore_saved_work: first difference at 0x%06lX: C 0x%02X model 0x%02X\n", (unsigned long)i, ps1ram[i], want[i]);
                break;
            }
        }
        FT_CHECK(memcmp(ps1ram, want, PS1_RAM_SIZE) == 0);
    } else {
        FT_CHECK(1);
    }
    c_world++;
    for (f = 1; f <= FLAW_N; f++) {
        memcpy(m, world, PS1_RAM_SIZE);
        model(m, f);
        if (memcmp(m, want, PS1_RAM_SIZE) != 0) {
            differ[f]++;
        }
    }
}

void functest_Game_restore_saved_work(void) {
    u32 seed, v, w;
    unsigned f;

    for (seed = 1; seed <= 400; seed++) {
        fill_world(seed, seed % 4);
        run_world();
    }
    /* the thresholds: the third and fourth byte of the word at 0x000B5F90 at every value, the other one fixed (both low and high) */
    for (v = 0; v < 256; v++) {
        for (w = 0; w < 2; w++) {
            u32 other = w ? 0x03 : 0x20;
            fill_world(1000u + v, 0);
            if (w == 0) {
                world[A(0x000B5F90) + 2] = (u8)v;
                world[A(0x000B5F90) + 3] = (u8)other;
            } else {
                world[A(0x000B5F90) + 2] = (u8)other;
                world[A(0x000B5F90) + 3] = (u8)v;
            }
            run_world();
            c_thr++;
            /* by construction: the byte is kept below its threshold, zeroed at or above it */
            {
                u8 got3 = ps1ram[A(0x000C1B76)], got4 = ps1ram[A(0x000C1B77)];
                u8 in3 = world[A(0x000B5F90) + 2], in4 = world[A(0x000B5F90) + 3];
                FT_CHECK(got3 == (in3 >= 0x18 ? 0 : in3));
                FT_CHECK(got4 == (in4 >= 6 ? 0 : in4));
            }
        }
    }
    FT_CHECK(c_world > 400);
    FT_CHECK(c_thr == 512);
    for (f = 1; f <= FLAW_N; f++) {
        if (differ[f] == 0) {
            fprintf(stderr, "Game_restore_saved_work: flawed model %u was not rejected\n", f);
        }
        FT_CHECK(differ[f] > 0);
    }
    printf("Game_restore_saved_work: %u worlds, %u threshold cases, flawed models rejected\n", c_world, c_thr);
}
