/* The target and Model_split_quad have identical normalized instructions. This suite
 * retains the independent assembly model and calls the target production body. */
/* DATA-OK: test fixtures, not game data. The hex literals are hand-derived scratchpad offsets, tag words, index lists and texture bytes of the rows. */
/* Equivalence test of `Model_split_quad_copy` (MATCHING since m7-fableswarm1) (src/main/game_800203A8.c): the 3 x 3 split of a big textured quad, with every input in the scratchpad (no argument).
 * Its caller path is unidentified; Model_split_quad is the assembly-identical sibling used by Model_draw_entry_mode0, Model_draw_entry_mode1 and Model_draw_entry_mode2. Here the target asm is
 * transcribed as `model()` and run against the target production body on the same state (rendtest.h's runner: the window and the whole scratchpad, all 64 GTE
 * registers, and everything outside them unchanged), plus the return value.
 *
 * The asm (Model_split_quad_copy.s), as `model()`: the word at 0x150 = the word at 0x154 & 0xF7FFFFFF. The corners A, B, C, D are the SVECTORs at 0x198, 0x1A0, 0x1A8, 0x1B0
 * (each component read `lh`, the sums in 32 bits, `sra 1`). Stack 0..0x16: AB, AC, DB (the halves stored, the pad halves never written); LWC2 0..5, RTPT; then the
 * centre (AC + DB) / 2 at 0 and DC at 8 (DB stays at 0x10), SXY0..2 of the first RTPT to 0x170, 0x174, 0x17C, LWC2 0..5, RTPT. The texture bytes (u, v) at 0x188 (A),
 * 0x18A (B), 0x18C (C), 0x18E (D): the midpoints AB to 0x190, AC to 0x192, DB to 0x196, DC to 0x198 (over A's x), the centre (AB + DC) / 2 to 0x194, each byte `(a + b) >> 1`.
 * SXY0 and SXY1 of the second RTPT to 0x178 and 0x180. clut = the words 0x158 | 0x148. Four quads (index bytes at 0x120, 4 each): the write pointer at 0x70 moves by 0x28,
 * the tag = (new pointer & 0xFFFFFF) | 0x09000000, +8 / +0x10 / +0x18 / +0x20 the screen words (the table at 0x160, by index), +4 the word 0x154, +0xC the texture half
 * (the table at 0x188, by index, `lhu`) | clut, +0x14 the next | the word 0x15C, +0x1C and +0x24 the last two halves. Four triangles (index bytes at 0x130, 3 each): SXY0,
 * SXY2, SXY1 by MTC2 (that order), NCLIP, MAC0 > 0: the pointer moves by 0x20, the tag 0x07000000 | the new pointer, +8 / +0x10 / +0x18 the screen words, +4 the word
 * 0x150, +0xC / +0x14 / +0x1C the texture halves (| clut, | 0x15C, plain). Last: the last primitive's address bits take the slot's (the slot is the word at 0x13C; the
 * last primitive is the last triangle drawn, else the last quad), then the slot's take the first quad's (the last quad - 0x78). Returns the last quad.
 *
 * Expectations. (1) Literal rows: the texture bytes, every tag, colour and texture word of the quads and triangles and the two link words are built by `want_row()` from
 * the row's own numbers (screen words: whatever the GTE gives, read from the model's result); the model and the C must equal them. (2) Random scenes, model against C:
 * memory, GTE registers and the return value, with the game's index lists and with random ones, dirty and clean tables, rotated cameras. Controls: one deleted store per
 * field of the model (each must change a literal row). The pad halves of the stack vectors: unwritten in the asm and in the C. The model poisons them and VZ loads read
 * only the low halfword. NOT covered: a write pointer or slot outside the window (the model drops such a scene), an index past 8 in the lists. */
#include "rendtest.h"

u32 Model_split_quad_copy(void);

#define SPAD_LEN 0x400u
#define PRIM_SPAN 0x120u /* four quads and four triangles */

static const RtReg regs[] = {
    {"window", LT_WIN, LT_WIN_LEN},
    {"scratchpad", RT_SP, SPAD_LEN},
};

