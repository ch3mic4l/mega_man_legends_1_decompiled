# Near-row floor pass, m7-opusform4 r1

Six near rows or families. "Lines" are differing lines of one function's object code, measured with a scratch harness in MJS (each trial
compiled through the unit's own pipeline and compared with that function's target assembly). `make check` is the proof for the promoted ones.

| Row, function, unit | Before | Result | What did it |
|---|---:|---|---|
| F176/F188/F196/F198 `Stg_launch_from_third_point` (st0a, st0c, st10, st11) | 6 | 0 lines, refused (OF4-Q1 (a), below): stays FUNCTIONAL, PS1 build unchanged | `rot = rot` after the last call. |
| F149 `St05_step_dash_to_point_face_player` (st05) | 4 | FAKEMATCH(ps1-split) | The turn is masked with `& 0xFFF` in each arm and divided once after the join. The byte-offset casts became `St05RouteState` / `St05LandingRec` fields. |
| F095 `Start_bar_draw` (main) | 4 (f1 form) | MATCHING | The first quad's `uv0`, `uv1`, `uv2` stores come after the `clut` store. They share `$v0`, so sched2 floats them up. Earlier sweeps moved only `uv2`. |
| F108 `Model_draw_jointed_unflagged` (main) | 6 | Not done: lane6's claim m7-oldaspsx1 held it at the start; lane6 promoted it to FAKEMATCH(frame-pad) at aspsx 2.34 (`afc4945cf3`) | |
| F115 `func_80031D5C` (main) | 7 | **FAKEMATCH(narrow-latch)** since m7-of4latch1 (OF4-Q2 (a), below) | `s16` locals for the delta and the step (`s32` parameters), and the last test written `(s16)limit > 0x1000 - delta`. About 170 + 150 forms with a full-width `step`: best 7 (the result takes `a2` and `limit` moves to `a3`). |
| F175/F187/F195 `Stg_track_player_pitch` (st0a, st0c, st10) | 17 | FUNCTIONAL again (m7-opusform4fix1: the promoted form used a one-field view of +0x348, refused by [M34]) | `s16` angles tested as `0 <= a && a < 0x800`, and `second` read before `first` in the first branch. The +0x308 pointer is held across the step calls, as in st11. |

## Launch family: forms tried (st0a copy, all at 260 B unless noted)

- Best 6 lines without the self-copy: byte-quad clears, early return, `goto`, empty `if`, seven control-flow shapes, `volatile` accesses,
  carry temps, store orders, F1 blocks at every position, a second pointer `n = rec` at four places. D12 duplicate arms around the call: 9 to 30.
- A scalar self-assignment after the call: 5 (adds code). A whole `rot` or `pos` self-copy in the arm: **0**. The same after the if/else join: 9, 288 B.
- Cause: the block copy is in the greg dump and gone in the sched2 dump. Until then the record pointer is live past the call, so the tail
  keeps addressing it through `s0`; without it the tail uses `a0`. That cc1 drops it as a no-op copy is an inference, not traced.

## OF4-Q2 (answered: (a), see "Rulings")

May `func_80031D5C` (112 B) keep `s16 step = limit;`? The return value is a halfword in the original (`sll`/`sra` 16 on the result) and every
use of `limit` is sign-extended from 16 bits. Against it: [M14] and [P13] refuse narrow copies, and `limit` is a full-width parameter, so
narrow-latch's "provably fits" (P-Q1) does not hold. devicelint D20 does not look at parameters, so its silence is no clearance.
If yes: which class? The FUNCTIONAL body held the form when this was asked.

## OF4-Q1 (answered: (a), see "Rulings")

May `Stg_launch_from_third_point` (four copies, 260 B each) use `((StgMove *)rec)->rot = ((StgMove *)rec)->rot;` after its last call?
Its sibling `Stg_launch_from_second_point`, already MATCHING C, ends with that same statement, but there it emits eight instructions
(`lwl`/`lwr`/`swl`/`swr`, st0a disassembly). Here it leaves none, so the asm gives no direct evidence for it. Against it also: [M32] and
devicelint D2 refuse a bare `x = x;`. If yes: MATCHING or a FAKEMATCH class of its own?
The FUNCTIONAL bodies already hold the form, so a yes is a one-line change in each of the four files.

## Rulings (user 2026-12-04; m7-of4latch1)

