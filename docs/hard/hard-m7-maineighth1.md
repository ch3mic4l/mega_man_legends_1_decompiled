# m7-maineighth1 (lane 1, r1): seven main FUNCTIONALs, 316-648 B

(Continues `docs/hard.md`, `docs/hard-ptrorder.md`, `docs/hard/hard-m7-lane6.md`, `docs/hard/hard-m7-mainmid1.md`.) Range base `684d8c7d2`. Every figure
below is `tools/diff.py FUNC --nonmatching` on a fresh `ninja` (`--nonmatching` marks the `j` targets and the `lui at,%hi(D_...)` relocation line
`i`, so the real count is a little below the reported one).

| function | size | state |
|---|---|---|
| `func_800394AC` | 316 B | FUNCTIONAL; best device-free 66 lines, best with devices 48 |
| `func_8001C95C` | 336 B | FUNCTIONAL; a MATCH exists with a device nobody has ruled on (lead below) |
| `func_8001F3C8` | 440 B | already MATCHING (`7f942c563`, `6f4ca5538`, `53a1ddda4`); the task list and two doc rows are stale |
| `func_80039630` | 440 B | FUNCTIONAL; 89 lines |
| `func_8002FA38` | 444 B | FUNCTIONAL; 15 lines device-free, 12 (4 real) with a dead alias local; only the prologue save order differs |
| `func_80011C90` | 628 B | FUNCTIONAL; 59 lines (28 real) |
| `func_80037CD8` | 648 B | FUNCTIONAL; best device-free 33 lines |

## `func_8001F3C8`: nothing to do
`diff.py` says `MATCH` once `ninja` has rebuilt the ELF (a stale ELF showed 4 lines). `docs/hard/hard-m7-devsweep2.md:215` still lists it FUNCTIONAL
and `docs/hard/hard-m7-farmhits26.md:36` lists `func_80037CD8` as "already MATCHING"; the first is stale, the second is wrong (see below).

## `func_8001C95C` (`src/main/game_80017618.c`): a MATCH through a device; lead for a ruling

**2026-10-28 (r2 of m7-d1lane1):** the single-function block (D1 amendment, seventeenth) was measured, not adopted: it matched only with a scalar extern for the array object `Cd_result` (UB, refused). `Cd_supervise` (was `func_8001C95C`) stays FUNCTIONAL-NM in `game_80017618.c`; figures in `docs/hard/hard-m7-d1lane1.md`.
Baseline 18 lines, 340 vs 336 B. The HEAD form also matches with `-fno-expensive-optimizations` (`docs/hard.md:275-330`,
`docs/hard/hard-m7-swfix19.md:97`), which is a compiler-flag question. **Lead:** two externs for one object through `__asm__` labels,

```c
extern u8 D_80098A98x[8] __asm__("Cd_result");
extern u8 D_80098A98y[8] __asm__("Cd_result");
...
Cd_control_b_retry(1, NULL, D_80098A98x);
Cd_control_b_retry(0x11, NULL, D_80098A98y);
```

gives `diff: MATCH` (336 B). It is a device (two names for one object so that cc1 does not share the address), not ruled in `docs/lane-rules.md`, so it
was not committed. If the orchestrator rules it allowed, the conversion is those four lines.

## `func_800394AC` (`src/main/game_80037534.c`, 316 B)
| variant | lines (score) |
|---|---|
| HEAD form | 66-69 (5170) |
| the `Vec16` externs as `__asm__` alias labels | 53 (3615) |
| plus alias externs for the `Camera_shot_pitch_enabled` store and `D_800A39E4` | 48 (3420) |

What stays: gcc keeps the `Camera_shot_pitch_enabled` address in a saved register where the target recomputes it; the first copy and its address setup are
hoisted; the copy temps pair differently; the order of `li 0x96`, `D_800A39B4`, `sb zero`, `lw Camera_yaw` and the `D_800A3961` store differs. Prior
rows: `docs/hard-ptrorder.md:193-194`, `docs/hard/hard-m7-card-t9zx.md:9`. No device-free form came near; the 48-line form needs three alias devices.

