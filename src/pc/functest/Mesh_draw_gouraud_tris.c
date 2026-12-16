/* DATA-OK: test fixtures, not game data. The hex literals are hand-derived record offsets, screen words, depths and masks of the truth table. */
/* Equivalence test of `Mesh_draw_gouraud_tris` (src/main/game_800203A8.c): queues the Gouraud triangles of one mesh (a header of counts and three addresses, a
 * list of 0x44-byte records, a vertex table of 8-byte entries) into an ordering table. Stage rung of `build/pc/fncov/default.json`, the callee of `Player_draw_mesh_parts`.
 * The GTE is the PC's (`src/pc/gte`, tested by its own programs); the asm model and the C run the same commands through the same register interface.
 *
 * The expectation comes from the original asm, read instruction by instruction (Mesh_draw_gouraud_tris.s of the matching build's split):
 *   - the header's byte +0 is the count n, the word +4 the address of the record list L, the word at the third argument the vertex table V; a record is two
 *     primitives of 0x20 bytes (one per buffer, scratchpad byte 0 selects) then the index word (+0x40): bytes 0, 1 and 2 index V (8 bytes an entry), byte 3 is not used;
 *   - before the count is looked at, the first record's three vertices go through RTPT (also for a count of 0: the list address 0 reads low RAM on the console);
 *   - per record, in order: RTPT of its vertices, NCLIP; a result not above 0 skips the record; else the three screen words (SXY0..2) are stored at the primitive's
 *     +8, +0x10, +0x18, AVSZ3 gives the depth z; the primitive's +0xC loses its bits 16 to 18 and takes the fog word (scratchpad 0xE0); the ordering-table index
 *     is z - Draw_ot_bias; the primitive's tag word becomes the old entry's whole word | 0x07000000, the entry becomes the primitive's address (low 24 bits, the
 *     top byte cleared), and the primitive's +4 is the colour word (scratchpad 0xE4).
 *
 * Two independent expectations: (1) the literal rows below (identity rotation, translation 0, H = 0x400, so a vertex at depth 0x400 has its screen position equal to
 * its x, y, and ZSF3 = 0x400 makes the depth (sum of three) / 4; NCLIP signs by hand from the coordinates), each checked against the complete expected image: the
 * initial image (lists, ordering table, scratchpad, low RAM, mesh header, vertex table, Draw_ot_bias and all 64 GTE registers) plus the words each queued record
 * changes, and the GTE registers from the closed-form specification in meshtest.h (`mt_spec_gte`: V, IR, MAC, SXY, SZ, OTZ, the mirrors, FLAG, from the row's own vertices
 * by the documented formulas, cross-checked against the row's literal screen words and depths); every byte a row does not list stays as it was; (2) `mt_model`
 * (src/pc/functest/meshtest.h), the asm's instruction sequence over the same memory and the GTE, run on a snapshot, then everything restored and the C run on the same
 * input, memory and all 64 GTE registers compared. Every row also runs through the model and must equal the literal image; a collateral-store control applies one stray
 * store to both results and the literal image must reject it. Random scenes (seeded) with counters asserted. Hand mutations of the C under test that this test fails are
 * listed in the commit. */
#include "meshtest.h"

