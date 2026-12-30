# Playthrough notes: Chapters 6-8: the Clozer woods and sub-gate, the air battle and chapter 8

Part of the route notes split out of `docs/pc-playthrough.md` (milestone table, problems list, how to
reproduce, story order) on 2026-11-13. Sections keep their original order and text.

#### Chapter 7 by inputs to the Clozer sub-gate; the air battle and chapter-8 joins (m7-pcplay32)

**P-S19.2, corrected chain.** `config/pc_play_seg_flutter_clozer.press` (956 pass-absolute presses after the connected and join
files; release entry `seg_flutter_clozer`, card `seg_lake_takeoff_join_card`, CPU CD timing) continues `seg_lake_takeoff_join`
from 87700 (stage 27 / area 6, chapter 7/7). Area 6 door 0 to area 7 (88054); the walking NPC (kind 0x25, ST03_07 entry 0x30) at
(1062,246), talk at 90454, both questions choice 1 (entries 0x32, 0x34; 0x34 sets 0x1F0); area 7 door 2 (192,-232, angle 2048,
from its cell (192,-250)) back to area 6 (94066); Roll (kind 5, ST03_06 entry 0x14) from (-64,253) facing 2048: her menu is msg 3
(cursor RIGHT, DOWN, DOWN = choice 2), then entry 0x17's question (needs 0x1F0) choice 0 sets 0x604. A passive PC read at 94680
has 0x1D3/0x1F0/0x604 set and 0x21/0x25/0x44/0x4C clear. The Flutter flies: stage 22 (94706, areas 0, 1, 0, 2), then, without
0x21, st16 `func_80100C84` case 10 sends it to **stage 19 (st13, the Clozer sub-gate) area 11**, the landed Flutter (95846). Area
11 door 0 to area 12 (96654), area 12 door 0 (48,-600, angle 0) to st13 area 0 (96966). End 97400: stage 19 / area 0,
(-256,-34,-876), HP 34, chapter 7/7. The 0x1F0 talk, 0x604 and the flight are input-earned; the card and its loadout are lane1's
(`lake_boat_jump_nolife`, max HP 80).

**What 0x21 needs.** 0x21 is set by st13 area 2's scene 0x38 (`func_801006DC`), which waits for 0x44 and 0x4C. 0x4C is
`ST13_00.MSG` entry 0xEC; 0x44 is entry 0xE4, behind the shared three-key door (`func_80107DDC`: stage 0x13 gate flag 0x44, keys
0x534..0x536, temp flags 0x63E..0x640), the Clozer analogue of 0x1E (Cardon) and 0x27 (the Lake). So the air battle comes on the
flight back from a cleared Clozer: the whole sub-gate (areas 0..9) is unrouted. Open item.

**Air battle with 0x21 forged (disclosed).** A chained card saved at 94100 (area 6, 0x1F0 earned, `chain: copy`) with only 0x21
set Continues in area 7 (193,-257), HP 80. Roll's menu at the Lake still flies to stage 22 and stage 19 area 11 (0x25 path); Roll's
menu again inside the landed Flutter (choice 2, then 0) flies back through stage 22 to **stage 23 / area 3, the air battle**
(12798 from the Continue). Idle, the Flutter is lost: game over at about 20000. Lane3's `pc_play_seg_air_battle_win.press`
re-anchored by +24 CD reads (their reads 12..15 at 9283/9307/9427 match these 36..39 pass for pass) does **not** win here: the
state already differs at the first anchor (HP 80 vs 96, random calls 3249 vs 3082); yaw differs by +300 passes; their read 20
(1140 passes after read 19) never comes, and at 32500 the run is still in stage 23 area 3. The inputs are open-loop for
`air.mcd`'s `maingate` loadout. Winning on this chain needs a live fight driver (lane3 used `--jev-foe-sel` six-pass decisions)
or the `maingate` loadout. Open item.

**Chapter-8 join (forged, disclosed).** A card from this chain at 97400 (`chain: copy`), saved as stage 27 entry 8
(112,-1,216,3072), chapter 8, flags 0x21/0x2A/0x55/0x2EB (decomp's `seg_ch8_card` flags plus 0x21), but this chain's equipment, not
`maingate`. Decomp's `pc_play_seg_ch8_terminal.press` on it, against the same file on `seg_ch8_card`: first difference at the
load, HP 96 vs 80 (pass 4939); first position difference at 6373 (y -29 vs -51), x/z at 6391, random calls at 8839, area at 9325
(1 vs 2), stage at 10375 (4 vs 27). At 22160 decomp's run is in stage 26 / area 0; this one is still in stage 27 / area 2. The
leg depends on the `maingate` loadout. Open item.

**Redux.** No window for the new file: the Redux backend refuses lists over about 4,200 presses (one environment string), and this
route has 6,605. The same-card prefix already differs on Redux at pass 10393 (m7-pcplay31), so Redux does not reach 87700.

#### The Clozer sub-gate: the console by inputs, where the keys are (m7-pcplay33)

**Console (0x4C) on the chain.** `config/pc_play_seg_clozer_console_chain.press` (414 pass-absolute presses after the three
`seg_flutter_clozer` files; release entry `seg_clozer_console_chain`, card `seg_lake_takeoff_join_card`, CPU CD timing) continues
from 97400 (st13 area 0, HP 34, chapter 7/7). Area 0 door 0 (-256,-1792, angle 0) to area 1 (98444, arrival on the raised walk
at y -769); area 1 via (-256,1654) and (788,1159) to door 1 (768,2304, angle 2048) to area 2 (100334); the console at
(256,-97,191) facing 2048: CIRCLE at 100712, its messages to 102272. A passive PC read at the end (102400) has 0x4C set and
0x21/0x44/0x53/0x534..0x536 and the chest flags 0x458..0x45A clear; chapter 7/7. The door controllers explain the order: area 2's
`func_801006DC` locks its own door (slot 2) while 0x21 is clear and unlocks it on 0x4C, then waits for 0x44 to start scene 0x38;
area 1's `func_80100664` locks door 2 (slot 3, to area 3) until 0x4C. So the refractor (0x44) is brought back to this console.

**Where the keys are** (st13 spawn lists, chests kind 0x20 selector 53, `w8` = chest flag 0x400 + byte 8, item byte 10; the item
sets 0x500 | item):

| Area | Chest point | Chest flag | Item | Reach |
| --- | --- | --- | --- | --- |
| 5 | (5888,-769,-256), raised east | 0x458 | 0x34 (key 0x534) | not reached (below) |
| 5 | (-5376,-769,-256), raised west | 0x44B | 0x63 | not reached |
| 8 | (-6400,-1,768), ground | 0x459 | 0x35 (key 0x535) | segroute13 left-key file (door1 card) |
| 8 | (3840,-769,768), raised, after the area-7 boss | 0x45A | 0x36 (key 0x536) | segroute13 boss file (isolated card) |
| 9 | (-1792,-769,768), raised | 0x44C | 0x7B | not reached |

Door graph (st13 `Stg_ent`, transfers): 0↔1, 1↔2, 1↔3 (locked until 0x4C), 3↔4 (raised side of 4), 3↔5 (area 3 door 4 at
(-5376,0,3840) to area 5's raised west arrival (-4864,-769,-1344)), 4↔5 (ground), 5↔6 (ground), 5↔9 (area 9's raised exit to area
5's ground), 6↔7 (area 6 door 1 raised, y -576), 7↔8 (to area 8's raised side), 8↔9 (ground), area 9 door 2 out to stage 9. The
three-key counter `func_80107DDC` (0x534..0x536 → temp flags 0x63E..0x640) does not itself set 0x44 (ST13_00.MSG entry 0xE4 does,
pcplay32). The lock table `Scene_apply_area_lock_rows(D_80117490, D_80117498 + D_800C1B62[0] * 8)` clears door slots 1..7 at every entry.

**Not routed (open).** Area 3's west local door 0 (-3840,2816, angle 1024; lock 0x7E4 clear in the 102400 read) on the way to
door 4 did not open in two CIRCLE tries on the door1 survey card (facing 1012 at x -3682 and -3791, z 2795): the walker stops on
the wall at x -3791 and area 3's foes take HP 96 → 0 there. So the raised area 5 (key 0x534) is unreached; the boss (area 7, for
0x53 and 0x536) is reached only through area 6's raised door, also unrouted; 0x44, scene 0x38 and 0x21 follow from those.
Segroute13's left-key file (door1 card) re-anchored onto this chain does not replay: by pass offset it drifts 4 passes at the area-1
transfer and arrives in area 2 460 passes late; by CD reads (their read N = this chain's N + 182) area 1's scripted walk ends at z
1220 here and 1654 there (chapter 7 and HP 34 here, chapter 8 and the `maingate` loadout there), so its area-2 presses miss the door.
The walker's CIRCLE leg turns at most 30 steps (1,200 yaw units): with the tank controls a back-up keeps the yaw, so a door behind
the player needs a SHOOT-style turn leg first (area 2 door 0 failed that way on the survey card).

**Survey card (not committed, disclosed).** `p33-a0.mcd`: `game_run.py --press-file` (the three chain files) `--save-at pass:97400 0
--save-card p33-a0.mcd --save-card-from <seg_lake_takeoff_join_card> --save-stage 19 --save-entry 0 --save-pos=-256,-34,-876,2048`;
Continue with the chain's six presses. Continue refills HP to 80 (the chain has 34); otherwise the same console walk reaches the
same states 92000 passes earlier (area 1 at 6444, area 2 at 8334, console CIRCLE at 8712).

**Air battle and chapter 8.** Not reached: 0x21 is still missing, so pcplay32's forged-0x21 findings stand (lane3's win inputs
fail on this loadout; decomp's chapter-8 leg first differs at the load, HP 96/80).

**Redux.** No window: the backend refuses lists over about 4,200 presses and this route has 7,019; the same-card prefix already
differs at 10393 (m7-pcplay31).

#### The Clozer sub-gate: area 3's west door opens, area 5's raised arrival is a closed pocket (m7-pcplay34)

**Area 3's west door, from the code.** The door entry is area 3's local door 0, (-3840,0,2816), angle 1024, flags 0x4 (lock
0x7E4). CIRCLE opens it when `Stage_trigger_test` gets a type-3 hit at that point from `Map_trigger_lookup`. The hit needs four things:
- the player's probe point (0x40 ahead along the heading) in the door's trigger box;
- the player's angle within 0x200 of 1024 (or of 3072);
- by the quarter rule (q 1), the player at x ≥ -3840;
- the gate `func_80051970`, then the lock test `func_800519E4` (0x7E0 and 0x7E4 clear).

The local door then sets 0x7B1. st13's door object `func_80108840` (state 1) opens when 0x7B1 is set and its tile (+0x44)
equals the player's tile. Unlike st00's object, st13's state 1 has no lock flag of its own. It sets 0x7B2, and
`func_801088B4` swaps the tile's collision node after 0x10 passes. No foe count or controller flag is involved.

**Measured (survey card, not committed).** `p34-a3.mcd`: the chain to 102400, with 0x4C set, then `--save-at pass:102400 0
--save-stage 19 --save-entry 3 --save-pos=-3700,0,2816,1024`. Continue refills HP to 80. A passive gdb trace (breakpoints on
`Map_trigger_lookup`, `func_800519E4`, `func_8001DA8C`, `st13__func_80108840`) shows:
- the hit, type 3 at (-3840,0,2816), from (-3700,0,2816) facing 1024;
- the first CIRCLE at 5400: the lock test passes, then 0x7B1;
- 0x7B2 from the door objects of tile 104 (the player's tile);
- UP then walks west through the door to x -6111 by 6500, HP 80, no hit.

pcplay33's two failed tries were at x -3791 against the closed door's wall (facing 1012) and lost HP to area 3's foes. The
trigger is not the problem: the walk is.

**On the chain: area 3's foes.** The walker reaches area 3 by inputs from the console end on every run: area 2 door 0
(256,-1184, facing 0) to area 1 at 103378, then area 1 door 2 to area 3 at 105058, HP 34. No attempt passed the west door:
three died in area 3 (w1, r2, h1), and h2's recording ended alive at 106001 (HP 4, stage 19 / area 3, chapter 7/7, `run_ended`)
without passing it:

| Run | What it did | Result |
| --- | --- | --- |
| walker w1 | yaw kept at 0, d-pad strafe, approach legs of r 30, turned at the door with L1 | first hit at 105304 at (-3496,2474); died by 106174 |
| walker r2 | turned toward the west right after the arrival (SHOOT leg, n 0) | hit at 105142 near the entrance; dead by 105646 |
| hand presses h1, h2 | strafe RIGHT to (-3736,2815) by 105247, then R1 and CIRCLE | the first hit at 105292 knocks the player 300..500 units off the door; HP 34 → 14 by 105796; h1 dead by 106396 (HP 0), h2's recording ends alive at 106001 (HP 4) |

About the foes and the controls:
- The foes show no HUD life bar (foe=-1). They hit for 4..13 HP every 100..200 passes in the area's centre (x -3800..3500).
  Area 3's west of the door (x < -3840) took no hit in any run.
- R1 / L1 turn in bursts: a 16-pass R1 hold turned the yaw 0 → 544, a 55-pass hold spun it past a full turn. So
  open-loop presses cannot place the turn.

Open: a live fight or kite leg for area 3's pool foes (pcplay11's `--foe-sel` KITE or ambush, once their selector is known), or
more HP on this loadout. The chain has 34 of 80, and pcplay32's `lake_boat_jump_nolife` loadout comes with it.

**Area 5's raised west arrival is a closed pocket (measured, survey card `p34-a5.mcd`, the same recipe with entry 5 at
(-4864,-769,-1344,2048)).**
- In area 5 at yaw 2048, UP is +z, toward the door. LEFT is -x, RIGHT is +x, DOWN is -z.
- A scripted sweep holds the player in x -5087..-4641, z -2255..-1329, at y -769. North is the area-3 door, and every other
  side is a wall.
- Jumps along both side walls and the south wall (Jump Springs owned; y up to -991) do not get over them.
- The walker (east and west legs at z -2150) stops at the same walls.

So neither raised chest, 0x534 at (5888,-769,-256) nor 0x44B at (-5376,-769,-256), can be walked to from this arrival.
pcplay33's "raised side only through area 3's door 4" holds for the door graph only. The way to the raised walk is open: a
switch, lift or breakable on area 5's ground side (doors 1..3 come from areas 4, 6 and 9), or a wall that opens on a flag.

**Not reached.** Because of the two items above, these were not reached: the keys 0x534..0x536, the area-7 boss, the refractor
0x44, scene 0x38, 0x21, the air battle and chapter 8. pcplay32's forged-0x21 air-battle finding and its chapter-8 first
difference (the load, HP 96/80) stand. No new press file was committed: the area-3 door is opened only on a forged survey
card, and no chain run passes area 3.

**Redux.** No new file, so no window. The chain already differs from Redux at 10393 (m7-pcplay31).

#### The Clozer sub-gate: area 3 alive, the west door on the chain, area 5's raised walk (m7-pcplay35)

**Area 3's foes, from the code.** They are four records of the pool `D_8009F108` (kind 0x37, life 672). They have no HUD life bar,
so the walker needs `--foe-sel 0x37`. A passive gdb dump at the arrival (105060) has them at (-2763,2725), (512,1000), (2295,2747)
and (5134,2847). The object table (scratchpad +0x58, row 0x37) runs st13 `Stg_actor_variant_run`, then the mode table `D_80118480`:
mode 1 is `func_8010CAD4`, and its sub-modes come from `D_80118490[f09]`. Each pass `func_8010CAD4`:
- takes the damage word (+0x350) off the life (descriptor byte 8 << 4 = 672);
- when the record sees the player (`fCA` bit 3, `func_8003648C`) and `func_80031DCC`'s facing test passes, it picks sub-mode 1 (the
  approach) above a squared distance of 0x80000 (about 724 units) and sub-mode 3 (the attack) within 0x1E847 (about 353);
- otherwise it picks sub-mode 0 (the patrol, state 6).

