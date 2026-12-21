# Hard functions of m7-lane4e (lane 4, r1, 2026-10-24)

Plain `INCLUDE_ASM` functions of main tried after lane4d's; three were converted to MATCHING in this round (`func_8001E068`, `func_8001E20C`, `Weapon_step_sustained_special`), these were not. Both lane4d review fixes (the `<<16` shifts, the `st1b` declaration) are in the history.

| Function | Unit | Result | What was tried |
|---|---|---|---|
| `Title_message_step` | `game.c` | MATCHES, not committed (xdeclcheck) | the C is in `.team/m7-lane4e-Title_message_step.patch`. It needs `D_80098A58` and `Pad_layout_message` as unsized `[]` externs (the $gp-relative form is wrong), but `D_80098A58` is a scalar in other main files and xdeclcheck rejects the mix; making them all `[]` cascades to `Frame_skip_scene_draw` and `D_80098004`. Needs a main-wide declaration normalization first (its own `[sym]` commit, byte-identical) |
| `Scene_step_flutter_takeoff` | `game_envelope.c` | 9 lines off (652 B, built 652 B) | the C is in `.team/m7-lane4e-func_80068DAC.patch`. One pointer `u8 *r` for every access (two views of the record gave two registers). What is left: the constant 2 for `D_800C356C` / `D_800C3570` is loaded before the stores in the target (`li v1,2` before `li v0,0x1b`) and after them in ours; a chained `D_800C3570 = D_800C356C = 2` is worse (14 lines); two `permute_farm.py` runs (10 min) gave no verdict (killed at the tool's 25-minute limit while the farm was busy) |
| `func_80052970` | `collide_moji_hud.c` | 53 lines off, 412 B against 404 B | the sibling `func_80051F08` layout (four-word arrays `cur`, `sav`, `v1`, `v2`) gives a 0x78-byte frame where the target has 0xA8: the target keeps the destination copies at `sp+0x38`/`sp+0x48` and the helper vectors at `sp+0x58`/`sp+0x68`, plus a bigger save area, so the locals are not what the sibling has |
| `func_80030D30` | `pool_bearing.c` | not tried | m2c fails on the K&R header of `func_80030628` |
