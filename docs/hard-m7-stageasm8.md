# hard.md continued: m7-stageasm8

(`docs/hard.md` keeps later sections in `docs/hard-*.md` to stay under the 512 KB cap of `tools/check_hygiene.py`.)

## m7-stageasm8 (st0e `INCLUDE_ASM` functions, smallest first; mml-coder, r1)

Each function got the 45 min box toward a device-free MATCH; the ones that did not match landed FUNCTIONAL (`#ifdef NON_MATCHING`,
`INCLUDE_ASM` kept in the `#else`) with a passing functest. Figures: best device-free form, differing lines (`tools/diff.py`),
bytes against the expected symbol size.

| Function (unit) | State | Figure | What differs |
|---|---|---|---|
| `func_8010E8A0` (st0e/text_80109094) | FUNCTIONAL | masked form 376 B vs 372 B, 36 lines off | demoted to FUNCTIONAL in m7-stageasm27 r3 (unmasked variable shift is UB; masked form 376 B); see `hard-m7-stageasm27.md` |
| `func_80104624` (st0e/text_8010148C) | MATCH | 724 B, 0 lines | the already-C st1d `func_8010A570` form carries over (st1d `func_8010F180` is not an identical copy: `f44 = 0x80`) |
| `func_80102104` (st0e/text_8010148C) | FUNCTIONAL | 216 vs 208 B, 20 lines off | `func_801021D4` is called with only a0 in the asm (the C passes one argument: equivalent) |
| `func_8010E2D4` (st0e/text_80109094) | FUNCTIONAL | 264 vs 248 B, 64 lines off | frame 0x38 vs 0x20 (a frame-size difference the device-free form does not reach); same asm as st14 `func_80105D28`; a per-function compiler-flag change would be a D1 question, not tried |
| `func_80104F10` (st0e/text_8010148C) | FUNCTIONAL | 400 vs 400 B, 20 lines off, score 535 | no device-free form closer than this found in the box |
| `func_801081AC` (st0e/text_8010148C) | FUNCTIONAL | 276 vs 300 B, 34 lines off, score 1295 | no device-free form closer than this found in the box |
| `func_8010DC00` (st0e/text_80109094) | FUNCTIONAL | 540 vs 520 B, 74 lines off, score 3048 | cc1 hoists both table-row addresses; the target keeps only `idx*0x14` in `fp`; cc1 spills `kind` where the target keeps it in `s7` |
| `func_8010714C` (st0e/text_8010148C) | FUNCTIONAL | 716 vs 772 B, 95 lines off, score 4992 | frame 0x38 vs 0x58: the target has a 40-byte dead frame local with three dead halfword stores (`sh v0,0x18/0x1A/0x1C($sp)`), a device; earlier dead-SVECTOR form (`docs/hard-m7-sweep100.md`) was 59 lines off but 740 B and a device. No sibling copy is C (st05, st14, st1a are all ASM) |
| `func_8010402C`, `func_801040F4`, `func_80103CDC` | skipped | | overlap guard: identical copies are in lane4's st1d list (m7-stageasm7); lane4's form carries over later |
| `func_8010DF54` (864 B), `func_8010E424` (920 B) | not reached (time) | | `func_8010DF54`: 41 lines off in `docs/hard-ptrorder.md` (`i`/`obj` in `s6`/`s5` swapped); `func_8010E424`: twins in st11/st14/st09 (`docs/hard-m7-farmhits24.md`) |
