# m7-retry30a r1: the next codegen near-misses (lane4)

The rows of m7-retry29a's ranked list (`.team/codegen1.tsv`, 128 codegen-class FUNCTIONAL rows) after its 12, measured with
`tools/diff.py FUNC --unit U --nonmatching --full` and counted by **real** differing lines (markers `r`, `|`, `<`, `>`; the `i` lines
are address offsets only). Skipped without a try: rows whose file swfix's branch changes (its FAKEMATCH work), rows that build the asm as
written apart from offsets (swfix's FAKEMATCH set: st06 `func_80108F6C`, st11 `func_80106D00`'s family has the `a0`/`s0` line below,
main `Effect_draw_radial_lines`, `func_80030D30`), rows whose note names a refused form (st00 `func_80112F70` MATRIX padding, st02
`func_80103704` third argument, st05 `func_801188C0` read moved above stores), the never-touch rows, and rows already studied to a
wall by earlier tasks (the 456 B family's 17 per-function flags, m7-retry16c; the 260 B family's `a0`/`s0`, m7-families2; main
`func_80060618`, m7-regperm2; main `func_80015DB4` / `func_800137D4`, the `D_800A4D40` ordering-table order of support
`func_801D8490`; main `func_800177E0`, the twin of `func_800177CC`).

| function | unit | before (real / score) | after | forms tried | why it misses |
|---|---|---|---|---|---|
| `func_80046008` | main/stage_fx | 1 (260) | 1 (200) | `u8`/`s8`/`u16`/`s16` returns of the callee `func_8002FE74`, of this function, and both; `long long`, pointer, `float`, K&R definition, a second copy of the result | the target's dead `move v1,v0` before `jr ra`: no other function of the game has it (only this one and its twin `func_80045FE4`); every narrow type gives `andi`, every other form drops the move |
| `func_80110630` | st19/sparks_and_particles | 1 (200) | 1 (200) | `if`/`goto` without the comma, a typed `StgHdlRec *` local, the parameter typed `StgHdlRec *`, a `done` flag | the target sets `a0` again (`move a0,s0`) in the callback's `jalr` slot; cc1 knows `a0` still holds the record and leaves a `nop`. The flag form grows 24 B |
| `func_8005B5D8` | main/collide_moji_hud | 3 (305) | 3 (305) | reload `db` before the third link, a block-scoped second `db`, a block-scoped `ot` pointer | the target keeps the third link's buffer pointer for both reads; every reload form makes cc1 keep `&D_80098934` in a sixth saved register (+8 B). `docs/hard-ptrorder.md` |
| `func_8010B7A4` | st17/orbit_actor | 2 (20) | 2 (20) | `j` declared first, `j` set first, `j` stepped in the body, `i * 2` for `j`, `j < 8` bound, a `fxp` cursor (3 placements, 2 init orders) | the strength-reduced cursor `a3` and `j` (`t0`) are set in the other order; no form swaps them (best stays the committed one) |
| `func_80117B14` | st0b/lake_encounter | 4 (255) | 4 (255) | both comparisons with swapped operands, each alone, all four | the target loads the player's coordinate first and puts it in `v0`; a swapped operand fixes the load order but swaps `v0`/`v1` (`slt v0,v1,v0`) |
| `StgFx_spray` | main/stage_fx | 4 (146) | 6 (141) | without the `odds_v` copy, the two clamps swapped, both; farm permuter karjeqmu from the copy-free form (8 cores, 1,500 s, 45k iterations) | the prologue copies `a2`, `a3`, `a1` in that order; this C copies `a1` first. The permuter's best (score 30) needs the copy back, a `do { } while (0)` and a dead `if (rec)`: devices, discarded |
| `Stg_actor_shadow_step` (+ st0a `Stg_actor_shadow_step`, st0c `func_80101E90`, st10 `Stg_actor_shadow_step`) | st06/near_actors | 6 (285), 640 / 644 B | 6 (285) | `y -= 0x28`, `y = y - 0x28`, `y += -0x28`, `y = actor->pos.y - 0x28` | cc1 fills the `lhu` delay slot with the call's argument setup; the target keeps the `nop` and sets the arguments after the `sh` |
| `func_8012C1C0` | st1a/terminal_messages | 15 (405) | 15 (395) | the cells in locals, the negated byte first, an `(s16)` cell, `(s32)` operands | the target loads the player's halfword before the box byte; every form keeps the byte first |
| `func_80100F88` | st02/opening_flight_scene | 6 (190) | 7 (180) | 8 orders of the `f09`/`f1C`/`f20`/`f24`/`state`/`D_800BBBE0` stores (allowed: independent stores), chained zero stores (3) | the three word clears sit right after `f09` in the target; cc1 puts them after the `D_800BBBE0` store in every order |
| `func_8004FF14` | main/collide_moji_hud | 4 (70) | 4 (70) | the two products as one sum (`den = dx*dx + dz*dz`: the target's multiply order, then 6 register lines), the sum's terms swapped, no casts, `den` first, `dz * dx`; farm permuter k9uaidr2 from the one-sum form (8 cores, 1,500 s, 55.8k iterations) | the one-sum form gets `dx*dz` before `dx*dx` as the target has, but moves `dz` from `a0` to `v0`; the permuter's best (score 20) is the committed two-statement form again |
| `func_80050400` | main/collide_moji_hud | 5 (685), 1,016 / 1,032 B | 5 | read only | the layout wall of `docs/hard/hard-m7-lane6.md`: the target keeps a test and a jump per sign of `e[2]` in the third x / z test, cc1 shares one; no new lever found |
| `func_80100524` | st02/opening_flight_scene | 10 (650) | 10 | read only | not a near-miss: the body also holds a one-use pointer to `D_800BBA98` and a cast halfword store at +0x1E, both refused forms, besides the 10 lines |

No question for the user: no form outside the rulings came up.
