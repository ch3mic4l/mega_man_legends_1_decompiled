# P-S77: earned Uptown victory, sub-city 1 arrival

The New Game chain wins the Uptown boss with its earned Active Buster and ordinary buster, then reaches sub-city 1 by inputs. The sub-city fights and final MainGate entry remain open. No card, flag, equipment, life, position or chapter forge is used on this chain.

## Uptown fight

Decomp's pitched laser recipe is a movement/aim reference, not an earned loadout: it uses Shining Laser with energy32767. Our card has Active Buster slot8, energy32, buster2/1/2/0, Sniper Unit and Power Raiser alpha. The pitched special-weapon test died with the boss still8128. Searches instead combined the available special shots with ordinary buster hunting, aimed movement and dodging, always replaying the entire input prefix from the city-heal card.

The winning candidate `search-14-0-2` has boss life -8 at pass24512 with HP48. The scratch victory detector originally missed this because it required the foe-kind field even after the foe had disappeared. Replaying its exact inputs through the death animation sets flag0x52 at pass24746. No production fix was required. Scene0x42 is skipped by `cd:43+666 START,6`; the player returns to Uptown area3, (0,-1,0), yaw0, HP48. The new `card-earned-ch9-uptown-win` saves live at26900 and replays through26920.

Evidence (gitignored): `build/pc/segroute77/postkill/{records.jsonl,probe.log,script.txt}`, `win.press`, and checksum-valid `build/pc/cards/seg77-uptown-win.mcd`. The manifest preserves the full earned prefix, not a saved fight state.

## Sub-city arrival

`card-earned-ch9-subcity1` Continues the victory card, healing48 to96 through normal Continue behavior. It adapts the read-only movement suffix of decomp's chained sub-city1 route: original CD45..58 become12..25 after the new Continue. The route crosses stage18, the Main Gate front (stage26 areas9..0), stage9 area3, Uptown, and enters stage29 area0. This intermediate Main Gate crossing is not the requested post-subcities entry.

Save13020 follows completed stage installation: stage29 area0, (512,-1,8960), yaw0, HP96, chapter9. An earlier pre-installation scratch save at33430 of the unsplit full route was discarded and is not registered. Evidence: `build/pc/segroute77/subcity-earned.{log,jev}`, `subcity-from-win.jev`, and checksum-valid `build/pc/cards/seg77-subcity-earned.mcd`.

## Entire earned card ancestry

All rows are ordinary live save copies, with no forge; the first starts at New Game. Zenny is game currency (`zenny_raw * 10`). The prior heal-terminal card is a side branch: the victory replay starts from city-heal and includes the terminal inputs itself.

