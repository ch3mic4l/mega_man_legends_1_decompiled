# Overlay FUNCTIONAL retries (m7-ovlretry1)

The pool starts at merge `242db2bc6`: every overlay FUNCTIONAL function (206 rows in `src/ovl/**`, `tools/functriage.py --measure`; 18 retried, 188 stay) checked against
the 11-19/11-20/11-21 rulings (pad fields, PC-macro edits, rename proof, ps1-split R1/R2, GTE 16-bit loads, byte pair) and the
allowed FAKEMATCH classes. Twelve functions (4,340 B) reached FAKEMATCH; the fix round (m7-ovlretry1fix) returned st1a `Stg_cutscene_player_track_step` (668 B) to FUNCTIONAL for an unreleased claim ("Ownership" below), so eleven (3,672 B) stay FAKEMATCH; no function reached plain MATCHING. Figures are
`tools/diff.py --nonmatching` lines and scores at the BASE text unless stated; sizes are original PS1 sizes. Dated 2026-11-22.

## Promoted

| Function | Size | Form |
| --- | ---: | --- |
| st0e, st09, st1d `Stg_chase_player_timed` | 3 x 268 B | FAKEMATCH(ps1-split, edited body): the st14 copy's form (4e9257e234); the tail pointer is the typed D7 R1 form (read before the first call of its only path; allowed 2026-11-11), so no D7 class (fix round). |
| st09, st1a `Stg_ground_check_flags` | 2 x 248 B | FAKEMATCH(ps1-split, D7, edited body): the st14 copy's form (697358b938). |
| st05, st06 `Stg_route_check_separation` | 2 x 572 B | FAKEMATCH(F1, edited body): the st08 body (b444ca014d). |
| st13 `Stg_actor_reaction_begin` | 180 B | FAKEMATCH(D7, edited body): the st09 copy's +0x348 reaction pointer. |
| st13 `Stg_start_hit_knockback` | 220 B | FAKEMATCH(D7, edited body): st09 func_80116104's motion member pointer. |
| st00 `Stg_step_launched_object_blink_out` | 660 B | FAKEMATCH(frame-pad, edited body): the st05 body (d90e3f5fa2) with st00's symbols. |
| st16 `Stg_switch_linked_records` | 168 B | FAKEMATCH(D7, carry-temp, edited body) in 309db89292: the BASE body with one edit, the local `t` retyped `u8` -> `u32` (formlint's plain form). |

## Retried, still FUNCTIONAL (2026-11-22)

| Function | Size | Result |
| --- | ---: | --- |
| st09 `Stg_jump_toward_player_step` | 836 B | 3 lines (score 65): the +0x14 address is formed early. Moving it before the call: 3 lines (210); F1 on it: 27 lines, 844 B; F1 on the call: 12 lines (375); F1 on the f58 store: 11 lines (945). |
| st00 `Stg_scaling_object_init` | 224 B | 6 lines (score 80), four of them symbol display; the target reads f08 above the f38.z / f0D / f40 stores (an early read above independent stores, refused 2026-11-04). |
| st1d `St1d_init_actor_and_child` | 512 B | MATCH only through `*(s8 *)&h->f0E = -1` (the plain u8 store: 11 lines, score 695); typing it needs f0E's signedness in StgRec (shared struct work, not a retry). The +0x422..+0x43C stores also go through raw views of `St1dFx3E0` pads. |
| st1d `Stg_actor_variant_init_alt` | 424 B | 9 lines, all relocation display; the byte store `+0x73` inside the f70 word cast and the raw +0x15C / +0x64 / +0x70 / +0x74 word casts remain (overlap view, R3). |
| st05 `St05_step_ground_wave` | 440 B | 1 display line; one local holds both the rcos result and an address, and the no-effect path reads address 0x24 (aborts on PC): not an allowed class. |
| st05 `St05_step_tossed_bounce` | 784 B | 12 lines (score 755), 796 B: the case-0 f46 read above the f4E / f0E stores (refused 2026-11-04). |
| st08 `Stg_update_bouncing_actor` | 420 B | 2 lines (score 305), 416 B: the target forms +0x348 after the rot2 copy and keeps it to the call. The D7 pointer at that point: 7 lines (score 330), 416 B. Farm permuter `rrrctdkg` (30 min, 154,590 iterations) on that base: best 100, only by moving the assignment back after the position updates (the swarm31 7-line form). |
| st0a `Stg_launch_from_third_point` | 260 B | 6 lines (score 30): the tail stores address the record through a0, not s0. F1 on the call: 9 lines (300); on the f24 store: 16 lines, 264 B; on the pos copy: 11 lines (570); the shifts before the copy: 38 lines. Farm permuter `rrz67tm8` (30 min, 163,498 iterations): nothing better than the start. The st0c, st10 and st11 copies share the diff. |
| st14 `St14_step_walk_and_turn` | 1,076 B | 4 lines (score 20): two mflo register choices. Three operand orders: 6 to 60 lines. Farm permuter `rs8hfpvr` reached 0 only by retyping `func_8002FEA4` as returning `volatile short` (a changed callee type, refused). |
| st0a `Stg_woods_boss_step_circle` | 1,092 B | 4 lines (score 420): the original passes the coordinate word `w3` as `func_8010E95C`'s unused pointer argument (retry33a); not an allowed class. |

## Found more work

- st14 and st1d `Stg_actor_variant_init` are FAKEMATCH(D7), but both bodies also read the descriptor byte 0xB above independent stores (`type_flags`, "loaded ahead of the stores"): the device refused on 2026-11-04 is not named in the marker. The st09, st0e and st13 copies stay FUNCTIONAL for that read.
- st1d `St1d_init_actor_and_child` needs f0E's signedness: the s8 view gives the match. Typing StgRec f0E is shared struct work.

## Ownership (fix round m7-ovlretry1fix, 2026-11-22)

Each promoted section was checked at its commit's parent (and again at the fix round's tips) against `docs/claims.md` on master and
on every open lane (farmhits, lane3, lane4, lane6, swfix, farmnode1), by address, function name and file, and against each lane's
unmerged hunks (merge base with master to lane tip) over the function's lines. No lane branch had an unmerged hunk in any of the
twelve sections, then or now. A claim counts as released only when its Servbot task is `done`, a master commit's subject names it and
no fix round of it is open (orchestrator 2026-11-22 03:08). The `stgsingle` naming claims are single-copy functions only.

| Section | Claim rows that name it (address, name, or file-wide) | Result |
| --- | --- | --- |
| st0e 80103710 | lane6 m7-rul111d by address (Servbot done, master afac259ad3, no fix round): released. farmhits stgsingle4/6/8/9 (open) name other addresses. | kept |
| st09 8010BED8 | swfix m7-rul111c by address (r1, r2 done, master c7a31f6510, no fix round): released; lane3 m7-retry8a and swfix m7-fakematch3 closed. farmhits d16a2s1 (done, 2dcf7f9a74) and retry25a (done, aaacfbcaa0) list other functions. | kept |
| st1d 8010E278 | swfix m7-rul111c names it as skipped (released, above). farmhits stgsingle1 (open) holds the linked-part and fade states, lane4 stgsingle5 8010B5D4 only: single-copy naming, this is a five-copy family. lane6 padb3 done (81f1d710d8). | kept |
| st09 8010DB84 | none | kept |
| st1a 8010DDAC | lane4 stgsingle2/3/5/10/11 and farmhits stgsingle1 (open) hold single-copy functions or named addresses; this is a three-copy family. lane6 h1hdr1 done (a9839d8141). | kept |
| st05 8012A16C | lane3, decomp and `3` rows closed; farmhits stgsingle rows (open) name other addresses; lane4 d16sweep3 (done, d328b47042) and swfix padb1 (done, 612c6b2c58) released. | kept |
| st06 8011A59C | lane3 and swfix rows closed; farmhits stgsingle rows (open) name other functions; lane6 padb3 released. | kept |
| st13 8010EC98 | swfix m7-fakematch1 by name (done, master 1cc0d5ab00; its fix round m7-fakematch2 done): released; lane3 stageasm18 closed; lane4 stgsingle3 (open) names four other functions; farmhits retry26a (done, d584fc31c0) and lane6 rul111e (done, 75f7807d57) released. | kept |
| st13 80103B44 | lane3 stageasm18 closed; lane4 stgsingle3/5/15 (open) name other addresses; lane4 d16sweep3 released. | kept |
| st00 8010F9F4 | decomp userpath23 and swfix fakematch3 closed; farmhits stgsingle14 (open) names other addresses. | kept |
| st16 80100A7C | farmhits m7-stageasm20 by address, row still `in progress`: Servbot r1 and r3 done (r2 failed), master 9ff1c608fc names it, no fix round; its FUNCTIONAL body came to master in 5c80185038 and was renamed there by m7-stgfn1 (4d45f31faf): a stale row, released. lane4 stgsingle3/10/15 (open) name other addresses. | kept |
| st1a 801066A0 | lane6 m7-matchsweep5 by address (done, master a20c8c0201, no fix round): released. lane4 m7-stgsingle2 (`st1a/text_80105278.c` single-copy Main Gate scene handlers, `in progress`): Servbot done, no master commit names it: unreleased, and the function is single-copy. | **reverted to FUNCTIONAL** (1ad9c158bd) |

