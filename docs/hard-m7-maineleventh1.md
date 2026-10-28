# Hard functions of m7-maineleventh1 (lane 1, r1, 2026-10-28)

Figures: lines off and score from `tools/diff.py FUNC --nonmatching`; bytes are the built C object against the expected symbol size.

| Function | Unit | Best form | Lines off | Bytes (built / expected) | What differs |
|---|---|---|---|---|---|
| `func_80067B7C` | `game_80064060.c` | one `u32 t` read, six nested stores `D_8008D028[((t / 30) / 60 ...) % 10]` in the asm's store order | 62 (score 1690) | 404 / 404 | the multiply chain, constants and store order match; only the register allocation differs (target sec=`$a1`, min=`$a0`, hr=`$a2`, digit temps `$t0`-`$t5`; ours sec=`$a2`, hr=`$a1`, `$t0` for the `/100` constant) and so the scheduling of the `lbu`/`srl 3` pieces. |

`func_80067B7C` details: temporaries `sec`/`min`/`hr` (2460), sec only, no cast, a cast on every read and 123 statement permutations all gave the same or worse code
(the asm's order scored best); the older "55 lines off" row (`hard-m7-lane4d.md`) was the same class. Not sent to the permuter (not a near miss).
