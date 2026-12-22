# m7-solsw19 r1: bounded FUNCTIONAL-to-MATCHING retries

Base: `89ed4096a3799e4428f0490726b41e1be27de4b2` (scratch branch `solsw19`, 2026-11-03).
Result: **0 promoted / 3 misses / 31 untried**. All 34 pool functions were measured.
No production C, declarations, fixtures, compiler settings or tiers were retained as changes.
Existing score-zero device bodies remain FUNCTIONAL. No permuter, farm test or local pc-test ran.

## Measurement context

The first measurement attempt lacked expected objects; `make expected` supplied them.
The sandbox blocks execution of the 32-bit cc1 (signal 31), so successful compiler measurements
and byte-identity checks ran outside that sandbox. No compiler or host setting changed.
Pool measurements used each explicit objdiff unit and its configured compiler settings:
`main/scene_script` is the existing -G0 cut, the other two main units are -G32,
and overlays are -G0. The baseline ELF was fresh when the full pool was scored.
Scratch variants used `--nonmatching --by-name`, because modifying a source makes its ELF stale.
These by-name figures include alias-symbol spelling differences; they are not mixed with
baseline address-resolved figures when assessing improvement. Baseline MATCH is never itself
permission to remove a documented device. All scratch bodies were restored exactly.

## func_801048FC (st0b/scene_and_near_actors): miss, about 3 minutes

Prior forms: `hard.md` (toggle and table-array recipe), `hard-m7-stageasm55.md`,
`hard-m7-stagesingle2.md`, `hard-m7-retry7b.md`.
Fresh baseline: 6 lines / score 40, 2076/2076 B; comparable by-name baseline: 10 / 60.
Only the following unlogged combinations were probed:

| Form | By-name lines / score | Bytes |
| --- | --- | --- |
| Duplicate the state-halfword reset in both f09 arms | 10 / 60 | 2076/2076 |
| Duplicate both the state reset and flag clear in both arms | 10 / 60 | 2076/2076 |
| Named `const s32 part_colour = 0x4210` before the parts loop | 10 / 60 | 2076/2076 |
| Named non-const `s32 part_colour = 0x4210` before the parts loop | 8 / 40 | 2076/2076 |
| Non-const colour plus reset before toggle, then flag clear | 11 / 105 | 2076/2076 |
| Non-const colour plus flag clear before toggle, then reset | 21 / 785 | 2064/2076 |
| Non-const colour plus toggle, flag clear, then reset | 11 / 255 | 2076/2076 |
| Non-const colour plus reuse of the consumed halfword scratch for the f09 test | 8 / 40 | 2076/2076 |

The non-const colour removes the two loop-initializer order differences; const does not.
It is covered by the 11-01 named-constant rule (set once before the loop, held in its own
register). Arm duplication, independent-field store order and fully-consumed value reuse
are covered by the 11-01/02 rulings. None fixes the remaining toggle load/branch register.
The two local-call address differences and four by-name table aliases are comparison context,
not claimed fixes. No candidate was promoted or retained.

## func_801067CC (st06/license_scene): miss, under 1 minute

Prior forms: `hard-m7-stagesingle1.md`, `hard-m7-stageasm22.md`,
`hard-m7-stageasm41.md`, `hard-m7-stageasm47.md`.
Fresh baseline: 5 lines / score 230, 180/176 B; comparable by-name baseline: 3 / 220.
Unlogged indexed `goto next_row` loop: 23 lines / 1299, 176/176 B.
Unlogged typed-byte cursor with the stride advance only on the goto-back edge: 8 / 245,
176/176 B. The 11-01 goto-loop and array-cursor rules cover these forms. Neither matches.
The real void prototype of `Camera_init_scene_motion` was preserved; no empty wrapper was introduced.
Both scratch variants were restored.

## func_801058E4 (st0b/scene_and_near_actors): miss, under 1 minute

Prior forms: `hard.md`, `hard-m7-stageasm55.md`, `hard-m7-stagesingle2.md`.
Fresh baseline: 27 lines / score 630, 1252/1252 B; comparable by-name baseline: 37 / 680.
The consumed s32 turn temporary was reused as a neutrally named `value` for the speed
loads and updates, removing the separate s16 speed local. This uses the 11-02 dead-value
reuse rule; the old turn is consumed before each reassignment and stores still narrow to
the signed halfword. Result: 66 lines / 2075, 1244/1252 B. Rejected and restored.

## Full pool survey

