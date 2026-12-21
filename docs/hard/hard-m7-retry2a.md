# m7-retry2a: FUNCTIONAL retries in st06/st09/st0a/st08/st19, then st0f/st15/st16/st18/st1c/st1e (r1)

Step 0 on merge `ee12849b8` (master into swfix). The pool was every FUNCTIONAL function of st06, st09, st0a, st08 and st19, then
st0f, st15, st16, st18, st1c and st1e. A function was left out when its file is changed by another lane (farmhits, decomp, lane3,
lane4, lane6) or is on the brief's never-touch list (st06 `near_actors.c`, st08 `near_actors.c`, st09 `kind_actors.c`).
That left 30 functions (34 measured, minus 4 in the st08/st09 never-touch files); the other 54 pool entries sit in other lanes'
files.
Distances come from `tools/diff.py FUNC --nonmatching` after `make expected`, and count differing asm lines. Each verdict was
checked against the earlier rounds named below and the 11-01/11-02 rulings in `docs/lane-rules.md`. A form those rounds already
logged was not repeated. Result: no MATCH, no closer FUNCTIONAL body, and one ruling question (st08 `func_801082F0`).

| overlay | function | lines off | earlier rounds (`hard-m7-*.md`) | verdict |
|---|---|---|---|---|
| st19 | `func_80110630` | 1 | sweep86, smallasm1, stageasm4/22/39/41/47, stagesingle3 (farm jobs incl. yur2wcel) | unchanged: the jalr delay slot (`move a0,s0`); a goto form tried this round still gives 1 line; every closer farm hit is UB or a device |
| st09 | `func_8010DB84` | 1 | devsweep2, farmhits23, stageasm33/45/49/51/52/53/55, stagefam1, stagerule1 | unchanged: the last line needs `r + 0x348` held in s1 across `func_8004B414` for one use (D7; the 11-02 one-use pointer refusal) |
| st0a | `func_801029CC` | 3 | devsweep2, famport3, farmhits25, stageasm12/16/44/49/53/56, stagefam3, stagerule1 | unchanged: the 3 lines are relocations and jump targets only (`Stg_actor_shadow_step`, 644 B family F193, ahead of it in the unit is 640 vs 644 B); the C still holds a single-use `StgSub *` across calls (D7), as the devsweep2 ruling says; it is in the 388 B family of 6 (st05, st06, st0a, st0c, st10, st11), whose every matching path needs that single-use pointer (`docs/hard/hard-m7-stagefam3.md:10`) |
| st08 | `func_80101604` | 3 | farmhits5/6, swarm31, stageasm10/25/33/49, smallasm2, stagesingle1 | unchanged: 0 only through `do { } while (0)` (device) |
| st08 | `func_801082F0` | 3 | sw29, sweep94, stageasm10/25/33/49, smallasm2, stagesingle1 | **question** (below): a named non-const `s32 lock_clear = ~2;` MATCHES; not committed |
| st08 | `func_8010A418` | 3 | families3, stagefam2, stageasm10/21/25/33/49/53, smallasm2, stagerule1, ptrorder | unchanged: the closest permuter output reads `pos.y` before writing it (UB) |
| st09 | `func_8010E94C` | 4 | devsweep2, farmhits23, functd7, stageasm33/49/52/53, stagefam2, stagerule1 | unchanged: D7 |
| st09 | `func_8010F8E8` | 4 | devsweep2, farmhits23, stageasm33/49/52/53, stagefam2, stagerule1 | unchanged: needs an early-read device |
| st09 | `func_8010D6EC` | 5 | devsweep2, ptrorder, farmhits23, functd7, stageasm11/33/45/49/53/55, stagerule1 | unchanged: D7 |
| st0a | `Stg_actor_shadow_step` | 7 | famport3, farmhits6, stageasm12/15/34/37/44/49/53/56, stagefam3, stagerule1, sweep100 | unchanged: 644 B family F193 (st05, st06, st0a, st0c, st10, st11; `docs/hard/hard-m7-stagefam3.md:13`). The allowed defined-C form (typed `StgEffectStepTail`, shadow copy before its y subtraction) stands at 7 lines / 640 vs 644 B (`docs/hard/hard-m7-stagerule1.md:399,409`): the gap is argument setup around the shadow-y update plus one missing nop. The only closer search outputs move the y subtraction across the overlapping shadow copy (a dependent store, not the 11-01 independent-store ruling) |
| st09 | `func_8010E248` | 8 | 18 earlier rounds (families3/18, stagefam1, stageasm1..55, nearmiss1, ...) | unchanged: the permuter's 0 needs `do { } while (0)` (device) |
| st16 | `func_80100A7C` | 14 | sw29, sweep86/92, smallasm1/2, stageasm20/29/46/51, stagesingle3 | unchanged: needs the player address held across `func_80100970` for one use (D7), plus the same parked-mask form as the question |
| st0f | `func_80101C4C` | 22 | devsweep2, famport3, functd7, stageasm26/46/49/51/53/55/56, stagerule1 | unchanged: D7 |
| st1c | `func_801010C0` | 22 | devsweep2, famport3, functd7, leftover1, stageasm26/46/49/51/53/54/55/56, stagerule1 | unchanged: D7 (twin of st0f `func_80101C4C`) |
| st0f | `func_80103A74` | 39 | devsweep1/2, stageasm26/46/51, stagesingle2 | unchanged: D7 |
| st08 | `func_8010B0A0` | 43 | families3, famport3, stageasm10/25/33/45/46/49/53/56, stagefam5, stagerule1, sweep100 | unchanged: register allocation; far from a match |
| st06 | `func_80103438` | 47 | devsweep2, farmhits17, stageasm6/27/39/41/47/48/50, stagesingle1 | unchanged: 708 vs 728 B; the closer forms need a mixed-view device |
| st08 | `func_801018CC` | 140 | farmhits24, ovlbig2, stageasm10/25/33/49/53, stagesingle1 | unchanged: far off |
| st19 | `func_8010FCD4` | 72 | farmhits14, smallasm2, stageasm4/22/39/41/47, stagesingle3, sweep94 | excluded: D4 plus an uninitialised output |
| st06 | `func_8010DD70`, `func_8010E234`, `func_80112F34` | MATCH with device | devsweep2, farmhits25, stageasm39/47, stagefam6, stagerule1 | unchanged: the committed FUNCTIONAL body MATCHES only through an overlapping-store device |
| st06 | `func_80112C9C` | MATCH with device | devsweep2, farmhits25, stageasm39/47, stagesingle1 | excluded: same device as above |
| st06 | `func_80105D20` | MATCH with device | devsweep2, stageasm39/47, stagesingle1 | excluded: needs a frame pad that no sibling covers (11-01 frame-gap ruling) |
| st09 | `func_8010A68C`, `func_8010BED8`, `func_80116104`, `func_801161E0` | MATCH with D7 | devsweep2, farmhits23, functd7, stageasm*, stagefam1/2/8, stagerule1 | unchanged: each MATCH needs D7 |
| st09 | `func_8011661C` | MATCH with D7 | devsweep2, farmhits23, functd7, stageasm33/49/53, stagerule1 | excluded: its sibling reads one field twice (still D7 under the 11-02 ruling) |
| st08 | `func_80108D18` | MATCH with device | devsweep2, famport3, farmhits1, stageasm*, stagefam5, stagerule1 | unchanged: needs a dead-init device |

