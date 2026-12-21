/* DATA-OK: test fixtures, not game data. The hex literals are hand-derived record offsets, coordinates and the expected words of the literal rows (computed from
 * the asm's description by a separate transcription, no bytes read from the disc or the EXE); the 20 tile texture words are the constants of the asm's case blocks. */
/* Equivalence test of the FUNCTIONAL `Map_view_draw_cells` (src/main/collide_moji_hud.c): the map overlay's drawing, called by Map_stage_marker_draw with the cursor position, the
 * window size, the first cell and the frame (title and stage rungs, a leaf apart from rsin, rcos and SetDrawArea, which run for real: libgte's table lookup with the
 * table D_80092348 filled by the test, libgpu's draw-area packet). The expectation comes from the original asm of Map_view_draw_cells (Map_view_draw_cells.s of the matching
 * build's split, 2,228 bytes), read instruction by instruction:
 *
 *   - arguments a0..a3 = a (cursor x, y: lh), b (window size in cells: x, y: lh), c (first cell: x, y: lh), d (frame: x lh, y lhu, w lh, h lhu); the stack keeps a, b, d, the
 *     function returns at once when lh(d.x) + lh(d.w) < 0 (bltz) without any store;
 *   - the primitive pointer is the scratchpad word 0x70 (s6): the gouraud quad takes 0x24 bytes (the word is advanced first), a draw-area packet 0xC, a textured quad 0x28;
 *     the stage table row is Map_stage_rows + Map_overlay_stage_row * 12: fp = the byte at +2 (Map_stage_widths, the map width), sp30 = the byte at +3 (Map_stage_heights, its height), the halfwords at
 *     +8 and +0xA are Map_stage_origin_x / Map_stage_origin_y;
 *   - the gouraud quad (tag 0x08000000, +4 = 0x3800FFFF, +0xC = 0xFFFF, +0x14 = 0xFF, +0x1C = 0xFF): scale = Map_view_cell_size; ox = a.x + ((((Player_work_pos - Map_stage_origin_x) >> 9) - c.x) * scale)
 *     + (scale >>> 1) and oy = a.y - ((((D_800B51C8 - Map_stage_origin_y) >> 9) - c.y) * scale) - (scale >>> 1), the products' low 32 bits; the angle s1 = -D_800B5206 (the
 *     halfword negated as a 32-bit value); the corner halfwords are ox + ((rsin(a) * 6 + 0x800) >> 12) and oy + ((rcos(a) * 6 + 0x800) >> 12) for a = s1 - 0x40 at +8, +0xA and
 *     s1 + 0x40 at +0x10, +0x12, and the same with * 4 for s1 + 0x600 at +0x18, +0x1A and s1 - 0x600 at +0x20, +0x22, the low 16 bits stored (sh);
 *   - every packet is linked the same way (a whole-word read of D_80098934's display buffer pointer each time): the packet's word 0 = (its word 0 & top byte) | the head's
 *     link, the head word at the buffer + 0x78 = (its top byte) | the packet's address masked to 24 bits;
 *   - the draw-area packets call SetDrawArea(p, rect): the first with the rect Map_view_draw_areas + 8 * (the scratchpad byte 0), the last with the halfwords (d.x, d.y + (byte 0 << 8),
 *     d.w, d.h) built on the stack; the library sets the packet's length byte to 2 and the words 1 and 2 to GP0(E3h) / GP0(E4h) (measured by pc-gpusoft's comparison with
 *     Redux: top left with the coordinates clamped to x 0..1023, y 0..511, bottom right inclusive, the sums in 16 bits);
 *   - the cells: for row t2 = 0 .. lh(b.y) - 1 (the bound is read again each time), the row is skipped unless the unsigned value lh(c.y) + t2 is below sp30 (sltu); for column
 *     t1 = 0 .. lh(b.x) - 1 (blez: none for 0 or less): a0 = lh(c.x) + t1, skipped unless the unsigned a0 is below fp; cell = fp * (lh(c.y) + t2) + a0; the byte
 *     at Map_overlay_visited_address + (cell >> 3), shifted left by (a0 & 7) (not the cell's own bit: the column's), is tested at its bit 7 (sll 24, bltz): set = visited = skipped; else the
 *     textured quad (tag 0x09000000, +4 = 0x2EC0C0C0): a0 = a.x + t1 * scale, a1 = a.y - t2 * scale; the words at +8 / +0x10 / +0x18 / +0x20 are (a1 - scale) << 16 | a0 & 0xFFFF,
 *     (a1 - scale) << 16 | (a0 + scale) & 0xFFFF, a1 << 16 | a0 & 0xFFFF, a1 << 16 | (a0 + scale) & 0xFFFF; the tile = the byte at Map_overlay_tile_address + cell picks, by a 20-entry jump table
 *     (0..19; everything else, taken as unsigned, is the first block, the same as 0), the words +0xC / +0x14 / +0x1C / +0x24 = TW[tile] below;
 *   - the scratchpad byte 0 and all other scratchpad words, every other byte of RAM, and the 8 rects Map_view_draw_areas.. keep their values.
 * The only departure of the PC build: the primitive pointer word is stored by PS1_A, in the KSEG0 form (docs/pc-port.md, "the way back is always KSEG0"); a pointer
 * given in the KSEG1 form is expected back in its KSEG0 form (the packets are at the same addresses and the links are the same 24 bits).
 *
 * Three readings of every fixture row: the literal row (the scene `pre` built from the row's numbers, the primitives' words written in the row as computed by a separate
 * transcription of the asm, the expected image = the initial image plus exactly the primitive words, the head word and the pointer word: every other byte of the twelve windows
 * below, scratchpad included, must stay), `model()` (the asm's loads and stores in ORDER on a shadow copy of the windows: every load is made where the asm makes it, relative
 * to the stores to the primitives, nothing is kept that the asm loads again (it also makes a few extra reads that only snapshot a value for a flawed-model variant or a coverage
 * counter: d.y / d.h, scale / p4, b.x and the angle; none feeds a store); the sine from libm and the draw-area words from the measured rule) and the C. model == literal == C
 * is required of each row. The first 17 rows have the rects, the primitives and the globals apart; the nine after them (m7-bigstops r2) put a rect on a primitive or a primitive
 * on Map_view_cell_size / D_80098934 / Player_work_pos, so a value the asm loads after a store to the overlapped words differs from the one loaded before: their expected words are the
 * result of the original asm run instruction by instruction by a separate program (a small R3000 interpreter over the machine words of Map_view_draw_cells.s, which also reproduces
 * the first rows), listed as patches to the initial image. The loads of the asm by phase (the review of r1): d.x and d.w, then the stage row and the first quad's tag; Map_overlay_stage_row
 * is read again after the tag store (8005E1E4: its overlap with a quad's tag moves the table index out of RAM in the asm and the C alike, so it has no row); ten loads after the
 * quad's five stores (p4, the row's +8, the scale, c.x, p8, the row's +0xA, c.y, the angle, a.x, a.y); the tag word, D_80098934 and the scratchpad byte 0 before the last
 * halfword (8005E3A8..3B8); in a cell the row and column of c, the bitmap, then after the quad's tag the scale (8005E510), after the two words a (8005E540), after the four coordinate
 * words c again for the tile (8005E58C..5B8), D_80098934 after the tile's words; b.x and b.y at the loop ends; d and the byte 0 after the last pointer advance. The seeded random sweeps compare model and C over all windows and assert that every path of the asm
 * was taken (counters in the model, floors below). No GTE register is touched (the function has no GTE instruction; rsin and rcos read the table D_80092348, which is part of
 * the images); garbage map pointers are given to the cases that reach no cell (the C must not translate a pointer the asm does not use). Controls: a stray store applied to
 * both results must be rejected by the literal image (collateral, all twelve windows); each of the eighteen flawed models must fail at least one literal row, one of which
 * deletes a store (the model-only control); models 11..18 are the readings of the first version (the tile at the visited test's cell, the scale kept from the gouraud quad,
 * the display buffer read after the last corner, ...) and fail the overlap rows only (the line printed names them). Fills: every byte of a window has its bit 7 set and a pattern of its own unless a row sets it. */
#include "functest.h"
#include "fullimg.h"

#include "common.h"
#include "memmap.h"
#include "psyq/libgpu.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

typedef struct {
    u16 x, y, w, h;
} Rect4;

void Map_view_draw_cells(Rect4 *a, Rect4 *b, Rect4 *c, Rect4 *d);
s32 rsin(s32 a);
s32 rcos(s32 a);

/* ---- the layout ---- */
#define DB 0x00100000u   /* the display buffer: its head word at +0x78 */
#define DB2 0x00110000u  /* a second display buffer (a row moves D_80098934 to it) */
#define PRIM 0x00120000u /* the primitive area */
#define BITM 0x00130000u /* the visited bitmap */
#define TILM 0x00131000u /* the tile map */
#define RC 0x00132000u   /* the four rects a, b, c, d (8 bytes each: x, y, w, h) */
#define SINE 0x00092348u /* D_80092348 */
#define V_SCALE 0x00098034u
#define V_DR 0x00098050u
#define V_TILEP 0x0009878Cu
#define V_IDX 0x00098794u
#define V_BITP 0x0009882Cu
#define V_DISP 0x00098934u
#define STG 0x0008D19Cu /* the stage table: rows of 12 bytes */
#define P_C4 0x000B51C4u
#define P_C8 0x000B51C8u
#define P_ANG 0x000B5206u
#define SPW(o) (PS1_SCRATCH_BASE + (o))

#define MG 0x20u
enum { WSP, WSIN, WVAR, WMAP, WSTG, WPLY, WDB, WPRIM, WBIT, WTIL, WRC, WDB2, NW };
typedef struct {
    u32 lo, len;
} Win;

static const Win WIN[NW] = {
    {PS1_SCRATCH_BASE, 0x80u},                    /* the scratchpad's first 0x80 bytes: byte 0, the word at 0x70 */
    {SINE - MG, 0x802u + 2 * MG},                 /* the 1,025-entry quarter-wave table */
    {0x00098000u, 0x110u},                        /* Map_view_cell_size, Map_view_draw_areas .. (and the words below, where a row starts the primitives) */
    {0x00098780u, 0x1E0u},                        /* Map_overlay_tile_address, Map_overlay_stage_row, Map_overlay_visited_address, D_80098934 (and primitives on it) */
    {STG - 0xCu, 64u * 12u + 0x18u},              /* 64 stage rows */
    {0x000B51A0u, 0x80u},                         /* Player_work_pos, D_800B51C8, D_800B5206 (and primitives on them) */
    {DB + 0x60u, 0x30u},                          /* the head word at +0x78 */
    {PRIM - 0x40u, 0x1800u},                      /* 0x16C8 bytes are enough for 144 cells */
    {BITM - MG, 0x100u + MG},                     /* the bitmap */
    {TILM - MG, 0x480u},                          /* the tile map */
    {RC - 0x10u, 0x50u},                          /* the four rects */
    {DB2 + 0x60u, 0x30u},                         /* the second display buffer's head word at +0x78 */
};
#define WMAX 0x1800u

typedef struct {
    u8 b[NW][WMAX];
} Img;

static Img im_init, im_lit, im_mod, im_c, im_t1, im_t2;
static u8 scratch8[8];
static int oob;

static u8 *host_of(int w) {
    return w == WSP ? (u8 *)g_scratch : ps1ram + WIN[w].lo;
}

/* the address of an image byte */
static u8 *ip(Img *im, u32 off) {
    int w;

    for (w = 0; w < NW; w++)
        if (off >= WIN[w].lo && off < WIN[w].lo + WIN[w].len)
            return &im->b[w][off - WIN[w].lo];
    oob++;
    return scratch8;
}

/* the address of a live byte */
static u8 *hp(u32 off) {
    return off >= PS1_SCRATCH_BASE ? (u8 *)g_scratch + (off - PS1_SCRATCH_BASE) : ps1ram + off;
}

static u32 rd(Img *im, u32 off) {
    u32 v;

    memcpy(&v, ip(im, off), 4);
    return v;
}
static void wr(Img *im, u32 off, u32 v) {
    memcpy(ip(im, off), &v, 4);
}
static s32 rds(Img *im, u32 off) {
    s16 v;

    memcpy(&v, ip(im, off), 2);
    return v;
}
static u32 rdu(Img *im, u32 off) {
    u16 v;

    memcpy(&v, ip(im, off), 2);
    return v;
}
static void wrh(Img *im, u32 off, u32 v) {
    u16 h = (u16)v;

    memcpy(ip(im, off), &h, 2);
}
static u32 rdb(Img *im, u32 off) {
    return *ip(im, off);
}

