# Claims

Who works on what, so two lanes do not take the same function. One line per claim: lane, scope, state. Update it in the
same commit that finishes or drops a claim. This file keeps the live rows only: open claims, and released ones until the next sweep (`tools/claimslint.py --archive`) moves them to the end of `docs/claims-archive.md` (append-only, every row that is over; m7-claimsarch1, 2026-11-27). Lane 3 is the PC port (`~/MML1-lane3`, branch `lane3`), the decomp lane is
`~/MML1-decomp` (branch `decomp`). The match lane (`~/MML1-match`, branch `match`) converts overlay functions (every overlay except st00) to byte-matching C, easiest first. Lane 4 is `~/MML1-lane4` (branch `lane4`): main, MATCHING only, easiest first. Lane 5 is `~/MML1-lane5` (branch `lane5`): the SHL overlays and SUPPORT (all their functions, a family whose copies are all there), then single functions of `st10`-`st17` (no copy in another stage overlay), MATCHING only, easiest first. Lane 6 is `~/MML1-lane6` (branch `lane6`): the overlays st18 to st1e, single functions only (no copies in other overlays), MATCHING only, easiest first.

| lane | scope | state |
|---|---|---|
| lane3 | m7-namepass41 r1 (mml-m7-namepass41-r1): `docs/claims.md` (own row), `config/symbols.us.ovl.st09.txt`, `config/symbols.us.ovl.st10.txt`, `config/symbols.us.ovl.st0c.txt`, `docs/naming/st09.md`, `docs/naming/st10.md`, `docs/naming/st0c.md`, `docs/naming-log/st09.md`, `docs/naming-log/st10.md`, `docs/naming-log/st0c.md`, `config/lint_baseline/extentlint.ovl.st09.yaml`, `include/ovl/st0c_decls.h`, `include/ovl/st1b_decls.h`, `src/ovl/st00/text_80106B10.c`, `src/ovl/st00/text_80118B1C.c`, `src/ovl/st09/text_80103E80.c`, `src/ovl/st09/text_801059D4.c`, `src/ovl/st09/text_8010A13C.c`, `src/ovl/st09/text_80111650.c`, `src/ovl/st09/text_80115014.c`, `src/ovl/st09/text_80116C14.c`, `src/ovl/st09/text_801178B4.c`, `src/ovl/st09/text.c`, `src/ovl/st0a/text_80103168.c`, `src/ovl/st0a/text_80108794.c`, `src/ovl/st0a/text_80113D90.c`, `src/ovl/st0c/text_80105868.c`, `src/ovl/st0c/text_80109B1C.c`, `src/ovl/st0c/text.c`, `src/ovl/st10/text_8010558C.c`, `src/ovl/st10/text_80108C68.c`, `src/ovl/st10/text_8010C1E8.c`, `src/ovl/st10/text_8010DFB8.c`, `src/ovl/st10/text_8010EB64.c`, `src/ovl/st10/text.c`, `src/ovl/st11/text_80107EF8.c`, `src/ovl/st14/text_801011D4.c`, `src/ovl/st1b/text.c`, `src/pc/functest/st09_St09_init_ground_offset_actor.c`, `src/pc/functest/st09_Stg_actor_init.c`, `src/pc/functest/st09_Stg_actor_variant_init.c`, `src/pc/functest/st09_Stg_jump_toward_player_step.c`, `src/pc/functest/st09_Stg_shootable_object_die.c`, `src/pc/functest/st09_Stg_sprite_fx_init.c`, `src/pc/functest/st09_Stg_step_junk_shop_husband_scene.c`, `src/pc/functest/st09_Stg_step_launched_object_blink_out.c`, `src/pc/functest/st09_Stg_throwable_fly.c`, `src/pc/functest/st09_Stg_tile_trigger_wait.c`, `src/pc/functest/st0c_Stg_actor_shadow_take_hit.c`, `src/pc/functest/st0c_Stg_stage_start_setup_cue_script.c`, `src/pc/functest/st10_St10_step_message_scene_player_cues.c`, `src/pc/functest/st10_Stg_actor_shadow_take_hit.c`, `src/pc/functest/st10_Stg_turning_actor_init.c`, `src/pc/functest/st14_Stg_actor_hops_forward.c`, `src/pc/functest/st1d_Stg_init_actor_with_children.c`, `src/pc/functest/stgapply17_d16.c`, `src/pc/functest/stg_homing_shot_init_copies.c`, `src/pc/functest/stg_spawn_pass.c`, `tests/test_extentlint.py`, `tools/families.py` (st09/st10/st0c overlay data names only) | live again: branchclash fix (one rename dropped, one comment reverted); local test: lane tip (orchestrator) |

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
