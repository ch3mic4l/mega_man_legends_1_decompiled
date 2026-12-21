/* Equivalence test of `Map_cells_around_point` (MATCHING since m7-mainrule1) (src/main/collide_moji_hud.c): lists the collision-grid cells that the square around a point
 * touches. Stage rung of `build/pc/fncov/default.json`.
 * The expectation comes from the original asm, read instruction by instruction (func_8004B1E0.s of the matching build's split):
 *
 *   - four (x, z) offset pairs of halfwords are built on the stack: pair 0 is (0x8000, 0x8000), pair 1 (ox, 0x8000), pair 2 (0x8000, oz), pair 3 (ox, oz);
 *     ox is 0x7E00 when the low 9 bits of the point's first halfword (loaded UNSIGNED, masked with 0x1FF) are below 0x101 (a signed compare against 0x101:
 *     the masked value is never negative), else 0x8200; oz the same from the third halfword (offset 4);
 *   - for each pair in order the cell column is ((signed halfword at +0) + (offset as an UNSIGNED halfword)) >> 9 (arithmetic shift of the 32-bit sum) minus
 *     the scratchpad byte 0x40 (unsigned), kept in 32 bits and compared UNSIGNED with the scratchpad halfword 0x44 (unsigned): not below it ends the whole
 *     scan, returning the count so far (so a negative column, a column beyond the width and a column equal to the width all end it). The row is the same
 *     from offset 4, byte 0x41 and halfword 0x46, tested after the column (the same ending);
 *   - cell = column + row * width in 32 bits (the multiply's low word); the tile is the signed halfword Map_tile_by_index(cell) returns (the table address is the
 *     word at scratchpad 0x48, the halfword read at cell * 2). A cell is listed when the tile is nonzero or the second argument (any 32-bit value) is nonzero;
 *     before it is stored, the list so far is scanned: only when the tile is POSITIVE (signed) is each earlier entry looked up (the entry as a SIGNED halfword,
 *     so a cell listed as 0x8000 or more reads back as a negative index and a cell of 0x10000 or more as its low 16 bits) and an equal tile skips the cell;
 *   - a listed cell is stored as its low 16 bits at scratchpad 0x118 + 2 * count and the count goes up; the return value is the count. Nothing else is written
 *     (the position halfwords and the tile table are only read).
 *
 * Two independent expectations per case: (1) by construction, in 64-bit integers with a floor division: the cell column of a corner is floor(x / 512) + 64 for
 * the first offset (0x8000 is 64 * 512), + 63 for 0x7E00 and + 65 for 0x8200 (63 and 65 times 512), minus the origin, accepted when 0 <= column < width; the list
 * is a vector of the 16-bit values and the duplicate rule is applied to it; (2) `asm_model()`, the asm's 32-bit register sequence. Neither calls the C.
 * Synthetic data: the point in the scratchpad at 0xC0 (where the game's caller puts it; the position is an ordinary pointer argument), the grid bytes
 * and the table address in `g_scratch`, the tile table in `ps1ram`, built from a hash so that equal and unequal, zero, positive and negative tiles all occur
 * next to each other, and with data on both sides of the table (a cell listed as 0x8000 or more reads an index of -0x8000..-1). A case whose cell would reach
 * the end of the data (0x40000 or more) is not run (counted); every other scratchpad byte is a sentinel and must be unchanged. */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"
#include "runtime.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

s32 Map_cells_around_point(SVECTOR *pos, s32 list_empty);

#define SP_LO 0x30u /* the scratchpad bytes the case may touch: 0x30..0x13F */
#define SP_LEN 0x110u
#define SP_ORG_X 0x40u
#define SP_ORG_Z 0x41u
#define SP_W 0x44u
#define SP_H 0x46u
#define SP_TAB 0x48u
#define SP_POS 0xC0u /* vx at +0, vy at +2, vz at +4, pad at +6 */
#define SP_LIST 0x118u

#define TAB_OFF 0x00100000u    /* the table's PS1 offset: index 0 */
#define TAB_BEFORE 0x8000u     /* entries before index 0 that are filled (a cell listed as 0x8000..0xFFFF reads -0x8000..-1) */
#define TAB_AFTER 0x40000u     /* entries from index 0 on */
#define TAB_ENTRIES (TAB_BEFORE + TAB_AFTER)

static s16 tab[TAB_ENTRIES]; /* tab[i + TAB_BEFORE] is the entry of index i */
static u32 tab_seed;

