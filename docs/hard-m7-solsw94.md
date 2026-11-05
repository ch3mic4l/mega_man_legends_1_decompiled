# m7-solsw94 r1: bounded FUNCTIONAL retry census

Base: `897f4a11d801ea639da51f2c7fd929d30d2514c4`, branch `solsw94`.
All 30 pool entries belong to `src/main/game_800203A8.c`, using its configured
`-G32` pipeline. Compiler configuration and all source files are unchanged.

## Cutoff and disposition

The orchestrator clarified the deadline at 21:10 on 2026-11-04: stop
conversions at **02:00 Thursday 2026-11-05**, report by 02:30 that night.
Conversion work resumed on top of the existing census commit `7d7ccca9d`;
that commit is retained. The initial interpretation of the cutoff is
superseded. The table below retains the initial baseline census; fresh retry
results and final dispositions follow it.

Expected objects were generated with `make expected`. Sandboxed cc1 failed
before producing assembly (MASPSX reported `FileNotFoundError: '-G32'`); the
same configured pipeline succeeded outside the sandbox. Each pool symbol was
requested with `tools/diff.py FUNC --nonmatching --context 0`, without
`--by-name`, compiler overrides, or source changes. Raw measurements and
machine-readable results are local under `.team/m7-solsw94-*`.

`Tile_faces` is a static inline helper, not an expected-object function symbol:
its direct score request returns exit 2. Its non-subdividing emitted wrapper
`func_80021B14` is measured separately; the other emitted wrapper,
`func_8002235C`, is itself in the pool. This does not authorize editing the
non-pool wrapper.

## Prior attempts and applicable restrictions

The existing `hard-m7-solsw6.md`, `hard-m7-solsw7.md`, and
`hard-m7-retry10d.md` describe earlier trials in this file. They were consulted
for context; none of their forms was repeated. In particular, the 2026-11-04
rulings refuse the game-variable memmap address for `func_80027678` and the
cast word stores for `func_80027BE0` / `func_80027D94`. The gap in
`func_8002786C` still requires complete evidence from one main sibling;
several siblings cannot be combined. No ruling is invoked for a new form.

## Families and naming

The fresh `tools/families.py --json` scan finds these pool pairs:

- `func_80023EA8` / `func_80026B04` (1,988 expected bytes).
- `func_8002466C` / `func_8002626C` (1,344 expected bytes).
- `func_80024BAC` / `func_800267AC` (416 expected bytes).

These families have no members outside this pool. No form was ported. There
is no newly finished function, rename, proposed name, fixture retirement, or
`[sym]` commit. The task's entry is appended to `docs/naming-log.md`.

## Initial baseline measurements

| Function, closest first | Differing lines | Score | Scoring minutes | Disposition |
|---|---:|---:|---:|---|
| `func_800221E0` | 10 | 250 | 0.07 | unchanged; no fresh form |
| `func_8002466C` | 21 | 565 | 0.08 | unchanged; no fresh form |
| `func_8002626C` | 21 | 565 | 0.07 | unchanged; no fresh form |
| `func_80024BAC` | 22 | 823 | 0.08 | unchanged; no fresh form |
| `func_800267AC` | 22 | 823 | 0.08 | unchanged; no fresh form |
| `func_8002196C` | 24 | 815 | 0.07 | unchanged; no fresh form |
| `func_80027D94` | 31 | 1360 | 0.11 | unchanged; no fresh form |
| `func_80027678` | 32 | 355 | 0.07 | unchanged; no fresh form |
| `func_8002786C` | 38 | 476 | 0.07 | unchanged; no fresh form |
| `func_80027BE0` | 49 | 1440 | 0.07 | unchanged; no fresh form |
| `func_800238B4` | 113 | 4361 | 0.08 | unchanged; no fresh form |
| `func_80020BB4` | 116 | 1992 | 0.08 | unchanged; no fresh form |
| `func_80027F78` | 118 | 5205 | 0.11 | unchanged; no fresh form |
| `func_800203A8` | 131 | 3830 | 0.08 | unchanged; no fresh form |
| `func_800289A0` | 133 | 6233 | 0.10 | unchanged; no fresh form |
| `func_8002A6E8` | 137 | 3561 | 0.11 | unchanged; no fresh form |
| `func_800272D0` | 140 | 6110 | 0.07 | unchanged; no fresh form |
| `func_80029608` | 147 | 4417 | 0.10 | unchanged; no fresh form |
| `func_8002AEE4` | 151 | 3201 | 0.12 | unchanged; no fresh form |
| `func_80023144` | 172 | 4295 | 0.09 | unchanged; no fresh form |
| `func_80024F30` | 176 | 5698 | 0.07 | unchanged; no fresh form |
| `func_80025900` | 181 | 6428 | 0.07 | unchanged; no fresh form |
| `func_80023EA8` | 188 | 5856 | 0.08 | unchanged; no fresh form |
| `func_80026B04` | 199 | 7087 | 0.07 | unchanged; no fresh form |
| `func_8002C0C4` | 279 | 7960 | 0.12 | unchanged; no fresh form |
| `func_80029C18` | 282 | 19601 | 0.11 | unchanged; no fresh form |
| `func_80022A94` | 284 | 17999 | 0.08 | unchanged; no fresh form |
| `func_8002B644` | 326 | 9390 | 0.11 | unchanged; no fresh form |
| `func_8002235C` | 455 | 44119 | 0.07 | unchanged; no fresh form |
| `Tile_faces` | n/a (inline) | n/a | 0.02 | unchanged; no expected symbol |