static const u8 game_quads[16] = {0, 4, 5, 6, 4, 1, 6, 7, 5, 6, 2, 8, 6, 7, 8, 3};
static const u8 game_tris[12] = {0, 4, 5, 4, 1, 7, 5, 8, 2, 6, 8, 3};

enum { M_OLD = RT_MUT_OLD, M_150, M_UVAB, M_UVC, M_UVDC, M_XY1, M_XY2, M_QTAG, M_QXY, M_QCOL, M_QUV0, M_QUV1, M_QUV2, M_TTAG, M_TXY, M_TCOL, M_TUV, M_LAST, M_SLOT, M_NMUT };
static const char *const mut_names[] = {"",          "old link form", "0x150",        "uv AB",     "uv centre", "uv DC",       "first RTPT xy", "second RTPT xy",
                                        "quad tag",  "quad xy",       "quad colour", "quad uv 0", "quad uv 1", "quad uv 2/3", "tri tag",       "tri xy",
                                        "tri colour", "tri uv",       "last link",    "slot link"};
#define MUT(k) (rt_mut != (k))

static u32 g_ret_m, g_ret_c, g_wp0, g_rows_drawn, g_rows_dropped;

/* ---- the asm, transcribed ---- */
static u8 stk[0x28];
static void sth(u32 o, s32 v) {
    mt_wr16(stk, o, (u32)v);
}
static void sb8(u32 off, s32 v) {
    g_scratch[off] = (u8)v;
}
static u32 xyw(u32 i) {
    return sr32(0x160 + 4 * i);
}
static u32 uvh(u32 i) {
    return sr16(0x188 + 2 * i);
}

