# m7-swfix20: main's FUNCTIONAL blocks that stay FUNCTIONAL (swfix lane, r1)

Figures are in-place measurements unless marked otherwise: a temporary edit of the source (the `#ifdef NON_MATCHING` guard dropped, the
body swapped), `ninja`, `tools/diff.py FUNC`, then the source restored. The pool and its `--nonmatching` gaps: `build/swfix20-notes/gaps.txt`
(local, not committed).

### `Offset_rotate_y` (`game_8002D004.c`, 248 B): MATCH with `s16` offset parameters, not applied (one overlay line)

swfix19 left it at 12 lines by hand and 1 line with a permuter form. The offsets are halfwords at the source level: with the prototype
`s32 *Offset_rotate_y(s32 *out, s32 ang, s16 a2, s16 a3, s16 d)` and the arguments modified in place (`if (a2 < 0) { a2 = -a2; d = -d;
ang += 0x800; }`, then the three shifts of the parameters) the function **matches**, and `make check` with the prototype changed in
`include/stgmove.h` and `game_8002D004.c` is byte-identical for all 251 files (every caller already narrows its arguments; with the angle
an `s16` too the score is 270: the angle is re-narrowed after `+= 0x800`). It needs one line outside this task's bounds:
`src/ovl/st04/text.c:1866` repeats the prototype and would conflict. Left FUNCTIONAL; the patch is `build/swfix20-notes/30058-match.patch` (local), for the orchestrator.

### `Moji_start_slot_message` (`game_800485E4.c`, 476 B): 34 -> 11 differing lines in place, one register swap left

`D_800BB9C8` and `D_800BBA8A` are slot 4's flags word and its halfword `+0xC2` (`0x800BB6B8 + 4 * 0xC4`): written as
`Moji_work[4].flags` / `Moji_work[4].sC2` the C reloads the flags word with `lui`/`lw` at each use, as the original does (the old note's
obstacle), and the frame is the original's 0x28. With the entry byte written `(u8)entry` at each use (no `entry_byte` local: the original
masks it twice), `text + PS1_P(u16, text)[(u8)entry]` in that operand order, and `Frame_skip_scene_draw` declared `extern s32 Frame_skip_scene_draw[]` (the
original reads it absolutely; the file's other reader, the FUNCTIONAL `func_80053B40`, reads it absolutely too, and `game.c` /
`game_80064060.c` already declare it `[]`) it is **11 differing lines** (size equal): only `slot` and the constant 0x40000 have their
saved registers swapped (`s3` / `s2` in the original). Not fixed by the record taken before the early return (37), the first test through
the array (68), `4 != slot`, the slot-4 resets through a `win` pointer, or the slot test split in two (11 each). A 15-min farm permuter
run from the 11-line form reached permuter score 30 by writing the two slot-4 stores twice, in both arms of a dead `if (record)`: not a
source form. Left FUNCTIONAL; the 11-line form is `build/swfix20-notes/382c-11lines.patch` (local; it also touches `func_80053B40`'s
`Frame_skip_scene_draw` line).

### `func_80012BC4` (`game.c`, 188 B): 32 differing lines in place at best

The kernel's TCB table is read through the table of tables at 0x100: with `u32 *kv = PS1_KUSEG_P(u32, 0x100)` and the TCB address
`kv[4]` (word 0x110) read once for the `gp` word and again per slot (`slot->tcb = kv[4] + off`), the C gets the original's
`lw 0x10(t2)` with `t2 = 0x100` and **32 differing lines** (184 vs 188 B; the committed C is 39 with `--nonmatching`). What is left: the
loop counter is set early in the original (in `a1`), and the original stores `slot->tcb` and reads it back before the `sr` store. The literal
0x100 would also need a `include/memmap.h` name (C5). A 15-min farm permuter run from that form (75,089 iterations) got to permuter score
400, with a `slot++; slot--;` device: not a source form. Left FUNCTIONAL; the variant is `build/swfix20-notes/2bc4-d.c` (local).

### `func_8001A968` (`game_80017618.c`, 292 B): 33 -> 29 differing lines in place

With `u16 voice`, the voice and the count taken from `cmd[3]` before the tone (`voice = (u8)(cmd[3] & 0x1F); n = (cmd[3] & 0x60) >> 5;`)
and the loop `for (; n >= 0; tone += 0x20, n--, voice++)` with `if (voice >= 0x18) break;`: **29 differing lines**, the size equal.
A 15-min farm permuter run from that form reached permuter score 560 with three `new_var` temporaries (the `cmd[3]` byte, the
shift count 5 and the sound RAM base in variables): not a source form. Left FUNCTIONAL; the variant is `build/swfix20-notes/a968-b.c`
(local).

