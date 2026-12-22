# Naming log: st0e

Part of `docs/naming-log.md` (split by tools/namingsplit.py, m7-namesplit1): the per-task `## ` sections that name st0e most (general: none), in the old order. A new section goes at the end of the part of the unit the task changed most.

## m7-stageasm35 angle target step (2026-10-30)

| Address | Name | Kind | Evidence |
|---|---|---|---|
| `st0e 0x80106898` | kept; `actor` | func / parameter | Steps the angle words at +0x54/+0x56 until +0x56 equals the signed target at +0xD6. The helper and object identity remain uncertain. |

## m7-stagesingle4 r2: lane4 MATCHes (2026-11-01)

| Source | Name / disposition | Kind | Evidence and scope |
| --- | --- | --- | --- |
| st09 `0x80105870` | keep `func_` | func | the set-up of a stage 9 actor (MATCHING in r2); which actor is not known, so the proposal `Stg09_actor_init_a` stays a proposal. Comment moved onto the function; local `hit_points`. The type `StgWords35C` (`include/ovl/stgrec.h`, no symbol) is the word view of StgRec 0x35C/0x360 (over f35C..f362) the function clears (r2 review fix; was `Stg09TailWords` from +0x348). |
| st0e `0x80102104` | keep `func_` | func | the set-up of a stage 0e actor that ends by running its per-frame handler `func_801021D4` once (MATCHING by user ruling Q2); which actor is not known. Comment added; locals `actor` (was `arg0`) and `hit_points` (was `t`). |
| st1a `0x8012AD08` | keep `func_` | func | the particle emitter step (row in the stagefam section above; MATCHING by user ruling Q1); its comment and locals `emitter`, `fx` stand. |
| st1a `0x8011BA74` | keep `func_` | func | the halo effect set-up and vertical step of an actor (MATCHING by user ruling Q5); which actor is not known. Its comment and locals (`actor` the sub-record at +0x440, `effect`, `height`, `ground`) stand; the sine scale is commented at the call. |
| st0e `0x80104F10` | keep `func_` | func | the per-frame step of a stage 0e object, the twin of st05 `func_8010C37C` (MATCHING in r3: its chase record typed as `StgChase348`); which object is not known, so the stageasm27-r2 proposal `St0e_update_animation` stays a proposal. Comment added; locals `obj` (was `arg0`), `anim` (was `temp_a1`, the animation byte fAC) and `chase` (was `temp_s1`, then `tail`: the 0x10-byte chase record at +0x348 that func_8003648C advances). The type `StgChase348` (`include/ovl/stgrec.h`, no symbol) is that record and its result word `hit` at +0x358 (r3). |

## m7-stagerule2 r1: effect dispatcher family

| Source | Name / disposition | Kind | Evidence and scope |
| --- | --- | --- | --- |
| F193: st06 `0x80108520`, st0a `0x80101F80`, st0c `0x80101E90`, st10 `0x80101510`, st11 `0x801007CC` | propose `Stg_actor_effect_step`; keep `func_` | func, FUNCTIONAL; locals; fields | Per-frame transform snapshots, state-table dispatch, animation and collision, countdown/release timer and shadow effect. `actor`, `tail`, `control.random`, `countdown`, `shadow` and `effect_words` describe the assembly accesses. Callers extend beyond these five bodies, so the shared function name remains a proposal. |
| F436: st13 `0x80108090` | propose `Stg_row_spawn_walk`; keep `func_` | func, FUNCTIONAL | Walks typed spawn rows, carries the skip latch across kind 0x20 rows, allocates actor/effect records and copies row fields. `rec`, `table`, `row`, `obj` and `skip` retain their behavioral names. The existing family proposal remains shared with st0e/st14; callers outside this body keep the numeric symbol. |
| F129: st03 `0x8011137C` | propose `Stg_route_heading_step`; keep `func_` | func, FUNCTIONAL; locals | Reads the route heading and waypoint, turns the actor, adjusts forward speed and calls movement/transition handlers. `facing`, `heading` and `gap` identify angle roles. Family callers outside this body keep the numeric function symbol. |
| F339: st0e `0x8010E424`, st14 `0x80112868` | keep `func_`; no new name | func, MATCHING | Superseded: both are MATCHING on master since m7-stagebig1 as copies of st09 `func_801174E0` (proposed `Stg_scroll_vram_strips`; locals per the st0e row above). The stagerule2 FUNCTIONAL form was dropped in the merge. |
| F348: st0a `0x8010B548`, st10 `0x801081EC`, st11 `0x80106E04` | propose `Stg_pitch_target_step`; keep `func_` | func, FUNCTIONAL; locals | Tracks a watched word, recalculates pitch from actor/player position when it changes, otherwise steps toward the target. `actor`, `player`, `previous`, `target`, `current`, `from` and `to` identify roles. The existing short comment applies to each copy; cross-lane callers retain numeric symbols. |

### A/B test absol: next-cell selection (2026-11-02)

| Address | Name | Kind | Source |
|---|---|---|---|
| `st08 0x8010A54C`, `st06 0x8011CFE8`, `st05 0x801218A4` | `Stg_cell_select_next` (was `func_8010A54C`, `func_8011CFE8`, `func_801218A4`) | func | behaviour, MATCHING: the track-start and cell-boundary callers select the next cell, either by stepping the type-6 sequence or trying random transitions. Shared name for the identical family; readable locals and short comments. The first halfword of each 8-byte `D_80113B8C` / `D_8012B23C` / `D_80131CEC` row is a sequence length; other columns are unread, so the globals keep their names. Shared record fields retain offset names because their uses outside this track view differ. The st05 caller fixture keeps its recording double through `FUNCTEST_OVL_DOUBLES`. |

### m7-leftover2 r1 (lane4)

| Address | Name | Kind | Source |
|---|---|---|---|
| shl_03 `0x800D8A7C` | `Shl03_update_shot` | func | behaviour: advances shot motion/history, collision and trail; contact or age limit frees it. MATCHING; globals and shared record fields retain offset names because their full roles cross this lane. |
| shl_04 `0x800D8894` | `Shl04_update_follow` | func | behaviour: follows the near-object position, handles contact, rotates/re-registers while active and frees when its gates fail. MATCHING; shared fields retain offset names. |
| shl_06 `0x800D8A6C` | `Shl06_update_shot` | func | behaviour: advances shot motion/history, collision and six glow sizes; contact or age limit frees it. MATCHING; the size table and shared fields retain offset names because their other users lie beyond this function. |

## m7-rul111d r1

Ten functions went MATCHING under the 2026-11-11 rulings (frame R2, D7 R1, small Q5). Naming pass: each family got one short comment,
the same text in every copy (own callee names), naming its copies; st0b `func_801071D0`'s one-line comment became three. Locals: st00
`func_80107060`'s `arg` is `obj` (the table passes the record as `u8 *`), F303's `h` is `height` (func_80048E6C returns a height, as the
per-frame step `func_80106F9C` uses it). A new view type `StgArea308` (`include/ovl/stgrec.h`) names StgRec f308..f30E for F164.
**Not renamed**: each is an init, step or turn handler of a stage object whose kind the code does not show, so `func_` stays.

