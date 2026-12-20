/* Equivalence test of the FUNCTIONAL `Score_records_init` (src/main/game_80064060.c): fills the 15 sixteen-byte records at Score_records from the constant tables
 * (arg0 == 0) or restores them from the saved copy at Save_image_score_records (arg0 != 0). Boot rung of `build/pc/fncov/default.json`.
 * The expectation comes from the original asm, read instruction by instruction (Score_records_init.s of the matching build's split):
 *
 *   - arg0 is a 32-bit register tested against zero only: any nonzero value (negative, 0x80000000, 0x10000, ...) takes the restore path;
 *   - restore: Memory_copy_blocks16(Save_image_score_records, Score_records, 15): 15 blocks of 16 bytes, so 0xF0 bytes, nothing outside them;
 *   - fill, first loop, i = 0..8 (9 records starting at Score_records, 16 bytes apart; a record is words r+0, +4, +8, +0xC from Score_records + i * 16): word 0
 *     = word i of Score_default_values_0 (4 bytes apart); word 1 = the word at Score_default_names_0 + i * 8 and word 2 the word at Score_default_names_0 + i * 8 + 4; word 3 = 0;
 *   - fill, second loop, i = 0..2: record 9 + i (start Score_records + 0x90 + i * 16): word 0 = word i of Score_default_values_9, word 1 = Score_default_names_9 + i * 8, word 2 =
 *     Score_default_names_9 + i * 8 + 4, word 3 = 0; record 12 + i (start Score_records + 0xC0 + i * 16): word 0 = word i of Score_default_values_12, word 1 = Score_default_names_9 +
 *     0x18 + i * 8 and word 2 the word at Score_default_names_9 + 0x1C + i * 8, word 3 = 0 (so the six pairs of Score_default_names_9: pairs 0..2 for records 9..11 and 3..5
 *     for 12..14);
 *   - bytes outside the 15 records are not written.
 *
 * Two independent expectations per case: (1) by construction, per record: which source word goes to which of its four words, and the zero word,
 * written from the record list above (a table of {first-word source, pair source, pair index}); (2) `asm_model()`, the asm's two loops on a shadow image, the
 * restore as a 0xF0-byte copy. Neither calls the C. Synthetic data in `ps1ram`: every source table is random words with a random neighbourhood (so a wrong
 * index or table reads a different value), the saved copy is random, the destination starts as random bytes with sentinel margins and every byte must be
 * as predicted. */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdio.h>
#include <string.h>

void Score_records_init(s32 restore);

#define T_FF64 0x0008FF64u /* Score_default_values_0 */
#define T_D034 0x0008D034u /* Score_default_names_0 */
#define T_D07C 0x0008D07Cu /* Score_default_names_9 */
#define T_813C 0x0009813Cu /* Score_default_values_9 */
#define T_8148 0x00098148u /* Score_default_values_12 */
#define SAVED 0x000B7AF0u  /* Save_image_score_records */
#define DEST 0x000C1B94u   /* Score_records */
#define DEST_LEN 0xF0u
#define MARGIN 0x40u

typedef struct {
    u32 lo, len;
} Win;

/* the windows (each also holds the tables' neighbours): sources with a margin, saved copy, destination */
static const Win W[5] = {
    {0x0008D000u, 0x100u},               /* Score_default_names_0 .. Score_default_names_9 + 0x30 and neighbours */
    {T_FF64 - MARGIN, 9u * 4u + 2u * MARGIN},
    {0x00098100u, 0x80u},                /* Score_default_values_9, Score_default_values_12 */
    {SAVED - MARGIN, DEST_LEN + 2u * MARGIN},
    {DEST - MARGIN, DEST_LEN + 2u * MARGIN},
};
#define NW 5
#define WMAX 0x200u
static u8 before[NW][WMAX], want_c[NW][WMAX], want_m[NW][WMAX];

static u32 rng_state = 0x67E6Cu;
static u32 rng(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}

static u32 get32(const u8 *img, u32 off) {
    u32 v;

    memcpy(&v, img + off, 4);
    return v;
}

static void put32(u8 *img, u32 off, u32 v) {
    memcpy(img + off, &v, 4);
}

/* the RAM offset's place in the window images */
static u8 *at(u8 img[NW][WMAX], u32 off) {
    u32 w;

    for (w = 0; w < NW; w++)
        if (off >= W[w].lo && off < W[w].lo + W[w].len)
            return img[w] + (off - W[w].lo);
    return NULL;
}

