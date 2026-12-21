/* Equivalence test of `Map_clear_near_bits` (src/main/collide_moji_hud.c, MATCHING since m7-swfix18): clears the visited bits of the map bitmap around the player. Title rung of
 * `build/pc/fncov/default.json` (a leaf: no call).
 * The expectation comes from the original asm, read instruction by instruction (Map_clear_near_bits.s of the matching build's split):
 *
 *   - the two lists of nine signed bytes (Map_near_cell_dx for the column offsets, Map_near_cell_dy for the row offsets) are always copied to the stack first; their only
 *     use is to be read again in the loop, so the copies are not observable;
 *   - the gate: the word Map_overlay_flags and 1. Zero: nothing else happens, no store anywhere;
 *   - the row of the stage table: Map_overlay_stage_row (a signed word) times 12 (shift and add) plus the table's base. Its byte +2 is the map's width w, its byte +3
 *     the height h (both unsigned); its halfwords +8 and +10 (signed) are the origin; the player's position halfwords Player_work_pos (x) and D_800B51C8 (z) are
 *     signed too. The cell is the 32-bit difference arithmetically shifted right by 9 (floor division by 512), once for each axis;
 *   - for each of the nine pairs (column list byte i, row list byte i, both sign-extended): x = cell x + dx and y = cell y + dy as 32-bit words, and the
 *     UNSIGNED compares x < w, then y < h (so a negative value is outside); inside: the byte at Map_overlay_visited_address's address (a PS1 address, loaded inside the
 *     loop) plus ((w * y + x) shifted right by 3, arithmetically) is anded with the complement of (0x80 shifted right by x and 7): bit 7 - (x & 7) of the
 *     byte (the COLUMN's low bits, not those of the byte's bit index: the two agree only for a width that is a multiple of 8); the byte's other bits keep their value; the rest of the bitmap is not touched.
 *
 * Two independent expectations per case: (1) by construction in signed 64-bit arithmetic (floor division, 0 <= x < w and 0 <= y < h, the byte w * y + x counted in bits,
 * the bit the column x modulo 8 from the byte's top bit); (2) `asm_model()`, the asm's register sequence over a shadow image. Neither calls the C. Synthetic data at
 * the data symbols' offsets in `ps1ram` (the symbols: the build's data addresses, as in Hud_draw_sprite.c); the bitmap and a row table of rows past the
 * game's 64 are random bytes where nothing is wired, so a store anywhere else shows. The bitmap starts as mostly ones, so a cleared bit is visible.
 * The callers: not audited (this is a map-update routine; the lists' values at run time were not read), so no bound on the inputs is claimed.
 *
 * Inputs the test leaves out: a width or height of 0 is covered (nothing inside); a bitmap address outside RAM aborts in `PS1_P` (the asm would wrap in its
 * 32-bit sum): not covered, with a bitmap address inside RAM never written to outside it. */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"

#define SIGN_BIT (1u << 31)

#include <stdio.h>
#include <string.h>

void Map_clear_near_bits(void);

#define OFF_LISTX 0x00098038u /* Map_near_cell_dx: nine signed bytes */
#define OFF_LISTY 0x00098044u /* Map_near_cell_dy: nine signed bytes */
#define OFF_GATE 0x00098004u  /* Map_overlay_flags */
#define OFF_ROW 0x00098794u   /* Map_overlay_stage_row: the row index */
#define OFF_BMP 0x0009882Cu   /* Map_overlay_visited_address: the bitmap's address */
#define OFF_TAB 0x0008D19Cu   /* Map_stage_rows: the stage table, 12-byte rows */
#define OFF_PX 0x000B51C4u    /* Player_work_pos */
#define OFF_PZ 0x000B51C8u    /* D_800B51C8 */
#define BM 0x00140000u
#define BM_LEN 0x2000u
#define MARGIN 0x40u
#define TAB_LO (OFF_TAB - 0x100u)
#define TAB_LEN 0x600u /* rows -21 .. 100 */

static u8 shadow[PS1_RAM_SIZE];

