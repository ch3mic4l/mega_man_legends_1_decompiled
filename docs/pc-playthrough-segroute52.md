# P-S52 — Clozer keys and the unforged attack continuation

This continues P-S51 after the authorized merge of master `975c6fded`.
The key inputs were recorded against ea29ed4c0 (the optional flag observer);
the seven-record raid inputs were recorded against 29de0049a, and the full
City Hall winner against 714746ce7, and support-car continuation against
7597abeee; the grounded Yass transfer against 8e0e27fc9 and road extension against
44d7be65a. All use CPU CD timing and `tools/pc/doorroute.py`'s Walker. Private waypoint
geometry came from lane6's pcplay36 area9/area8 legs. No game state was
changed by the driver. The Clozer chain retains the upstream forges disclosed in
P-S48; this task adds no flag, position, chapter or equipment forge.

## Start and first differences

`card-clozer-chained-area5` is the actual area3 route's copied endpoint.
After Continue, pass 5200 is stage 19 / area 5, chapter 7/7,
`(-4864,-769,-1216)`, yaw 2048, HP 96. Jump Springs are **owned and enabled**:
a passive PC read finds flag 0x521 set and Player_work+0x16B=1. The saved
image's +0x1D5 is 1; flag 0x56C is clear. The card's checksum validates.

The old key535 recipe begins at pass 107022 with
`(-4864,-770,-1408)`, yaw 2048, HP 34, mode 13 / step 1, flags 0/4 clear and
rand_calls 276299. The new Continue starts mode 11 / step 2, flags 0/4 set,
rand_calls 732. These are different starts, before any key input is reused.
The unchanged shifted suffix misses area3's west door. The joined recording
therefore adapts the door approach, goes through area4 onto area5's south
ground, kills the ground foe, and follows area9's bridge and ramps to area8.

The key534 recipe was an independent run from that same old area5 recipe,
with key535 clear. The joined key534 recording instead Continues from the
**earned key535 endpoint in area8**, HP 96 and key535 already set. This is
its first difference. It reverses the area9 ground/ramp route to area5,
then adapts the three Springs jumps with four-pass yaw taps. Holding a turn
for the old suffix's duration does not reproduce its facing from this state.

## Registered route and ordinary copied saves

| Entry | Start | Result |
|---|---|---|
| `seg_clozer_key535` | `card-clozer-chained-area5` | key535 at 10006, area8, HP 66; dialogue clear at 10798 |
| `card-clozer-chained-key535` | same | ordinary copy at 10799; frames 10800 |
| `seg_clozer_key534` | `card-clozer-chained-key535` | key534 at 7830, HP 78; return to area5 ground at 8184, HP 52 |
| `card-clozer-chained-keys535-534` | same | ordinary copy at 8185; frames 8186 |

The input files are `config/pc_play_seg_clozer_key535.press` (583 presses)
and `config/pc_play_seg_clozer_key534.press` (355 presses). Their normalized
SHA-256 values are pinned by the release manifest. Both final files replay
to their ends on the PC: key535 ends area8 `(-6232,-1,800)`, yaw 1128,
HP 66; key534 ends area5 `(285,-1,1350)`, yaw 3072, HP 52, msg 0. The latter
has keys 535/534 set and 536/53/44/21 clear, chapter 7/7. Its obtained-item
notification can remain visible while movement works; the private controller
masks that notification when deciding whether dialogue needs advancing.
The PC observer and the game itself keep their original state.

Both card producers use `chain: copy`, one file, with no stage, entry,
position, chapter, flag or equipment override. A fresh Continue of the final
card reaches 5200 at the same ground pose, HP 96, both keys set, chapter 7/7,
0x1F0/0x4C set and 0x604 clear (the flight consumed it). Lane6's next leg
should start from **`card-clozer-chained-keys535-534`**, taking control by 5200.
The remaining boss/third-key/0x44/0x21/air-battle routing belongs to lane6.

The old `seg_lake_takeoff_join_card` producer is retired now that neither
key starts from it. Its five recipe files are deleted: `seg_lake_connected`,
`seg_lake_takeoff_join`, `seg_flutter_clozer`, `seg_clozer_console_chain`
and `seg_clozer_area3_door` (all with the `config/pc_play_` prefix and
`.press` suffix). The tests no longer retain `RECIPE_CLOZER_FILES` or the
allowance for keys to start from the old producer. Historical sections of
`pc-playthrough.md` describe those earlier measurements, not active entries.

## Segroute51 review fixes