static u32 rd(u8 img[NW][WMAX], u32 off) {
    u8 *p = at(img, off);

    FT_CHECK(p != NULL);
    return p ? get32(p, 0) : 0;
}

static void wr(u8 img[NW][WMAX], u32 off, u32 v) {
    u8 *p = at(img, off);

    FT_CHECK(p != NULL);
    if (p)
        put32(p, 0, v);
}

/* the asm's loops */
static void asm_model(s32 arg0, u8 img[NW][WMAX]) {
    s32 a1;

    if (arg0 != 0) {
        u32 k;

        for (k = 0; k < DEST_LEN; k++)
            *at(img, DEST + k) = *at(img, SAVED + k);
        return;
    }
    for (a1 = 0; a1 < 9; a1++) {
        u32 a0 = (u32)a1 * 16u;

        wr(img, DEST + a0, rd(img, T_FF64 + (u32)a1 * 4u));
        wr(img, DEST + 4 + a0, rd(img, T_D034 + (u32)a1 * 8u));
        wr(img, DEST + 8 + a0, rd(img, T_D034 + 4 + (u32)a1 * 8u));
        wr(img, DEST + 0xC + a0, 0);
    }
    for (a1 = 0; a1 < 3; a1++) {
        u32 a0 = (u32)a1 * 16u;

        wr(img, DEST + 0x90 + a0, rd(img, T_813C + (u32)a1 * 4u));
        wr(img, DEST + 0x94 + a0, rd(img, T_D07C + (u32)a1 * 8u));
        wr(img, DEST + 0x98 + a0, rd(img, T_D07C + 4 + (u32)a1 * 8u));
        wr(img, DEST + 0x9C + a0, 0);
        wr(img, DEST + 0xC0 + a0, rd(img, T_8148 + (u32)a1 * 4u));
        wr(img, DEST + 0xC4 + a0, rd(img, T_D07C + 0x18 + (u32)a1 * 8u));
        wr(img, DEST + 0xC8 + a0, rd(img, T_D07C + 0x1C + (u32)a1 * 8u));
        wr(img, DEST + 0xCC + a0, 0);
    }
}

/* by construction: the 15 records as a table */
typedef struct {
    u32 first; /* the RAM offset of the word that becomes word 0 */
    u32 pair;  /* the RAM offset of the two words that become words 1 and 2 */
} RecSrc;

static void by_construction(s32 arg0, u8 img[NW][WMAX]) {
    RecSrc recs[15];
    u32 n, k;

    if (arg0 != 0) {
        memmove(at(img, DEST), at(img, SAVED), DEST_LEN);
        return;
    }
    for (n = 0; n < 9; n++) {
        recs[n].first = T_FF64 + 4u * n;
        recs[n].pair = T_D034 + 8u * n;
    }
    for (n = 0; n < 3; n++) {
        recs[9 + n].first = T_813C + 4u * n;
        recs[9 + n].pair = T_D07C + 8u * n;
        recs[12 + n].first = T_8148 + 4u * n;
        recs[12 + n].pair = T_D07C + 8u * (3u + n);
    }
    for (k = 0; k < 15; k++) {
        u8 *d = at(img, DEST + 16u * k);
        u32 w0 = rd(img, recs[k].first), w1 = rd(img, recs[k].pair), w2 = rd(img, recs[k].pair + 4);

        put32(d, 0, w0);
        put32(d, 4, w1);
        put32(d, 8, w2);
        put32(d, 12, 0);
    }
}

static int ncalls, nrestore;

static void run_case(s32 arg0) {
    u32 w;
    int ok = 1;

    for (w = 0; w < NW; w++) {
        u32 i;

        for (i = 0; i < W[w].len; i++)
            before[w][i] = (u8)rng();
    }
    /* a cleared word among the sources too (a zero must not be mistaken for a missing value), now and then */
    if (rng() % 3 == 0)
        put32(at(before, T_D07C + 4u * (rng() % 12u)), 0, 0);
    memcpy(want_c, before, sizeof(before));
    memcpy(want_m, before, sizeof(before));
    by_construction(arg0, want_c);
    asm_model(arg0, want_m);
    for (w = 0; w < NW; w++)
        FT_CHECK(memcmp(want_c[w], want_m[w], W[w].len) == 0);

    for (w = 0; w < NW; w++)
        memcpy(ps1ram + W[w].lo, before[w], W[w].len);
    Score_records_init(arg0);
    ncalls++;
    if (arg0 != 0)
        nrestore++;
    for (w = 0; w < NW; w++)
        if (memcmp(ps1ram + W[w].lo, want_c[w], W[w].len) != 0)
            ok = 0;
    if (!ok)
        fprintf(stderr, "Score_records_init: arg0 0x%X: memory differs\n", (u32)arg0);
    FT_CHECK(ok);
}

