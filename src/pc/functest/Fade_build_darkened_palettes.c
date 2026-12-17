/* Equivalence test of `Fade_build_darkened_palettes` (MATCHING since m7-swfix23) (src/main/game_80017618.c): writes the darkened copy of two 128-colour runs of the palette image
 * Fade_palette_image. The expectation comes from the original asm, read instruction by instruction (Fade_build_darkened_palettes.s of the matching build's split):
 *
 *   - the fade level is a signed halfword (lh) at Game_fade_level; the two thresholds are unsigned compares (sltiu) against 0x41 and 0x21 of that
 *     sign-extended value, so a negative level is a huge unsigned one: the colours are copied unchanged, as for every level above 0x40;
 *   - the palette base is t4 = Fade_palette_image and the destination base t5 = t4 + 0x4000 bytes (0x2000 colours on); two runs (t2 = 0, 1) of 128
 *     colours (a3 = 0..0x7F); the run's table entry is at Fade_palette_runs + 4 * run: a halfword x there and a halfword y at D_80097A3A + 4 * run
 *     (so the entry is {x, y, ...} at stride 4), and the colour index is (y << 8) + i + x, each halfword zero-extended (lhu), the address
 *     base + 2 * index, the same index into the destination;
 *   - the colour p (lhu): r = bits 0..4, g = 5..9, b = 10..14, the mask bit 0x8000 kept in t1; levels 0..0x40: level below 0x21 subtracts 0x12
 *     from each channel, 0x21..0x40 subtracts 8, a negative channel becomes 0 (bgez), the colour is rebuilt as mask | b << 10 | g << 5 | r;
 *     above 0x40 (or negative) p is stored as it was (all 16 bits, the mask bit included);
 *   - the loop order is run 0 (all 128) then run 1, each colour read, then written; the destination is not read for a run unless its index
 *     reaches 0x2000: then it reads what an earlier run (or an earlier colour) wrote.
 *
 * Two independent expectations per call: (1) by construction: each destination colour is `darken(source colour, level)` computed per channel
 * from the rule above (a table-free formula), applied run by run to a shadow image, including the case where run 1 reads run 0's output
 * (twice darkened); the rest of the area keeps its sentinel; (2) `asm_model()`, the asm's registers over a shadow copy of the area. Neither
 * calls the C. Synthetic data in `ps1ram` at the data symbols' offsets. */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdio.h>
#include <string.h>

void Fade_build_darkened_palettes(void);

#define LEVEL_OFF 0x000C1B70u /* Game_fade_level, s16 */
#define ENTRY_OFF 0x00097A38u /* Fade_palette_runs: {x0, y0, x1, y1} halfwords (D_80097A3A is +2) */
#define PAL_OFF 0x0008F168u   /* Fade_palette_image */
#define AREA 0x8800u          /* up to colour 0x4400: ends before ENTRY_OFF */

static u8 shadow[AREA];
static u8 want_img[AREA];

static u32 rng_state = 0x179FCu;
static u32 rng(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}

static u16 rd16(const u8 *p) {
    u16 v;
    memcpy(&v, p, 2);
    return v;
}

static void wr16(u8 *p, u16 v) {
    memcpy(p, &v, 2);
}

static u16 entry(u32 k) { /* halfword k of the table at Fade_palette_runs */
    return rd16(ps1ram + ENTRY_OFF + 2 * k);
}

/* the asm on a byte image of the area (offsets from PAL_OFF) */
static void asm_model(u8 *img, u32 lvl16) {
    s32 t3 = (s32)(s16)lvl16; /* lh */
    u32 t4 = 0;
    u32 t5 = t4 + 0x4000;
    u32 t2, a3;
    for (t2 = 0; t2 < 2; t2++) {
        u32 t0 = t2 << 2;
        for (a3 = 0; a3 < 0x80; a3++) {
            u32 v0 = (u32)entry((t0 + 2) / 2) << 8; /* lhu D_80097A3A + t0 */
            u32 v1 = a3 + entry(t0 / 2);            /* lhu Fade_palette_runs + t0 */
            u32 a1, a2, a0, t1;
            v0 += v1;
            v0 <<= 1;
            v0 += t4;
            a1 = rd16(img + v0);
            a2 = a1 & 0x1F;
            v1 = (a1 >> 5) & 0x1F;
            a0 = (a1 >> 10) & 0x1F;
            t1 = a1 & 0x8000;
            if ((u32)t3 < 0x41) {
                s32 s2 = (s32)a2, s1 = (s32)v1, s0 = (s32)a0;
                if ((u32)t3 < 0x21) {
                    s2 -= 0x12;
                    s1 -= 0x12;
                    s0 -= 0x12;
                } else {
                    s2 -= 8;
                    s1 -= 8;
                    s0 -= 8;
                }
                if (s2 < 0)
                    s2 = 0; /* bgez keeps a non-negative one */
                if (s1 < 0)
                    s1 = 0;
                if (s0 < 0)
                    s0 = 0;
                a1 = t1 | ((u32)s0 << 10);
                a1 |= (u32)s1 << 5;
                a1 |= (u32)s2;
            }
            v0 = entry(t0 / 2);
            v1 = (u32)entry((t0 + 2) / 2);
            v0 = a3 + v0;
            v1 <<= 8;
            v1 += v0;
            v1 <<= 1;
            v1 += t5;
            wr16(img + v1, (u16)a1);
        }
    }
}

