/* Equivalence test of the FUNCTIONAL `func_80064C08` (src/main/game_80064060.c): the free blocks of the memory card in slot 0 or 1. The expectation is
 * the asm (func_80064C08.s of the matching build's split): the 7 bytes of the search pattern ("bu00:*" for slot 0, "bu10:*" otherwise) are copied from
 * the .sdata words D_8009808C/D_80098090/D_80098092 (slot 0) or D_80098094/D_80098098/D_8009809A (slot 1) to the stack, `firstfile(pattern, entry)`
 * is called, and while it (and then `nextfile(entry)`) returns the entry's own address the size word at +0x18 is subtracted from 0x1E000; the result
 * is that shifted right by 13 (logical). A card with no file, or no card (firstfile NULL), gives 15.
 *
 * Rows by hand (absolute: 15 less the blocks of the files made with mcd_create), the symbols swapped (slot 0 then reads the other card's pattern), a
 * pattern that names no device (15), and a seeded sweep of directories (0 to 15 files of 1 to 15 blocks, every sum up to 15, both slots different,
 * absent cards), the C against the functest model (cardfix.c `m_free_blocks`, the walk written from the asm) and against the construction; ps1ram is
 * compared whole (the entry and the pattern live on the stack). Mutants of the C are in the report.
 *
 * The model (cardfix.c `m_free_blocks`) is the asm written again: the pattern copied from the three symbols of the slot (word, halfword, byte), the
 * size subtracted as an unsigned 32-bit word, the result shifted logically. Every special row (the swapped symbols, the device-less pattern, the
 * tails, the size words that wrap or have the high bit set) is run through the C and the model against the same absolute expectation. Flawed
 * models are rejected: the pattern as a literal (15) and its tail as a literal (17) by those rows, the signed shift (16) by the size rows and by
 * the sweep, which patches a checksum-valid size word into some directories. */
#include "functest.h"

#include <stdio.h>
#include <string.h>

#include "cardfix.h"
#include "clock.h"
#include "pc_card.h"
#include "psyq/libcard.h"
#include "runtime.h"

s32 func_80064C08(s32 slot);

extern u8 D_8009808C[], D_80098094[];

static unsigned rng_state;
static unsigned rnd(void) {
    rng_state = rng_state * 1103515245u + 12345u;
    return rng_state >> 8;
}

/* make `n` files with the given block counts on the card image; returns the blocks used; `firsts` (may be NULL) gets each file's first block */
static int fill(uint8_t *img, int n, const int *blocks, int tag, uint32_t *firsts) {
    int i, used = 0;
    char name[8];
    uint32_t first;

    for (i = 0; i < n; i++) {
        snprintf(name, sizeof(name), "%c%02d", tag, i);
        FT_CHECK(mcd_create(img, name, (uint32_t)blocks[i], &first) == MCD_OK);
        used += blocks[i];
        if (firsts != NULL) {
            firsts[i] = first;
        }
    }
    return used;
}

/* the size word of the directory frame of `block` (offset 4, little endian) set to `size`, the frame's checksum byte made right again: the entry
 * stays listed */
static void set_size(uint8_t *img, uint32_t block, uint32_t size) {
    uint8_t *f = img + (size_t)block * 128;

    f[4] = (uint8_t)size;
    f[5] = (uint8_t)(size >> 8);
    f[6] = (uint8_t)(size >> 16);
    f[7] = (uint8_t)(size >> 24);
    f[127] = mcd_xor(f, 127);
    FT_CHECK(mcd_dir_frame_ok(img, block));
}

/* one expectation, for the C and for the model: the C is checked at once; the model's failures are counted, so a flawed model can be run through
 * the same rows and has to produce some */
static int model_bad;

static void both(int slot, s32 want) {
    s32 got = func_80064C08(slot);

    if (got != want) {
        fprintf(stderr, "func_80064C08: slot %d: C %d, expected %d\n", slot, (int)got, (int)want);
    }
    FT_CHECK(got == want);
    if (cf_layer_model.free_blocks(slot) != want) {
        model_bad++;
    }
}

