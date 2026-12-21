# m7-retry23b r1: stage FUNCTIONAL retries, st00 to st0a (decomp lane)

Lane decomp (mml-coder2), base `7aaac25e9`, no master merge, 2026-11-10. Pool: the `#ifdef NON_MATCHING` functions of st00..st0a,
sized from the asm, smallest first. Skipped: every file changed on `farmhits swfix lane3 lane4 lane6` or on this branch since master,
and the functions m7-retry22b tried. Each candidate was also checked against master's copy of its file. The st06 +0x4E0 handlers with
two or more passes are MATCHING there already (m7-ptrpass2/3), so they were not redone. That left 25 functions. None can go MATCHING
under the rulings up to "User 2026-11-10". Figures: `tools/diff.py FUNC --nonmatching --unit stXX/UNIT` (`--by-name` for trial forms).

## Tried with new forms (2)

| Function | Unit | Size | Forms and figures | Why it stays |
|---|---|---|---|---|
| st0a `func_8010AC9C` | text_80108794 | 316 | The current plain-field form is 38 lines off (368 / 316 B). `STG_SET_HALF_PAIR` over f328/f32A, f310/f312, f31C/f31E, f320.vx/vy, f320.vz/pad, f32C/f32E, f330/f332 and f334/f336, plus `STG_SET_SCALEZ_COLOUR(r, 0x200, 0)`, separate f6E/fB0/fB2 stores, and the word copy f80 → +0x348 written as `*(u32 *)&r->sub = r->f80` (measurement only): **2 lines (score 60)**, 316 / 316 B. Every other position of that copy statement gives 6 to 12 lines. | The original copies the word f80 into +0x348, over `StgSub.flags` (u16) and the bytes `f2` and `cnt`. That is a computed word over three fields. The 11-10 computed-pair macro covers two fields, and no ruling covers three. Question in the report. The 2-line slip also needs a permuter run. Family: st0c `func_80107C1C`, st10 `func_80107940`, st11 `func_80106558`. |
| st0a `func_80109364` | text_80108794 | 228 | No carry temps, packet stores in natural order [1]..[9]: 24 lines (score 1380). Asm store order [1],[2],[3],[5],[7],[9],[4],[8],[6]: 14 lines (score 1320), 232 / 228 B. | Only the refused carry temps (`fe`, `f8` read ahead of packet stores; 11-02) reach the asm's load placement. Moving the reads above the stores in their own statements is the 11-04 hoisted-read device. |

## Triaged against the rulings, no new form (23)

| Function | Unit | Size | Now (nonmatching) | Why it stays |
|---|---|---|---|---|
| st03 `func_8010D3E4`, `func_8010D400` | text_8010CD68 | 28, 192 | 1 line; 16 lines | They share a delay-slot `nop` at the entry boundary (`docs/hard-ptrorder.md`): a splat change, not a C form. |
| st06 `func_801160B4`, `func_8011692C`, `func_80116048`, `func_80116294` | leashed_scene_actors | 104..112 | 1 line each | One C call takes the +0x4E0 `StgTabRec` after `func_800322A8` (master's C). The 11-08 rule needs two or more C calls (11-10: merged `jal`s count, but these really have one call). D7. |
| st06 `func_80116760` | leashed_scene_actors | 172 | 3 lines | Same as above (one `func_80116A8C` call). |
| st06 `func_80115F34` | leashed_scene_actors | 116 | 11 lines | The +0x4E0 address is held in s1 across two calls for one pass (`func_80116AD4`). D7. |
| st06 `func_80115128` | leashed_scene_actors | 176 | MATCH (device) | Two word clears over f08..f0B and f0C..f0F. These need the 11-10 four-field constant macro, which doesn't exist yet (m7-d16macros1, lane6). Found work. |
| st06 `func_80113DE4` | talk_npc_13 | 188 | MATCH (device) | The f15C form is fine (master's MATCHING st00 `func_80106974` has the same `STG_SET_SCALEZ_COLOUR(…, 0x200, 0)` + `f15E = 0x4210`), and +0x44/+0x48 and state/f0B take the pair macros. But the 16 B frame gap (sp+0x10..0x1F, frame 0x28, ra at 0x24) has no sibling in its own file. In `talk_npc_13.c` the only other 0x28 frame is `func_80113548`, with s0..s3 at sp+0x10..0x1C. The siblings its comment names (`func_8011D2B4`, `func_8011D720`) are in `flyers_and_routes.c` (11-07 same-file rule). Question in the report. |
| st06 `func_801141EC` | text_80113EA0 | 188 | MATCH (device) | Twin of `func_80113DE4` with the same frame. Its file has one other function (`func_80113EA0`, 0x20 frame). Same question. |
| st05 `func_8012B948` | trial_opening | 204 | 8 lines | Its frame sibling is in st03 (cross-overlay sibling refused 11-04; same file required 11-07), and its read uses the mid-record extern D8 or an index past `Rec16[15]`. |
| st00 `func_8010648C` | text_801053B8 | 248 | MATCH (device) | One-field word view at +0x384, refused 2026-11-10. |
| st06 `func_80115BAC`, st0a `func_8010B938` | leashed_scene_actors, text_80108794 | 256 | MATCH (device); 18 lines | `pos` is copied whole to +0x364 (`*(StgPos *)((u8 *)r + 0x364) = r->pos`; st0a as two `lw`/`sw`), where StgRec has the separate fields f364/f366/f368. The field-by-field form misses by 18 lines. That is one whole-struct write through a view, and no ruling covers it. Question in the report. The f15C store is already the macro, and +0x34C is `r->sub.f4`. |
| st0a `func_8010B444` | text_80108794 | 260 | 7 lines | a0/s0 register choice in the tail (farm permuter found nothing: families10, retry8b), and word clears at +0x08/+0x0C over four byte fields need the four-field macro. |
| st06 `func_80110CFC` | charge_and_path_actors | 292 | MATCH (device) | The pointer word at +0x364 (`PS1_A(D_80125278) + f03 * 0x50`) over f364/f366 needs the 11-10 computed-pair macro (not yet in the tree). The rest map onto existing macros: +0x64, +0x330, +0x334, f354.x/y pairs, and the +0x36B byte. Found work. |
| st01 `Stg_entry_setup` | text | 340 | 9 lines | The `Stg_entry_setup` family: F354 early pointer, carry temp, and the memmap table constant, all refused (11-02, 11-03, 11-04). |
| st00 `func_80107060` | text_80106B10 | 352 | 21 lines | +0x308 address taken in the prologue for one store (`sw` to +0x30C) after calls: D7. Family of 7 (st09, st0e, st13, st14, st1a, st1d), all FUNCTIONAL. |
| st06 `func_80114988` | leashed_scene_actors | 352 | MATCH (device) | 0x10 unused frame bytes with no st06 sibling. |
| st09 `func_80105870` | ground_attacker | 356 | MATCH (device) | The word 0x1000 at +0x384 covers `pad384`, `f385`, `pad386` and `f387`, and the s16 at +0x38C lies in `pad388`. Both need new StgRec fields (stgrec.h is off limits for this task) and the four-field macro. The rest map onto the pair macros, `STG_SET_SCALEZ_COLOUR` and `StgWords35C`. Found work. |
| st0a `func_801056F0` | text_80103168 | 364 | 15 lines | One of the six countdowns kept FUNCTIONAL on 2026-11-07. |
| st05 `func_8012B788` | trial_opening | 372 | 60 lines | 16 B frame gap with no sibling. |