All rows remain unchanged at the base commit above. `untried` means measured and prior
forms/rulings reviewed, with no fresh source variant selected; each took under 1 minute of
individual measurement/triage, excluding shared setup and history reads. `miss` means an
actual new source variant was measured. No old logged form was repeated as a new trial.

| Unit / function | Baseline | Disposition and blocker | Prior log |
| --- | --- | --- | --- |
| `st0b/scene_and_near_actors:func_8010179C` | MATCH | untried: D7/F354: raw +0x24 load pins a read across reset stores; typed load/store orders already logged. | hard-m7-stagesingle2.md |
| `st0b/scene_and_near_actors:func_8010295C` | MATCH | untried: D7: array-decay address used once after animation; no second field use. | hard-m7-stagesingle2.md |
| `st0b/scene_and_near_actors:func_80103858` | MATCH | untried: D7: +0x4E0 address passed once after animation; typed pointer adds no second use. | hard-m7-stagesingle2.md |
| `st0b/scene_and_near_actors:func_80104364` | MATCH | untried: D7: +0x4E0 address passed once after calls; direct/guard forms already logged. | hard-m7-stagesingle2.md |
| `st0b/scene_and_near_actors:func_801048FC` | 6 differing lines (score 40) | miss: 11-01 named constant, 11-02 arm duplication/dead-value reuse, independent-store order; toggle register remains. | hard.md; hard-m7-stagesingle2.md |
| `st0b/scene_and_near_actors:func_801058E4` | 27 differing lines (score 630) | miss: 11-02 dead-value reuse: consumed turn scratch reused for speed; regresses. | hard.md; hard-m7-stageasm55.md |
| `st0b/scene_and_near_actors:func_80105DF4` | 23 differing lines, size 752 vs 748 bytes (score 810) | untried: Raw alias heading store was refused; typed turret/member and copy/store orders already logged. | hard-m7-swarm31.md; hard-m7-stagesingle2.md |
| `st0b/scene_and_near_actors:func_801071D0` | 11 differing lines, size 196 vs 200 bytes (score 271) | untried: Keep real three-argument Stg_rowtab_create; typed marker/cursor forms already logged. | hard-m7-stageasm55.md; hard-m7-stagesingle2.md |
| `st06/near_actors:Stg_actor_shadow_step` | 7 differing lines, size 640 vs 644 bytes (score 285) | untried: F193: shadow copy precedes its overlapping y update; subtraction/cast variants already logged. | hard-m7-stagerule1.md |
| `st06/near_actors:func_80108F6C` | 3 differing lines (score 15) | untried: D7: saved +0x348 pointer accesses only one distinct halfword. | hard-m7-retry7b.md |
| `st06/near_actors:func_8010A684` | 38 differing lines, size 540 vs 552 bytes (score 714) | untried: F18: saved pause-table address survives calls for one lookup; loads-only ruling does not cover it. | hard-m7-stagerule1.md |
| `st06/near_actors:func_8010C0F4` | 2 differing lines (score 10) | untried: Overlapping word/halfword store order remains dependent, outside independent-store ruling. | hard-m7-stagefam6.md; hard-m7-retry7b.md |
| `main/scene_script:func_8001E4C4` | 6 differing lines (score 38) | untried: Counter/pointer register swap; loop shapes, goto and cursor forms already logged. | hard-m7-maineighteenth1.md; hard-m7-mainsmall1.md |
| `main/scene_script:func_8001E550` | 63 differing lines, size 364 vs 368 bytes (score 2503) | untried: Original reads an unassigned stack word; defined C cannot reproduce that input. | hard-m7-mainsecond4.md |
| `main/scene_script:func_8001E968` | 26 differing lines (score 143) | untried: Register allocation; switch duplication tried, zero only with empty do/while device. | hard-m7-mainninth1.md; hard-m7-swfix27.md |
| `main/effect_scale_radial:func_80047354` | 153 differing lines, size 768 vs 848 bytes (score 9548) | untried: Second-switch tail merging; arm duplication/typed forms already logged. | hard-m7-mainretry5.md; hard-m7-maintwentieth1.md |
| `main/effect_scale_radial:func_800477A0` | 88 differing lines (score 3270) | untried: Typed motion/matrix and per-case stores already logged; register/branch differences remain. | hard-m7-mainbig5.md; hard-m7-stageasm48.md |
| `main/effect_scale_radial:Effect_draw_radial_lines` | 79 differing lines, size 924 vs 928 bytes (score 3785) | untried: Typed radial record, trig/primitive registers and loop widths already logged. | hard-m7-mainretry5.md; hard-m7-maintwentieth1.md |
| `st1a/effects:func_80128F2C` | 92 differing lines, size 828 vs 864 bytes (score 2726) | untried: Defined endpoint aggregates already tried; original unwritten stack/frame recipe remains refused. | hard-m7-stageasm52.md; hard-m7-stagerule1.md |
| `st1a/effects:func_80129714` | 44 differing lines, size 204 vs 252 bytes (score 3180) | untried: Named constants do not cure the original unassigned point halfword; defined union already tried. | hard-m7-stageasm24.md; hard-m7-swfixst1a.md |
| `st1a/effects:func_80129EC4` | 60 differing lines, size 500 vs 536 bytes (score 3968) | untried: Typed sprite/table/trig and scene-width forms already logged; no new allowed form identified. | hard-m7-swfixst1b.md |
| `st03/hoverers_tile_cubes:func_801125F8` | 75 differing lines, size 728 vs 772 bytes (score 4176) | untried: Frame gap: no one original sibling documented covering the complete missing slot range. | hard-m7-stagefam5.md; hard-m7-stagebig1.md |
| `st03/hoverers_tile_cubes:func_80113DB8` | 19 differing lines, size 240 vs 236 bytes (score 550) | untried: 11-02 refused carry temp across unrelated byte increment; 11-03 loads-before-call rule does not apply. | hard-m7-stagerule1.md |
| `st08/area_spawns_and_score_scene:func_80101604` | 3 differing lines (score 65) | untried: Final flag reload crosses a store; logged zero uses empty do/while, still refused. | hard-m7-stageasm25.md; hard-m7-stagesingle1.md |
| `st08/area_spawns_and_score_scene:func_801018CC` | 140 differing lines (score 6696) | untried: Large state machine: shared-scene-phase rewrite and prior typed forms already logged. | hard-m7-stageasm53.md; hard-m7-stagesingle1.md |
| `st0c/subgate_scene_and_near_actors:func_80101E90` | 7 differing lines, size 640 vs 644 bytes (score 285) | untried: F193: same dependent shadow-copy/y-update gap as st06; no fresh allowed form. | hard-m7-stagerule1.md |
| `st0c/subgate_scene_and_near_actors:func_801028DC` | 3 differing lines (score 15) | untried: D7: one subrecord halfword after calls, same row-steering family as st06/st05. | hard-m7-stageasm56.md; hard-m7-stagerule1.md |
| `st19/cutscene_cues:func_80111458` | 10 differing lines, size 256 vs 268 bytes (score 725) | untried: Raw-offset reload device; real-member and signed/unsigned counter forms already logged. | hard-m7-stageasm41.md; hard-m7-stagesingle3.md |
| `st19/cutscene_cues:func_80111B1C` | 23 differing lines (score 1115) | untried: Table cursor/index/store orders already logged; closest zero uses empty wrappers/early address. | hard-m7-stageasm22.md; hard-m7-stagesingle3.md |
| `main/island_map_debug:func_80062CF0` | 5 differing lines (score 265) | untried: 11-02 refused row-word carry temp across unrelated clear; no opaque call between them. | hard-m7-lastasm1.md |
| `st00/leaping_actors:func_80105DEC` | MATCH | untried: D7: local origin address held across calls for one pass; no existing distinct pointer field use. | hard-m7-stagefam4.md; hard-m7-stagerule1.md |
| `st05/hoppers_and_offset_actors:func_8010B438` | MATCH | untried: D7: saved subrecord address has one halfword access; no second distinct field/pass. | hard-m7-stagerule1.md |
| `st06/license_scene:func_801067CC` | 5 differing lines, size 180 vs 176 bytes (score 230) | miss: 11-01 goto-loop/typed array cursor: indexed goto and conditional cursor advance both miss. | hard-m7-stagesingle1.md; hard-m7-stageasm41.md |
| `st17/scene_text_groups:func_8010787C` | MATCH | untried: D7: +0x4E0 address passed once after handler and animation calls. | hard-m7-stagerule1.md; hard-m7-functd7.md |

## Family scope

The fresh `tools/families.py --json` census was matched by unit and name, avoiding equal
addresses/names from unrelated overlays. Pool family members and all outside-pool siblings
are listed in the task report. No family form matched, so no copies were edited.
No new ruling question remains: the tried forms are covered and the exclusions stay in force.
