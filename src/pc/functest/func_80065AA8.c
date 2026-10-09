/* DATA-OK: test file, not game data (addresses, widths and seeded synthetic bytes only). */
/* Equivalence test of the FUNCTIONAL `func_80065AA8` (src/main/game_80064060.c; asm: asm/us/main/nonmatchings/game_80064060/func_80065AA8.s, 864 bytes): the load's
 * unpacker, which copies fields of the loaded save image (the areas 0x800B5ED8..0x800B5FB7 and 0x800B7AB0..0x800B7AD2) into Game_work (0x800C1B1C..0x800C1B8D, the
 * stage Game_stage 0x800C1B60 among them) and the bytes at 0x800C356A..0x800C3570 (m7-card-t9a). The expectation is the asm read instruction by instruction, as the
 * table COPY below (destination, source, width, in the asm's store order; the loads are grouped by the original's scheduler and read other words only, so only the end
 * state matters) and these steps after the copies, in the asm's order:
 *   - the word at 0x800B5F90 is stored at 0x800C1B74, then its low halfword is stored 0 (0x800C1B74 := 0xHHHH0000);
 *   - the byte at 0x800C1B76 (the third byte of that word) is zeroed when it is >= 0x18 (unsigned), the byte at 0x800C1B77 (the fourth) when it is >= 6;
 *   - the eight bytes at 0x800B5F70 are copied to 0x800C3560 (lwl/lwr/swl/swr pairs: at aligned addresses two words);
 *   - 0x800C3570 := 2, 0x800C356D := 0.
 * Parts: (1) seeded worlds: ps1ram filled with a formula/seeded pattern, the function run, ALL of ps1ram compared with the model's image (so a store anywhere else
 * shows); (2) the two thresholds on the third and fourth byte of the 0x800B5F90 word at every byte value (0..255 each, the other one fixed), the model gives the
 * result; (3) controls: the model is compared with seven flawed models (a wrong source, a missing store, a wrong threshold, a store of the wrong width, the
 * stage not stored, 0x800C3570 not set, a swapped pair of sources) over the worlds of part 1: each must differ from the C there.
 * Counters: > 400 worlds, 512 threshold cases. */
#include "functest.h"

#include <stdio.h>
#include <string.h>

#include "common.h"
#include "memmap.h"
#include "runtime.h"

void func_80065AA8(void);

typedef struct {
    u32 dst, src;
    unsigned w; /* 1, 2 or 4 bytes */
} Copy;

/* the asm's stores in order; the stage byte (0x800C1B60) is stored with 0x800C356E from 0x800B5F44 */
static const Copy COPY[] = {
    {0x800C1B20, 0x800B5ED8, 4}, {0x800C1B24, 0x800B5EDC, 4}, {0x800C1B28, 0x800B5EE0, 2}, {0x800C1B2A, 0x800B5EE2, 2},
    {0x800C1B1C, 0x800B5F30, 4}, {0x800C1B2C, 0x800B5F34, 4}, {0x800C1B30, 0x800B5F38, 4}, {0x800C1B34, 0x800B5F3C, 4},
    {0x800C1B38, 0x800B7AB0, 4}, {0x800C1B3C, 0x800B7AB4, 4}, {0x800C1B40, 0x800B7AB8, 4}, {0x800C1B44, 0x800B7ABC, 4},
    {0x800C1B48, 0x800B7AC0, 4}, {0x800C1B4C, 0x800B7AC4, 4}, {0x800C1B50, 0x800B7AC8, 2}, {0x800C1B52, 0x800B7ACA, 2},
    {0x800C1B54, 0x800B7ACC, 2}, {0x800C1B56, 0x800B7ACE, 2}, {0x800C1B58, 0x800B7AD0, 2}, {0x800C1B5A, 0x800B7AD2, 2},
    {0x800C1B5C, 0x800B5F40, 4},
    {0x800C356E, 0x800B5F44, 1}, {0x800C1B60, 0x800B5F44, 1}, {0x800C356F, 0x800B5F45, 1}, {0x800C1B61, 0x800B5F45, 1},
    {0x800C1B62, 0x800B5F46, 1}, {0x800C1B63, 0x800B5F47, 1}, {0x800C1B70, 0x800B5F80, 2},
    {0x800C1B88, 0x800B5FB4, 1}, {0x800C1B89, 0x800B5FB5, 1}, {0x800C1B8A, 0x800B5FB6, 1}, {0x800C1B8B, 0x800B5FB7, 1},
    {0x800C1B8C, 0x800B5FB0, 1}, {0x800C1B8D, 0x800B5FB1, 1}, {0x800C1B72, 0x800B5F82, 2},
    {0x800C1B74, 0x800B5F90, 4},
    {0x800C1B64, 0x800B5F48, 1}, {0x800C1B65, 0x800B5F49, 1}, {0x800C1B66, 0x800B5F4A, 1}, {0x800C1B68, 0x800B5F4C, 1},
    {0x800C1B69, 0x800B5F4D, 1}, {0x800C1B6A, 0x800B5F4E, 1}, {0x800C1B6B, 0x800B5F4F, 1}, {0x800C356A, 0x800B5F78, 2},
};
#define NCOPY (sizeof(COPY) / sizeof(COPY[0]))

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

