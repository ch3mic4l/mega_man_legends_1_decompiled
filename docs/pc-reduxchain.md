# Earned release chain on Redux

The ancestry of `seg_lake_earned_mb_maingate_through` contains 38 legs and zero
forged cards. Across m7-reduxchain1, m7-reduxchain2 and m7-reduxchain4, both
runners reached the comparison bound on all 38 legs. Sixteen have equal
endpoint and pinned checkpoint fields, 22 differ at the endpoint, and 19 show
a stage split. The uninterrupted Main Gate leg reaches the ending on PC. Redux
dies in the fight and ends in stage 0.

Both runners used the committed press file for each leg. For each Continue the
tool used the same PC-generated earned parent card bytes on both runners. Each
leg starts independently from its PC parent save. The PC used CPU CD timing
and passed the leg's pinned checkpoint assertions. For card-producing legs the
comparison samples the pre-save loop top. The final leg uses its manifest bound.
The endpoint comparison uses stage, area, position, life, raw Zenny, chapter,
pending chapter, overlay window, and every additional field pinned by that leg.
PC and Redux end columns give stage/area, (x,y,z), life/max life and raw Zenny.
The final columns give the first differing completed-CD count and stage passes,
each with PC and Redux CD phases (`count+loops since finish`).

The initial New Game leg ran paced and was reanalyzed with the committed parser.
Its 12,000-pass paced versus unlimited pilot agreed on CD count, CD offset,
stage, overlay window and 2,972 input edges with the same BIOS. The prefix
contains zero manifest checkpoints. The subsequent runs used unlimited host
pacing, with the same emulated input scheduling.

| Leg | End pass | PC end | Redux end | Differing fields | First CD split, PC / Redux | First stage split, PC / Redux |
|---|---:|---|---|---:|---|---|
| `card-attack` | 87281 | 5/1 (5634,-1,-1599) 80/80 20 | 4/0 (-2977,-1,5153) 80/80 25 | 6/11 | 23465 (77+102 / 78+1) | 40655 (110+33 / 105+5652) |
| `seg_lake_earned_mb_maingate_through` | 77400 | 1/0 (0,0,0) 80/80 0 | 0/1 (2713,-1,-11743) 12/80 15 | 9/27 | 17558 (23+4870 / 24+1) | 18952 (26+430 / 27+943) |
| `card-earned-woods-license` | 55524 | 5/0 (6177,-1,-1503) 80/80 13 | 0/1 (4447,-1,-4129) 80/80 0 | 9/14 | 5090 (12+1 / 11+14) | 11663 (29+32 / 23+6) |
| `card-cityhall-unforged-heal` | 53683 | 6/0 (544,-769,1408) 80/80 45 | 1/0 (0,0,0) 80/80 0 | 8/11 | 10287 (22+1 / 21+870) | 12662 (25+1004 / 27+943) |
| `card-lake-earned-boat1-won-survey` | 43811 | 13/0 (1800,-129,-40) 80/80 38 | 13/0 (1800,-129,-40) 80/80 38 | 0/23 | 5069 (12+1 / 11+14) | none |
| `card-lake-earned-mb-city-gauge` | 43529 | 25/3 (-6144,-1,8192) 96/96 53 | 5/0 (7647,-1,2569) 96/96 53 | 6/25 | 43011 (84+1 / 83+175) | 43043 (84+33 / 83+207) |
| `card-lake-earned-mb-ruins` | 41698 | 20/0 (256,-34,-29440) 80/80 28 | 4/0 (-3121,-1,2977) 80/80 30 | 12/29 | 14093 (21+1 / 20+1104) | 14096 (21+4 / 20+1107) |
| `card-lake-earned-mb-takeoff` | 41608 | 27/6 (-64,-1,192) 80/80 28 | 0/1 (2657,-1,-4833) 80/80 0 | 17/30 | 5108 (12+1 / 11+14) | 13623 (18+1814 / 18+943) |
| `card-lake-earned-mb-maingate-entry` | 39592 | 26/9 (-768,-1345,20960) 112/112 153 | 0/1 (4243,-1,-4845) 80/80 0 | 23/27 | 6767 (12+1688 / 13+1) | 8161 (12+3082 / 16+943) |
| `card-attack-unforged-win` | 38201 | 5/1 (-512,-1,6400) 80/80 45 | 7/2 (0,0,0) 80/80 0 | 7/11 | 14449 (71+4716 / 72+1) | 15844 (71+6111 / 75+943) |

## Trace references

The capture directories below are relative to `build/pc/reduxchain-r1/` in lane4.
Each successful directory holds `comparison.json` (the initial run uses
`verified-comparison.json`), with both complete endpoint records and the per-field
checkpoint differences. `pc.log` and `run1.log` hold the input event evidence.