static u32 rng_state = 0x5DCDCu;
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
static s16 rds16(const u8 *img, u32 off) {
    s16 v;
    memcpy(&v, img + off, 2);
    return v;
}
static void wr16(u8 *img, u32 off, u16 v) {
    memcpy(img + off, &v, 2);
}
static u32 strip(u32 a) {
    return a & PS1_RAM_MASK;
}

typedef struct {
    u32 gate;
    s32 row;
    u8 w, h;
    s16 ox, oy, px, pz;
    s8 dx[9], dy[9];
    u32 bmp; /* the bitmap's PS1 address as stored */
    int ones; /* 1: the bitmap starts mostly ones, 2: exactly all ones, 0: random */
} In;

/* the asm over a RAM image */
static void asm_model(u8 *img) {
    s8 sx[9], sy[9];
    u32 gate, i;
    u32 a1, t0, t3, v1, t2, t1;
    s32 idx;

    for (i = 0; i < 9; i++) {
        sx[i] = (s8)img[OFF_LISTX + i];
        sy[i] = (s8)img[OFF_LISTY + i];
    }
    gate = rd32(img, OFF_GATE);
    if ((gate & 1u) == 0)
        return;
    idx = (s32)rd32(img, OFF_ROW);
    {
        u32 v0 = (u32)idx * 3u * 4u; /* shift and add: times 3, times 4 */
        u32 base = OFF_TAB + v0;
        s32 a0, v1s;

        t0 = img[base + 2];
        a0 = rds16(img, base + 8);
        v1s = rds16(img, OFF_PX);
        t3 = img[base + 3];
        v1s = (s32)((u32)v1s - (u32)a0);
        a0 = rds16(img, base + 10);
        {
            s32 v0s = rds16(img, OFF_PZ);
            t2 = (u32)(v1s >> 9);
            v0s = (s32)((u32)v0s - (u32)a0);
            t1 = (u32)(v0s >> 9);
        }
    }
    for (i = 0; i < 9; i++) {
        a1 = t2 + (u32)(s32)sx[i];
        v1 = t1 + (u32)(s32)sy[i];
        if (a1 < t0 && v1 < t3) {
            s32 lo = (s32)(t0 * v1); /* signed multiply, low word */
            u32 p = strip(rd32(img, OFF_BMP)) + (u32)((s32)((u32)lo + a1) >> 3);
            u32 mask = ~(0x80u >> (a1 & 7u));
            img[strip(p)] = (u8)(img[strip(p)] & mask);
        }
    }
}

/* by construction, signed 64-bit */
static void construct(u8 *img, const In *in) {
    long long cx, cy;
    u32 i;

    if ((in->gate & 1u) == 0)
        return;
    cx = ((long long)in->px - in->ox);
    cy = ((long long)in->pz - in->oy);
    /* floor division by 512 */
    cx = (cx >= 0) ? cx / 512 : -((-cx + 511) / 512);
    cy = (cy >= 0) ? cy / 512 : -((-cy + 511) / 512);
    for (i = 0; i < 9; i++) {
        long long x = cx + in->dx[i], y = cy + in->dy[i];

        if (x >= 0 && x < in->w && y >= 0 && y < in->h) {
            long long bit = y * in->w + x;

            img[strip(in->bmp) + (u32)(bit / 8)] &= (u8)~(1u << (7 - (u32)(x % 8))); /* the bit is the column's, not the bit index's */
        }
    }
}

static int nhit, ncases, nskip_gate;
static int hit_x_edge, hit_y_edge;

