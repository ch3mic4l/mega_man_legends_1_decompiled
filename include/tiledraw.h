#ifndef TILEDRAW_H
#define TILEDRAW_H

#include "common.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"

/* The records of the map's tile drawing functions (src/main/game_800203A8.c), one layout for all of them. Every address in them is a PS1 address
 * (a u32). Field readers (D = Tile_draw, S = Tile_draw_subdivided; Q = Tile_split_quad reads the same words through its own view of the block, TileSplitWork in the C file):
 *
 *   (the tile)  three words, read through the callers' byte pointer (src, at the second one) with PS1_GET_BYTE_QUAD_WORD: D, S
 *     src - 4   the CLUT (high half) and texture page (low half) word of a tile with its own UVs (draw flag 0x80)
 *     src + 0   bits 0..23 the address of the TileUv list, bits 28..31 the shift of the corner bytes
 *     src + 4   bits 0..23 the address of the TileFace list, bits 24..31 the number of faces
 *   TileFace    flags       bits 0..25 the colour word's low bits; TILE_FACE_CHAINED, TILE_FACE_TRI, TILE_FACE_TWO_SIDED: D, S (as the word TILE_FACE_FLAGS_WORD)
 *               corner      four corners of three bytes (x, 0, z, signed), read as three words (TILE_CORNER_BYTE): D, S (the words from TILE_FACE_CORNER_WORD)
 *   TileUv      first, last the UV words of corners 0 and 1, and of 2 and 3: D, S
 *   TileCell    attr, cells one row of Tile_cell_table (draw flag bits 2..6): CLUT and cell number, then the cell bytes of the last faces: D, S
 *   TilePacket  ...         the packet drawn, a POLY_FT4 (a triangle uses the first 0x20 bytes): D, S
 *   TileWork    fog         the fog word (scratchpad 0x138): written by Map_draw_queued_tiles, read by D, S
 *               attr        the CLUT and page word: written and read by D, S
 *               colour      the face's colour word (RGBC): written by D, S, read by Q
 *               screen      the four projected corners: written by S, read by Q
 *               slot        the ordering table entry, or the chain's head, a face is linked to: written by D, S, read by Q
 *               uv          the two UV words (or the cell bytes): written by D, S, read by Q
 *               corner      the four corners in world space: written by D, S, read by Q
 *               clut, page  the attr word's halves in place for the packet: written and read by D, S, read by Q */
typedef struct {
    u32 flags;
    u32 corner[3];
} TileFace;
typedef struct {
    u32 first, last;
} TileUv;
typedef struct {
    u32 attr, cells;
} TileCell;
typedef struct {
    u32 tag, rgb0, xy0, uv0, xy1, uv1, xy2, uv2, xy3, uv3;
} TilePacket;
typedef struct {
    u8 pad0[8];
    u32 fog;
    u32 attr;
    u8 pad10[4];
    u32 colour;
    u8 pad18[8];
    u32 screen[4];
    u8 pad30[0x18];
    u32 slot;
    u8 pad4C[4];
    u32 uv[2];
    u8 pad58[0x18];
    SVECTOR corner[4];
    u32 clut, page;
} TileWork; /* scratchpad 0x130 */
PS1_LAYOUT(TileFace, 16);
/* The face list as words, for the cursor of D and S: it stands on a face's first corner word and reads the flags one word back, as the original's does. */
enum { TILE_FACE_FLAGS_WORD, TILE_FACE_CORNER_WORD, TILE_FACE_WORDS = sizeof(TileFace) / 4 };
PS1_LAYOUT(TileUv, 8);
PS1_LAYOUT(TileCell, 8);
PS1_LAYOUT(TilePacket, 40);
PS1_LAYOUT(TileWork, 0x98);

/* a face's flag bits, tested in the sign bit as the original does */
#define TILE_FACE_CHAINED(flags) ((s32)((flags) << 3) < 0)   /* linked behind the last unchained face, not into the ordering table */
#define TILE_FACE_TRI(flags) ((s32)((flags) << 2) < 0)       /* three corners */
#define TILE_FACE_TWO_SIDED(flags) ((s32)((flags) << 1) < 0) /* drawn from behind too */
/* byte n of a corner word, signed */
#define TILE_CORNER_BYTE(w, n) ((s32)((u32)(w) << (24 - 8 * (n))) >> 24)

#endif
