# m7-neonpromo1 r1 hard log (neon, 2026-11-25)

BASE: `bbc2c7eafedc82f215642fda95440a657762b189` (`git merge --no-edit master`).
Census: `tools/functriage.py --measure -j 8` at BASE (331 FUNCTIONAL functions; 59 rows in 29-60 lines: 1 brief-skipped, 29 from `m7-stgfamsw4 r1`'s `branch-changed` list, 29 already examined by `m7-stgfamsw4 r1`, 0 unexamined outside those).

## Promoted (4 functions, 2,288 B, all MATCHING)

| Function | Unit | Bytes | Before -> After | Commit(s) | Notes |
|---|---|---:|---|---|---|
| `Stg_route_turn_advance` | st06 | 424 | 30 -> 0 (MATCH) | `f7edd82690`, `2a63aded53` | `abs()` builtin + per-kind `St06RouteRec`/`St06RouteCC` cast (form 2) + flipped `turn_rem > turn_half`; `rec->f4C` NEEDED comment |
| `Stg_route_turn_advance` | st08 | 424 | 41 -> 0 (MATCH) | `f7edd82690`, `2a63aded53` | same 424 B family as st06; `St08RouteRec`/`St08RouteCC` (form 2); functest `st08_Stg_route_turn_advance` passes (1,217 checks) |
| `Stg_route_update_speed` | st06 | 720 | 59 -> 0 (MATCH) | `1e87754390`, `657626f408` | `abs()` + `s16 distance_sum` + `PS1_P(u8, obj->fCC)` without `row` local + reused `braking_distance` (discovered via farm permuter `waflv2b8`, score 10, then cleaned of `new_var`) + `St06RouteCC *route` (D7 R1, leaf function) |
| `Stg_route_update_speed` | st08 | 720 | 59 -> 0 (MATCH) | `1e87754390`, `657626f408` | same 720 B family as st06; `St08RouteRec`/`St08RouteCC` |

## Examined, kept FUNCTIONAL (8 functions, 5,168 B)

| Function | Unit | Bytes | Before -> After | Notes |
|---|---|---:|---|---|
| `St19_step_point_fx_then_flag` | st19 | 440 | 31 -> 17 (428 / 440 B, score 395) | `p = (u8 *)r + 0x2E8` (D7) matches prologue/epilogue; remaining 3 missing instructions are duplicate `a0 * 10` (`sll/addu/sll`) which gcc-2.6.3 CSEs across `D_80117B84[idx]` |
| `Stage_pickup_spray` | main | 1,028 | 32 -> 17 (1,028 / 1,028 B, score 880) | moving `types_a`/`types_b` inside loops hoists them after `beqz s7` to exact size 1,028 B; remaining diffs are prologue `andi v0, a1, 0xff; move s7, v0` and `lui` before `sll` in both preheaders; farm permuter `wafr2oen` (15 min) best 500 used `inline_fn`, no clean hit |
| `Stg_track_player_pitch` | st11 | 456 | 34 -> 34 (452 / 456 B, score 285) | `current`/`target` swap and separate/typed locals did not beat 34 lines (extra `move v0, a2; move s1, v0` + `s1/s2/s3` regalloc; `ovlretry2` farm `smxysvgz` best 130, no hit) |
| `St03_step_area_2_scene_select` | st03 | 724 | 37 -> 37 (728 / 724 B, score 1,132) | blocked by R3 `unprototyped-args`: target passes `0` to `Stg_run_queued_obj_handlers()` (refused 2026-11-02, `stagesingle1` row 43) plus `Scene_slot_actors` scalar addressing |
| `Stg_interactive_object_state` | st00 | 1,080 | 41 -> 41 (not retried) | same 1,080 B family as brief-skipped `st1d:Stg_interactive_object_state` (ruled back to FUNCTIONAL for cancelling arithmetic `n * 10 / 10` in `m7-stgfamsw4fix`) |
| `Pool_flush_pending_frees` | main | 328 | 42 -> 42 (not retried) | blocked by R3 `scalar-extern`: requires scalar extern indexed as array (refused 2026-10-28) |
| `StgFx_step_effect` | main | 592 | 43 -> 35 (592 / 592 B, score 1,285) | adding `case 1: color_or_increment = 0x20;` matches inner switch and exact size 592 B; outer `switch (fx->f0E)` compare order, `D_800B5338` addressing and distance regalloc still differ |
| `St1d_step_burst_then_fade` | st1d | 520 | 48 -> 31 (508 / 520 B, score 485) | `rec->f180[point_index]` removes extra `addiu 0x180`; remaining 3 missing instructions are the same duplicate `a0 * 10` CSE as `st19:St19_step_point_fx_then_flag` |

## Excluded: `branch-changed` from stgfamsw4's 29 rows (17 functions, 11,796 B)

Tested at BASE (`git diff master <b> -- <file>` non-empty and `git log --no-merges master..<b> -- <file>` non-empty across `decomp, farmhits, lane3, lane4, lane6, swfix`):
- `st0e:St0e_step_hit_swing_decay` (300 B, `src/ovl/st0e/ruins_actors.c`: `swfix`)
- `st00:Stg_step_sprite_sequences` (312 B, `src/ovl/st00/scene_actors.c`: `lane3`)
- `st00:Stg_step_sprite_sequences_alt` (312 B, `src/ovl/st00/scene_actors.c`: `lane3`)
- `st00:Stg_step_sequences_ab` (360 B, `src/ovl/st00/scene_actors.c`: `lane3`)
- `st09:Stg_interactive_object_state` (1,080 B, `src/ovl/st09/ground_objects.c`: `lane3, swfix`)
- `st1a:Stg_interactive_object_state` (1,080 B, `src/ovl/st1a/ground_actors.c`: `lane3`)
- `st05:Stg_route_turn_advance` (424 B, `src/ovl/st05/stage_objects.c`: `decomp, farmhits, lane3`)
- `st1a:Stg_init_scaled_motion` (684 B, `src/ovl/st1a/boss_and_shots.c`: `lane3`)
- `st05:St05_test_gate_crossed` (372 B, `src/ovl/st05/trial_opening.c`: `farmhits, lane3`)
- `st1a:Stg_step_scaled_motion` (704 B, `src/ovl/st1a/boss_and_shots.c`: `lane3`)
- `st05:Stg_route_update_speed` (720 B, `src/ovl/st05/stage_objects.c`: `decomp, farmhits, lane3`)
- `main:Map_trigger_lookup` (1,140 B, `src/main/collide_moji_hud.c`: `decomp, swfix`)
- `main:Moji_cmd_CE_name_entry` (1,316 B, `src/main/collide_moji_hud.c`: `decomp, swfix`)
- `main:Moji_build_window_prims` (556 B, `src/main/collide_moji_hud.c`: `decomp, swfix`)
- `main:Map_edge_move` (1,136 B, `src/main/collide_moji_hud.c`: `decomp, swfix`)
- `main:Map_ground_height` (572 B, `src/main/collide_moji_hud.c`: `decomp, swfix`)
- `st06:St06_step_intro` (728 B, `src/ovl/st06/intro_cue_steps.c`: `lane3`)

## Brief-skipped and previously examined (30 rows)

- Brief-skipped: `st1d:Stg_interactive_object_state` (1,080 B, 41 lines).
- Already examined by `m7-stgfamsw4 r1` (29 rows in 29-60 lines at BASE, including 2 promoted on unmerged `swfix` `main:Moji_sub_03_frame_place` and `st1a:Stg_intro_effect_step`): not re-examined; see `m7-stgfamsw4 r1`.
