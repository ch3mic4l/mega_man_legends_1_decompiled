# Second FUNCTIONAL permuter sweep

Inventory at `5449220e2a51b6f2d409f812b6a2c592ba39b3be`. The scratch ledger and ranked pool are `~/.cache/mml-tmp/permsweep2/ledger.tsv` and `pool.txt`. Linked differences and standalone permuter scores use different scales. The retained TSV now records the F169 ruling and the F170 and F210 seed sources shown below. A blank score means the search has yet to run.

The orchestrator closed this sweep on December 1 after job `j2921` completed four 25-minute local searches. All four exited 0. None reached score 0. The ledger covers 223 BASE functions: 82 exclusions and 141 pool rows. Of those 141, four were searched, four have compiled seeds ready for MJS, and 133 were deferred at closeout.

Job `j2921` ran from the lane root with `timeout 1700 nice env TMPDIR=/home/chris/.cache/mml-tmp/permsweep2 /home/chris/MML1-lane7/.venv/bin/python /home/chris/.cache/mml-tmp/permsweep2/batch.py run`. Its four workers used the project's `tools/permute.py` API directly on prepared seeds. Each called `run_permuter(root, directory, ['-j4', '--stop-on-zero'], 1500)`, with four search workers per seed (16 total) and a 25-minute search limit. The batch bypassed the `tools/permute.sh` entry point. The commands below give the child arguments after the wrapper added its scoring flags.

```sh
R=/home/chris/MML1-lane7
P="$R/.venv/bin/python"
S=/home/chris/.cache/mml-tmp/permsweep2
"$P" "$R/tools/decomp-permuter/permuter.py" "$S/F223/nonmatchings/St1a_actor_init_with_owner" -j4 --stop-on-zero --stack-diffs --no-ignore-branch-targets
"$P" "$R/tools/decomp-permuter/permuter.py" "$S/F026/nonmatchings/Map_draw_queued_tiles" -j4 --stop-on-zero --stack-diffs --no-ignore-branch-targets
"$P" "$R/tools/decomp-permuter/permuter.py" "$S/F128/nonmatchings/Stg_jump_toward_player_step" -j4 --stop-on-zero --stack-diffs --no-ignore-branch-targets
"$P" "$R/tools/decomp-permuter/permuter.py" "$S/F171/nonmatchings/Stg_jump_toward_player_step" -j4 --stop-on-zero --stack-diffs --no-ignore-branch-targets
```

| Completed search | Best standalone score | Result |
|---|---:|---|
| F223 st1a `St1a_actor_init_with_owner` | 5 | Seed remained best |
| F026 main `Map_draw_queued_tiles` | 6335 | Improved from 6635 |
| F128 st00 `Stg_jump_toward_player_step` | 30 | Seed remained best |
| F171 st09 `Stg_jump_toward_player_step` | 30 | Seed remained best |

The next MJS batch is stored under `~/.cache/mml-tmp/permsweep2/`. Each directory below contains the imported seed, compiler script and verified target object. Each row's `seed-body.c` and linked comparison in `linked.txt` sit alongside its `nonmatchings/` directory.

| Seed | Prepared directory relative to scratch | Linked lines | Linked score |
|---|---|---:|---:|
| F237 | `F237/nonmatchings/St1d_step_damage_dispatch` | 2 | 120 |
| F179 | `F179/nonmatchings/Stg_update_multi_part_actor` | 2 | 10 |
| F246 | `F246/nonmatchings/Shl_append_beam_segments` | 4 | 210 |
| F148 | `F148/nonmatchings/Stg_landing_sequence_step` | 4 | 70 |

Run each seed in MJS with `tools/permute_farm.py FUNC --unit UNIT --seed <prepared directory>/base.c` (m7-toolcarry3, `docs/mjs.md`). Only the seed's `base.c` is used; the job rebuilds `compile.sh`, the settings and `target.o` at the submitted revision. The proof run was F179: a 5-minute search, MJS job `261202-052048-25f160`, revision `958d1b1c69`, seed sha256 `d79b14ab…` recorded in `job.txt`. Its best permuter score was 20, with no 0, so the row stays open. F237, F246 and F148 have not been searched.

The two November 30 st14 `St14_step_walk_and_turn` hits (46unbfqp and 46x4pswp) redeclare the void callee `func_8002FEA4` as returning `unsigned int` / `volatile unsigned int` (a private prototype). Both call it as a statement. Refused under [M11]/[P5].