static void hw32(u32 off, u32 v) {
    memcpy(hp(off), &v, 4);
}
static void hw16(u32 off, u32 v) {
    u16 h = (u16)v;

    memcpy(hp(off), &h, 2);
}

static void img_save(Img *im) {
    int w;

    for (w = 0; w < NW; w++)
        memcpy(im->b[w], host_of(w), WIN[w].len);
}

static void img_load(const Img *im) {
    int w;

    for (w = 0; w < NW; w++)
        memcpy(host_of(w), im->b[w], WIN[w].len);
}

static int img_cmp(const char *what, const char *which, const Img *want, const Img *got) {
    int w;

    for (w = 0; w < NW; w++)
        if (fi_cmp(what, which, want->b[w], got->b[w], WIN[w].lo, WIN[w].len))
            return 1;
    return 0;
}

static int img_differs(const Img *a, const Img *b) {
    int w;

    for (w = 0; w < NW; w++)
        if (fi_differs(a->b[w], b->b[w], WIN[w].len))
            return 1;
    return 0;
}

/* the collateral-store control over all eleven windows: one stray byte store in the middle of each window, applied to copies of both results (which equal each other);
 * the literal image must reject each. Returns 1 when it rejected all of them */
static int img_control(const Img *want, const Img *got_c, const Img *got_m) {
    int w, ok = 1;

    if (img_differs(got_c, got_m))
        return 0;
    if (!fi_control(want->b[WRC], got_c->b[WRC], got_m->b[WRC], WIN[WRC].len))
        return 0;
    for (w = 0; w < NW; w++) {
        im_t1 = *got_c;
        im_t2 = *got_m;
        im_t1.b[w][WIN[w].len / 2] ^= 0x5A;
        im_t2.b[w][WIN[w].len / 2] ^= 0x5A;
        if (img_differs(&im_t1, &im_t2) || !img_differs(want, &im_t1) || !img_differs(want, &im_t2))
            ok = 0;
    }
    return ok;
}

/* an OT tag word's link and length byte, through libgpu.h's accessors on a local copy (the link math is the header's, C6) */
static u32 tag_link(u32 w) {
    return getaddr(&w);
}
static u32 tag_with_link(u32 w, u32 link) {
    setaddr(&w, link);
    return w;
}
static u32 tag_with_len(u32 w, u32 len) {
    setlen(&w, len);
    return w;
}
#define RAMO(a) ((a) & PS1_RAM_MASK)

/* ---- the inputs and the rows ---- */
typedef struct {
    s16 ax, ay, bx, by, cx, cy;
    u16 dx, dy, dw, dh;
    s32 idx, scale;
    u8 mapw, maph;
    s16 a4, a6, p4, p8, p6; /* Map_stage_origin_x, Map_stage_origin_y of the row idx; Player_work_pos, D_800B51C8, D_800B5206 */
    u8 sp0, kseg1, mapk;    /* the scratchpad byte 0; the pointer word 0x70 in KSEG1 form; bit 0 / 1: the bitmap / tile map pointer in KSEG1 form */
    u8 garbage;             /* the two map pointers are not addresses (no cell may be reached) */
    u32 head;
    u32 pa, pb, pc, pd; /* the addresses of the rects a, b, c, d (0: RC + 0, 8, 0x10, 0x18) */
    u32 prim;           /* the primitive pointer word (0: PRIM) */
    u32 disp;           /* D_80098934 (0: KSEG0 | DB) */
    u32 head2;          /* the head word of the second display buffer (when a row moves D_80098934 to it) */
    s16 dr[4][4];
    u8 bits[16];
    u8 tiles[128];
} In;

/* a literal row's expected words as patches: (address, word), the initial image otherwise unchanged */
typedef struct {
    u32 a, v;
} Patch;

typedef struct {
    const char *name;
    In in;
    int early, npw;
    u32 head_after, size;
    u32 pw[260];
    const Patch *patch; /* a row of the second kind (overlaps): the expected words as patches, no pw */
    int npatch;
} Row;

/* the words +0xC, +0x14, +0x1C, +0x24 of the textured quad per tile: the constants of the asm's 20 case blocks */
static const u32 TW[20][4] = {
    {0x3E748109, 0xD810F, 0x8709, 0x870F}, /* tile 0 */
    {0x3E748101, 0xD8107, 0x8701, 0x8707}, /* tile 1 */
    {0x3E748111, 0xD8117, 0x8711, 0x8717}, /* tile 2 */
    {0x3E748119, 0xD811F, 0x8719, 0x871F}, /* tile 3 */
    {0x3E748121, 0xD8127, 0x8721, 0x8727}, /* tile 4 */
    {0x3E748129, 0xD812F, 0x8729, 0x872F}, /* tile 5 */
    {0x3E748131, 0xD8137, 0x8731, 0x8737}, /* tile 6 */
    {0x3E748139, 0xD813F, 0x8739, 0x873F}, /* tile 7 */
    {0x3E748141, 0xD8147, 0x8741, 0x8747}, /* tile 8 */
    {0x3E748149, 0xD814F, 0x8749, 0x874F}, /* tile 9 */
    {0x3E748909, 0xD890F, 0x8F09, 0x8F0F}, /* tile 10 */
    {0x3E748901, 0xD8907, 0x8F01, 0x8F07}, /* tile 11 */
    {0x3E748911, 0xD8917, 0x8F11, 0x8F17}, /* tile 12 */
    {0x3E748919, 0xD891F, 0x8F19, 0x8F1F}, /* tile 13 */
    {0x3E748921, 0xD8927, 0x8F21, 0x8F27}, /* tile 14 */
    {0x3E748929, 0xD892F, 0x8F29, 0x8F2F}, /* tile 15 */
    {0x3E748931, 0xD8937, 0x8F31, 0x8F37}, /* tile 16 */
    {0x3E748939, 0xD893F, 0x8F39, 0x8F3F}, /* tile 17 */
    {0x3E748941, 0xD8947, 0x8F41, 0x8F47}, /* tile 18 */
    {0x3E748949, 0xD894F, 0x8F49, 0x8F4F}, /* tile 19 */
};

/* The rows with rects and primitives that overlap (the review of m7-bigstops r1): the expected words are the result of the original asm run instruction by
 * instruction on the row's initial image by a separate program (a small R3000 interpreter over the machine words of Map_view_draw_cells.s, rsin / rcos and SetDrawArea
 * as the formula and the measured rule; it also reproduces the first seventeen rows' words), neither the C nor the model. Each row lists the words that change. */
static const Patch P_OVL0[] = {
    {SPW(0x70), (PS1_KSEG0_BASE | 0x120064)}, {0x00100078, 0x5A120058}, {0x00120000, 0x08ABCDEF}, {0x00120004, 0x3800FFFF}, {0x00120008, 0xFFFF000A},
    {0x0012000C, 0x0000FFFF}, {0x00120010, 0x0000000B}, {0x00120014, 0x000000FF}, {0x00120018, 0xFFF80011}, {0x0012001C, 0x000000FF},
    {0x00120020, 0xFFF6000B}, {0x00120024, 0x02120000}, {0x00120028, 0xE3002008}, {0x0012002C, 0xE403DD47}, {0x00120030, 0x09120024},
    {0x00120034, 0x2EC0C0C0}, {0x00120038, 0x00000001}, {0x0012003C, 0x3E748101}, {0x00120040, 0x00000002}, {0x00120044, 0x000D8107},
    {0x00120048, 0x00010001}, {0x0012004C, 0x00008701}, {0x00120050, 0x00010002}, {0x00120054, 0x00008707}, {0x00120058, 0x02120030},
    {0x0012005C, 0xE3006010}, {0x00120060, 0xE4013445},
};
static const Patch P_OVL1[] = {
    {SPW(0x70), (PS1_KSEG0_BASE | 0x98068)}, {0x00098004, 0x08ABCDEF}, {0x00098008, 0x3800FFFF}, {0x0009800C, 0xFFFF000A}, {0x00098010, 0x0000FFFF},
    {0x00098014, 0x0000000B}, {0x00098018, 0x000000FF}, {0x0009801C, 0xFFF80011}, {0x00098020, 0x000000FF}, {0x00098024, 0xFFF6000B},
    {0x00098028, 0x02098004}, {0x0009802C, 0xE3002008}, {0x00098030, 0xE403DD47}, {0x00098034, 0x09098028}, {0x00098038, 0x2EC0C0C0},
    {0x0009803C, 0x00010001}, {0x00098040, 0x3E748109}, {0x00098044, 0x00010001}, {0x00098048, 0x000D810F}, {0x0009804C, 0x00010001},
    {0x00098050, 0x00008709}, {0x00098054, 0x00010001}, {0x00098058, 0x0000870F}, {0x0009805C, 0x02098034}, {0x00098060, 0xE3006010},
    {0x00098064, 0xE4013445}, {0x00100078, 0x5A09805C},
};
static const Patch P_OVL2[] = {
    {SPW(0x70), (PS1_KSEG0_BASE | 0x98090)}, {0x00098004, 0x08ABCDEF}, {0x00098008, 0x3800FFFF}, {0x0009800C, 0xFFFF000A}, {0x00098010, 0x0000FFFF},
    {0x00098014, 0x0000000B}, {0x00098018, 0x000000FF}, {0x0009801C, 0xFFF80011}, {0x00098020, 0x000000FF}, {0x00098024, 0xFFF6000B},
    {0x00098028, 0x02098004}, {0x0009802C, 0xE3002008}, {0x00098030, 0xE403DD47}, {0x00098034, 0x09098028}, {0x00098038, 0x2EC0C0C0},
    {0x0009803C, 0x00010001}, {0x00098040, 0x3E748109}, {0x00098044, 0x00010001}, {0x00098048, 0x000D810F}, {0x0009804C, 0x00010001},
    {0x00098050, 0x00008709}, {0x00098054, 0x00010001}, {0x00098058, 0x0000870F}, {0x0009805C, 0x09098034}, {0x00098060, 0x2EC0C0C0},
    {0x00098064, 0x7FD98029}, {0x00098068, 0x3E748101}, {0x0009806C, 0x7FD90051}, {0x00098070, 0x000D8107}, {0x00098074, 0x00018029},
    {0x00098078, 0x00008701}, {0x0009807C, 0x00010051}, {0x00098080, 0x00008707}, {0x00098084, 0x0209805C}, {0x00098088, 0xE3006010},
    {0x0009808C, 0xE4013445}, {0x00100078, 0x5A098084},
};
static const Patch P_OVL3[] = {
    {SPW(0x70), (PS1_KSEG0_BASE | 0x98950)}, {0x00098914, 0x08ABCDEF}, {0x00098918, 0x3800FFFF}, {0x0009891C, (PS1_KSEG0_BASE | 0x1A0002)}, {0x00098920, 0x0000FFFF},
    {0x00098924, (PS1_KSEG0_BASE | 0x1A0004)}, {0x00098928, 0x000000FF}, {0x0009892C, (PS1_KSEG0_BASE | 0x110006)}, {0x00098930, 0x000000FF}, {0x00098934, (PS1_KSEG0_BASE | 0x110000)},
    {0x00098938, 0x0200ABCD}, {0x0009893C, 0xE3002008}, {0x00098940, 0xE403DD47}, {0x00098944, 0x02098938}, {0x00098948, 0xE3006010},
    {0x0009894C, 0xE4013445}, {0x00100078, 0x5A098914}, {0x00110078, 0x5A098944},
};
static const Patch P_OVL4[] = {
    {SPW(0x70), (PS1_KSEG0_BASE | 0x120064)}, {0x00100078, 0x5A120058}, {0x00120000, 0x08ABCDEF}, {0x00120004, 0x3800FFFF}, {0x00120008, 0xFFFF000A},
    {0x0012000C, 0x0000FFFF}, {0x00120010, 0x0000000B}, {0x00120014, 0x000000FF}, {0x00120018, 0xFFF80011}, {0x0012001C, 0x000000FF},
    {0x00120020, 0xFFF6000B}, {0x00120024, 0x02120000}, {0x00120028, 0xE3002008}, {0x0012002C, 0xE403DD47}, {0x00120030, 0x09120024},
    {0x00120034, 0x2EC0C0C0}, {0x00120038, 0x00000001}, {0x0012003C, 0x3E748101}, {0x00120040, 0x00000002}, {0x00120044, 0x000D8107},
    {0x00120048, 0x00010001}, {0x0012004C, 0x00008701}, {0x00120050, 0x00010002}, {0x00120054, 0x00008707}, {0x00120058, 0x02120030},
    {0x0012005C, 0xE3006010}, {0x00120060, 0xE4013445},
};
static const Patch P_OVL5[] = {
    {SPW(0x70), (PS1_KSEG0_BASE | 0x120064)}, {0x00100078, 0x5A120058}, {0x00120000, 0x08ABCDEF}, {0x00120004, 0x3800FFFF}, {0x00120008, 0x00210086},
    {0x0012000C, 0x0000FFFF}, {0x00120010, 0x00220087}, {0x00120014, 0x000000FF}, {0x00120018, 0x001A008D}, {0x0012001C, 0x000000FF},
    {0x00120020, 0x00180087}, {0x00120024, 0x02120000}, {0x00120028, 0xE3002008}, {0x0012002C, 0xE403DD47}, {0x00120030, 0x09120024},
    {0x00120034, 0x2EC0C0C0}, {0x00120038, 0x2EBDC0C0}, {0x0012003C, 0x3E748111}, {0x00120040, 0x2EBDC0C3}, {0x00120044, 0x000D8117},
    {0x00120048, 0x2EC0C0C0}, {0x0012004C, 0x00008711}, {0x00120050, 0x2EC0C0C3}, {0x00120054, 0x00008717}, {0x00120058, 0x02120030},
    {0x0012005C, 0xE3006010}, {0x00120060, 0xE4013445},
};
static const Patch P_OVL6[] = {
    {SPW(0x70), (PS1_KSEG0_BASE | 0x12003C)}, {0x00100078, 0x5A120030}, {0x00120000, 0x08ABCDEF}, {0x00120004, 0x3800FFFF}, {0x00120008, 0x000A00AC},
    {0x0012000C, 0x0000FFFF}, {0x00120010, 0x000B00AD}, {0x00120014, 0x000000FF}, {0x00120018, 0x000300B3}, {0x0012001C, 0x000000FF},
    {0x00120020, 0x000100AD}, {0x00120024, 0x02120000}, {0x00120028, 0xE3000000}, {0x0012002C, 0xE4018C63}, {0x00120030, 0x02120024},
    {0x00120034, 0xE300003C}, {0x00120038, 0xE400005B},
};
static const Patch P_OVL7[] = {
    {SPW(0x70), (PS1_KSEG0_BASE | 0x98070)}, {0x00098034, 0x08ABCDEF}, {0x00098038, 0x3800FFFF}, {0x0009803C, 0x00370061}, {0x00098040, 0x0000FFFF},
    {0x00098044, 0x00380062}, {0x00098048, 0x000000FF}, {0x0009804C, 0x00300068}, {0x00098050, 0x000000FF}, {0x00098054, 0x002E0062},
    {0x00098058, 0x02098034}, {0x0009805C, 0xE30000FF}, {0x00098060, 0xE400B560}, {0x00098064, 0x02098058}, {0x00098068, 0xE3006010},
    {0x0009806C, 0xE4013445}, {0x00100078, 0x5A098064},
};
static const Patch P_OVL8[] = {
    {SPW(0x70), (PS1_KSEG0_BASE | 0xB51F4)}, {0x000B51B8, 0x08ABCDEF}, {0x000B51BC, 0x3800FFFF}, {0x000B51C0, 0x000A004C}, {0x000B51C4, 0x0000FFFF},
    {0x000B51C8, 0x000B004D}, {0x000B51CC, 0x000000FF}, {0x000B51D0, 0x00030053}, {0x000B51D4, 0x000000FF}, {0x000B51D8, 0x0001004D},
    {0x000B51DC, 0x020B51B8}, {0x000B51E0, 0xE3002008}, {0x000B51E4, 0xE403DD47}, {0x000B51E8, 0x020B51DC}, {0x000B51EC, 0xE3006010},
    {0x000B51F0, 0xE4013445}, {0x00100078, 0x5A0B51E8},
};

