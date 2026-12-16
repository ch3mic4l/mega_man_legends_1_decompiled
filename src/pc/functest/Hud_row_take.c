/* DATA-OK: test fixtures, not game data. The hex literals are RAM offsets of symbols, row offsets and field values derived by hand from the asm. */
/* Equivalence test of `Hud_row_take` (MATCHING since m7-swfix24) (src/main/game_800485E4.c; m7-card-t9zn): takes a free row of the table of three 0x24-byte rows at Hud_work + 0x48 (the rows
 * 2..4 of the HUD records). The expectation comes from the original asm (Hud_row_take.s of the matching build's split), read instruction by instruction:
 *
 *   - if Hud_rows_taken (a word) is not below 3 as an unsigned number (so also a negative one), nothing happens;
 *   - otherwise the rows are scanned in order (offset 0x48, then + 0x24, up to three): the first whose state byte (lb at Hud_work + offset) is zero is taken; no zero state: nothing happens;
 *   - the row R (offset o = 0x48 + 0x24 * i) is filled: halfword at D_800BBD90 + o = a1 and at D_800BBD92 + o = a2 (the low 16 bits of the 32-bit arguments), Hud_rows_taken + 1 (the word is
 *     read again after the scan), the state byte at Hud_work + o = 3, the byte at Hud_life_gauge_state + o = 1, the byte at Hud_life_gauge_blink + o = a3 (low 8 bits), the word at D_800BBDD0 + 0x24 * i = the 5th
 *     argument (the stack word 0x10(sp)), the word at D_800BBD98 + o = a0 (the object address). Nothing else is written.
 *
 * Two independent expectations: (1) the literal rows (numbers worked out by hand); (2) `model()`, the asm's list over a copy of the whole RAM (any stray byte anywhere is a difference), for
 * a grid (every state byte of every row from {0, 1, 3, 0x7F, 0x80, 0xFF} against the counter from {0, 1, 2, 3, 4, 0x7FFFFFFF, 0x80000000, 0xFFFFFFFF}) and a seeded random sweep. Flawed models
 * run on the same cases and **must each be rejected** at least once. */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdio.h>
#include <string.h>

void Hud_row_take(u8 *arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4);

#define ROW0 0x000BBDC0u /* Hud_work + 0x48: the first row of the table */
#define CNT 0x00098AF0u  /* Hud_rows_taken */
#define OBJ 0x00190000u  /* the object whose address a row keeps */
#define RSZ 0x24u

static u8 base[PS1_RAM_SIZE], want[PS1_RAM_SIZE];

static u32 get32(const u8 *p) {
    u32 v;
    memcpy(&v, p, 4);
    return v;
}
static void put32(u8 *p, u32 v) {
    memcpy(p, &v, 4);
}
static void put16(u8 *p, u32 v) {
    u16 h = (u16)v;
    memcpy(p, &h, 2);
}

typedef enum {
    F_NONE,
    F_NO_COUNT,     /* Hud_rows_taken not stepped */
    F_SIGNED_CMP,   /* the counter compared as a signed number */
    F_LIMIT4,       /* limit 4 instead of 3 */
    F_SCAN_FROM_1,  /* the scan starts at the second row */
    F_SCAN_TWO,     /* only two rows scanned */
    F_STATE_1,      /* the state stored as 1 */
    F_D85_ZERO,     /* the byte +0xD stored as 0 */
    F_A3_AS_A2,     /* the byte +0xC takes a2 */
    F_SWAP_HALVES,  /* the halfwords swapped */
    F_WORD10_ROW0,  /* the word +0x10 always in the first row */
    F_ADDR_LOW,     /* the object address without the segment */
    F_STATE_UNSIGNED_HI, /* a state with bit 7 set counts as free */
    F_A3_WORD,      /* the +0xC byte stored as a word */
    F_NFLAW
} Flaw;
static const char *const FLAW_NAME[F_NFLAW] = {"none", "count not stepped", "signed counter compare", "limit 4", "scan from row 1", "two rows",
                                               "state 1", "+0xD zero", "+0xC from a2", "halves swapped", "+0x10 in row 0", "address without segment",
                                               "high state free", "+0xC as word"};

/* the asm over `img` (the whole RAM) */
static void model(u8 *img, u32 a0, u32 a1, u32 a2, u32 a3, u32 a4, Flaw f) {
    u32 cnt = get32(img + CNT), i;
    int ok = f == F_SIGNED_CMP ? (s32)cnt < 3 : f == F_LIMIT4 ? cnt < 4 : cnt < 3;
    u32 first = f == F_SCAN_FROM_1 ? 1 : 0;
    u32 last = f == F_SCAN_TWO ? 2 : 3;

    if (!ok) {
        return;
    }
    for (i = first; i < last; i++) {
        u8 *row = img + ROW0 + i * RSZ;
        u8 st = row[0]; /* PS1-layout */

        if (f == F_STATE_UNSIGNED_HI ? (st == 0 || st >= 0x80) : st == 0) {
            put16(row + 0x18, f == F_SWAP_HALVES ? a2 : a1); /* PS1-layout */
            put16(row + 0x1A, f == F_SWAP_HALVES ? a1 : a2); /* PS1-layout */
            if (f != F_NO_COUNT) {
                put32(img + CNT, get32(img + CNT) + 1);
            }
            row[0] = f == F_STATE_1 ? 1 : 3; /* PS1-layout */
            row[0xD] = f == F_D85_ZERO ? 0 : 1; /* PS1-layout */
            if (f == F_A3_WORD) {
                put32(row + 0xC, a3); /* PS1-layout */
            } else {
                row[0xC] = (u8)(f == F_A3_AS_A2 ? a2 : a3); /* PS1-layout */
            }
            put32(img + ROW0 + (f == F_WORD10_ROW0 ? 0 : i * RSZ) + 0x10, a4);
            put32(row + 0x20, f == F_ADDR_LOW ? a0 - PS1_KSEG0_BASE : a0); /* PS1-layout */
            return;
        }
    }
}

