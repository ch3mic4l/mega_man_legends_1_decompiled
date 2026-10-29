# hard.md continued: m7-stageasm21

(`docs/hard.md` keeps later sections in `docs/hard-*.md` to stay under the 512 KB cap of `tools/check_hygiene.py`.)

## m7-stageasm21 (lane3, r1): st1e, st04, then st05 `INCLUDE_ASM` functions, smallest first

Each function: 45 min box for a device-free MATCH; a near miss (8 lines or fewer) gets one 30 min farm permuter run. "Lines" is
`tools/diff.py FUNC --unit U --nonmatching` (reloc-notation `i` lines included in the count).

| Function (unit) | Size | State | Figure | Note |
|---|---|---|---|---|
| `func_80100D84` (st1e/text) | 220 | FUNCTIONAL + functest | 204 B vs 220 B, 36 lines, score 577 | the `*(s8 *)PS1_P(u8, x) &= ~2` view is needed to get `-3` into a register, but the pointer and the constant land in swapped registers (a0/v1). Three dead halfword stores to the frame (x 0, y -200, z 0) are in the target: a local `StgPos pos` brings the diff to 29 lines (score 153, only the a0/v1 swap left), but that is the D5 device, so not MATCHING |
