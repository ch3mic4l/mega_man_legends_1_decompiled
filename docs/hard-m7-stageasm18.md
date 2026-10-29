# hard.md continued: m7-stageasm18

(`docs/hard.md` keeps later sections in `docs/hard-*.md` to stay under the 512 KB cap of `tools/check_hygiene.py`.)

## m7-stageasm18 (lane3, r1): st13 `INCLUDE_ASM` functions, smallest first, and FUNCTIONALs without a functest

Each function: 45 min box for a device-free MATCH; a near miss (8 lines or fewer) got one 30 min farm permuter run. "Lines" is
`tools/diff.py FUNC --unit U --nonmatching` (reloc-notation `i` lines included in the count).

| Function (unit) | Size | State | Figure | Note |
|---|---|---|---|---|
| `func_8010E244` (st13/text_80104F90) | 200 | FUNCTIONAL + functest | 196 B vs 200 B, 16 lines (score 1145) | colour-fade family. The target loads 0x64, 0x65, 0x66, 0x66 (0x66 twice) before the first `sh` to `f15E` and builds 0x8000 as `li a0,-0x8000` + `or` (cc1 emits `ori`); register and load order differ, the clamp tail matches. Variants: `\|= 0x8000` before the increment 27 lines; `\|= -0x8000` and `\|= ~0x7FFF` 27 lines; increment first with `(u8)b->f2 + 1` 18 lines. Earlier figures: `docs/hard-m7-families2.md`, `docs/hard.md` |