| Function | Unit | Comment | Locals/parameters renamed | Names given |
| --- | --- | --- | --- | --- |
| `func_801071D0` | st0b `text_80101270` | new (3 lines) | none (`rec`, `table_out`, `rowtab_args`, `table`, `i`) | none |
| F164 `func_80107060`, `func_801019DC`, `func_801087E0`, `func_8010D124` | st00 `interactive_objects`, st0e `text_8010148C`, st14 `text_80108290`, st1a `text_8010C530` | new (4 lines, one text) | st00 `arg` -> `obj` | none (view `StgArea308`) |
| F301 `func_80103710`, `func_8010A02C`, `func_8010965C` | st0e `text_8010148C`, st14 `text_80108290`, st1d `text_80105FB0` | new (4 lines, one text; st14 had none) | none (`rec`, `tail`) | none |
| F537 `func_80106898` | st0e `text_8010148C` | new (3 lines) | none (`actor`, `sub`, `turn`) | none |
| F303 `func_80106E9C` | st0e `text_8010148C` | new (4 lines) | `h` -> `height` | none |
| `func_801071D0` | st0b `scene_and_near_actors` | new (3 lines) | none (`rec`, `table_out`, `rowtab_args`, `table`, `i`) | none |
| F164 `func_80107060`, `func_801019DC`, `func_801087E0`, `func_8010D124` | st00 `text_80106B10`, st0e `ruins_actors`, st14 `interactive_and_patrol_actors`, st1a `ground_actors` | new (4 lines, one text) | st00 `arg` -> `obj` | none (view `StgArea308`) |
| F301 `func_80103710`, `func_8010A02C`, `func_8010965C` | st0e `ruins_actors`, st14 `interactive_and_patrol_actors`, st1d `patrol_actors` | new (4 lines, one text; st14 had none) | none (`rec`, `tail`) | none |
| F537 `func_80106898` | st0e `ruins_actors` | new (3 lines) | none (`actor`, `sub`, `turn`) | none |
| F303 `func_80106E9C` | st0e `ruins_actors` | new (4 lines) | `h` -> `height` | none |

## m7-rul111f r1

D7 R2 B4 and small Q5 F303: seven promotions. Function, global and member names stay: the object kinds and the unresolved callee meanings do not support further names. The st0e/st14 pairs share comments and local names, retaining their existing table argument types.

| function | unit | comment | locals | new names |
| --- | --- | --- | --- | --- |
| `func_8010B6D0` | `st0e/switches_and_objects.c` | 2 lines + D7 R2 address | `p` → `scale_word`, `k` → `variant` | none |
| `func_80103810` | `st14/stage_objects.c` | same as family | same as family | none |
| `Stg_obj_init_child` | `st0e/switches_and_objects.c` | 3 lines + D7 R2 address | `word_2c` → `scale_word` | none |
| `Stg_obj_init_child` | `st14/stage_objects.c` | same as family | same as family | none |
| `func_8010B9D0` | `st0e/switches_and_objects.c` | 3 lines + D7 R2 address + NEEDED figures | `anchor` → `marker_pos`, `flag` → `scene_flag`, `pl` → `player`, `timer` → `scale_word` | none |
| `func_80103B10` | `st14/text_801011D4.c` | same as family | `flag` → `scene_flag`, `pl` → `player`, `timer` → `scale_word`, `h` → `rec_raw` | none |
| `func_80112348` | `st03/hoverers_tile_cubes.c` | 2 lines + Q5 + NEEDED figures | `r` → `rec`, `h` → `ground_height` | none |
| `func_80103B10` | `st14/stage_objects.c` | same as family | `flag` → `scene_flag`, `pl` → `player`, `timer` → `scale_word`, `h` → `rec_raw` | none |
| `func_80112348` | `st03/text_80111524.c` | 2 lines + Q5 + NEEDED figures | `r` → `rec`, `h` → `ground_height` | none |

## m7-names54 r1

Naming pass on st0e and st1a. The st0e movement handler `func_80105414` gained a short comment.
The 272 B st0e `func_8010381C` takes the master family name `Stg_state_tint_step` from st13.
It runs the handler indexed by `state` and updates the packed tint and its countdown for kind 2.
The symbol address stays `0x8010381C`. Splat regenerates the pointer at `0x8011030C`.

### Applied locals and parameters

| Overlay | Function | Identifiers |
|---|---|---|
| st0e | `func_80105414` | `h` → `record_bytes` |
| st0e | `func_801031F0` | `temp_s1` → `colour_bytes` |
| st0e | `func_80104518` | `temp_v0` → `vertical_speed` |
| st0e | `func_801048F8` | `temp_v0` → `effect` |
| st0e | `func_80105344` | `temp_v0` → `remaining` |
| st0e | `func_801055F8` | `temp_v0` → `effect` |
| st0e | `func_801057C4` | `arg0` → `record_bytes` |
| st0e | `func_801059A8` | `sp10` → `matrix_scale` |
| st0e | `func_80106630` | `temp_v1` → `current_f54` |
| st0e | `func_80106A08` | `temp_v0` → `turn_step` |
| st0e | `func_80106E54` | `arg0` → `record_bytes` |
| st0e | `func_80106E78` | `arg0` → `record_bytes` |
| st0e | `func_80106E9C` | `arg1` → `unused` |
| st0e | `func_8010753C` | `arg1` → `unused` |
| st0e | `func_8010764C` | `arg1` → `unused` |
| st0e | `func_801078A8` | `sp10` → `matrix_scale` |
| st0e | `func_80107B94` | `arg0` → `record_bytes` |
| st0e | `func_80108448` | `sp18` → `probe_pos` |
| st0e | `func_80108540` | `temp_v0` → `next_angle` |
| st0e | `func_80108694` | `sp28` → `matrix_scale` |
| st0e | `func_80108980` | `temp_v0` → `remaining` |
| st0e | `func_80108CB4` | `arg0` → `rec` |
| st1a | `func_80110E20` | `temp_v0` → `turn_step` |

### Deferred names

- st0e `func_8010D944` shares the 148 B fade-step body with st0b `Stg_effect_fade_step`. Lane3 changes the st0b member’s file.
- st1a `func_8010BEA8` shares the 168 B front-box test with st05 `Stg_player_in_front_box`. Lane3 changes the st0b member’s file.
- st1a `func_80102438` / `func_80102470` and `func_801039DC` / `func_80103A14` share the selector shape with the named pair in `finale_scene.c`.
  Each pair writes different cursor globals and reads different tables. The existing pair names do not identify the other pairs.
- st1a `func_801130D0` remains a proposal for `Stg_text_advance_cursor`. It advances the scrolling-text cursor and updates the displayed byte.
  Formlint found that widening the existing `c` local matches, which would require a body edit.

The report lists the inherited form findings behind the remaining local-name proposals.

## m7-stgpair5fix r1

- Review fixes for m7-stgpair5 r1 (from the master merge d69331e5de). 12 families (30 functions) keep their names.
- `Stg_tile_script_event_run` (st03 func_801138D8, st13 func_8011417C, st1b func_8010B9DC) is back to its address
  names and is a proposal in `docs/naming.md`. All three copies keep the inherited D16 word store at PL_WORK +0xC, and
  that store waits for a form repair.
- st09 `Stg_two_child_actor_update` has its original cast halfword store at +0x15E again. A typed access is form work
  for a task of its own.
