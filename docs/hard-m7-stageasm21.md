# hard.md continued: m7-stageasm21

(`docs/hard.md` keeps later sections in `docs/hard-*.md` to stay under the 512 KB cap of `tools/check_hygiene.py`.)

## m7-stageasm21 (lane3, r1): st1e, st04, then st05 `INCLUDE_ASM` functions, smallest first

Each function: 45 min box for a device-free MATCH; a near miss (8 lines or fewer) gets one 30 min farm permuter run. "Lines" is
`tools/diff.py FUNC --unit U --nonmatching` (reloc-notation `i` lines included in the count).

| Function (unit) | Size | State | Figure | Note |
|---|---|---|---|---|
| `func_80100D84` (st1e/text) | 220 | FUNCTIONAL + functest | 204 B vs 220 B, 36 lines, score 577 | the `*(s8 *)PS1_P(u8, x) &= ~2` view is needed to get `-3` into a register, but the pointer and the constant land in swapped registers (a0/v1). Three dead halfword stores to the frame (x 0, y -200, z 0) are in the target: a local `StgPos pos` brings the diff to 29 lines (score 153, only the a0/v1 swap left), but that is the D5 device, so not MATCHING |
| `func_80102FD8` (st1e/text_80102AFC) | 512 | FUNCTIONAL + functest | unguarded C: with the `&obj->f28` view 512 B vs 512 B, 12 lines (all symbol-name-only), code byte-equivalent; the extentlint-clean view `(u8 *)obj + 0x28` /* PS1-layout */ gives 524 B vs 512 B, 62 lines (s6/s7 swap and a spilled h, register allocation only) | not MATCHING only because the asm loads `list[row-1][3]` at row 0 (a dead value, the loop ends): `list[-1][3]` is an out-of-bounds read (UB). The landed form guards it with `if (row > 0)` (FUNCTIONAL, INCLUDE_ASM kept in `#else`); the functest models the asm and the callee's POLY_FT4 and OT-link stores (14 model-only controls, each differs on 3+ cases). |
