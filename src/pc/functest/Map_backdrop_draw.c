/* Equivalence test of `Map_backdrop_draw` (FAKEMATCH(ps1-split) since m7-mainpromo5; src/main/collide_moji_hud.c): draws the map's backdrop as two
 * Gouraud quads (POLY_G4) over the 320 x 240 screen and links them into the ordering table of D_80098934's display buffer. The expectation comes
 * from the original asm, read instruction by instruction (Map_backdrop_draw.s of the matching build's split), for each band i = 0, 1:
 *
 *   - p = the scratchpad word 0x70, which is advanced by 0x24 (one POLY_G4) first; the tag word 0x08000000 is stored at p and read back;
 *   - +4 = row i's word 0 of Map_backdrop_colors (16-byte rows) | 0x38000000; +0xC, +0x14, +0x1C = the row's words 1, 2, 3 (the last one loaded
 *     before D_80098934 and stored after the coordinates);
 *   - x0 (+8) = x2 (+0x18) = 0, x1 (+0x10) = x3 (+0x20) = 0x140, y0 (+0xA) = y1 (+0x12) = 120 i, y2 (+0x1A) = y3 (+0x22) = 120 (i + 1);
 *   - the link: tag = (tag & 0xFF000000) | (head & 0xFFFFFF), then head (the display buffer's word +0x78) = (head & 0xFF000000) | (p & 0xFFFFFF);
 *     the head is read through D_80098934 loaded once per band. The argument is not read.
 *
 * Two independent expectations: (1) by construction: the two quads' fields written from a description of the bands, the second quad 0x24 bytes on
 * and linked in front of the first; (2) `asm_model()`, the asm's steps in its order on a shadow image. Neither calls the C. Synthetic data in
 * `ps1ram`: the colour rows at the symbol's offset (syms.ld binds Map_backdrop_colors to ps1ram + 0x9806C), the display buffer and the primitives at
 * arbitrary offsets, random words and edge values of the head word; the primitive pointer in the KSEG0 and the KSEG1 form. The windows around
 * every area are compared after each call, so a stray store shows. The four RAM windows and the scratchpad bytes 0x60..0x7F are saved first and
 * restored exactly at the end (checked), so the tests that run after this one see what they saw before. */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "psyq/libgpu.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdio.h>
#include <string.h>

typedef struct RectU16 RectU16;
void Map_backdrop_draw(RectU16 *unused);

#define OFF_PTR 0x00098934u /* D_80098934: the display buffer's address */
#define OFF_COL 0x0009806Cu /* Map_backdrop_colors: two rows of four words */
#define DB 0x00100000u
#define PRIM 0x00120010u

enum { NWIN = 4 };
static const struct {
    u32 lo, len;
} win[NWIN] = {
    {0x00098930u, 0x10u},  /* around the pointer variable */
    {OFF_COL - 0x10u, 0x40u}, /* the colour rows, which must not change */
    {DB + 0x70u, 0x20u},   /* the head word at +0x78 and its neighbours */
    {PRIM - 0x10u, 0x70u}, /* the two primitives (0x48 bytes) and margins */
};

static u8 shadow[PS1_RAM_SIZE];
static u8 want[PS1_RAM_SIZE];
static u8 saved[PS1_RAM_SIZE];

static u32 rng_state = 0x5EAC0u;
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
static void wr16(u8 *img, u32 off, u16 v) {
    memcpy(img + off, &v, 2);
}
static u32 strip(u32 a) {
    return a & PS1_RAM_MASK;
}

/* an OT tag word's link, and the word with another link, through libgpu.h's accessors on a local copy (the link math is the header's, C6) */
static u32 tag_link(u32 w) {
    return getaddr(&w);
}
static u32 tag_with_link(u32 w, u32 link) {
    setaddr(&w, link);
    return w;
}

