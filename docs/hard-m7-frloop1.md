# m7-frloop1 r1: main `func_80011C90` (the frame loop) after the `Frame_vsync_count` amendment

Range base `d8a722b27` (no master merge). The D1 twenty-fourth amendment (`Frame_vsync_count` `extern volatile s32` in
game.c's `absolute_externs`, user 2026-11-11 small Q1) fixed the wait loop: its `lui`/`lw %lo`/`sltu` lines now equal the
original's. The function still does not match, and it stays FUNCTIONAL with its body unchanged. It has no functest: it is the
endless frame loop. Figures come from `tools/diff.py --nonmatching` (differing lines / score; trials marked "by name" ran on a
stale ELF). Every trial was reverted.

| Step (cumulative) | Lines / score, size | Allowed today? |
| --- | --- | --- |
| Current body (amendment in place) | 45 / 1,262, 612 vs 628 B | (FUNCTIONAL) |
| `D_80098934` as `extern u32` (a scalar; it is `u32[]`) plus `src/main/game.c: {absolute_externs: [..., D_80098934]}`: the two `PutDispEnv`/`PutDrawEnv` reads become one `lui`/`lw` each, as in the original (the `[]` extern keeps `&D_80098934` in `s0` across the call, which adds `s3` and grows the frame from 0x20 to 0x28 B) | 20 / 725, 604 vs 628 B. `make check` stayed byte-identical (251 files): no other game.c function changes | No: a D1 amendment for game.c (Q35 covers `D_80098934` only in `game_800485E4.c`). Same fix as `game_80013FB8.c`/`game_80014394.c`, whose scalar `D_80098934` sits in `-G0` files |
| plus `PS1_BREAK(1, 0)` (`include/ps1ops.h`) at the `if (D_80097864 != 0)` debug site, which the original fills with `break 1,0` | 9 / 195 (by name), 624 vs 628 B; the rest are scratch-offset `jal` lines | No: the 11-07 ruling allows the asm macros for `func_80017820`/`func_80017860` only |
| plus `extern volatile s32 D_80098A90` | 5 / 25 (by name): only the scratch-offset `jal` lines, so a full MATCH | No: refused. `D_80098A90` is written only here and never read (main and overlay asm), so `volatile` would only steer the scheduler |

The last residue: after `D_80098A90 = DrawSync(1);` the original orders `move a0,zero` before `sw v0,%gp_rel(D_80098A90)`.
The store then sits next to the `jal DrawSync`, which leaves a `nop` in the call's delay slot (a store never fills a call's slot).
cc1 keeps the source order (store, then `a0 = 0`) and puts the move in the slot. A one-use temp, `DrawSync(NULL)`, and `+ 0` do not
change it. The farm permuter ran on the body with the first two trial steps applied (job `bweqd4fg`, white-box, 8 cores, 1,500 s, 460 s
queue, 131,370 iterations). Its best output (500) is the base itself; the next ones are devices: a `do { } while (0)` (560),
a re-set of `cur_buf` (565), negated offsets (570), a parked `0` local passed to `DrawSync` (580), duplicated `if` arms under an
invented guard (580).

Questions for a MATCH (orchestrator/user):
1. D1: may game.c get `D_80098934` as a scalar `extern u32` in its `absolute_externs` (measured: `make check` byte-identical)?
2. May `PS1_BREAK` (11-07 ruling) also cover this function's `break 1,0` debug trap (on the PC it stops via `PC_HOOK(break_trap)`
   when the debug flag `D_80097864` is set)?
3. The `DrawSync` delay slot has no honest form found. With 1 and 2 the function would be one scheduling choice away from a MATCH.