| ID | Unit and function | Bytes | Seed or exclusion | Verified seed lines | Job | Best score | Outcome |
|---|---|---:|---|---:|---|---:|---|
| F154 | st05/trial_opening:St05_set_message_value_by_count | 204 | P5/M31/M26 |  |  |  | Excluded |
| F121 | main/fog_chase:Actor_test_pool_room | 244 | fnlmain8 R1; P5/M6 |  |  |  | Excluded |
| F158 | st06/flyers_and_routes:Stg_linked_slot_create | 276 | P13/M27 |  |  |  | Excluded |
| F065 | main/stage_fx:Stage_effect_pickup_test | 296 | P5 |  |  |  | Excluded |
| F169 | st09/ground_objects:Stg_actor_init | 300 | M34/P5: private full-word overlay on halfword/byte fields ([F169](hard-m7-fnlstage7.md#stage-functional-pass-7)) |  |  |  | Excluded |
| F209 | st14/interactive_and_patrol_actors:Stg_actor_init | 300 | M34 (computed word with literal zero) |  |  |  | Excluded |
| F222 | st1a/ground_actors:Stg_actor_init | 300 | M34 (computed word with literal zero) |  |  |  | Excluded |
| F144 | st05/vertical_scene_actors:Stg_run_turn_countdown | 304 | M1; D2 (countdown ruling) |  |  |  | Excluded |
| F114 | main/pool_bearing:Pool_flush_pending_frees | 328 | fnlmain8 R1; M6/P5 |  |  |  | Excluded |
| F165 | st09/ground_attacker:St09_init_ground_offset_actor | 356 | P5/M34 |  |  |  | Excluded |
| F236 | st1d/stage_entry_and_path_actor:Stg_entry_setup | 360 | RB3/M27/P5 |  |  |  | Excluded |
| F182 | st0b/effects_and_shots:Stg_aim_state_start | 372 | M37 R2; 2026-11-29 retention ruling |  |  |  | Excluded |
| F170 | st09/ground_objects:Stg_enemy_hit_step | 384 | BASE NON_MATCHING, 4 linked lines ([nearretry3](hard-m7-nearretry3.md#near-row-retries-lane7-2026-12-01)); retain shared prototype and complete target vector |  |  |  | Deferred at orchestrator closeout |
| F239 | st1d/gunner_and_patrol:Stg_init_object_with_children | 404 | RB3/D7 |  |  |  | Excluded |
| F132 | st00/ruin_objects:Stg_breakable_tip_over | 432 | D1 (rotation-only MATRIX); P5 |  |  |  | Excluded |
| F155 | st05/timed_trial:St05_step_message_35 | 432 | P5/M6 |  |  |  | Excluded |
| F218 | st19/near_actors_and_gun_foes:St19_step_point_fx_then_flag | 440 | M33/M34/M35 |  |  |  | Excluded |
| F123 | st00/stage_entry_and_intro_cues:Stg_entry_setup | 524 | M27/P5 |  |  |  | Excluded |
| F220 | st1a/title_sequence:Stg_transition_step | 532 | P5/RB3 |  |  |  | Excluded |
| F142 | st04/area_spawns_and_near_actors:St04_step_player_message_scene | 548 | P5/M11/M34 |  |  |  | Excluded |
| F244 | shl_05/landing_shot:Shl05_initialize_shot | 616 | D3/D4/P5 |  |  |  | Excluded |
| F214 | st17/point_actors_shots:St17_init_random_drift_motion | 668 | P13/P5; P-Q1 signed-copy coverage |  |  |  | Excluded |
| F073 | main/collide_moji_hud:Map_probe_trigger_part | 696 | RB3/P5; fnlmain9 proposal |  |  |  | Excluded |
| F122 | main/request_screen_fx:Player_step_request | 704 | P5 (bound-overrun) |  |  |  | Excluded |
| F245 | shl_09/attached_effect:Shl09_update_attachment_matrix | 732 | D3/D4/P5 |  |  |  | Excluded |
| F057 | main/camera:Camera_build_orbit_matrix | 880 | fnlmain8 R1; M6/P5 |  |  |  | Excluded |
| F166 | st09/kind_actors:Stg_init_actor_with_children | 968 | RB3/P5; packed-copy ruling |  |  |  | Excluded |
| F192 | st0e/switches_and_objects:Stg_init_entry_object | 1084 | P5/D1/P13/M31 |  |  |  | Excluded |
| F200 | st13/objects_and_actors:Stg_init_entry_object | 1084 | dualentry2 file reservation |  |  |  | Excluded |
| F207 | st14/stage_objects:Stg_init_entry_object | 1084 | P5/D1/P13/M31 |  |  |  | Excluded |
| F177 | st0a/woods_boss:Stg_woods_boss_step_circle | 1092 | RB2/P5 |  |  |  | Excluded |
| F157 | st06/path_movers_and_talkers:Stg_path_mover_step | 1232 | D6/P5 |  |  |  | Excluded |
| F140 | st03/forest_dialog_lead:St03_step_idle | 28 | dualentry2 file reservation |  |  |  | Excluded |
| F223 | st1a/actor_chaser:St1a_actor_init_with_owner | 76 | nearretry2 byte phase reload | 1 | j2921 | 5 | 25 min; no zero |
| F141 | st03/forest_dialog_lead:Stg_face_near_obj_step | 192 | dualentry2 file reservation |  |  |  | Excluded |
| F026 | main/world_draw:Map_draw_queued_tiles | 380 | fnlmain9 narrow then widen tile | 1 | j2921 | 6335 | 25 min; no zero |
| F238 | st1d/stage_entry_and_path_actor:St1d_step_burst_then_fade | 520 | P5/RB3 |  |  |  | Excluded |
| F167 | st09/kind_actors:Stg_slot_hit_reaction | 576 | RB3/P5/M11 |  |  |  | Excluded |
| F128 | st00/scene_actors:Stg_jump_toward_player_step | 836 | position-owner-order | 1 | j2921 | 30 | 25 min; no zero |
| F171 | st09/slam_and_throwables:Stg_jump_toward_player_step | 836 | position-owner-order | 1 | j2921 | 30 | 25 min; no zero |
| F168 | st09/ground_objects:Stg_interactive_object_state | 1080 | fp5fam1 file reservation |  |  |  | Excluded |
| F012 | main/cd_loader:Memory_range_zero | 20 | FM8-R R4 |  |  |  | Excluded |
| F138 | st02/opening_flight_scene:Stg_init_sequence_actor_cd | 132 | P5/M11/M16 |  |  |  | Excluded |
| F237 | st1d/stage_entry_and_path_actor:St1d_step_damage_dispatch | 1304 | hard-m7-fnlstage11-variants.md ### byte-threshold-local (2 recorded lines) | 2 |  |  | Compiled, target verified, ready for MJS |
| F179 | st0b/scene_and_near_actors:Stg_update_multi_part_actor | 2076 | hard-m7-nearpass1-variants.md ### held-brightness-reproduction (2 recorded lines) | 2 |  |  | Compiled, target verified, ready for MJS |
| F014 | main/cd_loader:Memory_range_is_clear | 40 | FM8-R R4 |  |  |  | Excluded |
| F005 | main/game_states:Stack_restore_scratchpad | 24 | M29; scratchpad stack switch requires assembly (nearretry4) |  |  |  | Excluded |
| F013 | main/cd_loader:Memory_range_clear | 24 | FM8-R R4 |  |  |  | Excluded |
| F009 | main/cd_loader:Stack_restore_high | 24 | FM8-R R4 |  |  |  | Excluded |
| F087 | main/collide_moji_hud:Moji_cmd_call_selected | 112 | permhits1 decision |  |  |  | Excluded |
| F205 | st13/objects_and_actors:Stg_enemy_hit_step | 384 | dualentry2 file reservation |  |  |  | Excluded |
| F246 | shl_0d/segmented_beam:Shl_append_beam_segments | 776 | hard-m7-fnlstage11-variants.md ### separate-loop-endpoints (4 recorded lines) | 4 |  |  | Compiled, target verified, ready for MJS |
| F148 | st05/stage_objects:Stg_landing_sequence_step | 792 | nearpass1 shared-height-helper | 4 |  |  | Compiled, target verified, ready for MJS |
| F210 | st14/boss_and_lake_group:St14_step_walk_and_turn | 1076 | BASE NON_MATCHING, 4 linked lines ([fnlstage11 P129](hard-m7-fnlstage11.md#stage-functional-pass-11)); retain shared void prototype |  |  |  | Deferred at orchestrator closeout |
| F150 | st05/stage_objects:Stg_spawn_player_orbit_shot | 368 | D10/M1 |  |  |  | Excluded |
| F149 | st05/stage_objects:St05_step_dash_to_point_face_player | 956 | BASE NON_MATCHING |  |  |  | Deferred at orchestrator closeout |
| F241 | st1d/key_door:Stg_spawn_pass_nodes | 1248 | BASE NON_MATCHING |  |  |  | Deferred at orchestrator closeout |
| F004 | main/game_states:Stack_switch_scratchpad | 32 | M29; scratchpad stack switch requires assembly (nearretry4) |  |  |  | Excluded |
| F131 | st00/ruin_objects:Stg_scaling_object_init | 224 | M26/M33; named retention ruling |  |  |  | Excluded |
| F176 | st0a/woods_boss:Stg_launch_from_third_point | 260 | BASE NON_MATCHING |  |  |  | Deferred at orchestrator closeout |
| F188 | st0c/turning_and_leashed_actors:Stg_launch_from_third_point | 260 | BASE NON_MATCHING |  |  |  | Deferred at orchestrator closeout |
| F198 | st11/npcs_and_shooters:Stg_launch_from_third_point | 260 | hard-m7-fnlstage11-variants.md ### coordinate-halfword-sequence (6 recorded lines) (candidate awaiting verification) |  |  |  | Deferred at orchestrator closeout |
| F108 | main/model_tables:Model_draw_jointed_unflagged | 1252 | hard-m7-fnlmain8-variants.md ### mdju1-literal-address (6 recorded lines) (candidate awaiting verification) |  |  |  | Deferred at orchestrator closeout |
| F015 | main/cd_loader:Memory_clear_mask_bits | 52 | FM8-R R4 |  |  |  | Excluded |
| F196 | st10/npcs_and_shooters:Stg_launch_from_third_point | 260 | hard-m7-fnlstage11-variants.md ### coordinate-halfword-sequence (7 recorded lines) (candidate awaiting verification) |  |  |  | Deferred at orchestrator closeout |
| F115 | main/pool_bearing:func_80031D5C | 112 | hard-m7-fnlmain10-variants.md ### negate-limit-in-place (8 recorded lines) (candidate awaiting verification) |  |  |  | Deferred at orchestrator closeout |
| F229 | st1a/boss_and_shots:Stg_colour_fade_step | 436 | permhits1 decision |  |  |  | Excluded |
| F230 | st1a/boss_and_shots:Stg_colour_fade_step_alt | 436 | permhits1 decision |  |  |  | Excluded |
| F058 | main/camera:Camera_scene_reset | 588 | BASE NON_MATCHING |  |  |  | Deferred at orchestrator closeout |
| F003 | main/game:Boot_start_title_task | 64 | D1 (compiler gate) |  |  |  | Excluded |
| F213 | st17/orbit_actor:St17_cursor_effect_start | 280 | BASE NON_MATCHING |  |  |  | Deferred at orchestrator closeout |
| F161 | st07/attract_demo:Stg_entry_setup | 348 | P5 (bound-overrun) |  |  |  | Excluded |
| F134 | st02/opening_flight_scene:Stg_scene_phase_step | 360 | BASE NON_MATCHING |  |  |  | Deferred at orchestrator closeout |
| F001 | logo/main_80011A64:Logo_fade_setup | 480 | M34/M27/P5 |  |  |  | Excluded |
| F083 | main/collide_moji_hud:Contact_test_object | 1568 | hard-m7-fnlmain11-variants.md ### release-return-through-result (9 recorded lines) (candidate awaiting verification) |  |  |  | Deferred at orchestrator closeout |
| F212 | st14/boss_and_lake_group:St14_stop_at_crossing_fx_tail | 56 | dualentry2 file reservation |  |  |  | Excluded |
| F107 | main/model_tables:Model_draw_jointed_pools_unflagged | 144 | mainq1 Q2 (assembler); fnltriage1 |  |  |  | Excluded |
| F201 | st13/objects_and_actors:func_8010D9F8 | 60 | dualentry2 file reservation |  |  |  | Excluded |
| F135 | st02/opening_flight_scene:Stg_scene_step_start | 792 | BASE NON_MATCHING |  |  |  | Deferred at orchestrator closeout |
| F235 | st1a/terminal_messages:Stg_player_in_box | 104 | hard-m7-fnlstage11-variants.md ### byte-cell-and-delta (15 recorded lines) (candidate awaiting verification) |  |  |  | Deferred at orchestrator closeout |
| F072 | main/collide_moji_hud:func_80049C54 | 1036 | BASE NON_MATCHING |  |  |  | Deferred at orchestrator closeout |
| F038 | main/world_draw:Model_split_quad | 1344 | hard-m7-fnlmain11-variants.md ### live-first-row-u (15 recorded lines) (candidate awaiting verification) |  |  |  | Deferred at orchestrator closeout |
| F146 | st05/leashed_route_actors:Stg_init_support_choice_actor | 324 | P5 (partial-overlap UB) |  |  |  | Excluded |
| F119 | main/nearobj_slots:Player_start_hit_effect | 452 | hard-m7-fnlmain10-variants.md ### retain-count (17 recorded lines) (candidate awaiting verification) |  |  |  | Deferred at orchestrator closeout |
| F175 | st0a/woods_boss:Stg_track_player_pitch | 456 | BASE NON_MATCHING |  |  |  | Deferred at orchestrator closeout |
| F187 | st0c/turning_and_leashed_actors:Stg_track_player_pitch | 456 | BASE NON_MATCHING |  |  |  | Deferred at orchestrator closeout |
| F195 | st10/npcs_and_shooters:Stg_track_player_pitch | 456 | BASE NON_MATCHING |  |  |  | Deferred at orchestrator closeout |
| F041 | main/world_draw:Model_split_quad_copy | 1344 | hard-m7-fnlmain11-variants.md ### live-first-row-u (17 recorded lines) (candidate awaiting verification) |  |  |  | Deferred at orchestrator closeout |
| F010 | main/cd_loader:Memory_copy_blocks16 | 56 | FM8-R R4 |  |  |  | Excluded |
| F019 | main/cd_loader:Sound_stop_used_slots | 168 | P5; fnlmain8 R3 bounds |  |  |  | Excluded |
| F028 | main/world_draw:Tile_draw_by_depth | 424 | hard-m7-fnlmain6-variants.md ### depth-lwc-z (19 recorded lines) (candidate awaiting verification) |  |  |  | Deferred at orchestrator closeout |
| F007 | main/cd_loader:Stack_switch_high | 80 | FM8-R R4 |  |  |  | Excluded |
| F035 | main/world_draw:Map_walk_models_mode01 | 416 | BASE NON_MATCHING |  |  |  | Deferred at orchestrator closeout |
| F036 | main/world_draw:Map_walk_models_mode23 | 416 | BASE NON_MATCHING |  |  |  | Deferred at orchestrator closeout |
| F095 | main/start_menu:Start_bar_draw | 548 | hard-m7-fnlmain7-variants.md ### texture-after-color (19 recorded lines) (candidate awaiting verification) |  |  |  | Deferred at orchestrator closeout |
| F067 | main/collide_moji_hud:func_80048EA4 | 872 | BASE NON_MATCHING |  |  |  | Deferred at orchestrator closeout |
| F204 | st13/objects_and_actors:Stg_chase_player_timed | 208 | dualentry2 file reservation |  |  |  | Excluded |
| F016 | main/cd_loader:Fade_draw_overlay | 268 | BASE NON_MATCHING |  |  |  | Deferred at orchestrator closeout |
| F022 | main/cd_loader:Cd_read_buffer_start | 228 | BASE NON_MATCHING |  |  |  | Deferred at orchestrator closeout |
| F228 | st1a/boss_and_shots:St1a_step_spinning_fade | 300 | BASE NON_MATCHING |  |  |  | Deferred at orchestrator closeout |
| F025 | main/cd_loader:Cd_supervise | 336 | M6; compiler D1 ruling |  |  |  | Excluded |
| F189 | st0d/boat_shop_scenes:Stg_aim_state_start | 372 | M37 R2; 2026-11-29 retention ruling |  |  |  | Excluded |
| F203 | st13/objects_and_actors:Stg_actor_variant_step | 2324 | dualentry2 file reservation |  |  |  | Excluded |
| F224 | st1a/foe_combat:St1a_choose_next_state | 480 | hard-m7-fnlstage11-variants.md ### hold-filtered-weight (24 recorded lines) (candidate awaiting verification) |  |  |  | Deferred at orchestrator closeout |
| F064 | main/stage_fx:StgFx_spray | 764 | hard-m7-fnlmain7-variants.md ### count-row-odds (4 recorded lines) (candidate awaiting verification) |  |  |  | Deferred at orchestrator closeout |
| F216 | st17/air_battle_timeline:Stg_spawn_linked_records | 1096 | hard-m7-fnlstage8-variants.md ### sample-child-position (25 recorded lines) (candidate awaiting verification) |  |  |  | Deferred at orchestrator closeout |
| F094 | main/collide_moji_hud:Hud_draw_weapon_gauge | 520 | hard-m7-fnlmain11-variants.md ### pass9-scoped-inner-x-copy (26 recorded lines) (candidate awaiting verification) |  |  |  | Deferred at orchestrator closeout |
| F133 | st00/sprite_palette_anim:St00_palette_anim_step | 540 | BASE NON_MATCHING |  |  |  | Deferred at orchestrator closeout |
| F211 | st14/boss_and_lake_group:St14_spawn_crossing_fx | 112 | dualentry2 file reservation |  |  |  | Excluded |
| F008 | main/cd_loader:func_800176DC | 88 | FM8-R R4 |  |  |  | Excluded |
| F069 | main/collide_moji_hud:Map_ground_height | 572 | BASE NON_MATCHING |  |  |  | Deferred at orchestrator closeout |
| F046 | main/world_draw:Mesh_draw_gouraud_quads | 484 | hard-m7-fnlmain11-variants.md ### independent-record-cursors (31 recorded lines) (candidate awaiting verification) |  |  |  | Deferred at orchestrator closeout |
| F043 | main/world_draw:Actor_draw_all | 500 | M27/RB3 |  |  |  | Excluded |
| F100 | main/memcard_save:Score_records_init | 396 | M34; cast-word ruling |  |  |  | Excluded |
| F126 | st00/scene_actors:Stg_step_sprite_sequences | 312 | hard-m7-opuspass4-variants.md ### F126 fix-round diagnostic (5 recorded lines) (candidate awaiting verification) |  |  |  | Deferred at orchestrator closeout |
| F127 | st00/scene_actors:Stg_step_sprite_sequences_alt | 312 | hard-m7-opuspass4-variants.md ### F127 fix-round diagnostic (5 recorded lines) (candidate awaiting verification) |  |  |  | Deferred at orchestrator closeout |
| F088 | main/collide_moji_hud:Moji_cmd_CE_name_entry | 1316 | hard-m7-opuspass4-variants.md ### F088 retained best (28 recorded lines) (candidate awaiting verification) |  |  |  | Deferred at orchestrator closeout |
| F139 | st03/area_spawns_and_forest_scenes:St03_step_area_2_scene_select | 724 | hard-m7-opuspass4-variants.md ### F139 fix-round diagnostic (13 recorded lines) (candidate awaiting verification) |  |  |  | Deferred at orchestrator closeout |
| F011 | main/cd_loader:Cd_flush_marked_image_pages | 152 | FM8-R R4 |  |  |  | Excluded |
| F020 | main/cd_loader:Sound_init | 436 | BASE NON_MATCHING |  |  |  | Deferred at orchestrator closeout |
| F125 | st00/scene_actors:Stg_step_sequences_ab | 360 | hard-m7-opuspass4-variants.md ### F125 retained best (12 recorded lines) (candidate awaiting verification) |  |  |  | Deferred at orchestrator closeout |
| F082 | main/collide_moji_hud:Map_trigger_lookup | 1140 | hard-m7-opuspass4-variants.md ### F082 retained best (34 recorded lines) (candidate awaiting verification) |  |  |  | Deferred at orchestrator closeout |
| F215 | st17/point_actors_shots:St17_draw_sphere_quads | 496 | hard-m7-fnlstage11-variants.md ### signed-radius-and-mode-depth (41 recorded lines) (candidate awaiting verification) |  |  |  | Deferred at orchestrator closeout |
| F124 | st00/interactive_objects:Stg_interactive_object_state | 1080 | fp5fam1 under review |  |  |  | Excluded |
| F221 | st1a/ground_actors:Stg_interactive_object_state | 1080 | fp5fam1 under review |  |  |  | Excluded |
| F242 | st1d/interactive_object:Stg_interactive_object_state | 1080 | fp5fam1 under review |  |  |  | Excluded |
| F062 | main/stage_fx:StgFx_step_effect | 592 | BASE NON_MATCHING |  |  |  | Deferred at orchestrator closeout |
| F104 | main/model_tables:Effect_draw_queued_sprites | 1172 | hard-m7-fnlmain8-variants.md ### eds-far-local (44 recorded lines) (candidate awaiting verification) |  |  |  | Deferred at orchestrator closeout |
| F226 | st1a/boss_and_shots:Stg_init_scaled_motion | 684 | hard-m7-fnlstage8-variants.md ### declared-reset-fields (45 recorded lines) (candidate awaiting verification) |  |  |  | Deferred at orchestrator closeout |
| F136 | st02/opening_flight_scene:Stg_step_sequences_ab | 360 | hard-m7-opuspass4-variants.md ### F136 retained best (12 recorded lines) (candidate awaiting verification) |  |  |  | Deferred at orchestrator closeout |
| F137 | st02/opening_flight_scene:Stg_step_sequences_cd | 360 | hard-m7-opuspass4-variants.md ### F137 fix-round diagnostic (4 recorded lines) (candidate awaiting verification) |  |  |  | Deferred at orchestrator closeout |
| F085 | main/collide_moji_hud:Moji_run_windows | 1980 | hard-m7-fnlmain6-variants.md ### windows-slot-mask (45 recorded lines) (candidate awaiting verification) |  |  |  | Deferred at orchestrator closeout |
| F227 | st1a/boss_and_shots:Stg_step_scaled_motion | 704 | hard-m7-fnlstage11-variants.md ### derive-saved-height-from-fixed (47 recorded lines) (candidate awaiting verification) |  |  |  | Deferred at orchestrator closeout |
| F156 | st06/intro_cue_steps:St06_step_intro | 728 | hard-m7-fnlstage3-variants.md ### packed countdown quad (47 recorded lines) (candidate awaiting verification) |  |  |  | Deferred at orchestrator closeout |
| F234 | st1a/effects:Stg_place_owner_orbit_sprite | 536 | hard-m7-fnlstage11-variants.md ### capture-geometry-index-at-final-trig (48 recorded lines) (candidate awaiting verification) |  |  |  | Deferred at orchestrator closeout |
| F021 | main/cd_loader:Sound_mixer_step | 1024 | hard-m7-fnlmain7-variants.md ### original-snapshot (13 recorded lines) (candidate awaiting verification) |  |  |  | Deferred at orchestrator closeout |
| F153 | st05/trial_opening:St05_test_gate_crossed | 372 | BASE NON_MATCHING |  |  |  | Deferred at orchestrator closeout |
| F045 | main/world_draw:Mesh_draw_gouraud_tris | 436 | hard-m7-fnlmain11-variants.md ### preconsume-packet-record (39 recorded lines) (candidate awaiting verification) |  |  |  | Deferred at orchestrator closeout |
| F116 | main/nearobj_collide:Nearobj_collide_pairs | 416 | hard-m7-fnlmain10-variants.md ### initialize-with-memset (51 recorded lines) (candidate awaiting verification) |  |  |  | Deferred at orchestrator closeout |
| F091 | main/collide_moji_hud:Moji_build_window_prims | 556 | hard-m7-fnlmain11-variants.md ### flat-pair-end-cursor (44 recorded lines) (candidate awaiting verification) |  |  |  | Deferred at orchestrator closeout |
| F060 | main/camera:Stage_idx_apply_choices | 1068 | hard-m7-fnlmain8-variants.md ### sia-pair-tijk-wij (42 recorded lines) (candidate awaiting verification) |  |  |  | Deferred at orchestrator closeout |
| F098 | main/start_menu:Start_pair_digits_draw | 236 | hard-m7-fnlmain10-variants.md ### leading-zero-input (53 recorded lines) (candidate awaiting verification) |  |  |  | Deferred at orchestrator closeout |
| F076 | main/collide_moji_hud:Map_edge_move | 1136 | hard-m7-fnlmain11-variants.md ### component-delta-pointers (33 recorded lines) (candidate awaiting verification) |  |  |  | Deferred at orchestrator closeout |
| F120 | main/fog_chase:Actor_pools_update_distances | 552 | hard-m7-fnlmain7-variants.md ### base-count (45 recorded lines) (candidate awaiting verification) |  |  |  | Deferred at orchestrator closeout |
| F097 | main/start_menu:Start_strip_digits_draw | 240 | hard-m7-fnlmain7-variants.md ### guard-quotient (59 recorded lines) (candidate awaiting verification) |  |  |  | Deferred at orchestrator closeout |
| F243 | st1e/sprite_scroll_textures:Stg_scroll_sprite_list | 512 | RB3/P5 |  |  |  | Excluded |
| F023 | main/cd_loader:Cd_state_read_range | 688 | BASE NON_MATCHING |  |  |  | Deferred at orchestrator closeout |
| F101 | main/scene_script:Camera_build_eye | 368 | BASE NON_MATCHING |  |  |  | Deferred at orchestrator closeout |
| F111 | main/model_tables:func_8002EA50 | 1088 | hard-m7-fnlmain7-variants.md ### base (66 recorded lines) (candidate awaiting verification) |  |  |  | Deferred at orchestrator closeout |
| F086 | main/collide_moji_hud:Moji_cmd_B8_answer_list_build | 928 | hard-m7-fnlmain6-variants.md ### b835-return-arm (69 recorded lines) (candidate awaiting verification) |  |  |  | Deferred at orchestrator closeout |
| F084 | main/collide_moji_hud:Contact_push_out | 1620 | hard-m7-fnlmain11-variants.md ### snapshot-and-box-owner (63 recorded lines) (candidate awaiting verification) |  |  |  | Deferred at orchestrator closeout |
| F143 | st04/gate_tour_actors:St04_step_face_player_message | 744 | BASE NON_MATCHING |  |  |  | Deferred at orchestrator closeout |
| F066 | main/effect_scale_radial:Effect_scale_start | 848 | hard-m7-fnlmain7-variants.md ### shared-snapshot (71 recorded lines) (candidate awaiting verification) |  |  |  | Deferred at orchestrator closeout |
| F219 | st19/sparks_and_particles:St19_sparks_step_draw | 436 | hard-m7-fnlstage8-variants.md ### advance-at-z (65 recorded lines) (candidate awaiting verification) |  |  |  | Deferred at orchestrator closeout |
| F183 | st0b/effects_and_shots:Stg_fx_spawn_radial_burst | 520 | D17 (ps1-split dominance) |  |  |  | Excluded |
| F070 | main/collide_moji_hud:Map_probe_ceiling | 764 | BASE NON_MATCHING |  |  |  | Deferred at orchestrator closeout |
| F147 | st05/stage_objects:Stg_route_choose_move_state | 928 | hard-m7-fnlstage3-variants.md ### named state byte clear (73 recorded lines) (candidate awaiting verification) |  |  |  | Deferred at orchestrator closeout |
| F006 | main/game_states:Screen_curtain_draw | 324 | hard-m7-fnlmain10-variants.md ### volatile-height (68 recorded lines) (candidate awaiting verification) |  |  |  | Deferred at orchestrator closeout |
| F152 | st05/stage_objects:Stg_hit_spin_step | 980 | BASE NON_MATCHING |  |  |  | Deferred at orchestrator closeout |
| F191 | st0e/switches_and_objects:Stg_watch_update | 1216 | BASE NON_MATCHING |  |  |  | Deferred at orchestrator closeout |
| F206 | st14/stage_objects:Stg_watch_update | 1216 | BASE NON_MATCHING |  |  |  | Deferred at orchestrator closeout |
| F048 | main/world_draw:Model_draw_jointed_pools | 432 | mainq1 Q2 (assembler); fnltriage1 |  |  |  | Excluded |
| F078 | main/collide_moji_hud:Map_clip_diamond | 448 | hard-m7-fnlmain11-variants.md ### halfword-array-bounds-copy (81 recorded lines) (candidate awaiting verification) |  |  |  | Deferred at orchestrator closeout |
| F071 | main/collide_moji_hud:Map_wall_probe | 1112 | BASE NON_MATCHING |  |  |  | Deferred at orchestrator closeout |
| F194 | st0e/switches_and_objects:Stg_fx_sparks_update | 864 | P2/D17 |  |  |  | Excluded |
| F208 | st14/stage_objects:Stg_fx_sparks_update | 864 | P2/D17 |  |  |  | Excluded |
| F232 | st1a/effects:Stg_fx_sparks_update | 864 | P2/D17 |  |  |  | Excluded |
| F056 | main/actor_anim:Math_steer_direction | 696 | hard-m7-fnlmain7-variants.md ### candidate-pointer (92 recorded lines) (candidate awaiting verification) |  |  |  | Deferred at orchestrator closeout |
| F199 | st13/objects_and_actors:Stg_watch_update | 1216 | dualentry2 file reservation |  |  |  | Excluded |
| F231 | st1a/quad_actors_shutters:Stg_watch_update | 1216 | BASE NON_MATCHING |  |  |  | Deferred at orchestrator closeout |
| F240 | st1d/key_door:Stg_watch_update | 1216 | BASE NON_MATCHING |  |  |  | Deferred at orchestrator closeout |
| F093 | main/collide_moji_hud:Hud_step | 1128 | BASE NON_MATCHING |  |  |  | Deferred at orchestrator closeout |
| F129 | st00/ruin_objects:Stg_watch_update | 1216 | BASE NON_MATCHING |  |  |  | Deferred at orchestrator closeout |
| F172 | st09/tile_triggers_and_shootables:Stg_watch_update | 1216 | BASE NON_MATCHING |  |  |  | Deferred at orchestrator closeout |
| F027 | main/world_draw:Map_draw_tiles | 1700 | BASE NON_MATCHING |  |  |  | Deferred at orchestrator closeout |
| F110 | main/model_tables:Pool_reset_actor_pools | 680 | hard-m7-fnlmain7-variants.md ### offset-advance (84 recorded lines) (candidate awaiting verification) |  |  |  | Deferred at orchestrator closeout |
| F033 | main/world_draw:Scene_draw_step | 852 | hard-m7-fnlmain6-variants.md ### scene-projection-source (102 recorded lines) (candidate awaiting verification) |  |  |  | Deferred at orchestrator closeout |
| F225 | st1a/foe_combat:Stg_draw_radial_bands | 680 | hard-m7-fnlstage11-variants.md ### combat-block-origin (108 recorded lines) (candidate awaiting verification) |  |  |  | Deferred at orchestrator closeout |
| F044 | main/world_draw:Player_draw_prepare | 932 | hard-m7-fnlmain6-variants.md ### player-colour-accumulate (106 recorded lines) (candidate awaiting verification) |  |  |  | Deferred at orchestrator closeout |
| F162 | st08/area_spawns_and_score_scene:Stg_update_score_scene | 1720 | BASE NON_MATCHING |  |  |  | Deferred at orchestrator closeout |
| F145 | st05/leashed_route_actors:Stg_update_paired_actor | 1388 | BASE NON_MATCHING |  |  |  | Deferred at orchestrator closeout |
| F063 | main/stage_fx:Stage_fade_step | 1296 | hard-m7-fnlmain7-variants.md ### scope (61 recorded lines) (candidate awaiting verification) |  |  |  | Deferred at orchestrator closeout |
| F074 | main/collide_moji_hud:Map_collide_move | 1820 | hard-m7-fnlmain9-variants.md ### countdown-entry-and-spill-order (116 recorded lines) (candidate awaiting verification) |  |  |  | Deferred at orchestrator closeout |
| F099 | main/memcard_save:Fx_grid_draw | 1040 | hard-m7-fnlmain10-variants.md ### tag-after-payload (101 recorded lines) (candidate awaiting verification) |  |  |  | Deferred at orchestrator closeout |
| F184 | st0b/effects_and_shots:Stg_draw_slot_pair_spiral | 620 | BASE NON_MATCHING |  |  |  | Deferred at orchestrator closeout |
| F105 | main/model_tables:Effect_draw_queued_squares | 740 | hard-m7-fnlmain10-variants.md ### outer-corner-frame (72 recorded lines) (candidate awaiting verification) |  |  |  | Deferred at orchestrator closeout |
| F190 | st0d/near_actors_and_awards:Stg_draw_slot_pair_spiral | 620 | BASE NON_MATCHING |  |  |  | Deferred at orchestrator closeout |
| F034 | main/world_draw:Effect_draw_radial_mesh | 936 | BASE NON_MATCHING |  |  |  | Deferred at orchestrator closeout |
| F193 | st0e/switches_and_objects:Stg_fx_spawn_radial_burst | 520 | D17 (ps1-split dominance) |  |  |  | Excluded |
| F047 | main/world_draw:Model_draw_block_bounded | 1088 | BASE NON_MATCHING |  |  |  | Deferred at orchestrator closeout |
| F051 | main/world_draw:Mesh_draw_textured | 1152 | hard-m7-fnlmain9-variants.md ### owning-header-record (135 recorded lines) (candidate awaiting verification) |  |  |  | Deferred at orchestrator closeout |
| F079 | main/collide_moji_hud:Map_clip_octagon | 764 | hard-m7-fnlmain6-variants.md ### octagon27-store-result (129 recorded lines) (candidate awaiting verification) |  |  |  | Deferred at orchestrator closeout |
| F217 | st19/near_actors_and_gun_foes:St19_step_aim_release_child | 912 | BASE NON_MATCHING |  |  |  | Deferred at orchestrator closeout |
| F202 | st13/objects_and_actors:Stg_spawn_pass | 932 | dualentry2 file reservation |  |  |  | Excluded |
| F049 | main/world_draw:Model_draw_jointed_block | 1072 | BASE NON_MATCHING |  |  |  | Deferred at orchestrator closeout |
| F017 | main/cd_loader:Load_screen_spin_step | 796 | BASE NON_MATCHING |  |  |  | Deferred at orchestrator closeout |
| F052 | main/world_draw:Mesh_draw_colour_attributes | 996 | hard-m7-fnlmain9-variants.md ### owning-header-record (151 recorded lines) (candidate awaiting verification) |  |  |  | Deferred at orchestrator closeout |
| F090 | main/collide_moji_hud:Moji_cmd_E9_number_entry | 1828 | hard-m7-fnlmain6-variants.md ### number-initial-flags (151 recorded lines) (candidate awaiting verification) |  |  |  | Deferred at orchestrator closeout |
| F039 | main/world_draw:Model_draw_entry_mode1 | 2072 | hard-m7-fnlmain9-variants.md ### base-register-gte-loads (151 recorded lines) (candidate awaiting verification) |  |  |  | Deferred at orchestrator closeout |
| F112 | main/model_tables:func_8002EE90 | 1304 | hard-m7-fnlmain7-variants.md ### shared (113 recorded lines) (candidate awaiting verification) |  |  |  | Deferred at orchestrator closeout |
| F174 | st09/tile_triggers_and_shootables:Stg_spawn_pass_class21 | 924 | P5/M6 |  |  |  | Excluded |
| F040 | main/world_draw:Model_draw_entry_mode2 | 2412 | hard-m7-fnlmain11-variants.md ### origin-halfword-span-and-wrapping-vertex-add (161 recorded lines) (candidate awaiting verification) |  |  |  | Deferred at orchestrator closeout |
| F018 | main/cd_loader:Load_screen_close_ring | 1624 | BASE NON_MATCHING |  |  |  | Deferred at orchestrator closeout |
| F032 | main/world_draw:Backdrop_draw_layers | 1320 | hard-m7-fnlmain11-variants.md ### modular-camera-travel (165 recorded lines) (candidate awaiting verification) |  |  |  | Deferred at orchestrator closeout |
| F117 | main/nearobj_collide:Nearobj_pick_screen_centre | 1444 | hard-m7-fnlmain7-variants.md ### late (160 recorded lines) (candidate awaiting verification) |  |  |  | Deferred at orchestrator closeout |
| F037 | main/world_draw:Model_draw_entry_mode0 | 1988 | hard-m7-fnlmain9-variants.md ### base-register-gte-loads (177 recorded lines) (candidate awaiting verification) |  |  |  | Deferred at orchestrator closeout |
| F248 | support/support_screen:Support_draw_weapon_gauge | 892 | hard-m7-fnlstage11-variants.md ### precalculate-vertical-edges (187 recorded lines) (candidate awaiting verification) |  |  |  | Deferred at orchestrator closeout |
| F042 | main/world_draw:Model_draw_entry_mode3 | 1988 | hard-m7-fnlmain9-variants.md ### base-register-gte-loads (195 recorded lines) (candidate awaiting verification) |  |  |  | Deferred at orchestrator closeout |
| F002 | main/game:Debug_draw_crash_screen | 1228 | BASE NON_MATCHING |  |  |  | Deferred at orchestrator closeout |
| F081 | main/collide_moji_hud:Stage_trigger_test | 2256 | hard-m7-fnlmain6-variants.md ### trigger-gate-byte (190 recorded lines) (candidate awaiting verification) |  |  |  | Deferred at orchestrator closeout |
| F050 | main/world_draw:Model_draw_billboard | 1344 | hard-m7-fnlmain6-variants.md ### bill39-combined (157 recorded lines) (candidate awaiting verification) |  |  |  | Deferred at orchestrator closeout |
| F109 | main/model_tables:Model_block_draw | 984 | hard-m7-fnlmain7-variants.md ### table-triple (211 recorded lines) (candidate awaiting verification) |  |  |  | Deferred at orchestrator closeout |
| F024 | main/cd_loader:Cd_state_read_chunks | 3236 | BASE NON_MATCHING |  |  |  | Deferred at orchestrator closeout |
| F054 | main/world_draw:Mesh_draw_sequential_colours | 1744 | hard-m7-fnlmain9-variants.md ### owning-header-record (279 recorded lines) (candidate awaiting verification) |  |  |  | Deferred at orchestrator closeout |
| F031 | main/world_draw:Tile_split_quad | 1344 | BASE NON_MATCHING |  |  |  | Deferred at orchestrator closeout |
| F068 | main/collide_moji_hud:Map_part_slope_height | 3116 | BASE NON_MATCHING |  |  |  | Deferred at orchestrator closeout |
| F053 | main/world_draw:Mesh_draw_indexed_colours | 1796 | hard-m7-fnlmain9-variants.md ### owning-header-record (297 recorded lines) (candidate awaiting verification) |  |  |  | Deferred at orchestrator closeout |
| F118 | main/nearobj_collide:Nearobj_pair_collide | 2060 | hard-m7-fnlmain10-variants.md ### keep-copy-after-first-pair (363 recorded lines) (candidate awaiting verification) |  |  |  | Deferred at orchestrator closeout |
| F029 | main/world_draw:Tile_draw | 1740 | hard-m7-fnlmain6-variants.md ### tile_draw-rotation-loops (424 recorded lines) (candidate awaiting verification) |  |  |  | Deferred at orchestrator closeout |
| F030 | main/world_draw:Tile_draw_subdivided | 1848 | hard-m7-fnlmain9-variants.md ### explicit-depth-spill-body (431 recorded lines) (candidate awaiting verification) |  |  |  | Deferred at orchestrator closeout |
| F055 | main/actor_anim:Actor_anim_decode_frames | 1996 | hard-m7-fnlmain10-variants.md ### decode-before-store-1 (460 recorded lines) (candidate awaiting verification) |  |  |  | Deferred at orchestrator closeout |
| F247 | support/support_screen:Support_draw_weapon_list | 2920 | hard-m7-fnlstage8-variants.md ### tag (548 recorded lines) (candidate awaiting verification) |  |  |  | Deferred at orchestrator closeout |
| F075 | main/collide_moji_hud:Map_part_collide | 9532 | BASE NON_MATCHING |  |  |  | Deferred at orchestrator closeout |