static const Row rows[] = {
    {"early return: x + w < 0",
     {.ax = 100, .ay = 50, .bx = 2, .by = 2, .cx = 0, .cy = 0, .dx = 0xFFEC, .dy = 0x18, .dw = 0xA, .dh = 0x36,
      .idx = 2, .scale = 6, .mapw = 4, .maph = 3, .a4 = 1536, .a6 = 512, .p4 = 7680, .p8 = 4096, .p6 = 256, .sp0 = 0, .kseg1 = 0, .mapk = 0, .head = 0x5AABCDEF,
      .dr = {{8, 8, 320, 240}, {16, 16, 256, 224}, {0, 0, 100, 100}, {4, 5, 6, 7}},
      .bits = {0},
      .tiles = {0}},
     .early = 1, .npw = 0, .head_after = 0x5AABCDEF, .size = 0x0,
     .pw = {0}},
    {"x + w = 0 is drawn; b is empty",
     {.ax = 100, .ay = 50, .bx = 0, .by = 0, .cx = 1, .cy = 2, .dx = 0xFFF6, .dy = 0x18, .dw = 0xA, .dh = 0x36,
      .idx = 2, .scale = 6, .mapw = 4, .maph = 3, .a4 = 1536, .a6 = 512, .p4 = 7680, .p8 = 4096, .p6 = 256, .sp0 = 0, .kseg1 = 0, .mapk = 0, .head = 0x5AABCDEF,
      .dr = {{8, 8, 320, 240}, {16, 16, 256, 224}, {0, 0, 100, 100}, {4, 5, 6, 7}},
      .bits = {0},
      .tiles = {0}},
     .early = 0, .npw = 15, .head_after = 0x5A120030, .size = 0x3C,
     .pw = {0x08ABCDEF, 0x3800FFFF, 0x001600A6, 0x0000FFFF, 0x001700A7, 0x000000FF, 0x000F00AD, 0x000000FF, 0x000D00A7, 0x02120000, 0xE3002008, 0xE403DD47, 0x02120024, 0xE3006000, 0xE4013400}},
    {"no cells: b.y = 0",
     {.ax = 100, .ay = 50, .bx = 3, .by = 0, .cx = 1, .cy = 2, .dx = 0x10, .dy = 0x18, .dw = 0x36, .dh = 0x36,
      .idx = 2, .scale = 6, .mapw = 4, .maph = 3, .a4 = 1536, .a6 = 512, .p4 = 7680, .p8 = 4096, .p6 = 256, .sp0 = 0, .kseg1 = 0, .mapk = 0, .head = 0x5AABCDEF,
      .dr = {{8, 8, 320, 240}, {16, 16, 256, 224}, {0, 0, 100, 100}, {4, 5, 6, 7}},
      .bits = {0},
      .tiles = {0}},
     .early = 0, .npw = 15, .head_after = 0x5A120030, .size = 0x3C,
     .pw = {0x08ABCDEF, 0x3800FFFF, 0x001600A6, 0x0000FFFF, 0x001700A7, 0x000000FF, 0x000F00AD, 0x000000FF, 0x000D00A7, 0x02120000, 0xE3002008, 0xE403DD47, 0x02120024, 0xE3006010, 0xE4013445}},
    {"no cells: b.x = 0, b.y = 3",
     {.ax = 100, .ay = 50, .bx = 0, .by = 3, .cx = 1, .cy = 2, .dx = 0x10, .dy = 0x18, .dw = 0x36, .dh = 0x36,
      .idx = 2, .scale = 6, .mapw = 4, .maph = 3, .a4 = 1536, .a6 = 512, .p4 = 7680, .p8 = 4096, .p6 = 256, .sp0 = 0, .kseg1 = 0, .mapk = 0, .head = 0x5AABCDEF,
      .dr = {{8, 8, 320, 240}, {16, 16, 256, 224}, {0, 0, 100, 100}, {4, 5, 6, 7}},
      .bits = {0},
      .tiles = {0}},
     .early = 0, .npw = 15, .head_after = 0x5A120030, .size = 0x3C,
     .pw = {0x08ABCDEF, 0x3800FFFF, 0x001600A6, 0x0000FFFF, 0x001700A7, 0x000000FF, 0x000F00AD, 0x000000FF, 0x000D00A7, 0x02120000, 0xE3002008, 0xE403DD47, 0x02120024, 0xE3006010, 0xE4013445}},
    {"negative b.x and b.y",
     {.ax = 100, .ay = 50, .bx = -2, .by = -1, .cx = 1, .cy = 2, .dx = 0x10, .dy = 0x18, .dw = 0x36, .dh = 0x36,
      .idx = 2, .scale = 6, .mapw = 4, .maph = 3, .a4 = 1536, .a6 = 512, .p4 = 7680, .p8 = 4096, .p6 = 256, .sp0 = 0, .kseg1 = 0, .mapk = 0, .head = 0x5AABCDEF,
      .dr = {{8, 8, 320, 240}, {16, 16, 256, 224}, {0, 0, 100, 100}, {4, 5, 6, 7}},
      .bits = {0},
      .tiles = {0}},
     .early = 0, .npw = 15, .head_after = 0x5A120030, .size = 0x3C,
     .pw = {0x08ABCDEF, 0x3800FFFF, 0x001600A6, 0x0000FFFF, 0x001700A7, 0x000000FF, 0x000F00AD, 0x000000FF, 0x000D00A7, 0x02120000, 0xE3002008, 0xE403DD47, 0x02120024, 0xE3006010, 0xE4013445}},
    {"one cell, tile 1",
     {.ax = 100, .ay = 50, .bx = 1, .by = 1, .cx = 1, .cy = 2, .dx = 0x10, .dy = 0x18, .dw = 0x36, .dh = 0x36,
      .idx = 2, .scale = 6, .mapw = 4, .maph = 3, .a4 = 1536, .a6 = 512, .p4 = 7680, .p8 = 4096, .p6 = 256, .sp0 = 0, .kseg1 = 0, .mapk = 0, .head = 0x5AABCDEF,
      .dr = {{8, 8, 320, 240}, {16, 16, 256, 224}, {0, 0, 100, 100}, {4, 5, 6, 7}},
      .bits = {0},
      .tiles = {0, 0, 0, 0, 0, 0, 0, 0, 0, 1}},
     .early = 0, .npw = 25, .head_after = 0x5A120058, .size = 0x64,
     .pw = {0x08ABCDEF, 0x3800FFFF, 0x001600A6, 0x0000FFFF, 0x001700A7, 0x000000FF, 0x000F00AD, 0x000000FF, 0x000D00A7, 0x02120000, 0xE3002008, 0xE403DD47, 0x09120024, 0x2EC0C0C0, 0x002C0064, 0x3E748101, 0x002C006A, 0x000D8107, 0x00320064, 0x00008701, 0x0032006A, 0x00008707, 0x02120030, 0xE3006010, 0xE4013445}},
    {"window 3x2 from (2,1): right column outside the map, two visited cells",
     {.ax = 100, .ay = 50, .bx = 3, .by = 2, .cx = 2, .cy = 1, .dx = 0x10, .dy = 0x18, .dw = 0x36, .dh = 0x36,
      .idx = 2, .scale = 6, .mapw = 4, .maph = 3, .a4 = 1536, .a6 = 512, .p4 = 7680, .p8 = 4096, .p6 = 256, .sp0 = 0, .kseg1 = 0, .mapk = 0, .head = 0x5AABCDEF,
      .dr = {{8, 8, 320, 240}, {16, 16, 256, 224}, {0, 0, 100, 100}, {4, 5, 6, 7}},
      .bits = {0x20, 0x10},
      .tiles = {0, 0, 0, 0, 0, 0, 7, 0x13, 0, 0, 0xA, 0xB}},
     .early = 0, .npw = 35, .head_after = 0x5A120080, .size = 0x8C,
     .pw = {0x08ABCDEF, 0x3800FFFF, 0x001000A0, 0x0000FFFF, 0x001100A1, 0x000000FF, 0x000900A7, 0x000000FF, 0x000700A1, 0x02120000, 0xE3002008, 0xE403DD47, 0x09120024, 0x2EC0C0C0, 0x002C006A, 0x3E748949, 0x002C0070, 0x000D894F, 0x0032006A, 0x00008F49, 0x00320070, 0x00008F4F, 0x09120030, 0x2EC0C0C0, 0x00260064, 0x3E748909, 0x0026006A, 0x000D890F, 0x002C0064, 0x00008F09, 0x002C006A, 0x00008F0F, 0x02120058, 0xE3006010, 0xE4013445}},
    {"window 3x2 from (2,1): the same with the bits clear",
     {.ax = 100, .ay = 50, .bx = 3, .by = 2, .cx = 2, .cy = 1, .dx = 0x10, .dy = 0x18, .dw = 0x36, .dh = 0x36,
      .idx = 2, .scale = 6, .mapw = 4, .maph = 3, .a4 = 1536, .a6 = 512, .p4 = 7680, .p8 = 4096, .p6 = 256, .sp0 = 0, .kseg1 = 0, .mapk = 0, .head = 0x5AABCDEF,
      .dr = {{8, 8, 320, 240}, {16, 16, 256, 224}, {0, 0, 100, 100}, {4, 5, 6, 7}},
      .bits = {0},
      .tiles = {0, 0, 0, 0, 0, 0, 7, 0x13, 0, 0, 0xA, 0xB}},
     .early = 0, .npw = 55, .head_after = 0x5A1200D0, .size = 0xDC,
     .pw = {0x08ABCDEF, 0x3800FFFF, 0x001000A0, 0x0000FFFF, 0x001100A1, 0x000000FF, 0x000900A7, 0x000000FF, 0x000700A1, 0x02120000, 0xE3002008, 0xE403DD47, 0x09120024, 0x2EC0C0C0, 0x002C0064, 0x3E748139, 0x002C006A, 0x000D813F, 0x00320064, 0x00008739, 0x0032006A, 0x0000873F, 0x09120030, 0x2EC0C0C0, 0x002C006A, 0x3E748949, 0x002C0070, 0x000D894F, 0x0032006A, 0x00008F49, 0x00320070, 0x00008F4F, 0x09120058, 0x2EC0C0C0, 0x00260064, 0x3E748909, 0x0026006A, 0x000D890F, 0x002C0064, 0x00008F09, 0x002C006A, 0x00008F0F, 0x09120080, 0x2EC0C0C0, 0x0026006A, 0x3E748901, 0x00260070, 0x000D8907, 0x002C006A, 0x00008F01, 0x002C0070, 0x00008F07, 0x021200A8, 0xE3006010, 0xE4013445}},
    {"negative c.x and c.y",
     {.ax = 100, .ay = 50, .bx = 3, .by = 3, .cx = -1, .cy = -1, .dx = 0x10, .dy = 0x18, .dw = 0x36, .dh = 0x36,
      .idx = 2, .scale = 6, .mapw = 4, .maph = 3, .a4 = 1536, .a6 = 512, .p4 = 7680, .p8 = 4096, .p6 = 256, .sp0 = 0, .kseg1 = 0, .mapk = 0, .head = 0x5AABCDEF,
      .dr = {{8, 8, 320, 240}, {16, 16, 256, 224}, {0, 0, 100, 100}, {4, 5, 6, 7}},
      .bits = {0},
      .tiles = {0, 3, 6, 9, 0xC, 0xF, 0x12, 1, 4, 7, 0xA, 0xD, 0x10, 0x13, 2, 5, 8, 0xB, 0xE, 0x11, 0, 3, 6, 9, 0xC, 0xF, 0x12, 1, 4, 7, 0xA, 0xD, 0x10, 0x13, 2, 5, 8, 0xB, 0xE, 0x11}},
     .early = 0, .npw = 55, .head_after = 0x5A1200D0, .size = 0xDC,
     .pw = {0x08ABCDEF, 0x3800FFFF, 0x000400B2, 0x0000FFFF, 0x000500B3, 0x000000FF, 0xFFFD00B9, 0x000000FF, 0xFFFB00B3, 0x02120000, 0xE3002008, 0xE403DD47, 0x09120024, 0x2EC0C0C0, 0x0026006A, 0x3E748109, 0x00260070, 0x000D810F, 0x002C006A, 0x00008709, 0x002C0070, 0x0000870F, 0x09120030, 0x2EC0C0C0, 0x00260070, 0x3E748119, 0x00260076, 0x000D811F, 0x002C0070, 0x00008719, 0x002C0076, 0x0000871F, 0x09120058, 0x2EC0C0C0, 0x0020006A, 0x3E748911, 0x00200070, 0x000D8917, 0x0026006A, 0x00008F11, 0x00260070, 0x00008F17, 0x09120080, 0x2EC0C0C0, 0x00200070, 0x3E748929, 0x00200076, 0x000D892F, 0x00260070, 0x00008F29, 0x00260076, 0x00008F2F, 0x021200A8, 0xE3006010, 0xE4013445}},
    {"rows past the map height",
     {.ax = 100, .ay = 50, .bx = 2, .by = 3, .cx = 2, .cy = 2, .dx = 0x10, .dy = 0x18, .dw = 0x36, .dh = 0x36,
      .idx = 2, .scale = 6, .mapw = 4, .maph = 3, .a4 = 1536, .a6 = 512, .p4 = 7680, .p8 = 4096, .p6 = 256, .sp0 = 0, .kseg1 = 0, .mapk = 0, .head = 0x5AABCDEF,
      .dr = {{8, 8, 320, 240}, {16, 16, 256, 224}, {0, 0, 100, 100}, {4, 5, 6, 7}},
      .bits = {0},
      .tiles = {0, 7, 0xE, 1, 8, 0xF, 2, 9, 0x10, 3, 0xA, 0x11, 4, 0xB, 0x12, 5, 0xC, 0x13, 6, 0xD, 0, 7, 0xE, 1, 8, 0xF, 2, 9, 0x10, 3, 0xA, 0x11, 4, 0xB, 0x12, 5, 0xC, 0x13, 6, 0xD}},
     .early = 0, .npw = 35, .head_after = 0x5A120080, .size = 0x8C,
     .pw = {0x08ABCDEF, 0x3800FFFF, 0x001600A0, 0x0000FFFF, 0x001700A1, 0x000000FF, 0x000F00A7, 0x000000FF, 0x000D00A1, 0x02120000, 0xE3002008, 0xE403DD47, 0x09120024, 0x2EC0C0C0, 0x002C0064, 0x3E748909, 0x002C006A, 0x000D890F, 0x00320064, 0x00008F09, 0x0032006A, 0x00008F0F, 0x09120030, 0x2EC0C0C0, 0x002C006A, 0x3E748939, 0x002C0070, 0x000D893F, 0x0032006A, 0x00008F39, 0x00320070, 0x00008F3F, 0x02120058, 0xE3006010, 0xE4013445}},
    {"all 20 tiles, 20 and 255 as tile 0 (8x3 map)",
     {.ax = 100, .ay = 50, .bx = 8, .by = 3, .cx = 0, .cy = 0, .dx = 0x10, .dy = 0x18, .dw = 0x36, .dh = 0x36,
      .idx = 5, .scale = 6, .mapw = 8, .maph = 3, .a4 = 1536, .a6 = 512, .p4 = 7680, .p8 = 4096, .p6 = 256, .sp0 = 0, .kseg1 = 0, .mapk = 0, .head = 0x5AABCDEF,
      .dr = {{8, 8, 320, 240}, {16, 16, 256, 224}, {0, 0, 100, 100}, {4, 5, 6, 7}},
      .bits = {0},
      .tiles = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 0xA, 0xB, 0xC, 0xD, 0xE, 0xF, 0x10, 0x11, 0x12, 0x13, 0x14, 0xFF, 0x15, 0xFF}},
     .early = 0, .npw = 255, .head_after = 0x5A1203F0, .size = 0x3FC,
     .pw = {0x08ABCDEF, 0x3800FFFF, 0x000A00AC, 0x0000FFFF, 0x000B00AD, 0x000000FF, 0x000300B3, 0x000000FF, 0x000100AD, 0x02120000, 0xE3002008, 0xE403DD47, 0x09120024, 0x2EC0C0C0, 0x002C0064, 0x3E748109, 0x002C006A, 0x000D810F, 0x00320064, 0x00008709, 0x0032006A, 0x0000870F, 0x09120030, 0x2EC0C0C0, 0x002C006A, 0x3E748101, 0x002C0070, 0x000D8107, 0x0032006A, 0x00008701, 0x00320070, 0x00008707, 0x09120058, 0x2EC0C0C0, 0x002C0070, 0x3E748111, 0x002C0076, 0x000D8117, 0x00320070, 0x00008711, 0x00320076, 0x00008717, 0x09120080, 0x2EC0C0C0, 0x002C0076, 0x3E748119, 0x002C007C, 0x000D811F, 0x00320076, 0x00008719, 0x0032007C, 0x0000871F, 0x091200A8, 0x2EC0C0C0, 0x002C007C, 0x3E748121, 0x002C0082, 0x000D8127, 0x0032007C, 0x00008721, 0x00320082, 0x00008727, 0x091200D0, 0x2EC0C0C0, 0x002C0082, 0x3E748129, 0x002C0088, 0x000D812F, 0x00320082, 0x00008729, 0x00320088, 0x0000872F, 0x091200F8, 0x2EC0C0C0, 0x002C0088, 0x3E748131, 0x002C008E, 0x000D8137, 0x00320088, 0x00008731, 0x0032008E, 0x00008737, 0x09120120, 0x2EC0C0C0, 0x002C008E, 0x3E748139, 0x002C0094, 0x000D813F, 0x0032008E, 0x00008739, 0x00320094, 0x0000873F, 0x09120148, 0x2EC0C0C0, 0x00260064, 0x3E748141, 0x0026006A, 0x000D8147, 0x002C0064, 0x00008741, 0x002C006A, 0x00008747, 0x09120170, 0x2EC0C0C0, 0x0026006A, 0x3E748149, 0x00260070, 0x000D814F, 0x002C006A, 0x00008749, 0x002C0070, 0x0000874F, 0x09120198, 0x2EC0C0C0, 0x00260070, 0x3E748909, 0x00260076, 0x000D890F, 0x002C0070, 0x00008F09, 0x002C0076, 0x00008F0F, 0x091201C0, 0x2EC0C0C0, 0x00260076, 0x3E748901, 0x0026007C, 0x000D8907, 0x002C0076, 0x00008F01, 0x002C007C, 0x00008F07, 0x091201E8, 0x2EC0C0C0, 0x0026007C, 0x3E748911, 0x00260082, 0x000D8917, 0x002C007C, 0x00008F11, 0x002C0082, 0x00008F17, 0x09120210, 0x2EC0C0C0, 0x00260082, 0x3E748919, 0x00260088, 0x000D891F, 0x002C0082, 0x00008F19, 0x002C0088, 0x00008F1F, 0x09120238, 0x2EC0C0C0, 0x00260088, 0x3E748921, 0x0026008E, 0x000D8927, 0x002C0088, 0x00008F21, 0x002C008E, 0x00008F27, 0x09120260, 0x2EC0C0C0, 0x0026008E, 0x3E748929, 0x00260094, 0x000D892F, 0x002C008E, 0x00008F29, 0x002C0094, 0x00008F2F, 0x09120288, 0x2EC0C0C0, 0x00200064, 0x3E748931, 0x0020006A, 0x000D8937, 0x00260064, 0x00008F31, 0x0026006A, 0x00008F37, 0x091202B0, 0x2EC0C0C0, 0x0020006A, 0x3E748939, 0x00200070, 0x000D893F, 0x0026006A, 0x00008F39, 0x00260070, 0x00008F3F, 0x091202D8, 0x2EC0C0C0, 0x00200070, 0x3E748941, 0x00200076, 0x000D8947, 0x00260070, 0x00008F41, 0x00260076, 0x00008F47, 0x09120300, 0x2EC0C0C0, 0x00200076, 0x3E748949, 0x0020007C, 0x000D894F, 0x00260076, 0x00008F49, 0x0026007C, 0x00008F4F, 0x09120328, 0x2EC0C0C0, 0x0020007C, 0x3E748109, 0x00200082, 0x000D810F, 0x0026007C, 0x00008709, 0x00260082, 0x0000870F, 0x09120350, 0x2EC0C0C0, 0x00200082, 0x3E748109, 0x00200088, 0x000D810F, 0x00260082, 0x00008709, 0x00260088, 0x0000870F, 0x09120378, 0x2EC0C0C0, 0x00200088, 0x3E748109, 0x0020008E, 0x000D810F, 0x00260088, 0x00008709, 0x0026008E, 0x0000870F, 0x091203A0, 0x2EC0C0C0, 0x0020008E, 0x3E748109, 0x00200094, 0x000D810F, 0x0026008E, 0x00008709, 0x00260094, 0x0000870F, 0x021203C8, 0xE3006010, 0xE4013445}},
    {"KSEG1 pointer, scratch byte 1, scale -5",
     {.ax = 100, .ay = 50, .bx = 2, .by = 2, .cx = 0, .cy = 0, .dx = 0x10, .dy = 0x18, .dw = 0x36, .dh = 0x36,
      .idx = 2, .scale = -5, .mapw = 4, .maph = 3, .a4 = 1536, .a6 = 512, .p4 = 7680, .p8 = 4096, .p6 = 256, .sp0 = 1, .kseg1 = 1, .mapk = 0, .head = 0x5AABCDEF,
      .dr = {{8, 8, 320, 240}, {16, 16, 256, 224}, {0, 0, 100, 100}, {4, 5, 6, 7}},
      .bits = {0},
      .tiles = {2, 4, 6, 8}},
     .early = 0, .npw = 55, .head_after = 0x5A1200D0, .size = 0xDC,
     .pw = {0x08ABCDEF, 0x3800FFFF, 0x005D0022, 0x0000FFFF, 0x005E0023, 0x000000FF, 0x00560029, 0x000000FF, 0x00540023, 0x02120000, 0xE3004010, 0xE403BD0F, 0x09120024, 0x2EC0C0C0, 0x00370064, 0x3E748111, 0x0037005F, 0x000D8117, 0x00320064, 0x00008711, 0x0032005F, 0x00008717, 0x09120030, 0x2EC0C0C0, 0x0037005F, 0x3E748121, 0x0037005A, 0x000D8127, 0x0032005F, 0x00008721, 0x0032005A, 0x00008727, 0x09120058, 0x2EC0C0C0, 0x003C0064, 0x3E748109, 0x003C005F, 0x000D810F, 0x00370064, 0x00008709, 0x0037005F, 0x0000870F, 0x09120080, 0x2EC0C0C0, 0x003C005F, 0x3E748109, 0x003C005A, 0x000D810F, 0x0037005F, 0x00008709, 0x0037005A, 0x0000870F, 0x021200A8, 0xE3046010, 0xE4053445}},
    {"scale 7, head top byte kept, scratch byte 3, d.y + 0x300 clamped",
     {.ax = 100, .ay = 50, .bx = 2, .by = 1, .cx = 1, .cy = 1, .dx = 0x0, .dy = 0x12C, .dw = 0x140, .dh = 0xF0,
      .idx = 2, .scale = 7, .mapw = 4, .maph = 3, .a4 = 1536, .a6 = 512, .p4 = 7680, .p8 = 4096, .p6 = 256, .sp0 = 3, .kseg1 = 0, .mapk = 0, .head = 0xC3123456,
      .dr = {{8, 8, 320, 240}, {16, 16, 256, 224}, {0, 0, 100, 100}, {4, 5, 6, 7}},
      .bits = {0},
      .tiles = {9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9}},
     .early = 0, .npw = 35, .head_after = 0xC3120080, .size = 0x8C,
     .pw = {0x08123456, 0x3800FFFF, 0x000A00B1, 0x0000FFFF, 0x000B00B2, 0x000000FF, 0x000300B8, 0x000000FF, 0x000100B2, 0x02120000, 0xE3001404, 0xE4002C09, 0x09120024, 0x2EC0C0C0, 0x002B0064, 0x3E748149, 0x002B006B, 0x000D814F, 0x00320064, 0x00008749, 0x0032006B, 0x0000874F, 0x09120030, 0x2EC0C0C0, 0x002B006B, 0x3E748149, 0x002B0072, 0x000D814F, 0x0032006B, 0x00008749, 0x00320072, 0x0000874F, 0x02120058, 0xE307FC00, 0xE407FD3F}},
    {"angle 0x8000 (p5206 = -0x8000)",
     {.ax = 100, .ay = 50, .bx = 1, .by = 1, .cx = 0, .cy = 0, .dx = 0x10, .dy = 0x18, .dw = 0x36, .dh = 0x36,
      .idx = 2, .scale = 6, .mapw = 4, .maph = 3, .a4 = 1536, .a6 = 512, .p4 = 7680, .p8 = 4096, .p6 = -32768, .sp0 = 0, .kseg1 = 0, .mapk = 0, .head = 0x5AABCDEF,
      .dr = {{8, 8, 320, 240}, {16, 16, 256, 224}, {0, 0, 100, 100}, {4, 5, 6, 7}},
      .bits = {0},
      .tiles = {0}},
     .early = 0, .npw = 25, .head_after = 0x5A120058, .size = 0x64,
     .pw = {0x08ABCDEF, 0x3800FFFF, 0x000B00AE, 0x0000FFFF, 0x000B00B0, 0x000000FF, 0x000200B2, 0x000000FF, 0x000200AC, 0x02120000, 0xE3002008, 0xE403DD47, 0x09120024, 0x2EC0C0C0, 0x002C0064, 0x3E748109, 0x002C006A, 0x000D810F, 0x00320064, 0x00008709, 0x0032006A, 0x0000870F, 0x02120030, 0xE3006010, 0xE4013445}},
    {"angle from p5206 = 0x7FFF",
     {.ax = 100, .ay = 50, .bx = 1, .by = 1, .cx = 0, .cy = 0, .dx = 0x10, .dy = 0x18, .dw = 0x36, .dh = 0x36,
      .idx = 2, .scale = 6, .mapw = 4, .maph = 3, .a4 = 1536, .a6 = 512, .p4 = 7680, .p8 = 4096, .p6 = 32767, .sp0 = 0, .kseg1 = 0, .mapk = 0, .head = 0x5AABCDEF,
      .dr = {{8, 8, 320, 240}, {16, 16, 256, 224}, {0, 0, 100, 100}, {4, 5, 6, 7}},
      .bits = {0},
      .tiles = {0}},
     .early = 0, .npw = 25, .head_after = 0x5A120058, .size = 0x64,
     .pw = {0x08ABCDEF, 0x3800FFFF, 0x000B00AE, 0x0000FFFF, 0x000B00B0, 0x000000FF, 0x000200B2, 0x000000FF, 0x000200AC, 0x02120000, 0xE3002008, 0xE403DD47, 0x09120024, 0x2EC0C0C0, 0x002C0064, 0x3E748109, 0x002C006A, 0x000D810F, 0x00320064, 0x00008709, 0x0032006A, 0x0000870F, 0x02120030, 0xE3006010, 0xE4013445}},
    {"negative position differences",
     {.ax = 100, .ay = 50, .bx = 1, .by = 1, .cx = 0, .cy = 0, .dx = 0x10, .dy = 0x18, .dw = 0x36, .dh = 0x36,
      .idx = 2, .scale = 6, .mapw = 4, .maph = 3, .a4 = 8192, .a6 = 12288, .p4 = 256, .p8 = 0, .p6 = 256, .sp0 = 0, .kseg1 = 0, .mapk = 0, .head = 0x5AABCDEF,
      .dr = {{8, 8, 320, 240}, {16, 16, 256, 224}, {0, 0, 100, 100}, {4, 5, 6, 7}},
      .bits = {0},
      .tiles = {0}},
     .early = 0, .npw = 25, .head_after = 0x5A120058, .size = 0x64,
     .pw = {0x08ABCDEF, 0x3800FFFF, 0x00C40004, 0x0000FFFF, 0x00C50005, 0x000000FF, 0x00BD000B, 0x000000FF, 0x00BB0005, 0x02120000, 0xE3002008, 0xE403DD47, 0x09120024, 0x2EC0C0C0, 0x002C0064, 0x3E748109, 0x002C006A, 0x000D810F, 0x00320064, 0x00008709, 0x0032006A, 0x0000870F, 0x02120030, 0xE3006010, 0xE4013445}},
    {"map 32 wide: the bit and the tile byte index above 3",
     {.ax = 100, .ay = 50, .bx = 2, .by = 2, .cx = 30, .cy = 1, .dx = 0x10, .dy = 0x18, .dw = 0x36, .dh = 0x36,
      .idx = 7, .scale = 6, .mapw = 32, .maph = 4, .a4 = 1536, .a6 = 512, .p4 = 7680, .p8 = 4096, .p6 = 256, .sp0 = 0, .kseg1 = 0, .mapk = 3, .head = 0x5AABCDEF,
      .dr = {{8, 8, 320, 240}, {16, 16, 256, 224}, {0, 0, 100, 100}, {4, 5, 6, 7}},
      .bits = {0, 0, 0, 0, 0, 0, 0, 1},
      .tiles = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 0xA, 0xB, 0xC, 0xD, 0xE, 0xF, 0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17, 0x18, 0x19, 0x1A, 0x1B, 0x1C, 0x1D, 0x1E, 0x1F, 0x20, 0x21, 0x22, 0x23, 0x24, 0x25, 0x26, 0x27}},
     .early = 0, .npw = 45, .head_after = 0x5A1200A8, .size = 0xB4,
     .pw = {0x08ABCDEF, 0x3800FFFF, 0x0010FFF8, 0x0000FFFF, 0x0011FFF9, 0x000000FF, 0x0009FFFF, 0x000000FF, 0x0007FFF9, 0x02120000, 0xE3002008, 0xE403DD47, 0x09120024, 0x2EC0C0C0, 0x002C0064, 0x3E748109, 0x002C006A, 0x000D810F, 0x00320064, 0x00008709, 0x0032006A, 0x0000870F, 0x09120030, 0x2EC0C0C0, 0x00260064, 0x3E748109, 0x0026006A, 0x000D810F, 0x002C0064, 0x00008709, 0x002C006A, 0x0000870F, 0x09120058, 0x2EC0C0C0, 0x0026006A, 0x3E748109, 0x00260070, 0x000D810F, 0x002C006A, 0x00008709, 0x002C0070, 0x0000870F, 0x02120080, 0xE3006010, 0xE4013445}},
    {"c on the first quad's first coordinate word: the tile is read after the four coordinate stores",
     {.ax = 1, .ay = 1, .bx = 1, .by = 1, .cx = 0, .cy = 0, .dx = 0x10, .dy = 0x18, .dw = 0x36, .dh = 0x36,
      .idx = 2, .scale = 1, .mapw = 2, .maph = 2, .a4 = 1536, .a6 = 512, .p4 = 7680, .p8 = 4096, .p6 = 256, .sp0 = 0, .kseg1 = 0, .mapk = 0, .head = 0x5AABCDEF, .pc = 0x120038,
      .dr = {{8, 8, 320, 240}, {16, 16, 256, 224}, {0, 0, 100, 100}, {4, 5, 6, 7}},
      .bits = {0},
      .tiles = {0, 1, 2, 3}},
     .patch = P_OVL0, .npatch = 27},
    {"the first quad's tag on Map_view_cell_size: the scale is read after the tag store",
     {.ax = 1, .ay = 1, .bx = 1, .by = 1, .cx = 0, .cy = 0, .dx = 0x10, .dy = 0x18, .dw = 0x36, .dh = 0x36,
      .idx = 2, .scale = 1, .mapw = 2, .maph = 2, .a4 = 1536, .a6 = 512, .p4 = 7680, .p8 = 4096, .p6 = 256, .sp0 = 0, .kseg1 = 0, .mapk = 0, .head = 0x5AABCDEF, .prim = 0x98004,
      .dr = {{8, 8, 320, 240}, {16, 16, 256, 224}, {0, 0, 100, 100}, {4, 5, 6, 7}},
      .bits = {0},
      .tiles = {0, 1, 2, 3}},
     .patch = P_OVL1, .npatch = 27},
    {"the first quad's tag on Map_view_cell_size, two cells: the second quad's scale carries the first quad's link",
     {.ax = 1, .ay = 1, .bx = 2, .by = 1, .cx = 0, .cy = 0, .dx = 0x10, .dy = 0x18, .dw = 0x36, .dh = 0x36,
      .idx = 2, .scale = 1, .mapw = 2, .maph = 2, .a4 = 1536, .a6 = 512, .p4 = 7680, .p8 = 4096, .p6 = 256, .sp0 = 0, .kseg1 = 0, .mapk = 0, .head = 0x5AABCDEF, .prim = 0x98004,
      .dr = {{8, 8, 320, 240}, {16, 16, 256, 224}, {0, 0, 100, 100}, {4, 5, 6, 7}},
      .bits = {0},
      .tiles = {0, 1, 2, 3}},
     .patch = P_OVL2, .npatch = 37},
    {"the gouraud quad's last corner on D_80098934: the display buffer is read before the last halfword is stored",
     {.ax = 2, .ay = -32747, .bx = 0, .by = 0, .cx = 0, .cy = 0, .dx = 0x10, .dy = 0x18, .dw = 0x36, .dh = 0x36,
      .idx = 2, .scale = 2, .mapw = 2, .maph = 2, .a4 = 1536, .a6 = 512, .p4 = 1536, .p8 = 512, .p6 = 0, .sp0 = 0, .kseg1 = 0, .mapk = 0, .head = 0x5AABCDEF, .prim = 0x98914, .head2 = 0x5A00ABCD,
      .dr = {{8, 8, 320, 240}, {16, 16, 256, 224}, {0, 0, 100, 100}, {4, 5, 6, 7}},
      .bits = {0},
      .tiles = {0}},
     .patch = P_OVL3, .npatch = 18},
    {"b on the first quad's first coordinate word: the loop bounds are read again after the stores",
     {.ax = 1, .ay = 1, .bx = 2, .by = 1, .cx = 0, .cy = 0, .dx = 0x10, .dy = 0x18, .dw = 0x36, .dh = 0x36,
      .idx = 2, .scale = 1, .mapw = 4, .maph = 3, .a4 = 1536, .a6 = 512, .p4 = 7680, .p8 = 4096, .p6 = 256, .sp0 = 0, .kseg1 = 0, .mapk = 0, .head = 0x5AABCDEF, .pb = 0x120038,
      .dr = {{8, 8, 320, 240}, {16, 16, 256, 224}, {0, 0, 100, 100}, {4, 5, 6, 7}},
      .bits = {0},
      .tiles = {1, 2, 3, 4, 5, 6, 7, 8}},
     .patch = P_OVL4, .npatch = 27},
    {"a on the first quad's second word: the position is read after the tag and the colour words",
     {.ax = 100, .ay = 50, .bx = 1, .by = 1, .cx = 0, .cy = 0, .dx = 0x10, .dy = 0x18, .dw = 0x36, .dh = 0x36,
      .idx = 2, .scale = 3, .mapw = 4, .maph = 3, .a4 = 1536, .a6 = 512, .p4 = 7680, .p8 = 4096, .p6 = 256, .sp0 = 0, .kseg1 = 0, .mapk = 0, .head = 0x5AABCDEF, .pa = 0x120034,
      .dr = {{8, 8, 320, 240}, {16, 16, 256, 224}, {0, 0, 100, 100}, {4, 5, 6, 7}},
      .bits = {0},
      .tiles = {2, 2, 2}},
     .patch = P_OVL5, .npatch = 27},
    {"d on the primitive pointer: the frame is read after the pointer is advanced",
     {.ax = 100, .ay = 50, .bx = 0, .by = 0, .cx = 0, .cy = 0, .dx = 0x10, .dy = 0x18, .dw = 0x20, .dh = 0x30,
      .idx = 2, .scale = 6, .mapw = 4, .maph = 3, .a4 = 1536, .a6 = 512, .p4 = 7680, .p8 = 4096, .p6 = 256, .sp0 = 2, .kseg1 = 0, .mapk = 0, .head = 0x5AABCDEF, .pd = SPW(0x70),
      .dr = {{8, 8, 320, 240}, {16, 16, 256, 224}, {0, 0, 100, 100}, {4, 5, 6, 7}},
      .bits = {0},
      .tiles = {0}},
     .patch = P_OVL6, .npatch = 17},
    {"the gouraud quad's tag on Map_view_cell_size: the scale is read after the quad's five words",
     {.ax = 100, .ay = 50, .bx = 0, .by = 0, .cx = 0, .cy = 0, .dx = 0x10, .dy = 0x18, .dw = 0x36, .dh = 0x36,
      .idx = 2, .scale = 6, .mapw = 4, .maph = 3, .a4 = 1536, .a6 = 512, .p4 = 7680, .p8 = 4096, .p6 = 256, .sp0 = 0, .kseg1 = 0, .mapk = 0, .head = 0x5AABCDEF, .prim = 0x98034,
      .dr = {{8, 8, 320, 240}, {16, 16, 256, 224}, {0, 0, 100, 100}, {4, 5, 6, 7}},
      .bits = {0},
      .tiles = {0}},
     .patch = P_OVL7, .npatch = 17},
    {"the gouraud quad's third word on Player_work_pos: the player's position is read after the quad's five words",
     {.ax = 100, .ay = 50, .bx = 0, .by = 0, .cx = 0, .cy = 0, .dx = 0x10, .dy = 0x18, .dw = 0x36, .dh = 0x36,
      .idx = 2, .scale = 6, .mapw = 4, .maph = 3, .a4 = 1536, .a6 = 512, .p4 = 7680, .p8 = 4096, .p6 = 256, .sp0 = 0, .kseg1 = 0, .mapk = 0, .head = 0x5AABCDEF, .prim = 0xB51B8,
      .dr = {{8, 8, 320, 240}, {16, 16, 256, 224}, {0, 0, 100, 100}, {4, 5, 6, 7}},
      .bits = {0},
      .tiles = {0}},
     .patch = P_OVL8, .npatch = 17},
};
#define NROWS (sizeof(rows) / sizeof(rows[0]))

