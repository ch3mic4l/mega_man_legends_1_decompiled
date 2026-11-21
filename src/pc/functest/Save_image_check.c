/* DATA-OK: test fixture, not game data (formula and seeded bytes, offsets only). */
/* Equivalence test of `Save_image_check` (MATCHING since m7-lane6big6, FUNCTIONAL before) (src/main/game_80064060.c): the check of the save image's checksums (Save_image_seal makes them; the
 * model of both is savesum.h, written from the asm, see Save_image_seal.c for the layout: six blocks of the ring's words with a seed word and three result words
 * each, and the combined words 0x1EF0..0x1EFC). The function reads Cd_sector_ring only and returns 0 when every check holds, 3 at the first that does not
 * (the checks run in the asm's order and stop at the first mismatch: no store, so only the result tells). Parts:
 *   1. valid images (made by the model of Save_image_seal from random payloads, BIOS rand seeded) return 0, ps1ram unchanged (compared whole);
 *   2. every word of the 0x1F00 bytes flipped (a seeded nonzero xor): 3, whichever of the sums, results or combined words it is: the model and the C agree and
 *      the expectation by construction says "3" (the rotated sum is a bijection of the word, so any payload change shows; a changed seed or result word
 *      shows in its own check): all 0x7C0 words, three seeds of the world; also two flipped words and a flip of byte 0 of each word;
 *   3. bytes outside the ring changed: still 0 (the function does not look there);
 *   4. a seeded sweep of images valid but for one block's results replaced by another's (a swap of the result words between two blocks) and random images;
 *   5. flawed-model controls on the model (savesum.h's defects 2, 4..12 ): each differs from the C on this sweep.
 * 0. LITERAL ROWS (savesum.h `ss_lit`; the expectations come from executing the original asm, Save_image_check.s, on a small R3000 interpreter, not from any C): the
 *    18 literal images (pre-image plus the pack's 28 words) return 0 with all of ps1ram unchanged; on the first literal image (kind 'F', nonzero in every word) one word
 *    xored with 0x80000001 returns 3 for each of the 34 edge words (first and last word of every block, every gap word at both ends, the four combined words, word 0) and 0 for the word just past
 *    the image (index 0x7C0, byte 0x1F00: the function does not read it); one result word xored with 0x00010001 with the four combined words resealed over the wrong
 *    word returns 3 for each of the 18 result words. The model `ss_verify` (savesum.h; independent of the production block table) must give the same.
 * Counters: valid images > 4, corrupted ones > 6000. Each of the six blocks and of the four combined words is reached by a corrupted word of the sweep.
 * Not covered: the contents of ps1ram outside the ring beyond "unchanged". */
#include "functest.h"

#include <stdio.h>
#include <string.h>

#include "savesum.h"

s32 Save_image_check(void);

enum { FLAW_N = 10 };
static const unsigned FLAWS[FLAW_N] = {2, 4, 5, 6, 7, 8, 9, 10, 11, 12};

static u8 pre[PS1_RAM_SIZE];
static u32 rs;
static u32 rnd(void) {
    rs ^= rs << 13;
    rs ^= rs >> 17;
    rs ^= rs << 5;
    return rs;
}
static unsigned c_valid, c_bad;

static void valid_world(u32 seed, u32 kind) {
    u32 i;
    unsigned f = ss_flaw;

    rs = seed * 2654435761u + 5u;
    memset(ps1ram, 0xA5, PS1_RAM_SIZE);
    for (i = 0; i < 0x2000; i++) {
        ps1ram[SS_RING + i] = kind == 0 ? (u8)rnd() : (kind == 1 ? 0 : 0xFF);
    }
    ss_flaw = 0;
    psyq_srand(seed * 3u + 7u);
    ss_pack();
    ss_flaw = f;
    memcpy(pre, ps1ram, PS1_RAM_SIZE);
}