| Card (all copies; forge: none) | Parent | Save pass | Saved stage/area; xyz; yaw | HP/max; chapter/pending; Zenny |
| --- | --- | ---: | --- | --- |
| `card-attack` | `new_game` | 90028 | 5/1; (5634, -1, -1599); 2048 | 30/80; 0/0; 200z |
| `card-attack-unforged-win` | `card-attack` | 38201 | 5/1; (-512, -1, 6400); 2368 | 11/80; 0/0; 450z |
| `card-cityhall-unforged-heal` | `card-attack-unforged-win` | 53683 | 6/0; (544, -769, 1408); 1024 | 80/80; 1/1; 450z |
| `card-road-stage10` | `card-cityhall-unforged-heal` | 30352 | 10/0; (-1903, -1537, 9695); 1280 | 32/80; 1/1; 130z |
| `card-earned-woods-license` | `card-road-stage10` | 47516 | 5/0; (6177, -1, -1503); 2136 | 33/80; 2/2; 130z |
| `card-earned-forest-604-survey` | `card-earned-woods-license` | 6188 | 3/2; (6144, -1, 24576); 2136 | 80/80; 2/2; 130z |
| `card-earned-cardon-arrival-survey` | `card-earned-forest-604-survey` | 25119 | 14/0; (-3179, -418, 2816); 2048 | 42/80; 3/3; 130z |
| `card-earned-cardon-chapter4-survey` | `card-earned-cardon-arrival-survey` | 32635 | 14/0; (656, -481, 2848); 3052 | 46/80; 3/4; 380z |
| `card-lake-earned-takeoff-survey` | `card-earned-cardon-chapter4-survey` | 34003 | 13/0; (-1664, -129, 1376); 3072 | 48/80; 4/4; 380z |
| `card-lake-earned-boat1-won-survey` | `card-lake-earned-takeoff-survey` | 43811 | 13/0; (1800, -129, -40); 0 | 80/80; 5/5; 380z |
| `card-lake-earned-life-ruins-survey` | `card-lake-earned-boat1-won-survey` | 52498 | 20/0; (256, -34, -29440); 2048 | 96/96; 6/6; 100z |
| `card-lake-earned-life-key1-survey` | `card-lake-earned-life-ruins-survey` | 12620 | 20/1; (-5831, -769, -15627); 1084 | 66/96; 6/6; 100z |
| `card-lake-earned-life-key2-survey` | `card-lake-earned-life-key1-survey` | 11790 | 20/2; (-5290, -769, -6416); 1048 | 48/96; 6/6; 100z |
| `card-lake-earned-life-key2-home-survey` | `card-lake-earned-life-key2-survey` | 9400 | 20/1; (1280, -769, -11168); 0 | 96/96; 6/6; 100z |
| `card-lake-earned-life-key3-survey` | `card-lake-earned-life-key2-home-survey` | 11900 | 20/2; (7344, -769, -6392); 3048 | 48/96; 6/6; 100z |
| `card-lake-earned-life-gate-survey` | `card-lake-earned-life-key3-survey` | 24114 | 20/4; (-223, -97, 321); 12 | 96/96; 6/6; 100z |
| `card-lake-earned-life-boss-won-survey` | `card-lake-earned-life-gate-survey` | 15998 | 20/4; (-123, -1, -8376); 2384 | 32/96; 6/6; 100z |
| `card-lake-earned-life-takeoff-survey` | `card-lake-earned-life-boss-won-survey` | 40998 | 27/6; (-64, -1, 192); 2048 | 16/96; 7/7; 100z |
| `card-lake-earned-life-clozer-area5-survey` | `card-lake-earned-life-takeoff-survey` | 26735 | 19/5; (-4864, -769, -1216); 2048 | 96/96; 7/7; 100z |
| `card-lake-earned-life-clozer-area9-survey` | `card-lake-earned-life-clozer-area5-survey` | 8279 | 19/9; (-4352, -1153, -768); 0 | 56/96; 7/7; 850z |
| `card-lake-earned-life-clozer-key535-survey` | `card-lake-earned-life-clozer-area9-survey` | 8868 | 19/8; (-6200, -1, 781); 1048 | 16/96; 7/7; 850z |
| `card-lake-earned-life-clozer-generator-survey` | `card-lake-earned-life-clozer-key535-survey` | 7332 | 19/8; (-41, -1, 833); 3048 | 96/96; 7/7; 850z |
| `card-lake-earned-life-clozer-guidance-flutter-survey` | `card-lake-earned-life-clozer-generator-survey` | 14798 | 19/11; (-424, -1, -192); 2048 | 64/96; 7/7; 850z |
| `card-lake-earned-life-clozer-active-flutter-survey` | `card-lake-earned-life-clozer-guidance-flutter-survey` | 7498 | 19/11; (-64, -1, 192); 2048 | 96/96; 7/7; 850z |
| `card-lake-earned-life-clozer-key534-survey` | `card-lake-earned-life-clozer-active-flutter-survey` | 9802 | 19/5; (5725, -769, -257); 3064 | 96/96; 7/7; 850z |
| `card-lake-earned-life-clozer-roof-survey` | `card-lake-earned-life-clozer-key534-survey` | 6476 | 19/6; (797, -577, -1551); 0 | 96/96; 7/7; 850z |
| `card-lake-earned-life-clozer-boss-survey` | `card-lake-earned-life-clozer-roof-survey` | 11824 | 19/8; (3741, -769, 758); 2968 | 0/96; 7/7; 850z |
| `card-lake-earned-life-clozer-console-survey` | `card-lake-earned-life-clozer-boss-survey` | 9424 | 19/2; (256, -97, 128); 2048 | 4/96; 7/7; 850z |
| `card-lake-earned-life-clozer-air-first-survey` | `card-lake-earned-life-clozer-console-survey` | 23374 | 23/3; (12, -1473, -256); 1024 | 96/96; 7/7; 850z |
| `card-lake-earned-life-clozer-air-win-survey` | `card-lake-earned-life-clozer-air-first-survey` | 26002 | 27/8; (112, -1, 216); 3072 | 67/96; 8/8; 850z |
| `card-lake-earned-life-clozer-city-heal-survey` | `card-lake-earned-life-clozer-air-win-survey` | 20802 | 25/3; (-6144, -1, 8192); 3072 | 96/96; 8/8; 850z |
| `card-earned-ch9-heal-terminal` | `card-lake-earned-life-clozer-city-heal-survey` | 13150 | 26/0; (-1578, -1, 3789); 1944 | 96/96; 8/9; 850z |
| `card-earned-ch9-uptown-win` | `card-lake-earned-life-clozer-city-heal-survey` | 26900 | 25/3; (0, -1, 0); 0 | 48/96; 9/9; 850z |
| `card-earned-ch9-subcity1` | `card-earned-ch9-uptown-win` | 13020 | 29/0; (512, -1, 8960); 0 | 96/96; 9/9; 850z |