static void model(void) {
    s32 ax = (s16)sr16(0x198), ay = (s16)sr16(0x19A), az = (s16)sr16(0x19C);
    s32 bx = (s16)sr16(0x1A0), by = (s16)sr16(0x1A2), bz = (s16)sr16(0x1A4);
    s32 cx = (s16)sr16(0x1A8), cy = (s16)sr16(0x1AA), cz = (s16)sr16(0x1AC);
    s32 dx = (s16)sr16(0x1B0), dy = (s16)sr16(0x1B2), dz = (s16)sr16(0x1B4);
    s32 mx, my, mz, nx, ny, nz, u0, v0, u1, v1, u2, v2, u3, v3, mac0;
    u32 clut, wp, a, last, lastq = 0, slot, k, ix;

    memset(stk, 0xA5, sizeof(stk)); /* poison the model's unwritten stack halfwords */
    if (MUT(M_150))
        sw32(0x150, sr32(0x154) & 0xF7FFFFFFu);
    sth(0x0, (ax + bx) >> 1);
    sth(0x2, (ay + by) >> 1);
    sth(0x4, (az + bz) >> 1);
    mx = (ax + cx) >> 1;
    my = (ay + cy) >> 1;
    mz = (az + cz) >> 1;
    nx = (dx + bx) >> 1;
    ny = (dy + by) >> 1;
    nz = (dz + bz) >> 1;
    sth(0x8, mx);
    sth(0xA, my);
    sth(0xC, mz);
    sth(0x10, nx);
    sth(0x12, ny);
    sth(0x14, nz);
    for (k = 0; k < 6; k++)
        pc_gte_lwc2(k, stk + 4 * k);
    pc_gte_cmd(RT_RTPT);
    sth(0x0, (mx + nx) >> 1);
    sth(0x2, (my + ny) >> 1);
    sth(0x4, (mz + nz) >> 1);
    sth(0x8, (dx + cx) >> 1);
    sth(0xA, (dy + cy) >> 1);
    sth(0xC, (dz + cz) >> 1);
    if (MUT(M_XY1)) {
        s_swc2(12, 0x170);
        s_swc2(13, 0x174);
        s_swc2(14, 0x17C);
    }
    for (k = 0; k < 6; k++)
        pc_gte_lwc2(k, stk + 4 * k);
    pc_gte_cmd(RT_RTPT);
    u0 = g_scratch[0x188];
    v0 = g_scratch[0x189];
    u1 = g_scratch[0x18A];
    v1 = g_scratch[0x18B];
    u2 = g_scratch[0x18C];
    v2 = g_scratch[0x18D];
    u3 = g_scratch[0x18E];
    v3 = g_scratch[0x18F];
    if (MUT(M_UVAB)) {
        sb8(0x191, (v0 + v1) >> 1);
        sb8(0x190, (u0 + u1) >> 1);
        sb8(0x192, (u0 + u2) >> 1);
        sb8(0x196, (u1 + u3) >> 1);
        sb8(0x193, (v0 + v2) >> 1);
        sb8(0x197, (v1 + v3) >> 1);
    }
    if (MUT(M_UVDC)) {
        sb8(0x198, (u2 + u3) >> 1);
        sb8(0x199, (v2 + v3) >> 1);
    }
    if (MUT(M_UVC)) {
        sb8(0x194, (((u0 + u1) >> 1) + ((u2 + u3) >> 1)) >> 1);
        sb8(0x195, (((v0 + v2) >> 1) + ((v1 + v3) >> 1)) >> 1);
    }
    if (MUT(M_XY2)) {
        s_swc2(12, 0x178);
        s_swc2(13, 0x180);
    }
    clut = sr32(0x158) | sr32(0x148);
    for (ix = 0x120; ix < 0x130; ix += 4) {
        u32 i0 = g_scratch[ix], i1 = g_scratch[ix + 1], i2 = g_scratch[ix + 2], i3 = g_scratch[ix + 3];

        wp = sr32(0x70);
        if (!rt_prim_ok(wp, 0x28)) {
            rt_oob = 1;
            return;
        }
        a = wp;
        sw32(0x70, wp + 0x28);
        if (MUT(M_QTAG))
            mw32(a, ((wp + 0x28) & PSX_TAG_ADDR_MASK) | 0x09000000u);
        if (MUT(M_QXY)) {
            mw32(a + 0x8, xyw(i0));
            mw32(a + 0x10, xyw(i1));
            mw32(a + 0x18, xyw(i2));
            mw32(a + 0x20, xyw(i3));
        }
        if (MUT(M_QCOL))
            mw32(a + 0x4, sr32(0x154));
        if (MUT(M_QUV0))
            mw32(a + 0xC, uvh(i0) | clut);
        if (MUT(M_QUV1))
            mw32(a + 0x14, uvh(i1) | sr32(0x15C));
        if (MUT(M_QUV2)) {
            mw32(a + 0x1C, uvh(i2));
            mw32(a + 0x24, uvh(i3));
        }
        lastq = a;
    }
    last = lastq;
    for (ix = 0x130; ix < 0x13C; ix += 3) {
        u32 i0 = g_scratch[ix], i1 = g_scratch[ix + 1], i2 = g_scratch[ix + 2];

        pc_gte_mtc2(12, xyw(i0));
        pc_gte_mtc2(14, xyw(i2));
        pc_gte_mtc2(13, xyw(i1));
        pc_gte_cmd(RT_NCLIP);
        mac0 = (s32)l_swc2(24);
        if (mac0 <= 0)
            continue;
        wp = sr32(0x70);
        if (!rt_prim_ok(wp, 0x20)) {
            rt_oob = 1;
            return;
        }
        last = wp;
        sw32(0x70, wp + 0x20);
        if (MUT(M_TTAG))
            mw32(last, ((wp + 0x20) & PSX_TAG_ADDR_MASK) | 0x07000000u);
        if (MUT(M_TXY)) {
            mw32(last + 0x8, xyw(i0));
            mw32(last + 0x10, xyw(i1));
            mw32(last + 0x18, xyw(i2));
        }
        if (MUT(M_TCOL))
            mw32(last + 0x4, sr32(0x150));
        if (MUT(M_TUV)) {
            mw32(last + 0xC, uvh(i0) | clut);
            mw32(last + 0x14, uvh(i1) | sr32(0x15C));
            mw32(last + 0x1C, uvh(i2));
        }
    }
    slot = sr32(0x13C);
    if (!rt_slot_ok(slot)) {
        rt_oob = 1;
        return;
    }
    if (MUT(M_LAST))
        mw32(last, (mr32(last) & ~(u32)PSX_TAG_ADDR_MASK) | (mr32(slot) & PSX_TAG_ADDR_MASK));
    if (MUT(M_SLOT))
        mw32(slot, (mr32(slot) & ~(u32)PSX_TAG_ADDR_MASK) | ((lastq - 0x78) & PSX_TAG_ADDR_MASK));
    g_ret_m = lastq;
}

