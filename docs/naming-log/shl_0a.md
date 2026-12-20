# Naming log: shl_0a

Part of `docs/naming-log.md` (split by tools/namingsplit.py, m7-namesplit1): the per-task `## ` sections that name shl_0a most (general: none), in the old order. A new section goes at the end of the part of the unit the task changed most.

## m7-solsw93 r1

Naming-only audit of all 26 finished functions in shl_0a through shl_0d.
Types, expressions, statement order and tiers are preserved. No shared header edits.

- `shl_0a`: 5 functions audited; 1 function name and `Shl_shell_widths` named. 3 proposed function names; dispatcher family kept unnamed. D12 in the untouched flight body defers it and renames of its callees.
- `shl_0b`: 7 functions audited; 5 function names and `Shl_ending_effect_variants` named. 0 proposed function names; dispatcher family kept unnamed. Existing `Shl_update_timed_effect` comment/locals retained; corrected grounded-state timer description.
- `shl_0c`: 6 functions audited; 1 function name and `Shl_record_bearing_half_angles` named. 4 proposed function names; dispatcher family kept unnamed. Existing update/contact plain-form findings defer their names and affected callee/family names.
- `shl_0d`: 8 functions audited; 2 function names landed. 5 proposed function names and proposed data name `Shl_beam_widths`; dispatcher family kept unnamed. Both tested FUNCTIONAL functions retain their symbols and receive proposals/readable locals; shared gate proposal agrees with shl_0c. A final extent finding on the initializer player row defers its name, transform-callee name and width-table name; the initializer body stays exactly at base.

### Fix round 1

Restored the existing base descriptions throughout all four pool files, retaining
renamed C references and the grounded-timer correction. Proposal/defer notes and
NEEDED figures remain additive. Audited all 205 original comment blocks
(42/64/44/55 by file) and prose occurrences for all 58 effective local renames;
English words such as from, at and a retain their ordinary meanings. This round
changes comments only; the nine function names, three data names and proposals
are unchanged.

## m7-namepass12 r1
- `Shl_update_ballistic_shell` uses `Shl0a_shell_frame_uv`. The low three frame-counter bits select a pair copied to display_pos.u and display_pos.v.

## m7-frenb4 r1 (row SH)

Field rename batch 4, row SH of the approved plans (`.team/m7-renameplan1fix1-r1-report.md`, `.team/m7-renameplan2-r1-report.md`: "Rename rows"; merged dispatch order of plan 2): 3 member(s) of `Shl0aShellRec` renamed with the NAMEABLE map only (sites from a scoped `rename_field` resolver dry run per type copy at 292b2109b9; name rows in `docs/naming/shl_0a.md`). No PS1 byte changes.

## m7-frenb4 r1 (row hFX)

Field rename batch 4, row hFX of the approved plans (`.team/m7-renameplan1fix1-r1-report.md`, `.team/m7-renameplan2-r1-report.md`: "Rename rows"; merged dispatch order of plan 2): 3 member(s) of `StgFx` renamed with the NAMEABLE map only (sites from a scoped `rename_field` resolver dry run per type copy at 292b2109b9; name rows in `docs/naming/shl_0a.md`). No PS1 byte changes.

## m7-frenb4 r1 (row hSR)

Field rename batch 4, row hSR of the approved plans (`.team/m7-renameplan1fix1-r1-report.md`, `.team/m7-renameplan2-r1-report.md`: "Rename rows"; merged dispatch order of plan 2): 1 member(s) of `SceneRec` renamed with the NAMEABLE map only (sites from a scoped `rename_field` resolver dry run per type copy at 292b2109b9; name rows in `docs/naming/shl_0a.md`). No PS1 byte changes.
