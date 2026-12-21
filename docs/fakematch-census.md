# FAKEMATCH census: bodies unchanged or changed on promotion (m7-fmcensus1, farmhits, 2026-11-17)

A decision gate for the user. The FAKEMATCH rule (`docs/lane-rules-promotion.md` [P1], user 2026-11-16; then in `docs/lane-rules.md`) admits a FUNCTIONAL body that **already**
builds byte-identical, promoted **with the body unchanged** (the `#ifdef NON_MATCHING` / `INCLUDE_ASM` wrapper removed only).
m7-retry33a and m7-retry33b also promoted bodies they had rewritten with allowed devices (retry33b review, finding 1). This census
sorts every marker so either answer is a mechanical step.

**Method.** All 87 markers of the tree at BASE (`f3cfc4b88`: master merged into farmhits) by `tools/fakematch.py --list`. For each, the
promotion commit is the first commit (`git log --reverse -S 'FAKEMATCH(' -- FILE`) whose file has the marker above the function's
definition. The body in that commit is compared with the function's C definition in its parent (the FUNCTIONAL body under
`#ifdef NON_MATCHING`). **unchanged**: the same text, or the same after comments and whitespace are dropped (10 rows, all retry33a
or fakematch6, differ in comments or blank lines only). **changed**: the code differs. No unchanged row's FUNCTIONAL body was edited
on or after 2026-11-16 before its promotion (`git blame` of the parent's body), so no rewrite hides one commit earlier. Bytes are the
function's `st_size` in the expected object. A function with two classes counts under each class in the class totals and once in
the distinct-function result below.

**Result.** 65 unchanged (20,436 B), all within the rule; 22 changed (11,364 B), every one from m7-retry33a (11) or m7-retry33b (11).
Four bodies changed after their promotion, toward plainer forms (formlint or the retry33bfix carry-temp removal), and are noted in
their rows; the promotion-time totals do not count these later edits.

## Totals per class

These totals describe BASE. The 2026-11-18 ruling added F1 (one-statement `do { S; } while (0);`) and D12 (F2 identical arms)
as marked-only classes. The 2026-11-29 RB1 ruling added `narrow-latch` for register-only s8/u8 latches holding 0 or 1, with transition coverage. P-Q1 (user 2026-11-29 09:4x) extends it to register-only narrow local copies whose values provably fit. The asm has no narrow memory access to the copy itself, and the functest covers the source extremes and both signs for signed copies. Edited bodies use the `, edited body` marker modifier with a linked MATCH and a retained functest.

| class | unchanged | bytes | changed | bytes |
|---|---:|---:|---:|---:|
| D7 | 31 | 6,692 | 4 | 1,904 |
| frame-pad | 4 | 1,552 | 10 | 6,612 |
| countdown-row | 16 | 5,824 | 0 | 0 |
| F354 | 10 | 3,520 | 1 | 360 |
| addr-across-call | 4 | 2,328 | 1 | 316 |
| carry-temp | 0 | 0 | 3 | 1,624 |
| parked-const | 1 | 472 | 1 | 472 |
| volatile | 1 | 628 | 0 | 0 |
| reload-block | 0 | 0 | 3 | 360 |
| **Total class assignments** | **67** | **21,016** | **23** | **11,648** |

## Every marker

| # | function | file | class(es) | bytes | body | how | promoted in | task |
|---:|---|---|---|---:|---|---|---|---|
| 1 | `func_8001A6DC` | main/cd_loader.c | reload-block | 104 | changed | `do { } while (0)` added round the second lookup and the difference (the m7-farmperm3 form) | ab95814e4 | m7-retry33a |
| 2 | `Player_draw_mesh_parts` | main/world_draw.c | frame-pad | 884 | changed | `s32 pad[4]` added | c150dee7c | m7-retry33b |
| 3 | `func_80035C90` | main/fog_chase.c | frame-pad | 988 | changed | `s32 pad[10]` and `SVECTOR pad2` added; the winner's position read through a new `won_pos` pointer, `best` formed again from the index (both arms) | 4015dabc8 | m7-retry33b |
| 4 | `func_800433FC` | main/weapon_attacks.c | frame-pad | 244 | changed | `s32 frame_gap[6]` added | 99fcba484 | m7-retry33a |
| 5 | `func_8004E750` | main/collide_moji_hud.c | D7 | 704 | changed | one-use pointer `point_x` to scratchpad 0xC0 added before the left-edge clamp; `xl`/`yt` renamed `edge_x`/`edge_y` and reused for the second test | 6cae71d50 | m7-retry33b |
| 6 | `func_8004ECD0` | main/collide_moji_hud.c | D7 | 704 | changed | as `func_8004E750` (`point_x` added; `xl`/`yb` → `edge_x`/`edge_y`, reused) | 4ed8f95d8 | m7-retry33b |
| 7 | `Dbg_menu_step_special_weapon` | main/island_map_debug.c | carry-temp | 872 | changed | carry temp `u32 flags` added (the row's flag word read before the `Debug_text_page` store); functest registry key renamed | 1bb1a4744 | m7-retry33a |
| 8 | `func_800D8AE4` | ovl/shl_04/follow_effect.c | frame-pad | 352 | changed | `u8 pad[24]` added | 318daacc1 | m7-retry33a |
| 9 | `func_800D8988` | ovl/shl_0d/segmented_beam.c | D7 | 228 | changed | pointer `u8 *pair = (u8 *)rec + 0xBC` added; the three +0xBD byte accesses go through `pair[1]` (later: PS1-layout tags, 575e2cc61) | 268a788b0 | m7-retry33b |
| 10 | `func_8010469C` | ovl/st02/flight_motion.c | carry-temp | 468 | changed | the `ot` read moved before the `clut` store (statement order changed) | 6944dd5a3 | m7-retry33a |
| 11 | `func_801125F8` | ovl/st03/hoverers_tile_cubes.c | frame-pad | 772 | changed | the flight family's form (st03 `func_801125F8`'s): `s16 limit`, `PL_WORK *pl`, an `SVECTOR here` for the dead fix-high-half stores and `s32 pad[4]` added; the step sign and the ±0xA0 ternary as if statements; the f14 clamp through `limit` | b041f538b | m7-retry33b |
| 12 | `func_8012478C` | ovl/st05/text_8011A194.c | frame-pad | 772 | changed | the flight family's form (st03 `func_801125F8`'s): `s16 limit`, `PL_WORK *pl`, an `SVECTOR here` for the dead fix-high-half stores and `s32 pad[4]` added; the step sign and the ±0xA0 ternary as if statements; the f14 clamp through `limit` | 6aa697e5d | m7-retry33b |
| 13 | `func_8010E248` | ovl/st09/text_8010A13C.c | reload-block | 128 | changed | `do { } while (0)` added round the f46/f4E stores (later: `y` as s32, 68966cb7d) | d5b87519a | m7-retry33a |
| 14 | `func_8010714C` | ovl/st0e/text_8010148C.c | frame-pad | 772 | changed | the flight family's form (st03 `func_801125F8`'s): `s16 limit`, `PL_WORK *pl`, an `SVECTOR here` for the dead fix-high-half stores and `s32 pad[4]` added; the step sign and the ±0xA0 ternary as if statements; the f14 clamp through `limit` | 0a10657fe | m7-retry33b |
| 15 | `func_8010011C` | ovl/st11/text.c | F354 | 360 | changed | early pointer `u32 *extra = &D_80109820[...]` added, read at the 0x50 store | ed00534e5 | m7-retry33a |
| 16 | `func_801019EC` | ovl/st12/text_801018E8.c | frame-pad, carry-temp | 284 | changed | `u8 pad[16]` added (its carry temp was already in the FUNCTIONAL body) | 8ba7b8bae | m7-retry33a |
| 17 | `func_80100CA0` | ovl/st13/text.c | addr-across-call | 316 | changed | pointer `StgTabRec *tab` added; local `res` dropped, both paths store `tab->f10` directly; the call takes `tab` | d9cd66a0d | m7-retry33a |
| 18 | `func_80110E1C` | ovl/st13/text_80110A10.c | parked-const | 472 | changed | parked `s16 turn = 0` added (f56 `+ turn`, `turn == 0 &&` test), `mode = rec->f09` switch local, `next` temp, `pl` assigned late, `rec->f09++` as `= rec->f09 + 1`, case 5-17 range restructured, `0x238U` (later: case 20 back to `rec->f09++`, 72d00ba0b); functest added | bd60db8bf | m7-retry33b |
| 19 | `func_801115E0` | ovl/st14/text_8010CB98.c | frame-pad | 772 | changed | the flight family's form (st03 `func_801125F8`'s): `s16 limit`, `PL_WORK *pl`, an `SVECTOR here` for the dead fix-high-half stores and `s32 pad[4]` added; the step sign and the ±0xA0 ternary as if statements; the f14 clamp through `limit` (functest added) | 93960bb60 | m7-retry33b |
| 20 | `func_8010E470` | ovl/st1a/text_8010C530.c | reload-block | 128 | changed | `do { } while (0)` added round the if/else and the f4E store (functest added) | d5b87519a | m7-retry33a |
| 21 | `func_80120950` | ovl/st1a/text_8011C870.c | frame-pad | 772 | changed | the flight family's form (st03 `func_801125F8`'s): `s16 limit`, `PL_WORK *pl`, an `SVECTOR here` for the dead fix-high-half stores and `s32 pad[4]` added; the step sign and the ±0xA0 ternary as if statements; the f14 clamp through `limit` (functest added) | 963b248ba | m7-retry33b |
| 22 | `func_80101DFC` | ovl/st1d/text.c | D7 | 268 | changed | typed pointer `St1dFx3E0 *fx = &rec->st1dFx` added; three raw `((u8 *)rec)[0x43A]` stores as `fx->f5A` | b537cec18 | m7-retry33a |
| 23 | `Game_run_frame_loop` | main/game.c | volatile | 628 | unchanged | wrapper removed only | 1798ccb63 | m7-retry33a |
| 24 | `Camera_aim_at_target` | main/camera.c | frame-pad | 308 | unchanged | wrapper removed only | 314b2541b | m7-retry33a |
| 25 | `func_80067D10` | main/memcard_save.c | frame-pad | 264 | unchanged | wrapper removed only | 072b180cb | m7-retry33a |
| 26 | `func_8010885C` | ovl/st03/near_actors.c | countdown-row | 364 | unchanged | wrapper removed only | e43515519 | m7-fakematch1 |
| 27 | `func_8010AA28` | ovl/st03/forest_script_dialog.c | D7 | 356 | unchanged | wrapper removed only | 8dbde9120 | m7-fakematch4 |
| 28 | `func_8010AB8C` | ovl/st03/forest_script_dialog.c | D7 | 368 | unchanged | wrapper removed only | 8dbde9120 | m7-fakematch4 |
| 29 | `func_80102E34` | ovl/st04/text.c | countdown-row | 364 | unchanged | wrapper removed only | e3349e032 | m7-fakematch2 |
| 30 | `func_8010CE38` | ovl/st05/text_8010C8A0.c | D7 | 396 | unchanged | wrapper removed only | 0382a2c52 | m7-fakematch4 |
| 31 | `func_8010E0D8` | ovl/st05/text_8010C8A0.c | countdown-row | 364 | unchanged | wrapper removed only | e43515519 | m7-fakematch1 |
| 32 | `func_8010A020` | ovl/st06/text_80107B94.c | countdown-row | 364 | unchanged | wrapper removed only (comments/blank lines differ); later: `sel` as s32 (formlint, 5bf45fd25) | ad179525c | m7-retry33a |
| 33 | `func_80114988` | ovl/st06/text_801142A8.c | frame-pad | 352 | unchanged | wrapper removed only (comments/blank lines differ) | d0de4e52a | m7-fakematch6 |
| 34 | `func_80116048` | ovl/st06/text_801142A8.c | D7 | 108 | unchanged | wrapper removed only (comments/blank lines differ) | 5e18fb3c9 | m7-retry33a |
| 35 | `func_801160B4` | ovl/st06/text_801142A8.c | D7 | 104 | unchanged | wrapper removed only (comments/blank lines differ) | 5e18fb3c9 | m7-retry33a |
| 36 | `func_80116294` | ovl/st06/text_801142A8.c | D7 | 112 | unchanged | wrapper removed only (comments/blank lines differ) | 5e18fb3c9 | m7-retry33a |
| 37 | `func_80116760` | ovl/st06/text_801142A8.c | D7 | 172 | unchanged | wrapper removed only (comments/blank lines differ) | ad179525c | m7-retry33a |
| 38 | `func_8011692C` | ovl/st06/text_801142A8.c | D7 | 104 | unchanged | wrapper removed only (comments/blank lines differ) | 5e18fb3c9 | m7-retry33a |
| 39 | `func_8010386C` | ovl/st08/text_80102498.c | countdown-row | 364 | unchanged | wrapper removed only | e43515519 | m7-fakematch1 |
| 40 | `func_80108D18` | ovl/st08/text_801077AC.c | parked-const | 472 | unchanged | wrapper removed only | 7f5607ee9 | m7-fakematch2 |
| 41 | `Stg_actor_reaction_begin` | ovl/st09/text_8010A13C.c | D7 | 180 | unchanged | wrapper removed only | f1e29cf97 | m7-fakematch1 |
| 42 | `func_8010E94C` | ovl/st09/text_8010A13C.c | D7 | 232 | unchanged | wrapper removed only | ad04dd18e | m7-retry33a |
| 43 | `func_801056F0` | ovl/st0a/text_80103168.c | countdown-row | 364 | unchanged | wrapper removed only | e3349e032 | m7-fakematch2 |
| 44 | `func_80107F78` | ovl/st0b/text_80101270.c | countdown-row | 364 | unchanged | wrapper removed only | ad179525c | m7-retry33a |
| 45 | `func_801028DC` | ovl/st0c/text.c | D7 | 388 | unchanged | wrapper removed only | 2e48bf2c7 | m7-retry33a |
| 46 | `Stg_entry_setup` | ovl/st0d/text.c | F354 | 364 | unchanged | wrapper removed only | 24bdfc028 | m7-fakematch2 |
| 47 | `func_80102068` | ovl/st0d/text.c | D7 | 256 | unchanged | wrapper removed only | 8b51a6ba5 | m7-fakematch3 |
| 48 | `func_801060A4` | ovl/st0d/text_80104C9C.c | countdown-row | 364 | unchanged | wrapper removed only | e43515519 | m7-fakematch1 |
| 49 | `func_80100B38` | ovl/st0e/text.c | D7 | 116 | unchanged | wrapper removed only | 61b029d7b | m7-fakematch3 |
| 50 | `Stg_actor_reaction_begin` | ovl/st0e/text_8010148C.c | D7 | 180 | unchanged | wrapper removed only | f1e29cf97 | m7-fakematch1 |
| 51 | `func_8010B6D0` | ovl/st0e/text_80109094.c | D7 | 208 | unchanged | wrapper removed only | 74eeb9278 | m7-fakematch4 |
| 52 | `Stg_entry_setup` | ovl/st0f/text.c | F354 | 324 | unchanged | wrapper removed only | 24bdfc028 | m7-fakematch2 |
| 53 | `func_80101C4C` | ovl/st0f/text.c | countdown-row | 364 | unchanged | wrapper removed only | e3349e032 | m7-fakematch2 |
| 54 | `func_80101F5C` | ovl/st10/text.c | D7 | 388 | unchanged | wrapper removed only | 712c142fa | m7-retry33a |
| 55 | `func_801022CC` | ovl/st11/text.c | countdown-row | 364 | unchanged | wrapper removed only | 712c142fa | m7-retry33a |
| 56 | `func_801027E0` | ovl/st12/text_801018E8.c | countdown-row | 364 | unchanged | wrapper removed only | e3349e032 | m7-fakematch2 |
| 57 | `func_80102280` | ovl/st13/text.c | frame-pad | 628 | unchanged | wrapper removed only | 314b2541b | m7-retry33a |
| 58 | `func_80107340` | ovl/st13/text_80104F90.c | D7 | 208 | unchanged | wrapper removed only | 74eeb9278 | m7-fakematch4 |
| 59 | `func_80109BEC` | ovl/st13/text_80104F90.c | countdown-row | 364 | unchanged | wrapper removed only | e43515519 | m7-fakematch1 |
| 60 | `func_8010F4A0` | ovl/st13/text_80104F90.c | D7 | 232 | unchanged | wrapper removed only | ad04dd18e | m7-retry33a |
| 61 | `Stg_entry_setup` | ovl/st14/text.c | F354 | 352 | unchanged | wrapper removed only | 24bdfc028 | m7-fakematch2 |
| 62 | `func_80103810` | ovl/st14/text_801011D4.c | D7 | 208 | unchanged | wrapper removed only | 74eeb9278 | m7-fakematch4 |
| 63 | `Stg_actor_reaction_begin` | ovl/st14/text_80108290.c | D7 | 180 | unchanged | wrapper removed only | f1e29cf97 | m7-fakematch1 |
| 64 | `func_8010E03C` | ovl/st14/text_8010CB98.c | D7 | 116 | unchanged | wrapper removed only | 7bc4aad08 | m7-fakematch3 |
| 65 | `Stg_entry_setup` | ovl/st15/text.c | F354 | 356 | unchanged | wrapper removed only | 24bdfc028 | m7-fakematch2 |
| 66 | `Stg_entry_setup` | ovl/st16/text.c | F354 | 356 | unchanged | wrapper removed only | 24bdfc028 | m7-fakematch2 |
| 67 | `Stg_entry_setup` | ovl/st17/text.c | F354 | 360 | unchanged | wrapper removed only | 24bdfc028 | m7-fakematch2 |
| 68 | `func_80108040` | ovl/st17/text_8010702C.c | addr-across-call | 748 | unchanged | wrapper removed only (comments/blank lines differ) | c5377f754 | m7-fakematch6 |
| 69 | `func_80108A28` | ovl/st17/text_8010702C.c | D7 | 256 | unchanged | wrapper removed only | 489217a4d | m7-fakematch2 |
| 70 | `func_80109334` | ovl/st17/text_80109334.c | addr-across-call | 1,000 | unchanged | wrapper removed only (comments/blank lines differ) | c5377f754 | m7-fakematch6 |
| 71 | `Stg_entry_setup` | ovl/st18/text.c | F354 | 356 | unchanged | wrapper removed only | 24bdfc028 | m7-fakematch2 |
| 72 | `func_80101B4C` | ovl/st19/text.c | countdown-row | 364 | unchanged | wrapper removed only | e43515519 | m7-fakematch1 |
| 73 | `func_80113048` | ovl/st19/text_80112D00.c | D7 | 236 | unchanged | wrapper removed only | f663fd630 | m7-fakematch5 |
| 74 | `func_80113134` | ovl/st19/text_80112D00.c | D7 | 188 | unchanged | wrapper removed only | 4c48c8e9e | m7-retry33a |
| 75 | `func_8011327C` | ovl/st19/text_80112D00.c | D7, addr-across-call | 212 | unchanged | wrapper removed only (comments/blank lines differ) | 4c48c8e9e | m7-retry33a |
| 76 | `func_80113930` | ovl/st19/text_80112D00.c | D7 | 180 | unchanged | wrapper removed only; later: three narrowing casts dropped (formlint, 5bf45fd25) | 4c48c8e9e | m7-retry33a |
| 77 | `func_80114CC0` | ovl/st19/text_801141F4.c | D7 | 236 | unchanged | wrapper removed only | f663fd630 | m7-fakematch5 |
| 78 | `func_80114DAC` | ovl/st19/text_801141F4.c | D7 | 180 | unchanged | wrapper removed only | 489217a4d | m7-fakematch2 |
| 79 | `func_8010A218` | ovl/st1a/text_80107D68.c | countdown-row | 364 | unchanged | wrapper removed only | e43515519 | m7-fakematch1 |
| 80 | `func_8010EB74` | ovl/st1a/text_8010C530.c | D7 | 232 | unchanged | wrapper removed only | ad04dd18e | m7-retry33a |
| 81 | `func_801031BC` | ovl/st1b/text_801022D4.c | countdown-row | 364 | unchanged | wrapper removed only | e43515519 | m7-fakematch1 |
| 82 | `Stg_entry_setup` | ovl/st1c/text.c | F354 | 324 | unchanged | wrapper removed only | 24bdfc028 | m7-fakematch2 |
| 83 | `func_801010C0` | ovl/st1c/text.c | countdown-row | 364 | unchanged | wrapper removed only | e3349e032 | m7-fakematch2 |
| 84 | `Stg_entry_setup` | ovl/st1d/text.c | F354 | 360 | unchanged | wrapper removed only | 24bdfc028 | m7-fakematch2 |
| 85 | `Stg_actor_reaction_begin` | ovl/st1d/text_8010A570.c | D7 | 180 | unchanged | wrapper removed only | f1e29cf97 | m7-fakematch1 |
| 86 | `Stg_actor_reaction_begin_alt` | ovl/st1d/text_8010F180.c | D7 | 180 | unchanged | wrapper removed only | f1e29cf97 | m7-fakematch1 |
| 87 | `Stg_entry_setup` | ovl/st1e/text.c | F354, addr-across-call | 368 | unchanged | wrapper removed only | 24bdfc028 | m7-fakematch2 |


