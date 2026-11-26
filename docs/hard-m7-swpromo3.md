# m7-swpromo3 r1 bounded promotion audit

BASE: `6b726e640dfd17a65d3de05a22ccd9291ed01147` (Step 0 fast-forward merge of master).

No promotions or production edits retained. MATCHING: 0 functions / 0 B; FAKEMATCH: 0 functions / 0 B.
Census covers all 69 st10-st1f FUNCTIONAL bodies. Scratch figures are diagnostics, not linked proof.
The 35 rows in files passing the branch exclusion received separate in-place measurements after claim `7eaf792667`.
A `(build failed)` or by-name figure is not a usable linked verdict. Original bodies and FUNCTIONAL tags were restored.

## Dispositions

| function | disposition | figure before -> after | note |
|---|---|---|---|
| st10 `Stg_launch_from_third_point` | kept FUNCTIONAL | by-name 7 lines (no usable linked ELF or original symbols) (build failed) -> by-name 7 lines (no usable linked ELF or original symbols) (build failed) (original retained) | Measured byte-quad clears and F1 boundaries; st11 best 6 linked lines; st10 only by-name 7, build failed. All restored. Next lever: call argument/base-register schedule. Source: `src/ovl/st10/text_8010558C.c`; 260 B. |
| st10 `Stg_track_player_pitch` | kept FUNCTIONAL | 17 lines -> 17 lines (original retained) | Triage: shooter/position views and retained pointer scheduling need a complete per-kind audit; st10 17, st11 34 with failed build. st11 was already tried by neonpromo1 (34), so no retry. Source: `src/ovl/st10/text_8010558C.c`; 456 B. |
| st11 `Stg_launch_from_third_point` | kept FUNCTIONAL | 6 lines -> 6 lines (original retained) | Measured byte-quad clears and F1 boundaries; st11 best 6 linked lines; st10 only by-name 7, build failed. All restored. Next lever: call argument/base-register schedule. Source: `src/ovl/st11/text_801041A4.c`; 260 B. |
| st11 `Stg_track_player_pitch` | kept FUNCTIONAL | 34 lines (build failed) -> 34 lines (build failed) (original retained) | Triage: shooter/position views and retained pointer scheduling need a complete per-kind audit; st10 17, st11 34 with failed build. st11 was already tried by neonpromo1 (34), so no retry. Source: `src/ovl/st11/text_801041A4.c`; 456 B. |
| st12 `Stg_route_turn_advance` | branch-changed | 24 lines -> 24 lines (original retained) | File excluded before any edit: decomp 51123034e5. Scratch figure only; no linked retry. Source: `src/ovl/st12/text_80105994.c`; 424 B. |
| st13 `Stg_watch_update` | branch-changed | 105 lines -> 105 lines (original retained) | File excluded before any edit: decomp 16bf7f0cfb,51123034e5; lane3 8b57e114c2. Scratch figure only; no linked retry. Source: `src/ovl/st13/text_80104F90.c`; 1216 B. |
| st13 `Stg_init_entry_object` | branch-changed | MATCH -> MATCH (original retained) | File excluded before any edit: decomp 16bf7f0cfb,51123034e5; lane3 8b57e114c2. Scratch figure only; no linked retry. Source: `src/ovl/st13/text_80104F90.c`; 1084 B. |
| st13 `Stg_row_spawn_walk` | branch-changed | MATCH -> MATCH (original retained) | File excluded before any edit: decomp 16bf7f0cfb,51123034e5; lane3 8b57e114c2. Scratch figure only; no linked retry. Source: `src/ovl/st13/text_80104F90.c`; 700 B. |
| st13 `Stg_spawn_pass` | branch-changed | 145 lines -> 145 lines (original retained) | File excluded before any edit: decomp 16bf7f0cfb,51123034e5; lane3 8b57e114c2. Scratch figure only; no linked retry. Source: `src/ovl/st13/text_80104F90.c`; 932 B. |
| st13 `Stg_chase_player_timed` | branch-changed | 21 lines -> 21 lines (original retained) | File excluded before any edit: decomp 16bf7f0cfb,51123034e5; lane3 8b57e114c2. Scratch figure only; no linked retry. Source: `src/ovl/st13/text_80104F90.c`; 208 B. |
| st13 `func_8010D9F8` | branch-changed | 13 lines -> 13 lines (original retained) | File excluded before any edit: decomp 16bf7f0cfb,51123034e5; lane3 8b57e114c2. Scratch figure only; no linked retry. Source: `src/ovl/st13/text_80104F90.c`; 60 B. |
| st13 `Stg_ground_obj_run` | branch-changed | 5 lines -> 5 lines (original retained) | File excluded before any edit: decomp 16bf7f0cfb,51123034e5; lane3 8b57e114c2. Scratch figure only; no linked retry. Source: `src/ovl/st13/text_80104F90.c`; 828 B. |
| st13 `Stg_enemy_hit_step` | branch-changed | 4 lines -> 4 lines (original retained) | File excluded before any edit: decomp 16bf7f0cfb,51123034e5; lane3 8b57e114c2. Scratch figure only; no linked retry. Source: `src/ovl/st13/text_80104F90.c`; 384 B. |
| st14 `Stg_watch_update` | branch-changed | 82 lines -> 82 lines (original retained) | File excluded before any edit: decomp 16bf7f0cfb,51123034e5; lane3 8b57e114c2,519860aa52. Scratch figure only; no linked retry. Source: `src/ovl/st14/text_801011D4.c`; 1216 B. |
| st14 `Stg_init_entry_object` | branch-changed | MATCH -> MATCH (original retained) | File excluded before any edit: decomp 16bf7f0cfb,51123034e5; lane3 8b57e114c2,519860aa52. Scratch figure only; no linked retry. Source: `src/ovl/st14/text_801011D4.c`; 1084 B. |
| st14 `Stg_row_spawn_walk` | branch-changed | MATCH -> MATCH (original retained) | File excluded before any edit: decomp 16bf7f0cfb,51123034e5; lane3 8b57e114c2,519860aa52. Scratch figure only; no linked retry. Source: `src/ovl/st14/text_801011D4.c`; 700 B. |
| st14 `Stg_fx_sparks_update` | branch-changed | 103 lines -> 103 lines (original retained) | File excluded before any edit: decomp 16bf7f0cfb,51123034e5; lane3 8b57e114c2,519860aa52. Scratch figure only; no linked retry. Source: `src/ovl/st14/text_801011D4.c`; 864 B. |
| st14 `Stg_actor_init` | kept FUNCTIONAL | 24 lines (build failed) -> 24 lines (build failed) (original retained) | Triage: group/position word clears cross generic halfword fields; requires owning kind regions before another codegen attempt. No trial beyond in-place measurement. Source: `src/ovl/st14/text_80108290.c`; 300 B. |
| st14 `St14_step_walk_and_turn` | kept FUNCTIONAL | 4 lines -> 4 lines (original retained) | Measured typed half-pair clear, then equivalent x boundary; both 4 linked lines. Multiply-result register differs twice. Raw group view still needs an owning kind; no unsafe seed sent to farm. Source: `src/ovl/st14/text_8010CB98.c`; 1076 B. |
| st14 `St14_spawn_crossing_fx` | kept FUNCTIONAL | 27 lines (build failed) -> 27 lines (build failed) (original retained) | Triage: 27-line object estimate; in-place build failed. Next lever: child argument/register schedule after typed layout audit. Source: `src/ovl/st14/text_8010CB98.c`; 112 B. |
| st14 `func_8010D9F8` | kept FUNCTIONAL | by-name 12 lines (no usable linked ELF or original symbols) (build failed) -> by-name 12 lines (no usable linked ELF or original symbols) (build failed) (original retained) | Triage: in-place build failed; by-name 12. Tail/frame boundary remains unresolved; no byte-match claim. Source: `src/ovl/st14/text_8010CB98.c`; 56 B. |
| st14 `Stg_title_controller_init` | kept FUNCTIONAL | MATCH -> MATCH (original retained) | Triage: linked MATCH is refused. Loop writes 24 stride-8 halfwords through generic 11-vector region, including +22E; must declare the actual per-kind 24-entry region. Raw +500 pointer and word +15C also need audit. Source: `src/ovl/st14/text_8010CB98.c`; 252 B. |
| st17 `St17_cursor_effect_start` | kept FUNCTIONAL | 9 lines -> 9 lines (original retained) | Triage: 9 linked lines; pad-prefixed effect-points view, SVECTOR cast over local u16[4], raw +4E0 cursor. Replace with region-built owning kind and defined local copy before promotion. Source: `src/ovl/st17/text_80109334.c`; 280 B. |
| st17 `Stg_ring_rows_emit_expand` | kept FUNCTIONAL | 94 lines (build failed) -> 94 lines (build failed) (original retained) | Outside <=60-line pool; kept FUNCTIONAL. Prior swpromo1/2 attempt also excludes another retry. Source: `src/ovl/st17/text_8010C36C.c`; 668 B. |
| st17 `Stg_ring_rows_emit_fade` | kept FUNCTIONAL | 83 lines -> 83 lines (original retained) | Outside <=60-line pool; kept FUNCTIONAL. Prior swpromo1/2 attempt also excludes another retry. Source: `src/ovl/st17/text_8010C36C.c`; 764 B. |
| st17 `St17_init_random_drift_motion` | kept FUNCTIONAL | 23 lines (build failed) -> 23 lines (build failed) (original retained) | Triage: by-name 23, build failed. Raw +BC/+C8 word stores and slot-byte view require region types. Historical 24-line form has same scheduling blocker. Source: `src/ovl/st17/text_8010C36C.c`; 668 B. |
| st17 `St17_draw_sphere_quads` | kept FUNCTIONAL | 62 lines (build failed) -> 62 lines (build failed) (original retained) | Outside <=60-line pool; kept FUNCTIONAL. Prior swpromo1/2 attempt also excludes another retry. Source: `src/ovl/st17/text_8010C36C.c`; 496 B. |
| st17 `Stg_spawn_linked_records` | branch-changed | 25 lines -> 25 lines (original retained) | File excluded before any edit: decomp 51123034e5. Scratch figure only; no linked retry. Source: `src/ovl/st17/text_8011552C.c`; 1096 B. |
| st17 `Stg_select_script_pair` | branch-changed | 3 lines -> 3 lines (original retained) | File excluded before any edit: decomp 51123034e5. Scratch figure only; no linked retry. Source: `src/ovl/st17/text_8011552C.c`; 100 B. |
| st19 `St19_init_part_record` | branch-changed | MATCH -> MATCH (original retained) | File excluded before any edit: decomp 51123034e5. Scratch figure only; no linked retry. Source: `src/ovl/st19/text.c`; 388 B. |
| st19 `St19_step_aim_release_child` | branch-changed | 140 lines -> 140 lines (original retained) | File excluded before any edit: decomp 51123034e5. Scratch figure only; no linked retry. Source: `src/ovl/st19/text.c`; 912 B. |
| st19 `St19_init_eight_point_actor` | branch-changed | 8 lines -> 8 lines (original retained) | File excluded before any edit: decomp 51123034e5. Scratch figure only; no linked retry. Source: `src/ovl/st19/text.c`; 684 B. |
| st19 `St19_choose_direction` | branch-changed | 12 lines -> 12 lines (original retained) | File excluded before any edit: decomp 51123034e5. Scratch figure only; no linked retry. Source: `src/ovl/st19/text.c`; 616 B. |
| st19 `St19_step_point_fx_then_flag` | branch-changed | 31 lines -> 31 lines (original retained) | File excluded before any edit: decomp 51123034e5. Scratch figure only; no linked retry. Source: `src/ovl/st19/text.c`; 440 B. |
| st19 `Stg_ring_rows_emit_expand` | branch-changed | 94 lines -> 94 lines (original retained) | File excluded before any edit: decomp 51123034e5. Scratch figure only; no linked retry. Source: `src/ovl/st19/text_80107898.c`; 668 B. |
| st19 `Stg_ring_rows_emit_fade` | branch-changed | 106 lines -> 106 lines (original retained) | File excluded before any edit: decomp 51123034e5. Scratch figure only; no linked retry. Source: `src/ovl/st19/text_80107898.c`; 764 B. |
| st19 `Stg_route_turn_advance` | branch-changed | 25 lines -> 25 lines (original retained) | File excluded before any edit: decomp 51123034e5. Scratch figure only; no linked retry. Source: `src/ovl/st19/text_80107898.c`; 424 B. |
| st19 `St19_sparks_step_draw` | branch-changed | 72 lines -> 72 lines (original retained) | File excluded before any edit: decomp 51123034e5. Scratch figure only; no linked retry. Source: `src/ovl/st19/text_8010F628.c`; 436 B. |
| st19 `Stg_select_script_pair` | branch-changed | MATCH -> MATCH (original retained) | File excluded before any edit: decomp 51123034e5. Scratch figure only; no linked retry. Source: `src/ovl/st19/text_801106C4.c`; 100 B. |
| st1a `Stg_transition_step` | branch-changed | MATCH -> MATCH (original retained) | File excluded before any edit: decomp 51123034e5. Scratch figure only; no linked retry. Source: `src/ovl/st1a/text_80103CB8.c`; 532 B. |
| st1a `Stg_interactive_object_state` | kept FUNCTIONAL | 41 lines (build failed) -> 41 lines (build failed) (original retained) | Brief family skip: cancelling-arithmetic device; no retry. Source: `src/ovl/st1a/text_8010C530.c`; 1080 B. |
| st1a `Stg_actor_init` | kept FUNCTIONAL | 24 lines (build failed) -> 24 lines (build failed) (original retained) | Triage: group/position word clears cross generic halfword fields; requires owning kind regions before another codegen attempt. No trial beyond in-place measurement. Source: `src/ovl/st1a/text_8010C530.c`; 300 B. |
| st1a `Stg_init_actor_record` | kept FUNCTIONAL | MATCH -> MATCH (original retained) | Triage: linked MATCH refused; timer +1D8 and group +348 views overlap generic members. Raw group word/halfword stores and byte +73 need owning kind regions; early timer pointer is D7 as well. Source: `src/ovl/st1a/text_8010C530.c`; 356 B. |
| st1a `St1a_actor_init_with_owner` | branch-changed | 1 lines -> 1 lines (original retained) | File excluded before any edit: lane3 e682e622f4. Scratch figure only; no linked retry. Source: `src/ovl/st1a/text_80113460.c`; 76 B. |
| st1a `Stg_draw_radial_bands` | kept FUNCTIONAL | 114 lines (build failed) -> 114 lines (build failed) (original retained) | Outside <=60-line pool; kept FUNCTIONAL. Prior swpromo1/2 attempt also excludes another retry. Source: `src/ovl/st1a/text_80117BCC.c`; 680 B. |
| st1a `St1a_choose_next_state` | kept FUNCTIONAL | 24 lines -> 24 lines (original retained) | History skip: stgfamsw4 already tried this body at 24 in place (scratch census 36); current 24 does not beat it by >5 and is not <=10. Source: `src/ovl/st1a/text_80117BCC.c`; 480 B. |
| st1a `Stg_init_scaled_motion` | kept FUNCTIONAL | 45 lines (build failed) -> 45 lines (build failed) (original retained) | History skip: swpromo1 tried 45 ->38; current estimated 45/build failed gives no qualifying improvement. Source: `src/ovl/st1a/text_8011C870.c`; 684 B. |
| st1a `Stg_step_scaled_motion` | kept FUNCTIONAL | 47 lines -> 47 lines (original retained) | History skip: swpromo1 tried 52 ->11; current linked47 is only five below52, not more than five. No new trial. Source: `src/ovl/st1a/text_8011C870.c`; 704 B. |
| st1a `St1a_step_spinning_fade` | kept FUNCTIONAL | 22 lines -> 22 lines (original retained) | Triage: 22 linked lines; matrix/packet local and raw +88 view need complete owning layout. Historical retry/permuter no hit; no new source trial. Source: `src/ovl/st1a/text_8011C870.c`; 300 B. |
| st1a `St1a_init_carrier_attachment` | kept FUNCTIONAL | 6 lines -> 6 lines (original retained) | Triage: 6 linked lines; raw +BC/+C8 words, position copy over direction fields and signed halfword over byte pair need per-kind fields. No promotion from the improved census alone. Source: `src/ovl/st1a/text_8011C870.c`; 480 B. |
| st1a `Stg_colour_fade_step` | kept FUNCTIONAL | 8 lines -> 8 lines (original retained) | Triage: 8 linked lines. Matching historical return-type changes to func_800318D8 are refused; calleetype1 established void/no return output. Keep the actual callee type. Source: `src/ovl/st1a/text_8011C870.c`; 436 B. |
| st1a `Stg_colour_fade_step_alt` | kept FUNCTIONAL | 8 lines -> 8 lines (original retained) | Triage: 8 linked lines; same refused return-type lever as the first fade. No new trial. Source: `src/ovl/st1a/text_8011C870.c`; 436 B. |
| st1a `Stg_watch_update` | branch-changed | 105 lines -> 105 lines (original retained) | File excluded before any edit: decomp 16bf7f0cfb. Scratch figure only; no linked retry. Source: `src/ovl/st1a/text_80124060.c`; 1216 B. |
| st1a `Stg_fx_sparks_update` | kept FUNCTIONAL | 103 lines (build failed) -> 103 lines (build failed) (original retained) | Outside <=60-line pool; kept FUNCTIONAL. Prior swpromo1/2 attempt also excludes another retry. Source: `src/ovl/st1a/text_80127AE4.c`; 864 B. |
| st1a `St1a_draw_packet_row` | kept FUNCTIONAL | 44 lines (build failed) -> 44 lines (build failed) (original retained) | History skip: stgfamsw4 tried 31 lines; current44/build failed does not qualify. Source: `src/ovl/st1a/text_80127AE4.c`; 252 B. |
| st1a `Stg_place_owner_orbit_sprite` | kept FUNCTIONAL | 51 lines (build failed) -> 51 lines (build failed) (original retained) | Triage:51 estimated lines, build failed (historical60). Signed selector reaches split extern columns with unresolved extents; no allowed promotion until table layout and bounds are proved. Source: `src/ovl/st1a/text_80127AE4.c`; 536 B. |
| st1a `Stg_player_in_box` | kept FUNCTIONAL | 17 lines -> 17 lines (original retained) | Measured player-first and rectangle-first s32 locals; both18 lines, both builds failed. Original17 restored. Next lever: rectangle byte/player halfword load schedule. Source: `src/ovl/st1a/text_8012B97C.c`; 104 B. |
| st1b `Stg_route_turn_advance` | branch-changed | 24 lines -> 24 lines (original retained) | File excluded before any edit: decomp 51123034e5. Scratch figure only; no linked retry. Source: `src/ovl/st1b/text_80109988.c`; 424 B. |
| st1d `St1d_step_damage_dispatch` | branch-changed | 117 lines -> 117 lines (original retained) | File excluded before any edit: decomp 51123034e5. Scratch figure only; no linked retry. Source: `src/ovl/st1d/text.c`; 1304 B. |
| st1d `St1d_step_burst_then_fade` | branch-changed | 48 lines -> 48 lines (original retained) | File excluded before any edit: decomp 51123034e5. Scratch figure only; no linked retry. Source: `src/ovl/st1d/text.c`; 520 B. |
| st1d `Stg_init_actor_with_children` | kept FUNCTIONAL | MATCH -> MATCH (original retained) | Triage: linked MATCH refused. Allocation failure at i=0 decrements to -1 and follows child slot[-1] (+374 before the +378 slot array); also raw group/word views. Inherited bound overrun bars promotion. Source: `src/ovl/st1d/text_80105FB0.c`; 968 B. |
| st1d `St1d_step_countdown_point_fx` | kept FUNCTIONAL | 44 lines (build failed) -> 44 lines (build failed) (original retained) | Triage:44 estimated lines, build failed. Raw +34E/+350 and byte-copy view need owning per-kind fields; prior stgfamsw4 explicitly did not try this row. Source: `src/ovl/st1d/text_8010A570.c`; 340 B. |
| st1d `Stg_init_actor_record` | kept FUNCTIONAL | MATCH -> MATCH (original retained) | Triage: linked MATCH refused; timer +1D8 and group +348 views overlap generic members. Raw group word/halfword stores and byte +73 need owning kind regions; early timer pointer is D7 as well. Source: `src/ovl/st1d/text_8010A570.c`; 356 B. |
| st1d `Stg_init_object_with_children` | kept FUNCTIONAL | MATCH -> MATCH (original retained) | Measured three defined memcpy source spellings:1 linked line each vs original MATCH with incompatible StgPos lvalue over SVECTOR. Farm seed is the defined memcpy form; no production edit retained pending result. Source: `src/ovl/st1d/text_8010A570.c`; 404 B. |
| st1d `Stg_watch_update` | branch-changed | 105 lines -> 105 lines (original retained) | File excluded before any edit: decomp 16bf7f0cfb,51123034e5. Scratch figure only; no linked retry. Source: `src/ovl/st1d/text_801108AC.c`; 1216 B. |
| st1d `Subcity_request_area_reentry` | branch-changed | MATCH -> MATCH (original retained) | File excluded before any edit: decomp 16bf7f0cfb,51123034e5. Scratch figure only; no linked retry. Source: `src/ovl/st1d/text_801108AC.c`; 304 B. |
| st1d `Stg_spawn_pass_nodes` | branch-changed | 5 lines -> 5 lines (original retained) | File excluded before any edit: decomp 16bf7f0cfb,51123034e5. Scratch figure only; no linked retry. Source: `src/ovl/st1d/text_801108AC.c`; 1248 B. |
| st1d `Stg_interactive_object_state` | kept FUNCTIONAL | 41 lines (build failed) -> 41 lines (build failed) (original retained) | Brief family skip: cancelling-arithmetic device; no retry. Source: `src/ovl/st1d/text_80113238.c`; 1080 B. |
| st1e `Stg_scroll_sprite_list` | kept FUNCTIONAL | 62 lines (build failed) -> 62 lines (build failed) (original retained) | Outside <=60-line pool; kept FUNCTIONAL. Prior swpromo1/2 attempt also excludes another retry. Source: `src/ovl/st1e/text_80102AFC.c`; 512 B. |