- Comment fixes: the chase pair's `tail->f36 == 0` attack cooldown gate, and the spawn walkers' selective spawning
  (kinds 0x20 / 0xE0 only when the pool hands out a record). The st0e floater's s16 evidence was measured on the st0e
  copy itself.
- Claims: every row the preflight lists as UNRELEASED belongs to a task that is done in Servbot, whose bare name is in a
  master commit subject, and that has no open fix round. The stale-claim rule (2026-11-22) releases them, so no other
  rename was reverted.

## m7-stgapply1fix r1

Review fixes of m7-stgapply1 r1. **Four renames went back to proposals** (the review's P2 and the same pattern found by a sweep of the
other 102: an earlier log entry kept the address name for a reason that still holds); the rows read `(proposed)` again with that source:
- st0e `0x80104F10` (`St0e_update_animation`, 400 B): m7-stageasm27 r2 kept `func_80104F10`, the object it steps is not known; the
  body also ends the object past its lifetime word and runs the +0x348 chase step, which the name leaves out. Twin: st05 `func_8010C37C`.
- st0e `0x80105228` (`St0e_start_child_move_substate_3`, 196 B): m7-stageasm39 kept it, object identity unknown.
- st00 `0x801010C4` (`St00_step_cd_scene_3_then_request_stage00_entry1`, 672 B) and st01 `0x8010049C`
  (`St01_step_cd_scene_1E_then_reopen_title`, 516 B): m7-stagesingle1-r3 kept the title controllers by address, the screen is not identified.
- Kept: st0a `0x8010E8A0` (`St0a_woods_boss_update_turn_from_player`). m7-stagesingle2 r1 kept `func_` because the object could not be
  told; m7-stgsingle23 r1 later found its only caller, `Stg_woods_boss_step` (four calls), which identifies it.
- m7-stgapply1 r1 now stands at **99 renames, 32,956 B** (st00 11 / 4,380 B, st01 0, st0e 6 / 1,372 B; the other stages unchanged).
- **Claim-based deferrals corrected.** st0e 0x801077E8 (`St0e_step_object_save_prev_state`, `ruins_actors.c`) and st09 0x80117300
  (`St09_wait_player_on_trigger_tile`, `sprite_fx.c`) were deferred as if lane6's m7-stgapply4 r1 and lane3's m7-stgapply3 r1 claimed
  those files. Their rows list addresses: m7-stgapply4 r1 claims st0e `ruins_actors.c` 80103CA8, 80106E54, 80106E78, 80106E9C, 80107450;
  m7-stgapply3 r1 claims st09 `sprite_fx.c` 801170EC, 80117180. A row that lists addresses claims those functions (orchestrator
  2026-11-23 00:55), so neither row was claimed; both go to m7-stgapply7 for its other eligibility checks.

## m7-stgapply7 r1
- **Applied (ruling 23):** 292 reviewed single-copy `(proposed)` rows in st00-st0f except st05, 28,936 B, the rows m7-stgapply1 r1 left,
  largest first; each row reads "Applied by m7-stgapply7 r1 (ruling 23; the <pass> proposal)". Per overlay: st00 108, st01 1, st02 4,
  st03 4, st04 6, st06 62, st08 19, st09 1, st0a 5, st0b 42, st0d 11, st0e 28, st0f 1.
- **Left proposals:** 153 rows of the 445 single-copy candidates, by rule: inherited lint (37 at BASE by tree devicelint/extentlint,
  40 from m7-stgapply1 r1, 53 exposed by a whole-pool trial rename here, 1 found by the final formlint: st07 0x80104B34
  `Stg_step_bobbing_effect`, whose caller func_80104AB4 carries a PLAIN MATCHES), branchclash with lane6 (st0a 0x801034B4, 0x801118B4,
  0x80100E80), orchestrator holds (5), earlier keep-`func_` entries (6), not honest (2), faulted (1), conflicting (1), still
  `INCLUDE_ASM` (st03 0x8010D3E4), remains FUNCTIONAL (st02 0x80103F08), a row that names its own precondition (st01 0x80100A70),
  a ruled extentlint site (st0e 0x801021D4). The full list is in the task report (`.team/m7-stgapply7-r1-report.md`).
- st0e 0x801077E8 and st09 0x80117300 (freed by m7-stgapply1fix r1) are applied.

## m7-stgapply10 r1

