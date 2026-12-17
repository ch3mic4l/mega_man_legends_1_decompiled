# m7-mainpromo6 r1: main FUNCTIONAL -> MATCHING / FAKEMATCH promotions (decomp lane)

BASE `64e42d0341` (after the Step 0 master merge). First the carried checker gap of m7-mainpromo5 r1: devicelint D17's unset-local
scan now credits a local set in every arm of an if/else (`8fde0ee66b`, `_Flow.proven_any`). Then `Hud_draw_sprite` landed as
FAKEMATCH(ps1-split, edited body) (`1ea73e1536`, re-applied from the m7-mainpromo5 r1 commits its D17 finding had reverted).

Pool: the main (`src/main/**`) FUNCTIONAL rows of `tools/functriage.py --measure` at the tip after those two commits (the census
measures FUNCTIONAL bodies only, so the two commits change no other row's figure), smallest figure first. Figures are `tools/diff.py
--nonmatching` lines (and size when it differs).

## Naming: `Actor_anim_step_pose` -> `Actor_anim_step_pose` not applied (rule conflict)

The brief asks for this rename in the naming pass. A main rename must change every C reference at once (overlay C calls the main
symbol by name; a partial rename does not link). Two references sit inside FUNCTIONAL bodies that lane1's live m7-stgpromo5 r1 claim
(st08-st0f pool bodies) owns: st08 `Stg_update_bouncing_actor` (`src/ovl/st08/text_80102498.c`) and st0b
`Stg_update_multi_part_actor` (`src/ovl/st0b/text_80101270.c`). Ruling 23's section check refuses a rename hunk inside a function a live
row claims, so the rename stays a proposal until m7-stgpromo5 is done (every other reference, including the eight files of swfix's
parked m7-swpromo6 row, is outside a FUNCTIONAL body).

## Dispositions

Figures: `figure (BASE)` is the BASE census (`--nonmatching` lines); `after` is the linked in-place figure of `tools/functriage.py
--inplace` at the tip of this task (taken for the rows of 40 lines or fewer; `(build failed)` marks a row whose in-place build failed,
where the figure is the census fallback), or the result of this task's attempt. "screened" means the row's recorded blocker (the file
cited) was read against the in-place figure and no new lever was found; "attempted" means forms were built and measured here.

| function | file | bytes | figure (BASE) -> after | blocker class | disposition | note |
|---|---|---|---|---|---|---|
| `Hud_draw_sprite` | `src/main/game_800485E4.c` | 260 | 3 lines (m7-mainpromo5; promoted before the census) -> MATCH | unclassified | FAKEMATCH, promoted | FAKEMATCH(ps1-split, edited body), re-applied from m7-mainpromo5 r1 after the D17 fix (`1ea73e1536`); restored (`77364b1aae`) and promoted again with formlint's u32 `u`/`v` locals (`3eb48bc1a9`), see below |
| `Player_step_request` | `src/main/game_80063BA8.c` | 704 | MATCH -> MATCH as FUNCTIONAL | refused-form:frame-sibling | kept FUNCTIONAL (screened) | bound-overrun, refused R3, an excluded class (docs/hard-m7-mainpromo5.md) |
| `Stage_idx_break_cell_step` | `src/main/game_80037534.c` | 648 | MATCH -> MATCH as FUNCTIONAL | refused-form:frame-sibling | kept FUNCTIONAL (screened) | Frame form, refused R3 (docs/hard-m7-mainpromo5.md) |
| `Table_copy_row8` | `src/main/game_8002D004.c` | 76 | MATCH -> MATCH as FUNCTIONAL | refused-form:frame-sibling | kept FUNCTIONAL (screened) | the two-local word copy, refused 2026-11-02 (docs/hard-m7-mainpromo5.md) |
| `Actor_action_aim_target` | `src/main/game_8003BE40.c` | 712 | 1 lines -> in place 1 lines | codegen | kept FUNCTIONAL (screened) | farm permuter `ycj33bpn` of m7-mainpromo5 (best 175, no match); no new lever |
| `Memory_range_zero` | `src/main/game_80017618.c` | 20 | 2 lines -> in place 2 lines (build failed) | codegen | kept FUNCTIONAL (screened) | goto form 2 lines / 24 B (m7-mainpromo5); farm runs of promo1/mainretry7 found no form |
| `Memory_range_is_clear` | `src/main/game_80017618.c` | 40 | 3 lines -> in place 3 lines | codegen | kept FUNCTIONAL (screened) | register choice; farm runs of promo1/mainretry7 |
| `Memory_range_clear` | `src/main/game_80017618.c` | 24 | 4 lines -> in place 4 lines (build failed) | codegen | kept FUNCTIONAL (screened) | register choice; farm runs of promo1/mainretry7 |
| `Stack_restore_high` | `src/main/game_80017618.c` | 24 | 4 lines -> 4 lines | refused-form:frame-sibling | skipped (brief) | a `$sp` `Stack_*` helper: the brief skips them |
| `Stack_restore_scratchpad` | `src/main/game_800155A4.c` | 24 | 4 lines -> 4 lines | refused-form:frame-sibling | skipped (brief) | a `$sp` `Stack_*` helper: the brief skips them |
| `Contact_move_target` | `src/main/game_800485E4.c` | 404 | 5 lines -> in place MATCH | refused-form:carry-temp | kept FUNCTIONAL (screened) | carry temp (refused 11-02); a frame-pad form needs a whole-scene functest (docs/hard-m7-mainpromo5.md) |
| `func_80031F84` | `src/main/game_80031618.c` | 308 | 5 lines -> in place 5 lines | codegen | kept FUNCTIONAL (screened) | the matching form narrows a parameter (refused, docs/hard-m7-mainpromo5.md) |
| `Model_draw_jointed_unflagged` | `src/main/game_8002D004.c` | 1252 | 6 lines -> in place 6 lines | codegen | kept FUNCTIONAL (screened) | over 1,000 B, newest figure 6; residue not a C form (docs/hard-m7-mainpromo5.md) |
| `Stack_switch_scratchpad` | `src/main/game_800155A4.c` | 32 | 6 lines -> 6 lines | refused-form:frame-sibling | skipped (brief) | a `$sp` `Stack_*` helper: the brief skips them |
| `Memory_clear_mask_bits` | `src/main/game_80017618.c` | 52 | 7 lines -> in place 7 lines | codegen | kept FUNCTIONAL (screened) | register allocation only (docs/hard-m7-mainretry3.md) |
| `Moji_sub_0A_frame_flash` | `src/main/game_800485E4.c` | 644 | 7 lines -> in place 3 / 648 B (measured by hand; the census in-place build failed) | refused-form:frame-sibling | kept FUNCTIONAL (attempted) | in place only the third link differs: the original loads D_80098934 once for both its ot reads, the macro reloads it after the tag store; a `db =` reassignment 21 lines / 652 B, a block-scoped `last_db` local 17 / 652 B (one load, but cc1 then keeps `&D_80098934` in a saved register; avoiding that needs an addressing setting, a D1 amendment); restored |
| `Stage_effect_pickup_test` | `src/main/game_80043F34.c` | 296 | 7 lines -> in place MATCH | codegen | kept FUNCTIONAL (screened) | bound overrun in the matching form (an excluded class) |
| `Table_lookup_entry` | `src/main/game_8002D004.c` | 444 | 7 lines -> in place MATCH | codegen | kept FUNCTIONAL (screened) | the matching form was refused 2026-11-09 (docs/hard-m7-mainpromo5.md) |
| `Camera_scene_reset` | `src/main/game_80037534.c` | 588 | 8 lines -> in place 6 lines | codegen | kept FUNCTIONAL (screened) | held 0x200 register (m7-mainpromo5: best 6 lines, measured, not committed); CameraWork casts need fields for MATCHING |
| `Bearing_step_toward_angle` | `src/main/game_80031618.c` | 112 | 8 lines -> in place 8 lines | codegen | kept FUNCTIONAL (screened) | register choice (m7-mainpromo5 tried three forms, 19 lines each) |
| `Boot_start_title_task` | `src/main/game.c` | 64 | 9 lines -> in place 8 lines | codegen | kept FUNCTIONAL (screened) | the absolute `lui at` stores of the task record against cc1 `$gp`: the D1 file-boundary question (docs/hard.md) |
| `Light_bake_item_faces` | `src/main/game_80037534.c` | 780 | 9 lines -> in place 2 -> MATCH | refused-form:frame-sibling | FAKEMATCH, promoted | FAKEMATCH(ps1-split, edited body): the second corner word in field order, the item word through a local typed `Item`; `310d9aa9a4` (after two restores, see below); m7-mainpromo6fix r1: restored `e52022f603`, promoted again `dbca0cf0a4` with `u32 *item` and `item[1]` |
| `Moji_cmd_call_selected` | `src/main/game_800485E4.c` | 112 | 10 lines -> in place 10 lines (build failed) | codegen | kept FUNCTIONAL (screened) | register choice that depends on the file context; the permuter hits change the callee type (R3, docs/hard-m7-mainretry7.md) |
| `Map_draw_queued_tiles` | `src/main/game_800203A8.c` | 380 | 11 lines -> in place 2 | codegen | kept FUNCTIONAL (attempted) | the pad store and a numeric-address `addu` order; `PS1_RESIDUE(v.pad)` 22 lines / 388 B (cc1 hoists `&v` out of the loop), with `gte_ldv0` 14 / 392 B, a `vp` pointer local 22 / 388 B, byte-offset loads 16 / 396 B; restored |
| `Camera_scene_step` | `src/main/game_80037534.c` | 2616 | 12 lines -> 12 lines | refused-form:one-use-pointer(D7) | kept FUNCTIONAL (screened) | over 1,000 B, newest figure 12 (not under 10); the R3 question on `&Camera_probe_origin` (docs/hard-m7-promo5.md) |
| `Model_draw_jointed_pools_unflagged` | `src/main/game_8002D004.c` | 144 | 12 lines -> in place 12 -> 1 line, measured, not committed | refused-form:frame-sibling | kept FUNCTIONAL (attempted; D1 question) | an end pointer decremented before the flag test (`n = 4; rec = END; do { rec -= 0x560; n--; ... } while (n != 0)`) gives every instruction; the one line left is `li` assembled as `addiu` where the original has `ori` (both counter loads). The two jointed functions are the only ones in the file whose constants load with `ori` (maspsx `--expand-li` behaviour), so they look like another original object or assembler setting: a D1 question, not a C form; restored |
| `Map_wall_resolve_diagonal` | `src/main/game_800485E4.c` | 724 | 14 lines -> in place 4 lines | codegen | kept FUNCTIONAL (screened) | in place 4: the `dx * dz` / `dx * dx` multiply order, every source order tried (docs/hard-m7-cgen1a.md) |
| `Model_split_quad` | `src/main/game_800203A8.c` | 1344 | 15 lines -> in place 15 lines | refused-form:frame-sibling | kept FUNCTIONAL (not reached) |  |
| `Contact_reflect_speed` | `src/main/game_800485E4.c` | 508 | 17 lines -> in place 17 / 488 B -> MATCH | codegen | MATCHING, promoted | each store `= ±(a < 0 ? -a : a)`: cc1 keeps the per-arm `negu`; `11f56f23bb`, naming `881146c98c` |
| `Model_split_quad_copy` | `src/main/game_800203A8.c` | 1344 | 17 lines -> in place 17 lines | codegen | kept FUNCTIONAL (not reached) |  |
| `Player_start_hit_effect` | `src/main/game_8003545C.c` | 452 | 17 lines -> in place 17 lines (build failed) | codegen | kept FUNCTIONAL (not reached) |  |
| `Memory_copy_blocks16` | `src/main/game_80017618.c` | 56 | 18 lines -> in place 18 lines (build failed) | refused-form:frame-sibling | kept FUNCTIONAL (not reached) |  |
| `Sound_stop_used_slots` | `src/main/game_80017618.c` | 168 | 20 lines -> in place 20 / 152 B | codegen | kept FUNCTIONAL (attempted) | the original walks two pointers (+0 and +4); `D_80098AFA`/`D_80098AFC` symbol reads 31-32 lines; the remaining lever reads the mode at -2 from the +4 symbol (not an allowed form); restored |
| `Stack_switch_high` | `src/main/game_80017618.c` | 80 | 20 lines -> 20 lines | refused-form:frame-sibling | skipped (brief) | a `$sp` `Stack_*` helper: the brief skips them |
| `Start_bar_draw` | `src/main/game_8005ECE0.c` | 548 | 20 lines -> in place 17 lines | codegen | kept FUNCTIONAL (screened) | in place 17: the scheduling and registers of the hoisted constants 0xC and 0x3E83 (no new lever in the time box) |
| `Moji_start_slot_message` | `src/main/game_800485E4.c` | 476 | 21 lines -> in place 11 lines | refused-form:frame-sibling | kept FUNCTIONAL (attempted) | in place 11: `slot` and the 0x40000 constant swap saved registers (s2/s3); a declaration swap or a `fourth` pointer local 11, a `busy` constant local 25 / 480 B, the record before the early test 37 / 480 B; restored |
| `Map_edge_move_nearer` | `src/main/game_800485E4.c` | 1032 | 22 lines -> in place 11 lines (build failed) | codegen | kept FUNCTIONAL (not reached) |  |
| `Map_walk_models_mode01` | `src/main/game_800203A8.c` | 416 | 22 lines -> in place 20 lines | codegen | kept FUNCTIONAL (not reached) |  |
| `Map_walk_models_mode23` | `src/main/game_800203A8.c` | 416 | 22 lines -> in place error (build failed) | refused-form:frame-sibling | kept FUNCTIONAL (not reached) |  |
| `Fade_draw_overlay` | `src/main/game_80017618.c` | 268 | 24 lines -> in place 21 lines | refused-form:frame-sibling | kept FUNCTIONAL (not reached) |  |
| `Moji_frame_step` | `src/main/game_800485E4.c` | 304 | 24 lines -> in place 24 lines | refused-form:frame-sibling | kept FUNCTIONAL (not reached) |  |
| `StgFx_spray` | `src/main/game_80043F34.c` | 764 | 24 lines -> in place 4 lines | codegen | kept FUNCTIONAL (attempted) | the in-place 4 lines are the prologue order of the argument copies (a2, a3, a1 against a1, a3, a2); `odds_v` first or set before the clamps 4, no `odds_v` 6, set after the clamps 12, the row clamp first 19 / 768 B; the body also holds byte-offset record casts; restored |
| `Tile_draw_by_depth` | `src/main/game_800203A8.c` | 424 | 24 lines -> in place 18 lines | codegen | kept FUNCTIONAL (not reached) |  |
| `func_8004B414` | `src/main/game_800485E4.c` | 440 | 24 lines -> in place 23 lines (build failed) | codegen | kept FUNCTIONAL (not reached) |  |
| `Actor_aim_turn_step` | `src/main/game_8003BE40.c` | 192 | 27 lines -> in place 27 lines | refused-form:one-use-pointer(D7) | kept FUNCTIONAL (not reached) |  |
| `Moji_draw_window_background` | `src/main/game_800485E4.c` | 1964 | 27 lines -> in place 26 lines | refused-form:frame-sibling | kept FUNCTIONAL (not reached) |  |
| `Start_down_menu_step` | `src/main/game_8005ECE0.c` | 1256 | 28 lines -> in place 24 lines | codegen | kept FUNCTIONAL (not reached) |  |
| `func_800176DC` | `src/main/game_80017618.c` | 88 | 28 lines -> in place 28 lines (build failed) | codegen | kept FUNCTIONAL (not reached) |  |
| `Cd_read_buffer_start` | `src/main/game_80017618.c` | 228 | 30 lines -> in place 23 lines (build failed) | codegen | kept FUNCTIONAL (not reached) |  |
| `Mesh_draw_gouraud_quads` | `src/main/game_800203A8.c` | 484 | 31 lines -> in place 31 lines (build failed) | codegen | kept FUNCTIONAL (not reached) |  |
| `Actor_draw_all` | `src/main/game_800203A8.c` | 500 | 32 lines -> in place 2 lines | codegen | kept FUNCTIONAL (screened) | the in-place 2 lines are a numeric `lui`/`ori` address of Draw_timer_last: the fixed-address substitution for a game extern is refused (11-04) |
| `Stage_pickup_spray` | `src/main/game_80043F34.c` | 1028 | 32 lines -> in place 21 lines | codegen | kept FUNCTIONAL (not reached) |  |
| `Moji_cmd_E4_answer_swap` | `src/main/game_800485E4.c` | 636 | 33 lines -> in place 22 lines | codegen | kept FUNCTIONAL (not reached) |  |
| `Cd_supervise` | `src/main/game_80017618.c` | 336 | 37 lines -> in place 19 lines (build failed) | refused-form:one-use-pointer(D7) | kept FUNCTIONAL (not reached) |  |
| `Cd_flush_marked_image_pages` | `src/main/game_80017618.c` | 152 | 38 lines -> in place 38 lines (build failed) | refused-form:word-over-halfwords | kept FUNCTIONAL (not reached) |  |
| `Sound_init` | `src/main/game_80017618.c` | 436 | 38 lines -> in place 25 lines | codegen | kept FUNCTIONAL (not reached) |  |
| `Camera_build_orbit_matrix` | `src/main/game_80037534.c` | 880 | 40 lines -> in place 40 lines | codegen | kept FUNCTIONAL (not reached) |  |
| `Pool_flush_pending_frees` | `src/main/game_80031618.c` | 328 | 42 lines -> 42 lines | codegen | kept FUNCTIONAL (not reached) |  |
| `Actor_test_pool_room` | `src/main/game_800358F0.c` | 244 | 43 lines -> 43 lines | codegen | kept FUNCTIONAL (not reached) |  |
| `Hud_draw_sprite_coloured` | `src/main/game_800485E4.c` | 292 | 43 lines -> 43 lines | refused-form:carry-temp | kept FUNCTIONAL (screened) | the plain statement order matches the bytes (m7-frc3), but its fixture places D_80098934 inside the primitive, so the PC build needs the carry temp `page`, refused 11-02 (Carry Q2 admits it only when no temp-free order matches): a ruling question, see the report |
| `StgFx_step_effect` | `src/main/game_80043F34.c` | 592 | 43 lines -> 43 lines | codegen | kept FUNCTIONAL (not reached) |  |
| `Map_trigger_lookup` | `src/main/game_800485E4.c` | 1140 | 45 lines -> 45 lines | refused-form:frame-sibling | kept FUNCTIONAL (not reached) |  |
| `Moji_cmd_CE_name_entry` | `src/main/game_800485E4.c` | 1316 | 48 lines -> 48 lines | codegen | kept FUNCTIONAL (not reached) |  |
| `func_8005D6E8` | `src/main/game_800485E4.c` | 216 | 48 lines -> 48 lines | refused-form:one-use-pointer(D7) | kept FUNCTIONAL (not reached) |  |
| `Mesh_draw_gouraud_tris` | `src/main/game_800203A8.c` | 436 | 49 lines -> 49 lines | codegen | kept FUNCTIONAL (not reached) |  |
| `Sound_mixer_step` | `src/main/game_80017618.c` | 1024 | 49 lines -> 49 lines | codegen | kept FUNCTIONAL (not reached) |  |
| `Moji_build_window_prims` | `src/main/game_800485E4.c` | 556 | 50 lines -> 50 lines | refused-form:frame-sibling | kept FUNCTIONAL (not reached) |  |
| `Nearobj_collide_pairs` | `src/main/game_8003450C.c` | 416 | 51 lines -> 51 lines | codegen | kept FUNCTIONAL (not reached) |  |
| `Stage_idx_apply_choices` | `src/main/game_80037534.c` | 1068 | 52 lines -> 52 lines | codegen | kept FUNCTIONAL (not reached) |  |
| `Start_pair_digits_draw` | `src/main/game_8005ECE0.c` | 236 | 53 lines -> 53 lines | codegen | kept FUNCTIONAL (not reached) |  |
| `Map_probe_trigger_part` | `src/main/game_800485E4.c` | 696 | 54 lines -> 54 lines | refused-form:do-while0 | kept FUNCTIONAL (not reached) |  |
| `Map_edge_move` | `src/main/game_800485E4.c` | 1136 | 57 lines -> 57 lines | codegen | kept FUNCTIONAL (not reached) |  |
| `Actor_pools_update_distances` | `src/main/game_800358F0.c` | 552 | 58 lines -> 58 lines | codegen | kept FUNCTIONAL (not reached) |  |
| `Map_ground_height` | `src/main/game_800485E4.c` | 572 | 58 lines -> 58 lines | codegen | kept FUNCTIONAL (not reached) |  |
| `Start_strip_digits_draw` | `src/main/game_8005ECE0.c` | 240 | 60 lines -> 60 lines | codegen | kept FUNCTIONAL (not reached) |  |
| `Cd_state_read_range` | `src/main/game_80017618.c` | 688 | 61 lines -> 61 lines | codegen | kept FUNCTIONAL (not reached) |  |
| `func_8002C8CC` | `src/main/game_8002C794.c` | 324 | 61 lines -> 61 lines | codegen | kept FUNCTIONAL (not reached) |  |
| `Camera_build_eye` | `src/main/game_8001DDE4.c` | 368 | 63 lines -> 63 lines | codegen | kept FUNCTIONAL (not reached) |  |
| `Hud_draw_weapon_gauge` | `src/main/game_800485E4.c` | 520 | 63 lines -> 63 lines | refused-form:frame-sibling | kept FUNCTIONAL (not reached) |  |
| `Shadow_queue_actor_unclamped` | `src/main/game_8002C794.c` | 312 | 64 lines -> 64 lines | refused-form:frame-sibling | kept FUNCTIONAL (not reached) |  |
| `Contact_test_object` | `src/main/game_800485E4.c` | 1568 | 66 lines -> 66 lines | refused-form:frame-sibling | kept FUNCTIONAL (not reached) |  |
| `func_80048EA4` | `src/main/game_800485E4.c` | 872 | 66 lines -> 66 lines | codegen | kept FUNCTIONAL (not reached) |  |
| `func_8002EA50` | `src/main/game_8002D004.c` | 1088 | 68 lines -> 68 lines | codegen | kept FUNCTIONAL (not reached) |  |
| `Effect_scale_start` | `src/main/game_80047318.c` | 848 | 71 lines -> 71 lines | codegen | kept FUNCTIONAL (not reached) |  |
| `Moji_run_windows` | `src/main/game_800485E4.c` | 1980 | 71 lines -> 71 lines | codegen | kept FUNCTIONAL (not reached) |  |
| `Effect_scale_step_fade` | `src/main/game_80047318.c` | 1064 | 72 lines -> 72 lines | codegen | kept FUNCTIONAL (not reached) |  |
| `Screen_curtain_draw` | `src/main/game_800155A4.c` | 324 | 74 lines -> 74 lines | refused-form:frame-sibling | kept FUNCTIONAL (not reached) |  |
| `Effect_draw_queued_sprites` | `src/main/game_8002D004.c` | 1172 | 75 lines -> 75 lines | refused-form:frame-sibling | kept FUNCTIONAL (not reached) |  |
| `Moji_cmd_B8_answer_list_build` | `src/main/game_800485E4.c` | 928 | 75 lines -> 75 lines | codegen | kept FUNCTIONAL (not reached) |  |
| `Score_records_init` | `src/main/game_80064060.c` | 396 | 76 lines -> 76 lines | codegen | kept FUNCTIONAL (not reached) |  |
| `Contact_push_out` | `src/main/game_800485E4.c` | 1620 | 79 lines -> 79 lines | refused-form:frame-sibling | kept FUNCTIONAL (not reached) |  |
| `Model_draw_jointed_pools` | `src/main/game_800203A8.c` | 432 | 79 lines -> 79 lines | codegen | kept FUNCTIONAL (not reached) |  |
| `func_80049C54` | `src/main/game_800485E4.c` | 1036 | 80 lines -> 80 lines | codegen | kept FUNCTIONAL (not reached) |  |
| `Map_clip_diamond` | `src/main/game_800485E4.c` | 448 | 87 lines -> 87 lines | codegen | kept FUNCTIONAL (not reached) |  |
| `Math_steer_direction` | `src/main/actor_anim.c` | 696 | 99 lines -> 99 lines | codegen | kept FUNCTIONAL (not reached) |  |
| `Hud_step` | `src/main/game_800485E4.c` | 1128 | 106 lines -> 106 lines | codegen | kept FUNCTIONAL (not reached) |  |
| `Map_probe_ceiling` | `src/main/game_800485E4.c` | 764 | 106 lines -> 106 lines | codegen | kept FUNCTIONAL (not reached) |  |
| `Scene_draw_step` | `src/main/game_800203A8.c` | 852 | 111 lines -> 111 lines | refused-form:frame-sibling | kept FUNCTIONAL (not reached) |  |
| `Stage_fade_step` | `src/main/game_80043F34.c` | 1296 | 115 lines -> 115 lines | codegen | kept FUNCTIONAL (not reached) |  |
| `Map_draw_tiles` | `src/main/game_800203A8.c` | 1700 | 116 lines -> 116 lines | codegen | kept FUNCTIONAL (not reached) |  |
| `Player_draw_prepare` | `src/main/game_800203A8.c` | 932 | 116 lines -> 116 lines | codegen | kept FUNCTIONAL (not reached) |  |
| `Pool_reset_actor_pools` | `src/main/game_8002D004.c` | 680 | 116 lines -> 116 lines | codegen | kept FUNCTIONAL (not reached) |  |
| `Fx_grid_draw` | `src/main/game_80064060.c` | 1040 | 120 lines -> 120 lines | refused-form:frame-sibling | kept FUNCTIONAL (not reached) |  |
| `Map_wall_probe` | `src/main/game_800485E4.c` | 1112 | 120 lines -> 120 lines | refused-form:frame-sibling | kept FUNCTIONAL (not reached) |  |
| `Effect_draw_queued_squares` | `src/main/game_8002D004.c` | 740 | 125 lines -> 125 lines | refused-form:frame-sibling | kept FUNCTIONAL (not reached) |  |
| `Map_collide_move` | `src/main/game_800485E4.c` | 1820 | 128 lines -> 128 lines | refused-form:frame-sibling | kept FUNCTIONAL (not reached) |  |
| `Model_draw_block_bounded` | `src/main/game_800203A8.c` | 1088 | 133 lines -> 133 lines | refused-form:frame-sibling | kept FUNCTIONAL (not reached) |  |
| `Mesh_draw_textured` | `src/main/game_800203A8.c` | 1152 | 137 lines -> 137 lines | codegen | kept FUNCTIONAL (not reached) |  |
| `Map_clip_octagon` | `src/main/game_800485E4.c` | 764 | 138 lines -> 138 lines | codegen | kept FUNCTIONAL (not reached) |  |
| `Effect_draw_radial_mesh` | `src/main/game_800203A8.c` | 936 | 140 lines -> 140 lines | codegen | kept FUNCTIONAL (not reached) |  |
| `Model_draw_jointed_block` | `src/main/game_800203A8.c` | 1072 | 147 lines -> 147 lines | codegen | kept FUNCTIONAL (not reached) |  |
| `Mesh_draw_colour_attributes` | `src/main/game_800203A8.c` | 996 | 151 lines -> 151 lines | codegen | kept FUNCTIONAL (not reached) |  |
| `func_8002EE90` | `src/main/game_8002D004.c` | 1304 | 152 lines -> 152 lines | refused-form:frame-sibling | kept FUNCTIONAL (not reached) |  |
| `Load_screen_spin_step` | `src/main/game_80017618.c` | 796 | 156 lines -> 156 lines | codegen | kept FUNCTIONAL (not reached) |  |
| `Model_draw_entry_mode1` | `src/main/game_800203A8.c` | 2072 | 161 lines -> 161 lines | codegen | kept FUNCTIONAL (not reached) |  |
| `Moji_cmd_E9_number_entry` | `src/main/game_800485E4.c` | 1828 | 161 lines -> 161 lines | codegen | kept FUNCTIONAL (not reached) |  |
| `Model_draw_entry_mode2` | `src/main/game_800203A8.c` | 2412 | 170 lines -> 170 lines | refused-form:frame-sibling | kept FUNCTIONAL (not reached) |  |
| `Load_screen_close_ring` | `src/main/game_80017618.c` | 1624 | 171 lines -> 171 lines | refused-form:frame-sibling | kept FUNCTIONAL (not reached) |  |
| `Nearobj_pick_screen_centre` | `src/main/game_8003450C.c` | 1444 | 173 lines -> 173 lines | refused-form:frame-sibling | kept FUNCTIONAL (not reached) |  |
| `Backdrop_draw_layers` | `src/main/game_800203A8.c` | 1320 | 174 lines -> 174 lines | codegen | kept FUNCTIONAL (not reached) |  |
| `Model_draw_entry_mode0` | `src/main/game_800203A8.c` | 1988 | 183 lines -> 183 lines | refused-form:frame-sibling | kept FUNCTIONAL (not reached) |  |
| `Stage_trigger_test` | `src/main/game_800485E4.c` | 2256 | 195 lines -> 195 lines | codegen | kept FUNCTIONAL (not reached) |  |
| `Debug_draw_crash_screen` | `src/main/game.c` | 1228 | 196 lines -> 196 lines | codegen | kept FUNCTIONAL (not reached) |  |
| `Model_draw_entry_mode3` | `src/main/game_800203A8.c` | 1988 | 199 lines -> 199 lines | refused-form:frame-sibling | kept FUNCTIONAL (not reached) |  |
| `Model_block_draw` | `src/main/game_8002D004.c` | 984 | 214 lines -> 214 lines | codegen | kept FUNCTIONAL (not reached) |  |
| `Model_draw_billboard` | `src/main/game_800203A8.c` | 1344 | 216 lines -> 216 lines | refused-form:frame-sibling | kept FUNCTIONAL (not reached) |  |
| `Cd_state_read_chunks` | `src/main/game_80017618.c` | 3236 | 231 lines -> 231 lines | refused-form:frame-sibling | kept FUNCTIONAL (not reached) |  |
| `Mesh_draw_sequential_colours` | `src/main/game_800203A8.c` | 1744 | 279 lines -> 279 lines | codegen | kept FUNCTIONAL (not reached) |  |
| `Tile_split_quad` | `src/main/game_800203A8.c` | 1344 | 284 lines -> 284 lines | codegen | kept FUNCTIONAL (not reached) |  |
| `Map_part_slope_height` | `src/main/game_800485E4.c` | 3116 | 292 lines -> 292 lines | codegen | kept FUNCTIONAL (not reached) |  |
| `Mesh_draw_indexed_colours` | `src/main/game_800203A8.c` | 1796 | 324 lines -> 324 lines | refused-form:frame-sibling | kept FUNCTIONAL (not reached) |  |
| `Nearobj_pair_collide` | `src/main/game_8003450C.c` | 2060 | 363 lines -> 363 lines | refused-form:frame-sibling | kept FUNCTIONAL (not reached) |  |
| `Tile_draw` | `src/main/game_800203A8.c` | 1740 | 427 lines -> 427 lines | refused-form:frame-sibling | kept FUNCTIONAL (not reached) |  |
| `Tile_draw_subdivided` | `src/main/game_800203A8.c` | 1848 | 437 lines -> 437 lines | refused-form:frame-sibling | kept FUNCTIONAL (not reached) |  |
| `Actor_anim_decode_frames` | `src/main/actor_anim.c` | 1996 | 471 lines -> 471 lines | refused-form:frame-sibling | kept FUNCTIONAL (not reached) |  |
| `Map_part_collide` | `src/main/game_800485E4.c` | 9532 | 1707 lines -> 1707 lines | codegen | kept FUNCTIONAL (not reached) |  |


## Light_bake_item_faces: two restores before the final promotion

The first promotion (`63929eb7b8`) put its FAKEMATCH marker on two lines above the description comment, so `tools/fakematch.py` did
not read it as an edited-body marker at the promotion commit (its body walk then reported the edit as a change). `4a0d1cddf2` restored
the FUNCTIONAL definition and `90492615e1` promoted it again with a one-line marker directly above the definition. With the marker read,
devicelint D17 flagged the body's `*(u32 *)(item + 4)` item read as a hand cast in a ps1-split body; `e8cd1cd913` restored the
FUNCTIONAL definition again and `310d9aa9a4` promoted it with the item word read through a local typed `Item` record (`PS1_LAYOUT(Item,
8)`). Both restores put back the FUNCTIONAL body this task had promoted (no other function was demoted). The final promotion's linked
diff is a MATCH, its fakematch body walk is clean, devicelint `--range` has 0 findings, functest PASS 16,882 checks, and the mutant
(`v[2].vy` from `wv >> 16`) FAILs 751 of 16,882. Its locals already had names (a FAKEMATCH body accepts a later rename only from default
names), so its naming pass has nothing to change.

## formlint at the tip

`tools/formlint.py --range 64e42d0341` first reported the three promotions. Every NEEDED site got a comment with its figures
(`d659a97236` for Light_bake_item_faces and Contact_reflect_speed, comment-only; Hud_draw_sprite's in its re-promotion). Hud_draw_sprite
also had two PLAIN MATCHES, its `u` and `v` locals as `u32`. That is a body edit, which a FAKEMATCH body may not take after its
promotion, so `77364b1aae` restored the FUNCTIONAL definition unchanged and `3eb48bc1a9` promoted it again with the `u32` locals
(linked MATCH, functest PASS 4,885, mutant FAIL 955 of 4,885). One PLAIN MATCH is not applied: caching `spr->v` in a new local. Its
second read is the `PS1_GET_BYTE_BYTE_HALF_WORD(spr->u, spr->v, spr->clut)` argument, which names the field for the PC arm; the PS1 arm
reads the word at `&spr->u` and does not compile that argument, so the variant changes no PS1 code. A comment at `v = spr->v;` says so.

## m7-mainpromo6fix r1 (the review's two P2 findings)

- **Light_bake_item_faces.** The local `Item` view read one field (`prims`), under the two-field minimum of the 2026-11-10 record-area
  view ruling. The old `*(u32 *)(item + 4)` form is a hand cast that D17 refuses in a ps1-split body. The callers pass `&words[i]` of a
  `u32` list, so the parameter is now `u32 *item` and the word is `item[1]`, a plain element read with no view and no cast. The prototype
  (`include/gamehelpers.h`), both callers (the `(u8 *)` casts dropped), the fixture and the `FTG_D` hook follow. Through `e52022f603`
  (restore) and `dbca0cf0a4` (edited-body promotion): diff.py MATCH for it, `Light_stage_models` and `Light_fixed_models`; make check
  251 files byte-identical; functest PASS 16,882 / 12,030 / 2,004 checks; the hand mutant `item[0]` aborts the fixture
  (`ps1_to_host: address 0x80a5a5a5 is not in PS1 RAM`).
- **Hud_draw_sprite `spr->v`.** formlint's variant puts a `__typeof__(spr->v)` local in the `b1` argument of
  `PS1_GET_BYTE_BYTE_HALF_WORD`. Measured: diff.py MATCH and functest PASS (4,885 checks), but the registered macro takes real adjacent
  fields of one base (its PC arm takes `&(b1)`), so a local there breaks its terms. formlint already treated the earlier ps1-split read
  macros' arguments as address-taken fields, not cacheable reads (`db3db7b95a`), but `PS1_GET_HALF_BYTE_BYTE_WORD`,
  `PS1_GET/SET_BYTE_BYTE_HALF_WORD` and `PS1_SET_BYTE_QUAD_WORD` were missing from its table. `291de8ab53` adds them, with two tests
  (the clean result, and the false positive when they are unknown). formlint now prints 0 PLAIN MATCHES for Hud_draw_sprite; its body is unchanged.
