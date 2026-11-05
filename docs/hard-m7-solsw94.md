# m7-solsw94 r1: bounded FUNCTIONAL retry census

Base: `897f4a11d801ea639da51f2c7fd929d30d2514c4`, branch `solsw94`.
All 30 pool entries belong to `src/main/game_800203A8.c`, using its configured
`-G32` pipeline. Compiler configuration and all source files are unchanged.

## Cutoff and disposition

The first clock check returned `2026-11-04 20:36:49 PST`. The brief says to
stop conversions at 02:00 local and report by 02:30. Both times had already
passed on that date. A clarification was requested; absent a revised deadline,
this run treats the conversion cutoff as passed. No new C form was tried.
Counts: **0 promoted / 0 fresh-form misses / 30 untried**. Every entry remains
FUNCTIONAL, with its existing definition and fixture retained. The measurements
below are a current baseline census, not new retry results or promotion proof.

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

## Current measurements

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
not conversion time (zero for every entry). No fresh-form best score exists.
No source, fixture, compiler, claims, or queue change was made. No permuter,
farm test, or local PC test was run.
