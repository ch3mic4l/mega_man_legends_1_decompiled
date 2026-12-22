# Fourth FUNCTIONAL permuter sweep

Pool at master `610404d70a` (permsweep4 submission revision). The retained summary has 109 pool rows; 105 have search job IDs and four failed preparation before a search. No promotable hit was accepted. The table records the historical sweep disposition: every row remains FUNCTIONAL for this sweep; later tier changes are listed below.

Sources: orchestrator-retained `~/.cache/mml-tmp/permsweep4-keep/summary.txt` and `state.json` (read-only, outside git). Scores are permuter scores, not linked comparisons or promotion evidence. Missing scores are unavailable, never zero.

## Search results

| ID | Unit and function | Bytes | MJS job | Best score | Result |
|---|---|---:|---|---:|---|
| F126 | `st00/scene_actors:Stg_step_sprite_sequences` | 312 | 261203-111705-cfc25a | 1602 | remains FUNCTIONAL |
| F127 | `st00/scene_actors:Stg_step_sprite_sequences_alt` | 312 | 261203-111930-d2e55d | 1597 | remains FUNCTIONAL |
| F006 | `main/game_states:Screen_curtain_draw` | 324 | 261203-122205-1f42f8 | 2425 | remains FUNCTIONAL |
| F125 | `st00/scene_actors:Stg_step_sequences_ab` | 360 | 261203-122213-aad121 | 1950 | remains FUNCTIONAL |
| F134 | `st02/opening_flight_scene:Stg_scene_phase_step` | 360 | 261203-122423-65503f | 300 | remains FUNCTIONAL |
| F136 | `st02/opening_flight_scene:Stg_step_sequences_ab` | 360 | 261203-122626-ff8cca | 1950 | remains FUNCTIONAL |
| F137 | `st02/opening_flight_scene:Stg_step_sequences_cd` | 360 | unavailable | unavailable | remains FUNCTIONAL; prep failed, no search |
| F101 | `main/scene_script:Camera_build_eye` | 368 | 261203-122911-0780fb | 1073 | remains FUNCTIONAL |
| F153 | `st05/trial_opening:St05_test_gate_crossed` | 372 | 261203-152912-bc60fa | 560 | remains FUNCTIONAL |
| F035 | `main/world_draw:Map_walk_models_mode01` | 416 | 261203-153337-e5f322 | 3046 | remains FUNCTIONAL |
| F036 | `main/world_draw:Map_walk_models_mode23` | 416 | unavailable | unavailable | remains FUNCTIONAL; prep failed, no search |
| F116 | `main/nearobj_collide:Nearobj_collide_pairs` | 416 | 261203-153356-8168fa | 2148 | remains FUNCTIONAL |
| F028 | `main/world_draw:Tile_draw_by_depth` | 424 | 261203-153919-a77080 | 6780 | remains FUNCTIONAL |
| F020 | `main/cd_loader:Sound_init` | 436 | 261203-153928-b5f899 | 130 | remains FUNCTIONAL |
| F045 | `main/world_draw:Mesh_draw_gouraud_tris` | 436 | 261203-153939-33e496 | unavailable | remains FUNCTIONAL; unavailable score (lost or empty search) |
| F219 | `st19/sparks_and_particles:St19_sparks_step_draw` | 436 | 261203-154148-7cc390 | 3018 | remains FUNCTIONAL |
| F078 | `main/collide_moji_hud:Map_clip_diamond` | 448 | 261203-154343-b126c5 | unavailable | remains FUNCTIONAL; unavailable score (lost or empty search) |
| F175 | `st0a/woods_boss:Stg_track_player_pitch` | 456 | 261203-154353-840297 | 55 | remains FUNCTIONAL |
| F187 | `st0c/turning_and_leashed_actors:Stg_track_player_pitch` | 456 | 261203-154549-dca925 | 55 | remains FUNCTIONAL |
| F195 | `st10/npcs_and_shooters:Stg_track_player_pitch` | 456 | 261203-154600-46ac5c | 60 | remains FUNCTIONAL |
| F224 | `st1a/foe_combat:St1a_choose_next_state` | 480 | 261203-154755-d00580 | 120 | remains FUNCTIONAL |
| F046 | `main/world_draw:Mesh_draw_gouraud_quads` | 484 | 261203-154805-c59c35 | unavailable | remains FUNCTIONAL; unavailable score (lost or empty search) |
| F215 | `st17/point_actors_shots:St17_draw_sphere_quads` | 496 | 261203-155002-8a93c5 | 1832 | remains FUNCTIONAL |
| F094 | `main/collide_moji_hud:Hud_draw_weapon_gauge` | 520 | 261203-155151-81a2a9 | 800 | remains FUNCTIONAL |
| F234 | `st1a/effects:Stg_place_owner_orbit_sprite` | 536 | 261203-132052-e79861 | 2636 | remains FUNCTIONAL |
| F133 | `st00/sprite_palette_anim:St00_palette_anim_step` | 540 | 261203-132103-72aa26 | 296 | remains FUNCTIONAL |
| F095 | `main/start_menu:Start_bar_draw` | 548 | 261203-155206-a11e9c | 210 | remains FUNCTIONAL |
| F120 | `main/fog_chase:Actor_pools_update_distances` | 552 | 261203-155418-dcab18 | 2520 | remains FUNCTIONAL |
| F091 | `main/collide_moji_hud:Moji_build_window_prims` | 556 | 261203-160038-b70513 | 2471 | remains FUNCTIONAL |
| F069 | `main/collide_moji_hud:Map_ground_height` | 572 | 261203-132731-40eafc | 1012 | remains FUNCTIONAL |
| F062 | `main/stage_fx:StgFx_step_effect` | 592 | 261203-133105-a1f7a8 | 1138 | remains FUNCTIONAL |
| F225 | `st1a/foe_combat:Stg_draw_radial_bands` | 680 | 261203-132741-952799 | 3283 | remains FUNCTIONAL |
| F226 | `st1a/boss_and_shots:Stg_init_scaled_motion` | 684 | 261203-133554-785519 | 1106 | remains FUNCTIONAL |
| F023 | `main/cd_loader:Cd_state_read_range` | 688 | 261203-133929-abe88f | 601 | remains FUNCTIONAL |
| F056 | `main/actor_anim:Math_steer_direction` | 696 | 261203-133739-c6e5ea | 3633 | remains FUNCTIONAL |
| F227 | `st1a/boss_and_shots:Stg_step_scaled_motion` | 704 | 261203-134137-6eb7dc | unavailable | remains FUNCTIONAL; unavailable score (lost or empty search) |
| F139 | `st03/area_spawns_and_forest_scenes:St03_step_area_2_scene_select` | 724 | 261203-134331-c5f5f5 | 450 | remains FUNCTIONAL |
| F156 | `st06/intro_cue_steps:St06_step_intro` | 728 | 261203-134530-d61b03 | 693 | remains FUNCTIONAL |
| F105 | `main/model_tables:Effect_draw_queued_squares` | 740 | unavailable | unavailable | remains FUNCTIONAL; prep failed, no search |
| F143 | `st04/gate_tour_actors:St04_step_face_player_message` | 744 | 261203-135059-eab96b | 1094 | remains FUNCTIONAL |
| F064 | `main/stage_fx:StgFx_spray` | 764 | 261203-134855-ecd94f | 46 | remains FUNCTIONAL |
| F070 | `main/collide_moji_hud:Map_probe_ceiling` | 764 | 261203-135430-15b444 | 2224 | remains FUNCTIONAL |
| F079 | `main/collide_moji_hud:Map_clip_octagon` | 764 | 261203-135754-52c437 | unavailable | remains FUNCTIONAL; unavailable score (lost or empty search) |
| F135 | `st02/opening_flight_scene:Stg_scene_step_start` | 792 | 261203-140136-95180e | 126 | remains FUNCTIONAL |
| F017 | `main/cd_loader:Load_screen_spin_step` | 796 | 261203-135943-c2aeb1 | 3873 | remains FUNCTIONAL |
| F066 | `main/effect_scale_radial:Effect_scale_start` | 848 | 261203-140147-90a9cf | 2684 | remains FUNCTIONAL |
| F033 | `main/world_draw:Scene_draw_step` | 852 | 261203-140353-68db95 | 10902 | remains FUNCTIONAL |
| F067 | `main/collide_moji_hud:func_80048EA4` | 872 | 261203-140730-2fcbcd | 292 | remains FUNCTIONAL |
| F248 | `support/support_screen:Support_draw_weapon_gauge` | 892 | 261203-140740-c1952e | unavailable | remains FUNCTIONAL; unavailable score (lost or empty search) |
| F217 | `st19/near_actors_and_gun_foes:St19_step_aim_release_child` | 912 | 261203-140749-2be802 | 3790 | remains FUNCTIONAL |
| F086 | `main/collide_moji_hud:Moji_cmd_B8_answer_list_build` | 928 | 261203-141201-0d83f7 | 1093 | remains FUNCTIONAL |
| F044 | `main/world_draw:Player_draw_prepare` | 932 | 261203-141439-2c770b | 6768 | remains FUNCTIONAL |
| F149 | `st05/stage_objects:St05_step_dash_to_point_face_player` | 956 | 261203-141452-8ccfb4 | 80 | remains FUNCTIONAL |
| F152 | `st05/stage_objects:Stg_hit_spin_step` | 980 | 261203-141820-1a7c68 | 460 | remains FUNCTIONAL |
| F109 | `main/model_tables:Model_block_draw` | 984 | 261203-142154-7663c9 | unavailable | remains FUNCTIONAL; unavailable score (lost or empty search) |
| F052 | `main/world_draw:Mesh_draw_colour_attributes` | 996 | 261203-142418-592881 | 21080 | remains FUNCTIONAL |
| F021 | `main/cd_loader:Sound_mixer_step` | 1024 | 261203-142428-203d44 | 110 | remains FUNCTIONAL |
| F072 | `main/collide_moji_hud:func_80049C54` | 1036 | 261203-143209-fc09d5 | 1149 | remains FUNCTIONAL |
| F099 | `main/memcard_save:Fx_grid_draw` | 1040 | 261203-160109-c2bb7b | 1736 | remains FUNCTIONAL |
| F060 | `main/camera:Stage_idx_apply_choices` | 1068 | 261203-143421-fe8799 | 745 | remains FUNCTIONAL |
| F049 | `main/world_draw:Model_draw_jointed_block` | 1072 | 261203-151939-486132 | 26535 | remains FUNCTIONAL |
| F210 | `st14/boss_and_lake_group:St14_step_walk_and_turn` | 1076 | 261203-151957-49cdc9 | 0 | remains FUNCTIONAL; refused private prototype [M11]/[P5] |
| F047 | `main/world_draw:Model_draw_block_bounded` | 1088 | 261203-152018-a93c57 | unavailable | remains FUNCTIONAL; unavailable score (lost or empty search) |
| F111 | `main/model_tables:func_8002EA50` | 1088 | 261203-160315-335dec | 1203 | remains FUNCTIONAL |
| F216 | `st17/air_battle_timeline:Stg_spawn_linked_records` | 1096 | 261203-161644-9898a6 | 226 | remains FUNCTIONAL |
| F071 | `main/collide_moji_hud:Map_wall_probe` | 1112 | 261203-161837-15a81f | 1170 | remains FUNCTIONAL |
| F076 | `main/collide_moji_hud:Map_edge_move` | 1136 | 261203-161848-20ce06 | 491 | remains FUNCTIONAL |
| F082 | `main/collide_moji_hud:Map_trigger_lookup` | 1140 | 261203-162737-ab2c3f | 620 | remains FUNCTIONAL |
| F051 | `main/world_draw:Mesh_draw_textured` | 1152 | 261203-162750-103fc2 | 23987 | remains FUNCTIONAL |
| F104 | `main/model_tables:Effect_draw_queued_sprites` | 1172 | 261203-163010-aaef80 | 27433 | remains FUNCTIONAL |
| F129 | `st00/ruin_objects:Stg_watch_update` | 1216 | 261203-163244-9dff99 | 2609 | remains FUNCTIONAL |
| F172 | `st09/tile_triggers_and_shootables:Stg_watch_update` | 1216 | 261203-163439-4ca60b | 2234 | remains FUNCTIONAL |
| F191 | `st0e/switches_and_objects:Stg_watch_update` | 1216 | 261203-163450-c987a5 | 1895 | remains FUNCTIONAL |
| F206 | `st14/stage_objects:Stg_watch_update` | 1216 | 261203-163647-25db01 | 2234 | remains FUNCTIONAL |
| F231 | `st1a/quad_actors_shutters:Stg_watch_update` | 1216 | 261203-163835-aab119 | 3025 | remains FUNCTIONAL |
| F240 | `st1d/key_door:Stg_watch_update` | 1216 | 261203-163846-308c94 | 2792 | remains FUNCTIONAL |
| F002 | `main/game:Debug_draw_crash_screen` | 1228 | 261203-164043-9c0959 | 10707 | remains FUNCTIONAL |
| F241 | `st1d/key_door:Stg_spawn_pass_nodes` | 1248 | 261203-164239-e14de2 | unavailable | remains FUNCTIONAL; unavailable score (lost or empty search) |
| F108 | `main/model_tables:Model_draw_jointed_unflagged` | 1252 | 261203-164252-32b216 | 28138 | remains FUNCTIONAL |
| F063 | `main/stage_fx:Stage_fade_step` | 1296 | unavailable | unavailable | remains FUNCTIONAL; prep failed, no search |
| F112 | `main/model_tables:func_8002EE90` | 1304 | 261203-164734-cbab54 | 1001 | remains FUNCTIONAL |
| F088 | `main/collide_moji_hud:Moji_cmd_CE_name_entry` | 1316 | 261203-164745-643331 | 440 | remains FUNCTIONAL |
| F032 | `main/world_draw:Backdrop_draw_layers` | 1320 | 261203-164943-e90308 | 4101 | remains FUNCTIONAL |
| F031 | `main/world_draw:Tile_split_quad` | 1344 | 261203-165435-2e4d66 | unavailable | remains FUNCTIONAL; unavailable score (lost or empty search) |
| F038 | `main/world_draw:Model_split_quad` | 1344 | 261203-165446-8712c6 | unavailable | remains FUNCTIONAL; unavailable score (lost or empty search) |
| F041 | `main/world_draw:Model_split_quad_copy` | 1344 | 261203-165642-b9fba8 | unavailable | remains FUNCTIONAL; unavailable score (lost or empty search) |
| F050 | `main/world_draw:Model_draw_billboard` | 1344 | 261203-170057-e78aee | 33746 | remains FUNCTIONAL |
| F117 | `main/nearobj_collide:Nearobj_pick_screen_centre` | 1444 | 261203-170108-df5725 | 15420 | remains FUNCTIONAL |
| F083 | `main/collide_moji_hud:Contact_test_object` | 1568 | 261203-170326-5440d7 | 77 | remains FUNCTIONAL |
| F084 | `main/collide_moji_hud:Contact_push_out` | 1620 | 261203-170518-32300f | unavailable | remains FUNCTIONAL; unavailable score (lost or empty search) |
| F018 | `main/cd_loader:Load_screen_close_ring` | 1624 | 261203-170713-d5232d | 1275 | remains FUNCTIONAL |
| F027 | `main/world_draw:Map_draw_tiles` | 1700 | 261203-170731-306907 | 1287 | remains FUNCTIONAL |
| F162 | `st08/area_spawns_and_score_scene:Stg_update_score_scene` | 1720 | 261203-170937-a00a88 | 60 | remains FUNCTIONAL |
| F029 | `main/world_draw:Tile_draw` | 1740 | 261203-171728-1490bd | unavailable | remains FUNCTIONAL; unavailable score (lost or empty search) |
| F054 | `main/world_draw:Mesh_draw_sequential_colours` | 1744 | 261203-171740-2a9af2 | 25603 | remains FUNCTIONAL |
| F053 | `main/world_draw:Mesh_draw_indexed_colours` | 1796 | 261203-171752-1431a7 | unavailable | remains FUNCTIONAL; unavailable score (lost or empty search) |
| F074 | `main/collide_moji_hud:Map_collide_move` | 1820 | 261203-174827-4b57d3 | 1944 | remains FUNCTIONAL |
| F090 | `main/collide_moji_hud:Moji_cmd_E9_number_entry` | 1828 | 261203-174840-31f5d9 | unavailable | remains FUNCTIONAL; unavailable score (lost or empty search) |
| F030 | `main/world_draw:Tile_draw_subdivided` | 1848 | 261203-175049-2125ab | unavailable | remains FUNCTIONAL; unavailable score (lost or empty search) |
| F085 | `main/collide_moji_hud:Moji_run_windows` | 1980 | 261203-175104-8ef986 | 1331 | remains FUNCTIONAL |
| F037 | `main/world_draw:Model_draw_entry_mode0` | 1988 | 261203-175309-7d7269 | 18405 | remains FUNCTIONAL |
| F042 | `main/world_draw:Model_draw_entry_mode3` | 1988 | 261203-175631-c2e903 | unavailable | remains FUNCTIONAL; unavailable score (lost or empty search) |
| F118 | `main/nearobj_collide:Nearobj_pair_collide` | 2060 | 261203-175648-bb8af5 | 21785 | remains FUNCTIONAL |
| F039 | `main/world_draw:Model_draw_entry_mode1` | 2072 | 261203-175911-ca9dfd | 20991 | remains FUNCTIONAL |
| F081 | `main/collide_moji_hud:Stage_trigger_test` | 2256 | 261203-182905-3fee04 | 301 | remains FUNCTIONAL |
| F040 | `main/world_draw:Model_draw_entry_mode2` | 2412 | 261203-183108-2293fc | 20053 | remains FUNCTIONAL |
| F247 | `support/support_screen:Support_draw_weapon_list` | 2920 | 261203-183119-68a4f7 | unavailable | remains FUNCTIONAL; unavailable score (lost or empty search) |
| F024 | `main/cd_loader:Cd_state_read_chunks` | 3236 | 261203-183309-b20f26 | 1955 | remains FUNCTIONAL |
| F075 | `main/collide_moji_hud:Map_part_collide` | 9532 | 261203-183452-545a7c | unavailable | remains FUNCTIONAL; unavailable score (lost or empty search) |