typedef struct {
    s16 vx, vz;
    u8 ox, oz;
    u16 w, h;
    s32 arg1;
} In;

typedef struct {
    s32 count;
    s16 list[4];
    int skipped; /* a reached cell is beyond the data */
} Res;

static u32 rng_state = 0x4B1E0u;
static u32 rng(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}

static u32 hash(u32 i, u32 seed) {
    u32 h = i * 0x9E3779B1u + seed * 0x85EBCA6Bu;

    h ^= h >> 15;
    h *= 0x2C1B3C6Du;
    h ^= h >> 12;
    h *= 0x297A2D39u;
    h ^= h >> 15;
    return h;
}

/* the tile values: zero is common, then both signs, small values that repeat, and the two halfword extremes */
static s16 tile_value(s32 index, u32 seed) {
    static const s16 V[10] = {0, 0, -1, 1, 1, 2, 3, 0x7FFF, (s16)0x8000, 5};

    return V[hash((u32)index, seed) % 10];
}

static s16 tile(s32 index) {
    return tab[(u32)(index + (s32)TAB_BEFORE)];
}

static void build_table(u32 seed) {
    s32 i;

    tab_seed = seed;
    for (i = -(s32)TAB_BEFORE; i < (s32)TAB_AFTER; i++)
        tab[(u32)(i + (s32)TAB_BEFORE)] = tile_value(i, seed);
    memcpy(ps1ram + TAB_OFF - 2u * TAB_BEFORE, tab, sizeof(tab));
}

/* the asm on 32-bit registers; `skipped` when the cell is beyond the data */
static Res asm_model(const In *in) {
    Res r;
    s16 off[8];
    s32 s4 = 0, s6; /* count, corner index */
    s32 v0;

    memset(&r, 0, sizeof(r));
    off[0] = 0x8000;
    off[1] = 0x8000;
    off[2] = (s16)(((u16)in->vx & 0x1FF) < 0x101 ? 0x7E00 : 0x8200);
    off[3] = 0x8000;
    off[4] = 0x8000;
    off[5] = (s16)(((u16)in->vz & 0x1FF) < 0x101 ? 0x7E00 : 0x8200);
    off[6] = off[2];
    off[7] = off[5];
    for (s6 = 0; s6 < 4; s6++) {
        u32 a2 = in->w;
        u32 a1 = (u32)(((s32)in->vx + (s32)(u16)off[s6 * 2]) >> 9) - in->ox;
        u32 v1, s5;
        s32 s3, s1, s2;

        if (!(a1 < a2)) {
            r.count = s4;
            return r;
        }
        v1 = (u32)(((s32)in->vz + (s32)(u16)off[s6 * 2 + 1]) >> 9) - in->oz;
        v0 = in->h;
        if (!(v1 < (u32)v0)) {
            r.count = s4;
            return r;
        }
        s5 = a1 + (u32)((int64_t)(s32)v1 * (int64_t)(s32)a2);
        if (s5 >= TAB_AFTER) {
            r.skipped = 1;
            return r;
        }
        s3 = tile((s32)s5);
        if (s3 == 0 && in->arg1 == 0)
            continue;
        s2 = 0;
        for (s1 = 0; s1 < s4; s1++) {
            if (s3 <= 0)
                continue;
            if (s3 == tile((s32)r.list[s1])) {
                s2 = 1;
                break;
            }
        }
        if (s2 == 0) {
            r.list[s4] = (s16)s5;
            s4++;
        }
    }
    r.count = s4;
    return r;
}

static int64_t floor_div512(int64_t x) {
    int64_t q = x / 512;

    return (x % 512 != 0 && x < 0) ? q - 1 : q;
}