## Triage of every overlay FUNCTIONAL row at BASE

| Function | Size | Measured at BASE | Triage | Result or reason |
| --- | ---: | --- | --- | --- |
| st16 `Stg_switch_linked_records` | 168 B | MATCH | retry | FAKEMATCH(D7, carry-temp, edited body): local `t` u8 -> u32 (309db89292) |
| st13 `Stg_actor_reaction_begin` | 180 B | 8 lines | retry | FAKEMATCH(D7): st09 form |
| st13 `Stg_start_hit_knockback` | 220 B | 21 lines | retry | FAKEMATCH(D7): st09 func_80116104 form |
| st00 `Stg_scaling_object_init` | 224 B | 6 lines | retry | stays 6 lines: f08 read above independent stores (refused 11-04) |
| st09 `Stg_ground_check_flags` | 248 B | 1 lines | retry | FAKEMATCH(ps1-split, D7): st14 form |
| st1a `Stg_ground_check_flags` | 248 B | 1 lines | retry | FAKEMATCH(ps1-split, D7): st14 form |
| st0a `Stg_launch_from_third_point` | 260 B | 6 lines | retry | stays 6 lines (score 30): four F1 variants 9-16 lines; farm permuter rrz67tm8 (30 min, 163,498 iterations) found nothing better |
| st09 `Stg_chase_player_timed` | 268 B | 4 lines | retry | FAKEMATCH(ps1-split): st14 form |
| st0e `Stg_chase_player_timed` | 268 B | MATCH | retry | FAKEMATCH(ps1-split): st14 form |
| st1d `Stg_chase_player_timed` | 268 B | 6 lines | retry | FAKEMATCH(ps1-split): st14 form |
| st08 `Stg_update_bouncing_actor` | 420 B | 3 lines | retry | stays 2 lines (416:420 B): the early tail pointer (D7) gave 7 lines (score 330); farm permuter rrrctdkg (30 min, 154,590 iterations) best 100, no zero |
| st1d `St1d_init_actor_and_child` | 512 B | MATCH | retry | stays: needs the s8 view of u8 f0E (plain: 11 lines); raw St1dFx3E0 pad views |
| st05 `Stg_route_check_separation` | 572 B | 25 lines | retry | FAKEMATCH(F1): st08 form |
| st06 `Stg_route_check_separation` | 572 B | 22 lines | retry | FAKEMATCH(F1): st08 form |
| st00 `Stg_step_launched_object_blink_out` | 660 B | 18 lines | retry | FAKEMATCH(frame-pad): st05 form |
| st1a `Stg_cutscene_player_track_step` | 668 B | 2 lines | retry | FAKEMATCH(F1) measured (diff.py MATCH), reverted to FUNCTIONAL: lane4 m7-stgsingle2 claim unreleased (fix round) |
| st09 `Stg_jump_toward_player_step` | 836 B | 3 lines | retry | stays 3 lines: early +0x14 address; four F1/move variants worse |
| st14 `St14_step_walk_and_turn` | 1076 B | 4 lines | retry | permuter 0 only by retyping func_8002FEA4 (volatile short return): refused; stays 4 lines |
| st03 `func_8010D3E4` | 28 B | 1 lines | stays | no ruling applies (codegen); codegen or untyped form at 1 lines |
| st14 `func_8010D9F8` | 56 B | 12 lines | stays | no ruling applies (refused-form:frame-sibling); codegen or untyped form at 12 lines |
| st13 `func_8010D9F8` | 60 B | 13 lines | stays | no ruling applies (refused-form:frame-sibling); codegen or untyped form at 13 lines |
| st1a `St1a_actor_init_with_owner` | 76 B | 1 lines | stays | a0/s0 reload choice; permuted before (retry34d, 443k iterations) |
| st17 `Stg_select_script_pair` | 100 B | 3 lines | stays | index -1 on a 26-word table (bound-overrun, framesib1) |
| st19 `Stg_select_script_pair` | 100 B | MATCH | stays | index -1 on a 26-word table (bound-overrun, framesib1) |
| st1a `Stg_player_in_box` | 104 B | 17 lines | stays | no ruling applies; codegen or untyped form at 17 lines |
| st14 `St14_spawn_crossing_fx` | 112 B | 27 lines | stays | no ruling applies; codegen or untyped form at 27 lines |
| st02 `Stg_init_sequence_actor_cd` | 132 B | 2 lines | stays | extra third call argument through a cast function type (open question m7-retry25d) |
| st00 `St00_place_at_actor_point` | 160 B | 1 lines | stays | R3 per ps1split1/ps1split2 |
| st03 `Stg_face_near_obj_step` | 192 B | 16 lines | stays | no ruling applies; codegen or untyped form at 16 lines |
| st0b `St0b_step_cued_jitter` | 200 B | MATCH | stays | alias-class cast (ps1split1, Small Q4) |
| st05 `St05_set_message_value_by_count` | 204 B | MATCH | stays | R3 per ps1split1/ps1split2 |
| st13 `Stg_chase_player_timed` | 208 B | 21 lines | stays | split boundary: 264 B body over a 208 B symbol (the tail is func_8010D9F8) |
| shl_09 `Shl09_spawn_forward_effect` | 244 B | MATCH | stays | local 16.16 union (refused 11-09; heldmatch1) |
| st0e `Stg_fx_spark_line` | 248 B | 64 lines | stays | no ruling applies; codegen or untyped form at 64 lines |
| st14 `Stg_fx_spark_line` | 248 B | 64 lines | stays | no ruling applies; codegen or untyped form at 64 lines |
| st1a `Stg_fx_spark_line` | 248 B | 64 lines | stays | no ruling applies; codegen or untyped form at 64 lines |
| st0e `Stg_title_controller_init` | 252 B | MATCH | stays | 24-entry extent (R3) |
| st14 `Stg_title_controller_init` | 252 B | 2 lines | stays | 24-entry extent (R3) |
| st1a `St1a_draw_packet_row` | 252 B | 44 lines | stays | no ruling applies; codegen or untyped form at 44 lines |
| st0c `Stg_launch_from_third_point` | 260 B | 7 lines | stays | no ruling applies; codegen or untyped form at 7 lines |
| st10 `Stg_launch_from_third_point` | 260 B | 7 lines | stays | no ruling applies; codegen or untyped form at 7 lines |
| st11 `Stg_launch_from_third_point` | 260 B | 6 lines | stays | no ruling applies; codegen or untyped form at 6 lines |
| st06 `Stg_linked_slot_create` | 276 B | MATCH | stays | narrow-copy device |
| st17 `St17_cursor_effect_start` | 280 B | 9 lines | stays | callee sixth argument unset at the site |
| st09 `Stg_actor_init` | 300 B | 25 lines | stays | no ruling applies (codegen); codegen or untyped form at 25 lines |
| st0e `St0e_step_hit_swing_decay` | 300 B | 34 lines | stays | no ruling applies; codegen or untyped form at 34 lines |
| st14 `Stg_actor_init` | 300 B | 24 lines | stays | no ruling applies (refused-form:carry-temp); codegen or untyped form at 24 lines |
| st1a `Stg_actor_init` | 300 B | 25 lines | stays | no ruling applies (codegen); codegen or untyped form at 25 lines |
| st1a `St1a_step_spinning_fade` | 300 B | 22 lines | stays | no ruling applies; codegen or untyped form at 22 lines |
| st05 `Stg_run_turn_countdown` | 304 B | MATCH | stays | D2 cancelling counts (heldmatch1) |
| st1d `Subcity_request_area_reentry` | 304 B | 19 lines | stays | no ruling applies; codegen or untyped form at 19 lines |
| st00 `Stg_step_sprite_sequences` | 312 B | 35 lines | stays | no ruling applies; codegen or untyped form at 35 lines |
| st00 `Stg_step_sprite_sequences_alt` | 312 B | 35 lines | stays | no ruling applies; codegen or untyped form at 35 lines |
| st0b `Stg_lake_trigger_row_reached` | 316 B | 7 lines | stays | goto/nested-if forms 30+ lines |
| st05 `Stg_init_support_choice_actor` | 324 B | 28 lines | stays | no ruling applies; codegen or untyped form at 28 lines |
| st1d `St1d_step_countdown_point_fx` | 340 B | 44 lines | stays | no ruling applies; codegen or untyped form at 44 lines |
| st07 `Stg_entry_setup` | 348 B | 9 lines | stays | bound-overrun |
| shl_0a `Shl_update_ballistic_shell` | 352 B | MATCH | stays | D12 arms plus held form (no change since rul rulings) |
| st09 `St09_init_ground_offset_actor` | 356 B | 6 lines | stays | 9 lines (sweep78); farm run without result |
| st1a `Stg_init_actor_record` | 356 B | 5 lines | stays | byte +0x73 inside the f70 word and raw word casts: overlap view (R3) |
| st1d `Stg_init_actor_record` | 356 B | 5 lines | stays | byte +0x73 inside the f70 word and raw word casts: overlap view (R3) |
| st00 `Stg_step_sequences_ab` | 360 B | 40 lines | stays | no ruling applies; codegen or untyped form at 40 lines |
| st02 `Stg_scene_phase_step` | 360 B | 10 lines | stays | no ruling applies; codegen or untyped form at 10 lines |
| st02 `Stg_step_sequences_ab` | 360 B | 46 lines | stays | no ruling applies; codegen or untyped form at 46 lines |
| st02 `Stg_step_sequences_cd` | 360 B | 46 lines | stays | no ruling applies; codegen or untyped form at 46 lines |
| st02 `St02_step_tumbling_arc_fx` | 368 B | MATCH | stays | D5/D6 pad with no same-overlay sibling (kept by lane3 11-20) |
| st05 `Stg_spawn_player_orbit_shot` | 368 B | 5 lines | stays | overlapping motion view and +0x442 accesses (heldmatch1) |
| st00 `Stg_tile_trigger_wait` | 372 B | 26 lines | stays | stack residue in the effect word (376 vs 372 B) |
| st05 `St05_test_gate_crossed` | 372 B | 49 lines | stays | no ruling applies; codegen or untyped form at 49 lines |
| st09 `Stg_tile_trigger_wait` | 372 B | 26 lines | stays | stack residue in the effect word (376 vs 372 B) |
| st0b `Stg_aim_state_start` | 372 B | 25 lines | stays | no ruling applies; codegen or untyped form at 25 lines |
| st0d `Stg_aim_state_start` | 372 B | 22 lines | stays | no ruling applies; codegen or untyped form at 22 lines |
| st09 `Stg_enemy_hit_step` | 384 B | 4 lines | stays | +0x348 pointer across the sub-record (heldmatch1) |
| st13 `Stg_enemy_hit_step` | 384 B | 4 lines | stays | +0x348 pointer across the sub-record (heldmatch1) |
| st1a `Stg_enemy_hit_step` | 384 B | 4 lines | stays | +0x348 pointer across the sub-record (heldmatch1) |
| st19 `St19_init_part_record` | 388 B | MATCH | stays | R3 per ps1split1/ps1split2 |
| st05 `Stg_track_place_record` | 396 B | 23 lines | stays | no ruling applies (codegen); codegen or untyped form at 23 lines |
| st06 `Stg_track_place_record` | 396 B | 66 lines | stays | no ruling applies (codegen); codegen or untyped form at 66 lines |
| st08 `Stg_track_place_record` | 396 B | 23 lines | stays | no ruling applies (codegen); codegen or untyped form at 23 lines |
| st1d `Stg_init_object_with_children` | 404 B | 1 lines | stays | SVECTOR array read as StgPos (heldmatch1) |
| st09 `Stg_actor_variant_init` | 408 B | 8 lines | stays | early descriptor read above independent stores (refused 11-04) |
| st0e `Stg_actor_variant_init` | 408 B | MATCH | stays | early descriptor read above independent stores (refused 11-04) |
| st13 `Stg_actor_variant_init` | 408 B | 8 lines | stays | early descriptor read above independent stores (refused 11-04) |
| st03 `Stg_route_turn_advance` | 424 B | 24 lines | stays | no ruling applies; codegen or untyped form at 24 lines |
| st05 `Stg_route_turn_advance` | 424 B | 45 lines | stays | no ruling applies; codegen or untyped form at 45 lines |
| st06 `Stg_route_turn_advance` | 424 B | 30 lines | stays | no ruling applies; codegen or untyped form at 30 lines |
| st08 `Stg_route_turn_advance` | 424 B | 41 lines | stays | no ruling applies; codegen or untyped form at 41 lines |
| st0c `Stg_route_turn_advance` | 424 B | 24 lines | stays | no ruling applies; codegen or untyped form at 24 lines |
| st12 `Stg_route_turn_advance` | 424 B | 24 lines | stays | no ruling applies; codegen or untyped form at 24 lines |
| st19 `Stg_route_turn_advance` | 424 B | 25 lines | stays | no ruling applies; codegen or untyped form at 25 lines |
| st1b `Stg_route_turn_advance` | 424 B | 24 lines | stays | no ruling applies; codegen or untyped form at 24 lines |
| st1d `Stg_actor_variant_init_alt` | 424 B | 9 lines | stays | byte +0x73 inside the f70 word and raw word casts: overlap view (R3) |
| st00 `Stg_breakable_tip_over` | 432 B | MATCH | stays | D5/D6 pad with no same-overlay sibling (kept by lane3 11-20) |
| st05 `St05_step_message_35` | 432 B | MATCH | stays | R3 per ps1split1/ps1split2 |
| st19 `St19_sparks_step_draw` | 436 B | 72 lines | stays | no ruling applies; codegen or untyped form at 72 lines |
| st1a `Stg_colour_fade_step` | 436 B | 8 lines | stays | needs a changed callee return type (retry35b) |
| st1a `Stg_colour_fade_step_alt` | 436 B | 8 lines | stays | needs a changed callee return type (retry35b) |
| st05 `St05_step_ground_wave` | 440 B | 1 lines | stays | one local holds rcos and an address; the no-effect path reads address 0x24 |
| st19 `St19_step_point_fx_then_flag` | 440 B | 31 lines | stays | no ruling applies; codegen or untyped form at 31 lines |
| st05 `Stg_route_check_entry` | 456 B | 10 lines | stays | no ruling applies; codegen or untyped form at 10 lines |
| st06 `Stg_route_check_entry` | 456 B | 6 lines | stays | 6 lines, plain legal form; farm c55ixm51 best 60 |
| st08 `Stg_route_check_entry` | 456 B | 6 lines | stays | 6 lines, plain legal form; farm c55ixm51 best 60 |
| st0a `Stg_track_player_pitch` | 456 B | 17 lines | stays | no ruling applies; codegen or untyped form at 17 lines |
| st0c `Stg_track_player_pitch` | 456 B | 17 lines | stays | no ruling applies; codegen or untyped form at 17 lines |
| st10 `Stg_track_player_pitch` | 456 B | 17 lines | stays | no ruling applies; codegen or untyped form at 17 lines |
| st11 `Stg_track_player_pitch` | 456 B | 34 lines | stays | no ruling applies; codegen or untyped form at 34 lines |
| st1a `St1a_choose_next_state` | 480 B | 36 lines | stays | no ruling applies; codegen or untyped form at 36 lines |
| st1a `St1a_init_carrier_attachment` | 480 B | 12 lines | stays | no ruling applies; codegen or untyped form at 12 lines |
| st05 `St05_init_landing_actor` | 492 B | MATCH | stays | R3 per ps1split1/ps1split2 |
| st17 `St17_draw_sphere_quads` | 496 B | 62 lines | stays | no ruling applies; codegen or untyped form at 62 lines |
| st1a `St1a_step_table_object` | 504 B | 11 lines | stays | no ruling applies; codegen or untyped form at 11 lines |
| st1e `Stg_scroll_sprite_list` | 512 B | 62 lines | stays | no ruling applies; codegen or untyped form at 62 lines |
| st0b `Stg_fx_spawn_radial_burst` | 520 B | 71 lines | stays | no ruling applies; codegen or untyped form at 71 lines |
| st0e `Stg_fx_spawn_radial_burst` | 520 B | 133 lines | stays | no ruling applies; codegen or untyped form at 133 lines |
| st1d `St1d_step_burst_then_fade` | 520 B | 48 lines | stays | no ruling applies; codegen or untyped form at 48 lines |
| st00 `Stg_entry_setup` | 524 B | MATCH | stays | memmap constant for operand order (refused 11-04) |
| st1a `Stg_transition_step` | 532 B | MATCH | stays | overlap copy |
| shl_06 `Shl06_initialize_spread_shots` | 536 B | 12 lines | stays | no ruling applies; codegen or untyped form at 12 lines |
| st1a `Stg_place_owner_orbit_sprite` | 536 B | 60 lines | stays | no ruling applies; codegen or untyped form at 60 lines |
| st00 `St00_palette_anim_step` | 540 B | 26 lines | stays | no ruling applies; codegen or untyped form at 26 lines |
| st00 `Stg_slot_hit_reaction` | 576 B | 1 lines | stays | pointer to a local (D10) and an lhu/lbu width line |
| st09 `Stg_slot_hit_reaction` | 576 B | 1 lines | stays | pointer to a local (D10) and an lhu/lbu width line |
| shl_05 `Shl05_initialize_shot` | 616 B | MATCH | stays | open bound-overrun question (ps1split1) |
| st19 `St19_choose_direction` | 616 B | 12 lines | stays | no ruling applies; codegen or untyped form at 12 lines |
| st0b `Stg_draw_slot_pair_spiral` | 620 B | 145 lines | stays | no ruling applies; codegen or untyped form at 145 lines |
| st0d `func_8010B29C` | 620 B | 128 lines | stays | no ruling applies (codegen); codegen or untyped form at 128 lines |
| st0b `Stg_draw_slot_pair_spread` | 660 B | 118 lines | stays | no ruling applies; codegen or untyped form at 118 lines |
| st0d `Stg_draw_slot_pair_spread` | 660 B | 82 lines | stays | no ruling applies; codegen or untyped form at 82 lines |
| st0a `Stg_ring_rows_emit_expand` | 668 B | 164 lines | stays | no ruling applies; codegen or untyped form at 164 lines |
| st0b `Stg_ring_rows_emit_expand` | 668 B | 164 lines | stays | no ruling applies; codegen or untyped form at 164 lines |
| st17 `Stg_ring_rows_emit_expand` | 668 B | 94 lines | stays | no ruling applies; codegen or untyped form at 94 lines |
| st17 `St17_init_random_drift_motion` | 668 B | 24 lines | stays | no ruling applies (codegen); codegen or untyped form at 24 lines |
| st19 `Stg_ring_rows_emit_expand` | 668 B | 94 lines | stays | no ruling applies; codegen or untyped form at 94 lines |
| st1a `Stg_draw_radial_bands` | 680 B | 114 lines | stays | no ruling applies; codegen or untyped form at 114 lines |
| st19 `St19_init_eight_point_actor` | 684 B | 8 lines | stays | no ruling applies; codegen or untyped form at 8 lines |
| st1a `Stg_init_scaled_motion` | 684 B | 45 lines | stays | no ruling applies; codegen or untyped form at 45 lines |
| st17 `St17_group_06_step_clips_and_cued_scripts` | 692 B | MATCH | stays | field-alias-class view |
| st0e `Stg_row_spawn_walk` | 700 B | MATCH | stays | narrow s8 latch without width evidence |
| st13 `Stg_row_spawn_walk` | 700 B | MATCH | stays | narrow s8 latch without width evidence |
| st14 `Stg_row_spawn_walk` | 700 B | MATCH | stays | narrow s8 latch without width evidence |
| st1a `Stg_step_scaled_motion` | 704 B | 52 lines | stays | no ruling applies; codegen or untyped form at 52 lines |
| st05 `Stg_route_update_speed` | 720 B | 59 lines | stays | no ruling applies; codegen or untyped form at 59 lines |
| st06 `Stg_route_update_speed` | 720 B | 59 lines | stays | no ruling applies; codegen or untyped form at 59 lines |
| st08 `Stg_route_update_speed` | 720 B | 59 lines | stays | no ruling applies; codegen or untyped form at 59 lines |
| st03 `St03_step_area_2_scene_select` | 724 B | 37 lines | stays | no ruling applies; codegen or untyped form at 37 lines |
| st06 `St06_step_intro` | 728 B | 47 lines | stays | no ruling applies; codegen or untyped form at 47 lines |
| shl_09 `Shl09_update_attachment_matrix` | 732 B | MATCH | stays | R3 per ps1split1/ps1split2 |
| st04 `St04_step_face_player_message` | 744 B | 71 lines | stays | no ruling applies; codegen or untyped form at 71 lines |
| st0b `St0b_step_turret_sweep_fire` | 748 B | 23 lines | stays | no ruling applies; codegen or untyped form at 23 lines |
| st06 `St06_step_damage_and_death_fx` | 760 B | 6 lines | stays | no ruling applies; codegen or untyped form at 6 lines |
| st0a `Stg_ring_rows_emit_fade` | 764 B | 110 lines | stays | no ruling applies; codegen or untyped form at 110 lines |
| st0b `Stg_ring_rows_emit_fade` | 764 B | 110 lines | stays | no ruling applies; codegen or untyped form at 110 lines |
| st17 `Stg_ring_rows_emit_fade` | 764 B | 86 lines | stays | no ruling applies; codegen or untyped form at 86 lines |
| st19 `Stg_ring_rows_emit_fade` | 764 B | 106 lines | stays | no ruling applies; codegen or untyped form at 106 lines |
| shl_0d `Shl_append_beam_segments` | 776 B | 4 lines | stays | 8 B of hi/lo-hazard nops: codegen |
| st05 `St05_step_tossed_bounce` | 784 B | 12 lines | stays | case-0 f46 read above independent stores (refused 11-04) |
| st02 `Stg_scene_step_start` | 792 B | 42 lines | stays | no ruling applies; codegen or untyped form at 42 lines |
| st05 `Stg_landing_sequence_step` | 792 B | 20 lines | stays | no ruling applies; codegen or untyped form at 20 lines |
| st13 `Stg_ground_obj_run` | 828 B | 5 lines | stays | overlapping tail view (remb2 review, 11-11) |
| st1a `Stg_homing_trail_step` | 832 B | 91 lines | stays | no ruling applies; codegen or untyped form at 91 lines |
| st00 `Stg_jump_toward_player_step` | 836 B | 13 lines | stays | no ruling applies; codegen or untyped form at 13 lines |
| st0e `Stg_fx_sparks_update` | 864 B | 92 lines | stays | no ruling applies; codegen or untyped form at 92 lines |
| st14 `Stg_fx_sparks_update` | 864 B | 71 lines | stays | no ruling applies; codegen or untyped form at 71 lines |
| st1a `Stg_fx_sparks_update` | 864 B | 92 lines | stays | no ruling applies; codegen or untyped form at 92 lines |
| st1a `Stg_intro_effect_step` | 876 B | 46 lines | stays | no ruling applies; codegen or untyped form at 46 lines |
| support `Support_draw_weapon_gauge` | 892 B | 196 lines | stays | no ruling applies; codegen or untyped form at 196 lines |
| st19 `St19_step_aim_release_child` | 912 B | 140 lines | stays | no ruling applies; codegen or untyped form at 140 lines |
| st09 `Stg_spawn_pass_class21` | 924 B | 180 lines | stays | no ruling applies; codegen or untyped form at 180 lines |
| st05 `Stg_route_choose_move_state` | 928 B | 73 lines | stays | no ruling applies; codegen or untyped form at 73 lines |
| st09 `Stg_spawn_pass` | 932 B | 151 lines | stays | no ruling applies; codegen or untyped form at 151 lines |
| st0e `Stg_spawn_pass` | 932 B | 145 lines | stays | no ruling applies; codegen or untyped form at 145 lines |
| st13 `Stg_spawn_pass` | 932 B | 145 lines | stays | no ruling applies; codegen or untyped form at 145 lines |
| st14 `Stg_spawn_pass` | 932 B | 145 lines | stays | no ruling applies; codegen or untyped form at 145 lines |
| st1a `Stg_spawn_pass` | 932 B | 145 lines | stays | no ruling applies; codegen or untyped form at 145 lines |
| st1d `Stg_spawn_pass` | 936 B | 184 lines | stays | no ruling applies; codegen or untyped form at 184 lines |
| st05 `St05_step_dash_to_point_face_player` | 956 B | 27 lines | stays | no ruling applies; codegen or untyped form at 27 lines |
| st09 `Stg_init_actor_with_children` | 968 B | MATCH | stays | R3 per ps1split1/ps1split2 |
| st1d `Stg_init_actor_with_children` | 968 B | MATCH | stays | R3 per ps1split1/ps1split2 |
| st05 `Stg_hit_spin_step` | 980 B | 75 lines | stays | no ruling applies; codegen or untyped form at 75 lines |
| st0d `Stg_camera_scene_step` | 1064 B | 200 lines | stays | no ruling applies; codegen or untyped form at 200 lines |
| st00 `Stg_interactive_object_state` | 1080 B | 41 lines | stays | no ruling applies; codegen or untyped form at 41 lines |
| st09 `Stg_interactive_object_state` | 1080 B | 41 lines | stays | no ruling applies; codegen or untyped form at 41 lines |
| st1a `Stg_interactive_object_state` | 1080 B | 41 lines | stays | no ruling applies; codegen or untyped form at 41 lines |
| st1d `Stg_interactive_object_state` | 1080 B | 41 lines | stays | no ruling applies; codegen or untyped form at 41 lines |
| st0e `Stg_init_entry_object` | 1084 B | MATCH | stays | D5/D6 pad with no same-overlay sibling (kept by lane3 11-20) |
| st13 `Stg_init_entry_object` | 1084 B | MATCH | stays | D5/D6 pad with no same-overlay sibling (kept by lane3 11-20) |
| st14 `Stg_init_entry_object` | 1084 B | MATCH | stays | D5/D6 pad with no same-overlay sibling (kept by lane3 11-20) |
| st0a `Stg_woods_boss_step_circle` | 1092 B | 4 lines | stays | needs a coordinate word as the unused pointer argument (narrow-param / unprototyped-args) |
| st17 `Stg_spawn_linked_records` | 1096 B | 25 lines | stays | no ruling applies; codegen or untyped form at 25 lines |
| st00 `Stg_watch_update` | 1216 B | 105 lines | stays | no ruling applies; codegen or untyped form at 105 lines |
| st09 `Stg_watch_update` | 1216 B | 105 lines | stays | no ruling applies; codegen or untyped form at 105 lines |
| st0e `Stg_watch_update` | 1216 B | 82 lines | stays | no ruling applies; codegen or untyped form at 82 lines |
| st13 `Stg_watch_update` | 1216 B | 105 lines | stays | no ruling applies; codegen or untyped form at 105 lines |
| st14 `Stg_watch_update` | 1216 B | 82 lines | stays | no ruling applies; codegen or untyped form at 82 lines |
| st1a `Stg_watch_update` | 1216 B | 105 lines | stays | no ruling applies; codegen or untyped form at 105 lines |
| st1d `Stg_watch_update` | 1216 B | 105 lines | stays | no ruling applies; codegen or untyped form at 105 lines |
| st0b `Stg_scroll_vram_strips` | 1228 B | 100 lines | stays | no ruling applies; codegen or untyped form at 100 lines |
| st06 `Stg_path_mover_step` | 1232 B | MATCH | stays | D5/D6 pad with no same-overlay sibling (kept by lane3 11-20) |
| st1d `Stg_spawn_pass_nodes` | 1248 B | 25 lines | stays | no ruling applies; codegen or untyped form at 25 lines |
| st0b `Stg_waypoint_component_step` | 1252 B | 27 lines | stays | no ruling applies; codegen or untyped form at 27 lines |
| st1d `St1d_step_damage_dispatch` | 1304 B | 117 lines | stays | no ruling applies; codegen or untyped form at 117 lines |
| st05 `Stg_update_paired_actor` | 1388 B | 114 lines | stays | no ruling applies; codegen or untyped form at 114 lines |
| st08 `Stg_update_score_scene` | 1720 B | 140 lines | stays | no ruling applies; codegen or untyped form at 140 lines |
| st0b `Stg_update_multi_part_actor` | 2076 B | 6 lines | stays | no ruling applies; codegen or untyped form at 6 lines |
| st06 `St06_cutscene_stage_step` | 2296 B | MATCH | stays | D5/D6 pad with no same-overlay sibling (kept by lane3 11-20) |
| support `Support_draw_weapon_list` | 2920 B | 574 lines | stays | no ruling applies; codegen or untyped form at 574 lines |

