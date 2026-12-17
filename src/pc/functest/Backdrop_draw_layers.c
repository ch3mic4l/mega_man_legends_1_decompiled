/* Equivalence test of the FUNCTIONAL `Backdrop_draw_layers` (src/main/game_800203A8.c): the title screen's scrolling backgrounds, the frame's
 * scroll step and the eleven 0x38-byte records of D_800BBA90 (their scroll words, and the DR_MODE and the 32x32 SPRT tiles they draw).
 * The expectation comes from the original asm, read instruction by instruction (Backdrop_draw_layers.s of the matching build's split):
 *
 *   - with the word Frame_skip_scene_draw non-zero it returns at once: nothing is touched, not even the scratchpad word at 0x70 (the buffer cursor);
 *   - otherwise Draw_elapsed_backdrop_start = VSync(1); dx and dz are the differences of the words 0 and 2 of Camera_position_block and Camera_position_snapshot; dist = SquareRoot0(dx*dx + dz*dz),
 *     then (sq / dist + dist) >> 1 when it is not 0; Backdrop_frame_count += 1; Backdrop_parallax_drift -= dist * rsin(Camera_view_yaw - ratan2(dx, dz)) / 24 (the product
 *     kept to 32 bits, the division truncating: the asm's multiply by 0x2AAAAAAB);
 *   - per record (pointer walk, eleven of them), bit 0 of the byte at +0: the words +4/+8 copied to +0x10/+0x14 and the word +0xC to +0x18 (an
 *     unaligned copy, lwl/lwr); the byte at +1 set: +4 += h20 << 8, +8 += h22 << 8; clear: +4 from the scroll formula (the halfwords +0x1C,
 *     +0x20, +0x24, Camera_view_yaw, Backdrop_frame_count, Backdrop_parallax_drift) and +8 = (h1E << 16) - ((Camera_view_angles * 0xF0 / 13 - Camera_follow_position_y) << 11), Camera_view_angles taken
 *     as a signed angle below 0x800 and minus 0x1000 from there; then Title_wrap_background_scroll wraps them (into [0, h24 << 21) when the byte at +1 is set,
 *     into [0, h26 << 21) always) and copies their high halves to +0xC/+0xE;
 *   - bit 1 of the byte at +0 (read again): at the cursor a DR_MODE (tag len 2, the word h2A | byte +0x31 << 5 | 0xE1000000, a zero word; 0x14 bytes
 *     taken), then the tiles from the row (h0E >> 5, rounded to zero) and column (h0C >> 5) the scroll halfwords give, x from -(h0C mod 32) to
 *     below 320, y from -(h0E mod 32) to below 240, each a SPRT (tag len 4, the colour word +0x2C's low 24 bits | byte +0x30 << 25 | 0x64000000,
 *     x, y, the table word p34[row * h24 + col] + (h28 << 14), w = h = 32), columns wrapping at h24 and rows at h26; the last primitive's tag
 *     then points at the display buffer's ordering-table slot (D_80098934's TextDB, +0x70, index the byte +0x2F) and the slot at the DR_MODE;
 *   - at the end the cursor is stored back in the scratchpad word.
 *
 * Two expectations: (1) `asm_model()`, the asm's loads and stores in its own order on a full copy of RAM, calling the same real library callees
 * (SquareRoot0, ratan2, rsin over a sine table filled here) with the asm's arguments; the C must leave the whole RAM and the scratchpad word
 * byte-identical to it, the VSync(1) value excepted (checked against the clock read before and after the call); (2) literal cases whose
 * results are written out by hand (the tile grid of a resting background, the wrap of a moving one, the scroll step of a known scene).
 * The model never calls the C. Synthetic data in `ps1ram` at the data symbols' offsets; the records draw into a buffer, tables and an
 * ordering table placed in free RAM. Sizes stay in 1..16 (h24 = 0 would divide by zero, as in the asm, and a size of 1,024 or more would
 * make Title_wrap_background_scroll's wrap bound negative: the game's records do neither). */
#include "functest.h"

#include "clock.h"
#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"
#include "psyq/libgpu.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

void Backdrop_draw_layers(void);
s32 SquareRoot0(s32 x);
s32 ratan2(s32 y, s32 x);
s32 rsin(s32 a);
extern s16 D_80092348[1025]; /* libgte's quarter-wave table: rsin reads it, and it is zero in the test's RAM until filled */

