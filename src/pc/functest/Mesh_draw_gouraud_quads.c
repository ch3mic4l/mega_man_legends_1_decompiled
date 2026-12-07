/* DATA-OK: test fixtures, not game data. The hex literals are hand-derived record offsets, screen words, depths and masks of the truth table. */
/* Equivalence test of `Mesh_draw_gouraud_quads` (FAKEMATCH(ps1-split)) (src/main/game_800203A8.c): queues the Gouraud quads of one mesh into an ordering table; the sibling of
 * Mesh_draw_gouraud_tris (same header, vertex table and scratchpad words; see src/pc/functest/Mesh_draw_gouraud_tris.c and meshtest.h). Stage rung of `build/pc/fncov/default.json`,
 * the callee of `Player_draw_mesh_parts`.
 *
 * From the original asm, read instruction by instruction (Mesh_draw_gouraud_quads.s of the matching build's split), the differences to the triangle function:
 *   - the count is the header's byte +1, the list the word +8; a record is two primitives of 0x28 bytes (one per buffer) then the index word (+0x50): bytes 0..2 index
 *     the vertex table as before, byte 3 indexes the fourth vertex;
 *   - after the three vertices' RTPT and a positive NCLIP, the three screen words are stored at the primitive's +8, +0x10, +0x18, then the fourth vertex goes through
 *     RTPS (the depth FIFO shifts once: SZ0..SZ3 = the four depths), its screen word is stored at +0x20 and AVSZ4 gives the depth; the length in the tag is 9;
 *   - the first colour word is the word at scratchpad 0xE4 with 0x08000000 or'ed in.
 * As for the triangles, the first record's RTPT happens before the count is looked at.
 *
 * Expectations: the literal rows below (identity rotation, translation 0, H = 0x400, ZSF3 = ZSF4 = 0x400: a vertex at depth 0x400 has its screen position equal to its
 * x, y, and the depth of four equal depths is 0x400; the fourth vertex at depth 0x800 changes it to 0x500 by hand), each against the complete expected image (the lists
 * and the ordering table by the row's numbers, every other byte as it was, the 64 GTE registers from the closed-form specification `mt_spec_gte` of meshtest.h: the
 * RTPS of the fourth vertex, AVSZ4, the FIFOs and mirrors), and `mt_model` (meshtest.h) on the same snapshotted input, then the C, memory and all 64 GTE registers
 * compared; a collateral-store control as in Mesh_draw_gouraud_tris.c. Random scenes with counters asserted. */
#include "meshtest.h"

