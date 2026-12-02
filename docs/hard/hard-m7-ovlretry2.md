# Overlay FUNCTIONAL retries, second pass (m7-ovlretry2)

BASE `4de8a0433f` (merge of master 42858a1ca7). Dated 2026-11-22.

## Triage (item 1)

Every overlay FUNCTIONAL function at BASE (195 distinct overlay/function pairs: each `#ifdef NON_MATCHING` paired with its own
`#else` and its `INCLUDE_ASM` in `src/ovl/**`, 197 blocks, the two others being st05 `text_8012B314.c:1049` and
`text_8012BD2C.c:853`, which hold no `INCLUDE_ASM`; census corrected in m7-ovlretry2fix r1, review P3 #4; the earlier 194 and
three were a miscount) is already a row of
m7-ovlretry1's triage table (`docs/hard/hard-m7-ovlretry1.md`), so item 1 has no new row and no retry. No ruling newer than that triage
changes a decomp blocker (ruling 21 is about naming).

## Farm permuter runs on the stays rows (item 4)

Pool: the ovlretry1 stays rows whose reason is codegen (127). Left out: st03 `func_8010D3E4` (not takeable, shares a `nop` with
`func_8010D400`), st13/st14 `func_8010D9F8` (frame-sibling refused, earlier farm runs), st09/st14/st1a `Stg_actor_init` (earlier
permuter runs; st14 carry-temp), st13 `Stg_watch_update` (lane3's branch changes that section) and st08 `Stg_update_score_scene`
(the farmhits branch changes it). 119 rows ran, one farm job each, 25 min search (`tools/permute_sweep.py`, `--where any`, deadline
1800 s; 8 cores for the 41 rows at 30 diff lines or fewer, 4 for the rest). Score = the permuter's best (0 = a hit, none = nothing
better than the start).