/* run both on the current world; returns the C's result, checks the model and that nothing changed (unless a flawed model: then 1 = they differ) */
static int judge(s32 want_model_expect, int flawed, int *differ) {
    s32 rc, rm;
    unsigned saved = ss_flaw;

    rc = Save_image_check();
    if (memcmp(ps1ram, pre, PS1_RAM_SIZE) != 0) {
        fprintf(stderr, "Save_image_check: the function wrote memory\n");
        FT_CHECK(0);
    }
    ss_flaw = flawed ? saved : 0;
    rm = ss_verify();
    ss_flaw = saved;
    if (rc != rm) {
        if (!flawed) {
            fprintf(stderr, "Save_image_check: C %d model %d\n", rc, rm);
            FT_CHECK(rc == rm);
        }
        *differ = 1;
    }
    if (!flawed) {
        FT_CHECK(rc == want_model_expect);
    }
    return rc;
}

static void run_world(u32 seed, u32 kind, int flawed, int *differ) {
    u32 k, d;
    u8 b0;

    valid_world(seed, kind);
    if (judge(0, flawed, differ) == 0) {
        c_valid++;
    }
    for (k = 0; k < 0x7C0; k++) {
        d = rnd() | 1u;
        SS_W(4 * k) ^= d;
        memcpy(pre + SS_RING + 4 * k, ps1ram + SS_RING + 4 * k, 4);
        judge(3, flawed, differ);
        c_bad++;
        SS_W(4 * k) ^= d;
        memcpy(pre + SS_RING + 4 * k, ps1ram + SS_RING + 4 * k, 4);
    }
    /* byte 0 of a word, and two words at once */
    for (k = 0; k < 0x7C0; k += 7) {
        b0 = ps1ram[SS_RING + 4 * k];
        ps1ram[SS_RING + 4 * k] ^= 0x80;
        ps1ram[SS_RING + 4 * ((k + 0x123) % 0x7C0) + 3] ^= 0x01;
        memcpy(pre, ps1ram, PS1_RAM_SIZE);
        judge(3, flawed, differ);
        c_bad++;
        ps1ram[SS_RING + 4 * k] = b0;
        ps1ram[SS_RING + 4 * ((k + 0x123) % 0x7C0) + 3] ^= 0x01;
        memcpy(pre, ps1ram, PS1_RAM_SIZE);
    }
    /* outside the ring: still valid */
    ps1ram[SS_RING - 1] ^= 0xFF;
    ps1ram[SS_RING + 0x1F00] ^= 0xFF;
    ps1ram[SS_RING + 0x1FFF] ^= 0xFF;
    memcpy(pre, ps1ram, PS1_RAM_SIZE);
    judge(0, flawed, differ);
    c_valid++;
}


/* the 34 edge words of the first literal image (asm result: 3 for each; the word past the image, 0x7C0, gives 0) */
#define TAMPER ((1u << 31) | 1u)
static const u16 EDGE[34] = {0,     1,     2,     3,     0x5B,  0x5C,  0x5D,  0x5E,  0x5F,  0x60,  0x6B,  0x6C,  0x6F,  0x70,  0x7B,  0x7C,  0x7F,
                             0x80,  0xDB,  0xDC,  0xDF,  0xE0,  0x74B, 0x74C, 0x74F, 0x750, 0x7B7, 0x7B8, 0x7BB, 0x7BC, 0x7BD, 0x7BE, 0x7BF, 0x7C0};

static unsigned lit_flaw_now;
static unsigned lit_fail; /* flawed-model controls: the rows the flawed model gets wrong */

/* one literal check: the C and the model on the current ps1ram, which is the expected image and must stay as it is; `want` the result (asm) */
static void lit_judge(s32 want, int model_only) {
    s32 rc = 0, rm;

    memcpy(pre, ps1ram, PS1_RAM_SIZE);
    if (!model_only) {
        rc = Save_image_check();
        if (memcmp(ps1ram, pre, PS1_RAM_SIZE) != 0) {
            fprintf(stderr, "Save_image_check: the function wrote memory\n");
            FT_CHECK(0);
        }
        if (rc != want) {
            fprintf(stderr, "Save_image_check: literal row: C %d want %d\n", rc, want);
        }
        FT_CHECK(rc == want);
    }
    rm = ss_verify();
    if (ss_flaw == 0) {
        if (rm != want) {
            fprintf(stderr, "Save_image_check: literal row: model %d want %d\n", rm, want);
        }
        FT_CHECK(rm == want);
    } else if (rm != want) {
        lit_fail++;
    }
}

