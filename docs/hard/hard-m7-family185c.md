# Hard: m7-family185c (family 491)

Family 491 (264 B): st09 `func_8010F780`, st1a `func_8010F9A8`, st13 `func_801102D4`. No honest form
matches, so all three copies are FUNCTIONAL. st13 was already FUNCTIONAL (proof commit c0523594d). st09
and st1a matched only through identical if/else arms (D12) and were demoted in this task, keeping that C
as the PC body. Their bytes were proven at 7b91e5edd. The functest `st13_func_801102D4` covers all three copies.

## Why it misses

The asm keeps the sub-record pointer `r + 0x348` in `s1` across the `rsin`/`rcos` and sound calls, but
reads only its halfword `f4` (+0x34C) through it. Every honest C form lets gcc fold that access into
`s0` (the record) and drop `s1`. That is one fewer callee-saved register and a shorter prologue and epilogue.

| Form tried | Result |
|---|---|
| sub-record pointer taken at the top, used for the test and the decrement | `s1` dropped: 8 differing lines, 260 B vs 264 B |
| the same with `register` on the pointer | the same |
| direct `r->f34C` reads and the decrement, no pointer | the same |
| identical if/else arms (the old MATCHING C) | matches, but it is D12 (refused) |

A one-field pointer that survives a call is the D7 shape (refused), so no permuter run was spent on it.
Reopen only if a ruling allows a sub-record pointer with one field used across calls.
