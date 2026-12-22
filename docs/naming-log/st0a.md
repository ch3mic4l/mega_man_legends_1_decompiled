# Naming log: st0a

Part of `docs/naming-log.md` (split by tools/namingsplit.py, m7-namesplit1): the per-task `## ` sections that name st0a most (general: none), in the old order. A new section goes at the end of the part of the unit the task changed most.

## m7-stagesingle2 r2: st0a teardown

| Source | Name / disposition | Kind | Evidence and scope |
| --- | --- | --- | --- |
| st0a `0x8010CB1C` | keep `func_`; type `StgLinks440` (`part`, `child`); parameter `rec`, local `links` | func, MATCHING; type; fields; locals | Teardown of a record with two child records (+0x528, +0x52C: byte +0xA set to 2) and two parts (+0x4C0, +0x4C4: handed to the `func_800318D8` pool), then the record itself goes back to its pool (`func_8003187C`). Reached only through the wrapper `func_8010F0D4`; the object kind is not shown, and the pools stay unnamed (the m7-g0unit1 paragraph above), so the function keeps `func_`. |

## m7-retry15a r1

All 16 assigned functions remain unchanged FUNCTIONAL: family 92 (nine assigned
copies), family 205 (six copies), and st0a `func_80103098`. No function, global
or field is renamed and no naming claim is added. The typed-halfword probes
do not reproduce the refused +0x15C word store; the existing comments, locals
and fixtures remain. Measurements: `docs/hard/hard-m7-retry15a.md`.

## m7-names42 r1

Naming pass over st0a, st12 and st11 after merging master into swfix (`95d1b541b`). No other lane's branch changes these
three overlays. One comment was added (st0a `func_80109664`); every other MATCHING and FUNCTIONAL function already had
one. Locals and parameters were renamed in 17 functions; no function, global or field was renamed. Each file's
comment-stripped, preprocessed tokens match BASE except for the renamed identifiers, and no renamed function changes
its formlint or extentlint result. The only extentlint change is one fewer hit in st0a `near_actors.c`: the
`/* PS1-layout */` tag that extentlint asked for on the `owner_bytes[7]` store.

| Overlay | Function | Renames |
| --- | --- | --- |
| `st0a` | `func_80109664` | comment added; local `arg0` → `rec` |
| `st0a` | `func_8010A424` | `arg0` → `rec` |
| `st0a` | `func_8010E95C` | `arg1` → `unused` |
| `st0a` | `func_8010E9C8` | `s1` → `blk` |
| `st0a` | `func_8010EBE8` | `s2` → `blk`, `s1` → `dmg` |
| `st0a` | `func_8010EF3C` | `s2` → `blk` |
| `st0a` | `func_80103384` | `arg1` → `owner_bytes`, `arg2` → `counters` |
| `st0a` | `func_80101DA8` | `arg0` → `obj` |
| `st0a` | `func_80102460` | `t` → `left`, `t2` → `left2` |
| `st0a` | `func_801029CC` | `s2` → `sub` |
| `st0a` | `func_801080B8` | `arg1` → `out` |
| `st0a` | `func_80114084` | `temp` → `count` |
| `st12` | `func_80101618`, `func_801017AC` | `a1` → `tbl_off`, `a2` → `prim_off` |
| `st11` | `func_80101218` (FUNCTIONAL) | `s2` → `sub` |
| `st11` | `func_8010139C` | `s2` → `amount` |
| `st11` | `func_801081EC` | `temp` → `cur` |

Families: these are left as proposed rows in `docs/naming.md`, because other lanes' branches change the files of other
copies. `Stg_player_in_front_box` is proposed for st0a `func_80107380` and st11 `func_80103F5C`; the branches that change
other copies' files are decomp (st0b, st13), lane4 (st03) and lane6 (st1a). `Stg_shot_fx_spawn` is proposed for st0a
`func_80113888` and st11 `func_80107DBC`; decomp changes the st17 copy and farmhits the st10 copy. `Stg_entry_setup`
is proposed for st11 `func_8010011C`, which is FUNCTIONAL; decomp changes the st17 and st1d copies.

## m7-sma1 r1

The six F552 copies (st03 `func_80108EC0`, st04 `func_80103498`, st05 `func_8010E73C`, st06 `func_8010A684`, st08 `func_80103ED0`,
st12 `func_80102E44`) and st0a `func_8010BECC` went MATCHING. Naming pass: the F552 copies' 3-line comment names their 12 MATCHING
siblings; three locals renamed (the box test is `|pos - home| < size / 2`, so f14 / f16 are the box's full width and depth, and the
`StgSubBox` comment in the six files now says so instead of "half-sizes"). `func_8010BECC`'s comment and locals were already readable.
**Not renamed**: like their 12 siblings, the F552 copies are the idle choice of an enemy whose kind the code does not show, and
`func_8010BECC` is the set-up of a stage object of unknown kind.