## m7-stmatch1 r1 (2026-11-23)

### `Stg_actor_variant_init` st14 and st1d: back to FUNCTIONAL

Both bodies were FAKEMATCH(D7, edited body) with a marker that named only the hit member pointer. Both also load descriptor byte
0xB into the temp `type_flags` above the independent f1DC / f1D8 / f1DD / sound_latch / fCA stores, with no call between, and store
it after them (`descriptor_flags = type_flags`): a read moved above independent stores (refused 2026-11-04), not an allowed class.
Both are FUNCTIONAL again (`#ifdef NON_MATCHING`, functests `st14_Stg_actor_variant_init` / `st1d_Stg_actor_variant_init` kept, PASS
2520 checks each), with the st09, st0e and st13 copies.

| Function | Size | Form |
| --- | ---: | --- |
| st14 `Stg_actor_variant_init` | 408 B | MATCH through the `type_flags` temp (early read, refused 11-04) and the D7 hit pointer |
| st1d `Stg_actor_variant_init` | 408 B | the same |

Measured, not committed (a question for the orchestrator): the temp-free order, `descriptor_flags = desc[0xB];` written as a plain
store ahead of the f1DC..fCA stores, is a MATCH for st14 (`tools/diff.py`). The load is a byte read through the descriptor table
pointer, which cc1 cannot move above the byte stores through `actor` (they may alias), so this reads as the 11-11 Carry Q1 form
(a store written ahead of independent stores the asm makes first, its load not movable above them). If Q1 covers it, the five
copies need only the D7 class (the hit pointer across `func_800322A8`).

