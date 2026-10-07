/* Equivalence test of the FUNCTIONAL `func_80064C08` (src/main/game_80064060.c): the free blocks of the memory card in slot 0 or 1. The expectation is
 * the asm (func_80064C08.s of the matching build's split): the 7 bytes of the search pattern ("bu00:*" for slot 0, "bu10:*" otherwise) are copied from
 * the .sdata words D_8009808C/D_80098090/D_80098092 (slot 0) or D_80098094/D_80098098/D_8009809A (slot 1) to the stack, `firstfile(pattern, entry)`
 * is called, and while it (and then `nextfile(entry)`) returns the entry's own address the size word at +0x18 is subtracted from 0x1E000; the result
 * is that shifted right by 13 (logical). A card with no file, or no card (firstfile NULL), gives 15.
 *
 * Rows by hand (absolute: 15 less the blocks of the files made with mcd_create), the symbols swapped (slot 0 then reads the other card's pattern), a
 * pattern that names no device (15), and a seeded sweep of directories (0 to 15 files of 1 to 15 blocks, every sum up to 15, both slots different,
 * absent cards), the C against the functest model (cardfix.c `m_free_blocks`, the walk written from the asm) and against the construction; ps1ram is
 * compared whole (the entry and the pattern live on the stack). Mutants of the C are in the report; flawed expectations (a size off by one block, the
 * slot's pattern swapped) are rejected here. */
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

/* make `n` files with the given block counts on the card image; returns the blocks used */
static int fill(uint8_t *img, int n, const int *blocks, int tag) {
    int i, used = 0;
    char name[8];
    uint32_t first;

    for (i = 0; i < n; i++) {
        snprintf(name, sizeof(name), "%c%02d", tag, i);
        FT_CHECK(mcd_create(img, name, (uint32_t)blocks[i], &first) == MCD_OK);
        used += blocks[i];
    }
    return used;
}

static void rows(void) {
    static const int b1[1] = {1}, b3[3] = {1, 2, 4}, b15[15] = {1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1}, b2[2] = {7, 8};
    int used0, used1;

    /* an empty card: 15 */
    cf_world(1, 1);
    FT_CHECK(func_80064C08(0) == 15 && func_80064C08(1) == 15);
    /* one file of one block: 14; the other card is another card */
    used0 = fill(cf_img0, 1, b1, 'A');
    FT_CHECK(used0 == 1 && func_80064C08(0) == 14 && func_80064C08(1) == 15);
    /* three files of 1, 2 and 4 blocks on slot 2, one on slot 1 */
    used1 = fill(cf_img1, 3, b3, 'B');
    FT_CHECK(used1 == 7 && func_80064C08(1) == 8 && func_80064C08(0) == 14);
    /* a full card: fifteen blocks of one: 0 left */
    cf_world(1, 1);
    FT_CHECK(fill(cf_img0, 15, b15, 'C') == 15 && func_80064C08(0) == 0);
    /* 7 and 8 blocks: 0 */
    cf_world(1, 1);
    FT_CHECK(fill(cf_img1, 2, b2, 'D') == 15 && func_80064C08(1) == 0 && func_80064C08(0) == 15);
    /* no card in the slot: firstfile finds nothing: 15 */
    cf_world(1, 0);
    fill(cf_img0, 1, b1, 'E');
    FT_CHECK(func_80064C08(1) == 15 && func_80064C08(0) == 14);

    /* the patterns are read from the symbols: swapped, slot 0 looks at the other card, and a pattern naming no device finds nothing */
    cf_world(1, 1);
    fill(cf_img0, 1, b1, 'F');
    fill(cf_img1, 3, b3, 'G');
    memcpy(D_8009808C, "bu10:*", 7);
    memcpy(D_80098094, "bu00:*", 7);
    FT_CHECK(func_80064C08(0) == 8 && func_80064C08(1) == 14);
    memcpy(D_8009808C, "bu07:*", 7);
    FT_CHECK(func_80064C08(0) == 15);

    /* the tail of each pattern is read from its own symbols (the real tails are equal, ":*" and a terminator; here they differ): slot 0 asks for
     * names of one character, slot 1 for any: the files "A00" and "G00" match only the second */
    cf_world(1, 1);
    fill(cf_img0, 1, b1, 'A');
    fill(cf_img1, 1, b1, 'A');
    FT_CHECK(func_80064C08(0) == 14 && func_80064C08(1) == 14);
    memcpy(D_8009808C + 4, ":?", 3);
    FT_CHECK(func_80064C08(0) == 15 && func_80064C08(1) == 14);
    memcpy(D_8009808C + 4, ":*", 3);
    memcpy(D_80098094 + 4, ":?", 3);
    FT_CHECK(func_80064C08(0) == 14 && func_80064C08(1) == 15);
}

/* the world of one case: per slot a number of files and their blocks (the sum at most 15) */
static int g_used[2];
static int g_present[2];

static void sc_free(const CfLayer *layer, CfObs *o, unsigned arg) {
    int slot, n, budget, blocks[16];
    uint8_t *img;

    rng_state = arg * 2654435761u + 7;
    g_present[0] = rnd() % 8 != 0;
    g_present[1] = rnd() % 8 != 0;
    cf_world(g_present[0], g_present[1]);
    for (slot = 0; slot < 2; slot++) {
        img = slot ? cf_img1 : cf_img0;
        g_used[slot] = 0;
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
        g_used[slot] = fill(img, n, blocks, 'H' + slot);
    }
    memset(ps1ram + 0x2000, 0x5A, 64);
    cf_nrec = 0;
    for (slot = 0; slot < 2; slot++) {
        int r = layer->free_blocks(slot);

        cf_note(o, r);
        cf_note(o, g_present[slot] ? 15 - g_used[slot] : 15);     /* the construction */
        FT_CHECK(r == (g_present[slot] ? 15 - g_used[slot] : 15));
    }
    cf_capture(o);
}

static CfObs obs_c, obs_m;

void functest_func_80064C08(void) {
    unsigned a;
    int bad = 0;
    const char *d;

    cf_obs_init(&obs_c);
    cf_obs_init(&obs_m);
    rows();

    for (a = 0; a < 3000; a++) {
        d = cf_run_both(sc_free, a, &obs_c, &obs_m);
        if (d != NULL) {
            bad++;
            fprintf(stderr, "func_80064C08: case %u: %s\n", a, d);
        }
    }
    FT_CHECK(bad == 0);

    /* a stray store into ps1ram, and an expectation off by one block, are found */
    (void)cf_run_both(sc_free, 11, &obs_c, &obs_m);
    FT_CHECK(cf_obs_diff(&obs_c, &obs_m) == NULL);
    obs_c.ram[0x2001] ^= 1;
    FT_CHECK(cf_obs_diff(&obs_c, &obs_m) != NULL);
    obs_c.ram[0x2001] ^= 1;
    obs_c.v[0] += 1;
    FT_CHECK(cf_obs_diff(&obs_c, &obs_m) != NULL);
    obs_c.v[0] -= 1;
    FT_CHECK(cf_obs_diff(&obs_c, &obs_m) == NULL);

    cf_obs_free(&obs_c);
    cf_obs_free(&obs_m);
}
