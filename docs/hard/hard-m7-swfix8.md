# hard.md continued: m7-swfix8

(`docs/hard.md` is at the 512 KB limit of `tools/check_hygiene.py`; this section continues it, as `docs/hard/hard-m7-swfix7.md` does.)

## m7-swfix8 (swfix lane, r1): main's easiest functions

Converted (MATCHING, 12 functions): `func_8001F20C`, `func_80040B34`, the family `func_8003F498` / `func_8003F4E8` / `func_8003F538` / `func_8003F588`,
`StgFx_init_growing_model`, and the five state handlers of `game_envelope.c` (`func_8006890C` and its copy `func_80068A24`, `func_80068998`, `func_80068AB0`,
`func_80068B3C`). Most of the first 40 of `tools/next.py --segment main` were already tried by m7-lane4m2 (`docs/claims.md`: "register choice", "gp halfword",
"sp load", "lui/addu operand order", "store order"); the ones below stay `INCLUDE_ASM`.

- **`func_8001997C`** (`game_80017618.c`, 40 B, a halfword set to 0x108, or 0x29 when the byte `D_800C1B63` is 1): **3 differing lines, score 15**, the value
  register: the target keeps it in `v0` (the register that held the constant 1 for the compare), every spelling gives `a0` (`s16`/`s32` temporary,
  if/else, ternary, a returned `s32`: 215). 8-minute permuter run, 9,000 iterations: nothing better than the start. Same blocker as the matched sibling
  `func_800199F8` (where the target does use `a0`) and the FUNCTIONAL `func_8001FB24` in `game_8001F23C.c` (value in `a0` where the original uses `v0`).
- **`func_800177F8`** (`game_80017618.c`, 40 B, tests the words from `first` up to and including `last`: -1 as soon as one is not -1, else 0): best **5 differing
  lines, size 44 B against 40, score 315** (`res = -1` as a variable that is also the result, `for (;;)` with the equality test: the loop has an extra
  `move`; the `do { if (res != *p) return res; } while (last != p++)` form gives 325, the plain `return -1` form 220 with `v0`/`v1` swapped and the
  `li` in the branch delay slot instead of before the loop). 15-minute permuter run, 43,000 iterations: best score 115, but that form returns the loaded word (`res = *p`) instead of -1, which is not the same function; nothing equivalent below 315
- **`func_8001DDC0`** (`game_80017618.c`, 36 B, two bytes copied from `arg0` to `Load_halfword_buf_lo` / `Load_halfword_buf_hi`, then `return Load_halfword_buf_lo` as a halfword): the C
  `s16 func_8001DDC0(u8 *arg0) { *(u8 *)&Load_halfword_buf_lo = arg0[0]; Load_halfword_buf_hi = arg0[1]; return Load_halfword_buf_lo; }` (`Load_halfword_buf_lo` an `s16`, `Load_halfword_buf_hi` a `u8`)
  **matches at -G32 and -G64** (`tools/diff.py func_8001DDC0 -G 32`: MATCH; the globals are addressed through `$gp`), but `game_80017618.c` is a `-G0`
  file, so in it the function cannot match. It needs a cut-out file or block at -G32 (decision gate D1): a **question for the user**, not done.
- **`func_80017668`** (24 B): loads `$sp` from the word at 0x80098B68 (`lw $sp,0($a0)`). Not attempted: m7-lane4m2 left it as the "sp load" and C has no way to write the stack pointer.
- Not attempted (in files that are other lanes' this round): `func_8003ACF4`, `func_8003786C`, `func_80037C14` (`game_80037534.c`), `func_8002F998`,
  `func_8002D4B8`, `func_8002DD68`, `func_8002D2DC` (`game_8002D004.c`), `func_8005753C`, `func_8005D844`, `func_80057DB8` (`game_800485E4.c`).
- Not attempted for lack of the 12-function cap: the `game_8001F23C.c` ground-class halfword setters `func_8001FB54`, `func_8001FB8C`, `func_8001FCA4`
  (three-way `lb` range tests, `$gp` stores), the 84 B `func_8001FD3C` / `func_8001FD90` / `func_8001FDE4`, `func_80033500` / `func_8003354C` (m7-lane4m2: store order).

What made the matches: the `game_envelope.c` handlers needed (1) an `s32` temporary for the flag clears (`b0 &= ~2` on the byte folds to `andi 0xFD`; the
original keeps -3 in a register for two clears), and (2) a separate pointer variable for the first sub-record (one shared `sub` pointer puts all three
in `a0`; the original has the first in `v1`), for the handlers that touch `+0x24` once the temporary form is not needed, an expression without a variable.
`func_8003F498` and its three copies, and `StgFx_init_growing_model` (compute the chained word before the byte stores), matched at the first or second try.
