# m7-devsweep1 (lane 4, r1, 2026-10-25): the device-lint sweep of master

The user's sweep (2026-10-25) of `devicelint --tree src` over master `09b1d462f` (+ the lane4jk fix): 646 findings. This task took the clear-cut rules first: **D2** self-assignments and cancelling
pairs (12 functions), **D4** parked constants (27), **D6** write-only locals (5), **D8** field-offset views (26 functions or file-level extern views). D5, D7, D9 and D10 are left for later tasks.

Per function, in order: (a) the plain form (`tools/diff.py`, `tools/formlint.py`); (b) one farm permuter run (`tools/permute_farm.py --where nfs`) for a device-free form; (c) demote to FUNCTIONAL: the C
in `#ifdef NON_MATCHING`, `INCLUDE_ASM` for the PS1 build, the device C stays as the PC body, and its byte identity at its merge (named in the comment) is the equivalence proof, so no new functest;
(d) a false positive: the rule is fixed, with a test, in `tools/devicelint.py`.

## Addendum 1 (the devicelint1 review), three `[tools]` commits with a test each
1. D10 accepts the sibling-frame-slot comment that D5 allows (`func_XXXXXXXX` named, the word `sibling`).
2. D6 counts a read in another declarator's initialiser of the same declaration (`s32 x = a->f00, y = x + 1;`).
3. D7 flags only provably stable address expressions (no variable subscript, no loaded pointer, no call): `p = &a->items[a->index]; advance(a); *p = 0;` is a snapshot.
Finding 4 (st12 `func_80103A74` extentlint) came with the master merge: `extentlint --range` is clean.
A fourth rule fix found while sweeping (outcome d, no function changed): D8 skipped `*(u8 *)&p->f0C + 1` (a dereferenced cast plus one is a value, not a byte pointer): 11 sites in 6 functions (st02, st05, st06, st15 x2, ...) vanished.
Census after the four fixes (before the sweep's own changes): 639 findings (646 before): D7 107 -> 100; D2, D4, D6 unchanged; D8 36 -> 36 findings in a set that lost the deref sites (the rest is the real byte pointers); D5, D9, D10 unchanged.

## Outcomes
(a) plain form matches, committed MATCHING; (b) the permuter found a device-free form; (c) FUNCTIONAL; (d) rule or comment fixed instead of the code.

| function | unit | rule | outcome | note |
|---|---|---|---|---|
| `func_800D8928` | shl_05/landing_shot | D2 | c | plain form 8 B short (the flags byte is loaded and stored back after the call); farm permuter best score 180, no hit |
| `func_800D935C` | shl_05/landing_shot | D2 | c | plain form 24 B short, 38 differing lines (score 1605: the original loads the position halfwords early and stores them back between the shifts of f1C..f24); farm permuter best 605; the other eight of the family have identical asm; later MATCHING (m7-selfstore1: STG_REWRITE_HALF, ruling 2026-11-08) |
| `func_80110070` | st00/scene_actors | D2 | c | family of func_800D935C (identical asm): same plain-form figures; the permuter run of the family's first member applies; later MATCHING (m7-selfstore1: STG_REWRITE_HALF, ruling 2026-11-08) |
| `func_80122764` | st05/stage_objects | D2 | c | family of func_800D935C (identical asm): same plain-form figures; the permuter run of the family's first member applies; later MATCHING (m7-selfstore2: STG_REWRITE_HALF, ruling 2026-11-08) |
| `func_8011DEA8` | st06/flyers_and_routes | D2 | c | family of func_800D935C (identical asm): same plain-form figures; the permuter run of the family's first member applies; later MATCHING (m7-selfstore1: STG_REWRITE_HALF, ruling 2026-11-08) |
| `func_80113878` | st09/slam_and_throwables | D2 | c | family of func_800D935C (identical asm): same plain-form figures; the permuter run of the family's first member applies; later MATCHING (m7-selfstore1: STG_REWRITE_HALF, ruling 2026-11-08) |
| `func_80112638` | st0a/shots_and_particles | D2 | c | family of func_800D935C (identical asm): same plain-form figures; the permuter run of the family's first member applies; later MATCHING (m7-selfstore2: STG_REWRITE_HALF, ruling 2026-11-08) |
| `func_80111558` | st0b/effects_and_shots | D2 | c | family of func_800D935C (identical asm): same plain-form figures; the permuter run of the family's first member applies; later MATCHING (m7-selfstore1: STG_REWRITE_HALF, ruling 2026-11-08) |
| `func_80102C7C` | st13/stage_entry_and_ruins_foes | D2 | c | family of func_800D935C (identical asm): same plain-form figures; the permuter run of the family's first member applies; later MATCHING (m7-selfstore2: STG_REWRITE_HALF, ruling 2026-11-08) |
| `func_801107AC` | st14/boss_and_lake_group | D2 | c | family of func_800D935C (identical asm): same plain-form figures; the permuter run of the family's first member applies; later MATCHING (m7-selfstore1: STG_REWRITE_HALF, ruling 2026-11-08) |
| `func_80110214` | st05/vertical_scene_actors | D2 | c | `sub++; sub--;` (the permuter's own no-op pair); the plain form scores 835, the farm permuter's best is 10 (not a match) |
| `func_8010B7A4` | st17/orbit_actor | D2 | c | `slot++; slot--;`; the plain form scores 225, the farm permuter's best is 80 (not a match) |
| `func_8011CF8C` | st05/stage_objects | D4 | a | the constant inline, matches |
| `func_80107C14` | st0a/roaming_npcs | D4 | a | the constant inline, matches |
| `func_80108FE0` | st0a/woods_boss | D4 | a | the constant inline, matches |
| `func_8010A95C` | st0b/effects_and_shots | D4 | a | the constant inline, matches |
| `func_80109114` | st0d/near_actors_and_awards | D4 | a | the constant inline, matches |
| `func_801026C0` | st17/spark_groups | D4 | a | the constant inline, matches |
| `func_8011119C` | st19/cutscene_cues | D4 | a | the constant inline, matches |
| `func_80100B84` | st1b/flutter_story_scenes | D4 | a | the constant inline, matches |
| `func_80108C88` | st0a/woods_boss | D4 | a | `fC - (8 + (r & 7))` with no constant local (plain `fC - 8 - (r & 7)` was 16 lines off, the grouped sum matches) |
| `func_8010A604` | st0b/effects_and_shots | D4 | a | `fC - (8 + (r & 7))` with no constant local (plain `fC - 8 - (r & 7)` was 16 lines off, the grouped sum matches) |
| `func_80108DBC` | st0d/near_actors_and_awards | D4 | a | `fC - (8 + (r & 7))` with no constant local (plain `fC - 8 - (r & 7)` was 16 lines off, the grouped sum matches) |
| `func_80102368` | st17/spark_groups | D4 | a | `fC - (8 + (r & 7))` with no constant local (plain `fC - 8 - (r & 7)` was 16 lines off, the grouped sum matches) |
| `func_8011277C` | st1a/ground_actors | D4 | b | plain was 4 lines off; the permuter's hit is the two stores in ascending offset order (f158 then the word at +0x15C), no local |
| `Logo_movie_upload` | logo/main | D4 | c | plain form 2 lines off; the farm permuter's score-0 form is the same device (a `new_var` holding the constant) |
| `func_800131FC` | main/game | D4 | c | plain form 21 lines off; the farm permuter's score-0 form is the same device (a `new_var` holding the constant) |
| `Cd_enqueue_7` | main/cd_loader | D4 | c | plain form 9 lines off; the farm permuter's score-0 form is the same device (a `new_var` holding the constant) |
| `func_80036C50` | main/fog_chase | D4 | c | plain form 2 lines off; the farm permuter's score-0 form is the same device (a `new_var` holding the constant) |
| `func_80039B80` | main/camera | D4 | c | plain form 3 lines off; the farm permuter's score-0 form is the same device (a `new_var` holding the constant) |
| `Camera_move_start_scene_hold` | main/camera | D4 | c | plain form 7 lines off; the farm permuter's score-0 form is the same device (a `new_var` holding the constant) |
| `Contact_carry_position` | main/collide_moji_hud | D4 | c | plain form 11 lines off; the farm permuter's score-0 form is the same device (a `new_var` holding the constant) |
| `func_8010CB1C` | st0a/woods_boss | D4 | c | plain form 2 lines off; the farm permuter's score-0 form is the same device (a `new_var` holding the constant) |
| `func_80105118` | st0b/scene_and_near_actors | D4 | c | the brightness-fill loop family: plain form 2 lines off (the constant is loaded after the counter); the farm permuter's score-0 form re-adds the local; m7-repromote1: do-while, `!= -1` and `--i >= 0` loop shapes also 2 lines off (11 lines for `!= -1`), the constant still loads after the counter; **MATCH in m7-stagesingle2 r4** (named constant local, user ruling 2026-11-01) |
| `func_8010BECC` | st0a/woods_boss | D4 | c | the brightness-fill loop family: plain form 4 lines off (the constant is loaded after the counter); same loop shape as func_80105118, whose permuter run applies; **MATCH in m7-stagesingle2 r4** (named constant local, user ruling 2026-11-01) |
| `func_801045F8` | st0b/scene_and_near_actors | D4 | c | the brightness-fill loop family: plain form 2 lines off (the constant is loaded after the counter); same loop shape as func_80105118, whose permuter run applies; **MATCH in m7-stagesingle2 r4** (named constant local, user ruling 2026-11-01) |
| `func_80101DF8` | st15/epilogue | D4 | c | the brightness-fill loop family: plain form 2 lines off (the constant is loaded after the counter); same loop shape as func_80105118, whose permuter run applies |
| `func_80119320` | st1a/foe_combat | D4 | c | the brightness-fill loop family: plain form 2 lines off (the constant is loaded after the counter); same loop shape as func_80105118, whose permuter run applies |
| `func_80119714` | st1a/foe_combat | D4 | c | the brightness-fill loop family: plain form 2 lines off (the constant is loaded after the counter); same loop shape as func_80105118, whose permuter run applies |
| `func_80107418` | st06/license_scene | D6 | a | the dead `u8 *arg0 = (u8 *)h;` removed, matches |
| `func_801004C4` | st1d/stage_entry_and_path_actor | D6 | a | the dead `u8 *arg0 = (u8 *)h;` removed, matches |
| `func_80100554` | st1d/stage_entry_and_path_actor | D6 | a | the dead `u8 *arg0 = (u8 *)h;` removed, matches |
| `func_801005E4` | st1d/stage_entry_and_path_actor | D6 | a | the dead `u8 *arg0 = (u8 *)h;` removed, matches |
| `func_8010FE4C` | st05/near_actors | D6 | d | the dead copy of the 16-byte position is the original's (removing it is 29 lines and 32 B off): an allowed unused read; its comment now says so |
| `func_80113FEC` | st00/ruin_objects | D8 | a | the halfword at +2 of a word field as a typed index `((s16 *)&r->f1C)[1]` (the byte pointer + a cast), matches |
| `func_80120268` | st05/stage_objects | D8 | a | the halfword at +2 of a word field as a typed index `((s16 *)&r->f1C)[1]` (the byte pointer + a cast), matches |
| `func_80120348` | st05/stage_objects | D8 | a | the halfword at +2 of a word field as a typed index `((s16 *)&r->f1C)[1]` (the byte pointer + a cast), matches |
| `func_80120434` | st05/stage_objects | D8 | a | the halfword at +2 of a word field as a typed index `((s16 *)&r->f1C)[1]` (the byte pointer + a cast), matches |
| `func_80114F48` | st06/leashed_scene_actors | D8 | c | the argument `&f2C8.f08` matched but is a 4-byte object where the callee touches 8 bytes (extentlint); the byte-offset form is D8, so FUNCTIONAL |
| `func_800D8D60` | shl_05/landing_shot | D8 | c | two byte stores at +0x96/+0x97 of the primitive at +0x90 (`p90->w` as bytes): the primitive's real layout (POLY-style, u/v/clut) needs a struct of its own, not started |
| `func_800D8FEC` | shl_05/landing_shot | D8 | c | two byte stores at +0x96/+0x97 of the primitive at +0x90 (`p90->w` as bytes): the primitive's real layout (POLY-style, u/v/clut) needs a struct of its own, not started |
| `func_800D8A6C` | shl_06/spread_shot | D8 | c | two byte stores at +0x96/+0x97 of the primitive at +0x90 (`p90->w` as bytes): the primitive's real layout (POLY-style, u/v/clut) needs a struct of its own, not started |
| `func_800D8E44` | shl_06/spread_shot | D8 | c | two byte stores at +0x96/+0x97 of the primitive at +0x90 (`p90->w` as bytes): the primitive's real layout (POLY-style, u/v/clut) needs a struct of its own, not started |
| `func_80112D10` | st0b/effects_and_shots | D8 | c | two byte stores at +0x96/+0x97 of the primitive at +0x90 (`p90->w` as bytes): the primitive's real layout (POLY-style, u/v/clut) needs a struct of its own, not started; **MATCH in m7-stagesingle2 r4** (typed `StgPosUV` view at +0x90, frame slot shared with sibling func_80113120, user ruling 2026-11-01) |
| `func_801046A0` | st19/near_actors_and_gun_foes | D8 | c | bytes of StgSub's halfwords (flags, f4, f6 high bytes): splitting the halfwords into byte fields is struct work for another commit |
| `func_80104E94` | st19/near_actors_and_gun_foes | D8 | c | bytes of StgSub's halfwords (flags, f4, f6 high bytes): splitting the halfwords into byte fields is struct work for another commit |
| `Moji_work_reset` | main/collide_moji_hud | D8 (file) | a | MojiSlot idx / w48 instead of the SlotHalf and SlotWord extern views; matches |
| `func_80105898` | st14/stage_objects | D8 (file) | a | one `Stg5A64Row` for D_80115A64 (val, h2, h4) instead of the Stg5A64Col views; matches |
| `func_8010C994, func_8010E514` | st17/point_actors_shots | D8 (file) | a | D_8011BE40[i].y/.z/.w of StgOfs instead of the D_8011BE42/44/46 views; matches |
| `func_801DB43C` | support/support_screen | D8 (file) | a | SupFlagRec.other of D_801DBE90 instead of D_801DBE94; matches |

## Findings of the permuter runs
- Every score-0 hit for a parked constant (`Logo_movie_upload`, `func_800131FC`, `Cd_enqueue_7`, `func_80036C50`, `func_80039B80`, `Camera_move_start_scene_hold`, `Contact_carry_position`, `func_8010CB1C`, `func_80105118`) is the same device with a new name (`int new_var; new_var = <constant>;`): the permuter cannot find a form without it. The one exception is `func_8011277C`: its hit is a statement-order swap (the two stores in ascending offset order), no local.
- `func_800D8928` (best score 180) and `func_800D935C` (605) have no hit; the nine-function pos family shares the second's asm.
- To demote a function whose `.s` was removed when it became C, add the `INCLUDE_ASM` line and run `configure.py --unit U --force-splat` (splat writes the function's `nonmatchings` `.s` again); `make` alone does not.

## Not done / for the orchestrator
- D5, D7, D9, D10 remain (D5 174 findings, D7 100, D9 109, D10 158; `devicelint --tree src`).
- The D8 struct work that would make the five `p90->w` functions and the st19 sub-record bytes MATCHING: the primitive at +0x88 of the shl_05/shl_06/st0b records (POLY-style x/y/u/v/clut), and byte fields for StgSub's halfwords. Both are struct commits of their own.
- No function in the three claimed-overlay lanes was skipped: no open claim covered a function of this list.

Resolved in m7-stageasm39: `func_801080AC`, `func_80104548`. Current MATCHING forms and proof: `docs/hard/hard-m7-stageasm39.md`.