### StgRec `f0E` signedness: the uses disagree, no retype

Every use of StgRec `f0E` in C was listed by renaming the field in `STG_REC_HEAD_PREFIX` (`include/ovl/stgrec.h`) for one build
and collecting the compile errors of the PS1 build (`ninja -k 0`, MATCHING C) and `make pc-check` (all C, FUNCTIONAL bodies too):
1,190 lines in `src/ovl/**`, all through `StgRec`. Raw `+0x0E` views come on top (85 lines match `+ 0xE)`, `[0xE]` or `+ 14)`,
not all on StgRec), such as st07's halfword `*(s16 *)((u8 *)actor + 0xE)` and st17's signed index `*(s8 *)((u8 *)groups + 0xE)`;
they do not change the result below. 335 of them read the
byte through a signed view (`(s8)rec->f0E`, `*(s8 *)&rec->f0E`), for example `(s8)rec->f0E != -1`, `+= (s8)obj->f0E` and
`func_800322A8(r, (s8)r->f0E, 0)`; most of the 362 constant stores are byte-neutral.

Retyping the field `s8` and diffing each MATCHING function against the `u8` build (jump targets and local labels normalized)
changes 82 functions in 19 families, every one an original `lbu v?,14(base)` that becomes `lb` (and, in some, a smaller frame):
the original reads `f0E` zero-extended there, for example `r->f35C = r->f0E * 0x10` (`Stg_wander_init`), `r->f35E = r->f366 =
r->f0E * 8` (`Stg_near_mode1_begin`), `n = ((u32)(v & 0x7F) << 8) | rec->f0E` beside `(s8)rec->f0E != -1` in the same body
(`Stg_award_a_give`), `step = obj->f0E` beside `+= (s8)obj->f0E` (`Stg_lift_slide_to_limit`), `f40 = f0E * 0x10101` (st18
`Stg_build_object_matrix`), `D_80113D75[rec->f0E * 2]` (st1b `Stg_five_tile_anim_init`) and `u32 mode = actor->f0E` with a store
of 0xFF (st05 `Stg_step_animation_state`):