static void cfn(void) {
    g_ret_c = Model_split_quad_copy();
}
static const RtTest test = {model, cfn, M_NMUT - 1};

/* ---- the scene ---- */
typedef struct {
    const char *name;
    int dirty;
    s16 v[4][3];   /* A, B, C, D */
    u8 uv[4][2];   /* (u, v) of A, B, C, D */
    u32 w148, w154, w158, w15C;
    u32 wp_off;    /* the write pointer, from LT_PRIM */
    u32 slot;      /* the slot index */
    u32 trz;
} Row;

static void put_common(int dirty, u32 wp_off, u32 slot) {
    lt_scene(dirty);
    lt_wr(g_scratch, 0x70, PS1_KSEG0_BASE + LT_PRIM + wp_off);
    lt_wr(g_scratch, 0x13C, PS1_KSEG0_BASE + LT_WIN + 4 * slot);
}

static void put_row(const Row *r) {
    u32 k;

    put_common(r->dirty, r->wp_off, r->slot);
    for (k = 0; k < 0x400; k++) /* the scratchpad the split does not read or write keeps a pattern: a stray store shows */
        if (k != 0x3C && k != 0x70 && k != 0x71 && k != 0x72 && k != 0x73 && (k < 0x13C || k >= 0x140))
            g_scratch[k] = (u8)(0x5B + k * 7);
    lt_wr(g_scratch, 0x3C, PS1_KSEG0_BASE + LT_WIN);
    memcpy(g_scratch + 0x120, game_quads, 16);
    memcpy(g_scratch + 0x130, game_tris, 12);
    for (k = 0; k < 4; k++) {
        mt_wr16(g_scratch, 0x198 + 8 * k, (u16)r->v[k][0]);
        mt_wr16(g_scratch, 0x19A + 8 * k, (u16)r->v[k][1]);
        mt_wr16(g_scratch, 0x19C + 8 * k, (u16)r->v[k][2]);
        g_scratch[0x188 + 2 * k] = r->uv[k][0];
        g_scratch[0x189 + 2 * k] = r->uv[k][1];
    }
    lt_wr(g_scratch, 0x148, r->w148);
    lt_wr(g_scratch, 0x154, r->w154);
    lt_wr(g_scratch, 0x158, r->w158);
    lt_wr(g_scratch, 0x15C, r->w15C);
    mt_gte_start();
    lt_gte(r->trz, 0x100, 0, 0);
    for (k = 0; k < 4; k++) { /* the corners' screen words, as the caller leaves them: each corner by RTPS */
        pc_gte_mtc2(0, ((u32)(u16)r->v[k][1] << 16) | (u16)r->v[k][0]);
        pc_gte_mtc2(1, (u32)(u16)r->v[k][2]);
        pc_gte_cmd(RT_RTPS);
        lt_wr(g_scratch, 0x160 + 4 * k, pc_gte_mfc2(14));
    }
}

/* The literal image of a row: the snapshot, then every non-GTE word of the split from the row's numbers. The screen words (the table 0x160.. and every primitive's
 * corners) are the GTE's; they are taken from the model's result `vm` (the same addresses), as are the GTE registers. The triangles drawn are given by the row. */
