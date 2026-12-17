# m7-d1lane1 (lane 1, r1): three approved D1 cuts, measured 2026-10-28

(Continues `docs/hard/hard-m7-maineighth1.md`, `docs/hard/hard-m7-maineleventh1.md`, `docs/hard/hard-m7-lane4i.md`.) Range base `4e849a729`. Approval
(user 2026-10-28): "measure first, keep only on a gain". Figures are `tools/diff.py`-style line counts ("lines off", `j` targets and the
`lui at` relocation line not counted) from a scratch compile of the function's C; NM = `-DNON_MATCHING`.

Kept: nothing. The seventeenth D1 amendment (`-G0` + `-fno-expensive-optimizations` for a one-function file
`game_8001C95C.c`) was **measured, not adopted** (r2, 2026-10-28): its only gain, `func_8001C95C`, needed a scalar `extern u8
Cd_result;` for an 8-byte array object (UB, refused by the 2026-10-28 ruling), and no device-free array form matches. The loader
cut was undone in `398f65c05` (everything back in `game_80017618.c` at its previous settings).

## -fno-expensive-optimizations over `game_80017618.c` (func_80018534, func_8001B89C and the loader's other candidates)

Two kinds of figures. The r1 columns (lines off) come from r1's scratch drafts, which were not kept, and use r1's convention. The r2
columns were re-measured with `tools/diff.py --unit main/game_80017618` over the whole file at `-G0` (default flags, then with the
flag), and count every differing line; a size is given as ours / expected, and the plain-build (INCLUDE_ASM) lines of a function after
a size-shifted neighbour include relocation-offset artifacts. "no NM body" = the tree has no C body to compile, so only the ASM
version's equal size is measurable.

| function | r1: default / flag / default + NM / flag + NM | r2 flag, plain / NM (lines, bytes ours / expected) | verdict |
|---|---|---|---|
| `func_80018534` | 0 (ASM) / 32 / 37 / 39 | 15 / 119 (860 / 796 B); default NM draft 106 (860 / 796 B) | flag does not help; stays ASM |
| `func_8001B89C` | 0 (ASM) / 30 / 92 (676/688 B) / 82 (680/688 B) | 12 / 55 (680 / 688 B) | flag does not reach a MATCH; stays ASM |
| `Cd_supervise` (was `func_8001C95C`) | 0 / 13 / 20 (340/336 B) / 16 (332/336 B) | 5 / 10 (332 / 336 B) | see below |
| `func_8001CC7C` | 0 / 9 / 13 / 9 | 4 / 5 (228 / 228 B, no NM body); default: MATCH (228 / 228 B) | flag does not reach a MATCH |
| `Cd_ring_read_start` | 0 / 20 / 12 / 20 | 14 / 15 (224 / 224 B, no NM body); default: 2 lines (224 / 224 B) | flag worsens it |

(0 in the r1 "default" and "flag" columns = the function as `INCLUDE_ASM` against the same asm; the NM columns are the C body.
`func_8001CC7C` and `Cd_ring_read_start` have no C body in the tree: the r1 NM figures came from scratch drafts, and the r2 sizes are those
of the ASM, equal to the expected size because nothing is compiled.)

`Cd_supervise` (336 B target, `Cd_control_b_retry(1, NULL, Cd_result)` with `Cd_result` an 8-byte CD result buffer): with the flag
and `-G0`, the **scalar** `extern u8 Cd_result;` matches (0 lines), but a scalar extern for an array object is UB (ruling
2026-10-28), so it is refused. With the **array** form (`extern u8 Cd_result[8]`, as the other loader files declare it) the best
device-free body is 6 lines off in r1's convention (10 by `diff.py`, 332 / 336 B, score 180). A permuter run reached score 0 only with
a parked constant (`unsigned char new_var; new_var = 0; ... Cd_control_b_retry(0x11, (void *) new_var, Cd_result)`), a scheduling
device, so not MATCHING. Result: the cut file gains nothing, and the cut was undone. `Cd_supervise` stays at its base tier
(FUNCTIONAL-NM behind `#ifdef NON_MATCHING` with the array extern, `INCLUDE_ASM` in the plain build); it has no dedicated functest
at base or now, so it is not claimed as a tested FUNCTIONAL (the PC build uses the C body as it did before). The `[sym]` rename
`func_8001C95C` -> `Cd_supervise` stays.

