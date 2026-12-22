# m7-cast15c1 (lane 6, 2026-11-04): cast word accesses over the u16 pair f15C/f15E (devicelint D14)

The user's ruling (2026-11-04): a cast 32-bit store or read over the halfword pair +0x15C/+0x15E of the stage actor record (`*(u32 *)&x->f15C`, `*(u32 *)((u8 *)x + 0x15C)`) is a
refused device, so such a function is FUNCTIONAL: the C goes into `#ifdef NON_MATCHING`, `INCLUDE_ASM` serves the PS1 build, and the C stays the PC body. `tools/devicelint.py` D14 finds them.

## The rule (r1 fix, `[tools]` eb342b13a)

The r1 review (P2-1) found that the r1 rule's operand regex ran over assignments and binary operators, so `*(u32 *)&a->f160 = a->f15C;` was a hit, and the byte form matched any `+ 0x15C` term
(`+ 0x160 + 0x15C`). The operand is now one bounded postfix expression (balanced parentheses and brackets), and the byte form sums its integer terms: only a total of 0x15C counts; a variable term or
any other operator gives no hit. Negative and form tests are in `tests/test_devicelint.py` (`test_d14_operand_is_bounded`, `test_d14_offset_and_operand_forms`).

`devicelint --tree src`, D14 rows, before and after the fix (tip d351f59d9, the 43 demoted functions already FUNCTIONAL):

| | functions | sites |
|---|---|---|
| before (r1 rule) | 244 | 248 |
| after (bounded rule) | 249 | 253 |

No r1 hit was a false positive: every one of the 248 sites and every one of the 43 demoted functions' NON_MATCHING bodies (44 sites) still hits. The 5 new functions use the nested form
`*(u32 *)&((StgRec *)h)->f15C`, which the r1 regex (one parenthesis level) missed: st01 func_8010080C, st03 func_8010CB4C, st0d St0d_step_actor_anim_by_index, st17 St17_init_and_step_model_clip, support Support_model_b_init (marked * below; support is not a stage overlay).

## Demoted in r1 (43 functions, 44 sites)

| unit | function | site (before) | sites | functest | commit |
|---|---|---|---|---|---|
| st02 | func_80101FD8 | st02/opening_flight_scene.c:1294 | 1 | no | 574b6115c |
| st02 | func_801028C8 | st02/opening_flight_scene.c:1585 | 1 | no | 574b6115c |
| st02 | func_80102D54 | st02/opening_flight_scene.c:1727 | 1 | no | 574b6115c |
| st02 | func_80103704 | st02/opening_flight_scene.c:2018 | 1 | no | 574b6115c |
| st02 | func_80103F08 | st02/flight_motion.c:266 | 1 | no | 574b6115c |
| st07 | func_8010212C | st07/attract_demo.c:1287 | 2 | no | 2188cf812 |
| st07 | func_80102D84 | st07/attract_demo.c:1645 | 1 | no | 2188cf812 |
| st07 | func_80102EA8 | st07/attract_demo.c:1675 | 1 | no | 2188cf812 |
| st07 | func_80103460 | st07/attract_demo.c:1834 | 1 | no | 2188cf812 |
| st07 | func_8010384C | st07/attract_demo.c:1973 | 1 | no | 2188cf812 |
| st07 | func_80103EDC | st07/attract_demo.c:2153 | 1 | no | 2188cf812 |
| st15 | func_80101524 | st15/epilogue.c:779 | 1 | no | 70c50ff90 |
| st15 | func_80101B94 | st15/epilogue.c:975 | 1 | no | 70c50ff90 |
| st15 | func_80101DF8 | st15/epilogue.c:1039 | 1 | no | 70c50ff90 |
| st16 | func_801010D4 | st16/flight_actors_fx.c:115 | 1 | no | a03f7028f |
| st16 | func_801012A0 | st16/flight_actors_fx.c:188 | 1 | no | a03f7028f |
| st16 | func_80101B88 | st16/flight_actors_fx.c:478 | 1 | no | a03f7028f |
| st16 | func_80101D24 | st16/flight_actors_fx.c:549 | 1 | no | a03f7028f |
| st18 | func_80100AE8 | st18/takeoff.c:430 | 1 | yes | 6e2a9fc2e |
| st18 | func_801019CC | st18/takeoff.c:902 | 1 | no | 6e2a9fc2e |
| st1e | func_80101AF0 | st1e/ending_scene.c:1073 | 1 | no | 548089235 |
| st1e | func_80101CB8 | st1e/ending_scene.c:1133 | 1 | no | 548089235 |
| st1e | func_80101350 | st1e/ending_scene.c:833 | 1 | no | 548089235 |
| st1e | func_801013FC | st1e/ending_scene.c:852 | 1 | no | 548089235 |
| st1e | func_801014A8 | st1e/ending_scene.c:871 | 1 | no | 548089235 |
| st1e | func_80101554 | st1e/ending_scene.c:890 | 1 | no | 548089235 |
| st1e | func_801016EC | st1e/ending_scene.c:942 | 1 | no | 548089235 |
| st1e | func_80101798 | st1e/ending_scene.c:961 | 1 | no | 548089235 |
| st15 | func_80100FF0 | st15/epilogue.c:637 | 1 | no | b059201b2 |
| st18 | func_80101644 | st18/takeoff.c:808 | 1 | no | b059201b2 |
| st1e | func_8010227C | st1e/ending_scene.c:1318 | 1 | no | b059201b2 |
| st1e | func_80102A88 | st1e/ending_scene.c:1578 | 1 | no | b059201b2 |
| st07 | func_801026F8 | st07/attract_demo.c:1456 | 1 | no | 2188cf812 |
| st07 | func_80102C18 | st07/attract_demo.c:1598 | 1 | no | 2188cf812 |
| st07 | func_80102FCC | st07/attract_demo.c:1699 | 1 | no | 2188cf812 |
| st06 | func_8010C408 | st06/near_actors.c:2331 | 1 | no | 40f61b308 |
| st07 | func_80102B28 | st07/attract_demo.c:1579 | 1 | no | 40f61b308 |
| st1e | func_80101600 | st1e/ending_scene.c:913 | 1 | no | 548089235 |
| st1e | func_80101844 | st1e/ending_scene.c:984 | 1 | no | 548089235 |
| st16 | func_8010163C | st16/flight_actors_fx.c:309 | 1 | no | a03f7028f |
| st16 | func_8010211C | st16/flight_actors_fx.c:671 | 1 | no | a03f7028f |
| st15 | func_801019D0 | st15/epilogue.c:919 | 1 | no | 70c50ff90 |
| st15 | func_80101C40 | st15/epilogue.c:988 | 1 | no | 70c50ff90 |

## Remaining D14 work list (249 functions, 253 sites, all MATCHING today)

Per overlay: st00 7, st01 1, st03 14, st04 8, st05 20, st06 25, st08 9, st09 7, st0a 15, st0b 15, st0c 5, st0d 9, st0e 2, st0f 3, st10 6, st11 4, st12 3, st13 3, st14 4, st17 33, st19 10, st1a 22, st1b 13, st1c 2, st1d 8, support 1. Fixture: a `src/pc/functest` equivalence test registered in `main.c` for that function.

