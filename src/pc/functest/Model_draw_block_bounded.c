/* Unlike Model_draw_jointed_block, this assembly checks ((OTZ >> 1) * 4) < 0x2000
 * after reservation and coordinate stores. Both the register model and the
 * independent literal-image builder preserve those partial writes. */
/* DATA-OK: test fixtures, not game data. The hex literals are hand-derived layout offsets, depths, slot numbers, screen words and tag lengths of the rows. */
/* Equivalence test of `Model_draw_block_bounded` (FAKEMATCH(ps1-split, frame-pad)) (src/main/game_800203A8.c), pattern T of the ptrorder audit: draws one model block (a head with a triangle list, a quad
 * list and a vertex table) into the ordering table at scratchpad 0x3C from the primitive pointer at scratchpad 0x70. Stage21 fixture rule (rendtest.h): complete images,
 * literal rows, the asm model, random sweeps, controls.
 *
 * The asm (Model_draw_block_bounded.s of the matching build's split), read instruction by instruction and transcribed as `model()` below:
 *   - head: +0 the triangle count, +1 the quad count, +2 the vertex count, +4 / +8 the triangle / quad lists (12-byte records), +0xC the word w, +0x10 the vertex table
 *     (8 bytes an entry, three entries 0x18 bytes); every group of three vertices goes through RTPT (count 0: none), the screen words SXY0..2 are stored at scratchpad
 *     0x100 + 4 i and the depths SZ1..3 as halfwords at 0x300 + 2 i (sh, three stores per group, the group's loop running while i < count, i += 3);
 *   - a record is four halfwords of texture data (+0, +2, +4, +6) then the index word (+8): bytes 0, 1, 2 (and 3 for a quad) index the two tables; the three screen words
 *     are moved into SXY0 / SXY2 / SXY1 (mtc2 12, 14, 13, in that order), NCLIP, and a result not above 0 skips the record;
 *   - a drawn triangle (0x20 bytes from the write pointer, which moves on first): +8 / +0x10 / +0x18 the SXY words (swc2), the three depths into SZ1..3 (mtc2 17..19),
 *     AVSZ3, the slot (OTZ >> 1) * 4 of the table at scratchpad 0x3C, the link (`or v0, s1, [slot]; sw v0, 0(prim); and v0, prim, 0xFFFFFF; sw v0, 0(slot)`: the tag
 *     = 7 << 24 | the slot's old word, the slot = the address alone, its top byte cleared), +4 the colour word | 0x24000000 (colour at scratchpad 0xE4), +0xC =
 *     (w & 0xFFFF0000) | halfword +0 | the word at scratchpad 0xE0, +0x14 = w << 16 | halfword +2 | 0x200000, +0x1C = halfword +4; a quad (0x28 bytes): the fourth screen
 *     word goes to +0x20 (a word load and store of scratchpad 0x100 + 4 d), the four depths into SZ0..3 (mtc2 16..19), AVSZ4, length 9, code 0x2C, and +0x24 = halfword +6.
 *
 * Expectations. (1) The literal rows: the GTE is set by the test (identity rotation, translation (0, 0, 0x100), H 0x100, screen offset (160, 120), ZSF3 = ZSF4 = 0x400 over
 * random other registers), so a depth-0x100 vertex (group 0) has q = 0x10000 and screen word (160 + x, 120 + y) by hand (0x007800A0, 0x00780104, 0x00DC00A0 for (0,0),
 * (100,0), (0,100)); OTZ = 0x400 * (the depths' sum) >> 12, so the slots are by hand: a group-0 triangle sum 0x300, OTZ 0xC0, slot 0x60; a group-1 triangle (depth 0x110)
 * sum 0x330, slot 0x66; the quad of three group-0 vertices and one of group 1 sum 0x410, OTZ 0x104, slot 0x82; the winding of (0,0) (100,0) (0,100) is positive (NCLIP =
 * 100 * 100), the mirrored order and a collinear triple are culled. From these numbers `build()` makes the whole expected image: the snapshot plus every word each drawn
 * primitive changes (the corners and depths from the closed-form GTE of rendtest.h / meshtest.h, cross-checked against the hand words above), the two table stores of every
 * vertex group, the write pointer, the links and all 64 GTE registers. (2) `model()`. Model, C and the image must agree, on rows with non-zero slot top bytes (dirty) and
 * clean ones. Controls: the collateral store, the old `setlen` / `addPrim` form (dirty rows only), and one deleted store per row type (14 mutations, each caught by a row).
 * (3) 3,000 random scenes: model against C, memory and all 64 GTE registers. NOT covered: a scene whose index byte leaves the 0x40-entry window of the scratch tables. */
