# m7-stageasm44 r1: st0a/st0b FUNCTIONAL retries

## Step 0: merged baseline inventory

Measured at `972357f61` with `tools/diff.py FUNC --unit UNIT --nonmatching`; bytes are built/expected symbol extents, not padded section sizes. `tools/dupes.py --list` supplies the exact/relocation-normalized family exclusions. Active overlays: lane3 st05/st08/st09/st13/st04/st1e; decomp st0c/st0d/st10/st11; lane4 st1a/st1d. The never-touch families in the brief have no additional member in this pool. A zero-line FUNCTIONAL result does not override a recorded device ruling. Historical same-address names in other overlays are not exclusions.

23 FUNCTIONAL in st0a; 37 FUNCTIONAL in st0b. Plain ASM: **none in either overlay**, checked against expected function symbols and preprocessed MATCHING/FUNCTIONAL tiers.

| Overlay / function | Lines off | Built/expected B | Eligibility / exclusion |
|---|---:|---:|---|
| st0a `func_8010037C` | 0 | 360/360 (MATCHING since m7-stagerule1 F354) | active family: st11:func_8010011C, st1d:func_801002F8 |
| st0a `Stg_actor_shadow_step` | 92 | 684/644 | active family: st05:func_8010A9EC, st0c:func_80101E90, st10:Stg_actor_shadow_step, st11:func_801007CC |
| st0a `func_801029CC` | 4 | 388/388 | active family: st05:func_8010B438, st0c:func_801028DC, st10:func_80101F5C, st11:func_80101218 |
| st0a `func_801056F0` | 0 | 364/364 | active family: st04:Stg_near_mode2_pick, st05:Stg_near_mode2_pick, st08:Stg_near_mode2_pick, st0c:Stg_near_mode2_pick, st0d:Stg_near_mode2_pick, st10:Stg_near_mode2_pick, st11:Stg_near_mode2_pick, st13:Stg_near_mode2_pick, st1a:Stg_near_mode2_pick |
| st0a `func_801091F0` | 19 | 164/164 | active family: st0d:func_80109324 |
| st0a `func_80109294` | 31 | 208/208 | active family: st0d:func_801093C8 |
| st0a `func_801099DC` | 239 | 1172/1328 | active family: st0c:func_8010695C, st10:func_80106680, st11:func_80105298 |
| st0a `func_8010A02C` | 255 | 1248/804 | active family: st0c:func_80106FAC, st10:func_80106CD0, st11:func_801058E8 |
| st0a `func_8010A350` | 13 | 200/212 | active family: st0c:Stg_timed_retreat_step, st10:Stg_timed_retreat_step, st11:Stg_timed_retreat_step |
| st0a `func_8010AC9C` | 38 | 368/316 | active family: st0c:func_80107C1C, st10:func_80107940, st11:func_80106558 |
| st0a `func_8010B548` | 116 | 544/456 | active family: st0c:func_801084C8, st10:func_801081EC, st11:func_80106E04 |
| st0a `func_8010B0A8` | 143 | 832/716 | active family: st0c:func_80108028, st10:func_80107D4C, st11:func_80106964 |
| st0a `func_8010B444` | 7 | 260/260 | active family: st0c:func_801083C4, st10:func_801080E8, st11:func_80106D00 |
| st0a `func_8010B710` | 8 | 84/88 | active family: st0c:Stg_step_angle_away, st10:Stg_step_angle_away, st11:Stg_step_angle_away |
| st0a `func_8010B768` | 8 | 84/88 | active family: st0c:Stg_step_angle_toward, st10:Stg_step_angle_toward, st11:Stg_step_angle_toward |
| st0a `func_8010BECC` | 4 | 468/468 | D4 brightness constant, hard-m7-devsweep1.md:57 |
| st0a `func_8010E8A0` | 21 | 172/188 | D7 raw pointer, hard-m7-devsweep2.md:243 |
| st0a `func_8010CB1C` | 2 | 152/152 | parked constant, hard-m7-devsweep1.md:55 |
| st0a `func_80110AC4` | 172 | 688/668 | eligible |
| st0a `func_80110D60` | 175 | 712/764 | eligible |
| st0a `func_80111680` | 26 | 264/264 | D4 parked limit, hard-m7-devsweep2.md:42 |
| st0a `func_80112638` | 38 | 220/244 | active family: st05:func_80122764, st09:func_80113878, st13:func_80102C7C |
| st0a `func_801131C4` | 14 | 1032/1032 | active family: st05:func_80126990, st0c:Stg_shot_init, st10:func_8010AF9C, st11:Stg_shot_init |
| st0b `func_8010179C` | 0 | 200/200 | early read/pointer, hard-m7-devsweep2.md:386 |
| st0b `func_8010295C` | 0 | 332/332 | recorded extent/device demotion, hard-m7-devsweep2.md:456; raw sub-record pointer held across call remains |
| st0b `func_80103858` | 0 | 104/104 | D7 raw pointer, hard-m7-devsweep2.md:244 |
| st0b `func_80104364` | 0 | 160/160 | D7 raw pointer, hard-m7-devsweep2.md:245 |
| st0b `func_801045F8` | 0 | 772/772 | D4 constant, hard-m7-devsweep1.md:58 |
| st0b `func_801048FC` | 276 | 1968/2076 | eligible |
| st0b `func_80106E4C` | 1 | 288/288 | D7 raw pointer, hard-m7-devsweep2.md:247 |
| st0b `func_80105118` | 12 | 664/664 | D4 constant, hard-m7-devsweep1.md:56 |
| st0b `func_801058E4` | 135 | 1244/1252 | eligible |
| st0b `func_80105DF4` | 142 | 712/748 | raw alias store used to force load order, hard-m7-swarm31.md:12 |
| st0b `func_80106278` | 21 | 728/728 | D7 raw pointer, hard-m7-devsweep2.md:246 |
| st0b `func_801071D0` | 29 | 212/200 | eligible |
| st0b `func_80107F78` | 16 | 364/364 | active family: st04:Stg_near_mode2_pick, st05:Stg_near_mode2_pick, st08:Stg_near_mode2_pick, st0c:Stg_near_mode2_pick, st0d:Stg_near_mode2_pick, st10:Stg_near_mode2_pick, st11:Stg_near_mode2_pick, st13:Stg_near_mode2_pick, st1a:Stg_near_mode2_pick |
| st0b `func_80109DF4` | 7 | 428/428 | active family: st0d:Stg_row_table_alloc |
| st0b `func_8010AB6C` | 0 | 164/164 | active family: st0d:func_80109324 |
| st0b `func_8010AC10` | 0 | 208/208 | active family: st0d:func_801093C8 |
| st0b `func_8010ACE0` | 0 | 228/228 | active family: st0d:func_80109498 |
| st0b `func_8010B6D8` | 0 | 508/508 | early read/pointer, hard-m7-devsweep2.md:393 |
| st0b `func_8010D118` | 0 | 368/368 | early read/pointer, hard-m7-devsweep2.md:394 |
| st0b `func_8010F3B8` | 20 | 224/224 | active family: st10:func_8010A584 |
| st0b `func_801102A4` | 172 | 688/668 | eligible |
| st0b `func_80110540` | 175 | 712/764 | eligible |
| st0b `func_80111558` | 0 | 244/244 | active family: st05:func_80122764, st09:func_80113878, st13:func_80102C7C |
| st0b `func_80111E90` | 25 | 364/372 | active family: st0d:func_801042D0 |
| st0b `func_80112D10` | 7 | 520/520 | D8 primitive view, hard-m7-devsweep1.md:76; **MATCH in m7-stagesingle2 r4** (typed `StgPosUV` view at +0x90, frame slot shared with sibling func_80113120, user ruling 2026-11-01) |
| st0b `func_80113324` | 43 | 248/236 | eligible |
| st0b `func_80115068` | 72 | 540/520 | D5 frame pad, hard-m7-smallasm2.md:30 |
| st0b `func_80114A14` | 12 | 272/272 | duplicate colour store in best historical permuter form, hard-m7-smallasm1.md:32; 12-line plain form retained |
| st0b `func_80114DAC` | 22 | 148/144 | eligible |
| st0b `func_80114E5C` | 2 | 192/192 | store order device, hard-m7-devsweep2.md:396 |
| st0b `func_80115270` | 74 | 540/520 | D5 frame pad, hard-m7-smallasm2.md:30 and hard-m7-swfix7.md:11 |
| st0b `func_80115780` | 144 | 408/620 | active family: st0d:func_8010B29C |
| st0b `func_80115BCC` | 118 | 484/660 | active family: st0d:func_8010B6E8 |
| st0b `Stg_anim_palette_step` | 11 | 500/500 | active family: st05:Stg_anim_palette_step, st08:func_80111748, st0d:func_80109D2C, st13:Stg_anim_palette_step, st1a:func_8012B63C, st1d:func_80112870, st1e:Stg_anim_palette_step |
| st0b `func_80116728` | 46 | 772/772 | eligible |
| st0b `func_80117B14` | 56 | 296/316 | eligible |
| st0b `func_80117F30` | 120 | 1180/1228 | split packet read / early link pointer, hard-m7-swarm31.md:16 |