/* ---- the live state of a case ---- */
/* the addresses of the four rects of the case (set by put_in, read by the model) */
static u32 cur_a = RC, cur_b = RC + 8, cur_c = RC + 0x10, cur_d = RC + 0x18;

static void put_in(const In *in) {
    u32 i, base = STG + (u32)in->idx * 12u;

    hw32(V_IDX, (u32)in->idx);
    hw32(V_SCALE, (u32)in->scale);
    hw32(V_TILEP, in->garbage ? 0x12345678u : ((in->mapk & 2 ? PS1_KSEG1_BASE : PS1_KSEG0_BASE) | TILM));
    hw32(V_BITP, in->garbage ? 0x1234567Cu : ((in->mapk & 1 ? PS1_KSEG1_BASE : PS1_KSEG0_BASE) | BITM));
    cur_a = in->pa ? in->pa : RC;
    cur_b = in->pb ? in->pb : RC + 8;
    cur_c = in->pc ? in->pc : RC + 0x10;
    cur_d = in->pd ? in->pd : RC + 0x18;
    hw32(V_DISP, in->disp ? in->disp : (PS1_KSEG0_BASE | DB));
    hw32(DB + 0x78, in->head);
    if (in->head2)
        hw32(DB2 + 0x78, in->head2);
    *hp(base + 2) = in->mapw;
    *hp(base + 3) = in->maph;
    hw16(base + 8, (u16)in->a4);
    hw16(base + 0xA, (u16)in->a6);
    hw16(P_C4, (u16)in->p4);
    hw16(P_C8, (u16)in->p8);
    hw16(P_ANG, (u16)in->p6);
    for (i = 0; i < 4; i++) {
        hw16(V_DR + 8 * i + 0, (u16)in->dr[i][0]);
        hw16(V_DR + 8 * i + 2, (u16)in->dr[i][1]);
        hw16(V_DR + 8 * i + 4, (u16)in->dr[i][2]);
        hw16(V_DR + 8 * i + 6, (u16)in->dr[i][3]);
    }
    for (i = 0; i < 16; i++)
        *hp(BITM + i) = in->bits[i];
    for (i = 0; i < 128; i++)
        *hp(TILM + i) = in->tiles[i];
    hw16(cur_a + 0, (u16)in->ax);
    hw16(cur_a + 2, (u16)in->ay);
    hw16(cur_b + 0, (u16)in->bx);
    hw16(cur_b + 2, (u16)in->by);
    hw16(cur_c + 0, (u16)in->cx);
    hw16(cur_c + 2, (u16)in->cy);
    hw16(cur_d + 0, in->dx);
    hw16(cur_d + 2, in->dy);
    hw16(cur_d + 4, in->dw);
    hw16(cur_d + 6, in->dh);
    *hp(SPW(0)) = in->sp0;
    hw32(SPW(0x70), (in->kseg1 ? PS1_KSEG1_BASE : PS1_KSEG0_BASE) | (in->prim ? in->prim : PRIM));
}

