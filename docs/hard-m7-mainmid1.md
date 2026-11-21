# m7-mainmid1 (lane 4, r1): the 49 `src/main` FUNCTIONALs of 600-1,000 B under the D7 ruling

Two converted: `StgFx_init_effect` (the nibble copy dropped; typed child record `f38.w`) and `Save_image_build` (`PL_WORK` gained `f454` / `f474` /
`f4F4`, so the three copy sources are typed fields instead of `(u8 *)pw + off`). Both MATCHING, `make check` byte-identical.

Figures: `tools/diff.py FUNC --nonmatching` after `ninja` (differing lines include reloc-only `i` lines; "real" counts the others).
Rule applied: skip when the blocker is not a pointer/struct shape that D7 or a real struct type allows.

## Skipped, near misses (real diff lines 0-3 or <= 8 lines)

| Function | Unit | Figures | Blocker |
|---|---|---|---|
| `Load_screen_expand_ring` | game_80017618 | 44 lines, 0 real | the C holds devices: an `s8` counter (`s32` gives 8 lines, 872 -> 864 B) and two extra pointer locals (`init`, `db2`) that only steer allocation; no sub-record pointer with 2+ fields (devsweep2 r2) |
| `func_8002786C` | game_800203A8 | 38 lines, 0 real, score 476 | lane6 changed it (hard-m7-lane6); GTE inline sequences and scratchpad addresses held per use |
| `func_80037CD8` | game_80037534 | 8 lines, 0 real, score 40 | the frame of 0x20 needs the unused `u8 pad[8]` local (frame-shaping device, `docs/hard.md`) and `12 * rec` in a local |
| `Shadow_draw_queued_quad` | | 7 lines, 984 vs 968 B | lane6 MATCH |
| `func_8003EEC0` | game_8003BE40 | 22 lines, 1 real, score 305 (200 in place) | one operand-order line (`func_8003F224` a1 = 2 before a0 = s0); permuter runs 161k iterations best 175 (hard-m7-nearmiss1) |
| `func_8005B5D8` | | 4 lines, 2 real, 648 vs 644 B, score 310 | pointer order: the original loads the display-buffer pointer once for two reads; the re-assignment variant is 21 lines, 652 vs 644 B (score 729); earlier permuter best 200/305 |
| `func_80037890` | | 7 lines, 3 real, 808 vs 804 B, score 425 | `& 31` shift-count masks: the original has none, C needs them |

## Skipped, register-allocation / frame / scheduling gaps (not a struct shape)

| Function | Figures |
|---|---|
| `func_800411DC` | 23 lines (11 real), score 165; register allocation, permuter already used |
| `Map_scan_columns` | 22 lines (16 real), 744 vs 752 B; farmperm4 near miss |
| `func_80019210` | 43 lines (17 real); a1 / a2 register assignment |
| `Actor_action_step` | 39 lines (17 real), 696 vs 660 B |
| `Actor_try_weapon_request` | 40 lines (15 real), 660 vs 664 B, score 356 |
| `func_800598C8` | 38 lines (9 real), 628 vs 636 B (s3 save frame word) |
| `func_80063C30` | 52 lines (23 real), 692 vs 704 B; frame 0x28 against 0x20 |
| `func_8001B89C` | 98 lines (39 real), 676 vs 688 B |
| `func_80013FB8` | 68 lines (38 real), 980 vs 988 B |
| `func_8001A274` | 77 lines (57 real), 936 vs 968 B |
| `func_80011C90` | 59 lines (28 real), 620 vs 628 B |
| `func_800414F0` | 39 lines (32 real), 596 vs 604 B |
| `Stage_choice_setup` | 43 lines (35 real); -G0 block: the original addresses `D_8015C006` / `D_8015C008` absolutely (docs/hard.md) |
| `func_80017C30` | 119 lines (43 real), 532 vs 612 B |

## Skipped, large gaps (more than 60 differing lines)

`func_800371A0` 105 (328 vs 672 B), `func_8002E7A8` 161 (412 vs 680 B), `func_80033F04` 108 (780 vs 696 B), `func_8004AF28` 100 (720 vs 696 B),
`func_8004E490` 135, `func_8004E750` 134, `func_8004EA10` 134, `func_8004ECD0` 136 (all ~680 vs 704 B), `func_80040818` 125 (760 vs 724 B),
`func_8004FF14` 120 (768 vs 724 B), `func_80049470` 122 (816 vs 764 B), `func_8004F150` 152, `func_8005A874` 63, `func_8005B98C` 191 (32 vs 772 B),
`func_8003A918` 136, `Map_wall_resolve_yz` 121, `Map_wall_resolve_xy` 107, `Hud_draw_life_gauge` 122, `func_80051BE4` 163, `func_800238B4` 148,
`func_80033A28` 207 (276 vs 856 B), `func_80048EA4` 133, `func_80037FB4` 148, `Nearobj_pick_nearest` 134, `func_80027F78` 176, `func_80058F18` 54 (940 vs 996 B).
Each has real differences in register allocation, frame size or loop shape; none is a pointer/struct shape D7 would unlock.
