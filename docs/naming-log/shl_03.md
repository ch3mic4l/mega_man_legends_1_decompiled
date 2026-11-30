# Naming log: shl_03

Part of `docs/naming-log.md` (split by tools/namingsplit.py, m7-namesplit1): the per-task `## ` sections that name shl_03 most (general: none), in the old order. A new section goes at the end of the part of the unit the task changed most.

## m7-retry20c r1

| File | Commented | Functions with renamed locals/parameters | Names given |
| --- | --- | --- | --- |
| `src/ovl/shl_03/text.c` | none (comment already there) | none | `func_800D8C6C` → `Shl03_spawn_impact` |
| `src/ovl/shl_08/text.c` | none (comment already there) | none | `func_800D8F0C` → `Shl08_spawn_impact` |
| `src/ovl/shl_09/text.c` | none (comments already there) | none | `func_800D942C` → `Shl09_spawn_flying_child`, `func_800D947C` → `Shl09_spawn_forward_effect` |
| `src/ovl/st08/text_8010B248.c` | none (comment already there) | `func_8010E6C4` (`temp_v0` → `child`) | none (the five copies are unnamed; purpose not certain) |
| `src/ovl/st00/text_80106B10.c` | `func_801075D0` | none | none (six copies, purpose not certain) |

`shl_0b Shl_spawn_ending_effect`, st07 `Stg_emit_expanding_effect`, `Stg_emit_fading_effect` and st1d `func_80111C1C` already had comments and readable names.

## m7-namepass12 r1
- `Shl03_spawn_impact` uses `Shl03_impact_variants`. The selected player level indexes the variant written to the spawned impact effect.