- `card-attack-bgbpll4g/` compares `card-attack.jev` line 87282 with `redux.trace` line 87389 (6 of 11 fields differ). First CD split at 23465 (lines 23466/23543). Stage 3/4 at 40655 (lines 40656/40760). The counts first equal again at 23466. The logs show first down edge in different stages 3/4 is UP at 41262 and 0 moved or missing down edges.
- `seg_lake_earned_mb_maingate_through-4bqasg8g/` compares `seg_lake_earned_mb_maingate_through.jev` line 77401 with `redux.trace` line 77462 (9 of 27 fields differ). First CD split at 17558 (lines 17559/17582). Stage 26/7 at 18952 (lines 18953/18979). The counts first equal again at 77270. The logs show first down edge in different stages 26/7 is R2+SQUARE at 20162 and 0 moved or missing down edges.
- `card-earned-woods-license-iv2l0zru/` compares `card-earned-woods-license.jev` line 55525 with `redux.trace` line 55872 (9 of 14 fields differ). First CD split at 5090 (lines 5091/5101). Stage 10/0 at 11663 (lines 11664/11686). The counts first equal again at 5091. The logs show first down edge in different stages 10/0 is CROSS at 11674 and 0 moved or missing down edges.
- `card-cityhall-unforged-heal-fgy_i_fl/` compares `card-cityhall-unforged-heal.jev` line 53684 with `redux.trace` line 53767 (8 of 11 fields differ). First CD split at 10287 (lines 10288/10308). Stage 6/7 at 12662 (lines 12663/12689). The counts first equal again at 10288. The logs show first down edge in different stages 6/7 is LEFT+R2+SQUARE at 12664 and 0 moved or missing down edges.
- `card-lake-earned-boat1-won-survey-f26306dt/` compares `card-lake-earned-boat1-won-survey.jev` line 43812 with `redux.trace` line 43885 (0 of 23 fields differ). First CD split at 5069 (lines 5070/5080). No stage split. The counts first equal again at 5070. The logs show no down edge in a different stage and 0 moved or missing down edges.
- `card-lake-earned-mb-city-gauge-jxnxshck/` compares `card-lake-earned-mb-city-gauge.jev` line 43530 with `redux.trace` line 43619 (6 of 25 fields differ). First CD split at 43011 (lines 43012/43099). Stage 25/5 at 43043 (lines 43044/43131). The counts never equal again by the bound. The logs show first down edge in different stages 25/5 is R1 at 43044 and 0 moved or missing down edges.
- `card-lake-earned-mb-ruins-necs2f30/` compares `card-lake-earned-mb-ruins.jev` line 41699 with `redux.trace` line 41722 (12 of 29 fields differ). First CD split at 14093 (lines 14094/14114). Stage 5/4 at 14096 (lines 14097/14117). The counts never equal again by the bound. The logs show first down edge in different stages 5/4 is UP at 14596 and 0 moved or missing down edges.
- `card-lake-earned-mb-takeoff-9qhrpelj/` compares `card-lake-earned-mb-takeoff.jev` line 41609 with `redux.trace` line 41643 (17 of 30 fields differ). First CD split at 5108 (lines 5109/5119). Stage 20/7 at 13623 (lines 13624/13641). The counts first equal again at 5109. The logs show first down edge in different stages 20/7 is UP+CROSS at 13688 and 178 moved or missing down edges. The first moved down edge is CIRCLE at `cd:27+5` (PC pass 34452, Redux 19506).
- `card-lake-earned-mb-maingate-entry-m8p49tof/` compares `card-lake-earned-mb-maingate-entry.jev` line 39593 with `redux.trace` line 39640 (23 of 27 fields differ). First CD split at 6767 (lines 6768/6780). Stage 29/7 at 8161 (lines 8162/8177). The counts first equal again at 32150. The logs show first down edge in different stages 29/7 is UP+LEFT+SQUARE at 8166 and 952 moved or missing down edges. The first moved down edge is CIRCLE at `cd:22+4` (PC pass 30989, Redux 10819).
- `build/pc/reduxchain4-r1/card-attack-unforged-win-4lnr4h7k/` compares `card-attack-unforged-win.jev` line 38202 with `redux.trace` line 38310 (7 of 11 fields differ). First CD split at 14449 (lines 14450/14521). Stage 5/7 at 15844 (lines 15845/15919). The counts never equal again by the bound. The logs show first down edge in different stages 5/7 is R2+SQUARE at 15960 and 0 moved or missing down edges (1747 / 1747).

## What split first

