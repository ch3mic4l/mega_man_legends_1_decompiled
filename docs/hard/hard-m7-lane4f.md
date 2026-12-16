# Hard functions of m7-lane4f (lane 4, r1, 2026-10-24)

Main's plain `INCLUDE_ASM` functions tried after lane4e's. Converted to MATCHING in this round: `Title_message_step` (the lane4e patch, after the `[]` declaration pass), `Scene_step_color_ramp`, `Scene_step_flutter_takeoff` (the lane4e patch plus one permuter reorder: `D_800C356C[0] = 2;` ahead of `Stage_request_stage[0] = 0x1B;`). These were not.

| Function | Unit | State | Tried |
|---|---|---|---|
| `Effect_radial_init` | `game_80047318.c` | 17 lines off, 244 B against 240 B (permuter best score 95 over 420k iterations) | the loop as a `do { } while (i < 8)` with the heading word in a local; the target keeps `rand()` in `v0` and the base in `v1` (`addiu v1,v1,0x80` in place) so `sh v1,0(s0)` lands in the loop's delay slot, mine uses `a0`/`v0`; the permuter's only gain is a `new_var` temporary device. Draft: `.team/m7-lane4f-Effect_radial_init.patch` |
| `func_8003A264` | `game_80037534.c` | 77 lines off, 332 B against 336 B | the camera reset in the `CamPos`/`Vec16` views of the neighbouring functions; the array-form externs (`D_800A39xx[]`) are CSE'd to one base register where the target loads a fresh `lui` per store, and the player's position triple is loaded in a different order. A scalar form was not tried (the neighbours' array declarations are shared) |
| `func_8005D574` | `game_800485E4.c` | 34 lines off | the first free of three 0x24-byte records (loop with the index in `t0`/`v1`): do-while and for forms both keep the offset in `v1` and put the increment after the branch; the target's `addiu t1,t1,1` sits in the `beqz` delay slot |
| `func_80017618` | `game_80017618.c` | not tried | writes `$sp` |
| `func_8003354C` | `actor_anim.c` | not tried | overlay prototypes (`src/ovl` is excluded) |

The `[]` declaration pass (`cf36469d`): `D_80098A58`, `Frame_skip_scene_draw`, `D_80098004` are `[]` in every main file where the bytes allow. Kept as scalars (with a comment at the declaration): `D_80098A58` in `include/startscr.h` (`game_8005ECE0.c` at `-G0` hoists the address; a function in `game_800485E4.c` schedules differently), `Frame_skip_scene_draw` in `game_80017618.c` line 491, and `D_80098004` as `[1]` in `game_800485E4.c` ($gp-relative at `-G32`). The overlays were not touched: 34 of 129 overlay files changed bytes with `[]`.
