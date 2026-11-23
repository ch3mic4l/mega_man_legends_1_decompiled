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
PS1_LAYOUT(MeshHdr, 0x10);
PS1_LAYOUT(MeshTriRec, 0x44);
PS1_LAYOUT(MeshQuadRec, 0x54);

void Mesh_draw_gouraud_tris(MeshHdr *mesh, u32 *ot, u32 *verts);
void Mesh_draw_gouraud_quads(MeshHdr *mesh, u32 *ot, u32 *verts);
void Player_draw_mesh_parts(u8 *pl, u32 *ot);

#endif