| Function | Unit | Comment | Locals/parameters renamed | Names given |
| --- | --- | --- | --- | --- |
| F552 ×6 (above) | st03 `near_actors`, st04 `text`, st05 `text_8010C8A0`, st06 `text_80107B94`, st08 `text_80102498`, st12 `text_801018E8` | kept (3 lines: names st0a `func_80105D54`); `StgSubBox` comment: width / depth | `wait` → `pause_row`, `hx` → `box_w`, `hz` → `box_d` | none |
| `func_8010BECC` | st0a `text_80108794` | kept (4 lines) | none (`blk`, `slot`, `i`, `shade`, `base_shade`, `bright`) | none |
| F552 ×6 (above) | st03 `text_801048E0`, st04 `text`, st05 `near_actors`, st06 `near_actors`, st08 `near_actors`, st12 `text_801018E8` | kept (3 lines: names st0a `func_80105D54`); `StgSubBox` comment: width / depth | `wait` → `pause_row`, `hx` → `box_w`, `hz` → `box_d` | none |
| F552 ×6 (above) | st03 `text_801048E0`, st04 `text`, st05 `near_actors`, st06 `near_actors`, st08 `near_actors`, st12 `near_actor_modes` | kept (3 lines: names st0a `func_80105D54`); `StgSubBox` comment: width / depth | `wait` → `pause_row`, `hx` → `box_w`, `hz` → `box_d` | none |
| `func_8010BECC` | st0a `woods_boss` | kept (4 lines) | none (`blk`, `slot`, `i`, `shade`, `base_shade`, `bright`) | none |

## m7-rul111a r1

The st0a (0x80108334) and st17 (0x80101A14) `Stg_rowtab_create` copies now match under Carry Q1 (user 2026-11-11).
The existing function name describes their row-table allocation and initialization. Keep their existing long comments, parameter names,
and readable counters; rename local `row_ptr` to `row_entries` in both family copies to identify the group of eight 16-byte entries.
The owner byte remains `f01`: this function only copies it and does not establish its wider meaning. No global or member rename is justified.

## m7-rul111g r1 st0a

`func_80109364` keeps its name: the packet primitive and effect identity are unknown.
Parameters `s`/`base` become `spark`/`color`; locals `t`/`t1f` become `table_value`/`last_value`.
The existing behavior comment stays; the added sentence explains the retained names.
The carry Q1 store form stays unchanged, and the f8 cast records its measured 1-line need.

## m7-rul111e r1

Seven functions went MATCHING under the 2026-11-11 ruling D7 R2 (a real member's own-type pointer, `StgSub *` = `&rec->sub`, used once
after a call). The st0a/st0c/st10 steering family got one short comment, the same text in each copy; st05 `func_8010CE38` (the same
step without the absolute height test, plus a sound on frames 0/8) keeps its proposed name in a shortened comment. **Not renamed**: each
is a scripted or steering step of a stage object whose kind the code does not show, so `func_` stays.

| Function | Unit | Comment | Locals/parameters renamed | Names given |
| --- | --- | --- | --- | --- |
| `func_8010AA28` | st03 `forest_script_dialog` | kept (3 lines) | `r` -> `rec` | none |
| `func_8010AB8C` | st03 `forest_script_dialog` | kept (4 lines; names `Sce_flag_test`) | none (`sub`, `turn`, `dx`, `dz`) | none |
| `func_8010CE38` | st05 `text_8010C8A0` | shortened (4 lines) | none (`tail`, `frame`, `collision_flags`, `result`, `pl`) | proposed `Stg_steer_with_ground_limit` kept |
| `func_8010AA28` | st03 `text_8010A5D0` | kept (3 lines) | `r` -> `rec` | none |
| `func_8010AB8C` | st03 `text_8010A5D0` | kept (4 lines; names `Sce_flag_test`) | none (`sub`, `turn`, `dx`, `dz`) | none |
| `func_8010CE38` | st05 `near_actors` | shortened (4 lines) | none (`tail`, `frame`, `collision_flags`, `result`, `pl`) | proposed `Stg_steer_with_ground_limit` kept |
| `func_801029CC`, `func_801028DC`, `func_80101F5C` | st0a `text`, st0c `text`, st10 `text` | new (3 lines, one text) | none (`tail`, `hit`, `height`, `pl`) | none |
| `func_8010EB74` | st1a `ground_actors` | kept (4 lines) | `res` -> `verdict` | none |

