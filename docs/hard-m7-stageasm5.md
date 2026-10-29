# m7-stageasm5 r1: st14 `INCLUDE_ASM` give-ups (lane 4, 2026-10-28)

The st14 give-ups, smallest first. Lines off = `tools/diff.py` differing lines; size = our object vs the expected symbol size.

| Function | Unit | Size (ours / expected) | Lines off | Result |
|---|---|---|---|---|
| `func_8010A948` | `text_80108290` | 196 / 200 | 16 | FUNCTIONAL (`st14_func_8010A948`, 3,024 checks, kills the +5 step and the missing bit-15 clear). The target holds `-0x8000` in a register (`li a0,-0x8000` + `or`) and loads `+0x64`, `+0x65`, `+0x66` (twice) before the state store; every spelling of the constant (`\| -0x8000`, `\|= ~0x7FFF`, `\|= (s16)0x8000`) folds to `ori 0x8000`. Only a local holding the constant reaches the `li` (15 lines), a scheduling device. Family of 6 colour-fade steps (25-26 lines before) |
