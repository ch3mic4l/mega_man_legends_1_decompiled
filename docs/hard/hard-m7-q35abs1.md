# m7-q35abs1: per-symbol `absolute_externs` trials (Q35, measure first)

Task m7-q35abs1 r1 (lane3), on top of master `93be0061d` (lane3 fast-forwarded), no other change kept. User ruling Q35 (2026-11-10,
`docs/lane-rules.md` "User 2026-11-10", evening): per-symbol `absolute_externs` in `config/compilers.yaml` (mechanism: `docs/compiler.md`,
the twenty-first and twenty-second D1 amendments) for three main files, kept only on a MATCH of the target with every MATCHING function
of the file unchanged. The figures come from `/home/chris/MML1/.team/orch/setstudy1-report.md` (rows 54, 55, 71) and were measured again
here. `game_8002D004.c` is not part of this task (the `decomp` branch changes it).

Figures are `tools/diff.py FUNC --nonmatching` (differing lines / score; by address, the linked `main.elf` fresh) unless the row says
"by name". "Neighbours" was checked on the built objects: with each setting in place the file's object has the same code and
relocations as without it (`objdump -dr` equal, every data section equal), so no MATCHING function of the file changed. `make check`
with all three settings in place: all 251 files byte-identical, the -G tripwire clean (745 functions in 20 units).

**Result: no setting kept.** None of the three targets matches with its setting, so all three are reverted (the tree has no change to
`config/compilers.yaml`). The task's permuter run with the setting in place could not run for any of them (below).

| Function | File | Setting | Before | With the setting | Neighbours | Permuter | Result |
|---|---|---|---|---|---|---|---|
| `Debug_draw_text` | game_800203A8.c | abs [`Debug_text_page_shown`, `Debug_text_queue_end`] | 131 / 3830, 1048 vs 1104 B | 104 / 2305, 1100 vs 1104 B (by name: 87 / 2220) | object identical | not run (farm gap) | reverted |
| `func_8001DD88` | game_8001DD88.c | abs [`Load_stream_cursor`] | 15 / 1275, 56 B | 16 / 1075, 64 vs 56 B | object identical; `func_8001DDC0` MATCH | not run (farm gap) | reverted |
| `func_8005ACA8` | game_800485E4.c | abs [`D_80098934`], scalar extern in this file | 78 / 1635 | 64 / 785 (by name: 64 / 645) | object code and relocations identical | not run (farm gap) | reverted |
| `func_800598C8` | game_800485E4.c | none (register-only residual, study item 3) | 28 / 532, 628 vs 636 B | unchanged by the D_80098934 setting (28 / 532) | n/a | farm job bnd35mv7 (big-box, 8 cores, 1,500 s, timed out): base 460 → best 175, no 0 | stays FUNCTIONAL |

## Debug_draw_text (the debug text drawer)

With `Debug_text_page_shown` (the cursor) and `Debug_text_queue_end` (the queue end) addressed absolutely, the addressing agrees with the original, and the
size goes from 1048 to 1100 B (the original is 1104). The study measured the same 104 / 2305. What remains is register choice and code
shape over the whole 1,100 B. The 61 neighbours of the file (the study's count) are unchanged: the built object with the setting is
byte-identical to the one without it.

## func_8001DD88 (a halfword from the stream at Load_stream_cursor)

With `Load_stream_cursor` absolute, the stream pointer's load and store agree (lui/lw, lui/sw). The original ends with one `lh` of the pair
`Load_halfword_buf_lo`/`Load_halfword_buf_hi` after storing both bytes; the FUNCTIONAL C builds the halfword from the two bytes (two loads, shift, or), 64 B
against 56. Measured only, not adopted: the cast read `return *(s16 *)Load_halfword_buf_lo;` (refused, 11-03 / 11-04 cast word read) gives
2 lines / 60, and those 2 lines are cc1 moving the halfword load above the `Load_halfword_buf_hi` store: it does not see that the two names
overlap, so that form would also read the old high byte. The named read macro of the 11-10 evening ruling (`PS1_GET_BYTE_PAIR_HALF`,
one `u16` load on the PS1) is only on the lane6 branch so far, and its PS1 expansion is the same load, so it would give the same
2 lines. No honest form reaches 0 here.

Found while measuring: the sibling `func_8001DDC0` in the same file is MATCHING with the same cast read (`return *(s16 *)Load_halfword_buf_lo;`).
There cc1 keeps the load after both stores, so it matches, but the form is the one the 11-03 / 11-04 rulings refuse. It is the orchestrator's call whether it moves to the byte-pair read macro once that is merged.

## func_8005ACA8 (a message window's background)

`D_80098934` is the one word holding the current display buffer's address (other main files already declare it as a scalar `u32`).
The measurement declared it as a scalar in `game_800485E4.c` only (the `startscr.h` array declaration guarded off for that file;
the uses `D_80098934[0]` → `D_80098934`, `disp = D_80098934` → `&D_80098934`) with the setting, so each of its three reads is its own
lui/lw as in the original. 78 / 1635 → 64 / 785 (the study: 68 / 805). The rest is register choice (the study counts 59 register lines).
All 284 neighbours unchanged (code and relocations identical). The scalar declaration was reverted with the setting.

## The farm permuter and `absolute_externs`

The brief asks for one farm permuter run on each target with its setting in place. `tools/permute_farm.py` sends the package's
`compile.sh` with its `cd` changed to the farm's toolchain folder (`/farm/home/chris/mml`, and its copy on chris-box), and with a
setting in place that `compile.sh` runs `.venv/bin/python tools/extern_absolute.py --symbol ... -- maspsx ...`. The toolchain folder
has no `tools/extern_absolute.py` (checked 2026-11-10: `ls` on the container says no such file), and the tool's file list
(`toolchain_manifest`: the launchers, maspsx, the permuter, the compilers) does not name it. Every compile of such a run would fail,
so none was sent. The fix is tooling: `extern_absolute.py` in the manifest and in the toolchain folder (`permfarm.sh cluster-setup`).
The local `tools/permute.sh` handles the setting (its `compile.sh` runs in the tree), but the lane rules send permuter runs to the farm.

## func_800598C8 (farm permuter, no setting)

One farm run, the brief's caps (`--cores 8 --time 25m --deadline 1800`, `--where any`): job `bnd35mv7` on big-box, 737 s in the
queue, killed at its 1,500 s limit (rc 124), 229,831 iterations, peak 0.85 GB. Permuter score 460 → best 175 (`output-175-1`). The best
result is not a match, and its change is a device: a second `MojiSlot *` alias of `slot` with a dead early read of `w6C[2]`
(refused: a one-use pointer and a dummy read with no reason). Nothing promoted; the function stays FUNCTIONAL (28 / 532, 628 vs 636 B).
