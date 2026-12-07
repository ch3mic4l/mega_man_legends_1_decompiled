/* DATA-OK: test fixtures, not game data. The hex literals are hand-derived layout offsets, depths, slot numbers, screen words and tag lengths of the rows. */
/* Equivalence test of `Model_draw_billboard`, FAKEMATCH(ps1-split) since m7-fableswarm2, FUNCTIONAL before (src/main/game_800203A8.c), pattern T of the ptrorder audit: draws a camera-facing billboard (one 0x28-byte quad
 * taken from the write pointer at scratchpad 0x70) for a record, linked into the ordering table at scratchpad 0x3C at slot depth / 8. Stage21 fixture rule (rendtest.h):
 * complete images, literal rows, the asm model, random sweeps, controls.
 *
 * The asm (Model_draw_billboard.s), read instruction by instruction and transcribed as `model_one()`:
 *   - the record (a0): +0 a word (the upper half and the lower half are used apart), +4 the colour word, +8 / +0xA / +0xC the vector, +0xE a halfword (a2), +0x10 the size, +0x12
 *     the angle index; flags a1;
 *   - the camera matrix (the five words at scratchpad 0x08) and the translation (0x30, 0x34, 0x38) go into the GTE, V0 = the vector (lwc2 at +8 and +0xC), `mvmva 1,0,0,0,0`,
 *     MAC1..3 stored on the stack (x, y, depth); the record is dropped (return) when the halfword at scratchpad 6 times 4 is below the depth (signed) or the depth is below 0xC0;
 *     with the scale byte at scratchpad 0x74 non-zero: the depth must be at least 0xC0 >> scale, then the translation at 0x1C, 0x20, 0x24 is loaded, the vector is shifted left
 *     by the scale (halfword stores on the stack), a second MVMVA, a negative depth drops the record, the size is shifted by the scale too;
 *   - then an identity matrix and a zero translation go into the GTE (words built on the stack), the write pointer moves on by 0x28, with flags bit 5 the corners are rotated
 *     by two table entries (the angle index & 0x3F, tables at 0x800BBCF8 and 0x800BAEB0, products with the size, shifted right by 12) else axis-aligned; the three vertices
 *     (x - c + s, y - c - s), (x + c + s, y - c + s) and (x, y), all at the depth, go through RTPT;
 *   - the slot is scratchpad 0x3C + (depth >> 3) * 4; with flags bit 3 the link (`lw v0, [slot]; or v0, v0, 0x09000000; sw v0, 0(prim); and a0, prim, 0xFFFFFF; sw a0,
 *     0(slot)`: the tag = 9 << 24 | the slot's old word, the slot = the address alone, its top byte cleared), +4 = the colour word | 0x2C000000; without bit 3: the fog word
 *     (the byte of the table at 0x800C0DC0 selected by (depth / 512) & 0x1F, shifted left by 16, stored at scratchpad 0xE0), DPCS of the colour word (registers 6), the
 *     link, +4 = RGB2; then +0xC twice (the first value has the fog word, the second overwrites it), +0x1C = a2 + 0x1F00, +0x24 = a2 + 0x1F1F, +0x14 = (word << 16) | (a2 + 0x1F),
 *     +8 / +0x10 = SXY0 / SXY1, +0x18 = 2 * SXY2 - SXY1 and +0x20 = 2 * SXY2 - SXY0 (halves apart).
 *
 * Expectations. (1) The literal rows: the GTE is set by the test (H 0x100, screen offset (160, 120), DQA 0x40, DQB 0x400000, far colour (0x800, 0x400, 0x200), the camera
 * matrix and translations of each row in scratchpad), so a record of the identity camera at (10, -10, 0x100) has size 8 corners (2, -18), (18, -18), centre (10, -10),
 * screen (160 + x, 120 + y) by hand: 0x006600A2, 0x006600B2, centre 0x006E00AA, so +0x18 = 0x007600A2 and +0x20 = 0x007600B2; the slot is depth / 8 (0x100: 0x20, 0x148: 0x29).
 * From these numbers `build()` makes the whole expected image: the snapshot plus every word each record changes (the corner words, the colours by the closed forms of rendtest.h
 * / meshtest.h, the fog word, the links, the write pointer, all 64 GTE registers: the matrix registers end as the identity, whatever the camera was). (2) `model()`: model, C and
 * the image must agree on dirty and clean rows, on the depth-cued and the plain colour, the rotated corners (a table of our own) and the scaled path. Controls: the collateral store,
 * the old `setlen` / `addPrim` form, and one deleted store or command per field (17 mutations, each caught by a row). (3) 3,000 random scenes: model against C, memory and
 * all 64 GTE registers. VZ loads ignore the upper halfwords at 0x36, 0x3E and 0x46. The model poisons them and C leaves them unwritten. NOT covered: scenes whose slot leaves the table. */
