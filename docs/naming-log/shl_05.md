# Naming log: shl_05

Part of `docs/naming-log.md` (split by tools/namingsplit.py, m7-namesplit1): the per-task `## ` sections that name shl_05 most (general: none), in the old order. A new section goes at the end of the part of the unit the task changed most.

## m7-rul28b r1

| function | unit | comment | locals | new names |
| --- | --- | --- | --- | --- |
| `Shl05_initialize_shot` (was `func_800D8928`) | `shl_05/landing_shot.c` | the two stacked comments become one short one (what it sets, the sound, the contact exit, the Q25 self-store) | none (`shot`, `direction`, `rotation`, `velocity`, `matrix` kept) | the function: the m7-solsw92 proposal, applied now that it is MATCHING |

## m7-frenb4 r1 (row SH)

Field rename batch 4, row SH of the approved plans (`.team/m7-renameplan1fix1-r1-report.md`, `.team/m7-renameplan2-r1-report.md`: "Rename rows"; merged dispatch order of plan 2): 6 member(s) of `Shl05Tuning`, `StgDisp` renamed with the NAMEABLE map only (sites from a scoped `rename_field` resolver dry run per type copy at 292b2109b9; name rows in `docs/naming/shl_05.md`). No PS1 byte changes.

## m7-frenb4 r1 (row hFX)

Field rename batch 4, row hFX of the approved plans (`.team/m7-renameplan1fix1-r1-report.md`, `.team/m7-renameplan2-r1-report.md`: "Rename rows"; merged dispatch order of plan 2): 3 member(s) of `StgFx` renamed with the NAMEABLE map only (sites from a scoped `rename_field` resolver dry run per type copy at 292b2109b9; name rows in `docs/naming/shl_05.md`). No PS1 byte changes.