## Measured source trials

Only the four near functions and player-box forms below were edited for new trials; other rows above are measurement, triage or exclusions.
All trials restored; a lower score or original MATCH does not override the access audit.

| function | form | build exit | result |
|---|---|---:|---|
| src/ovl/st1d/text_8010A570.c `Stg_init_object_with_children` | memcpy-element | 0 | 1 lines |
| src/ovl/st1d/text_8010A570.c `Stg_init_object_with_children` | memcpy-commuted | 0 | 1 lines |
| src/ovl/st1d/text_8010A570.c `Stg_init_object_with_children` | memcpy-pointer | 0 | 1 lines |
| src/ovl/st10/text_8010558C.c `Stg_launch_from_third_point` | byte-clears | 1 | by-name 7 lines (no usable linked ELF or original symbols) |
| src/ovl/st10/text_8010558C.c `Stg_launch_from_third_point` | F1-call | 1 | by-name 10 lines (no usable linked ELF or original symbols) |
| src/ovl/st10/text_8010558C.c `Stg_launch_from_third_point` | F1-fixed | 1 | by-name 14 lines (no usable linked ELF or original symbols) |
| src/ovl/st11/text_801041A4.c `Stg_launch_from_third_point` | byte-clears | 0 | 6 lines |
| src/ovl/st11/text_801041A4.c `Stg_launch_from_third_point` | F1-call | 0 | 9 lines |
| src/ovl/st11/text_801041A4.c `Stg_launch_from_third_point` | F1-fixed | 1 | 13 lines |
| src/ovl/st14/text_8010CB98.c `St14_step_walk_and_turn` | typed-clear | 0 | 4 lines |
| src/ovl/st14/text_8010CB98.c `St14_step_walk_and_turn` | typed-clear-branch | 0 | 4 lines |
| st1a `Stg_player_in_box` | locals-x-first | 1 | 18 lines |
| st1a `Stg_player_in_box` | locals-rect-first | 1 | 18 lines |