#define Z4 0x400
static const MtFx fixtures[] = {
    {.name = "one visible triangle (0,0) (0x100,0) (0,0x100) at depth 0x400: NCLIP 0x10000, z = 0x300, buffer 0",
     .nrec = 1, .nlist = 1, .buf = 0, .bias = 0x100, .fog = 0x00050000, .col = 0x30445566, .old_rgb1 = 0x5A7C3E21, .ot_top = 0,
     .vx = {{0, {0, 0, Z4}}, {1, {0x100, 0, Z4}}, {2, {0, 0x100, Z4}}}, .nvx = 3,
     .rec = {{.idx = 0x00020100, .drawn = 1, .xy = {0x00000000, 0x00000100, 0x01000000}, .otz = 0x300}}},
    {.name = "back-facing triangle (NCLIP -0x10000): nothing written", .nrec = 1, .nlist = 1, .buf = 0, .bias = 0x100, .fog = 0x00050000, .col = 0x30445566, .old_rgb1 = 0x5A7C3E21,
     .vx = {{0, {0, 0, Z4}}, {3, {0, 0x100, Z4}}, {4, {0x100, 0, Z4}}}, .nvx = 3,
     .rec = {{.idx = 0x00040300, .drawn = 0}}},
    {.name = "degenerate triangle on a line (NCLIP 0, not above 0): nothing written", .nrec = 1, .nlist = 1, .buf = 1, .bias = 0x100, .fog = 0, .col = 1, .old_rgb1 = 0x11111111,
     .vx = {{0, {0, 0, Z4}}, {1, {0x100, 0x100, Z4}}, {2, {0x200, 0x200, Z4}}}, .nvx = 3,
     .rec = {{.idx = 0x00020100, .drawn = 0}}},
    {.name = "three records in buffer 1, the first and third visible with the same depth (the second tag takes the first's address), the second back-facing", .nrec = 3, .nlist = 3,
     .buf = 1, .bias = 0x300, .fog = 0x00070000, .col = 0x30AABBCC, .old_rgb1 = 0xDEADBEEF, .ot_top = 0,
     .vx = {{0, {0, 0, Z4}}, {1, {0x100, 0, Z4}}, {2, {0, 0x100, Z4}}, {3, {0, 0x100, Z4}}, {4, {0x100, 0, Z4}}, {5, {0x100, 0x100, Z4}}}, .nvx = 6,
     .rec = {{.idx = 0x00020100, .drawn = 1, .xy = {0x00000000, 0x00000100, 0x01000000}, .otz = 0x300},
             {.idx = 0x00040300, .drawn = 0},
             {.idx = 0x00020500, .drawn = 1, .xy = {0x00000000, 0x01000100, 0x01000000}, .otz = 0x300}}},
    {.name = "count 0, list valid: only the first record's RTPT", .nrec = 0, .nlist = 1, .buf = 0, .bias = 0, .fog = 0, .col = 0, .old_rgb1 = 0,
     .vx = {{0, {0, 0, Z4}}}, .nvx = 1, .rec = {{.idx = 0x00020100}}},
    {.name = "count 0, list address 0: the RTPT reads the index word of low RAM 0x40", .nrec = 0, .list0 = 1, .nlist = 0, .buf = 0, .bias = 0, .fog = 0, .col = 0, .old_rgb1 = 0},
    {.name = "index bytes 0xFF, 0x80, 0x01 and a nonzero byte 3 (ignored)", .nrec = 1, .nlist = 1, .buf = 0, .bias = 0x100, .fog = 0, .col = 0x30010203, .old_rgb1 = 0x00070000,
     .vx = {{0xFF, {0, 0, Z4}}, {0x80, {0x100, 0, Z4}}, {1, {0, 0x100, Z4}}}, .nvx = 3,
     .rec = {{.idx = 0x550180FF, .drawn = 1, .xy = {0x00000000, 0x00000100, 0x01000000}, .otz = 0x300}}},
    {.name = "depth 0x800: the screen words halve (H / z = 1/2), z = 0x600; negative coordinates", .nrec = 1, .nlist = 1, .buf = 0, .bias = 0x200, .fog = 0x00010000, .col = 0x30FFFFFF,
     .old_rgb1 = 0x00000000, .vx = {{0, {-0x100, -0x100, 0x800}}, {1, {0x100, -0x100, 0x800}}, {2, {-0x100, 0x100, 0x800}}}, .nvx = 3,
     .rec = {{.idx = 0x00020100, .drawn = 1, .xy = {0xFF80FF80, 0xFF800080, 0x0080FF80}, .otz = 0x600}}},
    {.name = "old ordering-table entries with the top byte 0x18: the tag keeps it (| 0x07000000), the entry's top byte is cleared", .nrec = 1, .nlist = 1, .buf = 1, .bias = 0x100,
     .fog = 0x00030000, .col = 0x30123456, .old_rgb1 = 0xFFFFFFFF, .ot_top = 0x18,
     .vx = {{0, {0, 0, Z4}}, {1, {0x100, 0, Z4}}, {2, {0, 0x100, Z4}}}, .nvx = 3,
     .rec = {{.idx = 0x00020100, .drawn = 1, .xy = {0x00000000, 0x00000100, 0x01000000}, .otz = 0x300}}},
    {.name = "six records: the sixth is reached (stride 0x44 six times)", .nrec = 6, .nlist = 6, .buf = 0, .bias = 0x180, .fog = 0, .col = 0x3000AAAA, .old_rgb1 = 0,
     .vx = {{0, {0, 0, Z4}}, {1, {0x100, 0, Z4}}, {2, {0, 0x100, Z4}}}, .nvx = 3,
     .rec = {{.idx = 0x00020100, .drawn = 1, .xy = {0, 0x00000100, 0x01000000}, .otz = 0x300},
             {.idx = 0x00020100, .drawn = 1, .xy = {0, 0x00000100, 0x01000000}, .otz = 0x300},
             {.idx = 0x00020100, .drawn = 1, .xy = {0, 0x00000100, 0x01000000}, .otz = 0x300},
             {.idx = 0x00020100, .drawn = 1, .xy = {0, 0x00000100, 0x01000000}, .otz = 0x300},
             {.idx = 0x00020100, .drawn = 1, .xy = {0, 0x00000100, 0x01000000}, .otz = 0x300},
             {.idx = 0x00020100, .drawn = 1, .xy = {0, 0x00000100, 0x01000000}, .otz = 0x300}}},
};

/* The function takes the header untyped (it reads it as words); the harness's MtFn takes the typed header. */
static void tris_entry(MeshHdr *mesh, u32 *ot, u32 *verts) {
    Mesh_draw_gouraud_tris(mesh, ot, verts);
}

void functest_Mesh_draw_gouraud_tris(void) {
    static MtImg saved;
    static MtCounts ct;
    unsigned i;

    mt_grab(&saved);
    for (i = 0; i < sizeof(fixtures) / sizeof(fixtures[0]); i++)
        mt_fixture(3, tris_entry, fixtures[i].name, &fixtures[i]);
    FT_CHECK(mt_fx_fail == 0);
    for (i = 0; i < 3000; i++)
        mt_random(3, tris_entry, &ct);
    FT_CHECK(ct.drawn > 1000 && ct.back > 1000 && ct.n0 > 200 && ct.list0 > 50 && ct.buf1 > 800 && ct.rec > 5000);
    FT_CHECK(ct.oob_skipped < 300);
    mt_put(&saved);
}
