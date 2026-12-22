# m7-ovlpromo2 r1

The `Stg_fx_sparks_update` family (the orchestrator's trade of 2026-11-25 08:50), then the overlay FUNCTIONAL rows over 60
lines in place in `st00`-`st0f` (lane6, 2026-11-25). BASE `de8550adb8` (the Step 0 master merge).

## Census

`tools/functriage.py --measure --inplace -j 8` at BASE (after `make expected`): 322 FUNCTIONAL; measured 30 MATCH as written
(13 with no devicelint finding); in place 44 MATCH, 278 not (6 by name only). Overlay rows: 178, 97 of them in `st00`-`st0f`
(in place there: 18 MATCH, 51 of 60 lines or fewer, 25 over 60, 3 `error (build failed)`, all three 60 lines or fewer or MATCH by
`--measure`). Some in-place figures carry the suffix ` (build failed)` (the unit did not build with the wrapper removed); the
table below gives them as printed.

Pool: the 25 `st00`-`st0f` rows over 60 lines in place. Every one is in a file the brief's branch-change test marks
`branch-changed` (a non-empty `git diff master <b>` and a `git log --no-merges master..<b>` commit), so none was taken:

| Function | Lines in place | File | Branches |
|---|---:|---|---|
| st06 `Stg_track_place_record` | 66 | `src/ovl/st06/flyers_and_routes.c` | decomp, lane3 |
| st05 `Stg_hit_spin_step` | 67 | `src/ovl/st05/stage_objects.c` | decomp, farmhits |
| st04 `St04_step_face_player_message` | 71 | `src/ovl/st04/gate_tour_actors.c` | decomp, lane3 |
| st0b `Stg_fx_spawn_radial_burst` | 72 | `src/ovl/st0b/effects_and_shots.c` | decomp, lane3 |
| st05 `Stg_route_choose_move_state` | 73 | `src/ovl/st05/stage_objects.c` | decomp, farmhits |
| st0e `Stg_watch_update` | 82 | `src/ovl/st0e/switches_and_objects.c` | decomp |
| st0d `Stg_draw_slot_pair_spread` | 90 | `src/ovl/st0d/near_actors_and_awards.c` | decomp, lane3 |
| st0b `Stg_scroll_vram_strips` | 100 | `src/ovl/st0b/lake_encounter.c` | decomp |
| st0a `Stg_ring_rows_emit_fade` | 103 | `src/ovl/st0a/shots_and_particles.c` | decomp |
| st0b `Stg_ring_rows_emit_fade` | 103 | `src/ovl/st0b/effects_and_shots.c` | decomp, lane3 |
| st0e `Stg_fx_sparks_update` | 103 | `src/ovl/st0e/switches_and_objects.c` | decomp (item 0, below) |
| st00 `Stg_watch_update` | 105 | `src/ovl/st00/ruin_objects.c` | decomp, swfix |
| st09 `Stg_watch_update` | 105 | `src/ovl/st09/tile_triggers_and_shootables.c` | decomp |
| st05 `Stg_update_paired_actor` | 114 | `src/ovl/st05/leashed_route_actors.c` | decomp, farmhits |
| st0b `Stg_draw_slot_pair_spread` | 118 | `src/ovl/st0b/effects_and_shots.c` | decomp, lane3 |
| st0d `Stg_draw_slot_pair_spiral` | 128 | `src/ovl/st0d/near_actors_and_awards.c` | decomp, lane3 |
| st0e `Stg_fx_spawn_radial_burst` | 133 | `src/ovl/st0e/switches_and_objects.c` | decomp |
| st08 `Stg_update_score_scene` | 140 | `src/ovl/st08/area_spawns_and_score_scene.c` | decomp |
| st09 `Stg_spawn_pass` | 145 | `src/ovl/st09/tile_triggers_and_shootables.c` | decomp |
| st0b `Stg_draw_slot_pair_spiral` | 145 | `src/ovl/st0b/effects_and_shots.c` | decomp, lane3 |
| st0e `Stg_spawn_pass` | 145 | `src/ovl/st0e/switches_and_objects.c` | decomp |
| st0a `Stg_ring_rows_emit_expand` | 164 | `src/ovl/st0a/shots_and_particles.c` | decomp |
| st0b `Stg_ring_rows_emit_expand` | 164 | `src/ovl/st0b/effects_and_shots.c` | decomp, lane3 |
| st09 `Stg_spawn_pass_class21` | 179 | `src/ovl/st09/tile_triggers_and_shootables.c` | decomp |
| st0d `Stg_camera_scene_step` | 200 | `src/ovl/st0d/near_actors_and_awards.c` | decomp, lane3 |

The decomp commits on these files at BASE were `de2ab252f2`, `c8fa152d90` and `c92d25f23d` (main renames reaching their
callers). Master took them at about 09:59; the branch-change test rerun at 10:10 (master `9c8f1e6740`) marks these files still
changed: st06 `flyers_and_routes.c`, st04 `gate_tour_actors.c`, st0b `effects_and_shots.c`, st0d `near_actors_and_awards.c` (lane3), st00
`ruin_objects.c` (swfix), st08 `text.c` (farmhits). Free then: st05 `stage_objects.c`, st05 `leashed_route_actors.c`, st0e
`switches_and_objects.c`, st0b `lake_encounter.c`, st0a `shots_and_particles.c`, st09 `tile_triggers_and_shootables.c`. No live claim covers their pool rows
(lane3's m7-stgunblock4 names other functions in st05 `stage_objects.c`, st0b `lake_encounter.c` and st0e `switches_and_objects.c`).

## The freed rows

Started from the newest hard-log rows (`docs/hard/hard-m7-ovlretry2.md`: farm permuter, no hit, for both st05 rows below).

| Function | Figure before -> after | Note |
|---|---|---|
| st05 `Stg_hit_spin_step` (980 B) | 75 lines (960 B, score 1281) -> 58 (976 B, score 745) | The rsin/rcos results as `effectPos.x += (rsin(h) * 0) >> 12` (the target writes x and z back through the stack copy; 75 -> 60), the three `scale` stores one per statement (60 -> 58). The rest: the frame is 8 bytes larger in the target (0x60 against 0x58, an empty slot at sp+0x40); a lone unused `s32 [2]` local gives 46 lines but is the refused frame device (D5; no sibling shares the slot: `St05_step_actor_append_near_object` has a 0x40 frame with no gap); the other 46 are register choice (`coord` s0, `sound` s2 in the target) and the `f0B` load scheduled after the `D_800B51B0` address. Also needs a view for `+0x88` and the `+0xBC` word before MATCHING. Stays FUNCTIONAL; source not changed. |
| st05 `Stg_route_choose_move_state` (928 B) | 73 lines (920 B) -> 67 (904 B, score 1860) | Case 3 placed after case 5 (the target's code order; this fixed the case blocks), the angle as two copies (`gap` kept, `angle` stepped) with the two absolute-gap arms written apart. gcc still merges the arms' `+= 0x1000` tails and folds `gap - (heading - 0x1000)` into `(gap + 0x1000) - heading`. MATCHING also needs a typed view of the +0x440 sub-record (24 `PS1-layout` byte-offset reads). Stays FUNCTIONAL; source not changed. |
| st0b `Stg_scroll_vram_strips` (1,228 B) | 100 lines (1,204 B, score 3053) -> 100 | Tried: the packet address through a `u32` local, `*prim_ptr += sizeof(*dm)`, `PS1_A(dm + 1)` (all three the same code, 100 lines), the second packet taken after the `rc` stores (102). The target loads each packet address into v1 and copies it to s0 (`lw v1; move s0,v1; move a0,s0`), and reuses s0 for the copy of `scroll` in each strip's second packet; ours keeps the address in s0 throughout and needs s6 as well. Stays FUNCTIONAL; source not changed. |
| st0e `Stg_watch_update` (1,216 B) | 82 lines (census) | Read only: the same asm as st00, st09, st13 and st1d (`include/ovl/stgwatch.h`), with the +0x14 / +0x18 words and the +0x1C byte read through `PS1-layout` casts, so MATCHING needs a record view first. Stays FUNCTIONAL. |
| st0a `Stg_ring_rows_emit_fade` | 103 lines (census) -> 110 (diff.py at the tip, no edit) | Measured only. Stays FUNCTIONAL. |
| st05 `Stg_update_paired_actor` (1,388 B) | 114 lines (1,364 B, score 2430) -> 104 (1,392 B, score 2440) | The second loop indexed by `slot = pair * 2` (the target indexes `D_801317C0` and `D_80138028` from the loop counter, with no pointer induction; 114 -> 104, 4 bytes long). The target's two `f0E \|= 0x80` OR a `-0x80` hoisted into t5 (a signed-byte operand); `\|= -0x80` folds to the same `ori 0x80` (no change). Also needs a view for the +0x308 control block and the `+0xA` halfwords. Stays FUNCTIONAL; source not changed. |
| st09 `Stg_watch_update`, st0e `Stg_fx_spawn_radial_burst`, st09/st0e `Stg_spawn_pass`, st0a `Stg_ring_rows_emit_expand`, st09 `Stg_spawn_pass_class21` | the census figures above (105 to 179 lines) | Not attempted: function work stopped at about 10:40 (each tried row was 58 or more lines from a match after its edits) to leave the rest of the task's time for the final checks. Each has a farm permuter run with no hit in `docs/hard/hard-m7-ovlretry2.md`. Stay FUNCTIONAL. |

## Item 0: the Stg_fx_sparks_update family

`c8fa152d90` was not in master at Step 0. The family was finished on a scratch branch meanwhile and moved to `lane6` once it
was (the second master merge `37fd32a146`). By then st1a `src/ovl/st1a/effects.c` had lane3 commits (`7ecf10cf71`,
`ad57c4fd4e`, family 1118 in m7-stgunblock4 r1, running), so the brief's test marks the st1a copy `branch-changed` again: only
st0e and st14 landed.

| Function | Bytes | Before -> after | Commit | Form |
|---|---:|---|---|---|
| st0e, st14 `Stg_fx_sparks_update` | 2 x 864 | FUNCTIONAL (census `--measure` at BASE: st0e 103, st14 96 lines; in place `103 lines (build failed)`) -> MATCHING, diff.py MATCH x2 | `4d01bd3cdd` | The m7-ovlpromo1 form (farm permuter `w9zdgj84` plus the `s16 bright` local), with the four spark entries through the per-kind view `StgSparksRec` (form 2; region `STG_REC_010_TO_027`, `a16c438777`) instead of `(u8 *)effect + 0x28`, `yaw` a `u32` (extentlint: no signed shift) loaded before the rsin/rcos calls and shifted after the first pair (measured: the shift in the initializer gives 3 differing lines, a separate statement after the calls 8); the SVECTOR pads unwritten. **Reverted in the fix round** (m7-ovlpromo2fix r1, `84a9d97af1`): back to FUNCTIONAL, see "Fix round" below |
| st0e, st14 `Stg_fx_spark_line` | 2 x 248 | MATCHING -> FAKEMATCH(ps1-split, edited body), diff.py MATCH x2 | `4d01bd3cdd`; **reverted** to MATCHING plain (`StgSparkPt`) in `84a9d97af1` | `(SVECTOR end, SVECTOR start, u8 bright)`, each vx/vy pair through `PS1_GET_HALF_PAIR_WORD`; the slot as u32 words (typed `StgSparkLine` member stores: 7 differing lines in every copy) |

Not landed: st1a `Stg_fx_sparks_update` (864 B, stays FUNCTIONAL) and st1a `Stg_fx_spark_line` (248 B, stays MATCHING with
`StgSparkPt`). Measured on the scratch branch, the st1a copies take the same form (diff.py MATCH for both, `make check` green)
after one more change: its table reads `*PS1_P(u8/u16, PS1_A(D_80138D08/0A/0C) + f03 * 8)` become rows of one typed extern
`Stg5A64Row D_80138D08[]` (as st0e `D_80110C00`, st14 `D_80115A64`), which also repairs `func_80128E1C`'s `*(u16 *)(D_80138D0A + ...)`
reads (diff.py MATCH; a new functest `st1a_func_80128E1C`, six model-only controls, a hand mutant h2 -> h4 failed it and
`st14_Stg_fx_sparks_update`). The diff is kept as `.team/m7-ovlpromo2-r1-st1a-sparks.patch` in the lane6 worktree (gitignored;
source only) for a follow-up once lane3's st1a commits are in master.

## Fix round (m7-ovlpromo2fix r1)

The review's finding 1 (P2 rule): the unwritten-pad exception of 2026-11-16 covers only an aggregate passed by address to a
callee that block-copies it; these callers pass `p0`/`p1` by value. The brief's options, in order, measured on st0e and st14:

| Option | Form | Result |
|---|---|---|
| (a) | `p0.pad = 0; p1.pad = 0;` before the call, MATCHING | diff.py 7 differing lines, 872 vs 864 B, in both copies: refused |
| (b) | `PS1_RESIDUE(p0.pad); PS1_RESIDUE(p1.pad);`, caller `FAKEMATCH(ps1-split, edited body)` naming `st14_Stg_fx_sparks_update` | diff.py MATCH x2, `make check` green, functest PASS (committed `c0362bf295`); but `devicelint --range` gives 6 D17 findings: the by-value `p0`/`p1` are whole reads no whole set covers (member stores and a member initializer macro do not count as one), and `*(u16 *)MEMMAP_PTR(SCRATCHPAD(2))` is a hand cast a split body may not hold: refused |
| (c) | both callers back to FUNCTIONAL; with no caller needing it, the callee back to MATCHING plain (`StgSparkPt`) | `84a9d97af1` (reverts `c0362bf295` and the code of `4d01bd3cdd`: the five files are their `4d01bd3cdd^` text). diff.py `Stg_fx_spark_line` MATCH x2, callers `--nonmatching` 103 / 96 lines (the census figures); `make check` green |

The commit message of `84a9d97af1` misstates its tier line; the right figures relative to its parent are FUNCTIONAL
+1,728 B, MATCHING +496 B, FAKEMATCH -2,224 B. Tier totals of m7-ovlpromo2 with its fix round: 0 B in every tier (the
family is as at m7-ovlpromo2's BASE). The record-region macro `STG_REC_010_TO_027` (`a16c438777`) stays (`STG_REC_010_B`
uses it).

The saved st1a patch (`.team/m7-ovlpromo2-r1-st1a-sparks.patch`, gitignored) takes form (c) too: st1a's caller stays
FUNCTIONAL and its callee MATCHING with `StgSparkPt`, so the patch now holds only the parts that do not depend on the
refused form: the typed extern `Stg5A64Row D_80138D08[]` (in place of `D_80138D08/0A/0C`), `func_80128E1C`'s three reads as
its rows, the FUNCTIONAL caller's three reseed reads as the same rows, and the functest `st1a_func_80128E1C`. Made against
`84a9d97af1` and checked there: diff.py `func_80128E1C` MATCH, `Stg_fx_spark_line` MATCH, `Stg_fx_sparks_update`
`--nonmatching` 103 lines (FUNCTIONAL), `make check` green; functests `st1a_func_80128E1C` PASS (96 checks),
`st14_Stg_fx_sparks_update` PASS (3481), `st14_Stg_fx_spark_line` PASS (6026). The form-(b) version is kept beside it as
`.team/m7-ovlpromo2fix-r1-st1a-sparks-refused-b.patch` (reference only).
