# FUNCTIONAL compiler survey

Measured at `e68600667898cc12290933c6ca1b50c430ace8af` with NON_MATCHING enabled.
Each score counts differing four-byte instructions at equal offsets after masking
the candidate's relocations on both sides. Each extra or missing instruction
adds one. A lower score suggests a trial. Even zero needs a linked comparison.

Read a cell such as **Pa/32u** in the following order, last axis changing fastest.

| Axis | Values in grid order |
|---|---|
| cc1 | P 2.7.2-psx, C 2.7.2-cdk, D 2.6.3-psx, E 2.8.1-psx |
| aspsx | a 2.56, b 2.34, c 2.67, d 2.77 |
| -G | main 8, 4, 0, 16, 24, 32, 64. Other units use only the pinned value shown. |
| char | u unsigned, s signed |

All 12,160 cells completed across 98 functions in 53 files. Of the 16 functions
that improved in 14 files, only `Boot_start_title_task` reached zero. With the
pinned cc1, every aspsx and both char settings reached zero at -G0. That zero is not
a toolchain finding: it is the gp-relative versus absolute addressing of `D_80098AA8/AAC/AB0`,
which needs a D1 / `absolute_externs` ruling (user) before any trial; see the first ranked entry.

## Method and jobs

Three MJS jobs at `e68600667898cc12290933c6ca1b50c430ace8af` (commands: `mjs show ID`):
`261215-200657-6de3b6` (`mml-tailtool1-0`, grid shard 0) and `261215-200700-a6923f`
(`mml-tailtool1-1`, shard 1) compiled every cell; `261215-203048-ae5af1`
(`mml-tailtool1-summary`) merged the two shards' `ROW` lines (`aggregate.py`, kept only in
that job's run folder, not in the repo).

Scoring rule, exactly as the shard jobs compute it: mask the target bytes `t` and the
candidate bytes `x` with the **candidate's** relocations (for `t`, only those at an offset
below `len(t)`), then

    score = sum(a[j:j+4] != b[j:j+4] for j in range(0, max(len(a), len(b)), 4))

that is, the number of four-byte word positions that differ at equal offsets, a position past
the end of the shorter side counting as one. When both lengths are equal the jobs assert that
the score equals `compare_bytes(t, x, relocs)`'s count. When the lengths differ, every word
after the first inserted or dropped instruction tends to count, so such a score saturates near
the target's word count and a gain of a few words there is noise (tailtool1 review, finding 1).

Only `cd_loader.c` had shared strict minima. Pd/8u and Pd/8s both reduced
`Cd_read_buffer_start` from 56 to 55 and `Cd_state_read_chunks` from 804 to 798.
The former has several ties. In that same file `Load_screen_close_ring` prefers
Da/0u (233 to 158, exact length). The evidence for a single file override is weak.

## Pinned and best other

A positive gain flags a strict improvement. For tied alternatives prefer fewer changed axes, then closer size, then grid order. All lengths are bytes.

