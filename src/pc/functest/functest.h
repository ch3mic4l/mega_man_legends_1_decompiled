/* The native equivalence tests of FUNCTIONAL game functions (`pc_functest`, docs/pc-port/functional-equivalence-tests.md, "FUNCTIONAL equivalence tests"; docs/PLAN.md REQ-5).
 * One function per test file: `src/pc/functest/<function>.c` defines `void functest_<function>(void)`, which builds synthetic PS1-layout
 * data in `ps1ram` (no game data), calls the real compiled game function and compares its result with an expectation derived in the
 * test from the original asm, not by calling the C. main.c lists the tests in its table. */
#ifndef FUNCTEST_H
#define FUNCTEST_H

void functest_st05_St05_init_turned_model_object(void);
void functest_st05_St05_step_paprika_scene_flag(void);
void functest_st05_St05_step_paprika_text_cue(void);

/* one check: `what` is the condition's text, printed with the failing line */
void functest_check(int ok, const char *what, const char *file, int line);

#define FT_CHECK(cond) functest_check((cond) != 0, #cond, __FILE__, __LINE__)

void functest_st08_Stg_route_group_unpack_slots(void);
void functest_st08_St08_finish_painter_lipstick_scene(void);

/* compile-time: the two expressions have compatible types (a function and the type it is called through, a wrapper and its declaration) */
#define FT_SAME_TYPE(a, b) __builtin_types_compatible_p(__typeof__(a), __typeof__(b))

