# m7-farmperm4 (farmhits lane, r1): the IMPROVED FUNCTIONALs after farmperm3

Task: a fourth farm round on the farmperm3 IMPROVED rows (best first): the three patterns by hand (address per use, a zero local, an explicit last `case`), then a 20 minute
8 core farm run per function from the best source (`tools/permute_farm.py`), then by hand. The converted ones are in the git log (`FUNCTIONAL -> MATCHING`, m7-farmperm4);
this file keeps what stays FUNCTIONAL and why.

Ruling used (farmperm3 review, 2026-10-23): a `do { } while (0)` wrapper, a `p++; p--` pair, a `x * 0` operand or any other dead statement that only steers the scheduler is not MATCHING C.
A local that holds a value for a loop or a copy through a differently typed local is accepted when measured and commented. `Title_toggle_stage`, `func_8001A6DC` (farmperm3) and `func_8001B33C`
(farmperm4's own first conversion) went back to FUNCTIONAL for the empty-`do` device.

## Farm hits that are only a trick (stay FUNCTIONAL)

- **`main:func_8001E4C4`**: the hit needs a self-assignment inside a call argument (`x = f(x = y)`); the honest form is 2 lines off.
- **`main:func_80064A7C`** (score 0): the permuter's hit is a `slot++; slot--;` pair before the `return 3`.
- **`main:func_8001DCD0`** (score 0): the hit needs `flag++; flag--;` after the flag pointer is made. The honest part (`s32 i = 0x80;` as the mask) brings the FUNCTIONAL from 22 to 7 differing
  lines; what is left is where the `sb` of the flag lands relative to the range test.
- **`main:Music_start_area_sequence`** (score 0): the hit changes the prototype of the callee `func_8001A008` to an unsigned parameter (no `sll/sra` of the id; a prototype shared by ~60 files and the
  definition) and reuses `hook` as the temporary of the `&&` test. An unprototyped call of the callee (the repo idiom of `Moji` commands) is 10 lines, worse.
- **`main:Hud_row_take`** (best 30 from 360): the permuter compares the table byte with `arg0 * 0` and addresses the stores as `cur + 0x24`; the honest half (`cur + 0x24`) is worse (34 lines).
- **`main:func_80025874`** (best 120 from 220): only a pile of `new_var` aliases.
- **`main:func_8001840C`** (best 120): a `(char)` cast of a comparison and a store moved out of its `if` (the store would run unconditionally: not equivalent as written).
- **`st00:Stg_bounce_update`** (best 70): `rec->f48 = -abs_z_up` after the value was already negated: not the same expression.

## Hand-worked near misses

- **`main:func_8001E4C4`**, **`main:func_800564C8`**, **`main:Bearing_step_toward_angle`** (the result register is `a3` in the original, `v1` here), **`main:func_8001782C`**, **`main:func_800176A4`**
  (a struct copy, best 280), **`main:func_8003F188`**, **`main:Moji_cmd_87_wait_color`**, **`main:func_800133D8`** (a `$gp`-relative access of the D1 `-G` boundary, not a form problem): no honest form
  found within the time box.
- **`st00:func_8010C35C`**: 2 differing lines by hand (the second use of `Stage_class_40_kind_table` through a local); the farm's best stays at score 60.

## The farm runs of this round (20 minutes, 8 cores each; permuter score = 10 x differing lines roughly)

Hits (score 0): `Nearobj_slot_take` and `func_80031618` (converted), `func_80064A7C`, `Music_start_area_sequence`, `func_8001DCD0` (tricks, above). Others, score before -> best: `st00:Stg_bounce_update` 110 -> 70,
`st05:func_8011B534` 110 -> 70, `func_8001840C` 145 -> 120, `func_80025874` 160 -> 120, `func_8003F188` 185 -> 125, `func_80042094` 235 -> 115, `func_80032488` 270 -> 70, `Stage_effect_pickup_test` 210 -> 30
(a `new_var` alias of the table pointer), `Hud_row_take` 185 -> 30, `func_800176A4` 205 -> 195; no better than the source it started from: `func_80031DCC`, `func_80031EF0`, `func_8002FA38`,
`func_8003EEC0`, `st05:func_8011B0B4`, `st05:func_8010A9EC`; `st00:func_8010C35C` stays at 60 and `Moji_cmd_87_wait_color` at 120. Not run (the time box; best scores 270 to 345): `Moji_cmd_DD_list_choice`,
`func_8005B5D8`, `func_800176DC`, `Moji_cmd_D7_choice`, `Map_scan_columns`.