Record 1 starts its approach as the player arrives. Record 0 patrols across the door's approach. They hit for 4..13 (pcplay34).
The chain's buster takes about 90 a hit (672 → 492 → 312). No record came back during the run; leaving and re-entering was not
measured.

**Route (committed).** `config/pc_play_seg_clozer_area3_door.press` holds 622 pass-absolute presses after the four
`seg_clozer_console_chain` files (release entry `seg_clozer_area3_door`, card `seg_lake_takeoff_join_card`, CPU CD timing). It
continues from 102400:
- pcplay34's walk: area 2 door 0, area 1 (103378), area 1 door 2, area 3 at 105058 with HP 34;
- a KITE leg (`--foe-sel 0x37`, near 700, turn 512, 170 steps) kills records 1, 0 and 2 by 105420, 105780 and 106068 with no HP
  lost (record 3 patrols the east end, x 4100..5400, and is left);
- walker legs to the door's approach. With the old 6-pass presses the walker ran past the 30-unit radius for 2,600 passes, so
  `doorroute.py` got a `"fine": D` leg option: 4-pass presses (the live minimum) with no wall-contact rule inside D units;
- (-3711,2812), yaw 905: CIRCLE at 106380. The door opens, UP reaches x -3900 by 106476, past the door line at x -3840;
- area 3 door 4 (-5376,3840), facing 2048, to area 5's raised west arrival at 107016.

End 107022: stage 19 / area 5, (-4864,-770,-1408), yaw 2048, HP 34, chapter 7/7. Replayed from the card through the five files,
its positions at 105500, 106000, 106500 and 107000 equal the live run's at the nearest sampled passes.

**Life on the way.**
- No life cube came from the three kills (HP stayed 34).
- Data: the landed Flutter (stage 19 area 11) has a kind-0x11 record at (105,-33,-64) beside Roll (kind 5). Data's Energy Charge
  is `Player_life_charge`, and the Flutter's Data is open after chapter 3. It was not used, because the way back from the console
  is not open by inputs on this chain. Area 1's door 0 is on the raised walk (y -768), and the chain reached the ground there by a
  drop (y -751 → -1 near (191,613), 98800..98960). Area 0 → area 12 also needs the entrance lift. Neither was tried.
- Continue refills HP to 80, but it reloads the Lake card and loses everything since.
- The loadout is the chain's: `lake_boat_jump_nolife`, maximum 80.

**Area 5's raised west arrival is not closed on the chain (corrects pcplay34).** From the arrival, UP walks north past the door
line: (-4824,-769,-864), then the raised walk at z -376. pcplay34's survey-card sweep had stopped at z -1329. Going east, the walk
ends near x -3345 and the player drops to area 5's ground (y -1 at x -2009, 107262). The west chest 0x44B (-5376,-769,-256) is on
this walk; it was not opened. On the ground, area 5's kind-0x43 records took HP 34 → 18 by 107790:
- (2850,-385,816), life 640, hovering;
- (-419,-1,1236), life 370;
- one on the raised east at (5000,-769,-256), life 640.

The ground's east side stops at x 4575, so the raised east chest 0x534 (5888,-769,-256) stays unreached. That probe was run but
not committed.

**Next leg (not routed).** Key 0x535 is on area 8's ground. Lane3's `seg_st13_left_key` path was traced from its replay on the
door1 card (passive gdb, every 24 passes): area 3 door 3 (approach (-768,-160), yaw 0), area 4 raised to its ground via (-178,-533,224),
area 4 door 1 (256,1184, yaw 2048), area 5's ground round the west side to door 3 (256,864, yaw 0), area 9's raised exit down to its
ground, then area 8 and the chest at (-6400,768). That path lost 24 HP in area 9. A walker try from this file's end stalled at its
first leg, the pocket's own door approach (-4864,-1376): it stood at (-4876,-1231), pressing LEFT. The route back to area 3 is
the next step. 0x534, the area-7 boss, 0x536, 0x44, scene 0x38, 0x21, the air battle and chapter 8 were not reached.
pcplay32's forged-0x21 findings stand.

**Redux.** No window. The file follows the chain, which is over the backend's limit of about 4,200 presses (7,641 here), and the
same-card prefix already differs at 10393 (m7-pcplay31).

#### The Clozer sub-gate: keys 0x535 and 0x534 by inputs, the boss entrance is out of jump reach (m7-pcplay36)

Two segments, both from `seg_clozer_area3_door`'s end (107022) on its card (`seg_lake_takeoff_join_card`), PC `--cd-timing cpu`.
Only the press files are committed; the routes and probes are not.

- `seg_clozer_key535`, end 111420: area 8, (-6301,-1,780), HP 13. Flags 0x535 and 0x459 are set; 0x534, 0x536, 0x53, 0x44 and
  0x21 are clear.
- `seg_clozer_key534`, end 110700: area 5's raised east, (5790,-769,-149), HP 31. Flags 0x534 and 0x458 are set; 0x535, 0x536,
  0x53 and 0x44 are clear. Its presses to 109329 are key535's own.

Both are in `config/release_milestones.yaml`, and the PC state line now carries `flag21 flag44 flag53 flag534 flag535 flag536`
(release facts, optional in Redux comparisons).

**Key 0x535 (lane3's path, now on the chain).** The route:
- Area 5 door 0 is at (-4864,-768,-1280), angle 0. The player must stand at z >= -1280 facing 0. pcplay35's stall stood at z
  -1231 on the wrong side. A SHOOT turn plus a 4-pass fine step fixes it.
- Back in area 3, the west local door at (-3840,2816) opens from the west only: x <= -3840, facing 3072.
- Area 3 door 3, (-768,-256), angle 0, leads to area 4's raised side (108390).
- Area 4 goes down to its ground, then door 1, (256,1184), angle 2048, leads to area 5's south ground (108798).
- The kind-0x43 foe by area 5's door 3 (life 640) is killed with no HP lost. A KITE ambush from (287,1295) fires R2 + SQUARE
  every step, and the buster's 90 a hit keeps it in hit-stun.
- Door 3 leads to area 9's raised exit (109716).
- Area 9's three kind-0x43 are run past with `--no-fight`, HP 31 → 13. Ambush and laser fights there died.
- Area 9 door 1, (-6912,5888), angle 2048, leads to area 8 (110490).
- The left chest (-6400,-1,768) opens with CIRCLE facing 1024 from (-6290,768). 0x535 is set at 110838.

**Key 0x534: the way up is a three-jump stair.** Area 5's height map (passive `func_8004920C` probes, 128-unit grid) has two
pillars and the raised east. Each step is 192 higher and about 1,024 units away:

| Step | Height | Extent |
| --- | --- | --- |
| first pillar | -385 | x 2560..3072, z 512..1024 |
| second pillar | -577 | x 3072..3584, z -1024..-512 |
| raised east | -769 | x >= 4608, z -1024..448 |

Tall -2817 walls close the raised east on its other sides. It has no door: area 5's four doors are all on the ground.

With the chain's Jump Springs, the jump peaks about 490 above take-off. It goes about 1,500 units on the level and about 1,300 to
+192. The route:
1. Go to (2221,1727), south of the pillars. The hovering kind-0x43 on the first pillar, (2850,-385,816), life 640, stays asleep
   (mode 0x100) past about 1,000 units.
2. Face yaw 3806, then UP 4 and UP+CROSS: onto the first pillar at (2753,608).
3. At once UP 4 and UP+CROSS again: onto the second pillar at (3387,-727).
4. L1 78 to yaw 2898, then UP 4 and UP+CROSS: onto the raised east at (4670,-349).
5. Walk north of the raised kind-0x43 at (5000,-256) to (5789,-285). CIRCLE facing 3072 opens the chest (5888,-769,-256), and
   0x534 is set (msg 1, then 16).

All of this is at HP 31. Approaches that did not work:
- From the west, the pillar foe woke at about 800 units. Its homing shots (10 and 8 HP) knock the player off mid-jump.
- The pillar wall blocks buster shots from the ground both ways.
- On top of the pillar one hit landed (640 → 550) before the player was knocked off at HP 3.
- The Shining Laser (TRIANGLE) did no damage to kind-0x43.
- A jump line through the foe bounces off its body (−8 HP).

**The boss: the entrance is out of jump reach (the exact condition).** The boss is in area 7. Lane3's isolated card won it, and it
sets 0x53 (`tile_scripts_boss_trio.c`). There are two ways in, and neither is reachable by a jump:
- **Area 6** has only two doors. Door 0, (-256,0,-2304), goes to area 5. Door 1, (-256,-576,-768), angle 2048, goes to area 7
  at (256,-1153,-3392). Door 1 is on a gate block whose top is -577 (x -512..0, z -1024..-512), with a bridge at -577 running
  south from it to z 512. Both stand 576 above the ground, about 83 more than the jump's peak. Area 6's object pool (D_8009F108)
  is empty at 111330: no pooled lift. Its spawn list (`D_80116AF0[6]`) holds only the common records. Its yard north of the gate
  is closed except by the gate itself. The jump tests there stalled, or peaked at about 380, apparently under the door corridor's
  roof. A run straight at the gate block from z -1696 peaks at -383 and stops at z -1057, its face. UP held 80 passes into that
  face at x -448, -320, -192 and -64 stays at y -1: no ladder.
  A probe from y -577 finds a -577 surface over the whole yard (x -3584..1024, z -2048..-1024): a roof. The roof is why the
  jumps there peak at about -383 (-577 plus the player's height). The gate top is level with that roof, so area 6's door 1 reads
  as area 7's way back (area 7 door 0 arrives at (-256,-577,-704)), not a way in from the yard.
- **Area 6's yard event (the lead).** Pool 3 (`Pool_class40_records`, in-use word `Pool_class40_in_use`) holds three kind-0x04 flyers at y -542 over
  the yard (life 1280 each; their shots took 21 → 12). The area's one trigger zone (`D_801177FC[6]`: (-2527,-2255), 4600 × 1200,
  mode 3) runs `func_80107C48`. Unless 0x53 or 0x64A is set, it waits for that word to go nonzero and then zero. Then it sets 0x64A
  and starts message 0x10. By inputs (build-local, not committed), about 44 buster shots from (-300,-1900) and (-100,-2150) killed
  the middle flyer at 111978, with HP 12 (in-use e0000000 → a0000000). Heading for the west flyer, HP fell to 0 by 112998. As a
  diagnostic only (not a route), gdb cleared the in-use word at 111980, and 0x64A was set by 111990. Area 6's surfaces at -1,
  -577 and -769, mapped at 112300, 112600 and 113000, match a run without the clear: no lift or ramp appears. A -17 patch by
  door 0 shows in both runs. So the flyers' event alone does not open the bridge.
- **Area 8**: the raised walk with door 0, (-1280,-768,-1280), to area 7's ground, and the raised east side (chest 0x536 at
  (3840,-769,768)) are both 768 above area 8's ground, with no pillars.
  A map of area 8 at 111200 (on key535's chain) has only the heights -1 and -769, plus door thresholds (-17 at door 1, -785 at
  door 0): no ramp or step between them.

So 0x53, 0x536, the three-key return, 0x44, the refractor scene 0x38 → 0x21, the air battle and chapter 8 are not reached. Next
steps:
- Find what lifts the player onto area 6's -577 bridge: the -593 pads at z 192..320 and at the door, or a flag other than 0x64A
  (the flyers' event adds no surface).
- Or find a route to area 8's raised walk.
- Or find a stronger jump (P-S10.1's equipment).

**Getting there with HP.** On the way from the raised east to area 5 door 2 (area 6), every path south passes within about 1,000
of the pillar foe: the long north-south wall at x ≈ 2000 sees to that. The run past it on the diagonal wall's east side took no
hit. Waiting at door 2's approach took 31 → 21 (homing shots), and area 6 took 21 → 15. This card has no canteen (0x524 clear,
Game_work +0x7C 0/0), so the chain's HP 31 is the budget.

**Redux.** No window. Both files follow the chain, which is over the backend's limit of about 4,200 presses (8,196 and 8,105
presses here). The same-card prefix already differs at 10393 (m7-pcplay31).

#### The Clozer sub-gate: the boss, 0x536, the console's 0x44 → 0x21 and the air battle won: chapter 8 (m7-pcplay37)

