# m7-mainasm2 (lane 4, r1, 2026-10-27): main asm functions logged as "not tried"

Converted (MATCHING, device-free): `func_8005331C` (`81e0b8102`), `func_8001AA8C` (`304c21f13`, with the `SsSeqOpen`/`SsSeqPlay` PC stubs). Not converted: the rows below.

## Figures

| Function | File | Best C | Size (ours / target) | Status |
|---|---|---|---|---|
| `func_80063058` (family of four: `func_80063334`, `func_80063604`, `func_800638D8`) | `src/main/game_8006259C.c` | 43 differing lines, score 1946 | 724 / 732 B | stays ASM |
| `func_80045CE8` | `src/main/game_80043F34.c` | 55 differing lines, score 2533 (progress 119 → 118 → 80 → 67 → 69 → 55) | 764 / 764 B | stays ASM |
| `func_80056D10` | `src/main/game_800485E4.c` (neighbourhood) | not retried here; the earlier lane4k attempt was 40 lines off | 916 / 928 B, frame 0x38 vs 0x40 | stays ASM |

## What blocks each

- **`func_80063058` family.** The target frame is 0x30 with no stack use in the body; ours comes out 0x20 or 0x28 (the four siblings' frames are 0x30/0x30/0x28/0x30). State 3 of the target makes separate, non-CSE'd accesses (`lui; lb 0x5321`, `sb D_800B5323` through `lui at`, then `sb 0x5321` through `lui at`); gcc CSEs the address (8 B shorter). In the final loop the target loads the flags, then `lui at; sb zero,%lo(D_800987D4)(at)`, then `jal func_8001FE38`; ours stores first. `selC` and `saved` need `s8` field types. An array-of-struct row model put the wrong relocation symbol on the accesses (separate unsized `[]` externs are needed). No device-free form closed the frame; no near miss (<= 8 lines), so no permuter run.
- **`func_80045CE8`.** Equal size, 55 lines off. Left: frame 0x58 (target) vs 0x50 (ours, an extra 8-byte slot not explained by any local); the spills `step` at 0x18(sp) and `row` at 0x20(sp) (ours row 0x18, step 0x20); `id` in `s2` and `spd` in `s1` in the target (ours reversed); the placement of the `rcos` call; the `lui`/`addiu` pair of `D_8008A2B0`. gcc findings worth keeping: the loop-invariant `mix >> 24` is hoisted unless it is a running-sum local `acc`; separate `roll` and `r` locals change saved-register versus temporary; a local `id` avoids extra `p->fA` reloads; `D_80097E7A` is `u16`; a `count != 0` guard around the loop gives the target's `beqz` shape.
- **`func_80056D10`.** Not retried: the time went to the other four.

## Forms the two conversions needed

- **`func_8005331C`**: the same form as `func_80053158` (`u8 *o` parameter, three `VECTOR` locals declared in the order `a`, `b`, `c`, copied from raw offsets), with the `rec` offsets +0x428/+0x438/+0x442 instead of +0x1C/+0x14/+0x56.
- **`func_8001AA8C`**: the twin of `func_8001AC58` without the sequence number: `SsSeqOpen(*(u32 *)(D_80098AD4 + sep * 8), D_800C1CC8[bank].v)` and `SsSeqPlay(acc, 1, 0 or 1)` by `cmd[1] != 0`; the local `off = sep * 8` keeps the table offset out of the call; `snd = D_800AD140` is assigned inside the `acc != -1` branch.