#define OFF_8824 0x00098824u /* Frame_skip_scene_draw: the switch */
#define OFF_8934 0x00098934u /* D_80098934: the display buffer (a TextDB, its ordering table at +0x70) */
#define OFF_8970 0x00098970u /* Backdrop_frame_count: the frame counter */
#define OFF_8A78 0x00098A78u /* Backdrop_parallax_drift: the scroll */
#define OFF_39A4 0x000A39A4u /* Camera_follow_position_y */
#define OFF_39F0 0x000A39F0u /* Camera_position_block: words 0 and 2 */
#define OFF_3A00 0x000A3A00u /* Camera_position_snapshot: words 0 and 2 */
#define OFF_3A10 0x000A3A10u /* the halfword before Camera_view_yaw */
#define OFF_3A12 0x000A3A12u /* Camera_view_yaw */
#define OFF_9BD8 0x000D9BD8u /* Draw_elapsed_backdrop_start: the VSync(1) value */
#define OFF_RECS 0x000BBA90u /* D_800BBA90: 11 records of 0x38 bytes */
#define REC_SIZE 0x38u
#define NREC 11u

#define TAG_LEN_MASK ((u32)~PSX_TAG_ADDR_MASK) /* a tag's length byte */
#define TEXTDB 0x00150000u /* the display buffer: its ordering table at +0x70, 256 slots */
#define PRIMS 0x00160000u  /* the primitive buffer the scratchpad word points at */
#define TABLES 0x00170000u /* one tile table per record, 0x800 apart, starting 0x200 in (negative indices stay inside) */
#define TBL_STRIDE 0x800u
#define TBL_SKIP 0x200u

static u8 shadow[PS1_RAM_SIZE];

static u32 rng_state = 0x23144u;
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
static s32 rds16(const u8 *img, u32 off) {
    return (s16)rd16(img, off);
}
static u32 strip(u32 a) {
    return a & PS1_RAM_MASK;
}
static u32 sp70_get(void) {
    u32 v;
    memcpy(&v, g_scratch + 0x70, 4);
    return v;
}
static void sp70_set(u32 v) {
    memcpy(g_scratch + 0x70, &v, 4);
}

/* the high word of the signed 64-bit product (the asm's mfhi) */
static s32 mulhi(s32 a, s32 b) {
    return (s32)(((long long)a * (long long)b) >> 32);
}

/* Title_wrap_background_scroll, from its asm: the wrap of +4 (only with the byte at +1 set) and +8, then the high halves to +0xC/+0xE */
static void wrap_model(u8 *m, u32 rec) {
    s32 lim, w;

    if (m[rec + 1] != 0) {
        lim = (s32)((u32)rds16(m, rec + 0x24) << 21);
        w = (s32)rd32(m, rec + 4);
        while (w >= lim)
            w -= lim;
        while (w < 0)
            w += lim;
        wr32(m, rec + 4, (u32)w);
    }
    lim = (s32)((u32)rds16(m, rec + 0x26) << 21);
    w = (s32)rd32(m, rec + 8);
    while (w >= lim)
        w -= lim;
    while (w < 0)
        w += lim;
    wr32(m, rec + 8, (u32)w);
    wr16(m, rec + 0xC, rd16(m, rec + 6));
    wr16(m, rec + 0xE, rd16(m, rec + 0xA));
}