static void literal_rows(int model_only) {
    u32 i, k, r;

    for (i = 0; i < SS_NLIT; i++) {
        if (model_only && i > 0 && i != 3 && i != 5) {
            continue; /* a flawed-model run: the first of each kind is enough to show a defect */
        }
        ss_lit_pre(&ss_lit[i]);
        ss_lit_expect(&ss_lit[i], pre);
        memcpy(ps1ram, pre, PS1_RAM_SIZE);
        lit_judge(0, model_only);
        if (i != 0) {
            continue;
        }
        for (k = 0; k < 34; k++) {
            u32 w = EDGE[k];

            SS_W(4 * w) ^= TAMPER;
            lit_judge(w < SS_WORDS ? 3 : 0, model_only);
            SS_W(4 * w) ^= TAMPER;
        }
        for (r = 0; r < 6; r++) {
            for (k = 0; k < 3; k++) {
                u32 idx = ss_res_word[r] + k;

                SS_W(4 * idx) ^= 0x00010001u;
                {
                    u32 save[4];

                    memcpy(save, &SS_W(0x1EF0), 16);
                    ss_flaw = 0; /* the sealing is the true one in every run */
                    ss_reseal();
                    ss_flaw = lit_flaw_now;
                    lit_judge(3, model_only);
                    memcpy(&SS_W(0x1EF0), save, 16);
                }
                SS_W(4 * idx) ^= 0x00010001u;
            }
        }
    }
}

void functest_Save_image_check(void) {
    u32 i, k, a, b, t, w[3];
    int differ;

    ss_flaw = 0;
    lit_flaw_now = 0;
    c_valid = c_bad = 0;
    differ = 0;
    literal_rows(0);
    run_world(1, 0, 0, &differ);
    run_world(2, 1, 0, &differ);
    run_world(3, 2, 0, &differ);
    run_world(0xBEEF, 0, 0, &differ);
    /* the result words of one block swapped with another's */
    for (i = 0; i < 60; i++) {
        valid_world(100 + i, 0);
        a = rnd() % 6u;
        b = (a + 1 + rnd() % 5u) % 6u;
        for (k = 0; k < 3; k++) {
            w[k] = SS_W(4 * (ss_res_word[a] + k));
            SS_W(4 * (ss_res_word[a] + k)) = SS_W(4 * (ss_res_word[b] + k));
            SS_W(4 * (ss_res_word[b] + k)) = w[k];
        }
        memcpy(pre, ps1ram, PS1_RAM_SIZE);
        judge(3, 0, &differ);
        c_bad++;
    }
    /* one stored result word wrong, the four combined words then sealed over the wrong word (as Save_image_seal would have): only that block's own check
     * can tell, 3 (a mutant that drops one of the three result comparisons passes this image) */
    for (i = 0; i < 18 * 4; i++) {
        valid_world(300 + i, i % 3u);
        a = (i / 3u) % 6u;
        k = i % 3u;
        SS_W(4 * (ss_res_word[a] + k)) ^= rnd() | 1u;
        ss_reseal();
        memcpy(pre, ps1ram, PS1_RAM_SIZE);
        judge(3, 0, &differ);
        c_bad++;
    }
    /* random images */
    for (i = 0; i < 50; i++) {
        valid_world(500 + i, 0);
        for (t = 0; t < 0x1F00; t++) {
            ps1ram[SS_RING + t] = (u8)rnd();
        }
        memcpy(pre, ps1ram, PS1_RAM_SIZE);
        judge(3, 0, &differ);
        c_bad++;
    }
    FT_CHECK(c_valid > 4 && c_bad > 6000);
    FT_CHECK(differ == 0);
    for (i = 0; i < FLAW_N; i++) {
        differ = 0;
        ss_flaw = FLAWS[i];
        lit_flaw_now = FLAWS[i];
        lit_fail = 0;
        literal_rows(1);
        if (lit_fail == 0) {
            fprintf(stderr, "Save_image_check: flaw %u not detected by the literal rows\n", FLAWS[i]);
        }
        FT_CHECK(lit_fail > 0);
        run_world(7, 0, 1, &differ);
        if (!differ) {
            fprintf(stderr, "Save_image_check: flaw %u not detected\n", FLAWS[i]);
        }
        FT_CHECK(differ);
    }
    ss_flaw = 0;
}
