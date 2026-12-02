# Near-row retries, batch 2

All 13 rows remain FUNCTIONAL. Counts below are differing lines from this run. Full-unit comparisons enable NON_MATCHING. The local permuter also checked each function by itself in its normal unit. Neither an imported score nor a close full-unit result establishes a promotion.

| Unit and function | Best observed and stopping reason |
| --- | --- |
| st0a, st0c, st10 `Stg_track_player_pitch` | 5 lines in each copy (score 45, 456 B each). Keeping the pre-call pitch and masking it at use improved all three from 17. Reordering the two angle reads still left register differences. |
| st05 `St05_step_dash_to_point_face_player` | Normal unit starts 4 lines off. Full-unit start 27, local output 25 with a redundant one-shot loop around the turn calculation. A named turn direction and a declared-width yaw read did not close the gap. |
| st05 `Stg_init_support_choice_actor` | 16 lines with four scalar reads before the destination write (336/324 B). The sweep's 14-line direct aggregate copy loses the full snapshot on partial overlap [P5]. |
| st17 `St17_cursor_effect_start` | 2 lines (284/280 B) with the typed cursor used for initialization and effect slots. The emitter consumes its sixth argument. Dropping it to remove the extra stack store would break the call [M11]. |
| main `Start_bar_draw` | 5 lines (548 B) after moving the first quad's third UV store after the CLUT. Explicit packet links and moving independent field stores did not resolve the remaining scheduling differences. |
| st02 `Stg_scene_step_start` | Stopped at 25 differing lines in the best equivalent body, with a scoped CD argument. The sweep's 10-line body passes 255 unconditionally. The local 7-line body moves the assignment after a switch break. Both lose the overlay-dependent CD argument. |
| st1a `Stg_player_in_box` | 12 lines (104 B) with signed cell and origin locals and a 16-bit coordinate difference. Register choices and load order on the two axes still differ. |
| st03 `Stg_face_near_obj_step` | 8 lines in the sweep body, 188/192 B. Reading the state directly gave 16 lines. The preceding entry shares the leading delay-slot word. The entry layout remains unresolved [M41]. |
| st05 `Stg_landing_sequence_step` | 18 lines in the sweep output, 788/792 B. Moving the case-4 fixed-Z store before the state or fixed-X store gave 22 or more lines. The shared height update still differs. |
| st05 `Stg_spawn_player_orbit_shot` | Zero in the normal single-function preflight, 5 lines in the full unit. The exact form saves unscaled components and immediately reads them back for conversion without an established consumer [D10]. Direct fixed-point stores gave at least 24 lines. |
| st09 `Stg_slot_hit_reaction` | 1 line in both preflights. Passing the origin directly gave 23. The historical exact halfword reload still lacks a complete vector at +0x364 whose pad can be read by the callee [P5]. See [fnlstage4, P059](hard-m7-fnlstage4.md). |
| st0b `Stg_update_multi_part_actor` | 4 lines in the sweep output (score 20 in the full unit) and in the normal-unit preflight. A shared parts pointer for both effects and a local color stayed at 6 full-unit lines. Five of six overnight seeds had scores, best 30. |
| st1a `St1a_actor_init_with_owner` | 1 line (score 5, 76 B). Reloading the phase into a byte or word local after initialization preserved the owner dispatch. The phase load still uses the saved record pointer. |
