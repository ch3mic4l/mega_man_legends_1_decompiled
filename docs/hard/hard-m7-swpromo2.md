# m7-swpromo2 r1 hard log (swfix, 2026-11-25)

BASE: `29123207f1` (`git merge --no-edit master`).
Census: `tools/functriage.py --measure -j 8` at BASE (72 FUNCTIONAL functions). Pool: overlay FUNCTIONAL rows over 60 lines in
`st10`-`st1f` that m7-swpromo1 r1 did not try, smallest first, starting with its two not-reached rows (st19 `St19_step_aim_release_child`,
st1d `Stg_spawn_pass`). Figures are `tools/diff.py FUNC --nonmatching` (differing lines) at BASE unless the row says "linked"
(`tools/diff.py FUNC` with the function as plain C). Branch-change test per file (decomp, farmhits, lane3, lane4, lane6, neon): the file
differs from master on the branch and `git log --no-merges master..<b> -- <file>` lists a commit.

## Promoted (3 functions, 2,800 B, all MATCHING)

| Function | Unit | Bytes | Before -> After | Tier | Commit(s) | Notes |
|---|---|---:|---|---|---|---|
| `Stg_spawn_pass` | st1d | 936 | 184 -> 0 (linked MATCH) | MATCHING | `7a7c07560f`, `7412c07a38` | rows indexed from the list base (`rows[row]`); the IDX row through the new union `IdxTileView` (`include/ovl/stgspawnpass.h`: its fields one by one, and its first 8 bytes as one `StgPos` for the original's dead 8-byte copy to the stack, the MojiSlot `pad` union shape); the turn table `D_80114FF0` as its four `StgSpawnTurn` rows (16 B); the entry byte `Game_stage[1]` (as main's MATCHING `collide_moji_hud.c`; `D_800C1B61[0]` gives 25 lines, 940 B); `f0C` stored before `f0D`; the list pointer declared last (spill-slot order). Steps: 184 (BASE) -> 125 (row pointer) -> 92 (indexed rows) -> 55 (tile view in the inner loop) -> 49 (store order) -> 25 (declaration order) -> 21 (the constant `STAGE_IDX` base for every IDX read: `addu at,s4,at` order) -> 16, all relocation-only (`x` sum order) -> linked MATCH |
| `Stg_spawn_pass` | st14 | 932 | 145 -> 0 (linked MATCH) | MATCHING | `529fcbff3d`, `011fdc5d88` | the st1d form; the spawn-list address a `u32` word followed with `PS1_P`, its first value 1 set before the found flag (16 -> 14 lines, then relocation-only) |
| `Stg_spawn_pass` | st1a | 932 | 145 -> 0 (linked MATCH) | MATCHING | `529fcbff3d`, `011fdc5d88` | as st14 (`D_80133458` / `D_80133598`) |

Tried and dropped on the way (st1d): a `memcpy` for the dead copy gives aligned `lw`/`sw` (24 lines, 920 B); cc1 2.7.2 has no anonymous
union members, so the view is a named union; a `D_8015C000` extern for the IDX reads gives `addu at,at,s4` (the operand order of maspsx's
symbol-plus-register expansion) where the constant base gives the target's `addu at,s4,at`.

## Kept FUNCTIONAL or not attempted

| Function | Unit | Bytes | Figure at BASE | Reason |
|---|---|---:|---|---|
| `St17_draw_sphere_quads` | st17 | 496 | 62 | measured by m7-swpromo1 r1 (62 -> 40, a parked constant); not under 10: stays |
| `Stg_scroll_sprite_list` | st1e | 512 | 62 | its only matching form reads `list[-1]` (bound underrun, R3); the whole-object view is a question for the user (`docs/hard/hard-m7-ovlpromo1.md`); not attempted |
| `St19_sparks_step_draw` | st19 | 436 | 72 | measured by m7-swpromo1 r1 (a parked constant); also branch-changed (decomp `6ce13a40c3`) |
| `Stg_watch_update` | st14 | 1,216 | 82 | over 1,000 B: FUNCTIONAL-first (newest figure not under 10) |
| `Stg_ring_rows_emit_fade` | st17 | 764 | 86 | measured by m7-swpromo1 r1 (86 -> 36, register choice): stays |
| `Stg_ring_rows_emit_expand` | st17 | 668 | 94 | measured by m7-swpromo1 r1 (94 -> 89): stays |
| `Stg_ring_rows_emit_expand` | st19 | 668 | 94 | measured by m7-swpromo1 r1 (same asm as st17): stays |
| `Stg_fx_sparks_update` | st14 | 864 | 96 | lane6 m7-ovlpromo2 r1 / fix r1 today: the only matching form leaves the callers' by-value SVECTOR pads unwritten (form (b) `PS1_RESIDUE`: devicelint D17 refuses it; form (a) `pad = 0`: 7 lines); back to FUNCTIONAL in `84a9d97af1`. No allowed form: not attempted |
| `Stg_fx_sparks_update` | st1a | 864 | 103 | as st14; also branch-changed (`src/ovl/st1a/effects.c`, decomp `6ce13a40c3`) |
| `Stg_watch_update` | st13 | 1,216 | 105 | over 1,000 B; also branch-changed (lane3) |
| `Stg_watch_update` | st1a, st1d | 1,216 | 105 | over 1,000 B: FUNCTIONAL-first |
| `Stg_ring_rows_emit_fade` | st19 | 764 | 106 | measured by m7-swpromo1 r1: stays |
| `Stg_draw_radial_bands` | st1a | 680 | 114 | measured by m7-swpromo1 r1 (114 -> 14): not under 10: stays |
| `St1d_step_damage_dispatch` | st1d | 1,304 | 117 | over 1,000 B: FUNCTIONAL-first |
| `St19_step_aim_release_child` | st19 | 912 | 140 | branch-changed: decomp `6ce13a40c3` changes `src/ovl/st19/near_actors_and_gun_foes.c` (a `[sym]` rename at its call sites); not attempted |
| `Stg_spawn_pass` | st13 | 932 | 145 | branch-changed: lane3 `6946f18521`, `67f74ffa65` change `src/ovl/st13/objects_and_actors.c`; the st14 form should apply once lane3 has merged |

No permuter job ran: no row ended as a 1-4-line near-miss.
