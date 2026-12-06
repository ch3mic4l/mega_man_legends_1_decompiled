/* DATA-OK: test fixtures, not game data. The hex literals are hand-derived layout offsets, scratchpad offsets, screen words, depths and tag lengths of the rows. */
/* Equivalence test of `Tile_split_quad` (MATCHING since m7-fableswarm1) (src/main/game_800203A8.c; m7-card-t9v): the second half of the subdividing tile draw. Tile_faces (Tile_draw_subdivided) leaves a
 * quad in scratchpad (the corners' halfwords at 0x1A0, 8 bytes each; their screen words at 0x150..0x15C; the uv bytes at 0x180..0x187; the colour word at 0x144; the clut / tpage /
 * fog words at 0x1C0 / 0x1C4 / 0x138; the ordering-table slot, or the head primitive of the chain, at the address in 0x178; the write pointer at 0x70) and this function draws it as a
 * 3 x 3 grid. Stage21 fixture rule (rendtest.h): complete images, literal rows, the asm model, random sweeps, controls.
 *
 * The asm (Tile_split_quad.s, a handwritten function), read instruction by instruction and transcribed as `model()`:
 *   - the word at 0x140 = the word at 0x144 with bit 27 cleared; the corner halfwords are loaded signed (V0 0x1A0, V1 0x1A8, V2 0x1B0, V3 0x1B8, x / y / z each);
 *   - three midpoints go to the stack as (x, y, z) halfword triples at 0, 8, 0x10: M01 = (V0 + V1) >> 1, M02 = (V0 + V2) >> 1, M13 = (V3 + V1) >> 1 (sums of the signed halfwords, an
 *     arithmetic shift); LWC2 0..5 from them, RTPT; the second set at 0 and 8 is built (C = (M02 + M13) >> 1 at 0, M23 = (V3 + V2) >> 1 at 8; the triple at 0x10 stays M13), and
 *     the three screen words of the first RTPT go to 0x160 (SXY0 = M01), 0x164 (SXY1 = M02), 0x16C (SXY2 = M13); LWC2 0..5, RTPT of (C, M23, M13);
 *   - the uv bytes (unsigned) at 0x180 u0, 0x181 v0, 0x182 u1, 0x183 v1, 0x184 u2, 0x185 v2, 0x186 u3, 0x187 v3 make the new ones: 0x188 / 0x189 M01 = (0 + 1) >> 1, 0x18A / 0x18B
 *     M02 = (0 + 2) >> 1, 0x18E / 0x18F M13 = (1 + 3) >> 1, 0x190 / 0x191 M23 = (2 + 3) >> 1, and the centre 0x18C = (M01.u + M23.u) >> 1 but 0x18D = (M02.v + M13.v) >> 1 (the two
 *     are not the same pair); then SXY0 (C) goes to 0x168 and SXY1 (M23) to 0x170;
 *   - the clut-and-fog word t7 = (the word at 0x1C0) | (the word at 0x138) is read; four POLY_FT4 (0x28 bytes, the index list at 0x1D0, four bytes a quad) from the write pointer
 *     at 0x70: the pointer moves first (+0x28), then the tag = (the next primitive's address & 0xFFFFFF) | 9 << 24, the words +8 / +0x10 / +0x18 / +0x20 the screen words at
 *     0x150 + 4 * index, +4 the word at 0x144, +0xC the halfword at 0x180 + 2 * index | t7, +0x14 the second one | the word at 0x1C4, +0x1C and +0x24 the third and fourth (alone);
 *   - up to four POLY_FT3 (0x20 bytes, the list at 0x1E0, three bytes a triangle): SXY0 / SXY2 / SXY1 are written with the screen words of the first / third / second index, NCLIP;
 *     MAC0 not above zero (zero included) skips the triangle, else the pointer moves (+0x20), the tag = (next & 0xFFFFFF) | 7 << 24, +8 / +0x10 / +0x18 the screen words, +4 the word
 *     at 0x140, +0xC the halfword | t7, +0x14 the second | the word at 0x1C4, +0x1C the third alone;
 *   - the chain's end is fixed up: the last drawn primitive (a triangle, else the fourth quad) keeps its top byte and takes the 24-bit link of the word at the address in 0x178; then
 *     that word (re-read from 0x178 after the first store) keeps its top byte and takes the link of the first quad (the fourth quad's address - 0x78); the return value is the
 *     fourth quad's address as the write pointer held it (KSEG0 or KSEG1 spelling).
 *
 * Expectations. (1) The literal rows: the GTE is set by the test (identity camera, H 0x100, screen offset (160, 120)), so a point at depth 0x100 has the screen word (160 + x, 120 + y);
 * the rows' own numbers make the whole expected image through the closed-form GTE of meshtest.h / rendtest.h: the snapshot plus every word the function stores (the five screen words,
 * the ten uv bytes, 0x140, the primitives, the two link words, 0x70, the return cell) and all 64 GTE registers. The numbers that can be derived by hand (the screen words, the uv
 * bytes, which triangles are drawn) are cross-checked against the closed form. (2) `model()`: model and C must agree on the whole image on the rows and on 3,000 random scenes,
 * and nothing outside the regions changes. The return value is stored by both runs in a test-owned cell that is part of every image. Controls: the collateral store, the
 * whole-word link form (the fix-ups as a whole-word store: only a row whose link word has a top byte tells it apart), and one deleted store, command or changed width / shift /
 * test per field (49 mutations, each caught by a literal row); one more (the two fix-ups swapped) that only a scene whose link word is the last primitive itself shows. */
