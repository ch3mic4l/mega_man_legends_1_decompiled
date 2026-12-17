# m7-hasm1 r1: the game_80017618 block after the FM8-R R4 lift (TAIL-Q2)

Task m7-hasm1 r1 (lane decomp, 2026-12-15). TAIL-Q2 (user 2026-12-15) lifted FM8-R R4 for the block 0x80017618-0x8001785C
and extended [M29] to `Stack_switch_high` and `Stack_restore_high` (a named PS1 macro for the `$sp` move only). This file
logs each of the nine functions: the forms tried, the best figure, and why the rest stays FUNCTIONAL. No asm, no bytes.

Figures are `tools/diff.py --nonmatching --by-name FUNC` in MJS on a scratch copy of the file (`differing lines`, built /
expected bytes). Toolchain: `docs/hard/hard-m7-tailtool1.md` (m7-tailtool1) measured all 160 cells (cc1 x aspsx x -G x
char) for each of the nine FUNCTIONAL bodies: no cell beats the pinned one for any of them, so no per-file toolchain
setting was tried.

| Function | Before | Best now | Result |
|---|---|---|---|
| `Memory_range_is_clear` | 3 lines, 40 / 40 B | MATCH (refused by devicelint D4) | FUNCTIONAL (MATCHING `61b03e7edf`, red; repaired `62312afa6d`; tip gate red, back to FUNCTIONAL under TAIL-Q2b) |
| `Memory_range_zero` | 2 lines, 24 / 20 B | 2 lines, 24 / 20 B | FUNCTIONAL |
| `Memory_range_clear` | 4 lines, 28 / 24 B | 2 lines, 28 / 24 B | FUNCTIONAL |
| `Memory_clear_mask_bits` | 7 lines, 52 / 52 B | 7 lines (permuter score 65 to 55) | FUNCTIONAL |
| `Memory_copy_blocks16` | 18 lines, 80 / 56 B | 18 lines | FUNCTIONAL |
| `func_800176DC` | 28 lines, 116 / 88 B | 28 lines | FUNCTIONAL |
| `Cd_flush_marked_image_pages` | 38 lines | not reachable in C | FUNCTIONAL |
| `Stack_restore_high` | 6 lines, 8 / 24 B | 1 line, 20 / 24 B (refused address form) | FUNCTIONAL; QUESTION |
| `Stack_switch_high` | 20 lines, 8 / 80 B | 31 lines, 124 / 80 B | FUNCTIONAL |

## The loops