static void want_row(const Row *r, const RtImg *before, const RtImg *vm, RtImg *w, const int drawn[4]) {
    static const u8 qi[4][4] = {{0, 4, 5, 6}, {4, 1, 6, 7}, {5, 6, 2, 8}, {6, 7, 8, 3}};
    static const u8 ti[4][3] = {{0, 4, 5}, {4, 1, 7}, {5, 8, 2}, {6, 8, 3}};
    u32 uvw[9], k, j, p, last, first, slot = LT_WIN + 4 * r->slot, clut = r->w158 | r->w148, o;
    u32 xy[9];
    int u[9], v[9];
    RtImg *src = (RtImg *)vm;

    *w = *before;
    memcpy(w->gte, vm->gte, sizeof(w->gte));
    for (k = 0; k < 4; k++) {
        u[k] = r->uv[k][0];
        v[k] = r->uv[k][1];
    }
    /* the midpoints by table entry: 4 AB, 5 AC, 6 the centre, 7 DB, 8 DC */
    u[4] = (u[0] + u[1]) >> 1, v[4] = (v[0] + v[1]) >> 1;
    u[5] = (u[0] + u[2]) >> 1, v[5] = (v[0] + v[2]) >> 1;
    u[7] = (u[1] + u[3]) >> 1, v[7] = (v[1] + v[3]) >> 1;
    u[8] = (u[2] + u[3]) >> 1, v[8] = (v[2] + v[3]) >> 1;
    u[6] = (u[4] + u[8]) >> 1, v[6] = (v[5] + v[7]) >> 1;
    for (k = 0; k < 9; k++) {
        uvw[k] = (u32)u[k] | (u32)v[k] << 8;
        if (k >= 4)
            rt_w16(w, RT_SP | (0x188 + 2 * k), uvw[k]);
    }
    for (k = 0; k < 9; k++) {
        xy[k] = rt_r32(src, RT_SP | (0x160 + 4 * k));
        if (k >= 4)
            rt_w32(w, RT_SP | (0x160 + 4 * k), xy[k]);
    }
    rt_w32(w, RT_SP | 0x150, r->w154 & 0xF7FFFFFFu);
    p = LT_PRIM + r->wp_off;
    for (k = 0; k < 4; k++, p += 0x28) {
        rt_w32(w, p, 0x09000000u | ((p + 0x28) & PSX_TAG_ADDR_MASK));
        rt_w32(w, p + 4, r->w154);
        for (j = 0; j < 4; j++)
            rt_w32(w, p + 8 + 8 * j, xy[qi[k][j]]);
        rt_w32(w, p + 0xC, uvw[qi[k][0]] | clut);
        rt_w32(w, p + 0x14, uvw[qi[k][1]] | r->w15C);
        rt_w32(w, p + 0x1C, uvw[qi[k][2]]);
        rt_w32(w, p + 0x24, uvw[qi[k][3]]);
    }
    first = LT_PRIM + r->wp_off;
    last = p - 0x28;
    for (k = 0; k < 4; k++) {
        if (!drawn[k])
            continue;
        rt_w32(w, p, 0x07000000u | ((p + 0x20) & PSX_TAG_ADDR_MASK));
        rt_w32(w, p + 4, r->w154 & 0xF7FFFFFFu);
        for (j = 0; j < 3; j++)
            rt_w32(w, p + 8 + 8 * j, xy[ti[k][j]]);
        rt_w32(w, p + 0xC, uvw[ti[k][0]] | clut);
        rt_w32(w, p + 0x14, uvw[ti[k][1]] | r->w15C);
        rt_w32(w, p + 0x1C, uvw[ti[k][2]]);
        last = p;
        p += 0x20;
    }
    rt_w32(w, RT_SP | 0x70, PS1_KSEG0_BASE + p);
    o = rt_r32(w, slot);
    rt_w32(w, last, (rt_r32(w, last) & ~(u32)PSX_TAG_ADDR_MASK) | (o & PSX_TAG_ADDR_MASK));
    rt_w32(w, slot, (o & ~(u32)PSX_TAG_ADDR_MASK) | (first & PSX_TAG_ADDR_MASK));
}

/* A flat square facing the camera (A top-left, B top-right, C bottom-left, D bottom-right on screen) at depth trz: three of the split's triangles
 * (0-4-5, 4-1-7, 5-8-2) wind one way, 6-8-3 the other; the mirrored row reverses all four. */
