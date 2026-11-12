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
| 29 | Roll's talk: the card (flags 6 and 0xB) | Y | `card1/walker.log` to (5902, 20487), then UP 3 to (5909, 20391) north of Roll (kind 5, (5921, 20278)) and CIRCLE: st03 `func_8010ACFC` sets event 0x604, the controller (state 2) starts scene 8 with scene state 4: Roll ("I've never seen ones like that before...", `c2-89300.png`), the sub-gate (`c2-89900.png`); in control at pass 90520 facing the sub-gate (`c2-90850.png`). gdb (`s3b.log`): flags FE 3E 01 20 B0 (6 and 0xB set). `config/pc_play_flutter2.press` (6,421 presses, replayed: all down, end (6274, -1, 20746) in stage 3, pass 90850) | the route stops here (time box) | none |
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
   Redux too (P5).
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
9. **P9: odd pictures with geometry next to the camera, not compared on Redux (size M, with P4).** In the area-3 boss fight, with the camera against
   the room's walls, the left part of the picture is black (`f1-sheet.png`), most likely the back-face rule of P5. In the flight
   scene's cockpit shots a large flat dark-red and brown shape covers half of the picture (`br-21550.png`, passes 21350 to 21650)
   and one picture is all brown (`w4-21500.png`); on Kattelox a flat green quad covers the left of the picture when a tree is next to
   the camera (`talk-27760.png`), and scene 2's message stands on an all-green screen (`v-s4-28400.png`). They all look like geometry next to or behind the camera, which the PS1 may draw the same way; only
   a Redux picture of the same moment can say (the scene is input-free, but a Redux run of these press scripts diverges, P4).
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

## How to reproduce

Build: `make pc-game`. Every run writes under `build/pc/play/` (make it first). The walker and the montage tool are local
helpers kept in `.team/pcplay1/` (gitignored): `walker.py ROUTE.json OUTDIR --preamble FILE` drives `pc_game` live through
`tools/pc/jev_pcrun.py` (no network) along waypoints (`routes/area1.json`, `explore1..4.json`, `die.json`).

