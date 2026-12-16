# m7-frloop1 r1: main `func_80011C90` (the frame loop) after the `Frame_vsync_count` amendment

Range base `d8a722b27` (no master merge). The D1 twenty-fourth amendment (`Frame_vsync_count` `extern volatile s32` in
game.c's `absolute_externs`, user 2026-11-11 small Q1) fixed the wait loop: its `lui`/`lw %lo`/`sltu` lines now equal the
original's. At that study's snapshot the function stayed FUNCTIONAL with its body unchanged and had no functest. Figures in
the historical table come from `tools/diff.py --nonmatching` (differing lines / score; trials marked "by name" ran on a stale
ELF). Every trial was reverted then. The approved follow-up and the existing bounded fixture are recorded below.

| Historical step (cumulative) | Lines / score, size | User 2026-11-11 11:25 ruling |
| --- | --- | --- |
| Body before Q-F1/Q-F2 (vsync amendment in place) | 45 / 1,262, 612 vs 628 B | FUNCTIONAL |
| `D_80098934` as `extern u32` (previously `u32[]`) plus `src/main/game.c: {absolute_externs: [..., D_80098934]}`: the two `PutDispEnv`/`PutDrawEnv` reads become one `lui`/`lw` each, as in the original (the `[]` extern keeps `&D_80098934` in `s0` across the call, which adds `s3` and grows the frame from 0x20 to 0x28 B) | 20 / 725, 604 vs 628 B. `make check` stayed byte-identical (251 files): no other game.c function changes | Q-F1 allowed: game.c D1 amendment |
| plus `PS1_BREAK(1, 0)` (`include/ps1ops.h`) at the `if (D_80097864 != 0)` debug site, which the original fills with `break 1,0` | 9 / 195 (by name), 624 vs 628 B; includes scratch section-offset references | Q-F2 allowed for this debug trap |
| plus `extern volatile s32 Draw_sync_last` | 5 / 25 (by name): only the scratch-offset `jal` lines, so a full MATCH | No: refused. `Draw_sync_last` is written only here and never read (main and overlay asm), so `volatile` would only steer the scheduler |

The last residue: after `Draw_sync_last = DrawSync(1);` the original orders `move a0,zero` before `sw v0,%gp_rel(Draw_sync_last)`.
The store then sits next to the `jal DrawSync`, which leaves a `nop` in the call's delay slot (a store never fills a call's slot).
cc1 keeps the source order (store, then `a0 = 0`) and puts the move in the slot. A one-use temp, `DrawSync(NULL)`, and `+ 0` do not
change it. The farm permuter ran on the body with the first two trial steps applied (job `bweqd4fg`, white-box, 8 cores, 1,500 s, 460 s
queue, 131,370 iterations). Its best output (500) is the base itself; the next ones are devices: a `do { } while (0)` (560),
a re-set of `cur_buf` (565), negated offsets (570), a parked `0` local passed to `DrawSync` (580), duplicated `if` arms under an
invented guard (580).

## m7-rul1111c r1: approved Q-F1/Q-F2 applied

BASE `a6059838706ad7cb9fb5e7b719de9471441b73ee` (master merge after the relgate1 review fix). The 11:25 user ruling
resolved Q-F1 and Q-F2 in favour of both changes, and explicitly kept Q-F3 FUNCTIONAL. The scalar declaration and all four
game.c users now use `D_80098934`; only this symbol joins the existing `absolute_externs` list. `PS1_BREAK(1, 0)` now
implements the debug trap. `Draw_sync_last` remains non-volatile. No further scheduling trial or promotion was made.

Fresh `tools/diff.py func_80011C90 --nonmatching` measurements on the current linked tree:

| Measurement | Differing lines | Score | Built / expected size |
| --- | ---: | ---: | --- |
| Before Q-F1/Q-F2 | 45 | 1,262 | 612 / 628 B |
| After Q-F1/Q-F2, address-resolved | 15 | 225 | 624 / 628 B |
| After Q-F1/Q-F2, forced by-name diagnostic | 9 | 195 | 624 / 628 B |

The six extra address-resolved lines are numeric low halves versus equivalent `%lo(symbol)` operands for `D_80098810`,
`Display_buffers`, `D_80098934`, `Player0_ordering_tables`, `Player1_ordering_tables` and `Frame_prim_bank`. The by-name diagnostic reproduces the study's
9-line figure; neither result is a MATCH. The remaining instruction-order difference is still the DrawSync store/move delay
slot described above. The other by-name differences are seven references into the scratch object's shifted `.text`.
For the diagnostic, `tools.diff.diff_elf` was supplied `(None, None, True)` before calling its normal CLI entry point with
`['func_80011C90', '--nonmatching', '--by-name']`; this explicitly disables linked address resolution without changing files.

`make check` passed: all 251 files byte-identical, including every MATCHING game.c neighbour. The existing bounded
`func_80011C90` fixture passed 445,440 checks (two complete passes, wait boundaries, non-trap branches, calls and stores).
Its init double clears the debug flag, so it does not test trap termination. Existing neighbouring fixtures also passed:
`func_8001246C` (208 checks) and `func_800137D4` (13,824 checks). `Game_system_init` has no individually registered fixture;
its scalar store has the same normal PS1 bytes. No new fixture was added under the device-C ruling. Farm test: lane tip
(orchestrator).