| Function | Copies | Overlays |
| --- | ---: | --- |
| `Stg_near_mode1_begin` | 18 | st03, st04, st05, st06, st08, st0a, st0b, st0c, st0d, st0f, st10, st11, st12, st13, st19, st1a, st1b, st1c |
| `Stg_near_mode2_begin` | 18 | st03, st04, st05, st06, st08, st0a, st0b, st0c, st0d, st0f, st10, st11, st12, st13, st19, st1a, st1b, st1c |
| `Stg_wander_init` | 18 | st03, st04, st05, st06, st08, st0a, st0b, st0c, st0d, st0f, st10, st11, st12, st13, st19, st1a, st1b, st1c |
| `Stg_award_a_give` | 6 | st04, st05, st08, st0d, st10, st19 |
| `Stg_award_b_give` | 6 | st04, st05, st08, st0d, st10, st19 |
| `Stg_lift_slide_to_limit` | 3 | st0e, st13, st14 |
| `MainGate_step_kind_37_variant_1_follow_link` | 1 | st1a |
| `St00_step_drifting_effect_piece` | 1 | st00 |
| `St05_step_kind9_animation` | 1 | st05 |
| `St05_step_paprika_hop` | 1 | st05 |
| `St05_step_paprika_idle` | 1 | st05 |
| `St17_screen_flash_countdown_free` | 1 | st17 |
| `Stg_build_object_matrix` | 1 | st18 |
| `Stg_five_tile_anim_init` | 1 | st1b |
| `Stg_step_animation_state` | 1 | st05 |
| `Stg_step_slot5_actor_and_brightness` | 1 | st18 |
| `func_8010148C` | 1 | st0e |
| `func_80108290` | 1 | st14 |
| `func_8010BB8C` | 1 | st13 |

So the byte is signed in some kinds and bodies and unsigned in others, sometimes both in one body (the award, lift and grab
families). Neither type is consistent with every use, so StgRec `f0E` stays `u8` and st1d `St1d_init_actor_and_child` stays
FUNCTIONAL (its MATCH needs the `s8` store view `*(s8 *)&h->f0E = -1`, a cast view the brief does not allow). The lever is the
post-1.0 per-kind record types (`docs/PLAN.md`, M12 note): a kind whose every use is signed can declare its own `s8` byte.