Collateral of the flag over the whole file, r1 lines off, then r2 plain / NM lines with ours / expected bytes (a size is shown only
where the NM body differs from it; every other row has equal bytes, and the expected size is the one in parentheses):
`Cd_ready_cb_buffer` 64 lines (576 / 568 B; r2 41 / 41), `Cd_state_seek` 16 (312 B; r2 7 / 7), `Cd_enqueue_2` 7 (248 B; r2 2 / 2),
`Cd_pause_drive` 7 (140 B; r2 5 / 6), `Cd_request_finish` 4 (132 B; r2 MATCH / MATCH), `Cd_pause_plain` 3 (76 B; r2 3 / 3), `Cd_sync_cb` 3
(116 B; r2 1 / 1), `Cd_sync_cb_advance` 1 (52 B; r2 MATCH / MATCH), `func_80017B24` 10 (260 / 268 B; r2 3 / 51), `Fade_task` 14 (384 B;
r2 17 / 17), `func_80018BB8` 60 (1620 / 1624 B; r2 21 / 159), `func_8001BB4C` 136 (3232 / 3236 B; r2 63 / 231). At the default flag (no
`-fno-expensive-optimizations`) all of these except `func_80017B24` NM (21 lines), `Fade_task` (plain 10 / NM 17), `func_80018BB8` NM
(134) and `func_8001BB4C` NM (188) match. So the flag over the whole file is not viable, and with the array form no one-function block
gains either: the amendment is not adopted.

## func_8001246C (`src/main/game.c`, 1228 B target), `-G0` block

| version | lines off | bytes (mine / target) |
|---|---|---|
| baseline at `-G32`, `docs/hard/hard-m7-maineleventh1.md` row 11 | 162 | 1308 / 1228 |
| first scratch at `-G0`, scalar `D_80098934` / `D_800979A4` | 181 | 1268 / 1228 |
| after fixes (call order, PCB read, loop forms), best | 159 | 1240 / 1228 |
| the same body as one `struct F` of locals | 180 | 1236 / 1228 |

Not kept: no `-G0` form gets under ~159 lines, `game.c` is untouched. Remaining differences at the best form: frame 0x158 against 0x148
(spills of `code` at 0x120 and `&names[code]` at 0x128); `D_800979A4` hoisted into `s6`; the PCB `lw 0x108` placed before the names copy
instead of after; `toggle = 0` not right after `ExitCriticalSection`; register assignment of code/toggle/scratchpad/frame (target s8 =
code, s7 = toggle, s6 = 0x1f800000, s5 = sp+0x10); branch order of the 0x1800/0x1C00 cases; loop-2 flag/pointer registers; `a1` in the
last five calls. Past 45 min the loop is permuter-shaped (the block would need the frame size by luck), so the time box ended it.

FUNCTIONAL form since m7-crashfn1 r1 (swfix): `#ifdef NON_MATCHING` C in `src/main/game.c`, equivalence test `src/pc/functest/func_8001246C.c`.

## func_800392CC (`src/main/game_80037534.c`), `-G0` block

| version | lines off | bytes (mine / target) |
|---|---|---|
| `-G32`, `u8 *b = (u8 *)Camera_work` form, scalars | 57 | 368 / 464 |
| `-G32`, best earlier draft (`docs/hard/hard-m7-lane4i.md` row 13) | 27 | 452 / 464 |
| `-G0`, same body, scalar `D_800A3964` / `D_800A395E` | 67 | 464 / 464 |

Not kept, and structurally so: the target is mixed. `D_800A395E`, `D_800A3964`, `Camera_follow_position..A8`, `Camera_shot_pitch_enabled`, `Camera_yaw` are read
and written by `lui at` / `%lo`, but `D_80097D4C`, `D_80097D50` and `D_80097D54` by `%gp_rel` (`lw v0,%gp_rel(D_80097D4C)(gp)`, 11
sites). At `-G0` every access is `lui`/`%lo`: the 11 gp-relative sites become 11 lui-pairs (the 67 lines are those, plus the
`D_800A395E` switch shape: the target subtracts 1 and compares to `0` and `1`, the compile compares `v1` with `1` and `2`). All the
globals are 4-byte scalars, so no `-G` threshold between 4 and 32 can split them; the `-G32` form puts all of them in gp range (hence the
earlier 27-line best, which needed array/struct forms for the `lui` ones). So a `-G0` block cannot reproduce the function. A lead, not
tested here: keep `-G32` and give `D_800A395E` / `D_800A3964` a type whose size exceeds the limit (a member of a typed extern for the
0xE4-byte camera block at 0x800A3958, the three `D_80097D*` as scalars).
