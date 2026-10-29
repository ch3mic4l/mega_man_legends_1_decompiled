# hard.md continued: m7-stageasm21

(`docs/hard.md` keeps later sections in `docs/hard-*.md` to stay under the 512 KB cap of `tools/check_hygiene.py`.)

## m7-stageasm21 (lane3, r1): st1e, st04, then st05 `INCLUDE_ASM` functions, smallest first

Each function: 45 min box for a device-free MATCH; a near miss (8 lines or fewer) gets one 30 min farm permuter run. "Lines" is
`tools/diff.py FUNC --unit U --nonmatching` (reloc-notation `i` lines included in the count).

| Function (unit) | Size | State | Figure | Note |
|---|---|---|---|---|
| `func_80100D84` (st1e/text) | 220 | FUNCTIONAL + functest | 204 B vs 220 B, 36 lines, score 577 | the `*(s8 *)PS1_P(u8, x) &= ~2` view is needed to get `-3` into a register, but the pointer and the constant land in swapped registers (a0/v1). Three dead halfword stores to the frame (x 0, y -200, z 0) are in the target: a local `StgPos pos` brings the diff to 29 lines (score 153, only the a0/v1 swap left), but that is the D5 device, so not MATCHING |
| `func_80102FD8` (st1e/text_80102AFC) | 512 | FUNCTIONAL + functest | unguarded C: with the `&obj->f28` view 512 B vs 512 B, 12 lines (all symbol-name-only), code byte-equivalent; the extentlint-clean view `(u8 *)obj + 0x28` /* PS1-layout */ gives 524 B vs 512 B, 62 lines (s6/s7 swap and a spilled h, register allocation only) | not MATCHING only because the asm loads `list[row-1][3]` at row 0 (a dead value, the loop ends): `list[-1][3]` is an out-of-bounds read (UB). The landed form guards it with `if (row > 0)` (FUNCTIONAL, INCLUDE_ASM kept in `#else`); the functest models the asm and the callee's POLY_FT4 and OT-link stores (14 model-only controls, each differs on 3+ cases). |
| `func_80106C5C` (st04/text_801061D8) | 552 | FUNCTIONAL + functest | 556 B vs 552 B, 24 lines, score 670 | best device-free form: abs as `dx < 0 ? -(...) : dx`, init through `(u8 *)arg0 + 0x384` /* PS1-layout */ (scores 2822 > 2255 > 670 by those two shapes; an index local `k` 830 and inline bounds 1360 were worse). 4 B longer than the target, which breaks the overlay packing, so not MATCHING. Prior rows `docs/hard-m7-sw29.md:31`, `docs/hard-m7-smallasm2.md:32`. The functest models the asm with the four callees as recording doubles (22 model-only controls, each differs on 3+ cases). |
