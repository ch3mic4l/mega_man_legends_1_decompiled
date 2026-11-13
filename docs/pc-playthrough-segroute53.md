# P-S53 — the earned Woods shop card and phase-one gauge

**P-S56 supersession:** [P-S56](pc-playthrough-segroute56.md) restores all15 lane6 recipe IDs and their press files unchanged, renames nine chained IDs, and adds the chained air win and chapter-8 heal card. Retirement and endpoint statements below describe the P-S53 snapshot.

This continues P-S52 from `35d223885`, with the review correction in
`7edb84f55` and the authorized first master merge in `243811a54`.
The shop and mine recordings were made against `243811a54`, using CPU CD
timing, private waypoint drivers built on `tools/pc/doorroute.py` and
`jev_pcrun.py`, and ordinary button inputs. Passive GDB reads observe the
PC's loadout, money, mine count and boss gauge; they do not change state.
Redux is observed through the probe log only.

## Review correction and earned loadout

The P-S52 review correction is a separate commit. The City Hall heal entry
and recording header now identify the earned Yass/road continuation that
actually follows it. No route inputs changed in that correction.

The original `card-attack-unforged-win` starts with HP maximum80, the basic
24-damage buster, 24 Splash Mines and money word45. The money word is in tens
of displayed zenny (`Moji_draw_price_number`'s trailing zero), so this is
450z, not45z. The raid, Data heal and chosen Yass/road path do not add money.
The owned flags before the raid are 4c0,4cb,527,52a,52d,58a..58f,5a3,5a4,5c0;
the raid adds52c,588,589,5ba. No Roll development ingredient in559..57c is
owned on this chosen start. P22's decoded `D_801DBE90` table and Roll's
`SUPPORT.BIN` grant scripts require those ingredient flags; the already
earned Splash Mine is the separate Mine Parts Kit grant. This does not establish that other detours could
never obtain ingredients or more money.

`card-cityhall-unforged-heal` makes an ordinary one-file copy of the P-S52
heal endpoint: save53683, frames53684. It starts at
`card-attack-unforged-win` and uses the complete existing heal recording;
there are no equipment, position, chapter or flag overrides.

The new `pc_play_road_stage10_shop.press` Continues from that copied heal,
walks City Hall door2 to Downtown door0, then the shopping street's door2
into the Junk Shop. The list offers Power Raiser beta for200z and Turbo
Charger beta for120z. Both are bought by menu inputs, leaving130z. Ownership
alone does not equip them: the START menu's Buster Parts page then equips
slots0/1 as parts14/16. Passive reads find levels1/1/0/0 and damage32.
HP maximum remains80 and mines remain24. Life Gauge Max costs500z at this
maximum; it is unaffordable with the450z carried on this chosen route.
No conclusion about all possible money-earning routes is intended.

The recording returns to the support car and repeats Data's Energy Charge,
reaching fullHP80 at25684, stage6 (544,-769,1408), yaw1024, chapter1/1.
It then adapts the Yass walk and grounded east-door interaction, transfers
to stage17 at28582 withHP42, and takes the road's west exit to stage10 at29806.
Jumping along the north path reaches30352 at(-1903,-1537,9695), yaw1280,
HP32, before the Woods trigger (7e1 clear). The file has1,672 presses.
The card producer checks30346 because its save exits before a probe at30352;
the independent complete replay checks the final30352 endpoint.
`card-road-stage10` now saves this endpoint at30352 (frames30353), as an
ordinary copy of the earned heal card. Fresh Continue is measured at5200:
(-2131,-1537,9695), yaw1280, HP80. The difference between the save endpoint
and the fresh Continue pose is recorded as observed, without attributing
it to an unproved cache/frame mechanism.

## First differences and both gauge routes

Both unchanged old Woods scripts first differ on the earned card at5200.
Their old card has(-1928,-1537,9171), yaw896, HP96; the earned shop card has
(-2131,-1537,9695), yaw1280, HP80, different parts and random state.
Replaying the unmodified old buster script on the earned card dies at8158;
the old mine script dies at7588. Neither unchanged script is a join.

The adapted crossing walks via(-2050,9454) and(-2700,9454), with jumps and
scene dialogue advanced, to7126 at(-3328,-1,6656), yaw1024, HP80, with the
boss at(-5376,6656), life1536 and gauge1536. The mine driver walks toward
(-5480,6780), then uses KITE near400/turn700/far1200 with held TRIANGLE
and a100-unit aim tolerance. It places six mines,24 ->18. Sampled gauge
falls1536 ->1408 at7576,1240 at7582,744 at7588,348 at7594,132 at7600,
and0 at7606. The passive PC boss record has handler10 and life1536.
The final `pc_play_woods_boss_mines.press` has133 presses and stops7606:
(-6337,-51,7438), yaw1548, HP34, msg16, chapter1/1. No phase-two input is
sent. Its release milestone and complete PC replay reach that endpoint.

The adapted pure-buster file was recorded against `8b4e76885`. The six
part hit regions are radius64 at Y=-128 relative to the boss, with
(forward,side) offsets (128,320),(-128,-320),(0,320),(-128,320),
(128,-320),(0,-320), rotated by the boss yaw and part rotation. These are
`D_80116260` / `func_8010C0A0`'s regions; the HUD boss centre alone is an
unreliable aim point. The driver selects the nearest region and uses KITE
near900/turn300/far1500, held SQUARE within35 yaw units. During handler11,
it moves tangent to the boss toward the arena centre, avoiding the grab.
At gauge24 or lower it switches to ordinary R2+SQUARE / R2 input.

Gauge32 at9952 falls to1 at9970; the 0x2000 hold clears during the handler
transition and gauge0/handler10 is sampled at10078, with boss life1536.
The final `pc_play_woods_boss_gauge.press` has507 presses and ends there:
(-5652,-1,7496), yaw1091, HP64, msg16, txt1389207, chapter1/1. Damage is32
and mines remain24 throughout. The last input is R2 at10072 for4 passes;
no phase-two input is sent. The complete file replay reaches the same
endpoint with zero probe errors. Evidence: `build/pc/segroute53/weakpoint-dodge-aim35`
and `gauge-final-replay`. Passive observations inform ordinary recorded
inputs; no game state is written by the driver.

## Remaining historical chain

`card-road-stage10-604-recipe` preserves the old road copy from
`card-attack-boss`. Its separate historical recipe is retained for the
parked `card-woods-boss-604` producer only; both phase-one routes now use
the earned shop card.
The downstream card still uses that old forged loadout and sets0x604 in
place of the unrouted Woods second-phase defeat. The new earned phase-one gauge
breaks do not set0x604 or bridge this gap. Forest, Cardon, Lake
and the existing Clozer keys therefore retain that disclosed upstream gap.
No Woods phase-two trials were performed.

## Redux comparisons

Exactly one Redux run was launched for each final new file. The compact
Redux encoding is checked to have identical button masks at every pass and
identical CD-relative entries; it changes representation only.

The shop comparison first differs at6988 (equal through6982): Z is4096 on
PC and4128 on Redux. Thirty of455 overlapping sampled lines differ. Redux
ends at7925 in stage4 area1,(-32,-1,304), yaw0, HP72, msg14. It reports
`emulator paused (CPU exception?)`, pc80011cf8, ra80011eb8, then reaches the
300-second wall timeout. It does not reach the road. The complete PC replay
ends30352 with zero probe errors. Evidence: `build/pc/segroute53/shop-final-replay`
and `shop-redux`.

The mine comparison first differs at5200: X is-2131 on PC and-2129 on Redux.
103 of402 overlapping sampled lines differ. Redux reaches7606 at
(-5866,-1,7257), yaw1624, HP28, msg16, txt1388687; the PC endpoint has
msg16, txt1389197 and the pose above. No Redux RAM is read, so the different
message/text endpoint is not evidence of its boss gauge or handler value.
Full cross-backend acceptance remains open. Evidence:
`build/pc/segroute53/shop6-intro2`, `shop6-adapt-mines` and `mines-redux`,
with `crosscheck.json` retaining the comparison results.

The buster comparison first differs at5200 too: X is-2131 on PC and-2129
on Redux;141 of440 overlapping sampled lines differ. Its partial Redux
end is7838,(-5538,-1,5877), yaw1128, HP76, msg0, chapter1/1. The run reports
`emulator paused (CPU exception?)` at frame17988, pc8007a138, ra80020dac,
then reaches the300-second wall timeout. It does not reach the gauge break.
The complete PC replay ends10078 with zero errors. Evidence:
`build/pc/segroute53/gauge-final-replay` and `gauge-redux/crosscheck.json`.
The final507-press file's279-press Redux encoding was checked for identical
button masks and CD entries; there was no retry or changed-input Redux run.

No PC stop or game/runtime defect was established by these input-routing
attempts; no production C or `src/pc` fix is included.

## Clozer on the chained keys

The explicitly authorized second master merge is `7630d6178`, merging
`46d6e51c6` (pcplay37–38). The entry card remains
`card-clozer-chained-keys535-534`: Springs owned/enabled, HP maximum96,
buster parts3/6/21 and levels7/2/2/1. Its sole owned special is Splash Mine,
slot11 at levels0/0/0/0; Shining Laser13 and part0x512 are absent. These are
inherited chain properties, including its disclosed upstream0x604/loadout
gaps, rather than equipment newly earned by this task.

The old `seg_clozer_two_keys` duplicate now uses the already registered
key534 continuation from `card-clozer-chained-key535`. The Lake recipe card,
its five restored press files and the separate recipe key534 file are
retired, together with `RECIPE_CLOZER_FILES` and its four-consumer test
allowance. Neither boss join starts from that recipe anymore.

`pc_play_seg_clozer_generator_chained.press` reaches the generator by
ordinary inputs from the chained two-key card. Fresh Continue at5200 is
area5 (285,-1,1350), yaw3072, HP96, keys534/535 set. The adapted approach
and spaced CIRCLE interactions reach7360 in area8 (-33,-1,822), yaw3088,
HP96, msg0, with49 set and53/536/44/21 clear. It has259 presses.

Both boss entrance producer IDs use this generator recording. Their
remaining override is position only: area8 (-1280,-769,-1344), yaw2048 on
the raised boss walk. The generator floor ends atY=-1; the walk isY=-769.
The measured Springs jump rises about490, and this area has no lift.
The previously surveyed area7 ledge lift stops atY=-1121 and was not called
from the floor; the area6 bridge atY=-577 was not reached through the
measured guard/false-wall approach. These measurements leave this entrance
open; they are not a proof that all possible approaches fail. No key,
boss flag, generator flag, health or equipment is supplied by this join.

The unchanged lane6 boss file first differs at5200 in HP96 versus80 and
loadout; it ends8300 in area7 (-2015,-1,830), HP33, with536 still clear.
`pc_play_seg_clozer_boss_chained.press` adapts the same fight prefix and
right-chest exit. Boss flag53 first appears6646, HP65. The final8362 is
area8 (3741,-769,736), yaw2968, HP1, msg0;53/534/535/536/49 set,44 clear.
There are432 presses. `card-clozer-chained-boss` copies this endpoint
without overrides. Fresh Continue heals to96 by the game.

### Console and the Flutter return by inputs

The console position forge is replaced by
`pc_play_seg_clozer_console_return_chained.press`,801 presses. A nonfighting
return attempt dies8746 in area9 (-5915,-952,-1280); retaliatory buster
inputs preserve the return. The retained route walks area8's ground exit,
area9's ramps and area5's east exit to area4, then jumps onto its powered
lift and interacts facing2048. It reaches area3 at12526, HP33, then walks
area1 to area2. The final18664 is (256,-97,96), yaw2048, HP33, all three
keys and53/49 set,44/21 clear. Both old console producer IDs now make
ordinary copies here, with no position or other state override; their
names remain for compatibility only.

The unchanged console-key recording starts with HP96 and Z96 rather than
the recipe's HP80 and forged Z100. It still earns44/21. The unchanged
console-plus-Flutter return recording then reaches14000, stage23 area3,
HP96, chapter7, with21/44/53/49 set. Its area1 powered lift and area0
surface lift remove the need for the separate air-entry position forge on
this path. Input reach is established by the complete PC recording,
`build/pc/segroute53/console-earned-flutter`.

### New Clozer Redux comparisons

There is one black-box Redux launch per new final recording, without
changed-input retries. Generator first differs5200 in random-call count
535/532; first non-random difference5692 is X-5505/-5528,
Y-1019/-1010, yaw128/-128. All361 overlapping lines differ, and Redux
ends7360 in stage0, chapter0, rather than the generator.

Boss first differs5488 in txt1391628/1391627, equal through5482;
first non-text difference5494 is Z3360/3392.356 of443 overlapping lines
differ. Its partial run reports a CPU exception at frame17986,
pc80011cfc/ra80011eb8, then the300-second timeout. The console-return
comparison agrees through7932 (456 overlapping lines); it then reports a
CPU exception at frame17990, pc80011cec/ra80011eb8 and times out300s,
well before the PC console endpoint. None establishes PS1 acceptance of
the complete new leg. Evidence: `build/pc/segroute53/{generator,boss,console-return}-redux/crosscheck.json`.

### Air battle and the chapter-8 boundary

Lane6's unchanged air-entry script first differs on the chained state at
Continue5200: HP96 rather than80, and the owned special is Splash Mine11
rather than Shining Laser13. The ordinary console/Flutter recording reaches
the actual landed Flutter at12268, area11 (-424,-1,-192), yaw2048, then
stage23 area3 at13750. `seg_clozer_air_battle` now uses these complete inputs
from the ordinary console copy. `seg_clozer_air_join_card` is retired; no
replacement position or loadout forge is introduced.

The old laser victory script, replayed from the same-position air join
with the chained loadout, enters defeat mode10 at13516 while player HP
is still96, and returns to stage0/chapter0 at13978. This is air-battle
defeat, not a measured player-HP death. That blocks the dependent chapter-8 city
walk and support heal before their own inputs can start in chapter8. Their
first differing prerequisite is the same fresh Continue HP/loadout; no
chapter-8 endpoint on the chained loadout is claimed. The release entries
`seg_clozer_air_battle_win`, `seg_ch8_city_walk` and `seg_ch8_heal_card` are
retired because their published assertions depended on the retired recipe
loadout. Their existing input files remain as historical lane6 recordings;
P37/P38's original measurements are historical, not chained acceptance.

`pc_play_seg_clozer_air_buster_chained.press` adapts the first two combat
phases to the inherited buster. It includes the entire console and Flutter
prefix, starts from `seg_clozer_gen_console_join_card`, and stops at33692
in the final air phase, chapter7. The five-shot R2/SQUARE bursts with jumps
clear the flyers at24434; the large ship is active at26102 (HP5184), and
manual buster aim with a40-unit yaw tolerance clears it at31412. The final
boss is selector0x0f, HP2048, at33692. These enemy HP/phase observations
come from passive PC reads; the release checks use the supported player,
stage and flag facts, and do not claim an enemy-HP oracle.

The exact remaining condition is a surviving final air-phase kill followed
by the chapter7->8 transfer. The retained file stops at its entrance. In
bounded continuations, plain manual buster aim reduced HP2048 to1238 but
the player died; R2/UP aim reduced it to1418. The actor orbits at radius3584,
yaw delta-12 per update; its eight registered hit points share body Y,
usually-2048, while the player's deck Y is-1473. No equipment acquisition,
final-phase victory or input-earned chapter8 is established. These failed
continuations do not establish impossibility or a port defect. No Woods
phase-two search was run.

The air-buster file's single Redux comparison agrees through7925,
455 overlapping state lines, in the console scene (stage18, HP96).
It reports CPU exception frame17982, pc80011cf4/ra80011eb8 and the
300-second timeout. This comparison does not reach the Flutter or any
air combat. Evidence: `build/pc/segroute53/air-buster-redux/crosscheck.json`.
The complete PC replay ends33692, stage23area3, HP72, chapter7, zero
probe errors; no chapter8 milestone is asserted.
