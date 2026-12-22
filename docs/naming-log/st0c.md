# Naming log: st0c

Part of `docs/naming-log.md` (split by tools/namingsplit.py, m7-namesplit1): the per-task `## ` sections that name st0c most (general: none), in the old order. A new section goes at the end of the part of the unit the task changed most.

## m7-stagebig2 r1: 804-byte burst attack handler family

| Source | Name / disposition | Kind | Evidence and scope |
| --- | --- | --- | --- |
| st0a `0x8010A02C`, st0c `0x80106FAC`, st10 `0x80106CD0`, st11 `0x801058E8` | keep `func_` | func, MATCHING | The attack step its caller runs in state 3 (the caller sets the tail's timer 3, cooldown 0 and clears flag bits 0xA first): when `fAD` lags `fAC` and the cooldown is 0, it passes `fAC` to `func_80032304` and fires a pool object (kind 3) from the part at `f180[1]` with sound 0xDD along heading `f56` + `turn`, sets the player work's `fC4` 0x2000 further on and adds an effect (kind 3) on the shot; otherwise losing bit 2 of `func_80030628` restores the saved mode and state with cooldown 0x1E. Which actor it is was not seen, so no name. Parameter `actor` (was `r`); locals `sub`, `pl`, `shot`, `fx` kept. |
| `StgBurstTail` (+0x2E8 tail, 0x54 bytes) | `turn` +0x44, `mode` +0x48, `resume_mode` / `resume_state` +0x4C / +0x4D, `flags` +0x4E, `timer` +0x52, `cooldown` +0x53 | type, fields | Taken over from the old st0c FUNCTIONAL; each copy defines it once. `turn` is added to the heading, `resume_*` are written back to `f09` / `state`, `cooldown` is reset to 0x1E and counted down here, `timer` is tested for 0 and decremented. `f32E`, `f332`, `f338` stay unnamed (not read here). |

## m7-names45 r1

Naming pass on st0c, then st1b, from BASE `028e46128` (branch swfix; no master merge). Every MATCHING and FUNCTIONAL
function in both overlays already had a comment, so none was added. st0c `func_8010A5E0` became `Stg_shot_init`, the
name its identical copies already carry (`tools/families.py`); the rename reaches st0c files only. Locals were renamed
in four functions. Each file's comment-stripped, preprocessed tokens match BASE except for the renamed identifiers, and
no renamed function changes its formlint or extentlint result.

| Overlay | Function | Renames |
| --- | --- | --- |
| `st0c` | `func_8010A5E0` | function → `Stg_shot_init` |
| `st0c` | `func_80102A60` | `s2` → `amount` |
| `st0c` | `func_801028DC` (FUNCTIONAL) | `s2` → `sub` |
| `st0c` | `func_801065E4` | `at` → `total` |
| `st1b` | `func_80106810` | `t0` → `pl_add`, `t1` → `obj_add` |

Families: st1b `func_80104E4C` is the same function as `Stg_player_in_front_box`, and st0c `func_8010ACA4` the same as
`Stg_shot_fx_spawn`; both stay `func_` with proposed rows in `docs/naming.md`, because their other `func_` copies lie in
overlays other lanes are renaming (st03, st04, st06, st08, st0a, st0b, st0d, st0f, st10, st11, st13, st19, st1a for the
first; shl_02, st0a, st10, st11, st17 for the second).

## m7-rul31a r1

| Function | Unit | Comment | Locals/parameters renamed | Names given |
| --- | --- | --- | --- | --- |
| `func_80106478` | `ovl/st0c/text_80105868.c` | rewritten, short (the stage test as one halfword) | `heightRaw` is `height` | none |
| `func_801094F8` | `ovl/st0a/text_80108794.c` | kept (points at st0c `func_80106478`) | `heightRaw` is `height` | none |
| `func_80104DB4` | `ovl/st11/text_801041A4.c` | kept (points at st0c `func_80106478`) | `heightRaw` is `height` | none |
| `func_8010619C` | `ovl/st10/text_8010558C.c` | rewritten, short (already MATCHING; its u16 `Game_stage` view went) | `heightRaw` is `height` | none |
| `func_801010D4` | `ovl/st16/text_80100F68.c` | one line: `f0E`/`f0F` read as one halfword | none (`obj`) | none |
| `func_8010AC9C` | `ovl/st0a/text_80108794.c` | rewritten, short (one wording for the four) | none (`r`, `height`) | none |
| `func_80107C1C` | `ovl/st0c/text_80105868.c` | rewritten, short | none | none |
| `func_80107940` | `ovl/st10/text_8010558C.c` | rewritten, short | none (`record`, `r`, `height`) | none |
| `func_80106558` | `ovl/st11/text_801041A4.c` | rewritten, short | none (`record`, `r`, `height`) | none |

None is renamed: each is an init of a stage object whose kind the code does not show. `StgRec` +0x36A is now the two byte
fields `f36A` (a flag byte; st04/st05 keep a `rand()` seed halfword over both) and `f36B` (a counter byte): struct commit of
this task, not a naming row.

## m7-names66fix r1

- st0c and st10 `Stg_leash_obj_init`: both comments already describe the ground-relative starting height and the saved home position.
- st0c `func_80108028` and st10 `func_80107D4C`: `r` → `actor`, `sh` → `shooter`, `pl` → `player` and `fx` → `shot_fx`.
  The firing steps turn toward the player, initialize the shot and effect as slots permit, and advance the burst.
  `Stg_shooter_fire_burst_shot` remains a family proposal for st0a, st0c, st10 and st11. This pass covers two of the four copies.
- support `func_801D9388` (FAKEMATCH): shortened the weapon-record setup comment. The promoted spellings and marker are intact.
  `Support_build_weapon_records` remains the proposed name.

## m7-stgname6fix r1
Fix round of m7-stgname6's review (2026-11-21). The st0c copies of seven family names go back to their address names, because lane1
(farmhits) holds an open claim on `src/ovl/st0c/subgate_scene_and_near_actors.c` (m7-stgsingle9 r1, 801010AC): `func_80101D04` (`Stg_hopper_init`),
`func_80102134` (`Stg_hopper_wait_hit`), `func_801021A0` (`Stg_hopper_hop_short`), `func_80102568` (`Stg_hopper_bounce_drop`),
`func_801028DC` (`Stg_hopper_chase_player`, FAKEMATCH; its functest is `st0c_func_801028DC` again), `func_801056C8`
(`Stg_actor_slot_run`) and `func_80105794` (`Stg_talk_npc_setup`). Proposal, for after lane1's claim closes: give these seven st0c
copies the family names above (owner of the file: lane1). The names-table rows of m7-stgname6 no longer list the st0c addresses.
The `Stg_throwable_run` purpose lines now name the `PS1_FN` table each copy calls.

## m7-stgfam5plus5 r1: st0c

- `st0c:func_80102114` -> `St0c_defer_record_3C0_free_2114`: sole direct callee `func_80031824` establishes the pool release; identifier-only rename and complete consumers.
- `st0c:func_801068D8` -> `St0c_defer_record_3C0_free_68D8`: sole direct callee `func_80031824` establishes the pool release; identifier-only rename and complete consumers.
- `st0c:func_80107E64` -> `St0c_defer_record_3C0_free_7E64`: sole direct callee `func_80031824` establishes the pool release; identifier-only rename and complete consumers.
- `st0c:func_80109648` -> `St0c_defer_record_10C_free_9648`: sole direct callee `func_800318D8` establishes the pool release; identifier-only rename and complete consumers.
- `st0c:func_8010A570` -> `St0c_defer_record_10C_free_A570`: sole direct callee `func_800318D8` establishes the pool release; identifier-only rename and complete consumers.
- `st0c:func_8010B008` -> `St0c_defer_record_48_free_B008`: sole direct callee `func_80031988` establishes the pool release; identifier-only rename and complete consumers.

## m7-namepass1 r1

| Address | Name | Evidence |
|---|---|---|
| `0x80105580` | `Stg_near_stand_anim` | Behaviour (m7-namepass1 r1). Near-actor stand and idle handlers store the result in fAC. Returns animation index 1 for low-byte kind 0x11 and 0 otherwise. All 13 in-scope copies have the same 16 linked bytes. |

## m7-namepass4 r1

| Address | Name | Evidence |
|---|---|---|
| `st0c 0x8010B500` | `Stg_idle_turn_z_offset_xplus_0` (was `func_8010B500`) | Behaviour: Slot 0 of the turn z offset xplus table D_8010D81C returns without updating the record. |
| `st0c 0x8010B54C` | `Stg_idle_turn_z_offset_xplus_2` (was `func_8010B54C`) | Behaviour: Slot 2 of the turn z offset xplus table D_8010D81C returns without updating the record. |
| `st0c 0x8010B5BC` | `Stg_idle_turn_z_offset_xminus_0` (was `func_8010B5BC`) | Behaviour: Slot 0 of the turn z offset xminus table D_8010D82C returns without updating the record. |
| `st0c 0x8010B608` | `Stg_idle_turn_z_offset_xminus_2` (was `func_8010B608`) | Behaviour: Slot 2 of the turn z offset xminus table D_8010D82C returns without updating the record. |
| `st0c 0x8010B67C` | `Stg_idle_turn_z_mode_0` (was `func_8010B67C`) | Behaviour: Stg_turn_z_unless_mode_0 calls this empty hook when the mode byte is zero. |
| `st0c 0x80100FA4` | `St0c_idle_area_entry_C7A8_1` (was `func_80100FA4`) | Behaviour: Area step table D_8010C7A8 selects this empty list handler in slot 1. |
| `st0c 0x80100FF8` | `St0c_idle_area_entry_C7B8_1` (was `func_80100FF8`) | Behaviour: Area step table D_8010C7B8 selects this empty list handler in slot 1. |

## m7-namepass12 r1
- `Stg_facing_actor_run` uses `St0c_facing_actor_handlers`. The f08 selector dispatches the actor. Named slots include [0] Stg_facing_actor_init, [1] Stg_facing_check.
- `Stg_npc_rise_away_run` uses `St0c_npc_rise_away_handlers`. The f08 selector dispatches the actor. Named slots include [0] Stg_npc_rise_away_init, [1] Stg_npc_rise_away_step.
- `Stg_leash_obj_run` uses `St0c_leash_obj_handlers`. The f08 selector dispatches the actor. Named slots include [0] Stg_leash_obj_init, [1] Stg_leash_obj_wander, [2] Stg_leash_obj_release, [3] Stg_leash_obj_return_home.
- `Stg_route_actor_run` uses `St0c_route_actor_handlers`. The f08 selector dispatches the actor. Named slots include [0] Stg_route_actor_init, [1] Stg_route_actor_step, [2] St0c_defer_record_10C_free_9648, [3] Stg_route_actor_request_stage_change.
- `Stg_near_actor_run` uses `St0c_near_actor_handlers`. The f08 selector dispatches the actor. Named slots include [0] Stg_near_actor_init, [1] Stg_near_actor_step, [2] Stg_near_actor_release.
- `Stg_near_actor_step` uses `St0c_near_actor_mode_handlers`. The f09 selector dispatches the actor. Named slots include [0] Stg_idle_run, [1] Stg_near_mode1_run, [2] Stg_near_mode2_run, [3] Stg_wander_run.
- `Stg_idle_run` uses `St0c_idle_state_handlers`. The state selector dispatches the actor. Named slots include [0] Stg_idle_wait_start, [1] Stg_idle_wait, [2] Stg_idle_action_end, [3] Stg_idle_anim_wait.
- `Stg_near_mode1_run` uses `St0c_near_mode1_state_handlers`. The state selector dispatches the actor. Named slots include [0] Stg_near_mode1_begin, [1] Stg_near_mode1_pick, [2] Stg_near_mode1_walk, [3] Stg_near_mode1_wait.
- `Stg_near_mode2_run` uses `St0c_near_mode2_state_handlers`. The state selector dispatches the actor. Named slots include [0] Stg_near_mode2_begin, [1] Stg_near_mode2_pick, [2] Stg_near_mode2_walk, [3] Stg_turn_step.
- `Stg_wander_run` uses `St0c_wander_state_handlers`. The state selector dispatches the actor. Named slots include [0] Stg_wander_init, [1] Stg_wander_pick, [2] Stg_wander_walk, [3] Stg_wander_wait.
- `Stg_near_mode4_run` uses `St0c_near_mode4_step_handlers`. The sub.cnt selector dispatches the actor. Named slots include [0] Stg_near_mode4_face_begin, [1] Stg_near_mode4_face_track, [2] Stg_near_mode4_face_anim_wait, [3] Stg_near_mode4_face_end.
- `Stg_near_mode5_run` uses `St0c_near_mode5_step_handlers`. The sub.cnt selector dispatches the actor. Named slots include [0] Stg_near_mode5_face_begin, [1] Stg_near_mode5_face_track, [2] Stg_near_mode5_face_end.
- `Stg_near_mode6_run` uses `St0c_near_mode6_step_handlers`. The sub.cnt selector dispatches the actor. Named slots include [0] Stg_near_mode6_begin, [1] Stg_near_mode4_face_track, [2] Stg_near_mode4_face_anim_wait, [3] Stg_near_mode4_face_end.
- `Stg_near_mode7_run` uses `St0c_near_mode7_step_handlers`. The sub.cnt selector dispatches the actor. Named slots include [0] Stg_near_mode7_camera_begin, [1] Stg_near_mode7_request_post, [2] Stg_near_mode7_face_track, [3] Stg_near_mode7_play_wait.
- `Stg_near_mode8_run` uses `St0c_near_mode8_step_handlers`. The sub.cnt selector dispatches the actor. Named slots include [0] Stg_near_mode8_face_begin, [1] Stg_near_mode8_face_track, [2] Stg_near_mode8_face_end.
- `Stg_actor_slot_run` uses `St0c_actor_slot_handlers`. The f03 selector dispatches the actor. Named slots include [0] Stg_roaming_npc_step, [1] Stg_talk_npc_step.
- `St0c_sprite_fx_handlers`: `St0c_dispatch_sprite_fx` at `src/ovl/st0c/route_and_facing_actors.c:675`. The f08 selector dispatches to [0] Stg_sprite_fx_init, [1] Stg_sprite_fx_fade_grow, [2] Stg_sprite_fx_brighten, [3] Stg_sprite_fx_fade_shrink.

## m7-namepass12fix1 r1

Unit-prefix 17 family data names for the shared PC symbol set. Function names and body forms are preserved.
- `0x8010D64C`: `St0c_actor_slot_handlers` mirrors `Stg_actor_slot_handlers` (family).
- `0x8010D728`: `St0c_facing_actor_handlers` mirrors `Stg_facing_actor_handlers` (family).
- `0x8010D444`: `St0c_idle_state_handlers` mirrors `Stg_idle_state_handlers` (family).
- `0x8010D6B8`: `St0c_leash_obj_handlers` mirrors `Stg_leash_obj_handlers` (family).
- `0x8010D414`: `St0c_near_actor_handlers` mirrors `Stg_near_actor_handlers` (family).
- `0x8010D420`: `St0c_near_actor_mode_handlers` mirrors `Stg_near_actor_mode_handlers` (family).
- `0x8010D494`: `St0c_near_mode1_state_handlers` mirrors `Stg_near_mode1_state_handlers` (family).
- `0x8010D530`: `St0c_near_mode2_state_handlers` mirrors `Stg_near_mode2_state_handlers` (family).
- `0x8010D5F8`: `St0c_near_mode4_step_handlers` mirrors `Stg_near_mode4_step_handlers` (family).
- `0x8010D608`: `St0c_near_mode5_step_handlers` mirrors `Stg_near_mode5_step_handlers` (family).
- `0x8010D614`: `St0c_near_mode6_step_handlers` mirrors `Stg_near_mode6_step_handlers` (family).
- `0x8010D62C`: `St0c_near_mode7_step_handlers` mirrors `Stg_near_mode7_step_handlers` (family).
- `0x8010D640`: `St0c_near_mode8_step_handlers` mirrors `Stg_near_mode8_step_handlers` (family).
- `0x8010D654`: `St0c_npc_rise_away_handlers` mirrors `Stg_npc_rise_away_handlers` (family).
- `0x8010D704`: `St0c_route_actor_handlers` mirrors `Stg_route_actor_handlers` (family).
- `0x8010D808`: `St0c_sprite_fx_handlers` mirrors `Stg_sprite_fx_handlers` (family).
- `0x8010D58C`: `St0c_wander_state_handlers` mirrors `Stg_wander_state_handlers` (family).

## m7-namepass15 r1

One name stem per stage-shared role across st00..st1e (data `St<NN>_<stem>`). Rows: [docs/naming/st0c.md](../naming/st0c.md#m7-namepass15-r1).

- `D_8010D6C8` -> `St0c_ground_height_jitter` (role `ground_height_jitter`; identifier-only).
- `D_8010D398` -> `St0c_near_walk_speeds` (role `near_walk_speeds`; identifier-only).
- `D_8010D454` -> `St0c_idle_wait_delays` (role `idle_wait_delays`; identifier-only).
- `D_801129B0` -> `St0c_talk_camera_target` (role `talk_camera_target`; identifier-only).
- `D_8010D6F0` (role `sprite_drop_states`) keeps its address name: the rename reaches `include/ovl/st0c_decls.h`, and the header change altered the baselined fakematch finding of the FAKEMATCH `Stg_actor_shadow_step` (the shared-header proof takes struct or union members only). Proposal `St0c_sprite_drop_states`, after a baseline refresh.
- `D_8010D730` -> `St0c_route_segment_origins` (role `route_segment_origins`; identifier-only).
- `D_8010D738` -> `St0c_route_points` (role `route_points`; identifier-only).
- `D_8010D740` -> `St0c_route_segment_targets` (role `route_segment_targets`; identifier-only).
- `D_8010D714` -> `St0c_route_actor_mode_handlers` (role `route_actor_mode_handlers`; identifier-only).
- `D_8010D7D0` -> `St0c_aimed_shot_handlers` (role `aimed_shot_handlers`; identifier-only).
- `St0c_shadow_handlers` -> `St0c_shadow_actor_mode_handlers` (role `shadow_actor_mode_handlers`; identifier-only).
- `D_8010D7E0` -> `St0c_colour_pulse_source_handlers` (role `colour_pulse_source_handlers`; identifier-only).

## m7-frenb1 r1 (row P1)

Field rename batch 1, row P1 of the approved plans (`.team/m7-renameplan1fix1-r1-report.md`, `.team/m7-renameplan2-r1-report.md`: "Rename rows"; merged dispatch order of plan 2): 1 member(s) of `StgHdlRec` renamed with the NAMEABLE map only (sites from a scoped `tools/rename.py field --dry-run` per type copy at 56f6c227be). Retype (plan 2 row P1, decided YES): TitleCtl, StgHdlRec, StgStepHdl and StgOwnerRec become typedefs of SceneRec, now in include/scenerec.h; SceneRec's f24/f28[15] become u32 slots[16] (Scene_slot_actors); TitleCtl obj/f28/f2C/obj2/f34..f50/f60 and StgHdlRec link30 are slots[N], TitleCtl cb is fA4, StgHdlRec countdown is f0C, StgStepHdl f04 is state, StgOwnerRec f7/f8/f9 are f07/f08/f09; st17's byte write to SceneRec's old word f04 (byte 3) is f07. Member renames forced by the merge, not counted as renames. No PS1 byte changes.

## m7-frenb1 r1 (row R3)

Field rename batch 1, row R3 of the approved plans (`.team/m7-renameplan1fix1-r1-report.md`, `.team/m7-renameplan2-r1-report.md`: "Rename rows"; merged dispatch order of plan 2): 29 member(s) of `StgBurstTail`, `StgSub2E8`, `StgTalkSub` renamed with the NAMEABLE map only (sites from a scoped `tools/rename.py field --dry-run` per type copy at 56f6c227be). Ordered as the plan's R3 decision says: StgSub2E8's existing +4E `flags` became `attack_flags` and StgTalkSub's existing +51 `throw_delay` became `throw_interval` before +4A took `flags` and +50 `throw_delay` (positions at BASE, so no collision). st19's StgSub2E8 is a different layout outside the row's file set: unchanged. No PS1 byte changes.

## m7-frenb2 r1 (row 0c)

Field rename batch 2, row 0c of the approved plans (`.team/m7-renameplan1fix1-r1-report.md`: "Rename rows"; merged dispatch order of plan 2): 18 member(s) of `StgSpawnInit`, `St0cDropRec`, `St0cRoute` renamed with the NAMEABLE map only (sites from a scoped `rename_field` resolver dry run per type copy at f862e5fa6e; name rows in `docs/naming/st0c.md`). No PS1 byte changes.

## m7-frenb4 r1 (row hSTG)

Field rename batch 4, row hSTG of the approved plans (`.team/m7-renameplan1fix1-r1-report.md`, `.team/m7-renameplan2-r1-report.md`: "Rename rows"; merged dispatch order of plan 2): 2 member(s) of `PlWorkPosArr`, `StgRecVec3Arr` renamed with the NAMEABLE map only (sites from a scoped `rename_field` resolver dry run per type copy at 292b2109b9; name rows in `docs/naming/st0c.md`). No PS1 byte changes.

## m7-frenb4 r1 (row hCC)

Field rename batch 4, row hCC of the approved plans (`.team/m7-renameplan1fix1-r1-report.md`, `.team/m7-renameplan2-r1-report.md`: "Rename rows"; merged dispatch order of plan 2): 2 member(s) of `StgSubCC` renamed with the NAMEABLE map only (sites from a scoped `rename_field` resolver dry run per type copy at 292b2109b9; name rows in `docs/naming/st0c.md`). No PS1 byte changes.

## m7-frenb4 r1 (row hFX)

Field rename batch 4, row hFX of the approved plans (`.team/m7-renameplan1fix1-r1-report.md`, `.team/m7-renameplan2-r1-report.md`: "Rename rows"; merged dispatch order of plan 2): 3 member(s) of `StgFx` renamed with the NAMEABLE map only (sites from a scoped `rename_field` resolver dry run per type copy at 292b2109b9; name rows in `docs/naming/st0c.md`). No PS1 byte changes.

## m7-frenb4 r1 (row hTAIL)

Field rename batch 4, row hTAIL of the approved plans (`.team/m7-renameplan1fix1-r1-report.md`, `.team/m7-renameplan2-r1-report.md`: "Rename rows"; merged dispatch order of plan 2): 4 member(s) of `StgDamageTail`, `StgSubTail`, `StgTail348` renamed with the NAMEABLE map only (sites from a scoped `rename_field` resolver dry run per type copy at 292b2109b9; name rows in `docs/naming/st0c.md`). No PS1 byte changes.

## m7-frenb4 r1 (row R5)

Field rename batch 4, row R5 of the approved plans (`.team/m7-renameplan1fix1-r1-report.md`, `.team/m7-renameplan2-r1-report.md`: "Rename rows"; merged dispatch order of plan 2): 8 member(s) of `StgFxRow`, `StgSubHit` renamed with the NAMEABLE map only (sites from a scoped `rename_field` resolver dry run per type copy at 292b2109b9; name rows in `docs/naming/st0c.md`). No PS1 byte changes.

## m7-frenb4 r1 (row R2)

Field rename batch 4, row R2 of the approved plans (`.team/m7-renameplan1fix1-r1-report.md`, `.team/m7-renameplan2-r1-report.md`: "Rename rows"; merged dispatch order of plan 2): 6 member(s) of `StgSub348`, `StgSubBox` renamed with the NAMEABLE map only (sites from a scoped `rename_field` resolver dry run per type copy at 292b2109b9; name rows in `docs/naming/st0c.md`). No PS1 byte changes.

## m7-frenb4 r1 (row hSR)

Field rename batch 4, row hSR of the approved plans (`.team/m7-renameplan1fix1-r1-report.md`, `.team/m7-renameplan2-r1-report.md`: "Rename rows"; merged dispatch order of plan 2): 3 member(s) of `SceneRec` renamed with the NAMEABLE map only (sites from a scoped `rename_field` resolver dry run per type copy at 292b2109b9; name rows in `docs/naming/st0c.md`). No PS1 byte changes.

## m7-filenames2 r1 (2026-12-20): file renames

Every address-named source file of st0c gets a descriptive name (user 2026-12-20; docs/naming.md "File names"), with `tools/rename.py file`; renaming only ([P20c]).

| Old | New | Why |
|---|---|---|
| `src/ovl/st0c/text_80105868.c` | `src/ovl/st0c/turning_and_leashed_actors.c` | the turning actors, leashed objects, sprite drops, route actors and shooters | <!-- rename:keep -->
| `src/ovl/st0c/text_80109B1C.c` | `src/ovl/st0c/route_and_facing_actors.c` | the turn-z, facing and route actors with sprite effects and the hold marker | <!-- rename:keep -->
| `src/ovl/st0c/text_8010BBD4.c` | `src/ovl/st0c/hold_marker.c` | the hold marker's two functions | <!-- rename:keep -->

## m7-textnames1 r1 (file name, 2.0)

The first source file of st0c renamed (`docs/naming.md` "File names"; `tools/rename.py file`, path-only). A bare `text.c` in an older row of this
file or of `docs/naming/st0c.md` is this file:

| Old | New | Why |
|---|---|---|
| `src/ovl/st0c/text.c` | `src/ovl/st0c/subgate_scene_and_near_actors.c` | the Sub-Gate's entry scene and start cues, the hopper and the near actors |