void functest_Debug_draw_text(void);
void functest_Tile_draw_by_depth(void);
void functest_Stage_idx_break_cell_step(void);
void functest_Camera_scene_reset(void);
void functest_Boot_start_title_task(void);
void functest_Title_toggle_stage(void);
void functest_Sound_init(void);
void functest_Cd_supervise(void);
void functest_Weapon_kick_init(void);
void functest_st0a_Stg_track_player_pitch(void);
void functest_Nearobj_collide_pairs(void);
void functest_st0c_Stg_entry_setup(void);
void functest_st00_Stg_entry_setup(void);
void functest_Title_update_scene_frame(void);
void functest_Game_step_frame(void);
void functest_Scene_draw_step(void);
void functest_Contact_run_queue(void);
void functest_Actor_draw_all(void);
void functest_Memory_range_is_clear(void);
void functest_Stack_test_below_limit(void);
void functest_Cpu_break_1_6(void);
void functest_Actor_get_id_class(void);
void functest_Actor_get_id_class_b(void);
void functest_Moji_cmd_call_selected(void);
void functest_Hud_row_remove_object(void);
void functest_Start_pair_digits_draw(void);
void functest_Camera_reset_behind_player(void);
void functest_Moji_format_clear_time(void);
void functest_Math_compute_launch_pitch(void);
void functest_Actor_select_forward_target(void);
void functest_Effect_scale_start(void);
void functest_Effect_draw_queued_squares(void);
void functest_Effect_draw_radial_mesh(void);
void functest_Mesh_draw_colour_attributes(void);
void functest_Sound_command_start_sequence(void);
void functest_Load_read_stream_halfword(void);
void functest_Model_table_entry(void);
void functest_Memory_copy_blocks32(void);
void functest_Cd_flush_marked_image_pages(void);
void functest_Memory_clear_mask_bits(void);
void functest_Map_window_draw(void);
void functest_Map_draw_tiles(void);
void functest_Fade_build_darkened_palettes(void);
void functest_Stage_copy_halfwords(void);
void functest_Memory_copy_blocks16(void);
void functest_Memory_range_zero(void);
void functest_Memory_range_clear(void);
void functest_Table_copy_row8(void);
void functest_Hud_row_take(void);
void functest_Scene_door_phase2(void);
void functest_Stage_idx_damage(void);
void functest_Stage_idx_break_record(void);
void functest_st05_Stg_step_intro_player_walk(void);
void functest_st19_St19_run_scene_script(void);
void functest_st19_St19_sparks_step_draw(void);
void functest_st19_St19_setup_stage_entry(void);
void functest_st18_St18_init_object_and_set_y_neg_190(void);
void functest_st18_St18_emit_type_0E_child_every_5_ticks(void);
void functest_st16_Stg_switch_linked_records(void);
void functest_st16_Stg_init_flight_model_A(void);
void functest_st16_Stg_step_reverse_facing_flight_actor(void);
void functest_st16_Stg_step_vertex_A_actor(void);
void functest_st16_Stg_step_vertex_B_actor(void);
void functest_st16_Stg_step_first_flight_scene_transition(void);
void functest_st07_Title_disable_scene_actors(void);
void functest_st07_Title_disable_scene_actors_b(void);
void functest_st07_Stg_step_expanding_effect(void);
void functest_st19_Stg_route_turn_advance(void);
void functest_st19_St19_step_point_fx_then_flag(void);
void functest_Stage_idx_debris(void);
void functest_Camera_yaw_distance(void);
void functest_Pool_defer_class20_free(void);
void functest_Sound_interpolate_pitch_ratio(void);
void functest_Sound_mixer_step(void);
void functest_Sound_stop_used_slots(void);
void functest_Pool_take_class20_actor(void);
void functest_Pool_take_classE0_object(void);
void functest_Pool_take_classC0_object(void);
void functest_Pool_take_class40_actor(void);
void functest_Pool_take_small_effect(void);
void functest_Actor_anim_step_pose(void);
void functest_Sce_flag_clear(void);
void functest_Sce_flag_test(void);
void functest_Camera_reset_to_player(void);
void functest_st00_Stg_spawn_effect_rows(void);
void functest_Pool_flush_pending_frees(void);
void functest_Bearing_step_toward_angle(void);
void functest_Load_screen_quads_init(void);
void functest_Map_clip_box(void);
void functest_Camera_yaw_limit(void);
void functest_Game_format_play_time(void);
void functest_Backdrop_load_layers(void);
void functest_Actor_texture_apply_uv_offset(void);
void functest_Actor_texture_select_cells(void);
void functest_Fade_draw_overlay(void);
void functest_Load_screen_close_ring(void);
void functest_Load_screen_bands_close(void);
void functest_Load_screen_end_step(void);
void functest_Light_stage_models(void);
void functest_Light_bake_item_faces(void);
void functest_Actor_pools_update_distances(void);
void functest_Camera_build_orbit_matrix(void);
void functest_Light_fixed_models(void);
void functest_Thread_init_slots(void);
void functest_Hud_draw_sprite(void);
void functest_Hud_draw_sprite_coloured(void);
void functest_Map_backdrop_draw(void);
void functest_StgFx_init_sprite(void);
void functest_Map_clip_wall_right_top(void);
void functest_Map_clip_wall_left_top(void);
void functest_Map_clear_near_bits(void);
void functest_Map_cells_around_point(void);
void functest_Weapon_refill_normal_row_one(void);
void functest_Contact_clear_carry_links(void);
void functest_Save_encode_title_glyphs(void);
void functest_Score_records_init(void);
void functest_Game_reset_start_work(void);
void functest_Actor_end_check(void);
void functest_Actor_anim_step_secondary(void);
void functest_Actor_anim_select(void);
void functest_Actor_anim_start(void);
void functest_Bearing_turn_quadrant(void);
void functest_Contact_test_object(void);
void functest_Contact_probe_floor(void);
void functest_Contact_push_out(void);
void functest_Stage_set_cardon_forest_sound_ids(void);
void functest_Sce_flag_set(void);
void functest_Moji_cmd_D1_patch_weapon_text(void);
void functest_Stage_sync_player_sounds(void);
void functest_Pool_reset_actor_pools(void);
void functest_Actor_anim_unpack_pose(void);
void functest_Table_lookup_entry(void);
void functest_Actor_anim_decode_frames(void);
void functest_Actor_pose_build(void);
void functest_Map_trigger_lookup(void);
void functest_Stage_trigger_test(void);
void functest_Stage_trigger_request_scene(void);
void functest_Map_collide_move(void);
void functest_Contact_move_actor(void);
void functest_Shadow_queue_actor_unclamped(void);
void functest_Mesh_draw_gouraud_tris(void);
void functest_Mesh_draw_gouraud_quads(void);
void functest_Player_draw_mesh_parts(void);
void functest_Player_draw_prepare(void);
void functest_Music_request_area_sequence_change(void);
void functest_fntwins(void);
void functest_Actor_stage_reset(void);
void functest_Chase_step_toward_object(void);
void functest_Nearobj_pick_screen_centre(void);
void functest_Shadow_queue_actor(void);
void functest_Pool_free_below_entry_area(void);
void functest_Scene_alloc_actor_for_slot(void);
void functest_Scene_step_script_record(void);
void functest_Camera_step_scene_script(void);
void functest_Map_part_slope_height(void);
void functest_Effect_scale_step_fade(void);
void functest_Map_probe_floor(void);
void functest_Map_probe_trigger_part(void);
void functest_Map_ground_height(void);
void functest_StgFx_step_effect(void);
void functest_Stage_fade_step(void);
void functest_StgFx_spray(void);
void functest_Stage_pickup_spray(void);
void functest_Player_step_request(void);
void functest_Actor_action_step(void);
void functest_Pool_defer_classC0_free(void);
void functest_Pool_defer_classE0_free(void);
void functest_Model_draw_jointed_block(void);
void functest_Model_draw_block_bounded(void);
void functest_Model_draw_entry_mode0(void);
void functest_Map_walk_models_mode01(void);
void functest_Map_walk_models_mode23(void);
void functest_Model_draw_entry_mode3(void);
void functest_Tile_split_quad(void);
void functest_Tile_draw(void);
void functest_Tile_draw_subdivided(void);
void functest_Model_draw_billboard(void);
void functest_Mesh_draw_textured(void);
void functest_Shadow_draw_queue(void);
void functest_Shadow_draw_queued_quad(void);
void functest_Effect_draw_queued_sprites(void);
void functest_Model_split_quad(void);
void functest_Model_split_quad_copy(void);
void functest_Cd_state_read_chunks(void);
void functest_Model_draw_entry_mode2(void);
void functest_Model_draw_entry_mode1(void);
void functest_Stage_spawn_entry_list(void);
void functest_Backdrop_draw_layers(void);
void functest_Map_clip_diamond(void);
void functest_Map_clip_wall_right_bottom(void);
void functest_Map_clip_wall_left_bottom(void);
void functest_Map_clip_octagon(void);
void functest_Map_wall_resolve_yz(void);
void functest_Map_wall_resolve_xy(void);
void functest_Map_wall_resolve_diagonal(void);
void functest_Map_wall_resolve_corner(void);
void functest_Map_edge_move_nearer(void);
void functest_Moji_run_windows(void);
void functest_Map_edge_move(void);
void functest_Map_wall_probe(void);
void functest_Actor_try_ledge_step(void);
void functest_Actor_test_pool_room(void);
void functest_Weapon_apply_attack_selection(void);
void functest_Weapon_dispatch_attack_request(void);
void functest_Actor_try_weapon_request(void);
void functest_Map_part_collide(void);
void functest_Nearobj_append_single(void);
void functest_Camera_set_shake_from_distance(void);
void functest_Nearobj_append_pair(void);
void functest_Pool_defer_class60_free(void);
void functest_Pool_defer_child_effect_free(void);
void functest_Pool_apply_flags(void);
void functest_Map_view_draw_cells(void);
void functest_Actor_action_jump(void);
void functest_Actor_action_jump_land(void);
void functest_Actor_action_aim_target(void);
void functest_Actor_turn_heading(void);
void functest_Actor_action_held_turn(void);
void functest_Actor_aim_turn_step(void);
void functest_Start_status_strip_draw(void);
void functest_Start_weapon_charge_draw(void);
void functest_Start_bar_draw(void);
void functest_Start_buster_bar_draw(void);
void functest_Moji_cmd_DD_list_choice(void);
void functest_Moji_cmd_D7_choice(void);
void functest_StgFx_refill_spray_entries(void);
void functest_Start_strip_digits_draw(void);
void functest_Moji_sub_0A_frame_flash(void);
void functest_Moji_frame_step(void);
void functest_Moji_draw_D6_text_request(void);
void functest_Moji_draw_E5_short_list_text_request(void);
void functest_Moji_cmd_E4_answer_swap(void);
void functest_Moji_cmd_B8_answer_list_build(void);
void functest_Moji_cmd_CE_name_entry(void);
void functest_Moji_cmd_E9_number_entry(void);
void functest_Moji_cmd_EC_swap_answers(void);
void functest_Stage_effect_pickup_test(void);
void functest_Model_draw_jointed(void);
void functest_Model_draw_jointed_unflagged(void);
void functest_Model_draw_jointed_pools_unflagged(void); /* Model_draw_jointed_unflagged.c */
void functest_Model_block_draw(void);
void functest_Stg_model_draw_indexed_colours(void);
void functest_Mesh_draw_indexed_colours(void);
void functest_Mesh_draw_sequential_colours(void);
void functest_Stg_model_draw_sequential_colours(void);
void functest_Moji_draw_DD_list_cursor(void);
void functest_Fx_grid_draw(void);
void functest_Start_select_main_step(void);
void functest_Camera_start_player(void);
void functest_Camera_move_start(void);
void functest_main_Nearobj_project_and_clear_vertices(void);
void functest_main_Camera_get_shot_pitch(void);
void functest_Pc_aim_hooks(void); /* the sites of the 2.0 aim hooks (m7-aim20a) */
void functest_Pc_aim_lockon(void); /* 2.0 aim through the game's lock-on turn: crosshair = the shot's launch rotation (m7-aim20afix1) */
void functest_Screen_curtain_draw(void);
void functest_Nearobj_mask_clear(void);
void functest_Contact_reflect_speed(void);
void functest_Player_start_hit_effect(void);
void functest_Nearobj_slot_take(void);
void functest_Pool_take_child_effect_slot(void);
void functest_Player_hit_react(void);
void functest_Actor_seek_target(void);
void functest_Actor_probe_reach_box(void);
void functest_Stage_idx_save_choices(void);
void functest_Stage_idx_apply_choices(void);
void functest_Camera_scene_step(void);
void functest_Pool_take_classE0_object_at(void);
void functest_Hud_draw_weapon_gauge(void);
void functest_Stage_hed_find_node(void);
void functest_st00_Stg_tile_trigger_update(void);
void functest_st00_Stg_watch_init(void);
void functest_st00_Stg_watch_update(void);
void functest_st05_Stg_entry_setup(void);
void functest_st05_Stg_entry_setup_dbl(void);
void functest_st03_Stg_entry_setup(void);
void functest_st03_St03_step_area_2_scene_select(void);
void functest_st03_St03_eighth_scale_actor_run(void);
void functest_st03_Stg_player_in_front_box(void);
void functest_st03_St03_step_idle(void);
void functest_st13_St13_dispatch_player_area_trigger(void);
void functest_st13_Stg_scene_flag_wait_and_shrink(void);
void functest_st0e_Stg_scene_flag_wait_and_shrink(void);
void functest_st14_Stg_scene_flag_wait_and_shrink(void);
void functest_stg_spawn_pass(void);
void functest_st13_Stg_row_spawn_walk(void);
void functest_st0e_Stg_row_spawn_walk(void);
void functest_st14_Stg_row_spawn_walk(void);
void functest_st1d_Stg_spawn_pass_nodes(void);
void functest_st1d_Stg_tile_restore_tick(void);
void functest_st09_St09_init_ground_offset_actor(void);
void functest_st09_Stg_sprite_fx_init(void);
void functest_st1d_Stg_state_tint_step(void);
void functest_st1d_Stg_actor_variant_init_alt(void);
void functest_st1d_Stg_actor_fade_step(void);
void functest_st1d_St1d_path_start_link_wait(void);
void functest_st1d_St1d_step_damage_dispatch(void);
void functest_st1d_Stg_actor_update_fade(void);
void functest_st1d_St1d_step_countdown_point_fx(void);
void functest_st1d_Stg_actor_fade_step_alt(void);
void functest_st1d_Stg_actor_face_player_fade(void);
void functest_st1d_Stg_actor_face_player_fade_alt(void);
void functest_st1d_Stg_object_with_children_step(void);
void functest_st1d_St1d_step_burst_then_fade(void);
void functest_st1d_St1d_path_wait_link_fa7_then_anim_3(void);
void functest_st1a_Stg_player_in_box(void);
void functest_st1a_Stg_enemy_shot_fly_aimed(void);
void functest_st19_St19_fire_muzzle(void);
void functest_st14_Stg_test_flag529_scene_zero(void);
void functest_st1e_Stg_scroll_sprite_list(void);
void functest_st04_Stg_step_waypoint_box_tour(void);
void functest_st04_Stg_award_b_init(void);
void functest_st04_St04_step_face_player_message(void);
void functest_st05_Stg_route_point_reached(void);
void functest_st05_St05_set_message_value_by_count(void);
void functest_st05_St05_test_gate_crossed(void);
void functest_st0e_Stg_fx_spawn_radial_burst(void);
void functest_st0e_Stg_fx_spawn_arc_burst(void);
void functest_st0e_Stg_fx_spark_line(void);
void functest_st0e_St0e_step_hit_swing_decay(void);
void functest_st0e_St0e_step_spawned_child_actor(void);
void functest_st0e_St0e_add_actor_near_entry(void);
void functest_st0e_Stg_hoverer_chase_player(void);
void functest_st0b_Stg_fx_spawn_arc_burst(void);
void functest_st0b_St0b_step_grey_fade_out_effect(void);
void functest_st0b_St0b_step_fading_matrix_effect(void);
void functest_st0b_Stg_aim_state_start(void);
void functest_st0b_Stg_fx_spawn_radial_burst(void);
void functest_st0b_Stg_lake_trigger_row_reached(void);
void functest_st0b_Stg_draw_slot_pair_spiral(void);
void functest_st0d_Stg_draw_slot_pair_spiral(void);
void functest_st0b_Stg_draw_slot_pair_spread(void);
void functest_st0b_Stg_draw_slot_single(void);
void functest_st0d_Stg_draw_slot_pair_spread(void);
void functest_st0b_St0b_draw_homing_trail_quads(void);
void functest_st1a_Stg_actor_init(void);
void functest_st14_Stg_actor_init(void);
void functest_st09_Stg_actor_init(void);
void functest_st09_Stg_timed_turn_to_player(void);
void functest_st09_Stg_actor_hit_hop_launch(void);
void functest_st09_Stg_step_junk_shop_husband_scene(void);
void functest_stgapply12_d16(void);
void functest_st1a_MainGate_start_cursor_script(void);
void functest_stgapply17_d16(void);
void functest_st1b_Flutter_begin_ending_departure(void);
void functest_st09_Stg_actor_face_player_fadeout(void);
void functest_st1a_Stg_actor_hit_hop_launch(void);
void functest_st13_Stg_actor_fade_step(void);
void functest_st13_Stg_actor_face_player_fade(void);
void functest_st13_Stg_actor_update_fade(void);
void functest_st13_Stg_actor_reaction_begin(void);
void functest_st13_Stg_chase_player_timed(void);
void functest_st13_Stg_start_hit_knockback(void);
void functest_st14_Stg_actor_fade_step(void);
void functest_st14_Stg_actor_face_player_fade(void);
void functest_st14_Stg_actor_update_fade(void);
void functest_st14_St14_step_walk_and_turn(void);
void functest_st14_Stg_snapshot_anim_step(void);
void functest_st14_Stg_title_controller_run(void);
void functest_st0e_Stg_title_controller_run(void);
void functest_st03_Stg_forest_script_turn_on_cue(void);
void functest_st03_Stg_forest_script_walk_on_cue(void);
void functest_st05_St05_steer_with_ground_limit(void);
void functest_st0e_Stg_hit_switch_press(void);
void functest_st13_Stg_hit_switch_press(void);
void functest_st14_Stg_hit_switch_press(void);
void functest_st05_Stg_throwable_fly(void);
void functest_st09_Stg_throwable_fly(void);
void functest_st0a_Stg_throwable_fly(void);
void functest_st0b_Stg_throwable_fly(void);
void functest_st14_Stg_throwable_fly(void);
void functest_st05_Stg_step_launched_object_blink_out(void);
void functest_st06_Stg_step_launched_object_blink_out(void);
void functest_st0a_Stg_step_launched_object_blink_out(void);
void functest_st0b_Stg_step_launched_object_blink_out(void);
void functest_st14_Stg_step_launched_object_blink_out(void);
void functest_st14_Stg_countdown_gate_step(void);
void functest_st14_Stg_fx_spark_line(void);
void functest_st1a_St1a_actor_init_with_owner(void);
void functest_st1a_St1a_choose_next_state(void);
void functest_st1a_Stg_actor_wait_anim_end_start_clip_0D(void);
void functest_st1a_St1a_init_actor_owner_states(void);
void functest_st1a_MainGate_step_scene_raising_objects(void);
void functest_st1a_St1a_spawn_heading_effects_and_fade(void);
void functest_st1a_Stg_actor_chaser_frame_update(void);
void functest_st13_Stg_actor_chaser_frame_update(void);
void functest_st1a_MainGate_setup_area_1_intro(void);
void functest_st1a_St1a_step_spinning_fade(void);
void functest_st1a_MainGate_arena_cue_07_draw_red_fan(void);
void functest_st1a_St1a_draw_packet_row(void);
void functest_st1a_MainGate_place_camera_offset_sprite(void);
void functest_st1a_St1a_draw_screen_flash(void);
void functest_st1a_Stg_colour_fade_step(void);
void functest_st06_St06_setup_scene_spawn_two_actors(void);
void functest_st06_Stg_homing_shot_draw_quads(void);
void functest_st06_Stg_linked_slot_create(void);
void functest_st06_Stg_track_place_record(void);
void functest_st06_Stg_route_turn_advance(void);
void functest_st12_Stg_intro_step(void);
void functest_st13_Stg_intro_step(void);
void functest_st10_Stg_timed_retreat_step(void);
void functest_st03_Stg_route_turn_advance(void);
void functest_st03_Stg_hoverer_chase_player(void);
void functest_st14_Stg_hoverer_chase_player(void);
void functest_st1a_Stg_hoverer_chase_player(void);
void functest_st0d_Stg_aim_state_start(void);
void functest_st0d_Stg_near_mode2_pick(void);
void functest_st0d_Stg_row_table_alloc(void);
void functest_st12_Stg_route_turn_advance(void);
void functest_st0c_Stg_route_turn_advance(void);
void functest_st0d_Stg_camera_scene_step(void);
void functest_st1b_Stg_route_turn_advance(void);
void functest_st05_Stg_route_turn_advance(void);
void functest_st08_Stg_route_turn_advance(void);
void functest_st19_St19_step_phase_02_stage_request(void);
void functest_st10_Stg_near_mode2_pick(void);
void functest_Stage_node_pair_read(void);
void functest_st03_Stg_face_near_obj_step(void);
void functest_st05_Stg_step_title_continue(void);
void functest_st05_St05_step_phase_object_frame(void);
void functest_st05_St05_actor_shadow_step(void);
void functest_st05_Stg_floater_rise_and_bob(void);
void functest_st05_St05_init_kind0_stage_object(void);
void functest_st05_St05_step_route_walk_and_retreat_0(void);
void functest_st05_St05_step_route_walk_and_retreat_2(void);
void functest_st05_Stg_init_support_choice_actor(void);
void functest_st05_Stg_landing_sequence_step(void);
void functest_st17_St17_apply_first_hit(void);
void functest_st17_St17_orbit_actor_append_near_points(void);
void functest_st17_St17_emit_sparks_below(void);
void functest_st17_func_80105CF8(void);
void functest_st17_St17_step_actor_script_pair(void);
void functest_st17_St17_draw_sphere_quads(void);
void functest_st17_St17_init_random_drift_motion(void);
void functest_st17_Stg_spawn_linked_records(void);
void functest_st17_St17_place_player_for_entry_mode_2(void);
void functest_st17_St17_place_player_for_entry_mode_3(void);
void functest_st17_St17_emit_sparks_negative_z(void);
void functest_st17_St17_cursor_effect_start(void);
void functest_st17_St17_step_cursor_effect_group(void);
void functest_st05_Stg_track_place_record(void);
void functest_st08_Stg_track_place_record(void);
void functest_st05_Stg_route_check_entry(void);
void functest_st06_Stg_route_check_entry(void);
void functest_st08_Stg_route_check_entry(void);
void functest_st05_Stg_route_update_speed(void);
void functest_st06_Stg_route_update_speed(void);
void functest_st08_Stg_route_update_speed(void);
void functest_st05_Stg_hoverer_chase_player(void);
void functest_st05_Stg_route_check_separation(void);
void functest_st06_Stg_route_check_separation(void);
void functest_st08_Stg_route_check_separation(void);
void functest_st05_St05_step_dash_to_point_face_player(void);
void functest_st05_Stg_actor_apply_hit_damage(void);
void functest_st05_Stg_route_choose_move_state(void);
void functest_st05_Stg_step_animation_block(void);
void functest_st05_Stg_step_animation_state(void);
void functest_st05_Stg_anim_palette_step(void);
void functest_st05_orb_shift(void);
void functest_st05_Stg_near_obj_register(void);
void functest_st08_Stg_update_bouncing_actor(void);
void functest_st08_St08_step_painter_talk_camera_on_kind_50(void);
void functest_st05_Title_setup_after_disc_load(void);
void functest_st05_St05_step_tossed_bounce(void);
void functest_st08_Stg_walker_slide_on_player_heading(void);
void functest_st08_Stg_step_trial_thrown_object(void);
void functest_st00_St00_wait_flag_607_swap_idx_node(void);
void functest_st00_St00_wait_player_near_set_flag_607(void);
void functest_st00_St00_test_record_in_entry_box(void);
void functest_st00_Stg_step_sprite_sequences(void);
void functest_st00_Stg_scaling_object_init(void);
void functest_st00_St00_step_shrink_y_scale_to_zero(void);
void functest_st02_Stg_scene_phase_step(void);
void functest_st02_Stg_scene_pair_spawn(void);
void functest_st02_St02_step_tumbling_arc_fx(void);
void functest_st02_Stg_scene_effect_step(void);
void functest_st02_Stg_step_sequences_ab(void);
void functest_st02_Stg_step_sequences_cd(void);
void functest_st02_Stg_scene_link_flags_init(void);
void functest_st02_Stg_scene_pair_start(void);
void functest_st02_Stg_scene_step_start(void);
void functest_st00_St00_place_at_actor_point(void);
void functest_st02_Stg_glow_draw(void);
void functest_st02_St02_init_flight_motion_object(void);
void functest_st02_St02_init_scaled_object_anim_0(void);
void functest_st02_Stg_init_sequence_actor_cd(void);
void functest_st00_St00_palette_anim_step(void);
void functest_st00_Stg_jump_toward_player_step(void);
void functest_st00_Stg_step_sprite_sequences_alt(void);
void functest_support_Support_open_step(void);
void functest_support_Support_roll_talk_step(void);
void functest_support_Support_roll_change_weapon(void);
void functest_support_Support_roll_enhance_weapon(void);
void functest_support_Support_draw_weapon_list(void);
void functest_support_Support_draw_weapon_gauge(void);
void functest_support_Support_data_talk_step(void);
void functest_support_Support_roll_enhance_choice(void);
void functest_st05_Stg_turn_shoot_substate(void);
void functest_st05_St05_step_chase_mode(void);
void functest_st05_St05_set_state_and_dispatch_f03(void);
void functest_st19_St19_turn_start_animation_1_then_unpack_pose(void);
void functest_st19_St19_turn_start_animation_1_then_unpack_pose_b(void);
void functest_st09_Stg_leaper_turn_back_start(void);
void functest_st09_Stg_actor_start_turn_around(void);
void functest_st09_Stg_actor_with_children_turn_in_place(void);
void functest_st09_Stg_actor_with_children_launch_pair(void);
void functest_st14_Stg_actor_start_turn_around(void);
void functest_st1a_Stg_actor_start_turn_around(void);
void functest_st0b_Stg_cue_player_idle(void);
void functest_st0b_Stg_cue_player_clear_script_bytes(void);
void functest_st0b_Stg_turn_z_offset_return_xplus_up(void);
void functest_st09_Stg_leaper_leap_start(void);
void functest_st09_Stg_leaper_leap_air(void);
void functest_st09_Stg_leaper_wait_step(void);
void functest_st0a_St0a_woods_boss_step_pick_side_anim(void);
void functest_st0a_Stg_step_angle_away(void);
void functest_st0a_St0a_woods_boss_release(void);
void functest_st0a_Stg_timed_retreat_step(void);
void functest_st0a_Stg_launch_from_third_point(void);
void functest_st0a_Stg_near_mode2_pick(void);
void functest_st0a_Stg_entry_setup(void);
void functest_st01_Stg_entry_setup(void);
void functest_st02_Stg_entry_setup(void);
void functest_st07_Stg_entry_setup(void);
void functest_st0d_Stg_entry_setup(void);
void functest_st0f_Stg_entry_setup(void);
void functest_st1c_Stg_entry_setup(void);
void functest_st14_Stg_entry_setup(void);
void functest_st15_Stg_entry_setup(void);
void functest_st16_Stg_entry_setup(void);
void functest_st17_Stg_entry_setup(void);
void functest_st18_Stg_entry_setup(void);
void functest_st1d_Stg_entry_setup(void);
void functest_st1e_Stg_entry_setup(void);
void functest_st0a_St0a_step_homing_object_fall(void);
void functest_support_Support_draw_frame(void);
void functest_support_Support_build_weapon_list(void);
void functest_st00_Stg_tile_trigger_wait(void);
void functest_st09_Stg_tile_trigger_wait(void);
void functest_st09_Stg_jump_toward_player_step(void);
void functest_Card_free_blocks(void);
void functest_card_layer(void);
void functest_card_pack(void);
void functest_Pool_take_class60_actor(void);
void functest_st00_Stg_watch_spawn_list(void);
void functest_st00_Stg_actor_mode_update(void);
void functest_st00_Stg_actor_back_off_and_fire(void);
void functest_st00_Stg_interactive_object_state(void);
void functest_st00_Stg_bounce_update(void);
void functest_st00_Stg_take_hit_stagger_or_defeat(void);
void functest_st00_Stg_actor_wait_or_wake(void);
void functest_st00_Stg_actor_wander_walk(void);
void functest_st00_Stg_actor_charge_at_player(void);
void functest_st1a_Stg_actor_charge_at_player(void);
void functest_st05_Stg_hopper_hop_back(void);
void functest_st06_Stg_hopper_hop_back(void);
void functest_st0a_Stg_hopper_hop_back(void);
void functest_st0c_Stg_hopper_hop_back(void);
void functest_st08_Stg_walker_turn_back_after_hits(void);
void functest_st12_Stg_walker_turn_back_after_hits(void);
void functest_st1b_Stg_walker_turn_back_after_hits(void);
void functest_st03_Stg_route_walk_to_point(void);
void functest_st05_Stg_route_walk_to_point(void);
void functest_st08_Stg_route_walk_to_point(void);
void functest_st12_Stg_route_walk_to_point(void);
void functest_st19_Stg_route_walk_to_point(void);
void functest_Moji_start_slot_message(void);
void functest_Card_choose_card(void);
void functest_Card_load_slots(void);
void functest_Save_image_seal(void);
void functest_Save_image_check(void);
void functest_Card_slot_save_load(void);
void functest_Moji_sub_03_frame_place(void);
void functest_Nearobj_pair_collide(void);
void functest_Moji_build_window_prims(void);
void functest_Moji_draw_window_background(void);
void functest_Moji_cmd_97_choice_select(void);
void functest_Debug_text_append(void);
void functest_Actor_turn_by_buttons(void);
void functest_Actor_action_choose_by_facing(void);
void functest_Map_probe_move_blocked(void);
void functest_Map_probe_ceiling(void);
void functest_Moji_sub_00_frame_unfold(void);
void functest_Moji_cmd_A4_wait_frames(void);
void functest_Game_restore_saved_work(void);
void functest_Scene_apply_area_lock_rows(void);
void functest_Stage_idx_swap_node(void);
void functest_Chase_step_toward_player_with_yaw(void);
void functest_Math_steer_direction(void);
void functest_Game_over_state(void);
void functest_Player_resume_sounds(void);
void functest_Island_map_step(void);
void functest_Dbg_menu_step(void);
void functest_Mode_menu_step(void);
void functest_Island_map_marker_draw(void);
void functest_Start_down_menu_step(void);
void functest_Hud_step(void);

