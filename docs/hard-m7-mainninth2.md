# m7-mainninth2: main FUNCTIONALs that stay FUNCTIONAL (lane 4, r1)

Figures are in-place measurements (`#ifdef NON_MATCHING` body compiled, `ninja`, `tools/diff.py FUNC --nonmatching`, then the source restored). Size cells
are the `function size: built N bytes, expected M bytes` line of `tools/diff.py`, checked against the expected object's symbol sizes (692 and 724 B).
`func_80017C30` (612 B) became MATCHING this round (`6aaa8a1c9`) and has no row. Under `--nonmatching` every FUNCTIONAL of the unit is built in a scratch
object, so branch targets shift uniformly and symbol-vs-literal `i` lines are noise: the `r` (register) lines are the figure that counts.

| Function (unit) | Size built / expected | Best figure now | Variants tried this round | Why it stays FUNCTIONAL |
|---|---|---|---|---|
| `func_80019210` (`game_80017618.c`) | 692 / 692 B | 13 register-differing lines (39 lines under `--nonmatching`, score 220); a 37-minute permuter run reached 90 | lower band stored as `y2`, `x3`, `y3` separately (matches the target's stores); load reordering; `buf_or_edge` order; `disp_buf` as `u32` (39), `u8` (40), `s8` (69), a row pointer (86); inline `PS1_P(ShadeDB, D_80098934[0])` per addPrim (96, 732 B) | the display buffer pointer and the ring offset swap registers; the only forms that moved the swap parked a constant or a tail assignment in a local (a scheduling device) |
| `func_80040818` (`game_8003BE40.c`) | 760 / 724 B | 125 lines, score 4169 (a form without the `floor`/`chk` locals: 107 lines, 756 B, same register assignment) | the 107-line form above; all 120 declaration orders of `y`, `cur`, `dir`, `turn`, `dist` (every one 107 lines: the order does not move cc1); `floor` and `chk` as separate locals (125) | cc1 keeps `rec`, `y` and `turn` in `s0`..`s2`/`s3` with a different assignment (target: `rec` in `s1`, `y` and the first probe's floor in `s0`, `turn` in `s2`; frame 0x38 against our 0x40); it also hoists the scratchpad `lh` ahead of the `lw 0x78` reload and reassociates `floor - 0x30 - X` into `floor - (X + 0x30)`; no device-free form moved either |
