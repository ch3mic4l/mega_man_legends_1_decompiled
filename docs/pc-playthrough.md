# How far the PC build plays (m7-pcplay1, 2026-11-11)

A survey toward release 1.0 (the base game on PC: M10 "full playthrough on Linux", M11 Windows). It measures how far
`build/pc/pc_game` gets today, headless, with scripted input, and says what stopped it at each point. The tree is lane6 at
`c7d083b35` (master merged 2026-11-11). Every run's output stays under `build/pc/play/` (pictures, logs and WAVs are local files
and never committed).

**In short.** The PC build plays everything a script has reached so far. That is the title, the menus, New Game, the first
ruin's tutorial, three fights, two local doors and the transfer door into **area 2 of the first ruin (stage 0)**, plus death,
GAME OVER and the return to the title. The longest run is Jev's 483,262 passes (about 1M frames) in area 1, and it has no stop.
Every game function in main and in all 44 overlays is C now (the closure has **0 asm stubs**; only `PCopen`/`PCread`/`PCclose`,
the PC-debug file calls, are library stubs). So a run can no longer end at a `pc_missing_func`; what is left are behaviour bugs, and
none showed on the way. **The furthest point is area 2 of stage 0. What stops the survey there is not a PC bug but a missing route:**
nobody knows the way on (no recording goes further, and Jev never presses CIRCLE, which opens the doors).

**m7-pcplay2 update (2026-11-11, lane6).** P2 is fixed: `--no-audio` installs a null sound sink, so a headless death reaches
GAME OVER and the title (row 13). P1 has a route maker, `tools/pc/doorroute.py` (the door table decoded at run time, the walker
with jumps). It climbs area 2's two platforms (CROSS jumps: Roll says "Huh? A platform? Try jumping up on it...") to the second
door's height and column, (-59, -385, 14543), 1,073 units short of the door's point (-256, -384, 15616). There a wall drawn
with garbage texels closes the corridor (`config/pc_play_area2_barrier.press`; row 10, P5). The first ruin is not left yet.

**m7-p5wall1 update (2026-11-11, lane6).** The wall is the game's own gate, not a PC bug: an energy barrier (an st00 stage
object, an additive lightning texture) that opens when two breakable pillars in area 2's west room are shot down. The route now
shoots them (a `SHOOT` leg in `doorroute.py walk`), the barriers go, and area 2's second door leads to **area 3 of the first ruin**
(`config/pc_play_area3.press`, pass 9782). The black left half of `a2-1.png` is the game's back-face rule, also not a PC bug (P5); m7-pcplay4 showed the same black half on
Redux from the same card (P5).

**m7-pcplay3 update (2026-11-11, lane6).** The route leaves the first ruin and reaches **Kattelox Island**. Area 3's gate is a boss
(the big-actor pool `Pool_class40_records`, kind 2, st00 `func_801076E8`; its life bar is a HUD enemy row): the walker's new `KITE` leg runs from it
when near and fires when far, and it dies with no damage taken (scene event 0x606, pass ~13930). Area 4 (the island top), the takeoff,
stage 2 (the flight) and the landing are scenes; stage 3, the Flutter's landing field, at pass ~22550 (`config/pc_play_kattelox.press`).
Two PC crashes on the way were found and fixed (P7, P8). On Kattelox the route reaches the police-car scene, areas 0, 1 and 2 of stage 3,
the city gate (shut: `config/pc_play_citygate.press`) and stage 12 through the cave door (`config/pc_play_stage12.press`). The city gate
was the game's story gate, not a PC bug: a talk by the Flutter starts a scene that sets story flag 0, and the next area set-up opens the
gate (P1). The route then reaches **the city (stage 4)** at pass 32436 (`config/pc_play_stage4.press`). One new finding on the way:
after the police-car scene the player walks without turning (P11).

**m7-pcplay4 update (2026-11-11, lane6).** Two verdicts now rest on Redux, each from one card continued on both sides (a stage card
with `--save-pos`, or a card saved live by `--save-at`): the black half of `a2-1.png` is on Redux too (P5), and P11 is the game's
controls, not a bug: Redux does not turn either with the route's presses, and both sides turn alike with L1/R1. The walker steers
with the d-pad, which strafes; only L1/R1 turn the player. From the city's market street the route visits a shop (area 4, a clothing
shop) and reaches the **north gate**, which asks for a Citizen's card and stays shut (P12; `config/pc_play_city_northgate.press`).
No PC bug on the way. The walker stalls at a storefront on the way to the fifth shop door (P13).

**m7-pcplay5 update (2026-11-11, lane6).** The walker's stall is fixed (P13): a press that gains nothing along its own direction
counts as wall contact, and the detour backs off, then side-steps, steered in world directions from the current facing. The north
gate's story gate is mapped from the game's own code and text (P12): the junk shop's lady (stage 4 area 1) asks the player to find
her husband in the ruins, and Yes sets story flag 0xE, which opens Kattelox's sub-gate (stage 3 area 2 door 2) to stage 9; the
husband, stage 5 and City Hall (stage 6, flag 2) follow, and flag 2 opens the north gate. The talk sets the same flag on Redux from
one card. The route reaches **stage 9** through the sub-gate (`config/pc_play_subgate.press`) and dies in its maze short of the
husband (P14). No PC bug on the way.

**m7-pcplay6 update (2026-11-11, lane6).** P14 is solved: waypoints from stage 9's floor (the game's own ground probe over the
collision grid) lead through the maze, a FIGHT leg clears the snakes the husband waits on, and his talk sets flag 0xC
(`config/pc_play_husband.press`). The route then follows the story as the game runs it, which is not the order P12 inferred: the
husband is home in the junk shop (flag 0x22), Roll waits at the Flutter in stage 3 (flags 0x45 and 0x46; the walker now walks a
vertical menu), a boy before the north gate asks the player to walk slowly past him (flag 0x20), and the gate opens on flag 0x46
into **stage 5** (`config/pc_play_uptown.press`). From there the route reaches **City Hall (stage 6)**, where an officer bars the
inner door (P15; `config/pc_play_cityhall.press`). No PC bug on the way.

**m7-pcplay7 update (2026-11-11, lane6).** P15 is solved: the officers at City Hall's inner door are the way on, not the door.
Talking to one (st06 `func_8011201C`, the step of a kind 0x24 record with f04 = 3, sets event 0x605 when he is the player's target)
lets area 0's controller start scene 0xD ("he's in a meeting with the mayor"), which opens lock slot 1 and takes the player into the
Mayor's office (area 1), where flag 2 is set (scene 0xB, Amelia and Barrell; `config/pc_play_mayor.press`). Redux shows the same from
one card (the locked-door line, then the talk: the same lock, area and flag changes). The route goes on: Tron up a lamp post in stage 5
with Paprika barking below (her talk sets event 0x640; Paprika's then sets 0x641 and the area controller sets flag 1), back to the
Flutter in stage 3 (scene 8, flag 0x1F) and Roll's talk, whose scene sets flags 6 and 0xB (the card;
`config/pc_play_flutter2.press`). No PC bug on the way.

**m7-pcplay8 update (2026-11-11, lane6).** With Roll's card the route goes back through the sub-gate (now open: stage 3 area 2 door 2)
into **stage 9 area 0**, through area 0's transfer door 1 into **area 1**, and through area 1's local doors 6 and 7 into its west room
(`config/pc_play_sub9west.press`, pass 94432). There the reached part of area 1 ends (P17): door 8 lies on a walkway 384 units above
the room's floor (a jump reaches about 150), and a wall at x 416 closes the corridor east, where door 4 to the sub-gate's inner
stage (stage 14) is. The room's hits take the player to GAME OVER, and Continue from the room's card resumes there
(`config/pc_play_sub9death.press`). The other door to stage 14, stage 12's door 1, is locked in chapters 0 and 1 by stage 12's own
lock table (`config/pc_play_stage12door.press`). Redux shows the same from the same cards (the room's hits, pass for pass, and the
locked door's message). No PC bug on the way; `doorroute.py walk` now takes a preamble with a 1-pass hold (flutter2's `UP,3`).

**m7-pcplay9 update (2026-11-11, lane6).** Every New Game route is re-recorded under `pc_game`'s new default, `--cd-timing cpu`
(m7-cdflip1): the same story path and end places, new passes (the table below; each file's header says how it was made). Redux now
follows the same presses much further: the husband route (3,529 presses, the routes from area 2 to the husband in one script) matches
Redux sample for sample to pass 28,250, and its position first differs at 32,950 in the city; under `--cd-timing off` it was 1,700, the
first fight. With Roll's card (story flag 6 set, 0x2C clear) the north gate leads to **stage 5 area 1**, not area 0: st04's area set-up
writes 1 to `D_8010AABB`, the gate door's destination area (st09's `D_8011D67B` does the same for stage 9 area 2's door to stage 5). There
Bonne's attack on the city starts: a scene, then MISSION START and the first Servbot robot (row 33, `config/pc_play_attack.press`). The
route arrives with hp 14 and dies. From a card made on arrival the fight starts at full life, and Redux plays it identically: hp 80 to 30
at the same passes (`config/pc_play_attack_card.press`). P17 is resolved; the mission is P18. One PC problem: without `--no-audio`, the
GAME OVER of that death never ends (P19, proposed task).

| press file | earlier file, `--cd-timing off` (pass: end) | re-recorded, default `cpu` (pass: end) | Redux, first differing pass, off / cpu |
|---|---|---|---|
| area2 | 3904: stage 0 area 2 (-256, -1, 6272), hp 70 | 4060: the same place, hp 80 | 750 (rand calls; position 1,700) / none to its end |
| area2_barrier | 6564: (-59, -385, 14543), hp 70 | 6720: the same, hp 80 | as area2 / none to its end |
| area3 | 9944: area 3 (-256, -385, -1632), hp 70 | 10100: the same, hp 80 | as area2 / none to its end |
| kattelox | 26918: stage 3 (-4575, -1, 1423) | 26660: (-4564, -1, 1403) | as area2 / none to its end |
| citygate | 32025: stage 3 area 2 (6177, -1, 24671) | 32510: the same | as area2 / 27,750 (20 units; 11 of 650 samples in position, rand calls from 27,850, cd never); the same end on Redux |
| stage12 | 29776: stage 12 (-6912, -1, 8576) | 29745: the same | as area2 / 26,950 (3-4 units; 5 of 594 samples, rand calls and cd never); the same end on Redux |
| stage4 | 34258: stage 4 (-3584, -1, 8704) | 34485: the same | as area2 / 28,300 (one text byte; position 32,950) |
| city_northgate | 36538: (-3576, -1, 2977) | 36795: (-3595, -1, 2977) | as area2 / as stage4 |
| subgate | 42975: stage 9 (17152, -769, 4992) | 43220: the same | as area2 / as stage4 |
| husband | 47224: (22626, -577, 7563), hp 72 | 47715: the same, hp 30 | as area2 / as stage4 (Redux ends in stage 4) |
| uptown | 71297: stage 5 (5654, -1, -1408), hp 72 | 72130: the same, hp 30 | off: over Redux's press limit (about 4,200) / cpu, inside mayor's run (m7-pcplay10, 6,051 presses fit the env cap): as husband, txt from 28,300, position from 32,950, stage from 40,700 |
| cityhall | 75956: stage 6 (514, -769, 2655), hp 56 | 78325: (468, -769, 2655), hp 14 | off: over the limit / cpu: as uptown (mayor's run) |
| mayor | 79321: stage 6 area 1 (0, -1, -140), hp 56 | 81690: the same, hp 14 | off: over the limit / cpu: as uptown; at 81,700 Redux is still in stage 3 (2917, -1, 21697), hp 80: the later routes are crossed from a card instead (flutter2 to sub9death) |
| flutter2 | 90857: stage 3 area 2 (6274, -1, 20746), hp 56 | 93220: the same, hp 14 (flags, chapter and locks equal, gdb) | off: over the limit / cpu, card at mayor pass 81660 (pcplay10): 6,700 (the city-hall exit arrival 6 units apart, up to 177 units to 7,825; rand calls one apart at 6,950, 7,150 and 7,350, PC first, the same in all three card runs), equal again from the stage 5 load (7,850) to 17,500: the same end |
| sub9west | 94437: stage 9 area 1 (-4270, -1153, 4673) | 96800: the same | off: over the limit / cpu, the same card (sub9death script): as flutter2, then equal to 20,225 in stage 9 area 1 (the route's end, 96,800, is pass 20,244 there) |
| stage12door | 97957: stage 12 (3086, -1, 5199) | 100320: the same | off: over the limit / cpu, the same card: as flutter2, then equal to 24,500: the same end, stage 12 (3086, -1, 5199) |
| sub9death | GAME OVER 97031, stage 9 again 99050 | GAME OVER 98021, stage 9 again 100145 (card from sub9west at 96794) | off: over the limit / cpu, the same card: the room fight differs from 20,250 (17 units; rand calls from 20,925): hp 20 PC, 40 Redux at 25,000; no death from the card (Continue refills life) |
| death | hp 0 near 2190, GAME OVER | hp 0 at 2323, GAME OVER at 2749, the title at 6759 | cpu, the script itself: hp 0, GAME OVER, the attract and the title equal; rand calls differ in 4 of 360 samples, all in the attract (PC first: 4,900 21571 vs 21570, 4,950 21596 vs 21595, 5,150 21647 vs 21644, 5,250 21722 vs 21719) |
| attack (new) | - | 99390: stage 5 area 1 (1016, -1, 7587), hp 14 | over the limit |
| attack_card (new) | - | 17000 from its card: (568, -1, 5175), hp 30 | none: all 485 samples (4,900-17,000) equal |
| attack_robot1 (new, m7-pcplay11) | - | 11400 from the attack card: (2272, -1, 8446), hp 53; the 1856 robot down at 11232 | 9,949 (z 35 units: a 3-vblank pass on Redux delays a press release by a pass; x and rand calls equal), then 60 of 261 samples differ (P20) |

The card scripts still work on cards from the re-recorded routes: `config/pc_play_savepoint.press` and `config/pc_play_savepoint_load.press`
write files 2 and 3 (`savesum_check.py`: 3 saves, 0 bad). `config/pc_r5_bgm.press` (rows 1-6, the front end) is unchanged: its 17 main-state
steps come at the same CD reads under both timings. `make release-check` on the re-recorded files: 71 of 83 milestones
pass with `--cd-timing cpu`, 68 with the tool's default (`off`). The 12 that fail under cpu are `config/release_milestones.yaml` facts and frame
bounds cited at the earlier passes (area 2's checkpoints, the barrier, the pillars, the boss, the death, the support card and its two
dependants, the north gate's x 3 units out); they need re-citing before the tool's default follows `pc_game`'s.

**m7-pcplay10 update (2026-11-11, lane6).** `config/release_milestones.yaml` is re-cited under `--cd-timing cpu` (each changed
check's evidence from a dense state log of its route) and cpu is `release_check.py`'s default: `make release-check` passes 83 of 83.
P19 is resolved: the sequencer ticks only with a sound sink, and a window whose audio device cannot open had none; it now runs on the
null output (`src/pc/sdl/audio.c`). Redux crossings under cpu: the stage 0 death to the title equal; the mayor route as husband (from
32,950); flutter2, sub9west and stage12door from a card at the mayor route's end, each the same end place on both. P18 has its spawn
list; the mission itself is still open.

**m7-pcplay11 update (2026-11-11, lane6).** The mission's robots are found: three records of the pool `D_8009F108` (selector 0x1C,
life 768, 896 and 1856), with no HUD life bar, so `pc_game --jev-foe-sel 0x1C` now names them on the state line and the walker hunts
them. From the attack card the 1856 one is shot down (`config/pc_play_attack_robot1.press`, pass 11232); the other two drive loops and
are not beaten yet (P18). Redux plays that file identically to pass 9948, then the player is pushed 35 units differently (P20). Found
on the way: on the current tree the routes after uptown no longer replay their recorded ends (P21). `make release-check`: 83 of 83;
no milestone is added for the robot, as its card cannot be made from New Game until P21 is fixed (`pc_play_attack_robot1.press` warns).

**m7-pcplay12 update (2026-11-11, lane6).** P20 is traced: not a push but a pass of CPU time. Redux's pass 9,947 takes 3 vblanks
(the PC's 2), so the release of DOWN at 9,948 reaches the game a pass later there and the player side-steps once more (P20 above;
no game-code fix). Every lane6 New Game route now has a release milestone (`route-*` in `config/release_milestones.yaml`): subgate,
husband and uptown at their ends, the six after uptown (cityhall, mayor, flutter2, sub9west, stage12door, attack) at uptown's end,
since on this tree they leave their recordings at pass 72,539 (P21). `release_check.py` now parses its scripts with pc_game's 1-pass
minimum hold (the routes after flutter2 carry an `UP,3`). `make release-check`: 92 of 92 (83 of 83 before), 9 route warnings (18
before): the card routes sub9death, attack_card and attack_robot1, swfix's death_continue and lane1's five Main Gate segments. The
re-record of P21 waits for m7-inphase6 on master (the freeze); it was not there at this task's step 3.

**m7-pcplay13 update (2026-11-11, lane6).** All three robots of the uptown attack are down on the PC, from the attack card (not
forged): after the 1856 robot (11232), robot 0 (768) at pass 22254 and robot 1 (896) at 27498, hp 24 left
(`config/pc_play_attack_robots.press`). The keys were R2, which turns the player to the robot, the buster's reach of about 1,700
units, and a shot on every walker step (the new KITE key `rapid`): the HUD's three skull rows lose their bars one by one and are
empty after robot 1. **The mission's end is not reached:** nothing changes for 9,000 passes after robot 1 (no message, no flag of
the state line, no area change), standing still or back at the scene's point (1016, 7587); the robots' drivers (pool selector 0,
life 96) can be shot too, and the two pool records of selector 0x32 (life 192, `func_80107CEC` makes two at every area set-up)
roam on. P18 stays open at the end condition. Redux, the same card and file (25-pass samples from 4,900): equal to 9,925, first different at 9,950 (z 8720 PC, 8755 Redux), P20's 35 units in the first robot's presses (CPU time, not traced); 708 of 909 samples differ after it and Redux's player dies. The pcplay12 review fix gives the six routes after uptown a check at
their current (stalled) end pass. P21 (the re-record) is still skipped: m7-inphase6 was not on master at this task's step 2;
it landed after (`5785c71dd`, the timing freeze), so every route here, `config/pc_play_attack_robots.press` too, is re-recorded once with P21.

**m7-pcplay14 update (2026-11-11, lane6).** P21 is done: on the tree with m7-inphase6 (`5785c71dd`, the cd-timing freeze, merged
at `2e222d40d`) every lane6 route is re-recorded with its header's recipe (`build/pc/play/p14/`, `--cd-timing cpu`) and reaches
its documented end place: husband (47451, hp 62; now `--step 5`: step 6 takes extra hits), uptown (68355; home1's leg 16 r 110),
cityhall (72879, the officer's door), mayor (76500, area 1; a walk with two CIRCLE legs replaces the hand presses), flutter2
(87950; the old presses after back1 moved 5270 passes earlier), sub9west (91526), stage12door (95048) and attack (94100, hp 30).
The cards come from these routes now (`card-sub9west` saves sub9west at 91524, `card-attack` saves attack at 90028, both
release-check generators), and the card routes replay from them unchanged: attack_card to (568, 5175), attack_robot1 (robot down
by 11251), attack_robots (robots 0 and 1 by 22251 and 27501), and sub9death (Continue at 95851, hp 80). P18's end condition is
found: robot 1 drops an item when it goes down, and touching it sets flag 0x611; the attack's controller then runs its next scene and the
next fight (`config/pc_play_attack_item.press`, P18). `make release-check`: 109 of 110 (was 94 of 103), the one FAIL lane1's
`seg_lake_waves`. Redux, the same card (`card-attack`) and `config/pc_play_attack_item.press` (25-pass samples from 4,900, `build/pc/play/p14/rxitem/rx/probe.log` against `pc.jev`): equal to 9,925, first different at 9,950 (z 8720 PC, 8755 Redux), P20's 35 units in the first robot's presses (CPU time); 875 of 1,077 samples differ after it, and at 31,800 Redux's player is at (1016, 7587) with hp 80 and a message open.

**m7-pcplay15 update (2026-11-12, lane6).** The uptown attack is won on the PC, from a forged card: the boss after the item
(st05's fixed record 0x800C3580, life 4096, spawned only by scene 6's handler `func_80101C24`) goes down at 12164, its handler 11
(`Stg_step_downtown_spark_sequence`) sets 0x660, the attack's controller sets 0x59 and starts scene 7 (the player walked to (-512, -1, 6400) by 12446),
and its state 5 clears the attack's lock flags 0x7E1, 0x7E4, 0x7E6, 0x7E8 at 13740 (gdb). The New Game loadout can't win it (P18):
new card `card-attack-boss` (story_card.py `--equipment uptown` plus the item route's flags) and `config/pc_play_attack_boss.press`
(release-check `route-attack_boss`, end 14000). Redux, the same card and file: all 325 samples (25-pass, 4,900-13,000) equal. After the
mission the area's door 3 leads into City Hall (stage 6 area 2) at 13990, where a Tron scene plays at 16174 (flag 0x38F); not yet a
route (P18's proposed task). `make release-check`: 111 of 112, the one FAIL lane1's `seg_lake_waves`.

**m7-gotitle1 update (2026-11-11, swfix).** After GAME OVER the title is the game's own and equal on Redux: the attract demo, then
the "PRESS START BUTTON" title for 900 passes, then the opening intro. Stage 1 / window 0x14 (milestone 1's "title", and the title
sanroute1 pressed START on) is the intro; START skips it back to the title. `config/pc_play_death_continue.press` dies and continues
from a card on both backends ("Continue after GAME OVER" below).

## Stage names (verified 2026-11)

The [31-unit verification table](stages.md#verified-by-playthrough-2026-11)
compares the original user marks with live PC reads of the game's save-location
text, with a milestone, pass and area for each unit. The save table indexes only
stage: it does not name individual rooms. In the current stage-name list use
**South Cardon** for 12 (`st0c`), **Boat Shop** for 13 (`st0d`), **Cardon Ruins**
for 14 (`st0e`), **Yass Plateau** for 16 (`st10`), **Main Gate** for 18 (`st12`),
**Clozer Ruins** for 19 (`st13`), **Lake Ruins** for 20 (`st14`) and **Sub-City**
for 29 (`st1d`). Stages 10 and 17 both have the save label **Clozer Woods**;
stages 18 and 26 both say **Main Gate**. The museum entry (28 / area 1) says
**Uptown**, a district label that leaves its museum identity intact.

The unnamed 7 is the attract demo, 11 is **Lake Jyun**, and 15 is **City Hall**
(the City Hall return room). Stages 21/22/23/24/30 are the epilogue / Flutter flight /
air battle / Flutter takeoff / ending; their save labels remain placeholders.
These labels clarify the stage names; historical route IDs (including
`route-uptown`, which reaches Downtown) and end places are unchanged. The table
also discloses inherited card forges: input entry after a join is not proof of
earning the join's prerequisites.

## Milestones

| # | milestone | reached | evidence (under `build/pc/play/`) | problem | suggested fix task |
|---|---|---|---|---|---|
| 1 | boot, intro, title ("PRESS START BUTTON") | Y | R5 route (`r5.log`): stage 1 / window 0x14 at pass 143; `r5-title.png` | none | none |
| 2 | title menu, Options screen, cancel back | Y | R5 route, `cd:9+600 CROSS`; `r5-menu.png`, `r5-options.png` (Turn / Free Look / Sound / Map / Lock-On) | none | none |
| 3 | New Game, then the first ruin (stage 0, window 0x13) | Y | `r5.log`: window 0x13 at pass 4350, player at (2822, -4833), hp 80; `r5-stage.png` (corridor, HUD, map) | none | none |
| 4 | the first tutorial window and its "read again?" question | Y | `walker-walk3.log` passes 781-1351 (CROSS pages, RIGHT then CROSS on the question) | none | none |
| 5 | pause screen (START) and back | Y | R5 `cd:14+5700 START`, `cd:15+300 START`; `r5-pause.png` (Normal Items ... Close, LIFE, ZENNY 0, TIME) | none | none |
| 6 | soft reset (SELECT+START held), attract demo, title, a second New Game | Y | `r5.log`: stage 7 / window 0x1A (attract) at pass 12106, title at 14721, stage 0 again at 18689 (cd 27); 40,000 passes, all 17 presses down | none | none |
| 7 | the first fights (R2 lock-on, SQUARE buster) | Y | `walker-walk3.log`, legs 2, 5, 6, 17, 19, 21, 22; hp 80 -> 70, the route goes on | no per-enemy field; the release check reads the kills' zenny drops instead (`first-fights`: zenny_raw 0 at pass 1400, 20 by 1670 on `config/pc_play_area2.press`, m7-relcover1) | none |
| 8 | the two local doors of area 1 (CIRCLE at the door) | Y | `walker-walk3.log`: through z -9472 after CIRCLE at (-376, -9505), through z -8448 after CIRCLE at (-239, -8513) | none | none |
| 9 | the transfer door, area 1 -> area 2 | Y | `config/pc_play_area2.press` replayed (`verify.jev`): gmode 2 and z 6272 at pass 3900, cd 36, area 2 at pass 4350 | none | none |
| 10 | area 2 explored | Y | pcplay1: `walker-ex1..4.log` (4 seeds of random legs). pcplay2: `doorroute.py walk` climbs the platforms at z 8704 and 11776 to the barrier at (-59, -385, 14543), pass 6560 (`config/pc_play_area2_barrier.press`). m7-p5wall1: west along the corridor and up to (-6078, -577, 12417), two `SHOOT` legs (40 R2 + SQUARE shots each) at the breakable pillars (-5888, 12032) and (-5888, 13056) set events 0x609 and 0x608 (gdb on the replay: both set, pool slots 1-6 freed), back east, the second door at pass 9680, area 3 at pass 9782 (`config/pc_play_area3.press`, replayed: all 1,116 presses, end (-256, -385, -1632), hp 70; `open-9600.png` shows the player past z 14592). m7-pcplay3: areas 3 and 4 of stage 0 are row 11's | none: the wall was the game's barrier (P5) | none |
| 11 | leaving the first ruin (the stage change), then Kattelox Island | Y (to the city, stage 4) | m7-pcplay3, `build/pc/play/p3/`: area 3's boss killed by a `KITE` leg (near 1300, turn 900; `seg1/walker.log`: hp 70 throughout, `foe=0` at pass 13922, scene event 0x606, which st00 `func_80102058` reads to send the player to area 4); area 4 (the island top with the four markers, `a4-15390.png`), the takeoff, stage 2 (the flight scene) from pass 17902 and stage 3 at (-4584, -1, 1431) at pass 22552, its landing talk answered (`w4-sheet.png`, 12 pictures from pass 15600 to 26400). Replayed: `config/pc_play_kattelox.press` (1,888 presses, all down; end (-4575, -1, 1423), hp 80, pass 26500). On Kattelox: the police-car scene south of the landing field (pass 26598, flags 0x4 and 0x605; `pt-sheet.png`, "What's going on?"), area 1's walk-in door 1 to area 2 (pass 28158), the sub-gate door (area 2 door 2, to stage 9; the shopkeeper's talk, `lk-sheet.png`), the city gate (area 2 door 1, to stage 4; the officer: "This gate's malfunctioning", `lk4-sheet.png`; `config/pc_play_citygate.press`, replayed: end (6177, -1, 24671) at pass 32031), and stage 12 through area 0's cave door (pass 27966; `config/pc_play_stage12.press`, replayed: end (-6912, -1, 8576), `s12-sheet.png`). Through the story gate: CIRCLE at the kind-0x25 actor by the Flutter (pass ~27400), scene 2 (story flag 0; `v-s4-28400.png`), area 2, the city gate open, **stage 4 (the city's market street) at (-3584, -1, 8704) at pass 32436** (`config/pc_play_stage4.press`, 2,495 presses, replayed: end (-3584, -1, 8704) at pass 34250, `v-s4.png`) | the doors of stage 3 to stage 9, the Flutter's (area 1 door 2) and stage 12's second door stay shut by lock flags; the city gate was shut by 0x7E1 until story flag 0 (P1, solved). Two crashes on the way, fixed (P7, P8). The player's facing frozen after the police-car scene (P11: the walker presses no L1/R1, game behaviour on Redux too, m7-pcplay4) | none |
| 12 | long play | Y | Jev loop `0058-jev` (`/home/chris/MML1-jev/build/pc/jev/loop/0058-jev/script.txt`, 80,176 presses) replayed on this tree (`jev58.jev`): 483,262 passes, end state equal to the recorded one (x -161, z -9407, hp 80), 880 s | stays in area 1 | none |
| 13 | death, GAME OVER, back to the title | Y | `die-wav.log` (`--audio-wav`): hp 0 at pass ~2190 standing in the first fight, main state 9, `seq 0/0 playing` at 2765, state 9 step 6 at 2797, attract (stage 7) at 3829, title at 6453. pcplay2: `die2-null.log` (`--no-audio`, the null sink) and `die2-wav.log` (`--audio-wav`, same tree): the same state trace (attract at 3829, title at 6453), Jev state logs equal line for line (182 lines every 50 passes, `rand_calls` included), the same audio counters (13,338,005 frames over 18,147 vblanks). With neither flag the run still stays in state 9 (`die2-none.log`, gmode 9 at pass 9001) | none (P2 fixed by m7-pcplay2) | none |
| 14 | Continue from a memory card | Y | `stages/sN.log`: the six Continue presses load the card made by `--save-at` and its stage | none | none |
| 15 | every stage overlay loads and runs (forged cards, stages 0-30) | partly | `sweep/all.txt` (`tools/pc/ssweep.sh N`, 20,000 frames): 31 of 31 run to the frame bound, no stop. `stages/sN.log` + `--trace-state`: each loads its own window (0x13 + N); `sheet-b.png` (pass 19,000 of each). Stage 31 aborts (`pc_ps1_fn: R4: 0x00030054`): past the game's stage table, a forged-card artifact | the forged card keeps stage 0's start position, so in most stages the player falls in a void (arms up, black screen); stage 3 places the player itself (forest), stage 6 shows a room with NPCs. This proves the overlays run, not that the stages play | P3 |
| 16 | the game's own save (in-game save point) | Y (from a stage card; PC = Redux) | m7-pcsave1, `build/pc/sp/` (the route itself still does not reach it, P1): the save point is the **support car** (st03 kind 0x11 = `func_80110BEC`, spawn type 0x60 selector 0x11; `Stg_facing_check` sets `D_800C1B91` = 1 when the player has selected it and faces it, main state 3 then runs state 5, the SUPPORT overlay: "Talk to Data", "Save", `Card_screen_step(1)`, the card screens). The car spawns only where Game_work +0x78..+0x7A says (out, stage, area: `func_8002EA50`), which story events in stages 5/6/15 set and Roll's "Support Car" answer 0 moves to stage 3, area 1; a route card made before them has 0, 255, 255, so `pc_game --save-car 3,1` parks it in the forged save (the game's own field). Card: `config/pc_play_citygate.press` saved at pass 26560 as stage 3, entry 1, at (-3306, -1, 1664), angle 1024; `config/pc_play_savepoint.press` saves file 2 through the menu, `config/pc_play_savepoint_load.press` Continues from file 2 and saves file 3. **Bytes:** PC and Redux cards after the first save and after the second differ only in the 112 seal bytes of the saved block (`Save_image_seal`'s six `rand()` seed words and their sums); every packer field, the header/icon, the other blocks and the directory frames are equal; both seals are valid (`savesum_check.py`). The seeds are the same `rand()` sequence from 0x00AFB97F, one call apart (first save: PC call 7925, Redux 7926; second: PC 5816, Redux 5815): P16 (the known CD-lag family, m7-pcrand1). **Load:** Continue from file 2 on both, RAM at cd:11+1000 and cd:11+1380: the 33 saved regions (7,179 B: stage/area, Game_work's saved fields, position, angle, `Sce_flag`, `Stage_choice_words`, `Map_visit_words`, the player's saved bytes) equal. **File 3 against file 2** (PC; the same on Redux): the [N] and time text of the header, the time digits `D_80097FD4`, the play-time counter `Game_play_frames` (GW +0x0C), GW +0x62 (3, 4, 5 in files 1..3), the player's bytes +0x171 and +0x44E (0 -> 1: story flag 0x1A is clear in file 1 and set in file 2, in the session that visited the SUPPORT screen (its writer not traced), so Continue's st03 `Stg_entry_setup` entry 1 sets +0x44E = 1 and the stage step copies +0x173 to +0x171), the seals; nothing else. **Player mode** (master 21b01aac1, `--play --headless`, scratch XDG): the save lands in `$XDG_DATA_HOME/mml-pc/card1.mcd` (byte-equal to this run's PC card), and a restart Continues from it at (-3104, -1, 1664) and saves file 3 byte-equal too | P1 (route), P16 (the CD-lag family) | none (P16 closed by m7-pcrand1: it waits on the open CD timing-model decision) |
| 17 | pictures against Redux on the play path | partly | title/menu/options/stage/pause pictures look right by eye. m7-p5wall1: area 2's arrival picture (`a2-1.png`, pcplay1's walker turned back to the entry door) has its left half drawn by map back faces in the original's fixed colour 0x2C010101 (P5), and Redux shows the same black half from a card at that pose (m7-pcplay4: 0.35 % of pixels differ, none in the black area); the barrier picture is the game's energy barrier (P5) | Redux does not follow a closed-loop walk script (it ends at (-306, -12255) in area 1, `redux-walk3/`), because the PC's one-pass CD-finish lag shifts `rand()` (`docs/emulator.md`, m7-jevdiv); a card at the pose (stage card + `--save-pos`) is the way to a same-moment Redux picture past the first fight; the barrier picture rests on the code | P4 |
| 18 | sound | Y (by ear) | user check 2026-11-10 (`docs/pc-port.md`, "Listening list"): menu SE, stage score, XA door scene, game-over jingle sound good | reverb not yet measured against Redux | none here (D9 tasks) |
| 19 | the city (stage 4) toward the next story point | partly (the north gate) | m7-pcplay4, `build/pc/play/p4/`: from the market street's arrival (-3584, 8704), area 0 door 5 (CIRCLE, angle 3072) into area 4 (a clothing shop, `shop-a4.png`) at pass 32910 and back out at pass 34692; north to area 0 door 1 (the north gate, (-3584, 2880)): CIRCLE gives the card reader's "Please insert Citizen's card" (`s5-msg2.png`, pass 35154) and the gate stays shut. `config/pc_play_city_northgate.press` (2,672 presses, replayed: all down, end (-3576, -1, 2977) in stage 4, hp 80, pass 36540) | the north gate is a story gate (P12); the walker stalls at a storefront short of door 6 (P13) | P12, P13 |
| 20 | the junk shop's request and the sub-gate (stage 9) | partly (stage 9's entry) | m7-pcplay5, `build/pc/play/p5/`: from the north gate (`config/pc_play_city_northgate.press`), area 0 door 2 (CIRCLE, angle 1024) into area 1 (the junk shop, `shop-37480.png`) at pass 36726; by the counter (-30, 330) a CIRCLE facing angle 1024 (the lady stands on the player's -x side) starts her talk at pass 37500, and its question is answered Yes (`"sel": 0`); out through area 1 door 0 (pass 39912), area 0 door 0 to stage 3 (pass 40404) and stage 3 area 2 door 2 (the sub-gate, lock slot 2) into **stage 9 at (17152, -769, 4992)** at pass 41532 (`junk2/walker.log`). `config/pc_play_subgate.press` (3,032 presses, replayed: all down, end (17152, -769, 4992) in stage 9, hp 80, pass 42956; gdb at pass 42960: `Sce_flag` bytes 0-2 = 98 26 02, flag 0xE set, 0x24 at the north gate). The talk from one card on both sides (`p5junk.mcd`, a live save in the shop at pass 37000; `talk.press`): the same end pose (4, -1, 297, angle 1440), `Sce_flag` 98 26 00 00 and lock byte 0x40 on the PC (gdb, pass 9300) and on Redux (`rxtalk/watch.txt`, pass 9700) | stage 9's area 0 is a maze with Reaverbots: the walker, steering straight at the husband, meets its walls and dies (game over at pass ~47500, `husband/walker.log`, `h9-*.png`; P14) | P14 |
| 21 | stage 9's maze to the husband (P14) | Y | m7-pcplay6, `build/pc/play/p6/`: a height map of area 0 from the game's ground probe `Map_ground_height` (gdb at pass 43000, 64-unit steps, `map9b.json`) gives waypoints (17152, 4300), (19264, 4300), (19264, 8384), (20800, 8384), down the ramp to (20800, 10432), (22848, 10432), north to (22848, 8400); a FIGHT leg (n 300) kills the snakes (kind 0x19) in the rectangle st09 `func_801080B8` checks before he talks (else "Hurry! Get that snake thing!"); from (22794, 7540) a CIRCLE facing 0 starts his talk: "I'm going home!", flag 0xC (`Sce_flag` byte 1 0x26 to 0x2E), hp 80 to 72 (`hus4/walker.log`). `config/pc_play_husband.press` (3,507 presses, replayed: all down, end (22626, -577, 7563) in stage 9, hp 72, pass 47211) | none | none |
| 22 | back to the junk shop: the husband at home | Y | `home1/walker.log`: area 0 door 0 (CIRCLE from (17152, 5040)) to stage 3 at pass 48056, stage 3 area 2 door 1 to stage 4 at pass 49400, the shop door at pass 53774; his talk (msg 1, passes 54536-55778; `home-55200.png`: "it doesn't run anymore, but y...") sets flag 0x22 (`Sce_flag` byte 4 = 0x28 at pass 57290; flag 0x24 too) | none (an r 48 point in front of the shop door oscillated for 3,000 passes before the door took; a door transferred only from within about 100 units of its point (a CIRCLE from 104 to 360 units did nothing), so stand points sit there) | none |
| 23 | Roll at the Flutter (stage 3 area 2) | Y | `car1/walker.log`: with flags 0xC and 0x22, st03's controller `func_80100BF8` places Roll (`D_80116754`: (5870, -1, 19954)); a CIRCLE from (5963, 19872) starts her talk at pass 59012 (flag 0x45 by pass 61400), then the Flutter's room (main state 5): a Yes / No answered No, and her menu (Talk / About Special Weapons / About Item Development / About the Support Car / Leave) Leave (`c-61500.png`); flag 0x46 is set by pass 65570 (`Sce_flag` byte 8 = 06); back in stage 3 at (5879, -1, 20122), pass 65582 | the walker pressed RIGHT forever in her vertical menu: fixed (a list RIGHT does not move is walked with DOWN / UP, `tests/test_doorroute.py`) | none |
| 24 | the north gate into stage 5 | Y | `gate1/walker.log`: back to stage 4 (pass 66596); at z 3584 below the gate a boy stops the player: "Read instructions again?", "You can move slowly by pressing the O button" (`gc-70550.png`); st04 `func_80100594` (state 10 on flag 0x46) sets 0x60F when the player crosses z 3584 walking slowly (the player's f09 = 1), else 0x610 and the talk repeats. A FIGHT leg pressing UP + CIRCLE crosses it (passes 68168-68312); door 1 (CIRCLE facing 0) takes the player to **stage 5 (5632, -1536)** at pass 68918; Tron and the Servbots' scene plays (`s5-69300.png`); flags then 9C 2E 00 20 B0 (0x5, 0x20 set). `config/pc_play_uptown.press` (5,379 presses, replayed: all down, end (5654, -1, -1408) in stage 5, hp 72, pass 71291) | none | none |
| 25 | City Hall (stage 6) | Y | `hall1/walker.log`: stage 5's east street south, then west (`map5.json`) to area 0 door 3 (1024, 9408): stage 6 at (512, -1, -9728), pass 72173 (hp 72 to 56 in the street); `hall2/walker.log`: the stairs on the x 2560 side (ground probe: -1 at z -3200 to -769 at z 0, `map6.json`) and north to area 0 door 1 (512, -768, 2800): "Officer: Sorry--no unauthorized entry allowed!" (`h-b.png`). The east wing's door 3 does not transfer from (7902, -2823); the two people on the ground floor do not talk (`hall3`, `hall4`). `config/pc_play_cityhall.press` (5,657 presses, replayed: all down, end (514, -769, 2655) in stage 6, hp 56, pass 75961) | the inner door is guarded: P15, solved (row 26: the officers, not the door) | none |
| 26 | past City Hall's officer: the Mayor (flag 2) | Y | m7-pcplay7, `build/pc/play/p7/`: from the inner door (`config/pc_play_cityhall.press`, pass 75953), DOWN 8 and RIGHT 5 to (706, -769, 2367) beside the east officer (726, -769, 2222), R1 37 to yaw 4, CIRCLE: "he's in a meeting with the mayor--please wait one minute." (`o3-1100.png`); scene 0xD moves the player to (600, 2100), then into area 1 at (0, -140) (pass 76900); scene 0xB (Amelia and Barrell, `o4-8000.png`); in control at pass 79250 (`o4-11100.png`). gdb (`mayor.log`): stage 6 area 1, flags BC 2E 00 20 B0 (flag 2 set), event 0x605 set, lock byte 0x44. Redux, the same card (`p7hall.mcd`, pass 75950) and presses (`hall.press`, `off4.press`): the locked-door line at cd:12+700 as on the PC (`rx/redux-cd_12_700.png`); after the talk the lock byte 0x44 -> 0x04 (pass 6550), area 0 -> 1 (6650), flag 2 (6750), the same text timings (`rxoff/watch.txt`, `rxoff/probe.log`). `config/pc_play_mayor.press` (5,715 presses, replayed: all down, end (0, -1, -140) in stage 6, pass 79311) | none | none |
| 27 | Tron and Paprika in stage 5 (flag 1) | Y | `out1`, `back1/walker.log`: area 1 door 0 to stage 15 area 2 (pass 80182), its door 0 to stage 6 area 0 (80720), down the stairs, door 2 to stage 5 (82034); with flag 2 st05 `func_80106CCC` spawns Tron's talk point (kind 9, (1836, 5215)) and Paprika (kind 0x2A, (2028, 5215)) (`func_801016F0`; `s5b.png`: Tron up the lamp post, the dog below). Paprika alone: "grrrr!!" (`d5-84300.png`, f08 = 3). UP 4, RIGHT 16 to (1800, 5056), R1 37 to yaw 2052, CIRCLE: Tron, "What are you staring at!?" (`t1-83260.png`; ST05_00's text, which ends with `9A 40 06`: event 0x640); RIGHT 10, UP 4, L1 23 to (2153, 5182) yaw 1008, CIRCLE: Paprika with 0x640 takes the f08 = 4 chain (`St05_step_paprika_idle`), the scene (`t2-84000.png`, `t2-85300.png`) sets 0x641 and the controller flag 1; in control at pass 85380. gdb (`s5c.log`): flags FC 2E 00 20 B0, lock byte 0x34 | none | none |
| 28 | back to the Flutter: scene 8 (flag 0x1F) | Y | `roll1/walker.log`: stage 5 door 0 (slot 1) to stage 4 (86534), stage 4 door 0 to stage 3 area 2 (87986); st03 `func_80100BF8` with flags 1 and 2 starts scene 8 (scene state 3): the Bonnes (`r-88200.png`: "Servbot: Aye-aye, Miss Tron! Up and away!"), messages to pass 88400; a second gauge on the right of the HUD afterwards (`r-88600.png`). gdb (`s3a.log`): flags FC 2E 01 20 B0 (0x1F set). Same on Redux from one card (`p7tron.mcd`, saved at pass 85400 on `config/pc_play_flutter2.press`; presses shifted by -79700, `tronc.press`): the plain grey frame behind the Servbot line at pass 8500 (= 88200) and the HUD with the second gauge at 8900, at the same cd on both (`tc-8500.png`, `tc-8900.png` vs `rxt/redux-pass_8500.png`, `rxt/redux-pass_8900.png`): the game's own frames, not a PC fault | none | none |
| 29 | Roll's talk: the card (flags 6 and 0xB) | Y | `card1/walker.log` to (5902, 20487), then UP 3 to (5909, 20391) north of Roll (kind 5, (5921, 20278)) and CIRCLE: st03 `func_8010ACFC` sets event 0x604, the controller (state 2) starts scene 8 with scene state 4: Roll ("I've never seen ones like that before...", `c2-89300.png`), the sub-gate (`c2-89900.png`); in control at pass 90520 facing the sub-gate (`c2-90850.png`). gdb (`s3b.log`): flags FE 3E 01 20 B0 (6 and 0xB set). `config/pc_play_flutter2.press` (6,421 presses, replayed: all down, end (6274, -1, 20746) in stage 3, pass 90850) | none | none |
| 30 | the sub-gate to stage 9 area 1's west room | Y | m7-pcplay8, `build/pc/play/p8/`: from the card's end (`config/pc_play_flutter2.press`, pass 90850), `w1/walker.log`: stage 3 area 2 door 2 (CIRCLE, slot 2, open since entry 14 of st03 `D_801152EC`) to stage 9 area 0 (pass 91372), area 0 door 1 (a transfer) to area 1 at (-768, -1153, 7040) (92968); `w3/walker.log`: local doors 6 and 7 (CIRCLE, angle 1024) west to the west room, (-4270, -1153, 4673) at pass 94432 (`w3-94430.png`). Area 1's floor from the game's ground probe (`Map_ground_height` called by gdb over the collision grid, `map9a1.json`). Redux, the same card (`p8west.mcd`, saved at pass 94430) and the six Continue presses (`westc.press`): stage 9 at cd 12 on both, the room's hits at the same times (hp 80 -> 60 at pass 5240 on Redux, by the PC's 5250 sample; then 44, 28, 12 and 0 at 5858 on Redux, by the PC's 5875 sample; knocked to (-4404, 5264) on both), then hp 0 and standing to the end of both runs (Redux pass 8000, PC 13000; `rxw/probe.log`, `cwb.jev`). Life 0 is not out: the game's own rule (PL_WORK life is negative when out), on Redux too. `config/pc_play_sub9west.press` (6,652 presses, replayed: all down, end (-4270, -1153, 4673) in stage 9, pass 94432) | the way on (P17) | P17 |
| 31 | death in stage 9, GAME OVER, Continue | Y | `w4/walker.log` (the walker under door 8, P17): hits take hp from 56 to 0 (pass 96640) and to -20 (97031: main state 9, GAME OVER), the attract (stage 7, cd 307) at 98429; then the six Continue presses relative to the attract's CD read (cd:307+400 START, ...) with card 1 = `p8west.mcd`: stage 9 area 1 at pass 99050, the room's hits again (hp 60 at 99300). The same path with and without the card inserted (death at 97031 in both, `go2.log`, `go4.log`). `config/pc_play_sub9death.press` (7,170 presses, replayed with `--card1 p8west.mcd --card1-scratch`: state 9 at 97031, stage 9 at 99050, end (-4129, -1153, 4753), pass 100000). Redux, the same card (`p8west.mcd`) and presses (`dead2.press`: the six Continue presses, w4's presses from pass 96600 to 97200 as cd:12+(P-96600+800), then the six again at cd:16, the first CD read after GAME OVER, as cd:307 in the route; pcplay8 review fix): hp 0 at pass 5875 on both, -20 at 6225 on Redux and by the PC's 6250 sample, main state 9 (GAME OVER) by 6275 on both (PC 6257), cd 16 at 6725 on both, stage 9 again at 8250 (gmode 3, cd 18, by 8400 on both) and the room's hits again (hp 60 at 8525 on both); of 221 samples (25-pass steps, 5000-10500) stage, hp, gmode and cd differ in 3: the load's one-pass CD lag (5100) and two hits a sample apart (5675, 6225; `build/pc/play/p9/d2.jev` against `p9/rxd/probe.log`). **The timings above are historical** (the m7-pcplay8 walker route and its older attract transition). **Current replay** (`route-sub9death`, from `card-sub9west`, m7-relcover1; release check `build/pc/release-check/run-2hte659j/route-sub9death.jev`): hp 0 by pass 93000, main state 9 from 93722, step 6 at 94100, stage 0 under that state at 94576, stage 9 on Continue (main state 1) at 95696, in control (gmode 3) at 95846 | none | none |
| 32 | stage 12's door 1 to stage 14 (the sub-gate's other way) | N (locked, the game's rule) | `w8/walker.log`: stage 3 area 2 door 0 (walk-in) to area 1 (pass 91222), area 1 south and east (ground-probe maps `map3a2.json`, `map3a1.json`, `map3a0.json`) to area 0, area 0 south along x -1728 to the cave door (CIRCLE) and stage 12 (93352); `w9/walker.log`: across stage 12 (`map12.json`) to door 1 (3072, 0, 5264), slot 2, at pass ~96630: CIRCLE shows the door's message, no transfer. st0c `func_80100DE8` (the area set-up) writes lock slots 1 and 2 (`D_8010CB98`) from `D_8010CBA0[chapter]`: chapters 0 and 1 lock slot 2, chapter 2 opens it; chapter 3's area-0 step `func_80101000` opens both on flag 0x30. Redux, the same card (`p8st12.mcd`, pass 97935) and presses (`st12c.press`: the six, then cd:11+300 CIRCLE, three CROSS, CIRCLE): the message at pass 5354, closed at 5714, again at 6002 (`rx12/probe.log`); the PC's 25-pass samples 5375, 5725, 6025 (`c12b.jev`). `config/pc_play_stage12door.press` (7,002 presses, replayed: end (3086, -1, 5199) in stage 12, pass 97954) | the chapter (P17) | P17 |
| 33 | the uptown attack: stage 5 area 1, its scene, MISSION START, the robots, the item, the boss and the mission's end | Y (by inputs since m7-pcplay29, `route-attack_unforged`; the forged `card-attack-boss` and `route-attack_boss` retired in m7-pcplay47) | m7-pcplay9, `build/pc/play/p9/`: `rt1/walker.log`, from the card's end (`config/pc_play_flutter2.press`, pass 93220) on gate1's legs: stage 3 area 2 door 1 to the city (93388), north through the north gate (area 0 door 1, CIRCLE) to **stage 5 area 1** at (5632, -1, -1536) (95104; `area=1`). With flag 6 set and 0x2C clear st04's area set-up (`src/ovl/st04/area_spawns_and_near_actors.c`) writes 1 to `D_8010AABB`, area 0 door 1's destination area (the door records are 24 bytes from `0x8010AA9C`: +7 of door 1); st09's `D_8011D67B` is +7 of stage 9 area 2's door 0 (to stage 5), so both ways in lead to area 1. The scene (messages from 95302) walks the player to (1016, -1, 7587); MISSION START and "Each of the three servbot's robots is unique" (`build/pc/frames/vblank199300.png` of `rt1pic.log`); the first robot's hits take the route's hp 14 to -5 and GAME OVER (main state 9 at 99631). `config/pc_play_attack.press` (7,132 presses, replayed: end (1016, -1, 7587), hp 14, pass 99390). Card `p9att.mcd` from it at pass 95298 (after the load); `config/pc_play_attack_card.press` (395 presses: the six Continue presses, then `att5/walker.log`, one WAIT leg with the walker's FIGHT rule): stage 5 area 1 at 5124 with hp 80, the scene again, a blue Servbot tank (`vblank20100.png`), hp 80 to 30 by 9850, then no enemy in view and no hits to 17000, at (568, -1, 5175). Redux, the same card and presses (`rx/rxatt/probe.log` against `rx/pcatt.jev`): all 485 samples (25-pass steps, 4,900-17,000) equal in stage, position, hp, gmode, cd and rand calls. m7-pcplay11, `build/pc/play/p11/`: the robots are pool `D_8009F108` records of selector 0x1C (`--jev-foe-sel 0x1C`); `k6/walker.log` (one KITE leg, `await`, `far` 350, from the card): the 1856 robot parks at (2458, -1, 8647) and is shot down from (2235, 8752), `fn` 3 to 2 at pass 11232, hp 37; `config/pc_play_attack_robot1.press` (715 presses, replayed to 11400: (2272, -1, 8446), hp 53 after the wreck's life). Redux, the same card and file (`rx/rx-r1/probe.log` against `rx/pc-r1/probe.log`, 25-pass steps from 4,900): equal to 9,925; per pass (`rx/rx-b1` against `rx/pc-b1`) equal to 9,948, at 9,949 z 8731 PC vs 8766 Redux (P20). m7-pcplay13, `build/pc/play/p13/`: robot 0 down at 22254 from (2900, 3100) and robot 1 at 27498 from (-1000, 5200), hp 24, with KITE `ambush` + `rapid` (`config/pc_play_attack_robots.press`, 1,319 presses, replayed: (-966, -1, 5087), hp 24 at 27600); nothing follows in 9,000 passes. Redux, the same card and file: first different at 9,950 (P20) m7-pcplay14, `build/pc/play/p14/`: the attack route re-recorded (94100, hp 30), card `card-attack` from it at 90028; robot 1's item touched at 27709 (flag 0x611), message 0x28 and 0x620 at 27777, scene 6, the area again at 31765 waiting for 0x660 with a new foe (`config/pc_play_attack_item.press`, 1,404 presses, replayed: (1024, -1, 7136), hp 24 at 31800). Redux, the same card and file: first different at 9,950 (P20). m7-pcplay15, `build/pc/play/p15/`: from card `card-attack-boss` (card-attack's save forged with the item route's flags and loadout `uptown`), `config/pc_play_attack_boss.press` (345 presses: the six Continue presses, then `win/walker.log`, one KITE leg, `await`, near 1600, strafe RIGHT): scene 6 at 5150, the boss 4096 at 10934, down (-44) at 12164, flags 0x660 and 0x59, scene 7, the lock flags cleared at 13740; end 14000 at (-512, -1, 6400), hp 31 (release-check `route-attack_boss`). Redux, the same card and file (`rxboss/rx/probe.log` against `rxboss/pc.jev`): all 325 samples (25-pass, 4,900-13,000) equal in stage, window, position, yaw, hp, gmode, mode, message, cd and rand calls (Redux's probe has no area or flag columns). | the boss with the New Game loadout (P18); GAME OVER without `--no-audio` (P19); a press a pass late after a long Redux pass (P20, CPU time) | P18, P19, P20 |
| 34 | City Hall's seven raid robots, HUD boss and Mayor scene; chapter 0 to pending 1 | Y (earned attack-win copy; P-S52) | `config/pc_play_cityhall_raid.press`, `route-cityhall_raid`: Continue from `card-attack-unforged-win`, HP80/basic buster24/mines24; seven records down27166 HP60, HUD boss down30422 HP44, Mayor scene complete38006 area4 (-78,-1,-81), yaw4032, HP44, chapter0/pending1. One partial Redux comparison; full PS1 acceptance remains open. [P-S52](pc-playthrough-segroute52.md). |
| 35 | support-car Energy Charge, then Yass east door to road stage17 | Y (earned attack-win copy; P-S52) | `config/pc_play_car_heal_yass.press`, `route-car_heal_yass`: full earned City Hall prefix, SUPPORT42844 HP36, Energy Charge HP80 by44992, Leave53682; buffered floor route and grounded CIRCLE transfer56328 stage17 (768,-513,11136), yaw0, HP70, chapter1/1. Independent PC replay passes; Redux remains partial. [P-S52](pc-playthrough-segroute52.md). |
| 36 | road stage17 to stage10 west side and boss intro endpoint | Y (earned attack-win copy; P-S52) | `config/pc_play_road_stage10.press`, `route-road_stage10`: earned Yass prefix, west road door and north/west scene approach; endpoint59070 stage10 (-3328,-1,6656), yaw12, HP50, msg0, chapter1/1. No Woods boss win. P-S53 adds an earned shop detour: Power Raiser beta and Turbo Charger beta bought/equipped by inputs, buster32/maxHP80/mines24, then Data heal, Yass and the road save. Both Woods phase-one files now start from its ordinary `card-road-stage10`: buster gauge0 at10078 HP64, mine gauge0 at7606 HP34. `card-road-stage10-604-recipe` and `card-woods-boss-604` were retired in m7-pcplay47 ("Retiring card-attack-boss" below). [P-S53](pc-playthrough-segroute53.md). |
| 37 | out of the woods boss's pit to City Hall area 4: the Mayor, flag 0x52B and chapter 1 -> 2 | Y (since m7-pcplay46 after the boss won by inputs on the earned road card, presses shifted +28216; before, from row 36's forged card) | `config/pc_play_woods_exit_license.press` (release-check `route-woods_exit_license`, P22). Current (m7-pcplay46): from the earned `card-road-stage10`, route-woods_after_boss's presses (the boss won by inputs), then m7-pcplay27's presses after 8490 shifted by +28216: out of the pit by four ledge climbs on its east stairs (top (-3424, -1537, 9248) by 37528); at x -1999 or more st0a `func_801143F8` sends the game to the Bonnes' scene (stage 7 area 5) and then City Hall area 4 (stage 6) with no road or Yass walk; 0x52B at 41625, the chapter increment and 0x39A at 43016 (the CROSS closing the Mayor's dialogue); end 43716, pending chapter 2. Historical (m7-pcplay27, from the forged `card-woods-boss-604`): top at 9310, 0x52B at 13409, 0x39A at 14800, end 15500 ("Out of the woods pit" below). |
| 38 | chapter 2 by inputs: City Hall to the Forest entrance, then lane3's Forest leg to pending chapter 3 on the chained card | Y (since m7-pcplay47 on the earned chain; since m7-pcplay49 the Life Gauge bought by inputs and the rest of the uptown loadout forged at the save; before, from row 36's forged card) | Current (m7-pcplay49): `config/pc_play_forest_entrance.press` from the earned `card-road-stage10`: row 37's presses to 43716, then the plaza, Downtown (45702), Downtown chest 5 (item 0x55E, 46326), the Market and the Junk Shop (0x55E sold, +1,280z; the Life Gauge bought at 49112, 500z: maximum and HP 96), the Market's north gate and the Forest entrance (50352), yaw 2136 at (6144, -1, 24576), hp 96; card saved at 50684, then `equipment: uptown_nolife` forged onto it (parts 0x502, 0x505, 0x514, the third slot, the damage cut 3/4; no flag); every entry below it passes ("Retiring card-attack-boss" below). Loadout sources (m7-pcplay48 review P1, decoded in m7-pcplay49; "Where the game gives the loadout" below): the Life Gauge 0x523, shop Item entry 3, 500z at maximum 80; parts 0x505 / 0x502, shop Parts entries 5 / 2 at 3,400z / 9,600z, offered only once the Refractor 0x528 is owned (`func_8001DA8C`), so not on this chain; part 0x514 and the third slot 0x526, Roll's development records 15 (0x571..0x573) and 14 (0x570) (`Support_develop_items`, `Support_develop_recipes`; `STFF_FD.MSG` entries 0x37 / 0x36), not sold first (0x570 in the Lake sub-gate's chest 0x57, 0x571 a trade at the kids' base in stage 16, 0x572 a hole in stage 9, 0x573 a stage-8 gift: m7-pcplay50); the damage cut 0x53A / 0x53B / 0x53C, shop Item entries 0x1A..0x1C at 9,500z / 36,000z / 120,000z, offered in turn from story flag 0x51 (`Moji_cmd_B8_answer_list_build`, prices `D_8008FD3C`). Failed loadout subsets do not establish that the whole loadout is needed. Historical: m7-pcplay28 (release-check `card-forest-entrance`, P22): row 37's presses, then City Hall area 4 door 0, the plaza's door 2, Downtown's door 0 and the Market's north gate (arrival 18968, stage 3 area 2, (6144, -1, 24576)); chapter 2 current from the plaza's install at 16364; L1 turns to lane3's yaw 2136; card saved at 19300. Release-check `forest-chained-chapter3`: lane3's unchanged `config/pc_play_seg_forest_chapter3.press` on that card ends at its own endpoint (stage 3 area 0, (-2850, -1, -21279), yaw 2085, pending chapter 3 at 8388), HP 96; same-card Redux equal on every pass from 8494 (first difference 5091, the prefix) ("Chapter 2 to the Forest" below) |
| 19 | play with keyboard in a window | Y (old build) | the user played `pc_game --window` to the second door of area 1 on 2026-10-18 (`docs/emulator.md`, "The user's route on both backends") | not repeated on this tree (needs the user) | none |

### Release checklist coverage (m7-relcover1, 2026-11-17)

`docs/building-from-your-disc.md`, "Release checklist", item 4 names these categories for `make release-check`. The entries of
`config/release_milestones.yaml` that prove each (all by inputs from New Game unless a card is named; facts are exact, positions +/-16).
**covered** = an entry checks the outcome; **weak** = reached but the outcome not checked. Before m7-relcover1: fights, reset, attract and
death in stage 9 were weak; after it all are covered (pinned in `tests/test_release_check.py`, `test_release_checklist_categories_are_checked_not_only_reached`).

| category | entries | what is checked | before -> after |
|---|---|---|---|
| menus | `boot-title`, `menu-options-cancel` | title window 20; title kind 4 (menu) -> 6 (Options) -> 4 (cancel back) | covered |
| New Game | `first-ruin` | stage 0, window 19, area 1, hp 80, the start point | covered |
| tutorial | `tutorial-question` | message and "read again?" question up (msg, ask), answer selected, closed, then area 2 | covered |
| fights | `first-fights`, `pillars-area3`, `boss-kattelox`, the city routes | lock and fire; **zenny_raw 0 -> 20 from the first fight's kills (pass 1400 -> 1700), kept to area 2**; pillars broken (flags 0x608/0x609); the ruin boss down (flag 0x606) | weak -> covered |
| doors | `two-local-doors`, `transfer-area2` | z through each local door; transfer: gmode 2 at z 6272, then area 2 | covered |
| pause | `pause-return` | gmode 4 and hp 80 under the pause screen (pass 10500); after the return (10800) gmode 3, hp 80 and the position in a ±16 box around (2822, -1, -4833). The position is checked only after the return: no check compares it with the point before the pause | covered |
| reset | `reset-attract-second-game` | **stage 0, gmode 3, hp 80 at pass 10800 before the SELECT+START chord (11000); life 0 under gmode 4 at 11500 (from 11155)** | weak -> covered |
| attract | `reset-attract-second-game`, `death-gameover-title` | stage 7, window 26 at 12110; **its areas move on: 2 at pass 13000, 4 at 13500**; the title (stage 1, window 20) after it | weak -> covered |
| second New Game | `reset-attract-second-game` | the first ruin's start again at pass 40000 (stage 0, window 19, area 1, hp 80, the start point) | covered |
| Kattelox / city routes | `boss-kattelox`, `town-arrival` (m7-relcover2: `config/pc_play_town.press`, the town card's route, stage 3 area 1 under `--cd-timing off`), `citygate-locked`, `cave-stage12`, `story-gate-stage4`, `city-shop-northgate`, `route-subgate` ... `route-stage12door` (rows 20-32), the rows 33-38 routes and cards | each endpoint (the entry's last check) checks stage, hp and position, and window (all but `card-road-stage10`); area, story flags and chapter only as follows. **None of the three:** `cave-stage12`. **Area only:** `boss-kattelox` (its flag 0x606 at pass 14200, not at the end), `city-shop-northgate`, `route-subgate`, `route-husband`, `route-uptown`, `route-cityhall`, `route-mayor`, `route-flutter2`, `route-sub9west`, `route-stage12door`, `route-attack`, `card-sub9west`, `card-attack`, `route-sub9death`, `route-attack_card`, `route-attack_robot1`, `route-attack_robots`, `route-attack_item`, `route-attack_unforged`, `card-attack-unforged-win`, `card-cityhall-unforged-heal`. **Area and flags:** `citygate-locked` (0x4, 0x605, 0x7E1), `story-gate-stage4` (0x0), `route-woods_after_boss` and `card-woods-boss-won` (0x604), `card-earned-road-604-survey` (0x7E1 = 0). **Area and chapter / pending chapter:** `route-cityhall_raid`, `route-car_heal_yass`, `route-woods_exit_license`, `card-forest-entrance`, `forest-chained-chapter3`, `attack-unforged-win-continue`, `cityhall-unforged-seven`, `cityhall-unforged-heal`, `card-earned-woods-license`, `card-earned-forest-604-survey`. **Area, a flag and chapter:** `route-road_stage10`, `route-woods_boss_gauge`, `route-woods_boss_mines` (0x7E1 = 1), `card-road-stage10` (0x7E1 = 0). Generated-card overrides in this chain: `card-forest-entrance` sets `equipment: uptown_nolife`, `card-earned-road-604-survey` sets flag 0x604 (`set_flags: [1540]`); the other city cards are plain copies or plain generated saves | covered |
| death | `death-gameover-title`; `route-sub9death`; `death-continue-title` (m7-relcover2) | hp 0, main state 9 step 6, the attract, the title; **stage 9: hp 0 at pass 93000, main state 9 step 6 at 94100**; Continue on the title after the attract (`config/pc_play_death_continue.press` from `stage00-live-card`, the New Game save at 8000 with no override; m7-relcover2fix re-rooted it from the forged `stage00-card`, whose `stage: 0` only rewrote the live stage 0): GAME OVER step 6 at 2800, the attract at 4600, title 5 at 6500, the card's stage 0 (area 1, hp 80, the point) at 8000 | covered (stage 9: weak -> covered) |
| generated save / Continue | `stage00-card` -> `stage00-continue`; `stage00-live-card` -> `death-continue-title`; `support-card` -> `support-save2` -> `support-continue-save3`; `card-sub9west` -> `route-sub9death` | the generated card's Continue loads window 19 and stage 0; the game's own save at the support car (flag 0x1A, the point) and its Continue; Continue after the stage 9 GAME OVER: stage 9 area 1 hp 80 at the card's point. **The starting cards are generated with overrides:** `stage00-card` sets `stage: 0`; `support-card` sets `entry: 1`, `pos: -3306,-1,1664,1024` and `car: 3,1`, so `support-save2` and `support-continue-save3` (the game's own saves, card files 2 and 3) start from that overridden card; `card-sub9west` and `stage00-live-card` have none | covered |

**Press files no entry replays (m7-relcover2).** relcover1's farm release check warned for 36 `config/pc_play_*.press` files. Two a
tool or a doc still plays have entries now (`town-arrival`, `death-continue-title`). The other 34 are history: 33 superseded (a newer
entry replays the same leg, mostly the heal chain after m7-segroute55's retired forge and the walked Clozer chain after m7-pcplay44/45)
and 1 orphan (`pc_play_seg_clozer_return_forest.press`, a survey that never reached the launch). Each is a row of
`config/release_retained.yaml` (class, covering entry, last use, reason); `release_check.py` does not warn for a listed file and rejects a
row whose file is missing, replayed by an entry or without a reason. These cross-checks belong to the release manifest itself (its
farm copy says `canonical: true`); another `--config` loads with no press-file census (m7-relcover2fix). Deleting them is the user's decision; a new press file without an
entry still warns.

## Problems, the most blocking first

The numbered entries retain the original investigations. See the [1.0 status table](playthrough/README.md#10-release-status)
for the current release criteria.

1. **P1, solved by m7-pcplay3 as far as the city (stage 4) (was: no route past area 2 of the first ruin, then the story gate on Kattelox).** *pcplay2:* option 2 is done (`tools/pc/doorroute.py`) and stops at
   the barrier of P5; option 3 (the user's recording) would show whether the game opens it and how. Everything after area 2 is unmeasured. Without a route
   to the stage change, the rest of the game (Kattelox, the other ruins, the save points, the bosses) can't be surveyed. Jev
   played 480k passes and never left area 1, because its options have no CIRCLE: the doors open with CIRCLE when the player
   stands against them (this survey's walker opened all three). Fix tasks, any of them:
   - (S) give `jev_agent` a "use / open" option (CIRCLE) and let the free deciders press it at a wall. The explore walker
     shows the cost: four seeds found the way back to area 1 but not the second door.
   - (M) a door-table route maker: decode stage 0's `Stg_ent` lists (`D_8011AC40[area]`, the entry format in
     `docs/emulator.md`, "Where an exit is") into waypoints with each door's angle, and feed them to the walker. Facts only,
     nothing from the disc committed.
   - (M, the user's) record the first ruin end to end with `jev_play.py record --backend pc --window`, the way the 2026-10-18
     route was made. A recording on the PC replays exactly on the PC.
   *m7-pcplay3, the story gate:* the route reached Kattelox (row 11). Stage 3's doors are locked by scene flags: a door with
   `flags & 0x1F` = n does not open while flag 0x7E0 + n is set (`func_800519E4`; CIRCLE then posts the door's message h4, the
   officer's and the shopkeeper's talk). st03 `func_801007B4` (each area's set-up) writes the flags of lock slots 3, 4, 8, 2, 1
   (`D_801152E4`) from the 8-byte entry of the chapter byte `D_800C1B62` (0 here) of `D_801152EC`, then, in chapter 0, from entry 14,
   13 or 12 when story flag 2, 0xE or 0 is set. Entry 0 locks slots 4 (area 0's door to stage 9), 8 (area 1's door into the Flutter), 2 (area 2's
   sub-gate door to stage 9, and stage 12's door 1) and 1 (the city gate, and stage 12's door 0), and opens 3 (the cave door to
   stage 12); entry 12 opens 1 too, entries 13 and 14 open 1 and 2. Found with a gdb watchpoint on the flag byte
   (`ps1ram[0xBE474]`: three writes, all from that call at the landing). The police-car scene sets flags 0x4 and 0x605, not 0;
   Flag 0 is set by st03 `func_8010263C` (scene handler 2 of `St03_dispatch_f04_handlers`, states 11 and 12), and that scene is started by area 1's
   controller `func_80100990` (`D_80114F34[1]`): after the police-car scene (flag 4) it waits in state 2 for scene flag 0x604 and then
   sets `SCENE_STATE_BYTE` = 2. Flag 0x604 is set by the state handler `func_8010D7C4` (`D_80117110[5]`) of the kind-0x25 actor that
   stands at (-2816, 1280) by the Flutter (area 1's spawn entry 1, `D_80116578`; record 1 of `D_8011CB30`, its byte 9 = 5) when the
   player's bound object (`PL_WORK.f184`, set by `Actor_seek_target`: CIRCLE held, the nearest live actor within 0xD0) is that
   record. **Solved:** after the officer's talk (`talk4-27300.png`, "I'm glad to see you're all al..."; no 0x604) and four misses
   standing beside the actors, the route stands at (-2816, 1400) between record 1 and record 3 and presses CIRCLE: the player faces
   -z there (P11), at record 1. Scene 2 places the player at (-2924, 1164) at pass 27918 and at (-2601, 1108) at its end; area 2's
   set-up then applies entry 12, and the city gate's CIRCLE leads to stage 4 at pass 32436 (`config/pc_play_stage4.press`).
   The next step (M) is the city: stage 4's doors, the Junk Shop and the first sub-gate (row 12 on).
2. **P2, fixed by m7-pcplay2: headless GAME OVER needs a sound sink (size S).** `--no-audio` runs (every Jev and sweep run) hang in main state 9 after
   a death. A null sink that ticks the sound clock (the follow-up named in `docs/pc-port.md`, "Game-over jingle") makes deaths
   and their continues testable without a 1 GB WAV.
3. **P3, closed for stage coverage by m7-stagecover3 (`7ba4aa381`): unmodified release routes cover all 31 overlays.**
   The [stage census](#p3-play-coverage-by-stage) records live input in 24 gameplay stages (23 on the ending chain, plus stage 28 in
   [`museum-open-earned`](../config/pc_play_museum_open_earned.press)) and seven scripted scenes. The earlier forged-stage sweep
   measured overlay loading.
4. **P4, open for CD-sensitive moments and the release-tag frame run; the gate already covers sampled playthrough scenes.**
   The [merged gate](../config/pc_frame_moments.yaml) records 28 matches (m7-framecover1, `402ef39aa`). Lane4 recorded 61 matches at
   `d900db855` and 74 at `8936e8bc9` (m7-framecover2/3), including takeoff and ending shots. The added ending shots start from an
   earned chapter-11 save. The uninterrupted Main Gate trial split during the fight at pass 17558, before the ending. Lane4
   m7-reduxchain1 is measuring replay by leg and lane6 m7-cdphase1 owns the Clozer CD-finish phase gap.
   *Original investigation:* A closed-loop script made on the PC diverges on Redux
   (the CD-finish lag of `docs/pc-port/boot-rung-ram-comparison.md`, "Boot-rung RAM comparison", Timing). Either remove the lag, or make the moments on
   Redux first (a route recorded on Redux, as the user's was) and add them to `config/pc_frame_moments.yaml`. *m7-p5wall1:* area 2's
   black left half (`a2-1.png`) is explained from the code (P5). *m7-pcplay4:* a card at the pose (`--save-stage`,
   `--save-entry`, `--save-pos`) continued on both sides gives same-moment pictures without a route: `a2-1.png`'s black half is on
   Redux too (P5). *m7-gpunear1:* a card saved on the PC route itself works the same way past the first fight: one saved in area 4
   (`config/pc_play_kattelox.press`, `--save-at pass:15600`) continues into the island top, the takeoff and the flight with no
   input, and both P9 flight moments (`cd:15+3537`, `cd:15+3587`) are RGB-identical on the PC and Redux (`docs/pc-p9.md`). They
   cannot join `config/pc_frame_moments.yaml` yet: the list has no card (the PC runs a scratch card, Redux a blank one). Proposed
   (S-M): a per-moment `card:` key naming a committed press file and `--save-at` moment, from which `make pc-frame` makes the card
   on the PC (deterministic, about 15 s) and hands the same bytes to both sides; then the flight pair and p9pics1's boss moment
   (`cd:11+422`, now RGB-identical too) can join. *m7-cardframe1:* done. `config/pc_frame_moments.yaml` has a `cards:` section and a
   per-moment `card:` key (`docs/commands.md`, `make pc-frame`; `tools/pc/frame_card.py` makes and caches the cards). Two cards,
   `ruin-boss` (`config/pc_frame_newgame.press`, forged at pass 8000) and `island-top` (`config/pc_play_kattelox.press`, pass 15600),
   both under `--cd-timing off` and byte-identical to p9pics1's and gpunear1's, give three gate moments: `boss-dark-left`
   (`cd:11+422`), `flight-brown` (`cd:15+3537`) and `flight-cockpit` (`cd:15+3587`), all MATCH (16 moments, 16 match). The tree and
   scene-2 moments are not in the gate yet: their town card came from an uncommitted 2,110-press route (`docs/pc-p9.md`).
   *m7-cardframe2:* the route is `config/pc_play_town.press` (CD-relative; its card is made under `off`), the walk to the tree
   `config/pc_frame_tree.press` (a card's `run_press_file`): `tree-green` (`cd:11+1774`) MATCH, 17 moments, 17 match. Scene 2
   stayed out: under `cpu` the PC's player jumped one pass after Redux's at pass 6020 (input phase; `docs/pc-p9.md`).
   *m7-inphase6:* `VSync(1)` charges its Redux-measured 65 cycles; scene 2's card `town-scene2` (the `town` bytes) walks
   `config/pc_frame_scene2.press`: `scene2-flutter` (`cd:24+19`) MATCH, 18 moments, 18 match.
   *m7-framecover1:* 28 moments, 28 match, from nine cards and the plain New Game boot. Five earned saves add ten pictures after
   Continue under `cpu`. The Cardon chapter 4 underground save point uses `cd:11+120` and `cd:11+181`. Apple Market with the
   Machine Buster earned, the Sub-city 1 arrival, the Main Gate entry and its inner door each use `cd:12+120` and `cd:12+181`.
   Each new `cards:` entry names its earned recipe in `config/release_milestones.yaml`. The card generator replays the committed
   inputs and save passes from New Game through the named save. Three Clozer saves still show a one-pass CD timing difference
   that changes the display buffer at both sampled moments (P9).
   *m7-framecover2:* 61 moments, 61 match, from 19 card runs and the plain New Game boot. The Clozer area 5 wall at `pass:5901`
   and generator at `pass:5700` agree more than 600 game loops after CD finish 12. Equal pass numbers align the display buffer.
   The first air battle adds three frames of the camera pulling away from the Flutter. Earned Sub-City street saves cover the
   animated skyline and Buster shots, and Uptown covers the street approach and the boss scene's transitions. The Machine
   Buster route from the earned Main Gate door save adds the arena intro,
   the boss encounter, the blue shockwave in combat and the Game Over screen. The gate compares display state and every RGB
   pixel. P9 records the alternate Clozer samples and the pixel differences in the Uptown and Main Gate boss shots.
   *m7-framecover3:* 74 moments, 74 match, from 21 card runs and the plain New Game boot. The earned Clozer Console save
   adds the Flutter lifting beside the tower, turning and climbing, then the encounter in the air. An unmodified chapter 11
   save at `pass:54590` after the earned Machine Buster win adds the ending camera and rolling credits. Both sides replay the
   same inputs from each save. P9 records the individual passes and the route divergence on the uninterrupted ending trial.
5. **P5, solved by m7-p5wall1: the barrier in area 2 is the game's gate.** The "garbage texel" wall at z 14592 is drawn by
   the placed-model pool `Pool_classE0_records` (32 slots of 0x50 B; `Actor_draw_pool_50` -> `Model_draw_placed` -> `func_8002A6E8`, found with
   a gdb watchpoint on the packet words): additive (abr 1) quads from texture page (640, 256) 4 bpp with CLUT (0, 502), whose texels
   (u 148..211, v 192..254) are a lightning pattern beside the room's own tiles in VRAM, mirrored over the wall. Nothing in that
   VRAM is garbage. The slot is an st00 stage object spawned from the area's entry list (`Stg_entry_setup` -> `Spawn_head`) and run by
   `func_80115EAC`: its key byte `+3` is >= 0x80 (area 2 has four such layers: keys 0xA0 and 0xE0 at the door (-256, -384, 14592),
   0x81 and 0xC1 at (-6400, -576, 12544)), and such an object is released only when **scene events 0x608 and 0x609 are both set**
   (it also gives the map tile at its point back its node, so it blocks walking too). Two objects of the same handler with keys
   0x60 and 0x61 (100 hit points in byte +0xA) are breakable pillars at (-5888, -608, 13056) and (-5888, -608, 12032):
   `func_801161D4` takes the damage collected in `D_80122620[key & 1]` and, at 0, sets 0x608 (key & 0x1F zero) or 0x609. Roll's
   messages of `func_80115210` / `func_80115330` (flag 0x61B was set at the barrier) are shown while one of the two is still up.
   The walker's shots never hit them: R2 does not lock onto a pillar and its aim bound (120 units, about 11 degrees) shot past;
   with the `SHOOT` leg's 20-unit aim both fall within 40 shots, and the route goes on to area 3 (rows 10, 11). **The black left
   half of `a2-1.png`** is not a PC bug either: pcplay1's walker had turned back toward the entry door, and the polygons there are
   the map's own quads (`func_80025900`, textures (896, 256) / (768, 256), real wall tiles) drawn with the colour word 0x2C010101,
   which is the drawer's back-face rule (NCLIP negative, nearest depth over the scratchpad word 0x1C0, flag bit 24 clear: drawn
   near black instead of culled), the constant at 0x80025EAC of the original asm. At pass 4300 of the barrier script (the player facing into the room)
   the same arrival has no black area (`a2-4300.png`). **Redux shows the same black half (m7-pcplay4, the p5wall1 review's P2):**
   a card made at `a2-1.png`'s pose (`--save-stage 0 --save-entry 2 --save-pos -479,-1,6433,2048`: pcplay1's walker at pass 4300),
   continued on the PC and on Redux (interpreter, soft GPU, SCPH-7001 BIOS) with the sweep's six presses, gives the black left half on
   both at `cd:11+422` and `cd:11+1922` (passes 5500 / 7000 on the PC, 5498 / 6998 on Redux): the same 27,243 / 27,300 near-black pixels
   in the left 140 columns on both sides, 0.35 % of all pixels different (the minimap's blinking dot and a few HUD pixels, none in the
   black area). So the dark back faces are the original game's picture at this pose; the polygon results were not compared, since the
   pictures agree (`build/pc/play/p4/`).
6. **Tooling note (size S).** This worktree's `bin/pcsx-redux/pcsx-redux` (built 2026-09-27) no longer starts on the Ubuntu
   26.04 host (`libcapstone.so.4`, `libavcodec.so.60` ... not found); `~/MML1`'s (rebuilt 2026-11-05) works and was used here.
   `make redux` in each lane worktree, or one shared binary.
7. **P7, fixed by m7-pcplay3: area 4 of the first ruin aborted on a KUSEG address (crash).** `pc_game: ps1: ps1_to_host: address
   0x00195560 is not in PS1 RAM` (SIGABRT, pass 15061, the load of area 4 after the boss). Backtrace: st00 `func_80118FF4` <-
   `Actor_step_pool_C0` <- `func_80015DB4`. The image-set addresses it follows (and their sub-records' data words) are masked to 24 bits
   (`PSX_TAG_ADDR_MASK`, KUSEG on the PS1) and were read with `PS1_P`, which aborts on KUSEG on the PC; they now go through
   `PS1_KUSEG_P` (also in `func_8011917C`). Same PS1 code (`make check` green).
8. **P8, fixed by m7-pcplay3: the flight scene (stage 2) crashed in `RotMatrixYXZ` (SIGSEGV, pass ~17900).** The pose call
   `Actor_pose_build_yxz(rec)` from st02's `func_80102990` (the record of slot 1 of `D_8009F108`, kind 0x27 sub 4) got a PS1 address as a
   host pointer: st02's two local prototypes said `void Actor_pose_build_yxz(s32);` and its three callers passed `(s32)PS1_A(rec)`, where
   `include/poseangles.h` takes `u8 *`. They now pass the record. Same PS1 code. Proposed (S): a whole-tree mode for
   `tools/xdeclcheck.py`, which compares only the declarations a range changes, so a wrong local prototype written before the
   lint (this one) is never compared with main's definition.
9. **P9, closed by m7-p9pics1 and m7-gpunear1: the pictures with geometry next to the camera are the game's own.** In the area-3
   boss fight the left part of the picture is black (`f1-sheet.png`); in the flight scene's cockpit a flat dark-red and brown shape
   covers half of the picture (`br-21550.png`) and one picture is all brown (`w4-21500.png`); on Kattelox a flat green quad covers the
   left of the picture when a tree is next to the camera (`talk-27760.png`), and scene 2's message stands on an all-green screen
   (`v-s4-28400.png`). Same-card comparisons on the PC and Redux (`docs/pc-p9.md`) show every one of these shapes on Redux too.
   On this tip (gpunear1, the R9/R15/oversize-quad renderer fixes in) the boss and both flight pictures are RGB-identical to Redux;
   the tree picture differs only by a moving police car (706 px, world state from the input/vblank phase) and scene 2 only by
   message glyphs (286 px, the CD-finish lag), both outside the focal shapes and both explained in `docs/pc-p9.md`. No renderer or
   GTE fix is needed. The flight pair was reached from a card saved in area 4 (P4), where lane3's stage-2 card could not resume the
   cockpit scene.
10. **Tooling note (size S).** `doorroute.py walk` writes `script.txt` only when the run ends normally: a crash (`RunFailed`) left
   the presses only in `probe.log` (rebuilt here with `jev_play.presses_from_acts`). Writing `script.txt` before raising would keep
   a crash's route replayable. A `CIRCLE` leg turns with R1/L1 while the state line's `yaw` is off by more than 120; it does turn (P11 was
   the walker's d-pad, not a frozen facing, m7-pcplay4), but it gives up after 30 steps of 4 passes, short of a half turn: in the
   clothing shop (area 4 of stage 4) it stopped at 848 for a door at 0, and the door opened only on the walker's retry.

11. **P11, closed by m7-pcplay4: the player walks without turning: the game's controls, not a bug.** The d-pad moves the player
   (UP/DOWN along the facing, LEFT/RIGHT across it, a strafe) and only L1/R1 turn him: the player's turn step `Actor_turn_accel`
   (main, from `Actor_action_step`'s state handler) adds the turn to `rot.y` only while the buttons in `+0x11C` meet the turn pair at
   `+0x128` / `+0x12A`, which hold L1 (0x0400) and R1 (0x0800); the d-pad's LEFT/RIGHT (0x0080 / 0x0020) are the pair at
   `+0x12C` / `+0x12E` (gdb watchpoint on `rot.y` and a read of the record, in stage 0 while turning and in stage 3). `doorroute.py`'s
   walker steers with the d-pad (`steer`) and presses L1/R1 only in `CIRCLE` and `SHOOT` legs, so between scenes the facing stays
   where the last scene or turn left it: 1255 from the landing (pass 22552) on, then 0 after the police-car scene, in every route.
   In `seg2` it "unfroze" at pass 29256, the first L1 after the scene (the city gate's `CIRCLE` leg). **Redux, same card:** a card
   saved live at pass 26560 of `config/pc_play_citygate.press` (stage 3, (-2215, -1, 5687), angle 1255), continued with the
   route's presses from 26562 on as `cd:11+K` moments: Redux keeps 1255 through the whole walk (71 samples) as the PC does, and the
   positions agree within the known one-pass phase. With L1 for 60 passes, then UP, R1 for 30, RIGHT: both turn, to 1643 and then
   3191 on both sides (intermediate samples differ by the same phase). So `Actor_seek_target` aiming with a stale angle (P1) is
   the walker's doing: a talk leg should turn with L1/R1 first, as `CIRCLE` legs do.

12. **P12, resolved by m7-pcplay5: the north gate is the game's story gate; the way on is the junk shop's request.** Stage 4's
   area 0 door 1 (to stage 5) has lock slot 1. st04 `func_8010044C` (each area's set-up) writes the slots 7, 1, 2, 5, 4, 3, 6
   (`D_8010AF44`) from the chapter's entry of `D_8010AF4C` (chapter 0: only slot 1 locked), then entry 13 when story flag 2 is set
   (slot 1 open, the shops 5, 4, 3, 6 locked) or entry 12 when flag 0x46 is set (slot 1 open). At the north gate the flags set are
   0, 3, 4, 0xA and 0xD (gdb, `Sce_flag` bytes 98 24). The chain on, from the game's code and its text (the stage archives'
   messages, decoded with a scratch table): (1) the junk shop's lady (stage 4 area 1, behind area 0 door 2) asks the player to find
   her husband, out on a dig; Yes runs the text command `9A 0E 00` (`Moji_cmd_9A_sce_flag_set`): flag 0xE. (2) With flag 0xE st03's
   area set-up `func_801007B4` writes lock entry 13 (slots 1 and 2 open): the sub-gate door, stage 3 area 2 door 2, leads to stage 9
   area 0. (3) There area 0's controller `func_80100670` places the husband (`func_80100B20`, `D_8011DD68`: (22794, -577, 7424))
   while flag 0xC is clear; his talk (event 0x60C) starts scene 0x17, whose cutscene `Stg_step_junk_shop_husband_scene` (st09, was `func_80100788`) sets flag 0xC. (4) The
   way to stage 5 (stage 9 area 2 door 0, or the north gate's other side, stage 5 door 0). Stage 5 area 0 door 3 leads to stage 6;
   st06 `func_80100928` (areas 1 and 4) sets flag 2 and starts scene 0xB in chapter 0 (City Hall: Amelia, the Digger's License,
   item 0x2C, `9A 2C 05`). (5) Only then does stage 5 set flag 1: st05 `func_80106CCC`'s state 0 enters state 1 only when flag 2
   is set and flag 1 clear (`src/ovl/st05/roamers_and_spawns.c`, the flag-2 arm), and state 1 waits for event 0x641 or 0x642, then
   sets flag 1 (`func_8001DA8C(1)`); with flag 2 clear the controller takes the flag-5 / scene 0xC arms and never sets flag 1.
   (6) Flag 2 opens the north gate (st04 entry 13); flag 0x46 opens it too (entry 12).
   The Citizen's card itself (item 0x2A, `9A 2A 05`) is the officer's gift in stage 3 area 2: there the controller `func_80100BF8`
   starts scene 3 (`func_80103578`, which sets flag 0x17) once flags 1 and 2 are set, then waits in state 2 for the officer's talk
   (event 0x604), which starts scene 4 (`func_80102DBC`: the card, flags 6 and 0xB); flag 0x46 follows in state 5 (flag 0x45).
   Step 1 is checked on the PC (the route of row 20: flag 0xE set, the sub-gate open) and on Redux from one card (row 20); steps
   3-6 rest on the code (the route stops in stage 9, P14). *Order fixed by the pcplay5/pcplay6 review fix: m7-pcplay5 had stage
   5's flag 1 before City Hall's flag 2.*
   *m7-pcplay6, played (rows 21-25):* steps 4-6 are not the way on. Stage 9's area 2 is entered only from stage 5 or by dropping
   from area 2 onto area 0's ledge (384 units above the corridor; the jump peaks at about 170), and st05 `func_80106CCC` sets flag
   1 only once flag 2 is set (state 0 waits for flag 2 before state 1 waits for event 0x641 / 0x642). The game's own order: the
   husband (flag 0xC); his talk at home in the junk shop (flag 0x22); Roll at the Flutter in stage 3 area 2 (flags 0x45, 0x46); the
   boy's slow walk below the north gate (0x60F, then 0x20); the gate open on flag 0x46 (st04 entry 12); stage 5; City Hall, where
   an officer bars the door to area 4 (P15). The officer's card (flags 1 and 2) is still ahead.
   *m7-pcplay7, played (rows 26-29):* the officer's talk (event 0x605, scene 0xD) leads to the Mayor (area 1, flag 2); Tron and
   Paprika in stage 5 give flag 1 (events 0x640, 0x641); stage 3 area 2 then plays scene 8 (flag 0x1F) and, on Roll's talk (event
   0x604, not an officer's), scene state 4 sets flags 6 and 0xB.

13. **P13, fixed by m7-pcplay5: the walker stalled at a storefront.** On the way from door 5 to door 6 of the market street the
   walker slid along the storefront at (-4127, 7071) from pass ~34800 to its end bound (42000; `p4/shops/walker.log`). Cause: its
   detour slid UP plus a side, along the facing (into the wall when the point lies across it), and the 70-degree rule shared the
   detour's side flag, so the alternation stayed on the wall's side. Fix (`tools/pc/doorroute.py`): a walking press that gains no
   more than 8 units along its own world direction (`pad_dir`, the inverse of `steer`) is wall contact; three in a row, or no gain
   toward the point in 8 steps, are a stuck event; odd events jump toward the point, even ones detour: back off from the wall, then
   side-step (first toward the point's side, then alternating, longer every second detour), steered in world directions from the
   current facing (no L1/R1: the d-pad strafes, P11); a detour move blocked after two presses is dropped. In a synthetic
   storefront (`tests/test_doorroute.py`, `P13_WALLS`) the old walker does not reach the point in 400 steps, the new one does in
   28. Row 20's walks met no stall.

14. **P14, solved by m7-pcplay6: stage 9's maze.** *How (row 21):* waypoints from area 0's floor, a FIGHT leg for the snakes, the
   husband's talk from straight south of him; `config/pc_play_husband.press`. *Was:* From the sub-gate's arrival (17152, -769, 4992) the husband stands at
   (22794, -577, 7424) (st09 `D_8011DD68`), behind the maze's walls and sealed doors (`h9-43460.png`, `h9-44660.png`). The walker
   steers straight at him, slides along walls between x 18600 and 20960, and the area's Reaverbots wear its hp from 80 to 0 (pass
   ~47500, main state 9, the game over; `husband/walker.log`). Game behaviour as far as seen; not compared with Redux. The right
   third of `h9-43460.png` is black where the camera meets a wall, the look of P5 (on Redux too there); not compared either.
   *Proposed task (M):* a stage 9 route: waypoints through the maze (from the area's floor data or the minimap) with FIGHT/KITE
   legs for the Reaverbots, then the husband's talk (event 0x60C, scene 0x17, flag 0xC) and on to stage 5 (area 2 door 0).

15. **P15, solved by m7-pcplay7: City Hall's officer.** *How (row 26):* the two officers at the inner door are kind 0x24 records
   that area 0's controller `func_80100804` gives f04 = 3 (state 1); that handler (`func_80111EA8`: set-up `func_80111EE4`, step
   `func_8011201C`) calls `func_80112488`, which sets event 0x605 when the record is the player's target (`D_800B5334`). So
   talking to an officer (facing him, about 150 units away) sets 0x605, state 2 starts scene 0xD, the scene opens lock slot 1 and
   takes the player into area 1, and `func_80100928` sets flag 2 (scene 0xB). CIRCLE at the door itself only shows the door's
   message (h4 0x78), on Redux too (same card, same frame). No PC bug. The other writers of 0x605 do not apply here: main's floor
   trigger type 0x50 (`func_80050C2C`; no such part in stage 6), the text command `9A 05 06` (none in stage 6's texts) and st05
   `func_80116380` (a stage 5 object's damage counter).
   *Was:* door 1 (512, -768, 2800) barred: "Sorry--no unauthorized entry allowed!" (row 25).

16. **P16, save divergence explained by m7-pcrand1; CD-finish phase: cause found by lane6 m7-cdphase1, the fix awaits the user.**
   The [Clozer comparisons](pc-p9.md#earned-card-clozer-frame-comparisons-m7-framecover1) show CD finish 12 one pass apart
   (PC 5091, Redux 5092 under `cpu`). At the earlier game saves, the shifted `rand()` call was traced to the same timing family.
   (Numbered P14 by m7-pcsave1; renamed, lane6's P14 is stage 9's maze.) m7-pcsave1: the same card and presses (cd:N+K moments) give saves whose seal seeds are the same generator sequence one call apart, in either direction (first save PC call 7925, Redux 7926; second, from a Continue, PC 5816, Redux 5815). *Method:* both save runs with a per-pass trace (Redux: `redux/frame_probe.lua`'s pass trace plus an exec breakpoint on main's `rand` wrapper with `$ra`; the PC: `tools/pc/frametrace_gdb.py` plus a breakpoint on `psyq_rand`, and `--jev-log --jev-step 1` for `rand_calls`; scratch copies, nothing kept), compared at equal (cd, since). *First divergence:* the counts agree at every pass of the stage walk (7,924 calls in run 1, 5,814 in run 2; m7-pcsave1's 4148 / 4149 at cd:11+1000 was the two RAM dumps' sampling points: both have made 4,148 at that loop top) and part at the SUPPORT screen's request: run 1 at cd:11+1913 (Redux 7925, PC 7924: Redux makes one more call), run 2 at cd:11+1402 (PC 5815, Redux 5814: the PC makes one more). The extra call is st03 `func_801104C0`'s per-frame `fBE = rand()` (Redux `$ra` 0x8011053C), one more stage frame on one side; the seal's 12 draws come next on both. *Why:* main state 5 (`Support_screen_state`) step 1 runs the stage frame (`func_80015DB4`) until `D_80098810` is set, and the kind-7 request's `Load_screen_begin_step` sets it in the first pass whose display-buffer byte (scratchpad 0) is nonzero. Both sides issue the request (`CdControl` 0x16) in the same cd:N+K pass, but the buffer phase there is opposite: the PC's pass number is 3 ahead (Redux 6997 / PC 7000 at cd:11+1911), an odd offset, and the loop flips the buffer every pass (`docs/pc-port/same-moment-frames.md`, "Same-moment frames" item 7). Run 1 (request at cd:11+1912): the PC's pass flips to buffer 1 and starts the loading screen at once, Redux's flips to 0 and starts it a pass later; run 2 (request at cd:11+1401, the other parity) is the other way round. *Where the odd offset comes from:* the `Cd_request_finish` passes, Redux / PC: 14/14, 42/43, 131/132, 174/175, 185/186, 194/195, 202/204, 3328/3330, 3417/3419 (m7-cdlag2's numbers for finishes 1-9: +1 from 2, the byte loops; +2 from 7, the Seek bit), then 10 5008/5010 (+2, inherited) and **11 5086/5089 (+3)**, the same in run 2 (5058/5060, 5136/5139). Finish 11 is the Continue's stage load, a `func_8001BB4C` chunk load (ReadN, the 10-slot ring): Redux takes six sectors in pass 5084 (the end sector inside that pass, as at m7-cdlag1's finish 14), the PC five, the last one a pass later (ReadN to finish: 77 passes on Redux, 78 on the PC): m7-cdlag1's class (a), the loader's CPU time that no `src/pc/` code charges (`docs/emulator.md`, the m7-cdlag1 and m7-cdlag2 paragraphs). Not fixed here: the fix is that open timing-model decision (the byte charge needs a `PC_HOOK` in `func_8001BB4C`'s PC body). *Play:* in these runs nothing that plays reads the shifted draws (the extra draw is the next call before the seal), the save and the loaded state are otherwise equal, and both seals are valid; but from then on every draw is one call apart, and the same family already turned a knockback the other way (m7-jevdiv, `docs/emulator.md`: `Player_hit_react`'s `rand() & 0x100`, yaw 3704 on Redux, 3960 on the PC), so any AI or drop that reads `rand` later can differ from Redux. *m7-cdphase1 (2026-11-18):* on the Clozer cards the same family puts CD finish 12 a pass early (PC 5091, Redux 5092): the stage set-up after finish 11 (`Stage_idx_hed_init`'s search, `Light_stage_models`/`Light_bake_item_faces`'s lighting, `Stage_image_set_stp_bits`'s mask loop) costs Redux about 2,177 ticks that the PC never charges. A charge at `PC_HOOK` sites aligns all three Clozer cards and keeps Apple Market, but as the default it fails the release chain (189/372: `card-road-stage10` and eight Clozer routes): measured, reverted, written up in `docs/pc-p9.md` ("Clozer's CD finish 12"); the choice is the user's (open question: CD-phase charge, options S/L).

   *m7-reduxchain1:* Nine of the 38 earned ending-chain legs reached their comparison bounds on both runners. All nine split on CD count and eight later split on stage. Boat 1 Won Survey agreed at its pinned checkpoint and ended with 0 of 23 fields different. Redux did not reach the ending on the uninterrupted Main Gate leg. See the [earned chain census](pc-reduxchain.md) for the per-leg CD phases, input evidence and unmeasured legs.

17. **P17, resolved by m7-pcplay9 (m7-pcplay8; numbered P16 there, renamed at the m7-pcplay9 merge: master's P16 is m7-pcrand1's): the way on after Roll's card.** The route reaches stage 9 area 1's corridor and west room (row 30)
   and nothing further on the story. That part of area 1 has three exits: area 0's transfer door 1 and the local doors 6 and 7 (all
   used). Door 8 (-4352, -1536, 4352) and door 9 (-3328, -1536, 3328) are on the -1537 level, a walkway 384 units above the west
   room's floor. Under door 8 a block of that height stops the player at z 4641, and the walker's jumps reach y -1299 at most
   (`w4/walker.log`, `w10-north.png`). A one-cell wall at x 416 (z 5632..6592) closes the corridor east (`w2-93600.png`; not in
   the door list). Behind it are the middle block (area 1 door 2, a transfer to area 4), door 10 and 11's rooms, door 0 (to stage 3 area 0, whose
   side is slot 4, locked in chapter 0 by entry 0 of st03 `D_801152EC`) and the east block with door 4 to stage 14 (slot 0xC, open).
   Stage 12's door 1, the other way into stage 14, is locked until chapter 2 (row 32). The chapter is 0 here (`D_800C1B62`;
   scenes raise the pending byte with `Game_advance_pending_chapter`, and the next stage change copies it).
   *Candidates, not yet tried:* (a) the event that raises the chapter: callers of `Game_advance_pending_chapter` are scene steps in st0e, st0b,
   st0d, st06, st17, st1a, st1d and main `Scene_step_flutter_takeoff` (`game_envelope.c`, flag 0x55); (b) the records that only flag 6 without
   flag 0x2C enables: stage 9 area 2's `D_8011D67B` (st09 `Stg_entry_setup`, entry 2) and the city's `D_8010AABB` (st04): stage 9
   area 2 lies between area 0 (its local door 2) and stage 5, and the city is stage 4; (c) area 1's -1537 network from area 5
   (area 5 door 0 arrives at (-1408, -1537, 256) on area 1's bridges, which run east to the east block); (d) stage 9's records
   with flags 0x7B0..0x7B2 (st09 `func_80118704` and its siblings: a record whose tile is the player's tile moves when 0x7B1 is set
   and its lock slot is clear), not yet placed on the map. Game behaviour as far as seen; not compared with Redux beyond rows 30 and 32.
   *Proposed task (M):* m7-pcplay9, the story trigger after the card. Try (b) first: stage 9 area 2 and the city with flag 6 set
   (a gdb dump of their spawn lists, pictures). Then (a) and (c), with `doorroute.py walk` legs as in row 30.
   *Resolved (m7-pcplay9):* candidate (b). The two records are door bytes: `D_8010AABB` is the destination area of st04 area 0 door 1 (the
   north gate) and `D_8011D67B` that of st09 area 2 door 0; with flag 6 set and 0x2C clear both send the player to stage 5 area 1, where the
   attack starts (row 33). The west room and stage 12's door are not the way on.
18. **P18, closed for the PC route by m7-pcplay29 (`21481b253`); the attack-win life join and Redux replay remain open.**
   The [unforged attack route](#the-uptown-attack-from-the-unforged-card-p18-p22-m7-pcplay29) wins the mission. The release chain
   saves the victory at `card-attack-unforged-win` and continues through City Hall. Lane3 m7-segroute114 owns the life join (row 2).
   The same-card Redux comparison at `06bcdb30c` diverged in the first robot fight.
   *Original investigation:* From the card at full life the walker's fight (R2 lock-on and SQUARE, one WAIT leg) takes a blue Servbot tank's hits from 80 to 30 by pass 9850, then no enemy is in view and no hit comes to pass 17000, at
   (568, -1, 5175); the mission's end is not reached. The New Game route arrives with hp 14: the re-recorded husband walk takes more hits
   (hp 30 there; 72 under the earlier timing), and nothing on the way restores life. *Proposed task (M):* m7-pcplay10: the mission's robots
   (st05 area 1's spawn list and controller, gdb), legs to each from the card (SHOOT / FIGHT), then a New Game route that keeps more life.
   *m7-pcplay10 progress:* st05's spawn list for area 1 (`D_8012DFB8[1]`, read by `tools/pc/stage_spawns.py`'s `Overlay` from the
   matching build) holds, after the player's entry (5240, -1, -1300), ten kind-0xE0 entries: selector 0x0B at (-6272, -320, 3584),
   (7808, -320, 3072), (5632, -320, -1664); 0x18 at (-4460, -1, 2502), (3874, -1, 7607); 0x19 at (5739, -1, 1495), (-3978, -1, 6739),
   (-3513, -1, 3562), (-1591, -1, 5883), (3421, -1, 3528). Which selectors are the mission's robots, and the mission's count, are not
   established yet; `--jev-foe` shows no HUD enemy row during the tank fight (foe=-1 throughout), so the robots are not HUD-tracked
   enemies. Still open: legs to the 0x19 and 0x18 points from the card, and the mission controller's end condition.
   *m7-pcplay11 progress:* the robots are not the kind-0xE0 entries (static spawners, no life) but three kind-0x20 records of the pool
   `D_8009F108` (16 x 0x3C0, in-use bits `Pool_class20_in_use`), ObjHdr selector 0x1C (handler `func_801137AC`, mode table `D_801313DC`), life
   +0x6E 768 at (1664, 8448), 896 at (384, 8448) and 1856 at (1016, 8120) at pass 8000 from the card; the 0x1A records 168 above them
   have life 0. They appear at 7350 (row 5) and stand in row 6 (`func_801144D4`) from 9198, then row 1 (`func_80113E6C`): sub-modes
   1 / 3 drive a patrol loop (robot 0 along x 1536, z 8192, x 4608, z 2560, x 6656, z -512; robot 1 along x 512, z 4096, x -5120,
   z 8192 / -512), 9 parks (no moves, no hits), 0x10x are transitions. The buster does 24 a hit (3,520 in all: about 147 hits);
   `lock` stays 0 with R2 held, so the shots go along the facing. `pc_game --jev-foe-sel LIST` (`src/pc/game/jev_foe.h`, selftest
   `jev_foe`) gives the nearest live record of those selectors and the count (`fn`); `doorroute.py walk --card1 --foe-sel` and the KITE
   keys `far`, `rush`, `strafe`, `await`, `ambush` / `fire` / `home` (module docstring). From the card: `k6` (`await`, `far` 350)
   kills the 1856 robot (it parks beside the player) at 11232 with hp 37 (`config/pc_play_attack_robot1.press`); its wreck gives
   back 16 life (hp 53 by 11300 standing at (2357, 8561)). The two driving robots: chasing them (`k7`, `k8`) or standing on robot 0's
   road (`a2`, `a4`: it stops about 1,700 away and backs off firing) loses the life first; standing inside robot 0's loop at (3000,
   3000) (`b3000_3000`) takes it from 768 to 120 by 19,638 with no life lost (hp 53 to 26,000), after which the hits stop (the player
   at (3003, 2925)). Spots at x 1024 (z 1500, 3000, 6000) die by 14,600-16,300. Not reached: robots 0 and 1 down, the mission's end.
   The scene's message at the start (`build/pc/frames/vblank199300.png`) says "Each of the three servbot's robots is unique".
   *Proposed task (M):* m7-pcplay12: finish robot 0 from (3000, 3000) (re-aim when its hits stop), a spot inside robot 1's loop,
   then the mission's end and its scene; a New Game route needs P21 first.
   *m7-pcplay13 progress:* `R2` does turn the player to the robot (its yaw follows it while R2 is held), and the hits land only
   where the robot passes within about 1,700 units (b3000's hits are all at robot 0's closest point on x 4605, or while it parks,
   sub-mode 0x10A, at x 1538); the walker fired every other step, so a crossing gave two hits. With `"rapid": true` (a shot every
   step) from (2900, 3100) robot 0 goes down at 22254 (hp 49; from (3000, 3000) and (3600, 3100) only 2 and 14 hits by 26,000,
   `build/pc/play/p13/r1`, `m2`); robot 1 shuttles between x 512 and x -5120 across z 4096 and parks at (512, 4627): from
   (-1000, 5200) it is down at 27498 with hp 24 (from (-800, 3100) and (-500, 2500) the player dies first, `s1`, `s2`). Turning
   with L1 / R1 toward a led point (`m1`) gave no hits. The mission's end is still not reached (the update above).
   *Proposed task (M):* m7-pcplay14: the attack mission's end condition from the code (st05: what the HUD's skull rows and the
   scene after MISSION START wait for), then its scene and the next story state; its route needs P21's card first.
   *m7-pcplay14 progress:* the end condition. The uptown attack's controller is st05 `Stg_step_uptown_attack` (area 1's handler of
   `D_80130930`; its state at +4 of the record at 0x800989F8): state 0 starts scene 0xE and spawns, state 1 waits for flag
   0x611, state 2 for 0x620 (then sets 0x621 and starts scene 6), state 4 for 0x660 (then sets 0x59, the attack done, and starts
   scene 7). From the attack card it sat in state 1 from pass 8734 on (gdb). 0x611's only writer is `Stg_floater_collect` (was `func_80123094`), mode 4 of
   the kind-13 actor of the pool `Pool_class60_records` (table `D_8012DB2C[13]` = `func_801228EC`, modes `D_80132190`) that robot 2's
   set-up makes (`Stg_init_actor_companion`, `D_80138094`): the robots carry it, and when robot 1 goes down (27501) it hops to
   (-465, -221, 4096), lands at 27582 and bobs there (mode 0, `func_80122C54`), whose touch test (|dy| < 0x80 and dx*dx + dz*dz
   < 0x400 from the player) plays sound 5 and gives mode 4. attack_robots' player stood 1,100 units away. A walk onto it
   (`config/pc_play_attack_item.press`, the attack card): 0x611 at 27709 and a message; the stage controller (`Scene_work`, its
   handler `D_8012F458[2]` = `Stg_step_attack_item_scene`) shows message 0x28 and sets 0x620 and 0x52D at 27777; the attack controller sets
   0x621 and starts scene 6 (the player at (1024, -1, 7136)); the area is set up again at 31765 and the controller, through
   state 3 (flag 9 set), waits in state 4 for 0x660, with a new foe (life 4096, not a `D_8009F108` record) at (1024, 8448) from
   31772, whose first hit takes 20 at ~31840. End of the route: pass 31800, hp 24 (release-check `route-attack_item`). No PC
   stop or wrong behaviour on the way. Redux, the same card (`card-attack`) and `config/pc_play_attack_item.press` (25-pass samples from 4,900, `build/pc/play/p14/rxitem/rx/probe.log` against `pc.jev`): equal to 9,925, first different at 9,950 (z 8720 PC, 8755 Redux), P20's 35 units in the first robot's presses (CPU time); 875 of 1,077 samples differ after it, and at 31,800 Redux's player is at (1016, 7587) with hp 80 and a message open.
   *Proposed task (M):* m7-pcplay15: the fight after the item (what sets 0x660: its foe's handler and life), then scene 7, flag
   0x59 and the next story state, on the attack card.
   *m7-pcplay15 progress:* the mission's end, from a forged loadout. The new foe is the boss, st05's fixed record 0x800C3580 (step
   `func_8011AFA0`, handlers `D_80131998` by f09, life f6E 4096); only scene 6's handler `func_80101C24` (case 6 of `Title_step_disc_loader`,
   step 2) spawns it, at (0x400, -1, 0x2100). `func_8011DA0C` (damage) and `func_8011D1E0` set f09 = 0xB at life <= 0, and handler
   11 (`Stg_step_downtown_spark_sequence`) sets 0x660 (and calls `func_8001B33C` while the player lives); the controller then sets 0x59, starts scene 7
   and in state 5 clears the lock flags (`Scene_apply_area_lock_rows` over `D_80130A34`, gdb at 13740), then 0xFF. The New Game loadout loses: its
   buster does 24 a shot and the boss hits for 20, so from the item route (hp 24) the best run left it at 3832, and from a full-life
   card with the item flags (`p15item.mcd`) at 3472 (four KITE variants); with loadout `uptown` (90 a shot, hp 96) the eighth variant
   won (m7-pcplay29: the unforged route `route-attack_unforged` wins with the earned Splash Mine and the wrecks' life cubes, section "The uptown attack from the unforged card"). The card: `card-attack-boss` (release-check generator: card-attack's save at 90028, `story_card.forge` sets 0x386 0x38E
   0x52D 0x605 0x607 0x608 0x609 0x60B 0x60D 0x610 0x611, the flags of the live route's boss start except 9, 0x620, 0x621 (with 9 set
   scene 6 never runs and no boss spawns), and `--equipment uptown`); the route `config/pc_play_attack_boss.press` (row 33). Chapter
   stays 0. After it: area 1's door 3 (1024, 9408) leads into City Hall, stage 6 area 2 (13990), whose chapter-0 handler
   (`func_801009AC`, `D_80122508[2]`) starts scene 0xF and waits for 0x621 (`func_8011B164`'s flags 0x622..0x626) or 0x640
   (`func_801153B0`, with 0x51); on the way a Tron scene (her cockpit, `build/pc/play/p15/h16200.png`) plays at 16174 and sets 0x38F.
   No PC stop or wrong behaviour on the way.
   The route is all chapter 0, before lane3's step 0 -> 1 ("Story order": City Hall, scene 0x13, the attack's aftermath, st06
   `func_80105D20`); `func_801009AC`'s case 2 calls `Scene_start_transition(0x13)`.
   *Proposed task (M):* m7-pcplay16: chapter step 0 -> 1, City Hall after the attack (stage 6 area 2: what sets 0x621/0x640, scene
   0x13 and the chapter increment) on `card-attack-boss`'s route; separately, a New Game route to the uptown loadout (where the game sells or
   gives the buster parts) so the boss needs no forged card.
19. **P19, resolved by m7-pcplay10 (m7-pcplay9): GAME OVER never ends without `--no-audio` (size S).** Main state 9's step 4 waits for START or for
   `Sound_seq_slot_is_playing(0)` to answer 0 (`Game_over_state`, `src/main/game_states.c`). For the stage 5 area 1 death (main state 9 at pass 99631),
   a run without `--no-audio` (`game_run.py` without it, and every `jev_pcrun.py` run: the walker, `jev_play.py --backend pc`) stays at step 4
   (cd 362) to the end of the run (12,000 passes), while `--no-audio` steps on at 99964 and reaches the card prompt (`att0.log`, `att1.log`,
   `att4.log`, `att3/`). The runs are equal until then. Row 31's stage 9 death steps on with and without it. *Proposed task (S):* m7-sndgo1:
   why `Sound_seq_slot_is_playing(0)` stays nonzero with the audio path (jingle 0x41, or the attack's music on that channel), with the same death on Redux
   from the attack card as the reference. P2's null sink covers `--no-audio` only.
   *Resolved by m7-pcplay10 (fixed for the desktop case):* step 4 waits for sequence 0 (the GAME OVER jingle, `seq 0/0 playing 1` at
   step 3) to end, and only the sound sink's per-vblank `seq_tick` advances the libsnd HLE's sequencer. A headless run without
   `--no-audio` or `--audio-wav` installs no sink by design (`pc_main.c`), so `SsIsEos(0, 0)` stays 1; the stage 0 death script
   (`config/pc_play_death.press`) shows it too (headless, no sink: step 4 from pass 2880 to the end; `--no-audio`: step 6 at 3113, the
   attract at 4145). The same held for a **desktop** user: `--window` whose audio device cannot open (no device, a failing driver) and
   no WAV left `pc_audio_open` returning NULL, i.e. no sink. Fixed in `src/pc/sdl/audio.c`: that case is now the null output, which
   renders and ticks like `--no-audio` (selftest `test_device_fallback`). A device that opens and later stops consuming was already
   safe: the game thread renders and ticks, the full ring only drops frames (the selftest's paused dummy device ticks 60 in 60 vblanks).
   Tested with `--window` and SDL's dummy video: `SDL_AUDIODRIVER=dummy` (a device that opens) and `nosuchdriver` (one that cannot):
   before the fix the second stays at step 4, after it both reach GAME OVER step 6 at 3113, the attract at 4145 and the title at 6808.
   No real hardware device was available to unplug. The remaining no-sink case is the headless default; automated runs pass
   `--no-audio` (`release_check.py`, and `jev_pcrun.py` since m7-gotitle1). On Redux the same death script is equal through GAME OVER,
   the attract and the title (row table above); the attack card's fight does not die, so the stage 5 death was not crossed.
20. **P20, explained (m7-pcplay11, traced in m7-pcplay12): a 35-unit difference at the robot, a pass of CPU time, not a push.**
   `config/pc_play_attack_robot1.press` from the attack card is equal on the PC and Redux in every pass to 9,948; at 9,949 the PC
   has (1718, -1, 8731), Redux (1718, -1, 8766), with the same rand calls. Traced (`build/pc/play/p12/`): on both sides the player's
   position has one writer, `func_8002FEA4` (moves by the turned offset, from `Actor_turn_by_buttons` through `Actor_move_local`), whose side
   component `+0x48` is 0x140 while the held word `+0x11C` (the pad's `now`, `Pad_state_port1_now`) has DOWN with LEFT. Press 500 holds
   DOWN+LEFT for passes 9,942-9,947 and press 501 holds LEFT from 9,948. The PC's `Pad_update` (`src/main/game.c`) sees 0xC0 in
   pass 9,942 and 0x80 in 9,948 (gdb watch, after the pass's first vblank: 20761, 20773). On Redux (`jev_play.py replay --wwatch`
   of the pad record, `now` and `+0x11C`) the BIOS poll writes the new raw word at the first vblank of both passes, but pass 9,947
   took **3 vblanks** there (3 polls; the PC's 2): the frame wait at 9,948 returns at once and `Pad_update` runs before that pass's
   poll, so DOWN is seen one pass longer and the player steps +24 in z instead of -11. Through the fight both sides have such
   3-vblank passes, at different passes (the press lines' vblank offset toggles 1411/1412 from 9,768); this is the first one next to
   a press change. So the cause is the per-pass CPU time (the cpu timing model, frozen for 1.0 after m7-inphase6), not the
   collision code or a PC bug: no game-code fix. From there the runs part (the PC player is hit at 9,975, the Redux one is not).
   A press change right after a long pass is a pass late on whichever side has the long pass; a cross-check after the freeze
   will show whether this one moves.
21. **P21, resolved by m7-pcplay14 (m7-pcplay11): the routes after uptown no longer replay their recorded ends (size M).** On this tree (master merged
   at `190e73076`) `config/pc_play_attack.press` (state log every 250 passes, `build/pc/play/p11/attfull/a.jev`) matches the
   documented route to uptown's end (stage 5 (5654, -1408) by pass 70,000, hp 30) but never reaches cityhall's stage 6 (78,325):
   it stays in stage 5 area 0, loses its life (hp 6 by 88,500, 0 by 88,750) and is at (7647, -1, 5345) at the save pass 95,298
   where the card was made in area 1 with hp 14 (`build/pc/cards/p9att.mcd`, made before the merge, still works). So cityhall,
   mayor, flutter2, sub9west, stage12door, sub9death and attack are suspect; none has a release milestone (release-check warns
   for them), which is why 83/83 still passes. Not bisected: the merge brought 27 commits, among them m7-inphase4's per-sector CD
   copy charges (`8f3943cb8`), which change cpu-mode timing. *Proposed task (M):* m7-routefix1: bisect the cause, then re-record
   the routes from uptown's end and give each a release milestone (its end place and hp), so a timing change shows.
   *m7-pcplay12:* still open, as planned: the lane-rules freeze (2026-11-11) re-records the routes once, after m7-inphase6 is on
   master, and it was not yet (checked at the task's step 3), so nothing was re-recorded. Replayed on the lane6 tree
   (`build/pc/play/p12/routes/`, state line every 5 passes): subgate, husband and uptown reach their documented ends; cityhall
   equals its recording walker (`build/pc/play/p9/hall1/walker.log`) to pass 72,539, then the recording was hit (hp 30 to 22 by
   72,545, knocked to y -63) and the replay is not: it keeps hp 30 and stalls in stage 5 near (1434, -1, 9311), short of area 0
   door 3. Every later New Game route shares that prefix, so mayor, flutter2, sub9west, stage12door and attack part there too; all
   their presses still go down. Each route now has a release milestone (`route-*` in `config/release_milestones.yaml`): subgate,
   husband and uptown at their ends, the six after uptown at uptown's end (72,130, the last documented point they still reach) with
   their frame bound at their documented end. The card routes (sub9death, attack_card, attack_robot1) have none yet: their cards
   come from sub9west at 96,794 and attack at 95,298, which this tree no longer makes. The re-record gives all twelve end checks.
   *pcplay12 review fix:* the six also check their current end pass, the stalled endpoint of this tree (cityhall stage 5
   (1434, -1, 9311) hp 30; mayor (1603, -1, 9183) hp 22; flutter2 (7647, -1, 6351) hp 0; attack (7647, -1, 5345) hp 0;
   sub9west the attract, stage 7; stage12door stage 0 after the title), so a later change shows; the re-record replaces them
   with the intended ends. `tests/test_release_check.py` asserts each `route-*` entry checks its end pass and that the only
   lane6 press files without a milestone are the card routes (P21; m7-pcplay13 adds attack_robots).
   *m7-pcplay14: resolved.* Re-recorded after `5785c71dd` (the update above): every route reaches its documented end place, the
   two cards come from New Game routes (`card-sub9west`, `card-attack`), each of the 14 `route-*` entries checks its end, and
   the test now asserts that no lane6 press file is without a milestone and that each card route's card is made by its route.

22. **P22, closed for the earned Woods story route; the forged-loadout measurements below are historical.**
   The [Woods boss route](playthrough/woods-north-strip.md) earns flag 0x604 (m7-pcplay46, `09f1f307b`). On the release chain,
   `card-earned-woods-license` and its child `card-earned-forest-604-survey` run the victory, license and Forest arrival by
   inputs ([manifest](../config/release_milestones.yaml), [earned chain](playthrough/README.md#the-chain-that-reaches-the-title-the-release-chain-m7-segroute109)).
   The manifest cites the former `card-woods-boss-604` route as historical evidence.
   *m7-pcplay46 update:* the Woods boss's second phase is won by inputs from the earned road card (boss life 0 at 35140, flag
   0x604 at 35152; `route-woods_after_boss`, `card-woods-boss-won`, `docs/playthrough/woods-north-strip.md`), and rows 36-37's legs
   ran on that chain. At the time, the remaining consumers of `card-woods-boss-604` were row 38's `card-forest-entrance`
   and lane3's chain on it (maximum HP 96).
   *P-S52 update:* City Hall, the support heal, Yass and the road scene now start from the earned attack-win copy (rows34–36).
   The pass numbers and original input filenames in the P22 measurements below describe the earlier forged route.
   Its complete input body is retained as `config/pc_play_road_stage10_recipe.press`; the current raid/car/road files were replaced.
   P-S53 replaces the active road-card producer and both phase-one Woods files with the earned shop loadout. Only the historical 0x604 downstream producer still needs the forged card; see [P-S53](pc-playthrough-segroute53.md).
   *Route:* `config/pc_play_cityhall_raid.press` (row 34) continues row 33's forged card past the mission's end: area 1 door 3 into
   stage 6 area 2 (st06 `func_801009AC`: flag 0x620, scene 0xF). The raid is seven pool records (`D_8009F108`; st06's slot table
   `D_8012BAAC`, group step `Stg_step_city_hall_linked_slots`): three of selector 0x23 (life 576) and four of 0x20 (life 768), no HUD bar, hunted with
   `walk --foe-sel 0x20,0x23` and KITE (`near` 400, `far` 1200, `strafe` LEFT; two legs, as scene 0xF moves the player at 16042),
   no damage taken. 300 passes after the last slot (`func_80119AF8`) flag 0x628, then message 0x626 and the HUD boss (life 2496,
   not a pool record), won by a second walk (KITE `near` 900, `far` 2500, `strafe` LEFT; hp 31 to 11). Its last state
   (`func_801153B0`) sets 0x640 and 0x51; area 2's handler runs scenes 0x11 (0x641), 0x12 (0x630) and 0x13 in the Mayor's office
   (area 4), whose finish (`func_80105D20`) sets 0x2C, clears 0x7E0 and raises the pending chapter to 1 (gdb on the file).
   The raid's countdown (`func_8011B444`, the least of seven map cells) reached 0 at 19853, before the slots were down, so
   0x625 and 0x629 are set; the game goes on. A faster clear that avoids 0x629 is not tried.
   *PC fix:* the first robot's death crashed `pc_game` (SIGSEGV in `Stg_step_city_hall_linked_slots`): a released slot with no peer has link word 0,
   and the original clears `peer + 0x328` with no null test (low RAM 0x328 on the PS1). The peer now goes through `PS1_P_LOW`
   (`bdd9dcca5`); the route crosses the site at 16684 and on.
   *Redux, same card and file* (`jev_run.run_probe` replay with `~/MML1/bin/pcsx-redux`, 25-pass samples 13,000-38,500): equal to
   16,500; first difference at 16,525, x/z 14 units (Redux (-1420, 507), PC (-1406, 493)), rand_calls equal, in the first KITE leg's
   presses (the P20 class). It compounds (rand_calls apart by 17,000) and Redux never finishes the raid (area 2, hp 19 at 38,500): the
   route replays on the PC only. Its cause is open (size M, the P20 trace method).
   *Chapter 1 -> 2 (not routed):* chapter 1's area table (`D_80122520`: area 1 `func_80100BA0`, area 4 `func_80100C44`) starts
   the license scene 0x1A only when flag 0x10 is set. The only code that sets 0x10 is st0a (stage 10) `boss_exit.c` case 5,
   and st0a's area handler (`woods_scenes_and_hopper.c`) runs scene 0x14 on flag 0x26, then scene 0x15 on 0x10: chapter 1 goes through stage 10
   before the license. Next: route from row 34's end to stage 10, find what sets 0x26, earn 0x10, return to City Hall area 1 or 4.
   *m7-pcplay19:* row 36 reaches stage 10's boss after flag 0x26; the boss takes damage only from special-weapon hits ("The road and
   stage 10's boss" below), so 0x604, 0x10 and the license stay open.
   *m7-pcplay20:* the buster immunity is the game's (Redux, same card and presses: hits land, life stays 1536); the route's card
   already owns Splash Mine, armed (Roll at the Flutter, row 23); its mines empty the boss's part gauge on the PC and on Redux,
   and the second phase (the boss's own life) is still open ("Splash Mine and the woods' boss" below).
   *m7-pcplay26: the boss is parked.* Its second phase (seven class-0x38000000 hits on a bomb carrier) is not routed. Tried:
   ground, jump, aimed and homing buster shots (pcplay23-25), and mines (out of reach, pcplay26). Left: a clear hatch-side stance and
   lobbing weapons. The chapter goes on from the disclosed forge `card-woods-boss-604` (flag 0x604 only) through
   `route-woods_after_boss` (0x10 by inputs). m7-pcplay27: out of the pit by ledge climbs, then the stage's own exit
   step takes the game to City Hall, where the Mayor sets 0x52B and the chapter (row 37, "Out of the woods pit" below).
   *m7-pcplay17 (not routed yet; findings):* the chain in stage 10 is st0a `func_80114268` (a scripted step): the player's x below
   -0x900 (the woods' west side) sets 0x26 (scene 0x14 starts from the area handler `func_8010058C`); it then waits for flag 0x604, which
   only st0a `func_8010E254` (state 3 of an enemy's state handler: the woods' Reaverbot fight) sets; then sound, a 0x2E-count wait,
   flag 0x10 and scene 0x15. The way there is City Hall area 4 door 0 -> area 0 door 7 -> Yass (stage 16) door 1 -> the road (stage 17)
   door 1 -> stage 10 (door tables `D_80122208`, `D_8010F754`, `D_80109820`, `D_80114A14`; lane3's chapter-6 Yass and road paths
   reversed). Walked live from 38500: area 0 at 38734 (a talk at (606, 2100) until ~40700 ends with the player moved to (991, 7263)),
   Yass at 40858, hp 11 of 96. **Blocker:** at chapter 1 Yass holds 12 pool records (`--jev-foe-sel`: selector 0x33, life 448, the
   nearest at (-8919, -3026)); on lane3's west path they take hp 11 to 0 by 41620 (a KITE leg too: dead by 41536). Healing: the Flutter
   is locked in chapters 1-3 (st03 `D_801152EC` entries 1-3 lock slot 8, the Flutter door), and the canteen needs 0x524 (not owned).
   The support car is parked in City Hall area 0 (Game_work +0x78..+0x7A = 1, 6, 0 at 40800, gdb; st06 area 0 spawn entry kind 0x60
   selector 0x11 at (896, -769, 1408), angle 0; Data's Energy Charge is message command 0xB2, `Player_life_charge`), but CIRCLE at
   its north side (both headings) and its east end (1139, 1441) opened nothing; its body spans about x 645..1139, z 1237..1644. Next:
   find st06's handler for the car record (the facing test `Stg_facing_check` wants the player's heading within 0x180 of the car's
   f56, plus the selection `D_800B5334` by `Actor_seek_target`, range 0xD0) with a gdb watch on `D_800C1B91`, charge there, then walk
   Yass with full life (or KITE its records with `--foe-sel 0x33`).
   *Loadout before the uptown boss:* the live New Game route's card (`card-attack`, saved at 90028) holds no buster parts, life 30 of 80, items
   0x527 and 0x52A, and 30 zenny (`Game_zenny`, gdb at 28300 on this route's card, which keeps card-attack's zenny). `uptown`
   adds parts 0x502, 0x505 and 0x514 (three slots, flag 0x526), the life item 0x523 (96) and the damage cut (0x53A-0x53C).
   Measured on the boss with the same KITE leg: parts 0x502/0x505/0x514 alone (no life item, no cut) leave it at 2566 and the
   player dies; 0x502/0x505 in two slots, 1306, dead. Both trials drop the life item and the cut together, so they show only
   that these two forges lose on this KITE route; the smallest sufficient forge is undetermined (parts with life alone, or with
   the cut alone, are untested), and the declared `uptown` preset is the one measured to win. With 30 zenny no shop
   buys any of it. Next: find where the game gives these parts and the life item before uptown (ruin chests, the junk shop's
   stock, rewards) and route the earning legs, or route enough zenny first; until then the forge stays as row 33 states it.

### P3 play coverage by stage

The census replays the release manifest and records the first input pass for each
stage and area. A pass counts when the stage window is installed (`19 + stage`),
main state is 3, the player actor is active with positive HP, the scene controller
is idle, and the press script holds a direction, face button or shoulder button.
The table measures stage-level input coverage. Route checks in the manifest measure
individual moves, fights and objectives.

**Earned chain** follows `start` links from `seg_lake_earned_mb_maingate_through`
back to New Game. **Other unmodified** has a separate path from New Game.
**Inherited forge** includes cards with ancestry that modifies story state, equipment
or support-car state. **Relocated-card play** includes a `stage`, `entry` or `pos`
edit in the ancestry. A card edit takes effect for that card's consumers. The release sweep
counts each Continue as a load of the requested stage. **Scene** shows the earliest
non-relocated load and all such scene areas. Passes are relative to the named entry.
Slash-separated areas correspond to coverage types in the same order. Areas in
scene rows are the entry bytes observed while the scene overlay was installed.

Unmodified release routes play all 24 gameplay stages. The ending chain plays
23 of them. The `museum-open-earned` branch continues from the chapter 2 Forest
entrance save with its input-earned Life Gauge, trades the Lipstick to the painter
and plays both areas of the museum (stage 28). The other seven overlays are
reached in scripted scenes.

<!-- stagecover: start -->
| Stage | Coverage | First pass / entry by coverage type | Areas |
|---:|---|---|---|
| 0 | Earned chain / Other unmodified | 742 / `card-attack` (area 1)<br>738 / `death-continue-title` (area 1) | 1, 2, 3 / 1, 2, 3 |
| 1 | Scene | 142 / `area2-barrier` (area 0) | 0 |
| 2 | Scene | 17629 / `boss-kattelox` (area 0) | 0, 1, 2, 3 |
| 3 | Earned chain / Other unmodified / Inherited forge / Relocated-card play | 5096 / `card-earned-cardon-arrival-survey` (area 2)<br>5096 / `museum-open-earned` (area 2)<br>5096 / `card-cardon-chapter4` (area 2)<br>5083 / `seg_cardon_area1_entry` (area 2) | 0, 1, 2 / 0, 1, 2 / 0, 1, 2 / 0, 1, 2 |
| 4 | Earned chain / Other unmodified / Inherited forge / Relocated-card play | 5096 / `card-lake-earned-mb-ruins` (area 0)<br>5516 / `museum-open-earned` (area 0)<br>5516 / `museum-open` (area 0)<br>8267 / `seg_ch9_chained_maingate` (area 0) | 0, 1, 4 / 0, 1, 3, 4 / 0, 1, 3 / 0, 1 |
| 5 | Earned chain / Other unmodified / Inherited forge / Relocated-card play | 5160 / `card-earned-forest-604-survey` (area 0)<br>5200 / `cityhall-unforged-heal` (area 1)<br>5502 / `seg_ch9_clozer_mb_dodge_phase1` (area 0)<br>5501 / `seg_ch9_chained_maingate` (area 0) | 0, 1 / 0, 1 / 0 / 0 |
| 6 | Earned chain / Other unmodified / Relocated-card play | 5200 / `card-road-stage10` (area 0)<br>7930 / `cityhall-unforged-heal` (area 2)<br>11200 / `seg_clozer_cardon_area1` (area 0) | 0, 1, 2, 4 / 0, 1, 2, 4 / 0 |
| 7 | Scene | 3828 / `death-continue-title` (area 0) | 0, 1, 2, 3, 4, 5, 6, 7 |
| 8 | Earned chain / Other unmodified / Inherited forge / Relocated-card play | 10064 / `card-lake-earned-machine-buster` (area 0)<br>5101 / `card-lake-earned-mb-junkshop` (area 0)<br>5101 / `seg_ch9_clozer_mb_dodge_phase1` (area 0)<br>5100 / `seg_ch9_chained_maingate` (area 0) | 0 / 0 / 0 / 0 |
| 9 | Earned chain / Other unmodified / Inherited forge / Relocated-card play | 11094 / `card-lake-earned-mb-subcity1` (area 3)<br>6306 / `card-lake-earned-mb-junkshop` (area 2)<br>7545 / `seg_ch9_clozer_mb_dodge_phase1` (area 2)<br>6305 / `seg_ch9_chained_maingate` (area 2) | 0, 2, 3 / 0, 1, 2, 3 / 0, 1, 2, 3 / 0, 2, 3 |
| 10 | Earned chain / Other unmodified / Relocated-card play | 5200 / `card-earned-woods-license` (area 0)<br>5200 / `card-forest-entrance` (area 0)<br>5300 / `seg_clozer_approach` (area 0) | 0 / 0 / 0 |
| 11 | Earned chain / Other unmodified / Inherited forge / Relocated-card play | 27072 / `card-lake-earned-mb-ruins` (area 2)<br>30415 / `card-lake-earned-boats-won-survey` (area 2)<br>57029 / `card-lake-chained-chapter7` (area 2)<br>17165 / `seg_clozer_boss` (area 2) | 2, 3 / 2, 3 / 2, 3, 5 / 2, 3, 7 |
| 12 | Earned chain / Other unmodified / Inherited forge / Relocated-card play | 9398 / `card-lake-earned-takeoff-survey` (area 0)<br>9398 / `card-lake-earned-range-takeoff-survey` (area 0)<br>9232 / `jump-springs-earned` (area 0)<br>18806 / `seg_clozer_cardon_area1` (area 0) | 0, 2 / 0 / 0 / 0, 2 |
| 13 | Earned chain / Other unmodified / Inherited forge / Relocated-card play | 8000 / `card-lake-earned-machine-buster` (area 0)<br>8000 / `card-lake-earned-boats-won-survey` (area 0)<br>33520 / `card-lake-chained-chapter7` (area 0)<br>5400 / `seg_clozer_boss` (area 0) | 0, 1 / 0, 1 / 0, 1 / 0, 1 |
| 14 | Earned chain / Other unmodified / Inherited forge / Relocated-card play | 5200 / `card-earned-cardon-chapter4-survey` (area 0)<br>8000 / `card-lake-earned-range-takeoff-survey` (area 0)<br>5081 / `jump-springs-earned` (area 0)<br>24000 / `seg_clozer_cardon_area1` (area 0) | 0, 1, 2 / 0 / 0, 1, 2 / 0, 1, 2 |
| 15 | Earned chain / Other unmodified | 74653 / `card-attack` (area 2)<br>74653 / `route-attack` (area 2) | 2 / 2 |
| 16 | Earned chain / Other unmodified / Relocated-card play | 27213 / `card-road-stage10` (area 0)<br>54413 / `route-car_heal_yass` (area 0)<br>8706 / `seg_clozer_cardon_area1` (area 0) | 0 / 0 / 0 |
| 17 | Earned chain / Other unmodified / Relocated-card play | 28675 / `card-road-stage10` (area 0)<br>56328 / `route-road_stage10` (area 0)<br>7000 / `seg_clozer_cardon_area1` (area 0) | 0 / 0 / 0 |
| 18 | Earned chain / Other unmodified / Inherited forge / Relocated-card play | 6228 / `card-lake-earned-mb-subcity1` (area 0)<br>6228 / `card-earned-ch9-subcity1` (area 0)<br>6477 / `seg_ch9_clozer_subcity1_card` (area 0)<br>6476 / `seg_ch9_chained_subcity1_card` (area 0) | 0 / 0 / 0 / 0 |
| 19 | Earned chain / Other unmodified / Inherited forge / Relocated-card play | 5200 / `card-lake-earned-mb-clozer-active-flutter` (area 8)<br>5200 / `card-lake-earned-life-clozer-active-flutter-survey` (area 11)<br>5200 / `card-clozer-chained-gen-boss-join` (area 5)<br>5200 / `card-clozer-chained-console-join` (area 8) | 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 11, 12 / 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 11, 12 / 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 11, 12 / 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 11, 12 |
| 20 | Earned chain / Other unmodified / Inherited forge / Relocated-card play | 8000 / `card-lake-earned-mb-boss-won` (area 4)<br>8000 / `card-lake-earned-life-boss-won-survey` (area 4)<br>83643 / `card-lake-chained-chapter7` (area 0)<br>5100 / `seg_lake_pickup1` (area 1) | 0, 1, 2, 3, 4 / 0, 1, 2, 3, 4 / 0, 1, 2, 3, 4 / 0, 1, 2, 3, 4 |
| 21 | Scene | 66968 / `seg_lake_earned_mb_maingate_omega_through` (area 0) | 0, 1 |
| 22 | Scene | 12399 / `card-clozer-chained-area0` (area 0) | 0, 1, 2 |
| 23 | Earned chain / Other unmodified / Inherited forge / Relocated-card play | 11196 / `card-lake-earned-mb-city-gauge` (area 3)<br>11196 / `card-lake-earned-life-clozer-air-win-survey` (area 3)<br>18088 / `seg_ch8_clozer_heal_card` (area 3)<br>9280 / `seg_air_battle_win` (area 3) | 3 / 3 / 3 / 3 |
| 24 | Scene | 36599 / `card-lake-earned-life-takeoff-survey` (area 0) | 0, 1, 2 |
| 25 | Earned chain / Other unmodified / Inherited forge / Relocated-card play | 5447 / `card-lake-earned-mb-subcity1` (area 3)<br>5447 / `card-earned-ch9-subcity1` (area 3)<br>5600 / `seg_ch9_clozer_subcity1_card` (area 3)<br>5599 / `seg_ch9_chained_subcity1_card` (area 3) | 0, 3 / 0, 3 / 0, 3 / 0, 3 |
| 26 | Earned chain / Other unmodified / Inherited forge / Relocated-card play | 5124 / `card-lake-earned-mb-maingate-door` (area 9)<br>5124 / `card-lake-earned-mb-maingate-area1` (area 9)<br>8044 / `seg_ch9_clozer_subcity1_card` (area 9)<br>5300 / `seg_maingate_front` (area 9) | 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 15 / 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 15 / 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 15 / 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 15 |
| 27 | Earned chain / Other unmodified / Inherited forge / Relocated-card play | 8000 / `card-lake-earned-mb-clozer-area5` (area 6)<br>6000 / `card-lake-earned-life-clozer-city-heal-survey` (area 8)<br>8000 / `card-clozer-chained-area0` (area 6)<br>7420 / `seg_ch9_chained_maingate` (area 2) | 1, 2, 6, 7, 8 / 1, 2, 6, 7, 8 / 1, 2, 6, 7, 8 / 1, 2, 6, 7, 8 |
| 28 | Other unmodified / Inherited forge | 30410 / `museum-open-earned` (area 0)<br>30410 / `museum-open` (area 0) | 0, 1 / 0, 1 |
| 29 | Earned chain / Other unmodified / Inherited forge / Relocated-card play | 5084 / `card-lake-earned-mb-street3` (area 1)<br>5084 / `seg_ch9_mb_detour` (area 1)<br>5081 / `seg_ch9_clozer_street2_card` (area 0)<br>5080 / `seg_ch9_chained_stage8_card` (area 2) | 0, 1, 2, 3, 4, 5 / 0, 1, 2, 4, 5 / 0, 1, 2, 3, 4, 5 / 0, 1, 2, 3, 4, 5 |
| 30 | Scene | 52907 / `seg_lake_earned_mb_maingate_omega_through` (area 0) | 0, 1, 2, 3, 5 |
<!-- stagecover: end -->

The `card-attack` New Game replay crosses stage 15 area 2 on the City Hall route.
The overlay loads at pass 74530 and takes its first play input at 74653. The
manifest's endpoint checks land in stage 5 after the return.

Stages 1, 2 and 7 are the title, post-ruin scene and attract/story controller.
See [stage-card stop 1](pc-stagecards.md#stops-and-the-proposed-fix-tasks).
Stage 21 is the epilogue. `st1e` requests stage `0x15`, whose first handler starts
scene `0x4A`. Stage 30 is the ending/credits. `st1b` requests stage `0x1E`, whose
first handler starts scene `0x4C`. The entry-table census found no incoming door
with a destination point for any of the seven scene overlays.

Stage 22 is the Flutter flight. `st1b` and `st13` request area 0 or 2, where
`st16` dispatches scenes `0x31` and `0x32`. Stage 24 is the takeoff from SUPPORT.
`func_80016434` requests area 0, where `st18` dispatches scene `0x30`. The original
entry lists in both overlays have zero door records in all three areas, and the
spare area handlers are empty. A forged Continue at the area 1 spawn (`0,-1,0,0`)
stood at Y −97 in stage 22 and Y −1 in stage 24 without movement, matching the
standing verdicts from the earlier sweep. With UP held from pass 6610 both fell.
By pass 6700, Y was 5213 in stage 22 and 6434 in stage 24. The release story
routes cover the scripted transfers. See [stage-card stops 2 and 5](pc-stagecards.md#stops-and-the-proposed-fix-tasks)
for the PC/Redux comparisons.

Reproduce the table with `.venv/bin/python tools/pc/stagecover.py <results.json>` after a
full `make release-check`. Add `--check docs/pc-playthrough.md` to verify the table.

### Item sources before the uptown boss (P22, m7-pcplay17)

Where the uptown forge's items come from (`story_card.py` preset `uptown`; item n is flag 0x500 + n). Prices are the game's own table
`D_8008FD3C` (u16 per item, read from the user's `ROCK_NEO.EXE` at run time; the life item's price is rewritten from entries 0x84.. by the
gauge maximum when a shop's answer list is built, `Moji_cmd_B8_answer_list_build`). Grants by message use command 0x9A
(`Moji_cmd_9A_sce_flag_set`, flag halfword after it): a scan of the extracted files for `9A nn 05` finds the items below only where listed.

| Item | What | Price | Message grant (0x9A) | Other source |
| --- | --- | --- | --- | --- |
| 0x502 | buster part | 960 | none (one byte match in a movie file, not a script) | shop purchase (`Moji_cmd_BD_apply_shop_price` sets 0x500 + item) or a chest |
| 0x505 | buster part | 340 | none | shop or chest |
| 0x514 | buster part (third-slot set) | 9840 | `SUPPORT.BIN` (the support car's scripts: Roll's development) | shop |
| 0x526 | third part slot | - | `SUPPORT.BIN` (with 0x514) | - |
| 0x523 | life gauge +16 (and a full charge) | 50 (rewritten by gauge) | none | shop only (`Moji_cmd_BD_apply_shop_price`, item 0x23) |
| 0x53A / 0x53B / 0x53C | damage cut n/4, n = flags owned | 950 / 3600 / 12000 | none | shop |

Chests: st00's chest record (`func_80106B10`) gives an item (byte +0xD = 0, byte +0xE the item, flag 0x400 + byte +0xC) or zenny (byte +0xD
negative: `(d & 0x7F) << 8 | e`); the spawn data of the chests before uptown is not decoded. The live card has 30 zenny, so every shop item
above but none of the useful ones is out of reach. **Cheapest earned candidate** at list price: 0x523 (50) + 0x53A (950) + 0x505 (340) +
0x502 (960) = 2,300 zenny, two slots, cut 1/4; untested on the boss (the measured losses are parts without life and cut, P22 above). Next:
decode the chests' spawn entries of stages 0, 3, 4, 5 and 12 and the shops' stock lists (`Moji_list_items` is filled at run time: a gdb dump at
each shop), then route zenny or the chests.

### Healing at chapter 1 (P22, m7-pcplay18)

Every store to the player's life (`PL_WORK.life`, Player_work +0x6E, `Player_life`) in main, from the asm (`sh` to `%lo(Player_life)` or
to +0x6E of the Player_work record; overlay stores to +0x6E of other records are actor fields, not traced one by one):

| Writer | What it does | Open at chapter 1 after the raid? |
| --- | --- | --- |
| `Player_life_charge` (collide_moji_hud.c), from `Moji_cmd_B2_wait_life_charge` | +2 a frame to the maximum fB0: Data's "Energy Charge" ("Life Gauge fully charged. Life Shield repaired.") | **Yes, in the support car** (City Hall area 0). The Flutter's Data is locked in chapters 1-3 (st03 `D_801152EC`). |
| `Moji_cmd_BD_apply_shop_price` (shop purchase), item 0x23 | maximum +16, life = maximum, then `Player_life_charge(1)` | Only with zenny for the life item (P22: 30 zenny on the route's card) |
| `Start_choice_refill_life` (START screen, choice 0: the canister) | moves units from the count `Game_start_count` (shop items 0x24 / 0x25 fill it) into the life | No: needs flag 0x524 (not owned) |
| `Actor_stage_reset` (the player record at a game start) | New Game: life = maximum = 80; a loaded save: life = maximum = the card's +0x1CE | Yes, by Continue from a card (or GAME OVER -> title -> Continue): the life comes back full, the progress since the save is lost |
| `Player_refill_life` (life = maximum), called only by st00 `func_80102058` (state 6) | the first ruin's opening controller | No (stage 0, the opening) |
| `func_8004174C` | the damage (life minus the hit; 0 and `func_8005D98C` at or below 0) | (damage, not a heal) |

**The support car by inputs.** The car is the 0x9CF88 pool's slot 0 (kind 0x11, owner `D_8012B904`) at (896, -769, 1408), heading
3072 (+x). `Actor_seek_target` selects it when CIRCLE is held and one of the player's three probe points (0x50, 0x80, 0xB0 ahead,
`func_800414F0`) falls in its reach box (owner box: local x -48..48, z 96..192, rotated by 3072: world x 704..800, z 1360..1456,
the car's west end) with the box centre (752, 1408) under 0xD0 away; st06 `Stg_facing_check` then wants the player's heading within
0x180 of the car's (yaw 2688..3456, facing +x) and writes `D_800C1B91 = 1` (Game_play_state: state 5, the SUPPORT overlay). pcplay17's
tries faced 0 or 2048 from the north side and missed both tests. From the west end, (630, 1408) facing 3072, CIRCLE: state 5 at
43162. "Talk to Data" (DOWN, CROSS), "Energy Charge" (CROSS): hp 11 -> 96 by 47500; CROSS, "Nothing" (DOWN x3, CROSS), then "Leave":
the first DOWN after Data's menu closes is not taken (50000), the second is (50400), CROSS at 51000: state 3 again by 53000, hp 96.

**Yass and the road (m7-pcplay18).** With hp 96 from the car, `doorroute.py walk --no-fight` on lane3's west path (pcplay17's
`leg1b`) loses about 20 to Yass's records on the way (96 -> 76 by 57600) and the rest at door 1 (8448, -4544), where about six of
the 12 selector-0x33 records gather: fighting there (`--foe-sel 0x33`, the default fight) took hp 37 to 0 by 60300; turning in
place there to face 0 under their hits spoiled the CIRCLE (knocked to (8475, -4307), yaw 644; through on a retry at 59364 with
hp 19, dead on the road by 60444). Turning to face -z earlier, at (1473, -479) (`SHOOT` with `n` 0 as a turn), lets the first CIRCLE
take: the road at 58434 with hp 59 (row 35). **Open:** on the road the walker passes (768, 5232) and then loops round (768, 4700),
knocked about by hits it does not answer (`--no-fight`), hp 59 -> 30 by 63594; the road's door 1 (-3616, 1792) to stage 10
(arrival (2944, 6400)) is not reached. Next: the road's records (their selector, for `--foe-sel` and a KITE leg), or waypoints
round the place, then stage 10's chain (0x26 -> 0x604 -> 0x10, P22 above) and the license scene 0x1A.

**The 2,300-zenny loadout on the uptown boss (m7-pcplay18).** `story_card.py --equipment earned2300` (new preset: parts 0x502 and
0x505 in two slots, the life item 0x523, the damage cut's first flag 0x53A: cut 1/4) on card-attack's save with card-attack-boss's
flags (`build/pc/cards/p18-e2300.mcd`, not committed), then the six Continue presses and a live KITE leg from 5150, as pcplay15:
{"near": 1600, "strafe": "RIGHT"}: boss 4096 -> 1306 (at 11654), player 96 -> dead at 11990 (hits of 8, 8, 23, then 27 -> 0 while
the boss stays at 1306); {"near": 900, "far": 2500, "strafe": "LEFT"}: boss at 3016, dead; {"near": 1600, "strafe": "LEFT"}: 3376,
dead. (Replaying `config/pc_play_attack_boss.press`'s fixed presses instead: dead at 11900.) **The 2,300 loadout loses** on these
three KITE legs; its best (1306) equals pcplay17's two-part trial without the life item and the cut, so the extra 16 life and the
1/4 cut did not change how far the boss goes. The release forge stays `uptown` (with 0x514, third slot, cut 3/4) until a stronger
earned candidate (0x514 needs Roll's development, `SUPPORT.BIN`, P22's table) or another tactic is measured.

### The uptown attack from the unforged card (P18, P22, m7-pcplay29)

**The forged flags are the live route's.** `card-attack-boss`'s eleven flags (0x386 0x38E 0x52D 0x605 0x607 0x608 0x609 0x60B 0x60D
0x610 0x611) are the ones `route-attack_item` had set by 31790 (pcplay15 copied them from its state there). Writer census on the
unforged route (m7-pcplay30, pcplay29 review fix): `pc_game` under gdb on `card-attack` with `config/pc_play_attack_unforged.press`, a
breakpoint on `func_8001DA8C` (the only flag setter in the paths seen) for these eleven numbers, the pass and the callers printed, and the
flag bytes (Sce_flag + 0x70, 0x71, 0xA5, 0xC0..0xC2) read at 5300, 9000 and 31790 plus a watch on byte 0x70 from boot (logs
`build/pc/p30/flags.log`, `f386.log`, `f386b.log`, not committed). On the card (pass 5300, after the load at 4938 by `func_8001D8C0`)
none of the eleven is set: byte 0x70 = 0xF8, 0x71 = 0xBC, 0xA5 = 0x20, 0xC0..0xC2 = 0. Every one is set by this route's own inputs:

| Flag | Writer (function, line: condition) | First set (pass) | Input leg |
| --- | --- | --- | --- |
| 0x60B | st05 `func_80104E08` title_intro_raid_scenes.c:2723 (step 2: mask 0x08000000 of D_80098A58 clear); again `func_80104774` :2501, :2549, :2567 (steps 5, 7/9/11, 13) | 5372 | the attack's opening scene, its texts advanced by the robots file's presses (handlers run through `func_80103A58`'s state table) |
| 0x60D | st05 `func_80104BD0` title_intro_raid_scenes.c:2627 (step 1); `func_80104774` :2502, :2572 (steps 5, 13) | 5550 | same |
| 0x607 | st05 `func_80103B10` title_intro_raid_scenes.c:2030 (state 3: the callback record answers 9); again `func_801044F4` :2414 (step 5) | 7839 | same |
| 0x608 | st05 `func_80104000` title_intro_raid_scenes.c:2235 (step 5: mask 0x08000000 clear); `func_801044F4` :2415 | 8091 | same |
| 0x609 | st05 `func_80104250` title_intro_raid_scenes.c:2330 (step 6: mask 0x08000000 clear); `func_801044F4` :2416 | 8279 | same |
| 0x38E | main `Scene_step_transition` cd_loader.c:3498 (Scene_work's transition of mode 0x0E has ended: flag 0x380 + mode) | 8733 (again 31089) | scene 14's end, the robots file's presses to 8730 |
| 0x605, 0x610 | st05 `func_80116380` leashed_route_actors.c:1600, :1603 (an object's hit counter +0x35C used up, the companion's +0xE bit 7 clear; 0x610 only if not yet set), called from `func_801144D4` | 9528 | the robots file's CROSS at 9528 |
| 0x611 | st05 `Stg_floater_collect` (was `func_80123094`) stage_objects.c:5312 (the item's state 0, its touch) | 31018 | the walk onto the item at (48, 4096) |
| 0x52D | st05 `Stg_step_attack_item_scene` title_intro_raid_scenes.c:1933 (state 3, after `Actor_work_clear(Player_work)`; with 0x620), reached through `func_80103A58` | 31089 | the item scene's end |
| 0x386 | main `Scene_step_transition` cd_loader.c:3498 (Scene_work's mode 6 transition has ended) | **35076** | scene 6 (the item's scene) ends during the boss fight |

So the census is complete for this route: ten of the eleven are set before the boss (31772); 0x386 is not (byte 0x70 still 0xF8 at
31790): scene 6 ends at 35076, after the boss has started, where `route-attack_item` had ended it before 31790. The boss leg below needs
none of them forged. The new route also sets 0x620, 0x621, 0x660 and 0x59 itself (gdb).

**The loadout: none.** The card-attack card already owns the **Splash Mine** (slot 11, 24 energy; earned on the route, pcplay20). The
uptown boss (st05 0x800C3580, life 4096) takes damage per hit row (`func_8011DA0C`, nine rows, mask 0x18000000), and a mine blast lands
on several rows at once: 12..384 per 6-pass sample against the buster's 24 a shot. Energy fills only at New Game (`func_80037534`) or from the save,
so all 24 are kept for the boss. On a flags-only test card (card-attack + the eleven flags, full life 80, no equipment forge;
`build/pc/p29/nf.mcd`, not committed) a KITE leg holding R2 + TRIANGLE ({"near": 300, "far": 925, "turn": 500}) won: boss 0 at
12056, 0x660 and 0x59, all 24 energy used, the player at hp 12 (80 lost: hits of 4..32). The boss charges along x 1024 between z 8448 and
3584 and shoots from range; the mines it runs over do the damage, and a `far` near 900 keeps the player on its line. Of 47 variants
(near 150..1600, far 600..2000, turn 200..1000) one won, one left it at 4 and the rest died with it at 136..4096.

**Life at the boss.** The live route reached the boss with hp 24 (robots 80 -> 24) and the best mine leg from there left it at 1380. The
robots' wrecks drop life cubes: robot 1856's +16 (11300, the old route), **robot 0's two cubes** (+24 at (1852, 3680), the rest at
(1515, 4224): 49 -> 80) after 30 idle steps (an earlier walk-in took a 20 hit from the wreck at once), and **robot 1's one cube** (+16 near
(-351, 4047) when it goes down at (48, 4096)). The item (kind 13 of `Pool_class60_records`) lies where robot 1 goes down, so its spot moves with the
ambush (gdb: (513, 5450) for home (-1000, 5200), (48, 4096) for home (1100, 5000)). Robot 1 from home (1100, 5000): hp 80 -> 45, then its
cube: **hp 61 at the boss**. From hp 45 (16 + 16 legs) the best left it at 12 after the player's death; from hp 61, 32 legs: one win, {"near": 600, "far": 960, "turn": 250}
(the same run at far 1010).

**The route.** `config/pc_play_attack_unforged.press` (the m7-pcplay29 recording described in this sentence is historical: 1,673 presses, revision `65a8064a5`; its inputs unchanged to `d6fab7757`, the last revision before m7-segroute112) (release-check `route-attack_unforged`, from `card-attack`, no forge): the robots
legs to 22257, the cubes, robot 1, its cube and the item (scene 6, boss at 31772, hp 61), then the mine leg: boss life 0 at 35912,
0x660 and 0x59 at 35920, scene 7, the lock flags cleared and the attack controller at 0xFF by 38150 (gdb); end 38200 at (-512, -1, 6400),
hp 11 (pcplay15's forged route: hp 31 at the same place). 1,673 presses; replayed to its end, release check PASS. Re-recorded from 22262 by m7-segroute112 ([P-S112](playthrough/1-forest-cardon.md)): robot 0's second cube left, robot 1 down at 27782 after one hit, its cube walked clear of the Zenny drops, the boss won from hp 80 with three hits: end 38200 at the same place, hp 62, Zenny 45 (1,790 presses).

**Same-card Redux comparison (m7-pcplay30, pcplay29 review fix).** (historical: the pre-m7-segroute112 recording, `config/pc_play_attack_unforged.press` at `65a8064a5`, 1,673 presses, ending at hp 11; the 1,790-press file of m7-segroute112, ending at hp 62, has no Redux comparison) `jev_play.py replay` of that file on the same `card-attack` card,
every pass, PC (`build/pc/p30/jpc/`, 203 s) and Redux (`build/pc/p30/jrx/`, 1,316 s, `--compare`): **first difference at 9949**
(z PC 8731 vs Redux 8766; equal to 9948), in the robots file's first robot leg, where P20's earlier comparisons already split (9,950,
the CPU-time model). 28,253 of 38,200 lines differ. The PC run reaches the file's end (stage 5 area 1, (-512, -1, 6400), hp 11). The
Redux run does not: after the split the first robot's fight goes otherwise (hp 75 at 9406 as on the PC, then hits to 27 by 10089, 0 at
14305), GAME OVER at 14447 and the title/attract follow (stage 0 at 38200). The file is a PC recording past 9949, as are the robots
files it starts from; nothing on the PC side is wrong there (P20). The all-entry release check on pcplay29's tip 21481b253:
`release-check: PASS (191/191 milestones; 377.040s wall)` (farm job dtm0h7d4).

**Historical re-chaining attempt (m7-pcplay29; superseded through the road scene by P-S52).** `route-cityhall_raid`'s presses after the boss (pass > 12164), shifted by 23,744 passes onto this route
(23,742 and 23,744 reach City Hall; 23,746..23,756 do not leave stage 5): scene 7 equal from 35928 (orig 12180), City Hall area 2 at
37800 (orig 13990 + 23,744 = 37734), then the raid's KITE leg (the forged route fights it with the `uptown` buster, 90 a shot, from hp 31)
loses: hp 11 -> 0 by 41400 in stage 6 area 2 at (1049, 1634); GAME OVER and the title follow. The later legs (`route-car_heal_yass`
onward) start from cards made from `card-attack-boss` and were not re-chained. **Gap:** the raid with the New Game buster (24 a shot)
and hp 11, no mine energy left. Next: a raid route for this loadout (its foes' life and the hits taken), or more life before it
(City Hall area 2 is reached before any heal); P-S52 now joins City Hall's full raid and Mayor scene from an ordinary copy of the unforged win. P-S52 also joins the support heal, Yass transfer and road scene by inputs. P-S53 replaces the active road card and both phase-one Woods consumers by inputs. The historical producer for the parked 0x604 downstream chain retains the disclosed `card-attack-boss` forge; see [P-S53](pc-playthrough-segroute53.md).

**The raid from the unforged route (m7-pcplay30): the gap is damage, not only life.** Measured from the shifted preamble
(`route-attack_unforged`'s presses below 35908, then `route-cityhall_raid`'s from 12165 to 13990 shifted by 23,744: City Hall area 2
at 37800, hp 11, max 80). What a player can own by then, from the code and gdb on this route (`build/pc/p30/`, not committed):
- **Zenny 45** at 38190 (`Game_zenny`; card-attack's 20 plus robot 1856's 25 at 11296, the only `Game_zenny_add` call on the route,
  `Stage_effect_pickup_test`'s pickup). Prices from the user's `ROCK_NEO.EXE` (`D_8008FD3C`): buster parts 0x502 960, 0x505 340, cut 0x53A 950; the
  life item at gauge 80 is entry 0x85 - (0xA0 - 80) / 16 = 0x80: **50 zenny** (maximum 96 and a full charge). Nothing is affordable;
  the shop that stocks the life item at chapter 0 is not located either (selling at a shop pays price >> 2, `collide_moji_hud.c:6573`).
- **The support car** is not placed in chapter 0: Game_work +0x78..+0x7A = 0, 0xFF, 0xFF at 38190 (1, 6, 0 after the raid, pcplay18),
  so no Energy Charge before the raid. The Flutter's door (st03 lock slot 8) is locked by chapter 0's entry 0 too, and entries 12-14
  do not open it.
- **Splash Mine energy**: 0 (all 24 spent on the uptown boss; it refills only at New Game or from a save, pcplay29).
- **Life on the way**: every life write on the route (watch on `Player_life`): cubes at 11297, 22472/22500 (robot 0: 49 -> 73 -> 80,
  the second one capped), 30151 (robot 1: 45 -> 61); the boss fight takes 61 -> 51 -> 47 -> 43 -> 11 (the last hit 32, at 35543).
- **The raid's foes** (seven pool records, selectors 0x20/0x23, life 576/768) drop life cubes (+8 seen at full life).
At **hp 11**: 18 KITE variants ({near 400, 700, 1000} x {far 1200, 1600, 2200} x strafe LEFT/RIGHT, `--foe-sel 0x20,0x23`) all
die before the first record falls (one hit of 11 or more, 41,034..45,954). At **full life 80** (a test card saved at 37600 by
`pc_game --save-at` and Continued, a forge used only to measure): the seven records fall with the forged route's KITE legs (hp 80 -> 70
-> 78 with a cube; the last one at 27962 on that card's clock), but the **HUD boss** (life 2496, 24 a shot) wins: 24 KITE variants
(near 600..1800, far 1500..3500, both strafes) leave it at best at 1704 of 2496 (near 900, far 1500, LEFT), the player dead from hp 78
within about 1,500..3,000 passes. So more life before the raid is not enough: the New Game buster with no mine energy cannot win
the raid's boss on these KITE legs. Twelve more (ambush with "rapid" and "fire" 1500/2500 from three homes, closer KITE near 200..500
with far 600..1200, "rush" 600, "turn" 300/600) do no better: the best leaves it at 1512 (near 900, far 1500, turn 300), about 61 % of
its life remaining (984 of 2496 removed); it chases the player and hits for 16. Next: damage for the raid, earned before uptown (zenny for 0x505/0x502 and the life item: a
zenny route, or the chests and shop stock lists still undecoded, P22 item sources), or mine energy left for the raid (an uptown boss
leg that spends fewer than 24). `card-attack-boss` stays the start of the later legs.

### The road and stage 10's boss (P22, m7-pcplay19)

**The road.** pcplay18's loop round (768, 4700) came from its own waypoints: the plain `plan` of the road's door 1 (-3616, 1792)
from (573, 9750) walks straight to the door with `--no-fight` and no hit (stage 10 at 60060, hp 59). The road holds four
selector-0x33 records (life 448, `--foe-sel` over all selectors: `fk=51` alone); the nearest came within 286 units at 59046 and
did not hit. **Stage 10.** The straight walk west from the arrival (2944, 6400) circles below the central wall; lane3's segroute2
PC trace (north to (1451, 9454), then west along z 9454) gets the player below x -0x900 at 60492 (st0a `func_80114268` state 1:
flag 0x26, then the area handler's scene 0x14). Its message at 61910 moves the player to (-3328, -1, 6656), and the
HUD's enemy row names the woods' boss: life 1536 at (-5376, 6656), hits of 8 on the player (hp 49 at 62300, row 36's end).
**The boss is not beaten.** Ten KITE / rush legs (near 250..1600, strafe both sides, rapid, TRIANGLE hold) left its life at 1536
while hp went to 0. A temporary probe of its record (not committed) shows why: the buster's hits land (the hit word at +0x454 reads
0x04000000 while firing from about 430 units), but st0a `func_8010EBE8` (the damage intake) takes life off only when that word
carries mask 0x18000000; any other hit plays sound 0xA3 and does nothing. 0x08000000 is or'ed in by main `Projectile_queue_homing_contact`, the
player's special-weapon shot (its damage from `Weapon_get_slot_hit_value` slot 1). So the boss's death row 8 (`func_80114268`'s flag 0x604 via
`func_8010E254` state 3), then flag 0x10, scene 0x15 and the license scene 0x1A need a special weapon at chapter 1. The card's
`uptown` loadout has none; the same card re-forged with `maingate` (special slot 13) changes the Continue path (the replay ends on
stage 0), so a test needs its own route. **Next:** which special weapon a chapter-1 player can have (Roll's development after the
raid, `SUPPORT.BIN`, P22's item table) and the 0x10000000 writer; then a card or route with it, a TRIANGLE KITE leg, flag 0x10
and back to City Hall area 1 or 4 for scene 0x1A.

### Splash Mine and the woods' boss (P22, m7-pcplay20)

**Test cards.** `pc_game --save-card-from CARD` (new) starts a generated card as a copy of CARD, so a route that Continues from a card
can save on. `config/pc_play_road_stage10_recipe.press` (P-S52 historical rename) from release-check's card-attack-boss, saved at pass 60470 (stage 10, just east of
the x -0x900 line; `--save-card p20-stage10w.mcd --save-card-from <card-attack-boss>`, PC-only, not committed), Continues at
(-1921, -1537, 9293) with hp 96. Three UP presses cross the line at about 5318 and the scene, Tron's message and the boss follow as
in row 36. A save at 62300 (after the scene) Continues without the boss; one at 60100 stopped the PC with SIGSEGV during Continue
(not followed up: the moment is 40 passes after the stage-10 arrival, while the stage is still being set up). Each run below starts
from the 60470 card, the same file for PC and Redux.

**The buster immunity is the game's.** A KITE/rush walk (`doorroute.py walk`, R2+SQUARE from about 350 units) replayed as fixed presses
in Redux (`jev_run.run_probe`, card 1 = that card). Redux reached the boss (HUD row 2's record 0x800C3B24) and its watch of the record
read the hit word +0x454 = 0x04000000 five times while the life +0x6E stayed 1536 in all 267 samples (6900..8500). The same as the
PC (pcplay19's probe and this run): st0a `func_8010EBE8` ignores buster hits. Redux's path left the PC's at about 5600 on the longer
60300 card's walk (the walker's detour), so the short 60470 start was used for every comparison.

**Which special weapon at chapter 1.** Roll's Item Development scans the support overlay's table `Support_develop_recipes` (records of up to
three part flags 0x500 + byte; all owned: they are cleared and flag word + 0x2F4 set); Roll's message file
(`SUPPORT.BIN`, `STFF_FD.MSG`, entries 0x28..0x32) then clears that flag and sets the weapon's flag 0x4C0 + slot. Decoded locally (names from
the executable's item table `D_8008CBA4` and the messages; no bytes kept):

| Slot (flag) | Weapon | Parts (flags) |
| --- | --- | --- |
| 2 (0x4C2) | Machine Buster | Blumebear Parts (0x55B) |
| 3 (0x4C3) | Powered Buster | Cannon Kit (0x559) |
| 4 (0x4C4) | Drill Arm | Blunted Drill (0x562) |
| 5 (0x4C5) | Grenade Arm | Grenade Kit (0x55A) |
| 6 (0x4C6) | Spread Buster | 0x566, 0x567, 0x568 (Old…, Ancient…, Arm…) |
| 7 (0x4C7) | Vacuum Arm | 0x55E, 0x55F, 0x560 (three Broken… parts) |
| 8 (0x4C8) | Active Buster | Guidance Unit (0x563) |
| 9 (0x4C9) | Blade Arm | 0x564, Pen Light (0x565) |
| 10 (0x4CA) | Grand Grenade | Bomb Schematic (0x561) |
| 11 (0x4CB) | Splash Mine | Mine Parts Kit (0x558), not through the table: `STFF_FD.MSG` entry 0x1E (sets 0x46 and 0x4CB, clears 0x558 and 0x5D8) |
| 12 (0x4CC) | Shield Arm | 0x55C, 0x55D (Mystic…, Marlwolf…) |
| 13 (0x4CD) | Shining Laser | 0x569, 0x56A, 0x56B |

The Mine Parts Kit is the junk store man's reward for the sub-gate rescue (stage 4 `ST04_00.MSG` entries 0x2F/0x30: "take this as
a reward", then flag 0x558), and entry 0x1E is Roll's talk at the Flutter that sets 0x46 (row 23). So **Splash Mine is earned on the
route by inputs**: the card-attack-boss card (and the 60470 card) owns 0x4CB with slot 11 chosen, armed and allowed (image +0x1D8 /
+0x1DA = 11, +0x1DE = +0x1DF = 1), levels 0/0/0/0 and 24 energy. No forge was needed. The other weapons need parts whose sources
(chests, drops, shops) are not mapped. Only Bomb Schematic (0x561, `st03_05.msg`) is granted by a message among the parts searched. (m7-pcplay50 found more message gifts and every chest: "Special-weapon development and enhancement" below.)

**The boss's two phases.** Stage 10's messages (`ST0A_00.MSG`) are Tron Bonne's lines: "Your little pea shooter won't even…",
"I told you it was no use", "close the hatch", "AAAAAH!", "WHAT?! But…", and entry 0xA's mission "Showdown with Tron Bonne". The
code agrees. `func_8010EF3C` sums the hit words of six part slots (+0x4D0 + 0x10k, mask 0x38000000) off the part gauge at +0x486
(1536). When it empties, the record goes to handler 10 (`D_80116218[10]`, `func_8010DC08`) and f440 gets 0x4000. Each frame
`func_8010C0A0` has two such branches: with f440 0x400 it reads byte 0xB of the enemy's parameter entry (`Stage_class_40_kind_table[f02]`), with
0x4000 byte 0xF. When the life +0x6E stays above 0 after the subtraction, that byte comes straight off +0x6E and the mask is cleared;
otherwise `0x10000000 | byte` is ORed into the hit word +0x454 and the mask stays. `func_8010EBE8` (mask 0x18000000) is a separate
path, called only when f440 bit 0x04 is set. So "no special hit on the main record" alone does not explain an unchanged life after
the break: the parameter byte and the later flag transitions are not yet checked. A temporary PC probe (not
committed) and a Redux watch on the same card and presses (`p20-mine3`: walk to (-5480, 6780), R2+TRIANGLE when the boss is within
1500) agree. The mines' explosions land on the parts (0x10000000, `StgFx_step_effect`'s effect records), and the part gauge falls
1536 → 1116 → 468 → 0 (PC 8420..8450; Redux 1536 → 1408 → 1204 → 672 → 84 → 0, 8436..8460) while the life stays 1536 and Tron's
lines run (msg slot 4). After that, on the PC the main record took only buster hits (0x04000000). About 200 TRIANGLE presses went out
against 24 energy, and the player died at 12968 with the life still 1536. **Open:** the second phase. Mine energy may run out
before it, so the next tries are: refill (Roll, or the energy items), lay mines only after the gauge breaks, aim at the main body
(the open hatch), and the 0x400 path (handler 5 `func_8010DAA8` from state 3 with f0F mask 4). Then 0x604, 0x10, City Hall and scene 0x1A.

### The Continue crash, the save-card start and the boss's second phase (P22, m7-pcplay21)

**The 60100 card's Continue crash: a bad save, fixed.** Redux on the same card and presses also stops (CPU exception at pc
0x80053CC4, in `Moji_run_windows`, frame 108035): the card is bad, not the PC's Continue. Its file has no "SC" header, location byte
0x22 and bad checksums: `pc_game --save-at` built the image in `Cd_sector_ring`, and `Card_file_write`'s VSync (`func_80064A7C`) let
the stage load's streaming read refill that ring before the write. The Continue list then copied a garbage location label holding
command 0x91, whose empty-stack return set the reader to 0 (the PC faults there, the PS1 reads RAM). `save_now` (src/pc/game/pc_main.c)
now writes from a copy; the regenerated 60100 card has its header, location 0x0A and good sums, and Continues
(`test_a_save_while_a_cd_read_streams_keeps_its_image`). No player can save during a stage load, so the game's code is unchanged.

**Historical P22 card and measurements below.** P-S53 replaces the active phase-one files and their start card; their current input bodies and endpoints are described in [P-S53](pc-playthrough-segroute53.md). The following passes and loadout refer to the old recordings.

**The old legs' start card is a release-check entry.** Now named `card-road-stage10-604-recipe` (generated, `start: card-attack-boss`) replays
`config/pc_play_road_stage10_recipe.press` (P-S52 historical rename) from that card and saves at 60470 into a copy of it (`pc_game --save-card-from`, which
release_check passes for a generated card whose start is a card); the result is byte-identical to the hand-made 60470 card.

**Phase 1 with the buster.** `config/pc_play_woods_boss_gauge.press` (`route-woods_boss_gauge`, from that card): the walk to
(-5480, 6780), then a KITE leg (near 500, rush 900, far 1200). Locked-on buster shots land on the six part slots (+0x4D0 + 0x10k,
0x0800005A, 90 each) and take the part gauge +0x486 down; it is held at 1 while f440 has 0x2000 and breaks (0) at about 13370.
End 13400: hp 5, the boss's life 1536. Redux, the same card and presses (`jev_play.py replay`, card-road-stage10's card): the
same to pass 6566; first difference 6572, the leg's first walking press (`RIGHT+DOWN` at 6566, then `UP+RIGHT`): z PC 9535 vs
Redux 9567, one frame of the run (32 units). The fixed presses then lose the walker's path on Redux (end: (-3789, 8476), hp 25,
no boss), so the gauge break itself is PC-only evidence; the one-frame start offset of the first move is open.

**The second phase: the Servbots' bombs (mechanism, not routed).** After the break the boss's life falls only through f440 0x400
(parameter byte 0xB = 255 per hit; the 0x4000 path's byte 0xF is 0). 0x400 is set by state 1 of handler 5 (`func_8010DAA8`), which
the boss enters from f09 = 3 when its f0F has bit 4. That bit is set by a Servbot (st0a `func_80104030`, handlers `D_8011597C`) that
spawns on the boss carrying a bomb (f328 0x20): when it is hit (`func_8010490C`: hit mask 0x38000000 with f328 mask 8, enough to
reach its kind row's byte 0x29) its hit reaction `Stg_step_servbot_hit_reaction` drops the bomb into the boss. A gdb injection (diagnostic only:
0x08000040 into the first Servbot's hit word at vbl 15627) confirms it: deliver at 15641, handler 5 at 15913, life 1536 → 1281 at
15985; about 7 such hits empty it. Buster shots carry 0x08000000 (`Projectile_queue_homing_contact`), so a buster hit on a Servbot counts, but on the
routes tried no shot reached one: they spawn at y about -740, 200 units from the boss's centre, and buster shots home vertically only
on the lock target (`func_80043A8C`), the nearest near-object within 2000 (`Nearobj_pick_nearest`, `Nearobj_target`), which in these runs was
never a Servbot. **Open:** a leg that locks on to (or stands under) a bomb-carrying Servbot within about 30 frames of its spawn
(15625, 16610, 17308, ... on the mine leg), then flags 0x604, 0x10, City Hall and scene 0x1A.

### Life at the woods' boss and the Servbots (P22, m7-pcplay22)

**Historical P22 life measurement (the current mine file is replaced in [P-S53](pc-playthrough-segroute53.md)).** `config/pc_play_woods_boss_mines.press` (release-check `route-woods_boss_mines`, from `card-road-stage10`'s card):
the gauge file's presses to pass 7100 (fight start, hp 96), then mines (R2+TRIANGLE) while within 1200 of the HUD boss, backing off
under 400. The part gauge breaks (handler 10, Tron's line in message slot 4) at pass 7624 with hp 88, against 13370 with hp 5 on
the buster route; end 7700 at (-5797, -1, 6979), hp 88, the boss's life still 1536. Same-card Redux comparison (`jev_play.py replay --compare`, every pass): first difference 5091, the stage start (gmode PC 3, Redux 2):
Redux runs one pass behind from there: with a one-pass shift every state field is equal for PC 5091..7033 against Redux 5092..7034
(the pcplay21 6572 offset is this one). After that the shifted lines still differ at seven passes before the fight: the text counter
(`txt`) at PC 7034, 7035, 7051 and 7113, the CD state (`cd` 14 vs 15, with `txt`) at 7052 and 7053, and at 7114 PC shows message 1
(`txt` 1389918) where Redux has none. The live presses from 7100 then land a frame apart; on Redux too the mines break the gauge (message 16 at 7625, one pass
later), and the end is (-5894, 6755), hp 80 (one hit more).
After the break, standing still or circling, the boss's mortars (sub 4) drain the player by about pass 12000.

**Phase 2: what was measured (PC, a scratch probe, not kept).** Bomb carriers are pool kind 0 with fm 258 (f08 1, f09 2) and group
`+0x328` 0x2E → 0x3E; bit 0x20 clears at the throw, about 28 frames after the spawn (`func_801043F8`: rise 11, turn, wait 15, throw).
They spawn 75..100 units from the parked boss's centre (bm 259), at y -740, usually on the far side from the player (boss→Servbot vs
boss→player about 180°). A Servbot is a lock target only while its near record's object word (+0x340) has bit 0, set only when its
projection is in the screen's centre window (`func_80034EB8`: x 0x83..0xBD, depth below 0x500); the lock (`Nearobj_target`) came 10..18
frames after the spawn. A buster press (R2+SQUARE) sets fire 2 frames later and the shot appears about 9 frames after that at y
about -105, climbing about 80 a frame and living about 9 frames (reach about 900). In every timing tried (lock-then-fire offsets 2..8,
continuous fire, stances 400..750 from the boss, running to the far side when the boss parks), the shot was created 1..5 frames
before the throw and vanished short of the Servbot (fd, `+0x332`, stayed 0): no deliver, life 1536 throughout.
**Open:** a hit needs a shot already in the air when the lock lands, or a stance that puts the spawn point on screen before the
spawn (a jump, or the camera turned to the boss's far side); then flags 0x604, 0x10, City Hall and scene 0x1A.

### The woods boss's second phase: the loop, and why a ground shot never reaches a bomb carrier (P22, m7-pcplay23)

Live trials from `route-woods_boss_mines`'s end (pass 7700, same card), a scratch driver and a scratch probe (boss handler and
state, f0F, f440, the part words, the Servbot records of `D_8009F108`, the player's shots in `Pool_child_effect_records`, the aim pitch +0x108
and camera mode `Camera_shot_pitch_enabled`; none committed). Evidence under `build/pc/p23/` (a1, r300/r400, sd0/sd1, v620..v780, w500..w700,
x800..x900, f1/f2, t1/t2).

**The loop, from the code** (st0a `woods_boss.c` boss frame, `near_actors.c` Servbots, `StgFx_step_effect` effects):
1. After the gauge breaks (handler 10) the boss cycles about every 350 passes: handler 6 (wait), 4 or 2 (attacks: the mortars,
   about 12..18 hp each), then handler 3 (parked, hatch open). In handler 3 state 4 one Servbot spawns (pool kind 0, f08 1,
   f09 2, group +0x328 = 0x2E: hit checks on (4), damage counts (8), bomb carried (0x20)), measured at 8144/8558/8906/9256...
2. The Servbot (`func_801043F8`) walks 10 frames on the hull top (y -740), turns to the player, waits 15 frames and throws
   (0x20 clears) about 28..30 frames after the spawn, then walks back and leaves. The thrown bomb hits the player (hp 53 -> 35).
3. f0F bit 4 has exactly one writer: state 2 of `Stg_step_servbot_hit_reaction`, reached through `func_8010490C` when the
   Servbot's hit word +0x33C has a bit of 0x38000000 while f328 has 8, and only if the bomb is still carried (0x20). The
   accumulated +0x332 must reach the kind row's byte 0x29 (30; it counts down 1 per frame) unless the word has 0x20000000.
   Buster shots carry 0x08000000 (`Projectile_queue_homing_contact`), mine explosions 0x10000000 (`StgFx_step_effect`), and only `StgFx_step_effect`'s
   kind-0, flags-6, f0F-0 effect carries 0x20000000 (0x31000000). Nothing else sets the bit: not a bomb landing, not a bomb
   thrown back, not the boss's own attacks (0x04000000 / 0x04080000 are not in the mask), not a lock-on.
4. At the end of handler 3, f0F bit 4 sends the boss to handler 5 (f440 0x400: life -255, byte 0xB of its parameter entry);
   otherwise to 6 and the cycle repeats. Seven deliveries empty the life of 1536. No aim-free path was found in the approaches
   tried (mines from the ground, buster shots at the stances below); the code proves only that a delivery needs a hit of class
   0x38000000 on a bomb-carrying Servbot. Whether a mine's explosion volume (`StgFx_step_effect`, radius `f38.w / 2`) can ever
   reach the carrier at y -740 was not measured, and homing or lobbing special weapons are untried: both stay open.

**Why the buster misses** (measured):
- The buster here (`bi` 7.2.2.1): range `func_80037634(pl, 1)` = 26 frames at 100 units a frame (reach 2600), so reach is not it.
- Only one shot lives at a time: firing again removes the previous shot. pcplay22's continuous fire killed every shot at age 6..7.
- A locked shot gets byte +3 = 0x80. (pcplay23 read its target words +0xBC/+0xC0 as 0 and concluded it does not home; that
  was the probe reading them at the pass boundary, after `Nearobj_project_and_clear_vertices` clears them. The shot does home: m7-pcplay25, below.)
  With R2 the pitch follows the lock target's elevation from 0 in growing steps (4, 8, 12, ...: about 15 frames to the
  clamp 0x1C0, about 39 degrees); without a target R2+DOWN raises it the same way (R2 alone first: R2+DOWN while running walks).
  The lock lands 8..12 frames after the spawn, inside the 1280 depth window only.
- Below the clamp the shot dies on the boss: flat shots on the six part spheres (radius 0x40, height 128, +-320 along the body
  axis `byaw + f42`; bp 0x08), raised shots in mid-air with no part hit: 46 deaths at age 3+ over the runs lie 179..467 from the
  boss centre at heights 105..689 (689 at 180), one body volume (roughly a sphere about 450 across centred about 275 up),
  whose top the carrier at y -740 barely clears. From the ground at any stance tried (R 300..1500, the body's side, its axis) no
  shot reached a carrier: +0x332 stayed 0 in every window, the boss's life 1536 throughout.

**What a hit needs** (not routed; it is the aim search the brief says to stop at): a straight shot that passes above that
volume, so a nearly level line at the carrier's height, or a long one: from about 1500+ out (beyond the lock's depth, so a manual
pitch near 0x110 with R2+DOWN and the yaw to the carrier's throw spot within about 1 degree; R2+LEFT/RIGHT and R2+DOWN both
accelerate, so single taps), fired at spawn + 10..12 to arrive before the throw at spawn + 28..30. Other candidates, untried:
a jump shot from the boss's rear (does the hatch side put the carrier on the near edge?), a homing or lobbing special weapon.
**Open:** the second phase, then flags 0x604, 0x10, City Hall and scene 0x1A.

### The woods boss's second phase: the jump shot and the frame-exact aim (P22, m7-pcplay24)

Live trials from `route-woods_boss_mines`'s end (pass 7700, same card), with pcplay23's scratch probe and a scratch driver (none
committed; evidence under `build/pc/p24/`). No delivery was made: +0x332 stayed 0 and the boss's life 1536 in every run.

**The jump shot is not a route.** CROSS with R2 held does not jump (j1). A plain CROSS jump peaks about 142 up, 7 passes after
the press, and a shot fired in the air flies level from y -216 (j2): the pitch is 0 in the air, and R2's pitch is lost with the jump
(j3). The carrier stands at y -740.

**What a hit needs** (code and measurement):
- The target. The Servbot's hit sphere is 0x28 above its feet with radius 0x28 (`near_actors.c`, the `func_800341BC` call at the
  end of its frame), so a shot must pass within about 40 of (stance, y -779), plus the shot's own radius.
- Where and when. In handler 3 state 1 the boss turns by exactly +-512 over 16 passes: -512 on five cycles, +512 on one (ring 900,
  cycle 1). The carrier spawns 196 from the centre at the turned yaw + 0x800 (the hatch), 40..41 passes after handler 3 starts (E).
  It walks to its stance 76 out on the same bearing by E+51..58, and throws (0x20 clears) at E+65..73. The discovery table below
  takes the stance from the carrier's record and does not predict it.
- The shot. It appears 4 passes after R2+SQUARE at y -105, moves from +6 at 100 a pass along yaw and pitch, and lives 26 frames.
  So the useful horizontal reach is about 2000..2100 at a pitch near 20 degrees: at D 2430 the shot expired 210 short (k800).
  Arrival is the press + 6 + D/96 passes.
- The aim. A hold of n passes turns the yaw by 2n(n+1) (R2+LEFT/RIGHT or L1/R1) and the R2 pitch by n(n+1) (R2+DOWN/UP), with a
  2-pass lag after release. The minimum hold of 4 gives steps of 40 and 20. Releasing R2 sets the pitch back to 0. One hold
  plus a counter-hold, planned, reached yaw within 2 and pitch within 2..9 (q1, n790, o830).
- The hull. Shots are tested against the boss's model (`func_80051B68`). Two aimed far shots from the side away from the hatch
  (D 1469 and 1932, aimed at the stance) died between r 215 and r 125 from the centre at y 675..709. A shot at r 211, y 712,
  survived. A line from the side away from the hatch therefore meets the hull before the carrier's sphere; a line from the hatch
  side crosses only the hatch edge.

**Where the hatch is.** In the passive discovery runs (rings around the boss, out of the bombs' reach), the hatch faced 90..180
degrees away from the player at E: the boss drives away in handler 6 and parks with its hatch toward its travel. ang is the
player's bearing from the stance against the hatch axis.

| ring | E | handler 6 from | stance (carrier) | hatch axis | player at E, distance to stance | ang | hp |
|---|---|---|---|---|---|---|---|
| 1950 | 8104 | 7983 | (-5356, 6871) | (0.65, -0.76) | (-7031, 8119), 2089 | -176 | 88 |
| 1300 | 8104 | 7983 | (-5356, 6871) | (0.65, -0.76) | (-6255, 7904), 1369 | 180 | 82 |
| 1300 | 8566 | 8445 | (-7413, 7622) | (-0.18, -0.98) | (-8226, 8623), 1290 | 130 | 82 |
| 1300 | 9210 | 9089 | (-6629, 7907) | (0.93, -0.37) | (-7960, 8448), 1437 | -180 | 82 |
| 900 | 8104 | 7983 | (-7395, 7767) | (-0.97, 0.24) | (-7603, 6885), 906 | -90 | 76 |
| 900 | 9174 | 9053 | (-7497, 5679) | (-0.85, 0.52) | (-6643, 5183), 988 | 179 | 54 |

**The frame-exact plan, tried.** A run that knows E and the stance from a discovery run can walk to a hatch-side stance, aim
before E and fire at a set pass. Moving once handler 6 had begun left E and the boss's pose unchanged on the 1950 ring (q1, start
7980: E 8104, same pose). Starting at 7900, before handler 6 began, moved it (q2). On the 900 ring, walking to the hatch side of
cycle 1 from 7990 sent the boss to handler 2 at 8020 (its attack), and there was no handler 3 at 8104 (o runs). From 8050 the
player was pushed off the stance and handler 3 still did not come at 8104. Both far-side shots (q1 aim not finished by the fire
pass, m runs) missed for the hull reason above.

**Open:** a cycle whose stance can be reached on the hatch side without changing the boss's choice. Candidates are a discovery
behaviour that leaves the player near the boss's travel direction, or a walk that stays out of the boss's front. Then the planned
aim (stance D 900..2000 on the hatch side, fire at arrival - 6 - D/96), seven times; a same-card Redux check of the first hit;
flags 0x604, 0x10, City Hall and scene 0x1A. Mine explosion reach and homing or lobbing weapons (pcplay23 review) are also open.

### The woods boss's second phase: the locked shot homes, the same on Redux (P22, m7-pcplay25)

**The target words, PC and Redux.** The lock is the near-object table (`src/main/nearobj_table.c`, `nearobj_slots.c`). A shot
fired with a lock row takes a slot (`Player_start_hit_effect` -> `Nearobj_slot_take`): bit 31-k of `Nearobj_slot_mask`, the shot's PS1 address in
`Nearobj_slot_records[k]`, the same bit in the target's mask word (the Servbot's +0x340, the word after its hit word +0x33C), byte +3 =
0x80. Every frame the Servbot registers its hit sphere (`func_800341BC` at the end of `near_actors.c`'s frame) and, for each
slot bit in its mask, copies that sphere's centre into the slot's shot at +0xBC (x, y) / +0xC0 (z). The shot's step
(`func_80043A8C`) steers toward it while byte +0xB is below 9, and `Nearobj_project_and_clear_vertices` zeroes both words later in the frame.
So the words are 0 at every pass boundary on both backends. Measured the same way on both, with no PC bug:
- PC (gdb breakpoints on `func_80043A8C`, `Nearobj_project_and_clear_vertices`, `Nearobj_slot_take`; a cut of pcplay23's r300 presses, card
  `card-road-stage10`): slot 0 taken at 8169 by the shot at 0x800BFB20 for the row 0x9F444 (the hit word +0x33C of the Servbot at 0x8009F108);
  at the shot's steps 8171 and 8172 +0xBC/+0xC0 = 0xFCF5E320 / 0x00001E2B, the carrier's sphere (-7392, -779, 7723).
- Redux (`jev_play.py replay --wwatch` on `Nearobj_slot_mask`, `Nearobj_slot_records`, the shot slots' +0, +0xBC..+0xC3, the same card, a
  hold-R2 file firing every 24 passes): at 8571 `Nearobj_slot_take` sets `Nearobj_slot_mask` 0x000000FF -> 0x800000FF and
  `Nearobj_slot_records[0]` = 0x800BFB20 (pc 0x80035490, 0x800354A8), byte +3 = 0x80 (pc 0x8003579C). From 8572, every pass:
  `func_800341BC` (pc 0x800342DC / 0x800342E4, ra 0x801043A0 in the Servbot frame) writes 0xFCF5E0C9 / 0x000019B3, then
  `Nearobj_project_and_clear_vertices` (pc 0x800355AC / 0x800355B8) writes 0 / 0.
The two runs are not one game state (by 8100 the PC is at (-6993, 7867) and Redux at (-7555, 6078): the r300 presses come from
a PC live driver), so this is the mechanism on both, not one pass compared.

**Homing shots at the boss** (scratch driver and pcplay23's scratch probe, neither committed; `build/pc/p25/`): R2 held at a
ring of 1000..1250 from the boss, fire on the carrier's lock. Each locked shot curves toward the carrier and dies on the boss's
body at age 7..8, 240..483 from the centre at y -384..-545 (12 locked shots in g1000p, g1150p, g1150, h1000, h1150). The carrier's
f332 stays 0 and the life 1536. At all 12 fires the player stood on the side away from the hatch (ang 179..180 against the hatch axis): the
boss parks with the hatch turned away (pcplay24). A driver that runs at handler 3's start to a point 950/1100 out on the hatch
bearing (c950, c1100, k900..k1200) reached the hatch side twice (c950: ang -28 at 8155, 937 out; c1100: ang 28 at 8825, 927 out). In c950 the shot fired on the
lock's own pass went out unlocked, and the locked one at 8181 (after the throw) died at age 0 about 60 from the player; in c1100
the locked shot died at age 1, 98 from the player ((-4971, -169, 6504) against (-4879, 6450); gdb replay, its step had the
target words set), so something next to those stances stops them. What it is was not identified, and the k runs' refire rule was
broken (it fired every pass). No delivery: f0F bit 4 never set.

**Open:** a hatch-side stance whose first 100 units are clear (what stopped the 8155 and 8825 shots); then one homing shot per
cycle, seven deliveries, a Redux check of the first; then 0x604, 0x10, City Hall and scene 0x1A. Mine explosion reach and
lobbing weapons stay open.

### The woods boss parked: mine reach ruled out, a disclosed 0x604 forge, flag 0x10 by inputs (P22, m7-pcplay26)

**Mine reach (ruled out).** Measured on `route-woods_boss_mines` (same card; gdb on `func_800341BC` and `StgFx_step_effect`, and
pcplay23's scratch probe applied and reverted; evidence `build/pc/p26/mx2.txt`, `my.jev`):
- A Splash Mine is a shot-pool record of kind 139. It leaves the hand at y -55, moves 40 a pass and falls: -55, -53, -49, -43, -35,
  -25, -13, -9, then it rests on the ground at y -1, about 255 ahead. It never rises.
- Its blast is `StgFx_step_effect`'s kind-1 effect (shape 0x4000, class word `D_80097DDC[f0D] | 0x10000000` = 0x1000000C) at the mine's
  own position. Its radius argument grows 0, 37, 72, 105 ... 300 over 16 passes, then the blast ends.
- `func_800346AC` tests two near-object records as spheres (centre distance against the sum of the radii).
- The bomb carrier's sphere is 0x28 above its feet with radius 0x28, at y -779. In the probe logs checked (pcplay23 r300 and
  a1, pcplay25 c1100 and g1150) every carrier stood at y -739 or -740 (the hull top) in every line.
- So a blast reaches at most about 55 + 300 + 40 = 395 above the ground, against the 739 it needs. That holds for any spot where a
  carrier walks: a mine never lands on the hull, and the carrier never comes down while it holds its bomb.

**The boss is parked.** The second phase needs seven hits of class 0x38000000 on a bomb-carrying Servbot.
- Tried in pcplay20-26: buster shots from the ground at stances 300..1500 (pcplay23, they die on the body volume); the jump shot
  (pcplay24, it flies level from y -216); frame-exact aimed far shots (pcplay24, the hull blocks lines from the side away from the
  hatch); homing shots from 900..1250 (pcplay25, they die on the body, or near the two hatch-side stances reached); mines (here,
  out of reach).
- Left: a hatch-side stance whose first 100 units are clear, reached without changing the boss's choice (pcplay24/25), and
  lobbing special weapons, none owned on this card.
- The legs past it go on from a disclosed forge.

**Which flags the defeat writes (from the code).** The boss's death state, st0a `func_8010E254` state 3, sets scene flag **0x604**
and no other flag. It also calls `func_80052528` and `Hud_row_remove_object` on the record and sets the record's state words.
The rest follows in the stage's own code:
- the controller `func_80114268` (state 2) waits for 0x604, locks the player (fBD 0x40) and stops the messages;
- state 3 starts fade 0xE; state 4 waits 0x2E counts; state 5 sets **0x10** once `Fade_timer` and `D_80098788` are 0;
- the area handler (`text.c` `func_8010058C`) then requests sound 0x15.
A diagnostic gdb kill confirms the order (not a route: the boss's life set to 200 and one hit word 0x08000040 written into the
first carrier, on `route-woods_boss_mines` from 7700; `build/pc/p26/kill.txt`):
- 0x604 at 9237, fade 0xE at 9239, 0x10 at 9285, fade 7 at 9332;
- the player is placed at (-4736, -1, 7808), and flag 0x395 is set at 10842.

**The forge.** `card-woods-boss-604` (release-check, generated, `chain: copy`) Continues `card-road-stage10`'s card with
`config/pc_play_woods_forge.press` (its six Continue presses). It saves at 5150 at the card's own spot, (-1928, -1537, 9171), and
then sets **only 0x604**. Flag 0x26 stays clear, so the boss's spawn list (`func_8010058C` state 0) and the controller still run.

**Flag 0x10 by inputs.** `config/pc_play_woods_after_boss.press` (release-check `route-woods_after_boss`, from that card): the
Continue, then a `doorroute.py walk` toward (-2700, 9454), cut at 8490 (523 presses, all down on replay). gdb on `func_8001DA8C` /
`Fade_start_task` (`build/pc/p26/ab.txt`):
- x below -0x900 at 5174: 0x26 (and 0x7E1, 0x7C1); with 0x604 already set, fade 0xE at 5176 and **0x10 at 5222**;
- the boss's intro still plays (its list was spawned at the load): it moves the player into the arena at (-3328, -1, 6656), with
  a message and the HUD life 1536, and sets 0x394 (6978, as on the mines route at 7118);
- then the post-defeat sequence as in the diagnostic kill: fade 7 at 7025, the player at (-4736, -1, 7808), its message closed
  by 8490, 0x395 at 8535.
- End 8700: stage 10 at (-4736, -1, 7808), hp 96, no message.
The forged order differs from a real defeat in one way: the boss's intro plays after 0x10 instead of before the fight.

**Redux, the same card and presses** (`jev_play.py replay --compare`, PC `build/pc/p26/jpc/probe.log`, 6-pass lines from 5100):
Redux's run (`build/pc/p26/jrx/`) has the same end: stage 10, (-4736, -1, 7808), hp 96, no message.
- First difference at **5166**, the first walking press: x PC -2038 vs Redux -2069, z 9183 vs 9195 (Redux one step further). The
  positions are equal again from 5178.
- Then the intro's fall into the arena, 6432..6516: y, z and yaw a few passes apart (z PC 7073 vs Redux 7033 at 6504).
- The text counter is 7 bytes apart from 6606, `rand_calls` 1 apart from 6978 (the 0x394 pass), and `stun` differs on one line (8052).
- 171 of 601 lines differ: 107 of them `rand_calls` only, 43 `txt`. Position, stage, hp and message differ on only 16 lines.

**After the scene (not routed).** From about 8535 the d-pad moves the player 32 units a pass along fixed axes:
- UP is -x, DOWN is +x, RIGHT is +z, and the yaw stays at 1024;
- the walker's yaw-based steering loses its points there (it wandered to (-3551, 5391) by 9500);
- the arena (y -1) lies below the east side (y -1537), where door 0 (3008, 6400; CIRCLE facing 3072) leads to the road.
What this mode is, and the way out of the arena, were open (answered by m7-pcplay27, next section).
**Open:** the boss's second phase by inputs (above).

### Out of the woods pit: ledge climbs, the stage's exit step, City Hall and chapter 2 (P22, rows 36-37, m7-pcplay27)

**The mode after the scene is ordinary play.** gdb at 5170 and 8720 (`build/pc/p27/b.txt`, `c.txt`):
- the player's bytes +8..+0xF are the same at both passes (kind 1, f09 2, f0A 4), and there is no lock-on (+0x76, +0xBC, +0xC0 are 0);
- the d-pad is relative to the facing (UP forward, DOWN back, LEFT/RIGHT side-steps) and L1/R1 turn (R1 held 30 passes: yaw 1024 to 2572);
- pcplay26's "fixed axes" are the facing 1024, where UP is -x.
Redux with the same presses (`build/pc/p27/t1rx/`) moves the same way; the first difference is 8810 (x -4672 vs -4704, one pass of a stop).

**The pit.** A height map from the game's ground probe (`Map_ground_height`, gdb at 8720, a 64-unit grid at probe heights -1 to -1537,
`build/pc/p27/map10.json`; the recipe of rows 21-25):
- the floor (y -1) runs from x about -7900 to -3100 and from z 3600 to 8600;
- every rim rises 192 or more: the south terraces in steps of 192 (-193, -385, -577, -769), and the east stairs at x -3584..-3136;
- the stairs are four sloped blocks from z 7168: 204 above the floor, then a riser of 215 before each next block, the top (-1537) at z 9216;
- a jump peaks 174 above the floor (pass by pass, CROSS held 40);
- the stage has two doors, both at y -1536: door 0 (3104, 6400) to the road and door 1 (-6704, 6280).

**Ledge climbs.** A jump at a riser leaves the player hanging at its ledge (y -41 below the first step's -204), and UP climbs onto it.
The route (`config/pc_play_woods_exit_license.press`, release-check `route-woods_exit_license`, from `card-woods-boss-604`):
- route-woods_after_boss's presses to 8490, then from 8700 LEFT 30, DOWN 40, RIGHT 20 to (-3424, -1, 7135);
- RIGHT+CROSS at 8812 (hanging from 8840), UP at 8950: on the first block (y -216) by 8980;
- three times UP 14..16 to the riser, UP+CROSS 30 (hang) and UP 4 (climb): y -600 at 9070, -984 at 9170, -1368 at 9270;
- the top, (-3424, -1537, 9248), at 9310.

**The stage's exit step.** st0a `func_801143F8` (the second scripted step, `D_80116594[1]`) waits for the player's x to reach -0x7CF.
It then locks the player (fBD 0x40, kind 3), calls `func_80053A08 (0, 0xB)` and fade 0xA, and writes the next stage bytes
(`Stage_request_stage` = 7, `Stage_request_entry` = 5). By inputs:
- a `doorroute.py walk` north and east along z 9440 (kept to 9420) reaches x -1960 at about 9400, where a message opens ("The mayor say...");
- CROSS every 40 passes from 9440 answers the messages;
- stage 7 area 5 (window 0x1A), the Bonnes' scene: flags 0x19 and 0x396 at 11342;
- stage 6 area 4 (City Hall, window 0x19), the Mayor: 0x23D, 0x7E4, 0x1FF and 0x13 at 11458..11460, then the talk;
- **0x52B at 13409; the chapter increment (`Game_advance_pending_chapter`) and 0x39A at 14800**, on the CROSS that closes the Mayor's dialogue (gdb on `func_8001DA8C` and `Game_advance_pending_chapter`, `build/pc/p27/f.txt`; the replay's probe has pending chapter 1 through 14796, 2 from 14802);
- end 15500: stage 6 area 4 at (0, -1, -150), hp 96, no message, chapter 1, pending chapter 2.
The stage sends the game to City Hall itself, so no road, Yass or City Hall door walk is needed after the boss. The talk is
scene 0x1A (m7-pcplay28: at the increment, gdb at st06 `license_scene.c:175`, `func_801068BC` state 11, the scene record
`D_800C4C48`'s mode byte is 0x1A).

**Redux, the same card and presses** (`jev_play.py replay --compare`, PC `build/pc/p27/jpc/probe.log`, 6-pass lines from 5100):
Redux's run (`build/pc/p27/jrx/`) has the same end: stage 6 area 4 at (0, -1, -150), hp 96, no message, pending chapter 2.
- First difference at **5166**, the same as route-woods_after_boss (the first walking press; pcplay26's comparison above).
- 171 of 1734 lines differ, all of them before 8700 (pcplay26's 171). From 8700 to 15500 (the climbs, the exit step, both
  scenes and the Mayor's talk) every compared field is equal on every line, `rand_calls` and `txt` included.

**Open:** the boss's second phase by inputs (above). The chapter 2 start and the Forest join: m7-pcplay28 below.

### Chapter 2 to the Forest and lane3's Forest leg on the chained card (P22, row 38, m7-pcplay28)

`config/pc_play_forest_entrance.press` (release-check `card-forest-entrance`, from the forged `card-woods-boss-604`, chain copy)
continues route-woods_exit_license (its 692 presses to 15500, City Hall area 4, chapter 1, pending 2) with a `doorroute.py walk` along
the door tables (`decode`: st06 `St06_entry_scratchpad50_words`, 6 areas; st05 `D_8012E1F4`, 5; st04 `St04_entry_scratchpad50_words`, 6), with no message on the way:
- City Hall area 4 door 0 (CIRCLE, yaw 0): the area install at **16364 makes the pending chapter current (2/2)**; arrival on the plaza
  (stage 6 area 0) at 16376;
- the plaza's door 2 to Downtown (stage 5) at 17498; Downtown's door 0 to the Market (stage 4) at 18620;
- the Market's north gate (door 0, lock flag 0x7E7 clear) to the Forest entrance, stage 3 area 2 at (6144, -1, 24576), at 18968,
  playable (gmode 3) from 19111, yaw 0;
- L1 for 34, 4 and 6 passes (19150, 19190, 19200; the turn ramps 4 units a pass up to 72 and stops on release) turns the player to
  yaw 2136, the pose of lane3's forged `seg_forest_chapter2_card`; the card is saved at 19300 (stage 3, live entry 2).

**What lane3's forge sets and the chain earns.** Chapter 2: earned (scene 0x1A's increment at 14800, current at 16364). Flag 0x2C:
earned in row 34 (City Hall's raid, `func_80105D20`). Flag 0x52B: earned at 13409 (row 37). Stage 3 entry 2 and the pose: by inputs
(the Market's gate; the yaw by L1). Not lane3's: the chain's own inheritance from its forged cards (`card-attack-boss`'s flags and
uptown loadout, HP 96; 0x604 of `card-woods-boss-604` is gone by then, below), 99 set flags against the forged card's 17 (0x10 and
0x7E8 among them), and Player_work +0x170 (the probe's `mode`) 11, where the New Game card has 0.

**Lane3's Forest file on the chained card** (release-check `forest-chained-chapter3`, `config/pc_play_seg_forest_chapter3.press`
unchanged, 18014 passes): its six Continue presses load the card as on the forged one (stage 3 from 4938), and the file reaches **its
own endpoint**: area 1 at 5910, area 0 at 7158, scene 0x1F's finish raising the pending chapter to 3 at **8388** (the forged card: 8388
too), and at 18014 stage 3 area 0 at (-2850, -1, -21279), yaw 2085, gmode 3, no message, chapter 2 / pending 3; HP 96 (forged: 80),
`mode` 11 (forged: 0), 488 random calls (forged: 487). Against the same file on lane3's forged card (PC, every pass) the first
difference is at **4938**, the load: HP, `mode` and the flags 0x1A / 0 / 4 the probe reads (set on the chain, clear on the forged card);
the load then ends 12 passes later (gmode 3 at 5095, forged 5083), so the walk's first steps land 12 passes later: position differs
from 5085 (x 6144 / 6140), areas change at 5910 / 5922 and 7158 / 7157, and from 7483 every position field is equal again, through
the chapter step and the end.

**Redux, the same card and presses** (`jev_play.py replay --compare`, PC `build/pc/p28/jpc/probe.log`, every pass;
Redux `build/pc/p28/jrx/`): the same end, stage 3 area 2 at (6144, -1, 24576), yaw 2136, HP 96, chapter 2/2. First difference at
**5091** (gmode: PC 3, Redux 2, the woods_after_boss prefix's load; pcplay27's 6-pass comparison from 5100 first saw 5166). 1022 of
19300 lines differ, all before 8494 (the boss-pit prefix of rows 36-37). From 8494 to 19300 (the climbs, both scenes, the Mayor,
the chapter step, the four doors, the turn and the save pass) every compared field is equal on every pass, `rand_calls` included.
Lane3's file on the chained card is not a new file; no second Redux run.

**P-S19.2 (lane3's parked takeoff to air-battle join).** The chain does not provide what the join lacks. Flutter's area-6 record
(st1b `func_8010C3EC`, variant 1) waits for 0x604 in stage 27 itself: flags 0x600..0x7FF (`D_800BE438`, 16 words) are cleared by
`Scene_transition_reset(0)` at every mode-0 stage install (`Stage_main_step`). A watch on the flag byte from `card-woods-boss-604` (0x604 set)
along this file sees one clear, at the stage-7 install (the Bonnes' scene); the Forest card has 0x604 clear. So the chapter-1 stage-10
0x604 cannot reach chapter 7. The exact missing conditions stay lane3's: 0x604 set in stage 27 (the candidate is `ST03_06.MSG` entry
0x17, which needs 0x1F0 from `ST03_07.MSG` entry 0x34), then stage 22's `func_80100C84` case 10 with chapter 7 **and** flag 0x21 (st13
scene 0x38, stage 19 area 2). No lane6 route reaches chapters 3..7, so no join is routed. Superseded: m7-pcplay31 and m7-pcplay32 route chapter 4 → 7 and earn 0x604; 0x21 needs Clozer (m7-pcplay32, below).

**Scene 0x1A** is the Mayor's talk (above, row 37).

**Open:** chapters 3..7 on the chained cards (lane3's Cardon and later legs start from forged cards); the woods boss's second phase.

### Retiring card-attack-boss: the loadout moves to the Forest entrance (P22, rows 33-38, m7-pcplay47)

**The flags.** `card-attack-boss` forged eleven flags (0x386 0x38E 0x52D 0x605 0x607 0x608 0x609 0x60B 0x60D 0x610 0x611) and the
`uptown` loadout onto card-attack's save. All eleven are set by inputs on `route-attack_unforged` (m7-pcplay30's writer census, "The
uptown attack from the unforged card" above: ten before the boss, 0x386 when scene 6 ends during the fight), and that route wins the
uptown boss with the earned Splash Mine (no loadout). The won chain (`card-attack-unforged-win` -> `card-cityhall-unforged-heal` ->
`card-road-stage10` -> the Woods boss won by inputs, m7-pcplay46) carries them on. 0x604 (the Woods boss's defeat) is set by the game
at 35152 and is clear again by the Forest (the state line: 1 at 37528 in `route-woods_exit_license`, 0 at 47266).

**What the chain below needs.** `card-forest-entrance` was the only entry with dependants left on the forged ancestry
(`card-attack-boss` -> `card-road-stage10-604-recipe` -> `card-woods-boss-604`), and lane3's Cardon, Lake and Clozer chain under it
(about 30 entries) was recorded with the `uptown` loadout. Measured on the earned Forest card (m7-pcplay46's walk, saved at 47276) with
each loadout forged onto it (`story_card.py`'s `equip`, a scratch card only), lane3's unchanged presses:

| Loadout on the earned Forest card | `forest-chained-chapter3` | `card-cardon-chapter4` |
| --- | --- | --- |
| none (maximum 80) | hp 80, was 96 | dead in stage 12, the title by 32000 |
| life item only (96) | PASS | stage 0 at 34876 (dead) |
| life item and damage cut 3/4 | PASS | stage 0 at 34876 |
| parts 0x502, 0x505 and the life item (two slots) | - | stage 0 at 34876 |
| parts 0x502, 0x505, 0x514 and the third slot | - | stage 0 at 34876 |
| the same and the life item | - | stage 0 at 34876 |
| the same and the damage cut 3/4 (no life item) | - | stage 0 at 34876 |
| **`uptown`** (all of them) | PASS | **PASS** (all facts) |

The narrower loadouts in the table lose on that replay; failed subsets do not establish that every item is needed (no measured
subset short of `uptown` passes `card-cardon-chapter4`, and the subsets tried are not all of them). With `card-forest-entrance`
re-placed onto the earned chain and
`equipment: uptown` forged at its save, and the five forged-ancestry entries removed, the all-entry release check passed 250/250
(`build/pc/release-check/run-yyv8qzgl/results.json`, a scratch manifest identical to the committed one except the Forest card's
checks).

**Where the game gives the loadout** (m7-pcplay48 review P1, decoded in m7-pcplay49). Prices are `D_8008FD3C`'s words, tens of
displayed zenny like the money word `Game_zenny` (P-S53). The mechanisms, all game code:

- **Shops.** `Moji_cmd_B8_answer_list_build` (`src/main/collide_moji_hud.c`) builds a shop's list from global flags, the same in every
  shop: list 0 (the menu's Parts) is item 0x500+i offered by flag 0x580+i (32 entries), list 1 (Item) is 0x520+i offered by
  0x5A0+i (96 entries). Buying lists an entry that is offered and not owned (list 1 entry 3, the Life Gauge, is listed while the
  maximum is below 160); selling (flag 0x2EE, set by the Junk Shop's `ST04_01.BIN` `STFF_FF.MSG` entry 0x16) lists one that is
  offered and owned (list 1 only from entry 0x20, with two excluded ranges). The price is `D_8008FD3C[i + 0x20 * list]`; the Life
  Gauge's is first rewritten to `D_8008FD3C[0x85 - (160 - max) / 16]`; a sale pays a quarter of the price
  (`Game_zenny_add(price >> 2)`).
- **Offers.** `func_8001DA8C` (`src/main/cd_loader.c`, the item give) sets the offers: owning 0x500..0x51F (and 0x540..0x543,
  0x558..0x57F) sets that item's flag + 0x80; owning the Refractor 0x528 sets 0x582..0x587 (parts 0x502..0x507); owning 0x53A
  clears 0x5BA and sets 0x5BB, 0x53B moves it on to 0x5BC, 0x53C clears 0x5BC; story flag 0x51 (set at City Hall by st06
  `func_801153B0`) sets 0x5BA, 0x588 and 0x589. New Game offers 0x58A..0x58F, 0x5A3, 0x5A4 and 0x5C0.
- **Roll's development.** `Support_develop_items` (`src/ovl/support/support_screen.c`) walks the support overlay's table `Support_develop_recipes`: records of up to
  three ingredient items; when all are owned the record's flag 0x2F4 + record is set, and `SUPPORT.BIN`'s `STFF_FD.MSG` turns the flag
  into the developed item, clearing the ingredients.
- **Chests.** The stage chest handlers (st05 `func_80128D44` / `func_80128DE8`, st04 `func_801092F8`, st08 `func_8010E340` /
  `func_8010ED14` and their twins in st09, st0d, st10, st19, st1a, st1d) read a record's byte 0x0C as the chest id (opened flag
  0x400 + id) and byte 0x0D as its kind: bit 0x80 money (((0x0D & 0x7F) << 8 | byte 0x0E) words), otherwise item byte 0x0E, given by
  `func_8005C150`. Downtown's five chests, read at the handler on the PC (gdb, m7-pcplay49): id 1 money (1 word, 10z), id 2 item 0x55B,
  id 3 0x545, id 4 0x548, id 5 0x55E (at (3421, -1, 3528); sells for 1,280z). The Market's handler did not run on this route. The
  static chest census of every stage (m7-pcplay50, below the table) lists the rest.

| Item | Price | Shop | Other source in the code | On this chain |
| --- | --- | --- | --- | --- |
| 0x523 the Life Gauge (+16) | 500z at maximum 80 (1,000 / 3,000 / 5,000 / 10,000z at 96..144) | Item entry 3, while the maximum is below 160 | none found | the Junk Shop (stage 4 area 1); bought by inputs since m7-pcplay49 |
| 0x505 Power... part | 3,400z (word 340) | Parts entry 5, offered (0x585) once the Refractor 0x528 is owned | none found in the messages or the chests | not offered: 0x528 is not owned (0x527 is). 0x528 is set by the Cardon Forest sub-gate's finish (stage 14, st0e `func_80100870` state 2, with `Fade_timer == 0`); lane3's earned chain on master owns it at `card-lake-earned-takeoff-survey` |
| 0x502 Laser... part | 9,600z (960) | Parts entry 2, offered (0x582) with the same Refractor | the same | not offered |
| 0x514 Omni-Unit... part | 98,400z (9840) | Parts entry 0x14, offered (0x594) only once owned: sold back, not first | Roll's development record 15: 0x571 (Broken Circuits), 0x572 (Main Core Shard) and 0x573 (Sun-light) make flag 0x303, `STFF_FD.MSG` entry 0x37 sets 0x514; 0x573 from `ST08_01.MSG` entry 5 (stage 8: the woman Anna's helper is thanked; tests and sets flag 0x230); 0x571 from the kids' base (stage 16 area 1, `st10_01.msg` 0x2C) and 0x572 from a hole in stage 9 area 6 (`st09_00.msg` 0x1E, the trigger part of parameter 0; area 0's hole is parameter 6, the refractor shard) (m7-pcplay50, below the table) | none of the three owned |
| 0x526 Adapter... (the third slot) | not sold (word 0) | - | Roll's development record 14: 0x570 (Joint Plug) makes flag 0x302, entry 0x36 sets 0x526; 0x570 is in a Lake Jyun sub-gate chest (stage 20, st14: chest id 0x57, opened flag 0x457, at (256, -769, -3840); m7-pcplay50) | not owned; first reachable in the Lake sub-gate (lane3's earned chain reaches the Lake takeoff, not the sub-gate) |
| 0x53A Flak... (cut 1/4) | 9,500z (950) | Item entry 0x1A, offered (0x5BA) by story flag 0x51 | none found | offered since `card-cityhall-unforged-heal`; not affordable |
| 0x53B Kevlar... (cut 2/4) | 36,000z (3600) | Item entry 0x1B, offered (0x5BB) once 0x53A is owned | none found | after 0x53A |
| 0x53C Kevlar... (cut 3/4) | 120,000z (12000) | Item entry 0x1C, offered (0x5BC) once 0x53B is owned | none found | after 0x53B |

**The chest census and where the parts are given (m7-pcplay50, pcplay49 review P1).** Chest records are 0x14 bytes in the stage
overlays' spawn lists (`build/us/ovl/stNN.bin`, byte for byte the disc's): byte 2 the kind (0x19 / 0x1C in the city, 0x35 in the
ruins), byte 8 the chest id (the handler's +0x0C), byte 9 the mode (2 item, bit 0x80 money), byte 10 the item, +0x0C..+0x11 the
position. Downtown's five above come out of this layout too, at the place gdb read them. Every chest id from 0x01 to 0x66 that a
stage overlay or a disc archive holds: the city (st04 ids 7..0xD, st05 1..5, st08 0x11, st0d 0x17, st10 0x1B / 0x1C), st00 0x40 /
0x41, and the ruins 0x42..0x66 in st09, st0e (0x44 Grenade Kit 0x55A, 0x45 Spring Set 0x56C), st13 (0x4B Guidance Unit 0x563,
0x4C, 0x58..0x5A the ID cards), st14 (0x48, 0x54..0x56 the Starter keys, 0x57 Joint Plug 0x570), st1a (0x4F, 0x50 Blunted Drill
0x562, 0x66) and st1d (0x63..0x65). The other parts are message gifts: a message entry's flag set (command 0x9A, the flag as its
argument) after a "You found" / "You got" text naming the item (`{d0}` + item). Message banks are `stNN_AA.msg` (stage NN, area AA;
several are stored with lower-case names, which m7-pcplay49's search missed). Found this way:

| Item | Source (bank, entry) | Where and how | First reachable on the routes |
| --- | --- | --- | --- |
| 0x571 Broken Circuits | `st10_01.msg` 0x2C | stage 16 area 1, the kids' base: the pile of odds and ends, after Jim takes the stag beetle 0x553 (entry 0x28 clears 0x553, sets 0x21F) | no chain reaches stage 16 area 1 (the Yass Plains) by inputs yet |
| 0x572 Main Core Shard | `st09_00.msg` 0x1E | stage 9 area 6: a hole in the wall (once: flag 0x333), the trigger part of parameter 0 at x -2177..-2047, z -1..257 | stage 9 is open on the earned chain since story flag 0xE (rows 20-21, 30); area 6 was not reached (m7-pcplay50 r1, "Stage 9's holes (r1)" below) |
| 0x573 Sun-light | `ST08_01.MSG` 5 | stage 8 area 1: a thank-you for helping Anna (once: flag 0x230) | stage 8 is not on an earned chain's walked route (not checked further) |
| 0x528 Refractor | (code) | stage 14 (the Cardon sub-gate) finish, st0e `func_80100870` state 2 | lane3's chain on master (`card-lake-earned-takeoff-survey` owns it), not this branch's |

Not located: Mystic Orb 0x55C, Broken Propeller 0x55F and Zetsabre 0x564 (no chest, message gift, constant `func_8001DA8C`
argument in C or asm, or stage event-object table holds them; enemy and boss drops were not searched).

Money alone cannot replace the forge: 0x514 is not sold before it is owned, 0x526 is never sold, and 0x502 / 0x505 are offered only
after the Refractor. The sold part (the cut's three items, then the two parts once 0x528 is owned) costs 9,500 + 36,000 + 120,000 +
9,600 + 3,400 = 178,500z (m7-pcplay47's "about 277,000z" added 0x514's shop price, which is not a first source). **Result** (m7-pcplay47):
the forge left on this part of the story is the loadout alone, at `card-forest-entrance` (no flag, no 0x604); `card-attack-boss`,
`route-attack_boss`, `recipe-road-stage10`, `card-road-stage10-604-recipe` and `card-woods-boss-604` are retired, with their press
files (`pc_play_attack_boss.press`, `pc_play_road_stage10_recipe.press`, `pc_play_woods_forge.press`); the retirement of
`card-woods-boss-604` stays (orchestrator decision 2026-11-14).
The all-entry release check on the committed tree: `release-check: PASS (250/250 milestones; 877.799s wall)` at 0e07ad730
(`build/pc/release-check/run-vwxolpqi/results.json`). Same-card Redux comparison of the new `pc_play_forest_entrance.press` (`jev_play.py
replay`, step 20, to 8000, `build/pc/p47/rpc` against `build/pc/p47/rrx`): first difference at 5120 (x PC -1938 vs Redux -1933), the
prefix's split m7-pcplay46 found; the file's own presses after 43716 are not reached on Redux.

**The Life Gauge earned by inputs (m7-pcplay49).** The earned chain reaches Downtown with 130z (money word 13). Downtown chest 5
(item 0x55E, the table above) lies beside the m7-pcplay47 walk, and the Junk Shop buys it for a quarter of its 5,120z price. The
rewritten `config/pc_play_forest_entrance.press` keeps the presses to Downtown (45870), then a `doorroute.py walk` to the chest's west
side (CIRCLE at 46326; the north side is blocked by the chest), Downtown door 0 to the Market, the Market's door 2 into the Junk Shop
(area 1) and the counter (talk at 48006). Menu presses by hand: Sell, Item, 0x55E, Yes (+128 words; the list holds only 0x55E), the
sold text, Cancel, UP to Buy (the top menu keeps the last choice), Item, the Life Gauge (list entry 0), Yes at 49112 (-50 words; max
and life 80 -> 96), then Cancel twice (out at 49458). Leaving the shop uses lane3's exit presses (`config/pc_play_road_stage10_shop.press`
10742..10946 and 11468..11612, shifted; the first CIRCLE misses there too), then a walk to the Market's north gate: the Forest at
50352, 3408 passes after m7-pcplay47's arrival, with the same 144 passes to gameplay; the L1 tail shifts by 3408. Same end pose,
HP 96 of 96; saved at 50684 (frames 50685). Measured on the PC with gdb at `Game_zenny_add` and `func_8001DA8C`: +128, then -50;
the card leaves with 910z. The chest's opened flag 0x405 and 0x55E's offer 0x5DE are new on the card; 0x55E itself is sold.

| Zenny on the earned chain | |
| --- | --- |
| at Downtown (card-road-stage10, after P-S53's two parts) | 130z |
| Downtown chest 5's 0x55E sold at the Junk Shop | +1,280z |
| the Life Gauge at maximum 80 | -500z |
| at the save (`card-forest-entrance`) | 910z |

Still in reach and not taken: Downtown chest 1 (10z) and chest 2's 0x55B (sells for 320z). With them the identified Downtown
sources come to 1,240z, below the cheapest remaining loadout item the shop could offer (0x505, 3,400z, and that only after the
Refractor 0x528). Other income before the Forest (the Market's and other stages' pickups, enemy drops, repeatable sources) was
not measured, so 1,240z is not a bound on what can be earned there (m7-pcplay49 review P3). **The forge
after:** `equipment: uptown_nolife` (`story_card.py`): parts 0x502, 0x505, 0x514, the third slot and the damage cut 3/4, still a
disclosed forge; the life item is earned. With it the all-entry release check passes 253/253 (`build/pc/release-check/run-u3pc32vl/
results.json`), so lane3's Cardon, Lake and Clozer chain runs unchanged on the earned life item.

**What lane3's earned HP-80 chain needs.** Lane3's legs from its own chapter-2 Forest card (`seg_forest_chapter2_card`, a
forged chapter, maximum 80, no loadout item: `seg_forest_chapter3`, `seg_forest_cardon_chapter3`, `seg_cardon_battle_win` and the
key legs after them) pass by inputs with no part, no life item and no cut, so that chain needs none of the uptown items. The loadout matters only for lane3's downstream press files that were recorded
on maingate-forged cards (the table above: `card-cardon-chapter4` loses with every subset tried). Moving our chain onto lane3's HP-80
legs, rather than buying, is the way to drop the rest of the forge.

Same-card Redux comparison of the rewritten `pc_play_forest_entrance.press` (`jev_play.py replay`, step 50, to 50684,
`build/pc/p49/rpc` against `build/pc/p49/rrx`): first difference at 5150 (x PC -2089 vs Redux -2088; equal to 5100), the prefix's
split m7-pcplay46 found (m7-pcplay47 saw it at 5120 with step 20); Redux ends in stage 0 (HP 80), so the chest, shop and purchase
presses are checked on the PC only.

*m7-pcplay47 review (m7-pcplay48).* P1 (keep `card-woods-boss-604`): the orchestrator answered it in m7-pcplay48's brief: the
retirement stays (fewer forges; the release check passes). P2 (the loadout earned by inputs): **open**. The uptown loadout at
`card-forest-entrance` stays a disclosed forge, so the earned-equipment route is not complete. Its sources are decoded in the table above (m7-pcplay48 review
P1, m7-pcplay49): 0x502 / 0x505 are shop parts behind the Refractor 0x528, 0x514 and the third slot come from Roll's development, the
cut and the Life Gauge from the shops (`4-maingate-ending.md`'s 960 / 340 for 0x502 / 0x505 are the same prices as money words). The narrower loadouts that failed (the table above) show only that
those subsets lose on that replay. They do not show that every item is needed. A scope decision is asked for in m7-pcplay48's
report.

### Special-weapon development and enhancement: sources and Zenny (m7-pcplay50)

**Development** (Roll's Item Development; the table "Which special weapon at chapter 1" above): `Support_develop_items`
(`src/ovl/support/support_screen.c`) walks `Support_develop_recipes`; records 0..10 make the weapon flags (record r sets 0x2F4 + r, `STFF_FD.MSG` entry
0x28 + r clears it and the parts and sets 0x4C0 + slot). Development costs no Zenny: the scan has no money test and the entries
have no `Game_zenny_add`. The parts' sources, from the chest census and message searches of "Where the game gives the loadout":

| Slot | Weapon | Parts | Where each part is given | First reachable on the route |
| --- | --- | --- | --- | --- |
| 2 | Machine Buster | Blumebear Parts 0x55B | Downtown chest 2 (st05, at (-3978, -1, 6739)) | Downtown, chapter 2 (passed by `card-forest-entrance`, not taken) |
| 3 | Powered Buster | Cannon Kit 0x559 | st09 chest 0x5B | st09's ruins (not on an earned chain) |
| 4 | Drill Arm | Blunted Drill 0x562 | Main Gate (st1a) chest 0x50 | the Main Gate (decomp's chained route) |
| 5 | Grenade Arm | Grenade Kit 0x55A | Cardon sub-gate (st0e) chest 0x44 | the Cardon sub-gate (lane3's earned chain passes it) |
| 6 | Spread Buster | Old Launcher 0x566, Ancient Book 0x567, Arm Supporter 0x568 | st09 chests 0x49, 0x4D (stage 9); 0x568 a gift in stage 15 area 0 (`st0f_00.msg` 9) | - |
| 7 | Vacuum Arm | Broken Motor 0x55E, Broken Propeller 0x55F, Broken Cleaner 0x560 | Downtown chest 5; 0x55F not located; st04 chest 9 | - |
| 8 | Active Buster | Guidance Unit 0x563 | Clozer sub-gate (st13) chest 0x4B | the Clozer sub-gate (lane6's Clozer chain, m7-pcplay48) |
| 9 | Blade Arm | Zetsabre 0x564, Pen Light 0x565 | 0x564 not located; st09 chest 0x52 | - |
| 10 | Grand Grenade | Bomb Schematic 0x561 | a gift in stage 3 area 5 (`st03_05.msg` 7) | - |
| 11 | Splash Mine | Mine Parts Kit 0x558 | the junk store man's reward (`ST04_00.MSG` 0x30), developed at the Flutter (`STFF_FD.MSG` 0x1E) | earned on the route (row 23) |
| 12 | Shield Arm | Mystic Orb 0x55C, Marlwolf Shell 0x55D | 0x55C not located; 0x55D the kids' base pile (stage 16 area 1, `st10_01.msg` 0x2D) once their base is finished (entry 0x16 sets 0x237) | - |
| 13 | **Shining Laser** | **X Buster 0x569, Weapon Plans 0x56A, Prism Crystal 0x56B** | 0x569: stage 16 area 1, the kids' base: Jim takes the Comic Book 0x555 ("the latest issue of Action Man"; `st10_01.msg` 0x21 asks, 0x23 clears 0x555 and sets 0x21E), then the pile gives 0x569 (0x2B). 0x56A: stage 9 area 8, a hole in the wall (`st09_00.msg` 0x27, once: flag 0x33C), the trigger part of parameter 9 on the raised walkway (see "Stage 9's holes" below). 0x56B: stage 28 (the museum), a visitor's crystal figurine (`ST1C_00.MSG` 0x35 asks, Yes: 0x36 sets 0x2F and 0x56B) | 0x56A: stage 9 is reached on the earned chain (rows 20-21, 30) and the hole is located (area 8, parameter 9, below); its raised walkway was not reached (m7-pcplay50; m7-pcplay51: area 7's door 0 lands on its -385 level, the way there is behind local doors 8/9). 0x569: no chain reaches the kids' base; the Comic Book appears in Yass area 0 only after the kids' saw request (flag 0x21A, m7-pcplay51). 0x56B: the museum is opened by inputs at chapter 2 (`museum-open`, m7-pcplay51), but the crystal visitor comes only with seven or eight relics donated (below) |

"Not located" means none of the searches above found it. The Comic Book 0x555 itself is the first entry of an item table of
the stage event objects of st0c, st10 and st11 (stages 12, 16, 17; `D_8010D8F0`, `D_80114A50`, `D_8010E220`: 0x555, 0x554,
0x553); its object is traced in "The Shining Laser's ingredients" below (m7-pcplay51). Item names are the executable's item table `D_8008CBA4`.

**Enhancement** (Roll's Special Weapons, Enhance Weapon: `Support_roll_enhance_choice` and `Support_roll_enhance_weapon`): the
weapon at list position p (slot `D_801DC0C8[p]`: 0, 2, 3, ..., 13) and column c (ATK, ENG, RNG, RPD, SPC: entries 0x99, 0x9A/0x9B,
0x9C, 0x9D, 0x9E..0xA3) costs halfword L of row 5p + c of `D_8008D8EC` (eight bytes a row) times 10 (`Support_roll_enhance_choice` multiplies it by 10 before the
balance check) in the balance's units, tens of Zenny (`Game_work` +0x1C counts tens: 460 there is 4,600z on screen), so 100 times the
halfword in displayed Zenny, L being the slot's level byte
`D_800B56A4[slot * 8 + c]` (`Player_work` +0x4F4, the slots story_card forges); step 8 adds one to that byte and takes the price
off (`Game_zenny_add`). A price of 0 ends the priced steps (whether the menu then refuses or sells for nothing was not checked).
Priced steps from level 0, in the balance's units, tens of Zenny (each figure is the halfword times 10; m7-pcplay54 correction: Roll's
Enhance screen, reached by inputs, shows the Machine Buster's first ATK step, halfword 34, as "Cost: 3400 zenny", so the displayed
price is ten times each figure below, 100 times the halfword):

| Slot | Weapon | ATK | ENG | RNG | RPD | SPC | All steps |
| --- | --- | --- | --- | --- | --- | --- | --- |
| 2 | Machine Buster | 340 / 1,000 | 300 / 800 / 1,200 | 260 | 500 / 1,000 | 120 / 200 | 5,720 |
| 3 | Powered Buster | 350 / 1,100 | 500 | 160 / 320 / 640 | - | - | 3,070 |
| 4 | Drill Arm | 300 / 800 | 500 / 1,200 | - | - | - | 2,800 |
| 5 | Grenade Arm | 650 | 120 / 400 / 800 | 140 / 500 | 200 / 300 | - | 3,110 |
| 6 | Spread Buster | 4,500 / 8,900 | 1,800 / 3,000 | 1,200 | - | 2,000 / 3,500 | 24,900 |
| 7 | Vacuum Arm | - | 100 | 50 / 100 | - | 50 / 250 / 500 | 1,050 |
| 8 | Active Buster | 3,000 / 8,500 / 20,000 | 500 / 3,500 / 99,000 | 2,000 / 6,000 / 10,000 | 800 / 2,800 / 8,400 | 500 / 3,000 / 6,000 | 174,000 |
| 9 | Blade Arm | 400 / 800 | 100 / 200 | 300 / 800 / 1,200 | - | - | 3,800 |
| 10 | Grand Grenade | 10,000 | 5,000 / 15,000 | 1,400 / 3,000 | - | - | 34,400 |
| 11 | Splash Mine | 300 | 80 / 160 | - | - | - | 540 |
| 12 | Shield Arm | - | 1,200 / 2,400 / 3,600 | - | - | 2,000 | 9,200 |
| 13 | Shining Laser | 5,000 / 10,000 / 25,000 | 5,000 / 10,000 / 20,000 | 2,500 / 6,000 | - | - | 83,500 |

The join-card loadout's Shining Laser at levels 3/3/3/0 (`story_card.py` `maingate`, `lake_boat_jump_nolife`) is ATK 3, ENG 3,
RNG 3: 400,000 + 350,000 + 85,000 zenny for the priced steps, and its RNG 3 is one step past the two priced ones.

**Which levels the late fights need (m7-pcplay50, PC only, scratch manifests; no entry added).** Recorded presses of forged-card
chains, replayed with only the special weapon of the start card's preset changed (`build/pc/release-check/run-ymydeeyb` and the
runs after it; the scratch presets were removed again). A FAIL means only that these presses no longer reach their end; a
re-recorded fight could do better.

| Entry (preset) | No special | Splash Mine 0/0/0 | Active Buster 0/0/0 | Shining Laser 0/0/0 | 1/1/1 | 2/2/2 | 3/3/2 | 3/3/3 (was kept) |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| `seg_lake_boatwin` (`lake_boat`) | FAIL (6 presses) | PASS | FAIL (3540 presses) | PASS | PASS | PASS | - | PASS |
| `seg_maingate_win` (`maingate`) | FAIL (area 0) | FAIL (area 0) | - | FAIL (area 2) | FAIL | FAIL | PASS | PASS |
| `seg_maingate_phase2_win` (`maingate`) | FAIL (stage 1) | FAIL | - | FAIL (stage 1) | FAIL | FAIL | PASS | PASS |
| `seg_clozer_two_keys` (`lake_boat_jump_nolife`) | FAIL (2755 of 8326 presses) | FAIL (5405) | - | PASS | - | PASS | PASS | PASS |
| the join card's 29 entries, to `seg_heal_stage8_ending` | - | - | - | 14 PASS; the air battle (`seg_clozer_air_battle_win`, stage 0 at 50979 for 27) and the 14 after it FAIL | - | - | all PASS | all PASS |

With Splash Mine, `seg_clozer_two_keys` leaves the reference in the Lake (stage 11): stage 0 at 36880, where the Shining Laser
reaches stage 20 at 41000. So on these recordings lane6's older boat win needs a special weapon but not its levels (the earned
Splash Mine wins it); lane1's connected Lake route (the join card's chain) needs the Shining Laser at any level; the Clozer air
battle and the Main Gate arena need it at the highest levels Roll sells (ATK 3, ENG 3, RNG 2: 83,500z). The forge's RNG 3 is
needed nowhere, so **`lake_boat_jump_nolife` now forges 3/3/2** (`tools/pc/story_card.py`; `maingate` and the other presets are
unchanged).

**What the earned chain holds against `lake_boat_jump_nolife` (m7-pcplay50).** The preset forges parts 0x505, 0x512 and 0x514,
the third slot, the damage cut 0x53A..0x53C, the Jump Springs and the Shining Laser at 3/3/2. `card-forest-entrance` holds by
inputs the life item (not in this preset), Splash Mine (row 23; it cannot stand in for the Shining Laser on the connected
route) and 910z. None of the preset's items is earned: 0x505 needs the Refractor 0x528 and 3,400z, 0x514 the three parts of
record 15, the third slot the Joint Plug in the Lake sub-gate, the Jump Springs the Cardon sub-gate's chest 0x45, the damage
cut 165,500z at the shop (the loadout-source table above; the chain holds 910z), and 0x512's source was not searched. All of
them stay forged.

**Tried by inputs on the earned chain (m7-pcplay50, `build/pc/p50/`, from `card-forest-entrance`).**
- The museum: Forest entrance door 1 to the Market, its door 1 to Downtown, Downtown's door 1 to stage 8, then stage 8 area 0's
  door 4 (`m2/walker.log`; stage 8 reached at pass 7592, CIRCLE at the door at 12548). The door shows its own message,
  `st08_00.msg` 0xF "There's a sign that says: Closed--will be back soon!" (`m2door.png`), and does not open. (m7-pcplay51: its lock flag 0x7E4 is
  set on the card; pcplay50 read it in the wrong bit order. What opens it is below.) No Redux comparison: nothing new reached.
- Stage 9's holes: the sub-gate door (stage 3 area 2 door 2) and pcplay6's corridor legs to the husband's room (`w1`..`w3`). Area
  0's object lists (`D_8011BBD8` and `D_8011BD58`, loaded by the cell boxes of `D_8011CA7C`, the stage-9 entry of the table
  `D_8011E430` that st09's `func_801178B4` reads) hold the snakes (kind 0x19), platforms and lifts, not the holes.

**Stage 9's holes (r1).** A hole is a collision trigger, not an object. `func_800514FC` finds a part whose halfword +4 is 0x100 or
more in the cells around the player (scratchpad 0x4C, `tools/pc/stage_collision.py` decodes them from a RAM and scratchpad
snapshot); bit 15 of its halfword +6 makes the probe the point 0x40 ahead of the player. `func_80050C2C` cases 0x61..0x64 pass
the gate `func_80051970` and show message `D_8008AA58[type] + (param & 0xF)` with `Player_post_request(0, 0x10, 0, ...)`. Type 0x64's
base is 0x1E, so parameter N shows `st09_00.msg` 0x1E + N. ST09.BIN holds ten such parts (type 0x64, parameters 0..9, file
offset 0x41B90). Each is the only part of one box, and each box sits in one cell. The areas come from the map tables of
ST09.BIN's rectangle list at 0x25804 (count 9; mx, mz, width, height, map pointer), which cells index:

| Parameter | Message | Area | Box x | Box z | Part y |
|---|---|---|---|---|---|
| 0 | 0x1E | 6 | -2177..-2047 | -1..257 | -17 |
| 1 | 0x1F | 1 | 4479..4609 | 1315..1529 | -1553 |
| 2 | 0x20 | 5 | 4479..4609 | 4387..4601 | -401 |
| 3 | 0x21 | 4 | -2177..-2047 | -7901..-7687 | -1553 |
| 4 | 0x22 | 8 | 3071..3201 | -4353..-4095 | -401 |
| 5 | 0x23 | 5 | 5119..5249 | -1281..-1023 | -17 |
| 6 | 0x24 | 0 | 18943..19201 | 9215..9345 | -785 |
| 7 | 0x25 | 6 | 511..769 | -3585..-3455 | -17 |
| 8 | 0x26 | 1 | 4899..5113 | 1535..1665 | -1553 |
| 9 | 0x27 (Weapon Plans) | 8 | -1757..-1543 | -4097..-3967 | -401 |

(Parameters 2, 5 and 8 also appear in a cell outside every area's map.) Area 0 has only parameter 6, so the Main Core Shard (0x1E) is in area 6, not area 0.

- **Area 0's hole, by inputs** (earned `card-forest-entrance`, `fe.mcd`): the sub-gate route to (19101, -769, 9120), then LEFT
  held 40 passes into the wall west of the red door and CIRCLE (7124). The text reads "There's a hole in the wall...", then "Is
  there anything inside?", then "You found a refractor shard!" (7360). The walker's own CIRCLE from 9120 missed: the probe
  (z + 0x40) stops short of the box's z 9215.
- **Area 8, by inputs** (earned `card-road-stage10`, `road.mcd`, chapter 1): stage 10 door 0 (3104, 6400; CIRCLE facing 3072)
  to stage 17 (-3456, -513, 1792), then the clozer ruins-entry inputs from 7000 (`seg_clozer_ruins_entry`, which drift here). Then
  stage 17 door 2 ((96, -512, -8704), facing 3072; list from a RAM snapshot) to stage 9 area 8 (256, -1, -6272) at pass 8626.
  The arrival room (x 0..1000, z -7903..-6177) opens only by local door 7 (256, -7936, facing 0). The walker's CIRCLE leg
  missed it: its turn stops after 30 steps at yaw 848. L1 held 380 passes (about 5 yaw units a pass) turns 2048 to 20, and
  CIRCLE opens it. Door 6 (256, -8960) leads to a closed room (x 0..1000, z -10207..-9150).
- **Not reached:** parameter 9's box faces the north side of a raised walkway (top y -385, snapshot heights: `Map_ground_height`
  gives -385 at y -1 and -2433 at y -769). The walkway runs from z -9184 to a ledge at x -2048..-640, z -5600..-4128. A ramp
  (x 2944..3328, z -7136..-5728) climbs to the east platform (x 1408..3840, z -4576..-4128, parameter 4). The floor between
  x -1000 and 400 separates that platform from the walkway. How the walkway is reached (a lift object, a jump, area 7) was not
  found. So the Weapon Plans were not taken.

**Result:** the Shining Laser's three parts are located by message, but none is taken on any chain. The Weapon Plans hole is
located (stage 9 area 8, parameter 9) and area 8 is reached by inputs on the earned road card, but its raised walkway is not. The museum (Prism Crystal) is closed at chapter 2 on the earned chain. The
kids' base (X Buster, after the Comic Book trade) is reached by no chain. The Shining Laser is not developed by inputs anywhere
today, and it stays a disclosed forge of the join-card loadouts, now at 3/3/2. (m7-pcplay51 below: the museum now opens by
inputs; the crystal and the X Buster are late.)

**The Shining Laser's ingredients: when each opens (m7-pcplay51, `build/pc/p51/`, measured on the PC).**
- **Prism Crystal 0x56B, the museum's opening.** Stage 8's install (st08 `func_80100578`) writes the lock slots `D_80113128`
  (1, 4, 3, 2, 5, 7) from `D_80113130[chapter]`: every chapter's entry locks slot 4, the museum door (stage 8 door 4), and then
  `Sce_flag_test(0x37)` clears it (`Scene_update_paired_slot_flags(4, 0, 0)`). Flag 0x37 is set by the painter girl's scene (st08 `func_80102A24`
  case 1, which also takes the Lipstick 0x549 and places the player at (-1300, 1682)); her talk handler `Stg_step_painter_talk` shows message 0x1A while 0x36 is set.
  Otherwise, it starts the scene when the player holds the Lipstick. The chain: her talk (`st08_00.msg` 0x19 sets 0x36), the Market's clothes
  shop (stage 4 area 3; `ST04_03.MSG` entry 1 tests 0x36 and goes to entry 5, the red lipstick offer; entry 7 clears 0x36 and
  gives 0x549), back to her. No chapter gate: it opens at chapter 2.
- **By inputs:** release-check `museum-open` (`config/pc_play_museum_open.press`, from the earned `card-forest-entrance`):
  0x36 at 8900, the shop question at 17468 (Yes), the painter's scene by 27308 (0x37 = 1, lock flag 0x7E4 = 0), the museum
  (stage 28) at 29204, its area 1 at 30464, end 31370 (stage 28 area 1, (-128, -1, 128), hp 90).
  Its start card is earned by inputs except its equipment: `card-forest-entrance` applies `uptown_nolife` after its save
  (parts 0x502, 0x505, 0x514, the third slot, the damage cut 3/4; the life item is earned), so the museum's flags and the
  Lipstick are input-earned on a card with forged equipment.
  (pcplay51 review: its P1, the laser not developed, was waived by the orchestrator: the ingredients are late-game, and
  m7-pcplay52 re-scopes the work to the relic census, stage 9 area 4's door 4 and the kids' saw.)
  Same-card Redux comparison (`jev_play.py replay`, step 50, to 31370, `build/pc/p51/rpc` against `build/pc/p51/rrx`, Redux
  `~/MML1/bin/pcsx-redux`): first difference at 8100 (x PC 8512 vs Redux 8544; equal to 8050), on the walk into stage 8 before
  the painter; Redux ends in stage 8 at (5162, 5636), hp 84, so the talk, shop and museum presses are checked on the PC only.
- **The crystal's visitor.** st1c `St1c_scene_flag_score_band` sums `St1c_scene_flag_weights[i]` (3, 4, ..., 10 for i = 0x38..0x3F) over the set relic
  flags 0x38+i and gives the visitor level: 3 at 0x2E or more, 2 at 0x19, 1 at 0xA, else 0. The relic flags are set when relic
  0x54B+i is donated to the receptionist (`Museum_step_relic_donation` state 4, `St1c_first_set_flag_index_54B`; `ST1C_00.MSG` 0x20 "Thanks for donating
  those relics"). The area-1 lists `D_80103C5C[level]` (installed by `Museum_setup_upper_gallery`; area 0's are `D_80103C3C`) hold the
  visitor with message 0x35 (the crystal figurine) at (-521, -1, -131) only at level 3. 0x2E of 52 needs seven relics at
  least, all four of 0x54F..0x552 among them. Sources (by message): 0x54B and 0x54D stage 14 (`ST0E_00.MSG` 0x1E, 0x1F),
  0x54C stage 16 area 1 (`st10_01.msg` 0x2A), 0x54E stage 19 (`ST13_00.MSG` 0x1F), 0x550 and 0x551 stage 9 (`st09_00.msg`
  0x20, 0x23), 0x552 stage 26 (`ST1A_00.MSG` 0x1E); 0x54F not located (no message, chest record or `li` literal).
- **Measured with a forged survey card** (`story_card.py --set-flag 56..63` on the forest-entrance card, `relics.mcd`, never
  committed; not a route): the `museum-open` inputs plus a talk from (-421, -131) facing 1024 (`vis.json`, `wv/`): the visitor
  is in area 1, her question comes, and Yes sets 0x2F and gives 0x56B (pass 32108). With no relics area 1 holds the curator only.
- **X Buster 0x569, the Comic Book's object.** The kids' find-items are kind-0x28 records of 0x14 bytes, the same four in
  st0c, st10 and st11 (`D_8010D860`, `D_801149C0`, `D_8010E190`): variant 0, the Comic Book 0x555, at (1793, -1025, 5881);
  variants 1 to 3 (0x554, 0x553, 0x544) at (-5914, -257, -3061), (-1656, -641, -6751) and (-1603, -513, -3607). Stage 16's
  handler st10 `func_80100ADC` spawns the comic in area 0 when flag 0x21B is set and 0x229 (taken, `D_8010D8B0`) is clear
  (stage 12's `func_801012D4` and stage 17's `func_80100578` do the same for the beetle, 0x22A, and the stag, 0x22B). Stage 16's
  entry (st10 `area_spawns_and_near_actors.c:109`) sets 0x21B once 0x21A is set and Game_work +0x62 (`D_800C1B72`) is 0xB or more (45 at chapter 2 on
  these cards). 0x21A is set when Jim gets the saw (`st10_01.msg` 0x12; 0xE asks for it), the kids' base requisitions. Then
  Jim's trade (0x21) and the pile (0x2B) as above. Not played: no chain does the requisitions.
- **Weapon Plans 0x56A, the walkway.** Area 8's raised level (-385) is three north-south walkways (x about -9100, -6000 and
  -1900; chests on each, at (-8948, -385, -6400), (-5888, -385, -6400) and (-1792, -385, -4864), RAM snapshot `a8`) and the east
  platform with its ramp; area 7 (door 0 to area 8's (768, -385, -3712), door 2 back) has no other transfer door (its doors 1 and 2
  are local), off the east platform's corridor. The walkways start at the south hall (z about -9216 to -10240), which is split into walled cells: the arrival room's
  door 7 and door 6 lead to the cell x 0..1000 only (`wh/`: the walls at x 0 and 1000 hold the player). The hall's west cell is
  entered from area 4's door 2 ((9984, -8960) to (-10624, -1, -9984)). **By inputs** on `card-forest-entrance` (scratch,
  `ws9g/`): lane3's `pc_play_seg_forest_chapter3.press` to stage 3 area 0's north end, then stage 3 area 0 door 2 (slot 4, open
  from chapter 1: st03 `D_801152EC`) to stage 9 area 1 at 18410, its local doors 11 and 10, the corridor and a squeeze at
  (540, -2290), west and south, area 1 door 2 to area 4 at 22574 ((8096, -769, 5376), hp 90). Area 4's arrival corridor (x about
  9200..9700, z 4129..6623) ends at local door 4 (9472, 3840), which a CIRCLE from (9472, 4129) facing 0 does not open
  (`ws9h/`; the door sits on the -1153 level above that corridor: m7-pcplay52 below), so its ground hall, door 2, the walkway and the Weapon Plans are
  still not reached.
- **Development:** none of the three ingredients is held on any earned chain, so the laser is not developed and no card was made;
  `lake_boat_jump_nolife`'s laser and decomp's phase 2 stay forged. The crystal's relic gate (seven relics from stages 9, 14,
  16, 19 and 26, and the unlocated 0x54F) puts the earliest chain with all three open late, after those ruins.

### Jump Springs and stage 9 by inputs; relic census, door 4, the saw (m7-pcplay52)

- **Jump Springs by inputs.** Release-check `jump-springs-earned` (`config/pc_play_jump_springs.press`, from the earned
  `card-cardon-chapter4`, which owns the Spring Set 0x56C; same inherited forge as above: `uptown_nolife` equipment from
  `card-forest-entrance`, nothing new). Stage 14's lift (CIRCLE facing 2048, answer 0) up to stage 12 at 8590; the support car
  (pool `Pool_class60_records` slot 0, kind 0x11, heading 2048, owner reach box x -48..48, z 96..192): `Actor_seek_target`
  (`src/main/actor_actions.c`) sets Player_work +0x184 from a probe point ahead of the player, then `Stg_facing_check` needs the
  heading within 0x180 of the car's, and SUPPORT opens at 10192 from (3231, about 3500) facing 2048. Talk to Roll, Item
  Development (SUPPORT.BIN's submenu, DOWN DOWN), OK: "The Spring Set was used to make: Jump Springs!" sets 0x521 and clears
  0x56C; START, Special Items, Jump Springs, Yes sets Player_work +0x16B bit 0 (jump velocity -0x320 instead of -0x1C0,
  `actor_actions.c`); field again at 14650. The state line now prints `flag521` and `jump`. This replaces the `lake` preset's
  forged springs for any route after card-cardon-chapter4.
- **Stage 9 from stage 14.** The lift back down, stage 14's ledge (a 384 rise; an unsprung jump rises about 160) by a sprung jump
  near x -4128, stage 14's door at (-5376, -768, 4864) facing 2048 to stage 9 area 1 (6912, -1153, -2560) at 18686; area 1's
  bridges with two sprung jumps to its door 3 ((-1280, -1536, 256), facing 1024) and area 5 at 23588 ((9088, -1, 768)); end 23700,
  hp 93 (area 5's enemies hit the player from about 23720, hp 75 at 23750).
- **Same-card Redux comparison** (`jev_play.py replay`, step 50, 4900 to 23700, `build/pc/p52/rx/pc` against `build/pc/p52/rx/rx`):
  the same to 18750 (the lift, the car, the development, the equip, stage 14's ledge and stage 9 area 1); first difference at
  18800 (x PC 6809 vs Redux 6829, z -2560 vs -2528), on the first step in area 1; Redux ends in stage 14 at (-5376, 4608), so
  area 1's bridges and area 5 are checked on the PC only.
- **Relic census** (weights `St1c_scene_flag_weights`, 3..10 for 0x54B..0x552; level 3 needs 46 of 52):

  | relic | weight | where | on a chain |
  |---|---|---|---|
  | 0x54B | 3 | stage 14 area 1, a dig hole (`ST0E_00.MSG` 0x1E) | lane3's cardon segments pass area 1 (not dug) |
  | 0x54C | 4 | stage 16 area 1, the kids' pile (`st10_01.msg` 0x2A; after the requisitions) | no |
  | 0x54D | 5 | stage 14 area 2, a dig hole (`ST0E_00.MSG` 0x1F) | lane3's `seg_clozer_cardon_area2` passes (not dug) |
  | 0x54E | 6 | stage 19 area 5 (`ST13_00.MSG` 0x1F) | the Clozer chains pass stage 19 (area 5 not checked) |
  | 0x54F | 7 | not located: no message, chest record or `li` literal names it in any overlay | no |
  | 0x550 | 8 | stage 9 area 5, hole at x 4479..4609, z 4387..4601, y -401 (`st09_00.msg` 0x20) | `jump-springs-earned` reaches area 5 (not dug) |
  | 0x551 | 9 | stage 9 area 5, hole at x 5119..5249, z -1281..-1023, y -17 (`st09_00.msg` 0x23) | as 0x550 |
  | 0x552 | 10 | stage 26 area 0 (`ST1A_00.MSG` 0x1E) | decomp's Main Gate chain passes stage 26 (not dug) |

  Without 0x54F the most is 45, so level 3 needs 0x54F; the cheapest sets are 0x54F..0x552 (34) plus three of 0x54B..0x54E.
- **Stage 9 area 4's door 4.** Door 4 is a local entry (flags without 0x8000) at (9472, -1152, 3840), one of the pair 3/4 that
  bracket a room on the -1153 level; the arrival corridor from area 1's door 2 runs at -769 (x 9200..9700, z 4129..6623), 384
  below it, so the trigger probe of `func_80050C2C` / `func_800514FC` (a short step ahead of the player) finds no type-3 box there
  and nothing happens. Opening needs, in `func_80050C2C` (`src/main/collide_moji_hud.c`): the player on the door's level and side,
  heading within 0x200 of the entry's angle, the gate `func_80051970`, and the lock test `func_800519E4` clear (flags 0x7E0 and
  0x7E0 | the entry's low five bits). The input that meets it is not played: the 384 step is the rise a sprung jump climbs (stage
  14's ledge), so the Jump Springs, now earned, are the candidate.
- **Area 4 to door 2 and area 8 (planned, not played).** From area 5's door 1 ((3840, -384, -5888), facing 0) the arrival
  (-768, -1537, 3456) has a planned path (`plan2`, collision of a RAM snapshot) south along x -736, east along z -9120 to door 2
  (9984, 0, -8960, facing 3072) into area 8's west hall cell. From there the planner reaches the west walkway (-385, x about
  -8224..-8736) but not the east one holding hole 0x56A (x -1757..-1543, z -4097..-3967, y -401), even with climbs of 420 or 520;
  so 0x56A is still not reached, and its walkway's entry is not found.
- **The kids' saw.** The saw (item 0x548) is in Downtown's can 4, which gives it once flag 0x228 is set; a City Hall worker sets
  0x228 (`st06_00.msg` 0x3C) after Jim's 0x227. Neither is on an earned chain; on the forest card the can says "It's empty.".
  Jim taking it sets 0x21A (`st10_01.msg` 0x12).
- **Earliest point with all three.** The Weapon Plans' walkway and the X Buster's requisitions open in chapter 2-4 at the latest,
  but the crystal needs relic level 3 and so 0x54F, which is not located; the earliest point is therefore unknown, and no chain
  holds any of the three yet (the chains pass the holes of 0x54B, 0x54D, 0x550, 0x551 and 0x552 without digging them).
- **Not done (pcplay52 review P1).** m7-pcplay52 did not finish its requirements 1, 2 and 4: 0x54F is unlocated, door 4 is not
  opened, the Weapon Plans' walkway and hole 0x56A are not reached (the sprung-jump candidate is untried) and the earliest all-three
  point is unknown. They stay open; m7-pcplay53 (the orchestrator) takes the laser off the critical line and turns to damage before
  the Main Gate instead.

### Damage before the Main Gate: the census and the phase-2 bench (m7-pcplay53)

Census of everything that adds damage before the Main Gate boss (st1a arena, area 15; life 16,384), and a bench of each on decomp's
phase-2 best leg (`rh3/s5win23_w35_m2_m3_w6`, the `seg_ch9_chained_phase1` preamble from decomp's stage-8 card). Levels are
(attack, energy, range, rapid). Damage per shot is the slot table's column 0 at the attack level (`Weapon_slot_stat_tables`, read by
`Weapon_get_slot_hit_value` .. `func_80037664` in `src/main/camera.c`); the fire cycle is `Weapon_attack_start_frames` (12-byte rows, byte +1 plus the
rapid value the repeat threshold, byte +3 auto-repeat; `weapon_attacks.c` case 2). Passes per shot are measured in Main Gate area 9
(1,200 passes of fire, `B53_WEN` scratch logger of the armed slot's energy; not committed). A pass is about 1/29 s (a PC run of
10,400 passes took 21,259 vblanks at 59.94 Hz). Ownership is flag 0x4C0 + slot; the part flags are the ones in the parts table
above. Prices are Roll's, in Zenny as her Enhance screen shows them: 100 times the `D_8008D8EC` halfwords (m7-pcplay54, below).

**Forges (m7-pcplay53 review P3).** This census is a measured survey, not an earned upgrade. Each benched weapon was forged onto a
scratch copy of decomp's stage-8 card (story_card's special-weapon preset under a temporary name, `wforge.py`, not committed), so
its levels, energy and the armed slot were written into the card, not bought. The chest leg below starts from
`card-forest-entrance`, which inherits the `uptown_nolife` equipment forge. The upgrade earned by inputs is m7-pcplay54's (next
section); none of the benches below is one.

| Slot | Weapon | Owned / part flags | Levels benched | Roll's price for them | Damage a shot | Passes a shot | Damage a pass (a second) | Bench boss minimum (death pass) |
|---|---|---|---|---|---|---|---|---|
| 1 | Buster (chain: 0x502 + 0x505 + 0x514) | parts 0x502, 0x505, 0x514 | 7/2/2/1 | inapplicable (shop parts, owned) | 90 | (the leg) | 2.5 (74) over the leg | **4,414** (49682), the reference |
| 2 | Machine Buster | 0x4C2 / 0x55B (Downtown chest 2, (-3978, -1, 6739)) | 2/2/0/2 | 39,400 | 48 | 4.0 | 12 (350) | TRIANGLE only 13,612; alternating 12,218; both at once 7,718 (47504) |
| 3 | Powered Buster | 0x4C3 / 0x559 (st09 area 7 chest, (-3328, -769, 2304)) | 2/1/0/0 | 19,500 | 256 | 35 | 7.3 (214) | not benched: arming it without a stage load stops the PC build on a forged state |
| 4 | Drill Arm | 0x4C4 / 0x562 (Main Gate area 0 chest, (256, -1, -1728)) | 2/1/0/0 | 16,000 (the review's 1,600 = 300 + 800 + 500 in the table's tens) | 32 a tick | held (1 energy a pass) | not measured (tick rate) | not benched (as slot 3) |
| 5 | Grenade Arm | 0x4C5 / 0x55A (Cardon sub-gate chest 0x44) | 1/1/0/0 | 7,700 | 32 | 23 | 1.4 (41) | not benched (as slot 3) |
| 6 | Spread Buster | 0x4C6 / 0x566, 0x567 (st09 chests 0x49, 0x4D), 0x568 (stage 15 gift) | 2/1/0/0 | 152,000 | 96 | 34.5 | 2.8 (82) | not benched (as slot 3) |
| 7 | Vacuum Arm | 0x4C7 / 0x55E, 0x55F, 0x560 | - | inapplicable | inapplicable (no damage) | - | - | inapplicable |
| 8 | Active Buster | 0x4C8 / 0x563 (Clozer sub-gate chest 0x4B) | 0/0/0/0 | 0 (its first ATK step is 30,000) | 32 | 7.75 | 4.1 (121) | 16,256 (45662) |
| 9 | Blade Arm | 0x4C9 / 0x564 (not located), 0x565 (st09 chest 0x52) | 2/0/0/0 | 12,000 | 96 | 23.5 | 4.1 (120) | not benched (0x564 not located) |
| 10 | Grand Grenade | 0x4CA / 0x561 (stage 3 area 5 gift) | 0/1/0/0 | 50,000 | 32 | 26 | 1.2 (36) | not benched (as slot 3) |
| 11 | Splash Mine (chain: owned, armed, 0/0/0/0) | 0x4CB / 0x558 (junk store reward) | 0/0 → 1/2 | 0 → 5,400 | 64 → 96 | 62 | 1.0 → 1.5 (30 → 45) | 15,860 → 15,040; alternating 12,968 |
| 12 | Shield Arm | 0x4CC / 0x55C, 0x55D | - | inapplicable | inapplicable (no damage) | - | - | inapplicable |
| 13 | Shining Laser | 0x4CD / 0x569, 0x56A, 0x56B (m7-pcplay51/52, off the critical line) | 0/0/0/0 | 0 | 12 a tick | held | not measured (tick rate) | 15,388 (46328) |

Buster parts (`0x8008FE60` via `Buster_levels_rebuild`, prices `D_8008FD3C`): attack 7 (90 a shot) already comes from 0x502 + 0x505, and
the third slot's Omni-Unit 0x514 gives the only rapid level; no rapid part is sold. The buster is at its shop maximum on the chain.

- **Result (only the configurations benched).** With the levels and fire presses in the table, on decomp's one leg, none of the
  benched specials (slots 2, 8, 11, 13) beat the buster alone; slots 3, 4, 5, 6, 9 and 10 were not benched, and other levels or
  presses were not tried. In those benches, firing a special interrupted the dodges the leg was found with, so the player died
  1,700 to 4,000 passes sooner. The best benched rate was the Machine Buster at 2/2/0/2 fired with the buster: 8,666 damage in
  2,544 passes (3.4 a pass, against the buster's 11,970 in 4,722, 2.5 a pass).
- **Arming before the stage load.** Choosing slot 3 or 4 (`+0x172`) at pass 13500, before stage 26 loads, keeps the preamble until
  pass 14150 (stage 26 area 9, z 20992 instead of 20736): a heavy weapon changes the walk, so it needs a re-walked preamble as well.
- **By inputs.** Downtown chest 2 opens by inputs from `card-forest-entrance` (doorroute walk in from the Flutter, the east side at
  (-3910, 6726), CIRCLE facing 1024; the message at pass 7874). That card carries the `uptown_nolife` forge. m7-pcplay53 did not
  develop or enhance the weapon (m7-pcplay54 below develops it by inputs). The chain's stage-8 card has 0x55B clear, and its
  preamble crosses Downtown (stage 5, passes 11500..12200).
- **For decomp.** Keep loading the stage-8 card unchanged. In these benches a weapon helped only with a re-walked phase-2 leg. The
  Machine Buster is the first candidate (part on the chain's own path, no heavy-weapon walk). The Powered Buster is second (7.3 a
  pass on paper, its part behind stage 9 area 8's unreached route, and it changes the walk).

### The Machine Buster by inputs and phase 2 with it (m7-pcplay54)

**Where it was done.** On decomp's chain: its `seg_ch9_chained_stage8_card` and the `seg_ch9_chained_maingate` presses. They are
on decomp's branch, not on lane6 or master, so this was run in a scratch worktree of decomp's tip (`4c2ec38b7`, PC build only). It is
not saved as a card and no milestone is added: a lane6 entry cannot start from decomp's ids, and the task forbids a master merge.
Lane6's own chain cannot earn the weapon at this point. On `seg_heal_stage8_card` the same walk to chest 2 gets "It's empty."
(0x55B and 0x4C2 clear, 5,250z, slot 13 armed by the inherited forge). Its opened flag 0x402 (0x400 + chest id) is clear on both stage-8 cards, which differ in
94 scene flags (85 set only on decomp's, 9 only on lane6's), so why the chest is empty on that chain was not traced.

**The part, the development and the arming, all by inputs (PC, `--cd-timing cpu`).**
- *Chest 2* on the first Downtown crossing (doorroute walk from pass 5650 over the stage-8 card's own presses):
  - a 20-step wait lets a car pass (at 10 or 30 steps a car pushes the player off the route);
  - the walk goes to (-3910, 6739) and presses CIRCLE facing 1024 twice: "It's a garbage pail", and 0x55B is set at pass 6226;
  - then CIRCLE facing 3992 at (780, 8167) opens the door to stage 9 (7774).
- *Stage 9 and stage 27 area 2*: decomp's own presses.
- *The support car*:
  - its place is `Game_work` +0x78..0x7A = (1, 27, 1) from stage 8 to the Main Gate, so it stands in stage 27 area 1;
  - areas 1 and 2 are one map: walking +x at about x 1,250 moves z by 7,168 with no CD request;
  - the walk goes to (-3175, 1664) and presses CIRCLE facing 1024. The question (text 0xD2) is answered with the cursor on 0
    (the walker's `sel`), and SUPPORT opens (main state 5) at pass 9932.
- *Roll*:
  - Talk to Roll → Item Development (DOWN, DOWN, CROSS) → OK. After "Ta-da!", 0x4C2 is set at pass 12260.
  - Special Weapons → Change Weapon → UP to the Machine Buster → CROSS: `Player_work` +0x172 becomes 2 at pass 13710 (it was 11,
    the Splash Mine).
  - Enhance Weapon shows the first ATK step as "Cost: 3400 zenny" with 4,600z held. Nothing was bought: the shop's Life Gauge and
    Energy Canteen need 1,650z, and the cheapest Machine Buster steps are SPC 1,200z and RNG 2,600z.
- *Back to the Market*: across the area-1/2 seam to door 1 of area 2, CIRCLE facing 2048 at (6144, 24672); stage 4 at pass
  17782. That is CD request 29 against decomp's 24, so decomp's later `cd:N+K` presses are moved by +5.
- *The Junk Shop* by decomp's moved presses: life max 112 and the Canteen.
- *Out of the Market*: the moved presses stop at (-3634, 3545) against a different crowd (`rand()` has moved). A walk to door 1
  (-3584, 2990), CIRCLE facing 0, reaches Downtown at 20738.
- *To the Main Gate*: decomp's moved presses again: stage 25 at 21400, stage 18 at 22300, stage 26 (the Main Gate) at 23200.
  There life is 112, the Machine Buster is armed with 128 energy, and 0x4C2 is set. 0x55B is clear again: Roll's development takes
  the part (review P1's GDB probe: 0x55B set by pass 6250, clear by 11200, 0x4C2 set by 12300).

Lane6's own `pc_game` replays the whole file (1,538 presses, `jev_play.py replay --backend pc`) to the same end: stage 26 at pass
23400, hp 112. Redux (`~/MML1/bin/pcsx-redux`, same card, step 50): first difference at pass 5100 (same to 5050; main state PC 3
vs Redux 2), in stage 8 just after the Continue and before any of this task's presses. Redux stays in Downtown and enters stage 25
at 17800 with hp 96, so the detour is checked on the PC only.

**Captures (review P1, 2026-11-14).** Retained locally (gitignored, never committed) in `.team/m54/captures/` (its `README.md`
lists each file), with the screenshots in `build/m54/captures/route/`:
- *The route*, rerun on lane6's `pc_game` (the code of `e5b3684d9`, `--cd-timing cpu`, the same card and press file): the state line
  every 10 passes (`route/state.log`) and a read-only GDB probe of the flags every 50 (`route/flags_gdb.out`). The 4,600z (balance
  460) comes with the card and is the same up to the Junk Shop, which spends it to 75 (18820..19520); chest 2's opened flag 0x402 is
  set by 6150 and 0x55B by 6250 ("It's a garbage pail..." at 6300); 0x55B is clear by 11200 and 0x4C2 set by 12300 ("Machine
  Buster special weapon!"); `wsel` (+0x172) goes 11 → 2 at 13710; stage 4 at 17770, 5 at 20730, 25 at 21390, 18 at 22280 and
  26 at 23200 with hp 112. The Enhance screen (4,600z, "ATK Level 1 ... Cost: 3400 zenny") was captured by adding DOWN/CROSS
  presses at the idle Roll menu (14100..14350), so it is a probe beside the route, not part of it.
- *Redux*: the 16:38 comparison's two probe logs and its result (`redux/`).
- *The bench*, rebuilt in a scratch worktree of decomp `4c2ec38b7` with the two scratch hooks written again from the description
  below (`bench/scratch-hooks.patch`): the plain buster leg (`.team/m54/base.json`) gives 4,414 (49682) and `.team/m54/r6_58.json`
  with `M54_MB=44960,0,0,0,0` gives 1,466 again, with the same losses (47858, 48374, 48452, 48530), life 0 at 48866 and the game
  over at 49340 (`bench/base_plain/`, `bench/r6_58_mb/`).

**The Main Gate.** Decomp's area 6 to 3 waypoint route (segroute66 `mg4/v003`, its leading wait dropped) was walked live from the
area-6 moment (27620..27720 tried). Area 1 was reached with life 48 at best (27630; decomp's run reached it with 88). The walk
stopped there: area 1's hunt and area 2 are decomp's open segroute78 work, which this task leaves alone.

**Phase 2 with the Machine Buster: a scratch bench, a RAM poke, not an earned state.** Decomp's phase-1 preamble from its
stage-8 card was used, with a scratch hook in `pc_jev_state_text` (`M54_MB=pass,a,e,r,p`, not committed). At that pass the hook
sets 0x4C2, the four level bytes of slot 2, a full energy, and +0x170 / +0x172 = 2, +0x44E / +0x44F = 1. A card forged with the
weapon cannot be used: the preamble is lost in the Main Gate (stuck at CD request 42), because an armed special changes the walk.
The walker has a scratch per-sub-mode fire option (`sseq`, `dfire`: TRIANGLE held during the dodge steps), also not committed.
About 930 runs were made, each to pass 54000.
- *Firing.* The Machine Buster fires while R2+TRIANGLE is held. Taps of 4 passes fire about once (energy 128 → 126 in 2,000
  passes). A 20-pass hold spends 44 energy for 6,616 damage at level 0, about five times the buster's rate, but the hold stops the
  dodges.
- *Levels.* The weapon was armed at pass 37000, before the arena loads (armed at 44960, any level reads as 0). Only the rapid byte
  changed the output: held fire did 6,616 / 7,240 / 9,196 damage at RPD 0 / 1 / 2. The ATK and ENG bytes changed nothing; ATK 7
  equals ATK 0. Whether Roll's own enhancement also updates a value the poke misses was not checked. RPD 1 costs 5,000z, more than
  the chain holds.
- *Best boss life with it: 1,466* (life 0 at 48866, game over at 49340), against the buster's 4,414 (49682). No run won.
  - The leg: decomp's phase-2 buster leg (R2+SQUARE taps, dodge windows sub 2 t 34..54, sub 3 t 22..48), with sub-mode 6 changed
    to the window t 24..56 and the cycle "R2+TRIANGLE 38, UP+LEFT 4" (Machine Buster held 38 passes, then a 4-pass step). Found by a
    64-run random search (seed 5454); saved as `.team/m54/r6_58.json` for the orchestrator (scratch walker options).
  - It loses its life in the same places as the plain hold: 16 in sub-mode 3 (47858), then 16 + 16 + 20 in sub-mode 6 at 48374,
    48452 and 48530, from the ring of falling shots (kind 50) dropped around the boss at (-569, 336). It uses only 41 energy
    (128 → 87): sub-mode 6 begins at 48314, late in the fight.
  - Climbs around it gave nothing better (72 + 96 + 32 + 96 + 144 runs): hold 34..46 and the step's direction, two-step cycles; any Machine Buster fire
    in sub-modes 1..5 (every such change moves the fight and leaves the boss at 6,400..14,000); a dodge over the whole of
    sub-mode 6 with fire while moving (1,594; the 48374 hit still lands); other sub-3/sub-2 windows and jump radii.
  - Before that search: the held Machine Buster in sub-mode 6 alone 4,734 (hold 20), 3,930 (hold 36), 3,546 (window t 20..52),
    2,822 (a hold then a step);
  - the Machine Buster in sub-mode 6 while dodging: 4,894;
  - in sub-mode 1: 6,330;
  - in sub-mode 5 (the boss stands still): 5,456 at 46790. This one does the most damage, 10,928 in 1,830 passes, then dies.
- *Where life is lost.*
  - The buster leg loses 72 in sub-mode 6 and 16 in sub-mode 3.
  - The sub-mode-5 Machine Buster leg is hit by the first jump (sub-mode 3, 16 + 24 at passes 45758 and 45770) right after its
    first burst, then in sub-mode 2 (32, then 16).
  - These did not find a dodge for that jump: grids over the jump radius, the landing height, the hold, running straight away,
    and the windows of sub-modes 2, 3 and 6 (24 + 32 + 16 runs).
  - The cause: when that jump starts, the player stands 1,673 from the boss, beyond the leg's 1,500 jump radius, so it runs only
    in the window t 22..48, and the landing comes at about t 36. With a radius of 2,000..3,000 and the window from t 0 or 8
    (18 runs), the very first jump hits instead: 72 lost in sub-mode 3, boss minimum 11,464.
- *The Energy Canteen.* Decomp's START-screen heal presses (segroute70) stall the fight on this chain: the screen does not close,
  and the boss is barely hurt (14 runs).
- *Next.* From the 1,466 leg: dodge the sub-6 ring hit at 48374 (it is set by the state when sub-mode 6 begins), or spend the
  87 unused energy without moving the fight before sub-mode 6. Or keep the sub-mode-5 bursts, which do about 6 damage a pass with no dodge needed, and find a dodge for the jump that
  follows them. Alternatively, earn RPD 2 (15,000z): a refractor farm leg, or the sale route's Omni-Unit sale of 24,600z.

### The Machine Buster on the earned chain (m7-pcplay56)

**Why not from the heal terminal.** On lane3's earned chain (`card-earned-ch9-heal-terminal`, lane3 `f5907518c`'s release run)
Downtown chest 2 is already open (its flag 0x402 set) and 0x55B and 0x4C2 are clear, so the recipe cannot run there. The saved
cards of that chain show where (`story_card.flag_value` on each card): 0x402 is clear up to `card-lake-earned-boat1-won-survey` and set
from `card-lake-earned-life-ruins-survey` on. A read-only GDB probe of segroute71's life_ruins replay (every 50 passes) shows
0x402 set by 17000 and 0x55B by 17050 (the chest), then 0x55B clear at 24650 with the balance 38 → 198: the Junk Shop buys the Motor
(0x55E, 1,280z) and the Blumebear Parts (320z), which segroute71 needs for its Life Gauge, Power Raiser and Range Booster (wallet
1,980z, 100z left). So `card-lake-earned-boat1-won-survey` (chapter 5) is the last earned card from which chest 2 still gives the part.

**`card-lake-earned-machine-buster`** (`config/pc_play_seg_lake_earned_machine_buster.press`, PC, `--cd-timing cpu`):
- Presses to 17248 are segroute71's (Continue, the Lake, Uptown, Downtown, chest 2: "It's a garbage pail...", 0x55B set by 17050).
- From 17250 (`doorroute.py walk`): south across Downtown and through its Uptown door (CIRCLE facing 1024 at (-6199, 3551)), then
  west along Uptown's lower road. The support car stands in Uptown area 0 in chapter 5 (`Game_work` +0x78..0x7A = 1, 8, 0): pool
  `Pool_class60_records` slot 0, kind 0x11, at (-6368, -1025, 1664), heading 0. CIRCLE facing 0 from (-6368, 1950) opens SUPPORT (main
  state 5) at 20484, with no question.
- Roll, with pcplay54's menu presses moved to that pass: Talk to Roll → Item Development (DOWN, DOWN, CROSS) → OK; 0x55B is clear
  by 21750 ("The Blumebear Parts were used to make..."), 0x4C2 set by 22850; Special Weapons → Change Weapon → UP → CROSS: `wsel`
  (`Player_work` +0x172) 11 → 2 by 24300; Leave (DOWN, DOWN, CROSS at the main menu).
- Back east through Uptown (its Downtown door: CIRCLE facing 3072 from (9283, -518)), across Downtown to its Market door (CIRCLE
  facing 0 at (5549, -1606)): the Apple Market (stage 4 area 0, (-3584, 3072)) at 27502, the place segroute71's leg reaches at 18600
  before its Junk Shop. Card at 27698: life 56 of 80, 380z (`zenny_raw` 38, as on the start card: Roll's development is free),
  chapter 5, the Machine Buster armed, buster 1/1/0/0, parts 14/16. No forge.
- **m7-pcplay68 (no hit, life 80):** pcplay56's three car hits (11600 and 15922 in Downtown, 19726 in Uptown) are walked round
  (`livewalk.py`, the kind-4 car-shot dodge). Downtown live from 11546 to the chest-2 spot, three replay R1 taps for the facing,
  pcplay56's presses from 12582 moved by -372; live again from 14816 to the Uptown door, a 1-pass nudge, the 18-press turn and
  CIRCLE; Uptown live to (-6382, 1941), 24 L1 and CIRCLE into the SUPPORT scene (the player snaps to (-6368, 2016) facing 2048),
  then pcplay56's presses from 20484 moved by -2798. A pause after the Uptown entry alone does not do: the old Uptown presses were
  tuned after hit 3's knockback. Card at 24900: life 80, every other checked fact (place, 380z, wsel 2, parts, flags, chapter) and
  the saved flag region the same as at 27698.
- **m7-pcplay68fix: the three cards against BASE's (6b0332792's routes, not the first pcplay68 candidate).** Both chains replayed from
  one boat1-won-survey card (`build/pc/p68fix/`). State line at the last pass before the save (74 fields): machine-buster 27697
  against 24899, key2 11789 against 11535, key3 11899 against 11963 differ in `hp` (56/32/32 to 80), `pass` and `rand_calls` only
  (2291/1971, 8846/8829, 7189/7188). `rand_calls` is pc_game's count of `psyq_rand` calls since the process started
  (`src/pc/psyq/libkernel.c`); it is not saved, every leg starts a new process, and the game calls no `srand`
  (`src/pc/runtime/kernel.h`). On the card it shows only as the six seal seed words (`rand()` outputs, P16) and the result words.
  The children replayed from the old and the new card (ruins and key1 under machine-buster, key2-home under key2) give
  byte-identical state logs, `rand_calls` included. Save images, word by word outside the seal: play time (+0x30..+0x37 glyphs,
  +0x104, +0x108, +0x180) and life (+0x1CC) on all three; key2's card also differs in five words at +0x16F8..+0x171B of the
  0xA00-byte block `Map_visit_words` saved at +0x1280 (one bit column set where BASE's walk cleared it, one bit cleared where BASE's was
  set). Measured per descendant (m7-pcplay68fix2 corrects the first note, which had all five carried into key3): key2-home has the
  same five words; key3 has three, +0x1710 and +0x1714 XOR 0x10000000 and +0x1718 XOR 0x10010000 (the key3 leg left the words at
  +0x16F8 and +0x1708 equal on both chains); its child gate (`card-lake-earned-mb-gate`, replayed from both key3 cards, `build/pc/p68fix2/`)
  has the same three, and its other differing words are play time and seal words only (life the same, 80), its state log
  byte-identical. Key2-home's state log is the same from either card. The rest of each
  128 KiB card is identical.
- **m7-pcplay68fix2: the block is the map's visited-cell record, so the three cards are kept (user ruling 2026-11-17).** The ruling:
  those words may differ from BASE's only if `Map_visit_words` is the area map's visited-cell record; if it could change play, the cards
  are restored. Lane6's m7-pcplay69fix (c1cc30957, `docs/key-facts.md` on its branch) identified the block from the code, and this
  tree agrees: the only code that names it, or any address in 0x800BC9B8..0x800BD3B7, is `func_8005DBB4` (mode 0 fills it with -1, so
  every cell starts unvisited; mode 1 copies the loaded image's +0x1280 in), `Save_image_build` (copies it out to +0x1280), and, through
  the row pointer `D_8009882C` that `Map_overlay_select_stage_row` picks from the 12-byte stage/area table `Map_stage_rows`, the per-frame writer
  `Map_clear_near_bits` (`func_8005DCDC`, clears the bits of the 3x3 cells round the player) and the SELECT map screen `func_8005E144`
  (draws the cells whose bit is clear). No overlay, enemy, pickup, door or event code reads it. Key2's words +0x16F8..+0x171B are
  block offsets 0x478..0x49B, inside the bitmap of stage 0x14 area 1 (Lake area 1, 32x19 cells, image +0x16D9..+0x1724). So they
  only change which Lake area 1 cells the map screen shades.
- **m7-pcplay68merge: master's pcplay70 machine-buster card kept, key2 and key3 kept on it.** Master's m7-pcplay70 brings
  `card-lake-earned-machine-buster` to 80 of 80 by Data's Energy Charge at the Uptown support car (card at 28346); pcplay68's
  walk round the car hits (card at 24900, above) is dropped in the merge (press file and entry are master's). key2 and key3 were
  replayed on master's chain (`release_check.run_one` from New Game to key1 on the merged manifest, then master's and this
  branch's key2, key2-home, key3 and gate from that one key1 card; `build/pc/p68merge/`). Both of this branch's legs end at the
  same place with life 80; against master's (life 32) the state line at the last pass (72 fields) differs only in `hp`, `pass`
  (11789/11535, 11899/11963) and `rand_calls` (8828/8811, 7171/7170). The children key2-home and gate give byte-identical state
  logs from master's and this branch's cards, so both cards are kept (state-identity ruling 2026-11-17).

**For the release chain.** The card does not join lane3's chain by itself: segroute71's Junk Shop sells the part for 320z of its
1,980z, so from this card its purchases are 220z short (Life Gauge 500z, Power Raiser 860z, Range Booster 520z against 1,660z);
one buy has to wait for later money (the Clozer refractors bring 850z by area 9). m7-pcplay57 (below) makes that choice.

**Redux** (`~/MML1/bin/pcsx-redux`, lane6's boat1 card, the same press file, state every 50 passes): first difference at pass 5900
(same to 5850): the `rand()` call count alone (PC 54, Redux 52), in segroute71's inherited presses on the Lake, before any of this
task's; the first other field at 10150 (yaw PC 2516, Redux 2436). Redux ends in Uptown (stage 8) with life 80 at 27700, so the
detour is checked on the PC only, like pcplay54's. The PC replays the whole file to stage 4 at (-3584, 3072), life 56.

### The Machine Buster branch through the Lake (m7-pcplay57)

**Item names.** Seen on the Junk Shop's screens: segroute71's "Power Raiser" (860z) is the **Sniper Unit** (part 0x509, id 10,
energy +1, range +2) and its "Range Booster" (520z) is the **Power Raiser α** (0x50A, id 11, attack +2). The Life Gauge (500z,
max life 80 → 96) is an Item. From `card-lake-earned-machine-buster` the Motor 0x55E sells for 1,280z: 1,660z against the three
buys' 1,880z, so one waits.

**Which one waits (the bench).** Each of lane3's 21 leg cards after its Junk Shop was forged once per choice (measurement only, not
committed: `story_card.py` on lane3's saved cards; S = no Sniper Unit (buster 3/0/0), P = no Power Raiser α (1/1/2), L = no Life
Gauge (max life 80, segroute71's parts)) and each leg's own presses replayed from it. Min / end life per leg (negative = killed):

| Leg | lane3 | S | P | L |
|---|---|---|---|---|
| key1 | 66/66 | -40 | 66/66 | 50/50 |
| key2 | 48/48 | -48 | 48/48 | 32/32 |
| key3 | 48/48 | 0 | 48/48 | 32/32 |
| boss-won | 32/32 | -32 | -32 | 16/16 |
| takeoff | 16/16 | -40 | 16/16 | **-32** |
| clozer-area5 | 96/96 | 96/96 | -12 | 80/80 |
| clozer-area9 | 56/56 | -40 | 24/24 | 40/40 |
| clozer-key535 | 16/16 | -40 | 16/16 | **-40** |
| clozer-guidance-flutter | 64/64 | -40 | -40 | 48/48 |
| clozer-boss | 0/0 | -64 | -16 | 0/0 |
| clozer-console | 4/4 | -32 | 4/4 | **-4** |
| clozer-air-first | 96/96 | killed | killed | 80/80 |
| clozer-air-win | 67/67 | killed | killed | 51/51 |

(The other legs, key2-home, gate, generator, active-flutter, key534, roof, city-heal and the ch9 heal terminal, take no damage.) S
loses 12 legs, P 6, L 3: **the Life Gauge waits**. Its 16 points only matter where lane3 ends a leg with 16 or less.

**`card-lake-earned-mb-ruins`** (`config/pc_play_seg_lake_earned_mb_ruins.press`): segroute71's life_ruins presses from its Apple
Market control pass 18695, 13,604 passes earlier, to 19346; at the Junk Shop the Life Gauge is declined (DOWN, CROSS: No;
TRIANGLE) and the Motor is sold; the Power Raiser α and the Sniper Unit are bought and equipped as segroute71 does (280z left). Then
a `doorroute.py` walk to the Uptown support car, Roll's Special Weapons → Change Weapon back to the old special weapon (wsel 2 → 11
at 22480; the Machine Buster stays developed), a walk to segroute71's Lake door spot (-6704, 2304), and its presses from 35210 on,
10,876 passes earlier: boat 634 of 2048, the ruins' entrance at 41690, life 80.

**Why the old weapon.** From the Machine Buster card with wsel 2 the Lake legs replay with segroute71's inputs (Continue hands over
1 pass later, so +1) as far as the gate, but the boss leg kills Mega Man: from the boss room the game's `rand()` count differs (5200:
1,341 with wsel 2, 1,512 with wsel 11, the same card and inputs), so the fight differs. Lane3 never fires the special weapon; the
selected weapon alone changes the stream. With wsel 11 every Lake leg replays unchanged (delta 0) with L's life values.

**The legs** (each `card-lake-earned-mb-<leg>`, `chain: copy`, no forge of its own (the inherited Woods 0x604 one stays in the
ancestry); buster 2/1/2/0, parts 10/11 throughout; lane3's press file, frames and input hash unchanged except the five own files
below). Life is the leg's end with max life 80; segroute71's life (max 96) in brackets.

| Card | Start | Ends | Life | Zenny | wsel |
|---|---|---|---|---|---|
| mb-ruins (own file) | card-lake-earned-machine-buster | stage 20 area 0, ruins entrance | 80 | 280 | 11 |
| mb-key1 | mb-ruins | area 1 | 50 (66) | 280 | 11 |
| mb-key2 | mb-key1 | area 2 | 80 (48; pcplay68, was 32) | 280 | 11 |
| mb-key2-home | mb-key2 | area 1 | 80 | 280 | 11 |
| mb-key3 | mb-key2-home | area 2 | 80 (48; pcplay68, was 32) | 280 | 11 |
| mb-gate | mb-key3 | area 4 | 80 | 280 | 11 |
| mb-boss-won | mb-gate | area 4, the Lake boss won | 16 (32) | 280 | 11 |
| mb-takeoff (own file) | mb-boss-won | Clozer, stage 27 area 6 | 48 (16) | 280 | 11 |
| mb-clozer-area5 | mb-takeoff | stage 19 area 5 | 80 | 280 | 11 |
| mb-clozer-area9 | mb-clozer-area5 | stage 19 area 9 | 40 (56) | 1,030 | 11 |
| mb-clozer-key535 (own file) | mb-clozer-area9 | area 8, key 535 | 80 (16) | 1,030 | 11 |
| mb-clozer-generator | mb-clozer-key535 | area 8 | 80 | 1,030 | 11 |
| mb-clozer-guidance-flutter | mb-clozer-generator | area 11 | 48 (64) | 1,030 | 11 |
| mb-clozer-active-flutter | mb-clozer-guidance-flutter | area 11, the Active Buster | 80 | 1,030 | 8 |
| mb-clozer-key534 | mb-clozer-active-flutter | area 5 | 80 | 1,030 | 8 |
| mb-clozer-roof | mb-clozer-key534 | area 6 | 80 | 1,030 | 8 |
| mb-clozer-boss | mb-clozer-roof | area 8, the boss won | 0 (0) | 1,030 | 8 |
| mb-clozer-console-area4 (split) | mb-clozer-boss | area 4 entered | 8 | 1,030 | 8 |
| mb-clozer-console (own file) | mb-clozer-console-area4 | area 2, the console | 80 (4) | 1,030 | 8 |
| mb-clozer-air-first | mb-clozer-console | stage 23 area 3 | 80 (96) | 1,030 | 8 |
| mb-clozer-air-win | mb-clozer-air-first | stage 27 area 8, chapter 8 | 51 (67) | 1,030 | 8 |
| mb-clozer-city-heal (retired by m7-pcplay58: mb-city-gauge) | mb-clozer-air-win | stage 25 area 3 | 80 | 1,030 | 8 |
| mb-heal-terminal (own file) | mb-clozer-city-heal (m7-pcplay58: mb-city-gauge) | stage 26 area 0, the Main Gate heal terminal, chapter 8 pending 9 | 80 (96) | 1,030 | 8 |

**How far: lane3's `card-earned-ch9-heal-terminal`, reached.** The last card stands where segroute75's does ((-1578, 3789), the
same chapter, pending chapter and story flags) with the Machine Buster developed and max life 80; Zenny 1,030 (segroute75: 850,
its chain bought the Life Gauge). wsel: the old special weapon (11) is needed from the Lake boss on (above); lane3's own
active-flutter presses then select the Active Buster (wsel 8, pass 6750), as on lane3's chain. The Machine Buster (wsel 2) is never
needed on these legs; it stays developed for the player to select.

**The takeoff** (`config/pc_play_seg_lake_earned_mb_takeoff.press`). Segroute71's takeoff presses from
`card-lake-earned-mb-boss-won` (Continue: life 80) take 16 in area 2 (pass 10141) and 64 in area 0 (11513, 11592): killed at
11600. What did not work: a card split at the area-0 entry (Continue refills to 80, but the new `rand()` stream makes area 0 take
32, 40 and more), and one-press dodges in area 0 (three of 44 survive with 8 but no longer finish the room). What works: CROSS added
to the press at 10118 (a jump; the only one of 72 one-press changes at 10076..10142 that keeps the route) enters area 0 with 80;
from 11140 a closed-loop walk (`doorroute.py walk`, no fighting) follows segroute71's area-0 path (one 32 hit: 48) to its spot
(249, -27343), turns to 4064 (its 4056), and segroute71's own presses from 12272 on, 42 passes earlier, take it north to
(268, -29711) and on through the takeoff to Clozer: stage 27 area 6 (-64, 192), life 48 (segroute71: 16).

**Key 535** (`config/pc_play_seg_lake_earned_mb_clozer_key535.press`). Segroute71's presses from `card-lake-earned-mb-clozer-area9`
(Continue: life 80) meet a reaverbot in area 9 that hits 40 at 5462 and 40 at 6414: killed (segroute71 ends that leg at 16 from
96). 80 one-press changes (CROSS, LEFT, RIGHT, DOWN at 5380..5460 and 6330..6412) and 20 start delays (1..40 passes) all died.
What works: a closed-loop walk from 5200 to area 9's door (-6749, 5839) at 5596, untouched; L1 30 at 5600 and CIRCLE at 5638 (area
8 at 5720); then segroute71's presses from 6716 on, 996 passes earlier: key 535 at (-6200, 781), life 80.

**The console** (`config/pc_play_seg_lake_earned_mb_clozer_console.press`). Segroute71's presses from `card-lake-earned-mb-clozer-boss`
(Continue: life 80) take 32 in area 9, 40 in area 5 and 12 in area 3: killed at 8800 (segroute71 ends at 4). The
split: `card-lake-earned-mb-clozer-console-area4` is segroute71's own file cut at the area-4 entry (`press_count` 337, card at 7872,
life 8). Its Continue (life 80) restarts at area 4's door and walks in as segroute71 does (its 7891 is this file's 5199); its
presses from 7878 on, 2692 passes earlier, cross area 4 untouched; area 3 by segroute71's presses takes 60 and ends off route, so a
closed-loop walk from 5862 goes north through area 3 to its door (-288, 2255), untouched; CIRCLE at 5996..6020 (area 1 at 6078, its
8968); segroute71's presses from 8976 on, 2890 passes earlier: the console, area 2 (256, 128), life 80, every story flag as
segroute71's.

**The lost fights (item 3).** Three fights were lost with segroute71's inputs at max life 80: the takeoff's area 0, key 535's area
9 and the console's areas 9-3, each by 4..40 points (the bench's L column). Each lever was a new path, not more life: a jump plus a
closed-loop walk (takeoff, best 48), a closed-loop walk (key 535, best 80) and a card split plus a walk (console, best 80). No leg
is now lost. Buying the Life Gauge earlier does not reach them: 280z after the Junk Shop (selling the old Power Raiser and Turbo
Charger too would give about 80z), no Zenny on the Lake legs, and the refractors' 750z come at the end of the area-9 leg, inside
Clozer, with no shop before the console. The first shop after them is in the city (from mb-clozer-air-win, 1,030z): m7-pcplay58
bought the Life Gauge (500z) there by inputs (`card-lake-earned-mb-city-gauge`: max life 96, flag 0x523, 530z; next section).

**Redux** (`~/MML1/bin/pcsx-redux`, `jev_play.py replay`, state every 50 passes, compared with the PC's): the ruins file from
`card-lake-earned-machine-buster` is the same to pass 13150; the first difference is at 13200 (x PC -3610 vs Redux -3577, z 3497 vs
3528), in the Apple Market after the Junk Shop; 571 of 834 lines differ and Redux ends in the Apple Market (stage 4) at 41700. The
takeoff file from `card-lake-earned-mb-boss-won` is the same to 8750; the first difference is at 8800 (y PC -338 vs Redux -306, z
-13572 vs -13564), in area 2 before the jump; 639 of 819 lines differ and Redux ends at stage 0 (x 2657, z -4833) at 40958. The
key-535 file from `card-lake-earned-mb-clozer-area9` is the same to 5050; at 5100 only the `rand()` count differs (PC 20, Redux
16), position from 5150 (y 956 vs 845, z -1156 vs -1116); 56 of 157 lines differ, yet Redux ends where the PC does: stage 19,
(-6200, 781), life 80. The other new files (console, heal terminal) were not run on Redux. All are checked on the PC only, like
pcplay54's and pcplay56's.

### The Life Gauge, Uptown and the sub-city on the Machine Buster branch (m7-pcplay58)

**Provenance.** Every leg below is earned by inputs, with no forge of its own; the Woods 0x604 forge (pcplay26) stays in each card's
ancestry, inherited via `card-lake-earned-machine-buster`. The press headers say so too (pcplay58 review). The release checks
assert max life (`hp_max`, PL_WORK +0xB0) and the Life Gauge flag 0x523 (`flag523`) at the purchase and every handoff after it
(m7-pcplay59: two observer facts the PC log appends).

**The Life Gauge, bought by inputs** (`config/pc_play_seg_lake_earned_mb_city_gauge.press`, `card-lake-earned-mb-city-gauge`;
it replaces pcplay57's `mb-clozer-city-heal`, which bought nothing). From `card-lake-earned-mb-clozer-air-win` (1,030z), segroute73's
clozer-city-heal presses to the Apple Market door CIRCLE (stage 4 at (-3584, 8704), control at 19457), a closed-loop walk
(`doorroute.py walk`, `build/pc/p40/shop_route.json`) into the Junk Shop (area 0 door 2, CIRCLE facing 1024) and to the counter
(CIRCLE 19901..19913 at (-52, 317)), then pcplay40's counter and shop presses (Buy, Item, Life Gauge, Yes): life 96 of 96 and
530z by 20780. Out of the shop (area 0 at (-4000, 4216), 21380), a closed-loop walk (pcplay40's `out_route2`) to stage 25 area
3 (-6144, 8192) at 22216, where segroute73's leg ends. `mb-heal-terminal` now starts from it (its inputs unchanged, life 96).

| leg (`card-lake-earned-…`) | start | end | life | Zenny | wsel |
|---|---|---|---|---|---|
| mb-city-gauge (own file) | mb-clozer-air-win | stage 25 area 3 (-6144, 8192) | 96 of 96 | 530 | 8 |
| mb-heal-terminal | mb-city-gauge | stage 26 area 0, the heal terminal, chapter 8 pending 9 | 96 | 530 | 8 |
| mb-uptown-win (lane3's segroute77 inputs, own file) | mb-city-gauge | stage 25 area 3 (0, 0), Uptown won, chapter 9 | 48 | 530 | 8 |
| mb-subcity1 (lane3's segroute77 inputs, own file) | mb-uptown-win | stage 29 area 0 (512, 8960), the sub-city | 96 | 530 | 8 |
| mb-city-gauge-machine (own file) | mb-clozer-air-win | stage 25 area 3 (-6144, 8192), the Machine Buster selected | 96 of 96 | 530 | 2 |
| mb-heal-terminal-machine (mb-heal-terminal's file) | mb-city-gauge-machine | stage 26 area 0, the heal terminal, chapter 8 pending 9 | 96 | 530 | 2 |

**How far: the sub-city's first street (stage 29 area 0), not won.** The Uptown and sub-city-1 legs replay lane3's input hashes
unchanged from the Life Gauge card (Uptown with the Active Buster: life 48 at the win, chapter 9).

**Street 1 with the Active Buster (item 3).** From `card-lake-earned-mb-subcity1` (Continue: life 96) the street's 0x57 records
(life 2560) hit for 32 from 600..1,900 units away. Every closed-loop fight (`doorroute.py walk`, KITE with near/far 0..900 /
1,400..1,800, aim, pulse, strafe LEFT/RIGHT with TRIANGLE or SQUARE) died. Best: strafe RIGHT with a TRIANGLE pulse (near 0,
far 1,600) killed one 0x57 untouched at 6248, then died at about 6626; a second variant killed one at 6254. Damage cut is not
available (the Flak Jacket costs 9,500z; we have 530z). The street's exit door (512, 9232) opens for neither facing, and the
south part of stage 25 area 3 is a one-way drop at (-2817, 2206): no way back north to the city, so the weapon cannot be changed
after Uptown on these legs.

**The Machine Buster at the support car, by inputs** (`config/pc_play_seg_lake_earned_mb_city_gauge_machine.press`). The car is
saved at stage 27 area 1 (image +0x204..0x206 = 1, 27, 1). In chapter 8 a cat lies on the car's talk spot (-3160, 1664): CIRCLE
there gives "*yawn". After the Roll story talk (ends about 16510): 51 L1 presses from 16600 (yaw 3072 -> 1032; the walker's
count from a Continue at the car overshoots on this timeline), six R2+SQUARE shots near the cat (it moves), UP, CIRCLE 17038 and
CROSS 17056 at (-3205, 1666) facing 1024: SUPPORT (gmode 5, 17064). Talk to Roll, Change Weapon, the Machine Buster: wsel 8 -> 2
at 19084; Change Weapon / Enhance Weapon / Never Mind follows, and TRIANGLE backs out (gmode 3 at 19606; DOWN x3 + CROSS instead
re-enters Change Weapon and picks wsel 11). The rest of mb-city-gauge replays 3,000 passes later through the Junk Shop (life 96,
530z) to Apple Market area 0 (-4000, 4216) at 24400; the old walk from there ends elsewhere (stage 5), so a fresh closed-loop walk
(`out_route2`) reaches stage 25 area 3 (-6144, 8192) at 25264. The heal-terminal inputs replay unchanged from that card (same
place, chapter 8 pending 9, life 96, wsel 2).

**Uptown with the Machine Buster: lost.** Lane3's Uptown-win inputs from `card-lake-earned-mb-city-gauge-machine` → terminal die
(the boss fight is earned with the Active Buster's fire pattern); four closed-loop KITE variants with the Machine Buster (TRIANGLE
hold or pulse, near 600..900, far 1,400..1,800, strafe LEFT) from lane3's cd-form presses to cd 35 (the fight from 19100, boss kind
65) take 48 at 19262 and die by about 19640 (life 96 -> 48 -> 28 -> 8 -> 0). Lane3's movement with no special fire (TRIANGLE
dropped, or R2+TRIANGLE+SQUARE as R2+SQUARE) takes 48 at about 19820 and 48 at 20290: dead; that movement to 19830 plus four
closed-loop Machine Buster walkers (far 1,800..3,000, pulse, aim, strafe RIGHT, turn 512) all take the second 48 at 20262..20274.
Lane3's Active Buster shots before 19830 are what spare its run that hit. Levers: an Uptown fight of its own with the Machine
Buster (the next leg from `card-lake-earned-mb-heal-terminal-machine`), or a car visit between the Uptown win and the sub-city
(needs a route north out of 25/3's south part: through stage 18 / stage 26, whose door tables are not decoded yet), or the Flak
Jacket (9,500z).

**A way back to the car after Uptown (probe).** Stage 26 area 0 door 1 (-5376, 2304, CIRCLE facing 1024) leads to stage 9 area 1
(9728, 6400); from `card-lake-earned-mb-uptown-win`, mb-subcity1's presses to 10800 (26/0 at (-1729, 4013)) and a closed-loop walk
(waypoints (-1700, 2600), (-4800, 2304), the door with radius 90) reach it at 11022 with life 96 (a walk that lingers in 26/0
takes 16 and then dies to its robots). Stage 9 area 1 door 0 (3328, -1152, 5184, facing 2048) is the one stage 27 area 0's door 2
leads to (and 27/0 door 0 leads to the car's area 27/1), but six closed-loop walks from (9728, 6400) (waypoints south of the ramp, east, west and along the
upper level) all stay in one corridor, z 5665..6623, sloping from x 9935 (y -1) west to x 561 (y -1153), with a step down to y
-1475 at (1503, 5665); none gets south of z 5665 toward the door at z 5184: the door was not reached (9/1 is a walled ruin; its collision map is
the next step, `tools/pc/stage_collision.py`). The return to the sub-city would then be mb-subcity1's own path from 26/0.

**Door tables** (decoded with `doorroute.py decode` from each overlay's table at `SCRATCHPAD(0x50)`): stage 25 (st19) 0x80116A88,
4 areas (areas 0 and 3 share a list: door 0 (-6336, 8192) to stage 5, door 2 (-2048, -5824) to stage 18, door 5 (-3840, -2944) to
stage 9 area 3, door 6 (-512, -3200) to stage 29); stage 27 (st1b) 0x8010CD7C (area 1 door 1 (1792, 7936) to area 2, area 2 door 1
(6144, 24768) to stage 4); stage 29 (st1d) 0x80114858, 6 areas; stage 9 (st09) 0x8011DAAC, 8 areas (area 3 links only to stage
25 and stage 26; area 1 door 5 (9984, 6400) to stage 26 area 0); stage 18 (st12) 0x801081D4, 1 area (door 0 to stage 25 area 3,
door 1 (0, -320) to stage 26 area 9); stage 26 (st1a) 0x8012E4CC (doors in areas 0..9; area 0: door 0 to area 5, door 1 (-5376, 2304) to
stage 9 area 1, door 2 (-768, 2304) to stage 9 area 3; areas 9 .. 5 a chain of stairs down from stage 18).

**Redux** (`~/MML1/bin/pcsx-redux`, `jev_play.py replay`, state every 50 passes): the city-gauge file from
`card-lake-earned-mb-clozer-air-win` is the same to 7550; the first difference is at 7600 (yaw PC 2912 vs Redux 2892, in the L1
turn before the Roll talk); 19 of 454 lines differ, and Redux ends where the PC does: stage 25 (-6144, 8192), life 96. The
Uptown and sub-city files are lane3's (not rerun); the -machine files were not run on Redux. All are checked on the PC.

### Sub-city 1's street on the Machine Buster branch: the 0x57 records and roofs A and B by inputs (m7-pcplay59)

Continues the pcplay58 section (above) from `card-lake-earned-mb-subcity1` (stage 29 area 0, (512, -1, 8960), life 96, 530z,
the Active Buster armed, buster 2/1/2/0, parts 0x50A/0x50B).

**No input-earned Shining Laser route is established on this branch** (the detour is unfinished). Its development (slot 13)
needs the X Buster 0x569, the Weapon Plans 0x56A and the Prism Crystal 0x56B. No Machine Buster card checked (mb-clozer-air-win,
mb-subcity1) holds any of the three or its gate, and the searches for them are unfinished, not barriers shown: the X Buster comes
from the kids' base after Jim's saw requisitions and the Comic trade (no chain has done them yet), the Weapon Plans lie on stage 9
area 8's walkway (not reached yet), and the Prism Crystal is the museum visitor's at relic level 3, which needs relic 0x54F (not
located yet: m7-pcplay51/52). Whether they can be collected by inputs from an earlier branch card is open. m7-pcplay45's laser came
from a forged loadout (`seg_lake_takeoff_join_card`), and decomp's heal chain uses the forged maingate loadout. The inventory census
above is not the detour. So the street is fought with the Active Buster's 32 energy and the buster.

**The four 0x57 records** (`config/pc_play_seg_lake_earned_mb_street1_foes.press`, 1,285 presses; release entry
`card-lake-earned-mb-street1-foes`). Every single closed-loop KITE (40 variants: strafe side, near, far, turn, run-and-fire, an
Active Buster first leg) dies after at most one kill. A segment search made it live: from pass 5300, every 300 passes each of 28
KITE legs (strafe LEFT/RIGHT, run-and-fire, Active Buster pulse, plain buster; near 600..1,300, far 1,500..2,300) is played from
the best prefix with `doorroute.py walk --foe-sel 0x57`, scored by the damage to the 0x57 pool (`ftot`) plus a weight on life,
and the best kept (from 8900, the best three). Kills at 6404, 9596, 11564 and 13100; one 32 hit at 9170; 530 -> 780z (10304).
End at 13106, (-358, -1, -6438), life 64/96. The search's scratch script is not committed; its legs are ordinary walk legs.

**Roof A** (`config/pc_play_seg_lake_earned_mb_street1_roofa.press`, after the street file; `card-lake-earned-mb-street1-roofa`).
At (-310, 2547) R2+SQUARE held: the lock takes roof A's kind-0x02 part (pool record 8, life 480, flag 2; gone between 13626 and
14820 in two gdb dumps; `--jev-foe-sel 0x02` does not see these flag-2 records). Then from (1719, 1923), 840 west and 640 south of
A, R2 locks roof A itself and the buster's shots reach it: 448 -> 0 by 15338 (the 0x0E pool 3 -> 2). From (-310, 2547), 2,870
away, and from eight other spots near A the life stays 448.

**Roof B** (`config/pc_play_seg_lake_earned_mb_street1_roofb.press`, after the roof-A file; `card-lake-earned-mb-street1-roofb`).
From (4262, -1823), 600 west of B's part (pool record 9, (4862, -1823), life 480), R2+SQUARE for 400 passes: the lock takes the
part (gone at the end of three such runs, gdb). Then along z -813 from the west to (2948, -395, -796), raised ground 1,150 west of
B, facing east: R2 locks B and the shots reach it, 448 -> 0 by 16490 (the 0x0E pool 2 -> 1). In 39 other tries around B (27 with
the part dead, among them a ring of eight directions at 900 and 1,200; 12 with it alive) the life stays 448. End at 16530, life 48.

**Not done: roof C.** Its part was already gone before the roofs. With A and B dead, R2's lock reaches C from rings of eight
directions at 1,200, 1,600, 2,000 and 2,400 (lock 1 while firing), but no buster shot lands, nor jump shots (R2+CROSS then SQUARE in
the air, 32 runs), nor the buster at the R2+DOWN pitch (2..10 steps) from 1,100..1,700 east, nor the lock from the top of
the stepped mound north of it ((-4605, -385, -2079), standing and jumping) or from the alley south of it (z -3810). Its slab (stage
29's collision, rectangle 0x80164004 in a RAM snapshot: the boxes (-4865..-4351, -3105..-2879) and (-5057..-4159, -2881..-2591),
top y -897) leaves C 202 from the south edge and 312 from the north edge. A and B fell only from spots about
1,100 away (B's on raised ground). C stands on its slab's top (y -897), inside its footprint; the highest ground reached
near it is y -385 (the mound top; walking at the slab from all four sides climbs nothing, only jumps reach -323), so every straight
shot from there crosses a side wall below the top. So
the key-room door stays shut, and key rooms 1..3, streets 2 and 3 and the Main Gate are not reached on this branch. Levers: raised
ground above y -897 near C, or the Active Buster's energy (below).

**The Active Buster knocks C down (diagnostic, not a route).** Its homing shots do reach C: with the energy set to 25..32 by gdb at
16530 (the route holds 2), R2+TRIANGLE pulsed from (-6240, -1, -2901), 1,630 west of C, drops C off its slab (y -897 -> -49) at
17122, and the shots and then the buster kill it (0x0E pool 1 -> 0); with 24 or less C stays up. With 32, three of the eight ring
spots (1,600 west, south-west and south) drop it. Street 1 spends 24 of the 32 on the first 0x57 record (5948..6398) and 6 more by
7082. So the lever for C is a street-1 route that keeps 25 (the first record by the buster), or a refill; leaving to refill is
shut: the area's exit (door 0, (512, 9232), to stage 25 area 3) does not open from inside on this branch (walked into, and
pressed with the four directions, CIRCLE and CROSS).

**The Machine Buster on the Uptown boss.** Held TRIANGLE fires it (energy 128 -> 112 in 80 passes after the controls unlock at
about 19150), but at levels 0/0/0/0 it barely hurts the boss (8128 -> 7998 before death in 14 close-range KITEs, near 150..450,
far 400..1,000, dead by 19580..19670); the buster from the same spot takes 120 in 40 passes. Enhancing costs zenny the branch lacks
(first ATK step 3,400z; buster parts 0x505 3,400z, 0x502 9,600z; 780z held).

**A card saved inside the street is not a split point.** A `--save-at` card at 7650 (one 0x57 down, life 44) reloads through
Continue at the save spot with life 96 and no 0x57 record (`fn` 0), which no player can reach (no save point on the street), so
the street legs carry no card and the roof leg chains the street file instead.

**Redux** (`jev_play.py replay`, every 50 passes, from the card's Continue): the street file is the same to 5600 and first differs
at 5650 (x PC 116 vs Redux 727, z 8773 vs 9063; the opening walk, the place of decomp's P-S4.4 difference at 5630); 151 of 163
lines differ and Redux dies at about 10200. The roof files were not run on Redux (Redux already parts from the street file). All three are checked on the PC.

### Sub-city 1's street with the Active Buster kept, roof C and key room 1 by inputs (m7-pcplay60)

Continues the pcplay59 section (above) from `card-lake-earned-mb-subcity1`. Four release entries, each chaining the files before it
on one run from that card (no card inside the street):

| entry | press file (new part) | what it shows | end |
|---|---|---|---|
| `card-lake-earned-mb-street1-buster` | `config/pc_play_seg_lake_earned_mb_street1_buster.press` (1,333) | pcplay59's buster-only re-search banked: the four 0x57 records by the buster alone (kills 7070, 10722, 11706, 13386), no hit taken, 530 -> 2030z | 13394, (110, -4929), life 96, Active Buster 32 |
| `card-lake-earned-mb-street1-buster-roofs-ab` | `..._street1_buster_roofs_ab.press` (1,126) | roofs A and B and their parts, buster under R2's lock-on, from pcplay59's spots (A down 15550, B down 18208) | 18677, life 96, Active Buster 32 |
| `card-lake-earned-mb-street1-roofc` | `..._street1_roofc.press` (432) | roof C by inputs: 40 R2+TRIANGLE pulses from (-6258, -2929), 1,650 west of C; C off its slab (y -897 -> -49) by 19624 and dead at 19666 (energy 32 -> 0); both pools empty, the key-room door opens; through it to area 3 at 20837 | 20837, key room 1, life 96 |
| `card-lake-earned-mb-street2` (card) | `..._key1room.press` (22) + decomp's `config/pc_play_seg_heal_key1room_out.press` (872, unchanged) | key room 1's chest (flag 0x537 by 21300), then segroute58's walk out to street 2 (street 1, st19's lot, st09, the Main Gate front backwards, st12, st19, st05 door 7) | street 2's arrival (stage 29 area 1) at 27490; card at 27690; life 96 |

**What changed from pcplay59.** The roof spots are the same; the facing is not: from (-310, 2547) R2's lock took nothing until one
RIGHT pass turned the player (13 tries: the eight directions and no tap); B needed no tap. C fell to the Active Buster alone because
the street and both roofs were taken without it, which is the lever pcplay59's diagnostic found (25+ energy; 32 kept here).

**Key room 1.** Decomp's heal-chain presses for it (`config/pc_play_seg_heal_roofs1.press`'s area-3 tail and
`config/pc_play_seg_heal_key1room.press`) run 177 passes earlier on their cd:18 moments: this run enters area 3 at cd:18+713,
the heal chain at cd:18+890 (CD requests 16..18 follow the last roof's death on both). From the chest on, the CD requests 19, 20, ...
match the heal chain's, so `config/pc_play_seg_heal_key1room_out.press` replays as is.

**Observer.** The state line now carries `flag537`, `flag538`, `flag539` (the three keys) and `sp_energy` (the armed special
weapon's energy, as the foe line's `wen`), so the entries assert the key and the energy kept.

**Street 2 and key room 2** (`card-lake-earned-mb-street3`, a card at street 3's arrival, from `card-lake-earned-mb-street2`):
decomp's `config/pc_play_seg_subcity_street2.press` dies here (life 96 -> 0 by 5681: its chain had damage cut 3; this one has no
armour). A segment search like street 1's (every 200 passes, the best four prefixes, scored by the damage to the 0x57 and 0x67
pools plus life; buster only) cleared it: the seven records (four 0x57, three 0x67; 16384) down at 8604, 8770, 10426, 12036, 13110,
15144 and 16592, no hit taken (`config/pc_play_seg_lake_earned_mb_street2.press`, 2,006 presses). A search that only scored the
0x57 pool and 300-pass steps lost 64 life in 900 passes. Then by (512, -4500) to decomp's door spot (512, -6864), CIRCLE: key room 2
at 16972. `config/pc_play_seg_lake_earned_mb_key2room.press` is segroute38's key-room file 536 passes earlier on its cd:15 moments
(this run enters at cd:15+126, segroute38's at cd:15+662): flag 0x538 by 17068. Decomp's `config/pc_play_seg_heal_key2room_out.press`
then replays unchanged to street 3's arrival (18952); the card saves at 19210. Life 96 throughout.

**Street 3 (open).** From `card-lake-earned-mb-street3` (life 96, buster only):
- Decomp's `config/pc_play_seg_heal_street3.press` replays the same path to about 5744, then a car's contact costs 40 (the heal
  chain had damage cut 3): life 12 by 6008, dead by 6450.
- Its first 620 passes, rewritten as pass moments (cd:12+K at pass 5079+K, the same states to 5740), then a KITE segment search
  scored on the train and cars (0x14, 0x48): life 24 by 6500, no damage to them.
- segroute35's stance (UP for 12 passes to (512, 4992), the buster every 12 passes): life 96 to 6700, dead by 7550.
- A search from that stance at 6600 scored on the small records and the train (0x37, 0x03, 0x14, 0x48): life 96 to 10800, ending
  at a spot inside the loop, (6626, 2081), where nothing reaches the player (3,000 more passes of buster fire there: life 96). The
  train and cars take nothing, and the small records (0x37, 0x03) stay at 7 or more. The spot is walled in: a walk out to
  (5000, 1500) stops at x 5599, and 2,000 more passes of a search scored on the small records alone (from there and from the spot)
  kill none (the count stays 7). By segroute35 the train stops and opens the
  rear car only while that count is below its threshold (7 at the start), so it never opens.
- Levers: kill one more small record from the safe spot (count 6), then reach about 730 behind the rear car in its window (the
  segroute37 walker's rule); an observer field for the train's f0C and the cars' f0E (the armour bits) would let a search fire only
  in the windows.

**Redux** (`jev_play.py replay`, every 50 passes, from `card-lake-earned-mb-subcity1`'s Continue; lane6's own Redux build lacks
libcapstone, so `~/MML1`'s was run): the buster-only street file is the same to 5600 and first differs at 5650 (x PC 116 vs Redux
727, z 8773 vs 9063: pcplay59's opening-walk difference, decomp's P-S4.4 place); 156 of 267 lines differ and Redux dies at about
6050. The later files were not run on Redux (Redux already parts in the first).

**The street-2 card refills the Active Buster.** Continue from `card-lake-earned-mb-street2` comes back with 32 energy, while the
continuous run holds 0 at the save. A later leg that fires it would gain from the card, so the street-2 leg uses the buster only.

### Street 3's train by inputs, both cars destroyed (m7-pcplay61)

Continues the pcplay60 section (above) from `card-lake-earned-mb-street3`'s Continue (life 96, 3,030z, the Active Buster at 32, no
damage cut: this earned chain bought none, unlike decomp's chain, which had a forged 3/4 cut). One release entry, no card:
`card-lake-earned-mb-street3-train` (`config/pc_play_seg_lake_earned_mb_street3_train.press`, 2,588 presses, 21,600 passes).
Both cars are destroyed (the rear one before 11700, the front one by 17400); the engine is at 440 of 2560 at the end, life 36.
**Street 3 is not cleared** (flag 0x68 unset), so key room 3, the third key and the walk to the Main Gate were not reached.

*How:* a beam search (84 candidates of 300 or 600 passes, the best 4 kept, random walker parameters) over decomp's m7-segroute37
live walker, adapted: guards against a zero distance, a life term in the hunt choice, a leash to the point behind the train, an
ambush mode at its stops, R2 pulses with the Active Buster, and a focus mode that hunts the weakest small record. The observer
read both pools (D_8009F108: the cars' life and +0x0E hatch bits; Pool_class40_records: the train's +0x0C state and its counter at +0x4E
with the limit at +0x5C) through a local probe build; the `--jev-pools` commit that added this to `jev_link.c` was reverted
(tools/branchclash.py CONFLICT with branch `decomp` in `src/pc/game/jev_link.c`, `jev_link.h`, `pc_main.c`).

*What blocks the clear:* the train stops (state 3, the hatch open for about 90 passes, hits from about 700 behind the car, 40 each,
one per 12 passes) only after its counter reaches 60, and the counter rises only while fewer small records (kinds 0x37 and 3) are
alive than the limit (7, 8 after the rear car, 9 after both). They respawn at once, so the count sits at the limit and windows
are rare; the 0x37 records' contact (4 to 40 a touch) drains life with no damage cut. *Lever:* more small kills between windows
(kind 3 from range, 0x37 never at contact), or a damage cut (9,500z, not affordable at 3,030z). *Next approach:* not from this
entry's end: a hit already on its way there takes life 36 to 0 at pass 21612 in every continuation tried (504 runs). Restart the
engine search from an earlier pass of this file (21000, the engine at 640, life 36, or before), with the walker parked at the stop
spot behind the engine, and score life higher near the end.

### Street 3's engine by inputs, 640 -> 160 at life 36 and a branch to 0 (m7-pcplay62)

Continues the pcplay61 section (above). Not from that entry's end (a hit in flight there kills every continuation at 21612) but from
pass 21000 of its file (both cars destroyed, the engine at 640 of 2560, life 36). Two release entries, no card:
`card-lake-earned-mb-street3-engine` (`config/pc_play_seg_lake_earned_mb_street3_engine.press`, 3,471 presses, 27,000 passes: the
engine 640 -> 160 in 12 hits, 22308-26910, life 36 throughout) and `card-lake-earned-mb-street3-engine0`
(`config/pc_play_seg_lake_earned_mb_street3_engine0.press`, 3,211 presses, 25,500 passes: the same line to 24600, then the engine to
0 in 24708-25218 at the cost of a 32 hit, life 36 -> 4). **Street 3 is not cleared** (flag 0x68 unset): the engine at life 0 is not
destroyed (it starts moving again at 25266; one more hit is needed), so key room 3, the third key and the Main Gate were not reached.
Both entries inherit the Woods 0x604 forge through card-lake-earned-machine-buster; no new forge, no damage cut.

*How the engine is hit* (st1d `func_80100E58` and the pools' observer; measured on the PC probe build): the counter (+0x3E0 + 0x4E)
rises by one per frame while fewer small records (kinds 0x37 and 3) are alive than the limit (9 once both cars are gone), and the
spawners take about 150 passes to replace one, so **one kill gives one window**: the counter reaches 60 about 60 passes after the
kill, the train stops (state 3, about 36 passes), then stays open (state 1, about 100 passes) and moves on (states 0x43 / 0xC2, then
2). Hits land only in state 1 and only from **directly behind the engine** (bearing 175-180 degrees from its heading, 900 to 2,000
away); standing 400-800 away at its side does nothing. The same line is the **rear gun's**: while the train moves (state 2), every
36/40 hit lands within about 35 degrees of its rear axis, 1,200 to 5,700 away. Near the engine, a 32 hit lands at about 500 while it
is stopped and kind 3's contact does 32 (kind 0x37's 4-16).

*The walker* (decomp's m7-segroute37 walker as adapted by pcplay61, local, `build/pc/p62/live.py`): a window mode that, once the
counter starts rising, runs (strafing, turning while running) to a waiting spot 50-85 degrees off the rear axis (outside the gun's
cone), slides to the spot directly behind the engine when it stops, faces it and fires; a lane rule that steps out of the rear cone
while the train moves; a keep-out radius around the engine; hunting biased toward small records near the engine. A beam search
(32-48 candidates per 300 or 600 passes, the best 4 kept) scored engine damage, life, the counter, kills and, with a light weight,
ending a segment in the gun's cone (a hit then often lands in the next segment).

*Where it stops:* life. With no damage cut and no pickups seen after 14400, one mistake costs 32-40 of 36. The engine0 branch is
one hit from the kill at life 4, and no continuation of it found that hit in 3,000 passes (beams Q1/R1, life 4, the train far away at
its windows). The engine entry's end also carries a hit in flight (a kind-3 record 196 away hits for 32 at 27012 in all 40
continuations tried); its pass 26400 (the engine at 240, life 36) is the safe restart. *Lever:* the damage cut (9,500z; the chain
has 3,030z, so 6,470z more: no source on street 3, where kills drop no Zenny (303 raw throughout); it would mean leaving the
sub-city for the Junk Shop and back, several legs), or a restart before 24600 with the window mode from the start and life weighted
higher near the end. *Next approach:* from the engine entry's pass 26400 (or 24600), the window walker with the keep-out on, scored
on life first; five more hits at life 36 (four to 0, one more to destroy it) clear the street.

## Continue after GAME OVER (m7-gotitle1)

The title object `Title_task_rec` (kind byte +0, step +1; `Title_run_task` runs its kind's handler) was traced on the PC (gdb, every
pass) and on Redux (`jev_play.py replay --watch`, every pass) after the same death, from the same card (`--card1`, a stage 26 area 0
card). `config/pc_play_death.press` was made with pass moments on the PC, where the stage loads about 60 passes later than on Redux,
so on Redux its presses land elsewhere and the player lives. With each press moved to its CD-relative moment (`cd:N+K`, read from
the PC run's `press` lines) the script plays identically on the PC and dies on Redux too: same place (2635, -4641), hp -10, GAME
OVER (main state 9), and the same 16,925 `rand()` calls.

| step (title object kind / step) | PC pass | Redux pass |
|---|---|---|
| GAME OVER ends; attract demo (stage 7) | 3,834 | 3,822 |
| the title task starts by itself: its scene start, kind 1 step 1 (Redux shows step 0 from 5,403; the PC trace samples only inside the task's loop) | 5,502 | 5,493 |
| "PRESS START BUTTON" up (kind 2 step 3): START or CROSS (pad 0x4008) opens the menu | 5,522 | 5,513 |
| no press: the title times out after 900 passes (kind 3, then 0) and the opening intro starts (stage 1, window 0x14) | 6,441 | 6,432 |
| START on the intro (`cd:32+150`) skips it: the title task again (kind 1 / 2 / 2.3) | 6,755 / 6,775 | 6,745 / 6,765 |
| recipe A: `cd:30+400` START opens the menu (kind 4), `cd:30+800` CROSS on Continue (kind 5) | 5,901 / 6,301 | 5,892 / 6,292 |
| recipe A: the card's stage 26 at (-4352, 4864), hp 80 | 7,026 | 7,014 |
| recipe B (intro skipped first): menu / Continue / stage 26 | 7,154 / 7,554 / 8,280 | 7,144 / 7,544 / 8,268 |

The two sides take the same steps in the same order, with the same 900-pass hold and each press acting on its own pass; Redux is
8 to 12 passes ahead throughout, the known CD-lag family (P16). The strict `--compare` (Redux replay against the PC log) therefore
says DIFFERENT from pass 396, the boot's first load; `--cd-timing cpu` on the PC also differs (from pass 600 on the pass-moment script). CROSS on the
intro does nothing (PC, one run).

**The recipe.** The menu opens only on the title task's "PRESS START" screen. Its load (CD request 0x14) is request N; the screen
is up from about `cd:N+20` to `cd:N+920`. Then the boot's Continue presses with N in place of 9: `cd:N+400` START, `cd:N+700` DOWN,
`cd:N+800` CROSS (Continue), CROSS at `cd:N+1100`, `+1300`, `+1500` (card 1, its first file, confirm). On
`pc_play_death_continue.press` N = 30 (the second request after the attract's own loads, which end at 28). If the title has already
timed out to the intro, START skips it and the title task loads again (here N = 34, recipe B). The card in slot 1 needs a save in its
first file. lane6's route and a `make release-check` step can use the file as it is, or the rule with their own N.

## How to reproduce

Build: `make pc-game`. Every run writes under `build/pc/play/` (make it first). The walker and the montage tool are local
helpers kept in `.team/pcplay1/` (gitignored): `walker.py ROUTE.json OUTDIR --preamble FILE` drives `pc_game` live through
`tools/pc/jev_pcrun.py` (no network) along waypoints (`routes/area1.json`, `explore1..4.json`, `die.json`).

**CD timing** (m7-cdflip1, m7-pcplay9, 2026-11-11): `pc_game`'s default is now `--cd-timing cpu`, and m7-pcplay9 re-recorded every
`config/pc_play_*.press` route under it: run the commands below with no `--cd-timing`. The passes in rows 7-32 and in the earlier tasks'
commands are the earlier timing's: the new end passes are in the m7-pcplay9 update's table and the files' headers (raise a command's
`--frames` to them). The earlier files are in git history (before `dadcab9e0`) and replay with `--cd-timing off` after `game_run.py`'s `--`;
`docs/pc-port.md`, "The default since 2026-11-11".

```
# 1-6: the front end, pause, soft reset, attract, second New Game (40,000 passes, about 90 s)
.venv/bin/python tools/pc/game_run.py --timeout 1500 --log build/pc/play/r5.log --press-file config/pc_r5_bgm.press \
    --trace-state --frames 40000 -- --no-audio --jev-log build/pc/play/r5.jev --jev-step 60
# 7-9: New Game to area 2 (4,400 passes, a few seconds); area 2 at pass 3900
.venv/bin/python tools/pc/game_run.py --press-file config/pc_play_area2.press --frames 4400 --timeout 300 \
    --log build/pc/play/verify.log -- --no-audio --jev-log build/pc/play/verify.jev --jev-step 50
# 12: Jev's longest run (880 s)
.venv/bin/python tools/pc/game_run.py --timeout 3000 --log build/pc/play/jev58.log \
    --press-file /home/chris/MML1-jev/build/pc/jev/loop/0058-jev/script.txt --frames 483262 -- --no-audio \
    --jev-log build/pc/play/jev58.jev --jev-step 600
# 10: the four area-2 explorations (seeds 1-4; each route ends after its 6,000 random legs at pass 40,429, before the --end-pass
# bound). Each writes build/pc/play/exN/{script.txt,probe.log,pc_game.log} and build/pc/play/walker-exN.log (the walker's own
# log name follows the out directory's name)
for N in 1 2 3 4; do
    .venv/bin/python .team/pcplay1/walker.py .team/pcplay1/routes/explore$N.json build/pc/play/ex$N \
        --preamble .team/pcplay1/routes/pre751.txt --end-pass 45000 --timeout 3000
done
# 10, replayed without the walker: the recorded presses of seed N, with the state trace
.venv/bin/python tools/pc/game_run.py --press-file build/pc/play/ex1/script.txt --frames 40500 --timeout 1500 \
    --log build/pc/play/ex1-replay.log --trace-state -- --no-audio --jev-log build/pc/play/ex1-replay.jev --jev-step 600
# 13: death and GAME OVER (config/pc_play_death.press), with the null sink of --no-audio, then with a WAV sink
.venv/bin/python tools/pc/game_run.py --timeout 900 --log build/pc/play/die2-null.log --press-file config/pc_play_death.press \
    --trace-state --frames 9000 -- --no-audio --jev-log build/pc/play/die2-null.jev --jev-step 50
.venv/bin/python tools/pc/game_run.py --timeout 900 --log build/pc/play/die2-wav.log --press-file config/pc_play_death.press \
    --trace-state --frames 9000 -- --audio-wav build/pc/play/die2-wav.wav --jev-log build/pc/play/die2-wav.jev --jev-step 50
# 10 (pcplay2): the door table, the plan for area 2's second door, the walk (to pass 14000), the replay of the committed result,
# and one EXPLORE seed N from the barrier (pre-w2-6560.press = config/pc_play_area2_barrier.press)
mkdir -p build/pc/play/route && R=build/pc/play/route
.venv/bin/python tools/pc/doorroute.py decode > $R/st00-doors.json
.venv/bin/python tools/pc/doorroute.py plan $R/st00-doors.json --area 2 --door 1 > $R/a2d1.json
.venv/bin/python tools/pc/doorroute.py walk $R/a2d1.json $R/w2 --preamble config/pc_play_area2.press --from-pass 4400 \
    --end-pass 14000 --no-fight
.venv/bin/python tools/pc/game_run.py --press-file config/pc_play_area2_barrier.press --frames 6600 --timeout 300 \
    --log $R/barrier-replay.log -- --no-audio --jev-log $R/barrier-replay.jev --jev-step 20
N=1; echo "[{\"x\":0,\"z\":0,\"r\":100000,\"act\":\"EXPLORE\",\"n\":3000,\"seed\":$N}]" > $R/ex$N.json
.venv/bin/python tools/pc/doorroute.py walk $R/ex$N.json $R/x$N --preamble config/pc_play_area2_barrier.press \
    --from-pass 6560 --end-pass 30000
# 10, 11 (m7-p5wall1): the pillars shot (route 1, from the barrier), then area 2's second door (route 2), the committed result replayed
# (config/pc_play_area3.press is route 2's --press-out); the gate flags 0x608/0x609 were read with gdb on the replay (pool slots of Pool_classE0_records)
cat > $R/shoot.json <<'J'
[{"x": -59, "z": 14200}, {"x": -800, "z": 14250}, {"x": -1544, "z": 14303}, {"x": -2900, "z": 14303}, {"x": -2100, "z": 12758},
 {"x": -3125, "z": 12680}, {"x": -4028, "z": 12321}, {"x": -4800, "z": 12200}, {"x": -5991, "z": 12201, "r": 160},
 {"x": -6100, "z": 12544, "r": 160}, {"x": -6100, "z": 12544, "r": 100000, "act": "SHOOT", "at": [-5888, 12032], "n": 40},
 {"x": -6100, "z": 12544, "r": 100000, "act": "SHOOT", "at": [-5888, 13056], "n": 40}]
J
cat > $R/door2.json <<'J'
[{"x": -5300, "z": 12200, "r": 160}, {"x": -4028, "z": 12321}, {"x": -3125, "z": 12680}, {"x": -2100, "z": 12758},
 {"x": -2900, "z": 14303}, {"x": -1544, "z": 14303}, {"x": -800, "z": 14250}, {"x": -256, "z": 14300, "r": 200},
 {"x": -256, "z": 15450, "r": 120}, {"x": -256, "z": 15450, "r": 100000, "act": "CIRCLE", "yaw": 2048, "door": [2, 1],
 "arrive": [-256, -1920]}, {"x": 0, "z": 0, "r": 100000, "act": "WAIT", "n": 10}]
J
.venv/bin/python tools/pc/doorroute.py walk $R/shoot.json $R/s1 --preamble config/pc_play_area2_barrier.press --from-pass 6560 \
    --end-pass 14000
.venv/bin/python tools/pc/doorroute.py walk $R/door2.json $R/s2 --preamble $R/s1/script.txt --from-pass 8690 --end-pass 12000
.venv/bin/python tools/pc/game_run.py --press-file config/pc_play_area3.press --frames 9850 --timeout 400 \
    --log $R/a3-replay.log -- --no-audio --jev-log $R/a3-replay.jev --jev-step 20 --dump-at pass:9600 $R/open-9600.png
# 11 (m7-pcplay3): area 3's boss (KITE leg), the flight, Kattelox (route 1 is config/pc_play_kattelox.press's --press-out), then the
# police-car scene, area 2 and the city gate (route 2, config/pc_play_citygate.press), and the cave door into stage 12 (route 3,
# config/pc_play_stage12.press); each press file replayed; the door lists of stages 3 and 12 (st03 St03_entry_scratchpad50_words, 9 areas; st12 D_801081D4)
mkdir -p build/pc/play/p3 && R=build/pc/play/p3
.venv/bin/python tools/pc/doorroute.py decode --ovl extract/us/ovl/st03.bin --table 0x80114B7C --areas 9 > $R/st03-doors.json
.venv/bin/python tools/pc/doorroute.py decode --ovl extract/us/ovl/st12.bin --table 0x801081D4 --areas 1 > $R/st12-doors.json
echo '[{"x":0,"z":0,"r":100000,"act":"KITE","n":3000,"near":1300,"turn":900},{"x":0,"z":0,"r":100000,"act":"WAIT","n":2100}]' > $R/seg1.json
cat > $R/seg2.json <<'J'
[{"x": -2081, "z": 5900, "r": 60, "note": "the police-car scene"},
 {"x": -2081, "z": 7400, "r": 200},
 {"x": 1450, "z": 7760, "r": 150},
 {"x": 1450, "z": 7760, "r": 100000, "act": "THROUGH", "to": [1450, 8300], "n": 80, "door": [1, 1], "arrive": [1500, 14943]},
 {"x": 6144, "z": 24672, "r": 100, "note": "approach area 2 door 1 (stage 4)"},
 {"x": 6144, "z": 24672, "r": 100000, "act": "CIRCLE", "yaw": 2048, "door": [2, 1], "arrive": [-3584, 8704]},
 {"x": 0, "z": 0, "r": 100000, "act": "WAIT", "n": 300}]
J
cat > $R/seg3.json <<'J'
[{"x": 3328, "z": -4700, "r": 400},
 {"x": 3328, "z": -12000, "r": 300},
 {"x": -2816, "z": -21300, "r": 150},
 {"x": -2816, "z": -21460, "r": 100, "note": "approach area 0 door 1 (the cave mouth's wall at z -21471)"},
 {"x": -2816, "z": -21460, "r": 100000, "act": "CIRCLE", "yaw": 0, "door": [0, 1], "arrive": [-6912, 8576]},
 {"x": 0, "z": 0, "r": 100000, "act": "WAIT", "n": 300}]
J
.venv/bin/python tools/pc/doorroute.py walk $R/seg1.json $R/seg1 --preamble config/pc_play_area3.press --from-pass 9800 \
    --end-pass 26500 --timeout 1500
.venv/bin/python tools/pc/doorroute.py walk $R/seg2.json $R/seg2 --preamble config/pc_play_kattelox.press --from-pass 26400 \
    --end-pass 33000 --timeout 1500
.venv/bin/python tools/pc/doorroute.py walk $R/seg3.json $R/seg3 --preamble config/pc_play_kattelox.press --from-pass 26400 \
    --end-pass 31000 --timeout 1500
.venv/bin/python tools/pc/game_run.py --press-file config/pc_play_kattelox.press --frames 26500 --timeout 1200 --log $R/v-kat.log \
    --trace-state -- --no-audio --jev-log $R/v-kat.jev --jev-step 50 --jev-foe --dump-at pass:24000 $R/v-kat.png
.venv/bin/python tools/pc/game_run.py --press-file config/pc_play_citygate.press --frames 32030 --timeout 1200 --log $R/v-gate.log \
    -- --no-audio --jev-log $R/v-gate.jev --jev-step 50 --jev-foe --dump-at pass:29590 $R/v-gate.png
.venv/bin/python tools/pc/game_run.py --press-file config/pc_play_stage12.press --frames 29780 --timeout 1200 --log $R/v-s12.log \
    -- --no-audio --jev-log $R/v-s12.jev --jev-step 50 --dump-at pass:29760 $R/v-s12.png
# the story gate (P1): the police-car scene, CIRCLE at the kind-0x25 actor from (-2816, 1400), scene 2 (story flag 0), area 2 and the
# city gate to stage 4 (route 4, config/pc_play_stage4.press), and its replay
cat > $R/gate.json <<'J'
[{"x": -2081, "z": 5900, "r": 60, "note": "the police-car scene"},
 {"x": -2300, "z": 3000, "r": 200},
 {"x": -2300, "z": 1400, "r": 80},
 {"x": -2816, "z": 1400, "r": 60, "note": "between record 1 (z 1280) and record 3 (z 1536); the facing stays -z (P11)"},
 {"x": -2816, "z": 1400, "r": 100000, "act": "CIRCLE", "yaw": 0, "note": "talk to record 1 (kind 0x25, func_8010D7C4)"},
 {"x": 0, "z": 0, "r": 100000, "act": "WAIT", "n": 250, "note": "scene 2 (st03 func_8010263C) sets story flag 0"},
 {"x": -2081, "z": 7400, "r": 200},
 {"x": 1450, "z": 7760, "r": 150},
 {"x": 1450, "z": 7760, "r": 100000, "act": "THROUGH", "to": [1450, 8300], "n": 80, "door": [1, 1], "arrive": [1500, 14943]},
 {"x": 6144, "z": 24672, "r": 100, "note": "approach area 2 door 1 (stage 4)"},
 {"x": 6144, "z": 24672, "r": 100000, "act": "CIRCLE", "yaw": 2048, "door": [2, 1], "arrive": [-3584, 8704]},
 {"x": 0, "z": 0, "r": 100000, "act": "WAIT", "n": 300}]
J
.venv/bin/python tools/pc/doorroute.py walk $R/gate.json $R/gate --preamble config/pc_play_kattelox.press --from-pass 26400 \
    --end-pass 36000 --timeout 1800
.venv/bin/python tools/pc/game_run.py --press-file config/pc_play_stage4.press --frames 34250 --timeout 1500 --log $R/v-s4.log \
    -- --no-audio --jev-log $R/v-s4.jev --jev-step 50 --dump-at pass:28400 $R/v-s4-28400.png --dump-at pass:34200 $R/v-s4.png
# the lock flags' writer: gdb with `watch -l ps1ram[0xBE474]` (Sce_flag + 0xFC, flags 0x7E0..0x7E7) and `commands` from a -x file
# (a `commands` block given with -ex waits for input), as game_run.py --program; three writes, st03 func_801007B4 -> Scene_apply_area_lock_rows
# 1, P5 and P11 against Redux (m7-pcplay4): a card at a pose, continued on the PC and on Redux with the sweep's six presses.
# The Redux side is a scratch driver (about 25 lines, not committed; stagefix2 proposed a committed tools/pc/redux_cardrun.py) that
# copies the card into Redux's slot 1 (smoke.redux_command) and runs redux_frame.run_once (pictures at cd:N+K) or jev_run.run_probe
# ("replay", state lines), with ~/MML1/bin/pcsx-redux/pcsx-redux (this worktree's binary does not start, P6 of m7-pcplay1).
mkdir -p build/pc/play/p4 && R=build/pc/play/p4
P="--press cd:9+400 START --press cd:9+700 DOWN --press cd:9+800 CROSS --press cd:9+1100 CROSS --press cd:9+1300 CROSS --press cd:9+1500 CROSS"
.venv/bin/python tools/pc/game_run.py --press cd:9+400 START --press cd:9+700 CROSS --frames 8100 --save-at pass:8000 0 \
    --save-card p4wall.mcd --save-stage 0 --save-entry 2 --save-pos -479,-1,6433,2048 --log $R/gen.log -- --no-audio
.venv/bin/python tools/pc/game_run.py --card1 build/pc/cards/p4wall.mcd --card1-scratch $P --frames 7010 --log $R/c2.log \
    -- --no-audio --dump-at pass:5500 $R/pc-5500.png --dump-at pass:7000 $R/pc-7000.png     # Redux: cd:11+422, cd:11+1922
.venv/bin/python tools/pc/game_run.py --press-file config/pc_play_citygate.press --frames 26570 --save-at pass:26560 0 \
    --save-card p4p11.mcd --log $R/p11gen.log -- --no-audio
# p11.press: the six presses as above, then citygate's presses from pass 26562 to 27500 as cd:11+(P-26262); p11t.press: the six,
# then cd:11+300 L1,60 / cd:11+400 UP,30 / cd:11+450 R1,30 / cd:11+500 RIGHT,30 (both sides: --jev-log, --jev-from 5300)
# 19: the city to the north gate (route 5), and its replay
.venv/bin/python tools/pc/doorroute.py decode --ovl build/us/ovl/st04.bin --vram 0x80100000 --table 0x8010AC4C --areas 6 > $R/st04doors.json
cat > $R/city1.json <<'J'
[{"x": -2976, "z": 7344, "r": 48, "note": "approach area 0 door 5"},
 {"x": -2976, "z": 7344, "r": 100000, "act": "CIRCLE", "yaw": 3072, "door": [0, 5], "arrive": [0, 96]},
 {"x": 0, "z": 0, "r": 100000, "act": "WAIT", "n": 150, "note": "inside area 4"},
 {"x": 0, "z": 32, "r": 48, "note": "approach area 4 door 0"},
 {"x": 0, "z": 32, "r": 100000, "act": "CIRCLE", "yaw": 0, "door": [4, 0], "arrive": [-3072, 7344]},
 {"x": -3584, "z": 2976, "r": 48, "note": "approach area 0 door 1 (the north gate, lock slot 1)"},
 {"x": -3584, "z": 2976, "r": 100000, "act": "CIRCLE", "yaw": 0, "note": "the gate's card reader: Please insert Citizen's card"},
 {"x": 0, "z": 0, "r": 100000, "act": "WAIT", "n": 200}]
J
.venv/bin/python tools/pc/doorroute.py walk $R/city1.json $R/city1 --preamble config/pc_play_stage4.press --from-pass 32700 \
    --end-pass 38000 --timeout 1400 --press-out config/pc_play_city_northgate.press --header ...
.venv/bin/python tools/pc/game_run.py --press-file config/pc_play_city_northgate.press --frames 36540 --timeout 1500 --log $R/ngr.log \
    -- --no-audio --jev-log $R/ngr.jev --jev-from 32700 --jev-step 6
# 20: the junk shop and the sub-gate (route 6), its replay with the story flags, and the talk from one card on both sides
R=build/pc/play/p5
cat > $R/junk2.json <<'J'
[{"x": -4064, "z": 4216, "r": 48, "note": "approach area 0 door 2 (the junk shop)"},
 {"x": -4064, "z": 4216, "r": 100000, "act": "CIRCLE", "yaw": 1024, "door": [0, 2], "arrive": [-64, 416]},
 {"x": 0, "z": 0, "r": 100000, "act": "WAIT", "n": 100, "note": "inside area 1"},
 {"x": -30, "z": 330, "r": 50, "note": "by the counter; the lady stands on the player's -x side"},
 {"x": 0, "z": 0, "r": 100000, "act": "CIRCLE", "yaw": 1024, "sel": 0, "note": "her talk: Yes sets flag 0xE"},
 {"x": 0, "z": 0, "r": 100000, "act": "WAIT", "n": 60, "sel": 0},
 {"x": 0, "z": 0, "r": 100000, "act": "CIRCLE", "yaw": 512, "sel": 0, "note": "her talk facing 512"},
 {"x": 0, "z": 0, "r": 100000, "act": "WAIT", "n": 60, "sel": 0},
 {"x": 0, "z": 0, "r": 100000, "act": "CIRCLE", "yaw": 1536, "sel": 0, "note": "her talk facing 1536"},
 {"x": 0, "z": 0, "r": 100000, "act": "WAIT", "n": 60, "sel": 0},
 {"x": -68, "z": 424, "r": 48}, {"x": -68, "z": 424, "r": 100000, "act": "CIRCLE", "yaw": 2048, "door": [1, 0], "arrive": [-4000, 4216]},
 {"x": -3584, "z": 8800, "r": 48}, {"x": -3584, "z": 8800, "r": 100000, "act": "CIRCLE", "yaw": 2048, "door": [0, 0], "arrive": [6144, 24576]},
 {"x": 0, "z": 0, "r": 100000, "act": "WAIT", "n": 100},
 {"x": 7680, "z": 20480, "r": 48}, {"x": 7680, "z": 20480, "r": 100000, "act": "CIRCLE", "yaw": 3072, "door": [2, 2], "arrive": [17152, 4992]},
 {"x": 0, "z": 0, "r": 100000, "act": "WAIT", "n": 200}]
J
.venv/bin/python tools/pc/doorroute.py walk $R/junk2.json $R/junk2 --preamble config/pc_play_city_northgate.press --from-pass 36540 \
    --end-pass 46000 --timeout 3000          # config/pc_play_subgate.press = three comment lines + $R/junk2/script.txt
# GDBWRAP: `exec gdb -q -batch -x FLAGS.gdb --args build/pc/pc_game "$@"`; FLAGS.gdb: `break pc_hook_frame if frame_calls == N`, `run`,
# printf of ps1ram[0xC1B60..0xC1B63] (stage, area, chapter), `x/32xb &ps1ram[0xBE378]` (Sce_flag), `x/8xb &ps1ram[0xBE474]` (lock flags)
.venv/bin/python tools/pc/game_run.py --program GDBWRAP --press-file config/pc_play_subgate.press --frames 42970 --timeout 2400 \
    --log $R/sgr.log -- --no-audio --jev-log $R/sgr.jev --jev-from 36500 --jev-step 6 --dump-at pass:42900 $R/s9-42900.png   # N = 42960
.venv/bin/python tools/pc/game_run.py --press-file config/pc_play_subgate.press --frames 37010 --timeout 1500 --save-at pass:37000 0 \
    --save-card p5junk.mcd --log $R/jgen.log -- --no-audio
# talk.press: the six Continue presses of row 17, then subgate's presses from pass 37326 to 39780 as cd:11+(P-37326+1500)
.venv/bin/python tools/pc/game_run.py --program GDBWRAP --card1 build/pc/cards/p5junk.mcd --card1-scratch --press-file $R/talk.press \
    --frames 9310 --timeout 900 --log $R/tpc.log -- --no-audio --jev-log $R/tpc.jev --jev-from 6000 --jev-step 6               # N = 9300
# Redux: row 17's scratch driver (the card into slot 1) with jev_run.run_probe("replay", talk.press, end_pass=9800,
# watch="0x800BE378:0x4,0x800BE474:0x1", watch_every=100) into $R/rxtalk
# P14: husband.json (a walk point at (22794, 7600), CIRCLE facing 0, WAIT 400) from the end of subgate (--from-pass 42980 --end-pass 52000)
# 21-25 (m7-pcplay6; R=build/pc/play/p6). The height maps: MAPWRAP runs `gdb -q -batch -x MAP.gdb --args build/pc/pc_game "$@"`;
# MAP.gdb breaks at `pc_hook_frame if frame_calls == N`, then a gdb Python script reads scratchpad 0x40..0x53 (g_scratch: the grid's
# origin, size and address), and for each cell centre writes (x, y, z) to scratchpad 0x3F0 and calls
# `((int(*)(short*))Map_ground_height)((short*)ADDR)` (the ground probe), writing JSON {x0, z0, w, h, step, hts: {y: rows}}.
#   stage 9: N = 43000 on config/pc_play_subgate.press, step 64, y -769 and -577 (map9b.json)
#   stage 5: N = 71270 on config/pc_play_uptown.press, step 128, y -1 (map5.json); stage 6: N = 73370 on hall1, y -1, -769 (map6.json)
# The walks, each from the last one's end (route files in $R: hus4, home1, car1, gate1, hall1, hall2 .json, their legs as in rows 21-25):
.venv/bin/python tools/pc/doorroute.py walk $R/hus4.json $R/hus4 --preamble config/pc_play_subgate.press --from-pass 42980 --end-pass 52000 --timeout 3000
.venv/bin/python tools/pc/doorroute.py walk $R/home1.json $R/home1 --preamble $R/hus4/script.txt --from-pass 47204 --end-pass 60000 --timeout 3400
.venv/bin/python tools/pc/doorroute.py walk $R/car1.json $R/car1 --preamble $R/home1/script.txt --from-pass 57302 --end-pass 66000 --timeout 3400
.venv/bin/python tools/pc/doorroute.py walk $R/gate1.json $R/gate1 --preamble $R/car1/script.txt --from-pass 65582 --end-pass 74000 --timeout 3400
.venv/bin/python tools/pc/doorroute.py walk $R/hall1.json $R/hall1 --preamble config/pc_play_uptown.press --from-pass 71291 --end-pass 78000 --timeout 3400
.venv/bin/python tools/pc/doorroute.py walk $R/hall2.json $R/hall2 --preamble $R/hall1/script.txt --from-pass 73379 --end-pass 80000 --timeout 3400
# press files = three comment lines + the last walk's script.txt (husband: hus4; uptown: gate1; cityhall: hall2); replays:
.venv/bin/python tools/pc/game_run.py --press-file config/pc_play_uptown.press --frames 71290 --timeout 2900 --log $R/rp-up.log -- \
    --no-audio --jev-log $R/rp-up.jev --jev-from 71270 --jev-step 6     # husband: --frames 47210; cityhall: --frames 75960
# 26-29 (m7-pcplay7; R=build/pc/play/p7). gdb probes as in 21-25 (PROBEWRAP: `gdb -q -batch -x PROBE.gdb --args build/pc/pc_game "$@"`,
# break at `pc_hook_frame if frame_calls == N`, print the door list at scratchpad 0x50 and Sce_flag / events / lock byte, dump ps1ram);
# the actors from the dump: st06 St06_spawned_slot_actors (slots) or st05 D_80138038, kind = byte +2, f04 = byte +4, pos at +0x14.
.venv/bin/python tools/pc/game_run.py --press-file config/pc_play_cityhall.press --frames 75960 --timeout 1900 --save-at pass:75950 0 \
    --save-card p7hall.mcd --log $R/hgen.log -- --no-audio
# hall.press: the six Continue presses (as in 17), then cd:12+600/800/950 CIRCLE (the door's line); off4.press: the six, then
# cd:12+600 DOWN,8 / cd:12+700 RIGHT,5 / cd:12+760 R1,37 / cd:12+850, +1000, +1150 CIRCLE, then pass:5990..10970 CIRCLE every 60
.venv/bin/python tools/pc/game_run.py --card1 build/pc/cards/p7hall.mcd --card1-scratch --press-file $R/off4.press --frames 11200 \
    --timeout 1100 --log $R/off4.log -- --no-audio --jev-log $R/off4.jev --jev-from 5900 --jev-step 20 --dump-at pass:8000 $R/o4-8000.png
# Redux: row 17's scratch driver with the same card and press file, jev_run.run_probe("replay", ..., end_pass=11100, watch=
# "0x800BE378:0xC,0x800BE438:0x4,0x800BE474:0x1,0x800C1B60:0x4") -> $R/rxoff/watch.txt; pictures by redux_frame.run_once -> $R/rx/
# The walks (route files in $R, their legs as in rows 27-29; the hand presses between them are in the press files):
.venv/bin/python tools/pc/doorroute.py walk $R/out1.json $R/out1 --preamble $R/mayorB.pre --from-pass 79300 --end-pass 80600 --timeout 2300
.venv/bin/python tools/pc/doorroute.py walk $R/back1.json $R/back1 --preamble $R/out1/script.txt --from-pass 80300 --end-pass 84500 --timeout 2600
.venv/bin/python tools/pc/doorroute.py walk $R/roll1.json $R/roll1 --preamble $R/tron.pre --from-pass 85400 --end-pass 92000 --timeout 3400
.venv/bin/python tools/pc/doorroute.py walk $R/card1.json $R/card1 --preamble $R/flut.pre --from-pass 88700 --end-pass 92500 --timeout 2900
# ($R/mayorB.pre = config/pc_play_mayor.press; tron.pre / flut.pre = config/pc_play_flutter2.press cut before pass 85400 / 88700)
.venv/bin/python tools/pc/game_run.py --press-file config/pc_play_mayor.press --frames 79310 --timeout 2600 --log $R/vmayor.log -- \
    --no-audio --jev-log $R/vmayor.jev --jev-from 79200 --jev-step 50          # flutter2: --frames 90860
# 30-32 (m7-pcplay8; R=build/pc/play/p8). Ground-probe maps: gdb breaks at `pc_hook_frame if frame_calls == N` and calls
# Map_ground_height (the ground probe) at each grid point over the collision grid's rectangle (g_scratch 0x40..0x47), at probe heights
# such as -1153, -1537, -769 (a scratch gdb Python script, not committed); a breadth-first search over the map gives the waypoints.
mkdir -p build/pc/play/p8 && R=build/pc/play/p8
.venv/bin/python tools/pc/game_run.py --press-file config/pc_play_flutter2.press --frames 90860 --timeout 1900 --save-at pass:90850 0 \
    --save-card p8sub.mcd --log $R/sgen.log -- --no-audio
echo '[{"x":7680,"z":20480,"r":48},{"x":7680,"z":20480,"r":100000,"act":"CIRCLE","yaw":3072,"door":[2,2],"arrive":[17152,4992]},{"x":0,"z":0,"r":100000,"act":"WAIT","n":100},{"x":17152,"z":4300},{"x":17152,"z":3424,"r":48},{"x":17152,"z":3424,"r":100000,"act":"CIRCLE","yaw":0,"door":[0,1],"arrive":[-768,7040]},{"x":0,"z":0,"r":100000,"act":"WAIT","n":100}]' > $R/w1.json
echo '[{"x":-1500,"z":6400,"r":64},{"x":-2720,"z":6400,"r":48},{"x":-2720,"z":6400,"r":100000,"act":"CIRCLE","yaw":1024,"door":[1,6]},{"x":-3300,"z":6400,"r":64},{"x":-3744,"z":6400,"r":48},{"x":-3744,"z":6400,"r":100000,"act":"CIRCLE","yaw":1024,"door":[1,7]},{"x":-4800,"z":6000,"r":64},{"x":-4352,"z":4700,"r":64},{"x":0,"z":0,"r":100000,"act":"WAIT","n":30}]' > $R/w3.json
echo '[{"x":-4352,"z":4448,"r":48},{"x":-4352,"z":4448,"r":100000,"act":"CIRCLE","yaw":0,"door":[1,8]},{"x":-4352,"z":3800,"r":64},{"x":-4352,"z":3328,"r":64},{"x":-3424,"z":3328,"r":48},{"x":-3424,"z":3328,"r":100000,"act":"CIRCLE","yaw":3072,"door":[1,9]},{"x":-2400,"z":3328,"r":64},{"x":0,"z":0,"r":100000,"act":"WAIT","n":30}]' > $R/w4.json
echo '[{"x":6336,"z":15200,"r":120},{"x":5440,"z":14850,"r":120},{"x":2368,"z":14850,"r":120},{"x":1500,"z":15040,"r":100},{"x":1500,"z":15040,"r":100000,"act":"THROUGH","to":[500,15104],"n":120,"door":[2,0],"arrive":[768,7936]},{"x":-2081,"z":7400,"r":200},{"x":-2081,"z":5900,"r":200},{"x":-4500,"z":1500,"r":300},{"x":-4032,"z":0,"r":150},{"x":-1856,"z":-400,"r":150},{"x":-1856,"z":-2880,"r":150},{"x":2368,"z":-2880,"r":150},{"x":3264,"z":-3600,"r":150},{"x":3328,"z":-4700,"r":400},{"x":3328,"z":-12000,"r":300},{"x":-576,"z":-12096,"r":150},{"x":-1600,"z":-12900,"r":150},{"x":-1728,"z":-20032,"r":150},{"x":-2240,"z":-20700,"r":150},{"x":-2816,"z":-21300,"r":150},{"x":-2816,"z":-21460,"r":100},{"x":-2816,"z":-21460,"r":100000,"act":"CIRCLE","yaw":0,"door":[0,1],"arrive":[-6912,8576]},{"x":0,"z":0,"r":100000,"act":"WAIT","n":200}]' > $R/w8.json
echo '[{"x":-6848,"z":1984,"r":150},{"x":-7104,"z":1088,"r":150},{"x":-7360,"z":-704,"r":150},{"x":-5056,"z":-704,"r":150},{"x":-4288,"z":-448,"r":150},{"x":-4032,"z":192,"r":150},{"x":-3520,"z":448,"r":150},{"x":-2752,"z":832,"r":150},{"x":-2368,"z":1216,"r":150},{"x":1600,"z":1344,"r":150},{"x":2368,"z":1600,"r":150},{"x":2624,"z":2240,"r":150},{"x":2752,"z":5000,"r":150},{"x":3072,"z":5168,"r":48},{"x":3072,"z":5168,"r":100000,"act":"CIRCLE","yaw":2048,"door":[0,1],"arrive":[-3179,2816]},{"x":0,"z":0,"r":100000,"act":"WAIT","n":300}]' > $R/w9.json
.venv/bin/python tools/pc/doorroute.py walk $R/w1.json $R/w1 --preamble config/pc_play_flutter2.press --from-pass 90850 --end-pass 95000 --timeout 1400
.venv/bin/python tools/pc/doorroute.py walk $R/w3.json $R/w3 --preamble $R/w1/script.txt --from-pass 93574 --end-pass 96000 --timeout 1400
.venv/bin/python tools/pc/doorroute.py walk $R/w4.json $R/w4 --preamble $R/w3/script.txt --from-pass 94432 --end-pass 97500 --timeout 1400
.venv/bin/python tools/pc/doorroute.py walk $R/w8.json $R/w8 --preamble config/pc_play_flutter2.press --from-pass 90850 --end-pass 100000 --timeout 1400
.venv/bin/python tools/pc/doorroute.py walk $R/w9.json $R/w9 --preamble $R/w8/script.txt --from-pass 94558 --end-pass 103000 --timeout 1400
# press files = three comment lines + the walk's script.txt (sub9west: w3; stage12door: w9); sub9death = w4's script.txt, then
# cd:307+400 START, +700 DOWN, +800 CROSS, +1100, +1300, +1500 CROSS. The cards and the Redux checks:
.venv/bin/python tools/pc/game_run.py --press-file config/pc_play_sub9west.press --frames 94440 --timeout 800 --save-at pass:94430 0 \
    --save-card p8west.mcd --log $R/genw.log -- --no-audio
.venv/bin/python tools/pc/game_run.py --press-file config/pc_play_stage12door.press --frames 97945 --timeout 800 --save-at pass:97935 0 \
    --save-card p8st12.mcd --log $R/gen12.log -- --no-audio
# westc.press: the six Continue presses (as in 17); st12c.press: the six, then cd:11+300 CIRCLE, +500, +650, +800 CROSS, +950 CIRCLE
.venv/bin/python tools/pc/game_run.py --card1 build/pc/cards/p8west.mcd --card1-scratch --press-file $R/westc.press --frames 13000 \
    --timeout 800 --log $R/cwb.log --trace-state -- --no-audio --jev-log $R/cwb.jev --jev-from 5000 --jev-step 50 --jev-foe
.venv/bin/python tools/pc/game_run.py --card1 build/pc/cards/p8st12.mcd --card1-scratch --press-file $R/st12c.press --frames 6400 \
    --timeout 500 --log $R/c12b.log -- --no-audio --jev-log $R/c12b.jev --jev-from 5000 --jev-step 25
# Redux: row 17's scratch driver (the card into slot 1), jev_run.run_probe("replay", ..., from_pass=5000, end_pass=8000 / 6400,
# watch as in 26) with westc.press / st12c.press -> $R/rxw/, $R/rx12/
# row 31 on both sides (pcplay8 review fix): dead2.press = westc.press, w4's presses from pass 96600 to 97200 as cd:12+(P-96600+800),
# then cd:16+400 START, +700 DOWN, +800 CROSS, +1100, +1300, +1500 CROSS; the PC with --frames 10500 --jev-from 5000 --jev-step 25,
# Redux with the scratch driver, end_pass=10500, from_pass=5000, step=25 -> build/pc/play/p9/d2.jev, build/pc/play/p9/rxd/
.venv/bin/python tools/pc/game_run.py --card1 build/pc/cards/p8west.mcd --card1-scratch --press-file config/pc_play_sub9death.press \
    --frames 100000 --timeout 1100 --log $R/v-death.log --trace-state -- --no-audio --jev-log $R/v-death.jev --jev-from 96600 --jev-step 50
# m7-pcplay9 (R=build/pc/play/p9): the re-walks are the earlier tasks' commands from the new passes (the files' headers); row 33:
.venv/bin/python tools/pc/doorroute.py walk $R/rt1.json $R/rt1 --preamble config/pc_play_flutter2.press --from-pass 93220 --end-pass 106000 \
    --timeout 1500    # rt1.json = p6/gate1.json's legs, then p6/hall1.json's with area 1 door 3 (1024, 9480), door [1, 3]
.venv/bin/python tools/pc/game_run.py --press-file config/pc_play_attack.press --frames 95310 --save-at pass:95298 0 \
    --save-card p9att.mcd --timeout 1500 --log $R/att0s.log -- --no-audio
.venv/bin/python tools/pc/game_run.py --card1 build/pc/cards/p9att.mcd --card1-scratch --press-file config/pc_play_attack_card.press \
    --frames 17000 --timeout 900 --log $R/rx/pcatt.log -- --no-audio --jev-log $R/rx/pcatt.jev --jev-from 4900 --jev-step 25
# Redux: the scratch driver (the card into slot 1), MML_SMOKE_LIVE_ANY_WINDOW=1, from_pass=4900, end_pass=17000, step=25 -> $R/rx/rxatt/.
# The New Game crossings: jev_play.py replay --backend pc --step 50 --end-pass E FILE (--out $R/rx/pc-NAME), then on Redux with
# MML_SMOKE_LIVE_ANY_WINDOW=1 (a stage load changes the window word) jev_play.py replay --compare $R/rx/pc-NAME/probe.log FILE
# P19: config/pc_play_attack.press cut at 99390, then cd:363+400 START, +700 DOWN, +800 CROSS, +1100, +1300, +1500 CROSS with
# --card1 p9att.mcd: with --no-audio stage 5 area 1 again at 101780 (hp 80); without it main state 9 stays at step 4
# m7-pcplay10 (R=build/pc/play/p10): the release manifest's passes from dense state logs of the 7 changed routes (pc_game --press-file
# config/pc_play_NAME.press --no-audio --no-card1 --no-card2 --trace-state --jev-log $R/dense/NAME.jev --jev-from 1 --jev-step 1, default
# --cd-timing), then make release-check (default cpu now): PASS 83/83.
# P19 (headless, then --window with SDL_VIDEODRIVER=dummy; --jev-record lets --press-file drive a window run):
SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=nosuchdriver build/pc/pc_game --chd disks/us/MEGAMAN_LEGENDS.chd --window --frames 7000 \
    --no-card1 --no-card2 --press-file config/pc_play_death.press --trace-state --jev-record --jev-log $R/win-fail.jev
# (SDL_AUDIODRIVER=dummy for a device that opens; headless: drop --window, --jev-record, with and without --no-audio)
# Redux crossings: the card at the mayor route's end, Continue, then the route's later presses moved by pass (P - 81660 + 5104; one
# 3-pass hold raised to 4 for the Redux pad); sub9death's six Continue presses at cd:76 (cd:305 - 241 + 12)
.venv/bin/python tools/pc/game_run.py --press-file config/pc_play_flutter2.press --frames 81670 --save-at pass:81660 0 \
    --save-card p10fl.mcd --timeout 900 --log $R/rx/genfl.log -- --no-audio
.venv/bin/python tools/pc/game_run.py --card1 build/pc/cards/p10fl.mcd --card1-scratch --press-file $R/rx/c-NAME.press --frames E \
    --timeout 1500 --log $R/rx/pc-c-NAME.log --trace-state -- --no-audio --jev-log $R/rx/pc-c-NAME.jev --jev-from 5000 --jev-step 25
# Redux: row 17's scratch driver (the card into slot 1), MML_SMOKE_LIVE_ANY_WINDOW=1, run_probe("replay", ..., from_pass=5000,
# end_pass=E, step=25) -> $R/rx/rxc-NAME/; E = 17500 flutter2, 25000 sub9death, 24500 stage12door. New Game: mayor.press on both
# (PC --jev-step 50 to 81700; Redux run_probe end_pass=81700, step=50 -> $R/rx/rxmayor/); the death script the same way (step 25).
# m7-pcplay11 (R=build/pc/play/p11; C=build/pc/cards/p9att.mcd): cont.press = config/pc_play_attack_card.press's first six presses
# (Continue); k6.json = [{"x":0,"z":0,"r":100000,"act":"KITE","await":true,"near":0,"far":350,"n":6000}]
.venv/bin/python tools/pc/doorroute.py walk $R/k6.json $R/k6 --preamble $R/cont.press --card1 $C --foe-sel 0x1C --from-pass 5130 \
    --end-pass 15000 --timeout 1500    # its presses to pass 11232 are config/pc_play_attack_robot1.press
.venv/bin/python tools/pc/jev_play.py replay --backend pc --card1 $C --out $R/rx/pc-r1 config/pc_play_attack_robot1.press
MML_SMOKE_LIVE_ANY_WINDOW=1 .venv/bin/python tools/pc/jev_play.py replay --card1 $C --redux ~/MML1/bin/pcsx-redux/pcsx-redux \
    --compare $R/rx/pc-r1/probe.log --out $R/rx/rx-r1 --timeout 3000 config/pc_play_attack_robot1.press
# P20 per pass: both again with --from-pass 9920 --step 1 --end-pass 9960 (-> $R/rx/pc-b1, $R/rx/rx-b1)
# the robots' spots: bX_Z.json = a 25-step FIGHT leg ["- 4"] (the wreck's life), a walk to (X, Z), then
# {"act":"KITE","ambush":true,"fire":2000,"home":[X,Z],"n":4000}
.venv/bin/python tools/pc/doorroute.py walk $R/bX_Z.json $R/bX_Z --preamble config/pc_play_attack_robot1.press --card1 $C \
    --foe-sel 0x1C --from-pass 11238 --end-pass 26000 --timeout 1700
# P21: the attack route from New Game with a state line every 250 passes
.venv/bin/python tools/pc/game_run.py --press-file config/pc_play_attack.press --frames 95300 --timeout 2000 \
    --log $R/attfull/pc.log -- --no-audio --jev-log $R/attfull/a.jev --jev-from 250 --jev-step 250
# m7-pcplay12 (R=build/pc/play/p12; C=build/pc/cards/p9att.mcd). P20, the PC: gdb on pc_game, break pc_hook_frame if frame_calls == 9941,
# then `watch -l *(short*)(g_arena+0xB51C8)` (player z), `(g_arena+0xB52CC)` (+0x11C) and `(g_arena+0xC0C26)` (the pad's now), printing
# frame_calls and pc_clock_vblanks(), to frame 9951:
gdb -q -batch -x $R/p20p.gdb --args build/pc/pc_game --chd disks/us/MEGAMAN_LEGENDS.chd --card1 $C --card1-scratch --no-card2 \
    --press-file config/pc_play_attack_robot1.press --no-audio --frames 9960
# P20, Redux: the stores to the player's position (-> $R/rxw), and to the pad record, now and +0x11C (-> $R/rxp)
MML_SMOKE_LIVE_ANY_WINDOW=1 .venv/bin/python tools/pc/jev_play.py replay --card1 $C --redux ~/MML1/bin/pcsx-redux/pcsx-redux --out $R/rxp \
    --timeout 3000 --from-pass 9935 --step 1 --end-pass 9956 --wwatch 0x800C0C00:0x8,0x800C0C26:0x2,0x800B52CC:0x2 --wwatch-from 9938 \
    config/pc_play_attack_robot1.press    # $R/rxw: --wwatch 0x800B51C4:0x18; the BIOS poll's stores (pc 0x44dc) count the vblanks a pass
# P21 / the route milestones: each New Game route with a state line every 5 passes to its documented end (NAME END from the route table)
build/pc/pc_game --chd disks/us/MEGAMAN_LEGENDS.chd --no-card1 --no-card2 --no-audio --press-file config/pc_play_NAME.press \
    --frames END --trace-state --jev-log $R/routes/NAME.jev --jev-from 5 --jev-step 5
# m7-pcplay13 (R=build/pc/play/p13; C=build/pc/cards/p9att.mcd): r2.json = a 25-step FIGHT leg ["- 4"], a walk to (2900, 3100), then
# {"act":"KITE","ambush":true,"rapid":true,"fire":2000,"home":[2900,3100],"n":4000}; s3.json = a walk to (-1000, 5200) and the same leg there
.venv/bin/python tools/pc/doorroute.py walk $R/r2.json $R/r2 --preamble config/pc_play_attack_robot1.press --card1 $C --foe-sel 0x1C \
    --from-pass 11238 --end-pass 26000 --timeout 1700
.venv/bin/python tools/pc/doorroute.py walk $R/s3.json $R/s3 --preamble $R/r2/script.txt --card1 $C --foe-sel 0x1C \
    --from-pass 22254 --end-pass 40000 --timeout 1700    # its presses are config/pc_play_attack_robots.press
.venv/bin/python tools/pc/jev_play.py replay --backend pc --card1 $C --out $R/rx/pc --from-pass 4900 --step 25 --end-pass 27600 \
    --timeout 2000 config/pc_play_attack_robots.press
MML_SMOKE_LIVE_ANY_WINDOW=1 .venv/bin/python tools/pc/jev_play.py replay --card1 $C --redux ~/MML1/bin/pcsx-redux/pcsx-redux \
    --compare $R/rx/pc/probe.log --out $R/rx/rx --from-pass 4900 --step 25 --end-pass 27600 --timeout 5000 config/pc_play_attack_robots.press
# the pool records left after robot 1: build/pc/pc_game --card1 $C --card1-scratch --press-file $R/s3/script.txt --frames 27700 --trace-state
#     --jev-foe-sel 0x0 / 0x32 / every other selector (one run each)
# 15: the stage sweep, 8 at a time (cards in build/pc/cards/up61sN.mcd; each worker's output in build/pc/play/sweep/ssN.out),
# one line a stage in sweep/all.txt
export SSWEEP_OUT=build/pc/play/sweep
mkdir -p "$SSWEEP_OUT"
seq 0 31 | xargs -P 8 -I{} bash tools/pc/ssweep.sh {} 20000 600 > "$SSWEEP_OUT/all.txt" 2>&1
sort -t' ' -k2,2n "$SSWEEP_OUT/all.txt"
# 15, then a traced Continue per stage from the card the sweep made: stages/sN.log (window per --trace-state), two pictures
# (sN-a.png at pass 9000, sN-b.png at pass 19000; sheet-b.png is the montage of the -b ones) and sN.jev
mkdir -p build/pc/play/stages
for N in $(seq 0 30); do
    O=build/pc/play/stages
    nice .venv/bin/python tools/pc/game_run.py --card1 "build/pc/cards/up61s$N.mcd" --card1-scratch --press cd:9+400 START \
        --press cd:9+700 DOWN --press cd:9+800 CROSS --press cd:9+1100 CROSS --press cd:9+1300 CROSS --press cd:9+1500 CROSS \
        --trace-state --log $O/s$N.log --frames 20000 --timeout 600 -- --no-audio --dump-at pass:9000 $O/s$N-a.png \
        --dump-at pass:19000 $O/s$N-b.png --jev-log $O/s$N.jev --jev-step 1000 > $O/s$N.out 2>&1
done
# 35 (historical m7-pcplay18; R=build/pc/play/p18, C=release-check's card-attack-boss card): P-S52 retains this prefix in the recipe;
# replay: nice build/pc/pc_game --card1 $C --card1-scratch --press-file config/pc_play_road_stage10_recipe.press --cd-timing cpu --no-audio \
#     --frames 58800 --jev-log $R/body.jev --jev-from 43000 --jev-step 50
# the car record and its reach box: gdb `break pc_hook_frame if frame_calls == 43290`, then a Python read of the 0x9CF88 pool
# (32 x 0x10C: flag +0, kind +2, owner +0x10, pos +0x14, angles +0x54) and of the owner's 12 bytes (x0, x1, z0, z1, y0, y1)
# the 2,300 trial: story_card.py card-attack.mcd p18-e2300.mcd --equipment earned2300 plus card-attack-boss's eleven --set-flag,
# then doorroute.py walk {"act": "KITE", "await": true, "near": 1600, "strafe": "RIGHT"} --preamble (attack_boss.press below 5150)
#     --card1 p18-e2300.mcd --from-pass 5150 --end-pass 14000
# 33 (m7-pcplay15): the uptown attack's boss and the mission's end, from the forged card card-attack-boss (make release-check
# writes it as build/pc/cards/release-run-*-card-attack-boss.mcd; by hand: save config/pc_play_attack.press at pass 90028 as
# att.mcd, then the forge below)
.venv/bin/python tools/pc/story_card.py build/pc/cards/att.mcd build/pc/cards/attboss.mcd --equipment uptown \
    $(for f in 0x386 0x38E 0x52D 0x605 0x607 0x608 0x609 0x60B 0x60D 0x610 0x611; do printf -- '--set-flag %s ' $f; done)
nice build/pc/pc_game --card1 build/pc/cards/attboss.mcd --card1-scratch \
    --press-file config/pc_play_attack_boss.press --cd-timing cpu --no-audio --frames 14000 \
    --jev-log build/pc/play/attack_boss.jev --jev-from 4900 --jev-step 25
```

```sh
# 16 (m7-pcsave1): the stage card by the support car, the game's own save (file 2), then Continue from file 2 and save again
# (file 3). The Redux side is the scratch driver of m7-pcplay4 (above), with the card copied to slot 1 and kept after the run;
# the RAM comparisons dump ps1ram with gdb at the --dump-at moments (PC) and main RAM in the probe's moment hook (Redux).
O=build/pc/sp; mkdir -p $O
nice .venv/bin/python tools/pc/game_run.py --press-file config/pc_play_citygate.press --frames 26570 --save-at pass:26560 0 \
    --save-card sp4.mcd --save-entry 1 --save-pos -3306,-1,1664,1024 --save-car 3,1 --timeout 900 --log $O/gen.log -- --no-audio
cp build/pc/cards/sp4.mcd build/pc/cards/sp4p.mcd
nice .venv/bin/python tools/pc/game_run.py --card1 build/pc/cards/sp4p.mcd --press-file config/pc_play_savepoint.press \
    --frames 12500 --timeout 600 --log $O/save1.log -- --no-audio
cp build/pc/cards/sp4p.mcd build/pc/cards/sp4l.mcd
nice .venv/bin/python tools/pc/game_run.py --card1 build/pc/cards/sp4l.mcd --press-file config/pc_play_savepoint_load.press \
    --frames 15000 --timeout 600 --log $O/save2.log -- --no-audio
.venv/bin/python tools/pc/savesum_check.py build/pc/cards/sp4l.mcd        # DASH00..02 ok
.venv/bin/python tools/pc/mcd_inspect.py diff build/pc/cards/sp4l.mcd REDUX_CARD   # the seal frames only
```

`config/pc_play_area2.press` (387 presses) and `config/pc_play_death.press` (63) hold button timings only: the user's six title presses, then the walker's
presses. Their headers say how they were made. So do m7-pcplay3's `config/pc_play_kattelox.press` (1,888), `config/pc_play_citygate.press`
(2,479), `config/pc_play_stage12.press` (2,145) and `config/pc_play_stage4.press` (2,495), each the earlier press files' presses followed by one walk's;
likewise m7-pcplay4's `config/pc_play_city_northgate.press` (2,672), m7-pcplay5's `config/pc_play_subgate.press` (3,032) and m7-pcplay6's
`config/pc_play_husband.press` (3,507), `config/pc_play_uptown.press` (5,379) and `config/pc_play_cityhall.press` (5,657); m7-pcplay7's `config/pc_play_mayor.press`
(5,715) and `config/pc_play_flutter2.press` (6,421), whose own presses are partly hand-placed (their headers say which); m7-pcplay8's `config/pc_play_sub9west.press` (6,652), `config/pc_play_sub9death.press` (7,170: six Continue presses after the
GAME OVER, for a run with `--card1 p8west.mcd`) and `config/pc_play_stage12door.press` (7,002). m7-pcplay9 re-recorded all of these under the
`--cd-timing cpu` default (now: area2 420, death 76, kattelox 1,852, citygate 2,498, stage12 2,076, stage4 2,472, city_northgate 2,652,
subgate 3,010, husband 3,529, uptown 5,461, cityhall 5,993, mayor 6,051, flutter2 6,755, sub9west 6,986, sub9death 7,277 for a run
with `--card1` = sub9west saved at pass 96794, stage12door 7,336) and added `config/pc_play_attack.press` (7,132) and
`config/pc_play_attack_card.press` (395, for a run with `--card1` = attack saved at pass 95298).



## Story order (m7-segroute19-r1)

The chapter is a story selector, not a stage number. `Game_advance_pending_chapter`
(in `src/main/cd_loader.c`) increments **pending** chapter `Game_pending_chapter`
(`Game_work+0x53`). The current chapter `D_800C1B62` (`+0x52`) is copied from it by
`Game_entry_state` when a stage is installed. `func_80065AA8` restores both bytes
on load/Continue, and `Title_run_task` zeroes both for New Game. A milestone
must observe both bytes around a transition rather than demand that the current
byte change on the same frame as the call. The table below is a code trace of all
11 game callers (13 call sites), not an input-completed playthrough. Scene and flag
numbers are hexadecimal; stage numbers are decimal, with the overlay ID in parentheses.
A caller's chapter assignment comes from its stage's chapter controller and scene
chain, rather than a chapter argument to the increment function (there is none).

| Chapter | Stage / scene and event | Every caller / flag or completion condition |
| --- | --- | --- |
| 0 → 1 | City Hall, 6 (`st06`), scene `13`, attack aftermath | `cutscene_stage_step.c`, `func_80105D20`: its three alternative finish arms (states 11, 15, 16), lines 182/268/307, set `2C`, clear `7E0`, then increment. These are three sites for one story step. |
| 1 → 2 | City Hall, 6, scene `1A`, license scene | `license_scene.c`, `func_801068BC:176`: state 10 grants `52B`; state 11 resets the player, calls `Scene_add_fade_step(16)` and increments. |
| 2 → 3 | Cardon Forest, 3 (`st03`), north-end scene `1F` | `area_spawns_and_forest_scenes.c`, `func_80104778:2311`, finish handler in `St03_dispatch_f04_c_handlers[2]` of scene dispatcher `func_8010489C`. `forest_dialog_partner.c`, `func_8010B7DC` starts `1F` past z=-20819; the finish restores the saved pose near `(-2834,-1,-21129)` and increments. No additional scene flag is set by this caller. |
| 3 → 4 | Cardon Ruins, 14 (`st0e`), scene `19`, yellow refractor reward | `stage_entry_and_cutscene.c`, `func_80100870:310`, finish handler of `func_80100564` / `D_8010FF44[2]`: grants `528`, calls `Scene_add_fade_step(D)`, increments. Chapter-3 controller `func_80100370` waits for `1E` before starting `19`. |
| 4 → 5 | Boat Shop, 13 (`st0d`), scene `20`, boat repair | `boat_shop_scenes.c`, `func_80101034:597`, finish handler of `func_80100DB4` / `D_8010C840[2]`: waits for transition phase `D_800C356C==2`, increments. The repair interaction is gated by `1E`; see Lake routes below. |
| 5 → 6 | Lake Jyun boat, 11 (`st0b`), scene `21` finish | `scene_and_near_actors.c`, `func_80101524:257`, finish handler of `func_80100808` / `D_80119D08[2]`: sends the player to stage 11 / area 2, clears player `f76` and `Game_work+83`, increments. Chapter-5 area-2 controller `func_801005EC` selects `21` on `1B`; later encounter selection uses `1C`/`1F` and scene `26`. This call alone is not proof of winning that later boat encounter. |
| 6 → 7 | Flutter takeoff, 24 (`st18`) / area 0, scene `30` | **Main** `game_envelope.c`, `Scene_step_flutter_takeoff:688`: at scene finish sets `55`, selects `2EB` (clearing the other `2E0..2EA` flags), increments and transfers to stage 27 (`st1b`) / area 6 at `(-64,-1,192)`, yaw 2048. Chapter-6 row of st18's `D_801020E8` starts scene `30`. This is the chapter-6 goal. |
| 7 → 8 | Air battle, 23 (`st17`), scene `37` finish | `timeline_and_tint_scenes.c`, `func_8011A574:850`, finish handler of `func_8011A710` / `St17_scene_2A_phases[2]` (was `D_80122A7C`): sets `2A`, increments, transfers to stage 27 / area 8 at `(112,-1,216)`, yaw 3072. Area-3 controller `func_80100778` chains scenes `34→35→36→37` using `605/606/607`. |
| 8 → 9 | Main Gate, 26 (`st1a`), terminal progression | `main_gate_scenes.c`, `func_801009E0:127`: current chapter must be 8; live terminal flag `56` causes the one-shot increment. No numbered scene starts in this caller. |
| 9 → 10 | Main Gate underground 3, 29 (`st1d`), final key interaction | `street_messages.c`, `func_80112D3C:110`: counts inventory `537/538/539` (`D_801155AC`, three **u32** entries); all three set `2B` and increment. Area enable flags `66/67/68` are a separate table. These are not Clozer's `534/535/536`. |
| 10 → 11 | Main Gate, 26, scene `45`, final boss finish → ending | `finale_scene.c`, `MainGate_finish_finale_scene`, finish handler of `func_8010523C` / `D_80130514[2]`: increments and transfers to stage 27 / area 1. Chapter 11 drives the ending chain; see the Main Gate/ending segments below. |

**Clozer's place.** There is no call to `Game_advance_pending_chapter` in either `st0a` or `st13`.
The chapter-6 Clozer card below was a chapter-only forged survey start; it does not
establish that the natural story requires visiting Clozer during chapter 6. Door 1
is locked for chapters 0..7 and opens for 8..11. Its earliest permitted visit follows
the takeoff and air battle; its chapter window overlaps Main Gate's chapter-8..10 work.
Clozer's subkeys `534/535/536` and completed key `44` are distinct from the Main
Gate keys. No chapter increment may be credited merely for reaching Clozer's roof,
entering st13, or operating its console.

**Lake Jyun and launch.** Lake's chapter-6 sub-gate controller (`st14`) earns `27`
from its key interaction, then `41` on boss activation. Its scene `25` finish
`func_80100A54` grants the red-refractor inventory flag `529` and does **not**
increment the chapter. The first Lake survey file stopped with the 2048-HP boss
active. The later `pc_play_seg_lake_takeoff.press` recording below earns the reward,
return and launch from lane1's Lake recipe plus explicitly disclosed earlier-story
prerequisites. Roll's SUPPORT talk
path checks the reward before offering the takeoff destination: entry 5 requires
`53D`, then `528` to branch to entry `B4`; `B4` branches to `B5` on `529`; `B5`
requires `1D1` clear and writes message variable `1D=2`. Without `529`, `B4`
uses its other dialogue path (also testing `1D0` and `11`). This was decoded from
the owned disc's `SUPPORT.BIN` / `STFF_FD.MSG`, not from Redux internals; only the
branch/variable facts are recorded here, no game message bytes or text. The
procedure was `mmlarc.walk_archive` to select the MSG member, its little-endian
u16 entry-offset table to bound each entry, then inspection of `9C` (flag branch),
`AC` (variable write) and `BF` (entry jump) against the corresponding Moji command
handlers in `src/main/collide_moji_hud.c` (scratch decoder:
`build/pc/segroute17/route-roll.py` (private, uncommitted)).
`Moji_variable_addresses[1D]` points to SUPPORT result byte `D_801DC2A8`.
`func_801D8448` returns that byte through `D_801DC210`; `Support_screen_state`
(`src/main/game_states.c:549`) passes destination 2 to `func_80016434`, which
requests stage 24 / area 0. The input route below follows Lake reward →
return to Roll → takeoff scene `30`; the chapter-7 air battle is a separate
recording with a disclosed entry/loadout card. The Clozer
chapter-only card has neither `528` nor `529` (nor the natural prior-story flags),
so supplying them in a new card would be a separate survey device, not this route.

## Segments

<!-- playthrough-split: segment sections live in docs/playthrough/ (tools/playthrough_split.py) -->

These start from regenerated story cards, separately from the New Game route above. A partial segment does not establish
its sub-gate's completion, and a forged card does not establish the story leading to its starting state.

The segment notes, one file per story part (a new section goes at the end of its part). An evidence line
elsewhere that cites "docs/pc-playthrough.md, <segment section>" means that section in these files:

- [Chapters 2-4](playthrough/1-forest-cardon.md): the Forest and the Cardon ruins
- [Chapters 4-7](playthrough/2-lake.md): Lake Jyun, the takeoff and the air-battle joins
- [Chapters 6-8](playthrough/3-clozer.md): the Clozer woods and sub-gate, the air battle and chapter 8
- [Chapters 8-11](playthrough/4-maingate-ending.md): the city, the Main Gate, the sub-cities and the ending

P-S69: [earned Lake loadout and damage](pc-playthrough-segroute69.md) records both
second-battle damage traces, the input-earned shop detours and their replay limits.

P-S71: [Life96, Lake victory and Clozer](pc-playthrough-segroute71.md) records
the input purchases, retained card legs, gate/refractor, boss victory and Clozer
key535/generator49, raised Guidance Unit and return to Flutter.

### P-S75: earned Woods ancestry and chapter-9 arrival

[The earned chain](pc-playthrough-segroute75.md) replaces lane3's Woods
`0x604` survey with an input-earned victory and license, replays the downstream
cards and reaches the chapter-9 heal terminal and Uptown arrival. The Uptown
fight is now won in P-S77; the sub-city fights and chapter10 Main Gate entry remain open.

### P-S77: earned Uptown victory and sub-city arrival

[The earned continuation](pc-playthrough-segroute77.md) wins Uptown with Active Buster and ordinary buster, saves at HP48, then Continues to sub-city1 at HP96. Both new cards copy their earned parents without a forge. The reference street1 combat dies with this weaker loadout; the remaining keys and final MainGate card are open. The linked table records every earned ancestor and the measured differences from decomp’s MainGate start.
### Street 3 cleared by inputs, life 36 (m7-pcplay63)

Continues the pcplay62 section (above). One release entry with a card: `card-lake-earned-mb-street3-clear`
(`config/pc_play_seg_lake_earned_mb_street3_clear.press`, 3,920 presses, 29,020 passes, saved live at 29000). It is pcplay62's
engine0 line to pass 24800, then a one-press change at 24864 (L1+SQUARE in place of RIGHT+SQUARE), which dodges the kind-3 contact
that cost engine0 32 life at 24918 (life stays 36). The window walker then took the engine below 0 (destroyed: its record leaves the
lists, about 26700-27000) and killed the last eight small records (four 0x37 at 552-632, four kind 3 at 8-328). **Flags 0x68 and
0x618 are set at 28820, life 36**, 3,180z (318 raw: the small records drop 150z), buster (wsel 8, the Active Buster at 0). A
message (msg 16) is open from about 28830 to the card. In lane6's tree the Woods 0x604 forge was inherited through card-lake-earned-machine-buster (historical: since m7-segroute97 this tree's ancestry has no inherited forge);
there is no new forge and no damage cut.

*What was missing in pcplay62:* the engine at life 0 is not destroyed. It needs one more hit in the same window (0 -> -40, then its
record goes about 100 passes later). In engine0 that last shot came 12 passes too late; replacing pcplay62's 25200-25212 presses
with SQUARE destroys it at life 4. After that the leftover small records still have to die, and at life 4 every touch kills, so
life is the lever: the dodge keeps 36, which leaves room for the mop-up's 4-16 hits from 0x37.

*How it was searched* (`tools/pc/routesearch.py` throughout, specs and runners in the local `build/pc/p63/`): splice sweeps with
a `cmd` runner, which replays the parent press file with the presses in one window replaced, so the rest of the line is kept;
sweeps and beams with pcplay62's window walker as the `cmd` decider; and score expressions over the probe build's engine (`R0l`),
`f68`, life and the small records' summed life. routesearch was fixed on the way: a run from a card starts at hp 0 (the title, the
Continue, a load), and its `hits` / `hp` / foe names used to treat that start as a death, so no climb from a card found a hit to
branch before. The state line now carries `flag68` and `flag618` (the street-3 clear), as release-check facts.

### Key room 3 and out of sub-city 1 by inputs, life 36 (m7-pcplay63)

The same run walks on from the clear point. Two more release entries with cards, both from `card-lake-earned-mb-street3`'s chain and
walked by pcplay62's waypoint decider (`build/pc/p62/walk.py`, local) on decomp's m7-segroute38 route:
- `card-lake-earned-mb-key3room` (`config/pc_play_seg_lake_earned_mb_key3room.press`, carded at 30150): the east door at
  (5120, -640 / -384), the inner door at (5343, -536) with CIRCLE (area 5), the chest at (256, -97, 0): **the third key, flag 0x539**,
  pending chapter 10; back out to street 3 at the door (4895, -512) by 30100 (a checkpoint), then west to the saved endpoint (3615, -512)
  by 30140 (the presses end at 30134; the card at 30150 holds (3615, -512)). Life 36, 3,180z, buster (wsel 8), special energy 0.
- `card-lake-earned-mb-street3-out` (`config/pc_play_seg_lake_earned_mb_street3_out.press`, 4,099 presses, carded at 30790): the
  same presses to 30100, then east-west along z ~-360 past the wall at x ~3553 and north along x ~450 to street 3's north door
  (512, 0, 5648), CIRCLE: **stage 8 area 0** at (6784, 768) by 30500 (decomp's m7-segroute38 destination). Life 36, 3,180z, buster,
  special energy 0.

No new forge (in lane6's tree the Woods 0x604 forge was inherited, as its press files' `Inherited forges` headers said; since m7-segroute97, on the forge-free root (now master's `card-earned-forest-604-survey`, P-S75), there is no inherited forge and the headers say so) and no damage cut.

*Next:* from stage 8 area 0 the walk to the Main Gate entry; life 36 of 96 with no pickup so far, so a heal (canteen or item) or the
9,500z damage cut (3,180z now) is the lever before the next fight.

### Stage 8 to the Main Gate's entry by inputs: the Junk Shop's Life Gauge and canteen (m7-pcplay64)

**The life lever: the Junk Shop (st04), 1,650z of the chain's 3,180z.** The stage-8 card's Continue already refills life (36 -> 96,
as decomp's stage-8 card does: 11 -> 96). On top of that, the shop sells (`docs/playthrough/4-maingate-ending.md`, P-S68):
- a Life Gauge for 1,000z at max 96: max 112, and life refilled to it;
- the Energy Canteen for 650z: 3 units of 16 (48 life), full when bought, used from the START screen.
Both fit; 1,530z are left. The 9,500z damage cut does not: it is 6,320z short, with no known farming leg. So the shop is the lever:
it is on decomp's way from stage 8 to the Main Gate, and it raises max life. Its Turbo Charger (2,200z, decomp's m7-segroute74 buy)
does not fit after the two.

**The legs** (both one run from `card-lake-earned-mb-street3-out`; the second file repeats the first's presses, then goes on):

| id | start card | end place | life | Zenny | weapon | special energy | canteen | card |
|---|---|---|---|---|---|---|---|---|
| card-lake-earned-mb-junkshop | card-lake-earned-mb-street3-out | the Market (stage 4 area 0), (-3968, 4216) | 112 (112) | 1,530z | buster (wsel 8) | 0 | 3/3 | 10750 |
| card-lake-earned-mb-maingate-entry | card-lake-earned-mb-street3-out | the Main Gate's entry, stage 26 area 9, (-768, 20960) | 112 (112) | 1,530z | buster (wsel 8) | 32 (0 until area 9's load ends, about 13690) | 3/3 | 13850 |

- *To the shop*: decomp's `config/pc_play_seg_ch9_chained_maingate.press` presses, cd-relative, replay unchanged on this card:
  stage 8, Downtown, stage 9, stage 27, the Market, the shop. The gauge is bought by 9300 (2,180z) and the canteen by 9450 (1,530z).
  Decomp's Turbo Charger presses (cd:28+843..1223) are dropped; the shop's leave entry (cd:28+1273..1333) is kept.
- *The Market*: decomp's walk to door 1 goes astray here (another crowd: the shop's dialogs stopped `rand()` for a different time).
  So it is walked live from pass 10600: `tools/pc/livewalk.py walk` on m7-pcplay54's route (`.team/m54/rmk.json`) to door 1
  (-3584, 2990), CIRCLE facing 0. Downtown (stage 5) at 11044.
- *To the Main Gate*: decomp's cd-relative presses from CD request 31 on, unchanged: stage 25 by 12000, stage 18 by 13000. Stage 26
  area 9, the Main Gate's entry (-768, 20992), at 13525. The file ends there (decomp's presses from CD request 42, inside area 9,
  are dropped), and the player stands at (-768, 20960).
- Not part of the routes: decomp's presses past the entry (CD request 42 on) lose all 112 life in areas 9 to 7 on this chain (life 0
  by 16500). The canteen is not used on them.

No new forge (in lane6's tree the Woods 0x604 forge was inherited, as its press files' `Inherited forges` headers said; since m7-segroute97, on the forge-free root (now master's `card-earned-forest-604-survey`, P-S75), there is no inherited forge and the headers say so), and no damage cut. The state
line now carries `canteen` / `canteen_max` (Game_work +0x7C/+0x7D), and the release check takes them as facts.

**Redux** (`~/MML1/bin/pcsx-redux`, `jev_play.py replay --backend redux --compare`, the same card and the
`card-lake-earned-mb-maingate-entry` presses to 13880, step 50): past the title and the card's Continue, the same to pass 5100 (stage 8,
life 96; the CD request count already differs there, 11 on Redux against 12 on the PC). The first difference is at 5150, in the first
Downtown steps: x 8320 / z -72 on the PC, 8288 / -52 on Redux. 170 of 277 state lines differ, mostly by tens of units. The route
holds on Redux: stage 5, stage 9, stage 27, the Market and the shop at the same passes, and the Life Gauge bought (life 112 by 9300).
Redux's state line has no Zenny or canteen fields, so those two buys are checked on the PC only. Redux's walk reaches the Market's
door 1 later (it is in stage 4 at 11050, when the PC is already in stage 5). Its cd-relative presses carry it on through stage 5
(12000) and stage 25 (13000), and at the end pass it is in stage 18 (43, -385), three CD loads behind the PC, not yet at the Main
Gate. The live-walked Market presses (pass: moments) are the part that does not carry over.

*Next:* the Main Gate itself from `card-lake-earned-mb-maingate-entry`: decomp's waypoint routes for areas 9 to 3 (segroute66,
`mg4/v003`) walked live, then area 1's hunt and area 2. The canteen (48) and 1,530z are in hand.

### The Main Gate from its entry to the Machine Buster's door by inputs (m7-pcplay65)

One run from `card-lake-earned-mb-maingate-entry` (Continue: life 112 of 112, the canteen 3/3, 1,530z, buster), carded at area 1,
area 2 and the boss door; each later file repeats the earlier one's presses, then goes on. The forged chain's crossing
(`seg_ch9_clozer_mb_ending`, decomp's m7-segroute94, with the Machine Buster) is the map: its cd-relative presses carry over where
nothing shoots (the CD request count is 35 lower here: 12 at area 9's control against 47), and the live parts are walked again
with `tools/pc/livewalk.py` on its routes, searched with `tools/pc/routesearch.py`.

| id | start card | end place | life (max) | Zenny | weapon | special energy | canteen | card |
|---|---|---|---|---|---|---|---|---|
| card-lake-earned-mb-maingate-area1 | card-lake-earned-mb-maingate-entry | area 1's arrival (896, -3840), at 7206 | 112 (112) | 1,530z | buster (wsel 8) | 32 | 3/3 | 7300 |
| card-lake-earned-mb-maingate-area2 | card-lake-earned-mb-maingate-entry | area 2's arrival (5888, -4480), at 22330 | 64 (112) | 2,780z | buster (wsel 8) | 32 | 3/3 | 22500 |
| card-lake-earned-mb-maingate-door | card-lake-earned-mb-maingate-entry | the boss door: area 2's intro object (477, -817), at 29676 | 80 (112); 112 after its Continue | 2,980z | buster (wsel 8) | 32 | 3/3 | 29680 |
| seg_lake_earned_mb_maingate_arena | card-lake-earned-mb-maingate-door | the arena, area 15 (0, 2200), at 8250 | 112 (112) | 2,980z | buster (wsel 8) | 0 in the arena | 3/3 | none |
| seg_lake_earned_mb_maingate_phase1 (m7-segroute98) | card-lake-earned-mb-maingate-door | phase 1 won: the boss (kind 19) at 0 at 18760, the player at (680, -278); attack 3 by the START menu | 16 (112) | 2,980z | buster (wsel 8) | 0 in the arena | 0/3 (used at 12554) | none |

- *Areas 9 to 5*: the forged chain's presses (its CD request 47, here 12), unchanged. No foe touches them.
- *Area 4*: the same presses walk into the kind-67 turret at (-1097, -13572) (stuck against it at z -13345, one 40-point hit),
  so area 4 is walked live on the forged chain's line, z -13410 past the turret, which fires after the player is by. No hit.
- *Area 3*: decomp's segroute94 area-3 variants (its two kind-67 turrets), 27 of them after the area-4 leg: 10 reach area 1 at full
  life; `a22400_22300_w0` (the line z -22400, then -22300) is the earliest, area 1 at 7206.
- *Area 1*: the three key shutters, their questions and the scene after them by the forged chain's presses (CD requests 49 to 63
  there, 14 to 28 here). Then the kind-0x57 guard (life 2560): the forged chain's AIMAT leg brings it to 1000 with the buster but the
  guard's kind-1 shots (a spread of 7) kill the player. A livewalk HUNT that steps out of them (`routesearch sweep --random`, then
  `climb` before each hit: dodge r 373, hold 6, side -1, back 1000) kills it at 21312 for two hits (112 -> 80 -> 48), and a pickup
  gives 64. Decomp's segroute94 route then goes on to the door's kind-61 record and door 0 (0x8002), with its post-AIMAT waypoint
  (-406, 3741) dropped (the player is not where the forged run left it, and that leg walks into a wall).
- *Area 2*: the forged chain's presses to CD request 67 + 882 (here 32 + 882), then decomp's segroute84 `a2p6` route walked live.
  As it stands it loses 52 to the kind-26 shots; with one dodge for all its legs (routesearch's `leg: "*"`, new in this task:
  dodge r 695, hold 6, side -1, jump 150) it loses nothing, and a pickup gives 80. The intro object (477, -817) is the boss door:
  turn to yaw 2048 and CIRCLE there, and the intro's areas 14, 10, 13 lead to the arena (area 15) with no input.
- *The door card*: saved at 29680 at the intro object. Its Continue refills life to 112 (as every card here does: the area-1
  and area-2 cards' Continues give 112 too) and puts the player at (477, -817), yaw 3012. `seg_lake_earned_mb_maingate_arena`
  replays that: turn, CIRCLE, the arena at 8250 with life 112.

No new forge (in lane6's tree the Woods 0x604 forge was inherited, as its press files' `Inherited forges` headers said; since m7-segroute97, on the forge-free root (now master's `card-earned-forest-604-survey`, P-S75), there is no inherited forge and the headers say so), no damage cut, no override.

**Redux** (`~/MML1/bin/pcsx-redux`, `jev_play.py replay --backend redux --compare`, step 25, the same entry card and
`card-lake-earned-mb-maingate-area1`'s presses to 7330): past the title and the card's Continue, `cross-check: SAME to pass 7330
(293 state lines compared)`: areas 9 to 5 by the cd-relative presses, the live-walked areas 4 and 3, and area 1 at the same passes,
life 112. No first difference in this leg.

**For the fight (decomp, m7-segroute97)**: from `card-lake-earned-mb-maingate-door`, the arena is reached with life 112 of max 112,
the Energy Canteen 3/3 (48 life), the buster (wsel 8, buster_attack 2; no Machine Buster in slot 2, unlike the forged chain),
special energy 32 (0 once in the arena), 2,980z. The forged chain entered phase 1 with life 160 of 160 and the Machine Buster.

### The earned chain's joins: the door at full life and four joins run through (m7-pcplay66)

`tools/pc/forge_census.py --chain card-lake-earned-mb-maingate-door --life-max 80` walks the earned chain from New Game to the
Machine Buster's door: 40 start links, one forge (`card-earned-road-604-survey`'s `set_flags` 1540, decomp's m7-segroute96
re-root), every link a join card. The census is in `docs/playthrough/README.md` ("Earned chain"). What was retired by inputs:

- **The door at 112 of 112.** pcplay65 reached the door at life 80 (the area-1 guard, kind 0x57, hit twice), so the door
  card's Continue gave +32. The guard's HUNT was searched again from pcplay65's pre-guard press file (`routesearch sweep
  --random 128`, then `climb` from the last pass before its one hit; params dodge r, hold, side, jump, fire, back): dodge r 484,
  hold 6, side 0, jump 400, fire 1976, back 800 kills it at 20116 with no hit, area 2 at 21174. Area 2's a2p6 route was swept
  with one dodge for all its legs (leg `*`): r 800, hold 6, side -1, jump 150, no hit. The area-2 and door files are re-cut from
  that run at the same places (area 2 card at 21346, the door at (479, -817) at 26352, card at 26356), both at 112 of 112; the
  arena leg (`seg_lake_earned_mb_maingate_arena`) replays from the new card unchanged after its first check.
- **Joins run through** (`tools/pc/routesearch.py splice`: the parent's presses to its save, the child's moved onto the same run
  from the child's control pass, its Continue-menu presses dropped, cd presses re-based by the CD count). The child entry keeps
  its id, milestone and end place and starts from the grandparent; the parent entry stays in the manifest off the chain.
  - `card-lake-earned-mb-street3-out` (36 of 96, +60): `card-lake-earned-mb-maingate-entry` runs on from `-street3`; the Junk
    Shop's gauge buy refills 36 -> 112 at the same pass. Stage 18 is walked live (a CIRCLE to (74, -385), facing 2268).
  - `card-lake-earned-mb-clozer-air-win` (51 of 80, +29): `card-lake-earned-mb-city-gauge` runs on from `-clozer-air-first`;
    Roll's SUPPORT talk refills 51 -> 80, the gauge 80 -> 96. Stage 5's door 2 is walked live (livewalk, CIRCLE facing 3072).
  - `card-lake-earned-mb-clozer-guidance-flutter` (48 of 80, +32): `card-lake-earned-mb-clozer-active-flutter` runs on from
    `-clozer-generator`; the leg's talk at (-64, 192) refills 48 -> 80 at 16831. No live walk needed.
  Each new card was checked against the old one by replaying the next leg from both: the same states, the rand count included
  (uptown-win to 26920, key534 to its end, the door leg to 26354).
- **The Continue's other effects.** Besides life, a Continue refills the special weapon's energy (`sp_energy`: 0 after the
  street-3 run, 32 after a Continue) and resets the rand count to 0. The rand reset is why a spliced run needs a live walk where
  the old leg met a moving object or a door it entered from a fixed spot (stage 18, stage 5).
- **Not retired, with the lever.** A join is worth running through only where the next leg holds a refill; otherwise the
  deficit moves on into a fight. `-clozer-console-area4` (life 8) and `-key2` (32) carry their deficit through their next legs
  (no refill; the console leg's Continue also respawns at (35, 64)). `-uptown-win` (48 of 96, +48): street 3 costs 60, and there
  is no heal on the way (the "heal terminal" is chapter 8's story terminal; the car is walled, pcplay58). The lever is the Uptown
  fight with less loss. `-clozer-boss` (won at life 0, +80): the boss with life left.
  Screened the same way with no use: `-key3` and `card-lake-earned-machine-buster` carry their deficit to the same end place;
  `-clozer-area9` → `-clozer-key535`, `-key1` → `-key2` and `card-attack-unforged-win` → `card-cityhall-unforged-heal` (life 11
  before the City Hall heal) die; `-takeoff` → `-clozer-area5` and `card-lake-earned-takeoff-survey` → `-boat1-won-survey`
  diverge with no refill before.
- **routelint over the chain: 0 findings.** `--fix` wrote the missing "Inherited forges" header line in 34 press files (comments
  only; no input hash changes), and the two entries with no end check got one from a replay: `card-attack` at 90026 (stage 5
  area 1, life 30) and `card-cityhall-unforged-heal` at 53682 (stage 6 area 0, life 80).
