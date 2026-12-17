# m7-swfix23: main FUNCTIONAL -> MATCHING, and what stays FUNCTIONAL (swfix lane, r1)

Figures are in-place measurements unless marked otherwise. In place means the `#ifdef NON_MATCHING` guard dropped, the body swapped,
`ninja`, `tools/diff.py FUNC` against the linked ELF, then the source restored.

## Done this task (each in its commit, the figure at its definition)

MATCHING (was FUNCTIONAL); functests kept, their headers say MATCHING:
- `Map_draw_visible_models` (`game_800203A8.c`): the `switch` with the default (and `case 0:`) first, as the asm lays it out. cc1 then cross-jumps
  the default's second call into mode 1's, and mode 2's last call into mode 3's. Without `case 0:` the dispatch tree pivots on 2
  (19 lines); with the cases in value order the tails are not shared (35 lines).
- `func_8003D6DC` (`game_8003BE40.c`): one `Actor_anim_request` call per animation arm, so cc1 cross-jumps the shared tail (one `pick` local and
  one call: 25 lines, 216 against 248 B).
- `Island_map_reset` (was `func_8006259C`) and `Island_map_step` (was `func_800625DC`, both `game_8006259C.c`): named in their `[sym]`
  commits, with the names proposed since m7-userpath49.
- `Player_records_update` and `Player_step_input` (`game_8003BE40.c`): the two player records written out, each field reached as
  `((PL_WORK *)D_800B51B0)[i]`, which cc1 addresses absolutely, as the asm does. Through one record pointer, unrolled: 4 lines.
- `func_80048A40` (`game_800485E4.c`): the player's +8..+0xB cleared as one word (a PS1-layout view), and `D_800A395C` declared as an `[]`
  extern so its store is lui-addressed (the scalar is `$gp`-relative at -G32). Four PL_WORK byte stores: 112 against 92 B.
- `func_80065AA8` (`game_80064060.c`): Game_work +0x64 / +0x66 / +0x67 reached as `D_800C1B10 + off` (58 lines with the symbols, 7 with the
  halfword also through D_800C1B10). `PS1_ORDER()` stops the host compiler from reordering two stores to the same bytes; the functest
  caught that.
- `Stage_copy_halfwords` (was `func_8001F798`, `game_8001F23C.c`): every access written as `Stage_halfword_copies[stage].field`. cc1 then reloads the
  source and destination words for every element, as the asm does. Through a `StageCopy *` it keeps the record's address in a register:
  24 lines. Named in its `[sym]` commit.
- `func_8001F3C8` (`game_8001F23C.c`), 46 lines before. Four changes:
  - Game_work's sound entry (+0x6A) through `D_800C1B10.sound_entry`, and its byte +0x7E through a `StepWork *w = &D_800C1B10` pointer (the
    asm keeps the address in s3 for that store).
  - The player's fields through `PL_WORK`, with +0x44E / +0x44F loaded signed (the asm's `lb`).
  - The 0x44F test as an if/else.
  - The `D_800C356C` test written where it is used, not kept in a `skip` local.

  Figures:
  - With the pointer and the symbol: 15 lines.
  - The 0x44F load signed: 14.
  - Both signed: MATCH.
  - Back with the `skip` local: 28 lines.
  - `w` declared after `pl`: 19 lines.

  New fields: `StepWork.b7E` and `PL_WORK.f172` / `f173` / `f44F` (`[sym]` commits).
- `Stage_set_cardon_forest_sound_ids` (`game_8001F23C.c`): a `switch` on the Game_work byte +0x52 (case 0, 1, 2..5, default), as its sibling `func_8001FA94`.
  The if-chain laid the arms out in another order: 18 lines, 172 of 180 B. Both forms match: each arm writing its four stores, or one value
  local stored after the switch. The first, the sibling's form, is applied.
- `func_800179FC` (`game_80017618.c`), 53 lines before. The run table `Fade_palette_runs` is typed as `PalRun {u16 x, y}` and read per field, so
  cc1 rebuilds each entry's address per load: 14 lines (cc1 computed the `lvl < 0x41` test once before the loops). Then the destination
  pointer is declared inside the inner loop, not beside `base`: MATCH, wherever in the loop body it is declared. This was the farm permuter's
  find (job `mtp1px39`, 155k iterations).

