# Every place that queues a shadow, a sprite or a line (N9)

Made by `tools/pc/elemcensus.py --write`; do not edit. `--check` (tests/test_elemcensus.py) fails when it is
not the tree's. What the columns mean and what the tool cannot see: the tool's own text; the rule:
[interpolation.md](interpolation.md), "N9 as built".

- **Owner.** A record shadow's owner is the record it is called with (the column "record"). Every other
  element's owner is the record the pool walk is stepping when the call runs (`key_step`); outside a step
  there is none and the element gets no key (`no_step_owner`).
- **A pass.** "one a call": the call is in no loop of its function. How often the function runs for one owner
  in a pass is not read here: the store checks it as the game runs (twice the same owner, place and number in
  a pass: no key from that place for the rest of the run; a record with two shadows: none until its slot is
  taken anew).
- **Order.** "fixed": no `if`, `switch` or loop of its function around the call; else "conditional" (the
  elements around it change places from pass to pass, which is why a count is never an identity).
- **Identity.** "the record"; "declared: part n" (the line before the call says `PC_HOOK(key_part, n);`);
  "withheld: no declaration" (drawn as the original draws it, counted `no_identity`).

## Totals

| Writer | Kind | Calls | The record | Declared | Withheld | In a loop | Conditional |
|---|---|---|---|---|---|---|---|
| `Shadow_queue_actor` | shadow | 269 | 269 | 0 | 0 | 0 | 210 |
| `Shadow_queue_actor_unclamped` | shadow | 1 | 1 | 0 | 0 | 0 | 1 |
| `Effect_take_sprite_primitive` | sprite or square | 56 | 0 | 1 | 55 | 25 | 20 |
| `Effect_take_line_primitive` | line | 6 | 0 | 0 | 6 | 2 | 1 |
| `Shadow_queue_at_ground` | shadow | 25 | 0 | 2 | 23 | 1 | 20 |

All: 357 calls in 116 files. Appends to the sprite queue outside the writers: 2 (the two known overlay files; no record, no key: `no_record`). Calls of `Effect_draw_queued_squares` outside its own file: 0 (the square kind is never drawn; its switch is off). Writer names in comments: 290; in arms the PC build does not compile: 0; prototypes and definitions: 144. Functions still `INCLUDE_ASM` in the files read (not seen by this tool): 0 in 0 files.

## Sprites, lines and shadows at a position

