# m7-retry8b: lane 3 stage FUNCTIONAL retries under the 11-01..11-03 rulings

Lane 3, task m7-retry8b r1, base `dd21bfb45`. The pool is the FUNCTIONALs in st17 `point_actors_shots.c`, `air_battle_timeline.c` and
`scene_text_groups.c`, st19 `proximity_actor_shots.c` and `cutscene_cues.c`, and st10 `npcs_and_shooters.c` and `walker_and_shots.c`.
`walker_and_shots.c` became busy, so st10 `Stg_intro_step` was not tried. Each function was checked against its logged device to see
whether a ruling from 2026-11-01..03 now allows the form. Family copies in free files were ported. Copies in files that another
lane changes (decomp, lane4, lane6, farmhits, swfix) are listed and left alone. Scores are `tools/diff.py --nonmatching` scores.

## Now MATCHING

| Function | Ruling | Note |
| --- | --- | --- |
| st17 `Stg_anim_palette_step` | 11-01 independent store order | st1d's one-store form. |
| st17 `Stg_shot_init` (was `func_801128C4`) | 11-01 independent store order | st10 `func_8010AF9C`'s form. Busy copies: st0a `func_801131C4`, st11 `func_801076F8`. |
| st17 `func_801105F8`, st19 `func_80109A38` | 10-26 typed sub-record view, `[]` struct extern | A typed u/v pair table and a record quad view. Busy copies: st10 `func_8010A584`, st06 `func_8011C0CC`, st0b `func_8010F3B8`. |
| st17 `func_80118578` | 11-03 non-const mask local (`lock_clear`) | `f448` is read as the `PL_WORK` field. |
| st10 `func_80107940`, st0c `func_80107C1C` | 11-01 store order; PS1-layout word clears per `stgrec.h` | st11 `func_80106558` matches with the same form (busy file). st0a `func_8010AC9C` does not match with this form (score 1857). |

## Closer FUNCTIONAL

| Function | Before → after | What is left / question |
| --- | --- | --- |
| st17 `func_80115C24` | 29 → 25 lines | The pod f1C/f20/f24 stores are now in the asm order (11-01). What is left is the CSE of the constant 1, plus a `level` pointer that no ruling covers (question). |
| st17 `func_80114060` | 67 → 62 lines | The scene test is now a switch where case 5 shares the default. What is left: zero is held in s7, and the table pointer is spilled. |
| st10 `func_801081EC` | score 5614 → 310 | The watched word is now a PS1-layout `s32`, with `u16` target and current. What is left: a 16-byte frame gap that no single sibling covers, and a single-use sub pointer (D7). |
| st10 `func_80107D4C`, st0c `func_80108028` | score 9735 → 0 | A typed sub-record base; with the `(u32)(s32)` shifts the PS1 code is byte-identical. It needs the heading `r->f56 + r->f320.vy` in a temp set before the turn call (inlined: score 400), a form no ruling covers, so it stays FUNCTIONAL (question). Busy copies: st0a `func_8010B0A8`, st11 `func_80106964`. |
| st17 `func_801114E4`, st19 `func_8010A924` | score 11095 → 3249 | Typed `StgRingRow` rows and an `SVECTOR` stack position, with the +0x98 width copied by `memcpy`. The asm frame is 0x58 and the C frame is 0x48: a 16-byte gap at 0x20..0x2F that no sibling covers (question). The rest is register allocation. Busy copies: st0a `func_80110AC4`, st0b `func_801102A4`. |
| st17 `func_80111780`, st19 `func_8010ABC0` | score 2340 → 2315 | Retyped to `StgRingRow` along with the siblings above. There is an 8-byte frame gap with no sibling (question). |
| st10 `func_801080E8`, st0c `func_801083C4` | score 1050 → 35 (17 → 7 lines) | The byte loop that cleared 0x08..0x0F is now two PS1-layout `u32` stores, as in the asm. After `move a0,s0`, the tail stores use a0 as their base where the asm uses s0, and no ruled form moves it. Of the variants (`&rec->f00` argument, an `SVECTOR *` local, early return, x/y/z locals), all stay at 35, and moving the stores before the position copy gives 1950. A 30-minute farm permuter run (job `16aql6qy`, 8 cores, 258,880 iterations) found nothing better than the start (permuter score 515). Busy copies: st0a `func_8010B444` (already word stores, 7 lines), st11 `func_80106D00`. |

## Retried, still FUNCTIONAL

| Function | Why it stays |
| --- | --- |
| st19 `func_80111458` | The matching form reads `Camera_view_offset_x` as a struct. That needs a struct extern for a main global, which is a question, not a ruled form. |
| st19 `func_80111B1C` | The best plain form is 23 lines off. The match needs `do {} while (0)`, which is a device (11-03). |
| st17 `func_80111AB8` | The plain form is 24 lines off (score 215). The match copies a pair of locals, which is refused. |
| st17 `func_8010787C` | A typed pointer with a single field use (D7). Its MATCHING siblings st0b `func_801028E8`/`func_80102F24`/`func_8010355C` and st17 `func_80109CA4` have a different shape. Question: does their form extend to this one? |
| st19 `func_8010B64C` family | Score 1937, unchanged. The asm frame is 0x48 and the C frame is 0x28; closing the gap needs an unused aggregate, which is refused (question). Copies: st03 `func_8011137C`, st05 `func_80123878`, st06 `func_8011FC94`, st08 `func_8010B0A0`, st0c `func_80109974`, st12 `func_80106F28`, st1b `func_8010A380`. |
| st10 `Stg_intro_step` | Not tried: `walker_and_shots.c` became busy. |
