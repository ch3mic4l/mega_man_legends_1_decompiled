# -G0 survey: which other main units would gain

Task m7-g0survey1 (measure only, 2026-10-27, tip `246dcb27`). Gate D1: nothing here changes `config/compilers.yaml`; the user decides.

## Result

**No unit gains.** Across the 19 main C units still at -G32 (the 12 at -G0 are excluded), **no FUNCTIONAL function becomes MATCHING at -G0** with its C unchanged. Only one FUNCTIONAL drops into 1-3 differing lines (`Moji_sub_0A_frame_flash` in `game_800485E4.c`, 4 lines to 3), and that unit would break 141 of its 221 MATCHING functions. `game_80031618.c` turned out to be a special case, not a pattern for the rest.

Nine units can be flipped without breaking any MATCHING function (`make check` green, see below), but the flip gains nothing there either: it is neutral, so it needs a reason other than matching, or no flip at all. The nearest to a gain are `game_8002D004.c` (3 FUNCTIONAL get closer, none close) and `game_8003BE40.c` (2 get closer).

## Method

For each `src/main/*.c` whose `configure.unit_compiler` says -G32, the unit was compiled at -G32 and at -G0, each with and without `NON_MATCHING`, in-process through `tools/diff.py`'s own `compile_at_g` and `diff_function` (one compile per variant instead of ~1,600 `diff.py` calls; cross-checked against the command line on `Pool_defer_class20_free`, `Actor_pose_build_yxz` and `Moji_sub_0A_frame_flash`). FUNCTIONAL functions use the `NON_MATCHING` object (`diff.py --nonmatching`), MATCHING ones the plain object. ASM-tier functions are not touched by -G and are skipped. The config was then flipped for real for the zero-break units and `make check` run. The config is restored; nothing is committed for it.

## Table, best candidates first

Order: units with no MATCHING break first (flippable), then by breaks. `F` = FUNCTIONAL, `M` = MATCHING. "Closer / worse / same" compare the diff score of each FUNCTIONAL at -G0 against -G32.

| unit | F | M | F that MATCH | F to 1-3 lines | M that break | F closer / worse / same | `make check` at -G0 |
|---|---|---|---|---|---|---|---|
| game_8002D004.c | 12 | 46 | 0 | 0 | 0 | 3 / 2 / 7 | green (flip tested) |
| game_8003BE40.c | 9 | 90 | 0 | 0 | 0 | 2 / 0 / 7 | green (flip tested) |
| game_8003450C.c | 3 | 0 | 0 | 0 | 0 | 1 / 2 / 0 | green (flip tested) |
| game_80014AC0.c | 0 | 6 | 0 | 0 | 0 | 0 / 0 / 0 | green (flip tested) |
| game_800358F0.c | 7 | 11 | 0 | 0 | 0 | 0 / 6 / 1 | green (flip tested) |
| game_8003B8B0.c | 0 | 6 | 0 | 0 | 0 | 0 / 0 / 0 | green (flip tested) |
| game_800426F8.c | 1 | 22 | 0 | 0 | 0 | 0 / 0 / 1 | green (flip tested) |
| game_80047318.c | 0 | 16 | 0 | 0 | 0 | 0 / 0 / 0 | green (flip tested) |
| game_envelope.c | 0 | 27 | 0 | 0 | 0 | 0 / 0 / 0 | green (flip tested) |
| game_8001DD88.c | 0 | 1 | 0 | 0 | 1 | 0 / 0 / 0 | not run (breaks M) |
| actor_anim.c | 5 | 18 | 0 | 0 | 11 | 0 / 2 / 3 | not run (breaks M) |
| game_8006259C.c | 2 | 13 | 0 | 0 | 12 | 1 / 1 / 0 | not run (breaks M) |
| game_8001F23C.c | 1 | 21 | 0 | 0 | 14 | 0 / 0 / 1 | not run (breaks M) |
| game_800203A8.c | 31 | 25 | 0 | 0 | 20 | 2 / 10 / 19 | not run (breaks M) |
| game.c | 11 | 30 | 0 | 0 | 23 | 3 / 4 / 4 | not run (breaks M) |
| game_80043F34.c | 6 | 55 | 0 | 0 | 27 | 1 / 2 / 3 | not run (breaks M) |
| game_80064060.c | 9 | 33 | 0 | 0 | 29 | 0 / 4 / 5 | not run (breaks M) |
| game_80037534.c | 17 | 50 | 0 | 0 | 33 | 1 / 14 / 2 | not run (breaks M) |
| game_800485E4.c | 55 | 221 | 0 | Moji_sub_0A_frame_flash | 141 | 4 / 16 / 35 | not run (breaks M) |

