# Earned Lake chain through Clozer (m7-segroute73)

This continues segroute71's landed-Flutter Guidance card. Every new card below
is a normal save-copy continuation driven by inputs. The ancestry still contains
`card-earned-road-604-survey`'s Woods 0x604 forge; this work does not earn or remove
that prerequisite. No new card override, position join or item forge is introduced.
Cards and native diagnostic dumps stay ignored under `build/`.

| Milestone (prefix `seg_lake_earned_life_clozer_`) | Parent card (prefix `card-lake-earned-life-clozer-`, suffix `-survey`) | Save / end pass | End | HP |
| --- | --- | --- | --- | --- |
| active_flutter | guidance-flutter | 7498 / 7500 | stage19/area11 (-64,-1,192), yaw2048 | 96 |
| key534 | active-flutter | 9802 / 9804 | area5 (5725,-769,-257), yaw3064 | 96 |
| roof | key534 | 6476 / 6478 | area6 checkpoint6474 (797,-577,-1538), yaw0 | 96 |
| boss | roof | 11824 / 11826 | area8 (3741,-769,758), yaw2968 | 0 |
| console | boss | 9424 / 9426 | area2 (256,-97,128), yaw2048 | 4 |
| air_first | console | 23374 / 23376 | stage23/area3 (0,-1473,-256), yaw1024 | 96 |
| air_win | air-first | 26002 / 26004 | stage27/area8 (112,-1,216), yaw3072 | 67 |
| city_heal | air-win | 20802 / 20804 | stage25/area3 (-6144,-1,8192), yaw3072 | 96 |

The manifest records exact checkpoint facts before each save, canonical input hashes, parent ids and
save-copy provenance. Continue restores HP96; Roll develops and equips Active
Buster using the earned Guidance Unit. Passive native observations confirm
0x44B=1, 0x563=0, 0x4C8=1, 0x4B=1 and weapon selector8. The owned buster parts
remain 10/11/0 (attack2, energy1, range2, rapid0), with 850z and life maximum96.

## Inputs and mechanisms

Lane6's read-only `config/pc_play_pcplay_chained_clozer.press` and
`docs/playthrough/3-clozer.md` (pcplay48) supply the mechanism order, Roll menus,
return-door sequence and ledge-lift timings. Their old chain has different owned
parts and random state; its later combat inputs are not assumed to replay here.

For key534, the return starts from the newly developed Active Buster card. The
player crosses area5 south to north before waking its first guard, then makes
three ordinary jumps from the floor to the first pillar, the second pillar and
the raised east side. The route follows the north edge to the eastern chest and
closes its dialogue: 0x534 and 0x535 are both set, HP96. It then returns through
area5 door2, at (256,0,2304), to the lower floor of area6.

Roof cell278, at native PS1 RAM address 0x8015CD0E, starts with health1. Its
opening spans x512..1024 and z-1536..-1024, at ceiling height around -577.
A timing sweep of paired Active Buster shots while locked onto the moving flyer
finds hits at T6308 and T6320 (also T6344 in an alternate pair). The retained
pair is at6308/6320, with R2 from6248. Passive reads confirm cell0. Ordinary
movement approaches (814,-1452), turns to yaw0, holds CROSS and then UP; the
rim grab reaches the upper floor at (797,-577,-1538). No Jump Springs are used.
The saved card resumes on that upper floor; cell destruction itself need not
persist across Continue.

## PC and Redux evidence

Each retained press file was replayed on the native PC through its full manifest
end, using CPU CD timing and its proper parent card. Each also received exactly
one proper-card Redux comparison with minimum hold1:

| File suffix | Comparison before startup limit |
| --- | --- |
| active_flutter | SAME through1928, 482 state lines |
| key534 | SAME through1913, 478 state lines |
| roof | SAME through1929, 482 state lines |
| boss | SAME through1931, 482 state lines |
| console | SAME through1906, 476 state lines |
| air_first | SAME through1895, 473 state lines |
| air_win | SAME through1930, 482 state lines |
| city_heal | SAME through1930, 482 state lines |

All eight Redux runs time out during boot/menu, before Continue reaches the
route. Their failure diagnostics report an emulator pause (CPU exception?). These comparisons do not establish PS1 acceptance
of live Clozer inputs. PC route exploration found no demonstrated PC stop or
incorrect game behavior requiring a production fix.

## Boss and right chest