Nine release entries, PC `--cd-timing cpu`, chained from `seg_clozer_key534`'s end (110700). Three are DISCLOSED JOIN CARDS:
the chain's own card with only the position forged; no flag, item or loadout added. Only the press files are committed.
- `seg_clozer_two_keys`, end 112830: area 8 (-6301,-1,780), HP 21, 0x534 and 0x535.
- `seg_clozer_boss_join_card` (card at 112830 → area 8's raised walk) and `seg_clozer_boss`, end 8300: 0x53 and 0x536, HP 40.
- `seg_clozer_console_join_card` (card at 8300 → area 2's console) and `seg_clozer_console_keys`, end 9000: 0x44, 0x21.
- `seg_clozer_air_join_card` (card at 9000 → the landed Flutter), `seg_clozer_air_battle` (end 6800: stage 23 / area 3) and
  `seg_clozer_air_battle_win` (end 27600: stage 27 / area 8, chapter 8).
- `seg_ch8_city_walk` (end 34000: stage 25 / area 3, chapter 8, HP 0).

**Springs on the chain.** The chain's card (`seg_lake_takeoff_join_card`, loadout `lake_boat_jump_nolife`) holds the Jump Springs
(0x521, `Player_work` +0x16B bit 0) and the Shining Laser (slot 13), max HP 80. No other jump part is on it.

**Both side keys in one run.** `pc_play_seg_clozer_two_keys.press` continues key534's file from pass 110700: area 5 door 3 →
area 9 (111294) → area 8 (112200) → the left chest. End 112830: area 8, (-6301,-1,780), HP 21, 0x534 and 0x535 set.

**The boss entrance (blocked by inputs; the exact condition).** Area 7's ledge (from area 6 door 1 at -577) is the arena's exit
side: a cage gate stops it at z -2113. Its lift (kind 0x27, area 7 record f05 0x12, (256,-1121,-2314), heading 1024) answers
"There's no response..." (MSG entry 6, which branches on 0x49), even with all three keys. 0x49 is set only by MSG entry 0x12,
with no C setter. The entrance is area 8 door 0 (-1280,-768,-1280), on area 8's raised walk (-769). Area 8 has only floor heights
-1 and -769 (m7-pcplay36), above the Springs' ~490 peak. So `seg_clozer_boss_join_card` is a **disclosed join card**: the
two-key chain saved at 112830 with only the position forged (stage 19 entry 8, (-1280,-769,-1344), yaw 2048).

**The boss (0x53) and the right chest (0x536) by inputs.** The three type-0x11 bodies live in the big-actor pool `Pool_class40_records`
(4 records of 0x5A4, in-use word `Pool_class40_in_use`, `Pool_take_class40_actor`); `func_80114F98` sets 0x53 when all three lives are 0. The
Jev foe picker (`jev_foe_pick_in`, `--jev-foe-sel`) now scans that pool too. From the card: area 8 door 0 to area 7's floor
(5384); a KITE leg firing the Shining Laser on the nearest body: 0x53 at 6960, HP 80 → 40; area 7 door 1 to the raised walk
(7472); the right chest at (3741,738): 0x536 by 8200 (`seg_clozer_boss`).

**The way back is not open by inputs.** From the boss's end, area 8's ground → door 1 → area 9 → door 0 → area 5's ground
(10412, HP 32) works; area 5's foes by door 1 then take the rest (two walker tries, with and without fighting). Area 1's door 0
(-256,-768,2304), the only way to area 0, is on area 1's raised walk: a map at five heights (-128..-640) finds no floor between
-1 and -769 (the forward route dropped down near (191,613)). pcplay32 already noted this.

**The console with all three keys: 0x44, scene 0x38, 0x21.** ST13_00.MSG entry 1 branches on the key counter's temp flags
(0x640 → entry 4, 0x63F → 3, 0x63E → 2); entry 4 sets 0x44. `seg_clozer_console_join_card` is seg_clozer_boss's chain saved at
8300 with only the position forged (stage 19 entry 2, (256,-97,100), yaw 2048: in front of the area-2 console). One CIRCLE there
posts the message; 0x44 is set by 5600; scene 0x38 runs in stage 18 (6400) and 0x21 is set by 6300; the player is back in area 2
at (256,-97,128) by 8100 (`seg_clozer_console_keys`, end 9000).

**PC stop fixed on the way.** The first CIRCLE at the console stopped pc_game with SIGSEGV in st13 `func_801137D0`
(actor4e0.c): its byte-string cursors (`D_80118D38`, `D_80118D3C`) are 0 until `func_80113758` / `func_80113794` load
them, so the PS1 reads low RAM there. They now read through `PS1_P_LOW` (m7-lowcur1's rule; byte-identical); functest
`st13_cursor_low` (250 checks; SIGSEGV with the old read).

**The air battle and chapter 8 by inputs.** The way back to the Flutter is the raised walk again, so
`seg_clozer_air_join_card` is a **disclosed join card**: the console's chain saved at 9000 with only the position forged (stage
19 entry 11, (-64,-1,192), yaw 2048, inside the landed Flutter); 0x21 is earned on the chain. Roll from (-64,253) facing 2048,
menu RIGHT, DOWN, DOWN (pcplay32's choice 2), then CROSS: stage 22 at 5570, **stage 23 / area 3, the air battle, at 6650**, HP 80
(`seg_clozer_air_battle`). One walker run wins it (`seg_clozer_air_battle_win`):
- The flyers: FIGHT legs, R2+TRIANGLE (the Shining Laser, locked on) five steps, then CROSS. Each phase ends when the player is
  moved (12152, 13820). The buster pattern (R2+SQUARE / R2) also clears this phase.
- The large ship (life 5184, circling at x ±4096): standing still, either weapon only takes it to ~3904 before the Flutter is
  lost (game mode 10, about 20300..21200). A KITE leg with near 0, aim 160, hold SQUARE turns in place with L1/R1 until the ship
  is ahead and fires the buster without R2 (lane3's method): moved at 20456. With hold TRIANGLE the run was lost.
- The last phase: FIGHT legs (R2+TRIANGLE, L1+R2+TRIANGLE, CROSS). The player's HP falls 80 → 0 at 24602 with no game over
  (game mode stays 3); the finish moves the Flutter at 26348 and 26978.
- **Stage 27 / area 8 (112,-1,216), yaw 3072, chapter 8/8 at 27000** (the finish handler of pcplay32's chapter table). At 27600
  and 30000 the player stands there in game mode 3 with HP 0.
Lane3's open-loop win file (`maingate` loadout) was not needed.

**Redux.** The boss file (from its card, 403 presses) first differs at pass 5480: CD read count 14 on Redux vs 15 on the PC, z
3200 vs 3168 a step later, on area 7's arrival. From there the inputs no longer fit: Redux's player loses the KITE leg (HP -8 at
7200) and the game returns to the title. The two-key file follows the chain (over the backend's ~4,200-press limit): no window.
The console file (from its card, 36 presses) is the **same** on Redux on all 38 samples, 5300..9000 (CD count, stage, window,
position, yaw, HP, game mode, message): the scene in stage 18 and the return match. The air-battle flight file (26 presses) is the
same on all 31 samples, 5300..6800. The air-battle win file (3,172 presses, under the backend's limit) ends the same on Redux:
stage 27 / area 8, (112,216), chapter 8, **HP 0** (so the HP-0 finish is the game's, not the PC's). Of 224 samples (5300..27600,
step 100) only 18200 and 18300 differ: yaw 1516 vs 1464 and 1288 vs 1236 (the aimed KITE leg's turn, one L1 step), equal again
by 18400.

**Chapter 8 on the chain: the city to stage 25 by inputs.** `seg_ch8_city_walk` continues the win file from 27600 (lane decomp's
segroute20 city legs as walker routes, not committed): area 8 door 0 to area 7; its arrival message (CROSS, one RIGHT); a jump
past area 7's step (the walk stops at z -485; door 0 at z -600 does not answer from there) to (-63,-559), door 0 to the city
(28764); area 2 (29400) and its door 1 to stage 4 (31560); stage 4 area 0 door 1 (CIRCLE facing 0) to stage 5 (32400); stage 5
door 2 (CIRCLE facing 3072) to **stage 25 / area 3** (33492). End 34000, HP 0, chapter 8. Door hit tests are short: stage 4's door
1 at (-3584,2880) opens from z 2977 but not from 3041 (lane decomp's run pressed it at 3035). At the press the gate
`func_80051970` passes (+9 = 0, +0x184 = 0, +0x11E & +0x136 = 0x2000), and lock flags 0x7E0/0x7E1 are clear. Redux replays the
file to the same end: 59 of 65 samples equal (27600..34000, step 100), with small offsets at 28900..29200 (x +21) and 32200..32300
(z +32) that close again.

**HP 0.** HP reaches 0 in the air battle's last phase with no game over (Redux too), and nothing on this path refills it. A talk
facing 0 from (112,65) in stage 27 / area 8 has no question and leaves HP 0. Area 7's arrival message asks a question: with choice 0 or 1, HP stays 0. Area 7 door 2 (CIRCLE facing 2048 from
(192,-300)) leads to area 6 (28740), the room matching st13's landed Flutter (area 11). Data was not found there in this run. Lane decomp's next leg (stage 25 area 3 toward
stage 12) dies at the first hit (HP -1, back to the title). Next steps:
- Find a refill on the chain (Data's Energy Charge `Player_life_charge`, a canteen, or a shop).
- Or win the air battle's last phase with HP left (the aimed KITE leg there too).
The disclosed cards stand while area 8's and area 1's raised walks (-769) have no way up by inputs. No lift was found, and area 7's
lift on the ledge answers "There's no response..." without 0x49.

#### The Clozer sub-gate's generator (0x49), the way back to the Flutter, and chapter 8 with HP (m7-pcplay38)

Six release entries, PC `--cd-timing cpu`. Two are DISCLOSED JOIN CARDS, rebuilt on the generator chain with the same forged
position as pcplay37's cards; no flag, item or loadout is added. Only the press files are committed.
- `seg_clozer_generator`, end 114800: on from `seg_clozer_two_keys` (112830). Area 8, HP 21, **0x49 set by inputs**.
- `seg_clozer_gen_boss_join_card` (card at 114800 → area 8's raised walk) and `seg_clozer_gen_console_join_card`
  (`seg_clozer_boss`'s presses from it, card at 8300 → area 2's console). The boss run replays unchanged: 0x53, 0x536, HP 40,
  now with 0x49.
- `seg_clozer_flutter_return`, end 14000: the console's keys (0x44, 0x21), then **back to the landed Flutter by inputs** and
  Roll's flight to the air battle (stage 23 / area 3, HP 80).
- `seg_ch8_heal_card`, end 43466: on from `seg_clozer_air_battle_win` (27600, HP 0). **The support car's Energy Charge: HP 0 → 80**,
  then the city walk to stage 25 / area 3 with HP 80. The chain's own card, no forge: the card for lane decomp.

**0x49: the generator.** Stage trigger type 0x52 (`Stage_trigger_test` → `Map_trigger_lookup`, collide_moji_hud.c) tests its parameter's
low byte: zero posts ST13 MSG entry 0xC while 0x44 is clear (the console branch), nonzero posts entry 0x11 while 0x49 is clear (the
generator branch). A grid probe over all reachable areas found two type-0x52 zones: area 2's console (parameter 0x8000, low byte 0:
entry 0xC; x 192..320, z 320..384, y -97) and **area 8's generator** (0x8001, low byte 1: entry 0x11; x 0..128, z 768..896, y -1). Entry 0x11 sets
0x4A and asks "Activate" / "Don't activate". The first choice runs entry 0x12, which sets 0x49 (`9A 49 00`). From the two-key end:
east along z 800 to (-33,817), CIRCLE facing 3072 (113814), then CROSS every 60 passes. 0x49 is set by 114200. (The walker's
CROSS every 12 passes answers too early: 0x4A set, 0x49 not.)

**What 0x49 does** (`func_80105F14`, st13 objects_and_actors.c). A lift (kind 0x27, pool `Pool_classE0_records`) starts when the player stands on
it (`f184` bound, set by a CIRCLE), facing between its heading + 0x620 and + 0x9E0. Without 0x49 it posts entry 6, "There's no
response...". With 0x49 it moves: `f05` low nibble 1 rises; 2 is a ride (player mode 3), and 0x12 (area 7's ledge lift) sets
0x6B and posts entry 0x13 on its first ride. `f05` 0 posts entry 0x17, "Return to the surface?". Lifts on the chain:
| Area | Position | Heading | `f05` |
|---|---|---|---|
| 0 | (-256,-880,-876) | | 0x00 |
| 1 | (-256,-1,1284) | 0 | 0x01 |
| 4 | (-256,-1,252) | 0 | 0x01 |
| 7 | (256,-1121,-2314), on the ledge | 1024 | 0x12 |

Each stands on a low slab (top y -34), reached by a forward jump.

**From the generator.** Area 9 is walkable back up (its ramp at x -6800, then steps to -1153; HP 21 → 11 on the way). Area 9 door 0
opens facing its table angle 2048 (CIRCLE from (-4368,-852)): area 5 by 116660. Area 9 door 2, on the -769 level at
(-6912,-2816), leads out to stage 9 (the Clozer ruins) area 8 (116160). st09's door table (0x8011DAAC, 9 areas) has one door into
stage 19: area 8 door 3 → area 9. So the sub-gate's areas 8 and 9 connect to areas 5 and 9 and to the ruins. The door table's
`ang` field is the facing a door needs; pcplay37's "area 9 door 0 shut from inside" was a CIRCLE facing 0.

**The way back to the Flutter (by inputs, with 0x49).** From the console (area 2, 9000) the route goes:
1. Area 2 door 0 (CIRCLE facing 0) to area 1 (10062).
2. A forward jump onto area 1's lift slab (-266,-34,1295). CIRCLE facing 2048: the lift rises to the raised walk, y -770 (11078).
3. Area 1 door 0 (CIRCLE facing 2048) to area 0 (11570).
4. Forward and a jump onto area 0's slab (-256,-34,-751). CIRCLE facing 2048: entry 0x17, "Yes": area 12, the Flutter's
   corridor (12000).
5. Area 12 door 2. Its flags lack the transfer bit; walk up to it (z -257), then CIRCLE: area 11, the landed Flutter (12300).
6. Roll at (-113,221): pcplay37's presses + 7120 (CIRCLE, CROSS, RIGHT, DOWN, DOWN, CROSS). Stage 22 at 12686, the air battle
   (stage 23 / area 3) at 13747.

The offset to the old air-join-card run is exactly 7120 passes at stage 22, its state 3 and stage 23.

**The join cards (exact conditions).**
- `seg_clozer_air_join_card`: **replaced by inputs up to the air battle's start** (`seg_clozer_flutter_return`).
  `pc_play_seg_clozer_air_battle_win.press` shifted by +7120 does not replay on the new chain: the 3,172-press aimed fight
  depends on the old chain's rand state. It hits HP 77 at 28000, then the title (stage 0) by 30000. The card stays until
  the win is re-recorded from `seg_clozer_flutter_return`'s end.
- `seg_clozer_boss_join_card` / `seg_clozer_gen_boss_join_card`: still needed. The boss arena (area 7) is entered from area 8's
  raised walk (door 0) or from area 7's ledge (area 6 door 1 on the -577 bridge, then the ledge lift down). Area 8 after 0x49
  holds only chests (kind 0x35) and door halves (kind 0x2F), and no lift. In the arena the ledge lift waits at the top (-1121)
  and cannot be called from the floor. The lead: area 6's flyers. When they die, `func_80107C48` sets 0x64A and posts entry 0x10,
  Roll: "I'm seeing something funny on my monitor... it looks like there's a false wall or something... There's probably a
  secret room in there". pcplay36's surface map found no new floor after 0x64A; a false wall is a wall, not a floor.
- `seg_clozer_console_join_card` / `seg_clozer_gen_console_join_card`: still needed for the same reason. The way out of the
  arena is area 7 door 1 to area 8's raised walk, then down to area 8's ground, area 9, area 5 (door 0), or the ruins. Area 5
  to area 2 was not walked (area 5's foes: HP 0 on the first try). From `seg_clozer_gen_boss_join_card`'s boss end (8270,
  HP 40), by inputs: area 8's raised walk drops to the ground, area 8 door 1 (9294), area 9's ramp and steps, area 9 door 0
  (SHOOT turn to face 2048, then CIRCLE): area 5 at 11040 with **HP 12**. A large Reaverbot with a life bar guards area 9's
  top landing (HP 40 → 12; stopping there kills the player). Area 5's floor is at y -1 between an outer wall and an inner box
  (pcplay36's map5.json); east of the box and down, the walker reaches door 1's front (740,-3791) at 11436 with HP 12, facing
  2048 under the strafe lock; area 5's foes kill the player while it turns to 0 (11610). Still to walk: door 1 (768,0,-3840), area 4 (its lift, `f05` 1, runs with 0x49) door 0 to area 3, area 3 door 2
  to area 1, area 1 door 1 to area 2. The console card goes when that walk is recorded with HP to spare.

**HP: the support car (stage 27 area 1).** `Game_work` +0x78..+0x7A on the chain = 1, 27, 1. The car is at (-3456,-1,1664), heading
1024 (record `Pool_class60_records` slot 0, kind 0x11, heading at +0x56). st03's `Stg_facing_check` asks question 0xD2 when the player faces
within 0x180 of it. From (-3141,1648), facing 1024, CIRCLE (29500), CROSS (29580): state 5 at 29588. pcplay18's menu, moved by
-13574 passes: Talk to Data, Energy Charge (HP 0 → 80 by 32500), Nothing, Leave. Then one more CROSS for Roll's goodbye: state 3
at 38183. Data's menu also offers the game's own Save. pcplay37's city legs then reach stage 25 / area 3 at 42860, HP 80 all the
way.

**Chapter 8 for lane decomp (the card: `seg_ch8_heal_card`).**
- The chain matches `seg_ch8_card`'s start at 27000: stage 27 area 8 (112,-1,216), chapter 8, flags 0x2A/0x55/0x2EB set. It
  differs in HP (0), loadout and Springs: the chain holds the Shining Laser and the Jump Springs on (`Player_work` +0x16B bit 0),
  max HP 80; `maingate` has its three parts, the damage cut and slot 13 armed, and no Springs.
- `seg_ch8_heal_card` ends at `seg_ch8_terminal`'s first check state (stage 25 / area 3, (-6144,-1,8192), yaw 3072) with HP 80, by
  inputs.
- `pc_play_seg_ch8_terminal.press` from its 12609 (state 2 in stage 25), shifted by +30386, does not replay on the chain: it
  stays in area 3 (x 1779, z 4631 at 51000). The loadout differs (jumps, weapon), and HP falls 80 → 47.
- So lane decomp's terminal route needs re-recording from `seg_ch8_heal_card`, or a loadout match.

#### The false wall, the way back to the console, and the air battle won with HP on the 0x49 chain (m7-pcplay39)

Six release entries change and two are new, PC `--cd-timing cpu`. `seg_clozer_air_join_card` and `seg_clozer_air_battle` are
retired (the Flutter return already reached the battle's start by inputs). Chapter 8 (`seg_ch8_city_walk`, `seg_ch8_heal_card`)
is now reached **by inputs from the boss card**, with no console or air card in its history. Only the press files are committed.
- `seg_clozer_way_back` (new), end 25326: `seg_clozer_boss` from `seg_clozer_gen_boss_join_card`, then
  `pc_play_seg_clozer_way_back.press`. The boss's end back to the console by inputs, HP 16, 0x44/0x21 set.
- `seg_clozer_way_back_air_win` (new), end 47481: then `pc_play_seg_clozer_way_back_air.press`: the Flutter's return and the air
  battle won on that chain. Stage 27 / area 8, chapter 8, HP 0 (as pcplay37's win).
- `seg_ch8_city_walk` (end 54031) and `seg_ch8_heal_card` (card at 63371, end 63381): the same presses on that chain (+19881 from
  pcplay37's numbers, and a short idle in stage 4). The Energy Charge takes HP 0 → 80; the card ends at stage 25 / area 3 with HP
  80.
- `seg_clozer_air_battle_win`, end 33388: re-recorded on the 0x49 chain from `seg_clozer_flutter_return`'s end (14000), from
  `seg_clozer_gen_console_join_card`. Stage 27 / area 8, chapter 8, **HP 76**. No later entry starts from it now.

**The false wall (the exact condition; `seg_clozer_boss_join_card` / `seg_clozer_gen_boss_join_card` stay).**
- st13 has one breakable collision cell: area 6 tile 278, x 512..1024, z -1536..-1024, chain 0x80195050. Its cell flags (+6) hold
  hit points 1; `Stage_idx_hed_init` sets them at load. Buster shots test cells through `Contact_probe_and_damage` (shl_05). At 0 HP
  `Stage_idx_damage` swaps the cell to the chain's +8 list, which lacks the -577..-543 slab: a 512 × 512 hole in the lower yard's
  roof, the upper yard's floor.
- From below the hole does not lead up. On the area-6 survey card (gdb clearing the panel, a diagnostic only), a held spring jump
  under it peaks at y -493 standing or running. With the panel whole it peaks at -383 under the roof. The upper floor is at -577,
  84 higher. So the panel is a way **down** from the upper yard (area 7's ledge side, area 6 door 1), not a way in.
- Roll's "false wall" message (MSG 0x10) comes from the flyers' event `func_80107C48`. The 0x64A it sets has no other reader in
  st13. The st13 lift step `func_80105F14` stops all stage-19 lifts once 0x64B is set. Area 7's ledge lift (`f05` 0x12) sets 0x6B
  on its first ride and remembers its bottom in `D_800C1CAA` (cleared once, under flag 0x642, by `func_801005BC`). After one ride
  down it rises from the arena floor: a way back up, not a way in.
- So area 7 stays reachable only from area 6 door 1 (the gate block at -577) or area 8 door 0 (the raised walk at -769). Both
  are above the Springs' ~490 jump, with no lift, ramp or breakable floor below them. The boss join card stays disclosed:
  position only.

**The way back alive (`seg_clozer_way_back`).**
- From the boss's end (8270, HP 40): pcplay38's legs through area 8 to area 9's top landing (-4549,-1153,-1368), HP 32 by 10044.
- Area 9's attacker is a hover Reaverbot, kind 0x43 (pool `D_8009F108`, life 640). Four of them are there, one at
  (-5559,-1014,-1393) beside the landing. A buster KITE leg standing at the landing (`--foe-sel 0x43`, near 600, turn 600, hold
  SQUARE, aim 60, 460 steps) kills three with no HP lost. Other tries lost HP: holding the laser (32 → 12), or turning in place.
  Area 9 door 0 then leads to area 5 at 13974 with **HP 32** (pcplay38 arrived with 12).
- Area 5 has two 0x43s, at (2850,-385,816) and (5000,-769,-256). The KITE leg cannot reach them (one stays at life 370). The
  route takes the east side to door 1's front (768,-3700). The hits there cost 16 (25 without the KITE leg first): area 4 at
  17738, HP 16.
- Area 4's lift (-256,-1,252), `f05` 1, stands on a slab 33 high. From (-273,654) facing 0, UP+CROSS held for 10 passes lands on
  it at (-273,-34,252). Facing 2048 and CIRCLE raise it to -770 (18912). Then door 0 to area 3 (19664), area 3 door 2 to area 1
  (20354), and area 1 door 1 to area 2 (21080), each a CIRCLE facing 2048.
- The console stops the player at (256,-97,32); the card had stood at z 100. `pc_play_seg_clozer_console_keys.press`'s live
  presses, moved by +16320 (5300 → 21620), use the keys: scene 0x38 in stage 18 (22640), back at (256,-97,128) by 24600.
- The console join cards: `seg_clozer_way_back` reaches the old card's state by inputs (HP 16 instead of 80).
  `pc_play_seg_clozer_flutter_return.press` moved by +16320 replays on it to stage 23 / area 3 at 30320 (measured, not committed).
  The air battle on the walked chain, first with no idle at the console: there pcplay37's ship leg (KITE, near 0, aim 160, hold
  SQUARE) does not kill the large ship in time. Its life stays at 5184 for ~2,800 passes, then falls to ~1,500..2,550. Game mode
  10 (the Flutter lost; set by st17's `func_80114F00`, slot 0x8011C628 of the handler table) comes at ~43,280, about 6,000 passes
  into the phase. 25 variants lost the same way: hold TRIANGLE, aims 100 and 220, buster then laser, the laser FIGHT cadences,
  five phase-1 patterns, 13 WAIT legs inside the battle before the ship leg (they do not change the outcome). Idling in area 2
  before the console changes the roll: after 6, 18, 42, 90 or 150 passes the ship leg kills the ship, and the last phase (foe
  2048) begins at ~43,850 with HP 13..16 and the Flutter's life `D_800C1B6C` at ~4,000/6,400. There Mega Man dies (HP -1, game
  mode 9) under the winning cadence and eight others (longer or shorter TRIANGLE holds, CROSS with LEFT or RIGHT, L1+R2+TRIANGLE,
  a TRIANGLE KITE leg), on the 6 and 150 rolls; a strafing leg wins (below). After 240 passes the Flutter is lost again. On the
  HP-76 chain's roll HP 16 lasts the plain cadence: the winning chain with HP set to 16 at 14000 (gdb, a diagnostic only) still
  wins. The chains differ in history: 30,267 rand calls at the battle's start on the walked chain against 735 after the old card's
  Continue. **`seg_clozer_gen_console_join_card` now serves only `seg_clozer_flutter_return` and the HP-76
  `seg_clozer_air_battle_win`**; chapter 8 no longer needs it, and it can be retired with those two. The old
  `seg_clozer_console_join_card` (the pre-generator chain) stays for `seg_clozer_console_keys`.

**The air battle won on the 0x49 chain (`seg_clozer_air_battle_win`).**
- From 14000, pcplay37's legs replay as before. The flyers end at 19268 and 20936. The ship's KITE leg takes it 5184 → 0 by
  ~27600. A FIGHT leg ends at 29816.
- The last phase (life 2048) was lost with pcplay37's cadence (R2+TRIANGLE ×2, L1+R2+TRIANGLE ×2, CROSS: 2048 → 1536, game mode 10
  at ~32700). Of seven cadences, one FIGHT leg of "R2+TRIANGLE 12, CROSS 6" kills it by ~30900 with HP 76. The finish moves the
  player at 32138, and stage 27 / area 8 follows at 32763 (pcplay37: 26975). End 33388.
- On this chain chapter 8 replayed with its files moved by +5788 (the heal HP 76 → 80 by 37588; the city walk with HP 76). Chapter 8
  now follows the walked chain instead (below).

**The walked chain's win and chapter 8 (`seg_clozer_way_back_air_win`; the console and air cards out of chapter 8's history).**
- The way back idles 6 passes at the console's front (21608), so its console presses move by +16326. The Flutter return's presses
  follow, moved by +16326: the battle starts at 30326 with HP 16.
- pcplay37's flyer and ship legs kill the ship on this roll. The last foe (life 2048) comes at 43850. The plain cadence dies at
  the deck's edge (x 301). Of eight strafing legs, `R2+DOWN+RIGHT+TRIANGLE 12, CROSS 6` (and the LEFT form) kills it at 44720. HP
  falls 16 → 0 by 44549, but Mega Man is alive at 0 (death is -1), as after pcplay37's win. Stage 27 / area 8 at 46856. End 47481:
  (112,-1,216), yaw 3072, chapter 8, 0x21/0x44/0x49/0x53 set.
- Chapter 8 then replays with pcplay37's and pcplay38's presses moved by +14093 from the HP-76 placement (+19881 from the notes'
  numbers). One stop: in stage 4 a passer-by blocks the walk at z 3555 (the player drifts to x -3703 and a message opens). 150
  passes of idle before the stage-4 walk clear it for the city walk; the heal branch, which reaches stage 4 later, needs 24
  (48..300 fail).
- `seg_ch8_heal_card`'s card: stage 25 / area 3, (-6144,-1,8192), yaw 3072, HP 80, chapter 8, saved at 63371. Its history is the
  boss card's position and inputs only. Lane decomp's terminal route still needs re-recording from it (pcplay38).

**Redux.** `jev_play.py replay` on Redux against the PC probe (step 300). The win chain (from `seg_clozer_gen_console_join_card`'s
card; console keys, Flutter return and the new win, 3,112 presses) is the **same** to 33388 on all 111 state lines: stage 27 /
area 8, (112,-1,216), HP 76 on both. The way back (from `seg_clozer_gen_boss_join_card`'s card; the boss file and the new file,
2,203 presses) first differs at 6000, inside the boss file (rand calls 108 vs 90; x -64 vs 558). pcplay37 found that file's
divergence at 5480 (the CD read count on area 7's arrival). The new file has no Redux window. The walked chain to the
air win (boss, way back, way back air; 5,026 presses, to 47481) also first differs at 6000 (140 of 158 lines differ), so
`pc_play_seg_clozer_way_back_air.press` and the moved chapter-8 files have no Redux window either.

#### The raised walk and area 7: no way by inputs; HP at the terminal (m7-pcplay40)

**Ways onto y -577 / -769 in st13, all of them.** The st13 door table (`D_80116F78`, decoded by `doorroute.py decode --areas 14`)
links area 6's upper level, area 7 and area 8's raised walk **only to each other**: 6:1 (-256,-576,-768) → area 7's ledge
(256,-1153,-3392); 7:0 on the ledge → 6 (-256,-577,-704); 7:1 on area 7's ground (256,0,3328) → area 8's raised walk
(-1280,-769,-1344); 8:0 on the walk (-1280,-768,-1280) → area 7's ground. Every other way in was checked:
- Stage arrivals (`stage_spawns.py list 19`): the only one from another stage is st09 area 8 #3, into area 9 (-6912,-769,-2560).
- Scripted transfers (`Stage_request_stage`/`Stage_request_entry` writers, in C and in asm): only areas 2 (st12), 0xB (st16) and 0xC (st13, st0e,
  st14). None to area 6, 7 or 8.
- Lifts (kind 0x27, `func_80105F14`): spawn entries only in areas 0, 1, 4 and 7. Areas 6 and 8 hold the c0/21, e0/2c and e0/2b
  controllers every area has, and chests. Area 6's live pool holds door halves (0x2F) only.
- Ramps or steps (collision from snapshots, `STAGE_RECT_TABLE` + 8 × area): area 6 has floor -1, the roof slab -577..-543, the gate
  block -577..513 and the bridge -577..-63, with nothing between -1 and -577. Only tile 278's lists differ by HP (the slab, x 512..1024,
  z -1536..-1024), and every area-6 tile has HP 1. Area 8's raised walk is a slab -769..-703 on solid columns, beside a raised block
  -769..-255. Its one special part is the generator trigger 0x5201. No ramp.
- Flag 0x64A has no reader besides its setter. MSG entry 0x10 is Roll's "false wall / secret room" hint, with no transfer.
- The jump (`func_8003DA34`): this chain has the Jump Springs (Player_work +0x16B bit 0 = 1 on every snapshot), so the jump starts at
  -0x320 (traced: +0x46 = -800 at 5304; -0x1C0 without them) and peaks at about 490 unobstructed. pcplay39's figure stands. A
  222 peak in area 8 was a head hit on the door corridor's ceiling (-1151; +0x46 zeroed at 5308).

**The exact condition.** Area 7 is entered only from area 6's door 1, on the -577 gate block, or from area 8's door 0, on the -769
walk. Both sit 576 and 768 above any floor the player can reach in those areas, against a jump of about 490, and no lift, ramp,
stage door or script lands there. So the raised walk and area 7 are not reachable by inputs on this chain. The boss join cards
(`seg_clozer_boss_join_card`, `seg_clozer_gen_boss_join_card`) stay DISCLOSED (position only), and no milestone is retired. No PC
bug was found: the held jump from the boss card (`p40/j.press`, CROSS held 40 at 5300) is the **same** on Redux on all 51 state
lines from 5280 to 5380 (step 2; peak -991, the ceiling).

**HP at the terminal: the Life Gauge on the heal chain.** `seg_ch8_heal_card` keeps its id and its end place: stage 25 / area 3,
(-6144,-1,8192), yaw 3072. Its chain now visits the Junk Shop on the way and buys the Life Gauge, so the card holds HP 96 of 96
(was 80 of 80). The shop:
- Stock (Buy, Item): Life Gauge 500z, Energy Canteen 650z, Shield Repair 1000z, Hyper Cartridge 3000z, Chameleon Net 5000z.
- Message windows show Zenny times ten: the number writer at collide_moji_hud.c:8604 adds a 0 glyph, so the card's 60 Zenny show as
  600z, and the price table `D_8008FD3C` holds 50 for the Life Gauge (item 0x23, `Moji_cmd_BD_apply_shop_price`: maximum +16 and a full charge)
  and 65 for the canteen (0x24). The canteen is out of reach with 60, so the Life Gauge is the buy (10 Zenny are left).
- The way in: from stage 4's arrival (61439), a doorroute walk into area 0 door 2 and to the counter (61877). CIRCLE facing 0 opens
  the shop only near x -32 ((-32,-1,304), 62060; at x -52 nothing opens). Then Buy, Item, Life Gauge, Yes (62570), and Cancel out.
- The way out: area 1 door 0 is a thin trigger (x -201..65, z 511..529) behind the wall the player stops at (z 479). CIRCLE alone
  does not take it. DOWN into the wall, then DOWN+CIRCLE held, does (63160): area 0 (-4000,4216), yaw 3072, HP 96.
- Then a doorroute walk to area 0 door 1, stage 5 (63716) and stage 5 door 2: stage 25 / area 3 at 64208. The card is saved at
  64814 (was 63371; frames 64824). The passes before 61439 are pcplay39's, unchanged.

**Lane decomp's legs on the new card.** Replaying decomp's `config/pc_play_seg_ch9_heal_subcity1.press` (segroute55, read from
`~/MML1-decomp` and run in this lane's `build/`) from the old and the new card for 29210 passes gives the same state lines (2,921,
step 10), except for HP. HP is 16 higher throughout: 95 at 8590 (was 79), and **85 at the terminal** (10810 and 14200; was 69).
It stays 85 to sub-city 1 (stage 29 at 29190; was 69). Decomp's release entries that start from this card
(`seg_ch8_heal_terminal`, `seg_ch9_heal_uptown`, `seg_ch9_heal_uptown_win`, `seg_ch9_heal_subcity1`, `seg_ch9_heal_subcity1_card`)
need their `hp` facts raised by 16 when this card reaches them (79 -> 95, 69 -> 85). Their routes need no change.

#### PS1 and PC agree in areas 6-8; the false panel and the ledge grab (m7-pcplay41)

**PS1 vs PC from the same cards.** On the boss join card (Redux `--watch`, PC gdb dumps of the same ranges) I compared the contents of
the six actor pools `D_8009F108`, `Pool_class40_records`, `Pool_child_effect_records`, `Pool_class60_records`, `Pool_class80_records` and `Pool_classE0_records` at 5400 (area 8's walk) and
5600 (area 7's ground). That watch did not keep their in-use words, so on this card only the pool contents are compared. On a
diagnostic card forged at area 6's entry 6, the state lines are SAME through 5700 (106 lines), and there the in-use words
(`Pool_class20_in_use`, `Pool_class40_in_use`, `Pool_child_effect_in_use`, `Pool_class60_in_use`, `Pool_class80_in_use`, `Pool_classE0_in_use`) are equal at 5400 and 5600 too. Every byte that
differs (m7-pcplay42 r1, every offset listed) falls in one of two stack-residue fields:
- +0x174..+0x17F of `Pool_class40_records` records (bytes from all twelve differ) and of `D_8009F108` records 0/1 (+0x17A and +0x17C..+0x17F
  differ; the others are equal by chance): the translation `t` of the root MATRIX that `Actor_joint_pose_build` stores at +0x160. Its callers build that matrix with
  `RotMatrix`/`RotMatrixYXZ`, which never set `t`, so `t` is the caller's stack. On PS1 it holds old saved registers (Redux write watch:
  pc 0x8003362C, ra 0x800335D4) and on PC other stack bytes.
- `D_8009F108` records 0 and 1 (kinds 0x20/0x21, boss card) +0x316..+0x317: the `w` halfword of the `StgPos` at +0x310 that st13
  `func_8010B9F0` copies from `func_8010C56C`'s result. `ApplyMatrixSV` sets only x, y and z, so `w` is stack residue (Redux write
  watch at 5094: word store pc 0x8010BB10, new 0x800B0000, then the z halfword 0x0300 at pc 0x8010BB48; PC 0). `func_8010BFC4` passes
  those 8 bytes to `func_800341BC` (the near-object table); I did not trace which readers use `w`.
The comparison shows no difference outside these fields, and the state lines agree, so it gives no sign of a PC bug. It does not
prove that nothing reads the residue. Area 6's live set is the three flyers (`Pool_class40_records`, kind 0x04, y -542), the key counter (kind 0x2C, flags 0x534..0x536), kind 0x2B and eight door halves (0x2F).
The held Springs jump on area 7's ground is the same frame by frame, peaking at 492 (y -1, -51, -148, ... -491, -492 at 5722).

**The game's way up: the false panel and the ledge grab.** pcplay40's list missed one move. `Actor_try_ledge_step` (`actor_actions.c`,
from the jump states 7/8 via `D_80089FF8`) grabs a ledge when the player is falling (+0x46 > 0) with a wall within 0x40 ahead whose
top is 0x68..0x98 above the feet. It sets state 13 (`func_8003EB08`), where UP (+0x124 0x10) climbs and DOWN (+0x126 0x40) lets go.
Area 6's roof slab (-577..-543) has one breakable tile, 278 (x 512..1024, z -1536..-1024, IDX hit points 1, shift 0): the "false
wall" of Roll's hint (MSG 0x10). With that tile's cell flags cleared (gdb, diagnostic only) and the player at (768,-1,-1490) facing 0,
CROSS held 40 peaks at -493 (5421), grabs the hole's north edge at 5427 (state 13, feet -425), and UP held 20 from 5450 climbs. The
player stands at (768,-577,-1573) by 5475 and walks on the upper level, which leads to door 1 and area 7's ledge.

**Why the panel is the only way.** Area 6's hall (floor -1, under the roof slab, z -2049..-1023) is closed on the south by full
walls (z -1025..-511) and by the gate block (x -513..1, solid -577..513, door 1's alcove). The gate block's top and the bridge
south of it (-577..-63, between walls that hang down to -63) are flush with the roof slab's top, so the only floor-side face
whose top is -577 with no roof over it is the rim of the hole left by tile 278.

**The exact condition: a damaging special weapon, locked on.** The panel breaks only through `Stage_idx_damage` with damage of
1 or more (`Contact_probe_and_damage(rec, damage)` or `Stage_idx_damage_hit_mask`). In every caller, the ones that pass damage are the special-weapon
overlays shl_03 (0x20), shl_04 (0x80), shl_06 (0x20), shl_08 (0x20) and shl_0a (0x40). Overlay shl_0k serves slot k, as slot 13 is
shl_0d and the Splash Mine (slot 11) is shl_0b. These cannot break it:
- the buster (`func_80043A8C` and `func_800434F0`: damage 0);
- the Splash Mine (shl_0b: 0);
- this chain's beam (slot 13, shl_0d: `Shl_probe_beam_path` does no cell damage);
- st13's enemy shots (`Contact_probe_actor` alone; no st13 code calls the damage helpers).

The shot must also get up to the slab:
- Special weapons don't fire in the air (TRIANGLE in a jump leaves the energy unchanged).
- A level shot from the ground stays far below the slab (a slot-10 shell peaks near -220).
- With R2 held, the lock-on (`Camera_shot_pitch_enabled` = 3) aims at a flyer (pitch `D_800A396C` -448), and the shots climb.

Shown on a diagnostic survey card (`story_card` with slot 6 at levels 3/3/3/0 forged on the area-6 card at (768,-1,-1490); not kept,
not a route). The presses run from the Continue presses:
1. R2 held 40 from 5390, TRIANGLE at 5400 and 5416: the spread shots break tile 278 at 5416.
2. UP 6 at 5440 walks east to x 957.
3. CROSS held 40 at 5470 grabs the hole's east rim at 5500 (state 13).
4. UP 20 at 5520 climbs: (1042,-577,-1458) at 5548, standing on the upper level.

Slot 10 breaks the panel the same way. On Redux the same card and presses clear the cell flags (`0x8015CD0E`, write watch) at 5416, and the
cross-check is **SAME** on all 91 state lines from 5380 to 5560. So PS1 and PC agree on the break and on the climb. This chain
owns only slot 13, and the brief rules out a loadout change, so the condition is not met on it. The boss join cards
(`seg_clozer_boss_join_card`, `seg_clozer_gen_boss_join_card`) stay DISCLOSED (position only), and no milestone is retired.
What would retire them: one of slots 3, 4, 6, 8 or 10 earned on the chain before area 6 (Roll's development or a shop), then the four steps above.
Area 6's door 1 (-256,-576,-768), area 7's ledge and its lift (which answers only with 0x49, earned at area 8's generator) lead on to the boss.

**HP at the terminal: where decomp's legs lose 11.** From the 96-HP heal card, decomp's segroute55 legs lose 1 HP at 6290 (stage 25 /
area 3, (-2115,-135,2636)): the jump at 6260 (RIGHT+CROSS) touches a kind-0x63 actor (`D_8009F108` records 4/5 at (-2441/-2407,-1,2593)).
They lose 10 at 10580 (stage 26 / area 5, (-2748,-577,-11138), during the R1 turns from 10562): a kind-0x09 projectile of the
`Pool_class60_records` pool fired by the two kind-0x43 actors near (-490,-455,-10875/-11149). That leaves 85 at the terminal (10810). Both
hits are in lane decomp's walks. Dodging them gives 96 at the terminal with no loadout change. The canteen (65 Zenny) still needs 55
more than the card's 10.

#### The Active Buster opens the panel; the tested walks do not reach Roll before area 6 (m7-pcplay42)

**The weapon: the Active Buster (slot 8), 0 Zenny.** Of the damaging slots 3, 4, 6, 8 and 10, only slot 8's part lies on this
chain's reach. The Guidance Unit (0x563) is the item byte 0x63 of area 5's raised west chest (flag 0x44B, (-5376,-769,-256)),
beside area 3 door 4's arrival, where `seg_clozer_area3_door` ends (107022). st13's chests hold no other weapon part. The Cannon Kit
(0x559), the Blunted Drill (0x562) and 0x566..0x568 are in none of them, and the Bomb Schematic (0x561) comes from a st03 message.
The chain owns none of these parts and has 10 Zenny (60 on the heal card). Roll develops the weapon in the landed Flutter (area 11)
for 0 Zenny: Zenny stays 10, but the development consumes the Guidance Unit (`Support_develop_items` clears each required part flag through
`Sce_flag_clear`, which clears scenario bit 0x563). The part flag was not recorded before and after on the captures.

These presses were shown on a diagnostic card, not a route: the landed-Flutter survey card with the part 0x563 **forged**. Its
presses, from the Continue presses:
1. CIRCLE at 5200 facing 2048 at (-64,192), then CROSS ×7 every 12 passes.
2. DOWN, CROSS: the SUPPORT screen (gmode 5).
3. CROSS at 5500: "Talk to Roll", the first of "Talk to Roll / Talk to Data / Leave". `Support_leave` is the third.
4. Roll's menu: DOWN, DOWN, CROSS (Item Development), CROSS on "OK, I'll take a look". CROSS every 30 passes to about 6330 sets
   0x4C8.
5. DOWN, CROSS (Special Weapons), CROSS (Change Weapon), UP to slot 8, CROSS (take it). This sets the chosen byte +0x172 to 8.
6. TRIANGLE; DOWN, DOWN, CROSS; UP, CROSS; UP, CROSS ("Leave"): the field at 7016.

The Flutter allows no weapons (`D_800B55FE` 0), so `Support_roll_change_weapon_cursor` does not copy the weapon to +0x170 there. Area 6's entry does
(trace `mode=8`). On Redux, the same card and presses set the weapon byte `0x800B5322` from 0x0D to 0x08 at 6648. The
cross-check from 5180 to 7400 differs on 1 of 556 state lines, in the rand() call count alone. `Support_roll_change_weapon_cursor` takes only an owned
weapon, so 0x4C8 is set on PS1 as well. The support car's Roll is at stage 27 / area 1 on this chain, so it is not on the way.

**The panel with slot 8.** The Active Buster homes (shl_08 `func_800D8AE0` steers each shot to its stored target). So
pcplay41's presses (R2 40 from 5390, TRIANGLE at 5400 and 5416) miss tile 278: the cell stays 0x0100 on the PC and on Redux
(SAME, 91 state lines, write watch `0x8015CD0E`). A sweep of shot times with R2 held finds one that hits:
1. R2 held from 5390 to 5656.
2. TRIANGLE 6 at 5640, TRIANGLE 4 at 5652: the cell clears at 5668.
3. UP 6 at 5696.
4. CROSS held 40 at 5726: the rim grab.
5. UP 20 at 5776: (971,-578,-1432) at 5788, then (1036,-577,-1432) at 5880, on the upper level.

This 141-line comparison is a **diagnostic** with two disclosed forges (the part 0x563 above, and the position): the card saved after
step 6 above, with its position forged to
(768,-1,-1490) in area 6, levels 0/0/0/0, as developed. Redux on the same card and presses clears the cell at 5668, and the
cross-check is **SAME** on all 141 state lines from 5600 to 5880. Levels 3/3/3/0 give the same result. Slot 6 at levels 0/0/0/0
breaks the panel with pcplay41's presses.

**Why the join cards stay (the exact condition).** Roll is reachable from the sub-gate only through area 1's lift, and the lift
runs only with 0x49, which the chain earns at area 8's generator (114800, HP 21). From there the way back to the Flutter, with the
chest, goes:
- area 8 door 1 to area 9: walked here, arriving at 115242 with HP 21;
- area 9's ramp and its guarded top landing;
- area 9 door 0 to area 5, area 5 door 1 to area 4, area 4's lift, door 0 to area 3;
- area 3 door 4 to area 5's raised west and the chest, then area 5 door 0 back to area 3;
- area 3 door 2 to area 1, area 1's lift, area 0, area 12, area 11.

What is known of that way's cost:
- `seg_clozer_way_back` (pcplay39) walked it as far as area 1, from the boss's end. It went from HP 40 to 32 on area 9's ramp and
  to 16 by area 4.
- pcplay38's walk from the generator reached area 5 with HP 11 and died there (HP 0 by 119500).
- `seg_clozer_way_back`'s area-9 presses (from its arrival at 9294), replayed from this chain's arrival (115242, offset +105948).
  HP 21 drops to 11 on the ramp (115900) and to 0 at the guarded top landing (117340), and the title follows at 119020.

Nothing on the way heals: Data is in the Flutter, the car is in the city, and the chain has no item and 10 Zenny. So the Active
Buster was not earned before area 6 by any tested walk; this is not a proof of a minimum damage cost, and no connected weapon route
was completed. `seg_clozer_boss_join_card` and
`seg_clozer_gen_boss_join_card` stay DISCLOSED (position only), and no milestone changes.

What would retire them:
1. A walk from the generator to the Flutter that keeps HP above 0, through the chest. It needs a better-guarded area 9 and
   area 5, or more HP from the two-key legs.
2. The development presses above.
3. The way down after Data's heal: 11, 12, 0, 1, 3, 4 raised and the lift, 5, 6.
4. The panel presses, refit to the arrival (the hit depends on the flyer's place), then the climb.
5. Area 6 door 1 to area 7's ledge (256,-1153,-3392) and the ledge lift (0x49) to the arena.
6. A boss leg re-recorded with slot 8: `seg_clozer_boss`'s KITE leg fires slot 13, the Shining Laser.

The heal card's state does not change, so decomp's heal-chain legs are not replayed.

#### The generator chain walks on to the Flutter, the Active Buster, the panel and the arena floor; the boss still wins (m7-pcplay43)

**HP at the generator: 31.** `seg_clozer_two_keys` lost 10 HP at 112062 while 48 R1 taps and 7 L1 taps turned the player at area 9
door 1. A held R1 accelerates to about 72 yaw a pass: R1 held 35 from 111774 turns 128 to 2036, CIRCLE at 111816, area 8 at
111898, no HP lost. Every later press of the two-key and generator files moves 294 passes earlier; the ends keep their places:
two keys 112536 (was 112830), generator 114506 (was 114800), both HP 31, 0x49 set by 114006. Both entries keep their ids; the two
boss join cards are saved at the new ends (112536, 114506) with the same forged position.

**The walk to Roll and the development (`seg_clozer_gen_flutter`, `seg_clozer_flutter_buster`).** From the generator: area 9 by
pcplay42's area-8 walk; a buster KITE leg (selector 0x43) kills three hover guards with no HP lost; area 9 door 0 to area 5
(119690); R1 held 37, area 5 door 1, area 4's lift, area 3 (122072); area 3's west door (door 0, CIRCLE facing 1024 from the
east, 3072 from the west: it closes again), door 4 to area 5's raised west (122844); the chest: 0x44B and the Guidance Unit 0x563
set (122950, 122968); back through area 3 to area 1 (123684), a forward jump onto area 1's lift slab, then pcplay38's presses to
area 0, area 12 and the landed Flutter (125088), HP 31. pcplay42's development presses (+120000): 0x563 cleared at 125730 (the
part is used up), 0x4C8 set at 125880, slot 8 equipped; Data's Energy Charge: HP 31 -> 80 by 127000; the field at 127272.

**The panel and the climb (`seg_clozer_down_panel`, `seg_clozer_ledge_lift`).** Down by the forward chain's presses (11, 12, 0, 1)
with mode 8, walker runs through areas 3 and 4 and the forward chain's area-4 presses to area 5 (131132), area 6 at 131528, HP 80.
From (712,-1,-1504) facing 0, R2 held 400 from 131700: TRIANGLE pairs at T and T+12 break tile 278 only for T = 132084..132092
(gdb: the cell 0x8015CD0E reads 0 at 132160; T = 131720..132080 miss), when the flyer (kind 0x04) passes over the player. The swoop
then pushes the player (HP 77). At (814,-1452), R1 held 16 (face 0), CROSS held 40, UP held 20: (814,-577,-1537) by 132360. The
roof west and south to the gate block, CIRCLE facing 2048 at area 6 door 1: area 7's ledge at 133380. A standing jump (UP+CROSS 8)
to (256,-1154,-2335), R1 held 23 (yaw 3092), CIRCLE: the ledge lift rides down; CROSS closes entry 0x13 at 134410 on the arena
floor (256,-38,-2335), HP 77, 0x53 clear. This is the arena the join cards forged a way into; it is now reached by inputs.

**The boss: lost with slot 8 (the exact condition).** A held TRIANGLE fires the Active Buster once, so doorroute's KITE leg gained
`"pulse": true` (R2 + TRIANGLE on every other step). Three KITE legs from 134414 (selector 0x11; near/turn 700/600, 1100/800,
1500/900) all die: the nearest body's life falls from 1728 to about 1300 while the boss takes HP 77 (61 after the first approach)
to 0. `seg_clozer_boss` won with slot 13, the Shining Laser, from HP 80. **Both boss join cards stay** (`seg_clozer_boss_join_card`,
`seg_clozer_gen_boss_join_card`): their retirement needs a boss win on this chain. Slot 13 does not open the panel: the
same chain without the weapon swap (CROSS at 126640 dropped) reaches area 6 with mode 13 and HP 80, but neither the slot-8 shot
presses nor R2 + TRIANGLE held 24 at six times (131850..132090) clear the cell (gdb, 132160). Weapons change only at Roll's, and
`Stage_idx_hed_init` sets the cell's hit points at load; whether a trip back to the Flutter after the climb keeps the panel open
(a stage or only an area load) is not tested.
Leads: a slot-8 kiting line that avoids the first approach's 16 HP (the boss reaches the lift's foot at once), or another
weapon on the chain's reach that both breaks the cell and kills the boss.

**The heal card.** `seg_ch8_heal_card` starts from `seg_clozer_gen_boss_join_card`, which is now saved at 114506 with HP 31 (the
Continue refills it). The full release check passes 255/255 with it, so every check of decomp's heal-chain legs holds unchanged:
no differing fact.

**Redux.** Not compared: the chain from `seg_lake_takeoff_join_card` holds 10,251 presses, and jev_play's Redux backend carries the
press list in one environment string (Linux caps it at 131,072 bytes, about 4,200 presses). A Redux comparison needs a card nearer
the new legs (a save on the chain, not a forged one) or a longer-list transport.

#### The boss won by inputs on the walked chain; the boss join card retired; the way back from the boss card (m7-pcplay44)

**The boss (`seg_clozer_boss`, now on the walked chain).** From the arena floor (134414, HP 77, slot 8 armed, the parts the save
has: 06/13/15 equipped, buster levels 07/04/02/03) the main buster kills it. The boss is three bodies of 1728 life (5184 in all;
the state line's new `ftot` sums the selector set's life, `wen` is the armed special weapon's energy). A held R2 + SQUARE
autofires, 90 a hit. doorroute's KITE leg gained `"runfire": B`: while it runs away from a near body it stays locked on (R2) and
fires B on every other step. One walker run, selector 0x11: KITE near 700, turn 600, runfire SQUARE, hold SQUARE, 1200 steps.
0x53 is set at 134966 with HP 57. Area 7 door 1 from (270,3200), area 8's raised walk at 135914 (-1280,-769,-1344), then
waypoints to the right chest (3741,-769,736): 0x536 at 136484, HP 53. All six further KITE variants won too. Lost: pcplay43's
`pulse` TRIANGLE leg (the Active Buster, 30 energy: life 5184 -> 4368) and a plain R2 + SQUARE / R2 alternation (-> 3834).
`seg_clozer_boss` keeps its id and end place (area 8 at the right chest), starts from `seg_lake_takeoff_join_card` with the
ledge lift's files plus `pc_play_seg_clozer_chain_boss.press`, end 136600. New `seg_clozer_boss_card`: the same inputs, saved at
136600 as the chain's own card (`chain: copy`, no stage, entry or position forged). Its Continue resumes at the chest, HP 80.

**`seg_clozer_boss_join_card` retired.** Nothing starts from it now: `seg_clozer_console_join_card` is the boss card Continued
(`config/release_inputs/continue_card1.press`) and saved at 8300 with the same forged position (area 2 in front of the console);
its check reads HP 80 (was 40); `seg_clozer_console_keys` replays unchanged on it.

**The way back (`seg_clozer_way_back`, now from `seg_clozer_boss_card`).** pcplay39's presses from the old card do not replay on
the new card past area 9 (the rand state differs: the hover guards move otherwise). Re-recorded,
`pc_play_seg_clozer_chain_way_back.press`: the Continue, pcplay39's area 9 descent (it replays unchanged to the top landing at
10084), a buster KITE leg with aim 60 (selector 0x43) on the hover guards, area 9 door 0 (14474); area 5's guards by a second aim
KITE leg standing at (256,1120) (HP 80 -> 70), area 5 door 1 (19274); pcplay39's area 4 presses (+1536); area 3's four rammers
(kind 0x37, life 672 each, they charge at once after the arrival; pcplay39's 300-pass stand there dies) by a strafing
KITE leg (near 0, strafe LEFT, 110 steps: three killed, the fourth stays away), HP 70 -> 43, area 3 door 1 (22206); pcplay39's
presses (+1852) through area 1 and area 2 to the console: 0x44 at 23720, 0x21 at 24444, back at (256,-97,128) by 26188. End
27178, HP 43 (pcplay39: 16). Same id and end place.

**`seg_clozer_gen_boss_join_card` stays (the exact condition).** Its entries (`seg_clozer_gen_console_join_card` and with it
`seg_clozer_flutter_return` / `seg_clozer_air_battle_win`, `seg_clozer_way_back_air_win`, `seg_ch8_city_walk`,
`seg_ch8_heal_card` and decomp's heal chain) are unchanged, so decomp's legs have no differing fact. On the new way back:
- Roll's talk at (-113,221) is shorter (the question opens at 28782, not 28856), so pcplay39's CROSS presses take option 0;
  DOWN, DOWN, CROSS there take option 2 (the flight): stage 22 at 28930, the air battle (stage 23) 82 passes earlier than pcplay39.
  `seg_clozer_flutter_return` fails the same way from a console card rebased on the boss card (stage 19 at 14000).
- pcplay39's battle presses (moved by -82, and with 12..180 passes of idle before the console) lose: the Flutter is lost.
- The chain carries slot 8 (the Active Buster; the panel needed it), not pcplay39's Shining Laser. Walker legs with TRIANGLE
  never end the flyer phase (game mode 10 at 38522). Buster legs win the flyers (39008, 40676) and the large ship (an aim-160 KITE
  leg, hold SQUARE) and the middle leg (48590), HP 43. The last foe (life 2048, circling ~3,500 units off) is lost in all 12
  variants (KITE aim 40/80/120/160/240, strafing, running, FIGHT strafes, a pulsed TRIANGLE): best 2048 -> 1328 (aim 80) before HP
  43 is spent (game mode 9, ~2,800 passes).
- Lead: the Shining Laser equipped at Roll's before the flight (Roll's option 1 opens the SUPPORT screen, game mode 5; Talk to Roll;
  its option 1, Special Weapons, then Change Weapon; option 3 goes back). The swap was not confirmed (`wen` reads 0 throughout),
  then the flight (Roll's option 2) and pcplay39's TRIANGLE legs.

**Redux.** The press list now reaches Redux in a file (`MML_JEV_PRESS_FILE`; it was one environment string, about 4,200
presses). The whole chain from `seg_lake_takeoff_join_card` (10,516 presses to 136600) was run on Redux against the PC from
114500: Redux fired 5,558 presses, then stalled: its last press release is at pass 40945 in
`pc_play_seg_lake_takeoff_join.press` (pcplay31). After the CIRCLE presses at `cd:169+4` / `+10` the PC makes its 170th CD load
and Redux does not, so press 5,559 (`cd:170+331`) waits for good (the run went on to pass 65843). This is an observed input /
CD-load stall, not a measured first state difference: the PC reference had no state lines before 114500, so no earlier paired
capture exists (m7-pcplay44 review). Redux never reached pcplay43's four legs (gen_flutter, flutter_buster, down_panel,
ledge_lift) or the boss leg on that run. `pc_play_seg_clozer_chain_way_back.press` from `seg_clozer_boss_card`: SAME to 27178
(182 state lines, step 100, HP 43 at the end on both).

**The five legs on Redux from cards (m7-pcplay45).** One PC card per leg, saved by `pc_game --save-at` on the walked chain
(`chain: copy` from `seg_lake_takeoff_join_card`, no stage, entry or position) just before the leg's first press: gen_flutter
114500, flutter_buster 125196, down_panel 127600, ledge_lift 132180, chain_boss 134408. Each card is Continued
(`config/release_inputs/continue_card1.press`; the field by pass ~5114) and the leg's presses replayed moved to 5200 + their
offset from the save, on the PC (CPU CD timing) and on Redux (`replay --backend redux --card1 ... --compare`), state lines from
5100 every 50 passes. The Continue sets HP 80 and reloads the area, so a leg does not repeat its chain outcome (the boss leg
dies at HP -12, the ledge lift ends with HP 2); the comparison is PC against PS1 on the same card and presses.

| Leg (press file) | Card at | End pass | Result |
| --- | --- | --- | --- |
| `pc_play_seg_clozer_gen_flutter.press` | 114500 | 16092 | DIFFERENT, first at 15858 (step 2): the `rand()` count alone (PC 16552, Redux 16550); area 11's load (the card's 15th CD load) completes at 15856 on the PC and 15858 on Redux, so the UP+RIGHT+CROSS at 15858 jumps on the PC only; positions differ from 15860; 210 lines before it SAME |
| `pc_play_seg_clozer_flutter_buster.press` | 125196 | 7398 | SAME (46 state lines, HP 80 on both) |
| `pc_play_seg_clozer_down_panel.press` | 127600 | 9904 | SAME (97 state lines, HP 68 on both) |
| `pc_play_seg_clozer_ledge_lift.press` | 132180 | 7624 | SAME (51 state lines, HP 2 on both) |
| `pc_play_seg_clozer_chain_boss.press` | 134408 | 7498 | DIFFERENT, first at 5774 (step 2, SAME to 5772; `rand()` count equal): the CROSS at 5770 lifts the player at 5774 on the PC (y -51) and at 5776 on Redux (y -101 there); both take the hit at 5784 (HP 56 -> 52), then the knock-back differs (PC x +127 in 4 passes, Redux +22 in 16); not explained (the boss bodies are not on this state line) |

Evidence (gitignored): `build/pc/p45/{pc,rx}_<leg>/probe.log`, step 2 windows `build/pc/p45/{pc,rx}_{gf2,cb2}/`.

#### The Shining Laser at Roll's; the air battle won on the walked chain; the generator's join card retired (m7-pcplay45)

**The swap.** The special weapon Change Weapon chooses is `Player_work` +0x172 (`0x800B5322`); +0x170 (the state line's `mode`)
is the armed one and takes +0x172 only on an area entry that allows weapons (the Flutter's areas do not: `mode` is 0 there).
pcplay44's `wen` is the energy of the armed slot (+0x170), so it read 0 in the Flutter whatever was chosen. The state line now
has `wsel=` (+0x172; a release fact and an optional cross-check field). The walked chain owns the Shining Laser (slot 13, from
`seg_lake_takeoff_join_card`'s disclosed loadout). From the way back's end at the console (27178, HP 43):
1. `seg_clozer_flutter_return`'s presses moved by +18178 (the console's keys end at 9000 there): area 0's lift (30178 area 12),
   the landed Flutter (area 11, 30448) and Roll's question (30634).
2. DOWN, CROSS: the SUPPORT screen (game mode 5). Talk to Roll; Roll's menu is Talk / Special Weapons / Item Development /
   Never Mind: DOWN, CROSS; then Change Weapon / Enhance Weapon / Never Mind: CROSS; the chooser opens on the Active Buster;
   DOWN shows the Shining Laser (energy Infinity), CROSS: `wsel` 8 -> 13 at 31404 ("OK, here you go!").
3. CROSS, DOWN, DOWN, CROSS (Never Mind), UP, CROSS (Roll's Never Mind); Talk to Data (DOWN, CROSS), Energy Charge (CROSS, CROSS):
   HP 43 -> 80 at 32168; Data's last entry (UP, CROSS); the SUPPORT screen's Leave (UP, CROSS): the field at 32411.
4. CIRCLE at Roll, her question again, DOWN, DOWN, CROSS: the flight (stage 22 at 32628), stage 23 at 33700. `mode` is 13 there.

**The air battle.** pcplay39's laser route driven live by `doorroute.py walk` from 33955 (the battle's start + 253, as pcplay39):
two FIGHT legs (R2+TRIANGLE x5, CROSS), a KITE leg on the large ship (aim 160, hold SQUARE: the buster), a FIGHT leg
(R2+TRIANGLE, L1+R2+TRIANGLE, CROSS) and a FIGHT leg on the last phase (R2+DOWN+RIGHT+TRIANGLE 12, CROSS). Phases end at 39229,
40897, 47533, 50329; the Flutter is sent to stage 27 / area 8 at 50954, chapter 8, HP 80 -> 44 (all lost in the last-phase
leg, 48979). Without Data's charge the same legs win with HP 43 -> 7. pcplay39's recorded presses moved onto the same start lose
(game mode 10 at 46030, the title). File: `config/pc_play_seg_clozer_chain_air_win.press` (2,825 presses, 27178 to 50323).

**`seg_clozer_gen_boss_join_card` retired.** Its users now follow the way back from `seg_clozer_boss_card` (no card, no forge):
- `seg_clozer_flutter_return`: `chain_way_back` + `chain_air_win` (the first 2,473 presses, `press_count`), end 33953 (stage 23
  / area 3, HP 80; HP 43 to the Flutter).
- `seg_clozer_air_battle_win`, `seg_clozer_way_back_air_win`: the same two files, end 51579 (stage 27 / area 8, chapter 8, HP 44).
- `seg_ch8_city_walk`: plus `config/pc_play_seg_ch8_chain_city_walk.press` (pcplay39's file +4098, its stage-4 walk 150
  earlier: pcplay39's extra idle stops it at a passer-by, z 3192; offsets -60/-90/-150 pass, -30 and +30..+150 do not), end
  58129 (stage 25 / area 3, HP 44).
- `seg_ch8_heal_card`: plus `config/pc_play_seg_ch8_chain_car_heal.press` (pcplay38/40's file +4098, stage 5's walk +6 more:
  only +6 of -12..+90 reaches stage 25), card at 68912 (`chain: copy`, no stage, entry or position), end 68922, HP 96.
- `seg_clozer_gen_console_join_card` keeps its id and end place: now `seg_clozer_boss_card`'s Continue saved at 8300 with the
  console card's forged position (the same card as `seg_clozer_console_join_card`); no entry starts from it.
- No longer used by any entry (kept for the notes): `pc_play_seg_clozer_boss.press`, `pc_play_seg_clozer_way_back.press`,
  `pc_play_seg_clozer_way_back_air.press`, `pc_play_seg_clozer_air_battle_win.press`, `pc_play_seg_ch8_city_walk.press`,
  `pc_play_seg_ch8_car_heal.press`.

The whole Clozer chain from `seg_lake_takeoff_join_card` to chapter 8 and the heal card is now inputs only; the takeoff card is
the one join card left on it.

**Decomp's heal chain on the new heal card** (release run `run-oque975p`, revision `fd1c29e9f`; decomp's entries not edited):
`seg_ch8_heal_terminal`, `seg_ch9_heal_uptown`, `seg_ch9_heal_uptown_win`, `seg_ch9_heal_subcity1`, `seg_ch9_heal_subcity1_card`,
`seg_heal_street1_big`, `seg_heal_street1_roofs`, `seg_heal_street2_card`, `seg_heal_street3_card` and `seg_heal_stage8_card`
replay with no differing fact. `seg_heal_stage8_ending` fails (1,048 of 5,083 presses go down): from the stage-8 card it passes
stages 4 and 5 as before, enters stage 25 / area 3 at 11750 and stays there to its end (82100, at (-3996, 991), HP 87). Ten of
its 11 checks differ (8800 agrees), expected -> observed:

| Pass | Differences |
| --- | --- |
| 13640 | stage 18 -> 25; area 0 -> 3; hp 107 -> 118 |
| 22000 | stage 26 -> 25; hp 102 -> 87 |
| 36280 | stage 26 -> 25; area 2 -> 3; x 5888 -> -3996; z -4480 -> 991; hp 98 -> 87 |
| 43820 | stage 26 -> 25; area 15 -> 3; x/z 0,0 -> -3996,991; hp 112 -> 87 |
| 46510 | stage 26 -> 25; area 15 -> 3; x/z 0,0 -> -3996,991; hp 52 -> 87 |
| 47600 | stage 26 -> 25; area 13 -> 3; hp 52 -> 87 |
| 55470 | stage 27 -> 25; area 1 -> 3; win 46 -> 44; chapter 11 -> 10; pending_chapter 11 -> 10 |
| 60890 | stage 30 -> 25; area 0 -> 3; hp 112 -> 87 |
| 74950 | stage 21 -> 25; area 0 -> 3 |
| 80040 | stage 1 -> 25; area 0 -> 3; win 40 -> 44 |

**The cause (m7-pcplay46):** Zenny. The walked chain's heal card holds 215 Zenny where the old card held 10, so the chain reaches
stage 8 with 525 instead of 320. The entry's Junk Shop presses include a second Life Gauge (price 100, refused by `Moji_cmd_BC_try_pay_list_price`
on the old card). On the new card it is affordable: max life goes 112 -> 128 and the walk desyncs at once. The card's checked facts
agree because none of them is the Zenny count. **Fix:** the entry's two presses that buy that gauge (`cd:28+429 CROSS`,
`cd:28+441 CROSS`) are dropped; its id, start and end place are unchanged, and the release check passes on all 254 entries
(`run-s5ffoaq6`, revision `0df571261`).

**The new files on Redux** (one comparison each, from a PC card saved on the walked chain at the file's start and Continued
with `continue_card1.press`, presses moved to the Continue; `build/pc/p45/{pc,rx}_n_{air,city,heal}/`):

| File | Card at | Result |
| --- | --- | --- |
| `pc_play_seg_clozer_chain_air_win.press` | 27170 | SAME to its end (470 state lines). From the Continue the swap (`wsel` 8 -> 13) and the flight replay, but the battle is lost on both (game mode 10 at 24950, the title after): the Continue's HP 80 and timing are not the chained run's, so this checks the emulators, not the win |
| `pc_play_seg_ch8_chain_city_walk.press` | 51570 | DIFFERENT, first at 6500 (SAME to 6450): x -3805 on the PC vs -3788 on Redux, in stage 4; both stop at the passer-by (z 3192) |
| `pc_play_seg_ch8_chain_car_heal.press` | 51570 | DIFFERENT, first at 6850 (SAME to 6800): yaw 2632 on the PC vs 2612 on Redux |

**`seg_lake_takeoff_join_card` (facts only).** A New Game save at pass 8000 with, forged: stage 13 entry 0 at (-1280,-129,1280)
yaw 0 (the Lake), chapter 4, the car parked at 8/0, flags 0x1E, 0x528 (the yellow refractor) and 0x53D, and the loadout
`lake_boat_jump_nolife` (`tools/pc/story_card.py`): parts 0x505, 0x512, 0x514 with the third slot (0x526), the damage cut
(0x53A..0x53C), special weapon slot 13 (the Shining Laser) at levels 3/3/3/0 armed, and the Jump Springs (0x521, +0x16B bit 0);
max HP 80 (no life item). No key, victory or chapter-6 flag is forged. Replacing it by inputs needs a real save at the Lake
from an input chain. The nearest is lane1's `card-lake-chained-chapter7`: it is input-earned from `card-cardon-chapter4`, but
upstream of it `card-attack-boss` forges the uptown loadout and 11 flags and `card-woods-boss-604` forges 0x604. That chain
earns 0x528, 0x53D, the Springs and the Splash Mine (slot 11), but not 0x512 or the Shining Laser (`2-lake.md`, the chained
Lake continuation). So the walked Clozer chain would need, from such a card: the boat battles and takeoff without 0x512, the
Active Buster route as now (pcplay43/44), and the air battle without the laser (lane1's `seg_clozer_chained_air_buster_win`
wins it with the buster, max HP 96 and no laser, from that chain's console card, which has no overrides; its evidence lists
inherited 0x604 and raised-boss-entry joins), or the laser developed by inputs (not done anywhere yet). The Redux
stall at 40945 is in this card's own presses (`pc_play_seg_lake_takeoff_join.press`, the 170th CD load), so a card made from
an input chain would also change that comparison.

#### Lane3's chained route onto the raised walk and the boss won by inputs; lane3's join card left in place (m7-pcplay48)

**How the walked chain gets onto the raised walk (exactly).** Area 8's raised walk has one way in, from the arena: area 7 door 1
(CIRCLE facing 2048 near (270,3200)) after the boss. Area 7 is entered only from area 6's raised door 1 (the bridge at y -577)
onto area 7's ledge (256,-1153,-3392), and the ledge lift (it runs with 0x49) carries the player down to the arena floor
(256,-38,-2335). Area 6's upper level is reached only through the hole of tile 278 (the cell at `0x8015CD0E`), by the rim grab.
The cell breaks only for a damaging special weapon, and on this reach that is the Active Buster (slot 8). Roll develops it in the
landed Flutter (area 11) from the Guidance Unit (0x563), the item of area 5's raised west chest (0x44B, CIRCLE facing 2048 at
(-5312,-416)). Area 1's lift is the way to Roll, and it runs only with 0x49. The inputs on the walked chain (m7-pcplay43/44):
- the generator 0x49 in area 8, then area 8 door 1, area 9's ramp, a buster KITE leg on the hover guards (selector 0x43), area 9
  door 0 to area 5, area 5 door 1, area 4's lift, area 3, its west door, door 4 to area 5's raised west;
- the chest: 0x44B and 0x563. Area 5 door 0, area 3 door 2, area 1's lift, area 0's slab ("Yes"), area 12 door 2: the Flutter;
- Roll: Item Development (0x563 used up, 0x4C8 set), Special Weapons, Change Weapon, slot 8;
- back down through 11, 12, 0, 1, 3, 4, 5 to area 6. From (712,-1504) facing 0, R2 held 400, TRIANGLE pairs at T and T+12 only
  while the flyer (kind 0x04) passes over the player; then the rim grab (R1, CROSS held 40, UP held 20);
- the roof to area 6 door 1 (CIRCLE facing 2048), area 7's ledge, the ledge lift, the boss (main buster, selector 0x11 KITE with
  runfire), area 7 door 1: the raised walk.

The loadout it uses is the main buster with whatever parts the chain owns (here the Lake card's 0x505/0x512/0x514), slot 8 for the
panel and the Jump Springs. The Springs are not used: lane3's segroute65 trials put a spring jump at the gate's underside
(y -383), and the door needs y -577.

**The same on lane3's chain (`pcplay_chained_clozer_raised_walk`, `pcplay_chained_clozer_boss`, `pcplay_chained_clozer_boss_card`).**
Start: lane3's `card-clozer-chained-keys535-534` (its last card before the join: area 5, keys 0x534/0x535, HP 96, slot 11, the
Splash Mine). The press files are lane3's own `pc_play_seg_clozer_generator_chained.press` (unchanged: the generator at 7360,
area 8 (-33,-1,822), HP 96) and the new `config/pc_play_pcplay_chained_clozer.press`. The walked chain's legs were moved onto it
and replayed, and four live doorroute.Walker runs replaced the parts where foes or the flyer move otherwise (the rand state differs):

| Part | How | Result (pass, place, HP) |
| --- | --- | --- |
| area 8 to area 9's top landing | `pc_play_seg_clozer_gen_flutter.press` -107146: same places as the walked chain to 116300 (its clock) | 8554, (-4549,-1153,-1368), 96 |
| area 9's hover guards, door 0 | walker: KITE selector 0x43 (near 600, turn 600, hold SQUARE, aim 60), CIRCLE facing 2048 from (-4368,-852) | area 5 at 11542, HP 96 (the walked chain's presses: the guards move otherwise from 116300 on its clock, HP 0 at 10150) |
| area 5 east, area 4, area 3, area 5's raised west | the same file -108148 | 14702 |
| the chest, area 5 door 0 | walker: (-5312,-416), CIRCLE facing 2048; door 0 (CIRCLE facing 0 from (-4864,-1216)) (the walked chain's presses: a hit at 122910 on its clock, no chest) | 0x44B and 0x563 at 14960; area 3 at 16118, HP 96 |
| area 1, the Flutter, Roll, down to area 6 | the same file, `pc_play_seg_clozer_flutter_buster.press`, `pc_play_seg_clozer_down_panel.press` -107052 | slot 8, 0x4C8 by 19600, HP 96 (no heal needed); area 6 at 24500 |
| tile 278 | R2 held 400 from 24648; a sweep of TRIANGLE pairs at T = 24660..25080 step 6 (71 runs, the cell read by gdb at T+100): only 25032 and 25044 clear it; 25032 kept | the cell 0 |
| the rim grab | walker to (814,-1452) (to (828,-1457), yaw 3897), then R1 10, CROSS 40, UP 20 (R1 6, 8, 10 and 12 all grab) | (828,-577,-1542) at 25340, HP 75 |
| the roof, area 6 door 1, the ledge lift | `pc_play_seg_clozer_ledge_lift.press` -107004 | area 7's ledge at 26400; the arena floor at 27406, HP 75 |
| the boss, area 7 door 1 | walker (--no-fight, selector 0x11): KITE near 700, turn 600, runfire SQUARE, hold SQUARE; door 1 approach radius 110 (a 30-unit radius oscillates at (338,3201)) | 0x53 by 28400, HP 31; the raised walk (-1280,-769,-1344) at 28784 |
| the right chest | `pc_play_seg_clozer_chain_boss.press` -107130 | 0x536 at 29350; end 29400 at (3741,-769,736), yaw 2968, HP 31 |

Nothing is forged after the start card (no stage, entry, position, item or flag). The three new entries start from
`card-clozer-chained-keys535-534`: the raised walk (frames 28790, its first 2,124 presses), the boss and chest (29400), and the
chain's own card saved at 29400 (`chain: copy`; its Continue resumes at the right chest with HP 96). The end matches lane3's
`seg_clozer_chained_boss` end place (area 8, (3741,-769,736), yaw 2968).

**Lane3's entries on the join (not edited; lane3 re-places them).** Two entries start from `card-clozer-chained-gen-boss-join`:
`seg_clozer_chained_boss` and `card-clozer-chained-boss`. The boss leg's presses become redundant from the new card, which already
holds their end. Below `card-clozer-chained-boss` come `card-clozer-chained-console-join` (then `seg_clozer_chained_console_keys`)
and `card-clozer-chained-gen-console-join` (then `seg_clozer_chained_flutter_return`, `seg_clozer_air_buster_boundary`,
`seg_clozer_chained_air_battle`, `seg_clozer_chained_air_buster_win`, `card-ch8-chained`, `seg_ch8_chained_city_walk`,
`card-ch8-chained-heal`). Facts that differ when they start from `pcplay_chained_clozer_boss_card` instead of `card-clozer-chained-boss`:
- at the save: HP 31 (lane3: 1), `wsel` 8 (lane3: 11, the Splash Mine), `flag44b` 1 and `flag4c8` 1 (lane3: 0), 0x563 0 on both;
  `rand_calls` 32883 at 29390;
- after the Continue (5200): the same place and HP 96 on both; `wsel` 8 against 11;
- `pc_play_seg_clozer_console_return_chained.press` (the two console cards' file) from the new card: the same places and HP
  through area 9 (HP 96 -> 36 on both, area 5 at 8200), then the first difference at 8300 in area 5: the player is hit (HP 36 -> 26;
  lane3's run stands at (256,1120) with HP 36). HP 0 by 8700, the title after. That file's area-5 part needs re-recording on the
  new card, like `seg_clozer_way_back`'s area-5 KITE leg (m7-pcplay44). The later entries were not run from the new card.

**What lane3's chain lacked, and where it gets it.** One item: the Active Buster, that is the Guidance Unit from area 5's raised
west chest (0x44B, (-5312,-416), CIRCLE facing 2048) and Roll's Item Development in the landed Flutter (area 11). The chain reaches
both only after the generator (area 1's lift needs 0x49). Lane3's chain has more life than the walked chain (maximum HP 96
against 80), so it needs no heal at Data's. It has the Springs (not needed) and the Splash Mine (it cannot break the panel: shl_0b
does no cell damage). Both chains fight the boss with the main buster.

**Redux.** The whole chain from `card-clozer-chained-keys535-534` (`jev_play.py replay`, step 50, to 29400) parts at
5700 on Redux (x PC -5488 vs Redux -5544; the rand count alone differs from 5100). That is inside lane3's generator file, before
the new file's first press (7370), and Redux is at the title by 7350. So the new file was compared from a PC card saved at its
start (`pc_game --save-at`, 7361, `chain: copy`, no forge), Continued (`config/release_inputs/continue_card1.press`), with its
presses moved by -2161, PC (CPU CD timing) against Redux: **SAME to 15900** (area 9, area 5's raised west, area 1's lift, area 0,
area 12, area 11; the rand count equal), then DIFFERENT from 15950, positions only (x PC -418 vs Redux -344), just after area 11's
load (the 15th CD load on both). That is the same place pcplay45 found on `pc_play_seg_clozer_gen_flutter.press`. On this card
the Continue changes the rand state, so the run is not the chain's outcome (no chest, HP 86; it dies in area 6 at 25250). Redux does
not reach the panel, the boss or the raised walk on this comparison. Evidence (gitignored): `build/pc/p48/{rpc,rrx,cpc,crx}/`.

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
[`--equipment jump-springs`](../pc-ahead.md#the---equipment-jump-springs-recipe-forged-m7-segroute10).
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

**Outdoor code and collision.** `src/ovl/st0a/woods_scenes_and_hopper.c:66` selects its rectangle, spawn list and door list
by area; the built tables contain just area 0. Its two doors are at `(3104,-1536,6400)` (stage 17)
and `(-6704,-1536,6280)` (stage 19 / area 0). There is no second st0a area in these tables.
`Stage_trigger_test` (`src/main/collide_moji_hud.c:3439`) tests collision triggers;
`Map_trigger_lookup` at line 3695 probes 64 units ahead for a door, and `func_80051970` gates on the record button mask (+0x136 & +0x11E) and state;
`func_800519E4` checks the door lock flag. `func_801004E4` (`src/ovl/st0a/woods_scenes_and_hopper.c:110`) rebuilds door locks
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

The relevant controllers are `src/ovl/st13/stage_entry_and_ruins_foes.c:156` (area 0), `stage_entry_and_ruins_foes.c:182` and `:197` (locks and
console progression), `objects_and_actors.c:1714` (three item flags `534/535/536`, display flags
`63E/63F/640`), `tile_scripts_boss_trio.c:704` (all boss HP zero, sets `53` and clears the door lock), and
`tile_scripts_boss_trio.c:766` (flag-driven exit to stage 22). The key-display controller counts subkeys;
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

The chapter-6 forest spawn groups were decoded from the built st03 ELF: area 0 has kind `13` at `(810,-1,-15448)`; area 1 has kind `49` at `(-2071,-1,670)`. Neither is evidence of the common support-car record. `func_8002EA50` (`src/main/model_tables.c:943`) creates a kind-`60`, selector-`11` car only with its active byte nonzero and its parked stage/area matching. The forged start has that byte zero and lacks the natural yellow/red reward flags. Walking to both forest NPC positions did not supply the missing takeoff path. Scratch wall/turn attempts and an earlier off-by-one CD conversion are diagnostic only; only the committed file’s final replay is counted.

| ID | Impact | Result / remaining work |
| --- | --- | --- |
| P-S17.1 — chapter-6 goal at this audit | Historical; updated by segroute19 below | At the segroute17 bound, no input run earned `529`, selected Roll destination 2 or reached chapter 7. The later segroute19 recording below earns these from lane1’s Lake card plus disclosed earlier-story prerequisites; its shared-backend and natural-prerequisite limits remain explicit. The chapter-only Clozer return still earns neither reward nor launch. |
| P-S17.2 — return is wayfinding only | Bounded survey | PC reaches the forest NPC; same-card Redux misses that endpoint. Neither reaches an active support car or launch. Keep the separate backend bounds as diagnostics; repair and recheck before release credit. |
| P-S13.6 — freeze replay completed | Resolved release prerequisite | All five segroute13 recordings were re-recorded on the merged CPU timing tree on PC and same-card Redux. Their old endpoints remain valid. Earlier 13 PC audits also retain their poses/HP; use the new random counts above. This does not close the remaining Clozer key/exit or whole-trajectory gaps. |

**Lane1 integration.** Register all 18 existing endpoints above. Keep the new return attempt as a diagnostic with separate PC/Redux bounds; it does not qualify as a shared release milestone. Use the card named in each row, exact stage/area/window/HP/modes, pose with the runner’s normal tolerance, and the listed key/console flag requirements. Require every press to fire. Do not require old random counts on the frozen tree or treat a forged chapter/loadout as earned progression. The first 13 rows are PC-only refreshes; the five paired st13 rows have fresh matching Redux endpoints. The return was checked on Redux and failed to reach its PC bound. `release_check.py` and its YAML are unchanged by this task.

Reproduce with `tools/pc/jev_play.py replay FILE --backend pc --card1 CARD --cd-timing cpu --end-pass END --from-pass 1 --step 1 --out build/pc/segroute17/NAME-pc`. For Redux use the same FILE/CARD/END, `--backend redux --redux /home/chris/MML1/bin/pcsx-redux/pcsx-redux`; add `--watch 0x800C1B60:0x4,0x800BE378:0x100 --watch-every 60 --watch-from 5300` for the st13 flag sample bounds. The return’s Redux schedule is `--from-pass 4900 --step 60` and its watch also reads `0x800C1B88:0x3`. All raw logs, cards, pictures and private PC reads stay ignored under `build/pc/segroute17/`. No game code, runtime, timing or parser change was made.


## P-S51 — chapter 7 NPC, Flutter and chained Clozer area 5

[P-S51 recording and code conditions](../pc-playthrough-segroute51.md) supersede
P-S48's bounded missed-NPC survey above. The chained route now earns0x1F0
and Roll's0x604, flies to Clozer and copies `card-clozer-chained-area0`.
The previous bounded endpoint command and hash are historical; the current
626-press Flutter input ends at15200. After the authorized master merge,
lane6's console0x4C and area3 → area5 legs join the chain through24760, HP92.
Lane6's next card is `card-clozer-chained-area5`; take control by5200 after
Continue, before nearby enemies kill an idle player. Both new Clozer files
match Redux on all9561 sampled state lines. The woods0x604 forge remains,
with its exact missing transition recorded in P-S51.

## P-S52 — Clozer keys joined onto the chain

[P-S52 inputs, first differences and provenance](../pc-playthrough-segroute52.md)
join key535 and then key534 through ordinary copied saves. Jump Springs are
owned and enabled. The current handoff for lane6 is
`card-clozer-chained-keys535-534`, area5 ground `(285,-1,1350)`, both keys
earned, chapter7/7; Continue restores HP96. The old
`seg_lake_takeoff_join_card` and its five recipe press files were retired in P-S52; P-S56 restores them unchanged for decomp consumers.

P-S52 also replaces City Hall's forged start with `card-attack-unforged-win`: the seven records, HUD boss and Mayor scene now finish by inputs with the basic loadout. The registered `cityhall-unforged-heal` continuation reaches the support car and restores HP80 by 53682. The earned Yass route transfers to stage17 at56328 HP70, and the road scene ends59070 HP50. The old road-card producer and its Woods consumers retain the disclosed forged loadout, as documented there.


## P-S53 — earned Woods loadout and the chained Clozer continuation

[P-S53 inputs, loadout, first differences and comparison evidence](../pc-playthrough-segroute53.md).
`card-road-stage10` now copies the earned attack-win → raid → Data-heal chain,
buys/equips Power Raiser beta and Turbo Charger beta by inputs, and saves after
the Yass/road approach. Buster damage32, maximumHP80 and mines24 are measured.
Both phase-one routes break the gauge: pure buster ends10078 HP64 with24 mines;
six mines end7606 HP34. No phase-two inputs are sent. The historical 0x604
producer and its upstream forged loadout remain disclosed; full PS1 acceptance
is open.

P-S53 also supersedes the P37/P38 recipe-based Clozer acceptance above:
[the chained generator, boss, console and air results](../pc-playthrough-segroute53.md#clozer-on-the-chained-keys)
replaced the active chained use of the Lake recipe and console/Flutter position forges. P-S56 restores the separate recipe IDs for decomp. The raised
boss entrance remains a position-only join. The chained buster clears two
air combat phases, with the final phase and chapter8 still open; the old
laser-win/city/heal assertions were retired at P-S53 and are restored separately by P-S56. No continuous New Game completion is claimed.


## P-S56 — chained buster air victory and chapter-8 heal card

[P-S56 inputs, combat analysis, cards and comparison limits](../pc-playthrough-segroute56.md).
The final air actor falls by buster inputs; `0x607` is observed before the
chapter transfer and `0x2A` afterward. `card-ch8-chained` copies the ordinary
stage27/area8 arrival at38205, HP46/max96. The direct continuation buys
Energy Charge (HP46 to96) and walks to stage25/area3; ordinary
`card-ch8-chained-heal` saves at53001 for decomp's proposed replacement root.
All15 lane6 recipe IDs and their15 referenced files remain unchanged from
`46d6e51c6` until decomp rebases; nine reused IDs now have distinct chained
names. The earlier0x604 prerequisite and raised boss entrance join remain
disclosed. Both new Redux comparisons stop in the console prefix; final
air/chapter8 PS1 acceptance remains open.

## P-S57 — exact Woods defeat condition and inherited loadout

[P-S57 setter, carrier conditions, bounded search and ancestry evidence](../pc-playthrough-segroute57.md).
Woods `0x604` remains unearned: 965 input-only carrier trials observe no
delivery or boss damage (maximum sampled carrier accumulation 16/30). The exact setter is the stage10 boss death
handler `func_8010E254`, state3, after the carrier-delivery damage path.
A disclosed `0x604`-only survey on the earned road card follows the
unchanged Forest entrance inputs to the same pose and chapter, with
HP80 rather than96. This does not replace the active survey ancestry;
the later health and combat differences remain to be routed. No IDs are
retired and the raised Clozer entrance remains outside this study.

## P-67: the Clozer boss and the console's area-4 split with no hit (m7-pcplay67)

Two joins on lane6's earned chain (`docs/playthrough/README.md`, "Earned chain") retired for life. Both cards keep their place,
Zenny, inventory, weapon, flags and chapter; the next leg replays state for state from the old and the new card (the rand count
too: it is not on a card, the Continue starts it at 0 from either). Saved bytes compared (m7-pcplay69, old card from release run
vi64f5nx, new from zjedh2qs, checksum words left out): the boss card differs in life (+0x1CC) and image +0x18D2..+0x18E1; the
console card in life, the play time (+0x35..+0x37, +0x107..+0x108) and image +0x18A7, +0x18D2..+0x18E1 and +0x1918..+0x191A.
The +0x18xx bytes are the map visit record (m7-pcplay69fix): image +0x1280..+0x1C7F is `Map_visit_words`, the sub-ruin maps'
visited-cell bitmaps (`docs/key-facts.md`). +0x18A7 lies in stage 19 area 5's map, +0x18D2..+0x18E1 in area 7's, +0x1918..+0x191A
in area 9's: the new runs walked other cells there. Only `Map_clear_near_bits` writes the bits (the 3x3 cells around the player, each
frame) and only the SELECT screen's map (`Map_view_draw_cells`) reads them; no enemy, pickup, door or event code does.
**User ruling 2026-11-17:** bytes in that block may differ on a re-rooted card only if it is the map visit record. It is, so both
cards and their children are kept: the boss and console cards and, inheriting the same bytes, console-area4, air-first, city-gauge,
uptown-win, subcity1, street2, street3, maingate-entry and maingate-door.
**Open (orchestrator):** the Continue/load counter at +0x1D2 is one lower on every card from m7-pcplay69's forest re-root down
(68 cards: the forest card 37 → 36 and its 67 card descendants by the `start` links of `config/release_milestones.yaml`, each
exactly -1 in release run `_820nl7g` against `zjedh2qs`, and no other card differs there; e.g. the boss 85 → 84,
the console 87 → 86, machine-buster 56 → 55, the junk shop 127 → 126). Cards left as they are; whether it may differ is not decided.
Those figures were measured on m7-pcplay69's own forest route (from `card-road-stage10`), which master's merge of lane6 at
402f4e009 dropped for master's P-S75 route (from `card-earned-woods-license`); on master's route they are not re-measured.

**The boss** (`card-lake-earned-mb-clozer-boss`, `config/pc_play_seg_lake_earned_mb_clozer_boss.press`). segroute73's fight
took two hits (6771: a body's charge, 64; 6859: 16) and then lived at life 0; any change to its presses makes the bodies charge
elsewhere, and the run dies later. Five presses put in before the hits, found by `routesearch.py sweep` and then `climb` (each
round branches before the first hit; score: the later the first hit the better, a win first): DOWN 24 at 6760, DOWN+LEFT 12 at
6938, DOWN+RIGHT 12 at 7738, UP+RIGHT+CROSS 24 at 7764, RIGHT+CROSS 24 at 8902. 0x53 at 9055 with no hit, life 80 of 80. A
livewalk walk takes area 7's door (CIRCLE at (256, 3392), yaw 2048; area 8 at 10020, the base at 10019), and segroute73's
area-8 presses from 10128 on, unchanged, open the right chest (0x536 at 11672) at (3741, -769, 758), yaw 2968. Card at 11824 as
before.
- Search facts: the three type-0x11 bodies charge in sub-mode 5; a charge hits for 64. With life 0 the player is still alive, and
  the next hit is a game over (the record's life goes below 0).
- The search runner is a press editor of the parent's presses (scratch); `routesearch.py climb` takes it as a `cmd` runner. The
  climb's parent is read after its last Continue, so a parent that died later needs its log cut before the game over.

**console-area4** (`card-lake-earned-mb-clozer-console-area4`, `config/pc_play_seg_lake_earned_mb_clozer_console_area4.press`).
The old split kept 8 of 80: area 9's kind-0x43 body hit for 32 at 6809 (the walk ran into its lunge), area 5's kind-0x43 for 40 at
7257. A side-step and back (RIGHT 8, LEFT 8 at 6774, the later presses 16 passes on) passes area 9's body. The rest of the old
presses then miss (the old path held the knockback), so a livewalk walk from 6830 follows the old run's points: area 9's door 0
by CIRCLE at (-4352, -320), yaw 2048; area 5 by its points (this path takes no hit), its door by CIRCLE at (779, -3791), yaw 0.
Area 4 at 8358, life 80; card at 8360. The walker's overlapping presses (114 that never go down) are dropped, with the same state
line on every pass.

## P-70: Energy Charge before the takeoff talk (m7-pcplay70)

`card-lake-earned-mb-takeoff` takes one hit in the Main Gate ruins (11290, life 48), then talks to Roll at the Uptown support car
(SUPPORT at 36110) for the takeoff. m7-pcplay70 talks to Data first: at the "who to talk to" (cd:35+10) DOWN, Energy Charge,
back, then CROSS for Roll at cd:35+669; the old cd:35 presses after +17 shifted +652 (+648 loses the takeoff; +650 to +660 keep
it). The 2,204 samples after the menu match the old run, rand included; same end place (stage 27 area 6, (-64, 192), yaw 2048),
life 80. The card differs only in life (48 → 80) and play time. The child `card-lake-earned-mb-clozer-area5` replays all 13,367
state lines identically; its card differs only in play time.

The same trick does not reach `card-lake-earned-takeoff-survey` (+32): its walk passes the car's spot in Uptown in chapter 4,
but CIRCLE there at (-6420, 1963), yaw 120 opens nothing (the car is not parked in Uptown yet).

## P-72: area 9 card at full life (m7-pcplay72)

`card-lake-earned-mb-clozer-area9` saved at life 40 of 80 (one kind-9 shot at 7705), so its Continue gave +40. m7-pcplay72 gives
the leg its own file, `config/pc_play_seg_lake_earned_mb_clozer_area9.press` (the shared
`config/pc_play_seg_lake_earned_life_clozer_area9.press` stays as it was for `card-lake-earned-life-clozer-area9-survey`):
- The old presses to 7634, then DOWN for 12 passes at 7635 (pcplay71's climb, `build/pc/p71/a9c1`): the shot misses. The old
  R2+SQUARE presses kill the kind-67 foe at about 7855, at (-807, 1062).
- The kill drops four zenny shards here, not three: 10, 25, 25 and 25 (a sweep around the kill point). The old card holds 103
  (28 + 75), so the route picks up the three 25s only: a livewalk walk from 7861 by (-300, 1380) to the shards at about
  (-864, 1260), (-1217, 1256) and (-1195, 908) (zenny 53, 78, 103 at 7905, 7917, 7935), back north of the 10-zenny shard (it lies
  near (-665, 975)), then to the door spot (256, 832) and CIRCLE at yaw 0.
- Area 9 at 8271 (old 8257); the door's own walk-in follows, 14 passes later than the old one: the end check moves 8276 → 8290 and
  the save 8279 → 8293. Same end place (-4352, -1153, -672) at the check, yaw 0, zenny 103, life 80.
- Evidence: /home/chris/MML1-lane6/build/pc/p72/ev/area9/probe.log passes 1-8294: hits=0 hp@8293=80 zenny_raw@8293=103 area@8293=9
- The state line at the save against the old one (`build/pc/p71/a9-base/probe.log`, pass 8279, against 8293): only life
  (40 → 80) and `rand_calls` (10050 → 9534) differ; `recs`, `shots`, place, flags and every other field match.
- **Same-parent comparison (m7-pcplay72fix, the review's P2).** The card pair above came from two different area 5 parents:
  `xk25822d` ran the held chapter-4 heal trial, so its area 5 card already differs from `1jkfqblf`'s (load counter +0x1D2 0x4E
  against 0x50, map visit bytes +0x1600 and +0x1610 in stage 14 area 0's map, play time and seal). m7-pcplay72fix ran the old
  (c4064c2b8) and the new area 9 entries, through the release check's own `command`/`run_one`, from **one** area 5 card
  (`1jkfqblf`'s, sha256 c4cbb019…, made at c4064c2b8, whose 20 ancestor entries equal HEAD's), then key535 from each output
  (`build/pc/p72fix/ctl.py`; all four passed their facts). Every differing byte of the two area 9 save images
  (`build/pc/p72fix/a9-diff.txt`, 112 bytes): life +0x1CC (0x28 → 0x50), the play-time counter +0x180, 109 seal bytes (the seed
  and result words of `savesum_check.BLOCKS`: +0x170..+0x17F, +0x1B0..+0x1BF, +0x1F0..+0x1FF, +0x370..+0x37F, +0x1D30..+0x1D3F,
  +0x1EE0..+0x1EFF) and one map visit byte, **+0x18A8** (0x1F → 0x7F: masks 0x20 and 0x40 go from clear to set; `Map_clear_near_bits` clears a cell's bit when it is visited, so
  these are two cells, in row 14 of stage 19 area 5's map, stage-table row 24 of `Map_stage_rows`, that the old route visited and the
  new one does not; m7-pcplay72fix2 corrected the direction). No `Sce_flag` bit, no load counter, no other field differs.
  The milestone check rows (passes 8276 and 8290, both at z −672, 74 fields) differ only in `pass`, `hp` (40 → 80) and
  `rand_calls` (10038 → 9522); the terminal `end` records (passes 8278 and 8292, z −768) differ the same way (`rand_calls`
  10062 → 9546). So by the state-identity rule and the 2026-11-17 map-visit ruling the re-root stands.
- key535, area 9's only direct child (the `start` links), replays identically from both outputs, so no child's play depends on
  those two map cells: its release log (1,013 lines) and
  probe file are byte-identical, and a per-pass replay gives 7,874 state lines with 0 differing (`build/pc/p72fix/k535s-old`,
  `-new`). Its two cards differ only in play time, seal and the inherited +0x18A8.
- The earlier cross-run figure: key535 replayed all 3,937 state lines identically (rand too) from either card.
