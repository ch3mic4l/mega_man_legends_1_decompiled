# hard.md continued: m7-swfix12

(`docs/hard.md` is at the 512 KB limit of `tools/check_hygiene.py`; this section continues it, as `docs/hard/hard-m7-swfix11.md` does.)

## m7-swfix12 (swfix lane, r1): main's next easiest functions

Converted (MATCHING, 13 functions after the merge with master (r2): 11 by hand and `func_80057DF4` from the permuter, one over the task's 12; all in `collide_moji_hud.c`, the message-window/text-engine file that was free again): `func_8005753C`, `func_8005D844`, `func_8005D87C`, `func_8005D9C4`, `Moji_cmd_C1_call`,
`Moji_draw_E7_call_stock_choice`, `Moji_cmd_B3_wait_weapon_charge`, `func_80056234`, `Moji_write_two_digits`, `func_8005497C`, `func_80054A04`, `func_80048DAC`, `func_80057DF4`. (`func_80057DB8` was also converted here, found by the permuter, but master already had it as `Moji_cmd_CB_answer_via_list` (decomp62, reviewed); swfix's copy was dropped in the merge with master at `23485e1b`.)

What made the matches:

- **`func_8005D844` / `func_8005D87C`** write the same 0x24-byte row (the sixth of the `Hud_work` table of `Hud_row_take`, at `Hud_row5_mode`): one `lui` per store, so each field is its own *unsized* symbol (a sized
  one lands in `$gp`: the link fails with a truncated `GPREL16`). The two functions touch the same symbols with different widths, so the symbols are declared once as `s32 []` and `func_8005D844` views them
  as `s8`/`s16` where it stores them.
- **`func_8005753C`** needs the result in a fresh pointer (`next`), not `p += ...` (the registers differ by 3 lines). **`Moji_draw_E7_call_stock_choice`**: the byte after the command is read into an `s32` before the push
  (reading it after, or as a `u8`, adds an `andi` or reorders the loads).
- **`func_8005497C` / `func_80054A04`** (the call twins, parse and draw side): `slot->w44` goes into a local (formlint PLAIN MATCHES), `slot->w6C` / `slot->draw` must be re-read at each use (a cached local: 15
  differing lines, 136 -> 116 B and 128 -> 108 B), commented at the line.
- **`func_80048DAC`** is `Map_cell_index`'s test with the result 0 / -1: only its `goto inside` shape matches (nested `return 0`: 17 differing lines; early `return -1`s: 3).
- `Moji_cmd_B3_wait_weapon_charge`, `func_80056234` (the twins of `Moji_cmd_B2_wait_life_charge` on `Weapon_charge_selected_special(1)` / `func_8005DA1C(1)`), `Moji_cmd_C1_call`, `Moji_write_two_digits`, `func_8005D9C4` matched at the first try.
- **extentlint false positive:** `return Hud_life_gauge_close_inhibit[0];` elsewhere in `collide_moji_hud.c` is read as a declaration of extent 0 (`^\s*...D_x[0]\s*;`), so any converted function that writes `Hud_life_gauge_close_inhibit[0]`
  hits; `*Hud_life_gauge_close_inhibit = 0;` (the same code) avoids it. The lint is in `.team/swarm/extentlint.py`, not fixed here.

- **`func_80057DF4`** (three halfwords of the 16-byte record `D_800C1B94[D_800989D4]` +4 to the bytes after the command): by hand the best was 3 differing lines (gcc folds the `+4` into the hoisted symbol, `D_800C1B98`); the
  permuter (8 min, 96 iterations) found the form: the base pointer `rows = (Rec16Halves *)D_800C1B94` assigned *inside* the loop, read as `rows[D_800989D4].h[i]`. A halfword *cast* of `&rows[n].b` instead of the `h[]` member gives 6 lines. `Rec16`
  moved to `include/rec16.h` (the one declaration of `D_800C1B94`), the halfword view is local.

- **`func_80057DB8`** (dropped in the merge: master has it as `Moji_cmd_CB_answer_via_list`, a different form with `high`/`mapped` locals and no `int one`; the finding below stays as a note) (the low byte of the window flags `D_80098A58` replaced by `Moji_list_items[old low byte]`, the parse position stepped): by hand the best was 6 differing lines, 64 B against 60 (the original loads the parse
  position early, steps it after the table byte is loaded and stores it before the final `or`). The permuter (49 iterations, 10 min box) found it: the constant 1 in an `int one` local used for both the step and the result,
  `flags = flags | Moji_list_items[idx]; slot->w6C += one; D_80098A58 = flags; return one;`.

Nothing from the task's pool stays `INCLUDE_ASM` except what was not attempted: the rest of `collide_moji_hud.c`'s easiest list (`func_8005D574`, `Moji_cmd_C2_branch_on_counts`, `func_8005BFC0`, `func_8005D6E8`, ...) and `func_8006227C`, `Start_buster_bars_add_equipped`, `Start_buster_bars_add_preview`, `Scene_draw_color_overlay`,
`func_80068388`, `func_8006888C`, `Effect_8A_init_rows` (see `docs/hard/hard-m7-swfix11.md`), outside the cap.