static void rows(void) {
    static const int b1[1] = {1}, b3[3] = {1, 2, 4}, b15[15] = {1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1}, b2[2] = {7, 8};
    /* size words of a checksum-valid entry and the result by hand: (0x1E000 - size) mod 2^32, shifted right by 13 logically */
    static const struct {
        uint32_t size;
        s32 want;
    } big[] = {
        {0x1E000, 0},                  /* exactly the 15 blocks */
        {0x20000, 524287},             /* 0xFFFFE000 >> 13: the subtraction wraps, the shift is logical (a signed shift gives -1) */
        {0x1E001, 524287},             /* 0xFFFFFFFF >> 13 */
        {0x80000000u, 262159},        /* 0x8001E000 >> 13: the high bit of the size word (a signed shift gives a negative) */
        {0xFFFFFFFFu, 15},             /* 0x0001E001 >> 13 */
        {0xFFFFE000u, 16},             /* 0x00020000 >> 13 */
        {0, 15},
    };
    uint32_t first[2];
    int used0, used1, i;

    /* an empty card: 15 */
    cf_world(1, 1);
    both(0, 15);
    both(1, 15);
    /* one file of one block: 14; the other card is another card */
    used0 = fill(cf_img0, 1, b1, 'A', NULL);
    FT_CHECK(used0 == 1);
    both(0, 14);
    both(1, 15);
    /* three files of 1, 2 and 4 blocks on slot 2, one on slot 1 */
    used1 = fill(cf_img1, 3, b3, 'B', NULL);
    FT_CHECK(used1 == 7);
    both(1, 8);
    both(0, 14);
    /* a full card: fifteen blocks of one: 0 left */
    cf_world(1, 1);
    FT_CHECK(fill(cf_img0, 15, b15, 'C', NULL) == 15);
    both(0, 0);
    /* 7 and 8 blocks: 0 */
    cf_world(1, 1);
    FT_CHECK(fill(cf_img1, 2, b2, 'D', NULL) == 15);
    both(1, 0);
    both(0, 15);
    /* no card in the slot: firstfile finds nothing: 15 */
    cf_world(1, 0);
    fill(cf_img0, 1, b1, 'E', NULL);
    both(1, 15);
    both(0, 14);

    /* the patterns are read from the symbols: swapped, slot 0 looks at the other card, and a pattern naming no device finds nothing */
    cf_world(1, 1);
    fill(cf_img0, 1, b1, 'F', NULL);
    fill(cf_img1, 3, b3, 'G', NULL);
    memcpy(D_8009808C, "bu10:*", 7);
    memcpy(D_80098094, "bu00:*", 7);
    both(0, 8);
    both(1, 14);
    memcpy(D_8009808C, "bu07:*", 7);
    both(0, 15);

    /* the tail of each pattern is read from its own symbols (the real tails are equal, ":*" and a terminator; here they differ): slot 0 asks for
     * names of one character, slot 1 for any: the files "A00" and "G00" match only the second */
    cf_world(1, 1);
    fill(cf_img0, 1, b1, 'A', NULL);
    fill(cf_img1, 1, b1, 'A', NULL);
    both(0, 14);
    both(1, 14);
    memcpy(D_8009808C + 4, ":?", 3);
    both(0, 15);
    both(1, 14);
    memcpy(D_8009808C + 4, ":*", 3);
    memcpy(D_80098094 + 4, ":?", 3);
    both(0, 14);
    both(1, 15);

    /* the byte symbol is the pattern's seventh character: "A?" finds the file "AB", "A" and a terminator does not */
    cf_world(1, 1);
    FT_CHECK(mcd_create(cf_img0, "AB", 1, &first[0]) == MCD_OK);
    memcpy(D_8009808C + 4, ":A?", 4);
    both(0, 14);
    memcpy(D_8009808C + 4, ":A", 3);
    both(0, 15);
    FT_CHECK(mcd_create(cf_img1, "AB", 1, &first[0]) == MCD_OK);
    memcpy(D_80098094 + 4, ":A?", 4);
    both(1, 14);
    memcpy(D_80098094 + 4, ":A", 3);
    both(1, 15);

    /* the size word as a 32-bit word: one entry of each size on slot 1 (and, for the second sum, two entries), then the other card untouched */
    for (i = 0; i < (int)(sizeof(big) / sizeof(big[0])); i++) {
        cf_world(1, 1);
        fill(cf_img0, 1, b1, 'S', first);
        set_size(cf_img0, first[0], big[i].size);
        both(0, big[i].want);
        both(1, 15);
    }
    /* two entries whose sum wraps: 15 blocks and one more (0x1E000 + 0x2000 = 0x20000 again) are 524287 */
    cf_world(1, 1);
    fill(cf_img0, 2, b2, 'T', first);
    set_size(cf_img0, first[0], 0x1E000);
    set_size(cf_img0, first[1], 0x2000);
    both(0, 524287);
    /* an entry of 8 KiB less than a block, and the sum 0x1E000 reached in two steps: 0 */
    set_size(cf_img0, first[0], 0xE000);
    set_size(cf_img0, first[1], 0x10000);
    both(0, 0);
}

