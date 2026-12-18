/* Equivalence test of the FUNCTIONAL `Cd_flush_marked_image_pages` (src/main/game_80017618.c): copies the 0x200-byte image pages the loader marked in a bit set.
 * The expectation comes from the original asm, read instruction by instruction (Cd_flush_marked_image_pages.s of the matching build's split):
 *
 *   - the set is the word at Cd_image_marked_pages (loaded once into t9), the page pointer starts at D_800AD168 (t6) and its limit is that + 0x4000 (t7);
 *   - per page: bit 0 of the set (andi 1) picks it; a marked page is copied as 16 blocks of 32 bytes (eight word loads, then eight stores 0x4000
 *     bytes on from the source; the inner loop compares the source pointer against page + 0x1E0 *before* its delay slot adds 0x20, so the
 *     block at +0x1E0 is the sixteenth and last one: 0x200 bytes, not 0x1E0);
 *   - after each page (marked or not) the pointer advances 0x200 and the set shifts right by one, logically (srl), and the loop ends when the
 *     pointer reaches the limit: 32 pages, bit 31 is the last page; the compare also precedes the shift's delay slot;
 *   - at the end the word at Cd_image_marked_pages is stored as zero.
 *
 * Two independent expectations per call: (1) by construction: a marked page's destination equals its source, an unmarked page's destination keeps
 * its sentinel, the sources are unchanged, the word beyond the 0x8000-byte area on both sides is intact, and the set reads zero; (2) `asm_model()`,
 * the asm's loops over a shadow copy of the area. Neither calls the C (which calls `Memory_copy_blocks32`, FUNCTIONAL C, tested on its own). The data is
 * synthetic, in `ps1ram` at the data symbols' offsets. */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdio.h>
#include <string.h>

void Cd_flush_marked_image_pages(void);

#define SET_OFF 0x00098868u /* the data symbol Cd_image_marked_pages (a word) */
#define PAGES_OFF 0x000AD168u /* the data symbol D_800AD168: 32 pages of 0x200 bytes, then their destinations */
#define AREA 0x8000u          /* sources (0x4000) and destinations (0x4000) */
#define GUARD 0x100u          /* intact bytes on both sides of the area */

static u8 shadow[GUARD + AREA + GUARD];
static u8 *area(void) {
    return ps1ram + PAGES_OFF - GUARD;
}

static u32 rng_state = 0x17734u;
static u32 rng(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}

static u32 rd(const u8 *p) {
    u32 v;
    memcpy(&v, p, 4);
    return v;
}

static void wr(u8 *p, u32 v) {
    memcpy(p, &v, 4);
}

/* the contents of source word k of page p (a formula: distinct per word) and the destination sentinel of word w of the area */
static u32 src_word(u32 p, u32 k) {
    return (((p << 16) | k) + 1u) * 0x9E3779B1u + 0x1234u;
}

static u32 sentinel(u32 w) {
    return 0xC3C3C3C3u ^ (w * 0x01000193u);
}

static void init_area(void) {
    u32 p, k, w;
    for (w = 0; w < (GUARD + AREA + GUARD) / 4; w++)
        wr(area() + 4 * w, sentinel(w));
    for (p = 0; p < 32; p++)
        for (k = 0; k < 0x80; k++)
            wr(ps1ram + PAGES_OFF + 0x200 * p + 4 * k, src_word(p, k));
}

/* the asm on a byte image (offsets are relative to the image start, whose first GUARD bytes precede the pages) */
static u32 asm_model(u8 *img, u32 t9) {
    u32 t6 = GUARD;           /* D_800AD168 */
    u32 t7 = t6 + 0x4000;
    do {
        u32 a0 = t6;
        if (t9 & 1) {
            u32 a1 = a0 + 0x1E0;
            for (;;) {
                u32 r[8];
                unsigned k;
                for (k = 0; k < 8; k++)
                    r[k] = rd(img + a0 + 4 * k);
                for (k = 0; k < 8; k++)
                    wr(img + a0 + 0x4000 + 4 * k, r[k]);
                if (a1 == a0) { /* the branch reads a0 before the delay slot's add */
                    a0 += 0x20;
                    break;
                }
                a0 += 0x20;
            }
        }
        t6 += 0x200;
        t9 >>= 1; /* srl: logical */
    } while (t6 != t7);
    return 0; /* the word Cd_image_marked_pages is stored as zero */
}