/* the asm on the image `m`; `vs` is the VSync(1) value the C's call got; `*cursor` is the scratchpad word */
static void asm_model(u8 *m, u32 vs, u32 *cursor) {
    s32 dx, dz, sq, dist, ang, sn, prod;
    u32 pp, s6, r;

    if (rd32(m, OFF_8824) != 0)
        return;
    dx = (s32)(rd32(m, OFF_39F0) - rd32(m, OFF_3A00));
    dz = (s32)(rd32(m, OFF_39F0 + 8) - rd32(m, OFF_3A00 + 8));
    sq = (s32)((u32)dx * (u32)dx + (u32)dz * (u32)dz);
    pp = *cursor;
    wr32(m, OFF_9BD8, vs);
    s6 = pp;
    dist = SquareRoot0(sq);
    if (dist != 0)
        dist = (sq / dist + dist) >> 1;
    wr32(m, OFF_8970, rd32(m, OFF_8970) + 1);
    ang = ratan2(dx, dz);
    sn = rsin(rds16(m, OFF_3A12) - ang);
    prod = (s32)((u32)dist * (u32)sn);
    wr32(m, OFF_8A78, rd32(m, OFF_8A78) - (u32)((mulhi(prod, 0x2AAAAAAB) >> 2) - (prod >> 31)));

    for (r = 0; r < NREC; r++) {
        u32 rec = OFF_RECS + r * REC_SIZE;

        if (m[rec] & 1) {
            s32 t;

            wr32(m, rec + 0x10, rd32(m, rec + 4));
            wr32(m, rec + 0x14, rd32(m, rec + 8));
            memmove(m + rec + 0x18, m + rec + 0xC, 4);
            t = rds16(m, rec + 0x24);
            if (m[rec + 1] == 0) {
                s32 q = (s32)rd32(m, OFF_8A78) / (t * t);
                u32 a2 = (u32)rds16(m, rec + 0x20) * rd32(m, OFF_8970);
                s32 v = rds16(m, OFF_3A12) + rds16(m, rec + 0x1C);
                s32 a1, b, w;

                v = (s32)((u32)(v + q) * 8u + (a2 >> 8));
                v = (v & 0x7FFF) << 5;
                wr32(m, rec + 4, (u32)(v * t) << 1);
                a1 = rds16(m, OFF_3A10);
                b = (a1 < 0x800 ? a1 : a1 - 0x1000) * 0xF0;
                w = ((mulhi(b, 0x4EC4EC4F) >> 2) - (b >> 31)) - (s32)rd32(m, OFF_39A4);
                wr32(m, rec + 8, ((u32)rds16(m, rec + 0x1E) << 16) - ((u32)w << 11));
            } else {
                wr32(m, rec + 4, rd32(m, rec + 4) + ((u32)rds16(m, rec + 0x20) << 8));
                wr32(m, rec + 8, rd32(m, rec + 8) + ((u32)rds16(m, rec + 0x22) << 8));
            }
            wrap_model(m, rec);
        }
        if (m[rec] & 2) {
            u32 a1 = pp + 0x14, t5, t6, t2, otaddr, last;
            s32 cols, rows, hv6, hv7, row, col0, y;

            wr32(m, strip(pp), 0x02000000u);
            wr32(m, strip(pp), (a1 & PSX_TAG_ADDR_MASK) | 0x02000000u);
            wr32(m, strip(pp) + 8, 0);
            wr32(m, strip(pp) + 4, (u32)rd16(m, rec + 0x2A) | ((u32)m[rec + 0x31] << 5) | 0xE1000000u);
            pp = a1;
            cols = rds16(m, rec + 0x24);
            hv7 = rds16(m, rec + 0xE);
            rows = rds16(m, rec + 0x26);
            t6 = (u32)rd16(m, rec + 0x28) << 14;
            t5 = rd32(m, rec + 0x34);
            t2 = ((u32)m[rec + 0x30] << 25) | 0x64000000u;
            row = (hv7 < 0 ? hv7 + 0x1F : hv7) >> 5;
            hv6 = rds16(m, rec + 0xC);
            col0 = (hv6 < 0 ? hv6 + 0x1F : hv6) >> 5;
            y = -(s32)(s16)(hv7 - (s32)((u32)row << 5));
            while (y < 0xF0) {
                s32 col = col0, x;

                hv6 = rds16(m, rec + 0xC);
                x = -(s32)(s16)(hv6 - (((hv6 < 0 ? hv6 + 0x1F : hv6) >> 5) << 5));
                while (x < 0x140) {
                    u32 e = rd32(m, strip(t5 + (u32)(row * cols + col) * 4u)), next = pp + 0x14;

                    wr16(m, strip(pp) + 8, (u16)x);
                    wr16(m, strip(pp) + 0xA, (u16)y);
                    col++;
                    wr32(m, strip(pp) + 0xC, e + t6);
                    if (col >= cols)
                        col = 0;
                    wr32(m, strip(pp), (next & PSX_TAG_ADDR_MASK) | 0x04000000u);
                    x += 0x20;
                    wr32(m, strip(pp) + 0x10, 0x00200020u);
                    wr32(m, strip(pp) + 4, (rd32(m, rec + 0x2C) & PSX_TAG_ADDR_MASK) | t2);
                    pp = next;
                }
                row++;
                if (row >= rows)
                    row = 0;
                y += 0x20;
            }
            last = strip(pp - 0x14);
            otaddr = strip(rd32(m, OFF_8934)) + 0x70u + (u32)m[rec + 0x2F] * 4u;
            wr32(m, last, (rd32(m, last) & TAG_LEN_MASK) | (rd32(m, otaddr) & PSX_TAG_ADDR_MASK));
            wr32(m, otaddr, (rd32(m, otaddr) & TAG_LEN_MASK) | (s6 & PSX_TAG_ADDR_MASK));
            s6 = pp;
        }
    }
    *cursor = pp;
}