/* the asm; `sp70` stands for the scratchpad word */
static void asm_model(u8 *img, u32 *sp70) {
    s32 a3 = 0;
    u32 a0, a1, v0, v1, a2, t0, db;

    do {
        a0 = (u32)a3 << 4;
        v1 = *sp70;
        a1 = a0 - (u32)a3;
        *sp70 = v1 + 0x24u;
        wr32(img, strip(v1), 0x08000000u);
        v0 = rd32(img, OFF_COL + a0);
        a2 = rd32(img, strip(v1));
        wr32(img, strip(v1) + 4, v0 | 0x38000000u);
        v0 = rd32(img, OFF_COL + 4 + a0);
        a1 <<= 3;
        wr32(img, strip(v1) + 0xC, v0);
        v0 = rd32(img, OFF_COL + 8 + a0);
        a3++;
        wr32(img, strip(v1) + 0x14, v0);
        v0 = (((u32)a3 << 4) - (u32)a3) << 3;
        t0 = rd32(img, OFF_COL + 0xC + a0);
        db = rd32(img, OFF_PTR);
        wr16(img, strip(v1) + 0x18, 0);
        wr16(img, strip(v1) + 0x8, 0);
        wr16(img, strip(v1) + 0x20, 0x140);
        wr16(img, strip(v1) + 0x10, 0x140);
        wr16(img, strip(v1) + 0x12, (u16)a1);
        wr16(img, strip(v1) + 0xA, (u16)a1);
        wr16(img, strip(v1) + 0x22, (u16)v0);
        wr16(img, strip(v1) + 0x1A, (u16)v0);
        wr32(img, strip(v1) + 0x1C, t0);
        v0 = rd32(img, strip(db) + 0x78);
        a2 = tag_with_link(a2, tag_link(v0)); /* and a2, 0xFF000000; and v0, 0xFFFFFF; or */
        wr32(img, strip(v1), a2);
        v0 = rd32(img, strip(db) + 0x78);
        wr32(img, strip(db) + 0x78, tag_with_link(v0, tag_link(v1)));
    } while (a3 < 2);
}

/* by construction: quad i of the bands at prim + 0x24 i, the second linked in front of the first */
static void construct(u8 *img, u32 *sp70, u32 prim_ptr, u32 head) {
    u32 i, p, link = tag_link(head);

    for (i = 0; i < 2; i++) {
        p = strip(prim_ptr) + 0x24u * i;
        wr32(img, p, tag_with_link(0x08000000u, link)); /* length 8 words, the previous link */
        wr32(img, p + 4, rd32(img, OFF_COL + 16 * i) | 0x38000000u);
        wr32(img, p + 0xC, rd32(img, OFF_COL + 16 * i + 4));
        wr32(img, p + 0x14, rd32(img, OFF_COL + 16 * i + 8));
        wr32(img, p + 0x1C, rd32(img, OFF_COL + 16 * i + 12));
        wr16(img, p + 0x8, 0);
        wr16(img, p + 0x18, 0);
        wr16(img, p + 0x10, 320);
        wr16(img, p + 0x20, 320);
        wr16(img, p + 0xA, (u16)(120 * i));
        wr16(img, p + 0x12, (u16)(120 * i));
        wr16(img, p + 0x1A, (u16)(120 * (i + 1)));
        wr16(img, p + 0x22, (u16)(120 * (i + 1)));
        link = tag_link(prim_ptr + 0x24u * i);
    }
    wr32(img, DB + 0x78, tag_with_link(head, link));
    *sp70 = prim_ptr + 0x48u;
}

static void copy_windows(u8 *dst, const u8 *src) {
    u32 k;
    for (k = 0; k < NWIN; k++)
        memcpy(dst + win[k].lo, src + win[k].lo, win[k].len);
}

static int first_diff(const u8 *a, const u8 *b, u32 *off) {
    u32 k, i;
    for (k = 0; k < NWIN; k++)
        for (i = 0; i < win[k].len; i++)
            if (a[win[k].lo + i] != b[win[k].lo + i]) {
                *off = win[k].lo + i;
                return 1;
            }
    return 0;
}

static u32 get_sp70(void) {
    return (u32)g_scratch[0x70] | ((u32)g_scratch[0x71] << 8) | ((u32)g_scratch[0x72] << 16) | ((u32)g_scratch[0x73] << 24);
}

static void set_sp70(u32 v) {
    g_scratch[0x70] = (u8)v;
    g_scratch[0x71] = (u8)(v >> 8);
    g_scratch[0x72] = (u8)(v >> 16);
    g_scratch[0x73] = (u8)(v >> 24);
}

