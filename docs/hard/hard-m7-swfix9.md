# hard.md continued: m7-swfix9

(`docs/hard.md` is at the 512 KB limit of `tools/check_hygiene.py`; this section continues it, as `docs/hard/hard-m7-swfix8.md` does.)

## m7-swfix9 (swfix lane, r1): main's next easiest functions

Converted (MATCHING, 13 functions): the ground-class halfword setters `func_8001FB54`, `func_8001FB8C`, `func_8001FCA4`, `func_8001FD3C`, `func_8001FD90`, `func_8001FDE4` (`game_8001F23C.c`, a `switch` on the Game_work byte at +0x52;
`func_8001FD3C`/`func_8001FD90` need the first halfword as an `if`/`else` with two stores: the ternary kept the byte in a register for the second test), `func_80033500` (`actor_anim.c`), `Debug_toggle_trap_flag` and `func_8001319C` (`game.c`), `func_800424D4` and `func_80042528`
(`game_8003BE40.c`), `Effect_radial_check_gate` (`game_80047318.c`) and, after the eleventh D1 amendment (the `-G32` block `game_8001DD88.c`, `docs/compiler.md`), `Load_copy_halfword`.

What made the matches: the setters want a `switch` (a range-test chain with a negative test first: `c >= 0 && c < 6` folds to one `sltiu`); `func_8001319C` wants two pointer variables (`p`, `q`) for the thread-slot address and `i = 0` in each `for` initialiser
(the original builds the constant in a register per loop); `Effect_radial_check_gate` needs the shared `return 0` after the set-up path written as a `goto zero` (two adjacent `return 1` / `return 0` fold into an `sltu`).

The ones that stay `INCLUDE_ASM`:

- **`func_8001DD88`** (`game_8001DD88.c`, `-G32`, 56 B: the next two bytes of the byte stream whose PS1 address `Load_stream_cursor` holds go to `Load_halfword_buf_lo` (low byte) and `Load_halfword_buf_hi`, the stream address moves on by 2, the halfword is returned): best **6 differing lines, score 475**.
  The target loads the stream address with `lui v0; lw v0,%lo(Load_stream_cursor)(v0)` and stores it back with `lui at; sw v0,%lo(at)`, two separate `%hi` computations; every spelling (unsized array, a 9-word array, a struct, `volatile`, the statements reordered, `*stream++`) keeps one `lui` in `a0` for the load and
  the store. A 12-minute permuter run (about 700 iterations) found 65 only with `Load_stream_cursor[1] = ...` for the store (a different address, `+4`): the hint that the original reaches the store through another symbol expression than the load.
  Not found without changing the address.
- **`func_8003354C`** (`actor_anim.c`, 76 B, clears the 13-entry colour table at +0x388 of an actor record): matched at the first try with a typed record (`func_80033500`'s twin) and **not converted**: it is declared `void func_8003354C(void)` in `include/ovl/st1d_decls.h` and in six overlay sources
  (st0e, st1d, st09, st13, st14, ...), whose callers pass whatever `a0` holds; a definition with a record parameter would make those calls read an undefined argument in the PC build. A shared prototype change (all of them, in overlays that are the swarm's or other lanes') is not this lane's.
- **`func_80045FE4`**, **`func_80046008`** (`game_80043F34.c`, 36 B each, `return func_8002FE74(rec[1])`): best **2 differing lines, score 260**: the original copies the result to `v1` (`move v1,v0`) after the call, in the epilogue; `s32`, `u32`, `u8`, `s16`, an `s32` temporary and a `(u8)` cast give `v0` only (or an `andi`, score 200 with `u8`).
- Not attempted: the functions of `game_8002D004.c`, `game_80037534.c`, `game_800485E4.c` (other lanes), `func_80017668` (loads `$sp`), and the `$gp` functions of the `-G0` file `game_80017618.c` (`func_8001997C`, `func_800177F8`, `Music_set_stage13_sequence`, `Music_set_stage1B_sequence`: not retried).