## Candidates and proposed classes (ruling pending)

| function | unit | bytes | state | what it needs | source |
|---|---|---:|---|---|---|
| `func_80115F34` | st06/leashed_scene_actors | 116 | FUNCTIONAL (11 lines as written) | a **changed** body: `StgTabRec *tab_rec` formed at the top and held across the state handler and `func_80032488` (D7, an allowed class); byte-identical | `docs/hard/hard-m7-retry33c.md`, "FAKEMATCH candidates" |
| `func_80109DEC` | st0e/switches_and_objects | 1,084 | FUNCTIONAL, byte-identical as written (lane4, 6a440627b, not on master at BASE) | a new class **`narrow-copy`** (`w2 = v`, refused 2026-11-01); its other devices (frame-pad, addr-across-call, D7) are allowed | lane4 m7-bytepair2fix r1 report |
| `func_80105A5C` | st13/objects_and_actors | 1,084 | the same (lane4, 9e6655677) | `narrow-copy` | the same |
| `func_80101F2C` | st14/stage_objects | 1,084 | the same (lane4, 5a9b4af68) | `narrow-copy` | the same |
| `Table_lookup_entry` | main/model_tables | 444 | FUNCTIONAL, byte-identical as written | **two** refused forms, both to be admitted (or replaced by a byte-identical defined form): the **`MEMMAP_PTR` fixed game-variable address** store (refused 11-04 / 11-09) and **`table += 4` advanced before the call to `func_8002FE74`, the advanced address used after it** (refused 2026-11-09; the FUNCTIONAL note at `src/main/model_tables.c`) | m7-retry33a r1 report, Q3 |