void functest_st00_Stg_timed_turn_to_player(void);
void functest_st0b_St0b_step_turret_sweep_fire(void);
void functest_st0b_Stg_setup_lake_boat_encounter(void);
void functest_st00_Stg_walk_in_arena(void);
void functest_st1a_St1a_init_carrier_attachment(void);
void functest_st1a_St1a_register_motion_segments(void);
void functest_st1a_Stg_draw_radial_bands(void);
void functest_st1a_Stg_cutscene_player_track_step(void);
void functest_st1a_Stg_init_scaled_motion(void);
void functest_st1a_Stg_step_scaled_motion(void);
void functest_st1a_Stg_boss_step_select_attack(void);
void functest_st1a_St1a_bob_one_cycle_then_set_flag_58(void);
void functest_st1a_Stg_transition_step(void);
void functest_st1a_MainGate_step_camera_entry(void);
void functest_st1a_Stg_place_owner_orbit_sprite(void);
void functest_st0b_Stg_scroll_vram_strips(void);
void functest_st05_Stg_update_paired_actor(void);
void functest_st0b_Stg_update_multi_part_actor(void);

void functest_st0b_Stg_init_lake_multipart_actor(void);
void functest_st08_Stg_update_score_scene(void);
void functest_st1a_Stg_homing_trail_step(void);
void functest_st1a_Stg_intro_effect_step(void);
void functest_st05_Stg_hit_spin_step(void);
void functest_st0b_Stg_waypoint_component_step(void);
void functest_st19_St19_step_group_09_actor_cues(void);
void functest_st19_St19_step_group_0B_actor_cues(void);


