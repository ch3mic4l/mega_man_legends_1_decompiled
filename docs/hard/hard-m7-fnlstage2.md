# Second stage FUNCTIONAL promotion pass

BASE `f3211533c4093b4477901346c27a5209f06330f0`. Refreshed all 189 m7-fnltriage2 rows against the BASE progress inventory by function and overlay unit. Checked the lane3 file exclusions against `9b4aa6952a854be22987294e6e42957f5d98f036` and reread the live claim before picking each trial or family.

| BASE tier | Outside lane3 files | In lane3 files |
|---|---:|---:|
| FUNCTIONAL | 132 | 23 |
| FAKEMATCH | 29 | 3 |
| MATCHING | 1 | 1 |

## Trials and merge dispositions

Sizes are original linked bytes. Figures are differing linked disassembly lines and score from `tools/diff.py --nonmatching`, except the normal linked proof noted for P102. A diagnostic match does not establish a permitted C body.

| Row and function | Size | Before → best trial | Evidence | Disposition to apply at merge |
|---|---:|---|---|---|
| P002 `Stg_slot_hit_reaction` (st00) | 576 | 1/s200 → screened | The descriptor extent, overlap between group and tail accesses, and vector live across calls remain unresolved. | FUNCTIONAL. Require a proved descriptor layout and a form that preserves the vector across calls. |
| P018 `Stg_init_sequence_actor_cd` (st02) | 132 | 2/s10 → screened | The original extra call argument has no valid place in the known prototype (P5). | FUNCTIONAL. Extra call argument remains unresolved under P5. |
| P023 `St04_step_player_message_scene` | 548 | MATCH → 1/s200 with correct prototype | Registered split-word access and the typed table preserve the word operations. The table points to `Stg_step_camera_and_scene_scripts(void)` (`st04/data/data.data.s`), so the original record argument in the call delay slot cannot be expressed by a correct call (P5). | FUNCTIONAL. Correct callback prototype leaves one differing line in the call delay slot. |
| P026 `Stg_run_turn_countdown` (st05) | 304 | MATCH → screened | Current expression uses the refused D2 cancelling test. | FUNCTIONAL. D2 refusal still applies. |
| P048 `Stg_linked_slot_create` (st06) | 276 | MATCH → screened | The signed input domain and one-field view are still unproved. | FUNCTIONAL. Requires signed-domain evidence and an admitted view of the record. |
| P059 `Stg_slot_hit_reaction` (st09) | 576 | 1/s200 → screened | The same layout and vector-lifetime problems affect this independent copy. | FUNCTIONAL. Require a proved descriptor layout and a form that preserves the vector across calls. |
| P069 `Stg_launch_from_third_point` (st0a) | 260 | 6/s30 → 6/s30 | Registered eight-byte copy and byte-quad clears leave the tail register mismatch. A one-statement F1 trial reached 9/s300. | FUNCTIONAL. Tail register reload mismatch survives the registered forms. |
| P083 `Stg_launch_from_third_point` (st0c) | 260 | 7/s35 → 7/s35 | Registered eight-byte copy leaves the tail register mismatch. | FUNCTIONAL. Tail register reload mismatch survives the registered copy. |
| P102 `St10_step_message_scene_player_cues` | 552 | Linked MATCH (st10/area_spawns_and_near_actors); normal PS1 build byte-identical. | Registered byte-quad access to f0C..f0F and fA4..fA7, unsigned countdown subtraction before signed comparison, and a typed `StgCueEnt` flag at +0 and handler at +4. The PC fixture passed all 11,526 checks. | FAKEMATCH (ps1-split). `bbf35980c7` restored the pre-promotion FUNCTIONAL block and `4983b4ed1b` re-promoted the typed body with an edited-body marker under P1. The scoped history check is clean and the P4 access-width finding is closed. |
| P103 `Stg_launch_from_third_point` (st10) | 260 | 7/s35 → 7/s35 | Registered eight-byte copy leaves the tail register mismatch. | FUNCTIONAL. Tail register reload mismatch survives the registered copy. |
| P106 `Stg_launch_from_third_point` (st11) | 260 | 6/s30 → 6/s30 | Registered eight-byte copy and byte-quad clears leave the tail register mismatch. | FUNCTIONAL. Tail register reload mismatch survives the registered forms. |
| P152 `Stg_transition_step` (st1a) | 532 | MATCH → screened | `PS1_P_LOW` can model the low-RAM point loads. A zero f24 can still reach Phase 2's unchecked `Pool_defer_class40_free` call, whose pool index arithmetic has no established domain on that path. | FUNCTIONAL. Keep the Phase 2 pool/READY path open. |

