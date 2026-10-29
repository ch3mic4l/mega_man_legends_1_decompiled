# m7-stageasm5 r1: st14 `INCLUDE_ASM` give-ups (lane 4, 2026-10-28)

The st14 give-ups, smallest first. Lines off = `tools/diff.py` differing lines; size = our object vs the expected symbol size.

| Function | Unit | Size (ours / expected) | Lines off | Result |
|---|---|---|---|---|
| `func_8010A948` | `text_80108290` | 196 / 200 | 16 | FUNCTIONAL (`st14_func_8010A948`, 3,024 checks, kills the +5 step and the missing bit-15 clear). The target holds `-0x8000` in a register (`li a0,-0x8000` + `or`) and loads `+0x64`, `+0x65`, `+0x66` (twice) before the state store; every spelling of the constant (`\| -0x8000`, `\|= ~0x7FFF`, `\|= (s16)0x8000`) folds to `ori 0x8000`. Only a local holding the constant reaches the `li` (15 lines), a scheduling device. Family of 6 colour-fade steps (25-26 lines before) |
| `func_8010AA10` | `text_80108290` | 232 / 236 | 11 | FUNCTIONAL (`st14_func_8010AA10`, 3,032 checks, kills the 0x7FF mask and the pre-call read of `f56`; 18 model-only controls differ on 3+ cases each). Same colour fade as `func_8010A948` after a turn call. The target loads `+0x64`, `+0x65`, `+0x66` and `+0x66` again before the state store, and re-reads `f56` after the call (`turn` held in a local on the PC side so the order is defined). cc1 hoists the `c[2]++` load; the best spelling (`(s16)f15E \| (s16)0x8000`, normal OR order) reproduces the `li -0x8000`, the remaining 11 lines are the load/register order of the first byte block. The pointer-triple form scored 14-16 lines |