#include "rendtest.h"
#include "wraps.h"

#include "gamehelpers.h"
#include "psyq/libgpu.h"
#include "gte_state.h"

#include <stdint.h>
#include <stdlib.h>

#define RETW 0x00153000u /* the test's own cell for the return value */
#define SPAD_LEN 0x400u
#define A24 ((1u << 24) - 1) /* the address bits of a tag word */
#define HI8 (~A24)
#define KSEG1 0xA0000000u
#define WP0 (PS1_KSEG0_BASE + LT_PRIM)
#define SLOT0 (PS1_KSEG0_BASE + LT_WIN + 0x80u) /* the ordering-table slot 0x20 */

static const RtReg regs[] = {
    {"window", LT_WIN, LT_WIN_LEN},
    {"return cell", RETW, 4},
    {"scratchpad", RT_SP, SPAD_LEN},
};

enum {
    M_OLD = RT_MUT_OLD, M_S140, M_RTPT1, M_S160, M_S164, M_S16C, M_RTPT2, M_U88, M_U89, M_U8A, M_U8B, M_U8C, M_U8D, M_U8E, M_U8F, M_U90, M_U91, M_S168, M_S170,
    M_QT, M_Q8, M_Q10, M_Q18, M_Q20, M_Q4, M_QC, M_Q14, M_Q1C, M_Q24, M_WPQ,
    M_NCLIP, M_ZERO, M_TT, M_T8, M_T10, M_T18, M_T4, M_TC, M_T14, M_T1C, M_WPT,
    M_TAIL, M_SLOT, M_RET,
    M_LB, M_LHU, M_UVC, M_T4_144, M_OLDTRI,
    M_LIT_END, /* the mutations above are caught by a literal row; the one below by a random scene */
    M_SWAP = M_LIT_END, M_NMUT
};
static const char *const mut_names[] = {"",
    "whole-word fix-ups", "0x140", "RTPT 1", "0x160", "0x164", "0x16C", "RTPT 2", "0x188", "0x189", "0x18A", "0x18B", "0x18C", "0x18D", "0x18E", "0x18F", "0x190", "0x191", "0x168", "0x170",
    "quad tag", "quad +8", "quad +0x10", "quad +0x18", "quad +0x20", "quad +4", "quad +0xC", "quad +0x14", "quad +0x1C", "quad +0x24", "write pointer (quad)",
    "NCLIP", "zero area drawn", "tri tag", "tri +8", "tri +0x10", "tri +0x18", "tri +4", "tri +0xC", "tri +0x14", "tri +0x1C", "write pointer (tri)",
    "tail link", "slot link", "return value",
    "uv bytes signed", "corner halfwords unsigned", "centre uv from the other pair", "tri colour from 0x144", "tri tag top byte 9",
    "fix-ups swapped"};
#define ST(k) (rt_mut != (k))

static struct {
    u32 scenes, tris_drawn, tris_culled, alias_slot, head_slot, ksegs;
} cov;

/* ---- the asm, transcribed ---- */
static u8 stk[0x20]; /* the stack frame's words 0..0x15 (0xEE in the bytes the asm never stores) */

static void stk16(u32 off, s32 v) {
    u16 h = (u16)v;

    memcpy(stk + off, &h, 2);
}
static s32 sh1(s32 v) { /* sra 1 (the logical shift would differ only above bit 15, which no store keeps) */
    return v >> 1;
}

