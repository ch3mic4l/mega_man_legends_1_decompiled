# m7-regperm2 r1: farm permuter on two register-only main/stage residuals (farmhits)

The settings study (setstudy1, "Batch plan" item 3) left two FUNCTIONAL cases with register-only differences and no compiler flag
that moves them: the F459 family (st05 `func_8012114C`, st06 `func_8011C890`, st08 `func_80109DF4`) and main `func_80060618`
(`game_8005ECE0.c`, -G0). Each got up to 30 minutes of C forms within the rulings, then one farm permuter run. Neither matches;
both are closer. Figures are `tools/diff.py --nonmatching` (differing lines / score; by name for scratch forms).

## Result per function

| function | file | before | now | result |
|---|---|---|---|---|
| st05 `func_8012114C` | `src/ovl/st05/text_8011A194.c` | 12 / 120 | 10 / 100 | FUNCTIONAL. The odd arm's 0-or-2 term goes in a `step` local (`step = (...) * 2; sub->f18 = sub->f18 + (step - 1);`, found by the permuter). The compiler then forms `cell_z - 0x41` early in v1 and adds in the asm's operand order, so the odd arm matches. What is left: the asm reloads `sub->dir` (+0xD8) into v1, this C into a0 (3 lines), plus the early `addiu`. |
| st06 `func_8011C890` | `src/ovl/st06/text_80117290.c` | 8 / 100 | 6 / 80 | FUNCTIONAL, the same form (family copy, field names `edge_z` / `edge_x`); the same `sub->dir` a0/v1 residual. |
| st08 `func_80109DF4` | `src/ovl/st08/text_801077AC.c` | 8 / 100 | 6 / 80 | FUNCTIONAL, the same form; the same residual. |
| main `func_80060618` | `src/main/game_8005ECE0.c` | 29 / 358, 1256 / 1256 B | 24 / 220, 1252 / 1256 B | FUNCTIONAL. Case 3 makes one `Start_load_bar_targets(state_word, list_pos)` call after the `f172` test, not one in each arm. That is plain C, and the asm's shared tail (cross-jumped with the `-1` call) is built that way. It puts `pl` in s1 and `list_pos` in s2 as the asm does, so the s1/s2 swap is gone. What is left: the asm loads `Start_choice_index` into v1 and copies it into v0 (`move`) for the ST(5) store, the zero test and the `+ 1`; this C uses one register (4 B shorter), and every later jump address is 4 B off. |

## C forms tried (no permuter)

- F459 odd arm: `cell_z - 0x41 + X * 2` (21 / 300), `(cell_z - 0x40) + (X * 2 - 1)` (21 / 300), `cell_z - 0x40 + X * 2 - 1`
  (22 / 400), `sub->f18 += X * 2 - 1` (12 / 205, 460 B), `cell_z + X * 2 - 0x41` (12 / 255), `sub->f18 + X * 2 - 1` (19 / 765),
  `sub->f18 - 1 + X * 2` (19 / 765), `X << 1` (13 / 130), `(sub->dir >> 1)` without its mask (13 / 220). `sub->dir` read once into the
  existing `direction` local (11-02 reuse) is 39 / 1005; `u32 direction` 31 / 1025; `s32 turn_bit` 49 / 1270; swapping the declarations
  changes nothing. None moves `sub->dir` to v1.
- `func_80060618`: declaration order of `list_pos` / `pl` (no change); `ST(5) = ST(4) = choice`, `if (ST(5) != 0)`, `ST(5)++`, a
  ternary, `++choice`, `u32` / `s32` `choice` (all 29 / 358 or worse before the shared-call form, 24 / 220 or worse after it);
  `ST(5) = ST(4); if (ST(4) ...)` (47 / 838, 48 / 643); `Start_choice_index` read three times (53 / 1248). A second `slot` local
  assigned twice: `u8` / `s8` 24 / 220, `u16` / `s16` 26 / 538, `u32` / `s32` 29 / 358 (the swap comes back). A copy local is the
  refused narrow copy anyway.

## Farm permuter

| job | function | seed | settings | elapsed | best |
|---|---|---|---|---|---|
| `bfpz3pp1` | st05 `func_8012114C` | the committed form (12 / 120; permuter base 95) | `--where nfs --time 25m --cores 8 --deadline 1800` | 1500 s on big-box (rc 124, the time limit; 0 s queued; 1515 s for the client), 224,272 iterations | 75. Its best diff against the seed: `new_var = (((turn_bit + ((sub->dir >> 1) & 1)) + 1) & 1) * 2;` and `sub->f18 = sub->f18 + (new_var - 1);` in the odd arm. Applied as `step` to the three copies (10 / 100 and 6 / 80). Runners-up: 80 (a `new_var` for `turn_bit + ((sub->dir >> 1) & 1)` in the even arm), 85 (a `u8` copy of `sub->dir >> 1` shared by both arms: a narrow copy). |
| `bgnmwvdx` | main `func_80060618` | the shared-call form (24 / 220; permuter base 125) | the same | 1500 s on white-box (rc 124; 265 s queued; 1780 s for the client), 142,741 iterations | 60, refused. Its best diff against the seed: `u8 *new_var = &pl->f172;` set in case 1 only and read in cases 1 and 3 (in case 3 it is never assigned: UB), `flags = Start_choice_index; u8 choice = flags;` (reusing case 2's `s32 flags` as a wider copy of the byte), and `if (1) { *state_word = 0; }` in case 6. The copy alone, measured: 22 / 123 (`flags` reuse or a new `s32` local). It gives the asm's `move`, but it is the refused narrow copy (lane rules, 11-01/11-02), so it is not applied. Runner-up 110: the same copy through an `int new_var`. |

## What is left

- F459: one register choice for the `sub->dir` reload (a0 against v1) in the dir-parity test. No allowed form found; no flag moves
  it (retry16c, setstudy1).
- `func_80060618`: the `Start_choice_index` byte in two registers. The only forms that reproduce it copy the byte through a second, wider
  local (refused). The case 1 do-while form (16 lines) stays dropped (m7-dwaudit).
