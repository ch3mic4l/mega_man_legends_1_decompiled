# Claims

Who works on what, so two lanes do not take the same function. One line per claim: lane, scope, state. Update it in the
same commit that finishes or drops a claim. This file keeps the live rows only: open claims, and released ones until the next sweep (`tools/claimslint.py --archive`) moves them to the end of `docs/claims-archive.md` (append-only, every row that is over; m7-claimsarch1, 2026-11-27). Lane 3 is the PC port (`~/MML1-lane3`, branch `lane3`), the decomp lane is
`~/MML1-decomp` (branch `decomp`). The match lane (`~/MML1-match`, branch `match`) converts overlay functions (every overlay except st00) to byte-matching C, easiest first. Lane 4 is `~/MML1-lane4` (branch `lane4`): main, MATCHING only, easiest first. Lane 5 is `~/MML1-lane5` (branch `lane5`): the SHL overlays and SUPPORT (all their functions, a family whose copies are all there), then single functions of `st10`-`st17` (no copy in another stage overlay), MATCHING only, easiest first. Lane 6 is `~/MML1-lane6` (branch `lane6`): the overlays st18 to st1e, single functions only (no copies in other overlays), MATCHING only, easiest first.

| lane | scope | state |
|---|---|---|
| fableswarm1 | m7-fableswarm1 r1 (one-off Fable medium promotion swarm of 8, user 2026-12-05 20:4x; orchestrator integrates on branch `fableswarm1`): `src/main/game_800485E4.c` (Map_part_collide, Stage_trigger_test, Moji_run_windows, Moji_cmd_CE_name_entry, Contact_test_object), `src/main/game_800203A8.c` (Model_draw_entry_mode1, Mesh_draw_textured, Tile_draw_subdivided, Tile_draw, Mesh_draw_sequential_colours, Tile_split_quad, Model_split_quad, Model_split_quad_copy), `src/ovl/st00/text_80111718.c`, `src/ovl/st09/text_801178B4.c`, `src/ovl/st13/text_80104F90.c`, `src/ovl/st14/text_801011D4.c`, `src/ovl/st1a/text_80124060.c`, `src/ovl/st1d/text_801108AC.c` (Stg_watch_update), their functests under `src/pc/functest/`, the main `docs/naming/main-*.md` files + the overlays' `docs/naming/<unit>.md` (naming-pass rows of these functions only), `docs/hard/hard-m7-fableswarm1.md` (new) | live |
| opusswarm2 | m7-opusswarm2 r1 (one-off Opus promotion swarm, user 2026-12-05 15:4x; orchestrator integrates on branch `opusswarm2`): `src/main/game_8005ECE0.c` (Start_strip_digits_draw, Start_pair_digits_draw), `src/main/game_8001DDE4.c` (Camera_build_eye), `src/main/game_8003450C.c` (Nearobj_collide_pairs, Nearobj_pick_screen_centre, Nearobj_pair_collide), `src/main/game_800358F0.c` (Actor_pools_update_distances), `src/main/game_8002E3D0.c` (Model_block_draw), `src/ovl/st17/text_8010C36C.c` (St17_draw_sphere_quads), `src/ovl/st14/text_8010CB98.c` (St14_step_walk_and_turn), `src/main/game_80043F34.c` (StgFx_step_effect, Stage_fade_step), `src/ovl/st19/text.c` (St19_step_aim_release_child), `src/main/game_80037534.c` (Stage_idx_apply_choices), `src/main/game_8002D004.c` (Effect_draw_queued_sprites), `src/main/game_80064060.c` (Fx_grid_draw), `src/ovl/support/text.c` (Support_draw_weapon_list); those functions' functests under `src/pc/functest/`; `docs/hard/hard-m7-opusswarm2.md` (new); naming rows of promoted functions in `docs/naming/` and `docs/naming-log/` | live 2026-12-05 |
| swfix | m7-fablepass13fix1 r1 (mml-m7-fablepass13fix1-r1, 2026-12-05, BASE `fce6c1eeb8`): `docs/claims.md` (own row), `docs/claims-archive.md` (rows moved by `claimslint --archive` after the Step 0 merge, prepared in MJS `261205-232129-f46501`), `docs/hard/hard-m7-fablepass13.md` (the "Time per row" table and the waiver line only) | released 2026-12-05: "Time per row" table and the orchestrator's waiver line in the hard log (c38f6547f7); no code change; local test: lane tip (orchestrator) |
| swfix | m7-swfixhyg1 r1 (mml-m7-swfixhyg1-r1, 2026-12-06, BASE `cabf520d54`): `tools/fakematch.py` (`SCOPED_SPLIT`: the `PS1_COPY_OVERLAP` allow-list entry for main `Effect_scale_start`, F066-Q1 (a)), `tests/test_fakematch.py` (the test pinning that list), `docs/lane-rules-promotion.md` (the F066-Q1 ruling line), `docs/lane-rules-history.md` (its history line), `docs/claims.md` (own row) | released 2026-12-06: `SCOPED_SPLIT` names `Effect_scale_start` for `PS1_COPY_OVERLAP` (F066-Q1 (a); b0be70e0a3), with the ruling line, its history line and the pinning test; no game C change; local test: lane tip (orchestrator) |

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