static void model(void) {
    s32 a0, a1, a2, a3, t0, t1, t2, t3, t4, t5, v0, v1;
    u32 w144, t7, ret, tail, first, k, i0, i1, i2, i3, p, a, b, c, w178, wv, last;
#define H(off) (rt_mut == M_LHU ? (s32)sr16(off) : (s32)(s16)sr16(off))
#define UVB(off) (rt_mut == M_LB ? (s32)(s8)g_scratch[off] : (s32)g_scratch[off])

    memset(stk, 0xEE, sizeof(stk));
    w144 = sr32(0x144);
    a1 = H(0x1A0);
    t0 = H(0x1A8);
    a0 = H(0x1A2);
    a3 = H(0x1AA);
    a2 = H(0x1AC);
    t5 = H(0x1B0);
    t4 = H(0x1B2);
    t3 = H(0x1B4);
    t2 = H(0x1B8);
    t1 = H(0x1BA);
    if (ST(M_S140))
        sw32(0x140, w144 & 0xF7FFFFFFu);
    stk16(0, sh1(a1 + t0));
    stk16(2, sh1(a0 + a3));
    a1 = sh1(a1 + t5);
    stk16(8, a1);
    a0 = sh1(a0 + t4);
    stk16(0xA, a0);
    t0 = sh1(t2 + t0);
    stk16(0x10, t0);
    a3 = sh1(t1 + a3);
    stk16(0x12, a3);
    v1 = H(0x1A4);
    v0 = sh1(v1 + a2);
    stk16(4, v0);
    v1 = sh1(v1 + t3);
    stk16(0xC, v1);
    v0 = H(0x1BC);
    a2 = sh1(v0 + a2);
    stk16(0x14, a2);
    for (k = 0; k < 6; k++)
        pc_gte_lwc2(k, stk + (k / 2) * 8 + (k & 1) * 4);
    if (ST(M_RTPT1))
        pc_gte_cmd(RT_RTPT);
    stk16(0, sh1(a1 + t0));
    stk16(2, sh1(a0 + a3));
    stk16(4, sh1(v1 + a2));
    stk16(8, sh1(t2 + t5));
    stk16(0xA, sh1(t1 + t4));
    stk16(0xC, sh1(v0 + t3));
    if (ST(M_S160))
        s_swc2(12, 0x160);
    if (ST(M_S164))
        s_swc2(13, 0x164);
    if (ST(M_S16C))
        s_swc2(14, 0x16C);
    for (k = 0; k < 6; k++)
        pc_gte_lwc2(k, stk + (k / 2) * 8 + (k & 1) * 4);
    if (ST(M_RTPT2))
        pc_gte_cmd(RT_RTPT);
    {
        s32 u0 = UVB(0x180), v0b = UVB(0x181), u1 = UVB(0x182), v1b = UVB(0x183), u2 = UVB(0x184), v2b = UVB(0x185), u3 = UVB(0x186), v3b = UVB(0x187);
        s32 m01u = sh1(u0 + u1), m01v = sh1(v0b + v1b), m02u = sh1(u0 + u2), m02v = sh1(v0b + v2b);
        s32 m13u = sh1(u1 + u3), m13v = sh1(v1b + v3b), m23u = sh1(u2 + u3), m23v = sh1(v2b + v3b);
        s32 cu = sh1(m01u + m23u), cv = sh1(m02v + m13v);

        if (rt_mut == M_UVC) {
            cu = sh1(m02u + m13u);
            cv = sh1(m01v + m23v);
        }
        if (ST(M_U89))
            g_scratch[0x189] = (u8)m01v;
        if (ST(M_U88))
            g_scratch[0x188] = (u8)m01u;
        if (ST(M_U8A))
            g_scratch[0x18A] = (u8)m02u;
        if (ST(M_U8E))
            g_scratch[0x18E] = (u8)m13u;
        if (ST(M_U90))
            g_scratch[0x190] = (u8)m23u;
        if (ST(M_U8C))
            g_scratch[0x18C] = (u8)cu;
        if (ST(M_U8B))
            g_scratch[0x18B] = (u8)m02v;
        if (ST(M_U8F))
            g_scratch[0x18F] = (u8)m13v;
        if (ST(M_U91))
            g_scratch[0x191] = (u8)m23v;
        if (ST(M_U8D))
            g_scratch[0x18D] = (u8)cv;
    }
    if (ST(M_S168))
        s_swc2(12, 0x168);
    if (ST(M_S170))
        s_swc2(13, 0x170);
    t7 = sr32(0x1C0) | sr32(0x138);
    if (!rt_prim_ok(sr32(0x70), 0x120)) {
        rt_oob = 1;
        return;
    }
    first = last = 0;
    for (k = 0; k < 4; k++) {
        i0 = g_scratch[0x1D0 + 4 * k];
        i1 = g_scratch[0x1D1 + 4 * k];
        i2 = g_scratch[0x1D2 + 4 * k];
        i3 = g_scratch[0x1D3 + 4 * k];
        if (i0 > 0x5F || i1 > 0x5F || i2 > 0x5F || i3 > 0x5F) {
            rt_oob = 1;
            return;
        }
        p = sr32(0x70);
        last = p;
        if (k == 0)
            first = p;
        if (ST(M_WPQ))
            sw32(0x70, p + 0x28);
        if (ST(M_QT))
            mw32(p, ((p + 0x28) & A24) | 0x09000000u);
        if (ST(M_Q8))
            mw32(p + 8, sr32(0x150 + 4 * i0));
        if (ST(M_Q10))
            mw32(p + 0x10, sr32(0x150 + 4 * i1));
        if (ST(M_Q18))
            mw32(p + 0x18, sr32(0x150 + 4 * i2));
        if (ST(M_Q20))
            mw32(p + 0x20, sr32(0x150 + 4 * i3));
        if (ST(M_Q4))
            mw32(p + 4, sr32(0x144));
        if (ST(M_QC))
            mw32(p + 0xC, sr16(0x180 + 2 * i0) | t7);
        if (ST(M_Q14))
            mw32(p + 0x14, sr16(0x180 + 2 * i1) | sr32(0x1C4));
        if (ST(M_Q1C))
            mw32(p + 0x1C, sr16(0x180 + 2 * i2));
        if (ST(M_Q24))
            mw32(p + 0x24, sr16(0x180 + 2 * i3));
    }
    tail = last;
    for (k = 0; k < 4; k++) {
        s32 mac;

        i0 = g_scratch[0x1E0 + 3 * k];
        i1 = g_scratch[0x1E1 + 3 * k];
        i2 = g_scratch[0x1E2 + 3 * k];
        if (i0 > 0x5F || i1 > 0x5F || i2 > 0x5F) {
            rt_oob = 1;
            return;
        }
        a = sr32(0x150 + 4 * i0);
        b = sr32(0x150 + 4 * i1);
        c = sr32(0x150 + 4 * i2);
        pc_gte_mtc2(12, a);
        pc_gte_mtc2(14, c);
        pc_gte_mtc2(13, b);
        if (ST(M_NCLIP))
            pc_gte_cmd(RT_NCLIP);
        mac = (s32)l_swc2(24);
        if (mac > 0 || (rt_mut == M_ZERO && mac == 0)) {
            p = sr32(0x70);
            if (!rt_prim_ok(p, 0x20)) {
                rt_oob = 1;
                return;
            }
            tail = p;
            if (ST(M_WPT))
                sw32(0x70, p + 0x20);
            if (ST(M_TT))
                mw32(p, ((p + 0x20) & A24) | (rt_mut == M_OLDTRI ? 0x09000000u : 0x07000000u));
            if (ST(M_T8))
                mw32(p + 8, a);
            if (ST(M_T10))
                mw32(p + 0x10, b);
            if (ST(M_T18))
                mw32(p + 0x18, c);
            if (ST(M_T4))
                mw32(p + 4, rt_mut == M_T4_144 ? sr32(0x144) : sr32(0x140));
            if (ST(M_TC))
                mw32(p + 0xC, sr16(0x180 + 2 * i0) | t7);
            if (ST(M_T14))
                mw32(p + 0x14, sr16(0x180 + 2 * i1) | sr32(0x1C4));
            if (ST(M_T1C))
                mw32(p + 0x1C, sr16(0x180 + 2 * i2));
        }
    }
    w178 = sr32(0x178);
    if (!rt_slot_ok(w178) && !rt_prim_ok(w178, 4)) {
        rt_oob = 1;
        return;
    }
    if (rt_mut == M_SWAP) { /* the second fix-up first */
        wv = mr32(w178);
        mw32(w178, (wv & HI8) | ((first) & A24));
        v1 = (s32)mr32(tail);
        v0 = (s32)mr32(w178);
        mw32(tail, ((u32)v1 & HI8) | ((u32)v0 & A24));
    } else if (rt_mut == M_OLD) { /* the whole-word form: the tag takes the old word whole, the slot becomes the link alone */
        mw32(tail, (mr32(tail) & HI8) | mr32(w178));
        mw32(sr32(0x178), first & A24);
    } else {
        v1 = (s32)mr32(tail);
        v0 = (s32)mr32(w178);
        if (ST(M_TAIL))
            mw32(tail, ((u32)v1 & HI8) | ((u32)v0 & A24));
        wv = mr32(sr32(0x178));
        if (ST(M_SLOT))
            mw32(sr32(0x178), (wv & HI8) | ((last - 0x78) & A24));
    }
    ret = ST(M_RET) ? last : 0;
    mw32(RETW, ret);
#undef H
#undef UVB
}
static void run_c(void) {
    mw32(RETW, Tile_split_quad());
}
static const RtTest test = {model, run_c, M_LIT_END - 1};