void functest_Score_records_init(void) {
    static const s32 ARGS[] = {0, 1, -1, (s32)(1u << 31), 0x7FFFFFFF, 0x100, 0x10000, 0xFF, (s32)0xFFFF0000u};
    u32 i;

    ncalls = nrestore = 0;
    /* a hand pin: tables of consecutive numbers, so a record's words show their sources directly: word i of Score_default_values_0 = 0x1000 + i, Score_default_names_0's words
     * 0x2000 + j, Score_default_names_9's 0x3000 + j, Score_default_values_9's 0x4000 + i, Score_default_values_12's 0x5000 + i; arg0 = 0: record 4 = {0x1004, 0x2008, 0x2009, 0}, record 9 =
     * {0x4000, 0x3000, 0x3001, 0}, record 11 = {0x4002, 0x3004, 0x3005, 0}, record 12 = {0x5000, 0x3006, 0x3007, 0}, record 14 = {0x5002, 0x300A, 0x300B, 0} */
    {
        u32 j, w;

        for (w = 0; w < NW; w++)
            memset(ps1ram + W[w].lo, 0xEE, W[w].len);
        for (j = 0; j < 9; j++)
            put32(ps1ram + T_FF64, 4 * j, 0x1000 + j);
        for (j = 0; j < 18; j++)
            put32(ps1ram + T_D034, 4 * j, 0x2000 + j);
        for (j = 0; j < 12; j++)
            put32(ps1ram + T_D07C, 4 * j, 0x3000 + j);
        for (j = 0; j < 3; j++) {
            put32(ps1ram + T_813C, 4 * j, 0x4000 + j);
            put32(ps1ram + T_8148, 4 * j, 0x5000 + j);
        }
        Score_records_init(0);
        FT_CHECK(get32(ps1ram + DEST + 4 * 16, 0) == 0x1004u && get32(ps1ram + DEST + 4 * 16, 4) == 0x2008u && get32(ps1ram + DEST + 4 * 16, 8) == 0x2009u &&
                 get32(ps1ram + DEST + 4 * 16, 12) == 0);
        FT_CHECK(get32(ps1ram + DEST + 9 * 16, 0) == 0x4000u && get32(ps1ram + DEST + 9 * 16, 4) == 0x3000u && get32(ps1ram + DEST + 9 * 16, 8) == 0x3001u &&
                 get32(ps1ram + DEST + 9 * 16, 12) == 0);
        FT_CHECK(get32(ps1ram + DEST + 11 * 16, 0) == 0x4002u && get32(ps1ram + DEST + 11 * 16, 4) == 0x3004u && get32(ps1ram + DEST + 11 * 16, 8) == 0x3005u &&
                 get32(ps1ram + DEST + 11 * 16, 12) == 0);
        FT_CHECK(get32(ps1ram + DEST + 12 * 16, 0) == 0x5000u && get32(ps1ram + DEST + 12 * 16, 4) == 0x3006u && get32(ps1ram + DEST + 12 * 16, 8) == 0x3007u &&
                 get32(ps1ram + DEST + 12 * 16, 12) == 0);
        FT_CHECK(get32(ps1ram + DEST + 14 * 16, 0) == 0x5002u && get32(ps1ram + DEST + 14 * 16, 4) == 0x300Au && get32(ps1ram + DEST + 14 * 16, 8) == 0x300Bu &&
                 get32(ps1ram + DEST + 14 * 16, 12) == 0);
        FT_CHECK(get32(ps1ram + DEST - 4, 0) == 0xEEEEEEEEu && get32(ps1ram + DEST + DEST_LEN, 0) == 0xEEEEEEEEu);
    }
    for (i = 0; i < 9; i++)
        run_case(ARGS[i]);
    for (i = 0; i < 4000; i++)
        run_case((i & 1) ? (s32)rng() : (i & 2) ? 0 : ARGS[rng() % 9]);
    FT_CHECK(ncalls > 4000);
    FT_CHECK(nrestore > 1000);
}
