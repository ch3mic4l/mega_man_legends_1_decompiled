# m7-ovlpromo5 r1

BASE `e8c08a4fd27124e1c6642e2c06e731250d54d054` (Step 0 master merge), lane6, 2026-11-25.
The BASE census after `make expected` contains 86 FUNCTIONAL rows in st00-st0f. Full figures and newest-source pointers are retained in `.team/m7-ovlpromo5-r1-census.tsv`.

## Spawn family

st09 and st0e `Stg_spawn_pass`: 151 / 145 differing lines -> MATCHING (932 bytes each), with master's swfix form and `stgspawnpass.h`.
The map and turn tables are unsized typed extern arrays; the turn index is the masked low nibble (0..15). The IDX dead position copy uses master's `IdxTileView` union. Stores over adjacent halfwords use the existing pair macro. No shortened tables, incompatible word lvalues or new scheduling device.

st09's stage/entry loads must share an array base to match. All five st09 declarations now agree on `extern s8 Game_stage[]`; three existing MATCHING functions spell their unchanged stage-byte reads as `Game_stage[0]`. These are declaration dependencies, not body repairs. The existing `stg_spawn_pass` fixture supplies stage and entry as adjacent synthetic RAM bytes, exercises all seven overlay copies, and restores RAM and scratchpad. The three other functions retain byte-identical assembly; the fixture does not execute those three bodies.

st09 `Stg_spawn_pass_class21`: 180 -> MATCH in a scratch/in-place probe (924 bytes), **not promoted**. Its signed whole kind byte indexes before the turn-table symbol for negative values. A two-object typed turn array matches but does not establish a legal C array extent for those negative indices. Restored the FUNCTIONAL body; this is not the normal nibble-indexed shared form. No shared header change retained.

The section rule applies: file-level branch-change results are retained in `.team/m7-ovlpromo5-r1-branch-files.txt`; unrelated call renames do not exclude a row. After each family commit branchclash decides section conflicts. st0d `Stg_camera_scene_step` remains excluded while decomp's body rename is live; st00 `Stg_scaling_object_init` remains FUNCTIONAL by user instruction.

## Prior review P3

The complete inherited FAKEMATCH findings for the previous task are in `.team/m7-ovlpromo4-r1-fakematch.txt`; this includes the sites after st0c omitted by that report's prose list. The new report links the complete output.