Before the merge, the five recipe headers were clarified as used only by
key535/key534 until joined; all three chained press headers gained driver
and recording-revision provenance. Their input bodies were unchanged.
After the merge, optional observer facts for 0x1F0/0x604/0x4C were implemented
and tested in ea29ed4c0. The later required branch-overlap check found
`src/pc/game/jev_link.c` conflicting with lane6, so 9864cffd5 reverts that
optional observer and its tests/facts. The passive readings above remain
scratch evidence; they are not final machine-checkable release facts.
Findings 1 and 2 remain fixed. No game C or PS1 bytes changed.

## Redux comparison

One same-card comparison was attempted for each new file, with six-pass
samples from 5200 and a 300-second wall limit. Key535 first differs at 5200:
z PC -1216 versus Redux -1248, rand_calls 732 versus 726. All 455 overlapping
samples differ. Redux stops at 7929, area5 `(-529,-1,1855)`, HP 96, after
`FAIL STAGE frame=17985 pc=0x800174b0 ra=0x80015dd4 reason=emulator paused
(CPU exception?)`; it does not reach the key endpoint. No retry or cross-backend
acceptance is claimed. Evidence: `build/pc/segroute52/key535-final-{pc,redux}`.

Key534 has no difference in its 455 overlapping sampled lines through 7928.
It stops there at `(5131,-769,-167)`, yaw 3200, HP 60, after
`FAIL STAGE frame=17981 pc=0x80011cec ra=0x80011eb8 reason=emulator paused
(CPU exception?)`. It collected the key but did not reach the ground-return
endpoint 8184. Thus both complete input files are PC recordings; the partial
key534 agreement does not establish complete PS1 acceptance. There was one
run per file and no retry. The earlier key535 invocation rejected a missing
PC comparison log before launching Redux; it is a setup failure, not a second
Redux run. Evidence: `build/pc/segroute52/key534-final-{pc,redux}`.

## Earned attack win and City Hall continuation

The original `route-attack_unforged` already wins the uptown boss with the
basic buster and Splash Mines: the boss disappears at 35912, and the unchanged
recording ends at 38200 in stage 5 / area 1, `(-512,-1,6400)`, yaw 2368,
HP 11, chapter 0/0, with no text. This task registers an ordinary copy at
38201 as **`card-attack-unforged-win`**. Its producer has exactly the original
route's inputs and checks; it adds no equipment, position, stage, chapter or
flag override. The release run builds the `card-attack` ancestor afresh.
That ancestor is itself input-earned from New Game (90028 passes, 6197
presses), with no card flag or equipment override.

Fresh Continue (`attack-unforged-win-continue`) reaches pass 5200 at that same
post-attack pose, HP 80. The game's own load path restores maximum life and
selected weapon energy (`Actor_stage_reset`, then `func_80037594`); a passive PC
read measures Splash Mine energy 24. The unchanged winner has spent all 24
mines before saving. A preliminary recording that finished with the buster
retained one mine before saving, but the saved energy is not a carried
one-mine budget: Continue refills it. An early attempt raced its card producer
and is excluded from the evidence below.

The old forged raid control starts before the uptown boss with buster power
90 and HP 31. The unbroken original winner reaches its post-attack state with
the basic buster (24) and HP 11. Shifting the old suffix does not join these
states: the first overlapping post-win difference is the facing at control
12234 / joined 35978 (2048 / 2036). A later 13990-window alignment agrees for
424 samples, then differs at control 16536 / joined 40280 (yaw 2696 / 2568).
The direct continuation dies at 41318, `(1067,-839,2017)`, during the seven-record
raid (`fn=7`, nearest kind 35, life 504). These comparisons diagnose the
changed starting state; they are not a proof that a basic-loadout route is
impossible.

The ordinary checkpoint supports a better bounded join. New
`config/pc_play_cityhall_unforged_seven.press` starts from its real Continue,
walks through the area-1 door at yaw 2048, and reaches stage 6 / area 2 at
5410, `(96,-1,-9728)`, HP 80. Two awaiting KITE legs (near 400, far 1200,
strafe LEFT; selectors 0x20/0x23) clear all seven live pool records by
**27166**, `(1495,-769,6204)`, yaw 965, HP 60, msg 0, chapter 0/0. The
`cityhall-unforged-seven` release entry pins the full input hash and endpoint.
A separate foe-selector trace observes the live count fall to one and then
zero. All 3,627 sampled overlapping states are identical when replayed from
the exact original winner's copy and the preliminary buster-finish copy.
Evidence: `build/pc/segroute52/raid-original-seven` and
`raid-copy-records-v2-j0`; the endpoint's passive energy read still finds 24.