## `func_80039630` (`src/main/game_80037534.c`, 440 B)
HEAD form 89 lines (score 5370). Hoisting the loads into locals gives the identical 89 lines. Differences: the `Camera_shot_pitch_enabled` address sits in `t0`;
the copies are hoisted with other base registers and a different v0/v1 pairing; the loads of `D_800A3964`/`D_800A396C` come before the `0x40` store;
`cam_dist` lands in `a3` instead of `a2`; the tail load/`subu` order differs. The target addresses are in literal form, which only alias devices
(see `func_8001C95C`) would give. Prior rows: `docs/hard-ptrorder.md:676-682`.

## `func_80037CD8` (`src/main/game_80037534.c`, 648 B)
The committed form carries two devices (`pad[8]` and `roff`); with both it is 8 lines (score 40), a reference only.

| variant (devices removed) | lines |
|---|---|
| literal-address form | 41 (644 vs 648 B) |
| symbol form `D_8015C006/8 + n*12` | 33 (score 886) |
| mixed symbol/literal | 41 |

What stays in the symbol form: frame 0x18 against the target's 0x20; the `rec*12` registers swapped (a0/v1); the target's later IDX accesses are
unhoisted literal form where ours hoists `D_8015C008` into `t3`. Not MATCHING; stays FUNCTIONAL with its devices.

## `func_8002FA38` (`src/main/game_8002D004.c`, 444 B)
| variant | result |
|---|---|
| committed form | 28 lines, 448 vs 444 B (score 679) |
| separate payload pointer `w += 4` | 55 lines, 472 B |
| `n = *tbl++`, `e` in the for-init | 15 lines (score 306) |
| separate `tbl++` statement | 15 lines (score 306) |
| `n = tbl[-1]` after `tbl++` | 13 lines, 440 B (wrong size) |
| call before `n`/`tbl++` | 24 lines, 436 B |
| `e` at the declaration, no for-init | 28 lines |
| `u32 n` | 17 lines |
| `cls` call before `tbl++` | 15 lines |

The 15-line form (`s32 n = tbl[0]; tbl++; ...; for (e = (EntryRec *)tbl, i = 0; ...)`, the declarations first because cc1 is C89) is the same size
as the target; only the prologue schedule differs. Target: `sw s1; move s1,a0; sw s0; move s0,a1; sw s2; move s2,a2; sw ra; sw s3; lbu a0,1(s1);
lw s3,0(s0); jal; addiu s0,s0,4`. Ours: `sw ra; sw s3; sw s2; lw s3,0(s0); addiu s0,s0,4; lbu a0; jal; move s2,a2`. Prior rows:
`docs/hard/hard-m7-lane6.md:336`, `docs/hard/hard-m7-farmperm4.md:35`.

Farm permuter (`tools/permute_farm.py func_8002FA38 --time 30m`): the first job (`sihqx2dq`) vanished from the farm without a result, so it was
submitted once more (`sjlebgjk`, aramis-farm, 1800 s, 101,855 iterations); best permuter score 40 (from 306), whose only change is a dead alias
copy `u8 *r = rec;` used for every `rec` access. Applied by hand it is 12 lines in `--nonmatching` (8 are the `j`/`lui` artifacts, 4 real): the
prologue saves `s2` before `s1` where the target saves `s1` first (`sw s1; move s1,a0; ...; sw s2; move s2,a2`). Moving the `n = tbl[0]` load
after the alias gives the same. The alias copy of a parameter is a pad local (device) and still not a MATCH, so nothing was committed.

## `func_80011C90` (`src/main/game.c`, 628 B)
Not retried beyond the prior rows (`docs/hard.md:582-585` best 14 lines; `docs/hard/hard-m7-mainmid1.md:35`); the current NON_MATCHING form is 59 lines
(28 real), 620 vs 628 B, and uses five saved registers where the target uses three. Causes seen again: the target reads `Frame_vsync_count` and
`D_80098934` by `lui`/`lw` at each use (literal address, never hoisted) while an `[]` extern is hoisted into a saved register, and a
scalar extern is gp-relative at `-G32` (the target's `D_80097864` is the gp-relative one); the scratchpad base registers are built after
`Game_system_init`; `li a0,1` for `VSync` sits before the count clear; and the `break 1,0` of the debug flag has no device-free C form (an
`__asm__ volatile("break 1")` would be one). A `-G0` cut for this function is a gate-D1 decision (the user's), as for `func_80013FB8`: it would
make `D_80097864` and `Frame_vsync_count` non-gp, which the target shows only for the latter.
