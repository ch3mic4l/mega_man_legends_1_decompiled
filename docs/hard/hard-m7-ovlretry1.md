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
| st13 `Stg_start_hit_knockback` | 220 B | FAKEMATCH(D7, edited body): st09 Stg_start_hit_knockback's motion member pointer. |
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

- st14 and st1d `Stg_actor_variant_init` are FAKEMATCH(D7), but both bodies also read the descriptor byte 0xB above independent stores (`type_flags`, "loaded ahead of the stores"): the device refused on 2026-11-04 is not named in the marker. The st09, st0e and st13 copies stay FUNCTIONAL for that read. (Resolved in m7-stmatch2 r1: all five FAKEMATCH(D7, edited body) by Carry Q1, below.)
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
| st1a 801066A0 | lane6 m7-matchsweep5 by address (done, master a20c8c0201, no fix round): released. lane4 m7-stgsingle2 (`st1a/finale_scene.c` single-copy Main Gate scene handlers, `in progress`): Servbot done, no master commit names it: unreleased, and the function is single-copy. | **reverted to FUNCTIONAL** (1ad9c158bd) |

## Triage of every overlay FUNCTIONAL row at BASE

| Function | Size | Measured at BASE | Triage | Result or reason |
| --- | ---: | --- | --- | --- |
| st16 `Stg_switch_linked_records` | 168 B | MATCH | retry | FAKEMATCH(D7, carry-temp, edited body): local `t` u8 -> u32 (309db89292) |
| st13 `Stg_actor_reaction_begin` | 180 B | 8 lines | retry | FAKEMATCH(D7): st09 form |
| st13 `Stg_start_hit_knockback` | 220 B | 21 lines | retry | FAKEMATCH(D7): st09 Stg_start_hit_knockback form |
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
on those lines was classified by a script (corrected in m7-stmatch3 r1, review m7-stmatch2-r1 item 5: the classification now looks
through grouping parentheses, casts and comma operands, and splits macro arguments into reads and stores). The 1,271 accesses (the
earlier 1,276 also counted 5 mentions inside comments, now dropped): **signed** when the byte is read through `(s8)` or `*(s8 *)&` (the
access sign-extends, `lb`), else **unsigned** (the `u8` field zero-extends, `lbu`); **read**, **compare** (`==`, `!=`, `<`, ...),
**store** (plain `=`, width-neutral), **rmw** (`|=`, `&=`, `+=`, `++`, `--`), or an argument of a named pair/quad macro, split into
**macro read** (`*_GET_*`) and **macro store** (`*_SET_*`). No asm was used; the extension is the one the C access spells (for
MATCHING bodies the build proves it equals the original's).

Totals: read unsigned 234, read signed 200, compare unsigned 0, compare signed 166, store 519, rmw unsigned 81, rmw signed 21,
macro read 2, macro store 48 (1,271). Every StgRec compare of `f0E` goes through an `s8` view (the -1 / 0x1E / 0x20 tests), while
234 arithmetic and index reads take it zero-extended (`* 0x10`, `* 8`, `<< 8 |`, `[f0E * 2]`, the 82 functions above): the two
families of the main table. The direct sites one by one (file:line:column and class) are listed in the appendix at the end of this
doc, "Appendix: every direct StgRec `f0E` access" (m7-stmatch2 r1, classes corrected in m7-stmatch3 r1).

| File | read-u | read-s | cmp-u | cmp-s | store | rmw-u | rmw-s | macro-r | macro-st |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `src/ovl/shl_05/landing_shot.c` | 0 | 0 | 0 | 0 | 2 | 1 | 0 | 0 | 0 |
| `src/ovl/shl_09/attached_effect.c` | 1 | 2 | 0 | 0 | 3 | 0 | 0 | 0 | 0 |
| `src/ovl/shl_0d/segmented_beam.c` | 0 | 0 | 0 | 0 | 1 | 0 | 0 | 0 | 0 |
| `src/ovl/st00/scene_cues.c` | 1 | 0 | 0 | 0 | 4 | 0 | 0 | 0 | 0 |
| `src/ovl/st00/charging_actors.c` | 0 | 0 | 0 | 0 | 1 | 0 | 0 | 0 | 0 |
| `src/ovl/st00/interactive_objects.c` | 20 | 1 | 0 | 2 | 3 | 4 | 8 | 0 | 0 |
| `src/ovl/st00/scene_actors.c` | 5 | 0 | 0 | 0 | 6 | 8 | 0 | 0 | 0 |
| `src/ovl/st00/ruin_objects.c` | 2 | 13 | 0 | 1 | 2 | 0 | 1 | 0 | 1 |
| `src/ovl/st02/flight_motion.c` | 0 | 1 | 0 | 0 | 0 | 0 | 0 | 0 | 0 |
| `src/ovl/st03/area_spawns_and_forest_scenes.c` | 0 | 0 | 0 | 0 | 6 | 0 | 0 | 0 | 0 |
| `src/ovl/st03/near_actors.c` | 4 | 5 | 0 | 0 | 0 | 0 | 0 | 0 | 0 |
| `src/ovl/st03/forest_dialog_partner.c` | 0 | 1 | 0 | 0 | 1 | 0 | 0 | 0 | 0 |
| `src/ovl/st03/talk_npcs.c` | 0 | 2 | 0 | 0 | 0 | 0 | 0 | 0 | 0 |
| `src/ovl/st03/leash_objects.c` | 0 | 1 | 0 | 0 | 1 | 0 | 0 | 0 | 0 |
| `src/ovl/st03/walkers.c` | 0 | 1 | 0 | 0 | 0 | 0 | 0 | 0 | 0 |
| `src/ovl/st03/hoverers_tile_cubes.c` | 1 | 0 | 0 | 1 | 5 | 0 | 0 | 0 | 0 |
| `src/ovl/st04/area_spawns_and_near_actors.c` | 4 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 1 |
| `src/ovl/st04/gate_tour_actors.c` | 2 | 1 | 0 | 1 | 0 | 0 | 0 | 0 | 0 |
| `src/ovl/st04/awards.c` | 2 | 2 | 0 | 4 | 0 | 0 | 0 | 0 | 0 |
| `src/ovl/st05/title_intro_raid_scenes.c` | 2 | 0 | 0 | 0 | 5 | 0 | 0 | 0 | 5 |
| `src/ovl/st05/roamers_and_spawns.c` | 0 | 5 | 0 | 0 | 1 | 0 | 0 | 0 | 1 |
| `src/ovl/st05/near_actors.c` | 4 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 |
| `src/ovl/st05/talk_npcs.c` | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 1 |
| `src/ovl/st05/companion_attackers.c` | 3 | 0 | 0 | 0 | 1 | 9 | 0 | 1 | 1 |
| `src/ovl/st05/leashed_route_actors.c` | 2 | 0 | 0 | 0 | 1 | 4 | 0 | 0 | 0 |
| `src/ovl/st05/paprika_and_talkers.c` | 3 | 2 | 0 | 8 | 19 | 2 | 0 | 0 | 0 |
| `src/ovl/st05/stage_objects.c` | 6 | 13 | 0 | 10 | 23 | 6 | 0 | 0 | 0 |
| `src/ovl/st05/tossed_object.c` | 0 | 4 | 0 | 0 | 0 | 0 | 0 | 0 | 0 |
| `src/ovl/st05/trial_opening.c` | 0 | 0 | 0 | 0 | 3 | 0 | 0 | 0 | 0 |
| `src/ovl/st05/timed_trial.c` | 0 | 2 | 0 | 0 | 0 | 0 | 0 | 0 | 0 |
| `src/ovl/st06/area_spawns_and_city_hall_scenes.c` | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 3 |
| `src/ovl/st06/intro_scene.c` | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 3 |
| `src/ovl/st06/intro_cue_steps.c` | 0 | 0 | 0 | 0 | 35 | 0 | 0 | 0 | 1 |
| `src/ovl/st06/cutscene_stage_step.c` | 0 | 0 | 0 | 0 | 2 | 0 | 0 | 0 | 0 |
| `src/ovl/st06/license_scene.c` | 0 | 0 | 0 | 1 | 9 | 1 | 0 | 0 | 1 |
| `src/ovl/st06/near_actors.c` | 4 | 4 | 0 | 0 | 1 | 0 | 1 | 0 | 0 |
| `src/ovl/st06/contribution_talkers.c` | 0 | 6 | 0 | 0 | 1 | 0 | 0 | 0 | 1 |
| `src/ovl/st06/contribution_dialogue.c` | 0 | 1 | 0 | 0 | 21 | 0 | 0 | 0 | 0 |
| `src/ovl/st06/charge_and_path_actors.c` | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 1 |
| `src/ovl/st06/path_movers_and_talkers.c` | 0 | 4 | 0 | 0 | 0 | 0 | 0 | 0 | 0 |
| `src/ovl/st06/talk_npc_13.c` | 0 | 4 | 0 | 0 | 0 | 0 | 0 | 0 | 0 |
| `src/ovl/st06/leashed_scene_actors.c` | 0 | 2 | 0 | 3 | 3 | 1 | 0 | 0 | 1 |
| `src/ovl/st06/flyers_and_routes.c` | 0 | 0 | 0 | 0 | 2 | 1 | 0 | 0 | 0 |
| `src/ovl/st07/attract_demo.c` | 0 | 0 | 0 | 1 | 0 | 1 | 0 | 0 | 2 |
| `src/ovl/st08/near_actors.c` | 4 | 4 | 0 | 2 | 11 | 2 | 0 | 0 | 0 |
| `src/ovl/st08/walkers_and_painter.c` | 0 | 1 | 0 | 1 | 3 | 0 | 0 | 0 | 0 |
| `src/ovl/st08/awards_and_trials.c` | 4 | 5 | 0 | 10 | 17 | 3 | 0 | 0 | 0 |
| `src/ovl/st09/stage_entry_and_linked_chaser.c` | 1 | 0 | 0 | 0 | 4 | 0 | 0 | 0 | 0 |
| `src/ovl/st09/ground_attacker.c` | 0 | 0 | 0 | 0 | 1 | 0 | 0 | 0 | 0 |
| `src/ovl/st09/kind_actors.c` | 0 | 0 | 0 | 0 | 1 | 0 | 0 | 0 | 0 |
| `src/ovl/st09/ground_objects.c` | 2 | 1 | 0 | 3 | 8 | 0 | 0 | 0 | 0 |
| `src/ovl/st09/slam_and_throwables.c` | 21 | 2 | 0 | 6 | 9 | 8 | 9 | 0 | 0 |
| `src/ovl/st09/leapers.c` | 2 | 2 | 0 | 0 | 1 | 4 | 0 | 0 | 0 |
| `src/ovl/st0a/near_actors.c` | 4 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 |
| `src/ovl/st0a/woods_boss.c` | 0 | 1 | 0 | 1 | 1 | 0 | 0 | 0 | 1 |
| `src/ovl/st0a/shots_and_particles.c` | 0 | 5 | 0 | 2 | 13 | 1 | 1 | 0 | 0 |
| `src/ovl/st0b/lake_entry_scenes.c` | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 1 |
| `src/ovl/st0b/scene_and_near_actors.c` | 4 | 0 | 0 | 0 | 1 | 0 | 0 | 0 | 2 |
| `src/ovl/st0b/effects_and_shots.c` | 3 | 10 | 0 | 1 | 10 | 1 | 0 | 0 | 0 |
| `src/ovl/st0b/lake_encounter.c` | 1 | 0 | 0 | 1 | 3 | 0 | 0 | 0 | 0 |
| `src/ovl/st0c/subgate_scene_and_near_actors.c` | 5 | 0 | 0 | 1 | 5 | 0 | 0 | 0 | 2 |
| `src/ovl/st0c/turning_and_leashed_actors.c` | 0 | 3 | 0 | 1 | 3 | 0 | 0 | 0 | 2 |
| `src/ovl/st0d/boat_shop_scenes.c` | 0 | 0 | 0 | 0 | 1 | 0 | 0 | 0 | 2 |
| `src/ovl/st0d/near_actors_and_awards.c` | 8 | 7 | 0 | 6 | 3 | 0 | 0 | 0 | 0 |
| `src/ovl/st0e/ruins_actors.c` | 2 | 1 | 0 | 3 | 6 | 0 | 0 | 0 | 0 |
| `src/ovl/st0e/switches_and_objects.c` | 1 | 8 | 0 | 0 | 14 | 0 | 0 | 0 | 0 |
| `src/ovl/st0f/area_spawns_and_near_actors.c` | 4 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 |
| `src/ovl/st10/area_spawns_and_near_actors.c` | 4 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 1 |
| `src/ovl/st10/npcs_and_shooters.c` | 0 | 2 | 0 | 1 | 1 | 0 | 0 | 0 | 2 |
| `src/ovl/st10/walker_and_shots.c` | 0 | 2 | 0 | 0 | 3 | 0 | 0 | 0 | 0 |
| `src/ovl/st10/award_events.c` | 5 | 2 | 0 | 9 | 7 | 5 | 0 | 0 | 0 |
| `src/ovl/st11/area_spawns_and_near_actors.c` | 4 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 |
| `src/ovl/st11/npcs_and_shooters.c` | 0 | 3 | 0 | 1 | 3 | 0 | 0 | 0 | 1 |
| `src/ovl/st12/near_actor_modes.c` | 4 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 |
| `src/ovl/st12/npcs_and_leash_obj.c` | 0 | 1 | 0 | 0 | 1 | 0 | 0 | 0 | 0 |
| `src/ovl/st12/route_facing_actor.c` | 0 | 2 | 0 | 0 | 0 | 0 | 0 | 0 | 0 |
| `src/ovl/st13/stage_entry_and_ruins_foes.c` | 1 | 0 | 0 | 6 | 9 | 4 | 0 | 0 | 0 |
| `src/ovl/st13/objects_and_actors.c` | 7 | 10 | 0 | 3 | 19 | 0 | 0 | 0 | 0 |
| `src/ovl/st13/actor4e0.c` | 0 | 0 | 0 | 0 | 1 | 0 | 0 | 0 | 0 |
| `src/ovl/st13/tile_scripts_boss_trio.c` | 1 | 0 | 0 | 1 | 4 | 0 | 0 | 0 | 0 |
| `src/ovl/st14/stage_entry_and_scene_25.c` | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 1 |
| `src/ovl/st14/lake_scene.c` | 0 | 0 | 0 | 0 | 2 | 1 | 0 | 0 | 1 |
| `src/ovl/st14/stage_objects.c` | 2 | 8 | 0 | 0 | 18 | 0 | 0 | 0 | 0 |
| `src/ovl/st14/actor_attacks.c` | 0 | 0 | 0 | 0 | 1 | 0 | 0 | 0 | 0 |
| `src/ovl/st14/interactive_and_patrol_actors.c` | 2 | 1 | 0 | 3 | 5 | 0 | 0 | 0 | 0 |
| `src/ovl/st14/boss_and_lake_group.c` | 0 | 2 | 0 | 8 | 9 | 2 | 1 | 0 | 0 |
| `src/ovl/st15/epilogue.c` | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 1 |
| `src/ovl/st16/flight_actors_fx.c` | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 1 | 0 |
| `src/ovl/st17/air_battle_parts.c` | 1 | 1 | 0 | 0 | 3 | 0 | 0 | 0 | 0 |
| `src/ovl/st17/part_motion_particles.c` | 0 | 1 | 0 | 1 | 0 | 0 | 0 | 0 | 0 |
| `src/ovl/st17/glow_sparks.c` | 0 | 0 | 0 | 0 | 4 | 0 | 0 | 0 | 1 |
| `src/ovl/st17/point_actors_shots.c` | 1 | 2 | 0 | 1 | 7 | 0 | 0 | 0 | 0 |
| `src/ovl/st17/air_battle_timeline.c` | 0 | 0 | 0 | 0 | 7 | 0 | 0 | 0 | 3 |
| `src/ovl/st17/timeline_and_tint_scenes.c` | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 1 |
| `src/ovl/st18/takeoff.c` | 4 | 0 | 0 | 0 | 2 | 0 | 0 | 0 | 1 |
| `src/ovl/st19/near_actors_and_gun_foes.c` | 4 | 0 | 0 | 1 | 2 | 0 | 0 | 0 | 0 |
| `src/ovl/st19/proximity_actor_shots.c` | 0 | 2 | 0 | 0 | 4 | 0 | 0 | 0 | 0 |
| `src/ovl/st19/awards_and_effects.c` | 4 | 12 | 0 | 10 | 11 | 0 | 0 | 0 | 0 |
| `src/ovl/st19/sparks_and_particles.c` | 3 | 0 | 0 | 0 | 3 | 0 | 0 | 0 | 1 |
| `src/ovl/st19/cutscene_cues.c` | 0 | 0 | 0 | 0 | 1 | 0 | 0 | 0 | 0 |
| `src/ovl/st19/script_actors.c` | 1 | 0 | 0 | 1 | 1 | 1 | 0 | 0 | 0 |
| `src/ovl/st1a/main_gate_scenes.c` | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 1 |
| `src/ovl/st1a/finale_scene.c` | 1 | 0 | 0 | 0 | 4 | 0 | 0 | 0 | 0 |
| `src/ovl/st1a/near_actor_modes.c` | 6 | 0 | 0 | 0 | 2 | 0 | 0 | 0 | 0 |
| `src/ovl/st1a/ground_actors.c` | 3 | 1 | 0 | 8 | 12 | 0 | 0 | 0 | 0 |
| `src/ovl/st1a/foe_combat.c` | 0 | 0 | 0 | 0 | 0 | 4 | 0 | 0 | 0 |
| `src/ovl/st1a/boss_and_shots.c` | 4 | 4 | 0 | 5 | 15 | 0 | 0 | 0 | 0 |
| `src/ovl/st1a/foe_part_pose.c` | 1 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 |
| `src/ovl/st1a/quad_actors_shutters.c` | 5 | 1 | 0 | 11 | 6 | 3 | 0 | 0 | 0 |
| `src/ovl/st1a/effects.c` | 4 | 3 | 0 | 1 | 9 | 0 | 0 | 0 | 0 |
| `src/ovl/st1b/flutter_story_scenes.c` | 0 | 0 | 0 | 0 | 3 | 0 | 0 | 0 | 0 |
| `src/ovl/st1b/near_actor_modes.c` | 4 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 |
| `src/ovl/st1b/npcs_and_scene_anims.c` | 0 | 2 | 0 | 0 | 0 | 0 | 0 | 0 | 0 |
| `src/ovl/st1b/facing_dialogue.c` | 0 | 0 | 0 | 0 | 1 | 0 | 0 | 0 | 0 |
| `src/ovl/st1b/leash_obj.c` | 0 | 1 | 0 | 0 | 1 | 0 | 0 | 0 | 0 |
| `src/ovl/st1b/route_tiles_refill.c` | 2 | 2 | 0 | 1 | 6 | 0 | 0 | 0 | 0 |
| `src/ovl/st1c/museum.c` | 4 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 |
| `src/ovl/st1d/stage_entry_and_path_actor.c` | 3 | 1 | 0 | 11 | 8 | 3 | 0 | 0 | 0 |
| `src/ovl/st1d/linked_obj.c` | 1 | 0 | 0 | 0 | 4 | 0 | 0 | 0 | 0 |
| `src/ovl/st1d/patrol_actors.c` | 0 | 0 | 0 | 1 | 5 | 0 | 0 | 0 | 0 |
| `src/ovl/st1d/gunner_and_patrol.c` | 10 | 1 | 0 | 3 | 19 | 1 | 0 | 0 | 0 |
| `src/ovl/st1d/enemy_shots.c` | 1 | 5 | 0 | 5 | 14 | 0 | 0 | 0 | 0 |
| `src/ovl/st1d/key_door.c` | 1 | 0 | 0 | 1 | 3 | 0 | 0 | 0 | 0 |
| `src/ovl/st1d/interactive_object.c` | 2 | 1 | 0 | 2 | 0 | 0 | 0 | 0 | 0 |
| `src/ovl/st1e/ending_scene.c` | 2 | 0 | 0 | 1 | 1 | 0 | 0 | 0 | 0 |
| `src/ovl/st1e/sprite_scroll_textures.c` | 0 | 0 | 0 | 0 | 1 | 0 | 0 | 0 | 0 |
| **all** | 234 | 200 | 0 | 166 | 519 | 81 | 21 | 2 | 48 |

Raw-offset candidates: 76 lines in `src/ovl/**` match `+ 0xE)`, `[0xE]` or `+ 14)`. Each base was traced to its declaration and
assignment:

| Group | Lines | Sites (file:line, access) | In the verdict? |
| --- | ---: | --- | --- |
| StgRec itself through a byte or kind view | 6 | st13 `tile_scripts_boss_trio.c`:423 store 0, :427 read-u as index `[* 2]`; st03 `hoverers_tile_cubes.c`:1609 store 0, :1613 read-u as index (`record_bytes = (u8 *)rec`); st17 `glow_sparks.c`:343 read-s as table index (`StgRec *groups`); st07 `text.c`:2595 an `s16` halfword read over `f0E`/`f0F` (a 2-byte field of this kind, not the byte) | yes (the first five agree with the table: index reads unsigned, st17's signed); st07's halfword is another field shape, ruled out |
| Another record reached through a link, id lookup or pool allocator (kind not tied to StgRec in the headers) | 36 | id lookup `func_80036294`: st19 `text.c`:3528 store, st1d `text.c`:1168, 1209, 1217, 1223, 1280, 1285 rmw-u; links: st09 `text.c`:549 and st1d `text.c`:1565 read-s (`links->link_a`), st00 `interactive_objects.c`:2252, 2253 and st09 `slam_and_throwables.c`:790, 791 rmw-u (`t->f34`/`f38`), st1a `foe_combat.c`:1511, 1514, 1933, 1981, 2080, 2083 store (`f68`/`f6C`), st05 `leashed_route_actors.c`:729, 780, 977, 1042, 1097, 1165, 1268, 1338, 1359 rmw-u, 1562, 1606 read-s test `& 0x80`, 1567 store; st05 `companion_attackers.c`:878, 929 read-u mask test (`D_801380A0[]`); pool allocators: st0b `lake_encounter.c`:1107, 1116 and st19 `cutscene_cues.c`:1196 store (`func_80031418`) | no: ruled out as of unknown kind (they agree with the table where they test or mask) |
| Pool records written by byte helpers | 11 | `p[0xE] = a` after `func_80031618` (st0b `effects_and_shots.c`:4827, st19 `awards_and_effects.c`:2101, st00 `ruin_objects.c`:3280, st03 `walkers.c`:841, st17 `part_motion_particles.c`:1160, st0a `shots_and_particles.c`:2443); st02 `flight_motion.c`:453 (`emitter`); `Pool_take_classE0_object` st0e `switches_and_objects.c`:396, st14 `stage_objects.c`:454; `func_80031498` st14 `lake_scene.c`:234; and st17 `part_motion_particles.c`:1148 (a comment) | no: effect or small-object pools, other records |
| Sub-records and halfword views (another record at +0xE) | 10 | st14 `boss_and_lake_group.c`:824, 825, 827 (`u16` at StgRec +0x336), st0a `near_actors.c`:838 (+0x336), st05 `roamers_and_spawns.c`:1223 (+0x356), st06 `flyers_and_routes.c`:774 (+0x44E), st02 `flight_motion.c`:1279, 1294, 1306 (`ObjHdr` fx `s16`), st0b `scene_and_near_actors.c`:2614 (waypoint `s16`) | no: not StgRec +0x0E |
| Descriptor-table bytes | 3 | `D_8009884C[f02]` row byte 0xE: st1a `foe_combat.c`:1567, st0b `scene_and_near_actors.c`:2421, st0a `woods_boss.c`:2085 | no: the per-kind descriptor, not the record |
| Declarations | 10 | pad and array bounds `[0xE]`: st09 `ground_attacker.c`:69, st1a `ground_actors.c`:1240, st1a `foe_combat.c`:287, st0b `scene_and_near_actors.c`:2698, st09 `ground_objects.c`:2378, st1a `actor_chaser.c`:297, st18 `text.c`:1125, 1154, st14 `interactive_and_patrol_actors.c`:2520, st15 `text.c`:1117 | no: not accesses |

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

## m7-stmatch2 r1 (2026-11-23)

### `Stg_actor_variant_init`, five copies: FAKEMATCH(D7, edited body) by Carry Q1

The orchestrator answered m7-stmatch1's question (16:42): the temp-free order, `descriptor_flags = desc[0xB];` written as a plain store
ahead of the f1DC / f1D8 / f1DD / sound_latch / fCA stores, is the user's 11-11 Carry Q1 form (the asm loads the byte first, and that
load through the descriptor table cannot move above the may-alias byte stores through `actor`; statement in `docs/hard/hard-m7-remb1f.md`
line 5, precedents `Stg_rowtab_create` m7-rul111a, `func_80104C9C` m7-rul111i, both plain MATCHING). With the temp gone, the one device
left in each body is the D7 hit member pointer held across `func_800322A8` for the damage store, so the five copies are
FAKEMATCH(D7, edited body), Q1 cited in each marker and at the store. st09, st0e and st13 took the st14 body: the `StgVariantRec`
colour / `sound_latch` / `descriptor_flags` / `hit` fields replace their raw `((u8 *)&actor->f66)[1]` byte cast, the `fC8` store and
the raw `(StgSubTail *)((u8 *)actor + 0x348)` view (the asm of the five copies is the same).

| Function | Size | Result |
| --- | ---: | --- |
| st09 `Stg_actor_variant_init` | 408 B | `tools/diff.py` MATCH; functest PASS 8400 checks |
| st0e `Stg_actor_variant_init` | 408 B | MATCH; functest PASS 6912 checks |
| st13 `Stg_actor_variant_init` | 408 B | MATCH; functest PASS 6528 checks |
| st14 `Stg_actor_variant_init` | 408 B | MATCH; functest PASS 2520 checks |
| st1d `Stg_actor_variant_init` | 408 B | MATCH; functest PASS 2520 checks |

### Type-blocked census rows (item 2)

| Function | Size | Best score | Measured or triaged | Result |
| --- | ---: | --- | --- | --- |
| st17 `St17_group_06_step_clips_and_cued_scripts` | 692 B | MATCH, byte-identical (`make check` green with the body unwrapped) | measured | Stays FUNCTIONAL, a question for the orchestrator. The cast `*(u16 *)t += 1` exists only because a struct-field store (`t->f00 += 1`, 17 lines, 688 B: m7-padfields1) lets cc1 hoist the scalar `D_800C4C58` load above it. Read as the scene record's own field, `switch (((SceneRec *)D_800C4C48)->f10)` (`include/scene.h`; D_800C4C58 is Scene_work +0x10), the plain `t->f00 += 1` matches. But the function uses one `SceneRec` field, and a typed view used for one field stays FUNCTIONAL (11-10, 10-26 rule; the st00 +0x384 one-field view). Not committed. |
| st1a `Stg_colour_fade_step`, `Stg_colour_fade_step_alt` | 2 x 436 B | 8 lines (census) | triaged | The "changed callee return type" (retry35b, stageasm42) is `func_800318D8` declared `volatile short` or `long`; m7-calleetype1 shows it is really `void` (zero reads in 209 direct calls), so it is a refused device, not a missing type. |
| st1d `St1d_init_actor_and_child` | 512 B | MATCH through the `s8` view (census) | triaged | Needs `f0E` signed: skipped (`f0E` stays `u8`). |

Every other census row that names a type or field is an overlapping view (R3) or listed in m7-stmatch1's "Rows looked at and left".

## m7-stmatch3 r1 (2026-11-23)

### A typed Scene_work for the overlays: the record type landed, the declaration and st17 did not

- **The record type (`d1a188b691`, struct work, `make check` green, no PS1 byte changed).** `SceneRec` (`include/scene.h`) now covers the whole
  scene record, 0xA8 bytes: main's bss has it from `D_800C4C48` to the next object `D_800C4CF0`, and main's set-up `func_8001DDE4` writes
  f00 (1), f01 (the mode), f04, f08..f0B, f0C, f10, f14 / f18 (`Scene_script_total_frames` / `Scene_script_first_selector_frames`), f1C,
  fA4 (`Scene_script_record_address`) and the 16 slot words f24..f60 (`Scene_slot_actors`). Other fields come from the overlays' uses: f64
  (`D_800C4CAC`, st00) and fA0 (st17's linked record). The rest is padding. st17 `point_actors_shots.c`'s `St17SceneLink` (SceneRec plus fA0)
  is folded into it (`St17_init_stage_actor_and_link`, MATCHING, `make check` green). No field holds a pointer, so C8 needs no native
  definition. The 37 functests of the six units that use `SceneRec` pass with `--only`.
- **The declaration: not made (stop rule).** Under the overlays' existing name, `extern SceneRec D_800C4C48;` cannot go into
  `src/ovl/st17/scene_text_groups.c`. Three FAKEMATCH bodies in that unit use the `u8 D_800C4C48[]` form: `St17_group_09_step_scene_scripts`
  and `St17_group_09_step_timed_text` (`(SceneRec *)D_800C4C48`), and `func_80108A28` (passes `D_800C4C48` as the second argument of `StgFnArgs`,
  `void (StgRec *, void *, void *)` at `src/ovl/st17/scene_text_groups.c`:918, through array-to-pointer decay at :936;
  a scalar `SceneRec` declaration would need `&D_800C4C48` there). A FAKEMATCH
  body may not be edited after promotion (only PC macro swaps and rename-only proofs). A block-scope redeclaration with another type
  would be per function (the brief's stop condition) and is a constraint violation in C. A second name for the record,
  `extern SceneRec Scene_work;`, has no symbol: main's bss label is `D_800C4C48`. Renaming it in `config/symbols.us.main.txt` renames the
  label for every unit (about 70 files). An overlay symbol-file entry is not emitted by splat when no asm refers to the address. So an
  alias needs link tooling: one alias script on each overlay's link (configure.py), and gen_syms.py taking the alias as data at that address.
- **Measured (not committed):** `t->f00 += 1; switch (Scene_work.f10)` with `extern SceneRec Scene_work;` gives the same instructions as
  the original (`tools/diff.py --nonmatching --by-name`: 2 differing lines, both the relocation name `%hi`/`%lo(Scene_work+0x10)` against
  `D_800C4C58`). With an alias symbol at 0x800C4C48 the function would be byte-identical MATCHING.
- st17 `St17_group_06_step_clips_and_cued_scripts` (692 B) stays FUNCTIONAL, with its functest kept and passing (497,102 checks).
- **Item 2:** no other overlay FUNCTIONAL row is blocked only by an untyped real global record. The candidates the scan and the hard
  logs name are: st1a `Stg_place_owner_orbit_sprite` (60 lines, codegen), st17 `St17_draw_sphere_quads` (62 lines, codegen), st00
  `St00_place_at_actor_point` (R3 MATRIX view at StgRec +0x18), st1a `Stg_transition_step` (overlap / PS1_P of a zero f24), st03
  `func_80103CC4` (37 lines, codegen), and st08 `func_801018CC` (1,720 B, big stop). st0b `St0b_init_scene_variant_actor` and st17
  `St17_group_06_step_scene_scripts` are FAKEMATCH already. Game_work, Moji_work and Player_work have no typed overlay declaration:
  `GameWork` and `PL_WORK` are view types over `D_800C1B10` / `D_800B51B0`, and `MojiSlot Moji_work[]` is declared only in the PC's
  `jev_link.c`.

### Appendix: every direct StgRec `f0E` access, by file:line:column (m7-stmatch2 r1, review m7-stmatch1fix-r1 item 2)

Method: the tree of the cited BASE `af1f5f9bdc` (git archive of `src/`, `include/`, `config/` into a scratch dir), `f0E` renamed in
`STG_REC_HEAD_PREFIX` (`include/ovl/stgrec.h`:168, and its offset assert), then `tools/pc/pc_check.py --root` (1,191 error lines in
126 files, as above), then each failing unit compiled again with the same flags and every `error: 'StgRec' has no member named 'f0E'`
kept with its **column**, so two uses on one line are two entries. **1,271 accesses, every one on type `StgRec`** (m7-stmatch2's first totals,
1,276, also counted 5 mentions of `->f0E` inside comments, at st00 `interactive_objects.c`:1648, st09 `slam_and_throwables.c`:212 and :1393,
st0a `shots_and_particles.c`:1989, st14 `boss_and_lake_group.c`:2414; dropped since m7-stmatch3 r1). The access was classified from the source text around that column:
`-s` when the base expression is read through `(s8)` or `*(s8 *)&` (sign-extended, `lb`), else `-u` (the `u8` field, `lbu`);
`r` read, `c` compare (`==` `!=` `<` `>` `<=` `>=` on either side), `st` plain `=` store (width-neutral), `m` read-modify-write
(`|=` `&=` `+=` ... `++` `--`), `A-r:<MACRO>` / `A-st:<MACRO>` an argument of a named pair/quad read or store macro (the access is the
macro's, unsigned). Since m7-stmatch3 r1 (review m7-stmatch2-r1 item 5) the class is read after stepping out through grouping
parentheses, casts and comma operands (a non-last comma operand is a read whose value is dropped; the last takes the group's
context), so `(*(s8 *)&rec->f0E) == 6` (st00 `ruin_objects.c`:1650:27) is `c-s` and `(*(s8 *)&rec->f0E)++` (:1649:23) is `m-s`;
those two are the only changed classes besides the macro split. st09 `slam_and_throwables.c`:1446 has four accesses: :24 `c-s`, :40 `st`,
:57 `r-s` (the `*(s8 *)&r->f0E - 1` read inside the comma's first operand) and :77 `c-s` (the final `== 0`); :57 stays `r-s`.
Totals: A-r:PS1_GET_BYTE_QUAD_WORD 1, A-r:STG_GET_BYTE_PAIR_HALF 1, A-st:PS1_SET_BYTE_QUAD 2, A-st:PS1_SET_BYTE_QUAD_WORD 1,
A-st:STG_SET_BYTE_PAIR 4, A-st:STG_SET_BYTE_QUAD 41, c-s 166, m-s 21, m-u 81, r-s 200, r-u 234, st 519 (1,271; the per-file table
above has the same figures).
No compare reads `f0E` unsigned; the unsigned reads are the arithmetic and index reads of the main table.

- `src/ovl/shl_05/landing_shot.c`: 94:11 st, 133:11 m-u, 466:10 st
- `src/ovl/shl_09/attached_effect.c`: 68:10 st, 167:10 st, 225:27 r-s, 234:26 r-s, 236:24 r-u, 237:10 st
- `src/ovl/shl_0d/segmented_beam.c`: 59:10 st
- `src/ovl/st00/scene_cues.c`: 1039:29 r-u, 1199:22 st, 1201:22 st, 1207:22 st, 1209:22 st
- `src/ovl/st00/charging_actors.c`: 732:18 st
- `src/ovl/st00/interactive_objects.c`: 351:64 r-s, 355:50 r-u, 359:33 c-s, 367:46 r-u, 600:58 c-s, 807:37 st, 822:41 st, 824:41 st, 1648:27 r-u, 1649:41 r-u, 1652:27 r-u, 1653:41 r-u, 1673:39 r-u, 1673:77 r-u, 1893:58 r-u, 1896:58 r-u, 1906:107 r-u, 1906:172 r-u, 1910:56 m-s, 1911:56 m-s, 1919:107 r-u, 1919:172 r-u, 1923:56 m-s, 1924:56 m-s, 1929:52 m-u, 1930:52 m-u, 1982:58 r-u, 1985:58 r-u, 1995:107 r-u, 1995:172 r-u, 1999:56 m-s, 2000:56 m-s, 2008:107 r-u, 2008:172 r-u, 2012:56 m-s, 2013:56 m-s, 2018:52 m-u, 2019:52 m-u
- `src/ovl/st00/scene_actors.c`: 1272:10 st, 1300:10 st, 1332:14 st, 1901:14 st, 2551:10 st, 2587:10 m-u, 2960:16 r-u, 3023:14 r-u, 3024:14 m-u, 3127:18 r-u, 3165:14 m-u, 3213:14 m-u, 3312:14 m-u, 3359:22 m-u, 3374:18 m-u, 3380:18 m-u, 3384:20 r-u, 3441:18 st, 3441:30 r-u
- `src/ovl/st00/ruin_objects.c`: 1389:15 r-u, 1412:48 A-st:STG_SET_BYTE_QUAD, 1623:10 st, 1636:50 r-s, 1637:50 r-s, 1638:42 r-s, 1639:42 r-s, 1640:42 r-s, 1641:42 r-s, 1643:50 r-s, 1644:50 r-s, 1645:42 r-s, 1646:42 r-s, 1647:42 r-s, 1648:42 r-s, 1649:23 m-s, 1650:27 c-s, 3242:43 r-s, 4146:17 r-u, 4147:10 st
- `src/ovl/st02/flight_motion.c`: 414:51 r-s
- `src/ovl/st03/area_spawns_and_forest_scenes.c`: 2001:20 st, 2040:38 st, 2066:42 st, 2086:34 st, 2232:34 st, 2257:38 st
- `src/ovl/st03/near_actors.c`: 1668:118 r-s, 1686:49 r-s, 1688:58 r-s, 1689:79 r-s, 1690:72 r-s, 2001:31 r-u, 2064:34 r-u, 2282:18 r-u, 2496:22 r-u
- `src/ovl/st03/forest_dialog_partner.c`: 288:14 st, 389:47 r-s
- `src/ovl/st03/talk_npcs.c`: 832:60 r-s, 846:64 r-s
- `src/ovl/st03/leash_objects.c`: 568:31 r-s, 586:10 st
- `src/ovl/st03/walkers.c`: 803:43 r-s
- `src/ovl/st03/hoverers_tile_cubes.c`: 1422:10 st, 1464:18 st, 1481:14 st, 1505:14 st, 1505:25 r-u, 1506:22 c-s, 1515:18 st
- `src/ovl/st04/area_spawns_and_near_actors.c`: 936:56 A-st:STG_SET_BYTE_QUAD, 1232:31 r-u, 1294:34 r-u, 1512:18 r-u, 1716:22 r-u
- `src/ovl/st04/gate_tour_actors.c`: 1997:64 r-s, 2000:55 r-u, 2005:37 c-s, 2006:46 r-u
- `src/ovl/st04/awards.c`: 283:39 c-s, 284:65 r-s, 432:30 c-s, 562:69 r-s, 565:55 r-u, 570:37 c-s, 571:46 r-u, 616:26 c-s
- `src/ovl/st05/title_intro_raid_scenes.c`: 192:34 st, 379:48 A-st:STG_SET_BYTE_QUAD, 515:21 st, 530:18 st, 644:48 A-st:STG_SET_BYTE_QUAD, 693:57 A-st:STG_SET_BYTE_QUAD, 772:56 A-st:STG_SET_BYTE_QUAD, 1183:16 st, 1183:29 r-u, 1279:20 st, 1279:37 r-u, 1367:56 A-st:STG_SET_BYTE_QUAD
- `src/ovl/st05/roamers_and_spawns.c`: 421:44 st, 458:48 A-st:STG_SET_BYTE_QUAD, 2466:130 r-s, 2485:52 r-s, 2488:61 r-s, 2490:82 r-s, 2492:71 r-s
- `src/ovl/st05/near_actors.c`: 828:31 r-u, 889:34 r-u, 1107:18 r-u, 1297:22 r-u
- `src/ovl/st05/talk_npcs.c`: 1008:58 A-st:STG_SET_BYTE_QUAD
- `src/ovl/st05/companion_attackers.c`: 444:23 r-u, 455:23 r-u, 544:61 r-u, 809:18 m-u, 841:18 m-u, 843:18 m-u, 876:14 m-u, 901:18 m-u, 922:14 m-u, 931:54 st, 949:18 m-u, 956:18 m-u, 958:18 m-u, 1187:80 A-r:PS1_GET_BYTE_QUAD_WORD, 1186:120 A-st:PS1_SET_BYTE_QUAD_WORD
- `src/ovl/st05/leashed_route_actors.c`: 462:29 r-u, 462:53 r-u, 465:44 m-u, 467:48 m-u, 474:44 m-u, 476:48 m-u, 1399:12 st
- `src/ovl/st05/paprika_and_talkers.c`: 842:10 st, 856:21 r-u, 859:10 st, 867:22 st, 874:22 st, 881:18 st, 888:18 st, 895:18 st, 898:18 st, 927:12 st, 927:25 r-u, 933:20 c-s, 937:20 c-s, 939:16 st, 944:20 c-s, 948:27 c-s, 1007:18 st, 1127:14 st, 1142:25 r-u, 1143:14 st, 1149:30 c-s, 1152:22 st, 1155:30 c-s, 1158:37 c-s, 1169:22 st, 1177:22 st, 1185:22 st, 1208:14 st, 1304:14 st, 1335:30 r-s, 1337:22 m-u, 1347:18 m-u, 1349:76 r-s, 1364:18 c-s
- `src/ovl/st05/stage_objects.c`: 850:39 r-s, 863:39 r-s, 2622:10 st, 2653:23 r-u, 2655:10 st, 2693:14 st, 2697:14 st, 2725:17 m-u, 2758:14 st, 3216:27 r-u, 3943:18 st, 3945:18 st, 3949:14 st, 3960:32 r-s, 4026:32 r-s, 4618:10 st, 4654:10 m-u, 6303:34 r-s, 6607:29 r-s, 6617:30 st, 6627:18 m-u, 7667:14 st, 7689:36 r-s, 7691:18 st, 7701:18 st, 7706:37 r-s, 7708:18 st, 7957:18 st, 7968:18 st, 7973:26 c-s, 7975:18 st, 7978:18 st, 7978:37 r-s, 7982:26 c-s, 7983:18 st, 7983:37 r-s, 8075:18 st, 8081:22 c-s, 8083:18 st, 8086:18 m-u, 8091:22 c-s, 8092:18 m-u, 8162:16 st, 8171:18 st, 8177:22 c-s, 8178:18 m-u, 8461:64 r-s, 8464:55 r-u, 8469:37 c-s, 8470:46 r-u, 8535:39 c-s, 8536:65 r-s, 8695:30 c-s, 8815:64 r-s, 8818:55 r-u, 8823:37 c-s, 8824:46 r-u, 8868:30 c-s
- `src/ovl/st05/tossed_object.c`: 875:76 r-s, 877:76 r-s, 879:76 r-s, 910:70 r-s
- `src/ovl/st05/trial_opening.c`: 925:14 st, 1046:10 st, 1182:18 st
- `src/ovl/st05/timed_trial.c`: 887:46 r-s, 896:32 r-s
- `src/ovl/st06/area_spawns_and_city_hall_scenes.c`: 123:58 A-st:STG_SET_BYTE_QUAD, 128:58 A-st:STG_SET_BYTE_QUAD, 539:73 A-st:STG_SET_BYTE_QUAD
- `src/ovl/st06/intro_scene.c`: 261:50 A-st:STG_SET_BYTE_QUAD, 316:54 A-st:STG_SET_BYTE_QUAD, 518:42 A-st:STG_SET_BYTE_QUAD
- `src/ovl/st06/intro_cue_steps.c`: 502:32 st, 517:44 st, 540:44 st, 553:46 st, 573:46 st, 634:32 st, 682:16 st, 703:44 st, 719:50 st, 732:50 st, 768:44 st, 771:44 st, 781:44 st, 796:44 st, 802:44 st, 816:44 st, 831:44 st, 846:44 st, 893:32 st, 908:44 st, 931:44 st, 970:46 st, 990:46 st, 1049:32 st, 1097:16 st, 1118:44 st, 1135:32 st, 1184:44 st, 1187:44 st, 1197:44 st, 1212:44 st, 1218:44 st, 1232:44 st, 1247:44 st, 1262:44 st, 1294:42 A-st:STG_SET_BYTE_QUAD
- `src/ovl/st06/cutscene_stage_step.c`: 236:38 st, 285:34 st
- `src/ovl/st06/license_scene.c`: 37:17 st, 41:17 m-u, 43:25 c-s, 285:25 st, 314:29 st, 338:25 st, 374:25 st, 446:25 st, 461:25 st, 595:75 st, 621:77 st, 679:42 A-st:STG_SET_BYTE_QUAD
- `src/ovl/st06/near_actors.c`: 180:21 st, 186:31 m-s, 977:29 r-u, 1035:28 r-u, 1240:16 r-u, 1438:18 r-u, 2246:43 r-s, 2282:35 r-s, 2294:35 r-s, 2336:39 r-s
- `src/ovl/st06/contribution_talkers.c`: 164:58 A-st:STG_SET_BYTE_QUAD, 342:35 r-s, 377:35 r-s, 389:35 r-s, 430:39 r-s, 539:35 r-s, 580:39 r-s, 624:16 st
- `src/ovl/st06/contribution_dialogue.c`: 52:24 st, 58:28 st, 63:28 st, 70:24 st, 102:20 st, 118:20 st, 133:20 st, 148:20 st, 163:20 st, 178:20 st, 193:20 st, 202:24 st, 208:24 st, 215:24 st, 226:24 st, 231:24 st, 236:24 st, 250:28 st, 255:28 st, 262:24 st, 272:20 st, 282:43 r-s
- `src/ovl/st06/charge_and_path_actors.c`: 555:50 A-st:STG_SET_BYTE_QUAD
- `src/ovl/st06/path_movers_and_talkers.c`: 870:39 r-s, 906:35 r-s, 917:35 r-s, 958:39 r-s
- `src/ovl/st06/talk_npc_13.c`: 187:35 r-s, 221:35 r-s, 232:35 r-s, 273:35 r-s
- `src/ovl/st06/leashed_scene_actors.c`: 119:12 st, 211:16 st, 211:33 c-s, 214:20 c-s, 441:24 m-u, 442:32 c-s, 443:28 st, 478:54 A-st:STG_SET_BYTE_QUAD, 751:35 r-s, 763:35 r-s
- `src/ovl/st06/flyers_and_routes.c`: 1284:15 st, 2821:8 st, 2860:8 m-u
- `src/ovl/st07/attract_demo.c`: 1353:16 c-s, 2505:30 A-st:STG_SET_BYTE_PAIR, 2546:17 m-u, 2570:34 A-st:STG_SET_BYTE_PAIR
- `src/ovl/st08/near_actors.c`: 165:25 st, 180:25 st, 190:25 st, 217:25 st, 225:25 st, 234:25 st, 241:25 st, 252:25 st, 276:25 st, 522:29 r-u, 585:28 r-u, 800:16 r-u, 1004:18 r-u, 1875:24 st, 1880:20 m-u, 1881:60 r-s, 1882:71 r-s, 1885:28 c-s, 1894:24 st, 1899:20 m-u, 1900:60 r-s, 1901:71 r-s, 1904:28 c-s
- `src/ovl/st08/walkers_and_painter.c`: 349:16 st, 747:17 c-s, 752:8 st, 837:36 r-s, 854:10 st
- `src/ovl/st08/awards_and_trials.c`: 874:16 st, 934:21 c-s, 938:21 st, 948:17 st, 953:17 st, 971:17 st, 981:17 st, 991:17 st, 1436:16 st, 1447:16 st, 1452:24 c-s, 1454:16 st, 1457:16 st, 1457:33 r-s, 1461:24 c-s, 1462:16 st, 1462:33 r-s, 1558:16 st, 1563:20 c-s, 1565:16 st, 1568:16 m-u, 1572:20 c-s, 1573:16 m-u, 1643:16 st, 1652:16 st, 1657:20 c-s, 1658:16 m-u, 1926:60 r-s, 1929:53 r-u, 1933:35 c-s, 1934:44 r-u, 2000:28 r-s, 2142:28 c-s, 2256:65 r-s, 2259:53 r-u, 2263:35 c-s, 2264:44 r-u, 2309:24 c-s, 2884:20 st
- `src/ovl/st09/stage_entry_and_linked_chaser.c`: 1894:29 r-u, 2056:22 st, 2058:22 st, 2064:22 st, 2066:22 st
- `src/ovl/st09/ground_attacker.c`: 615:18 st
- `src/ovl/st09/kind_actors.c`: 841:16 st
- `src/ovl/st09/ground_objects.c`: 161:64 r-s, 165:50 r-u, 169:33 c-s, 177:46 r-u, 402:58 c-s, 945:16 st, 964:17 c-s, 1008:12 st, 1011:12 st, 1707:16 st, 1712:16 st, 3277:37 st, 3292:41 st, 3294:41 st
- `src/ovl/st09/slam_and_throwables.c`: 212:27 r-u, 213:41 r-u, 216:27 r-u, 217:41 r-u, 237:39 r-u, 237:77 r-u, 482:28 r-u, 486:28 r-u, 499:39 r-u, 499:77 r-u, 503:46 m-s, 504:46 m-s, 516:39 r-u, 516:77 r-u, 520:46 m-s, 521:46 m-s, 529:38 m-u, 530:38 m-u, 584:28 r-u, 588:28 r-u, 601:39 r-u, 601:77 r-u, 605:46 m-s, 606:46 m-s, 618:39 r-u, 618:77 r-u, 622:46 m-s, 623:46 m-s, 631:38 m-u, 632:38 m-u, 851:8 st, 887:8 m-u, 1313:12 st, 1326:12 st, 1342:12 st, 1393:26 c-s, 1393:54 m-s, 1393:72 c-s, 1403:22 st, 1446:24 c-s, 1446:40 st, 1446:57 r-s, 1446:77 c-s, 1456:20 st, 1499:24 c-s, 1499:40 st, 1499:57 r-s, 1499:77 c-s, 1509:20 st, 1549:14 r-u, 1612:14 r-u, 1613:14 m-u, 1725:18 r-u, 1763:14 m-u, 1812:12 m-u
- `src/ovl/st09/leapers.c`: 173:12 m-u, 220:20 m-u, 235:16 m-u, 241:16 m-u, 245:18 r-u, 302:16 st, 302:26 r-u, 399:43 r-s, 505:32 r-s
- `src/ovl/st0a/near_actors.c`: 1199:29 r-u, 1262:28 r-u, 1480:16 r-u, 1695:18 r-u
- `src/ovl/st0a/woods_boss.c`: 1001:47 r-s, 1014:31 c-s, 1273:42 A-st:STG_SET_BYTE_QUAD, 3431:15 st
- `src/ovl/st0a/shots_and_particles.c`: 689:16 st, 691:16 st, 695:12 st, 706:30 r-s, 780:148 r-s, 861:8 st, 1454:8 st, 1490:8 m-u, 1909:12 st, 1922:12 st, 1938:12 st, 1989:26 c-s, 1989:54 m-s, 1989:72 c-s, 1999:22 st, 2043:26 r-s, 2044:52 st, 2054:20 st, 2097:26 r-s, 2098:52 st, 2108:20 st, 2407:43 r-s
- `src/ovl/st0b/lake_entry_scenes.c`: 261:52 A-st:STG_SET_BYTE_QUAD
- `src/ovl/st0b/scene_and_near_actors.c`: 137:46 A-st:STG_SET_BYTE_QUAD, 741:46 A-st:STG_SET_BYTE_QUAD, 2013:16 st, 3483:31 r-u, 3546:34 r-u, 3764:18 r-u, 3979:22 r-u
- `src/ovl/st0b/effects_and_shots.c`: 715:10 st, 725:32 r-s, 954:14 r-u, 956:21 r-u, 960:18 r-u, 1880:43 r-s, 2467:54 r-s, 2475:50 r-s, 2935:18 st, 2937:18 st, 2941:14 st, 2952:32 r-s, 3022:63 r-s, 3107:10 st, 3463:10 st, 3499:10 m-u, 4360:10 st, 4425:22 st, 4438:18 st, 4458:26 c-s, 4483:14 st, 4788:43 r-s, 4917:60 r-s, 4920:56 r-s, 4925:56 r-s
- `src/ovl/st0b/lake_encounter.c`: 854:40 st, 1485:14 st, 1489:14 st, 1489:31 r-u, 1491:23 c-s
- `src/ovl/st0c/subgate_scene_and_near_actors.c`: 91:73 A-st:STG_SET_BYTE_QUAD, 107:25 st, 123:36 st, 148:36 st, 219:77 A-st:STG_SET_BYTE_QUAD, 617:14 st, 622:14 st, 622:25 r-u, 624:23 c-s, 1575:31 r-u, 1632:34 r-u, 1837:18 r-u, 2037:22 r-u
- `src/ovl/st0c/turning_and_leashed_actors.c`: 780:47 r-s, 793:31 c-s, 1052:48 A-st:STG_SET_BYTE_QUAD, 1450:52 A-st:PS1_SET_BYTE_QUAD, 1787:18 st, 1789:18 st, 1793:14 st, 1804:32 r-s, 1865:116 r-s
- `src/ovl/st0d/boat_shop_scenes.c`: 495:52 A-st:STG_SET_BYTE_QUAD, 910:52 A-st:STG_SET_BYTE_QUAD, 2625:10 st
- `src/ovl/st0d/near_actors_and_awards.c`: 236:26 st, 246:26 st, 268:22 c-s, 292:18 st, 372:41 r-s, 375:42 r-s, 565:31 r-u, 627:34 r-u, 842:18 r-u, 1055:22 r-u, 1994:26 r-s, 2692:23 r-s, 3127:64 r-s, 3130:55 r-u, 3134:37 c-s, 3135:46 r-u, 3207:30 c-s, 3208:73 r-s, 3367:30 c-s, 3484:69 r-s, 3487:55 r-u, 3491:37 c-s, 3492:46 r-u, 3538:26 c-s
- `src/ovl/st0e/ruins_actors.c`: 116:64 r-s, 120:58 r-u, 125:33 c-s, 133:46 r-u, 350:58 c-s, 1042:18 st, 1059:19 c-s, 1104:14 st, 1107:14 st, 1802:16 st, 1807:16 st, 3630:10 st
- `src/ovl/st0e/switches_and_objects.c`: 528:18 st, 569:22 st, 584:22 st, 682:40 r-s, 683:26 st, 709:38 st, 715:34 st, 723:30 st, 727:38 st, 753:52 r-s, 761:17 r-u, 805:32 r-s, 806:111 r-s, 817:48 r-s, 818:51 r-s, 835:52 r-s, 836:55 r-s, 905:14 st, 1079:10 st, 1332:16 st, 1953:28 st, 1972:27 st, 2575:10 st
- `src/ovl/st0f/area_spawns_and_near_actors.c`: 753:29 r-u, 817:28 r-u, 1038:16 r-u, 1242:18 r-u
- `src/ovl/st10/area_spawns_and_near_actors.c`: 374:56 A-st:STG_SET_BYTE_QUAD, 1311:31 r-u, 1374:34 r-u, 1595:18 r-u, 1808:22 r-u
- `src/ovl/st10/npcs_and_shooters.c`: 937:47 r-s, 950:31 c-s, 1209:48 A-st:STG_SET_BYTE_QUAD, 1605:52 A-st:PS1_SET_BYTE_QUAD, 1961:37 r-s, 1981:10 st
- `src/ovl/st10/walker_and_shots.c`: 1005:18 st, 1007:18 st, 1011:14 st, 1022:32 r-s, 1082:142 r-s
- `src/ovl/st10/award_events.c`: 233:18 st, 244:18 st, 249:22 c-s, 251:18 st, 254:18 m-u, 258:22 c-s, 259:18 m-u, 376:18 st, 381:22 c-s, 383:18 st, 386:18 m-u, 390:22 c-s, 391:18 m-u, 461:16 st, 470:18 st, 475:22 c-s, 476:18 m-u, 778:64 r-s, 781:55 r-u, 785:37 c-s, 786:46 r-u, 847:26 r-u, 998:30 c-s, 1112:69 r-s, 1115:55 r-u, 1119:37 c-s, 1120:46 r-u, 1165:26 c-s
- `src/ovl/st11/area_spawns_and_near_actors.c`: 928:31 r-u, 992:34 r-u, 1221:18 r-u, 1438:22 r-u
- `src/ovl/st11/npcs_and_shooters.c`: 906:47 r-s, 919:31 c-s, 1176:48 A-st:STG_SET_BYTE_QUAD, 1763:18 st, 1765:18 st, 1769:14 st, 1780:32 r-s, 1846:116 r-s
- `src/ovl/st12/near_actor_modes.c`: 330:31 r-u, 393:34 r-u, 612:18 r-u, 826:22 r-u
- `src/ovl/st12/npcs_and_leash_obj.c`: 756:36 r-s, 773:10 st
- `src/ovl/st12/route_facing_actor.c`: 554:41 r-s, 557:42 r-s
- `src/ovl/st13/stage_entry_and_ruins_foes.c`: 1039:10 st, 1073:21 r-u, 1074:14 st, 1141:10 st, 1177:10 m-u, 1615:14 st, 1628:14 st, 1644:14 st, 1699:26 c-s, 1699:44 m-u, 1699:67 c-s, 1709:22 st, 1756:26 c-s, 1756:44 m-u, 1756:67 c-s, 1766:22 st, 1813:26 c-s, 1813:44 m-u, 1813:67 c-s, 1823:22 st
- `src/ovl/st13/objects_and_actors.c`: 544:18 st, 585:22 st, 600:22 st, 708:40 r-s, 709:26 st, 735:38 st, 741:34 st, 749:30 st, 753:38 st, 781:52 r-s, 789:17 r-u, 838:32 r-s, 839:111 r-s, 850:48 r-s, 851:51 r-s, 868:52 r-s, 869:55 r-s, 954:14 st, 1146:10 st, 1410:16 st, 1933:28 st, 1952:27 st, 2434:31 r-u, 2496:34 r-u, 2711:18 r-u, 2913:22 r-u, 3846:64 r-s, 3850:55 r-u, 3855:33 c-s, 3863:46 r-u, 4091:58 c-s, 4671:18 st, 4692:17 c-s, 4738:14 st, 4741:14 st, 5483:16 st, 5488:16 st, 6477:31 r-s, 6495:10 st
- `src/ovl/st13/actor4e0.c`: 1532:10 st
- `src/ovl/st13/tile_scripts_boss_trio.c`: 267:18 st, 284:14 st, 310:14 st, 310:25 r-u, 311:22 c-s, 320:18 st
- `src/ovl/st14/stage_entry_and_scene_25.c`: 274:56 A-st:STG_SET_BYTE_QUAD
- `src/ovl/st14/lake_scene.c`: 77:77 A-st:STG_SET_BYTE_QUAD, 174:16 st, 178:16 m-u, 201:14 st
- `src/ovl/st14/stage_objects.c`: 589:18 st, 630:22 st, 645:22 st, 748:40 r-s, 749:26 st, 775:38 st, 781:34 st, 789:30 st, 793:38 st, 820:52 r-s, 828:17 r-u, 876:32 r-s, 877:111 r-s, 888:48 r-s, 889:51 r-s, 906:52 r-s, 907:55 r-s, 991:14 st, 1178:10 st, 1437:16 st, 1779:28 st, 1798:27 st, 2472:10 st, 2718:29 r-u, 2882:22 st, 2884:22 st, 2890:22 st, 2892:22 st
- `src/ovl/st14/actor_attacks.c`: 603:18 st
- `src/ovl/st14/interactive_and_patrol_actors.c`: 156:64 r-s, 160:55 r-u, 166:33 c-s, 174:46 r-u, 399:58 c-s, 971:18 st, 993:17 c-s, 1039:14 st, 1042:14 st, 1773:16 st, 1778:16 st
- `src/ovl/st14/boss_and_lake_group.c`: 1111:14 m-u, 1118:16 c-s, 1139:16 c-s, 1852:10 st, 1888:10 m-u, 2334:14 st, 2347:14 st, 2363:14 st, 2414:26 c-s, 2414:54 m-s, 2414:72 c-s, 2424:22 st, 2476:26 c-s, 2476:44 st, 2476:63 r-s, 2476:85 c-s, 2486:22 st, 2537:26 c-s, 2537:44 st, 2537:63 r-s, 2537:85 c-s, 2547:22 st
- `src/ovl/st15/epilogue.c`: 1073:30 A-st:STG_SET_BYTE_PAIR
- `src/ovl/st16/flight_actors_fx.c`: 131:80 A-r:STG_GET_BYTE_PAIR_HALF
- `src/ovl/st17/air_battle_parts.c`: 67:16 st, 73:44 r-s, 74:29 r-u, 75:16 st, 78:24 st
- `src/ovl/st17/part_motion_particles.c`: 362:26 c-s, 1119:43 r-s
- `src/ovl/st17/glow_sparks.c`: 65:48 A-st:STG_SET_BYTE_QUAD, 73:14 st, 79:14 st, 84:14 st, 92:14 st
- `src/ovl/st17/point_actors_shots.c`: 1759:16 st, 1800:12 st, 2453:18 st, 2455:18 st, 2459:14 st, 2470:32 r-s, 2534:97 r-s, 2621:10 st, 3368:41 c-s, 3994:18 r-u, 3995:10 st
- `src/ovl/st17/air_battle_timeline.c`: 154:21 st, 521:21 st, 593:16 st, 643:20 st, 772:50 st, 789:50 st, 806:46 st, 949:52 A-st:STG_SET_BYTE_QUAD, 1593:58 A-st:STG_SET_BYTE_QUAD, 2172:58 A-st:STG_SET_BYTE_QUAD
- `src/ovl/st17/timeline_and_tint_scenes.c`: 734:52 A-st:STG_SET_BYTE_QUAD
- `src/ovl/st18/takeoff.c`: 492:26 A-st:STG_SET_BYTE_PAIR, 760:31 r-u, 761:18 st, 766:27 r-u, 767:18 st, 772:44 r-u, 1095:45 r-u
- `src/ovl/st19/near_actors_and_gun_foes.c`: 528:29 r-u, 591:28 r-u, 806:16 r-u, 1019:18 r-u, 1821:20 c-s, 1831:8 st, 2770:16 st
- `src/ovl/st19/proximity_actor_shots.c`: 1192:16 st, 1194:16 st, 1198:12 st, 1209:30 r-s, 1276:32 r-s, 1364:8 st
- `src/ovl/st19/awards_and_effects.c`: 1083:16 st, 1094:16 st, 1100:24 c-s, 1102:16 st, 1105:16 st, 1105:33 r-s, 1109:24 c-s, 1110:16 st, 1110:33 r-s, 1219:16 st, 1224:24 c-s, 1226:16 st, 1229:16 st, 1229:33 r-s, 1233:24 c-s, 1234:16 st, 1234:33 r-s, 1318:16 st, 1323:24 c-s, 1324:16 st, 1324:33 r-s, 1604:60 r-s, 1607:53 r-u, 1611:35 c-s, 1612:44 r-u, 1676:39 c-s, 1677:65 r-s, 1823:28 c-s, 1938:65 r-s, 1941:53 r-u, 1945:35 c-s, 1946:44 r-u, 1992:24 c-s, 2063:43 r-s, 2186:43 r-s, 2189:39 r-s, 2194:39 r-s
- `src/ovl/st19/sparks_and_particles.c`: 529:12 st, 529:21 r-u, 542:14 st, 542:26 r-u, 569:31 r-u, 630:10 st, 816:46 A-st:STG_SET_BYTE_QUAD
- `src/ovl/st19/cutscene_cues.c`: 1222:18 st
- `src/ovl/st19/script_actors.c`: 571:12 m-u, 833:14 st, 833:25 r-u, 836:19 c-s
- `src/ovl/st1a/main_gate_scenes.c`: 329:52 A-st:STG_SET_BYTE_QUAD
- `src/ovl/st1a/finale_scene.c`: 1269:29 r-u, 1434:22 st, 1436:22 st, 1442:22 st, 1444:22 st
- `src/ovl/st1a/near_actor_modes.c`: 536:18 st, 881:34 r-u, 938:43 r-u, 1146:18 r-u, 1355:28 r-u, 2178:18 r-u, 2185:12 st, 2185:26 r-u
- `src/ovl/st1a/ground_actors.c`: 35:16 st, 169:20 st, 172:24 c-s, 180:20 st, 180:34 r-u, 320:64 r-s, 324:50 r-u, 328:33 c-s, 336:46 r-u, 551:58 c-s, 2382:26 st, 2384:30 c-s, 2393:30 st, 2404:30 c-s, 2409:30 st, 2412:37 c-s, 2425:30 st, 2444:30 c-s, 2450:30 st, 2454:37 c-s, 2491:30 st, 2520:14 st, 2550:14 st, 2579:14 st
- `src/ovl/st1a/foe_combat.c`: 969:10 m-u, 1918:21 m-u, 1967:21 m-u, 1984:21 m-u
- `src/ovl/st1a/boss_and_shots.c`: 1472:17 st, 1539:21 st, 1541:21 st, 1545:17 st, 1556:35 r-s, 1623:139 r-s, 1701:10 st, 1735:21 r-u, 1736:14 st, 1805:14 st, 1818:14 st, 1834:14 st, 1900:23 r-u, 1903:21 st, 1915:25 st, 1961:26 c-s, 1961:44 st, 1961:63 r-s, 1961:85 c-s, 1971:22 st, 2017:26 c-s, 2017:44 st, 2017:63 r-s, 2017:85 c-s, 2027:22 st, 2374:25 c-s, 3330:44 r-u, 3335:44 r-u
- `src/ovl/st1a/foe_part_pose.c`: 81:39 r-u
- `src/ovl/st1a/quad_actors_shutters.c`: 1440:38 c-s, 1443:46 r-u, 1444:30 st, 1494:38 c-s, 1497:46 r-u, 1498:30 st, 1548:38 c-s, 1551:46 r-u, 1552:30 st, 1578:25 c-s, 1581:17 m-u, 1582:25 c-s, 1598:25 c-s, 1601:17 m-u, 1602:25 c-s, 1608:21 c-s, 1652:38 c-s, 1655:46 r-u, 1656:30 st, 1677:10 st, 1677:21 r-u, 1679:18 c-s, 1698:24 m-u, 1699:36 c-s, 1717:25 r-s, 1743:13 st
- `src/ovl/st1a/effects.c`: 82:28 c-s, 85:28 r-u, 86:16 st, 153:20 st, 180:58 r-u, 181:10 st, 242:51 r-s, 258:13 st, 350:19 r-u, 353:14 st, 353:25 r-u, 379:12 st, 398:16 st, 422:20 st, 818:13 st, 1424:44 r-s, 1427:44 r-s
- `src/ovl/st1b/flutter_story_scenes.c`: 925:16 st, 1134:23 st, 1231:16 st
- `src/ovl/st1b/near_actor_modes.c`: 245:31 r-u, 304:34 r-u, 524:18 r-u, 738:22 r-u
- `src/ovl/st1b/npcs_and_scene_anims.c`: 578:58 r-s, 581:40 r-s
- `src/ovl/st1b/facing_dialogue.c`: 85:18 st
- `src/ovl/st1b/leash_obj.c`: 308:44 r-s, 326:10 st
- `src/ovl/st1b/route_tiles_refill.c`: 395:41 r-s, 398:42 r-s, 641:10 st, 681:18 st, 698:14 st, 717:14 st, 717:25 r-u, 718:22 c-s, 727:18 st, 806:10 st, 810:42 r-u
- `src/ovl/st1c/museum.c`: 335:29 r-u, 398:28 r-u, 617:16 r-u, 822:18 r-u
- `src/ovl/st1d/stage_entry_and_path_actor.c`: 210:16 st, 233:16 st, 427:28 c-s, 904:37 c-s, 911:22 c-s, 912:28 r-u, 913:54 r-s, 914:20 m-u, 916:20 m-u, 920:20 m-u, 948:26 c-s, 954:21 st, 954:35 r-u, 958:21 st, 958:36 r-u, 992:43 c-s, 1042:36 st, 1069:36 st, 1097:32 st, 1124:32 st, 1166:29 c-s, 1203:29 c-s, 1215:29 c-s, 1247:21 c-s, 1267:22 c-s, 1283:30 c-s
- `src/ovl/st1d/linked_obj.c`: 1260:29 r-u, 1421:22 st, 1423:22 st, 1429:22 st, 1431:22 st
- `src/ovl/st1d/patrol_actors.c`: 545:18 st, 869:14 st, 1558:18 st, 1577:17 c-s, 1621:14 st, 1624:14 st
- `src/ovl/st1d/gunner_and_patrol.c`: 176:16 st, 181:16 st, 330:10 m-u, 383:21 r-u, 405:40 st, 406:59 st, 453:25 r-u, 524:23 r-u, 530:23 r-u, 536:23 r-u, 542:23 r-u, 559:16 r-u, 911:26 st, 913:34 c-s, 923:30 st, 934:27 r-u, 940:30 st, 958:30 st, 975:27 r-u, 981:30 st, 1021:30 st, 1050:14 st, 1080:14 st, 1109:14 st, 1350:25 st, 1360:20 st, 1370:13 st, 1370:27 r-u, 1397:40 c-s, 1398:75 r-s, 1848:18 st, 1869:17 c-s, 1914:14 st, 1917:14 st
- `src/ovl/st1d/enemy_shots.c`: 179:16 st, 184:16 st, 337:18 st, 339:18 st, 343:14 st, 354:32 r-s, 410:120 r-s, 507:14 st, 520:14 st, 536:14 st, 581:22 c-s, 581:40 st, 581:51 r-u, 581:80 r-s, 591:22 st, 630:22 c-s, 630:40 st, 630:55 r-s, 630:73 c-s, 640:22 st, 679:22 c-s, 679:40 st, 679:55 r-s, 679:73 c-s, 689:22 st
- `src/ovl/st1d/key_door.c`: 512:19 st, 514:19 st, 531:19 c-s, 559:23 r-u, 576:19 st
- `src/ovl/st1d/interactive_object.c`: 91:64 r-s, 95:55 r-u, 99:33 c-s, 107:46 r-u, 324:58 c-s
- `src/ovl/st1e/ending_scene.c`: 586:16 st, 1184:21 c-s, 1185:44 r-u, 1187:25 r-u
- `src/ovl/st1e/sprite_scroll_textures.c`: 265:10 st
