# m7-mainasm2 (lane 4, r1, 2026-10-27): main asm functions logged as "not tried"

Converted (MATCHING, device-free): `func_8005331C` (`81e0b8102`). Not converted: the rows below (`func_8001AA8C` was converted in r1 and went back to asm in r2, see its row).

## Figures

| Function | File | Best C | Size (ours / target) | Status |
|---|---|---|---|---|
| `Dbg_menu_step_normal_weapon` (family of four: `Dbg_menu_step_headgear`, `Dbg_menu_step_pad_layout`, `func_800638D8`) | `src/main/island_map_debug.c` | 43 differing lines, score 1946 | 724 / 732 B | stays ASM |
| `func_80045CE8` | `src/main/stage_fx.c` | 55 differing lines, score 2533 (progress 119 → 118 → 80 → 67 → 69 → 55) | 764 / 764 B | stays ASM |
| `func_80056D10` | `src/main/collide_moji_hud.c` (neighbourhood) | not retried here; the earlier lane4k attempt was 40 lines off | 916 / 928 B, frame 0x38 vs 0x40 | stays ASM |

## What blocks each

- **`Dbg_menu_step_normal_weapon` family.** The target frame is 0x30 with no stack use in the body; ours comes out 0x20 or 0x28 (the four siblings' frames are 0x30/0x30/0x28/0x30). State 3 of the target makes separate, non-CSE'd accesses (`lui; lb 0x5321`, `sb D_800B5323` through `lui at`, then `sb 0x5321` through `lui at`); gcc CSEs the address (8 B shorter). In the final loop the target loads the flags, then `lui at; sb zero,%lo(Debug_text_page)(at)`, then `jal func_8001FE38`; ours stores first. `selC` and `saved` need `s8` field types. An array-of-struct row model put the wrong relocation symbol on the accesses (separate unsized `[]` externs are needed). No device-free form closed the frame; no near miss (<= 8 lines), so no permuter run.
- **`func_80045CE8`.** Equal size, 55 lines off. Left: frame 0x58 (target) vs 0x50 (ours, an extra 8-byte slot not explained by any local); the spills `step` at 0x18(sp) and `row` at 0x20(sp) (ours row 0x18, step 0x20); `id` in `s2` and `spd` in `s1` in the target (ours reversed); the placement of the `rcos` call; the `lui`/`addiu` pair of `D_8008A2B0`. gcc findings worth keeping: the loop-invariant `mix >> 24` is hoisted unless it is a running-sum local `acc`; separate `roll` and `r` locals change saved-register versus temporary; a local `id` avoids extra `p->fA` reloads; `D_80097E7A` is `u16`; a `count != 0` guard around the loop gives the target's `beqz` shape.
- **`func_80056D10`.** Not retried: the time went to the other four.

## Form the conversion needed

- **`func_8005331C`**: the same form as `func_80053158` (`u8 *o` parameter, three `VECTOR` locals declared in the order `a`, `b`, `c`, copied from raw offsets), with the `rec` offsets +0x428/+0x438/+0x442 instead of +0x1C/+0x14/+0x56.
- **`func_8001AA8C`** (back to `INCLUDE_ASM` in r2, review finding 1): the only matching C needs `snd = Sound_control` assigned inside the `acc != -1` branch, a local taken early only to get its address into a saved register (a D7 scheduling device), for the single store `*(s16 *)(snd + 0x12) = 0x7F` after `SsSeqPlay`. Device-free forms measured: the store through the typed global after the call (`Sound_sequence_fade[0] = 0x7F`) and `*(s16 *)(Sound_control + 0x12) = 0x7F`, both 5 differing lines (score 415): the target loads the address into `s1` (`lui s1; addiu s1`) between `lbu v0,1(s1)` and the `SsSeqPlay` branch, ours emits `lui at; sh v0,%lo(Sound_sequence_fade)(at)` after the call; `SsSeqPlay(sl->acc, 1, cmd[1] != 0 ? 0 : 1)` and the `== 0` spelling, 13 differing lines, 436 B against 460 B (score 1285). Everything else of the function matches (the twin of `Sound_command_start_sep`: `off = sep * 8` keeps the table offset out of the call, `sl->mode` is reread). The `SsSeqOpen`/`SsSeqPlay` PC stubs went with the C caller; they come back with a device-free form or a FUNCTIONAL conversion (needs a functest).