Improved, still FUNCTIONAL:
- `Moji_start_slot_message` (`game_800485E4.c`), 31 -> 11 lines. Slot 4 is now written as `Moji_work[4]`'s fields, `(u8)entry` is stored at +0xC2,
  and the entry address is `text +` first. Left: one register swap (slot against the hoisted 0x40000, s3 / s2). The 20-min farm permuter
  run (job `mt4g0s6h`, 188k iterations) reached permuter score 30, but only through two devices: a `do { } while (0)` and an if/else whose
  two arms are the same stores. That is not a source form. Narrower scopes (slot 4's record through a block-local pointer, the entry byte in
  a block, no entry-byte local) all stay at 11 lines.
- `func_80019DE0` (`game_80017618.c`), 39 -> 25 lines. The slot loop counts the byte offset (`i += 8` up to 0x20). Left: the order of the
  0x7F stores; chained or reordered stores don't change it. The 20-min farm permuter run (job `mu7o7dkm`, 168k iterations) reached
  score 130, but only through two devices: 0x7F parked in the loop counter `i`, and an empty `if (D_800821F8) { }`. Not applied.
- `func_8002CB18` (`game_8002C794.c`), 35 -> 12 lines. The queue records are accessed as `Shadow_queue[i].f6 / .f8 / .fA`. Left: the original
  loads +6 before +8. The permuter can't import this file: it rejects the `__asm__` label view of `Shadow_queue_count` (base.c syntax error).
- `Card_free_blocks` (`game_80064060.c`), 17 -> 10 lines (**RESOLVED, MATCHING since m7-swfix25**: the `.sdata` split per unit, docs/hard/hard-m7-swfix25.md). The pattern is copied with `memcpy(pat, D_8009808C, 7)` into a `u32 pat[6]`. With
  that, the 0x60 frame (the entry at 0x10, a 24-byte buffer at 0x38) and the lw/lh/lb block move are the asm's: the block move gcc expands
  for a `strcpy` of a string literal. Left: the asm reaches the pattern's halfword and byte (+4, +6) `$gp`-relative. maspsx, like aspsx, does
  that for symbol + offset only when the symbol is defined in the unit. The original's literals were this file's `.sdata`, but main's
  `.sdata` is one shared segment in the split. **Matching it needs the `.sdata` split per unit (structural work).** The patterns are
  declared `u32[2]` (7 bytes, word-aligned).

## Lessons

