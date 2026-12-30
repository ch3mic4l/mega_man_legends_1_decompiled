# Names: st0a

Part of `docs/naming.md` (split by tools/namingsplit.py, m7-namesplit1): the name rows of st0a, each under the heading and table header it had there; the prose of a section is in `docs/naming/notes.md`. A new row goes under its task's heading (add the heading and the table header when the section is new). A link `naming-log.md#x` in a row names a section now in `docs/naming-log/<unit>.md`.

## Names

| Address | Name | Kind | Source |
|---|---|---|---|
| `st0a 0x8011025C` | `St0a_dispatch_homing_orb` (was `func_8011025C`) | func | Applied by m7-stgfam5plus6 r1; [source proposal and behaviour](../naming-log/st1a.md#m7-stgfam5plus6-r1-dispatch). Table `D_80116410` (80116410): `Stg_homing_orb_init`, `Stg_homing_orb_grow`, `Stg_homing_orb_fly`, `Stg_homing_orb_fade`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st0a 0x801127C0` | `St0a_dispatch_enemy_shot` (was `func_801127C0`) | func | Applied by m7-stgfam5plus6 r1; [source proposal and behaviour](../naming-log/st1a.md#m7-stgfam5plus6-r1-dispatch). Table `D_80116544` (80116544): `Stg_enemy_shot_init`, `Stg_enemy_shot_fly_aimed`, `Stg_enemy_shot_fly_kind1`, `Stg_enemy_shot_fly_kind2`, `Stg_enemy_shot_release`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st0a 0x80113D54` | `St0a_dispatch_sprite_fx` (was `func_80113D54`) | func | Applied by m7-stgfam5plus6 r1; [source proposal and behaviour](../naming-log/st1a.md#m7-stgfam5plus6-r1-dispatch). Table `D_80116580` (80116580): `Stg_sprite_fx_init`, `Stg_sprite_fx_fade_grow`, `Stg_sprite_fx_brighten`, `Stg_sprite_fx_fade_shrink`, `Stg_sprite_fx_fade_spread`. Applied identifier-only from the m7-stgfam5plus6 r1 individual proposal. |
| `st0a 0x8010FBD0` | `St0a_init_scripted_actor_timer_rows` | func | Behaviour (m7-stgsingle14 r1). State 0 of Stg_step_scene_actor_reply uses Stg_row_table_alloc to allocate a kind-3 row table over the timer positions. D_801163A4 supplies six offsets relative to the scripted actor. |
| `st0a 0x801034B4` | `St0a_step_woods_actor_timed_pause` | func | Applied by m7-stgapply12 r1 (ruling 23; the m7-stgsingle14 r1 proposal). m7-stgsingle14 r1. D_80115948[3] is the pause callback. Its one-field StgRecF110 cast still needs body-form review. |
| `st0a 0x80103028` | `St0a_step_woods_scene_actor_mode` | func | Behaviour (m7-stgsingle14 r1). D_80115938[2] via func_80102DA8 dispatches D_80115948 by f08. The shadow call is func_8002C8CC. |
| `st0a 0x8010198C` | `St0a_step_scene_player_mode_30_cue` | func | Behaviour (m7-stgsingle14 r1). Woods fade scene table D_801158BC row 4 dispatches this cue. D_800B55F8 is the byte at D_800B51B0 + 0x448, used as PL_WORK.f448 by the preceding cue. |
| `st0a 0x8010CBBC` | `Stg_woods_boss_choose_attack` | func | Applied by m7-stgapply12 r1 (ruling 23; the m7-stgsingle12 r1 proposal). m7-stgsingle12 r1. D_80116218[0] chooses the Woods boss action before advancing its state. The counter local and raw height view need separate form work. |
| `st0a:func_80101A78` | `Stg_step_woods_scene_height` | func | Behaviour (m7-stgsingle6 r1). `Stg_step_woods_fade_scene_cue` calls it in both directions and uses the resulting height to place the linked actors. |
| `st0a:func_8010EB40` | `Stg_spawn_woods_boss` | func | Behaviour (m7-stgsingle6 r1). `Stg_finish_woods_entry_scene` calls `Stg_spawn_woods_boss`, which allocates the kind-1 actor and takes its HUD row. The fixed position (-5376, -1, 6656) agrees with the Woods boss encounter in `docs/pc-playthrough.md`. |
| `st0a 0x801043F8` | `Stg_step_servbot_bomb_throw` | func | Behaviour. `D_8011597C[2]` at 0x80115984. The P22 woods boss sections in `docs/pc-playthrough.md` identify the Servbot, hull-top approach, throw (group mask 0x20 clears) and return. |
| `st0a 0x8010F1F0` | `Stg_step_timed_scene_actor` | func | Behaviour. `D_801162B0` row 0; switches animation, movement and cue rows using the scene owner's phase and tick counters. |
| `st0a 0x8010F774` | `Stg_step_scene_actor_reply` | func | Behaviour. `D_801162B0` row 1; plays early cues, advances on the owner’s f7 handshake and releases the linked record at the end. |
| `st0a 0x80100860` | `St0a_step_scene_place_player_cd_0A`  | func | Applied by m7-stgsingle33 r1 after section-level live-claim and baseline lint checks; supersedes the generic m7-stgsingle9 name. Behaviour (m7-stgsingle23 r1). Table entry at `D_80114F50`: a script on f05 that sets the scene pointers, waits for func_80042238(player), puts the player at a fixed saved position with rotation 0, loads the `D_80114F5C` rows and ends with `Cd_enqueue_4_id(0x2000000A)` and f04 += 1. |
| `st0a 0x801011B4` | `St0a_step_scene_place_player_cd_09`  | func | Applied by m7-stgsingle33 r1 after section-level live-claim and baseline lint checks; supersedes the generic m7-stgsingle9 name. Behaviour (m7-stgsingle23 r1). Table entry at `D_801154C0`: a script on f05 that sets the scene pointers, waits for func_80042238(player), puts the player at a fixed saved position and rotation, counts f0B to 0x2D, then func_80017C30(7) and `Cd_enqueue_4_id(0x20000009)`, f04 += 1. |
| `st0a 0x80104154` | `St0a_servbot_run` | func | Applied by m7-stgapply1 r1 (ruling 23; the [m7-stgsingle23 r1](../naming-log/st06.md#m7-stgsingle23-r1) proposal). Behaviour (m7-stgsingle23 r1). `D_80115970[1]` (called at the end of init func_80104030 too): per-frame wrapper that runs the damage step func_8010490C and the state row `D_8011597C`, whose rows 1 and 2 are `Stg_step_servbot_hit_reaction` and `Stg_step_servbot_bomb_throw`; frees the record when states 1 / 2 finish. |
| `st0a 0x80104030` | `St0a_servbot_init` | func | Applied by m7-stgapply1 r1 (ruling 23; the [m7-stgsingle23 r1](../naming-log/st06.md#m7-stgsingle23-r1) proposal). Behaviour (m7-stgsingle23 r1). `D_80115970[0]`, the init the `Stg_step_servbot_hit_reaction` row cites: sets scale, colour, f6E/fB0/fB2 from byte 0x28 of its kind row, the link func_80036294(f0C), f08 = 1, f09 = 2, then animation 0 and func_80104154. |
| `st0a 0x8010490C` | `St0a_servbot_damage_take` | func | Applied by m7-stgapply1 r1 (ruling 23; the [m7-stgsingle23 r1](../naming-log/st06.md#m7-stgsingle23-r1) proposal). Behaviour (m7-stgsingle23 r1). Called by func_80104154: adds the hit amount (f33C low 24 bits) to f332; at byte 0x29 of the kind row (or hit mask 0x20000000) plays 0xA2 and enters f09 = 1 (`Stg_step_servbot_hit_reaction`, the threshold that row names), else 0xA0; 0xA3 for a blocked hit. |
| `st0a 0x80103FE4` | `St0a_servbot_obj_call` | func | Applied by m7-stgapply7 r1 (ruling 23; the m7-stgsingle23 r1 proposal; [m7-stgsingle23 r1](../naming-log/st06.md#m7-stgsingle23-r1)). Behaviour (m7-stgsingle23 r1). The outer ObjCall entry: calls `D_80115970[f08]` (init func_80104030, run func_80104154, release) and then clears the hit word f33C. |
| `st0a 0x8010BE60` | `St0a_woods_boss_obj_call` | func | Applied by m7-stgapply7 r1 (ruling 23; the m7-stgsingle23 r1 proposal; [m7-stgsingle23 r1](../naming-log/st06.md#m7-stgsingle23-r1)). Behaviour (m7-stgsingle23 r1). Object-table entry at `D_8011469C`: calls `D_80116208[f08]` (init func_8010BECC, `Stg_woods_boss_step`, release func_8010CB1C) and then clears the hit words at 0x454, 0x490, 0x4A0 and 0x4D0..0x520. |
| `st0a 0x8010BECC` | `St0a_woods_boss_init` | func | Applied by m7-stgapply1 r1 (ruling 23; the [m7-stgsingle23 r1](../naming-log/st06.md#m7-stgsingle23-r1) proposal). Behaviour (m7-stgsingle23 r1). `D_80116208[0]`: sets the 15 part brightness entries, the +0x440 block and shades from `D_8009884C[f02]`, f08 = 1, f09 = 0, animation 0, then runs `Stg_woods_boss_step` (its row names func_8010BECC as its caller). |
| `st0a 0x8010CB1C` | `St0a_woods_boss_release` (was `func_8010CB1C`) | func | Applied by m7-stgapply61 r1 (ruling 23; the m7-stgsingle23 r1 proposal; its row in the m7-stgapply61 r1 section below). Not applied (m7-stgsingle23 r1, ruling 21 of 2026-11-22: its file carries other lanes' claim rows, so the name waits here; [m7-stgsingle23 r1](../naming-log/st06.md#m7-stgsingle23-r1)). Behaviour (m7-stgsingle23 r1). `D_80116208[2]`: sets byte +0xA of both child records to 2, returns both parts to the func_800318D8 pool and returns the record itself (func_8003187C). |
| `st0a 0x8010CBB4` | `St0a_woods_boss_mode3_empty` (proposed) | func | Not applied (m7-stgsingle23 r1, ruling 21 of 2026-11-22: its file carries other lanes' claim rows, so the name waits here; [m7-stgsingle23 r1](../naming-log/st06.md#m7-stgsingle23-r1)). Behaviour (m7-stgsingle23 r1). `D_80116208[3]`, the slot after the release: an empty body. |
| `st0a 0x8010EBE8` | `St0a_woods_boss_damage_take` | func | Applied by m7-stgapply58 r1 (ruling 23 replaces ruling 21: no live claim covers it). Not applied (m7-stgsingle23 r1, ruling 21 of 2026-11-22: its file carries other lanes' claim rows, so the name waits here; [m7-stgsingle23 r1](../naming-log/st06.md#m7-stgsingle23-r1)). Behaviour (m7-stgsingle23 r1). Called by `Stg_woods_boss_step`: takes the hit amount (word 0x454) off f6E, holds f6E at 1 unless func_80042208() allows f09 = 8 (`Stg_woods_boss_step_defeat`), accumulates the stun halfword 0x44A against byte 9 of the kind entry (sound 0xA2 at the limit, else 0xA0) and flashes the 15 brightness entries; 0xA3 for a blocked hit. |
| `st0a 0x8010E164` | `St0a_woods_boss_step_pick_side_anim` | func | Applied by m7-stgapply1 r1 (ruling 23; the [m7-stgsingle23 r1](../naming-log/st06.md#m7-stgsingle23-r1) proposal). Behaviour (m7-stgsingle23 r1). `D_80116218[7]`: picks animation 6 (flag 0x40) or 7 (flag 0x20) by whether the player is inside the func_80031DCC window around f56 + 0x400, plays sound 0xFC, and sets block flag 1 (done) when the animation ends (fA7 < 0). |
| `st0a 0x8010E584` | `St0a_woods_boss_set_anim_A` (was `func_8010E584`) | func | Applied by m7-stgapply58 r1 (ruling 23 replaces ruling 21: no live claim covers it). Earlier: not applied (m7-stgsingle23 r1, ruling 21 of 2026-11-22: its file carries other lanes' claim rows, so the name waits here; [m7-stgsingle23 r1](../naming-log/st06.md#m7-stgsingle23-r1)). Behaviour (m7-stgsingle23 r1). `D_80116218[9]`, the row before `Stg_woods_boss_step_wait_for_parts`: sets fAC = 0xA. |
| `st0a 0x8010EE60` | `St0a_woods_boss_spawn_child_at_point` | func | Applied by m7-stgapply12 r1 (ruling 23; the m7-stgsingle23 r1 proposal; [m7-stgsingle23 r1](../naming-log/st06.md#m7-stgsingle23-r1)). Behaviour (m7-stgsingle23 r1). Called from the woods boss steps (index 3 and 8): gets a record from func_80031518, stores it in the child table at 0x4C0, and places it at f180[index] with its fixed-point copy; returns 1, or 0 with none. |
| `st0a 0x8010ED90` | `St0a_woods_boss_place_child_by_matrix` | func | Applied by m7-stgapply1 r1 (ruling 23; the [m7-stgsingle23 r1](../naming-log/st06.md#m7-stgsingle23-r1) proposal). Behaviour (m7-stgsingle23 r1). Called by `Stg_woods_boss_step` (index 3 and 8): rotates the offset (0, 0x7D0, 0) by the matrix at 0x240 + idx * 0x20 (ApplyMatrix) and sets the child in table slot 0x4C0 to f180[idx] plus that offset, with its << 16 copy. |
| `st0a 0x8010E8A0` | `St0a_woods_boss_update_turn_from_player` | func | Applied by m7-stgapply1 r1 (ruling 23; the [m7-stgsingle23 r1](../naming-log/st06.md#m7-stgsingle23-r1) proposal). Behaviour (m7-stgsingle23 r1). Called four times by `Stg_woods_boss_step`: clears block flag 0x80 when the player holds this record (D_800B5226 / D_800B5270) or is inside the func_80031DCC window around `facing`; otherwise sets 0x80 and turns `turn` by half a circle (+0x800). Returns 1 always, so the name is an update, not a predicate (m7-stgsingle25 r1). |
| `st0a 0x80111788` | `St0a_prepare_pose_or_destroy` | func | Applied by m7-stgapply12 r1 (ruling 23; the m7-stgsingle25 r1 proposal; [m7-stgsingle25 r1](../naming-log/st00.md#m7-stgsingle25-r1)). Behaviour (m7-stgsingle25 r1). Called by func_8011105C while f08 != 0. When fC4 has mask 0x1A000000, func_80049C24 (collision probe) is nonzero or f7C != 0, it spawns the kind-5 effect (func_801118B4) and returns the record to the pool (func_800318D8). Otherwise it saves fix/pos into fix2/pos2 and builds the matrix at +0x8C as RotMatrixYXZ(rot) scaled by 0x200 on each axis. |
| `st0a 0x8010FA0C` | `St0a_reset_timer_from_table` | func | Applied by m7-stgapply7 r1 (ruling 23; the m7-stgsingle25 r1 proposal; [m7-stgsingle25 r1](../naming-log/st00.md#m7-stgsingle25-r1)). Behaviour (m7-stgsingle25 r1). Called three times (rows 0, 1, 2) by the scripted step in shots_and_particles.c. Clears the timer record's bytes fC, fE, fF, f11, sets fD and f10 to -1, and loads f4/f8 from row `index` of D_80116334/D_80116360 when the actor's f03 is 0, else of D_8011638C/D_80116398. |
| `st0a 0x80111680` | `St0a_step_homing_object_fall` | func | Applied by m7-stgapply1 r1 (ruling 23; the [m7-stgsingle25 r1](../naming-log/st00.md#m7-stgsingle25-r1) proposal). Behaviour (m7-stgsingle25 r1). D_801164EC[3], after Stg_step_woods_homing_object (which sets f4E = 0x180 when it stops homing): adds the velocities f44/f46/f48 to the 16.16 position, rounds it to pos and +0xAC..+0xB0, adds the accelerations f4C/f4E/f50 and caps the Y (down) velocity f46 at 0x3200. Counts f0B down; at 0 spawns the burst (func_801118B4) and frees the record (func_800318D8), else sets state 3 and queues contact (func_80051BAC). |
| `st0a 0x801118B4` | `St0a_spawn_kind_5_fx_at_actor` | func | Applied by m7-stgapply12 r1 (ruling 23; the m7-stgsingle25 r1 proposal; [m7-stgsingle25 r1](../naming-log/st00.md#m7-stgsingle25-r1)). Behaviour (m7-stgsingle25 r1). Allocates an effect record (func_80031618); when one is free sets kind 5, bytes +2 = 0x80 and +3 = 0x42 and copies the record's 8-byte position (+0x14) to the effect's +0x38. Called by func_80111680 (at f0B == 0, before release) and func_80111788. |
| `st0a 0x80100E80` | `St0a_cue_place_actor_heading_900` | func | Applied by m7-stgapply12 r1 (ruling 23; the m7-stgsingle25 r1 proposal; [m7-stgsingle25 r1](../naming-log/st00.md#m7-stgsingle25-r1)). Behaviour (m7-stgsingle25 r1). At counter f10 == 0 places the record at f28 at (-0x1400, -0x2E4, 0x1A00) with heading rot.y 0x900 and copies the position into its 16.16 fix words. |
| `st0a 0x80100DE8` | `St0a_cue_place_actor_xz_heading_500` | func | Applied by m7-stgapply7 r1 (ruling 23; the m7-stgsingle25 r1 proposal; [m7-stgsingle25 r1](../naming-log/st00.md#m7-stgsingle25-r1)). Behaviour (m7-stgsingle25 r1). At counter f10 == 0 places the record at f28 at x -0x13B8, z 0x19B8 (y kept) with heading rot.y 0x500 and copies x and z into its 16.16 fix words. |
| `st0a 0x80114580` | `St0a_update_scaled_model` | func | Applied by m7-stgapply1 r1 (ruling 23; the [m7-stgsingle25 r1](../naming-log/st00.md#m7-stgsingle25-r1) proposal). Behaviour (m7-stgsingle25 r1). On its first call (f08 0) sets f00 mask 0x06, looks the record up with func_8002F9EC, sets colour f40 to 0x808080 and steps f08; every call resets the matrix at +0x18 to identity, scales it by D_80100304 (ScaleMatrix) and, when f03 is 0, appends a shadow record through func_8002CA10 (0x140, 0x200, 0). No direct caller in C (table entry). |
| `st0a 0x80100314` (proposed) | `Stg_install_kind_handlers` | func | One copy of the 21-copy installer family (the m7-stgname12 r1 family row of `Stg_install_kind_handlers`, widened to 21 copies); reconciled in place by m7-stgapply25 r1 (the m7-stgnamesw1 r1 review, finding 1), was `St0a_load_scratchpad_tables`. Stores six st0a table addresses in the scratchpad words 0x58..0x6C, no `D_800B5320` clear. A family name: lane3 or lane6 applies it. |
| `st0a 0x80100A7C` | `St0a_step_skippable_scene_after_cd_0A` | func | Applied by m7-stgapply12 r1 (ruling 23; the m7-stgsingle27 r1 proposal; [m7-stgsingle27 r1](../naming-log/st00.md#m7-stgsingle27-r1)). Behaviour (m7-stgsingle27 r1). Entry 1 of D_80114F50, after St0a_step_scene_place_player_cd_0A (entry 0, which ends with Cd_enqueue_4_id(0x2000000A)). Case 0 steps the camera script (func_8001EC0C) until func_8001D878 reports the CD read, then resets the script counters (func_8001F1DC), points D_800BC7F0 at D_80115044 and fA4 at the script table D_80115470; case 1 runs the script handler word [1] until the 0xFF end or a scene skip (func_8001DE84 sets state mask 0x01 while mask 0x80 is clear), then clears f05 and steps f04; ends with func_8001F070. |
| `st0a 0x80101394` | `St0a_step_skippable_scene_after_cd_09` | func | Applied by m7-stgapply1 r1 (ruling 23; the [m7-stgsingle27 r1](../naming-log/st00.md#m7-stgsingle27-r1) proposal). Behaviour (m7-stgsingle27 r1). Entry 1 of D_801154C0, after St0a_step_scene_place_player_cd_09 (entry 0, which ends with Cd_enqueue_4_id(0x20000009)) and before St0a_step_woods_scene_player_restore. Case 0 waits for func_8001D878 (the CD read), calls func_8005D7C0 and func_8001F1DC, points D_800BC7F0 at D_801155B4 and fA4 at the fade scene table D_801158BC; case 1 runs the script handler word [1] until the 0xFF end or a scene skip (func_8001DE84 with state mask 0x80 clear), then steps f04; ends with func_8001F070. |
| `st0a 0x80102DA8` | `St0a_step_woods_scene_actor` | func | Applied by m7-stgapply1 r1 (ruling 23; the [m7-stgsingle27 r1](../naming-log/st00.md#m7-stgsingle27-r1) proposal). Behaviour (m7-stgsingle27 r1). Entry 2 of the ObjCall table D_80114668. Saves pos, fix and rot into their second copies, copies fAC to fAD, runs the mode handler D_80115938[f03] (whose entry 2 is St0a_step_woods_scene_actor_mode) with Scene_work D_800C4C48 and the tail at +0x348, then restarts the animation when fAC changed (func_800322A8) or steps it (func_80032488). |
| `st0a 0x801018B0` | `St0a_cue_set_player_mode_80_and_fade` | func | Applied by m7-stgapply1 r1 (ruling 23; the [m7-stgsingle27 r1](../naming-log/st00.md#m7-stgsingle27-r1) proposal). Behaviour (m7-stgsingle27 r1). Row 3 of the Woods fade scene table D_801158BC (header 0x005A0300), before St0a_step_scene_player_mode_30_cue. At f10 == 0 frees the 0x50-byte slots at f38 and f3C (func_80031A4C), sets the player mode byte f448 to 0x80, D_800B5318 = 0, D_800B5319 = 6 and player f00 mask 0x02; then clears D_8011B604 and runs Stg_draw_woods_scene_fade(2) until it reports done. |
| `st0a 0x80102F58` | `St0a_set_woods_actor_anim_9_move_on_scene_5` | func | Applied by m7-stgapply1 r1 (ruling 23; the [m7-stgsingle27 r1](../naming-log/st00.md#m7-stgsingle27-r1) proposal). Behaviour (m7-stgsingle27 r1). D_80115938[1], the mode table that St0a_step_woods_scene_actor dispatches by f03. Case 0 sets f00 mask 0x02, registers the record (func_8002F9C4), sets scale 0x200 and tint 0x4210 and animation fAC 9; case 1 moves the actor by (0x80, 0, 0) along its heading (func_8002FEA4) while byte 9 of Scene_work is 5. Every call draws its shadow (func_8002C8CC(rec, 0x28, 0x200, 0)). |
| `st0a 0x80103098` | `St0a_set_woods_actor_anim_10_wait_scene_4` | func | Applied by m7-stgapply1 r1 (ruling 23; the [m7-stgsingle27 r1](../naming-log/st00.md#m7-stgsingle27-r1) proposal). Behaviour (m7-stgsingle27 r1). D_80115948[0], the sub-mode table of St0a_step_woods_scene_actor_mode, before Stg_step_woods_actor_climb. On f09 0 does the common set-up (f00 mask 0x02, func_8002F9C4, scale 0x200, tint 0x4210), sets animation fAC 0x10 and clears counters[1]; on f09 1 waits for byte 6 of Scene_work to be 4, then clears f09 and steps f08 to the next sub-mode. |
| `st0a 0x80102E8C` | `St0a_set_woods_actor_anim_19_wait_scene_5` | func | Applied by m7-stgapply1 r1 (ruling 23; the [m7-stgsingle27 r1](../naming-log/st00.md#m7-stgsingle27-r1) proposal). Behaviour (m7-stgsingle27 r1). D_80115938[0], the mode table that St0a_step_woods_scene_actor dispatches by f03. State 0 sets f00 mask 0x02, registers the record (func_8002F9C4), scale 0x200, tint 0x4210 and animation fAC 0x19; state 1 waits for byte 9 of Scene_work to be 5 and steps f08. Every call draws its shadow (func_8002C8CC(rec, 0x28, 0x200, 0)). |
| `st0a 0x801019B0` | `St0a_cue_message_28_then_player_mode_81` | func | Applied by m7-stgapply12 r1 (ruling 23; the m7-stgsingle27 r1 proposal; [m7-stgsingle27 r1](../naming-log/st00.md#m7-stgsingle27-r1)). Behaviour (m7-stgsingle27 r1). Row 5 (last) of the Woods fade scene table D_801158BC (header 0x00A00500). At f10 == 0 frees the 0x3C0-pool record at f30 (func_80031824); at f10 0x1E requests stage message 0x28 of slot 0 (func_80053A08); at f10 0x32 sets the player mode byte f448 to 0x81 and clears player bytes +0x168 and +0x169; then waits for the signed player byte +0xA7 to be -1 and clears f448. |
| `st0a 0x801017F0` | `St0a_cue_free_scene_actors_spawn_three` | func | Applied by m7-stgapply12 r1 (ruling 23; the m7-stgsingle27 r1 proposal; [m7-stgsingle27 r1](../naming-log/st00.md#m7-stgsingle27-r1)). Behaviour (m7-stgsingle27 r1). Row 2 of the Woods fade scene table D_801158BC (header 0x00780200), after Stg_step_woods_fade_scene_cue. At f10 == 0 releases the linked slot at f24 (func_8003187C), returns the records at f28 and f2C to the 0x3C0 pool (func_80031824), frees the 0x50-byte slot at f34 (func_80031A4C), spawns three actors from D_80115508, +0x28 and +0x3C (func_8001EAE8) and clears f06; every frame it lowers the halfword +0x3A of the objects at f38 and f3C by 5. |
| `st0a 0x8011105C` | `St0a_woods_homing_object_obj_call` | func | Applied by m7-stgapply1 r1 (ruling 23; the [m7-stgsingle27 r1](../naming-log/st00.md#m7-stgsingle27-r1) proposal). Behaviour (m7-stgsingle27 r1). Entry 3 of the ObjCall table D_80114818. While f08 != 0 calls St0a_prepare_pose_or_destroy, runs the state handler D_801164EC[f08] (Stg_init_woods_homing_object, Stg_step_woods_homing_object_launch, _turn, Stg_step_woods_homing_object, St0a_step_homing_object_fall), registers the near-object record (func_80111864), loads f88 from the word at 0xCC + 4 * state and queues a shadow 0x320 below the position (func_8002CA10). |
| `st0a 0x80111864` | `St0a_register_woods_homing_object_near` | func | Applied by m7-stgapply12 r1 (ruling 23; the m7-stgsingle27 r1 proposal; [m7-stgsingle27 r1](../naming-log/st00.md#m7-stgsingle27-r1)). Behaviour (m7-stgsingle27 r1). Called by St0a_woods_homing_object_obj_call (func_8011105C) every frame and by Stg_init_woods_homing_object. Appends a near-object record (func_800341BC) for the record's position (+0x14) with radius 0x20, f01, the +0xC4 hit word and kind 0x04000005. |
| `st0a 0x80100E34` | `St0a_cue_place_actor_xz_1A00_heading_500` | func | Applied by m7-stgapply7 r1 (ruling 23; the m7-stgsingle27 r1 proposal; [m7-stgsingle27 r1](../naming-log/st00.md#m7-stgsingle27-r1)). Behaviour (m7-stgsingle27 r1). Cue of the scene script table D_80115470 (row word 0x00D20500), between St0a_cue_place_actor_xz_heading_500 and St0a_cue_place_actor_heading_900. At f10 == 0 places the record at f28 at x -0x1400, z 0x1A00 (y kept) with heading rot.y 0x500 and copies x and z into its 16.16 fix words. |
| `st0a 0x8010C0A0` | `Stg_woods_boss_step` | func | Behaviour. Called by `func_8010BECC` at the end of initialization. Steps damage, animation, state and contact registration. The carrier-return damage path identifies this actor in [Woods hit classes](../playthrough/woods-hit-classes.md). |
| `st0a 0x8010D6C0` | `Stg_woods_boss_step_spread_attack` | func | Behaviour. Row 4 of `D_80116218`. Allocates four attack records at the transformed emitter position with randomized yaw offsets, then waits through recovery. |
| `st0a 0x8010D2F4` | `Stg_woods_boss_step_single_attack` | func | Applied by m7-stgapply58 r1 (ruling 23; the m7-stgsingle1 r1 proposal; formlint is clean for it at BASE). Proposed. Row 3 of `D_80116218`. Allocates one attack record, then waits on its signal and a timer before closing the attack. Formlint finds that widening frames_left and removing a cast also match. Preserve the existing body and defer naming. |
| `st0a 0x8010E254` | `Stg_woods_boss_step_defeat` | func | Behaviour. Row 8 of `D_80116218`. Emits the effects and sets story flag 0x604 on the defeat sequence, identified in [Forest and Cardon](../playthrough/1-forest-cardon.md). |
| `st0a 0x8010E590` | `Stg_woods_boss_step_wait_for_parts` | func | Behaviour. Row 11 of `D_80116218`. Steps the animation, waits for the records in both active slots to signal readiness, then clears the slots. |
| `st0a 0x80111C3C`, `st0a 0x80111FBC` | kept | func | Short behavior comments. [m7-names65 r1](../naming-log/main-80010000.md#m7-names65-r1) |
| `st0a 0x80101F80` | `Stg_actor_shadow_step` | func | m7-names64 r1 |
| `st0a 0x80115900` | `St0a_shadow_handlers` | data | m7-names64 r1 |
| `st0a 0x80109364` | `func_80109364` (retained) | func | m7-rul111g r1: table-driven spark packet; primitive/effect identity unknown. Locals `spark`, `color`, `table_value`, `last_value`; [log](../naming-log/st0a.md#m7-rul111g-r1-st0a). |
| `st0a 0x801056F0` | `func_801056F0` (retained) | func | m7-retry7c r1: random action chooser; actor identity unknown; readable action/countdown locals and three-field tail; FUNCTIONAL (D7 countdowns pointer refused, m7-mfdemote1b) |
| `st0a 0x801131C4` | `Stg_shot_init` (was `func_801131C4`) | func | behaviour: shot initialization, random aim spread, matrix and velocity, effect and nearby registration; MATCHING family of st05 Stg_shot_init (m7-retry7b r1) |

| Address | Name | Kind | Source |
|---|---|---|---|
| `st0a 0x80110A0C`, `st0b 0x801101EC`, `st17 0x8011142C`, `st19 0x8010A86C` | `Stg_row_prims_emit` | func | behaviour: allocates six packets with func_8002D464 and fills each from fixed words plus two words of the record's table at +0xD4 (stride 8) and a step of 0x18 in the word at +0x18 |

### The headers-pass-10 conversions (m7-headers10 r1, 2026-10-15): names kept

| Address | Kept name | Kind | Source |
|---|---|---|---|
| `st0a 0x8010FF18` | same | func | kept: the step of a timed flying piece (flashing colour table, motion, hit word at 0xBC); the object is unknown |
| `st0a` `StgFxView` (type) | new | type | named for its offset: the 16 bytes from 0x8C of that record (colour word, saved position halfwords, two table bytes, hit radius, phase) |

### The headers-pass-13 st0a conversion (m7-headers13 r1, 2026-10-16): name kept

| Address | Kept name | Kind | Source |
|---|---|---|---|
| `st0a 0x80111C3C` | same | func | kept: the per-frame step of a thrown piece of the stage-0a effect family (launch on hit bit `0x20000000`, spawn effect and remove on a hit or `f7C`, 0x96-frame life); the object is unnamed. Parameter `obj`; the comment above the function describes it |

### m7-farmhits14 r1 (2026-10-25): st0a, names kept

| Unit addr | Name | Kind | Source |
|---|---|---|---|
| st0a `0x80111118` | same | func | kept (MATCHING): init of a stage record: sets flags 6, clears the words at 0xC4/0xC8, fills the four words at 0xCC with the 0x88 word through `func_8002F9C4` (index in `f03`), seeds the 0xAC block from `pos`, builds a rotation and a 0x200-scaled matrix, a velocity from the facing `f56`, two random timers, then `func_80111864` and sound 0xF9. Parameter `rec`, locals `blk`, `i`, `vec`. No name: what the record is is not read |

### The m7-ovlbig1 r1 conversions (lane 3, 2026-10-25): names kept

| Address | Kept name | Kind | Source |
|---|---|---|---|
| `st0a 0x8010D6C0`, `st1d 0x80107788` | same | func | kept: the first is the seven-state step beside `func_8010D2F4` (owner not seen on screen); the second is the per-frame wrapper of a slot with the group at 0x328, a twin of st09 `func_80106FCC` (also unnamed) |

### m7-stageasm16-r1 (2026-10-29)

| Address | New name | Kind | Source |
|---|---|---|---|
| `st0a 0x80104740` | (name kept) | func | comment + names: `arg0` -> `rec`; MATCHING (f110 stored before the f328 mask in state 0, no local needed). No rename: what the two partner objects at +0x364/+0x368 are is not read. |
| `st0a 0x80108478` | (name kept) | func | comment + names: `row_ptr` -> `row`; params `actor`/`kind`/`entry_val` and locals `rec`/`table`/`entry` were already readable. No rename: the record's owner (what the table of 3/6 rows of 8 entries drives) is not read yet. |

### m7-stageasm34: actor initialiser family

| Address / overlay | Kept name | Kind | Source |
|---|---|---|---|
| `st0a 0x8010AC9C`, `st0c 0x80107C1C`, `st10 0x80107940`, `st11 0x80106558` | same | func | Actor setup and descriptor-based height; actor identity unknown. FUNCTIONAL. |

### m7-stageasm27-r2 naming pass

| `st0a 0x801056F0` | `Stg_near_mode2_pick` (was `func_`) | func | m7-stgname4 r1: behaviour: state 1 of the near-actor mode-2 table (Stg_near_mode2_run): draws a step from D_80116028 (rand): 0 walk (state 2 or 3 by f35E; run speed and animation 2 with f0D mask 0x08, else walk), 1 pause (state 4, idle animation), 2 turn around (f364 = f56 + 0x800, state 5); sets the countdown f350 from a random entry of the chosen D_80116038 row. FAKEMATCH(countdown-row): rename only, body unchanged |
| `st0a 0x801099DC`, `st0c 0x8010695C`, `st10 0x80106680`, `st11 0x80105298` | `Stg_turning_actor_step` (was `func_`) | func | m7-stgname5 r1: behaviour: slot 1 of a two-entry actor handler table (st0a, st0c, st10, st11; the actor is not identified): by the mode f03 & 0xF turns the heading f56 toward the player and a part angle (sub +0x44) after it, sounds 0xDB/0xDC while each turns; modes 1 and 2 also move at speed 0xA0 (mode 1 on the ground, a 0xF00 hit sets f09 = 4); then the per-frame step; runs once the record's +0x332 bit 0x10 is set |

| `st0a 0x8010CFE8` | `Stg_woods_boss_step_orbit` | func | Applied by m7-stgapply1 r1 (ruling 23; the m7-stgsingle4 proposal). `D_80116218[2]` drives the orbit at radius 0x5000. The bearing and movement calls use incompatible position views. |
| `st0a 0x8010CE0C` | `Stg_woods_boss_step_spawn_attack` | func | Applied by m7-stgapply12 r1 (ruling 23; the reviewed proposal of this row, proposed by m7-stgsingle4 r1 in 956f0b7da0, whose review approved the proposal range; [m7-stgsingle4 r1](../naming-log/st00.md#m7-stgsingle4-r1)). `D_80116218[1]` turns, spawns an actor and waits for the next attack cue. The position view and the f80 work area's lifetime need resolution. |
| `st0a 0x801038EC` | `Stg_step_woods_actor_turn_entry` | func | Applied by m7-stgapply1 r1 (ruling 23; the m7-stgsingle4 proposal). `D_80115960[0]` turns the actor in response to two owner cues. `StgInputRec` and `StgTimerHead` views still need a layout check against the dispatcher arguments. |
| `st0a 0x80114268` | `Stg_step_woods_boss_exit_cue` | func | Applied by m7-stgapply1 r1 (ruling 23; the m7-stgsingle4 proposal). `D_80116594[0]` waits for defeat flag 0x604, then plays the exit cues and sets flag 0x10. The handler casts its `StgFx *` to a `StgRec *` for state and timer. |
| `st0a 0x801143F8` | `Stg_step_woods_return_to_stage7` | func | Applied by m7-stgapply1 r1 (ruling 23; the m7-stgsingle4 proposal). `D_80116594[1]` plays stage text 0xB and requests stage 7 entry 5. The callback's `StgFx` and `StgRec` layout disagreement remains open. |

## Per-task naming notes

| Address | Name | Kind | Source |
|---|---|---|---|
| `st0a 0x80107380`, `st0b 0x80109C08`, `st11 0x80103F5C`, `st1b 0x80104E4C` | `Stg_player_in_front_box` | func (proposed) | Rotates a forward offset by f56 and tests the player X/Z against the resulting unsigned bounds; attested master family name. Deferred because st0b callers expose inherited form findings; [task log](../naming-log/st0b.md#m7-names18-r1). Still deferred: the decomp, lane4 and lane6 branches change other copies' files; [task log](../naming-log/st0a.md#m7-names42-r1). m7-names45 r1 adds st1b `0x80104E4C`, deferred because the other `func_` copies lie in overlays other lanes are renaming; [task log](../naming-log/st0c.md#m7-names45-r1). |
| `st0a 0x80113888`, `st11 0x80107DBC`, `st0c 0x8010ACA4` | `Stg_shot_fx_spawn` | func (proposed) | Allocates and initializes a shot effect; attested master st05 family name. Deferred because lane3 changes the st17 family file; [task log](../naming-log/st0b.md#m7-names18-r1). Still deferred: the decomp and farmhits branches change the st17 and st10 copies' files; [task log](../naming-log/st0a.md#m7-names42-r1). m7-names45 r1 adds st0c `0x8010ACA4`, deferred for the same reason; [task log](../naming-log/st0c.md#m7-names45-r1). |

### m7-retry16e r2

| `st0a 0x80108334`, `st17 0x80101A14` | `Stg_rowtab_create` | func | kept (m7-rul111a r1, Carry Q1 MATCHING family); behaviour and existing long comments stand; `row_entries` names the current row's group of eight entries. See [naming audit](../naming-log/st0a.md#m7-rul111a-r1). |
| `st0a 0x80100EF0` | `Stg_step_woods_scene_player_cues` | func | st0a D_80115470 cue 8 (0x801154B4), installed by func_80100A7C; saved pose and linked actors |
| `st0a 0x80100B98` | `Stg_finish_woods_entry_scene` | func | st0a D_80114F50[2] via func_80100824, camera and player restore followed by message 0xA |
| `st0a 0x8010162C` | `Stg_step_woods_fade_scene_cue` | func | st0a D_801158BC cue 1 (0x801158C8), installed by func_80101394; three placement records and scene-height updates |
| `st0a 0x80101BB4` | `Stg_draw_woods_scene_fade` | func | st0a callers func_8010162C and func_801018B0; full-screen semitransparent tile and draw-mode packet |
| `st0a 0x80103630` | `Stg_step_woods_actor_retreat` | func | st0a D_80115948[5] via func_80102F58; timed backing, turns, and descent |
| `st0a 0x80103168` | `Stg_step_woods_actor_climb` | func | st0a D_80115948[1] via func_80102F58; early turn and timed climb |
| `st0a 0x80103A3C` | `Stg_step_woods_partner_climb` | func | st0a D_80115960[1] via func_8010387C; late turn and timed climb |
| `st0a 0x80103C58` | `Stg_step_woods_partner_turn_away` | func | st0a D_80115960[2] via func_8010387C, immediately after the climb |
| `st0a 0x80103E24` | `Stg_step_woods_partner_descent` | func | st0a D_80115960[3] via func_8010387C, after the turn-away cue |
| `st0a 0x80107428` | `Stg_step_woods_rising_actor` | func | st0a D_801146A8 kind 0x0B via D_80114688[0]; movement starts in scene phase 4 and accelerates at frame 150 |
| `st0a 0x8010BCC0` | `Stg_step_woods_turning_actor` | func | st0a D_801147E8 kind 1 via D_8011469C[0]; phase 3 moves and turns for 64 frames |
| `st0a 0x80103384` | `Stg_step_woods_actor_approach_and_turn` | func | st0a D_80115948[2]; twelve straight movement updates, six turns with a shorter step, then sets the owner's byte 7 cue and advances f08 |

### m7-stgfn1 r1: stage FUNCTIONAL functions named

| Address | Name | Kind | Source |
|---|---|---|---|
| `st0a 0x80110D60`, `st0b 0x80110540`, `st17 0x80111780`, `st19 0x8010ABC0` | `Stg_ring_rows_emit_fade` (was `func_8010ABC0`, `func_80110540`, `func_80110D60`, `func_80111780`) | func (FUNCTIONAL) | m7-stgfn1 r1: behaviour (one family: identical asm, tools/families.py): new: emits and fades the active rows of the packet ring. |
| `st0a 0x80110AC4`, `st0b 0x801102A4`, `st17 0x801114E4`, `st19 0x8010A924` | `Stg_ring_rows_emit_expand` (was `func_8010A924`, `func_801102A4`, `func_80110AC4`, `func_801114E4`) | func (FUNCTIONAL) | m7-stgfn1 r1: behaviour (one family: identical asm, tools/families.py): new: emits packets for the active rows of the expanding ring. |
| `st0a 0x8010B548`, `st0c 0x801084C8`, `st10 0x801081EC`, `st11 0x80106E04` | `Stg_track_player_pitch` (was `func_80106E04`, `func_801081EC`, `func_801084C8`, `func_8010B548`) | func (FUNCTIONAL) | m7-stgfn1 r1: behaviour (one family: identical asm, tools/families.py): new: turns the stored pitch toward its target by 0x20 a call and recomputes the target from the player's position and speed when the watched word changes. |

### m7-stgfn2 r1: stage FUNCTIONAL functions named

| Address | Name | Kind | Source |
|---|---|---|---|
| `st0a 0x8010B444`, `st0c 0x801083C4`, `st10 0x801080E8`, `st11 0x80106D00` | `Stg_launch_from_third_point` (was `func_8010B444`, `func_801083C4`, `func_801080E8`, `func_80106D00`) | func (FUNCTIONAL) | m7-stgfn2 r1: behaviour (one family: identical asm, tools/families.py): new: spawns an effect record (kind 5) at the record's third point f180[2]; on the first pass (f03 0) it places the record at that point and launches it (func_8002FEA4 with -0x300, -0x400), else f08 = 2. The sibling of st0a `func_8010A5B0`, which works from f180[1]. |
| `st0a 0x8010DD20` | `Stg_woods_boss_step_circle` (was `func_8010DD20`) | func (FUNCTIONAL) | m7-stgfn2 r1: behaviour: new: entry 6 of the woods boss action table D_80116218 (beside Stg_woods_boss_step_spread_attack / _defeat): each frame it turns and moves the record 0x5000 around the centre D_80116248, then picks the next action f0D (func_8010E95C, or 1 / 2 / 0xB by the player's height and bearing). |
| `st0a 0x80110298`, `st0b 0x8010FA78`, `st17 0x80110CB8`, `st19 0x8010A0F8` | `Stg_homing_orb_init` (was `func_`) | func | m7-stgname6 r1: behaviour: slot 0 of the homing orb's four-entry f08 table (same table in st0a/st0b/st17/st19): f08 = 1, f0B = 0x18 (the grow count), the colour/size bytes +0x96..+0x98, the polygon words f88/f8C, clears the counters, copies pos into +0x90..+0x94 and pos2/fix2, plays sound 0xF0 |
| `st0a 0x8011038C`, `st0b 0x8010FB6C`, `st17 0x80110DAC`, `st19 0x8010A1EC` | `Stg_homing_orb_grow` (was `func_`) | func | m7-stgname6 r1: behaviour: slot 1 of the homing orb's four-entry f08 table: fCC counts up, +0x90..+0x94 = pos; while f0B is non-zero Stg_ring_rows_emit_expand(rec, pos.z, f0B); at 0: f0C = 1, f08++ (`Stg_homing_orb_fly`), the aim vector at +0xA4 from func_8011092C, sound 0xF1 |
| `st0a 0x80110438`, `st0b 0x8010FC18`, `st17 0x80110E58`, `st19 0x8010A298` | `Stg_homing_orb_fly` (was `func_`) | func | m7-stgname6 r1: behaviour: slot 2 of the homing orb's four-entry f08 table: a hit from func_80049C24 deals func_80037738(hit, D_80116404[f0D]); a hit or f9C mask 0x02000000 starts the fade (f0B = 0x18, f08++, sound 0xF2); otherwise steers the +0xA4 heading toward func_8011092C's vector (Math_steer_direction), moves, draws its rows (Stg_row_prims_emit) and shifts the six trail slots +0xD4..+0xFC; f0B counting to 0 frees the record (func_800318D8) |
| `st0a 0x80110878`, `st0b 0x80110058`, `st17 0x80111298`, `st19 0x8010A6D8` | `Stg_homing_orb_fade` (was `func_`) | func | m7-stgname6 r1: behaviour: slot 3 of the homing orb's four-entry f08 table: while fCC is below 4 the 0x2E polygon colour fades by 0x10 (red, blue) and 0x38 (green); then the colour is reset, flag bit 1 cleared, and f0B picks func_800318D8 (free, 0) or the next handler |
| `st0a 0x80109978`, `st0c 0x801068F8`, `st10 0x8010661C`, `st11 0x80105234` | `Stg_turning_actor_wait` (was `func_`) | func | m7-stgname6 r1: behaviour: slot 0 of the turning actor's seven-entry f09 table (slot 1 `Stg_turning_actor_step`, slot 4 `Stg_timed_retreat_step`; st0a/st0c/st10/st11): with the byte +0x332 mask 0x10 set, f09 = 1, or with the high nibble of f03 set f09 = 2 and the chase count f32E = f0D * 0x3C |
| `st0a 0x80109F0C`, `st0c 0x80106E8C`, `st10 0x80106BB0`, `st11 0x801057C8` | `Stg_turning_actor_approach` (was `func_`) | func | m7-stgname6 r1: behaviour: slot 2 of the turning actor's f09 table: while f32E is non-zero turns f56 and the part angle f32C toward the player (func_80031BEC), moves at 0xA0 (func_8002FEA4) with sound 0xDB, counts f32E down and with the byte +0x332 mask 0x10 switches to `Stg_turning_actor_step`; at 0 f09 = 0 and func_801068F8 |
| `st0a 0x8010A02C`, `st0c 0x80106FAC`, `st10 0x80106CD0`, `st11 0x801058E8` | `Stg_turning_actor_fire_burst` (was `func_`) | func | m7-stgname6 r1: behaviour: slot 3 of the turning actor's f09 table: when the animation changes and the +0x53 cooldown is 0, fires a pool object (kind 3) from the part at f180[1] with sound 0xDD along f56 + the turn, with an effect on it; once the cooldown runs or fA7 is -1, restores the saved mode and state (cooldown 0x1E) or re-arms the shot |
| `st0a 0x8010A424`, `st0c 0x801073A4`, `st10 0x801070C8`, `st11 0x80105CE0` | `Stg_turning_actor_recoil` (was `func_`) | func | m7-stgname6 r1: behaviour: slot 5 of the turning actor's f09 table: state 0 slides along f56 + 0x800 while the byte +0x333 counts down (f44 -= 0xA), state 1 the same along f56, state 2 plays the fAC animation until fA7 is -1; each ends with f09 = 1 and the byte +0x332 mask 4 cleared; keeps pos.y on the ground unless func_8004B414 has 0x3000 |
| `st0a 0x8010A6C0`, `st0c 0x80107640`, `st10 0x80107364`, `st11 0x80105F7C` | `Stg_turning_actor_check_attack` (was `func_`) | func | m7-stgname6 r1: behaviour: the per-frame step of the turning actor (called by `Stg_turning_actor_step`): copies the player and part positions, probes with func_80030628 (a hit with the cooldown at 0 saves f09/state and enters f09 3) and func_80030418 (a short reaction); in state 3 runs `Stg_turning_actor_fire_burst`, else `Stg_turning_actor_throw_fragments` |
| `st0a 0x8010A8B8`, `st0c 0x80107838`, `st10 0x8010755C`, `st11 0x80106174` | `Stg_turning_actor_throw_fragments` (was `func_`) | func | m7-stgname6 r1: behaviour: called by `Stg_turning_actor_check_attack` outside the attack state: with the block's bits 2/8 enabling it and two delays counted down, throws two fragments (pool objects kind 0x2E, sub-kind 0x42) from its second saved position (0x22 or 0x78 above) along the heading to either side; +0x4F counts the throws left |
| `st0a 0x80111C3C` | `Stg_throwable_fly` (was `func_`) | func (FAKEMATCH) | m7-stgname6 r1: behaviour: slot 1 of a throwable object's five-entry handler row (st0a copy, FAKEMATCH: identifier rename only; renamed from `Stg_throwable_idle` in the same task): the flight after `Stg_throwable_launch`: keeps the position, integrates the velocity (Stg_integrate_clamped_velocity) and runs `Stg_throwable_hit_bounce`; a bounce or the f0C timeout (0x96) sets f08 = 3; a hit flag 0x20000000 kicks it again along the player's yaw, other hit flags end it with its effect (func_800318D8) |
| `st0a 0x80111FBC` | `Stg_step_launched_object_blink_out` (was `func_`) | func (FAKEMATCH) | m7-stgname6 r1: behaviour: the st0a copy of st00 `Stg_step_launched_object_blink_out` (identical asm, FAKEMATCH: identifier rename only): slot 3 of a throwable object's handler row after a launch lands: a 0x20000000 hit relaunches it, other hits end it, else it integrates, blinks f8C and ends at f0D 0x1E |
| `st0a 0x801029CC` | `Stg_hopper_chase_player` (was `func_`) | func (FAKEMATCH) | m7-stgname6 r1: behaviour: mode 4 of the hopping actor's five-entry mode table (st0a copy, FAKEMATCH: identifier rename only): state 0 sets speed f44 = 0xC0, turn limit f66 = 0x18 and animation 9; each pass steers f56 toward the player (func_80031BEC), moves (func_8002FEA4) on the ground height; a 0xF00 hit or a step of more than 0x10 restores pos2/fix2 and turns it by 0x800; when the low nine bits of the sub halfword +2 are 0 it goes to mode 1 (`Stg_hopper_hop_short`) |
| `st0a 0x8010AAD8`, `st0c 0x80107A58`, `st10 0x8010777C`, `st11 0x80106394` | `Stg_shooter_run` (was `func_`) | func | m7-stgname7 r1: behaviour: the one entry of a kind table (st0c D_8010C0B4, st10 D_8010F034; no table or call in st11 refers to its copy) and the per-frame wrapper of the shooter (the st0a/st0c/st10/st11 object `StgShooterRec` describes): keeps pos2/fix2, takes rot2 from the turret angles at +0x320, runs its three-entry state table by f08 (slot 0 `Stg_shooter_init`, slot 1 `Stg_shooter_step`, slot 2 a release), plays the turning sound 0x147 every 0xB frames while the turret heading differs from rot.y, and draws its shadow and effect at +0x308. The st0a copy (func_8010AAD8, woods_boss.c) took the name in m7-stgapply27fix r1 (ruling 23: no live claim on its file at the fix round). |
| `st0a 0x8010AC9C`, `st0c 0x80107C1C`, `st10 0x80107940`, `st11 0x80106558` | `Stg_shooter_init` (was `func_`) | func | m7-stgname7 r1: behaviour: slot 0 of the shooter's three-entry state table (st0c D_8010D69C, st10 D_801146CC, st11 D_8010A444; slot 1 `Stg_shooter_step`): registers the record, scale and colour, flag byte f36A = 8, clears the turret block +0x310..+0x337 and the counters f36B/f36C/f370, f364 from descriptor byte 10 and the life f6E/fB0/fB2 from byte 8 * 16. The st0a copy (func_8010AC9C, woods_boss.c) took the name in m7-stgapply27fix r1 (ruling 23: no live claim on its file at the fix round). |
| `st0a 0x8010ADD8`, `st0c 0x80107D58`, `st10 0x80107A7C`, `st11 0x80106694` | `Stg_shooter_step` (was `func_`) | func | m7-stgname7 r1: behaviour: slot 1 of the shooter's three-entry state table (slot 0 `Stg_shooter_init`): func_800364B0 on the hit block at +0x338 sets or clears bit 0x10 of f36A; a damage amount in the word +0x330 flashes f15E, subtracts it from the life f6E (old value in fB2) and either plays sound 0xA0 or, at 0 or below, sets the action f09 = 3; then it runs the four-entry action table by f09 (st0c D_8010D6A8, st10 D_801146D8, st11 D_8010A450: `Stg_shooter_watch`, `Stg_shooter_fire`, `Stg_shooter_wait_next_shot`, `Stg_launch_from_third_point`). The st0a copy (func_8010ADD8, woods_boss.c) took the name in m7-stgapply27fix r1 (ruling 23: no live claim on its file at the fix round). |
| `st0a 0x8010AF04`, `st0c 0x80107E84`, `st10 0x80107BA8`, `st11 0x801067C0` | `Stg_shooter_watch` (was `func_`) | func | m7-stgname7 r1: behaviour: action 0 of the shooter's four-entry action table (st0c D_8010D6A8, st10 D_801146D8, st11 D_8010A450): counts the cooldown f36C down; while bit 0x10 of f36A is set and the player is in range (f80) it probes the line from its third point to the player (func_80030628) and, on a hit with the cooldown at 0, sets the action f09 = 1 (`Stg_shooter_fire`) with the burst count 3; with the bits 0x14 of the turret block it turns the turret toward the player (limit 0x10) and `Stg_track_player_pitch`. The st0a copy (woods_boss.c) was renamed by m7-stgapply30 r1 (the m7-stgname8 r1 proposal row); before that it kept its address name (another lane holds an open claim on its file). |
| `st0a 0x8010B0A8`, `st0c 0x80108028`, `st10 0x80107D4C`, `st11 0x80106964` | `Stg_shooter_fire` (was `func_`) | func | m7-stgname7 r1: behaviour: action 1 of the shooter's four-entry action table (`StgShooter308`: burst, countdown): with shots left in the burst it turns the turret toward the player, takes a shot record (func_80031518: f00 3, f02 1, at f180[3]), plays sound 0x148, aims it at the player (or along the turret heading when the probe misses) with func_80030968, adds a muzzle effect (kind 3); then countdown = 0x46, burst - 1 and action 2 (`Stg_shooter_wait_next_shot`). The st0a copy (woods_boss.c) was renamed by m7-stgapply30 r1 (the m7-stgname8 r1 proposal row); before that it kept its address name (another lane holds an open claim on its file). |
| `st0a 0x8010B374`, `st0c 0x801082F4`, `st10 0x80108018`, `st11 0x80106C30` | `Stg_shooter_wait_next_shot` (was `func_`) | func | m7-stgname7 r1: behaviour: action 2 of the shooter's four-entry action table: with the bits 0x14 of f36A and the countdown f36E below 0x3C it turns the turret toward the player and `Stg_track_player_pitch`; at countdown 0 the action is 1 (`Stg_shooter_fire`) while the burst f36D has shots, else burst = 3, cooldown f36C = 0x3C and action 0 (`Stg_shooter_watch`); otherwise the countdown steps down. The st0a copy (func_8010B374, woods_boss.c) took the name in m7-stgapply27fix r1 (ruling 23: no live claim on its file at the fix round). |
| `st0a 0x801094F8`, `st0c 0x80106478`, `st10 0x8010619C`, `st11 0x80104DB4` | `Stg_turning_actor_init` (was `func_`) | func | m7-stgname7 r1: behaviour: slot 0 of the turning actor's three-entry state table by f08 (st0c D_8010D674, st10 D_801146A4, st11 D_8010A41C; slot 1 `Stg_turning_actor_update`, slot 2 a release): registers the record, scale and colour, fills its sub-record at +0x2E8, the life f6E/fB0/fB2 from descriptor byte 8 * 16, the animation table f78 and starts the animation. The turning actor is the object of stgname6's `Stg_turning_actor_*` action handlers. The st0a copy (func_801094F8, woods_boss.c) took the name in m7-stgapply27fix r1 (ruling 23: no live claim on its file at the fix round). |
| `st0a 0x80109664`, `st0c 0x801065E4`, `st10 0x80106308`, `st11 0x80104F20` | `Stg_turning_actor_update` (was `func_`) | func | m7-stgname7 r1: behaviour: slot 1 of the turning actor's three-entry state table (slot 0 `Stg_turning_actor_init`): the contact flag from func_8003648C, the damage word: life f6E down (action 6 at 0 or below) or, after enough hits (descriptor byte 9), the recoil action 5 with a turn picked by func_80031F84, sounds 0xA0/0xA2 and the flash f15E; then, while `Scene_work` byte 0 is 0, the seven-entry action table by f09 (st0c D_8010D680, st10 D_801146B0, st11 D_8010A428: `Stg_turning_actor_wait`, `Stg_turning_actor_step`, `Stg_turning_actor_approach`, `Stg_turning_actor_fire_burst`, `Stg_timed_retreat_step`, `Stg_turning_actor_recoil`, slot 6); then the animation, shadow and effect. The st0a copy (func_80109664, woods_boss.c) took the name in m7-stgapply27fix r1 (ruling 23: no live claim on its file at the fix round). |
| `st0a:func_80104740` | `Stg_step_servbot_hit_reaction` | func | Behaviour (m7-stgsingle8 r1). D_8011597C[1] via func_80104030. func_8010490C enters this step at the hit threshold. The retreat also delivers a carried bomb and signals the boss, as documented in `docs/pc-playthrough.md` and `docs/pc-playthrough-segroute57.md`. |
| `st0a:func_801114D0` | `Stg_step_woods_homing_object` | func | Behaviour (m7-stgsingle8 r1). D_801164EC[3] in func_8011105C handles the Woods actor. func_80031BEC supplies the heading adjustment and the radius check or countdown drives the handoff at f4E = 0x180. |
| `st0a:func_80111118` | `Stg_init_woods_homing_object` | func | Behaviour (m7-stgsingle8 r1). D_801164EC[0] via func_8011105C, whose entry 3 is Stg_step_woods_homing_object. func_8002F9C4 supplies the animation words and func_80111864 updates the model. |
| `st0a:func_801112C0` | `Stg_step_woods_homing_object_launch` | func | Behaviour (m7-stgsingle8 r1). D_801164EC[1] via func_8011105C between the initializer and the turn step. Its position copies publish the same coordinates to the visible pose and the motion block. |
| `st0a:func_801113CC` | `Stg_step_woods_homing_object_turn` | func | Behaviour (m7-stgsingle8 r1). D_801164EC[2] via func_8011105C, immediately before Stg_step_woods_homing_object. func_80031BEC supplies the limited turn and the finishing adjustment. |

### m7-stgpair1 r1: stage families of 2 or 3 copies named

| Address | Name | Kind | Source |
|---|---|---|---|
| `st0a 0x8010AAD8` | `Stg_shooter_run` (proposed) | func | m7-stgname8 r1: behaviour: the st0a copy of the m7-stgname7 family (st0c/st10/st11 named); the farmhits claims on `woods_boss.c` name single-copy functions. m7-stgname8fix r1: taken back, farmhits m7-stgsingle1 claims st0a `woods_boss.c` and `shots_and_particles.c` (open on master), so the copy keeps its address name (proposal). |
| `st0a 0x8010AC9C` | `Stg_shooter_init` (proposed) | func | m7-stgname8 r1: behaviour: the st0a copy of the m7-stgname7 family (st0c/st10/st11 named); the farmhits claims on `woods_boss.c` name single-copy functions. m7-stgname8fix r1: taken back, farmhits m7-stgsingle1 claims st0a `woods_boss.c` and `shots_and_particles.c` (open on master), so the copy keeps its address name (proposal). |
| `st0a 0x8010ADD8` | `Stg_shooter_step` (proposed) | func | m7-stgname8 r1: behaviour: the st0a copy of the m7-stgname7 family (st0c/st10/st11 named); the farmhits claims on `woods_boss.c` name single-copy functions. m7-stgname8fix r1: taken back, farmhits m7-stgsingle1 claims st0a `woods_boss.c` and `shots_and_particles.c` (open on master), so the copy keeps its address name (proposal). |
| `st0a 0x8010AF04` | `Stg_shooter_watch` (was `func_`) | func | Applied by m7-stgapply30 r1 (ruling 23; this m7-stgname8 r1 proposal; the family row lists the copy). m7-stgname8 r1: behaviour: the st0a copy of the m7-stgname7 family (st0c/st10/st11 named); the farmhits claims on `woods_boss.c` name single-copy functions. m7-stgname8fix r1: taken back, farmhits m7-stgsingle1 claims st0a `woods_boss.c` and `shots_and_particles.c` (open on master), so the copy keeps its address name (proposal). |
| `st0a 0x8010B0A8` | `Stg_shooter_fire` (was `func_`) | func | Applied by m7-stgapply30 r1 (ruling 23; this m7-stgname8 r1 proposal; the family row lists the copy). m7-stgname8 r1: behaviour: the st0a copy of the m7-stgname7 family (st0c/st10/st11 named); the farmhits claims on `woods_boss.c` name single-copy functions. m7-stgname8fix r1: taken back, farmhits m7-stgsingle1 claims st0a `woods_boss.c` and `shots_and_particles.c` (open on master), so the copy keeps its address name (proposal). |
| `st0a 0x8010B374` | `Stg_shooter_wait_next_shot` (proposed) | func | m7-stgname8 r1: behaviour: the st0a copy of the m7-stgname7 family (st0c/st10/st11 named); the farmhits claims on `woods_boss.c` name single-copy functions. m7-stgname8fix r1: taken back, farmhits m7-stgsingle1 claims st0a `woods_boss.c` and `shots_and_particles.c` (open on master), so the copy keeps its address name (proposal). |
| `st0a 0x801094F8` | `Stg_turning_actor_init` (proposed) | func | m7-stgname8 r1: behaviour: the st0a copy of the m7-stgname7 family (st0c/st10/st11 named); the farmhits claims on `woods_boss.c` name single-copy functions. m7-stgname8fix r1: taken back, farmhits m7-stgsingle1 claims st0a `woods_boss.c` and `shots_and_particles.c` (open on master), so the copy keeps its address name (proposal). |
| `st0a 0x80109664` | `Stg_turning_actor_update` (proposed) | func | m7-stgname8 r1: behaviour: the st0a copy of the m7-stgname7 family (st0c/st10/st11 named); the farmhits claims on `woods_boss.c` name single-copy functions. m7-stgname8fix r1: taken back, farmhits m7-stgsingle1 claims st0a `woods_boss.c` and `shots_and_particles.c` (open on master), so the copy keeps its address name (proposal). |

### m7-stgpair3 r1: stage families of 2 or 3 copies named

| `st0a 0x8010B444`, `st0c 0x801083C4`, `st10 0x801080E8`, `st11 0x80106D00` | `Stg_launch_from_third_point` (was `func_8010B444`, `func_801083C4`, `func_801080E8`, `func_80106D00`) | func (FUNCTIONAL) | m7-stgfn2 r1: behaviour (one family: identical asm, tools/families.py): new: spawns an effect record (kind 5) at the record's third point f180[2]; on the first pass (f03 0) it places the record at that point and launches it (func_8002FEA4 with -0x300, -0x400), else f08 = 2. The sibling of st0a `func_8010A5B0`, which works from f180[1]. |
| `st0a 0x8010DD20` | `Stg_woods_boss_step_circle` (was `func_8010DD20`) | func (FUNCTIONAL) | m7-stgfn2 r1: behaviour: new: entry 6 of the woods boss action table D_80116218 (beside Stg_woods_boss_step_spread_attack / _defeat): each frame it turns and moves the record 0x5000 around the centre D_80116248, then picks the next action f0D (func_8010E95C, or 1 / 2 / 0xB by the player's height and bearing). |
| `st0a:func_80104740` | `Stg_step_servbot_hit_reaction` | func | Behaviour (m7-stgsingle8 r1). D_8011597C[1] via func_80104030. func_8010490C enters this step at the hit threshold. The retreat also delivers a carried bomb and signals the boss, as documented in `docs/pc-playthrough.md` and `docs/pc-playthrough-segroute57.md`. |
| `st0a:func_801114D0` | `Stg_step_woods_homing_object` | func | Behaviour (m7-stgsingle8 r1). D_801164EC[3] in func_8011105C handles the Woods actor. func_80031BEC supplies the heading adjustment and the radius check or countdown drives the handoff at f4E = 0x180. |
| `st0a:func_80111118` | `Stg_init_woods_homing_object` | func | Behaviour (m7-stgsingle8 r1). D_801164EC[0] via func_8011105C, whose entry 3 is Stg_step_woods_homing_object. func_8002F9C4 supplies the animation words and func_80111864 updates the model. |
| `st0a:func_801112C0` | `Stg_step_woods_homing_object_launch` | func | Behaviour (m7-stgsingle8 r1). D_801164EC[1] via func_8011105C between the initializer and the turn step. Its position copies publish the same coordinates to the visible pose and the motion block. |
| `st0a:func_801113CC` | `Stg_step_woods_homing_object_turn` | func | Behaviour (m7-stgsingle8 r1). D_801164EC[2] via func_8011105C, immediately before Stg_step_woods_homing_object. func_80031BEC supplies the limited turn and the finishing adjustment. |
| `st0a:func_8010EF3C` | `St0a_apply_woods_boss_damage` | func | Behaviour (m7-stgsingle9 r1). The Woods boss step calls on flag 0x1000. Accumulates damage from six hit rows and updates the health halfword with a floor of one while protected. At zero health arms the defeat state and calls func_80053A08. |
| `st0a:func_8010058C` | `St0a_step_woods_entry_flags` | func | Behaviour (m7-stgsingle9 r1). D_80114AE0[0] starts the scene when flag 0x26 is clear. It advances through the 0x26 and 0x10 gates before allocating the follow-up record through Pool_take_classC0_object. |
| `st0a:func_801014B0` | `St0a_step_woods_scene_player_restore` | func | Behaviour (m7-stgsingle9 r1). D_801154C0[2] queues the closing sound and CD cues, resumes the player via func_80042314 and restores the camera. Retires when D_80098788 clears. |
| `st0a:func_8010DC08` | `St0a_step_woods_boss_cued_animation` | func | Behaviour (m7-stgsingle9 r1). D_80116218[10] advances the Woods boss through animations 0xC, 8 and 0xB. The cue byte triggers sound 0x151 and the distance-scaled effect, and the closing animation signals the next action. |
| `st0a:func_80103530` | `St0a_step_woods_actor_backstep_handoff` | func | Behaviour (m7-stgsingle9 r1). D_80115948[4] starts animation 0x13 and turns through three backward steps, signals the owner with value 2 and waits for acknowledgment 3 while backing away. |
| `st0a:func_80100860` | `Stg_step_woods_entry_stage` (superseded) | func | m7-stgsingle9 r1; superseded by `St0a_step_scene_place_player_cd_0A` in m7-stgsingle33 r1: the CD suffix distinguishes the two placement scripts. D_80114F50[0] sets the Woods player placement and next stage state. Existing D16 store at +0xC. |
| `st0a:func_801011B4` | `Stg_step_woods_scene_entry_cd` (superseded) | func | m7-stgsingle9 r1; superseded by `St0a_step_scene_place_player_cd_09` in m7-stgsingle33 r1: the CD suffix distinguishes the two placement scripts. D_801154C0[0] gates the Woods scene on CD request 0x20000009 and sets player placement. Existing D16 store at +0xC. |
| `st0a:func_8010DAA8` | `St0a_step_woods_part_flash` | func | Applied by m7-stgapply12 r1 (ruling 23; the m7-stgsingle9 r1 proposal). m7-stgsingle9 r1. The active model-part update walks the part list and sets brightness; linked formlint matched the s16 brightness local widened to s32. |
| `st0a:func_8010E9C8` | `St0a_shift_woods_model_parts` | func | Applied by m7-stgapply12 r1 (ruling 23; the m7-stgsingle9 r1 proposal). m7-stgsingle9 r1. The Woods boss caller func_8010D2F4 shifts the model parts through this helper. Formlint requires a width and cast cleanup in the caller. |

### m7-stgpair2 r1: stage families of 2 or 3 copies named

| Address | Name | Kind | Source |
|---|---|---|---|
| `st0a 0x801015D4` | `St0a_clear_woods_scene_skip_hold` (was `func_801015D4`) | func | Behaviour (m7-stgsingle16 r1). D_801158BC + 4 is the first Woods cue. Clears state mask 0x80 once D_80098A72 is zero. The controller at 0x80101394 permits a scene skip once that mask clears. |

### m7-stgpair4 r1: stage families of 2 or 3 copies named

| Address | Name | Kind | Source |
|---|---|---|---|
| `st0a 0x801004E4` (was `func_801004E4`) | `St0a_setup_area_locks` | func | Applied by m7-stgsingle29 r1. 76 B. m7-stgsingle23 / m7-stgsingle9: final call in Stg_entry_setup clears spawn tracking through Scene_clear_spawned_actor_tracking, clears D_800989FC and passes D_80114EE8 and the area-indexed D_80114EF0 row to Scene_apply_area_lock_rows. Historical segroute3 claim was checked by exact task/attempt; no live candidate section overlaps. BASE device/form/full extent checks are clean. Earlier proposal provenance: Not applied (m7-stgsingle21 r1 named it in a396490297 and reverted it; ruling 21 of 2026-11-22, corrected in m7-stgsingle23 r1): the rename must carry the fixture `src/pc/functest/st0a_Stg_entry_setup.c`, which another lane has claimed (lane3 m7-segroute3 r1, docs/claims.md:812, 821), so under ruling 21 the name waits here. Behaviour: the last call of st0a's Stg_entry_setup; clears the spawned-actor tracking and D_800989FC and applies the scene's lock row of D_80114EF0 (func_8001E4C4), st03's Stg_setup_area_locks without overrides. |

### m7-stgpair6 r1: proposals for stage families of 2 or 3 copies (ruling 21: no code change)

| Address | Name | Kind | Source |
|---|---|---|---|
| `st0a:func_80108794` | `Stg_spark_groups_step_six` | func | Applied by m7-stgapply55 r1 (ruling 23; this m7-stgpair6 r1 proposal, all four copies of family 357 in one commit with st17 `0x80101E74`, the fourth copy `tools/families.py --extent` finds; the section `m7-stgapply55 r1` below lists them). m7-stgpair6 r1 (452 B, 3 copies): behaviour: slot 1 of the spark-table class (st0a `D_80116144[1]`, st0b `D_8011B3A8[1]`, st0d `D_8010E490[1]`): six groups (kind 1 for 0..2, kind 2 for 3..5) each switched by one bit of the record bytes +0xC/+0xD; an on group runs `func_80108BDC` (the per-spark handler, st0a address) for count/8 sparks and grows its count to 0x40; an off group with count 8 or more resets to 7 and clears bytes 4-7 of each of its 8 entries (bytes 4 and 5, halfword 6; m7-stgpair6fix r1, review #4). |
| `st0a:func_80108958` (applied by m7-stgapply67 r1: the family-358 row at the end of this table) | `Stg_spark_groups_step` | func | m7-stgpair6 r1 (444 B, 3 copies): behaviour: slot 2 of the same class tables: the same step for a group count read from table byte 3, each group i of 0..5 switched by bit i of the record byte +0xC; a later group (i 6 or more) reads no bit and keeps the previous group's on/off state (`src/ovl/st0a/woods_boss.c:336`; the six-group variant above fixes the count and the kinds, `:280`; m7-stgpair6fix r1, review #4). |

### m7-stgname12 r1: proposals for stage families of 4 or more copies (ruling 21: no file free)

| Address | Name | Kind | Source |
|---|---|---|---|
| `st0a 0x8010B804`, `st0c 0x80108784`, `st10 0x801084A8`, `st11 0x801070C0` | `Stg_retarget_angle_toward` (was st0a `func_8010B804`, st0c `func_80108784`, st10 `func_801084A8`, st11 `func_801070C0`; renamed by m7-stgapply4 r1) | func | m7-stgname12 r1 (family 418, 68 B, four copies): behaviour: called by `Stg_track_player_pitch` (all four units) in its retarget arm, which runs when the word at +0x348 (f80 as saved at the end of the previous update) differs from f80, the distance to the player (so also when the actor itself moves). The caller first sets f328 to the new target, then, with old = f328 & 0xFFF before that store and new = the target & 0xFFF, calls this when old < 0x800 and new is < 0x800 or exactly 0xFFF, or when old is in 0x800..0xFFE and new >= 0x800 (0xFFF included). When old == 0xFFF the caller calls neither helper and f328 keeps the new target. When `abs(old - new) >= 0x21`, f328 = old - 0x20 if old > new, else old + 0x20: the angle moves 0x20 from the old value toward the new one. Otherwise f328 keeps the new target. It is the retarget arm's counterpart of `Stg_step_angle_toward`. Files: st0a `woods_boss.c`, st0c `turning_and_leashed_actors.c`, st10 `npcs_and_shooters.c`, st11 `npcs_and_shooters.c` (43 to 59 other-lane rows each). |
| `st0a 0x8010B7C0`, `st0c 0x80108740`, `st10 0x80108464`, `st11 0x8010707C` | `Stg_retarget_angle_away` (was st0a `func_8010B7C0`, st0c `func_80108740`, st10 `func_80108464`, st11 `func_8010707C`; renamed by m7-stgapply4 r1) | func | m7-stgname12 r1 (family 417, 68 B, four copies): behaviour: the same caller, arm and arguments as the row above, called when old < 0x800 and new is in 0x800..0xFFE, or when old is in 0x800..0xFFE and new < 0x800 (new == 0xFFF goes to the row above instead; old == 0xFFF calls neither). When `abs(old - new) >= 0x21`, f328 = old + 0x20 if new < old, else old - 0x20: the angle moves 0x20 away from the new value in plain numbers, that is toward it the way round that passes the 0/0xFFF seam (the longer way when the two lie either side of 0x800, e.g. old 0x700, new 0x900). Otherwise f328 keeps the new target. It is the retarget arm's counterpart of `Stg_step_angle_away`. The st0a comment calls the arguments "target" and "current", but the caller passes (old f328, new target). Same four files as the row above. |

### m7-stgname13 r1: proposals for stage families of 4 or more copies (ruling 21 still in force)

| Address | Name | Kind | Source |
|---|---|---|---|
| `st0a 0x8010866C`, `st0b 0x80109FE8`, `st0d 0x801087A0`, `st17 0x80101D4C` | `Stg_spark_groups_step_by_health` (was st0a `func_8010866C`, st0b `func_80109FE8`, st0d `func_801087A0`, st17 `func_80101D4C`; renamed by m7-stgapply4 r1) | func | m7-stgname13 r1 (family 364, 296 B, four copies): behaviour: slot 0 of the spark class table (st0a `D_80116144`, run by `func_80108630` with the record's f03 and its block at +0x88; slot 1 `Stg_spark_groups_step_six`, slot 2 `Stg_spark_groups_step`, both lane3 proposals). With health = `D_800C1B6C` and max = `(s16)D_800C1B6E` (the stage health bar's pair, `Hud_draw_stage_health_bar`), the group count is 3 when max / 4 >= health, else 2 when max / 2 >= health, else 1 when (max / 4) * 3 >= health, else 0. Each group i below that count steps its first (byte 4 + i) >> 3 sparks with `Stg_spark_entry_step_and_draw` (row below) and raises byte 4 + i by 1 while it is below 0x40. So the lower the health, the more spark groups run. Files: st0a `roaming_npcs.c`, st0b `scene_and_near_actors.c`, st0d `near_actors_and_awards.c`, st17 `flyby_actors.c` (39 to 41 other-lane rows each, matcher coverage). |
| `st0a 0x80108B14`, `st0b 0x8010A490`, `st0d 0x80108C48`, `st17 0x801021F4` | `Stg_spark_groups_step_six_always` (was st0a `func_80108B14`, st0b `func_8010A490`, st0d `func_80108C48`, st17 `func_801021F4`; renamed by m7-stgapply4 r1) | func | m7-stgname13 r1 (family 383, 200 B, four copies): behaviour: slot 3 of the same table. For each of the six groups i (0..5), with no switch bit, it steps the first (byte 4 + i) >> 3 sparks with `Stg_spark_entry_step_and_draw` and raises byte 4 + i by 1 while it is below 0x40, then adds 1 to the word at +0xC of the block (`tbl[3]`, the tick that `Stg_spark_step_slow_rise` reads). The always-on form of lane3's `Stg_spark_groups_step_six`. Files: st0a `woods_boss.c`, st0b `effects_and_shots.c`, st0d `near_actors_and_awards.c`, st17 `spark_groups.c`. |
| `st0a 0x80108BDC`, `st0b 0x8010A558`, `st0d 0x80108D10`, `st17 0x801022BC` | `Stg_spark_entry_step_and_draw` (was st0a `func_80108BDC`, st0b `func_8010A558`, st0d `func_80108D10`, st17 `func_801022BC`; renamed by m7-stgapply13 r1, all 4 copies of the masked-hash family in one commit) | func | m7-stgname13 r1 (family 393, 172 B, four copies): behaviour: called by all four group steppers above with (block, group, entry). The entry is the 0x10-byte spark at block + 0x14 + group * 0x80 + entry * 0x10. It always calls the spark step `D_80116154[(s8)byte 0]` (the five rows below) with (block, spark), then, when bit `group` of block byte 1 is set, the packet writer `D_80116168[(s8)byte 0xB]` (st0a `func_801091F0`, `func_80109294`, `func_80109364`: the spark packet writers of the m7-rul111g rows) with (spark, the word at +0x10). The `St17_step_kind_1_effect_rows` row (m7-stgsingle13 r1, m7-stgsingle19fix r1) left this group (st0d `80108D10`, st0b `8010A558`, st0a `80108BDC`) to this lane's family pass; st17's own nine-row twin is `St17_step_and_draw_effect_entry`. Same four files as the row above. |
| `st0a 0x80108C88`, `st0b 0x8010A604`, `st0d 0x80108DBC`, `st17 0x80102368` | `Stg_spark_step_rise_drift_z` (was st0a `func_80108C88`, st0b `func_8010A604`, st0d `func_80108DBC`, st17 `func_80102368`; renamed by m7-stgapply4 r1) | func | m7-stgname13 r1 (family 373, 264 B, four copies): behaviour: slot 0 of the spark step table (st0a `D_80116154`, st0b `D_8011B3B8`, st0d `D_8010E4A0`, st17 `D_8011AF24`; the same order in all four). Phase 0 starts the spark: life = 0x40 - (rand & 7), f8 = 0x40 minus 3 random bits, step = 0, and (fA, fC, fE) = the source position with x and z minus 5 random bits each. Later calls: step += 2, life -= 1, f8 += 2, fC -= 8 + (rand & 7) (Y falls, so it rises) and fE += 0x10 + 3 random bits (drifts toward +Z); at life == 0 the phase goes back to 0 (the spark restarts). The block argument is not used. Same four files as the row above. |
| `st0a 0x80108D90`, `st0b 0x8010A70C`, `st0d 0x80108EC4`, `st17 0x80102470` | `Stg_spark_step_rise_drift_neg_x_z` (was st0a `func_80108D90`, st0b `func_8010A70C`, st0d `func_80108EC4`, st17 `func_80102470`; renamed by m7-stgapply4 r1) | func | m7-stgname13 r1 (family 365, 296 B, four copies): behaviour: slot 1 of the spark step table. Phase 0: life = 0x40 - (rand & 7), f8 = 0xC4 minus 3 random bits, step = 0, x and z of the source minus 6 random bits each. Later calls: step += 1, life -= 1, f8 += 3, fA -= 0xC + 3 random bits (toward -X), fC -= 0xC + 3 random bits (rises), fE += 0x10 + 3 random bits (toward +Z); at life == 0 the phase goes back to 0. Same four files. |
| `st0a 0x80108EB8`, `st0b 0x8010A834`, `st0d 0x80108FEC`, `st17 0x80102598` | `Stg_spark_step_rise_drift_x_z` (was st0a `func_80108EB8`, st0b `func_8010A834`, st0d `func_80108FEC`, st17 `func_80102598`; renamed by m7-stgapply4 r1) | func | m7-stgname13 r1 (family 366, 296 B, four copies): behaviour: slot 2 of the spark step table, the mirror of slot 1 on X: phase 0 starts at source x **plus** 6 random bits (z minus 6 bits), and later calls do fA += 0xC + 3 random bits (toward +X); f8, fC (rises) and fE (toward +Z) as slot 1; at life == 0 the phase goes back to 0. Same four files. |
| `st0a 0x80108FE0`, `st0b 0x8010A95C`, `st0d 0x80109114`, `st17 0x801026C0` | `Stg_spark_step_rise` (was st0a `func_80108FE0`, st0b `func_8010A95C`, st0d `func_80109114`, st17 `func_801026C0`; renamed by m7-stgapply4 r1) | func | m7-stgname13 r1 (family 377, 240 B, four copies): behaviour: slot 3 of the spark step table: slot 0 without the Z drift. Phase 0 as slot 0; later calls: step += 2, life -= 1, f8 += 2, fC -= 8 + (rand & 7) (rises straight up); at life == 0 the phase goes back to 0. Same four files. |
| `st0a 0x801090D0`, `st0b 0x8010AA4C`, `st0d 0x80109204`, `st17 0x801027B0` | `Stg_spark_step_slow_rise` (was st0a `func_801090D0`, st0b `func_8010AA4C`, st0d `func_80109204`, st17 `func_801027B0`; renamed by m7-stgapply4 r1) | func | m7-stgname13 r1 (family 369, 288 B, four copies): behaviour: slot 4 of the spark step table, three phases. Phase 0: life = 0x40 - (rand & 3), f8 = 7 minus 1 random bit, step = 0, the source position minus 2 random bits on each axis. Phase 1: step += 1, life -= 1, fC -= 1 (rises one unit a frame); at life == 0 the phase becomes 2 when the block word at +0xC (the tick `Stg_spark_groups_step_six_always` counts) is `>= 0x12D`, else 0 (restart). Phase 2 does nothing, so the spark stays spent. Same four files. |
| `st0a 0x8010A5B0`, `st0c 0x80107530`, `st10 0x80107254`, `st11 0x80105E6C` | `Stg_launch_from_second_point` (was st0a `func_8010A5B0`, st0c `func_80107530`, st10 `func_80107254`, st11 `func_80105E6C`; renamed by m7-stgapply13 r1, all 4 copies of the masked-hash family in one commit) | func | m7-stgname13 r1 (family 371, 272 B, four copies): behaviour: slot 6 of the turning actor's f09 table (st0a `D_801161A0`, after `Stg_turning_actor_recoil` at slot 5), the slot `Stg_turning_actor_update` takes when the life runs out (its st0c comment). When func_80031618 gives an effect record: kind 5, f2 0x80, f3 0x40, f38 = the second point f180[1], and func_80047148(rec, &f180). Always: func_80052528, f00 = 1, f02 = 0, f03 = 1, f04 = 1, the words +0x08 and +0x0C cleared, pos = the third point f180[2], f1C/f20/f24 = f180[1] x/y/z << 16, then func_8002FEA4(rec, -0x300, -0x400, 0). The sibling of `Stg_launch_from_third_point` (m7-stgfn2), which spawns at f180[2] and launches only when f03 == 0. Files: st0a `woods_boss.c`, st0c `turning_and_leashed_actors.c`, st10 `npcs_and_shooters.c`, st11 `npcs_and_shooters.c`. |
| `st0a 0x8011092C`, `st0b 0x8011010C`, `st17 0x8011134C`, `st19 0x8010A78C` | `Stg_unit_dir_to_player` (was st0a `func_8011092C`, st0b `func_8011010C`, st17 `func_8011134C`, st19 `func_8010A78C`; renamed by m7-stgapply13 r1, all 4 copies of the masked-hash family in one commit) | func | m7-stgname13 r1 (family 380, 224 B, four copies): behaviour: writes to `out` the VectorNormalS unit vector of (player pos - rec pos) (`D_800B51B0`); when any component of the difference is outside -0x687E..0x687E (`(u32)(d + 0x687E) > 0xD0FC`), all three are shifted right by 2 first. Returns `out`. In st0a it is called by slot 1 of the homing orb's f08 table (`D_80116410`) and by the orb's per-frame handler. Files: st0a `shots_and_particles.c`, st0b `effects_and_shots.c`, st17 `point_actors_shots.c`, st19 `proximity_actor_shots.c`. |
| `st0a 0x80109448`, `st0c 0x801063C8`, `st10 0x801060EC`, `st11 0x80104D04` | `Stg_turning_actor_run` (was st0a `func_80109448`, st0c `func_801063C8`, st10 `func_801060EC`, st11 `func_80104D04`; renamed by m7-stgapply4 r1) | func | m7-stgname13 r1 (family 390, 176 B, four copies): behaviour: the turning actor's object handler (st0a `D_80114694`, one entry). It saves pos, fix and rot into pos2, fix2 and rot2, sets f15E = 0x4210, runs the three-entry state table by f08 (st0c `D_8010D674`: `Stg_turning_actor_init`, `Stg_turning_actor_update`, `func_801068D8`; st0a `D_80116194`) and clears the word +0x2F0. Files: st0a `woods_boss.c`, st0c `turning_and_leashed_actors.c`, st10 `npcs_and_shooters.c`, st11 `npcs_and_shooters.c`. |
| `st0a 0x80108630`, `st0b 0x80109FAC`, `st0d 0x80108764`, `st17 0x80101D10`; `st17 0x80105D04` | `Stg_spark_class_run`; `St17_effect_rows_run` (st17's second copy) (was st0a `func_80108630`, st0b `func_80109FAC`, st0d `func_80108764`, st17 `func_80101D10`, st17 `func_80105D04`; renamed by m7-stgapply4fix r1) | func | m7-stgname13 r1 (family 332, 60 B, five copies, two in st17): behaviour: the object handler of the spark class (st0a `D_80114690`, st0b `0x80119054`, st17 `0x8011A774`; one-entry object tables): calls the class table by f03 (st0a `D_80116144`, st0b `D_8011B3A8`, st17 `D_8011AF14`: slot 0 `Stg_spark_groups_step_by_health`, 1 `Stg_spark_groups_step_six`, 2 `Stg_spark_groups_step`, 3 `Stg_spark_groups_step_six_always`) with the record and its block at +0x88. st17's second copy (object table entry `0x8011A7C8`) runs `D_8011B4FC` instead, the st17 effect-row table (`St17_step_selected_effect_rows`, the `St17_step_kind_1_effect_rows` / `_kind_2_` proposals), so it gets its own name. Files: st0a `roaming_npcs.c`, st0b `scene_and_near_actors.c`, st0d `near_actors_and_awards.c`, st17 `flyby_actors.c` and `glow_sparks.c`. |

### m7-stgpair10 r1: proposals for stage families of 2 or 3 copies (ruling 21: no code change)

| Members (overlay:function; "(row)" = has a row) | Size (one copy) | Rows |
|---|---|---|
| `st0a:func_80102460`, `st0c:func_80102370` (row), `st11:func_80100CAC` | 504 B (68 B before the jump table) | rows for the members marked (row) only |

### m7-stgname14 r1: proposals for stage families of 4 or more copies (ruling 21 still in force)

| Address | Name | Kind | Source |
|---|---|---|---|
| `st0a 0x8010FA88`, `st17 0x801091EC`, `st17 0x8010976C`, `st19 0x80116088`, `st1a 0x801165FC` | `Stg_step_model_row_script_pair_2A_40`; st17 `0x801091EC` `Stg_step_model_row_script_pair_2A_40_a`, `0x8010976C` `Stg_step_model_row_script_pair_2A_40_b` (was `func_`) | func | Applied by m7-stgapply37 r1 (ruling 23; the m7-stgname14 r1 proposal, all five copies in one commit): st17's two copies take the suffix by address order (`_a` is called by `func_80108A28`, `_b` by `St17_group_0B_step_scene_scripts`). m7-stgname14 r1 (family 292, 328 B, five copies, two in st17): behaviour: the step lane3's m7-stgpair6 rows call `Stg_step_model_row_script_pair_7E` (st0d `func_8010288C`), with other delta scales: each call steps the two byte-script cursors of its sub-record (script f04 with index fE, script f08 with index f11): when the next byte is 0x7E the index holds, when it is 0x7F the index goes to 0, else it advances by 1; the byte at the index goes to fC (fF), and when it differs from the last one fD (f10), `func_8002D320` (main: offsets a model row pair) runs on the record's model f88 for rows 0x110010 (0x130012) with the delta `func_8002D404(byte, 0x2A, 0x40, 6)`; fD (f10) then takes the byte. The suffix names the two scales that set this family apart (lane3's `_7E` family uses 0x2A, 0x33, 6). st17's two copies need distinct names per unit (a suffix per caller) if they are ever renamed. Files: st0a `shots_and_particles.c`, st17 `multi_phase_actor.c` and `orbit_actor.c`, st19 `group_actors.c`, st1a `actor_chaser.c`. |
| `st0a 0x801091F0`, `st0b 0x8010AB6C`, `st0d 0x80109324`, `st17 0x801028D0`, `st17 0x80106848` | `Stg_spark_write_sprite_packet`; st17 `0x801028D0` `Stg_spark_write_sprite_packet_AF38`, `0x80106848` `Stg_spark_write_sprite_packet_B524` (was `func_`) | func | Applied by m7-stgapply37 r1 (ruling 23; the m7-stgname14 r1 proposal, all five copies in one commit): st17's two copies take the suffix of their writer table (slot 0 of `D_8011AF38` and of `D_8011B524`); st0b's comment no longer says it keeps its address name. m7-stgname14 r1 (family 315, 164 B, five copies, two in st17; the naming-log rows that named their `spark` parameters are local names only): behaviour: slot 0 of the spark packet writer table (st0a `D_80116168`, which `Stg_spark_entry_step_and_draw` indexes by spark byte 0xB): packet = `func_8002D464()` (main's proposed `Effect_take_prim28`); word 1 = colour - step * 0x10101, word 2 = fA (low halfword) \| fC << 16, word 4 = fE, word 6 = (u16)f8, word 8 = 8, and the constant texture words 3 = 0x3D480040, 5 = 0x4E005F, 7 = 0x1F40, 9 = 0x1F5F. Files: st0a `woods_boss.c`, st0b `effects_and_shots.c`, st0d `near_actors_and_awards.c`, st17 `spark_groups.c` and `glow_sparks.c`. |
| `st0a 0x80109294`, `st0b 0x8010AC10`, `st0d 0x801093C8`, `st17 0x80102974`, `st17 0x801068EC`, `st17 0x80106AA0` | `Stg_spark_write_aged_sprite_packet`; st17 `0x80102974` `Stg_spark_write_aged_sprite_packet_AF38`, `0x801068EC` `Stg_spark_write_aged_sprite_packet_B524_slot1`, `0x80106AA0` `Stg_spark_write_aged_sprite_packet_B524_slot3` (was `func_`) | func | Applied by m7-stgapply37 r1 (ruling 23; the m7-stgname14 r1 proposal, all six copies in one commit, with st17's three functests and their registry names): st17's copies take the suffix of their writer table (slot 1 of `D_8011AF38`; slots 1 and 3 of `D_8011B524`, whose slot 2 is `St17_spark_write_aged_sprite_packet_early`). m7-stgname14 r1 (family 224, 208 B, six copies, three in st17): behaviour: slot 1 of the packet writer table: as the family 315 row, with the texture base t = the byte table (st0a `D_80116174`)[(s16)life >> 2] in the low byte of words 3 (t \| 0x3D480000), 5 ((t + 0x1F) \| 0x4E0000), 7 (t \| 0x1F00) and 9 ((t + 0x1F) \| 0x1F00): the sprite's image follows the spark's life. Files: st0a `woods_boss.c`, st0b `effects_and_shots.c`, st0d `near_actors_and_awards.c`, st17 `spark_groups.c` and `glow_sparks.c` (two copies). |
| `st0a 0x80109364`, `st0b 0x8010ACE0`, `st0d 0x80109498`, `st17 0x80102A44` | `Stg_spark_write_aged_sprite_packet_early` (was st0a `func_80109364`, st0b `func_8010ACE0`, st0d `func_80109498`, st17 `func_80102A44`; renamed by m7-stgapply4 r1) | func | m7-stgname14 r1 (family 378, 228 B, four copies, one per unit): behaviour: slot 2 of the packet writer table: nothing unless the spark's phase byte < 2 (unsigned); then the family 224 packet with word 5 = (t + 0x1F) \| 0x2E0000 instead of 0x4E0000. st0a's comment keeps the address name because the primitive's identity is unknown; this row names it by what it writes only. Files: st0a `woods_boss.c`, st0b `effects_and_shots.c`, st0d `near_actors_and_awards.c`, st17 `spark_groups.c`. |

### m7-stgapply22 r1: new stage families of 2 or 3 copies, proposed and applied (ruling 23, live claims only)

| Address | Name | Kind | Source |
|---|---|---|---|
| `st0a 0x8010387C` | `St0a_step_woods_partner_mode` | func | named by m7-stgapply22 r1 (ruling 23): the other copy (112 B, 2 copies under the family tool's relocation mask, one unit) of `St0a_step_woods_scene_actor_mode` (`0x80103028`, entry 2), named in its style: entry 3 of `D_80115938`; runs `D_80115960[f08]`(rec, owner_bytes, counters) (`Stg_step_woods_partner_climb`, `_turn_away`, `_descent` at 1..3), then `func_8002C8CC`(rec, 0x28, 0x200, 0) (the shadow) when counters[1] is nonzero. |

### m7-extfam1 r1: the family name on the unnamed copies `tools/families.py --extent` finds

| Address | Name | Kind | Evidence |
|---|---|---|---|
| `st0a 0x80100530`, `st1a 0x8010098C`, `st1e 0x8010029C` | `Stg_area_row_handler_run` (was `func_80100530`, `func_8010098C`, `func_8010029C`) | func (family) | m7-extfam1 r1: same masked body as the named copies st07, st09, st0b, st0d, st0e, st14, st15, st16, st17, st18, st19, st1c, st1d (`tools/families.py --extent`). Calls the area row's handler: the table of the D_800C1B62 row, indexed by the signed entry byte D_800C1B61, with the record D_800989F8. |

### m7-stgapply41 r1: single-copy st00-st0f names with no earlier proposal (item 3, 2026-11-24)

| Old | New | Kind | Source |
|---|---|---|---|
| `st0a:func_8010E95C` | `St0a_woods_boss_pick_next_attack` | func | m7-stgapply41 r1 (108 B, `woods_boss.c`). Called only by `Stg_woods_boss_choose_attack` and `Stg_woods_boss_step_circle` (entries 0 and 6 of the woods boss action table `D_80116218`), which store its result in f0D: 4 (`Stg_woods_boss_step_spread_attack`) or 3 (`func_8010D2F4`, proposed `Stg_woods_boss_step_single_attack`) by the low nibble of +0x442 (threshold 6 while the player holds the boss, else 9). Its formlint NEEDED reread of `pl->fC0` got its comment here. |

### m7-stgapply44 r1: single-copy st00-st0f renames (retried reverts, pool rows, 2026-11-24)

| Old | New | Kind | Source |
|---|---|---|---|
| `st0a:func_8010F0F4` | `St0a_update_timed_scene_actor` | func | m7-stgapply44 r1 (252 B, `woods_boss.c`); first applied by m7-stgapply41 r1 (8c01cc93e0) and reverted for lane6's branch clash in `38a1ffcb79` (m7-stgapply37 r1, merged to master since in 6041650616). The class handler (`D_801146A4`): saves pos/fix/rot, runs `D_801162B0[f03]` (state 0 `Stg_step_timed_scene_actor`, state 1 `Stg_step_scene_actor_reply`) with the scene record and the timer sub-record at +0x480, runs `Stg_step_model_row_script_pair_2A_40` on that sub-record, then the animation change or tick. The m7-sweep90 comment kept `func_` because the states' job was not known; both states are named since. |

### m7-stgapply59 r1: 4+-copy stage families applied (ruling 23, live claims only)

| Address | Name | Kind | Source |
|---|---|---|---|
| `st0a 0x8010818C`, `st1b 0x80105E94`; `st0a 0x8010FCB8`, `st1a 0x8011F4DC`, `st1d 0x8010F918`; `st05 0x8010B814` | `Stg_npc_rise_away_run`; `Stg_sprite_drop_run`; `St05_scene_cue_actor_run` (were `func_`) | func | Applied by m7-stgapply59 r1 (family 13, 156 B, the last six of its 21 copies, one commit): the m7-stgname8 r1 names by the table each copy runs (the m7-stgapply55fix r1 row above), and a new name for the st05 copy, which that review left without one. Every copy copies pos, fix and rot to pos2, fix2 and rot2, then calls slot f08 of its own table. st05 `0x8010B814` is slot 3 of the kind table `D_8012D8C4`; its table `D_80130AF0` has three modes: `St05_play_anim_C_on_ground_once`, `St05_step_actor_animation_pair`, and `0x8010BAD0` (the `St05_step_actor_cue_scene_3_then_free` proposal: sets `D_800C4C4F`, Scene_work byte 7, to 3, then frees the record). The next words (slot 3, `St05_init_offset_actor`) belong to another table: that init sets f08 = 1, which here would be the animation pair. So the copy is named for the scene cue its last mode gives. |

### m7-stgapply55 r1: 4+-copy stage families applied (ruling 23, live claims only)

| Address | Name | Kind | Source |
|---|---|---|---|
| `st0a 0x80108794`, `st0b 0x8010A110`, `st0d 0x801088C8`, `st17 0x80101E74` | `Stg_spark_groups_step_six` (was `func_`) | func | m7-stgapply55 r1 (family 357, 452 B, four copies, `tools/families.py --extent`): the m7-stgpair6 r1 proposal (rows above, three copies) applied to every copy; the fourth, st17 `0x80101E74`, is slot 1 of st17's spark class table `D_8011AF14` (slot 2 `func_80102038`, beside `Stg_spark_groups_step_six_always` at 0x801021F4), as the others are slot 1 of st0a `D_80116144`, st0b `D_8011B3A8` and st0d `D_8010E490`. Behaviour (m7-stgpair6 r1): six spark groups (kind 1 for 0..2, kind 2 for 3..5), each switched by one bit of the record bytes +0xC/+0xD; an on group steps and draws its entries (`Stg_spark_entry_step_and_draw`) and raises its count to 0x40; an off group with a count of 8 or more resets it to 7 and clears its eight entries. |
| `st0a 0x8010818C`, `st1b 0x80105E94`; `st0a 0x8010FCB8`, `st1a 0x8011F4DC`, `st1d 0x8010F918`; `st05 0x8010B814` | `Stg_npc_rise_away_run`; `Stg_sprite_drop_run`; `St05_scene_cue_actor_run` | func | Applied by m7-stgapply59 r1 (all six copies in one commit; the st05 name is new, from its table: the section `m7-stgapply59 r1` below). Earlier: proposed (not applied) by m7-stgapply55 r1, taken back by m7-stgapply55fix r1 (review finding 1: a family goes in whole or not at all, and st05 `func_8010B814` has no honest name yet, so all six remaining copies of family 13 (156 B, 21 copies, `tools/families.py --extent`) keep their address names). The m7-stgname8 r1 names, by the table each copy runs: st0a `D_80116130` and st1b `D_8010E708` (slots `Stg_npc_rise_away_init` / `_step`), st0a `D_801163EC`, st1a `D_80133078`, st1d `D_80114EFC` (slot 0 `Stg_sprite_drop_init`). Behaviour: copies pos, fix and rot to pos2, fix2 and rot2, then runs state f08 of that table. st05 `0x8010B814` runs table `D_80130AF0`, a mode of an object whose kind is not known: apply the family once that copy has a name from its table's handlers. |

### m7-stgapply58 r1: single-copy st00-st0f renames (2026-11-24)

| Old | New | Kind | Source |
|---|---|---|---|
| `st0a:func_8010D2F4` | `Stg_woods_boss_step_single_attack` | func | m7-stgapply58 r1: the m7-stgsingle1 r1 proposal applied (its row above; 972 B, `woods_boss.c`). Entry 3 of the woods boss action table `D_80116218` (between `Stg_woods_boss_step_orbit` and `Stg_woods_boss_step_spread_attack`): it turns toward the player, asks `func_80031418` for one attack record in state 3 (the spread attack's variant asks `func_80031518` four times), waits on the record's signal and the f4 countdown with sounds 0xF7 / 0xF8, and calls `St0a_shift_woods_model_parts`. The formlint findings that deferred it (`frames_left` width, a cast) are gone at BASE. |
| `st0a:func_8010EBE8` | `St0a_woods_boss_damage_take` | func | m7-stgapply58 r1: the m7-stgsingle23 r1 proposal applied (its row above; 424 B, `woods_boss.c`). Called by `Stg_woods_boss_step` while mask 4 of f0 is set (the six-hit-row `St0a_apply_woods_boss_damage` runs under mask 0x1000): takes the single hit (low 24 bits of word 0x454) off f6E, holds f6E at 1 unless `Player_disable_hits_if_alive()` lets the hit defeat it (f09 = 8, `Stg_woods_boss_step_defeat`), builds the stun count 0x44A against byte 9 of the kind entry and flashes the brightness entries. It waited only on ruling 21. |
| `st0a:func_8010E584` | `St0a_woods_boss_set_anim_A` | func | m7-stgapply58 r1: the m7-stgsingle23 r1 proposal applied (its row above; 12 B, `woods_boss.c`). `D_80116218[9]`: sets fAC = 0xA. |

### m7-stgapply61 r1: single-copy st00-st0f renames (2026-11-24)

| Old | New | Kind | Source |
|---|---|---|---|
| `st0a:func_8010CB1C` | `St0a_woods_boss_release` | func | m7-stgapply61 r1: the m7-stgsingle23 r1 proposal applied (its row above; 152 B, `woods_boss.c`). Mode 2 of `D_80116208` (`St0a_woods_boss_init` is mode 0; `St0a_woods_boss_obj_call` runs it): sets byte +0xA of both child records to 2, gives both parts back to the `func_800318D8` pool and the record itself (`Pool_defer_class40_free`). |

### m7-stgapply66 r1: 4+-copy stage families applied (ruling 23, live claims only)

| Address | Name | Kind | Source |
|---|---|---|---|
| `st0a 0x80108958`, `st0b 0x8010A2D4`, `st0d 0x80108A8C`, `st17 0x80102038` | `Stg_spark_groups_step` (were `func_`) | func | Applied by m7-stgapply67 r1 (family 358, 444 B, four copies, `tools/families.py --min-copies 4 --extent` at 5b13ea35e8): m7-stgpair6 r1's proposal (rows above, three copies) applied to every copy. Each copy is slot 2 of its stage's spark class table (st0a `D_80116144[2]`, st0b `D_8011B3A8[2]`, st0d `D_8010E490[2]`, st17 `D_8011AF14[2]`, from the data), whose slot 1 is `Stg_spark_groups_step_six` in all four (m7-stgapply55 r1). m7-stgsingle24 r1's st17 `St17_rowtab_step_flagged_rows` superseded: it describes the same step in st17's row-table terms, and the copy is the same function as the other three (decision in `docs/naming-log.md`, "m7-stgapply67 r1"). |

### m7-promo2 r1: two more overlay copies of main `Scene_run_takeoff_handler` (item 3; the user 2026-11-24 10:30 copy rule, "Rules")

| Address | Name | Kind | Source |
|---|---|---|---|
| `st0a 0x80108958`, `st0b 0x8010A2D4`, `st0d 0x80108A8C`, `st17 0x80102038` | `Stg_spark_groups_step` (were `func_`) | func | Applied by m7-stgapply67 r1 (family 358, 444 B, four copies, `tools/families.py --min-copies 4 --extent` at 5b13ea35e8): m7-stgpair6 r1's proposal (rows above, three copies) applied to every copy. Each copy is slot 2 of its stage's spark class table (st0a `D_80116144[2]`, st0b `D_8011B3A8[2]`, st0d `D_8010E490[2]`, st17 `D_8011AF14[2]`, from the data), whose slot 1 is `Stg_spark_groups_step_six` in all four (m7-stgapply55 r1). m7-stgsingle24 r1's st17 `St17_rowtab_step_flagged_rows` superseded: it describes the same step in st17's row-table terms, and the copy is the same function as the other three (decision in `docs/naming-log.md`, "m7-stgapply67 r1"). |

## m7-stgapply74fix r1: group 9

| Symbol | Name | Kind | Source |
|---|---|---|---|
| `st0a:func_80100824` | `Stg_dispatch_f04` | func | behaviour: Calls this record's f04-indexed table entry with the record. Per-copy source comment identifies its own tables/callees; suffixes follow address order within the overlay. |
| `st0a:func_80101178` | `Stg_dispatch_f04_b` | func | behaviour: Calls this record's f04-indexed table entry with the record. Per-copy source comment identifies its own tables/callees; suffixes follow address order within the overlay. |

## m7-stgapply74fix r1: group 446

| Symbol | Name | Kind | Source |
|---|---|---|---|
| `st0a:func_80108624` | `Stg_set_f89_low6` | func | behaviour: Stores the low six bits of value in f89. Per-copy source comment identifies its own tables/callees; suffixes follow address order within the overlay. |

### m7-stgapply77 r1: subtype dispatch family

| Address | Name | Kind | Source |
| --- | --- | --- | --- |
| `st0a 0x8011422C` | `Stg_dispatch_subtype` (was `func_8011422C`) | func | m7-solsw88 r1 subtype-dispatch proposal; this copy selects `D_80116594[f03]`. |

## m7-stgfam5plus5 r1: st0a individually evidenced wrappers

| Address | Name | Kind | Source |
|---|---|---|---|
| `st0a 0x801043B8` | `St0a_defer_record_3C0_free_43B8` (was `func_801043B8`) | func | Applied by m7-stgfam5plus5 r1. New individual census name: sole direct callee `func_80031824`; releases its record to that pool, no constant arguments. Address suffix distinguishes this unit's wrappers. Callee semantics in `src/main/pool_bearing.c`. |
| `st0a 0x80109958` | `St0a_defer_record_3C0_free_9958` (was `func_80109958`) | func | Applied by m7-stgfam5plus5 r1. New individual census name: sole direct callee `func_80031824`; releases its record to that pool, no constant arguments. Address suffix distinguishes this unit's wrappers. Callee semantics in `src/main/pool_bearing.c`. |
| `st0a 0x8010AEE4` | `St0a_defer_record_3C0_free_AEE4` (was `func_8010AEE4`) | func | Applied by m7-stgfam5plus5 r1. New individual census name: sole direct callee `func_80031824`; releases its record to that pool, no constant arguments. Address suffix distinguishes this unit's wrappers. Callee semantics in `src/main/pool_bearing.c`. |
| `st0a 0x80113A48` | `St0a_defer_record_48_free_3A48` (was `func_80113A48`) | func | Applied by m7-stgfam5plus5 r1. New individual census name: sole direct callee `func_80031988`; releases its record to that pool, no constant arguments. Address suffix distinguishes this unit's wrappers. Callee semantics in `src/main/pool_bearing.c`. |
| `st0a 0x8010F0D4` | `St0a_release_woods_boss_F0D4` (was `func_8010F0D4`) | func | Applied by m7-stgfam5plus5 r1. New individual name, sole direct callee `St0a_woods_boss_release`; no constant arguments. Verified behaviour in the named direct callee and its definition. |

### m7-namepass1 r1

| Address | Name | Kind | Source |
|---|---|---|---|
| `st0a 0x80113A68` | `Stg_dispatch_fading_particle_state` (was `func_80113A68`) | func | Behaviour (m7-namepass1 r1). The linked `D_80116574` table selects the handler by `f08`. The handlers initialize the particle, fade it and defer release. |
| `st0a 0x801072E0` | `Stg_near_stand_anim` (was `func_801072E0`) | func | Behaviour (m7-namepass1 r1). Near-actor stand and idle handlers store the result in fAC. Returns animation index 1 for low-byte kind 0x11 and 0 otherwise. All 13 in-scope copies have the same 16 linked bytes. |

### m7-namepass4 r1

| Address | Name | Kind | Source |
|---|---|---|---|
| `st0a 0x8010CBB4` | `St0a_idle_woods_boss_3` (was `func_8010CBB4`) | func | Behaviour: Slot 3 of the woods boss table D_80116208 returns without updating the record. |
| `st0a 0x80100DD0` | `St0a_idle_placement_cue_0` (was `func_80100DD0`) | func | Behaviour: The placement cue table D_80115470 uses this empty callback in row 0. |
| `st0a 0x80100DD8` | `St0a_idle_placement_cue_1` (was `func_80100DD8`) | func | Behaviour: The placement cue table D_80115470 uses this empty callback in row 1. |
| `st0a 0x80100DE0` | `St0a_idle_placement_cue_2` (was `func_80100DE0`) | func | Behaviour: The placement cue table D_80115470 uses this empty callback in row 2. |
| `st0a 0x80100EE0` | `St0a_idle_placement_cue_6` (was `func_80100EE0`) | func | Behaviour: The placement cue table D_80115470 uses this empty callback in row 6. |
| `st0a 0x80100EE8` | `St0a_idle_placement_cue_7` (was `func_80100EE8`) | func | Behaviour: The placement cue table D_80115470 uses this empty callback in row 7. |
| `st0a 0x80100584` | `St0a_idle_area_row_0` (was `func_80100584`) | func | Behaviour: Stg_area_row_handler_run selects row 0 in D_80114B08. Its first entry in D_80114ADC leaves the area record untouched. |
| `st0a 0x801006D4` | `St0a_idle_area_row_2` (was `func_801006D4`) | func | Behaviour: Stg_area_row_handler_run selects row 2 in D_80114B08. Its first entry in D_80114AE4 leaves the area record untouched. |
| `st0a 0x801006DC` | `St0a_idle_area_row_3` (was `func_801006DC`) | func | Behaviour: Stg_area_row_handler_run selects row 3 in D_80114B08. Its first entry in D_80114AE8 leaves the area record untouched. |
| `st0a 0x801006E4` | `St0a_idle_area_row_4` (was `func_801006E4`) | func | Behaviour: Stg_area_row_handler_run selects row 4 in D_80114B08. Its first entry in D_80114AEC leaves the area record untouched. |
| `st0a 0x801006EC` | `St0a_idle_area_row_5` (was `func_801006EC`) | func | Behaviour: Stg_area_row_handler_run selects row 5 in D_80114B08. Its first entry in D_80114AF0 leaves the area record untouched. |

### m7-namepass12 r1

| Address | Name | Kind | Source |
|---|---|---|---|
| `st0a 0x80116130` | `St0a_npc_rise_away_handlers` (was `D_80116130`) | data | `Stg_npc_rise_away_run` at `src/ovl/st0a/roaming_npcs.c:617`. The f08 selector dispatches the actor. Named slots include [0] Stg_npc_rise_away_init, [1] Stg_npc_rise_away_step. Mirrors `Stg_npc_rise_away_handlers` (family). |
| `st0a 0x801161D8` | `St0a_leash_obj_handlers` (was `D_801161D8`) | data | `Stg_leash_obj_run` at `src/ovl/st0a/woods_boss.c:1813`. The f08 selector dispatches the actor. Named slots include [0] Stg_leash_obj_init, [1] Stg_leash_obj_wander, [2] Stg_leash_obj_release, [3] Stg_leash_obj_return_home. Mirrors `Stg_leash_obj_handlers` (family). |
| `st0a 0x80116530` | `St0a_throwable_handlers` (was `D_80116530`) | data | `Stg_throwable_run` at `src/ovl/st0a/shots_and_particles.c:1420`. The f08 selector dispatches the actor. Named slots include [0] Stg_throwable_launch, [1] Stg_throwable_fly, [2] Stg_throwable_break, [3] Stg_step_launched_object_blink_out. Mirrors `Stg_throwable_handlers` (family). |
| `st0a 0x8011656C` | `St0a_aimed_shot_handlers` (was `D_8011656C`) | data | `Stg_dispatch_and_queue_contact` at `src/ovl/st0a/shots_and_particles.c:2142`. The f08 selector dispatches the actor. Named slots include [0] Stg_shot_init, [1] Stg_update_aimed_shot. Mirrors `Stg_aimed_shot_handlers` (family). |
| `st0a 0x80115EF0` | `St0a_near_actor_handlers` (was `D_80115EF0`) | data | `Stg_near_actor_run` at `src/ovl/st0a/near_actors.c:1043`. The f08 selector dispatches the actor. Named slots include [0] Stg_near_actor_init, [1] Stg_near_actor_step, [2] Stg_near_actor_release. Mirrors `Stg_near_actor_handlers` (family). |
| `st0a 0x80115EFC` | `St0a_near_actor_mode_handlers` (was `D_80115EFC`) | data | `Stg_near_actor_step` at `src/ovl/st0a/near_actors.c:1158`. The f09 selector dispatches the actor. Named slots include [0] Stg_idle_run, [1] Stg_near_mode1_run, [2] Stg_near_mode2_run, [3] Stg_wander_run. Mirrors `Stg_near_actor_mode_handlers` (family). |
| `st0a 0x80115F20` | `St0a_idle_state_handlers` (was `D_80115F20`) | data | `Stg_idle_run` at `src/ovl/st0a/near_actors.c:1190`. The state selector dispatches the actor. Named slots include [0] Stg_idle_wait_start, [1] Stg_idle_wait, [2] Stg_idle_action_end, [3] Stg_idle_anim_wait. Mirrors `Stg_idle_state_handlers` (family). |
| `st0a 0x80115F70` | `St0a_near_mode1_state_handlers` (was `D_80115F70`) | data | `Stg_near_mode1_run` at `src/ovl/st0a/near_actors.c:1253`. The state selector dispatches the actor. Named slots include [0] Stg_near_mode1_begin, [1] Stg_near_mode1_pick, [2] Stg_near_mode1_walk, [3] Stg_near_mode1_wait. Mirrors `Stg_near_mode1_state_handlers` (family). |
| `st0a 0x801160D4` | `St0a_near_mode4_step_handlers` (was `D_801160D4`) | data | `Stg_near_mode4_run` at `src/ovl/st0a/near_actors.c:1915`. The sub.cnt selector dispatches the actor. Named slots include [0] Stg_near_mode4_face_begin, [1] Stg_near_mode4_face_track, [2] Stg_near_mode4_face_anim_wait, [3] Stg_near_mode4_face_end. Mirrors `Stg_near_mode4_step_handlers` (family). |
| `st0a 0x801160E4` | `St0a_near_mode5_step_handlers` (was `D_801160E4`) | data | `Stg_near_mode5_run` at `src/ovl/st0a/near_actors.c:2053`. The sub.cnt selector dispatches the actor. Named slots include [0] Stg_near_mode5_face_begin, [1] Stg_near_mode5_face_track, [2] Stg_near_mode5_face_end. Mirrors `Stg_near_mode5_step_handlers` (family). |
| `st0a 0x801160F0` | `St0a_near_mode6_step_handlers` (was `D_801160F0`) | data | `Stg_near_mode6_run` at `src/ovl/st0a/near_actors.c:2134`. The sub.cnt selector dispatches the actor. Named slots include [0] Stg_near_mode6_begin, [1] Stg_near_mode4_face_track, [2] Stg_near_mode4_face_anim_wait, [3] Stg_near_mode4_face_end. Mirrors `Stg_near_mode6_step_handlers` (family). |
| `st0a 0x8011611C` | `St0a_near_mode8_step_handlers` (was `D_8011611C`) | data | `Stg_near_mode8_run` at `src/ovl/st0a/near_actors.c:2321`. The sub.cnt selector dispatches the actor. Named slots include [0] Stg_near_mode8_face_begin, [1] Stg_near_mode8_face_track, [2] Stg_near_mode8_face_end. Mirrors `Stg_near_mode8_step_handlers` (family). |
| `st0a 0x80116128` | `St0a_actor_slot_handlers` (was `D_80116128`) | data | `Stg_actor_slot_run` at `src/ovl/st0a/near_actors.c:2554`. The f03 selector dispatches the actor. Named slots include [0] Stg_roaming_npc_step, [1] Stg_talk_npc_step. Mirrors `Stg_actor_slot_handlers` (family). |
| `st0a 0x801158F4` | `St0a_hopper_handlers` (was `D_801158F4`) | data | `Stg_run_state_clear_f35C` at `src/ovl/st0a/woods_scenes_and_hopper.c:1085`. The f08 selector dispatches the actor. Named slots include [0] Stg_hopper_init, [1] Stg_actor_shadow_step, [2] Stg_actor_shadow_release. Mirrors `Stg_hopper_handlers` (family). |
| `st0a 0x801162B0` | `St0a_timed_scene_actor_subtype_handlers` (was `D_801162B0`) | data | `St0a_update_timed_scene_actor` at `src/ovl/st0a/woods_boss.c:3635`. The f03 selector dispatches to [0] Stg_step_timed_scene_actor, [1] Stg_step_scene_actor_reply. Mirrors `Stg_timed_scene_actor_subtype_handlers` (family). |
| `st0a 0x80116410` | `St0a_homing_orb_handlers` (was `D_80116410`) | data | `St0a_dispatch_homing_orb` at `src/ovl/st0a/shots_and_particles.c:836`. The f08 selector dispatches to [0] Stg_homing_orb_init, [1] Stg_homing_orb_grow, [2] Stg_homing_orb_fly, [3] Stg_homing_orb_fade. Mirrors `Stg_homing_orb_handlers` (family). |
| `st0a 0x80116544` | `St0a_enemy_shot_handlers` (was `D_80116544`) | data | `St0a_dispatch_enemy_shot` at `src/ovl/st0a/shots_and_particles.c:1870`. The f08 selector dispatches to [0] Stg_enemy_shot_init, [1] Stg_enemy_shot_fly_aimed, [2] Stg_enemy_shot_fly_kind1, [3] Stg_enemy_shot_fly_kind2. Mirrors `Stg_enemy_shot_handlers` (family). |
| `st0a 0x80116580` | `St0a_sprite_fx_handlers` (was `D_80116580`) | data | `St0a_dispatch_sprite_fx` at `src/ovl/st0a/shots_and_particles.c:2475`. The f08 selector dispatches to [0] Stg_sprite_fx_init, [1] Stg_sprite_fx_fade_grow, [2] Stg_sprite_fx_brighten, [3] Stg_sprite_fx_fade_shrink. Mirrors `Stg_sprite_fx_handlers` (family). |
| `st0a 0x80115960` | `St0a_woods_partner_mode_handlers` (was `D_80115960`) | data | `St0a_step_woods_partner_mode` at `src/ovl/st0a/near_actors.c:430`. The f08 selector dispatches to [0] Stg_step_woods_actor_turn_entry, [1] Stg_step_woods_partner_climb, [2] Stg_step_woods_partner_turn_away, [3] Stg_step_woods_partner_descent. Mirrors `Stg_woods_partner_mode_handlers` (family). |
| `st0a 0x80115938` | `St0a_woods_scene_actor_subtype_handlers` (was `D_80115938`) | data | `St0a_step_woods_scene_actor` at `src/ovl/st0a/woods_scenes_and_hopper.c:1610`. The f03 selector dispatches to [0] St0a_set_woods_actor_anim_19_wait_scene_5, [1] St0a_set_woods_actor_anim_9_move_on_scene_5, [2] St0a_step_woods_scene_actor_mode, [3] St0a_step_woods_partner_mode. |
| `st0a 0x8011600C` | Proposal only: `St0a_near_mode2_state_handlers` for `D_8011600C` | data | `Stg_near_mode2_run` at `src/ovl/st0a/near_actors.c:1472`; selector `state`. The same identifier occurs in `src/ovl/st03/area_spawns_and_forest_scenes.c`. |
| `st0a 0x80116068` | Proposal only: `St0a_wander_state_handlers` for `D_80116068` | data | `Stg_wander_run` at `src/ovl/st0a/near_actors.c:1685`; selector `state`. The same identifier occurs in `src/ovl/st13/objects_and_actors.c`. |
| `st0a 0x80116108` | Proposal only: `St0a_near_mode7_step_handlers` for `D_80116108` | data | `Stg_near_mode7_run` at `src/ovl/st0a/near_actors.c:2211`; selector `sub.cnt`. The same identifier occurs in `src/ovl/st14/boss_and_lake_group.c`. |

### m7-namepass15 r1

| Address | Name | Kind | Source |
|---|---|---|---|
| `st0a 0x801161E8` | `St0a_ground_height_jitter` (was `D_801161E8`) | data | Family copy (m7-namepass15 r1) of `ground_height_jitter`: one stem per stage-shared role; stem source `Flutter_ground_height_jitter` (docs/naming/st1b.md:430 at BASE); stem choice: one stem; evidence: same role-specific reader `Stg_leash_obj_hover`, identical bytes; overlay data names carry `St<NN>_` (docs/naming.md, line 37). Old row: none. |
| `st0a 0x80115E74` | `St0a_near_walk_speeds` (was `D_80115E74`) | data | Family copy (m7-namepass15 r1) of `near_walk_speeds`: one stem per stage-shared role; stem source `Flutter_near_walk_speeds` (docs/naming/st1b.md:320 at BASE); stem choice: one stem; evidence: same role-specific reader `Stg_near_move_speed`, identical bytes; overlay data names carry `St<NN>_` (docs/naming.md, line 37). Old row: none. |
| `st0a 0x80115F30` | `St0a_idle_wait_delays` (was `D_80115F30`) | data | Family copy (m7-namepass15 r1) of `idle_wait_delays`: one stem per stage-shared role; stem source `Flutter_idle_wait_delays` (docs/naming/st1b.md:301 at BASE); stem choice: one stem; evidence: same role-specific reader `Stg_idle_wait_start`, identical bytes; overlay data names carry `St<NN>_` (docs/naming.md, line 37). Old row: none. |
| `st0a 0x8011600C` | `St0a_near_mode2_state_handlers` (was `D_8011600C`) | data | Family copy (m7-namepass15 r1): one stem per stage-shared role; kept stem `near_mode2_state_handlers` from `St03_near_mode2_state_handlers` (docs/naming/st03.md:631); stem choice: namepass11 st00..st05; evidence: slots. Old row: none (was an address name). |
| `st0a 0x80116108` | `St0a_near_mode7_step_handlers` (was `D_80116108`) | data | Family copy (m7-namepass15 r1): one stem per stage-shared role; kept stem `near_mode7_step_handlers` from `St03_near_mode7_step_handlers` (docs/naming/st03.md:636); stem choice: namepass11 st00..st05; evidence: slots. Old row: none (was an address name). |
| `st0a 0x80116068` | `St0a_wander_state_handlers` (was `D_80116068`) | data | Family copy (m7-namepass15 r1): one stem per stage-shared role; kept stem `wander_state_handlers` from `St03_wander_state_handlers` (docs/naming/st03.md:632); stem choice: namepass11 st00..st05; evidence: slots. Old row: none (was an address name). |
| `st0a 0x80114B08` | `St0a_area_handler_rows` (was `D_80114B08`) | data | Family copy (m7-namepass15 r1): one stem per stage-shared role; kept stem `area_handler_rows` from `St14_area_handler_rows` (docs/naming/st14.md:469); stem choice: one stem; evidence: same role-specific reader `Stg_area_row_handler_run`; contents differ per unit. Old row: none (was an address name). |
| `st0a 0x8011B608` | `St0a_talk_camera_target` (was `D_8011B608`) | data | Family copy (m7-namepass15 r1) of `talk_camera_target`: one stem per stage-shared role; stem source `Flutter_talk_camera_target` (docs/naming/st1b.md:386 at BASE); stem choice: one stem; evidence: same role-specific reader `Stg_talk_npc_wait_select`, identical bytes; overlay data names carry `St<NN>_` (docs/naming.md, line 37). Old row: none. |
| `st0a 0x801163EC` | `St0a_sprite_drop_states` (was `D_801163EC`) | data | Family copy (m7-namepass15 r1): one stem per stage-shared role; kept stem `sprite_drop_states` from `St17_sprite_drop_states` (docs/naming/st17.md:574); stem choice: most units; evidence: slots. Old row: none (was an address name). |
| `st0a 0x80115900` | `St0a_shadow_actor_mode_handlers` (was `St0a_shadow_handlers`) | data | Family copy (m7-namepass15 r1): one stem per stage-shared role; kept stem `shadow_actor_mode_handlers` from `St05_shadow_actor_mode_handlers` (docs/naming/st05.md:1072); stem choice: namepass11 st00..st05; evidence: slots. Old row: docs/naming/st0a.md:65. |

### m7-namepass20 r1

| Address | Name | Kind | Source |
|---|---|---|---|
| `st0a 0x801146A8` | `St0a_pool_20_handler_rows` (was `D_801146A8`) | data | Family copy (m7-namepass20 r1) of stem `pool_20_handler_rows`: the same statement in `Stg_install_kind_handlers` at `src/ovl/st0a/woods_scenes_and_hopper.c:50` reads `St14_pool_20_handler_rows` (st14), `St15_pool_20_handler_rows` (st15) in the other copies; identifier-only. |
| `st0a 0x801147E8` | `St0a_pool_40_handler_rows` (was `D_801147E8`) | data | Family copy (m7-namepass20 r1) of stem `pool_40_handler_rows`: the same statement in `Stg_install_kind_handlers` at `src/ovl/st0a/woods_scenes_and_hopper.c:51` reads `St14_pool_40_handler_rows` (st14), `St15_pool_40_handler_rows` (st15) in the other copies; identifier-only. |
| `st0a 0x80114818` | `St0a_pool_60_handlers` (was `D_80114818`) | data | Family copy (m7-namepass20 r1) of stem `pool_60_handlers`: the same statement in `Stg_install_kind_handlers` at `src/ovl/st0a/woods_scenes_and_hopper.c:52` reads `St14_pool_60_handlers` (st14), `St15_pool_60_handlers` (st15) in the other copies; identifier-only. |
| `st0a 0x801148D8` | `St0a_effect_kind_handlers` (was `D_801148D8`) | data | Family copy (m7-namepass20 r1) of stem `effect_kind_handlers`: the same statement in `Stg_install_kind_handlers` at `src/ovl/st0a/woods_scenes_and_hopper.c:53` reads `St15_effect_kind_handlers` (st15) in the other copies; identifier-only. |
| `st0a 0x80114918` | `St0a_pool_C0_handlers` (was `D_80114918`) | data | Family copy (m7-namepass20 r1) of stem `pool_C0_handlers`: the same statement in `Stg_install_kind_handlers` at `src/ovl/st0a/woods_scenes_and_hopper.c:54` reads `St14_pool_C0_handlers` (st14), `St15_pool_C0_handlers` (st15) in the other copies; identifier-only. |
| `st0a 0x80114950` | `St0a_pool_E0_handlers` (was `D_80114950`) | data | Family copy (m7-namepass20 r1) of stem `pool_E0_handlers`: the same statement in `Stg_install_kind_handlers` at `src/ovl/st0a/woods_scenes_and_hopper.c:55` reads `St14_pool_E0_handlers` (st14), `St15_pool_E0_handlers` (st15) in the other copies; identifier-only. |
| `st0a 0x801149C8` | `St0a_entry_spawn_lists` (was `D_801149C8`) | data | Family copy (m7-namepass20 r1) of stem `entry_spawn_lists`: the same statement in `Stg_entry_setup` at `src/ovl/st0a/woods_scenes_and_hopper.c:91` reads `St15_entry_spawn_lists` (st15), `St18_entry_spawn_lists` (st18), `St19_entry_spawn_lists` (st19) in the other copies; identifier-only. |
| `st0a 0x80115994` | `St0a_near_actor_draw_parameters` (was `D_80115994`) | data | Family copy (m7-namepass20 r1) of stem `near_actor_draw_parameters`: the same statement in `Stg_near_actor_step` at `src/ovl/st0a/near_actors.c:1146` reads `Flutter_near_actor_draw_parameters` (st1b) in the other copies; identifier-only. |
| `st0a 0x80115F9C` | `St0a_near_mode1_action_choices` (was `D_80115F9C`) | data | Family copy (m7-namepass20 r1) of stem `near_mode1_action_choices`: the same statement in `Stg_near_mode1_pick` at `src/ovl/st0a/near_actors.c:1283` reads `Flutter_near_mode1_action_choices` (st1b) in the other copies; identifier-only. |
| `st0a 0x80115FDC` | `St0a_near_mode1_delays` (was `D_80115FDC`) | data | Family copy (m7-namepass20 r1) of stem `near_mode1_delays`: the same statement in `Stg_near_mode1_pick` at `src/ovl/st0a/near_actors.c:1282` reads `Flutter_near_mode1_delays` (st1b) in the other copies; identifier-only. |
| `st0a 0x80115FFC` | `St0a_near_mode1_turn_delays` (was `D_80115FFC`) | data | Family copy (m7-namepass20 r1) of stem `near_mode1_turn_delays`: the same statement in `Stg_near_mode1_pick` at `src/ovl/st0a/near_actors.c:1306` reads `Flutter_near_mode1_turn_delays` (st1b) in the other copies; identifier-only. |
| `st0a 0x80116028` | `St0a_near_mode2_action_choices` (was `D_80116028`) | data | Family copy (m7-namepass20 r1) of stem `near_mode2_action_choices`: the same statement in `Stg_near_mode2_pick` at `src/ovl/st0a/near_actors.c:1516` reads `Flutter_near_mode2_action_choices` (st1b) in the other copies; identifier-only. |
| `st0a 0x80116038` | `St0a_near_mode2_delays` (was `D_80116038`) | data | Family copy (m7-namepass20 r1) of stem `near_mode2_delays`: the same statement in `Stg_near_mode2_pick` at `src/ovl/st0a/near_actors.c:1515` reads `Flutter_near_mode2_delays` (st1b) in the other copies; identifier-only. |
| `st0a 0x801160C4` | `St0a_wander_delays` (was `D_801160C4`) | data | Family copy (m7-namepass20 r1) of stem `wander_delays`: the same statement in `Stg_wander_pick` at `src/ovl/st0a/near_actors.c:1736` reads `Flutter_wander_delays` (st1b) in the other copies; identifier-only. |
| `st0a 0x80116094` | `St0a_wander_kind_2A_action_choices` (was `D_80116094`) | data | Family copy (m7-namepass20 r1) of stem `wander_kind_2A_action_choices`: the same statement in `Stg_wander_pick` at `src/ovl/st0a/near_actors.c:1734` reads `Flutter_wander_kind_2A_action_choices` (st1b) in the other copies; identifier-only. |
| `st0a 0x801160B4` | `St0a_wander_kind_2A_fast_walk_choices` (was `D_801160B4`) | data | Family copy (m7-namepass20 r1) of stem `wander_kind_2A_fast_walk_choices`: the same statement in `Stg_wander_pick` at `src/ovl/st0a/near_actors.c:1735` reads `Flutter_wander_kind_2A_fast_walk_choices` (st1b) in the other copies; identifier-only. |
| `st0a 0x80116084` | `St0a_wander_action_choices` (was `D_80116084`) | data | Family copy (m7-namepass20 r1) of stem `wander_action_choices`: the same statement in `Stg_wander_pick` at `src/ovl/st0a/near_actors.c:1738` reads `Flutter_wander_action_choices` (st1b) in the other copies; identifier-only. |
| `st0a 0x801160A4` | `St0a_wander_fast_walk_choices` (was `D_801160A4`) | data | Family copy (m7-namepass20 r1) of stem `wander_fast_walk_choices`: the same statement in `Stg_wander_pick` at `src/ovl/st0a/near_actors.c:1739` reads `Flutter_wander_fast_walk_choices` (st1b) in the other copies; identifier-only. |

### m7-namepass25 r1

| Address | Name | Kind | Source |
|---|---|---|---|
| `st0a 0x80114A14` | `St0a_entry_scratchpad50_words` (was `D_80114A14`) | data | Family copy (m7-namepass25 r1) of stem `entry_scratchpad50_words`: `Stg_entry_setup` at `src/ovl/st0a/woods_scenes_and_hopper.c:88` copies the entry-indexed word (`D_800C1B61[0]`) to scratchpad 0x50, as `St15_entry_scratchpad50_words` (st15) and `St16_entry_scratchpad50_words` (st16) do in their copies; no stronger meaning claimed; identifier-only. |
| `st0a 0x80116154` | `St0a_spark_motion_handlers` (was `D_80116154`) | data | Family copy (m7-namepass25 r1) of stem `spark_motion_handlers` (`tools/families.py --extent`: the same masked asm, this symbol in the same position): `Stg_spark_entry_step_and_draw` at `src/ovl/st0a/woods_boss.c:418` calls the motion handler this table holds at `f00`; the other copies name it `St17_spark_motion_handlers` (st17); identifier-only. |
| `st0a 0x80116168` | `St0a_spark_packet_writers` (was `D_80116168`) | data | Family copy (m7-namepass25 r1) of stem `spark_packet_writers` (`tools/families.py --extent`: the same masked asm, this symbol in the same position): `Stg_spark_entry_step_and_draw` at `src/ovl/st0a/woods_boss.c:420` calls the packet writer this table holds at `f0B`; the other copies name it `St17_spark_packet_writers` (st17); identifier-only. |

### m7-namepass28 r1

| Address | Name | Kind | Source |
|---|---|---|---|
| `st0a 0x8011499C` | `St0a_entry_backdrop_lists` (was `D_8011499C`) | data | Family copy (m7-namepass28 r1) of stem `entry_backdrop_lists`: `Stg_entry_setup` at `src/ovl/st0a/woods_scenes_and_hopper.c:73` passes the entry's word to `Backdrop_load_layers`, as `St12_`/`St16_`/`St18_`/`St19_`/`St1a_entry_backdrop_lists` do; identifier only |
| `st0a 0x80114AD8` | `St0a_entry_environment_indices` (was `D_80114AD8`) | data | Family copy (m7-namepass28 r1) of stem `entry_environment_indices`: `Stg_entry_setup` at `src/ovl/st0a/woods_scenes_and_hopper.c:93` picks the 8-byte environment block for the entry (`[idx] * 2` words) before `Scene_apply_environment`, the role `St1a_entry_environment_indices` and `St0b_`/`St0d_`/`St0e_`/`St0f_entry_environment_indices` hold; identifier only |
| `st0a 0x80114A40` | `St0a_environment_blocks` (was `D_80114A40`) | data | Family copy (m7-namepass28 r1) of stem `environment_blocks`: first argument of `Scene_apply_environment` in `Stg_entry_setup` at `src/ovl/st0a/woods_scenes_and_hopper.c:93` (8-byte blocks indexed by `St0a_entry_environment_indices`), as `St08_`/`St09_`/`St0c_`/`St10_`/`St1a_environment_blocks` in their copies; identifier only |
| `st0a 0x80114A18` | `St0a_entry_environment_records` (was `D_80114A18`) | data | Family copy (m7-namepass28 r1) of stem `entry_environment_records`: second argument of `Scene_apply_environment` in `Stg_entry_setup` at `src/ovl/st0a/woods_scenes_and_hopper.c:93` (40-byte records, `entry * 10` words), as `St08_`/`St09_`/`St0c_`/`St10_`/`St1a_entry_environment_records` in their copies; identifier only |
| `st0a 0x80116194` | `St0a_turning_actor_handlers` (was `D_80116194`) | data | Family table (m7-namepass28 r1; copies only in st0a, st0c, st10, st11, all named in this commit): `Stg_turning_actor_run` at `src/ovl/st0a/woods_boss.c:643` calls the entry at f08: `Stg_turning_actor_init`, `Stg_turning_actor_update`, then the record's deferred free (local asm data listing); stem as `St10_leash_obj_handlers`; identifier only |
| `st0a 0x801161A0` | `St0a_turning_actor_mode_handlers` (was `D_801161A0`) | data | Family table (m7-namepass28 r1; st0a, st0c, st10, st11): `Stg_turning_actor_update` at `src/ovl/st0a/woods_boss.c:774` calls the entry at f09: `Stg_turning_actor_wait`, `_step`, `_approach`, `_fire_burst` and the later modes (local asm data listing); identifier only |
| `st0a 0x801161BC` | `St0a_shooter_handlers` (was `D_801161BC`) | data | Family table (m7-namepass28 r1; st0a, st0c, st10, st11): `Stg_shooter_run` at `src/ovl/st0a/woods_boss.c:1398` calls the entry at f08: `Stg_shooter_init`, `Stg_shooter_step`, then the record's deferred free (local asm data listing); identifier only |
| `st0a 0x801161C8` | `St0a_shooter_mode_handlers` (was `D_801161C8`) | data | Family table (m7-namepass28 r1; st0a, st0c, st10, st11): `Stg_shooter_step` at `src/ovl/st0a/woods_boss.c:1479` calls the entry at f09: `Stg_shooter_watch`, `Stg_shooter_fire`, `Stg_shooter_wait_next_shot`, `Stg_launch_from_third_point` (local asm data listing); identifier only |

### m7-namepass34 r1

| Address | Name | Kind | Source |
|---|---|---|---|
| `st0a 0x8011597C` | `St0a_servbot_run_states` (was `D_8011597C`) | data | states (index f09) of the Servbot run: advance from state 0, hit reaction, bomb throw. Reader: `St0a_servbot_run` at `src/ovl/st0a/near_actors.c:810` picks the entry it calls; entries (asm data listing): Stg_advance_from_state_0_clear_fAC Stg_step_servbot_hit_reaction Stg_step_servbot_bomb_throw; identifier-only |
| `st0a 0x801164EC` | `St0a_woods_homing_object_states` (was `D_801164EC`) | data | states (index f08) of the woods homing object: init, launch, turn, home, fall. Reader: `St0a_woods_homing_object_obj_call` at `src/ovl/st0a/shots_and_particles.c:1169` picks the entry it calls; entries (asm data listing): Stg_init_woods_homing_object Stg_step_woods_homing_object_launch Stg_step_woods_homing_object_turn Stg_step_woods_homing_object St0a_step_homing_object_fall; identifier-only |
| `st0a 0x80116574` | `St0a_particle_handlers` (was `D_80116574`) | data | handlers (index f08): particle start, fade step, deferred free; the same entries as `St00_/St02_/St03_particle_handlers` (family stem). Reader: `Stg_dispatch_fading_particle_state` at `src/ovl/st0a/shots_and_particles.c:2391` picks the entry it calls; entries (asm data listing): Stg_particle_start Stg_particle_fade_step St0a_defer_record_48_free_3A48; identifier-only |
| `st0a 0x80116594` | `St0a_woods_boss_exit_kinds` (was `D_80116594`) | data | kinds (index fx f3): woods boss exit cue, return to stage 7. Reader: `Stg_dispatch_subtype` at `src/ovl/st0a/sprite_fx.c:490` picks the entry it calls; entries (asm data listing): Stg_step_woods_boss_exit_cue Stg_step_woods_return_to_stage7; identifier-only |
| `st0a 0x80114ADC` | `St0a_area0_entry_handlers` (was `D_80114ADC`) | data | Row of `St0a_area_handler_rows` for area 0 (its word 0 points here): `Stg_area_row_handler_run` at `src/ovl/st0a/woods_scenes_and_hopper.c:121` calls the handler at `[area][entry]` while flag 0x1FF is set, so this row holds the per-entry handlers of that area; entries (asm data listing): [0] St0a_idle_area_row_0; users in C: src/ovl/st0a/woods_scenes_and_hopper.c; identifier-only |
| `st0a 0x80114AE0` | `St0a_area1_entry_handlers` (was `D_80114AE0`) | data | Row of `St0a_area_handler_rows` for area 1 (its word 1 points here): `Stg_area_row_handler_run` at `src/ovl/st0a/woods_scenes_and_hopper.c:121` calls the handler at `[area][entry]` while flag 0x1FF is set, so this row holds the per-entry handlers of that area; entries (asm data listing): [0] St0a_step_woods_entry_flags; no C user (reached through the row table only); identifier-only |
| `st0a 0x80114AE4` | `St0a_area2_entry_handlers` (was `D_80114AE4`) | data | Row of `St0a_area_handler_rows` for area 2 (its word 2 points here): `Stg_area_row_handler_run` at `src/ovl/st0a/woods_scenes_and_hopper.c:121` calls the handler at `[area][entry]` while flag 0x1FF is set, so this row holds the per-entry handlers of that area; entries (asm data listing): [0] St0a_idle_area_row_2; users in C: src/ovl/st0a/woods_scenes_and_hopper.c; identifier-only |
| `st0a 0x80114AE8` | `St0a_area3_entry_handlers` (was `D_80114AE8`) | data | Row of `St0a_area_handler_rows` for area 3 (its word 3 points here): `Stg_area_row_handler_run` at `src/ovl/st0a/woods_scenes_and_hopper.c:121` calls the handler at `[area][entry]` while flag 0x1FF is set, so this row holds the per-entry handlers of that area; entries (asm data listing): [0] St0a_idle_area_row_3; users in C: src/ovl/st0a/woods_scenes_and_hopper.c; identifier-only |
| `st0a 0x80114AEC` | `St0a_area4_entry_handlers` (was `D_80114AEC`) | data | Row of `St0a_area_handler_rows` for area 4 (its word 4 points here): `Stg_area_row_handler_run` at `src/ovl/st0a/woods_scenes_and_hopper.c:121` calls the handler at `[area][entry]` while flag 0x1FF is set, so this row holds the per-entry handlers of that area; entries (asm data listing): [0] St0a_idle_area_row_4; users in C: src/ovl/st0a/woods_scenes_and_hopper.c; identifier-only |
| `st0a 0x80114AF0` | `St0a_area5_entry_handlers` (was `D_80114AF0`) | data | Row of `St0a_area_handler_rows` for area 5 (its word 5 points here): `Stg_area_row_handler_run` at `src/ovl/st0a/woods_scenes_and_hopper.c:121` calls the handler at `[area][entry]` while flag 0x1FF is set, so this row holds the per-entry handlers of that area; entries (asm data listing): [0] St0a_idle_area_row_5; users in C: src/ovl/st0a/woods_scenes_and_hopper.c; identifier-only |
| `st0a 0x80114AF4` | `St0a_area6_to_7_entry_handlers` (was `D_80114AF4`) | data | Row of `St0a_area_handler_rows` for areas 6, 7 (its words 6, 7 point here): `Stg_area_row_handler_run` at `src/ovl/st0a/woods_scenes_and_hopper.c:121` calls the handler at `[area][entry]` while flag 0x1FF is set, so this row holds the per-entry handlers of those areas; entries (asm data listing): [0] St0a_spawn_list_set_FF_4AF4_0; no C user (reached through the row table only); identifier-only |
| `st0a 0x80114AF8` | `St0a_area8_entry_handlers` (was `D_80114AF8`) | data | Row of `St0a_area_handler_rows` for area 8 (its word 8 points here): `Stg_area_row_handler_run` at `src/ovl/st0a/woods_scenes_and_hopper.c:121` calls the handler at `[area][entry]` while flag 0x1FF is set, so this row holds the per-entry handlers of that area; entries (asm data listing): [0] St0a_spawn_list_set_FF_4AF8_0; no C user (reached through the row table only); identifier-only |
| `st0a 0x80114AFC` | `St0a_area9_entry_handlers` (was `D_80114AFC`) | data | Row of `St0a_area_handler_rows` for area 9 (its word 9 points here): `Stg_area_row_handler_run` at `src/ovl/st0a/woods_scenes_and_hopper.c:121` calls the handler at `[area][entry]` while flag 0x1FF is set, so this row holds the per-entry handlers of that area; entries (asm data listing): [0] St0a_spawn_list_set_FF_4AFC_0; no C user (reached through the row table only); identifier-only |
| `st0a 0x80114B00` | `St0a_area10_entry_handlers` (was `D_80114B00`) | data | Row of `St0a_area_handler_rows` for area 10 (its word 10 points here): `Stg_area_row_handler_run` at `src/ovl/st0a/woods_scenes_and_hopper.c:121` calls the handler at `[area][entry]` while flag 0x1FF is set, so this row holds the per-entry handlers of that area; entries (asm data listing): [0] St0a_spawn_list_set_FF_4B00_0; no C user (reached through the row table only); identifier-only |
| `st0a 0x80114B04` | `St0a_area11_to_15_entry_handlers` (was `D_80114B04`) | data | Row of `St0a_area_handler_rows` for areas 11, 12, 13, 14, 15 (its words 11, 12, 13, 14, 15 point here): `Stg_area_row_handler_run` at `src/ovl/st0a/woods_scenes_and_hopper.c:121` calls the handler at `[area][entry]` while flag 0x1FF is set, so this row holds the per-entry handlers of those areas; entries (asm data listing): [0] Scene_idle_handler; no C user (reached through the row table only); identifier-only |

### m7-namepass40 r1

| Address | Name | Kind | Source |
|---|---|---|---|
| `st0a 0x8011468C` | `St0a_pool_20_kind_10_subhandlers` (was `D_8011468C`) | data | row 0x10 of `St0a_pool_20_handler_rows` points here; its entry is `Stg_actor_slot_run`. (`src/ovl/st0a/woods_scenes_and_hopper.c:50` stores the row table; entry named at `src/ovl/st0a/near_actors.c:2546`) |
| `st0a 0x80114698` | `St0a_pool_20_kind_4E_subhandlers` (was `D_80114698`) | data | row 0x4E of `St0a_pool_20_handler_rows` points here; its entry is `Stg_leash_obj_run`. (`src/ovl/st0a/woods_scenes_and_hopper.c:50` stores the row table) |
| `st0a 0x80114EB8` | `St0a_area_1_entry_0_spawn_list` (was `D_80114EB8`) | data | list the area 1 entry 0 handler gives to `Scene_spawn_list`. (`src/ovl/st0a/woods_scenes_and_hopper.c:143`) |
| `st0a 0x80114EC8` | `St0a_areas_6_to_7_entry_0_spawn_list` (was `D_80114EC8`) | data | list the area 6 and 7 entry 0 handler gives to `Scene_spawn_list`. (`src/ovl/st0a/woods_scenes_and_hopper.c:202`) |
| `st0a 0x80114ED0` | `St0a_area_8_entry_0_spawn_list` (was `D_80114ED0`) | data | list the area 8 entry 0 handler gives to `Scene_spawn_list`. (`src/ovl/st0a/woods_scenes_and_hopper.c:212`) |
| `st0a 0x80114ED8` | `St0a_area_9_entry_0_spawn_list` (was `D_80114ED8`) | data | list the area 9 entry 0 handler gives to `Scene_spawn_list`. (`src/ovl/st0a/woods_scenes_and_hopper.c:222`) |
| `st0a 0x80114EE0` | `St0a_area_10_entry_0_spawn_list` (was `D_80114EE0`) | data | list the area 10 entry 0 handler gives to `Scene_spawn_list`. (`src/ovl/st0a/woods_scenes_and_hopper.c:232`) |
| `st0a 0x80114EE8` | `St0a_area_lock_ids` (was `D_80114EE8`) | data | ID row (first argument) of `Scene_apply_area_lock_rows`; stem of st04, st05 and st06. (`src/ovl/st0a/woods_scenes_and_hopper.c:110`) |
| `st0a 0x80114EF0` | `St0a_area_lock_flag_rows` (was `D_80114EF0`) | data | flag rows (second argument, 8 bytes per area) of `Scene_apply_area_lock_rows`; stem of st04, st05 and st06. (`src/ovl/st0a/woods_scenes_and_hopper.c:110`) |
| `st0a 0x80114F50` | `St0a_cd_0A_scene_phases` (was `D_80114F50`) | data | handlers by f04: `St0a_step_scene_place_player_cd_0A`, its skippable step, then the finish. (`src/ovl/st0a/woods_scenes_and_hopper.c:242`) |
| `st0a 0x80114F5C` | `St0a_cd_0A_scene_spawn_records` (was `D_80114F5C`) | data | 0x14-byte records the scene gives to `Scene_spawn_record`. (`src/ovl/st0a/woods_scenes_and_hopper.c:277`) |
| `st0a 0x80114FE8` | `St0a_cd_0A_scene_camera_commands` (was `D_80114FE8`) | data | address stored in `D_800BC7F0` in the scene's first step. (`src/ovl/st0a/woods_scenes_and_hopper.c:273`) |
| `st0a 0x80115034` | `St0a_cd_0A_scene_cues` (was `D_80115034`) | data | address stored in the scene record's fA4 in its first step. (`src/ovl/st0a/woods_scenes_and_hopper.c:274`) |
| `st0a 0x80115044` | `St0a_cd_0A_scene_after_load_camera_commands` (was `D_80115044`) | data | address stored in `D_800BC7F0` after the CD request starts reading. (`src/ovl/st0a/woods_scenes_and_hopper.c:343`) |
| `st0a 0x80115470` | `St0a_cd_0A_scene_after_load_cues` (was `D_80115470`) | data | address stored in fA4 after the CD request starts reading; the step calls its word 1. (`src/ovl/st0a/woods_scenes_and_hopper.c:344`) |
| `st0a 0x801154C0` | `St0a_cd_09_scene_phases` (was `D_801154C0`) | data | handlers by f04: `St0a_step_scene_place_player_cd_09`, its skippable step, then the player restore. (`src/ovl/st0a/woods_scenes_and_hopper.c:588`) |
| `st0a 0x801154CC` | `St0a_cd_09_scene_spawn_records` (was `D_801154CC`) | data | 0x14-byte records the scene gives to `Scene_spawn_record`. (`src/ovl/st0a/woods_scenes_and_hopper.c:644`) |
| `st0a 0x80115508` | `St0a_cd_09_scene_replacement_spawn_records` (was `D_80115508`) | data | records spawned by the cue that frees the scene's earlier actors. (`src/ovl/st0a/woods_scenes_and_hopper.c:867`) |
| `st0a 0x80115558` | `St0a_cd_09_scene_camera_commands` (was `D_80115558`) | data | address stored in `D_800BC7F0` in the scene's first step. (`src/ovl/st0a/woods_scenes_and_hopper.c:610`) |
| `st0a 0x801155A4` | `St0a_cd_09_scene_cues` (was `D_801155A4`) | data | address stored in the scene record's fA4 in its first step. (`src/ovl/st0a/woods_scenes_and_hopper.c:611`) |
| `st0a 0x801155B4` | `St0a_cd_09_scene_after_load_camera_commands` (was `D_801155B4`) | data | address stored in `D_800BC7F0` after the CD request starts reading. (`src/ovl/st0a/woods_scenes_and_hopper.c:671`) |
| `st0a 0x801158BC` | `St0a_cd_09_scene_after_load_cues` (was `D_801158BC`) | data | address stored in fA4 after the CD request starts reading; the step calls its word 1. (`src/ovl/st0a/woods_scenes_and_hopper.c:672`) |
| `st0a 0x80115914` | `St0a_hopper_collision_bounds` (was `D_80115914`) | data | address stored in f78; family stem of st05 and st06. (`src/ovl/st0a/woods_scenes_and_hopper.c:1125`) |
| `st0a 0x80115920` | `St0a_hopper_puff_frames` (was `D_80115920`) | data | count at which each landing puff row starts; family stem of st05 and st06. (`src/ovl/st0a/woods_scenes_and_hopper.c:1404`) |
| `st0a 0x80115924` | `St0a_hopper_puff_points` (was `D_80115924`) | data | point indices of the puffs, four per row; family stem of st05 and st06. (`src/ovl/st0a/woods_scenes_and_hopper.c:1415`) |
| `st0a 0x80115934` | `St0a_hopper_burst_points` (was `D_80115934`) | data | point indices of the burst effects; family stem of st05 and st06. (`src/ovl/st0a/woods_scenes_and_hopper.c:1565`) |
| `st0a 0x80115948` | `St0a_woods_scene_actor_mode_handlers` (was `D_80115948`) | data | handlers by f08 of `St0a_step_woods_scene_actor_mode`. (`src/ovl/st0a/woods_scenes_and_hopper.c:1683`) |
| `st0a 0x80115970` | `St0a_servbot_handlers` (was `D_80115970`) | data | handlers by f08: `St0a_servbot_init`, `St0a_servbot_run`, release. (`src/ovl/st0a/near_actors.c:717`) |
| `st0a 0x80115988` | `St0a_servbot_collision_bounds` (was `D_80115988`) | data | address `St0a_servbot_init` stores in f78. (`src/ovl/st0a/near_actors.c:766`) |
| `st0a 0x80116138` | `St0a_talk_npc_collision_bounds` (was `D_80116138`) | data | address stored in f78; family stem. (`src/ovl/st0a/near_actors.c:2576`) |
| `st0a 0x80116144` | `St0a_spark_group_kinds` (was `D_80116144`) | data | handlers by f03 of `Stg_spark_class_run`; family stem. (`src/ovl/st0a/roaming_npcs.c:801`) |
| `st0a 0x80116174` | `St0a_aged_spark_texture_u` (was `D_80116174`) | data | byte picked by life / 4 for the texture words of the sprite packet; stem of st17. (`src/ovl/st0a/woods_boss.c:601`) |
| `st0a 0x80116188` | `St0a_turning_actor_collision_bounds` (was `D_80116188`) | data | address stored in f78. (`src/ovl/st0a/woods_boss.c:735`) |
| `st0a 0x801161F8` | `St0a_woods_boss_defeat_emitters` (was `D_801161F8`) | data | two rows of arguments for `Stg_particle_emitter_spawn_warmed` when the boss's health ends. (`src/ovl/st0a/woods_boss.c:3594`) |
| `st0a 0x80116208` | `St0a_woods_boss_handlers` (was `D_80116208`) | data | handlers by f08: init, step, release, idle. (`src/ovl/st0a/woods_boss.c:2018`) |
| `st0a 0x80116218` | `St0a_woods_boss_mode_handlers` (was `D_80116218`) | data | handlers by f09 of `Stg_woods_boss_step`. (`src/ovl/st0a/woods_boss.c:2227`) |
| `st0a 0x80116248` | `St0a_woods_boss_orbit_center` (was `D_80116248`) | data | position the orbit steps start from before they add the rotated offset. (`src/ovl/st0a/woods_boss.c:2620`) |
| `st0a 0x80116250` | `St0a_woods_boss_orbit_center_fix` (was `D_80116250`) | data | the same start position as the 16.16 words. (`src/ovl/st0a/woods_boss.c:2621`) |
| `st0a 0x80116260` | `St0a_woods_boss_near_point_offsets` (was `D_80116260`) | data | rotated offsets of the six positions given to `func_800341BC`. (`src/ovl/st0a/woods_boss.c:2335`) |
| `st0a 0x80116290` | `St0a_woods_boss_defeat_effect_forward_offsets` (was `D_80116290`) | data | forward offset of each defeat effect (step of four halfwords). (`src/ovl/st0a/woods_boss.c:3179`) |
| `st0a 0x80116292` | `St0a_woods_boss_defeat_effect_up_offsets` (was `D_80116292`) | data | up offset of each defeat effect (step of four halfwords). (`src/ovl/st0a/woods_boss.c:3179`) |
| `st0a 0x80116334` | `St0a_first_model_row_sequences` (was `D_80116334`) | data | sequence addresses loaded into f4 when f03 is 0; the script step reads them for the first model row pair. (`src/ovl/st0a/shots_and_particles.c:558`) |
| `st0a 0x80116360` | `St0a_second_model_row_sequences` (was `D_80116360`) | data | sequence addresses loaded into f8 when f03 is 0; the script step reads them for the second model row pair. (`src/ovl/st0a/shots_and_particles.c:559`) |
| `st0a 0x8011638C` | `St0a_variant_first_model_row_sequences` (was `D_8011638C`) | data | as `St0a_first_model_row_sequences`, when f03 is not 0. (`src/ovl/st0a/shots_and_particles.c:561`) |
| `st0a 0x80116398` | `St0a_variant_second_model_row_sequences` (was `D_80116398`) | data | as `St0a_second_model_row_sequences`, when f03 is not 0. (`src/ovl/st0a/shots_and_particles.c:562`) |
| `st0a 0x801163A4` | `St0a_scripted_actor_row_offsets` (was `D_801163A4`) | data | offsets added to the actor position for the six rows. (`src/ovl/st0a/shots_and_particles.c:630`) |
| `st0a 0x801163D4` | `St0a_sprite_drop_flag8_clear_frame_bytes_96` (was `D_801163D4`) | data | byte +0x96 per frame with mask 0x08 of f0F clear; stem of st19. (`src/ovl/st0a/shots_and_particles.c:673`) |
| `st0a 0x801163D5` | `St0a_sprite_drop_flag8_clear_frame_bytes_97` (was `D_801163D5`) | data | byte +0x97 per frame with mask 0x08 of f0F clear; stem of st19. (`src/ovl/st0a/shots_and_particles.c:674`) |
| `st0a 0x801163E0` | `St0a_sprite_drop_flag8_set_frame_bytes_96` (was `D_801163E0`) | data | byte +0x96 per frame with mask 0x08 of f0F set; stem of st19. (`src/ovl/st0a/shots_and_particles.c:676`) |
| `st0a 0x801163E1` | `St0a_sprite_drop_flag8_set_frame_bytes_97` (was `D_801163E1`) | data | byte +0x97 per frame with mask 0x08 of f0F set; stem of st19. (`src/ovl/st0a/shots_and_particles.c:677`) |
| `st0a 0x801163F8` | `St0a_homing_orb_near_entry_bits` (was `D_801163F8`) | data | bits by f0D put into the `func_800341BC` argument word; stem of st19. (`src/ovl/st0a/shots_and_particles.c:964`) |
| `st0a 0x80116404` | `St0a_homing_orb_damage` (was `D_80116404`) | data | second argument of `Stage_idx_damage_hit_mask` by f0D; stem of st19. (`src/ovl/st0a/shots_and_particles.c:915`) |
| `st0a 0x80116420` | `St0a_ring_emission_rows` (was `D_80116420`) | data | 24 rows of start count, radius, angle and height; stem of st19. (`src/ovl/st0a/shots_and_particles.c:1059`) |
| `st0a 0x801164E0` | `St0a_woods_homing_object_collision_bounds` (was `D_801164E0`) | data | address stored in f78. (`src/ovl/st0a/shots_and_particles.c:1194`) |
| `st0a 0x80116500` | `St0a_launched_shape_u` (was `D_80116500`) | data | shape byte +0x96 per frame, mask 0x80 of f03 clear; family stem. (`src/ovl/st0a/shots_and_particles.c:1483`) |
| `st0a 0x80116502` | `St0a_launched_shape_v` (was `D_80116502`) | data | shape byte +0x97 per frame, mask 0x80 of f03 clear; family stem. (`src/ovl/st0a/shots_and_particles.c:1484`) |
| `st0a 0x80116518` | `St0a_launched_mask80_shape_u` (was `D_80116518`) | data | shape byte +0x96 per frame, mask 0x80 of f03 set; family stem. (`src/ovl/st0a/shots_and_particles.c:1480`) |
| `st0a 0x8011651A` | `St0a_launched_mask80_shape_v` (was `D_8011651A`) | data | shape byte +0x97 per frame, mask 0x80 of f03 set; family stem. (`src/ovl/st0a/shots_and_particles.c:1481`) |
| `st0a 0x80116558` | `St0a_enemy_shot_frame_bytes_96` (was `D_80116558`) | data | byte +0x96 by state of the enemy shots. (`src/ovl/st0a/shots_and_particles.c:1987`) |
| `st0a 0x80116559` | `St0a_enemy_shot_frame_bytes_97` (was `D_80116559`) | data | byte +0x97 by state of the enemy shots. (`src/ovl/st0a/shots_and_particles.c:1988`) |
| `st0a 0x80116560` | `St0a_aimed_shot_collision_bounds` (was `D_80116560`) | data | address stored in f78; family stem. (`src/ovl/st0a/shots_and_particles.c:2161`) |
| `st0a 0x8011B5FC` | `St0a_woods_scene_height` (was `D_8011B5FC`) | data | height written to the linked scene actors' y. (`src/ovl/st0a/woods_scenes_and_hopper.c:614`) |
| `st0a 0x8011B600` | `St0a_woods_scene_height_step` (was `D_8011B600`) | data | step of `St0a_woods_scene_height`, chosen from the current height. (`src/ovl/st0a/woods_scenes_and_hopper.c:615`) |
| `st0a 0x8011B604` | `St0a_woods_scene_fade_frame` (was `D_8011B604`) | data | frame count of the scene fade; sets the tile's colour level. (`src/ovl/st0a/woods_scenes_and_hopper.c:767`) |

## m7-subrec5 r1: sub-record types for PS1-layout sites (2026-12-05)

New file-local types only; no existing name changed (`StgFxView` moved up the file unchanged, so the first view can embed it).

| Address | Name | Kind | Source |
|---|---|---|---|
| `st0a src/ovl/st0a/shots_and_particles.c` (type) | `St0aRecView` (`f1E`, `f22`, `f26`, `fx`, `fA4`, `trail`) | type | behaviour: the high halfwords of the 16.16 position words (read by `Stg_homing_orb_init`, `Stg_step_woods_homing_object_launch`, `Stg_step_woods_homing_object`, `Stg_throwable_break`, `Stg_enemy_shot_init`, `Stg_shot_init`, `Stg_update_aimed_shot`); the display block `StgFxView` at 0x8C (sprite drop, homing orb, throwable and enemy-shot handlers); the homing orb's steering direction at 0xA4 (`Stg_homing_orb_grow`, `Stg_homing_orb_fly`) and six-slot trail at 0xD4 (`Stg_homing_orb_fly`; `Stg_row_prims_emit` reads its words). |
| `st0a src/ovl/st0a/shots_and_particles.c` (type) | `St0aModelRec` (`mtx`, `fAC`) | type | behaviour: the model matrix at 0x8C (`Stg_init_woods_homing_object`, `St0a_prepare_pose_or_destroy`, `Stg_shot_init`) and the drawn position x at 0xAC (`Stg_step_woods_homing_object_launch`, `Stg_step_woods_homing_object`, `Stg_shot_init`, `Stg_update_aimed_shot`; the old comment's "fAC/fAD as one halfword" was this x). |
| `st0a src/ovl/st0a/shots_and_particles.c` (existing type) | `StgFx` | type | no change: `Stg_particle_fade_step`, `Stg_particle_emitter_step` and `Stg_particle_emitter_spawn_warmed` now see their 0x48-byte pool records (func_80031618) through it. |

## m7-subrec37 r1: sub-record types for PS1-layout sites (2026-12-07)

Sub-record typing of `src/ovl/st0a/near_actors.c` (PS1-layout views; [M33]: each new field cites at least two readers, two different
functions with the same offset, width and opcode). No renames of existing names. One new file-local type; the rest reuse existing types:
`StgRec` (`include/ovl/stgrec.h`: `pos.y`, `state`, `f32A`, `anim_id` read as a byte, and the head fields of the bomb and link records),
the shared `StgGrp328` (`f04`, `f06`, `f3C`, `f40`) and the shared `StgSubTail` (`f1A`).

| Address | Name | Kind | Source |
|---|---|---|---|
| `st0a src/ovl/st0a/near_actors.c` (type) | `St0aServbotLinks` (`bomb`, `link`) | type | behaviour: a view over the whole Servbot record for its two object words. `bomb` (u32, 0x364): the bomb object from `func_80031518` (a `StgRec`, as st11 treats that pool's records), read with `lw 0x364` by `Stg_step_servbot_hit_reaction` and with `lw 0x3C` from the group at 0x328 (the same record word, `StgGrp328.f3C`) by `Stg_step_servbot_bomb_throw`. `link` (u32, 0x368): the record `func_80036294` finds for `f0C` (`St0aTail35C.link`, `St0a_servbot_init`), read with `lw 0x368` by `Stg_step_servbot_hit_reaction` and `St0a_servbot_damage_take` (its heading `f56`, `lhu`) |
| `st0a src/ovl/st0a/near_actors.c` (existing type) | `StgGrp328` | type | no change: `Stg_step_servbot_bomb_throw` now stores `f04`/`f06` (`sh`) and reads `f3C`/`f40` (`lw`) through it; its `lhu` reads of +4/+6 stay raw (the fields are s16) |
| `st0a src/ovl/st0a/near_actors.c` (existing type) | `StgRec` | type | no change: `Stg_step_woods_actor_retreat` and `Stg_step_woods_partner_descent` store `pos.y` (`sh 0x16`); `Stg_near_mode1_wait`, `Stg_near_mode2_wait` and `Stg_wander_wait` store `state` (`sb 0xA`); `St0a_servbot_run` stores `f32A` (`sh`); `Stg_near_actor_step` reads `anim_id` as `*(u8 *)&` (`lbu 0xAC`, as its st08/st10 copies); the bomb (`f00`, `f02`, `f03`, `f08` `sb`; `f20`, `f9C`, `fA0` `sw`; `f64` `sh`) and link (`f56` `lhu`, `f0F` `lbu`/`sb`) records of `Stg_step_servbot_bomb_throw` and `Stg_step_servbot_hit_reaction` |
| `st0a src/ovl/st0a/near_actors.c` (existing type) | `StgSubTail` | type | no change: `Stg_near_mode2_walk` now reads `f1A` (`lh`, through the tail pointer the original reloads; the old comment said the field did not exist yet) |

Kept tagged (46 lines at the tip): the owner byte block's `[7]` (`Stg_step_woods_actor_climb` writes it, only
`St0a_step_woods_actor_backstep_handoff` reads it: one reader); the kind-row bytes 0x28 and 0x29 of `D_80098844` (one reader each);
the `lhu` reads of the group's +4/+6 (bomb throw) and +0xA (`lh`, `St0a_servbot_run`, against the u16 `StgGrp328.f0A`) and +0xE
(`lhu` on the s16 f336), the `lhu` countdown at 0x350 of the three waits (StgRec `f350` is s16); the owner extents passed to callees
(`+0x34C` to `func_8003648C`, `s + 0xC`/`s + 0x14` to `func_800341BC`, the group's `+0x34` to `func_80031BEC`); the P8 copy into the
group's +0xC; the `StgPos` read at the tail's +0xC and the halfword at its +0x10; the base casts of the 0x328/0x348/0x35C views;
the FAKEMATCH `Stg_near_mode2_pick`; the type comments.

## m7-subrechdr1 r1: shared-header members read in this unit

| Address | Name | Kind | Source |
|---|---|---|---|
| `include/ovl/stgrec.h` (StgTail348 member) | `StgTail348.hit_flags` | field | The word at +0x14 of the 0x348 tail (StgRec f35C and f35E as one word), padding in `StgTail348` until now. 18 functions in 11 overlay files read it with `lw` (MJS objdump 261208-102559-932319); they test bits 25 and 29 or the low 24 bits, which an st05 comment names the damage taken; the handlers pass its address to func_800341BC as the hit result. Name from that use (m7-subrechdr1, shared-header pass). |
| `include/ovl/stgrec.h` (StgSubTail member) | `StgSubTail.centre_z` | field | The halfword at +0x10 of the 0x348 tail (StgRec f354.z), padding in `StgSubTail` until now. Every overlay's `Stg_wander_walk` (18) reads it with `lh` and clamps pos.z to it plus or minus `f16`, as it clamps pos.x to f354.x plus or minus f35C: the z of the wander centre (m7-subrechdr1). |

## m7-subrec53 r1: sub-record types for PS1-layout sites, second pass (2026-12-08)

Second sub-record typing pass of `src/ovl/st0a/woods_boss.c` (the first was m7-subrec16). No renames of functions or globals.
The woods boss's six views of its block from 0x440 become one file-local layout. Their member names change only where two views
disagreed: B440 `s68`/`s70` and C0A0 `fix` become `pos68`/`fix70`, StgLinks440 `part[0]`/`part[1]`/`child[i]` become `f80`/`f84`/`fE8[i]`.
B440 `f40` becomes `s16`: every reader loads it with `lh`.

| Address | Name | Kind | Source |
|---|---|---|---|
| `st0a src/ovl/st0a/woods_boss.c` (file-local type) | `StgWoodsBossBlk` | type | behaviour: the woods boss record's block from 0x440 (0xFC bytes). It replaces `StgRecC0A0` (`Stg_woods_boss_step`), `StgLinks440` (`St0a_woods_boss_release`), `StgRecB440` (`Stg_woods_boss_choose_attack`, `Stg_woods_boss_step_spawn_attack`, `Stg_woods_boss_step_single_attack`, `Stg_woods_boss_step_spread_attack`, `Stg_woods_boss_step_wait_for_parts`), `StgRecC440` (`Stg_woods_boss_step_orbit`) and `StgRecD440` (`Stg_woods_boss_step_defeat`) at the same offsets. `St0a_woods_boss_init` and `St0a_woods_boss_damage_take` now use it as well. `g50`/`g60` are `u32[2]`: they are the 8-byte hit word areas `func_800341BC` fills (its sixth argument in `Stg_woods_boss_step`), not positions; the word clears in `St0a_woods_boss_obj_call` and `St0a_woods_boss_init` stay raw (no reader in this file) |
| `st0a src/ovl/st0a/woods_boss.c` (file-local alias) | `StgRecC440` | type | `typedef StgWoodsBossBlk StgRecC440;`: the name the FUNCTIONAL body of `Stg_woods_boss_step_circle` uses (that body is unchanged) |
| `st0a src/ovl/st0a/woods_boss.c` (file-local type) | `StgSparkTab` | type | behaviour: the sparks effect's group table. `level[6]` (u8, +0x04) is loaded with `lbu 4(tbl + i)` by `Stg_spark_groups_step_six`, `Stg_spark_groups_step` and `Stg_spark_groups_step_six_always`. `fC` (s32, +0x0C) is loaded with `lw 0xC` by `Stg_spark_groups_step_six_always` (which adds 1 to it) and `Stg_spark_step_slow_rise` (the motion handlers get the table as their record). `grp[6][8]` (the shared `StgSpark`, +0x14) holds the entries that `Stg_spark_entry_step_and_draw` hands to the motion handlers. Bytes 0..3, 0x0B and the word at 0x10 have one reader each and stay unnamed |
| `main 0x800C4C48` (existing) | `Scene_work.f00` | field | no change: `Stg_turning_actor_update` reads the scene byte as `Scene_work.f00` (lbu) instead of `D_800C4C48[0]` |

Kept tagged (172 lines at the tip, 209 at BASE). Keeps already listed by m7-subrec16 r1 are not repeated here.
- `StgF440Blk`/`StgRecF440`: the parameter type of `St0a_woods_boss_update_turn_from_player` in three other st0a files.
- `St0a_apply_woods_boss_damage`: it loads `f46` with `lhu` against the `s16` field, and its row reads need a byte view.
- `St0a_woods_boss_damage_take`: the descriptor bytes, plus the `+0x14` hit area passed to `func_800341BC`.
- `St0a_woods_boss_obj_call`, and in `St0a_woods_boss_init` the pad8/pad18 words, the g50/g60 clears and the f90 rows: hit words with no reader in this file.
- `St0a_shift_woods_model_parts`: the model pointers at 0x474..0x47C, read only by that function.
- The byte at 0x33B in `Stg_turning_actor_recoil` and `Stg_timed_retreat_step`: it is read only through `StgTalkSub.f53` and `StgBurstTail.cooldown`.
- `Stg_shooter_step`: its word over f330/f332 needs the byte view (devicelint D22).

## m7-subrec99 r1: shots_and_particles.c second-pass keeps (2026-12-09)

Surveyed the remaining 45 `PS1-layout` lines in file order through `Stg_shot_fx_spawn`.
No new type or field is justified under this pass's two-reader and shared-header rules;
`St0aRecView` and `St0aModelRec` remain the existing file-local views. No names or bodies changed.

- The +0xBC word in `Stg_sprite_drop_step` has one reader; the shared halfword at that offset has a different width.
- The Woods +0xCC indexed words have one reader function (`St0a_woods_homing_object_obj_call`);
  `Stg_init_woods_homing_object` initializes them. Its +0x88 model base is protected by its codegen comment.
  The signed +0xC8 word clears here and in `Stg_shot_init` have no reader pair; `StgRec.fC8` is a halfword.
- +0x9C/+0xBC/+0xC4 helper arguments and the +0x44 `Contact_reflect_speed` argument retain owner extents.
  The 16-byte fix copy in `Stg_throwable_draw_still` exceeds `StgFix`'s 12 bytes; the three 52-byte
  copies in `Stg_throwable_hit_bounce` are branches in one reader, not three readers.
- `PL_WORK` +0x3A8 and signed bytes +0x507/+0x508 remain shared-header carries (shared-carries row 28).
  `Stg_shot_fx_spawn`'s unsigned halfword stores +0x30/+0x32/+0x34 remain shared-carries row 16.
- Keep the three FAKEMATCH bodies, `Stg_row_prims_emit`'s protected arithmetic, existing view/macro
  base casts, and explanatory type/copy comments. No FUNCTIONAL or assembly body is present.

The task report retains the survey and final-check evidence; shared headers remain outside this pass.
## m7-subrec77 r1: existing sub-record fields, first pass (2026-12-09)

First pass of `src/ovl/st0a/roaming_npcs.c`, surveyed through
`Stg_spark_groups_step_by_health`. No new types or fields, renames or tier changes.

| Address | Name | Kind | Source |
|---|---|---|---|
| `st0a Stg_npc_set_turn_rate` (existing type) | `StgSubTail.f18`, `StgSubTail.f1A` | field | reuse the shared signed halfwords at owner +0x360/+0x362; `sh 0x18` and `sh 0x1A` from the +0x348 tail in MJS 261209-013834-da002b. The raw owner-derived byte pointer remains for the +0x1C store, beyond these members |
| `st0a Stg_set_slot2_flag`, `Stg_set_slot01_flags` (existing type) | `StgRec.f107`, `StgRec.fFF`, `StgRec.f103` | field | reuse the shared s8 slot flags; `sb 0x107`, `sb 0xFF`, `sb 0x103` in MJS 261209-013834-da002b; preserve the public u8 pointer signatures |

Kept tagged: the unsigned tail reads (different signedness from the shared s16 fields),
the signed +0x1C store (padding in StgSubTail), the owner-derived +0x348 bases,
and the separate spark table/header/entry arrays. Header and entry fields lack two
same-width, same-sign reader functions in this file; tag bytes have only
`Stg_spark_groups_step_by_health` as a reader. Codegen-warning sites in
`Stg_rowtab_create` and `Stg_row_table_alloc`, and the +0x88 owner extent passed
by `Stg_spark_class_run`, remain untouched. No shared-header edits.

Resumed lint repair: `Stg_npc_set_turn_rate` uses the formlint-proven plain
`u32` turn local; the signed narrowing before negation stays explicit and carries
the measured codegen evidence. Stored field widths and signedness are unchanged.

### m7-subrec193 r1

`Stg_sprite_fx_fade_grow` and `Stg_sprite_fx_fade_spread` update the
shared `StgFx.f18` word (s32, lw/sw). Both read +0x24 with lhu and
write it with sh (MJS 261211-115308-3b7d00). Those accesses stay raw
and tagged because `StgFx.f24` is signed.

## m7-subrec122 r1: text.c first pass (2026-12-10)

First sub-record pass over `text.c` (31 `PS1-layout` lines at BASE `fe4d81fe41`, 28 at the tip). No new type or field:
the sites go through shared views whose width and sign match each access.

- `St0a_step_woods_entry_flags`: the pool entry's bytes 0, 2, 3 as `StgFxNode` kind/f2/f3 (u8, sb); byte 4 is `StgFxNode` padding and stays raw.
- `Stg_hopper_wait_hit`: the sub+0x14 word as `StgTail348.hit_flags` (u32, lw); `Stg_hopper_hop_back`: the `StgSubTail` cast dropped for `StgTail348.f8` (s16, sh).
- `Stg_hopper_bounce_drop`: the effect bytes 0, 2, 3 as `StgFx` kind/f2/f3 (sb). The u16 stores to `StgFx`'s s16 f1C/f1E/f20 stay raw and tagged (sign differs).
  NEEDED: the sub+0x34 halfword (lh/sh) stays raw and tagged; the `StgRec.f37C` form changed st0a.bin (commit gate `261210-022930-ce192d`), restored in the fix commit.
- `Stg_actor_shadow_take_hit`: the rec+0x35C word as `StgTail348.hit_flags` (u32, lw).
- `St0a_set_woods_actor_anim_19_wait_scene_5` and `St0a_set_woods_actor_anim_9_move_on_scene_5`: the owner byte 9 as `StgOwnerRec.f9` (u8, lbu, shared `st0a_decls.h`). Owner byte 6 in `St0a_set_woods_actor_anim_10_wait_scene_4` is `StgOwnerRec` padding and stays raw.
- Kept: the three FAKEMATCH bodies, the codegen-as-original packet math, the owner extents passed to `Chase_init`,
  `func_80031F84` and the handler tail, the existing typed-view base casts and the explanatory comments.

## m7-wordview4 (StgRec words +0x44, +0xBC, +0x374 through StgRecWords, 2026-12-15)

- `Stg_sprite_drop_step` tests the mask word +0xBC as `((StgRecWords *)r)->wBC` (`lw`); still tagged `/* PS1-layout */`; byte-identical (MATCHING kept). No names changed.

### m7-gname5 r1

| Address | Name | Kind | Source |
|---|---|---|---|
| `st0a 0x80100304` | `St0a_model_matrix_scale` (was `D_80100304`) | data | behaviour: boss_exit.c:452 model matrix scale vector |
| `st0a 0x801002B8` | `St0a_sprite_fx_case3_f24_bytes` (was `D_801002B8`) | data | `Stg_sprite_fx_init` case 3 uses f0C to index this byte table and sets f24 from the result (`sprite_fx.c:391`), as in `St0c_sprite_fx_case3_f24_bytes`. |
| `st0a 0x801002BC` | `St0a_sprite_fx_case3_f0C_bytes` (was `D_801002BC`) | data | `Stg_sprite_fx_init` case 3 uses f0C to index this byte table and sets f0C from the result (`sprite_fx.c:392`), as in `St0c_sprite_fx_case3_f0C_bytes`. |

## m7-wordview5 (StgRec low halves +0x1C/+0x20/+0x24 and the +0xE6 halfword through StgRecPosHalves, 2026-12-15)

- `sprite_fx.c` `Stg_sprite_fx_fade_grow` and `Stg_sprite_fx_fade_spread`: the `u16` size add at +0x24 (`lhu`/`sh`) now reads `((StgRecPosHalves *)r)->f24_lo`; still tagged `/* PS1-layout */`; byte-identical (MATCHING kept).
- Kept raw (tagged as before): `text.c` `Stg_hopper_bounce_drop`: the base is an `StgFx`, not a `StgRec`.
- Members: the view members `f1C_lo`/`f20_lo`/`f24_lo` (`u16`) and `fE4_hi` (`s16`, byte 230) of `StgRecPosHalves` in `include/ovl/stgrec.h`. No names changed.

### m7-gname13 r1

| Address | Name | Kind | Source |
| --- | --- | --- | --- |
| `st0a 0x80115EE4` | `St0a_near_actor_reach_box` (was `D_80115EE4`) | data | behaviour: reach-box table address stored in `actor->f10` in `Stg_near_actor_init` (`src/ovl/st0a/near_actors.c:1117`; family stem `_near_actor_reach_box`). |

### m7-frenb1 r1 (row P1)

| Address | Name | Kind | Source |
|---|---|---|---|
| `StgOwnerRec.f7` | `f07` (was `f7`) | field | `.team/m7-renameplan2-r1-report.md` row P1; sites: `include/ovl/st0a_decls.h`, `src/ovl/st0a/shots_and_particles.c` |
| `StgOwnerRec.f9` | `f09` (was `f9`) | field | `.team/m7-renameplan2-r1-report.md` row P1; sites: `include/ovl/st0a_decls.h`, `src/ovl/st0a/woods_scenes_and_hopper.c`, `src/ovl/st0a/shots_and_particles.c` |

### m7-frenb1 r1 (row R3)

| Address | Name | Kind | Source |
|---|---|---|---|
| `StgBurstTail.f32E` | `countdown` (was `f32E`) | field | `.team/m7-renameplan1fix1-r1-report.md` row R3 (F§2.3); sites: `src/ovl/st0a/woods_boss.c` |
| `StgBurstTail.f332` | `flags_and_recoil` (was `f332`) | field | `.team/m7-renameplan1fix1-r1-report.md` row R3 (grp2:136); sites: `src/ovl/st0a/woods_boss.c` |
| `StgBurstTail.f338` | `throw_delays` (was `f338`) | field | `.team/m7-renameplan1fix1-r1-report.md` row R3 (grp2:136); sites: `src/ovl/st0a/woods_boss.c` |
| `StgSub2E8.f0` | `hit_x` (was `f0`) | field | `.team/m7-renameplan1fix1-r1-report.md` row R3 (F§2.3); sites: `src/ovl/st0a/woods_boss.c` |
| `StgSub2E8.f2` | `hit_y` (was `f2`) | field | `.team/m7-renameplan1fix1-r1-report.md` row R3 (F§2.3); sites: `src/ovl/st0a/woods_boss.c` |
| `StgSub2E8.f4` | `hit_z` (was `f4`) | field | `.team/m7-renameplan1fix1-r1-report.md` row R3 (F§2.3); sites: `src/ovl/st0a/woods_boss.c` |
| `StgSub2E8.f8` | `hit_word` (was `f8`) | field | `.team/m7-renameplan1fix1-r1-report.md` row R3 (F§2.3); sites: `src/ovl/st0a/woods_boss.c` |
| `StgSub2E8.f40` | `flinch_damage` (was `f40`) | field | `.team/m7-renameplan1fix1-r1-report.md` row R3 (F§2.3); sites: `src/ovl/st0a/woods_boss.c` |
| `StgSub2E8.f42` | `attr` (was `f42`) | field | `.team/m7-renameplan1fix1-r1-report.md` row R3 (F§2.3); sites: `src/ovl/st0a/woods_boss.c` |
| `StgSub2E8.f44` | `part_angle` (was `f44`) | field | `.team/m7-renameplan1fix1-r1-report.md` row R3 (F§2.3); sites: `src/ovl/st0a/woods_boss.c` |
| `StgSub2E8.f4A` | `flags` (was `f4A`) | field | `.team/m7-renameplan1fix1-r1-report.md` row R3 (F§2.3); sites: `src/ovl/st0a/woods_boss.c` |
| `StgSub2E8.f4B` | `recoil_frames` (was `f4B`) | field | `.team/m7-renameplan1fix1-r1-report.md` row R3 (F§2.3); sites: `src/ovl/st0a/woods_boss.c` |
| `StgSub2E8.f4C` | `resume_mode` (was `f4C`) | field | `.team/m7-renameplan1fix1-r1-report.md` row R3 (F§2.3); sites: `src/ovl/st0a/woods_boss.c` |
| `StgTalkSub.f08` | `hit_word` (was `f08`) | field | `.team/m7-renameplan1fix1-r1-report.md` row R3 (F§2.3); sites: `src/ovl/st0a/woods_boss.c` |
| `StgTalkSub.f40` | `flinch_damage` (was `f40`) | field | `.team/m7-renameplan1fix1-r1-report.md` row R3 (F§2.3); sites: `src/ovl/st0a/woods_boss.c` |
| `StgTalkSub.f42` | `attr` (was `f42`) | field | `.team/m7-renameplan1fix1-r1-report.md` row R3 (F§2.3); sites: `src/ovl/st0a/woods_boss.c` |
| `StgTalkSub.f44` | `part_angle` (was `f44`) | field | `.team/m7-renameplan1fix1-r1-report.md` row R3 (F§2.3); sites: `src/ovl/st0a/woods_boss.c` |
| `StgTalkSub.f48` | `sound_timer` (was `f48`) | field | `.team/m7-renameplan1fix1-r1-report.md` row R3 (F§2.3); sites: `src/ovl/st0a/woods_boss.c` |
| `StgTalkSub.f49` | `side_sound_timer` (was `f49`) | field | `.team/m7-renameplan1fix1-r1-report.md` row R3 (F§2.3); sites: `src/ovl/st0a/woods_boss.c` |
| `StgTalkSub.f4A` | `flags` (was `f4A`) | field | `.team/m7-renameplan1fix1-r1-report.md` row R3 (F§2.3); sites: `src/ovl/st0a/woods_boss.c` |
| `StgTalkSub.f4E` | `attack_flags` (was `f4E`) | field | `.team/m7-renameplan1fix1-r1-report.md` row R3 (F§2.3); sites: `src/ovl/st0a/woods_boss.c` |
| `StgTalkSub.f50` | `throw_delay` (was `f50`) | field | `.team/m7-renameplan1fix1-r1-report.md` row R3 (F§2.3); sites: `src/ovl/st0a/woods_boss.c` |
| `StgTalkSub.f53` | `cooldown` (was `f53`) | field | `.team/m7-renameplan1fix1-r1-report.md` row R3 (F§2.3); sites: `src/ovl/st0a/woods_boss.c` |
| `StgTalkSub.f54` | `throw_high` (was `f54`) | field | `.team/m7-renameplan1fix1-r1-report.md` row R3 (F§2.3); sites: `src/ovl/st0a/woods_boss.c` |
| `StgTalkSub.f0C` | `near_slots` (was `f0C`) | field | `.team/m7-renameplan1fix1-r1-report.md` row R3 (grp2:129); sites: `src/ovl/st0a/woods_boss.c` |
| `StgTalkSub.f28` | `probe_x_scale` (was `f28`) | field | `.team/m7-renameplan1fix1-r1-report.md` row R3 (grp2:130); sites: `src/ovl/st0a/woods_boss.c` |
| `StgTalkSub.f2A` | `probe_y_scale` (was `f2A`) | field | `.team/m7-renameplan1fix1-r1-report.md` row R3 (grp2:130); sites: `src/ovl/st0a/woods_boss.c` |
| `StgTalkSub.f2C` | `probe_z_scale` (was `f2C`) | field | `.team/m7-renameplan1fix1-r1-report.md` row R3 (grp2:130); sites: `src/ovl/st0a/woods_boss.c` |

### m7-frenb2 r1 (row 0a)

| Address | Name | Kind | Source |
|---|---|---|---|
| `StgWoodsBossBlk.f0` | `flags` (was `f0`) | field | `.team/m7-renameplan1fix1-r1-report.md` row 0a (st0a:196); sites: `src/ovl/st0a/woods_boss.c` |
| `StgRecF06.f06` | `cue_step` (was `f06`) | field | `.team/m7-renameplan1fix1-r1-report.md` row 0a (st0a:49); sites: `src/ovl/st0a/woods_scenes_and_hopper.c`, `src/ovl/st0a/near_actors.c`, `src/ovl/st0a/roaming_npcs.c`, `src/ovl/st0a/woods_boss.c`, `src/ovl/st0a/shots_and_particles.c`, `src/ovl/st0a/sprite_fx.c`, `src/ovl/st0a/boss_exit.c` |
| `StgWoodsBossBlk.f14` | `hit_word` (was `f14`) | field | `.team/m7-renameplan1fix1-r1-report.md` row 0a (st0a:201); sites: `src/ovl/st0a/woods_boss.c` |
| `St0aRecView.f1E` | `fix_x_hi` (was `f1E`) | field | `.team/m7-renameplan1fix1-r1-report.md` row 0a (st0a:255); sites: `src/ovl/st0a/shots_and_particles.c` |
| `StgTimerHead.f2` | `shadow_on` (was `f2`) | field | `.team/m7-renameplan1fix1-r1-report.md` row 0a (st0a:93); sites: `src/ovl/st0a/near_actors.c` |
| `StgWoodsBossBlk.f2` | `rand_bits` (was `f2`) | field | `.team/m7-renameplan1fix1-r1-report.md` row 0a (st0a:197); sites: `src/ovl/st0a/woods_boss.c` |
| `St0aRecView.f22` | `fix_y_hi` (was `f22`) | field | `.team/m7-renameplan1fix1-r1-report.md` row 0a (st0a:256); sites: `src/ovl/st0a/shots_and_particles.c` |
| `St0aRecView.f26` | `fix_z_hi` (was `f26`) | field | `.team/m7-renameplan1fix1-r1-report.md` row 0a (st0a:257); sites: `src/ovl/st0a/shots_and_particles.c` |
| `StgWoodsBossBlk.f4` | `mode_timer` (was `f4`) | field | `.team/m7-renameplan1fix1-r1-report.md` row 0a (st0a:198); sites: `src/ovl/st0a/woods_boss.c` |
| `StgWoodsBossBlk.f40` | `attack_cooldown` (was `f40`) | field | `.team/m7-renameplan1fix1-r1-report.md` row 0a (st0a:202); sites: `src/ovl/st0a/woods_boss.c` |
| `StgWoodsBossBlk.f42` | `turn` (was `f42`) | field | `.team/m7-renameplan1fix1-r1-report.md` row 0a (st0a:203); sites: `src/ovl/st0a/woods_boss.c` |
| `StgWoodsBossBlk.f44` | `facing` (was `f44`) | field | `.team/m7-renameplan1fix1-r1-report.md` row 0a (st0a:204); sites: `src/ovl/st0a/woods_boss.c` |
| `StgRecF440.f440` | `flags` (was `f440`) | field | `.team/m7-renameplan1fix1-r1-report.md` row 0a (st0a:78); sites: `src/ovl/st0a/shots_and_particles.c`, `src/ovl/st0a/sprite_fx.c`, `src/ovl/st0a/boss_exit.c` |
| `StgWoodsBossBlk.f46` | `point_hp` (was `f46`) | field | `.team/m7-renameplan1fix1-r1-report.md` row 0a (st0a:205); sites: `src/ovl/st0a/woods_boss.c` |
| `StgRecF440.f482` | `turn` (was `f482`) | field | `.team/m7-renameplan1fix1-r1-report.md` row 0a (st0a:79); sites: `src/ovl/st0a/shots_and_particles.c`, `src/ovl/st0a/sprite_fx.c`, `src/ovl/st0a/boss_exit.c` |
| `StgRecF440.f484` | `facing` (was `f484`) | field | `.team/m7-renameplan1fix1-r1-report.md` row 0a (st0a:80); sites: `src/ovl/st0a/shots_and_particles.c`, `src/ovl/st0a/sprite_fx.c`, `src/ovl/st0a/boss_exit.c` |
| `StgWoodsBossBlk.f6` | `defeat_step` (was `f6`) | field | `.team/m7-renameplan1fix1-r1-report.md` row 0a (st0a:199); sites: `src/ovl/st0a/woods_boss.c` |
| `St0aTail35C.f8` | `bomb_lo` (was `f8`) | field | `.team/m7-renameplan1fix1-r1-report.md` row 0a (st0a:99); sites: `src/ovl/st0a/near_actors.c` |
| `StgWoodsBossBlk.f80` | `part_a` (was `f80`) | field | `.team/m7-renameplan1fix1-r1-report.md` row 0a (st0a:206); sites: `src/ovl/st0a/woods_boss.c` |
| `StgWoodsBossBlk.f84` | `part_b` (was `f84`) | field | `.team/m7-renameplan1fix1-r1-report.md` row 0a (st0a:207); sites: `src/ovl/st0a/woods_boss.c` |
| `StgWoodsBossBlk.f90` | `point_hits` (was `f90`) | field | `.team/m7-renameplan1fix1-r1-report.md` row 0a (st0a:208); sites: `src/ovl/st0a/woods_boss.c` |
| `St0aTail35C.fA` | `bomb_hi` (was `fA`) | field | `.team/m7-renameplan1fix1-r1-report.md` row 0a (st0a:100); sites: `src/ovl/st0a/near_actors.c` |
| `StgWoodsBossBlk.fA` | `flinch_damage` (was `fA`) | field | `.team/m7-renameplan1fix1-r1-report.md` row 0a (st0a:200); sites: `src/ovl/st0a/woods_boss.c` |
| `St0aRecView.fA4` | `steer_dir` (was `fA4`) | field | `.team/m7-renameplan1fix1-r1-report.md` row 0a (st0a:258); sites: `src/ovl/st0a/shots_and_particles.c` |
| `StgSparkTab.fC` | `tick` (was `fC`) | field | `.team/m7-renameplan1fix1-r1-report.md` row 0a (st0a:138); sites: `src/ovl/st0a/woods_boss.c` |
| `StgWoodsBossBlk.fE8` | `emitters` (was `fE8`) | field | `.team/m7-renameplan1fix1-r1-report.md` row 0a (st0a:209); sites: `src/ovl/st0a/woods_boss.c` |
| `StgWoodsBossBlk.fF0` | `hum_frames` (was `fF0`) | field | `.team/m7-renameplan1fix1-r1-report.md` row 0a (st0a:210); sites: `src/ovl/st0a/woods_boss.c` |
| `StgWoodsBossBlk.fF2` | `hp_message_flags` (was `fF2`) | field | `.team/m7-renameplan1fix1-r1-report.md` row 0a (st0a:211); sites: `src/ovl/st0a/woods_boss.c` |
| `StgWoodsBossBlk.fF4` | `point_hp_max` (was `fF4`) | field | `.team/m7-renameplan1fix1-r1-report.md` row 0a (st0a:212); sites: `src/ovl/st0a/woods_boss.c` |
| `StgWoodsBossBlk.fF6` | `blink` (was `fF6`) | field | `.team/m7-renameplan1fix1-r1-report.md` row 0a (st0a:213); sites: `src/ovl/st0a/woods_boss.c` |
| `StgWoodsBossBlk.fF8` | `hp_shown` (was `fF8`) | field | `.team/m7-renameplan1fix1-r1-report.md` row 0a (st0a:214); sites: `src/ovl/st0a/woods_boss.c` |

### m7-frenb3 r1 (row R4)

| Address | Name | Kind | Source |
|---|---|---|---|
| `StgScriptCur.f04` | `first_script` (was `f04`) | field | `.team/m7-renameplan1fix1-r1-report.md` row R4 (F163); sites: `src/ovl/st0a/shots_and_particles.c`, `src/ovl/st0d/boat_shop_scenes.c`, `src/ovl/st16/flight_actors_fx.c`, `src/ovl/st17/group_06_scripts.c`, `src/ovl/st17/scene_text_groups.c`, `src/ovl/st17/multi_phase_actor.c`, `src/ovl/st17/orbit_actor.c`, `src/ovl/st1a/actor_chaser.c` |
| `StgScriptCur.f08` | `second_script` (was `f08`) | field | `.team/m7-renameplan1fix1-r1-report.md` row R4 (F163); sites: `src/ovl/st0a/shots_and_particles.c`, `src/ovl/st0d/boat_shop_scenes.c`, `src/ovl/st16/flight_actors_fx.c`, `src/ovl/st17/group_06_scripts.c`, `src/ovl/st17/scene_text_groups.c`, `src/ovl/st17/multi_phase_actor.c`, `src/ovl/st17/orbit_actor.c`, `src/ovl/st1a/actor_chaser.c` |
| `StgScriptCur.f10` | `second_previous` (was `f10`) | field | `.team/m7-renameplan1fix1-r1-report.md` row R4 (F163); sites: `src/ovl/st0a/shots_and_particles.c`, `src/ovl/st0d/boat_shop_scenes.c`, `src/ovl/st16/flight_actors_fx.c`, `src/ovl/st17/group_06_scripts.c`, `src/ovl/st17/scene_text_groups.c`, `src/ovl/st17/multi_phase_actor.c`, `src/ovl/st17/orbit_actor.c`, `src/ovl/st1a/actor_chaser.c` |
| `StgScriptCur.f11` | `second_index` (was `f11`) | field | `.team/m7-renameplan1fix1-r1-report.md` row R4 (F163); sites: `src/ovl/st0a/shots_and_particles.c`, `src/ovl/st0d/boat_shop_scenes.c`, `src/ovl/st16/flight_actors_fx.c`, `src/ovl/st17/group_06_scripts.c`, `src/ovl/st17/scene_text_groups.c`, `src/ovl/st17/multi_phase_actor.c`, `src/ovl/st17/orbit_actor.c`, `src/ovl/st1a/actor_chaser.c` |
| `StgScriptCur.fC` | `first_value` (was `fC`) | field | `.team/m7-renameplan1fix1-r1-report.md` row R4 (F163); sites: `src/ovl/st0a/shots_and_particles.c`, `src/ovl/st0d/boat_shop_scenes.c`, `src/ovl/st16/flight_actors_fx.c`, `src/ovl/st17/group_06_scripts.c`, `src/ovl/st17/scene_text_groups.c`, `src/ovl/st17/multi_phase_actor.c`, `src/ovl/st17/orbit_actor.c`, `src/ovl/st1a/actor_chaser.c` |
| `StgScriptCur.fD` | `first_previous` (was `fD`) | field | `.team/m7-renameplan1fix1-r1-report.md` row R4 (F163); sites: `src/ovl/st0a/shots_and_particles.c`, `src/ovl/st0d/boat_shop_scenes.c`, `src/ovl/st16/flight_actors_fx.c`, `src/ovl/st17/group_06_scripts.c`, `src/ovl/st17/scene_text_groups.c`, `src/ovl/st17/multi_phase_actor.c`, `src/ovl/st17/orbit_actor.c`, `src/ovl/st1a/actor_chaser.c` |
| `StgScriptCur.fE` | `first_index` (was `fE`) | field | `.team/m7-renameplan1fix1-r1-report.md` row R4 (F163); sites: `src/ovl/st0a/shots_and_particles.c`, `src/ovl/st0d/boat_shop_scenes.c`, `src/ovl/st16/flight_actors_fx.c`, `src/ovl/st17/group_06_scripts.c`, `src/ovl/st17/scene_text_groups.c`, `src/ovl/st17/multi_phase_actor.c`, `src/ovl/st17/orbit_actor.c`, `src/ovl/st1a/actor_chaser.c` |
| `StgScriptCur.fF` | `second_value` (was `fF`) | field | `.team/m7-renameplan1fix1-r1-report.md` row R4 (F163); sites: `src/ovl/st0a/shots_and_particles.c`, `src/ovl/st0d/boat_shop_scenes.c`, `src/ovl/st16/flight_actors_fx.c`, `src/ovl/st17/group_06_scripts.c`, `src/ovl/st17/scene_text_groups.c`, `src/ovl/st17/multi_phase_actor.c`, `src/ovl/st17/orbit_actor.c`, `src/ovl/st1a/actor_chaser.c` |

### m7-frenb3 r1 (row R4F+)

| Address | Name | Kind | Source |
|---|---|---|---|
| `StgTimerRec.f0` | `frame` (was `f0`) | field | `.team/m7-renameplan2-r1-report.md` row R4F+ (hdr3:119–128); sites: `include/ovl/st0a_decls.h`, `src/ovl/st0a/shots_and_particles.c` |
| `StgTimerRec.f10` | `second_previous` (was `f10`) | field | `.team/m7-renameplan2-r1-report.md` row R4F+ (hdr3:119–128); sites: `include/ovl/st0a_decls.h`, `src/ovl/st0a/shots_and_particles.c` |
| `StgTimerRec.f11` | `second_index` (was `f11`) | field | `.team/m7-renameplan2-r1-report.md` row R4F+ (hdr3:119–128); sites: `include/ovl/st0a_decls.h`, `src/ovl/st0a/shots_and_particles.c` |
| `StgTimerRec.f14` | `row_table` (was `f14`) | field | `.team/m7-renameplan2-r1-report.md` row R4F+ (hdr3:119–128); sites: `include/ovl/st0a_decls.h`, `src/ovl/st0a/shots_and_particles.c` |
| `StgTimerRec.f4` | `first_script` (was `f4`) | field | `.team/m7-renameplan2-r1-report.md` row R4F+ (hdr3:119–128); sites: `include/ovl/st0a_decls.h`, `src/ovl/st0a/shots_and_particles.c` |
| `StgTimerRec.f8` | `second_script` (was `f8`) | field | `.team/m7-renameplan2-r1-report.md` row R4F+ (hdr3:119–128); sites: `include/ovl/st0a_decls.h`, `src/ovl/st0a/shots_and_particles.c` |
| `StgTimerRec.fC` | `first_value` (was `fC`) | field | `.team/m7-renameplan2-r1-report.md` row R4F+ (hdr3:119–128); sites: `include/ovl/st0a_decls.h`, `src/ovl/st0a/shots_and_particles.c` |
| `StgTimerRec.fD` | `first_previous` (was `fD`) | field | `.team/m7-renameplan2-r1-report.md` row R4F+ (hdr3:119–128); sites: `include/ovl/st0a_decls.h`, `src/ovl/st0a/shots_and_particles.c` |
| `StgTimerRec.fE` | `first_index` (was `fE`) | field | `.team/m7-renameplan2-r1-report.md` row R4F+ (hdr3:119–128); sites: `include/ovl/st0a_decls.h`, `src/ovl/st0a/shots_and_particles.c` |
| `StgTimerRec.fF` | `second_value` (was `fF`) | field | `.team/m7-renameplan2-r1-report.md` row R4F+ (hdr3:119–128); sites: `include/ovl/st0a_decls.h`, `src/ovl/st0a/shots_and_particles.c` |

### m7-frenb4 r1 (row hSTG)

| Address | Name | Kind | Source |
|---|---|---|---|
| `PlWorkPosArr.fC4` | `target_pos` (was `fC4`) | field | `.team/m7-renameplan2-r1-report.md` row hSTG (hdr5:56); sites: `include/ovl/stgrec.h`, `src/ovl/st0a/woods_boss.c` |
| `StgRecVec3Arr.f198` | `launch_pos` (was `f198`) | field | `.team/m7-renameplan2-r1-report.md` row hSTG (hdr5:47); sites: `include/ovl/stgrec.h`, `src/ovl/st0a/woods_boss.c` |
| `StgSpark.f8` | `radius` (was `f8`) | field | `.team/m7-renameplan2-r1-report.md` row hSTG (hdr4:199–207); sites: `include/ovl/stgrec.h`, `src/ovl/st0a/woods_boss.c` |
| `StgSpark.fA` | `x` (was `fA`) | field | `.team/m7-renameplan2-r1-report.md` row hSTG (hdr4:199–207); sites: `include/ovl/stgrec.h`, `src/ovl/st0a/woods_boss.c` |
| `StgSpark.fC` | `y` (was `fC`) | field | `.team/m7-renameplan2-r1-report.md` row hSTG (hdr4:199–207); sites: `include/ovl/stgrec.h`, `src/ovl/st0a/woods_boss.c` |
| `StgSpark.fE` | `z` (was `fE`) | field | `.team/m7-renameplan2-r1-report.md` row hSTG (hdr4:199–207); sites: `include/ovl/stgrec.h`, `src/ovl/st0a/woods_boss.c` |

### m7-frenb4 r1 (row hFX)

| Address | Name | Kind | Source |
|---|---|---|---|
| `StgFx.kind` | `flag` (was `kind`) | field | `.team/m7-renameplan2-r1-report.md` row hFX (hdr2:52–63); sites: `include/ovl/stgrec.h`, `src/ovl/st0a/woods_scenes_and_hopper.c`, `src/ovl/st0a/woods_boss.c`, `src/ovl/st0a/shots_and_particles.c`, `src/ovl/st0a/sprite_fx.c` |
| `StgFx.f2` | `kind` (was `f2`) | field | `.team/m7-renameplan2-r1-report.md` row hFX (hdr2:52–63); sites: `include/ovl/stgrec.h`, `src/ovl/st0a/woods_scenes_and_hopper.c`, `src/ovl/st0a/woods_boss.c`, `src/ovl/st0a/shots_and_particles.c` |
| `StgFx.f06` | `mask` (was `f06`) | field | `.team/m7-renameplan2-r1-report.md` row hFX (hdr2:52–63); sites: `include/ovl/stgrec.h`, `src/ovl/st0a/shots_and_particles.c` |
| `StgFx.f38` | `pos` (was `f38`) | field | `.team/m7-renameplan2-r1-report.md` row hFX (hdr2:52–63); sites: `include/ovl/stgrec.h`, `src/ovl/st0a/woods_boss.c`, `src/ovl/st0a/shots_and_particles.c` |
| `StgFxNode.kind` | `flag` (was `kind`) | field | `.team/m7-renameplan2-r1-report.md` row hFX (hdr4:34–49); sites: `include/ovl/stgrec.h`, `src/ovl/st0a/woods_scenes_and_hopper.c` |
| `StgFxNode.f2` | `kind` (was `f2`) | field | `.team/m7-renameplan2-r1-report.md` row hFX (hdr4:34–49); sites: `include/ovl/stgrec.h`, `src/ovl/st0a/woods_scenes_and_hopper.c` |

### m7-frenb4 r1 (row hTAIL)

| Address | Name | Kind | Source |
|---|---|---|---|
| `StgSubTail.f8` | `countdown` (was `f8`) | field | `.team/m7-renameplan2-r1-report.md` row hTAIL (hdr3:150–164; st17 uses checked); sites: `include/ovl/stgrec.h`, `src/ovl/st0a/near_actors.c` |
| `StgSubTail.fA` | `home_heading` (was `fA`) | field | `.team/m7-renameplan2-r1-report.md` row hTAIL (hdr3:150–164; st17 uses checked); sites: `include/ovl/stgrec.h`, `src/ovl/st0a/near_actors.c` |
| `StgTail348.f4` | `timer` (was `f4`) | field | `.team/m7-renameplan2-r1-report.md` row hTAIL (hdr3:136–149); sites: `include/ovl/stgrec.h`, `src/ovl/st0a/woods_scenes_and_hopper.c` |

### m7-frenb4 r1 (row T)

| Address | Name | Kind | Source |
|---|---|---|---|
| `StgFxView.f90` | `sample_x` (was `f90`) | field | `.team/m7-renameplan1fix1-r1-report.md` row T (st0a:241); sites: `src/ovl/st0a/shots_and_particles.c` |
| `StgFxView.f92` | `sample_y` (was `f92`) | field | `.team/m7-renameplan1fix1-r1-report.md` row T (st0a:242); sites: `src/ovl/st0a/shots_and_particles.c` |
| `StgFxView.f94` | `sample_z` (was `f94`) | field | `.team/m7-renameplan1fix1-r1-report.md` row T (st0a:243); sites: `src/ovl/st0a/shots_and_particles.c` |
| `StgFxView.f98` | `base_radius` (was `f98`) | field | `.team/m7-renameplan1fix1-r1-report.md` row T (st0a:246); sites: `src/ovl/st0a/shots_and_particles.c` |
| `StgFxView.f9A` | `frame_phase` (was `f9A`) | field | `.team/m7-renameplan1fix1-r1-report.md` row T (st0a:247); sites: `src/ovl/st0a/shots_and_particles.c` |

### m7-frenb4 r1 (row R2)

| Address | Name | Kind | Source |
|---|---|---|---|
| `StgChoiceTail.f16` | `turn_phase` (was `f16`) | field | `.team/m7-renameplan1fix1-r1-report.md` row R2 (F+§1); sites: `src/ovl/st0a/near_actors.c` |
| `StgSub348.fA` | `home_heading` (was `fA`) | field | `.team/m7-renameplan1fix1-r1-report.md` row R2 (F128–129); sites: `src/ovl/st0a/near_actors.c` |
| `StgSub348.f20` | `near_range` (was `f20`) | field | `.team/m7-renameplan1fix1-r1-report.md` row R2 (F128–129); sites: `src/ovl/st0a/near_actors.c` |
| `StgSubBox.f8` | `countdown` (was `f8`) | field | `.team/m7-renameplan1fix1-r1-report.md` row R2 (st03+§1); sites: `src/ovl/st0a/near_actors.c` |
| `StgSubBox.f14` | `box_extent_x` (was `f14`) | field | `.team/m7-renameplan1fix1-r1-report.md` row R2 (st03+§1); sites: `src/ovl/st0a/near_actors.c` |
| `StgSubBox.f16` | `box_extent_z` (was `f16`) | field | `.team/m7-renameplan1fix1-r1-report.md` row R2 (st03+§1); sites: `src/ovl/st0a/near_actors.c` |
| `StgSubBox.f1E` | `state_after_turn` (was `f1E`) | field | `.team/m7-renameplan1fix1-r1-report.md` row R2 (st03+§1); sites: `src/ovl/st0a/near_actors.c` |

### m7-frenb4 r1 (row hSR)

| Address | Name | Kind | Source |
|---|---|---|---|
| `SceneRec.f00` | `active` (was `f00`) | field | `.team/m7-renameplan2-r1-report.md` row hSR (hdr4:282); sites: `include/scenerec.h`, `src/ovl/st0a/woods_boss.c`, `src/pc/functest/Hud_step.c` |
| `SceneRec.f09` | `second_selector` (was `f09`) | field | `.team/m7-renameplan2-r1-report.md` row hSR (hdr4:282); sites: `include/scenerec.h`, `src/ovl/st0a/woods_scenes_and_hopper.c`, `src/ovl/st0a/shots_and_particles.c` |
| `SceneRec.f10` | `record_frames` (was `f10`) | field | `.team/m7-renameplan2-r1-report.md` row hSR (hdr4:282); sites: `include/scenerec.h`, `src/ovl/st0a/shots_and_particles.c` |
| `SceneRec.fA4` | `script_record` (was `fA4`) | field | `.team/m7-renameplan2-r1-report.md` row hSR (hdr2:97–115); sites: `include/scenerec.h`, `src/ovl/st0a/woods_scenes_and_hopper.c` |
