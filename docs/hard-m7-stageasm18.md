# hard.md continued: m7-stageasm18

(`docs/hard.md` keeps later sections in `docs/hard-*.md` to stay under the 512 KB cap of `tools/check_hygiene.py`.)

## m7-stageasm18 (lane3, r1): st13 `INCLUDE_ASM` functions, smallest first, and FUNCTIONALs without a functest

Each function: 45 min box for a device-free MATCH; a near miss (8 lines or fewer) got one 30 min farm permuter run. "Lines" is
`tools/diff.py FUNC --unit U --nonmatching` (reloc-notation `i` lines included in the count).

| Function (unit) | Size | State | Figure | Note |
|---|---|---|---|---|
| `func_8010E244` (st13/text_80104F90) | 200 | FUNCTIONAL + functest | 196 B vs 200 B, 15 lines (score 715) | colour-fade family. The target loads 0x64, 0x65, 0x66, 0x66 (0x66 twice) before the first `sh` to `f15E` and builds 0x8000 as `li a0,-0x8000` + `or` (`rec->f15E = (s16)rec->f15E \| (s16)0x8000;` now gets the `li` + `or`); the load order differs, the clamp tail matches. Variants: `\|= 0x8000` before the increment 27 lines; `\|= -0x8000` and `\|= ~0x7FFF` 27 lines; increment first with `(u8)b->f2 + 1` 18 lines. Earlier figures: `docs/hard-m7-families2.md`, `docs/hard.md` |
| `func_8010E30C` (st13/text_80104F90) | 236 | FUNCTIONAL + functest | 232 B vs 236 B, 15 lines (score 225) | colour-fade family, same form as E244 behind the turn step (`f56` read after the call, `state = 0` when `fA7 == -1`). Only the load order differs: the target loads +0x64, +0x65, +0x66, +0x66 before the ands, the C hoists the second +0x66 load. Variants: A 18 lines; B 13 lines (score 400) but not device-free. Copies: st09 func_8010C8BC, st0e func_801040F4, st14 func_8010AA10 (FUNCTIONAL there) |
| `func_8010DEF4` (st13/text_80104F90) | 340 | FUNCTIONAL + functest | 340 B vs 340 B, 15 lines (score 225) | colour-fade family (state 2 fade, `fA7 == -1` exit). Same form as E244 behind the `fA6 == 0` callee call; only the load order differs: the target loads +0x64, +0x65, +0x66, +0x66 before the ands and `addiu a1,a1,1`, cc1 loads +0x66 first. Tried: load-order variants 605 and 400 lines-score (worse); swapping the tail if/else (`f03 != 2` first) helped the branch layout. Earlier figures: `docs/hard-m7-families3.md` |
| `func_8010D928` + `func_8010D9F8` (st13/text_80104F90) | 208 + 60 | `D928` FUNCTIONAL + functest; `D9F8` stays `INCLUDE_ASM` | 264 B vs 208 B, 23 lines (score 1640) | The splat split cut one function in two: `D9F8` (60 B) is the tail of `D928`'s code (its first word is the delay slot of `D928`'s `jal func_80031BEC` at 0x8010D9F4) and `func_80106A9C` calls it 16 times, so it cannot be C. The C folds the tail in as the path of every record except the fast one (state 2, word +8 & 0xFFFF00 = 0x60000), which gets the counter at +0xCB (limit 0xB4, clear path); the size gap is that folded tail. No MATCH possible (the callers jump into the tail), so the C is the best device-free form. st0e's `func_8010D9F8` is an unrelated function of the same name. |