**CD timing** (m7-cdflip1, 2026-11-11): `pc_game`'s default is now `--cd-timing cpu`. Every New Game route below (`pass:` moments) was made
with the earlier default and leaves its script at the first fight under the new one (pass 1680; `death` 1500), so those commands need
`--cd-timing off` after `game_run.py`'s `--` to give the documented results (the savepoint scripts, `cd:` moments, still work on their card;
the card's generator, a `pass:` route, needs it too); `docs/pc-port.md`, "The default since 2026-11-11".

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
(5,715) and `config/pc_play_flutter2.press` (6,421), whose own presses are partly hand-placed (their headers say which).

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
| P-S4.3 — the Main Gate's front half and its key doors are not routed | Part of A7's key task (M) | The segment starts in area 2 from a forged card. The real way there passes the doors with flags 0x8001..0x8003 (area 0 to 5, area 3 to 1, area 1 to 2; lock slots 1-3, set up from the chapter and story flags at entry), which the three sub-gates' keys open; key acquisition is unproved (A7). Next: after the keys, a route from area 0 (the entry from Kattelox, st09) through those doors to area 2. m7-segroute9-r1: an area-0 survey card (chapter 10, no keys) walks from st09's door to a shut object at z 4303 in the south passage (not a door-list entry; CIRCLE shows a message); flags 0x7E1..0x7E3 are clear and st1a writes none ("On to the ending, and the front half begun", below). m7-segroute12-r1: the shut object is a shutter (st1a kind 0x36, sub 4; spawn entry +0x3C of area 0) that opens when scene flag 0x56 is set or when area 0's kind-0x19 sequence (`func_8012B97C`, started by a type-0x53 map trigger) ends; that sequence needs flag 0x56 after message 1, which no code sets with a constant; that message 1's text sets it is a hypothesis, the writer and its condition are open. 0x7E1..0x7E3 play no part. Next: the 0x53 trigger's tile, then a live walk ("P-S12 low-RAM class sweep, and the front half's shutter", below). |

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
| P-S7.1 — stage 27 (st1b) stops on a black screen after the Main Gate | Explained, and routed on (m7-segroute9-r1) | The forged card's chapter. The win's `func_80105598` raises the pending chapter by one (`func_8001D974`), so the chapter-8 card arrives in chapter 9, whose area-1 controller (`func_8010106C`) only spawns its 8 records and never fades the screen in; chapter 10's (`func_801011B8`) only spawns too. Chapter 11's (`func_80100B84`) starts scene `48`, and st1b's next scene (to stage 30) and st1e's ending are chapter 11's, so the win wants pending chapter 10. A chapter-10 card then hit a PC crash (SIGSEGV in `func_80101724`, scene `48`'s first step: actor slot 5, `f38`, is 0, the PS1 writes low RAM; fixed with `PS1_P_LOW`, MATCH). From there `config/pc_play_seg_maingate_to_ending.press` plays to the title (below, "On to the ending"). Where a live run gets chapter 10 is not traced (st1a's `func_801009E0` raises chapter 8 once flag `56` is set; one more step is needed). |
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
| Scene slot follows (`<StgRec*>->f24..f60` in scene handlers: 41 of the 42 `f34` report sites, 985 slot follows in 46 scripts with `--all`) | Has a matching spawn: 927 follows whose slot the scene's own starter or handlers spawn; the other 58 (9 scripts: st06 `D_801238A4`/`D_801239C0`, st07 `D_80106CF4`, st0a `D_80115470`/`D_801158BC`, st0d `D_8010CEEC`, st17 `D_80121F08`/`D_80122628`) read slots an earlier phase of the same overlay spawns; no follow reads a slot its overlay never spawns. **Not proved nonzero at use:** `func_8001EAE8` returns 0 when its pool is full and `D_800C4C6C[a]` is written only after a successful allocation (`game_8001DDE4.c:433`, 497), so a spawn record shows intent, not a filled slot; no allocation-capacity bound or control-flow proof per use is in hand | Unresolved (allocation-dependent; sized below) | the scratch pass; it finds st1b `D_8010DD68`'s slot 5 (starter `func_80101C00` fills 0-4 and 6), the stop fixed in segroute9, so it sees the class. It pairs records, not allocations |
| st06 `func_80105D20` case 15 (`func_80031824(PS1_P(u8, rec->f34))`) | Not proved: the follows of `f34`/`f38`/`f30` (`text_80105D20.c:265-267`) come before the respawns from `D_80123F4C` (lines 268-269), so those respawns can't make this use safe; slots 4 and 5 are spawned earlier at lines 178 and 294, each a tested allocation | Unresolved (allocation-dependent; sized below) | the control flow of the handler, read for this row; no capacity evidence |
| st05 scene scripts `D_8012E740`/`D_8012E790` (slots 0/1) | Not proved: starter `func_80101330` copies `D_80138088`/`D_8013808C`, written by the actors' inits (`text_8011A194.c:2622`, `text_80116F7C.c:832`) after their own allocations | Unresolved (allocation-dependent; sized below) | the copy shows the source, not that the allocation succeeded |
| st03/st05 `StgTail348.u38.link` (44 sites: st03 `func_80105694`, `func_80106508`, `func_80106950`, `func_80106BBC`, `func_80106E54`; st05 `func_80108324`, `func_80109198`, `func_801095E0`, `func_8010984C`, `func_80109AE4`) | Only when the 32-slot child pool of `func_80031518` (`D_8009CF88`, mask `D_800987CC`) is full at the record's init: the link is then 0, and the later follows test `f0C`, not the link | Unresolved (allocation-dependent; not fixed, sized below) | the init tests the allocation only to guard its initialization stores (`st03 text_801048E0.c:536-537`: the 0 from `func_80031518`, `pool_alloc.c:90`, is stored in the link either way); a Redux watch of the in-use masks over the Main Gate route (to_ending to pass 22000, every 6 passes): the child pool peaks at 6 of 32 in stage 26 and 1 in stage 27 (the 16-slot pool of `func_80031418`, mask `D_800987E8`: 6 of 16 and 3; it is full only on the title and menu, passes 3420 and 4122-4332, before any stage). st03 and st05 were not measured, and a sample every 6 passes is not a bound at the moment of each allocation: the Main Gate figures can't establish safety in these overlays |
| st05 `D_80138094`, the companion from `func_80031518` (`func_80113100` case 3, `text_80111F80.c:907-908`) | Same: 0 when the pool was full at `Stg_init_actor_companion` (`text_80111F80.c:1263`), and case 3 (line 907) follows it with no test | Unresolved (allocation-dependent; not fixed, sized below) | as above |
| st05 `func_80112444`, `func_801145D0` (the same companion) | Only if `f0F & 0x40` is set without the companion: `func_80113100` case 3 sets it unconditionally, so a failed allocation there leaves the flag with a 0 companion | Unresolved (allocation-dependent; not fixed, sized below) | `text_80111F80.c:596`, `text_80113E6C.c:604` |
| st05 `func_8010A21C`, st03 `func_8010758C` (`obj = PS1_P(StgRec, D_80138094)`) | No: the companion's own state handlers, run only on the allocated record | Safe | kind 0xD, set at the allocation |
| st00 `func_80114504` (`D_8011CC9C[D_800C1B61[0]]`, areas 0 and 3 hold 0) | No: its kind (+0x6C table `D_8011A6CC`, kind 6) is spawned only in areas 1 and 2 | Safe | st00 spawn lists `D_8011AB3C[1]` +0x78, `[2]` +0x3C |
| st05 `St05Rec328.f50` (9 sites, `func_80112B58`) | No | Safe (tool limit) | tested through a copy (`shot != 0`) |
| st0a `func_8010CB1C` (`links->child[i] + 0xA`) | No | Safe | tested on the line above; the tool now sees a tested base plus an offset |
| `StgRec` fF0 (18: st00, st09, st1a), f44 (7), f48 (4), f38.x (4), f378 (1), pos.z word (2: `Stg_anim_palette_step`), f1C/f20 (5: `Stg_anim_start`), fD0/fD4 (10: cell tables) | Not shown: the tests that make them report are in other kinds (StgRec's f-fields mean different things per kind); each is a link, script or table set by its own kind's init | Not traced (sized below) | one test per site in its kind's init |
| main `MojiSlot.w44` (5: `Moji_cmd_9C_sce_flag_branch`, `Moji_cmd_A6_stage_jump`, ...) | No: the text commands run only while a text is read, from its base `w44` | Safe | `game_800485E4.c:5253` tests it before a text starts |
| main `Stage_idx_damage` (`game_80037534.c:127`, an index record's node) | Not traced | Not traced | `Stage_idx_hed_init` tests it at `:1576` |
| main `func_8003A918` (`PS1_KUSEG_P(Prim, w & 0xFFFFFF)`) | Already the low-RAM form | Safe | |
| main `func_800323FC` (`ActAnimStep.entry`, `actor_anim.c`) | Lane3's file (m7-segroute3) | Not edited here | |

The pool-full sites (the 44 link follows and the 9 companion follows, 53 lines in 4 files of st03 and st05) would take
`PS1_P_LOW` with no byte change (about 30 min with `make check`) if a run of those stages shows the child pool full; a Redux
watch of `0x800987CC:0x4` on an st05 route, read at each `func_80031518` call of these inits (not sampled), is the test, or an
occupancy invariant (the most children st03/st05 can hold at once) proves them closed. Until then they are open candidates. A slot that a scene spawns with `func_8001E968` class 0x20 is 0
when the 16-slot pool is full at that moment (the spawn is tested, the slot stays 0); the scene rows above are open for the same
reason. Closing them takes, per script, either a capacity bound for the pool at the spawn or a watch of the slot at each use;
a use where 0 is shown reachable gets the low-RAM form (`PS1_P_LOW`, `make check` for the PS1 bytes). Sizing: the 9 scripts
with slots from an earlier phase first (about 2 h), then the 37 others by pool (about 3 h).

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
tests the flag after it; it does not show who sets it. **Hypothesis** (not proved): a text command of message 1 sets it, perhaps on
a condition. The writer and its condition stay open until a decoded command path or a live write trace names them. The flags 0x7E1..0x7E3 do not take part: nothing in st1a or
main reads them (only st00 and st09 test 0x7E1). Next: the 0x53 trigger's tile in area 0 (the trigger data that
`func_800514FC` reads; a gdb probe of its hits on a walk), then walk there on the front-ch10 card and press CIRCLE.
The route on from area 0 to area 2 is not walked: area 2's list (`D_8012DCA8`) has kind 0x37 objects (`func_801277C4`), and
the doors with flags 0x8001..0x8003 are the keys' (A7).