| overlay | function | file:line (first site) | sites | fixture |
|---|---|---|---|---|
| st00 | func_80102410 | src/ovl/st00/scene_cues.c:955 | 1 | no |
| st00 | func_8010648C | src/ovl/st00/leaping_actors.c:747 | 1 | no |
| st00 | func_80106974 | src/ovl/st00/leaping_actors.c:926 | 1 | no |
| st00 | func_801078B8 | src/ovl/st00/interactive_objects.c:824 | 1 | no |
| st00 | func_8010A844 | src/ovl/st00/interactive_objects.c:2305 | 1 | yes |
| st00 | func_8010E928 | src/ovl/st00/scene_actors.c:2219 | 1 | no |
| st00 | func_8010F0B4 | src/ovl/st00/scene_actors.c:2428 | 1 | no |
| st01 | func_8010080C * | src/ovl/st01/title_screen.c:309 | 1 | no |
| st03 | func_80105360 | src/ovl/st03/near_actors.c:485 | 1 | no |
| st03 | Stg_near_actor_init | src/ovl/st03/near_actors.c:1961 | 1 | no |
| st03 | func_8010A5D0 | src/ovl/st03/forest_script_dialog.c:221 | 1 | no |
| st03 | func_8010B2CC | src/ovl/st03/forest_script_dialog.c:709 | 1 | no |
| st03 | func_8010B63C | src/ovl/st03/forest_dialog_partner.c:309 | 1 | no |
| st03 | func_8010B6D0 | src/ovl/st03/forest_dialog_partner.c:329 | 1 | yes |
| st03 | func_8010BA38 | src/ovl/st03/forest_dialog_partner.c:448 | 1 | no |
| st03 | func_8010C6A8 | src/ovl/st03/talk_npcs.c:661 | 1 | no |
| st03 | func_8010CB4C * | src/ovl/st03/talk_npcs.c:816 | 1 | no |
| st03 | func_8010D020 | src/ovl/st03/forest_dialog_lead.c:361 | 1 | no |
| st03 | func_8010D130 | src/ovl/st03/forest_dialog_lead.c:406 | 1 | no |
| st03 | func_8010D9A4 | src/ovl/st03/forest_dialog_lead.c:701 | 1 | no |
| st03 | func_8010E300 | src/ovl/st03/leash_objects.c:318 | 1 | no |
| st03 | func_8010E5C8 | src/ovl/st03/leash_objects.c:400 | 1 | no |
| st04 | Stg_near_actor_init | src/ovl/st04/area_spawns_and_near_actors.c:1101 | 1 | no |
| st04 | func_80104BA8 | src/ovl/st04/area_spawns_and_near_actors.c:2458 | 1 | no |
| st04 | func_801051EC | src/ovl/st04/area_spawns_and_near_actors.c:2646 | 1 | no |
| st04 | func_801054B0 | src/ovl/st04/area_spawns_and_near_actors.c:2764 | 1 | no |
| st04 | func_80106048 | src/ovl/st04/area_spawns_and_near_actors.c:3130 | 1 | no |
| st04 | func_80106568 | src/ovl/st04/gate_tour_actors.c:374 | 1 | no |
| st04 | func_801067A8 | src/ovl/st04/gate_tour_actors.c:448 | 1 | no |
| st04 | func_80107C24 | src/ovl/st04/gate_tour_actors.c:1170 | 1 | no |
| st05 | func_80107FF0 | src/ovl/st05/roamers_and_spawns.c:1251 | 1 | no |
| st05 | func_8010A860 | src/ovl/st05/roamers_and_spawns.c:2673 | 1 | no |
| st05 | func_8010B8B0 | src/ovl/st05/hoppers_and_offset_actors.c:594 | 1 | no |
| st05 | func_8010BBFC | src/ovl/st05/hoppers_and_offset_actors.c:698 | 1 | no |
| st05 | func_8010C1F4 | src/ovl/st05/hoppers_and_offset_actors.c:895 | 1 | no |
| st05 | Stg_near_actor_init | src/ovl/st05/near_actors.c:723 | 1 | no |
| st05 | func_8010FE4C | src/ovl/st05/near_actors.c:2061 | 1 | yes |
| st05 | func_8011049C | src/ovl/st05/vertical_scene_actors.c:509 | 1 | no |
| st05 | func_80110C64 | src/ovl/st05/vertical_scene_actors.c:767 | 1 | no |
| st05 | func_80111CEC | src/ovl/st05/talk_npcs.c:946 | 1 | no |
| st05 | Stg_init_actor_companion | src/ovl/st05/companion_attackers.c:1240 | 1 | yes |
| st05 | func_80116668 | src/ovl/st05/leashed_route_actors.c:1677 | 1 | no |
| st05 | func_80117130 | src/ovl/st05/paprika_and_talkers.c:517 | 1 | no |
| st05 | func_80117380 | src/ovl/st05/paprika_and_talkers.c:601 | 1 | no |
| st05 | func_801179D4 | src/ovl/st05/paprika_and_talkers.c:810 | 1 | no |
| st05 | func_8011A87C | src/ovl/st05/stage_objects.c:818 | 1 | no |
| st05 | func_8011ADB4 | src/ovl/st05/stage_objects.c:983 | 1 | no |
| st05 | func_8011DE74 | src/ovl/st05/stage_objects.c:2607 | 1 | no |
| st05 | Stg_init_animation_block | src/ovl/st05/stage_objects.c:3032 | 1 | yes |
| st05 | func_8011F720 | src/ovl/st05/stage_objects.c:3469 | 1 | no |
| st06 | func_80108394 | src/ovl/st06/near_actors.c:305 | 1 | no |
| st06 | Stg_near_actor_init | src/ovl/st06/near_actors.c:869 | 1 | no |
| st06 | func_8010BE64 | src/ovl/st06/near_actors.c:2135 | 1 | no |
| st06 | func_8010C5C4 | src/ovl/st06/near_actors.c:2380 | 1 | no |
| st06 | func_8010D7E8 | src/ovl/st06/contribution_talkers.c:232 | 1 | no |
| st06 | func_8010DAE0 | src/ovl/st06/contribution_talkers.c:308 | 1 | no |
| st06 | func_8010EF94 | src/ovl/st06/timed_motion_actors.c:74 | 1 | no |
| st06 | func_8010F35C | src/ovl/st06/timed_motion_actors.c:188 | 1 | no |
| st06 | func_80110CFC | src/ovl/st06/charge_and_path_actors.c:467 | 1 | no |
| st06 | func_80111EE4 | src/ovl/st06/path_movers_and_talkers.c:385 | 1 | no |
| st06 | func_801129A4 | src/ovl/st06/path_movers_and_talkers.c:763 | 1 | no |
| st06 | func_801134B8 | src/ovl/st06/talk_npc_13.c:74 | 1 | no |
| st06 | func_80113784 | src/ovl/st06/talk_npc_13.c:158 | 1 | no |
| st06 | func_80113A1C | src/ovl/st06/talk_npc_13.c:243 | 1 | no |
| st06 | func_80113DE4 | src/ovl/st06/talk_npc_13.c:358 | 1 | no |
| st06 | func_801141EC | src/ovl/st06/text_80113EA0.c:137 | 1 | no |
| st06 | func_801144DC | src/ovl/st06/leashed_scene_actors.c:111 | 1 | no |
| st06 | func_80115128 | src/ovl/st06/leashed_scene_actors.c:465 | 1 | no |
| st06 | func_80115524 | src/ovl/st06/leashed_scene_actors.c:609 | 1 | no |
| st06 | func_801157A0 | src/ovl/st06/leashed_scene_actors.c:690 | 1 | no |
| st06 | func_8011594C | src/ovl/st06/leashed_scene_actors.c:731 | 1 | no |
| st06 | func_80115BAC | src/ovl/st06/leashed_scene_actors.c:818 | 1 | no |
| st06 | func_80115FA8 | src/ovl/st06/leashed_scene_actors.c:957 | 1 | no |
| st06 | func_80116D28 | src/ovl/st06/leashed_scene_actors.c:1341 | 1 | no |
| st06 | func_80117160 | src/ovl/st06/scene_flyer.c:134 | 1 | no |
| st08 | Stg_near_actor_init | src/ovl/st08/near_actors.c:421 | 1 | no |
| st08 | func_801055A4 | src/ovl/st08/near_actors.c:1747 | 2 | no |
| st08 | func_80105C2C | src/ovl/st08/near_actors.c:1928 | 1 | no |
| st08 | Stg_init_inward_slide | src/ovl/st08/near_actors.c:2121 | 1 | yes |
| st08 | func_8010683C | src/ovl/st08/near_actors.c:2273 | 1 | no |
| st08 | func_80107620 | src/ovl/st08/near_actors.c:2753 | 1 | no |
| st08 | func_80107AE4 | src/ovl/st08/walkers_and_painter.c:375 | 1 | no |
| st08 | func_80107C70 | src/ovl/st08/walkers_and_painter.c:437 | 1 | no |
| st08 | Stg_init_animated_object | src/ovl/st08/walkers_and_painter.c:599 | 1 | yes |
| st09 | Stg_obj_init_links | src/ovl/st09/stage_entry_and_linked_chaser.c:523 | 1 | no |
| st09 | func_801035F4 | src/ovl/st09/stage_entry_and_linked_chaser.c:1769 | 1 | no |
| st09 | func_80105870 | src/ovl/st09/ground_attacker.c:986 | 1 | yes |
| st09 | func_80107334 | src/ovl/st09/kind_actors.c:873 | 1 | no |
| st09 | func_80107D28 | src/ovl/st09/kind_actors.c:1122 | 1 | no |
| st09 | func_80109FA0 | src/ovl/st09/kind_actors.c:2105 | 1 | no |
| st09 | func_8010FD88 | src/ovl/st09/ground_objects.c:3286 | 1 | no |
| st0a | func_80101DF4 | src/ovl/st0a/woods_scenes_and_hopper.c:1105 | 1 | no |
| st0a | func_80102E8C | src/ovl/st0a/woods_scenes_and_hopper.c:1635 | 1 | no |
| st0a | func_80102F58 | src/ovl/st0a/woods_scenes_and_hopper.c:1660 | 1 | no |
| st0a | func_80103098 | src/ovl/st0a/woods_scenes_and_hopper.c:1698 | 1 | no |
| st0a | func_801038EC | src/ovl/st0a/near_actors.c:472 | 1 | no |
| st0a | func_80104030 | src/ovl/st0a/near_actors.c:767 | 1 | no |
| st0a | Stg_near_actor_init | src/ovl/st0a/near_actors.c:1106 | 1 | no |
| st0a | func_80107428 | src/ovl/st0a/near_actors.c:2458 | 1 | no |
| st0a | func_80107700 | src/ovl/st0a/near_actors.c:2529 | 1 | no |
| st0a | func_801094F8 | src/ovl/st0a/woods_boss.c:712 | 1 | no |
| st0a | func_8010B938 | src/ovl/st0a/woods_boss.c:1820 | 1 | no |
| st0a | func_8010BCC0 | src/ovl/st0a/woods_boss.c:1953 | 1 | no |
| st0a | func_8010BECC | src/ovl/st0a/woods_boss.c:2021 | 1 | yes |
| st0a | func_8010F1F0 | src/ovl/st0a/shots_and_particles.c:312 | 1 | no |
| st0a | func_8010F774 | src/ovl/st0a/shots_and_particles.c:471 | 1 | no |
| st0b | func_80102F98 | src/ovl/st0b/scene_and_near_actors.c:1162 | 1 | no |
| st0b | func_801030BC | src/ovl/st0b/scene_and_near_actors.c:1199 | 1 | no |
| st0b | func_801035D0 | src/ovl/st0b/scene_and_near_actors.c:1366 | 1 | no |
| st0b | func_80103DE0 | src/ovl/st0b/scene_and_near_actors.c:1627 | 1 | no |
| st0b | func_80103FC4 | src/ovl/st0b/scene_and_near_actors.c:1686 | 1 | no |
| st0b | func_801045F8 | src/ovl/st0b/scene_and_near_actors.c:1986 | 1 | no |
| st0b | func_80107130 | src/ovl/st0b/scene_and_near_actors.c:3322 | 1 | no |
| st0b | Stg_near_actor_init | src/ovl/st0b/scene_and_near_actors.c:3429 | 1 | no |
| st0b | func_8010AE94 | src/ovl/st0b/effects_and_shots.c:707 | 1 | no |
| st0b | func_8010B118 | src/ovl/st0b/effects_and_shots.c:775 | 2 | no |
| st0b | func_8010B3F4 | src/ovl/st0b/effects_and_shots.c:849 | 1 | no |
| st0b | func_8010B6D8 | src/ovl/st0b/effects_and_shots.c:970 | 1 | no |
| st0b | func_8010CC94 | src/ovl/st0b/effects_and_shots.c:1722 | 1 | no |
| st0b | func_8010D118 | src/ovl/st0b/effects_and_shots.c:1884 | 1 | no |
| st0b | func_8010E574 | src/ovl/st0b/effects_and_shots.c:2506 | 1 | no |
| st0c | func_80101D04 | src/ovl/st0c/subgate_scene_and_near_actors.c:948 | 1 | no |
| st0c | Stg_near_actor_init | src/ovl/st0c/subgate_scene_and_near_actors.c:1492 | 1 | no |
| st0c | func_80105794 | src/ovl/st0c/subgate_scene_and_near_actors.c:2759 | 1 | no |
| st0c | func_80106478 | src/ovl/st0c/turning_and_leashed_actors.c:475 | 1 | no |
| st0c | func_801088B8 | src/ovl/st0c/turning_and_leashed_actors.c:1599 | 1 | no |
| st0d | func_80102168 | src/ovl/st0d/boat_shop_scenes.c:1243 | 1 | no |
| st0d | func_80102B14 | src/ovl/st0d/boat_shop_scenes.c:1586 | 1 | no |
| st0d | func_80103474 | src/ovl/st0d/boat_shop_scenes.c:1933 | 1 | no |
| st0d | func_8010390C | src/ovl/st0d/boat_shop_scenes.c:2086 | 1 | no |
| st0d | Stg_near_actor_init | src/ovl/st0d/near_actors_and_awards.c:473 | 1 | no |
| st0d | func_80107EF8 | src/ovl/st0d/near_actors_and_awards.c:1854 | 1 | no |
| st0d | func_8010964C | src/ovl/st0d/near_actors_and_awards.c:2635 | 1 | no |
| st0d | func_80109834 * | src/ovl/st0d/near_actors_and_awards.c:2683 | 1 | no |
| st0d | func_80109944 | src/ovl/st0d/near_actors_and_awards.c:2720 | 1 | no |
| st0e | func_801012F0 | src/ovl/st0e/stage_entry_and_cutscene.c:653 | 1 | no |
| st0e | func_80102104 | src/ovl/st0e/ruins_actors.c:498 | 1 | yes |
| st0f | Stg_near_actor_init | src/ovl/st0f/area_spawns_and_near_actors.c:644 | 1 | no |
| st0f | func_80103C28 | src/ovl/st0f/area_spawns_and_near_actors.c:2065 | 1 | no |
| st0f | func_801043CC | src/ovl/st0f/talk_npcs.c:335 | 1 | no |
| st10 | func_80101384 | src/ovl/st10/area_spawns_and_near_actors.c:625 | 1 | no |
| st10 | Stg_near_actor_init | src/ovl/st10/area_spawns_and_near_actors.c:1212 | 1 | no |
| st10 | func_80104D84 | src/ovl/st10/area_spawns_and_near_actors.c:2588 | 1 | no |
| st10 | func_801054B8 | src/ovl/st10/area_spawns_and_near_actors.c:2805 | 1 | no |
| st10 | func_8010619C | src/ovl/st10/npcs_and_shooters.c:625 | 1 | no |
| st10 | func_801085DC | src/ovl/st10/npcs_and_shooters.c:1740 | 1 | no |
| st11 | func_80100640 | src/ovl/st11/area_spawns_and_near_actors.c:233 | 1 | no |
| st11 | Stg_near_actor_init | src/ovl/st11/area_spawns_and_near_actors.c:831 | 1 | no |
| st11 | func_801040D0 | src/ovl/st11/area_spawns_and_near_actors.c:2247 | 1 | no |
| st11 | func_80104DB4 | src/ovl/st11/npcs_and_shooters.c:601 | 1 | no |
| st12 | Stg_near_actor_init | src/ovl/st12/near_actor_modes.c:236 | 1 | no |
| st12 | func_801045E4 | src/ovl/st12/near_actor_modes.c:1606 | 1 | no |
| st12 | func_80105308 | src/ovl/st12/npcs_and_leash_obj.c:568 | 1 | no |
| st13 | Stg_near_actor_init | src/ovl/st13/objects_and_actors.c:2325 | 1 | no |
| st13 | func_8010B9F0 | src/ovl/st13/objects_and_actors.c:3685 | 1 | no |
| st13 | func_801119CC | src/ovl/st13/walker.c:788 | 1 | no |
| st14 | func_80105FC4 | src/ovl/st14/stage_objects.c:2565 | 1 | no |
| st14 | func_801080F4 | src/ovl/st14/actor_attacks.c:835 | 1 | no |
| st14 | func_8010C70C | src/ovl/st14/interactive_and_patrol_actors.c:2537 | 1 | no |
| st14 | func_8010E800 | src/ovl/st14/boss_and_lake_group.c:1069 | 1 | no |
| st17 | func_80100828 * | src/ovl/st17/stage_entry_and_health_hits.c:177 | 1 | no |
| st17 | func_80100978 | src/ovl/st17/stage_entry_and_health_hits.c:207 | 1 | no |
| st17 | func_80100BD0 | src/ovl/st17/stage_entry_and_health_hits.c:273 | 1 | no |
| st17 | func_80100F10 | src/ovl/st17/actor_roll.c:60 | 1 | no |
| st17 | func_80101130 | src/ovl/st17/flyby_actors.c:60 | 1 | no |
| st17 | func_8010130C | src/ovl/st17/flyby_actors.c:112 | 1 | no |
| st17 | func_80101534 | src/ovl/st17/flyby_actors.c:183 | 1 | no |
| st17 | func_80102B28 | src/ovl/st17/spark_groups.c:434 | 2 | no |
| st17 | func_80102D3C | src/ovl/st17/air_battle_parts.c:67 | 2 | no |
| st17 | func_80103014 | src/ovl/st17/air_battle_parts.c:143 | 1 | no |
| st17 | func_801033E4 | src/ovl/st17/air_battle_parts.c:312 | 1 | no |
| st17 | func_80104F98 | src/ovl/st17/part_motion_particles.c:951 | 1 | no |
| st17 | func_801050C8 | src/ovl/st17/part_motion_particles.c:994 | 1 | no |
| st17 | func_80106B70 | src/ovl/st17/group_06_scripts.c:81 | 1 | no |
| st17 | func_8010702C | src/ovl/st17/scene_text_groups.c:78 | 1 | no |
| st17 | func_8010761C | src/ovl/st17/scene_text_groups.c:305 | 1 | no |
| st17 | func_801078F0 | src/ovl/st17/scene_text_groups.c:385 | 1 | no |
| st17 | func_80107C38 | src/ovl/st17/scene_text_groups.c:505 | 1 | no |
| st17 | func_80108040 | src/ovl/st17/scene_text_groups.c:642 | 1 | no |
| st17 | func_80108668 | src/ovl/st17/scene_text_groups.c:841 | 1 | no |
| st17 | func_80108864 | src/ovl/st17/scene_text_groups.c:892 | 1 | no |
| st17 | func_80108998 | src/ovl/st17/scene_text_groups.c:917 | 1 | no |
| st17 | func_80108B28 | src/ovl/st17/scene_text_groups.c:963 | 1 | no |
| st17 | func_80109334 | src/ovl/st17/orbit_actor.c:97 | 1 | no |
| st17 | func_80109A58 | src/ovl/st17/orbit_actor.c:368 | 1 | no |
| st17 | func_80109D18 | src/ovl/st17/orbit_actor.c:443 | 1 | no |
| st17 | func_8010C014 | src/ovl/st17/orbit_actor.c:1556 | 1 | no |
| st17 | func_8010C36C | src/ovl/st17/point_actors_shots.c:123 | 1 | no |
| st17 | func_8010C6DC | src/ovl/st17/point_actors_shots.c:217 | 1 | no |
| st17 | func_8010C994 | src/ovl/st17/point_actors_shots.c:333 | 1 | no |
| st17 | func_8010F23C | src/ovl/st17/point_actors_shots.c:1883 | 1 | no |
| st17 | func_8010F41C | src/ovl/st17/point_actors_shots.c:1924 | 1 | no |
| st17 | func_8010F7DC | src/ovl/st17/point_actors_shots.c:2068 | 1 | no |
| st19 | Stg_near_actor_init | src/ovl/st19/near_actors_and_gun_foes.c:434 | 1 | no |
| st19 | func_801039B8 | src/ovl/st19/near_actors_and_gun_foes.c:1799 | 1 | no |
| st19 | func_8010522C | src/ovl/st19/near_actors_and_gun_foes.c:2538 | 1 | no |
| st19 | func_8010556C | src/ovl/st19/near_actors_and_gun_foes.c:2659 | 1 | no |
| st19 | func_801074A4 | src/ovl/st19/near_actors_and_gun_foes.c:3575 | 1 | no |
| st19 | func_80107724 | src/ovl/st19/near_actors_and_gun_foes.c:3675 | 1 | no |
| st19 | func_80113134 | src/ovl/st19/script_actors.c:573 | 1 | no |
| st19 | func_801141F4 | src/ovl/st19/group_actors.c:468 | 1 | no |
| st19 | func_80114DAC | src/ovl/st19/group_actors.c:827 | 1 | no |
| st19 | func_801158C4 | src/ovl/st19/group_actors.c:1209 | 1 | no |
| st1a | func_801074DC | src/ovl/st1a/finale_scene.c:1203 | 1 | no |
| st1a | Stg_near_actor_init | src/ovl/st1a/near_actor_modes.c:799 | 1 | no |
| st1a | func_8010C1C8 | src/ovl/st1a/near_actor_modes.c:2101 | 1 | no |
| st1a | func_8010C3CC | src/ovl/st1a/near_actor_modes.c:2173 | 1 | no |
| st1a | func_8010CA38 | src/ovl/st1a/ground_actors.c:228 | 1 | no |
| st1a | func_8010FDE0 | src/ovl/st1a/ground_actors.c:2062 | 1 | no |
| st1a | func_80110090 | src/ovl/st1a/ground_actors.c:2137 | 1 | no |
| st1a | func_801115A0 | src/ovl/st1a/ground_actors.c:2826 | 1 | no |
| st1a | func_80111E44 | src/ovl/st1a/ground_actors.c:3112 | 1 | no |
| st1a | func_80112134 | src/ovl/st1a/ground_actors.c:3218 | 1 | no |
| st1a | func_8011277C | src/ovl/st1a/ground_actors.c:3372 | 1 | no |
| st1a | func_80112DF0 | src/ovl/st1a/ground_actors.c:3559 | 1 | no |
| st1a | func_801131DC | src/ovl/st1a/ground_actors.c:3710 | 1 | no |
| st1a | func_80113E04 | src/ovl/st1a/actor_chaser.c:312 | 1 | no |
| st1a | func_80114A7C | src/ovl/st1a/actor_chaser.c:743 | 1 | no |
| st1a | func_80114DD8 | src/ovl/st1a/actor_chaser.c:854 | 1 | no |
| st1a | func_80115A90 | src/ovl/st1a/actor_chaser.c:1258 | 1 | no |
| st1a | func_80117AB4 | src/ovl/st1a/actor_chaser.c:2326 | 1 | no |
| st1a | func_80118560 | src/ovl/st1a/foe_combat.c:321 | 1 | no |
| st1a | func_80119320 | src/ovl/st1a/foe_combat.c:851 | 1 | no |
| st1a | func_8011C620 | src/ovl/st1a/foe_combat.c:2387 | 1 | no |
| st1a | func_8011F3E0 | src/ovl/st1a/boss_and_shots.c:1469 | 1 | no |
| st1b | Stg_near_actor_init | src/ovl/st1b/near_actor_modes.c:152 | 1 | no |
| st1b | func_80104FE4 | src/ovl/st1b/near_actor_modes.c:1488 | 1 | no |
| st1b | func_80105108 | src/ovl/st1b/near_actor_modes.c:1523 | 1 | no |
| st1b | func_80105408 | src/ovl/st1b/near_actor_modes.c:1632 | 1 | no |
| st1b | func_8010603C | src/ovl/st1b/npcs_and_scene_anims.c:430 | 1 | no |
| st1b | func_80106228 | src/ovl/st1b/npcs_and_scene_anims.c:483 | 1 | no |
| st1b | func_801066F4 | src/ovl/st1b/npcs_and_scene_anims.c:608 | 1 | no |
| st1b | func_80106A54 | src/ovl/st1b/facing_dialogue.c:105 | 1 | no |
| st1b | func_8010706C | src/ovl/st1b/leash_obj.c:78 | 1 | no |
| st1b | func_80107334 | src/ovl/st1b/leash_obj.c:144 | 1 | no |
| st1b | func_80108AEC | src/ovl/st1b/walker_talk_actor.c:618 | 1 | no |
| st1b | func_80108E2C | src/ovl/st1b/walker_talk_actor.c:698 | 1 | no |
| st1b | func_80109748 | src/ovl/st1b/walker_talk_actor.c:966 | 1 | no |
| st1c | Stg_near_actor_init | src/ovl/st1c/museum.c:229 | 1 | no |
| st1c | func_80102E3C | src/ovl/st1c/museum.c:1578 | 1 | no |
| st1d | func_80100720 | src/ovl/st1d/stage_entry_and_path_actor.c:198 | 1 | no |
| st1d | Stg_obj_init_links | src/ovl/st1d/stage_entry_and_path_actor.c:1568 | 1 | no |
| st1d | func_80105724 | src/ovl/st1d/linked_obj.c:1185 | 1 | no |
| st1d | func_80107AF0 | src/ovl/st1d/patrol_actors.c:898 | 1 | no |
| st1d | func_8010ADCC | src/ovl/st1d/gunner_and_patrol.c:319 | 1 | no |
| st1d | func_8010B988 | src/ovl/st1d/gunner_and_patrol.c:670 | 1 | no |
| st1d | func_8010CDE4 | src/ovl/st1d/gunner_and_patrol.c:1353 | 1 | no |
| st1d | func_8011309C | src/ovl/st1d/street_messages.c:180 | 1 | no |
| support | func_801D8704 * | src/ovl/support/support_screen.c:273 | 1 | no |