typedef struct {
    u32 sw8824, w8970, w8a78, w39a4;
    s32 ax, az, bx, bz;
    u16 h3a10, h3a12;
    u8 rec[NREC][REC_SIZE];
} Case;

static u32 path_draw, path_move_formula, path_move_step, path_off, path_neg_scroll;

/* the C against the model: the whole RAM and the scratchpad word */
static void run_case(const Case *c, u32 tag) {
    u32 i, before, after, vs, cursor, bad = 0;
    int ok;

    wr32(ps1ram, OFF_8824, c->sw8824);
    wr32(ps1ram, OFF_8934, PS1_KSEG0_BASE + TEXTDB);
    wr32(ps1ram, OFF_8970, c->w8970);
    wr32(ps1ram, OFF_8A78, c->w8a78);
    wr32(ps1ram, OFF_39A4, c->w39a4);
    wr32(ps1ram, OFF_39F0, (u32)c->ax);
    wr32(ps1ram, OFF_39F0 + 8, (u32)c->az);
    wr32(ps1ram, OFF_3A00, (u32)c->bx);
    wr32(ps1ram, OFF_3A00 + 8, (u32)c->bz);
    wr16(ps1ram, OFF_3A10, c->h3a10);
    wr16(ps1ram, OFF_3A12, c->h3a12);
    wr32(ps1ram, OFF_9BD8, 0xD9BD8D9Bu);
    for (i = 0; i < NREC; i++)
        memcpy(ps1ram + OFF_RECS + i * REC_SIZE, c->rec[i], REC_SIZE);
    for (i = 0; i < 0x6000u; i++) /* the primitive buffer: a pattern, so a byte left unwritten is seen */
        ps1ram[PRIMS + i] = (u8)(i * 0x3B + tag);
    for (i = 0; i < 0x470u; i += 4)
        wr32(ps1ram, TEXTDB + i, rng());
    sp70_set(PS1_KSEG0_BASE + PRIMS);

    memcpy(shadow, ps1ram, PS1_RAM_SIZE);
    cursor = PS1_KSEG0_BASE + PRIMS;

    before = pc_clock_lines();
    Backdrop_draw_layers();
    after = pc_clock_lines();

    if (c->sw8824 == 0) {
        vs = rd32(ps1ram, OFF_9BD8);
        FT_CHECK(vs - before <= after - before); /* the clock between the two reads */
    } else {
        vs = 0;
        path_off++;
    }
    asm_model(shadow, vs, &cursor);

    ok = memcmp(shadow, ps1ram, PS1_RAM_SIZE) == 0;
    if (!ok) {
        for (bad = 0; bad < PS1_RAM_SIZE && shadow[bad] == ps1ram[bad]; bad++) {
        }
        fprintf(stderr, "Backdrop_draw_layers: case %u: RAM 0x%06X: got 0x%02X want 0x%02X\n", tag, bad, ps1ram[bad], shadow[bad]);
    }
    FT_CHECK(ok);
    if (sp70_get() != cursor)
        fprintf(stderr, "Backdrop_draw_layers: case %u: scratch 0x70 is 0x%08X, want 0x%08X\n", tag, sp70_get(), cursor);
    FT_CHECK(sp70_get() == cursor);
    for (i = 0; i < NREC; i++) {
        const u8 *r = c->rec[i];
        if (c->sw8824 != 0)
            break;
        if (r[0] & 1) { /* PS1-layout */
            if (r[1]) /* PS1-layout */
                path_move_step++;
            else
                path_move_formula++;
        }
        if (r[0] & 2) { /* PS1-layout */
            path_draw++;
            if ((s16)(r[0xC] | (u32)r[0xD] << 8) < 0 || (s16)(r[0xE] | (u32)r[0xF] << 8) < 0) /* PS1-layout */
                path_neg_scroll++;
        }
    }
}