| Place | Function | Writer | Record or position | A pass | Order | Identity |
|---|---|---|---|---|---|---|
| main/effect_scale_radial.c:496 | `Effect_draw_radial_lines` | `line_primitive` |  | several (in a loop) | conditional | withheld: no declaration |
| main/stage_fx.c:1348 | `Stage_pickup_update` | `sprite_primitive` |  | one a call | conditional | declared: part 0 |
| ovl/shl_08/homing_shot.c:259 | `Shl08_draw_trail` | `line_primitive` |  | one a call | fixed | withheld: no declaration |
| ovl/shl_08/homing_shot.c:269 | `Shl08_draw_trail` | `line_primitive` |  | several (in a loop) | conditional | withheld: no declaration |
| ovl/st02/flight_motion.c:1329 | `St02_step_tumbling_arc_fx` | `at_ground` | `&((St02TumbleFx *)fx)->pos` | one a call | fixed | withheld: no declaration |
| ovl/st03/hoverers_tile_cubes.c:1085 | `Stg_hoverer_run` | `at_ground` | `(u8 *)rec + 0xAC` | one a call | conditional | withheld: no declaration |
| ovl/st05/stage_objects.c:930 | `St05_step_attack_actor_shadow` | `at_ground` | `&v` | one a call | conditional | declared: part 0 |
| ovl/st05/stage_objects.c:938 | `St05_step_attack_actor_shadow` | `at_ground` | `&v` | several (in a loop) | conditional | declared: part i |
| ovl/st05/stage_objects.c:4086 | `Stg_sprite_drop_step` | `at_ground` | `&rec->pos` | one a call | conditional | withheld: no declaration |
| ovl/st05/stage_objects.c:6392 | `Stg_hoverer_run` | `at_ground` | `(u8 *)&((St05ModelRec *)obj)->pos_copy` | one a call | conditional | withheld: no declaration |
| ovl/st06/charge_and_path_actors.c:451 | `St06_step_actor_with_variant_dispatch` | `at_ground` | `(u8 *)h + 0x14` | one a call | fixed | withheld: no declaration |
| ovl/st06/flyers_and_routes.c:167 | `Stg_update_flyer` | `at_ground` | `&actor->pos` | one a call | conditional | withheld: no declaration |
| ovl/st06/flyers_and_routes.c:2406 | `Stg_homing_shot_draw_quads` | `sprite_primitive` |  | several (in a loop) | conditional | withheld: no declaration |
| ovl/st06/route_and_puff_fx.c:837 | `Stg_step_jittered_quad_effect` | `sprite_primitive` |  | several (in a loop) | conditional | withheld: no declaration |
| ovl/st06/timed_motion_actors.c:170 | `St06_step_timed_motion_actor` | `at_ground` | `&((StgRec *)h)->f180[0]` | one a call | fixed | withheld: no declaration |
| ovl/st0a/boss_exit.c:471 | `St0a_update_scaled_model` | `at_ground` | `(u8 *)h + 0x38` | one a call | conditional | withheld: no declaration |
| ovl/st0a/shots_and_particles.c:789 | `Stg_sprite_drop_step` | `at_ground` | `&r->pos` | one a call | conditional | withheld: no declaration |
| ovl/st0a/shots_and_particles.c:1064 | `Stg_row_prims_emit` | `sprite_primitive` |  | several (in a loop) | conditional | withheld: no declaration |
| ovl/st0a/shots_and_particles.c:1095 | `Stg_ring_rows_emit_expand` | `sprite_primitive` |  | several (in a loop) | conditional | withheld: no declaration |
| ovl/st0a/shots_and_particles.c:1146 | `Stg_ring_rows_emit_fade` | `sprite_primitive` |  | several (in a loop) | conditional | withheld: no declaration |
| ovl/st0a/shots_and_particles.c:1209 | `St0a_woods_homing_object_obj_call` | `at_ground` | `&tmp` | one a call | fixed | withheld: no declaration |
| ovl/st0a/woods_boss.c:595 | `Stg_spark_write_sprite_packet` | `sprite_primitive` |  | one a call | fixed | withheld: no declaration |
| ovl/st0a/woods_boss.c:616 | `Stg_spark_write_aged_sprite_packet` | `sprite_primitive` |  | one a call | fixed | withheld: no declaration |
| ovl/st0a/woods_boss.c:640 | `Stg_spark_write_aged_sprite_packet_early` | `sprite_primitive` |  | one a call | conditional | withheld: no declaration |
| ovl/st0b/effects_and_shots.c:607 | `Stg_spark_write_sprite_packet` | `sprite_primitive` |  | one a call | fixed | withheld: no declaration |
| ovl/st0b/effects_and_shots.c:633 | `Stg_spark_write_aged_sprite_packet` | `sprite_primitive` |  | one a call | fixed | withheld: no declaration |
| ovl/st0b/effects_and_shots.c:658 | `Stg_spark_write_aged_sprite_packet_early` | `sprite_primitive` |  | one a call | conditional | withheld: no declaration |
| ovl/st0b/effects_and_shots.c:2885 | `Stg_homing_shot_draw_quads` | `sprite_primitive` |  | several (in a loop) | conditional | withheld: no declaration |
| ovl/st0b/effects_and_shots.c:3040 | `Stg_sprite_drop_step` | `at_ground` | `&((StgMove *)rec)->pos` | one a call | conditional | withheld: no declaration |
| ovl/st0b/effects_and_shots.c:3329 | `Stg_row_prims_emit` | `sprite_primitive` |  | several (in a loop) | conditional | withheld: no declaration |
| ovl/st0b/effects_and_shots.c:3361 | `Stg_ring_rows_emit_expand` | `sprite_primitive` |  | several (in a loop) | conditional | withheld: no declaration |
| ovl/st0b/effects_and_shots.c:3412 | `Stg_ring_rows_emit_fade` | `sprite_primitive` |  | several (in a loop) | conditional | withheld: no declaration |
| ovl/st0b/effects_and_shots.c:4817 | `St0b_draw_homing_trail_quads` | `sprite_primitive` |  | several (in a loop) | conditional | withheld: no declaration |
| ovl/st0b/effects_and_shots.c:5781 | `Stg_object_step_then_fill_packet` | `sprite_primitive` |  | one a call | conditional | withheld: no declaration |
| ovl/st0b/effects_and_shots.c:6158 | `Stg_draw_slot_pair_spiral` | `sprite_primitive` |  | one a call | fixed | withheld: no declaration |
| ovl/st0b/effects_and_shots.c:6172 | `Stg_draw_slot_pair_spiral` | `sprite_primitive` |  | one a call | fixed | withheld: no declaration |
| ovl/st0b/effects_and_shots.c:6261 | `Stg_draw_slot_pair_spread` | `sprite_primitive` |  | one a call | fixed | withheld: no declaration |
| ovl/st0b/effects_and_shots.c:6280 | `Stg_draw_slot_pair_spread` | `sprite_primitive` |  | one a call | fixed | withheld: no declaration |
| ovl/st0b/effects_and_shots.c:6366 | `Stg_draw_slot_single` | `sprite_primitive` |  | one a call | fixed | withheld: no declaration |
| ovl/st0c/turning_and_leashed_actors.c:1867 | `Stg_sprite_drop_step` | `at_ground` | `&rec->pos` | one a call | conditional | withheld: no declaration |
| ovl/st0d/near_actors_and_awards.c:2618 | `Stg_spark_write_sprite_packet` | `sprite_primitive` |  | one a call | fixed | withheld: no declaration |
| ovl/st0d/near_actors_and_awards.c:2640 | `Stg_spark_write_aged_sprite_packet` | `sprite_primitive` |  | one a call | fixed | withheld: no declaration |
| ovl/st0d/near_actors_and_awards.c:2664 | `Stg_spark_write_aged_sprite_packet_early` | `sprite_primitive` |  | one a call | conditional | withheld: no declaration |
| ovl/st0d/near_actors_and_awards.c:3730 | `Stg_draw_slot_pair_spiral` | `sprite_primitive` |  | one a call | fixed | withheld: no declaration |
| ovl/st0d/near_actors_and_awards.c:3744 | `Stg_draw_slot_pair_spiral` | `sprite_primitive` |  | one a call | fixed | withheld: no declaration |
| ovl/st0d/near_actors_and_awards.c:3851 | `Stg_draw_slot_pair_spread` | `sprite_primitive` |  | one a call | fixed | withheld: no declaration |
| ovl/st0d/near_actors_and_awards.c:3870 | `Stg_draw_slot_pair_spread` | `sprite_primitive` |  | one a call | fixed | withheld: no declaration |
| ovl/st0d/near_actors_and_awards.c:3956 | `Stg_draw_slot_single` | `sprite_primitive` |  | one a call | fixed | withheld: no declaration |
| ovl/st0e/ruins_actors.c:3385 | `Stg_hoverer_run` | `at_ground` | `(u8 *)rec + 0xAC` | one a call | conditional | withheld: no declaration |
| ovl/st0e/switches_and_objects.c:2356 | `Stg_object_step_then_fill_packet` | `sprite_primitive` |  | one a call | conditional | withheld: no declaration |
| ovl/st0e/switches_and_objects.c:2693 | `Stg_fx_spark_line` | `line_primitive` |  | one a call | fixed | withheld: no declaration |
| ovl/st10/walker_and_shots.c:950 | `Stg_homing_shot_draw_quads` | `sprite_primitive` |  | several (in a loop) | conditional | withheld: no declaration |
| ovl/st10/walker_and_shots.c:1078 | `Stg_sprite_drop_step` | `at_ground` | `&((StgMove *)rec)->pos` | one a call | conditional | withheld: no declaration |
| ovl/st11/npcs_and_shooters.c:1873 | `Stg_sprite_drop_step` | `at_ground` | `&obj->pos` | one a call | conditional | withheld: no declaration |
| ovl/st14/boss_and_lake_group.c:3022 | `Stg_hoverer_run` | `at_ground` | `(u8 *)r + 0xAC` | one a call | conditional | withheld: no declaration |
| ovl/st14/stage_objects.c:2576 | `Stg_fx_spark_line` | `line_primitive` |  | one a call | fixed | withheld: no declaration |
| ovl/st17/glow_sparks.c:558 | `Stg_spark_write_sprite_packet_B524` | `sprite_primitive` |  | one a call | fixed | withheld: no declaration |
| ovl/st17/glow_sparks.c:594 | `Stg_spark_write_aged_sprite_packet_B524_slot1` | `sprite_primitive` |  | one a call | fixed | withheld: no declaration |
| ovl/st17/glow_sparks.c:617 | `St17_spark_write_aged_sprite_packet_early` | `sprite_primitive` |  | one a call | conditional | withheld: no declaration |
| ovl/st17/glow_sparks.c:638 | `Stg_spark_write_aged_sprite_packet_B524_slot3` | `sprite_primitive` |  | one a call | fixed | withheld: no declaration |
| ovl/st17/part_motion_particles.c:797 | `St17_queue_textured_quad_at_point` | `sprite_primitive` |  | one a call | fixed | withheld: no declaration |
| ovl/st17/part_motion_particles.c:1196 | `St17_draw_interpolated_sparks` | `sprite_primitive` |  | several (in a loop) | conditional | withheld: no declaration |
| ovl/st17/point_actors_shots.c:2405 | `Stg_homing_shot_draw_quads` | `sprite_primitive` |  | several (in a loop) | conditional | withheld: no declaration |
| ovl/st17/point_actors_shots.c:2553 | `Stg_sprite_drop_step` | `at_ground` | `&r->pos` | one a call | conditional | withheld: no declaration |
| ovl/st17/point_actors_shots.c:2859 | `Stg_row_prims_emit` | `sprite_primitive` |  | several (in a loop) | conditional | withheld: no declaration |
| ovl/st17/point_actors_shots.c:2896 | `Stg_ring_rows_emit_expand` | `sprite_primitive` |  | several (in a loop) | conditional | withheld: no declaration |
| ovl/st17/point_actors_shots.c:2944 | `Stg_ring_rows_emit_fade` | `sprite_primitive` |  | several (in a loop) | conditional | withheld: no declaration |
| ovl/st17/point_actors_shots.c:4219 | `St17_draw_sphere_quads` | `sprite_primitive` |  | several (in a loop) | conditional | withheld: no declaration |
| ovl/st17/spark_groups.c:342 | `Stg_spark_write_sprite_packet_AF38` | `sprite_primitive` |  | one a call | fixed | withheld: no declaration |
| ovl/st17/spark_groups.c:364 | `Stg_spark_write_aged_sprite_packet_AF38` | `sprite_primitive` |  | one a call | fixed | withheld: no declaration |
| ovl/st17/spark_groups.c:386 | `Stg_spark_write_aged_sprite_packet_early` | `sprite_primitive` |  | one a call | conditional | withheld: no declaration |
| ovl/st19/proximity_actor_shots.c:1172 | `Stg_homing_shot_draw_quads` | `sprite_primitive` |  | several (in a loop) | conditional | withheld: no declaration |
| ovl/st19/proximity_actor_shots.c:1332 | `Stg_sprite_drop_step` | `at_ground` | `&rec->pos` | one a call | conditional | withheld: no declaration |
| ovl/st19/proximity_actor_shots.c:1620 | `Stg_row_prims_emit` | `sprite_primitive` |  | several (in a loop) | conditional | withheld: no declaration |
| ovl/st19/proximity_actor_shots.c:1657 | `Stg_ring_rows_emit_expand` | `sprite_primitive` |  | several (in a loop) | conditional | withheld: no declaration |
| ovl/st19/proximity_actor_shots.c:1705 | `Stg_ring_rows_emit_fade` | `sprite_primitive` |  | several (in a loop) | conditional | withheld: no declaration |
| ovl/st19/sparks_and_particles.c:589 | `St19_sparks_step_draw` | `sprite_primitive` |  | several (in a loop) | conditional | withheld: no declaration |
| ovl/st1a/boss_and_shots.c:1629 | `Stg_sprite_drop_step` | `at_ground` | `&record->pos` | one a call | conditional | withheld: no declaration |
| ovl/st1a/boss_and_shots.c:2362 | `Stg_hoverer_run` | `at_ground` | `(u8 *)record + 0xAC` | one a call | conditional | withheld: no declaration |
| ovl/st1a/effects.c:908 | `Stg_fx_spark_line` | `line_primitive` |  | one a call | fixed | withheld: no declaration |
| ovl/st1a/effects.c:1066 | `St1a_draw_packet_row` | `sprite_primitive` |  | several (in a loop) | conditional | withheld: no declaration |
| ovl/st1a/effects.c:1726 | `MainGate_draw_spark_quads` | `sprite_primitive` |  | several (in a loop) | conditional | withheld: no declaration |
| ovl/st1a/foe_combat.c:2223 | `Stg_draw_radial_bands` | `sprite_primitive` |  | several (in a loop) | conditional | withheld: no declaration |
| ovl/st1a/ground_actors.c:3346 | `MainGate_step_scripted_text_actor` | `at_ground` | `&draw_pos` | one a call | conditional | withheld: no declaration |
| ovl/st1a/quad_actors_shutters.c:765 | `MainGate_draw_timed_red_quad` | `sprite_primitive` |  | one a call | fixed | withheld: no declaration |
| ovl/st1d/enemy_shots.c:389 | `Stg_sprite_drop_step` | `at_ground` | `&rec->pos` | one a call | conditional | withheld: no declaration |
| ovl/st1e/sprite_scroll_textures.c:246 | `Ending_queue_fixed_shadow` | `at_ground` | `&((StgRec *)hdr)->f38` | one a call | fixed | withheld: no declaration |

