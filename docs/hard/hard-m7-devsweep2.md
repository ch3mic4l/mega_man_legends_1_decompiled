# m7-devsweep2 (lane 4, r1, 2026-10-25): the device-lint sweep of master, continued (D4 miss, D5, D7, D9, D10)

Continues `docs/hard/hard-m7-devsweep1.md` (which took D2/D4/D6/D8) over `devicelint --tree src`: 531 findings at the start of this task (D5 172, D7 100, D9 106, D10 153).
Range base: the master merge `359cd9866`. Per function: (a) the plain form (`tools/diff.py` MATCH) committed MATCHING; (c) demote to FUNCTIONAL: the C stays under
`#ifdef NON_MATCHING` as the PC body, `INCLUDE_ASM` for the PS1 build, `configure.py --unit U --force-splat` to write its `.s`; its byte identity at the merge
`359cd9866` (`make check` green there) is the equivalence proof, so no new functest. (d) a rule fixed instead of the code. Comments: D9 evidence is the asm's own instructions (below).

## The D4 miss (item 1)

`Stg_intro_step` (st10) parks `s16 turn = 0` (read in two statements: added to `f56` and tested `== 0`) and reads the state byte before the Player_work address `so cc1 schedules the load first`.
`devicelint` missed both: D4 only counted a constant local read exactly once, and D10 matched `scheduler`/`scheduling` but not `schedules`. Fixed in `[tools] 571a38687` with tests:
- **D4** now flags any never-changed numeric constant local read in more than one statement (a `const` local passes; a name or a comment no longer exempts it). Census after the rule fix: D4 0 -> 20.
- **D10** matches `cc1/the original/order schedules`, `schedules differently/like/ahead/earlier`, `load/prologue/store schedule` (D10 153 -> 205, 603 findings in all).
- Follow-up `[tools] 9f1444b44`: D10 leaves the game's *thread scheduler* and animation `N-frame size` alone (two false positives).
`Stg_intro_step` and its st08 sibling `func_80108D18` were demoted to FUNCTIONAL (outcome c; commits `c8dbe6977`, `237f9c932`), like the other functions the extended D4 listed. I did not record the plain form's diff size for them.
(I did not check whether the two copies the walkstops1 review named are still on master.)

## Outcome counts

(a) MATCHING plain forms: 24 function rows below; (c) FUNCTIONAL: 414 function rows below (some functions carry several findings).
(The outcomes below are as of r1; the r2 section at the end restores 64 of the D10 and 119 of the D5 demotions, and the rows say so.)
Census `devicelint --tree src`: 531 at the start -> 603 after the D4/D10 extension -> 12 at the end (D7 3, D10 9; the functions listed under *Not done*).

## Comment-only commits