void functest_st14_Stg_actor_knockback_step(void);
void functest_famport1_angles_toward(void);
void functest_st11_Stg_launch_from_third_point(void);
void functest_st10_Stg_launch_from_third_point(void);
void functest_st0c_Stg_launch_from_third_point(void);
void functest_st0a_Stg_launch_from_second_point(void);
void functest_st0c_Stg_launch_from_second_point(void);
void functest_st10_Stg_launch_from_second_point(void);
void functest_st11_Stg_launch_from_second_point(void);



void functest_famport1_angles(void);
void functest_stagefam8_200(void);
void functest_stagefam8_236(void);
void functest_stagefam8_340(void);
void functest_st19_St19_step_aim_release_child(void);
void functest_st19_St19_choose_direction(void);
void functest_st06_St06_step_intro(void);
void functest_st06_St06_queue_joint_4_near_entry(void);
void functest_st19_St19_start_clip_01_with_sound_1B4(void);
void functest_st06_St06_table_cue_actor_update(void);
void functest_st06_Stg_child_refresh_or_release(void);
void functest_st06_Stg_step_saved_path_return(void);
void functest_st19_St19_step_actor_clip_06_script_cues(void);
void functest_st06_Stg_advance_player_entry1(void);
void functest_st06_Stg_advance_player_entry4(void);
void functest_st06_St06_step_damage_and_death_fx(void);
void functest_st0e_St0e_select_prompt_zone(void);
void functest_shl_02_Shl_initialize_aimed_shot(void);
void functest_shl_0b_Shl_update_timed_effect(void);
void functest_shl_06_Shl06_update_shot(void);
void functest_shl_06_Shl06_initialize_spread_shots(void);
void functest_shl_03_Shl03_update_shot(void);
void functest_st12_St12_step_actor_model_matrix(void);
void functest_shl_05_Shl05_initialize_shot(void);
void functest_shl_0d_Shl_append_beam_segments(void);
void functest_shl_0d_Shl_initialize_segmented_beam(void);
void functest_st03_Stg_near_mode2_pick(void);
void functest_st04_Stg_near_mode2_pick(void);
void functest_st05_Stg_near_mode2_pick(void);
void functest_st06_Stg_near_mode2_pick(void);
void functest_st0c_Stg_near_mode2_pick(void);
void functest_st0c_Stg_hopper_chase_player(void);
void functest_st10_Stg_hopper_chase_player(void);
void functest_st19_Stg_near_mode2_pick(void);
void functest_st1a_Stg_near_mode2_pick(void);
void functest_st1b_Stg_near_mode2_pick(void);
void functest_st08_Stg_near_mode2_pick(void);
void functest_st00_Stg_interactive_object_spawn_ahead(void);
void functest_st09_Stg_interactive_object_spawn_ahead(void);
void functest_st0e_Stg_interactive_object_spawn_ahead(void);
void functest_st0b_Stg_near_mode2_pick(void);
void functest_st03_Stg_player_dialog_step(void);
void functest_st1c_Stg_near_mode2_pick(void);
void functest_st12_Stg_near_mode2_pick(void);
void functest_st0f_Stg_near_mode2_pick(void);
void functest_st03_Stg_anim_palette_step(void);
void functest_st03_Stg_five_tile_anim_init(void);
void functest_st11_Stg_entry_setup(void);
void functest_st13_Stg_five_tile_anim_init(void);
void functest_st15_St15_cue_place_and_enable_actors(void);
void functest_shl_0d_Shl_update_segmented_beam(void);
void functest_shl_04_Shl04_update_follow_matrix(void);
void functest_shl_04_Shl04_update_follow(void);
void functest_shl_07_Shl07_initialize_attraction(void);
void functest_st0a_Stg_shooter_fire(void);

