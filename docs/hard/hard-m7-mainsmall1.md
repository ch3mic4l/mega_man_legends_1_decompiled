# m7-mainsmall1 (lane 4, r1, 2026-10-27): main FUNCTIONAL functions under 600 B to a device-free MATCHING form

Range base: the master merge `9e89d94bc`. Candidates: the `src/main` functions under `#ifdef NON_MATCHING` smaller than 600 B, smallest first, minus the files changed on other branches
(`game_80017618.c`, `game_800203A8.c`, `game_8002D004.c`, `game_80037534.c`, `game_8003BE40.c`, `game_800485E4.c`, `game.c`). Every function's earlier rows (`docs/hard*.md`) were read first
and no logged attempt was repeated. Result: **no function matched device-free**; each has one figure line below.

- `func_8001E4C4` (`game_8001DDE4.c`, 6 lines, score 38): ten new loop shapes, none better than the 6 lines of the committed form (`for` with comma increments, the byte read before the test, `while`,
  `do`/`while` with comma increments, `*arg0++` in the body, local pointer copies, assignment-style increments, end-pointer compare: 6, 8, 8, 8, 9, 11, 12, 12, 14 lines). One 30-minute farm permuter
  run (job `qrn4kz3z`, 331,246 iterations): best score 20, and it is the `do { i++; arg0++; } while (0)` wrapper, a device. The remaining lines are the prologue save order (`s2` before `s1`) and the
  counter/pointer registers (the target counter in `s1`, `arg1` in `s2`).
- `Bearing_step_toward_angle` (`game_80031618.c`, 9 lines, score 110): three more return-value shapes (`?:` in both arms, `r` set in each arm, the result carried in `arg1`) are 16, 19 and 21 lines. The blocker is
  unchanged: the original holds the result and the narrowed limit in `v1`, cc1 puts the result in `a2`/`a3`.
- `func_80031DCC`, `func_80031E60`, `func_80031EF0` (`game_80031618.c`, 10 lines each): not retried, the logged forms (`docs/hard-ptrorder.md`, `docs/hard/hard-m7-stops9.md`, `docs/hard/hard-m7-farmperm4.md`) cover
  the temp, order and comparison variants; the whole difference is the bearing in `v1` and the result in `v0` (cc1 the other way round).
- `func_80031F84` (`game_80031618.c`, 11 lines): reads a never-assigned local, so it stays FUNCTIONAL by the rulings.
- `func_8002CB18` (`game_8002C794.c`, 12 lines, score 695): all forms are logged in `docs/hard/hard-m7-swfix24.md` / `swfix25.md`; the permuter's hits use a device.
- `func_80036C50` (`game_800358F0.c`): the plain literal-`1` form is 4 lines off (`li t1,1` after the `addiu a2,a3,9; move v1,a3; move a3,zero` setup instead of right after `move t0,zero`); six
  init-order variants were 9-14 lines; the struct-array form is 208 B against 240 B (score 1555). The farm permuter's score-0 form is the same device (`docs/hard/hard-m7-devsweep1.md`).
- `func_80035508` (`game_8003545C.c`): needs the pad `sxy[2]`, plus the accepted reload deviation: a device.
- `func_800433FC` (`game_800426F8.c`): needs `s32 pad[6]`: a device.
- `Camera_init_scene_motion` (`game_8001DDE4.c`): needs parked reads of `x`, `y`, `a` and `ang2`: a device.
- `func_800175D8`, `func_800175FC` (`game_800155A4.c`): stack-switch stubs, not expressible in C.