| Unit | File | Function | Expected | Pin | Diff | Other | Diff | Gain | Pin / other B |
|---|---|---|---:|---|---:|---|---:|---:|---:|
| logo | `src/logo/main_80011A64.c` | `Logo_fade_setup` | 480 | Pa/0u | 107 | Pa/0s | 107 | +0 | 496 / 496 |
| main | `src/main/game.c` | `Boot_start_title_task` | 64 | Pa/32u | 12 | Pa/0u | 0 | +12 | 52 / 64 |
| main | `src/main/game_states.c` | `Screen_curtain_draw` | 324 | Pa/0u | 82 | Ca/0u | 79 | +3 | 328 / 320 |
| main | `src/main/game_states.c` | `Stack_restore_scratchpad` | 24 | Pa/0u | 6 | Pa/8u | 6 | +0 | 8 / 8 |
| main | `src/main/game_states.c` | `Stack_switch_scratchpad` | 32 | Pa/0u | 8 | Pa/8u | 8 | +0 | 8 / 8 |
| main | `src/main/cd_loader.c` | `Cd_flush_marked_image_pages` | 152 | Pa/0u | 38 | Pa/0s | 38 | +0 | 120 / 120 |
| main | `src/main/cd_loader.c` | `Cd_read_buffer_start` | 228 | Pa/0u | 56 | Ea/0u | 55 | +1 | 232 / 220 |
| main | `src/main/cd_loader.c` | `Cd_state_read_chunks` | 3236 | Pa/0u | 804 | Pd/8u | 798 | +6 | 3232 / 2992 |
| main | `src/main/cd_loader.c` | `Cd_state_read_range` | 688 | Pa/0u | 71 | Pa/0s | 71 | +0 | 680 / 680 |
| main | `src/main/cd_loader.c` | `Cd_supervise` | 336 | Pa/0u | 44 | Pa/0s | 44 | +0 | 340 / 340 |
| main | `src/main/cd_loader.c` | `Load_screen_close_ring` | 1624 | Pa/0u | 233 | Da/0u | 158 | +75 | 1620 / 1624 |
| main | `src/main/cd_loader.c` | `Load_screen_spin_step` | 796 | Pa/0u | 168 | Da/0u | 168 | +0 | 812 / 808 |
| main | `src/main/cd_loader.c` | `Memory_clear_mask_bits` | 52 | Pa/0u | 7 | Pa/8u | 7 | +0 | 52 / 52 |
| main | `src/main/cd_loader.c` | `Memory_copy_blocks16` | 56 | Pa/0u | 20 | Pa/8u | 20 | +0 | 80 / 80 |
| main | `src/main/cd_loader.c` | `Memory_range_clear` | 24 | Pa/0u | 7 | Pa/8u | 7 | +0 | 28 / 28 |
| main | `src/main/cd_loader.c` | `Memory_range_is_clear` | 40 | Pa/0u | 3 | Pa/8u | 3 | +0 | 40 / 40 |
| main | `src/main/cd_loader.c` | `Memory_range_zero` | 20 | Pa/0u | 5 | Pa/8u | 5 | +0 | 24 / 24 |
| main | `src/main/cd_loader.c` | `Sound_init` | 436 | Pa/0u | 30 | Pa/0s | 30 | +0 | 436 / 436 |
| main | `src/main/cd_loader.c` | `Sound_mixer_step` | 1024 | Pa/0u | 27 | Pa/0s | 27 | +0 | 1028 / 1028 |
| main | `src/main/cd_loader.c` | `Sound_stop_used_slots` | 168 | Pa/0u | 42 | Pa/8u | 42 | +0 | 152 / 152 |
| main | `src/main/cd_loader.c` | `Stack_restore_high` | 24 | Pa/0u | 6 | Pa/8u | 6 | +0 | 8 / 8 |
| main | `src/main/cd_loader.c` | `Stack_switch_high` | 80 | Pa/0u | 20 | Pa/8u | 20 | +0 | 8 / 8 |
| main | `src/main/cd_loader.c` | `func_800176DC` | 88 | Pa/0u | 29 | Pa/8u | 29 | +0 | 116 / 116 |
| main | `src/main/world_draw.c` | `Backdrop_draw_layers` | 1320 | Pa/32u | 293 | Da/32u | 260 | +33 | 1316 / 1320 |
| main | `src/main/world_draw.c` | `Map_walk_models_mode01` | 416 | Pa/32u | 5 | Pa/8u | 5 | +0 | 416 / 416 |
| main | `src/main/world_draw.c` | `Map_walk_models_mode23` | 416 | Pa/32u | 5 | Pa/8u | 5 | +0 | 416 / 416 |
| main | `src/main/model_tables.c` | `Effect_draw_queued_sprites` | 1172 | Pa/32u | 260 | Pa/8u | 260 | +0 | 1180 / 1180 |
| main | `src/main/actor_math.c` | `Model_block_draw` | 984 | Pa/32u | 240 | Da/32u | 234 | +6 | 992 / 984 |
| main | `src/main/pool_bearing.c` | `Pool_flush_pending_frees` | 328 | Pa/0u | 46 | Pa/0s | 46 | +0 | 328 / 328 |
| main | `src/main/nearobj_collide.c` | `Nearobj_collide_pairs` | 416 | Pa/32u | 76 | Pa/8u | 76 | +0 | 416 / 416 |
| main | `src/main/nearobj_collide.c` | `Nearobj_pair_collide` | 2060 | Pa/32u | 557 | Pa/8u | 557 | +0 | 2360 / 2360 |
| main | `src/main/nearobj_collide.c` | `Nearobj_pick_screen_centre` | 1444 | Pa/32u | 355 | Da/32u | 327 | +28 | 1420 / 1416 |
| main | `src/main/fog_chase.c` | `Actor_test_pool_room` | 244 | Pa/32u | 39 | Pa/8u | 39 | +0 | 240 / 240 |
| main | `src/main/camera.c` | `Camera_build_orbit_matrix` | 880 | Pa/32u | 51 | Pa/8u | 51 | +0 | 880 / 880 |
| main | `src/main/camera.c` | `Stage_idx_apply_choices` | 1068 | Pa/32u | 245 | Pa/8u | 245 | +0 | 1088 / 1088 |
| main | `src/main/stage_fx.c` | `Stage_effect_pickup_test` | 296 | Pa/32u | 0 | Pa/8u | 0 | +0 | 296 / 296 |
| main | `src/main/stage_fx.c` | `Stage_fade_step` | 1296 | Pa/32u | 324 | Pa/8u | 324 | +0 | 1296 / 1296 |
| main | `src/main/stage_fx.c` | `StgFx_step_effect` | 592 | Pa/32u | 126 | Ea/32u | 112 | +14 | 576 / 568 |
| main | `src/main/effect_scale_radial.c` | `Effect_scale_start` | 848 | Pa/32u | 212 | Pa/8u | 212 | +0 | 848 / 848 |
| main | `src/main/collide_moji_hud.c` | `Hud_draw_weapon_gauge` | 520 | Pa/32u | 96 | Pa/8u | 96 | +0 | 516 / 516 |
| main | `src/main/collide_moji_hud.c` | `Map_part_collide` | 9532 | Pa/32u | 2348 | Pa/8u | 2348 | +0 | 9064 / 9064 |
| main | `src/main/collide_moji_hud.c` | `Moji_cmd_B8_answer_list_build` | 928 | Pa/32u | 118 | Pa/8u | 118 | +0 | 920 / 920 |
| main | `src/main/collide_moji_hud.c` | `Moji_cmd_CE_name_entry` | 1316 | Pa/32u | 0 | Pa/8u | 0 | +0 | 1316 / 1316 |
| main | `src/main/collide_moji_hud.c` | `Moji_cmd_call_selected` | 112 | Pa/32u | 23 | Pa/8u | 23 | +0 | 120 / 120 |
| main | `src/main/start_menu.c` | `Start_pair_digits_draw` | 236 | Pa/0u | 61 | Ca/0u | 60 | +1 | 248 / 248 |
| main | `src/main/start_menu.c` | `Start_strip_digits_draw` | 240 | Pa/0u | 62 | Pa/8u | 62 | +0 | 252 / 252 |
| main | `src/main/request_screen_fx.c` | `Player_step_request` | 704 | Pa/32u | 0 | Pa/16u | 0 | +0 | 704 / 704 |
| main | `src/main/memcard_save.c` | `Score_records_init` | 396 | Pa/32u | 97 | Da/32u | 96 | +1 | 372 / 376 |
| shl_05 | `src/ovl/shl_05/landing_shot.c` | `Shl05_initialize_shot` | 616 | Pa/0u | 0 | Pa/0s | 0 | +0 | 616 / 616 |
| shl_09 | `src/ovl/shl_09/attached_effect.c` | `Shl09_update_attachment_matrix` | 732 | Pa/0u | 0 | Pa/0s | 0 | +0 | 732 / 732 |
| st00 | `src/ovl/st00/stage_entry_and_intro_cues.c` | `Stg_entry_setup` | 524 | Pa/0u | 130 | Pa/0s | 130 | +0 | 524 / 524 |
| st00 | `src/ovl/st00/ruin_objects.c` | `Stg_breakable_tip_over` | 432 | Pa/0u | 0 | Pa/0s | 0 | +0 | 432 / 432 |
| st00 | `src/ovl/st00/ruin_objects.c` | `Stg_scaling_object_init` | 224 | Pa/0u | 4 | Pa/0s | 4 | +0 | 224 / 224 |
| st02 | `src/ovl/st02/opening_flight_scene.c` | `Stg_scene_phase_step` | 360 | Pa/0u | 12 | Pa/0s | 12 | +0 | 360 / 360 |
| st02 | `src/ovl/st02/opening_flight_scene.c` | `Stg_scene_step_start` | 792 | Pa/0u | 197 | Pa/0s | 197 | +0 | 804 / 804 |
| st03 | `src/ovl/st03/area_spawns_and_forest_scenes.c` | `St03_step_area_2_scene_select` | 724 | Pa/0u | 102 | Pa/0s | 102 | +0 | 728 / 728 |
| st04 | `src/ovl/st04/area_spawns_and_near_actors.c` | `St04_step_player_message_scene` | 548 | Pa/0u | 0 | Pa/0s | 0 | +0 | 548 / 548 |
| st05 | `src/ovl/st05/vertical_scene_actors.c` | `Stg_run_turn_countdown` | 304 | Pa/0u | 76 | Pa/0s | 76 | +0 | 304 / 304 |
| st05 | `src/ovl/st05/leashed_route_actors.c` | `Stg_init_support_choice_actor` | 324 | Pa/0u | 68 | Pa/0s | 68 | +0 | 356 / 356 |
| st05 | `src/ovl/st05/stage_objects.c` | `Stg_hit_spin_step` | 980 | Pa/0u | 28 | Pa/0s | 28 | +0 | 964 / 964 |
| st05 | `src/ovl/st05/stage_objects.c` | `Stg_spawn_player_orbit_shot` | 368 | Pa/0u | 0 | Pa/0s | 0 | +0 | 368 / 368 |
| st05 | `src/ovl/st05/trial_opening.c` | `St05_set_message_value_by_count` | 204 | Pa/0u | 0 | Pa/0s | 0 | +0 | 204 / 204 |
| st05 | `src/ovl/st05/timed_trial.c` | `St05_step_message_35` | 432 | Pa/0u | 0 | Pa/0s | 0 | +0 | 432 / 432 |
| st06 | `src/ovl/st06/path_movers_and_talkers.c` | `Stg_path_mover_step` | 1232 | Pa/0u | 304 | Pa/0s | 304 | +0 | 1232 / 1232 |
| st06 | `src/ovl/st06/flyers_and_routes.c` | `Stg_linked_slot_create` | 276 | Pa/0u | 0 | Pa/0s | 0 | +0 | 276 / 276 |
| st07 | `src/ovl/st07/attract_demo.c` | `Stg_entry_setup` | 348 | Pa/0u | 10 | Pa/0s | 10 | +0 | 348 / 348 |
| st09 | `src/ovl/st09/ground_attacker.c` | `St09_init_ground_offset_actor` | 356 | Pa/0u | 4 | Pa/0s | 4 | +0 | 356 / 356 |
| st09 | `src/ovl/st09/tile_triggers_and_shootables.c` | `Stg_spawn_pass_class21` | 924 | Pa/0u | 228 | Pb/0u | 228 | +0 | 880 / 884 |
| st0a | `src/ovl/st0a/woods_boss.c` | `Stg_woods_boss_step_circle` | 1092 | Pa/0u | 4 | Pa/0s | 4 | +0 | 1092 / 1092 |
| st0b | `src/ovl/st0b/effects_and_shots.c` | `Stg_aim_state_start` | 372 | Pa/0u | 27 | Pa/0s | 27 | +0 | 364 / 364 |
| st0b | `src/ovl/st0b/effects_and_shots.c` | `Stg_fx_spawn_radial_burst` | 520 | Pa/0u | 124 | Ea/0u | 116 | +8 | 540 / 528 |
| st0d | `src/ovl/st0d/boat_shop_scenes.c` | `Stg_aim_state_start` | 372 | Pa/0u | 27 | Pa/0s | 27 | +0 | 364 / 364 |
| st0e | `src/ovl/st0e/switches_and_objects.c` | `Stg_fx_sparks_update` | 864 | Pa/0u | 168 | Pa/0s | 168 | +0 | 904 / 904 |
| st0e | `src/ovl/st0e/switches_and_objects.c` | `Stg_fx_spawn_radial_burst` | 520 | Pa/0u | 154 | Da/0u | 149 | +5 | 656 / 696 |
| st0e | `src/ovl/st0e/switches_and_objects.c` | `Stg_init_entry_object` | 1084 | Pa/0u | 0 | Pa/0s | 0 | +0 | 1084 / 1084 |
| st13 | `src/ovl/st13/objects_and_actors.c` | `Stg_actor_variant_step` | 2324 | Pa/0u | 0 | Pa/0s | 0 | +0 | 2324 / 2324 |
| st13 | `src/ovl/st13/objects_and_actors.c` | `Stg_init_entry_object` | 1084 | Pa/0u | 0 | Pa/0s | 0 | +0 | 1084 / 1084 |
| st14 | `src/ovl/st14/stage_objects.c` | `Stg_fx_sparks_update` | 864 | Pa/0u | 168 | Pa/0s | 168 | +0 | 904 / 904 |
| st14 | `src/ovl/st14/stage_objects.c` | `Stg_init_entry_object` | 1084 | Pa/0u | 0 | Pa/0s | 0 | +0 | 1084 / 1084 |
| st14 | `src/ovl/st14/boss_and_lake_group.c` | `St14_step_walk_and_turn` | 1076 | Pa/0u | 266 | Pa/0s | 266 | +0 | 1076 / 1076 |
| st17 | `src/ovl/st17/orbit_actor.c` | `St17_cursor_effect_start` | 280 | Pa/0u | 19 | Pa/0s | 19 | +0 | 284 / 284 |
| st17 | `src/ovl/st17/point_actors_shots.c` | `St17_draw_sphere_quads` | 496 | Pa/0u | 122 | Pa/0s | 122 | +0 | 472 / 472 |
| st17 | `src/ovl/st17/air_battle_timeline.c` | `Stg_spawn_linked_records` | 1096 | Pa/0u | 197 | Pa/0s | 197 | +0 | 1092 / 1092 |
| st19 | `src/ovl/st19/near_actors_and_gun_foes.c` | `St19_step_aim_release_child` | 912 | Pa/0u | 222 | Da/0u | 219 | +3 | 888 / 896 |
| st19 | `src/ovl/st19/near_actors_and_gun_foes.c` | `St19_step_point_fx_then_flag` | 440 | Pa/0u | 107 | Pa/0s | 107 | +0 | 412 / 412 |
| st1a | `src/ovl/st1a/title_sequence.c` | `Stg_transition_step` | 532 | Pa/0u | 132 | Pa/0s | 132 | +0 | 532 / 532 |
| st1a | `src/ovl/st1a/boss_and_shots.c` | `Stg_colour_fade_step` | 436 | Pa/0u | 8 | Pa/0s | 8 | +0 | 436 / 436 |
| st1a | `src/ovl/st1a/boss_and_shots.c` | `Stg_colour_fade_step_alt` | 436 | Pa/0u | 8 | Pa/0s | 8 | +0 | 436 / 436 |
| st1a | `src/ovl/st1a/boss_and_shots.c` | `Stg_init_scaled_motion` | 684 | Pa/0u | 91 | Pa/0s | 91 | +0 | 680 / 680 |
| st1a | `src/ovl/st1a/boss_and_shots.c` | `Stg_step_scaled_motion` | 704 | Pa/0u | 46 | Pa/0s | 46 | +0 | 704 / 704 |
| st1a | `src/ovl/st1a/effects.c` | `Stg_fx_sparks_update` | 864 | Pa/0u | 168 | Pa/0s | 168 | +0 | 904 / 904 |
| st1a | `src/ovl/st1a/effects.c` | `Stg_place_owner_orbit_sprite` | 536 | Pa/0u | 63 | Pa/0s | 63 | +0 | 500 / 500 |
| st1d | `src/ovl/st1d/stage_entry_and_path_actor.c` | `St1d_step_burst_then_fade` | 520 | Pa/0u | 130 | Ca/0u | 129 | +1 | 512 / 476 |
| st1d | `src/ovl/st1d/stage_entry_and_path_actor.c` | `Stg_entry_setup` | 360 | Pa/0u | 0 | Pa/0s | 0 | +0 | 360 / 360 |
| st1d | `src/ovl/st1d/gunner_and_patrol.c` | `Stg_init_object_with_children` | 404 | Pa/0u | 0 | Pa/0s | 0 | +0 | 404 / 404 |
| st1d | `src/ovl/st1d/key_door.c` | `Stg_spawn_pass_nodes` | 1248 | Pa/0u | 113 | Pa/0s | 113 | +0 | 1252 / 1252 |
| st1e | `src/ovl/st1e/sprite_scroll_textures.c` | `Stg_scroll_sprite_list` | 512 | Pa/0u | 130 | Ca/0u | 125 | +5 | 524 / 512 |
| support | `src/ovl/support/support_screen.c` | `Support_draw_weapon_list` | 2920 | Pa/0u | 720 | Pa/0s | 720 | +0 | 2868 / 2868 |