The roof card reaches area7's raised walk by inputs. Lane6's ledge-lift timing
is reused, followed by UP+SQUARE into the arena. All three boss bodies begin at
life1728 each (5184 total); this loadout's main-buster hits remove40. Initial
kiting, straight strafing, jumps and circular approaches died. The retained
approach uses near900 and turn900, alternating R2+SQUARE with retreat fire and
R1+CROSS. Victory is visible by pass9426, flag53 by9432; HP0 is still alive.
The route opens the north boss door and follows the raised right path, using
the old lane3 boss recording's waypoint order rather than cutting its corners.
Circle at (3741,-769,758), yaw2968, opens chest536. Save11824/end11826,
checkpoint11820: stage19/area8, HP0, flags49/53/534/535/536 all1, 44/21 both0.
The parent is `card-lake-earned-life-clozer-roof-survey`; the new id is
`card-lake-earned-life-clozer-boss-survey`, milestone suffix `boss`.
Full PC replay11826 passes. Its one proper-parent Redux comparison is SAME
through1931 (482 state lines), then the same startup timeout before Continue.
Continue from the new boss save restores HP96 with both keys and chest536 set.

## Existing entry boundaries

No existing entry is claimed reachable with fully input-earned Woods0x604:
that survey prerequisite remains in every new card's ancestry. The new chain
nevertheless removes the old raised-boss entrance position join from the
Clozer continuation. Existing ids and endpoints are unchanged, including those
in the read-only lane6 and decomp trees.

Lane3 and decomp's `card-clozer-chained-keys535-534` is structurally met with
both keys, but the new key534 save is on the eastern ledge at HP96 rather
than the old ground (285,-1,1350), HP52. Lane6's
`pcplay_chained_clozer_raised_walk`, `pcplay_chained_clozer_boss` and
`pcplay_chained_clozer_boss_card` start at that old keys card. Their generator,
Active Buster and roof prerequisites are now reached by inputs here; their
recorded inputs still require adaptation for the new position, equipment and
random state. Lane3/decomp's `seg_clozer_chained_generator`,
`card-clozer-chained-boss-join` and `card-clozer-chained-gen-boss-join` end at
the old ground generator boundary (-33,-1,822), yaw3088, HP96. The new roof
card instead resumes area6's upper floor, then reaches the raised arena floor
through area7's lift. This is a route past that boundary, not an identical save.

`seg_clozer_chained_boss` and `card-clozer-chained-boss` (lane3/decomp)
are met at the right chest with all keys and flags49/53 set, 44/21 clear.
The old endpoint is (3741,-769,736), yaw2968, HP1; the new endpoint has z758,
HP0. Continue restores96 on both. Our current parts10/11/0 give buster2/1/2/0,
and selector8 is equipped; the old own boss recording used selector11 and
stronger equipped parts. Lane6's old raised route has different owned parts
and HP maximum80; our life maximum is96. Owned beta parts inherited earlier
remain in the inventory but are not the currently equipped parts. These
loadout and random-state differences prevent treating the old combat files as
validated replacements merely because the story flags agree.


## Continuous boss-to-console return

The new console card's parent is `card-lake-earned-life-clozer-boss-survey`.
Continue restores96. The old console-return file dies in area9 with this
loadout; segroute71's descending waypoints with SQUARE during movement preserve
HP64 on entry to area5. The route passes around the central platform through
(256,1800), (-500,1800), then enters area4 at HP24. It aligns beside the powered
lift, settles horizontal motion, jumps, turns to2048 and uses Circle. Area3 is
reached at HP24, then area1 and area2 are crossed continuously. The console
checkpoint9420 and save9424 carry HP4, flags49/53/534/535/536 all1 and44/21 both0.
The new id is `card-lake-earned-life-clozer-console-survey` (milestone suffix
`console`). Scratch lift controllers oscillated or carried sideward motion
into the jump; they are discarded. A scratch area3 save resumed at an unusable
default point and is also discarded. No such intermediate card is registered.
The console file's full PC replay9426 passes. Its one proper-parent Redux
comparison is SAME through1906 (476 state lines), then a90s boot/menu timeout
with the diagnostic `emulator paused (CPU exception?)`, before live-route input.

The console card also passes the old `card-clozer-chained-console-join` and
`card-clozer-chained-gen-console-join` boundaries. Those producers end at
(256,-97,96), HP33; the new console checkpoint is z128, HP4. Continuing the new
card restores96, and inputs activate the console flags44/21 and return to the
landed Flutter. This reaches the prerequisites of
`seg_clozer_chained_console_keys`, `seg_clozer_chained_flutter_return` and
`seg_clozer_chained_air_battle` without the old Clozer position join. It retains
the Woods0x604 survey ancestry and the equipment/random-state differences above.

## Earned air continuations

The console card Continues at HP96. The adapted old Flutter return walks out
through areas1/0, uses the lift, then enters the landed Flutter. Roll's first
menu uses selection2 for Takeoff, followed by selection0 for Yes. Selection1
opens Support; a scratch attempt with that choice was discarded.

