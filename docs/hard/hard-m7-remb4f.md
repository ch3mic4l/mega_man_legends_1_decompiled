# m7-remb4f r1: deferred B4/B5 scheduling retries

2026-11-11, farmhits. BASE `97d98bd2bdab1ce77e97f7bd593b0df1954a59ad`;
no master merge, as the brief requires. Ten fresh FUNCTIONAL baselines, one new
plain-C hypothesis per row, zero promotions. Every target body and its fixture
remains unchanged. No shared-header, compiler-setting or protected-function edit.

The remb1f review fixes came first, separately: `f3acaa838` condenses the two
requested comments; `3292b78c3` removes the two blank lines splitting the naming
table. Both are comment/docs changes. The unchanged-codegen `make check` passes.

## Measurements

Cells give differing lines, built/expected bytes and score, in that order.
Baselines used fresh `tools/diff.py FUNC --unit UNIT --nonmatching` after
`make expected`; trials use the unit's configured pipeline with NON_MATCHING.
Both resolve relocations through the current linked ELF (no by-name fallback).
Scratch scores are rejection evidence; they do not establish a normal linked MATCH.

| ID | Unit / function | Fresh baseline | One trial | Result |
|---|---|---|---|---|
| 60 | `st05/stage_objects` / `func_8011D1E0` | 73; 920/928; 2210 | 81; 916/928; 2345 | Miss; original FUNCTIONAL retained. |
| 68 | `st05/stage_objects` / `func_801214A0` | 59; 716/720; 2175 | 59; 716/720; 2175 | Miss; original FUNCTIONAL retained. |
| 71 | `st05/stage_objects` / `func_80123878` | 45; 436/424; 1957 | 59; 436/424; 3112 | Miss; original FUNCTIONAL retained. |
| 74 | `st05/stage_objects` / `func_80125880` | 72; 960/980; 1266 | 72; 960/980; 1266 | Miss; original FUNCTIONAL retained. |
| 76 | `st05/stage_objects` / `func_8012A16C` | 25; 572/572; 355 | 49; 572/572; 480 | Miss; original FUNCTIONAL retained. |
| 102 | `st06/flyers_and_routes` / `func_8011A59C` | 22; 572/572; 340 | 46; 572/572; 465 | Miss; original FUNCTIONAL retained. |
| 104 | `st06/flyers_and_routes` / `func_8011CBE4` | 59; 716/720; 2175 | 59; 716/720; 2175 | Miss; original FUNCTIONAL retained. |
| 108 | `st06/flyers_and_routes` / `func_8011EEBC` | 6; 756/760; 320 | 40; 752/760; 1360 | Miss; original FUNCTIONAL retained. |
| 109 | `st06/flyers_and_routes` / `func_8011FC94` | 30; 420/424; 1493 | 44; 420/424; 2788 | Miss; original FUNCTIONAL retained. |
| 167 | `st0b/scene_and_near_actors` / `func_801058E4` | 27; 1252/1252; 630 | 27; 1252/1252; 760 | Miss; original FUNCTIONAL retained. |

## Hypotheses and legal conditions

### ID60: `func_8011D1E0`

Remove whole-turn +4 before final angle mask, using bounded signed multiplication.

Plain C: current/wanted are byte values; their difference times 0x400 and the optional 0x800 addition fit s32. Removing one whole turn preserves the final 0xFFF mask. No parked constant, extra local or signed shift.

Prior search read: docs/hard.md (func_8011D1E0); docs/hard/hard-m7-solsw25.md. This does not replay the previous wanted-width, alternative-gap or duplicated/goto tail forms.

### ID68: `func_801214A0`

Use the existing honest StgSubCC view consistently for its route address, index, flags and target speed.

10-26/11-10 typed-view rule: the existing 0x28-byte StgSubCC view accesses distinct real fields f00, f0E, f0F and f10, at their declared widths. No new view or one-use pointer.

Prior search read: docs/hard/hard-m7-stagefam2.md; docs/hard/hard-m7-stagerule1.md. This does not replay the previous unused 32-byte frame experiment; no frame padding was added.

### ID71: `func_80123878`

Express the bounded signed speed step as one conditional delta and one store.

Plain C conditional arithmetic: f44 and f4C are signed halfwords; both the negation and the sum fit the promoted s32 arithmetic. One selected delta, one f44 store; all calls stay in order.

Prior search read: docs/hard/hard-m7-stagerule1.md (F129). This does not replay the previous route/heading view work; the new change is only the speed-step expression.

### ID74: `func_80125880`

Keep the saved heading signed, matching the declared f56 halfword and signed trig arguments.

Plain declared-width scalar: the saved heading becomes s16, as f56 is declared. The rotated f56 store preserves its low 16 bits and both trig calls already consume s16. No frame gap or unused local; no Frame R1 sibling claim.