- **Write the record access the way the original does.** Reach a table or global record as `T[i].field` or `T[k].field` (or through the
  symbol, `D_800C1B10.field`), not through a cached pointer or a byte view of the symbol plus an offset. cc1 then rebuilds the address at
  each access, as the originals do: this matched Stage_copy_halfwords and Player_records_update/C07C, and closed most of 8005382C, 800179FC and
  8002CB18. A pointer local is right when the asm keeps the address in a saved register (func_8001F3C8's `w`).
- **Declare a pointer in the scope where it is used.** A loop-invariant pointer declared at the top changes what cc1 hoists out of the
  loops (func_800179FC). Try the narrowest scope before scheduling devices.
- **An if-chain on one byte may be a `switch`** (Stage_set_cardon_forest_sound_ids next to func_8001FA94, Map_draw_visible_models with its default first).
- **The signedness of a byte load** (`lb` against `lbu`) shows in the asm. Write the signed read (`*(s8 *)&pl->f44E`, or an `s8` field)
  instead of a cast of the unsigned value.

## The typed-pool lead: `func_8002E7A8` (680 B, `game_8002C794.c`)

Measured with probes (asm-label aliases, `extern R T[] __asm__("D_...")`). These are not honest source; they were used only to find what
the form needs:
- The per-pool macro form (kind in a variable, the clear call, then the counters, then the numbering loop): 159 -> 110 lines (score 5499).
- With the seven pools also typed as record arrays: 32 lines.
- With the eight counters also declared `[]`: **MATCH**.

The honest version needs two things:
1. **Struct work:** retype the pools `Pool_child_effect_records`, `D_8009F108`, `Pool_class40_records`, `Pool_class60_records`, `Pool_class80_records`, `Pool_classC0_records` and `Pool_classE0_records`
   as record arrays across about 8 main files (about 280 uses).
2. **A ruling:** declare the counters `Pool_child_effect_pending`, `Pool_class20_pending`, `Pool_class40_pending`, `Pool_class60_pending`, `Pool_class80_pending_high`, `Pool_classC0_pending`, `Pool_classE0_pending`
   and `Pool_class80_in_use_high` as `[]`. `game_80031618.c` declares them as scalars, so this needs an extension of `config/xdecl_exceptions.yaml`.

`func_80037440` walks the same pools and is the next candidate once they are typed. The file was restored.

## Looked at, not changed

- `func_8001DA8C` (item 2): stays FUNCTIONAL. Its else-if chain is not where it differs. The only remaining gap is the 0x80 mask, which
  matches only when held in a local (m7-swfix22). Every literal form stays at 14 lines.
- `func_8003EEC0`: 1 line in place (score 200). A 20-min farm permuter run (job `mqogmbfi`, 115k iterations) reached best 175, and that
  only moves the call result into a temporary (`tgt = func_80041044(rec); if (tgt == 0) ...`), which still doesn't match.
- `Hud_draw_life_gauge` (824 B): base 114 lines (score 4966). Variants tried:
  - `(s16)x` casts: 112 (score 4315).
  - The `--*(s8 *)(obj + 9) == 0` decrement with a switch default: 108.
  - `case 0: default:`: 102 (score 3315).
  - No default, with `blk = 0` first: 110.
  - An if-chain: 109.

  None applied.
- `func_8005CCF4` (520 B): 61 lines. Too many separate differences: the table address held in a register, an `x` copy, a hoisted
  0x7FFF.
- `func_8001E550`: reads an uninitialised stack word (`a[3]`). By the 2026-10-23 ruling that form stays FUNCTIONAL.
- `func_8001E4C4`: a `for` loop with the steps in the comma list (8 lines), indexed (13), pointer copies (11). The swfix21 form stays the
  best: 6 lines, register numbering.
- `func_8001A968`, `func_8001782C`, `Title_toggle_stage`, `Moji_cmd_EC_swap_answers`, `Moji_cmd_87_wait_color`, `func_8005B5D8`: worked through by
  swfix19-22 (figures there). `Title_toggle_stage`'s gap is the scheduler; the only form that matches uses a `do { } while (0)` device.
- `func_8002196C`: GTE. Its externs are declared only in guarded blocks further down the file; not attempted.
- `func_80017734`: 38 lines in place (120 against 152 B). The asm is not cc1 output: absolute addresses as `lui`/`ori` pairs, only `t`
  registers, an inlined 32-byte block copy, and `ra` saved in a 0x10 frame without a call. Probably hand-written asm (as its callee
  `func_800176DC` may be); no C form is expected to match.
- `func_800664BC`: 72 lines in place (296 against 300 B). Reaching the fields through `((ResetWork *)D_800C1B10)->` in place of the `w`
  pointer gives the same 72.
- `Island_map_marker_draw`: register allocation of the vertex sums, after 45 min and two permuter runs (hard-ptrorder.md); not retried.
- `StgFx_refill_spray_entries`, `func_8003450C`, `func_800238B4`, `Stage_idx_debris`, `func_800316BC` / `func_80031734` (the D1 `-G` boundary),
  `func_800133D8` (D1): skipped; the reasons are in earlier notes and at their definitions.

## Note: `make nonmatching-check`

`make nonmatching-check` fails in its shift fixup: "strictly inside the interval rodata #4 game_8001F23C.c.o(.rodata) ... whose length
changed (its end moves by -0x4)". It fails the same way at the range base `cd05d0d1`, so it predates this task. It is not a required
check; reported.