## All cells

Each row follows grid order. NxK means K successive scores of N. E marks a compile or extraction error.

| Unit/file | Function | Differing words |
|---|---|---|
| logo/main_80011A64 | `Logo_fade_setup` | 107x2 111x2 107x4 121x8 107x2 111x2 107x4 120x8 |
| main/game | `Boot_start_title_task` | 10x4 0x2 12x8 10x4 0x2 12x8 10x4 0x2 12x8 10x4 0x2 12x8 14x4 15x2 13x8 14x4 15x2 13x8 14x4 15x2 13x8 14x4 15x2 13x8 10x4 0x2 12x8 10x4 0x2 12x8 10x4 0x2 12x8 10x4 0x2 12x8 14x4 15x2 14x12 15x2 14x12 15x2 14x12 15x2 14x8 |
| main/game_states | `Screen_curtain_draw` | 80x4 82x2 80x12 82x2 80x12 82x2 80x12 82x2 80x12 79x2 80x12 79x2 80x12 79x2 80x12 79x2 80x12 82x2 80x12 82x2 80x12 82x2 80x12 82x2 80x12 79x2 80x12 79x2 80x12 79x2 80x12 79x2 80x8 |
| main/game_states | `Stack_restore_scratchpad` | 6x224 |
| main/game_states | `Stack_switch_scratchpad` | 8x224 |
| main/cd_loader | `Cd_flush_marked_image_pages` | 38x224 |
| main/cd_loader | `Cd_read_buffer_start` | 55x4 56x2 55x8 56x14 55x4 56x2 55x12 56x2 55x8 56x56 55x4 56x2 55x8 56x14 55x4 56x2 55x12 56x2 55x8 56x4 55x2 56x12 55x2 56x12 55x2 56x12 55x2 56x8 |
| main/cd_loader | `Cd_state_read_chunks` | 800x4 804x10 800x4 804x10 800x4 804x10 798x2 800x2 804x2 805x6 801x2 805x2 801x2 805x2 807x6 805x4 801x2 805x2 807x6 805x4 801x2 805x2 807x6 805x2 804x2 801x2 805x2 807x8 801x2 799x2 803x8 805x2 801x2 799x2 803x8 805x2 801x2 799x2 803x8 805x2 801x2 799x2 803x2 804x6 803x2 805x2 801x2 805x2 807x6 805x4 801x2 805x2 807x6 805x4 801x2 805x2 807x6 805x2 804x2 801x2 805x2 807x8 |
| main/cd_loader | `Cd_state_read_range` | 168x2 166x2 71x2 168x10 166x2 81x2 168x10 166x2 71x2 168x10 166x2 71x2 168x10 166x2 162x2 168x12 162x2 168x10 166x2 162x2 168x10 166x2 162x2 168x8 169x2 167x2 74x2 169x10 167x2 84x2 169x10 167x2 74x2 169x10 167x2 74x2 169x10 166x2 162x2 169x10 168x2 162x2 169x10 166x2 162x2 169x10 166x2 162x2 169x8 |
| main/cd_loader | `Cd_supervise` | 81x2 82x2 44x2 80x8 81x2 82x2 44x2 80x8 81x2 82x2 44x2 80x8 81x2 82x2 44x2 82x10 80x2 71x2 82x10 80x2 71x2 82x10 80x2 71x2 82x10 80x2 71x2 82x8 81x2 82x2 44x2 80x8 81x2 82x2 44x2 80x8 81x2 82x2 44x2 80x8 81x2 82x2 44x2 82x8 81x2 80x2 69x2 82x8 81x2 80x2 69x2 82x8 81x2 80x2 69x2 82x8 81x2 80x2 69x2 83x8 |
| main/cd_loader | `Load_screen_close_ring` | 402x4 233x2 402x12 239x2 402x12 233x2 402x12 233x2 402x8 401x6 399x8 401x6 399x8 401x6 399x8 401x6 399x8 402x4 158x2 402x12 166x2 402x12 158x2 402x12 158x2 402x8 401x6 399x8 401x6 399x8 401x6 399x8 401x6 399x8 |
| main/cd_loader | `Load_screen_spin_step` | 182x4 168x2 182x8 183x4 168x2 183x8 182x4 168x2 182x12 168x2 182x8 177x4 197x2 178x8 179x4 197x2 179x8 177x4 197x2 178x8 177x4 197x2 178x8 187x4 168x2 187x12 168x2 187x12 168x2 187x12 168x2 187x8 175x4 197x2 176x8 177x4 198x2 178x8 175x4 197x2 176x8 175x4 197x2 176x8 |
| main/cd_loader | `Memory_clear_mask_bits` | 7x224 |
| main/cd_loader | `Memory_copy_blocks16` | 20x224 |
| main/cd_loader | `Memory_range_clear` | 7x224 |
| main/cd_loader | `Memory_range_is_clear` | 3x168 8x56 |
| main/cd_loader | `Memory_range_zero` | 5x224 |
| main/cd_loader | `Sound_init` | 89x4 30x2 89x8 92x4 38x2 92x8 89x4 30x2 89x12 30x2 89x8 95x4 91x2 95x8 99x4 94x2 99x8 95x4 91x2 95x12 91x2 95x8 89x4 30x2 89x8 92x4 38x2 92x8 89x4 30x2 89x12 30x2 89x8 96x4 91x2 96x8 100x4 94x2 100x8 96x4 91x2 96x12 91x2 96x8 |
| main/cd_loader | `Sound_mixer_step` | 242x4 27x2 242x12 31x2 242x12 27x2 242x12 27x2 242x8 244x4 247x2 244x12 247x2 244x12 247x2 244x12 247x2 244x8 241x4 247x2 241x12 247x2 241x12 247x2 241x12 247x2 241x8 244x4 245x2 244x12 245x2 244x12 245x2 244x12 245x2 244x8 |
| main/cd_loader | `Sound_stop_used_slots` | 42x224 |
| main/cd_loader | `Stack_restore_high` | 6x224 |
| main/cd_loader | `Stack_switch_high` | 20x224 |
| main/cd_loader | `func_800176DC` | 29x224 |
| main/world_draw | `Backdrop_draw_layers` | 293x14 294x14 293x28 299x14 300x14 299x28 260x14 261x14 260x28 310x14 311x14 310x28 |
| main/world_draw | `Map_walk_models_mode01` | 5x56 23x56 50x56 21x56 |
| main/world_draw | `Map_walk_models_mode23` | 5x56 23x56 50x56 21x56 |
| main/model_tables | `Effect_draw_queued_sprites` | 260x14 261x14 260x28 289x4 287x2 289x8 290x4 288x2 290x8 289x4 287x2 289x12 287x2 289x8 275x56 286x4 290x2 286x8 287x4 291x2 287x8 286x4 290x2 286x12 290x2 286x8 |
| main/actor_math | `Model_block_draw` | 240x112 234x56 239x56 |
| main/pool_bearing | `Pool_flush_pending_frees` | 82x4 46x2 82x12 46x2 82x12 46x2 82x12 46x2 82x68 63x2 82x12 63x2 82x12 63x2 82x12 63x2 82x64 |
| main/nearobj_collide | `Nearobj_collide_pairs` | 76x4 92x2 76x8 78x4 94x2 78x8 76x4 92x2 76x12 92x2 76x8 99x4 102x2 99x8 100x4 103x2 100x8 99x4 102x2 99x12 102x2 99x8 76x4 92x2 76x8 78x4 94x2 78x8 76x4 92x2 76x12 92x2 76x8 98x4 101x2 98x8 99x4 102x2 99x8 98x4 101x2 98x12 101x2 98x8 |
| main/nearobj_collide | `Nearobj_pair_collide` | 557x56 583x56 579x56 584x56 |
| main/nearobj_collide | `Nearobj_pick_screen_centre` | 355x56 343x4 356x2 343x12 356x2 343x12 356x2 343x12 356x2 343x8 327x4 345x2 327x8 328x4 345x2 328x8 327x4 345x2 327x12 345x2 327x8 345x4 359x2 345x12 359x2 345x12 359x2 345x12 359x2 345x8 |
| main/fog_chase | `Actor_test_pool_room` | 39x14 40x14 39x28 58x56 50x56 58x56 |
| main/camera | `Camera_build_orbit_matrix` | 51x4 185x2 51x12 185x2 51x12 185x2 51x12 185x2 51x8 208x4 211x2 199x8 208x4 211x2 199x8 208x4 211x2 199x8 208x4 211x2 199x8 70x4 185x2 70x12 185x2 70x12 185x2 70x12 185x2 70x8 211x4 213x2 211x12 213x2 211x12 213x2 211x12 213x2 211x8 |
| main/camera | `Stage_idx_apply_choices` | 245x14 257x14 245x28 253x56 245x14 257x14 245x28 251x14 255x14 251x28 |
| main/stage_fx | `Stage_effect_pickup_test` | 0x14 1x14 0x28 54x14 55x14 54x28 0x14 1x14 0x28 56x14 57x14 56x28 |
| main/stage_fx | `Stage_fade_step` | 324x56 326x56 324x56 326x56 |
| main/stage_fx | `StgFx_step_effect` | 126x56 129x56 128x56 112x14 114x14 112x28 |
| main/effect_scale_radial | `Effect_scale_start` | 212x56 213x56 212x112 |
| main/collide_moji_hud | `Hud_draw_weapon_gauge` | 96x4 119x2 96x8 98x4 120x2 98x8 96x4 119x2 96x12 119x2 96x8 109x4 132x2 109x8 110x4 132x2 110x8 109x4 132x2 109x12 132x2 109x8 96x4 119x2 96x8 98x4 120x2 98x8 96x4 119x2 96x12 119x2 96x8 107x4 131x2 107x8 108x4 131x2 108x8 107x4 131x2 107x12 131x2 107x8 |
| main/collide_moji_hud | `Map_part_collide` | 2348x56 2358x56 2349x56 2358x56 |
| main/collide_moji_hud | `Moji_cmd_B8_answer_list_build` | 118x4 239x2 118x8 126x4 239x2 126x8 118x4 239x2 118x12 239x2 118x8 233x4 239x2 233x12 239x2 233x12 239x2 233x12 239x2 233x8 184x4 238x2 184x8 185x4 238x2 185x8 184x4 238x2 184x12 238x2 184x8 234x4 241x2 234x12 241x2 234x12 241x2 234x12 241x2 234x8 |
| main/collide_moji_hud | `Moji_cmd_CE_name_entry` | 0x4 314x2 0x8 24x4 315x2 24x8 0x4 314x2 0x12 314x2 0x8 272x4 325x2 272x8 275x4 325x2 275x8 272x4 325x2 272x12 325x2 272x8 135x4 316x2 135x8 149x4 318x2 149x8 135x4 316x2 135x12 316x2 135x8 271x4 324x2 271x8 274x4 324x2 274x8 271x4 324x2 271x12 324x2 271x8 |
| main/collide_moji_hud | `Moji_cmd_call_selected` | 23x4 25x2 23x12 25x2 23x12 25x2 23x12 25x2 23x12 27x2 23x12 27x2 23x12 27x2 23x12 27x2 23x12 25x2 23x12 25x2 23x12 25x2 23x12 25x2 23x8 26x4 30x2 26x12 30x2 26x12 30x2 26x12 30x2 26x8 |
| main/start_menu | `Start_pair_digits_draw` | 61x56 60x56 61x56 60x56 |
| main/start_menu | `Start_strip_digits_draw` | 62x224 |
| main/request_screen_fx | `Player_step_request` | 11x6 0x8 16x6 6x8 11x6 0x8 11x6 0x8 170x6 168x8 170x6 168x8 170x6 168x8 170x6 168x8 11x6 0x8 16x6 6x8 11x6 0x8 11x6 0x8 170x6 168x8 170x6 168x8 170x6 168x8 170x6 168x8 |
| main/memcard_save | `Score_records_init` | 97x112 96x56 99x56 |
| shl_05/landing_shot | `Shl05_initialize_shot` | 0x2 5x2 0x4 134x8 11x2 16x2 11x4 144x8 |
| shl_09/attached_effect | `Shl09_update_attachment_matrix` | 0x2 6x2 0x4 179x8 40x2 46x2 40x4 179x8 |
| st00/stage_entry_and_intro_cues | `Stg_entry_setup` | 130x2 134x2 130x14 134x2 130x12 |
| st00/ruin_objects | `Stg_breakable_tip_over` | 0x2 7x2 0x4 12x2 18x2 12x4 59x2 62x2 59x4 15x2 21x2 15x4 |
| st00/ruin_objects | `Stg_scaling_object_init` | 4x2 6x2 4x4 29x2 31x2 29x4 4x2 6x2 4x4 32x2 34x2 32x4 |
| st02/opening_flight_scene | `Stg_scene_phase_step` | 12x2 17x2 12x4 77x2 79x2 77x4 14x2 19x2 14x4 77x2 79x2 77x4 |
| st02/opening_flight_scene | `Stg_scene_step_start` | 197x32 |
| st03/area_spawns_and_forest_scenes | `St03_step_area_2_scene_select` | 102x2 127x2 102x4 173x8 102x2 127x2 102x4 173x8 |
| st04/area_spawns_and_near_actors | `St04_step_player_message_scene` | 0x2 10x2 0x4 123x8 1x2 11x2 1x4 124x8 |
| st05/vertical_scene_actors | `Stg_run_turn_countdown` | 76x8 77x8 76x16 |
| st05/leashed_route_actors | `Stg_init_support_choice_actor` | 68x2 70x2 68x4 70x2 72x2 70x4 68x2 70x2 68x4 70x8 |
| st05/stage_objects | `Stg_hit_spin_step` | 28x2 36x2 28x4 204x2 205x2 204x4 32x2 40x2 32x4 205x2 206x2 205x4 |
| st05/stage_objects | `Stg_spawn_player_orbit_shot` | 0x2 4x2 0x4 52x2 54x2 52x4 12x2 16x2 12x4 52x2 54x2 52x4 |
| st05/trial_opening | `St05_set_message_value_by_count` | 0x2 1x2 0x4 49x8 19x2 20x2 19x4 44x8 |
| st05/timed_trial | `St05_step_message_35` | 0x2 7x2 0x4 87x2 90x2 87x4 0x2 7x2 0x4 88x2 91x2 88x4 |
| st06/path_movers_and_talkers | `Stg_path_mover_step` | 304x8 308x8 306x8 307x8 |
| st06/flyers_and_routes | `Stg_linked_slot_create` | 0x2 4x2 0x4 58x8 0x2 4x2 0x4 57x8 |
| st07/attract_demo | `Stg_entry_setup` | 10x2 69x2 10x4 79x8 10x2 69x2 10x4 81x8 |
| st09/ground_attacker | `St09_init_ground_offset_actor` | 4x2 11x2 4x4 90x8 4x2 11x2 4x4 89x8 |
| st09/tile_triggers_and_shootables | `Stg_spawn_pass_class21` | 228x8 229x2 230x2 229x6 228x2 229x4 228x2 229x2 228x4 |
| st0a/woods_boss | `Stg_woods_boss_step_circle` | 4x2 17x2 4x4 164x2 175x2 164x4 102x2 107x2 102x4 171x2 182x2 171x4 |
| st0b/effects_and_shots | `Stg_aim_state_start` | 27x2 33x2 27x4 63x2 65x2 63x4 36x2 40x2 36x4 63x2 65x2 63x4 |
| st0b/effects_and_shots | `Stg_fx_spawn_radial_burst` | 124x2 125x2 124x4 117x2 118x2 117x4 124x2 125x2 124x4 116x2 117x2 116x4 |
| st0d/boat_shop_scenes | `Stg_aim_state_start` | 27x2 33x2 27x4 63x2 65x2 63x4 36x2 40x2 36x4 63x2 65x2 63x4 |
| st0e/switches_and_objects | `Stg_fx_sparks_update` | 168x8 171x8 183x8 170x8 |
| st0e/switches_and_objects | `Stg_fx_spawn_radial_burst` | 154x2 155x2 154x4 158x2 159x2 158x4 149x2 150x2 149x4 157x2 158x2 157x4 |
| st0e/switches_and_objects | `Stg_init_entry_object` | 0x2 28x2 0x4 260x2 264x2 260x4 0x2 28x2 0x4 260x2 264x2 260x4 |
| st13/objects_and_actors | `Stg_actor_variant_step` | 0x2 68x2 0x4 528x2 532x2 528x4 544x2 545x2 544x4 528x2 532x2 528x4 |
| st13/objects_and_actors | `Stg_init_entry_object` | 0x2 28x2 0x4 260x2 264x2 260x4 0x2 28x2 0x4 260x2 264x2 260x4 |
| st14/stage_objects | `Stg_fx_sparks_update` | 168x8 171x8 183x8 170x8 |
| st14/stage_objects | `Stg_init_entry_object` | 0x2 28x2 0x4 260x2 264x2 260x4 0x2 28x2 0x4 260x2 264x2 260x4 |
| st14/boss_and_lake_group | `St14_step_walk_and_turn` | 266x8 267x8 270x8 266x8 |
| st17/orbit_actor | `St17_cursor_effect_start` | 19x2 28x2 19x4 58x2 64x2 58x4 19x2 28x2 19x4 58x2 64x2 58x4 |
| st17/point_actors_shots | `St17_draw_sphere_quads` | 122x8 124x8 122x8 124x8 |
| st17/air_battle_timeline | `Stg_spawn_linked_records` | 197x2 199x2 197x4 273x8 197x2 199x2 197x4 274x8 |
| st19/near_actors_and_gun_foes | `St19_step_aim_release_child` | 222x16 219x2 220x2 219x4 222x8 |
| st19/near_actors_and_gun_foes | `St19_step_point_fx_then_flag` | 107x8 109x8 107x16 |
| st1a/title_sequence | `Stg_transition_step` | 132x8 133x8 132x8 133x8 |
| st1a/boss_and_shots | `Stg_colour_fade_step` | 8x8 34x8 30x8 37x8 |
| st1a/boss_and_shots | `Stg_colour_fade_step_alt` | 8x8 34x8 30x8 37x8 |
| st1a/boss_and_shots | `Stg_init_scaled_motion` | 91x2 93x2 91x4 124x2 125x2 124x4 91x2 93x2 91x4 144x8 |
| st1a/boss_and_shots | `Stg_step_scaled_motion` | 46x2 56x2 46x4 109x2 116x2 109x4 48x2 58x2 48x4 123x2 130x2 123x4 |
| st1a/effects | `Stg_fx_sparks_update` | 168x8 171x8 183x8 170x8 |
| st1a/effects | `Stg_place_owner_orbit_sprite` | 63x8 127x8 71x8 127x8 |
| st1d/stage_entry_and_path_actor | `St1d_step_burst_then_fade` | 130x8 129x8 130x8 129x8 |
| st1d/stage_entry_and_path_actor | `Stg_entry_setup` | 0x2 75x2 0x4 80x8 0x2 75x2 0x4 82x8 |
| st1d/gunner_and_patrol | `Stg_init_object_with_children` | 0x2 5x2 0x4 2x2 7x2 2x4 0x2 5x2 0x4 33x2 38x2 33x4 |
| st1d/key_door | `Stg_spawn_pass_nodes` | 113x2 236x2 113x4 308x2 309x2 308x4 121x2 238x2 121x4 308x2 309x2 308x4 |
| st1e/sprite_scroll_textures | `Stg_scroll_sprite_list` | 130x8 125x8 130x8 127x8 |
| support/support_screen | `Support_draw_weapon_list` | 720x2 723x2 720x4 728x8 720x2 723x2 720x4 725x8 |