## Shadows of a record

| Place | Function | Writer | Record or position | A pass | Order | Identity |
|---|---|---|---|---|---|---|
| main/actor_actions.c:366 | `Actor_frame_update` | `actor_unclamped` | `rec` | one a call | conditional | the record |
| ovl/shl_05/landing_shot.c:48 | `Shl05_dispatch_and_register_shot` | `actor` | `(u8 *)rec` | one a call | fixed | the record |
| ovl/st00/charging_actors.c:1110 | `Stg_kind_actor_step` | `actor` | `(u8 *)rec` | one a call | conditional | the record |
| ovl/st00/interactive_objects.c:754 | `Stg_two_child_actor_update` | `actor` | `(u8 *)rec` | one a call | conditional | the record |
| ovl/st00/interactive_objects.c:976 | `Stg_two_child_actor_step` | `actor` | `(u8 *)rec` | one a call | conditional | the record |
| ovl/st00/interactive_objects.c:2212 | `Stg_actor4e0_frame_update` | `actor` | `(u8 *)obj` | one a call | conditional | the record |
| ovl/st00/leaping_actors.c:729 | `St00_matrix_actor_frame_update` | `actor` | `(u8 *)rec` | one a call | fixed | the record |
| ovl/st00/leaping_actors.c:910 | `Stg_actor_slot_run` | `actor` | `(u8 *)obj` | one a call | conditional | the record |
| ovl/st00/scene_actors.c:1702 | `St00_step_published_scene_actor_mode` | `actor` | `(u8 *)rec` | one a call | fixed | the record |
| ovl/st00/scene_actors.c:2099 | `St00_step_tinted_scene_actor_mode` | `actor` | `(u8 *)obj` | one a call | fixed | the record |
| ovl/st00/scene_actors.c:2319 | `St00_step_tracked_scene_actor_mode` | `actor` | `(u8 *)obj` | one a call | fixed | the record |
| ovl/st00/scene_actors.c:2445 | `St00_step_fixed_pose_scene_actor_mode` | `actor` | `(u8 *)obj` | one a call | fixed | the record |
| ovl/st00/scene_actors.c:2525 | `St00_step_object_with_shadow` | `actor` | `(u8 *)obj` | one a call | fixed | the record |
| ovl/st00/scene_actors.c:2570 | `Stg_throwable_run` | `actor` | `(u8 *)rec` | one a call | fixed | the record |
| ovl/st00/scene_actors.c:3104 | `Stg_child_actor_step` | `actor` | `(u8 *)obj` | one a call | conditional | the record |
| ovl/st00/scene_cues.c:948 | `Stg_actor_frame_update` | `actor` | `(u8 *)rec` | one a call | conditional | the record |
| ovl/st03/forest_dialog_lead.c:457 | `St03_fast_walk_actor_frame_update` | `actor` | `(u8 *)rec` | one a call | conditional | the record |
| ovl/st03/forest_dialog_lead.c:734 | `St03_fixed_point_walk_actor_frame_update` | `actor` | `(u8 *)rec` | one a call | conditional | the record |
| ovl/st03/forest_dialog_partner.c:363 | `St03_trigger_north_forest_scene` | `actor` | `(u8 *)actor` | one a call | fixed | the record |
| ovl/st03/forest_dialog_partner.c:392 | `Stg_step_forest_actor_footsteps` | `actor` | `(u8 *)actor` | one a call | fixed | the record |
| ovl/st03/forest_dialog_partner.c:428 | `Stg_actor_slot_run` | `actor` | `(u8 *)rec` | one a call | conditional | the record |
| ovl/st03/forest_script_dialog.c:290 | `St03_forest_script_actor_run` | `actor` | `(u8 *)rec` | one a call | conditional | the record |
| ovl/st03/forest_script_dialog.c:542 | `St03_player_dialog_frame_update` | `actor` | `r` | one a call | conditional | the record |
| ovl/st03/forest_script_dialog.c:719 | `St03_forest_dialog_partner_frame_update` | `actor` | `r` | one a call | conditional | the record |
| ovl/st03/hoverers_tile_cubes.c:586 | `Stg_facing_actor_run` | `actor` | `(u8 *)rec` | one a call | conditional | the record |
| ovl/st03/leash_objects.c:376 | `Stg_leash_obj_run` | `actor` | `(u8 *)h` | one a call | conditional | the record |
| ovl/st03/leash_objects.c:537 | `Stg_walker_run` | `actor` | `(u8 *)h` | one a call | conditional | the record |
| ovl/st03/near_actors.c:438 | `Stg_roamer_frame` | `actor` | `(u8 *)rec` | one a call | conditional | the record |
| ovl/st03/near_actors.c:1973 | `Stg_near_actor_step` | `actor` | `(u8 *)actor` | one a call | conditional | the record |
| ovl/st03/talk_npcs.c:719 | `St03_slow_walk_actor_frame_update` | `actor` | `(u8 *)rec` | one a call | conditional | the record |
| ovl/st03/talk_npcs.c:847 | `Stg_step_forest_cued_actor` | `actor` | `(u8 *)rec` | one a call | conditional | the record |
| ovl/st03/talk_npcs.c:866 | `St03_forest_dialog_lead_frame_update` | `actor` | `r` | one a call | conditional | the record |
| ovl/st03/turn_walk_dispatch.c:344 | `Stg_state_dispatch_frame_update` | `actor` | `(u8 *)hdr` | one a call | conditional | the record |
| ovl/st03/walkers.c:891 | `St03_forest_actor_run` | `actor` | `(u8 *)obj` | one a call | conditional | the record |
| ovl/st03/walkers.c:1381 | `Stg_route_actor_run` | `actor` | `(u8 *)fx` | one a call | conditional | the record |
| ovl/st04/area_spawns_and_near_actors.c:1242 | `Stg_near_actor_step` | `actor` | `(u8 *)actor` | one a call | conditional | the record |
| ovl/st04/area_spawns_and_near_actors.c:2650 | `St04_step_scene_mark_walker` | `actor` | `(u8 *)obj` | one a call | conditional | the record |
| ovl/st04/area_spawns_and_near_actors.c:2705 | `Stg_kind_dispatch_frame_update_a` | `actor` | `(u8 *)h` | one a call | conditional | the record |
| ovl/st04/area_spawns_and_near_actors.c:2963 | `Stg_watcher_frame_update` | `actor` | `(u8 *)obj` | one a call | conditional | the record |
| ovl/st04/area_spawns_and_near_actors.c:3099 | `Stg_kind_dispatch_frame_update_b` | `actor` | `(u8 *)h` | one a call | conditional | the record |
| ovl/st04/area_spawns_and_near_actors.c:3292 | `Stg_kind_dispatch_frame_update_c` | `actor` | `(u8 *)h` | one a call | conditional | the record |
| ovl/st04/gate_tour_actors.c:472 | `St04_step_kind_13` | `actor` | `(u8 *)rec` | one a call | fixed | the record |
| ovl/st04/gate_tour_actors.c:1067 | `Stg_kind_dispatch_frame_update_d` | `actor` | `(u8 *)h` | one a call | conditional | the record |
| ovl/st04/gate_tour_actors.c:1472 | `St04_thrown_object_update` | `actor` | `(u8 *)record` | one a call | fixed | the record |
| ovl/st05/companion_attackers.c:1124 | `St05_step_paired_actor_frame` | `actor` | `(u8 *)obj` | one a call | conditional | the record |
| ovl/st05/hoppers_and_offset_actors.c:789 | `St05_offset_actor_frame_update` | `actor` | `(u8 *)obj` | one a call | conditional | the record |
| ovl/st05/hoppers_and_offset_actors.c:1043 | `St05_hopper_b_shadow_step` | `actor` | `(u8 *)obj` | one a call | conditional | the record |
| ovl/st05/leashed_route_actors.c:1677 | `Stg_leash_obj_run` | `actor` | `(u8 *)h` | one a call | conditional | the record |
| ovl/st05/leashed_route_actors.c:1947 | `St05_update_support_choice_actor` | `actor` | `(u8 *)rec` | one a call | conditional | the record |
| ovl/st05/leashed_route_actors.c:2031 | `Stg_kind_dispatch_frame_update` | `actor` | `(u8 *)h` | one a call | conditional | the record |
| ovl/st05/near_actors.c:798 | `Stg_near_actor_step` | `actor` | `(u8 *)actor` | one a call | conditional | the record |
| ovl/st05/near_actors.c:2195 | `St05_update_mode_object` | `actor` | `(u8 *)obj` | one a call | conditional | the record |
| ovl/st05/paprika_and_talkers.c:668 | `St05_offset_actor_frame_update_b` | `actor` | `(u8 *)obj` | one a call | conditional | the record |
| ovl/st05/paprika_and_talkers.c:806 | `St05_step_downtown_contact_actor` | `actor` | `(u8 *)header` | one a call | conditional | the record |
| ovl/st05/roamers_and_spawns.c:1229 | `Stg_roamer_frame` | `actor` | `(u8 *)obj` | one a call | conditional | the record |
| ovl/st05/roamers_and_spawns.c:2760 | `St05_actor_shadow_step` | `actor` | `(u8 *)actor` | one a call | conditional | the record |
| ovl/st05/stage_objects.c:786 | `Stg_actor_step_shadow_and_hit` | `actor` | `(u8 *)h` | one a call | conditional | the record |
| ovl/st05/stage_objects.c:2635 | `St05_update_kind9_scene_actor` | `actor` | `(u8 *)obj` | one a call | conditional | the record |
| ovl/st05/stage_objects.c:3595 | `St05_step_scene_actor_intro` | `actor` | `(u8 *)obj` | one a call | fixed | the record |
| ovl/st05/stage_objects.c:3621 | `St05_tab_obj_run_tables_0_and_1` | `actor` | `(u8 *)obj` | one a call | fixed | the record |
| ovl/st05/stage_objects.c:3649 | `St05_step_scene_actor_timed_tables` | `actor` | `(u8 *)obj` | one a call | fixed | the record |
| ovl/st05/stage_objects.c:3673 | `St05_step_scene_actor_turn_after_animation` | `actor` | `(u8 *)obj` | one a call | fixed | the record |
| ovl/st05/stage_objects.c:3708 | `St05_step_actor_animated_advance` | `actor` | `(u8 *)actor` | one a call | fixed | the record |
| ovl/st05/stage_objects.c:3745 | `St05_step_actor_move_with_sparkles` | `actor` | `(u8 *)obj` | one a call | conditional | the record |
| ovl/st05/stage_objects.c:4731 | `Stg_throwable_run` | `actor` | `(u8 *)obj` | one a call | fixed | the record |
| ovl/st05/stage_objects.c:5208 | `Stg_eighth_scale_actor_frame_update` | `actor` | `(u8 *)obj` | one a call | conditional | the record |
| ovl/st05/stage_objects.c:5493 | `Stg_route_actor_run` | `actor` | `(u8 *)h` | one a call | conditional | the record |
| ovl/st05/stage_objects.c:6011 | `Stg_facing_actor_run` | `actor` | `(u8 *)obj` | one a call | conditional | the record |
| ovl/st05/stage_objects.c:6610 | `St05_step_actor_follow_player_pose` | `actor` | `record_bytes` | one a call | fixed | the record |
| ovl/st05/talk_npcs.c:893 | `Stg_update_actor_and_companion` | `actor` | `(u8 *)actor` | one a call | conditional | the record |
| ovl/st05/vertical_scene_actors.c:482 | `St05_update_objcall_counter_object` | `actor` | `(u8 *)obj` | one a call | fixed | the record |
| ovl/st05/vertical_scene_actors.c:648 | `St05_update_objcall_mode_object` | `actor` | `(u8 *)obj` | one a call | fixed | the record |
| ovl/st05/vertical_scene_actors.c:748 | `Stg_actor_slot_run` | `actor` | `(u8 *)obj` | one a call | conditional | the record |
| ovl/st06/contribution_dialogue.c:380 | `St06_step_talk_npc_14` | `actor` | `(u8 *)rec` | one a call | conditional | the record |
| ovl/st06/contribution_talkers.c:285 | `Stg_talker_frame_update_1AFC` | `actor` | `(u8 *)((StgRec *)h)` | one a call | conditional | the record |
| ovl/st06/contribution_talkers.c:497 | `St06_step_mode_actor_with_shadow` | `actor` | `(u8 *)((StgRec *)h)` | one a call | conditional | the record |
| ovl/st06/flyers_and_routes.c:2963 | `Stg_throwable_run` | `actor` | `(u8 *)stg` | one a call | fixed | the record |
| ovl/st06/flyers_and_routes.c:3650 | `Stg_wait_city_hall_bobbing_path` | `actor` | `(u8 *)actor` | one a call | fixed | the record |
| ovl/st06/flyers_and_routes.c:3970 | `Stg_route_actor_run` | `actor` | `(u8 *)r` | one a call | conditional | the record |
| ovl/st06/grounded_scene_actor.c:142 | `Stg_state_dispatch_frame_update_b` | `actor` | `(u8 *)((StgRec *)obj)` | one a call | conditional | the record |
| ovl/st06/leashed_scene_actors.c:134 | `St06_init_scene_actor_wait_selector_1` | `actor` | `(u8 *)r` | one a call | fixed | the record |
| ovl/st06/leashed_scene_actors.c:169 | `St06_step_timed_animation_row` | `actor` | `(u8 *)r` | one a call | fixed | the record |
| ovl/st06/leashed_scene_actors.c:189 | `St06_play_scene_actor_last_anim` | `actor` | `(u8 *)r` | one a call | fixed | the record |
| ovl/st06/leashed_scene_actors.c:442 | `St06_step_bouncing_actor` | `actor` | `(u8 *)actor` | one a call | conditional | the record |
| ovl/st06/leashed_scene_actors.c:710 | `Stg_actor_step_shadow_and_hit` | `actor` | `(u8 *)((StgRec *)h)` | one a call | conditional | the record |
| ovl/st06/leashed_scene_actors.c:791 | `Stg_leash_obj_run` | `actor` | `(u8 *)((StgRec *)obj)` | one a call | conditional | the record |
| ovl/st06/leashed_scene_actors.c:1331 | `St06_update_scene_flight_actor` | `actor` | `(u8 *)stg_rec` | one a call | conditional | the record |
| ovl/st06/near_actors.c:391 | `Stg_actor_shadow_step` | `actor` | `(u8 *)actor` | one a call | conditional | the record |
| ovl/st06/near_actors.c:949 | `Stg_near_actor_step` | `actor` | `(u8 *)actor` | one a call | conditional | the record |
| ovl/st06/near_actors.c:2187 | `Stg_talker_frame_update_1AD8` | `actor` | `(u8 *)((StgRec *)h)` | one a call | conditional | the record |
| ovl/st06/near_actors.c:2439 | `Stg_actor_slot_run` | `actor` | `(u8 *)r` | one a call | conditional | the record |
| ovl/st06/path_movers_and_talkers.c:457 | `St06_step_state_object_and_draw` | `actor` | `(u8 *)obj` | one a call | conditional | the record |
| ovl/st06/path_movers_and_talkers.c:599 | `Stg_kind_dispatch_frame_update_b` | `actor` | `(u8 *)((StgRec *)h)` | one a call | conditional | the record |
| ovl/st06/path_movers_and_talkers.c:813 | `Stg_talker_frame_update_1B48` | `actor` | `(u8 *)((StgRec *)h)` | one a call | conditional | the record |
| ovl/st06/path_movers_and_talkers.c:1037 | `St06_step_talk_npc_13` | `actor` | `(u8 *)stg` | one a call | conditional | the record |
| ovl/st06/roaming_npcs.c:438 | `Stg_kind_dispatch_frame_update_a` | `actor` | `(u8 *)((StgRec *)h)` | one a call | conditional | the record |
| ovl/st06/route_and_puff_fx.c:297 | `Stg_facing_actor_run` | `actor` | `(u8 *)r` | one a call | conditional | the record |
| ovl/st06/talk_npc_13.c:129 | `Stg_talker_frame_update_1B78` | `actor` | `(u8 *)((StgRec *)h)` | one a call | conditional | the record |
| ovl/st06/talk_npc_13.c:341 | `Stg_state_dispatch_frame_update_a` | `actor` | `(u8 *)obj` | one a call | conditional | the record |
| ovl/st07/attract_demo.c:1451 | `Stg_step_scaled_actor_radius` | `actor` | `(u8 *)a` | one a call | fixed | the record |
| ovl/st07/attract_demo.c:1476 | `Stg_step_scene_actor_path` | `actor` | `(u8 *)a` | one a call | fixed | the record |
| ovl/st07/attract_demo.c:1491 | `Stg_step_actor_motion_80` | `actor` | `(u8 *)a` | one a call | fixed | the record |
| ovl/st07/attract_demo.c:1513 | `Stg_step_large_actor_path` | `actor` | `(u8 *)a` | one a call | fixed | the record |
| ovl/st07/attract_demo.c:1530 | `Stg_step_delayed_actor_motion` | `actor` | `(u8 *)a` | one a call | fixed | the record |
| ovl/st07/attract_demo.c:1557 | `Stg_step_scene_actor_animation` | `actor` | `(u8 *)a` | one a call | fixed | the record |
| ovl/st07/attract_demo.c:1571 | `Stg_step_actor_motion_40` | `actor` | `(u8 *)a` | one a call | fixed | the record |
| ovl/st07/attract_demo.c:1819 | `St07_step_actor_anim_13` | `actor` | `(u8 *)a` | one a call | fixed | the record |
| ovl/st07/attract_demo.c:1851 | `St07_step_actor_anim_0` | `actor` | `(u8 *)a` | one a call | fixed | the record |
| ovl/st08/awards_and_trials.c:569 | `Stg_facing_actor_run` | `actor` | `(u8 *)obj` | one a call | conditional | the record |
| ovl/st08/awards_and_trials.c:799 | `Stg_react_with_periodic_effect` | `actor` | `(u8 *)rec` | one a call | fixed | the record |
| ovl/st08/awards_and_trials.c:840 | `St08_step_struck_object_flight` | `actor` | `(u8 *)r` | one a call | fixed | the record |
| ovl/st08/awards_and_trials.c:863 | `Stg_step_launched_scene_object` | `actor` | `(u8 *)obj` | one a call | fixed | the record |
| ovl/st08/awards_and_trials.c:1040 | `Stg_step_trial_thrown_object` | `actor` | `(u8 *)thrown` | one a call | fixed | the record |
| ovl/st08/near_actors.c:495 | `Stg_near_actor_step` | `actor` | `(u8 *)actor` | one a call | conditional | the record |
| ovl/st08/near_actors.c:1949 | `Stg_step_looping_scene_actor` | `actor` | `(u8 *)actor` | one a call | fixed | the record |
| ovl/st08/near_actors.c:2070 | `Stg_react_or_slide_actor` | `actor` | `(u8 *)rec` | one a call | fixed | the record |
| ovl/st08/near_actors.c:2116 | `Stg_update_bouncing_actor` | `actor` | `(u8 *)rec` | one a call | fixed | the record |
| ovl/st08/near_actors.c:2144 | `Stg_step_spinning_scene_departure` | `actor` | `(u8 *)obj` | one a call | fixed | the record |
| ovl/st08/near_actors.c:2305 | `Stg_step_inward_slide` | `actor` | `(u8 *)obj` | one a call | fixed | the record |
| ovl/st08/near_actors.c:2348 | `Stg_actor_slot_run` | `actor` | `(u8 *)rec` | one a call | conditional | the record |
| ovl/st08/near_actors.c:2813 | `Stg_state_dispatch_frame_update_a` | `actor` | `(u8 *)(StgRec *)h` | one a call | conditional | the record |
| ovl/st08/near_actors.c:2901 | `Stg_state_dispatch_frame_update_b` | `actor` | `(u8 *)obj` | one a call | conditional | the record |
| ovl/st08/walkers_and_painter.c:412 | `Stg_leash_obj_run` | `actor` | `(u8 *)obj` | one a call | conditional | the record |
| ovl/st08/walkers_and_painter.c:778 | `Stg_actor_run_state_queue_shadow` | `actor` | `(u8 *)rec` | one a call | conditional | the record |
| ovl/st08/walkers_and_painter.c:808 | `Stg_walker_run` | `actor` | `(u8 *)obj` | one a call | conditional | the record |
| ovl/st08/walkers_and_painter.c:1998 | `Stg_route_actor_run` | `actor` | `(u8 *)fx` | one a call | conditional | the record |
| ovl/st09/ground_attacker.c:881 | `St09_step_ground_offset_actor` | `actor` | `(u8 *)obj` | one a call | conditional | the record |
| ovl/st09/ground_objects.c:838 | `Stg_actor_variant_step` | `actor` | `(u8 *)actor` | one a call | conditional | the record |
| ovl/st09/ground_objects.c:1914 | `Stg_actor_update` | `actor` | `(u8 *)obj` | one a call | conditional | the record |
| ovl/st09/ground_objects.c:2461 | `Stg_ground_obj_run` | `actor` | `(u8 *)rec` | one a call | fixed | the record |
| ovl/st09/ground_objects.c:3243 | `Stg_two_child_actor_update` | `actor` | `(u8 *)rec` | one a call | conditional | the record |
| ovl/st09/ground_objects.c:3470 | `Stg_two_child_actor_step` | `actor` | `(u8 *)r` | one a call | conditional | the record |
| ovl/st09/kind_actors.c:772 | `Stg_actor_with_children_frame` | `actor` | `(u8 *)rec` | one a call | conditional | the record |
| ovl/st09/kind_actors.c:1248 | `St09_three_mode_actor_run` | `actor` | `(u8 *)r` | one a call | conditional | the record |
| ovl/st09/kind_actors.c:1473 | `Stg_kind_actor_step` | `actor` | `(u8 *)rec` | one a call | conditional | the record |
| ovl/st09/kind_actors.c:2157 | `Stg_actor_slot_run` | `actor` | `(u8 *)rec` | one a call | conditional | the record |
| ovl/st09/leapers.c:453 | `St09_update_pacing_object` | `actor` | `(u8 *)rec` | one a call | conditional | the record |
| ovl/st09/leapers.c:596 | `Stg_leaper_frame_update` | `actor` | `(u8 *)obj` | one a call | conditional | the record |
| ovl/st09/slam_and_throwables.c:848 | `Stg_throwable_run` | `actor` | `(u8 *)rec` | one a call | fixed | the record |
| ovl/st09/slam_and_throwables.c:1675 | `Stg_child_actor_step` | `actor` | `(u8 *)obj` | one a call | conditional | the record |
| ovl/st09/stage_entry_and_linked_chaser.c:476 | `Stg_obj_links_update` | `actor` | `(u8 *)obj` | one a call | conditional | the record |
| ovl/st09/stage_entry_and_linked_chaser.c:1772 | `Stg_actor_frame_update` | `actor` | `(u8 *)rec` | one a call | conditional | the record |
| ovl/st0a/near_actors.c:432 | `St0a_step_woods_partner_mode` | `actor` | `(u8 *)r` | one a call | conditional | the record |
| ovl/st0a/near_actors.c:833 | `St0a_servbot_run` | `actor` | `(u8 *)record_bytes` | one a call | conditional | the record |
| ovl/st0a/near_actors.c:1181 | `Stg_near_actor_step` | `actor` | `(u8 *)actor` | one a call | conditional | the record |
| ovl/st0a/near_actors.c:2568 | `Stg_actor_slot_run` | `actor` | `(u8 *)rec` | one a call | conditional | the record |
| ovl/st0a/shots_and_particles.c:540 | `Stg_step_scene_actor_reply` | `actor` | `(u8 *)actor` | one a call | conditional | the record |
| ovl/st0a/shots_and_particles.c:1474 | `Stg_throwable_run` | `actor` | `(u8 *)r` | one a call | fixed | the record |
| ovl/st0a/woods_boss.c:871 | `Stg_turning_actor_update` | `actor` | `(u8 *)rec` | one a call | conditional | the record |
| ovl/st0a/woods_boss.c:1426 | `Stg_shooter_run` | `actor` | `(u8 *)r` | one a call | conditional | the record |
| ovl/st0a/woods_boss.c:1827 | `Stg_leash_obj_run` | `actor` | `(u8 *)h` | one a call | conditional | the record |
| ovl/st0a/woods_boss.c:2328 | `Stg_woods_boss_step` | `actor` | `(u8 *)record` | one a call | conditional | the record |
| ovl/st0a/woods_scenes_and_hopper.c:1194 | `Stg_actor_shadow_step` | `actor` | `(u8 *)actor` | one a call | conditional | the record |
| ovl/st0a/woods_scenes_and_hopper.c:1646 | `St0a_set_woods_actor_anim_19_wait_scene_5` | `actor` | `(u8 *)r` | one a call | fixed | the record |
| ovl/st0a/woods_scenes_and_hopper.c:1670 | `St0a_set_woods_actor_anim_9_move_on_scene_5` | `actor` | `(u8 *)r` | one a call | fixed | the record |
| ovl/st0a/woods_scenes_and_hopper.c:1684 | `St0a_step_woods_scene_actor_mode` | `actor` | `(u8 *)actor` | one a call | conditional | the record |
| ovl/st0b/effects_and_shots.c:3492 | `Stg_throwable_run` | `actor` | `(u8 *)rec` | one a call | fixed | the record |
| ovl/st0b/scene_and_near_actors.c:3454 | `Stg_near_actor_step` | `actor` | `(u8 *)actor` | one a call | conditional | the record |
| ovl/st0c/route_and_facing_actors.c:284 | `Stg_facing_actor_run` | `actor` | `(u8 *)fx` | one a call | conditional | the record |
| ovl/st0c/subgate_scene_and_near_actors.c:1042 | `Stg_actor_shadow_step` | `actor` | `(u8 *)actor` | one a call | conditional | the record |
| ovl/st0c/subgate_scene_and_near_actors.c:1554 | `Stg_near_actor_step` | `actor` | `(u8 *)actor` | one a call | conditional | the record |
| ovl/st0c/subgate_scene_and_near_actors.c:2796 | `Stg_actor_slot_run` | `actor` | `(u8 *)rec` | one a call | conditional | the record |
| ovl/st0c/turning_and_leashed_actors.c:644 | `Stg_turning_actor_update` | `actor` | `(u8 *)rec` | one a call | conditional | the record |
| ovl/st0c/turning_and_leashed_actors.c:1202 | `Stg_shooter_run` | `actor` | `(u8 *)rec` | one a call | conditional | the record |
| ovl/st0c/turning_and_leashed_actors.c:1600 | `Stg_leash_obj_run` | `actor` | `(u8 *)hdr` | one a call | conditional | the record |
| ovl/st0c/turning_and_leashed_actors.c:2009 | `Stg_route_actor_run` | `actor` | `(u8 *)fx` | one a call | conditional | the record |
| ovl/st0d/near_actors_and_awards.c:541 | `Stg_near_actor_step` | `actor` | `(u8 *)actor` | one a call | conditional | the record |
| ovl/st0d/near_actors_and_awards.c:1876 | `St0d_run_camera_scene_actor` | `actor` | `(u8 *)rec` | one a call | conditional | the record |
| ovl/st0e/ruins_actors.c:1015 | `Stg_actor_variant_step` | `actor` | `(u8 *)rec` | one a call | conditional | the record |
| ovl/st0e/ruins_actors.c:2087 | `St0e_step_spawned_child_actor` | `actor` | `(u8 *)obj` | one a call | conditional | the record |
| ovl/st0e/ruins_actors.c:2398 | `Stg_eighth_scale_actor_frame_update` | `actor` | `(u8 *)h` | one a call | conditional | the record |
| ovl/st0e/ruins_actors.c:2690 | `Stg_leaper_frame_update` | `actor` | `(u8 *)obj` | one a call | conditional | the record |
| ovl/st0e/ruins_actors.c:3896 | `Stg_step_cardon_burst_actor` | `actor` | `(u8 *)rec` | one a call | conditional | the record |
| ovl/st0e/stage_entry_and_cutscene.c:675 | `Stg_actor_slot_run` | `actor` | `(u8 *)rec` | one a call | conditional | the record |
| ovl/st0f/area_spawns_and_near_actors.c:723 | `Stg_near_actor_step` | `actor` | `(u8 *)actor` | one a call | conditional | the record |
| ovl/st0f/area_spawns_and_near_actors.c:2040 | `Stg_state_dispatch_frame_update` | `actor` | `(u8 *)(StgRec *)h` | one a call | conditional | the record |
| ovl/st0f/area_spawns_and_near_actors.c:2199 | `Stg_kind_dispatch_frame_update` | `actor` | `(u8 *)(StgRec *)h` | one a call | conditional | the record |
| ovl/st10/area_spawns_and_near_actors.c:731 | `Stg_actor_shadow_step` | `actor` | `(u8 *)actor` | one a call | conditional | the record |
| ovl/st10/area_spawns_and_near_actors.c:1294 | `Stg_near_actor_step` | `actor` | `(u8 *)actor` | one a call | conditional | the record |
| ovl/st10/area_spawns_and_near_actors.c:2710 | `Stg_watcher_frame_update` | `actor` | `(u8 *)obj` | one a call | conditional | the record |
| ovl/st10/area_spawns_and_near_actors.c:2846 | `Stg_actor_slot_run` | `actor` | `(u8 *)obj` | one a call | conditional | the record |
| ovl/st10/npcs_and_shooters.c:817 | `Stg_turning_actor_update` | `actor` | `(u8 *)obj` | one a call | conditional | the record |
| ovl/st10/npcs_and_shooters.c:1374 | `Stg_shooter_run` | `actor` | `(u8 *)obj` | one a call | conditional | the record |
| ovl/st10/npcs_and_shooters.c:1778 | `Stg_leash_obj_run` | `actor` | `(u8 *)obj` | one a call | conditional | the record |
| ovl/st10/npcs_and_shooters.c:1938 | `Stg_walker_run` | `actor` | `(u8 *)obj` | one a call | conditional | the record |
| ovl/st11/area_spawns_and_near_actors.c:321 | `Stg_actor_shadow_step` | `actor` | `(u8 *)actor` | one a call | conditional | the record |
| ovl/st11/area_spawns_and_near_actors.c:899 | `Stg_near_actor_step` | `actor` | `(u8 *)actor` | one a call | conditional | the record |
| ovl/st11/area_spawns_and_near_actors.c:2279 | `Stg_actor_slot_run` | `actor` | `(u8 *)obj` | one a call | conditional | the record |
| ovl/st11/npcs_and_shooters.c:798 | `Stg_turning_actor_update` | `actor` | `(u8 *)obj` | one a call | conditional | the record |
| ovl/st11/npcs_and_shooters.c:1354 | `Stg_shooter_run` | `actor` | `(u8 *)obj` | one a call | conditional | the record |
| ovl/st12/near_actor_modes.c:300 | `Stg_near_actor_step` | `actor` | `(u8 *)actor` | one a call | conditional | the record |
| ovl/st12/near_actor_modes.c:1631 | `Stg_actor_slot_run` | `actor` | `(u8 *)rec` | one a call | conditional | the record |
| ovl/st12/npcs_and_leash_obj.c:553 | `Stg_leash_obj_run` | `actor` | `(u8 *)obj` | one a call | conditional | the record |
| ovl/st12/npcs_and_leash_obj.c:726 | `Stg_walker_run` | `actor` | `(u8 *)obj` | one a call | conditional | the record |
| ovl/st12/route_facing_actor.c:405 | `Stg_facing_actor_run` | `actor` | `(u8 *)obj` | one a call | conditional | the record |
| ovl/st12/walker_route_actor.c:684 | `Stg_route_actor_run` | `actor` | `(u8 *)h` | one a call | conditional | the record |
| ovl/st13/objects_and_actors.c:2420 | `Stg_near_actor_step` | `actor` | `(u8 *)actor` | one a call | conditional | the record |
| ovl/st13/objects_and_actors.c:3725 | `Stg_actor_slot_run` | `actor` | `(u8 *)rec` | one a call | conditional | the record |
| ovl/st13/objects_and_actors.c:4602 | `Stg_actor_variant_step` | `actor` | `(u8 *)actor` | one a call | conditional | the record |
| ovl/st13/objects_and_actors.c:5755 | `Stg_ground_obj_run` | `actor` | `(u8 *)record` | one a call | fixed | the record |
| ovl/st13/objects_and_actors.c:6522 | `Stg_walker_run` | `actor` | `(u8 *)obj` | one a call | conditional | the record |
| ovl/st13/stage_entry_and_ruins_foes.c:486 | `Stg_actor_chaser_frame_update` | `actor` | `(u8 *)rec` | one a call | conditional | the record |
| ovl/st13/stage_entry_and_ruins_foes.c:1169 | `Stg_throwable_run` | `actor` | `(u8 *)h` | one a call | fixed | the record |
| ovl/st13/stage_entry_and_ruins_foes.c:2003 | `Stg_leaper_frame_update` | `actor` | `(u8 *)rec` | one a call | conditional | the record |
| ovl/st13/walker.c:745 | `Stg_actor4e0_frame_update` | `actor` | `(u8 *)obj` | one a call | conditional | the record |
| ovl/st14/actor_attacks.c:849 | `Stg_actor_slot_run` | `actor` | `(u8 *)h` | one a call | conditional | the record |
| ovl/st14/boss_and_lake_group.c:1462 | `St14_boss_step_combat` | `actor` | `(u8 *)boss` | one a call | conditional | the record |
| ovl/st14/boss_and_lake_group.c:1997 | `Stg_throwable_run` | `actor` | `(u8 *)r` | one a call | fixed | the record |
| ovl/st14/boss_and_lake_group.c:3039 | `St14_actor_23_run` | `actor` | `(u8 *)rec` | one a call | conditional | the record |
| ovl/st14/interactive_and_patrol_actors.c:869 | `Stg_actor_variant_step` | `actor` | `record_bytes` | one a call | conditional | the record |
| ovl/st14/interactive_and_patrol_actors.c:1997 | `Stg_actor_update` | `actor` | `(u8 *)rec` | one a call | conditional | the record |
| ovl/st14/stage_objects.c:2613 | `Stg_actor_frame_update` | `actor` | `(u8 *)rec` | one a call | conditional | the record |
| ovl/st19/awards_and_effects.c:544 | `Stg_facing_actor_run` | `actor` | `(u8 *)fx_rec` | one a call | conditional | the record |
| ovl/st19/near_actors_and_gun_foes.c:499 | `Stg_near_actor_step` | `actor` | `(u8 *)actor` | one a call | conditional | the record |
| ovl/st19/near_actors_and_gun_foes.c:2981 | `St19_update_eight_point_actor` | `actor` | `(u8 *)actor` | one a call | conditional | the record |
| ovl/st19/proximity_actor_shots.c:471 | `St19_update_proximity_actor` | `actor` | `(u8 *)actor` | one a call | conditional | the record |
| ovl/st19/proximity_actor_shots.c:1826 | `Stg_route_actor_run` | `actor` | `(u8 *)h` | one a call | conditional | the record |
| ovl/st1a/actor_chaser.c:299 | `MainGate_step_actor_variant_0_scene_cues` | `actor` | `(u8 *)record` | one a call | conditional | the record |
| ovl/st1a/actor_chaser.c:518 | `MainGate_step_actor_variant_1_scene_cues` | `actor` | `(u8 *)record` | one a call | conditional | the record |
| ovl/st1a/actor_chaser.c:856 | `MainGate_step_kind_09_actor` | `actor` | `(u8 *)rec` | one a call | conditional | the record |
| ovl/st1a/actor_chaser.c:1257 | `MainGate_step_kind_0B_actor` | `actor` | `(u8 *)rec` | one a call | conditional | the record |
| ovl/st1a/actor_chaser.c:1792 | `Stg_actor_chaser_frame_update` | `actor` | `(u8 *)rec` | one a call | conditional | the record |
| ovl/st1a/finale_scene.c:1169 | `Stg_actor_frame_update` | `actor` | `(u8 *)obj` | one a call | conditional | the record |
| ovl/st1a/foe_combat.c:217 | `MainGate_step_kind_13_scene_indexed_mode` | `actor` | `(u8 *)record` | one a call | conditional | the record |
| ovl/st1a/foe_combat.c:315 | `MainGate_step_kind_13_sub_1_actor` | `actor` | `(u8 *)obj` | one a call | conditional | the record |
| ovl/st1a/foe_combat.c:1034 | `Stg_foe_step_combat_actor` | `actor` | `(u8 *)foe` | one a call | conditional | the record |
| ovl/st1a/foe_combat.c:2414 | `MainGate_step_kind_16_actor` | `actor` | `(u8 *)record` | one a call | fixed | the record |
| ovl/st1a/ground_actors.c:201 | `Stg_actor_slot_run` | `actor` | `(u8 *)obj` | one a call | conditional | the record |
| ovl/st1a/ground_actors.c:775 | `Stg_actor_update` | `actor` | `(u8 *)rec` | one a call | conditional | the record |
| ovl/st1a/ground_actors.c:1321 | `Stg_ground_obj_run` | `actor` | `(u8 *)obj` | one a call | fixed | the record |
| ovl/st1a/ground_actors.c:2075 | `St1a_step_table_object` | `actor` | `(u8 *)obj` | one a call | conditional | the record |
| ovl/st1a/ground_actors.c:2085 | `St1a_step_table_object` | `actor` | `(u8 *)obj` | one a call | conditional | the record |
| ovl/st1a/ground_actors.c:2267 | `Stg_gunner_update` | `actor` | `(u8 *)rec` | one a call | conditional | the record |
| ovl/st1a/ground_actors.c:2790 | `MainGate_step_two_cursor_scene_actor` | `actor` | `(u8 *)actor` | one a call | conditional | the record |
| ovl/st1a/ground_actors.c:3342 | `MainGate_step_scripted_text_actor` | `actor` | `(u8 *)obj` | one a call | conditional | the record |
| ovl/st1a/near_actor_modes.c:861 | `Stg_near_actor_step` | `actor` | `(u8 *)actor` | one a call | conditional | the record |
| ovl/st1a/near_actor_modes.c:2151 | `MainGate_step_scene_14_actor` | `actor` | `(u8 *)header` | one a call | conditional | the record |
| ovl/st1a/near_actor_modes.c:2215 | `MainGate_step_scene_actor_kind_table` | `actor` | `(u8 *)actor` | one a call | conditional | the record |
| ovl/st1b/facing_dialogue.c:199 | `St1b_step_animated_actor_model` | `actor` | `(u8 *)((StgRec *)h)` | one a call | fixed | the record |
| ovl/st1b/facing_dialogue.c:209 | `Stg_state_dispatch_frame_update` | `actor` | `(u8 *)((StgRec *)h)` | one a call | conditional | the record |
| ovl/st1b/leash_obj.c:126 | `Stg_leash_obj_run` | `actor` | `(u8 *)h` | one a call | conditional | the record |
| ovl/st1b/leash_obj.c:285 | `Stg_walker_run` | `actor` | `(u8 *)obj` | one a call | conditional | the record |
| ovl/st1b/near_actor_modes.c:219 | `Stg_near_actor_step` | `actor` | `(u8 *)actor` | one a call | conditional | the record |
| ovl/st1b/near_actor_modes.c:1669 | `Stg_actor_slot_run` | `actor` | `(u8 *)((StgRec *)h)` | one a call | conditional | the record |
| ovl/st1b/npcs_and_scene_anims.c:596 | `St1b_step_scene_cue_actor` | `actor` | `(u8 *)((StgRec *)h)` | one a call | fixed | the record |
| ovl/st1b/npcs_and_scene_anims.c:607 | `Flutter_update_facing_dialogue_actor` | `actor` | `(u8 *)((StgRec *)header)` | one a call | conditional | the record |
| ovl/st1b/route_actor.c:95 | `Stg_track_actor_frame_update` | `actor` | `(u8 *)((StgRec *)h)` | one a call | conditional | the record |
| ovl/st1b/route_actor.c:124 | `Stg_route_actor_run` | `actor` | `(u8 *)fx` | one a call | conditional | the record |
| ovl/st1b/route_tiles_refill.c:257 | `Stg_facing_actor_run` | `actor` | `(u8 *)fx` | one a call | conditional | the record |
| ovl/st1b/walker_talk_actor.c:670 | `St1b_step_vertex_cue_actor` | `actor` | `(u8 *)((StgRec *)h)` | one a call | fixed | the record |
| ovl/st1b/walker_talk_actor.c:734 | `Flutter_step_talk_actor` | `actor` | `(u8 *)obj` | one a call | conditional | the record |
| ovl/st1c/museum.c:306 | `Stg_near_actor_step` | `actor` | `(u8 *)actor` | one a call | conditional | the record |
| ovl/st1c/museum.c:1852 | `Stg_actor_run_state_queue_shadow` | `actor` | `(u8 *)r` | one a call | conditional | the record |
| ovl/st1d/gunner_and_patrol.c:829 | `Stg_gunner_update` | `actor` | `(u8 *)rec` | one a call | conditional | the record |
| ovl/st1d/gunner_and_patrol.c:1771 | `Stg_actor_variant_step_alt` | `actor` | `(u8 *)rec` | one a call | conditional | the record |
| ovl/st1d/linked_obj.c:1165 | `Stg_actor_frame_update` | `actor` | `(u8 *)obj` | one a call | conditional | the record |
| ovl/st1d/patrol_actors.c:789 | `Stg_actor_with_children_frame` | `actor` | `(u8 *)rec` | one a call | conditional | the record |
| ovl/st1d/patrol_actors.c:1461 | `Stg_actor_variant_step` | `actor` | `(u8 *)rec` | one a call | conditional | the record |
| ovl/st1d/stage_entry_and_path_actor.c:1466 | `Stg_obj_links_update` | `actor` | `(u8 *)obj` | one a call | conditional | the record |
| ovl/st1d/street_messages.c:165 | `Stg_actor_slot_run` | `actor` | `(u8 *)obj` | one a call | conditional | the record |
| ovl/st1e/ending_scene.c:852 | `Ending_step_kind_09_effect` | `actor` | `(u8 *)effect` | one a call | conditional | the record |
| ovl/st1e/ending_scene.c:870 | `Ending_step_kind_13_effect` | `actor` | `(u8 *)effect` | one a call | conditional | the record |
| ovl/st1e/ending_scene.c:888 | `Ending_step_kind_17_effect` | `actor` | `(u8 *)effect` | one a call | conditional | the record |
| ovl/st1e/ending_scene.c:906 | `Ending_step_kind_26_effect` | `actor` | `(u8 *)effect` | one a call | conditional | the record |
| ovl/st1e/ending_scene.c:937 | `Ending_step_kind_2D_effect` | `actor` | `(u8 *)effect` | one a call | conditional | the record |
| ovl/st1e/ending_scene.c:955 | `Ending_step_kind_34_effect` | `actor` | `(u8 *)effect` | one a call | conditional | the record |
| ovl/st1e/ending_scene.c:973 | `Ending_step_kind_38_effect` | `actor` | `(u8 *)effect` | one a call | conditional | the record |
| ovl/st1e/ending_scene.c:1004 | `Ending_step_kind_5C_effect` | `actor` | `(u8 *)effect` | one a call | conditional | the record |
| ovl/st1e/ending_scene.c:1493 | `St1e_step_vertex_schedule_actor` | `actor` | `(u8 *)((StgRec *)h)` | one a call | fixed | the record |
| ovl/st1e/sprite_scroll_textures.c:201 | `Stg_track_actor_frame_update` | `actor` | `(u8 *)((StgRec *)h)` | one a call | conditional | the record |
