# m7-mainfm2: main FUNCTIONAL functions retried under the FAKEMATCH tier (lane6, 2026-11-19)

Brief: `.team/m7-mainfm2-r1-task.md` (orchestrator). Pool: ten main functions triaged `codegen` in functriage3. Seven rows were measured
again from the closest recorded body (`tools/diff.py FUNC --nonmatching --by-name`): `func_8004FF14`, `func_80050400`, `func_80050C2C`,
`Moji_cmd_CE_name_entry`, `func_8004AC8C`, `func_800441CC` and `Cd_supervise`, each against its recorded blocker with the device classes
the FAKEMATCH tier allows (`docs/lane-rules.md`: F1 `do { S; } while (0)`, reload-block, `volatile`, carry-temp, ...) and the 2026-11-18
rulings (a)-(d). Not measured: `func_80019210` (not attempted, read only), `func_8004441C` (skipped on the prior trials of
`docs/hard-m7-retry42m.md`) and `Title_menu_tabs_draw` (MATCHING on BASE, excluded). Figures are lines / score (and built / target bytes
when they differ). No function reached byte identity; no FAKEMATCH or MATCHING promotion.

| function | before | after | measured tries (this task) | blocker / lever |
|---|---|---|---|---|
| `func_8004FF14` (724 B) | 4 lines (70) | 4 (70) | F1 `do { t = dx*dz; } while (0)` (165, frame grows to 0x28); F1 around `den = dx*dx` (165) and after `t` (165); `volatile s32 t` (711); F1 around `den += dx*dx` with the sum's terms swapped (200); the one-sum `den` (85), with F1 around `t` (381), with F1 around the sum (170); an empty `do { } while (0)` after the switch (70, unchanged) | cc1 schedules `dx*dx` before `dx*dz` (the target the other way round); F1 adds a frame slot instead of a block boundary. No allowed device orders two independent `mult`s. |
| `func_80050400` (1,032 B) | 5 lines (685), 1,016 / 1,032 B | 5 (685) | the third test's `ABS(e[2])` as a ternary per sign (1,769), with the arms inverted (1,519); De Morgan form (685); the x move as two `if`s with `goto` (685); x move written out in both statements (F2 duplicate arms: 2,045); operands swapped (713); `!(>=)` forms (685); move/test inverted around the z move (956); `volatile s16 e[3]` (16,790); `volatile` on the S+0xFF reads (950, 1,150); farm permuter `nsdlnykg` (base 600, nothing better) | cc1 cross-jumps the third `ABS(e[0]) < ABS(e[2])` test's positive arm into the negative arm's `bnez`, where the target keeps `beqz` + `j` (the first test keeps it in both). No allowed device blocks the cross-jump. |
| `func_80050C2C` (2,256 B) | 470 (10 register lines) | 470 | x/y/z compare operands swapped (515); the z compare as its own `if` (470); `!(a && b && c)` (470); reload-block `do { } while (0)` around the `q` computation or before the `q` tests (970 each) | `a0`/`a1` swapped in case 3's loop (entry pointer and the hit's z). Also, even a match is not a FAKEMATCH: the body reads `rec` by raw byte offsets (13 sites), a form issue, not an allowed device class. |
| `Moji_cmd_CE_name_entry` (1,316 B) | 47 lines (1,473), 1,320 / 1,316 B | **41 (833), 1,308 / 1,316 B, committed** | ruling (d): the buttons read as the `MojiSlot` +0xB8/+0xBA union word `pad.w` (833, committed); plus the edge tests on that word (1,703); `ret = 0` moved to the join (33 lines, 1,280, size equal; the target forms `ret` there and fills the branch's delay slot with it); F1 around that `ret = 0` (31 lines, 1,080, 1,312 B); stores before the loads (1,280); F1 around the two loads (1,200); `volatile s32 ret` (1,895) | register choice all through (`a0`/`a1`, `v0`/`v1`): the target loads `cur` (`lbu +0x71`) before the pad word and keeps the init loop's counter test against the known-zero flag register. |
| `func_8004AC8C` (508 B) | 17 lines (560), 488 / 508 B | 17 (560) | the negate arms' last two statements as `spd->vX = -x` (560), `-(s16)x` (560), `(s16)-x` (560), `0 - x` (560), F1 `do { x = -x; } while (0)` (560) | cc1 cross-jumps each negate arm's `negu; sh` tail into the plain arm's `negu; L: sh`, the target only the `sh` (each arm keeps its `negu` in the jump's delay slot); five `negu` short. No source form changed the output. |
| `func_800441CC` (592 B) | 37 lines (1,295), 576 / 592 B | 37 (1,295) | F1 around the `D_800B5338 \|= 0x10000000` (1,295) and around the masked add (1,295); a `volatile` word for the first `\|=` (1,560) | `D_800B5338`'s address CSE'd across the first `\|=` (the target forms it twice) and the product registers; F1 does not split the CSE. |
| `Cd_supervise` (336 B) | 18 lines (780), 340 / 336 B | 18 (780) | F1 around the first, the second and both `Cd_control_b_retry` calls, around the `D_80098AB8` copy, and combinations (780 each) | `D_80098A98`'s address CSE'd into `s0` across the two calls; the target recomputes it (`docs/hard.md`: matches only under `-fno-expensive-optimizations`, a D1 question already closed). |
| `func_80019210` (692 B) | 17 lines (100) | not attempted | none: read only (no allowed-form comparison, no figure, no exclusion code) | not established here: this task measured nothing for it, so it claims no blocker (corrected by m7-castread1 after the mainfm2 review, finding 1) |
| `func_8004441C` (1,296 B) | 105 lines (1,300), 1,308 / 1,296 B | skipped | none: `docs/hard-m7-retry42m.md` (2026-11-19) already measured the F1 block around the kind-2 counter update (1,300 -> 5,535) and a farm permuter run | far from a match; no new device to try |
| `Title_menu_tabs_draw` (was `func_8001456C`) | - | excluded `not-functional` | - | MATCHING on BASE since `32f162db7` (m7-retry34c, 2026-11-18); `src/main/game_80014394.c` has no `NON_MATCHING` or `INCLUDE_ASM` left |

## Farm permuter

`func_80050400`, from the committed FUNCTIONAL body: farm job `nsdlnykg` (`tools/permute_farm.py --where nfs`, 8 cores, 1,800 s, 22,440
iterations, 1,460 compile errors): base score 600, nothing scored better; no output kept. The cross-jump stays.

## Questions

None. No new device class is proposed: the blockers left are register choice, cross-jumping and address CSE, which none of the
allowed style devices moves.