static void put16(u8 *r, u32 off, u16 v) {
    r[off] = (u8)v;
    r[off + 1] = (u8)(v >> 8);
}
static void put32(u8 *r, u32 off, u32 v) {
    put16(r, off, (u16)v);
    put16(r, off + 2, (u16)(v >> 16));
}
static u32 get32(const u8 *img, u32 off) {
    return rd32(img, off);
}

/* a random record: flags `flags` (bits 0, 1; the other bits random), sizes 1..16, the scroll halfwords in range (or slightly negative) */
static void random_rec(Case *c, u32 i, u32 flags) {
    u8 *r = c->rec[i];
    u32 k;
    s32 cols = 1 + (s32)(rng() % 16u), rows = 1 + (s32)(rng() % 16u);

    for (k = 0; k < REC_SIZE; k++)
        r[k] = (u8)rng();
    r[0] = (u8)((rng() & 0xFCu) | flags); /* PS1-layout */
    if (rng() % 3u == 0)
        r[1] = 0; /* PS1-layout */
    put16(r, 0x24, (u16)cols);
    put16(r, 0x26, (u16)rows);
    put16(r, 0xC, (u16)(s16)((s32)(rng() % (u32)(cols * 32 + 40)) - 40));
    put16(r, 0xE, (u16)(s16)((s32)(rng() % (u32)(rows * 32 + 40)) - 40));
    put32(r, 0x34, PS1_KSEG0_BASE + TABLES + i * TBL_STRIDE + TBL_SKIP);
}

static void base_case(Case *c) {
    u32 i;

    memset(c, 0, sizeof(*c));
    c->w8970 = rng();
    c->w8a78 = rng();
    c->w39a4 = rng();
    c->ax = (s32)(rng() % 40001u) - 20000;
    c->az = (s32)(rng() % 40001u) - 20000;
    c->bx = (s32)(rng() % 40001u) - 20000;
    c->bz = (s32)(rng() % 40001u) - 20000;
    c->h3a10 = (u16)((s32)(rng() % 0x4001u) - 0x2000);
    c->h3a12 = (u16)rng();
    for (i = 0; i < NREC; i++)
        random_rec(c, i, rng() & 3u);
}