### `func_80039E50` (`game_80037534.c`): 8 differing lines in place, the order of one load

The original reads the camera word `+0xC` (`CAMW(0xC)`) after it stores 0x200 in `Camera_follow_distance`; cc1 moves the load above the store,
because `Camera_follow_distance` is a scalar and the camera block a byte view (the gcc 2.7 alias rule that `StgFx_init_sprite` met, where the array form
fixed it). Here the array form (`Camera_follow_distance[1]`, read and written as `[0]`) is worse: **45 differing lines** (352 vs 348 B). A 15-min
farm permuter run (121,042 iterations) got to 200 with a `new_var = 0x3C` temporary: not a source form.

### `func_8002C8CC` (`game_8002C794.c`, `-G0`, 324 B): 24 differing lines with the scalar count

With the count read as the scalar `Shadow_queue_count` (no `_view`), **24 differing lines** (320 vs 324 B): the original keeps `n` in `s2` and
`n * 12` in `s1`, the C the reverse, and the C moves the `sll a0, n, 1` of the later stores above the join. The head stores written as
`Shadow_queue[n].f0` / `.f2` (the struct view): 38. The note in `docs/hard.md` (m7-card-t9zm) still holds.

### `Stage_choice_setup` (`game_8003B5B4.c`, `-G0`): 43 differing lines in place, three separate causes

The original addresses the two request bytes `Stage_downtown_setup_request` / `+1` with `lui` at the read and again at the store (the C keeps the
address in a register), its case tree tests `ans < 2` first (the C `ans <= 0`), and its loop counter `i` is set before the
`stage_byte` pointer, with the registers of `stage_byte`, the unit count and the record offset in a different order. The records
indexed as `[i]` of 12-byte rows instead of the kept `record_offset`: 55 lines (756 vs 764 B). The cases in the order 1, 2/3,
default: 64. Not pursued further (time).

### Permuter runs with nothing usable

15 min each on the farm (`tools/permute_farm.py`, 8 cores): `Map_draw_visible_models` (35 differing lines, 244 vs 232 B; 124,789 iterations,
best 1340), `func_8004AC8C` (31 lines, 500 vs 508 B; 97,065 iterations, best 1080). Neither best is near a match; their changes were not taken further.

### Skipped in the pool

- `func_80017734` (`game_80017618.c`, 152 B; 38 differing lines, 120 vs 152 B): the asm is hand-written (it uses `t` registers across the
  body, an inlined copy loop, and saves `ra` with no call); not a cc1 output.
- `func_800598C8` (47 lines, 624 vs 636 B): its note names the register numbering (the data word +0x44 in `s3`, the slot in `s0`) and two
  permuter runs of 30 minutes at 340 to 360; not tried again.
- `func_8002CB18` (33 lines), `func_800137D4`: their notes (`docs/hard.md` m7-card-t9zm; `docs/hard/hard-m7-swfix18.md`) list the forms
  tried; not tried again.
- `Actor_try_weapon_request` (664 B, 29 lines at its best build): too large for the time left.
- `Light_fixed_models` / `Light_stage_models`: tried at length before (`docs/hard/hard-m7-swfix19.md`).
- `func_800317AC`, `func_80031824`, `func_8003187C`: the `-G` question of `game_80031618.c` (`docs/hard/hard-m7-swfix19.md`): not mine to
  change (a decision gate).
- `Moji_cmd_EC_swap_answers`, `func_8001C95C`, `func_80019210`, `func_80015DB4`, `func_800175FC` / `func_800175D8`: as in `docs/hard/hard-m7-swfix19.md`.

### For the next round

Two forms matched this round where earlier notes had stopped, and may apply to other blocks:

- **A global written through a neighbour's symbol.** `Contact_probe_floor`'s `Contact_probe_height` is the `+4` word of the vector
  `Contact_probe_point`, and `Moji_start_slot_message`'s `D_800BB9C8` / `D_800BBA8A` are fields of `Moji_work[4]`: written as fields of the containing
  object, cc1 addresses them as the original does (`lui` at each use, or one address register with a `-4` for the other). Splat names
  every address the asm reads, so a symbol a few bytes past another may be a field of it.
- **Hand-kept offsets that are an index.** `Load_screen_quads_init`'s FUNCTIONAL C stepped two offsets (0x28, 0x190) by hand; the
  original indexes `[set][i]`, and the steps are cc1's strength reduction. It did not help `Stage_choice_setup`'s `record_offset`.
