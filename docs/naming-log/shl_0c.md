# Naming log: shl_0c

Part of `docs/naming-log.md` (split by tools/namingsplit.py, m7-namesplit1): the per-task `## ` sections that name shl_0c most (general: none), in the old order. A new section goes at the end of the part of the unit the task changed most.

## m7-shlname1 r1
- Shell overlays: the dispatcher families take one name each (`Stg_dispatch_and_queue_contact`: shl_02/03/06/08/0a/0b;
  `Stg_dispatch_state`: shl_04/07/0c/0d; `Shl_test_player_effect_end`: shl_0c/0d), and the singles of shl_02, 05, 07, 08, 09,
  0a, 0c and 0d are named from their bodies (rows in `docs/naming.md`). The stage overlays' copies of the families keep their
  address names: they are lane6's files (proposals in the task report).
- The earlier proposals that the lints had blocked are applied: formlint plain forms (shl_07, shl_09, shl_0c), NEEDED comments
  on the two shl_0c masks, the extentlint field form in shl_0d, `PS1_SET_HALF_PAIR` in shl_09.
- SUPPORT: the screen handlers, the two model records' handlers, the view move and the player start are named from the
  tables `D_801DC174`, `D_801DC19C` and `D_801DC1A8` read in the split's data. `func_801D816C` stays a proposal
  (`Support_step_screen`): main calls it by name.
- Kept: shl_07 `func_800D8840` (its frame-gap device question), the FAKEMATCH shl_04 `func_800D8AE4` and shl_0d `func_800D8988`,
  the 8 B empty handlers, and the SUPPORT steps whose earlier "name kept" notes still hold (`func_801D952C`, `func_801D9794`,
  `func_801DB2AC`, `func_801DB43C`, `func_801DB800`, `func_801DBD78`, `func_801DBBE0`, `func_801D9388`). logo had no candidate.

## m7-frenb4 r1 (row SH)

Field rename batch 4, row SH of the approved plans (`.team/m7-renameplan1fix1-r1-report.md`, `.team/m7-renameplan2-r1-report.md`: "Rename rows"; merged dispatch order of plan 2): 4 member(s) of `StgSubWords` renamed with the NAMEABLE map only (sites from a scoped `rename_field` resolver dry run per type copy at 292b2109b9; name rows in `docs/naming/shl_0c.md`). No PS1 byte changes.

## m7-frenb4 r1 (row hSTG)

Field rename batch 4, row hSTG of the approved plans (`.team/m7-renameplan1fix1-r1-report.md`, `.team/m7-renameplan2-r1-report.md`: "Rename rows"; merged dispatch order of plan 2): 1 member(s) of `StgHitC4` renamed with the NAMEABLE map only (sites from a scoped `rename_field` resolver dry run per type copy at 292b2109b9; name rows in `docs/naming/shl_0c.md`). No PS1 byte changes.
