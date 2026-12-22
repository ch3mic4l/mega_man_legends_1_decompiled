# m7-frameslot2: frame-pad FAKEMATCH bodies, sorted against W7's frame-slot lever

Task m7-frameslot2 r1 (decomp lane, 2026-12-05, BASE `0ed1a942b3`). Lever: opusswarm2 W7 (`a120348b66`, F099 `Fx_grid_draw`), a used,
sign-extended local whose spill slot cc1 2.7.2 keeps after combine folds its uses away (see m7-frameslot1's brief).

## Count

`git grep -n 'FAKEMATCH(frame-pad'` gives 84 lines at BASE: **74 body markers** in game C and 10 functest header lines
(`src/pc/functest/*.c`, which name the tier of the body they test). The table lists the 74 bodies; repeated names are copies of
one stage function in several overlays.

## Method

One MJS job (261205-210442-c74fa7, BASE+claim `79a5ef3274`, home-only) built the tree and ran objdump on each body's own built
object, which is byte-identical to the original (`make check`). Per frame word (4 B) the map has: `a` the outgoing-argument area
(sp+0..15 in a non-leaf frame), `R` a register saved by the prologue, `S` a word stored and loaded, `s` only stored, `l` only
loaded, `&` a word whose address is formed (`addiu rX,sp,N`; an aggregate passed by address, so the `.` words after it may belong
to that aggregate and the gap figure is then an upper bound), `.` untouched. The last `.` after the saved registers is the
8-byte alignment word and is not counted. The scan reads `sw/sh/sb/lw/lh/lb` only, not GTE `swc2`/`lwc2` (one row, noted).

Classes: **(a)** a single 8-byte untouched slot strictly between spill slots (W7's case); **(a-edge)** a single 8-byte untouched
slot in a non-leaf frame at the edge of the local area (between the argument area and the first spill slot or the saved
registers); **(b)** a leaf frame: no call, so no pseudo is live across a call, every pseudo gets a temporary register and none is
ever given a stack slot, which the lever needs; **(c)** more than 8 untouched bytes, which one folded SImode slot (4 B, rounded to
8) cannot cover; **(d)** no untouched frame word at all.

| site | function | frame | gap B | map | class | note |
|---|---|---|---|---|---|---|
| `src/main/actor_anim.c:258` | Actor_anim_step_secondary | 0x8 | 8 | .. | b | 8 B leaf frame, nothing stored: no call, so every pseudo gets a temporary register and none gets a slot |
| `src/main/actor_anim.c:340` | Actor_anim_step_pose | 0x20 | 8 | aaaa..R. | a-edge | 8 B between the argument area and the saved registers; 1 saved regs, no spill slots: low pressure |
| `src/main/cd_loader.c:3524` | Sce_flag_test | 0x8 | 8 | .. | b | 8 B leaf frame, nothing stored: no call, so every pseudo gets a temporary register and none gets a slot |
| `src/main/world_draw.c:1867` | Model_draw_entry_mode0 | 0x70 | 20 | aaaa..&&&&&.S.SSS.RSSSRSRRRR | c | 20 B untouched in 0x10+8[a&] 0x2C+4[&S] 0x34+4[SS] 0x44+4[SR] |
| `src/main/world_draw.c:2726` | Model_draw_entry_mode2 | 0x70 | 20 | aaaa..&&&&&.S.SSS.RSSSRSRRRR | c | 20 B untouched in 0x10+8[a&] 0x2C+4[&S] 0x34+4[SS] 0x44+4[SR] |
| `src/main/world_draw.c:3290` | Model_draw_entry_mode3 | 0x70 | 20 | aaaa..&&&&&.S.SSS.RSSSRSRRRR | c | 20 B untouched in 0x10+8[a&] 0x2C+4[&S] 0x34+4[SS] 0x44+4[SR] |
| `src/main/world_draw.c:3662` | Player_draw_mesh_parts | 0x68 | 32 | aaaa....&ll.S...RRRRRRRRRR | c | 32 B untouched in 0x10+16[a&] 0x2C+4[lS] 0x34+12[SR] |
| `src/main/actor_math.c:1387` | Math_compute_launch_pitch | 0x40 | 12 | aaaasSs...RRRRRR | c | 12 B untouched in 0x1C+12[sR] |
| `src/main/nearobj_slots.c:62` | Nearobj_project_and_clear_vertices | 0x10 | 12 | ..&. | b | leaf; one untouched word (sp+4) beside the GTE SXY2 store at sp+0 (the scan does not count swc2): no call, so no pseudo is ever spilled |
| `src/main/fog_chase.c:131` | Actor_select_forward_target | 0xA8 | 52 | aaaa..........SSSS..SS&SSSSS&SS.RRSSSSRRRR | c | 52 B untouched in 0x10+40[aS] 0x48+8[SS] 0x7C+4[SR] |
| `src/main/camera.c:313` | Stage_idx_break_cell_step | 0x20 | 8 | aaaa..R. | a-edge | 8 B between the argument area and the saved registers; 1 saved regs, no spill slots: low pressure |
| `src/main/camera.c:441` | Camera_aim_at_target | 0x88 | 96 | aaaa........................RRRRR. | c | 96 B untouched in 0x10+96[aR] |
| `src/main/weapon_attacks.c:438` | Weapon_kick_init | 0x38 | 24 | aaaa......RRR. | c | 24 B untouched in 0x10+24[aR] |
| `src/main/start_menu.c:1700` | Start_weapon_charge_draw | 0x38 | 8 | aaaa..SSRRRRR. | a-edge | 8 B between the argument area and the first spill slot; 5 saved regs, 2 spill words |
| `src/main/memcard_save.c:1680` | Save_encode_title_glyphs | 0x30 | 48 | ............ | c | leaf, 0x30 B untouched (over 8) |
| `src/main/model_jointed_unflagged.c:50` | Model_draw_jointed_unflagged | 0x58 | 28 | aaaa&ll...&.&...RRRRR. | c | 28 B untouched in 0x1C+12[l&] 0x2C+4[&&] 0x34+12[&R] |
| `src/ovl/shl_03/trail_shot.c:121` | Shl03_update_shot | 0x40 | 32 | aaaa........RRR. | c | 32 B untouched in 0x10+32[aR] |
| `src/ovl/shl_04/follow_effect.c:60` | Shl04_update_follow | 0x68 | 64 | aaaa........&s........RRR. | c | 64 B untouched in 0x10+32[a&] 0x38+32[sR] |
| `src/ovl/shl_04/follow_effect.c:163` | Shl04_update_follow_matrix | 0x90 | 56 | aaaa&ll.......&s&.......&SSSSSSSRRRR | c | 56 B untouched in 0x1C+28[l&] 0x44+28[&&] |
| `src/ovl/shl_06/spread_shot.c:57` | Shl06_initialize_spread_shots | 0x60 | 60 | aaaa..S.............RRRR | c | 60 B untouched in 0x10+8[aS] 0x1C+52[SR] |
| `src/ovl/shl_06/spread_shot.c:100` | Shl06_update_shot | 0x38 | 32 | aaaa........RR | c | 32 B untouched in 0x10+32[aR] |
| `src/ovl/shl_07/attract_effect.c:24` | Shl07_initialize_attraction | 0x30 | 24 | aaaa......RR | c | 24 B untouched in 0x10+24[aR] |
| `src/ovl/shl_0a/ballistic_shell.c:118` | Shl_update_ballistic_shell | 0x38 | 32 | aaaa........RR | c | 32 B untouched in 0x10+32[aR] |
| `src/ovl/st00/scene_cues.c:245` | Title_step_cue_00_timed_actor_modes | 0x8 | 8 | .. | b | 8 B leaf frame, nothing stored: no call, so every pseudo gets a temporary register and none gets a slot |
| `src/ovl/st00/scene_cues.c:819` | St00_setup_ruin_exit_scene | 0x28 | 8 | aaaa..RRR. | a-edge | 8 B between the argument area and the saved registers; 3 saved regs, no spill slots: low pressure |
| `src/ovl/st00/scene_actors.c:2625` | Stg_throwable_fly | 0x38 | 24 | aaaa......RRR. | c | 24 B untouched in 0x10+24[aR] |
| `src/ovl/st00/scene_actors.c:2737` | Stg_step_launched_object_blink_out | 0x30 | 16 | aaaa....RRR. | c | 16 B untouched in 0x10+16[aR] |
| `src/ovl/st02/opening_flight_scene.c:1139` | Stg_scene_init_script | 0x30 | 8 | aaaa..RRRRR. | a-edge | 8 B between the argument area and the saved registers; 5 saved regs, no spill slots: low pressure |
| `src/ovl/st02/flight_motion.c:1293` | St02_step_tumbling_arc_fx | 0xA0 | 80 | aaaa&ss...&SSSSSSS................&.RRR. | c | 80 B untouched in 0x1C+12[s&] 0x48+64[S&] 0x8C+4[&R] |
| `src/ovl/st03/forest_dialog_lead.c:247` | Stg_step_forest_dialog_lead | 0x28 | 16 | aaaa....RR | c | 16 B untouched in 0x10+16[aR] |
| `src/ovl/st03/hoverers_tile_cubes.c:865` | Stg_hoverer_chase_player | 0x58 | 32 | aaaassSs........RRRRR. | c | 32 B untouched in 0x20+32[sR] |
| `src/ovl/st05/title_intro_raid_scenes.c:363` | Title_init_object_tables | 0x20 | 8 | aaaa..RR | a-edge | 8 B between the argument area and the saved registers; 2 saved regs, no spill slots: low pressure |
| `src/ovl/st05/paprika_and_talkers.c:794` | St05_step_downtown_contact_actor | 0x20 | 8 | aaaa..RR | a-edge | 8 B between the argument area and the saved registers; 2 saved regs, no spill slots: low pressure |
| `src/ovl/st05/stage_objects.c:4741` | Stg_throwable_fly | 0x38 | 24 | aaaa......RRR. | c | 24 B untouched in 0x10+24[aR] |
| `src/ovl/st05/stage_objects.c:4876` | Stg_step_launched_object_blink_out | 0x30 | 16 | aaaa....RRR. | c | 16 B untouched in 0x10+16[aR] |
| `src/ovl/st05/stage_objects.c:6122` | Stg_hoverer_chase_player | 0x58 | 32 | aaaassSs........RRRRR. | c | 32 B untouched in 0x20+32[sR] |
| `src/ovl/st06/cutscene_stage_step.c:50` | St06_cutscene_stage_step | 0x40 | 16 | aaaa....RRRRRRR. | c | 16 B untouched in 0x10+16[aR] |
| `src/ovl/st06/leashed_scene_actors.c:242` | Stg_init_contact_approach | 0x48 | 28 | aaaa&s....&...RRRR | c | 28 B untouched in 0x18+16[s&] 0x2C+12[&R] |
| `src/ovl/st06/flyers_and_routes.c:2904` | Stg_throwable_fly | 0x38 | 24 | aaaa......RRR. | c | 24 B untouched in 0x10+24[aR] |
| `src/ovl/st06/flyers_and_routes.c:3017` | Stg_step_launched_object_blink_out | 0x30 | 16 | aaaa....RRR. | c | 16 B untouched in 0x10+16[aR] |
| `src/ovl/st0a/shots_and_particles.c:1514` | Stg_throwable_fly | 0x38 | 24 | aaaa......RRR. | c | 24 B untouched in 0x10+24[aR] |
| `src/ovl/st0a/shots_and_particles.c:1630` | Stg_step_launched_object_blink_out | 0x30 | 16 | aaaa....RRR. | c | 16 B untouched in 0x10+16[aR] |
| `src/ovl/st0b/effects_and_shots.c:3522` | Stg_throwable_fly | 0x38 | 24 | aaaa......RRR. | c | 24 B untouched in 0x10+24[aR] |
| `src/ovl/st0b/effects_and_shots.c:3641` | Stg_step_launched_object_blink_out | 0x30 | 16 | aaaa....RRR. | c | 16 B untouched in 0x10+16[aR] |
| `src/ovl/st0b/lake_encounter.c:1422` | Stg_turn_z_variant_update | 0x98 | 76 | aaaa&ss...&sssssss................RRRR | c | 76 B untouched in 0x1C+12[s&] 0x48+64[sR] |
| `src/ovl/st0c/subgate_scene_and_near_actors.c:375` | Stg_entry_setup | 0x18 | 0 | aaaaRR | d | no untouched frame word: the unused local moves pseudo order, not the frame |
| `src/ovl/st0c/route_and_facing_actors.c:941` | Stg_turn_z_variant_update | 0x98 | 76 | aaaa&ss...&sssssss................RRRR | c | 76 B untouched in 0x1C+12[s&] 0x48+64[sR] |
| `src/ovl/st0e/ruins_actors.c:3113` | Stg_hoverer_chase_player | 0x58 | 32 | aaaassSs........RRRRR. | c | 32 B untouched in 0x20+32[sR] |
| `src/ovl/st0e/switches_and_objects.c:2130` | Stg_door_open_on_flag_7B1_at_tile | 0x50 | 56 | aaaa..............RR | c | 56 B untouched in 0x10+56[aR] |
| `src/ovl/st10/walker_and_shots.c:690` | Stg_homing_shot_init | 0x68 | 48 | aaaa&S&ll.&...........RRRR | c | 48 B untouched in 0x24+4[l&] 0x2C+44[&R] |
| `src/ovl/st12/near_actor_modes.c:124` | St12_step_actor_model_matrix | 0x60 | 20 | aaaa....&s&sssssss&.RRR. | c | 20 B untouched in 0x10+16[a&] 0x4C+4[&R] |
| `src/ovl/st13/stage_entry_and_ruins_foes.c:1206` | Stg_throwable_fly | 0x38 | 24 | aaaa......RRR. | c | 24 B untouched in 0x10+24[aR] |
| `src/ovl/st13/stage_entry_and_ruins_foes.c:1331` | Stg_step_launched_object_blink_out | 0x30 | 16 | aaaa....RRR. | c | 16 B untouched in 0x10+16[aR] |
| `src/ovl/st13/objects_and_actors.c:2082` | Stg_door_open_on_flag_7B1_at_tile | 0x50 | 56 | aaaa..............RR | c | 56 B untouched in 0x10+56[aR] |
| `src/ovl/st13/actor4e0.c:1437` | Stg_anim_palette_step | 0x30 | 24 | aaaa......R. | c | 24 B untouched in 0x10+24[aR] |
| `src/ovl/st14/stage_objects.c:1924` | Stg_door_open_on_flag_7B1_at_tile | 0x50 | 56 | aaaa..............RR | c | 56 B untouched in 0x10+56[aR] |
| `src/ovl/st14/boss_and_lake_group.c:1918` | Stg_throwable_fly | 0x38 | 24 | aaaa......RRR. | c | 24 B untouched in 0x10+24[aR] |
| `src/ovl/st14/boss_and_lake_group.c:2051` | Stg_step_launched_object_blink_out | 0x30 | 16 | aaaa....RRR. | c | 16 B untouched in 0x10+16[aR] |
| `src/ovl/st14/boss_and_lake_group.c:2681` | Stg_hoverer_chase_player | 0x58 | 32 | aaaassSs........RRRRR. | c | 32 B untouched in 0x20+32[sR] |
| `src/ovl/st14/boss_and_lake_group.c:3164` | Stg_anim_palette_step | 0x30 | 24 | aaaa......R. | c | 24 B untouched in 0x10+24[aR] |
| `src/ovl/st15/epilogue.c:1218` | Stg_anim_palette_step | 0x30 | 24 | aaaa......R. | c | 24 B untouched in 0x10+24[aR] |
| `src/ovl/st16/flight_actors_fx.c:1228` | Stg_anim_palette_step | 0x30 | 24 | aaaa......R. | c | 24 B untouched in 0x10+24[aR] |
| `src/ovl/st17/point_actors_shots.c:2127` | Stg_homing_shot_init | 0x68 | 48 | aaaa&S&ll.&...........RRRR | c | 48 B untouched in 0x24+4[l&] 0x2C+44[&R] |
| `src/ovl/st17/point_actors_shots.c:4286` | Stg_anim_palette_step | 0x30 | 24 | aaaa......R. | c | 24 B untouched in 0x10+24[aR] |
| `src/ovl/st18/takeoff.c:1123` | St18_play_four_frame_uv_anim_once | 0x30 | 16 | aaaa&.l...RR | c | 16 B untouched in 0x14+4[&l] 0x1C+12[lR] |
| `src/ovl/st19/proximity_actor_shots.c:868` | Stg_homing_shot_init | 0x68 | 48 | aaaa&S&ll.&...........RRRR | c | 48 B untouched in 0x24+4[l&] 0x2C+44[&R] |
| `src/ovl/st1a/boss_and_shots.c:737` | Stg_boss_step_release_linked_object | 0x30 | 16 | aaaa....RRR. | c | 16 B untouched in 0x10+16[aR] |
| `src/ovl/st1a/boss_and_shots.c:2145` | Stg_hoverer_chase_player | 0x58 | 32 | aaaassSs........RRRRR. | c | 32 B untouched in 0x20+32[sR] |
| `src/ovl/st1a/boss_and_shots.c:2838` | St1a_init_carrier_attachment | 0x40 | 40 | aaaa..........RR | c | 40 B untouched in 0x10+40[aR] |
| `src/ovl/st1a/boss_and_shots.c:3118` | St1a_spawn_heading_effects_and_fade | 0x48 | 24 | aaaa......RRRRRRR. | c | 24 B untouched in 0x10+24[aR] |
| `src/ovl/st1a/quad_actors_shutters.c:965` | Stg_door_open_on_flag_7B1_at_tile | 0x50 | 56 | aaaa..............RR | c | 56 B untouched in 0x10+56[aR] |
| `src/ovl/st1a/effects.c:1957` | Stg_anim_palette_step | 0x30 | 24 | aaaa......R. | c | 24 B untouched in 0x10+24[aR] |
| `src/ovl/st1d/key_door.c:1019` | Stg_anim_palette_step | 0x30 | 24 | aaaa......R. | c | 24 B untouched in 0x10+24[aR] |
| `src/ovl/st1e/sprite_scroll_textures.c:499` | Stg_anim_palette_step | 0x30 | 24 | aaaa......R. | c | 24 B untouched in 0x10+24[aR] |

Totals: (a) 0, (a-edge) 7, (b) 4, (c) 62, (d) 1 (74).

## Why the lever needs register pressure

In W7's `Fx_grid_draw` the prologue saves s0-s7, fp and ra (frame 0x50): every callee-saved register is in use, so global
allocation leaves `cm` (live across a call) without a hard register and reload gives it a stack slot; its uses are then folded and
its store dropped, and the slot stays, untouched. In a frame where callee-saved registers are still free, a value live across a
call gets the next s register (one more saved word, a different frame map), and a value not live across a call gets a temporary;
neither gives an untouched slot. Five of the seven (a-edge) rows save one to three registers and have no spill slot at all. The
one (a-edge) row with pressure and spill slots is `Start_weapon_charge_draw` (main `start_menu.c`, saves 5, spills at
sp+0x18/0x1C, gap sp+0x10..0x17): the best candidate, out of scope here (loopthresh1).

## Free-file check (step 3, at 21:1x)

Candidates (a-edge; there is no (a) row). Out of scope by the brief: `actor_anim.c` (swfix), `camera.c` (opusswarm2 row
LIVE), `start_menu.c` (loopthresh1), st02 `text.c` (swfix; `git log --no-merges master..swfix` has 9 commits on it). Not
free: st00 `scene_cues.c` (`master..lane8` has `9480adde01`; the queued brief m7-typesweep1 names the file). Free (no LIVE
row in `docs/claims.md`, no queued or running brief among the 30 active servbot tasks names it, no `master..BRANCH` commit on
farmhits, lane3, lane4, swfix, lane6, lane7, lane8, decomp, opusswarm2, fableswarm1): st05 `text.c` and st05 `paprika_and_talkers.c`.
(Old experiment branches `stgapply6-try2` and `stgapply4fix-try`, last commits 2026-11-23, are not lanes.)

## Tries (MJS 261205-211430-676998 at `79a5ef3274`; variants built in the job's scratch tree, nothing committed)

`tools/diff.py --unit U FUNC` against the expected object; frame = the prologue's `addiu sp,sp,-N`. Target frame 32 for both.

| body | form | frame | saved | result |
|---|---|---|---|---|
| Title_init_object_tables (st05 `text.c`) | T0 pad removed | 24 | s0, ra | 6 lines (frame offsets only; code identical) |
| | T1 `set = Sce_flag_test(0x641)` local | 24 | s0, ra | 6 lines (same as T0: `set` stays in v0) |
| | T2 camera-command and cue table in locals, one store each | 32 | s0, s1, ra | 27 lines (one table value held in s1) |
| | T3 both records loaded before the calls | 32 | s0, s1, s2, ra | mismatch (two more saved registers) |
| | T4 `set = (s16)Sce_flag_test(...)`, tested `& 0xFF` | 24 | s0, ra | 8 lines, 180 vs 176 B |
| St05_step_downtown_contact_actor (st05 `paprika_and_talkers.c`) | S0 pad removed | 24 | s0, ra | 6 lines (frame offsets only) |
| | S1 `StgMove *mv` for the three copies | 24 | s0, ra | 6 lines (same as S0) |
| | S2 `kind = actor->f08` read first | 24 | s0, ra | 33 lines, 228 vs 232 B |
| | S3 `flags = actor->f00` read before the handler call | 32 | s0, s1, ra | 41 lines (flags held in s1) |
| | S4 handler pointer in a `StgFn` local | - | - | build error in the variant (not counted as a form) |
| | S5 `kind = (s8)actor->f08`, indexed `& 0xFF` | 24 | s0, ra | 33 lines |

Both bodies: about 15 min, 5 forms counted. No form gives an untouched slot: with s1..s7 free, nothing loses its register.
Both stay exactly as they are (FAKEMATCH(frame-pad), functests kept). Blocker: no register pressure, so the W7 lever cannot
create the slot; the original's extra 8 bytes are a local area our C has no honest source for.

## Carried

- `Start_weapon_charge_draw` (main `start_menu.c`): the one (a-edge) row with full spill pressure; try the lever after loopthresh1.
- (c) rows with an inner 8-byte run between spill slots, beside larger gaps: `Actor_select_forward_target` (sp+0x48, plus 40 B at
  sp+0x10), `Model_draw_entry_mode0/2/3` (4-byte inner words plus 8 B at sp+0x10); the lever could cover an inner run only.
- The (c) rows with `&` maps need the aggregate's real size from the callee before their gap is final.
