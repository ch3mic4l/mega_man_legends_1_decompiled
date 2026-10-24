# Hard functions of m7-lane4h (lane 4, r1, 2026-10-24)

Main's plain `INCLUDE_ASM` functions tried after lane4g's, each with a 30-minute box, and the two devices of the lane4g review taken back (Addendum 1).

## Taken back after the lane4g review (no-device ruling)
- `func_80012988` (`game.c`, 212 B): back to `INCLUDE_ASM`. The unused `u32 pad[2]` forced the 8-byte frame; the original stores nothing to it. Without it: 5 lines, 204 B against 212, score 215.
- `func_8003B4BC` (`game_80037534.c`, 132 B): back to `INCLUDE_ASM`. Natural forms tried (`+`, `&a[i]`, `<< 2` and `* 4` byte offsets, `row[rec >> 4]` 3 lines, a local for the loaded word, `D_800BD3B8[(grp << 7) + (rec >> 4)]` 11 to 18 lines): best 1 line off, score 10 (the order of two operands of the address `addu`).
- `func_8003B540` (116 B): back to FUNCTIONAL (its test `src/pc/functest/func_8003B540.c`); the plain form is 5 lines off.