**Stays FUNCTIONAL (excluded form), not a candidate:** `Cd_enqueue_4_id` (main/cd_loader, 188 B; retry33a r1 report, Q3). Its
body casts the first `CdRequest` member to `u32 *` and stores through indices into the following members: a walk across a record's
scalar members as an array, the excluded `bound-overrun` form (fmcensus1 review, finding 1). The row records retry33a Q3 only; it
enters no plan unless a defined byte-identical form is found.

The wider list of forms a ruling could admit (identical arms, the in-loop temp, the D10 comment, the UB groups) is
`docs/ruling-candidates.md`; it is not repeated here.

## Patch plan, answer "strict" (only unchanged bodies may be FAKEMATCH)

22 functions (11,364 B) go back to FUNCTIONAL: revert their promotion commit, keep every functest. One revert commit per promotion
commit (`d5b87519a` holds two functions), then `make check`, `make pc-check` and `build/pc/pc_functest --only NAME` per function.

- **Reverse-apply cleanly at BASE (13 commits, 13 functions):** `ab95814e4` (`func_8001A6DC`), `c150dee7c` (`Player_draw_mesh_parts`),
  `4015dabc8` (`func_80035C90`), `99fcba484` (`func_800433FC`), `6cae71d50` (`func_8004E750`), `4ed8f95d8` (`func_8004ECD0`),
  `1bb1a4744` (`Dbg_menu_step_special_weapon`; keep HEAD's `src/pc/functest/main.c`: the commit renamed the registry key), `318daacc1`
  (`func_800D8AE4`), `6944dd5a3` (`func_8010469C`), `8ba7b8bae` (`func_801019EC`), `b537cec18` (`func_80101DFC`), `d9cd66a0d`
  (`func_80100CA0`), `ed00534e5` (`func_8010011C`).
- **Conflict with a later commit on the same lines (8 commits, 9 functions):** `git revert --no-commit` and resolve to the FUNCTIONAL
  side. The five flight-family promotions `b041f538b` (st03 `func_801125F8`), `6aa697e5d` (st05 `func_8012478C`), `0a10657fe` (st0e
  `func_8010714C`), `93960bb60` (st14 `func_801115E0`), `963b248ba` (st1a `func_80120950`) and `bd60db8bf` (st13 `func_80110E1C`)
  meet `72d00ba0b` (the marker dates; `func_80110E1C`'s case 20). `268a788b0` (shl_0d `func_800D8988`) meets `575e2cc61` (the
  PS1-layout tags). `d5b87519a` (st09 `func_8010E248`, st1a `func_8010E470`) meets `68966cb7d` (st09's `y` as s32).
- **Functests kept:** `93960bb60`, `bd60db8bf` and `d5b87519a` added the functests (and `d5b87519a` wraps and a
  `tools/pc/configure_pc.py` line) for their functions: `git checkout HEAD -- src/pc tools/pc` before each of those revert commits, so
  only the game C goes back.
- The 65 unchanged rows stay FAKEMATCH. `make progress` moves 11,364 B from FAKEMATCH to FUNCTIONAL.

## Patch plan, answer "allow" (a body may be rewritten with allowed devices)

No revert: the 22 changed rows stay FAKEMATCH, and the rule text in `docs/lane-rules.md` ("FAKEMATCH") and `tools/fakematch.py`'s
docstring say that the body may be rewritten with the marked classes' devices, byte-identical, functest kept. One candidate is
promoted: st06 `func_80115F34` (116 B) in the `docs/hard/hard-m7-retry33c.md` form with `/* FAKEMATCH(D7): ... */`, its functest kept.
The other four rows above need their own class ruling either way: `narrow-copy` (3 × 1,084 B, marker only, after lane4 merges)
and `Table_lookup_entry` (444 B), a marker-only promotion only when both its forms (the `MEMMAP_PTR` constant and the early `table += 4`
across `func_8002FE74`) are admitted, or the early advance is replaced by a byte-identical defined form. `Cd_enqueue_4_id` (188 B)
stays FUNCTIONAL (excluded form, above).