static double sine_of(s32 a) {
    return sin(2.0 * M_PI * (double)(a & 0xFFF) / 4096.0);
}
static s32 model_rsin(s32 a) {
    return (s32)lround(4096.0 * sine_of(a));
}
static s32 model_rcos(s32 a) {
    return model_rsin(a + 1024);
}

/* fill every window with its pattern, the sine table with the formula, then the case */
static void setup(const In *in, u32 tag) {
    u32 w, i;

    for (w = 0; w < NW; w++) {
        u8 *h = host_of((int)w);

        for (i = 0; i < WIN[w].len; i++)
            h[i] = (u8)(((i * 0x2B + w * 0x15 + tag * 0x37) & 0x7F) | 0x80);
    }
    for (i = 0; i <= 1024; i++)
        hw16(SINE + 2 * i, (u32)(s32)lround(4096.0 * sin(2.0 * M_PI * (double)i / 4096.0)));
    put_in(in);
}

/* ---- the model: the asm's loads and stores in order on a shadow image ---- */
typedef struct {
    int early, g4, area_sp0[4], cells, col_skip_w, col_skip_neg, col_skip_bit, row_skip_h, row_skip_neg, bx_le0, by_le0, kseg1, scale_neg, scale_odd, d_shift,
        tile[21], bits_hit_below, bits_cell_ne_col, d_clamp, garbage, ang_neg, ang_big;
} Cov;
static Cov cov;
static int cov_on;
#define COV(f) \
    do {       \
        if (cov_on) \
            cov.f++; \
    } while (0)