The launch-family tail still reloads through different registers (`s0` and `a0`) after the structure copy. The split-word forms solve the memory access without reproducing the register allocation.

P102's synthetic PC fixture checks the call sequence, arguments and both record images at each call, including the final indirect call. It verifies exact restoration of the record, player, table bytes and globals. Inlining `rand()` into the split store caused repeated draws and failed 588 of 11,826 checks. The restored source passed all 11,526 checks across 768 scenarios.

## Exclusions and carried work

- P012 `Stg_breakable_tip_over` and P072 `St0b_step_cued_jitter` remain under the November 28 D1/D2 refusals. P010 `Stg_scaling_object_init`, P131 `func_8010D9F8` (M39) and the named st16 `func_801003D8` exclusion stay FUNCTIONAL under their rulings.
- Excluded the `Stg_watch_update` and actor reaction families. Each has a member in the fixed lane3 exclusion set.
- Carry the P023 prototype and delay-slot difference, the launch-family register differences, the P152 Phase 2 domain, and the screened rows whose blockers are recorded above. The census-only rows remain open.

## BASE FUNCTIONAL rows outside lane3's files

P102 appears here at its BASE tier. The promotion is recorded above.

| Stage | Rows |
|---|---|
| st00 | `P001` `Stg_entry_setup`, `P002` `Stg_slot_hit_reaction`, `P003` `Stg_interactive_object_state`, `P004` `Stg_step_sequences_ab`, `P005` `Stg_step_sprite_sequences`, `P006` `Stg_step_sprite_sequences_alt`, `P007` `Stg_jump_toward_player_step`, `P008` `Stg_watch_update`, `P009` `Stg_tile_trigger_wait`, `P010` `Stg_scaling_object_init`, `P012` `Stg_breakable_tip_over`, `P013` `St00_palette_anim_step` |
| st02 | `P014` `Stg_scene_phase_step`, `P015` `Stg_scene_step_start`, `P016` `Stg_step_sequences_ab`, `P017` `Stg_step_sequences_cd`, `P018` `Stg_init_sequence_actor_cd` |
| st03 | `P019` `St03_step_area_2_scene_select`, `P020` `St03_step_idle`, `P021` `Stg_face_near_obj_step`, `P022` `Stg_route_turn_advance` |
| st04 | `P023` `St04_step_player_message_scene`, `P024` `St04_step_face_player_message` |
| st05 | `P026` `Stg_run_turn_countdown`, `P027` `Stg_update_paired_actor`, `P028` `Stg_init_support_choice_actor`, `P030` `St05_step_tossed_bounce`, `P032` `St05_init_landing_actor`, `P033` `Stg_landing_sequence_step`, `P034` `St05_step_dash_to_point_face_player`, `P035` `St05_step_ground_wave`, `P036` `Stg_spawn_player_orbit_shot`, `P037` `Stg_route_choose_move_state`, `P038` `Stg_route_check_entry`, `P039` `Stg_track_place_record`, `P040` `Stg_hit_spin_step`, `P041` `St05_test_gate_crossed`, `P042` `St05_set_message_value_by_count`, `P043` `St05_step_message_35` |
| st06 | `P044` `St06_spawn_actor_pair_from_sources`, `P045` `St06_step_intro`, `P047` `Stg_path_mover_step`, `P048` `Stg_linked_slot_create`, `P049` `Stg_route_check_entry`, `P050` `Stg_track_place_record`, `P051` `St06_step_damage_and_death_fx` |
| st07 | `P052` `Stg_entry_setup` |
| st08 | `P053` `Stg_update_score_scene`, `P054` `Stg_update_bouncing_actor`, `P055` `Stg_route_check_entry`, `P056` `Stg_track_place_record` |
| st09 | `P057` `St09_init_ground_offset_actor`, `P058` `Stg_init_actor_with_children`, `P059` `Stg_slot_hit_reaction`, `P065` `Stg_jump_toward_player_step`, `P066` `Stg_watch_update`, `P067` `Stg_tile_trigger_wait`, `P068` `Stg_spawn_pass_class21` |
| st0a | `P069` `Stg_launch_from_third_point`, `P070` `Stg_track_player_pitch`, `P071` `Stg_woods_boss_step_circle` |
| st0b | `P072` `St0b_step_cued_jitter`, `P073` `Stg_update_multi_part_actor`, `P074` `Stg_waypoint_component_step`, `P075` `St0b_step_turret_sweep_fire`, `P076` `Stg_aim_state_start`, `P077` `Stg_fx_spawn_radial_burst`, `P079` `Stg_draw_slot_pair_spiral`, `P080` `Stg_lake_trigger_row_reached`, `P081` `Stg_scroll_vram_strips` |
| st0c | `P083` `Stg_launch_from_third_point`, `P084` `Stg_track_player_pitch`, `P085` `Stg_route_turn_advance` |
| st0d | `P087` `Stg_aim_state_start`, `P088` `Stg_camera_scene_step`, `P090` `Stg_draw_slot_pair_spiral` |
| st0e | `P093` `Stg_watch_update`, `P094` `Stg_init_entry_object`, `P096` `Stg_init_flagged_model_effect`, `P097` `Stg_row_spawn_walk`, `P099` `Stg_fx_spawn_radial_burst`, `P100` `Stg_fx_sparks_update` |
| st10 | `P102` `St10_step_message_scene_player_cues`, `P103` `Stg_launch_from_third_point`, `P104` `Stg_track_player_pitch` |
| st11 | `P106` `Stg_launch_from_third_point`, `P107` `Stg_track_player_pitch` |
| st12 | `P108` `Stg_route_turn_advance` |
| st14 | `P122` `Stg_watch_update`, `P123` `Stg_init_entry_object`, `P124` `Stg_row_spawn_walk`, `P126` `Stg_fx_sparks_update`, `P129` `St14_step_walk_and_turn`, `P130` `St14_spawn_crossing_fx`, `P131` `func_8010D9F8` |
| st17 | `P135` `St17_cursor_effect_start`, `P137` `Stg_ring_rows_emit_expand`, `P138` `Stg_ring_rows_emit_fade`, `P139` `St17_init_random_drift_motion`, `P140` `St17_draw_sphere_quads`, `P142` `Stg_spawn_linked_records` |
| st19 | `P144` `St19_step_aim_release_child`, `P146` `St19_step_point_fx_then_flag`, `P148` `Stg_ring_rows_emit_expand`, `P149` `Stg_ring_rows_emit_fade`, `P150` `Stg_route_turn_advance`, `P151` `St19_sparks_step_draw` |
| st1a | `P152` `Stg_transition_step`, `P153` `Stg_interactive_object_state`, `P154` `Stg_actor_init`, `P157` `Stg_draw_radial_bands`, `P158` `St1a_choose_next_state`, `P160` `Stg_init_scaled_motion`, `P161` `Stg_step_scaled_motion`, `P162` `St1a_step_spinning_fade`, `P165` `Stg_colour_fade_step`, `P166` `Stg_colour_fade_step_alt`, `P167` `Stg_watch_update`, `P169` `Stg_fx_sparks_update`, `P170` `St1a_draw_packet_row`, `P171` `Stg_place_owner_orbit_sprite`, `P173` `Stg_player_in_box` |
| st1b | `P174` `Stg_route_turn_advance` |
| st1d | `P175` `Stg_entry_setup`, `P176` `St1d_step_damage_dispatch`, `P177` `St1d_step_burst_then_fade`, `P178` `Stg_init_actor_with_children`, `P183` `Stg_watch_update`, `P184` `Subcity_request_area_reentry`, `P185` `Stg_spawn_pass_nodes`, `P187` `Stg_interactive_object_state` |
| st1e | `P188` `Stg_scroll_sprite_list` |
