# m7-d1lane1 (lane 1, r1): three approved D1 cuts, measured 2026-10-28

(Continues `docs/hard-m7-maineighth1.md`, `docs/hard-m7-maineleventh1.md`, `docs/hard-m7-lane4i.md`.) Range base `4e849a729`. Approval
(user 2026-10-28): "measure first, keep only on a gain". Figures are `tools/diff.py`-style line counts ("lines off", `j` targets and the
`lui at` relocation line not counted) from a scratch compile of the function's C; NM = `-DNON_MATCHING`.

Kept: `func_8001C95C` (seventeenth D1 amendment, `docs/compiler.md`). Not kept, rows below.

## -fno-expensive-optimizations over `game_80017618.c` (func_80018534, func_8001B89C and the loader's other candidates)

| function | default | flag | default + NM | flag + NM | verdict |
|---|---|---|---|---|---|
| `func_80018534` | 0 (ASM) | 32 | 37 | 39 | flag does not help; stays ASM |
| `func_8001B89C` | 0 (ASM) | 30 | 92 (676/688 B) | 82 (680/688 B) | flag does not reach a MATCH; stays ASM |
| `func_8001C95C` | 0 | 13 | 20 (340/336 B) | 16 (332/336 B) | MATCH with flag, `-G0` and a scalar `D_80098A98` in its own file: kept |
| `func_8001CC7C` | 0 | 9 | 13 | 9 | flag does not reach a MATCH |
| `func_8001CF98` | 0 | 20 | 12 | 20 | flag worsens it |

(0 in the "default" and "flag" columns = the figure of the function as `INCLUDE_ASM` against the same asm, or the non-NM body's difference
when it is C; the NM columns are the C body.) Collateral of the flag over the whole file: `Cd_ready_cb_buffer` 64 lines (576/568 B),
`Cd_state_seek` 16, `Cd_enqueue_2` 7, `Cd_pause_drive` 7, `Cd_request_finish` 4, `Cd_pause_plain` 3, `Cd_sync_cb` 3, `Cd_sync_cb_advance` 1,
`func_80017B24` 10, `Fade_task` 14, `func_80018BB8` 60, `func_8001BB4C` 136. So only a one-function block is viable, and only
`func_8001C95C` gains in one.

## func_8001246C (`src/main/game.c`, 1228 B target), `-G0` block

| version | lines off | bytes (mine / target) |
|---|---|---|
| baseline at `-G32`, `docs/hard-m7-maineleventh1.md` row 11 | 162 | 1308 / 1228 |
| first scratch at `-G0`, scalar `D_80098934` / `D_800979A4` | 181 | 1268 / 1228 |
| after fixes (call order, PCB read, loop forms), best | 159 | 1240 / 1228 |
| the same body as one `struct F` of locals | 180 | 1236 / 1228 |

Not kept: no `-G0` form gets under ~159 lines, `game.c` is untouched. Remaining differences at the best form: frame 0x158 against 0x148
(spills of `code` at 0x120 and `&names[code]` at 0x128); `D_800979A4` hoisted into `s6`; the PCB `lw 0x108` placed before the names copy
instead of after; `toggle = 0` not right after `ExitCriticalSection`; register assignment of code/toggle/scratchpad/frame (target s8 =
code, s7 = toggle, s6 = 0x1f800000, s5 = sp+0x10); branch order of the 0x1800/0x1C00 cases; loop-2 flag/pointer registers; `a1` in the
last five calls. Past 45 min the loop is permuter-shaped (the block would need the frame size by luck), so the time box ended it.

## func_800392CC (`src/main/game_80037534.c`), `-G0` block

| version | lines off | bytes (mine / target) |
|---|---|---|
| `-G32`, `u8 *b = (u8 *)D_800A3958` form, scalars | 57 | 368 / 464 |
| `-G32`, best earlier draft (`docs/hard-m7-lane4i.md` row 13) | 27 | 452 / 464 |
| `-G0`, same body, scalar `D_800A3964` / `D_800A395E` | 67 | 464 / 464 |

Not kept, and structurally so: the target is mixed. `D_800A395E`, `D_800A3964`, `D_800A39A0..A8`, `D_800A3960`, `D_800A3968` are read
and written by `lui at` / `%lo`, but `D_80097D4C`, `D_80097D50` and `D_80097D54` by `%gp_rel` (`lw v0,%gp_rel(D_80097D4C)(gp)`, 11
sites). At `-G0` every access is `lui`/`%lo`: the 11 gp-relative sites become 11 lui-pairs (the 67 lines are those, plus the
`D_800A395E` switch shape: the target subtracts 1 and compares to `0` and `1`, the compile compares `v1` with `1` and `2`). All the
globals are 4-byte scalars, so no `-G` threshold between 4 and 32 can split them; the `-G32` form puts all of them in gp range (hence the
earlier 27-line best, which needed array/struct forms for the `lui` ones). So a `-G0` block cannot reproduce the function. A lead, not
tested here: keep `-G32` and give `D_800A395E` / `D_800A3964` a type whose size exceeds the limit (a member of a typed extern for the
0xE4-byte camera block at 0x800A3958, the three `D_80097D*` as scalars).