## m7-stgname2 r1
- The near-actor module (`Stg_near_actor_init` / `Stg_near_actor_step`; the mode f09 = f0D & 7 picks one of nine mode handlers, each with
  its own state table) is the same code in 18 stage overlays (st03..st1c). Its helpers: `Stg_player_in_front_box` (the 14 copies still
  `func_`; the earlier proposals were held for callers' formlint findings, applied in this range where it printed any),
  `Stg_near_walk_anim`, `Stg_near_move_speed`, `Stg_near_selected_mode_set` (18 copies each). Existing mechanical comments kept, one
  purpose line added. Renamed with `tools/rename.py batch`; the unit decl headers (`include/ovl/stXX_decls.h`) fixed by hand.
- Mode 3 of the near actor (the wander mode, all 18 overlays): `Stg_wander_run` (its dispatcher, found per overlay through the table it
  reads), `Stg_wander_init`, `Stg_wander_pick` (comment replaced: the old one had the home-box test the wrong way round and called the
  actor "the st05 enemy"), `Stg_wander_walk`, `Stg_wander_circle`.
- Mode 3, the rest: `Stg_wander_turn`, `Stg_wander_turn_away` (18 copies each). Mode 0 (stand and idle action): `Stg_idle_run` (dispatcher,
  17 overlays), `Stg_idle_wait_start` (17), `Stg_idle_wait` (18). The stand-animation helper (`func_801072E0` in st0a) is under the
  families tool's 4-word floor, so it keeps `func_` in every overlay.
- Mode 0, the rest: `Stg_idle_action_end`, and the helper `Stg_near_action_anim` (18 copies each). The state 3 animation-end wait
  (`func_80104F78` in st0a) belongs to a family with two copies in some units, so it keeps `func_`.
- The dispatchers of modes 1, 2, 6, 7 and 8 (18 copies each): `Stg_near_mode1_run` .. `Stg_near_mode8_run`, names that spell the mode
  number while the modes' meanings are open (modes 6, 7, 8 are the ones `Stg_near_selected_mode_set` picks for kinds 0x34, 0x11, 0x49).
  Modes 4 and 5 (`Stg_near_mode4_run`, `Stg_near_mode5_run`) were found as entries 4 and 5 of each overlay's mode table (their state tables start with one family, two copies per unit).

## m7-stgapply27fix r1

Fix round of review m7-stgapply27-r1 (lane6, 2026-11-23). BASE 078268f37d (the Step 0 master merge was already up to date). Census
recomputed under ruling 23 from the exact rows of the live tasks (lane1 m7-stgapply25 r1 / fix r1, lane3 m7-stgapply26 r1 / fix r1, lane4
m7-stmatch1 r1 / fix r1 at file level; decomp m7-mainname17 r1 at section level, the caller functions its net stage diff changes); a file a lane
branch changed is no longer counted as claimed, and m7-stgapply23 r1 (in master, `c6c136c6a3`) is not live.
- **Applied (6 functions, 2,364 B, st0a):** the st0a copies of six 4-copy families named like their st0c/st10/st11 copies (m7-stgname7 r1 rows):
  `Stg_turning_actor_update` (80109664), `Stg_shooter_run` (8010AAD8), `Stg_turning_actor_init` (801094F8), `Stg_shooter_init` (8010AC9C),
  `Stg_shooter_step` (8010ADD8), `Stg_shooter_wait_next_shot` (8010B374).
- **Still blocked (136 families):** a live claim on a copy's file, its symbols list or a caller section; one task and path per family in
  `.team/m7-stgapply27fix-r1-families.md`. `Stg_throwable_fly` waits whole: its st13 copy is in `src/ovl/st13/stage_entry_and_ruins_foes.c` (m7-stgapply26 r1).
  The st0d families (the 132 B one of the m7-stgname15 r1 row, 92 B, 84 B) wait for m7-mainname17 r1, whose `Scene_spawn_list` caller edits are
  inside their bodies.
- **Ineligible (7):** families whose every unnamed copy is a mid-function piece (six groups) or the st14 `80108290` piece.
- **Also:** the m7-mainname16 r1 / m7-stgapply16 r1 / m7-stgapply24 r1 sections repaired; the m7-stgprop1 r1 review fixes (section above).

## m7-stgfam5plus5 r1: st0a

- `st0a:func_801043B8` -> `St0a_defer_record_3C0_free_43B8`: sole direct callee `func_80031824` establishes the pool release; identifier-only rename and complete consumers.
- `st0a:func_80109958` -> `St0a_defer_record_3C0_free_9958`: sole direct callee `func_80031824` establishes the pool release; identifier-only rename and complete consumers.
- `st0a:func_8010AEE4` -> `St0a_defer_record_3C0_free_AEE4`: sole direct callee `func_80031824` establishes the pool release; identifier-only rename and complete consumers.
- `st0a:func_80113A48` -> `St0a_defer_record_48_free_3A48`: sole direct callee `func_80031988` establishes the pool release; identifier-only rename and complete consumers.
- `st0a:func_8010F0D4` -> `St0a_release_woods_boss_F0D4`: New individual name, sole direct callee `St0a_woods_boss_release`; no constant arguments. Verified behaviour in the named direct callee and its definition; identifier-only rename and complete consumers.

## m7-stgsingle33 r1

Resolved the competing single-copy proposal rows using their bodies and dispatch context.

- st00 0x80117094: applied `St00_emit_fx_every_eighth_call_then_free`, the m7-stgsingle23 r1 proposal. `D_8011CD6C` dispatches the kind-3 emitter; the f0B low-bit test and retirement at >0x10 support the cadence/lifetime name over the generic m7-stgsingle9 pulse name. Existing fixture and registries follow the rename. Parameters/locals now name emitter, fx and table_step; bodies retain their original forms.
- st0a 0x80100860: applied `St0a_step_scene_place_player_cd_0A` from m7-stgsingle23 r1; superseded the generic Woods entry name. `D_80114F50[0]` places the player, spawns seven rows and requests CD 0x2000000A. Updated the shared two-function fixture and registries; renamed only scene/player/spawn_index identifiers in the body. The historical pytestfix1 audit keeps its original address/name evidence.
- st0a 0x801011B4: applied `St0a_step_scene_place_player_cd_09` from m7-stgsingle23 r1; superseded the generic Woods CD-entry name. `D_801154C0[0]` places and rotates the player, waits 45 calls, spawns the scene, fades and requests CD 0x20000009. The shared fixture/registries follow the second identifier; scene/player locals retain the body forms.
- Settled the remaining eight conflicts without changing their bodies: st17 spiral (radius/angle/axial depth), st02 reset/effect ramp (reset and timed counters), st04 animation chain and quarter-turn hit check, st05 dual cursors and scene-choice script, st0b mode/payload, st0e flagged-model initializer. Losing rows are superseded; duplicate stgapply29 rows defer to their earlier identical rows. Winners remain proposals for the baseline form/device/extent findings recorded beside them. st02 is additionally held by running lane1 task mml-m7-stgsingle32-r1.
- Full-extent masked-hash census over 10,840 game extents leaves just two st10-st1f func_ singletons without proposals: st13 0x8010D9F8 (60 B) and st14 0x8010D9F8 (56 B). Both are FUNCTIONAL stale caller-frame continuation tails (PC_HOOK/stale_tail), not independently callable stage routines; no honest callable name is proposed. st17 0x80103E6C already has proposals; 0x80105CF8 was already surveyed with its name kept.
- Prior stgsingle31 review: P2 text-cue correction is already in BASE; P3's six stage addresses were dropped by lane1's current claims, so there is no duplicate rename/demotion to resolve here. No historical claim row is edited.
- Final comment review restored the article in the emitter codegen note (the local-identifier replacement had also changed the prose word). C tokens remain unchanged.

## m7-namepass1 r1

| Address | Name | Evidence |
|---|---|---|
| `0x801072E0` | `Stg_near_stand_anim` | Behaviour (m7-namepass1 r1). Near-actor stand and idle handlers store the result in fAC. Returns animation index 1 for low-byte kind 0x11 and 0 otherwise. All 13 in-scope copies have the same 16 linked bytes. |
| `0x80113A68` | `Stg_dispatch_fading_particle_state` | Behaviour (m7-namepass1 r1). The linked `D_80116574` table selects the handler by `f08`. The handlers initialize the particle, fade it and defer release. |

## m7-namepass4 r1

| Address | Name | Evidence |
|---|---|---|
| `st0a 0x8010CBB4` | `St0a_idle_woods_boss_3` (was `func_8010CBB4`) | Behaviour: Slot 3 of the woods boss table D_80116208 returns without updating the record. |
| `st0a 0x80100DD0` | `St0a_idle_placement_cue_0` (was `func_80100DD0`) | Behaviour: The placement cue table D_80115470 uses this empty callback in row 0. |
| `st0a 0x80100DD8` | `St0a_idle_placement_cue_1` (was `func_80100DD8`) | Behaviour: The placement cue table D_80115470 uses this empty callback in row 1. |
| `st0a 0x80100DE0` | `St0a_idle_placement_cue_2` (was `func_80100DE0`) | Behaviour: The placement cue table D_80115470 uses this empty callback in row 2. |
| `st0a 0x80100EE0` | `St0a_idle_placement_cue_6` (was `func_80100EE0`) | Behaviour: The placement cue table D_80115470 uses this empty callback in row 6. |
| `st0a 0x80100EE8` | `St0a_idle_placement_cue_7` (was `func_80100EE8`) | Behaviour: The placement cue table D_80115470 uses this empty callback in row 7. |
| `st0a 0x80100584` | `St0a_idle_area_row_0` (was `func_80100584`) | Behaviour: Stg_area_row_handler_run selects row 0 in D_80114B08. Its first entry in D_80114ADC leaves the area record untouched. |
| `st0a 0x801006D4` | `St0a_idle_area_row_2` (was `func_801006D4`) | Behaviour: Stg_area_row_handler_run selects row 2 in D_80114B08. Its first entry in D_80114AE4 leaves the area record untouched. |
| `st0a 0x801006DC` | `St0a_idle_area_row_3` (was `func_801006DC`) | Behaviour: Stg_area_row_handler_run selects row 3 in D_80114B08. Its first entry in D_80114AE8 leaves the area record untouched. |
| `st0a 0x801006E4` | `St0a_idle_area_row_4` (was `func_801006E4`) | Behaviour: Stg_area_row_handler_run selects row 4 in D_80114B08. Its first entry in D_80114AEC leaves the area record untouched. |
| `st0a 0x801006EC` | `St0a_idle_area_row_5` (was `func_801006EC`) | Behaviour: Stg_area_row_handler_run selects row 5 in D_80114B08. Its first entry in D_80114AF0 leaves the area record untouched. |

## m7-namepass12 r1
- `Stg_npc_rise_away_run` uses `St0a_npc_rise_away_handlers`. The f08 selector dispatches the actor. Named slots include [0] Stg_npc_rise_away_init, [1] Stg_npc_rise_away_step.
- `Stg_leash_obj_run` uses `St0a_leash_obj_handlers`. The f08 selector dispatches the actor. Named slots include [0] Stg_leash_obj_init, [1] Stg_leash_obj_wander, [2] Stg_leash_obj_release, [3] Stg_leash_obj_return_home.
- `Stg_throwable_run` uses `St0a_throwable_handlers`. The f08 selector dispatches the actor. Named slots include [0] Stg_throwable_launch, [1] Stg_throwable_fly, [2] Stg_throwable_break, [3] Stg_step_launched_object_blink_out.
- `Stg_dispatch_and_queue_contact` uses `St0a_aimed_shot_handlers`. The f08 selector dispatches the actor. Named slots include [0] Stg_shot_init, [1] Stg_update_aimed_shot.
- `Stg_near_actor_run` uses `St0a_near_actor_handlers`. The f08 selector dispatches the actor. Named slots include [0] Stg_near_actor_init, [1] Stg_near_actor_step, [2] Stg_near_actor_release.
- `Stg_near_actor_step` uses `St0a_near_actor_mode_handlers`. The f09 selector dispatches the actor. Named slots include [0] Stg_idle_run, [1] Stg_near_mode1_run, [2] Stg_near_mode2_run, [3] Stg_wander_run.
- `Stg_idle_run` uses `St0a_idle_state_handlers`. The state selector dispatches the actor. Named slots include [0] Stg_idle_wait_start, [1] Stg_idle_wait, [2] Stg_idle_action_end, [3] Stg_idle_anim_wait.
- `Stg_near_mode1_run` uses `St0a_near_mode1_state_handlers`. The state selector dispatches the actor. Named slots include [0] Stg_near_mode1_begin, [1] Stg_near_mode1_pick, [2] Stg_near_mode1_walk, [3] Stg_near_mode1_wait.
- `Stg_near_mode4_run` uses `St0a_near_mode4_step_handlers`. The sub.cnt selector dispatches the actor. Named slots include [0] Stg_near_mode4_face_begin, [1] Stg_near_mode4_face_track, [2] Stg_near_mode4_face_anim_wait, [3] Stg_near_mode4_face_end.
- `Stg_near_mode5_run` uses `St0a_near_mode5_step_handlers`. The sub.cnt selector dispatches the actor. Named slots include [0] Stg_near_mode5_face_begin, [1] Stg_near_mode5_face_track, [2] Stg_near_mode5_face_end.
- `Stg_near_mode6_run` uses `St0a_near_mode6_step_handlers`. The sub.cnt selector dispatches the actor. Named slots include [0] Stg_near_mode6_begin, [1] Stg_near_mode4_face_track, [2] Stg_near_mode4_face_anim_wait, [3] Stg_near_mode4_face_end.
- `Stg_near_mode8_run` uses `St0a_near_mode8_step_handlers`. The sub.cnt selector dispatches the actor. Named slots include [0] Stg_near_mode8_face_begin, [1] Stg_near_mode8_face_track, [2] Stg_near_mode8_face_end.
- `Stg_actor_slot_run` uses `St0a_actor_slot_handlers`. The f03 selector dispatches the actor. Named slots include [0] Stg_roaming_npc_step, [1] Stg_talk_npc_step.
- `Stg_run_state_clear_f35C` uses `St0a_hopper_handlers`. The f08 selector dispatches the actor. Named slots include [0] Stg_hopper_init, [1] Stg_actor_shadow_step, [2] Stg_actor_shadow_release.
- `St0a_timed_scene_actor_subtype_handlers`: `St0a_update_timed_scene_actor` at `src/ovl/st0a/woods_boss.c:3635`. The f03 selector dispatches to [0] Stg_step_timed_scene_actor, [1] Stg_step_scene_actor_reply.
- `St0a_homing_orb_handlers`: `St0a_dispatch_homing_orb` at `src/ovl/st0a/shots_and_particles.c:836`. The f08 selector dispatches to [0] Stg_homing_orb_init, [1] Stg_homing_orb_grow, [2] Stg_homing_orb_fly, [3] Stg_homing_orb_fade.
- `St0a_enemy_shot_handlers`: `St0a_dispatch_enemy_shot` at `src/ovl/st0a/shots_and_particles.c:1870`. The f08 selector dispatches to [0] Stg_enemy_shot_init, [1] Stg_enemy_shot_fly_aimed, [2] Stg_enemy_shot_fly_kind1, [3] Stg_enemy_shot_fly_kind2.
- `St0a_sprite_fx_handlers`: `St0a_dispatch_sprite_fx` at `src/ovl/st0a/shots_and_particles.c:2475`. The f08 selector dispatches to [0] Stg_sprite_fx_init, [1] Stg_sprite_fx_fade_grow, [2] Stg_sprite_fx_brighten, [3] Stg_sprite_fx_fade_shrink.
- `St0a_woods_partner_mode_handlers`: `St0a_step_woods_partner_mode` at `src/ovl/st0a/near_actors.c:430`. The f08 selector dispatches to [0] Stg_step_woods_actor_turn_entry, [1] Stg_step_woods_partner_climb, [2] Stg_step_woods_partner_turn_away, [3] Stg_step_woods_partner_descent.
- `St0a_woods_scene_actor_subtype_handlers`: `St0a_step_woods_scene_actor` at `src/ovl/st0a/woods_scenes_and_hopper.c:1610`. The f03 selector dispatches to [0] St0a_set_woods_actor_anim_19_wait_scene_5, [1] St0a_set_woods_actor_anim_9_move_on_scene_5, [2] St0a_step_woods_scene_actor_mode, [3] St0a_step_woods_partner_mode.

## m7-namepass12fix1 r1

Unit-prefix 19 family data names for the shared PC symbol set. Function names and body forms are preserved.
- `0x80116128`: `St0a_actor_slot_handlers` mirrors `Stg_actor_slot_handlers` (family).
- `0x8011656C`: `St0a_aimed_shot_handlers` mirrors `Stg_aimed_shot_handlers` (family).
- `0x80116544`: `St0a_enemy_shot_handlers` mirrors `Stg_enemy_shot_handlers` (family).
- `0x80116410`: `St0a_homing_orb_handlers` mirrors `Stg_homing_orb_handlers` (family).
- `0x801158F4`: `St0a_hopper_handlers` mirrors `Stg_hopper_handlers` (family).
- `0x80115F20`: `St0a_idle_state_handlers` mirrors `Stg_idle_state_handlers` (family).
- `0x801161D8`: `St0a_leash_obj_handlers` mirrors `Stg_leash_obj_handlers` (family).
- `0x80115EF0`: `St0a_near_actor_handlers` mirrors `Stg_near_actor_handlers` (family).
- `0x80115EFC`: `St0a_near_actor_mode_handlers` mirrors `Stg_near_actor_mode_handlers` (family).
- `0x80115F70`: `St0a_near_mode1_state_handlers` mirrors `Stg_near_mode1_state_handlers` (family).
- `0x801160D4`: `St0a_near_mode4_step_handlers` mirrors `Stg_near_mode4_step_handlers` (family).
- `0x801160E4`: `St0a_near_mode5_step_handlers` mirrors `Stg_near_mode5_step_handlers` (family).
- `0x801160F0`: `St0a_near_mode6_step_handlers` mirrors `Stg_near_mode6_step_handlers` (family).
- `0x8011611C`: `St0a_near_mode8_step_handlers` mirrors `Stg_near_mode8_step_handlers` (family).
- `0x80116130`: `St0a_npc_rise_away_handlers` mirrors `Stg_npc_rise_away_handlers` (family).
- `0x80116580`: `St0a_sprite_fx_handlers` mirrors `Stg_sprite_fx_handlers` (family).
- `0x80116530`: `St0a_throwable_handlers` mirrors `Stg_throwable_handlers` (family).
- `0x801162B0`: `St0a_timed_scene_actor_subtype_handlers` mirrors `Stg_timed_scene_actor_subtype_handlers` (family).
- `0x80115960`: `St0a_woods_partner_mode_handlers` mirrors `Stg_woods_partner_mode_handlers` (family).

## m7-namepass15 r1

One name stem per stage-shared role across st00..st1e (data `St<NN>_<stem>`). Rows: [docs/naming/st0a.md](../naming/st0a.md#m7-namepass15-r1).

- `D_801161E8` -> `St0a_ground_height_jitter` (role `ground_height_jitter`; identifier-only).
- `D_80115E74` -> `St0a_near_walk_speeds` (role `near_walk_speeds`; identifier-only).
- `D_80115F30` -> `St0a_idle_wait_delays` (role `idle_wait_delays`; identifier-only).
- `D_8011600C` -> `St0a_near_mode2_state_handlers` (role `near_mode2_state_handlers`; identifier-only).
- `D_80116108` -> `St0a_near_mode7_step_handlers` (role `near_mode7_step_handlers`; identifier-only).
- `D_80116068` -> `St0a_wander_state_handlers` (role `wander_state_handlers`; identifier-only).
- `D_80114B08` -> `St0a_area_handler_rows` (role `area_handler_rows`; identifier-only).
- `D_8011B608` -> `St0a_talk_camera_target` (role `talk_camera_target`; identifier-only).
- `D_801163EC` -> `St0a_sprite_drop_states` (role `sprite_drop_states`; identifier-only).
- `St0a_shadow_handlers` -> `St0a_shadow_actor_mode_handlers` (role `shadow_actor_mode_handlers`; identifier-only).

## m7-opusform4 r1

- `Stg_track_player_pitch` (st0a, st0c, st10; FUNCTIONAL): name kept. The copy of `f80` the function compares and stores is the
  word at record 0x348; it has no field name.

## m7-namepass40 r1

- 64 data symbols named from their readers (rows in `docs/naming/st0a.md`, "m7-namepass40 r1"). Family copies take the stem
  already used in other overlays: the hopper tables (st05, st06), `aged_spark_texture_u` (st17), `ring_emission_rows`,
  `homing_orb_*` and `sprite_drop_*` (st19), `launched_*` and `spark_group_kinds`.
- Left `D_`: `D_8010029C`, `D_801002A0`, `D_801002B8`, `D_801002BC`, `D_80100304` (rodata mentions); `D_80115EE4` (stored in
  f10, no reader found, as in namepass36); `D_8011551C` (comment only); `D_8011A5D4`, `D_80131CDC` (comment mentions; the
  latter is st05's).

## m7-pitchtail1 r1
- `Stg_track_player_pitch` (st0a, st0c, st10; MATCHING since m7-pitchtail1): name kept. The word at record 0x348 is the shooter
  record's `StgShooter308.prev_f80` (named by m7-matchsweep4fix2); the body now reaches it, f328, f366 and f368 through `shooter`,
  the record's real member. Locals: `sh` -> `shooter`; `first`, `second`, `pl` kept.

## m7-pitchtail1fix1 r1
- `Stg_track_player_pitch` (st0a, st0c, st10): back to FUNCTIONAL (tier cell `func (FUNCTIONAL)` again); name kept. The review of
  m7-pitchtail1 asked for a reader of each shooter-tail field outside this function; `prev_f80` (+0x348) and `f368` (+0x368) have
  none (`docs/hard/hard-m7-pitchtail1.md`, "Fix round"). Locals back to the FUNCTIONAL body's (`sub`, `target`, `first`, `second`, `pl`).

## m7-frenb1 r1 (row P1)

Field rename batch 1, row P1 of the approved plans (`.team/m7-renameplan1fix1-r1-report.md`, `.team/m7-renameplan2-r1-report.md`: "Rename rows"; merged dispatch order of plan 2): 2 member(s) of `StgOwnerRec` renamed with the NAMEABLE map only (sites from a scoped `tools/rename.py field --dry-run` per type copy at 56f6c227be). Retype (plan 2 row P1, decided YES): TitleCtl, StgHdlRec, StgStepHdl and StgOwnerRec become typedefs of SceneRec, now in include/scenerec.h; SceneRec's f24/f28[15] become u32 slots[16] (Scene_slot_actors); TitleCtl obj/f28/f2C/obj2/f34..f50/f60 and StgHdlRec link30 are slots[N], TitleCtl cb is fA4, StgHdlRec countdown is f0C, StgStepHdl f04 is state, StgOwnerRec f7/f8/f9 are f07/f08/f09; st17's byte write to SceneRec's old word f04 (byte 3) is f07. Member renames forced by the merge, not counted as renames. No PS1 byte changes.

## m7-frenb1 r1 (row R3)

Field rename batch 1, row R3 of the approved plans (`.team/m7-renameplan1fix1-r1-report.md`, `.team/m7-renameplan2-r1-report.md`: "Rename rows"; merged dispatch order of plan 2): 28 member(s) of `StgBurstTail`, `StgSub2E8`, `StgTalkSub` renamed with the NAMEABLE map only (sites from a scoped `tools/rename.py field --dry-run` per type copy at 56f6c227be). Ordered as the plan's R3 decision says: StgSub2E8's existing +4E `flags` became `attack_flags` and StgTalkSub's existing +51 `throw_delay` became `throw_interval` before +4A took `flags` and +50 `throw_delay` (positions at BASE, so no collision). st19's StgSub2E8 is a different layout outside the row's file set: unchanged. No PS1 byte changes.

## m7-frenb2 r1 (row 0a)

Field rename batch 2, row 0a of the approved plans (`.team/m7-renameplan1fix1-r1-report.md`: "Rename rows"; merged dispatch order of plan 2): 31 member(s) of `StgWoodsBossBlk`, `StgRecF06`, `St0aRecView`, `StgTimerHead`, `StgRecF440`, `St0aTail35C`, `StgSparkTab` renamed with the NAMEABLE map only (sites from a scoped `rename_field` resolver dry run per type copy at f862e5fa6e; name rows in `docs/naming/st0a.md`). No PS1 byte changes.

## m7-frenb3 r1 (row R4)

Field rename batch 3, row R4 of the approved plans (`.team/m7-renameplan1fix1-r1-report.md`, `.team/m7-renameplan2-r1-report.md`: "Rename rows"; merged dispatch order of plan 2): 8 member(s) of `StgScriptCur` renamed with the NAMEABLE map only (sites from a scoped `rename_field` resolver dry run per type copy at 4ebcb55756; name rows in `docs/naming/st0a.md`). No PS1 byte changes.

## m7-frenb3 r1 (row R4F+)

Field rename batch 3, row R4F+ of the approved plans (`.team/m7-renameplan1fix1-r1-report.md`, `.team/m7-renameplan2-r1-report.md`: "Rename rows"; merged dispatch order of plan 2): 10 member(s) of `StgTimerRec` renamed with the NAMEABLE map only (sites from a scoped `rename_field` resolver dry run per type copy at 4ebcb55756; name rows in `docs/naming/st0a.md`). No PS1 byte changes.

## m7-frenb4 r1 (row hSTG)

Field rename batch 4, row hSTG of the approved plans (`.team/m7-renameplan1fix1-r1-report.md`, `.team/m7-renameplan2-r1-report.md`: "Rename rows"; merged dispatch order of plan 2): 6 member(s) of `PlWorkPosArr`, `StgRecVec3Arr`, `StgSpark` renamed with the NAMEABLE map only (sites from a scoped `rename_field` resolver dry run per type copy at 292b2109b9; name rows in `docs/naming/st0a.md`). No PS1 byte changes.

## m7-frenb4 r1 (row hFX)

Field rename batch 4, row hFX of the approved plans (`.team/m7-renameplan1fix1-r1-report.md`, `.team/m7-renameplan2-r1-report.md`: "Rename rows"; merged dispatch order of plan 2): 6 member(s) of `StgFx`, `StgFxNode` renamed with the NAMEABLE map only (sites from a scoped `rename_field` resolver dry run per type copy at 292b2109b9; name rows in `docs/naming/st0a.md`). No PS1 byte changes.

## m7-frenb4 r1 (row hTAIL)

Field rename batch 4, row hTAIL of the approved plans (`.team/m7-renameplan1fix1-r1-report.md`, `.team/m7-renameplan2-r1-report.md`: "Rename rows"; merged dispatch order of plan 2): 3 member(s) of `StgSubTail`, `StgTail348` renamed with the NAMEABLE map only (sites from a scoped `rename_field` resolver dry run per type copy at 292b2109b9; name rows in `docs/naming/st0a.md`). No PS1 byte changes.

## m7-frenb4 r1 (row T)

Field rename batch 4, row T of the approved plans (`.team/m7-renameplan1fix1-r1-report.md`, `.team/m7-renameplan2-r1-report.md`: "Rename rows"; merged dispatch order of plan 2): 5 member(s) of `StgFxView` renamed with the NAMEABLE map only (sites from a scoped `rename_field` resolver dry run per type copy at 292b2109b9; name rows in `docs/naming/st0a.md`). No PS1 byte changes.

## m7-frenb4 r1 (row R2)

Field rename batch 4, row R2 of the approved plans (`.team/m7-renameplan1fix1-r1-report.md`, `.team/m7-renameplan2-r1-report.md`: "Rename rows"; merged dispatch order of plan 2): 7 member(s) of `StgChoiceTail`, `StgSub348`, `StgSubBox` renamed with the NAMEABLE map only (sites from a scoped `rename_field` resolver dry run per type copy at 292b2109b9; name rows in `docs/naming/st0a.md`). No PS1 byte changes.

## m7-frenb4 r1 (row hSR)

Field rename batch 4, row hSR of the approved plans (`.team/m7-renameplan1fix1-r1-report.md`, `.team/m7-renameplan2-r1-report.md`: "Rename rows"; merged dispatch order of plan 2): 4 member(s) of `SceneRec` renamed with the NAMEABLE map only (sites from a scoped `rename_field` resolver dry run per type copy at 292b2109b9; name rows in `docs/naming/st0a.md`). No PS1 byte changes.

## m7-filenames2 r1 (2026-12-20): file renames

Every address-named source file of st0a gets a descriptive name (user 2026-12-20; docs/naming.md "File names"), with `tools/rename.py file`; renaming only ([P20c]).

| Old | New | Why |
|---|---|---|
| `src/ovl/st0a/text_80103168.c` | `src/ovl/st0a/near_actors.c` | the near-mode actor states with the woods scene steps and wander states | <!-- rename:keep -->
| `src/ovl/st0a/text_801077D4.c` | `src/ovl/st0a/roaming_npcs.c` | the roaming and talking NPCs, rise-away states and spark groups | <!-- rename:keep -->
| `src/ovl/st0a/text_80108794.c` | `src/ovl/st0a/woods_boss.c` | the woods boss (19 functions), its turning actors, leashed objects and sparks | <!-- rename:keep -->
| `src/ovl/st0a/text_8010F1F0.c` | `src/ovl/st0a/shots_and_particles.c` | enemy shots, homing orbs, sprite drops, particle emitters and the throwable object | <!-- rename:keep -->
| `src/ovl/st0a/text_80113D90.c` | `src/ovl/st0a/sprite_fx.c` | the sprite effect's states (init, fade, grow, brighten) | <!-- rename:keep -->
| `src/ovl/st0a/text_80114268.c` | `src/ovl/st0a/boss_exit.c` | the woods boss exit cue and the return to stage 7 | <!-- rename:keep -->

## m7-textnames1 r1 (file name, 2.0)

The first source file of st0a renamed (`docs/naming.md` "File names"; `tools/rename.py file`, path-only). A bare `text.c` in an older row of this
file or of `docs/naming/st0a.md` is this file:

| Old | New | Why |
|---|---|---|
| `src/ovl/st0a/text.c` | `src/ovl/st0a/woods_scenes_and_hopper.c` | the woods' entry scenes and fades, and the hopper |