/* ---- the rows ---- */
typedef struct {
    const char *name;
    int dirty;              /* the ordering-table slots carry a top byte */
    s16 x[4], y[4], z[4];   /* the corners V0..V3 */
    u8 u[4], v[4];          /* their uv bytes */
    u32 csxy[4];            /* their screen words (inputs: Tile_faces left them at 0x150..0x15C) */
    u32 col, clut, page, fog;
    u8 qi[16], ti[12];
    u32 wp;                 /* the write pointer (0: the start of the primitive buffer) */
    u32 slot;               /* the word 0x178: an ordering-table slot's or a head primitive's address (0: slot 0x20) */
    u32 head_tag;           /* a head primitive's tag word (written at `slot` when not 0) */
    int draw[4];            /* by hand: triangle k is drawn */
    u32 hand_sxy[5];        /* by hand: the screen words of M01, M02, C, M13, M23 (0: not derived) */
    s16 hand_uv[10];        /* by hand: u, v of M01, M02, C, M13, M23 (-1: not derived) */
} Row;

#define Q4 {0, 4, 5, 6, 4, 1, 6, 7, 5, 6, 2, 8, 6, 7, 8, 3}
#define C16 {-16, 16, -16, 16}, {-16, -16, 16, 16}, {0x100, 0x100, 0x100, 0x100}
#define CS16 {0x00680090u, 0x006800B0u, 0x00880090u, 0x008800B0u}
#define H16 {0x006800A0u, 0x00780090u, 0x007800A0u, 0x007800B0u, 0x008800A0u}
#define UV1 {0x00, 0x40, 0x00, 0x40}, {0x00, 0x00, 0x40, 0x40}
#define HUV1 {0x20, 0x00, 0x00, 0x20, 0x20, 0x20, 0x40, 0x20, 0x20, 0x40}
#define NOUV {-1, -1, -1, -1, -1, -1, -1, -1, -1, -1}
#define COL 0x2C112233u
#define CLUT 0x12300000u
#define PAGE 0x00340000u
#define FOG 0x00040000u
/* all four triangles (V0 M01 M02), (M01 V1 M13), (M02 M23 V2), (C V3 M23) face front (NCLIP +256 each at the screen words of H16) */
#define TFRONT {0, 4, 5, 4, 1, 7, 5, 8, 2, 6, 3, 8}
static const Row rows[] = {
    {.name = "plain: the grid at depth 0x100, four quads and four front triangles, dirty table", .dirty = 1, C16, UV1, CS16, COL, CLUT, PAGE, FOG, Q4, TFRONT, .draw = {1, 1, 1, 1},
     .hand_sxy = H16, .hand_uv = HUV1},
    {.name = "clean table, a back triangle first and third: two drawn after each other", .dirty = 0, C16, UV1, CS16, COL, CLUT, PAGE, FOG, Q4, {0, 5, 4, 4, 1, 7, 5, 2, 8, 6, 3, 8},
     .draw = {0, 1, 0, 1}, .hand_sxy = H16, .hand_uv = HUV1},
    {.name = "all four triangles back: the fourth quad ends the chain", .dirty = 1, C16, UV1, CS16, COL, CLUT, PAGE, FOG, Q4, {0, 5, 4, 4, 7, 1, 5, 2, 8, 6, 8, 3},
     .draw = {0, 0, 0, 0}, .hand_sxy = H16, .hand_uv = HUV1},
    {.name = "only the last triangle drawn", .dirty = 1, C16, UV1, CS16, COL, CLUT, PAGE, FOG, Q4, {0, 5, 4, 4, 7, 1, 5, 2, 8, 6, 3, 8}, .draw = {0, 0, 0, 1}, .hand_sxy = H16, .hand_uv = HUV1},
    {.name = "zero area (two equal indices, three equal): culled, the boundary of > 0", .dirty = 1, C16, UV1, CS16, COL, CLUT, PAGE, FOG, Q4, {0, 0, 4, 4, 4, 4, 6, 6, 6, 0, 4, 5},
     .draw = {0, 0, 0, 1}, .hand_sxy = H16, .hand_uv = HUV1},
    {.name = "a head primitive at the address of 0x178 (a chained face): its top byte stays, its link becomes the first quad", .dirty = 0, C16, UV1, CS16, COL, CLUT, PAGE, FOG, Q4, TFRONT,
     .wp = WP0 + 0x100, .slot = WP0 + 0x40, .head_tag = 0x09ABCDEFu, .draw = {1, 1, 1, 1}, .hand_sxy = H16, .hand_uv = HUV1},
    {.name = "odd and negative sums (floor shifts), uv with the centre from different pairs", .dirty = 1, .x = {-15, 16, -16, 15}, .y = {-15, -16, 15, 16}, .z = {0x100, 0x100, 0x100, 0x100},
     .u = {1, 0, 1, 2}, .v = {0, 2, 1, 1}, .csxy = {0x00690091u, 0x006800B0u, 0x00870090u, 0x008800AFu}, .col = COL, .clut = CLUT, .page = PAGE, .fog = FOG, .qi = Q4, .ti = TFRONT,
     .draw = {1, 1, 1, 1}, .hand_sxy = {0x006800A0u, 0x00780090u, 0x0078009Fu, 0x007800AFu, 0x0087009Fu}, .hand_uv = {0, 1, 1, 0, 0, 0, 1, 1, 1, 1}},
    {.name = "uv bytes 0x80 and above are unsigned, clean table", .dirty = 0, C16, .u = {0xF0, 0x10, 0x81, 0x7F}, .v = {0x80, 0xFF, 0x20, 0xE0}, CS16, COL, CLUT, PAGE, FOG, Q4, TFRONT,
     .draw = {1, 1, 1, 1}, .hand_sxy = H16, .hand_uv = {0x80, 0xBF, 0xB8, 0x50, 0x80, 0x9F, 0x47, 0xEF, 0x80, 0x80}},
    {.name = "the write pointer and the slot in KSEG1 spelling", .dirty = 1, C16, UV1, CS16, COL, CLUT, PAGE, FOG, Q4, TFRONT, .wp = KSEG1 + LT_PRIM + 0x20, .slot = KSEG1 + LT_WIN + 0x100,
     .draw = {1, 1, 1, 1}, .hand_sxy = H16, .hand_uv = HUV1},
    {.name = "colour word without bit 27 (a POLY_FT3 colour equal to the quad's), shuffled indices", .dirty = 1, C16, UV1, CS16, .col = 0x24A0B0C0u, CLUT, PAGE, FOG,
     .qi = {3, 2, 1, 0, 8, 7, 6, 5, 0, 0, 0, 0, 6, 6, 6, 6}, .ti = {1, 2, 3, 8, 7, 6, 4, 4, 4, 5, 6, 7}, .draw = {-1, -1, -1, -1}, .hand_sxy = H16, .hand_uv = HUV1},
};