/* the rule, per colour, written the other way round: subtract a delta from each 5-bit channel and floor at zero */
static u16 darken(u16 p, s32 lvl) {
    u16 out;
    u32 d, r, g, b;
    if (lvl < 0 || lvl > 0x40)
        return p;
    d = lvl <= 0x20 ? 0x12 : 8;
    r = p & 0x1F;
    g = (p >> 5) & 0x1F;
    b = (p >> 10) & 0x1F;
    r = r > d ? r - d : 0;
    g = g > d ? g - d : 0;
    b = b > d ? b - d : 0;
    out = (u16)((p & 0x8000) | (b << 10) | (g << 5) | r);
    return out;
}

static void init_area(u32 tag) {
    u32 i;
    for (i = 0; i < AREA; i += 2)
        wr16(ps1ram + PAL_OFF + i, (u16)(0x5A5Au ^ (i * 0x9E37u) ^ (tag * 0x85EBu))); /* sentinel and "source" until the case overwrites it */
}

static void set_entry(u32 run, u32 x, u32 y) {
    wr16(ps1ram + ENTRY_OFF + 4 * run, (u16)x);
    wr16(ps1ram + ENTRY_OFF + 4 * run + 2, (u16)y);
}

/* One call: level `lvl16` (the halfword as stored), runs at (x0, y0) and (x1, y1); the colours of the area are whatever `init_area` and the
 * caller left. `cols` (optional) is 256 colours written to the two runs' sources first. */
static void run_case(u32 lvl16, u32 x0, u32 y0, u32 x1, u32 y1, const u16 *cols) {
    u8 *pal = ps1ram + PAL_OFF;
    u32 run, i, mism = 0;
    s32 lvl = (s32)(s16)lvl16;

    set_entry(0, x0, y0);
    set_entry(1, x1, y1);
    wr16(ps1ram + LEVEL_OFF, (u16)lvl16);
    if (cols)
        for (run = 0; run < 2; run++) {
            u32 x = run ? x1 : x0, y = run ? y1 : y0;
            for (i = 0; i < 0x80; i++)
                wr16(pal + 2 * ((y << 8) + i + x), cols[run * 0x80 + i]); /* PS1-layout: two bytes per palette entry */
        }

    memcpy(shadow, pal, AREA);
    asm_model(shadow, lvl16);

    /* by construction: run by run on a copy; colour index idx = (y << 8) + x + i, source and destination at the same index */
    memcpy(want_img, pal, AREA);
    for (run = 0; run < 2; run++) {
        u32 x = run ? x1 : x0, y = run ? y1 : y0;
        for (i = 0; i < 0x80; i++) {
            u32 idx = (y << 8) + x + i;
            wr16(want_img + 0x4000 + 2 * idx, darken(rd16(want_img + 2 * idx), lvl));
        }
    }

    Fade_build_darkened_palettes();

    for (i = 0; i < AREA; i += 2)
        if (rd16(pal + i) != rd16(shadow + i)) {
            fprintf(stderr, "Fade_build_darkened_palettes(level 0x%04X, runs (%u,%u) (%u,%u)): the asm's loops: colour at area offset 0x%X got 0x%04X, want 0x%04X\n",
                    lvl16, x0, y0, x1, y1, i, rd16(pal + i), rd16(shadow + i));
            mism = 1;
            break;
        }
    FT_CHECK(!mism);
    mism = 0;
    for (i = 0; i < AREA; i += 2)
        if (rd16(pal + i) != rd16(want_img + i)) {
            fprintf(stderr, "Fade_build_darkened_palettes(level 0x%04X, runs (%u,%u) (%u,%u)): by construction: colour at area offset 0x%X got 0x%04X, want 0x%04X\n",
                    lvl16, x0, y0, x1, y1, i, rd16(pal + i), rd16(want_img + i));
            mism = 1;
            break;
        }
    FT_CHECK(!mism);
}

