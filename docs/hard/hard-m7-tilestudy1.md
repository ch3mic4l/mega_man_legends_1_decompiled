# m7-tilestudy1 r1: typed tile and mesh records, and the four drawing rows that used them

Unit `src/main/game_800203A8.c` (gcc 2.7.2-psx, `-O2 -G32`). Trial work 2026-12-04, 04:11 to 05:10 PST for the first matching forms, then the portable text until 06:30. The four rows
shared one study (one harness, the same GTE and register questions), so the minutes are of the study, not of separate sittings: each row was solved before its 25 minutes of its own.

| row | function | recorded best → now | variants compiled (some repeat a form) | result |
|---|---|---|---|---|
| F030 | `Tile_draw_subdivided` | 93 → 0 | 18 trial, 49 portable-text | FUNCTIONAL again, 29 lines (m7-tilestudy1fix1) |
| F029 | `Tile_draw` | 118 → 0 | 42 trial, 43 portable-text | FUNCTIONAL again, 28 lines (m7-tilestudy1fix1) |
| F045 | `Mesh_draw_gouraud_tris` | 49 (15 recorded) → 0 | 26 trial, 12 portable-text | FUNCTIONAL again, 63 lines (m7-tilestudy1fix1) |
| F053 | `Mesh_draw_indexed_colours` | 180 → 0 | 25 trial, 7 portable-text | MATCHING |

The records are in `include/tiledraw.h` (tile) and `include/meshdraw.h` (mesh), with their readers; the siblings still held (`Tile_split_quad`, `Mesh_draw_textured`,
`Mesh_draw_sequential_colours`, logs `hard-m7-astrafar3b.md` and `hard-m7-astrafar7.md`) read the same fields through their own pointers.

The three rows marked FUNCTIONAL matched only with cursors that leave their member (review of m7-tilestudy1); the record-cursor forms are in `hard-m7-tilestudy1fix1.md`.

## What made them match

- **One GTE statement per store or command group.** cc1's loop pass counts asm statements when it decides what to hoist. `gte_rtpt_wait()` and its kin (the load delay and the command in one
  statement), `gte_ldv3p`, `gte_swc2_sxy3_at` and `gte_swc2_sz3` (`include/gte.h`) are the sizes that fit F045 and F053; the tile rows match with the command macros unmerged.
- **A local reused for a second value** ([M14]): F045 walks the mesh header and then the packet through one pointer; the tile rows reuse the list words for the tag length and the address mask.
  A separate packet pointer leaves 3 lines in F045.
- **The packet pointer declared inside each loop** (F053): local-alloc then gives it `a1` first.
- **The face count set before the cursors** (F029), and **the cursor increments written in every arm** (F030): with one more increment in the subdividing arm cc1 drops the second cursor's
  induction variable, as the original does.
- **The shared `cell = tile_cell` tail** reached by a forward `goto` ([M41]): ten forms without the `goto` (a repeated test, a ternary, copies in each arm) are 7 to 202 lines off in F029.
- **One scratch word per face** (`word`, the original's `a1`): the second corner word, then the cell of the face's UVs. With a separate `cell` the bytes match too, but devicelint D17 reads it as never set, because its
  flow scan accepts no `if`/`else` that holds a `goto`; the shared word is set at the top of every iteration.