The complete continuation now wins the following 2,496-HP HUD boss with
that same basic loadout. Short jump pulses alone reached 1,308 life remaining
and died. A passive action trace showed that some pulses stayed on the floor
and that the first melee hit cost 32 HP. Holding a directional jump for 48
passes at 28118 (LEFT), 28988 (LEFT), and 29984 (LEFT), with the mixed
mine/buster KITE inputs between them, avoids that opening hit and the later
fatal approach. The boss first reaches zero at 30422, with player HP 44.
The messages then finish in the Mayor's office at **38006**, area4
`(-78,-1,-81)`, yaw 4032, HP 44, msg 0, chapter 0 / pending chapter 1.
A passive endpoint read confirms 0x640/0x51/0x2C set, 0x7E0 clear and
Splash Mine energy 4: twenty mines were spent during the HUD fight.
This completes the City Hall story transition. The winning input file was recorded against
714746ce7. Evidence: `build/pc/segroute52/copy-raid-latejump-29984-LEFT-48`.

The Woods phase-2 forge is untouched, and there are no new Woods trials.

A diagnostic ordinary copy at 27501 (after the seven-record clear) does not
provide a reusable boss checkpoint. Fresh Continue at 5201 respawns all seven
records at `(0,-1,-9600)`, HP 80, despite retaining 0x628/0x626; 0x640 is clear.
Entity life/count state is not a saved raid completion. This scratch card is
not registered or used as a route prerequisite. Evidence:
`build/pc/segroute52/raid-seven-{copy,continue}`.

The single Redux comparison for `pc_play_cityhall_unforged_seven.press` uses
the exact original earned winner's copied card. All **420 overlapping sampled
states through 7714 agree** on the common state fields. Redux ends its partial log at 7719
with `FAIL STAGE frame=17986 pc=0x80024104 ra=0x80023e7c reason=emulator paused
(CPU exception?)`, followed by the 300-second timeout. Its last sample is
stage 6 / area 2, `(-1838,-769,83)`, yaw 2568, HP 80, msg 1. There is no
first difference in that overlap and no complete PS1 acceptance. The PC
release entry and replay reach 27166. Evidence:
`build/pc/segroute52/cityhall-unforged-seven-redux` and `raid-original-seven`.


## Support car and remaining forged consumers

The earned City Hall end and the old forged route's later Mayor endpoint have
the same pose and facing, but different HP (44 / 11), random counts
(4013910 / 2331527), loadout and scene phase. Reusing the old car/road suffix
with only a -494 pass shift misses the support car. Waiting 674 passes before
the shifted suffix also misses it; neither is an earned continuation.
The adaptive route follows area4 door0 to area0 and the original car waypoints.
A 65-unit radius oscillates around (560,1000); raising it to 110 allows the
approach to finish. CIRCLE at (617,-769,1361), yaw3064, opens SUPPORT at42844,
HP36. The car remains the stage6 area0 pool0x9CF88 slot0 kind0x11 at
(896,-769,1408), heading3072; its west-side reach and facing checks are unchanged.

Shifting the original menu inputs by -318 then selects Talk to Data and
Energy Charge: the first sampled full HP80 is44992. Leave returns control by
53682 at (544,-769,1408), yaw1024, HP80, chapter1/1, msg0, gmode3. This is
an input-earned heal with the original maximum life; no life item or damage
cut has been granted. Evidence: `build/pc/segroute52/earned-car-approach2`
and `earned-carmenu`. The complete recording is preserved as
`config/pc_play_cityhall_unforged_heal.press` (4,769 presses), with the
`cityhall-unforged-heal` release milestone checking SUPPORT and the
53,682 endpoint from `card-attack-unforged-win`.

The first adapted jumping Yass route dies at57072, stage16 area0
(7315,-605,-3955), HP0. Subsequent bounded approaches established the correct
east-door geometry but kept jumping at the door. These failed probes were
superseded by the grounded transfer below, without changing game code.

The full `pc_play_cityhall_raid.press` also has one Redux attempt, with the
same earned start card. Its 420 overlapping sampled states through7714 agree
with the full PC replay (`cityhall-full-pc`), with no first difference in that
overlap. Redux's end is7719 at (-1838,-769,83), HP80, message1. The300-second
run stops after `FAIL STAGE frame=17986 pc=0x800219a8 ra=0x8002190c reason=emulator
paused (CPU exception?)`. There is no retry and no complete PS1 acceptance.
The full PC replay ends38006 at the Mayor endpoint above with zero probe
errors. Evidence: `build/pc/segroute52/cityhall-full-{pc,redux}` and
`/tmp/seg52-cityhall-full-compare.log`.