/* (2) literal: one resting background (bit 1 only) at scroll (0, 0), 1 x 1 tile, table word K: 10 x 8 tiles in a chain, then the slot */
static void literal_grid(void) {
    Case c;
    u32 i, n, p, k = 0x00C0FFEEu, slot = 0x41;

    base_case(&c);
    for (i = 0; i < NREC; i++)
        c.rec[i][0] = 0;
    {
        u8 *r = c.rec[3];
        r[0] = 2; /* PS1-layout */
        put16(r, 0xC, 0);
        put16(r, 0xE, 0);
        put16(r, 0x24, 1);
        put16(r, 0x26, 1);
        put16(r, 0x28, 3);       /* clut: 3 << 14 added to the table word */
        put16(r, 0x2A, 0x0123);  /* the DR_MODE's low bits */
        put16(r, 0x2C, 0x5678);  /* colour low half */
        put16(r, 0x2E, (u16)(slot << 8 | 0x9A)); /* colour third byte 0x9A; the slot */
        put16(r, 0x30, 0x0501);  /* byte +0x30 = 1 (<< 25), byte +0x31 = 5 (<< 5) */
        put32(r, 0x34, PS1_KSEG0_BASE + TABLES + TBL_SKIP);
    }
    wr32(ps1ram, TABLES + TBL_SKIP, k);
    run_case(&c, 9001);
    FT_CHECK(rd32(ps1ram, PRIMS + 0) == (0x02000000u | ((PRIMS + 0x14u) & PSX_TAG_ADDR_MASK)));
    FT_CHECK(rd32(ps1ram, PRIMS + 4) == (0xE1000000u | 0x0123u | (5u << 5)));
    FT_CHECK(rd32(ps1ram, PRIMS + 8) == 0);
    n = 0;
    for (p = PRIMS + 0x14u; n < 80; n++, p += 0x14u) {
        int ok = rd16(ps1ram, p + 8) == (u16)(n % 10u * 32u) && rd16(ps1ram, p + 0xA) == (u16)(n / 10u * 32u) &&
                 rd32(ps1ram, p + 0xC) == k + (3u << 14) && rd32(ps1ram, p + 0x10) == 0x00200020u &&
                 rd32(ps1ram, p + 4) == (0x64000000u | (1u << 25) | 0x9A5678u);
        if (n < 79)
            ok = ok && rd32(ps1ram, p) == (0x04000000u | ((p + 0x14u) & PSX_TAG_ADDR_MASK));
        FT_CHECK(ok);
        if (!ok)
            break;
    }
    /* the last tile's tag holds the slot's old link; the slot points at the DR_MODE */
    FT_CHECK(sp70_get() == PS1_KSEG0_BASE + PRIMS + 81u * 0x14u);
    FT_CHECK((rd32(ps1ram, TEXTDB + 0x70 + slot * 4) & PSX_TAG_ADDR_MASK) == (PRIMS & PSX_TAG_ADDR_MASK));
    FT_CHECK((rd32(ps1ram, PRIMS + 80u * 0x14u) >> 24) == 4u);
}

/* (2) literal: a moving background (bit 0, byte +1 set): steps h20 = 0x100, h22 = -0x100, sizes 2 x 3; +4 = 5 << 21 + 7 wraps to 1 << 21 + 7 + 0x10000,
 * +8 = 0x10 wraps up by 3 << 21; +0x10/+0x14 the old words, +0x18 the old +0xC, +0xC/+0xE the new high halves */
static void literal_wrap(void) {
    Case c;
    u32 i, rec = OFF_RECS + 5 * REC_SIZE;
    u32 w4 = (5u << 21) + 7u, w8 = 0x10u, wc = 0x13572468u, n4, n8;

    base_case(&c);
    for (i = 0; i < NREC; i++)
        c.rec[i][0] = 0;
    {
        u8 *r = c.rec[5];
        r[0] = 1; /* PS1-layout */
        r[1] = 1; /* PS1-layout */
        put32(r, 4, w4);
        put32(r, 8, w8);
        put32(r, 0xC, wc);
        put16(r, 0x20, 0x100);
        put16(r, 0x22, (u16)-0x100);
        put16(r, 0x24, 2);
        put16(r, 0x26, 3);
    }
    run_case(&c, 9002);
    n4 = (1u << 21) + 7u + 0x10000u;
    n8 = (u32)((s32)0x10 - 0x10000 + (3 << 21));
    FT_CHECK(get32(ps1ram, rec + 4) == n4);
    FT_CHECK(get32(ps1ram, rec + 8) == n8);
    FT_CHECK(get32(ps1ram, rec + 0x10) == w4 && get32(ps1ram, rec + 0x14) == w8 && get32(ps1ram, rec + 0x18) == wc);
    FT_CHECK(rd16(ps1ram, rec + 0xC) == (u16)(n4 >> 16) && rd16(ps1ram, rec + 0xE) == (u16)(n8 >> 16));
}

/* (2) literal: the scene step. dx = 3000, dz = 4000: sq = 25,000,000, the library's root then one Newton step; ratan2(3000, 4000) and the
 * sine are the library's (their own tests); Backdrop_parallax_drift -= dist * sin / 24; Backdrop_frame_count + 1; no record */
static void literal_scene(void) {
    Case c;
    u32 i;
    s32 sn, want, d;

    base_case(&c);
    for (i = 0; i < NREC; i++)
        c.rec[i][0] = 0;
    c.ax = 3500;
    c.bx = 500;
    c.az = 4100;
    c.bz = 100;
    c.h3a12 = 0x0400;
    c.w8970 = 41;
    c.w8a78 = 1000000;
    d = SquareRoot0(25000000);
    d = (25000000 / d + d) >> 1;
    FT_CHECK(d == 5000);
    sn = rsin(0x400 - ratan2(3000, 4000));
    want = 1000000 - (d * sn) / 24;
    run_case(&c, 9003);
    FT_CHECK(rd32(ps1ram, OFF_8970) == 42u);
    FT_CHECK((s32)rd32(ps1ram, OFF_8A78) == want);
}