## Eligible retry order

The device exclusion includes historical rejected near-matches even when the current FUNCTIONAL body is device-free. The old extra-argument reading for `func_801071D0` is superseded by the real three-argument declaration; no extra arguments will be introduced. The initial scratch colour-packing probe for `func_80114A14` was discarded after the historical duplicate-store exclusion was confirmed; its repository body was never changed.

| Rank | Overlay / function | Start lines | Start B |
|---:|---|---:|---:|
| 1 | st0b `func_80114DAC` | 22 | 148/144 |
| 2 | st0b `func_801071D0` | 29 | 212/200 |
| 3 | st0b `func_80113324` | 43 | 248/236 |
| 4 | st0b `func_80116728` | 46 | 772/772 |
| 5 | st0b `func_80117B14` | 56 | 296/316 |
| 6 | st0b `func_801058E4` | 135 | 1244/1252 |
| 7 | st0a `func_80110AC4` | 172 | 688/668 |
| 8 | st0b `func_801102A4` | 172 | 688/668 |
| 9 | st0a `func_80110D60` | 175 | 712/764 |
| 10 | st0b `func_80110540` | 175 | 712/764 |
| 11 | st0b `func_801048FC` | 276 | 1968/2076 |

## Retry figures

All retained bodies remain FUNCTIONAL. Every eligible function already has an instruction-derived functest (the two ring tests cover all four overlay copies).

