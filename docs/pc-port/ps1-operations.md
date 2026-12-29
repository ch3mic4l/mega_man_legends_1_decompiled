## PS1 operations

`include/ps1ops.h` holds operations whose C meaning differs from the R3000's. They cost no PS1 byte: on the PS1 each one is the plain
C the game was written with (cc1 identity pairs in `tests/test_ps1_macro_identity.py`).

- `PS1_SLLV(x, n)`: a left shift whose count comes from data. The R3000's `sllv` uses only the low 5 bits of the count. In C a count
  of 32 or more (or a negative one) is undefined, so the host compiler may assume it never happens. PS1: `(x) << (n)`; PC: `(x) << ((n) & 31)`.
  The user's ruling of 2026-11-01 allows it in MATCHING code (`docs/lane-rules-promotion.md` [M7]); first use: st06 `func_80120968`, a bit picked by
  a byte count from a child record.
- `PS1_SP_BELOW(limit)`: 1 when the stack pointer is below `limit` (unsigned), the one `sltu` of main `Stack_test_below_limit`. PS1: a volatile
  inline-asm `sltu` (a register-variable `$sp` lets cc1 move the compare into the delay slot); PC: 0, "not below", since the game runs
  on the host's stack, which no PS1 address limits. Inline asm under the user's ruling of 2026-11-07, for this function only.
- `PS1_BREAK(hi, lo)`: the R3000 `break` trap (main `Cpu_break_1_6`, `break 1, 6`). PS1: the instruction word through `.word` (maspsx
  rejects the two-field spelling); PC: `PC_HOOK(break_trap)`, which stops the program through `ps1_fatal`, never silently. Same ruling,
  this function only. Under PERMUTER and M2CTX both macros are calls of declared, never defined functions, as in `include/gte.h`.

