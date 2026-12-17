# Hard functions of m7-lane4g (lane 4, r1, 2026-10-24)

Main's plain `INCLUDE_ASM` functions tried after lane4f's, each with a 30-minute box. Converted to MATCHING in this round: `Moji_draw_CD_write_number_glyphs`, `Thread_load_slot_program`. `Stage_choice_increment` and `func_80012988` were converted too and went back to `INCLUDE_ASM` after the review (devices; see the end of this file and `docs/hard/hard-m7-lane4h.md`); `Stage_choice_set` went back to FUNCTIONAL.
The earlier near misses were retried with the tools that had moved on (the farm permuter, the rulings on `[]` externs and on the frame of a leaf); four of them fell.

| Function | Unit | State | Tried |
|---|---|---|---|
| `func_8001F580` | `game_8001F23C.c` | 6 lines off (`s1`/`s2` swapped), size right | `s16` parameter (3 lines off but the call to `Pool_free_below_entry_area` gets the sign extension: 104 B against 100), a copy local (88 B), `s16 id = (s16)arg0` read for the store only (the best: 6 lines, score 38); farm permuter 8 min: its only hit (score 0) puts the same store in both arms of `if (arg0)`, a scheduling device |
| `func_8006888C` | `game_envelope.c` | MATCHING (m7-farmhits10, `PC_HOOK st18_pool_slot_make`) | the call into the overlay (`func_80101D94`) needed a `PC_HOOK` |
| `func_8002DE5C` | `game_8002D004.c` | not retried | the sweeps end at 0x800C4B00 and 0x800A4708, which are not the pool ends `Pool_reset` uses (Pool_class40_records has 4 records of 0x5A4 there, the sweep strides 0x560): the records are not identified, and the end addresses need names in `include/memmap.h` |
| `func_80030D30` | `game_8002D004.c` | not tried | 0x1B8 bytes of fixed-point steps (two divisions, `SquareRoot0`, `ratan2`), over the box |
| `func_8001AA8C`, `func_8005331C` | `game_80017618.c`, `game_800485E4.c` | not tried | need record layouts first (sound sequence tables; the `MATRIX` frame of the sibling of `func_80051F08`) |
| `Dbg_menu_step_headgear`, `func_800638D8`, `Dbg_menu_step_pad_layout`, `Dbg_menu_step_normal_weapon` | `game_8006259C.c` | not tried | four state machines on one pattern with switches and tables, the family of a lane of its own |

## What worked (for the next round)
- `Stage_choice_increment`: the twin `Stage_choice_set`'s negated index, `word = (u32 *)row - -(rec >> 4)`, puts the word offset first in the address `addu`; the group index in its own local `grp` and `choice++` before the store fixed the register and the `addiu` order.
- `func_80012988`: a `u32 top = 0x7FFFFFFF` local (the farm permuter's hint, score 200) keeps the compare against the word instead of the sign test the constant folds into; the original's 8-byte frame (`addiu sp,-8` in a leaf) is an unused `u32 pad[2]`; the window tests are nested `if`s (`&&` folds into a range test with `sltiu`).
- `Moji_draw_CD_write_number_glyphs`: a five-way kind switch is a jump table with `switch` and a range test with `||`; separate `if (kind == N)` arms with `goto fill` into the shared call match, and one `[]` symbol per template byte (`D_80097FF4[]` .. `D_80097FFB[]`) reproduces the per-byte `lui`.
- `Thread_load_slot_program`: the sibling's structure matched at the first try (the earlier notes were for another draft); `&slot->entry` for the first read gives 232 B against 228, the byte-offset form of `Thread_reload_current_program` matches.

## After the review (m7-lane4g-review, 2026-10-24, done in m7-lane4h r1, Addendum 1)
The no-device ruling rejected two spellings, so both functions are `INCLUDE_ASM` again (the facts above stay as the record of what matched):
- `func_80012988` (212 B): the unused `u32 pad[2]` was the only source of the 8-byte frame; the asm stores nothing to it. Without it **5 differing lines, 204 B against 212, score 215**. No natural local explains a frame with no store.
- `Stage_choice_increment` (132 B) and its twin `Stage_choice_set` (116 B): `(u32 *)row - -(rec >> 4)` only orders the operands of the address add. Plain `+ (rec >> 4)`, `&((u32 *)row)[i]`, a byte offset `<< 2` and `* 4`, `row[rec >> 4]` (3 lines), the loaded word in a local, and `Stage_choice_words[(grp << 7) + (rec >> 4)]` (11 to 18 lines, 140 B): best **1 line off, score 10, unchanged size** for `Stage_choice_increment`; `Stage_choice_set` leaves 5 lines (it was FUNCTIONAL before, with its test, and is again).
