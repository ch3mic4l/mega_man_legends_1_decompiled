# Naming log: st0f

Part of `docs/naming-log.md` (split by tools/namingsplit.py, m7-namesplit1): the per-task `## ` sections that name st0f most (general: none), in the old order. A new section goes at the end of the part of the unit the task changed most.

## m7-remh0 r1 st0f naming (2026-11-11)

`func_80103A74` becomes `Stg_step_player_turn_sequence` through the symbols and definition. `pl` becomes `player`. The existing behaviour summary, R1 evidence and signed-load comment remain; body forms, declaration types and shared field spellings stay.

## m7-stgsingle34 r1

### m7-stgsingle34 r1: st0f entry transition

`st0f:func_80100E3C` -> `Stg_step_city_hall_entry_transition` (280 B), the m7-stgsingle4 r1 proposal. The state byte, count gate, two spawn lists and flag 0x1FF cover entry transitions; the older m7-stgsingle3 return-only name is superseded. Identifier-only; existing comment and locals retained.

### m7-stgsingle34 r1: palette16

`st00:func_80119580` -> `Stg_anim_palette16_step` (460 B), m7-frc2 proposal (`docs/hard/hard-m7-frc2.md`), supersedes m7-retry5a palette_fade: the unflagged path copies rather than fades. MATCHING (restored by m7-stgsingle34fix r1): the original D5 citation is valid. Same-file Stg_sprite_fx_fade_shrink (0x80118EF4) has the same 0x20 frame, ra at 0x18 and untouched sp+0x10..0x17; Frame R1 permits its signed-narrow frame as a sibling (11-07 rule; docs/hard/hard-m7-frc2.md:13). Original executable body retained; the erroneous demotion is reversed.

## m7-namepass1 r1

| Address | Name | Evidence |
|---|---|---|
| `0x8010383C` | `Stg_near_stand_anim` | Behaviour (m7-namepass1 r1). Near-actor stand and idle handlers store the result in fAC. Returns animation index 1 for low-byte kind 0x11 and 0 otherwise. All 13 in-scope copies have the same 16 linked bytes. |

## m7-namepass4 r1

| Address | Name | Evidence |
|---|---|---|
| `st0f 0x80100354` | `St0f_idle_area_entry_4D24_1` (was `func_80100354`) | Behaviour: Slot 1 of the area list table D_80104D24 returns without spawning a list. |
| `st0f 0x80100458` | `St0f_idle_area_entry_4D34_1` (was `func_80100458`) | Behaviour: Slot 1 of the area list table D_80104D34 returns without spawning a list. |
| `st0f 0x8010052C` | `St0f_idle_area_entry_4D44_1` (was `func_8010052C`) | Behaviour: Slot 1 of the area list table D_80104D44 returns without spawning a list. |
| `st0f 0x80100630` | `St0f_idle_area_entry_4D54_1` (was `func_80100630`) | Behaviour: Slot 1 of the area list table D_80104D54 returns without spawning a list. |
| `st0f 0x80100734` | `St0f_idle_area_entry_4D64_1` (was `func_80100734`) | Behaviour: Slot 1 of the area list table D_80104D64 returns without spawning a list. |
| `st0f 0x80100838` | `St0f_idle_area_entry_4D74_1` (was `func_80100838`) | Behaviour: Slot 1 of the area list table D_80104D74 returns without spawning a list. |