static void put_row(const Row *r) {
    u32 i, wp = r->wp ? r->wp : WP0, slot = r->slot ? r->slot : SLOT0;

    lt_scene(r->dirty);
    memset(ps1ram + RETW, 0xB7, 4);
    for (i = 0; i < 0x18; i++)
        g_scratch[0x188 + i] = 0xCC; /* the bytes the function writes: a value it has to change */
    for (i = 0; i < 4; i++) {
        mt_wr16(g_scratch, 0x1A0 + 8 * i, (u32)(u16)r->x[i]);
        mt_wr16(g_scratch, 0x1A2 + 8 * i, (u32)(u16)r->y[i]);
        mt_wr16(g_scratch, 0x1A4 + 8 * i, (u32)(u16)r->z[i]);
        g_scratch[0x180 + 2 * i] = r->u[i];
        g_scratch[0x181 + 2 * i] = r->v[i];
        lt_wr(g_scratch, 0x150 + 4 * i, r->csxy[i]);
    }
    lt_wr(g_scratch, 0x144, r->col);
    lt_wr(g_scratch, 0x1C0, r->clut);
    lt_wr(g_scratch, 0x1C4, r->page);
    lt_wr(g_scratch, 0x138, r->fog);
    memcpy(g_scratch + 0x1D0, r->qi, 16);
    memcpy(g_scratch + 0x1E0, r->ti, 12);
    lt_wr(g_scratch, 0x70, wp);
    lt_wr(g_scratch, 0x178, slot);
    if (r->head_tag)
        lt_wr(ps1ram, slot & 0x1FFFFFu, r->head_tag);
    mt_gte_start();
    lt_gte(0, 0x100, 160, 120);
}

