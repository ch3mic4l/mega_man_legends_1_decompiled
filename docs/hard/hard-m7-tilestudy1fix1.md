# m7-tilestudy1fix1 r1: the record-cursor forms of the two tile rows and the Gouraud triangles

Unit `src/main/game_800203A8.c` (gcc 2.7.2-psx, `-O2 -G32`), 2026-12-04. The review of m7-tilestudy1 refused the matching bodies of `Tile_draw`, `Tile_draw_subdivided` and
`Mesh_draw_gouraud_tris` (bound-overrun, [P13]/[P5]): they read before or stepped past a member of one record. All three are FUNCTIONAL again, on record cursors.
`Mesh_draw_indexed_colours` (F053) is unchanged.

Figures are `tools/diff.py` differing lines (trial forms compared by name, MJS 261204-131059-154c9b; the committed bodies by address, MJS 261204-131625-1c9626).

| form | `Tile_draw` | `Tile_draw_subdivided` |
|---|---|---|
| `TileFace *face`, `face->flags`, `face->corner[0..2]`, `face++` (committed: 28 / 29 by address) | 27 | 29 |
| the same, a second `TileFace *` copied from the first | 27 | 29 |
| `corner = face->corner` at the top of the loop | 27 | 29 |
| `corner = face->corner` again after `face++` | 81 | 21 |
| the first corner word through `corner`, the others through `face` | 108 | 44 |
| two `TileFace *` cursors, both advanced | 34 | 41 |
| the flags read first | 51 | 55 |
| `faces[i]` | 89 | 55 |

| form of `Mesh_draw_gouraud_tris` | lines |
|---|---|
| `rec++`, `MeshTri *p = &rec->prim[buffer]` at the top of the loop (committed) | 63 |
| `p` set before the loop and again after `rec++` | 53 |
| `p` and a pointer to `rec->idx`, both set again after `rec++` | 57 |
| a pointer to `rec->idx` set again after `rec++`, `p` at the top | 59 |
| two record cursors | 60 |
| `rec[i]` | 61 |

Why the record forms stop there: the tile asm sets its cursor to the face's first corner word (`addiu 4` in the prologue) and derives the face's address from it before the loop (`addiu -4`), and the
Gouraud asm steps the index word and the packet as two separate cursors of one record stride. cc1 does that when the source's own loop variable is the member pointer, which then leaves its array.
A cursor over the list as plain words gives the same loop variable without a member array, but it drops the typed records ([C7]); not tried.

Permuter: 25 minutes each on the two tile rows (MJS 261204-132202-73a24a, 261204-132210-5b125c), both ended by the job's time limit. They say nothing about the rows: `include/gte.h` makes every GTE macro a
function call under `PERMUTER`, so the best scores stay at about 18,000 where `tools/diff.py` gives 560.