## Question: st08 `func_801082F0` (case 0), a parked mask reused for a second record

The target loads the mask once (`li a0,-3`) and uses it in two `and`s, one on the player record (s1) and one on the stage
record (s0). The second `and` sits in the delay slot of the `j` to the shared exit. The FUNCTIONAL C clears the bit with
`pl->f00 &= ~2; rec->f00 &= ~2;`, which compiles to `andi 0xfd` twice (3 lines). These forms were tried:

- `s32 lock_clear = ~2;`, set once and never reassigned, used for both clears: **MATCH**.
- `const s32 lock_clear = ~2;`: GCC folds it back to `andi`, still 3 lines.

The 11-01 rule allows a named constant local the asm keeps in its own register ahead of a loop. If `const` breaks the match, a
comment says what the constant means. The 11-02 rule extends this to a value kept across a later test. Here the register
serves two stores, with no loop and no test. sw29, stageasm10, smallasm2 and stageasm25/33 refused the parked `~2` as D4, but
those rounds came before 11-01. Is a named non-const local with a comment allowed when the asm reuses the constant register for
a second store? The same form appears in st16 `func_80100A7C`, which still needs D7 anyway.

## Left

All 30 functions above stay FUNCTIONAL. `func_801082F0` waits on the ruling. The 54 pool entries in other lanes' files were not
examined (st06 `license_scene.c`, `leashed_scene_actors.c`, `flyers_and_routes.c`; st08 `awards_and_trials.c`; st09 `slam_and_throwables.c`,
`tile_triggers_and_shootables.c`; st0a `near_actors.c`, `woods_boss.c`, `shots_and_particles.c`; st15 `text.c`; st18 `text.c`; st19 `text.c`,
`proximity_actor_shots.c`, `cutscene_cues.c`, `script_actors.c`; st1e `text.c`, `sprite_scroll_textures.c`; plus the never-touch files st06
`near_actors.c`, st08 `near_actors.c` (`func_8010386C`, `func_80105F1C`) and st09 `kind_actors.c` (`func_801088B0`,
`func_80109C94`)).

