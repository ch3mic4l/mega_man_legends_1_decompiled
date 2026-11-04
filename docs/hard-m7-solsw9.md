# m7-solsw9 r1: bounded FUNCTIONAL retries

Base: `b056cb15b`. Main's configured `-G32`, `-O2`; no compiler settings changed.
The initial figures are from `tools/diff.py FUNC --nonmatching` after `make expected`.
Candidate measurements rebuild `build/us/main.elf` when needed; a by-name measurement
is explicitly marked. No permuter, farm suite or local PC suite is run.
Rejected source changes are restored exactly; existing FUNCTIONAL bodies and fixtures stay.

## func_800131FC — unchanged FUNCTIONAL

Initial: 7 differing lines, score 35, 112 / 112 B. The initial body still contains
the refused zero-index local; its near identity is not an eligible promotion.

Tried a task pointer used for the initial state store, state read and typed handler
argument, with no constant index local. This uses the 2026-11-02 field-read plus typed
pass ruling. Result: 19 differing lines, score 843, 116 / 112 B (by name).
The earlier pointer-for-argument attempt is in `hard-m7-mainretry1.md`; this variant
also uses the pointer for the initial store and state read. The table and task
addresses are both held, unlike the original. Restored the original body.
Time: 3 minutes, including failed candidate setup and its corrected measurement.
