# Claims

Who works on what, so two lanes do not take the same function. One line per claim: lane, scope, state. Update it in the
same commit that finishes or drops a claim. This file keeps the live rows only: open claims, and released ones until the next sweep (`tools/claimslint.py --archive`) moves them to the end of `docs/claims-archive.md` (append-only, every row that is over; m7-claimsarch1, 2026-11-27). Lane 3 is the PC port (`~/MML1-lane3`, branch `lane3`), the decomp lane is
`~/MML1-decomp` (branch `decomp`). The match lane (`~/MML1-match`, branch `match`) converts overlay functions (every overlay except st00) to byte-matching C, easiest first. Lane 4 is `~/MML1-lane4` (branch `lane4`): main, MATCHING only, easiest first. Lane 5 is `~/MML1-lane5` (branch `lane5`): the SHL overlays and SUPPORT (all their functions, a family whose copies are all there), then single functions of `st10`-`st17` (no copy in another stage overlay), MATCHING only, easiest first. Lane 6 is `~/MML1-lane6` (branch `lane6`): the overlays st18 to st1e, single functions only (no copies in other overlays), MATCHING only, easiest first.

| lane | scope | state |
|---|---|---|
| farmhits | m7-namepass42 r1 (mml-m7-namepass42-r1, 2026-12-04, BASE `1aca1c4b5b`), st05 and st03 data identifiers and their references only: `docs/claims.md` (own row), `docs/claims-archive.md` (claimslint --archive), `config/symbols.us.ovl.st05.txt`, `config/symbols.us.ovl.st03.txt`, `docs/naming/st05.md`, `docs/naming/st03.md`, `docs/naming-log/st05.md`, `docs/naming-log/st03.md`, `include/ovl/st05obj.h`, `include/ovl/stgcount.h`, `docs/pc-playthrough.md`, `docs/hard/hard-m7-tablesweep2.md`, `config/pc_play_forest_entrance_s65.press`, `src/ovl/st05/text.c`, `src/ovl/st05/text_801060D4.c`, `src/ovl/st05/text_8010AECC.c`, `src/ovl/st05/text_8010C8A0.c`, `src/ovl/st05/text_80110214.c`, `src/ovl/st05/text_80110D38.c`, `src/ovl/st05/text_80111F80.c`, `src/ovl/st05/text_80113E6C.c`, `src/ovl/st05/text_80116F7C.c`, `src/ovl/st05/text_8011A194.c`, `src/ovl/st05/text_8012AB24.c`, `src/ovl/st05/text_8012BD2C.c`, `src/ovl/st03/text.c`, `src/ovl/st03/text_801048E0.c`, `src/ovl/st03/text_8010A5D0.c`, `src/ovl/st03/text_8010B444.c`, `src/ovl/st03/text_8010BB0C.c`, `src/ovl/st03/text_8010CD68.c`, `src/ovl/st03/text_8010DE18.c`, `src/ovl/st03/text_8010E198.c`, `src/ovl/st03/text_8010EC54.c`, `src/ovl/st03/text_80111524.c`, `src/pc/functest/Camera_move_start.c`, `src/pc/functest/st03_Stg_anim_palette_step.c`, `src/pc/functest/st03_Stg_entry_setup.c`, `src/pc/functest/st03_Stg_follow_waypoint_route.c`, `src/pc/functest/st03_Stg_forest_script_turn_on_cue.c`, `src/pc/functest/st03_Stg_forest_script_walk_on_cue.c`, `src/pc/functest/st03_Stg_near_mode2_pick.c`, `src/pc/functest/st04_Stg_waypoint_actor_init.c`, `src/pc/functest/st05_St05_init_turned_model_object.c`, `src/pc/functest/st05_St05_step_dash_to_point_face_player.c`, `src/pc/functest/st05_Stg_near_actor_init.c`, `src/pc/functest/st05_Stg_route_choose_move_state.c`, `src/pc/functest/st05_Stg_step_animation_block.c`, `src/pc/functest/st05_Stg_step_animation_state.c`, `src/pc/functest/st05_Stg_step_launched_object_blink_out.c`, `src/pc/functest/st05_Stg_throwable_fly.c`, `src/pc/functest/st05_Title_init_object_tables.c` (not `src/ovl/st05/text_8012B314.c`: fablepass12) | released 2026-12-04 (done; st05 93 + st03 128 data names; local test: lane tip (orchestrator)) |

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