/* the literal image of a row, from its numbers and the closed-form GTE; `old` is the whole-word form of the two fix-ups */
static void build(const Row *r, const RtImg *before, RtImg *w, int old) {
    RtSpec s;
    s32 X[9], Y[9], Z[9];
    u32 sxy[9], k, wp = r->wp ? r->wp : WP0, slot = r->slot ? r->slot : SLOT0, t7, prim, first, tail, ndrawn = 0, nq = 4, uvb[18];
    u32 pbase = wp & 0x1FFFFFu;

    *w = *before;
    rt_sp_load(&s, before->gte);
    for (k = 0; k < 4; k++) {
        X[k] = r->x[k];
        Y[k] = r->y[k];
        Z[k] = r->z[k];
        sxy[k] = r->csxy[k];
    }
#define MID(d, a, b) X[d] = (X[a] + X[b]) >> 1, Y[d] = (Y[a] + Y[b]) >> 1, Z[d] = (Z[a] + Z[b]) >> 1
    MID(4, 0, 1);
    MID(5, 0, 2);
    MID(7, 3, 1);
    MID(8, 3, 2);
    MID(6, 5, 7);
#undef MID
    /* RTPT 1: M01, M02, M13; RTPT 2: C, M23, M13 */
    mt_sp_rtp(&s.m, 0, X[4], Y[4], Z[4]);
    mt_sp_rtp(&s.m, 1, X[5], Y[5], Z[5]);
    mt_sp_rtp(&s.m, 2, X[7], Y[7], Z[7]);
    sxy[4] = mt_xyw(s.m.sx[0], s.m.sy[0]);
    sxy[5] = mt_xyw(s.m.sx[1], s.m.sy[1]);
    sxy[7] = mt_xyw(s.m.sx[2], s.m.sy[2]);
    mt_sp_rtp(&s.m, 0, X[6], Y[6], Z[6]);
    mt_sp_rtp(&s.m, 1, X[8], Y[8], Z[8]);
    mt_sp_rtp(&s.m, 2, X[7], Y[7], Z[7]);
    sxy[6] = mt_xyw(s.m.sx[0], s.m.sy[0]);
    sxy[8] = mt_xyw(s.m.sx[1], s.m.sy[1]);
    if (mt_xyw(s.m.sx[2], s.m.sy[2]) != sxy[7]) {
        fprintf(stderr, "%s: M13 projects to two different words\n", r->name);
        rt_fail++;
    }
    for (k = 0; k < 5; k++) /* the hand order M01, M02, C, M13, M23 is the points 4..8 */
        if (r->hand_sxy[k] != 0 && r->hand_sxy[k] != sxy[4 + k]) {
            fprintf(stderr, "%s: the hand-derived screen word %u 0x%08X disagrees with the closed form 0x%08X\n", r->name, k, r->hand_sxy[k], sxy[4 + k]);
            rt_fail++;
        }
    rt_w32(w, RT_SP | 0x160, sxy[4]);
    rt_w32(w, RT_SP | 0x164, sxy[5]);
    rt_w32(w, RT_SP | 0x16C, sxy[7]);
    rt_w32(w, RT_SP | 0x168, sxy[6]);
    rt_w32(w, RT_SP | 0x170, sxy[8]);
    /* the uv bytes: the pair (u, v) of the points 0..3 then M01, M02, C, M13, M23 at 0x180 + 2 * point */
    for (k = 0; k < 4; k++) {
        uvb[2 * k] = r->u[k];
        uvb[2 * k + 1] = r->v[k];
    }
#define UVM(d, a, b) uvb[2 * (d)] = (uvb[2 * (a)] + uvb[2 * (b)]) >> 1, uvb[2 * (d) + 1] = (uvb[2 * (a) + 1] + uvb[2 * (b) + 1]) >> 1
    UVM(4, 0, 1);
    UVM(5, 0, 2);
    UVM(7, 1, 3);
    UVM(8, 2, 3);
#undef UVM
    uvb[12] = (uvb[8] + uvb[16]) >> 1; /* C.u from M01 and M23 */
    uvb[13] = (uvb[11] + uvb[15]) >> 1; /* C.v from M02 and M13 */
    for (k = 0; k < 10; k++) {
        if (r->hand_uv[k] >= 0 && (u32)r->hand_uv[k] != uvb[8 + k]) {
            fprintf(stderr, "%s: the hand-derived uv byte %u 0x%02X disagrees with the closed form 0x%02X\n", r->name, k, (u32)r->hand_uv[k], uvb[8 + k]);
            rt_fail++;
        }
        rt_w8(w, RT_SP | (0x188 + k), uvb[8 + k]);
    }
    rt_w32(w, RT_SP | 0x140, r->col & 0xF7FFFFFFu);
    t7 = r->clut | r->fog;
    prim = pbase;
    first = prim;
    for (k = 0; k < nq; k++) {
        const u8 *q = r->qi + 4 * k;
        u32 p = prim + 0x28 * k;

        rt_w32(w, p, ((p + 0x28) & A24) | 0x09000000u);
        /* PS1-layout: a POLY_FT4 image (xy +8/+0x10/+0x18/+0x20, uv words +0xC..+0x24); q[0..3] index the quad's four points */
        rt_w32(w, p + 8, sxy[q[0]]);
        rt_w32(w, p + 0x10, sxy[q[1]]);
        rt_w32(w, p + 0x18, sxy[q[2]]);
        rt_w32(w, p + 0x20, sxy[q[3]]);
        rt_w32(w, p + 4, r->col);
        rt_w32(w, p + 0xC, (u32)uvb[2 * q[0]] | ((u32)uvb[2 * q[0] + 1] << 8) | t7);
        rt_w32(w, p + 0x14, (u32)uvb[2 * q[1]] | ((u32)uvb[2 * q[1] + 1] << 8) | r->page);
        rt_w32(w, p + 0x1C, (u32)uvb[2 * q[2]] | ((u32)uvb[2 * q[2] + 1] << 8));
        rt_w32(w, p + 0x24, (u32)uvb[2 * q[3]] | ((u32)uvb[2 * q[3] + 1] << 8));
    }
    tail = prim + 0x28 * 3;
    {
        u32 np = prim + 0x28 * 4;

        for (k = 0; k < 4; k++) {
            const u8 *t = r->ti + 3 * k;
            s32 mac;

            /* PS1-layout: t[0..2] index the triangle's three points */
            rt_sp_sxy(&s, 0, sxy[t[0]]);
            rt_sp_sxy(&s, 2, sxy[t[2]]);
            rt_sp_sxy(&s, 1, sxy[t[1]]);
            mac = mt_sp_nclip(&s.m);
            if (r->draw[k] >= 0 && (mac > 0) != (r->draw[k] != 0)) {
                fprintf(stderr, "%s: triangle %u: the hand-derived draw %d disagrees with the closed form (NCLIP %d)\n", r->name, k, r->draw[k], mac);
                rt_fail++;
            }
            if (mac > 0) {
                rt_w32(w, np, ((np + 0x20) & A24) | 0x07000000u);
                /* PS1-layout: a POLY_FT3 image (xy +8/+0x10/+0x18, uv words +0xC..+0x1C) */
                rt_w32(w, np + 8, sxy[t[0]]);
                rt_w32(w, np + 0x10, sxy[t[1]]);
                rt_w32(w, np + 0x18, sxy[t[2]]);
                rt_w32(w, np + 4, r->col & 0xF7FFFFFFu);
                rt_w32(w, np + 0xC, (u32)uvb[2 * t[0]] | ((u32)uvb[2 * t[0] + 1] << 8) | t7);
                rt_w32(w, np + 0x14, (u32)uvb[2 * t[1]] | ((u32)uvb[2 * t[1] + 1] << 8) | r->page);
                rt_w32(w, np + 0x1C, (u32)uvb[2 * t[2]] | ((u32)uvb[2 * t[2] + 1] << 8));
                tail = np;
                np += 0x20;
                ndrawn++;
            }
        }
        rt_w32(w, RT_SP | 0x70, wp + 0x28 * 4 + 0x20 * ndrawn);
    }
    {
        u32 tg = rt_r32(w, tail), sv = rt_r32(w, slot & 0x1FFFFFu);

        if (old) {
            rt_w32(w, tail, (tg & HI8) | sv);
            rt_w32(w, slot & 0x1FFFFFu, first & A24);
        } else {
            rt_w32(w, tail, (tg & HI8) | (sv & A24));
            sv = rt_r32(w, slot & 0x1FFFFFu);
            rt_w32(w, slot & 0x1FFFFFu, (sv & HI8) | (first & A24));
        }
    }
    rt_w32(w, RETW, wp + 0x28 * 3);
    rt_sp_regs(&s, w->gte);
    rt_sp_check(&s, r->name);
}