/* the world of one case: per slot a number of files and their blocks (the sum at most 15); in one case of eight a file's size word is replaced by
 * a checksum-valid odd one (a size that wraps the subtraction or has the high bit set, or a random word) */
static uint32_t g_bytes[2];                      /* the sum of the size words of the slot's files, mod 2^32 */
static int g_present[2];

static void sc_free(const CfLayer *layer, CfObs *o, unsigned arg) {
    static const uint32_t odd[6] = {0x20000, 0x1E001, 0x80000000u, 0xFFFFFFFFu, 0xFFFFE000u, 0x7FFFFFFFu};
    int slot, n, budget, blocks[16];
    uint32_t firsts[16];
    uint8_t *img;

    rng_state = arg * 2654435761u + 7;
    g_present[0] = rnd() % 8 != 0;
    g_present[1] = rnd() % 8 != 0;
    cf_world(g_present[0], g_present[1]);
    for (slot = 0; slot < 2; slot++) {
        img = slot ? cf_img1 : cf_img0;
        g_bytes[slot] = 0;
        if (!g_present[slot]) {
            continue;
        }
        budget = (int)(rnd() % 16);
        n = 0;
        while (budget > 0 && n < 15) {
            int b = 1 + (int)(rnd() % (unsigned)(budget > 15 ? 15 : budget));

            blocks[n++] = b;
            budget -= b;
        }
        g_bytes[slot] = (uint32_t)fill(img, n, blocks, 'H' + slot, firsts) * 0x2000u;
        if (n > 0 && rnd() % 8 == 0) {
            int k = (int)(rnd() % (unsigned)n);
            uint32_t v = rnd() % 4 == 0 ? (rnd() << 8) ^ rnd() : odd[rnd() % 6];

            g_bytes[slot] += v - (uint32_t)blocks[k] * 0x2000u;
            set_size(img, firsts[k], v);
        }
    }
    memset(ps1ram + 0x2000, 0x5A, 64);
    cf_nrec = 0;
    for (slot = 0; slot < 2; slot++) {
        int r = layer->free_blocks(slot);
        s32 want = g_present[slot] ? (s32)((0x1E000u - g_bytes[slot]) >> 13) : 15;     /* the construction */

        cf_note(o, r);
        cf_note(o, want);
        if (cf_wrong == 0) {
            FT_CHECK(r == want);
        }
    }
    cf_capture(o);
}

static CfObs obs_c, obs_m;

static int sweep(unsigned first, unsigned count, int expect_equal) {
    unsigned a;
    int bad = 0;
    const char *d;

    for (a = first; a < first + count; a++) {
        d = cf_run_both(sc_free, a, &obs_c, &obs_m);
        if (d != NULL) {
            bad++;
            if (expect_equal) {
                fprintf(stderr, "func_80064C08: case %u: %s\n", a, d);
            }
        }
    }
    return bad;
}

void functest_func_80064C08(void) {
    unsigned k;

    cf_obs_init(&obs_c);
    cf_obs_init(&obs_m);
    cf_wrong = 0;
    model_bad = 0;
    rows();
    FT_CHECK(model_bad == 0);

    FT_CHECK(sweep(0, 3000, 1) == 0);

    /* a stray store into ps1ram is found */
    (void)cf_run_both(sc_free, 11, &obs_c, &obs_m);
    FT_CHECK(cf_obs_diff(&obs_c, &obs_m) == NULL);
    obs_c.ram[0x2001] ^= 1;
    FT_CHECK(cf_obs_diff(&obs_c, &obs_m) != NULL);
    obs_c.ram[0x2001] ^= 1;
    FT_CHECK(cf_obs_diff(&obs_c, &obs_m) == NULL);

    /* the flawed models (cardfix.c): each is rejected by the rows (the model fails an absolute expectation the C meets); the signed shift is also
     * rejected by the sweep, which the pattern defects are not (the sweep's symbols hold the real patterns) */
    for (k = CF_WRONG_MAX + 1; k <= CF_WRONG_FREE_MAX; k++) {
        int swept;

        cf_wrong = k;
        model_bad = 0;
        rows();
        swept = sweep(0, 600, 0);
        if (model_bad == 0 || (k == 16) != (swept != 0)) {
            fprintf(stderr, "func_80064C08: flawed model %u: rows rejected %d times, sweep %d cases\n", k, model_bad, swept);
            FT_CHECK(!"a flawed model is judged as expected");
        }
    }
    cf_wrong = 0;

    cf_obs_free(&obs_c);
    cf_obs_free(&obs_m);
}