## Refused score-zero device

F210 `st14/boss_and_lake_group:St14_step_walk_and_turn`, search `261203-151957-49cdc9`, scored 0. The candidate redeclares `func_8002FEA4` as `volatile int`, a private prototype. This is the same refused device as the two November 30 hits recorded in [permsweep2](hard-m7-permsweep2.md) (the paragraph after the seed table): those used `unsigned int` / `volatile unsigned int` in place of the void declaration. Refused under [M11]/[P5]; no promotion or body edit.

## Preparation failures

F137, F036, F105 and F063 historically failed permuter start-file preparation; none has a search ID or score. One prep-only MJS job, `261204-112730-cb5620`, reran all four at checked revision `94c0fd4d17aca72d80ff7be44c8b03e201d41cba`; the diagnostic wrapper exited 0 after recording each attempt. No search ran. These later diagnostics do not replace the historical sweep results.

| ID | Prep-only result | Diagnosis at the checked revision |
|---|---|---|
| F137 | exit 2 | Start-file compile fails: `StgSeqEnt` is undeclared, followed by undeclared locals and parse errors in `Stg_step_sequences_cd`. |
| F036 | exit 2 | Start-file compile fails: `Model_draw_mode_handlers` and `ModelFn` are undeclared in `Map_walk_models_mode23`. |
| F105 | exit 0 | Preparation now succeeds: imported start score 20924; full-unit and single-function linked MATCH. Historical parse failure not reproduced; its original cause is not diagnosed. |
| F063 | exit 2 | Imported start score 0; single-function linked MATCH, full-unit 29 differing lines / score 145. Preparation refuses a start already matching the normal linked function: form work is needed. Historical parse failure not reproduced; its original cause is not diagnosed. |

