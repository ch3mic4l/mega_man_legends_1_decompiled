#ifndef OVL_STGSPAWNPASS_H
#define OVL_STGSPAWNPASS_H

#include "common.h"
#include "ps1ptr.h"
#include "memmap.h"
#include "stagedata.h"
#include "stgpos.h"

/* The shared records of the stage spawn pass (st0e Stg_spawn_pass, st1a Stg_spawn_pass; two 932-byte functions with the same loop): per tile of the scratchpad window it walks a
 * list of spawn rows and makes two objects (class 0x2F, state 5) for each row whose key equals the tile's. Offsets are from the start of the record (PS1-layout). */

/* An entry of the overlay's table of spawn lists (st1a St1a_spawn_maps, st0e D_801109D4; 8 bytes, a stage byte 0xFF ends the table): the stage and sub-stage it serves, compared with
 * Game_stage[0] and [1], and the address of its list of spawn rows (PS1_P). */
typedef struct {
    u8 stage;       /* 0x0 */
    u8 entry;       /* 0x1 */
    u8 pad2[2];
    u32 rows;       /* 0x4, address of the first StgSpawnRow */
} StgSpawnMap;
PS1_LAYOUT(StgSpawnMap, 8);

/* A spawn row (0x10 bytes; the list ends with a row whose head word is 0): the head word is the end sentinel and the argument of Stage_hed_find_node (the node key of the objects),
 * the key word at +4 is compared with the key word of the tile's node, the three halfwords are the offsets from the tile's position and the two kind bytes give one object each
 * (the high nibble the object's f03, the low nibble its turn in quarters). */
typedef struct {
    u32 head;       /* 0x00 */
    u32 key;        /* 0x04 */
    s16 dx;         /* 0x08 */
    s16 dy;         /* 0x0A */
    s16 dz;         /* 0x0C */
    u8 kind[2];     /* 0x0E */
} StgSpawnRow;
PS1_LAYOUT(StgSpawnRow, 0x10);

/* The 12-byte tile row of the stage archive's IDX chunk (STAGE_IDX + 12 * index; IdxRecord in stagedata.h): the original addresses its fields through per-field symbols plus
 * the byte offset 12 * index, so read them as `*(u16 *)(D_8015C002 + off)` with off = 12 * index (the arrays are unsized: the address is not in the gp window). The position
 * halfwords are at +0 (x, the symbol STAGE_IDX itself), +2 (y, D_8015C002) and +4 (z, D_8015C004); the word at +8 is the address of the tile's node, whose first word is its key. */
extern u8 D_8015C002[], D_8015C004[], D_8015C008[];
#define IDX_TILE_X(off) (*PS1_P(u16, STAGE_IDX + (off)))
#define IDX_TILE_Y(off) (*(u16 *)(D_8015C002 + (off)))
#define IDX_TILE_Z(off) (*(u16 *)(D_8015C004 + (off)))
#define IDX_TILE_NODE(off) (*(u32 *)(D_8015C008 + (off)))

/* A row of the overlay's turn offset table (st1d Subcity_spawn_turn_offsets, st14 St14_spawn_turn_offsets, st1a St1a_spawn_turn_offsets; 16 bytes: four rows, one per quarter turn): added to the tile's x and z when the spawn pass places an object
 * turned that many quarters (the low nibble of the row's kind byte, the object's f0C). The code does not bound that nibble (0..15; the game's
 * rows use 0..3), so the three externs are unsized. */
typedef struct {
    u16 dx;         /* 0x0 */
    u16 dz;         /* 0x2 */
} StgSpawnTurn;
PS1_LAYOUT(StgSpawnTurn, 4);

/* The IDX tile row (IdxRecord) seen as the spawn pass reads it: its fields one by one (rec), and its first 8 bytes as one position (tile.pos: x, y, z and the
 * record's d word as w), which Stg_spawn_pass (st1d, st14, st1a) copies whole to the stack (an unaligned 8-byte copy, lwl/lwr) before it reads the fields. A union of the
 * record and that view, as MojiSlot's pad (include/mojislot.h) is a union of its two halfwords and their word. */
typedef union {
    IdxRecord rec;
    struct {
        StgPos pos; /* 0x0: rec.a .. rec.d */
        u32 node;   /* 0x8: rec.node */
    } tile;
} IdxTileView;
PS1_LAYOUT(IdxTileView, 12);
#define IDX_TILES ((IdxTileView *)MEMMAP_PTR(STAGE_IDX))

/* The tile window the spawn pass walks (scratchpad, set by the stage load): the bounds as bytes, the row length as a halfword and the address of the s16 map of tile indexes. */
#define TILEWIN_X0 (*(u8 *)MEMMAP_PTR(SCRATCHPAD(0x40)))
#define TILEWIN_Y0 (*(u8 *)MEMMAP_PTR(SCRATCHPAD(0x41)))
#define TILEWIN_X1 (*(u8 *)MEMMAP_PTR(SCRATCHPAD(0x42)))
#define TILEWIN_Y1 (*(u8 *)MEMMAP_PTR(SCRATCHPAD(0x43)))
#define TILEWIN_WIDTH (*(u16 *)MEMMAP_PTR(SCRATCHPAD(0x44)))
#define TILEWIN_MAP (*(u32 *)MEMMAP_PTR(SCRATCHPAD(0x48)))

#endif