void functest_st0a_Stg_turning_actor_fire_burst(void);
void functest_st0a_Stg_ring_rows_emit_expand(void);
void functest_st0a_Stg_ring_rows_emit_fade(void);
void functest_st0a_Stg_actor_shadow_step(void);


void functest_st14_Stg_actor_hit_hop_launch(void);
void functest_st14_St14_spawn_crossing_fx(void);
void functest_st13_func_8010D9F8(void);
void functest_st14_St14_stop_at_crossing_fx_tail(void);
void functest_st14_Stg_fx_sparks_update(void);
void functest_st14_Stg_vram_strip_scroll(void);
void functest_st09_Stg_turn_toward_player(void);
void functest_st04_Stg_pick_weighted_branch(void);
void functest_st05_Title_intro_camera_request(void);
void functest_st05_Stg_run_turn_countdown(void);

void functest_st0a_Stg_turning_actor_step(void);

void functest_Hud_life_gauge_close(void);

void functest_st11_Stg_hopper_chase_player(void);
void functest_st0a_Stg_hopper_chase_player(void);

void functest_st11_Stg_near_mode2_pick(void);
void functest_st11_Stg_shot_init(void);

void functest_st06_St06_spawn_actor_from_source(void);
void functest_st06_St06_spawn_actor_pair_from_sources(void);
void functest_st06_St06_apply_hit_damage_step_2(void);
void functest_st06_St06_apply_hit_damage_mode_3(void);
#endif

void functest_st19_St19_track_target_and_turn(void);

void functest_st0e_Stg_reset_cardon_spinning_object(void);

void functest_st0e_St0e_start_child_move_substate_3(void);

void functest_st0e_St0e_init_hurtable_marker_object(void);


void functest_st05_St05_finish_title_player_handoff(void);
void functest_st04_Stg_step_north_gate_camera(void);
void functest_st05_Stg_init_actor_companion(void);
void functest_st05_Stg_init_animation_block(void);
void functest_st05_St05_step_ground_wave(void);



void functest_st17_St17_timed_paired_script_actor_update(void);

void functest_st17_St17_group_0B_actor_update(void);

void functest_st06_Stg_talker_init_keep_f09_51A4(void);

void functest_st06_Stg_talker_init_keep_f09_51CC(void);

void functest_st06_Stg_talker_init_keep_f09_513C(void);

void functest_st06_St06_talker_init_53D0(void);

void functest_st06_Stg_talker_init_keep_f09_53DC(void);

void functest_st06_Stg_step_actor_motion_snapshot(void);

void functest_st00_St00_set_matrix_at_slot0_actor_midpoint(void);
void functest_st00_Stg_step_sequences_ab(void);
void functest_st00_Stg_slot_hit_reaction(void);



void functest_st06_Stg_hopper_chase_player(void);
void functest_st06_Stg_hopper_bounce_drop(void);

void functest_st06_Stg_init_contact_approach(void);
void functest_st00_Stg_breakable_tip_over(void);


void functest_st00_Stg_shootable_object_die(void);


void functest_st0b_St0b_start_animation_A_script_row_3(void);
void functest_st0b_St0b_step_cued_jitter(void);
















void functest_st0b_St0b_variant_script_actor_update(void);

void functest_st0b_St0b_script_actor_A570_update(void);

void functest_st0b_St0b_lake_cued_actor_update(void);

void functest_st0b_St0b_step_mode_and_payload(void);
void functest_st00_Stg_anim_palette16_step(void);
void functest_st00_St00_run_entry_op_list(void);


void functest_st0b_St0b_start_animation_0_script_row_0(void);




void functest_st09_Stg_start_hit_knockback(void);