#include "rendtest.h"

void Model_draw_billboard(u8 *rec, s32 flags);

#define REC 0x00153000u
#define RECSZ 0x40u
#define AUX 0x00153000u
#define AUX_LEN 0x400u
#define SPAD_LEN 0x400u
#define TAB_S 0x000BBCF8u /* D_800BBCF8: the table whose entry times the size gives the `s` term */
#define TAB_C 0x000BAEB0u /* Math_cos_table: the `c` term */
#define FOG 0x000C0DC0u
#define MAXREC 6

static const RtReg regs[] = {
    {"angle table c", TAB_C, 0x80},
    {"angle table s", TAB_S, 0x80},
    {"fog table", FOG, 0x20},
    {"window", LT_WIN, LT_WIN_LEN},
    {"records", AUX, AUX_LEN},
    {"scratchpad", RT_SP, SPAD_LEN},
};

enum { M_OLD = RT_MUT_OLD, M_COL, M_C8, M_C10, M_C18, M_C20, M_CC, M_C14, M_C1C, M_C24, M_FOG, M_DPCS, M_IDENT, M_P0X, M_P0Y, M_P1X, M_P1Y, M_TR2, M_NMUT };
static const char *const mut_names[] = {"", "old link form", "colour +4", "+8", "+0x10", "+0x18", "+0x20", "+0xC (second store)", "+0x14", "+0x1C", "+0x24", "fog word 0xE0",
                                        "DPCS", "identity matrix load", "vertex 0 x", "vertex 0 y", "vertex 1 x", "vertex 1 y", "second translation"};
#define MUT(k) (rt_mut != (k))

static u32 g_nrec, g_flags[MAXREC];

/* the model's stack: halfword and word access */
static u8 stk[0x60];
static inline u32 ld(u32 o) {
    return mt_rd32(stk + o);
}
static inline void st(u32 o, u32 v) {
    mt_wr32(stk, o, v);
}
static inline void sth(u32 o, u32 v) {
    mt_wr16(stk, o, v);
}
static inline s32 ldh(u32 o) {
    u16 h;

    memcpy(&h, stk + o, 2);
    return (s16)h;
}
static inline u32 ldhu(u32 o) {
    return (u16)ldh(o);
}

