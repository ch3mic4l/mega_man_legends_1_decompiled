# Naming log: st0b

Part of `docs/naming-log.md` (split by tools/namingsplit.py, m7-namesplit1): the per-task `## ` sections that name st0b most (general: none), in the old order. A new section goes at the end of the part of the unit the task changed most.

## m7-stagefam7 r1: 520-byte spark ring family

| Source | Name / disposition | Kind | Evidence and scope |
| --- | --- | --- | --- |
| st0b `0x80115270`; st0e `0x8010DC00` | keep; shared name `Stg_spawn_spark_arc` remains a proposal | func | Both MATCHING with one shared comment (a ring of `count` sparks from angle `start` towards `end` around `pos`). Kept as `func_`: the effect each spark is (kind 0 / other, the tables' rows) is not known, and the unlisted 0x1000 siblings st0b `func_80115068` / st0e `func_8010D9F8` name these functions in their comments. Locals kind, idx, count, pos, start, end, angle, step, fx, row. |
| st0b, st0e `StgSparkHead` / `StgSparkRow` | new types | type | `StgSparkHead`: the twelve bytes (0x0C) both row types begin with (`speed` read by both arms through the common initial sequence; f2/f4/f6/f8 meanings unknown). `StgSparkRow`: the union of the head and the two row types. Tables D_8011BD6C/D_8011BE0C (st0b), D_80110B3C/D_80110BDC (st0e) keep their names: the unlisted siblings read them too. |

## m7-retry7d r1

The three st0b spark packet writers (`func_8010AB6C`, `func_8010AC10`, `func_8010ACE0`) have short behavior comments and readable locals. The naming changes for st0b `func_80114E5C` and st0e `func_8010D7EC` were dropped with the refused packet view; both functions retain their base names and comments. The packet primitives and effect identities are not established, so function, field and global address names remain. Narrowing comments record formlint's measured alternatives. The existing two-word handler signatures remain intact; no ABI changes or fixture registration changes were needed.

The additional st0b `func_80113324` promotion has its own subsequent naming commit: a short behavior comment and readable object, coordinate-entry and corner-coordinate locals. Its genuine five-element source array and assembly-derived fixture remain intact. The owning actor is not identified, so function, field and coordinate-table names remain unchanged.

## Sections moved from naming.md (2026-11-04)

These per-task sections were still being added to `docs/naming.md` after the 2026-11-03 split; moved here unchanged
to keep that file under the hygiene limit. The first table had no heading of its own. (m7-uniondup4 r1: the three tables already
under their own headings above were dropped here: m7-stageasm35's cell-edge turn row and m7-retry7a's two, with the
`### m7-retry7a: linked st06 slot` heading; the table left is m7-retry7d's st0b packet writers, 3011d0b87d.)

| Address | Name | Kind | Source |
|---|---|---|---|
| st0b `0x8010AB6C`, `0x8010AC10`, `0x8010ACE0` | address names retained | funcs / locals | MATCHING spark packet writers: readable spark, table_value and last_value locals; packet primitive and effect identity remain unknown. D_8011B3D8 is a lifetime-indexed coordinate table, with address name retained. |
| st0b `0x80113324` | address name retained | func / locals | MATCHING five-quad packet writer: obj, entry_index, right_u and bottom_v name their roles. D_8011BC4C holds coordinate pairs; its address name and the function name remain because the owning actor is unidentified. |

## m7-names18 r1

Naming-only pass in st0b, then st0a, from `18d762d6663047d152d03ee370991a9d0abccb78`; no master merge. Existing long comments, member tokens, types, expressions and statement order are preserved. Per-function identifier substitutions are reversed and the whole-file comment-stripped token streams compared with the base; every old comment is also checked verbatim and in order. Full-tree byte identity is checked before each file commit.

Two new human comments describe the existing `Stg_step_angle_away` / `Stg_step_angle_toward` helpers. The proposed comment for st0a `func_80109664` was reverted with its local rename when the form check found inherited body issues. The other functions already had behavior comments. No FUNCTIONAL state changes, ABI changes, layout changes or body repairs.

| File | Functions with locals/parameters renamed | Identifiers |
| --- | ---: | ---: |
| `st0b/lake_entry_scenes.c` | 13 | 16 |
| `st0b/scene_and_near_actors.c` | 69 | 96 |
| `st0b/effects_and_shots.c` | 70 | 104 |
| `st0b/lake_encounter.c` | 12 | 16 |
| `st0a/woods_boss.c` | 16 | 22 |
| `st0a/woods_scenes_and_hopper.c` | 4 | 6 |
| `st0a/near_actors.c` | 15 | 22 |
| `st0a/roaming_npcs.c` | 4 | 5 |
| `st0a/shots_and_particles.c` | 10 | 14 |
| `st0a/sprite_fx.c` | 2 | 3 |
| `st0a/boss_exit.c` | 2 | 2 |

Family audit: the 168 B front-box family is already named `Stg_player_in_front_box` on master (st05, st0c, st12). All family files were clear in farmhits/lane4/lane3/decomp/swfix/lane6 at the census. A dry run of the two scoped copies reaches st0b callers `func_80107A14`, `func_80108804`, `func_801089CC`, `func_8010920C`, whose form findings require body changes; both names remain proposals. The 256 B shot-effect family has master name `Stg_shot_fx_spawn` (st05), but lane3 changes its st17 file, so the st0a copy stays a proposal. No foreign-overlay file was edited.

Protected `func_8010E2D4` remains byte-for-byte unchanged. The other protected symbols are outside these overlays. Frame-only functions st0b `func_80110964`, `func_80110EDC`, `func_80113120` were left alone; `func_801185D4` was also left alone because its frame padding cites a foreign-overlay sibling. No branch-conflict function was found by the required per-file checks.

Reverted local/parameter proposals (the entire function was restored; no body repair):

| File / function | Proposed identifiers | Reason |
| --- | --- | --- |
| `st0b/scene_and_near_actors.c:func_80102DD8` | `arg0` → `rec`, `arg1` → `table_state` | inherited form finding (plain form or uncommented required form) |
| `st0b/scene_and_near_actors.c:func_80103410` | `arg0` → `rec`, `arg1` → `table_state` | inherited form finding (plain form or uncommented required form) |
| `st0b/scene_and_near_actors.c:func_80103C10` | `arg0` → `rec`, `arg1` → `table_state` | inherited form finding (plain form or uncommented required form) |
| `st0b/scene_and_near_actors.c:func_8010444C` | `arg0` → `rec`, `arg1` → `table_state` | inherited form finding (plain form or uncommented required form) |
| `st0b/scene_and_near_actors.c:func_80105404` | `arg0` → `rec` | inherited form finding (plain form or uncommented required form) |
| `st0b/scene_and_near_actors.c:func_80105790` | `arg0` → `rec` | inherited form finding (plain form or uncommented required form) |
| `st0b/scene_and_near_actors.c:func_801060F8` | `arg0` → `rec` | inherited form finding (plain form or uncommented required form) |
| `st0b/scene_and_near_actors.c:func_80106550` | `arg0` → `rec` | inherited form finding (plain form or uncommented required form) |
| `st0b/scene_and_near_actors.c:func_801078B0` | `arg0` → `rec` | inherited form finding (plain form or uncommented required form) |
| `st0b/scene_and_near_actors.c:func_80107A14` | `arg0` → `rec` | inherited form finding (plain form or uncommented required form) |
| `st0b/scene_and_near_actors.c:func_80107C7C` | `arg0` → `rec` | inherited form finding (plain form or uncommented required form) |
| `st0b/scene_and_near_actors.c:func_80107D64` | `arg0` → `rec` | inherited form finding (plain form or uncommented required form) |
| `st0b/scene_and_near_actors.c:func_80107F44` | `arg0` → `rec` | inherited form finding (plain form or uncommented required form) |
| `st0b/scene_and_near_actors.c:func_80108804` | `arg0` → `rec` | inherited form finding (plain form or uncommented required form) |
| `st0b/scene_and_near_actors.c:func_801089CC` | `arg0` → `rec` | inherited form finding (plain form or uncommented required form) |
| `st0b/scene_and_near_actors.c:func_80108D24` | `arg0` → `rec` | inherited form finding (plain form or uncommented required form) |
| `st0b/scene_and_near_actors.c:func_80108DC8` | `arg0` → `rec` | inherited form finding (plain form or uncommented required form) |
| `st0b/scene_and_near_actors.c:func_8010920C` | `arg0` → `rec` | inherited form finding (plain form or uncommented required form) |
| `st0b/scene_and_near_actors.c:func_801095B0` | `arg0` → `rec` | inherited form finding (plain form or uncommented required form) |
| `st0b/scene_and_near_actors.c:func_80109858` | `arg0` → `rec` | inherited form finding (plain form or uncommented required form) |
| `st0b/scene_and_near_actors.c:func_80109A60` | `arg0` → `rec` | inherited form finding (plain form or uncommented required form) |
| `st0b/scene_and_near_actors.c:func_80109BB8` | `arg0` → `rec`, `arg1` → `mode` | inherited form finding (plain form or uncommented required form) |
| `st0b/scene_and_near_actors.c:func_80102AA8` | `arg0` → `rec`, `temp_s1` → `table_state` | inherited extent/prototype/layout finding |
| `st0b/scene_and_near_actors.c:func_80102B30` | `arg0` → `rec`, `temp_s1` → `table_state` | inherited extent/prototype/layout finding |
| `st0b/scene_and_near_actors.c:func_80102BDC` | `arg0` → `rec` | inherited extent/prototype/layout finding |
| `st0b/scene_and_near_actors.c:func_80102CB4` | `arg0` → `rec` | inherited extent/prototype/layout finding |
| `st0b/scene_and_near_actors.c:func_80102F98` | `arg0` → `rec` | inherited extent/prototype/layout finding |
| `st0b/scene_and_near_actors.c:func_801030BC` | `arg0` → `rec` | inherited extent/prototype/layout finding |
| `st0b/scene_and_near_actors.c:func_80103724` | `arg0` → `rec`, `temp_s1` → `table_state` | inherited extent/prototype/layout finding |
| `st0b/scene_and_near_actors.c:func_80103BC8` | `arg0` → `unused`, `arg1` → `table_state`, `arg2` → `index` | inherited extent/prototype/layout finding |
| `st0b/scene_and_near_actors.c:func_80103D5C` | `temp_s1` → `table_state` | inherited extent/prototype/layout finding |
| `st0b/scene_and_near_actors.c:func_80103DE0` | `arg0` → `rec` | inherited extent/prototype/layout finding |
| `st0b/scene_and_near_actors.c:func_80103E68` | `arg0` → `rec` | inherited extent/prototype/layout finding |
| `st0b/scene_and_near_actors.c:func_80103F3C` | `arg0` → `rec`, `temp_s1` → `table_state` | inherited extent/prototype/layout finding |
| `st0b/scene_and_near_actors.c:func_8010403C` | `arg0` → `rec`, `temp_s1` → `table_state` | inherited extent/prototype/layout finding |
| `st0b/scene_and_near_actors.c:func_801040E8` | `arg0` → `rec` | inherited extent/prototype/layout finding |
| `st0b/scene_and_near_actors.c:func_801041A8` | `arg0` → `rec`, `temp_s1` → `table_state` | inherited extent/prototype/layout finding |
| `st0b/scene_and_near_actors.c:func_80104254` | `arg0` → `rec`, `temp_s1` → `table_state` | inherited extent/prototype/layout finding |
| `st0b/scene_and_near_actors.c:func_80104404` | `arg0` → `unused`, `arg1` → `table_state`, `arg2` → `index` | inherited extent/prototype/layout finding |
| `st0b/scene_and_near_actors.c:func_801053B0` | `arg0` → `rec` | inherited extent/prototype/layout finding |
| `st0b/scene_and_near_actors.c:func_8010552C` | `arg0` → `rec` | inherited form finding (plain form or uncommented required form) |
| `st0b/effects_and_shots.c:func_8010A558` | `arg0` → `rec`, `arg1` → `group_index`, `arg2` → `entry_index`, `temp_s0` → `group`, `temp_v1` → `group_entries`, `temp_a2` → `entry_offset`, `temp_s2` → `entry` | inherited extent/prototype/layout finding |
| `st0b/effects_and_shots.c:func_8010B320` | `arg0` → `rec` | inherited extent/prototype/layout finding |
| `st0b/effects_and_shots.c:func_8010B8D4` | `arg0` → `rec`, `arg1` → `brightness` | inherited extent/prototype/layout finding |
| `st0b/effects_and_shots.c:func_8010CC94` | `arg0` → `rec` | inherited extent/prototype/layout finding |
| `st0b/effects_and_shots.c:func_8010CD90` | `arg0` → `rec`, `temp_a1` → `animation` | inherited extent/prototype/layout finding |
| `st0b/effects_and_shots.c:func_8010CEE0` | `arg0` → `rec`, `temp_s1` → `subrecord`, `temp_s2` → `floor_y`, `temp_v0` → `collision_flags`, `var_v1` → `roll`, `temp_a1` → `animation`, `temp_a1_2` → `current_animation`, `temp_a3` → `effect_flags` | inherited extent/prototype/layout finding |
| `st0b/effects_and_shots.c:func_8010DC28` | `arg0` → `rec`, `arg1` → `state_data`, `temp_v0` → `height_step`, `temp_s2` → `motion_result` | inherited extent/prototype/layout finding |
| `st0b/effects_and_shots.c:func_8010E574` | `arg0` → `rec` | inherited extent/prototype/layout finding |
| `st0b/effects_and_shots.c:func_8010F1F4` | `arg0` → `rec` | inherited extent/prototype/layout finding |
| `st0b/effects_and_shots.c:func_80111970` | `arg0` → `rec`, `arg1` → `state_data`, `sp10` → `scale` | inherited extent/prototype/layout finding |
| `st0b/effects_and_shots.c:func_80111D44` | `arg0` → `rec`, `arg1` → `unused`, `sp10` → `scale` | inherited extent/prototype/layout finding |
| `st0b/effects_and_shots.c:func_8011250C` | `arg0` → `rec`, `arg1` → `state_data` | inherited extent/prototype/layout finding |
| `st0b/effects_and_shots.c:func_8011285C` | `arg0` → `rec`, `arg1` → `unused` | inherited D15 carry across store |
| `st0b/effects_and_shots.c:func_80113410` | `arg0` → `rec` | inherited extent/prototype/layout finding |
| `st0b/effects_and_shots.c:func_8011352C` | `arg0` → `rec` | inherited extent/prototype/layout finding |
| `st0b/effects_and_shots.c:func_80114360` | `arg0` → `rec` | inherited extent/prototype/layout finding |
| `st0b/effects_and_shots.c:func_80114F54` | `temp_v0` → `angle_step` | inherited extent/prototype/layout finding |
| `st0b/effects_and_shots.c:func_8011602C` | `arg0` → `rec`, `arg1` → `angle`, `arg2` → `slot` | inherited D15 carry across store |
| `st0b/effects_and_shots.c:func_8010C3B0` | `arg0` → `record_bytes`, `arg1` → `state_data` | inherited form finding (plain form or uncommented required form) |
| `st0b/effects_and_shots.c:func_8010C69C` | `arg0` → `rec`, `arg1` → `state_data` | inherited form finding (plain form or uncommented required form) |
| `st0b/effects_and_shots.c:func_8010D288` | `arg0` → `rec` | inherited form finding (plain form or uncommented required form) |
| `st0b/effects_and_shots.c:func_8010D494` | `arg0` → `rec`, `arg1` → `other` | inherited form finding (plain form or uncommented required form) |
| `st0b/effects_and_shots.c:func_8010D8D0` | `arg1` → `state_data` | inherited form finding (plain form or uncommented required form) |
| `st0b/effects_and_shots.c:func_8010DA20` | `arg1` → `state_data` | inherited form finding (plain form or uncommented required form) |
| `st0b/effects_and_shots.c:func_8010E5F0` | `arg0` → `rec` | inherited form finding (plain form or uncommented required form) |
| `st0b/effects_and_shots.c:func_8010F160` | `arg0` → `rec` | inherited form finding (plain form or uncommented required form) |
| `st0b/effects_and_shots.c:func_8010F29C` | `arg0` → `rec`, `sp10` → `angles`, `sp18` → `scale`, `temp_s1` → `matrix`, `temp_s0` → `velocity_z`, `temp_s2` → `velocity_x` | inherited form finding (plain form or uncommented required form) |
| `st0b/effects_and_shots.c:func_8010F534` | `arg0` → `rec` | inherited form finding (plain form or uncommented required form) |
| `st0b/effects_and_shots.c:func_8010FB6C` | `arg0` → `rec`, `temp_a1` → `position_z` | inherited form finding (plain form or uncommented required form) |
| `st0b/effects_and_shots.c:func_8011010C` | `arg1` → `rec`, `arg0` → `direction` | inherited form finding (plain form or uncommented required form) |
| `st0b/effects_and_shots.c:func_8011083C` | `arg0` → `rec`, `sp28` → `effect_position` | inherited form finding (plain form or uncommented required form) |
| `st0b/effects_and_shots.c:func_80111884` | `arg0` → `rec` | inherited form finding (plain form or uncommented required form) |
| `st0b/effects_and_shots.c:func_80113848` | `arg0` → `rec` | inherited form finding (plain form or uncommented required form) |
| `st0b/effects_and_shots.c:func_8011396C` | `arg0` → `rec`, `temp_v0` → `remaining` | inherited form finding (plain form or uncommented required form) |
| `st0b/effects_and_shots.c:func_80113A60` | `arg0` → `rec` | inherited form finding (plain form or uncommented required form) |
| `st0b/effects_and_shots.c:func_80114838` | `arg0` → `rec`, `sp10` → `animation_kind` | inherited form finding (plain form or uncommented required form) |
| `st0b/effects_and_shots.c:func_80114C94` | `arg0` → `rec`, `temp_a0` → `kind_index`, `temp_a2` → `saved_state`, `temp_v1` → `next_phase` | inherited form finding (plain form or uncommented required form) |
| `st0b/effects_and_shots.c:func_80115570` | `arg0` → `rec` | inherited form finding (plain form or uncommented required form) |
| `st0b/effects_and_shots.c:func_8010BED8` | `arg0` → `rec`, `arg1` → `state_data` | formlint array-valued variant unavailable |
| `st0b/effects_and_shots.c:func_8010E36C` | `arg0` → `rec`, `sp10` → `base_heights` | formlint array-valued variant unavailable |
| `st0b/lake_encounter.c:func_80117938` | `arg0` → `rec`, `temp_v0` → `child` | inherited extent/prototype/layout finding |
| `st0b/lake_encounter.c:func_801170A8` | `arg0` → `rec` | inherited form finding (plain form or uncommented required form) |
| `st0b/lake_encounter.c:func_80117220` | `arg0` → `rec`, `temp_v1` → `state`, `temp_v1_2` → `count` | inherited form finding (plain form or uncommented required form) |
| `st0b/lake_encounter.c:func_80117F0C` | `arg0` → `rec` | inherited form finding (plain form or uncommented required form) |
| `st0b/lake_encounter.c:func_80118404` | `arg0` → `rec` | inherited form finding (plain form or uncommented required form) |
| `st0b/lake_encounter.c:func_80118450` | `arg0` → `rec` | inherited form finding (plain form or uncommented required form) |
| `st0b/lake_encounter.c:func_801184C0` | `temp_v0` → `next_x`, `temp_v1` → `next_y` | inherited form finding (plain form or uncommented required form) |
| `st0b/lake_encounter.c:func_8011850C` | `arg0` → `rec` | inherited form finding (plain form or uncommented required form) |
| `st0b/lake_encounter.c:func_80118730` | `arg0` → `rec` | inherited form finding (plain form or uncommented required form) |
| `st0b/lake_encounter.c:func_80118758` | `arg0` → `rec`, `temp_v1` → `phase` | inherited form finding (plain form or uncommented required form) |
| `st0b/lake_encounter.c:func_801187D4` | `arg0` → `rec`, `temp_v1` → `phase` | inherited form finding (plain form or uncommented required form) |
| `st0b/lake_encounter.c:func_80118824` | `arg0` → `rec` | inherited form finding (plain form or uncommented required form) |
| `st0b/lake_encounter.c:func_801186E8` | `arg0` → `entry` | inherited D15 carry across store |
| `st0b/stage_start_step.c:func_80118D40` | `arg0` → `handler` | inherited D15 carry across store |
| `st0a/woods_scenes_and_hopper.c:func_80101DA8` | `arg0` → `header` | inherited extent/prototype/layout finding |
| `st0a/woods_scenes_and_hopper.c:func_80102F58` | `arg2` → `unused`, `arg1` → `owner_bytes` | inherited extent/prototype/layout finding |
| `st0a/woods_scenes_and_hopper.c:func_80103098` | `arg2` → `counters`, `arg1` → `owner_bytes` | inherited extent/prototype/layout finding |
| `st0a/near_actors.c:func_80103384` | `arg2` → `counters`, `arg1` → `owner_bytes` | inherited extent/prototype/layout finding |
| `st0a/near_actors.c:func_80103530` | `arg2` → `counters`, `arg1` → `owner_bytes` | inherited extent/prototype/layout finding |
| `st0a/near_actors.c:func_80103C58` | `arg1` → `unused` | inherited form finding (plain form or uncommented required form) |
| `st0a/near_actors.c:func_80107330` | `arg1` → `mode` | inherited form finding (plain form or uncommented required form) |
| `st0a/roaming_npcs.c:func_80107ECC` | `arg0` → `record_bytes`, `arg1` → `enabled` | inherited extent/prototype/layout finding |
| `st0a/roaming_npcs.c:func_80107EEC` | `arg0` → `record_bytes`, `arg1` → `enabled` | inherited extent/prototype/layout finding |
| `st0a/roaming_npcs.c:func_801080B8` | `arg1` → `result` | inherited extent/prototype/layout finding |
| `st0a/woods_boss.c:func_80109664` | `arg0` → `rec` | inherited form finding (plain form or uncommented required form) |
| `st0a/woods_boss.c:func_8010A424` | `arg0` → `rec` | inherited form finding (plain form or uncommented required form) |
| `st0a/woods_boss.c:func_8010E95C` | `arg1` → `unused` | inherited form finding (plain form or uncommented required form) |
| `st0a/woods_boss.c:func_8010ED90` | `arg1` → `index` | formlint array-valued variant unavailable |
| `st0a/shots_and_particles.c:func_8011092C` | `arg1` → `rec`, `arg0` → `direction` | inherited form finding (plain form or uncommented required form) |
| `st0b/lake_entry_scenes.c:func_80100A64` | `var_a0` → `request` | inherited form finding (plain form or uncommented required form) |
| `st0b/lake_entry_scenes.c:func_80100AF8` | `arg0` → `rec` | inherited form finding (plain form or uncommented required form) |
| `st0b/lake_entry_scenes.c:func_80100FDC` | `arg0` → `rec` | inherited form finding (plain form or uncommented required form) |

## m7-names47 r1

Naming pass on st17, then st0b, lane4 from `bcb0c1569`, no master merge. Skipped per the brief: st0b
lake_encounter.c; st17 spark_groups.c, glow_sparks.c, scene_text_groups.c, orbit_actor.c, `func_80102A44` and
`func_801069BC`; functions that already had a human comment kept it.

- **Comments:** two functions lacked a human comment: st17 `func_80100828` (text.c) and `func_80110938`
  (point_actors_shots.c) now have one. st0b `func_80118D40`'s comment now names its renamed parameter.
- **Names:** none applied; no symbol name was certain beyond those already given.
- **Locals and parameters:**
  - st17: `arg0` -> `hdr` / `rec`, `arg1` -> `blk`, `temp_a1` -> `cur` (text.c); `arg0` -> `rec` (flyby_actors.c,
    air_battle_parts.c, `func_80117264` in air_battle_timeline.c); `arg0` -> `parent`, `arg1` -> `unused` (part_motion_particles.c);
    `arg0` -> `rec`, `arg1` -> `work`, `h` -> `work_raw` (point_actors_shots.c).
  - st0b: `arg0` -> `rec` throughout effects_and_shots.c and scene_and_near_actors.c; in effects_and_shots.c `arg1` -> `row` /
    `value` / `blk` / `work` / `grp`, `arg2` -> `slot`, `temp_a2` -> `slot_off`, `temp_s0` -> `row_idx`,
    `temp_s2` -> `entry`, `temp_v1` -> `row_base`; in scene_and_near_actors.c `temp_s1` -> `sub`, `arg1` -> `blk` / `sub` /
    `sel`, `arg2` -> `idx`; text.c `var_a0` -> `code` (`func_80100A64`), `arg0` -> `rec` (`func_80100AF8`,
    `func_80100FDC`); stage_start_step.c `arg0` -> `hdl`.
- **Left for a family lane:** nothing new; no proposal was recorded.
- **Left:** st0b `func_80113848` and `func_80114360` keep `arg0` (read once, cast to an `StgFx *` local).
- **Lints:** extentlint and formlint results are unchanged from BASE; no rename was reverted. `/* PS1-layout */` tags
  were added only on the six effects_and_shots.c lines extentlint asked for after `arg0` became `rec`.
- **Code identity:** with comments and `#` lines stripped, the tokens of all 10 touched files match BASE once the
  identifier swaps above are mapped back (no other difference). `make check` is byte-identical at every commit.
- **Commit note:** `442b4f478` carries the subject "tmp-wip" by mistake; it holds the effects_and_shots.c renames, and
  `33dd921fb` (its tags) says so. It was left as is (no amend or rebase).

## m7-names36 r1

Naming-only pass in st0b and st14 from `11482e956a48278ba93d5200ec82252239e26fb3`, without merging master. Three functions that had no comment got a short one: st0b `scene_and_near_actors.c` `func_80101FB4`; st14 `interactive_and_patrol_actors.c` `func_80108E68` and `boss_and_lake_group.c` `func_8010E454`. No function, global or field name was given; the code with comments stripped and renames normalized is identical to BASE in every changed file.

### st0b/lake_entry_scenes.c

2 functions; 2 local/parameter identifiers.

| Function | Local/parameter substitutions |
| --- | --- |
| `func_80100A64` | `var_a0` → `code` |
| `func_80100FDC` | `arg0` → `rec` |

### st0b/scene_and_near_actors.c

19 functions; 24 local/parameter identifiers. New comments: `func_80101FB4`.

| Function | Local/parameter substitutions |
| --- | --- |
| `func_80102DD8` | `arg0` → `rec`, `arg1` → `blk` |
| `func_80103410` | `arg0` → `rec`, `arg1` → `blk` |
| `func_80103C10` | `arg0` → `rec`, `arg1` → `blk` |
| `func_8010444C` | `arg0` → `rec`, `arg1` → `blk` |
| `func_80105404` | `arg0` → `rec` |
| `func_8010552C` | `arg0` → `rec` |
| `func_80105790` | `arg0` → `rec` |
| `func_801060F8` | `arg0` → `rec` |
| `func_80106550` | `arg0` → `rec` |
| `func_80107A14` | `arg0` → `rec` |
| `func_80107D64` | `arg0` → `rec` |
| `func_80107F44` | `arg0` → `rec` |
| `func_80108804` | `arg0` → `rec` |
| `func_801089CC` | `arg0` → `rec` |
| `func_80108D24` | `arg0` → `rec` |
| `func_80108DC8` | `arg0` → `rec` |
| `func_80109858` | `arg0` → `rec` |
| `func_80109A60` | `arg0` → `rec` |
| `func_80109BB8` | `arg0` → `rec`, `arg1` → `mode` |

### st0b/effects_and_shots.c

22 functions; 38 local/parameter identifiers.

| Function | Local/parameter substitutions |
| --- | --- |
| `func_8010BED8` | `arg0` → `rec`, `arg1` → `blk` |
| `func_8010C3B0` | `arg0` → `obj`, `arg1` → `chase` |
| `func_8010C69C` | `arg0` → `rec` |
| `func_8010D288` | `arg0` → `rec` |
| `func_8010D494` | `arg0` → `rec` |
| `func_8010D8D0` | `arg1` → `blk` |
| `func_8010DA20` | `arg1` → `blk` |
| `func_8010E36C` | `arg0` → `rec`, `sp10` → `base_tab` |
| `func_8010E5F0` | `arg0` → `rec` |
| `func_8010F160` | `arg0` → `rec` |
| `func_8010F29C` | `arg0` → `rec`, `sp10` → `rot`, `sp18` → `scale`, `temp_s1` → `mat`, `temp_s0` → `dz`, `temp_s2` → `dx` |
| `func_8010F534` | `arg0` → `rec` |
| `func_8010FB6C` | `arg0` → `rec`, `temp_a1` → `pz` |
| `func_8011010C` | `arg0` → `out`, `arg1` → `rec` |
| `func_8011083C` | `arg0` → `rec`, `sp28` → `pos` |
| `func_80111884` | `arg0` → `rec` |
| `func_80113848` | `arg0` → `rec` |
| `func_8011396C` | `arg0` → `rec`, `temp_v0` → `left` |
| `func_80113A60` | `arg0` → `rec` |
| `func_80114838` | `arg0` → `rec`, `sp10` → `frame` |
| `func_80114C94` | `arg0` → `rec`, `temp_a0` → `k`, `temp_a2` → `st`, `temp_v1` → `next` |
| `func_80115570` | `arg0` → `rec` |

### st0b/lake_encounter.c

11 functions; 16 local/parameter identifiers.

| Function | Local/parameter substitutions |
| --- | --- |
| `func_801170A8` | `arg0` → `rec` |
| `func_80117220` | `arg0` → `rec`, `temp_v1_2` → `count`, `temp_v1` → `step` |
| `func_80117F0C` | `arg0` → `rec` |
| `func_80118404` | `arg0` → `rec` |
| `func_80118450` | `arg0` → `rec` |
| `func_801184C0` | `temp_v0` → `new_x`, `temp_v1` → `new_y` |
| `func_8011850C` | `arg0` → `rec` |
| `func_80118730` | `arg0` → `rec` |
| `func_80118758` | `arg0` → `rec`, `temp_v1` → `step` |
| `func_801187D4` | `arg0` → `rec`, `temp_v1` → `step` |
| `func_80118824` | `arg0` → `rec` |

### st0b/stage_start_step.c

1 functions; 1 local/parameter identifiers.

| Function | Local/parameter substitutions |
| --- | --- |
| `func_80118D40` | `arg0` → `rec` |

### st14/stage_entry_and_scene_25.c

2 functions; 3 local/parameter identifiers.

| Function | Local/parameter substitutions |
| --- | --- |
| `func_80100A54` | `arg0` → `rec`, `temp_v1` → `step` |
| `func_80100B88` | `arg0` → `rec` |

### st14/lake_scene.c

1 functions; 2 local/parameter identifiers.

| Function | Local/parameter substitutions |
| --- | --- |
| `func_801010A8` | `arg0` → `rec`, `temp_a0` → `obj` |

### st14/stage_objects.c

2 functions; 3 local/parameter identifiers.

| Function | Local/parameter substitutions |
| --- | --- |
| `func_801035A8` | `arg0` → `rec`, `temp_v0` → `angle` |
| `func_801061B4` | `arg0` → `rec` |

### st14/actor_attacks.c

2 functions; 2 local/parameter identifiers.

| Function | Local/parameter substitutions |
| --- | --- |
| `func_80107108` | `arg0` → `rec` |
| `func_801080F4` | `sp18` → `ofs` |

### st14/interactive_and_patrol_actors.c

16 functions; 45 local/parameter identifiers. New comments: `func_80108E68`.

| Function | Local/parameter substitutions |
| --- | --- |
| `func_80108940` | `arg0` → `rec` |
| `func_801089B0` | `temp_v0` → `left` |
| `func_80108C70` | `arg0` → `dst`, `arg1` → `angle`, `arg2` → `pz`, `arg3` → `py`, `arg4` → `px`, `var_s2` → `pz_abs`, `var_s1` → `px_adj`, `var_a0` → `ang` |
| `func_80108D50` | `arg0` → `rec` |
| `func_80108E68` | `arg0` → `rec` |
| `func_80109B0C` | `arg0` → `rec` |
| `func_80109E1C` | `arg0` → `raw` |
| `func_8010AC08` | `arg0` → `rec`, `temp_s1` → `val_y`, `temp_v0` → `b66`, `temp_v0_2` → `b66_next` |
| `func_8010AE34` | `arg0` → `rec`, `temp_v0` → `next` |
| `func_8010BBBC` | `arg0` → `rec`, `temp_s0` → `at`, `temp_v0` → `v` |
| `func_8010C068` | `arg0` → `rec`, `var_a1` → `play`, `temp_v0` → `left`, `temp_v1` → `b_a4`, `temp_v2` → `st`, `temp_v3` → `val` |
| `func_8010C148` | `arg0` → `rec`, `var_a0` → `play`, `var_s1` → `advance`, `temp_v1` → `b_a4`, `temp_v2` → `st` |
| `func_8010C2BC` | `arg0` → `rec`, `temp_v0` → `left` |
| `func_8010C550` | `arg0` → `rec` |
| `func_8010C830` | `arg0` → `rec`, `temp_v1` → `old_x`, `var_a1` → `cross` |
| `func_8010CAAC` | `arg0` → `rec`, `temp_a0` → `hit`, `temp_v0` → `left`, `temp_v1_2` → `f32c`, `temp_s1` → `sub` |

### st14/boss_and_lake_group.c

14 functions; 17 local/parameter identifiers. New comments: `func_8010E454`.

| Function | Local/parameter substitutions |
| --- | --- |
| `func_8010D374` | `arg0` → `rec` |
| `func_8010D890` | `arg0` → `at` |
| `func_8010D8FC` | `arg0` → `rec` |
| `func_8010DEF8` | `arg0` → `rec` |
| `func_8010E304` | `temp_s1` → `sub` |
| `func_8010E454` | `temp_s1` → `sub` |
| `func_8010E5DC` | `arg0` → `obj`, `arg1` → `sel` |
| `func_8010E8C8` | `arg0` → `rec` |
| `func_8010E95C` | `arg0` → `rec` |
| `func_80110970` | `arg0` → `rec` |
| `func_80112ECC` | `arg0` → `rec` |
| `func_80113110` | `arg0` → `rec` |
| `func_801131A4` | `arg0` → `rec`, `var_v0` → `ret` |
| `func_801131F0` | `arg0` → `rec`, `var_v0` → `ret` |


### Deferred work

Renames that would add an extentlint finding on a changed line (untagged byte view, `D_800B51B0[0]` PL_WORK spelling or unprototyped declaration) were reverted; these functions keep their BASE names:

- st14 `boss_and_lake_group.c`: `func_80111E10`, `func_801123AC`.
- st14 `stage_objects.c`: `func_8010178C`, `func_80105FC4`, `func_80106568`.
- st14 `actor_attacks.c`: `func_80107440`, `func_8010770C`, `func_801079B0`, `func_80107C2C`, `func_80107D64`.
- st0b `effects_and_shots.c`: `func_8010A558`, `func_8010B320`, `func_8010B8D4`, `func_8010CD90`, `func_8010CEE0`, `func_8010DC28`, `func_8010F1F4`, `func_80111970`, `func_80111D44`, `func_8011250C`, `func_80113410`, `func_8011352C`, `func_80114F54`, `func_80114360`, `func_8010CC94`, `func_8010E574`.
- st0b `scene_and_near_actors.c`: `func_80102AA8`, `func_80102B30`, `func_80102BDC`, `func_80102CB4`, `func_80102F98`, `func_801030BC`, `func_80103724`, `func_80103BC8`, `func_80103D5C`, `func_80103DE0`, `func_80103E68`, `func_80103F3C`, `func_8010403C`, `func_801040E8`, `func_801041A8`, `func_80104254`, `func_80104404`, `func_801053B0`, `func_801078B0`, `func_80107C7C`, `func_8010920C`, `func_801095B0`.
- st0b `lake_encounter.c`: `func_80117938`.
- st0b `text.c`: `func_80100AF8`.

Partly renamed: the renames below were kept; the listed identifiers keep their BASE names because renaming them would add an extentlint finding on a changed line:

| Function | File | Renamed | Keeps BASE name |
|---|---|---|---|
| `func_80108D50` | st14 `interactive_and_patrol_actors.c` | `arg0` → `rec` | `temp_v0` |
| `func_80109B0C` | st14 `interactive_and_patrol_actors.c` | `arg0` → `rec` | `temp_s1` |
| `func_8010C148` | st14 `interactive_and_patrol_actors.c` | `arg0` → `rec`, `var_a0` → `play`, `var_s1` → `advance`, `temp_v1` → `b_a4`, `temp_v2` → `st` | `temp_s2`, `temp_v0`, `temp_v3` |
| `func_8010D8FC` | st14 `boss_and_lake_group.c` | `arg0` → `rec` | `temp_v0` |
| `func_801080F4` | st14 `actor_attacks.c` | `sp18` → `ofs` | `arg0` |
| `func_8010C69C` | st0b `effects_and_shots.c` | `arg0` → `rec` | `arg1` |
| `func_8010D494` | st0b `effects_and_shots.c` | `arg0` → `rec` | `arg1` |

### Skipped (changed on master after BASE)

- st0b `effects_and_shots.c`: `func_80110964`, `func_80110EDC`, `func_80113120`, `func_8011285C`, `func_80115E9C`, `func_8011602C`, `func_801112BC`.
- st0b `scene_and_near_actors.c`: `StgChoiceTail`, `func_80107F78`, `func_80109C08`, `Stg_rowtab_create`.
- st0b `lake_encounter.c`: `func_801185D4`, `func_801186E8`.

No other lane (farmhits, lane3, lane4, swfix, lane6) changes st0b or st14.

## m7-retry16f r1

| File | Commented | Functions with renamed locals/parameters | Names given |
| --- | --- | --- | --- |
| `src/ovl/st0b/effects_and_shots.c` | `func_8010F3B8` | `func_8010F3B8` (parameter `rec`, quad view `obj`) | none (the st19 twin `func_80109A38` is unnamed; purpose not certain) |

## m7-ptrpass1 r1

| File | Commented | Functions with renamed locals/parameters | Names given |
| --- | --- | --- | --- |
| `src/ovl/st0b/scene_and_near_actors.c` | `func_80103BC8`, `func_80104404` (fields, not an s16 array) | `func_80102B30`, `func_80102CB4`, `func_80103020`, `func_80103144`, `func_80103240`, `func_80103724`, `func_801037AC` (also `r` to `rec`), `func_801038C0`, `func_8010395C`, `func_80103A1C`, `func_80103E68`, `func_80103F3C`, `func_8010403C`, `func_801040E8`, `func_80104254`, `func_801042DC`: the local at +0x4E0 is now `tab` (was `sub`, `p` or `table_state`) | none (what the +0x4E0 scripts animate is not known) |

## m7-ptrpass2 r1

| File | Commented | Functions with renamed locals/parameters | Names given |
| --- | --- | --- | --- |
| `src/ovl/st0b/scene_and_near_actors.c` | `Stg_near_actor_init` (shortened); `func_8010295C`, `func_80102AA8`, `func_80102BDC`, `func_801035D0`, `func_801041A8` (FUNCTIONAL notes gone) | `func_8010295C`, `func_80102AA8`, `func_80102BDC`, `func_801035D0`, `func_801041A8` (local to `tab`, as in the m7-ptrpass1 handlers) | none: what the +0x4E0 scripts animate is not known |
| `src/ovl/st06/leashed_scene_actors.c` | `func_8011611C`, `func_8011620C`, `func_80116304`, `func_80116394`, `func_80116488`, `func_80116570`, `func_8011680C`, `func_80116994` (FUNCTIONAL notes gone) | `func_8011680C` (parameter `h` to `r`) | none |

## m7-retry22a r1

No new names: each function's one-line behaviour is an init step or a store sequence whose role is not known, so `func_` stays.

| function | unit | comment | locals | new names |
| --- | --- | --- | --- | --- |
| `func_80101350` | `st0c/subgate_scene_and_near_actors.c` | kept | none | none |
| `func_80113C30` | `st00/ruin_objects.c` | kept | `e` to `fx` | none |
| `func_80107130` | `st0b/text_80101270.c` | kept | none | none |
| `func_80103FC4` | `st0b/text_80101270.c` | kept | none | none |
| `func_80102F98` | `st0b/text_80101270.c` | kept | none | none |
| `func_801030BC` | `st0b/text_80101270.c` | kept | none | none |
| `func_80103DE0` | `st0b/text_80101270.c` | kept | none | none |
| `func_80113C30` | `st00/text_80111718.c` | kept | `e` to `fx` | none |
| `func_80107130` | `st0b/scene_and_near_actors.c` | kept | none | none |
| `func_80103FC4` | `st0b/scene_and_near_actors.c` | kept | none | none |
| `func_80102F98` | `st0b/scene_and_near_actors.c` | kept | none | none |
| `func_801030BC` | `st0b/scene_and_near_actors.c` | kept | none | none |
| `func_80103DE0` | `st0b/scene_and_near_actors.c` | kept | none | none |
| `func_80117AB4` | `st1a/actor_chaser.c` | kept | none | none |
| `func_80114A7C` | `st1a/actor_chaser.c` | scale and colour corrected | none | none |
| `func_80112134` | `st1a/ground_actors.c` | scale and colour, `obj` for `rec` | none | none |
| `func_8011277C` | `st1a/ground_actors.c` | kept | none | none |
| `func_8010C1C8` | `st1a/near_actor_modes.c` | scale and colour corrected, f78 added | none | none |

## m7-retry23c r1

| function | unit | comment | locals | new names |
| --- | --- | --- | --- | --- |
| `func_80102F98` | `st0b/scene_and_near_actors.c` | the +0x15C word as scale z and colour | none | none |
| `func_801030BC` | `st0b/scene_and_near_actors.c` | the +0x15C word as scale z and colour | none | none |
| `func_80103DE0` | `st0b/scene_and_near_actors.c` | the +0x15C word as scale z and colour | none | none |
| `func_80103FC4` | `st0b/scene_and_near_actors.c` | the +0x15C word as scale z and colour | none | none |
| `func_80107130` | `st0b/scene_and_near_actors.c` | the +0x15C word as scale z and colour | none | none |
| `func_801119CC` | `st13/walker.c` | shortened (fields, not offsets) | none (`grp`, `life`, `height` kept) | file-local view `StgSlot4E0` |
| `func_80112348` | `st13/actor4e0.c` | shortened | `o` to `spawned` | `StgSub4E0` gains `f02`, `f08` |
| `func_80112638` | `st13/actor4e0.c` | shortened | none | `StgSub4E0` gains `f04`, `f3E` |

## m7-retry25d r1

| function | unit | comment | locals | new names |
| --- | --- | --- | --- | --- |
| `func_8010B3F4` | `st0b/effects_and_shots.c` | shortened (scale, colour, steps) | none | none (object kind unknown) |
| `func_8010E574` | `st0b/effects_and_shots.c` | shortened | none | none (object kind unknown) |
| `func_8010CC94` | `st0b/effects_and_shots.c` | shortened | none | none (object kind unknown) |
| `func_80102D54` | `st02/opening_flight_scene.c` | shortened | none | none (object kind unknown) |
| `func_8010FE4C` | `st05/near_actors.c` | shortened | `pos` to `unused_fix` | none (object kind unknown); view `St05Sub368` (file-local) |
| `func_80101DF4` | `st0a/woods_scenes_and_hopper.c` | shortened | none (`h`/`obj`/`sub` kept) | none (family F205 unnamed) |

## m7-rul111h r1

Carry Q1 promotions keep their address names because the owning actor/effect identities are unproven.
The original behavior comments and field/global names remain.

- `st17 func_80102A44`: `h` to `entry`, `p` to `spark`, `id` to `table_value`.
- `st1b func_8010C3EC`: `h` to `header`, `obj` to `rec`.
- `st00 func_8010388C`: `s` to `group`, `v` to `movement`, `r` to `probe`, `t` to `countdown`, `tab` to `steps`.
- `st0b func_8010B6D8`: `h` to `group_words`, `grp` to `group`.
- `st0b func_8010D118`: `h` to `group_words`, `grp` to `group`.
- `st0b func_8011285C`: `pl` to `player`, `a1` to `event_id`, `s1` to `sequence_id`, `a0` to `flag_id`, `col` to `camera_address`, `c` to `camera_entry`, `sub` to `unused`.

`kind_x4`, `kind_x16`, `color`, `packet`, and `rec` already describe their roles. No shared symbol rename is proposed.

Final linked formlint evidence for st0b `func_8010B6D8`: caching the three `f0E` reads differs by 9 listing lines, 508 to 496 B. The NEEDED comment records these figures.

## m7-rulings2 r1

| function | name | locals / parameters | globals / fields |
|---|---|---|---|
| Leash state 0 (nine overlay addresses in [the naming index](../naming.md)) | `Stg_leash_obj_init` | `rec` and `ground_y` kept | Kind-specific `home`; the shared state table names stay at their offsets. |
| st0b `func_8010AE94` | `St0b_init_oscillating_actor` | `rec` and `state_data` kept | `yaw_step` names the kind's signed byte at +0x0F. |

## m7-stgsingle18 r1

Named 52 single-overlay functions covering 5,272 linked bytes. st03 has 5 (356 B),
st04 has 24 (1,740 B), st05 has 4 (296 B), st06 has 8 (1,296 B), st0b has 3 (344 B),
st0c has 3 (548 B), and st0d has 5 (692 B). Most are area-table handlers that spawn
an object list on their first step; their names spell the list numbers while the
lists' contents are open. The rest are the City Hall license scene step and its
spawned-actor state-2 pass, two Boat Shop flag transitions, a Lake Jyun flag
transition, the Sub-Gate entry handoff, flag-table variants of Stg_flag_1FF_set and
four stage-request helpers written in the Stg_req layout. Caller cleanup in st0b and
st0d dropped duplicate declarations, dropped one cast formlint matched without and
spelled Player_work f00 through PL_WORK. The [Names table](../naming.md#names) records
the table slots and callers.

## m7-stgpair7 r1

Ruling 21 (user 2026-11-22, narrow scope) holds: at BASE `65c1cb42cb` `tools/namepreflight.py`'s own matcher finds another
lane's claim row on all 178 stage source files (`src/ovl/st*/*.c`), so the pass changes no code. Twenty-seven families
(74 functions, 5,640 B one copy each, 14,880 B in all) became `(proposed)` rows in `docs/naming.md`, section
"m7-stgpair7 r1". Five clusters:

- The st09/st0e/st13 leaper (18 families): init, frame update, action pick, wall and ground check, hit-test queue, walk,
  turn back, wait, turn to the player, approach, leap, rebound, and the one-hit death. Names from the mode table
  `D_8011E32C` and the bodies.
- The st0b/st0d owner-tied slot emitter (6 families): the variant dispatcher, the shared init, the spiral, spread and
  single steps, and the one-packet draw beside `Stg_draw_slot_pair_spread`.
- st13/st1a: sub-state 0 of the slot-6 sub-table (an arc until f74 clears, then the life check).
- st02/st17/st1e: the texture record set-up (`Stg_texture_spawn_set`, the name its comment proposed).
- st05/st06/st08: the release of a record group.

Left: the stgpair6 rows and the families it left (st06 same-unit pairs; the st0b/st0d `D_8011BB84` class); cut-scene
timeline handlers whose event is not shown (st0b/st0c `func_80118978`, `func_80118B38`, `func_801188B4`); the st05/st06/st08
`func_8012A83C` speed rule and its loop `func_8012A778` (the record kind is not shown); st03/st1b `func_8010E198` (lane6's
open naming diff mentions `func_80106F04`).

## m7-stgpair8 r1

Ruling 21 (user 2026-11-22, narrow scope) still holds at BASE `3c6e5d3787`: every one of the 178 stage source files has another
lane's claim row, so the pass changes no code. Twenty-one families (44 functions, 2,932 B one copy each, 6,076 B in all) became
`(proposed)` rows in `docs/naming.md`, section "m7-stgpair8 r1". Clusters:

- st0b/st0d `D_8011BB84` class: the variant dispatcher and variant 3, the hovering object that bobs on the sine table.
- st0b/st0d: the step of the kind-0x1D oscillating actor (beside `St0b_init_oscillating_actor`).
- st06/st0b: the init and step of a record that follows actor slot 0.
- st03/st04/st06: the route mode (phase runner and the 0x1E-tick pause beside `Stg_follow_waypoint_route`).
- st05/st09: the two-block cycle (init and step); st05/st06 the actor step with shadow and hit queue; st09/st14/st1a the
  near-record queue of `Stg_actor_update`; st05/st08 the window node bound to a fixed tile; st05/st0e the floater's mask 0x02 mode.
- st13/st1a: mode 0 idle-until-hit and mode 5 turn; st03/st13 the flag 0x1FF table entry with the flag 0x238 spawn; st0b/st0c the
  Z-turn pair; st0b/st0e the effect lifetime init; st03/st1b the actor set-up on the floor; st14 the actor phase update.

Left: the st19 copies of the st14 phase update (two copies in one overlay need two names); the same-overlay pairs (st06, st05,
st00, st04, st15, st19, st1b); the `UNKNOWN` pieces `tools/families.py` lists (no source function names them); the stgpair6/7 rows.

## m7-stgunblock8 r1 family 496

Stg_slot_emitter_spiral_step from m7-stgpair7 r1: 496 B per copy; table slot 1, six spiral slots with a growing f0F step; negative Y is up. D7 demoted preserving the original C before this identifier-only rename. Full ELF extents were masked against all 10,017 function symbols above 16 B, including main; exactly these two copies. No body form or member token changed.

- `st0b func_80115570` -> `Stg_slot_emitter_spiral_step`.
- `st0d func_8010B08C` -> `Stg_slot_emitter_spiral_step`.

## m7-stgunblock8 r1 family 276

Stg_turn_z_variant_update from m7-stgpair9 r1: 276 B per copy; kind-0x21 variant runner initializes and scales its matrix, then multiplies the Z rotation. D5 demoted preserving the original C before this identifier-only rename. Full ELF extents were masked against all 10,017 function symbols above 16 B, including main; exactly these two copies. No body form or member token changed.

- `st0b func_801185D4` -> `Stg_turn_z_variant_update`.
- `st0c func_8010B6D8` -> `Stg_turn_z_variant_update`.

## m7-stgfam5plus5 r1: st0b

- `st0b:func_8010CC38` -> `St0b_defer_record_3C0_free_CC38`: sole direct callee `func_80031824` establishes the pool release; identifier-only rename and complete consumers.
- `st0b:func_8010CEA0` -> `St0b_defer_record_3C0_free_CEA0`: sole direct callee `func_80031824` establishes the pool release; identifier-only rename and complete consumers.
- `st0b:func_8010E34C` -> `St0b_defer_record_3C0_free_E34C`: sole direct callee `func_80031824` establishes the pool release; identifier-only rename and complete consumers.
- `st0b:func_801134D0` -> `St0b_defer_record_48_free_34D0`: sole direct callee `func_80031988` establishes the pool release; identifier-only rename and complete consumers.
- `st0b:func_80113A40` -> `St0b_defer_record_48_free_3A40`: sole direct callee `func_80031988` establishes the pool release; identifier-only rename and complete consumers.
- `st0b:func_80114B24` -> `St0b_defer_record_48_free_4B24`: sole direct callee `func_80031988` establishes the pool release; identifier-only rename and complete consumers.
- `st0b:func_80114E3C` -> `St0b_defer_record_48_free_4E3C`: sole direct callee `func_80031988` establishes the pool release; identifier-only rename and complete consumers.
- `st0b:func_80115048` -> `St0b_defer_record_48_free_5048`: sole direct callee `func_80031988` establishes the pool release; identifier-only rename and complete consumers.
- `st0b:func_80115760` -> `St0b_defer_record_48_free_5760`: sole direct callee `func_80031988` establishes the pool release; identifier-only rename and complete consumers.
- `st0b:func_801026E4` -> `St0b_advance_scene_script_record_26E4`: New individual name, sole direct callee `func_8001F158`; no constant arguments. Verified behaviour in src/main/scene_script.c; identifier-only rename and complete consumers.
- `st0b:func_801070B0` -> `St0b_free_multi_part_actor_and_child_70B0`: New individual name, sole direct callee `St0b_free_multi_part_actor_and_child`; no constant arguments. Verified behaviour in the named direct callee and its definition; identifier-only rename and complete consumers.
- `st0b:func_8010F1B4` -> `St0b_spawn_kind5_effect_at_pos_F1B4`: New individual name, sole direct callee `Stg_fx_spawn_kind5_at_pos`; no constant arguments. Verified behaviour in the named direct callee and its definition; identifier-only rename and complete consumers.
- `st0b:func_8010F1D4` -> `St0b_spawn_kind5_effect_at_pos_F1D4`: New individual name, sole direct callee `Stg_fx_spawn_kind5_at_pos`; no constant arguments. Verified behaviour in the named direct callee and its definition; identifier-only rename and complete consumers.
- `st0b:func_80116A68` -> `St0b_defer_record_24_free_6A68`: New individual name, sole direct callee `func_800319F4`; no constant arguments. Verified behaviour in src/main/pool_bearing.c; identifier-only rename and complete consumers.

## m7-stgsingle34 r1 — mode and payload wrapper

Applied m7-stgapply29 r1 proposal `st0b:func_80103D5C` -> `St0b_step_mode_and_payload` (132 B), consolidating its identical duplicate proposal. D_8011A938[f09] dispatch precedes optional animation and the conditional +0x4E0 payload-script call. The only non-identifier C edit adds the missing PS1-layout comment; FAKEMATCH(D7) body tokens and its assembly-derived fixture oracle stay unchanged. The fixture and registry identifiers follow the new name. Lane6 m7-stgfam5plus6 claims neighboring functions, not this wrapper or the changed declarations.

## m7-namepass1 r1

| Address | Name | Evidence |
|---|---|---|
| `0x80109B68` | `Stg_near_stand_anim` | Behaviour (m7-namepass1 r1). Near-actor stand and idle handlers store the result in fAC. Returns animation index 1 for low-byte kind 0x11 and 0 otherwise. All 13 in-scope copies have the same 16 linked bytes. |
| `0x8010E8A0` | `Stg_dispatch_homing_shot_state` | Behaviour (m7-namepass1 r1). The linked `D_8011B610` table selects the handler by `f08`. The table starts and steps the homing shot. |
| `0x801134F0` | `Stg_dispatch_fading_particle_state` | Behaviour (m7-namepass1 r1). The linked `D_8011BC60` table selects the handler by `f08`. The handlers initialize the particle, fade it and defer release. |

## m7-namepass4 r1

| Address | Name | Evidence |
|---|---|---|
| `st0b 0x80103238` | `St0b_idle_animation_script_4` (was `func_80103238`) | Behaviour: Slot 4 of the animation script table D_8011A570 returns without updating the record. |
| `st0b 0x80103BC0` | `St0b_idle_lake_cued_actor_7` (was `func_80103BC0`) | Behaviour: Slot 7 of the lake cued actor table D_8011A75C returns without updating the record. |
| `st0b 0x80107298` | `St0b_idle_drift_actor_3` (was `func_80107298`) | Behaviour: Slot 3 of the drift actor table D_8011ABEC returns without updating the record. |
| `st0b 0x8010F0FC` | `Stg_idle_homing_shot_2` (was `func_8010F0FC`) | Behaviour: Slot 2 of the homing shot table D_8011B610 returns without updating the record. |
| `st0b 0x8010F158` | `Stg_idle_homing_shot_sound_0` (was `func_8010F158`) | Behaviour: Slot 0 of the homing shot sound table D_8011B5F8 returns without updating the record. |
| `st0b 0x801183FC` | `Stg_idle_turn_z_offset_xplus_0` (was `func_801183FC`) | Behaviour: Slot 0 of the turn z offset xplus table D_8011C40C returns without updating the record. |
| `st0b 0x80118448` | `Stg_idle_turn_z_offset_xplus_2` (was `func_80118448`) | Behaviour: Slot 2 of the turn z offset xplus table D_8011C40C returns without updating the record. |
| `st0b 0x801184B8` | `Stg_idle_turn_z_offset_xminus_0` (was `func_801184B8`) | Behaviour: Slot 0 of the turn z offset xminus table D_8011C41C returns without updating the record. |
| `st0b 0x80118504` | `Stg_idle_turn_z_offset_xminus_2` (was `func_80118504`) | Behaviour: Slot 2 of the turn z offset xminus table D_8011C41C returns without updating the record. |
| `st0b 0x80118578` | `Stg_idle_turn_z_mode_0` (was `func_80118578`) | Behaviour: Stg_turn_z_unless_mode_0 calls this empty hook when the mode byte is zero. |

## m7-namepass12 r1
- `Stg_near_actor_run` uses `St0b_near_actor_handlers`. The f08 selector dispatches the actor. Named slots include [0] Stg_near_actor_init, [1] Stg_near_actor_step, [2] Stg_near_actor_release.
- `Stg_near_actor_step` uses `St0b_near_actor_mode_handlers`. The f09 selector dispatches the actor. Named slots include [0] Stg_idle_run, [1] Stg_near_mode1_run, [2] Stg_near_mode2_run, [3] Stg_wander_run.
- `Stg_idle_run` uses `St0b_idle_state_handlers`. The state selector dispatches the actor. Named slots include [0] Stg_idle_wait_start, [1] Stg_idle_wait, [2] Stg_idle_action_end, [3] Stg_idle_anim_wait.
- `Stg_near_mode1_run` uses `St0b_near_mode1_state_handlers`. The state selector dispatches the actor. Named slots include [0] Stg_near_mode1_begin, [1] Stg_near_mode1_pick, [2] Stg_near_mode1_walk, [3] Stg_near_mode1_wait.
- `Stg_near_mode2_run` uses `St0b_near_mode2_state_handlers`. The state selector dispatches the actor. Named slots include [0] Stg_near_mode2_begin, [1] Stg_near_mode2_pick, [2] Stg_near_mode2_walk, [3] Stg_turn_step.
- `Stg_near_mode4_run` uses `St0b_near_mode4_step_handlers`. The sub.cnt selector dispatches the actor. Named slots include [0] Stg_near_mode4_face_begin, [1] Stg_near_mode4_face_track, [2] Stg_near_mode4_face_anim_wait, [3] Stg_near_mode4_face_end.
- `Stg_near_mode5_run` uses `St0b_near_mode5_step_handlers`. The sub.cnt selector dispatches the actor. Named slots include [0] Stg_near_mode5_face_begin, [1] Stg_near_mode5_face_track, [2] Stg_near_mode5_face_end.
- `Stg_near_mode6_run` uses `St0b_near_mode6_step_handlers`. The sub.cnt selector dispatches the actor. Named slots include [0] Stg_near_mode6_begin, [1] Stg_near_mode4_face_track, [2] Stg_near_mode4_face_anim_wait, [3] Stg_near_mode4_face_end.
- `Stg_near_mode8_run` uses `St0b_near_mode8_step_handlers`. The sub.cnt selector dispatches the actor. Named slots include [0] Stg_near_mode8_face_begin, [1] Stg_near_mode8_face_track, [2] Stg_near_mode8_face_end.
- `Stg_throwable_run` uses `St0b_throwable_handlers`. The f08 selector dispatches the actor. Named slots include [0] Stg_throwable_launch, [1] Stg_throwable_fly, [2] Stg_throwable_break, [3] Stg_step_launched_object_blink_out.
- `Stg_anim_run` uses `St0b_anim_handlers`. The f08 selector dispatches the actor. Named slots include [0] Stg_anim_start, [1] Stg_anim_update.
- `St0b_homing_orb_handlers`: `St0b_dispatch_homing_orb` at `src/ovl/st0b/effects_and_shots.c:3081`. The f08 selector dispatches to [0] Stg_homing_orb_init, [1] Stg_homing_orb_grow, [2] Stg_homing_orb_fly, [3] Stg_homing_orb_fade.
- `St0b_slot0_follower_handlers`: `St0b_dispatch_slot0_follower` at `src/ovl/st0b/effects_and_shots.c:3883`. The f08 selector dispatches to [0] Stg_follow_slot0_init, [1] Stg_follow_slot0_step, [2] Stg_follow_slot0_jitter_step.
- `St0b_sprite_fx_handlers`: `St0b_dispatch_sprite_fx` at `src/ovl/st0b/effects_and_shots.c:5221`. The f08 selector dispatches to [0] Stg_sprite_fx_init, [1] Stg_sprite_fx_fade_grow, [2] Stg_sprite_fx_brighten, [3] Stg_sprite_fx_fade_shrink.
- `St0b_spiral_emitter_handlers`: `St0b_dispatch_spiral_emitter` at `src/ovl/st0b/effects_and_shots.c:5903`. The f08 selector dispatches to [0] Stg_slot_emitter_init, [1] Stg_slot_emitter_spiral_step, [2] St0b_defer_record_48_free_5760.
- `St0b_spread_emitter_handlers`: `St0b_dispatch_spread_emitter` at `src/ovl/st0b/effects_and_shots.c:6051`. The f08 selector dispatches to [0] Stg_slot_emitter_init, [1] Stg_slot_emitter_spread_step, [2] St0b_defer_record_48_free_5760.
- `St0b_single_emitter_handlers`: `St0b_dispatch_single_emitter` at `src/ovl/st0b/effects_and_shots.c:6159`. The f08 selector dispatches to [0] Stg_slot_emitter_init, [1] Stg_slot_emitter_single_step, [2] St0b_defer_record_48_free_5760.
- `St0b_phased_sprite_fx_handlers`: `St0b_dispatch_phased_sprite_fx` at `src/ovl/st0b/effects_and_shots.c:6250`. The f08 selector dispatches to [0] St0b_start_phased_sprite_fx, [1] St0b_age_phased_sprite_fx.
- `St0b_lake_boat_encounter_handlers`: `St0b_dispatch_lake_boat_encounter` at `src/ovl/st0b/effects_and_shots.c:6419`. The f08 selector dispatches to [0] Stg_setup_lake_boat_encounter, [1] Stg_lake_step_run, [2] St0b_defer_record_24_free_6A68.
- `St0b_vram_strips_handlers`: `St0b_dispatch_vram_strips` at `src/ovl/st0b/lake_encounter.c:1168`. The f08 selector dispatches to [0] St0b_init_vram_strip_scroll, [1] Stg_scroll_vram_strips.

## m7-namepass12fix1 r1

Unit-prefix 18 family data names for the shared PC symbol set. Function names and body forms are preserved.
- `0x8011C164`: `St0b_anim_handlers` mirrors `Stg_anim_handlers` (family).
- `0x8011B658`: `St0b_homing_orb_handlers` mirrors `Stg_homing_orb_handlers` (family).
- `0x8011B1A0`: `St0b_idle_state_handlers` mirrors `Stg_idle_state_handlers` (family).
- `0x8011C16C`: `St0b_lake_boat_encounter_handlers` mirrors `Stg_lake_boat_encounter_handlers` (family).
- `0x8011B170`: `St0b_near_actor_handlers` mirrors `Stg_near_actor_handlers` (family).
- `0x8011B17C`: `St0b_near_actor_mode_handlers` mirrors `Stg_near_actor_mode_handlers` (family).
- `0x8011B1F0`: `St0b_near_mode1_state_handlers` mirrors `Stg_near_mode1_state_handlers` (family).
- `0x8011B28C`: `St0b_near_mode2_state_handlers` mirrors `Stg_near_mode2_state_handlers` (family).
- `0x8011B354`: `St0b_near_mode4_step_handlers` mirrors `Stg_near_mode4_step_handlers` (family).
- `0x8011B364`: `St0b_near_mode5_step_handlers` mirrors `Stg_near_mode5_step_handlers` (family).
- `0x8011B370`: `St0b_near_mode6_step_handlers` mirrors `Stg_near_mode6_step_handlers` (family).
- `0x8011B39C`: `St0b_near_mode8_step_handlers` mirrors `Stg_near_mode8_step_handlers` (family).
- `0x8011BE6C`: `St0b_single_emitter_handlers` mirrors `Stg_single_emitter_handlers` (family).
- `0x8011B76C`: `St0b_slot0_follower_handlers` mirrors `Stg_slot0_follower_handlers` (family).
- `0x8011BE54`: `St0b_spiral_emitter_handlers` mirrors `Stg_spiral_emitter_handlers` (family).
- `0x8011BE60`: `St0b_spread_emitter_handlers` mirrors `Stg_spread_emitter_handlers` (family).
- `0x8011BCBC`: `St0b_sprite_fx_handlers` mirrors `Stg_sprite_fx_handlers` (family).
- `0x8011B758`: `St0b_throwable_handlers` mirrors `Stg_throwable_handlers` (family).

## m7-namepass15 r1

One name stem per stage-shared role across st00..st1e (data `St<NN>_<stem>`). Rows: [docs/naming/st0b.md](../naming/st0b.md#m7-namepass15-r1).

- `D_8011B0F4` -> `St0b_near_walk_speeds` (role `near_walk_speeds`; identifier-only).
- `D_8011B1B0` -> `St0b_idle_wait_delays` (role `idle_wait_delays`; identifier-only).
- `D_8011B388` -> `St0b_near_mode7_step_handlers` (role `near_mode7_step_handlers`; identifier-only).
- `D_8011B2E8` -> `St0b_wander_state_handlers` (role `wander_state_handlers`; identifier-only).
- `D_8011C054` -> `St0b_anim_scripts` (role `anim_scripts`; identifier-only).
- `D_80119814` -> `St0b_area_handler_rows` (role `area_handler_rows`; identifier-only).
- `D_8011B634` -> `St0b_sprite_drop_states` (role `sprite_drop_states`; identifier-only).
- `D_8011BC74` -> `St0b_colour_pulse_source_handlers` (role `colour_pulse_source_handlers`; identifier-only).

## m7-opusform1 r1

- `Stg_update_multi_part_actor` (promoted FAKEMATCH(parked-const)): naming pass. Name, comment and locals kept; the one new
  local is `value` (the colour 0x4210 for the parts loop, then the mode byte `f09` for its toggle test; named for both roles,
  the marker says why one local holds both). No global or field renamed: the typed arguments use existing fields (`state`,
  `f0B`, `pos`, `fix`).
## m7-namepass28 r1

Stage naming group B round 3 (st08-st11), data first: 70 data names, identifier-only, rows in `docs/naming/<unit>.md` under
`### m7-namepass28 r1` (st08 2, st09 5, st0a 8, st0b 15, st0c 9, st0d 14, st10 9, st11 8; st0e and st0f none). Distinct `D_801xxxxx`
tokens in the group's sources: 885 -> 815 (comment mentions included); no `func_` change.

Evidence, by kind:
- Entry set-up (15): `Stg_entry_setup` statements identical to the named copies in st12/st16/st18/st19/st1a (`entry_backdrop_lists`,
  majority stem over st1d's `Subcity_entry_backdrop_layers`; `entry_environment_indices` over st1b's `Flutter_entry_environment_block_indices`),
  plus st0a's environment pair and st0b's spawn lists from this group's own named copies.
- Families whose every copy is in this group (st0b/st0d bob/aim/hover actor and its stage exit, 26; turning actor and shooter in
  st0a/st0c/st10/st11, 16; hold marker in st0c/st10/st11, 9): the reader's call or index in C, and for handler tables the entries
  listed in the local asm data listing (function names only; no data bytes copied into the repository).
- st09-only handler tables (4): the dispatcher reads its own table at f08/f09; entries from the local asm data listing.

Not named: families with a copy outside st08-st11 (leaper st09/st0e/st13, `Stg_vram_strip_scroll` st09/st14,
`Stg_shootable_object_*` st09/st00, and the rest): proposals for m7-xfamname1 in the task report; record interiors (`D_8011B4BC`..
homing-shot fields, `D_8011BB50` inside `aim_second_path`), rodata (`INCLUDE_RODATA` scale vectors), and the namepass25 skips.

## m7-namepass40 r1

- 137 data symbols named from their readers in the first batch (140 renamed, 3 given back, below) (rows in `docs/naming/st0b.md`, "m7-namepass40 r1"). Family copies take the
  stem already used in other overlays (st06, st17, st19, st0e, st00). The homing-shot row interiors that m7-xfamname2 left
  are named with the st06 and st19 stems. `St0b_homing_shot_states` is the name m7-xfamname2 proposed.
- `D_80120114` was missing from the first batch; it is named in its own commit after the 140 (138 in all).
- Also renamed: the st0b mentions in `src/pc/functest/d16sweep6_spark_pair.c` and `stg_slot_emitter_spiral_step.c`, and
  one st0e comment that names st0b's table (`src/ovl/st0e/switches_and_objects.c`).
- Given back to `D_` (renamed in `9fe781ec02`, back in the next `[sym]` commit): `D_8011A420`, `D_8011A570`, `D_8011A75C`, the
  mode-handler tables of `St0b_variant_script_actor_update`, `St0b_script_actor_A570_update` and `St0b_lake_cued_actor_update`.
  Each of those FAKEMATCH bodies has accepted fakematch history entries in `config/lint_accepted.yaml` (`fm-st0b-variant-*`,
  `fm-st0b-a570-*`, `fm-st0b-lakecued-*`) pinned to the body's token hash, so a rename inside the body lifts the acceptance.
  Naming them needs those entries re-keyed (`tools/lint_accepted.py --history-key`), which takes a ruling.
- Left `D_`: `D_80100278`, `D_80100284`, `D_801002AC`, `D_801002B0` (rodata); `D_8011B164`, `D_8011BBC0` (stored in f10,
  no reader found); `D_8011BB50` (an interior of `St0b_aim_second_path`); `D_8011B4DB` and `D_8011BC4D` (interiors of the
  homing-shot rows and the homing-trail UVs, mentioned only in comments and a lint baseline); `D_80137AB0` (another overlay's, comment); `D_8011AAF0` (stored in sub fE0, no reader yet); `D_8011ABFC`
  (a row-table argument whose rows are not identified); `D_8011AB24` (its label covers three handler pointers, while the C
  uses it as a biased waypoint base: not resolved).

## m7-gname5 r1

Named eight st0b globals for actor scale, lake motion, path selection, actor setup and sprite lookups. The st02 names record the six scratchpad slots that receive addresses. The st0a names cover model scale and two sprite lookups. The st0c names record a scene-dependent value and the hold marker's f10 source. Each unit's naming table cites the C use. No type or access changed.

Left names shared with PC fixtures or external declarations alone. The byte at D_8011B4DB in st0b has a known stride but no clear role.

Withdrew two names after the tip gate. D_8011AB24 also labels slot 2 of St0b_part_destroyed_handlers, so the waypoint use alone cannot identify the data. D_8011AAF0 stays unnamed because changing its use in Stg_init_lake_multipart_actor exposed two D17 casts and a FAKEMATCH history finding.

## m7-gname5fix1 r1

Aligned the six st02 handler tables with the st0c family and the st0a and st0b sprite case 3 lookups with the bytes they set.
The st0c entry setup selects the destination stage of entry 0's first trigger.

Named the st0b near actor’s reach box after its st05 and st06 counterparts.
The other two f10 stores also supply reach boxes. Pool 0x60 kind 0x12 selects the st0b hover bob through variant 3,
and pool 0xE0 kind 0x28 dispatches the st0c hold marker. For eligible records in those pools, `Actor_seek_target`
passes the word at +0x10 to `Actor_probe_reach_box` (src/main/actor_actions.c, lines 3213 and 3233).

## m7-st0bburstshape1 r1

Kept Stg_fx_spawn_radial_burst and the existing table names. Renamed idx to row_index
in the st0b definition and documented the random draws on skipped allocations.

## m7-gname13 r1

- Named 30 remaining code-referenced overlay `D_801...` globals across 9 of the 13 scoped overlays (`st03` 4, `st06` 5, `st09` 3, `st0a` 1, `st0b` 6, `st0c` 2, `st11` 2, `st12` 3, `support` 4) in three `[sym]` batches using `tools/rename.py data` and updating cross-overlay functest consumers (`st03_Stg_near_mode2_pick.c`, `st14_Stg_actor_hops_forward.c`) and `docs/pc-playthrough.md`.
- Family stems matched sibling overlays: `_near_mode2_action_choices`, `_near_mode2_delays`, `_near_actor_reach_box`, `_route_and_facing_reach_box`, `_interactive_object_reach_box`, `_slow_forward_hop_steps`, `_homing_shot_near_radii`, `_aimed_shot_collision_bounds`.
- Left unnamed: `st02` `D_8010A5D8` (only written `0x500000` on frame 0 of `Stg_scene_phase_step`, never read in `st02` C), `st03` `D_801170A8` (unused extern for interior `+4` field of `St03_forest_script_walk_target`), and comment-only / stale mentions in `st02`, `st03`, `st06`, `st09`, `st0a`, `st0b`, `st0c`, `st10`, `st11`, `st12`, `st13`, `st18`, `support`.

## m7-frenb1 r1 (row P2)

Retype row P2 of `.team/m7-renameplan2-r1-report.md` (the StgTabRec split): `StgOscTab` for src/ovl/st0b/effects_and_shots.c (St0b_init_oscillating_actor, Stg_step_oscillating_actor and their caller). StgTabRec stays the script-pair cursor view. Members keep their offset names; the St19Ent names for the script-pair view (+8) are not in this commit. No PS1 byte changes.

## m7-frenb2 r1 (row B1)

Field rename batch 2, row B1 of the approved plans (`.team/m7-renameplan1fix1-r1-report.md`: "Rename rows"; merged dispatch order of plan 2): 37 member(s) of `StgAimSrc`, `StgAimRec`, `StgDash`, `StgChase`, `StgSparkHead`, `StgSparkRowA`, `StgSparkRowB`, `StgSub308` renamed with the NAMEABLE map only (sites from a scoped `rename_field` resolver dry run per type copy at f862e5fa6e; name rows in `docs/naming/st0b.md`). No PS1 byte changes.

## m7-frenb3 r1 (row B2)

Field rename batch 3, row B2 of the approved plans (`.team/m7-renameplan1fix1-r1-report.md`, `.team/m7-renameplan2-r1-report.md`: "Rename rows"; merged dispatch order of plan 2): 26 member(s) of `StgMultipartActor`, `StgPart`, `StgSpawnSeq`, `StgSub380`, `StgWalkerActor`, `StgWalkerActorTail` renamed with the NAMEABLE map only (sites from a scoped `rename_field` resolver dry run per type copy at 4ebcb55756; name rows in `docs/naming/st0b.md`). No PS1 byte changes.

## m7-frenb3 r1 (row 0b)

Field rename batch 3, row 0b of the approved plans (`.team/m7-renameplan1fix1-r1-report.md`, `.team/m7-renameplan2-r1-report.md`: "Rename rows"; merged dispatch order of plan 2): 2 member(s) of `StgMultipartComponent` renamed with the NAMEABLE map only (sites from a scoped `rename_field` resolver dry run per type copy at 4ebcb55756; name rows in `docs/naming/st0b.md`). No PS1 byte changes.

## m7-frenb4 r1 (row X)

Field rename batch 4, row X of the approved plans (`.team/m7-renameplan1fix1-r1-report.md`, `.team/m7-renameplan2-r1-report.md`: "Rename rows"; merged dispatch order of plan 2): 5 member(s) of `StgSpawnEnt` renamed with the NAMEABLE map only (sites from a scoped `rename_field` resolver dry run per type copy at 292b2109b9; name rows in `docs/naming/st0b.md`). No PS1 byte changes.

## m7-frenb4 r1 (row hSTG)

Field rename batch 4, row hSTG of the approved plans (`.team/m7-renameplan1fix1-r1-report.md`, `.team/m7-renameplan2-r1-report.md`: "Rename rows"; merged dispatch order of plan 2): 4 member(s) of `StgSpark` renamed with the NAMEABLE map only (sites from a scoped `rename_field` resolver dry run per type copy at 292b2109b9; name rows in `docs/naming/st0b.md`). No PS1 byte changes.

## m7-frenb4 r1 (row hFX)

Field rename batch 4, row hFX of the approved plans (`.team/m7-renameplan1fix1-r1-report.md`, `.team/m7-renameplan2-r1-report.md`: "Rename rows"; merged dispatch order of plan 2): 4 member(s) of `StgFx` renamed with the NAMEABLE map only (sites from a scoped `rename_field` resolver dry run per type copy at 292b2109b9; name rows in `docs/naming/st0b.md`). No PS1 byte changes.

## m7-frenb4 r1 (row hTAIL)

Field rename batch 4, row hTAIL of the approved plans (`.team/m7-renameplan1fix1-r1-report.md`, `.team/m7-renameplan2-r1-report.md`: "Rename rows"; merged dispatch order of plan 2): 2 member(s) of `StgSubTail` renamed with the NAMEABLE map only (sites from a scoped `rename_field` resolver dry run per type copy at 292b2109b9; name rows in `docs/naming/st0b.md`). No PS1 byte changes.

## m7-frenb4 r1 (row R5)

Field rename batch 4, row R5 of the approved plans (`.team/m7-renameplan1fix1-r1-report.md`, `.team/m7-renameplan2-r1-report.md`: "Rename rows"; merged dispatch order of plan 2): 5 member(s) of `Stg114Debris` renamed with the NAMEABLE map only (sites from a scoped `rename_field` resolver dry run per type copy at 292b2109b9; name rows in `docs/naming/st0b.md`). No PS1 byte changes.

## m7-frenb4 r1 (row R2)

Field rename batch 4, row R2 of the approved plans (`.team/m7-renameplan1fix1-r1-report.md`, `.team/m7-renameplan2-r1-report.md`: "Rename rows"; merged dispatch order of plan 2): 7 member(s) of `StgChoiceTail`, `StgSub348`, `StgSubBox` renamed with the NAMEABLE map only (sites from a scoped `rename_field` resolver dry run per type copy at 292b2109b9; name rows in `docs/naming/st0b.md`). No PS1 byte changes.

## m7-frenb4 r1 (row hSR)

Field rename batch 4, row hSR of the approved plans (`.team/m7-renameplan1fix1-r1-report.md`, `.team/m7-renameplan2-r1-report.md`: "Rename rows"; merged dispatch order of plan 2): 2 member(s) of `SceneRec` renamed with the NAMEABLE map only (sites from a scoped `rename_field` resolver dry run per type copy at 292b2109b9; name rows in `docs/naming/st0b.md`). No PS1 byte changes.

## m7-filenames2 r1 (2026-12-20): file renames

Every address-named source file of st0b gets a descriptive name (user 2026-12-20; docs/naming.md "File names"), with `tools/rename.py file`; renaming only ([P20c]).

| Old | New | Why |
|---|---|---|
| `src/ovl/st0b/text_80101270.c` | `src/ovl/st0b/scene_and_near_actors.c` | the lake scene animation and model steps and the near-mode actor states | <!-- rename:keep -->
| `src/ovl/st0b/text_8010A110.c` | `src/ovl/st0b/effects_and_shots.c` | the lake's effects and shots: homing shots, sprite drops and fx, sparks, emitters, puffs | <!-- rename:keep -->
| `src/ovl/st0b/text_80116A88.c` | `src/ovl/st0b/lake_encounter.c` | the lake encounter: trigger rows, player cues, turning actors and its finish | <!-- rename:keep -->
| `src/ovl/st0b/text_80118D40.c` | `src/ovl/st0b/stage_start_step.c` | its one function, the stage start step | <!-- rename:keep -->

## m7-textnames1 r1 (file name, 2.0)

The first source file of st0b renamed (`docs/naming.md` "File names"; `tools/rename.py file`, path-only). A bare `text.c` in an older row of this
file or of `docs/naming/st0b.md` is this file:

| Old | New | Why |
|---|---|---|
| `src/ovl/st0b/text.c` | `src/ovl/st0b/lake_entry_scenes.c` | the lake's entry and battle set-up with their cues |
