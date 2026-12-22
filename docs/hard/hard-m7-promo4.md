# m7-promo4 r1: FUNCTIONAL -> MATCHING / FAKEMATCH promotions, the census's nearest rows (lane4)

BASE `d4c799029b` (the Step 0 master merge). Pool (the brief): item 1, m7-promo2 r1's 26 unworked rows (10-28 lines); item 2, m7-promo3
r1's 51 `branch-changed` rows, re-tested per file; item 4, st0c `func_80101968`, main `func_800318D8`, main `func_80032488`. A file counts
as changed by branch `<b>` only if `git diff master <b> -- FILE` is non-empty and `git log --no-merges master..<b> -- FILE` lists a commit
(decomp, lane3, lane6, swfix). The file is the one holding the function's `INCLUDE_ASM` line.

Figures: `tools/functriage.py --only ... --measure --inplace` at BASE after `make expected`. "In place" is `tools/diff.py` lines with the body
moved out of its `#ifdef NON_MATCHING` (linked build); "nonmatching" is `tools/diff.py --nonmatching`. A try is a form written and measured in
the linked build; "not edited" rows were read and triaged only.

## Promoted

| function | disposition | figure before -> after | note |
|---|---|---|---|
| st02 `St02_step_tumbling_arc_fx` (368 B) | FAKEMATCH(frame-pad, ps1-split, edited body) | in place MATCH -> linked MATCH | The hand `*(s32 *)` stores over the MATRIX rotation halfwords and padding become `PS1_SET_MATRIX_ROT_WORDS` (new ps1-split macro, R1 wide-store + matrix-padding, user 2026-11-19; PC arm stores the nine halfwords, tests in `tests/test_ps1ops_pc.py`); the byte-offset casts become the `St02TumbleFx` kind type (form 2, five real fields); `padA`/`padB` keep the 0x48 extra frame bytes (D5/D6, no same-file sibling). Functest `st02_St02_step_tumbling_arc_fx` PASS (801 checks). devicelint's D17 scan now credits each part a part-setting split macro sets (`PART_SETTERS` takes a tuple). |

## Stay FUNCTIONAL (item 1, files no branch changes)