static void fill_image(u32 seed) {
    u32 k, x = seed * 2654435761u + 1;

    for (k = 0; k < PS1_RAM_SIZE; k += 4) {
        x = x * 1664525u + 1013904223u;
        put32(base + k, x);
    }
}

static int rejected[F_NFLAW];

/* the C on the whole image against the model (no flaw), leaving the C's result in ps1ram */
static int one_case(const char *what, u32 a1, u32 a2, u32 a3, u32 a4, int report) {
    int ok;
    u32 a0 = PS1_KSEG0_BASE + OBJ;

    memcpy(ps1ram, base, PS1_RAM_SIZE);
    Hud_row_take(ps1ram + OBJ, (s32)a1, (s32)a2, (s32)a3, (s32)a4);
    memcpy(want, base, PS1_RAM_SIZE);
    model(want, a0, a1, a2, a3, a4, F_NONE);
    ok = memcmp(ps1ram, want, PS1_RAM_SIZE) == 0;
    if (report && !ok) {
        u32 k;

        for (k = 0; k < PS1_RAM_SIZE; k++) {
            if (ps1ram[k] != want[k]) {
                fprintf(stderr, "Hud_row_take(%s): RAM byte 0x%X: got 0x%02X want 0x%02X\n", what, (unsigned)k, ps1ram[k], want[k]);
                break;
            }
        }
    }
    return ok;
}
/* the flawed models over the windows they can change (the three rows and the counter), against the C's result of the last one_case */
static void reject_flaws(u32 a1, u32 a2, u32 a3, u32 a4) {
    int f;

    for (f = F_NONE + 1; f < F_NFLAW; f++) {
        memcpy(want + ROW0, base + ROW0, 3 * RSZ);
        memcpy(want + CNT, base + CNT, 4);
        model(want, PS1_KSEG0_BASE + OBJ, a1, a2, a3, a4, (Flaw)f);
        if (memcmp(want + ROW0, ps1ram + ROW0, 3 * RSZ) != 0 || memcmp(want + CNT, ps1ram + CNT, 4) != 0) {
            rejected[f]++;
        }
    }
}

typedef struct {
    const char *name;
    u32 cnt;
    u8 st[3];
    u32 a1, a2, a3, a4;
    int row; /* the row expected to be filled, -1 for none */
} Row;
static const Row rows[] = {
    /* all free: the first row is taken, the count 0 -> 1, a3 = 0x60, the object word 0x2C203080 at +0x10 */
    {"first row", 0, {0, 0, 0}, 0x1111, 0x2222, 0x60, 0x2C203080u, 0},
    /* the first row busy: the second */
    {"second row", 1, {3, 0, 0}, 0x1111, 0x2222, 0x60, 0x2C203080u, 1},
    /* the first two busy: the third (the word +0x10 at 0x24 * 2 + 0x58 from Hud_work) */
    {"third row", 2, {1, 0x80, 0}, 0xFFFF8001, 0x12345678, 0x1A5, 0x0BADF00Du, 2},
    /* all three busy: nothing */
    {"none free", 2, {1, 2, 3}, 5, 6, 7, 8, -1},
    /* the counter at 3 or more: nothing, though a row is free */
    {"counter 3", 3, {0, 0, 0}, 5, 6, 7, 8, -1},
    {"counter -1", 0xFFFFFFFFu, {0, 0, 0}, 5, 6, 7, 8, -1},
    /* the counter 2 with the last row free */
    {"counter 2, last", 2, {9, 9, 0}, 0x70, 0x80, 0x90, 0xA0, 2},
};
#define NROWS (sizeof rows / sizeof rows[0])

static u32 rng_state = 0x5D620u;
static u32 rng(void) { /* xorshift32, a fixed seed */
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}