static const Row rows[] = {
    {"square, clean", 0, {{-0x40, -0x40, 0}, {0x40, -0x40, 0}, {-0x40, 0x40, 0}, {0x40, 0x40, 0}}, {{0x00, 0x00}, {0x3F, 0x01}, {0x02, 0x3F}, {0x41, 0x43}}, 0x00110000u,
     0x2C808080u, 0x7FC00000u, 0x001F0000u, 0x40, 0x10, 0x400},
    {"square, dirty", 1, {{-0x40, -0x40, 0}, {0x40, -0x40, 0}, {-0x40, 0x40, 0}, {0x40, 0x40, 0}}, {{0x10, 0x20}, {0xF0, 0x21}, {0x11, 0xE0}, {0xFF, 0xFF}}, 0x00330000u,
     0x2E405060u, 0x12340000u, 0x00080000u, 0x0, 0x1FF, 0x300},
    {"mirrored, dirty", 1, {{0x40, -0x40, 0}, {-0x40, -0x40, 0}, {0x40, 0x40, 0}, {-0x40, 0x40, 0}}, {{0x81, 0x7F}, {0x03, 0x05}, {0xFE, 0x01}, {0x07, 0x09}}, 0x00000000u,
     0x2CFFFFFFu, 0x00000000u, 0xFFFF0000u, 0x100, 0x0, 0x500},
    {"skewed, clean", 0, {{-0x60, -0x30, 0x10}, {0x50, -0x48, -0x20}, {-0x38, 0x58, 0x30}, {0x70, 0x42, 0}}, {{0x01, 0x02}, {0x81, 0x03}, {0x05, 0x83}, {0xC7, 0xC9}}, 0x00070000u,
     0x2D000000u, 0x7FFF0000u, 0x00FF0000u, 0x200, 0x80, 0x380},
};

static void row_run(const Row *r) {
    static RtImg before, vm, want;
    int drawn[4], k, nd = 0;
    u32 slot = LT_WIN + 4 * r->slot;

    put_row(r);
    rt_grab(&before);
    rt_mut = 0;
    model();
    FT_CHECK(!rt_oob);
    rt_grab(&vm);
    /* the triangles to draw, from the screen words the GTE gave (NCLIP's sign, computed here) */
    for (k = 0; k < 4; k++) {
        u32 x0, x1, x2;
        s32 a;
        static const u8 ti[4][3] = {{0, 4, 5}, {4, 1, 7}, {5, 8, 2}, {6, 8, 3}};

        x0 = rt_r32(&vm, RT_SP | (0x160 + 4 * ti[k][0]));
        x1 = rt_r32(&vm, RT_SP | (0x160 + 4 * ti[k][1]));
        x2 = rt_r32(&vm, RT_SP | (0x160 + 4 * ti[k][2]));
        /* NCLIP by hand: sx0*sy1 + sx1*sy2 + sx2*sy0 - sx0*sy2 - sx1*sy0 - sx2*sy1 */
        a = (s16)x0 * (s16)(x1 >> 16) + (s16)x1 * (s16)(x2 >> 16) + (s16)x2 * (s16)(x0 >> 16) - (s16)x0 * (s16)(x2 >> 16) - (s16)x1 * (s16)(x0 >> 16) -
            (s16)x2 * (s16)(x1 >> 16);
        drawn[k] = a > 0;
        nd += drawn[k];
    }
    rt_put(&before);
    want_row(r, &before, &vm, &want, drawn);
    FT_CHECK(rt_fail == 0);
    FT_CHECK(rt_run(&test, r->name, &want, 0, 0) == 1); /* `dirty` 0: the old-form control does not apply (no old form) */
    FT_CHECK(g_ret_m == g_ret_c && g_ret_c == PS1_KSEG0_BASE + LT_PRIM + r->wp_off + 0x78);
    FT_CHECK(rt_r32(&want, slot) != rt_r32(&before, slot));
    if (r->v[0][1] == r->v[1][1]) /* a flat square: 0-4-5, 4-1-7 and 5-8-2 wind alike, 6-8-3 the other way (so a square draws three or one) */
        FT_CHECK(drawn[0] == drawn[1] && drawn[1] == drawn[2] && drawn[3] != drawn[0]);
    g_rows_drawn += (u32)nd;
    g_rows_dropped += 4u - (u32)nd;
}

