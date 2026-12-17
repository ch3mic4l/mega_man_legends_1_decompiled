# m7-maintwelfth1: five large least-tried main functions that stay as they are (lane 2, r1)

Figures are in-place measurements (the `INCLUDE_ASM` swapped for the draft, `ninja`, `tools/diff.py FUNC --nonmatching`, then the source
restored; nothing in `src/` or `config/` changed). Expected sizes are the task's symbol sizes (936, 988, 996, 1,088 and 1,364 B).
Earlier rows: `docs/hard/hard-m7-mainsixth1.md` (the `func_80029608` / `func_8002A6E8` constant-hoisting wall), `docs/hard/hard-m7-mainleast1.md`.

| Function (unit) | Size built / expected | Best figure | Why it stays as it is |
|---|---|---|---|
| `func_800272D0` (`game_800203A8.c`) | 888 / 936 B | 177 lines, score 11962 (frame 0x68 vs 0x58) | register assignment differs throughout and the nested u/v chain comes out 48 B short; no device-free form moved the frame. Stays `INCLUDE_ASM` |
| `func_80035C90` (`game_800358F0.c`) | built size not recorded / 988 B | 80 lines, score 3462 (frame 0x78 vs 0xA8) | the 0x30 spare frame bytes are explained only by the older matched C's pad locals (`s32 unused0[10]`, `SVECTOR unused1`), which are devices; without them the frame stays short. Stays `INCLUDE_ASM` |
| `func_8002AEE4` (`game_800203A8.c`) | 984 / 996 B | 126 lines, score 3100 device-free (tag/mask constants parked in locals, a device: 86 lines, score 1405; frame 0x18 vs 0x10) | the target hoists 0x06000000, 0x08000000 and 0xFFFFFF into saved registers and keeps `s0` = `&mac0`, then `&sv[3]`: the constant-hoisting wall of `func_8002A6E8`. Stays `INCLUDE_ASM` |
| `func_800289A0` (`game_800203A8.c`) | 1,052 / 1,088 B | 147 lines, score 4813 (frame 0x38 vs 0x48) | draft from `func_80029608`; the target keeps 0xFFFFFF in `s1` from entry and the 0x07000000 / 0x09000000 tags in `s0` per loop, plus `s2`..`s4` for colour halves and addresses; only parked constants reproduce that (a device, and `func_80029608` stays at 126 lines even then). Stays `INCLUDE_ASM` |
| `Title_menu_tabs_draw` (`game_80014394.c`, -G0) | 1,360 / 1,364 B | 25 lines, score 1115 (FUNCTIONAL, functest kept) | see below |

## `Title_menu_tabs_draw`

Remaining diff: the fourth tab's clut choice (the target reaches `t + 1` for `arg0 == 3` by a taken `beq`, here the other arm is reached by a
`bne`, and the target shifts in each arm, a0 = (t+1) << 4 in the branch target and (t+2) << 4 after the fall-through `j`), the third tab's y and
right-x stores (after the colour bytes in the target), and the delay slots of the fourth tab's default and of the plate's branch.

Variants this round (lines, score; base 25 lines, 1115): `(arg0 == 3 ? (t+1) * 0x10 : (t+2) * 0x10)` 25, 1115 · `if`/`else` with a `GetClut` in each arm
24, 1300 (1,368 B: two calls) · `<< 4` instead of `* 0x10` 25, 1115 (rejected: undefined behaviour, a left shift of a negative value, since `t` is negative for a negative `Game_stage_mode` byte, e.g. byte -3 gives t == -4; the defined form keeps the multiplication) · `arg0 != 3 ? t+2 : t+1` 25, 1115 · `arg0 - 3 ? t+2 : t+1` 25, 1115 ·
`arg0 == 3 ? (t | 1) : t + 2` 25, 1310. None moves the branch sense or the per-arm shift; the earlier eight forms are in the function's comment.