## Notes per unit

- **game_8002D004.c**: closer: `Table_lookup_entry` 679->674, `func_8002F420` 958->918, `Pool_reset_actor_pools` 15251->14451 (score); FUNCTIONAL whose NON_MATCHING body already matches at -G32 (not a -G matter; tier left as is): `Table_copy_row8`.
- **game_8003BE40.c**: closer: `Actor_action_step` 3840->3830, `Actor_stage_reset` 1246->1161 (score).
- **game_8003450C.c**: closer: `Nearobj_collide_pairs` 2893->2823 (score).
- **game_80014AC0.c**: nothing to report (neutral).
- **game_800358F0.c**: nothing to report (neutral).
- **game_8003B8B0.c**: nothing to report (neutral).
- **game_800426F8.c**: FUNCTIONAL whose NON_MATCHING body already matches at -G32 (not a -G matter; tier left as is): `func_800433FC`.
- **game_80047318.c**: nothing to report (neutral).
- **game_envelope.c**: nothing to report (neutral).
- **game_8001DD88.c**: 1 MATCHING break: `Load_copy_halfword`.
- **actor_anim.c**: FUNCTIONAL whose NON_MATCHING body already matches at -G32 (not a -G matter; tier left as is): `Actor_bone_pose_build`; breaks at -G0 though it matches at -G32: `Actor_bone_pose_build`; 11 MATCHING break: `Actor_pose_build_yxz`, `Actor_anim_step_pose`, `Actor_pose_stack_pop`, `Nearobj_state_clear`, `func_800322A8`, `func_80032304`, `Actor_joint_pose_build`, `Actor_pose_build`, ....
- **game_8006259C.c**: closer: `Player_step_request` 1827->1527 (score); 12 MATCHING break: `func_80062A50`, `Screen_fx_stop`, `Player_clear_request`, `Island_map_reset`, `func_80063BC8`, `Island_map_draw`, `Debug_menu_step`, `Screen_fx_start`, ....
- **game_8001F23C.c**: FUNCTIONAL whose NON_MATCHING body already matches at -G32 (not a -G matter; tier left as is): `func_8001F3C8`; 14 MATCHING break: `Stage_set_downtown_entry_sound_id`, `Stage_set_attract_demo_sound_ids`, `Stage_set_uptown_entry_sound_id`, `Stage_set_city_hall_sound_ids`, `Stage_set_south_cardon_sound_bank`, `Stage_set_lake_jyun_sound_ids`, `Stage_set_city_hall_return_entry_sound_id`, `Stage_set_boat_shop_entry_sound_id`, ....
- **game_800203A8.c**: closer: `Backdrop_draw_layers` 4705->4695, `Scene_view_draw` 3009->3004 (score); 20 MATCHING break: `Map_cell_cull`, `Model_draw_sections_mode3`, `Model_draw_sections_mode1`, `Model_draw_sections_mode0`, `Model_draw_placed`, `Stg_model_draw_colour_attributes`, `Actor_draw_pools_10C`, `Model_draw_jointed_st17`, ....
- **game.c**: closer: `Boot_start_title_task` 345->35, `Title_toggle_stage` 505->365, `Title_update_scene_frame` 515->510 (score); 23 MATCHING break: `Title_message_step`, `Title_continue_step`, `func_80012E10`, `Thread_reload_current_program`, `Game_display_setup`, `func_80012E98`, `Title_advance_step_after_fade`, `Boot_init_task`, ....
- **game_80043F34.c**: closer: `Stage_pickup_spray` 3447->3417 (score); FUNCTIONAL whose NON_MATCHING body already matches at -G32 (not a -G matter; tier left as is): `StgFx_init_effect`; 27 MATCHING break: `StgFx_step_scaled_sprite`, `StgFx_advance_shot_sprite`, `func_80045074`, `StgFx_init_sprite`, `Stage_pickup_take_rise`, `StgFx_begin_shot_sprite`, `StgFx_init_scaled_sprite`, `StgFx_finish_shot_sprite`, ....
- **game_80064060.c**: 29 MATCHING break: `func_8006471C`, `Card_flush_hw_events`, `Card_slot_save_load`, `Card_show_no_saves_step`, `func_800666D8`, `Card_probe_event`, `Sce_flag_init_new_game_work`, `Card_show_no_space_step`, ....
- **game_80037534.c**: closer: `func_80039630` 5500->5390 (score); 33 MATCHING break: `Stage_idx_hed_init`, `Camera_yaw_limit`, `func_800399EC`, `func_80038324`, `Camera_move_end_scene_restore`, `Camera_yaw_distance`, `func_80039C54`, `func_80039BA4`, ....
- **game_800485E4.c**: closer: `func_8005D8C4` 510->505, `Contact_run_queue` 12924->12919, `func_8005D528` 40->30, `Moji_sub_0A_frame_flash` 310->305 (score); FUNCTIONAL whose NON_MATCHING body already matches at -G32 (not a -G matter; tier left as is): `Contact_carry_position`; 141 MATCHING break: `func_8005C218`, `Moji_cmd_A7_screen_fx`, `func_80053A30`, `Moji_cmd_9D_scroll_after_delay`, `Moji_draw_C1_call`, `Moji_cmd_9A_sce_flag_set`, `Moji_cmd_B2_wait_life_charge`, `Moji_set_text_param`, ....