The first battle has five selector0x32 flyers, each starting at512 life; the
main buster accepts40 damage per hit with the retained2/1/2/0 equipment.
Manual tracking, burst fire and different jump/strafe timings were tried.
The retained R2/SQUARE, leftward movement and horizontal aim inputs set flag605
by23370. Checkpoint23372 is stage23/area3 (0,-1473,-256), yaw1024, playerHP96,
ship2848/6400. Save23374/end23376 produces
`card-lake-earned-life-clozer-air-first-survey`, parent the earned console card,
milestone `seg_lake_earned_life_clozer_air_first`. Its full PC replay passes.
The single proper-parent Redux comparison is SAME to1895 (473 state lines),
then a90s boot/menu timeout with `emulator paused (CPU exception?)`, before
Continue. This does not establish a CPU exception or live-route PS1 acceptance.

Continuous phase-two attempts exhausted the remaining ship health. Passive
native handler reads identify the large selector0x12 body's four aggregate
components: left1280, right1280, center1024 and core1600, total5184. Six small
272-life turrets are separate. The first three must break and finish their
animation before the core opens. The two outer hit points share the side
components' life. A nearest-actor life512 line is a different record and must
not be reported as the main body's total. No RAM is changed by these reads.

Manual yaw tracking, R2 pitch tracking, predicted aiming, outer-point selection
and strict center-first ordering were tested. The strongest continuous attempt
reached left0/right0/center24/core1600 before the ship died; no continuous
phase-two victory is claimed. Continuing the normal first-wave card restores
ship6400, preserving flag605 and placing the player on the deck. Center-first
manual tracking then breaks all four components and sets flag606 by19050,
playerHP96 and ship2182. This normal save continuation is distinct from the
unbroken continuous fight and retains the inherited Woods0x604 survey ancestry.

The final selector0x0F boss starts2048 life. Manual predictive aim with lead18,
left movement and jump24/60 reached208 life but the player died (confirmed
game mode9 at23940); right/up movement, lock-on and a late roll change did
worse. Lead12 with jump16/48 and left movement wins: life48 at23172,8 at23178,
no live boss by23202, then chapter8/8 and flag607/0x2A by25338. Player life is67
and ship1755. The file carries the phase-two win and final fight continuously
from the first-wave normal card. No phase-two-only save is used as its parent.
A save after phase-two exit, and another during the final fight, both resume
without usable control; both scratch cards are discarded. Their behavior is
not evidence of a PC regression or proof of PS1 playable-spawn acceptance.

The air-win checkpoint26000 and save26002 are stable chapter8 gameplay,
stage27/area8 (112,-1,216), yaw3072, HP67. Full replay end26004 passes.
`card-lake-earned-life-clozer-air-win-survey` (milestone suffix `air_win`)
starts from the first-wave card. Flags605/606/607 are temporary stage flags and
have reset to0 after stage27 installs; flag0x2A remains1. The air victory is
recorded before the transition, not inferred from those cleared end flags.

The city file starts with ordinary Continue from that air-win card. It restores
HP96 before the walk. The existing
`config/pc_play_seg_ch8_car_heal_chained.press` tail (old38204 onward) is reused
with a -32204 pass shift, after the new Continue preamble. It passes the support
car dialogue, then crosses stage27, stage4 and stage5 into stage25/area3.
Full replay20804 ends(-6144,-1,8192), yaw3072, HP96, chapter8/8, flag0x2A1.
The normal copy save20802 has checkpoint20800 and id
`card-lake-earned-life-clozer-city-heal-survey`, milestone suffix `city_heal`.
Continue already refilled life; this route does not measure an additional
Data Energy Charge refill. No money, equipment or position change is forged.

These boundaries now also meet own/decomp
`seg_clozer_air_buster_boundary` (the final boss starts2048; the old boundary
hasHP72), `seg_clozer_chained_air_buster_win` and `card-ch8-chained` (old air
end/card HP46 versus new67), then `seg_ch8_chained_city_walk` and
`card-ch8-chained-heal` (same stage25/area3 position, yaw3072 andHP96). The
new card reaches the start facts of `seg_ch8_heal_terminal`; equipment and
random state still differ. This is a list of story/position boundaries, not
proof that their old downstream inputs replay from the new cards. No entry
has been replaced, and none is claimed reached without the inherited Woods604
survey. The earlier raised Clozer entrance join is no longer needed here.

The air-win and city-heal files each received exactly one proper-parent Redux
comparison, minimum hold1. Both are SAME through1930 (482 state lines), then
time out after90s at boot/menu, before Continue. Their diagnostics say
`emulator paused (CPU exception?)`; live-route PS1 acceptance remains open.
The discarded phase-two save attempt also had one Redux comparison: SAME1882
(470 state lines), then the same startup limit. It is not a retained entry.
The city-heal card itself Continues through7000 to the intended stage25/area3
position, HP96, without an override.

The requested master921359b05 merge and exact JEV-key test repair precede these
route commits. The production S-state log is unchanged; the ordered test list
now includes all15 inherited route-fact keys. The merged regression tests pass.
Final tip, full-range checks, all-entry release evidence and sanitizer results
are recorded in `.team/m7-segroute73-r1-report.md`. No game-C body changed.
