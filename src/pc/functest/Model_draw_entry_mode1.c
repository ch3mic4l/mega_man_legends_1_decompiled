/* DATA-OK: test fixtures, not game data. The hex literals are hand-derived layout offsets, depths, slot numbers, face bytes, flag bits and tag words of the rows. */
/* Link-path test of the FUNCTIONAL `Model_draw_entry_mode1` (src/main/game_800203A8.c), Model_draw_entry_mode2's sibling for one pair of words of a model block: the same faces
 * (a flag word and three words of corner bytes), the same transform and depth, drawn as 0x28-byte POLY_FT4 primitives from the write pointer at scratchpad 0x70
 * into the ordering table at scratchpad 0x3C at slot depth / 8.
 *
 * From the original asm (Model_draw_entry_mode1.s of the matching build's split): NCLIP of the first three screen points not above zero is a back face, dropped unless
 * flag bit 30 (`sll v0, s1, 1; bgez` to the cull), which keeps it with the NCLIP negated; a dropped face clears the head (flag bit 28 clear). A chained face (bit 28)
 * is skipped while the head is 0 (`beqz s3`). The drawing step: a chained face stores the tag word 9 << 24 (`sw s6, 0(t1)`, s6 = 0x09000000), then the head's
 * 24-bit link into the tag's low 24 bits and the primitive into the head's low 24 bits (the bit-field pair: `and 0xFF000000`, `and 0xFFFFFF`, `or`), so the head
 * keeps its top byte; a face of the slot stores `9 << 24 | the slot's old word` as its tag (`or v0, s6, v0`) and then, with flag bit 24 (`sll v0, s1, 7; bgez`), stops
 * there: the slot becomes the head and the write pointer stays (the next primitive is built over this one); without it the slot takes the primitive's link alone
 * (`and v0, t1, t3`, t3 = 0xFFFFFF) and the primitive becomes the head. Bit 29 with bit 24 goes straight to the drawing step.
 *
 * Expectations (by construction, the C is never called to derive them), with the scene of Model_draw_entry_mode2's test: the GTE at the identity rotation, the
 * translation (0, 0, 0x100), the projection distance 0x100 and the screen offset (160, 120); every corner's z offset 0, so every depth is 0x100 + the cell's z
 * (scratchpad 0x144: 0 and 0x40) and the slot 0x20 or 0x28 (one back face has every z byte 16: depth 0x110, slot 0x22); the front face's NCLIP is +256 times the projection's scale (under 0x200: the face is drawn, no split)
 * and the back face's the negative. The words named below are computed from the window copied before the call; the whole ordering table, the named tag words,
 * the write pointer and the fill behind the last primitive built are compared; a stray byte in a copy of the result must be rejected. The first face of the second entry is chained with head 1; it reaches the draw load through address 1,
 * which the C safely skips after the tag store. The head1test.h model compares whole images for first chained NCLIP/depth culls
 * and the draw/split boundaries, including scratchpad, primitive coordinates and all GTE registers. NOT covered: the other words of
 * the primitives on drawn faces, the colour, fog and tint words, the size test's skew branch, the 3 x 3 split Model_split_quad
 * (a face with an area over 0x200), and the depth rules beyond the named rows. */
#include "head1test.h"

#include "psyq/libgpu.h"

void Model_draw_entry_mode1(u32 *pair);

#define ENTRY 0x00153000u /* the two pairs, 8 bytes each */
#define FACES 0x00153100u /* the face lists: 16 bytes a face */
#define COLS 0x00153300u  /* the colour lists */

#define F_BIT30 0x40000000u /* either facing counts */
#define F_BIT29 0x20000000u /* straight to the drawing step when near or with bit 24 */
#define F_CHAIN 0x10000000u /* chained after the head */
#define F_SLOT 0x01000000u  /* the slot becomes the head, no primitive */

static void put_face(u32 off, u32 fl, const u8 a[4], const u8 b[4], const u8 c[4]) {
    u8 *r = ps1ram + off;

    /* PS1-layout: the face record, the flag word at +0 and the three corner words at +4, +8, +12 */
    lt_wr(r, 0, fl);
    memcpy(r + 4, a, 4);
    memcpy(r + 8, b, 4);
    memcpy(r + 12, c, 4);
}

