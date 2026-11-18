# Earned release chain on Redux (m7-reduxchain1)

The ancestry of `seg_lake_earned_mb_maingate_through` contains 38 legs and zero
forged cards. The nine longest legs reached their comparison bound on both
runners. One has equal endpoint fields, and eight have different endpoint fields.
Every completed leg has a CD-count split. Eight reach a different stage at some
pass. The uninterrupted Main Gate leg reaches the ending on PC, while Redux
leaves the fight and ends in stage 0.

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

## What split first

- **Two CD-count leads accompanied a load that only PC completed by the
  bound.** City Gauge split on CD at 43011, then PC entered stage 25 at 43043.
  Ruins split on CD at 14093, then PC entered stage 5 at 14096. Redux
  stayed in the prior stage at those transitions. Both are consistent with
  the [P16 CD-lag family](pc-playthrough.md#problems-the-most-blocking-first), with the
  request cause still untraced.
- **Six stage splits followed earlier CD-count drift.** New Game to Attack,
  Woods License and City Hall Heal first split on CD for one pass. Their
  first stage split came thousands of passes later. The Main Gate ending
  retained unequal CD counts from 17558 through the first stage split at
  18952. Takeoff had an initial one-pass CD gap and later split on stage at
  13623 while both sides had CD count 18, at different offsets. Main Gate
  Entry split on CD at 6767 and on stage at 8161. The trace order establishes
  CD drift before the stage departures. The request or gameplay event that
  caused each departure remains unresolved.
- **Inputs followed the changed stage.** All eight stage-divergent legs
  logged a down edge delivered in different stages. Six delivered every
  down edge at the same global pass. Takeoff and Main Gate Entry moved or
  lost CD-relative edges after their stage splits, so those edges could
  compound the divergence. The captured splits establish no new mechanism.
- **Boat 1 Won Survey recovered at the endpoint.** Its pinned facts also
  agreed at 43810. The first CD lead lasted one pass, no stage split was seen,
  and the endpoint at 43811 has zero differences across 23 fields. That is
  an endpoint match with CD drift during the leg.

## Coverage limit

Job `j1417` ran in descending endpoint-pass order. The tenth leg,
`card-attack-unforged-win`, stopped before its 38201 bound. The retained prefix
has equal CD counts and stages through pass 11210
(`card-attack-unforged-win-wgf5fmwi/card-attack-unforged-win.jev` and
`redux.trace`). Its log records an emulator pause diagnostic at video frame
24712 and the run hit its 211-second wall-clock timeout. The diagnostic does
not establish a CPU exception. There is no Redux endpoint for this leg.

The time box left these 28 legs unattempted, in descending endpoint-pass order.

- `card-earned-cardon-arrival-survey`
- `card-lake-earned-takeoff-survey`
- `card-earned-cardon-chapter4-survey`
- `card-lake-earned-mb-uptown-win`
- `card-road-stage10`
- `card-lake-earned-machine-buster`
- `card-lake-earned-mb-street2`
- `card-lake-earned-mb-clozer-area5`
- `card-lake-earned-mb-maingate-door`
- `card-lake-earned-mb-gate`
- `card-lake-earned-mb-clozer-air-first`
- `card-lake-earned-mb-street3`
- `card-lake-earned-mb-clozer-active-flutter`
- `card-lake-earned-mb-boss-won`
- `card-lake-earned-mb-subcity1`
- `card-lake-earned-mb-key1`
- `card-lake-earned-mb-key3`
- `card-lake-earned-mb-clozer-boss`
- `card-lake-earned-mb-key2`
- `card-lake-earned-mb-clozer-key534`
- `card-lake-earned-mb-key2-home`
- `card-lake-earned-mb-clozer-console-area4`
- `card-lake-earned-mb-clozer-area9`
- `card-lake-earned-mb-clozer-key535`
- `card-lake-earned-mb-clozer-generator`
- `card-lake-earned-mb-clozer-console`
- `card-lake-earned-mb-clozer-roof`
- `card-earned-forest-604-survey`