#define Z4 0x400
static const MtFx fixtures[] = {
    {.name = "one visible quad (0,0) (0x100,0) (0,0x100) (0x100,0x100) at depth 0x400: z = 0x400, buffer 0",
     .nrec = 1, .nlist = 1, .buf = 0, .bias = 0x100, .fog = 0x00050000, .col = 0x30445566, .old_rgb1 = 0x5A7C3E21, .ot_top = 0,
     .vx = {{0, {0, 0, Z4}}, {1, {0x100, 0, Z4}}, {2, {0, 0x100, Z4}}, {3, {0x100, 0x100, Z4}}}, .nvx = 4,
     .rec = {{.idx = 0x03020100, .drawn = 1, .xy = {0x00000000, 0x00000100, 0x01000000, 0x01000100}, .otz = 0x400}}},
    {.name = "back-facing first three (NCLIP negative): nothing written", .nrec = 1, .nlist = 1, .buf = 0, .bias = 0x100, .fog = 0x00050000, .col = 0x30445566, .old_rgb1 = 0x5A7C3E21,
     .vx = {{0, {0, 0, Z4}}, {1, {0x100, 0, Z4}}, {2, {0, 0x100, Z4}}, {3, {0x100, 0x100, Z4}}}, .nvx = 4,
     .rec = {{.idx = 0x03010200, .drawn = 0}}},
    {.name = "degenerate (NCLIP 0): nothing written, buffer 1", .nrec = 1, .nlist = 1, .buf = 1, .bias = 0x100, .fog = 0, .col = 1, .old_rgb1 = 0x11111111,
     .vx = {{0, {0, 0, Z4}}, {1, {0x100, 0x100, Z4}}, {2, {0x200, 0x200, Z4}}, {3, {0, 0x100, Z4}}}, .nvx = 4,
     .rec = {{.idx = 0x03020100, .drawn = 0}}},
    {.name = "fourth vertex 0xFF at depth 0x800 (screen 0x100, 0x100): xy3 from RTPS, depth (3 * 0x400 + 0x800) / 4 = 0x500", .nrec = 1, .nlist = 1, .buf = 1, .bias = 0x200,
     .fog = 0x00030000, .col = 0x38000001, .old_rgb1 = 0xFFFFFFFF, .ot_top = 0,
     .vx = {{0, {0, 0, Z4}}, {1, {0x100, 0, Z4}}, {2, {0, 0x100, Z4}}, {0xFF, {0x200, 0x200, 0x800}}}, .nvx = 4,
     .rec = {{.idx = 0xFF020100, .drawn = 1, .xy = {0x00000000, 0x00000100, 0x01000000, 0x01000100}, .otz = 0x500}}},
    {.name = "fourth index byte 0 (the first vertex again): drawn, xy3 = xy0", .nrec = 1, .nlist = 1, .buf = 0, .bias = 0x100, .fog = 0x00070000, .col = 0x00123456, .old_rgb1 = 0,
     .vx = {{0, {0, 0, Z4}}, {1, {0x100, 0, Z4}}, {2, {0, 0x100, Z4}}}, .nvx = 3,
     .rec = {{.idx = 0x00020100, .drawn = 1, .xy = {0x00000000, 0x00000100, 0x01000000, 0x00000000}, .otz = 0x400}}},
    {.name = "count 0, list valid: only the first record's RTPT", .nrec = 0, .nlist = 1, .buf = 0, .bias = 0, .fog = 0, .col = 0, .old_rgb1 = 0,
     .vx = {{0, {0, 0, Z4}}}, .nvx = 1, .rec = {{.idx = 0x03020100}}},
    {.name = "count 0, list address 0: the RTPT reads the index word of low RAM 0x50", .nrec = 0, .list0 = 1, .nlist = 0, .buf = 1, .bias = 0, .fog = 0, .col = 0, .old_rgb1 = 0},
    {.name = "negative coordinates at depth 0x800: screen words halve, z = 0x800 * 4 / 4 ... (all four depths 0x800: 0x800)", .nrec = 1, .nlist = 1, .buf = 0, .bias = 0x300, .fog = 0x00010000,
     .col = 0x3000FFFF, .old_rgb1 = 0x00000000,
     .vx = {{0, {-0x100, -0x100, 0x800}}, {1, {0x100, -0x100, 0x800}}, {2, {-0x100, 0x100, 0x800}}, {3, {0x100, 0x100, 0x800}}}, .nvx = 4,
     .rec = {{.idx = 0x03020100, .drawn = 1, .xy = {0xFF80FF80, 0xFF800080, 0x0080FF80, 0x00800080}, .otz = 0x800}}},
    {.name = "old ordering-table entries with the top byte 0x18: the tag keeps it (| 0x09000000)", .nrec = 1, .nlist = 1, .buf = 1, .bias = 0x100,
     .fog = 0x00030000, .col = 0x30123456, .old_rgb1 = 0xFFFFFFFF, .ot_top = 0x18,
     .vx = {{0, {0, 0, Z4}}, {1, {0x100, 0, Z4}}, {2, {0, 0x100, Z4}}, {3, {0x100, 0x100, Z4}}}, .nvx = 4,
     .rec = {{.idx = 0x03020100, .drawn = 1, .xy = {0x00000000, 0x00000100, 0x01000000, 0x01000100}, .otz = 0x400}}},
    {.name = "six records in buffer 1: the sixth is reached (stride 0x54 six times)", .nrec = 6, .nlist = 6, .buf = 1, .bias = 0x180, .fog = 0, .col = 0x3000AAAA, .old_rgb1 = 0,
     .vx = {{0, {0, 0, Z4}}, {1, {0x100, 0, Z4}}, {2, {0, 0x100, Z4}}, {3, {0x100, 0x100, Z4}}}, .nvx = 4,
     .rec = {{.idx = 0x03020100, .drawn = 1, .xy = {0, 0x100, 0x01000000, 0x01000100}, .otz = 0x400},
             {.idx = 0x03020100, .drawn = 1, .xy = {0, 0x100, 0x01000000, 0x01000100}, .otz = 0x400},
             {.idx = 0x03020100, .drawn = 1, .xy = {0, 0x100, 0x01000000, 0x01000100}, .otz = 0x400},
             {.idx = 0x03020100, .drawn = 1, .xy = {0, 0x100, 0x01000000, 0x01000100}, .otz = 0x400},
             {.idx = 0x03020100, .drawn = 1, .xy = {0, 0x100, 0x01000000, 0x01000100}, .otz = 0x400},
             {.idx = 0x03020100, .drawn = 1, .xy = {0, 0x100, 0x01000000, 0x01000100}, .otz = 0x400}}},
    {.name = "a visible, a back-facing and a visible record in buffer 0", .nrec = 3, .nlist = 3, .buf = 0, .bias = 0x100, .fog = 0x00020000, .col = 0x30FEDCBA, .old_rgb1 = 0x12345678,
     .vx = {{0, {0, 0, Z4}}, {1, {0x100, 0, Z4}}, {2, {0, 0x100, Z4}}, {3, {0x100, 0x100, Z4}}}, .nvx = 4,
     .rec = {{.idx = 0x03020100, .drawn = 1, .xy = {0, 0x100, 0x01000000, 0x01000100}, .otz = 0x400},
             {.idx = 0x03010200, .drawn = 0},
             {.idx = 0x03020100, .drawn = 1, .xy = {0, 0x100, 0x01000000, 0x01000100}, .otz = 0x400}}},
};

/* The function takes the header untyped (it reads it as words); the shared harness passes a MeshHdr. */
static void quads_entry(MeshHdr *mesh, u32 *ot, u32 *verts) {
    Mesh_draw_gouraud_quads(mesh, ot, verts);
}

void functest_Mesh_draw_gouraud_quads(void) {
    static MtImg saved;
    static MtCounts ct;
    unsigned i;

    mt_grab(&saved);
    for (i = 0; i < sizeof(fixtures) / sizeof(fixtures[0]); i++)
        mt_fixture(4, quads_entry, fixtures[i].name, &fixtures[i]);
    FT_CHECK(mt_fx_fail == 0);
    for (i = 0; i < 3000; i++)
        mt_random(4, quads_entry, &ct);
    FT_CHECK(ct.drawn > 1000 && ct.back > 1000 && ct.n0 > 200 && ct.list0 > 50 && ct.buf1 > 800 && ct.rec > 5000);
    FT_CHECK(ct.oob_skipped < 300);
    mt_put(&saved);
}