/* corners (0,-16), (16,-16), (0,0), (16,0): bytes x, y (subtracted), z */
static const u8 FRONT_A[4] = {0, 16, 0, 16}, FRONT_B[4] = {16, 0, 0, 0}, FRONT_C[4] = {0, 16, 0, 0};
/* corners (0,-16), (0,0), (16,-16), (16,0): the second and third exchanged, a back face */
static const u8 BACK_A[4] = {0, 16, 0, 0}, BACK_B[4] = {0, 0, 16, 16}, BACK_C[4] = {0, 16, 0, 0};
/* the same back face 16 deeper (every z byte 16): depth 0x110, slot 0x22, so a test of bit 30 the wrong way round (the plain back face drawn in its place) is seen */
static const u8 BACKZ_A[4] = {0, 16, 16, 0}, BACKZ_B[4] = {0, 16, 16, 16}, BACKZ_C[4] = {16, 16, 0, 16};

static void put_pair(u32 i, u32 faces_off, u32 nfaces) {
    u32 *e = (u32 *)(ps1ram + ENTRY + i * 8);

    e[0] = COLS & PSX_TAG_ADDR_MASK;
    e[1] = (nfaces << 24) | (faces_off & PSX_TAG_ADDR_MASK);
}

static void scene(int dirty) {
    int i;

    lt_scene(dirty);
    lt_gte(0x100, 0x100, 160, 120);
    for (i = 0; i < 0x40; i++)
        ps1ram[COLS + i] = 0x30 + i;
    lt_wr(g_scratch, 0x1C8, 0x00450000u | 0x3EF4u); /* the clut / tpage word */
    lt_wr(g_scratch, 0x1C0, 0);
}

/* the window after the call, the ordering table whole and the tag words `tags` (ps1ram offsets), against `want`; 0 when equal */
static int cmp(const char *what, const u8 *want, const u8 *got, const u32 *tags, int nt, int quiet) {
    u32 k;
    int i;

    for (k = 0; k < LT_OT_LEN; k += 4)
        if (lt_rd(want, k) != lt_rd(got, k)) {
            if (!quiet)
                fprintf(stderr, "%s: ordering-table slot 0x%X is 0x%08X, want 0x%08X\n", what, k / 4, lt_rd(got, k), lt_rd(want, k));
            return 1;
        }
    for (i = 0; i < nt; i++)
        if (lt_rd(want, tags[i] - LT_WIN) != lt_rd(got, tags[i] - LT_WIN)) {
            if (!quiet)
                fprintf(stderr, "%s: primitive 0x%X tag is 0x%08X, want 0x%08X\n", what, tags[i], lt_rd(got, tags[i] - LT_WIN),
                        lt_rd(want, tags[i] - LT_WIN));
            return 1;
        }
    return 0;
}