/* the model; `flaw` 0 = faithful, 1..7 = a defect (the controls) */
static void model(u8 *m, unsigned flaw) {
    size_t i;
    u32 src;
    u8 lo3, lo4;

    for (i = 0; i < NCOPY; i++) {
        unsigned w = COPY[i].w;
        src = COPY[i].src;
        if (flaw == 1 && COPY[i].dst == 0x800C1B40) {
            src = 0x800B7AB4; /* a wrong source */
        }
        if (flaw == 2 && COPY[i].dst == 0x800C1B5C) {
            continue; /* a missing store */
        }
        if (flaw == 4 && COPY[i].dst == 0x800C1B50) {
            w = 1; /* a store of the wrong width */
        }
        if (flaw == 5 && COPY[i].dst == 0x800C1B60) {
            continue; /* the stage not stored */
        }
        if (flaw == 7 && COPY[i].dst == 0x800C1B24) {
            src = 0x800B5ED8; /* the first two words read from the same source */
        }
        memmove(m + A(COPY[i].dst), m + A(src), w);
    }
    /* the halfword store of 0 over the low half of the word at 0x800C1B74 */
    m[A(0x800C1B74)] = 0;
    m[A(0x800C1B75)] = 0;
    lo3 = m[A(0x800C1B76)];
    lo4 = m[A(0x800C1B77)];
    if (lo3 >= (flaw == 3 ? 0x19 : 0x18)) {
        m[A(0x800C1B76)] = 0;
    }
    if (lo4 >= 6) {
        m[A(0x800C1B77)] = 0;
    }
    memmove(m + A(0x800C3560), m + A(0x800B5F70), 8);
    if (flaw != 6) {
        m[A(0x800C3570)] = 2;
    }
    m[A(0x800C356D)] = 0;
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
    func_80065AA8();
    if (memcmp(ps1ram, want, PS1_RAM_SIZE) != 0) {
        size_t i;
        for (i = 0; i < PS1_RAM_SIZE; i++) {
            if (ps1ram[i] != want[i]) {
                fprintf(stderr, "func_80065AA8: first difference at 0x%08lX: C 0x%02X model 0x%02X\n", 0x80000000ul + (unsigned long)i, ps1ram[i], want[i]);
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

void functest_func_80065AA8(void) {
    u32 seed, v, w;
    unsigned f;

    for (seed = 1; seed <= 400; seed++) {
        fill_world(seed, seed % 4);
        run_world();
    }
    /* the thresholds: the third and fourth byte of the word at 0x800B5F90 at every value, the other one fixed (both low and high) */
    for (v = 0; v < 256; v++) {
        for (w = 0; w < 2; w++) {
            u32 other = w ? 0x03 : 0x20;
            fill_world(1000u + v, 0);
            if (w == 0) {
                world[A(0x800B5F90) + 2] = (u8)v;
                world[A(0x800B5F90) + 3] = (u8)other;
            } else {
                world[A(0x800B5F90) + 2] = (u8)other;
                world[A(0x800B5F90) + 3] = (u8)v;
            }
            run_world();
            c_thr++;
            /* by construction: the byte is kept below its threshold, zeroed at or above it */
            {
                u8 got3 = ps1ram[A(0x800C1B76)], got4 = ps1ram[A(0x800C1B77)];
                u8 in3 = world[A(0x800B5F90) + 2], in4 = world[A(0x800B5F90) + 3];
                FT_CHECK(got3 == (in3 >= 0x18 ? 0 : in3));
                FT_CHECK(got4 == (in4 >= 6 ? 0 : in4));
            }
        }
    }
    FT_CHECK(c_world > 400);
    FT_CHECK(c_thr == 512);
    for (f = 1; f <= FLAW_N; f++) {
        if (differ[f] == 0) {
            fprintf(stderr, "func_80065AA8: flawed model %u was not rejected\n", f);
        }
        FT_CHECK(differ[f] > 0);
    }
    printf("func_80065AA8: %u worlds, %u threshold cases, flawed models rejected\n", c_world, c_thr);
}