| Function | Size | Start (ovlretry1) | Job | Best score | Result |
| --- | ---: | --- | --- | ---: | --- |
| st05 `Stg_init_support_choice_actor` | 324 B | 28 lines | `smvrmmln` | 0 | hit not applied: the direct `D_80137F58[0] = ((StgMove *)rec)->fix` (as retry39a mzvdp02m and permsweep1) overlaps partly at the functest placement (UB); a ruling question |
| st08 `Stg_track_place_record` | 396 B | 23 lines | `smvr6qsw` | 0 | hit not applied: a bare self-store `((StgMotionArr *)rec)->fix = ((StgMotionArr *)rec)->fix;` (refused, devicelint D2) |
| st19 `St19_choose_direction` | 616 B | 12 lines | `smxigrzh` | 0 | hit refused: stays FUNCTIONAL (promoted in e2f9b3e5ba, restored in m7-ovlretry2fix r1); see below |
| st06 `St06_step_damage_and_death_fx` | 760 B | 6 lines | `smxx40bu` | 10 | stays FUNCTIONAL: no hit |
| st17 `St17_init_random_drift_motion` | 668 B | 24 lines | `smxtway9` | 25 | stays FUNCTIONAL: no hit |
| st0b `Stg_update_multi_part_actor` | 2076 B | 6 lines | `smyjt63d` | 30 | stays FUNCTIONAL: no hit |
| st10 `Stg_track_player_pitch` | 456 B | 17 lines | `smx4184r` | 55 | stays FUNCTIONAL: no hit |
| st05 `Stg_route_check_entry` | 456 B | 10 lines | `smwgx9uy` | 60 | stays FUNCTIONAL: no hit |
| st0a `Stg_track_player_pitch` | 456 B | 17 lines | `smwt6lyt` | 60 | stays FUNCTIONAL: no hit |
| st0c `Stg_track_player_pitch` | 456 B | 17 lines | `smwo8ssf` | 60 | stays FUNCTIONAL: no hit |
| st1e `Stg_scroll_sprite_list` | 512 B | 62 lines | `smxz4c70` | 60 | stays FUNCTIONAL: no hit |
| st00 `Stg_jump_toward_player_step` | 836 B | 13 lines | `smy1kp0l` | 70 | stays FUNCTIONAL: no hit |
| st05 `Stg_track_place_record` | 396 B | 23 lines | `smvs3iic` | 100 | stays FUNCTIONAL: no hit |
| st05 `St05_step_dash_to_point_face_player` | 956 B | 27 lines | `smy9przk` | 110 | stays FUNCTIONAL: no hit |
| st11 `Stg_track_player_pitch` | 456 B | 34 lines | `smxysvgz` | 130 | stays FUNCTIONAL: no hit |
| st1a `St1a_choose_next_state` | 480 B | 36 lines | `smxykfp7` | 160 | stays FUNCTIONAL: no hit |
| st03 `Stg_face_near_obj_step` | 192 B | 16 lines | `smv71s09` | 165 | stays FUNCTIONAL: no hit |
| st00 `St00_palette_anim_step` | 540 B | 26 lines | `smxdzu8e` | 180 | stays FUNCTIONAL: no hit |
| st1a `Stg_player_in_box` | 104 B | 17 lines | `smv79hwr` | 230 | stays FUNCTIONAL: no hit |
| st05 `Stg_landing_sequence_step` | 792 B | 20 lines | `smxy0g11` | 230 | stays FUNCTIONAL: no hit |
| st0b `Stg_waypoint_component_step` | 1252 B | 27 lines | `smyjtpgs` | 245 | stays FUNCTIONAL: no hit |
| st19 `St19_step_point_fx_then_flag` | 440 B | 31 lines | `smxrbnen` | 255 | stays FUNCTIONAL: no hit |
| st17 `Stg_spawn_linked_records` | 1096 B | 25 lines | `smyfoxq9` | 260 | stays FUNCTIONAL: no hit |
| st1d `Stg_spawn_pass_nodes` | 1248 B | 25 lines | `smyj0uxa` | 290 | stays FUNCTIONAL: no hit |
| shl_06 `Shl06_initialize_spread_shots` | 536 B | 12 lines | `smx7nvr7` | 310 | stays FUNCTIONAL: no hit |
| st1d `St1d_step_burst_then_fade` | 520 B | 48 lines | `smxyxt52` | 310 | stays FUNCTIONAL: no hit |
| st0b `St0b_step_turret_sweep_fire` | 748 B | 23 lines | `smxu8cbg` | 320 | stays FUNCTIONAL: no hit |
| st02 `Stg_scene_step_start` | 792 B | 42 lines | `so90tsi5` | 320 | stays FUNCTIONAL: no hit |
| st02 `Stg_scene_phase_step` | 360 B | 10 lines | `smvrwqa3` | 335 | stays FUNCTIONAL: no hit |
| st0b `Stg_aim_state_start` | 372 B | 25 lines | `smvreie0` | 335 | stays FUNCTIONAL: no hit |
| st0d `Stg_aim_state_start` | 372 B | 22 lines | `smvqwuxz` | 335 | stays FUNCTIONAL: no hit |
| st03 `St03_step_area_2_scene_select` | 724 B | 37 lines | `smzbtv2l` | 435 | stays FUNCTIONAL: no hit |
| st05 `St05_test_gate_crossed` | 372 B | 49 lines | `smx8vcam` | 560 | stays FUNCTIONAL: no hit |
| st19 `Stg_route_turn_advance` | 424 B | 25 lines | `smwgrqsu` | 575 | stays FUNCTIONAL: no hit |
| st03 `Stg_route_turn_advance` | 424 B | 24 lines | `smvrjshi` | 580 | stays FUNCTIONAL: no hit |
| st0c `Stg_route_turn_advance` | 424 B | 24 lines | `smx55tdi` | 580 | stays FUNCTIONAL: no hit |
| st12 `Stg_route_turn_advance` | 424 B | 24 lines | `smwfflhz` | 580 | stays FUNCTIONAL: no hit |
| st1b `Stg_route_turn_advance` | 424 B | 24 lines | `smwg935g` | 580 | stays FUNCTIONAL: no hit |
| st0e `St0e_step_hit_swing_decay` | 300 B | 34 lines | `smwbtrbz` | 600 | stays FUNCTIONAL: no hit |
| st06 `St06_step_intro` | 728 B | 47 lines | `sntc4s2v` | 680 | stays FUNCTIONAL: no hit |
| st1a `Stg_intro_effect_step` | 876 B | 46 lines | `sojj5whm` | 680 | stays FUNCTIONAL: no hit |
| st06 `Stg_route_turn_advance` | 424 B | 30 lines | `smx4bzai` | 690 | stays FUNCTIONAL: no hit |
| st05 `Stg_hit_spin_step` | 980 B | 75 lines | `sp5f4u95` | 755 | stays FUNCTIONAL: no hit |
| st0b `Stg_fx_spawn_radial_burst` | 520 B | 71 lines | `smxzx2ty` | 780 | stays FUNCTIONAL: no hit |
| st0a `Stg_ring_rows_emit_fade` | 764 B | 110 lines | `snvxop1l` | 780 | stays FUNCTIONAL: no hit |
| st04 `St04_step_face_player_message` | 744 B | 71 lines | `sntsnwvf` | 855 | stays FUNCTIONAL: no hit |
| st19 `Stg_ring_rows_emit_fade` | 764 B | 106 lines | `so2oqqgr` | 965 | stays FUNCTIONAL: no hit |
| st17 `Stg_ring_rows_emit_fade` | 764 B | 86 lines | `so04yb1r` | 1120 | stays FUNCTIONAL: no hit |
| st00 `Stg_interactive_object_state` | 1080 B | 41 lines | `sp8cy05n` | 1155 | stays FUNCTIONAL: no hit |
| st09 `Stg_interactive_object_state` | 1080 B | 41 lines | `sp920air` | 1155 | stays FUNCTIONAL: no hit |
| st1a `Stg_interactive_object_state` | 1080 B | 41 lines | `spb3nfx5` | 1155 | stays FUNCTIONAL: no hit |
| st1d `Stg_interactive_object_state` | 1080 B | 41 lines | `spd69b59` | 1155 | stays FUNCTIONAL: no hit |
| st1a `Stg_fx_sparks_update` | 864 B | 92 lines | `sojbg4so` | 1160 | stays FUNCTIONAL: no hit |
| st1d `St1d_step_countdown_point_fx` | 340 B | 44 lines | `smwguo36` | 1180 | stays FUNCTIONAL: no hit |
| st05 `Stg_route_turn_advance` | 424 B | 45 lines | `smx93dcv` | 1185 | stays FUNCTIONAL: no hit |
| st1a `St1a_step_spinning_fade` | 300 B | 22 lines | `smv7bd2s` | 1200 | stays FUNCTIONAL: no hit |
| st08 `Stg_route_turn_advance` | 424 B | 41 lines | `smx94xk8` | 1210 | stays FUNCTIONAL: no hit |
| st1a `Stg_init_scaled_motion` | 684 B | 45 lines | `smzc3zx6` | 1230 | stays FUNCTIONAL: no hit |
| st0b `Stg_ring_rows_emit_fade` | 764 B | 110 lines | `snyc36on` | 1255 | stays FUNCTIONAL: no hit |
| st08 `Stg_route_update_speed` | 720 B | 59 lines | `smzbghdk` | 1260 | stays FUNCTIONAL: no hit |
| st0e `Stg_fx_sparks_update` | 864 B | 92 lines | `soidcc3e` | 1260 | stays FUNCTIONAL: no hit |
| st14 `Stg_fx_sparks_update` | 864 B | 71 lines | `sohpqj7i` | 1260 | stays FUNCTIONAL: no hit |
| st14 `St14_spawn_crossing_fx` | 112 B | 27 lines | `smv7l6ya` | 1265 | stays FUNCTIONAL: no hit |
| st05 `Stg_update_paired_actor` | 1388 B | 114 lines | `spe5u3g6` | 1305 | stays FUNCTIONAL: no hit |
| st05 `Stg_route_choose_move_state` | 928 B | 73 lines | `sopgl3bj` | 1355 | stays FUNCTIONAL: no hit |
| st06 `Stg_route_update_speed` | 720 B | 59 lines | `smzcdtj2` | 1375 | stays FUNCTIONAL: no hit |
| st1a `Stg_step_scaled_motion` | 704 B | 52 lines | `smzcgtql` | 1525 | stays FUNCTIONAL: no hit |
| st05 `Stg_route_update_speed` | 720 B | 59 lines | `smzcittd` | 1575 | stays FUNCTIONAL: no hit |
| st00 `Stg_step_sprite_sequences` | 312 B | 35 lines | `smwi749v` | 1595 | stays FUNCTIONAL: no hit |
| st00 `Stg_step_sprite_sequences_alt` | 312 B | 35 lines | `smwhxkrg` | 1600 | stays FUNCTIONAL: no hit |
| st19 `Stg_ring_rows_emit_expand` | 668 B | 94 lines | `smz2i1hj` | 1795 | stays FUNCTIONAL: no hit |
| st17 `Stg_ring_rows_emit_expand` | 668 B | 94 lines | `smyp3st1` | 1885 | stays FUNCTIONAL: no hit |
| st1a `St1a_draw_packet_row` | 252 B | 44 lines | `smwiuesg` | 1935 | stays FUNCTIONAL: no hit |
| st17 `St17_draw_sphere_quads` | 496 B | 62 lines | `smxzliuo` | 1935 | stays FUNCTIONAL: no hit |
| st00 `Stg_step_sequences_ab` | 360 B | 40 lines | `smx1kh33` | 1940 | stays FUNCTIONAL: no hit |
| st02 `Stg_step_sequences_ab` | 360 B | 46 lines | `smx8ifzp` | 1940 | stays FUNCTIONAL: no hit |
| st02 `Stg_step_sequences_cd` | 360 B | 46 lines | `smx98gj5` | 1940 | stays FUNCTIONAL: no hit |
| st14 `Stg_watch_update` | 1216 B | 82 lines | `smxb9c5n` | 1970 | stays FUNCTIONAL: no hit |
| st0e `Stg_watch_update` | 1216 B | 82 lines | `smwoeitc` | 2210 | stays FUNCTIONAL: no hit |
| st0b `Stg_scroll_vram_strips` | 1228 B | 100 lines | `spdbek21` | 2485 | stays FUNCTIONAL: no hit |
| st00 `Stg_watch_update` | 1216 B | 105 lines | `smwobctl` | 2620 | stays FUNCTIONAL: no hit |
| st1a `Stg_place_owner_orbit_sprite` | 536 B | 60 lines | `smygbv85` | 2630 | stays FUNCTIONAL: no hit; sceneuse1 r5 (2026-11-24): retyped `Scene_slot_actors[0]` to `Scene_work.f24` and the halfword `*(u16 *)(D_800C4C48 + 8)` to `PS1_GET_BYTE_PAIR_HALF(Scene_work.f08, Scene_work.f09)`: still 60 differing lines, 500 vs 536 B (unchanged; the frame is 0x28 against 0x20 and the table reads are off, not the scene record), so BASE's body is kept |
| st1a `Stg_watch_update` | 1216 B | 105 lines | `smwo4va3` | 2720 | stays FUNCTIONAL: no hit |
| st0e `Stg_fx_spark_line` | 248 B | 64 lines | `smwhr6f4` | 2770 | stays FUNCTIONAL: no hit |
| st1d `Stg_watch_update` | 1216 B | 105 lines | `smwmkyzz` | 2780 | stays FUNCTIONAL: no hit |
| st1a `Stg_fx_spark_line` | 248 B | 64 lines | `smwhw6am` | 2870 | stays FUNCTIONAL: no hit |
| st19 `St19_sparks_step_draw` | 436 B | 72 lines | `smx8y9gn` | 2910 | stays FUNCTIONAL: no hit |
| st14 `Stg_fx_spark_line` | 248 B | 64 lines | `smwhgl93` | 2930 | stays FUNCTIONAL: no hit |
| st09 `Stg_watch_update` | 1216 B | 105 lines | `smwnjhtj` | 2985 | stays FUNCTIONAL: no hit |
| st19 `St19_step_aim_release_child` | 912 B | 140 lines | `sol4viz4` | 3465 | stays FUNCTIONAL: no hit |
| st1a `Stg_draw_radial_bands` | 680 B | 114 lines | `smz6s79k` | 3490 | stays FUNCTIONAL: no hit |
| st06 `Stg_track_place_record` | 396 B | 66 lines | `smxamw2e` | 3705 | stays FUNCTIONAL: no hit |
| st0e `Stg_spawn_pass` | 932 B | 145 lines | `sordfttc` | 3770 | stays FUNCTIONAL: no hit |
| st1a `Stg_homing_trail_step` | 832 B | 91 lines | `soaf107u` | 3830 | stays FUNCTIONAL: no hit |
| st09 `Stg_spawn_pass` | 932 B | 151 lines | `soq0frwd` | 3895 | stays FUNCTIONAL: no hit |
| st13 `Stg_spawn_pass` | 932 B | 145 lines | `sorp2ivd` | 3915 | stays FUNCTIONAL: no hit |
| st14 `Stg_spawn_pass` | 932 B | 145 lines | `sosnxm15` | 3995 | stays FUNCTIONAL: no hit |
| st1a `Stg_spawn_pass` | 932 B | 145 lines | `sovqz676` | 4070 | stays FUNCTIONAL: no hit |
| st1d `St1d_step_damage_dispatch` | 1304 B | 117 lines | `spe1u6fg` | 4230 | stays FUNCTIONAL: no hit |
| st0d `Stg_draw_slot_pair_spread` | 660 B | 82 lines | `smyoar8n` | 4410 | stays FUNCTIONAL: no hit |
| st1d `Stg_spawn_pass` | 936 B | 184 lines | `soyvxhhk` | 6405 | stays FUNCTIONAL: no hit |
| support `Support_draw_weapon_gauge` | 892 B | 196 lines | `sok67enw` | 6415 | stays FUNCTIONAL: no hit |
| st0b `Stg_draw_slot_pair_spread` | 660 B | 118 lines | `smyp9a88` | 6425 | stays FUNCTIONAL: no hit |
| st0e `Stg_fx_spawn_radial_burst` | 520 B | 133 lines | `smy08cvy` | 6580 | stays FUNCTIONAL: no hit |
| st09 `Stg_spawn_pass_class21` | 924 B | 180 lines | `sop8n6ht` | 6740 | stays FUNCTIONAL: no hit |
| st0a `Stg_ring_rows_emit_expand` | 668 B | 164 lines | `smyocrx6` | 7590 | stays FUNCTIONAL: no hit |
| st0b `Stg_ring_rows_emit_expand` | 668 B | 164 lines | `smypgi5n` | 8100 | stays FUNCTIONAL: no hit |
| st0d `func_8010B29C` | 620 B | 128 lines | `smypc5ie` | 9755 | stays FUNCTIONAL: no hit |
| st0b `Stg_draw_slot_pair_spiral` | 620 B | 145 lines | `smylcb5n` | 10520 | stays FUNCTIONAL: no hit |
| st0d `Stg_camera_scene_step` | 1064 B | 200 lines | `sp6x38gs` | 11120 | stays FUNCTIONAL: no hit |
| support `Support_draw_weapon_list` | 2920 B | 574 lines | `spfeu7c0` | 19155 | stays FUNCTIONAL: no hit |
| st0c `Stg_launch_from_third_point` | 260 B | 7 lines | `smv7mqha` | none | stays FUNCTIONAL: no hit |
| st10 `Stg_launch_from_third_point` | 260 B | 7 lines | `smv74h8c` | none | stays FUNCTIONAL: no hit |
| st11 `Stg_launch_from_third_point` | 260 B | 6 lines | `smv71tyo` | none | stays FUNCTIONAL: no hit |
| st1d `Subcity_request_area_reentry` | 304 B | 19 lines | `smvwlpdq` | none | stays FUNCTIONAL: no hit |
| st1a `St1a_init_carrier_attachment` | 480 B | 12 lines | `smx7o5s2` | none | stays FUNCTIONAL: no hit |
| st1a `St1a_step_table_object` | 504 B | 11 lines | `smx8cb23` | none | stays FUNCTIONAL: no hit |
| st19 `St19_init_eight_point_actor` | 684 B | 8 lines | `smxu1zls` | none | stays FUNCTIONAL: no hit |
| shl_0d `Shl_append_beam_segments` | 776 B | 4 lines | `smxyi4mc` | none | stays FUNCTIONAL: no hit |