| function | disposition | figure before -> after | note |
|---|---|---|---|
| main `Fade_draw_overlay` (268 B) | FUNCTIONAL | in place 21 (nonmatching 24) -> 9 lines, score 45 (linked) | `s32 pad[6]` in the `if` body gives the asm's 0x18 frame (frame-pad); `pad[2]`/`pad[4]` 11 lines. Left: one allocation decision, the buffer byte in a2 and the 0xFF000000 tag mask in a3 (cc1 swaps them). Twelve forms keep the swap: `u32`/`s32` buf, buf read before/after `db`, declaration order, `D_80098A28 + buf`, a `P_TAG *` slot temp, no buf variable (the CSE'd re-read; same 9 lines), TILE/DR_MODE pointer temps (11, 24). A farm permuter job on the `pad[6]` body is the next try (9 lines, so over the brief's 1-4-line permuter rule; not launched). |
| main `Model_split_quad` (1344 B) | FUNCTIONAL | in place 15 -> 15 | Two allocation choices: the texture bytes u1 (0x18A) and v1 (0x18B) take a3/t0 swapped, and the triangle loop's `prim = load; last = prim` copy (`lw v0; move a1, v0`) folds into `lw a1`. Load order, declaration order, `p = prim` and `SPAD(0x70) = prim + 0x20`: 15 each. |
| main `Model_split_quad_copy` (1344 B) | FUNCTIONAL | in place 17, not edited | The Model_split_quad residue plus one `slt` scheduled into the copy's delay. |
| main `Player_start_hit_effect` (452 B) | FUNCTIONAL | in place 17 (nonmatching 17, 432 B against 452), not edited | cc1 cross-jumps the two `side` arms' common tail (the lhu/sh copies and the hit-slot address); the asm keeps both whole. An earlier 32-minute permuter run found nothing nearer. |
| st1a `Stg_player_in_box` (104 B) | FUNCTIONAL | error in place -> 17-24 lines in 5 forms | The scheduler puts the rectangle byte load before the player halfword load (farm best 230 earlier). |
| main `Tile_draw_by_depth` (424 B) | FUNCTIONAL | in place 18 (nonmatching 24), not edited | The asm never writes the SVECTOR pad that LWC2 reads (the C's `sh zero, 0x16(sp)`; removing it is an unset read, D17), the a2/t0 choice for the third argument and the `D_8009886C` address register. |
| main `Memory_copy_blocks16` (56 B) | FUNCTIONAL | in place 18 -> 12 lines (score 280, 64 B against 56) | Struct-copy (`Block16`) forms 12 lines, goto forms 15, the others 18. The incoming pointers are copied into new pseudos and local-alloc gives a0/a1 to the temporaries; the function branches to its own entry beside the `$sp` helpers (hand asm likely; permsweep1 best 180). |
| main `Thread_init_slots` (188 B) | FUNCTIONAL | in place 19 (nonmatching 22), not edited | The asm's 0x100 base register for the loop's TCB read (m7-retry41mfix figure). |
| main `Map_walk_models_mode01` (416 B) | FUNCTIONAL | in place 20 (nonmatching 22), not edited | s5/s6 swapped (the 0xFFFFFF mask and the loop end) and the prologue's `s7` table address scheduled earlier. |
| main `Map_walk_models_mode23` (416 B) | FUNCTIONAL | nonmatching 22 (the in-place build fails), not edited | Mode01's residue. |
| main `func_8001B33C` (168 B) | FUNCTIONAL | in place 20, not edited | The match (4caaedea, an empty `do {} while (0)`) walks the sequence pointer to +0x24, past the 32-byte table: a bound overrun, refused (R3). |
| st0d `Stg_aim_state_start` (372 B) | FUNCTIONAL | nonmatching 22 (364 B against 372), not edited | The original passes `rec + 0x14` also as stack arguments 5 and 6 (sp+0x10, sp+0x14; 0x28 frame) to the 3-parameter `Stg_rowtab_create`: a call through an incompatible prototype (R3), plus the two effect records' store schedules. |
| main `Start_down_menu_step` (1256 B) | FUNCTIONAL | in place 24 -> 24 | 20 of the 24 lines are jump targets shifted by one instruction. The real ones: case 3 copies the choice byte into a second register (`lbu v1; move v0, v1`), and the shared `Start_load_bar_targets` tail puts `pl` in s1 (m7-regperm2). A second `pos` copy (`u8`, `s32`, assignment-in-store, `pos + 1`): 24 each. |
| main `func_800176DC` (88 B) | FUNCTIONAL | in place 28, not edited | Hand-asm shape (v0, v1, t0-t5 in order). |

## Item 2: promo3's 51 branch-changed rows at BASE

Freed at BASE: four rows. Since then the two st05 files are branch-changed again (lane3), so only st00 and st02 are free at the tip.

| function | disposition | figure before -> after | note |
|---|---|---|---|
| st00 `Stg_entry_setup` (524 B) | FUNCTIONAL | in place MATCH, not committed | The MATCH needs the memmap constant `STAGE_RECT_TABLE` (held refused 2026-11-04 by ps1split1) plus a carry-temp (allowed); sweep63's six MATCHING/FAKEMATCH siblings use the constant (2026-10-22, before the ruling). A rule conflict: question in the report. |
| st05 `Stg_run_turn_countdown` (304 B) | FUNCTIONAL | in place MATCH (with the D2 `countdown++; countdown--;` pair) -> 6 lines (308 B) without it | D2 has no allowed class. With st05's `St05Sub368` view: 12 lines; reload-block or F1 before the countdown load 11 (300 B); the countdown through a second view 6 (308 B: cc1 folds the base to `0x36C(s0)` and keeps the load after the `fA` store); addr-across-call forms 12. The pair stops cc1 cross-jumping case 1's and case 3's `countdown - 1` tails. Branch-changed again at the tip (lane3). |
| st05 `St05_set_message_value_by_count` (204 B) | FUNCTIONAL | in place MATCH, not edited | Bound overrun in the D8 view (R3). Branch-changed again at the tip (lane3). |

## Item 4

| function | disposition | figure before -> after | note |
|---|---|---|---|
| st0c `func_80101968` | branch-changed | - | `src/ovl/st0c/subgate_scene_and_near_actors.c` (decomp). |
| main `func_800318D8` | not-functional | - | Plain C on BASE (`src/main/pool_bearing.c`; the file is also branch-changed by decomp). |
| main `func_80032488` | not-functional | - | Plain C on BASE (`src/main/actor_anim.c`). |

## Excluded

Item 1, `branch-changed` at BASE (12 rows): main `func_8004AC8C`, `func_8004B414`, `Map_edge_move_nearer`, `Moji_cmd_call_selected`,
`Moji_draw_window_background`, `Moji_frame_step` (`src/main/collide_moji_hud.c`: decomp, swfix); st09 `Stg_tile_trigger_wait` (lane3); st0a
`Stg_track_player_pitch` (decomp, lane6); st0b `Stg_waypoint_component_step`, `St0b_step_turret_sweep_fire` (decomp, lane3); st17
`Stg_spawn_linked_records` (lane3); st1a `Stg_actor_init` (decomp, lane3).

Item 2, `branch-changed` (49 rows at the tip, 23,116 B; the 47 still changed at BASE and the two st05 rows changed again; branches at the
tip): `st00:St00_palette_anim_step` (decomp, 540 B), `st03:Stg_face_near_obj_step` (decomp, 192 B), `st03:Stg_route_turn_advance` (decomp, 424 B), `st03:St03_step_idle` (decomp, 28 B), `st06:Stg_path_mover_step` (decomp, 1232 B), `st08:Stg_route_check_entry` (decomp, 456 B), `st08:Stg_track_place_record` (decomp, 396 B), `st08:Stg_update_bouncing_actor` (decomp, 420 B), `st10:Stg_launch_from_third_point` (decomp, 260 B), `st10:Stg_track_player_pitch` (decomp, 456 B), `st19:St19_choose_direction` (decomp, 616 B), `st19:St19_init_eight_point_actor` (decomp, 684 B), `st19:St19_init_part_record` (decomp, 388 B), `st00:Stg_jump_toward_player_step` (decomp+lane3, 836 B), `st00:Stg_tile_trigger_wait` (decomp+lane3, 372 B), `st05:St05_init_landing_actor` (decomp+lane3, 492 B), `st05:St05_step_dash_to_point_face_player` (decomp+lane3, 956 B), `st05:St05_step_ground_wave` (decomp+lane3, 440 B), `st05:St05_step_tossed_bounce` (decomp+lane3, 784 B), `st05:Stg_init_support_choice_actor` (decomp+lane3, 324 B), `st05:Stg_landing_sequence_step` (decomp+lane3, 792 B), `st05:Stg_route_check_entry` (decomp+lane3, 456 B), `st05:Stg_spawn_player_orbit_shot` (decomp+lane3, 368 B), `st05:Stg_track_place_record` (decomp+lane3, 396 B), `st09:Stg_jump_toward_player_step` (decomp+lane3, 836 B), `st14:St14_spawn_crossing_fx` (decomp+lane3, 112 B), `st14:St14_step_walk_and_turn` (decomp+lane3, 1076 B), `st14:Stg_title_controller_init` (decomp+lane3, 252 B), `st14:func_8010D9F8` (decomp+lane3, 56 B), `st0b:Stg_aim_state_start` (decomp+lane3+lane6, 372 B), `st09:Stg_actor_init` (decomp+lane3+swfix, 300 B), `st09:Stg_enemy_hit_step` (decomp+lane3+swfix, 384 B), `st14:Stg_actor_init` (decomp+lane3+swfix, 300 B), `st1b:Stg_route_turn_advance` (decomp+lane6, 424 B), `st13:Stg_chase_player_timed` (decomp+swfix, 208 B), `st13:Stg_enemy_hit_step` (decomp+swfix, 384 B), `st13:Stg_ground_obj_run` (decomp+swfix, 828 B), `st13:Stg_init_entry_object` (decomp+swfix, 1084 B), `st13:Stg_row_spawn_walk` (decomp+swfix, 700 B), `st13:func_8010D9F8` (decomp+swfix, 60 B), `st1d:Stg_init_actor_record` (decomp+swfix, 356 B), `st1d:Stg_init_actor_with_children` (decomp+swfix, 968 B), `st1d:Stg_init_object_with_children` (decomp+swfix, 404 B), `st05:St05_set_message_value_by_count` (lane3, 204 B), `st05:Stg_run_turn_countdown` (lane3, 304 B), `st05:St05_step_message_35` (lane3+lane6, 432 B), `st0b:Stg_lake_trigger_row_reached` (lane3+lane6, 316 B), `st19:Stg_select_script_pair` (lane3+lane6, 100 B), `st07:Stg_entry_setup` (lane6, 348 B).