#### Per-site inventory (m7-stmatch1fix r1, review m7-stmatch1-r1 item 3)

Method: at the fix round's BASE (`af1f5f9bdc`), StgRec's `f0E` in `STG_REC_HEAD_PREFIX` (`include/ovl/stgrec.h`, so StgRec and every
kind type built on that head) was renamed for one `tools/pc/pc_check.py` run (all overlay C, MATCHING and FUNCTIONAL, PC syntax
check), and every "has no member named `f0E`" error was collected: **1,191 lines in 126 files, every one on type `StgRec`** (m7-stmatch1 r1
counted 1,190 at its own base; the tree has moved since). The header was then restored (no commit). Each `->f0E` / `.f0E`
on those lines (1,276 accesses) was classified by a script: **signed** when the byte is read through `(s8)` or `*(s8 *)&` (the
access sign-extends, `lb`), else **unsigned** (the `u8` field zero-extends, `lbu`); **read**, **compare** (`==`, `!=`, `<`, ...),
**store** (plain `=`, width-neutral) or **rmw** (`|=`, `&=`, `+=`, `++`, `--`). No asm was used; the extension is the one the C
access spells (for MATCHING bodies the build proves it equals the original's).

Totals: read unsigned 289, read signed 198, compare unsigned 0, compare signed 169, store 519, rmw unsigned 81, rmw signed 20.
Every StgRec compare of `f0E` goes through an `s8` view (the -1 / 0x1E / 0x20 tests), while 289 arithmetic and index reads take it
zero-extended (`* 0x10`, `* 8`, `<< 8 |`, `[f0E * 2]`, the 82 functions above): the two families of the main table.

| File | read-u | read-s | cmp-u | cmp-s | store | rmw-u | rmw-s |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `src/ovl/shl_05/text.c` | 0 | 0 | 0 | 0 | 2 | 1 | 0 |
| `src/ovl/shl_09/text.c` | 1 | 1 | 0 | 1 | 3 | 0 | 0 |
| `src/ovl/shl_0d/text.c` | 0 | 0 | 0 | 0 | 1 | 0 | 0 |
| `src/ovl/st00/text_801010C4.c` | 1 | 0 | 0 | 0 | 4 | 0 | 0 |
| `src/ovl/st00/text_80102C9C.c` | 0 | 0 | 0 | 0 | 1 | 0 | 0 |
| `src/ovl/st00/text_80106B10.c` | 21 | 1 | 0 | 2 | 3 | 4 | 8 |
| `src/ovl/st00/text_8010A9C8.c` | 5 | 0 | 0 | 0 | 6 | 8 | 0 |
| `src/ovl/st00/text_80111718.c` | 3 | 15 | 0 | 0 | 2 | 0 | 0 |
| `src/ovl/st02/text_80103D8C.c` | 0 | 1 | 0 | 0 | 0 | 0 | 0 |
| `src/ovl/st03/text.c` | 0 | 0 | 0 | 0 | 6 | 0 | 0 |
| `src/ovl/st03/text_801048E0.c` | 4 | 5 | 0 | 0 | 0 | 0 | 0 |
| `src/ovl/st03/text_8010B444.c` | 0 | 1 | 0 | 0 | 1 | 0 | 0 |
| `src/ovl/st03/text_8010BB0C.c` | 0 | 2 | 0 | 0 | 0 | 0 | 0 |
| `src/ovl/st03/text_8010E198.c` | 0 | 1 | 0 | 0 | 1 | 0 | 0 |
| `src/ovl/st03/text_8010EC54.c` | 0 | 1 | 0 | 0 | 0 | 0 | 0 |
| `src/ovl/st03/text_80111524.c` | 1 | 0 | 0 | 1 | 5 | 0 | 0 |
| `src/ovl/st04/text.c` | 5 | 0 | 0 | 0 | 0 | 0 | 0 |
| `src/ovl/st04/text_801061D8.c` | 2 | 1 | 0 | 1 | 0 | 0 | 0 |
| `src/ovl/st04/text_801094D8.c` | 2 | 2 | 0 | 4 | 0 | 0 | 0 |
| `src/ovl/st05/text.c` | 7 | 0 | 0 | 0 | 5 | 0 | 0 |
| `src/ovl/st05/text_801060D4.c` | 1 | 5 | 0 | 0 | 1 | 0 | 0 |
| `src/ovl/st05/text_8010C8A0.c` | 4 | 0 | 0 | 0 | 0 | 0 | 0 |
| `src/ovl/st05/text_80110D38.c` | 1 | 0 | 0 | 0 | 0 | 0 | 0 |
| `src/ovl/st05/text_80111F80.c` | 5 | 0 | 0 | 0 | 1 | 9 | 0 |
| `src/ovl/st05/text_80113E6C.c` | 2 | 0 | 0 | 0 | 1 | 4 | 0 |
| `src/ovl/st05/text_80116F7C.c` | 3 | 2 | 0 | 8 | 19 | 2 | 0 |
| `src/ovl/st05/text_8011A194.c` | 6 | 13 | 0 | 10 | 23 | 6 | 0 |
| `src/ovl/st05/text_8012AB24.c` | 0 | 4 | 0 | 0 | 0 | 0 | 0 |
| `src/ovl/st05/text_8012B314.c` | 0 | 0 | 0 | 0 | 3 | 0 | 0 |
| `src/ovl/st05/text_8012BD2C.c` | 0 | 2 | 0 | 0 | 0 | 0 | 0 |
| `src/ovl/st06/text.c` | 3 | 0 | 0 | 0 | 0 | 0 | 0 |
| `src/ovl/st06/text_8010246C.c` | 3 | 0 | 0 | 0 | 0 | 0 | 0 |
| `src/ovl/st06/text_80103438.c` | 1 | 0 | 0 | 0 | 35 | 0 | 0 |
| `src/ovl/st06/text_80105D20.c` | 0 | 0 | 0 | 0 | 2 | 0 | 0 |
| `src/ovl/st06/text_80106618.c` | 1 | 0 | 0 | 1 | 9 | 1 | 0 |
| `src/ovl/st06/text_80107B94.c` | 4 | 4 | 0 | 0 | 1 | 0 | 1 |
| `src/ovl/st06/text_8010D2E8.c` | 1 | 6 | 0 | 0 | 1 | 0 | 0 |
| `src/ovl/st06/text_8010E4C4.c` | 0 | 1 | 0 | 0 | 21 | 0 | 0 |
| `src/ovl/st06/text_8010FF90.c` | 1 | 0 | 0 | 0 | 0 | 0 | 0 |
| `src/ovl/st06/text_8011146C.c` | 0 | 4 | 0 | 0 | 0 | 0 | 0 |
| `src/ovl/st06/text_8011335C.c` | 0 | 4 | 0 | 0 | 0 | 0 | 0 |
| `src/ovl/st06/text_801142A8.c` | 1 | 2 | 0 | 3 | 3 | 1 | 0 |
| `src/ovl/st06/text_80117290.c` | 0 | 0 | 0 | 0 | 2 | 1 | 0 |
| `src/ovl/st07/text.c` | 2 | 0 | 0 | 1 | 0 | 1 | 0 |
| `src/ovl/st08/text_80102498.c` | 4 | 4 | 0 | 2 | 11 | 2 | 0 |
| `src/ovl/st08/text_801077AC.c` | 0 | 1 | 0 | 1 | 3 | 0 | 0 |
| `src/ovl/st08/text_8010B248.c` | 4 | 5 | 0 | 10 | 17 | 3 | 0 |
| `src/ovl/st09/text.c` | 1 | 0 | 0 | 0 | 4 | 0 | 0 |
| `src/ovl/st09/text_80103E80.c` | 0 | 0 | 0 | 0 | 1 | 0 | 0 |
| `src/ovl/st09/text_801059D4.c` | 0 | 0 | 0 | 0 | 1 | 0 | 0 |
| `src/ovl/st09/text_8010A13C.c` | 2 | 1 | 0 | 3 | 8 | 0 | 0 |
| `src/ovl/st09/text_80111650.c` | 23 | 2 | 0 | 6 | 9 | 8 | 9 |
| `src/ovl/st09/text_80115014.c` | 2 | 2 | 0 | 0 | 1 | 4 | 0 |
| `src/ovl/st0a/text_80103168.c` | 4 | 0 | 0 | 0 | 0 | 0 | 0 |
| `src/ovl/st0a/text_80108794.c` | 1 | 1 | 0 | 1 | 1 | 0 | 0 |
| `src/ovl/st0a/text_8010F1F0.c` | 1 | 5 | 0 | 2 | 13 | 1 | 1 |
| `src/ovl/st0b/text.c` | 1 | 0 | 0 | 0 | 0 | 0 | 0 |
| `src/ovl/st0b/text_80101270.c` | 6 | 0 | 0 | 0 | 1 | 0 | 0 |
| `src/ovl/st0b/text_8010A110.c` | 3 | 10 | 0 | 1 | 10 | 1 | 0 |
| `src/ovl/st0b/text_80116A88.c` | 1 | 0 | 0 | 1 | 3 | 0 | 0 |
| `src/ovl/st0c/text.c` | 7 | 0 | 0 | 1 | 5 | 0 | 0 |
| `src/ovl/st0c/text_80105868.c` | 2 | 3 | 0 | 1 | 3 | 0 | 0 |
| `src/ovl/st0d/text.c` | 2 | 0 | 0 | 0 | 1 | 0 | 0 |
| `src/ovl/st0d/text_80104C9C.c` | 8 | 7 | 0 | 6 | 3 | 0 | 0 |
| `src/ovl/st0e/text_8010148C.c` | 2 | 1 | 0 | 3 | 6 | 0 | 0 |
| `src/ovl/st0e/text_80109094.c` | 1 | 8 | 0 | 0 | 14 | 0 | 0 |
| `src/ovl/st0f/text.c` | 4 | 0 | 0 | 0 | 0 | 0 | 0 |
| `src/ovl/st10/text.c` | 5 | 0 | 0 | 0 | 0 | 0 | 0 |
| `src/ovl/st10/text_8010558C.c` | 2 | 2 | 0 | 1 | 1 | 0 | 0 |
| `src/ovl/st10/text_80108C68.c` | 0 | 2 | 0 | 0 | 3 | 0 | 0 |
| `src/ovl/st10/text_8010C1E8.c` | 5 | 2 | 0 | 9 | 7 | 5 | 0 |
| `src/ovl/st11/text.c` | 4 | 0 | 0 | 0 | 0 | 0 | 0 |
| `src/ovl/st11/text_801041A4.c` | 1 | 3 | 0 | 1 | 3 | 0 | 0 |
| `src/ovl/st12/text_801018E8.c` | 4 | 0 | 0 | 0 | 0 | 0 | 0 |
| `src/ovl/st12/text_801046B8.c` | 0 | 1 | 0 | 0 | 1 | 0 | 0 |
| `src/ovl/st12/text_801070D0.c` | 0 | 2 | 0 | 0 | 0 | 0 | 0 |
| `src/ovl/st13/text.c` | 1 | 0 | 0 | 6 | 9 | 4 | 0 |
| `src/ovl/st13/text_80104F90.c` | 7 | 10 | 0 | 3 | 19 | 0 | 0 |
| `src/ovl/st13/text_80111B50.c` | 0 | 0 | 0 | 0 | 1 | 0 | 0 |
| `src/ovl/st13/text_8011417C.c` | 1 | 0 | 0 | 1 | 4 | 0 | 0 |
| `src/ovl/st14/text.c` | 1 | 0 | 0 | 0 | 0 | 0 | 0 |
| `src/ovl/st14/text_80100D00.c` | 1 | 0 | 0 | 0 | 2 | 1 | 0 |
| `src/ovl/st14/text_801011D4.c` | 2 | 8 | 0 | 0 | 18 | 0 | 0 |
| `src/ovl/st14/text_80106850.c` | 0 | 0 | 0 | 0 | 1 | 0 | 0 |
| `src/ovl/st14/text_80108290.c` | 2 | 1 | 0 | 3 | 5 | 0 | 0 |
| `src/ovl/st14/text_8010CB98.c` | 1 | 2 | 0 | 8 | 9 | 2 | 1 |
| `src/ovl/st15/text.c` | 1 | 0 | 0 | 0 | 0 | 0 | 0 |
| `src/ovl/st16/text_80100F68.c` | 1 | 0 | 0 | 0 | 0 | 0 | 0 |
| `src/ovl/st17/text_80102D3C.c` | 1 | 1 | 0 | 0 | 3 | 0 | 0 |
| `src/ovl/st17/text_801039E0.c` | 0 | 1 | 0 | 1 | 0 | 0 | 0 |
| `src/ovl/st17/text_80105A0C.c` | 1 | 0 | 0 | 0 | 4 | 0 | 0 |
| `src/ovl/st17/text_8010C36C.c` | 1 | 2 | 0 | 1 | 7 | 0 | 0 |
| `src/ovl/st17/text_8011552C.c` | 3 | 0 | 0 | 0 | 7 | 0 | 0 |
| `src/ovl/st17/text_80119474.c` | 1 | 0 | 0 | 0 | 0 | 0 | 0 |
| `src/ovl/st18/text.c` | 5 | 0 | 0 | 0 | 2 | 0 | 0 |
| `src/ovl/st19/text.c` | 4 | 0 | 0 | 1 | 2 | 0 | 0 |
| `src/ovl/st19/text_80107898.c` | 0 | 2 | 0 | 0 | 4 | 0 | 0 |
| `src/ovl/st19/text_8010B7F4.c` | 4 | 12 | 0 | 10 | 11 | 0 | 0 |
| `src/ovl/st19/text_8010F628.c` | 4 | 0 | 0 | 0 | 3 | 0 | 0 |
| `src/ovl/st19/text_801106C4.c` | 0 | 0 | 0 | 0 | 1 | 0 | 0 |
| `src/ovl/st19/text_80112D00.c` | 1 | 0 | 0 | 1 | 1 | 1 | 0 |
| `src/ovl/st1a/text.c` | 1 | 0 | 0 | 0 | 0 | 0 | 0 |
| `src/ovl/st1a/text_80105278.c` | 1 | 0 | 0 | 0 | 4 | 0 | 0 |
| `src/ovl/st1a/text_80107D68.c` | 6 | 0 | 0 | 0 | 2 | 0 | 0 |
| `src/ovl/st1a/text_8010C530.c` | 3 | 1 | 0 | 8 | 12 | 0 | 0 |
| `src/ovl/st1a/text_80117BCC.c` | 0 | 0 | 0 | 0 | 0 | 4 | 0 |
| `src/ovl/st1a/text_8011C870.c` | 4 | 4 | 0 | 5 | 15 | 0 | 0 |
| `src/ovl/st1a/text_80123C00.c` | 1 | 0 | 0 | 0 | 0 | 0 | 0 |
| `src/ovl/st1a/text_80124060.c` | 5 | 1 | 0 | 11 | 6 | 3 | 0 |
| `src/ovl/st1a/text_80127AE4.c` | 4 | 2 | 0 | 2 | 9 | 0 | 0 |
| `src/ovl/st1b/text.c` | 0 | 0 | 0 | 0 | 3 | 0 | 0 |
| `src/ovl/st1b/text_801022D4.c` | 4 | 0 | 0 | 0 | 0 | 0 | 0 |
| `src/ovl/st1b/text_801054DC.c` | 0 | 1 | 0 | 1 | 0 | 0 | 0 |
| `src/ovl/st1b/text_80106810.c` | 0 | 0 | 0 | 0 | 1 | 0 | 0 |
| `src/ovl/st1b/text_80106F04.c` | 0 | 1 | 0 | 0 | 1 | 0 | 0 |
| `src/ovl/st1b/text_8010A528.c` | 2 | 2 | 0 | 1 | 6 | 0 | 0 |
| `src/ovl/st1c/text.c` | 4 | 0 | 0 | 0 | 0 | 0 | 0 |
| `src/ovl/st1d/text.c` | 3 | 1 | 0 | 11 | 8 | 3 | 0 |
| `src/ovl/st1d/text_801033E4.c` | 1 | 0 | 0 | 0 | 4 | 0 | 0 |
| `src/ovl/st1d/text_80105FB0.c` | 0 | 0 | 0 | 1 | 5 | 0 | 0 |
| `src/ovl/st1d/text_8010A570.c` | 10 | 1 | 0 | 3 | 19 | 1 | 0 |
| `src/ovl/st1d/text_8010F180.c` | 1 | 4 | 0 | 6 | 14 | 0 | 0 |
| `src/ovl/st1d/text_801108AC.c` | 1 | 0 | 0 | 1 | 3 | 0 | 0 |
| `src/ovl/st1d/text_80113238.c` | 2 | 1 | 0 | 2 | 0 | 0 | 0 |
| `src/ovl/st1e/text.c` | 2 | 0 | 0 | 1 | 1 | 0 | 0 |
| `src/ovl/st1e/text_80102AFC.c` | 0 | 0 | 0 | 0 | 1 | 0 | 0 |
| **all** | 289 | 198 | 0 | 169 | 519 | 81 | 20 |

Raw-offset candidates: 76 lines in `src/ovl/**` match `+ 0xE)`, `[0xE]` or `+ 14)`. Each base was traced to its declaration and
assignment:

| Group | Lines | Sites (file:line, access) | In the verdict? |
| --- | ---: | --- | --- |
| StgRec itself through a byte or kind view | 6 | st13 `text_8011417C.c`:423 store 0, :427 read-u as index `[* 2]`; st03 `text_80111524.c`:1609 store 0, :1613 read-u as index (`record_bytes = (u8 *)rec`); st17 `text_80105A0C.c`:343 read-s as table index (`StgRec *groups`); st07 `text.c`:2595 an `s16` halfword read over `f0E`/`f0F` (a 2-byte field of this kind, not the byte) | yes (the first five agree with the table: index reads unsigned, st17's signed); st07's halfword is another field shape, ruled out |
| Another record reached through a link, id lookup or pool allocator (kind not tied to StgRec in the headers) | 36 | id lookup `func_80036294`: st19 `text.c`:3528 store, st1d `text.c`:1168, 1209, 1217, 1223, 1280, 1285 rmw-u; links: st09 `text.c`:549 and st1d `text.c`:1565 read-s (`links->link_a`), st00 `text_80106B10.c`:2252, 2253 and st09 `text_80111650.c`:790, 791 rmw-u (`t->f34`/`f38`), st1a `text_80117BCC.c`:1511, 1514, 1933, 1981, 2080, 2083 store (`f68`/`f6C`), st05 `text_80113E6C.c`:729, 780, 977, 1042, 1097, 1165, 1268, 1338, 1359 rmw-u, 1562, 1606 read-s test `& 0x80`, 1567 store; st05 `text_80111F80.c`:878, 929 read-u mask test (`D_801380A0[]`); pool allocators: st0b `text_80116A88.c`:1107, 1116 and st19 `text_801106C4.c`:1196 store (`func_80031418`) | no: ruled out as of unknown kind (they agree with the table where they test or mask) |
| Pool records written by byte helpers | 11 | `p[0xE] = a` after `func_80031618` (st0b `text_8010A110.c`:4827, st19 `text_8010B7F4.c`:2101, st00 `text_80111718.c`:3280, st03 `text_8010EC54.c`:841, st17 `text_801039E0.c`:1160, st0a `text_8010F1F0.c`:2443); st02 `text_80103D8C.c`:453 (`emitter`); `Pool_take_classE0_object` st0e `text_80109094.c`:396, st14 `text_801011D4.c`:454; `func_80031498` st14 `text_80100D00.c`:234; and st17 `text_801039E0.c`:1148 (a comment) | no: effect or small-object pools, other records |
| Sub-records and halfword views (another record at +0xE) | 10 | st14 `text_8010CB98.c`:824, 825, 827 (`u16` at StgRec +0x336), st0a `text_80103168.c`:838 (+0x336), st05 `text_801060D4.c`:1223 (+0x356), st06 `text_80117290.c`:774 (+0x44E), st02 `text_80103D8C.c`:1279, 1294, 1306 (`ObjHdr` fx `s16`), st0b `text_80101270.c`:2614 (waypoint `s16`) | no: not StgRec +0x0E |
| Descriptor-table bytes | 3 | `D_8009884C[f02]` row byte 0xE: st1a `text_80117BCC.c`:1567, st0b `text_80101270.c`:2421, st0a `text_80108794.c`:2085 | no: the per-kind descriptor, not the record |
| Declarations | 10 | pad and array bounds `[0xE]`: st09 `text_80103E80.c`:69, st1a `text_8010C530.c`:1240, st1a `text_80117BCC.c`:287, st0b `text_80101270.c`:2698, st09 `text_8010A13C.c`:2378, st1a `text_80113460.c`:297, st18 `text.c`:1125, 1154, st14 `text_80108290.c`:2520, st15 `text.c`:1117 | no: not accesses |

### Item 3: type-blocked census rows

| Function | Size | Result |
| --- | ---: | --- |
| st1d `Stg_actor_variant_init_alt` | 424 B | FAKEMATCH(D7, edited body), MATCH (`tools/diff.py`), `make check` green: the "overlap view" was only raw word and byte casts over fields StgRec and `StgVariantRec` now declare (f70..f77 bytes, 11-10; colour and sound bytes at 0x64..0x67; f384/f386; the u16 `descriptor_flags` at 0xC8), now `STG_SET_SCALEZ_COLOUR`, `STG_SET_BYTE_QUAD` and plain field stores, as in `Stg_actor_variant_init`. Its descriptor byte 0xB was already the plain store ahead (no temp). The one device left is the D7 hit pointer across `func_800322A8`. Functest `st1d_Stg_actor_variant_init_alt` kept (PASS 8800 checks). |
| st1d `Stg_init_actor_record` | 356 B | **FUNCTIONAL** again (m7-stmatch1fix r1, review m7-stmatch1-r1 item 1): the edited body was a MATCH (`tools/diff.py`, `make check` green) but it uses two overlapping record views, which R3 refuses in FAKEMATCH (still refused 2026-11-19): the 8-byte `StgTmr` view at +0x1D8 over the declared `f1D8`..`f1DF` (to clear one halfword after `func_8002F9C4`), and the `StgActTail` view at +0x348 whose `chase[0x10]` lies over `f360`..`f36F`. Naming the array does not make the layouts disjoint. Wrapper and the pre-promotion body restored, functest `st1d_Stg_init_actor_record` kept. **Blocker:** the overlap. Way back: a non-overlapping layout (the timer and chase record as real members of this kind's record, the post-1.0 per-kind types, `docs/PLAN.md` M12) or an access form with no view (the D7 R2 `s16 *` to `f1D8` set at its declaration measured 7 lines). |
| st1a `Stg_init_actor_record` | 356 B | **FUNCTIONAL** again (m7-stmatch1fix r1): the st1d copy's form and the same two overlapping views (`StgTmr` at +0x1D8, `StgActTail.chase` over `f360`..`f36F`), so the same R3 refusal and blocker. Wrapper and pre-promotion body restored, functest `st1a_Stg_init_actor_record` kept. `StgActTail` stays in `include/ovl/stgacttail.h` (shared by both overlays' gunner steps). |

Rows looked at and left (m7-stmatch1 r1), because the blocker is not a missing or wrong type. Best score: the BASE census of this
doc (section "Triage of every overlay FUNCTIONAL row at BASE", column "Measured at BASE", the FUNCTIONAL body as built) unless the row
says otherwise; "measured" means m7-stmatch1 r1 wrote and scored new forms, "triaged" means it only read the blocker (m7-stmatch1fix r1,
review item 4):

| Function | Size | Best score | Measured or triaged | Why it stays |
| --- | ---: | --- | --- | --- |
| st1d `Stg_init_object_with_children` | 404 B | 1 line (census and every form below) | measured | The typed element copy `memcpy(&child->pos, &parent->f180[child_index + 1], ...)` (and `1 + i`, `(&f180[1])[i]`, `f180 + i + 1`) all miss by 1 line: `addu v0,v0,s0` against the original's `addu v0,s0,v0`. That is operand order (codegen), not a type. |
| st1a `Stg_transition_step` | 532 B | MATCH (census, the FUNCTIONAL body with the overlap copy) | triaged | FUNCTIONAL for the zero-f24 owner guard (PS1_P on a low-RAM point), not a type. |
| st13 `Stg_ground_obj_run` | 828 B | 5 lines (census) | triaged | A whole-StgPos copy over `f180[0]` and the 0x10-byte chase record wider than `f388` are overlapping views (refused, R3 / remb2 11-11). |
| st05 `St05_init_landing_actor` | 492 B | MATCH (census, with the overlapping +0x440 view) | triaged | The +0x440 sub-record overlaps the declared `f440` and later fields, and writes +4 as a word and then as a halfword: a typed view would overlap (R3) or need a union. A StgRec layout change, out of scope. |
| st19 `St19_init_part_record` | 388 B | MATCH (census, with the overlapping +0x2C8 view) | triaged | The +0x2C8 sub-record overlaps the declared `f2C8` (StgSaved06), `f308..` and `sub`: the same R3 overlap. |
| st05 `St05_set_message_value_by_count` | 204 B | MATCH (census, with the D8 view) | triaged | D8 (a view 8 bytes into a Row16 element, refused): not a type. |
| st05 `St05_step_message_35` | 432 B | MATCH (census, with the D8 view) | triaged | The same D8 view. |
| st00 `St00_place_at_actor_point` | 160 B | 1 line (census) | triaged | A MATRIX view at +0x18 over pos and f1C..f34 (R3): it needs this kind's real record layout. |
| st1d, st1a `Stg_init_actor_record` | 356 B | MATCH (edited body, m7-stmatch1 r1) | measured | Back to FUNCTIONAL in m7-stmatch1fix r1: the overlapping `StgTmr` and `StgActTail` views (table above). |