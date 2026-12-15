/* Equivalence test of `Fade_draw_overlay` (src/main/game_80017618.c): draws the fade overlay, i.e. sets the colour of the buffer's full-screen
 * TILE and links the TILE and its draw-mode packet into the buffer's ordering table. Boot rung of `build/pc/fncov/default.json` (a leaf: no call).
 * The expectation comes from the original asm, read instruction by instruction (Fade_draw_overlay.s of the matching build's split):
 *
 *   - the halfword at Fade_overlay_enable is loaded signed; zero returns with nothing written (the frame is 0x18 bytes, no store);
 *   - otherwise the buffer index b is the unsigned byte at scratchpad 0 and the TILE array is Fade_overlay_tiles (0x10 bytes per element), the draw-mode array
 *     Fade_overlay_draw_modes (0x0C bytes per element); the low byte of the halfword at Fade_overlay_colour is stored three times, at TILE[b] + 4, + 5 and + 6 (r0, g0, b0; the
 *     scratchpad byte and the colour are reloaded for each store);
 *   - D_80098934 holds the address of the display buffer; its word at +0x74 is the second ordering-table entry (the tag word: 24-bit link in the low bits,
 *     the length byte above). Linking the TILE: TILE[b].tag gets the entry's link (its length byte kept); the entry gets the address of the TILE as its link (its length byte kept);
 *     then the draw-mode packet DR[b] the same way: DR[b].tag gets the entry's link, and the entry's link becomes DR[b]'s address.
 *     Result: entry -> DR[b] -> TILE[b] -> the old link; every length byte keeps its value;
 *   - b is not limited (the asm indexes with whatever byte the scratchpad holds), so for b >= 2 the element lies beyond the two the game uses.
 *
 * Two independent expectations per call: (1) by construction, field by field (colour bytes, link addresses, length bytes) for every b whose written words do
 * not overlap each other; (2) `asm_model()`, the asm's loads and stores in order on a shadow image, for every b including the overlapping ones. Neither calls
 * the C. Synthetic data in `ps1ram` at the data symbols' offsets, the display buffer at a place of its own; every byte of the window is a sentinel. */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "psyq/libgpu.h"
#include "ps1ptr.h"
#include "runtime.h"

#define SIGN_BIT (1u << 31)

/* an OT tag word's link, through libgpu.h's accessors on a local copy (the link math is the header's, C6) */
static u32 tag_link(u32 w) {
    return getaddr(&w);
}
static u32 tag_with_link(u32 w, u32 link) {
    setaddr(&w, link);
    return w;
}

#include <stdio.h>
#include <string.h>

void Fade_draw_overlay(void);

#define OFF_ENABLE 0x00098A70u /* Fade_overlay_enable: s16 */
#define OFF_COLOR 0x00098A76u  /* Fade_overlay_colour: u16 */
#define OFF_PTR 0x00098934u    /* D_80098934: address of the display buffer */
#define OFF_TILE 0x00098A28u   /* Fade_overlay_tiles: TILE[], 0x10 each */
#define OFF_DR 0x00098A10u     /* Fade_overlay_draw_modes: DR_MODE[], 0x0C each */
#define WIN_LO 0x00098900u     /* window: covers the variables and 256 elements of both arrays */
#define WIN_LEN 0x1200u
#define DB 0x00100000u /* the display buffer */
#define DB_WIN (DB + 0x60u)
#define DB_WIN_LEN 0x40u

static u8 shadow[PS1_RAM_SIZE];
static u8 want[PS1_RAM_SIZE];

static u32 rng_state = 0x17B24u;
static u32 rng(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}

static u32 rd32(const u8 *img, u32 off) {
    u32 v;
    memcpy(&v, img + off, 4);
    return v;
}
static void wr32(u8 *img, u32 off, u32 v) {
    memcpy(img + off, &v, 4);
}
static u16 rd16(const u8 *img, u32 off) {
    u16 v;
    memcpy(&v, img + off, 2);
    return v;
}
static void wr16(u8 *img, u32 off, u16 v) {
    memcpy(img + off, &v, 2);
}
static u32 strip(u32 a) {
    return a & PS1_RAM_MASK;
}

/* the asm on a shadow image; `buf` is the scratchpad byte, `ptr` the word at D_80098934 (read from the image) */
static void asm_model(u8 *img, u8 buf) {
    u32 a1, v1, v0, a0;

    if ((s16)rd16(img, OFF_ENABLE) == 0)
        return;
    img[OFF_TILE + 4 + (u32)buf * 16u] = (u8)rd16(img, OFF_COLOR);
    img[OFF_TILE + 5 + (u32)buf * 16u] = (u8)rd16(img, OFF_COLOR);
    img[OFF_TILE + 6 + (u32)buf * 16u] = (u8)rd16(img, OFF_COLOR);
    a1 = rd32(img, OFF_PTR);
    v1 = PS1_KSEG0_BASE + OFF_TILE + (u32)buf * 16u;
    a0 = rd32(img, strip(v1));
    v0 = rd32(img, strip(a1) + 0x74);
    a0 = tag_with_link(a0, tag_link(v0));
    wr32(img, strip(v1), a0);
    v1 = tag_link(v1);
    v0 = (u32)buf * 12u;
    a0 = rd32(img, strip(a1) + 0x74);
    a0 = tag_with_link(a0, v1);
    v0 += PS1_KSEG0_BASE + OFF_DR;
    wr32(img, strip(a1) + 0x74, a0);
    v1 = rd32(img, strip(v0));
    a0 = tag_link(a0);
    v1 = tag_with_link(v1, a0);
    wr32(img, strip(v0), v1);
    v1 = rd32(img, strip(a1) + 0x74);
    v0 = tag_link(v0);
    v1 = tag_with_link(v1, v0);
    wr32(img, strip(a1) + 0x74, v1);
}

