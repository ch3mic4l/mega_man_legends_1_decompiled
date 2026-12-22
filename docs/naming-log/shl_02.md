# Naming log: shl_02

Part of `docs/naming-log.md` (split by tools/namingsplit.py, m7-namesplit1): the per-task `## ` sections that name shl_02 most (general: none), in the old order. A new section goes at the end of the part of the unit the task changed most.

## m7-famren1 r1

The `func_800D935C` family (244 B, identical asm in nine overlays) gets its proposed name `Stg_integrate_clamped_velocity`, one line in each
overlay's symbols file (the family convention of `Stg_near_actor_init`; shl_02 `Stg_near_obj_register` is a `Stg_` name in a shell overlay).

| function | unit | comment | locals | new names |
| --- | --- | --- | --- | --- |
| `func_800D935C` | `shl_05/landing_shot.c` | kept | none | `Stg_integrate_clamped_velocity` |
| `func_80110070` | `st00/scene_actors.c` | kept | none | `Stg_integrate_clamped_velocity` |
| `func_80122764` | `st05/text_8011A194.c` | kept | none | `Stg_integrate_clamped_velocity` |
| `func_8011DEA8` | `st06/text_80117290.c` | kept | none | `Stg_integrate_clamped_velocity` |
| `func_80113878` | `st09/text_80111650.c` | kept | none | `Stg_integrate_clamped_velocity` |
| `func_80112638` | `st0a/text_8010F1F0.c` | kept | none | `Stg_integrate_clamped_velocity` |
| `func_80111558` | `st0b/text_8010A110.c` | kept | none | `Stg_integrate_clamped_velocity` |
| `func_800D935C` | `shl_05/text.c` | kept | none | `Stg_integrate_clamped_velocity` |
| `func_80110070` | `st00/text_8010A9C8.c` | kept | none | `Stg_integrate_clamped_velocity` |
| `func_80122764` | `st05/stage_objects.c` | kept | none | `Stg_integrate_clamped_velocity` |
| `func_8011DEA8` | `st06/flyers_and_routes.c` | kept | none | `Stg_integrate_clamped_velocity` |
| `func_80113878` | `st09/slam_and_throwables.c` | kept | none | `Stg_integrate_clamped_velocity` |
| `func_80112638` | `st0a/shots_and_particles.c` | kept | none | `Stg_integrate_clamped_velocity` |
| `func_80111558` | `st0b/effects_and_shots.c` | kept | none | `Stg_integrate_clamped_velocity` |
| `func_80102C7C` | `st13/stage_entry_and_ruins_foes.c` | kept | none | `Stg_integrate_clamped_velocity` |
| `func_801107AC` | `st14/boss_and_lake_group.c` | kept | none | `Stg_integrate_clamped_velocity` |

## m7-frenb4 r1 (row hFX)

Field rename batch 4, row hFX of the approved plans (`.team/m7-renameplan1fix1-r1-report.md`, `.team/m7-renameplan2-r1-report.md`: "Rename rows"; merged dispatch order of plan 2): 2 member(s) of `StgFx` renamed with the NAMEABLE map only (sites from a scoped `rename_field` resolver dry run per type copy at 292b2109b9; name rows in `docs/naming/shl_02.md`). No PS1 byte changes.