## Earned Yass transfer and road scene

The shifted old Yass suffix starts at53682 with the same pose/yaw as old54000,
but HP80 rather than96 and different random state. First sampled pose
difference: old54300/new53982, x2825/2720 and z3883/5702. It ends58482 still
in City Hall, HP72. The adapted route instead enters stage16 at54414,
(-8704,-513,-5632), HP80.

The floor-map route with a128-unit collision buffer goes through
(-8704,-5504),(-7424,-1536),(-7424,-768),(-6144,1536),(-4352,3200),
(-1280,3200),(-1280,1792),(3968,-384),(8448,-384),(8448,-4352).
It reaches56172 at(8465,-552,-4549), yaw4096, HP80, still jumping.
The decoded stage16 door1 center is(8448,-512,-4640), angle0; the normal
approach is(8448,-4544), destination stage17(768,-513,11136).
`src/main/game_800485E4.c:3813` (`func_80051970`) accepts the door interaction
only in action0/1/4. Releasing CROSS and using grounded CIRCLE solves this
specific failed transfer. Two bounded input variants (0/18 settling passes)
both transfer56328, HP70, chapter1/1, msg0, yaw0. The chosen zero-settle
recording is `pc_play_car_heal_yass.press` (5152 presses); it now starts from
`card-attack-unforged-win`, and its registered endpoint is56328. Its independent
actual-file PC replay reaches that endpoint with zero errors.

The old recipe's road endpoint begins58800 at(573,-513,9750), yaw1040, HP59;
the new earned road begins56328 at(768,-513,11136), yaw0, HP70. These are the
first differences before reusing its waypoints. The new Walker faces west,
walks to(-3520,1792), uses CIRCLE yaw1024 to enter stage10, then follows
(1700,9000),(1451,9454),(-2700,9454) and advances the scene message.
`pc_play_road_stage10.press` and `route-road_stage10` now end59070 at
stage10/area0(-3328,-1,6656), yaw12, HP50, chapter1/1, msg0/gmode3,
flag0x7E1 set. This proves the road and intro endpoint, not a Woods boss win.
Driver evidence: `earned-yass-ground-door-0`, `earned-road-joined` under
`build/pc/segroute52`; all controller changes are ordinary inputs.

The historical road file is retained as `pc_play_road_stage10_recipe.press`
and `recipe-road-stage10`, solely to reproduce the existing
`card-road-stage10` and its Woods consumers. That card still copies the old
forged-uptown route at60470. Replacing its start changes the loadout, pose,
HP, random state and boss timing; its gauge/mine legs have not been joined
to the earned state. **This is the remaining attack-forge dependency.**
No new Woods trial is permitted without a new specific code lead; none was
performed. `card-woods-boss-604` also remains the separately disclosed
phase-2 forge. The complete attack-boss forge cannot yet be retired.

The support-heal recording also has one actual-file PC replay and one Redux
attempt. PC ends53682 with zero errors at the registered HP80 endpoint.
Redux has420 overlapping state samples, all equal through7714; its partial
end is7718 at(-1838,-769,83), yaw2568, HP80,msg1. The300-second run reports
`FAIL STAGE frame=17984 pc=0x80023fd8 ra=0x80023e7c reason=emulator paused
(CPU exception?)`. There is no first difference in the overlap, no retry
and no complete PS1 acceptance. Evidence: `heal-final-{pc,redux}` and
`/tmp/seg52-heal-final-compare.log`.

Earlier bounded Yass variants (correct-cell, southern detour, wider floor
and mixed-weapon clearing) either died or stalled; none supplied a successful
transfer. The128-buffer path plus grounded interaction supersedes their
survival/transfer gap. These were input-routing diagnostics, not evidence
of a PC game defect. No production C fix was needed.

Yass and road each received one launched Redux attempt with the same ordinary
start card, six-pass samples from5200 and a300-second limit. Exact partial
results and final all-entry validation are recorded in the task report.
For road, the initial invocation exceeded the environment-string limit before
launch. Its successful launch uses an equivalent3724-press encoding: each
button's adjacent intervals are united, equal intervals regrouped into chords;
all button masks through59070 and all CD-relative entries are asserted equal
to the5601-press committed file. No gameplay timing or input was changed.