/* ---- the asm, transcribed ---- */
static int model_one(u32 rec, u32 flags) {
    u32 sc = g_scratch[0x74], depth, a1, a3, v, a2, k;

    for (k = 0; k < 5; k++)
        pc_gte_ctc2(k, sr32(0x08 + 4 * k));
    for (k = 0; k < 3; k++)
        pc_gte_ctc2(5 + k, sr32(0x30 + 4 * k));
    m_lwc2(0, rec + 8);
    m_lwc2(1, rec + 0xC);
    pc_gte_cmd(RT_MVMVA);
    pc_gte_swc2(25, stk + 0x20);
    pc_gte_swc2(26, stk + 0x24);
    pc_gte_swc2(27, stk + 0x28);
    depth = ld(0x28);
    if ((s32)(sr16(6) << 2) < (s32)depth)
        return 1;
    if (sc == 0) {
        if ((s32)depth < 0xC0)
            return 1;
        a1 = mr16(rec + 0x10);
    } else {
        if ((s32)depth < (0xC0 >> (sc & 31)))
            return 1;
        if (MUT(M_TR2))
            for (k = 0; k < 3; k++)
                pc_gte_ctc2(5 + k, sr32(0x1C + 4 * k));
        sth(0x30, (u32)mr16s(rec + 8) << (sc & 31));
        sth(0x32, (u32)mr16s(rec + 0xA) << (sc & 31));
        sth(0x34, (u32)mr16s(rec + 0xC) << (sc & 31));
        pc_gte_lwc2(0, stk + 0x30);
        pc_gte_lwc2(1, stk + 0x34);
        pc_gte_cmd(RT_MVMVA);
        pc_gte_swc2(25, stk + 0x20);
        pc_gte_swc2(26, stk + 0x24);
        pc_gte_swc2(27, stk + 0x28);
        depth = ld(0x28);
        if ((s32)depth < 0)
            return 1;
        a1 = mr16(rec + 0x10) << (sc & 31);
    }
    st(0, 0x1000);
    st(4, 0);
    st(8, 0x1000);
    st(0xC, 0);
    st(0x10, 0x1000);
    st(0x14, 0);
    st(0x18, 0);
    st(0x1C, 0);
    if (MUT(M_IDENT)) {
        for (k = 0; k < 5; k++)
            pc_gte_ctc2(k, ld(4 * k));
        pc_gte_ctc2(5, ld(0x14));
        pc_gte_ctc2(6, ld(0x18));
        pc_gte_ctc2(7, ld(0x1C));
    }
    a3 = sr32(0x70);
    if (!rt_prim_ok(a3, 0x28)) {
        rt_oob = 1;
        return 0;
    }
    sw32(0x70, a3 + 0x28);
    if (flags & 0x20) {
        u32 idx = (mr16(rec + 0x12) & 0x3F) * 2, s_, c_, x = ld(0x20), y = ld(0x24);

        s_ = ((u32)((s32)mr16s((PS1_KSEG0_BASE + 0xBBCF8u) + idx) * (s32)a1)) >> 12;
        c_ = ((u32)((s32)mr16s((PS1_KSEG0_BASE + 0xBAEB0u) + idx) * (s32)a1)) >> 12;
        if (MUT(M_P0X))
            sth(0x30, x - c_ + s_);
        if (MUT(M_P0Y))
            sth(0x32, y - c_ - s_);
        if (MUT(M_P1X))
            sth(0x38, x + c_ + s_);
        if (MUT(M_P1Y))
            sth(0x3A, y - c_ + s_);
    } else {
        u32 x = ld(0x20), y = ld(0x24);

        if (MUT(M_P0X))
            sth(0x30, x - a1);
        if (MUT(M_P0Y))
            sth(0x32, y - a1);
        if (MUT(M_P1X))
            sth(0x38, x + a1);
        if (MUT(M_P1Y))
            sth(0x3A, y - a1);
    }
    sth(0x40, ld(0x20));
    sth(0x44, depth);
    sth(0x3C, depth);
    sth(0x34, depth);
    sth(0x42, ld(0x24));
    pc_gte_lwc2(0, stk + 0x30);
    pc_gte_lwc2(1, stk + 0x34);
    pc_gte_lwc2(2, stk + 0x38);
    pc_gte_lwc2(3, stk + 0x3C);
    pc_gte_lwc2(4, stk + 0x40);
    pc_gte_lwc2(5, stk + 0x44);
    pc_gte_cmd(RT_RTPT);
    {
        u32 slot = sr32(0x3C) + (((s32)depth >> 3) << 2);

        a2 = mr16(rec + 0xE);
        if (!rt_slot_ok(slot)) {
            rt_oob = 1;
            return 0;
        }
        if (flags & 8) {
            rt_link(slot, a3, a3, 9);
            if (MUT(M_COL))
                mw32(a3 + 4, mr32(rec + 4) | 0x2C000000u);
            v = (mr32(rec) & 0xFFFF0000u) | a2;
        } else {
            s32 d = (s32)depth;

            if (d < 0)
                d += 0x1FF;
            if (MUT(M_FOG))
                sw32(0xE0, (u32)mr8((PS1_KSEG0_BASE + 0xC0DC0u) + (((u32)(d >> 9)) & 0x1F)) << 16);
            pc_gte_mtc2(6, mr32(rec + 4));
            if (MUT(M_DPCS))
                pc_gte_cmd(RT_DPCS);
            rt_link(slot, a3, a3, 9);
            pc_gte_swc2(22, stk + 0x58);
            if (MUT(M_COL))
                mw32(a3 + 4, ld(0x58));
            v = (mr32(rec) & 0xFFFF0000u) | a2 | sr32(0xE0);
        }
    }
    mw32(a3 + 0xC, v);
    {
        u32 a0 = a2 & 0xFFFF;

        if (MUT(M_CC))
            mw32(a3 + 0xC, (mr32(rec) & 0xFFFF0000u) | a0);
        if (MUT(M_C1C))
            mw32(a3 + 0x1C, a0 + 0x1F00);
        if (MUT(M_C24))
            mw32(a3 + 0x24, a0 + 0x1F1F);
        if (MUT(M_C14))
            mw32(a3 + 0x14, (mr32(rec) << 16) | (a0 + 0x1F));
    }
    pc_gte_swc2(12, stk + 0x48);
    pc_gte_swc2(13, stk + 0x4C);
    pc_gte_swc2(14, stk + 0x50);
    if (MUT(M_C8))
        m_swc2(12, a3 + 8);
    if (MUT(M_C10))
        m_swc2(13, a3 + 0x10);
    if (MUT(M_C18))
        mw32(a3 + 0x18, ((u32)(ldh(0x52) * 2 - ldh(0x4E)) << 16) | (((u32)(ldh(0x50) * 2) - ldhu(0x4C)) & 0xFFFFu));
    if (MUT(M_C20))
        mw32(a3 + 0x20, ((u32)(ldh(0x52) * 2 - ldh(0x4A)) << 16) | (((u32)(ldh(0x50) * 2) - ldhu(0x48)) & 0xFFFFu));
    return 1;
}
static void model(void) {
    u32 i;

    memset(stk, 0xA5, sizeof(stk)); /* poison the model's unwritten stack halfwords */
    for (i = 0; i < g_nrec; i++)
        if (!model_one(PS1_KSEG0_BASE + REC + i * RECSZ, g_flags[i]) && rt_oob)
            return;
}
static void run_c(void) {
    u32 i;

    for (i = 0; i < g_nrec; i++)
        Model_draw_billboard(ps1ram + REC + i * RECSZ, (s32)g_flags[i]);
}
static const RtTest test = {model, run_c, M_NMUT - 1};

