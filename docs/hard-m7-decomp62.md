# hard.md continued: m7-decomp62

## m7-decomp62 (decomp lane, r1): the `game_80017618.c` setters and two route stops

Converted (MATCHING, 5 functions): `func_800198C0`, `func_800199A4`, `Music_set_stage1D_sequence` (`game_80017618.c`, entries 4, 12 and 0x1D of the stage-hook table `D_800823A0`),
`Moji_cmd_CB_answer_via_list` (was `func_80057DB8`, `game_800485E4.c`, opcode 0xCB of the text engine) and `func_8003F3E8` (`game_8003BE40.c`, entry 0x10 of the action table `D_80089FA4`).
Nothing stayed asm. `func_8001997C` was not in the scope (swfix10: hard, score 15).

What made the matches:

- **A result that is set after a call takes the call's register** (`func_800198C0`, `func_800199A4`, `Music_set_stage1D_sequence`): a default `val = 7;` before the flag test lives in `s0` across the call
  (96 B against 88, 15 lines); an `if`/`else` that assigns after the calls gives the original's `a0`/`v0`. For `Music_set_stage1D_sequence` each case writes `Music_stage1D_sequences[entry] = Sce_flag_test(n) != 0 ? 0xFFFF : k;`
  (the shared tail `beqz v0` / `li v1, 0xFFFF` of the original), and the table is `u16[]`, so the constant is `ori 0xFFFF`, not `li -1`.
- **`Music_set_stage1D_sequence` reads the entry byte unsigned and sign-extends it after the join** (`lbu` in both branches, then `sll`/`sra 24`): `s32 entry_byte = ((u8 *)D_800C1B61)[0]`, `entry = (s8)entry_byte`,
  `phase = (s8)(entry % 3)`. The two casts are measured (17 and 25 differing lines without them); formlint shows both as NEEDED and the comments say so.
- **`func_800199A4`** needed the permuter (score 0 after 18 iterations, `-j 6`): in the branch where the flag is set, the constant goes `mode = 0x108; value = mode;`. The nested `if` forms scored 6 lines
  (the result in `v1`), the ternary 8 lines, a flat `&&` 12 lines.
- **`Moji_cmd_CB_answer_via_list`**: the parse position's `+= 1` has to come after the answer-list load and before the final `D_80098A58` store (`slot->w6C = slot->w6C + 1` between them), with the
  cleared word stored before the load (`D_80098A58 = high;`); written as one expression it is 6 lines off.
- **`func_8003F3E8`** is a `switch` on the step byte with an explicit empty `case 1` (without it the compare chain differs, 13 lines).

Names: the three setters and `func_8003F3E8` keep `func_`: the values they write (2, 7, 0x16, 0x108, 0x3A..0x3C) are not known to stand for anything certain. `func_80057DB8` is
`Moji_cmd_CB_answer_via_list` (`docs/naming.md`, behaviour + table position).

Tables: `StageHook` (`void (s32)`) for the three setters, `MojiCmdFn` for the command, `RecFn` (`void (u8 *)`) for `func_8003F3E8`; the five handlers were verified against their dispatchers; the three changed main files add no finding identities once the Moji command/draw table boundary is used (`0x8008AB2C..0x8008ACD4` and `0x8008ACD4..0x8008AE7C`; the unadjusted container inference counts one false positive at `0x8008AC48`); the full `tools/tablecheck.py` scan still reports 610 mismatches, as on the base.