## Cast word accesses at other offsets (report only: 133 offsets, 2584 sites: 1816 stores, 768 reads, 984 functions)

A lexical census with the D14 operand parser over the matching text of every PS1 source: the member form `*(u32 *)&x->fNNN` (offset NNN of x's own record type) and the byte form
`*(u32 *)((u8 *)x + K...)` (constant total K; 0x0 = no added term). It does not check record types, so many sites are honest u32 fields reached through a byte offset; it is a map for future
rulings, not a list of devices. The same census at +0x15C gives 253 sites, the D14 figure. The r1 census (old regex) gave 135 offsets, 1813 stores, 798 reads, 981 functions:
the bounded operand moves sites the old regex pinned on the wrong offset and adds the nested-parenthesis forms.

| offset | sites | stores | reads | functions | three examples |
|---|---|---|---|---|---|
| 0x44 | 214 | 124 | 90 | 195 | ovl/st00/text_801010C4.c:950 func_80102410 (store); ovl/st00/text_8010A9C8.c:2739 func_8010F9F4 (read); ovl/st00/text_80111718.c:1175 func_80112C70 (store) |
| 0x48 | 172 | 152 | 20 | 148 | ovl/st00/text_801010C4.c:951 func_80102410 (store); ovl/st02/text.c:1318 func_80102080 (store); ovl/st02/text.c:1415 func_80102394 (store) |
| 0xC | 169 | 135 | 34 | 139 | ovl/st00/text_80106B10.c:329 func_80106B10 (store); ovl/st00/text_80106B10.c:655 func_801074F0 (store); ovl/st00/text_80111718.c:1427 func_801132BC (store) |
| 0x18 | 152 | 142 | 10 | 134 | ovl/st00/text_80111718.c:405 func_80111718 (store); ovl/st00/text_80111718.c:665 func_80111CD0 (read); ovl/st00/text_80111718.c:1854 func_80113F2C (store) |
| 0x64 | 98 | 97 | 1 | 86 | ovl/st00/text_801010C4.c:949 func_80102410 (store); ovl/st00/text_80106B10.c:820 func_801078B8 (store); ovl/st00/text_80106B10.c:2300 func_8010A844 (store) |
| 0x24 | 93 | 66 | 27 | 81 | ovl/st00/text_80102C9C.c:857 func_80104078 (read); ovl/st01/text.c:160 func_801002E4 (read); ovl/st02/text.c:514 func_80100A28 (read) |
| 0xBC | 85 | 58 | 27 | 60 | ovl/shl_08/text.c:84 func_800D8854 (read); ovl/shl_08/text.c:136 func_800D8AE0 (read); ovl/shl_09/text.c:44 func_800D8884 (store) |
| 0x38 | 79 | 45 | 34 | 66 | ovl/shl_02/text.c:147 func_800D8C4C (store); ovl/shl_0a/text.c:124 func_800D8A88 (store); ovl/st00/text_8010A9C8.c:2557 func_8010F47C (store) |
| 0x20 | 75 | 65 | 10 | 65 | ovl/st00/text_80102C9C.c:847 func_80104078 (read); ovl/st00/text_80102C9C.c:854 func_80104078 (read); ovl/st03/text_80111524.c:1159 func_80112FF4 (store) |
| 0x1C | 73 | 65 | 8 | 65 | ovl/st00/text_80102C9C.c:856 func_80104078 (read); ovl/st03/text_80111524.c:1156 func_80112FF4 (store); ovl/st03/text_80111524.c:1201 func_80113188 (store) |
| 0x28 | 71 | 63 | 8 | 63 | ovl/st03/text_80111524.c:1160 func_80112FF4 (store); ovl/st03/text_80111524.c:1205 func_80113188 (store); ovl/st03/text_80111524.c:1250 func_801132F8 (store) |
| 0x350 | 71 | 46 | 25 | 57 | ovl/st03/text_801048E0.c:488 func_80105360 (store); ovl/st03/text_8010B444.c:467 func_8010BA38 (store); ovl/st03/text_8010E198.c:439 func_8010E720 (store) |
| 0x35C | 68 | 23 | 45 | 56 | ovl/st00/text_801053B8.c:428 func_80105974 (read); ovl/st03/text_801048E0.c:489 func_80105360 (store); ovl/st03/text_801048E0.c:1139 func_801065F8 (read) |
| 0x34 | 64 | 55 | 9 | 57 | ovl/st00/text_8010A9C8.c:2556 func_8010F47C (store); ovl/st00/text_80111718.c:3880 func_80117D80 (store); ovl/st02/text_80103D8C.c:747 func_80104AB8 (store) |
| 0x374 | 62 | 9 | 53 | 11 | ovl/st00/text_80102C9C.c:841 func_80104078 (store); ovl/st00/text_80102C9C.c:843 func_80104078 (read); ovl/st00/text_80102C9C.c:845 func_80104078 (read) |
| 0x10 | 61 | 7 | 54 | 14 | ovl/st00/text_80106B10.c:656 func_801074F0 (store); ovl/st05/text_8012AB24.c:1062 func_8012B0B4 (store); ovl/st0b/text_80116A88.c:1445 func_801185D4 (store) |
| 0x354 | 55 | 28 | 27 | 33 | ovl/st03/text_8010B444.c:468 func_8010BA38 (store); ovl/st03/text_8010E198.c:591 func_8010EAB4 (store); ovl/st05/text_80110214.c:787 func_80110C64 (store) |
| 0x3C | 48 | 33 | 15 | 44 | ovl/shl_02/text.c:148 func_800D8C4C (store); ovl/shl_0a/text.c:125 func_800D8A88 (store); ovl/st00/text_8010A9C8.c:2558 func_8010F47C (store) |
| 0x30 | 47 | 41 | 6 | 40 | ovl/st02/text.c:589 func_80100C90 (read); ovl/st02/text.c:771 func_80101154 (read); ovl/st02/text.c:957 func_801015B0 (read) |
| 0x4C | 47 | 36 | 11 | 27 | ovl/st02/text.c:1319 func_80102080 (store); ovl/st02/text.c:1416 func_80102394 (store); ovl/st02/text.c:1445 func_801023F4 (store) |
| 0x2C | 44 | 42 | 2 | 37 | ovl/st03/text_80111524.c:1253 func_801132F8 (store); ovl/st04/text_801094D8.c:273 func_801094D8 (store); ovl/st04/text_801094D8.c:335 func_8010967C (store) |
| 0x74 | 44 | 44 | 0 | 44 | ovl/st00/text_8010A9C8.c:2955 func_80110244 (store); ovl/st03/text_8010B444.c:338 func_8010B6D0 (store); ovl/st03/text_8010EC54.c:1123 func_801105B8 (store) |
| 0x8 | 42 | 35 | 7 | 38 | main/stage_sounds.c:152 func_8001F3C8 (store); main/collide_moji_hud.c:225 func_80048A40 (store); ovl/st00/text.c:192 Stg_entry_setup (store) |
| 0x14 | 42 | 18 | 24 | 39 | ovl/st00/text_80102C9C.c:1099 func_80104864 (store); ovl/st00/text_801053B8.c:492 func_80105974 (read); ovl/st00/text_801053B8.c:727 func_801062EC (store) |
| 0x4 | 41 | 39 | 2 | 41 | ovl/st00/text_801010C4.c:553 func_8010190C (read); ovl/st00/text_801010C4.c:818 func_80102018 (read); ovl/st00/text_80106B10.c:653 func_801074F0 (store) |
| 0x368 | 33 | 11 | 22 | 22 | ovl/st09/text.c:535 Stg_obj_init_links (store); ovl/st09/text.c:537 Stg_obj_init_links (read); ovl/st09/text.c:940 func_80101EA8 (read) |
| 0xC8 | 29 | 28 | 1 | 29 | ovl/shl_02/text.c:42 Shl_initialize_aimed_shot (store); ovl/shl_03/text.c:50 func_800D8854 (store); ovl/shl_04/text.c:123 func_800D89F8 (store) |
| 0xDC | 25 | 17 | 8 | 17 | ovl/st03/text_8010EC54.c:1500 func_801111A4 (store); ovl/st03/text_8010EC54.c:1525 func_8011121C (read); ovl/st03/text_8010EC54.c:1527 func_8011121C (store) |
| 0x378 | 25 | 9 | 16 | 22 | ovl/st09/text_801059D4.c:765 func_80106FCC (read); ovl/st09/text_801059D4.c:930 func_8010779C (read); ovl/st09/text_8010A13C.c:1973 func_8010D838 (store) |
| 0xE0 | 24 | 16 | 8 | 16 | ovl/st03/text_8010EC54.c:1501 func_801111A4 (store); ovl/st03/text_8010EC54.c:1525 func_8011121C (store); ovl/st03/text_8010EC54.c:1528 func_8011121C (read) |
| 0xA4 | 22 | 20 | 2 | 18 | ovl/st05/text.c:1394 func_80102AA8 (store); ovl/st05/text.c:1464 func_80102BDC (store); ovl/st05/text.c:1496 func_80102BDC (read) |
| 0x37C | 19 | 15 | 4 | 15 | ovl/st03/text_801048E0.c:492 func_80105360 (store); ovl/st03/text_801048E0.c:893 func_80105F14 (store); ovl/st03/text_801048E0.c:896 func_80105F14 (store) |
| 0x380 | 19 | 13 | 6 | 17 | ovl/st03/text_801048E0.c:653 func_80105900 (read); ovl/st05/text_801060D4.c:1420 func_80108590 (read); ovl/st09/text.c:766 func_801017F0 (store) |
| 0x320 | 14 | 1 | 13 | 13 | ovl/st00/text_80106B10.c:624 func_80107488 (read); ovl/st09/text_8010A13C.c:426 func_8010AAB4 (read); ovl/st0a/text_80108794.c:1411 func_8010AAD8 (read) |
| 0x36C | 14 | 8 | 6 | 14 | ovl/st05/text_8010AECC.c:701 func_8010BBFC (store); ovl/st05/text_80111F80.c:506 func_80112230 (read); ovl/st05/text_80111F80.c:578 func_80112444 (read) |
| 0x58 | 13 | 13 | 0 | 13 | ovl/st00/text_8010A9C8.c:2952 func_80110244 (store); ovl/st03/text_8010EC54.c:1118 func_801105B8 (store); ovl/st05/text_8011A194.c:5106 func_80122A9C (store) |
| 0x360 | 13 | 11 | 2 | 13 | ovl/st03/text_801048E0.c:490 func_80105360 (store); ovl/st05/text_801060D4.c:1256 func_80107FF0 (store); ovl/st05/text_801060D4.c:2685 func_8010A860 (store) |
| 0x54 | 12 | 11 | 1 | 12 | ovl/st00/text_8010A9C8.c:2951 func_80110244 (store); ovl/st03/text_8010EC54.c:1117 func_801105B8 (store); ovl/st05/text_8011A194.c:5105 func_80122A9C (store) |
| 0x364 | 11 | 2 | 9 | 4 | ovl/st06/text_8010FF90.c:476 func_80110CFC (store); ovl/st06/text_8011146C.c:52 func_8011146C (read); ovl/st06/text_8011146C.c:53 func_8011146C (read) |
| 0x80 | 10 | 0 | 10 | 4 | ovl/st00/text_80102C9C.c:702 func_80103B58 (read); ovl/st00/text_80102C9C.c:731 func_80103B58 (read); ovl/st00/text_80102C9C.c:737 func_80103B58 (read) |
| 0xFC | 10 | 10 | 0 | 10 | ovl/st00/text_8010A9C8.c:2965 func_80110244 (store); ovl/st05/text_8011A194.c:6222 func_80124CAC (store); ovl/st09/text_80111650.c:1516 func_80114400 (store) |
| 0x328 | 10 | 6 | 4 | 6 | ovl/st06/text_8010FF90.c:177 func_80110498 (read); ovl/st06/text_80117290.c:1060 func_80119514 (store); ovl/st06/text_80117290.c:1062 func_80119514 (store) |
| 0x358 | 10 | 7 | 3 | 10 | ovl/st03/text_8010E198.c:592 func_8010EAB4 (store); ovl/st09/text_8010A13C.c:2047 func_8010DC7C (read); ovl/st0e/text_8010148C.c:1935 func_80104DF8 (store) |
| 0x50 | 9 | 1 | 8 | 8 | ovl/st12/text.c:378 func_80100BF8 (read); ovl/st12/text.c:394 func_80100C7C (read); ovl/st14/text_80108290.c:2560 func_8010C70C (store) |
| 0x330 | 9 | 6 | 3 | 8 | ovl/st06/text_8010EE38.c:190 func_8010F35C (read); ovl/st06/text_8010FF90.c:469 func_80110CFC (store); ovl/st09/text.c:526 Stg_obj_init_links (store) |
| 0x370 | 9 | 5 | 4 | 9 | ovl/st09/text.c:537 Stg_obj_init_links (store); ovl/st09/text.c:942 func_80101EA8 (read); ovl/st0e/text_8010148C.c:1939 func_80104DF8 (store) |
| 0x510 | 9 | 7 | 2 | 9 | ovl/st05/text_8011A194.c:3028 Stg_init_animation_block (store); ovl/st13/text.c:413 func_80100BAC (store); ovl/st13/text.c:537 func_80100FA4 (read) |
| 0x40 | 8 | 4 | 4 | 7 | ovl/st05/text_8011A194.c:1867 func_8011C5D8 (read); ovl/st09/text_8010A13C.c:518 func_8010AD14 (store); ovl/st12/text.c:280 func_80100910 (read) |
| 0xD0 | 8 | 1 | 7 | 8 | ovl/st03/text_80111524.c:497 func_80111ABC (read); ovl/st05/text_8011A194.c:5825 func_80123FB8 (read); ovl/st08/text_8010B248.c:496 func_8010B7E0 (read) |
| 0xD4 | 8 | 0 | 8 | 8 | ovl/shl_08/text.c:245 func_800D8F98 (read); ovl/st03/text_80111524.c:500 func_80111ABC (read); ovl/st05/text_8011A194.c:5828 func_80123FB8 (read) |
| 0xD8 | 8 | 0 | 8 | 8 | ovl/st03/text_80111524.c:503 func_80111ABC (read); ovl/st05/text_8011A194.c:5831 func_80123FB8 (read); ovl/st06/text_8011FE3C.c:221 func_801203D4 (read) |
| 0x9C | 7 | 5 | 2 | 5 | ovl/st03/text_801048E0.c:1104 func_80106508 (store); ovl/st05/text_801060D4.c:1864 func_80109198 (store); ovl/st0a/text_8010F1F0.c:2042 func_80112D24 (read) |
| 0xCC | 7 | 0 | 7 | 7 | ovl/st03/text_80111524.c:494 func_80111ABC (read); ovl/st05/text_8011A194.c:5822 func_80123FB8 (read); ovl/st08/text_8010B248.c:493 func_8010B7E0 (read) |
| 0x30C | 7 | 7 | 0 | 7 | ovl/st00/text_801053B8.c:942 func_80106974 (store); ovl/st09/text_801059D4.c:2122 func_80109FA0 (store); ovl/st0e/text.c:670 func_801012F0 (store) |
| 0x56 | 6 | 3 | 3 | 1 | ovl/support/text.c:812 func_801D9794 (store); ovl/support/text.c:813 func_801D9794 (read); ovl/support/text.c:814 func_801D9794 (store) |
| 0xEC | 6 | 2 | 4 | 6 | ovl/st09/text_80115014.c:524 func_80115DB4 (store); ovl/st09/text_80115014.c:930 func_80116968 (read); ovl/st09/text_80115014.c:953 func_80116A30 (read) |
| 0x520 | 6 | 3 | 3 | 5 | ovl/st05/text_8011A194.c:1042 func_8011AFA0 (read); ovl/st05/text_8011A194.c:2376 func_8011D6F8 (read); ovl/st05/text_8011A194.c:2619 func_8011DE74 (store) |
| 0xB8 | 5 | 0 | 5 | 5 | main/collide_moji_hud.c:5350 Moji_draw_96_choice_cursor (read); main/collide_moji_hud.c:5890 Moji_draw_AD_choice_toggle_cursor (read); main/collide_moji_hud.c:6263 Moji_draw_B7_scroll_choice_cursor (read) |
| 0x158 | 5 | 5 | 0 | 5 | ovl/st00/text_80106B10.c:2304 func_8010A844 (store); ovl/st08/text_80102498.c:1929 func_80105C2C (store); ovl/st13/text_80110A10.c:787 func_801119CC (store) |
| 0x5C | 4 | 0 | 4 | 4 | ovl/st0a/text_80108794.c:1411 func_8010AAD8 (read); ovl/st0c/text_80105868.c:1181 func_80107A58 (read); ovl/st10/text_8010558C.c:1332 func_8010777C (read) |
| 0x88 | 4 | 0 | 4 | 2 | ovl/st0e/text.c:597 func_801010D8 (read); ovl/st0e/text.c:609 func_801010D8 (read); ovl/st14/text_8010CB98.c:1025 func_8010E5DC (read) |
| 0x100 | 4 | 4 | 0 | 4 | ovl/st05/text_8011A194.c:6221 func_80124CAC (store); ovl/st0e/text_8010148C.c:3260 func_8010766C (store); ovl/st14/text_8010CB98.c:2795 func_80111B00 (store) |
| 0x2F0 | 4 | 4 | 0 | 4 | ovl/st0a/text_80108794.c:660 func_80109448 (store); ovl/st0c/text_80105868.c:421 func_801063C8 (store); ovl/st10/text_8010558C.c:572 func_801060EC (store) |
| 0x32C | 4 | 4 | 0 | 4 | ovl/st09/text.c:525 Stg_obj_init_links (store); ovl/st0a/text_80103168.c:775 func_80104030 (store); ovl/st19/text.c:3456 func_80107090 (store) |
| 0x34C | 4 | 4 | 0 | 4 | ovl/st03/text_8010A5D0.c:224 func_8010A5D0 (store); ovl/st03/text_8010CD68.c:409 func_8010D130 (store); ovl/st04/text_801061D8.c:450 func_801067A8 (store) |
| 0x430 | 4 | 4 | 0 | 4 | ovl/st0b/text_80116A88.c:1489 func_80118758 (store); ovl/st0b/text_80116A88.c:1509 func_801187D4 (store); ovl/st0c/text.c:619 func_801013C0 (store) |
| 0x4F4 | 4 | 2 | 2 | 4 | ovl/st00/text_8010A9C8.c:1109 func_8010C35C (read); ovl/st13/text.c:410 func_80100BAC (store); ovl/st13/text_80111B50.c:1143 func_801134E4 (read) |
| 0x500 | 4 | 4 | 0 | 4 | ovl/st13/text.c:411 func_80100BAC (store); ovl/st13/text.c:534 func_80100FA4 (store); ovl/st1a/text_80113460.c:1680 func_80116780 (store) |
| 0x0 | 3 | 3 | 0 | 3 | ovl/st14/text_8010CB98.c:2800 func_80111B00 (store); ovl/st1a/text_8010C530.c:3142 func_80111F40 (store); ovl/st1a/text_80113460.c:2257 func_80117910 (store) |
| 0xA0 | 3 | 3 | 0 | 3 | ovl/st03/text_801048E0.c:1106 func_80106508 (store); ovl/st05/text_801060D4.c:1866 func_80109198 (store); ovl/st14/text_8010CB98.c:2791 func_80111B00 (store) |
| 0x31C | 3 | 1 | 2 | 3 | ovl/st05/text_80113E6C.c:1535 func_80116254 (read); ovl/st05/text_80113E6C.c:1576 func_80116380 (read); ovl/st19/text.c:3454 func_80107090 (store) |
| 0x334 | 3 | 2 | 1 | 3 | ovl/st06/text_8010EE38.c:191 func_8010F35C (read); ovl/st06/text_8010FF90.c:470 func_80110CFC (store); ovl/st14/text_80108290.c:2540 func_8010C70C (store) |
| 0x384 | 3 | 1 | 2 | 3 | ovl/st09/text_80103E80.c:989 func_80105870 (store); ovl/st09/text_801059D4.c:936 func_8010779C (read); ovl/st1d/text_80105FB0.c:952 func_80107F58 (read) |
| 0x42C | 3 | 3 | 0 | 3 | ovl/st0e/text_80109094.c:819 func_8010A798 (store); ovl/st13/text_80104F90.c:844 func_80106408 (store); ovl/st14/text_801011D4.c:891 func_801028D8 (store) |
| 0x450 | 3 | 0 | 3 | 2 | ovl/st0b/text_80101270.c:2358 func_801053B0 (read); ovl/st0b/text_80101270.c:3137 func_80106A70 (read); ovl/st0b/text_80101270.c:3139 func_80106A70 (read) |
| 0x458 | 3 | 2 | 1 | 3 | ovl/st06/text_80116DD4.c:116 func_8011710C (store); ovl/st06/text_80116DD4.c:144 func_80117160 (store); ovl/st1a/text_80117BCC.c:2283 func_8011C260 (read) |
| 0x4A0 | 3 | 3 | 0 | 3 | ovl/st06/text_80116DD4.c:117 func_8011710C (store); ovl/st06/text_80116DD4.c:147 func_80117160 (store); ovl/st0a/text_80108794.c:1997 func_8010BE60 (store) |
| 0x4F0 | 3 | 1 | 2 | 3 | ovl/st13/text.c:409 func_80100BAC (store); ovl/st13/text.c:599 func_80101174 (read); ovl/st13/text.c:733 func_8010150C (read) |
| 0x504 | 3 | 3 | 0 | 3 | ovl/st05/text_8011A194.c:3025 Stg_init_animation_block (store); ovl/st13/text.c:412 func_80100BAC (store); ovl/st1a/text_80113460.c:1681 func_80116780 (store) |
| 0x524 | 3 | 2 | 1 | 3 | ovl/st05/text_8011A194.c:2570 func_8011DDF8 (read); ovl/st05/text_8011A194.c:2623 func_8011DE74 (store); ovl/st05/text_8011A194.c:2742 func_8011E334 (store) |
| 0x560 | 3 | 2 | 1 | 2 | ovl/st14/text_8010CB98.c:1327 func_8010EE98 (read); ovl/st14/text_8010CB98.c:1496 func_8010F424 (store); ovl/st14/text_8010CB98.c:1499 func_8010F424 (store) |
| 0x70 | 2 | 2 | 0 | 2 | ovl/st03/text_80111524.c:698 func_80112098 (store); ovl/st0e/text_8010148C.c:3418 func_80107C94 (store) |
| 0x78 | 2 | 2 | 0 | 2 | ovl/st03/text_8010EC54.c:919 func_8010FF4C (store); ovl/st1a/text_8011C870.c:2357 func_80121028 (store) |
| 0xE8 | 2 | 0 | 2 | 2 | ovl/st09/text_80115014.c:608 func_801160BC (read); ovl/st13/text.c:1944 func_80103AFC (read) |
| 0x348 | 2 | 1 | 1 | 1 | ovl/st19/text.c:3134 func_801066C0 (store); ovl/st19/text.c:3137 func_801066C0 (read) |
| 0x388 | 2 | 1 | 1 | 2 | ovl/st19/text.c:3682 func_80107724 (store); ovl/st19/text_80107898.c:738 func_8010896C (read) |
| 0x4B0 | 2 | 2 | 0 | 2 | ovl/st06/text_80116DD4.c:118 func_8011710C (store); ovl/st06/text_80116DD4.c:149 func_80117160 (store) |
| 0x4CC | 2 | 1 | 1 | 2 | ovl/st06/text_80116DD4.c:157 func_80117160 (store); ovl/st06/text_80117290.c:50 func_80117290 (read) |
| 0x514 | 2 | 0 | 2 | 2 | ovl/st00/text_80106B10.c:981 func_80107F00 (read); ovl/st09/text_8010A13C.c:3450 func_801103D0 (read) |
| 0x518 | 2 | 0 | 2 | 2 | ovl/st00/text_80106B10.c:982 func_80107F00 (read); ovl/st09/text_8010A13C.c:3451 func_801103D0 (read) |
| 0x574 | 2 | 2 | 0 | 1 | ovl/st14/text_8010CB98.c:1588 func_8010F6C8 (store); ovl/st14/text_8010CB98.c:1602 func_8010F6C8 (store) |
| 0x60 | 1 | 1 | 0 | 1 | ovl/st08/text_801077AC.c:592 Stg_init_animated_object (store) |
| 0x8C | 1 | 1 | 0 | 1 | ovl/st14/text_8010CB98.c:2786 func_80111B00 (store) |
| 0x90 | 1 | 1 | 0 | 1 | ovl/st14/text_8010CB98.c:2787 func_80111B00 (store) |
| 0x94 | 1 | 1 | 0 | 1 | ovl/st14/text_8010CB98.c:2788 func_80111B00 (store) |
| 0x98 | 1 | 1 | 0 | 1 | ovl/st14/text_8010CB98.c:2789 func_80111B00 (store) |
| 0xA8 | 1 | 1 | 0 | 1 | ovl/st14/text_8010CB98.c:2793 func_80111B00 (store) |
| 0xAC | 1 | 1 | 0 | 1 | ovl/st0b/text_80101270.c:2009 func_801045F8 (store) |
| 0xB4 | 1 | 1 | 0 | 1 | ovl/st0b/text_80101270.c:2011 func_801045F8 (store) |
| 0xC0 | 1 | 1 | 0 | 1 | ovl/st03/text_80111524.c:703 func_80112098 (store) |
| 0xF8 | 1 | 1 | 0 | 1 | ovl/st14/text_8010CB98.c:2797 func_80111B00 (store) |
| 0x130 | 1 | 0 | 1 | 1 | ovl/st17/text_8010C36C.c:1276 func_8010DD10 (read) |
| 0x144 | 1 | 1 | 0 | 1 | ovl/st17/text_8010C36C.c:1793 func_8010EE0C (store) |
| 0x2C8 | 1 | 1 | 0 | 1 | ovl/st19/text.c:1813 func_801039B8 (store) |
| 0x2CC | 1 | 1 | 0 | 1 | ovl/st19/text.c:1814 func_801039B8 (store) |
| 0x2F4 | 1 | 1 | 0 | 1 | ovl/st19/text.c:2884 func_80105E30 (store) |
| 0x2F8 | 1 | 1 | 0 | 1 | ovl/st19/text.c:2885 func_80105E30 (store) |
| 0x2FC | 1 | 1 | 0 | 1 | ovl/st19/text.c:2886 func_80105E30 (store) |
| 0x308 | 1 | 1 | 0 | 1 | ovl/st17/text_8011552C.c:561 func_8011606C (store) |
| 0x310 | 1 | 0 | 1 | 1 | ovl/st19/text.c:2430 func_80104E94 (read) |
| 0x324 | 1 | 1 | 0 | 1 | ovl/st19/text.c:3455 func_80107090 (store) |
| 0x33C | 1 | 0 | 1 | 1 | ovl/st00/text_801010C4.c:1119 func_80102884 (read) |
| 0x38C | 1 | 1 | 0 | 1 | ovl/st19/text.c:3683 func_80107724 (store) |
| 0x398 | 1 | 1 | 0 | 1 | ovl/st0b/text_80101270.c:1891 func_80104598 (store) |
| 0x3AC | 1 | 1 | 0 | 1 | ovl/st0b/text_80101270.c:1892 func_80104598 (store) |
| 0x3E4 | 1 | 1 | 0 | 1 | ovl/st0b/text_80101270.c:2503 func_80105790 (store) |
| 0x3F0 | 1 | 1 | 0 | 1 | ovl/st0b/text_80101270.c:1893 func_80104598 (store) |
| 0x404 | 1 | 1 | 0 | 1 | ovl/st0b/text_80101270.c:1894 func_80104598 (store) |
| 0x418 | 1 | 1 | 0 | 1 | ovl/st0b/text_80101270.c:1890 func_80104598 (store) |
| 0x444 | 1 | 1 | 0 | 1 | ovl/st06/text_80116DD4.c:142 func_80117160 (store) |
| 0x448 | 1 | 1 | 0 | 1 | ovl/st06/text_80116DD4.c:143 func_80117160 (store) |
| 0x454 | 1 | 1 | 0 | 1 | ovl/st0a/text_80108794.c:1995 func_8010BE60 (store) |
| 0x45C | 1 | 1 | 0 | 1 | ovl/st06/text_80116DD4.c:145 func_80117160 (store) |
| 0x464 | 1 | 1 | 0 | 1 | ovl/st0b/text_80101270.c:1889 func_80104598 (store) |
| 0x4A4 | 1 | 1 | 0 | 1 | ovl/st06/text_80116DD4.c:148 func_80117160 (store) |
| 0x4B4 | 1 | 1 | 0 | 1 | ovl/st06/text_80116DD4.c:150 func_80117160 (store) |
| 0x4B8 | 1 | 1 | 0 | 1 | ovl/st06/text_80116DD4.c:151 func_80117160 (store) |
| 0x508 | 1 | 1 | 0 | 1 | ovl/st05/text_8011A194.c:3026 Stg_init_animation_block (store) |
| 0x50C | 1 | 1 | 0 | 1 | ovl/st05/text_8011A194.c:3027 Stg_init_animation_block (store) |
| 0x51C | 1 | 1 | 0 | 1 | ovl/st1a/text_80117BCC.c:2388 func_8011C620 (store) |
| 0x54C | 1 | 1 | 0 | 1 | ovl/st14/text_8010CB98.c:1466 func_8010F268 (store) |
| 0x550 | 1 | 1 | 0 | 1 | ovl/st14/text_8010CB98.c:1467 func_8010F268 (store) |
| 0x564 | 1 | 0 | 1 | 1 | ovl/st14/text_8010CB98.c:1405 func_8010F110 (read) |
