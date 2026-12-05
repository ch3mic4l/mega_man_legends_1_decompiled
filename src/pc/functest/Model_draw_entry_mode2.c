/* DATA-OK: test fixtures, not game data. The hex literals are hand-derived layout offsets, depths, slot numbers, face bytes and tag lengths of the rows. */
/* Link-path test of the FAKEMATCH(frame-pad) `Model_draw_entry_mode2` (FUNCTIONAL until m7-fablepass9; src/main/game_800203A8.c), pattern T of the ptrorder audit: draws the quad faces of one 8-byte entry of the tile map
 * (a colour list word and a face list word with the face count in its top byte) as 0x28-byte POLY_FT4 primitives from the write pointer at scratchpad 0x70, linked into the
 * ordering table at scratchpad 0x3C at slot depth / 8, or (a chained face, flag bit 28) right after the previous head primitive.
 *
 * From the original asm (Model_draw_entry_mode2.s of the matching build's split): a face is a flag word and three words of byte offsets (x, y subtracted, z); RTPT of the first three
 * corners and RTPS of the fourth; NCLIP of the first three screen points: zero drops the face, a positive one is a front face, a negative one a back face, which is kept
 * (as a dark colour, at the depth of its farthest corner) when the word at scratchpad 0x1C0 is less than its nearest depth and flag bit 24 is clear (bit 25 until m7-lane6big7: rows "back face, bit 24 / 25"), and bit 30 would
 * make either facing count. The depth of an ordinary face is (far + the mean of the four) / 2. A face with a small area (NCLIP <= 0x200) goes to the drawing step. The two links
 * of that step are the asm's whole-word pairs: in the slot case `lw v0, [slot]; or v0, s7, v0; sw v0, 0(prim); and v0, prim, s6; sw v0, 0(slot)` (s7 = 9 << 24, s6 = 0xFFFFFF),
 * in the chained case the same with the head primitive's tag word in place of the slot and `or v0, v0, s7` on the stored head word, so the head keeps length 9.
 *
 * Expectations (by construction, the C is never called to derive them): the GTE is set by the test to the identity rotation, the translation (0, 0, 0x100) and the
 * projection distance 0x100 with the screen offset (160, 120); every corner's z offset is 0 so every depth is 0x100 + the cell's z (scratchpad 0x144: 0 and 0x40), the
 * depth of the face the same, the slot depth / 8 (0x20 and 0x28); the face bytes make corners (0,-16), (16,-16), (0,0), (16,0) (a front face: NCLIP of the first three is
 * +256 times the projection's scale, near 256, under 0x200 only for a scale at most 2, which the distance 0x100 at the depth 0x100 gives) and, with the second and the third
 * corner exchanged, a back face (-256). The links as `lt_apply_asm` (linktest.h), against the whole ordering table and every primitive's tag word, including the chained head's;
 * the scenes have a non-zero top byte in each slot (the old `setlen` / `addPrim` form leaves another image, asserted) and one scene is clean; a stray byte in a copy of the result
 * must be rejected. This is a link-path test, not the stage21 full-image fixture of the other five renderers (rendtest.h): it checks the ordering table, the named tag words, the write
 * pointer and the fill behind the last primitive. The head1test.h asm-prefix model also compares whole images for first chained
 * NCLIP/screen/depth culls and both trap boundaries (draw load through address 1; split slot 1 at scratch 0x13C), including every
 * scratchpad byte, primitive coordinates and all 64 GTE registers. NOT covered on the ordinary drawn faces: the other words of the primitives and the colour / fog words, the paths through the tint
 * test and the size test, the 3 x 3 split path (a face with an area over 0x200), which calls Model_split_quad (FUNCTIONAL C in src/main/game_800203A8.c, with its own pc_functest
 * test, Model_split_quad.c; its own link is the bit-field `addPrims`, which is what its asm does: `and 0xFF000000`, `and 0xFFFFFF`, `or`), general screen/depth cull cases and GTE state outside the named head-1 rows. There is no complete
 * assembly model of ordinary drawn faces. Hand mutation of the C under test (restoring `setlen` / `addPrim` at the slot site) that this test fails is listed in the commit. */
#include "head1test.h"

#include "psyq/libgpu.h"

void Model_draw_entry_mode2(u8 *arg0);

#define ENTRY 0x00153000u /* the two entries, 8 bytes each */
#define FACES 0x00153100u /* the face lists: 16 bytes a face */
#define COLS 0x00153300u  /* the colour lists */

static void put_face(u32 off, u32 fl, const u8 a[4], const u8 b[4], const u8 c[4]) {
    u8 *r = ps1ram + off;

    lt_wr(r, 0, fl);
    /* PS1-layout: a face record image: flags word +0, three 4-byte corner/uv words at +4, +8, +12 */
    memcpy(r + 4, a, 4);
    memcpy(r + 8, b, 4);
    memcpy(r + 12, c, 4);
}

/* corners (0,-16), (16,-16), (0,0), (16,0): bytes x, y (subtracted), z */
static const u8 FRONT_A[4] = {0, 16, 0, 16}, FRONT_B[4] = {16, 0, 0, 0}, FRONT_C[4] = {0, 16, 0, 0};
/* corners (0,-16), (0,0), (16,-16), (16,0): the second and third exchanged, a back face */
static const u8 BACK_A[4] = {0, 16, 0, 0}, BACK_B[4] = {0, 0, 16, 16}, BACK_C[4] = {0, 16, 0, 0};