/* ---- the rows ---- */
typedef struct {
    s16 x, y, z;
    u16 clut, w0hi, w0lo, size, ang;
    u32 col, flags;
    int drops;       /* by hand: the record is dropped (nothing but the GTE changes) */
    u32 slot;        /* by hand: the slot when drawn */
    u32 hand[4];     /* by hand: +8, +0x10, +0x18, +0x20 (0 = not derived) */
} Rec;
typedef struct {
    const char *name;
    int dirty;
    u32 scale, limit;
    u32 mat[5], tr1[3], tr2[3];
    int tables;
    u32 nrec;
    Rec r[MAXREC];
} Row;

#define IDM {0x1000, 0, 0x1000, 0, 0x1000}
#define WH 0x00404040u
static const Row rows[] = {
    {.name = "plain colour (bit 3), identity camera, dirty", .dirty = 1, .limit = 0x1000, .mat = IDM, .nrec = 3,
     .r = {{10, -10, 0x100, 0x3EF4, 0x0070, 0x0000, 8, 0, WH, 8, 0, 0x20, {0x006600A2, 0x006600B2, 0x007600A2, 0x007600B2}},
           {-20, 5, 0x100, 0x1234, 0x00AB, 0x00CD, 8, 0, WH, 8, 0, 0x20, {0}},
           {0, 0, 0x148, 0x8001, 0xFFFF, 0xFFFF, 0x10, 0, WH, 8, 0, 0x29, {0}}}},
    {.name = "depth-cued then plain, dirty", .dirty = 1, .limit = 0x1000, .mat = IDM, .nrec = 3,
     .r = {{10, -10, 0x100, 0x3EF4, 0x0070, 0x0000, 8, 0, WH, 0, 0, 0x20, {0x006600A2, 0x006600B2, 0x007600A2, 0x007600B2}},
           {-20, 5, 0x100, 0x1234, 0x00AB, 0x00CD, 8, 0, WH, 8, 0, 0x20, {0}},
           {0, 0, 0x148, 0x8001, 0xFFFF, 0xFFFF, 0x10, 0, WH, 0, 0, 0x29, {0}}}},
    {.name = "depth-cued, dirty (fog index (depth / 512) & 0x1F = 0, 1, 2)", .dirty = 1, .limit = 0x1000, .mat = IDM, .nrec = 3,
     .r = {{10, -10, 0x100, 0x3EF4, 0x0070, 0x0000, 8, 0, WH, 0, 0, 0x20, {0x006600A2, 0x006600B2, 0x007600A2, 0x007600B2}},
           {-20, 5, 0x300, 0x1234, 0x00AB, 0x00CD, 8, 0, 0x00604020, 0, 0, 0x60, {0}},
           {7, 7, 0x500, 0x8001, 0xFFFF, 0xFFFF, 0x10, 0, 0x00102030, 0, 0, 0xA0, {0}}}},
    {.name = "depth-cued, clean", .dirty = 0, .limit = 0x1000, .mat = IDM, .nrec = 3,
     .r = {{10, -10, 0x100, 0x3EF4, 0x0070, 0x0000, 8, 0, WH, 0, 0, 0x20, {0x006600A2, 0x006600B2, 0x007600A2, 0x007600B2}},
           {-20, 5, 0x100, 0x1234, 0x00AB, 0x00CD, 8, 0, WH, 0, 0, 0x20, {0}},
           {0, 0, 0x148, 0x8001, 0xFFFF, 0xFFFF, 0x10, 0, WH, 8, 0, 0x29, {0}}}},
    {.name = "dropped: depth 0x80 under 0xC0, depth 0x5000 over the limit 0x4000", .dirty = 1, .limit = 0x1000, .mat = IDM, .nrec = 2,
     .r = {{0, 0, 0x80, 0x3EF4, 0x0070, 0, 8, 0, WH, 8, 1, 0, {0}}, {0, 0, 0x5000, 0x3EF4, 0x0070, 0, 8, 0, WH, 0, 1, 0, {0}}}},
    {.name = "camera translation (0x10, -0x20, 0x20): depth z + 0x20, then a dropped one (0xBF) below 0xC0", .dirty = 1, .limit = 0x1000, .mat = IDM, .tr1 = {0x10, 0xFFFFFFE0u, 0x20}, .nrec = 3,
     .r = {{10, -10, 0x100, 0x3EF4, 0x0070, 0x0000, 8, 0, WH, 0, 0, 0x24, {0}},
           {-20, 5, 0x9F, 0x1234, 0x00AB, 0x00CD, 8, 0, WH, 8, 1, 0, {0}},
           {0, 0, 0xE0, 0x8001, 0xFFFF, 0xFFFF, 0x10, 0, WH, 8, 0, 0x20, {0}}}},
    {.name = "rotated corners (bit 5) with an angle table, plain and depth-cued, indices 5 and 0x45 (& 0x3F)", .dirty = 1, .limit = 0x1000, .mat = IDM, .tables = 1, .nrec = 3,
     .r = {{10, -10, 0x100, 0x3EF4, 0x0070, 0x0000, 0x20, 5, WH, 0x28, 0, 0x20, {0}},
           {-20, 5, 0x100, 0x1234, 0x00AB, 0x00CD, 0x20, 0x45, WH, 0x20, 0, 0x20, {0}},
           {0, 0, 0x148, 0x8001, 0xFFFF, 0xFFFF, 0x18, 0x3F, WH, 0x20, 0, 0x29, {0}}}},
    {.name = "scaled path (scale 2): translation 2 (0x10, -0x20, 0x40), a depth under 0xC0 >> 2 dropped", .dirty = 1, .scale = 2, .limit = 0x1000, .mat = IDM,
     .tr2 = {0x10, 0xFFFFFFE0u, 0x40}, .nrec = 3,
     .r = {{10, -10, 0x40, 0x3EF4, 0x0070, 0x0000, 8, 0, WH, 8, 0, 0x28, {0}},
           {-20, 5, 0x2F, 0x1234, 0x00AB, 0x00CD, 8, 0, WH, 8, 1, 0, {0}},
           {3, 4, 0x40, 0x8001, 0xFFFF, 0xFFFF, 8, 0, WH, 0, 0, 0x28, {0}}}},
    {.name = "scaled path (scale 1) with rotated corners; second depth negative dropped", .dirty = 1, .scale = 1, .limit = 0x1000, .mat = IDM, .tables = 1,
     .tr2 = {0, 0, 0xFFFFFF00u}, .nrec = 2,
     .r = {{10, -10, 0x100, 0x3EF4, 0x0070, 0x0000, 8, 3, WH, 0x28, 0, 0x20, {0}}, {10, -10, 0x70, 0x3EF4, 0x0070, 0x0000, 8, 3, WH, 0x20, 1, 0, {0}}}},
    {.name = "scaled path (scale 1), a deeper second depth: translation 2 (0, 0, 0x80)", .dirty = 0, .scale = 1, .limit = 0x1000, .mat = IDM, .tables = 1,
     .tr2 = {0, 0, 0x80}, .nrec = 2,
     .r = {{10, -10, 0x100, 0x3EF4, 0x0070, 0x0000, 8, 3, WH, 0x28, 0, 0x50, {0}}, {5, 6, 0x120, 0x1111, 0x2222, 0x3333, 0x10, 9, WH, 0x20, 0, 0x58, {0}}}},
};