## m7-namepass12 r1
- `Stg_near_actor_run` uses `St0f_near_actor_handlers`. The f08 selector dispatches the actor. Named slots include [0] Stg_near_actor_init, [1] Stg_near_actor_step, [2] Stg_near_actor_release.
- `Stg_near_actor_step` uses `St0f_near_actor_mode_handlers`. The f09 selector dispatches the actor. Named slots include [0] Stg_idle_run, [1] Stg_near_mode1_run, [2] Stg_near_mode2_run, [3] Stg_wander_run.
- `Stg_idle_run` uses `St0f_idle_state_handlers`. The state selector dispatches the actor. Named slots include [0] Stg_idle_wait_start, [1] Stg_idle_wait, [2] Stg_idle_action_end, [3] Stg_idle_anim_wait.
- `Stg_near_mode1_run` uses `St0f_near_mode1_state_handlers`. The state selector dispatches the actor. Named slots include [0] Stg_near_mode1_begin, [1] Stg_near_mode1_pick, [2] Stg_near_mode1_walk, [3] Stg_near_mode1_wait.
- `Stg_near_mode2_run` uses `St0f_near_mode2_state_handlers`. The state selector dispatches the actor. Named slots include [0] Stg_near_mode2_begin, [1] Stg_near_mode2_pick, [2] Stg_near_mode2_walk, [3] Stg_turn_step.
- `Stg_wander_run` uses `St0f_wander_state_handlers`. The state selector dispatches the actor. Named slots include [0] Stg_wander_init, [1] Stg_wander_pick, [2] Stg_wander_walk, [3] Stg_wander_wait.
- `Stg_near_mode4_run` uses `St0f_near_mode4_step_handlers`. The sub.cnt selector dispatches the actor. Named slots include [0] Stg_near_mode4_face_begin, [1] Stg_near_mode4_face_track, [2] Stg_near_mode4_face_anim_wait, [3] Stg_near_mode4_face_end.
- `Stg_near_mode5_run` uses `St0f_near_mode5_step_handlers`. The sub.cnt selector dispatches the actor. Named slots include [0] Stg_near_mode5_face_begin, [1] Stg_near_mode5_face_track, [2] Stg_near_mode5_face_end.
- `Stg_near_mode6_run` uses `St0f_near_mode6_step_handlers`. The sub.cnt selector dispatches the actor. Named slots include [0] Stg_near_mode6_begin, [1] Stg_near_mode4_face_track, [2] Stg_near_mode4_face_anim_wait, [3] Stg_near_mode4_face_end.
- `Stg_near_mode8_run` uses `St0f_near_mode8_step_handlers`. The sub.cnt selector dispatches the actor. Named slots include [0] Stg_near_mode8_face_begin, [1] Stg_near_mode8_face_track, [2] Stg_near_mode8_face_end.

## m7-namepass12fix1 r1

Unit-prefix 10 family data names for the shared PC symbol set. Function names and body forms are preserved.
- `0x80105EEC`: `St0f_idle_state_handlers` mirrors `Stg_idle_state_handlers` (family).
- `0x80105EBC`: `St0f_near_actor_handlers` mirrors `Stg_near_actor_handlers` (family).
- `0x80105EC8`: `St0f_near_actor_mode_handlers` mirrors `Stg_near_actor_mode_handlers` (family).
- `0x80105F3C`: `St0f_near_mode1_state_handlers` mirrors `Stg_near_mode1_state_handlers` (family).
- `0x80105FD8`: `St0f_near_mode2_state_handlers` mirrors `Stg_near_mode2_state_handlers` (family).
- `0x801060A0`: `St0f_near_mode4_step_handlers` mirrors `Stg_near_mode4_step_handlers` (family).
- `0x801060B0`: `St0f_near_mode5_step_handlers` mirrors `Stg_near_mode5_step_handlers` (family).
- `0x801060BC`: `St0f_near_mode6_step_handlers` mirrors `Stg_near_mode6_step_handlers` (family).
- `0x801060E8`: `St0f_near_mode8_step_handlers` mirrors `Stg_near_mode8_step_handlers` (family).
- `0x80106034`: `St0f_wander_state_handlers` mirrors `Stg_wander_state_handlers` (family).

## m7-namepass15 r1

