#ifndef MAPCOLL_H
#define MAPCOLL_H

#include "common.h"
#include "ps1ptr.h"

/* The map collision records (m7-mapcoll1): one declaration for the cell, chain, box and part records that the main
 * collision walkers read (src/main/collide_moji_hud.c). Before this header each walker declared its own local copy
 * (Cell / Chain / Box / Part, field names varying). All four are records the game loads from the stage's map file,
 * so every pointer in them is a PS1 address (C1: a u32 followed with PS1_P / PS1_KUSEG_P).
 *
 * Field readers (the nine rows of m7-mapcoll1 and their typed siblings):
 *   MapCell   x, y, z      the cell's origin: Map_probe_floor, Map_probe_ceiling, Map_wall_probe, Map_collide_move,
 *                          Map_trigger_lookup, Map_ground_height, Map_probe_trigger_part (copied into a u16 org[3])
 *             flags        bits 0..11 pick the chain's box list (primary when any is set): same readers
 *             chain        tagged PS1 address of the MapChain (masked with PSX_TAG_ADDR_MASK): same readers
 *   MapChain  primary / secondary  the two box lists (MapBox arrays ended by parts == 0): same readers
 *   MapBox    x0, x1, z0, z1  the box's extents relative to the cell origin: the walkers above build box[0..3] from them
 *             parts        PS1 address of the box's MapPart array; 0 ends the list
 *             count        number of parts (walked with a do-while: 0 would not stop)
 *   MapPart   y0, y1       the part's heights relative to the cell origin: box[4..5] for Map_part_slope_height,
 *                          Map_part_collide and the probes' height tests
 *             type         the part shape: high nibble picks the Map_box_tests box test, the low byte
 *                          Map_part_slope_height's / Map_part_collide's case. The collision walkers
 *                          Map_probe_floor, Map_probe_ceiling and Map_collide_move box-test only parts below
 *                          0x100 and skip the rest (Map_wall_probe and Contact_push_out do not filter on it);
 *                          Map_trigger_lookup's trigger walk is the reverse: it box-tests only parts >= 0x100
 *                          (then Map_part_slope_height on the low byte) and returns type >> 8 as the trigger
 *             flags        bit 15 marks parts only the class-zero walk lets through; in the trigger walk it
 *                          picks the moved point (set) or the record's own position (clear) for the box test
 *
 * The cell table's PS1 address is the scratchpad word MAPCOLL_SP_CELLS; Map_cells_around_point lists the cell indices
 * at MAPCOLL_SP_CELL_LIST (s16 each). The probe point (x, y, z, pad) sits at MAPCOLL_SP_POINT. */
typedef struct {
    u16 x, y, z;
    u16 flags;
    u32 chain;
} MapCell;
PS1_LAYOUT(MapCell, 12);

typedef struct {
    u32 tag;
    u32 primary;
    u32 secondary;
} MapChain;
PS1_LAYOUT(MapChain, 12);

typedef struct {
    u16 x0, x1, z0, z1;
    u32 parts;
    s32 count;
} MapBox;
PS1_LAYOUT(MapBox, 16);

typedef struct {
    u16 y0, y1;
    u16 type;
    u16 flags;
} MapPart;
PS1_LAYOUT(MapPart, 8);

/* The scratchpad view the corner-cutting box tests (Map_box_tests entries Map_clip_diamond, type nibble 6, and
 * Map_clip_octagon, nibble 7) share, 0xC0..0x12B: the probe point (px, py: halfwords 0xC0, 0xC4), the cut box they
 * write (xl 0xF0, yt 0xF4, xr 0xF8, yb 0xFC) and the probe vector's x/z extents (0x124..0x12A) they move the box by.
 * The reserved gaps are other fields of the collision workspace these two tests neither read nor write. */
typedef struct {
    s16 px; u16 reserved02; s16 py; u8 reserved06[0x2A];
    s16 xl; u16 reserved32; s16 yt; u16 reserved36;
    s16 xr; u16 reserved3A; s16 yb; u8 reserved3E[0x26];
    u16 x1, x0, y1, y0;
} MapClipWork;
PS1_LAYOUT(MapClipWork, 0x6C);

/* Scratchpad offsets of the collision workspace (SCRATCHPAD(off) in memmap.h). */
#define MAPCOLL_SP_CELLS     0x4C  /* u32: PS1 address of the MapCell table */
#define MAPCOLL_SP_POINT     0xC0  /* s16 x, y, z, pad: the probe point */
#define MAPCOLL_SP_DST       0xC8  /* s16 x, y, z, pad: the move's target (Map_collide_move) */
#define MAPCOLL_SP_CELL_LIST 0x118 /* s16[]: the cells Map_cells_around_point lists */
#define MAPCOLL_SP_VEC       0x124 /* s16 x1, x0, z1, z0, y1, y0 extents from Map_set_probe_vector (0x124..0x12E) */

#endif