static int overlap(u32 a, u32 alen, u32 b, u32 blen) {
    return a < b + blen && b < a + alen;
}

/* by construction, field by field; returns 0 when the words this index writes overlap each other or the three variables (the model alone judges those) */
static int construct(u8 *img, u8 buf, u16 color, u32 ot_old, u32 tile_tag_old, u32 dr_tag_old) {
    u32 tile = OFF_TILE + (u32)buf * 16u, dr = OFF_DR + (u32)buf * 12u, ot = DB + 0x74u;
    u32 tile_ps1 = tag_link(PS1_KSEG0_BASE + tile), dr_ps1 = tag_link(PS1_KSEG0_BASE + dr);
    u32 old_link = tag_link(ot_old);

    /* the written words: TILE tag [tile, +4), rgb [tile + 4, +3), DR tag [dr, +4); the entry at the display buffer is elsewhere */
    if (overlap(tile, 4, dr, 4) || overlap(tile + 4, 3, dr, 4) || overlap(tile, 7, OFF_ENABLE, 2) || overlap(tile, 7, OFF_COLOR, 2) || overlap(tile, 7, OFF_PTR, 4) ||
        overlap(dr, 4, OFF_ENABLE, 2) || overlap(dr, 4, OFF_COLOR, 2) || overlap(dr, 4, OFF_PTR, 4))
        return 0;
    img[tile + 4] = (u8)color;
    img[tile + 5] = (u8)color;
    img[tile + 6] = (u8)color;
    /* tile -> old link; DR -> tile; entry -> DR; the length bytes stay */
    wr32(img, tile, tag_with_link(tile_tag_old, old_link));
    wr32(img, dr, tag_with_link(dr_tag_old, tile_ps1));
    wr32(img, ot, tag_with_link(ot_old, dr_ps1));
    return 1;
}

static void run_case(s16 enable, u16 color, u8 buf, u32 ptr_word, u32 ot_old, u32 tile_tag_old, u32 dr_tag_old, u32 tag) {
    u32 i, bad = 0;
    int ok, by_c;
    u8 scratch[PS1_SCRATCH_SIZE];

    for (i = 0; i < WIN_LEN; i++)
        ps1ram[WIN_LO + i] = (u8)(((i * 0x2B + tag * 0x1D) & 0x7F) | 0x80);
    for (i = 0; i < DB_WIN_LEN; i++)
        ps1ram[DB_WIN + i] = (u8)(((i * 0x3 + tag) & 0x7F) | 0x80);
    wr16(ps1ram, OFF_ENABLE, (u16)enable);
    wr16(ps1ram, OFF_COLOR, color);
    wr32(ps1ram, OFF_PTR, ptr_word);
    wr32(ps1ram, OFF_TILE + (u32)buf * 16u, tile_tag_old);
    wr32(ps1ram, OFF_DR + (u32)buf * 12u, dr_tag_old);
    wr32(ps1ram, DB + 0x74u, ot_old);
    g_scratch[0] = buf;
    memcpy(scratch, g_scratch, sizeof scratch);

    memcpy(shadow + WIN_LO, ps1ram + WIN_LO, WIN_LEN);
    memcpy(shadow + DB_WIN, ps1ram + DB_WIN, DB_WIN_LEN);
    memcpy(want + WIN_LO, ps1ram + WIN_LO, WIN_LEN);
    memcpy(want + DB_WIN, ps1ram + DB_WIN, DB_WIN_LEN);
    asm_model(shadow, buf);
    if (enable != 0) {
        by_c = construct(want, buf, color, ot_old, tile_tag_old, dr_tag_old);
        if (by_c)
            FT_CHECK(memcmp(shadow + WIN_LO, want + WIN_LO, WIN_LEN) == 0 && memcmp(shadow + DB_WIN, want + DB_WIN, DB_WIN_LEN) == 0);
    }
    /* what the C must leave: the model's result (equal to the construction where that applies) */
    memcpy(want + WIN_LO, shadow + WIN_LO, WIN_LEN);
    memcpy(want + DB_WIN, shadow + DB_WIN, DB_WIN_LEN);

    Fade_draw_overlay();

    FT_CHECK(memcmp(g_scratch, scratch, sizeof scratch) == 0);
    ok = memcmp(ps1ram + WIN_LO, want + WIN_LO, WIN_LEN) == 0 && memcmp(ps1ram + DB_WIN, want + DB_WIN, DB_WIN_LEN) == 0;
    if (!ok) {
        for (i = 0; i < WIN_LEN; i++)
            if (ps1ram[WIN_LO + i] != want[WIN_LO + i]) {
                bad = WIN_LO + i;
                break;
            }
        if (!bad)
            for (i = 0; i < DB_WIN_LEN; i++)
                if (ps1ram[DB_WIN + i] != want[DB_WIN + i]) {
                    bad = DB_WIN + i;
                    break;
                }
        fprintf(stderr, "Fade_draw_overlay: case %u (enable %d color 0x%04X buf %u): 0x%X: got 0x%02X want 0x%02X\n", tag, enable, color, buf, bad, ps1ram[bad],
                want[bad]);
    }
    FT_CHECK(ok);
}

