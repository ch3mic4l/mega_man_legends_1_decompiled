#ifndef MESHDRAW_H
#define MESHDRAW_H

#include "common.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"

/* The mesh drawing functions of src/main/game_800203A8.c (Mesh_draw_gouraud_tris, Mesh_draw_gouraud_quads and their caller Player_draw_mesh_parts) and the layout of a part's mesh,
 * shared by the definitions and the tests (src/pc/functest/): a declaration of a function in another file equals its definition (cross-file rule). */

/* The mesh of one part (the word at scratchpad 0xE8 points at it): the counts of its triangles and quads, the addresses of the two record lists and of the
 * vertex table (SVECTOR entries). A list record holds the part's primitive twice (one per buffer, selected by scratchpad byte 0) and the vertex indices
 * of the primitive (bytes 0, 1, 2, and 3 for a quad) as a word. */
typedef struct {
    u8 ntri, nquad, pad[2];
    u32 tris, quads, verts;
} MeshHdr;
typedef struct {
    u32 tag, rgb0, xy0, rgb1, xy1, rgb2, xy2, pad; /* a Gouraud triangle (POLY_G3, 0x1C bytes) */
} MeshTri;
typedef struct {
    MeshTri prim[2];
    u32 idx;
} MeshTriRec;
typedef struct {
    u32 tag, rgb0, xy0, rgb1, xy1, rgb2, xy2, rgb3, xy3, pad; /* a Gouraud quad (POLY_G4, 0x24 bytes) */
} MeshQuad;
typedef struct {
    MeshQuad prim[2];
    u32 idx;
} MeshQuadRec;
/* The header and the triangle list as words, for the cursors of Mesh_draw_gouraud_tris: its first cursor holds the header, then a record's packet of the
 * current buffer; its second stands on the record's index word. Both step a whole record, as the original's do. */
enum { MESH_HDR_COUNTS_WORD, MESH_HDR_TRIS_WORD, MESH_HDR_QUADS_WORD };
enum { MESH_TRI_TAG_WORD, MESH_TRI_RGB0_WORD, MESH_TRI_XY0_WORD, MESH_TRI_RGB1_WORD, MESH_TRI_XY1_WORD, MESH_TRI_RGB2_WORD, MESH_TRI_XY2_WORD,
       MESH_TRI_PRIM_WORDS = sizeof(MeshTri) / 4, MESH_TRI_IDX_WORD = 2 * MESH_TRI_PRIM_WORDS, MESH_TRI_REC_WORDS = sizeof(MeshTriRec) / 4 };
/* The quad list as words, for the same two cursors in Mesh_draw_gouraud_quads. */
enum { MESH_QUAD_TAG_WORD, MESH_QUAD_RGB0_WORD, MESH_QUAD_XY0_WORD, MESH_QUAD_RGB1_WORD, MESH_QUAD_XY1_WORD, MESH_QUAD_RGB2_WORD, MESH_QUAD_XY2_WORD,
       MESH_QUAD_RGB3_WORD, MESH_QUAD_XY3_WORD,
       MESH_QUAD_PRIM_WORDS = sizeof(MeshQuad) / 4, MESH_QUAD_IDX_WORD = 2 * MESH_QUAD_PRIM_WORDS, MESH_QUAD_REC_WORDS = sizeof(MeshQuadRec) / 4 };
PS1_LAYOUT(MeshHdr, 0x10);
PS1_LAYOUT(MeshTriRec, 0x44);
PS1_LAYOUT(MeshQuadRec, 0x54);

/* The mesh lists of the stage models (Mesh_draw_indexed_colours; Mesh_draw_textured, Mesh_draw_colour_attributes and Mesh_draw_sequential_colours read the same head and
 * faces through their own pointers). Every address is a PS1 address.
 *   MeshList    ntri, nquad   the counts; tris, quads the MeshFace lists; attr CLUT (high half) and texture page (low half); verts the SVECTOR table
 *   MeshFace    uv            the UV halfwords of the corners; vert their indices into the vertex table (and, here, into the colour table)
 *   MeshPacket                the packet drawn: POLY_GT4, and for a triangle (POLY_GT3) its first 0x28 bytes */
typedef struct {
    u8 ntri, nquad, pad[2];
    u32 tris, quads, attr, verts;
} MeshList;
typedef struct {
    u16 uv[4];
    u8 vert[4];
} MeshFace;
typedef struct {
    u32 tag, rgb0, xy0, uv0, rgb1, xy1, uv1, rgb2, xy2, uv2, rgb3, xy3, uv3;
} MeshPacket;
PS1_LAYOUT(MeshList, 0x14);
PS1_LAYOUT(MeshFace, 0xC);
PS1_LAYOUT(MeshPacket, 0x34);

void Mesh_draw_gouraud_tris(void *mesh, u32 *ot, u32 *verts); /* mesh: a MeshHdr, which the function reads as words (MESH_HDR_*_WORD) */
void Mesh_draw_gouraud_quads(void *mesh, u32 *ot, u32 *verts); /* mesh: a MeshHdr, read as words like the triangles' */
void Player_draw_mesh_parts(u8 *pl, u32 *ot);

#endif