static void run_case(const In *in, u32 tag) {
    u32 i, brow = OFF_TAB + (u32)in->row * 12u, bad = 0;
    int ok;
    u8 want[BM_LEN + 2 * MARGIN];

    /* random everywhere in the windows first (sentinels), then the wired fields */
    for (i = 0; i < TAB_LEN; i += 4)
        wr32(ps1ram, TAB_LO + i, rng());
    for (i = 0; i < BM_LEN + 2 * MARGIN; i++)
        ps1ram[BM - MARGIN + i] = (in->ones == 2) ? 0xFFu : in->ones ? (u8)(0xFF ^ ((rng() & 3u) == 0 ? (rng() & 0xFFu) : 0u)) : (u8)rng();
    for (i = 0; i < 0x20; i += 4)
        wr32(ps1ram, OFF_LISTX - 8 + i, rng()); /* around the two lists (they are 12 apart: 0x98038..0x98040, 0x98044..0x9804C) */
    for (i = 0; i < 9; i++) {
        ps1ram[OFF_LISTX + i] = (u8)in->dx[i];
        ps1ram[OFF_LISTY + i] = (u8)in->dy[i];
    }
    wr32(ps1ram, OFF_GATE, in->gate);
    wr32(ps1ram, OFF_ROW, (u32)in->row);
    wr32(ps1ram, OFF_BMP, in->bmp);
    wr32(ps1ram, OFF_PX - 4, rng());
    wr16(ps1ram, OFF_PX, (u16)in->px);
    wr16(ps1ram, OFF_PX + 2, (u16)rng());
    wr16(ps1ram, OFF_PZ, (u16)in->pz);
    wr16(ps1ram, OFF_PZ + 2, (u16)rng());
    ps1ram[brow + 2] = in->w;
    ps1ram[brow + 3] = in->h;
    wr16(ps1ram, brow + 8, (u16)in->ox);
    wr16(ps1ram, brow + 10, (u16)in->oy);

    memcpy(shadow + BM - MARGIN, ps1ram + BM - MARGIN, BM_LEN + 2 * MARGIN);
    memcpy(shadow + TAB_LO, ps1ram + TAB_LO, TAB_LEN);
    memcpy(shadow + 0x98000, ps1ram + 0x98000, 0x1000);
    memcpy(shadow + OFF_PX - 8, ps1ram + OFF_PX - 8, 0x18);
    memcpy(want, ps1ram + BM - MARGIN, sizeof(want));
    asm_model(shadow);
    {
        In cp = *in;
        u8 save[sizeof(want)];

        /* the construction works on the bitmap bytes at their addresses: use a scratch image of the window */
        memcpy(save, shadow + BM - MARGIN, sizeof(save));
        memcpy(shadow + BM - MARGIN, want, sizeof(want)); /* the pre-call bitmap */
        construct(shadow, &cp);
        FT_CHECK(memcmp(shadow + BM - MARGIN, save, sizeof(save)) == 0);
        memcpy(shadow + BM - MARGIN, save, sizeof(save));
    }
    {
        int changed = memcmp(shadow + BM - MARGIN, ps1ram + BM - MARGIN, sizeof(want)) != 0;

        nhit += changed;
        if (changed && (in->gate & 1u) == 0)
            FT_CHECK(0); /* the model changed something with the gate closed */
    }
    ncases++;
    nskip_gate += (in->gate & 1u) == 0;

    Map_clear_near_bits();

    ok = memcmp(ps1ram + BM - MARGIN, shadow + BM - MARGIN, sizeof(want)) == 0 && memcmp(ps1ram + TAB_LO, shadow + TAB_LO, TAB_LEN) == 0 &&
         memcmp(ps1ram + 0x98000, shadow + 0x98000, 0x1000) == 0 && memcmp(ps1ram + OFF_PX - 8, shadow + OFF_PX - 8, 0x18) == 0;
    if (!ok) {
        for (i = 0; i < sizeof(want); i++)
            if (ps1ram[BM - MARGIN + i] != shadow[BM - MARGIN + i]) {
                bad = i;
                break;
            }
        fprintf(stderr, "Map_clear_near_bits: case %u gate 0x%X row %d w %u h %u o (%d,%d) p (%d,%d): bitmap +0x%X got 0x%02X want 0x%02X\n", tag, in->gate, in->row, in->w,
                in->h, in->ox, in->oy, in->px, in->pz, bad, ps1ram[BM - MARGIN + bad], shadow[BM - MARGIN + bad]);
    }
    FT_CHECK(ok);
}

static In base_in(void) {
    In in;
    u32 i;

    memset(&in, 0, sizeof(in));
    in.gate = 1;
    in.row = 5;
    in.w = 8;
    in.h = 4;
    in.bmp = PS1_KSEG0_BASE + BM;
    in.ones = 1;
    for (i = 0; i < 9; i++) {
        in.dx[i] = (s8)((i % 3) - 1);
        in.dy[i] = (s8)((i / 3) - 1);
    }
    return in;
}