The st10 byte-clears row is a control measurement (the body already uses the byte-quad macro), not a new form.
The defined st1d copy emits `addu v0,v0,s0` where the original uses `addu v0,s0,v0`; all three memcpy spellings have that one gap.

## Safety and scope

No pad-prefixed view, new byte-offset arithmetic, narrowed shared table, production function repair, fixture, registry or configuration change is retained.
The five linked-MATCH census rows (st14 title init; st1a/st1d actor-record init; st1d actor-with-children and object-with-children init) all stay FUNCTIONAL for the access issues above.
No naming pass is applicable without an accepted promotion. Copies in st00-st0f remain for lane6; no such copy was edited.
P3 of the preceding swpromo2 review was addressed in its ignored report: final unsized StgSpawnTurn declarations and the IdxTileView union now appear in item 3.

Full census, in-place results, branch proof and trial outputs are retained under `.team/m7-swpromo3-r1-*`.

## Bounded farm retry

The defined st1d `Stg_init_object_with_children` memcpy-element seed ran as job `wtd81nkx` on big-box, 8 cores,
120 seconds (inside the 1,800-second cap). Base/best permuter score 10; 18,511 iterations, 471 compile errors,
no output better than the start and no hit. The client completed with exit 0 and confirmed cleanup.
The initial preparation used the wrong unit prefix (`ovl/st1d/...`); it exited 2 before submitting a job.
The corrected unit was `st1d/text_8010A570`. The score-0 original remains refused for its incompatible access;
the safe form remains one linked instruction away. All trial source was restored. This exhausts the bounded retry for this near-miss.