static void run_case(u32 tag, u32 prim_ptr, u32 head, const u32 *colours, int kseg1) {
    u32 k, i, bad = 0, sp_model, sp_cons, sp_got;
    u8 scratch_before[0x20], now[0x20];
    int ok;

    for (k = 0; k < NWIN; k++)
        for (i = 0; i < win[k].len; i++)
            ps1ram[win[k].lo + i] = (u8)(((i * 0x2B + k * 0x15 + tag * 0x37) & 0x7F) | 0x80);
    wr32(ps1ram, OFF_PTR, PS1_KSEG0_BASE + DB);
    wr32(ps1ram, DB + 0x78, head);
    for (i = 0; i < 8; i++)
        wr32(ps1ram, OFF_COL + 4 * i, colours[i]);
    for (i = 0x60; i < 0x80; i++)
        g_scratch[i] = (u8)(0xB0 | (i & 0xF));
    set_sp70(prim_ptr);
    memcpy(scratch_before, g_scratch + 0x60, 0x20);

    copy_windows(shadow, ps1ram);
    copy_windows(want, ps1ram);
    sp_model = prim_ptr;
    asm_model(shadow, &sp_model);
    sp_cons = prim_ptr;
    construct(want, &sp_cons, prim_ptr, head);
    FT_CHECK(sp_cons == sp_model);
    ok = !first_diff(shadow, want, &bad);
    if (!ok)
        fprintf(stderr, "Map_backdrop_draw: case %u: model vs construction at 0x%X: model 0x%02X construction 0x%02X\n", tag, bad, shadow[bad], want[bad]);
    FT_CHECK(ok); /* a check of the test */

    Map_backdrop_draw(NULL);

    ok = !first_diff(ps1ram, want, &bad);
    if (!ok)
        fprintf(stderr, "Map_backdrop_draw: case %u: 0x%X: got 0x%02X want 0x%02X (head 0x%08X)\n", tag, bad, ps1ram[bad], want[bad], head);
    FT_CHECK(ok);
    sp_got = get_sp70();
    /* the PC's pointer arithmetic gives the advanced pointer in the KSEG0 form */
    if (kseg1)
        sp_cons = PS1_KSEG0_BASE + strip(sp_cons);
    if (sp_got != sp_cons)
        fprintf(stderr, "Map_backdrop_draw: case %u: scratch 0x70 is 0x%08X want 0x%08X\n", tag, sp_got, sp_cons);
    FT_CHECK(sp_got == sp_cons);
    memcpy(now, g_scratch + 0x60, 0x20);
    memset(now + 0x10, 0, 4);
    memset(scratch_before + 0x10, 0, 4);
    FT_CHECK(memcmp(now, scratch_before, 0x20) == 0); /* the rest of the scratchpad around the word is untouched */
}

void functest_Map_backdrop_draw(void) {
    static const u32 HEADS[] = {0x00000000u, 0x00000001u, 0x00FFFFFFu, 0x00800000u, 0xFFu << PSX_TAG_LEN_SHIFT, 0xFFFFFFFFu, 0x08000000u, 0x00120010u, 0x5A800001u};
    static const u32 EDGES[] = {0x00000000u, 0xFFFFFFFFu, 0x38000000u, 0xC7FFFFFFu, 0x00FFFFFFu, 1u << 31};
    u32 colours[8], tag = 1, i, j;
    u8 saved_scratch[0x20];

    copy_windows(saved, ps1ram); /* the shared RAM and scratchpad windows, restored exactly at the end */
    memcpy(saved_scratch, g_scratch + 0x60, 0x20);
    for (i = 0; i < sizeof(HEADS) / sizeof(HEADS[0]); i++)
        for (j = 0; j < sizeof(EDGES) / sizeof(EDGES[0]); j++) {
            u32 k;
            for (k = 0; k < 8; k++)
                colours[k] = EDGES[(j + k) % (sizeof(EDGES) / sizeof(EDGES[0]))] ^ (0x01010101u * k);
            run_case(tag++, PS1_KSEG0_BASE + PRIM, HEADS[i], colours, 0);
            run_case(tag++, PS1_KSEG1_BASE + PRIM, HEADS[i], colours, 1);
        }
    for (i = 0; i < 300; i++) {
        u32 k;
        for (k = 0; k < 8; k++)
            colours[k] = rng();
        run_case(tag++, PS1_KSEG0_BASE + PRIM, rng(), colours, 0);
    }
    copy_windows(ps1ram, saved);
    memcpy(g_scratch + 0x60, saved_scratch, 0x20);
    {
        u32 bad = 0;
        FT_CHECK(!first_diff(ps1ram, saved, &bad) && memcmp(g_scratch + 0x60, saved_scratch, 0x20) == 0);
    }
}
