# m7-retry19b: small main FUNCTIONALs, register and scheduling misses

Lane 6, task m7-retry19b r1, base `068f4bd96`. The pools were small main FUNCTIONALs that miss on register
allocation or scheduling (Pool A), and four functions whose old match needed a carry temp across a store (Pool B;
refused 11-02, so the temp is dropped). Hard rows were read before each function, and no logged form was repeated.
Scores come from `tools/diff.py --nonmatching` (0 = byte-identical).

## Now MATCHING

| Function | Form | Note |
| --- | --- | --- |
| `func_8005EBE4` (`game_800485E4.c`, Pool B) | plain copy, carry temps dropped | no functest existed |
| `func_8005DC10` (`game_800485E4.c`, Pool B) | typed reads through a 12-byte row struct (`Map_stage_rows[row].word`), stores in the asm's order (`3`, `arg0`, `row`, word), `D_80098004` a scalar, carry temp dropped (r2; replaces r1's byte-offset cast read and moved word store) | functest removed (the MATCHING rule); it passed against this C first, 31392 checks |

## Retried, still FUNCTIONAL

| Function | Size | Best honest form | Score | Why it misses |
| --- | ---: | --- | ---: | --- |
| `func_80062CF0` (`game_8006259C.c`, Pool B) | 872 B | committed form, no carry temp | 5 lines / 265 | The target keeps the loaded value in its own register across the store it then feeds. Only the carry temp across that store reproduces this, and 11-02 refuses it. |
| `func_8003D6DC` (`game_8003BE40.c`) | 248 B | committed form | 2 lines / 10 | Matches only with `if (held & w) { Actor_anim_request(rec, 0xD, 0, 0); } else { Actor_anim_request(rec, 0xD, 0, 0); }`. That is D12 identical arms on a condition with no side effect, refused by `docs/compiler.md` (D12). |
| `func_80015DB4` (`game_800155A4.c`, -G0) | 300 B | committed tail (byte offset start, 2-D `[byte][0xFFF]` end) | 18 / 300 | The target forms the start as `offset + base` (`addu t1,a1,a0`) and the end as `offset + base + 0x3FFC`. Ours swaps the operands and adds 0x3FFC to the base first. New variants this round: pure 2-D at both ends 18/300; `(byte << 14) + (u8 *)D` start with a byte `+0x3FFC` end 18/300; offset-first start with the 2-D end 18/300; offset-first start inline 37/1190 (316 B). Earlier: swfix18 (12 variants), solsw67/96, mainninth1, mainretry3, mainrule1, a 172k-iteration permuter run. |
| `func_800176A4` (`game_80017618.c`) | 56 B | committed form | 18 / 930 (80 vs 56 B) | The target walks `a0`/`a1` directly with no strength-reduced copies. Farm permuter (job 8g19ujas, 30 min, 388,649 iterations): best 165, not 0, and that output adds a dead `if (w2)` guard and `d = s`, which changes the copy. Explicit, aggregate, struct, post-increment and loop forms were already exhausted (mainretry2/3, farmperm4, solsw8/23/39/55/95), and the whole-block load-before-store order must stay for overlaps. |
| `func_8001CC7C` (`game_80017618.c`) | 228 B | hand form | 33 / 1318 (232 vs 228 B) | Farm permuter (job 8g19qk3f, 30 min, 112,734 iterations): best 570, not 0, reached only with a zero temp and a `do {} while (new_var)` wrapper around a call, a refused device. |
| `func_800316BC` (`game_80031618.c`) | 120 B | committed form | 26 / 1440 (124 vs 120 B) | Farm permuter (job 8g19jaiw, 30 min, 377,533 iterations): best 580, not 0, reached by hoisting `Pool_classC0_in_use` into a local before the loop, a plain read hoisted with no call between (device, 11-04). The in-branch reload of `Pool_classC0_in_use` and the slot-pointer copy remain. |
| `func_80035724` (`game_8003545C.c`) | 452 B | committed form | 17 / 1000 (432 vs 452 B) | Farm permuter (job 8g19l9ga, 30 min, 62,063 iterations): best 490, not 0, reached by giving `Nearobj_slot_take` a `volatile long long` return type and keeping the unused `pad[4]`; neither is honest. The arm-tail cross-jump (20 B short) remains. |

## Surveyed, not retried (forms exhausted in the logged history, no new ruling)

| Function | Score | Logged miss | Where logged |
| --- | ---: | --- | --- |
| `func_8001E4C4` | 6 / 38 | s1/s2 swap | farmperm4, mainold1 |
| `func_8001782C` | 7 / 65 | register choice | farmperm4, mainold1 |
| `func_800177CC` | 2 / 105 (24 vs 20 B) | extra `move v0,a0` from the `do {} while (end != p++)` form | mainretry2/3, mainold1 |
| `Moji_start_slot_message` | 22 / 118 | s2/s3 swap | mainold1, solsw series |
| `Bearing_step_toward_angle` | 9 / 110 | result in `a3` in the target, `v1` here | farmperm4 |
| `func_800176DC` | 28 / 1150 (116 vs 88 B) | the same eight-word load and store scheduling; named-block and aggregate forms are exhausted | mainretry3, solsw8/23/39/55/95 |
| `func_80017B24` | 24 / 310 (260 vs 268 B) | 0x18 frame gap and buffer/mask register swap; the sibling-frame forms were measured | mainretry1, mainrule1, solsw8/39/55 |
| `func_80042094` | 29 / 762 (184 vs 192 B) | held-value store placement; the permuter's 1-line form stores the wrong held input | mainninth1, mainretry3, solsw32/50 |

## Skipped (another lane changes the file)

The `decomp` branch changes `actor_anim.c`, `game_8002D004.c` and `game_800426F8.c` against master, so
`Moji_cmd_87_wait_color`, `func_8002DDA0` (Pool B) and `Stage_effect_pickup_test` were not touched.

## Left at the time box

The eight functions in "Surveyed, not retried" got no new attempt this round. They stay FUNCTIONAL as they were: no new
form or ruling applies to them.