void functest_Hud_row_take(void) {
    static u8 saved[PS1_RAM_SIZE];
    static const u8 STV[] = {0, 1, 3, 0x7F, 0x80, 0xFF};
    static const u32 CNV[] = {0, 1, 2, 3, 4, 0x7FFFFFFFu, PS1_KSEG0_BASE, 0xFFFFFFFFu};
    u32 k, j, a, b, c;
    int cases = 0;

    memcpy(saved, ps1ram, PS1_RAM_SIZE);
    memset(rejected, 0, sizeof rejected);

    /* 1. the literal rows: the expected changes as numbers, the rest of RAM unchanged */
    for (k = 0; k < NROWS; k++) {
        const Row *w = &rows[k];
        int ok;

        fill_image(k + 1);
        put32(base + CNT, w->cnt);
        for (j = 0; j < 3; j++) {
            base[ROW0 + j * RSZ] = w->st[j];
        }
        memcpy(ps1ram, base, PS1_RAM_SIZE);
        Hud_row_take(ps1ram + OBJ, (s32)w->a1, (s32)w->a2, (s32)w->a3, (s32)w->a4);
        memcpy(want, base, PS1_RAM_SIZE);
        if (w->row >= 0) {
            u8 *row = want + ROW0 + (u32)w->row * RSZ;

            put16(row + 0x18, w->a1); /* PS1-layout */
            put16(row + 0x1A, w->a2); /* PS1-layout */
            put32(want + CNT, w->cnt + 1);
            row[0] = 3; /* PS1-layout */
            row[0xD] = 1; /* PS1-layout */
            row[0xC] = (u8)w->a3; /* PS1-layout */
            put32(row + 0x10, w->a4); /* PS1-layout */
            put32(row + 0x20, PS1_KSEG0_BASE + OBJ); /* PS1-layout */
        }
        ok = memcmp(ps1ram, want, PS1_RAM_SIZE) == 0;
        if (!ok) {
            fprintf(stderr, "Hud_row_take row \"%s\"\n", w->name);
        }
        FT_CHECK(ok);
        FT_CHECK(one_case(w->name, w->a1, w->a2, w->a3, w->a4, 1));
        reject_flaws(w->a1, w->a2, w->a3, w->a4);
        cases++;
    }

    /* 2. the grid: every state byte of the three rows against the counter */
    for (a = 0; a < 6; a++) {
        for (b = 0; b < 6; b++) {
            for (c = 0; c < 6; c++) {
                for (j = 0; j < 8; j++) {
                    fill_image(100 + cases);
                    base[ROW0] = STV[a];
                    base[ROW0 + RSZ] = STV[b];
                    base[ROW0 + 2 * RSZ] = STV[c];
                    put32(base + CNT, CNV[j]);
                    {
                        u32 x = rng();
                        u32 a1 = x, a2 = rng(), a3 = rng(), a4 = rng();

                        FT_CHECK(one_case("grid", a1, a2, a3, a4, 1));
                        reject_flaws(a1, a2, a3, a4);
                    }
                    cases++;
                }
            }
        }
    }
    /* 3. random fillings: any bytes in the rows and the counter around the limit */
    for (k = 0; k < 400; k++) {
        fill_image(5000 + k);
        put32(base + CNT, (rng() & 3) == 0 ? rng() : rng() % 6);
        for (j = 0; j < 3; j++) {
            if (rng() & 1) {
                base[ROW0 + j * RSZ] = 0;
            }
        }
        {
            u32 a1 = rng(), a2 = rng(), a3 = rng(), a4 = rng();

            FT_CHECK(one_case("sweep", a1, a2, a3, a4, 1));
            reject_flaws(a1, a2, a3, a4);
        }
        cases++;
    }
    /* 4. the caller conventions of the overlays (review P2 of m7-card-t9zn): st13's St13_activate_boss_actor_trio keeps the objects as stored PS1 words (D_80118D50..58, KSEG0) and passes them through
     * PS1_P(u8, word); st14's St14_spawn_scene_hud_actor passes the host pointer it got. The callee stores the object's PS1 address (KSEG0) whichever way the pointer was made. */
    for (k = 0; k < 6; k++) {
        static const u32 STORED[] = {PS1_KSEG0_BASE + OBJ, PS1_KSEG0_BASE + 0x1234u, PS1_KSEG0_BASE + 0x1FFFF0u};
        u32 word = STORED[k % 3];
        u8 *obj = k < 3 ? PS1_P(u8, word) : ps1ram + (word - PS1_KSEG0_BASE);

        fill_image(9000 + k);
        put32(base + CNT, 0);
        base[ROW0] = base[ROW0 + RSZ] = base[ROW0 + 2 * RSZ] = 0;
        memcpy(ps1ram, base, PS1_RAM_SIZE);
        Hud_row_take(obj, 0, 0x14, 0x51, 0x7080);
        memcpy(want, base, PS1_RAM_SIZE);
        model(want, word, 0, 0x14, 0x51, 0x7080, F_NONE);
        FT_CHECK(memcmp(ps1ram, want, PS1_RAM_SIZE) == 0);
        FT_CHECK(get32(ps1ram + ROW0 + 0x20) == word);
    }
    for (k = F_NONE + 1; k < F_NFLAW; k++) {
        if (rejected[k] == 0) {
            fprintf(stderr, "Hud_row_take: flawed model %u (%s) was never rejected\n", (unsigned)k, FLAW_NAME[k]);
        }
        FT_CHECK(rejected[k] > 0);
    }
    FT_CHECK(cases > 1500);

    memcpy(ps1ram, saved, PS1_RAM_SIZE);
}