void functest_Fade_draw_overlay(void) {
    static const u16 COLORS[] = {0u, 1u, 0x7Fu, 0x80u, 0xFFu, 0x100u, 0x1FFu, 0x8000u, 0xFF00u, 0xFFFFu, 0xA55Au};
    static const u32 LINKS[] = {0x00000000u, 0x00000001u, 0x00FFFFFFu, 0x00800000u, 0x00098A28u, 0x00AAAAAAu};
    static const u32 LENS[] = {0x00000000u, 0x01000000u, 0x5A000000u, SIGN_BIT, 0xFFu << PSX_TAG_LEN_SHIFT};
    enum { NC = sizeof(COLORS) / sizeof(COLORS[0]), NL = sizeof(LINKS) / sizeof(LINKS[0]), NLEN = sizeof(LENS) / sizeof(LENS[0]) };
    u32 tag = 1, i, j, k, b;
    u8 old_packets[WIN_LEN], old_db[DB_WIN_LEN], old_scratch[PS1_SCRATCH_SIZE];

    /* The two windows change on every case. Keep the rest of the entry image in want. */
    memcpy(want, ps1ram, PS1_RAM_SIZE);
    memcpy(old_packets, ps1ram + WIN_LO, WIN_LEN);
    memcpy(old_db, ps1ram + DB_WIN, DB_WIN_LEN);
    memcpy(old_scratch, g_scratch, sizeof old_scratch);

    /* disabled: nothing may change (the enable word 0 with every colour, and the buffers 0 and 1) */
    for (i = 0; i < NC; i++)
        for (b = 0; b < 2; b++)
            run_case(0, COLORS[i], (u8)b, PS1_KSEG0_BASE + DB, 0x5A123456u, 0xA5654321u, 0x3C0F0F0Fu, tag++);

    /* enabled, the buffers the game uses, every colour edge, every link and length edge of the entry */
    for (b = 0; b < 2; b++)
        for (i = 0; i < NC; i++)
            for (j = 0; j < NL; j++)
                for (k = 0; k < NLEN; k++)
                    run_case(1, COLORS[i], (u8)b, PS1_KSEG0_BASE + DB, LINKS[j] | LENS[k], 0xA5000000u | LINKS[(j + 1) % NL], LENS[(k + 2) % NLEN] | LINKS[(j + 3) % NL], tag++);

    /* the enable halfword's other non-zero values (it is loaded signed: 0x8000 is non-zero) and the display buffer through KSEG1 */
    {
        static const s16 EN[] = {1, 2, 0x7FFF, -0x7FFF - 1, -1, 0x100, 0x0100};
        for (i = 0; i < sizeof(EN) / sizeof(EN[0]); i++)
            run_case(EN[i], 0x1234u, (u8)(i & 1u), ((i & 1u) ? PS1_KSEG1_BASE : PS1_KSEG0_BASE) + DB, 0x77ABCDEFu, 0x11223344u, 0x55667788u, tag++);
    }

    /* every buffer byte, 0..255 (the asm does not limit it): both expectations, or the model where the words overlap */
    for (b = 0; b < 256; b++) {
        run_case(1, (u16)(0x0100u | (b ^ 0xA5u)), (u8)b, PS1_KSEG0_BASE + DB, 0x42000000u | tag_link(b * 0x010203u), rng(), rng(), tag++);
        run_case(1, (u16)rng(), (u8)b, PS1_KSEG1_BASE + DB, rng(), rng(), rng(), tag++);
    }

    /* random */
    for (i = 0; i < 300; i++)
        run_case((s16)((i % 7 == 0) ? 0 : rng() | 1u), (u16)rng(), (u8)(rng() & 1u), PS1_KSEG0_BASE + DB, rng(), rng(), rng(), tag++);

    memcpy(want + WIN_LO, old_packets, WIN_LEN);
    memcpy(want + DB_WIN, old_db, DB_WIN_LEN);
    memcpy(ps1ram + WIN_LO, old_packets, WIN_LEN);
    memcpy(ps1ram + DB_WIN, old_db, DB_WIN_LEN);
    memcpy(g_scratch, old_scratch, sizeof old_scratch);
    FT_CHECK(memcmp(ps1ram, want, PS1_RAM_SIZE) == 0);
    FT_CHECK(memcmp(g_scratch, old_scratch, sizeof old_scratch) == 0);
}
