# hard.md continued: m7-retry3a

## m7-retry3a r1 (lane6, 2026-11-03): main FUNCTIONAL retries under the 11-01/11-02 rulings

Part 1 fixed `func_8001FCE4` (value local as `s32`) and `func_8001A63C` (octave shifts as `PS1_SLLV`/`PS1_SRAV`).
Part 2 went closest first over main's `#ifdef NON_MATCHING` blocks outside the farmhits, decomp, lane3, lane4 and
swfix files (excluded files: `game_8002D004.c`, `game_80037534.c`, `game_8003BE40.c`, `game_800485E4.c`,
`game_8006259C.c`). Figures are `tools/diff.py --nonmatching` (lines, score) on a fresh ELF; no permuter run was
needed: each miss below is a form question or a known regalloc residual, not a near match.

- **`func_8001B33C`**: FUNCTIONAL again (m7-names16-r1fix2, option B). The only matching form walks one sequence
  pointer 8 bytes a slot: whether it starts as `D_80098AFC` (mode read as `seq[-2]`, before that array) or as
  `(u8 *)D_80098AFA + 2` (r1fix), it steps from +4 to +0x24 of the slot table at `Sound_player_slots`, so it reaches
  0x80098B1C, past both the 2-byte symbols it is derived from and the 32-byte table itself (AF8..B17; its one-past
  end B18 is the unrelated flag word `Hud_drawn_gauges`). r1fix's "in-bounds" claim was wrong. Option A (one object over
  offsets 0..34 from AFA) was rejected: it would have to absorb `Hud_drawn_gauges`, used as its own flag in
  `game_8003BE40.c` and `game_800485E4.c`, so it would not be an honest object. The FUNCTIONAL C reads the slots
  through `SepSlot *slots = (SepSlot *)Sound_player_slots` (`slots[i].acc/.mode/.seq`, the view its siblings use, not the
  first FUNCTIONAL's `seq[-2]` form): 20 lines, 152 of 168 B, score 682; its functest (unchanged) passes. The other
  forms measured: a `SepSlot *` with `(u8 *)slot + 4` (also `&slot->seq`, `(u8 *)Sound_player_slots + 4`) 164 B, 13 lines
  (gcc derives the second pointer from the first, `addiu s0,s1,4`); per-field indexed externs 33 lines. A matching
  form needs a ruling on a cursor past its object or a real table symbol.
- **`Dbg_menu_step_headgear`** (question, not committed): the only match reuses the loop counter as the constant 2
  (`i = 2; if (rec->hold == i)`) and a later loop reassigns `i`. That needs both the 11-02 reuse ruling (first value
  fully used) and the named-constant rule for a value the loop later overwrites; neither ruling covers the
  combination, so it stays FUNCTIONAL until the orchestrator rules.
- **`func_800177F8`**: a named `const` local for the held constant leaves **3 lines**.
  Miss.
- **`func_800177CC`, `func_800177E0`**: only a post-increment copy form matches; no ruling covers it. Skipped.
- **`Actor_bone_pose_build`, `func_800433FC`, `func_80035508`**: the residual is an unused frame pad with no single sibling
  that covers it (11-02: a union of several siblings is refused). Stay FUNCTIONAL.
- **`func_80045FE4`/`func_80046008`, `func_800175FC`/`func_800175D8`**: their matching forms are devices (stack stubs).
  Excluded.
- **`func_80019210`**: **36 lines, score 205**, from an `a1`/`a2` swap; reordering the reads or the declarations
  changes nothing (permuter best 90 earlier, `docs/hard/hard-m7-mainninth2.md`, `docs/hard-ptrorder.md`). Miss.
- **`func_80019DE0`**: **39 lines, score 955**. `0x7F` sits in `v1` early but no loop follows, so the named-constant
  rule does not apply; a named `vol` local (`s32`, `const`, `s16`) changes nothing. Miss.
- **`Title_toggle_stage`**: **10 lines** as committed; every variant gives 14 (92 B vs 100 B). The scheduler lifts
  `li -0x80` and the function address; the only match is a `do {} while (0)` device. Miss.
- **`func_800131FC`**: named `u32 *const handlers = Boot_task_handlers` **21 lines** (120 B vs 112 B), without `const` 22,
  a `goto` loop 18 (100 B), a `while` with a state local 21. The old zero-index local is a device (the asm does not
  hold the zero in a register). Miss.
- **`Cd_enqueue_4_id`**: field forms over `typedef struct CdRange { u32 start; u32 end; } CdRange;`: best **30
  lines, 180 B vs 188 B, score 1320** (a flag local, `id &= 0xFFFF`, `ranges[id]`), the others 39. With struct
  stores cc1 moves the `Cd_current_chunk_range` store after the node stores, merges `sel` into `srl 26 & 0xc` and reorders the
  `cur` loads; the word view remains the recorded device (`docs/hard/hard-m7-devsweep2.md`, `docs/hard/hard-m7-mainrule1.md`).
  Miss.
- **`Bearing_step_toward_angle`**: committed form **9 lines, score 110** (result in `a3` against `v1`; permuter best 25,
  `docs/hard.md`, `docs/hard/hard-m7-farmperm4.md`). Retried the else branch: `r = (s16)arg2` before the test 18 lines
  (score 300, 104 B vs 112 B), the plain ternary arms 22 (1100), early returns 23 (875). Miss.
- Checked, not tried: `func_80031F84` (only a never-assigned local read matches: UB, `docs/hard/hard-m7-functd7.md`),
  `func_80067D10` (unused frame pad, no sibling), `func_8001E4C4` and `func_8001782C` (regalloc only, worked in
  swfix18-24 and farmperm4, no new lead).