void functest_Backdrop_draw_layers(void) {
    static u8 old_ram[PS1_RAM_SIZE];
    u8 old_sp[4];
    Case c;
    u32 i, j, tag = 1;

    FT_CHECK((u8 *)D_80092348 == ps1ram + 0x92348u); /* the sine table lies in the RAM the model copies */
    memcpy(old_ram, ps1ram, PS1_RAM_SIZE); /* the RAM and the scratchpad word as the other tests left them, put back at the end */
    memcpy(old_sp, g_scratch + 0x70, 4);
    for (i = 0; i <= 1024; i++)
        D_80092348[i] = (s16)lround(4096.0 * sin((double)i * 2.0 * M_PI / 4096.0));
    for (i = 0; i < NREC * TBL_STRIDE; i += 4)
        wr32(ps1ram, TABLES + i, rng());

    literal_grid();
    literal_wrap();
    literal_scene();

    /* the switch set: nothing moves */
    for (i = 0; i < 4; i++) {
        base_case(&c);
        c.sw8824 = (i == 0) ? 1u : rng() | 1u;
        run_case(&c, tag++);
    }
    /* still camera (dx = dz = 0: the root 0, no division), and one axis at a time */
    for (i = 0; i < 3; i++) {
        base_case(&c);
        c.bx = c.ax + (i == 1 ? 77 : 0);
        c.bz = c.az + (i == 2 ? -77 : 0);
        run_case(&c, tag++);
    }
    /* Camera_view_angles at the 0x800 edge, both sides, and negative */
    {
        static const s16 E[] = {0x7FF, 0x800, 0x801, -1, -0x800, 0x1FFF, -0x2000, 0};
        for (i = 0; i < sizeof(E) / sizeof(E[0]); i++) {
            base_case(&c);
            c.h3a10 = (u16)E[i];
            for (j = 0; j < NREC; j++)
                c.rec[j][1] = 0; /* every moving record takes the formula */
            run_case(&c, tag++);
        }
    }
    /* each flag combination for every record, the rest random */
    for (j = 0; j < 4; j++)
        for (i = 0; i < 8; i++) {
            u32 k;
            base_case(&c);
            for (k = 0; k < NREC; k++)
                random_rec(&c, k, j);
            run_case(&c, tag++);
        }
    /* the scroll halfwords at the 32-pixel edges and negative (bit 1 only, so they reach the draw unchanged) */
    {
        static const s16 H[] = {0, 1, 31, 32, 33, -1, -31, -32, -33, 63, 64};
        for (i = 0; i < sizeof(H) / sizeof(H[0]); i++)
            for (j = 0; j < sizeof(H) / sizeof(H[0]); j++) {
                u32 k;
                base_case(&c);
                for (k = 0; k < NREC; k++) {
                    random_rec(&c, k, 2);
                    put16(c.rec[k], 0x24, 4);
                    put16(c.rec[k], 0x26, 3);
                    put16(c.rec[k], 0xC, (u16)H[i]);
                    put16(c.rec[k], 0xE, (u16)H[j]);
                }
                run_case(&c, tag++);
            }
    }
    /* every record in the same ordering-table slot (the chains link through each other) */
    for (i = 0; i < 4; i++) {
        u32 k;
        base_case(&c);
        for (k = 0; k < NREC; k++)
            c.rec[k][0x2F] = (u8)(0x10 + i);
        run_case(&c, tag++);
    }
    /* random scenes */
    for (i = 0; i < 600; i++) {
        base_case(&c);
        run_case(&c, tag++);
    }

    /* every path reached */
    FT_CHECK(path_draw > 1000 && path_move_formula > 500 && path_move_step > 500 && path_off == 4 && path_neg_scroll > 100);
    memcpy(ps1ram, old_ram, PS1_RAM_SIZE);
    memcpy(g_scratch + 0x70, old_sp, 4);
}