- `Memory_range_is_clear`: MATCH. The original keeps -1 in `v0` ahead of the loop, compares each word read into `v1`
  with it and returns `v0` as it stands. A 1,800 s permuter search (MJS 261215-212143-ee37af) found score 0; the bisect
  (MJS 261215-224925-584805, eight forms) kept only what matters: a named -1 local ([M10]) and one local that holds the
  word read and then the result ([M14]). Without the shared local (the plain returns) it is 3 to 4 lines; the shared
  local with a separate read statement is 1 line.
  The MATCHING commit `61b03e7edf` wrote the local as `const s32 cleared = -1`: cc1 then folds -1 into each use and
  the register choice swaps (3 lines, its commit gate MJS 261215-225650-e740ea red). The repair `62312afa6d` makes it a
  plain local again, the bisect's form (commit gate MJS 261215-233559-13d471).
  That commit gate was green (make check byte-identical), but the tip gate (MJS 261215-233659-12900c) was red:
  devicelint D4 (const-local) refuses a -1 local read in two statements, and its two clearing forms (`const`, or the
  constant at each use) both lose the match. TAIL-Q2b (user 2026-12-15 23:39) said a red repair gate puts the function back
  to FUNCTIONAL, so it is FUNCTIONAL again (the earlier body, 3 lines). A `FAKEMATCH(parked-const)` marker on the
  matching body would clear D4; that is left to the orchestrator (see the report's QUESTION).

- `Memory_range_zero`, `Memory_range_clear` (one word store per step, the pointer bumped in the loop branch's delay slot,
  the test on the old pointer). Measured variants: for `Memory_range_zero`, three loop shapes compiled and produced diffs
  in MJS `261215-223131-785618` (`z_base` 2 lines, 24 / 20 B; `z_goto` 2 lines, 24 / 20 B; `z_forbreak` 4 lines, 28 / 20 B);
  for `Memory_range_clear`, all eight loop shapes compiled and produced diffs across MJS `261215-223131-785618` (`c_base`,
  `c_goto`, `c_mid`, `c_return`, `c_pre`) and `261215-224147-05f0d8` (`c_const`, `c_constdo`, `c_constcopy`), covering
  do-while on a post-increment compare, `goto` loop, `for` with `return`, entry in the middle, pre-decrement, a named -1
  local ahead of the loop and a copy of the old pointer. Attempted but unmeasured (rejected at compile with conflicting
  declarations against `include/gamehelpers.h:14`, no diff result): `Memory_range_zero` `z_return`, `z_mid`, `z_pre`,
  `z_whilecmp`, `z_ptrdiff` (MJS `261215-223131-785618`) and `z_copy`, `z_ret` (MJS `261215-224147-05f0d8`). Best measured
  for each: 2 lines, one word long. cc1 never puts the pointer bump in the backward branch's slot; it keeps a separate exit,
  so each body is one instruction longer. The permuter could not be set up for the zero fill (below); its search on the -1
  fill reached score 15 only through an uninitialised local (no honest form).
- `Memory_clear_mask_bits`: four hand forms and a 1,800 s permuter search (score 65 to 55, same 7 lines). The original keeps
  -1 in `v0` and its three loop values in `t0`, `t1`, `a3`, and leaves `v1` unused; cc1's leaf allocation always takes `v1`
  first. Register allocation only, no lever found.
- `Memory_copy_blocks16`, `func_800176DC`: block copies whose four (eight) loaded words sit in `v0`, `v1`, `t0`.. and skip
  the free argument register `a3`; cc1 takes `a3` and schedules the loads and stores differently. Measured variants in MJS
  `261215-223131-785618`: `b_base` (18 lines, 80 / 56 B) and `f_base` (28 lines, 116 / 88 B). Attempted but unmeasured
  (rejected at compile with conflicting declarations, no diff result): `Memory_copy_blocks16` `b_order` and `b_mid`, and
  `func_800176DC` `f_order` (MJS `261215-223131-785618`). The permuter could not be set up for either.
- `Cd_flush_marked_image_pages`: a leaf (its inner copy is inlined, no call) that still builds a 16-byte frame and saves
  `ra` at offset 0, and forms both addresses by `lui`/`ori`. cc1 builds no frame for a leaf and forms a symbol's address
  with `lui`/`addiu`; two forms (the call kept, the copy inlined) only measured the distance. Not reachable in C.

## The two stack functions ([M29] as extended by TAIL-Q2)

- `Stack_restore_high` reloads `$sp` from `Stack_high_saved_sp`. The original forms the variable's address by `lui`/`ori`
  into `a0` (a constant load, not a symbol's `lui`/`addiu`). With the `$sp` load as the macro (`lw $sp, 0(addr)`) the address
  can come from the extern (4 lines: cc1 folds the low half into the load) or from the fixed address (1 line, 20 / 24 B: the
  load-delay slot after the `$sp` load). The fixed address is a game variable reached through a `memmap.h` constant, which
  [M27] refuses; with the extern there is no match. QUESTION in the report.
- `Stack_switch_high` saves `$sp`, moves it to 0x80280800 and then jumps (no frame, no `jal`) into `func_800176DC` to copy
  the old stack. Written as C around a `$sp`-only macro the copy is a call, so cc1 builds a frame and returns through `ra`
  (31 lines, 124 / 80 B). A frameless tail jump has no C form; only a macro that also holds the jump (beyond TAIL-Q2's
  "the `$sp` move only") could match.

## Tool gap

`tools/permute_farm.py` preparation failed for `Memory_range_zero`, `Memory_copy_blocks16` and `func_800176DC` (MJS
261215-210254-db679e, 261215-210307-515b84, 261215-210309-38be1b): the permuter's objdump step cannot read the target's
`R_MIPS_PC16` relocation of a branch to the function's own entry label.