Near misses checked by hand: st06 `St06_step_damage_and_death_fx` (10: a parked 0xF constant and a copied `fx` pointer),
st17 `St17_init_random_drift_motion` (25: `r` narrowed to `unsigned short` and the f44 value parked in a temp before its store), st0b
`Stg_update_multi_part_actor` (30: a parked 0x4210 constant). Each needs a refused device, so each stays FUNCTIONAL.

## st19 `St19_choose_direction`: the hit `smxigrzh` refused (2026-11-22, m7-ovlretry2fix r1)

The farm permuter hit `smxigrzh` matched by declaring the selected table byte `choice` as `s16` (with the `St19DirKindRec`
view). The original loads that value with `lbu`, masks it with `andi 0xff`, compares it to 0xFF and stores it with `sb`: it is a
byte. The halfword sign-extension pair earlier in the function belongs to the bearing (`yaw = (s16)angle`), not to the choice.
A signed halfword local placed only to move the byte mask is the refused narrow-copy form (ruling 12 R3), and no FAKEMATCH class
covers it (review m7-ovlretry2 r1, P2 #2). The function is FUNCTIONAL again with `u8 choice` (as `u8`: 2 linked lines, score 400,
the original's `andi 0xff` placement lost; as `s32`: 40 lines); its functest `st19_St19_choose_direction` and the `St19DirKindRec`
view stay (PC build clean, functest PASS). Lever: a user ruling on this case, or an allowed form that places the mask.