/* by construction: corner columns from floor(x / 512) and the corner's kind (0x8000: +64, 0x7E00: +63, 0x8200: +65), exact 64-bit ranges */
static Res by_construction(const In *in) {
    Res r;
    int n = 0, k;
    int64_t gx[2], gz[2]; /* the two column / row positions: the base one and the alternate one */
    int64_t fx = floor_div512(in->vx), fz = floor_div512(in->vz);
    int lowx = (in->vx - fx * 512) < 0x101, lowz = (in->vz - fz * 512) < 0x101;

    memset(&r, 0, sizeof(r));
    gx[0] = fx + 64;
    gx[1] = fx + (lowx ? 63 : 65);
    gz[0] = fz + 64;
    gz[1] = fz + (lowz ? 63 : 65);
    for (k = 0; k < 4; k++) {
        int64_t cx = gx[k & 1] - in->ox; /* corners 1 and 3 use the alternate column, 2 and 3 the alternate row */
        int64_t cz = gz[k >> 1] - in->oz;
        int64_t cell;
        s32 t;
        int dup = 0, j;

        if (!(cx >= 0 && cx < in->w))
            break;
        if (!(cz >= 0 && cz < in->h))
            break;
        cell = cx + cz * in->w;
        if (cell >= (int64_t)TAB_AFTER) {
            r.skipped = 1;
            return r;
        }
        t = tile((s32)cell);
        if (t == 0 && in->arg1 == 0)
            continue;
        if (t > 0) {
            for (j = 0; j < n; j++)
                if (tile((s32)r.list[j]) == t)
                    dup = 1;
        }
        if (!dup)
            r.list[n++] = (s16)(u16)((uint64_t)cell & 0xFFFFu);
    }
    r.count = n;
    return r;
}

static void put16(u8 *img, u32 off, u16 v) {
    memcpy(img + off, &v, 2);
}

static int ncalls, nskipped, nlisted[5], ndup, nneg, ntrunc;

static void run_case(const In *in) {
    Res w = by_construction(in);
    Res m = asm_model(in);
    u8 want_sp[SP_LEN], got_before[SP_LEN];
    u8 pos_img[8];
    s32 got;
    int ok, i;
    u32 k;

    FT_CHECK(w.skipped == m.skipped);
    if (m.skipped) {
        nskipped++;
        return;
    }
    FT_CHECK(w.count == m.count && memcmp(w.list, m.list, sizeof(w.list)) == 0);

    for (k = 0; k < SP_LEN; k++)
        g_scratch[SP_LO + k] = (u8)(0xB0 | ((k * 7) & 0xF));
    g_scratch[SP_ORG_X] = in->ox;
    g_scratch[SP_ORG_Z] = in->oz;
    put16(g_scratch, SP_W, in->w);
    put16(g_scratch, SP_H, in->h);
    {
        u32 a = PS1_KSEG0_BASE + TAB_OFF;

        memcpy(g_scratch + SP_TAB, &a, 4);
    }
    put16(g_scratch, SP_POS, (u16)in->vx);
    put16(g_scratch, SP_POS + 4, (u16)in->vz);
    memcpy(want_sp, g_scratch + SP_LO, SP_LEN);
    memcpy(got_before, g_scratch + SP_LO, SP_LEN);
    memcpy(pos_img, g_scratch + SP_POS, 8);
    for (i = 0; i < w.count; i++)
        put16(want_sp, SP_LIST - SP_LO + 2u * (u32)i, (u16)w.list[i]);

    got = Map_cells_around_point((SVECTOR *)(g_scratch + SP_POS), in->arg1);
    ncalls++;
    nlisted[w.count]++;

    ok = got == w.count && memcmp(g_scratch + SP_LO, want_sp, SP_LEN) == 0;
    if (!ok)
        fprintf(stderr, "Map_cells_around_point: point (%d, %d) origin (%u, %u) size %ux%u arg1 0x%X table seed %u: got %d want %d (scratch %s)\n", in->vx, in->vz,
                in->ox, in->oz, in->w, in->h, (unsigned)in->arg1, tab_seed, got, w.count,
                memcmp(g_scratch + SP_LO, want_sp, SP_LEN) == 0 ? "same" : "differ");
    FT_CHECK(ok);
    FT_CHECK(memcmp(g_scratch + SP_POS, pos_img, 8) == 0); /* the position is only read */
    (void)got_before;
    for (i = 0; i < w.count; i++) {
        if (w.list[i] < 0)
            ntrunc++;
    }
}

/* the grid whose first cell of the base corner is (cx, cz) for a point: origin = base column - cx (bytes), so the base corner lands on cell (cx, cz) */
static In grid(s32 vx, s32 vz, s32 cx, s32 cz, u16 w, u16 h, s32 arg1) {
    In in;
    s32 bx = (s32)floor_div512(vx) + 64, bz = (s32)floor_div512(vz) + 64;

    in.vx = (s16)vx;
    in.vz = (s16)vz;
    in.ox = (u8)(bx - cx);
    in.oz = (u8)(bz - cz);
    in.w = w;
    in.h = h;
    in.arg1 = arg1;
    return in;
}

static void set_tile(s32 index, s16 v) {
    tab[(u32)(index + (s32)TAB_BEFORE)] = v;
    memcpy(ps1ram + TAB_OFF + 2 * (s32)index, &v, 2);
}