static void row_run(const Row *r) {
    static RtImg before, want, want_old;

    put_row(r);
    rt_grab(&before);
    build(r, &before, &want, 0);
    build(r, &before, &want_old, 1);
    FT_CHECK(rt_run(&test, r->name, &want, r->dirty || r->head_tag != 0, 1) == 1);
    FT_CHECK(!(r->dirty || r->head_tag != 0) || rt_diff(&want, &want_old) != NULL);
    FT_CHECK(rt_fail == 0);
}

/* ---- random scenes ---- */
/* The index lists hold 0..8 only, as Model_split_quad's test draws them: the game's lists at 0x1D0 / 0x1E0 are the constant table
 * D_80097C90 (largest byte 8), which Scene_draw_step copies there each frame just before Map_draw_tiles / Map_window_draw, and nothing
 * in that draw writes them (m7-f031chk1, MJS 261206-094513-ca4a61, 261206-100530-b4295d). An index past 8 leaves the C's TileSplitWork
 * arrays (UB there); the asm would read further into the scratchpad. */
static u32 pick_index(void) {
    return (u32)mt_rnd(0, 8);
}
static void sweep_scene(void) {
    u32 i, wp = LT_PRIM + 4u * (u32)mt_rnd(0, (int)((LT_PRIM_LEN - 0x120u) / 4u)), slot;
    int dirty = (int)(mt_rng() % 2), kseg1 = mt_rng() % 5 == 0;

    lt_scene(dirty);
    if (!dirty)
        for (i = 0; i < LT_OTW; i++)
            if (mt_rng() % 5 == 0)
                lt_wr(ps1ram, LT_WIN + i * 4, (mt_rng() & 0x3F000000u) | (0x00200000u + i * 4u));
    memset(ps1ram + RETW, 0xB7, 4);
    for (i = 0; i < 0x18; i++)
        g_scratch[0x188 + i] = (u8)mt_rng();
    for (i = 0; i < 4; i++) {
        mt_wr16(g_scratch, 0x1A0 + 8 * i, (u32)mt_rnd(-70, 70));
        mt_wr16(g_scratch, 0x1A2 + 8 * i, (u32)mt_rnd(-70, 70));
        mt_wr16(g_scratch, 0x1A4 + 8 * i, (u32)mt_rnd(0x90, 0x300));
        g_scratch[0x180 + 2 * i] = (u8)mt_rng();
        g_scratch[0x181 + 2 * i] = (u8)mt_rng();
        lt_wr(g_scratch, 0x150 + 4 * i, ((u32)mt_rnd(0, 239) << 16) | (u32)mt_rnd(0, 319));
    }
    for (i = 0; i < 5; i++)
        lt_wr(g_scratch, 0x160 + 4 * i, mt_rng());
    lt_wr(g_scratch, 0x144, mt_rng());
    lt_wr(g_scratch, 0x1C0, mt_rng() & 0xFFFF0000u);
    lt_wr(g_scratch, 0x1C4, mt_rng() & 0xFFFF0000u);
    lt_wr(g_scratch, 0x138, mt_rng() & 0x00FF0000u);
    lt_wr(g_scratch, 0x140, mt_rng());
    for (i = 0; i < 16; i++)
        g_scratch[0x1D0 + i] = (u8)pick_index();
    for (i = 0; i < 12; i++)
        g_scratch[0x1E0 + i] = (u8)pick_index();
    {
        u32 sel = mt_rng() % 20;

        if (sel < 10) { /* an ordering-table slot */
            slot = PS1_KSEG0_BASE + LT_WIN + 4u * (u32)mt_rnd(0, LT_OTW - 1);
        } else if (sel < 13 && wp > LT_PRIM) { /* a head primitive before the write pointer */
            slot = PS1_KSEG0_BASE + LT_PRIM + 4u * (u32)mt_rnd(0, (int)((wp - LT_PRIM) / 4u) - 1);
            cov.head_slot++;
        } else if (sel < 16) { /* the first word of one of the primitives the function writes (the tail among them) */
            u32 pk = mt_rng() % 8;

            slot = PS1_KSEG0_BASE + wp + (pk < 4 ? 0x28u * pk : 0xA0u + 0x20u * (pk - 4));
            cov.alias_slot++;
        } else { /* any word of the written area */
            slot = PS1_KSEG0_BASE + wp + 4u * (u32)mt_rnd(0, 0x118 / 4);
            cov.alias_slot++;
        }
    }
    lt_wr(g_scratch, 0x70, kseg1 ? (wp | KSEG1) : (PS1_KSEG0_BASE + wp));
    if (kseg1)
        cov.ksegs++;
    lt_wr(g_scratch, 0x178, mt_rng() % 6 == 0 ? (slot & 0x1FFFFFu) | KSEG1 : slot);
    mt_gte_start();
    lt_gte((u32)mt_rnd(0, 0x40), (u32)mt_rnd(0x100, 0x200), (u32)mt_rnd(-40, 200), (u32)mt_rnd(-40, 160));
}