#define NFLAW 18
static int flaw; /* 0: the asm; 1..NFLAW: a flawed model (see run_flaws); 18 is the first version's model (r1): 11, 12 and 13 together */
#define FL(n) (flaw == (n) || (flaw == 18 && ((n) == 11 || (n) == 12 || (n) == 13)))

static s32 clampi(s32 v, s32 lo, s32 hi) {
    return v < lo ? lo : v > hi ? hi : v;
}

/* the library's SetDrawArea on the packet at `p`: length 2, then GP0(E3h) / GP0(E4h) for the rect (x, y, w, h), measured rule */
static void m_setdrawarea(Img *m, u32 p, s32 x, s32 y, s32 w, s32 h) {
    wr(m, p, tag_with_len(rd(m, p), 2));
    wr(m, p + 4, 0xE3000000u | ((u32)clampi(y, 0, 511) << 10) | (u32)clampi(x, 0, 1023));
    wr(m, p + 8, 0xE4000000u | ((u32)clampi((s16)(y + h - 1), 0, 511) << 10) | (u32)clampi((s16)(x + w - 1), 0, 1023));
}

/* the asm's link, as the original stores it: a0 = D_80098934 loaded each time, the packet's word 0 first, then the head */
static void m_link(Img *m, u32 prim) {
    u32 db = RAMO(rd(m, V_DISP));
    u32 v1 = rd(m, RAMO(prim));
    u32 v0 = rd(m, db + 0x78);

    v1 = tag_with_link(v1, tag_link(v0));
    wr(m, RAMO(prim), v1);
    v0 = rd(m, db + 0x78);
    v0 = tag_with_link(v0, tag_link(prim));
    wr(m, db + 0x78, v0);
}

/* the texture words of a tile from the cell's column and row (the formula; the table TW holds the asm's constants) */
static void m_tile_words(s32 tile, u32 out[4]) {
    s32 t = tile < 20 ? tile : 0;
    s32 j = t % 10, m = j == 0 ? 1 : j == 1 ? 0 : j;
    u32 u = 1u + 8u * (u32)m, v = 0x81u + (t >= 10 ? 8u : 0u);

    if (flaw == 3 && tile >= 20)
        t = tile % 20, j = t % 10, m = j == 0 ? 1 : j == 1 ? 0 : j, u = 1u + 8u * (u32)m, v = 0x81u + (t >= 10 ? 8u : 0u);
    out[0] = 0x3E740000u | (v << 8) | u;
    out[1] = 0x000D0000u | (v << 8) | (u + 6u);
    out[2] = ((v + 6u) << 8) | u;
    out[3] = ((v + 6u) << 8) | (u + 6u);
}