One name stem per stage-shared role across st00..st1e (data `St<NN>_<stem>`). Rows: [docs/naming/st0f.md](../naming/st0f.md#m7-namepass15-r1).

- `D_80105E40` -> `St0f_near_walk_speeds` (role `near_walk_speeds`; identifier-only).
- `D_80105EFC` -> `St0f_idle_wait_delays` (role `idle_wait_delays`; identifier-only).
- `D_801060D4` -> `St0f_near_mode7_step_handlers` (role `near_mode7_step_handlers`; identifier-only).
- `D_801061A0` -> `St0f_talk_camera_target` (role `talk_camera_target`; identifier-only).
- `D_801061B0` -> `St0f_second_talk_camera_target` (role `second_talk_camera_target`; identifier-only).

## m7-namepass30 r1

City Hall checks scene flag 0x1FF twice. While it is clear, the entry selects one of four handlers. When it is set, the area selects a four-handler row and the entry selects its handler. Areas 11 through 15 share the idle row. [Reader and linked table entries](../naming/st0f.md#m7-namepass30-r1).

The flag-gated spawn and the entry transition each pass a single record to `Scene_spawn_preserving_slot`. Areas 0 and 1 each have an entry 2 descriptor that supplies a count and a pointer to 20-byte spawn records.

Areas 0 and 1 each have their own entry 0 spawn list. Areas 2 and 3 share an entry 2 list. At entry 3, area 0 has its own list, and the pairs 2–3, 4–5 and 6–7 each share one. Each descriptor points to exactly as many 20-byte records as its count specifies.

At entry 0, areas 2–5 share one spawn list and areas 6–7 share another. Areas 8, 9 and 10 use separate lists. At entry 2, areas 4–5 share a four-record list and areas 6–7 share a five-record list.

The six remaining descriptor and record pairs belong to entries 2 and 3 of areas 8, 9 and 10.

City Hall entries 0 through 3 each have one initial spawn. Their trigger lists contain 3, 1, 2 and 2 active records, respectively. The sentinel occupies the last complete record in all eight arrays.

Twelve class-0x20 actor kinds share a single subtype entry for `Stg_near_actor_run`. Kinds 0x13 and 0x26 also dispatch other subtypes. The class-0x20 row for kind 0x1D and the class-0x40 row for kind 0x06 each contain one null pointer.

The player-turn state table has one target. The three NPC kind handlers cover the talk request, facing the player and setting flag 0x204, and City Hall message 0x21.

## m7-gname8 r1

Named five City Hall and five museum globals. The stage effect loop indexes the table at scratchpad +0x64 by kind. Six actor or display initializers set the +0x10 address that the target search passes to the reach probe. The entry transition supplies one spawn record, while each museum gallery selects a spawn list by score band. See the st0f and st1c naming tables for the writers and readers.

## m7-frenb4 r1 (row hTAIL)

Field rename batch 4, row hTAIL of the approved plans (`.team/m7-renameplan1fix1-r1-report.md`, `.team/m7-renameplan2-r1-report.md`: "Rename rows"; merged dispatch order of plan 2): 2 member(s) of `StgSubTail` renamed with the NAMEABLE map only (sites from a scoped `rename_field` resolver dry run per type copy at 292b2109b9; name rows in `docs/naming/st0f.md`). No PS1 byte changes.

## m7-frenb4 r1 (row R2)

Field rename batch 4, row R2 of the approved plans (`.team/m7-renameplan1fix1-r1-report.md`, `.team/m7-renameplan2-r1-report.md`: "Rename rows"; merged dispatch order of plan 2): 6 member(s) of `StgSub348`, `StgSubBox` renamed with the NAMEABLE map only (sites from a scoped `rename_field` resolver dry run per type copy at 292b2109b9; name rows in `docs/naming/st0f.md`). No PS1 byte changes.

## m7-filenames2 r1 (2026-12-20): file renames

Every address-named source file of st0f gets a descriptive name (user 2026-12-20; docs/naming.md "File names"), with `tools/rename.py file`; renaming only ([P20c]).

| Old | New | Why |
|---|---|---|
| `src/ovl/st0f/text_80103F60.c` | `src/ovl/st0f/talk_npcs.c` | the talking NPCs of the City Hall return room and their dialogue choices | <!-- rename:keep -->

## m7-textnames1 r1 (file name, 2.0)

The first source file of st0f renamed (`docs/naming.md` "File names"; `tools/rename.py file`, path-only). A bare `text.c` in an older row of this
file or of `docs/naming/st0f.md` is this file:

| Old | New | Why |
|---|---|---|
| `src/ovl/st0f/text.c` | `src/ovl/st0f/area_spawns_and_near_actors.c` | the area spawn lists, the near actors and the turn sequence |