static void put_rec(u32 i, const Rec *r) {
    u8 *p = ps1ram + REC + i * RECSZ;

    memset(p, 0xB7, RECSZ);
    lt_wr(p, 0, ((u32)r->w0hi << 16) | r->w0lo);
    lt_wr(p, 4, r->col);
    lt_wr(p, 8, ((u32)(u16)r->y << 16) | (u16)r->x);
    lt_wr(p, 0xC, ((u32)r->clut << 16) | (u16)r->z);
    lt_wr(p, 0x10, ((u32)0xABCDu << 16) | r->size);
    mt_wr16(p, 0x12, r->ang);
}
static void fill_tables(void) {
    u32 i;

    for (i = 0; i < 0x40; i++) {
        mt_wr16(ps1ram + TAB_S, 2 * i, (u32)((s32)i - 32) * 0x80);
        mt_wr16(ps1ram + TAB_C, 2 * i, (u32)(0x400 - (s32)i * 0x30));
    }
    for (i = 0; i < 0x20; i++)
        ps1ram[FOG + i] = (u8)(0x10 + i * 7);
}
static void gte_rows(void) {
    lt_gte(0, 0x100, 160, 120);
    pc_gte_ctc2(27, 0x40);
    pc_gte_ctc2(28, 0x400000);
    pc_gte_ctc2(21, 0x800);
    pc_gte_ctc2(22, 0x400);
    pc_gte_ctc2(23, 0x200);
}
static void setup(const Row *r) {
    u32 i;

    lt_scene(r->dirty);
    memset(ps1ram + AUX, 0xB7, AUX_LEN);
    fill_tables();
    for (i = 0; i < 5; i++)
        lt_wr(g_scratch, 0x08 + 4 * i, r->mat[i]);
    for (i = 0; i < 3; i++) {
        lt_wr(g_scratch, 0x30 + 4 * i, r->tr1[i]);
        lt_wr(g_scratch, 0x1C + 4 * i, r->tr2[i]);
    }
    mt_wr16(g_scratch, 6, r->limit);
    g_scratch[0x74] = (u8)r->scale;
    for (i = 0; i < r->nrec; i++) {
        put_rec(i, &r->r[i]);
        g_flags[i] = r->r[i].flags;
    }
    g_nrec = r->nrec;
    mt_gte_start();
    gte_rows();
}