## `make check` on the flips

- Eight units at once (`game_80014AC0`, `game_8002D004`, `game_800358F0`, `game_8003B8B0`, `game_8003BE40`, `game_800426F8`, `game_80047318`, `game_envelope`): `make check` green (byte-identical rebuild, disc verify, -G tripwire, shift census).
- `game_8003450C.c` alone (all FUNCTIONAL, no MATCHING code): `make check` green.
- Units with MATCHING breaks were not run through `make check`: they cannot be green without cutting the breaking functions into a -G32 block (see the earlier -G0 blocks in `docs/compiler.md`).
- `game_8001DD88.c` stays at -G32 for the known reason: `Load_copy_halfword` uses `$gp` and breaks (6 lines).

## Reading the numbers

- Elsewhere -G0 changes the codegen of working functions (141 breaks in `game_800485E4.c`) without fixing the FUNCTIONAL ones: their remaining differences are not the gp-versus-`lui` addressing (cause not investigated per function).
- Cutting a -G0 block out of a breaking unit would only pay for a function that reaches MATCH; none does, so no cut is proposed.
- `game_8002D004.c` and `game_8003BE40.c` are the only units where flipping moves FUNCTIONAL scores the right way without a break; no function reaches 1-3 lines, so the flip is not worth a D1 amendment on this evidence.

## Proposals for the user

1. Flip nothing: no function gains.
2. Optional neutral flips (not recommended; no gain, and each adds a `files:` entry): the nine zero-break units above.
3. Not worth a per-function cut: `Moji_sub_0A_frame_flash` is the only candidate (4 to 3 lines) and its unit breaks 141 functions.