#define LT_OTW 0x800u /* the depth guard accepts 2048 ordering-table slots */
#include "rendtest.h"
#include "jointdraw.h"

void Model_draw_block_bounded(ModelHead *head);

#define HEAD 0x00153000u
#define TRIL 0x00153100u
#define QUADL 0x00153200u
#define VTX 0x00153300u
#define AUX 0x00153000u
#define AUX_LEN 0x400u
#define SPAD_LEN 0x400u

static const RtReg regs[] = {
    {"window", LT_WIN, LT_WIN_LEN},
    {"head, lists, vertices", AUX, AUX_LEN},
    {"scratchpad", RT_SP, SPAD_LEN},
};

enum { M_OLD = RT_MUT_OLD, M_TRI_COL, M_TRI_C, M_TRI_14, M_TRI_1C, M_TRI_CORNER, M_QUAD_COL, M_QUAD_C, M_QUAD_14, M_QUAD_1C, M_QUAD_24, M_QUAD_20, M_QUAD_CORNER, M_SZ, M_GRP_SXY1, M_DEPTH, M_NMUT };
static const char *const mut_names[] = {"", "old link form", "triangle colour word", "triangle +0xC", "triangle +0x14", "triangle +0x1C", "triangle corner +0x10", "quad colour word",
                                        "quad +0xC", "quad +0x14", "quad +0x1C", "quad +0x24", "quad corner +0x20", "quad corner +0x10", "depth halfword", "vertex group SXY1", "depth cutoff one slot early"};
#define MUT(k) (rt_mut != (k))