void functest_Tile_split_quad(void) {
    static char what[40];
    static RtImg b0, vm, tm;
    static u32 swcaught[M_NMUT];
    u32 i, cases = 0;
    int k;

    rt_use(regs, sizeof(regs) / sizeof(regs[0]));
    rt_reset_controls();
    rt_snap_outside();
    for (i = 0; i < sizeof(rows) / sizeof(rows[0]); i++)
        row_run(&rows[i]);
    rt_controls_done(&test, mut_names);
    FT_CHECK(rt_fail == 0);
    memset(&cov, 0, sizeof(cov));
    for (i = 0; i < 3000; i++) {
        snprintf(what, sizeof(what), "random scene %u", i);
        sweep_scene();
        rt_grab(&b0);
        if (rt_run(&test, what, NULL, 0, 0)) {
            cases++;
            rt_put(&b0);
            rt_mut = 0;
            rt_oob = 0;
            model();
            rt_grab(&vm);
            for (k = M_LIT_END; k < M_NMUT; k++) {
                rt_put(&b0);
                rt_mut = k;
                rt_oob = 0;
                model();
                rt_mut = 0;
                rt_grab(&tm);
                if (rt_diff(&tm, &vm) != NULL)
                    swcaught[k]++;
            }
            rt_put(&b0);
        }
    }
    if (getenv("FT_VERBOSE") != NULL)
        fprintf(stderr, "Tile_split_quad: %u scenes (%u dropped as out of region), slot in the written area %u, a head before the pointer %u, KSEG1 pointer %u; random-scene mutation caught: %u\n", cases, rt_oob_count,
                cov.alias_slot, cov.head_slot, cov.ksegs, swcaught[M_SWAP]);
    FT_CHECK(cases > 2000);
    FT_CHECK(cov.alias_slot > 300 && cov.head_slot > 100 && cov.ksegs > 300);
    for (k = M_LIT_END; k < M_NMUT; k++) {
        if (swcaught[k] == 0)
            fprintf(stderr, "the random-scene mutation \"%s\" changed no scene\n", mut_names[k]);
        FT_CHECK(swcaught[k] > 20);
    }
}