void functest_Fade_build_darkened_palettes(void) {
    static const u32 LEVELS[] = {0x0000, 0x0001, 0x0010, 0x0020, 0x0021, 0x0022, 0x003F, 0x0040, 0x0041, 0x0042, 0x0100, 0x7FFF, 0x8000, 0xFFFE, 0xFFFF};
    static u16 cols[256];
    unsigned li, call, k;
    u32 tag = 1, i;

    memset(ps1ram + PAL_OFF, 0, AREA);
    memset(ps1ram + ENTRY_OFF, 0, 16);
    wr16(ps1ram + LEVEL_OFF, 0);

    /* every 16-bit colour (65,536 = 256 calls of two 128-colour runs) at the levels around both thresholds and one negative level: the channel
     * edges (a channel equal to, one above and one below each delta), the mask bit on and off, the clamp, and the unchanged colours above 0x40 */
    {
        static const u32 SWEEP[] = {0x0000, 0x0010, 0x0020, 0x0021, 0x0040, 0x0041, 0x8000};
        for (li = 0; li < sizeof(SWEEP) / sizeof(SWEEP[0]); li++)
            for (call = 0; call < 256; call++) {
                for (i = 0; i < 256; i++)
                    cols[i] = (u16)(call * 256 + i);
                init_area(tag++);
                run_case(SWEEP[li], 3, 1, 0x7F, 5, cols);
            }
    }

    /* every level of the edge list on random colours */
    for (li = 0; li < sizeof(LEVELS) / sizeof(LEVELS[0]); li++) {
        for (i = 0; i < 256; i++)
            cols[i] = (u16)rng();
        init_area(tag++);
        run_case(LEVELS[li], 0, 0, 0x80, 2, cols);
    }

    /* the table's layout: x and y of each entry at stride 4 (Fade_palette_runs + 4 * run, D_80097A3A + 4 * run), the runs apart, swapped, overlapping */
    for (i = 0; i < 256; i++)
        cols[i] = (u16)(0x7FFF - 0x81 * i);
    init_area(tag++);
    run_case(0x30, 0x10, 0x03, 0x00, 0x04, cols);
    init_area(tag++);
    run_case(0x30, 0x00, 0x04, 0x10, 0x03, cols);
    init_area(tag++);
    run_case(0x30, 0x40, 0x00, 0x00, 0x00, cols); /* run 1 begins inside run 0's colours: both read the source image */
    init_area(tag++);
    run_case(0x10, 0x00, 0x00, 0x00, 0x00, cols); /* the same run twice: the second pass writes the same values */

    /* run 1 reads run 0's output: index (0x20 << 8) is 0x2000, the first destination colour; the second pass darkens it again */
    {
        static const u32 ALIAS_LEVELS[] = {0x10, 0x20, 0x21, 0x40, 0x41};
        for (li = 0; li < 5; li++) {
            for (i = 0; i < 256; i++)
                cols[i] = (u16)rng();
            init_area(tag++);
            run_case(ALIAS_LEVELS[li], 0x00, 0x00, 0x00, 0x20, cols);
        }
    }
    init_area(tag++);
    run_case(0x10, 0x20, 0x00, 0x20, 0x20, NULL); /* partly: run 1 reads (x + 0x20) of the destination run 0 wrote */

    /* random positions (colour index below 0x2200) and levels, with the sources random as well */
    for (k = 0; k < 300; k++) {
        u32 x0 = rng() % 0x180, y0 = rng() % 0x21, x1 = rng() % 0x180, y1 = rng() % 0x21;
        u32 lvl = (rng() & 3) ? (rng() % 0x50) : (rng() & 0xFFFF);
        for (i = 0; i < 256; i++)
            cols[i] = (u16)rng();
        init_area(tag++);
        run_case(lvl, x0, y0, x1, y1, cols);
    }

    memset(ps1ram + PAL_OFF, 0, AREA);
    memset(ps1ram + ENTRY_OFF, 0, 16);
    wr16(ps1ram + LEVEL_OFF, 0);
}
