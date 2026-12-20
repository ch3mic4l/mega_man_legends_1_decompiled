# Naming log: shl_07

Part of `docs/naming-log.md` (split by tools/namingsplit.py, m7-namesplit1): the per-task `## ` sections that name shl_07 most (general: none), in the old order. A new section goes at the end of the part of the unit the task changed most.

## m7-stgapply73 r1
- Scope: the single-copy `func_` functions of shl_02-shl_0d and support (ruling 23, live claims only). Nine `func_` definitions
  were left there at BASE: two named here, one left a proposal, six empty 8 B hooks (multi-copy trivial bodies, family work).
- Renamed: shl_07 `func_800D8840` -> `Shl07_initialize_attraction` (the m7-solsw92 r1 proposal; FAKEMATCH(frame-pad), identifier
  only; its functest moved with the name); support `func_801DBD78` -> `Support_roll_splash_mine_step` (new: screen handler 5 starts
  `SUPPORT_TEXT` entry 0x1E, which `docs/pc-playthrough.md` decodes as Roll's Splash Mine development, and stores weapon slot 11).
- Still a proposal: support `func_801D816C` (`Support_step_screen`): its call is inside main's `Support_screen_state`
  (`src/main/game_800155A4.c`), where decomp's live m7-mainname32 r1 has two call-line hunks.
- Kept (empty hooks, multi-copy): shl_04 `func_800D8ADC`, shl_06 `func_800D8CB8`, shl_07 `func_800D8C20`, support `func_801D86BC`,
  `func_801D881C`, `func_801D9524`.

## m7-frenb4 r1 (row hFX)

Field rename batch 4, row hFX of the approved plans (`.team/m7-renameplan1fix1-r1-report.md`, `.team/m7-renameplan2-r1-report.md`: "Rename rows"; merged dispatch order of plan 2): 3 member(s) of `StgFx` renamed with the NAMEABLE map only (sites from a scoped `rename_field` resolver dry run per type copy at 292b2109b9; name rows in `docs/naming/shl_07.md`). No PS1 byte changes.