/* the literal image of a row: built from its numbers and the closed-form GTE, never from the C or the model */
static void build(const Row *r, const RtImg *before, RtImg *w, int old) {
    RtSpec s;
    u32 i, k, used = 0;
    static const u32 ident[5] = {0x1000, 0, 0x1000, 0, 0x1000}, zero3[3] = {0, 0, 0};

    *w = *before;
    rt_sp_load(&s, before->gte);
    for (i = 0; i < r->nrec; i++) {
        const Rec *c = &r->r[i];
        u32 mw[5], t1[3], t2[3], flags = c->flags, prim = LT_PRIM + used, a1, a2, slotw, sc = r->scale;
        s32 x, y, depth;
        s32 v3[3], P[2][2];
        u32 sxy[3], color, fog;

        for (k = 0; k < 5; k++)
            mw[k] = rt_r32(w, RT_SP | (0x08 + 4 * k));
        for (k = 0; k < 3; k++) {
            t1[k] = rt_r32(w, RT_SP | (0x30 + 4 * k));
            t2[k] = rt_r32(w, RT_SP | (0x1C + 4 * k));
        }
        rt_sp_rot(&s, mw);
        rt_sp_tr(&s, t1);
        rt_sp_v(&s, 0, ((u32)(u16)c->y << 16) | (u16)c->x, (u32)(u16)c->z);
        rt_sp_mvmva(&s);
        depth = s.m.mac[3];
        x = s.m.mac[1];
        y = s.m.mac[2];
        {
            int drops = (s32)(r->limit << 2) < depth;

            if (sc == 0) {
                drops = drops || depth < 0xC0;
            } else if (!drops) {
                drops = depth < (0xC0 >> sc);
                if (!drops) {
                    rt_sp_tr(&s, t2);
                    v3[0] = (s16)((u32)(s32)c->x << sc);
                    v3[1] = (s16)((u32)(s32)c->y << sc);
                    v3[2] = (s16)((u32)(s32)c->z << sc);
                    rt_sp_v(&s, 0, ((u32)(u16)v3[1] << 16) | (u16)v3[0], (u32)(u16)v3[2]);
                    rt_sp_mvmva(&s);
                    depth = s.m.mac[3];
                    x = s.m.mac[1];
                    y = s.m.mac[2];
                    drops = depth < 0;
                }
            }
            if (drops != (c->drops != 0)) {
                fprintf(stderr, "%s: record %u: the hand-derived drop (%d) disagrees with the closed form (%d)\n", r->name, i, c->drops, drops);
                rt_fail++;
            }
            if (drops)
                continue;
        }
        a1 = (u32)(u16)c->size << sc;
        a2 = c->clut;
        rt_sp_rot(&s, ident);
        rt_sp_tr(&s, zero3);
        if (flags & 0x20) {
            u32 idx = (u32)(c->ang & 0x3F);
            s32 sv = (s16)rt_r16(w, TAB_S + 2 * idx), cv = (s16)rt_r16(w, TAB_C + 2 * idx);
            u32 S = ((u32)(sv * (s32)a1)) >> 12, C = ((u32)(cv * (s32)a1)) >> 12;

            P[0][0] = (s16)((u32)x - C + S);
            P[0][1] = (s16)((u32)y - C - S);
            P[1][0] = (s16)((u32)x + C + S);
            P[1][1] = (s16)((u32)y - C + S);
        } else {
            P[0][0] = (s16)((u32)x - a1);
            P[0][1] = (s16)((u32)y - a1);
            P[1][0] = (s16)((u32)x + a1);
            P[1][1] = (s16)((u32)y - a1);
        }
        mt_sp_rtp(&s.m, 0, P[0][0], P[0][1], (s16)depth);
        mt_sp_rtp(&s.m, 1, P[1][0], P[1][1], (s16)depth);
        mt_sp_rtp(&s.m, 2, (s16)x, (s16)y, (s16)depth);
        for (k = 0; k < 3; k++)
            sxy[k] = mt_xyw(s.m.sx[k], s.m.sy[k]);
        for (k = 0; k < 4; k++)
            if (c->hand[k] != 0) {
                u32 got = k == 0 ? sxy[0] : k == 1 ? sxy[1] : 0;

                if (k >= 2) {
                    u32 o = k == 2 ? 1 : 0;

                    got = mt_xyw(2 * s.m.sx[2] - s.m.sx[o], 2 * s.m.sy[2] - s.m.sy[o]);
                }
                if (got != c->hand[k]) {
                    fprintf(stderr, "%s: record %u: the hand-derived word %u 0x%08X disagrees with the closed form 0x%08X\n", r->name, i, k, c->hand[k], got);
                    rt_fail++;
                }
            }
        if ((u32)depth >> 3 != c->slot) {
            fprintf(stderr, "%s: record %u: the hand-derived slot 0x%X disagrees with the closed form 0x%X\n", r->name, i, c->slot, (u32)depth >> 3);
            rt_fail++;
        }
        rt_w32(w, RT_SP | 0x70, PS1_KSEG0_BASE + prim + 0x28);
        slotw = lt_slotoff(c->slot);
        if (flags & 8) {
            color = c->col | 0x2C000000u;
        } else {
            fog = (u32)*rt_at(w, FOG + (((u32)depth >> 9) & 0x1F), 1) << 16;
            rt_w32(w, RT_SP | 0xE0, fog);
            s.rgbc = c->col;
            rt_sp_dpcs(&s);
            color = s.rgb[2];
        }
        rt_apply_link(w, slotw, prim, prim, 9, old);
        rt_w32(w, prim + 4, color);
        rt_w32(w, prim + 0xC, ((u32)c->w0hi << 16) | a2);
        rt_w32(w, prim + 0x1C, a2 + 0x1F00);
        rt_w32(w, prim + 0x24, a2 + 0x1F1F);
        rt_w32(w, prim + 0x14, ((u32)c->w0lo << 16) | (a2 + 0x1F));
        rt_w32(w, prim + 8, sxy[0]);
        rt_w32(w, prim + 0x10, sxy[1]);
        rt_w32(w, prim + 0x18, mt_xyw(2 * s.m.sx[2] - s.m.sx[1], 2 * s.m.sy[2] - s.m.sy[1]));
        rt_w32(w, prim + 0x20, mt_xyw(2 * s.m.sx[2] - s.m.sx[0], 2 * s.m.sy[2] - s.m.sy[0]));
        used += 0x28;
    }
    rt_sp_regs(&s, w->gte);
    rt_sp_check(&s, r->name);
}