/* ---- the asm, transcribed ---- */
static void model(void) {
    u32 t2 = PS1_KSEG0_BASE + HEAD, a3 = mr8(t2 + 2), t9 = mr32(t2 + 0xC), v2 = mr32(t2 + 0x10);
    u32 a0 = 0, a1 = v2, a2 = 0x100, v1 = 0x300, v0, t0, t1, t3, t5, s0, s3, t8, mac;

    if (a3 != 0) {
        do {
            u32 sp0, sp4, sp8;

            m_lwc2(0, a1);
            m_lwc2(1, a1 + 4);
            m_lwc2(2, a1 + 8);
            m_lwc2(3, a1 + 0xC);
            m_lwc2(4, a1 + 0x10);
            m_lwc2(5, a1 + 0x14);
            pc_gte_cmd(RT_RTPT);
            s_swc2(12, a2);
            if (MUT(M_GRP_SXY1))
                s_swc2(13, a2 + 4);
            s_swc2(14, a2 + 8);
            sp0 = l_swc2(17);
            sp4 = l_swc2(18);
            sp8 = l_swc2(19);
            v0 = sp0;
            a2 += 0xC;
            sw16(v1, v0);
            v0 = sp4;
            a1 += 0x18;
            if (MUT(M_SZ))
                sw16(v1 + 2, v0);
            v0 = sp8;
            a0 += 3;
            sw16(v1 + 4, v0);
            v0 = a0 < a3;
            v1 += 6;
        } while (v0);
    }
    v0 = 0x24000000u;
    t5 = mr8(t2);
    v1 = sr32(0xE4);
    t3 = mr32(t2 + 4);
    s0 = v1 | v0;
    if (t5 != 0) {
        s3 = t9 & 0xFFFF0000u;
        t8 = t9 << 16;
        a2 = t3 + 4;
        do {
            v1 = mr32(a2 + 4);
            a3 = v1 & 0xFF;
            t0 = (v1 >> 8) & 0xFF;
            t1 = (v1 >> 16) & 0xFF;
            pc_gte_mtc2(12, sr32(0x100 + (a3 << 2)));
            v1 = sr32(0x100 + (t0 << 2));
            v0 = sr32(0x100 + (t1 << 2));
            pc_gte_mtc2(14, v0);
            pc_gte_mtc2(13, v1);
            pc_gte_cmd(RT_NCLIP);
            t5--;
            mac = l_swc2(24);
            if ((s32)mac > 0) {
                u32 a1p = sr32(0x70), slot;

                if (!rt_prim_ok(a1p, 0x20)) {
                    rt_oob = 1;
                    return;
                }
                a1 = a1p;
                sw32(0x70, a1 + 0x20);
                m_swc2(12, a1 + 8);
                if (MUT(M_TRI_CORNER))
                    m_swc2(13, a1 + 0x10);
                m_swc2(14, a1 + 0x18);
                pc_gte_mtc2(17, sr16(0x300 + (a3 << 1)));
                pc_gte_mtc2(18, sr16(0x300 + (t0 << 1)));
                pc_gte_mtc2(19, sr16(0x300 + (t1 << 1)));
                pc_gte_cmd(RT_AVSZ3);
                v0 = l_swc2(7);
                if (((v0 >> 1) << 2) >= 0x2000 || (rt_mut == M_DEPTH && ((v0 >> 1) << 2) >= 0x1FFC))
                    goto tri_next;
                slot = sr32(0x3C) + ((v0 >> 1) << 2);
                if (!rt_slot_ok(slot)) {
                    rt_oob = 1;
                    return;
                }
                rt_link(slot, a1, a1, 7);
                if (MUT(M_TRI_COL))
                    mw32(a1 + 4, s0);
                v0 = mr16(t3);
                v1 = sr32(0xE0);
                v0 = s3 | v0;
                v0 |= v1;
                if (MUT(M_TRI_C))
                    mw32(a1 + 0xC, v0);
                v0 = mr16(a2 - 2);
                v0 = t8 | v0;
                v0 |= 0x200000u;
                if (MUT(M_TRI_14))
                    mw32(a1 + 0x14, v0);
                v0 = mr16(a2);
                if (MUT(M_TRI_1C))
                    mw32(a1 + 0x1C, v0);
            }
tri_next:
            a2 += 0xC;
            t3 += 0xC;
        } while (t5 != 0);
    }
    v0 = 0x2C000000u;
    t5 = mr8(t2 + 1);
    v1 = sr32(0xE4);
    t3 = mr32(t2 + 8);
    s0 = v1 | v0;
    if (t5 != 0) {
        u32 s4 = t9 & 0xFFFF0000u, s2 = t9 << 16, ta = t3 + 6, t4;

        do {
            v1 = mr32(ta + 2);
            a3 = v1 & 0xFF;
            t0 = (v1 >> 8) & 0xFF;
            t1 = (v1 >> 16) & 0xFF;
            t4 = v1 >> 24;
            pc_gte_mtc2(12, sr32(0x100 + (a3 << 2)));
            v1 = sr32(0x100 + (t0 << 2));
            v0 = sr32(0x100 + (t1 << 2));
            pc_gte_mtc2(14, v0);
            pc_gte_mtc2(13, v1);
            pc_gte_cmd(RT_NCLIP);
            t5--;
            mac = l_swc2(24);
            if ((s32)mac > 0) {
                u32 a2p = sr32(0x70), slot;

                if (!rt_prim_ok(a2p, 0x28)) {
                    rt_oob = 1;
                    return;
                }
                sw32(0x70, a2p + 0x28);
                m_swc2(12, a2p + 8);
                if (MUT(M_QUAD_CORNER))
                    m_swc2(13, a2p + 0x10);
                m_swc2(14, a2p + 0x18);
                v0 = sr32(0x100 + (t4 << 2));
                if (MUT(M_QUAD_20))
                    mw32(a2p + 0x20, v0);
                pc_gte_mtc2(16, sr16(0x300 + (a3 << 1)));
                pc_gte_mtc2(17, sr16(0x300 + (t0 << 1)));
                pc_gte_mtc2(18, sr16(0x300 + (t1 << 1)));
                pc_gte_mtc2(19, sr16(0x300 + (t4 << 1)));
                pc_gte_cmd(RT_AVSZ4);
                v0 = l_swc2(7);
                if (((v0 >> 1) << 2) >= 0x2000 || (rt_mut == M_DEPTH && ((v0 >> 1) << 2) >= 0x1FFC))
                    goto quad_next;
                slot = sr32(0x3C) + ((v0 >> 1) << 2);
                if (!rt_slot_ok(slot)) {
                    rt_oob = 1;
                    return;
                }
                rt_link(slot, a2p, a2p, 9);
                if (MUT(M_QUAD_COL))
                    mw32(a2p + 4, s0);
                v0 = mr16(t3);
                v1 = sr32(0xE0);
                v0 = s4 | v0;
                v0 |= v1;
                if (MUT(M_QUAD_C))
                    mw32(a2p + 0xC, v0);
                v0 = mr16(ta - 4);
                v0 = s2 | v0;
                v0 |= 0x200000u;
                if (MUT(M_QUAD_14))
                    mw32(a2p + 0x14, v0);
                v0 = mr16(ta - 2);
                if (MUT(M_QUAD_1C))
                    mw32(a2p + 0x1C, v0);
                v0 = mr16(ta);
                if (MUT(M_QUAD_24))
                    mw32(a2p + 0x24, v0);
            }
quad_next:
            ta += 0xC;
            t3 += 0xC;
        } while (t5 != 0);
    }
}
static void run_c(void) {
    Model_draw_block_bounded((ModelHead *)(ps1ram + HEAD));
}
static const RtTest test = {model, run_c, M_NMUT - 1};

