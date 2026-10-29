# m7-stageasm22 r1: st0e / st19 / st06 `INCLUDE_ASM` give-ups (lane 4, 2026-10-29)

The give-ups, smallest first within each overlay. Lines off = `tools/diff.py` differing lines; size = our object vs the expected symbol size.

| Function | Unit | Size (ours / expected) | Lines off | Result |
|---|---|---|---|---|
| `func_80102104` | `text_8010148C` | 216 / 208 | 17 | FUNCTIONAL (`st0e_func_80102104`, 3,048 checks, kills the `f4E` 0x30 -> 0x31 mutant; 27 model-only controls differ on 3+ cases each). The final `jal func_801021D4` leaves a1/a2 unset in the target; the C passes `0, 0` (an unset-local read is UB, and `func_801021D4` is a `StgFn3` handler, so its signature cannot change without tablecheck). The callee is C in the same unit: the test links a weakened copy (`FUNCTEST_OVL_DOUBLES`) so a recording double replaces it. Question for the orchestrator: an empty-paren declaration would match, but extentlint rule 1 rejects it. |
