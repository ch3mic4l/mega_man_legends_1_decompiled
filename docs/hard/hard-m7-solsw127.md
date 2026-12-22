# m7-solsw127 r1: bounded FUNCTIONAL-to-MATCHING retries

Base: `960e701b6`. All ten pool functions were screened with the configured overlay `-G0` pipeline after `make expected` on 2026-11-06. No compiler setting changed. The two promotions are st0d `func_80102068` and `func_80103828`; their normal linked diffs and final checks are recorded in `.team/m7-solsw127-report.md`. Existing equivalence fixtures are retained.

## Measurements and boundaries

The original FUNCTIONAL bodies score zero except st1d `func_8010B988` (5 differing lines, score 25). These original bodies contain refused D7 or D14 forms, so those scores are not promotion evidence. The table below gives the best *new legal candidate* score, measured with `tools/diff.py FUNC --unit UNIT --nonmatching --by-name`. Scratch retries necessarily stale the linked ELF; these are by-name exploration scores, not normal linked proof. Every missed source was restored exactly. Times are approximate function-specific retry minutes, excluding shared setup/final checks.

Prior logs were screened with the pool names in `docs/hard*.md`: the D14 census `hard-m7-cast15c.md`, the st0d entry view in `hard-m7-sweep88.md` / `hard-m7-sweep89.md`, and st1d history in `hard-m7-sweep79.md`, `hard-m7-sweep80.md`, `hard-m7-families9.md`, `hard-m7-devsweep2.md`, `hard-m7-farmwalk1.md`, `hard-m7-sweep82.md`, `hard-m7-smallasm1.md`, and `hard.md`. No previously logged refused form was reinstated.

## Misses

| Unit / function | Best new candidate | Forms tried and reason left FUNCTIONAL | Minutes |
|---|---|---|---|
| st0d `func_801029D4` | 4 differing lines, score 460, 256 B (same size) | Removed the early init pointer and passed the real `f4E0` member directly, or computed each argument directly. Also tried a named callback, the independent animation snapshot before the motion copies or before the rotation copy, plain animation-copy cast removal, a word animation local, their combination, and an inline typed `f02` read. The direct forms move the fAC read/fAD store relative to the dispatch index load; alternate snapshot positions give 10 lines / score 540 and 15 lines / score 610 (252 B). The original early raw pointer still violates D7. Retyping non-pool handlers to support a typed-pass alternative is outside scope. | about 3 |
| st0d `func_80102168` | 1 differing line, score 200, 168 B (same size) | Replaced the cast word store with separate `f15C = 0x200` and `f15E = 0`, in both independent orders, retaining the following colour store. Low-first emits `sh` instead of target `sw`; high-first gives 4 lines / score 310, 172 B. D14 forbids restoring the word cast or an overlapping union. | under 1 |
| st0d `func_80102B14` | 1 differing line, score 200, 236 B (same size) | Same two legal halfword orders, keeping the existing entry view and signed counter untouched. Low-first differs at the `sh`/`sw`; high-first gives 4 lines / score 310, 240 B. The old entry-view retry was not repeated. D14 remains. | under 1 |
| st0d `func_80103474` | 1 differing line, score 200, 540 B (same size) | Both legal halfword orders in case 0. Low-first differs at the `sh`/`sw`; high-first gives 21 lines / score 395, 544 B, including moved branch/table positions. D14 remains. | under 1 |
| st0d `func_8010390C` | 1 differing line, score 200, 900 B (same size) | Both complete halfword orders in case 0. Low-first differs at the `sh`/`sw`; high-first gives 29 lines / score 435, 904 B. No movement or scene-state logic changed. D14 remains. | under 1 |
| st1d `func_80107AF0` | 5 differing lines, score 315, 972 B vs 968 B | Both legal halfword orders. Each needs a separate zero store to `f15E` before later opaque calls, unlike the target word store. That zero cannot be discarded across the calls. The pool-allocation/cleanup loops and existing narrow counter were untouched. D14 remains. | under 1 |
| st1d `func_8010ADCC` | 2 differing lines, score 300, 328 B vs 324 B | Both legal halfword orders (`f15C = 0x1000`, `f15E = 0`). Both retain the required zero before the pose calls and add a halfword store compared with the target. D14 remains. | under 1 |
| st1d `func_8010B988` | 3 differing lines, score 305, 360 B vs 356 B | Both legal halfword orders. Both retain the zero before later calls and add a halfword store. The existing timer/group pointers were not used as a justification for promotion. D14 remains independently of the original body's five relocation differences. | under 1 |

The seven D14 misses retain the original FUNCTIONAL C, including its existing refused access; no attempt to hide it in a union, alternate word view, helper, or changed shared layout was made.

## Families

`tools/families.py` found these exact-asm families touching the pool:

- st0d `func_80102068` (256 B): st17 `func_80108A28`, outside the pool.
- st1d `func_80107AF0` (968 B): st09 `func_80107334`, outside the pool.
- st1d `func_8010B988` (356 B): st1a `func_80110090`, outside the pool.

There are no additional in-pool copies to port. No outside copy or shared header was edited.

## Setup notes

The sandbox initially prevented the configured compiler from executing, producing MASPSX `FileNotFoundError: '-G0'`; the authorized compiler pipeline ran successfully outside the sandbox with unchanged flags. `func_80102068` also needed its explicit `--unit st0d/boat_shop_scenes` because the name exists in another unit. These errors were excluded from scores. A temporary probe selector encountered `func_8010390C`'s forward declaration; its pre-write assertion stopped it, it was corrected to select a definition, and the remaining probes completed. No failed setup attempt is counted as a function result.

No permuter, farm test, local PC test, push, merge, reset, amend, rebase, claims edit, or non-pool function edit was performed.