/* ---- the rows ---- */
typedef struct {
    s16 x, y, z;
    int lit; /* the hand-derived screen word below applies */
    u32 xyw;
} Vx;
typedef struct {
    u16 tex[4];
    u8 idx[4];
    int drawn; /* by hand: the winding */
    u32 slot;  /* by hand: the ordering-table slot (0 when not drawn) */
} Rc;
typedef struct {
    const char *name;
    int dirty;
    u8 ntri, nquad, nvert;
    u32 w, fog, col;
    Vx v[12];
    Rc tri[4], quad[4];
} Row;

#define G0 0x100 /* the depth of z 0 under the translation 0x100 */
static const Row rows[] = {
    {.name = "tri depth boundary 0x1554", .dirty = 1, .ntri = 1, .nquad = 0, .nvert = 3, .col = 0x123456,
     .v = {{0, 0, 5204}, {2000, 0, 5204}, {0, 2000, 5204}}, .tri = {{{1, 2, 3, 4}, {0, 1, 2, 0}, 1, 0x7ff}}},
    {.name = "tri depth boundary 0x1556", .dirty = 1, .ntri = 1, .nquad = 0, .nvert = 3, .col = 0x123456,
     .v = {{0, 0, 5206}, {2000, 0, 5206}, {0, 2000, 5206}}, .tri = {{{1, 2, 3, 4}, {0, 1, 2, 0}, 1, 0x800}}},
    {.name = "tri depth boundary 0x1558", .dirty = 1, .ntri = 1, .nquad = 0, .nvert = 3, .col = 0x123456,
     .v = {{0, 0, 5208}, {2000, 0, 5208}, {0, 2000, 5208}}, .tri = {{{1, 2, 3, 4}, {0, 1, 2, 0}, 1, 0x801}}},
    {.name = "quad depth boundary 0xfff", .dirty = 1, .ntri = 0, .nquad = 1, .nvert = 3, .col = 0x123456,
     .v = {{0, 0, 3839}, {2000, 0, 3839}, {0, 2000, 3839}}, .quad = {{{1, 2, 3, 4}, {0, 1, 2, 0}, 1, 0x7ff}}},
    {.name = "quad depth boundary 0x1000", .dirty = 1, .ntri = 0, .nquad = 1, .nvert = 3, .col = 0x123456,
     .v = {{0, 0, 3840}, {2000, 0, 3840}, {0, 2000, 3840}}, .quad = {{{1, 2, 3, 4}, {0, 1, 2, 0}, 1, 0x800}}},
    {.name = "quad depth boundary 0x1002", .dirty = 1, .ntri = 0, .nquad = 1, .nvert = 3, .col = 0x123456,
     .v = {{0, 0, 3842}, {2000, 0, 3842}, {0, 2000, 3842}}, .quad = {{{1, 2, 3, 4}, {0, 1, 2, 0}, 1, 0x801}}},

    {.name = "one triangle (0,0) (100,0) (0,100), group 0: slot 0x60", .dirty = 1, .ntri = 1, .nvert = 3, .w = 0x12345678, .fog = 0x00050000, .col = 0x00808080,
     .v = {{0, 0, 0, 1, 0x007800A0}, {100, 0, 0, 1, 0x00780104}, {0, 100, 0, 1, 0x00DC00A0}},
     .tri = {{{0x1111, 0x2222, 0x3333, 0x4444}, {0, 1, 2, 0}, 1, 0x60}}},
    {.name = "mixed: triangles (0,1,2) drawn, (0,2,1) culled, (3,4,5) drawn, (0,1,2) again; quads (0,1,2,3), (0,2,1,3) culled, (0,1,2,3)", .dirty = 1, .ntri = 4, .nquad = 3, .nvert = 6,
     .w = 0xA1B2C3D4, .fog = 0x00050000, .col = 0x00123456,
     .v = {{0, 0, 0, 1, 0x007800A0}, {100, 0, 0, 1, 0x00780104}, {0, 100, 0, 1, 0x00DC00A0}, {0, 0, 0x10}, {100, 0, 0x10}, {0, 100, 0x10}},
     .tri = {{{0x0101, 0x0202, 0x0303, 0x0404}, {0, 1, 2, 0}, 1, 0x60}, {{0x1111, 0x1212, 0x1313, 0x1414}, {0, 2, 1, 0}, 0, 0},
             {{0x2121, 0x2222, 0x2323, 0x2424}, {3, 4, 5, 0}, 1, 0x66}, {{0x3131, 0x3232, 0x3333, 0x3434}, {0, 1, 2, 0}, 1, 0x60}},
     .quad = {{{0x4141, 0x4242, 0x4343, 0x4444}, {0, 1, 2, 3}, 1, 0x82}, {{0x5151, 0x5252, 0x5353, 0x5454}, {0, 2, 1, 3}, 0, 0}, {{0x6161, 0x6262, 0x6363, 0x6464}, {0, 1, 2, 3}, 1, 0x82}}},
    {.name = "the same on a clean table (top bytes 0)", .dirty = 0, .ntri = 4, .nquad = 3, .nvert = 6, .w = 0xA1B2C3D4, .fog = 0x00050000, .col = 0x00123456,
     .v = {{0, 0, 0, 1, 0x007800A0}, {100, 0, 0, 1, 0x00780104}, {0, 100, 0, 1, 0x00DC00A0}, {0, 0, 0x10}, {100, 0, 0x10}, {0, 100, 0x10}},
     .tri = {{{0x0101, 0x0202, 0x0303, 0x0404}, {0, 1, 2, 0}, 1, 0x60}, {{0x1111, 0x1212, 0x1313, 0x1414}, {0, 2, 1, 0}, 0, 0},
             {{0x2121, 0x2222, 0x2323, 0x2424}, {3, 4, 5, 0}, 1, 0x66}, {{0x3131, 0x3232, 0x3333, 0x3434}, {0, 1, 2, 0}, 1, 0x60}},
     .quad = {{{0x4141, 0x4242, 0x4343, 0x4444}, {0, 1, 2, 3}, 1, 0x82}, {{0x5151, 0x5252, 0x5353, 0x5454}, {0, 2, 1, 3}, 0, 0}, {{0x6161, 0x6262, 0x6363, 0x6464}, {0, 1, 2, 3}, 1, 0x82}}},
    {.name = "nvert 4: the second group still covers vertices 3..5; texture words with every bit pattern, w 0xFFFF0000, fog 0x00070000", .dirty = 1, .ntri = 1, .nquad = 1, .nvert = 4,
     .w = 0xFFFF0000, .fog = 0x00070000, .col = 0x00FFFFFF,
     .v = {{0, 0, 0, 1, 0x007800A0}, {100, 0, 0, 1, 0x00780104}, {0, 100, 0, 1, 0x00DC00A0}, {0, 0, 0x10}, {100, 0, 0x10}, {0, 100, 0x10}},
     .tri = {{{0xFFFF, 0x8001, 0x7FFE, 0xCAFE}, {3, 4, 5, 0}, 1, 0x66}}, .quad = {{{0x0001, 0xFFFE, 0x8000, 0x7FFF}, {2, 1, 0, 5}, 0, 0}}},
    {.name = "collinear (NCLIP 0) and mirrored faces are culled; vertex group 2 is (0,0) (100,0) (200,0)", .dirty = 1, .ntri = 2, .nquad = 1, .nvert = 9, .w = 0x00010002, .fog = 0, .col = 0x00010203,
     .v = {{0, 0, 0, 1, 0x007800A0}, {100, 0, 0, 1, 0x00780104}, {0, 100, 0, 1, 0x00DC00A0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0, 1, 0x007800A0}, {100, 0, 0, 1, 0x00780104}, {200, 0, 0, 1, 0x00780168}},
     .tri = {{{1, 2, 3, 4}, {6, 7, 8, 0}, 0, 0}, {{5, 6, 7, 8}, {0, 2, 1, 0}, 0, 0}}, .quad = {{{9, 10, 11, 12}, {6, 7, 8, 2}, 0, 0}}},
    {.name = "count 0 vertices: no RTPT, the faces read the scratch tables as they are (all zero: culled)", .dirty = 1, .ntri = 1, .nquad = 1, .nvert = 0, .w = 0x11112222, .fog = 0x00050000, .col = 0x00112233,
     .tri = {{{1, 2, 3, 4}, {0, 1, 2, 0}, 0, 0}}, .quad = {{{5, 6, 7, 8}, {0, 1, 2, 3}, 0, 0}}},
    {.name = "no faces: only the vertex groups (depth 0x110 group at slot-free)", .dirty = 0, .nvert = 6, .w = 0, .fog = 0, .col = 0,
     .v = {{0, 0, 0, 1, 0x007800A0}, {100, 0, 0, 1, 0x00780104}, {0, 100, 0, 1, 0x00DC00A0}, {-50, 20, 0x10}, {70, -30, 0x20}, {10, 10, 0x30}}},
};