| Overlay / function | Start → end lines | Form | End B / expected | Remaining difference / rejected attempt |
|---|---:|---|---:|---|
| st0b `func_80114DAC` | 22 → 21 | FUNCTIONAL; grouped colour-channel OR tree | 144/144 | Register allocation for record/counter, shift scheduling and free-call delay slot; typed scale view and counter preloads do not improve it. |
| st0b `func_801071D0` | 29 → 14 | FUNCTIONAL; typed two-word initialization and markers in slots 3..8 | 196/200 | Frame 0x20 versus 0x30, outgoing stack store and delay slot; the real three-argument callee signature is unchanged. |
| st0b `func_80117B14` | 56 → 7 | FUNCTIONAL; typed six-byte row and direct comparison branches | 316/316 | Two comparison load orders; completed 30-minute NFS permuter yields no usable improvement. |
| st0b `func_80113324` | 43 → 36 | FUNCTIONAL; typed two-word quad sources and entry counter | 248/236 | Frame 0x30 versus 0x28 and saved UV-table base; scalar table aliases or artificial reloads were not introduced. |
| st0b `func_801058E4` | 135 → 99 | FUNCTIONAL; typed actor-tail flags, timers and waypoint state | 1248/1252 | Frame 0x38 versus 0x50, saved registers and repeated post-call loads; inline field views regress the figure. |
| st0b `func_80116728` | 46 → 46 | FUNCTIONAL; unchanged | 772/772 | Typed player view and named pointer forms do not improve the load/sign-extension and call scheduling. No callee arguments or prototypes changed. |
| st0a `func_80110AC4` / st0b `func_801102A4` | 172 → 172 each | FUNCTIONAL; unchanged | 688/668 each | Shared ring-row view/counter probes reach 159 lines at 624 B, farther from the expected extent, so rejected for both copies. |
| st0a `func_80110D60` / st0b `func_80110540` | 175 → 175 each | FUNCTIONAL; unchanged | 712/764 each | Shared ring-row view/counter probes reach 158 lines at 656 B, farther from the expected extent, so rejected for both copies. |
| st0b `func_801048FC` | 276 → 276 | FUNCTIONAL; unchanged | 1968/2076 | Typed-tail attempts regress to 289/324 lines; existing snapshot and full-record semantics retained. |

Further ordinary quad-loop probes (one-based count or a typed entry cursor) give 37/38 lines at 224/228 B and do not beat the retained 36-line form. None is retained. All 11 eligible functions were reached; no eligible function lacks a functest. The exact ring siblings in st17/st19 remain unchanged with the same rejected form. No excluded family was edited.

## Remaining ranking

All entries remain FUNCTIONAL; this is the next retry order after this pass. The trigger's required farm run completed (local job `j422`, farm job `wk06b9z5`, big-box, 8 cores, 1800 seconds, NFS; 131,641 iterations). The worker reached its intended deadline (rc 124); collection exited 0. Its real data declarations and row type were outside the mutated function. A task-scoped launcher supplied the task tag directly, avoiding an unauthorized `servbot current` query in the stock helper.

None of its 11 output candidates is retained. The best permuter score (70) parks constant 5 in a local; other outputs include a parked constant 1, uninitialized pointers, self-assignment, redundant aliases or split comparisons. All outputs were rebuilt through the real unit's -G0 pipeline: 23–32 lines off at 316 B, versus the retained 7 lines at 316 B (permuter scores are not real-unit distances). Merely reversing the z comparison operands without the constant local gives 9 lines and 320/316 B. No device-free match or improvement resulted; the seven-line form and its test remain unchanged.

| Rank | Overlay / function | Lines off | Built/expected B |
|---:|---|---:|---:|
| 1 | st0b `func_80117B14` | 7 | 316/316 |
| 2 | st0b `func_801071D0` | 14 | 196/200 |
| 3 | st0b `func_80114DAC` | 21 | 144/144 |
| 4 | st0b `func_80113324` | 36 | 248/236 |
| 5 | st0b `func_80116728` | 46 | 772/772 |
| 6 | st0b `func_801058E4` | 99 | 1248/1252 |
| 7 | st0a `func_80110AC4` | 172 | 688/668 |
| 8 | st0b `func_801102A4` | 172 | 688/668 |
| 9 | st0a `func_80110D60` | 175 | 712/764 |
| 10 | st0b `func_80110540` | 175 | 712/764 |
| 11 | st0b `func_801048FC` | 276 | 1968/2076 |
