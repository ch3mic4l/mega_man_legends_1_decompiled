/* Equivalence test of `Load_screen_quads_init` (MATCHING since m7-swfix20; src/main/game_80017618.c): fills in the texture coordinates and texture pages of the two sets of
 * ten textured quads (POLY_FT4, 0x28 bytes each) at Load_screen_quads. Stage-load rung of `build/pc/fncov/default.json`.
 * The expectation comes from the original asm, read instruction by instruction (Load_screen_quads_init.s of the matching build's split):
 *
 *   - two sets (outer counter 0..1, the set base advancing 0x190 bytes), ten quads each (inner counter 0..9, the quad advancing 0x28 bytes): the
 *     packet of quad (set, i) is at Load_screen_quads + 0x190 * set + 0x28 * i;
 *   - quad i of a set shows strip s = i for i < 5 (v start 0), s = i - 5 for i >= 5 (v start 0x77); the compare is signed, "i < 5";
 *   - the halfword at +0x16 (the texture page field) is stored as s (so byte +0x16 = s, byte +0x17 = 0), in the delay slot of the branch on s == 4,
 *     i.e. for every quad whatever the branch does;
 *   - then eight byte stores: +0x0C u0 = 0, +0x0D v0 = v, +0x14 u1 = W, +0x15 v1 = v, +0x1C u2 = 0, +0x1D v2 = v + 0x78, +0x24 u3 = W, +0x25 v3 =
 *     v + 0x78, with W = 0x3F when s == 4 (the last strip is one pixel narrower) and 0x40 otherwise; v + 0x78 is 0x78 or 0xEF (no wrap);
 *   - nothing else is written: not the tag, the colour/code word, the x/y words, the clut halfword (+0x0E), the pad bytes (+0x1E, +0x1F), +0x26/+0x27.
 *
 * Two independent expectations: (1) by construction: the image the sentinel area becomes when each quad's strip picture is placed (strip s of
 * five: u 0..0x40, the fifth 0..0x3F; two rows of five, the second 0x77 down) and the page field set to the strip; (2) `asm_model()`, the asm's loops
 * on a shadow image. Neither calls the C. Synthetic data at the symbol's offset; the area (20 packets plus margins) is a sentinel with every byte in
 * 0xF0..0xFF before the call, a value the function never writes, so any stray, missing or misplaced store shows in the full-image compare; a second
 * run over the first run's output (idempotent), over all-zero and all-0xFF areas, and with sentinel bytes equal to the values it will write. */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdio.h>
#include <string.h>

void Load_screen_quads_init(void);

#define PKT_OFF 0x00098E70u /* Load_screen_quads */
#define PKT_SIZE 0x28u
#define NQUAD 20u
#define MARGIN 0x40u
#define AREA_LO (PKT_OFF - MARGIN)
#define AREA_LEN (NQUAD * PKT_SIZE + 2 * MARGIN)

static u8 shadow[AREA_LEN];
static u8 want[AREA_LEN];

static u32 rng_state = 0x196A0u;
static u32 rng(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}

/* the asm: set offset t0 += 0x190, quad offset a3 += 0x28, strip a0 and v start a1 from the signed compare of a2 with 5 */
static void asm_model(u8 *img) {
    s32 t1, a2;
    u32 t0, a3;

    for (t1 = 0, t0 = 0; t1 < 2; t1++, t0 += 0x190) {
        for (a2 = 0, a3 = 0; a2 < 10; a2++, a3 += 0x28) {
            u8 *p = img + MARGIN + t0 + a3;
            s32 a1, a0;

            if (a2 < 5) {
                a1 = 0;
                a0 = a2;
            } else {
                a1 = 0x77;
                a0 = a2 - 5;
            }
            p[0x16] = (u8)a0; /* the halfword store, low byte first (little-endian), in the delay slot */ /* PS1-layout */
            p[0x17] = (u8)((u32)a0 >> 8); /* PS1-layout */
            if (a0 == 4) {
                p[0x0C] = 0; /* PS1-layout */
                p[0x0D] = (u8)a1; /* PS1-layout */
                p[0x14] = 0x3F; /* PS1-layout */
                p[0x15] = (u8)a1; /* PS1-layout */
                p[0x1C] = 0; /* PS1-layout */
                p[0x1D] = (u8)(a1 + 0x78); /* PS1-layout */
                p[0x24] = 0x3F; /* PS1-layout */
            } else {
                p[0x0C] = 0; /* PS1-layout */
                p[0x0D] = (u8)a1; /* PS1-layout */
                p[0x14] = 0x40; /* PS1-layout */
                p[0x15] = (u8)a1; /* PS1-layout */
                p[0x1C] = 0; /* PS1-layout */
                p[0x1D] = (u8)(a1 + 0x78); /* PS1-layout */
                p[0x24] = 0x40; /* PS1-layout */
            }
            p[0x25] = (u8)(a1 + 0x78); /* PS1-layout */
        }
    }
}

