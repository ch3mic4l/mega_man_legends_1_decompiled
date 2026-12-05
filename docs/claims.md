# Claims

Who works on what, so two lanes do not take the same function. One line per claim: lane, scope, state. Update it in the
same commit that finishes or drops a claim. This file keeps the live rows only: open claims, and released ones until the next sweep (`tools/claimslint.py --archive`) moves them to the end of `docs/claims-archive.md` (append-only, every row that is over; m7-claimsarch1, 2026-11-27). Lane 3 is the PC port (`~/MML1-lane3`, branch `lane3`), the decomp lane is
`~/MML1-decomp` (branch `decomp`). The match lane (`~/MML1-match`, branch `match`) converts overlay functions (every overlay except st00) to byte-matching C, easiest first. Lane 4 is `~/MML1-lane4` (branch `lane4`): main, MATCHING only, easiest first. Lane 5 is `~/MML1-lane5` (branch `lane5`): the SHL overlays and SUPPORT (all their functions, a family whose copies are all there), then single functions of `st10`-`st17` (no copy in another stage overlay), MATCHING only, easiest first. Lane 6 is `~/MML1-lane6` (branch `lane6`): the overlays st18 to st1e, single functions only (no copies in other overlays), MATCHING only, easiest first.

| lane | scope | state |
|---|---|---|
| decomp | m7-namepass40 r1 (mml-m7-namepass40-r1, 2026-12-04, BASE `a9219fa8f9`), st0a and st0b data identifiers and their references only: `docs/claims.md` (own row), `config/lint_accepted.yaml` (re-key of the 6 fm-st0b-variant/a570/lakecued entries, ruling NP40-FM), `tests/test_lint_accepted.py` (the same re-key in its family-253 pins), `config/symbols.us.ovl.st0a.txt`, `config/symbols.us.ovl.st0b.txt`, `docs/naming/st0a.md`, `docs/naming/st0b.md`, `docs/naming-log/st0a.md`, `docs/naming-log/st0b.md`, `src/ovl/st0a/text.c`, `src/ovl/st0a/text_80103168.c`, `src/ovl/st0a/text_801077D4.c`, `src/ovl/st0a/text_80108794.c`, `src/ovl/st0a/text_8010F1F0.c`, `src/ovl/st0a/text_80113D90.c`, `src/ovl/st0a/text_80114268.c`, `src/ovl/st0b/text.c`, `src/ovl/st0b/text_80101270.c`, `src/ovl/st0b/text_8010A110.c`, `src/ovl/st0b/text_80116A88.c`, `src/ovl/st0b/text_80118D40.c`, `src/pc/functest/st0a_St0a_step_scene_place_player_cd_0A.c`, `src/pc/functest/st0a_Stg_throwable_fly.c`, `src/pc/functest/st0a_Stg_woods_boss_step_circle.c`, `src/pc/functest/st0a_Stg_step_launched_object_blink_out.c`, `src/pc/functest/st0b_St0b_step_mode_and_payload.c`, `src/pc/functest/st0b_St0b_draw_homing_trail_quads.c`, `src/pc/functest/stg_slot_emitter_spiral_step.c`, `src/pc/functest/d16sweep6_spark_pair.c`, `src/pc/functest/st0b_St0b_step_cued_jitter.c`, `src/pc/functest/st0b_Stg_step_launched_object_blink_out.c`, `src/pc/functest/st0b_St0b_variant_script_actor_update.c`, `src/pc/functest/st0b_Stg_throwable_fly.c`, `src/pc/functest/st0b_St0b_lake_cued_actor_update.c`, `src/pc/functest/st0b_St0b_step_turret_sweep_fire.c`, `src/pc/functest/st0b_Stg_draw_slot_pair_spiral.c`, `src/pc/functest/st0b_Stg_fx_spawn_radial_burst.c`, `src/pc/functest/st0b_St0b_script_actor_A570_update.c`, `src/pc/functest/st0b_Stg_lake_trigger_row_reached.c`, `src/pc/functest/st0b_Stg_fx_spawn_arc_burst.c`, `src/pc/functest/st0b_Stg_stage_start_setup_cue_script.c`, `src/pc/functest/d16sweep6_spark_pair.c`, `src/pc/functest/stg_slot_emitter_spiral_step.c` (st0b mentions), `src/ovl/st0e/text_80109094.c` (one comment naming st0b's table) | released; local test: lane tip (orchestrator) |

## Coordination point: `game_80037534.c`

`func_8003B140` (the root) and `func_8003BC44` are C already (FUNCTIONAL, decomp lane). Their three asm callees
`func_8003BD0C`, `func_8003BDC0` and `func_8003B420` were reserved for the card task T7 r2 (lane 3) because the save-data
packer `func_80065064` calls `func_8003B140` and so reaches them. Done 2026-10-07 (m7-card-t7 r2): all three are C in
`src/main/game_80037534.c`, MATCHING (byte-identical by `make check`), so the decomp lane has nothing left there. Nothing in
`game_80037534.c` is claimed any more.

## Coordination point: M11 Windows shared files (2026-12-01)

The user lifted the M11 hold on 2026-12-01; several Windows tasks run at once on different lanes, all on top of m7-winspike1
(farmhits `73a9832057`). Three files are shared by every M11 task and are not claimed exclusively by any of them:
`tools/pc/win/configure_win.py`, `tools/pc/win/run_remote.py` and `docs/pc-windows.md`. Each M11 task lists them in its own claim row
with the note `shared M11`, and edits them additively: a new program, test or option goes in as its own block next to the existing
ones; no reformatting, renaming or moving of code another task may be editing. Only m7-wincfg1 restructures `configure_win.py` (its
standalone configure); the program table keeps its shape so the others' blocks merge. In `docs/pc-windows.md` each task updates its
own rows of the dependency table and the task list, nothing else. Each task uses its own folder on the Windows PC, under `C:\MML1` (user 2026-12-01: `--dir C:\MML1\mml-<task>`; nothing new at the top of C:).
