# m7-swfix27: the request bytes as scalars, func_80019C20 MATCHING, and what stays FUNCTIONAL (swfix lane, r1)

Figures are in-place measurements unless marked otherwise. In place means the `#ifdef NON_MATCHING` guard dropped, the body swapped,
`ninja`, `tools/diff.py FUNC` against the linked ELF, then the source restored. The range base is the master merge `bd15f84e`.

## Done this task (each in its commit)

- **`Stage_request_stage` / `Stage_request_entry` are `u8` scalars** (were `s8 []`; the orchestrator's go-ahead, swfix26 question b). Every read of
  them is an `lbu`, so the type is `u8`; the stores are `sb` either way. `include/stgreq_ids.h` and st05's own declarations became
  scalars, the `[0]` uses lost the subscript and the `(u8)` / `(u8 *)` views at the reads went. **Not every declaration can be a
  scalar:** the three `-G32` main units that use the bytes (`game_8001F23C.c`, `game_80064060.c`, `game_envelope.c`) turn a scalar
  extern `$gp`-relative, and the bytes lie outside the gp window: the link fails (`R_MIPS_GPREL16` truncated against `Stage_request_stage`).
  Those units no longer include the header and declare the bytes `u8 []` themselves, with the reason in a comment. `make check`
  byte-identical.
- The findings that the retype exposed in the functions it touched (formlint over 76 functions: 41 PLAIN MATCHES, 6 NEEDED;
  extentlint 1), one commit per unit, all byte-identical: st02 `func_80101CC0` (the player's flag byte as `PL_WORK` `f00`, was
  `D_800B51B0[0]`); st05 `func_801028D0`; st06 `func_80101AF4` (the descriptor word `fA4` read once into a local); st08
  `func_80100724`; st0b `func_80101070`, `func_8011285C`, `func_801186E8`; st0d `func_80104C9C`; st13 `func_801150F4`; st17
  `func_80117A40`, `func_8011896C`, `func_80119838`; st19 `func_80112D00`; st1a `func_80102590`, `func_80103B34`, `func_80106F38`; st1b
  `func_801022D4`, `func_8010C3EC`; st1d `func_80111C1C`; st1e `func_8010033C`. Casts that change no value and full-width locals; the
  three `u8` locals that stay (st19 `lo170` / `lo171`, st0b `stage`) are commented: a full-width local is 1 differing line, same size,
  score 200. (A first formlint run stopped on stale overlay ELFs in five functions and hid half of the findings; the second run, after a
  full `ninja`, found them.)
- **`func_80019C20` MATCHING** (`game_80017618.c`, 248 B; was FUNCTIONAL, 12 lines with probe scalars in m7-swfix26). With the real
  scalars the `||` chain is 6 lines (an a1/a2 swap of `need` and `id`, which no declaration order or type moved: seven variants, all 6).
  The match is the table test as an if / else-if, `need = 1` in each:
  `if (table == 0 || (id = ...) == 0xFFFF) need = 1; else if (PS1_P_LOW(u16, table = Music_area_sequence_tables[Game_stage])[...] != id) need = 1;`.
  The current stage's table word goes into the dead `table` (NEEDED, commented: a separate read is 16 differing lines, 244 -> 248 B);
  formlint's `u16 id` -> `u32` PLAIN MATCH applied. `PS1_P_LOW`: the original has no null test of the stage's table. Functest kept,
  header MATCHING, PASS (6026 checks). **A ruling to confirm:** the dead-variable reuse is the same kind as the loop-counter reuse
  of 2026-10-24 (one variable, the same meaning: a `Music_area_sequence_tables` table word), but not literally a loop counter.

## Still FUNCTIONAL (figures)

- `func_8002D320` (`game_8002D004.c`, 228 B). **New lead: an inlined helper.** The original has a 0x10-byte frame and saves
  nothing; the FUNCTIONAL C has no frame. One `static inline` helper for the two identical loops (`blend_list(out, in, n, add)`) brings
  the 0x10 frame back (cc1 2.x leaves the inlined function's frame), but not the order: the original loads the count word and computes
  both counts before the source record's address, the helper forms load the four list words first. Figures: the helper with pointer
  walks, 55 lines (220 against 228 B, in either statement order, with `u32` address parameters, or with the `for` steps in the header);
  the helper with indexed `out[i]` / `in[i]`, 42 lines (232 B, score 1260); `*out++` steps, 59; a typed 0x14-byte record view, 51
  (an explicit `+0x14`); two 8-byte list-pair struct copies, 60 / 54 (the copies go through memory). The farm permuter from the indexed helper form
  (job `nkj3bk8i`, 30 min, 8 cores, big-box, 286,147 iterations) got from 1260 to 440 at best, and only by reading `tab` before it
  is assigned (UB), so nothing was applied.
- `func_8001E968` (`game_8001DDE4.c`, 384 B), 20 lines in every honest form (the asm keeps `d` in s0 and the result in s1, here the
  other way round). This task's forms, all 20 (score 108): a `static inline` helper for the live marking (shared by both branches), one
  for the fill from the spawn block, both; the locals declared in the other order; `act = 0` as a statement before the switch;
  `default: return 0`; the slot table stored from `p` (before or after `act = p`). The class 0xE0 copy folded into the shared fill is
  57 lines. The only score-0 form stays the m7-swfix26 permuter's nested `do { } while (0)`.
- `func_800598C8` (`game_800485E4.c`, 636 B), 32 lines. Two causes, both measured in its diff: (1) the original reads
  `Start_choice_index` (a byte of the answer word, inside the gp window) with `lui`/`lbu` per access, while the unsized `[]` (needed at `-G32`)
  keeps its address in a register (`addiu a1, %lo(Start_choice_index)`); (2) the data word +0x44 lives in s3 in the original, the slot in s0
  here. (1) is the `-G` question again (a scalar is `$gp`-relative at `-G32`), a decision gate, not this lane's. Tried this task: the
  shared answer tail as an inlined helper (duplicated, 700 / 724 B), the answers as `if / else if / else` with the screen-effect code
  goto-free (87 / 89 lines, the block order changes), the goto-free screen-effect code alone (36).
- `func_8001B33C` (`game_80017618.c`, 168 B), 9 lines: the scheduler (the loop increments are duplicated into the call's delay slot
  in the original); the farm permuter's match needs a `do { } while (0)` (m7-farmperm4). Not retried beyond reading the asm.

## The pool, measured (`tools/diff.py --nonmatching`, 2026-10-25)

All 143 main FUNCTIONALs under 1,000 B were diffed. The closest by lines: `func_8005B5D8` 3 (permuter best 200, m7-swfix26),
`func_800177CC` 4 and `func_800175FC` 4 / `func_800175D8` 6 (next to hand-written asm), `func_800317AC` 5, `Stage_choice_set` 6,
`func_8001E4C4` 6, `Frame_vsync_cb` 7, `func_8001782C` 8, `func_80031824` / `func_8003187C` 8, `func_8001B33C` 9, `Moji_cmd_EC_swap_answers` 10;
all of them have entries in the m7-swfix18..26, farmperm4 or lane4 hard docs with no open lead, and `game_80031618.c`'s functions wait
on that file's `-G` question.

A scan of the target frames against the FUNCTIONAL builds (an inlined helper leaves a frame larger than the saves need) lists, besides
`func_8002D320`: `func_800598C8` (0x38 against 0x30, but its extra space is the s3 save), `func_80063C30` (0x28 against 0x20, 72 lines),
`func_80027678` (0x28 / 0x20, 59), `func_8005CCF4` (0x38 / 0x30, 61), `func_80061C50` (0x8 / none, 94), `StgFx_refill_spray_entries` (0x28 / none,
131). `func_80063C30` tried: its phases 0 and 2 share their start and phases 1 and 3 their opening tests; a `static inline` helper for
each pair (`Req_start(st, pl, phase)`, `Req_held(st, pl)`), alone or both, gives 71 / 72 / 71 lines (684 against 704 B) and no frame
change (the 8 unused bytes of the original's frame stay unexplained). The others not tried this task.

## Lessons

- **A frame with no saves is an inlined function.** cc1 2.x keeps the frame of a `static inline` function it expanded (0x10 bytes
  here, whatever the parameter count); when the original's frame is larger than its saves need and the FUNCTIONAL C has none, look
  for two identical code blocks that one helper could have produced (`func_8002D320`).
- **An inlined helper does not cross-jump.** Two expansions of the same tail stay two copies; a tail the original has once came from
  shared control flow, not from a helper (`func_800598C8`).
- **A scalar extern is `$gp`-relative at `-G32` whatever its address.** Retyping an extern as a scalar works only in the `-G0` units;
  a `-G32` unit that reads a byte outside the gp window keeps an unsized array (the request bytes).