static void set_tiles(s32 i0, s16 v0, s32 i1, s16 v1, s32 i2, s16 v2, s32 i3, s16 v3) {
    set_tile(i0, v0);
    set_tile(i1, v1);
    set_tile(i2, v2);
    set_tile(i3, v3);
}

static void pin(In in, int want_count, int c0, int c1, int c2, int c3) {
    Res w = by_construction(&in);
    Res m = asm_model(&in);
    int want[4];
    int i;

    want[0] = c0;
    want[1] = c1;
    want[2] = c2;
    want[3] = c3;
    FT_CHECK(w.count == want_count);
    FT_CHECK(m.count == want_count);
    for (i = 0; i < want_count; i++) {
        FT_CHECK(w.list[i] == (s16)want[i]);
        FT_CHECK(m.list[i] == (s16)want[i]);
    }
    run_case(&in);
}

void functest_Map_cells_around_point(void) {
    static const s32 PX[] = {0, 1, -1, 0x100, 0x101, 0xFF, 0x1FF, 0x200, -0x100, -0x101, -0xFF, -0x1FF, -0x200, -0x201, 0x7FFF, -0x8000, 0x7E00, 0x7DFF,
                             -0x7E00, 0x4321, -0x1234, 0x300, 0x2FF, 0x301};
    static const u16 SIZES[] = {0, 1, 2, 3, 4, 0x20, 0x100, 0x3000, 0x7FFF, 0x8000, 0x9000, 0xFFFF};
    static const s32 ARG1[] = {0, 1, -1, (s32)(1u << 31), 0x100, 0x7FFFFFFF};
    u32 pass, a, b, c, d, e, i;
    In in;

    ncalls = nskipped = ndup = nneg = ntrunc = 0;
    memset(nlisted, 0, sizeof(nlisted));
    memset(g_scratch + SP_LO, 0, SP_LEN);
    build_table(1);

    /* hand-derived pins on a table the test sets cell by cell. Point (0x300, 0x300): 0x300 = 1 * 512 + 256, the low 9 bits 0x100 are below 0x101, so
     * the alternate offset is 0x7E00 (column 1 + 63 = 64) and the base one 0x8000 (1 + 64 = 65). With origin bytes 60 and 58 the base corner is column 5, row 7
     * and the alternate one column 4, row 6; the corners in order (5,7) (4,7) (5,6) (4,6) in a 20-wide grid are the cells 145, 144, 125, 124 */
    {
        In p = grid(0x300, 0x300, 5, 7, 20, 20, 0);

        FT_CHECK(p.ox == 60 && p.oz == 58);
        set_tiles(145, 3, 144, 3, 125, 0, 124, -2);
        pin(p, 2, 145, 124, 0, 0); /* 145 listed, 144 repeats 145's positive tile, 125 has tile 0 and arg1 is 0, 124's negative tile is listed unchecked */
        p.arg1 = 1;
        pin(p, 3, 145, 125, 124, 0); /* arg1 set: the zero-tile cell 125 is listed too */
        p.arg1 = (s32)(1u << 31);
        pin(p, 3, 145, 125, 124, 0); /* any nonzero word */
        set_tiles(145, -2, 144, -2, 125, -2, 124, -2);
        p.arg1 = 0;
        pin(p, 4, 145, 144, 125, 124); /* equal NEGATIVE tiles are never duplicates */
        set_tiles(145, 4, 144, 5, 125, 4, 124, 5);
        pin(p, 2, 145, 144, 0, 0); /* 125 repeats 145's tile (not the previous entry's), 124 repeats 144's */
        set_tiles(145, 1, 144, 2, 125, 3, 124, 0x7FFF);
        pin(p, 4, 145, 144, 125, 124); /* four different positive tiles */
        set_tiles(145, 0x7FFF, 144, (s16)0x8000, 125, (s16)0x8000, 124, 0x7FFF);
        pin(p, 3, 145, 144, 125, 0); /* the tile is a signed halfword: 0x8000 is negative (listed twice), 0x7FFF at 124 repeats 145 */
    }
    /* the alternate offset at 0x101: vx 0x301 = 512 + 257, low bits 0x101, so the offset is 0x8200 (1 + 65 = 66) and the corners are (5,7) (6,7) (5,6) (6,6):
     * the cells 145, 146, 125, 126; vz 0x300 as before */
    {
        In p = grid(0x301, 0x300, 5, 7, 20, 20, 0);

        FT_CHECK(p.ox == 60 && p.oz == 58);
        set_tiles(145, 1, 146, 2, 125, 3, 126, 4);
        pin(p, 4, 145, 146, 125, 126);
        p = grid(0x301, 0x301, 5, 7, 20, 20, 0); /* vz 0x301 the same way: the rows are 7 and 8, the cells 145, 146, 165, 166 */
        set_tiles(145, 1, 146, 2, 165, 3, 166, 4);
        pin(p, 4, 145, 146, 165, 166);
    }
    /* a negative point: vx -1 is floor -1 with low bits 0x1FF (0x8200): columns 63 and 64 */
    {
        In p = grid(-1, -1, 0, 0, 20, 20, 0); /* origin 63: the base corner is column 0, the alternate one column 1 */

        FT_CHECK(p.ox == 63 && p.oz == 63);
        set_tiles(0, 1, 1, 2, 20, 3, 21, 4);
        pin(p, 4, 0, 1, 20, 21);
    }
    /* the ends: a corner whose column is negative, or not below the width, ends the scan after the corners already done */
    {
        In p = grid(0x300, 0x300, 0, 3, 8, 8, 1); /* the alternate column is -1: corner 1 ends it, corner 0 (cell 24) is listed */

        set_tiles(24, 5, 23, 6, 16, 7, 15, 8);
        pin(p, 1, 24, 0, 0, 0);
        p = grid(0x300, 0x300, 3, 0, 8, 8, 1); /* the alternate row is -1: corners 0 and 1 (cells 3 and 2) are listed, corner 2 ends it */
        set_tiles(3, 5, 2, 6, 50, 7, 51, 8);
        pin(p, 2, 3, 2, 0, 0);
        p = grid(0x300, 0x300, 8, 3, 8, 8, 1); /* the base column is the width: nothing */
        pin(p, 0, 0, 0, 0, 0);
        p = grid(0x300, 0x300, 7, 3, 8, 8, 1); /* the base column is the last: listed (cell 31), the alternate one is 6 (cell 30) */
        set_tiles(31, 5, 30, 6, 23, 7, 22, 8);
        pin(p, 4, 31, 30, 23, 22);
    }
    /* cells of 0x8000 and more: the stored halfword is negative, and the duplicate scan reads it back as a negative index. Width 0x9000, base row 1, base column 2:
     * the corners are the cells 0x9002, 0x9001 (row 1) and 2, 1 (row 0, which have tile 0 and arg1 is 0) */
    {
        In p = grid(0x300, 0x300, 2, 1, 0x9000, 7, 0);

        set_tiles(0x9002, 7, 0x9001, 7, 2, 0, 1, 0);
        set_tile(-28670, 9); /* (s16)0x9002 = -28670: a different tile from 7, so 0x9001 is not a duplicate */
        pin(p, 2, 0x9002, 0x9001, 0, 0);
        set_tile(-28670, 7); /* the entry read back as the negative index has tile 7: now it IS a duplicate (a read of index 0x9002 as
                                                 * unsigned would give 7 as well: the case above tells them apart) */
        pin(p, 1, 0x9002, 0, 0, 0);
        set_tiles(0x9002, 7, 0x9001, 8, 2, 0, 1, 0);
        set_tile(-28670, 8);
        pin(p, 1, 0x9002, 0, 0, 0); /* 0x9001's tile 8 equals the tile at the negative index of the entry 0x9002: a duplicate only by the signed read */
    }
    /* a cell of 0x10000 and more: stored as its low 16 bits (0x10001 -> 1, 0x10000 -> 0) and read back as that index. Width 0xFFFF, base row 1, base column 2:
     * the corners are the cells 0x10001, 0x10000 (row 1) and 2, 1 (row 0) */
    {
        In p = grid(0x300, 0x300, 2, 1, 0xFFFF, 7, 0);

        set_tiles(0x10001, 6, 0x10000, 6, 1, 0, 2, 0);
        pin(p, 2, 0x10001, 0x10000, 0, 0); /* the entry reads back as index 1, whose tile 0 differs from 6 */
        set_tile(1, 6);
        pin(p, 1, 0x10001, 0, 0, 0); /* now index 1 has tile 6: cell 0x10000 repeats it, and so does the row-0 cell 1 (tile 6) */
    }
    build_table(1);

    /* every point edge against the corners: for each of the positions the four corner cells in a big grid, listed with arg1 = 1 (zero tiles count too),
     * so the count is 4 minus the duplicates the table makes */
    for (a = 0; a < sizeof(PX) / sizeof(PX[0]); a++)
        for (b = 0; b < sizeof(PX) / sizeof(PX[0]); b += 3) {
            for (c = 0; c < 4; c++) {
                static const s32 CX[] = {0, 1, 3, 40};

                in = grid(PX[a], PX[b], CX[c], CX[(c + 1) & 3], 200, 200, 1);
                run_case(&in);
                in = grid(PX[a], PX[b], CX[c], CX[(c + 1) & 3], 200, 200, 0);
                run_case(&in);
            }
        }

    /* the grid bounds: width and height at their edges, the origin bytes at their edges (0, 255, 0x80), around the base corner */
    for (a = 0; a < sizeof(SIZES) / sizeof(SIZES[0]); a++)
        for (b = 0; b < sizeof(SIZES) / sizeof(SIZES[0]); b++)
            for (c = 0; c < 6; c++) {
                static const s32 COL[] = {-2, -1, 0, 1, 2, 3};

                in = grid(0x2A5, -0x155, COL[c], COL[(c + 2) % 6], SIZES[a], SIZES[b], 1);
                run_case(&in);
                in = grid(0x2A5, -0x155, COL[c] + (s32)SIZES[a] - 1, COL[(c + 2) % 6] + (s32)SIZES[b] - 1, SIZES[a], SIZES[b], (s32)(1u << 31));
                run_case(&in);
            }
    for (a = 0; a < 6; a++)
        for (b = 0; b < 6; b++) {
            static const u8 ORG[] = {0, 1, 0x7F, 0x80, 0xFE, 0xFF};

            in.vx = (s16)PX[a * 3];
            in.vz = (s16)PX[b * 3];
            in.ox = ORG[a];
            in.oz = ORG[b];
            in.w = 0xFFFF;
            in.h = 3;
            in.arg1 = 1;
            run_case(&in);
            in.w = 3;
            in.h = 0xFFFF;
            run_case(&in);
            in.w = 200;
            in.h = 200;
            run_case(&in);
        }

    /* cells beyond 0x7FFF: the stored halfword is negative and the duplicate scan reads it back as a negative index; a wide grid puts the rows' cells
     * at 0x8000 and more (and 0x10000 and more: the low 16 bits) */
    for (pass = 0; pass < 3; pass++) {
        build_table(pass + 2);
        for (a = 0; a < 10; a++)
            for (b = 0; b < 5; b++) {
                static const u16 WIDE[] = {0x3000, 0x7FFF, 0x8000, 0x9000, 0xFFFF};

                in = grid(PX[a * 2], PX[(a * 3 + b) % 24], 0, (s32)b, WIDE[b], 7, (s32)(b & 1));
                run_case(&in);
                in = grid(PX[a * 2], PX[(a * 3 + b) % 24], (s32)a, (s32)(b + 1), WIDE[b], 7, 1);
                run_case(&in);
            }
    }

    /* seeded random cases over three tables */
    for (pass = 0; pass < 3; pass++) {
        build_table(10 + pass);
        for (i = 0; i < 12000; i++) {
            u32 r = rng();
            s32 vx = (s32)(r % 3 == 0 ? PX[(r >> 8) % 24] : (s16)rng());
            s32 vz = (s32)(rng() % 3 == 0 ? PX[(rng() >> 8) % 24] : (s16)rng());
            u32 w = rng() % 4 == 0 ? SIZES[rng() % 12] : (rng() % 40);
            u32 h = rng() % 4 == 0 ? SIZES[rng() % 12] : (rng() % 40);
            s32 cx = (s32)(rng() % 8) - 2, cz = (s32)(rng() % 8) - 2;

            d = rng();
            e = rng();
            in = grid(vx, vz, cx, cz, (u16)w, (u16)h, ARG1[d % 6]);
            if (e % 7 == 0)
                in.ox = (u8)rng();
            if (e % 11 == 0)
                in.oz = (u8)rng();
            run_case(&in);
        }
    }

    /* the tile table must be unchanged after all of it */
    FT_CHECK(memcmp(ps1ram + TAB_OFF - 2u * TAB_BEFORE, tab, sizeof(tab)) == 0);
    FT_CHECK(ncalls > 5000);
    FT_CHECK(nskipped < ncalls / 20);
    for (i = 0; i < 5; i++)
        FT_CHECK(nlisted[i] > 100);
    FT_CHECK(ntrunc > 100);
    (void)ndup;
    (void)nneg;
}
