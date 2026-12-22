# m7-pairmacro1 r1: the functions that stay FUNCTIONAL

Lane 4 (mml-coder4), branch `lane4`, no master merge, measured 2026-11-09. Figures come from `tools/diff.py FUNC --nonmatching --unit <unit>/<file>`. A diff whose
only lines are relocations counts as a codegen match, and `make check` is the verdict on anything promoted.

## The refused `STG_CLEAR_WORD` shape (pairstudy1 group A1)

Codegen matches with the study's macro, but the word store names one field of a wider store, which the 2026-11-08 ruling refuses, and no second real field exists to name.

| Function | File | Store | Why it stays |
|---|---|---|---|
| st03 `func_8010B6D0` | `st03/forest_dialog_partner.c` | word at +0x74 | `f74` is a u8 followed by `pad75[3]`: one side is a pad |
| st03 `func_8010BA38` | `st03/forest_dialog_partner.c` | word at +0x348 | `sub.flags` (u16) + `sub.f2` + `sub.cnt` (u8 each): not a pair of two fields |
| st08 `func_8010683C` | `st08/near_actors.c` | word at +0x348 | the same `sub.flags` word |
| st19 `func_801039B8` | `st19/near_actors_and_gun_foes.c` | word at +0x74 | the `f74` word; a byte cast at `sub.f4` and raw words at +0x2C8/+0x2CC also remain |

## st19 pointer ruling (retry20a Q1)

Counted from the asm: the moves of the register that holds `rec + 0x4E0` into an argument register.

| Function | Passes | Result |
|---|---|---|
| `func_80113460`, `func_80113134`, `func_80113930`, `func_80113048`, `func_80114CC0`, `func_80114DAC` | 1 | one call: the ruling refuses it, unchanged |
| `func_80113548`, `func_8011327C` | 3 | the pointer qualifies, but the asm also keeps `&D_800C4C58` in a saved register for two reads across a call (`pv`, `mode`). That is one field read twice, one use under the 11-02 rule, so the D7 device. Plain reads of `D_800C4C58` miss: 14 lines, 172 against 180 B and 204 against 212 B |

## Other

| Function | File | Figures | Why it stays |
|---|---|---|---|
| st19 `func_80107724` | `st19/near_actors_and_gun_foes.c` | relocation lines only with the macros (the 9 / 45 of retry20a is relocation names, so it was never a real miss) | the macros cover +0x15C, +0x360 and +0x37C; still cast stores at +0x358, +0x388, +0x38C, bytes +0x35C / +0x35D over the `s16` field, and a word read of `D_800C1B88`. No ruling covers them: a question in the report |

## Family copies not ported

| Family | Copy | Reason |
|---|---|---|
| `func_80106974` (412 B) | st1d `func_8011309C` | file changed on swfix; keeps the shared functest case |
| `func_8010A860` (396 B) | st06 `func_80108394` | file changed on farmhits |
| `func_8010A860` (396 B) | st0a `func_80101DF4`, st0c `func_80101D04`, st10 `func_80101384`, st11 `func_80100640` | files changed on swfix |
| `func_801074DC` (496 B) | st14 `func_80105FC4` | file changed on swfix |
| `func_801074DC` (496 B) | st1d `func_80105724` | not this round (brief); file on swfix |
| `func_801074DC` (496 B) | st00 `func_80102410`, st09 `func_801035F4` | pairstudy1 group C: not this round (brief) |