## r1fix pool (2026-11-03): no plain ASM left, all FUNCTIONALs logged

The r1fix pool (st14 `interactive_and_patrol_actors.c`, st1d `text.c`, `gunner_and_patrol.c`, st0a `text.c`, st08 `near_actors.c`, `text.c`, st1a
`title_sequence.c`, `finale_scene.c`, `terminal_messages.c`, st09 `leapers.c`, `kind_actors.c`, st0f `text.c`, st19
`sparks_and_particles.c`, st06 `contribution_talkers.c`, `path_movers_and_talkers.c`, `cutscene_stage_step.c`, `intro_cue_steps.c`, st1c `text.c`, st16 `text.c`)
holds **no plain `INCLUDE_ASM` function**: `tools/progress.py --units` shows asm 0 in every one of these files. Its 49
`INCLUDE_ASM` lines are the `#else` of FUNCTIONAL bodies. No other lane changes these files (checked against `master...` farmhits,
decomp, lane3, lane4, lane6). The functions r1 did not cover were measured with `tools/diff.py --nonmatching` (lines; generated:target
bytes when they differ). Each is logged as a dead end in the files named, so none was retried:

| unit | function | now | logged in | outcome |
| --- | --- | --- | --- | --- |
| st14 | `func_8010BCD8` | 1 | stagerule1 F496, stageasm45/51 | D7 single-use held pointer |
| st14 | `func_8010C39C` | 8, 124:128 | stagefam1 (128 B family), stageasm33/55 | unchanged; family searched |
| st14 | `func_8010B840` | 5 | stagerule1 F472, stageasm55 | D7 byte pointer across the mode-handler call |
| st14 | `func_8010A02C`, `func_801087E0`, `Stg_actor_variant_init`, `Stg_actor_reaction_begin` | MATCH with D7 | stagerule1 F298, devsweep2, stageasm45/49/52 | D7 (devicelint demotions) |
| st14 | `Stg_actor_init` | 24, 292:300 | stagefam1, stageasm45/49/52, families10 | far off; functest body |
| st1d | `Stg_actor_reaction_begin` | MATCH with D7 | stageasm18/39/45 | D7 |
| st1d | `func_8010E278` | 5 | stagerule1 F298 | D7 single use; permuter gain only via a junk `new_var` |
| st1d | `func_8010D27C` | 9 | stagefam8, stageasm42 | sub-record pointer with one use (D7) |
| st1d | `func_8010CF78` | 9, 260:268 | sw29, sweep91, stagesingle4 | needs a local array only to shape the frame |
| st1d | `func_8010253C` | 13, 228:216 | devsweep2, stageasm42 | D7 |
| st1d | `func_80101DFC`, `func_80102864`, `func_80102B54`, `func_80100920` | 14, 13, 47, 117 | sw29, stageasm7/23/42, stagesingle4 | far off |
| st1a | `func_8012C1C0` | 17 | stageasm42/52, sweep70-76, farmhits7 | four searches, best 120, no legal match |
| st1a | `func_8010693C`, `func_80105DD8` | 11, 13 | devsweep2, farmhits25 | MATCH only with the `~2` mask parked (D4); see the r1 question |
| st1a | `func_8010441C`, `func_80103CB8`, `func_80103ECC`, `func_801066A0` | 27, 21, 46, 40 | sw29, swfixst1b, stageasm42, stagesingle4 | far off |
| st0a | `Stg_entry_setup` | 6, 360:360 | stagerule1 F354 (r2 finding 2), stageasm16 | the target reads the 0x50 table word after the 0x48 store; plain C hoists it above the 0x4C store; only the early-address local closes it (question below) |
| st09 | `func_801088B0` | 6 | stagerule1 F730 (r2 finding 5a) | 24 store orders, no device-free match |
| st09 | `func_80109C94` | MATCH with device | devsweep2 | pointer to a local kept only for a saved register (D7) |
| st08 | `func_8010386C` | MATCH with D7 | devsweep2 | D7 |
| st08 | `func_80105F1C` | 2, 416:420 | its FUNCTIONAL comment | early single-field read |

### Question: F354 `Stg_entry_setup`, the same form is MATCHING in st17 and st1d

The four F354 copies are one asm. In st17 and st1d, `Stg_entry_setup` is MATCHING with `u32 *extra = &table[D_800C1B61[0]];` taken
before the 0x48 store and read at the 0x50 store. stagerule1 r2 (finding 2, `186de5df4`) demoted st0a and st11 to FUNCTIONAL for
that early address. `tools/devicelint.py --tree src/ovl/st1d src/ovl/st17` does not flag the st17 and st1d copies. So the family
is split between the two tiers on the same form. Either st0a and st11 go back to MATCHING with the st17 body, or st17 and st1d are
demoted (and devicelint learns the pattern). This round leaves all four as they are.