static void put_vertex(u32 i, s32 x, s32 y, s32 z) {
    u8 *v = ps1ram + VTX + i * 8;

    lt_wr(v, 0, ((u32)(u16)y << 16) | (u16)x);
    lt_wr(v, 4, (u32)(u16)z);
}
static void put_rec(u32 list, u32 i, const Rc *r) {
    u8 *p = ps1ram + list + i * 12;

    lt_wr(p, 0, r->tex[0] | ((u32)r->tex[1] << 16));
    lt_wr(p, 4, r->tex[2] | ((u32)r->tex[3] << 16));
    lt_wr(p, 8, r->idx[0] | ((u32)r->idx[1] << 8) | ((u32)r->idx[2] << 16) | ((u32)r->idx[3] << 24));
}
static void put_head(u32 ntri, u32 nquad, u32 nvert, u32 w) {
    u8 *h = ps1ram + HEAD;

    lt_wr(h, 0, ntri | (nquad << 8) | (nvert << 16));
    lt_wr(h, 4, PS1_KSEG0_BASE + TRIL);
    lt_wr(h, 8, PS1_KSEG0_BASE + QUADL);
    lt_wr(h, 12, w);
    lt_wr(h, 16, PS1_KSEG0_BASE + VTX);
}

/* the memory and GTE of a row: the window, the tables, the head; a random GTE start with the test's own control registers */
static void setup(const Row *r) {
    u32 i;

    lt_scene(r->dirty);
    memset(ps1ram + AUX, 0xB7, AUX_LEN);
    for (i = 0; i < 12; i++)
        put_vertex(i, r->v[i].x, r->v[i].y, r->v[i].z);
    for (i = 0; i < r->ntri; i++)
        put_rec(TRIL, i, &r->tri[i]);
    for (i = 0; i < r->nquad; i++)
        put_rec(QUADL, i, &r->quad[i]);
    put_head(r->ntri, r->nquad, r->nvert, r->w);
    lt_wr(g_scratch, 0xE4, r->col);
    lt_wr(g_scratch, 0xE0, r->fog);
    mt_gte_start();
    lt_gte(0x100, 0x100, 160, 120);
}

