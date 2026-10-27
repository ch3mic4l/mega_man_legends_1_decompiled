# m7-nearmiss1: the closest hard-logged near-misses with the farm permuter

One conversion, the rest unchanged. Each farm run: `tools/permute_farm.py FUNC --time 30m --cores 8`, 8 cores, result judged with `tools/diff.py`
(the permuter's score ignores spill-slot offsets).

| Function | Unit | Size | Before | Farm run (30 min) | Result |
|---|---|---|---|---|---|
| `func_80030058` | `main/game_8002D004` | 248 B | 8 lines (swfix20 lead) | not needed | MATCHING by hand (halfword offset parameters, the `s16` prototype in `stgmove.h` and st04); renamed `Offset_rotate_y` |
| `func_8003EEC0` | `main/game_8003BE40` | 712 B | 1 line in place, score 200 (swfix22/23/24/25) | 161k iterations, best score 175 | same 175 as swfix23's 20-minute run; the best output is 18 lines in `tools/diff.py` (score 285): no match, stays FUNCTIONAL |
| `func_8005A634` | `main/game_800485E4` | 548 B | 3 lines (FUNCTIONAL; the `goto`s are needed, swfix22) | 210k iterations, best score 15 | the score-15 output put into the unit: 16 lines (score 80), worse than the committed 3; no match |
| `func_801109A4` | `st1d/text_801108AC` | 1,216 B | FUNCTIONAL, the stage-watch family | 61k iterations, best score 2,725 | far from a match; stays FUNCTIONAL |
| `func_8003B540` | `main/game_80037534` | 116 B | 5 lines; only match `(u32 *)row - -(rec >> 4)` | not meaningful (the base scored 0) | needs the address-add device the no-device ruling rejects (lane4g/4h); stays FUNCTIONAL |
| `func_8003B4BC` | `main/game_80037534` | 132 B | 1 line, score 10 | not run | same device as `func_8003B540` (lane4b/4g/4h, 129k permuter iterations); stays `INCLUDE_ASM` |
| `func_8010695C` | `st0c/text_80105868` | 1,328 B | 6 lines (`hard-m7-families14.md`) | not run (time box) | only the existing score-5 permuter result, which reads an unset local (UB); not counted |
| `func_80115270` | `st0b/text_8010A110` | 520 B | `INCLUDE_ASM` | not run (time box) | no C draft in the tree yet |

Left out as needing a device, UB or a gate: `func_80064A7C`, `func_801067CC`, `func_8010E248`, `func_80107D40`, `func_80117B0C`, `func_80119B78`, `func_80031F84`
(device or UB); `func_800318D8`, `func_80031930` (match only at `-G0`, gate D1), `func_800317AC`, `func_8010D3E4`, `func_8010D400`, `func_80012A5C`,
`func_800123FC` (`-G` or splat changes).