/* ---- random scenes ---- */
typedef struct {
    u32 cases, dirty, rot, randlist, drawn, none;
} Counts;

static void sweep_scene(Counts *ct) {
    u32 k;
    int dirty = (int)(mt_rng() % 2), big = mt_rng() % 8 == 0;
    u32 wp_off = (mt_rng() % ((LT_PRIM_LEN - PRIM_SPAN) / 4)) * 4;

    put_common(dirty, wp_off, mt_rng() % LT_OTW);
    g_wp0 = PS1_KSEG0_BASE + LT_PRIM + wp_off;
    for (k = 0x100; k < 0x400; k++)
        if (k < 0x13C || k >= 0x140)
            g_scratch[k] = (u8)mt_rng();
    for (k = 0; k < 4; k++) {
        s32 lim = big ? 0x7FFF : 0x200;

        mt_wr16(g_scratch, 0x198 + 8 * k, (u32)mt_rnd(-lim, lim));
        mt_wr16(g_scratch, 0x19A + 8 * k, (u32)mt_rnd(-lim, lim));
        mt_wr16(g_scratch, 0x19C + 8 * k, (u32)mt_rnd(big ? -lim : -0x100, big ? lim : 0x100));
    }
    if (mt_rng() % 3 == 0) { /* random index lists, into the tables 0..8 (the game's come from D_80097C90; an index past 8 leaves the C's tables, UB there) */
        for (k = 0; k < 28; k++)
            g_scratch[0x120 + k] = (u8)(mt_rng() % 9);
        ct->randlist++;
    } else {
        memcpy(g_scratch + 0x120, game_quads, 16);
        memcpy(g_scratch + 0x130, game_tris, 12);
    }
    mt_gte_start();
    lt_gte((u32)mt_rnd(0x100, 0x1000), (u32)mt_rnd(0x80, 0x300), (u32)mt_rnd(-0x40, 0x100), (u32)mt_rnd(-0x40, 0x100));
    if (mt_rng() % 2) {
        for (k = 0; k < 5; k++)
            pc_gte_ctc2(k, ((u32)mt_rnd(-0x1000, 0x1000) & 0xFFFFu) | ((u32)mt_rnd(-0x1000, 0x1000) << 16));
        ct->rot++;
    }
    ct->dirty += (u32)dirty;
}

void functest_Model_split_quad_copy(void) {
    static Counts ct;
    static char what[40];
    unsigned i;

    rt_use(regs, sizeof(regs) / sizeof(regs[0]));
    rt_reset_controls();
    rt_snap_outside();
    for (i = 0; i < sizeof(rows) / sizeof(rows[0]); i++)
        row_run(&rows[i]);
    FT_CHECK(g_rows_drawn > 0 && g_rows_dropped > 0);
    for (i = 2; i < M_NMUT; i++) {
        if (rt_caught[i] == 0)
            fprintf(stderr, "the mutation \"%s\" was not caught by any row\n", mut_names[i]);
        FT_CHECK(rt_caught[i] > 0);
    }
    FT_CHECK(rt_fail == 0);
    for (i = 0; i < 3000; i++) {
        snprintf(what, sizeof(what), "random scene %u", i);
        sweep_scene(&ct);
        if (rt_run(&test, what, NULL, 0, 0)) {
            u32 ntri = (sr32(0x70) - g_wp0 - 0xA0) / 0x20; /* the C's result is in place */

            FT_CHECK(g_ret_m == g_ret_c);
            ct.cases++;
            ct.drawn += ntri != 0;
            ct.none += ntri == 0;
        }
    }
    FT_CHECK(ct.cases > 2900 && ct.dirty > 1200 && ct.rot > 1200 && ct.randlist > 800 && ct.drawn > 1000 && ct.none > 100);
}
