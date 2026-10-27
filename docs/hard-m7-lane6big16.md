# m7-lane6big16 (lane 6, r1, 2026-10-27): main's FUNCTIONAL functions, largest first

(Continues `docs/hard-m7-lane6.md`.) Main's FUNCTIONAL functions with no row in `docs/hard-m7-lane6*.md`, `docs/hard-m7-mainfn1.md` or
a devsweep log, and not changed on another branch, largest first. Figures are `tools/diff.py FUNC --nonmatching` on `lane6` from
`6f89e15e` (master `aa9eb323`).

| Function | Size | Lines (before -> after) | State |
|---|---|---|---|
| `func_80013FB8` | 988 B | 68 -> 36 (984 B) | FUNCTIONAL, improved: one `POLY_FT4 *` stepped by `p++` (the asm's one base register; a second `g` pointer stepped by `+0x28` added a register), and the strip's code byte stored between `y1` and `y2` as the asm does. **Not matchable at `-G32`:** the 36 lines left all come from `D_80098934`. The asm reads it by an absolute `lui`/`lw` before each of the five `AddPrim`s; cc1 keeps the `[]` extern's address in `s6`, which takes one more saved register (`s8`, frame `ra` at 0x3C against 0x38, 4 B short) and renames `s6`/`s7`. This is the `-G32` extern gap of `func_8005ACA8` (`docs/hard-m7-lane6.md`). No permuter run: the gap is structural, not scheduling |
| `Stage_idx_debris` | 804 B | 7 -> 0 (MATCHING) | **MATCHED.** Two changes to the old FUNCTIONAL form: the angle is `i * step_a` (`i * step_b`) in the loop body instead of a separate angle variable that the loop adds the step to. cc1's strength reduction then places the angle register's clearing after the loop's entry test, as the original does (the docs/hard.md row found that placement out of reach). And the shift counts go through `PS1_SHIFT_COUNT(bits - 1)` inline: no `& 31` andi on the PS1, defined on the host; with an `sh` local the registers differ, 10 lines, score 75. Device-free; the functest is kept. |
