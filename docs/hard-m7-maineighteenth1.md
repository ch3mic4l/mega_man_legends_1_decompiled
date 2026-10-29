# m7-maineighteenth1: six main FUNCTIONALs, 76-228 B, none reached MATCHING (lane4, r1)

Figures are in-place measurements unless marked otherwise: `tools/diff.py FUNC --nonmatching` (compiles with `-DNON_MATCHING`),
one form at a time, the source restored after each. "Lines" is the count of differing instruction lines, "score" the diff score.
Sizes are the built function against the expected object's symbol size. The range base is the master merge `0c215cd05`.
All six stay FUNCTIONAL with their functests; no source file changed in this task.

- **`func_8002DD1C`** (76 B, game_8002D004.c, expected 76 B). Best device-free form: 2 lines off, score 60, 76 B. The two lines are
  the `addiu sp,sp,-8`, which lands before the two record loads in the original and after them in cc1's output. `long long`
  copy forms are 4 lines off (the value goes through a register pair). The `t0`/`t1` two-local form matches but is the
  constants-parked-in-locals device. The earlier permuter run (270k iterations) found nothing device-free.
- **`func_8002D464`** (84 B, game_8002D004.c, expected 84 B; twin of `func_8002D4B8`). Baseline early-return form: 6 lines, score 230,
  84 B. Other forms: ternary 18 lines, `lt` compare 10, pointer-increment 10 (88 B), loop 10, primitive-first 14. What differs:
  gcc's cse shares one `lui; addiu` base for the count's load and store, the original has two separate `lui`s. The farm
  permuter run (`su64fm2m`, 30 min, 94,798 iterations) reached score 0, but with a `long long` local that is read before it is
  assigned and an `if` whose two branches are identical (UB plus a never-false join), so nothing device-free came out of it.
- **`func_8003B540`** (116 B, game_80037534.c, expected 116 B). Baseline: 6 lines, score 40, 116 B. New forms: 2-D array 10 lines
  (score 445), shift-first 16 (960, 120 B), multiply-staged 10 (445), index-first 10 (445), or-mask 18 (745). The only match is the
  negated-index address add `(u32 *)row - -(rec >> 4)`, a device. The farm permuter run (`su89iwah`, 30 min) reached score 0 with
  exactly that device again (`((u32 *)row) - (-(rec >> 4))`), so it adds nothing device-free.
- **`func_8001E4C4`** (140 B, game_8001DDE4.c, expected 140 B). Baseline do-while: 6 lines, score 38, 140 B. New forms: `for (;;)`
  with break 6 lines (38), `goto` loop 14 (604, 152 B), body in an `if` 8 (58), pointer first 10 (163). Only the register
  assignment differs: the original keeps the counter in `s1` and `arg1` in `s2`. The earlier permuter hits needed a
  self-assignment inside the call argument (a device).
- **`func_8002CB18`** (196 B, game_8002C794.c, a `-G0` file). Best form: 13 lines, score 700. The original loads +6 (`lh`), masks it
  into `a2`/`a3`, then loads +8 (`lhu`) into `a1` and ands 0x3FFF last; cc1 loads +8 first and masks after. New forms
  (hi/lo first, `u16` view, call arguments last, late `w` load) all stay at 13 / 700; a pointer walk is 39 lines (160 B,
  score 2256). The earlier permuter best (score 320) needs the shift count 14 parked in a local plus an unsequenced
  `(new_var2 = v)` inside the call's arguments, which is a device and UB. No permuter run: 13 lines is over the 8-line bar. The
  built size was not captured.
- **`func_8002D320`** (228 B, game_8002D004.c, expected 228 B). Baseline: 44 lines, 232 B, score 2025. Earlier best (swfix26,
  indexed `for` loops over the list words): 29 lines, 232 B, score 1535. New `u32 *` word table with indexed loops: 52 lines,
  244 B, score 1440. What differs: the order of the record-address computations (the original loads the count word before it
  shifts `arg2` for the source record) and a 0x10 frame in the original (the inlined-helper lead from swfix27: 55 lines with a
  pointer-walk helper, 42 with an indexed helper).

## Questions

- `func_8002CB18` is already in a `-G0` file; the load order is not a `-G` effect. A per-function flag will not help.
  No D1 request.