/* a hand-derived case: the 3x3 ring around cell (cx, cy) in a w x h map, origin (ox, oy), position inside cell (cx, cy) */
static void ring_case(u32 w, u32 h, s32 cx, s32 cy, u32 gate, u32 tag) {
    In in = base_in();

    in.w = (u8)w;
    in.h = (u8)h;
    in.ox = -100;
    in.oy = 700;
    in.px = (s16)(in.ox + cx * 512 + 37);
    in.pz = (s16)(in.oy + cy * 512 + 511);
    in.gate = gate;
    run_case(&in, tag);
}

void functest_Map_clear_near_bits(void) {
    static const u32 GATES[] = {0u, 1u, 2u, 3u, 4u, 5u, SIGN_BIT, (SIGN_BIT | 1u), 0xFFFFFFFEu, 0xFFFFFFFFu, 0x100u, 0x101u};
    static const s16 EDGE16[] = {0, 1, -1, 511, 512, -511, -512, -513, 513, 32767, -32768, 1024, -1024, 0x1234, -0x1234};
    static const u8 EDGEWH[] = {0, 1, 2, 7, 8, 9, 15, 16, 17, 100, 254, 255};
    enum { NG = sizeof(GATES) / sizeof(GATES[0]), NE = sizeof(EDGE16) / sizeof(EDGE16[0]), NW = sizeof(EDGEWH) / sizeof(EDGEWH[0]) };
    In in;
    u32 i, j, k, tag = 1;

    /* the gate: every bit pattern; only bit 0 opens it */
    for (i = 0; i < NG; i++) {
        in = base_in();
        in.gate = GATES[i];
        in.px = 600;
        in.pz = 700;
        in.ox = 0;
        in.oy = 0;
        run_case(&in, tag++);
    }

    /* the 3x3 ring at every position of a 10x4 map, and a map of width 17 (bits crossing a byte): each cell once, with the ring partly outside */
    for (j = 0; j < 4; j++)
        for (i = 0; i < 10; i++) {
            ring_case(10, 4, (s32)i, (s32)j, 1, tag++);
            ring_case(17, 3, (s32)i, (s32)j, 1, tag++);
        }
    /* cells outside by one and by far */
    for (i = 0; i < 6; i++) {
        static const s32 CX[] = {-2, -1, 10, 11, -127, 127}, CY[] = {-2, -1, 4, 5, 127, -127};
        ring_case(10, 4, CX[i], 1, 1, tag++);
        ring_case(10, 4, 3, CY[i], 1, tag++);
    }

    /* hand-derived: width 8, height 2, origin 0, position (3 * 512 + 5, 512): cell (3, 1); the first pair (0, 0) clears bit 8 + 3 = 11 of the map = the byte
     * at +1, bit 0x10; with the 3x3 ring the cells (2..4, 0..2) with y < 2: rows 0 and 1: bits 2, 3, 4 and 10, 11, 12 */
    in = base_in();
    in.w = 8;
    in.h = 2;
    in.ox = 0;
    in.oy = 0;
    in.px = 3 * 512 + 5;
    in.pz = 512;
    in.ones = 2;
    run_case(&in, tag++);
    /* the pin: bits 2, 3, 4 of both bytes cleared (0xFF minus 0x20, 0x10, 0x08), the margin and the other bytes still all ones */
    FT_CHECK(ps1ram[BM] == 0xC7 && ps1ram[BM + 1] == 0xC7);
    for (i = 2; i < 64; i++)
        FT_CHECK(ps1ram[BM + i] == 0xFF);
    memset(&in.dx, 0, sizeof(in.dx));
    memset(&in.dy, 0, sizeof(in.dy));
    run_case(&in, tag++);
    /* nine times the pair (0, 0): bit 11 only: the byte at +1 loses 0x10 */
    FT_CHECK(ps1ram[BM] == 0xFF && ps1ram[BM + 1] == 0xEF && ps1ram[BM + 2] == 0xFF);

    /* every width and height of the edge set against a position grid: x == w, y == h and the sign changes; the pairs of the ring */
    for (i = 0; i < NW; i++)
        for (j = 0; j < NW; j++)
            for (k = 0; k < 5; k++) {
                in = base_in();
                in.w = EDGEWH[i];
                in.h = EDGEWH[j];
                in.ox = EDGE16[k];
                in.oy = EDGE16[(k + 3) % NE];
                in.px = (s16)(in.ox + 512 * (s32)(EDGEWH[i] > 0 ? EDGEWH[i] - 1 : 0) + 20);
                in.pz = (s16)(in.oy + 512 * (s32)(EDGEWH[j] > 0 ? EDGEWH[j] - 1 : 0) + 3);
                if (EDGEWH[i] > 63 || EDGEWH[j] > 63) { /* keep the cell inside s16: the position is a halfword */
                    in.px = in.ox + (s16)(512 * 5 + 20);
                    in.pz = in.oy + (s16)(512 * 5 + 3);
                }
                run_case(&in, tag++);
            }

    /* w = h = 255 with four offset sets and positions that truncate to other cells (127 * 512 and 100 * 512 as halfwords are -512 and -14336, so the base cells are
     * (-2, 0), (0, 0), (-3, -28), (-1, -28)); NOT the map's last cell, which is the next block's job */
    for (i = 0; i < 4; i++) {
        in = base_in();
        in.w = 255;
        in.h = 255;
        in.ones = (i & 1u) != 0;
        memset(&in.dx, 0, sizeof(in.dx));
        memset(&in.dy, 0, sizeof(in.dy));
        in.dx[0] = (s8)((i & 1u) ? 127 : 0);
        in.dx[1] = (s8)((i & 1u) ? 127 : -1);
        in.dy[0] = (s8)((i & 2u) ? 127 : 0);
        in.dy[1] = (s8)((i & 2u) ? 127 : 0);
        in.dx[2] = -128;
        in.dy[2] = -128;
        in.dx[3] = 127;
        in.dy[3] = 127;
        in.px = (s16)(i < 2 ? 0 : 127 * 512);
        in.pz = (s16)(i < 2 ? 0 : 100 * 512);
        in.ox = (s16)((i & 1u) ? 0 : 600);
        in.oy = 0;
        run_case(&in, tag++);
    }

    /* the largest map's last cell (254, 254): origin -32768 and position 32767 on both axes give 65535 >> 9 = base cell 127 with no halfword truncation, offset 127
     * reaches cell 254. By construction from the asm: bit 255 * 254 + 254 = 65024, byte 8128 (its bit index >> 3), the column's 254 & 7 = 6, mask 0x80 >> 6 = 0x02,
     * so that byte goes from 0xFF to 0xFD and every other byte of the window (the margins too) stays 0xFF */
    for (i = 0; i < 4; i++) {
        /* i 0: w = h = 255 (the cell is inside: one clear); 1: w = h = 254; 2: w = 255, h = 254; 3: w = 254, h = 255 (x == w or y == h: rejected) */
        u32 w = (i == 0 || i == 2) ? 255u : 254u, h = (i == 0 || i == 3) ? 255u : 254u;

        in = base_in();
        in.w = (u8)w;
        in.h = (u8)h;
        in.ones = 2;
        in.ox = -32768;
        in.oy = -32768;
        in.px = 32767;
        in.pz = 32767;
        for (j = 0; j < 9; j++) {
            in.dx[j] = -128; /* cell -1: far outside as an unsigned value */
            in.dy[j] = -128;
        }
        in.dx[0] = 127;
        in.dy[0] = 127;
        run_case(&in, tag++);
        for (j = 0; j < BM_LEN + 2 * MARGIN; j++) {
            u32 off = BM - MARGIN + j;
            u8 want_byte = (i == 0 && off == BM + 8128u) ? 0xFDu : 0xFFu;

            FT_CHECK(ps1ram[off] == want_byte);
        }
    }
    /* the same corner with four neighbouring offset pairs, per map size: 255 x 255 clears (254,254) (byte 8128, 0xFD), (254,253) (bit 255 * 253 + 254 = 64769, byte 8096,
     * 0xFD), (253,254) (bit 65023, byte 8127, column 253 & 7 = 5, mask 0x04, 0xFB) and (253,253) (bit 64768, byte 8096, column 5, 0xFB: the byte 8096 ends 0xFD & 0xFB = 0xF9);
     * 254 x 254 rejects every pair with a coordinate 254 and clears only (253,253): bit 254 * 253 + 253 = 64515, byte 8064, 0xFB */
    for (i = 0; i < 2; i++) {
        in = base_in();
        in.w = (u8)(i == 0 ? 255 : 254);
        in.h = in.w;
        in.ones = 2;
        in.ox = -32768;
        in.oy = -32768;
        in.px = 32767;
        in.pz = 32767;
        for (j = 0; j < 9; j++) {
            in.dx[j] = -128;
            in.dy[j] = -128;
        }
        in.dx[0] = 127; in.dy[0] = 127;
        in.dx[1] = 127; in.dy[1] = 126;
        in.dx[2] = 126; in.dy[2] = 127;
        in.dx[3] = 126; in.dy[3] = 126;
        run_case(&in, tag++);
        for (j = 0; j < BM_LEN + 2 * MARGIN; j++) {
            u32 off = BM - MARGIN + j, rel = off - BM;
            u8 want_byte = 0xFFu;

            if (i == 0)
                want_byte = rel == 8128u ? 0xFDu : rel == 8127u ? 0xFBu : rel == 8096u ? 0xF9u : 0xFFu;
            else
                want_byte = rel == 8064u ? 0xFBu : 0xFFu;
            FT_CHECK(ps1ram[off] == want_byte);
        }
    }

    /* the stage table's row index: rows from -21 to 100 (the game has 64); a negative index and 0 */
    for (i = 0; i < 12; i++) {
        static const s32 ROWS[] = {-21, -3, -1, 0, 1, 7, 31, 63, 64, 65, 99, 100};
        in = base_in();
        in.row = ROWS[i];
        in.w = (u8)(5 + i);
        in.h = (u8)(3 + i % 5);
        in.ox = (s16)(i * 7);
        in.oy = (s16)(-i * 11);
        in.px = (s16)(in.ox + 512 * 2);
        in.pz = (s16)(in.oy + 512 * 1);
        run_case(&in, tag++);
    }

    /* the bitmap through KSEG1 and at another place; an odd start */
    for (i = 0; i < 4; i++) {
        in = base_in();
        in.bmp = ((i & 1u) ? PS1_KSEG1_BASE : PS1_KSEG0_BASE) + BM + (i & 2u ? 3u : 0u);
        in.w = 12;
        in.h = 12;
        in.px = 5 * 512 + 8;
        in.pz = 6 * 512 + 8;
        run_case(&in, tag++);
    }

    /* random cases: the lists' bytes random (mostly -3..3, now and then any byte), the origin and the position random halfwords near each other or far */
    for (i = 0; i < 12000; i++) {
        in = base_in();
        in.gate = (rng() % 8 == 0) ? rng() : 1u;
        in.row = (s32)(rng() % 120) - 20;
        in.w = (u8)((rng() % 3 == 0) ? rng() : (rng() % 20));
        in.h = (u8)((rng() % 3 == 0) ? rng() : (rng() % 20));
        in.ox = (s16)rng();
        in.oy = (s16)rng();
        if (rng() % 4 != 0) {
            in.px = (s16)(in.ox + (s32)(rng() % (512u * ((u32)in.w + 4u))) - 512 * 2);
            in.pz = (s16)(in.oy + (s32)(rng() % (512u * ((u32)in.h + 4u))) - 512 * 2);
        } else {
            in.px = (s16)rng();
            in.pz = (s16)rng();
        }
        for (j = 0; j < 9; j++) {
            in.dx[j] = (s8)((rng() % 5 == 0) ? (s32)rng() : (s32)(rng() % 7) - 3);
            in.dy[j] = (s8)((rng() % 5 == 0) ? (s32)rng() : (s32)(rng() % 7) - 3);
        }
        in.ones = (rng() & 3u) != 0;
        in.bmp = ((rng() & 1u) ? PS1_KSEG1_BASE : PS1_KSEG0_BASE) + BM + 4u * (rng() % 8);
        run_case(&in, tag++);
    }
    FT_CHECK(ncases > 12000);
    FT_CHECK(nhit > ncases / 3);
    FT_CHECK(nskip_gate > 100 && nskip_gate < ncases / 2);
    (void)hit_x_edge;
    (void)hit_y_edge;
}