- **D9** (narrow loop counters, 106 findings): each declaration got the asm's own instructions in its comment (`asm: `sll v0,s1,16; sra v0,v0,16` narrows the counter ... that an addiu steps`), found by a script over the built object. One counter had no such pair: func_8010F32C (st08) is FUNCTIONAL (`4927b625f`).
- **D10 rewordings**: narrow-type comments `kept s16: widening changes the register allocation and frame` now say `changes the code` (11 sites in st09, st0b, st0d, st0e, st13, st14, st1a, st1d; formlint's figures stay); the thread-scheduler comments in `game.c` (func_80012E98, func_80012F78) say so (a false positive).
- **formlint** (the touched functions' own findings, 25 files): each `PLAIN MATCHES` applied only after `tools/diff.py` still said MATCH; NEEDED sites without a comment got one with formlint's figures. `tools/formlint.py --range` is clean at the end.
- **extentlint**: `Save_image_build` (main), `func_80114460` (st00), `func_80105190` (st09), `func_8010295C` (st0b) were FUNCTIONAL-demoted for their views; the last three then had their stores rewritten on the enclosing record (`8d1dd9cbb`). `Save_image_build` still reports three `Player_work + 0x454/0x474/0x4F4` sites: `include/plwork.h` would need the fields (a shared header, not done).

## Table (every function changed by a code commit)

| function | unit | outcome | why | commit |
|---|---|---|---|---|
| Title_draw_lower_quads | main | c MATCHING at -G0 (D1 amendment 2026-10-28, sixteenth; was FUNCTIONAL) | devicelint D4, a zero parked in a local read eight times; m7-repromote3: plain form 27 differing lines, 480 vs 472 B (score 798) | 93f954d9e |
| func_80111718 | st00 | a MATCHING (stagerule1 F301: the st09 Stg_watch_init body, s8 views for the -1 stores; was c FUNCTIONAL) | devicelint D4, -1 parked in a local; m7-repromote3: plain form (0xFF constants in place of `none`): 43 differing lines, 244 vs 248 B | 3a3f60a8d |
| func_80100694 | st02 | c FUNCTIONAL | devicelint D4, constants parked in locals; m7-repromote3: plain form 12 differing lines (score 275) | b8ba5c4bf |
| func_801018DC | st02 | c FUNCTIONAL | devicelint D4, constants parked in locals; m7-repromote3: plain form 14 differing lines (score 70), 4 B longer; 2026-11-01 MATCHING (m7-stagesingle1-r1): the byte is re-read through f28 for the store instead of a pointer local, the masked value held in an int | b8ba5c4bf |
| func_80101CC0 | st02 | c FUNCTIONAL | devicelint D4, constants parked in locals; m7-repromote3: plain form (literal 2, one arm): 4 differing lines (score 220) | b8ba5c4bf |
| func_801047E0 | st07 | c FUNCTIONAL | devicelint D4, 1 parked in a local; m7-repromote3: plain form 27 differing lines (score 1010) | bd0bce93c |
| func_80108D18 | st08 | c FUNCTIONAL | devicelint D4/D10, a zero in an s16 local added and tested; m7-repromote3: plain form 46 differing lines, 440 vs 472 B (score 1053) | 237f9c932 |
| func_80111680 | st0a | c FUNCTIONAL | devicelint D4, a limit parked in a local; m7-repromote3: plain form 24 differing lines (score 1820) | 5a2de1e02 |
| Stg_intro_step | st10 | c FUNCTIONAL | devicelint D4/D10, the walkstops1 review's zero-in-an-s16-local form; m7-repromote3: plain form 46 differing lines, 440 vs 472 B (score 1053) | c8dbe6977 |
| func_801003A0 | st15 | c FUNCTIONAL | devicelint D4, a bit constant parked in a local; m7-repromote2: the literal `~2`/`2` form is 17 differing lines (andi 0xFD instead of the register mask) | c2ac9df38 |
| func_801003D8 | st16 | c FUNCTIONAL | devicelint D4, -3 parked in a local; m7-repromote2: the literal `~2` form is 9 differing lines, 68 vs 76 B (andi 0xFD instead of the register mask) | 49dcac35c |
| func_80113894 | st17 | c FUNCTIONAL | devicelint D4, the stride 2 parked in a local; m7-repromote3: plain form (literal 2): 7 differing lines, 468 vs 476 B (score 235) | 5b89cd8f0 |
| func_80105DD8 | st1a | c FUNCTIONAL | devicelint D4, constants parked in locals; m7-repromote3: plain form 12 differing lines, 148 vs 152 B (score 740) | 23b2e3b77 |
| func_8010693C | st1a | c FUNCTIONAL | devicelint D4, constants parked in locals; plain form (m7-repromote1): 9 lines differ, 140 vs 144 B (score 725) | 23b2e3b77 |
| func_8011BC80 | st1a | c FUNCTIONAL | devicelint D4, constants parked in locals; m7-repromote3: plain form 9 differing lines (score 625) | 23b2e3b77 |
| func_801022D4 | st1b | a MATCHING (plain form) | D4: the device dropped | 56ad297f6 |
| func_8010C3EC | st1b | a MATCHING (plain form) | D4: the device dropped | 56ad297f6 |
| Moji_draw_96_choice_cursor | main | a MATCHING (plain form) | D5: the device dropped | f3b0ec3d7 |
| func_80102224 | st03 | a MATCHING (plain form) | D5: the device dropped | 6d4385b49 |
| func_80112B58 | st05 | a MATCHING (plain form) | D5: the device dropped | 9cac24da9 |
| func_8010FCB4 | st06 | a MATCHING (plain form) | D5: the device dropped | 0888a8300 |
| func_8010F0A4 | st09 | a MATCHING (plain form) | D5: the device dropped | 46698a5a5 |
| func_80113D08 | st09 | a MATCHING (plain form) | D5: the device dropped | 46698a5a5 |
| func_8010058C | st0a | a MATCHING (plain form) | D5: the device dropped | 1b5d7af0c |
| func_8010E590 | st0a | a MATCHING (plain form) | D5: the device dropped | 1b5d7af0c |
| func_8010295C | st0b | a MATCHING (plain form) | D5: the device dropped | b7f94c6cb |
| func_8010D558 | st0b | a MATCHING (plain form) | D5: the device dropped | b7f94c6cb |
| func_80108E00 | st0e | a MATCHING (plain form) | D5: the device dropped | a2cc5f123 |
| func_8010E504 | st13 | a MATCHING (plain form) | D5: the device dropped | 677ca2afa |
| func_801137D0 | st13 | a MATCHING (plain form) | D5: the device dropped | 677ca2afa |
| func_80111EFC | st19 | a MATCHING (plain form) | D5: the device dropped | c9ff3a548 |
| func_8010F2CC | st1a | a MATCHING (plain form) | D5: the device dropped | bded7ac87 |
| func_80105914 | st1d | a MATCHING (plain form) | D5: the device dropped | 797b44ea1 |
| func_8010C024 | st1d | a MATCHING (plain form) | D5: the device dropped | 797b44ea1 |
| func_8010F1B8 | st09 | a MATCHING (plain form) | D5: the device dropped | c641da48b |
| func_8010FBF8 | st13 | a MATCHING (plain form) | D5: the device dropped | 2283e97ae |
| func_8010F3E0 | st1a | a MATCHING (plain form) | D5: the device dropped | dc5764b3e |
| func_8010FD0C | st13 | a MATCHING (plain form); FUNCTIONAL since devsweep3 r1 (D12 identical if/else arms, 6a42b4c80) | D5: the device dropped | fe0a12dbf |
| func_8011072C | st1a | a MATCHING (plain form) | D5: the device dropped | 6a5cc6c73 |
| Logo_scene_movie | logo | a MATCHING (r2: D5 re-triage) | the unused frame slot is shared with sibling functions named in its comment | 662b2325a |
| Logo_scene_wait | logo | a MATCHING (r2: D5 re-triage) | the unused frame slot is shared with sibling functions named in its comment | 662b2325a |
| func_8003234C | main | a MATCHING (r2: D5 re-triage) | the unused frame slot is shared with sibling functions named in its comment | e5ee529a2 |
| func_800323FC | main | a MATCHING (r2: D5 re-triage) | the unused frame slot is shared with sibling functions named in its comment | e5ee529a2 |
| Actor_anim_step_pose | main | a MATCHING (r2: D5 re-triage) | the unused frame slot is shared with sibling functions named in its comment | e5ee529a2 |
| Actor_bone_pose_build | main | c FUNCTIONAL | kept at r2: no other function in the unit or overlay family has this frame size and unused local area | e5ee529a2 |
| Sce_flag_test | main | a MATCHING (r2: D5 re-triage) | the unused frame slot is shared with sibling functions named in its comment | a3dac45ba |
| func_80037CD8 | main | c FUNCTIONAL | kept at r2: `12 * rec` formed as a local inside the loop (a value parked in a local) besides the pad | b621e071e |
| func_80038370 | main | c FUNCTIONAL | kept at r2: no other function in the unit or overlay family has this frame size and unused local area | b621e071e |
| func_800433FC | main | c FUNCTIONAL | kept at r2: no other function in the unit or overlay family has this frame size and unused local area | a2ea3cce9 |
| func_80044BA0 | main | a MATCHING (r2: D5 re-triage) | the unused frame slot is shared with sibling functions named in its comment | 58b2c8a5c |
| func_80045170 | main | a MATCHING (r2: D5 re-triage) | the unused frame slot is shared with sibling functions named in its comment | 58b2c8a5c |
| Contact_move_target | main | c FUNCTIONAL | kept at r2: no other function in the unit or overlay family has this frame size and unused local area | 1dd85b290 |
| func_80067D10 | main | c FUNCTIONAL | kept at r2: no other function in the unit or overlay family has this frame size and unused local area | 6bd6c4306 |
| func_800D8A7C | shl | c FUNCTIONAL | kept at r2: no other function in the unit or overlay family has this frame size and unused local area | 5184af7fe |
| func_800D8840 | shl | a MATCHING (r2: D5 re-triage) | the unused frame slot is shared with sibling functions named in its comment | 56bc074e6 |
| func_800D8894 | shl | c FUNCTIONAL | kept at r2: no other function in the unit or overlay family has this frame size and unused local area | 56bc074e6 |
| func_800D8AE4 | shl | c FUNCTIONAL | kept at r2: no other function in the unit or overlay family has this frame size and unused local area | 56bc074e6 |
| func_800D8854 | shl | c FUNCTIONAL | kept at r2: no other function in the unit or overlay family has this frame size and unused local area | 5fb0efb97 |
| func_800D8840 | shl | a MATCHING (r2: D5 re-triage) | the unused frame slot is shared with sibling functions named in its comment | 30c2346a5 |
| func_800D8A88 | shl | a MATCHING (r2: D5 re-triage); FUNCTIONAL since devsweep3 r1 (D12 identical if/else arms, 14c8ceece) | the unused frame slot is shared with sibling functions named in its comment | 979244880 |
| func_80101364 | st00 | a MATCHING (r2: D5 re-triage) | the unused frame slot is shared with sibling functions named in its comment | 1f64d4e9d |
| func_80101F7C | st00 | a MATCHING (r2: D5 re-triage) | the unused frame slot is shared with sibling functions named in its comment | 1f64d4e9d |
| func_80106218 | st00 | a MATCHING (r2: D5 re-triage) | the unused frame slot is shared with sibling functions named in its comment | a2a8aaec7 |
| func_8010F47C | st00 | a MATCHING (r2: D5 re-triage) | the unused frame slot is shared with sibling functions named in its comment | a526186b7 |
| func_8010F674 | st00 | a MATCHING (r2: D5 re-triage) | the unused frame slot is shared with sibling functions named in its comment | a526186b7 |
| func_8010F9F4 | st00 | a MATCHING (r2: D5 re-triage) | the unused frame slot is shared with sibling functions named in its comment | a526186b7 |
| func_80112E80 | st00 | c FUNCTIONAL | kept at r2: no other function in the unit or overlay family has this frame size and unused local area | d137f1555 |
| func_80112F70 | st00 | c FUNCTIONAL | kept at r2: no other function in the unit or overlay family has this frame size and unused local area | d137f1555 |
| func_80113354 | st00 | a MATCHING (r2: D5 re-triage) | the unused frame slot is shared with sibling functions named in its comment | d137f1555 |
| func_801164A8 | st00 | c FUNCTIONAL | kept at r2: no other function in the unit or overlay family has this frame size and unused local area | d137f1555 |
| func_80116750 | st00 | a MATCHING (r2: D5 re-triage) | the unused frame slot is shared with sibling functions named in its comment | d137f1555 |
| func_80119580 | st00 | c FUNCTIONAL | kept at r2: the sibling pad is shared, but extentlint wants `(u32)g << 5` and every unsigned spelling of the two palette shifts changes the code (st00 is 8 bytes smaller) | 2f8752f56 |
| func_80101B2C | st02 | a MATCHING (r2: D5 re-triage) | the unused frame slot is shared with sibling functions named in its comment | a5276b290 |
| func_80105AB8 | st02 | c FUNCTIONAL | kept at r2: no other function in the unit or overlay family has this frame size and unused local area | e5b2f996c |
| func_80105E60 | st02 | a MATCHING (r2: D5 re-triage) | the unused frame slot is shared with sibling functions named in its comment | e5b2f996c |
| func_8010AFC0 | st03 | c FUNCTIONAL | kept at r2: no other function in the unit or overlay family has this frame size and unused local area | fb8abd6bb |
| func_8010B444 | st03 | a MATCHING (r2: D5 re-triage) | the unused frame slot is shared with sibling functions named in its comment | 6a0a6f2cc |
| func_8010CD68 | st03 | a MATCHING (r2: D5 re-triage) | the unused frame slot is shared with sibling functions named in its comment | 0f709e696 |
| func_80112348 | st03 | a MATCHING (r2: D5 re-triage); FUNCTIONAL since devsweep3 r1 (D12 identical if/else arms, 58b308990) | the unused frame slot is shared with sibling functions named in its comment | d2ae1c142 |
| func_80112FF4 | st03 | a MATCHING (r2: D5 re-triage) | the unused frame slot is shared with sibling functions named in its comment | d2ae1c142 |
| func_80113188 | st03 | a MATCHING (r2: D5 re-triage) | the unused frame slot is shared with sibling functions named in its comment | d2ae1c142 |
| func_801134F4 | st03 | a MATCHING (stagerule1 F68) | the st00 one-store body with the parameter typed `StgAnim *`: one `sh`, no intermediate store | m7-stagerule1 |
| func_801061D8 | st04 | c FUNCTIONAL | kept at r2: the incremented step is read ahead of the stores in case 27 (an early read) besides the pad | 51cfdab87 |
| func_801083E4 | st04 | a MATCHING (r2: D5 re-triage) | the unused frame slot is shared with sibling functions named in its comment | 51cfdab87 |
| func_801085EC | st04 | a MATCHING (r2: D5 re-triage) | the unused frame slot is shared with sibling functions named in its comment | 51cfdab87 |
| func_80108D18 | st04 | a MATCHING (r2: D5 re-triage) | the unused frame slot is shared with sibling functions named in its comment | 51cfdab87 |
| func_80108EAC | st04 | a MATCHING (r2: D5 re-triage) | the unused frame slot is shared with sibling functions named in its comment | 51cfdab87 |
| func_8010901C | st04 | a MATCHING (r2: D5 re-triage) | the unused frame slot is shared with sibling functions named in its comment | 4182d8eb4 |
| func_80109BE8 | st04 | a MATCHING (r2: D5 re-triage) | the unused frame slot is shared with sibling functions named in its comment | 45d87bdc0 |
| func_80101330 | st05 | a MATCHING (r2: D5 re-triage) | the unused frame slot is shared with sibling functions named in its comment | 5d3143cab |
| func_801178EC | st05 | a MATCHING (r2: D5 re-triage) | the unused frame slot is shared with sibling functions named in its comment | e57d020c0 |
| func_80121D68 | st05 | a MATCHING (r2: D5 re-triage) | the unused frame slot is shared with sibling functions named in its comment | 8a00a016c |
| func_80121FDC | st05 | a MATCHING (r2: D5 re-triage) | the unused frame slot is shared with sibling functions named in its comment | 8a00a016c |
| func_8012237C | st05 | a MATCHING (r2: D5 re-triage) | the unused frame slot is shared with sibling functions named in its comment | 8a00a016c |
| func_801244DC | st05 | a MATCHING (r2: D5 re-triage); FUNCTIONAL since devsweep3 r1 (D12 identical if/else arms, 66e2cfedc) | the unused frame slot is shared with sibling functions named in its comment | 8a00a016c |
| func_80127610 | st05 | a MATCHING (r2: D5 re-triage) | the unused frame slot is shared with sibling functions named in its comment | 8a00a016c |
| func_801277A4 | st05 | a MATCHING (r2: D5 re-triage) | the unused frame slot is shared with sibling functions named in its comment | d9775b1a0 |
| func_80127D08 | st05 | a MATCHING (r2: D5 re-triage) | the unused frame slot is shared with sibling functions named in its comment | d9775b1a0 |
| func_80128B0C | st05 | a MATCHING (r2: D5 re-triage) | the unused frame slot is shared with sibling functions named in its comment | d9775b1a0 |
| func_801296D8 | st05 | a MATCHING (r2: D5 re-triage) | the unused frame slot is shared with sibling functions named in its comment | d9775b1a0 |
| func_8012B0B4 | st05 | a MATCHING (r2: D5 re-triage) | the unused frame slot is shared with sibling functions named in its comment | 98151a4f5 |
| func_80105D20 | st06 | c FUNCTIONAL | kept at r2: no other function in the unit or overlay family has this frame size and unused local area | 41982b6cc |
| func_80113DE4 | st06 | a MATCHING (r2: D5 re-triage) | the unused frame slot is shared with sibling functions named in its comment | 78243b999 |
| func_801141EC | st06 | a MATCHING (r2: D5 re-triage) | the unused frame slot is shared with sibling functions named in its comment | 51c1273cd |
| func_80114988 | st06 | c FUNCTIONAL | kept at r2: no other function in the unit or overlay family has this frame size and unused local area | 4fbebd22d |
| func_80119210 | st06 | a MATCHING (r2: D5 re-triage) | the unused frame slot is shared with sibling functions named in its comment | 82cabacf6 |
| func_801193A4 | st06 | a MATCHING (r2: D5 re-triage) | the unused frame slot is shared with sibling functions named in its comment | 82cabacf6 |
| func_8011B5F0 | st06 | a MATCHING (r2: D5 re-triage) | the unused frame slot is shared with sibling functions named in its comment | 82cabacf6 |
| func_8011D2B4 | st06 | a MATCHING (r2: D5 re-triage) | the unused frame slot is shared with sibling functions named in its comment | 82cabacf6 |
| func_8011D4AC | st06 | a MATCHING (r2: D5 re-triage); FUNCTIONAL since devsweep3 r1 (D12 identical if/else arms, ac82eec9c) | the unused frame slot is shared with sibling functions named in its comment | 82cabacf6 |
| func_8011D720 | st06 | a MATCHING (r2: D5 re-triage) | the unused frame slot is shared with sibling functions named in its comment | 91ee19d75 |
| func_8011DAC0 | st06 | a MATCHING (r2: D5 re-triage) | the unused frame slot is shared with sibling functions named in its comment | 91ee19d75 |
| func_80105034 | st07 | a MATCHING (r2: D5 re-triage) | the unused frame slot is shared with sibling functions named in its comment | 8867218e1 |
| func_8010CED8 | st08 | a MATCHING (r2: D5 re-triage) | the unused frame slot is shared with sibling functions named in its comment | f761928f9 |
| func_8010D06C | st08 | a MATCHING (r2: D5 re-triage) | the unused frame slot is shared with sibling functions named in its comment | f761928f9 |
| func_8010D260 | st08 | a MATCHING (r2: D5 re-triage) | the unused frame slot is shared with sibling functions named in its comment | f761928f9 |
| func_8010E064 | st08 | a MATCHING (r2: D5 re-triage) | the unused frame slot is shared with sibling functions named in its comment | f761928f9 |
| func_8010EC30 | st08 | a MATCHING (r2: D5 re-triage) | the unused frame slot is shared with sibling functions named in its comment | f761928f9 |
| Stg_anim_palette_step | st08 | a MATCHING (stagerule1 F68) | the st00 one-store body with the parameter typed `StgAnim *`: one `sh`, no intermediate store | m7-stagerule1 |
| func_80110C28 | st08 | a MATCHING (r2: D5 re-triage) | the unused frame slot is shared with sibling functions named in its comment | 1d661d24f |
| func_80112E7C | st09 | a MATCHING (r2: D5 re-triage) | the unused frame slot is shared with sibling functions named in its comment | 161096e11 |
| func_801130F0 | st09 | a MATCHING (r2: D5 re-triage) | the unused frame slot is shared with sibling functions named in its comment | 161096e11 |
| func_801131FC | st09 | a MATCHING (r2: D5 re-triage); FUNCTIONAL since devsweep3 r1 (D12 identical if/else arms, 9a3cc6386) | the unused frame slot is shared with sibling functions named in its comment | 161096e11 |
| func_80113490 | st09 | a MATCHING (r2: D5 re-triage) | the unused frame slot is shared with sibling functions named in its comment | 161096e11 |
| func_80119390 | st09 | a MATCHING (r2: D5 re-triage) | the unused frame slot is shared with sibling functions named in its comment | 1dfe20e28 |
| func_80119D6C | st09 | a MATCHING (r2: D5 re-triage) | the unused frame slot is shared with sibling functions named in its comment | 1dfe20e28 |
| func_80111EB0 | st0a | a MATCHING (r2: D5 re-triage) | the unused frame slot is shared with sibling functions named in its comment | ef60dffd6 |
| func_80112250 | st0a | a MATCHING (r2: D5 re-triage) | the unused frame slot is shared with sibling functions named in its comment | ef60dffd6 |
| Stg_anim_palette_step | st0b | a MATCHING (stagerule1 F68) | the st00 one-store body with the parameter typed `StgAnim *`: one `sh`, no intermediate store | m7-stagerule1 |
| func_8010E8DC | st0b | a MATCHING (r2: D5 re-triage) | the unused frame slot is shared with sibling functions named in its comment | 4a52618d3 |
| func_80110B5C | st0b | a MATCHING (r2: D5 re-triage) | the unused frame slot is shared with sibling functions named in its comment | 4a52618d3 |
| func_80110DD0 | st0b | a MATCHING (r2: D5 re-triage) | the unused frame slot is shared with sibling functions named in its comment | 4a52618d3 |
| func_80111170 | st0b | a MATCHING (r2: D5 re-triage) | the unused frame slot is shared with sibling functions named in its comment | 4a52618d3 |
| func_80113120 | st0b | a MATCHING (r2: D5 re-triage) | the unused frame slot is shared with sibling functions named in its comment | 41c749dba |
| func_80116228 | st0b | a MATCHING (r2: D5 re-triage) | the unused frame slot is shared with sibling functions named in its comment | 41c749dba |
| func_801185D4 | st0b | a MATCHING (r2: D5 re-triage) | the unused frame slot is shared with sibling functions named in its comment | 71689a730 |
| func_8010B6D8 | st0c | a MATCHING (r2: D5 re-triage) | the unused frame slot is shared with sibling functions named in its comment | dc44f5d37 |
| Stg_anim_palette_step | st0d | a MATCHING (r2: D5 re-triage) | the unused frame slot is shared with sibling functions named in its comment | c3d0cff38 |
| func_8010A010 | st0d | a MATCHING (r2: D5 re-triage) | the unused frame slot is shared with sibling functions named in its comment | c3d0cff38 |
| func_8010ABDC | st0d | a MATCHING (r2: D5 re-triage) | the unused frame slot is shared with sibling functions named in its comment | c3d0cff38 |
| func_80106E9C | st0e | a MATCHING (r2: D5 re-triage); FUNCTIONAL since devsweep3 r1 (D12 identical if/else arms, e653decd5) | the unused frame slot is shared with sibling functions named in its comment | fd20955a3 |
| func_80109DEC | st0e | a MATCHING (r2: D5 re-triage); FUNCTIONAL since m7-bytepair2fix r1 (6a440627b: the pad's only siblings are in other overlays, 11-04/11-07; also addr-across-call, a raw +0x2C pointer (D7) and a narrow copy; functest st0e_func_80109DEC) | current (m7-bytepair2fix r1): no same-file sibling covers the unused frame slot (its only twins are the other overlays' copies), so the pad is a refused device and the function is FUNCTIONAL; historical (r2): "the unused frame slot is shared with sibling functions named in its comment" | a0bf00d53 |
| func_8010D118 | st0e | a MATCHING (r2: D5 re-triage) | the unused frame slot is shared with sibling functions named in its comment | a0bf00d53 |
| func_8010BAC0 | st10 | a MATCHING (r2: D5 re-triage) | the unused frame slot is shared with sibling functions named in its comment | f709e00a5 |
| func_8010BC54 | st10 | a MATCHING (r2: D5 re-triage) | the unused frame slot is shared with sibling functions named in its comment | f709e00a5 |
| func_8010BE48 | st10 | a MATCHING (r2: D5 re-triage) | the unused frame slot is shared with sibling functions named in its comment | f709e00a5 |
| func_8010CC4C | st10 | a MATCHING (r2: D5 re-triage) | the unused frame slot is shared with sibling functions named in its comment | a55d979cc |
| func_8010D818 | st10 | a MATCHING (r2: D5 re-triage) | the unused frame slot is shared with sibling functions named in its comment | a55d979cc |
| func_80101618 | st12 | a MATCHING (r2: D5 re-triage) | the unused frame slot is shared with sibling functions named in its comment | 6600d9308 |
| func_801017AC | st12 | a MATCHING (r2: D5 re-triage) | the unused frame slot is shared with sibling functions named in its comment | 6600d9308 |
| func_801019EC | st12 | c FUNCTIONAL | kept at r2: no other function in the unit or overlay family has this frame size and unused local area | 8153c6e67 |
| func_80102280 | st13 | c FUNCTIONAL | kept at r2: a store order (x, y, z halfword copies) nothing in the logic explains besides the pad | 3302d100a |
| func_801024F4 | st13 | a MATCHING (r2: D5 re-triage) | the unused frame slot is shared with sibling functions named in its comment | 3302d100a |
| func_80102600 | st13 | c FUNCTIONAL | kept at r2: a store order and a late read of `f0D` besides the pad | 3302d100a |
| func_80102894 | st13 | a MATCHING (r2: D5 re-triage) | the unused frame slot is shared with sibling functions named in its comment | 3302d100a |
| func_80105A5C | st13 | a MATCHING (r2: D5 re-triage); FUNCTIONAL since m7-bytepair2fix r1 (9e6655677: the pad's only siblings are in other overlays, 11-04/11-07; also addr-across-call, a raw +0x2C pointer (D7) and a narrow copy; functest st13_func_80105A5C) | current (m7-bytepair2fix r1): no same-file sibling covers the unused frame slot (its only twins are the other overlays' copies), so the pad is a refused device and the function is FUNCTIONAL; historical (r2): "the unused frame slot is shared with sibling functions named in its comment" | b9791d329 |
| func_80108840 | st13 | a MATCHING (r2: D5 re-triage) | the unused frame slot is shared with sibling functions named in its comment | b9791d329 |
| func_8010BB8C | st13 | a MATCHING (r2: D5 re-triage) | the unused frame slot is shared with sibling functions named in its comment | b9791d329 |
| func_80101F2C | st14 | a MATCHING (r2: D5 re-triage); FUNCTIONAL since m7-bytepair2fix r1 (5a9b4af68: the pad's only siblings are in other overlays, 11-04/11-07; also addr-across-call, a raw +0x2C pointer (D7) and a narrow copy; functest st14_func_80101F2C) | current (m7-bytepair2fix r1): no same-file sibling covers the unused frame slot (its only twins are the other overlays' copies), so the pad is a refused device and the function is FUNCTIONAL; historical (r2): "the unused frame slot is shared with sibling functions named in its comment" | 2c64995c6 |
| func_80104808 | st14 | a MATCHING (r2: D5 re-triage) | the unused frame slot is shared with sibling functions named in its comment | 2c64995c6 |
| Stg_anim_palette_step | st14 | a MATCHING (r2: D5 re-triage) | the unused frame slot is shared with sibling functions named in its comment | cc1ddbe90 |
| func_8010FDB0 | st14 | a MATCHING (r2: D5 re-triage) | the unused frame slot is shared with sibling functions named in its comment | cc1ddbe90 |
| func_80110024 | st14 | a MATCHING (r2: D5 re-triage) | the unused frame slot is shared with sibling functions named in its comment | cc1ddbe90 |
| func_801103C4 | st14 | a MATCHING (r2: D5 re-triage) | the unused frame slot is shared with sibling functions named in its comment | cc1ddbe90 |
| func_80111330 | st14 | a MATCHING (r2: D5 re-triage); FUNCTIONAL since devsweep3 r1 (D12 identical if/else arms, 0d17d7446) | the unused frame slot is shared with sibling functions named in its comment | cc1ddbe90 |
| Stg_anim_palette_step | st15 | a MATCHING (r2: D5 re-triage) | the unused frame slot is shared with sibling functions named in its comment | 862a34d55 |
| Stg_anim_palette_step | st16 | a MATCHING (r2: D5 re-triage) | the unused frame slot is shared with sibling functions named in its comment | 0f05d4d7a |
| func_80108BD4 | st17 | a MATCHING (r2: D5 re-triage) | the unused frame slot is shared with sibling functions named in its comment | aa1a2f471 |
| Stg_anim_palette_step | st17 | a MATCHING (stagerule1 F68) | the st00 one-store body with the parameter typed `StgAnim *`: one `sh`, no intermediate store | m7-stagerule1 |
| func_80108F5C | st19 | a MATCHING (r2: D5 re-triage) | the unused frame slot is shared with sibling functions named in its comment | d076497be |
| func_8010C950 | st19 | a MATCHING (r2: D5 re-triage) | the unused frame slot is shared with sibling functions named in its comment | 39d996878 |
| func_8010D754 | st19 | a MATCHING (r2: D5 re-triage) | the unused frame slot is shared with sibling functions named in its comment | 39d996878 |
| func_8010E320 | st19 | a MATCHING (r2: D5 re-triage) | the unused frame slot is shared with sibling functions named in its comment | 39d996878 |
| func_8011DCD8 | st1a | a MATCHING (r2: D5 re-triage) | the unused frame slot is shared with sibling functions named in its comment | 03df3a211 |
| func_801206A0 | st1a | a MATCHING (r2: D5 re-triage); FUNCTIONAL since devsweep3 r1 (D12 identical if/else arms, 3a71b9b02) | the unused frame slot is shared with sibling functions named in its comment | 03df3a211 |
| func_80125B50 | st1a | a MATCHING (r2: D5 re-triage) | the unused frame slot is shared with sibling functions named in its comment | 2f7eed1c4 |
| Stg_anim_palette_step | st1a | a MATCHING (r2: D5 re-triage) | the unused frame slot is shared with sibling functions named in its comment | e5dded64c |
| func_8010B5D8 | st1b | a MATCHING (r2: D5 re-triage) | the unused frame slot is shared with sibling functions named in its comment | 348ad8328 |
| func_8010B76C | st1b | a MATCHING (r2: D5 re-triage) | the unused frame slot is shared with sibling functions named in its comment | 348ad8328 |
| Stg_anim_palette_step | st1d | a MATCHING (stagerule1 F68) | the st00 one-store body with the parameter typed `StgAnim *`: one `sh`, no intermediate store | m7-stagerule1 |
| func_8001F3C8 | main | c FUNCTIONAL (later MATCHING, 7f942c563: typed `StepWork` sub-record) | an address held in a pointer local across a call only to land in a saved register (D7); m7-repromote2: D7 pointer inlined: 22 differing lines, 436 vs 440 B; m7-d7conv1 (ruling 2026-10-26): stays FUNCTIONAL, typed `StepWork *` pointer with one field access (or passed whole): a single use | c47be737a |
| func_80114170 | st00 | c FUNCTIONAL | an address held in a pointer local across a call only to land in a saved register (D7); m7-repromote2: D7 pointer inlined: 16 differing lines, 500 vs 512 B; m7-d7conv1 (ruling 2026-10-26): stays FUNCTIONAL, raw `u8 *` pointer to one field, a single use: not a typed sub-record with 2+ field accesses | 9b3a1db60 |
| func_8010641C | st03 | c FUNCTIONAL | an address held in a pointer local across a call only to land in a saved register (D7); m7-d7conv1 (ruling 2026-10-26): stays FUNCTIONAL, typed `StgSub *` pointer with one field access (or passed whole): a single use | a54f7b092 |
| func_8010885C | st03 | c FUNCTIONAL | an address held in a pointer local across a call only to land in a saved register (D7); m7-repromote2: matches only with the pointer local (devicelint D7 on the pointer itself); inlined (measured on the st1c twin func_801010C0): 22 differing lines, 352 vs 364 B; m7-d7conv1 (ruling 2026-10-26): stays FUNCTIONAL, typed `StgSubTail *` pointer with one field access (or passed whole): a single use | a54f7b092 |
| func_8010AA28 | st03 | c FUNCTIONAL | an address held in a pointer local across a call only to land in a saved register (D7); m7-d7conv1 (ruling 2026-10-26): stays FUNCTIONAL, typed `StgSub *` pointer with one field access (or passed whole): a single use | 22ca1c77f |
| func_8010AB8C | st03 | c FUNCTIONAL | an address held in a pointer local across a call only to land in a saved register (D7); m7-d7conv1 (ruling 2026-10-26): stays FUNCTIONAL, typed `StgSub *` pointer with one field access (or passed whole): a single use | 22ca1c77f |
| func_80102E34 | st04 | c FUNCTIONAL | an address held in a pointer local across a call only to land in a saved register (D7); m7-repromote2: matches only with the pointer local (devicelint D7 on the pointer itself); inlined (measured on the st1c twin func_801010C0): 22 differing lines, 352 vs 364 B; m7-d7conv1 (ruling 2026-10-26): stays FUNCTIONAL, typed `StgSubTail *` pointer with one field access (or passed whole): a single use | eb2325092 |
| func_801090AC | st05 | c FUNCTIONAL | an address held in a pointer local across a call only to land in a saved register (D7); m7-d7conv1 (ruling 2026-10-26): stays FUNCTIONAL, typed `StgSub *` pointer with one field access (or passed whole): a single use | 5a2ba7eea |
| func_8010B438 | st05 | c FUNCTIONAL | an address held in a pointer local across a call only to land in a saved register (D7); m7-repromote2: D7 pointer inlined: 11 differing lines, 376 vs 388 B; m7-d7conv1 (ruling 2026-10-26): stays FUNCTIONAL, typed `StgSub *` pointer with one field access (or passed whole): a single use | 106f61307 |
| func_8010CE38 | st05 | c FUNCTIONAL | an address held in a pointer local across a call only to land in a saved register (D7); m7-repromote2: D7 pointer inlined: 10 differing lines, 384 vs 396 B; m7-d7conv1 (ruling 2026-10-26): stays FUNCTIONAL, typed `StgSub *` pointer with one field access (or passed whole): a single use | 2c52d0c28 |
| func_8010E0D8 | st05 | c FUNCTIONAL | an address held in a pointer local across a call only to land in a saved register (D7); m7-repromote2: matches only with the pointer local (devicelint D7 on the pointer itself); inlined (measured on the st1c twin func_801010C0): 22 differing lines, 352 vs 364 B; m7-d7conv1 (ruling 2026-10-26): stays FUNCTIONAL, typed `StgSubTail *` pointer with one field access (or passed whole): a single use | 2c52d0c28 |
| func_80108F6C | st06 | c FUNCTIONAL | an address held in a pointer local across a call only to land in a saved register (D7); m7-repromote2: D7 pointer inlined: 11 differing lines, 376 vs 388 B; m7-d7conv1 (ruling 2026-10-26): stays FUNCTIONAL, typed `StgSub *` pointer with one field access (or passed whole): a single use | 840d52342 |
| func_80117BF0 | st06 | c FUNCTIONAL | an address held in a pointer local across a call only to land in a saved register (D7); m7-repromote2: D7 pointer inlined: 19 differing lines, 504 vs 516 B; m7-d7conv1 (ruling 2026-10-26): stays FUNCTIONAL, raw `u8 *` pointer to one field, a single use: not a typed sub-record with 2+ field accesses | e96b1c080 |
| func_80120968 | st06 | c FUNCTIONAL | an address held in a pointer local across a call only to land in a saved register (D7); m7-repromote2: matches only with the pointer local (devicelint D7 on the pointer itself); the inlined form was not measured; m7-d7conv1 (ruling 2026-10-26): stays FUNCTIONAL, typed `StgSaved06 *` pointer with one field access (or passed whole): a single use | 3333ad9e2 |
| func_8010386C | st08 | c FUNCTIONAL | an address held in a pointer local across a call only to land in a saved register (D7); m7-repromote2: matches only with the pointer local (devicelint D7 on the pointer itself); inlined (measured on the st1c twin func_801010C0): 22 differing lines, 352 vs 364 B; m7-d7conv1 (ruling 2026-10-26): stays FUNCTIONAL, typed `StgSubTail *` pointer with one field access (or passed whole): a single use | c4469fd67 |
| Stg_turn_toward_player | st09 | c FUNCTIONAL | an address held in a pointer local across a call only to land in a saved register (D7); m7-d7conv1 (ruling 2026-10-26): stays FUNCTIONAL, typed `StgSub *` pointer with one field access (or passed whole): a single use | 91c22f941 |
| func_8010BED8 | st09 | c FUNCTIONAL | an address held in a pointer local across a call only to land in a saved register (D7); m7-repromote2: D7 pointer inlined: 4 differing lines, 264 vs 268 B; m7-d7conv1 (ruling 2026-10-26): stays FUNCTIONAL, raw `u8 *` pointer to one field, a single use: not a typed sub-record with 2+ field accesses | 24295c52d |
| func_8010D6EC | st09 | c FUNCTIONAL | an address held in a pointer local across a call only to land in a saved register (D7); m7-repromote2: D7 pointer inlined: 15 differing lines, 320 vs 332 B; m7-d7conv1 (ruling 2026-10-26): stays FUNCTIONAL, typed `StgSub *` pointer with one field access (or passed whole): a single use | 24295c52d |
| func_8010DB84 | st09 | c FUNCTIONAL | an address held in a pointer local across a call only to land in a saved register (D7); m7-repromote2: matches only with the pointer local (devicelint D7 on the pointer itself); the inlined form was not measured; m7-d7conv1 (ruling 2026-10-26): stays FUNCTIONAL, raw `u8 *` pointer to one field, a single use: not a typed sub-record with 2+ field accesses | 24295c52d |
| func_8010E94C | st09 | c FUNCTIONAL | an address held in a pointer local across a call only to land in a saved register (D7); m7-d7conv1 (ruling 2026-10-26): stays FUNCTIONAL, typed `StgSub *` pointer with one field access (or passed whole): a single use | 24295c52d |
| func_80116104 | st09 | c FUNCTIONAL | an address held in a pointer local across a call only to land in a saved register (D7); m7-repromote2: D7 pointer inlined: 21 differing lines, 212 vs 220 B; m7-d7conv1 (ruling 2026-10-26): stays FUNCTIONAL, raw `u8 *` pointer to one field, a single use: not a typed sub-record with 2+ field accesses | c12bb919c |
| func_801161E0 | st09 | c FUNCTIONAL | an address held in a pointer local across a call only to land in a saved register (D7); m7-repromote2: matches only with the pointer local (devicelint D7 on the pointer itself); the inlined form was not measured; m7-d7conv1 (ruling 2026-10-26): stays FUNCTIONAL, raw `u8 *` pointer to one field, a single use: not a typed sub-record with 2+ field accesses | c12bb919c |
| func_8011661C | st09 | c FUNCTIONAL | an address held in a pointer local across a call only to land in a saved register (D7); m7-repromote2: D7 pointer inlined: 2 differing lines; m7-d7conv1 (ruling 2026-10-26): stays FUNCTIONAL, raw `u8 *` pointer to one field, a single use: not a typed sub-record with 2+ field accesses | c12bb919c |
| func_80118DC0 | st09 | c FUNCTIONAL | an address held in a pointer local across a call only to land in a saved register (D7); m7-repromote2: D7 pointer inlined: 16 differing lines, 500 vs 512 B; m7-d7conv1 (ruling 2026-10-26): stays FUNCTIONAL, raw `u8 *` pointer to one field, a single use: not a typed sub-record with 2+ field accesses | a21aac249 |
| func_801029CC | st0a | c FUNCTIONAL | an address held in a pointer local across a call only to land in a saved register (D7); m7-repromote2: D7 pointer inlined: 11 differing lines, 376 vs 388 B; m7-d7conv1 (ruling 2026-10-26): stays FUNCTIONAL, typed `StgSub *` pointer with one field access (or passed whole): a single use | 8126d4316 |
| func_801056F0 | st0a | c FUNCTIONAL | an address held in a pointer local across a call only to land in a saved register (D7); m7-repromote2: matches only with the pointer local (devicelint D7 on the pointer itself); inlined (measured on the st1c twin func_801010C0): 22 differing lines, 352 vs 364 B; m7-d7conv1 (ruling 2026-10-26): stays FUNCTIONAL, typed `StgSubTail *` pointer with one field access (or passed whole): a single use | c1be108e2 |
| func_8010A350 | st0a | a MATCHING (stagerule1 F378: the famport3 typed `StgSub2E8` sub-record, three fields used: countdown, sound_timer twice; was c FUNCTIONAL) | an address held in a pointer local across a call only to land in a saved register (D7); m7-repromote2: D7 pointer inlined: 13 differing lines, 200 vs 212 B; m7-d7conv1 (ruling 2026-10-26): stays FUNCTIONAL, raw `u8 *` pointer to one field, a single use: not a typed sub-record with 2+ field accesses | 0e4b2b289 |
| func_8010E8A0 | st0a | c FUNCTIONAL | an address held in a pointer local across a call only to land in a saved register (D7); m7-d7conv1 (ruling 2026-10-26): stays FUNCTIONAL, raw `u16 *` pointer to one field, a single use: not a typed sub-record with 2+ field accesses | 0e4b2b289 |
| func_80103858 | st0b | c FUNCTIONAL | an address held in a pointer local across a call only to land in a saved register (D7); m7-repromote1: the plain form is 10 differing lines, 92 vs 104 bytes; m7-d7conv1 (ruling 2026-10-26): stays FUNCTIONAL, raw `u8 *` pointer to one field, a single use: not a typed sub-record with 2+ field accesses | 2f1160cd5 |
| func_80104364 | st0b | c FUNCTIONAL | an address held in a pointer local across a call only to land in a saved register (D7); m7-repromote2: D7 pointer inlined: 10 differing lines, 148 vs 160 B; m7-d7conv1 (ruling 2026-10-26): stays FUNCTIONAL, raw `u8 *` pointer to one field, a single use: not a typed sub-record with 2+ field accesses | 2f1160cd5 |
| func_80106278 | st0b | c FUNCTIONAL | an address held in a pointer local across a call only to land in a saved register (D7); m7-repromote2: D7 pointer inlined: 25 differing lines, 716 vs 728 B; m7-d7conv1 (ruling 2026-10-26): stays FUNCTIONAL, raw `u8 *` pointer to one field, a single use: not a typed sub-record with 2+ field accesses | 2f1160cd5 |
| func_80106E4C | st0b | c FUNCTIONAL | an address held in a pointer local across a call only to land in a saved register (D7); m7-repromote2: D7 pointer inlined: 9 differing lines, 280 vs 288 B; m7-d7conv1 (ruling 2026-10-26): stays FUNCTIONAL, raw `u8 *` pointer to one field, a single use: not a typed sub-record with 2+ field accesses | 2f1160cd5 |
| func_80107F78 | st0b | c FUNCTIONAL | an address held in a pointer local across a call only to land in a saved register (D7); m7-repromote2: matches only with the pointer local (devicelint D7 on the pointer itself); inlined (measured on the st1c twin func_801010C0): 22 differing lines, 352 vs 364 B; m7-d7conv1 (ruling 2026-10-26): stays FUNCTIONAL, typed `StgSubTail *` pointer with one field access (or passed whole): a single use | 2f1160cd5 |
| func_801028DC | st0c | c FUNCTIONAL | an address held in a pointer local across a call only to land in a saved register (D7); m7-repromote2: D7 pointer inlined: 11 differing lines, 376 vs 388 B; m7-d7conv1 (ruling 2026-10-26): stays FUNCTIONAL, typed `StgSub *` pointer with one field access (or passed whole): a single use | ceb5f675b |
| func_801072D0 | st0c | c FUNCTIONAL | an address held in a pointer local across a call only to land in a saved register (D7); m7-repromote2: D7 pointer inlined: 13 differing lines, 200 vs 212 B; m7-d7conv1 (ruling 2026-10-26): stays FUNCTIONAL, raw `u8 *` pointer to one field, a single use: not a typed sub-record with 2+ field accesses | 4a6e24c47; MATCHING in m7-famport3 (see hard-m7-famport3.md) |
| func_801060A4 | st0d | c FUNCTIONAL | an address held in a pointer local across a call only to land in a saved register (D7); m7-repromote2: matches only with the pointer local (devicelint D7 on the pointer itself); inlined (measured on the st1c twin func_801010C0): 22 differing lines, 352 vs 364 B; m7-d7conv1 (ruling 2026-10-26): stays FUNCTIONAL, typed `StgSubTail *` pointer with one field access (or passed whole): a single use | b57370699 |
| func_80102724 | st0e | c FUNCTIONAL | an address held in a pointer local across a call only to land in a saved register (D7); m7-repromote2: matches only with the pointer local (devicelint D7 on the pointer itself); the inlined form was not measured; m7-d7conv1 (ruling 2026-10-26): stays FUNCTIONAL, raw `u8 *` pointer to one field, a single use: not a typed sub-record with 2+ field accesses | 3c76816c7 |
| func_801028BC | st0e | MATCHING (m7-functd7) | was an address held in a pointer local across a call (D7); `p64` is now a typed `StgBytes64 *` reaching three fields (the +0x64/65/66 stores and the +0x66 test): byte-identical, no device | cc9991731 |
| func_80103710 | st0e | c FUNCTIONAL | an address held in a pointer local across a call only to land in a saved register (D7); m7-repromote2: D7 pointer inlined: 4 differing lines, 264 vs 268 B; m7-d7conv1 (ruling 2026-10-26): stays FUNCTIONAL, raw `u8 *` pointer to one field, a single use: not a typed sub-record with 2+ field accesses | 3c76816c7 |
| func_80104A80 | st0e | c FUNCTIONAL | an address held in a pointer local across a call only to land in a saved register (D7); m7-repromote2: matches only with the pointer local (devicelint D7 on the pointer itself); the inlined form was not measured; m7-d7conv1 (ruling 2026-10-26): stays FUNCTIONAL, raw `u8 *` pointer to one field, a single use: not a typed sub-record with 2+ field accesses | 3c76816c7 |
| func_80106380 | st0e | c FUNCTIONAL | an address held in a pointer local across a call only to land in a saved register (D7); m7-repromote2: D7 pointer inlined: 21 differing lines, 212 vs 220 B; m7-d7conv1 (ruling 2026-10-26): stays FUNCTIONAL, raw `u8 *` pointer to one field, a single use: not a typed sub-record with 2+ field accesses | 4848e66e1 |
| func_8010645C | st0e | c FUNCTIONAL | an address held in a pointer local across a call only to land in a saved register (D7); m7-repromote2: matches only with the pointer local (devicelint D7 on the pointer itself); the inlined form was not measured; m7-d7conv1 (ruling 2026-10-26): stays FUNCTIONAL, raw `u8 *` pointer to one field, a single use: not a typed sub-record with 2+ field accesses | 4848e66e1 |
| func_80106898 | st0e | c FUNCTIONAL | an address held in a pointer local across a call only to land in a saved register (D7); m7-repromote2: D7 pointer inlined: 2 differing lines; m7-d7conv1 (ruling 2026-10-26): stays FUNCTIONAL, raw `u8 *` pointer to one field, a single use: not a typed sub-record with 2+ field accesses | 4848e66e1 |
| func_8010A2A4 | st0e | c FUNCTIONAL | an address held in a pointer local across a call only to land in a saved register (D7); m7-repromote2: D7 pointer inlined: 29 differing lines, 808 vs 820 B; m7-d7conv1 (ruling 2026-10-26): stays FUNCTIONAL, raw `u8 *` pointer to one field, a single use: not a typed sub-record with 2+ field accesses | c1cafef43 |
| func_8010B6D0 | st0e | c FUNCTIONAL | an address held in a pointer local across a call only to land in a saved register (D7); m7-d7conv1 (ruling 2026-10-26): stays FUNCTIONAL, raw `u32 *` pointer to one field, a single use: not a typed sub-record with 2+ field accesses | c1cafef43 |
| Stg_obj_init_child | st0e | c FUNCTIONAL | an address held in a pointer local across a call only to land in a saved register (D7); m7-d7conv1 (ruling 2026-10-26): stays FUNCTIONAL, raw `u32 *` pointer to one field, a single use: not a typed sub-record with 2+ field accesses | c1cafef43; m7-repromote2: storing f2C directly instead of through the word_2c pointer is 12 lines off, 296 vs 308 B |
| func_80101C4C | st0f | c FUNCTIONAL | an address held in a pointer local across a call only to land in a saved register (D7); m7-repromote2: matches only with the pointer local (devicelint D7 on the pointer itself); inlined (measured on the st1c twin func_801010C0): 22 differing lines, 352 vs 364 B; m7-d7conv1 (ruling 2026-10-26): stays FUNCTIONAL, typed `StgSubTail *` pointer with one field access (or passed whole): a single use | 7438cd9cd |
| func_80103A74 | st0f | c FUNCTIONAL | an address held in a pointer local across a call only to land in a saved register (D7); m7-repromote2: matches only with the pointer local (devicelint D7 on the pointer itself); the inlined form was not measured; m7-d7conv1 (ruling 2026-10-26): stays FUNCTIONAL, typed `StgSub *` pointer with one field access (or passed whole): a single use | 7438cd9cd |
| func_80101F5C | st10 | c FUNCTIONAL | an address held in a pointer local across a call only to land in a saved register (D7); m7-repromote2: D7 pointer inlined: 11 differing lines, 376 vs 388 B; m7-d7conv1 (ruling 2026-10-26): stays FUNCTIONAL, typed `StgSub *` pointer with one field access (or passed whole): a single use | d7970e7b0 |
| func_80103010 | st10 | c FUNCTIONAL | an address held in a pointer local across a call only to land in a saved register (D7); m7-repromote2: matches only with the pointer local (devicelint D7 on the pointer itself); inlined (measured on the st1c twin func_801010C0): 22 differing lines, 352 vs 364 B; m7-d7conv1 (ruling 2026-10-26): stays FUNCTIONAL, typed `StgSubTail *` pointer with one field access (or passed whole): a single use | d7970e7b0 |
| func_80106FF4 | st10 | c FUNCTIONAL | an address held in a pointer local across a call only to land in a saved register (D7); m7-repromote2: D7 pointer inlined: 13 differing lines, 200 vs 212 B; m7-d7conv1 (ruling 2026-10-26): stays FUNCTIONAL, raw `u8 *` pointer to one field, a single use: not a typed sub-record with 2+ field accesses | a34cb3de8; MATCHING in m7-famport3 (see hard-m7-famport3.md) |
| func_80101218 | st11 | c FUNCTIONAL | an address held in a pointer local across a call only to land in a saved register (D7); m7-repromote2: D7 pointer inlined: 11 differing lines, 376 vs 388 B; m7-d7conv1 (ruling 2026-10-26): stays FUNCTIONAL, typed `StgSub *` pointer with one field access (or passed whole): a single use | ddcd4a8a1 |
| func_801022CC | st11 | c FUNCTIONAL | an address held in a pointer local across a call only to land in a saved register (D7); m7-repromote2: matches only with the pointer local (devicelint D7 on the pointer itself); inlined (measured on the st1c twin func_801010C0): 22 differing lines, 352 vs 364 B; m7-d7conv1 (ruling 2026-10-26): stays FUNCTIONAL, typed `StgSubTail *` pointer with one field access (or passed whole): a single use | ddcd4a8a1 |
| func_80105C0C | st11 | c FUNCTIONAL | an address held in a pointer local across a call only to land in a saved register (D7); m7-repromote2: D7 pointer inlined: 13 differing lines, 200 vs 212 B; m7-d7conv1 (ruling 2026-10-26): stays FUNCTIONAL, raw `u8 *` pointer to one field, a single use: not a typed sub-record with 2+ field accesses | 6e901d4d3; MATCHING in m7-famport3 (see hard-m7-famport3.md) |
| func_801027E0 | st12 | c FUNCTIONAL | an address held in a pointer local across a call only to land in a saved register (D7); m7-repromote2: matches only with the pointer local (devicelint D7 on the pointer itself); inlined (measured on the st1c twin func_801010C0): 22 differing lines, 352 vs 364 B; m7-d7conv1 (ruling 2026-10-26): stays FUNCTIONAL, typed `StgSubTail *` pointer with one field access (or passed whole): a single use | 16d4189af |
| func_8010103C | st13 | c FUNCTIONAL | an address held in a pointer local across a call only to land in a saved register (D7); m7-repromote2: matches only with the pointer local (devicelint D7 on the pointer itself); the inlined form was not measured; m7-d7conv1 (ruling 2026-10-26): stays FUNCTIONAL, raw `u8 *` pointer to one field, a single use: not a typed sub-record with 2+ field accesses | 827d7cce7 |
| func_80101A84 | st13 | c FUNCTIONAL | an address held in a pointer local across a call only to land in a saved register (D7); m7-d7conv1 (ruling 2026-10-26): stays FUNCTIONAL, raw `u8 *` pointer to one field, a single use: not a typed sub-record with 2+ field accesses | 827d7cce7 |
| func_80103B44 | st13 | c FUNCTIONAL | an address held in a pointer local across a call only to land in a saved register (D7); m7-repromote2: D7 pointer inlined: 21 differing lines, 212 vs 220 B; m7-d7conv1 (ruling 2026-10-26): stays FUNCTIONAL, raw `u8 *` pointer to one field, a single use: not a typed sub-record with 2+ field accesses | 827d7cce7 |
| func_80103C20 | st13 | c FUNCTIONAL | an address held in a pointer local across a call only to land in a saved register (D7); m7-repromote2: matches only with the pointer local (devicelint D7 on the pointer itself); the inlined form was not measured; m7-d7conv1 (ruling 2026-10-26): stays FUNCTIONAL, raw `u8 *` pointer to one field, a single use: not a typed sub-record with 2+ field accesses | 827d7cce7 |
| func_8010405C | st13 | c FUNCTIONAL | an address held in a pointer local across a call only to land in a saved register (D7); m7-repromote2: D7 pointer inlined: 2 differing lines; m7-d7conv1 (ruling 2026-10-26): stays FUNCTIONAL, raw `u8 *` pointer to one field, a single use: not a typed sub-record with 2+ field accesses | 827d7cce7 |
| func_80105F14 | st13 | c FUNCTIONAL | an address held in a pointer local across a call only to land in a saved register (D7); m7-repromote2: D7 pointer inlined: 29 differing lines, 808 vs 820 B; m7-d7conv1 (ruling 2026-10-26): stays FUNCTIONAL, raw `u8 *` pointer to one field, a single use: not a typed sub-record with 2+ field accesses | a370636fc |
| func_80107340 | st13 | c FUNCTIONAL | an address held in a pointer local across a call only to land in a saved register (D7); m7-d7conv1 (ruling 2026-10-26): stays FUNCTIONAL, raw `u32 *` pointer to one field, a single use: not a typed sub-record with 2+ field accesses | a370636fc |
| func_80109BEC | st13 | c FUNCTIONAL | an address held in a pointer local across a call only to land in a saved register (D7); m7-repromote2: matches only with the pointer local (devicelint D7 on the pointer itself); inlined (measured on the st1c twin func_801010C0): 22 differing lines, 352 vs 364 B; m7-d7conv1 (ruling 2026-10-26): stays FUNCTIONAL, typed `StgSubTail *` pointer with one field access (or passed whole): a single use | a370636fc |
| func_8010C0DC | st13 | c FUNCTIONAL | an address held in a pointer local across a call only to land in a saved register (D7); m7-repromote2: D7 pointer inlined: 21 differing lines, 344 vs 352 B; m7-d7conv1 (ruling 2026-10-26): stays FUNCTIONAL, raw `u8 *` pointer to one field, a single use: not a typed sub-record with 2+ field accesses | a370636fc |
| func_8010C93C | st13 | c FUNCTIONAL | an address held in a pointer local across a call only to land in a saved register (D7); m7-repromote2: matches only with the pointer local (devicelint D7 on the pointer itself); the inlined form was not measured; m7-d7conv1 (ruling 2026-10-26): stays FUNCTIONAL, raw `u8 *` pointer to one field, a single use: not a typed sub-record with 2+ field accesses | a370636fc |
| func_8010EC98 | st13 | c FUNCTIONAL | an address held in a pointer local across a call only to land in a saved register (D7); m7-repromote2: matches only with the pointer local (devicelint D7 on the pointer itself); the inlined form was not measured; m7-d7conv1 (ruling 2026-10-26): stays FUNCTIONAL, raw `u8 *` pointer to one field, a single use: not a typed sub-record with 2+ field accesses | 836717c58 |
| func_8010F4A0 | st13 | c FUNCTIONAL | an address held in a pointer local across a call only to land in a saved register (D7); m7-d7conv1 (ruling 2026-10-26): stays FUNCTIONAL, typed `StgSub *` pointer with one field access (or passed whole): a single use | 836717c58 |
| Stg_obj_init_child | st13 | c FUNCTIONAL | an address held in a pointer local across a call only to land in a saved register (D7); m7-d7conv1 (ruling 2026-10-26): stays FUNCTIONAL, raw `u32 *` pointer to one field, a single use: not a typed sub-record with 2+ field accesses | 836717c58; m7-repromote2: storing f2C directly instead of through the word_2c pointer is 12 lines off, 296 vs 308 B |
| func_801023E4 | st14 | c FUNCTIONAL | an address held in a pointer local across a call only to land in a saved register (D7); m7-repromote2: D7 pointer inlined: 29 differing lines, 808 vs 820 B; m7-d7conv1 (ruling 2026-10-26): stays FUNCTIONAL, raw `u8 *` pointer to one field, a single use: not a typed sub-record with 2+ field accesses | aeb2e5d75 |
| func_80103810 | st14 | c FUNCTIONAL | an address held in a pointer local across a call only to land in a saved register (D7); m7-d7conv1 (ruling 2026-10-26): stays FUNCTIONAL, raw `u32 *` pointer to one field, a single use: not a typed sub-record with 2+ field accesses | aeb2e5d75 |
| Stg_obj_init_child | st14 | c FUNCTIONAL | an address held in a pointer local across a call only to land in a saved register (D7); m7-d7conv1 (ruling 2026-10-26): stays FUNCTIONAL, raw `u32 *` pointer to one field, a single use: not a typed sub-record with 2+ field accesses | aeb2e5d75; m7-repromote2: storing f2C directly instead of through the word_2c pointer is 12 lines off, 296 vs 308 B |
| func_801087E0 | st14 | c FUNCTIONAL | an address held in a pointer local across a call only to land in a saved register (D7); m7-repromote2: D7 pointer inlined: 21 differing lines, 344 vs 352 B; m7-d7conv1 (ruling 2026-10-26): stays FUNCTIONAL, raw `u8 *` pointer to one field, a single use: not a typed sub-record with 2+ field accesses | 6a3138dbd |
| func_8010A02C | st14 | c FUNCTIONAL | an address held in a pointer local across a call only to land in a saved register (D7); m7-repromote2: D7 pointer inlined: 4 differing lines, 264 vs 268 B; m7-d7conv1 (ruling 2026-10-26): stays FUNCTIONAL, raw `u8 *` pointer to one field, a single use: not a typed sub-record with 2+ field accesses | 6a3138dbd |
| func_8010B39C | st14 | c FUNCTIONAL | an address held in a pointer local across a call only to land in a saved register (D7); m7-repromote2: matches only with the pointer local (devicelint D7 on the pointer itself); the inlined form was not measured; m7-d7conv1 (ruling 2026-10-26): stays FUNCTIONAL, raw `u8 *` pointer to one field, a single use: not a typed sub-record with 2+ field accesses | 6a3138dbd |
| func_8010BCD8 | st14 | c FUNCTIONAL | an address held in a pointer local across a call only to land in a saved register (D7); m7-repromote2: matches only with the pointer local (devicelint D7 on the pointer itself); the inlined form was not measured; m7-d7conv1 (ruling 2026-10-26): stays FUNCTIONAL, raw `u8 *` pointer to one field, a single use: not a typed sub-record with 2+ field accesses | 6a3138dbd |
| func_8010E03C | st14 | c FUNCTIONAL | an address held in a pointer local across a call only to land in a saved register (D7); m7-repromote2: D7 pointer inlined: 11 differing lines, 108 vs 116 B; m7-d7conv1 (ruling 2026-10-26): stays FUNCTIONAL, raw `u8 *` pointer to one field, a single use: not a typed sub-record with 2+ field accesses | 53486d6b2 |
| func_8010F7BC | st14 | c FUNCTIONAL | an address held in a pointer local across a call only to land in a saved register (D7); m7-repromote2: D7 pointer inlined: 16 differing lines, 192 vs 204 B; m7-d7conv1 (ruling 2026-10-26): stays FUNCTIONAL, raw `u8 *` pointer to one field, a single use: not a typed sub-record with 2+ field accesses | 53486d6b2 |
| func_8010787C | st17 | c FUNCTIONAL | an address held in a pointer local across a call only to land in a saved register (D7); m7-repromote2: D7 pointer inlined: 11 differing lines, 108 vs 116 B; m7-d7conv1 (ruling 2026-10-26): stays FUNCTIONAL, raw `u8 *` pointer to one field, a single use: not a typed sub-record with 2+ field accesses | b8b985453 |
| func_80101B4C | st19 | c FUNCTIONAL | an address held in a pointer local across a call only to land in a saved register (D7); m7-repromote2: matches only with the pointer local (devicelint D7 on the pointer itself); inlined (measured on the st1c twin func_801010C0): 22 differing lines, 352 vs 364 B; m7-d7conv1 (ruling 2026-10-26): stays FUNCTIONAL, typed `StgSubTail *` pointer with one field access (or passed whole): a single use | f03c6a908 |
| func_80113460 | st19 | c FUNCTIONAL | an address held in a pointer local across a call only to land in a saved register (D7); m7-repromote2: D7 pointer inlined: 12 differing lines, 120 vs 132 B; m7-d7conv1 (ruling 2026-10-26): stays FUNCTIONAL, raw `u8 *` pointer to one field, a single use: not a typed sub-record with 2+ field accesses | 5034e1a54 |
| func_80113930 | st19 | c FUNCTIONAL | an address held in a pointer local across a call only to land in a saved register (D7); m7-repromote2: matches only with the pointer local (devicelint D7 on the pointer itself); the inlined form was not measured; m7-d7conv1 (ruling 2026-10-26): stays FUNCTIONAL, raw `u8 *` pointer to one field, a single use: not a typed sub-record with 2+ field accesses | 5034e1a54 |
| func_8010D124 | st1a | c FUNCTIONAL | an address held in a pointer local across a call only to land in a saved register (D7); m7-repromote2: D7 pointer inlined: 21 differing lines, 344 vs 352 B; m7-d7conv1 (ruling 2026-10-26): stays FUNCTIONAL, raw `u8 *` pointer to one field, a single use: not a typed sub-record with 2+ field accesses | eb5d5b5ce |
| func_8010DDAC | st1a | c FUNCTIONAL | an address held in a pointer local across a call only to land in a saved register (D7); m7-repromote2: matches only with the pointer local (devicelint D7 on the pointer itself); the inlined form was not measured; m7-d7conv1 (ruling 2026-10-26): stays FUNCTIONAL, raw `u8 *` pointer to one field, a single use: not a typed sub-record with 2+ field accesses | eb5d5b5ce |
| func_8010EB74 | st1a | c FUNCTIONAL | an address held in a pointer local across a call only to land in a saved register (D7); m7-d7conv1 (ruling 2026-10-26): stays FUNCTIONAL, typed `StgSub *` pointer with one field access (or passed whole): a single use | eb5d5b5ce |
| func_80116C10 | st1a | c FUNCTIONAL | an address held in a pointer local across a call only to land in a saved register (D7); m7-repromote2: matches only with the pointer local (devicelint D7 on the pointer itself); the inlined form was not measured; m7-d7conv1 (ruling 2026-10-26): stays FUNCTIONAL, raw `u8 *` pointer to one field, a single use: not a typed sub-record with 2+ field accesses | 80c75b1de |
| func_80117658 | st1a | c FUNCTIONAL | an address held in a pointer local across a call only to land in a saved register (D7); m7-d7conv1 (ruling 2026-10-26): stays FUNCTIONAL, raw `u8 *` pointer to one field, a single use: not a typed sub-record with 2+ field accesses | 80c75b1de |
| func_801010C0 | st1c | c FUNCTIONAL | an address held in a pointer local across a call only to land in a saved register (D7); m7-repromote2: matches only with the pointer local (devicelint D7 on the pointer itself); inlined (measured on the st1c twin func_801010C0): 22 differing lines, 352 vs 364 B; m7-d7conv1 (ruling 2026-10-26): stays FUNCTIONAL, typed `StgSubTail *` pointer with one field access (or passed whole): a single use | b36afecc6 |
| func_8010253C | st1d | c FUNCTIONAL | an address held in a pointer local across a call only to land in a saved register (D7); m7-repromote2: D7 pointer inlined: 13 differing lines, 228 vs 216 B; m7-d7conv1 (ruling 2026-10-26): stays FUNCTIONAL, raw `u8 *` pointer to one field, a single use: not a typed sub-record with 2+ field accesses | 830b1b6a4 |
| func_80108670 | st1d | c FUNCTIONAL | an address held in a pointer local across a call only to land in a saved register (D7); m7-repromote2: matches only with the pointer local (devicelint D7 on the pointer itself); the inlined form was not measured; m7-d7conv1 (ruling 2026-10-26): stays FUNCTIONAL, raw `u8 *` pointer to one field, a single use: not a typed sub-record with 2+ field accesses | 6f535c88f |
| func_8010965C | st1d | c FUNCTIONAL | an address held in a pointer local across a call only to land in a saved register (D7); m7-repromote2: D7 pointer inlined: 4 differing lines, 264 vs 268 B; m7-d7conv1 (ruling 2026-10-26): stays FUNCTIONAL, raw `u8 *` pointer to one field, a single use: not a typed sub-record with 2+ field accesses | 6f535c88f |
| func_8010A9CC | st1d | c FUNCTIONAL | an address held in a pointer local across a call only to land in a saved register (D7); m7-repromote2: matches only with the pointer local (devicelint D7 on the pointer itself); the inlined form was not measured; m7-d7conv1 (ruling 2026-10-26): stays FUNCTIONAL, raw `u8 *` pointer to one field, a single use: not a typed sub-record with 2+ field accesses | 04f2aad92 |
| func_8010E278 | st1d | c FUNCTIONAL | an address held in a pointer local across a call only to land in a saved register (D7); m7-repromote2: D7 pointer inlined: 4 differing lines, 264 vs 268 B; m7-d7conv1 (ruling 2026-10-26): stays FUNCTIONAL, raw `u8 *` pointer to one field, a single use: not a typed sub-record with 2+ field accesses | 04f2aad92 |
| func_8010F5DC | st1d | c FUNCTIONAL | an address held in a pointer local across a call only to land in a saved register (D7); m7-repromote2: matches only with the pointer local (devicelint D7 on the pointer itself); the inlined form was not measured; m7-d7conv1 (ruling 2026-10-26): stays FUNCTIONAL, raw `u8 *` pointer to one field, a single use: not a typed sub-record with 2+ field accesses | 0014188ca |
| func_80012C80 | main | c FUNCTIONAL | kept at r2, the code holds a device: a goto-shaped slot loop with a narrowing `(s16)` cast on a counter that only reproduces the original flow | c6fc53547 |
| Cd_enqueue_4_id | main | c FUNCTIONAL | kept at r2, the code holds a device: word accesses to the request node instead of its fields, with the index, selector and flag computed into locals ahead of the stores; m7-repromote2 r2: field form (CdRequest kind/file/arg8/argC, values inline, no locals) 38 differing lines, 180 vs 188 B (score 1765); m7-mainsecond3 r1: five more field forms (typed CdRequest tail, with and without sel/idx/flag locals, Cd_request_tail stored before or after D_800989C0) all 37 differing lines, 184 vs 188 B (scores 1980-2175): cc1 schedules the field stores differently from the target (a2 loaded early, D_800989B8 stored before kind), so only the word form matches | 9c82f0984 |
| Load_screen_expand_ring | main | c FUNCTIONAL | kept at r2, the code holds a device: a narrow `s8` counter and extra pointer locals (`init`, `db2`) that only steer the allocation | 9c82f0984 |
| Music_start_area_sequence | main | a MATCHING (r2: D10 re-triage) | plain C once the comment is reworded | 9c82f0984 |
| Camera_init_scene_motion | main | c FUNCTIONAL | kept at r2, the code holds a device: three values read into locals (`x`, `y`, `a`) ahead of a run of stores they are used after; m7-repromote2: plain form 23 differing lines, 2 with two moves | 226662797 |
| func_8002DD1C | main | c FUNCTIONAL | kept at r2, the code holds a device: a copy through a local pair and a local struct (`t0`, `t1`, `t`) before the store; m7-repromote1: `Row8 t; t = tbl[i];` 2 lines off (score 60), direct stores to the struct 5 lines (265), an initialiser 9 lines and 96 vs 76 bytes | 962584ce5 |
| StgFx_init_effect | main | c FUNCTIONAL | kept at r2, the code holds a device: a local kept only to steer register allocation (a copy, a second pointer, a value held in a saved register); m7-repromote2 r2: plain form (one store per matrix word, f0D read twice, no copy local, reads at their uses) is 37 differing lines, 592 vs 604 B; with the original matrix stores and the reads moved, 32 differing lines | 72bbaa67a |
| Moji_cmd_A5_aim_camera | main | c FUNCTIONAL | kept at r2, the code holds a device: a stack-residue word (`PS1_RESIDUE`) and casts and masks kept because dropping one changes the code | 167278d7a |
| Moji_cmd_A9_clear_bit16 | main | a MATCHING (r2: D10 re-triage) | plain C once the comment is reworded | 167278d7a |
| Moji_cmd_D9_choice_answer | main | c FUNCTIONAL | kept at r2, the code holds a device: the flag word read-modify-written through parked locals (`answer_word`, `status_word`) | 167278d7a |
| Moji_draw_E3_scenario_text_request | main | a MATCHING (r2: D10 re-triage) | plain C once the comment is reworded | 167278d7a |
| Weapon_refill_normal_row_one | main | a MATCHING (r2: D10 re-triage) | plain C once the comment is reworded | 167278d7a |
| func_80063EF0 | main | a MATCHING (r2: D10 re-triage) | plain C once the comment is reworded | 24029eb19 |
| func_80065AA8 | main | a MATCHING (r2: D10 re-triage) | plain C once the comment is reworded | 24308da5c |
| func_800D8D14 | shl | c FUNCTIONAL | kept at r2, the code holds a device: an early read or address (a load or pointer taken ahead of the stores it is used after) and a local kept only to steer register allocation (a copy, a second pointer, a value held in a saved register); m7-repromote2 r2: plain form (no timer local, --r->fCC at the expiry test) is 12 differing lines, 328 vs 336 B | 99ce1dc34 |
| func_8010038C | st00 | c FUNCTIONAL | kept at r2, the code holds a device: the rectangle fields read into locals (`x`, `y`, `w`, `h`) in an order that interleaves them with the scratchpad stores | f76f639f7 |
| func_801010C4 | st00 | c FUNCTIONAL | kept at r2, the code holds a device: state 7 stores `D_800C356C` first, an order nothing in the logic explains | ba3cd1321 |
| func_8010606C | st00 | c FUNCTIONAL | kept at r2, the code holds a device: a store order nothing in the logic explains | 627f1f2d1 |
| func_80100B6C | st02 | c FUNCTIONAL | kept at r2, the code holds a device: a store order nothing in the logic explains; m7-repromote2 r2: plain form (~2 at the uses): 11 differing lines (296 vs 292 B) | 9c46969cb |
| func_80101500 | st02 | a MATCHING (r2: D10 re-triage) | plain C once the comment is reworded | 9c46969cb |
| func_8010592C | st02 | c FUNCTIONAL | kept at r2, the code holds a device: an early read or address (a load or pointer taken ahead of the stores it is used after) and a store order nothing in the logic explains; m7-repromote2: plain order (u read after the stores) 26 lines differ (score 1310) | 43d8e7b5e |
| func_80104B80 | st03 | a MATCHING (r2: D10 re-triage) | plain C once the comment is reworded | 263899c23 |
| func_801089C8 | st03 | a MATCHING (r2: D10 re-triage) | plain C once the comment is reworded | 263899c23 |
| func_80108EC0 | st03 | MATCHING (stagerule1 F18; was c FUNCTIONAL) | kept at r2, the code holds a device: a narrow `u16` copy of the z term and a signed `s16` depth kept for the compare; m7-repromote2 r3: plain form from the review (one-expression dx, no narrow z term, no signed depth): 23 differing lines (score 1540); the narrow u16 copy and the s16 depth stay needed | 263899c23 |
| func_8010B6D0 | st03 | c FUNCTIONAL | kept at r2, the code holds a device: a pointer to `f2C` taken before the switch and used only in the tail; m7-repromote2 r2: plain order x, y, z: 6 differing lines | 2dec130f2 |
| func_8010E4D8 | st03 | a MATCHING (r2: D10 re-triage) | plain C once the comment is reworded | ca77521dd |
| func_80113DB8 | st03 | a MATCHING (stagerule1 F499: the st13 func_8011465C body; was c FUNCTIONAL) | kept at r2, the code holds a device: a store order nothing in the logic explains; plain `arg0[0x8]++` early or first (m7-repromote1): 22 lines differ, 244 vs 236 B (score 850) | 405f9a0f8 |
| func_8010528C | st04 | a MATCHING (r2: D10 re-triage) | plain C once the comment is reworded | a5bf55e96 |
| func_801076F0 | st04 | c FUNCTIONAL | kept at r2, the code holds a device: a local kept only to steer register allocation (a copy, a second pointer, a value held in a saved register) and a store order nothing in the logic explains; m7-repromote2: no table-base local (D_8010CA9C + idx * 3, or &D_8010CA9C[idx * 3]) 8 lines differ (score 630): the lui/addiu moves after the lhu 0x34A | 9589522a1 |
| func_80101420 | st05 | c FUNCTIONAL | kept at r2, the code holds a device: an interior pointer of the record (`p`, base at `p - 9`) and a stack-residue word | bfc3a191e |
| func_80106564 | st05 | c FUNCTIONAL | kept at r2, the code holds a device: a store order nothing in the logic explains; m7-repromote2: plain ascending address order (3560..3571) 25 lines differ (score 830) | ff692f61c |
| func_8010BE64 | st05 | a MATCHING (r2: D10 re-triage) | plain C once the comment is reworded | 9347c7b6f |
| func_8010BFF8 | st05 | a MATCHING (r2: D10 re-triage) | plain C once the comment is reworded | 9347c7b6f |
| func_8010E244 | st05 | a MATCHING (stagerule1 F62: if / else-if gates on the new StgSubTail field f1A (StgRec f362), no reload device; was c FUNCTIONAL) | kept at r2, the code holds a device: a repeated read or expression kept written out (caching it changes the code); m7-repromote2 r3: second `f362` test replaced by an unconditional `goto step`: 29 differing lines, 468 -> 412 B | 44f29fdd5 |
| func_80112284 | st05 | a MATCHING (r2: D10 re-triage) | plain C once the comment is reworded | 17a88d193 |
| func_801139EC | st05 | c FUNCTIONAL | kept at r2, the code holds a device: several pointer and byte locals (`comp`, `comp_rec`, `scratch`, `obj_bytes`) that only shape the allocation, plus overlapping halfword and word stores; m7-repromote2 r2: plain form (no if (1), (u8 *)obj at the final call, scratchpad byte read where used): 38 differing lines, 1140 vs 1152 B | 17a88d193 |
| func_80116578 | st05 | a MATCHING (r2: D10 re-triage) | plain C once the comment is reworded | b89bb0468 |
| func_80116A2C | st05 | c FUNCTIONAL | kept at r2, the code holds a device: overlapping stores (a word over `f15C`/`f15E`, then the halfword) and a `PS1_ORDER` barrier on the position read; m7-repromote2 r2: plain form (independent f15C/f15E field stores) 1 differing line, the original stores the word 0x21A over f15C/f15E and then the halfword f15E; the single word 0x4210021A 12 differing lines (320 vs 324 B) | b89bb0468 |
| func_801171D0 | st05 | a MATCHING (r2: D10 re-triage) | plain C once the comment is reworded | 6aa0de405 |
| func_8011CC64 | st05 | c FUNCTIONAL | kept at r2, the code holds a device: an early read or address (a load or pointer taken ahead of the stores it is used after) and a local kept only to steer register allocation (a copy, a second pointer, a value held in a saved register) | 9786e067d |
| func_80128FC8 | st05 | c FUNCTIONAL | kept at r2, the code holds a device: the matrix set through words (a fake view for its address) | e1b91c896 |
| func_8012B15C | st05 | a MATCHING (r2: D10 re-triage) | plain C once the comment is reworded | 2fe478b97 |
| func_80104344 | st06 | c FUNCTIONAL | kept at r2, the code holds a device: a store order nothing in the logic explains; plain asm-order stores (m7-repromote1): 10 lines differ (score 250), the original hoists the `li 1`; 2026-11-01 MATCHING (m7-stagesingle1-r1): stores in the order the record's other writers use, mode first, as func_80103438 in the same file | 0b58a8f61 |
| func_80105234 | st06 | c FUNCTIONAL | kept at r2, the code holds a device: a store order nothing in the logic explains; twin of func_80104344, same device (m7-repromote1); 2026-11-01 MATCHING (m7-stagesingle1-r1): stores in the order the record's other writers use, mode first, as func_80103438 in the same file | 0b58a8f61 |
| func_8010A18C | st06 | a MATCHING (r2: D10 re-triage) | plain C once the comment is reworded | 61554db7b |
| func_8010C0F4 | st06 | c FUNCTIONAL | kept at r2, the code holds a device: overlapping stores to the same bytes (a word, then the halfword it overlaps) and a store order nothing in the logic explains; m7-repromote2 r2: plain form (independent f15C/f15E field stores): 1 differing line (the original's word store at f15C is a sw, the field store an sh) | 61554db7b |
| func_8010CDD8 | st06 | a MATCHING (r2: D10 re-triage) | plain C once the comment is reworded | c121310a5 |
| func_8010D8A4 | st06 | a MATCHING (r2: D10 re-triage) | plain C once the comment is reworded | 5a82922b9 |
| func_8010DD70 | st06 | c FUNCTIONAL | kept at r2, the code holds a device: overlapping stores to the same bytes (a word, then the halfword it overlaps) and a store order nothing in the logic explains; m7-repromote2 r2: plain form (independent f15C/f15E field stores): 1 differing line (the original's word store at f15C is a sw, the field store an sh) | 5a82922b9 |
| func_8010E234 | st06 | c FUNCTIONAL | kept at r2, the code holds a device: overlapping stores to the same bytes (a word, then the halfword it overlaps) and a store order nothing in the logic explains; m7-repromote2 r2: plain form (independent f15C/f15E field stores): 1 differing line (the original's word store at f15C is a sw, the field store an sh) | 5a82922b9 |
| func_80112A60 | st06 | a MATCHING (r2: D10 re-triage) | plain C once the comment is reworded | 9dc0000a1 |
| func_80112C9C | st06 | c FUNCTIONAL | kept at r2, the code holds a device: overlapping stores to the same bytes (a word, then the halfword it overlaps) and a store order nothing in the logic explains; m7-repromote2 r2: plain form (independent f15C/f15E field stores): 1 differing line (the original's word store at f15C is a sw, the field store an sh) | 9dc0000a1 |
| func_80112F34 | st06 | c FUNCTIONAL | kept at r2, the code holds a device: overlapping stores to the same bytes (a word, then the halfword it overlaps) and a store order nothing in the logic explains; m7-repromote2 r2: plain form (independent f15C/f15E field stores): 1 differing line (the original's word store at f15C is a sw, the field store an sh) | 9dc0000a1 |
| func_80101430 | st07 | a MATCHING (r2: D10 re-triage) | plain C once the comment is reworded | e954cc41e |
| func_801039D8 | st08 | a MATCHING (r2: D10 re-triage) | plain C once the comment is reworded | 12f3bb65a |
| func_80105D54 | st08 | c FUNCTIONAL | kept at r2, the code holds a device: a store order nothing in the logic explains | 12f3bb65a |
| func_80106254 | st08 | c FUNCTIONAL | kept at r2, the code holds a device: an early read or address (a load or pointer taken ahead of the stores it is used after) and a local kept only to steer register allocation (a copy, a second pointer, a value held in a saved register); m7-repromote2 r2: plain order x, y, z in both blocks, tail deferred: 54 differing lines, 452 vs 468 B | 12f3bb65a |
| func_80107050 | st08 | a MATCHING (r2: D10 re-triage) | plain C once the comment is reworded | 12f3bb65a |
| func_80108040 | st08 | c FUNCTIONAL | kept at r2, the code holds a device: a local kept only to steer register allocation (a copy, a second pointer, a value held in a saved register) and a store order nothing in the logic explains | f74911644 |
| func_8010BECC | st08 | c FUNCTIONAL | kept at r2, the code holds a device: an early read or address (a load or pointer taken ahead of the stores it is used after) and a local kept only to steer register allocation (a copy, a second pointer, a value held in a saved register) | 8001b5248 |
| func_8010F32C | st08 | c FUNCTIONAL | a narrow counter without asm evidence (D9) | 4927b625f |
| func_80110150 | st08 | a MATCHING (r2: D10 re-triage) | plain C once the comment is reworded | d79fa94c0 |
| func_80110434 | st08 | a MATCHING (r2: D10 re-triage) | plain C once the comment is reworded | 5dcfd4385 |
| func_8010981C | st09 | a MATCHING (r2: D10 re-triage) | plain C once the comment is reworded | e7cec95d8 |
| func_8010A13C | st09 | a MATCHING (stagerule1 F268: the st00 func_80106B10 body; was c FUNCTIONAL) | kept at r2, the code holds a device: a local kept only to steer register allocation (a copy, a second pointer, a value held in a saved register) and a store order nothing in the logic explains; m7-repromote2 r2: packed delay passed directly, no product local: 41 differing lines, 1040 vs 1080 B | 6b8f3b100 |
| func_8010E7BC | st09 | c FUNCTIONAL | kept at r2, the code holds a device: an early read or address (a load or pointer taken ahead of the stores it is used after) and a store order nothing in the logic explains; m7-repromote2 r2: plain form (table byte read in the f35C assignment): 14 differing lines | 6b8f3b100 |
| func_8010F8E8 | st09 | c FUNCTIONAL | kept at r2, the code holds a device: an early read or address (a load or pointer taken ahead of the stores it is used after) and a store order nothing in the logic explains | 6b8f3b100 |
| func_80113F64 | st09 | a MATCHING (r2: D10 re-triage) | plain C once the comment is reworded | 760a96270 |
| func_8011417C | st09 | a MATCHING (r2: D10 re-triage) | plain C once the comment is reworded | 760a96270 |
| func_8010037C | st0a | a MATCHING (stagerule1 F354: the st11 func_8010011C body, D_800C1B61 re-read at each use; was c FUNCTIONAL) | kept at r2, the code holds a device: an early read or address (a load or pointer taken ahead of the stores it is used after) and a local kept only to steer register allocation (a copy, a second pointer, a value held in a saved register); m7-repromote2: 0x50 word read in place (no pointer local) 18 lines differ (score 240); entry reused for the second read 42 lines differ, 4 bytes short | 56a8c1c0c |
| func_8010585C | st0a | a MATCHING (r2: D10 re-triage) | plain C once the comment is reworded | 036d2c483 |
| func_80107F14 | st0a | a MATCHING (r2: D10 re-triage) | plain C once the comment is reworded | 41458bc99 |
| func_80108478 | st0a | c FUNCTIONAL | kept at r2, the code holds a device: a store order nothing in the logic explains and a repeated read or expression kept written out (caching it changes the code) | 41458bc99; m7-repromote2: natural store order (rec[2], rec[3], rec[4], then rec[0]) is 13 lines off, rec[0] first with rec[3] before rec[4] is 7 lines off (arg1 lands in s1 instead of a copy in s2) |
| func_801091F0 | st0a | MATCHING (m7-copies1, 03deb3d60, 11-01 store-order ruling); was c FUNCTIONAL | kept at r2, the code holds a device: an early read or address (a load or pointer taken ahead of the stores it is used after) and a store order nothing in the logic explains; plain form (m7-repromote1): 19 lines differ (score 1040); store-order search: see "Spark packet family: store-order search" below | 17ca11242 |
| func_80109294 | st0a | MATCHING (m7-copies1, 03deb3d60, 11-01 store-order ruling); was c FUNCTIONAL | kept at r2, the code holds a device: an early read or address (a load or pointer taken ahead of the stores it is used after) and a store order nothing in the logic explains; plain form (m7-repromote1): 31 lines differ (score 1568); store-order search: see "Spark packet family: store-order search" below | 17ca11242 |
| func_80110438 | st0a | a MATCHING (r2: D10 re-triage) | plain C once the comment is reworded | 98cb55146 |
| func_8010179C | st0b | c FUNCTIONAL | kept at r2, the code holds a device: the record pointer `e` loaded through a byte-offset view only to pin the load before two stores; plain `arg0->f24` (m7-repromote1): 14 lines differ, 196 vs 200 B | bebfab981 |
| func_801080E4 | st0b | a MATCHING (r2: D10 re-triage) | plain C once the comment is reworded | bebfab981 |
| func_80109DF4 | st0b | c FUNCTIONAL | kept at r2, the code holds a device: a store order nothing in the logic explains and a repeated read or expression kept written out (caching it changes the code) | bebfab981; m7-repromote2: natural store order (rec[2], rec[3], rec[4], then rec[0]) is 13 lines off, rec[0] first with rec[3] before rec[4] is 7 lines off (arg1 lands in s1 instead of a copy in s2) |
| func_8010AB6C | st0b | c FUNCTIONAL | kept at r2, the code holds a device: an early read or address (a load or pointer taken ahead of the stores it is used after) and a store order nothing in the logic explains; plain form (m7-repromote1): 19 lines differ (score 1040); store-order search: see "Spark packet family: store-order search" below | e1412c979 |
| func_8010AC10 | st0b | c FUNCTIONAL | kept at r2, the code holds a device: an early read or address (a load or pointer taken ahead of the stores it is used after) and a store order nothing in the logic explains; plain form (m7-repromote1): 31 lines differ (score 1568); store-order search: see "Spark packet family: store-order search" below | e1412c979 |
| func_8010ACE0 | st0b | c FUNCTIONAL | kept at r2, the code holds a device: an early read or address (a load or pointer taken ahead of the stores it is used after) and a store order nothing in the logic explains; plain form (m7-repromote1): 24 lines differ (score 1380); store-order search: see "Spark packet family: store-order search" below | e1412c979 |
| func_8010AE94 | st0b | a MATCHING (r2: D10 re-triage) | plain C once the comment is reworded | e1412c979 |
| func_8010B6D8 | st0b | c FUNCTIONAL | kept at r2, the code holds a device: an early read or address (a load or pointer taken ahead of the stores it is used after); m7-repromote2 r2: plain form (f0F read in the +0x28 assignment): 5 differing lines | e1412c979 |
| func_8010D118 | st0b | c FUNCTIONAL | kept at r2, the code holds a device: an early read or address (a load or pointer taken ahead of the stores it is used after) and a repeated read or expression kept written out (caching it changes the code); m7-repromote2 r2: plain form (f0E read in the +0x28 assignment): 4 differing lines | 764f08e10 |
| func_8010FC18 | st0b | a MATCHING (r2: D10 re-triage) | plain C once the comment is reworded | 764f08e10 |
| func_80114E5C | st0b | c FUNCTIONAL | kept at r2, the code holds a device: a store order nothing in the logic explains; plain packet[3]-then-[4] (m7-repromote1): 4 lines differ (score 20); m7-repromote2 r2: plain form (packet slots in order 1..9, reads at their uses): 11 differing lines | 764f08e10 |
| Stg_entry_setup | st0c | c FUNCTIONAL | kept at r2, the code holds a device: `rect_off` reused for the entry word once the corners are read (one local for two values) | 91119c980 |
| func_80103AFC | st0c | a MATCHING (r2: D10 re-triage) | plain C once the comment is reworded | 91119c980 |
| func_80105FA8 | st0c | a MATCHING (r2: D10 re-triage) | plain C once the comment is reworded | 666ebcc1a |
| func_8010B064 | st0c | c FUNCTIONAL | kept at r2, the code holds a device: an unused local that only sizes the frame and a store order nothing in the logic explains; m7-repromote2 r2: plain form (two separate Tri3 locals, selected triple read directly): 11 differing lines (664 vs 656 B) | a00e45d93 |
| func_80106210 | st0d | a MATCHING (r2: D10 re-triage) | plain C once the comment is reworded | 5e2194b25 |
| func_801085AC | st0d | c FUNCTIONAL | kept at r2, the code holds a device: a store order nothing in the logic explains and a repeated read or expression kept written out (caching it changes the code) | 5e2194b25; m7-repromote2: natural store order (rec[2], rec[3], rec[4], then rec[0]) is 13 lines off, rec[0] first with rec[3] before rec[4] is 7 lines off (arg1 lands in s1 instead of a copy in s2) |
| func_80109324 | st0d | MATCHING (m7-retry6a, cfb6ef60d, 11-01 store-order ruling); was c FUNCTIONAL | kept at r2, the code holds a device: an early read or address (a load or pointer taken ahead of the stores it is used after) and a store order nothing in the logic explains; plain form (m7-repromote1): 19 lines differ (score 1040); store-order search: see "Spark packet family: store-order search" below | 5e2194b25 |
| func_8010B21C | st0e | c FUNCTIONAL | kept at r2, the code holds a device: a store order nothing in the logic explains; plain colour-word-first (m7-repromote1): 6 lines differ (score 85); other orders 10 | 9e49eabd6 |
| func_8010B9D0 | st0e | c FUNCTIONAL | kept at r2, the code holds a device: a local kept only to steer register allocation (a copy, a second pointer, a value held in a saved register) | 9e49eabd6; m7-repromote2: reading arg0->f2C directly instead of the timer pointer is 34 lines off, 616 vs 628 B; merging the duplicated tail arm with && is 35 lines off, 588 vs 628 B |
| func_80101DB8 | st0f | a MATCHING (r2: D10 re-triage) | plain C once the comment is reworded | 37ce5870c |
| func_80103CD8 | st0f | a MATCHING (r2: D10 re-triage) | plain C once the comment is reworded | 37ce5870c |
| func_80104490 | st0f | a MATCHING (r2: D10 re-triage) | plain C once the comment is reworded | 9363e59e6 |
| func_8010317C | st10 | a MATCHING (r2: D10 re-triage) | plain C once the comment is reworded | 2eb474f14 |
| func_80105CCC | st10 | a MATCHING (r2: D10 re-triage) | plain C once the comment is reworded | bd1bd6ec3 |
| func_80108AC8 | st10 | c FUNCTIONAL | kept at r2, the code holds a device: an early read or address (a load or pointer taken ahead of the stores it is used after) and a store order nothing in the logic explains; m7-repromote2 r2: plain form (no tail local, sub-record addressed at its store, shade lookup beside its first store): 14 differing lines | bd1bd6ec3 |
| func_8010EB64 | st10 | c FUNCTIONAL | kept at r2, the code holds a device: an unused local that only sizes the frame and a store order nothing in the logic explains; m7-repromote2 r2: plain form (two separate Tri3 locals, selected triple read directly): 11 differing lines (664 vs 656 B); **m7-farmhits25 r3: now MATCHING** (plain form plus a `(char)` cast, `docs/hard/hard-m7-farmhits25.md`) | 60056427b |
| func_80102438 | st11 | a MATCHING (r2: D10 re-triage) | plain C once the comment is reworded | e181aaad8 |
| func_801048E4 | st11 | a MATCHING (r2: D10 re-triage) | plain C once the comment is reworded | dd1cf2036 |
| func_801076F8 | st11 | c FUNCTIONAL | kept at r2, the code holds a device: a store order nothing in the logic explains and a repeated read or expression kept written out (caching it changes the code); m7-repromote2 r2: plain order x, y, z: 3 differing lines (score 16) | dd1cf2036 |
| func_8010294C | st12 | a MATCHING (r2: D10 re-triage) | plain C once the comment is reworded | a56a4223d |
| func_80104DF8 | st12 | a MATCHING (r2: D10 re-triage) | plain C once the comment is reworded | e65b7c788 |
| func_80105218 | st12 | a MATCHING (r2: D10 re-triage) | plain C once the comment is reworded | e65b7c788 |
| func_80106E8C | st13 | c FUNCTIONAL | kept at r2, the code holds a device: a store order nothing in the logic explains; twin of st0e Stg_init_and_set_tile_node: plain colour-word-first 6 lines differ (score 85) (m7-repromote1) | 50337306f |
| func_80107640 | st13 | c FUNCTIONAL | kept at r2, the code holds a device: a local kept only to steer register allocation (a copy, a second pointer, a value held in a saved register) | 50337306f; m7-repromote2: same Stg_obj_init_child body, direct f2C store 12 lines off, 296 vs 308 B |
| func_80109D58 | st13 | a MATCHING (r2: D10 re-triage) | plain C once the comment is reworded | 50337306f |
| func_8010EFD4 | st13 | a MATCHING (r2: D10 re-triage) | plain C once the comment is reworded | 50337306f |
| func_8010F310 | st13 | c FUNCTIONAL | kept at r2, the code holds a device: an early read or address (a load or pointer taken ahead of the stores it is used after) and a store order nothing in the logic explains; m7-repromote2 r2: plain form (table byte read in the f35C assignment): 14 differing lines | 50337306f |
| func_8011043C | st13 | c FUNCTIONAL | kept at r2, the code holds a device: an early read or address (a load or pointer taken ahead of the stores it is used after) and a store order nothing in the logic explains | 5573f144c |
| func_8010335C | st14 | c FUNCTIONAL | kept at r2, the code holds a device: a store order nothing in the logic explains; m7-repromote2: plain ascending field order (f08, f09, f0D, f0E, f40) 6 lines differ (score 280) | 03ea7629b |
| func_80103B10 | st14 | c FUNCTIONAL | kept at r2, the code holds a device: a local kept only to steer register allocation (a copy, a second pointer, a value held in a saved register) | 03ea7629b; m7-repromote2: same Stg_obj_init_child body, direct f2C store 12 lines off, 296 vs 308 B |
| func_80110E98 | st14 | a MATCHING (r2: D10 re-triage) | plain C once the comment is reworded | cdf388080 |
| func_801110B0 | st14 | a MATCHING (r2: D10 re-triage) | plain C once the comment is reworded | cdf388080 |
| func_80101B58 | st17 | c FUNCTIONAL | kept at r2, the code holds a device: a store order nothing in the logic explains and a repeated read or expression kept written out (caching it changes the code) | 53e5cb4cd; m7-repromote2: natural store order (rec[2], rec[3], rec[4], then rec[0]) is 13 lines off, rec[0] first with rec[3] before rec[4] is 7 lines off (arg1 lands in s1 instead of a copy in s2) |
| func_801128C4 | st17 | c FUNCTIONAL | kept at r2, the code holds a device: a local kept only to steer register allocation (a copy, a second pointer, a value held in a saved register) and a store order nothing in the logic explains; m7-repromote2 r2: plain order x, y, z: 3 differing lines (score 16) | d8701503b |
| func_801028D0 | st17 | MATCHING (m7-copies1, 03deb3d60, 11-01 store-order ruling); was c FUNCTIONAL | kept at r2, the code holds a device: an early read or address (a load or pointer taken ahead of the stores it is used after) and a store order nothing in the logic explains; plain form (m7-repromote1): 19 lines differ (score 1040); store-order search: see "Spark packet family: store-order search" below | f874dfb06 |
| func_80106848 | st17 | MATCHING (m7-copies1, 03deb3d60, 11-01 store-order ruling); was c FUNCTIONAL | kept at r2, the code holds a device: an early read or address (a load or pointer taken ahead of the stores it is used after) and a store order nothing in the logic explains; plain form (m7-repromote1): 19 lines differ (score 1040); store-order search: see "Spark packet family: store-order search" below; twin of func_801028D0, same device | 18864ae07 |
| func_8011338C | st17 | a MATCHING (r2: D10 re-triage) | plain C once the comment is reworded | 7f8a8d295 |
| func_80113528 | st17 | a MATCHING (r2: D10 re-triage) | plain C once the comment is reworded | 3757e053d |
| func_80101CB8 | st19 | a MATCHING (r2: D10 re-triage) | plain C once the comment is reworded | c33e928c4 |
| func_80112D00 | st19 | a MATCHING (r2: D10 re-triage) | plain C once the comment is reworded | 18cb11625 |
| func_8010A384 | st1a | a MATCHING (r2: D10 re-triage) | plain C once the comment is reworded | 7166adb73 |
| func_8010CBD4 | st1a | a MATCHING (stagerule1 F268: the st00 func_80106B10 body; was c FUNCTIONAL) | kept at r2, the code holds a device: an early read or address (a load or pointer taken ahead of the stores it is used after) and a store order nothing in the logic explains; m7-repromote2 r2: packed delay passed directly, no product local: 41 differing lines, 1040 vs 1080 B | e7877d20f |
| func_8010E9E4 | st1a | c FUNCTIONAL | kept at r2, the code holds a device: an early read or address (a load or pointer taken ahead of the stores it is used after) and a store order nothing in the logic explains; m7-repromote2 r2: plain form (table byte read in the f35C assignment): 14 differing lines | e7877d20f |
| func_8010FB10 | st1a | c FUNCTIONAL | kept at r2, the code holds a device: an early read or address (a load or pointer taken ahead of the stores it is used after) and a store order nothing in the logic explains | e7877d20f |
| func_801146D8 | st1a | c FUNCTIONAL | kept at r2, the code holds a device: a local kept only to steer register allocation (a copy, a second pointer, a value held in a saved register); m7-repromote2: reading `D_800C4C48` at each use instead of the local is 64 lines off, 952 vs 932 B | 12d878c1c |
| func_8011C260 | st1a | c FUNCTIONAL | kept at r2, the code holds a device: a local kept only to steer register allocation (a copy, a second pointer, a value held in a saved register) and a store order nothing in the logic explains; m7-repromote2 r2: plain form (0x7FFF in the loop store): 6 differing lines | c610c18d1 |
| func_8011D240 | st1a | a MATCHING (r2: D10 re-triage) | plain C once the comment is reworded | dca4bbf1d |
| func_80122BC8 | st1a | a MATCHING (r2: D10 re-triage) | plain C once the comment is reworded | dca4bbf1d |
| func_8012ABE0 | st1a | c FUNCTIONAL | kept at r2, the code holds a device: `d * 0x10101` written as shifts and adds; m7-repromote2 r2: plain signed byte * 0x10101 + command: 2 differing lines (score 25) | 773e6fbdf |
| func_8012AD08 | st1a | c FUNCTIONAL | kept at r2, the code holds a device: a local kept only to steer register allocation (a copy, a second pointer, a value held in a saved register) and a store order nothing in the logic explains; m7-repromote2 r3: plain form (`fx->f0D = r0 * 2 + 0x40 - arg0->f0D`, no `d`): 3 differing lines (score 75); with the `f14` store also moved before the position stores: 10 differing lines (score 870); (m7-farmhits20 r2: the permuter's `heading` temp form also keeps `f14` after the position stores; with `f14` right after the heading store it is 6 lines off, score 180; back to FUNCTIONAL) | 773e6fbdf |
| func_80103328 | st1b | a MATCHING (r2: D10 re-triage) | plain C once the comment is reworded | 688b6b84e |
| func_80105C1C | st1b | a MATCHING (r2: D10 re-triage) | plain C once the comment is reworded | 312f5d378 |
| func_80107114 | st1b | a MATCHING (r2: D10 re-triage) | plain C once the comment is reworded | c30e8da8d |
| func_8010122C | st1c | a MATCHING (r2: D10 re-triage) | plain C once the comment is reworded | 8261664a6 |
| func_8010AF10 | st1d | a MATCHING (r2: D10 re-triage) | plain C once the comment is reworded | 52263d007 |
| func_801D9388 | sup | c FUNCTIONAL | kept at r2, the code holds a device: an early read or address (a load or pointer taken ahead of the stores it is used after) | 2a9be5961 |
| Save_image_build | main | c FUNCTIONAL | a Player_work view that reaches past the fields it names (extentlint) | 33bd09651 |
| func_80114460 | st00 | c FUNCTIONAL | a halfword view that reads past its field (extentlint) | ba3a52c40 |
| func_80105190 | st09 | c FUNCTIONAL | a halfword view that reads past its field (extentlint) | 281a26280 |
| func_8010295C | st0b | c FUNCTIONAL | a word view that reads past its field (extentlint) | ec8066106 |

## Spark packet family: store-order search

Applies to the eight rows above that cite it: `func_801028D0`, `func_80106848`, `func_801091F0`, `func_80109294`, `func_80109324`, `func_8010AB6C`, `func_8010AC10`, `func_8010ACE0`
(m7-repromote1 r2/r3). Searched on `func_801091F0` as the representative, with `packet[4] = p->fE` at its use: of the store orders tried, only two give byte-identical code,
`1,2,4,3,5,7,9,6,8` and `1,2,4,7,3,5,9,6,8`. Both put the store of the `fE` word ahead of unrelated constant stores,
so neither reads as the plain form: the order is chosen to fit the compiler, not the logic. The family therefore stays FUNCTIONAL (`NON_MATCHING` + `INCLUDE_ASM`; its byte
identity at `4ae77ebd` is the equivalence proof).

Update (2026-11-03): the 11-01 ruling (any order of independent stores to distinct fields, no read or call between them, is never a device)
covers these orders. `func_80109324` is MATCHING since m7-retry6a (cfb6ef60d); `func_801091F0`, `func_80109294`, `func_801028D0` and `func_80106848`
since m7-copies1 (03deb3d60), the 208 B copy with order `1,2,4,3,5,7,9,6,8`. Still FUNCTIONAL: st0b `func_8010AB6C`, `func_8010AC10`, `func_8010ACE0` (lane4 file).

## D9 evidence comments (function, file, counter)

- Card_load_slots (`src/main/memcard_save.c`): `s16 j`
- Save_image_build (`src/main/memcard_save.c`): `s8 i`
- Stg_tile_anim_step (`src/ovl/st08/puff_and_tile_fx.c`): `s16 i`
- func_8001DF10 (`src/main/scene_script.c`): `s16 i`
- func_800207F8 (`src/main/world_draw.c`): `s16 n`
- func_800207F8 (`src/main/world_draw.c`): `s16 save`
- func_800D91FC (`src/ovl/shl_0d/segmented_beam.c`): `u8 i`
- func_80100B20 (`src/ovl/st09/stage_entry_and_linked_chaser.c`): `s16 i`
- func_801014A4 (`src/ovl/st1a/main_gate_scenes.c`): `s8 i`
- func_801014A4 (`src/ovl/st1a/main_gate_scenes.c`): `s8 j`
- func_8010158C (`src/ovl/st1a/main_gate_scenes.c`): `s8 i`
- func_80101954 (`src/ovl/st1a/main_gate_scenes.c`): `u8 i`
- func_80101B2C (`src/ovl/st03/area_spawns_and_forest_scenes.c`): `s16 i`
- func_80101D40 (`src/ovl/st1a/main_gate_scenes.c`): `s8 var_s0`
- func_80101D4C (`src/ovl/st17/flyby_actors.c`): `u8 i`
- func_80101D4C (`src/ovl/st17/flyby_actors.c`): `u8 j`
- func_80101E68 (`src/ovl/st04/area_spawns_and_near_actors.c`): `s16 i`
- func_80101E74 (`src/ovl/st17/spark_groups.c`): `u8 i`
- func_80101E74 (`src/ovl/st17/spark_groups.c`): `u8 j`
- func_80102038 (`src/ovl/st17/spark_groups.c`): `u8 i`
- func_80102038 (`src/ovl/st17/spark_groups.c`): `u8 j`
- func_801020C4 (`src/ovl/st1a/main_gate_scenes.c`): `s8 i`
- func_801021F4 (`src/ovl/st17/spark_groups.c`): `u8 i`
- func_801021F4 (`src/ovl/st17/spark_groups.c`): `u8 j`
- func_80102B50 (`src/ovl/st0a/woods_scenes_and_hopper.c`): `s16 i`
- func_80103884 (`src/ovl/st19/near_actors_and_gun_foes.c`): `s8 i`
- func_80103AB0 (`src/ovl/st03/area_spawns_and_forest_scenes.c`): `s16 i`
- func_80105190 (`src/ovl/st09/ground_attacker.c`): `s16 i`
- func_80105474 (`src/ovl/st19/near_actors_and_gun_foes.c`): `s8 i`
- func_80105918 (`src/ovl/st1a/finale_scene.c`): `s8 i`
- func_8010593C (`src/ovl/st03/near_actors.c`): `s16 i`
- func_80105C18 (`src/ovl/st05/title_intro_raid_scenes.c`): `s16 i`
- func_80105D10 (`src/ovl/st00/leaping_actors.c`): `s16 i`
- func_80105F88 (`src/ovl/st1a/finale_scene.c`): `s8 i`
- func_80106018 (`src/ovl/st1a/finale_scene.c`): `s8 i`
- func_80106C44 (`src/ovl/st09/kind_actors.c`): `s16 n`
- func_80106CF4 (`src/ovl/st19/near_actors_and_gun_foes.c`): `u8 row`
- func_80106FCC (`src/ovl/st09/kind_actors.c`): `s16 i`
- func_801076F0 (`src/ovl/st04/gate_tour_actors.c`): `s16 i`
- func_80107870 (`src/ovl/st09/kind_actors.c`): `s16 i`
- func_80107AF0 (`src/ovl/st1d/patrol_actors.c`): `s16 i`
- func_80107CEC (`src/ovl/st05/roamers_and_spawns.c`): `s8 i`
- func_80107FF4 (`src/ovl/st04/gate_tour_actors.c`): `s16 i`
- func_8010802C (`src/ovl/st1d/patrol_actors.c`): `s16 i`
- func_801080B8 (`src/ovl/st09/kind_actors.c`): `s16 i`
- func_801085CC (`src/ovl/st05/roamers_and_spawns.c`): `s16 i`
- func_8010866C (`src/ovl/st0a/roaming_npcs.c`): `u8 i`
- func_8010866C (`src/ovl/st0a/roaming_npcs.c`): `u8 j`
- func_80108794 (`src/ovl/st0a/woods_boss.c`): `u8 i`
- func_80108794 (`src/ovl/st0a/woods_boss.c`): `u8 j`
- func_801087A0 (`src/ovl/st0d/near_actors_and_awards.c`): `u8 i`
- func_801087A0 (`src/ovl/st0d/near_actors_and_awards.c`): `u8 j`
- func_801088C8 (`src/ovl/st0d/near_actors_and_awards.c`): `u8 i`
- func_801088C8 (`src/ovl/st0d/near_actors_and_awards.c`): `u8 j`
- func_80108958 (`src/ovl/st0a/woods_boss.c`): `u8 i`
- func_80108958 (`src/ovl/st0a/woods_boss.c`): `u8 j`
- func_80108A08 (`src/ovl/st11/sprite_fx_tile_cube.c`): `u8 idx`
- func_80108A8C (`src/ovl/st0d/near_actors_and_awards.c`): `u8 i`
- func_80108A8C (`src/ovl/st0d/near_actors_and_awards.c`): `u8 j`
- func_80108B14 (`src/ovl/st0a/woods_boss.c`): `u8 i`
- func_80108B14 (`src/ovl/st0a/woods_boss.c`): `u8 j`
- func_80108C48 (`src/ovl/st0d/near_actors_and_awards.c`): `u8 i`
- func_80108C48 (`src/ovl/st0d/near_actors_and_awards.c`): `u8 j`
- func_801090F0 (`src/ovl/st06/near_actors.c`): `s16 i`
- func_80109BB8 (`src/ovl/st09/kind_actors.c`): `s16 n`
- func_80109FE8 (`src/ovl/st0b/scene_and_near_actors.c`): `u8 i`
- func_80109FE8 (`src/ovl/st0b/scene_and_near_actors.c`): `u8 j`
- func_8010A110 (`src/ovl/st0b/effects_and_shots.c`): `u8 i`
- func_8010A110 (`src/ovl/st0b/effects_and_shots.c`): `u8 j`
- func_8010A2D4 (`src/ovl/st0b/effects_and_shots.c`): `u8 i`
- func_8010A2D4 (`src/ovl/st0b/effects_and_shots.c`): `u8 j`
- func_8010A490 (`src/ovl/st0b/effects_and_shots.c`): `u8 i`
- func_8010A490 (`src/ovl/st0b/effects_and_shots.c`): `u8 j`
- func_8010B5BC (`src/ovl/st05/hoppers_and_offset_actors.c`): `s16 i`
- func_8010B838 (`src/ovl/st0c/route_and_facing_actors.c`): `u8 idx`
- func_8010C30C (`src/ovl/st17/orbit_actor.c`): `s8 i`
- func_8010DC1C (`src/ovl/st10/award_events.c`): `u8 idx`
- func_8010F274 (`src/ovl/st08/awards_and_trials.c`): `s16 i`
- func_8010FCD0 (`src/ovl/st08/awards_and_trials.c`): `s16 i`
- func_80111650 (`src/ovl/st09/slam_and_throwables.c`): `s16 i`
- func_80111B08 (`src/ovl/st08/puff_and_tile_fx.c`): `s16 i`
- func_80112DCC (`src/ovl/st14/boss_and_lake_group.c`): `s8 i`
- func_8011341C (`src/ovl/st13/actor4e0.c`): `s16 i`
- func_80114748 (`src/ovl/st13/tile_scripts_boss_trio.c`): `s16 n`
- func_80115E98 (`src/ovl/st05/leashed_route_actors.c`): `s16 i`
- func_8011606C (`src/ovl/st17/air_battle_timeline.c`): `s8 i`
- func_801160F8 (`src/ovl/st05/leashed_route_actors.c`): `s16 i`
- func_801166C8 (`src/ovl/st17/air_battle_timeline.c`): `s8 i`
- func_80119EFC (`src/ovl/st06/flyers_and_routes.c`): `s16 i`
- func_8011A14C (`src/ovl/st06/flyers_and_routes.c`): `s16 i`
- func_8011A204 (`src/ovl/st06/flyers_and_routes.c`): `s16 i`
- func_8011A2B4 (`src/ovl/st06/flyers_and_routes.c`): `s16 i`
- func_8011A2B4 (`src/ovl/st06/flyers_and_routes.c`): `s16 j`
- func_8011A9EC (`src/ovl/st05/stage_objects.c`): `s16 i`
- func_8011ABA8 (`src/ovl/st06/flyers_and_routes.c`): `s16 i`
- func_8011ADB4 (`src/ovl/st05/stage_objects.c`): `s16 i`
- func_8011DA0C (`src/ovl/st05/stage_objects.c`): `s16 i`
- func_8011DE74 (`src/ovl/st05/stage_objects.c`): `s16 i`
- func_801218D0 (`src/ovl/st1a/boss_and_shots.c`): `u8 i`
- func_80128E1C (`src/ovl/st1a/effects.c`): `u8 i`
- func_80129D1C (`src/ovl/st05/stage_objects.c`): `s16 i`
- func_80129DD4 (`src/ovl/st05/stage_objects.c`): `s16 i`
- func_8012A778 (`src/ovl/st05/stage_objects.c`): `s16 i`

## Not done / left for the orchestrator

- Demotion fails `make check` (so the function stays MATCHING with its finding): `func_800D8988` (shl_0d, D7: the asm adds abs-sym sites, `absrefs: a fixed address entered the code`), `func_800D8854` (shl_02), `func_8011CE1C` (st05), `func_8010C3D8` (st08), `func_801131C4` (st0a), `func_80115274`, `func_801153D0` (st17), `func_80119CA0` (st1a): all D10, causes not each diagnosed (the shl_0d one is the shift-acknowledged list; `tools/absrefs.py --update` would acknowledge more, a decision for the user).
- Demotion fails to link (the asm refers to an `.rodata` symbol the C object defined): `func_80105DEC` (st00, the `SVECTOR origin = {0,0,0,0}` copy at `D_801000CC`) and `func_80109C94` (st09, `D_80100180`), both D7: they need an `INCLUDE_RODATA` or the symbol in the data `.s` first.
- Claims: the only open row is devsweep1 (this lane). Two old `in progress` rows from the `match` lane (2026-10-13/14) name `func_8010D6EC` (st17) and `func_8011D4AC` (st06, m7-headers7); I changed st06's `func_8011D4AC` (D5, `82cabacf6`), and an st09 function of the same name as the other. Nothing was skipped for a claim.
- Per-commit `make check` was run for every code commit; the comment-only commits (D9, formlint comments) share one `make check` per batch (comments cannot change the objects).
- `tablecheck` over the 38 touched units: no signature or table was changed; its mismatches are the ones already on master (not rerun at base).


## r2 (lane 4, 2026-10-25): review fixes and the re-triage of the D10 and D5 demotions

Range base `053e4573`. The review (`.team/m7-devsweep2-review.md`) sampled 8 D10 demotions and found 2 with plain code (only a comment talked about the compiler) and
2 D5 demotions the sibling frame-slot ruling keeps. A demotion for nothing loses a MATCHING function, so the whole D10 and D5 sets got a second look.

**Review findings 1-4.** `Logo_scene_wait` / `Logo_scene_movie` back to MATCHING with sibling comments (each names the other: both allocate a 32 B frame and save only `ra` at sp+24);
`Moji_cmd_A9_clear_bit16` and `Music_start_area_sequence` back to MATCHING with reworded comments; `Save_image_build`'s three extentlint sites tagged `/* PS1-layout */`;
`devicelint` D5 now accepts a Capcom-style sibling name (`[tools]`, with a test).

**Counts (after r2; before: D10 156 FUNCTIONAL, D5 141 FUNCTIONAL).**

| set | before | restored to MATCHING | kept FUNCTIONAL |
|---|---|---|---|
| D10 (a comment justified the code by the compiler) | 156 | 64 | 92 |
| D5 (unused locals that shape the frame) | 141 | 119 | 22 |

`make check` is green after every commit; `tools/devicelint.py --range 053e4573 HEAD` is clean, and the census `--tree src` is 11 (D7 3, D10 8: the not-done
functions of r1).

**How.** D10: the function was restored when its C, with the comment removed, holds no device by the rulings (natural order, no extra local); the comment was then reworded to
say what the code does. It stayed FUNCTIONAL when the code itself holds one: an early read or address, a local that only steers the allocation, overlapping stores, an order
nothing in the logic explains, a fake view. Each kept row of the table names the device. D5: the expected objects' prologues give each function's signature (frame size, saved-register
offsets, unused words past the argument area); a function was restored when another function of its unit (or, for overlays, of the same overlay family) has the same signature, and
the comment above the pad names the siblings and the shape. A pad only one function has stays FUNCTIONAL, as do four with a second device (rows say which). The overlay family is
the `shl_*` shells or the `st*` stages. The formlint findings of the restored functions were applied (PLAIN MATCHES) or commented with the figures (NEEDED); `formlint --range` is clean.

### Restored from D10 (64)

- main: Moji_cmd_A9_clear_bit16, Moji_draw_E3_scenario_text_request, Music_start_area_sequence, Weapon_refill_normal_row_one, func_80063EF0, func_80065AA8
- st02: func_80101500
- st03: St03_step_skippable_scene_end_flag_45, func_801089C8, func_8010E4D8
- st04: func_8010528C
- st05: func_8010BE64, func_8010BFF8, func_80112284, func_80116578, func_801171D0, func_8012B15C
- st06: func_8010A18C, func_8010CDD8, func_8010D8A4, func_80112A60
- st07: func_80101430
- st08: func_801039D8, func_80107050, func_80110150, func_80110434
- st09: func_8010981C, func_80113F64, func_8011417C
- st0a: func_8010585C, func_80107F14, func_80110438
- st0b: func_801080E4, func_8010AE94, func_8010FC18
- st0c: func_80103AFC, func_80105FA8
- st0d: func_80106210
- st0f: func_80101DB8, func_80103CD8, func_80104490
- st10: func_8010317C, func_80105CCC
- st11: func_80102438, func_801048E4
- st12: func_8010294C, func_80104DF8, func_80105218
- st13: func_80109D58, func_8010EFD4
- st14: func_80110E98, func_801110B0
- st17: func_8011338C, func_80113528
- st19: func_80101CB8, func_80112D00
- st1a: func_8010A384, func_8011D240, func_80122BC8
- st1b: func_80103328, func_80105C1C, func_80107114
- st1c: func_8010122C
- st1d: func_8010AF10

### Restored from D5 (119)

- logo: Logo_scene_movie, Logo_scene_wait
- main: Sce_flag_test, func_8003234C, func_800323FC, Actor_anim_step_pose, func_80044BA0, func_80045170
- shl: func_800D8840, func_800D8A88
- st00: Title_step_cue_00_timed_actor_modes, func_80101F7C, func_80106218, func_8010F47C, func_8010F674, func_8010F9F4, func_80113354, func_80116750
- st02: func_80101B2C, func_80105E60
- st03: func_8010B444, func_8010CD68, func_80112348, func_80112FF4, func_80113188, func_801134F4
- st04: St04_thrown_object_update, func_801085EC, func_80108D18, func_80108EAC, func_8010901C, func_80109BE8
- st05: func_80101330, func_801178EC, func_80121D68, func_80121FDC, func_8012237C, func_801244DC, func_80127610, func_801277A4, func_80127D08, func_80128B0C, func_801296D8, func_8012B0B4
- st06: func_80113DE4, func_801141EC, func_80119210, func_801193A4, func_8011B5F0, func_8011D2B4, func_8011D4AC, func_8011D720, func_8011DAC0
- st07: func_80105034
- st08: Stg_anim_palette_step, func_8010CED8, func_8010D06C, func_8010D260, func_8010E064, func_8010EC30, func_80110C28
- st09: func_80112E7C, func_801130F0, func_801131FC, func_80113490, func_80119390, func_80119D6C
- st0a: func_80111EB0, func_80112250
- st0b: Stg_anim_palette_step, func_8010E8DC, func_80110B5C, func_80110DD0, func_80111170, func_80113120, func_80116228, func_801185D4
- st0c: Stg_turn_z_variant_update
- st0d: Stg_anim_palette_step, func_8010A010, func_8010ABDC
- st0e: func_80106E9C, func_80109DEC, func_8010D118
- st10: func_8010BAC0, func_8010BC54, func_8010BE48, func_8010CC4C, func_8010D818
- st12: func_80101618, func_801017AC
- st13: func_801024F4, func_80102894, func_80105A5C, func_80108840, func_8010BB8C
- st14: Stg_anim_palette_step, func_80101F2C, func_80104808, func_8010FDB0, func_80110024, func_801103C4, func_80111330
- st15: Stg_anim_palette_step
- st16: Stg_anim_palette_step
- st17: Stg_anim_palette_step, func_80108BD4
- st19: func_80108F5C, func_8010C950, func_8010D754, func_8010E320
- st1a: Stg_anim_palette_step, func_8011DCD8, func_801206A0, func_80125B50
- st1b: func_8010B5D8, func_8010B76C
- st1d: Stg_anim_palette_step

### Kept FUNCTIONAL

D10: 92 (device named in each table row above). D5: 22, of which 17 have no sibling (`Actor_bone_pose_build`, `func_80038370`, `func_800433FC`, `Contact_move_target`, `func_80067D10`, `func_800D8A7C`,
`func_800D8894`, `func_800D8AE4`, `func_800D8854`, `func_80112E80`, `func_80112F70`, `func_801164A8`, `func_80105AB8`, `func_8010AFC0`, `func_80105D20`, `func_80114988`, `func_801019EC`) and 5 have another device or a lint conflict
(`func_80037CD8`, `func_801061D8`, `func_80102280`, `func_80102600`; `func_80119580`: its signed palette shifts cannot take the `(u32)` form extentlint asks for without changing the code).

### Addendum 1 (devsweep3 r1: the r2 review's P2, `.team/m7-devsweep2r2-review.md`)

`st03:Stg_anim_palette_step` and the `Stg_anim_palette_step` copies of st08, st0b, st17 and st1d were restored for their shared frame slot, but each stores the red/green result to the halfword
and then reads it back and ORs the blue in (the original has one `sh`): an intermediate store. The one-store forms (`red | green | blue` as one expression, in the four operand orders tried)
leave 19-23 lines differing (st03 measured), so all five went back to FUNCTIONAL (`NON_MATCHING` + `INCLUDE_ASM`; `make check` byte-identical, no new census sites).
The grep for the same pattern (two consecutive stores to one lvalue, the second reading it) over `src/` finds only these five; the r2 restores with a one-store form (st00, st0d, st14, st15, st16, st1a copies) keep their frame-slot rows. Their sibling comments still name the five, whose asm has the same frame.

## m7-farmhits20 r1: farm permuter from the plain form (30 min each, big-box/dl360)

- **func_8012AD08** (st1a): score 0, hand-reduced to one temp (d31ebc738, promoted to MATCHING). m7-farmhits20 r2: the review found that form still keeps `f14` after the three position stores (a store-order device); with `f14` moved right after the heading store it is 6 differing lines (score 180), so the function is FUNCTIONAL again (the old wrapper restored).
- **func_80101CC0** (st02): the plain form (constants stored directly, no `two` local, no identical arms) is 5 lines off (permuter score 225). The permuter reaches score 0 with the plain form plus one unused `int new_var;` at the top of the function, i.e. a pad local that only this function has (frame +8): a device, so it stays FUNCTIONAL (committed form unchanged). Open question: whether a sibling in st02 shares that dead frame slot (that would allow it under lane-rules).
- **func_80113894** (st17): the plain form (literal `* 2`, no `stride`) is 7 lines off (score 235, 468 vs 476 B). Score 0 again with the plain form plus one unused `int new_var;` (frame +8): the same pad-local device, so it stays FUNCTIONAL. Same open question for st17 siblings.
- **func_800177CC** (main, 20 B): best 30-min figure score 10 (about 1 line; the loop-tail `addiu` placement), 326k iterations; not matched.
- **func_8001782C** (main, 52 B): best score 55 (register allocation only; 7 lines before), 273k iterations; not matched.
- Not run (orchestrator: no new permuter runs): func_8011661C, func_80106898, func_8010405C, the D7 group A rows (st09 func_8010BED8 and 5 siblings).

## m7-farmhits21 r1: farm permuter on the D7 group A rows (30 min each, plain form, 4 jobs together)

Plain forms (the `sub` pointer inlined) measured first with `tools/diff.py --nonmatching`: 2 differing lines for func_8011661C, func_80106898, func_8010405C; 4 lines, 264 vs 268 B for st09 func_8010BED8. (`diff.py` without `--nonmatching` says MATCH there: it compares the INCLUDE_ASM build.) One `tools/permute_farm.py FUNC --unit U --time 30m` each (jobs qkjqly2d, qkjqmmh1, qkjqkp9p, qkjqkolw; 8 cores each). No score 0 on any row; all four stay FUNCTIONAL, C unchanged.

- **func_8011661C** (st09, 140k iterations), **func_80106898** (st0e, 210k), **func_8010405C** (st13, 306k): best permuter score 10 each, the same form: a new pointer local `s16 *p = (s16 *)((u8 *)arg0 + 0xD6)` read twice. Applied to func_80106898: `tools/diff.py --nonmatching` says 2 differing lines (score 10); the register shape is right and only the load offset differs (`lh v0,0(a1)` against the expected `lh v0,0xA(a1)`): the target keeps the +0xCC sub-record pointer in `a1`, used once after the call, which is the D7 device itself. No plain form reaches it.
- **func_8010BED8** (st09, 299k iterations): best score 10, but the form adds two locals (`s16 *new_var2 = &arg0->f382` and a `StgRec *new_var = arg0` copy only to shape `padCB[0]++`): a pad local and a pointer kept for scheduling, devices under lane-rules. Not applied or measured with `diff.py`. The 5 siblings were not run (same shape; no hit on the representative).
- Verdict: group A at 2 and 4 lines does not close with a plain form; the rows stay D7 devices (FUNCTIONAL, keeping the device C).

Resolved in m7-stageasm39: `func_80114DC4`, `func_80105228`, `func_80107C94`. Current MATCHING forms and proof: `docs/hard/hard-m7-stageasm39.md`.