## Searches without a score

The following search IDs are retained without a score (lost or empty); no successful result is inferred. State and collection exit are copied from `state.json`.

| ID | MJS search ID | Search state | Collection exit |
|---|---|---|---:|
| F045 | 261203-153939-33e496 | failed | 2 |
| F078 | 261203-154343-b126c5 | failed | 2 |
| F046 | 261203-154805-c59c35 | failed | 2 |
| F227 | 261203-134137-6eb7dc | failed | 2 |
| F079 | 261203-135754-52c437 | failed | 2 |
| F248 | 261203-140740-c1952e | failed | 2 |
| F109 | 261203-142154-7663c9 | failed | 2 |
| F047 | 261203-152018-a93c57 | failed | 2 |
| F241 | 261203-164239-e14de2 | failed | 2 |
| F031 | 261203-165435-2e4d66 | failed | 2 |
| F038 | 261203-165446-8712c6 | failed | 2 |
| F041 | 261203-165642-b9fba8 | failed | 2 |
| F084 | 261203-170518-32300f | lost | 2 |
| F029 | 261203-171728-1490bd | failed | 2 |
| F053 | 261203-171752-1431a7 | failed | 2 |
| F090 | 261203-174840-31f5d9 | failed | 2 |
| F030 | 261203-175049-2125ab | failed | 2 |
| F042 | 261203-175631-c2e903 | failed | 2 |
| F247 | 261203-183119-68a4f7 | failed | 2 |
| F075 | 261203-183452-545a7c | failed | 2 |