- **Five of the initial nine Redux legs went through game over.** City Hall Heal entered game
  over at 11265 and reached title stage 1 at 15276. It visited stage 0 at
  28061 and ended back at the title (1/0, chapter 0 versus PC chapter 1).
  Woods License entered game over at 11203 and reached stage 0 at 11663,
  with no stage 1 in the trace. It ended at 0/1, chapter 0 versus PC 2.
  Takeoff entered game over at 12227 and reached title at 16236. It ended
  at 0/1, chapter 0 versus PC 7 and buster attack 0 versus 2. Main Gate
  Entry entered game over at 6765 and reached title at 10774. It ended
  at 0/1, chapter 0 versus PC 10, max life 80 versus 112 and buster attack
  0 versus 2. Those four Redux endpoints had max life 80 and zero raw Zenny.
  Main Gate Through entered game over at 17556 and reached stage 7 at
  18952. At checkpoint 20160 it was in attract (7/4, chapter 0, max life
  80 and parts 0/0 versus PC chapter 10, max life 112 and parts 14/11).
  It reached stage 0 at 20703 in window 26, with no stage 1 in the trace,
  and ended at 0/1 with 12/80 life and 15 raw Zenny.
  Clozer Area 9 also reached game over in the
  [remaining 28 comparisons](#the-remaining-28-leg-comparisons).
- **Two CD-count leads accompanied a load that only PC completed by the
  bound.** City Gauge split on CD at 43011, then PC entered stage 25 at 43043.
  Ruins split on CD at 14093, then PC entered stage 5 at 14096. Redux
  stayed in the prior stage at those transitions. Both are consistent with
  the [P16 CD-lag family](pc-playthrough.md#problems-the-most-blocking-first), with the
  request cause still untraced.
- **The first CD-count split can precede the stage split by thousands of
  passes.** The first CD gaps for New Game to Attack, Woods License, City
  Hall Heal and Takeoff lasted one pass. Their first stage splits came
  later. Main Gate Entry and Main Gate Through first split on CD after
  Redux had already entered game over. The diagnostic passes below
  locate the gameplay losses earlier than the stage splits.
- **Inputs followed the changed stage.** The initial nine runs include eight
  legs with a down edge delivered in different stages. Six delivered every
  down edge at the same global pass. Takeoff and Main Gate Entry first
  moved or lost CD-relative down edges after their stage splits, at Redux
  passes 19506 and 10819 respectively.
- **Boat 1 Won Survey recovered at the endpoint.** Its pinned facts also
  agreed at 43810. The first CD lead lasted one pass, no stage split was seen,
  and the endpoint at 43811 has zero differences across 23 fields. That is
  an endpoint match with CD drift during the leg.

## First gameplay divergences in the five initial losses

The original captures listed above supply `comparison.json`, `pc.log`,
the per-pass PC `.jev` and the replay `.press`. In lane4,
`build/pc/reduxchain2-r1/diagnostics/<leg>/redux.trace` adds `D` rows with
loop-top position, signed life and game state. Its `run1.log` records the
applied press edges. Each `diagnostic.json` records a successful replay with
every original loop-top phase row and input edge reproduced through the
diagnostic bound. Main state 9 runs the game-over handler
(`Game_over_state` in `src/main/game_800155A4.c`).

The table pairs positions once both runs enter active play. It gives the
held inputs leading into each sampled loop top, before edges logged at
that pass. Life pairs are PC / Redux.

| Leg | Earliest paired gameplay difference | First unequal life | Zero then negative Redux life | Game over |
|---|---|---|---|---:|
| City Hall Heal | 8111, `RIGHT`, position (-1560,-1,-5778) / (-1591,-1,-5792) | 8957, `LEFT+R2+SQUARE`, 80 / 70 | 11051, `LEFT+R2`, 60 / 0. At 11236, neutral after releasing `LEFT+R2` and just before the next `LEFT+R2+SQUARE` edge, 60 / -10. | 11265 |
| Woods License | PC enters play at 5091, Redux at 5092, with neutral input. Position differs at 5105 with neutral input in the entrance sequence. | 7620, neutral between `CROSS` presses, 80 / 76 | 10495, `UP`, 64 / 0. At 11174, `DOWN`, 64 / -4. | 11203 |
| Takeoff | 8793, `UP+CROSS+SQUARE`, position (-33,-51,-13295) / (-33,-1,-13293) | 11264, `RIGHT`, 80 / 48 | 12124, neutral just before an `L1` edge, 48 / 0. At 12200, `L1`, 48 / -40. | 12227 |
| Main Gate Entry | 5744, `UP+L1+R2+SQUARE`, position (-707,-1,-1040) / (-724,-1,-1067) | 5970, `DOWN+LEFT+SQUARE` just before switching to `UP+SQUARE`, 96 / 92 | 6658, `RIGHT+R1`, 96 / 0. At 6736, `R1`, 96 / -4. | 6765 |
| Main Gate Through | 16255, `UP+LEFT+CROSS`, position (49,-1,-411) / (51,-51,-407) | 17294, `R2+SQUARE`, 64 / 16 | 17404, `R2+SQUARE`, 64 / 0. At 17529, `UP`, 64 / -48. | 17556 |

All five are gameplay losses with identical PC and Redux press-edge
schedules through game over. City Hall Heal, Main Gate Entry and Main Gate
Through took unequal damage before their first CD-count splits (10287,
6767 and 17558 respectively). Woods License and Takeoff had one-pass
CD-count splits at 5090 and 5108 before the observed position and damage
differences. Woods License also entered play one pass later while idle.
The timing could affect in-game state. The logs show zero input edges
shifted through the loss on either leg and leave the upstream cause of
the unequal damage open.

The later Clozer Area 9 comparison also shows Redux in game over at the
bound, with equal stage numbers throughout and all down edges logged on
the same passes.

## Pad timing before the first CD-count splits

The follow-up replay used the same earned card and press file for each
leg. It compared the shared PC and Redux state-line fields on every loop
top from pass 1. The raw stage-window word `win` differed at passes
1–141 (PC `0x00000000`, Redux `0x80010160`). These are the zero and
LOGO residue values for an unloaded stage window. Both runs show window
20 at pass 142 on each leg. [RAM comparison](../tools/pc/ramhash_compare.py)

The first gameplay differences are below. The pass in the third column
names the player update following that loop top. Values are PC / Redux.
The completed-CD count, passes since the last completion, stage and
scheduled press edges agree at each split. The `rand_calls` column
counts entries to the port's `psyq_rand` and PS1 `rand` (`0x8007FE50`).

| Leg | First differing gameplay fields at loop top | First different pad sample near the split | First unequal `rand_calls` | First unequal life pass / CD split pass |
|---|---|---|---|---|
| City Hall Heal | 8111, `x,z` (-1560,-5778) / (-1591,-5792) | 8110, DOWN release. Player reads RIGHT (`0x0020`) / RIGHT+DOWN (`0x0060`) in `func_8003C88C`. | 8487, 18067 / 18068 | 8957 / 10287 |
| Main Gate Entry | 5743, `lock,fire` both 1 / 0. Position and yaw follow at 5744. | 5742, UP+R2+SQUARE press with L1 held. Player reads `0x8610` / `0x0400`. The PC starts walking on the next player update, one pass before Redux. | 5765, 3386 / 3385 | 5970 / 6767 |
| Main Gate Through | 16255, `x,y,z` (49,-1,-411) / (51,-51,-407) | 16254, CROSS press with UP+LEFT held. Player reads `0x0090` / `0x4090`. Redux enters jump action 8 (`func_8003DC5C`) one pass earlier. | 16407, 58961 / 58962 | 17294 / 17558 |

`Pads_update` (`0x80012298`) derives held and pressed buttons from the
raw pad word via `Pad_update` (`0x800121AC`). The difference is present
in the raw word before the per-player update `func_8003C88C`
(`0x8003C88C`). The PC loop-top script stages the next mask for
`pc_pad_vblank`. The Redux probe schedules the edge at loop top and
applies the SIO override in its GPU vsync callback. On City Hall Heal and
Main Gate Entry the PC refreshes the raw pad between loop top and the
player update. Redux sees no GPU vsync between loop top and
`Pads_update` on those passes. On Main Gate Through, Redux sees one
GPU vsync before reading the pad, and the PC has zero pad vblanks before
its player update. Attribution to a native PC clock defect would
require a reference for controller delivery independent of the Redux
replay callback.

A control changed one PC input edge per leg. Extending DOWN by one pass
reproduced the Redux position at 8111–8116. Delaying UP+R2+SQUARE by one
pass reproduced the Redux lock and fire flags at 5743 and position at
5744–5749. Advancing CROSS by one pass reproduced the Redux jump and
position at 16255–16261. Each control leaves the other scheduled input
edges in place. These controls cover the first divergent reactions.
The subsequent fights and damage totals were outside their bounds.

The captures are under `build/pc/reduxchain3-r1/` in lane4. Each leg
has `pc.jev`, `redux.trace` and `result.json`. The paired
`input/*.pc.input` and `input/*.redux.input` logs contain the pad
observations. The single-edge PC control command uses the retained
`build/pc/reduxchain-r1/` press files and starting cards.

```sh
.venv/bin/python build/pc/reduxchain3-r1/input/control.py
```

## The remaining 28 leg comparisons

Job `j1432` ran the 28 previously unattempted legs shortest first at revision
`3281bd70cd865fa40669f7a843c3e2073fe82396` using the same CPU CD timing
mode and unlimited host pacing. Each result is in the leg's
`comparison.json` under `build/pc/reduxchain2-r1/<leg>-*/` in lane4.
Fifteen of the 28 have equal endpoint and pinned checkpoint fields. Ten
of those 15 had a CD-count split along the way. Thirteen differ at the
endpoint, including ten with a stage split and three whose stage numbers
agree throughout. The stage column compares stage numbers. The endpoint
columns include both stage and area.

| Leg | End pass | PC end | Redux end | Differing fields | First CD split, PC / Redux | First stage split, PC / Redux |
|---|---:|---|---|---:|---|---|
| `card-earned-forest-604-survey` | 6188 | 3/2 (6144,-1,24576) 80/80 13 | 3/2 (6144,-1,24576) 80/80 13 | 0/14 | none | none |
| `card-lake-earned-mb-clozer-roof` | 6476 | 19/6 (797,-577,-1551) 80/80 103 | 19/6 (797,-577,-1551) 80/80 103 | 0/37 | none | none |
| `card-lake-earned-mb-clozer-console` | 6534 | 19/2 (256,-97,128) 80/80 103 | 19/2 (256,-97,128) 80/80 103 | 0/37 | none | none |
| `card-lake-earned-mb-clozer-generator` | 7332 | 19/8 (-41,-1,833) 80/80 103 | 19/8 (-41,-1,833) 80/80 103 | 0/37 | 5092 (12+1 / 11+14) | none |
| `card-lake-earned-mb-clozer-key535` | 7872 | 19/8 (-6200,-1,781) 80/80 103 | 19/8 (-6200,-1,781) 80/80 103 | 0/37 | 5092 (12+1 / 11+14) | none |
| `card-lake-earned-mb-clozer-area9` | 8293 | 19/9 (-4352,-1153,-768) 80/80 103 | 19/5 (-1021,-1,798) -40/80 28 | 8/37 | 5092 (12+1 / 11+14) | none |
| `card-lake-earned-mb-clozer-console-area4` | 8360 | 19/4 (256,-2,1408) 80/80 103 | 19/4 (256,-2,1408) 80/80 103 | 0/37 | none | none |
| `card-lake-earned-mb-key2-home` | 9400 | 20/1 (1280,-769,-11168) 80/80 28 | 20/1 (1280,-769,-11168) 80/80 28 | 0/29 | 5111 (12+1 / 11+14) | none |
| `card-lake-earned-mb-clozer-key534` | 9802 | 19/5 (5725,-769,-257) 80/80 103 | 19/5 (5725,-769,-257) 80/80 103 | 0/37 | 5049 (11+1 / 10+74) | none |
| `card-lake-earned-mb-key2` | 11536 | 20/2 (-5290,-769,-6416) 80/80 28 | 20/2 (-5290,-769,-6416) 80/80 28 | 0/29 | 5111 (12+1 / 11+14) | none |
| `card-lake-earned-mb-clozer-boss` | 11824 | 19/8 (3741,-769,758) 80/80 103 | 19/8 (3741,-769,758) 80/80 103 | 0/37 | 5491 (14+1 / 13+169) | none |
| `card-lake-earned-mb-key3` | 11964 | 20/2 (7344,-769,-6392) 80/80 28 | 20/2 (7344,-769,-6392) 80/80 28 | 0/29 | 5111 (12+1 / 11+14) | none |
| `card-lake-earned-mb-key1` | 13000 | 20/1 (-5831,-769,-15627) 80/80 28 | 20/0 (256,-34,-29440) 80/80 28 | 6/29 | 5111 (12+1 / 11+14) | 11479 (17+1976 / 21+249) |
| `card-lake-earned-mb-subcity1` | 13020 | 29/0 (512,-1,8960) 96/96 53 | 18/0 (481,-1,147) 96/96 53 | 5/25 | 7616 (16+1 / 15+1391) | 7619 (16+4 / 15+1394) |
| `card-lake-earned-mb-boss-won` | 15998 | 20/4 (-123,-1,-8376) 16/80 28 | 0/0 (0,-272,3512) 80/80 0 | 23/30 | 5108 (12+1 / 11+14) | 14133 (23+1115 / 27+43) |
| `card-lake-earned-mb-clozer-active-flutter` | 17233 | 19/11 (-64,-1,192) 80/80 103 | 19/11 (-64,-1,192) 80/80 103 | 0/37 | 5092 (12+1 / 11+14) | none |
| `card-lake-earned-mb-street3` | 19210 | 29/2 (512,-1,5376) 96/96 303 | 1/0 (0,0,0) 80/80 0 | 19/23 | 5629 (12+550 / 13+1) | 7023 (12+1944 / 16+943) |
| `card-lake-earned-mb-clozer-air-first` | 23374 | 23/3 (12,-1473,-256) 80/80 103 | 23/3 (12,-1473,-256) 80/80 103 | 0/37 | 12338 (23+1 / 22+76) | none |
| `card-lake-earned-mb-gate` | 24114 | 20/4 (-223,-97,321) 80/80 28 | 20/4 (-236,-97,321) 80/80 28 | 2/30 | 5111 (12+1 / 11+14) | none |
| `card-lake-earned-mb-maingate-door` | 26356 | 26/2 (479,-193,-817) 112/112 298 | 26/2 (479,-193,-817) 112/112 298 | 0/24 | none | none |
| `card-lake-earned-mb-clozer-area5` | 26735 | 19/5 (-4864,-769,-1216) 80/80 28 | 19/5 (-4864,-769,-1216) 80/80 28 | 0/37 | 5050 (11+1 / 10+74) | none |
| `card-lake-earned-mb-street2` | 27690 | 29/1 (512,-1,8960) 96/96 203 | 0/1 (4478,-1,-4275) 80/80 0 | 16/23 | 5752 (13+134 / 14+1) | 7548 (15+1675 / 19+943) |
| `card-lake-earned-machine-buster` | 28346 | 4/0 (-3584,-1,3072) 80/80 38 | 8/0 (-4814,-769,7135) 80/80 38 | 7/24 | 5071 (12+1 / 11+14) | 11347 (20+33 / 19+1289) |
| `card-road-stage10` | 30476 | 10/0 (-1903,-1537,9695) 80/80 13 | 6/0 (-2527,-1,-3699) 80/80 13 | 6/15 | 14845 (33+1 / 32+1682) | 26583 (37+33 / 36+3820) |
| `card-earned-cardon-chapter4-survey` | 30547 | 14/0 (656,-481,2848) 80/80 38 | 14/2 (-4574,-385,-13279) 52/80 38 | 9/17 | 14905 (30+1 / 29+2103) | none |
| `card-lake-earned-mb-uptown-win` | 31992 | 25/3 (0,-1,0) 96/96 53 | 18/0 (7040,-1,-4664) 96/96 53 | 8/25 | 7869 (16+1 / 15+1395) | 7872 (16+4 / 15+1398) |
| `card-lake-earned-takeoff-survey` | 33497 | 13/0 (-1664,-129,1376) 80/80 38 | 5/0 (-6106,-1,9183) 80/80 38 | 6/16 | 31987 (32+1 / 31+2377) | 32019 (32+33 / 31+2409) |
| `card-earned-cardon-arrival-survey` | 34667 | 14/0 (-3179,-418,2816) 80/80 13 | 7/4 (0,0,0) 0/0 0 | 14/16 | 18961 (19+1 / 18+110) | 22561 (34+834 / 34+491) |

- **Clozer Area 9 ended in game over on Redux.** At pass 8293 on
  `card-lake-earned-mb-clozer-area9`, main state was 3 / 9 and life
  was 80 / -40 (PC / Redux). Stage numbers agreed throughout the leg,
  and both runners logged all 552 down edges on the same passes.
- **Four legs moved or missed scheduled down edges.** The moved or missing
  totals and PC / Redux down-edge counts were `mb-street2` (894,
  3785 / 3059), `mb-street3` (247, 2253 / 2078), `mb-subcity1`
  (692, 1042 / 350) and `mb-uptown-win` (607, 5630 / 5023). The
  other 24 logged every down edge on the same pass on both runners.
  Each of the four legs' first moved or missing edge was CD-relative
  and occurred after its first CD-count split. On `mb-street3`,
  Redux logged that edge at 5880, before the stage split at 7023.
  On the other three legs the first moved or missing edge came after
  the stage split. These counts track the logged schedule.
  The [pad timing follow-up](#pad-timing-before-the-first-cd-count-splits)
  measured one-pass differences in when the player sampled a scheduled
  edge on three of the initial legs.

## Pad, CD and gameplay order on the 14 differing endpoints

The 14 legs here are the 13 differing endpoints in the 28 additional
comparisons (measured in `m7-padphase1`) plus `card-attack-unforged-win`
(completed and measured in `m7-reduxchain4`). Each replay used the original
earned starting card and
press file, CPU CD timing on PC and unlimited host pacing on Redux.
The PC state lines and each runner's scheduled press log reproduced the
original captures. Redux also reproduced every original loop top and
the original endpoint and checkpoint state lines.

At each loop top we compared completed-CD count and the shared gameplay
fields, including player action and action step from the pad probe. A
second replay with the earlier study's state probe also compared main
step (`step`), stun, lock and fire through the first gameplay split.
The startup window values 0 and `0x80010160` are the unloaded-slot
values described above. We compared the raw port 1 pad word at the
entry to `Pads_update` on Redux and at the entry to its inlined body
on PC. Player-entry observations show which held and pressed bits
reached the player step. Pass numbers use the global loop count.
CD and gameplay observations come from the loop top. Pad sampling happens later
in that pass. A pad dash means the raw words agreed through the last pad
update before the stopping loop top.

The table gives PC / Redux values. Pad values are raw active-low words.

| Leg | End pass | First pad sample split | First CD-count split | First gameplay split | First difference class |
|---|---:|---|---|---|---|
| `card-lake-earned-mb-clozer-area9` | 8293 | — | 5092, 12 / 11 | 5093, `gmode` 3 / 2, `step` 0 / 1 | CD count first |
| `card-lake-earned-mb-key1` | 13000 | 8018, `0x7fef` / `0x3fef` | 5111, 12 / 11 | 5112, `gmode` 3 / 2, `step` 0 / 1 | CD count first |
| `card-lake-earned-mb-subcity1` | 13020 | 6797, `0xffef` / `0xff9f` | 7616, 16 / 15 | 6798, `action_step` 2 / 4, `x` 97 / 77, `z` -1012 / -948 | Pad edge first |
| `card-lake-earned-mb-boss-won` | 15998 | — | 5108, 12 / 11 | 5109, `gmode` 3 / 2, `step` 0 / 1 | CD count first |
| `card-lake-earned-mb-street3` | 19210 | 5114, `0xff6f` / `0xffef` | 5629, 12 / 13 | 5115, `x` 532 / 512 | Pad edge first |
| `card-lake-earned-mb-gate` | 24114 | 9206, `0xbfef` / `0x3fef` | 5111, 12 / 11 | 5112, `gmode` 3 / 2, `step` 0 / 1 | CD count first |
| `card-lake-earned-mb-street2` | 27690 | 5618, `0xbfff` / `0xff7f` | 5752, 13 / 14 | 5619, `action` 9 / 11, `action_step` 0 / 2, `x` 606 / 598, `z` 8934 / 8933, `stun` 0 / 1 | Pad edge first |
| `card-lake-earned-machine-buster` | 28346 | 10110, `0xffff` / `0xfbff` | 5071, 12 / 11 | 5072, `gmode` 3 / 2, `mode` 0 / 11, `sp_energy` 0 / 24, `step` 0 / 1 | CD count first |
| `card-road-stage10` | 30476 | 6986, `0xffff` / `0xffef` | 14845, 33 / 32 | 6987, `action` 0 / 2, `action_step` 1 / 4, `z` 4096 / 4128 | Pad edge first |
| `card-earned-cardon-chapter4-survey` | 30547 | 7992, `0xffcf` / `0xbfcf` | 14905, 30 / 29 | 10897, `z` -3384 / -3364 | Pad edge first |
| `card-lake-earned-mb-uptown-win` | 31992 | 7044, `0xff9f` / `0xffdf` | 7869, 16 / 15 | 7045, `action_step` 2 / 4, `x` 197 / 185, `z` -1140 / -1172 | Pad edge first |
| `card-lake-earned-takeoff-survey` | 33497 | 22928, `0xffff` / `0xfbff` | 31987, 32 / 31 | 22929, `action` 0 / 4, `yaw` 3776 / 3756 | Pad edge first |
| `card-earned-cardon-arrival-survey` | 34667 | 6710, `0xffff` / `0xffbf` | 18961, 19 / 18 | 6711, `action_step` 6 / 4 | Pad edge first |
| `card-attack-unforged-win` | 38201 | 5244, `0xbfff` / `0xffff` | 14449, 71 / 72 | 9949, `z` 8731 / 8766 | Pad edge first |

**Counts.** 9 pad edge first, 5 CD count first, 0 same pass, 0 other.

PC sampled the new mask one pass before Redux in all nine pad-first
legs. In each case both runners logged the script edge on the same pass,
and Redux caught up at the next pad read. Eight of the nine had one PC
pad vblank and zero Redux GPU vsyncs between loop top and `Pads_update`,
the phase seen on City Hall Heal and Main Gate Entry. Takeoff Survey's
L1 release at pass 22928 had one on both sides. PC read raw `0xffff`
while Redux still read `0xfbff`. The GPU-vsync count alone leaves the
ordering of the Redux override and the controller read unresolved.

Seven pad-first legs changed measured gameplay at the next loop top.
In Chapter 4 Survey, the first CROSS release split the sampled pad at
7992 and gameplay stayed aligned. The first position difference at
10897 follows a later RIGHT release at 10896, which also had pre-pad
counts of one / zero. Similarly, in `card-attack-unforged-win`, the first
CROSS press split the sampled pad at 5244 (pre-pad counts 1 / 0) and four
later CROSS edges (5926, 6138, 7054, 7266) kept gameplay aligned; the first
gameplay difference at 9949 (`z` 8731 / 8766) follows the DOWN release at
9948 (`DOWN+LEFT` to `LEFT`, raw `0xff7f` / `0xff3f`, pre-pad counts 1 / 0),
followed by `rand_calls` at 9955 (39879 / 39878), life at 9962 (37 / 42),
Redux zero life at 14305 (53 / 0), negative life at 14418 (53 / -5), game
over (`gmode` 9) at 14447, and the first CD-count split at 14449 (71 / 72).
The five CD-first legs had a gameplay split on
the next loop top before any differing pad sample. These comparisons
identify the order of the measured changes on each leg. The prior
single-edge controls cover the three pilot legs above.

A PC-side replay option could stage the union of scripted buttons as
usual and commit it to the raw pad word at the measured Redux sample
boundary. When Redux still sees the old mask, keep it through that
`Pads_update` and apply the pending mask before the next sample. When
Redux already sees the edge, make the new mask visible before the
current sample. A replay trace or a verified controller-delivery phase
would supply that boundary. Takeoff Survey shows why counting GPU
vsyncs alone is insufficient, and the earlier Main Gate Through result
shows why the option has to support either direction of offset.

The paired observations and validation logs are under
`build/pc/padphase1-r1/` in lane4. `measurements.json` records the sample
windows and first splits. `pad-callsite/pc.input` and `redux.trace`
hold the raw pad observations for each leg, and `pilot-state/` holds the
state-probe prefixes. Takeoff Survey's state sampling spans two runs
with identical pad, loop-top and scheduled-edge traces. The PC and
Redux captures pair 310,837 pad updates across the 13 legs.

## Opt-in pad-phase replay option (`m7-padphase2`)

`pc_game --pad-phase-trace FILE` (off by default; `src/pc/runtime/pad_phase.{h,c}`,
`PC_HOOK(pads_update)` in `src/main/game.c`, `src/pc/game/pc_main.c`) implements
the opt-in replay boundary proposed above. It loads `P pass=<P> raw=0x<HEX>`
rows from a Redux replay trace and commits scripted button masks at Redux's
`Pads_update` sample boundary in either direction: when Redux still sees the
old mask at pass `P`, PC keeps the old mask through that `Pads_update` and
applies the pending mask before the next sample; when Redux already sees the
new mask at pass `P`, PC refreshes the pad buffer at `PC_HOOK(pads_update)`
before `Pads_update` even when zero vblanks elapsed since the loop top. Only
scripted masks are presented (unscripted trace bits are never injected), and
with the flag omitted the default replay path is untouched.

Validated on all 13 `m7-padphase1` legs (re-captured under
`build/pc/padphase2-r1/` in lane4, comparing the 12 per-pass loop-top fields
`stage`, `area`, `x`, `y`, `z`, `yaw`, `hp`, `hp_max`, `gmode`, `mode`,
`sp_energy`, `zenny_raw` and `cd` against Redux, plus direct GDB raw-pad checks
at each pad-first leg's first differing pass `P` and `P+1`):

| Leg | Class | End pass | First differing raw pad `P` -> `P+1` (Redux / PC off / PC on) | Off: first gp / CD split, end diffs | On: first gp / CD split, end diffs |
|---|---|---:|---|---|---|
| `card-lake-earned-mb-clozer-area9` | CD-first | 8293 | — | 5093 / 5092, 8 | 5093 / 5092, 8 |
| `card-lake-earned-mb-key1` | CD-first | 13000 | — | 5112 / 5111, 5 | 5112 / 5111, 5 |
| `card-lake-earned-mb-subcity1` | Pad-first | 13020 | 6797: `0xff9f->0xffef` / `0xffef->0xffef` / `0xff9f->0xffef` | 6798 / 7616, 6 | none / none, 0 |
| `card-lake-earned-mb-boss-won` | CD-first | 22000 | — | 5109 / 5108, 0 | 5109 / 5108, 0 |
| `card-lake-earned-mb-street3` | Pad-first | 19210 | 5114: `0xffef->0xff6f` / `0xff6f->0xff6f` / `0xffef->0xff6f` | 5115 / 5629, 10 | none / none, 0 |
| `card-lake-earned-mb-gate` | CD-first | 24114 | — | 5112 / 5111, 2 | 5112 / 5111, 3 |
| `card-lake-earned-mb-street2` | Pad-first | 27690 | 5618: `0xff7f->0xbfff` / `0xbfff->0xbfff` / `0xff7f->0xbfff` | 5619 / 5752, 8 | 6606 / 5752, 0 |
| `card-lake-earned-machine-buster` | CD-first | 28346 | — | 5072 / 5071, 5 | 5072 / 5071, 0 |
| `card-road-stage10` | Pad-first | 30476 | 6986: `0xffef->0xffff` / `0xffff->0xffff` / `0xffef->0xffff` | 6987 / 14845, 7 | none / none, 0 |
| `card-earned-cardon-chapter4-survey` | Pad-first | 30547 | 7992: `0xbfcf->0xffcf` / `0xffcf->0xffcf` / `0xbfcf->0xffcf` | 10897 / 14905, 7 | none / none, 0 |
| `card-lake-earned-mb-uptown-win` | Pad-first | 31992 | 7044: `0xffdf->0xff9f` / `0xff9f->0xff9f` / `0xffdf->0xff9f` | 7045 / 7869, 5 | none / none, 0 |
| `card-lake-earned-takeoff-survey` | Pad-first | 33497 | 22928: `0xfbff->0xffff` / `0xffff->0xffff` / `0xfbff->0xffff` | 22929 / 31987, 5 | none / none, 0 |
| `card-earned-cardon-arrival-survey` | Pad-first | 34667 | 6710: `0xffbf->0xffff` / `0xffff->0xffff` / `0xffbf->0xffff` | 6712 / 18961, 11 | 22071 / 21618, 0 |
| `card-attack-unforged-win` (`m7-padedge1`) | Pad-first | 38201 | 5244: `0xffff->0xbfff` / `0xbfff->0xbfff` / `0xffff->0xbfff`; 9948: `0xff3f->0xff7f` / `0xff7f->0xff7f` / `0xff3f->0xff7f` | 9949 / 14449, 8 | 14559 / 14558, 0 |

All 8 pad-first legs read their first differing mask on Redux's pass (`P+1`)
with `--pad-phase-trace` on, and all 8 reach 0 endpoint differences (6 with
zero CD or gameplay splits across the entire leg; `mb-street2` and
`card-earned-cardon-arrival-survey` now split first on CD at passes 5752 and
21618 and still converge to 0 endpoint differences). All 5 CD-first legs stay
split at their CD-first passes (5092, 5111, 5108, 5111, 5071) as expected.

The ninth pad-first leg, `card-attack-unforged-win`, was added by
`m7-reduxchain4` after this validation. `m7-padedge1` replayed it with the
option on. The Redux side is a fresh local capture (job `j2797`, 687 s to pass
38201, BIOS `SCPH-7001 (US) (502224b6) [Scph7001.bin]`) whose every-pass
`Pads_update` rows were the trace, and the PC side is lane6 at
`e42db955c191f5b712010ac4ae772fc396079040`. The PC raw words were read by GDB
after `PC_HOOK(pads_update)` in `Pads_update`, so a refresh made by the hook
is included. With the option on, the PC reads both first differing masks on
Redux's pass and reaches 0 endpoint differences. It still has one transient CD split:
finish 74 counts at the top of pass 14558 on the PC and one pass later on
Redux, `step` follows at 14559, and the leg converges again before its end.
This is the same pattern as `mb-street2` and `card-earned-cardon-arrival-survey`.
That makes 9 of 9 pad-first legs at 0 endpoint differences with the option on.
Unit tests in `src/pc/padtest/padtest.c` (`test_pad_phase`) and CLI tests in
`tests/test_pad_phase_cli.py` cover both offset directions, the off control,
and malformed-trace setup errors.

## Completed partial leg (`m7-reduxchain4`)

Job `j1417` had stopped `card-attack-unforged-win` at pass 11210 on its
211-second wall-clock timeout. In `m7-reduxchain4`, re-running the leg with
`tools/pc/redux_chain.py card-attack-unforged-win --unlimited --timeout 3600
--pc-timeout 300` at revision `cc2a17edff32f5b247ece697d7c7086b0f341389`
completed both sides to the 38201 bound (639 s on Redux, BIOS
`SCPH-7001 (US) (502224b6) [Scph7001.bin]`), leaving 38 of 38 legs completed
and 0 partial legs. Its endpoint and split-order measurements are in the tables
above, with captures under `build/pc/reduxchain4-r1/` in lane4
(`card-attack-unforged-win-4lnr4h7k/` for the full leg, and `padprobe2/` for
the loop-top state and `Pads_update` probes, 0 `T`-row mismatches against the
full-leg trace; `padprobe2/` supersedes `padprobe/` for the pad and
`rand_calls` order, with `padprobe/` kept only for the life and game-over
passes 9962, 14305, 14418 and 14447, which both runs agree on where both
report them).

## Stage-setup CD charge

The switch exists since m7-cdcharge1: `pc_game --stage-setup-charge` (off by
default) and `tools/pc/release_check.py --stage-setup-charge`, which also swaps in
the 66 charged routes of `config/release_charged.yaml` (44 from m7-cdcharge1, 9
from m7-cdcharge2, 13 from m7-cdcharge3). With it the release check passes
373/373 (farm `farm-yqnqja_c`, revision `bcdbcc4750`). m7-cdcharge3 re-rooted the
six train-family entries on the charged train controller and kept the committed
presses of the seven entries that start from them
([docs/pc-p9.md](pc-p9.md#train-family-re-root-and-the-charge-on-redux-pass-through-m7-cdcharge3-r1-2026-12-01)).

`tools/pc/redux_chain.py --stage-setup-charge` passes the switch to the PC side
only. It reads the charged overlay and makes and replays its release cards
charged. Redux runs unchanged, because the original game has no switch. The one
charge-on comparison so far is `card-lake-earned-mb-maingate-entry`, the
re-rooted entry (revision `0b52740eec`, endpoint pass 75721, 24 of 27 fields
differ). Its first CD split is 6767 (12+1688 / 13+1) and its stage split 8161
(29 / 7), both the same as in the uncharged row above. Both splits lie in the
presses the two entries share, so the charge brings no new divergence there.
Redux leaves the route early in both comparisons and ends on the title.

## The five CD-count-first legs: the stage set-up's CPU time (`m7-padedge1`)

The five CD-first legs (`mb-clozer-area9`, `mb-key1`, `mb-boss-won`, `mb-gate`,
`machine-buster`) all split on completed CD request 12. It is the first read
after the stage set-up that follows finish 11. This is the request that
[m7-cdphase1](pc-p9.md#clozers-cd-finish-12-the-stage-set-ups-cpu-time-m7-cdphase1)
traced on the Clozer card. **Class: timing-model phase (the Q-RD1 kind), not a
PC bug.** The default PC clock charges no CPU time for that set-up pass, so the
read starts early and its last sector falls one pass before Redux's.

**PC timeline** (gdb on `pc_game` at lane6 `6285741ccf`; the four-way control
table below was re-run at `e42db955c191f5b712010ac4ae772fc396079040` and gave the same figures: `pc_hook_frame`,
`pc_hook_pads_update`, `CdControl`, `CdControlB`, `Cd_ready_cb_ring`,
`Cd_sync_cb`, `Cd_request_finish`, each with the CD model's tick `g.now`; one
tick = 1/9000 s, a vblank 150 ticks). Off = default, on = `--stage-setup-charge`:

| Leg | Finish 11 (pass, tick) | Set-up pass length off / on | ReadN after finish 11 off / on | Last sector (pass, ticks before the next top) off / on | Finish 12 counted at top, PC off / PC on / Redux |
|---|---|---:|---:|---|---|
| `mb-clozer-area9` | 5078, 1616853 | 300 / 2473 | +600 / +2476 | 5090, 63 / 5091, 282 | 5092 / 5093 / 5093 |
| `mb-key1` | 5097, 1622553 | 300 / 2650 | +601 / +2653 | 5109, 63 / 5110, 255 | 5111 / 5112 / 5112 |
| `mb-boss-won` | 5094, 1621653 | 300 / 2648 | +600 / +2652 | 5106, 63 / 5107, 256 | 5108 / 5109 / 5109 |
| `mb-gate` | 5097, 1622553 | 300 / 2650 | +601 / +2653 | 5109, 63 / 5110, 255 | 5111 / 5112 / 5112 |
| `machine-buster` | 5057, 1610553 | 301 / 1131 | +600 / +1134 | 5069, 64 / 5070, 274 | 5071 / 5072 / 5072 |

Read 12 takes the same 2,942 ticks from ReadN to the last sector on both
settings. Only its start moves. `Cd_request_finish` runs at the wake of the
next loop top (on that top's tick). With the charge, every leg counts finish 12 at Redux's loop
top. The Redux side is the kept per-pass trace (`T` rows, `since` 1 at that
top).

**Controls** (PC replays from the kept start cards and press files against the
`m7-padphase2` Redux traces under `build/pc/padphase2-r1/` in lane4: the 12
loop-top fields above plus `step`; end diffs count the 12 fields at the end
pass):

| Leg | End pass | Off: first CD / gp split, end diffs | Pad-phase on | Charge on | Pad-phase + charge |
|---|---:|---|---|---|---|
| `mb-clozer-area9` | 8293 | 5092 / 5093, 8 | 5092 / 5093, 8 | none / none, 0 | none / none, 0 |
| `mb-key1` | 13000 | 5111 / 5112, 5 | 5111 / 5112, 5 | 10887 / 8020, 0 | 10887 / 10888, 0 |
| `mb-boss-won` | 22000 | 5108 / 5109, 0 | 5108 / 5109, 0 | none / none, 0 | none / none, 0 |
| `mb-gate` | 24114 | 5111 / 5112, 2 | 5111 / 5112, 3 | none / 9207, 2 | none / none, 0 |
| `machine-buster` | 28346 | 5071 / 5072, 5 | 5071 / 5072, 0 | 11315 / 10111, 5 | none / none, 0 |

The off and pad-phase-on columns reproduce `m7-padphase2`'s figures. With
both opt-in controls, four legs have no CD or gameplay split at any loop top
and all five reach 0 endpoint differences. `mb-key1` keeps one later split:
read 20 (ReadN in pass 10847) ends 3 ticks before the top of pass 10886 on
the PC. Its finish therefore counts at 10887 against Redux's 10888. That is a
3-tick near tie of the kind acknowledged for Clozer's finish 11
([vblank period](pc-port.md), "Clozer's finish 11: the vblank period"). The
charge-only `gp` splits at 8020, 9207 and 10111 are pad edges that the
pad-phase option removes.

The charge does not fit every stage. On `card-attack-unforged-win` it moves
the first CD split from 14449 (71 / 72) to 5123 (11 / 12, the PC now a pass
**late**). With the pad-phase option as well, that leg still reaches 0 endpoint
differences (against the `j2797` capture). Without the pad-phase option it keeps
the 8 off-run differences. The pad-phase option alone gives 0, with its first CD
split at 14558 (74 / 73). Neither control is a default: the stage set-up charge stays opt-in
until a whole charged release chain passes ([Stage-setup CD charge](#stage-setup-cd-charge)).

**What still differs by default.** The default replay is unchanged, and so is
the measured truth for it: the 14 differing endpoints remain. The 9 pad-first
legs come from the loop-top vblank phase (Q-RD1). The 5 CD-first legs come
from the uncharged stage set-up pass. Both are CPU-time model phases, not PC
bugs. With both opt-in controls (`--pad-phase-trace` and
`--stage-setup-charge`), all 5 CD-first legs and the ninth pad-first leg reach
0 endpoint differences. `card-attack-unforged-win` itself needs only the
pad-phase option.