/* by construction: strip s of a five-strip picture, 0x40 wide (the last 0x3F), 0x78 high, two rows of five quads per set, the second row 0x77 down */
static void by_construction(u8 *img) {
    u32 set, row, strip;

    for (set = 0; set < 2; set++)
        for (row = 0; row < 2; row++)
            for (strip = 0; strip < 5; strip++) {
                u8 *p = img + MARGIN + set * 10 * PKT_SIZE + (row * 5 + strip) * PKT_SIZE;
                u8 top = row ? 0x77 : 0;
                u8 right = strip == 4 ? 0x3F : 0x40;
                u8 bottom = (u8)(top + 0x78);

                p[0x16] = (u8)strip; /* texture page field, a halfword */ /* PS1-layout */
                p[0x17] = 0; /* PS1-layout */
                p[0x0C] = 0; /* top left */ /* PS1-layout */
                p[0x0D] = top; /* PS1-layout */
                p[0x14] = right; /* top right */ /* PS1-layout */
                p[0x15] = top; /* PS1-layout */
                p[0x1C] = 0; /* bottom left */ /* PS1-layout */
                p[0x1D] = bottom; /* PS1-layout */
                p[0x24] = right; /* bottom right */ /* PS1-layout */
                p[0x25] = bottom; /* PS1-layout */
            }
}

static void run_case(u32 mode, u32 tag) {
    u32 i;
    int ok;

    /* the starting image: mode 0 sentinels 0xF0.., 1 all zero, 2 all 0xFF, 3 bytes the function writes (0x40, 0x78, 0x77, 0x3F, 0, 4) at random */
    for (i = 0; i < AREA_LEN; i++) {
        u8 b;
        switch (mode) {
        case 1:
            b = 0;
            break;
        case 2:
            b = 0xFF;
            break;
        case 3: {
            static const u8 V[6] = {0x40, 0x78, 0x77, 0x3F, 0, 4};
            b = V[rng() % 6];
            break;
        }
        default:
            b = (u8)(0xF0 | ((i * 7 + tag * 5) & 0xF));
            break;
        }
        ps1ram[AREA_LO + i] = b;
    }
    memcpy(shadow, ps1ram + AREA_LO, AREA_LEN);
    memcpy(want, ps1ram + AREA_LO, AREA_LEN);
    by_construction(want);
    asm_model(shadow);
    FT_CHECK(memcmp(shadow, want, AREA_LEN) == 0);

    Load_screen_quads_init();

    ok = memcmp(ps1ram + AREA_LO, want, AREA_LEN) == 0;
    if (!ok) {
        for (i = 0; i < AREA_LEN; i++)
            if (ps1ram[AREA_LO + i] != want[i]) {
                fprintf(stderr, "Load_screen_quads_init (mode %u): +0x%X (packet %d +0x%X): got 0x%02X want 0x%02X\n", mode, i,
                        (int)(i - MARGIN) / (int)PKT_SIZE, (i - MARGIN) % PKT_SIZE, ps1ram[AREA_LO + i], want[i]);
                break;
            }
    }
    FT_CHECK(ok);
}

void functest_Load_screen_quads_init(void) {
    u32 k;

    /* hand-derived pins on the first call over sentinels: the page field of quads 0..4 is 0..4 and again 0..4, the last strip of each row is
     * 0x3F wide, the first row of a set starts at v 0, the second at 0x77 and ends at 0xEF */
    memset(ps1ram + AREA_LO, 0xF0, AREA_LEN);
    Load_screen_quads_init();
    for (k = 0; k < NQUAD; k++) {
        const u8 *p = ps1ram + PKT_OFF + k * PKT_SIZE;
        u32 i = k % 10, strip = i % 5;

        FT_CHECK(p[0x16] == strip && p[0x17] == 0); /* PS1-layout */
        FT_CHECK(p[0x0C] == 0 && p[0x1C] == 0); /* PS1-layout */
        FT_CHECK(p[0x14] == (strip == 4 ? 0x3F : 0x40) && p[0x24] == p[0x14]); /* PS1-layout */
        FT_CHECK(p[0x0D] == (i < 5 ? 0 : 0x77) && p[0x15] == p[0x0D]); /* PS1-layout */
        FT_CHECK(p[0x1D] == (i < 5 ? 0x78 : 0xEF) && p[0x25] == p[0x1D]); /* PS1-layout */
        /* nothing else of the packet is written */
        FT_CHECK(p[0] >= 0xF0 && p[1] >= 0xF0 && p[2] >= 0xF0 && p[3] >= 0xF0); /* the tag */ /* PS1-layout */
        FT_CHECK(p[4] >= 0xF0 && p[7] >= 0xF0);                                 /* colour and code */ /* PS1-layout */
        FT_CHECK(p[0x0E] >= 0xF0 && p[0x0F] >= 0xF0);                           /* the clut */ /* PS1-layout */
        FT_CHECK(p[0x1E] >= 0xF0 && p[0x1F] >= 0xF0 && p[0x26] >= 0xF0 && p[0x27] >= 0xF0); /* PS1-layout */
    }

    /* the four starting images, several times over the previous output (the function does not depend on what was there) */
    for (k = 0; k < 40; k++)
        run_case(k % 4, k);
    for (k = 0; k < 20; k++) {
        /* a second call over the first call's output */
        run_case(0, 100 + k);
        Load_screen_quads_init();
        FT_CHECK(memcmp(ps1ram + AREA_LO, want, AREA_LEN) == 0);
    }
}