void functest_st09_Stg_leaper_check_wall_and_ground(void);
void functest_st09_Stg_ground_check_flags(void);


void functest_st09_Stg_actor_reaction_begin(void);



void functest_st09_Stg_actor_variant_init(void);
void functest_st09_Stg_enemy_hit_step(void);



void functest_st09_Stg_actor_update(void);
void functest_st09_Stg_two_child_actor_update(void);
void functest_st09_Stg_ground_obj_mode1_watch(void);


void functest_st05_Stg_hopper_chase_player(void);
void functest_st09_Stg_slot_hit_reaction(void);


void functest_st08_Stg_intro_step(void);

void functest_st09_Stg_shootable_object_die(void);

void functest_st14_Stg_actor_reaction_begin(void);

void functest_st1d_Stg_actor_reaction_begin(void);

void functest_st1d_Stg_actor_reaction_begin_alt(void);



void functest_st1d_Stg_link_wait_step(void);

void functest_st14_Stg_ground_check_flags(void);
void functest_st1d_Stg_chase_player_timed(void);
void functest_st09_Stg_chase_player_timed(void);
void functest_st0e_Stg_chase_player_timed(void);

void functest_st14_Stg_chase_player_timed(void);
void functest_st1d_Stg_chase_player_timed_b(void);
void functest_st14_Stg_title_controller_init(void);


void functest_st14_Stg_actor_variant_init(void);

void functest_st1d_Stg_actor_variant_init(void);




void functest_st14_Stg_actor_update(void);

void functest_st14_Stg_entry_object_wait_player_use(void);
void functest_st1d_Stg_interactive_object_state(void);
void functest_st09_Stg_interactive_object_state(void);
void functest_st1a_Stg_interactive_object_state(void);
void functest_st06_St06_cutscene_stage_step(void);



void functest_st13_Stg_leaper_check_wall_and_ground(void);
void functest_st19_St19_step_actor_clip_01_slide_z(void);
void functest_st19_St19_early_script_actor_frame_update(void);
void functest_st19_St19_group_actor_frame_update(void);
void functest_st19_St19_init_eight_point_actor(void);
void functest_Camera_aim_at_target(void);
void functest_st13_Stg_ground_obj_mode1_watch(void);
void functest_st13_Stg_near_mode2_pick(void);
void functest_st13_Stg_enemy_hit_step(void);
void functest_st13_Stg_actor_variant_init(void);
void functest_Model_draw_jointed_pools(void);
void functest_st13_Stg_entry_object_wait_player_use(void);
void functest_Cd_state_read_range(void);
void functest_Cd_read_buffer_start(void);
void functest_Debug_mem_view_draw(void);
void functest_Debug_draw_crash_screen(void);
void functest_Load_screen_spin_step(void);
void functest_Game_run_frame_loop(void);
void functest_logo_Logo_fade_setup(void);

void functest_st0e_Stg_actor_reaction_begin(void);

void functest_st0e_Stg_leaper_check_wall_and_ground(void);
void functest_st1a_Stg_ground_check_flags(void);



void functest_st0e_Stg_start_hit_knockback(void);

void functest_st1e_Ending_init_forward_actor(void);
void functest_st1e_Ending_step_kind_09_effect(void);
void functest_st1e_Ending_step_kind_34_effect(void);
void functest_st15_St15_init_object_vertex_schedules_10_13(void);
void functest_st15_St15_init_actor_model_a(void);
void functest_st15_Stg_step_kind_0a_epilogue_actor(void);
void functest_st0b_St0b_init_oscillating_actor(void);
void functest_st0b_St0b_init_scene_variant_actor(void);


void functest_st0e_Stg_actor_variant_init(void);
void functest_st0e_Stg_title_controller_init(void);






void functest_st1a_Stg_ground_obj_mode1_watch(void);
void functest_st1a_Stg_enemy_hit_step(void);

void functest_st1a_Stg_actor_update(void);


void functest_st0e_Stg_entry_object_wait_player_use(void);
void functest_st0e_Stg_init_entry_object(void);
void functest_st13_Stg_init_entry_object(void);
void functest_st14_Stg_init_entry_object(void);

void functest_st07_Stg_init_animated_actor(void);

void functest_st07_Stg_init_scene_actor(void);

void functest_st07_Stg_step_actor_motion_snapshot(void);

void functest_st07_St07_init_scheduled_actor_alt(void);
void functest_st07_St07_step_actor_anim_13(void);
void functest_st07_Stg_step_scripted_actor(void);
void functest_st07_St07_step_spinning_transform(void);
void functest_st03_St03_init_forest_dialog_partner(void);
void functest_st03_Stg_talk_npc_setup_case(void (*fn)(unsigned char *), unsigned addr);
void functest_st03_Stg_step_forest_cued_actor(void);
void functest_st03_St03_init_forest_dialog_lead(void);
void functest_st0a_St0a_set_woods_actor_anim_19_wait_scene_5(void);
void functest_st0a_St0a_set_woods_actor_anim_10_wait_scene_4(void);
void functest_st0a_Stg_step_woods_actor_turn_entry(void);
void functest_st0a_Stg_leash_obj_init(void);
void functest_st0a_Stg_step_woods_turning_actor(void);
void functest_st0a_Stg_step_woods_rising_actor(void);
void functest_st0a_func_8010F774(void);
void functest_st0a_func_8010F1F0(void);
void functest_st06_St06_start_anim_10_select_table_0(void);
void functest_st06_St06_start_anim_1_select_table_0(void);
void functest_st06_St06_init_forward_motion_launch(void);
void functest_st06_St06_init_table_cue_actor(void);
void functest_st06_St06_init_tab_actor_and_slide_x(void);
void functest_st06_Stg_actor_init_with_anim_f0E(void);
void functest_st06_Stg_leash_obj_init(void);

void functest_st19_St19_init_group_actor_script_cursors(void);
void functest_st12_Stg_leash_obj_init(void);
void functest_st17_Stg_step_scene_model_scripts_and_animation(void);
void functest_st17_St17_group_09_step_timed_text(void);
void functest_st17_St17_group_09_step_scene_scripts(void);
void functest_st17_St17_group_06_step_clips_and_cued_scripts(void);

void functest_st1a_MainGate_step_kind_13_sub_1_actor(void);
void functest_shl_0a_Shl_update_ballistic_shell(void);
void functest_st19_Stg_near_actor_init(void);

void functest_st06_St06_start_anim_1_select_table_1(void);
void functest_st06_St06_start_anim_4_select_table_8_stop_tick(void);
void functest_st06_St06_step_scene_effect_model(void);
void functest_st06_St06_init_scene_actor_flight(void);
void functest_st06_St06_init_scene_actor_wait_selector_1(void);
void functest_st06_St06_play_scene_actor_last_anim(void);
void functest_st06_St06_turn_to_player_then_post_request(void);
void functest_st0f_St0f_init_talk_npc(void);
void functest_support_Support_model_b_init(void);
void functest_st12_Stg_near_actor_init(void);


void functest_st1a_Stg_actor_chase_player(void);

void functest_st1a_MainGate_step_scene_timed_actor(void);

void functest_st1a_MainGate_step_kind_09_actor(void);

void functest_st1a_MainGate_step_kind_0B_actor(void);



void functest_st0c_Stg_leash_obj_init(void);



void functest_st19_St19_step_actor_clip_07_script_cues(void);
void functest_st19_St19_step_actor_clip_04_script_cues(void);
void functest_st19_St19_init_early_script_actor(void);
void functest_st08_St08_init_introduction_actor(void);
void functest_st08_Stg_leash_obj_init(void);
void functest_st01_Stg_title_sprite_update(void);
void functest_st06_Stg_throwable_fly(void);
void functest_st00_Stg_throwable_fly(void);
void functest_st00_Stg_step_launched_object_blink_out(void);

void functest_st14_St14_boss_update_contact_flags(void);
void functest_st10_Stg_leash_obj_init(void);
void functest_st10_Stg_turning_actor_init(void);
void functest_st1a_Stg_init_actor_record(void);
void functest_st14_St14_boss_update_near_slots(void);
void functest_st14_St14_boss_apply_hits(void);
void functest_st14_St14_boss_step_close_turn(void);
void functest_st14_St14_boss_step_charge(void);
void functest_st17_St17_step_timed_effect_bob(void);
void functest_st06_Stg_path_mover_step(void);
void functest_st14_Stg_actor_hops_forward(void);