## Next-sweep seeds

Lowest non-zero priority rows from the brief:

| ID | Unit and function | Best score |
|---|---|---:|
| F175 | `st0a/woods_boss:Stg_track_player_pitch` | 55 |
| F187 | `st0c/turning_and_leashed_actors:Stg_track_player_pitch` | 55 |
| F195 | `st10/npcs_and_shooters:Stg_track_player_pitch` | 60 |
| F083 | `main/collide_moji_hud:Contact_test_object` | 77 |
| F149 | `st05/stage_objects:St05_step_dash_to_point_face_player` | 80 |
| F021 | `main/cd_loader:Sound_mixer_step` | 110 |
| F224 | `st1a/foe_combat:St1a_choose_next_state` | 120 |
| F135 | `st02/opening_flight_scene:Stg_scene_step_start` | 126 |
| F020 | `main/cd_loader:Sound_init` | 130 |

F064 `StgFx_spray` (46) was already promoted by opusform5: master `741b9f71c97c00df8d0ad7502aed7fca94938e34`, `src/main/stage_fx.c`, has `FAKEMATCH(param-copy, edited body)` above its definition. Exclude it from new FUNCTIONAL retries.

F162 `Stg_update_score_scene` (60) is **not** FAKEMATCH on that same verified master: `src/ovl/st08/area_spawns_and_score_scene.c` still labels it FUNCTIONAL and retains its `NON_MATCHING` guard. The fp7symview1 work did not establish the promotion claimed in this brief; the comment holds the two-view device pending FP7-Q1. Keep it FUNCTIONAL until the ruling and promotion are established. No tier changes are made here. Update (m7-postsweep1, 2026-12-06): FP7-Q1 had been answered on 2026-12-02 14:2x, option (b) `symbol-view`; the promotion landed later in `97e2102597` (`FAKEMATCH(symbol-view, addr-across-call)`, body unchanged), so F162 is FAKEMATCH on master now.
