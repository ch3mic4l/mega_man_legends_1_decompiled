# Claims

Who works on what, so two lanes do not take the same function. One line per claim: lane, scope, state. Update it in the
same commit that finishes or drops a claim. This file keeps the live rows only: open claims, and released ones until the next sweep (`tools/claimslint.py --archive`) moves them to the end of `docs/claims-archive.md` (append-only, every row that is over; m7-claimsarch1, 2026-11-27). Lane 3 is the PC port (`~/MML1-lane3`, branch `lane3`), the decomp lane is
`~/MML1-decomp` (branch `decomp`). The match lane (`~/MML1-match`, branch `match`) converts overlay functions (every overlay except st00) to byte-matching C, easiest first. Lane 4 is `~/MML1-lane4` (branch `lane4`): main, MATCHING only, easiest first. Lane 5 is `~/MML1-lane5` (branch `lane5`): the SHL overlays and SUPPORT (all their functions, a family whose copies are all there), then single functions of `st10`-`st17` (no copy in another stage overlay), MATCHING only, easiest first. Lane 6 is `~/MML1-lane6` (branch `lane6`): the overlays st18 to st1e, single functions only (no copies in other overlays), MATCHING only, easiest first.

| lane | scope | state |
|---|---|---|
| farmhits | m7-plainfam1 r1 (2026-12-04, BASE `77b1f19887`): `docs/hard/hard-m7-plainfam1.md` (new); `Stg_near_mode2_pick` in `src/ovl/st03/text_801048E0.c`, `src/ovl/st0d/text_80104C9C.c`, `src/ovl/st0f/text.c`, `src/ovl/st12/text_801018E8.c`, `src/ovl/st13/text_80104F90.c`, `src/ovl/st1b/text_801022D4.c`, `src/ovl/st1c/text.c`; `Stg_intro_step` in `src/ovl/st03/text_8010EC54.c`, `src/ovl/st12/text_80105994.c`, `src/ovl/st13/text_80110A10.c`, `src/ovl/st1b/text_801079C0.c` | released: no device-free form, no game code changed (`docs/hard/hard-m7-plainfam1.md`); local test: lane tip (orchestrator) |
| farmhits | m7-namepass36 r1 (mml-m7-namepass36-r1, 2026-12-04, BASE `8405678c46`), st04 and st06 data identifiers and their references only (`text_8011FE3C.c`: not the comments naming the st05 tables `D_80137AB0`/`D_80137AC0`): `docs/claims.md` (own row), `config/pc_play_forest_entrance_s65.press`, `config/symbols.us.ovl.st04.txt`, `config/symbols.us.ovl.st06.txt`, `docs/naming-log/st06.md`, `docs/naming/st04.md`, `docs/naming/st06.md`, `docs/pc-playthrough.md`, `include/ovl/st06_decls.h`, `include/ovl/stgcount.h`, `src/ovl/st04/text.c`, `src/ovl/st04/text_801061D8.c`, `src/ovl/st04/text_801094D8.c`, `src/ovl/st04/text_8010A044.c`, `src/ovl/st04/text_8010A32C.c`, `src/ovl/st06/text.c`, `src/ovl/st06/text_80101DAC.c`, `src/ovl/st06/text_8010246C.c`, `src/ovl/st06/text_80106618.c`, `src/ovl/st06/text_80107B94.c`, `src/ovl/st06/text_8010C698.c`, `src/ovl/st06/text_8010D2E8.c`, `src/ovl/st06/text_8010EE38.c`, `src/ovl/st06/text_8010FF90.c`, `src/ovl/st06/text_8011146C.c`, `src/ovl/st06/text_8011335C.c`, `src/ovl/st06/text_80113DE4.c`, `src/ovl/st06/text_801142A8.c`, `src/ovl/st06/text_80116DD4.c`, `src/ovl/st06/text_80117290.c`, `src/ovl/st06/text_8011FE3C.c`, `src/pc/functest/st03_Stg_near_mode2_pick.c`, `src/pc/functest/st04_St04_step_face_player_message.c`, `src/pc/functest/st04_Stg_step_waypoint_box_tour.c`, `src/pc/functest/st04_Stg_waypoint_actor_init.c`, `src/pc/functest/st06_St06_init_city_hall_linked_slots.c`, `src/pc/functest/st06_St06_init_grounded_scene_actor.c`, `src/pc/functest/st06_St06_turn_to_player_then_post_request.c`, `src/pc/functest/st06_Stg_homing_shot_draw_quads.c`, `src/pc/functest/st06_Stg_hopper_bounce_drop.c`, `src/pc/functest/st06_Stg_linked_slot_create.c`, `src/pc/functest/st06_Stg_step_launched_object_blink_out.c`, `src/pc/functest/st06_Stg_talker_turn_to_player_request_513C.c`, `src/pc/functest/st06_Stg_talker_turn_to_player_request_51A4.c`, `src/pc/functest/st06_Stg_talker_turn_to_player_request_53DC.c`, `src/pc/functest/st06_Stg_throwable_fly.c`, `src/pc/functest/stgapply17_d16.c` | released; local test: lane tip (orchestrator) |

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