## Ranked promotion trials

For each file try the cell shared by the most improved functions at their minima, then prefer lower residual and greater total gain. Rank trials by residual, shared count, size gap and gain. Check linked code and all siblings before considering a file override.

1. `src/main/game.c` — `Boot_start_title_task`: **needs a D1 / `absolute_externs` ruling (user), not a promotion try.** Pa/0u leaves 0 (down 12, 64/64 B), but the -G0 zero is the absolute addressing of `D_80098AA8/AAC/AB0` (52 B with three gp stores at the pinned -G32, 64 B at -G0): [mainfresh1](hard-m7-mainfresh1.md#2026-11-22-m7-mainretry6-r1) measured that diagnostic -G0 build and found the zero needs absolute externs at AA8/AAC/AB0, an unapproved D1 change; [fnlmain8](hard-m7-fnlmain8.md#main-functional-pass-8-m7-fnlmain8-second-attempt-after-fnlmain7) and [fnlmain10](hard-m7-fnlmain10.md#linked-census-and-merge-dispositions) keep it at "D — await ruling".
2. `src/main/cd_loader.c` — try **Pd/8u** on `Cd_read_buffer_start` (55 left, down 1, 200/228 B). Also best for `Cd_state_read_chunks`.
3. `src/main/start_menu.c` — try **Ca/0u** on `Start_pair_digits_draw` (60 left, down 1, 248/236 B).
4. `src/main/game_states.c` — try **Ca/0u** on `Screen_curtain_draw` (79 left, down 3, 320/324 B).
5. `src/main/memcard_save.c` — try **Da/32u** on `Score_records_init` (96 left, down 1, 376/396 B).
6. `src/main/stage_fx.c` — try **Ea/32u** on `StgFx_step_effect` (112 left, down 14, 568/592 B).
7. `src/ovl/st0b/effects_and_shots.c` — try **Ea/0u** on `Stg_fx_spawn_radial_burst` (116 left, down 8, 528/520 B).
8. `src/ovl/st1e/sprite_scroll_textures.c` — try **Ca/0u** on `Stg_scroll_sprite_list` (125 left, down 5, 512/512 B).
9. `src/ovl/st1d/stage_entry_and_path_actor.c` — try **Ca/0u** on `St1d_step_burst_then_fade` (129 left, down 1, 476/520 B).
10. `src/ovl/st0e/switches_and_objects.c` — try **Da/0u** on `Stg_fx_spawn_radial_burst` (149 left, down 5, 696/520 B).
11. `src/ovl/st19/near_actors_and_gun_foes.c` — try **Da/0u** on `St19_step_aim_release_child` (219 left, down 3, 896/912 B).
12. `src/main/actor_math.c` — try **Da/32u** on `Model_block_draw` (234 left, down 6, 984/984 B).
13. `src/main/world_draw.c` — try **Da/32u** on `Backdrop_draw_layers` (260 left, down 33, 1320/1320 B).
14. `src/main/nearobj_collide.c` — try **Da/32u** on `Nearobj_pick_screen_centre` (327 left, down 28, 1416/1444 B).