static void row_run(const Row *r) {
    static RtImg before, want, want_old;
    u32 i, links = 0;

    setup(r);
    rt_grab(&before);
    build(r, &before, &want, 0);
    build(r, &before, &want_old, 1);
    for (i = 0; i < r->nrec; i++)
        links += r->r[i].drops == 0;
    FT_CHECK(rt_run(&test, r->name, &want, r->dirty, (int)links) == 1);
    FT_CHECK(links == 0 || r->dirty == 0 || rt_diff(&want, &want_old) != NULL);
    FT_CHECK(rt_fail == 0);
}

/* ---- random scenes ---- */
typedef struct {
    u32 cases, dirty, rot, scaled, f20, f8, drawn;
} Counts;

static void sweep_scene(Counts *ct) {
    u32 i, k;
    int dirty = (int)(mt_rng() % 2);
    u32 scale = mt_rng() % 3 == 0 ? (u32)mt_rnd(1, 3) : 0;

    lt_scene(dirty);
    if (!dirty)
        for (i = 0; i < LT_OTW; i++)
            if (mt_rng() % 5 == 0)
                lt_wr(ps1ram, LT_WIN + i * 4, (mt_rng() & 0x3F000000u) | (0x00200000u + i * 4u));
    memset(ps1ram + AUX, 0xB7, AUX_LEN);
    for (i = 0; i < 0x40; i++) {
        mt_wr16(ps1ram + TAB_S, 2 * i, mt_rng());
        mt_wr16(ps1ram + TAB_C, 2 * i, mt_rng());
    }
    for (i = 0; i < 0x20; i++)
        ps1ram[FOG + i] = (u8)mt_rng();
    if (mt_rng() % 3 == 0) {
        lt_wr(g_scratch, 0x08, ((u32)mt_rnd(0xF00, 0x1100) & 0xFFFFu) | ((u32)mt_rnd(-0x100, 0x100) << 16));
        lt_wr(g_scratch, 0x0C, ((u32)mt_rnd(-0x100, 0x100) & 0xFFFFu) | ((u32)mt_rnd(-0x100, 0x100) << 16));
        lt_wr(g_scratch, 0x10, ((u32)mt_rnd(0xF00, 0x1100) & 0xFFFFu) | ((u32)mt_rnd(-0x100, 0x100) << 16));
        lt_wr(g_scratch, 0x14, ((u32)mt_rnd(-0x100, 0x100) & 0xFFFFu) | ((u32)mt_rnd(-0x100, 0x100) << 16));
        lt_wr(g_scratch, 0x18, (u32)mt_rnd(0xF00, 0x1100));
        ct->rot++;
    } else {
        lt_wr(g_scratch, 0x08, 0x1000);
        lt_wr(g_scratch, 0x10, 0x1000);
        lt_wr(g_scratch, 0x18, 0x1000);
    }
    for (k = 0; k < 3; k++) {
        lt_wr(g_scratch, 0x30 + 4 * k, (u32)mt_rnd(-0x80, 0x80));
        lt_wr(g_scratch, 0x1C + 4 * k, (u32)mt_rnd(-0x80, 0x100));
    }
    mt_wr16(g_scratch, 6, (u32)mt_rnd(0x100, 0x400));
    g_scratch[0x74] = (u8)scale;
    g_nrec = (u32)mt_rnd(1, MAXREC);
    for (i = 0; i < g_nrec; i++) {
        Rec c;

        memset(&c, 0, sizeof(c));
        c.x = (s16)mt_rnd(-0x180, 0x180);
        c.y = (s16)mt_rnd(-0x180, 0x180);
        c.z = (s16)mt_rnd(-0x20, 0x300);
        c.clut = (u16)mt_rng();
        c.w0hi = (u16)mt_rng();
        c.w0lo = (u16)mt_rng();
        c.size = (u16)mt_rnd(0, 0x40);
        c.ang = (u16)mt_rng();
        c.col = mt_rng() & 0x00FFFFFFu;
        put_rec(i, &c);
        g_flags[i] = (mt_rng() & 0x17u) | ((mt_rng() % 2) ? 8u : 0u) | ((mt_rng() % 2) ? 0x20u : 0u);
        ct->f20 += (g_flags[i] & 0x20) != 0;
        ct->f8 += (g_flags[i] & 8) != 0;
    }
    mt_gte_start();
    lt_gte(0, (u32)mt_rnd(0x100, 0x200), (u32)mt_rnd(-0x40, 0x100), (u32)mt_rnd(-0x40, 0x100));
    pc_gte_ctc2(27, (u32)mt_rnd(-0x40, 0x40));
    pc_gte_ctc2(28, (u32)mt_rnd(0, 0x800000));
    pc_gte_ctc2(21, (u32)mt_rnd(0, 0x1000));
    pc_gte_ctc2(22, (u32)mt_rnd(0, 0x1000));
    pc_gte_ctc2(23, (u32)mt_rnd(0, 0x1000));
    ct->dirty += (u32)dirty;
    ct->scaled += scale != 0;
}

void functest_Model_draw_billboard(void) {
    static Counts ct;
    static char what[40];
    unsigned i;

    rt_use(regs, sizeof(regs) / sizeof(regs[0]));
    rt_reset_controls();
    rt_snap_outside();
    for (i = 0; i < sizeof(rows) / sizeof(rows[0]); i++)
        row_run(&rows[i]);
    rt_controls_done(&test, mut_names);
    FT_CHECK(rt_fail == 0);
    for (i = 0; i < 3000; i++) {
        snprintf(what, sizeof(what), "random scene %u", i);
        sweep_scene(&ct);
        if (rt_run(&test, what, NULL, 0, 0))
            ct.cases++;
    }
    FT_CHECK(ct.cases > 1800 && ct.dirty > 1000 && ct.rot > 700 && ct.scaled > 700 && ct.f20 > 3000 && ct.f8 > 3000);
}