void functest_st0d_St0d_init_boat_shop_actor_scripts(void);
void functest_st0d_St0d_init_boat_shop_script_actor(void);
void functest_st00_St00_matrix_actor_setup(void);
void functest_st03_St03_init_dialog_actor_on_floor(void);
void functest_st0f_St0f_init_turn_sequence_actor(void);
void functest_st13_Stg_actor_chaser_check_wall_and_ground(void);
void functest_st1a_Stg_actor_chaser_check_wall_and_ground(void);
void functest_st0f_Stg_near_actor_init(void);
void functest_st0d_Stg_step_scene_model_scripts_and_animation(void);
void functest_st0d_St0d_run_scene_animation_actor(void);
void functest_st0d_St0d_step_boat_shop_timed_actor(void);

void functest_st1e_Ending_step_kind_13_effect(void);
void functest_st1e_Ending_step_kind_17_effect(void);
void functest_st1e_Ending_step_kind_26_effect(void);
void functest_st1e_Ending_step_kind_38_effect(void);
void functest_st1d_St1d_init_actor_and_child(void);
void functest_st09_Stg_step_launched_object_blink_out(void);

void functest_st03_Stg_actor_init_on_floor(void);
void functest_st03_Stg_leash_obj_init(void);
void functest_st05_Stg_actor_init_with_anim_f0E(void);
void functest_st05_St05_init_kind9_scene_actor(void);
void functest_st1c_Stg_near_actor_init(void);
void functest_st05_St05_step_scene_actor_intro(void);
void functest_st05_St05_init_landing_actor(void);







void functest_st17_St17_step_orbit_actor_defeated(void);
void functest_st17_St17_transform_18_model_points(void);


void functest_st05_Stg_leash_obj_init(void);






void functest_st00_St00_init_actor_slot_flags(void);
void functest_st00_St00_init_tracked_scene_actor(void);
void functest_st04_St04_init_talk_npc(void);
void functest_st04_St04_init_north_gate_actor(void);
void functest_st04_Stg_near_actor_init(void);
void functest_st05_Stg_near_actor_init(void);
void functest_st0a_Stg_near_actor_init(void);
void functest_st0c_Stg_near_actor_init(void);

void functest_st1b_Flutter_init_actor_model_b(void);
void functest_st03_Stg_walker_appear_at_player(void);
void functest_st03_Stg_tile_script_event_run(void);
void functest_st04_St04_step_held_player_message_music(void);
void functest_st04_St04_step_held_player_messages_D2_D3(void);
void functest_st05_St05_step_scene_670(void);
void functest_st05_St05_step_player_request_45_then_free(void);
void functest_st0c_Stg_hold_marker_hold_player(void);
void functest_st10_Stg_walker_appear_at_player(void);
void functest_st10_Stg_hold_marker_hold_player(void);
void functest_st11_Stg_hold_marker_hold_player(void);
void functest_st12_Stg_walker_appear_at_player(void);
void functest_st13_Stg_walker_appear_at_player(void);
void functest_st13_Stg_tile_script_event_run(void);
void functest_st1b_Stg_walker_appear_at_player(void);
void functest_st1b_Stg_tile_script_event_run(void);
void functest_st13_Stg_interactive_object_state(void);
void functest_st09_St09_init_three_tile_offsets(void);
void functest_st0e_Stg_interactive_object_state(void);
void functest_st14_Stg_interactive_object_state(void);
void functest_st05_St05_init_scene_cue_script(void);
void functest_st16_StgFx_step_particle_emitter(void);
void functest_st16_Stg_step_flight_actor_spawn_and_countdown(void);
void functest_st10_Stg_hopper_bounce_drop(void);
void functest_st10_Stg_actor_shadow_take_hit(void);
void functest_st0c_Stg_stage_start_setup_cue_script(void);
void functest_st0c_Stg_stage_start_step(void);
void functest_st0c_Stg_hopper_bounce_drop(void);
void functest_st0c_Stg_actor_shadow_take_hit(void);
void functest_st09_Stg_obj_links_timed_step_forward(void);
void functest_st09_Stg_timed_step_back(void);
void functest_st09_Stg_obj_links_step_spin(void);
void functest_st09_Stg_actor_wait_or_wake(void);
void functest_st09_Stg_actor_wander_walk(void);
void functest_st0c_func_80107530(void);
void functest_st0c_Stg_turn_z_step(void);
void functest_st10_func_80107254(void);
void functest_st10_Stg_walker_pick_turn_rate(void);
void functest_st11_func_80105E6C(void);
void functest_st08_St08_init_fade_message_actor(void);
void functest_st13_Stg_actor4e0_wait_for_flag(void);


void functest_st15_St15_init_actor_model_b(void);
void functest_stg_ground_obj_mode_starts(void);
void functest_st09_Stg_ground_obj_mode6_set_walk_frames(void);
void functest_st1a_Stg_step_model_row_script_pair_3F(void);
void functest_st0b_Stg_step_oscillating_actor(void);
void functest_st04_Stg_watch_turn_to_home_facing(void);
void functest_st04_Stg_waypoint_actor_init(void);
void functest_st1a_Stg_spark_release_from_emitter(void);
void functest_st1a_Stg_actor_set_anim_keep_frame(void);
void functest_st09_Stg_ground_obj_mode5_slide(void);
void functest_st13_Stg_actor_walk_toward_player(void);
void functest_st05_Stg_route_member_check_stop(void);
void functest_st13_Stg_actor_spark_attack_backstep(void);
void functest_st13_Stg_spark_emitter_init(void);
void functest_st1a_Stg_gunner_run(void);
void functest_st1a_Stg_actor_get_up_turn_then_chase(void);
void functest_st06_St06_step_message_38_actor_cue_a(void);
void functest_st0b_Stg_follow_slot0_jitter_step(void);
void functest_st14_Stg_actor_hit_hop_start(void);
void functest_st0b_Stg_cue_player_walk_neg_z_30_ticks(void);
void functest_st0b_Stg_cue_player_walk_pos_z(void);
void functest_st04_Stg_route_phase_pause(void);
void functest_st0d_St0d_animation_preview_init(void);
void functest_st09_Stg_ground_obj_mode6_walk(void);
void functest_st13_Stg_ground_obj_mode6_walk(void);
void functest_st1a_Stg_ground_obj_mode6_walk(void);
void functest_st1b_Flutter_step_talk_actor(void);
void functest_st05_St05_step_timed_trial_setup(void);
void functest_st1d_Stg_init_actor_with_children(void);


void functest_st04_St04_spawn_area_list_by_flags_z_trigger(void);
void functest_st04_St04_init_north_gate_camera_actor(void);

void functest_st04_St04_init_north_gate_tutorial_actor(void);


void functest_st08_Stg_award_a_part_spawn(void);
void functest_st1d_Stg_init_actor_record(void);
void functest_st1d_Stg_init_object_with_children(void);




void functest_st1b_Stg_near_actor_init(void);




void functest_st06_St06_talk_npc_13_setup(void);
void functest_st06_St06_init_grounded_scene_actor(void);
void functest_st06_St06_init_grounded_actor_facing_F38(void);
void functest_st06_St06_init_actor_pose_and_anim_f0E(void);
void functest_st05_St05_init_offset_actor(void);
void functest_st05_St05_step_message_37(void);
void functest_st05_St05_step_message_35(void);
void functest_st05_St05_step_timed_trial(void);

void functest_st0a_St0a_set_woods_actor_anim_9_move_on_scene_5(void);
void functest_st11_Stg_near_actor_init(void);

void functest_Stack_switch_scratchpad(void);
void functest_Stack_switch_high(void);

void functest_Cd_enqueue_4_id(void);
void functest_st05_St05_init_offset_actor_b(void);
void functest_Start_reset_player_if_changed(void);

void functest_Camera_build_eye(void);
void functest_Map_draw_queued_tiles(void);

