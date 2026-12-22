# m7-stgapply76 r1: measured family blockers

BASE: `3e8febc07eeb6d0269470aee8618100721bce155`.
The figures below are normal linked comparisons against the original PS1
function, not isolated object-score promotion claims. A nonzero result retains
the original C verbatim under `#ifdef NON_MATCHING`; the original assembly
remains the PS1 implementation. Byte identity at the merge is the task's
explicit equivalence proof for these demotions. No changed executable body or
new equivalence fixture is claimed. The six family-257 identifier renames leave
these body forms unchanged.

| Family / unit / function | Plain form | Linked differing lines | Score | Size original -> variant | Disposition |
| --- | --- | ---: | ---: | --- | --- |
| 325 / `src/ovl/st13/objects_and_actors.c` / `func_8010EDF4` | inline tail address at use | 10 | 494 | 184 -> 176 | FUNCTIONAL: original C retained |
| 325 / `src/ovl/st0e/ruins_actors.c` / `func_80104BDC` | inline tail address at use | 10 | 494 | 184 -> 176 | FUNCTIONAL: original C retained |
| 325 / `src/ovl/st09/ground_objects.c` / `func_8010D3A4` | inline tail address at use | 10 | 494 | 184 -> 176 | FUNCTIONAL: original C retained |
| 325 / `src/ovl/st14/interactive_and_patrol_actors.c` / `func_8010B4F8` | inline tail address at use | 10 | 494 | 184 -> 176 | FUNCTIONAL: original C retained |
| 325 / `src/ovl/st1d/gunner_and_patrol.c` / `func_8010AB28` | inline tail address at use | 10 | 494 | 184 -> 176 | FUNCTIONAL: original C retained |
| 257 / `src/ovl/st13/objects_and_actors.c` / `Stg_actor_variant_step` | inline g64 address at use | 23 | 247 | 2324 -> 2320 | FUNCTIONAL: original C retained |
| 260 / `src/ovl/st13/objects_and_actors.c` / `func_80108840` | remove unused frame array | 6 | 234 | unchanged | FUNCTIONAL: original C retained |
| 260 / `src/ovl/st0e/switches_and_objects.c` / `func_8010D118` | remove unused frame array | 6 | 234 | unchanged | FUNCTIONAL: original C retained |
| 260 / `src/ovl/st14/stage_objects.c` / `func_80104808` | remove unused frame array | 6 | 234 | unchanged | FUNCTIONAL: original C retained |
| 260 / `src/ovl/st1a/quad_actors_shutters.c` / `func_80125B50` | remove unused frame array | 6 | 234 | unchanged | FUNCTIONAL: original C retained |
| 130 / `src/ovl/st0e/stage_entry_and_cutscene.c` / `func_80100D88` | inline sub address at use | 12 | 539 | 120 -> 108 | experiment only; original source unchanged |
| 130 / `src/ovl/st0e/stage_entry_and_cutscene.c` / `func_80100EE8` | inline r address at use | 10 | 529 | 104 -> 92 | experiment only; original source unchanged |
| 130 / `src/ovl/st14/boss_and_lake_group.c` / `func_8010E28C` | inline subrecord address at use | 12 | 539 | 120 -> 108 | experiment only; original source unchanged |
| 130 / `src/ovl/st14/boss_and_lake_group.c` / `func_8010E3EC` | inline r address at use | 10 | 529 | 104 -> 92 | experiment only; original source unchanged |

Retained demotion commits: family 325 `abae97e8c3` (five functions), family 260
`68c8f65383` (four), family 257 caller `2d612d3c4b` (one). No farm permuter job
was submitted. The D5 same-file siblings in st09 are allowed and unchanged.

Family 67's complete rename was reverted: the st13 Stg_near_mode2_pick
FAKEMATCH body has a byte-identical u8 sel -> s32 plain form (364-byte function).
Family 130's st19 func_80113548 FAKEMATCH body has a byte-identical removal of
the `(u8)` cast in its state increment. Both bodies must remain identifier-only
in this task, so these inherited findings keep the all-copy names proposed.

The separate st14 Stg_init_script_pair_cursor experiment uses the existing StgTabRec type
(six halfwords and two words; size 0x14), yielding zero linked differing lines.
It was not applied because family 130 still cannot pass the FAKEMATCH caller
gate. No production repair or mutant result is claimed for that experiment.