/* the literal image of a row: built from its numbers and the closed-form GTE, never from the C or the model */
static void build(const Row *r, const RtImg *before, RtImg *w, int old) {
    RtSpec s;
    u32 i, j, used = 0;

    *w = *before;
    rt_sp_load(&s, before->gte);
    for (i = 0; r->nvert != 0 && i < r->nvert; i += 3) {
        for (j = 0; j < 3; j++)
            mt_sp_rtp(&s.m, (int)j, r->v[i + j].x, r->v[i + j].y, r->v[i + j].z);
        for (j = 0; j < 3; j++) {
            u32 xyw = mt_xyw(s.m.sx[j], s.m.sy[j]);

            if (r->v[i + j].lit && r->v[i + j].xyw != xyw) {
                fprintf(stderr, "%s: vertex %u: the hand-derived screen word 0x%08X disagrees with the closed form 0x%08X\n", r->name, i + j, r->v[i + j].xyw, xyw);
                rt_fail++;
            }
            rt_w32(w, RT_SP | (0x100 + 4 * (i + j)), xyw);
            rt_w16(w, RT_SP | (0x300 + 2 * (i + j)), (u32)s.m.sz[1 + j]);
        }
    }
    for (i = 0; i < (u32)r->ntri + r->nquad; i++) {
        int quad = i >= r->ntri;
        const Rc *c = quad ? &r->quad[i - r->ntri] : &r->tri[i];
        u32 a = c->idx[0], b = c->idx[1], cc = c->idx[2], d = c->idx[3];
        u32 sa = rt_r32(w, RT_SP | (0x100 + 4 * a)), sb = rt_r32(w, RT_SP | (0x100 + 4 * b)), sc = rt_r32(w, RT_SP | (0x100 + 4 * cc));
        u32 prim = LT_PRIM + used, slotw;
        s32 nc;

        rt_sp_sxy(&s, 0, sa);
        rt_sp_sxy(&s, 2, sc);
        rt_sp_sxy(&s, 1, sb);
        nc = mt_sp_nclip(&s.m);
        if ((nc > 0) != (c->drawn != 0)) {
            fprintf(stderr, "%s: face %u: the hand-derived winding (drawn %d) disagrees with the closed form (NCLIP %d)\n", r->name, i, c->drawn, (int)nc);
            rt_fail++;
        }
        if (nc <= 0)
            continue;
        rt_w32(w, RT_SP | 0x70, PS1_KSEG0_BASE + prim + (quad ? 0x28u : 0x20u));
        rt_w32(w, prim + 8, sa);
        rt_w32(w, prim + 0x10, sb);
        rt_w32(w, prim + 0x18, sc);
        if (quad)
            rt_w32(w, prim + 0x20, rt_r32(w, RT_SP | (0x100 + 4 * d)));
        rt_sp_sz(&s, quad ? 0 : 1, rt_r16(w, RT_SP | (0x300 + 2 * a)));
        rt_sp_sz(&s, quad ? 1 : 2, rt_r16(w, RT_SP | (0x300 + 2 * b)));
        rt_sp_sz(&s, quad ? 2 : 3, rt_r16(w, RT_SP | (0x300 + 2 * cc)));
        if (quad) {
            rt_sp_sz(&s, 3, rt_r16(w, RT_SP | (0x300 + 2 * d)));
            mt_sp_avsz(&s.m, 1);
        } else {
            mt_sp_avsz(&s.m, 0);
        }
        if ((u32)s.m.otz >> 1 != c->slot) {
            fprintf(stderr, "%s: face %u: the hand-derived slot 0x%X disagrees with the closed form 0x%X\n", r->name, i, c->slot, (u32)s.m.otz >> 1);
            rt_fail++;
        }
        used += quad ? 0x28u : 0x20u;
        if (c->slot >= 0x800)
            continue;
        slotw = lt_slotoff(c->slot);
        rt_apply_link(w, slotw, prim, prim, quad ? 9 : 7, old);
        rt_w32(w, prim + 4, r->col | (quad ? 0x2C000000u : 0x24000000u));
        rt_w32(w, prim + 0xC, (r->w & 0xFFFF0000u) | c->tex[0] | r->fog);
        rt_w32(w, prim + 0x14, (r->w << 16) | c->tex[1] | 0x200000u);
        rt_w32(w, prim + 0x1C, c->tex[2]);
        if (quad)
            rt_w32(w, prim + 0x24, c->tex[3]);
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
    for (i = 0; i < (u32)r->ntri; i++)
        links += r->tri[i].drawn != 0 && r->tri[i].slot < 0x800;
    for (i = 0; i < (u32)r->nquad; i++)
        links += r->quad[i].drawn != 0 && r->quad[i].slot < 0x800;
    FT_CHECK(rt_run(&test, r->name, &want, r->dirty, (int)links) == 1);
    FT_CHECK(links == 0 || r->dirty == 0 || rt_diff(&want, &want_old) != NULL); /* the builder's old-form image differs on a dirty row with a link */
    FT_CHECK(rt_fail == 0);
}

/* ---- random scenes ---- */
typedef struct {
    u32 cases, drawn, culled, quads, tris, nv0, dirty, rot;
} Counts;

static void sweep_scene(Counts *ct) {
    u32 i, nvert, ntri, nquad, nidx;
    int dirty = (int)(mt_rng() % 2);
    s32 trz = mt_rnd(0x100, 0x200), h = mt_rnd(0x100, 0x200);

    lt_scene(dirty);
    if (!dirty)
        for (i = 0; i < LT_OTW; i++) /* a mix: some slots with a top byte, most without */
            if (mt_rng() % 5 == 0)
                lt_wr(ps1ram, LT_WIN + i * 4, (mt_rng() & 0x3F000000u) | (0x00200000u + i * 4u));
    for (i = 0; i < 0x40; i++) { /* the tables as the last scene left them: plausible screen words and depths */
        lt_wr(g_scratch, 0x100 + 4 * i, mt_xyw(mt_rnd(-200, 200), mt_rnd(-200, 200)));
        mt_wr16(g_scratch, 0x300 + 2 * i, (u32)mt_rnd(0, 0x7FFF));
    }
    memset(ps1ram + AUX, 0xB7, AUX_LEN);
    nvert = mt_rng() % 8 == 0 ? 0 : (u32)mt_rnd(1, 12);
    ntri = (u32)mt_rnd(0, 6);
    nquad = (u32)mt_rnd(0, 6);
    nidx = nvert != 0 && mt_rng() % 6 != 0 ? ((nvert + 2) / 3) * 3 : 0x40; /* indices inside the projected groups, or anywhere in the table window */
    for (i = 0; i < 12; i++)
        put_vertex(i, mt_rnd(-0x180, 0x180), mt_rnd(-0x180, 0x180), mt_rnd(-0x40, 0x3000));
    for (i = 0; i < 6; i++) {
        Rc c;
        u32 k;

        memset(&c, 0, sizeof(c));
        for (k = 0; k < 4; k++) {
            c.tex[k] = (u16)mt_rng();
            c.idx[k] = (u8)(mt_rng() % nidx);
        }
        put_rec(TRIL, i, &c);
        for (k = 0; k < 4; k++) {
            c.tex[k] = (u16)mt_rng();
            c.idx[k] = (u8)(mt_rng() % nidx);
        }
        put_rec(QUADL, i, &c);
    }
    put_head(ntri, nquad, nvert, mt_rng());
    lt_wr(g_scratch, 0xE4, mt_rng() & 0x00FFFFFFu);
    lt_wr(g_scratch, 0xE0, mt_rng() % 2 ? 0 : mt_rng() & 0x00070000u);
    mt_gte_start();
    lt_gte((u32)trz, (u32)h, (u32)mt_rnd(-0x40, 0x100), (u32)mt_rnd(-0x40, 0x100));
    pc_gte_ctc2(29, (u32)mt_rnd(0x100, 0x400));
    pc_gte_ctc2(30, (u32)mt_rnd(0x100, 0x300));
    if (mt_rng() % 3 == 0) {
        pc_gte_ctc2(0, ((u32)mt_rnd(0xF00, 0x1100) & 0xFFFFu) | ((u32)mt_rnd(-0x100, 0x100) << 16));
        pc_gte_ctc2(1, ((u32)mt_rnd(-0x100, 0x100) & 0xFFFFu) | ((u32)mt_rnd(-0x100, 0x100) << 16));
        pc_gte_ctc2(2, ((u32)mt_rnd(0xF00, 0x1100) & 0xFFFFu) | ((u32)mt_rnd(-0x100, 0x100) << 16));
        pc_gte_ctc2(3, ((u32)mt_rnd(-0x100, 0x100) & 0xFFFFu) | ((u32)mt_rnd(-0x100, 0x100) << 16));
        pc_gte_ctc2(4, (u32)mt_rnd(0xF00, 0x1100));
        ct->rot++;
    }
    ct->dirty += (u32)dirty;
    ct->nv0 += nvert == 0;
}

void functest_Model_draw_block_bounded(void) {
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
    FT_CHECK(ct.cases > 2400 && ct.nv0 > 150 && ct.dirty > 1000 && ct.rot > 700);
    FT_CHECK(rt_oob_count < 600);
}
