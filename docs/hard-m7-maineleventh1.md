# Hard functions of m7-maineleventh1 (lane 1, r1, 2026-10-28)

Figures: lines off and score from `tools/diff.py FUNC --nonmatching`; bytes are the built C object against the expected symbol size.

| Function | Unit | Best form | Lines off | Bytes (built / expected) | What differs |
|---|---|---|---|---|---|
| `func_80067B7C` | `game_80064060.c` | one `u32 t` read, six nested stores `D_8008D028[((t / 30) / 60 ...) % 10]` in the asm's store order | 62 (score 1690) | 400 / 404 | the multiply chain, constants and store order match; only the register allocation differs (target sec=`$a1`, min=`$a0`, hr=`$a2`, digit temps `$t0`-`$t5`; ours sec=`$a2`, hr=`$a1`, `$t0` for the `/100` constant) and so the scheduling of the `lbu`/`srl 3` pieces. |
| `func_800392CC` | `game_80037534.c` | lane4i's best (local `u8 *` base pointer, array externs for D_800A3964/D_800A395E); not re-measured here | 27 (score 1025, lane4i) | 452 / 464 | the target does one `lui at` + `%lo` per access to D_800A3964 and D_800A395E (no CSE) and keeps the block base in `s0` only for the tail; ours forms `la` for each. |
| `func_8001B89C` | `game_80017618.c` | the committed FUNCTIONAL form (`switch`, non-volatile record pointer) with `pos` declared before `filter` and an `s16` counter (the asm sign-extends it) | 66 committed form (score 4394); 86 with the probe (score 3370) | 676 / 688 (probe 680 / 688) | cc1 keeps `D_80098A98`'s address in `s0` and the `pos` address in `s1` across the three `Cd_control_b_retry` calls where the target rebuilds them each time (the `-fno-expensive-optimizations` effect, `docs/compiler.md`); frame is 0x30 against 0x28. The probe fixes the loop counter's `sll/sra` and the `pos`/`filter` slots but lines grow because the hoisting shifts everything after it. |

`func_80067B7C` details: temporaries `sec`/`min`/`hr` (2460), sec only, no cast, a cast on every read and 123 statement permutations all gave the same or worse code
(the asm's order scored best); the older "55 lines off" row (`hard-m7-lane4d.md`) was the same class. Not sent to the permuter (not a near miss).

`func_800392CC` details (new here): a struct extern `CamBlkT D_800A3958` conflicts with the file's `extern u32 D_800A3958[]` (lines 496, 1152, 1321: same wall as lane4d/4i; a rename would touch the FUNCTIONAL region of this unit). A cast
tail pointer `CamTailT *c = (CamTailT *)D_800A3958` for `spd`/`pos[]` with array externs for the rest: 48 lines off (score 1595), worse than lane4i. Not a near miss, no permuter run.

`func_8001B89C` details (new here): the `s16` counter and the `pos`-before-`filter` order are the only forms the earlier rows (hard.md, lane6gap1) did not list; both help the score but neither removes the saved-register hoist, which is a compiler setting (D1), so no permuter run.
