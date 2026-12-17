# m7-swfix24: main FUNCTIONAL -> MATCHING, and what stays FUNCTIONAL (swfix lane, r1)

Figures are in-place measurements unless marked otherwise. In place means the `#ifdef NON_MATCHING` guard dropped, the body swapped,
`ninja`, `tools/diff.py FUNC` against the linked ELF, then the source restored. The range base is the master merge `11f676b1`.

## Done this task (each in its commit, the figure at its definition)

MATCHING (was FUNCTIONAL); functests kept, their headers say MATCHING:
- `Hud_row_take` (`game_800485E4.c`, 200 B), 30 lines before (docs/hard.md, m7-card-t9zn). The HUD block `Hud_work` gets a row view: `Hud`
  is now a union of its six `HudRec`s and six `HudRow`s (the field layout `Hud_row_take` and `func_8005D844` write: mode +0, bytes +0xC /
  +0xD, the word +0x10, halfwords +0x18 / +0x1A, the object address +0x20). Each store is `Hud_work[0].row[i + 2].field`, so cc1
  strength-reduces `(i + 2) * 0x24` into one running offset from 0x48, as the asm does, and keeps the symbol's `%hi` / `%lo` addressing.
  The word +0x10 goes through `Hud_row_words[i * 9 + 4]` (`extern s32 Hud_row_words[]`, the row words `func_8005D7C0` clears through the
  same symbol): the asm addresses that one store from `Hud_row_words`, not from the loop's offset. Figures:
  - The row as a cast of the symbol, `((HudRow *)Hud_work)[i + 2]`: 39 lines (cc1 holds the base in a register).
  - The word as `.row[i + 2].w10` (or `.row[2 + i]`): 25 lines, 184 against 200 B.
  - The rows through an asm-label alias of `Hud_work` (a probe only): the loop's registers matched, which pointed at the array type.
- `Actor_texture_select_cells` (`game_8002D004.c`, 204 B), 30 lines before. Each value's quotient and remainder in locals (`row = x / 6; col = x % 6;`),
  scaled in their own statements (`row *= 0x33; col *= 0x2A;`) and joined as `row << 8 | col`. The old FUNCTIONAL comment blamed the
  a2 / a3 temporaries on extra call arguments; they are plain temporaries of the remainder and the multiply-high word. Figures:
  - `(x / 6) * 0x3300 | (x % 6) * 0x2A` (the old form): 30 lines; the operands of `|` swapped: 33 (score 688).
  - With q / r locals, `q * 0x3300 | r * 0x2A`: 9; `q *= 0x33` alone, `q << 8 | r * 0x2A`: 7; `r * 0x2A | q << 8`: 2.
  - Both scalings as statements, `(q << 8) + r`: 2 (score 400); `q << 8 | r`: MATCH.

## Improved, still FUNCTIONAL

