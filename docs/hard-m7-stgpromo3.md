# m7-stgpromo3 r1: st00-st07 FUNCTIONAL promotion pass

BASE: `c733c92ae3e3f4fbcc1aeb4899e22df398252648` (Step 0 merge). Fresh `make expected` and `functriage.py --measure -j8`: 73 bodies / 33,308 B. Measurements resolve through the current linked ELFs, not symbol spelling.

The prior review P3 process item is addressed by the section-only branchclash rule; main call-site renames never exclude files. Its P3 documentation item is corrected in hard-m7-stgpromo1.md: both named st00 exclusions remain in force.

## Dispositions

| function | disposition | figure before -> after | note |
|---|---|---|---|
| st05:`St05_step_paprika_scene_flag` | MATCHING | linked MATCH -> linked MATCH | 68 B; redundant byte cast removed. Linked verdict `.team/m7-stgpromo3-r1-scene-linked.txt`; formlint 0 variants. Fixture: 12,291 checks at BASE and after repair; +2 mutant killed (4,096 failures), restored PASS. Exact 2 MiB RAM and hook restoration; no table reads or pointer retypes. |
| st05:`St05_step_paprika_text_cue` | MATCHING | linked MATCH -> linked MATCH | 100 B; widened increment local; signed-byte comparison has measured NEEDED evidence. Linked `.team/m7-stgpromo3-r1-cue-linked.txt`; formlint plain forms clean. Assembly-derived fixture: 6,183 checks on original and repaired bodies; counter==9 mutant killed (48 failures); restored 6,183 PASS. Exact 2 MiB RAM and hook restoration, all 256 counter bytes and callback mutation covered. |
| st05:`St05_finish_paprika_scene` | FUNCTIONAL | MATCH -> MATCH | 120 B; fresh census linked-equivalent retained C. Concrete blocker: unbounded D_80131894[f0D * 2] read from an incomplete extern; no proven domain or extent (next labeled object D_80131898 is only +4). Its other callers even read the preceding word. No array enlargement or fabricated bound retained. |
| st00:`St00_setup_ruin_exit_scene` | FAKEMATCH(frame-pad) | linked MATCH -> linked MATCH | 156 B; unchanged body tokens, corrected other-file sibling citation (11-07 refusal). Fixture: 7,171 checks before/after; wrong mask mutant killed (640 failures), restored PASS; exact 2 MiB RAM, old hook and old wrap switch restored. Three ordered call snapshots; both 0x14-byte spawn records fit extern [0x28]; no table loads or incompatible access. Naming retained under FAKEMATCH exception. |
| st05:`St05_init_turned_model_object` | pending | MATCH -> pending | 168 B; BASE body `src/ovl/st05/text_8012AB24.c`; newest evidence `docs/hard-m7-stgpromo1.md:37`; devices D5. |
| st05:`func_80101330` | pending | MATCH -> pending | 176 B; BASE body `src/ovl/st05/text.c`; newest evidence `docs/hard-m7-stgpromo1.md:45`; devices D5. |
| st06:`St06_apply_hit_damage_step_2` | pending | MATCH -> pending | 180 B; BASE body `src/ovl/st06/text_8010FF90.c`; newest evidence `docs/hard-m7-stgpromo1.md:47`; devices D7. |
| st00:`Title_step_cue_00_timed_actor_modes` | pending | MATCH -> pending | 184 B; BASE body `src/ovl/st00/text_801010C4.c`; newest evidence `docs/hard-m7-stgpromo1.md:30`; devices D5. |
| st06:`St06_apply_hit_damage_mode_3` | pending | MATCH -> pending | 184 B; BASE body `src/ovl/st06/text_8011146C.c`; newest evidence `docs/hard-m7-stgpromo1.md:46`; devices D7. |
| st06:`St06_spawn_actor_from_source` | pending | MATCH -> pending | 188 B; BASE body `src/ovl/st06/text.c`; newest evidence `docs/hard-m7-stgpromo1.md:48`; devices D16. |
| st05:`St05_step_scene_actor_vertical_coast` | pending | MATCH -> pending | 204 B; BASE body `src/ovl/st05/text_80110214.c`; newest evidence `docs/hard-m7-stgpromo1.md:43`; devices none. |
| st05:`St05_set_message_value_by_count` | pending | MATCH -> pending | 204 B; BASE body `src/ovl/st05/text_8012B314.c`; newest evidence `docs/hard-m7-stgpromo1.md:38`; devices D5. |
| st05:`St05_step_downtown_contact_actor` | pending | MATCH -> pending | 232 B; BASE body `src/ovl/st05/text_80116F7C.c`; newest evidence `docs/hard-m7-stgpromo1.md:39`; devices D5. |
| st06:`St06_spawn_actor_pair_from_sources` | pending | MATCH -> pending | 244 B; BASE body `src/ovl/st06/text.c`; newest evidence `docs/hard-m7-stgpromo1.md:49`; devices D16. |
| st01:`St01_draw_title_strip` | pending | MATCH -> pending | 248 B; BASE body `src/ovl/st01/text.c`; newest evidence `docs/hard-m7-stgpromo1.md:31`; devices D16. |
| st06:`Stg_linked_slot_create` | pending | MATCH -> pending | 276 B; BASE body `src/ovl/st06/text_80117290.c`; newest evidence `docs/hard-m7-stgpromo1.md:51`; devices none. |
| st05:`Stg_run_turn_countdown` | pending | MATCH -> pending | 304 B; BASE body `src/ovl/st05/text_80110214.c`; newest evidence `docs/hard-m7-stgpromo1.md:44`; devices D2. |
| st02:`Stg_scene_init_script` | pending | MATCH -> pending | 340 B; BASE body `src/ovl/st02/text.c`; newest evidence `docs/hard-m7-stgpromo1.md:32`; devices D5. |
| st06:`St06_step_actor_with_variant_dispatch` | pending | MATCH -> pending | 344 B; BASE body `src/ovl/st06/text_8010FF90.c`; newest evidence `docs/hard-m7-stgpromo1.md:50`; devices D7. |
| st00:`Stg_breakable_tip_over` | pending | MATCH -> pending | 432 B; BASE body `src/ovl/st00/text_80111718.c`; newest evidence `docs/hard-m7-stgpromo1.md:28`; devices D10 D5. |
| st05:`St05_step_message_35` | pending | MATCH -> pending | 432 B; BASE body `src/ovl/st05/text_8012BD2C.c`; newest evidence `docs/hard-m7-stgpromo1.md:40`; devices none. |
| st05:`St05_init_landing_actor` | pending | MATCH -> pending | 492 B; BASE body `src/ovl/st05/text_8011A194.c`; newest evidence `docs/hard-m7-stgpromo1.md:36`; devices none. |
| st00:`Stg_entry_setup` | pending | MATCH -> pending | 524 B; BASE body `src/ovl/st00/text.c`; newest evidence `docs/hard-m7-stgpromo1.md:29`; devices none. |
| st04:`St04_step_player_message_scene` | pending | MATCH -> pending | 548 B; BASE body `src/ovl/st04/text.c`; newest evidence `docs/hard-m7-stgpromo1.md:34`; devices D16. |
| st03:`Stg_step_forest_dialog_lead` | pending | MATCH -> pending | 696 B; BASE body `src/ovl/st03/text_8010CD68.c`; newest evidence `docs/hard-m7-stgpromo1.md:33`; devices D5. |
| st06:`Stg_path_mover_step` | pending | MATCH -> pending | 1232 B; BASE body `src/ovl/st06/text_8011146C.c`; newest evidence `docs/hard-m7-stgpromo1.md:52`; devices D6. |
| st03:`St03_step_idle` | pending | 1 lines -> pending | 28 B; BASE body `src/ovl/st03/text_8010CD68.c`; newest evidence `docs/hard-m7-stgpromo1.md:55`; devices none. |
| st05:`St05_step_paired_actor_wait_60_frames` | pending | 1 lines -> pending | 128 B; BASE body `src/ovl/st05/text_80113E6C.c`; newest evidence `docs/hard-m7-stgpromo1.md:58`; devices none. |
| st02:`Stg_init_sequence_actor_cd` | pending | 2 lines -> pending | 132 B; BASE body `src/ovl/st02/text.c`; newest evidence `docs/hard-m7-stgpromo1.md:59`; devices none. |
| st00:`St00_place_at_actor_point` | pending | 1 lines -> pending | 160 B; BASE body `src/ovl/st00/text_80111718.c`; newest evidence `docs/hard-m7-stgpromo1.md:53`; devices D5. |
| st03:`Stg_face_near_obj_step` | pending | 16 lines -> pending | 192 B; BASE body `src/ovl/st03/text_8010CD68.c`; newest evidence `docs/hard-m7-stgpromo1.md:74`; devices none. |
| st00:`Stg_scaling_object_init` | pending | 6 lines -> pending | 224 B; BASE body `src/ovl/st00/text_80111718.c`; newest evidence `docs/hard-m7-stgpromo1.md:64`; devices none. |
| st05:`St05_step_actor_brake_forward` | pending | 5 lines -> pending | 276 B; BASE body `src/ovl/st05/text_80113E6C.c`; newest evidence `docs/hard-m7-stgpromo1.md:61`; devices none. |
| st05:`St05_step_actor_brake_reverse` | pending | 5 lines -> pending | 280 B; BASE body `src/ovl/st05/text_80113E6C.c`; newest evidence `docs/hard-m7-stgpromo1.md:62`; devices none. |
| st00:`Stg_step_sprite_sequences` | pending | 35 lines -> pending | 312 B; BASE body `src/ovl/st00/text_8010A9C8.c`; newest evidence `docs/hard-m7-stgpromo1.md:84`; devices none. |
| st00:`Stg_step_sprite_sequences_alt` | pending | 35 lines -> pending | 312 B; BASE body `src/ovl/st00/text_8010A9C8.c`; newest evidence `docs/hard-m7-stgpromo1.md:85`; devices none. |
| st05:`St05_step_actor_move_with_sparkles` | pending | 4 lines -> pending | 312 B; BASE body `src/ovl/st05/text_8011A194.c`; newest evidence `docs/hard-m7-stgpromo1.md:60`; devices none. |
| st05:`Stg_init_support_choice_actor` | pending | 28 lines -> pending | 324 B; BASE body `src/ovl/st05/text_80113E6C.c`; newest evidence `docs/hard-m7-stgpromo1.md:83`; devices none. |
| st05:`St05_step_kind9_animation_rows` | pending | 21 lines -> pending | 348 B; BASE body `src/ovl/st05/text_8011A194.c`; newest evidence `docs/hard-m7-stgpromo1.md:77`; devices none. |
| st07:`Stg_entry_setup` | pending | 9 lines -> pending | 348 B; BASE body `src/ovl/st07/text.c`; newest evidence `docs/hard-m7-stgpromo1.md:68`; devices none. |
| st00:`Stg_step_sequences_ab` | pending | 40 lines -> pending | 360 B; BASE body `src/ovl/st00/text_8010A9C8.c`; newest evidence `docs/hard-m7-stgpromo1.md:87`; devices none. |
| st02:`Stg_scene_phase_step` | pending | 10 lines -> pending | 360 B; BASE body `src/ovl/st02/text.c`; newest evidence `docs/hard-m7-stgpromo1.md:69`; devices D10. |
| st02:`Stg_step_sequences_ab` | pending | 46 lines -> pending | 360 B; BASE body `src/ovl/st02/text.c`; newest evidence `docs/hard-m7-stgpromo1.md:90`; devices none. |
| st02:`Stg_step_sequences_cd` | pending | 46 lines -> pending | 360 B; BASE body `src/ovl/st02/text.c`; newest evidence `docs/hard-m7-stgpromo1.md:91`; devices none. |
| st05:`Stg_spawn_player_orbit_shot` | pending | 5 lines -> pending | 368 B; BASE body `src/ovl/st05/text_8011A194.c`; newest evidence `docs/hard-m7-stgpromo1.md:63`; devices D10. |
| st00:`Stg_tile_trigger_wait` | pending | 26 lines -> pending | 372 B; BASE body `src/ovl/st00/text_80111718.c`; newest evidence `docs/hard-m7-stgpromo1.md:81`; devices none. |
| st05:`St05_test_gate_crossed` | pending | 49 lines -> pending | 372 B; BASE body `src/ovl/st05/text_8012B314.c`; newest evidence `docs/hard-m7-stgpromo1.md:93`; devices none. |
| st05:`St05_step_slot_brightness_or_volume` | pending | 7 lines -> pending | 392 B; BASE body `src/ovl/st05/text_8011A194.c`; newest evidence `docs/hard-m7-stgpromo1.md:67`; devices none. |
| st05:`Stg_track_place_record` | pending | 23 lines -> pending | 396 B; BASE body `src/ovl/st05/text_8011A194.c`; newest evidence `docs/hard-m7-stgpromo1.md:78`; devices none. |
| st06:`Stg_track_place_record` | pending | 66 lines -> pending | 396 B; BASE body `src/ovl/st06/text_80117290.c`; newest evidence `docs/hard-m7-stgpromo1.md:94`; devices none. |
| st03:`Stg_route_turn_advance` | pending | 24 lines -> pending | 424 B; BASE body `src/ovl/st03/text_8010EC54.c`; newest evidence `docs/hard-m7-stgpromo1.md:79`; devices none. |
| st05:`St05_step_ground_wave` | pending | 1 lines -> pending | 440 B; BASE body `src/ovl/st05/text_8011A194.c`; newest evidence `docs/hard-m7-stgpromo1.md:57`; devices D10. |
| st05:`Stg_route_check_entry` | pending | 10 lines -> pending | 456 B; BASE body `src/ovl/st05/text_8011A194.c`; newest evidence `docs/hard-m7-stgpromo1.md:70`; devices none. |
| st06:`Stg_route_check_entry` | pending | 6 lines -> pending | 456 B; BASE body `src/ovl/st06/text_80117290.c`; newest evidence `docs/hard-m7-stgpromo1.md:66`; devices none. |
| st00:`St00_palette_anim_step` | pending | 26 lines -> pending | 540 B; BASE body `src/ovl/st00/text_80118B1C.c`; newest evidence `docs/hard-m7-stgpromo1.md:80`; devices none. |
| st00:`Stg_slot_hit_reaction` | pending | 1 lines -> pending | 576 B; BASE body `src/ovl/st00/text_801053B8.c`; newest evidence `docs/hard-m7-stgpromo1.md:54`; devices D10 D16 D7. |
| st05:`Stg_step_downtown_spark_trail` | pending | 10 lines -> pending | 628 B; BASE body `src/ovl/st05/text_8011A194.c`; newest evidence `docs/hard-m7-stgpromo1.md:71`; devices none. |
| st00:`Stg_step_breakable_ruin_hit` | pending | 17 lines -> pending | 724 B; BASE body `src/ovl/st00/text_80111718.c`; newest evidence `docs/hard-m7-stgpromo1.md:75`; devices D16. |
| st03:`St03_step_area_2_scene_select` | pending | 37 lines -> pending | 724 B; BASE body `src/ovl/st03/text.c`; newest evidence `docs/hard-m7-stgpromo1.md:86`; devices none. |
| st06:`St06_step_intro` | pending | 47 lines -> pending | 728 B; BASE body `src/ovl/st06/text_80103438.c`; newest evidence `docs/hard-m7-stgpromo1.md:92`; devices D16. |
| st04:`St04_step_face_player_message` | pending | 71 lines -> pending | 744 B; BASE body `src/ovl/st04/text_801061D8.c`; newest evidence `docs/hard-m7-stgpromo1.md:95`; devices none. |
| st06:`St06_step_damage_and_death_fx` | pending | 6 lines -> pending | 760 B; BASE body `src/ovl/st06/text_80117290.c`; newest evidence `docs/hard-m7-stgpromo1.md:65`; devices none. |
| st05:`St05_step_tossed_bounce` | pending | 12 lines -> pending | 784 B; BASE body `src/ovl/st05/text_80116F7C.c`; newest evidence `docs/hard-m7-stgpromo1.md:72`; devices none. |
| st02:`Stg_scene_step_start` | pending | 42 lines -> pending | 792 B; BASE body `src/ovl/st02/text.c`; newest evidence `docs/hard-m7-stgpromo1.md:89`; devices none. |
| st05:`Stg_landing_sequence_step` | pending | 20 lines -> pending | 792 B; BASE body `src/ovl/st05/text_8011A194.c`; newest evidence `docs/hard-m7-stgpromo1.md:76`; devices D10 D9. |
| st00:`Stg_jump_toward_player_step` | pending | 13 lines -> pending | 836 B; BASE body `src/ovl/st00/text_8010A9C8.c`; newest evidence `docs/hard-m7-stgpromo1.md:73`; devices none. |
| st05:`Stg_route_choose_move_state` | pending | 73 lines -> pending | 928 B; BASE body `src/ovl/st05/text_8011A194.c`; newest evidence `docs/hard-m7-stgpromo1.md:96`; devices D16. |
| st05:`St05_step_dash_to_point_face_player` | pending | 27 lines -> pending | 956 B; BASE body `src/ovl/st05/text_8011A194.c`; newest evidence `docs/hard-m7-stgpromo1.md:82`; devices none. |
| st05:`St05_step_attack_actor_shadow` | pending | 1 lines -> pending | 968 B; BASE body `src/ovl/st05/text_8011A194.c`; newest evidence `docs/hard-m7-stgpromo1.md:56`; devices none. |
| st05:`Stg_hit_spin_step` | pending | 74 lines -> pending | 980 B; BASE body `src/ovl/st05/text_8011A194.c`; newest evidence `docs/hard-m7-stgpromo1.md:97`; devices none. |
| st00:`Stg_interactive_object_state` | pending | 41 lines -> pending | 1080 B; BASE body `src/ovl/st00/text_80106B10.c`; newest evidence `docs/hard-m7-stgpromo1.md:88`; devices D10. |
| st00:`Stg_watch_update` | pending | 105 lines -> pending | 1216 B; BASE body `src/ovl/st00/text_80111718.c`; newest evidence `docs/hard-m7-stgpromo1.md:98`; devices none. |
| st05:`Stg_update_paired_actor` | pending | 114 lines -> pending | 1388 B; BASE body `src/ovl/st05/text_80113E6C.c`; newest evidence `docs/hard-m7-stgpromo1.md:99`; devices D16. |