/* the first link of the gouraud quad: the display buffer pointer and the tag word were loaded before the last corner was stored (8005E3A8, 8005E3B0), the head
 * words are loaded now */
static void m_link_pre(Img *m, u32 prim, u32 dbp, u32 tagw) {
    u32 db = RAMO(dbp);
    u32 v1 = tagw;
    u32 v0 = rd(m, db + 0x78);

    v1 = tag_with_link(v1, tag_link(v0));
    wr(m, RAMO(prim), v1);
    v0 = rd(m, db + 0x78);
    v0 = tag_with_link(v0, tag_link(prim));
    wr(m, db + 0x78, v0);
}

/* The asm of Map_view_draw_cells in order: every load where the asm makes it, relative to the stores (the addresses in the comments are the asm's); the extra reads of d.y / d.h,
 * scale / p4, b.x and the angle are instrumentation (flawed-model snapshots, coverage counters) and feed no store.
 * The rects a, b, c, d are not at fixed places: a row may put them on the primitives. Flawed models (flaw 11..17) are the readings of the first version (r1),
 * which kept values the asm loads again. */
static void model(Img *m) {
    const u32 A = cur_a, B = cur_b, C = cur_c, D = cur_d;
    u32 s0, v1, fp, sp30, t0, scale, off12, t1, t2, tagw, dbp, sp0b, k, g;
    s32 v0, s1, s2, s3, lo1, lo2, a0, a1, half, idx, p4, p8, a4, a6, c0, c1, ang, ax, ay, y3, bx, by, cellv = 0;
    s32 pre_scale, pre_p4, scale_p3, ax_p3, ay_p3, bx_first = 0, by_first = 0, dx0, dy0, dw0, dh0;

    /* 8005E17C: d.x + d.w, the early return */
    dx0 = rds(m, D);
    dw0 = rds(m, D + 4);
    dy0 = (s32)rdu(m, D + 2);
    dh0 = (s32)rdu(m, D + 6);
    v0 = dx0 + dw0;
    if (flaw == 10 ? v0 <= 0 : v0 < 0) {
        COV(early);
        return;
    }
    /* 8005E1A0 .. 8005E1C8: the row index, the pointer, the row's width and height */
    v1 = rd(m, V_IDX);
    s0 = rd(m, SPW(0x70));
    off12 = v1 * 12u;
    fp = rdb(m, STG + 2 + off12);
    sp30 = rdb(m, STG + 3 + off12);
    pre_scale = (s32)rd(m, V_SCALE);
    pre_p4 = rds(m, P_C4);
    /* 8005E1D8, 8005E1E0: the pointer advanced, the quad's tag */
    wr(m, SPW(0x70), s0 + 0x24u);
    g = RAMO(s0);
    wr(m, g, 0x08000000u);
    /* 8005E1E4: the row index is loaded again, after the tag store */
    idx = (s32)rd(m, V_IDX);
    /* 8005E1EC .. 8005E1FC: the other four words */
    wr(m, g + 0xC, 0xFFFFu);
    wr(m, g + 4, 0x3800FFFFu);
    wr(m, g + 0x14, 0xFFu);
    if (flaw != 8)
        wr(m, g + 0x1C, 0xFFu);
    /* 8005E204 .. 8005E284: nine loads, after the five words */
    p4 = rds(m, P_C4);
    a4 = rds(m, STG + 8 + (u32)idx * 12u);
    scale = rd(m, V_SCALE);
    c0 = rds(m, C);
    p8 = rds(m, P_C8);
    a6 = rds(m, STG + 0xA + (u32)idx * 12u);
    c1 = rds(m, C + 2);
    ang = rds(m, P_ANG);
    ax = rds(m, A);
    ay = rds(m, A + 2);
    if (flaw == 14) {
        scale = (u32)pre_scale;
        p4 = pre_p4;
    }
    scale_p3 = (s32)scale;
    ax_p3 = ax;
    ay_p3 = ay;
    lo1 = (s32)(u32)((long long)(((p4 - a4) >> 9) - c0) * (long long)(s32)scale);
    lo2 = (s32)(u32)((long long)(((p8 - a6) >> 9) - c1) * (long long)(s32)scale);
    s1 = flaw == 6 ? ang : -ang;
    half = (s32)(scale >> 1);
    s2 = ax + lo1 + half;
    s3 = ay - lo2 - half;
    wrh(m, g + 0x8, (u32)(s2 + ((model_rsin(s1 - 0x40) * 6 + 0x800) >> 12)));
    wrh(m, g + 0xA, (u32)(s3 + ((model_rcos(s1 - 0x40) * 6 + 0x800) >> 12)));
    wrh(m, g + 0x10, (u32)(s2 + ((model_rsin(s1 + 0x40) * 6 + 0x800) >> 12)));
    wrh(m, g + 0x12, (u32)(s3 + ((model_rcos(s1 + 0x40) * 6 + 0x800) >> 12)));
    wrh(m, g + 0x18, (u32)(s2 + ((model_rsin(s1 + 0x600) * 4 + 0x800) >> 12)));
    wrh(m, g + 0x1A, (u32)(s3 + ((model_rcos(s1 + 0x600) * 4 + 0x800) >> 12)));
    wrh(m, g + 0x20, (u32)(s2 + ((model_rsin(s1 - 0x600) * 4 + 0x800) >> 12)));
    y3 = s3 + ((model_rcos(s1 - 0x600) * 4 + 0x800) >> 12);
    COV(g4);
    if (rds(m, P_ANG) < 0)
        COV(ang_neg);
    if (s1 > 0x1000 || s1 < -0x1000)
        COV(ang_big);
    if ((s32)scale < 0)
        COV(scale_neg);
    if (scale & 1)
        COV(scale_odd);
    /* 8005E3A8, 8005E3B0, 8005E3B8: the tag word, the display buffer pointer and the scratchpad byte 0, before the last halfword is stored (8005E3C0) */
    tagw = rd(m, g);
    dbp = rd(m, V_DISP);
    sp0b = rdb(m, SPW(0));
    wrh(m, g + 0x22, (u32)y3);
    if (FL(13))
        dbp = rd(m, V_DISP);
    if (flaw != 7)
        m_link_pre(m, s0, dbp, tagw);

    /* 8005E3F8 .. 8005E40C: the first draw area */
    s0 = rd(m, SPW(0x70));
    wr(m, SPW(0x70), s0 + 0xCu);
    k = sp0b;
    COV(area_sp0[k & 3]);
    m_setdrawarea(m, RAMO(s0), rds(m, V_DR + 8u * k), rds(m, V_DR + 8u * k + 2), rds(m, V_DR + 8u * k + 4), rds(m, V_DR + 8u * k + 6));
    m_link(m, s0);
    if (flaw == 7)
        m_link(m, rd(m, SPW(0x70)) - 0xCu - 0x24u); /* flawed: the quad after the draw area (the quad's address is the earlier packet) */

    /* 8005E448 .. : the cells; b.y, b.x, c.y, c.x are read where the asm reads them */
    by = rds(m, B + 2);
    by_first = by;
    bx_first = rds(m, B);
    if (by <= 0) {
        COV(by_le0);
        goto last;
    }
    for (t2 = 0;;) {
        s32 rowv = rds(m, C + 2) + (s32)t2; /* 8005E46C */

        if (flaw == 2 ? !((u32)rowv <= sp30) : !((u32)rowv < sp30)) {
            if (rowv < 0)
                COV(row_skip_neg);
            else
                COV(row_skip_h);
            goto row_latch;
        }
        bx = rds(m, B); /* 8005E48C */
        if (bx <= 0) {
            COV(bx_le0);
            goto row_latch;
        }
        for (t1 = 0;;) {
            u32 a_col = (u32)(rds(m, C) + (s32)t1), cell, byte, tw[4], t5;
            s32 tile, rowc;

            if (!(a_col < fp)) { /* 8005E49C .. 8005E4A8 */
                if ((s32)a_col < 0)
                    COV(col_skip_neg);
                else
                    COV(col_skip_w);
                goto cell_latch;
            }
            rowc = rds(m, C + 2) + (s32)t2; /* 8005E4B4 */
            t5 = (u32)((long long)fp * (long long)rowc);
            v1 = rd(m, V_BITP); /* 8005E4C4 */
            cell = t5 + a_col;
            cellv = (s32)cell;
            byte = rdb(m, RAMO(v1) + (cell >> 3));
            if (flaw == 9 ? ((s32)((byte << (cell & 7)) << 24) < 0) : ((s32)((byte << (a_col & 7)) << 24) < 0)) {
                COV(col_skip_bit);
                if (flaw != 1)
                    goto cell_latch;
            } else if (flaw == 1) {
                goto cell_latch;
            }
            if ((cell & 7) != (a_col & 7))
                COV(bits_cell_ne_col);
            /* 8005E4F4 .. 8005E50C: the pointer advanced, the tag */
            t0 = rd(m, SPW(0x70));
            wr(m, SPW(0x70), t0 + 0x28u);
            g = RAMO(t0);
            wr(m, g, 0x09000000u);
            /* 8005E510: the scale is loaded again, after the tag store */
            scale = FL(12) ? (u32)scale_p3 : rd(m, V_SCALE);
            wr(m, g + 4, 0x2EC0C0C0u);
            /* 8005E540, 8005E544: a, after the two words */
            a0 = flaw == 16 ? ax_p3 : rds(m, A);
            a1 = flaw == 16 ? ay_p3 : rds(m, A + 2);
            a0 = a0 + (s32)t1 * (s32)scale;
            a1 = flaw == 4 ? a1 + (s32)t2 * (s32)scale : a1 - (s32)t2 * (s32)scale;
            wr(m, g + 8, ((u32)(a1 - (s32)scale) << 16) | ((u32)a0 & 0xFFFFu));
            wr(m, g + 0x10, ((u32)(a1 - (s32)scale) << 16) | ((u32)(a0 + (s32)scale) & 0xFFFFu));
            wr(m, g + 0x18, ((u32)a1 << 16) | ((u32)a0 & 0xFFFFu));
            wr(m, g + 0x20, ((u32)a1 << 16) | ((u32)(a0 + (s32)scale) & 0xFFFFu));
            /* 8005E58C .. 8005E5B8: c is loaded again, after the four coordinate words, and the tile's address is built from it */
            if (FL(11)) {
                tile = (s32)rdb(m, RAMO(rd(m, V_TILEP)) + cell);
            } else {
                s32 rowc2 = rds(m, C + 2) + (s32)t2;
                s32 colc2 = rds(m, C) + (s32)t1;
                u32 t6 = (u32)((long long)rowc2 * (long long)fp);

                tile = (s32)rdb(m, RAMO(rd(m, V_TILEP)) + t6 + (u32)colc2);
            }
            m_tile_words(tile, tw);
            COV(tile[tile < 20 ? tile : 20]);
            wr(m, g + 0xC, tw[0]);
            wr(m, g + 0x14, tw[1]);
            wr(m, g + 0x1C, tw[2]);
            wr(m, g + 0x24, tw[3]);
            m_link(m, t0);
            COV(cells);
        cell_latch:
            /* 8005E8F0: b.x is loaded again */
            t1++;
            if (!((s32)t1 < (flaw == 15 ? bx_first : rds(m, B))))
                break;
        }
    row_latch:
        /* 8005E910: b.y is loaded again */
        t2++;
        if (!((s32)t2 < (flaw == 15 ? by_first : rds(m, B + 2))))
            break;
    }
last:
    /* 8005E930 .. 8005E97C: the last draw area: the pointer, then d and the scratchpad byte 0 loaded after the pointer is advanced */
    s0 = rd(m, SPW(0x70));
    wr(m, SPW(0x70), s0 + 0xCu);
    {
        s32 rx = flaw == 17 ? dx0 : (s32)rdu(m, D);
        s32 rw = flaw == 17 ? dw0 : (s32)rdu(m, D + 4);
        s32 rh = flaw == 17 ? dh0 : (s32)rdu(m, D + 6);
        s32 ry = (s16)((flaw == 17 ? (u32)dy0 : rdu(m, D + 2)) + (flaw == 5 ? 0u : rdb(m, SPW(0)) << 8));

        if (rdb(m, SPW(0)) != 0)
            COV(d_shift);
        if (ry > 511 || ry < 0)
            COV(d_clamp);
        m_setdrawarea(m, RAMO(s0), (s16)rx, ry, (s16)rw, (s16)rh);
    }
    m_link(m, s0);
    (void)t1;
    (void)cellv;
    (void)pre_p4;
}