Ruling 23 (live claims only). Reviewed 2- and 3-copy stage family proposals applied as renames, every copy of a family in one
commit, each with `make check` byte-identical and `tools/branchclash.py` OK; every family passed the full-extent masked-hash guard
(its members and no other function). Eight families stand (19 functions, 3,576 B in all, 1,548 B one copy each):
- `Stg_title_controller_run` (st0e 0x80100B38, st14 0x8010E03C; 116 B; FAKEMATCH family, `tools/fakematch.py` proof clean);
- `Stg_run_area_scene_handler` (st05 0x80106C08, st1b 0x80100A6C; 196 B);
- `Stg_spawn_list_by_index` (st03 0x80103AB0, st04 0x80101E68, st05 0x80105C18; 240 B);
- `Stg_actor_enter_phase1_clip_0F` (st13 0x80101B84, st1a 0x80117758; 84 B; the callers' outer `(u16)` cast dropped, formlint PLAIN MATCHES);
- `Stg_eighth_scale_actor_frame_update` (st05 0x801228EC, st0e 0x801057F8; 432 B);
- `Stg_texture_update` (st02 0x801066E4, st17 0x80114D38, st1e 0x80103D3C; 92 B; the "node pair" reading settled from the code:
  `docs/naming.md`);
- `Stg_step_actor_motion_snapshot` (st06 0x8010C408, st07 0x80102B28; 240 B);
- `Stg_run_scene_script` (st06 0x80103904, st0b 0x80100A64, st17 0x80116D94; 148 B; the `(u8)` f04 cast dropped, formlint PLAIN MATCHES).

Not applied:
- `Stg_actor_hit_hop_launch` (st09 0x8010E248, st14 0x8010C39C, st1a 0x8010E470) was renamed and then reverted: the rename surfaced the
  st09/st1a copies' inherited FAKEMATCH body-history finding (promotion d5b87519ae), and the brief keeps such a family a proposal.
- `St14_start_scene_25` (st14 0x80100784) and st0e 0x801005A0: devicelint D16 in the st0e copy at BASE, and their masked hashes
  differ (not one family).
- `Stg_entry_setup_with_ten_spawns` and `Stg_release_spawned_actor_slot`: devicelint D15/D16 inherited at BASE.
- `Stg_actor_hop_wall_stop`: out by the brief (lane4's open `wraps.c` edit).
- Conflicting proposals (the st02/st17/st1e tile/scroll versus node-pair handler names; `Stg_fx6_spawn` versus `StgFx_spawn_attached`),
  kept or retained rows, and Boat Shop `D_800C356C` (not yet honest), as in m7-stgapply8 r1.

## m7-stgapply38 r1

2- and 3-copy stage families as renames (ruling 23, live claims only), every copy of a family in one commit; BASE a984fcdc1a.
Each rename also renames the overlay's `include/ovl/<unit>_decls.h` prototype, which `tools/rename.py` does not reach.
- `Stg_leaper_frame_update` (st09 80115E60, st0e 801060DC, st13 801038A0; 3 x 428 B): the m7-stgpair7 r1 proposal.
- `Stg_leaper_approach_step` (st09 80116800, st0e 80106A7C, st13 80104240; 3 x 296 B): the m7-stgpair7 r1 proposal.
- `Stg_leaper_check_wall_and_ground` (st09 801161E0, st0e 8010645C, st13 80103C20; 3 x 268 B): the m7-stgpair7 r1 proposal (corrected by m7-stgpair8 r1); FAKEMATCH bodies, identifiers only; functests renamed.
- `Stg_leaper_hit_spin_and_explode` (st09 80116AB8, st0e 80106D34, st13 801044F8; 3 x 256 B): the m7-stgpair7 r1 proposal.
- `Stg_leaper_walk_step` (st09 801163F0, st0e 8010666C, st13 80103E30; 3 x 204 B): the m7-stgpair7 r1 proposal.
- `Stg_leaper_init` (st09 80115DB4, st0e 80106030, st13 801037F4; 3 x 172 B): the m7-stgpair7 r1 proposal.
- `Stg_leaper_queue_hit_test` (st09 801162EC, st0e 80106568, st13 80103D2C; 3 x 136 B): the m7-stgpair7 r1 proposal.
- `Stg_leaper_leap_rebound_fall` (st09 80116A30, st0e 80106CAC, st13 80104470; 3 x 136 B): the m7-stgpair7 r1 proposal.
- `Stg_leaper_turn_to_player` (st09 8011678C, st0e 80106A08, st13 801041CC; 3 x 116 B): the m7-stgpair7 r1 proposal.
- `Stg_leaper_check_blocked` (st09 801164BC, st0e 80106738, st13 80103EFC; 3 x 80 B): the m7-stgpair7 r1 proposal.
- `Stg_flag_tally_spawn_rows` (st0e 8010C6B4, st13 80107DDC, st14 80103DA4; 3 x 692 B): the m7-stgpair9 r1 proposal.
- `Stg_hit_switch_step` (st0e 8010B5D8, st13 80107248, st14 80103718; 3 x 208 B): the m7-stgpair10 r1 proposal.
- `Stg_switch_gate_frame_update` (st0e 8010B810, st13 80107480, st14 80103950; 3 x 140 B): the m7-stgpair10 r1 proposal.
- `Stg_burst_object_wait_hold` (st0e 8010ADA4, st13 80106A14, st14 80102EE4; 3 x 136 B): the m7-stgpair10 r1 proposal.
- `Stg_hit_switch_frame_update` (st0e 8010B4CC, st13 8010713C, st14 8010360C; 3 x 136 B): the m7-stgpair10 r1 proposal.
- `Stg_hit_switch_init` (st0e 8010B554, st13 801071C4, st14 80103694; 3 x 132 B): the m7-stgpair10 r1 proposal.
- `Stg_player_contact_frame_update` (st0e 8010B1A8, st13 80106E18, st14 801032E8; 3 x 116 B): the m7-stgpair10 r1 proposal.
- `Stg_entry_object_step` (st0e 8010A228, st13 80105E98, st14 80102368; 3 x 92 B): the m7-stgpair10 r1 proposal.
- `Stg_entry_object_wait_camera_reset_player` (st0e 8010ABC4, st13 80106834, st14 80102D04; 3 x 88 B): the m7-stgpair10 r1 proposal.
- `Stg_entry_object_wait_text_start_carry` (st0e 8010AC1C, st13 8010688C, st14 80102D5C; 3 x 88 B): the m7-stgpair10 r1 proposal.
- `Stg_spin_object_init` (st0e 80109B24, st14 80101C64; 2 x 360 B): the m7-stgpair10 r1 and m7-stgpair9 r1 proposals.
- `Stg_title_controller_phase_5_sequences` (st0e 80100F50, st14 8010E454; 2 x 320 B): the m7-stgpair9 r1 proposal.
- `Stg_title_controller_phase_1_walk` (st0e 80100CA8, st14 8010E1AC; 2 x 224 B): the m7-stgpair10 r1 proposal.
- `Stg_spin_object_turn_step` (st0e 80109C8C, st14 80101DCC; 2 x 116 B): the m7-stgpair10 r1 proposal.
- `Stg_spin_object_release` (st0e 80109D00, st14 80101E40; 2 x 116 B): the m7-stgpair10 r1 proposal.
- `Stg_route_group_check_stops` (st05 8012A778, st06 8011ABA8, st08 8010FCD0; 3 x 196 B): the m7-stgpair10 r1 proposal.
- `Stg_group_release_members` (st05 80129D1C, st06 8011A14C, st08 8010F274; 3 x 176 B): the m7-stgpair7 r1 proposal.
- `Stg_route_group_unpack_slots` (st05 80129DD4, st06 8011A204, st08 8010F32C; 3 x 176 B): the m7-stgpair10 r1 proposal.
- `Stg_route_group_step` (st05 80129CE4, st06 8011A114, st08 8010F23C; 3 x 56 B): the m7-stgpair10 r1 proposal.
- `Stg_slot_emitter_single_step` (st0b 80115E9C, st0d 8010B9B8; 2 x 400 B): the m7-stgpair7 r1 proposal.
- `Stg_bob_frame_update_no_hit` (st0b 80112B00, st0d 80104F40; 2 x 280 B): the m7-stgpair9 r1 proposal.
- `Stg_bob_hover_or_hold` (st0b 80112C18, st0d 80105058; 2 x 144 B): the m7-stgpair10 r1 proposal.
- `Stg_slot_emitter_run_variant` (st0b 80115478, st0d 8010AF94; 2 x 124 B): the m7-stgpair7 r1 proposal.
- `Stg_cue_request_entry_and_spawn_fx` (st0b 80118978, st0c 801015E0; 2 x 252 B): the m7-stgpair9 r1 proposal.
- `Stg_cue_request_entry_two_links` (st0b 80118B38, st0c 801017A0; 2 x 252 B): the m7-stgpair9 r1 proposal.
- `Stg_cue_request_entry_place_player` (st0b 801188B4, st0c 8010151C; 2 x 196 B): the m7-stgpair10 r1 proposal.
- `Stg_cue_request_entry_clear_link` (st0b 80118A74, st0c 801016DC; 2 x 196 B): the m7-stgpair10 r1 proposal.
- `Stg_kind_actor_back_off_advance` (st00 801053B8, st09 80109260; 2 x 904 B): the m7-stgnamesw1 r1 proposal.
- `Stg_shootable_object_die` (st00 80114170, st09 80118DC0; 2 x 512 B): the m7-stgpair6 r1 proposal.
- `Stg_shootable_object_init` (st00 80113F2C, st09 80118B7C; 2 x 192 B): the m7-stgpair6 r1 proposal.
- `Stg_follow_slot0_init` (st06 8011F2EC, st0b 8011171C; 2 x 240 B): the m7-stgpair8 r1 proposal.
- `Stg_follow_slot0_step` (st06 8011F3DC, st0b 8011180C; 2 x 120 B): the m7-stgpair8 r1 proposal.
- `Stg_leaper_tilt_forward` (st09 801163B4, st0e 80106630, st13 80103DF4; 3 x 60 B): the m7-stgpair7 r1 proposal.
- `Stg_run_route_phase` (st03 801106B8, st04 80107EB0, st06 8011E228; 3 x 176 B): the m7-stgpair8 r1 proposal.
- `Stg_actor_hop_wall_stop` (st09 8010E33C, st14 8010C490, st1a 8010E564; 3 x 36 B): the m7-stgpair10 r1 proposal.
- `Stg_obj_links_timed_step_forward` (st09 801024C0, st1d 801045F0; 2 x 412 B): the m7-stgpair10 r1 proposal.
- `Stg_actor_turn_until_anim_end` (st13 801018E4, st1a 801174B8; 2 x 84 B): the m7-stgpair8 r1 proposal.
- `Stg_effect_init_lifetime` (st0b 80114F1C, st0e 8010D8AC; 2 x 56 B): the m7-stgpair8 r1 proposal.
- `Stg_health_bar_lock_if_alive` (st0b 80117DFC, st17 80116900; 2 x 48 B): the m7-stgpair10 r1 proposal.
- `Stg_floater_set_flag_02` (st05 80122E74, st0e 80105D80; 2 x 20 B): the m7-stgpair8 r1 proposal.
- New names (no earlier proposal): `Stg_actor_chaser_frame_update` (st13 80100CA0, st1a 80116874; 2 x 316 B),
  `Stg_actor_chaser_check_wall_and_ground` (st13 8010103C, st1a 80116C10; 2 x 248 B), `Stg_actor_wait_anim_end_start_clip_0D`
  (st13 80101A84, st1a 80117658; 2 x 88 B) and `Stg_entry_object_wait_player_use` (st0e 8010A2A4, st13 80105F14, st14 801023E4;
  3 x 820 B; the st13 row had kept the address name, the object kind unknown: phases 1 and 2 show a lift); functests renamed.
- New names (no earlier proposal): `Stg_fx_spawn_arc_burst` (st0b 80115270, st0e 8010DC00; 2 x 520 B; uncalled in both overlays;
  functests and the d16sweep6 spark-pair test renamed), and `Stg_request_entry_in_current_stage`
  (st0b 801186E8, st0c 80101350; 2 x 72 B; parameter `entry`). Proposed only: `Stg_spawn_queue_run_slot` (st04 8010207C, st09
  80100D14; 2 x 224 B): five st04 files declare `func_8010207C` twice (extentlint at BASE).

## m7-stgunblock8 r1 family 628

Deferred after complete checked rollback: required declaration conflicts with farmhits. All original identifiers retained; the following behaviour name remains a proposal.

m7-stgunblock8 r1 behaviour proposal: All three 628 B copies are slot 1 of the f08 tables D_8011068C / D_801177A8 / D_80115568. The enclosing Stg_switch_gate_frame_update applies f2C as vertical scale; after the scene flags and zero choice result, this step subtracts 0x40 until zero, then changes owner and child f08 to 2 and starts fade task 8. The name identifies these observed operations, without assigning an object identity. Calls align position by position in all copies. Marker Y subtracts 0x96 (up). Full ELF masked-extent guard includes every function above 16 B in every overlay and main; exactly 3 copies. Existing body forms, comments and member tokens retained.

- `st0e func_8010B9D0` -> proposed `Stg_scene_flag_wait_and_shrink`.
- `st13 func_80107640` -> proposed `Stg_scene_flag_wait_and_shrink`.
- `st14 func_80103B10` -> proposed `Stg_scene_flag_wait_and_shrink`.

## m7-stgfam5plus5 r1: st0e

- `st0e:func_80101D00` -> `St0e_defer_record_3C0_free_1D00`: sole direct callee `func_80031824` establishes the pool release; identifier-only rename and complete consumers.
- `st0e:func_80105B40` -> `St0e_defer_record_10C_free_5B40`: sole direct callee `func_800318D8` establishes the pool release; identifier-only rename and complete consumers.
- `st0e:func_80106E34` -> `St0e_defer_record_10C_free_6E34`: sole direct callee `func_800318D8` establishes the pool release; identifier-only rename and complete consumers.
- `st0e:func_8010764C` -> `St0e_defer_record_10C_free_764C`: sole direct callee `func_800318D8` establishes the pool release; identifier-only rename and complete consumers.
- `st0e:func_80107B94` -> `St0e_defer_record_3C0_free_7B94`: sole direct callee `func_80031824` establishes the pool release; identifier-only rename and complete consumers.
- `st0e:func_80108084` -> `St0e_defer_record_3C0_free_8084`: sole direct callee `func_80031824` establishes the pool release; identifier-only rename and complete consumers.
- `st0e:func_8010857C` -> `St0e_defer_classE0_free_857C`: sole direct callee `Pool_defer_classE0_free` establishes the pool release; identifier-only rename and complete consumers.
- `st0e:func_80108C94` -> `St0e_defer_record_10C_free_8C94`: sole direct callee `func_800318D8` establishes the pool release; identifier-only rename and complete consumers.
- `st0e:func_80109038` -> `St0e_defer_record_10C_free_9038`: sole direct callee `func_800318D8` establishes the pool release; identifier-only rename and complete consumers.
- `st0e:func_8010A284` -> `St0e_defer_classE0_free_A284`: sole direct callee `Pool_defer_classE0_free` establishes the pool release; identifier-only rename and complete consumers.
- `st0e:func_8010AD84` -> `St0e_defer_classE0_free_AD84`: sole direct callee `Pool_defer_classE0_free` establishes the pool release; identifier-only rename and complete consumers.
- `st0e:func_8010B6A8` -> `St0e_defer_classE0_free_B6A8`: sole direct callee `Pool_defer_classE0_free` establishes the pool release; identifier-only rename and complete consumers.
- `st0e:func_8010BE04` -> `St0e_defer_classE0_free_BE04`: sole direct callee `Pool_defer_classE0_free` establishes the pool release; identifier-only rename and complete consumers.
- `st0e:func_8010C694` -> `St0e_defer_classE0_free_C694`: sole direct callee `Pool_defer_classE0_free` establishes the pool release; identifier-only rename and complete consumers.
- `st0e:func_8010D9D8` -> `St0e_defer_record_48_free_D9D8`: sole direct callee `func_80031988` establishes the pool release; identifier-only rename and complete consumers.
- `st0e:func_8010E2B4` -> `St0e_defer_record_48_free_E2B4`: sole direct callee `func_80031988` establishes the pool release; identifier-only rename and complete consumers.

## m7-stgfam5plus5 r1: more-st0e

- `st0e:func_8010E880` -> `St0e_defer_record_24_free_E880`: New individual name, sole direct callee `func_800319F4`; no constant arguments. Verified behaviour in src/main/pool_bearing.c; identifier-only rename and complete consumers.

## m7-stgunblock9 r1 family 628

m7-stgunblock8 r1 behaviour proposal: All three 628 B copies are slot 1 of the f08 tables D_8011068C / D_801177A8 / D_80115568. The enclosing Stg_switch_gate_frame_update applies f2C as vertical scale; after the scene flags and zero choice result, this step subtracts 0x40 until zero, then changes owner and child f08 to 2 and starts fade task 8. The name identifies these observed operations, without assigning an object identity. Calls align position by position in all copies. Marker Y subtracts 0x96 (up). Full ELF masked-extent guard includes every function above 16 B in every overlay and main; exactly 3 copies. Existing body forms, comments and member tokens retained.

- `st0e func_8010B9D0` -> `Stg_scene_flag_wait_and_shrink`.
- `st13 func_80107640` -> `Stg_scene_flag_wait_and_shrink`.
- `st14 func_80103B10` -> `Stg_scene_flag_wait_and_shrink`.

## m7-stgunblock9 r1 family 120

Stg_title_controller_phase_2_cue_row_1 from m7-stgpair10 r1: 120 B per copy; phase-table slot 2 starts animation 0x10, cues row 1 at scene tick 0x4B. D7 demoted preserving the original C before this identifier-only rename. Full ELF extents were masked against all 10,017 function symbols above 16 B, including main; exactly these two copies. No body form or member token changed.

- `st0e func_80100D88` -> `Stg_title_controller_phase_2_cue_row_1`.
- `st14 func_8010E28C` -> `Stg_title_controller_phase_2_cue_row_1`.

## m7-stgunblock9 r1 family 104title

Stg_title_controller_phase_4_start_row_5 from m7-stgpair10 r1: 104 B per copy; phase-table slot 4 starts animation 0x12 and row 5 only in state 0. D7 demoted preserving the original C before this identifier-only rename. Full ELF extents were masked against all 10,017 function symbols above 16 B, including main; exactly these two copies. No body form or member token changed.

- `st0e func_80100EE8` -> `Stg_title_controller_phase_4_start_row_5`.
- `st14 func_8010E3EC` -> `Stg_title_controller_phase_4_start_row_5`.

## m7-namepass1 r1

| Address | Name | Evidence |
|---|---|---|
| `0x80104DBC` | `St0e_dispatch_spawned_child_actor_state` | D_80110398 holds the spawned child actor init, per-frame step and release handlers. |
| `0x80104F10` | `St0e_step_spawned_child_actor` | Linked D_80110398 slot 1 sits between the child's init and free handlers. This frame step handles retirement, chase, damage and animation. |
| `0x8010BF78` | `St0e_dispatch_flagged_model_effect_state` | D_801106C4 holds the flagged model effect init, per-frame step and deferred release handlers. |

## m7-namepass4 r1

| Address | Name | Evidence |
|---|---|---|
| `st0e 0x80100AB8` | `St0e_idle_linked_actor_cue_1` (was `func_80100AB8`) | Behaviour: The linked actor cue table D_80110128 uses this empty callback in row 1. |
| `st0e 0x80107C40` | `St0e_idle_object_kind_0` (was `func_80107C40`) | Behaviour: Slot 0 of the object kind table D_801104B0 returns without updating the record. |
| `st0e 0x80107C48` | `St0e_idle_object_kind_1` (was `func_80107C48`) | Behaviour: Slot 1 of the object kind table D_801104B0 returns without updating the record. |
| `st0e 0x80107C50` | `St0e_idle_object_kind_2` (was `func_80107C50`) | Behaviour: Slot 2 of the object kind table D_801104B0 returns without updating the record. |
| `st0e 0x801080A4` | `St0e_idle_spinning_object_0` (was `func_801080A4`) | Behaviour: Slot 0 of the spinning object table D_801104E0 returns without updating the record. |
| `st0e 0x80108574` | `St0e_idle_tile_tilt_2` (was `func_80108574`) | Behaviour: Slot 2 of the tile tilt table D_801104F8 returns without updating the record. |
| `st0e 0x8010859C` | `St0e_idle_object_kind_5` (was `func_8010859C`) | Behaviour: Slot 5 of the object kind table D_801104B0 returns without updating the record. |
| `st0e 0x801085A4` | `St0e_idle_object_kind_6` (was `func_801085A4`) | Behaviour: Slot 6 of the object kind table D_801104B0 returns without updating the record. |
| `st0e 0x801085AC` | `St0e_idle_object_kind_7` (was `func_801085AC`) | Behaviour: Slot 7 of the object kind table D_801104B0 returns without updating the record. |

## m7-namepass6 r1

Naming pass round 2 (queue task mml-m7-namepass6-r1, branch farmhits); rows in `docs/naming/st0e.md` under `### m7-namepass6 r1`.
- `st0e:func_8010B1A0` -> `Stg_step_subtype_3_idle`: subtype table slot 3; empty; family with st13 0x80106E10.
- `st0e:func_8010B4C4` -> `Stg_step_subtype_5_idle`: subtype table slot 5; empty; family with st13 0x80107134.
- `st0e:func_8010B49C` -> `Stg_player_contact_idle_after_tip_over`: contact sub-state 2 after the tip-over; empty; family with st13 0x8010710C.
- `st0e:func_8010B6C8` -> `Stg_hit_switch_idle_unpressed`: hit switch sub-state 0 before a hit; empty; family with st13 0x80107338.
- `st0e:func_8010ED60` -> `St0e_test_prompt_zone_always`: prompt zone condition for zones 0-4; returns 1.

## m7-namepass12 r1
- `Stg_actor_slot_run` uses `St0e_actor_slot_handlers`. The f03 selector dispatches the actor. Named slots include [0] Stg_interactive_object_state, [1] Stg_interactive_object_run.
- `Stg_interactive_object_run` uses `St0e_interactive_object_handlers`. The f08 selector dispatches the actor. Named slots include [0] Stg_interactive_object_talk, [1] Stg_interactive_object_countdown, [2] St0e_defer_record_3C0_free_1D00, [3] Stg_interactive_object_spawn_three.
- `Stg_eighth_scale_actor_frame_update` uses `St0e_eighth_scale_actor_frame_handlers`. The f08 selector dispatches the actor. Named slots include [0] Stg_eighth_scale_actor_init, [1] Stg_floater_mode_step, [2] St0e_defer_record_10C_free_5B40.
- `Stg_floater_mode_step` uses `St0e_floater_mode_handlers`. The f09 selector dispatches the actor. Named slots include [0] Stg_floater_rise_and_bob, [1] Stg_floater_clear_flag_02, [2] Stg_move_hit_step, [3] Stg_floater_hop_to_floor.
- `Stg_hoverer_step` uses `St0e_hoverer_mode_handlers`. The f09 selector dispatches the actor. Named slots include [0] Stg_hoverer_idle, [1] Stg_hoverer_chase_player, [2] Stg_hoverer_spin_then_release.
- `Stg_hoverer_run` uses `St0e_hoverer_handlers`. The f08 selector dispatches the actor. Named slots include [0] Stg_hoverer_init, [1] Stg_hoverer_step, [2] St0e_defer_record_10C_free_764C.
- `St0e_spinning_object_handlers`: `St0e_dispatch_spinning_object` at `src/ovl/st0e/switches_and_objects.c:359`. The f08 selector dispatches to [0] Stg_spin_object_init, [1] Stg_spin_object_turn_step, [2] Stg_spin_object_release.
- `St0e_entry_object_handlers`: `St0e_dispatch_entry_object` at `src/ovl/st0e/switches_and_objects.c:459`. The f08 selector dispatches to [0] Stg_init_entry_object, [1] Stg_entry_object_step, [2] St0e_defer_classE0_free_A284.
- `St0e_burst_object_handlers`: `St0e_dispatch_burst_object` at `src/ovl/st0e/switches_and_objects.c:920`. The f08 selector dispatches to [0] Stg_burst_object_init, [1] Stg_dispatch_held_burst_phase, [2] St0e_defer_classE0_free_AD84.
- `St0e_eighth_scale_actor_handlers`: `St0e_dispatch_eighth_scale_actor` at `src/ovl/st0e/switches_and_objects.c:1454`. The f08 selector dispatches to [0] St0e_init_eighth_scale_actor, [1] St0e_step_eighth_scale_actor, [2] St0e_defer_classE0_free_BE04.
- `St0e_eighth_scale_actor_mode_handlers`: `St0e_step_eighth_scale_actor` at `src/ovl/st0e/switches_and_objects.c:1503`. The f09 selector dispatches to [0] Stg_step_cardon_flagged_colour_pulse, [1] St0e_reset_when_flag_clear.
- `St0e_sparks_handlers`: `St0e_dispatch_sparks` at `src/ovl/st0e/switches_and_objects.c:2574`. The f08 selector dispatches to [0] Stg_fx_sparks_init, [1] Stg_fx_sparks_update, [2] St0e_defer_record_48_free_E2B4.
- `St0e_vram_strip_scroll_handlers`: `St0e_dispatch_vram_strip_scroll` at `src/ovl/st0e/switches_and_objects.c:2691`. The f08 selector dispatches to [0] Stg_vram_strip_scroll_init, [1] Stg_vram_strip_scroll.
- `St0e_zone_prompt_handlers`: `St0e_dispatch_zone_prompt` at `src/ovl/st0e/switches_and_objects.c:2754`. The f08 selector dispatches to [0] St0e_init_prompt_zone_trigger, [1] St0e_dispatch_zone_prompt_phase, [2] St0e_defer_record_24_free_E880.
- `St0e_leaper_handlers`: `St0e_dispatch_leaper` at `src/ovl/st0e/ruins_actors.c:2526`. The f08 selector dispatches to [0] Stg_leaper_init, [1] Stg_leaper_frame_update, [2] St0e_defer_record_10C_free_6E34.
- `St0e_tilting_object_handlers`: `St0e_step_and_build_rotation` at `src/ovl/st0e/ruins_actors.c:3657`. The f08 selector dispatches to [0] St0e_init_tilting_object, [1] St0e_dispatch_mode_saving_rotation, [2] St0e_defer_classE0_free_857C.
- `St0e_tilting_object_mode_handlers`: `St0e_dispatch_mode_saving_rotation` at `src/ovl/st0e/ruins_actors.c:3688`. The f09 selector dispatches to [0] St0e_wait_player_ahead_and_set_tile, [1] St0e_step_tilt_z_to_C00, [2] St0e_idle_tile_tilt_2.
- `St0e_cardon_burst_actor_handlers`: `St0e_dispatch_cardon_burst_actor` at `src/ovl/st0e/ruins_actors.c:3749`. The f08 selector dispatches to [0] St0e_init_cardon_burst_actor, [1] Stg_step_cardon_burst_actor, [2] St0e_defer_record_10C_free_8C94.
- `St0e_watch_handlers`: `St0e_dispatch_watch` at `src/ovl/st0e/ruins_actors.c:4036`. The f08 selector dispatches to [0] Stg_watch_init, [1] Stg_watch_update, [2] Stg_watch_spawn_list.

## m7-namepass12fix1 r1

Unit-prefix 13 family data names for the shared PC symbol set. Function names and body forms are preserved.
- `0x80110294`: `St0e_actor_slot_handlers` mirrors `Stg_actor_slot_handlers` (family).
- `0x80110648`: `St0e_burst_object_handlers` mirrors `Stg_burst_object_handlers` (family).
- `0x801103CC`: `St0e_eighth_scale_actor_frame_handlers` mirrors `Stg_eighth_scale_actor_frame_handlers` (family).
- `0x80110624`: `St0e_entry_object_handlers` mirrors `Stg_entry_object_handlers` (family).
- `0x801103D8`: `St0e_floater_mode_handlers` mirrors `Stg_floater_mode_handlers` (family).
- `0x80110498`: `St0e_hoverer_handlers` mirrors `Stg_hoverer_handlers` (family).
- `0x8011048C`: `St0e_hoverer_mode_handlers` mirrors `Stg_hoverer_mode_handlers` (family).
- `0x8011029C`: `St0e_interactive_object_handlers` mirrors `Stg_interactive_object_handlers` (family).
- `0x801103FC`: `St0e_leaper_handlers` mirrors `Stg_leaper_handlers` (family).
- `0x80110C10`: `St0e_sparks_handlers` mirrors `Stg_sparks_handlers` (family).
- `0x801105D4`: `St0e_spinning_object_handlers` mirrors `Stg_spinning_object_handlers` (family).
- `0x80110C58`: `St0e_vram_strip_scroll_handlers` mirrors `Stg_vram_strip_scroll_handlers` (family).
- `0x80110538`: `St0e_watch_handlers` mirrors `Stg_watch_handlers` (family).

## m7-namepass15 r1

One name stem per stage-shared role across st00..st1e (data `St<NN>_<stem>`). Rows: [docs/naming/st0e.md](../naming/st0e.md#m7-namepass15-r1).

- `D_8010FF04` -> `St0e_area_handler_rows` (role `area_handler_rows`; identifier-only).
- `D_80110CD8` -> `St0e_watch_spawn_pairs` (role `watch_spawn_pairs`; identifier-only).
- `D_80110348` -> `St0e_approach_states` (role `approach_states`; identifier-only).
- `D_801102F8` -> `St0e_variant_actor_states` (role `variant_actor_states`; identifier-only).
- `D_8011032C` -> `St0e_actor_patrol_handlers` (role `actor_patrol_handlers`; identifier-only).
- `D_8011035C` -> `St0e_close_range_states` (role `close_range_states`; identifier-only).
- `D_80110378` -> `St0e_actor_hop_handlers` (role `actor_hop_handlers`; identifier-only).
- `D_80110384` -> `St0e_actor_reaction_handlers` (role `actor_reaction_handlers`; identifier-only).

## m7-namepass30 r1

Cardon area slots 0 through 2 share one row. Each of its three entry handlers is `Scene_idle_handler`. [Reader and linked table entries](../naming/st0e.md#m7-namepass30-r1).

Area 3 has its own entry row. Areas 4 through 15 share three handlers that test flag 0x7B0. The cutscene controller advances through three phases and installs a camera command stream and scene cue rows for its skippable phase. Two nine-pointer tables supply the model row sequences. The spawned child, leaper, stacked billboards, hit reaction markers and interaction prompt each select their own state or mode handlers. The leaper also reads a 32-step height table and eight action durations.

The Cardon prompt selects one of three phases and scans six zones. Its box, condition, flag and message tables use the same zone index. The burst controller counts spawned children and picks one of eight delays. Four states control the rising sprite. The prompt fixture saves and restores all six condition pointers.

Cardon entries 0, 1 and 2 have 15, 8 and 25 initial spawns and 4, 6 and 3 triggers, respectively. Each spawn list ends with a 20-byte record whose first byte is −1. Each trigger list ends with a 24-byte record whose first halfword is −1.

The class-0x20 and class-0x40 actor loops select a handler row by kind and index that row by subtype. The six Cardon rows include the title controller at kind 0x05, subtype 6 of class 0x40. Cardon entries 0, 1 and 2 also select separate tile maps of 352, 456 and 408 linked bytes. `Map_view_draw_cells` reads one tile byte per cell.

The flag-tally controller selects an entry-specific spawn list for Cardon or Lake. The first four Lake entries each point to a separate list containing only the terminal record. The tile spawn pass uses a different set of five lists. Each serves every listed entry of one stage and selects spawn rows by tile-node key.

The nine model-row sequence numbers follow the slots of `St0e_first_model_row_sequences`. The second cursor shares eight of the sequences and has its own slot order. The watch lists for entries 0, 1 and 2 each contain one watch record and its terminator. Their target arrays contain one, six and thirteen 24-byte records, respectively.

The watch initializer looks up the stage, then the entry. Cardon has three entry pointers. Three actors supply distinct ground-probe vectors. The child’s rising mode draws from four X velocities, and each scattered-burst coordinate draws from eight signed offsets. The remaining rows identify the spin object’s matrix scale and the class-0x60 and model-effect dispatch tables.

## m7-xfamname2 r1

The linked dispatch slot and the initializer’s direct call both resolve to `func_801021D4`. The proposed name is `St0e_step_cardon_scene_actor`. Applying it also requires updating the spelling in the one-argument call allowance and its regression test. Toolcarry6 holds that test under ruling 23.

## m7-f191watch1 r1

`Stg_watch_update` (0x8010918C, F191) went from FUNCTIONAL to MATCHING with the form of its six siblings. Its locals carry the siblings' names (`watch`, `entry_addr`, `ent`, `key`, `code`, `slot`, `object`, `work_a`, `work_b`), and the comment names the `StgWatchArea` fields. The four saved pad masks take the family names `St0e_watch_prev_class20/40/60/E0_mask`; the proposal of m7-namepass37 r1 (`watch_previous_pool_<NN>_mask`) is replaced by the stem st09 and st14 already use. [Address rows](../naming/st0e.md#m7-f191watch1-r1-the-watchs-saved-pad-masks-2026-12-06)

## m7-st0eburstshape1 r1

Kept the radial burst and table names. In Stg_fx_spawn_radial_burst, row_index selects
the spark settings and row points to their common prefix. Documented the random advance
on allocation failure and the two row sizes.

## m7-frenb3 r1 (row 0e)

Field rename batch 3, row 0e of the approved plans (`.team/m7-renameplan1fix1-r1-report.md`, `.team/m7-renameplan2-r1-report.md`: "Rename rows"; merged dispatch order of plan 2): 6 member(s) of `St0eFlaggedModelEffect`, `St0eRec1D8`, `St0eSwingCC` renamed with the NAMEABLE map only (sites from a scoped `rename_field` resolver dry run per type copy at 4ebcb55756; name rows in `docs/naming/st0e.md`). No PS1 byte changes.

## m7-frenb3 r1 (row R4a)

Field rename batch 3, row R4a of the approved plans (`.team/m7-renameplan1fix1-r1-report.md`, `.team/m7-renameplan2-r1-report.md`: "Rename rows"; merged dispatch order of plan 2): 8 member(s) of `StgSelPair` renamed with the NAMEABLE map only (sites from a scoped `rename_field` resolver dry run per type copy at 4ebcb55756; name rows in `docs/naming/st0e.md`). No PS1 byte changes.

## m7-frenb4 r1 (row hSTG)

Field rename batch 4, row hSTG of the approved plans (`.team/m7-renameplan1fix1-r1-report.md`, `.team/m7-renameplan2-r1-report.md`: "Rename rows"; merged dispatch order of plan 2): 7 member(s) of `StgBox318`, `StgBytes64`, `StgHitC4` renamed with the NAMEABLE map only (sites from a scoped `rename_field` resolver dry run per type copy at 292b2109b9; name rows in `docs/naming/st0e.md`). No PS1 byte changes.

## m7-frenb4 r1 (row hCC)

Field rename batch 4, row hCC of the approved plans (`.team/m7-renameplan1fix1-r1-report.md`, `.team/m7-renameplan2-r1-report.md`: "Rename rows"; merged dispatch order of plan 2): 1 member(s) of `StgSubCC` renamed with the NAMEABLE map only (sites from a scoped `rename_field` resolver dry run per type copy at 292b2109b9; name rows in `docs/naming/st0e.md`). No PS1 byte changes.

## m7-frenb4 r1 (row hFX)

Field rename batch 4, row hFX of the approved plans (`.team/m7-renameplan1fix1-r1-report.md`, `.team/m7-renameplan2-r1-report.md`: "Rename rows"; merged dispatch order of plan 2): 3 member(s) of `StgFx` renamed with the NAMEABLE map only (sites from a scoped `rename_field` resolver dry run per type copy at 292b2109b9; name rows in `docs/naming/st0e.md`). No PS1 byte changes.

## m7-frenb4 r1 (row hTAIL)

Field rename batch 4, row hTAIL of the approved plans (`.team/m7-renameplan1fix1-r1-report.md`, `.team/m7-renameplan2-r1-report.md`: "Rename rows"; merged dispatch order of plan 2): 2 member(s) of `StgTail348B` renamed with the NAMEABLE map only (sites from a scoped `rename_field` resolver dry run per type copy at 292b2109b9; name rows in `docs/naming/st0e.md`). No PS1 byte changes.

## m7-frenb4 r1 (row R5)

Field rename batch 4, row R5 of the approved plans (`.team/m7-renameplan1fix1-r1-report.md`, `.team/m7-renameplan2-r1-report.md`: "Rename rows"; merged dispatch order of plan 2): 6 member(s) of `Stg5898Ent` renamed with the NAMEABLE map only (sites from a scoped `rename_field` resolver dry run per type copy at 292b2109b9; name rows in `docs/naming/st0e.md`). No PS1 byte changes.

## m7-frenb4 r1 (row hSR)

Field rename batch 4, row hSR of the approved plans (`.team/m7-renameplan1fix1-r1-report.md`, `.team/m7-renameplan2-r1-report.md`: "Rename rows"; merged dispatch order of plan 2): 1 member(s) of `SceneRec` renamed with the NAMEABLE map only (sites from a scoped `rename_field` resolver dry run per type copy at 292b2109b9; name rows in `docs/naming/st0e.md`). No PS1 byte changes.

## m7-filenames2 r1 (2026-12-20): file renames

Every address-named source file of st0e gets a descriptive name (user 2026-12-20; docs/naming.md "File names"), with `tools/rename.py file`; renaming only ([P20c]).

| Old | New | Why |
|---|---|---|
| `src/ovl/st0e/text_8010148C.c` | `src/ovl/st0e/ruins_actors.c` | Cardon Ruins' actors: interactive objects, reacting, patrolling, leaping and hovering actors | <!-- rename:keep -->
| `src/ovl/st0e/text_80109094.c` | `src/ovl/st0e/switches_and_objects.c` | the hit switches, player-contact and entry objects, spinning and squash objects and their effects | <!-- rename:keep -->

## m7-textnames1 r1 (file name, 2.0)

The first source file of st0e renamed (`docs/naming.md` "File names"; `tools/rename.py file`, path-only). A bare `text.c` in an older row of this
file or of `docs/naming/st0e.md` is this file:

| Old | New | Why |
|---|---|---|
| `src/ovl/st0e/text.c` | `src/ovl/st0e/stage_entry_and_cutscene.c` | the entry set-up, the Cardon Sub-Gate cutscene and its title controller |