Prior search read: docs/hard/hard-m7-swarm31.md; docs/hard/hard-m7-stagerule1.md. This does not replay the previous self-assignment/pair device or any unused-frame variant.

### ID76: `func_8012A16C`

Reuse the consumed s16 axis-cell local for the later s16 separation; its original value is dead after cell equality.

11-02 local reuse: the old s16 axis-cell value is fully consumed at the equality return before reassignment; no later read needs it. The neutral name axis_value describes both phases; both retain s16 narrowing.

Prior search read: docs/hard/hard-m7-stagefam2.md; docs/hard/hard-m7-solsw25.md. This does not replay the previous speed_delta reuse, field-order swaps, cell-width, speed-cache or cast variants.

### ID102: `func_8011A59C`

Reuse the consumed s16 axis-cell local for the later s16 separation; its original value is dead after cell equality.

11-02 local reuse, same conditions as ID76: the original cell value is dead after equality, the neutral local is axis_value, and its declared s16 width is preserved.

Prior search read: docs/hard/hard-m7-stageperm1.md; docs/hard/hard-m7-stagefam2.md. This does not replay the previous speed_delta reuse, field-order swaps, cell-width, speed-cache or cast variants.

### ID104: `func_8011CBE4`

Use the existing honest StgSubCC view consistently for its route address, index, flags and target speed.

10-26/11-10 typed-view rule, same conditions as ID68: existing StgSubCC, distinct f00/f0E/f0F/f10 accesses, real offsets and unchanged widths; no one-use pointer.

Prior search read: docs/hard/hard-m7-stagefam2.md; docs/hard/hard-m7-stagerule1.md. This does not replay the previous unused 32-byte frame experiment; no frame padding was added.

### ID108: `func_8011EEBC`

Use one signed conditional x-offset update while keeping the real random halfword and all calls.

Plain C conditional arithmetic: the x perturbation is 0..15, its negation fits int, and the selected signed delta is added once to off[0]. The real random halfword, calls and all other stores stay in place.

Prior search read: docs/hard/hard-m7-stageperm1.md; docs/hard-ptrorder.md. This does not replay the previous random-width, shift-cast/mask, additive-store or old permuter forms.

### ID109: `func_8011FC94`

Express the bounded signed speed step as one conditional delta and one store.

Plain C conditional arithmetic, same signed-halfword bounds as ID71; the route comparison and calls remain in place, with one selected delta and one f44 store. No new raw pointer or view.

Prior search read: docs/hard/hard-m7-stagerule1.md (F129). This does not replay the previous route/heading view work; the new change is only the speed-step expression.

### ID167: `func_801058E4`

Compute each bounded waypoint-axis delta in one expression before its unsigned window test.

11-02 field-read ordering: only independent position reads and bounded s16 coordinate arithmetic move; no intervening call, volatile access or store. PS1_P address arithmetic, actor extent and waypoint lookahead remain unchanged.

Prior search read: docs/hard/hard-m7-stagesingle2.md. This does not replay the previous component-loop or actor/tail-view work; only the two position-delta expressions change.

## Search boundary and retained state

The remb1f report was read before trials: six misses remained because of
sub->dir reload allocation (105/69), a worse reverse-loop trial (166), extent and
address-domain constraints (168), f56 scheduling (62), or a worse honest tail view
(65). No earlier farm result or guarded scratch MATCH was reused as proof here.

Only ID108 has a fresh baseline within ten differing lines (6, score 320).
Its new conditional x-offset trial worsens to 40 lines, 752/760 B, score 1360,
while leaving the known random >>6 sign-extension issue unresolved. The previous
shift-width/cast experiments and farm history provide no new legal seed. No
permuter job was launched: the brief forbids an automatic farm run. No farm TEST
was submitted; lane-tip farm testing belongs to the orchestrator.

No trial became MATCHING; there are no promotion, naming, fixture-removal or
per-function branchclash commits for these ten rows. No new ruling question is
needed. The separate review-fix comment commit passes branchclash:
`branchclash: OK (14 file(s) in e15fb5913..HEAD)`.

Reproduction evidence is under `/tmp/m7-remb4f-r1/`: `rows.json`,
`ID-baseline.log`, `trials.py`, `ID-trial.c`, `ID-trial.o`, `ID-trial.log` and
`results.json`. Each scratch source changes only its named function. Trials 76
and 102 were finalized with the ruling's neutral local name `axis_value`; the
compiler results are unchanged by that name correction. A sandbox compiler
failure was infrastructure only; the successful measurements use the unchanged
configured cc1/maspsx pipeline outside the sandbox. No infrastructure failure
was counted as a source result.
