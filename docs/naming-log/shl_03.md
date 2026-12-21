# Naming log: shl_03

Part of `docs/naming-log.md` (split by tools/namingsplit.py, m7-namesplit1): the per-task `## ` sections that name shl_03 most (general: none), in the old order. A new section goes at the end of the part of the unit the task changed most.

## m7-retry20c r1

| File | Commented | Functions with renamed locals/parameters | Names given |
| --- | --- | --- | --- |
| `src/ovl/shl_03/trail_shot.c` | none (comment already there) | none | `func_800D8C6C` → `Shl03_spawn_impact` |
| `src/ovl/shl_08/homing_shot.c` | none (comment already there) | none | `func_800D8F0C` → `Shl08_spawn_impact` |
| `src/ovl/shl_09/attached_effect.c` | none (comments already there) | none | `func_800D942C` → `Shl09_spawn_flying_child`, `func_800D947C` → `Shl09_spawn_forward_effect` |
| `src/ovl/st08/text_8010B248.c` | none (comment already there) | `func_8010E6C4` (`temp_v0` → `child`) | none (the five copies are unnamed; purpose not certain) |
| `src/ovl/st00/interactive_objects.c` | `func_801075D0` | none | none (six copies, purpose not certain) |
| `src/ovl/shl_03/text.c` | none (comment already there) | none | `func_800D8C6C` → `Shl03_spawn_impact` |
| `src/ovl/shl_08/text.c` | none (comment already there) | none | `func_800D8F0C` → `Shl08_spawn_impact` |
| `src/ovl/shl_09/text.c` | none (comments already there) | none | `func_800D942C` → `Shl09_spawn_flying_child`, `func_800D947C` → `Shl09_spawn_forward_effect` |
| `src/ovl/st08/awards_and_trials.c` | none (comment already there) | `func_8010E6C4` (`temp_v0` → `child`) | none (the five copies are unnamed; purpose not certain) |
| `src/ovl/st00/text_80106B10.c` | `func_801075D0` | none | none (six copies, purpose not certain) |

`shl_0b Shl_spawn_ending_effect`, st07 `Stg_emit_expanding_effect`, `Stg_emit_fading_effect` and st1d `func_80111C1C` already had comments and readable names.

## m7-namepass12 r1
- `Shl03_spawn_impact` uses `Shl03_impact_variants`. The selected player level indexes the variant written to the spawned impact effect.

## m7-frenb4 r1 (row hFX)

Field rename batch 4, row hFX of the approved plans (`.team/m7-renameplan1fix1-r1-report.md`, `.team/m7-renameplan2-r1-report.md`: "Rename rows"; merged dispatch order of plan 2): 3 member(s) of `StgFx` renamed with the NAMEABLE map only (sites from a scoped `rename_field` resolver dry run per type copy at 292b2109b9; name rows in `docs/naming/shl_03.md`). No PS1 byte changes.