static void put_entry(u32 i, u32 faces_off, u32 nfaces) {
    u8 *e = ps1ram + ENTRY + i * 8;

    lt_wr(e, 0, COLS & PSX_TAG_ADDR_MASK);
    lt_wr(e, 4, (nfaces << 24) | (faces_off & PSX_TAG_ADDR_MASK));
}

static void scene(int dirty) {
    int i;

    lt_scene(dirty);
    lt_gte(0x100, 0x100, 160, 120);
    for (i = 0; i < 0x40; i++)
        ps1ram[COLS + i] = 0x30 + i;
    lt_wr(g_scratch, 0x1C8, 0x00450000u | 0x3EF4u); /* the clut / tpage word */
    lt_wr(g_scratch, 0x1C0, 0);
    memset(g_scratch + 0x100, 0, 0x20);
}

static void row(const char *what, int dirty) {
    u8 before[LT_WIN_LEN];
    LtLink l[4];
    int n = 0;
    LtLink chained;

    scene(dirty);
    /* entry 0: a front face, a back face, then a chained front face; entry 1: one front face one cell deeper */
    put_face(FACES + 0x00, 0x00000000, FRONT_A, FRONT_B, FRONT_C);
    put_face(FACES + 0x10, 0x00000000, BACK_A, BACK_B, BACK_C);
    put_face(FACES + 0x20, 0x10000000, FRONT_A, FRONT_B, FRONT_C);
    put_face(FACES + 0x40, 0x00000000, FRONT_A, FRONT_B, FRONT_C);
    put_entry(0, FACES, 3);
    put_entry(1, FACES + 0x40, 1);
    memcpy(before, ps1ram + LT_WIN, LT_WIN_LEN);
    l[n++] = LT_LINK(lt_slotoff(0x20), LT_PRIM + 0x00, 9);
    l[n++] = LT_LINK(lt_slotoff(0x20), LT_PRIM + 0x28, 9); /* the back face, linked at its far depth; the second sees the first's cleared top byte */
    chained = LT_LINK(LT_PRIM + 0x28, LT_PRIM + 0x50, 9); /* after the head, which is the previous primitive */
    chained.newtop = 9;
    l[n++] = chained;
    l[n++] = LT_LINK(lt_slotoff(0x28), LT_PRIM + 0x78, 9);
    Model_draw_entry_mode2(ps1ram + ENTRY);
    lt_wr(g_scratch, 0x144, 0x40); /* the next cell's origin z */
    Model_draw_entry_mode2(ps1ram + ENTRY + 8);
    lt_check(what, before, dirty, l, n, 0xA0, 1);
}

/* the back face again, flagged: bit 24 drops it (the asm's `sll v0, s1, 7; bltz` after the 0x1C0 test), so the head is lost and the chained face after it
 * is skipped before anything is written; bit 25 (an earlier C's test) is only a colour-code bit and keeps the face as in row() */
static void row_flag(const char *what, u32 backfl, int dropped) {
    u8 before[LT_WIN_LEN];
    LtLink l[4];
    int n = 0;
    LtLink chained;

    scene(1);
    put_face(FACES + 0x00, 0x00000000, FRONT_A, FRONT_B, FRONT_C);
    put_face(FACES + 0x10, backfl, BACK_A, BACK_B, BACK_C);
    put_face(FACES + 0x20, 0x10000000, FRONT_A, FRONT_B, FRONT_C);
    put_face(FACES + 0x40, 0x00000000, FRONT_A, FRONT_B, FRONT_C);
    put_entry(0, FACES, 3);
    put_entry(1, FACES + 0x40, 1);
    memcpy(before, ps1ram + LT_WIN, LT_WIN_LEN);
    l[n++] = LT_LINK(lt_slotoff(0x20), LT_PRIM + 0x00, 9);
    if (dropped) {
        l[n++] = LT_LINK(lt_slotoff(0x28), LT_PRIM + 0x28, 9); /* entry 1's face takes the next primitive */
    } else {
        l[n++] = LT_LINK(lt_slotoff(0x20), LT_PRIM + 0x28, 9);
        chained = LT_LINK(LT_PRIM + 0x28, LT_PRIM + 0x50, 9);
        chained.newtop = 9;
        l[n++] = chained;
        l[n++] = LT_LINK(lt_slotoff(0x28), LT_PRIM + 0x78, 9);
    }
    Model_draw_entry_mode2(ps1ram + ENTRY);
    lt_wr(g_scratch, 0x144, 0x40);
    Model_draw_entry_mode2(ps1ram + ENTRY + 8);
    lt_check(what, before, 1, l, n, dropped ? 0x50 : 0xA0, 1);
}

void functest_Model_draw_entry_mode2(void) {
    h1_rows(Model_draw_entry_mode2, 0);
    row("dirty", 1);
    row("clean", 0);
    row_flag("back face, bit 24", 0x01000000, 1);
    row_flag("back face, bit 25", 0x02000000, 0);
}