- `Actor_texture_apply_uv_offset` (`game_8002D004.c`, 348 B), 78 -> 3 lines (score 2,820 -> 15), committed (`d1b0eaf7`) (**RESOLVED, MATCHING since m7-swfix25**: the permuter's reuse of `hdr` below, under the user's ruling of 2026-10-24; docs/hard/hard-m7-swfix25.md). Both loops as plain
  `for` loops over `i` and `j` with the word index written out at each access, `pa[i * 0x11 + j * 8 + 3] = sa[i * 0x11 + j * 8 + 3] + offset`
  (and `i * 0x15 + j * 0xA` for B), the copies' address computed before the loops, no `if (n != 0)` around them. cc1 then keeps the inner
  index in a register and shifts it per access, as the asm does. The committed form translates each array with `PS1_P` at the access
  (same PS1 code, 3 lines), so the PC side still dereferences nothing for a count of 0. Left: the header word is loaded into a2 in the
  asm, v0 here. Figures:
  - The old form (a `base` giv, `w` stepped by 8): 78 lines; with `w = i * 0x11` in the inner `for`: 57; with `base` as a second `for`
    variable: 66.
  - The records typed (`RA { G3 g[2]; u32 tail; }`, the groups' words as fields): 71.
  - The header read twice in the n1 / n2 expressions, n1 / n2 as `s32`, the header declared after `aw`, a `u32 *b` view, the first `i = 0`
    outside the `for`, the statements and declarations in other orders, `hdr >>= 8` before n2: all 3 lines. n1 / n2 as `u8`: 36 lines;
    n2 written out at each use (no local): 33; n2 computed before n1: 6; the copies' pointer set before `pa`: 9.

- `func_80017B24` (`game_80017618.c`, 268 B), 61 -> 21 lines in place (score 2,915 -> 295; 18 by `diff.py --nonmatching`), committed
  (`957f48d9`). The scratchpad buffer byte is re-read for each of the three colour stores, as the asm does (each byte store may alias it),
  then read once into `buf` for the two `addPrim` links. The old comment's "12 lines" was stale. Left: the asm's 0x18-byte frame (this
  leaf needs none) and the swapped registers of `buf` and the 0xFF000000 mask (a2 / a3). An unused `s32 pad[2]` gives a frame and 11 lines
  (a probe, not applied: a frame imitated with an unused local is not source); `buf` as `u32` or `s32`, read after `db`, or both in an
  inner block: 21; the buffer pointer read at each `addPrim`: 57.

## Tried, still FUNCTIONAL (figures for the next attempt)

- `func_8002D320` (`game_8002D004.c`, 228 B), 44 -> 37 lines (score 2,025 -> 570). The loops as `for (i = 0; i < na; i += 3)` with
  `oa[i] = ia[i] + arg2` give the asm's loop shape and its 0x10 frame. The best: `tab` as a `u32 *` and each word written as
  `tab[di * 5 + 5]`, `tab[si * 5 + 6]`, ... (`di` / `si` the two halves of arg1), which gives the asm's row addresses (`(idx * 0x14) + tab`).
  Left: the counts word's and the loop pointers' registers (the asm loops on the first output pointer itself, on a copy of the input).
  Figures: the loops over byte-offset rows: 40 lines (score 900); with `di` / `si` locals: 39 (score 610); `na *= 3` as statements: 34
  (score 1,130, 228 B) and with the word index 32 (score 810, 224 B); a `counts` local, `i + 0`, `s32 i`: 37; the indices written out
  without `di` / `si`: 38; the records typed (a 0x14 `Key` with the counts at +0x14, or a `Key` array from `tab + 1`): 40 to 42.
- `func_8002C8CC` (`game_8002C794.c`, 324 B): 24 lines (score 1,003) with the count as the plain scalar `Shadow_queue_count` (the FUNCTIONAL body
  reads it through the asm-label view `Shadow_queue_count_view`, declared only inside the earlier `NON_MATCHING` block, so the body can't be built
  in place as it is). Left: the asm keeps `n` in s2 and `n * 12` in s1 across the probe call; here they are swapped. The queue records as
  `Shadow_queue[n].f0 / .f2 / ...`: 28 lines (score 1,023); the byte offset `off` dropped: 40; `off` as `u32` or declared first: 24.
- `Stage_effect_pickup_test` (`game_80043F34.c`, 296 B): 10 lines in place (score 610) in its committed form, which holds a `row16` codegen local
  assigned inside the call argument. The three tables as typed 2-D externs (`u16 Pickup_reach[][4]`, `u16 Pickup_amounts[][8]`, ...): 39 lines,
  312 against 296 B; the same through casts: 43.
- `func_80035724` (`game_8003545C.c`, 452 B): 17 lines in place (score 1,000), 432 against 452 B. cc1 cross-jumps the two `side` arms'
  common tail, which the asm keeps whole. `slot` computed through an `s16 *`, or set before the third position copy: 17; `slot += 0x4FA`
  with the halfword through `slot`: 17, 436 B.
- `func_80062028` (`game_8005ECE0.c`, 240 B), 60 -> 64 lines (score 3,495 -> 2,760): the digit sprite's tag stored as one word,
  `PSX_TAG_WORD(p) = (4 << PSX_TAG_LEN_SHIFT) | PSX_LINK(p + 5)` (the asm stores it without reading the old tag, which `catPrim` +
  `setlen` do). Left: cc1 hoists the four primitive constants out of the loop and needs s0 for them; the asm loads them in the loop body.
- `func_8003EEC0` (`game_8003BE40.c`): 1 line in place (score 200). The asm sets up `func_8003F224`'s arguments a1 = 2 before a0 = s0.
  Tried, all 1 line: no `!= 0`, an assignment in the condition, `1 + 1`, a function-pointer cast, a copy of `arg0`; a local `s16`
  prototype does not build.
- `Moji_start_slot_message` (`game_800485E4.c`): 11 lines (score 63), the s2 / s3 swap of `slot` and the hoisted 0x40000 left by m7-swfix23.
  `D_80098A58 = D_80098A58 | ...`: 22 lines; `Moji_work + slot`: 11; the declarations swapped: 11.
- `func_80042094` (`game_8003BE40.c`): 27 lines in place (score 752), 184 against 192 B, frame 0x20 against 0x28. The asm keeps the held
  buttons (+0x11C) in s1 across the calls. Two `if`s: 40 lines; a `turn` local: 27.
- `func_8002CB18` (`game_8002C794.c`): 12 lines (score 695), the +6 load and mask before the +8 load in the asm. No `w` local: 31 lines;
  hi / lo locals before `w`: 41; `s16 v`: 34; mask locals in several orders: 12.

Not tried, with the reason:
- `func_80039A60` (`game_80037534.c`): its jump table sits at 4 mod 8 of the file's `.rodata` (docs/rodata.md), so it can't match yet.
- `func_8001B33C`, `func_80012BC4`, `Moji_cmd_EC_swap_answers`, `Moji_cmd_87_wait_color`, `func_8005B5D8`, `func_8001E4C4`, `Stage_choice_set`,
  `func_8001782C`, `func_80025874`: worked through in m7-swfix18..23 and farmperm3 / 4 (their hard docs); no new lead.
- `game_80031618.c`'s functions: the file's `-G` question is a decision gate, not this lane's.

## Permuter runs

- `func_8002CB18`: farm job `mwokvvsw` (20 min, 8 cores, 198k iterations) from the 12-line form, with the `__asm__` view replaced by a
  plain `[]` extern for the import (the file restored right after). Best permuter score 320, through devices only: the shift count 14
  parked in a local, a temporary reused for a second value, a `char` truncation of `v & 0xFFF` (a different value), or the count's
  store moved into the loop (a different function). The honest part of those hits, `(v & 0xF000) >> 6` computed into a local before
  the +6 store: 12 lines, unchanged; `(v >> 6) & 0x3C0`: 15.
- `Actor_texture_apply_uv_offset`: farm job `my5io3zx` from the 3-line form (15 min, 8 cores, 29,705 iterations): **score 0**, and the same change in
  the committed body is a MATCH in place. The one change: `hdr`, dead once `n1` / `n2` are taken from it, is the inner loop counter of
  both loops in place of `j` (`for (hdr = 0; hdr < 2; hdr++)`, `pa[i * 0x11 + hdr * 8 + 3]`), so the header word and the counter share a
  register (the asm's a2). Not applied: a variable reused for a second value is not covered by the rulings, and this doc counts it as a
  device in `func_8002CB18`'s hits; it waits for the orchestrator's ruling (m7-swfix24 report, questions).

## Lessons

- **Scale in statements.** A quotient or a remainder scaled inside the call's argument expression (`q * 0x3300 | r * 0x2A`) schedules
  differently from one scaled in its own statement (`q *= 0x33; r *= 0x2A;`). `Actor_texture_select_cells` matched only with both scalings as
  statements.
- **Index loops: write the index at each access.** `pa[i * 0x11 + j * 8 + 3]` keeps the word index the asm shifts per access, where a
  stepped `w` local or a pointer is strength-reduced to pointer increments (`Actor_texture_apply_uv_offset`, 78 -> 3; `func_8002D320` takes the asm's
  `for` shape the same way).
- **Re-read what the asm re-reads.** A byte the asm loads again after each byte store (it may alias them) is written as the expression
  at each use, not cached in a local (`func_80017B24`, 61 -> 21).
- **A row view as a union member, not a cast.** `Hud_work[0].row[i + 2]` keeps absolute `%hi` / `%lo` addressing with a running offset;
  `((HudRow *)Hud_work)[i + 2]` puts the base in a register (`Hud_row_take`).
- **An unexplained 0x10 frame in a leaf** came with the plain `for` loop form in `func_8002D320` (the do-while form has no frame); it is
  a sign that the loop's form is right, not something to imitate with an unused local.