static void run_case(u32 set) {
    u8 *a = area();
    u32 p, k;
    int ok;
    u32 after;

    init_area();
    memcpy(shadow, a, sizeof(shadow));
    asm_model(shadow, set);
    wr(ps1ram + SET_OFF, set);

    Cd_flush_marked_image_pages();

    ok = memcmp(a, shadow, sizeof(shadow)) == 0;
    if (!ok) {
        u32 i;
        for (i = 0; i < sizeof(shadow); i++)
            if (a[i] != shadow[i]) {
                fprintf(stderr, "Cd_flush_marked_image_pages(set 0x%08X): the asm's loops: first difference at area offset 0x%X: got 0x%02X, want 0x%02X\n", set,
                        i, a[i], shadow[i]);
                break;
            }
    }
    FT_CHECK(ok);

    after = rd(ps1ram + SET_OFF);
    if (after != 0)
        fprintf(stderr, "Cd_flush_marked_image_pages(set 0x%08X): the set reads 0x%08X afterwards, the asm stores 0\n", set, after);
    FT_CHECK(after == 0);

    /* by construction: page p of the destination is its source (marked) or still the sentinel; sources intact; the guards intact */
    ok = 1;
    for (p = 0; p < 32 && ok; p++) {
        int marked = (int)((set >> p) & 1);
        for (k = 0; k < 0x80; k++) {
            u32 dst_word = (GUARD + 0x4000 + 0x200 * p + 4 * k) / 4;
            u32 want = marked ? src_word(p, k) : sentinel(dst_word);
            u32 got = rd(a + GUARD + 0x4000 + 0x200 * p + 4 * k);
            u32 src_got = rd(a + GUARD + 0x200 * p + 4 * k);
            if (got != want || src_got != src_word(p, k)) {
                fprintf(stderr, "Cd_flush_marked_image_pages(set 0x%08X): page %u word %u: destination 0x%08X (want 0x%08X), source 0x%08X (want 0x%08X)\n", set,
                        p, k, got, want, src_got, src_word(p, k));
                ok = 0;
                break;
            }
        }
    }
    for (k = 0; k < GUARD / 4 && ok; k++)
        if (rd(a + 4 * k) != sentinel(k) || rd(a + GUARD + AREA + 4 * k) != sentinel((GUARD + AREA) / 4 + k)) { /* PS1-layout */
            fprintf(stderr, "Cd_flush_marked_image_pages(set 0x%08X): a guard word %u changed\n", set, k);
            ok = 0;
        }
    FT_CHECK(ok);
}

void functest_Cd_flush_marked_image_pages(void) {
    static const u32 EDGE[] = {0u, 1u, 2u, (1u << 31), 0x40000000u, 0xFFFFFFFFu, 0x7FFFFFFFu, 0x55555555u, 0xAAAAAAAAu,
                               0x0000FFFFu, 0xFFFF0000u, 0x00010001u, ((1u << 31) | 1u), 0x0F0F0F0Fu};
    unsigned i;

    memset(ps1ram + PAGES_OFF - GUARD, 0, GUARD + AREA + GUARD);
    wr(ps1ram + SET_OFF, 0);

    for (i = 0; i < sizeof(EDGE) / sizeof(EDGE[0]); i++)
        run_case(EDGE[i]);
    for (i = 0; i < 32; i++) {
        run_case(1u << i);          /* each page alone */
        run_case(~(1u << i));       /* every page but one */
    }
    for (i = 0; i < 80; i++)
        run_case(rng());
    memset(ps1ram + PAGES_OFF - GUARD, 0, GUARD + AREA + GUARD);
}
