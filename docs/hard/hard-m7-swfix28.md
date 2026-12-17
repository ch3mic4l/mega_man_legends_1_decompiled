# m7-swfix28: func_80019C20 without the dead store, func_800598C8 measured for a -G0 block (swfix lane, r1)

Figures are `tools/diff.py FUNC` (MATCHING) or `tools/diff.py FUNC --nonmatching -G 32` (FUNCTIONAL) unless marked otherwise. The range
base is the master merge `a32332ff`.

## Done this task (each in its commit)

- **`func_80019C20` stays MATCHING, without the dead store** (review P2 of m7-swfix27). The swfix27 form read the current stage's table
  word into `table` inside the test (`PS1_P_LOW(u16, table = Music_area_sequence_tables[Game_stage])[...]`), a store nothing read. The form now: the
  `else` branch assigns `table = Music_area_sequence_tables[Game_stage];` as its own statement and the test reads `PS1_P_LOW(u16, table)[...]`, so the
  second `lw $a0` at 0x80019CC0 is the read of `table` that the `addu` at 0x80019CC8 uses. MATCH; formlint clean (0 variants). One
  variable names the table being looked at, first the area's, then the current stage's; a separate `u16 *` local for the second table
  is the old 16 differing lines (244 against 248 B). Functest unchanged (header MATCHING).
- **`func_800598C8`: no `-G0` cut; the byte read as byte 1 of the answer word** (`game_800485E4.c`, still FUNCTIONAL). See below.

## func_800598C8 and the -G0 block (measured, not cut)

The user approved a `-G0` block around it if the measurement gains. It cannot: **the function itself reads four globals through `$gp`**
(`Moji_list_scroll` 4 times, `D_800989D4`, `D_80098A58`, `Moji_choice_word` twice each, `%gp_rel` in the target), so any `-G0` unit that holds it
turns those into `lui` pairs. Measured in this tree, `--nonmatching`:

| `Start_choice_index` spelling | `-G32` | `-G0` |
|---|---|---|
| `u8 []`, `Start_choice_index[0]` (the committed form before this task) | 46 lines, 624 / 636 B, score 1142 | 64 lines, 664 B, 2232 |
| `u8` scalar | 24 lines, 620 B, 712 (the two reads `$gp`-relative) | 43 lines, 668 B, 1607 (the two reads right, the four `$gp` globals wrong) |
| `*Start_choice_index` with `[]` | 34 lines, 624 B, 1077 (address still in a1) | not measured |
| **`((u8 *)&Moji_window_answers)[1]`** (landed) | **24 lines, 628 B, 512** | not measured |

Cause (1) of swfix27, the per-access `lui`/`lbu` of `Start_choice_index`, is solved at `-G32` with no cut: the byte is byte 1 of the answer
word `Moji_window_answers` (an `s32`, `$gp`-relative in `func_80053B40`, which packs the four cursor bytes into it), and maspsx at aspsx 2.56
keeps a `sym+offset` access absolute (`docs/compiler.md`, the extern table: "gp-relative only from aspsx 2.70"), while cc1 leaves a
`(mem (const (plus sym 1)))` unsplit, so each read is its own `lui`/`lbu`. The four lines left there differ only in the relocation's
name (`Moji_window_answers+1` against `Start_choice_index`, the same address). The `Start_choice_index[]` extern went (unused). Functest PASS (3074
checks); hand mutant byte 2 for byte 1 at the second read: FAIL 438 of 3074, killed.

## What is left: the s3/s0 slot (cause 2)

The other 20 lines are one cause. In the shared tail (label `answered`), the target loads the data word `slot->w44` first
(`lw s3, 0x44(s0)` at 0x80059A3C, before the flags word) and keeps it in s3 across both `Moji_start_slot_message` calls, so slot and text are
both live and four saved registers are needed (frame 0x38). This C's load sinks below the slot's last use (`lw s0, 0x44(s0)` just
before the first call), the text reuses s0 and the frame is 0x30 (628 B). Moving the C statement does not move it (first, after the
flags, or `slot->w44` at both calls: 24, 24, 53 lines): at `-O2` cc1 2.7.2 runs sched1, which moves the load down because nothing in
the block depends on it before the calls; in 2.7.2 a store to a fixed scalar global and a struct member at a varying address never
alias, and the slot's own stores are at known offsets from the same register.

**A lead, not a form:** a probe that writes the flags word `D_80098A58` through a one-element array symbol (`X_8A58[0] &= ...`, a
different name, so only the schedule is meaningful) keeps the load above that store: four saved registers come back (640 B, frame
0x38, 49 lines), but the slot lands in s3 and the text in s2, and the load stops just above the `D_80098A58` store, not at the top
of the tail. So the original had a store in the tail that sched1 could not separate from `slot->w44`, earlier than the flags-word
store (the `sb` to +0x79 or the `sw` to +0x0, both before it in the target), or its scheduler saw a longer chain; which one is open.
The two views of `D_80098A58` that fold back to the scalar (`(&D_80098A58)[0]`, `((s32 *)&D_80098A58)[0]`) change nothing (24).

**The farm permuter confirms the mechanism** (one run, 30 minutes, 16 cores, 415,797 iterations on the landed spelling; best permuter
score 175): its best output reads the slot through a second pointer, `new_var = slot;` before the pad test, with `w44`, `sC2` and the
command bytes of the tail read through `new_var`. Two pseudos for one pointer make sched1 unable to separate the tail's stores from
`w44`, and the load goes back up. Measured in place: 21 lines, 640 against 636 B, score 210. That copy exists only to steer the
scheduler (a device by the rulings) and does not match, so it is not landed. What is left: find what in the original's tail made the
second address. Candidates are a cast view of the slot, a pointer the command handler receives twice, or a macro over the slot. Then
the s0/s3 numbering (the permuter output still differs by one instruction).

## Lessons

- **Measure the `$gp` reads of the function before a `-G0` cut.** A function that itself reads globals through `%gp_rel` cannot sit
  in a `-G0` unit, whatever its other reads need.
- **A byte of a `$gp` word is absolute at aspsx 2.56.** `((u8 *)&word)[k]` gives a per-access `lui`/`lbu` at `-G32` when the word
  itself is `$gp`-relative elsewhere: the original's absolute byte reads inside the gp window can be this, not a `-G` boundary.
- **A load that sinks is sched1, not the C order.** At `-O2` a load whose value is used only by later calls moves down unless a
  store it may alias stops it; the 2.7.2 alias rules (scalar global against struct member never alias) decide where it stops.