`Tile_faces` wrapper `func_80021B14`: 427 differing lines, 1,384 / 1,740
bytes, score 39,158. The helper has no standalone exact-match verdict.

All other direct requests returned DIFFERENT (exit 1), not MATCH; there were
no other score errors. Scoring minutes measure the baseline tool invocation,
not conversion time in that initial census. Fresh forms are recorded below.
No source, fixture, compiler, claims, or queue change was made in the census. No permuter,
farm test, or local PC test was run.

## Resumed conversion phase: first close candidates

The clarification supersedes the initial cutoff interpretation. Each probe
compiles a temporary copy of the complete unit through its configured -G32
pipeline and compares with the current linked ELF and expected object. A
control reproduces 22 lines / score 823 for the walker. Production source is
unchanged; no form below is a promotion. No compiler flags or test scope changed.

### Walker family: func_80024BAC / func_800267AC (about 7 minutes shared)

New forms cover a real four-word mode-row array, genuine groups of 32 records,
a six-word LOD index, array-backed three-word records / two-word tails,
a natural record continuation, consumed model-cursor reuse, an explicit
record-loop back-edge, and complete LOD arms. These exercise the typed-array,
dead-local-reuse, goto-loop and arm-duplication rulings. The group form adds a
live group cursor, not a fake frame object. No new non-const mask is used.
The best fresh forms tie the 22-line / score-823 baseline. The best array
form was also measured on the in-pool twin: 22 / 823 / 416 B. All copies
remain FUNCTIONAL, and both existing fixtures remain. No outside-pool copy exists.

### func_80027D94 (about 2 minutes)

The standard whole-word `addPrimLen` macro expresses the two OT/tag writes
without the refused cast-store spelling; unused named masks/lengths are
removed. Also try real XY field addresses, and reuse the consumed NCLIP
result for depth. Best fresh form: 35 lines / score 2810 / 456 vs 484 B;
production baseline: 31 / 1360 / 464 B. Constant materialization and the
primitive/index cursors still differ. No alias-forcing cast or scalar-stride
cursor is introduced. All probes discarded; FUNCTIONAL retained.

### func_80027BE0 (about 1 minute)

The corresponding standard-link form gives 44 lines / score 2350 / 400 vs
436 B. A typed clip/depth result record and a natural cull continuation both
tie it. Fewer lines than production's 49 / 1440 / 416 B have a worse score
and do not match. All probes discarded; FUNCTIONAL retained.

### func_80020BB4 (about 2 minutes)

Earlier notes `hard-m7-solsw6.md`, `hard-m7-mainbig5.md`,
`hard-m7-lane6big16.md`, and `hard-m7-mainfourth1.md` were consulted. New
consumed-local forms reuse the dead centre coordinates or adjusted yaw angles
as the final cell counters. A third form duplicates the complete cell-walk
tail into each map-draw arm. Best fresh result: 119 / 2007 / 1708 vs 1700 B,
worse than production's 116 / 1992 / 1708 B. No old vy initialization is
removed again; all forms preserve the calls and scratchpad reloads.
All probes discarded; FUNCTIONAL retained.

### Measured forms

| Probe | Function | Lines | Score | C / expected bytes |
|---|---|---:|---:|---|
| `mode_rows` | `func_80024BAC` | 22 | 823 | 416 / 416 |
| `typed_groups` | `func_80024BAC` | 57 | 2065 | 432 / 416 |
| `lod_index` | `func_80024BAC` | 35 | 1895 | 416 / 416 |
| `array_record` | `func_80024BAC` | 22 | 823 | 416 / 416 |
| `tail_array` | `func_80024BAC` | 22 | 823 | 416 / 416 |
| `array_record_rows` | `func_80024BAC` | 22 | 823 | 416 / 416 |
| `array_record_continue` | `func_80024BAC` | 22 | 823 | 416 / 416 |
| `quad_link_macro` | `func_80027D94` | 35 | 2810 | 456 / 484 |
| `quad_link_xy_fields` | `func_80027D94` | 41 | 3240 | 464 / 484 |
| `quad_link_reuse_gte_result` | `func_80027D94` | 38 | 3118 | 452 / 484 |
| `reuse_model_cursor` | `func_80024BAC` | 33 | 1120 | 424 / 416 |
| `record_goto` | `func_80024BAC` | 45 | 1590 | 400 / 416 |
| `lod_complete_arms` | `func_80024BAC` | 65 | 2386 | 452 / 416 |
| `tri_link_macro` | `func_80027BE0` | 44 | 2350 | 400 / 436 |
| `tri_link_result_record` | `func_80027BE0` | 44 | 2350 | 400 / 436 |
| `tri_link_cull_continue` | `func_80027BE0` | 44 | 2350 | 400 / 436 |
| `array_record_twin` | `func_800267AC` | 22 | 823 | 416 / 416 |
| `map_reuse_centres_for_cells` | `func_80020BB4` | 119 | 2007 | 1708 / 1700 |
| `map_reuse_angles_for_cells` | `func_80020BB4` | 149 | 2849 | 1716 / 1700 |
| `map_complete_draw_arms` | `func_80020BB4` | 209 | 9583 | 1944 / 1700 |
