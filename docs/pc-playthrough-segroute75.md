# Earned Woods ancestry and chapter-9 arrival (m7-segroute75)

P-S75 replaces lane3's remaining Woods `0x604` survey prerequisite with a
victory and license earned by inputs. The resulting chain reaches the chapter-9
heal terminal and Uptown boss arrival with HP96, 850z, Sniper Unit `0x509` and
Power Raiser alpha `0x50A`, buster 2/1/2/0. The Uptown boss, sub-cities and Main
Gate entry remain unearned. No game C or PC runtime behavior changed.

## Woods and retained history

`card-earned-woods-license` starts from `card-road-stage10`. Its new press file
compacts adjacent pad holds from the successful input sequence without changing
the pad timeline. The following three fight timings are lane6 m7-pcplay46 measurements
from identical inputs and the same start card, not re-measured on this tree. The Woods gauge is exhausted at pass10078 on the earned HP80 road loadout;
the boss is dead at35140, and `0x604` is set at35152. The continuous suffix earns
the license and returns to stage5. Checkpoints are36910, stage10 (-4736,-1,7808),
yaw1024, HP33, chapter1; and47510, stage5 (6177,-1,-1503), yaw2136, HP33,
chapter2. The ordinary saved image is copied at47516; full PC end47518.

Only `card-earned-road-604-survey` is retired. Before retirement its sole loader
was `card-earned-forest-604-survey`; that historical ID now starts from
`card-earned-woods-license`. Its replacement press file earns the same forest
entrance: stage3 area2 (6144,-1,24576), yaw2136, HP80, chapter2. Copy6188;
full PC end6190. No chapter, position, HP, inventory or story flags are forged.

The 25 main-chain descendants after that forest card were all regenerated and
replayed to their existing bounds and endpoints (`build/pc/segroute75/chain2/results.json`).
The all-entry release check also covers the other retained branches. The 32 own
descendant evidence strings and 21 own press headers now identify the earned
Woods ancestry. Foreign recipes, cards, IDs and historical measurements remain.
An ID containing `survey` records its history, not a present forge operation.

The retained historical `card-attack-boss`, road recipe and other branches are
not ancestors of the earned chain below. Nothing belonging to lane6 or decomp
was retired. The prerequisite stagenames1 and segroute73 reviews both approved;
master lacked stagenames1 at task start, so this lane did not merge master.

## Chapter 8 and chapter 9

The chapter-8 input card is
`card-lake-earned-life-clozer-city-heal-survey`: stage25 area3
(-6144,-1,8192), yaw3072, HP96, chapter8, 850z. `0x521` and `0x53D`
remain earned. The buster parts are inventory slots10/11/0, buster2/1/2/0;
Active Buster is available with energy32. P-S71's equipment names were
incorrect: `0x509` is Sniper Unit, `0x50A` is Power Raiser alpha (as in P-S69).

`card-earned-ch9-heal-terminal` adapts decomp's
`config/pc_play_seg_ch9_chained_subcity1.press` read-only. It uses the first791
presses, stopping before the later `cd28+1927 R1` action. At13148 and the full
PC end13152: stage26 area0 (-1578,-1,3789), yaw1944, HP96, chapter8,
pending9, 850z, buster2/1/2/0, parts10/11/0. An ordinary copy at13150
has a valid checksum and earned terminal flag `0x56`. There are no card edits.

`seg-earned-ch9-uptown` starts by ordinary Continue from that card, then
reanchors the later city-walk inputs on pass time. Full PC end13998 is stage25
area0 (-3300,-1,-2460), yaw3072, HP96, chapter9/pending9, 850z, the
same buster and equipment. Selector65 has8128 HP at(-1000,-1,-2460).
This is an arrival checkpoint; no card claims a victory or an unlocked sub-city.
Saving in the live boss encounter and continuing can omit the live boss record;
that is not evidence of a win and no such save is registered.

Decomp's route used buster7/2/2/1, parts `0x502/0x505/0x514`,
quarter-damage armor and a different special weapon. Those prerequisites are
not transferred to this earned HP96 card. The borrowed fight therefore cannot
be accepted merely because its movement suffix is available.

## Full New Game ancestry

The following are saved-image facts from newly generated release-check cards,
not approximate route checkpoints. Each card's checksum was independently
recomputed with `tools/pc/savesum_check.py`; all32 passed. A Continue restores
max HP, so saved HP and the next leg's initial HP can differ. Zenny is shown in
game units (`zenny_raw * 10`). Every ancestry edge is an ordinary game save copy;
the initial card is recorded from New Game. Forge: none throughout.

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

## Validation and open route

All285 release milestones passed on
`f5907518c64104cbe2327f6624f58e717100698a`:
`build/pc/release-check/run-2485xgpn/results.json` records that exact revision.
The first code revision also passed284/284. The final code tree also passed
`make pc-san-test-farm`: 23 programs and12 negative controls, including the
farm function suite (191605750 checks,916 functions,48 jobs). The first
invocation failed on sandbox SSH permissions; the same-tree retry passed.
The four new files have full PC
replays to their declared ends:

| New press file (`config/pc_play_` prefix) | Full PC end | Single Redux comparison |
| --- | ---: | --- |
| `seg_woods_earned_license.press` | 47518 | SAME prefix1793; 448 states |
| `seg_forest_earned_entrance.press` | 6190 | SAME prefix1856; 464 states |
| `seg_earned_ch9_heal_terminal.press` | 13152 | SAME prefix1852; 463 states |
| `seg_earned_ch9_uptown.press` | 13998 | SAME prefix1712; 428 states |

Each Redux comparison reached its90-second limit in the menu prefix. The
comparison result is null, with no observed first difference in that prefix;
none establishes full-route PS1 acceptance. These are the only Redux
comparisons of these new files (`build/pc/segroute75/redux-*/comparison.json`).

The remaining route is P-S75's Uptown fight, then the sub-cities, three keys
and chapter10 Main Gate entry. Merely returning to the Main Gate stairs in
chapter9 does not meet that endpoint. Trial presses and private card copies
remain local under `build/pc/segroute75`; no exploratory fight is registered
as a victory. No PC stop or wrong game behavior was established, so no game
C or PC runtime fix was made.