void functest_st17_St17_init_row_table(void);
void functest_st17_St17_step_actor_positive_x_and_roll(void);
void functest_st17_St17_step_actor_positive_z_and_roll(void);
void functest_st17_St17_step_actor_negative_x(void);
void functest_st17_St17_step_table_roll_actor(void);
void functest_st17_St17_step_actor_depth_braking(void);
void functest_st0a_Stg_woods_boss_step_circle(void);
void functest_st0d_Stg_draw_slot_single(void);
void functest_st13_Stg_ground_obj_run(void);
void functest_stepper_low_cursor(void);
void functest_st13_cursor_low(void);
void functest_st13_Stg_spark_wander_step(void);
void functest_script_low_cursor(void);
void functest_st05_companion_low_link(void);
void functest_st14_St14_start_scene_25(void);
void functest_st0b_St0b_step_timed_player_chase(void);
void functest_st0b_Stg_lake_finish_spawn_waves(void);
void functest_st1d_Stg_gunner_fire_shot(void);
void functest_Bearing_step_pitch(void);
void functest_Player_build_view_matrix(void);
void functest_d16grab_restore(void);
void functest_st00_St00_emit_fx_every_eighth_call_then_free(void);
void functest_st00_StgFx_step_particle_emitter(void);
void functest_st00_St00_spawn_emitter_piece_fx(void);
void functest_st08_Stg_walker_appear_at_player(void);
void functest_st05_St05_hold_player_when_free(void);
void functest_st05_St05_phase_wander_then_rise_and_spawn(void);
void functest_st05_St05_step_phase_object_modes(void);
void functest_st05_St05_swap_route_descriptors(void);
void functest_st05_St05_tick_timer_and_test_walk_bounds(void);
void functest_st05_St05_step_halfword_table_pair(void);
void functest_st05_St05_step_scene_actor_timed_tables(void);
void functest_st05_St05_step_scene_actor_turn_after_animation(void);
void functest_st05_St05_step_timed_cue_animation(void);
void functest_st09_St09_step_chase_player_hop_at_drop(void);
void functest_st09_Stg_kind_actor_wander(void);
void functest_st09_Stg_kind_actor_chase(void);
void functest_st0a_St0a_step_scene_place_player_cd_0A(void);
void functest_st0a_St0a_step_scene_place_player_cd_09(void);
void functest_st0b_Stg_stage_start_setup_cue_script(void);
void functest_st0b_Stg_turn_z_step(void);
void functest_st14_Stg_init_script_pair_cursor(void);
void functest_d16sweep6_spark_pair(void);
void functest_st06_St06_setup_city_hall_intro(void);
void functest_st06_St06_setup_scene_with_cd_loads(void);
void functest_st02_StgFx_step_particle_emitter(void);
void functest_st05_St05_apply_hit_damage(void);
void functest_st05_St05_step_linked_signal_sounds(void);
void functest_st05_St05_turn_tilt_or_sway(void);
void functest_st05_St05_play_paprika_animation_11(void);
void functest_st05_St05_step_actor_cue_scene_3_then_free(void);
void functest_st05_St05_step_actor_halt_then_wait_companion(void);
void functest_st05_St05_step_actor_turn_to_next_waypoint(void);
void functest_st05_St05_step_timed_trial_opening(void);
void functest_st05_St05_step_one_shot_hop(void);
void functest_st0b_St0b_step_lake_sway_phase_0(void);
void functest_st02_St02_scene_step_actor_turn(void);
void functest_st02_St02_scene_arm_spin_countdown(void);
void functest_st02_St02_scene_move_y_until_frame_11(void);
void functest_st02_St02_scene_wait_animation_frame_10(void);
void functest_st02_St02_scene_move_z_until_frame_18(void);
void functest_st02_St02_scene_start_animation_07_set_timer_5A(void);
void functest_st02_St02_scene_wait_animation_frame_1C(void);
void functest_st02_St02_advance_linked_phase_on_timer(void);
void functest_st02_St02_scene_start_animation_04_at_frame_22(void);
void functest_st02_St02_scene_reload_entry_on_key_change(void);
void functest_st02_St02_scene_start_animation_09(void);
void functest_st02_St02_scene_step_actor_spin(void);
void functest_st02_St02_scene_start_animation_02_at_frame_00(void);
void functest_st02_St02_scene_advance_actor_state(void);
void functest_st02_St02_scene_start_animation_03_at_frame_00(void);
void functest_st02_St02_scene_start_animation_01_at_frame_00(void);
void functest_st02_St02_scene_move_z_until_frame_17(void);
void functest_st02_St02_scene_move_y_count_frame_1B(void);
void functest_st06_St06_init_city_hall_linked_slots(void);
void functest_st06_St06_place_city_hall_linked_slots(void);
void functest_st0e_St0e_setup_cutscene(void);
void functest_st0c_Stg_run_state_clear_f48(void);
void functest_st11_Stg_run_state_clear_f35C(void);
void functest_st19_St19_scene_actor_clear_f0D_once(void);
void functest_st19_St19_scene_actor_clear_f0D_once_b(void);
void functest_st16_Stg_step_animation_1(void);
void functest_st19_Stg_step_animation_1(void);
void functest_st19_Stg_step_animation_1_b(void);
void functest_st06_Stg_fx_spawn_kind5_at_point(void);
void functest_st06_Stg_fx_spawn_kind5_at_point_b(void);
void functest_st14_Stg_fx_spawn_kind5_at_point(void);
void functest_st06_Stg_talker_turn_to_player_request_513C(void);
void functest_st06_Stg_talker_turn_to_player_request_51A4(void);
void functest_st06_Stg_talker_turn_to_player_request_53DC(void);
void functest_st14_Stg_actor_hop_airborne(void);
void functest_st03_Stg_follow_waypoint_route(void);
void functest_st1a_Stg_actor_take_hit(void);
void functest_st1d_Stg_actor_take_hit(void);
void functest_st0b_Stg_effect_rise_to_apex(void);
void functest_st05_Stg_floater_collect(void);
void functest_st0b_Stg_turn_z_offset_slide_xminus_down(void);
void functest_st0e_Stg_player_contact_tip_over(void);
void functest_st14_Stg_actor_queue_near_record(void);
void functest_st0e_Stg_fx_sparks_init(void);
void functest_st0b_Stg_step_model_row_halfword_script_pair_rows_10_12(void);
void functest_st00_Stg_step_breakable_ruin_hit(void);


void functest_st05_St05_defer_record_10C_free_2C34(void);

void functest_st05_St05_turn_to_point_ahead_of_linked_object_2264(void);
void functest_st0e_Stg_obj_init_child(void);

void functest_st04_St04_step_anim_chain_10_11_17(void);
void functest_st17_St17_step_part_spiral(void);
void functest_st02_St02_step_flight_reset_and_effect_ramp(void);
void functest_st04_St04_step_quarter_turn_hit_check(void);
void functest_st0e_Stg_init_flagged_model_effect(void);

void functest_st00_St00_setup_ruin_exit_scene(void);

void functest_st00_Title_step_cue_00_timed_actor_modes(void);

void functest_st05_St05_step_scene_actor_vertical_coast(void);
void functest_st02_Stg_scene_init_script(void);
void functest_st05_St05_step_paired_actor_wait_60_frames(void);
void functest_st03_Stg_step_forest_dialog_lead(void);

void functest_st01_St01_draw_title_strip(void);
void functest_st0e_Stg_door_open_on_flag_7B1_at_tile(void);
void functest_st13_Stg_door_open_on_flag_7B1_at_tile(void);
void functest_st14_Stg_door_open_on_flag_7B1_at_tile(void);
void functest_st1a_Stg_door_open_on_flag_7B1_at_tile(void);
void functest_st13_Stg_anim_palette_step(void);
void functest_st14_Stg_anim_palette_step(void);
void functest_st15_Stg_anim_palette_step(void);
void functest_st16_Stg_anim_palette_step(void);
void functest_st17_Stg_anim_palette_step(void);
void functest_st1a_Stg_anim_palette_step(void);
void functest_st1d_Stg_anim_palette_step(void);
void functest_st1e_Stg_anim_palette_step(void);
void functest_st0b_Stg_turn_z_variant_update(void);
void functest_st0c_Stg_turn_z_variant_update(void);
void functest_st05_Title_init_object_tables(void);
void functest_st05_St05_step_downtown_contact_actor(void);
void functest_st1a_Stg_boss_step_release_linked_object(void);
void functest_st10_Stg_homing_shot_init(void);
void functest_st17_Stg_homing_shot_init(void);
void functest_st19_Stg_homing_shot_init(void);
void functest_st0b_Stg_slot_emitter_spiral_step(void);
void functest_st0d_Stg_slot_emitter_spiral_step(void);
void functest_st0f_Stg_step_player_turn_sequence(void);
void functest_st05_St05_step_attack_actor_shadow(void);

void functest_st04_St04_step_player_message_scene(void);
void functest_st13_Stg_actor_variant_step(void);