## Comparison with decomp MainGate start

The reference is the retained, checksum-valid `MML1-decomp/build/pc/cards/sr72-seg_ch9_chained_stage8_card.mcd`, read only. Our endpoint is earlier in the story; these are measured differences, not equivalent endpoints. The reproducible fact artifact is `build/pc/segroute77/card-comparison.json`; fields follow Save_image_build in `src/main/game_80064060.c`, flags use `story_card.flag_value` (MSB first).

| Fact | Earned sub-city1 | Decomp MainGate reference |
| --- | --- | --- |
| HP/max | 96/96 | 11/96 |
| Chapter/pending | 9/9 | 10/10 |
| Zenny | 850 | 4600 |
| Buster attack/energy/range/rapid | 2/1/2/0 | 7/2/2/1 |
| Equipped part indices | 10/11/0 | 3/6/21 |
| Special slot | 8 Active Buster | 11 Splash Mine |
| Damage-cut byte | 0 | 3 |

Reference-only flags: 0x2b, 0x64, 0x66, 0x67, 0x68, 0x71, 0x463, 0x464, 0x465, 0x502, 0x505, 0x514, 0x526, 0x537, 0x538, 0x539, 0x53a, 0x53b, 0x53c, 0x594, 0x618, 0x7e4.

Earned-only flags: 0x6b, 0x2ec, 0x389, 0x402, 0x405, 0x44b, 0x4c8, 0x509, 0x50a, 0x50d, 0x50f, 0x5db, 0x5de, 0x7e0.

Both saves have flag0x52. The earned card lacks sub-city keys0x537/0x538/0x539 and the reference armor/equipment prerequisites. No reference equipment or progress was transferred.

## Replay comparison and validation

**Correction (m7-segroute99, segroute77 review P2).** The two comparisons first reported here did not compare either new route.
Both windows (pass 1800 and pass 1784) end on the title screen, before the card's Continue (card 1 loads at about pass 4940 on
these files): their last state lines read stage 1, cd 7, chapter 0. The sub-city run also failed: Redux hit its 90 s wall-clock
limit, and the probe's last line was `FAIL MENU frame=5087 pc=0x80011cfc ra=0x80011eb8 reason=emulator paused (CPU exception?)`;
the run ended `reason=run_ended`, not at its end pass. So the earlier "SAME through 1800 / 1784" lines covered boot and title only.

Rerun (m7-segroute99, CPU CD timing, `jev_play.py replay --backend redux --timeout 1500 --compare` against a PC replay of the same
card and file): `pc_play_seg_earned_ch9_subcity1.press` from `card-earned-ch9-uptown-win`'s card is **SAME to pass 6600** (1100 state
lines). Redux loads the PC-written card (stage 25, chapter 9, HP 96 at pass 4938), walks to stage 18 and ends at the end pass with
no pause, so the earlier pause was the 90 s limit stopping Redux on the title, not the card: no card-image compatibility problem.
Evidence: `build/pc/segroute99/redux-subcity1-r2/`.
`pc_play_seg_earned_ch9_uptown_win.press` from `card-lake-earned-life-clozer-city-heal-survey`'s card, to pass 26900
(`--timeout 3000`): Redux loads the card and is **SAME to pass 7044**, then **DIFFERENT from 7050** (stage 18, cd 15): x PC 97
vs Redux 85, z -980 vs -1012, `rand()` count equal (1,748); 3,310 of 4,483 state lines differ after it, and Redux ends at
stage 18 (HP 96) where the PC reaches the win. This is the same first difference, pass, stage and figures as P-S90's
`seg_ch9_clozer_subcity1` row (`docs/playthrough/4-maingate-ending.md`, "Redux"): this file inherits those presses. So the
Uptown win is a PC result, not compared on Redux past pass 7044. Evidence: `build/pc/segroute99/redux-uptown-win-r2/`.
No game C or PC runtime changes.

The unchanged three-file heal-chain continuation (`seg_heal_street2_card` inputs) was replayed from the earned sub-city1 card through pass19300. It correctly loads stage29 at HP96, loses32 HP by6500, reaches HP22 at9000 and dies at9220 (HP-10). It does not earn key0x537 or a street2 card. Evidence: `build/pc/segroute77/street1-correct/{probe.log,pc_game.log}`. Continuing this requires a weaker-loadout combat route or input-earned upgrades; no endpoint forge was substituted.
