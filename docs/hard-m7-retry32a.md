# m7-retry32a: codegen near-misses, rows 65-128 of codegen1.tsv (farmhits, 2026-11-17)

Rows of swfix's `.team/codegen1.tsv` (m7-retry29a's ranking of the 128 codegen-class FUNCTIONAL rows), second half, worked from row 65
down. Figures are `tools/diff.py --nonmatching` (differing lines / score, C bytes / original bytes).

| Row | Function | Before | After | Result |
|---|---|---|---|---|
| 109 | main `func_80012A5C` (`game.c`, 360 B) | 78 / 2787, 396 / 360 | 5 / 25, 360 / 360 (the 5 are the by-name jump offsets; code identical but the byte format's `%hi/%lo`) | FUNCTIONAL, body replaced. `u32 mode` gives the original's switch (==1, ==0, ==2 with no range test); `addr + i * 8` and `0x5000 + i * 0x1000` with `i = 0` in each loop give gcc's own cursor and position givs (a cursor variable makes a second giv and a fourth saved register). The only difference left is `.rodata` order: the literal lands ahead of the `INCLUDE_RODATA` blob `D_80010000` (made plain C: `make check` fails, ROCK_NEO.EXE sectors 173 and 177-178). `D_80010000` is the initializer of `func_8001246C`'s local `names[16]` (16 `.sdata` string addresses), so it becomes C only with `func_8001246C` (row 113). Question in the report. |
| 73 | main `func_800477A0` (`game_80047318.c`, 1,064 B) | 72 / 3220 | not changed | The tail clears the matrix with whole-word stores (`sw 0x1000` at +0x18/+0x20/+0x28, `sw zero` at +0x1C/+0x24 and the three translation words). The word at +0x28 is `m[2][2]` plus `MATRIX` padding: the 11-10 ruling refuses a store into `MATRIX` padding, and the pair macros do not cover padding. No MATCHING form exists under the rulings. |
| 100 | main `func_8001E550` (`game_8001DDE4.c`, 368 B) | 63 / 2503 | not changed | The original passes a vector whose fourth word is never written and the callees read it; the 11-16 unwritten-pad allowance needs a slot nothing reads, so it does not apply. |