/* ---- the cases ---- */

/* the literal image of a row */
static void build_lit(const Row *r) {
    int k;

    im_lit = im_init;
    if (r->early)
        return;
    if (r->npatch) {
        for (k = 0; k < r->npatch; k++)
            wr(&im_lit, r->patch[k].a, r->patch[k].v);
        return;
    }
    for (k = 0; k < r->npw; k++)
        wr(&im_lit, PRIM + 4u * (u32)k, r->pw[k]);
    wr(&im_lit, DB + 0x78, r->head_after);
    wr(&im_lit, SPW(0x70), PS1_KSEG0_BASE | (PRIM + r->size));
}

/* the model's result with the pointer word in the KSEG0 form (the one place the C departs from the asm) */
static void run_model(Img *m) {
    u32 w;

    *m = im_init;
    model(m);
    w = rd(m, SPW(0x70));
    if (w != rd(&im_init, SPW(0x70))) /* an early return leaves the word as it was */
        wr(m, SPW(0x70), PS1_KSEG0_BASE | RAMO(w));
}

static void run_c(void) {
    img_load(&im_init);
    Map_view_draw_cells((Rect4 *)hp(cur_a), (Rect4 *)hp(cur_b), (Rect4 *)hp(cur_c), (Rect4 *)hp(cur_d));
    img_save(&im_c);
}

static int run_row(const Row *r, u32 tag) {
    int ok = 1;

    oob = 0;
    setup(&r->in, tag);
    img_save(&im_init);
    build_lit(r);
    run_model(&im_mod);
    run_c();
    if (img_cmp(r->name, "the model", &im_lit, &im_mod))
        ok = 0;
    if (img_cmp(r->name, "the C", &im_lit, &im_c))
        ok = 0;
    if (oob) {
        fprintf(stderr, "Map_view_draw_cells: row '%s': the model touched %d bytes outside its windows\n", r->name, oob);
        ok = 0;
    }
    return ok;
}

/* ---- the random cases ---- */
static u32 rng_state = 0x5E144u;
static u32 rng(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}
static s32 rr(s32 lo, s32 hi) { /* lo .. hi inclusive */
    return lo + (s32)(rng() % (u32)(hi - lo + 1));
}

static void random_in(In *in) {
    u32 i, mode = rng() % 16;

    memset(in, 0, sizeof(*in));
    in->idx = rr(0, 63);
    in->mapw = (u8)(mode == 0 ? 0 : rr(1, 24));
    in->maph = (u8)(mode == 1 ? 0 : rr(1, 16));
    in->bx = (s16)(mode == 2 ? rr(-3, 0) : rr(1, 12));
    in->by = (s16)(mode == 3 ? rr(-3, 0) : rr(1, 12));
    in->cx = (s16)(mode == 4 ? rr(-40, 40) : rr(-3, in->mapw + 2));
    in->cy = (s16)(mode == 5 ? rr(-40, 40) : rr(-3, in->maph + 2));
    in->ax = (s16)(mode == 6 ? (s16)rng() : rr(-100, 400));
    in->ay = (s16)(mode == 6 ? (s16)rng() : rr(-100, 300));
    in->scale = mode == 7 ? rr(-0x1000, 0x1000) : rr(-9, 40);
    in->dx = (u16)(mode == 8 ? rng() : (u32)rr(-300, 300));
    in->dw = (u16)(mode == 8 ? rng() : (u32)rr(0, 400));
    in->dy = (u16)(mode == 9 ? rng() : (u32)rr(0, 600));
    in->dh = (u16)(mode == 9 ? rng() : (u32)rr(0, 300));
    in->a4 = (s16)rng();
    in->a6 = (s16)rng();
    in->p4 = (s16)(mode == 10 ? rr(-0x2000, 0x2000) : (s16)rng());
    in->p8 = (s16)(mode == 10 ? rr(-0x2000, 0x2000) : (s16)rng());
    in->p6 = (s16)(mode == 11 ? rr(-0x8000, 0x7FFF) : rr(-0x1000, 0x1000));
    in->sp0 = (u8)rr(0, 3);
    in->kseg1 = (u8)(rng() & 1);
    in->mapk = (u8)(rng() & 3);
    in->head = rng();
    for (i = 0; i < 4; i++) {
        in->dr[i][0] = (s16)(mode == 12 ? (s16)rng() : rr(-20, 600));
        in->dr[i][1] = (s16)(mode == 12 ? (s16)rng() : rr(-20, 400));
        in->dr[i][2] = (s16)(mode == 12 ? (s16)rng() : rr(0, 700));
        in->dr[i][3] = (s16)(mode == 12 ? (s16)rng() : rr(0, 500));
    }
    for (i = 0; i < 16; i++)
        in->bits[i] = (u8)(mode == 13 ? 0 : mode == 14 ? 0xFF : rng() & rng());
    for (i = 0; i < 128; i++)
        in->tiles[i] = (u8)(rng() % 8 == 0 ? (rng() % 2 ? 255 : rr(20, 40)) : rr(0, 19));
    /* the tile and bit maps of up to 24 x 16 cells do not fit the 16 + 128 bytes: let a bigger map's cells read the window's fill (kept equal on both sides) */
    in->garbage = (u8)(((in->bx <= 0 || in->by <= 0) && (rng() & 1)) ? 1 : 0);
}

static int sweep(int n) {
    int i, bad = 0;
    In in;

    for (i = 0; i < n; i++) {
        random_in(&in);
        oob = 0;
        setup(&in, (u32)i + 1000u);
        img_save(&im_init);
        run_model(&im_mod);
        run_c();
        if (in.garbage)
            COV(garbage);
        if (img_cmp("sweep", "the C", &im_mod, &im_c) || oob) {
            fprintf(stderr, "Map_view_draw_cells: sweep case %d: a(%d,%d) b(%d,%d) c(%d,%d) d(0x%X,0x%X,0x%X,0x%X) idx %d map %ux%u scale %d sp0 %u\n", i, in.ax, in.ay, in.bx, in.by, in.cx,
                    in.cy, in.dx, in.dy, in.dw, in.dh, in.idx, in.mapw, in.maph, in.scale, in.sp0);
            if (++bad >= 3)
                return bad;
        }
    }
    return bad;
}

/* ---- the control: every flawed model must fail at least one literal row ---- */
static void run_flaws(void) {
    static const char *const FLAW_NAME[NFLAW + 1] = {"", "the visited sense inverted", "the row bound <= instead of <", "tile >= 20 as tile % 20", "the cells' y flipped",
                                                     "d.y without the scratchpad byte", "the angle not negated", "the quad linked after the first draw area", "the G4's +0x1C word not stored",
                                                     "the visited bit taken from the cell's own position", "x + w <= 0 returns",
                                                     "the tile read at the visited test's cell (r1: c not loaded again after the coordinate words)",
                                                     "the scale kept from the gouraud quad (r1: not loaded again after the quad's tag)",
                                                     "the display buffer read after the last corner is stored (r1: after all the stores)",
                                                     "the scale and the player's x read before the quad's five words",
                                                     "b.x and b.y kept from their first reads (not loaded again at the loop ends)",
                                                     "a kept from the gouraud quad (not loaded again after the quad's tag and colour)",
                                                     "d read before the pointer is advanced (not after)",
                                                     "the first version's model (r1): the tile at the visited test's cell, the scale kept, the display buffer after the last corner"};
    int f;
    u32 r;

    for (f = 1; f <= NFLAW; f++) {
        int caught = 0;
        char which[256] = "";

        for (r = 0; r < NROWS; r++) {
            oob = 0;
            setup(&rows[r].in, (u32)r + 1u);
            img_save(&im_init);
            build_lit(&rows[r]);
            flaw = f;
            run_model(&im_mod);
            flaw = 0;
            if (img_differs(&im_lit, &im_mod)) {
                caught++;
                if (strlen(which) < sizeof(which) - 8)
                    sprintf(which + strlen(which), " %u", (unsigned)r);
            }
        }
        if (!caught)
            fprintf(stderr, "Map_view_draw_cells: flawed model %d (%s) matches every literal row\n", f, FLAW_NAME[f]);
        else if (f >= 11)
            fprintf(stderr, "pc-functest: Map_view_draw_cells: flawed model %d (%s) fails the rows:%s\n", f, FLAW_NAME[f], which);
        FT_CHECK(caught > 0);
    }
}

void functest_Map_view_draw_cells(void) {
    static u8 saved_sine[0x802];
    u32 r, i;
    int a, ok_rows = 0, sweep_bad;

    memcpy(saved_sine, ps1ram + SINE, sizeof(saved_sine));

    /* the sine fixture: libgte's rsin / rcos on the filled table equal the formula for every angle of a turn and the wraps */
    setup(&rows[0].in, 1);
    {
        int bad = 0;

        for (a = -8192; a < 8192; a++)
            if (rsin(a) != model_rsin(a) || rcos(a) != model_rcos(a))
                bad++;
        FT_CHECK(bad == 0);
    }

    /* the rows */
    for (r = 0; r < NROWS; r++)
        ok_rows += run_row(&rows[r], (u32)r + 1u);
    FT_CHECK(ok_rows == (int)NROWS);

    /* the collateral-store control on a row that draws the most (the 8x3 map), literal image against both results */
    for (r = 0; r < NROWS; r++)
        if (rows[r].npw > 250) {
            setup(&rows[r].in, (u32)r + 1u);
            img_save(&im_init);
            build_lit(&rows[r]);
            run_model(&im_mod);
            run_c();
            FT_CHECK(!img_differs(&im_lit, &im_c) && !img_differs(&im_lit, &im_mod));
            FT_CHECK(img_control(&im_lit, &im_c, &im_mod));
        }

    run_flaws();

    /* the sweeps: model against the C over every window, the paths counted */
    cov_on = 1;
    memset(&cov, 0, sizeof(cov));
    sweep_bad = sweep(6000);
    cov_on = 0;
    FT_CHECK(sweep_bad == 0);

#define NEED(f, n) FT_CHECK(cov.f >= (n))
    NEED(early, 100);
    NEED(g4, 1000);
    for (i = 0; i < 4; i++)
        FT_CHECK(cov.area_sp0[i] >= 100);
    NEED(cells, 5000);
    NEED(col_skip_w, 500);
    NEED(col_skip_neg, 200);
    NEED(col_skip_bit, 1000);
    NEED(row_skip_h, 200);
    NEED(row_skip_neg, 200);
    NEED(bx_le0, 40);
    NEED(by_le0, 40);
    NEED(scale_neg, 100);
    NEED(scale_odd, 500);
    NEED(d_shift, 500);
    NEED(d_clamp, 100);
    NEED(garbage, 40);
    NEED(ang_neg, 300);
    NEED(ang_big, 40);
    NEED(bits_cell_ne_col, 100);
    for (i = 0; i < 21; i++)
        FT_CHECK(cov.tile[i] >= 40);
    fprintf(stderr,
            "pc-functest: Map_view_draw_cells: %u rows, sweeps: early %d, gouraud quads %d, cells %d (skipped: width %d, negative x %d, visited %d, row %d / negative %d), b.x <= 0 %d, b.y <= 0 %d, scale < 0 %d, odd %d, garbage pointers %d\n",
            (unsigned)NROWS, cov.early, cov.g4, cov.cells, cov.col_skip_w, cov.col_skip_neg, cov.col_skip_bit, cov.row_skip_h, cov.row_skip_neg, cov.bx_le0, cov.by_le0, cov.scale_neg, cov.scale_odd, cov.garbage);

    /* the literal tile table against the formula (the model's): 20 tiles, the table is the asm's constants */
    for (i = 0; i < 20; i++) {
        u32 tw[4];

        m_tile_words((s32)i, tw);
        FT_CHECK(tw[0] == TW[i][0] && tw[1] == TW[i][1] && tw[2] == TW[i][2] && tw[3] == TW[i][3]);
    }
    memcpy(ps1ram + SINE, saved_sine, sizeof(saved_sine));
}