- **OF4-Q1 (a):** `Stg_launch_from_third_point` (4 copies) stays FUNCTIONAL; a bare `rot = rot;` stays refused (D2, [M32]).
  Superseded for this family by **RULES-Q1 (a)** (user 2026-12-13): the four copies were promoted to FAKEMATCH(self-assign), body
  unchanged (m7-selfassign1); a self-assignment anywhere else stays refused.
- **OF4-Q2 (a):** `func_80031D5C` may be FAKEMATCH(narrow-latch) only if every caller provably passes a `limit` that fits s16. All do
  (table), so it was promoted with its body unchanged.

### Callers of func_80031D5C

A scan of the 46 ELFs `make check` proves byte-identical (main, logo, 44 overlays; MJS 261204-145531-9867dd at `5543502d18`) found 209 `jal`s to it,
all in the stage overlays. For each it took the last write to `a2` before the call takes effect (delay slot included). No direct branch target or
control transfer lies between that write and the call. No `j` to it, no data word with its address and no `lui`/`addiu` pair forming it exists.
Each `lh` or `lb` sign-extends, so the value fits s16 whatever the field's writers store. The 209 calls pair one to one with the C call sites.

| Caller | Calls | Sites in `src/ovl/` | Source of `limit` | Range | Fits s16 | Asm of `a2` |
|---|---:|---|---|---|---|---|
| `Stg_near_mode1_leg_end_turn` | 18 | st03/near_actors.c:2170, st04/area_spawns_and_near_actors.c:1447, st05/near_actors.c:996, st06/near_actors.c:1130, st08/near_actors.c:692, st0a/near_actors.c:1368, st0b/scene_and_near_actors.c:3654, st0c/subgate_scene_and_near_actors.c:1734, st0d/near_actors_and_awards.c:728, st0f/area_spawns_and_near_actors.c:923, st10/area_spawns_and_near_actors.c:1494, st11/area_spawns_and_near_actors.c:1104, st12/near_actor_modes.c:498, st13/objects_and_actors.c:2598, st19/near_actors_and_gun_foes.c:695, st1a/near_actor_modes.c:1043, st1b/near_actor_modes.c:411, st1c/museum.c:505 | constant 0x40 | 64 | yes | `li 0x40` |
| `Stg_near_mode1_turn_around` | 18 | st03/near_actors.c:2157, st04/area_spawns_and_near_actors.c:1433, st05/near_actors.c:982, st06/near_actors.c:1117, st08/near_actors.c:679, st0a/near_actors.c:1355, st0b/scene_and_near_actors.c:3641, st0c/subgate_scene_and_near_actors.c:1721, st0d/near_actors_and_awards.c:715, st0f/area_spawns_and_near_actors.c:910, st10/area_spawns_and_near_actors.c:1481, st11/area_spawns_and_near_actors.c:1090, st12/near_actor_modes.c:485, st13/objects_and_actors.c:2585, st19/near_actors_and_gun_foes.c:682, st1a/near_actor_modes.c:1030, st1b/near_actor_modes.c:398, st1c/museum.c:492 | constant 0x40 | 64 | yes | `li 0x40` |
| `Stg_near_mode1_turn_home` | 18 | st03/near_actors.c:2224, st04/area_spawns_and_near_actors.c:1500, st05/near_actors.c:1049, st06/near_actors.c:1183, st08/near_actors.c:745, st0a/near_actors.c:1421, st0b/scene_and_near_actors.c:3709, st0c/subgate_scene_and_near_actors.c:1786, st0d/near_actors_and_awards.c:780, st0f/area_spawns_and_near_actors.c:979, st10/area_spawns_and_near_actors.c:1550, st11/area_spawns_and_near_actors.c:1163, st12/near_actor_modes.c:554, st13/objects_and_actors.c:2651, st19/near_actors_and_gun_foes.c:748, st1a/near_actor_modes.c:1096, st1b/near_actor_modes.c:469, st1c/museum.c:559 | constant 0x40 | 64 | yes | `li 0x40` |
| `Stg_wander_turn` | 18 | st03/near_actors.c:2693, st04/area_spawns_and_near_actors.c:1964, st05/near_actors.c:1494, st06/near_actors.c:1626, st08/near_actors.c:1206, st0a/near_actors.c:1894, st0b/scene_and_near_actors.c:4181, st0c/subgate_scene_and_near_actors.c:2230, st0d/near_actors_and_awards.c:1250, st0f/area_spawns_and_near_actors.c:1442, st10/area_spawns_and_near_actors.c:2029, st11/area_spawns_and_near_actors.c:1652, st12/near_actor_modes.c:1020, st13/objects_and_actors.c:3108, st19/near_actors_and_gun_foes.c:1218, st1a/near_actor_modes.c:1552, st1b/near_actor_modes.c:942, st1c/museum.c:1023 | constant 0x40 | 64 | yes | `li 0x40` |
| `Stg_turn_step` | 18 | st03/near_actors.c:2415, st04/area_spawns_and_near_actors.c:1681, st05/near_actors.c:1216, st06/near_actors.c:1359, st08/near_actors.c:925, st0a/near_actors.c:1613, st0b/scene_and_near_actors.c:3900, st0c/subgate_scene_and_near_actors.c:1964, st0d/near_actors_and_awards.c:971, st0f/area_spawns_and_near_actors.c:1161, st10/area_spawns_and_near_actors.c:1739, st11/area_spawns_and_near_actors.c:1358, st12/near_actor_modes.c:745, st13/objects_and_actors.c:2831, st19/near_actors_and_gun_foes.c:939, st1a/near_actor_modes.c:1282, st1b/near_actor_modes.c:658, st1c/museum.c:740 | `(s8)f0F` | -128..127 | yes | `lb +0xF` |
| `Stg_near_mode4_face_end` | 18 | st03/near_actors.c:2836, st04/area_spawns_and_near_actors.c:2108, st05/near_actors.c:1639, st06/near_actors.c:1762, st08/near_actors.c:1348, st0a/near_actors.c:2037, st0b/scene_and_near_actors.c:4323, st0c/subgate_scene_and_near_actors.c:2367, st0d/near_actors_and_awards.c:1394, st0f/area_spawns_and_near_actors.c:1585, st10/area_spawns_and_near_actors.c:2174, st11/area_spawns_and_near_actors.c:1800, st12/near_actor_modes.c:1166, st13/objects_and_actors.c:3252, st19/near_actors_and_gun_foes.c:1361, st1a/near_actor_modes.c:1688, st1b/near_actor_modes.c:1081, st1c/museum.c:1166 | `sub.f6` (s16) | s16 | yes | `lh +0x34E` |
| `Stg_near_mode5_face_end` | 18 | st03/near_actors.c:2917, st04/area_spawns_and_near_actors.c:2189, st05/near_actors.c:1720, st06/near_actors.c:1841, st08/near_actors.c:1429, st0a/near_actors.c:2118, st0b/scene_and_near_actors.c:4404, st0c/subgate_scene_and_near_actors.c:2446, st0d/near_actors_and_awards.c:1475, st0f/area_spawns_and_near_actors.c:1666, st10/area_spawns_and_near_actors.c:2255, st11/area_spawns_and_near_actors.c:1881, st12/near_actor_modes.c:1247, st13/objects_and_actors.c:3333, st19/near_actors_and_gun_foes.c:1442, st1a/near_actor_modes.c:1767, st1b/near_actor_modes.c:1160, st1c/museum.c:1247 | `sub.f6` (s16) | s16 | yes | `lh +0x34E` |
| `Stg_near_mode7_face_end` | 18 | st03/near_actors.c:3101, st04/area_spawns_and_near_actors.c:2371, st05/near_actors.c:1905, st06/near_actors.c:2008, st08/near_actors.c:1609, st0a/near_actors.c:2301, st0b/scene_and_near_actors.c:4587, st0c/subgate_scene_and_near_actors.c:2609, st0d/near_actors_and_awards.c:1658, st0f/area_spawns_and_near_actors.c:1851, st10/area_spawns_and_near_actors.c:2434, st11/area_spawns_and_near_actors.c:2070, st12/near_actor_modes.c:1428, st13/objects_and_actors.c:3516, st19/near_actors_and_gun_foes.c:1624, st1a/near_actor_modes.c:1932, st1b/near_actor_modes.c:1336, st1c/museum.c:1429 | `sub.f6` (s16) | s16 | yes | `lh +0x34E` |
| `Stg_near_mode8_face_end` | 18 | st03/near_actors.c:3160, st04/area_spawns_and_near_actors.c:2436, st05/near_actors.c:1971, st06/near_actors.c:2064, st08/near_actors.c:1667, st0a/near_actors.c:2359, st0b/scene_and_near_actors.c:4645, st0c/subgate_scene_and_near_actors.c:2667, st0d/near_actors_and_awards.c:1718, st0f/area_spawns_and_near_actors.c:1909, st10/area_spawns_and_near_actors.c:2500, st11/area_spawns_and_near_actors.c:2138, st12/near_actor_modes.c:1495, st13/objects_and_actors.c:3576, st19/near_actors_and_gun_foes.c:1682, st1a/near_actor_modes.c:1987, st1b/near_actor_modes.c:1401, st1c/museum.c:1487 | `sub.f6` (s16) | s16 | yes | `lh +0x34E` |
| `Stg_near_mode2_turn_around` | 18 | st03/near_actors.c:2451, st04/area_spawns_and_near_actors.c:1717, st05/near_actors.c:1252, st06/near_actors.c:1394, st08/near_actors.c:962, st0a/near_actors.c:1650, st0b/scene_and_near_actors.c:3937, st0c/subgate_scene_and_near_actors.c:2000, st0d/near_actors_and_awards.c:1008, st0f/area_spawns_and_near_actors.c:1198, st10/area_spawns_and_near_actors.c:1776, st11/area_spawns_and_near_actors.c:1395, st12/near_actor_modes.c:782, st13/objects_and_actors.c:2868, st19/near_actors_and_gun_foes.c:976, st1a/near_actor_modes.c:1318, st1b/near_actor_modes.c:695, st1c/museum.c:777 | `f350` (s16) | s16 | yes | `lh +0x350` |
| `Flutter_restore_talk_actor_heading` | 1 | st1b/walker_talk_actor.c:877 | `turn_rate` (s16) | s16 | yes | `lh +0x4E6` |
| `St06_end_city_hall_contribution_dialogue` | 1 | st06/contribution_dialogue.c:295 | `f64` (s16) | s16 | yes | `lh +0x64` |
| `St06_select_city_hall_contribution_dialogue` | 1 | st06/contribution_talkers.c:597 | `f64` (s16) | s16 | yes | `lh +0x64` |
| `St06_turn_to_player_then_post_request` | 1 | st06/talk_npc_13.c:283 | `f64` (s16) | s16 | yes | `lh +0x64` |
| `Stg_roaming_npc_step` | 10 | st03/talk_npcs.c:363, st05/talk_npcs.c:549, st06/roaming_npcs.c:156, st08/near_actors.c:2526, st0a/roaming_npcs.c:398, st0c/turning_and_leashed_actors.c:162, st10/npcs_and_shooters.c:292, st11/npcs_and_shooters.c:270, st12/npcs_and_leash_obj.c:273, st1b/npcs_and_scene_anims.c:174 | `f64` (s16) | s16 | yes | `lh +0x64` |
| `Stg_step_forest_dialog_lead` | 1 | st03/forest_dialog_lead.c:317 | `f64` (s16) | s16 | yes | `lh +0x64` |
| `Stg_step_player_turn_sequence` | 1 | st0f/area_spawns_and_near_actors.c:2098 | `f64` (s16) | s16 | yes | `lh +0x64` |
| `Stg_talker_turn_back_release_513C` | 1 | st06/near_actors.c:2378 | `f64` (s16) | s16 | yes | `lh +0x64` |
| `Stg_talker_turn_back_release_51A4` | 1 | st06/contribution_talkers.c:475 | `f64` (s16) | s16 | yes | `lh +0x64` |
| `Stg_talker_turn_back_release_53DC` | 1 | st06/path_movers_and_talkers.c:1006 | `f64` (s16) | s16 | yes | `lh +0x64` |
| `Stg_talker_turn_back_release_5424` | 1 | st06/talk_npc_13.c:312 | `f64` (s16) | s16 | yes | `lh +0x64` |
| `Stg_talker_turn_to_player_request_513C` | 1 | st06/near_actors.c:2346 | `f64` (s16) | s16 | yes | `lh +0x64` |
| `Stg_talker_turn_to_player_request_51A4` | 1 | st06/contribution_talkers.c:444 | `f64` (s16) | s16 | yes | `lh +0x64` |
| `Stg_talker_turn_to_player_request_53DC` | 1 | st06/path_movers_and_talkers.c:977 | `f64` (s16) | s16 | yes | `lh +0x64` |
| `Stg_walker_step` | 6 | st03/walkers.c:379, st08/walkers_and_painter.c:1003, st10/walker_and_shots.c:285, st12/walker_route_actor.c:261, st13/walker.c:333, st1b/walker_talk_actor.c:128 | `f64` (s16) | s16 | yes | `lh +0x64` |
