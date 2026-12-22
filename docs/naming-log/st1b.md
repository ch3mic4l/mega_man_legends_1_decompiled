# Naming log: st1b

Part of `docs/naming-log.md` (split by tools/namingsplit.py, m7-namesplit1): the per-task `## ` sections that name st1b most (general: none), in the old order. A new section goes at the end of the part of the unit the task changed most.

## m7-f15ca2 r1

| Function | Unit | Comment | Locals/parameters renamed | Names given |
| --- | --- | --- | --- | --- |
| `func_80110C64` | `ovl/st05/text_80110214.c` | rewritten, short (the st1b `func_80105408` wording) | `h` is `height` | none |
| `func_8010C5C4` | `ovl/st06/text_80107B94.c` | rewritten, short (the st1b `func_80105408` wording) | `h` is `height` | none |
| `func_801040D0` | `ovl/st11/text.c` | rewritten, short (the st1b `func_80105408` wording) | `h` is `height` | none |

None is renamed: like the m7-f15ca1 rows, each is the init of a stage object whose kind the code does not show.

## m7-retry28b r1

| function | file | name | locals / parameters | globals / fields |
|---|---|---|---|---|
| `func_80104FE4` | `ovl/st1b/text_801022D4.c` | none (step 0 of D_8010E6EC; what the record is, is not known) | `sub_words` -> `group` (the table's `St1bGroupFn` passes `&obj->f328`); the step-1 / step-2 siblings `func_80105078`, `func_801050E8` take `group` / `unused_group` the same way | none |

## m7-stgapply21 r1

Stage families of 4+ copies, under ruling 23 (live claims only); a second master merge (cdb4ac94dd) after swfix m7-d16sweep4 landed. Every rename is byte-identical (`make check`), and each family was renamed in one commit with all of its copies. Copies found by a full-extent `dupes.mask_function` hash over every ELF function above 16 B and confirmed by the same calls in order.
- **Completions:** `Stg_actor_setup` (st14, st1d; the comments now say the actor starts 0x20 lower, negative Y is up), `Stg_near_mode2_walk` (st04; family at 18), `Stg_particle_emitter_spawn_warmed` (st17; row 6987's proposal, family at 7).
- **New family:** `Stg_script_cursor1_select` / `Stg_script_cursor2_select` (st13, st19).
- **Skipped (live claims):** `Stg_throwable_fly` (st09, st13: renamed, then reverted in 7b8cc29de1, because both copies are FAKEMATCH and their registry rows in `src/pc/functest/main.c` are under m7-stgapply18 / m7-stgapply20 / m7-d16sweep5); item 1 (`Stg_actor_wait_or_wake`, `Stg_actor_wander_walk`: st00 scene_cues.c under m7-stgapply12 / m7-stgapply17, st09 text.c under m7-d16sweep5); row 8040; the 96 B st03/st1b flag-set (m7-stgapply19, m7-mainname15fix); `Stg_interactive_object_state` (m7-d16sweep5); `Stg_roaming_npc_step` (m7-stgapply19, m7-stgapply12).
- **Skipped (need a name per copy):** st1d func_8010965C (st1d already has `Stg_chase_player_timed`); the two-per-overlay copies of `Stg_step_scheduled_animation` (st15, st1b, st1e), `Stg_start_animation_17` / `_19` (st1b) and the 88 B st1b/st1e group.
- **Review notes on m7-stgapply16 r1:** addendum in `.team/m7-stgapply16-r1-report.md`; the st00 functest headers now describe the D16 store (0497013997, 007af749ac).

## m7-stgapply22 r1

BASE 79bb74938b (Step 0 master merge). Reviewed 2- and 3-copy stage family proposals applied as renames, and new families named,
under ruling 23 (live claims only). Every family's copies were checked by the full-ELF-extent masked hash (`dupes.mask_function`
over every function symbol above 16 B in `build/us/ovl/*.elf` and `build/us/main.elf`): no other copy. Each rename is
byte-identical (`make check`), every copy of a family in one commit.
- `Stg_talk_object_step` (st03 8010E198, st1b 80106F04; 360 B; the m7-stgpair9 r1 proposal).
- `Stg_actor_init_on_floor` (st03 8010E300, st1b 8010706C; 168 B; the m7-stgpair8 r1 proposal); functests renamed with them (`src/pc/functest/st03_Stg_actor_init_on_floor.c`, `st1b_Stg_actor_init_on_floor.c`, both PASS).
- `Stg_track_actor_frame_update` (st1b 80109B84, st1e 80102DE0; 108 B; the m7-stgpair10 r1 proposal); the local `kind` (it holds f09, the phase) is `phase`.
- `MainGate_init_kind_36_common`, `MainGate_init_kind_37_common` (st1a 8012742C, 8012800C; 96 B; new family, named here).
- `St03_spawn_area_list_22_a`, `St03_spawn_area_list_22_b` (st03 8010156C, 80101638; 68 B; new family, named here; 9 declaration files of st03 follow).
- `St02_scene_update_actor_a`, `_b`, `_c` (st02 80102888, 80103320, 80104114; 64 B; new family, named here after the m7-solsw87 r1 log proposal `Stg_scene_update_actor` for two of them).
- `Stg_scene_actor_slide_neg_z` (st02 80102258, st1e 80101BF4; 24 B; the m7-stgpair10 r1 proposal; the st02 source comment's `Stg_scene_move_actor_back` dropped as the proposal says).
- `Stg_scene_start_animation_15` (st02 8010303C) and `_a`, `_b` (st1b 80106284, 80106AFC); 76 B; the m7-solsw87 r1 log proposal for the st02 copy, carried to the family.
- `Stg_start_animation_1A_a`, `_b` (st1b 8010644C, 80106BE0; 76 B): the st1b copies of st18 `Stg_start_animation_1A`, which already had its name.
- `MainGate_step_kind_26_quad_actor` (st1a 80124AB4; 100 B): the unnamed copy of `MainGate_step_kind_31_vertical_effect`, named in its style for its own kind.
- `St0a_step_woods_partner_mode` (st0a 8010387C; 112 B): the unnamed copy of `St0a_step_woods_scene_actor_mode`, named in its style for the partner's mode table.

## m7-stgfam5plus5 r1: st1b

- `st1b:func_801050E8` -> `St1b_defer_record_3C0_free_50E8`: sole direct callee `func_80031824` establishes the pool release; identifier-only rename and complete consumers.
- `st1b:func_80106A34` -> `St1b_defer_record_3C0_free_6A34`: sole direct callee `func_80031824` establishes the pool release; identifier-only rename and complete consumers.
- `st1b:func_801079A0` -> `St1b_defer_record_3C0_free_79A0`: sole direct callee `func_80031824` establishes the pool release; identifier-only rename and complete consumers.
- `st1b:func_80109028` -> `St1b_defer_class40_free_9028`: sole direct callee `Pool_defer_class40_free` establishes the pool release; identifier-only rename and complete consumers.
- `st1b:func_8010A054` -> `St1b_defer_record_10C_free_A054`: sole direct callee `func_800318D8` establishes the pool release; identifier-only rename and complete consumers.
- `st1b:func_8010AF7C` -> `St1b_defer_record_10C_free_AF7C`: sole direct callee `func_800318D8` establishes the pool release; identifier-only rename and complete consumers.

## m7-namepass2 r1

11 MATCHING definitions (148 linked bytes). See the [per-address evidence](../naming/st1b.md#m7-namepass2-r1).

## m7-namepass7 r1

- `Stg_step_tile_cube_state_05_idle` → `Stg_idle_tile_cube_5` at 0x8010B890. D_8010EB24[5] returns immediately. Its table shares [0] Stg_tile_cube_init, [2] Stg_tile_cube_flatten with st10 D_801148E8.
- `Stg_step_tile_cube_state_06_idle` → `Stg_idle_tile_cube_6` at 0x8010B898. D_8010EB24[6] returns immediately. Its table shares [0] Stg_tile_cube_init, [2] Stg_tile_cube_flatten with st10 D_801148E8.
- `func_8010021C` → `Flutter_idle_scene_row_00`. The row at D_8010C560 + 4 has header 0xFFFF0000, this callback at +4, then a 0xFF/null end row. st04 D_8010BFD8 and st07 D_80105E1C have the same header and terminator. St04_step_player_message_scene and Title_step_intro_load install those rows and call their +4 handlers. The st1b trigger is unknown.

## m7-namepass10 r1

149 overlay data names. [Addresses, readers and linked slots](../naming/st1b.md#m7-namepass10-r1). func_80100224 is empty and the linked st1b image has no aligned pointer to it. Flutter_idle_scene_row_00 occurs at 0x8010C568 only. Its scene trigger is unknown.

Field proposal for the st15/st18 vertex-schedule family and its st1b/st1e copies: SceneEnt.f0 and f2 are the two trigger keys and f4 is the script index. Stg_trigger_slot5_vertex_scripts and Stg_trigger_slot6_vertex_scripts compare the keys and index the vertex-script tables. The naming rules call for PC suite coverage of field changes; the orchestrator owns that suite.

## m7-namepass15 r1

One name stem per stage-shared role across st00..st1e (data `St<NN>_<stem>`). Rows: [docs/naming/st1b.md](../naming/st1b.md#m7-namepass15-r1).

- `Flutter_ground_height_jitter` -> `St1b_ground_height_jitter` (role `ground_height_jitter`; identifier-only).
- `Flutter_near_walk_speeds` -> `St1b_near_walk_speeds` (role `near_walk_speeds`; identifier-only).
- `Flutter_idle_wait_delays` -> `St1b_idle_wait_delays` (role `idle_wait_delays`; identifier-only).
- `Flutter_idle_state_handlers` -> `St1b_idle_state_handlers` (role `idle_state_handlers`; identifier-only).
- `D_8010E4B4` -> `St1b_near_actor_handlers` (role `near_actor_handlers`; identifier-only).
- `Flutter_near_mode1_state_handlers` -> `St1b_near_mode1_state_handlers` (role `near_mode1_state_handlers`; identifier-only).
- `Flutter_near_mode2_state_handlers` -> `St1b_near_mode2_state_handlers` (role `near_mode2_state_handlers`; identifier-only).
- `Flutter_near_mode4_step_handlers` -> `St1b_near_mode4_step_handlers` (role `near_mode4_step_handlers`; identifier-only).
- `Flutter_near_mode5_step_handlers` -> `St1b_near_mode5_step_handlers` (role `near_mode5_step_handlers`; identifier-only).
- `Flutter_near_mode6_step_handlers` -> `St1b_near_mode6_step_handlers` (role `near_mode6_step_handlers`; identifier-only).
- `Flutter_near_mode7_step_handlers` -> `St1b_near_mode7_step_handlers` (role `near_mode7_step_handlers`; identifier-only).
- `Flutter_near_mode8_step_handlers` -> `St1b_near_mode8_step_handlers` (role `near_mode8_step_handlers`; identifier-only).
- `Flutter_wander_state_handlers` -> `St1b_wander_state_handlers` (role `wander_state_handlers`; identifier-only).
- `D_8010E700` -> `St1b_actor_slot_handlers` (role `actor_slot_handlers`; identifier-only).
- `D_8010E4C0` -> `St1b_near_actor_mode_handlers` (role `near_actor_mode_handlers`; identifier-only).
- `Flutter_talk_camera_target` -> `St1b_talk_camera_target` (role `talk_camera_target`; identifier-only).
- `Flutter_tile_vertex_0_v_offsets` -> `St1b_tile_vertex_0_v_offsets` (role `tile_vertex_0_v_offsets`; identifier-only).
- `Flutter_npc_rise_away_handlers` -> `St1b_npc_rise_away_handlers` (role `npc_rise_away_handlers`; identifier-only).
- `Flutter_tile_cube_handlers` -> `St1b_tile_cube_handlers` (role `tile_cube_handlers`; identifier-only).
- `Flutter_leash_obj_handlers` -> `St1b_leash_obj_handlers` (role `leash_obj_handlers`; identifier-only).
- `Flutter_route_segment_origins` -> `St1b_route_segment_origins` (role `route_segment_origins`; identifier-only).
- `Flutter_route_points` -> `St1b_route_points` (role `route_points`; identifier-only).
- `Flutter_route_segment_targets` -> `St1b_route_segment_targets` (role `route_segment_targets`; identifier-only).
- `Flutter_facing_actor_handlers` -> `St1b_facing_actor_handlers` (role `facing_actor_handlers`; identifier-only).
- `Flutter_route_actor_handlers` -> `St1b_route_actor_handlers` (role `route_actor_handlers`; identifier-only).
- `Flutter_route_actor_mode_handlers` -> `St1b_route_actor_mode_handlers` (role `route_actor_mode_handlers`; identifier-only).
- `Flutter_walker_handlers` -> `St1b_walker_handlers` (role `walker_handlers`; identifier-only).
- `Flutter_second_talk_camera_target` -> `St1b_second_talk_camera_target` (role `second_talk_camera_target`; identifier-only).
- `Flutter_tile_scripts` -> `St1b_tile_scripts` (role `tile_scripts`; identifier-only).
- `Flutter_tile_variant_state_rows` -> `St1b_tile_variant_state_rows` (role `tile_variant_state_rows`; identifier-only).

## m7-namepass21 r1

Identifier-only data names; types, access forms and codegen comments retained. Evidence: [name rows](../naming/st1b.md#m7-namepass21-r1).

- `D_8010CD7C` -> `St1b_entry_scratchpad50_words`: Entry-indexed word copied to scratchpad 0x50; no stronger interpretation claimed. Existing pointer forms are retained.
- `D_8010C7B8` -> `St1b_pool_60_handlers`: Installed at scratchpad 0x60; main game_states.c pool dispatch consumes this table.
- `D_8010C884` -> `St1b_pool_E0_handlers`: Installed at scratchpad 0x6C; main game_states.c pool dispatch consumes this table.

## m7-p3sweep1 r1

Aligned four [Flutter spawn lists](../naming/st1b.md) with their scene and area
handlers. Scenes 4 and 0xB share the same area 0 handler (the `04_11` decimal
spelling was fixed to `04_0B` in `m7-p3sweep2 r1`). The three
[st09 trigger bytes](../naming/st09.md) now identify the destination field
that the trigger scan reads.

## m7-p3sweep2 r1

- `Flutter_scene_04_11_area_00_spawns` -> `Flutter_scene_04_0B_area_00_spawns` (`st1b 0x8010D938`; identifier-only rename via `tools/rename.py data`). Uses two hex digits (`0B`) to match sibling scene spawn list names (`0A`). Rows 4 and 0xB of `Flutter_area_handler_rows` both hold `0x8010D1BC`, whose area 0 handler `St1b_spawn_list_D938_once` passes this list to `Scene_spawn_list`. Evidence: [docs/naming/st1b.md](../naming/st1b.md#m7-p3sweep2-r1).

## m7-gname12 r1

Renamed all 9 code-referenced overlay-own `D_801` globals in `src/ovl/st1b/` (`include/ovl/st1b_decls.h`, `near_actor_modes.c`, `leash_obj.c`, `walker_talk_actor.c`, `route_actor.c`, `route_tiles_refill.c`, and `src/pc/functest/st1b_Stg_near_actor_init.c`) via `tools/rename.py data`, reusing sibling overlay stems (`st03`, `st05`, `st0b`, `st0c`, `st0d`, `st10`, `st12`, `st13`, `st19`) for shared-family reach boxes, collision bounds and circle scale. Six comment-only `D_801` mentions (`D_8010C560`, `D_8010D12C`, `D_8010D150`, `D_8010D174`, `D_8010D198`, `D_8010D1BC`) were left untouched.

## m7-frenb1 r1 (row P1)

Field rename batch 1, row P1 of the approved plans (`.team/m7-renameplan1fix1-r1-report.md`, `.team/m7-renameplan2-r1-report.md`: "Rename rows"; merged dispatch order of plan 2): 1 member(s) of `TitleCtl` renamed with the NAMEABLE map only (sites from a scoped `tools/rename.py field --dry-run` per type copy at 56f6c227be). Retype (plan 2 row P1, decided YES): TitleCtl, StgHdlRec, StgStepHdl and StgOwnerRec become typedefs of SceneRec, now in include/scenerec.h; SceneRec's f24/f28[15] become u32 slots[16] (Scene_slot_actors); TitleCtl obj/f28/f2C/obj2/f34..f50/f60 and StgHdlRec link30 are slots[N], TitleCtl cb is fA4, StgHdlRec countdown is f0C, StgStepHdl f04 is state, StgOwnerRec f7/f8/f9 are f07/f08/f09; st17's byte write to SceneRec's old word f04 (byte 3) is f07. Member renames forced by the merge, not counted as renames. No PS1 byte changes.

## m7-frenb1 r1 (row P2)

Retype row P2 of `.team/m7-renameplan2-r1-report.md` (the StgTabRec split): `St1bFlutterTab` for src/ovl/st1b/walker_talk_actor.c:685, :697 (the flutter talk actor). StgTabRec stays the script-pair cursor view. Members keep their offset names; the St19Ent names for the script-pair view (+8) are not in this commit. No PS1 byte changes.

## m7-frenb2 r1 (row hFADE)

Field rename batch 2, row hFADE of the approved plans (`.team/m7-renameplan2-r1-report.md`: "Rename rows"; merged dispatch order of plan 2): 6 member(s) of `St1bFade`, `St1bRoute` renamed with the NAMEABLE map only (sites from a scoped `rename_field` resolver dry run per type copy at f862e5fa6e; name rows in `docs/naming/st1b.md`). No PS1 byte changes.

## m7-frenb2 r1 (carried, row hFADE)

renameplan2 review P3 #2 (from hdr3:215): the comments of `Stg_tile_cube_flatten` and `Stg_tile_cube_restore` called the bytes at
1, 3, 5 and 7 of each 0xC-byte row "colour bytes"; they are the v bytes of the UV rows (`St1bFade.uv_rows`) that the `*_v_offsets` tables
shift. Comments corrected; no code change.

## m7-frenb4 r1 (row hSTG)

Field rename batch 4, row hSTG of the approved plans (`.team/m7-renameplan1fix1-r1-report.md`, `.team/m7-renameplan2-r1-report.md`: "Rename rows"; merged dispatch order of plan 2): 1 member(s) of `StgSteerSub` renamed with the NAMEABLE map only (sites from a scoped `rename_field` resolver dry run per type copy at 292b2109b9; name rows in `docs/naming/st1b.md`). No PS1 byte changes.

## m7-frenb4 r1 (row hCC)

Field rename batch 4, row hCC of the approved plans (`.team/m7-renameplan1fix1-r1-report.md`, `.team/m7-renameplan2-r1-report.md`: "Rename rows"; merged dispatch order of plan 2): 2 member(s) of `StgSubCC` renamed with the NAMEABLE map only (sites from a scoped `rename_field` resolver dry run per type copy at 292b2109b9; name rows in `docs/naming/st1b.md`). No PS1 byte changes.

## m7-frenb4 r1 (row hTAIL)

Field rename batch 4, row hTAIL of the approved plans (`.team/m7-renameplan1fix1-r1-report.md`, `.team/m7-renameplan2-r1-report.md`: "Rename rows"; merged dispatch order of plan 2): 3 member(s) of `StgSubTail`, `StgTail348` renamed with the NAMEABLE map only (sites from a scoped `rename_field` resolver dry run per type copy at 292b2109b9; name rows in `docs/naming/st1b.md`). No PS1 byte changes.

## m7-frenb4 r1 (row R5)

Field rename batch 4, row R5 of the approved plans (`.team/m7-renameplan1fix1-r1-report.md`, `.team/m7-renameplan2-r1-report.md`: "Rename rows"; merged dispatch order of plan 2): 3 member(s) of `SceneEnt` renamed with the NAMEABLE map only (sites from a scoped `rename_field` resolver dry run per type copy at 292b2109b9; name rows in `docs/naming/st1b.md`). No PS1 byte changes.

## m7-frenb4 r1 (row C)

Field rename batch 4, row C of the approved plans (`.team/m7-renameplan1fix1-r1-report.md`, `.team/m7-renameplan2-r1-report.md`: "Rename rows"; merged dispatch order of plan 2): 6 member(s) of `St05Cube` renamed with the NAMEABLE map only (sites from a scoped `rename_field` resolver dry run per type copy at 292b2109b9; name rows in `docs/naming/st1b.md`). No PS1 byte changes.

## m7-frenb4 r1 (row R2)

Field rename batch 4, row R2 of the approved plans (`.team/m7-renameplan1fix1-r1-report.md`, `.team/m7-renameplan2-r1-report.md`: "Rename rows"; merged dispatch order of plan 2): 7 member(s) of `StgChoiceTail`, `StgSub348`, `StgSubBox` renamed with the NAMEABLE map only (sites from a scoped `rename_field` resolver dry run per type copy at 292b2109b9; name rows in `docs/naming/st1b.md`). No PS1 byte changes.

## m7-frenb4 r1 (row hSR)

Field rename batch 4, row hSR of the approved plans (`.team/m7-renameplan1fix1-r1-report.md`, `.team/m7-renameplan2-r1-report.md`: "Rename rows"; merged dispatch order of plan 2): 5 member(s) of `SceneRec` renamed with the NAMEABLE map only (sites from a scoped `rename_field` resolver dry run per type copy at 292b2109b9; name rows in `docs/naming/st1b.md`). No PS1 byte changes.

## m7-filenames3 r1 (file names, 1.0.1)

Address-named source files of st1b renamed (user 2026-12-20, `docs/naming.md` "File names"; `tools/rename.py file`, path-only):

| Old | New | Why |
|---|---|---|
| `src/ovl/st1b/text_801022D4.c` | `src/ovl/st1b/near_actor_modes.c` | the Flutter's ending departure and the near actor's behaviour modes |
| `src/ovl/st1b/text_801054DC.c` | `src/ovl/st1b/npcs_and_scene_anims.c` | roaming/talking NPCs and the scene actor animations (Stg_start_animation_*) |
| `src/ovl/st1b/text_80106810.c` | `src/ovl/st1b/facing_dialogue.c` | the facing dialogue actor (Flutter_step_facing_dialogue) and an animated actor model |
| `src/ovl/st1b/text_80106F04.c` | `src/ovl/st1b/leash_obj.c` | the talk object, the leashed object (Stg_leash_obj_*) and the walker set-up |
| `src/ovl/st1b/text_801079C0.c` | `src/ovl/st1b/walker_talk_actor.c` | the walker, the vertex scripts and the talk actor (Flutter_*talk_actor*) |
| `src/ovl/st1b/text_80109988.c` | `src/ovl/st1b/route_actor.c` | an animation step and the route actor (Stg_route_actor_*) |
| `src/ovl/st1b/text_8010A528.c` | `src/ovl/st1b/route_tiles_refill.c` | route points, the facing actor, tile cube, tile scripts, the five-tile animation and the life refill |

## m7-textnames1 r1 (file name, 2.0)

The first source file of st1b renamed (`docs/naming.md` "File names"; `tools/rename.py file`, path-only). A bare `text.c` in an older row of this
file or of `docs/naming/st1b.md` is this file:

| Old | New | Why |
|---|---|---|
| `src/ovl/st1b/text.c` | `src/ovl/st1b/flutter_story_scenes.c` | the Flutter's story scenes 48 and 49 |
