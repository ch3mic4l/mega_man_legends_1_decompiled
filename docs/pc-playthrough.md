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
(the big-actor pool `D_800C3580`, kind 2, st00 `func_801076E8`; its life bar is a HUD enemy row): the walker's new `KITE` leg runs from it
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
(`func_8011C720`) sets 0x660, the attack's controller sets 0x59 and starts scene 7 (the player walked to (-512, -1, 6400) by 12446),
and its state 5 clears the attack's lock flags 0x7E1, 0x7E4, 0x7E6, 0x7E8 at 13740 (gdb). The New Game loadout can't win it (P18):
new card `card-attack-boss` (story_card.py `--equipment uptown` plus the item route's flags) and `config/pc_play_attack_boss.press`
(release-check `route-attack_boss`, end 14000). Redux, the same card and file: all 325 samples (25-pass, 4,900-13,000) equal. After the
mission the area's door 3 leads into City Hall (stage 6 area 2) at 13990, where a Tron scene plays at 16174 (flag 0x38F); not yet a
route (P18's proposed task). `make release-check`: 111 of 112, the one FAIL lane1's `seg_lake_waves`.

**m7-gotitle1 update (2026-11-11, swfix).** After GAME OVER the title is the game's own and equal on Redux: the attract demo, then
the "PRESS START BUTTON" title for 900 passes, then the opening intro. Stage 1 / window 0x14 (milestone 1's "title", and the title
sanroute1 pressed START on) is the intro; START skips it back to the title. `config/pc_play_death_continue.press` dies and continues
from a card on both backends ("Continue after GAME OVER" below).

## Milestones

| # | milestone | reached | evidence (under `build/pc/play/`) | problem | suggested fix task |
|---|---|---|---|---|---|
| 1 | boot, intro, title ("PRESS START BUTTON") | Y | R5 route (`r5.log`): stage 1 / window 0x14 at pass 143; `r5-title.png` | none | none |
| 2 | title menu, Options screen, cancel back | Y | R5 route, `cd:9+600 CROSS`; `r5-menu.png`, `r5-options.png` (Turn / Free Look / Sound / Map / Lock-On) | none | none |
| 3 | New Game, then the first ruin (stage 0, window 0x13) | Y | `r5.log`: window 0x13 at pass 4350, player at (2822, -4833), hp 80; `r5-stage.png` (corridor, HUD, map) | none | none |
| 4 | the first tutorial window and its "read again?" question | Y | `walker-walk3.log` passes 781-1351 (CROSS pages, RIGHT then CROSS on the question) | none | none |
| 5 | pause screen (START) and back | Y | R5 `cd:14+5700 START`, `cd:15+300 START`; `r5-pause.png` (Normal Items ... Close, LIFE, ZENNY 0, TIME) | none | none |
| 6 | soft reset (SELECT+START held), attract demo, title, a second New Game | Y | `r5.log`: stage 7 / window 0x1A (attract) at pass 12106, title at 14721, stage 0 again at 18689 (cd 27); 40,000 passes, all 17 presses down | none | none |
| 7 | the first fights (R2 lock-on, SQUARE buster) | Y | `walker-walk3.log`, legs 2, 5, 6, 17, 19, 21, 22; hp 80 -> 70, the route goes on | which enemies died is not checked (no field for it) | none |
| 8 | the two local doors of area 1 (CIRCLE at the door) | Y | `walker-walk3.log`: through z -9472 after CIRCLE at (-376, -9505), through z -8448 after CIRCLE at (-239, -8513) | none | none |
| 9 | the transfer door, area 1 -> area 2 | Y | `config/pc_play_area2.press` replayed (`verify.jev`): gmode 2 and z 6272 at pass 3900, cd 36, area 2 at pass 4350 | none | none |
| 10 | area 2 explored | Y | pcplay1: `walker-ex1..4.log` (4 seeds of random legs). pcplay2: `doorroute.py walk` climbs the platforms at z 8704 and 11776 to the barrier at (-59, -385, 14543), pass 6560 (`config/pc_play_area2_barrier.press`). m7-p5wall1: west along the corridor and up to (-6078, -577, 12417), two `SHOOT` legs (40 R2 + SQUARE shots each) at the breakable pillars (-5888, 12032) and (-5888, 13056) set events 0x609 and 0x608 (gdb on the replay: both set, pool slots 1-6 freed), back east, the second door at pass 9680, area 3 at pass 9782 (`config/pc_play_area3.press`, replayed: all 1,116 presses, end (-256, -385, -1632), hp 70; `open-9600.png` shows the player past z 14592). m7-pcplay3: areas 3 and 4 of stage 0 are row 11's | none: the wall was the game's barrier (P5) | none |
| 11 | leaving the first ruin (the stage change), then Kattelox Island | Y (to the city, stage 4) | m7-pcplay3, `build/pc/play/p3/`: area 3's boss killed by a `KITE` leg (near 1300, turn 900; `seg1/walker.log`: hp 70 throughout, `foe=0` at pass 13922, scene event 0x606, which st00 `func_80102058` reads to send the player to area 4); area 4 (the island top with the four markers, `a4-15390.png`), the takeoff, stage 2 (the flight scene) from pass 17902 and stage 3 at (-4584, -1, 1431) at pass 22552, its landing talk answered (`w4-sheet.png`, 12 pictures from pass 15600 to 26400). Replayed: `config/pc_play_kattelox.press` (1,888 presses, all down; end (-4575, -1, 1423), hp 80, pass 26500). On Kattelox: the police-car scene south of the landing field (pass 26598, flags 0x4 and 0x605; `pt-sheet.png`, "What's going on?"), area 1's walk-in door 1 to area 2 (pass 28158), the sub-gate door (area 2 door 2, to stage 9; the shopkeeper's talk, `lk-sheet.png`), the city gate (area 2 door 1, to stage 4; the officer: "This gate's malfunctioning", `lk4-sheet.png`; `config/pc_play_citygate.press`, replayed: end (6177, -1, 24671) at pass 32031), and stage 12 through area 0's cave door (pass 27966; `config/pc_play_stage12.press`, replayed: end (-6912, -1, 8576), `s12-sheet.png`). Through the story gate: CIRCLE at the kind-0x25 actor by the Flutter (pass ~27400), scene 2 (story flag 0; `v-s4-28400.png`), area 2, the city gate open, **stage 4 (the city's market street) at (-3584, -1, 8704) at pass 32436** (`config/pc_play_stage4.press`, 2,495 presses, replayed: end (-3584, -1, 8704) at pass 34250, `v-s4.png`) | the doors of stage 3 to stage 9, the Flutter's (area 1 door 2) and stage 12's second door stay shut by lock flags; the city gate was shut by 0x7E1 until story flag 0 (P1, solved). Two crashes on the way, fixed (P7, P8). The player's facing frozen after the police-car scene (P11: the walker presses no L1/R1, game behaviour on Redux too, m7-pcplay4) | none |
| 12 | long play | Y | Jev loop `0058-jev` (`/home/chris/MML1-jev/build/pc/jev/loop/0058-jev/script.txt`, 80,176 presses) replayed on this tree (`jev58.jev`): 483,262 passes, end state equal to the recorded one (x -161, z -9407, hp 80), 880 s | stays in area 1 | none |
| 13 | death, GAME OVER, back to the title | Y | `die-wav.log` (`--audio-wav`): hp 0 at pass ~2190 standing in the first fight, main state 9, `seq 0/0 playing` at 2765, state 9 step 6 at 2797, attract (stage 7) at 3829, title at 6453. pcplay2: `die2-null.log` (`--no-audio`, the null sink) and `die2-wav.log` (`--audio-wav`, same tree): the same state trace (attract at 3829, title at 6453), Jev state logs equal line for line (182 lines every 50 passes, `rand_calls` included), the same audio counters (13,338,005 frames over 18,147 vblanks). With neither flag the run still stays in state 9 (`die2-none.log`, gmode 9 at pass 9001) | none (P2 fixed by m7-pcplay2) | none |
| 14 | Continue from a memory card | Y | `stages/sN.log`: the six Continue presses load the card made by `--save-at` and its stage | none | none |
| 15 | every stage overlay loads and runs (forged cards, stages 0-30) | partly | `sweep/all.txt` (`tools/pc/ssweep.sh N`, 20,000 frames): 31 of 31 run to the frame bound, no stop. `stages/sN.log` + `--trace-state`: each loads its own window (0x13 + N); `sheet-b.png` (pass 19,000 of each). Stage 31 aborts (`pc_ps1_fn: R4: 0x00030054`): past the game's stage table, a forged-card artifact | the forged card keeps stage 0's start position, so in most stages the player falls in a void (arms up, black screen); stage 3 places the player itself (forest), stage 6 shows a room with NPCs. This proves the overlays run, not that the stages play | P3 |
| 16 | the game's own save (in-game save point) | Y (from a stage card; PC = Redux) | m7-pcsave1, `build/pc/sp/` (the route itself still does not reach it, P1): the save point is the **support car** (st03 kind 0x11 = `func_80110BEC`, spawn type 0x60 selector 0x11; `Stg_facing_check` sets `D_800C1B91` = 1 when the player has selected it and faces it, main state 3 then runs state 5, the SUPPORT overlay: "Talk to Data", "Save", `func_800665FC(1)`, the card screens). The car spawns only where Game_work +0x78..+0x7A says (out, stage, area: `func_8002EA50`), which story events in stages 5/6/15 set and Roll's "Support Car" answer 0 moves to stage 3, area 1; a route card made before them has 0, 255, 255, so `pc_game --save-car 3,1` parks it in the forged save (the game's own field). Card: `config/pc_play_citygate.press` saved at pass 26560 as stage 3, entry 1, at (-3306, -1, 1664), angle 1024; `config/pc_play_savepoint.press` saves file 2 through the menu, `config/pc_play_savepoint_load.press` Continues from file 2 and saves file 3. **Bytes:** PC and Redux cards after the first save and after the second differ only in the 112 seal bytes of the saved block (`Save_image_seal`'s six `rand()` seed words and their sums); every packer field, the header/icon, the other blocks and the directory frames are equal; both seals are valid (`savesum_check.py`). The seeds are the same `rand()` sequence from 0x00AFB97F, one call apart (first save: PC call 7925, Redux 7926; second: PC 5816, Redux 5815): P16 (the known CD-lag family, m7-pcrand1). **Load:** Continue from file 2 on both, RAM at cd:11+1000 and cd:11+1380: the 33 saved regions (7,179 B: stage/area, Game_work's saved fields, position, angle, `Sce_flag`, `D_800BD3B8`, `D_800BC9B8`, the player's saved bytes) equal. **File 3 against file 2** (PC; the same on Redux): the [N] and time text of the header, the time digits `D_80097FD4`, the play-time counter `D_800C1B1C` (GW +0x0C), GW +0x62 (3, 4, 5 in files 1..3), the player's bytes +0x171 and +0x44E (0 -> 1: story flag 0x1A is clear in file 1 and set in file 2, in the session that visited the SUPPORT screen (its writer not traced), so Continue's st03 `Stg_entry_setup` entry 1 sets +0x44E = 1 and the stage step copies +0x173 to +0x171), the seals; nothing else. **Player mode** (master 21b01aac1, `--play --headless`, scratch XDG): the save lands in `$XDG_DATA_HOME/mml-pc/card1.mcd` (byte-equal to this run's PC card), and a restart Continues from it at (-3104, -1, 1664) and saves file 3 byte-equal too | P1 (route), P16 (the CD-lag family) | none (P16 closed by m7-pcrand1: it waits on the open CD timing-model decision) |
| 17 | pictures against Redux on the play path | partly | title/menu/options/stage/pause pictures look right by eye. m7-p5wall1: area 2's arrival picture (`a2-1.png`, pcplay1's walker turned back to the entry door) has its left half drawn by map back faces in the original's fixed colour 0x2C010101 (P5), and Redux shows the same black half from a card at that pose (m7-pcplay4: 0.35 % of pixels differ, none in the black area); the barrier picture is the game's energy barrier (P5) | Redux does not follow a closed-loop walk script (it ends at (-306, -12255) in area 1, `redux-walk3/`), because the PC's one-pass CD-finish lag shifts `rand()` (`docs/emulator.md`, m7-jevdiv); a card at the pose (stage card + `--save-pos`) is the way to a same-moment Redux picture past the first fight; the barrier picture rests on the code | P4 |
| 18 | sound | Y (by ear) | user check 2026-11-10 (`docs/pc-port.md`, "Listening list"): menu SE, stage score, XA door scene, game-over jingle sound good | reverb not yet measured against Redux | none here (D9 tasks) |
| 19 | the city (stage 4) toward the next story point | partly (the north gate) | m7-pcplay4, `build/pc/play/p4/`: from the market street's arrival (-3584, 8704), area 0 door 5 (CIRCLE, angle 3072) into area 4 (a clothing shop, `shop-a4.png`) at pass 32910 and back out at pass 34692; north to area 0 door 1 (the north gate, (-3584, 2880)): CIRCLE gives the card reader's "Please insert Citizen's card" (`s5-msg2.png`, pass 35154) and the gate stays shut. `config/pc_play_city_northgate.press` (2,672 presses, replayed: all down, end (-3576, -1, 2977) in stage 4, hp 80, pass 36540) | the north gate is a story gate (P12); the walker stalls at a storefront short of door 6 (P13) | P12, P13 |
| 20 | the junk shop's request and the sub-gate (stage 9) | partly (stage 9's entry) | m7-pcplay5, `build/pc/play/p5/`: from the north gate (`config/pc_play_city_northgate.press`), area 0 door 2 (CIRCLE, angle 1024) into area 1 (the junk shop, `shop-37480.png`) at pass 36726; by the counter (-30, 330) a CIRCLE facing angle 1024 (the lady stands on the player's -x side) starts her talk at pass 37500, and its question is answered Yes (`"sel": 0`); out through area 1 door 0 (pass 39912), area 0 door 0 to stage 3 (pass 40404) and stage 3 area 2 door 2 (the sub-gate, lock slot 2) into **stage 9 at (17152, -769, 4992)** at pass 41532 (`junk2/walker.log`). `config/pc_play_subgate.press` (3,032 presses, replayed: all down, end (17152, -769, 4992) in stage 9, hp 80, pass 42956; gdb at pass 42960: `Sce_flag` bytes 0-2 = 98 26 02, flag 0xE set, 0x24 at the north gate). The talk from one card on both sides (`p5junk.mcd`, a live save in the shop at pass 37000; `talk.press`): the same end pose (4, -1, 297, angle 1440), `Sce_flag` 98 26 00 00 and lock byte 0x40 on the PC (gdb, pass 9300) and on Redux (`rxtalk/watch.txt`, pass 9700) | stage 9's area 0 is a maze with Reaverbots: the walker, steering straight at the husband, meets its walls and dies (game over at pass ~47500, `husband/walker.log`, `h9-*.png`; P14) | P14 |
| 21 | stage 9's maze to the husband (P14) | Y | m7-pcplay6, `build/pc/play/p6/`: a height map of area 0 from the game's ground probe `func_8004920C` (gdb at pass 43000, 64-unit steps, `map9b.json`) gives waypoints (17152, 4300), (19264, 4300), (19264, 8384), (20800, 8384), down the ramp to (20800, 10432), (22848, 10432), north to (22848, 8400); a FIGHT leg (n 300) kills the snakes (kind 0x19) in the rectangle st09 `func_801080B8` checks before he talks (else "Hurry! Get that snake thing!"); from (22794, 7540) a CIRCLE facing 0 starts his talk: "I'm going home!", flag 0xC (`Sce_flag` byte 1 0x26 to 0x2E), hp 80 to 72 (`hus4/walker.log`). `config/pc_play_husband.press` (3,507 presses, replayed: all down, end (22626, -577, 7563) in stage 9, hp 72, pass 47211) | none | none |
| 22 | back to the junk shop: the husband at home | Y | `home1/walker.log`: area 0 door 0 (CIRCLE from (17152, 5040)) to stage 3 at pass 48056, stage 3 area 2 door 1 to stage 4 at pass 49400, the shop door at pass 53774; his talk (msg 1, passes 54536-55778; `home-55200.png`: "it doesn't run anymore, but y...") sets flag 0x22 (`Sce_flag` byte 4 = 0x28 at pass 57290; flag 0x24 too) | none (an r 48 point in front of the shop door oscillated for 3,000 passes before the door took; a door transferred only from within about 100 units of its point (a CIRCLE from 104 to 360 units did nothing), so stand points sit there) | none |
| 23 | Roll at the Flutter (stage 3 area 2) | Y | `car1/walker.log`: with flags 0xC and 0x22, st03's controller `func_80100BF8` places Roll (`D_80116754`: (5870, -1, 19954)); a CIRCLE from (5963, 19872) starts her talk at pass 59012 (flag 0x45 by pass 61400), then the Flutter's room (main state 5): a Yes / No answered No, and her menu (Talk / About Special Weapons / About Item Development / About the Support Car / Leave) Leave (`c-61500.png`); flag 0x46 is set by pass 65570 (`Sce_flag` byte 8 = 06); back in stage 3 at (5879, -1, 20122), pass 65582 | the walker pressed RIGHT forever in her vertical menu: fixed (a list RIGHT does not move is walked with DOWN / UP, `tests/test_doorroute.py`) | none |
| 24 | the north gate into stage 5 | Y | `gate1/walker.log`: back to stage 4 (pass 66596); at z 3584 below the gate a boy stops the player: "Read instructions again?", "You can move slowly by pressing the O button" (`gc-70550.png`); st04 `func_80100594` (state 10 on flag 0x46) sets 0x60F when the player crosses z 3584 walking slowly (the player's f09 = 1), else 0x610 and the talk repeats. A FIGHT leg pressing UP + CIRCLE crosses it (passes 68168-68312); door 1 (CIRCLE facing 0) takes the player to **stage 5 (5632, -1536)** at pass 68918; Tron and the Servbots' scene plays (`s5-69300.png`); flags then 9C 2E 00 20 B0 (0x5, 0x20 set). `config/pc_play_uptown.press` (5,379 presses, replayed: all down, end (5654, -1, -1408) in stage 5, hp 72, pass 71291) | none | none |
| 25 | City Hall (stage 6) | Y | `hall1/walker.log`: stage 5's east street south, then west (`map5.json`) to area 0 door 3 (1024, 9408): stage 6 at (512, -1, -9728), pass 72173 (hp 72 to 56 in the street); `hall2/walker.log`: the stairs on the x 2560 side (ground probe: -1 at z -3200 to -769 at z 0, `map6.json`) and north to area 0 door 1 (512, -768, 2800): "Officer: Sorry--no unauthorized entry allowed!" (`h-b.png`). The east wing's door 3 does not transfer from (7902, -2823); the two people on the ground floor do not talk (`hall3`, `hall4`). `config/pc_play_cityhall.press` (5,657 presses, replayed: all down, end (514, -769, 2655) in stage 6, hp 56, pass 75961) | the inner door is guarded: P15, solved (row 26: the officers, not the door) | none |
| 26 | past City Hall's officer: the Mayor (flag 2) | Y | m7-pcplay7, `build/pc/play/p7/`: from the inner door (`config/pc_play_cityhall.press`, pass 75953), DOWN 8 and RIGHT 5 to (706, -769, 2367) beside the east officer (726, -769, 2222), R1 37 to yaw 4, CIRCLE: "he's in a meeting with the mayor--please wait one minute." (`o3-1100.png`); scene 0xD moves the player to (600, 2100), then into area 1 at (0, -140) (pass 76900); scene 0xB (Amelia and Barrell, `o4-8000.png`); in control at pass 79250 (`o4-11100.png`). gdb (`mayor.log`): stage 6 area 1, flags BC 2E 00 20 B0 (flag 2 set), event 0x605 set, lock byte 0x44. Redux, the same card (`p7hall.mcd`, pass 75950) and presses (`hall.press`, `off4.press`): the locked-door line at cd:12+700 as on the PC (`rx/redux-cd_12_700.png`); after the talk the lock byte 0x44 -> 0x04 (pass 6550), area 0 -> 1 (6650), flag 2 (6750), the same text timings (`rxoff/watch.txt`, `rxoff/probe.log`). `config/pc_play_mayor.press` (5,715 presses, replayed: all down, end (0, -1, -140) in stage 6, pass 79311) | none | none |
| 27 | Tron and Paprika in stage 5 (flag 1) | Y | `out1`, `back1/walker.log`: area 1 door 0 to stage 15 area 2 (pass 80182), its door 0 to stage 6 area 0 (80720), down the stairs, door 2 to stage 5 (82034); with flag 2 st05 `func_80106CCC` spawns Tron's talk point (kind 9, (1836, 5215)) and Paprika (kind 0x2A, (2028, 5215)) (`func_801016F0`; `s5b.png`: Tron up the lamp post, the dog below). Paprika alone: "grrrr!!" (`d5-84300.png`, f08 = 3). UP 4, RIGHT 16 to (1800, 5056), R1 37 to yaw 2052, CIRCLE: Tron, "What are you staring at!?" (`t1-83260.png`; ST05_00's text, which ends with `9A 40 06`: event 0x640); RIGHT 10, UP 4, L1 23 to (2153, 5182) yaw 1008, CIRCLE: Paprika with 0x640 takes the f08 = 4 chain (`func_80117AD8`), the scene (`t2-84000.png`, `t2-85300.png`) sets 0x641 and the controller flag 1; in control at pass 85380. gdb (`s5c.log`): flags FC 2E 00 20 B0, lock byte 0x34 | none | none |
| 28 | back to the Flutter: scene 8 (flag 0x1F) | Y | `roll1/walker.log`: stage 5 door 0 (slot 1) to stage 4 (86534), stage 4 door 0 to stage 3 area 2 (87986); st03 `func_80100BF8` with flags 1 and 2 starts scene 8 (scene state 3): the Bonnes (`r-88200.png`: "Servbot: Aye-aye, Miss Tron! Up and away!"), messages to pass 88400; a second gauge on the right of the HUD afterwards (`r-88600.png`). gdb (`s3a.log`): flags FC 2E 01 20 B0 (0x1F set). Same on Redux from one card (`p7tron.mcd`, saved at pass 85400 on `config/pc_play_flutter2.press`; presses shifted by -79700, `tronc.press`): the plain grey frame behind the Servbot line at pass 8500 (= 88200) and the HUD with the second gauge at 8900, at the same cd on both (`tc-8500.png`, `tc-8900.png` vs `rxt/redux-pass_8500.png`, `rxt/redux-pass_8900.png`): the game's own frames, not a PC fault | none | none |
| 29 | Roll's talk: the card (flags 6 and 0xB) | Y | `card1/walker.log` to (5902, 20487), then UP 3 to (5909, 20391) north of Roll (kind 5, (5921, 20278)) and CIRCLE: st03 `func_8010ACFC` sets event 0x604, the controller (state 2) starts scene 8 with scene state 4: Roll ("I've never seen ones like that before...", `c2-89300.png`), the sub-gate (`c2-89900.png`); in control at pass 90520 facing the sub-gate (`c2-90850.png`). gdb (`s3b.log`): flags FE 3E 01 20 B0 (6 and 0xB set). `config/pc_play_flutter2.press` (6,421 presses, replayed: all down, end (6274, -1, 20746) in stage 3, pass 90850) | none | none |
| 30 | the sub-gate to stage 9 area 1's west room | Y | m7-pcplay8, `build/pc/play/p8/`: from the card's end (`config/pc_play_flutter2.press`, pass 90850), `w1/walker.log`: stage 3 area 2 door 2 (CIRCLE, slot 2, open since entry 14 of st03 `D_801152EC`) to stage 9 area 0 (pass 91372), area 0 door 1 (a transfer) to area 1 at (-768, -1153, 7040) (92968); `w3/walker.log`: local doors 6 and 7 (CIRCLE, angle 1024) west to the west room, (-4270, -1153, 4673) at pass 94432 (`w3-94430.png`). Area 1's floor from the game's ground probe (`func_8004920C` called by gdb over the collision grid, `map9a1.json`). Redux, the same card (`p8west.mcd`, saved at pass 94430) and the six Continue presses (`westc.press`): stage 9 at cd 12 on both, the room's hits at the same times (hp 80 -> 60 at pass 5240 on Redux, by the PC's 5250 sample; then 44, 28, 12 and 0 at 5858 on Redux, by the PC's 5875 sample; knocked to (-4404, 5264) on both), then hp 0 and standing to the end of both runs (Redux pass 8000, PC 13000; `rxw/probe.log`, `cwb.jev`). Life 0 is not out: the game's own rule (PL_WORK life is negative when out), on Redux too. `config/pc_play_sub9west.press` (6,652 presses, replayed: all down, end (-4270, -1153, 4673) in stage 9, pass 94432) | the way on (P17) | P17 |
| 31 | death in stage 9, GAME OVER, Continue | Y | `w4/walker.log` (the walker under door 8, P17): hits take hp from 56 to 0 (pass 96640) and to -20 (97031: main state 9, GAME OVER), the attract (stage 7, cd 307) at 98429; then the six Continue presses relative to the attract's CD read (cd:307+400 START, ...) with card 1 = `p8west.mcd`: stage 9 area 1 at pass 99050, the room's hits again (hp 60 at 99300). The same path with and without the card inserted (death at 97031 in both, `go2.log`, `go4.log`). `config/pc_play_sub9death.press` (7,170 presses, replayed with `--card1 p8west.mcd --card1-scratch`: state 9 at 97031, stage 9 at 99050, end (-4129, -1153, 4753), pass 100000). Redux, the same card (`p8west.mcd`) and presses (`dead2.press`: the six Continue presses, w4's presses from pass 96600 to 97200 as cd:12+(P-96600+800), then the six again at cd:16, the first CD read after GAME OVER, as cd:307 in the route; pcplay8 review fix): hp 0 at pass 5875 on both, -20 at 6225 on Redux and by the PC's 6250 sample, main state 9 (GAME OVER) by 6275 on both (PC 6257), cd 16 at 6725 on both, stage 9 again at 8250 (gmode 3, cd 18, by 8400 on both) and the room's hits again (hp 60 at 8525 on both); of 221 samples (25-pass steps, 5000-10500) stage, hp, gmode and cd differ in 3: the load's one-pass CD lag (5100) and two hits a sample apart (5675, 6225; `build/pc/play/p9/d2.jev` against `p9/rxd/probe.log`) | none | none |
| 32 | stage 12's door 1 to stage 14 (the sub-gate's other way) | N (locked, the game's rule) | `w8/walker.log`: stage 3 area 2 door 0 (walk-in) to area 1 (pass 91222), area 1 south and east (ground-probe maps `map3a2.json`, `map3a1.json`, `map3a0.json`) to area 0, area 0 south along x -1728 to the cave door (CIRCLE) and stage 12 (93352); `w9/walker.log`: across stage 12 (`map12.json`) to door 1 (3072, 0, 5264), slot 2, at pass ~96630: CIRCLE shows the door's message, no transfer. st0c `func_80100DE8` (the area set-up) writes lock slots 1 and 2 (`D_8010CB98`) from `D_8010CBA0[chapter]`: chapters 0 and 1 lock slot 2, chapter 2 opens it; chapter 3's area-0 step `func_80101000` opens both on flag 0x30. Redux, the same card (`p8st12.mcd`, pass 97935) and presses (`st12c.press`: the six, then cd:11+300 CIRCLE, three CROSS, CIRCLE): the message at pass 5354, closed at 5714, again at 6002 (`rx12/probe.log`); the PC's 25-pass samples 5375, 5725, 6025 (`c12b.jev`). `config/pc_play_stage12door.press` (7,002 presses, replayed: end (3086, -1, 5199) in stage 12, pass 97954) | the chapter (P17) | P17 |
| 33 | the uptown attack: stage 5 area 1, its scene, MISSION START, the robots, the item, the boss and the mission's end | Y (the end from a forged loadout; the New Game loadout loses the boss) | m7-pcplay9, `build/pc/play/p9/`: `rt1/walker.log`, from the card's end (`config/pc_play_flutter2.press`, pass 93220) on gate1's legs: stage 3 area 2 door 1 to the city (93388), north through the north gate (area 0 door 1, CIRCLE) to **stage 5 area 1** at (5632, -1, -1536) (95104; `area=1`). With flag 6 set and 0x2C clear st04's area set-up (`src/ovl/st04/text.c`) writes 1 to `D_8010AABB`, area 0 door 1's destination area (the door records are 24 bytes from `0x8010AA9C`: +7 of door 1); st09's `D_8011D67B` is +7 of stage 9 area 2's door 0 (to stage 5), so both ways in lead to area 1. The scene (messages from 95302) walks the player to (1016, -1, 7587); MISSION START and "Each of the three servbot's robots is unique" (`build/pc/frames/vblank199300.png` of `rt1pic.log`); the first robot's hits take the route's hp 14 to -5 and GAME OVER (main state 9 at 99631). `config/pc_play_attack.press` (7,132 presses, replayed: end (1016, -1, 7587), hp 14, pass 99390). Card `p9att.mcd` from it at pass 95298 (after the load); `config/pc_play_attack_card.press` (395 presses: the six Continue presses, then `att5/walker.log`, one WAIT leg with the walker's FIGHT rule): stage 5 area 1 at 5124 with hp 80, the scene again, a blue Servbot tank (`vblank20100.png`), hp 80 to 30 by 9850, then no enemy in view and no hits to 17000, at (568, -1, 5175). Redux, the same card and presses (`rx/rxatt/probe.log` against `rx/pcatt.jev`): all 485 samples (25-pass steps, 4,900-17,000) equal in stage, position, hp, gmode, cd and rand calls. m7-pcplay11, `build/pc/play/p11/`: the robots are pool `D_8009F108` records of selector 0x1C (`--jev-foe-sel 0x1C`); `k6/walker.log` (one KITE leg, `await`, `far` 350, from the card): the 1856 robot parks at (2458, -1, 8647) and is shot down from (2235, 8752), `fn` 3 to 2 at pass 11232, hp 37; `config/pc_play_attack_robot1.press` (715 presses, replayed to 11400: (2272, -1, 8446), hp 53 after the wreck's life). Redux, the same card and file (`rx/rx-r1/probe.log` against `rx/pc-r1/probe.log`, 25-pass steps from 4,900): equal to 9,925; per pass (`rx/rx-b1` against `rx/pc-b1`) equal to 9,948, at 9,949 z 8731 PC vs 8766 Redux (P20). m7-pcplay13, `build/pc/play/p13/`: robot 0 down at 22254 from (2900, 3100) and robot 1 at 27498 from (-1000, 5200), hp 24, with KITE `ambush` + `rapid` (`config/pc_play_attack_robots.press`, 1,319 presses, replayed: (-966, -1, 5087), hp 24 at 27600); nothing follows in 9,000 passes. Redux, the same card and file: first different at 9,950 (P20) m7-pcplay14, `build/pc/play/p14/`: the attack route re-recorded (94100, hp 30), card `card-attack` from it at 90028; robot 1's item touched at 27709 (flag 0x611), message 0x28 and 0x620 at 27777, scene 6, the area again at 31765 waiting for 0x660 with a new foe (`config/pc_play_attack_item.press`, 1,404 presses, replayed: (1024, -1, 7136), hp 24 at 31800). Redux, the same card and file: first different at 9,950 (P20). m7-pcplay15, `build/pc/play/p15/`: from card `card-attack-boss` (card-attack's save forged with the item route's flags and loadout `uptown`), `config/pc_play_attack_boss.press` (345 presses: the six Continue presses, then `win/walker.log`, one KITE leg, `await`, near 1600, strafe RIGHT): scene 6 at 5150, the boss 4096 at 10934, down (-44) at 12164, flags 0x660 and 0x59, scene 7, the lock flags cleared at 13740; end 14000 at (-512, -1, 6400), hp 31 (release-check `route-attack_boss`). Redux, the same card and file (`rxboss/rx/probe.log` against `rxboss/pc.jev`): all 325 samples (25-pass, 4,900-13,000) equal in stage, window, position, yaw, hp, gmode, mode, message, cd and rand calls (Redux's probe has no area or flag columns). | the boss with the New Game loadout (P18); GAME OVER without `--no-audio` (P19); a press a pass late after a long Redux pass (P20, CPU time) | P18, P19, P20 |
| 34 | City Hall's raid and chapter step 0 -> 1: stage 6 area 2, the seven raid robots, the HUD boss, scenes 0x11-0x13, the Mayor's office | Y (from row 33's forged card) | m7-pcplay16, `config/pc_play_cityhall_raid.press` (release-check `route-cityhall_raid`, P22): row 33's end, area 1 door 3 into stage 6 area 2 (13990), the raid's seven pool records down by 27292 and its HUD boss (life 2496) by 30290 (flags 0x640, 0x51), scenes 0x11, 0x12 and 0x13 (the Mayor's reward, flag 0x52C), 0x13's finish at 37833 (0x2C set, 0x7E0 cleared, pending chapter 1); end pass 38500 in area 4 at (-78, -1, -81), hp 11. Same-card Redux comparison: P22. |
| 19 | play with keyboard in a window | Y (old build) | the user played `pc_game --window` to the second door of area 1 on 2026-10-18 (`docs/emulator.md`, "The user's route on both backends") | not repeated on this tree (needs the user) | none |

## Problems, the most blocking first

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
   Flag 0 is set by st03 `func_8010263C` (scene handler 2 of `D_80115370`, states 11 and 12), and that scene is started by area 1's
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
3. **P3: the forged-stage sweep proves loading only (size M).** A card made with `--save-stage N` keeps stage 0's start
   position and New Game's entry, so most stages show the player falling through a void. Cards made in each stage by real
   play (after P1), or a `--save-entry` per stage that names that stage's own spawn, would make each stage's first area
   playable from a card.
4. **P4: no same-moment Redux pictures past the first fight (size M).** A closed-loop script made on the PC diverges on Redux
   (the CD-finish lag of `docs/pc-port.md`, "Boot-rung RAM comparison", Timing). Either remove the lag, or make the moments on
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
5. **P5, solved by m7-p5wall1: the barrier in area 2 is the game's gate.** The "garbage texel" wall at z 14592 is drawn by
   the placed-model pool `D_800BF118` (32 slots of 0x50 B; `func_80029B94` -> `Model_draw_placed` -> `func_8002A6E8`, found with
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
   `func_80017478` <- `func_80015DB4`. The image-set addresses it follows (and their sub-records' data words) are masked to 24 bits
   (`PSX_TAG_ADDR_MASK`, KUSEG on the PS1) and were read with `PS1_P`, which aborts on KUSEG on the PC; they now go through
   `PS1_KUSEG_P` (also in `func_8011917C`). Same PS1 code (`make check` green).
8. **P8, fixed by m7-pcplay3: the flight scene (stage 2) crashed in `RotMatrixYXZ` (SIGSEGV, pass ~17900).** The pose call
   `func_800334C4(rec)` from st02's `func_80102990` (the record of slot 1 of `D_8009F108`, kind 0x27 sub 4) got a PS1 address as a
   host pointer: st02's two local prototypes said `void func_800334C4(s32);` and its three callers passed `(s32)PS1_A(rec)`, where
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
   (UP/DOWN along the facing, LEFT/RIGHT across it, a strafe) and only L1/R1 turn him: the player's turn step `func_80042154`
   (main, from `func_8003C88C`'s state handler) adds the turn to `rot.y` only while the buttons in `+0x11C` meet the turn pair at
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
   while flag 0xC is clear; his talk (event 0x60C) starts scene 0x17, whose cutscene `func_80100788` sets flag 0xC. (4) The
   way to stage 5 (stage 9 area 2 door 0, or the north gate's other side, stage 5 door 0). Stage 5 area 0 door 3 leads to stage 6;
   st06 `func_80100928` (areas 1 and 4) sets flag 2 and starts scene 0xB in chapter 0 (City Hall: Amelia, the Digger's License,
   item 0x2C, `9A 2C 05`). (5) Only then does stage 5 set flag 1: st05 `func_80106CCC`'s state 0 enters state 1 only when flag 2
   is set and flag 1 clear (`src/ovl/st05/text_801060D4.c`, the flag-2 arm), and state 1 waits for event 0x641 or 0x642, then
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

16. **P16, closed by m7-pcrand1: `rand()` is one call apart from Redux at the game's saves: the known CD-lag family, not a new bug.** (Numbered P14 by m7-pcsave1; renamed, lane6's P14 is stage 9's maze.) m7-pcsave1: the same card and presses (cd:N+K moments) give saves whose seal seeds are the same generator sequence one call apart, in either direction (first save PC call 7925, Redux 7926; second, from a Continue, PC 5816, Redux 5815). *Method:* both save runs with a per-pass trace (Redux: `redux/frame_probe.lua`'s pass trace plus an exec breakpoint on main's `rand` wrapper with `$ra`; the PC: `tools/pc/frametrace_gdb.py` plus a breakpoint on `psyq_rand`, and `--jev-log --jev-step 1` for `rand_calls`; scratch copies, nothing kept), compared at equal (cd, since). *First divergence:* the counts agree at every pass of the stage walk (7,924 calls in run 1, 5,814 in run 2; m7-pcsave1's 4148 / 4149 at cd:11+1000 was the two RAM dumps' sampling points: both have made 4,148 at that loop top) and part at the SUPPORT screen's request: run 1 at cd:11+1913 (Redux 7925, PC 7924: Redux makes one more call), run 2 at cd:11+1402 (PC 5815, Redux 5814: the PC makes one more). The extra call is st03 `func_801104C0`'s per-frame `fBE = rand()` (Redux `$ra` 0x8011053C), one more stage frame on one side; the seal's 12 draws come next on both. *Why:* main state 5 (`Support_screen_state`) step 1 runs the stage frame (`func_80015DB4`) until `D_80098810` is set, and the kind-7 request's `Load_screen_begin_step` sets it in the first pass whose display-buffer byte (scratchpad 0) is nonzero. Both sides issue the request (`CdControl` 0x16) in the same cd:N+K pass, but the buffer phase there is opposite: the PC's pass number is 3 ahead (Redux 6997 / PC 7000 at cd:11+1911), an odd offset, and the loop flips the buffer every pass (`docs/pc-port.md`, "Same-moment frames" item 7). Run 1 (request at cd:11+1912): the PC's pass flips to buffer 1 and starts the loading screen at once, Redux's flips to 0 and starts it a pass later; run 2 (request at cd:11+1401, the other parity) is the other way round. *Where the odd offset comes from:* the `Cd_request_finish` passes, Redux / PC: 14/14, 42/43, 131/132, 174/175, 185/186, 194/195, 202/204, 3328/3330, 3417/3419 (m7-cdlag2's numbers for finishes 1-9: +1 from 2, the byte loops; +2 from 7, the Seek bit), then 10 5008/5010 (+2, inherited) and **11 5086/5089 (+3)**, the same in run 2 (5058/5060, 5136/5139). Finish 11 is the Continue's stage load, a `func_8001BB4C` chunk load (ReadN, the 10-slot ring): Redux takes six sectors in pass 5084 (the end sector inside that pass, as at m7-cdlag1's finish 14), the PC five, the last one a pass later (ReadN to finish: 77 passes on Redux, 78 on the PC): m7-cdlag1's class (a), the loader's CPU time that no `src/pc/` code charges (`docs/emulator.md`, the m7-cdlag1 and m7-cdlag2 paragraphs). Not fixed here: the fix is that open timing-model decision (the byte charge needs a `PC_HOOK` in `func_8001BB4C`'s PC body). *Play:* in these runs nothing that plays reads the shifted draws (the extra draw is the next call before the seal), the save and the loaded state are otherwise equal, and both seals are valid; but from then on every draw is one call apart, and the same family already turned a knockback the other way (m7-jevdiv, `docs/emulator.md`: `Player_hit_react`'s `rand() & 0x100`, yaw 3704 on Redux, 3960 on the PC), so any AI or drop that reads `rand` later can differ from Redux.

17. **P17, resolved by m7-pcplay9 (m7-pcplay8; numbered P16 there, renamed at the m7-pcplay9 merge: master's P16 is m7-pcrand1's): the way on after Roll's card.** The route reaches stage 9 area 1's corridor and west room (row 30)
   and nothing further on the story. That part of area 1 has three exits: area 0's transfer door 1 and the local doors 6 and 7 (all
   used). Door 8 (-4352, -1536, 4352) and door 9 (-3328, -1536, 3328) are on the -1537 level, a walkway 384 units above the west
   room's floor. Under door 8 a block of that height stops the player at z 4641, and the walker's jumps reach y -1299 at most
   (`w4/walker.log`, `w10-north.png`). A one-cell wall at x 416 (z 5632..6592) closes the corridor east (`w2-93600.png`; not in
   the door list). Behind it are the middle block (area 1 door 2, a transfer to area 4), door 10 and 11's rooms, door 0 (to stage 3 area 0, whose
   side is slot 4, locked in chapter 0 by entry 0 of st03 `D_801152EC`) and the east block with door 4 to stage 14 (slot 0xC, open).
   Stage 12's door 1, the other way into stage 14, is locked until chapter 2 (row 32). The chapter is 0 here (`D_800C1B62`;
   scenes raise the pending byte with `func_8001D974`, and the next stage change copies it).
   *Candidates, not yet tried:* (a) the event that raises the chapter: callers of `func_8001D974` are scene steps in st0e, st0b,
   st0d, st06, st17, st1a, st1d and main `func_80068DAC` (`game_envelope.c`, flag 0x55); (b) the records that only flag 6 without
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
18. **P18, open (m7-pcplay9; m7-pcplay10 progress): the uptown attack's mission (size M).** From the card at full life the walker's fight (R2 lock-on and SQUARE,
   one WAIT leg) takes a blue Servbot tank's hits from 80 to 30 by pass 9850, then no enemy is in view and no hit comes to pass 17000, at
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
   `D_8009F108` (16 x 0x3C0, in-use bits `D_800987E8`), ObjHdr selector 0x1C (handler `func_801137AC`, mode table `D_801313DC`), life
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
   *m7-pcplay14 progress:* the end condition. The uptown attack's controller is st05 `func_80106E38` (area 1's handler of
   `D_80130930`; its state at +4 of the record at 0x800989F8): state 0 starts scene 0xE and spawns, state 1 waits for flag
   0x611, state 2 for 0x620 (then sets 0x621 and starts scene 6), state 4 for 0x660 (then sets 0x59, the attack done, and starts
   scene 7). From the attack card it sat in state 1 from pass 8734 on (gdb). 0x611's only writer is `func_80123094`, mode 4 of
   the kind-13 actor of the pool `D_8009CF88` (table `D_8012DB2C[13]` = `func_801228EC`, modes `D_80132190`) that robot 2's
   set-up makes (`Stg_init_actor_companion`, `D_80138094`): the robots carry it, and when robot 1 goes down (27501) it hops to
   (-465, -221, 4096), lands at 27582 and bobs there (mode 0, `func_80122C54`), whose touch test (|dy| < 0x80 and dx*dx + dz*dz
   < 0x400 from the player) plays sound 5 and gives mode 4. attack_robots' player stood 1,100 units away. A walk onto it
   (`config/pc_play_attack_item.press`, the attack card): 0x611 at 27709 and a message; the stage controller (`Scene_work`, its
   handler `D_8012F458[2]` = `func_801038C4`) shows message 0x28 and sets 0x620 and 0x52D at 27777; the attack controller sets
   0x621 and starts scene 6 (the player at (1024, -1, 7136)); the area is set up again at 31765 and the controller, through
   state 3 (flag 9 set), waits in state 4 for 0x660, with a new foe (life 4096, not a `D_8009F108` record) at (1024, 8448) from
   31772, whose first hit takes 20 at ~31840. End of the route: pass 31800, hp 24 (release-check `route-attack_item`). No PC
   stop or wrong behaviour on the way. Redux, the same card (`card-attack`) and `config/pc_play_attack_item.press` (25-pass samples from 4,900, `build/pc/play/p14/rxitem/rx/probe.log` against `pc.jev`): equal to 9,925, first different at 9,950 (z 8720 PC, 8755 Redux), P20's 35 units in the first robot's presses (CPU time); 875 of 1,077 samples differ after it, and at 31,800 Redux's player is at (1016, 7587) with hp 80 and a message open.
   *Proposed task (M):* m7-pcplay15: the fight after the item (what sets 0x660: its foe's handler and life), then scene 7, flag
   0x59 and the next story state, on the attack card.
   *m7-pcplay15 progress:* the mission's end, from a forged loadout. The new foe is the boss, st05's fixed record 0x800C3580 (step
   `func_8011AFA0`, handlers `D_80131998` by f09, life f6E 4096); only scene 6's handler `func_80101C24` (case 6 of `func_801017C4`,
   step 2) spawns it, at (0x400, -1, 0x2100). `func_8011DA0C` (damage) and `func_8011D1E0` set f09 = 0xB at life <= 0, and handler
   11 (`func_8011C720`) sets 0x660 (and calls `func_8001B33C` while the player lives); the controller then sets 0x59, starts scene 7
   and in state 5 clears the lock flags (`func_8001E4C4` over `D_80130A34`, gdb at 13740), then 0xFF. The New Game loadout loses: its
   buster does 24 a shot and the boss hits for 20, so from the item route (hp 24) the best run left it at 3832, and from a full-life
   card with the item flags (`p15item.mcd`) at 3472 (four KITE variants); with loadout `uptown` (90 a shot, hp 96) the eighth variant
   won. The card: `card-attack-boss` (release-check generator: card-attack's save at 90028, `story_card.forge` sets 0x386 0x38E
   0x52D 0x605 0x607 0x608 0x609 0x60B 0x60D 0x610 0x611, the flags of the live route's boss start except 9, 0x620, 0x621 (with 9 set
   scene 6 never runs and no boss spawns), and `--equipment uptown`); the route `config/pc_play_attack_boss.press` (row 33). Chapter
   stays 0. After it: area 1's door 3 (1024, 9408) leads into City Hall, stage 6 area 2 (13990), whose chapter-0 handler
   (`func_801009AC`, `D_80122508[2]`) starts scene 0xF and waits for 0x621 (`func_8011B164`'s flags 0x622..0x626) or 0x640
   (`func_801153B0`, with 0x51); on the way a Tron scene (her cockpit, `build/pc/play/p15/h16200.png`) plays at 16174 and sets 0x38F.
   No PC stop or wrong behaviour on the way.
   The route is all chapter 0, before lane3's step 0 -> 1 ("Story order": City Hall, scene 0x13, the attack's aftermath, st06
   `func_80105D20`); `func_801009AC`'s case 2 calls `func_8001DDE4(0x13)`.
   *Proposed task (M):* m7-pcplay16: chapter step 0 -> 1, City Hall after the attack (stage 6 area 2: what sets 0x621/0x640, scene
   0x13 and the chapter increment) on `card-attack-boss`'s route; separately, a New Game route to the uptown loadout (where the game sells or
   gives the buster parts) so the boss needs no forged card.
19. **P19, resolved by m7-pcplay10 (m7-pcplay9): GAME OVER never ends without `--no-audio` (size S).** Main state 9's step 4 waits for START or for
   `func_8001A0A8(0)` to answer 0 (`func_80016798`, `src/main/game_800155A4.c`). For the stage 5 area 1 death (main state 9 at pass 99631),
   a run without `--no-audio` (`game_run.py` without it, and every `jev_pcrun.py` run: the walker, `jev_play.py --backend pc`) stays at step 4
   (cd 362) to the end of the run (12,000 passes), while `--no-audio` steps on at 99964 and reaches the card prompt (`att0.log`, `att1.log`,
   `att4.log`, `att3/`). The runs are equal until then. Row 31's stage 9 death steps on with and without it. *Proposed task (S):* m7-sndgo1:
   why `func_8001A0A8(0)` stays nonzero with the audio path (jingle 0x41, or the attack's music on that channel), with the same death on Redux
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
   position has one writer, `func_8002FEA4` (moves by the turned offset, from `func_8003D124` through `func_80041E90`), whose side
   component `+0x48` is 0x140 while the held word `+0x11C` (the pad's `now`, `D_800C0C26`) has DOWN with LEFT. Press 500 holds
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

22. **P22, open (m7-pcplay16): City Hall's raid, chapter 0 -> 1 won; chapter 1 -> 2 and the earned loadout still to route (size L).**
   *Route:* `config/pc_play_cityhall_raid.press` (row 34) continues row 33's forged card past the mission's end: area 1 door 3 into
   stage 6 area 2 (st06 `func_801009AC`: flag 0x620, scene 0xF). The raid is seven pool records (`D_8009F108`; st06's slot table
   `D_8012BAAC`, group step `func_801197D0`): three of selector 0x23 (life 576) and four of 0x20 (life 768), no HUD bar, hunted with
   `walk --foe-sel 0x20,0x23` and KITE (`near` 400, `far` 1200, `strafe` LEFT; two legs, as scene 0xF moves the player at 16042),
   no damage taken. 300 passes after the last slot (`func_80119AF8`) flag 0x628, then message 0x626 and the HUD boss (life 2496,
   not a pool record), won by a second walk (KITE `near` 900, `far` 2500, `strafe` LEFT; hp 31 to 11). Its last state
   (`func_801153B0`) sets 0x640 and 0x51; area 2's handler runs scenes 0x11 (0x641), 0x12 (0x630) and 0x13 in the Mayor's office
   (area 4), whose finish (`func_80105D20`) sets 0x2C, clears 0x7E0 and raises the pending chapter to 1 (gdb on the file).
   The raid's countdown (`func_8011B444`, the least of seven map cells) reached 0 at 19853, before the slots were down, so
   0x625 and 0x629 are set; the game goes on. A faster clear that avoids 0x629 is not tried.
   *PC fix:* the first robot's death crashed `pc_game` (SIGSEGV in `func_801197D0`): a released slot with no peer has link word 0,
   and the original clears `peer + 0x328` with no null test (low RAM 0x328 on the PS1). The peer now goes through `PS1_P_LOW`
   (`bdd9dcca5`); the route crosses the site at 16684 and on.
   *Redux, same card and file* (`jev_run.run_probe` replay with `~/MML1/bin/pcsx-redux`, 25-pass samples 13,000-38,500): equal to
   16,500; first difference at 16,525, x/z 14 units (Redux (-1420, 507), PC (-1406, 493)), rand_calls equal, in the first KITE leg's
   presses (the P20 class). It compounds (rand_calls apart by 17,000) and Redux never finishes the raid (area 2, hp 19 at 38,500): the
   route replays on the PC only. Its cause is open (size M, the P20 trace method).
   *Chapter 1 -> 2 (not routed):* chapter 1's area table (`D_80122520`: area 1 `func_80100BA0`, area 4 `func_80100C44`) starts
   the license scene 0x1A only when flag 0x10 is set. The only code that sets 0x10 is st0a (stage 10) `text_80114268.c` case 5,
   and st0a's area handler (`text.c`) runs scene 0x14 on flag 0x26, then scene 0x15 on 0x10: chapter 1 goes through stage 10
   before the license. Next: route from row 34's end to stage 10, find what sets 0x26, earn 0x10, return to City Hall area 1 or 4.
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
   0x527 and 0x52A, and 30 zenny (`D_800C1B2C`, gdb at 28300 on this route's card, which keeps card-attack's zenny). `uptown`
   adds parts 0x502, 0x505 and 0x514 (three slots, flag 0x526), the life item 0x523 (96) and the damage cut (0x53A-0x53C).
   Measured on the boss with the same KITE leg: parts 0x502/0x505/0x514 alone (no life item, no cut) leave it at 2566 and the
   player dies; 0x502/0x505 in two slots, 1306, dead. Both trials drop the life item and the cut together, so they show only
   that these two forges lose on this KITE route; the smallest sufficient forge is undetermined (parts with life alone, or with
   the cut alone, are untested), and the declared `uptown` preset is the one measured to win. With 30 zenny no shop
   buys any of it. Next: find where the game gives these parts and the life item before uptown (ruin chests, the junk shop's
   stock, rewards) and route the earning legs, or route enough zenny first; until then the forge stays as row 33 states it.

### Item sources before the uptown boss (P22, m7-pcplay17)

Where the uptown forge's items come from (`story_card.py` preset `uptown`; item n is flag 0x500 + n). Prices are the game's own table
`D_8008FD3C` (u16 per item, read from the user's `ROCK_NEO.EXE` at run time; the life item's price is rewritten from entries 0x84.. by the
gauge maximum when a shop's answer list is built, `Moji_cmd_B8_answer_list_build`). Grants by message use command 0x9A
(`Moji_cmd_9A_sce_flag_set`, flag halfword after it): a scan of the extracted files for `9A nn 05` finds the items below only where listed.

| Item | What | Price | Message grant (0x9A) | Other source |
| --- | --- | --- | --- | --- |
| 0x502 | buster part | 960 | none (one byte match in a movie file, not a script) | shop purchase (`func_800572C8` sets 0x500 + item) or a chest |
| 0x505 | buster part | 340 | none | shop or chest |
| 0x514 | buster part (third-slot set) | 9840 | `SUPPORT.BIN` (the support car's scripts: Roll's development) | shop |
| 0x526 | third part slot | - | `SUPPORT.BIN` (with 0x514) | - |
| 0x523 | life gauge +16 (and a full charge) | 50 (rewritten by gauge) | none | shop only (`func_800572C8`, item 0x23) |
| 0x53A / 0x53B / 0x53C | damage cut n/4, n = flags owned | 950 / 3600 / 12000 | none | shop |

Chests: st00's chest record (`func_80106B10`) gives an item (byte +0xD = 0, byte +0xE the item, flag 0x400 + byte +0xC) or zenny (byte +0xD
negative: `(d & 0x7F) << 8 | e`); the spawn data of the chests before uptown is not decoded. The live card has 30 zenny, so every shop item
above but none of the useful ones is out of reach. **Cheapest earned candidate** at list price: 0x523 (50) + 0x53A (950) + 0x505 (340) +
0x502 (960) = 2,300 zenny, two slots, cut 1/4; untested on the boss (the measured losses are parts without life and cut, P22 above). Next:
decode the chests' spawn entries of stages 0, 3, 4, 5 and 12 and the shops' stock lists (`D_800BE2F8` is filled at run time: a gdb dump at
each shop), then route zenny or the chests.

## Continue after GAME OVER (m7-gotitle1)

The title object `D_80098AA8` (kind byte +0, step +1; `func_80013420` runs its kind's handler) was traced on the PC (gdb, every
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
# (config/pc_play_area3.press is route 2's --press-out); the gate flags 0x608/0x609 were read with gdb on the replay (pool slots of D_800BF118)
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
# config/pc_play_stage12.press); each press file replayed; the door lists of stages 3 and 12 (st03 D_80114B7C, 9 areas; st12 D_801081D4)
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
# (a `commands` block given with -ex waits for input), as game_run.py --program; three writes, st03 func_801007B4 -> func_8001E4C4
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
# `((int(*)(short*))func_8004920C)((short*)ADDR)` (the ground probe), writing JSON {x0, z0, w, h, step, hts: {y: rows}}.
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
# the actors from the dump: st06 D_8012BE88 (slots) or st05 D_80138038, kind = byte +2, f04 = byte +4, pos at +0x14.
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
# func_8004920C (the ground probe) at each grid point over the collision grid's rectangle (g_scratch 0x40..0x47), at probe heights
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

The chapter is a story selector, not a stage number. `func_8001D974`
(`src/main/game_80017618.c:3472`) increments **pending** chapter `D_800C1B63`
(`Game_work+0x53`). The current chapter `D_800C1B62` (`+0x52`) is copied from it by
`func_80015734` when a stage is installed. `func_80065AA8` restores both bytes
on load/Continue, and `func_80013420` zeroes both for New Game. A milestone
must observe both bytes around a transition rather than demand that the current
byte change on the same frame as the call. The table below is a code trace of all
11 game callers (13 call sites), not an input-completed playthrough. Scene and flag
numbers are hexadecimal; stage numbers are decimal, with the overlay ID in parentheses.
A caller's chapter assignment comes from its stage's chapter controller and scene
chain, rather than a chapter argument to the increment function (there is none).

| Chapter | Stage / scene and event | Every caller / flag or completion condition |
| --- | --- | --- |
| 0 → 1 | City Hall, 6 (`st06`), scene `13`, attack aftermath | `text_80105D20.c`, `func_80105D20`: its three alternative finish arms (states 11, 15, 16), lines 182/268/307, set `2C`, clear `7E0`, then increment. These are three sites for one story step. |
| 1 → 2 | City Hall, 6, scene `1A`, license scene | `text_80106618.c`, `func_801068BC:176`: state 10 grants `52B`; state 11 resets the player, calls `func_8001E3F0(16)` and increments. |
| 2 → 3 | Forest, 3 (`st03`), north-end scene `1F` | `text.c`, `func_80104778:2311`, finish handler in `D_801166B4[2]` of scene dispatcher `func_8010489C`. `text_8010B444.c`, `func_8010B7DC` starts `1F` past z=-20819; the finish restores the saved pose near `(-2834,-1,-21129)` and increments. No additional scene flag is set by this caller. |
| 3 → 4 | Cardon, 14 (`st0e`), scene `19`, yellow refractor reward | `text.c`, `func_80100870:310`, finish handler of `func_80100564` / `D_8010FF44[2]`: grants `528`, calls `func_8001E3F0(D)`, increments. Chapter-3 controller `func_80100370` waits for `1E` before starting `19`. |
| 4 → 5 | Workshop, 13 (`st0d`), scene `20`, boat repair | `text.c`, `func_80101034:597`, finish handler of `func_80100DB4` / `D_8010C840[2]`: waits for transition phase `D_800C356C==2`, increments. The repair interaction is gated by `1E`; see Lake routes below. |
| 5 → 6 | Lake boat, 11 (`st0b`), scene `21` finish | `text_80101270.c`, `func_80101524:257`, finish handler of `func_80100808` / `D_80119D08[2]`: sends the player to stage 11 / area 2, clears player `f76` and `Game_work+83`, increments. Chapter-5 area-2 controller `func_801005EC` selects `21` on `1B`; later encounter selection uses `1C`/`1F` and scene `26`. This call alone is not proof of winning that later boat encounter. |
| 6 → 7 | Flutter takeoff, 24 (`st18`) / area 0, scene `30` | **Main** `game_envelope.c`, `func_80068DAC:688`: at scene finish sets `55`, selects `2EB` (clearing the other `2E0..2EA` flags), increments and transfers to stage 27 (`st1b`) / area 6 at `(-64,-1,192)`, yaw 2048. Chapter-6 row of st18's `D_801020E8` starts scene `30`. This is the chapter-6 goal. |
| 7 → 8 | Air battle, 23 (`st17`), scene `37` finish | `text_80119474.c`, `func_8011A574:850`, finish handler of `func_8011A710` / `D_80122A7C[2]`: sets `2A`, increments, transfers to stage 27 / area 8 at `(112,-1,216)`, yaw 3072. Area-3 controller `func_80100778` chains scenes `34→35→36→37` using `605/606/607`. |
| 8 → 9 | Main Gate, 26 (`st1a`), terminal progression | `text.c`, `func_801009E0:127`: current chapter must be 8; live terminal flag `56` causes the one-shot increment. No numbered scene starts in this caller. |
| 9 → 10 | Main Gate underground 3, 29 (`st1d`), final key interaction | `text_80112BB0.c`, `func_80112D3C:110`: counts inventory `537/538/539` (`D_801155AC`, three **u32** entries); all three set `2B` and increment. Area enable flags `66/67/68` are a separate table. These are not Clozer's `534/535/536`. |
| 10 → 11 | Main Gate, 26, scene `45`, final boss finish → ending | `text_80105278.c`, `func_80105598:172`, finish handler of `func_80105200` / `D_80130514[2]`: increments and transfers to stage 27 / area 1. Chapter 11 drives the ending chain; see the Main Gate/ending segments below. |

**Clozer's place.** There is no call to `func_8001D974` in either `st0a` or `st13`.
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
handlers in `src/main/game_800485E4.c` (scratch decoder:
`build/pc/segroute17/route-roll.py`).
`D_8008D0D4[1D]` points to SUPPORT result byte `D_801DC2A8`.
`func_801D8448` returns that byte through `D_801DC210`; `Support_screen_state`
(`src/main/game_800155A4.c:549`) passes destination 2 to `func_80016434`, which
requests stage 24 / area 0. The input route below follows Lake reward →
return to Roll → takeoff scene `30`; the chapter-7 air battle is a separate
recording with a disclosed entry/loadout card. The Clozer
chapter-only card has neither `528` nor `529` (nor the natural prior-story flags),
so supplying them in a new card would be a separate survey device, not this route.

## Segments

These start from regenerated story cards, separately from the New Game route above. A partial segment does not establish
its sub-gate's completion, and a forged card does not establish the story leading to its starting state.

### Main Gate, stage 26 / chapter 8, and the ending, stage 30 / chapter 11 (m7-segroute4-r1)

| Segment | Start | Verified end | Redux | Blockers |
| --- | --- | --- | --- | --- |
| `config/pc_play_seg_maingate.press` (11 presses) | Fresh save, stage 26 (st1a), entry/area 2, chapter 8, `(0,-1,-3072,0)` | Pass 9560, stage 26 / area 15, `(0,-1,0)`, yaw 2048, HP 80; the arena boss's life bar (10240) is up | Same card and presses: `cross-check: SAME to pass 9560` (711 state lines, `rand_calls` included) | P-S4.1, P-S4.3 |
| `config/pc_play_seg_maingate_fight.press` (101 presses) | The same card; the first 11 presses are the segment above | Pass 10100, stage 26 / area 15, `(-1192,-1,-273)`, HP -48, main state 9 (the death, from pass 10036); boss life 10096 | Same card and presses: `cross-check: SAME to pass 10100` (801 state lines, the hits and the death included) | P-S4.1, P-S4.2 |
| `config/pc_play_seg_maingate_ending.press` (6 presses) | Fresh save, stage 30 (st1e), entry/area 0, chapter 11, the origin `(0,-1,0,0)` | Pass 24300, stage 1 (the title), window 0x14 | Same card and presses: `cross-check: SAME to pass 24300` (3,167 state lines) | P-S4.1 (the way here) |

**The Main Gate.** Area 2's controller (st1a `func_80100B70`) starts its scene descriptor only while flag `57` is clear, which
a fresh card gives; its scene object (st1a `func_80127AE4`) then waits for an event bit (the word `D_800C1C84[0]`, mask 0x20).
The route strafes to x 479, backs up the ramp to the wall at `(479,-193,-817)` and presses CIRCLE there (without the CIRCLE
nothing starts, by pass 9000); the scene walks the player to z 783, sets `57`, and the controller starts scene `44`, which
runs through areas 14 (pass 6554), 10 (7694) and 13 (7844) to the arena, area 15 (8594). No input is needed after pass 5544.
At about pass 9500 the boss's HUD life bar shows 10240 (C40 kind `13`). This is A7's live scene path (`docs/pc-ahead.md`
on lane3), now as a replayable press file.

**The fight.** `doorroute.Walker`'s KITE leg (run away on a circle when nearer than 1200, lock on and fire when farther),
live from pass 9500 on the same card, takes 144 of the boss's 10240 (to 10096) while the boss takes the player's 80 in three
hits: 32 at pass 9704, 0 at 9908, -48 at 10010; main state 9 (the death) from 10036. With no input after the segment above
the boss hits for 64 at 9590 and the player is at -96 by 9776. A forged New Game card has New Game's buster and life; the
fight is not won (P-S4.1). Area 15's controller (st1a `func_80100CD4`) waits for flag `58`, which the boss's own code sets at
the end of its death sequence (st1a `text_80117BCC.c`, actor f04 0x3F), then starts scene `45`; flag `6C` then leads to scene
`46`. None of that is reached.

**The ending.** A chapter-11 card at st1e (`D_8010440C[11]`) plays with no input after Continue: st1e's areas 3, 1 (5366),
2 (6968), 1, 5 (8438) and 3, with the staff credits on screen at pass 12000; stage 21 (st15, an epilogue scene) at 19034;
the title (stage 1) at 24128. This shows the ending runs on PC to the title; it does not establish the route to it.

| Problem | Size | Evidence and next work |
| --- | --- | --- |
| P-S4.1 — the Main Gate boss can't be won with a forged card's New Game equipment | Won on the forged loadout: phase 1 (m7-segroute6-r1), phase 2 (m7-segroute7-r1, P-S6.1) | **m7-segroute6-r1:** the saved equipment fields are named from the code (`docs/pc-ahead.md`, "Equipment fields"), `story_card.py --equipment maingate` forges a late-game loadout, and `config/pc_play_seg_maingate_win.press` wins the arena boss's first phase from it (below). The loadout is forged: a live route's equipment at the Main Gate is still unproved. Before: 144 of 10240 against the player's 80 in about 500 passes. A live route arrives with the buster parts, life and armour the game hands out on the way; `story_card.py` can't forge those (its `--player-byte` selectors are unnamed on purpose, `pc-ahead.md`). Next: name the saved equipment fields (`Save_image_build`'s Player_work copies, the item and equipment flags 0x500..0x57F of `func_8001DA8C`), add an evidenced equipment recipe to `story_card.py`, then a fight leg that wins, and on to flags `58`/`6C` and scenes `45`/`46`. No PC difference is involved (both backends play the segment and the lost fight alike, state line for line). |
| P-S4.2 — a death in a `jev_play` PC run never reaches GAME OVER | Fixed by m7-gotitle1 (on master, `4182e4c5c`) | `jev_pcrun.program_args` passes neither `--no-audio` nor `--audio-wav`, so the PC run has no sound sink and stays in main state 9 after a death (P2's "neither flag" case): the fight file's replay is still at state 9 at pass 11000 on PC, while `game_run.py ... -- --no-audio` with the same presses reaches state 9 step 6 at 10400 and leaves area 15 at 11432. Redux, with the same card and presses to pass 11000, clears the player record at 10496 (`replay --compare` against the `jev_play` PC log: `DIFFERENT, first at pass 10496`, 86 of 951 lines). A PC run of the same presses with `--no-audio` and `--jev-log` matches Redux's log at all 951 state lines (stage, window, position, yaw, HP, game mode, mode, message, stun, `rand_calls`). Fix: pass `--no-audio` in headless `jev_pcrun` runs (when no WAV is asked), and check that the existing same-backend replays still match. A harness gap, not a game difference. |
| P-S4.3 — the Main Gate's front half and its key doors are not routed | Part of A7's key task (M) | The segment starts in area 2 from a forged card. The real way there passes the doors with flags 0x8001..0x8003 (area 0 to 5, area 3 to 1, area 1 to 2; lock slots 1-3, set up from the chapter and story flags at entry), which the three sub-gates' keys open; key acquisition is unproved (A7). Next: after the keys, a route from area 0 (the entry from Kattelox, st09) through those doors to area 2. m7-segroute9-r1: an area-0 survey card (chapter 10, no keys) walks from st09's door to a shut object at z 4303 in the south passage (not a door-list entry; CIRCLE shows a message); flags 0x7E1..0x7E3 are clear and st1a writes none ("On to the ending, and the front half begun", below). m7-segroute12-r1: the shut object is a shutter (st1a kind 0x36, sub 4; spawn entry +0x3C of area 0) that opens when scene flag 0x56 is set or when area 0's kind-0x19 sequence (`func_8012B97C`, started by a type-0x53 map trigger) ends; that sequence needs flag 0x56 after message 1, which no code sets with a constant; that message 1's text sets it is a hypothesis, the writer and its condition are open. 0x7E1..0x7E3 play no part. Next: the 0x53 trigger's tile, then a live walk ("P-S12 low-RAM class sweep, and the front half's shutter", below). m7-segroute14-r1: the 0x53 trigger is a terminal at the far south of area 0, behind the shutter; message 1 is its menu, and its 2nd choice plus the question's 1st choice run a text command that sets flag 0x56 (a live run does it, then walks through the open shutter). The south half is reached first from st12's door 1 (area 9, then 8, 7, 6, 5 and area 5's door 0, 0x8001), which the lock flags (clear) let through: `config/pc_play_seg_maingate_front.press`. From st09's door with 0x56 the route reaches area 3 (`..._front2.press`); area 3 to area 2 is not walked (the player dies in area 3). ("Main Gate, the front half by inputs", below.) m7-segroute15-r1: area 3 to the arena join walked by inputs from a card forged with full life and the three key flags 0x537..0x539 (`..._front3.press`, Redux checked): area 3's two kind-0x43 turrets were the death (beam bursts kill them), area 1's key shutters open with the keys' text questions (flags 0x5A..0x5C), then its scene, guard and door 0x8002, area 2's doors and flyers, the intro to area 15. Still open: how the keys are won (A7; st1d's `func_80112D3C` counts them and raises the pending chapter to 10), and one route with no forged step. ("Main Gate, area 3 to the arena join", below.) m7-segroute18-r1: the keys are won by inputs, one chest in each of st1d's key rooms 3..5 (flags 0x537..0x539), on a chain of live states from `_front2`'s end, and the third raises the pending chapter 9 to 10 live; the streets before the key rooms, the city walks and the return to the Main Gate are still forged positions ("Main Gate underground, the three keys and chapter 10 live", below). m7-segroute20-r1: chapter 8's start to the terminal by inputs in one file (`config/pc_play_seg_ch8_terminal.press`): the city to st04, st05, st19, st12 and area 9, then segroute14's route, 0x56 live, pending chapter 9; one forged card at chapter 8's start point (with the maingate loadout, which the Main Gate part needs as walked). The streets: what opens them is stated (both pools empty), not walked ("Chapter 8, the city to the Main Gate terminal by inputs", below). m7-segroute22-r1: sub-city 1's street: its four 0x57 records killed by inputs with the special weapon (`config/pc_play_seg_subcity_street1.press`, aimed TRIANGLE held); its three roof records 0x0E (and their 0x02 parts) are not hit from the ground, so its pool never empties and the key-room door stays shut; streets 1 and 2 not tried. The special weapon is the deciding item there; what earns it in the real game is not traced ("Sub-city 1's street", below). m7-segroute25-r1: the roof records take damage from any attack word with bit 0x08000000 (the buster's and the beam's both carry it), so reaching them is geometry: a hit sphere 69 above the roof, and the aim pitch of the R2 aim state (manual by the d-pad, or pulled to a lock target); one roof record (A, (2560, 2560)) leaves the pool under a held R2+TRIANGLE from (-275, 2550), the other two were not hit; no street cleared, no route file ("Sub-city 1's roof records", below). m7-segroute28-r1: sub-city 1's street cleared by inputs: all three roofs and their parts down, the key-room door open (0x66) and area 3 reached (`config/pc_play_seg_subcity_roofs1.press`); streets 2 and 3 not tried ("Sub-city 1's roofs cleared", below). m7-segroute32-r1: street 2 cleared by inputs, area 4 (key room 2) reached (`config/pc_play_seg_subcity_street2.press`); chained cards for streets 2 and 3 in the release check; street 3 open: its train and cars take no damage from what was tried ("Sub-city 1's street 2, and street 3 tried", below). m7-segroute35-r1: street 3's armour is the game's (Redux has the same armour bytes and no damage from the same card and presses). The rear car opens when the train stops, and the train stops only while fewer than 7 records of kinds 0x37 and 0x03 are alive. The buster damages the open rear car from about 730 behind it. Street 3 is not cleared ("Street 3: the armour is the game's, and what opens it", below). m7-segroute37-r1: street 3 cleared by inputs (`config/pc_play_seg_subcity_street3.press`, release entry `seg_street3`): the rear car, the front car and the train killed with the buster in their open windows, then the last small records, so both pools empty and flags 0x68/0x618 set at pass 10830; the east door and key room 3 are not walked ("Street 3 cleared by inputs", below). m7-segroute38-r1: the east door (opened by the empty pools, CIRCLE at its inner pair), key room 3, and the three keys in one chain (key rooms 1 and 2's chests before the street cards' saves): 0x2B and the pending chapter 9 -> 10 live, then out by street 3's north door to stage 8 area 0 (release entries `seg_key3room`, `seg_street3_out`; "Key room 3, the three keys live, and out to stage 8", below). m7-segroute41-r1: chapter 10's 10 -> 11 needs the Main Gate win (st1a `func_80105598`; the table in "Chapter 10 -> 11", below); from stage 8 by inputs through Downtown into the ruins (st09 areas 2, 0 and 1, `config/pc_play_seg_stage8_ruins.press`); st09 area 1's door 5 to the Main Gate is not reached. m7-segroute43-r1: door 5 is the Main Gate's way out (a corridor reached only from stage 26); stage 8 by inputs into the Main Gate by st12's door 1, areas 9 to 3 (area 3's turrets by the beam, no life lost), area 1's key shutters, to area 2 (`config/pc_play_seg_stage8_maingate.press`, release entry `seg_stage8_maingate`). The arena is not reached: the chain has 17 life at area 2, and the known win spends 88 in phase 1 ("Into the Main Gate by inputs", below). m7-segroute45: with two Life Gauges (max 128) and the Energy Canteen from st04's Junk Shop the chain reaches the arena and wins its first phase live, back to area 15 at HP 0 (`config/pc_play_seg_stage8_arena.press`, release entry `seg_stage8_arena`); the second phase's first hit then kills, so it still needs life left after phase 1 ("Life before the arena", below). m7-segroute47: area 2 by `_front3`'s presses (6 passes later) brings 56 to the arena, the canteen makes 96, both phases won live, chapter 11 (stage 27), Roll, the ending and the title by inputs in one file (`config/pc_play_seg_stage8_ending.press`, release entry `seg_stage8_ending`); the forged `_to_ending` and `_ending` entries are retired ("The arena's two phases won live", below). m7-segroute49-r1: from the terminal by inputs through the Main Gate's door 2, st09 area 3 (chapter 9 current) and st19's door 3 to area 1, whose chapter-9 handler sets 0x34 (scene 0x41), back to area 0 (`config/pc_play_seg_ch9_uptown.press`, release entry `seg_ch9_uptown`); sub-city 1's gate (in front of st19 door 6) opens with flag 0x52, which area 0's fight sets (a record of life 8128), and the chain arrives with 27 life and dies there ("Chapter 9 from the terminal", below). m7-segroute50-r1: the fight won by inputs with no life lost (the beam pitched up), 0x52 live, scene 0x42 skipped by START to st19 area 3 (`config/pc_play_seg_ch9_uptown_win.press`, release entry `seg_ch9_uptown_win`); then by inputs through st12, the Main Gate (its wall turrets' lines dodged), its door 2, st09 area 3 and st19's door 6 to sub-city 1's street at HP 7 (`config/pc_play_seg_ch9_subcity1.press`, release entry `seg_ch9_subcity1`); no card there yet, so `seg_street1_card` stays forged ("St19's fight won by inputs", below). |
| P-S4.4 — `config/pc_play_seg_maingate_front3.press` splits from Redux at pass 21441 | Open (m7-segroute15-r1; re-checked m7-segroute18-r1: still DIFFERENT, now first at 21444) | The same card and presses are the same on both sides to pass 21440; at 21441 the PC's game holds press 2227's LEFT (held 0x0090) and Redux's does not yet (0x0010), although both deliver the press at the top of 21440 (`since=755`); `rand_calls` stays equal. The press lands a pass early on the PC, most likely the pass-phase class of m7-inphase5/6, whose fix (`5785c71dd`) this tree does not have. Redux then ends in area 2, not at the join. Next: the re-record on the frozen tree and the same-card check again ("Main Gate, area 3 to the arena join", below). m7-segroute20-r1: the same class in `_ch8_terminal.press`, with `5785c71dd` on the tree: a press after a 6-pass gap moves the PC's player at pass 7987, Redux's at 7988 (first difference 8010); the cpu model is frozen, so it stays open ("Chapter 8, the city to the Main Gate terminal by inputs", below). m7-segroute35-r1: a possibly related case on street 3, where the presses go down on the same passes on both sides. The PC's buster hits on an 0x03 record land 2 passes before Redux's (first at 6264), and one lands that Redux never gets ("Street 3: the armour is the game's, and what opens it", below). m7-segroute37-r1: the street-3 route file splits at pass 6432 (yaw 1176 vs 1208, after two `R1,4` turn presses at 6420 and 6426); Redux then dies ("Street 3 cleared by inputs", below; dumps `build/pc/segroute37/rx2/` Redux, `pc2/` PC). m7-segroute38-r1: the same splits from the new street cards (6-pass samples from 4900): roofs1 at 5620, street 2 at 5434, street 3 at 6424 (yaw 1136 vs 1128), each before the new key-room legs (dumps `build/pc/segroute38/rx1..3/`, `pk1..3/`; "Key room 3, the three keys live", below). |

Regenerate the inputs locally (each `--save-card` name must be unused). Both backends play the **same** card; no card or RAM
data is tracked. The recipes were repeated under second names with the same SHA-256: Main Gate
`968e9d58687fd2f0a16e3d58823d13da4e0a629559d89fb5da207177f8308169`, ending
`dc6351a3ac12ca08603ebfe566846abeafd32bd7e5f5e41e723b3c1545f92344`.

```sh
S=build/pc/segroute4; mkdir -p $S
nice -n 19 .venv/bin/python tools/pc/game_run.py --press cd:9+400 START --press cd:9+700 CROSS --frames 8100 \
    --save-at pass:8000 0 --save-card seg4-maingate-base.mcd --save-stage 26 --save-entry 2 --save-pos=0,-1,-3072,0 \
    --timeout 120 --log $S/gen.log -- --no-audio --cd-timing cpu
.venv/bin/python tools/pc/story_card.py build/pc/cards/seg4-maingate-base.mcd $S/maingate.mcd --chapter 8
nice -n 19 .venv/bin/python tools/pc/game_run.py --press cd:9+400 START --press cd:9+700 CROSS --frames 8100 \
    --save-at pass:8000 0 --save-card seg4-ending-base.mcd --save-stage 30 --save-entry 0 --save-pos=0,-1,0,0 \
    --timeout 120 --log $S/gen-ending.log -- --no-audio --cd-timing cpu
.venv/bin/python tools/pc/story_card.py build/pc/cards/seg4-ending-base.mcd $S/ending.mcd --chapter 11
# each segment: NAME CARD END = maingate maingate 9560, maingate_fight maingate 10100, maingate_ending ending 24300
nice -n 19 .venv/bin/python tools/pc/jev_play.py replay config/pc_play_seg_$NAME.press --backend pc --card1 $S/$CARD.mcd \
    --cd-timing cpu --end-pass $END --from-pass 5300 --step 6 --out $S/cfg-$NAME
nice -n 19 .venv/bin/python tools/pc/jev_play.py replay config/pc_play_seg_$NAME.press --backend redux --card1 $S/$CARD.mcd \
    --redux ~/MML1/bin/pcsx-redux/pcsx-redux --compare $S/cfg-$NAME/probe.log --out $S/rx-$NAME --timeout 3000
```

The fight's presses come from a scratch driver (about 25 lines, not committed) that runs `doorroute.Walker` with the route
`[{"x":0,"z":0,"r":100000,"act":"KITE","near":1200,"turn":700,"n":2500}]` through `jev_pcrun.run_pc("live", ..., foe=True,
card1=CARD)` from pass 9500 after the segment's presses; the script was cut at the death. `--card1` in `jev_play.py` is lane3's
m7-segroute2 change (`314552c38`), cherry-picked. Ignored evidence is under `build/pc/segroute4/`: `cfg-*/`, `seg*-rx/`, `fight11k-*` (P-S4.2), `k1/`
(the live fight, with the boss's life on every state line), `pc2/` (no input after the segment), `k1-noaudio.log`, and the
ending's pictures `e*.png`.

### Main Gate, the arena-15 boss won from a forged loadout (m7-segroute6-r1)

| Segment | Start | Verified end | Redux | Blockers |
| --- | --- | --- | --- | --- |
| `config/pc_play_seg_maingate_win.press` (154 presses) | The Main Gate card above, forged again with `story_card.py --equipment maingate`; the first 11 presses are `pc_play_seg_maingate.press`'s | Pass 12560, stage 26 / area 15, HP 8, main state 3: the boss's first phase won (its life 0 at pass 10352), the scene after it (areas 2, 11, 2, 11) and back in the arena at 12536 | Same card and presses: `cross-check: SAME to pass 12560` (1,211 state lines) | P-S4.3, P-S6.1 |
| `config/pc_play_seg_maingate_phase2.press` (227 presses; a reproducer) | The same card; the first 154 presses are the file above | Before m7-segroute7, PC was killed by SIGSEGV at pass 12962-12968 (P-S6.2). Now PC and Redux: HP -16 at 13038, main state 9 at 13068 | Against PC with the P-S6.2 fix (109c39516): `cross-check: SAME to pass 13400` (1,351 state lines) | P-S6.1 and P-S6.2, both fixed |
| `config/pc_play_seg_maingate_phase2_win.press` (232 presses; m7-segroute7-r1) | The same card; the first 227 presses are the file above | Pass 22000, stage 27 (st1b) / area 1, main state 3, a black screen (the probe's `mode` reads 13: `D_800B5320`, Player_work +0x170, the armed special weapon's slot, shl_0d's beam, not a player mode): the boss's second phase won (its life 0 at pass 13004), flag `6C` (13082) and scene `46` (13083), the scenes through areas 13, 12, 15, 13, 12, 14, 15, 16, 2, 16, 2, and stage 27 at 21696, with no input after pass 12998 | Same card and presses: `cross-check: SAME to pass 22000` (2,784 state lines), and with no input `SAME to pass 24000` (1,834); Redux's picture at 21900 is black too | P-S7.1 |

**The loadout.** `docs/pc-ahead.md`, "Equipment fields", names the saved equipment from the code, and its recipe
`--equipment maingate` sets buster parts 0x502/0x505/0x514 in three slots (attack level 7: 90 a shot), the life item (96),
the damage cut 3 (the boss's 48-point hit becomes 12) and the special weapon of slot 13 (shl_0d's beam, 128 a hit at
level 3, energy 0x7FFF) armed. It is forged: nothing shows a live route arrives with it.

**Phase 1.** The buster alone loses: 90 a shot took the boss from 10240 to 9250 before the player's 96 ran out (pass about
10460). TRIANGLE fires the special weapon; held, the beam hits several times a pass while it points at the boss, but
`doorroute`'s KITE leg cannot aim it: R2 never locks on to this boss (`lock=0` throughout) and the HUD row's point
(`--jev-foe` `fx`/`fz`) stays still for long stretches, so turning towards it (KITE `aim`, L1/R1 turn in place by 40 a
press) misses. What wins is R2 + L1 + TRIANGLE held from pass 9500: the player turns on the spot and the beam sweeps round
through the boss, 10240 to 0 by pass 10352 while the boss takes the player from 96 to 8. A scene follows (flag `58` and scene `45` by the
code above; the flag was not read here): areas 2 (pass 11048), 11, 2, 11 and back to area 15 at 12536, where the boss's second phase starts with a life of 16384.

**Phase 2.** Standing still is fatal: one attack takes the player to exactly 0 from both 8 and 48 (after the Energy Canteen,
below) about 70 passes in; HP 0 is not yet a death, the next hit is. KITE with `near` 1200 and TRIANGLE held when far keeps the
player clear much longer: the boss's life is 4224 at pass 12968 with the player at HP 0, still in main state 3; then PC crashes
(P-S6.2). With the crash fixed (m7-segroute7) PC and Redux both play these presses to the same death (HP -16 at 13038); the
win is below ("Phase 2 won").


**The Energy Canteen** (not in the recipe). Shop item 0x24 (`func_800572C8`) sets the canteen count and its capacity
(Game_work +0x7C/+0x7D, saved at image +0x200/+0x201) to 3 and flag 0x524; a scratch card with that loaded 3/3, and the
START screen's Special Items, first entry, refilled 48 in the fight (`func_8005F3D0`: 16 a unit). It does not help against
phase 2's attack, so the recipe leaves it out.

**Phase 2 won, and on to stage 27 (m7-segroute7-r1).** With P-S6.2 fixed PC plays on past pass 12962, and the same KITE leg
(`near` 1200, `turn` 700, TRIANGLE held when far), run live again from pass 12968, takes the boss's life from 4224 to 1920 (12986),
384 (12998) and 0 (13004); the player stays at HP 0 throughout. With no input after pass 12998 (gdb on the replay, breakpoints on
`func_8001DA8C` and `func_8001DDE4`): flag `6C` at pass 13082 and scene `46` at 13083 (st1a `func_80100CD4`, case 2), then scenes
through areas 13, 12 and 15 (control at 14306; Kattelox at 14000, Data at 17000 on the dumped frames), 13, 12, 14, 15, 16, 2, 16
and 2, and stage 27 (st1b) area 1 at pass 21696 (main state 1, 2, then 3 at 21834). There the screen stays black (the probe's
`mode`, `D_800B5320` = Player_work `f170`, the armed special weapon slot 13, is not a player mode) to pass 40000 at least: no scene starts (no `func_8001DDE4` call), no CD request after 21826 (P-S7.1).
Area 15 has no doors (st1a's door table `D_8012E4CC`, areas 12-16 empty): the way out is the scenes. The player still has
HP 0 in stage 27; setting it to 80 with gdb at pass 21000 changes nothing there.

| Problem | Size | Evidence and next work |
| --- | --- | --- |
| P-S6.1 — the boss's second phase is not won | Fixed (m7-segroute7-r1) | The KITE leg of the phase-2 file, continued live from pass 12968 once P-S6.2 was fixed, takes the boss from 4224 to 0 by pass 13004 with the player still at HP 0 (`config/pc_play_seg_maingate_phase2_win.press`, below). The win is on the forged loadout (P-S4.1's caveat stands). Flag `6C` and scene `46` follow with no input, then the scenes to stage 27 (P-S7.1). |
| P-S6.2 — PC crash in st1a `func_8012A118` (`src/ovl/st1a/text_80127AE4.c:1338`) | Fixed (m7-segroute7-r1) | `u32 t` made `t * 16 + fx->f0D * 4` unsigned; with `f0D` = -128 (gdb: f03 3, so 48 - 512) the index 0xFFFFFE30 wrapped on the PS1 to 464 bytes before `D_80138E10` and read 4 GB past it on the 64-bit PC. Fix: `(s32)t * 16 + fx->f0D * 4` (PS1 MATCH, `make check` byte-identical; the overlay's data lives in `ps1ram`, so the PC now reads the same bytes). `config/pc_play_seg_maingate_phase2.press` plays to pass 13400 on PC and Redux: `cross-check: SAME to pass 13400` (1,351 state lines). The class is swept below ("P-S6.2 class sweep"): four more sites fixed, `tools/pc/signidx.py` reports the rest in `make pc-check`. |
| P-S7.1 — stage 27 (st1b) stops on a black screen after the Main Gate | Explained, and routed on (m7-segroute9-r1) | The forged card's chapter. The win's `func_80105598` raises the pending chapter by one (`func_8001D974`), so the chapter-8 card arrives in chapter 9, whose area-1 controller (`func_8010106C`) only spawns its 8 records and never fades the screen in; chapter 10's (`func_801011B8`) only spawns too. Chapter 11's (`func_80100B84`) starts scene `48`, and st1b's next scene (to stage 30) and st1e's ending are chapter 11's, so the win wants pending chapter 10. A chapter-10 card then hit a PC crash (SIGSEGV in `func_80101724`, scene `48`'s first step: actor slot 5, `f38`, is 0, the PS1 writes low RAM; fixed with `PS1_P_LOW`, MATCH). From there `config/pc_play_seg_maingate_to_ending.press` plays to the title (below, "On to the ending"). Where a live run gets chapter 10 is not traced (st1a's `func_801009E0` raises chapter 8 once flag `56` is set; one more step is needed). m7-segroute15-r1: the step is st1d's `func_80112D3C`, which raises the pending chapter 9 to 10 when all three key flags 0x537..0x539 are set ("Main Gate, area 3 to the arena join", below); not yet met live (the keys, A7). m7-segroute18-r1: met live: the three keys by inputs raise 9 to 10, and `_to_ending` from that state's Main Gate card reaches the title (only the return point to the Main Gate is forged; "Main Gate underground, the three keys and chapter 10 live", below). |
| P-S9.1 — stage 27's first walk press: PC and Redux differ by about 20 units | S (open; a PC difference, harmless to the route) | `config/pc_play_seg_maingate_to_ending.press` on the same card: SAME to pass 25980 (scene `48` included), then from 26010 (the walker's first press, UP+RIGHT at 26000) PC's x / z run about 20 units ahead of Redux's (-3508 vs -3528, 185 vs 153) until stage 30 at 27120; both talk to slot 0 at the same passes and reach stage 30 at 27120 and the title at 46290. Next: a gdb / Redux probe of the player's speed on the passes 26000-26010 (the first move after the scene's hand-over of control). |

Regenerate the card (the Main Gate card of the recipe above first), then replay. The forged card's SHA-256 is
`4b531bfb56a86b08225802567fbf1bdbb58ca9d4c872593e94be1b432cdef095`; it is never tracked.

```sh
S=build/pc/segroute6; mkdir -p $S
.venv/bin/python tools/pc/story_card.py build/pc/segroute4/maingate.mcd $S/maingate-eq.mcd --equipment maingate
# NAME END = maingate_win 12560, maingate_phase2 13400, maingate_phase2_win 22000
nice -n 19 .venv/bin/python tools/pc/jev_play.py replay config/pc_play_seg_$NAME.press --backend pc --card1 $S/maingate-eq.mcd \
    --cd-timing cpu --end-pass $END --from-pass 5300 --step 6 --out $S/cfg-$NAME
nice -n 19 .venv/bin/python tools/pc/jev_play.py replay config/pc_play_seg_$NAME.press --backend redux --card1 $S/maingate-eq.mcd \
    --redux ~/MML1/bin/pcsx-redux/pcsx-redux --compare $S/cfg-$NAME/probe.log --out $S/rx-$NAME --timeout 3000
```

Both files' presses after the first 11 come from scratch live drivers (not committed) through `jev_pcrun.run_pc("live", ...,
foe=True, card1=CARD)`: one sending R2 + L1 + TRIANGLE every 6 passes (phase 1), one running `doorroute.Walker` with the route
in the phase-2 file's header. Ignored evidence is under `build/pc/segroute6/`: `f1/`..`f3/` (the lost buster and aimed-beam
fights), `btn-*/` (one button each), `sweep1/` (the win), `ph2/`, `can*/`, `pic-*/` (the START screen), `p2-1200/`, `rep-p2fix/`
(the local fix), `rx-*/`.

The phase-2 win file's presses after the first 227 come from the same scratch driver (the KITE route above, live from pass 12968;
the walker re-pressed 12968, kept once). m7-segroute7's ignored evidence is under `build/pc/segroute7/`: `k2a/` (the live leg),
`w2a/` (a walker WAIT leg after it), `cfg-*/`, `final-*/` (the three files on the final tree), `rx-*/` (`rx-s27shot/`
holds Redux's black display area), `s27/` (the stage-27 button sweep), `gdb/`, `st1a-doors.json`, `st1b-doors*.json`, `p*.png` (dumped
frames).

#### P-S6.2 class sweep (m7-segroute7-r1)

The class: an unsigned (u32) index or offset term combined with a signed narrow value, so that a negative result wraps on 32 bits
(harmless on the PS1: it lands just before the table) and lands 4 GB away on the PC. A `u16` term is not in it (it promotes to
`int`). Found with host gcc `-Wsign-conversion` over every PC-built file (now `tools/pc/signidx.py`, printed by `make pc-check`),
a scan for `u32` locals assigned a signed value and then used as an index, and a grep for explicit `(u32)` casts inside `[]`
(gcc does not warn about a cast; `grep -rn --include=*.c '\[[^]]*(u32)' src`, `src/pc/` left out: 15 sites, each in its own row
below since the segroute7 review, 10 after its fixes).

| Site | Negative in play? | Verdict | Evidence |
| --- | --- | --- | --- |
| st1a `func_8012A118` (`t * 16 + f0D * 4`, `u32 t`) | Yes: f0D -128 at pass 12962 | Fixed: `(s32)t` | P-S6.2 above |
| st11 `func_80107364`, st0c `func_80108EA0` (`(u32)idx << 1`, idx = (0xF0 - (count & 0xFF)) % 6) | Can't be ruled out: a count byte above 0xF0 (a spawner's seed, or 0 stepped once more) makes idx -1..-5 | Fixed: `idx * 2` (the form of the 7 other copies; MATCH) | the copies st05/st0a/st0b/st10/st17/st1a/st1d use `s32 idx` and `idx * 2` |
| st19 `func_80109D78` (`u32 idx = (0xF0 - count) % 6`, then `idx * 2`) | Same as above (computed in `int`, held in a `u32`) | Fixed: `s32 idx` (MATCH) | as above |
| st08 `func_801018CC` (`(u32)D_800C1C30 * 8`) | Unknown: Game_work +0x120 has no named C writer | Fixed: `D_800C1C30 * 8` (MATCH) | its other uses are `== 3`, `+ 9`, `+ 0x2D` |
| st1a `func_8012A374` (`u32 t`, kept for matching) | t is never an index: `t = state += step; if (t <= 0x80) a = 0x80 - t;` | Safe | the same arithmetic on both machines |
| main `game_80037534.c:1155` (`(D_80097D6C + n) & 7`) | Masked to 0..7 | Safe | |
| st19 `text.c:3037` (`work->direction * 4 + 2 + ...`) | `direction` is a `u8` | Safe | |
| main `game_8002C794.c:55/92/129`, `nearobj_table.c:14/61` (`u32 n` = a count) | Counts set to 0 and increased; the three `game_8002C794.c` functions test the count `< 0x40` unsigned before the index | Safe | `D_800987D8`, `D_800988E0` writers |
| main `Map_cell_tile`, `func_80048D08` (`u32 cell_z`, `dz` from a signed difference) | Yes, but an unsigned bounds test (`< width/height`) rejects it before the index | Safe | `game_800485E4.c:308`, `:337` |
| main `game_800485E4.c:9781/9782` | The index is `(s32)(w * y + x) >> 3` | Safe | |
| sup `text.c:745` (`D_801DC268 += ...`) | Wrapped to 0..12 by two `(s32)` tests before the index | Safe | |
| main `func_800375D4`/`func_80037604`/`func_80037634`/`func_80037664` (`(u32)slot_no << 3`, pointer arithmetic inside the outer `[]`) | Not proven: an asm scan of every `jal` finds a constant 1..0xD at all other call sites, but `func_8005DAEC` and `func_8005ED9C` pass the signed byte `D_800B5322`/`f172`, `func_80062118` its caller's byte, and `func_80042770`/`func_80042F78` a loop row | Fixed (segroute7 review): `(s32)((u32)slot_no << 3)`, a defined shift that stays a signed offset (4 MATCH) | the same bytes as the PS1 for any slot |
| main `func_8002DC84` (`[(u32)pair * 2 + 1]`) | Not traced: constants 2..6 at most C callers, a table byte in st1b, asm callers not scanned | Fixed (segroute7 review): `[pair * 2 + 1]` (MATCH) | as above |
| st05 `text.c:249/250` (`(u32)(f10 - 1) << 1`) | No: inside `if ((u32)(ctl->f10 - 3) < 3)`, so f10 - 1 is 2..4 | Safe | the guard at `text.c:245` |
| st19 `text.c:3037` (`((u32)hit & 0x10) >> 4`) | No: 0..1 | Safe | mask |
| st05 `text_80113E6C.c:1474` (`(u32)(... & 0xFFF) >> 0xA`) | No: 0..3 | Safe | mask |
| main `game_800203A8.c:695` (`(((u32)tile << 1) & 0xF8) >> 2`) | No: 0..62 | Safe | mask |
| st17 `text_8010C36C.c:3977`, st0a `text_80108794.c:606/630`, st0b `text_8010A110.c:638/663` (`(s32)((u32)x << K) >> S`) | The index itself is `s32` (the cast is only the sign-extension idiom) | Safe: a signed index reads the same bytes on both | not the class |

`tools/pc/signidx.py` prints 12 sites today, all in the safe rows above. Not seen by it (size M, about 300-400 lines: a type pass
over the preprocessed unit with m2c's pycparser, as `pc_check.py`'s extern-ptr rule does, to find a real pointer plus a `u32`
operand that holds a converted signed value): pointer arithmetic outside `[]` and explicit `(u32)` casts. The gcc tree dump
(`-fdump-tree-original`) does not tell a zero-extended `u32` from a sign-extended `int` (`(long unsigned int) i` for both).

### Main Gate, on to the ending, and the front half begun (m7-segroute9-r1)

| Segment | Start | Verified end | Redux | Blockers |
| --- | --- | --- | --- | --- |
| `config/pc_play_seg_maingate_to_ending.press` (250 presses) | The Main Gate card forged with `--chapter 10 --equipment maingate` (recipe below); the first 232 presses are `pc_play_seg_maingate_phase2_win.press`'s | Pass 46500, stage 1 (the title), window 0x14: stage 27 (st1b) area 1 at 21696 (chapter 11), scene `48`, the player free at (-3648, -135) by 26000; slot 0's (Roll's) question, first choice (flag `4E`), scene `49`; stage 30 (st1e) at 27120, areas 3, 1, 2, 1, 5, 3; stage 21 (the epilogue) at 41190; the title at 46290 | Same card and presses, end pass 46500: the same end (stage 1, window 0x14), stage 30 at 27120 and the title at 46290 on both; `cross-check: DIFFERENT, first at pass 26010 (same to pass 25980): x PC -3508 vs Redux -3528, z PC 185 vs Redux 153`, 37 of 831 state lines, all of them x / z in stage 27 between passes 26010 and 27090 (the walk's first press moves the player about 20 units farther on PC, P-S9.1; not traced). Every other field agrees | P-S4.3 (the front half), and the forged chapter and loadout |

**Stage 27 in chapter 11.** The win's `func_80105598` sends the player to stage 27, area 1, at (0, 0, 0) and raises the pending
chapter (`func_8001D974`). Chapter 11's area-1 controller (`func_80100B84`) starts scene `48` while flag `4D` is clear; its script
(`func_80101CB0`, the handlers at `D_8010DD68`) puts the player at (-3648, -1, -135). The script's first step
(`func_80101724`, `f10` 0) clears bit 1 of the byte at actor slot 5 (`D_800C4C6C[5]`, the Scene_work word `f38`), which no actor
of the scene fills (the seven spawn records of `D_8010DCF0` take slots 0-4 and 6): the PS1 writes low RAM, and the PC, which
followed NULL, crashed at pass 21889 until the `PS1_P_LOW` fix. After the scene the controller spawns `D_8010D940` (9 records: slot 0,
kind 6, at (-3339, 614), which by the pictures is Roll, three more people, and kinds 0x62, 0x4E and 0x0A) and waits for flag `4E` with bit 0x08000000 of `D_80098A58` clear (scene
`49`). Talking to slot 0 (CIRCLE, facing it about 160 units away) asks a question; its first choice gives `4E`, its second
leaves the game in stage 27 (the walker's default, sel 1, did; three other talks set nothing). Scene `49`'s script
(`text_801022D4.c`) sends the player to stage 30, area 0, at the origin: the start the ending file's forged card uses. From
there the ending plays with no input, as `config/pc_play_seg_maingate_ending.press` showed, to the title.

**The front half (P-S4.3), begun.** A card forged at stage 26, area 0, at st09's door point (-5120, -1, 2304, 3072),
chapter 10 and `--equipment maingate` (no keys: what the keys are is not known, A7). Area 0's map (the tile table at scratchpad
0x48, 24 x 30 cells of 512 from cell (44, 51), dumped with gdb) has the entry room in rows 13-18 (z 0..3071), open to the south
only through columns 15-17 (x -2560..-1024); row 22 then runs west to door 0 (0x8001, (-3840, 4864)). The flags 0x7E1..0x7E3
are clear on this card, and st1a sets none of them (no `func_8001E460` / `func_8001E4C4` call in the overlay). In that south
passage something solid that is not a door-list entry stands at z 4303 across x -2015..-1057; CIRCLE facing it (pass 5558)
shows a message with no question, and it stays shut. Enemies there hit the player (80 to 44 by pass 6320). Next: identify the
object at (-1400, about 4350) in area 0's spawn list (`D_8012E0E0[0]`, `func_8002EA50`) and the flags its code tests: those are
most likely the keys.

The to-ending file's presses after the first 232 come from a scratch driver (not committed) that runs `doorroute.Walker` with
the route in the file's header through `jev_pcrun.run_pc("live", ..., foe=True, card1=CARD, cd_timing="cpu")` from pass 26000.

```sh
S=build/pc/segroute9; mkdir -p $S
.venv/bin/python tools/pc/story_card.py build/pc/segroute4/maingate.mcd $S/maingate-ch10.mcd --chapter 10 --equipment maingate
nice -n 19 .venv/bin/python tools/pc/jev_play.py replay config/pc_play_seg_maingate_to_ending.press --backend pc \
    --card1 $S/maingate-ch10.mcd --cd-timing cpu --end-pass 46500 --from-pass 21600 --step 30 --out $S/cfg-to_ending
nice -n 19 .venv/bin/python tools/pc/jev_play.py replay config/pc_play_seg_maingate_to_ending.press --backend redux \
    --card1 $S/maingate-ch10.mcd --redux ~/MML1/bin/pcsx-redux/pcsx-redux --compare $S/cfg-to_ending/probe.log \
    --end-pass 46500 --from-pass 21600 --step 30 --out $S/rx-to_ending --timeout 3600
# the front-half survey card (P-S4.3)
nice -n 19 .venv/bin/python tools/pc/game_run.py --press cd:9+400 START --press cd:9+700 CROSS --frames 8100 \
    --save-at pass:8000 0 --save-card seg9-front-base.mcd --save-stage 26 --save-entry 0 --save-pos=-5120,-1,2304,3072 \
    --timeout 120 --log $S/gen-front.log -- --no-audio --cd-timing cpu
.venv/bin/python tools/pc/story_card.py build/pc/cards/seg9-front-base.mcd $S/front-ch10.mcd --chapter 10 --equipment maingate
```

Card SHA-256 (never tracked): `maingate-ch10.mcd` `a562bcdb1ccd5f628f2d034d5a6b50ef9bbaee432ae910659b0e23dcb5413165`,
`front-ch10.mcd` `1257a5992677b11653fa73a855496aea9ea786a8177a5234d472413813f603a4`. Ignored evidence under
`build/pc/segroute9/`: `g1/`..`g6/` and `g*.gdb.out` (gdb probes of stage 27), `ch10-a/` (the crash), `ch10-b/`, `live1/` (the
four talks, second choice), `live2/` (Roll, first choice), `end-a/`, `cfg-to_ending/`, `rx-to_ending/`, `rx-ch10/`, `final-*/`,
`map0/` (area 0's tile grid), `front1/`..`front4/` (the front-half walks and pictures).

### P-S12 low-RAM class sweep, and the front half's shutter (m7-segroute12-r1)

The class: an address read from game data (an actor slot of Scene_work `D_800C4C6C[]`, a table word, a record's link
field) followed with `PS1_P` and no test for 0, where the PS1 code follows a 0 too. On the PS1, 0 is KUSEG low RAM (the
same physical RAM as 0x80000000), so the read or write lands at the bottom of RAM and play goes on; on the PC `PS1_P(T, 0)`
is NULL and the game stops (st1b `func_80101724`, actor slot 5, segroute9; main `Actor_anim_select`, lane3's segroute3).
The fix for a site that can be 0 in play is `PS1_P_LOW` (or `PS1_LOW_IF_NULL` on a pointer already converted): the PS1
bytes do not change (plain casts there). Found with `tools/pc/nullslot.py` (printed by `make pc-check`, report only): of
6,189 `PS1_P` follows with no test for 0 in their function, it lists the 165 whose source (a field keyed by its record type,
a named table or global) some other function does test for 0, the code's own sign that the slot can be empty. Scene slots
were checked by a scratch pass (not committed: it reads the split data) that pairs each overlay's scene scripts (8-byte
records: step, frames, handler) with the slots their starters and handlers spawn (0x14-byte spawn records, byte 0 = the
slot, through `func_8001EAE8` / `func_8001DF10` / `func_8001DFEC` / `func_8001E968`).

| Site | 0 in play? | Verdict | Evidence |
| --- | --- | --- | --- |
| Scene slot follows (`<StgRec*>->f24..f60` in scene handlers: 41 of the 42 `f34` report sites, 985 slot follows in 46 scripts with `--all`) | Has a matching spawn: 927 follows whose slot the scene's own starter or handlers spawn; the other 58 (9 scripts: st06 `D_801238A4`/`D_801239C0`, st07 `D_80106CF4`, st0a `D_80115470`/`D_801158BC`, st0d `D_8010CEEC`, st17 `D_80121F08`/`D_80122628`) read slots an earlier phase of the same overlay spawns; no follow reads a slot its overlay never spawns. `func_8001EAE8` returns 0 when its pool is full and `D_800C4C6C[a]` is written only after a successful allocation (`game_8001DDE4.c:433`, 497). m7-lowram2: on routes R1-R4 (below) no scene spawn's allocation fails: the only failed allocations of the pools `func_8001E968` uses are st05 `func_80111CEC`'s companion (new row) and st09 `func_80117E6C`'s spawn list (new row), neither a scene spawn | **Safe (measured: R1-R4, st02-st06, st09, st0f, st07 in part; every allocation logged at its call, none from a scene spawn fails)**; the overlays the routes do not play stay open (sized below) | the scratch pass (it finds st1b `D_8010DD68`'s slot 5, the stop fixed in segroute9, so it sees the class); the allocation logs of R1-R4 |
| st06 `func_80105D20` case 15 (`func_80031824(PS1_P(u8, rec->f34))`) | The follows of `f34`/`f38`/`f30` (`text_80105D20.c:265-267`) come before the respawns from `D_80123F4C` (lines 268-269); slots 4 and 5 are spawned earlier at lines 178 and 294. m7-lowram2: on R2's City Hall and Mayor legs (st06 from pass 72325 to 81558, its first and last allocations) the handler is never entered (a gdb log of its entry in any state), and no st06 allocation fails (peaks: 16-slot pool 12 of 16, child pool 3 of 32, 0x50-byte pool 3 of 32, `func_800316BC` 0 of 16). m7-cardframe4: the handler is Scene_work's mode 19 (`D_80089024[19]` = 0x80105D20, run by `func_8001D990` while that mode is set; its flag 0x393 is cleared when the transition ends); no C caller starts mode 19 by a constant, so its scene comes from data. On lane6's 1.0 routes re-recorded after the cpu freeze (pcplay14, lane6 `b26544bfb`: `config/pc_play_flutter2.press`, which holds the cityhall and mayor routes as its prefix, New Game to pass 87950, `--cd-timing cpu`, on swfix `4391e9103`; it reaches the documented end, stage 3 at (6274, -1, 20746) hp 30), st06 runs from about pass 69100 to 79150 (50-pass state samples; its allocations 69250-78655: City Hall, the Mayor, out through stage 15 and back) and the handler is never entered (the same gdb entry log); the st06 peaks are the same as R2's (12 of 16, 3 of 32, 3 of 32, 0 of 16; no pool full) | **Not reached on the 1.0 route (measured: R2, and lane6's pcplay14 cityhall/mayor/flutter2 routes)**; mode 19's scene is not identified, so it stays open off the route (sized below) | the handler's control flow; R2's and the pcplay14 route's entry and allocation logs |
| st05 scene scripts `D_8012E740`/`D_8012E790` (slots 0/1) | Starter `func_80101330` copies `D_80138088`/`D_8013808C`, written by the actors' inits (`text_8011A194.c:2622`, `text_80116F7C.c:832`) after their own allocations. m7-lowram2: on R2 the starter runs once (pass 84259) with both words nonzero (`D_80138088` = `0x800C3580`, a record of the 4-record pool; `D_8013808C` = a record of the 16-slot pool); no st05 allocation fails on R2 | **Safe (measured: R2, the starter's one run)** | a watch of both words at the starter's entry |
| st03/st05 `StgTail348.u38.link` (44 sites: st03 `func_80105694`, `func_80106508`, `func_80106950`, `func_80106BBC`, `func_80106E54`; st05 `func_80108324`, `func_80109198`, `func_801095E0`, `func_8010984C`, `func_80109AE4`) | Only when the 32-slot child pool of `func_80031518` (`D_8009CF88`, mask `D_800987CC`) is full at the record's init: the link is then 0, and the later follows test `f0C`, not the link (`st03 text_801048E0.c:536-537`). m7-lowram2, the in-use count read at **every** `func_80031518` call (not sampled): st03 peaks at 4 of 32 (R2, 23 calls) and 1 (R1, 16 calls); st05 at 7 (R2, 8 calls) and 14 (R3 on Redux 529 calls, on the PC 458; R4 on Redux 635; the uptown attack's fight); never full. (segroute12's Main Gate watch: 6 of 32 in stage 26) | **Safe (measured: R1-R4, the pool never above 14 of 32)**; no fix | the allocation logs |
| st05 `D_80138094`, the companion from `func_80031518` (`func_80113100` case 3, `text_80111F80.c:911`) | 0 only when the child pool was full at `Stg_init_actor_companion` (`text_80111F80.c:1269`). m7-lowram2: that pool is never full on R1-R4 (row above), and a watch at `func_80113100`'s entry in state 3 reads `D_80138094` = `0x8009CF88` (slot 0 of the pool) at every hit: 174 on Redux (R3), 325 (R4) and 39 on the PC (R3) | **Safe (measured: R3, R4)**; no fix | the allocation logs; the state-3 watch |
| st05 `func_80112444`, `func_801145D0` (the same companion) | Only if `f0F & 0x40` is set without the companion (`text_80111F80.c:599`, `text_80113E6C.c:604`): the allocation it depends on never fails on R1-R4 | **Safe (measured: as above)**; no fix | as above |
| st05 companion link of the 0x3C0-byte objects, sub-record +0x44 (the word at +0x36C; `func_80112444` 10 lines, `func_80112B58` 6, `func_801132AC` 7, `text_80111F80.c`) | **Yes, seen 0**: `func_80111CEC` takes the companion from the 16-slot pool (`func_80031418`, mask `D_800987E8`) and stores the result untested; on R3 the pool is full at pass 7345 (Redux: the call at ra `0x80111EB8`; the PC: the same pass and caller), and on R4 Redux shows the third object of that group (`0x800A21C8`) stepping with link 0 from pass 7346 to past 8344, a second group of three made with link 0 at 8731. Its per-frame step (`func_80111898`) and mode 2 (`func_80112230`) already read the link with `PS1_P_LOW`; sub-state 6 (`func_80112B58`, entered through the hit hand-over) and sub-states 2 and 8 follow it untested | **Fixed (m7-lowram2):** `PS1_P_LOW` at the 23 lines, PS1 bytes unchanged; test `st05_companion_low_link` (sub-state 8 state 2, sub-state 6 phases 2 and 3, low RAM byte 0xD 0 and 1; a hand mutant segfaults) | the allocation logs of R3 (Redux and PC); a Redux watch of the link at the four handlers' entries (R4: only `func_80111898` met it at 0) |
| st09 `func_80117E6C` (the spawn-list walker) and the 64-record effect pool (`func_80031618`: st00 `func_80118648`, `func_80116BB8`, st02 `func_80105724`, st03 `func_801107FC`, `func_8010FB74`) | The 16-slot pool is full at one st09 call (R1 pass 41916, R2 41670); the 64-record pool fills often in st00, st02 and st03 | **Safe**: every one of these callers tests the result (the object or effect is not made) and nothing stores the 0 for a later follow | the allocation logs; the callers' tests |
| st05 `func_8010A21C`, st03 `func_8010758C` (`obj = PS1_P(StgRec, D_80138094)`) | No: the companion's own state handlers, run only on the allocated record | Safe | kind 0xD, set at the allocation |
| st00 `func_80114504` (`D_8011CC9C[D_800C1B61[0]]`, areas 0 and 3 hold 0) | No: its kind (+0x6C table `D_8011A6CC`, kind 6) is spawned only in areas 1 and 2 | Safe | st00 spawn lists `D_8011AB3C[1]` +0x78, `[2]` +0x3C |
| st05 `St05Rec328.f50` (9 sites, `func_80112B58`) | No | Safe (tool limit) | tested through a copy (`shot != 0`) |
| st0a `func_8010CB1C` (`links->child[i] + 0xA`) | No | Safe | tested on the line above; the tool now sees a tested base plus an offset |
| `StgRec` fF0 (18: st00, st09, st1a), f44 (7), f48 (4), f38.x (4), f378 (1), pos.z word (2: `Stg_anim_palette_step`), f1C/f20 (5: `Stg_anim_start`), fD0/fD4 (10: cell tables) | Not shown: the tests that make them report are in other kinds (StgRec's f-fields mean different things per kind); each is a link, script or table set by its own kind's init | Not traced (sized below) | one test per site in its kind's init |
| main `MojiSlot.w44` (5: `Moji_cmd_9C_sce_flag_branch`, `Moji_cmd_A6_stage_jump`, ...) | No: the text commands run only while a text is read, from its base `w44` | Safe | `game_800485E4.c:5253` tests it before a text starts |
| main `Stage_idx_damage` (`game_80037534.c:127`, an index record's node) | Not traced | Not traced | `Stage_idx_hed_init` tests it at `:1576` |
| main `func_8003A918` (`PS1_KUSEG_P(Prim, w & 0xFFFFFF)`) | Already the low-RAM form | Safe | |
| main `func_800323FC` (`ActAnimStep.entry`, `actor_anim.c`) | Lane3's file (m7-segroute3) | Not edited here | |

*Measurement (m7-lowram2).* Every call of the seven pool allocators (`func_80031418` 16 slots, `func_80031498` 4,
`func_80031518` 32, `func_80031598` 16, `func_80031618` 64, `func_800316BC` 16, `func_80031734` 32) logs its pool's in-use
count at entry (a full pool returns 0), with the caller and the overlay; scratch probes only (a copy of `redux/jev_probe.lua`
with Exec breakpoints; gdb on `pc_game`). Routes: **R1** `config/pc_play_attack.press` on the PC (`cpu`), passes 1-43200,
where it still follows the recorded route (it leaves it in the husband leg, P21): st02, st03, st04, st09. **R2** the
same route as `config/pc_play_flutter2.press` stood before its `cpu` re-record (`dadcab9e0^`, recorded under `off`), on the PC
with `--cd-timing off`: it reaches its recorded end (stage 3 area 2 at (6274, -1, 20746), pass 90900) through st03, st04, st09,
st05 (uptown), st06 (City Hall, the Mayor), st0f, st06, st05, st04 and st03. **R3** `config/pc_play_attack_robot1.press` on
lane6's `p9att.mcd` to pass 11400, on Redux (end (3841, 8268), hp 27, lane6's) and the PC (it leaves the route: hp 53).
**R4** lane6's `config/pc_play_attack_robots.press` (the version of lane6 `26629c6c7`, before its re-record `5c73daaee`) on the same card, Redux, to 27600 (st05 to pass 14903,
then st07 to 17517; it ends on the title, stage 0). Redux rejects R1's press file (holds under 4 passes), so R1 and R2 are PC-only. Not
measured: the overlays these routes do not play, and the routes after uptown on the current `cpu` build (P21: none replays).

Still open after m7-lowram2 (and m7-cardframe4, which adds lane6's pcplay14 st06 legs: case 15 not reached there either): the scene-slot class and st06 `func_80105D20` case 15 in the overlays and legs R1-R4 do not
play (everything after uptown's attack on the 1.0 route, and the side areas). What closes them is the same allocation log on a
route that reaches them: about 30 min per leg once its route replays (P21 blocks the `cpu` routes after uptown; an `off`
recording replays, as R2 does), plus about 1 h to make the scratch probes a repo tool (one gdb script, one Lua probe, the
analyser). A pool that fills on such a leg sends its untested callers to the `PS1_P_LOW` form, about 30 min each with a test.

Sizing of the rest: the 51 "not traced" field sites and `Stage_idx_damage` are a few minutes each (find the kind's init, see whether it can leave the
field 0): about 3-4 h for one lane. The class outside the report (6,024 follows whose source no function tests) is not
triaged; the low-RAM stops met so far were all in the reported shape (a slot or link some code knows can be empty).

**The front half's shutter (P-S4.3).** The solid object at z 4303 in area 0's south passage is spawn entry +0x3C of area 0's
list (`D_8012E0E0[0]` = `D_8012DB40`): type 0xE0 (the +0x6C table `D_8012DA0C`, the 32-slot 0x50-byte objects), kind 0x36,
sub 4, at (-1792, 0, 4352). Kind 0x36 is `func_801264AC` (step table `D_801335D0`); sub 4's init `func_80126780` opens it at
once when scene flag 0x56 is set (the two map cells of `D_8013363C`, (-1664, 4352) and (-1408, 4352), retiled with
`func_8003AC9C`); otherwise its step `func_801270D4` waits. CIRCLE at it is a map trigger of type 0x54 with parameter 4
(main `func_80050C2C` sets bit 0x10 of `D_800C1C84[0]`), which shows message 0x13 (`func_80053A08(0, 0x13)`): the message
with no question. It opens when the halfword `D_800C1C8C[0]` is 1 (a countdown on f0E: sound 0x105 at 0x20, sound 0x185 and the
retile at 0). Only `func_8012B97C` writes that 1: area 0's entry +0x64 (type 0xC0, the +0x68 table `D_8012D984`, kind 0x19 =
`func_8012B8E4`, sub 0). It waits for bit 0x40 of `D_800C1C8A[0]`, which a map trigger of type 0x53 with parameter 0 sets
while flag 0x56 is clear (`func_80050C2C` case 0x53; with 0x56 set the same trigger posts request 1 with
`func_80063BC8` instead); it then shows message 1 (`func_80053A08(0, 1)`), and when flag 0x56 is set after that message, plays sound
0x208, waits 90 frames of a screen effect (`func_8012C228`: `func_800398F8(4, 0x200, 0x400, ...)`), sound 0x209, message 0x1D
and writes `D_800C1C8C[0] = 1`. No code sets flag 0x56 with a constant (an asm search of every `func_8001DA8C` call). The handler only shows message 1 and
tests the flag after it; it does not show who sets it. **Hypothesis** (not proved here): a text command of message 1 sets it, perhaps on
a condition. The writer and its condition stay open until a decoded command path or a live write trace names them. (m7-segroute14-r1
decodes the path and a live run takes it: "Main Gate, the front half by inputs", below.) The flags 0x7E1..0x7E3 do not take part: nothing in st1a or
main reads them (only st00 and st09 test 0x7E1). Next: the 0x53 trigger's tile in area 0 (the trigger data that
`func_800514FC` reads; a gdb probe of its hits on a walk), then walk there on the front-ch10 card and press CIRCLE.
The route on from area 0 to area 2 is not walked: area 2's list (`D_8012DCA8`) has kind 0x37 objects (`func_801277C4`), and
the doors with flags 0x8001..0x8003 are the keys' (A7).

### Main Gate, the front half by inputs (m7-segroute14-r1)

| Segment | Start | Verified end | Redux | Blockers |
| --- | --- | --- | --- | --- |
| `config/pc_play_seg_maingate_front.press` (522 presses, all `cd:N+K`) | `a9-ch8.mcd`: stage 26, entry/area 9 at st12 door 1's arrival (-768, -1345, 20992, 0), chapter 8, `--equipment maingate` (recipe below) | Pass 11066, stage 26 / area 0, (-1739, -1, 3789), HP 8: area 9 to 8 (6056), 7 (6398), 6 (6596), 5 (7148); area 5 door 0 to area 0 (7664); the terminal's CIRCLE (8156), message 1 (8306), choices 2 then 1, the sequence; through the shutter to z 3821 (10820) | Same card and presses to pass 11066: the same end (area 0, (-1739, 3789), HP 8); `cross-check: SAME to pass 11066 (193 state lines compared)` | Life: HP 96 to 8 on the way (the forged loadout) |
| `config/pc_play_seg_maingate_front2.press` (407 presses, all `cd:N+K`) | `front-ch8-56.mcd`: segroute9's front base (st09's door point), chapter 8, `--equipment maingate`, flag 0x56 forged (the flag the file above sets live) | Pass 7900, stage 26 / area 3, (-2341, -193, -21039), HP 22: through the open shutter (5570), area 0 door 0 to area 5 (7286), area 4 (7526), area 3 (7862) | Same card and presses to pass 7900: the same end (area 3, (-2341, -21039), HP 22); `cross-check: SAME to pass 7900 (87 state lines compared)` | Area 3 on: the player dies in area 3 (HP 22 left after area 4's row-8 ramp) |

**The terminal and flag 0x56.** Area 0's only type-0x53 trigger (the box x -3201..-2943, z 7807..7937, parameter 0x8000 so the probe
is the point 0x40 ahead; trigger data walked at run time from scratchpad 0x48/0x4C as `func_800514FC` does, in a RAM dump that is
not kept) stands at the far south of area 0, in the half the shutter closes off: the tile grid's walkable cells reach it only through
the shutter's cells (16, 21)/(17, 21) or from door 0 (0x8001, to area 5). CIRCLE there facing +z sets bit 0x40 of `D_800C1C8A[0]`
(flag 0x56 clear), and `func_8012B97C` shows message 1. In st1a's text table (the 6,144-byte chunk shared by every `ST1A_*.BIN`, 233
entries) message 1 is a menu ("Please enter command.": Operate Central Gate / Unlock Sub-Cities / Cancel); its choice command
(0x97) sends choice 2 to entry 3, which branches on flag 0x56 (0x9C) and asks a yes/no question; its first answer goes to entry 4,
whose text starts with command 0x9A 0x56 0x00 (`Moji_cmd_9A_sce_flag_set`, flag 0x56). This replaces segroute12's hypothesis: the
writer is entry 4's text command, reached by the second menu choice and the question's first answer. No other text chunk of the
disc holds 0x9A 0x56 0x00 (a byte search of `extract/`; the hits in two XA audio files are not text); st1d's text clears it (0x9B). The live run takes that path
(walker sel 1, then sel 0), and `func_8012B97C` goes on to the sound, the 90-frame effect and message 0x1D and writes
`D_800C1C8C[0] = 1`; the player then walks north through the shutter cells (z 4303) to z 3821, which no earlier walk passed.

**Why the route starts in area 9.** Both st09 doors into stage 26 (st09 `D_8011D5B4`, `D_8011D6D4`) land in area 0's entry room
north of the shutter, and the terminal that opens it is south of it, so a first visit can't come that way. st12's door 1 (lock slot
2) leads to area 9 at (-768, -1345, 20992); areas 9, 8, 7, 6 and 5 are square ramps joined by walk-in doors (no load: area 9 at
z 16896 becomes area 8 at z 11490 in one step), and area 5's door 0 (0x8001, CIRCLE; lock flag 0x7E1 clear) leads to area 0's
south half. So the live order is st12, area 9 down to area 0, the terminal, the shutter; st09's door is then the way back in.
Whether a live chapter-8 run gets through st12's door 1 (lock slot 2 by chapter) is not checked here.

**On to area 2 (not done).** From area 3 the route goes on by area 3's door 0 (0x8003, CIRCLE) to area 1 at (896, -1, -3840), area
1's door 0 (0x8002) to area 2 at (5888, -1, -4480), and area 2's intro object at (479, -193, -817), where
`config/pc_play_seg_maingate.press` starts its scene. The walks died in area 3 (fight on: in area 4 from HP 64; fight off: in area 3
from HP 22). Next: a fighting leg for area 4's row-8 ramp and area 3 (doorroute's FIGHT / KITE), or a pickup on the way. Pending
chapter 10 (segroute9's open step, task item 2) was not met: these files run in chapter 8.

**Release-check end states (lane1; `tools/pc/release_check.py` and its yaml are unchanged).** Every Main Gate route file replayed on
this tree on the PC (`jev_play.py replay --backend pc --cd-timing cpu`, the cards of each file's header):

| File | Card | End pass | End state (PC replay, m7-segroute14-r1) |
| --- | --- | --- | --- |
| `pc_play_seg_maingate.press` | segroute4 `maingate.mcd` | 9560 | stage 26 window 0x2d, area 15, (0, 0), HP 80 |
| `pc_play_seg_maingate_fight.press` | segroute4 `maingate.mcd` | 10100 | stage 26, (-1192, -273), HP -48 |
| `pc_play_seg_maingate_win.press` | segroute6 `maingate-eq.mcd` | 12560 | stage 26, area 15, (0, 0), HP 8 |
| `pc_play_seg_maingate_phase2.press` | segroute6 `maingate-eq.mcd` | 13400 | stage 26, (-567, -464), HP -16 |
| `pc_play_seg_maingate_phase2_win.press` | segroute6 `maingate-eq.mcd` | 22000 | stage 27 window 0x2e |
| `pc_play_seg_maingate_to_ending.press` | segroute9 `maingate-ch10.mcd` | 46500 | stage 1 window 0x14 (the title) |
| `pc_play_seg_maingate_ending.press` | segroute4 `ending.mcd` | 24300 | stage 1 window 0x14 (the title) |
| `pc_play_seg_maingate_front.press` | segroute14 `a9-ch8.mcd` | 11066 | stage 26 window 0x2d, area 0, (-1739, -1, 3789), HP 8 |
| `pc_play_seg_maingate_front2.press` | segroute14 `front-ch8-56.mcd` | 7900 | stage 26 window 0x2d, area 3, (-2341, -193, -21039), HP 22 |

The routes were made with pass moments (the walker) and rewritten as `cd:N+K` from each press's own `cd=` / `since=` in a replay of
the pass file; the rewritten files replay to the same end. Regenerate the inputs locally (no card or RAM data is tracked):

```sh
S=build/pc/segroute14; mkdir -p $S
nice -n 19 .venv/bin/python tools/pc/game_run.py --press cd:9+400 START --press cd:9+700 CROSS --frames 8100 \
    --save-at pass:8000 0 --save-card seg14-a9-base.mcd --save-stage 26 --save-entry 9 --save-pos=-768,-1345,20992,0 \
    --timeout 180 --log $S/gen-a9.log -- --no-audio --cd-timing cpu
.venv/bin/python tools/pc/story_card.py build/pc/cards/seg14-a9-base.mcd $S/a9-ch8.mcd --chapter 8 --equipment maingate
.venv/bin/python tools/pc/story_card.py build/pc/cards/seg9-front-base.mcd $S/front-ch8-56.mcd --chapter 8 --equipment maingate \
    --set-flag 0x56
nice -n 19 .venv/bin/python tools/pc/jev_play.py replay config/pc_play_seg_maingate_front.press --backend pc --card1 $S/a9-ch8.mcd \
    --cd-timing cpu --end-pass 11066 --from-pass 5300 --step 30 --out $S/cfg-front
nice -n 19 .venv/bin/python tools/pc/jev_play.py replay config/pc_play_seg_maingate_front.press --backend redux --card1 $S/a9-ch8.mcd \
    --redux ~/MML1/bin/pcsx-redux/pcsx-redux --compare $S/cfg-front/probe.log --end-pass 11066 --from-pass 5300 --step 30 \
    --out $S/rx-front --timeout 3600
# the same two lines for pc_play_seg_maingate_front2.press with front-ch8-56.mcd, --end-pass 7900, cfg-front2 / rx-front2
```

The recipes were repeated under second names with the same SHA-256. Card SHA-256 (never tracked): `a9-ch8.mcd` `2141ae576a67095c602d2c3d359ea7e785082d4f5c6ed3175cc3c2232499095b`, `front-ch8-56.mcd`
`a0a589af81ab180bc2935905eed2325aba213f6f1242211920773c7181eb18a5`. Ignored evidence under `build/pc/segroute14/`: `w1`..`w4`, `sA`,
`sB`, `sB2` (the live walks: walker.log, probe.log, script.txt), `cfg-front*`, `rx-front*`, `rp/` (the replays above), `*.conv.log`
(the pass-to-CD rewrites).

### Main Gate, area 3 to the arena join (m7-segroute15-r1)

| Segment | Start | Verified end | Redux | Blockers |
| --- | --- | --- | --- | --- |
| `config/pc_play_seg_maingate_front3.press` (2,442 presses, all `cd:N+K`) | `a3-keys.mcd`: stage 26, entry/area 3 at its arrival point (-2304, -193, -21248, 2048), chapter 8, `--equipment maingate`, flag 0x56 and **forged**: full life (`_front2` arrives here with HP 22) and the three key flags 0x537..0x539 (how the keys are won is open, A7) (recipe below) | Pass 26984, stage 26 / area 15, (0, -1, 0), yaw 2048, HP 74, the arena boss's life bar up (10240): the join state, the end of `config/pc_play_seg_maingate.press`. Area 3 from 4938; area 1 (7842, HP 86); area 2 (20598, HP 74); the intro event's areas 14 (24066), 10, 13 and 15 (26106) | Same card and presses to pass 26990: the same run through area 3, area 1 and area 2's first 840 passes, `cross-check: SAME` to pass 21440 (step 1 from 21380); **different from pass 21441** (`DIFFERENT, first at pass 21441`: x PC 3952 vs Redux 3955, z -3266 vs -3246), and Redux ends at pass 26990 still in area 2's coordinates, (335, -1297), HP 59, not the join: P-S4.4 | The keys and full life are forged; the route's chapter is not the live one (below); Redux splits at 21441 (P-S4.4) |

**What kills the player in area 3, and how it is passed.** Row 2 of area 3, the only way to door 0 (0x8003), is held by two kind-0x43
turrets (life 640) at (-455, -22405) and (-445, -22149). They fire projectiles (10 a hit after the damage cut) and lunge at a player
in reach; `_front2`'s HP 22, after area 4's ramp, does not last the row. The route stops at (-1400, -22272), out of their lunge, and
kills both with beam bursts (the `maingate` loadout's special weapon, TRIANGLE held, 128 a hit, aimed by L1/R1 to within 22), then
walks to door 0. On the forged card's full life it reaches area 1 with HP 86.

**Area 1.** The three key shutters (kind 0x36, subs 0..2) open on flags 0x5A, 0x5B and 0x5C, which st1a's text entries 14, 16 and 18
set ("Use the ... key?", Yes: `9A 5A`/`5B`/`5C`); each question needs its key flag (0x537..0x539, forged here). The route opens all
three with CIRCLE + Yes. Sub 3 (rows 11-13) waits on `D_800C1C84` mask 8: the kind-0x19 controller's box (`func_8012BB54`, flag
0x604) south of the shutters starts a scene that holds the player at (0, 0) for about 8,300 passes and then moves them to (0, 2048).
The kind-0x57 guard there (`func_8010FFD8`, life 2560, no HUD bar) dies to the beam at point blank (about 20 passes); one kind-0x3D
foe (life 512) dies to the buster (90 a hit) on a KITE leg. Door 0 (0x8002) leads to area 2 at (5888, -4480).

**Area 2.** Local doors (no flags) 4 (4864, -3328) and 3 (3840, -3328), the west loop, then doors 1 (-1792, -2816) and 2 (-768,
-2816) entered from their far side, past the 20 kind-0x1A flyers of the child pool `D_8009CF88` (32 records of 0x10C, step
`func_80120E70`): in these runs they hit only a player who stood still, so the route turns with L1/R1 while walking and never waits. CIRCLE at
the wall (479, -850) starts the intro (`func_80127AE4` waits on `D_800C1C84` mask 0x20; flag 0x57, scene 0x44 through areas 14, 10,
13 and 15), as `config/pc_play_seg_maingate.press` does from its forged card.

**Live chapter 10.** `func_8001D974` adds 1 to the pending chapter (`Game_work` + 0x53). On the Main Gate path three callers raise it:
1. st1a `func_801009E0` (the first handler of `D_8012E854`, one of the tables `func_8010098C` picks by chapter and area): in chapter 8 it waits for flag 0x56 (the terminal's text, segroute14)
   and raises 8 to 9 once. `_front.press` shows it live: pending 9 by pass 9000, with the chapter byte (+0x52) still 8.
2. st1d `func_80112D3C` (`D_8011558C[1]`, dispatched by `fx->f3`; st1d is stage 29): per entry point (0..2) it waits for that
   entry's flag 0x66/0x67/0x68 (set by `func_801118E0`, a stage object of that entry), for bit 0x08000000 of `D_80098A58` to clear, then
   counts the key flags 0x537..0x539 (`D_801155AC`), calls `func_80053A08(4, count + 3)`, and when all three are set sets
   flag 0x2B and raises the pending chapter: **9 to 10**. This is the step segroute9's P-S7.1 left open.
3. st1a `func_80105598` (`D_80130514[2]`), the arena win: 10 to 11, the chapter st1b's scene `48` and st1e's ending want.
No text command and no literal call sets 0x537..0x539 (a byte search of every `extract/us/arc` chunk for `9A 37 05`..`9A 39 05`, and
a grep of `src/`), so the key pickup sets them by a computed flag; that writer is open (A7). The connected route does not reach the win
with chapter 10 live: `_front3`'s card is chapter 8 with pending 8 (a gdb read at passes 5300 and 26985), since the keys are forged
and st1d is not visited. Played on, it wins into pending 9, segroute9's black screen; `_to_ending` starts from a chapter-10 card.

**The Redux split (P-S4.4).** Both sides deliver press 2227 (`cd:32+755 UP+LEFT`, after press 2226's `UP` up) at the top of pass
21440 (`since=755` on both). In a RAM watch of the player record, the pool `D_8009F108` and the child pool `D_8009CF88` (Redux
`--watch`, the PC by gdb at `hooks.c` after the pass count, passes 21434..21441), the player record is the same through 21440; at
21441 the PC's held word (+0x11C) is 0x0090 with LEFT (0x80) new, Redux's still 0x0010, and Redux turns a pass later (both stop at
x 3889 by 21443, Redux 20 units further along z: -3275 against -3295). `rand_calls` stays equal on both to pass 21600. So the game logic
is the same and the pad read of pass 21440 falls on the other side of the press on Redux: a press seen a pass early on the PC, most
likely the pass-phase class of m7-inphase5/6 (on master at `5785c71dd`, not in this tree). The frozen model was not tried here (no master merge,
by the brief). Next: re-record `_front3` on a tree with `5785c71dd` and run the same-card Redux check again; if a split stays, it is
a cpu-model question for the orchestrator (the model is frozen).

**PC fixes.** None: no PC stop or wrong game behaviour was met; the area-3 death is gameplay (the turrets), and the one Redux difference is the press phase above, a timing-model question, not a game fix. No code is landed. The live walk
needed KITE to see area 1's 0x57 and 0x3D foes (no HUD life bar): a `pc_game --jev-foe-kind` written for it was reverted
(`cf166a028`), since master's `--jev-foe-sel` (m7-pcplay11, `doorroute.py walk --foe-sel`: the nearest live record of the pool
`D_8009F108` by selector) does the same and `tools/branchclash.py` flagged `jev_link.c`, `jev_link.h` and `pc_main.c` against master
and four lanes. The walker acts used (BEAM, TURN, UNTILZ, SEQ and a `within` filter on KITE) stay in the session scratchpad; the press
file alone replays, and the re-record can use `walk --foe-sel 0x57,0x3D` on the merged tree.

**Pre-freeze recording.** This tree has no `5785c71dd` (m7-inphase6), so `_front3` (like every route of this task) was recorded
before the cpu timing freeze and needs its one re-record on a tree with it.

**Release-check end states (lane1; `tools/pc/release_check.py` and its yaml are unchanged).** Every Main Gate route file replayed on
this tree on the PC (`jev_play.py replay --backend pc --cd-timing cpu`, the cards of each file's header):

| File | Card | End pass | End state (PC replay, m7-segroute15-r1) | Recorded |
| --- | --- | --- | --- | --- |
| `pc_play_seg_maingate.press` | segroute4 `maingate.mcd` | 9560 | stage 26 window 0x2d, area 15, (0, 0), HP 80 | earlier task |
| `pc_play_seg_maingate_fight.press` | segroute4 `maingate.mcd` | 10100 | stage 26 window 0x2d, (-1192, -273), HP -48 | earlier task |
| `pc_play_seg_maingate_win.press` | segroute6 `maingate-eq.mcd` | 12560 | stage 26 window 0x2d, area 15, (0, 0), HP 8 | earlier task |
| `pc_play_seg_maingate_phase2.press` | segroute6 `maingate-eq.mcd` | 13400 | stage 26 window 0x2d, (-567, -464), HP -16 | earlier task |
| `pc_play_seg_maingate_phase2_win.press` | segroute6 `maingate-eq.mcd` | 22000 | stage 27 window 0x2e | earlier task |
| `pc_play_seg_maingate_to_ending.press` | segroute9 `maingate-ch10.mcd` | 46500 | stage 1 window 0x14 (the title) | earlier task |
| `pc_play_seg_maingate_ending.press` | segroute4 `ending.mcd` | 24300 | stage 1 window 0x14 (the title) | earlier task |
| `pc_play_seg_maingate_front.press` | segroute14 `a9-ch8.mcd` | 11066 | stage 26 window 0x2d, area 0, (-1739, -1, 3789), HP 8 | segroute14 |
| `pc_play_seg_maingate_front2.press` | segroute14 `front-ch8-56.mcd` | 7900 | stage 26 window 0x2d, area 3, (-2341, -193, -21039), HP 22 | segroute14 |
| `pc_play_seg_maingate_front3.press` (new) | segroute15 `a3-keys.mcd` | 26990 | stage 26 window 0x2d, area 15, (0, -1, 0), yaw 2048, HP 74 | segroute15, pre-freeze: re-record once |

`_front3` needs a milestone at its end (the join state, as `pc_play_seg_maingate.press`'s); none was added here, since the yaml is
lane1's. Which of the older files were recorded before `5785c71dd` is the orchestrator's list; this task re-recorded none.

Regenerate the inputs locally (no card or RAM data is tracked):

```sh
S=build/pc/segroute15; mkdir -p $S
nice -n 19 .venv/bin/python tools/pc/game_run.py --press cd:9+400 START --press cd:9+700 CROSS --frames 8100 \
    --save-at pass:8000 0 --save-card seg15-a3-base.mcd --save-stage 26 --save-entry 3 --save-pos=-2304,-193,-21248,2048 \
    --timeout 240 --log $S/gen-a3.log -- --no-audio --cd-timing cpu
.venv/bin/python tools/pc/story_card.py build/pc/cards/seg15-a3-base.mcd $S/a3-keys.mcd --chapter 8 --equipment maingate \
    --set-flag 0x56 --set-flag 0x537 --set-flag 0x538 --set-flag 0x539
nice -n 19 .venv/bin/python tools/pc/jev_play.py replay config/pc_play_seg_maingate_front3.press --backend pc --card1 $S/a3-keys.mcd \
    --cd-timing cpu --end-pass 26990 --out $S/rp3
nice -n 19 .venv/bin/python tools/pc/jev_play.py replay config/pc_play_seg_maingate_front3.press --backend redux --card1 $S/a3-keys.mcd \
    --redux ~/MML1/bin/pcsx-redux/pcsx-redux --compare $S/rp3/probe.log --end-pass 26990 --out $S/rx3 --timeout 5400
```

Both recipes were repeated under second names with the same SHA-256. Card SHA-256 (never tracked): `seg15-a3-base.mcd`
`a296e5d4d9ec20d2aa7bd5017b6e5b0d22a769fcf2cdd979c570da155f7c7b74`, `a3-keys.mcd`
`68c335b0efbe0b5350ddc578ca96c0526c9bef84a3129527d05e1cac198a801c`. Ignored evidence under `build/pc/segroute15/`: `t1`..`t20` (the
live walks; `t20` made the file), `rp3/`, `rx3/`, `allrp/` (the replays above), `fp1/`, `fx1/` (step-1 replays from 21380),
`fw1/watch.txt` and `pw/` (the Redux and PC RAM watches of P-S4.4).

### Main Gate underground, the three keys and chapter 10 live (m7-segroute18-r1)

Chapter steps 9 -> 10 and 10 -> 11 (the decomp lane's 8 -> 11 share of the story order, lane3's "Story order"). The three keys of
the Main Gate (A7: items 0x37..0x39, flags 0x537..0x539) are won by inputs in st1d (stage 29, "Sub City"), and st1d's
`func_80112D3C` raises the pending chapter 9 to 10 on the third, live. The win and the ending then play from that state.

**Where the keys are.** St1d's entries 0/1/2 are the three sub-cities' streets (their exits lead to st19 area 3, st05 area 0 and
st08 area 0), and 3/4/5 are their key rooms (empty door lists). A street's key-room door (`func_801118E0`) opens only when both
enemy pools are empty. It then sets 0x66/0x67/0x68 and 0x616..0x618. While enemies remain, CIRCLE at the door shows a message
(flag 0x65). Each key room holds one chest (`func_80113238`, kind 2):

| Area | Chest (pos, f0C, item) | Flags set | Route |
| --- | --- | --- | --- |
| 3 (sub-city 1) | (0,-97,256), 99, 0x37 | 0x537, 0x463 | `config/pc_play_seg_subcity_key1.press` |
| 4 (sub-city 2) | (0,-97,-256), 100, 0x38 | 0x538, 0x464 | `config/pc_play_seg_subcity_key2.press` |
| 5 (sub-city 3) | (256,-97,0), 101, 0x39 | 0x539, 0x465 | `config/pc_play_seg_subcity_key3.press` |

**How a chest gives its key.** CIRCLE facing the chest from the foot of its steps. The chest calls `func_8005C150(2, 0, item, 0)`,
which keeps the item in `D_80098830`. Its text's command `func_80057A24` then sets flag `0x500 | item`, and the chest sets its own
flag, 0x400 + f0C. In a key room, `func_80112D3C` (fx table `D_8011558C[1]`) waits for `D_801155A0[entry]`. For entries 3..5 that
read runs past the table's three words into `D_801155AC`, so each room waits on its own key flag. The function then counts
0x537..0x539 and starts message count + 3. With all three set, it sets 0x2B and calls `func_8001D974`.

gdb (break `func_8001DA8C` / `func_8001D974`) on the key-3 route shows the sequence:
- `FLAGSET 0x539 chapter=9 pending=9 stage/entry=1d05`
- `FLAGSET 0x2b ...`
- `CHAPTER_RAISE before chapter=9 pending=9`

From the Main Gate card saved after it, `_to_ending` shows `FLAGSET 0x6c chapter=10 pending=10` and the win's raise to 11. The next
flags (`FLAGSET 0x4e chapter=11`, stage 27) follow, and the run reaches the title at pass 46500 (stage 1 window 0x14).

**The live chain.** Each card is the previous route's live state, saved by `pc_game --save-at` (Continue from card 2). Only the
stage, entry and point are forged:

| Card | From | Saved at | Forged point |
| --- | --- | --- | --- |
| `seg18-lv-a3.mcd` | `_front2.press` on segroute14 `front-ch8-56.mcd` (chapter 9 live: st1a `func_801009E0`, 8 -> 9 on 0x56) | pass 7900 | stage 29 / area 3, (0,-1,-384), yaw 0 |
| `seg18-lv-a4.mcd` | `_subcity_key1.press` | pass 6500 | stage 29 / area 4, (0,-1,384), yaw 0 |
| `seg18-lv-a5.mcd` | `_subcity_key2.press` | pass 6600 | stage 29 / area 5, (-384,-1,0), yaw 3072 |
| `seg18-lv-mg2.mcd` | `_subcity_key3.press` (pending chapter 10) | pass 7900 | stage 26 / area 2, (0,-1,-3072), yaw 0 |

The routes on those cards:

| File | Card | End (PC = Redux, same card) |
| --- | --- | --- |
| `_subcity_key1.press` (90 presses, `cd:N+K`) | `seg18-lv-a3.mcd` | pass 7300, stage 29 / area 3, (0,-97,118), HP 96; Redux SAME to 7300 (1,216 lines) |
| `_subcity_key2.press` (87) | `seg18-lv-a4.mcd` | pass 7200, stage 29 / area 4, (57,-97,-56), HP 96; Redux SAME to 7200 (1,200 lines, on the earlier chain's card) |
| `_subcity_key3.press` (94) | `seg18-lv-a5.mcd` | pass 7600, stage 29 / area 5, (56,-97,57), HP 96, pending chapter 10; Redux SAME to 7600 (1,266 lines, earlier chain) |
| `_maingate_to_ending.press` (unchanged) | `seg18-lv-mg2.mcd` | pass 46500, stage 1 window 0x14 (the title); PC only |

The key routes were first recorded on a card forged by `story_card.py --chapter 9 --equipment maingate --set-flag 0x56`. They replay
the same on the live chain, since the Continue load is the same. The Redux runs of keys 2 and 3 used that earlier chain, whose cards
differ only in what was forged before the key rooms.

**Forged steps left in the Main Gate -> ending chain.**
- The loadout (`--equipment maingate`) and flag 0x56 of `front-ch8-56.mcd`. `_front.press` sets 0x56 live, but it is not chained to
  `_front2`.
- The walk from the Main Gate to sub-city 1, between the sub-cities, and back.
- The three streets' enemy clearing, which leads into the key rooms (the position jumps above).
- The Main Gate return point (area 2).
- `_front3` (area 3 to the arena join) still starts from its own card with the keys forged, so the arena win and the ending are
  played from the Main Gate's area 2 by `_to_ending`'s presses, not after `_front3`.

**The streets.** Sub-city 3's street was tried by the walker with `--foe-sel 0x48,0x37,0x3,0x59`: the player died at about pass
6300 (HP 96 -> 0). The beam (R2+TRIANGLE) did no damage there, the buster did. KITE was held by walls, and the kind-0x59 spawner
(life 0, so the HUD picker skips it) keeps the pool non-empty. The streets stay open.

**P-S4.4.** Not closed. After the merge of `5785c71dd`, `_front3` still reaches its end on the PC unchanged, so it was not
re-recorded. The same-card Redux run is DIFFERENT, first at pass 21444 (same to 21438): z PC -3309 vs Redux -3290, and 926 of 4,498
lines differ. The split moved from 21441 by three passes and did not go away.

Regenerate locally (no card is tracked):

```sh
S=build/pc/segroute18; K=build/pc/cards; mkdir -p $S
printf '%s\n' 'cd:9+400 START,6' 'cd:9+700 DOWN,6' 'cd:9+800 CROSS,6' 'cd:9+1100 DOWN,6' 'cd:9+1200 CROSS,6' \
    'cd:9+1400 CROSS,6' 'cd:9+1600 CROSS,6' > $S/cont2.press   # Continue, loading card 2
chain() {   # SRC_CARD ROUTE MOMENT NEW_CARD STAGE ENTRY X,Y,Z,YAW FRAMES
  P=$S/chain-$4.press
  { cat $S/cont2.press; grep -v '^#' $2 | tail -n +7; } > $P   # the route without its own 6 Continue presses
  nice -n 19 .venv/bin/python tools/pc/game_run.py --press-file $P --frames $8 --save-at $3 0 --save-card $4 \
      --save-stage $5 --save-entry $6 --save-pos=$7 --timeout 900 --log $S/chain-$4.log \
      -- --no-audio --cd-timing cpu --card2 $1 --card2-scratch > /dev/null || true
  grep 'saved' $S/chain-$4.log
}
chain build/pc/segroute14/front-ch8-56.mcd config/pc_play_seg_maingate_front2.press pass:7900 seg18-lv-a3.mcd 29 3 0,-1,-384,0 8000
chain $K/seg18-lv-a3.mcd config/pc_play_seg_subcity_key1.press pass:6500 seg18-lv-a4.mcd 29 4 0,-1,384,0 6600
chain $K/seg18-lv-a4.mcd config/pc_play_seg_subcity_key2.press pass:6600 seg18-lv-a5.mcd 29 5 -384,-1,0,3072 6700
chain $K/seg18-lv-a5.mcd config/pc_play_seg_subcity_key3.press pass:7900 seg18-lv-mg2.mcd 26 2 0,-1,-3072,0 8000
sha256sum $K/seg18-lv-a3.mcd $K/seg18-lv-a4.mcd $K/seg18-lv-a5.mcd $K/seg18-lv-mg2.mcd
nice -n 19 .venv/bin/python tools/pc/jev_play.py replay config/pc_play_seg_subcity_key1.press --backend pc \
    --card1 $K/seg18-lv-a3.mcd --cd-timing cpu --end-pass 7300 --out $S/cf2k1
# the same for key2 (lv-a4, 7200), key3 (lv-a5, 7600), _maingate_to_ending (lv-mg2, 46500); Redux: --backend redux --compare <pc probe.log>
```

The chain was repeated under second names (`seg18-lv2-*`, and with these exact commands as `seg18-s20v-*` in the segroute18 review
fix) with the same SHA-256. Each `pc_game` log line reads `saved BASLUS-00603-DASH00 on card 1 at pass=...: result 0`. Card SHA-256 (never tracked):
- `seg18-lv-a3.mcd` `b0bdbf3266650ee71517f2d078706967ab614c68f19415c4daee48f97e3e8032`
- `seg18-lv-a4.mcd` `38852e657303ad28c1b63337f47d3f6aa418346bbc1f96d065c7293dd0d07167`
- `seg18-lv-a5.mcd` `f42921203e8222da3b48b90ecf4b68c1bf28e1dee1bdd5f6b11ba0daeb55d5eb`
- `seg18-lv-mg2.mcd` `5facae44de751c5b670e2be45b4d6117ba2d27cc040065a7479318a82546dc71`

**Release-check end states (lane1; the yaml is unchanged).** The ten older Main Gate files replay on this tree to the ends listed in
the segroute15 table above, all unchanged. The three new files end as in the table above. Proposed milestones:
- `_subcity_key3` at 7600 (pending chapter 10)
- `_to_ending` from `seg18-lv-mg2.mcd` at 46500

Ignored evidence under `build/pc/segroute18/`: `rp0/` (the ten replays), `rx3.log` (P-S4.4), `w/` (the live walks), `k*rx/`,
`lvk1rx/` (Redux), `k5flags.log`, `te10flags.log`, `lvk*f.log` (gdb flag traces), and `w/sc2c/` (the street try).

### Chapter 8, the city to the Main Gate terminal by inputs (m7-segroute20-r1)

Chapter 8 from its start (lane3's chapter step 7 -> 8: st17 `func_8011A574` sets 0x2A and transfers to stage 27 / area 8 at
(112, -1, 216), yaw 3072) to the Main Gate's terminal, in one press file, with flag 0x56 set live. Lane3's air-battle route does not
exist yet, so the chain starts from a card forged at that exact state.

| File | Card | End (PC replay) | Redux, same card |
| --- | --- | --- | --- |
| `config/pc_play_seg_ch8_terminal.press` (1,690 presses, all `cd:N+K`) | `ch8-a8.mcd` (recipe below) | pass 22160, stage 26 window 0x2d, area 0, (-1739, -1, 3789), yaw 1944, HP 27; flag 0x56 set, pending chapter 9 | DIFFERENT, first at pass 8010 (below) |

**The chain** (passes of the PC replay; the walker's door acts, then `cd:N+K` moments):

| Pass | Where | How |
| --- | --- | --- |
| 5400 | stage 27 area 8 (112, 216), HP 96 | Continue from the card |
| 5580 | area 7 | area 8's door 0 (CIRCLE, facing +z) |
| 7620 | area 1 (-4224, 0) | area 7's door 0 (CIRCLE, facing -z) |
| 8280..9750 | area 2 | area 1's walk-in door 1, entered walking toward -z from (900, 8150) (toward +z it does not transfer) |
| 10380 | st04 area 0 (-3584, 8704) | area 2's door 1 at (6144, 0, 24768), lock 1 |
| 11370 | st05 area 0 (5632, -1536) | st04's door 1 at (-3584, 0, 2880), lock 1 |
| 12480 | st19 area 3 (-6144, 8192) | st05's door 2 at (7872, 0, 3072), angle 3072, lock 3 (shot open first) |
| 15540 | st12 area 0 (5632, -3584), HP 95 | st19 area 3's door 2 at (-2048, 0, -5824), angle 0, lock 3: UP held 40 passes into the door, then CIRCLE (CIRCLE from the walker's approach point did not transfer: the probe is 64 units ahead) |
| 16350 | Main Gate area 9 (-768, -1345, 20992) | st12's door 1 at (0, 0, -320), lock 2 (segroute14 asked whether a live chapter-8 run gets through it: it does) |
| 17130..18090 | areas 8, 7, 6, 5 (HP 67, 57) | segroute14's walk (its `rA.json` legs) |
| 18780 | area 0's south half (-3808, 4864), HP 27 | area 5's door 0 (0x8001) |
| 19250..20530 | the terminal (-3090, 7754) | CIRCLE facing +z: message 1, second choice, the question's first choice; its text sets 0x56 |
| 22160 | area 0, (-1739, 3789) | north through the open shutter |

A gdb trace of the replay (`func_8001DA8C`) shows `FLAGSET 0x56` in area 0 and, at the end, chapter 8 with pending chapter 9 (st1a
`func_801009E0`). The city walks reached st09 area 1 too (its local doors 10 and 11 open by inputs), but the chain does not need st09:
st09's doors into stage 26 land north of the shutter, and the terminal is south of it.

**Forged steps.** Before: the Main Gate area-9 point and chapter 8 (`a9-ch8.mcd`), flag 0x56 (`front-ch8-56.mcd`) and the city
(segroute18's chain starts at `_front2`). After, up to the terminal: one forged card at chapter 8's real start point, which holds
chapter 8, flags 0x2A (st17's step), 0x55 and 0x2EB (the chapter-8 story flags lane3's route will set) and the maingate loadout.
`front-ch8-56.mcd`'s 0x56 is no longer needed as a forge: this file sets it. Still forged after the terminal, in the chain to the
ending: the walk from the terminal to `_front2`'s start with full life, the sub-city walks, the streets (below), the return point.

**The loadout.** The card's `--equipment maingate` forges the parts 0x502, 0x505, 0x514 (three slots, flag 0x526), the life item
(flag 0x523, shop item 0x23: maximum 80 -> 96), the damage cut (0x53A..0x53C) and special weapon slot 13 at 3/3/3/0. The same
inputs on `ch8-a8-bare.mcd` (the same recipe without `--equipment`: New Game's loadout, maximum 80) reach the Main Gate area 9 at
HP 79 and die in area 8 at pass ~17700 (HP 80 -> 0 in one fight; the forged loadout loses 28 there). The `cd:N+K` file cannot run on
that card at all: without the special weapon one CD read fewer happens (cd 11 against 12 at pass 5400), so the moments do not land;
the comparison used the walk's pass moments. So the city part needs no loadout, the Main Gate part does, as walked. What replaces the
forge is a live loadout: which of these items the real game has at chapter 8 (chests, shops, Roll's development) is not traced here.

**What opens the three streets (st1d entries 0..2, the position jumps before segroute18's key rooms).** St1d `func_801118E0` (the
key-room door object): its countdown f0E (10 at set-up, 0 once 0x66..0x68 is set) runs out, then the door opens (state 3, effect
0x105, flag 0x66 / 0x67 / 0x68 by entry) when both in-use words are 0: `D_800987E8` (the 16-record pool `D_8009F108`) and
`D_80098B20` (the 4-record pool `D_800C3580`), i.e. every record of both pools freed, **or** when that street's saved flag
(0x66 / 0x67 / 0x68) is already set. So the empty pools are needed only the first time, with the flag clear; a street opened
before reopens at once (`func_80111830` also starts the countdown at 0 then). Only if both alternatives fail does CIRCLE at the
door show a message once (`func_80053A08(0, 2)`, flag 0x65). Separately, every pass with the countdown at 0 and both pools empty
sets 0x616 / 0x617 / 0x618 (no saved-flag alternative there). No counter beyond those two words. The pools at
entry (gdb, chapter-9 survey cards forged at each street's arrival, 600 passes in; selector, life):

| Street (st1d entry, arrival) | Pool `D_8009F108` | Pool `D_800C3580` |
| --- | --- | --- |
| 0, from st19 door 6, (512, -1, 8960) | 3 x 0x0E (448), 4 x 0x57 (2560), 3 x 0x02 (480) | empty |
| 1, from st05 door 7, (512, -1, 8960) | 4 x 0x57 (2560), 3 x 0x67 (2048) | empty |
| 2, from st08 door 6, (512, -1, 5376) | 0x59 (0), 2 x 0x48 (768), 2 x 0x37 (672), 2 x 0x03 (448) | one record, selector 0x14 (2560) |

A KITE walk (`--foe-sel 0x02,0x0E,0x57`) in street 0 with the maingate loadout killed two 0x57 records and died (HP 96 -> 0 by pass
7400). The streets are not cleared by inputs here.

**Redux.** The same card and file on Redux: DIFFERENT, first at pass 8010 (same to 7980): z PC 6616, Redux 6584, in stage 27 area 1.
A step-1 replay of 7970..8015 shows the class: press 295 (LEFT, `cd:16+243`) goes down at pass 7986 on both after a 6-pass gap, and
the PC's player moves at 7987, Redux's at 7988 (32 units a pass); the same one-pass lead shows at 7970..7975 after the press before.
The presses' moments are equal on both sides. This is P-S4.4's class (a press after a gap acts a pass early on the PC), still there with
`5785c71dd` on this tree. The cpu timing model is frozen for the 1.0 routes, so no fix is attempted here. Redux then ends in st04.

**Release check.** `config/release_milestones.yaml` gets `seg_ch8_card` (the forge: `release_check.py` now forges a card's
`equipment` preset from `--exe`, default the extracted `ROCK_NEO.EXE`; the farm job uploads it when an entry needs it) and
`seg_ch8_terminal` (checkpoints 12480, 16350, 22160). Both PASS locally (`--no-build`, a config of the two entries). The older Main
Gate files replay on this tree to the ends in the segroute15 and segroute18 tables, unchanged.

Regenerate the inputs locally (no card or RAM data is tracked):

```sh
S=build/pc/segroute20; mkdir -p $S
nice -n 19 .venv/bin/python tools/pc/game_run.py --press cd:9+400 START --press cd:9+700 CROSS --frames 8100 \
    --save-at pass:8000 0 --save-card seg20-a8-base.mcd --save-stage 27 --save-entry 8 --save-pos=112,-1,216,3072 \
    --timeout 240 --log $S/gen-a8.log -- --no-audio --cd-timing cpu
.venv/bin/python tools/pc/story_card.py build/pc/cards/seg20-a8-base.mcd $S/ch8-a8.mcd --chapter 8 --equipment maingate \
    --set-flag 0x55 --set-flag 0x2EB --set-flag 0x2A
nice -n 19 .venv/bin/python tools/pc/jev_play.py replay config/pc_play_seg_ch8_terminal.press --backend pc --card1 $S/ch8-a8.mcd \
    --cd-timing cpu --end-pass 22160 --from-pass 5400 --step 30 --out $S/cfg-term
nice -n 19 .venv/bin/python tools/pc/jev_play.py replay config/pc_play_seg_ch8_terminal.press --backend redux --card1 $S/ch8-a8.mcd \
    --redux ~/MML1/bin/pcsx-redux/pcsx-redux --compare $S/cfg-term/probe.log --end-pass 22160 --from-pass 5400 --step 30 \
    --out $S/rx-term --timeout 7200
```

The card recipe was repeated under second names (`seg20-a8-base-v.mcd`, `ch8-a8-v.mcd`) with the same SHA-256 (never tracked):
`seg20-a8-base.mcd` `84a31903fed220c0693199b210d21b6e5f943951d35fa793af9445ed534cf303`, `ch8-a8.mcd`
`be73d94d6e8cc3eae5a8dd3534f3b2934ae12773a696626e891b81bb4b72eb06`; `ch8-a8-bare.mcd` (no `--equipment`)
`6b267346c1f0ce21360a2d63f1e21bd6d4b67fdee17c238c69832fd914ea0612`. Ignored evidence under `build/pc/segroute20/`: `w/` (the live
walks c1..c6b, s1k), `*-doors.json` (decoded door lists), `hmap-*.log` / `map*.log` (height and tile maps), `pool29*.log` (the street
pools), `cfg-term*/`, `rx-term*/`, `pass-c6b-bare/` (the unforged run), `rp/` (the 14 route replays), `lk-term.log` (the flag trace).

### Sub-city 1's street: the 0x57 records by inputs, the roof records, the loadout (m7-segroute22-r1)

Continues "Chapter 8, the city to the Main Gate terminal by inputs" (above): the first of the three streets before segroute18's key
rooms, and what a real player needs there.

**The chain from the terminal.** The terminal route's live end is saved as a card (Continue from card 2, `cont2b`: the
segroute18 `chain()` with START at 9+400, DOWN at 700, CROSS at 800, DOWN at 1000, CROSS at 1100, 1300 and 1500, each held 6; segroute18's 9+1600 variant stops in st19 at pass 15614 on
this file), with only the place forged: stage 29, entry 0, (512, -1, 8960), yaw 0 (st19 door 6's arrival). The saved card holds
chapter 8 with pending 9, flag 0x56 and the maingate loadout (`seg22-t-s0.mcd`). The release check cannot chain a card from a route's
end, so it forges the same start from New Game (`seg_street1_card`: chapter 9, flags 0x2A, 0x55, 0x2EB, 0x56, `--equipment
maingate`). The street file ends the same on both cards (pass 7600, same picture SHA-1).

**The four 0x57 records.** `config/pc_play_seg_subcity_street1.press` (270 presses, `cd:N+K`) kills them with the special weapon of
slot 13: KITE with the foe picker on 0x57 (away inside 700, walked to within 1600), turned with L1 / R1 to within 60 yaw units of the
foe, then TRIANGLE held. Under the held TRIANGLE each 0x57 (life 2560) dies 12, 48, 48 and 18 passes after its first sampled loss
(six-pass samples of `w/r1/probe.log`, e.g. 2560 -> 1664 -> 128 -> removed at 5924..5936); single hits were not isolated, so no
per-hit damage or hit count is claimed. Kills at passes 5936, 6422, 6608, 7010; end at 7600 in
area 0, (125, -1, -3703), HP 69 of 96. Segroute18's note that the beam "did no damage" was the aim: it only hits along the facing,
within about 60 yaw units; R2's lock-on does not turn the player (lock stays 0). The buster alone (maingate, R2+SQUARE strafe) killed one 0x57 in
about 700 passes and lost 43 HP for it, and died at pass 7820 after a second fight.

**The roof records (0x0E) are not cleared.** St1d area 0's spawn list (`D_80113E10`, kind 0x20) puts the three 0x0E records on
roofs: (-4610, -897, -2903), (2560, -401, 2560) and (4096, -577, -813), each inside a building's tile block. Their handler is
`func_80107788` (pool table `D_801140A4[0x0E]` -> `D_80114088`), with the state rows `D_80114C7C`. The set-up `func_80107AF0` gives
each one child records, among them the 0x02 record at +0x374 (life 480; segroute20's census counted three; `--jev-foe-sel 0x02`
never sees them run). In state 1 / sub 0 (`func_80107FE4`) a roof record only turns in place at its ground height. Damage reaches it
only through its hit word f33C, read by `func_801083E4` while bit 2 of f328 is set. Tried from the ground at the nearest open tile:
the buster locked on (R2+SQUARE from (-3765, -2913), and from (2003, 2559) with the buster levels forged to 7/7/7/7 as a probe),
jump shots (CROSS then SQUARE), and the beam. None of them changed the life of 448, and the record stayed at fm 0x100. So the pool `D_800987E8` is never
empty and the key-room door stays shut on its first-clearance rule. What hurts a roof record (a weapon that reaches the roof, a way
up, or a trigger that changes its sub-state or f328) is open. The streets 1 and 2 were not tried.

**The loadout.** Measured on the street-0 fight with the same KITE (live, same moments):

| Card loadout | Result |
| --- | --- |
| maingate (parts 0x502/0x505/0x514, life item, cut 3, special 13 at 3/3/3/0) | four 0x57 down, HP 96 -> 69 |
| part 0x502 and special 13 only (life 80, no cut, two slots) | four 0x57 down, HP 80 -> 12 |
| maingate buster only (R2+SQUARE strafe, special unused) | one 0x57 down, dead at 7820 |
| New Game (segroute20's `ch8-a8-bare.mcd`) | dead in the Main Gate's area 8 before the streets (segroute20) |

So the special weapon decides the streets' 0x57 fights. The parts, the life item and the damage cut only widen the margin.
The smallest forge stated for this file is part 0x502 plus special weapon 13 (flag 0x4CD, levels 3/3/3/0, full energy). The Main
Gate front, as segroute20 walked it, still needs more than that (it died at HP 80 with nothing). What earns special weapon 13 and
the three parts in the real game (Roll's development in the support overlay, which lists the owned weapons by flag 0x4C0 + k;
chests, shops; zenny) is not traced here. Lane6's m7-pcplay16 maps the same item sources for the uptown boss (P22): the live uptown
card holds no parts and 30 zenny. The forge stays as stated, and the earning route waits for that map.

**Redux.** The street file on `s0-ch9.mcd`: DIFFERENT, first at pass 5630 (same to 5600): x PC 524 vs Redux 679, z 8853 vs 9014;
67 of 77 lines differ, and Redux ends at (-3276, -6031), HP 88. Not investigated (timing frozen). The first difference falls in the
fight's opening walk, which is P-S4.4's place (a press after a gap); the class is not confirmed here.

Regenerate locally (no card is tracked):

```sh
S=build/pc/segroute22; mkdir -p $S
# the release check's card (seg_street1_card)
nice -n 19 .venv/bin/python tools/pc/game_run.py --press cd:9+400 START --press cd:9+700 CROSS --frames 8100 \
    --save-at pass:8000 0 --save-card seg22-s0-base.mcd --save-stage 29 --save-entry 0 --save-pos=512,-1,8960,0 \
    --timeout 240 --log $S/gen-s0.log -- --no-audio --cd-timing cpu --no-card2
.venv/bin/python tools/pc/story_card.py build/pc/cards/seg22-s0-base.mcd $S/s0-ch9.mcd --chapter 9 --equipment maingate \
    --set-flag 0x2A --set-flag 0x55 --set-flag 0x2EB --set-flag 0x56
# the chained card: segroute18's chain() (defined above) reads $S/cont2.press; with S=build/pc/segroute22 it must hold the
# corrected Continue presses (segroute18's 9+1600 variant stops in st19 at pass 15614 on the terminal file)
printf '%s\n' 'cd:9+400 START,6' 'cd:9+700 DOWN,6' 'cd:9+800 CROSS,6' 'cd:9+1000 DOWN,6' 'cd:9+1100 CROSS,6' \
    'cd:9+1300 CROSS,6' 'cd:9+1500 CROSS,6' > $S/cont2.press   # Continue, loading card 2 (cont2b)
chain build/pc/segroute20/ch8-a8.mcd config/pc_play_seg_ch8_terminal.press pass:22150 seg22-t-s0.mcd 29 0 512,-1,8960,0 22250
nice -n 19 .venv/bin/python tools/pc/jev_play.py replay config/pc_play_seg_subcity_street1.press --backend pc --card1 $S/s0-ch9.mcd \
    --cd-timing cpu --end-pass 7600 --from-pass 5300 --step 30 --out $S/rp-s1-s0-ch9
```

Card SHA-256 (repeated under `-v` names, the same; never tracked): `seg22-s0-base.mcd`
`ed7524a29b0af0292e48225e383ab2f8b630aac77ebdd8df96c6e40b51e9c3ea`, `s0-ch9.mcd`
`4c41787130ac9892d1c2aace67a49315ea60d9fa2d7f31ad619bf1d3f7a16b6a`, `seg22-t-s0.mcd`
`ae09c71029f538f92a538ccbff9ff3d070e8046b904046c4b08600ee83bead5b`. Ignored evidence under `build/pc/segroute22/`: `w/` (the live
trials t1..t11, d-sp1, d-nosp, r1), `rp-s1-*/`, `rx-s1/`, `t1-0x02.jev` / `t1-0x0E.jev` (the roof and child records over a run),
`diag-*.mcd` (probe cards).

### Sub-city 1's roof records: what damages them, the aim pitch, one of three gone (m7-segroute25-r1)

Continues "Sub-city 1's street" (above). Live trials from the street file's end (pass 7600 on `s0-ch9.mcd`, the four 0x57 records
down), with a local probe that printed the picked record's hit sphere, the camera pitch and the lock target (not committed).

**What damages a roof record.** `func_801083E4` takes damage only from a hit word f33C with a bit of 0x38000000. The buster shot
registers `func_800375D4(Player_work, 1) | 0x08000000` (`func_80043E78`), the special weapon of slot 13 (shl_0d's beam) `colour |
0x08000000` per segment (`func_800D8D08`). Both carry bit 27, so the roof records are not immune to them; segroute22's misses were
geometry. The record's sphere is registered each frame by `func_80107788` (`func_800341BC`, radius 0x50, at the copy of f180[1] at
+0x334), measured 69 above the roof point: A (2560, -454, 2560), B (4096, -646, -813), C (-4610, -966, -2903). The tile map
(segroute20's `map29.log`) puts each inside a 1024-wide building block, 512 (A), 300 (B, the south side) and 513 (C) from the nearest
edge, so a shot from the ground must clear the roof edge and still pass within about 80 + the shot's radius (the beam: 0x48 at
levels 3/3/3/0, `D_800D9268`; length 64 steps of 59, `D_800D9258`) of the sphere.

**The aim pitch.** R2 held puts the player in the aim state `func_8003EEC0` (camera mode byte `D_800A3960` = 3). With a lock target
(`D_80097D08`), the pitch +0x108 follows the elevation to it (clamped to +-0x1C0) and the player turns to it. Without one,
`func_80041EF4` / `func_80041F54` change the pitch by the d-pad pair: measured, R2+DOWN held 6 passes gives -42 (2 + 4 + ... + 12, up),
held at that value while R2 stays down, up to 0x200; releasing R2 and pressing it again starts at 0. Holding TRIANGLE with DOWN does
not move the pitch. The beam takes the pitch through `D_800A396C` (`func_80039B80`). Near A and B the lock target is a kind-2 record
walking on the ground (the 0x02 parts: segroute22 counted them as the roof records' children), which pulls the pitch to ground
level and turns the player away from the roof.

**Trials** (evidence under `build/pc/segroute25/w/`):

| Record | From | Inputs | Result |
| --- | --- | --- | --- |
| A | (2003, 2526), the wall's foot (a1) | R2+TRIANGLE held | pitch -393 (to the lock target), no damage |
| A | (-275, 2550) (a2, repeated as a3) | R2+TRIANGLE held, aimed by L1 / R1 | A leaves the pool between passes 8356 and 8362 in both runs (selector-0x0E count 3 -> 2); its life read 448 at every 6-pass sample before; a kind-2 record was passing the player then. What hit it (the beam, or a side effect through the part) is not settled |
| B | (4065, -265), (4096, 337 .. 1450) (b2, sb) | R2+TRIANGLE held | at (4065, -265) the aim state was not entered (pitch 48); elsewhere pitch 0 or pulled by the kind-2 target; no damage |
| B | (4021, 1083) (q_b, v_b) | R2+DOWN sweeps | the kind-2 target resets the pitch, no damage |
| C | (-1470, -2305), 3200 away, no lock target (v_c) | R2, then R2+DOWN 4 / R2+TRIANGLE 12 repeated | pitch stepped -20 .. -480, the beam held at each step: no damage |
| C | the same (w_c) | R2+DOWN / R2+SQUARE | the pitch stayed near 40, no damage |

So no street is cleared, and no route file is added; streets 1 and 2 (st1d entries 1, 2) were not tried. Open: why C takes no beam
damage at any pitch (the edge as collision may stand above the roof point, or the beam's origin height makes the window empty),
B's approach with the kind-2 parts away (or killed first: life 480, they are lock targets), and whether A's removal is a kill.
Next: a probe of `func_801083E4`'s f33C per frame at C and of the beam's segment ends (`Shl_probe_beam_path`'s stop), then the same
sweep at B after killing its parts.

### Sub-city 1's roofs cleared, the street done by inputs (m7-segroute28-r1)

`config/pc_play_seg_subcity_roofs1.press` (953 presses, all `cd:N+K`; release entry `seg_street1_roofs`, start
`seg_street1_card`) is the street file (its first 270 presses unchanged) followed by the roofs: all three roof records 0x0E and
their three kind-0x02 parts die, both pools empty, `func_801118E0` opens the key-room door and the player walks into area 3,
segroute18's key room 1. Made live with a `doorroute.Walker` subclass (`build/pc/segroute28/live3.py`: an aim-at-point leg turning
with L1 / R1 to a yaw error, and a hunt leg that aims at one pool record and fires until it is gone; a local probe printed the
pitch, the lock target `D_80097D08` and the 0x0E/0x02 records), stage by stage, then each pass moment rewritten as `cd:N+K`.

| Step | Pass | How |
| --- | --- | --- |
| Roof A (2560, 2560) | 8362 | segroute25's a2: from (-275, 2550), R2+TRIANGLE held, aimed by L1 / R1 |
| C's part | ~8720 | hunted near (-3200, -2300) (it wakes and walks to the player) |
| Roof C (-4610, -2903) | 9036 | from (-1043, -2323) facing C, R2 then R2+DOWN steps to pitch -168 (6-pass holds; a hold under 6 releases R2 and resets the pitch), R2+TRIANGLE held: the beam (64 segments of 59 from ~70 ahead at y -113) clears the roof slab's east edge. Sensitive: x -1060 and -1020 hit, -1000 missed in yaw |
| B's part | ~10620 | killed on the ground near (2655, -2300), then the climb to the ledge (3065, -337, -2330) by a fixed press sequence |
| Roof B (4096, -813) | 10650 | on the ledge with the part gone, R2 locks B (pitch -85 from the lock) and turns the player to it (yaw 2437); R2+TRIANGLE 12. While the part lived, R2 turned the player to the part instead |
| A's part | 11004 | the last record, hunted from (-300, 2560); the same pass both in-use words are 0 and flags 0x66 and 0x616 are set (probe) |
| The door | 11916 | two door objects open at (4608, 0, 2432) and (4608, 0, 2688) (probe on the door's effect); walking east into the gap does not transfer, CIRCLE facing east does: area 3 at (0, -1, -819) |

End at pass 12250: stage 29 / area 3, (0, -1, -627), HP 69. The release check passes 164/164 on the committed tip 13ec5a2d3 (`build/pc/release-check/run-rt0y5t7v/`, its `results.json` revision `13ec5a2d39313da8288d5b73b44820b29b917e74`; the earlier `run-jtk0xk37` ran on an uncommitted tree whose recorded revision is the merge).

**Redux.** The same file on `s0-ch9.mcd`: DIFFERENT, first at pass 5622 (same to 5616): x PC 606 vs Redux 598, z 8934 vs 8933;
1106 of 2041 lines differ, and Redux ends at (1093, -778), HP 16. This is inside the street file's part (segroute22's first
difference was at its 5630 sample, P-S4.4's place); the roofs part is not compared on Redux.

**PC fixes.** None: no PC stop or wrong behaviour was seen on the way.

Open: streets 2 and 3 (st1d entries 1 and 2) are not tried; the chain from the street to the key room is now live, but the city
walk into the street still starts from the forged `s0-ch9.mcd`.

#### Sub-city 1's street 2, and street 3 tried (m7-segroute32-r1)

The chain goes on from street 1's end. Each street's start card is the previous route's end, saved in its key room and forged
(`--save-stage 29 --save-entry N --save-pos`) to the next street's arrival. The release check generates both cards itself:

| Card | Release entry | Recipe | SHA-256 |
|---|---|---|---|
| street 2 (st1d entry 1) | `seg_street2_card` | `seg_street1_card`'s card as card 2, `config/release_inputs/continue_card2.press` then `config/pc_play_seg_subcity_roofs1.press` without its first 6 presses (its own Continue from card 1), then `config/pc_play_seg_subcity_key1room.press` (m7-segroute38-r1: key 1), saved at pass 12240 in area 3, entry 1, pos 512,-1,8960,0 | `f2a8a311cf47fc695effad8e6e84be68c17b2df504f614df0db275f181dc1467` (segroute32's recipe without key 1: `32e3006b...`) |
| street 3 (st1d entry 2) | `seg_street3_card` | `seg_street2_card`'s card as card 2, the Continue file, then `config/pc_play_seg_subcity_street2.press` without its first 6 presses, then `config/pc_play_seg_subcity_key2room.press` (m7-segroute38-r1: key 2), saved at pass 8000 (was 7700) in area 4, entry 2, pos 512,-1,5376,0 | `d1a32525e71c1998e0aad70d07a3cb4bbe4cb68d468ec606ccd9682cb6d5a698` (segroute32's recipe: `8e25908a...`) |

`pc_game --save-card` refuses card 1, so a chained generator loads its source as card 2. The Continue file chooses card 2 in the
card chooser (`DOWN`). The release check's `{file, skip}` drops the route file's own Continue presses. Hand-made cards from the
same recipe are byte-identical to the release check's.

**Street 2** (`config/pc_play_seg_subcity_street2.press`, 297 presses, from the street-2 card as card 1). It was made live with a
doorroute walker: a kite leg holding R2+TRIANGLE at 700..1600 from the nearest 0x57/0x67 record; a walk to (800, -4800); a short
kite; then the door.

| Step | Pass | How |
|---|---|---|
| Records | 5598, 5706, 5784, 6456, 6534, 6666, 6762 | the kite leg (the beam) |
| Pools empty | 6762 | flags 0x67 and 0x617 set the same pass (probe) |
| The door | 7638 | south, at z -6656: two outer door objects at x 384 and 640, two inner ones at z -6926. The player stops at (512, -6864) and presses CIRCLE facing yaw 0: area 4 at (0, -1, 819). x 384 hits the door post; z -6550 and -6757 are too shallow |

End at pass 7650: stage 29 / area 4, (0, -1, 819), yaw 0, HP 52. The new chain's release entries (`seg_street1_card`,
`seg_street2_card`, `seg_street2`, `seg_street3_card`) pass 4/4 (`build/pc/release-check/run-048gl269/`).

**Redux.** The same file on the street-2 card: DIFFERENT, first at pass 5436 (same to 5430): x PC 632 vs Redux 612. 368 of 1275
lines differ, and Redux ends at (-4319, 5914), HP 68. This is right after the street's start, the same class as street 1's 5622
(P-S4.4); not investigated.

**Street 3 (open).** The pools at arrival: a pool-2 kind 0x14 record (life 2560, the train) that drives a fixed loop round the
street (x 512 north to z 4608, east to x 10752, south to z -5632, west). It pulls two kind-0x48 cars (life 768), a 0x59 child
(life 0) and a pool-1 0x37 (life 672). Kind 0x03 records (448) spawn and multiply. The door is east, at x 5120 (outer objects
z -640 and -384, inner ones x 5390).
- The train takes damage only while f0C bit 1 is clear (st1d `func_80100920`). Its step `func_80100E58` counts the pool's
  0x37 and 0x03 records. While that count stays below 8 or 9, a counter at sub +0x4E rises; at 0x3C the train runs its
  `D_80114A94` steps. One of them, `func_80101F08`, clears bit 1 on an animation event. That count was never kept low.
- A car takes damage only while f0E bit 1 is clear (`func_8010AF10`), and only through its hit word at +0x328. That word belongs
  to a radius-70 sphere on joint 7, about 290 above the ground (joint 7 y -412, +0x78). The front car (record 1) stays armoured.
  The rear car (record 2) opens for about 90 passes of every 200 (f0E 0x08, then 0x10).
- What was tried, with no damage to the train or the cars:
  - TRIANGLE, R2+SQUARE and R2+TRIANGLE kites on all foes (5,600 passes).
  - Hunts on the rear car with the beam and with the buster.
  - A ride-along that fires R2+TRIANGLE pitched 2..10 R2+DOWN steps only while the rear car is open.
- The 0x03 records die to the beam, but the player loses about 30 HP a minute to the train and cars; ride-alongs die by about
  pass 7100. segroute18 also died here (pass ~6300).

Open: street 3. Next: hit the rear car's raised joint-7 sphere during its open windows, perhaps from a ledge or roof (as roof B
in street 1); or keep the 0x37/0x03 count below 8 for 60 passes, to see the train stop and open.

**PC fixes.** None: no PC stop or wrong behaviour was seen.

#### Street 3: the armour is the game's, and what opens it (m7-segroute35-r1)

**Redux, same card and presses.** The street-3 card (`seg_street3_card`, SHA-256 `8e25908a...`) with a test file that is not
committed: the six Continue presses of `config/release_inputs/continue_card2.press`'s card-1 form (`cd:9+400 START`, `cd:9+700 DOWN`,
`cd:9+800/1100/1300/1500 CROSS`), `cd:12+321 UP,12` (the player stops at (512, 4992), facing south down the track), then
`cd:12+K SQUARE,4` (the buster) for K = 360, 372, ... 2400. Both sides dump the same fields every 2 passes (the PC through a local
`jev_link.c` probe, since reverted; Redux through `jev_run.run_probe(watch=..., wwatch=...)`): the train (pool 2, `D_800C3580`
record 0, kind 0x14), the cars (pool 1 records 1 and 2, kind 0x48, not pool 2 as the segroute32 text implies), every pool-1 record's
kind and life.
- Same to pass 6262: positions, lives, and the armour bytes. The train's f0C keeps bit 1 set throughout (0x02/0x03). The front car's
  f0E is 0x02 or 0x06 throughout. The rear car's f0E cycles 0x22, 0x02, 0x0A, 0x08, 0x10, back to 0x22.
- **Result: the armour is the game's.** Redux has the same bytes, and neither side damages the train or the cars with this file.
- **First difference, pass 6264:** the 0x03 record 8 has life 268 on the PC and 358 on Redux, so the PC's buster hit lands 2 passes
  sooner. The same thing happens at 6276/6278. At 6342 the PC lands a hit that Redux never does. The presses go down on the same
  passes on both sides (all 178), and the record's position is the same until the hit, so the difference is in the shot or the hit
  test. The player's first difference (6398, knockback) follows from it. This may be the same class as P-S4.4 and street 2's 5436;
  it was not investigated (see the P-S4.4 row).

**What opens the rear car.** Each pass, st1d `func_80100E58` (the train) counts the pool-1 records of kind 0x37 and 0x03. While
that count is below the threshold at train sub +0x5C, the counter at sub +0x4E goes up by one.
- The threshold is 7 at the start. It becomes 8 once the rear car is dead (the car's death writes -1 into the train's f0E) and 9
  once the front car is dead (f0D).
- At 60 the train stops, runs `D_80114A94`, and opens the rear car: f0E goes 0x0A, 0x08, then 0x10 for about 84 passes (animations
  3 and 4, `func_8010B5D4`). Then the counter starts again from 0.
- With 7 small records alive, the counter stays at 0. The train never stops again, and the rear car stays shut. That is what
  segroute32's runs saw after the first minutes.

**What damages the rear car.** The car has four hit groups (+0x320, +0x328, +0x330, +0x338). Only +0x328 takes damage, and only
while f0E bit 1 is clear. Every other hit, and a hit on +0x328 while the car is armoured, just plays sound 0xA3 (`func_8010AF10`).
- The buster hits +0x328 from about 730 behind the stopped rear car. A live run (pass 6102, the player at (72, 1762), the car at
  (427, 2400)) took the car from 768 to 678, 588 and 498, three hits in one window. Each hit also takes 90 from the train (2560 to
  2290).
- From about 376 to 604, at the side, the same shots hit the armoured body (+0x320).
- So the rear car needs 9 buster hits, about 3 windows. Its death also raises the threshold to 8. What the train does after that
  was not reached.

**Walker runs (not cleared).** Runs `m1`..`m4` in `build/pc/segroute35/` combined three things: killing the 0x37/0x03 records to
keep the count low, following the point 740 behind the rear car, and firing in its windows. All of them died between passes 6400
and 7200, with no more car hits. The damage comes from walking into the train or the cars, and from 0x03 records closing to within
about 200. The level buster shot misses the 0x03 records at close range; in the test file it hit them at about 600 to 700. The
standing test file kept HP 96 until pass 6800: there the 0x03 records walked into the buster fire.

Open: street 3 is not cleared, and there is no route file. Next:
1. A route that keeps the 0x37/0x03 count at 6 or less. For example, stand still and fire, as in the test file, while the train
   loops.
2. Then reach the point about 730 behind the rear car before its window (the counter at sub +0x4E is above about 40) without
   crossing the track.
3. 9 buster hits on the rear car. Then watch the train (f0C bit 1, `func_80101F08`) and the front car.

**PC fixes.** None. The hit-timing difference above is a candidate, not yet investigated.

#### Street 3 cleared by inputs (m7-segroute37-r1)

**Route.** `config/pc_play_seg_subcity_street3.press` (861 presses, its own card-1 Continue; release entry `seg_street3`, from the
`seg_street3_card` card). Made live with a local walker (`build/pc/segroute37/live3.py`, not committed) over segroute35's pool probe
(local, reverted), then each pass moment rewritten as its `cd:N+K` moment and replayed.
- **Controls.** The d-pad strafes and walks without turning (yaw stays fixed); L1/R1 turn, faster the longer they are held (R1 for
  12 passes: about 300 units). So the walker turns once and then strafes.
- **Getting behind the train.** From the arrival (512, 5376) south to z 4200, west to x -608, south to about 900 below the rear car,
  then a turn to face north. This passes the train about 1,100 to the side, with no damage.
- **The cars and the train.** The walker holds a point 730..900 behind the target (the rear car behind the front car; then the front
  car behind the train; then the train behind its own motion), faces it, and fires the buster (SQUARE) while the target is open
  (car f0E & 0x18; train f0C bit 1 clear). Rear car down at pass 6552, front car 7440, train 8442 (pool 2 empty at 8544). HP 86 to 82
  through all of it: the small records chase the player only while the train stands, and the train keeps moving between windows.
- **Life (the brief's item 1).** The walkers of segroute35 died to contact with the kind-0x37 records (life 672; 4 to 10 HP a touch,
  several touches a second when pinned against the north wall at z 5343) and to 0x03 records within about 300. The cars drop one small
  record at the start of each open window (where the car stands), so a run that takes many windows grows its count. What kept the
  margin: staying with the moving train, the special weapon (TRIANGLE) on a small record ahead or near (it kills 0x03 records in one
  burst), and hunting only when the count stops the train (count at the threshold: 7, 8 after the rear car, 9 after the front car).
- **The last records.** After the train, four kind-0x37 records were left far off (west side and the south corridor). The walker went
  round the street by waypoints ((-7300,-5300), (-7300,3800), (512,4300), (512,-1000), then (512,-5300), (3000,-5300)) and killed each
  with the special weapon within 1,100. Pool 1 empty at 10824; flags 0x68 and 0x618 at 10830 (st1d `func_801118E0`, as street 2). HP 31.
- **End:** pass 10900, (471, -1, -3912), HP 31, area 2.

**Not walked: the door.** The door is east (x 5120). A walk east at z -492 stops at x 4819, and CIRCLE there facing yaw 3072 does
nothing (no message, no area change, 790 passes). Street 2's door took CIRCLE beyond its outer objects; here the stop is about 300
before them. Next: find the opening (z between -640 and -384 was tried only at -492) or what blocks at x ~4820, then key room 3.

**Release check.** The 4 checkpoints are at 6600 (rear car down), 7500 (both cars down), 8544 (pool 2 empty) and 10830 (flags set).
All entries PASS 168/168 on c6f376998 (`build/pc/release-check/run-4jwqw1qu/`).

**Redux, same card and presses.** DIFFERENT, first at pass 6432 (same to 6426 on x, y, z, yaw, HP, stun and `rand_calls`, sampled
every 6 passes): yaw PC 1176 vs Redux 1208, just after two `R1,4` turn presses (6420, 6426). 745 of 917 lines differ. Redux then
leaves the route (HP 46 at 7500 against the north wall) and reaches game over (gmode 9) by 8544. It looks like the P-S4.4 class (a
press acting one pass apart) and was not investigated. Dumps: `build/pc/segroute37/rx2/` (Redux) and `pc2/` (PC).

**PC fixes.** None: no PC stop or wrong behaviour was seen.

#### Key room 3, the three keys live, and out to stage 8 (m7-segroute38-r1)

**The east door (the brief's item 1).** A local probe (`jev_link.c` state line, reverted) listed the pool `D_800BF118`'s door
objects in street 3: an outer pair (f03 0) at (5120, -640) and (5120, -384) and an inner pair (f03 2) at (5390, -640) and
(5390, -384). Their table is st1d `D_80115000`:
- **Lock.** An outer object starts in state 1 (`func_801118E0`) with f0E 0xA when flag 0x68 is clear. It counts f0E down to 0, then
  waits until both enemy pools are empty (`D_800987E8`, `D_80098B20`). No key, switch or timer is involved.
- **Unlock.** Then the outer object goes to state 3 (effect 0x105, flag 0x68; `Stg_tile_restore_tick` puts the door tile back),
  then state 4, which waits on flag 0x5F. In segroute37's end state (pass 10900) both outer objects were already in state 4.
- **The transfer.** CIRCLE at an inner object binds the player to it (PL_WORK f184). The inner object's `func_801118E0` branch
  then sets flag 0x5F and state 6, and `func_80111C1C` moves the player to the entry's key room.
- **The stand point.** Going east at z -350..-540 passes x 4819. At (5343, -536), facing yaw 3012, CIRCLE gives area 5 at
  (-819, -1, 0). Segroute37's stop at x 4819 (z -492) did not happen here. Going west, the door's sill stops the player at x 5169,
  and a jump clears it.

**Key room 3.** Up the steps to (127, -97, 0), facing yaw 3072, CIRCLE at the chest (256, -97, 0): flag 0x539. The room's own door
is the same kind of inner pair at x -864. CIRCLE there, from (-819, 35) facing yaw 1048, returns to street 3 at (5343, -512).

**The three keys in one chain.** Segroute32's street cards had been saved in key rooms 1 and 2 without opening their chests. Two
short files now open them before the saves:
- `config/pc_play_seg_subcity_key1room.press`, after roofs1: CIRCLE from (0, -97, 141) facing yaw 2048, flag 0x537 by pass 12042.
  The save stays at pass 12240; the key-count message closes at 12210.
- `config/pc_play_seg_subcity_key2room.press`, after street 2: CIRCLE from (0, -97, -157) facing yaw 0, flag 0x538 by 7734. The save
  moves from 7700 to 8000; the message closes at 7902.

Street 2 and street 3 replay unchanged from the new cards (all their release checks pass). So the third chest is now the third key.
st1d `func_80112D3C` sets 0x2B and raises the pending chapter 9 -> 10 at pass 11375 (probe: Game_work +0x53 9 -> 10, and +0x52 is 10
once the player leaves the room). The extra CD reads after the raise move the later `cd:` moments, so the walk out was re-recorded
on the new card.

| File | Leg | End |
|---|---|---|
| `config/pc_play_seg_subcity_key3room.press` (112 presses) | street 3's east door, area 5 (11224), the chest (0x539 at 11350, 0x2B at 11375), back to the street (11722) | pass 11730, (5343, -1, -512), HP 31, chapter 10 |
| `config/pc_play_seg_subcity_street3_out.press` (66 presses) | west at z ~-390 (a wall shuts z -512 at x ~3550), north along x ~600, CIRCLE at street 3's north door from (498, 5567) facing yaw 2068 | stage 8 area 0 at (6784, -1, 768) at 12130; pass 12300, HP 31 |

Street 3's door list (scratchpad 0x50 at run time) has one entry: (512, 0, 5648), angle 2048, flags 3, destination (6784, 768,
angle 3072). That is the stage-8 door the sub-city was entered by. Stage 8 area 0 holds 11 pool-1 records at the arrival.

**Release check.** New entries `seg_key3room` and `seg_street3_out`. The `seg_street2_card` and `seg_street3_card` recipes take the
key-room files (cards `f2a8a311...` and `d1a32525...`; table above). All entries PASS 170/170 on 39a4906f8 (`build/pc/release-check/run-dyac0zgn/`), the cards with the SHA-256 above.

**Redux, same cards and presses** (each card as card 1, the route files with their own Continue, 6-pass samples from 4900):
| Card | Files | First difference | Dumps |
|---|---|---|---|
| `seg_street1_card` | roofs1 + key1room | 5620 (same to 5614): x PC 606 vs Redux 598, z 8934 vs 8933; 1105 of 1224 lines differ | `build/pc/segroute38/rx1/`, `pk1/` |
| new `seg_street2_card` | street 2 + key2room | 5434 (same to 5428): x PC 592 vs Redux 572; 426 of 517 differ | `rx2/`, `pk2/` |
| new `seg_street3_card` | street 3 + key3room + street3_out | 6424 (same to 6418): yaw PC 1136 vs Redux 1128; 981 of 1234 differ | `rx3/`, `pk3/` |

Each split lies inside the earlier street file, at the same place as before (street 1's 5622, street 2's 5436, street 3's 6432 at
the older sampling), so Redux never reaches the new legs. These are the P-S4.4 class (see its row); not investigated.

**Forged steps left (8 -> 11).** The chain's start (`seg_street1_card`: chapter 9, the maingate loadout, flags 0x2A, 0x55, 0x2EB,
0x56), the positions between the streets (each card forges the next street's arrival), and the way from stage 8 back to the Main Gate.
segroute18's `seg18-lv-mg2` route still plays the 10 -> 11 win from its own forged card.

**PC fixes.** None: no PC stop or wrong behaviour was seen.

#### Chapter 10 -> 11: what it asks, and stage 8 toward the Main Gate (m7-segroute41-r1)

**What chapter 10 asks (from the code).** Chapter 10 is current once segroute38's chain has raised the pending chapter (st1d
`func_80112D3C`, 0x2B). st1a picks its per-area handlers by chapter (`func_8010098C`: `D_8012E8DC[chapter][area]`); chapters 8, 9
and 10 share the row `D_8012E854`, so the Main Gate behaves in chapter 10 as in 8 and 9, except that area 0's `func_801009E0` acts only
in chapter 8. The one 10 -> 11 writer is the arena win:

| Step | Stage / area | Record / writer | Condition |
| --- | --- | --- | --- |
| Way in | st09 area 1 door 5 (lock 0x0D) -> stage 26 area 0 at (-5120, -1, 2304), north of the shutter | door list `D_8011DAAC[1]` | the shutter opens on flag 0x56 (segroute12/14); 0x56 is on the chain's forged start card |
| Front half | stage 26 areas 0 -> 5 -> 4 -> 3 -> 1 -> 2 | doors 0x8001 / 0x8003 / 0x8002; area 1's key shutters | the keys 0x537..0x539 (flags 0x5A..0x5C at the shutters, segroute15) |
| Intro | area 2's wall object at (479, -817) -> areas 14, 10, 13, 15 | `func_80127AE4` | flag 0x57, scene 0x44 |
| Phase 1 | area 15, the boss | the boss's death sets 0x58 (`text_80117BCC.c`, actor f04 0x3F); area 15's `func_80100CD4` case 1 | 0x58 set: `func_8001DA8C(0x58)` sets it again (it stays set), scene 0x45 |
| Phase 2 | area 15 again (boss life 16384) | `func_80100CD4` case 2 | 0x6C set: `func_8001DA8C(0x6C)` sets it again (it stays set), `func_8001D854(0x10)`, scene 0x46 |
| 10 -> 11 | area 15 | `func_80105598` (`D_80130514[2]`) | waits for `D_80098A72 == 0`, then `func_8001D974`: pending 11; transfer to stage 27 / area 1 |

`func_8001DA8C` sets a flag (`Sce_flag[n >> 3] |= 0x80 >> (n & 7)`; `src/main/game_80017618.c`); neither case clears one. The phase is chosen by `func_80100CD4` case 0 on each entry to area 15: 0x58 clear -> case 1 (phase 1); 0x58 set and 0x6C clear -> case 2 (phase 2); both set -> nothing (0xFF). So 0x58, set by the boss's first death and kept set, is what sends the next entry to phase 2. (segroute41 review fix: an earlier version said these cases clear the flags.)

segroute18's gdb trace on `_to_ending` saw `FLAGSET 0x6c chapter=10 pending=10`, then the raise to 11.

**Stage 8 toward the Main Gate.** Stage 8 area 0's door list (`D_801127DC[0]`) has door 0 to Downtown. Downtown's door 8 leads to the
underground ruins (st09 area 2). From there st09 area 2's door 1, area 0's door 1 (0x8003) and area 1's door 5 lead to stage 26 at the
arrival above. Every door was taken by inputs except area 1's door 5.

| File | Card | End (PC replay) | Redux, same card |
| --- | --- | --- | --- |
| `config/pc_play_seg_stage8_ruins.press` (764 presses, `cd:N+K`) | `seg_stage8_card` (below) | pass 10088, st09 area 1, (-4552, -1153, 6422), HP 76 | DIFFERENT, first at pass 5106 (same to 5100) |

The walk (doorroute legs; arrivals):
- stage 5 at (-6144, 3584), pass 5330
- st09 area 2 at (6016, 5888), pass 7796
- area 0 at (18048, 6400), pass 8156; the robots there take 18
- area 1 at (-768, 7040), pass 9242
- the west room, pass 9986: CIRCLE at area 1's west local doors 6 and 7, from (-2720, 6400) and (-3744, 6400) facing yaw 1024. The
  room spans x -5600..-4130, z 4640..7650.

Area 1's arrival room is shut at x ~430 and z ~5665. A random explore of the west room (two seeds, 1,800 steps each) found no way on.
It did not reach the lower local doors 8 / 9 (y -1536) or the east doors 10 / 11, so door 5 (9984, 0, 6400) is still open. Next: the
west room's floor (the y -1234 / -1260 dips at its south and east edges look like a stair down), or `stage_collision.py` on a private
snapshot of area 1.

**The card.** `seg_stage8_card` runs `seg_street3_out`'s chain from card 2. It saves at pass 12296 at the chain's real arrival:
stage 8, area 0 (`--save-entry` is the area byte), (6784, -1, 768), yaw 3072. SHA-256
`52a336296adc8ff17bdb7507f3f4575f61e771053fc2b91ab1394351c133b4d2`. It is a tool save, not a save point the game offers there. Its
Continue refills life from 31 to 96, since a load sets life from `life_max`. That refill is a survey prerequisite, like the chain's
forged start.

**Redux.** At pass 5100 the PC has finished CD read 12 (cd=12) and Redux has not (cd=11). The player takes control a pass earlier on
the PC, and its first walking steps differ from 5106 on (x PC 6912 vs Redux 6880). 793 of 1,681 lines differ, and Redux ends in
Downtown. This is a load-phase split of the P-S4.4 kind (a pass early on the PC). It was not investigated.

**Forged steps left (8 -> 11).** Those of segroute38 (the chain's start card and the street arrivals), plus the stage-8 card's life
refill. Not walked yet: st09 area 1 to door 5, and stage 26 from the st09 arrival to the win. `_front2`, `_front3` and `_to_ending`
play those parts from their own forged cards.

**PC fixes.** None: no PC stop or wrong behaviour was seen.

### Into the Main Gate by inputs, and the arena's life gap (m7-segroute43-r1)

| Segment | Start | Verified end |
| --- | --- | --- |
| `config/pc_play_seg_stage8_maingate.press` (4,348 presses, all `cd:N+K`; release entry `seg_stage8_maingate`) | `seg_stage8_card` | Pass 35342, stage 26 / area 2 at (5888, -4480), HP 17 |

**Door 5 is the Main Gate's way out, not the way in.** St09 area 1's door 5 (9984, 0, 6400) sits at the bottom of a ramp corridor
(z 6144..6400). The corridor runs east from x ~512..2048 at y -1153 down to y ~0 at x 6656 and above, and its west end is a solid wall
(x ~430..561) beside the arrival room. Walking east into door 5 from inside the corridor moves the player to stage 26 at (-5120, -1,
2304) with no CIRCLE, and lock 13 does not stop it. These places do not reach the corridor:
- the west room
- the upper level (y -1536)
- the ring room and door 11 from the forest
- the corridors past door 10 (they loop over x -2560..2047, z -5632..5119, door 2 to area 4)

Forty buster shots at the west wall do nothing, and its alcove (x 512..1280, z 5632) is a dead end: CIRCLE there does nothing in all
four facings. So the route goes in the way segroute14 and segroute20 found: st12's door 1 to area 9.

**The route.**
- From stage 8 the route repeats seg_stage8_ruins' legs to st09 area 0. Area 0's door 0 (lock 0x7E1 clear; CIRCLE facing yaw 2048
  from (17152, 5088)) leads to the forest. That forest is stage 0x1B, built from the st03 overlay: `D_8011D542` is 0x1B from
  chapter 7 on.
- Next comes segroute20's chapter-8 path: the forest's door 1, st04, st05 and st19. A breadcrumb route was cut from its trace, and
  each door CIRCLE was snapped to the decoded door list.
- St19's door 2 needs UP+LEFT, then CIRCLE (segroute20 waited about 1,000 passes there). St12's door 1 leads to area 9.
- Areas 9, 8, 7, 6 and 5 are crossed by walk-in doors. Area 5's door 1 leads east to area 4, and area 4 leads to area 3.
- Area 3: a KITE leg under `walk --foe-sel 0x43` (TRIANGLE held, aimed to within 22) kills both turrets (life 640 each) from
  (-2203, -22257) with no life lost. Firing from (-1400, -22272), segroute15's spot, cost 20.
- Door 0 (0x8003) needs CIRCLE facing yaw 1024 at (374, -19135). A CIRCLE at yaw 1892 does nothing.
- Area 1 replays `_front3`'s area-1 presses (from `cd:13+88`) with each CD read index raised by 26. This chain's reads 39 onward are
  that file's 13 onward, and within-stage area changes read nothing. The three key shutters open with CIRCLE + Yes; the keys
  0x537..0x539 were won live on this chain (segroute38). Then come the box's scene, the guard and door 0x8002.

**The life gap.**
- The card's Continue gives 96.
- The chain arrives with 82 at the forest, 79 at area 9, 53 at area 5, 29 at area 3 and 17 at area 2.
- Area 7's and area 5's hits (18 and 24) come while walking. Three other area-5 paths were tried: two died, and one kept 33 but
  did not reach area 4.
- `_front3`'s area-2 presses on this chain match its path for about 1,200 passes. Then one 15-point flyer hit (pass 37010, at
  (-1841, -2827)) and the next one kill the player. Shifting area 2's presses by 2, 6 or 12 passes does not help.
- The arena's known win does not fit the chain's life. On its forged card (96), `config/pc_play_seg_maingate_win.press` drops to 8
  in phase 1 (12 or 16 a hit, passes 9564..10272), and `_phase2_win` ends at 0 (the retained probe: HP 96 at pass 9000, 8 at 10272,
  0 at 12768; HP 0 there is not a death). So the known method's observed full-arena budget is 96: phase 1 costs 88 and phase 2 the
  other 8. About 89 is a phase-1 estimate only; the least life that wins both phases was not measured (no lower-budget replay). The
  chain has 17 before area 2.
- So 10 -> 11 does not land live. Ways forward: arrive with life near the observed 96 (a refill on the way, not traced), or a
  method that takes less damage in the arena; no pre-arena loss figure is established as affordable.

**Ending legs.**
- `_front2`: not used. The chain comes in from area 9 and joins its path at area 5's east door (areas 4 and 3).
- `_front3`: area 3 replaced (turrets by the walker), area 1 replayed exactly, area 2 first differs between 1,200 and 1,668 passes after
  the arrival (passes 36542..37010): the player is drawn off its line before the hit.
- `_to_ending`: not reached.
- No forged card is retired.

**Redux.** Same card, same presses: DIFFERENT, first at pass 5102 (the same to 5096). The first difference is `rand_calls` alone (PC 4, Redux
0). The first difference outside it is at 5108 (x PC 6976 vs Redux 6944, z 648 vs 668). 5,017 of 5,071 state lines differ, and
Redux ends in Downtown (stage 5). This is seg_stage8_ruins' load-phase split (P-S4.4 kind), on the same card. It was not
investigated. Logs: `build/pc/segroute43/pk/` (PC), `rx/` (Redux).

**PC fixes.** None: no PC stop or wrong behaviour was seen.

### Life before the arena, and the arena's first phase won live (m7-segroute45-r1)

| Segment | Start | Verified end |
| --- | --- | --- |
| `config/pc_play_seg_stage8_arena.press` (5,193 presses, all `cd:N+K`; release entry `seg_stage8_arena`) | `seg_stage8_card` | Pass 48930, stage 26 / area 15 (the arena), HP 0, the boss's second phase (life 16384) |

**Life sources at chapter 10** (the chain's card, read with `story_card.py`'s helpers; prices from the user's `ROCK_NEO.EXE`).
- Max life 96 (the life item 0x523 owned), damage cut 3 owned (0x53A..0x53C). The Energy Canteen (0x524) is not owned
  (Game_work +0x7C/+0x7D = 0/0).
- The support car (Data's Energy Charge, the save point) is not parked anywhere: Game_work +0x78..+0x7A = 0, 255, 255.
- The Junk Shop (st04 area 1, behind area 0's door 2) sits beside the chain's st04 walk. At chapter 10 its Item list is Life
  Gauge, Energy Canteen, Shield Repair and Defense Shield. The gauge's price comes from the maximum (`D_8008FD3C[0x85 - (0xA0 - max) / 16]`):
  1000 zenny at 96 and 3000 at 112 on the shop's screen, then 5000. Each buy adds 16 to the maximum and refills life to it. The canteen costs 650
  and comes full (3/3; "Refill canteen" answers "It's already full!").
- The chain arrives with 4,900 zenny: two gauges (96 -> 112 -> 128) and the canteen fit, with 250 left.
- On the way: one pickup in area 1 (+8). Roll and the Flutter are not on this route.
- So the most life this chain can bring is 128 plus the canteen's charge (19 -> 64 in the arena, so 45 here).

**The route.**
- Presses 1-996 are seg_stage8_maingate's. The detour into the shop, the purchases and the way out by area 1's door 0 are by hand.
  The talk needs CIRCLE facing yaw 0 at (-32, 304). The menus need CROSS once to finish each line before the choice.
- The shop changes the CD read count (its doors read), the timing and `rand`, so segroute43's open-loop presses drift in st19. From
  st05 the route is walked live again:
  - segroute43's breadcrumbs to area 5, with `--no-fight`. With the hit burst on, the player stops to shoot in area 8 and loses 76.
  - Area 5: south, east along z ~-11000 and north on x ~545 to walk-in door 1 (768, -8960).
  - Area 3: segroute43's turret leg.
  - Area 1: front3's area-1 presses (CD read index +30). They match segroute43's chain until a 0x3D foe beside door 0x8002 pushes the
    player off them. A KITE leg with the beam follows (the foe lives), then the door by hand.
  - Area 2: crumbs from front3's own replay (`build/pc/segroute15/rp3-final`).
- `doorroute`'s CIRCLE leg turns at most 30 presses (about 1,200 yaw units), so a door that needs more turning gets a hand-made
  L1/R1 hold first (L1 held turns about 72 a pass after a short ramp).
- Life on the way:

| Place | HP |
| --- | --- |
| st04 arrival | 82 |
| leaving the shop | 128 |
| Main Gate area 9 | 123 |
| area 5 | 113 |
| area 3 | 77 |
| area 1 | 67 |
| area 2 | 55 |
| the arena | 19 |

  segroute43 had 17 at area 2.

**The arena.**
- START / Special Items / Energy Canteen / Yes takes life from 19 to 64.
- Then L1+R2+TRIANGLE held every 6 passes, as in `_win`: the beam sweeps round with the turn.
- The boss's life goes 10240 -> 0 at pass 46746. The player goes 64 -> 0 (hits of 12 or 16 at 46164, 46248, 46356, 46566, 46668).
- The scene follows (areas 2, 11, 2, 11), and the player is back in area 15 at 48900 for the second phase (boss life 16384).

**The gap (second phase).**
- At HP 0 the second phase's first hit kills: HP -72 at 48984, then GAME OVER. A KITE leg (`near` 1200, `turn` 700, TRIANGLE held)
  starting at 48912 does not avoid it.
- `_phase2_win` won from HP 8: its first hit takes the player to exactly 0, and the KITE leg wins at 0.
- So the chain needs life left after the first phase.
- Twenty runs were tried: the sweep's start delayed 0..8 steps, the turn to the other side, or another sweep from pass 46350
  (no turn, R1, or the d-pad added). All kill the boss at 46740..46800 with HP 0 or die. The hits at 46566 and 46668 always land.
- Arrival HP is not post-canteen HP (segroute45 review fix). The canteen counts in 16s (`func_8005F3D0`): a charge too small for the
  shortfall sets life to `(life & 0xF0) + count * 16` and empties it. So with count 3 any arrival HP from 16 to 31 becomes 64; arriving
  with one more HP, or without one 12-point hit, adds no fighting life under this schedule (canteen first, then the same hits).
- Holding that schedule and the five phase-1 hits (64 in all) fixed, arrival must reach at least 32 (13 more than 19): 32 -> 80 after
  the canteen, 16 after the hits. That threshold is derived from the code, conditional on the hits staying the same; a changed route
  and the second-phase win are not verified. The requirement that stands: positive life entering the second phase.
- The big losses on the way are area 5 (36), area 2's flyers (36), area 1 (12) and area 3 (10). Changing any of them changes the arena's
  `rand`, so the first phase must then be checked again.

**Ending legs.** Not joined: the second phase is not won. `_to_ending` still plays from its own forged card. No forged card is retired.

**Redux.** Same card, same presses, to pass 48930: DIFFERENT, first at pass 5106 (the same to 5100): x PC 6912 vs Redux 6880,
z 688 vs 708. 7,267 of 8,155 compared state lines differ, and Redux ends in Downtown (stage 5, HP 90). This is the same
stage 8 load-phase split as segroute43 (P-S4.4 kind), in the presses this file shares with it. It was not investigated.
Logs: `build/pc/segroute45/fc/` (PC), `rx/` (Redux).

**PC fixes.** None: no PC stop or wrong behaviour was seen.

### The arena's two phases won live, chapter 11 and the ending by inputs (m7-segroute47-r1)

| Segment | Start | Verified end |
| --- | --- | --- |
| `config/pc_play_seg_stage8_ending.press` (5,629 presses, all `cd:N+K`; release entry `seg_stage8_ending`) | `seg_stage8_card` | Pass 82100, stage 1 (the title), after the arena won (both phases), stage 27, the ending (stage 30) and the epilogue (stage 21) |

**The canteen schedule (from the code).** The canteen (`func_8005F3D0`) can be used from the START menu at any time in the fight
(the item's flag 0x524 is all it checks). It counts in 16s: a charge smaller than the shortfall sets life to `(life & 0xF0) + count * 16`
and empties it. A larger one fills life and keeps the rest. Each use wastes `life & 0xF`, so all of its life comes from the units. Life
lost is not nominal damage: a hit that starts at positive life and would end at or below zero clamps to 0 (`Player_hit_react`,
`src/main/game_8003BE40.c`, the `life > 0` arm); only a later hit starting at 0 goes below zero. So no budget follows from the
observed losses alone:
- canteen first (as chosen): the canteen counts in 16s, so arrival must reach 32 for life after phase 1 with segroute45's phase-1 hits;
- canteen held: with the same phase-1 hits, `19 -> 7 -> 0` (clamped), canteen `0 -> 48`, then `48 -> 32 -> 20 -> 8` is possible by the
  code, and `_phase2_win`'s method won from 8. That schedule is untested (no replay of a use at 0 mid-fight, its timing or hit sequence),
  so it is neither shown nor ruled out.
Used: the canteen on arrival, as before.

**More life on the way (area 2).** The chain lost 36 in area 2 because its own crumbs waited at doors 1 and 2, where the kind-0x1A
flyers hit a player who stands still. `_front3`'s own area-2 presses (CD read index +30) cross with 12 lost. Moving every `cd:62` press
6 passes later crosses with no flyer hit and an energy pickup (55 -> 52 -> 68 -> 56). Later shifts (12..36) stall at door 4, and
earlier ones (-6, -12) are hit down to 19 or 1. A live walk from pass 40400 then reaches the intro wall (CIRCLE facing 3176), and the
intro starts at 40736 with 56.

**The arena.**
- The canteen: 56 -> 96 (as the code says).
- Phase 1: `rand` differs from segroute45's run, so the same sweep is hit more often. 16 variants were tried (L1 or R1 turn, start
  delayed 0..7 decisions). Two won: delay 2 (8 left) and delay 5 (32 left: hits 12, 12, 16, 12, 12). The scene follows and the player
  is back in area 15 at 47790 with 32.
- Phase 2: 8 KITE variants were tried from 32 (`near` 800..2000, `turn` 400..700, TRIANGLE held). With `near` 1500 and `turn` 700
  the boss's life reaches 0. The player goes 32 -> 12 -> 0 (HP 0 is not a death, as in `_phase2_win`). The other seven die with the
  boss at 8448 or more.
- An earlier try with front3's presses unshifted (arrival 43, 80 after the canteen) won phase 1 with 12. Its phase 2 died in all 17
  variants (KITE and the sweep; two hits kill, the boss at 4352 at best), which is why the extra life mattered.

**Chapter 11.** Scene 0x46's areas (13, 12, 15, 13, 12, 14, 15, 16, 2, 16, 2), then stage 27 (st1b) area 1 at pass 57514. The only
transfer there is `func_80105598`, after `func_8001D974` raises the pending chapter 10 -> 11 (table in "Chapter 10 -> 11", above). The
stage-27 scene and Roll's question then behave as `_to_ending`'s chapter-11 run (below). The chapter byte itself was not read: the
save generator (`--save-at`) refuses `--card1`, which this chain's Continue needs.

**The ending legs.**
- `_to_ending`: joined. segroute9's stage-27 legs (CIRCLE facing 2303 at (-3400, 466), Roll, first choice) run live from pass 61820.
  Then stage 30 (st1e) at 62932, stage 21 (the epilogue) at 76996, the title (stage 1) at 82090. First difference against its own
  replay (`build/pc/segroute9/final-maingate_to_ending`), aligned on the stage-27 arrival: the same to +4284, different at +4314
  (x -3528 vs -3508, z 121 vs 185), the walk's first presses (P-S9.1 kind). The end matches its end (stage 30 at +5418 vs +5424, the
  title at +24576 vs +24594).
- `_front3`: its area-2 presses are on the chain (6 passes later in area 2's second CD read). First difference against its replay
  (`build/pc/segroute15/rp3-final`), aligned on the area-2 arrival: the same position to +78, different at +84 (z -4544 vs -4480),
  the shift. HP differs from the arrival (55 here, 74 on its forged card).
- `_front2`: not joined. The chain enters area 5 from area 6 (st12's way), and `_front2` comes from st09 through area 0. Its retained
  replay (`build/pc/segroute9/front2`) covers area 0 only, so no first difference was computed.
- Retired: `seg_maingate_ch10_card` with `seg_maingate_to_ending`, and `seg_maingate_ending_card` with `seg_maingate_ending` (forged
  chapter-10 and chapter-11 cards). The chain now plays both of their stretches live from `seg_stage8_card`. Their press files stay as
  evidence. `_front`, `_front2` and the forged arena cards are kept: the chain does not pass their ways in.

**Redux.** Same card, same presses, to pass 83000: DIFFERENT, first at pass 5104 (the same to 5098): x PC 6848 vs Redux 6816, z 728
vs 748, `rand_calls` 18 vs 12. 12,945 of 13,017 compared state lines differ, and Redux ends in Downtown (stage 5, HP 90). This is the
stage 8 load-phase split of segroute43/45 (P-S4.4 kind), in the presses this file shares with them. It was not investigated. Logs:
`build/pc/segroute47/fc/` (PC), `rx/` and `rx.out` (Redux).

**PC fixes.** None: no PC stop or wrong behaviour was seen.

### Chapter 9 from the terminal: Uptown's story step, and what keeps sub-city 1 shut (m7-segroute49-r1)

From `seg_ch8_terminal`'s end (stage 26 area 0, north of the shutter, HP 27, pending chapter 9) by inputs toward sub-city 1, in one
file: `config/pc_play_seg_ch9_uptown.press` (1,853 presses, all `cd:N+K`; the terminal file's 1,690 unchanged, then 163; release
entry `seg_ch9_uptown`, start `seg_ch8_card`).

| Pass | Where | How |
| --- | --- | --- |
| 22162 | Main Gate area 0 | R1 held 24 (yaw 1944 -> 3060) before walking: standing still near door 2 draws hits from a source with no HUD bar (two walks lost 16 + 4 and died at HP 27 while turning there) |
| 22320 | st09 area 3 (-512, -1792) | area 0 door 2 at (-768, 2304), angle 3072. This stage load copies the pending chapter: chapter 9 current (`func_80015734`; a save at 23150 holds 9 / 9) |
| 22700..22900 | st09 area 3 | its local doors 3 (256, -1280) and 2 (256, -256): CIRCLE facing +z |
| 23010 | st19 area 3 (-3840, -3200) | st09 area 3 door 0 at (256, 1600) |
| 23430 | st19 area 1 (-1280, 0) | st19 door 3 at (-3016, -2752), CIRCLE facing yaw 3072 |
| 23430..27500 | areas 1 and 0 | chapter 9's area-1 handler (st19 `func_80100C6C`) sets flag 0x34 and starts scene 0x41 (no message windows); it ends in area 0 |
| 27640 | st19 area 0 (-3105, -1, -2560), yaw 3072, HP 27 | the file's end |

**What keeps sub-city 1 shut (the exact condition).** St19's door 6 (-512, -48, -3200), angle 2048, to st1d entry 0 is unlocked
(lock slot 6: flags 0x7E0..0x7EF all clear in the save at 23150). The player cannot reach its cell: a closed two-leaf gate stands
across the street at z -3617 (x -2633..-445 walked; frame `build/pc/segroute49/door6-wall.png`), and st1d's street-0 exit puts the
player at (-512, -2, -3456), between the gate and the door (st1d's door table `0x80114858`, entry 0). St19 picks each area's handler
by chapter (`D_80116C20[chapter][area]`; chapter 9's row is `0x80116BF0`). Chapter 9's area 3 (`func_80100D34`) spawns the map
objects 0, 1, 6, 7, 8, 9 when flag 0x52 is set, else 0xA, 0xB, 6 (`func_8001E20C`): the gate is in the second set. Flag 0x52 has one
writer, st19 `func_8010720C`, a record's end step after its countdown (sound 0xA4). Chapter 9's area-0 handler (`func_80100B2C`) with
0x34 set calls `func_8001E068` and `func_8001E460(0, 1, 0)`, waits for 0x52, then scene 0xD and scene 0x42. Live: about 400 passes
after the scene a HUD record of life 8128 (fm 0x102) comes at the player; at HP 27 the player dies by pass 28350 (GAME OVER, the
title). So the chain is blocked at **flag 0x52: area 0's life-8128 record must be beaten**, with 27 life left from the Main Gate.
- A tool save just before the fight (pass 27600, area 0, 0x34 set, 0x52 clear) refills life on Continue (96), but the fight does not
  start again from it (6,700 passes waited): the record comes from the scene's run-time state, which the save does not hold.
- What would help: more life at the terminal's end (the Main Gate front loses 69 of 96 as walked), the life items before chapter 8
  (below), or a route that reaches st19 with the scene still ahead and a refill in between (the Flutter, a shop; not traced).
- Not done, because of this: the card at sub-city 1, the chain from it through the streets to the title, and the retirement of
  `seg_street1_card` (kept: `seg_street1_big`, `seg_street1_roofs` and `seg_street2_card` start from it).

**The chapter-8 card's forges (for lane6's air battle -> chapter 8).** `seg_ch8_card` = New Game saved at pass 8000, forged to stage
27 / entry 8 / (112, -1, 216), yaw 3072, then `story_card.py --chapter 8 --equipment maingate --set-flag 0x55 --set-flag 0x2EB
--set-flag 0x2A`:

| Forge | What | Earnable before chapter 8? (P22, "Item sources before the uptown boss") |
| --- | --- | --- |
| chapter 8 (current and pending) | st17's 7 -> 8 step | yes: lane6's air battle is that step |
| flag 0x2A | st17 `func_8011A574`'s chapter step | yes, by the same step |
| flags 0x55, 0x2EB | chapter-8 story flags | expected from lane6's route; not traced |
| parts 0x502, 0x505 (flags + 0x80) | buster parts, two slots | shop (960, 340 zenny) or a chest; no message grant found |
| part 0x514 and flag 0x526 (third slot) | buster part and the third slot | Roll's development (`SUPPORT.BIN`, message command 0x9A), or 0x514 from a shop (9,840) |
| flag 0x523 | life gauge item: maximum 80 -> 96 | shop only (item 0x23; 50 zenny at maximum 80) |
| flags 0x53A, 0x53B, 0x53C (damage cut 3/4) | three armour items | shop only (950, 3,600, 12,000) |
| special weapon slot 13 (flag 0x4CD, shl_0d's beam) at 3/3/3/0, energy 0x7FFF, armed | the TRIANGLE beam | Roll's development; its parts and cost not traced |
| zenny | not forged (New Game's) | - |

Which of these the Main Gate route as walked needs is not proved: with the whole maingate preset the route lands (segroute20), and
with the New Game loadout (the preset removed as a whole) the same inputs die in the Main Gate's area 8. No single item was
compared on its own, so the minimum sufficient loadout is open. The cheapest shop set, 0x523 + 0x53A + 0x505 + 0x502, is 2,300 zenny (P22); the chests before chapter 8 are not
decoded.

**Redux.** The same card and file (`--from-pass 5400 --end-pass 27640`, step 30): DIFFERENT, first at pass 8010 (same to 7980), z PC
6616 vs Redux 6584, 559 of 742 state lines differ; the terminal file's own split (P-S4.4's class, segroute20), so the new part is not
compared. Redux ends in st04 (-3616, 3071), HP 96 (`build/pc/segroute49/rx/`, PC side `pc-cmp/`).

Regenerate locally (no card is tracked):

```sh
S=build/pc/segroute49; mkdir -p $S
# the walker: build/pc/segroute20/live2.py with a local TURN act (L1 / R1 until within 60), the routes route3/route8/route9.json;
# the preamble: config/pc_play_seg_ch8_terminal.press plus `pass:22162 R1,24`; then each pass moment rewritten as its cd:N+K moment
# from a replay's pc_game.log (`press N ... down at pass= cd= since=`).
nice -n 19 .venv/bin/python tools/pc/jev_play.py replay config/pc_play_seg_ch9_uptown.press --backend pc \
    --card1 build/pc/segroute20/ch8-a8.mcd --cd-timing cpu --end-pass 27640 --from-pass 12000 --step 30 --out $S/rp2
.venv/bin/python tools/pc/doorroute.py decode --ovl extract/us/ovl/st1d.bin --table 0x80114858 --areas 6 > $S/st1d-doors.json
```

### St19's fight won by inputs, and on to sub-city 1 (m7-segroute50-r1)

| Segment | Start | Verified end |
| --- | --- | --- |
| `config/pc_play_seg_ch9_uptown_win.press` (1,869 presses, all `cd:N+K`; release entry `seg_ch9_uptown_win`) | `seg_ch8_card` (forged, as `seg_ch9_uptown`) | pass 29700, st19 area 3, (0, -1, 0), HP 27, flag 0x52 set |
| `config/pc_play_seg_ch9_subcity1.press` (3,087 presses, all `cd:N+K`; release entry `seg_ch9_subcity1`) | `seg_ch8_card` | pass 40100, stage 29 / area 0 (sub-city 1's street, st1d entry 0), (512, -1, 8960), HP 7 |

**Life before the fight** (the chain's card and RAM at pass 27000, gdb).
- Max life 96 (the life item 0x523), damage cut 3: both come from the forged maingate loadout, not from inputs.
- Energy Canteen not owned (Game_work +0x7C/+0x7D = 0/0). Zenny 0 (0x800C1B2C), so the Junk Shop (st04) can sell nothing.
- The support car is not parked anywhere. Game_work +0x78..+0x7A = 0, 27, 1. `func_8002EA50` (case 0x60, selector 0x11) spawns the
  car only when byte +0x78 is nonzero and the halfword at +0x79 equals `Game_stage`. Live check: stage 27 area 1 at (-3281, 1742),
  facing its spawn point (-3456, -1, 1664) from `stage_spawns.py`'s table: no car.
- So no refill was demonstrated from the sources checked (canteen, zenny for the Junk Shop, the support car). Not checked: the
  Flutter's bed, Roll, enemy drops and save-point services, so the best arrival life is unproved (segroute50 review). The chain
  arrives with 27, the terminal leg's remainder (the Main Gate front costs 69 of 96 as walked, segroute20). The win below takes no
  life, so 27 is enough.

**The record.** St19 area 0's chapter-9 record has life 8128 (`foe` on the probe's state line). Its top table is `D_80117B38[f08]`.
Alive is `func_80105818`; dying is `func_80107090` (its step table `D_80117B70`).
- `func_80106CF4` subtracts each hit's damage (`f314 & 0xFFFFFF`) from `f6E` and, below 0, sets f08 = 3.
- The end step `func_8010720C` counts `f35E` down. Then, if the player's life is not negative (`func_80042208`), it sets 0x52
  (`func_8001DA8C(0x52)`, sound 0xA4); else it waits again.
- The record's ranged hits do 12 and 15 after cut 3: 27 life survives two and dies on the third.

**The win.** When the record shows (cd 54), press R2 + DOWN twice, 6 passes each (cd:54+5, +11). R2 is the aim state, and DOWN raises
its pitch (about -40). Then hold R2 + TRIANGLE, the special weapon's beam, 6 passes every 6 (cd:54+17 .. +89).
- Life 8128 -> 1856 at pass 28104 -> -64 at 28122. No hit taken; HP 27 to the end.
- At pitch 0 the beam passes under the body, so these all fail: segroute49's KITE, the plain beam, and L1 + R2 + TRIANGLE.

**After the win** (gdb on `st19__func_80100B2C`, area 0's chapter-9 handler). Its step f04 goes 1 -> 2 when 0x52 is set. Step 2
requests fade 0xD and `func_8001D854(0x10)`. Step 3 waits for the fade and the sound fade, then starts scene 0x42.
- Unskipped, the scene runs until about pass 32000 (Scene_work +8 steps 1..0x11, then 0xFF) and leaves the player in st19 area 3 at
  (0, 0).
- START at cd:56+666 skips it to the same place by pass ~29180.

**Door 6 from there.**
- Door 6 (-512, -48, -3200) stands in the lot that is area 0's arena: x about -4641..545, z about -4129..-991.
- From area 3's (0, 0), eleven walker runs (`build/pc/segroute50/rA`..`rK`) touched its fence on all four sides; frames at the north
  and south fences show a mesh fence with the arena behind.
- The lot's doors 3, 4 and 5 are inside it, and area 1 (doors 3/4) has no door table of its own. So the only way in from outside is
  st09 area 3's door 0 (256, 1600), which puts the player inside at (-3840, -3200), as in segroute49.
- St09 area 3 is reached from stage 26 area 0 (the Main Gate's door 2) or from st09 area 1's door 5 (unrouted, segroute41, P17).
- The way taken (`config/pc_play_seg_ch9_subcity1.press`, walked live with fighting off, `build/pc/segroute50/rAAL1`):

  | Pass | Place | How | Life |
  | --- | --- | --- | --- |
  | 30254..30668 | st12 area 0 (5632, -3584) | st19 area 3's door 2 (segroute20's legs) | 27 |
  | 34510 | Main Gate area 9 (-768, 20992) | st12's door 1 (0, -320): plain CIRCLE presses facing it do not transfer; UP + CIRCLE held 20 passes does (segroute20's chapter-8 form) | 27 |
  | 34510..37600 | areas 9, 8, 7, 6, 5 to area 0 | segroute20's legs, moved off the wall turrets' lines: z 15350 in area 9, 12800 in area 8, -2050 in area 6 | 27 |
  | 37976 | st09 area 3 (-512, -1792) | area 0's door 2 (-768, 2304): stop at (-946, 2339), L1 held 44 passes, CIRCLE | 7 |
  | 38666 | st19 area 3 (-3840, -3200), inside the lot | st09 area 3's local doors 3 and 2, then door 0 (segroute49's legs) | 7 |
  | 39896 | stage 29 area 0 (512, 8960) | east to (-512, -3296), CIRCLE facing 2048: door 6 | 7 |

- On segroute20's lines the turrets hit at area 9 (-750, 14921), area 8 (-745, 12637) and area 6 (-1147, -2258), 10, 10 and 7.
  With 27 life the chain then dies at door 2. Moving each corridor's line by about 250 units avoids all three.
- At door 2 the walker arrives facing 1024 (Player_work +0x56, gdb). Segroute49 transferred from (-946, 2339) facing 3060. The
  walker's CIRCLE leg turns by R1/L1 in small steps and draws hits while standing; one L1 hold of 44 passes turns far enough.
  The 20 life lost there is the leg's only damage.
- The other way out of area 3 was walked by inputs too: door 0 to st05, st05 -> st04 -> stage 27 area 2 -> area 1 (HP 25,
  `rL`, `rN`, `rR`). It is open, but nothing on it refills this chain (above).

**Redux.** The same card and file (`--from-pass 5400 --end-pass 29700`, step 30) gives DIFFERENT, first at pass 8010 (same to 7980).
- z is PC 6616 vs Redux 6584; 628 of 811 state lines differ.
- This is segroute49's split inside the terminal file's own presses (P-S4.4's class), so the fight is not compared on Redux.
- Redux ends in st04 at (-3616, 3071) with HP 96 (`build/pc/segroute50/rx/`; PC side `pc-cmp/`).
- `config/pc_play_seg_ch9_subcity1.press` to pass 40100: the same first difference (pass 8010; 974 of 1,157 state lines differ),
  Redux again ending in st04 (`rx2/`, PC side `pc-cmp2/`).

**Not reached:** a card at sub-city 1 and the street-1 -> ending legs. `game_run.py --save-at` refuses `--card1`, so this chain
(which starts from a card) cannot save a card at the arrival with the current tools. `seg_street1_card` stays forged and is not
retired: `seg_street1_big`, `seg_street1_roofs` and `seg_street2_card` still start from it. The new file's end is the same arrival
(stage 29 area 0, (512, 8960)) that card forges, with HP 7 against the card's 80.

### Lake Jyun (m7-segroute1-r2 and m7-segroute5-r1)

This is a chapter-4 survey from lane3's Lake card recipe, not a continuation of the New Game route.
`config/pc_play_seg_lake_workshop.press` contains 168 presses recorded with `--cd-timing off`.
The save is stage 13, entry 0, pose (-1280,-129,1280), yaw 0, with chapter 4 as its only `story_card.py` edit.
No inventory, scene flags or player selector bytes were added. Output and evidence stay under ignored
`build/pc/play/segroute1/`; `make release-check` independently regenerates this card and runs `seg_lake_card`
and `seg_lake_workshop` (83 entries before, 85 after). The regenerated card matched the comparison card byte for byte.

| Segment | Start | Reached state | Evidence / limit |
| --- | --- | --- | --- |
| `seg_lake_card` | New Game, START at cd:9+400, CROSS at cd:9+700 | Save at pass 8000 as stage 13 / entry 0, chapter 4 | The game's valid save, then `story_card.forge`; fresh card and checksum check on every gate invocation. |
| `seg_lake_workshop` | Continue from `seg_lake_card`; stage 13 / area 0 at pass 5400, (-1280,-129,1280), HP 80 | Workshop area 1 at pass 7632, (-384,-1,384), yaw 3072; Wily's dialogue at pass 8250; talk finished at pass 9132, (-415,-1,33), yaw 720, HP 80 | All 168 presses fire. Window 32 and game mode 3; door-lock flag 0x7E1 clears during the talk. Wily's line says there are no boats. No sub-gate, boss kill, or return from the sub-gate is claimed. |

The route was made by `doorroute.py walk --card1 CARD` with the six Continue presses, then two waypoint lists:
east across the waterfront via (-400,1280), (800,1360), (936,1360), CIRCLE facing 3072, WAIT 300 decisions;
inside via (-415,33), CIRCLE facing 0, CIRCLE facing 808 with answer 0, WAIT 100 decisions. These are walker
coordinates and actions, not copied game data. The final direction is yaw 720 because CIRCLE stops once the talk begins.
The separate rear-door probe approached (128,-328) after this talk and pressed CIRCLE facing 0: it ended at pass
9528 still in area 1 at (143,-1,-300). A bounded interior exploration and direct waterfront walk also found no sub-gate transfer.
The route's `route done` means its waypoints finished; the stage/area probes establish the actual reach.

| Problem | Status / evidence | Size and next task |
| --- | --- | --- |
| P-S1.1 — Lake story prerequisite | Segroute16 connects both boats (HP 508/240), all three input-earned keys, the boss kill (player HP 88) and return to the boat deck (HP 50) from one earlier chapter-4 start; explicit forged equipment recipe below. Segroute11's separate starts and failed HP-11 boss continuation remain historical evidence. | The earlier equipment acquisition is unproved; this is a bounded forged survey, not a New Game completion. See the connected-route result below. |
| P-S1.2 — Lake comparison timing | Known timing family, isolated by the CPU control. PC with `--cd-timing off` first differs from Redux at pass 5312 (random calls 14 / 15, same through 5311); 37 of 3,843 compared observations differ, all random-call count only. The same input/card under `--cd-timing cpu` agrees through pass 9132 (all 3,843 compared observations and the end state). | S, a few hours, 20–50 lines of regression/acceptance work to retain the explicit off/cpu regression after master's cdflip1 change to a CPU timing default. No separate game or renderer correction is justified by this route. |
| P-S1.3 — Lake input phase / combat divergence | Open; historical first differing input latches are 10392/18954 (m7-segroute8-r1). Segroute11 re-records every Lake input after frozen baseline 5785c71dd; fresh same-card Redux results for boats and return are in the connected-survey table below. Segroute16's new same-card prefix first differs at 10393 (same through 10392); swfix m7-inphase5 and m7-cardframe3 play-phase measurements are cited below. No runtime fix or accepted CD-finish exception is claimed. | Investigation/fix belongs to swfix m7-inphase5 per orchestrator; preserve the same-card regressions. SAME results for key pickups and the isolated boss do not close this combat/input row. |

Redux replay (`jev_play.py replay ... --compare`, same source card with private writes) reaches stage 13, window 32,
pose (-415,-1,33), yaw 720, HP 80 at pass 9132. The per-pass comparison starts at 5290; it does not cover earlier
boot passes or prove RAM/pixel/audio equality. Logs: `final-pc`, `final-cpu`, `final-rx`, and `final-comparison.txt`
under the evidence directory above. The default-off comparison exits 1 for P-S1.2; the replay itself finishes normally.

Reproduce from a clean build (`make pc-game` first); every generated card stays below `build/`:

```sh
R=build/pc/play/segroute1
mkdir -p "$R"
.venv/bin/python tools/pc/game_run.py --press cd:9+400 START --press cd:9+700 CROSS \
  --frames 8100 --save-at pass:8000 0 --save-card segroute1-repro-base.mcd \
  --save-stage 13 --save-entry 0 --save-pos=-1280,-129,1280,0 --timeout 180 --log "$R/gen.log" -- --no-audio --cd-timing off
# story_card.py requires a new output path (use a new name for a repeated invocation).
.venv/bin/python tools/pc/story_card.py build/pc/cards/segroute1-repro-base.mcd "$R/repro-lake.mcd" --chapter 4
.venv/bin/python tools/pc/jev_play.py replay config/pc_play_seg_lake_workshop.press --backend pc \
  --cd-timing off --card1 "$R/repro-lake.mcd" --from-pass 5290 --step 1 --end-pass 9132 --timeout 300 --out "$R/repro-pc"
.venv/bin/python tools/pc/jev_play.py replay config/pc_play_seg_lake_workshop.press --backend redux \
  --redux /home/chris/MML1/bin/pcsx-redux/pcsx-redux --card1 "$R/repro-lake.mcd" --compare "$R/repro-pc/probe.log" --end-pass 9132 \
  --timeout 900 --out "$R/repro-redux"
# Run the PC command with --cd-timing cpu and a separate output directory for the CPU comparison (master's cdflip1 default).
make release-check
```

#### Lake continuation (m7-segroute5-r1)

This bounded continuation starts with the workshop inputs above and establishes the dock exit,
repair scene, boat boarding and first wave clear on the PC. Later cards isolate the sub-gate key
interaction and active boss entry. It does not establish a natural route through both boat fights,
all three keys, the sub-gate boss kill or the return. The first wave clear fails the same-card Redux
comparison; a native release PASS is not cross-backend acceptance.

The prerequisite investigation uses our code/text and read-only probes of our PC game. Wily's
workshop entry-3 scene sets flag 0x32 and clears the rear-door lock; approaching the rear door from
(128,-355), facing 0, then pressing CIRCLE exits to the dock. The earlier 9528 probe above stopped
short of this successful approach. The waterfront NPC at (545,-129,-38), kind 42/f0 0xC4, selects
Lake MSG chunk 18 entry 4 when flag 0x1e is clear. Its text requires the big refractor/Class A/Sub-Gate
prerequisite; chapter alone does not supply it. With only 0x1e added to the chapter-4 card, the talk
instead enters the repair scene. Inputs set 0x11, 0x31 and 0x32 and advance chapter 4 to 5. This
identifies the scene gate without proving natural Cardon completion or Class A acquisition.

`st0b/text_8010A110.c:func_80116728` selects the boat encounter: chapter must be 5 and 0x1d clear;
0x1b clear selects the first waves, 0x1b set/0x1c clear selects the transition, and both set select
the later encounter. Thus boarding after repair without 0x1b/0x1c is the first fight. The PC wave
route sets 0x1b at pass 25859 and starts scene 0x21 at 25860; neither 0x1d nor the later completion
0x1f was earned. `st0b/text_80118D40.c:func_80118D40`'s stage handler targets stage 20 / entry 0,
(256,-1,-29440), yaw 0 after the boat finish. Corridor probes from that later spawn died or stalled;
no corridor traversal is registered as a milestone.

The A6/A7 scene-trigger questions in lane3's pending `pc-ahead.md` update are partly resolved. In area 4, the key interaction
is the type-0x5001, parameter-0x8001 trigger near (-256,0,256); the marker at (-256,-220,768) is not
the interaction point. At (-256,-97,321), yaw 48, the player's forward probe reaches that trigger;
CIRCLE with the three key flags 0x531..0x533 sets completion 0x27. That flag was not forged.
`st14/text.c:func_80100580` then waits for 0x27, starts scene 0x25, waits for its position trigger,
sets 0x41/scene 0x28 and waits for boss completion 0x50. The chapter-indexed table at 0x80114FB8
maps chapters 0..5 to no-op handlers; chapters 6..11 use the table whose area-4 handler is
`func_80100580`. Chapter 5 therefore permits the key interaction while leaving this controller
idle. The chapter-6 route earns 0x27 and then 0x41 (pass 9953), reaching the active 2048-HP boss.
Neither 0x27, 0x41 nor 0x50 is in either generated card's edits. Combat probes ended in death:
the kite probe reduced the boss to 2000 HP; jump/fire and charge-dodge probes died with it still at
2048 HP, and roll/fire at 2024 HP.
No boss kill, unlock through 0x50, or return is claimed.

| New press file / milestone | Start card | End pass and PC state | Method / limit |
| --- | --- | --- | --- |
| `pc_play_seg_lake_dock.press` / `seg_lake_dock` (273 presses) | Existing chapter-4 `seg_lake_card` | 13482: stage 13 / area 0, (1664,-129,384), yaw 0, HP 80, window 32, mode 3 | Workshop prefix, rear-door approach and CIRCLE; no story flags added. |
| `pc_play_seg_lake_boat.press` / `seg_lake_boat` (423) | `seg_lake_cardon_card`: same spawn, chapter 4, only 0x1e added | 15966: stage 13 / area 0, (1800,-129,-40), yaw 0, HP 80, window 32, mode 3 | Front exit, waterfront NPC, answer 0 and advance repair scene; chapter 5 reached by inputs. |
| `pc_play_seg_lake_battle.press` / `seg_lake_battle` (619) | `seg_lake_cardon_card` | 17796: stage 11 / area 2, (2074,-610,3218), yaw 2048, HP 80, window 30, mode 3 | Repair prefix, jump toward boat, CIRCLE, advance introduction; battle entry only. |
| `pc_play_seg_lake_waves.press` / `seg_lake_waves` (1811) | `seg_lake_cardon_card` | 26000: stage 11 / area 0, (0,-129,0), yaw 0, HP 80, window 30, mode 3 | Battle prefix, own-game actor probes to aim/fire and advance dialogue; first waves only; Redux loses. |
| `pc_play_seg_lake_key.press` / `seg_lake_key` (72) | `seg_lake_key_card`: stage 20 / entry 4, (-256,-1,400), yaw 2048, chapter 5; flags 0x1e/0x1f/0x531..0x533 | 6790: stage 20 / area 4, (-256,-97,321), yaw 48, HP 80, window 39, mode 3 | Move to trigger, rotate and CIRCLE; 0x27 earned. Boat completion and three-key collection are forged prerequisites. |
| `pc_play_seg_lake_boss.press` / `seg_lake_boss` (265) | `seg_lake_boss_card`: key-card recipe with chapter 6 | 10700: stage 20 / area 4, (-231,-1,-3835), yaw 48, HP 80, window 39, mode 3 | Key interaction, jumping waypoint walk, two local CIRCLE doors, then boss trigger; active boss, no kill. |

All six files live under `config/` and contain timings/buttons only, with start/end/method headers.
All end states above have message 0. Each new replay entry pins `cd_timing: cpu`; the pre-existing
entries and the release-check default are unchanged. The three new card generators save a fresh
New Game card at pass 8000 and then apply only their declared chapter/flag edits. The manifest's
`set_flags`/`clear_flags` accept distinct integer flag numbers 0..2047, require a generated card and
reject overlap. Edits validate the game's original checksum before resealing and before dependents
can run. No inventory/HP/weapon selector bytes were edited. All cards/dumps remain ignored.
The full release gate grows from 85 to 94 entries (11 `seg_lake*` entries including the existing two).

Same source card and identical inputs, CPU PC replay, `jev_play.py replay --compare`, observation
schedule 5290..end at step 1. These are selected-state comparisons, not RAM/pixel/audio acceptance:

| Milestone | Redux comparison | First difference / cause class |
| --- | --- | --- |
| Dock | SAME, 8193 observations through 13482 | None. |
| Repair | DIFFERENT, 432/10677 observations; end state including rand_calls=339 agrees | First 10393, same through 10392: PC (770,613), Redux (738,645). The DOWN press starts 10392; PC changes direction one pass earlier while Redux retains RIGHT. Input-sampling phase is implicated, not established as a CD-finish difference. |
| Battle entry | DIFFERENT, 432/12507 observations; end state including rand_calls=509 agrees | Same first 10393, inherited from repair; reconverges before the fight. |
| First waves | DIFFERENT, 5623/20711 observations; end differs | First 10393; after boarding reconvergence, renewed combat difference at 18955 (yaw 2420/2424 after the 18954 DOWN+LEFT+R2+SQUARE press). PC clears waves; Redux loses the boat and ends stage 0, window 19, (80,0,-544), HP 80, rand_calls=59956 versus PC 77153. Unresolved input/timing divergence; not the accepted CD-finish +/-1-pass deviation. |
| Key interaction | SAME, 1501 observations through 6790 | None. |
| Boss entry | SAME, 5411 observations through 10700 | None; this ends before the fight is won. |

Evidence is under ignored `build/pc/play/segroute5/`: `rear-{pc,rx}`,
`boat-{pc,rx}`, `battle-{pc,rx}`, `waves-{pc,rx}`, `key-{pc,rx}`, `boss-{pc,rx}`;
`*-comparison.txt`, `story/repairshort.log`, `story/keytrigger/end.ram` and
`story/keyboss6.log`. The release-generated chapter-only, 0x1e prerequisite, key and boss cards are
byte-identical to the four source cards used for these comparisons. The gate checks selected
probe fields; completion flags 0x1b/0x27/0x41 and boss HP additionally rely on the separate
own-game traces, rather than an unsupported full-state claim.

Reproduce the gate with `make release-check`; no foreign lane entries are added here. For a paired
replay, take the run token printed in its evidence path, e.g. `run-EXAMPLE` below. The card generator
keeps its source card at `build/pc/cards/release-run-EXAMPLE-seg_lake_boss_card.mcd`; substitute the
actual token. Dock uses `seg_lake_card`; repair/battle/waves use `seg_lake_cardon_card`; key uses
`seg_lake_key_card`; the boss example uses `seg_lake_boss_card`.

```sh
O=build/pc/play/segroute5-repro
CARD=build/pc/cards/release-run-EXAMPLE-seg_lake_boss_card.mcd
.venv/bin/python tools/pc/jev_play.py replay config/pc_play_seg_lake_boss.press \
  --backend pc --cd-timing cpu --card1 "$CARD" --from-pass 5290 --step 1 \
  --end-pass 10700 --timeout 300 --out "$O/pc"
.venv/bin/python tools/pc/jev_play.py replay config/pc_play_seg_lake_boss.press \
  --backend redux --redux /home/chris/MML1/bin/pcsx-redux/pcsx-redux --card1 "$CARD" \
  --compare "$O/pc/probe.log" --end-pass 10700 --timeout 900 --out "$O/redux"
```

An unpinned off-mode control passed 5/7 Lake entries but failed battle-entry z (3245 versus 3218)
and waves (stage 0 versus 11); `checks/lake-off-final.log` preserves that failure. The explicit
CPU pins reproduce the recorded PC inputs without changing the release default. No runtime,
renderer, audio, or CD timing correction is made. The unresolved P-S1.3 result remains a failure,
outside the acknowledged vblank/CD-finish one-pass deviation. At merge, keep this Lake subsection
under lane3's single `Segments` heading; this branch adds no second heading.


#### Lake input-phase handoff and isolated pickups (m7-segroute8-r1)

The input-phase handoff to swfix's **m7-inphase5** uses the existing chapter-4 plus
0x1e `seg_lake_cardon_card`, identical wave presses, PC CPU timing and private card
writes on both backends. Read-only probes inspect our game's loop, pad latch and
counters; Redux and its BIOS remain black boxes. No runtime source changed.

| First gameplay difference | PC | Redux | Earlier latch difference |
| --- | --- | --- | --- |
| 10393 | x=770, z=613; rand_calls=178; CD finishes=15 | x=738, z=645; rand_calls=178; CD finishes=15 | At 10392 PC latches DOWN (0x0040), Redux retains RIGHT (0x0020). |
| 18955 | yaw=2420; rand_calls=4857; CD finishes=34 | yaw=2424; rand_calls=4857; CD finishes=34 | At 18954 PC latches 0x82c0, Redux retains 0x8200; added bits are DOWN+LEFT. |

Raw pad bytes agree at the two gameplay observations (0xffbf and 0x7d3f), but the
latched masks still differ. At both input transitions the PC has two vblanks before
its pad latch; Redux's latch precedes those two vblanks and sees the previous input.
The loop-top `Frame_vsync_count` is 0 on PC and 2 on Redux. This establishes the
work-placement/input-latch cause class; it does not identify a particular missing
CPU/GPU charge. A scratch alternate PC clock at 149.978210 ticks per vblank leaves
both differences intact, so this is not demonstrated to be the accepted CD-finish
one-pass exception. Production objects and executable were unchanged. Detailed
pass/cycle/vblank evidence lives in ignored `build/pc/play/segroute8/pc-phase.jsonl`,
`rx-phase.txt` and `phase-rx/`.

The three new pickup surveys each start with **all keys absent**. Each fresh New
Game card saves at pass 8000, then applies chapter 5 and flags 0x1e/0x1f only. Stage,
entry and pose are the explicit save overrides below. Boat completion and proximity
to a chest are forged prerequisites; no key, key-count, inventory, HP or weapon
bytes are edited. These three independent starts do not establish a connected
three-key route.

| Press file / milestone | Start pose (yaw), stage 20 entry | Pass 5600 end pose (yaw), area | Earned key / presses / rand_calls |
| --- | --- | --- | --- |
| `pc_play_seg_lake_pickup1.press` / `seg_lake_pickup1` | (-5520,-769,-15617), 1024; entry 1 | (-5116,-769,-15493), 976; area 1 | 0x531 / 43 / 20 |
| `pc_play_seg_lake_pickup2.press` / `seg_lake_pickup2` | (-5026,-769,-6397), 1024; entry 2 | (-5250,-769,-6397), 1024; area 2 | 0x532 / 40 / 2506 |
| `pc_play_seg_lake_pickup3.press` / `seg_lake_pickup3` | (7106,-769,-6395), 3072; entry 2 | (7330,-769,-6395), 3072; area 2 | 0x533 / 40 / 2506 |

Every end has HP 80, window 39, game mode 3 and message 0. Inputs approach the chest,
press CIRCLE facing it, and use CROSS to advance item text. PC read-only flag probes
show all three keys clear at 5100, the intended key set by 5200, and 0x606 set by
5203. Redux's own-game flag probe confirms only that key is set at the end. Flags
0x606/0x607/0x608 represent at least one/two/three keys (`st14/text_801011D4.c`,
`func_80103DA4`); each isolated pickup earns only 0x606 and leaves 0x607/0x608 clear.

Each same-card, identical-input PC/Redux comparison is **SAME: 501 of 501 samples**,
5100 through 5600 at step 1, including the selected end fields. These probes do not
establish full RAM, pixel or audio equality. Evidence: ignored `pickup{1,2,3}-{pc,rx}/`,
`pickup{1,2,3}-comparison.json`, and `keyflags*-pc.jsonl` under
`build/pc/play/segroute8/`. Each `seg_lake_pickupN_card` generator and its CPU-pinned
replay are registered: six added entries, 94 to 100 total. Fresh release-generated
cards are byte-identical to the three comparison source cards. The release default
and all non-Lake entries are unchanged. The older `seg_lake_waves` evidence now
explicitly says **PC-only: same-card Redux FAILs (P-S1.3); re-record when P-S1.3 resolved.**

Further bounded routing did not yield a stronger accepted milestone. Chapter 6
activates area-1/2 transfer handlers (`st14/text.c`, `func_801003F4`, table
0x80114FB8, handlers `func_801004B4`/`func_801004E4`); chapter 5 permits these chest
pickups but does not activate those handlers. Connected chapter-6 attempts crossed
area 1 to 2, then died or stalled among walls/pits before collecting all keys.
Eleven boat aiming/fire policies failed to complete both encounters; one retained
366/2048 boat HP at its first-wave clear but died at pass 28784 in the later
encounter. That policy's separately adaptive Redux run also lost; it used different
inputs and is not a same-press comparison. Thirty boss policies (eight stationary/turn/strafe, four orbit, eighteen kite) from
the existing boss-entry card all died; the best (`boss-orbitjump`) left boss HP
1928/2048. These unsuccessful
scripts/logs remain ignored (`allkeys*`, `boat*`, `boss-*`); no completion, boss kill,
unlock or return is claimed, and no failed route is registered as a milestone.

To repeat a pickup comparison, use the fresh card printed by `make release-check`,
substituting its run token. For pickup 1:

```sh
O=build/pc/play/segroute8-repro
CARD=build/pc/cards/release-run-EXAMPLE-seg_lake_pickup1_card.mcd
.venv/bin/python tools/pc/jev_play.py replay config/pc_play_seg_lake_pickup1.press \
  --backend pc --cd-timing cpu --card1 "$CARD" --from-pass 5100 --step 1 \
  --end-pass 5600 --timeout 300 --out "$O/pc"
.venv/bin/python tools/pc/jev_play.py replay config/pc_play_seg_lake_pickup1.press \
  --backend redux --redux /home/chris/MML1/bin/pcsx-redux/pcsx-redux --card1 "$CARD" \
  --compare "$O/pc/probe.log" --end-pass 5600 --timeout 900 --out "$O/redux"
```

Use the corresponding `pickup2`/`pickup3` press and card for the other two starts.
The tool-test manifest expectation includes all six pickup entries.

#### Connected Lake surveys (m7-segroute11-r1)

These remain **forged-start surveys**. The boat route, connected three-key pickup,
and boss/return route have separate starts. They do not establish a continuous
New Game-to-Lake completion. All 14 Lake route files were re-recorded after the
freeze. They use CD-relative timing; the workshop retains its explicit quoted `"off"`
citation, and the other thirteen routes pin `cpu`. Every generated card explicitly
pins the quoted string `"off"`.
The three older pickup-card generators now also pin `"off"`, alongside the five
older Lake generators and workshop route. Each new generator saves through the
own game, then uses `story_card.forge` with executable-derived equipment tables;
no card or game data is committed.

| Press file | Forged start | PC end | Same-card Redux |
| --- | --- | --- | --- |
| `pc_play_seg_lake_allkeys.press` | Stage 20 entry 1, chapter 6, (-5520,-769,-15617), yaw 1024; flags 0x1e/0x1f; `maingate` equipment; every key/count flag clear | 577 presses; 14000: area 2, (7357,-769,-6321), yaw 3088, HP 28; all three keys 0x531/532/533 and counts 0x606/607/608 earned | SAME, 1,484 observations, 5100..14000 step 6, including all selected end fields; own-game/RX flag watches confirm all three keys/counts |
| `pc_play_seg_lake_bosskill.press` | Stage 20 entry 4, chapter 6, (-256,-1,400), yaw 2048; flags 0x1e/0x1f/0x531/532/533; `maingate`; gate and death flags clear | 1505 presses; 16000: area 4, (857,-1,-4001), yaw 268, HP 48; gate 0x27, boss start 0x41 and boss death 0x50 earned | SAME, 1,326 observations, 10700..16000 step 4; separate flags confirm death, rather than only disappearance of the HUD |
| `pc_play_seg_lake_waves.press` (replacement) | Stage 13 entry 0, chapter 4, (-1280,-129,1280), yaw 0; 0x1e; `lake_boat` | 2078 presses; 26000: stage 11 area 0, (0,-129,0), yaw 0, HP 96; first encounter cleared, boat HP 508 retained at later dock arrival | DIFFERENT, 866/1,026 observations; first at 18904 (lock/fire). At exactly 26000 the stage, pose, yaw and HP agree, but rand_calls is PC 33480 / Redux 33351 |
| `pc_play_seg_lake_boatwin.press` | Same card and prefix as replacement waves | 4239 presses; 40000: stage 11 area 2, (-512,-257,-768), yaw 2048, HP 96; second encounter's parts and core defeated, boat HP 240 retained | DIFFERENT, 2,617/2,776 observations; first at 18904 (lock/fire; same through 18896). Redux ends stage 0, (3201,-1,-4833), yaw 0, HP 80 after loss/continue |
| `pc_play_seg_lake_return.press` | Boss card above, with `lake` equipment (Jump Booster owned and enabled) | 2097 presses; 24500: stage 11 area 2, (-512,-257,-625), yaw 0, HP 84, after boss death, return through areas 4/3/2/1/0 and input-operated entrance elevator | DIFFERENT, 1,661/1,726 observations; first at 11156 (y -51/-101 and text pointer; same through 11148). Redux ends stage 0, (0,0,0), yaw 0, HP 0, GAME OVER |

The generator inputs for allkeys, bosskill, boatwin and return are independently
recreated by the gate, and match the private source cards byte for byte after
forging. No key is forged for allkeys. The boss and return starts explicitly
forge all three keys, while gate/start/death flags 0x27/0x41/0x50 remain clear.
The boat start forges only the Cardon prerequisite 0x1e, not either boat victory.

**Why the old wave recording moved.** The original recording is commit
`793bdd5530fb309ca78c2789da0a7e4b41f2688e`. Its original card/presses now fail
under CPU timing, as the before gate confirms. The responsible added charge is
RTPT's 684 cycles, introduced by
`d53f768f83c00ceafbdc2c8adecc3aa783b887a0` (m7-inphase2), merged to master by
`be59a8c2d0340aad439a6f7998d603a4e61a27e5`, and brought into this lane by
`fc3b07a096baa0a506944525a250957e96ce84d9`. This is pre-existing relative to
m7-inphase6. Controlled private relinks of the current own runtime retain the
original card/presses and change only charge constants: normal and no-copy both
end stage 0; no-RTPT and old-three-charges end stage 11; RTPT alone ends stage 0,
word-clear alone stage 11. The passing variants agree at (0,-129,0), HP 80,
rand_calls 77153. These are charge-isolation experiments, not whole-commit
checkout bisection. No production clock code changed. Replacement commit
`82345a4426287ec64d3149bc1c95c0badbf94d74` re-records waves with the stated forged
rapid equipment; it does not re-cite the failed old input as a success.
Evidence: ignored `build/pc/play/segroute11/wave-attribution/` and
`checks/wave-attribution*-results.log`, `checks/wave-moved-summary.json`.

The initial five inputs were recorded before the freeze. After merging master
`5785c71dd` through lane commit `cd5a9b2bb36c8156b9813bf48d57303ee9f10429`,
all 14 Lake press files were re-recorded. Twelve were captured from the actual
PC pad stream, converted to CD-relative presses and independently replayed at
every pass with identical probe fields and no shortened-press stretches. The old
boat-victory and return continuations moved under the frozen model (106/108 in
the frozen gate before re-recording); those two were recorded again with live
input policies and independently replayed after CD-relative conversion. Waves
is the prefix of the new boat-victory recording. These are the 1.0 recordings
under the orchestrator's 17:05 rule. Allkeys and bosskill have fresh frozen-model
Redux SAME results in the table; the legacy nine retain their historical Redux
results, with new PC capture/replay checks. Boat, waves and return use the fresh
frozen-model results in the table. Their replays finish normally; the
comparisons fail. Evidence: `checks/freeze-{allkeys,bosskill,waves,boatwin,return}-comparison.json`.
P-S1.3 boat/return differences remain with swfix's m7-inphase5; no runtime timing
investigation or exception is claimed here. SAME means the stated sampled
probe fields agree; it does not establish full RAM, pixels or audio equality.

All private evidence is under ignored `build/pc/play/segroute11/`; the five survey
inputs are in the table; the other nine Lake inputs were also re-recorded.
To reproduce, run `make release-check`,
then use its freshly generated `seg_lake_allkeys_card`, `seg_lake_bosskill_card`,
`seg_lake_boatwin_card` or `seg_lake_return_card` in identical PC/Redux replays:

```sh
R=build/pc/play/segroute11-repro
CARD=build/pc/cards/release-run-EXAMPLE-seg_lake_return_card.mcd
.venv/bin/python tools/pc/jev_play.py replay config/pc_play_seg_lake_return.press \
  --backend pc --cd-timing cpu --card1 "$CARD" --from-pass 10700 --step 8 \
  --end-pass 24500 --timeout 600 --out "$R/pc"
.venv/bin/python tools/pc/jev_play.py replay config/pc_play_seg_lake_return.press \
  --backend redux --redux /home/chris/MML1/bin/pcsx-redux/pcsx-redux \
  --card1 "$CARD" --from-pass 10700 --step 8 --end-pass 24500 \
  --compare "$R/pc/probe.log" --timeout 2700 --out "$R/redux"
```

A further private connection from the key pickup owns Jump Booster 0x521,
then enables it through START / Special Items / Jump Booster / Yes. It reaches
area 4's pedestal and earns 0x27 with all three input-earned keys/counts. An
own-game watch at pass 34501 confirms 0x27 true and 0x41/0x50 clear; HP 19.
The continuation triggers the active 2048-HP boss but arrives with HP 11,
then dies at pass 36344 with boss HP 1328. This failed prefix is retained under
`keys-boss-boost-jump4/script.txt`. Six additional frozen-model continuations
(two late, two early right-circle and two early left-circle variants) also die;
the best leaves boss HP 1148/2048 at pass 36438 with player HP 0
(`freeze-connected-early-alternating/script.txt`). None is promoted to a milestone.
At segroute11 closure, the boat-to-keys connection and a surviving
keys-to-boss-to-return connection remained open. The separate boss/return
survey above still starts with forged keys; segroute16 below supersedes the
connection result with an explicitly forged earlier equipment start.

#### One boat-to-keys-to-boss-to-return route, chapter 4→6 then 6→6 (m7-segroute16-r1)

The connected survey starts from `seg_lake_connected_card`: a fresh New Game
save forged to stage 13 / entry 0, `(-1280,-129,1280,0)`, chapter 4, with flag
0x1E set and `equipment: lake_boat_jump` ([recipe](pc-ahead.md#the-lake-and-lake_boat-recipes-forged-m7-segroute11-r1)).
Life/max life 96, damage-cut level 3, parts 0x505/0x512/0x514, the levelled
slot-13 beam with its filled energy, and owned/enabled Jump Springs are forged.
No keys, key counts, gate, boss-death or boat-victory flags are forged. The route
carries its remaining life and equipment through every transition without a
card reload, RAM edit or intermediate restart.

This starts the boats before the keys. A private backtrack from the old key
route's HP-28 endpoint falls to HP 8 and dies at pass 16640 before reaching the
boats. More fundamentally, stage 11's `func_80116728` starts those fights in
chapter 5 with flag 0x1D clear; the chapter-6 key start cannot replay that earlier
story encounter. The new route earns the chapter-5 and chapter-6 transitions.
It uses actual inputs from the earlier start rather than changing chapter after
collecting the keys. This remains a forged equipment survey, not a New Game
completion or a demonstration of legitimate early-game equipment acquisition.

The old HP-11 live-key boss attempt and its best failed continuation (boss
1148/2048, player 0) remain failed results. The new recipe supplies earlier life,
armour, sustained buster fire and enabled Jump Springs. Real-game sources for
Spring Set / Roll development and Junk Shop canteen healing are listed in
[the equipment notes](pc-ahead.md#the-lake-and-lake_boat-recipes-forged-m7-segroute11-r1).
The beam's fully developed late loadout is not established as obtainable before
Lake; the cited Omni-Unit route requires an opened Main Gate. No claim is made
that this is the minimum loadout needed to win.

`config/pc_play_seg_lake_connected.press` records this single continuation.
Its header names chapter step **4→6**, followed by chapter-6 sub-gate work and
return; neither red-refractor receipt nor boss death increments chapter 6.
The chapter-order reference is lane3's `m7-segroute17-r1` “Story order” table
(read before its integration on master). Lake does not cover Flutter takeoff
6→7 or the air battle 7→8. The terminal own-game watch reads current/pending
chapter **6/6**, boat life 240, victories 0x1B/0x1C/0x1D, all three inventory
keys 0x531..0x533 and red refractor 0x529 present. Overlay-local key counts
0x606..0x608 have cleared on leaving the ruins; they were all set at the boss.
The forged start omitted yellow refractor 0x528 and 0x53D, and they remain
clear at return. Thus this card is not a complete takeoff-ready handoff: the
natural Cardon 3→4 route must supply 0x528. Roll's SUPPORT path also requires
0x53D before its two-refractor destination branch; acquiring that missing
prerequisite is outside this recording. These prerequisites are for lane3's 6→8 continuation; this route does not forge them at the end.

| Pass | Earned reach in this same run | Player life / boat life |
| --- | --- | --- |
| 29000 | First boat encounter complete; stage 11 / area 2 | 96 / 508 |
| 40000 | Both boat victories; chapter 6; stage 11 / area 2, `(-512,-257,-768)`, yaw 2048 | 96 / 240 |
| 41000 | Ruins entrance, stage 20 / area 0, `(256,-34,-29440)`, yaw 2048 | 96 / 240 retained |
| 54910 | Third key chest finished in area 2; all three keys/counts input-earned | 96 |
| 63124 | Area-4 gate interaction, `(-218,-97,321)`, yaw 4092; completion 0x27 earned | 96 |
| 64990 | Active 2048-HP boss in area 4, `(-197,-1,-3686)`, yaw 4092 | 96 |
| 67498 | Boss dead; `(-33,-1,-8165)`, yaw 2016; 0x50 confirmed by passive watch | 88 |
| 69556 | Returned through areas 4/3/2/1 to area 0 | 88 |
| 78000 | Returned via west-side corridor/local doors and entrance lift to stage 11 / area 2, `(-512,-257,-625)`, yaw 2044, window 30, gmode 3, message 0 | 50 / 240 retained |

The method reuses the earlier adaptive boat aiming/fire policy, then
`doorroute.Walker` chest, raised-platform, gate and return waypoints. The boss
continuation jumps and circles right, aims toward the tracked foe and holds
buster fire; the return uses the actual post-fight 88 life and loses 38 on the
west-side corridor. An explicit short approach presses the area-1 door before
the enemy interrupts it. The entrance lift needs a jump onto its raised platform,
a short position correction, CIRCLE facing 2048 and answer 0. Private policy and
watch logs are under `build/pc/play/segroute16/`; only the recorded input times
and button names are committed. Existing separate Lake surveys retain their
historical recipes and comparison limits.

The same-card Redux comparison of this new boat/key prefix first differs at
pass **10393**, the sampled fields agreeing through **10392**: PC `(770,581)`
versus Redux `(738,613)` in `(x,z)`. The pass-by-pass 10380..10420 window differs
in 28 of 41 observations. The longer pass-5100..50794 comparison sampled every
four passes differs in 7959/11424 observations, first sampled at 10396 (same
through 10392); at 50794 Redux is back at stage 0, HP 80, while PC is in
stage 20 / area 1, HP 96. The narrow window resolves the first difference to
10393. This is P-S1.3 evidence. Swfix's `m7-inphase5-r1`
reports that its candidate leaves Lake 10393/18955 unchanged: the PC's play
passes are too short, the opposite case to scene 2. `m7-cardframe3-r1` measures
play-phase waits (at 10392 Redux 1.98
versus PC 1.72 vblanks, and at 18954 2.02 versus 1.72). Those measurements give
context, not a causal proof for this new route. This task makes no timing change
or timing investigation. Source reports are
`/home/chris/MML1-swfix/.team/m7-inphase5-r1-report.md` and section 2 of
`/home/chris/MML1-swfix/.team/m7-cardframe3-r1-report.md`. Agreement of sampled
state fields does not establish RAM, pixel or audio identity.

To reproduce the PC connection, run `make release-check`; it regenerates
`seg_lake_connected_card` and checks the eight route checkpoints through 78000.
The recording and independent replay compare every pass, not just those checkpoints.
For a fresh same-card comparison, replace the example card path with that run's
new card. The commands below compare the narrow first-difference window:

```sh
ROUTE_OUT=build/pc/play/segroute16-repro
ROUTE_CARD=build/pc/cards/release-run-EXAMPLE-seg_lake_connected_card.mcd
.venv/bin/python tools/pc/jev_play.py replay config/pc_play_seg_lake_connected.press \
  --backend pc --cd-timing cpu --card1 "$ROUTE_CARD" --from-pass 10380 --step 1 \
  --end-pass 10420 --timeout 600 --out "$ROUTE_OUT/pc"
.venv/bin/python tools/pc/jev_play.py replay config/pc_play_seg_lake_connected.press \
  --backend redux --redux /home/chris/MML1/bin/pcsx-redux/pcsx-redux \
  --card1 "$ROUTE_CARD" --from-pass 10380 --step 1 --end-pass 10420 \
  --compare "$ROUTE_OUT/pc/probe.log" --timeout 2700 --out "$ROUTE_OUT/redux"
```

#### Other lanes' release gates (m7-segroute16-r1)

This lane imported the missing committed `pc_play_seg_maingate_front.press`,
`pc_play_seg_maingate_front2.press` and `pc_play_seg_clozer_jump_ledge.press` byte for
byte. It replayed every published Main Gate and Clozer file on this tree. No
foreign input was re-recorded. All 22 route endpoints passed; there is no failed
route to hand back to decomp or lane3. Their historical Redux comparisons are
not refreshed by these PC checks.

| Lane | Route milestone suffixes (each prefixed `seg_`) | Added generators / route checks |
| --- | --- | --- |
| decomp, Main Gate, including segroute14 | `maingate`, `maingate_fight`, `maingate_win`, `maingate_phase2`, `maingate_phase2_win`, `maingate_to_ending`, `maingate_ending`, `maingate_front`, `maingate_front2` | 6 / 9 |
| lane3, Clozer, segroute3 and segroute10 | `clozer_approach`, `clozer_return_road`, `clozer_ruins_entry`, `clozer_yass_entry`, `clozer_cityhall_entry`, `clozer_downtown_entry`, `clozer_market_entry`, `clozer_forest_entry`, `clozer_cardon_front`, `clozer_cardon_inner`, `clozer_cardon_area1`, `clozer_cardon_area2`, `clozer_jump_ledge` | 2 / 13 |

All route checks explicitly use `cd_timing: cpu`; every generator explicitly
uses the quoted string `"off"`. The generators use fresh New Game saves followed
by the published stage/entry/position/chapter/equipment/flag recipes; dependencies
also regenerate New Game. The Clozer jump card adds only owned/enabled Jump
Springs to the chapter-only Clozer card. Its pass-5790 endpoint is stage 10 / area
0, `(-6575,-417,6303)`, yaw 0, HP 80, gmode 3. It establishes the higher approach,
not a sub-gate transfer. Main Gate front ends at 11066, stage 26 / area 0,
`(-1739,-1,3789)`, HP 8; front2 ends at 7900, stage 26 / area 3,
`(-2341,-193,-21039)`, HP 22. The manifest pins all remaining published endpoint
facts rather than treating a normally exiting replay as a pass.

### Clozer Woods start, stage 10 / chapter 6 (m7-segroute2-r1)

| Segment | Start | Verified end | Redux | Blockers |
| --- | --- | --- | --- | --- |
| `config/pc_play_seg_clozer_approach.press` (77 presses) | Fresh save, stage 10 (st0a), entry/area 0, chapter 6, `(2783,-1537,6362,0)` | Pass 5790, stage 10 / area 0, `(-5903,-1,6384)`, yaw 0, HP 80; western entrance cliff, no transfer or key | Same card and inputs; first compared difference at 5067 (accepted finish-11 vblank-period deviation); same end pose/HP, unequal `rand_calls` | P-S2.1, P-S2.2 |

The route uses `doorroute.Walker`, with hand-chosen waypoints south of the central wall and up its western slope, then a
held westward jump. PC `--cd-timing cpu` replay takes every press. A passive PC observer at pass 5790 reads area 0,
chapter 6 and the relevant A7 flags clear (`44`, `4C`, `534`..`536`, `63E`, `63F`, `640`). The saved player selector
`+0x16B` is zero; no interaction or completion flag was forged. The fresh card retains New Game's other saved flags.
No st13 transfer, boss activation/kill, live key acquisition (`44`) or exit after completion is credited. st13/st14's
sub-gate names remain provisional as in `pc-ahead.md`; this segment's confirmed location is its stage-10 woods start.

| Problem | Size | Evidence and next work |
| --- | --- | --- |
| P-S2.1 — western entrance approach remains incomplete | M, about half a day of route work | The table's area-0 door 1 is at `(-6704,-1536,6280)` and targets st13. The route ends on the lower ground at y=-1. Direct steering, northern detours, short and held jumps did not produce a transfer. A separate diagnostic card with saved selector `+0x16B=1` crosses the first ledge but returns to lower ground; CIRCLE near the door's x/z still does not transfer. That altered card is excluded from the segment and its Redux claim. Find and replay a walkable approach at the required height, checking passive stage/area changes after CIRCLE, then continue A7's live events. This is a wayfinding/height coverage gap; no PC-only game defect is established. |
| P-S2.2 — accepted finish-11 vblank-period difference | Acknowledged, no work | With CPU timing, PC finishes CD request 11 at pass 5066 and Redux at 5067; the first compared difference is `gmode` at 5067 (PC 2 / Redux 1). This is the accepted 150-tick vblank-period deviation (`docs/lane-rules.md`, 2026-11-11 11:25 PC timing decision and 12:25 clarification; m7-inphase3). That study closes Clozer's state and `rand_calls` differences with a scratch 149.978-tick vblank. This segment's first pose difference at 5553 and end `rand_calls` 157 / 174 were not separately traced; its end pose/HP agree, but strict equality is not claimed. No runtime deferral or new timing investigation is requested. |

Regenerate the input locally (the `--save-card` name must be unused; it creates a new card). Both replays use the **same**
resulting card; no card or RAM data is tracked. This exact recipe was repeated under a second output name and produced the
same SHA-256, `be9a45694ca091324410ac98aa8849739d256664a7e9c98ff0feefe4061afe2f`.

```sh
mkdir -p build/pc/segroute2
nice -n 19 .venv/bin/python tools/pc/game_run.py \
    --press cd:9+400 START --press cd:9+700 CROSS --frames 8100 \
    --save-at pass:8000 0 --save-card segroute2-base.mcd --save-stage 10 --save-entry 0 \
    --save-pos=2783,-1537,6362,0 --timeout 120 --log build/pc/segroute2/generate.log \
    -- --no-audio --cd-timing cpu
.venv/bin/python tools/pc/story_card.py build/pc/cards/segroute2-base.mcd \
    build/pc/segroute2/clozer.mcd --chapter 6
nice -n 19 .venv/bin/python tools/pc/jev_play.py replay config/pc_play_seg_clozer_approach.press \
    --backend pc --card1 build/pc/segroute2/clozer.mcd --cd-timing cpu \
    --end-pass 5790 --from-pass 1 --step 1 --out build/pc/segroute2/final-pc
nice -n 19 .venv/bin/python tools/pc/jev_play.py replay config/pc_play_seg_clozer_approach.press \
    --backend redux --card1 build/pc/segroute2/clozer.mcd \
    --redux ~/MML1/bin/pcsx-redux/pcsx-redux --compare build/pc/segroute2/final-pc/probe.log \
    --watch 0x800C1B60:0x4,0x800BE378:0x100 --watch-from 5788 --watch-every 1 \
    --shots 5300,5789 --out build/pc/segroute2/final-redux
```

`replay --compare` exits 1 for the acknowledged P-S2.2 difference; successful completion is not a SAME verdict. Ignored evidence is under
`build/pc/segroute2/`: `final-pc/`, `final-redux/`, `final-pc-watch.jsonl` and the route experiments' `walker.log` files.
`release-check` is absent at the task's merge base `6350c6280166009bb0733ad2e855b4e1b0552f89`; no release milestone is added.

### Clozer return road and equipment detour (m7-segroute3-r1)

These files retain the complete approach above and use the **same chapter-only card and recipe**, including its zero
saved jump selector. They record ordinary movement, jumps and CIRCLE interactions. No A7 interaction/completion flag or
equipment selector was added to the card. The rear-ruins and northern-road files are separate branches of the return road.

| Segment | Verified end (PC and Redux) | End `rand_calls`, PC / Redux | Coverage |
| --- | --- | --- | --- |
| `config/pc_play_seg_clozer_return_road.press` (217 presses) | Pass 7000, stage 17 (st11), area 0, `(-3456,-513,1792)`, yaw 3072, HP 80, gmode 3 | 460 / 443 | Turn uphill, jump the stair risers, return across the woods and use st0a door 0 |
| `config/pc_play_seg_clozer_ruins_entry.press` (316 presses) | Pass 8000, stage 9 (st09), area 8, `(256,-1,-6272)`, yaw 2048, HP 80, gmode 3 | 584 / 565 | Bypass the road thicket, take the southern path and use st11 door 2 |
| `config/pc_play_seg_clozer_yass_entry.press` (448 presses) | Pass 8700, stage 16 (st10), area 0, `(8448,-513,-4480)`, yaw 2048, HP 80, gmode 3 | 820 / 785 | From the return road, use its northern door 0 |
| `config/pc_play_seg_clozer_cityhall_entry.press` (750 presses) | Pass 11200, stage 6 (st06), area 0, `(512,-769,7168)`, yaw 0, HP 80, gmode 3 | 1665 / 1595 | Follow the western Yass loop, take a wide line west of the narrow approach and use its door 0 |
| `config/pc_play_seg_clozer_downtown_entry.press` (921 presses) | Pass 12500, stage 5 (st05), area 0, `(1024,-1,9216)`, yaw 0, HP 80, gmode 3 | 1951 / 1917 | Pass east of City Hall's building, follow the southern road and use st06 door 2 |
| `config/pc_play_seg_clozer_market_entry.press` (927 presses) | Pass 13900, stage 4 (st04), area 0, `(-3584,-1,3072)`, yaw 2048, HP 80, gmode 3 | 2254 / 2225 | From Downtown, hold east and north against the boundary walls, align westward with the gate and use st05 door 0 |
| `config/pc_play_seg_clozer_forest_entry.press` (1167 presses) | Pass 15700, stage 3 (st03), area 2, `(6144,-1,24576)`, yaw 2136, HP 80, gmode 3 | 2511 / 2457 | Walk north through Market and use st04 door 0 |
| `config/pc_play_seg_clozer_cardon_front.press` (1549 presses) | Pass 18800, stage 12 (st0c), area 0, `(-6912,-1,8576)`, yaw 0, HP 80, gmode 3 | 2953 / 2881 | Walk north through forest areas 2, 1 and 0, then use area 0 door 1 |
| `config/pc_play_seg_clozer_cardon_inner.press` (1897 presses) | Pass 24000, stage 14 (st0e), area 0, `(-3179,-418,2816)`, yaw 2048, HP 80, gmode 3 | 126663 / 127554 | Continue around the front rock face, use st0c door 1 and wait through live scene 18 |
| `config/pc_play_seg_clozer_cardon_area1.press` (1978 presses) | Pass 24700, stage 14 (st0e), area 1, `(-768,-385,1120)`, yaw 0, HP 80, gmode 3 | 184966 / 186096 | From the inner entrance, walk east, face door 2 and CIRCLE, then wait through the area transfer |
| `config/pc_play_seg_clozer_cardon_area2.press` (2084 presses) | Pass 25600, stage 14 (st0e), area 2, `(-768,-1,-6560)`, yaw 0, HP 80, gmode 3 | 186562 / 187722 | Follow the wide eastern corridor in area 1, face the northern door and CIRCLE, then wait through the transfer |

PC `doorroute.Walker` supplied movement toward hand-picked waypoints, with fixed boundary-alignment holds in Downtown; the scripts include the resulting actual presses,
with close approaches and facing adjustments before CIRCLE. Each was replayed from the card to the table's fixed end
pass on both backends, with zero probe errors. End pose, HP and play mode agree; strict state equality does not.
Passive stage/area and flag observations retain chapter 6, selector `+0x16B=0`, and clear A7 flags `44`, `4C`,
`534`..`536`, `63E`, `63F`, `640`. No st13 entry, boss activation/kill, live `44` acquisition or completed exit is credited.

| Problem | Size | Evidence and next work |
| --- | --- | --- |
| P-S3.1 — western entrance height, continuing P-S2.1 | M, route/equipment work | An ordinary-selector retry reaches `(-6703,-1,6224)` and still does not transfer. Its passive trigger probe returns 0 in the sampled approach frames; the door's trigger band is y=-1601..-1471, while this attempt remains on lower ground. The first ledge's sampled rise is 417 units; the observed ordinary jump rose 174, and its sampled extra upward probe was 152. These bounded observations do not prove every route impossible. Find a reachable upper approach or acquire suitable equipment through live play; do not forge the selector. |
| P-S3.2 — first later difference after accepted finish 11 | Acknowledged phase consequence; later differences bounded | All eleven comparisons first differ at 5067 (`gmode` 2 / 1, P-S2.2), agree on all compared fields again at 5070, then first differ at 5081 (`rand_calls` 8 / 4). Passive call observations put four draws for actors `800A0B48` and `800A0F08` at PC pass 5080 versus Redux 5081, through st0a `func_80107D7C` and `func_801077D4` (Redux return sites `80107D9C`, `8010792C`). This is inherited actor phase after the accepted finish-11 deviation, consistent with m7-inphase3's scratch-vblank control. Later unequal random counts and pose splits were not each traced and are not all individually acknowledged. No new timing change is requested. |
| P-S3.3 — equipment detour remains partial | M, route/story-precondition work | The shared route reaches Cardon front, the inner entrance and areas 1 and 2 (st0e); the rear-ruins branch has not reached st13. The detour toward Cardon investigates an equipment route: [MMHP's hints](https://mmhp.net/GameHints/MML1.html) place the Spring Set in Cardon and describe Roll's Jump Springs development. Neither item nor upgrade has been acquired in this segment. Continue with the same card and actual inputs, and compare each later milestone before treating it as shared progress. |
| P-S3.4 — narrow and traffic-exposed routes split later | M, later input/contact divergence | The first narrow Yass attempt splits physically at pass 10313 (z=-4175 / -4194) and Redux catches the corner; the wider committed route reaches City Hall on both. Earlier Downtown-to-Market attempts reach Market on PC but remain in Downtown on Redux. Their first later movement/contact causes were not traced, and these failed inputs are excluded from the shared milestone table. Holding against the east and north boundaries before approaching the Downtown gate gives the shared Market route above. A narrow Cardon continuation also stalls under fire; only the later wide route is eligible for milestone credit after both replays. |
| P-S3.5 — Cardon scene follows a zero animation entry | Fixed native pointer translation; later route coverage bounded | Same-card Redux reaches stage 14 (st0e) after Cardon scene 18. Passive watches show animation 0x80 and its zero table entry on Redux too, with low-RAM entry data, while PC stopped in `Actor_anim_select` and then `Actor_anim_start`. Their original unconditional word loads, and the shared pose reader’s frame-index byte, frame-list word and packed-frame address, now use the existing `PS1_P_LOW` translation. No card, scene flag or animation is substituted; `make check` preserves PS1 bytes. Focused synthetic tests cover normal and low entries; restoring each old pointer read kills its regression. The fixed replay reaches the same st0e area 0 pose/HP/play mode as Redux at pass 24000, with different random counts. This does not establish complete low-RAM animation equivalence: Redux’s low entry initially reads word 3, while native low RAM starts at zero. The next right-door transfer reaches the same area-1 endpoint at pass 24700; the wide continuation reaches the same area-2 endpoint at 25600. Chest acquisition probes remain exploratory; no equipment acquisition is credited. End-state evidence is in the milestone table above. Open residual (size S): passively watch writes to 0x00000000..0x00000003 from boot to scene 18 in Redux to identify whether BIOS or game code writes the observed 3; then decide whether native low RAM should seed that observed value or the difference is acknowledged, under the black-box BIOS rule in `docs/legal.md`. |

Route bounds, excluded from milestone credit (P-S3.3):

- The area-1 direct chest approach ends at pass 26552, `(-8159,-1,-3811)`, HP 48, below the chest's y=-1153 ledge.
- The area-2 direct chest probe ends at 28800, `(-2015,-1,-9773)`, HP 36, stalled before `(-2816,-8960)`; its jump-input variant ends at 28600, HP 4.
- The area-0 western jump probe stays at x=-4063 on the y=-385 side of the y=-769 platform.
- The underground alternative meets a 384-unit bridge the ordinary jump does not mount.
- An older exit/re-entry sets flag `1FF` but still crashes; it earns no completed exit credit.

Replay each new file with its table end pass; for example:

```sh
nice -n 19 .venv/bin/python tools/pc/jev_play.py replay config/pc_play_seg_clozer_cityhall_entry.press \
    --backend pc --card1 build/pc/segroute2/clozer.mcd --cd-timing cpu \
    --end-pass 11200 --from-pass 1 --step 1 --out build/pc/segroute3/cityhall-entry-pc
nice -n 19 .venv/bin/python tools/pc/jev_play.py replay config/pc_play_seg_clozer_cityhall_entry.press \
    --backend redux --card1 build/pc/segroute2/clozer.mcd --redux ~/MML1/bin/pcsx-redux/pcsx-redux \
    --end-pass 11200 --from-pass 1 --step 1 --compare build/pc/segroute3/cityhall-entry-pc/probe.log \
    --out build/pc/segroute3/cityhall-entry-redux
```

The expected comparison result is DIFFERENT, not SAME. Ignored evidence is under `build/pc/segroute3/`:
`return-road-{pc,redux}/`, `ruins-entry-{pc,redux}/`, `yass-entry-{pc,redux}/`, `cityhall-entry-{pc,redux}/`,
`downtown-entry-{pc,redux}/`, `market-boundary-pc-full/`, `market-boundary-redux/`, `forest-boundary-{pc,redux}/`, `cardon-boundary-{pc,redux}/`, `cardon-inner-chain-pc/`, `cardon-inner-wait-redux/`, `cardon-area1-{pc,redux}/`, `cardon-area2-{pc,redux}/`, `comparisons.json`, the corrected passive watch runs and local route experiments. Each new milestone's file, card recipe
and end state is in the milestone table above; `tools/pc/release_check.py` is unchanged.

### Clozer Jump Springs test (m7-segroute10-r1)

This continues the stage-10 / chapter-6 Clozer survey with the named **forged test** preset
[`--equipment jump-springs`](pc-ahead.md#the---equipment-jump-springs-recipe-forged-m7-segroute10).
It owns flag `0x521` and enables saved Player_work `+0x16B` bit 0. It preserves other selector bits and equipment;
no live Spring Set acquisition, Roll development, key, boss or completed exit is credited. Stage 10 is decimal
(st0a); the intended door-1 destination st13 is hexadecimal (stage 19 decimal).

| New route file | Start and method | Verified end on the same card, PC and Redux | Limit |
| --- | --- | --- | --- |
| `config/pc_play_seg_clozer_jump_ledge.press` (77 presses) | Chapter 6, stage 10 / area 0, `(2783,-1537,6362,0)`; segroute2 waypoint inputs with a 28-pass final westward CROSS hold | Pass 5790, stage 10 / area 0, `(-6575,-417,6303)`, yaw 0, HP 80, game mode 3, actor mode 0, window 29, `rand_calls=156`; both end normally with zero errors and midpass stops | First shelf only; door 1, st13 and its boss remain unverified (P-S10.1) |

The file header contains the complete fresh-card recipe. First generate the chapter-6 Clozer input with the recipe
in [Clozer Woods start](#clozer-woods-start-stage-10--chapter-6-m7-segroute2-r1), then apply:

```sh
.venv/bin/python tools/pc/story_card.py build/pc/segroute2/clozer.mcd \
    build/pc/segroute10/jump.mcd --equipment jump-springs
nice -n 19 .venv/bin/python tools/pc/jev_play.py replay config/pc_play_seg_clozer_jump_ledge.press \
    --backend pc --card1 build/pc/segroute10/jump.mcd --cd-timing cpu \
    --end-pass 5790 --from-pass 1 --step 1 --out build/pc/segroute10/ledge-cd-pc
nice -n 19 .venv/bin/python tools/pc/jev_play.py replay config/pc_play_seg_clozer_jump_ledge.press \
    --backend redux --card1 build/pc/segroute10/jump.mcd \
    --redux ~/MML1/bin/pcsx-redux/pcsx-redux --end-pass 5790 --from-pass 1 --step 1 \
    --watch 0x800C1B60:0x4,0x800BE378:0x100,0x800B531B:0x1 --watch-from 5788 --watch-every 1 \
    --compare build/pc/segroute10/ledge-cd-pc/probe.log --out build/pc/segroute10/ledge-cd-redux
```

The resulting card SHA-256 is `bee9c1dcd9143bc14f150e58e3f7c8007df32582344025dc1fe5026ed25551fd`.
Both backends read that exact card. All movement presses use CD-request-11 completion offsets; Continue uses
request 9. The observed request-11 anchor is pass 5065 on PC and 5066 on Redux, so movement starts at
`cd:11+235` on their respective passes 5300 and 5301. Passive PC end-pass and Redux pass-5789 watches read
stage/chapter/area bytes `0a000606`, selector `01`, ownership `0x521` set and `0x522` clear. Flags
`44`, `4C`, `534`, `535`, `536`, `63E`, `63F`, `640` remain clear.

| Problem | Size | Evidence and next work |
| --- | --- | --- |
| P-S10.1 — stronger jump reaches the first shelf, upper entrance still open | M, Clozer wayfinding / height coverage | The verified shelf is y=-417; door 1 at `(-6704,-1536,6280)` needs its y=-1601..-1471 trigger band. The stronger held jump rises 492 units in the sampled stationary attempt. Westward and northward second jumps from the shelf peak at y=-909, then fall to lower ground. A separate same-card PC/Redux mound attempt starts at `(-6063,-512,6303)`, peaks at pass 5852 at `(-6295,-1004,6303)`, and ends at pass 5950 at `(-6931,-1,6279)`, yaw 0, HP 80, still stage 10 / area 0 (PC/Redux random counts 217/216). A northern shelf walk falls off its edge; a PC upper-ridge attempt stalls at the western mountain wall near x=-3503, z=9429, rather than reaching the tower. These sampled routes establish neither a working upper approach nor impossibility. Next work stays in Clozer: find a reachable upper approach, verify the door transfer on both backends, then continue st13's live events. |
| P-S10.2 — accepted first timing difference, later trajectory equality unclaimed | Accepted first event; later differences bounded | Both full 1..5790 replays first differ at pass 5067 (`gmode` PC 2 / Redux 1), the accepted finish-11 deviation in P-S2.2 / m7-inphase3 (lane-rules 2026-11-11 11:25 and 12:25); no timing reinvestigation. The comparison is DIFFERENT: 487/5790 state lines differ. The first pose split is pass 5301 and the last 5774; random-count differences start at 5069 and last at 5762. Matching pose, HP, mode and random count at the final shelf do not establish equal trajectories or individually acknowledge every later difference. |

`replay --compare` therefore exits 1 for DIFFERENT. Ignored evidence: `build/pc/segroute10/ledge-cd-pc/`,
`ledge-cd-redux/`, `ledge-cd-watch/`, `moundjump/` and `moundjump-redux/`; the earlier absolute-pass scratch file
is exploratory and is not this committed CD-relative route. The mound continuation is also diagnostic, not a second
committed route or a st13 milestone.

For lane1's release-check integration, the **only new file** needs an end milestone at pass 5790 with the shared
shelf state in the table and the forged Jump Springs card recipe above. No `release_check.py` or milestone YAML
change is made here. The post-freeze PC audit below rechecks this file on the merged CPU timing tree;
the shelf pose/HP remains unchanged, with random calls 157. The old paired trajectory results
above remain historical, and no fresh full-log SAME claim is made.

### Clozer door 1 and bounded st13 survey (m7-segroute13-r1)

This is a **forged survey**, with separate entrance and boss cards. It does not connect the outdoor
approach to the boss, collect all three subkeys in one run, obtain the completed key (flag `44`), or
complete the exit. Stage numbers below are decimal: st0a = 10, st13 = 19.

**Outdoor code and collision.** `src/ovl/st0a/text.c:66` selects its rectangle, spawn list and door list
by area; the built tables contain just area 0. Its two doors are at `(3104,-1536,6400)` (stage 17)
and `(-6704,-1536,6280)` (stage 19 / area 0). There is no second st0a area in these tables.
`func_80050C2C` (`src/main/game_800485E4.c:3439`) tests collision triggers;
`func_800514FC` at line 3695 probes 64 units ahead for a door, and `func_80051970` gates on the record button mask (+0x136 & +0x11E) and state;
`func_800519E4` checks the door lock flag. `func_801004E4` (`src/ovl/st0a/text.c:110`) rebuilds door locks
from the chapter table at `D_80114EF0`: door 1 is locked for chapters 0..7 and unlocked for 8..11.
A forged chapter-6 card therefore cannot test its transfer merely by standing in the band.

A private loaded PC snapshot, decoded by `tools/pc/stage_collision.py` using rectangle `0x80164004`,
has cell base `0x8015C000` and tile table `0x8016400C`. Box `0x801AD390`, parts `0x801AE788`,
is x=-6753..-6655, z=6207..6353, y=-1601..-1471, type `0x201`, flag `0x8000`.
The adjacent platform includes boxes `0x801AD3E0` (x=-7265..-6655, z=6415..6657) and
`0x801AD3F0` (x=-6897..-6655, z=6047..6657), both with top -1537. Lower records include the
-417 mound near x=-6481..-5935, z=6143..6657. The decoder reports raw record bounds and types;
it does not evaluate slope footprints, flat negative tiles, or traversability. Those bounds do not
prove that a ramp is absent. The chapter controller (`text.c:120`) and sampled spawn/actor paths
provided no demonstrated input route up to the band within the two-hour outdoor budget. No new
outdoor jump search was performed. The real way up remains P-S13.1; the forged start below is why
indoor testing can proceed, not a claimed solution to that wayfinding problem.

**Card recipes.** Generate a fresh base with the normal New Game path, then Continue from the forged
card. The title option writes fullwidth `FORGED SURVEY` into the save-image title; it preserves the
icon and other saves and reseals the image. Both cards start with `44`, `53`, `534`, `535`, `536`
clear. No progression/key flags are supplied. `maingate` is the existing forged 96-HP, damage-cut and
Shining Laser loadout documented in `pc-ahead.md`; it is not equipment earned by this route.

```sh
.venv/bin/python tools/pc/game_run.py --press cd:9+400 START --press cd:9+700 CROSS \
    --frames 8100 --save-at pass:8000 0 --save-card segroute13-door1-base.mcd \
    --save-stage 10 --save-entry 0 --save-pos=-6704,-1537,6160,2048 --timeout 120 \
    --log build/pc/segroute13/door1-base.log -- --no-audio --cd-timing cpu
.venv/bin/python tools/pc/story_card.py build/pc/cards/segroute13-door1-base.mcd \
    build/pc/segroute13/door1-ch8.mcd --chapter 8 --equipment maingate --mark-forged
# Separate isolated boss start; not a continuation of the door1 card:
.venv/bin/python tools/pc/game_run.py --press cd:9+400 START --press cd:9+700 CROSS \
    --frames 8100 --save-at pass:8000 0 --save-card segroute13-boss-center-base.mcd \
    --save-stage 19 --save-entry 7 --save-pos=256,-1,2000,0 --timeout 120 \
    --log build/pc/segroute13/boss-base.log -- --no-audio --cd-timing cpu
.venv/bin/python tools/pc/story_card.py build/pc/cards/segroute13-boss-center-base.mcd \
    build/pc/segroute13/boss-center.mcd --chapter 8 --equipment maingate --mark-forged
```

**Lane1 endpoint requests.** Every new file below is a full Continue replay, not a suffix. All use
CD-relative presses. Register an endpoint for **each** file when integrating it into release-check;
this lane changes neither the runner nor its YAML. At each listed end the common fields are stage
19, window 38 (`0x26`), game mode 3, actor mode 13, errors 0, midpass stops 0. Coordinates are x/y/z.
The requested area and key flags must also be checked; a pose alone is not key acquisition.

| File in `config/` | Card | End pass and bounded endpoint | Same-card Redux result / milestone |
| --- | --- | --- | --- |
| `pc_play_seg_clozer_door1.press` | door1-ch8 | 5700; area 0; `(-256,-34,-876)`, yaw 2048, HP 96, random calls 73 | Door 1 transfer; PC/Redux endpoint equal |
| `pc_play_seg_st13_console.press` | door1-ch8 | 10000; area 3; `(-256,-1,1952)`, yaw 0, HP 96 | PC/Redux pose, HP and modes equal; random calls 377/373. Live console `4C`, area 0→1→2→1→3. |
| `pc_play_seg_st13_a9.press` | door1-ch8 | 12500; area 9; `(-4352,-1153,-1120)`, yaw 0, HP 96 | PC/Redux pose, HP and modes equal; random calls 9629/9625. Area 3→4→5→9. |
| `pc_play_seg_st13_left_key.press` | door1-ch8 | 19200; area 8; `(-6301,-1,770)`, yaw 1128, HP 72, random calls 13350 | PC/Redux endpoint equal, `535` and chest-open `459` set; `534`, `536`, `53`, `44` clear. |
| `pc_play_seg_st13_boss_right_key.press` | boss-center | 13800; area 8; `(3741,-769,738)`, yaw 3052, HP 32, random calls 475 | Isolated boss defeated, `53`, `536`, chest-open `45A` set; `534`, `535`, `44` clear. PC/Redux endpoint and flags equal. |

The left-key prefix reaches area 8 via area 9's ground exit. At pass 16500 its PC pose is
`(-1247,-1,-223)` and Redux is `(-1247,-1,-255)`, both yaw 2048 / HP 72; their final left-key poses
converge. Endpoint equality does not establish equal trajectories. Earlier accepted finish-11 timing
differences remain as P-S2.2; this task does not reclassify later differences as accepted timing.
The isolated boss run first kites and fires the Shining Laser, then sweeps the three enemies. At
pass 11100 both backends end area 7 at `(-1632,-1,1369)`, yaw 3236, HP 32, random calls 475;
all three boss HP values are zero and live flag `53` unlocks the area-7 exit. The right chest faces
west: approach its west side and face roughly yaw 3072 before CIRCLE. The left chest faces east.

The relevant controllers are `src/ovl/st13/text.c:156` (area 0), `text.c:182` and `text.c:197` (locks and
console progression), `text_80104F90.c:1714` (three item flags `534/535/536`, display flags
`63E/63F/640`), `text_8011417C.c:704` (all boss HP zero, sets `53` and clears the door lock), and
`text_8011417C.c:766` (flag-driven exit to stage 22). The key-display controller counts subkeys;
it does not itself prove acquisition of completed flag `44`. The raised area-6 boss entrance and
area-5 right-key platform remain untraversed by this continuous entrance route.

| ID | Impact | Finding / remaining work |
| --- | --- | --- |
| P-S13.1 — outdoor route unresolved | M, wayfinding | Code identifies the band, chapter lock and destination, but no input route up was established in the bounded investigation. Preserve P-S10.1. |
| P-S13.2 — forged entrance and console | Survey coverage | Door1-ch8 tests the actual door transfer and console `4C` without forging those live progression flags. It does not earn the chapter or equipment. |
| P-S13.3 — ground detour and left subkey | Survey coverage, trajectory split | Area 9→8 reaches live `535`; the 32-unit Z split at pass 16500 reconverges by the end. No whole-run SAME claim. |
| P-S13.4 — isolated boss and right subkey | Survey coverage | A separately forged area-7 position wins the boss and reaches live `536`. It is not a continuous entrance-to-boss route. |
| P-S13.5 — full key and completed exit missing | M, M10 completion | Live `534`, all three keys in one run, completed key `44`, and the stage-22 exit remain unverified. No PC stop or wrong behaviour was isolated; no game C or PC runtime fix is claimed. |
| P-S13.6 — freeze replay completed by segroute17 | Resolved release prerequisite | The post-freeze audit below re-records all five files on a merged tree containing `5785c71dd`, with fresh same-card Redux endpoints and flags. Use that audit for 1.0 integration; the original results above remain historical. |

Reproduce each segment with `tools/pc/jev_play.py replay FILE --backend pc --card1 CARD --cd-timing cpu
--end-pass END --from-pass 1 --step 1 --out build/pc/segroute13/NAME-pc`, then the same card, file and
end pass with `--backend redux --redux /home/chris/MML1/bin/pcsx-redux/pcsx-redux`. Results above
are bounded endpoints and watched flags, not full-log equality. Raw logs, pictures, cards and private
PC snapshots remain ignored under `build/pc/segroute13/`; none is committed.

### Post-freeze Clozer endpoint audit (m7-segroute17-r1)

This audit supersedes the pre-freeze endpoint/random-count numbers above for lane1’s 1.0 release integration. The merged tree contains `5785c71dd`. All 18 existing files were replayed from boot on freshly regenerated cards with PC CPU CD timing; every listed end pose, yaw, HP, area and mode still reaches its old bound. No earlier file required an input repair. The five segroute13 files were also re-recorded on Redux with the same fresh cards and carry `re-recorded after 5785c71dd` in their headers. Their press bodies remain unchanged. This is endpoint evidence, not a whole-run SAME result.

In this table stage/area/window are decimal. Every PC run ends normally with errors=0, midpass=0, game mode 3; actor mode is 0 for the first 13 files and 13 for the five st13 files. The old random-count pair is the recorded PC/Redux result in the preceding sections. A single new count means a fresh **PC-only** stability audit; the five new pairs include a fresh Redux replay. Old Redux results are not promoted to new-freeze evidence.

| File under `config/` | Card | End pass; stage/area/window | x/y/z; yaw; HP (old = new) | Old PC/Redux random calls → new PC[/Redux] |
| --- | --- | --- | --- | --- |
| `pc_play_seg_clozer_approach.press` | clozer | 5790; 10/0/29 | `(-5903,-1,6384)`; 0; 80 | 157/174 → 157 |
| `pc_play_seg_clozer_jump_ledge.press` | jump | 5790; 10/0/29 | `(-6575,-417,6303)`; 0; 80 | 156/156 → 157 |
| `pc_play_seg_clozer_return_road.press` | clozer | 7000; 17/0/36 | `(-3456,-513,1792)`; 3072; 80 | 460/443 → 438 |
| `pc_play_seg_clozer_ruins_entry.press` | clozer | 8000; 9/8/28 | `(256,-1,-6272)`; 2048; 80 | 584/565 → 566 |
| `pc_play_seg_clozer_yass_entry.press` | clozer | 8700; 16/0/35 | `(8448,-513,-4480)`; 2048; 80 | 820/785 → 793 |
| `pc_play_seg_clozer_cityhall_entry.press` | clozer | 11200; 6/0/25 | `(512,-769,7168)`; 0; 80 | 1665/1595 → 1567 |
| `pc_play_seg_clozer_downtown_entry.press` | clozer | 12500; 5/0/24 | `(1024,-1,9216)`; 0; 80 | 1951/1917 → 1889 |
| `pc_play_seg_clozer_market_entry.press` | clozer | 13900; 4/0/23 | `(-3584,-1,3072)`; 2048; 80 | 2254/2225 → 2219 |
| `pc_play_seg_clozer_forest_entry.press` | clozer | 15700; 3/2/22 | `(6144,-1,24576)`; 2136; 80 | 2511/2457 → 2442 |
| `pc_play_seg_clozer_cardon_front.press` | clozer | 18800; 12/0/31 | `(-6912,-1,8576)`; 0; 80 | 2953/2881 → 2875 |
| `pc_play_seg_clozer_cardon_inner.press` | clozer | 24000; 14/0/33 | `(-3179,-418,2816)`; 2048; 80 | 126663/127554 → 127431 |
| `pc_play_seg_clozer_cardon_area1.press` | clozer | 24700; 14/1/33 | `(-768,-385,1120)`; 0; 80 | 184966/186096 → 184928 |
| `pc_play_seg_clozer_cardon_area2.press` | clozer | 25600; 14/2/33 | `(-768,-1,-6560)`; 0; 80 | 186562/187722 → 186524 |
| `pc_play_seg_clozer_door1.press` | door1 | 5700; 19/0/38 | `(-256,-34,-876)`; 2048; 96 | 73/73 → 73/73 |
| `pc_play_seg_st13_console.press` | door1 | 10000; 19/3/38 | `(-256,-1,1952)`; 0; 96 | 377/373 → 377/373 |
| `pc_play_seg_st13_a9.press` | door1 | 12500; 19/9/38 | `(-4352,-1153,-1120)`; 0; 96 | 9629/9625 → 9629/9625 |
| `pc_play_seg_st13_left_key.press` | door1 | 19200; 19/8/38 | `(-6301,-1,770)`; 1128; 72 | 13350/13350 → 13350/13350 |
| `pc_play_seg_st13_boss_right_key.press` | boss | 13800; 19/8/38 | `(3741,-769,738)`; 3052; 32 | 475/475 → 475/475 |

Cards: `clozer` is the chapter-6-only outdoor recipe above; `jump` adds the documented Jump Springs equipment only. `door1` and `boss` use the two chapter-8 / maingate-loadout recipes in the preceding section. This audit regenerated their New Game bases as `segroute17-clozer-base.mcd`, `segroute17-door1-base.mcd`, and `segroute17-boss-base.mcd`, with the same save poses/areas and CPU timing. Forge outputs are ignored `build/pc/segroute17/{clozer,jump,door1,boss}.mcd`. No live key, boss, console or story-reward flag was supplied.

**Fresh flag evidence.** Passive PC endpoint reads and Redux 60-pass watches confirm chapter pair 8/8 throughout the five st13 ends. Door1 leaves `44/4C/53/534/535/536` clear. Console and area-9 leave `4C` set. Left-key ends with `4C/459/535` set and `44/53/534/536` clear. Boss/right-key ends with `53/45A/536` set and `44/4C/534/535` clear. Redux first samples console `4C` at pass 7740, left `459/535` at 18300, boss `53` at 6360, right `45A/536` at 13020. These are sample bounds, not exact flag-write passes; last Redux samples precede the ends by at most 60 passes. The two keys still belong to separate runs. Preserve P-S13.1, P-S13.3 and P-S13.5.

**Bounded chapter-6 return.** `config/pc_play_seg_clozer_return_forest.press` is a new 1466-press, entirely CD-relative route from the same chapter-only `clozer` card. On PC it returns through stage 17 → 16 → 6 → 5 → 4 → stage 3 area 2, continues to area 1, approaches the chapter-6 kind-`49` NPC near `(-2071,-1,670)`, faces north and presses CIRCLE. It does not establish the NPC’s identity or a SUPPORT launch interaction. PC ends at pass 18300, stage 3 / area 1 / window 22, `(-2000,-1,875)`, yaw 4056, HP 80, game mode 3 / actor mode 0, random calls 2797, errors=midpass=0. Its current/pending chapter remains 6/6, and `528/529/53D/55/2EB` remain clear. The support-car byte triple (`Game_work+0x78..0x7A`) is `00,03,01`: the parked stage/area was updated by the forest controller, but its active byte is zero. No state-5 SUPPORT visit occurred.

The same card and all 1466 presses were replayed on Redux after the freeze. All press-downs fired, but the return misses the PC endpoint: pass 18300, stage 3 / area 1 / window 22, `(1323,-1,8102)`, yaw 4072, HP 80, game mode 3 / actor mode 0, random calls 3002, errors=midpass=0. The last watch at 18240 reads chapter pair 6/6, the same inactive car triple `00,03,01`, and `528/529/53D/55/2EB` clear. No sampled state-5 SUPPORT visit occurred. This is a **failed shared return**, not a completed chapter-6 route or a Redux-verified NPC endpoint. It needs a new recording before a shared release milestone can be registered.

The chapter-6 forest spawn groups were decoded from the built st03 ELF: area 0 has kind `13` at `(810,-1,-15448)`; area 1 has kind `49` at `(-2071,-1,670)`. Neither is evidence of the common support-car record. `func_8002EA50` (`src/main/game_8002D004.c:943`) creates a kind-`60`, selector-`11` car only with its active byte nonzero and its parked stage/area matching. The forged start has that byte zero and lacks the natural yellow/red reward flags. Walking to both forest NPC positions did not supply the missing takeoff path. Scratch wall/turn attempts and an earlier off-by-one CD conversion are diagnostic only; only the committed file’s final replay is counted.

| ID | Impact | Result / remaining work |
| --- | --- | --- |
| P-S17.1 — chapter-6 goal at this audit | Historical; updated by segroute19 below | At the segroute17 bound, no input run earned `529`, selected Roll destination 2 or reached chapter 7. The later segroute19 recording below earns these from lane1’s Lake card plus disclosed earlier-story prerequisites; its shared-backend and natural-prerequisite limits remain explicit. The chapter-only Clozer return still earns neither reward nor launch. |
| P-S17.2 — return is wayfinding only | Bounded survey | PC reaches the forest NPC; same-card Redux misses that endpoint. Neither reaches an active support car or launch. Keep the separate backend bounds as diagnostics; repair and recheck before release credit. |
| P-S13.6 — freeze replay completed | Resolved release prerequisite | All five segroute13 recordings were re-recorded on the merged CPU timing tree on PC and same-card Redux. Their old endpoints remain valid. Earlier 13 PC audits also retain their poses/HP; use the new random counts above. This does not close the remaining Clozer key/exit or whole-trajectory gaps. |

**Lane1 integration.** Register all 18 existing endpoints above. Keep the new return attempt as a diagnostic with separate PC/Redux bounds; it does not qualify as a shared release milestone. Use the card named in each row, exact stage/area/window/HP/modes, pose with the runner’s normal tolerance, and the listed key/console flag requirements. Require every press to fire. Do not require old random counts on the frozen tree or treat a forged chapter/loadout as earned progression. The first 13 rows are PC-only refreshes; the five paired st13 rows have fresh matching Redux endpoints. The return was checked on Redux and failed to reach its PC bound. `release_check.py` and its YAML are unchanged by this task.

Reproduce with `tools/pc/jev_play.py replay FILE --backend pc --card1 CARD --cd-timing cpu --end-pass END --from-pass 1 --step 1 --out build/pc/segroute17/NAME-pc`. For Redux use the same FILE/CARD/END, `--backend redux --redux /home/chris/MML1/bin/pcsx-redux/pcsx-redux`; add `--watch 0x800C1B60:0x4,0x800BE378:0x100 --watch-every 60 --watch-from 5300` for the st13 flag sample bounds. The return’s Redux schedule is `--from-pass 4900 --step 60` and its watch also reads `0x800C1B88:0x3`. All raw logs, cards, pictures and private PC reads stay ignored under `build/pc/segroute17/`. No game code, runtime, timing or parser change was made.

### Lake takeoff and air battle (m7-segroute19-r1)

Both new recordings were made on lane3 after freeze `5785c71dd`, with PC CPU CD timing. Times and buttons are the only new recording data committed. No game C, PC runtime, timing, card-forger, input-runner or release YAML change was needed. The earlier segroute17 review notes 1–4 were committed first as `segroute17 review notes`; note 5 belongs to the orchestrator.

**6 → 7, with the prior-story gaps retained.** `config/pc_play_seg_lake_takeoff.press` has 2266 CD-relative presses. Its first 2097 presses are exactly lane1's `pc_play_seg_lake_return.press` (m7-segroute11's frozen boss/return recording). The extension takes Wily's boat back to the workshop, enters the front door, leaves through the second inside side door, walks to the support car at stage 8 / area 0 and selects Roll with menu choice 0. Roll's destination-2 result enters stage 24 / area 0 and scene `30`; its finish transfers to stage 27 / area 6. This earns the launch, rather than forging its reward or finish flags.

The card is still an artificial chapter-6 start. Generate `segroute19-lake-car-base.mcd` with New Game inputs `cd:9+400 START`, `cd:9+700 CROSS`, save `pass:8000` slot 0, `--save-stage 20 --save-entry 4 --save-pos=-256,-1,400,2048 --save-car 8,0`, through frame 8100 (generator CD timing off). Then run `tools/pc/story_card.py` with `--chapter 6 --equipment maingate --set-flag 0x1e --set-flag 0x1f --set-flag 0x531 --set-flag 0x532 --set-flag 0x533 --set-flag 0x521 --player-byte 0x16b=1 --set-flag 0x528 --set-flag 0x53d`, producing ignored `build/pc/segroute19/lake-car-prior.mcd`. The first flags/loadout reproduce lane1's Lake recipe. `528`, `53D`, and the active parked car are additional earlier-story gaps: the available Lake card does not earn them. `528` also supplies the dependent flags that `story_card.set_flag` models from the game's grant logic. The Lake controller parks the already-active car at stage 8 / area 0; the car record is near `(-6368,-1025,1664)`. The earlier forest NPC walk was neither this car nor a launch route.

Both cards pass their save checksums. The Lake start has `27/41/50/529/54/55/2EB` clear. Passive PC reads at the end confirm those flags set, chapter pair 7/7 and `2A` clear. Thus the red refractor `529`, return flag `54`, launch flags `55/2EB` and chapter increment are input-earned; the keys, loadout, chapter-6 entry and earlier support prerequisites remain forged. This is not a New Game-to-launch proof or a continuous natural chapter-4-to-7 recording.

Same-card Redux was replayed through pass 34000 and **misses the launch bound**. The first cross-backend state difference is pass 11146 (same through 11145): `txt` PC 1390443 / Redux 1390448. The first difference outside text is pass 11155: player Y -1 / -51, with text also different. Of 34000 state pairs, 22781 differ. Redux ends at stage 0 / window 39, `(0,0,0)`, yaw 0, HP 0, game mode 9 (game over), actor mode 0, random calls 28262, errors=midpass=0. Its last watch at 33960 has chapter pair 0/0, `529` set, and `50/54/55/2EB` clear. It never reaches the launch. CD anchors after 30 are not reached. Keep this as a **PC-only launch recording**. The brief assigns this play-phase class, including the older PC-NPC/Redux-miss return, to swfix **m7-cardframe3**; it is cited here without investigating or changing timing.

**7 → 8, the fight and its win condition.** `config/pc_play_seg_air_battle_win.press` contains 2208 CD-relative presses. In `src/ovl/st17/text.c`, area-3 controller `func_80100778:131` starts `34`, then starts `35/36/37` on `605/606/607`. The fight defends the Flutter through five small flyers, a multipart large ship, and a final large foe. In `text_8011552C.c`, `func_8011552C` / `func_801166C8` require all five low death-mask bits; `func_80115780` and `func_80115A24` wait for the large foe's `f0C==1`. Each phase also requires `func_80116900` (Flutter life `D_800C1B6C>0`). Killing only the attackers while losing the Flutter is not a win. `func_80115C24` creates the later large-pool foes with selectors `12` and `0F`. The multipart hit handling is in `text_8010C36C.c`; the final foe's initialization/hit/death sequence is in `text_80109334.c`. `func_8011A574:817–850` finishes scene `37`, restores the player, sets `2A`, increments, and transfers to stage 27 / area 8 at `(112,-1,216)`, yaw 3072.

The recording uses R2+SQUARE for the five flyers, then L1/R1 with SQUARE without R2 to aim at the multipart ship, then an R2+L1+TRIANGLE sweep for the last foe. CROSS advances messages. The live recording used six-pass decisions and `--jev-foe-sel 0x32,0x27,0x4f,0x12,0xf` for pool-16 tracking; that option tracks the small flyers, not the later large-pool records. The later passes used `--jev-foe` HUD tracking, whose observed maxima were 5184 and 2048. First PC live samples with `605/606` set were 10992/18374; transfer to stage 27 / area 8 first appeared at 23420. These are sample bounds, not exact instruction-write times.

Its separate `air.mcd` reuses the late loadout from the Lake recipe and is generated from `segroute19-air-base.mcd`: the same New Game/save timings, `--save-stage 23 --save-entry 3 --save-pos=0,-1,0,0`, then `story_card.py --chapter 7 --equipment maingate`. This supplies the chapter-7 air-battle entry and late equipment; it does not connect the takeoff endpoint to the fight. The loadout supplies attack parts `502/505/514`, third slot `526`, life item `523` (96 max HP), damage-cut flags `53A..53C` and special slot 13 at levels 3/3/3/0, armed with full energy. No `605/606/607/2A`, boss life, death bit or chapter 8 is forged. Passive PC endpoint reads confirm chapter 8/8 and `2A` set; the temporary phase flags clear during unload.

Same-card Redux reports **SAME through pass 24000, all 24000 state samples compared**. There is no first state difference in that bound. Both backends end with random-call count 439353. This is equality of the probe's cross-backend state fields, not pixel equality or a claim about every RAM byte. The tools capture pictures differently; their cross-backend picture hashes are not compared for acceptance.

**Lane1 release bounds.** All PC ends below have errors=midpass=0, game mode 3 / actor mode 0, message/question/text state zero. Both live recordings were converted using a full step-1 PC CD-anchor log, and each converted file was replayed against its complete original PC trace. Use these new files and card recipes, not the old chapter-only Clozer return, for the corresponding bounds. Lane1 owns milestone registration; this task does not edit the YAML.

| File under `config/` | Card; presses | PC end pass; stage/area/window | Pose; yaw; HP; random calls | Progress requirement |
| --- | --- | --- | --- | --- |
| `pc_play_seg_lake_takeoff.press` | `lake-car-prior.mcd`; 2266 | 34000; 27/6/46 | `(-64,-1,192)`; 2048; 84; 57443 | Chapter 7/7; `27/41/50/529/54/55/2EB` set; forged earlier prerequisites remain disclosed. Redux misses this bound; PC-only milestone. |
| `pc_play_seg_air_battle_win.press` | `air.mcd`; 2208 | 24000; 27/8/46 | `(112,-1,216)`; 3072; 53; 439353 | Chapter 8/8 and `2A` set on PC; same-card full-state Redux endpoint matches. |

| ID | Impact | Result / remaining work |
| --- | --- | --- |
| P-S17.1 — earned chapter-6 goal | PC launch recorded; earlier story gaps retained | Lake's red reward, Roll destination 2, takeoff and chapter 7 are now reached by inputs from lane1's Lake recipe plus disclosed earlier `528/53D` and active-car additions. Natural acquisition of these additions and the shared Redux route remain open (m7-cardframe3 play-phase difference). |
| P-S19.1 — air battle victory | Bounded shared fight complete | Both backends win from the same forged chapter-7/loadout card and match all sampled cross-backend state through the chapter-8 endpoint. This does not earn that card's entry or equipment. |
| P-S19.2 — takeoff-to-air connection | Story-route gap | The air-battle file starts separately in stage 23 / area 3. Private input walks reached Flutter areas 7 and 8 but did not enter the fight. A continuous input route from the takeoff endpoint into this fight remains open. |
| P-S19.3 — PC correctness | No new fix required | No crash, hang, missing-function stop or isolated wrong PC behavior occurred. No production-code fix or new C equivalence test is claimed. A rejected two-pass live action and blocked workshop waypoints were recording diagnostics, corrected in private scripts. |

Reproduce each PC bound with `tools/pc/jev_play.py replay FILE --backend pc --card1 CARD --cd-timing cpu --end-pass END --from-pass 1 --step 1 --out build/pc/segroute19/NAME-pc`. Use the same FILE/CARD/END and `--backend redux --redux /home/chris/MML1/bin/pcsx-redux/pcsx-redux --compare PC/probe.log` for the full state schedule. The Lake Redux replay additionally watches `0x800C1B60:0x4,0x800BE378:0x100` every 60 passes from 5300. Cards, raw logs, pictures, private PC snapshots and table decoders remain ignored under `build/pc/segroute19/`; no disc/message bytes or text are committed.
