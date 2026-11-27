# m7-rul111i r2: ruling-batch residuals

Base: `1c034a72b2cdef1112a9b963e4c4bd8a1793f41b` (master merged).
Only the brief's 15 functions were retried. Thirteen promote under the 2026-11-11 rulings.

| Function | Ruling and measured trial | Result |
| --- | --- | --- |
| st13 `func_801102D4` | D7 R2: initialize `StgSub *sub = &r->sub` at its declaration, remove the identical-arm pointer assignment; normal linked `tools/diff.py`: 8 differing lines, 260 / 264 B, score 390 | No match. Restored the entire function and its shared fixture unchanged. The D12 arms stay in the FUNCTIONAL body; they are not justified by R2. |
| st0d `func_80104C9C` | Carry Q1: direct camera-halfword store at the ent load, before the may-alias camera byte stores; normal linked MATCH | Skipped after `branchclash: CONFLICT src/pc/functest/st0b_func_8011285C.c with lane4`. Reverted conversion `50ac00979` with `6fa1c59ab`; original source and shared fixture retained. |

For st13 `func_80107640`, sharing the two failure tails missed by 35 lines (588 / 628 B, score 1330).
The retained form has different outer arms: the flag-set arm contains the timer/completion path, while the other arm only cleans up.
It MATCHES after the D7 R2 member-pointer comment replaces the old compiler-only justification; no identical-arm exception is claimed.

No permuter or farm run was requested or started. Local probe/check logs: `/tmp/m7-rul111i-r2/`.