static void row(const char *what, int dirty) {
    u8 before[LT_WIN_LEN], want[LT_WIN_LEN], got[LT_WIN_LEN];
    const u32 s20 = lt_slotoff(0x20), s22 = lt_slotoff(0x22), s28 = lt_slotoff(0x28);
    const u32 p0 = LT_PRIM, p1 = LT_PRIM + 0x28, p2 = LT_PRIM + 0x50, p3 = LT_PRIM + 0x78, p4 = LT_PRIM + 0xA0;
    const u32 tags[] = {p0, p1, p2, p3, p4};
    u32 k, w;
    int tail_ok = 1;

    scene(dirty);
    /* pair 0: a front face, a back face (dropped: the head is cleared), a chained face (skipped), a back face with bit 30 (kept), a chained face after it */
    put_face(FACES + 0x00, 0, FRONT_A, FRONT_B, FRONT_C);
    put_face(FACES + 0x10, 0, BACK_A, BACK_B, BACK_C);
    put_face(FACES + 0x20, F_CHAIN, FRONT_A, FRONT_B, FRONT_C);
    put_face(FACES + 0x30, F_BIT30, BACKZ_A, BACKZ_B, BACKZ_C);
    put_face(FACES + 0x40, F_CHAIN, FRONT_A, FRONT_B, FRONT_C);
    /* pair 1 (one cell deeper): a chained face first (the unsafe draw load is skipped after its tag store), a face with bits 29 and 24 (the slot becomes the head), a chained face after the
     * slot, then a face with bit 24 alone (through the size test to the drawing step: its tag is built, the slot becomes the head again) */
    put_face(FACES + 0x80, F_CHAIN, FRONT_A, FRONT_B, FRONT_C);
    put_face(FACES + 0x90, F_BIT29 | F_SLOT, FRONT_A, FRONT_B, FRONT_C);
    put_face(FACES + 0xA0, F_CHAIN, FRONT_A, FRONT_B, FRONT_C);
    put_face(FACES + 0xB0, F_SLOT, FRONT_A, FRONT_B, FRONT_C);
    put_pair(0, FACES, 5);
    put_pair(1, FACES + 0x80, 4);
    memcpy(before, ps1ram + LT_WIN, LT_WIN_LEN);

    memcpy(want, before, LT_WIN_LEN);
    /* the front face: tag 9 << 24 | the slot's old word, the slot the link alone */
    lt_wr(want, p0 - LT_WIN, 0x09000000u | lt_rd(want, s20 - LT_WIN));
    lt_wr(want, s20 - LT_WIN, p0);
    /* the kept back face, 16 deeper: slot 0x22 */
    lt_wr(want, p1 - LT_WIN, 0x09000000u | lt_rd(want, s22 - LT_WIN));
    lt_wr(want, s22 - LT_WIN, p1);
    /* chained after p1: the tag 9 << 24 with p1's link, p1 keeps its top byte (9) and takes p2 */
    lt_wr(want, p2 - LT_WIN, 0x09000000u | (lt_rd(want, p1 - LT_WIN) & PSX_TAG_ADDR_MASK));
    lt_wr(want, p1 - LT_WIN, (lt_rd(want, p1 - LT_WIN) & ~PSX_TAG_ADDR_MASK) | p2);
    /* bits 29 + 24: the tag of p3 from slot 0x28, the slot unchanged and the head; the write pointer stays */
    lt_wr(want, p3 - LT_WIN, 0x09000000u | lt_rd(want, s28 - LT_WIN));
    /* chained after the slot, built over p3: the slot keeps its top byte */
    lt_wr(want, p3 - LT_WIN, 0x09000000u | (lt_rd(want, s28 - LT_WIN) & PSX_TAG_ADDR_MASK));
    lt_wr(want, s28 - LT_WIN, (lt_rd(want, s28 - LT_WIN) & ~PSX_TAG_ADDR_MASK) | p3);
    /* bit 24 alone: the tag of p4 from the slot's new word, nothing else */
    lt_wr(want, p4 - LT_WIN, 0x09000000u | lt_rd(want, s28 - LT_WIN));

    Model_draw_entry_mode1((u32 *)(ps1ram + ENTRY));
    lt_wr(g_scratch, 0x144, 0x40); /* the next cell's origin z */
    Model_draw_entry_mode1((u32 *)(ps1ram + ENTRY + 8));

    memcpy(got, ps1ram + LT_WIN, LT_WIN_LEN);
    FT_CHECK(cmp(what, want, got, tags, 5, 0) == 0);
    FT_CHECK(lt_rd(g_scratch, 0x70) == PS1_KSEG0_BASE + p4); /* four primitives drawn; the last face's is built at the pointer, not counted */
    for (k = p4 + 0x28 - LT_WIN; k < LT_WIN_LEN; k++)
        if (got[k] != LT_FILL)
            tail_ok = 0;
    FT_CHECK(tail_ok);
    /* the expectation is not the bit-field form everywhere: on a dirty table the slot face's tag carries the slot's top byte */
    w = lt_rd(want, p0 - LT_WIN);
    FT_CHECK(!dirty || (w >> 24) != 9);
    got[LT_OT_LEN / 2 + 1] ^= 0x5A; /* the collateral-store control */
    FT_CHECK(cmp(what, want, got, tags, 5, 1) != 0);
}

static void head1_draw(u8 *pair) {
    Model_draw_entry_mode1((u32 *)pair);
}

void functest_Model_draw_entry_mode1(void) {
    h1_rows(head1_draw, 1);
    row("dirty", 1);
    row("clean", 0);
}
