# Playthrough notes: Chapters 2-4: the Forest and the Cardon ruins

Part of the route notes split out of `docs/pc-playthrough.md` (milestone table, problems list, how to
reproduce, story order) on 2026-11-13. Sections keep their original order and text.

## Forest chapter 2 → 3 by inputs (m7-segroute27)

`config/pc_play_seg_forest_chapter3.press` has 320 presses, including the six
Continue inputs. With CPU CD timing it walks from the Forest entrance through
areas 2, 1 and 0 to the north-end scene `1F`, using the default New Game loadout
and all 80 HP. This is a forged-card segment, not a connected chapter-1/license
playthrough. Flutter takeoff and the air-battle join remain outside this task.

**Reproducible card.** `seg_forest_chapter2_card` in
`config/release_milestones.yaml` starts New Game (`cd:9+400 START`,
`cd:9+700 CROSS`), saves slot 0 at pass 8000, and runs to 8100. The save destination
is stage 3, entry/area 2, pose `(6144,-1,24576)`, yaw 2136. The validated forge sets
chapter 2 (both bytes) and flags `2C` (attack aftermath) and `52B` (license reward),
retaining the generated New Game flags and equipment otherwise. No clear flags,
equipment preset, player-selector bytes or HP edit is supplied. This does not
replicate every side effect of the real license scene (including its rank call).
For the private runs the same recipe used `game_run.py --frames 8100`,
`--save-at pass:8000 0 --save-card segroute27-entrance --save-stage 3 --save-entry 2
--save-pos 6144,-1,24576,2136`, then `story_card.py --chapter 2 --set-flag 0x2c
--set-flag 0x52b --mark-forged`. Both backends receive the resulting identical
`build/pc/segroute27/forest.mcd`; the replay tools copy it privately.

**PC evidence.** `build/pc/segroute27/pc-chapter/probe.log` samples every pass.
The loaded player appears at 5083, area 1 at 5922 and area 0 at 7157. At 8388,
current/pending changes from `2/2` to `2/3`, at `(-2836,-1,-21161)`, HP 80.
The north threshold in `src/ovl/st03/forest_dialog_partner.c`, `func_8010B7DC`, is
z < -20819; scene `1F` finishes through `src/ovl/st03/area_spawns_and_forest_scenes.c`, `func_80104778`.
The finish increments pending; current remains 2 until the next stage install.
At the replay bound 18014 the player is stage 3 / area 0 / window `16`,
`(-2850,-1,-21279)`, yaw 2085, HP 80, gmode 3, mode/message 0, chapter `2/3`,
487 random calls. All 320 presses fire. No extra equipment or health is needed.

**Release assertions.** `seg_forest_chapter3` consumes its freshly generated card
and checks that endpoint including both chapter bytes. Together the two new
entries bring the manifest to 166 entries. The PC and Redux observers now expose
`chapter` and `pending_chapter`; tests reject wrong or missing endpoint bytes and
compare differing values when both logs have them. No game behavior or PS1 C was
changed.

**Same-card Redux first difference.** The per-pass comparison of
`build/pc/segroute27/pc-chapter/probe.log` with the Redux replay is equal through
6716. At 6717 only z differs: PC -1345, Redux -1314; x -2015, yaw 2136,
HP 80, 357 random calls and chapter `2/2` agree. The script presses DOWN at
6716. Redux reaches z -1345 at 6718, one pass after PC. This observation is
consistent with the existing input-phase issue P20; it does not establish a new
collision or chapter defect. No full-trajectory equality is claimed. The task
report records the completed Redux bounds and any endpoint evidence separately.

### Forest north exit installs chapter 3 (m7-segroute29-r1)

`config/pc_play_seg_forest_cardon_chapter3.press` extends the complete
segroute27 prefix through Forest north door slot 3. The release milestone
`seg_forest_cardon_chapter3` uses the same generated `seg_forest_chapter2_card`.
The 373 presses include explicit releases; SHA-256:
`1c133095541ccc66b63031386dd772e661d73ece7f0373a18c846ab1dcb123a8`.
The inherited seed still forges stage 3 entry 2, pose
`(6144,-1,24576,2136)`, chapter 2, and flags `0x2c` and `0x52b`.
HP 80 is observed; equipment and HP are not edited. License-scene side effects
remain unreplicated. This continuation adds no forge.

**P-S29.1 — verified stage install.** Forest's `2/3` current/pending chapter
becomes `3/3` at the stage-12 install, pass 18362. At the file's end, pass
18476, both PC and same-card Redux have stage 12, window 31, position
`(-6912,-1,8428)`, yaw 0, HP 80, gmode 3 / mode 0, message 0, 487 random
calls and chapter `3/3`; both end normally with zero errors or midpass events.
PC additionally reports area 0. The per-pass comparison agrees through 6716;
the first difference is the inherited z difference at 6717 (PC -1345,
Redux -1314). Of 18476 compared state lines, 583 differ. Equal endpoints do
not establish equal trajectories.

**P-S29.2 — exterior battle open.** The chapter-3 exterior presents scene
`0x1e`. The observed choice 1 returned to Forest; choice 0 continued the
battle. In st0c,
`func_80101000` waits for flag `0x30`; `Stg_route_actor_hit_on_contact` sets `0x30` and `0x31c`
after its collision probe returns nonzero. Private input surveys reached the
battle with HP 80 and four selector-`0x33` guards. During jumping and firing,
one tracked guard disappeared: at pass 20422 the tracked count fell from four
to three, with
HP 41. Subsequent navigation/combat attempts died or stalled against scenery.
Those attempts are scratch evidence, not an accepted route leg. No PC stop or
incorrect game behavior was isolated, and no game code changed.

**P-S29.3 — underground finish open.** This attempt does not connect to st0e
scene `0x19`, earn the three key flags (`0x52e`, `0x52f`, `0x530`), establish
door prerequisite `0x43`, earn pickup `0x1e`, or set finish flag `0x528` and
pending chapter 4. The battle remains an input-routing problem; these results
do not prove any prerequisite impossible at chapter 3. The older Cardon
forged-card survey is not a connected completion. P-S19.2 remains parked.

### Cardon exterior: first guard removal (m7-segroute30-r1)

`config/pc_play_seg_cardon_battle_first.press` retains the complete segroute29
prefix and adds the battle approach and jumping/fire inputs. Its 618 presses
include releases; normalized input SHA-256:
`92725bcd92100ad14bba8a61acfeb67cf32b1778bf21637e315eeb3e3bf98502`.
It uses the identical generated `seg_forest_chapter2_card` recipe above, including
the stage/pose/chapter-2 and `0x2c`/`0x52b` forges and unreplicated license-scene
side effects. This continuation adds no forge or equipment/HP edit. The milestone
`seg_cardon_battle_first` consumes that generated card and asserts the PC endpoint;
the merged manifest now has 169 unique entries.

**P-S30.1 — accepted partial battle.** PC replay ends normally at pass 20422,
stage 12 / area 0 / window 31, `(-7625,-1,2703)`, yaw 138, HP 41,
gmode 3 / mode 0, message 1, chapter `3/3`, 603 random calls, zero errors or
midpass events. Passive PC reads find three remaining selector-`0x33` guards
(the initial tracked count was four); their life fields are 448. The route actor
has state byte `+0xec = 2` and remaining mask `+0xee = 0x0e`.
Flags `0x30` and `0x31c` are clear. These reads establish partial progress;
the release assertion itself checks the exposed endpoint fields only.

**P-S30.2 — exact gate and open continuation.** In st0c,
`func_8010A0B4` clears each of the four route-mask bits when the corresponding
pointed record's selector byte ceases to be `0x33`. The route actor waits on
those bits while advancing its scripted states. Separately, `Stg_route_actor_hit_on_contact`
sets `0x30` and `0x31c` when `Contact_probe_actor` returns nonzero; that function is
a collision probe, not evidence that guard removal alone completes the battle.
`func_80101000` waits for `0x30`. Navigation/fire probes after the first removal
stalled against scenery or lost the remaining HP without clearing that gate.
No PC stop or incorrect game behavior was isolated; no game code changed.

The battle and all underground work remain open: the three key flags
`0x52e`/`0x52f`/`0x530`, door prerequisite `0x43`, pickup `0x1e`, and scene
`0x19` have not been earned by this continuation. In st0e `func_80100870`,
when `Fade_timer == 0` and `f05 == 2`, the finish sets `0x528` and calls the
chapter/transition sequence. That finish and pending chapter 4 are unobserved.
No prerequisite has been proved unearnable. The earlier forged underground
survey remains separate; P-S19.2 stays parked.

Reproduce the accepted endpoint with `tools/pc/jev_play.py replay
config/pc_play_seg_cardon_battle_first.press --backend pc --cd-timing cpu
--card1 build/pc/segroute27/forest.mcd --from-pass 1 --step 1 --end-pass 20422
--out build/pc/segroute30/first-pc`. All cards, passive-read logs, failed input
probes and pictures remain ignored under `build/pc/`; none is committed.

### Cardon battle victory and connected underground arrival (m7-segroute31-r1)

The two new files retain the full segroute30 input prefix and use the identical
`seg_forest_chapter2_card`, SHA-256
`a4dcb6f39e470fe0ff8a998df0ec2920d0ff7522f97ea01f3802c105938cc8d1`.
The inherited seed forges stage 3 entry 2, pose `(6144,-1,24576,2136)`, chapter
2, and flags `0x2c`/`0x52b`, after the New Game/save recipe above. License-scene
side effects remain unreplicated. Neither continuation edits the card, flags,
pose, chapter, HP or equipment. These are connected continuations of that
survey seed, not a natural license-to-chapter-4 playthrough.

**P-S31.1 — exterior battle won on PC.**
`config/pc_play_seg_cardon_battle_win.press` has 1418 presses; normalized
SHA-256 `738a3b4e20d1cf69ac478967152b7e73ec9a4e9d94bd57766824d2cee1ec2df3`.
Feedback-driven movement takes the western corridor, closes on the remaining
guards, and strafes with R2/SQUARE and intermittent jumps. Tracked guard count
falls 3→2 at pass 21754 (HP 41), 2→1 at 22810 (HP 31), and 1→0 at 25084
(HP 11). The scripted continuation and message inputs settle at pass 26000:
stage 12 / area 0 / window 31, `(2260,-1,429)`, yaw 858, HP 3, gmode 3,
mode/message 0, chapter `3/3`, random calls 5135. The full PC replay ends
normally with zero errors and midpass events. Separate passive reads find no
remaining guards, flags `0x30`/`0x31c` set, and the selector-`0x11` route actor
at point 13, mask 0. The release milestone asserts the exposed endpoint;
it does not assert the passive guard/flag observations.

The guards leave through damage/death, rather than an independent retreat
trigger. In st0c, selector `0x33` variant 0 dispatches through `St0c_pool_20_kind_33_subhandlers`
to `func_801063C8`; initialization `func_80106478` sets life to 28×16 = 448.
`func_801065E4` subtracts the low 24 bits of the incoming damage word at
`+0x2f0` from life `+0x6e`; nonpositive life clears the live bit and selects
death state 6. Its handler `Stg_launch_from_second_point` (st0c 0x80107530) changes the selector from `0x33`
to 0 and starts debris. `func_8010A0B4` clears each tracked mask bit when
that record ceases to be selector `0x33`, advancing its wait states through
the four removals. The final battle gate is still distinct:
`Stg_route_actor_hit_on_contact` sets `0x30` and `0x31c` only after `Contact_probe_actor` returns
nonzero, and `func_80101000` waits for `0x30`. The settled flags and subsequent
underground entry establish that the PC route crossed this gate.

**P-S31.2 — underground arrival, keys and chapter raise open.**
`config/pc_play_seg_cardon_underground_entry.press` has 1576 presses; normalized
SHA-256 `1889fedfb031e43cf830400039039883271052cd1a5b2a3143a364109beb8985`.
It walks from the won battle to the central northern entrance and uses CIRCLE.
Stage 14 installs at pass 26948. At pass 27500 the full PC replay ends normally
in stage 14 / area 0 / window 33, `(-3179,-418,2816)`, yaw 2048, HP 3,
gmode 3, mode/message 0, chapter `3/3`, random calls 49586, zero errors and
midpass events. Passive reads retain `0x30`/`0x31c` and find
`0x43`, `0x1e`, `0x528`, `0x52e`, `0x52f`, `0x530` clear.

Private input probes did not earn a key. The western approach stopped at
x=-4063 on a 384-unit rise toward floor -768 from floor -384; short and
held ordinary jumps did not mount it. This is a failed approach, not proof
that all paths to key 1 are impossible. The eastern approach reached
`(-765,-385,1841)` facing north and CIRCLE opened a message, without leaving
area 0 by pass 32000. The own-game door table `D_8010FE18[0]` gives this
passage position `(-768,-384,1792)`, flags `0x8003`, destination area 1.
Its lock index is 3: `func_80100370` calls `Scene_update_paired_slot_flags(3,1,0)` while
`0x43` is clear and unlocks it only after `0x43` becomes set.
`func_800519E4` rejects a door when its `0x7e0` or indexed `0x7e3` lock is set.
The natural input producer of `0x43` and a successful western key approach
remain unproven. No unlock or key is forged to continue.

The key/pickup/finish conditions remain those documented in segroute23:
`Stg_step_cardon_interaction_prompt` grants selector 1/2/3 keys `0x52f`/`0x52e`/`0x530`;
`func_8010C6B4` counts ownership into `0x609`/`0x60a`/`0x60b`.
`func_8010B9D0` waits for `0x60b` and the accepted choice before setting
pickup flag `0x1e`. The chapter-3 controller then requests scene `0x19`.
`func_80100870` finishes when `Fade_timer == 0` and `f05 == 2`, setting
`0x528` and raising the pending chapter. None of those underground rewards,
scene completion or pending chapter 4 was earned here. P-S19.2 stays parked.
No PC stop or isolated incorrect behavior was found; no runtime fix is claimed.

The new release milestones are `seg_cardon_battle_win` and
`seg_cardon_underground_entry`; there are 171 unique entries. Both consume the
same generated card and check their full-prefix endpoints. The segroute30
review's evidence wording is corrected to distinguish passive reads from
assertions. Its second note, that pc-check followed the earlier merge, needed
no action; that check was green and no merge is performed in this task.

**Same-card Redux comparisons.** One Redux replay was run for each new file,
using the card hash above and CPU-timed PC controls. The battle replay samples
every pass: first difference at 6717, z PC -1345 versus Redux -1314 (same
through 6716). Restricted to the exterior after arrival, first difference is
18891, text position PC 1389630 versus Redux 1389629; first outside text is
18897, question PC 1 versus Redux 0 and differing text. At the inherited
pass-20422 endpoint, HP is already PC 41 versus Redux 14. Redux reaches HP 0
at 21118, returns to stage 0 at 21755, and times out at 900 seconds, last pass
25788 in stage 0 with chapter `0/0`; it does not reach the requested 26000 end.
This is a failed bounded comparison, not PS1 battle-victory acceptance.

The underground-file comparison samples every sixth pass from pass 1; the
PC log is filtered to the identical sampled passes before comparison.
Its first difference is 6721, z PC -1472 versus Redux -1441 (same sampled
states through 6715). In the exterior window the first sampled difference is
18919, z PC 8268 versus Redux 8300 (same through sampled 18913).
At sampled 20425 it already has HP 14 versus PC 41. This records a comparison
of the complete file, with an inherited prefix divergence; no Redux equality
or connected underground success is claimed. Final run bounds are recorded in
the task report.

Reproduce the PC endpoints with `tools/pc/jev_play.py replay FILE --backend pc
--cd-timing cpu --card1 build/pc/segroute27/forest.mcd --from-pass 1 --step 1
--end-pass END --out OUT`, with END 26000 or 27500 respectively. The paired
Redux invocations use the identical file/card/end and `--backend redux
--redux /home/chris/MML1/bin/pcsx-redux/pcsx-redux`, steps 1 and 6 respectively,
timeouts 900 and 1800 seconds. All raw logs, passive reads, pictures and failed
input probes remain ignored under `build/pc/segroute31/`; no game bytes are
committed. Farm test: lane tip (orchestrator).

### Cardon underground key approach and writer audit (m7-segroute33-r1)

Segroute31's review approved its range without findings. This continuation starts
at `f84eb709231825e5ca3d8cbda973b7cf6886a66b`, with no master merge and no
additional card edits. The inherited `seg_forest_chapter2_card` is still a
forged survey entry; its missing license side effects still prevent a connected
story-route claim. The card recipe is in the battle-win file and P-S31 above.

| Step | Writer and required condition |
| --- | --- |
| Keys `0x52f`, `0x52e`, `0x530` | st0e `Stg_step_cardon_interaction_prompt`: contact word `fD4 != 0`, key selector `f0C` 1/2/3. The first absent `0x609`/`0x60a`/`0x60b` count flag is set; `func_8010C6B4` also derives the counts from key ownership. |
| Console interaction `0x608` (segroute33 review note) | Main `Stage_trigger_test`, case `0x50`: successful `Map_trigger_lookup` trigger lookup and `func_80051970(gate)`, nonzero low parameter byte, stage `0x0e`, and `0x1e` clear call `func_8001DA8C(0x608)`. A zero low parameter byte requests message 6 instead. For an ordinary player record the initial gate also requires byte `+0xbd == 0`. |
| Natural `0x43` | Console message 9, requested by `func_8010B9D0` after `0x608`, uses `Moji_cmd_9A_sce_flag_set`. With `0x1e` clear, it branches to message 2 if `0x609` or `0x43` is set; message 2 sets `0x43`. Otherwise its introduction sets `0x43` near its end. This script path is decoded from a private own-game PC snapshot; it has not been earned here. Messages 7/8 are radio hints, not flag writers. |
| Pickup `0x1e` | `func_8010B9D0`: state 1, nonnegative answer word, `0x60b` set, low answer byte 0; vertical scale reaches zero. |
| Door lock identifier 3 | `func_80100370`: unlock when `0x43` is set; `func_800519E4` rejects indexed lock `0x7e3` or global lock `0x7e0`. In area 0 this is door-table index 2, the central door to area 1; the southern index-3 door has identifier 7. |
| Scene `0x19` | `func_80100370`: controller state 3 and `0x1e` set. |
| Finish `0x528`, pending chapter 4 | `func_80100870`: `Fade_timer == 0`, finish substep `f05 == 2`; sets `0x528`, requests stage `0x0d`, and calls `Game_advance_pending_chapter`. |

**P-S33.1 — key 1 remains unearned.**
`config/pc_play_seg_cardon_key1_approach.press` preserves all 1576 underground
entry presses, then steers west with short jumps and a final 100-pass held
LEFT+CROSS. It contains 1743 presses, normalized SHA-256
`c3074ca4627d777839b31c099a1ae9d920c0bcf2a12f0a970212aecf7afd694b`.
Its release milestone `seg_cardon_key1_approach` checks the full-prefix endpoint
at pass 28650: stage 14 / area 0 / window 33, `(-4063,-385,2816)`, yaw 2048,
HP 3, mode/message 0, chapter `3/3`. It records a failed approach, with no key,
console, pickup, door transfer or scene-finish acceptance.

Every-pass PC observations from pass 27500 find a minimum y of -559 during the
short jumps. The final held jump peaks at pass 28514 at y=-558 and never moves
west of x=-4063. The loaded collision facts put the adjoining platform at
floor -769, 384 units above the corridor's -385 floor; its footprint is
x=-4609..-4095, z=2047..3585. Bounds alone do not establish traversability.
The endpoint passive read finds selector-1 key at `(-6905,-1169,2867)`, contact
word `fD4 == 0`, jump selector `+0x16b == 0`, flags `0x52e/0x52f/0x530`,
`0x609/0x60a/0x60b`, `0x43`, `0x1e`, `0x528` and `0x608` clear, and door
lock `0x7e3` set. These are passive observations, not release assertions.

A separate private southern waypoint attempt ends at x=-3179, z=2941 without
reaching its first waypoint z=3600. Neither attempted approach earns the
nonzero key-contact condition. Routing stops at this first unearned step;
other approaches and input-earned equipment remain open. No claim of universal
impossibility or a PC-only defect follows from these attempts. No later key,
console, pickup, door or chapter leg is fabricated. P-S19.2 remains parked.

The new file receives one same-card Redux replay, using the unchanged
`build/pc/segroute27/forest.mcd` (SHA-256
`a4dcb6f39e470fe0ff8a998df0ec2920d0ff7522f97ea01f3802c105938cc8d1`).
The inherited first divergence is segroute31's pass 6717 (z PC -1345 versus
Redux -1314); its cause is not re-investigated. Run bounds and this file's
comparison result are in `.team/m7-segroute33-r1-report.md`; the PC endpoint
above is not a shared Redux key-route acceptance. Full-PC logs, passive reads,
pictures and failed probes stay ignored under `build/pc/segroute33/`.
There are 172 unique release entries. Farm test: lane tip (orchestrator).

### Cardon healthier entry, console and alternate approach (m7-segroute34-r1)

**P-S34 — bounded PC survey; key 1 remains open.** Base is
`6b93419fef6eee45175d222976b60d6e16c5f5f9`, without a master merge.
The segroute33 review was APPROVE; its note naming the `0x608` writer is
included in P-S33 above as “segroute33 review note”. Door lock identifier 3
is area-0 door-table **index 2**, not the southern index-3 door (identifier 7).

The chosen loadout is the unchanged segroute27 forest card: Jump Springs
ownership `0x521` is clear, active jump byte `Player_work+0x16b` is zero,
and canteen ownership `0x524` is clear. Its SHA-256 is
`a4dcb6f39e470fe0ff8a998df0ec2920d0ff7522f97ea01f3802c105938cc8d1`.
It remains a forged survey seed with missing license side effects, rather
than a connected chapter-1-to-3 route. The three retained legs add no HP,
equipment or flag forge. They choose the ordinary console/central-door
approach into area 1, where a loaded ramp offers another approach to the
upper routes; the onward connection to key 1 is not established.

| Candidate way up | Loaded data / code evidence | Bounded result |
| --- | --- | --- |
| Direct area-0 ledge | Footprint x=-4609..-4095, z=2047..3585, floor -769 versus corridor -385: rise 384. Default jump in P-S33 rises about 174. | Ordinary direct jump failed. Bounds do not prove universal impossibility. |
| Stairs / ramps | Area 1 has a type-9 ramp at x=-2561..-2047, z=-4097..-3071: successive y ranges -385..-191 and -193..1. | A private input attempt climbs toward the -385 floor. Walking west at z about -3840 then falls into the floor -1 gap, so this is not a completed crossing. |
| Switch / raised collision | Area-1 class `0x1c` objects at (-2816,-360,-3096) and (-6680,-360,-4360); `func_80107C94` initializes collision nodes `0x31802/0x31702`, and the damage/animation path `func_80107DE0` → `func_801080AC` replaces them with `0x30802/0x30702`. | Shootable collision changes are candidates; the checked private shooting attempt leaves the first object at life 1. No successful activation or raised route is claimed. |
| Lift / conveyor | Loaded area 2 has conveyors and contact-driven collision changes (`func_80108448` / `Stg_player_contact`), with eastern floor 0, middle -385, west -769 and upper bridges -1153. | Neither a working lift nor a complete westward crossing is demonstrated. Static floor heights alone do not rule out the contact changes. |
| Alternate area / same key footprint | Area-0 upper doors at x=-9472 and -6912, y=-1152, connect to area 1 at y=-1153; the central x=-768 door connects at -385. Area 1 has three northern transfers to area 2. | Central door earned at HP 11; a private eastern area-2 entry also keeps HP 11. Returning through the western upper door to key 1 remains open. |
| Jump Springs | `Actor_action_jump` / `func_8003DC5C`: active `+0x16b & 1` changes initial vertical velocity from -448 (`-0x1c0`) to -800 (`-0x320`), 352 more upward magnitude; held-jump gravity is 48. | This is a velocity change, not a measured peak-height guarantee. The chosen card lacks it; no input-earned Spring Set or development is retained. |

Roll's development script has a Jump Springs grant (`0x521`) and consumes
Spring Set (`0x56c`) and the development request (`0x5ec`). That grant
fragment has no chapter condition; this does **not** establish all live
chapter-3 eligibility checks. The public [Mega Man Legends guide](https://mmhp.net/GameHints/MML1.html)
places Spring Set on a high Cardon ledge after a conveyor and describes Roll
making Jump Springs from it; it describes the Junk Shop's canteen. This is
supporting acquisition context, not evidence that this card earned either
item. No shop purchase of Jump Springs or input-earned chapter-3 acquisition
has been verified. Obtaining the part and reaching Roll remain open.

Two **disclosed release forges**, unused by the three retained legs, make the
private equipment diagnostics reproducible. Both start New Game, CPU timing,
`cd:9+400 START`, `cd:9+700 CROSS`, save at pass 8000 (end 8100), and check
pass 7999 stage 0/window 19/HP 80 before forging. Both use one file, stage 3,
entry 2, position `(6144,-1,24576,2136)`, chapter 2, flags `0x2c,0x52b`:

- `seg_cardon_springs_owned_card` additionally sets `0x521`, leaving the
  active equipment unchanged. Private tests equip it through the menu after
  the inherited route. A six-pass sample reaches y=-865 from floor -385
  (480 sampled rise) and mounts the -769 ledge, but not key 1. This is not
  an exact peak measurement or earned progression.
- `seg_cardon_springs_active_card` adds `equipment: jump-springs`, which sets
  ownership and the active bit. Reusing the old full prefix with it fails
  to reach the underground endpoint; equipment changes can invalidate input
  timing. There is no retained route consumer or Redux claim for either forge.

**Life and retained legs.** The last exterior guard dies at pass 25084.
Leaving the completed fight sooner avoids the inherited residual 8-HP hit
at pass 25234. The new underground entry therefore has HP **11**, versus
P-S33's 3. It still loses 69 of the starting 80 HP; this is a margin
improvement, not a clean battle or a heal. No energy refill/drop pickup is
claimed. All three files replay from the identical forest card:

| File (`config/pc_play_seg_cardon_*.press`) | Presses / end pass | PC endpoint `(x,y,z)`, yaw; stage/area/window; HP |
| --- | --- | --- |
| `healthy_entry` | 1627 / 26976 | (-3179,-418,2816), 2048; 14/0/33; 11 |
| `console_intro` | 1783 / 28560 | (687,-481,2816), 3088; 14/0/33; 11 |
| `area1_entry` | 1822 / 29178 | (-768,-385,1120), 0; 14/1/33; 11 |

All endpoints have game mode 3, mode/message 0, chapter/pending chapter
`3/3`, zero PC errors and zero midpass calls. Their release entries have the
same `seg_cardon_` suffixes and assert these endpoint fields and normalized
input hashes. The separate passive area-1 endpoint read finds `0x43` set,
`0x7e3` clear, and keys `0x52f/0x52e/0x530`, counts `0x609/0x60a/0x60b`,
`0x1e`, `0x528`, `0x608` clear. Scene flags are observations, not release
assertions. The corresponding normalized input SHA-256 values are:

- healthy: `c04654edaa99b9e4da2394aea63800b005d0dc7311ca86058b8f7c28240019c6`
- console: `f8b42d8be87ad8aefb7f92e5435139603838c5124fb0b9f74bf340bd3ddd66bf`
- area 1: `c7e52648f7e5dbfdddec024d7589a8397e86fe5169ff934da544ffd11eaf67d8`

**Writer order correction.** The natural introduction can set `0x43` before
any key: main `Stage_trigger_test` case `0x50` sets `0x608` from the console's
nonzero trigger parameter; `func_8010B9D0` requests message 9, whose
introduction sets `0x43`. The ordinary player reaches the trigger without
Jump Springs. This unlocks the central door (identifier 3). Thus the actual
retained order is console `0x608` → introduction `0x43` → central transfer;
it does not require earning the keys first. The unearned order thereafter
remains contact-driven keys 1/2/3 (`Stg_step_cardon_interaction_prompt`) and count 3 → console
answer/pickup `0x1e` (`func_8010B9D0`) → door controller state 3 / scene
`0x19` (`func_80100370`) → finish `0x528`, stage `0x0d`, pending chapter 4
(`func_80100870`). P-S33 lists the detailed conditions. None of those later
steps is claimed here. P-S19.2 remains parked.

Each retained file receives exactly one same-card Redux comparison, from
pass 1, sample step 6, CPU timing, requested end equal to the PC endpoint,
1800-second timeout. The inherited every-pass first difference is pass 6717,
z PC -1345 versus Redux -1314 (P-S31/P-S33); on this sample grid the first
difference is 6721, z PC -1472 versus Redux -1441, equal through sampled
6715. Redux diverges during the inherited route/battle and returns to stage
0; no shared console, door, key or PS1 route acceptance follows. Per-file
end bounds and comparison counts are in the task report. No PC stop or
wrong behavior was isolated, and no game C or PC runtime code was changed.

There are **177 unique release entries**, adding three endpoint legs and
two explicitly forged diagnostic cards. Full PC replays, one Redux log per
new file, passive reads and failed input attempts remain ignored under
`build/pc/segroute34/`; no game data is committed. Farm test: lane tip
(orchestrator).


### Cardon upper-route survey and area-2 entry (m7-segroute36-r1)

**P-S36 — bounded result: upper return and keys remain open.** Base is
`2ca5c31bd7ba8942b975388b4e2fab84ecfc9950`, without a master merge.
**segroute34 review note:** its APPROVE review requested stronger press-file
headers. The three P-S34 headers now name their recording revision, exact
prefix relationship and full card recipe directly. Their normalized inputs
and endpoint claims are unchanged.

**Loaded upper path, before routing.** Area-1 western door index 0
`(-9472,-1152,1280)` → area 0 `(-9472,-1153,1664)` → upper floor -1153
south to z=5120 → east to x=-6912 → north to key 1
`(-6905,-1169,2867)`, support floor -1153. Western door index 1 at
`(-6912,-1152,1280)` instead returns directly to
`(-6912,-1153,1664)` on the key's upper route. These are loaded door and
collision connections, **not an earned traversal**. The floor -769 in the
brief is an intermediate area-0 ledge (x=-4609..-4095, z=2047..3585),
not the loaded selector-1 key object's support floor. Reaching either
western area-1 door from the central entry remains the missing connection.

The unchanged seed is `build/pc/segroute27/forest.mcd`, SHA-256
`a4dcb6f39e470fe0ff8a998df0ec2920d0ff7522f97ea01f3802c105938cc8d1`.
Its complete fresh-game/forge recipe is in the new press header and P-S34:
one-file stage 3/entry 2, `(6144,-1,24576,2136)`, chapter 2,
flags `0x2c,0x52b`, initial HP 80. Missing license side effects still make
this a forged survey seed. No additional pose, HP, chapter, equipment or
flag forge is used. Jump Springs ownership `0x521`, active jump byte
`Player_work+0x16b`, and canteen `0x524` remain clear. No input-earned
Spring Set `0x56c` or Jump Springs is claimed.

**Attempts from the HP-11 area-1 entry.** Inputs climb the type-9 ramp at
x=-2561..-2047, z=-4097..-3071: pass 29640 reaches
`(-2311,-385,-4351)`, HP 11. Westward walking drops into the floor -1 gap;
a subsequent attempt dies. A held-jump attempt launched before the edge
samples y=-553 from floor -385 (168 sampled rise, not an exact peak),
then drops into the gap and stops at x=-4063 on floor -1, HP 11.
This does not mount the middle floor -385 or establish a western crossing.
A north-side switch shooting attempt also dies; no activation is claimed.

The first switch's loaded `0x31802` collision at cell (-2816,-3328)
contains a floor -385 tile plus a thin wall, x=-129..129,
z=207..257 relative to the cell. Replacement `0x30802` removes that wall;
it does not supply evidence of a bridge across the westward floor gap.
The second switch similarly replaces `0x31702` with `0x30702`.

**Retained eastern detour.** `config/pc_play_seg_cardon_area2_entry.press`
extends all 1822 inputs of `area1_entry` unchanged, then takes the eastern
north door (x=-768) to area 2. Its 1861 presses replay to pass **29706**:
stage/area/window **14/2/33**, `(-768,-1,-6560)`, yaw 0, HP **11**,
game mode 3, mode/message 0, chapter/pending chapter **3/3**, errors and
midpass calls zero. Normalized input SHA-256:
`aed32ea08a73f4dadfec9e0a21129bd25e874c2e3357c8695e00ff53af47cc3f`.
`seg_cardon_area2_entry` adds those endpoint assertions and input hash;
the manifest now contains **178 unique entries**. No key or scene flag is
asserted by this milestone.

The area-2 westward probe encounters the first ramp's eastern wall at
x=-2081..-2047, z=-9217..-8703, y=-2049..513; player x stops at -2015.
A separate attempt around the south edge dies. The contact records are
kind `0x17`, selector 4 in the 0x50-byte pool `Pool_classE0_records`, at
`(-2056,-576,-8960)` and `(-5640,-960,-8960)`, both yaw 0.
They must not be confused with the floating kind-`0x1b` object at
`(134,-74,-8964)`. A passive read of the westward probe finds both contact
states still zero. `Stg_player_contact` requires distance <900 and the
bearing window yaw+0x400 ±0x100 before installing `0x60302/0x60402`;
with yaw 0 that window faces west (`Bearing_between_vec`). No successful contact
change, input-earned Springs, or complete conveyor crossing is demonstrated.
The natural message/energy sequence in this failed probe briefly increases
HP 11→19, then damage reduces it; this heal is not in the retained entry.

The P-S34 writer order remains: console `0x608` → introduction `0x43`
(already earned) → contact keys `0x52f/0x52e/0x530` and counts
`0x609/0x60a/0x60b` → console answer/pickup `0x1e` → door state 3,
scene `0x19` → finish `0x528`, stage `0x0d`, pending chapter 4.
**All three keys, pickup, scene and chapter-4 finish remain unearned.**
P-S19.2 stays parked. No PC stop or wrong behavior was isolated; no game C,
PC runtime, or tool implementation changed. Private probes, passive reads,
cards and logs remain ignored under `build/pc/segroute36/`.

The one same-card Redux comparison for the new file is recorded in the task
report. It inherits P-S34's divergence (every-pass first difference 6717;
step-6 first difference 6721), so the PC endpoint is not PS1 route acceptance.
Farm test: lane tip (orchestrator).


### P-S39: Cardon health detour and Spring Set source (m7-segroute39-r1)

**Bounded result:** the eastern area-2 leg now retains HP **19**, but the
western upper doors and all three keys remain unearned. The attempted
connections below failed; they do not prove that no walkable link exists.
P-S19.2 remains parked. No PC stop or wrong behavior was isolated.

**segroute36 review note:** the previous review was APPROVE with one
non-blocking note: three old press headers changed in the docs commit rather
than the tools/config commit. The orchestrator requested that fold, their
normalized inputs were unchanged, and the review requires no action.
This task's new press file, manifest entry and test id precede this docs commit.

**Retained leg.** `config/pc_play_seg_cardon_area2_health.press` extends all
1861 inputs of `area2_entry` unchanged, to 1901 presses. It uses the same
CPU-timed forged forest survey card described in the header and P-S36:
fresh New Game, START at cd:9+400, CROSS at +700, save pass 8000/end 8100;
stage 3, entry 2, position (6144,-1,24576), yaw 2136, chapter 2, flags
0x2c/0x52b. Card SHA-256:
`a4dcb6f39e470fe0ff8a998df0ec2920d0ff7522f97ea01f3802c105938cc8d1`.
No additional item, equipment or flag forge is applied. This seed misses
license side effects and remains a survey, not a connected story route.

| Pass | Input-earned state |
| --- | --- |
| 29706 | inherited eastern area-2 entry, HP 11 |
| 29808 | message/energy sequence raises HP to 19 |
| 29934 | message closed |
| 30036 | stage/area/window 14/2/33; (-33,-1,-8398), yaw -1280; HP 19; game mode 3, mode/message 0; chapter/pending 3/3; errors/midpass calls 0/0 |

Normalized input SHA-256:
`bd51508428ae15474453fb49f6b8f2d8d4dd893294518ead6fc3b8fc903f74c6`.
`seg_cardon_area2_health` asserts that endpoint; the manifest has **179**
unique entries. An every-pass PC replay reaches pass 30036. Passive reads
there find Spring Set 0x56c, known flag 0x5ec, Jump Springs 0x521, chest
0x445, keys 0x52e/0x52f/0x530, pickup 0x1e and finish 0x528 all clear.
The heal does not establish a key, conveyor activation or equipment grant.

**Connection attempts.** The loaded area-1 western south doors at x=-9472
and -6912, z=1280, support 1153, return to area 0 at y=-1153, z=1664.
The upper area-0 floor leads to key 1 at (-6905,-1169,2867), support 1153.
The floor -769 in the task is the intermediate ledge, not this key's support
(P-S36). Neither western door has been reached from the central/eastern entry.

Private probes retain these failures under `build/pc/segroute39/`:

| Attempt | Result |
| --- | --- |
| area-1 southern crossing, toward x=-5400 then west | dies at pass 29532, (-5062,-45,-2081), HP 0 |
| area-1 northern floor approach | pass 32000, (-479,-1,-3903), HP 11; no western crossing |
| area-2 south of the conveyor, after the retained heal | dies at pass 30198, (-2015,-23,-8082), HP 0; x stops against the eastern wall |
| shooting the first area-1 switch from the ramp | dies at pass 29748, (-2544,-464,-4148), HP 0; no activation claimed |

The already mapped switch removes a local thin wall; that fact does not
establish a bridge. The two area-2 kind-0x17 contacts still require an
approach from their western bearing window (P-S36). The health gain alone
did not make the attempted southern crossing survive.

**Spring Set source.** The area's upper chest is an initial source, rather
than Roll's development grant or a shop purchase. The st0e area-1 spawn at
0x8010fa48 is class 0x20, kind 0x35, position **(-8304,-1153,-3840)**,
with chest flag **0x445**, item mode 2 and item **0x6c**. This is on the
still-unreached western upper floor. A bounded census of 39 chest records
in st00..st1e finds this as the sole Spring Set chest in those records;
it is not a proof about every scripted item source.

Reproduce this census against the byte-identical local overlays (only
coordinates and identifiers are printed):

```sh
.venv/bin/python - <<'PYTHON'
from pathlib import Path
import sys
sys.path.insert(0, 'tools/pc')
from stage_spawns import Overlay
count = 0
for stage in range(31):
    ov = Overlay.load(Path('.'), stage)
    for area, ptr in enumerate(ov.table(ov.spawn_table)):
        while ov.inside(ptr, 20):
            rec = ov.word(ptr, '<bBBBHBBIhhhh')
            if rec[0] < 0:
                break
            if rec[1:3] == (0x20, 0x35):
                count += 1
                if (rec[7] >> 8) & 0xffff == 0x6c02:
                    print(stage, area, hex(ptr), rec[8:11],
                          hex(0x400 + (rec[7] & 255)))
            ptr += 20
print('chest records:', count)
PYTHON
```

`func_80101D20` (`src/ovl/st0e/ruins_actors.c`) creates the unopened chest
without a chapter test. Its chest state 7 (`func_8010148C`) calls
`func_8005C150(2,0,item,0)` and sets chest flag+0x400. The item message's
`func_80057A24` sets item|0x500: item 0x6c becomes inventory **0x56c**;
`func_8001DA8C` also sets dependent known flag **0x5ec**. This supplies a
code path for chapter-3 acquisition if the upper floor is reached; the
current chain has not opened this chest.

The shop builder `Moji_cmd_B8_answer_list_build`
(`src/main/collide_moji_hud.c`) requires the known bit and no ownership for
this item's buy row. Spring Set's row is index 0x4c (item 0x6c), using
0x5ec/0x56c; both are clear in this chain. The special buy exceptions for
rows 3 and 5 do not include it. The shop therefore does not establish an
initial source for this card. Roll's SUPPORT/SUPPORT2 entry 0x33 clears
0x5ec and 0x56c and grants Jump Springs 0x521; it consumes Spring Set,
so it cannot supply the missing initial item. Its live menu/eligibility
route remains unverified. See the derived command offsets in
[the equipment survey](../pc-ahead.md).
No forged Springs are used in the retained leg.

Keys 1–3, pickup 0x1e, door/scene 0x19, finish 0x528 and pending chapter 4
remain open. The one same-card Redux comparison and all check results are
in `.team/m7-segroute39-r1-report.md`; a PC endpoint is not PS1 route
acceptance. No game C, PC runtime or tool implementation changed. Private
cards, RAM reads and logs remain ignored. Farm test: lane tip, orchestrator.

### P-S40: Cardon way-up census, ramp and first shoot switch (m7-segroute40-r1)

**Bounded result:** inputs retain HP **19**, reach the area-1 ramp's upper
landing and activate the first shoot switch. No input-earned connection to
floor **-1153** is established. Spring Set, Jump Springs development and
keys 1–3 remain open. The census identifies the area-2 north stair chain
as a geometric height connection, but neither its approach from this card
nor its continuation to the chest is verified. This is not an impossibility
claim. P-S19.2 stays parked; no PC stop or wrong behavior was isolated.

**Review fixes first.** Commit `bdf57c5f1` moves P-S39's Spring Set paragraph
out of the forged Jump Springs recipe in `pc-ahead.md`, into its own
heading, and restores the equipment-recipe anchor in P-S10 above. That
review-fix commit is this task's BASE. The two new press/config commits
precede these docs. No game C, PC runtime or tool implementation changed.

#### Way-up census: actors, mechanisms and enable conditions

Positions are derived world coordinates `(x,y,z)`, with negative Y upward.
A **spawn position is not proof that an actor allocated or ran**. The rows
cover all movement/puzzle candidates in the three initial spawn lists,
the watch-list additions, collision-created door panels and collision
shape families. Ordinary enemy movement, texture scrolling, spinning
switches and shrinking door panels are distinguished from player carry.
The first spawn byte is an in-use marker, not an enable flag.

| Area | Class/kind/selector; position or complete group | Serving floor / operation | Enable condition and connection evidence |
| --- | --- | --- | --- |
| 0 | E0/17/0 lift, (-3179,-1280,2816) | Arrival travels to -385; the only identified actor that carries player Y | `func_80109DB0` family; arrival starts at -1280, `A5D8`/`A798` move/carry, interaction checks bound player/facing and answer; `AA3C` requests surface st0c area 0, (3052,-1,5117). This is not a demonstrated transfer to the western -1153 floor. |
| 0 | E0/17/6 pillars, x=-9472, y=-1153, z=2924/3948/4972; parameter 0/1/2 | Already on upper floor; hit pillars collapse their scale, rather than lift a rider | `B4CC` family sets 0x605/0x606/0x604 respectively; 128-tick reset restores flag/scale. No player carry. |
| 0 | E0/08/0 indicators at each of those three positions | Upper puzzle indicators | `BC64`/`BCDC` family follows the corresponding pillar flag. No height connection. |
| 0 | E0/08/1 (-8408,-1153,5373), /2 (-8448,-1153,5376), /3 (-8468,-1153,5373) | Upper puzzle pieces | `BFB4`/`C1C0`: tests 0x604/0x606/0x605; selector 2 requires all three and changes the tile at (-8448,-3201,5376), 0x71202 -> 0x70202; restored when any clears. It does not supply access to that floor. |
| 1 | 60/1c/3 shoot switch (-2816,-360,-3096), yaw 0 | Local obstruction on -385 platform | `07BB4` family; damage/bearing test, HP 1, then `080AC` spins it down to selector 8; tile (-2816,-385,-3328) 0x31802 -> 0x30802. **Activated by the new second leg.** No bridge or vertical carry. |
| 1 | 60/1c/3 shoot switch (-6680,-360,-4360), yaw 1024 | Second local obstruction on -385 platform | Same family; tile (-6912,-385,-4352) 0x31702 -> 0x30702. Not activated in this chain. |
| 2 | E0/17/1, fifteen blocks, all y=-384: (-8448,-7424), (-8448,-8448), (-8960,-8448), (-9472,-8960), (-9472,-9984), (-9984,-9984), (-10496,-9984), (-10496,-10496), (-10496,-11008), (-9984,-11008), (-9472,-11008), (-8960,-11520), (-8960,-12544), (-8448,-11008), (-8448,-10496); pairs are (x,z) | Destructible blocks over the western -769 serving floor | `AC74`/`ACB0`/`ADA4`/`AE2C`: hit response and 30-tick destruction; block at (-9472,-8960) has parameter 1 and sets 0x60c. These are not moving platforms and do not carry the player. |
| 2 | E0/17/4 contacts (-2056,-576,-8960), (-5640,-960,-8960), parameter 0/1 | East and west conveyor-end barriers, beside -385 and -769 floors | `B1A8`/`B21C`/`B468`: contact within 900, western bearing window yaw+0x400 +/-0x100; collision 0x61302/0x61402 -> 0x60302/0x60402 at (-2304,-299,-8960)/(-5888,-683,-8960), then rotation to 0xc00. No player carry; neither activation earned here. |
| 2 | C0/0e/0 (-9452,-1153,-6707) | Texture scroll | `E3CC`/`E408`/`E424`, not an elevator at that apparent upper-floor position. |
| 2 | 60/1b/0 (134,-74,-8964), yaw 1024 | Rotating damage emitter beside lowest conveyor | `077E8`/`078A8`/`079BC`: flag 0x60f controls rotation/damage at three heights; no ordinary shoot-down HP handler identified. Not a lift. |
| 0–2 | E0/2f/ff door builders, initial positions (-8468,-1153,5373), (-5108,-385,-319), (0,0,0) respectively | Creates two panels per matching collision cell; cells listed below | `CE08`/`D448`; interaction 0x7b1, scale/shrink over 16 frames, swap collision head, reverse on close (`D118`..`D41C`). Panel position is retained; no vertical carry. |
| 0–2 | C0/21 watch controller; E0/2c key manager; C0/13 area zones | Allocation/flag management, not transport | `ED68` creates the watch controller. `09094` and stage-14 `D_80110544` watch lists add no E0/17 or extra 60/1c switch: area 0 none; area 1 two 20/37 plus three 60/1e; area 2 twelve 60/1a. These are model/hostile actors. `C6B4` counts key flags 0x52e/0x52f/0x530 into 0x609/0x60a/0x60b. No new height connection identified. |

Collision-created door **cell centers** (not panel centers; each creates
opposed panels with a turn-dependent offset) complete the door census:

| Area | Cells `(x,y,z)` | Serving floors / enable |
| --- | --- | --- |
| 0 | x=-9472/-6912, y=-1152, z=768/1792 (four); x=-768, y=-384, z=768/1792 (two); (-5376,-768,4864) | Upper -1153, central -385 and intermediate -769 doors; cell keys 0x50002/0x51002, 0x50102/0x51102, 0x50202/0x51202, 0x50302/0x51302 or turned 0x50303/0x51303; CIRCLE/facing and 0x7b1, no height travel. |
| 1 | x=-9472/y=-1152, x=-4864/y=-384, x=-768/y=0, each z=-6912/-5888 (six); x=-9472/-6912, y=-1152, z=1280/2304 (four); x=-768, y=-384, z=1280/2304 (two) | Northern doors serve -1153/-385/-1; southern doors -1153/-385. Same panel rules. |
| 2 | x=-9472/y=-1152, x=-4864/y=-384, x=-768/y=0, each z=-6400/-5376 (six) | Return doors at -1153/-385/-1; same panel rules. |

#### Collision stairs and climbable-step candidates

`func_8004920C`, `Map_part_slope_height` and their footprint tests define these
shapes. A type-1 solid top and a type-3 floor can be a support; type 15
is a ceiling. Types 8–11 are axis ramps; type 14 is a quadrant shape.
Types 0x21/0x31/0x41/0x51 trim a flat-topped solid's horizontal footprint;
they are not extra axis stairs. The part's raw height pair and bounding
rectangle alone are not evaluated sloping floor heights or a route.
All intervals below are raw inclusive bounds (adjacent records overlap).

| Area | Kind and position `(x range; z range)` | Floors / enable and measured reach |
| --- | --- | --- |
| 0 | Main support -385; intermediate western solid step x=-4609..-4095, z=2047..3585; intermediate floor x=-5633..-5119, z=4607..5121 | Intermediate top -769, western upper support -1153. Static 384-unit changes, no flag enable; neither change traversed here. |
| 0 | Console ordinary step panels x=255..1793, z=1791..3841 (union, not a filled rectangle), top -481; small panels x=719..1313, z=2767..2865, top -545, and x=767..801, z=2783..2849, top -593 | Local steps above -385, no flag enable; these bounds do not connect to the western intermediate ledge. |
| 0 | Type 11: x=63..257, z=2687..2945, heights -481..-383; type 0x10b: x=719..769, z=2783..2849, -593..-543 | Two console ramps; no scene flag enable. |
| 0 | Type 14: x=1263..1297, z=2799..2833, -561..-543; type 8: x=1247..1313, z=2719..2769, -545..-383; type 9: same x, z=2863..2913, -545..-383 | Remaining three console slope pieces; no scene flag enable. |
| 1 | Two type-9 ramps, x=-2561..-2047: z=-4097..-3583, -385..-191; z=-3585..-3071, -193..1 | **Input-earned -1 -> -385** by the retained healthy ramp leg. The local solid at -185 is part of this assembly, not another upper-floor route. No flag enable. |
| 1 | Remaining static supports at -1, -385 and western -1153; shoot-switch thin walls top -861 at x=-2945..-2687/z=-3121..-3071 and x=-6705..-6655/z=-4481..-4223 | No other axis or quadrant ramp in the loaded area. Switches remove the two thin walls, not the height gaps between supports. Flat map cells must be included when inspecting the floor graph. |
| 2 | Type 10, x=-2561..-2047, z=-9217..-8703, -385..-191; base top -193; eastern narrow wall x=-2081..-2047 over the same z, top -2049 | Eastern conveyor step candidate between -1 and -385; contact 0 barrier described above. An eastern approach stops at x=-2015, rather than climbing it. |
| 2 | Type 10, x=-6145..-5631, z=-9217..-8703, -769..-575; base top -577 | Western conveyor step candidate between -385 and -769; contact 1 barrier described above. Not reached. |
| 2 | Four type-10 north stairs, all z=-13313..-12799: x=-5633..-5119, -577..-383; x=-6145..-5631, -769..-575; x=-6657..-6143, -961..-767; x=-7169..-6655, -1153..-959 | Static 192-unit increments geometrically spanning **-385 -> -1153**. No switch enable seen in these ramp records. Access from the present eastern -1 floor and connection onward to the upper return door remain unverified. |
| 2 | North cap x=-7681..-7167, z=-13441..-12671, top -1025; overlapping x=-7681..-7295 support top -1153 | Static cap/step candidate after the stair chain; raw overlap is not proof of walkable continuation. |
| 2 | Nineteen conveyor strips, all z=-9217..-8703: west nine x=-10753..-6143 at -769; middle six x=-5633..-2559 at -385; east four x=-2049..1 at -1 | Type 0x1001; generic trigger 0x10 in `Stage_trigger_test`, when 0x60f and grounded, adds horizontal X motion only. No height lift; no earned 0x60f activation claimed. |
| 0–2 | Generic ledge step (`Actor_try_ledge_step`) at collision edges, not a dedicated ladder actor | Requires falling velocity, airborne byte, wall within 64 and equal corner probes finding floor 104..152 above current feet. Default jump starts -448; Spring bit changes it to -800. The retained default jump samples peak at 173 above its start; this is a sample, not an exhaustive reach bound. |

No dedicated ladder was identified in these spawn/watch/collision
families. High boundary-wall tops (-1537 through -3201), ceilings and
message/energy triggers 0x6001 are not asserted climbable. The census
therefore **does not identify an earned way from the present floor to
-1153**. The north stairs are the height candidate to pursue from their
-385 entrance; the arrival lift is the only vertical carrier found.
Neither conclusion proves that every possible input route is closed.

The private collision scan deduplicates `(box, parts)` and finds
180/329/303 boxes in areas 0/1/2. Its part counts, by full encoded type,
are a coverage check rather than an actor or traversal count:

| Area | Full type: count |
| --- | --- |
| 0 | 1:120, 3:17, 0x301:6, 15:26, 0x51:2, 11:1, 0x31:2, 0x5001:1, 0x10b:1, 14:1, 8:1, 9:1, 0x201:1 |
| 1 | 1:194, 3:52, 0x301:12, 15:47, 0x51:3, 0x6001:2, 0x21:7, 0x31:5, 0x41:5, 9:2 |
| 2 | 1:159, 15:50, 3:58, 10:6, 0x6001:2, 0x1001:19, 0x5001:3, 0x301:6 |

Reproduce the initial-object census using the byte-identical st0e overlay;
this prints derived identifiers and positions, not game bytes:

```sh
.venv/bin/python - <<'PYTHON'
from pathlib import Path
import sys
sys.path.insert(0, 'tools/pc')
from stage_spawns import Overlay
ov = Overlay.load(Path('.'), 14)
for area, ptr in enumerate(ov.table(ov.spawn_table)[:3]):
    while ov.inside(ptr, 20):
        row = ov.word(ptr, '<bBBBHBBIhhhh')
        if row[0] < 0:
            break
        print(area, 'class/kind/selector', row[1:4], 'pos', row[8:11],
              'parameter', hex(row[7]), 'byte5', row[4] >> 8)
        ptr += 20
PYTHON
# Private snapshots only; never add them or the JSON to git.
.venv/bin/python tools/pc/stage_collision.py build/pc/segroute34/ram.bin \
  build/pc/segroute34/scratch.bin --rect 0x80164004
.venv/bin/python tools/pc/stage_collision.py build/pc/segroute34/area1-facts/ram.bin \
  build/pc/segroute34/area1-facts/scratch.bin --rect 0x8016400c
.venv/bin/python tools/pc/stage_collision.py build/pc/segroute34/area2-facts/ram.bin \
  build/pc/segroute34/area2-facts/scratch.bin --rect 0x80164014
```

Flat map cells are omitted by `stage_collision.py`. Include them separately:
rectangle `<4BI>` has origin `(mx*512-32768,mz*512-32768)`, width/height and
map pointer; each signed nonpositive tile's floor is
`~((tile & 0x1f00) >> 1)`, **including the complement's one-unit offset**.
Private `build/pc/segroute40/floor-grid.txt` includes these cells; its
positive-cell center samples still do not evaluate ramps or prove edges.
Watch additions come from `func_80109094`'s stage-14 watch-list table,
not just from the initial spawn list. Door panels come from `D_801109D4`
and the `D448` builder's collision-key matching, not extra initial actors.

#### Two retained legs and failed approaches

Both new files use the **same forged forest survey card and recipe in
P-S39**, SHA-256
`a4dcb6f39e470fe0ff8a998df0ec2920d0ff7522f97ea01f3802c105938cc8d1`;
no extra item, equipment, position or flag forge is applied. This card
misses license side effects. It is not a connected story-route acceptance.

| Press file / milestone | Prefix preserved | Every-pass PC endpoint (CPU CD timing) |
| --- | --- | --- |
| `pc_play_seg_cardon_healthy_ramp.press` / `seg_cardon_healthy_ramp` | All 1901 inputs of `area2_health`; 2041 total | Pass 30936; 14/1/33, (-2311,-385,-4340), yaw 2048, HP 19, game mode 3, mode/message 0, chapter/pending 3/3, errors/midpass 0/0; rand calls 224114. |
| `pc_play_seg_cardon_switch1.press` / `seg_cardon_switch1` | All 2041 ramp inputs; 2073 total | Pass 31146; 14/1/33, (-2856,-385,-3334), yaw 1465, HP 19, game mode 3, mode/message 0, chapter/pending 3/3, errors/midpass 0/0; rand calls 224577. |

The first leg returns through the eastern door from area 2, approaches
around the eastern lower floor and follows the two-part area-1 ramp.
The second jumps west onto the switch platform, walks north, turns and
shoots. At pass 31146 a passive PC read finds the first switch at selector
8, life -23, and cell 198 at `0x8015c000 + 198*12` with collision head
0x30802 (previously 0x31802). The other switch remains selector 3/life 1.
This proves the local activation; the release entry asserts the endpoint,
not the private tile read. It does not establish a bridge or upper floor.

Normalized hashes (as in the manifest):

- ramp: `956b706a752116388f1073be1366dadb9fa912812f5c89efa27c4966fe199796`
- switch: `4377c5a69e1c65bf6752d935aa131975abbb18097326d201516740f14cddecef`

Passive endpoint reads leave Spring Set 0x56c, known flag 0x5ec, chest
0x445, Jump Springs 0x521, keys 0x52e/0x52f/0x530, pickup 0x1e and finish
0x528 clear. Active jump-equipment byte +0x16b remains 0. No development
or key acquisition is claimed; the P-S39 chest/item chain remains the
known source if its upper floor is reached.

| Private input attempt | Observed result; no impossibility or PC-bug claim |
| --- | --- |
| Area-2 eastern conveyor approach after HP detour | Dies at pass 30210, (-2015,-71,-8760), HP 0; default held-jump variant dies 30216, (-2015,-58,-8215). Eastern wall not crossed. |
| Area-1 middle-door approach from the healthy ramp, via northern edge then west | Dies 31068, (-4031,-23,-4976), HP 0; no middle-floor arrival. |
| First switch from the ramp without the retained jump/platform approach | Dies 31206, (-2375,-464,-4096), HP 0. The retained platform approach replaces this failed shooting position. |
| Area-2 north-stair approach via x=-1100 | Reaches z=-10719 on -1 floor, stops at the wall; dies 30204, (-1152,-58,-10700). Stairs not reached. |
| Area-2 eastern-edge north approach | Same northern stop; dies 30438, (-139,-103,-10559), HP 0. Stairs not reached. |
| Earlier input during area-0 arrival lift | From pass 26798, west/CROSS inputs leave X/Z fixed through 26906 while Y travels -1297 -> -433; walking begins near the lower landing. Ends 27400 at (-2593,-385,3297), HP 11; intermediate ledge not reached. This discarded branch does not replace the retained HP-19 legs. |

Discarded temporary waypoint calls with wrong `to`/`kind` keys raised
harness KeyError before useful input; they are not route failures or game
bugs. Walker oscillation or a failed approach is likewise not evidence
that another input sequence cannot work. Private scripts, cards, snapshots
and logs remain ignored under `build/pc/segroute40/` or `/tmp`.

The manifest now has **181** entries. Replay each new file with
`tools/pc/jev_play.py replay config/FILE.press --backend pc --card1
build/pc/segroute27/forest.mcd --cd-timing cpu --end-pass END --from-pass 1
--step 1 --timeout 900 --out PRIVATE_DIR`. The one-per-file same-card Redux
comparisons and final check results are recorded in
`.team/m7-segroute40-r1-report.md`; neither PC endpoint is PS1 acceptance.
Both P-S40 Redux comparisons timed out after 900 seconds at a paused CPU
exception in stage 0; the first difference was pass 6717 in the shared
prefix (PC z=-1345, Redux z=-1314). Neither new leg has PS1 acceptance.
Keys, chest, development, finish 0x528 and pending chapter 4 remain open.
Farm test: lane tip, orchestrator.

### P-S42: Cardon north stairs, upper chest and key route (m7-segroute42-r1)

Inputs now earn the north-stair ascent, Spring Set chest and key 1
from the same P-S39/P-S40 survey card. This remains a forged
survey seed with missing license side effects, not a connected chapter
2-to-4 story route. No extra forge or equipment grant is used.

#### Shoot switches: complete areas 0–2 census

The initial spawn lists and watch additions have exactly two 60/1c
shoot-switch records, both in area 1. The following table separates those
from the other hit/contact mechanisms, so an area-0 pillar flag cannot be
mistaken for a stair-enable flag. Positions are `(x,y,z)`; negative Y is up.

| Area / record | Handler and trigger | Change and opening |
| --- | --- | --- |
| 0: no 60/1c shoot switch | Initial and watch lists contain none | No shoot-switch stair state |
| 1: 60/1c/3 at (-2816,-360,-3096), yaw 0 | `func_80107BB4` -> selector dispatcher `07C58`; init `07C94` gives HP 1; `07DE0` accepts marker damage only from the bearing window, then `080AC` finishes the spin | Selector 3 -> 8, marker disabled; tile (-2816,-385,-3328) 0x31802 -> 0x30802 removes the local thin barrier. No scene flag is set. Active at the middle-gap and north-stairs endpoints. |
| 1: 60/1c/3 at (-6680,-360,-4360), yaw 1024 | Same handler and damage sequence; nonzero f56 selects the other tile | Tile (-6912,-385,-4352) 0x31702 -> 0x30702 removes the second local thin barrier. No scene flag is set. Still selector 3, HP 1 at the retained stair endpoint. |
| 2: no 60/1c shoot switch | Initial and watch lists contain none | No shoot-switch stair state |
| 0: three hit pillars E0/17/6, x=-9472, y=-1153, z=2924/3948/4972 | `09D74` -> `B4CC` family; hit `B5D8`/`B6D0`, reset `B7A0` | Sets 0x605/0x606/0x604 respectively; 128-tick reset clears them. All three flags change upper puzzle tile 0x71202 -> 0x70202 at (-8448,-3201,5376), via `BC64`/`BCDC`/`BFB4`/`C1C0`. These are already on the upper floor, not a north-stair prerequisite. |
| 2: two E0/17/4 conveyor contacts at (-2056,-576,-8960), (-5640,-960,-8960) | `B1A8`/`B21C` uses `Stg_player_contact`: distance <900 and western bearing window, not shot damage; `B468` rotates | Local barriers 0x61302/0x61402 -> 0x60302/0x60402. No stair-enable flag or vertical carry. |

The four north ramps are static type-10 collision parts, with no switch
or scene-flag enable. The input route proves the first-switch-active,
second-switch-unshot state walks from -385 through -577/-769/-961 to
**-1153**. The first switch only opens its local area-1 barrier; the
second switch is not required by this demonstrated stair ascent.
Both shoot switches reinitialize to selector 3 / HP 1 when area 1
reloads on the upper return; their selector states are local, not saved flags.
P-S40's collision and spawn census commands reproduce the static facts.

#### Retained legs

| Press file / release milestone | Inputs / endpoint |
| --- | --- |
| `pc_play_seg_cardon_middle_gap.press` / `seg_cardon_middle_gap` | All 2073 switch1 inputs; 2106 total. Pass 31282: stage/area/window 14/1/33, (-4158,-385,-4732), yaw 1024, HP 19, game mode 3, mode/message 0, chapter/pending 3/3, errors/midpass 0/0, rand calls 224853. |
| `pc_play_seg_cardon_north_stairs.press` / `seg_cardon_north_stairs` | All 2106 middle-gap inputs; 2256 total. Pass 32500: 14/2/33, (-8096,-1153,-13102), yaw 0, HP 19, game mode 3, mode/message 0, chapter/pending 3/3, errors/midpass 0/0, rand calls 225376. |
| `pc_play_seg_cardon_spring_set.press` / `seg_cardon_spring_set` | All 2256 north-stairs inputs; 2490 total. Pass 34504: 14/1/33, (-8468,-1153,-3828), yaw 2968, HP 19, game mode 3, mode/message 0, chapter/pending 3/3, errors/midpass 0/0, rand calls 227522. |
| `pc_play_seg_cardon_key1.press` / `seg_cardon_key1` | All 2490 Spring Set inputs; 2641 total. Pass 35963: 14/0/33, (-6888,-1153,2175), yaw 2048, HP 19, game mode 3, mode/message 0, chapter/pending 3/3, errors/midpass 0/0, rand calls 307717; key-manager flag 0x609 set. |

The middle leg aligns west before holding CROSS across the gap from the
first switch platform. Earlier unaligned jumps landed on the lower -1
floor; alignment makes a material difference, so those failures are not
an impossibility claim. The next leg crosses the middle door at
(-4864,-384,-5888), confirms area 2 after the transfer, follows the middle
-385 corridor north, and walks west along the stairs at z approximately
-13102. The north cap overlap does not prevent the demonstrated passage.

At the stair endpoint passive PC reads leave Spring Set 0x56c, known bit
0x5ec, chest 0x445, Jump Springs 0x521, keys 0x52e/0x52f/0x530, pickup
0x1e and finish 0x528 clear. The first switch remains selector 8 and the
second selector 3. The next step is the raised western return path to
the area-1 chest, completed by the next leg. No PC stop or wrong behavior was isolated; no game C,
PC runtime or tool implementation changed.

The chest leg crosses the seven separated -1153 supports on the area-2
western return. The first two jumps run south from the north edges;
the third turns toward (-8448,-9984), then the route zigzags through
(-9472,-9472), (-9472,-8448), (-8448,-7936) and the south row near
z=-6900. Standing diagonal jumps sometimes hit the destination edge
before a second jump reaches its top; the retained inputs include this
recovery rather than assuming the first contact was a landing.
The upper door at (-9472,-1152,-6400) returns to area 1 at -1153.

The chest is record 20/35 at (-8304,-1153,-3840), parameter 0x6c0245,
facing west (yaw 1024). CIRCLE from (-8600,-1153,-3808) did not open it;
from the closer western position (-8468,-1153,-3828), facing yaw 2968,
it did. Message processing finished by pass 34504. Passive reads at
that endpoint confirm Spring Set **0x56c**, known bit **0x5ec** and opened
chest **0x445** set. Jump Springs 0x521, keys 0x52e/0x52f/0x530,
pickup 0x1e and finish 0x528 remain clear. This is an input-earned item
from the declared survey seed, with no new card or equipment forge.

The key leg reaches area 0 through the upper south door, at pass
35248: (-9472,-1153,1952), yaw 2048, HP 19. The western upper corridor
contains three timed contact pillars. Shooting from z=2528 did not set
0x605/0x606; walking through the contact volumes does. The retained sequence
below crosses the barrier before the flags expire. Durations are passes;
every listed input is released before the next one.

| Start pass | Input / duration |
| --- | --- |
| 35248 | UP / 26 |
| 35274 | RIGHT / 5 |
| 35279 | UP / 32 |
| 35311 | LEFT / 4 |
| 35315 | RIGHT / 4 |
| 35319 | UP / 32 |
| 35351 | LEFT / 4 |
| 35355 | UP+RIGHT / 24 |
| 35379 | RIGHT / 24 |

At pass 35403 the player is beyond the barrier at (-8192,-1153,5599).
A failed trial used RIGHT for four passes at 35274, ending at x=-9376:
with the player's collision margin this is one unit inside the first
post's blocking bound. A fifth pass clears it. This was an input alignment
problem; no PC bug or Jump Springs requirement was established.
Walking to the key at (-6905,-1169,2867) first samples manager flag 0x609
at pass 35527, player (-6888,-1153,2847). The pickup message starts at
35531 and is closed by the retained endpoint. Passive reads there confirm
**key 1 inventory 0x52f set**, with 0x52e/0x530 clear; 0x609 set and
0x608/0x60a/0x60b clear. Spring Set 0x56c/0x5ec and chest 0x445 remain
set. Jump Springs 0x521, pickup 0x1e, finish 0x528 and chapter 4 remain
unearned. The exposed release checkpoint asserts 0x609; these inventory
observations come from the separate passive read, not that checkpoint.

**Roll prerequisite and bounded stop.** At the key endpoint, saved
Game_work+0x78..+0x7b is `(0,12,0,0)`: the support car is marked out=0,
with stage/area 12/0. `func_8002EA50` suppresses 60/11 car spawns when
out is zero, even in the parked stage/area. Thus this seed cannot use
that support-car interaction to reach Roll. Spring Set is earned, but
Roll's live development menu remains unexecuted; no car-out or equipment
flag is forged to continue. This is a precise missing prerequisite for
this interaction, not a proof against every other route to Roll. A private
return attempt also stops against the upper floor's eastern wall near
(-6689,-1153,3295); it is not retained as a successful route.
Jump Springs and keys 2–3 remain open for a later connected route.

Normalized input SHA-256, using `pressscript.format_script(..., min_hold=4)`:

| Leg | SHA-256 |
| --- | --- |
| middle gap | `e5fcfecf6f52107e2edaf067249f9d0f7ed72849eee5d3aff8412aa67cd8a678` |
| north stairs | `8e824e9315fad4c8db8d87326319af91f41332af923634f25c23b22271d6f3b7` |
| Spring Set | `a6196a0862e997d9a66cee657d8407f4e697ed6e4cd5d5f5f4a21f2f727a437d` |
| key 1 | `4ded8826332393cdb550003d5471491da59dc45a02b86eb6224e336c13722d06` |

All four files include the complete inherited input prefix and have been
replayed on PC through their declared endpoints. The release manifest has
185 unique entries, including the four new checkpoints. The header records
the fresh generated card recipe and the same seed hash as P-S39. Example:

```sh
.venv/bin/python tools/pc/jev_play.py replay config/pc_play_seg_cardon_key1.press \
  --backend pc --card1 build/pc/segroute27/forest.mcd --cd-timing cpu \
  --end-pass 35963 --from-pass 4500 --step 6 --timeout 900 \
  --out build/pc/segroute42/replay-key1
```

The middle-gap and north-stairs same-card Redux comparisons first differ
at sampled pass **6720** (same through 6714): PC z=-1441, Redux z=-1409.
Both later pause at emulator frame 54001, PC 0x80011cec, RA 0x80011eb8,
and time out at 900 seconds. Their last sampled state is pass 25782,
stage 0/window 19, not Cardon. This inherited-prefix divergence is not
a successful comparison of the new route. Sampling begins at pass 4500
with step 6; it does not identify the first differing intervening pass.
The chest/key comparisons also first differ at sampled pass 6720 and time
out in stage 0. One same-card comparison is run per new file; these PC endpoints are not PS1
route acceptance. No game C, PC runtime or tool implementation changed.
Private cards, RAM reads, logs and failed exploratory inputs remain ignored.
Farm test: lane tip, orchestrator.

### P-S44: Cardon keys 2 and 3; combined finish remains open (m7-segroute44-r1)

Two new input routes earn the remaining keys on PC, in separate branches.
They use the unchanged P-S42 survey seed: fresh CPU-timed New Game/save
(pass 8000/end 8100), then the one-file forge to stage 3, entry 2,
pose `(6144,-1,24576,2136)`, chapter 2, flags `0x2c`/`0x52b`.
The card SHA-256 is
`a4dcb6f39e470fe0ff8a998df0ec2920d0ff7522f97ea01f3802c105938cc8d1`.
Missing license side effects remain; these are survey continuations, not a
natural chapter-2-to-4 story route. No additional forge or equipment grant
was used. The segroute42 review fix corrects key 1's manifest evidence to
`0x52f` and commits its Redux summary.

| Press file / milestone | Full PC endpoint; CPU timing, errors/midpass 0/0 |
| --- | --- |
| `pc_play_seg_cardon_key2.press` / `seg_cardon_key2` | 2583 inputs; all 2490 Spring Set inputs unchanged. Pass 35400: stage/area/window 14/1/33, (-5088,-385,-375), yaw 2084, HP 19, game mode 3, mode/message 0, chapter/pending 3/3, rand calls 229314. |
| `pc_play_seg_cardon_key3.press` / `seg_cardon_key3` | 2641 inputs; all 2256 north-stairs inputs unchanged. Pass 37000: 14/2/33, (-601,-1,-9514), yaw 685, HP 19, game mode 3, mode/message 0, chapter/pending 3/3, rand calls 225624. |

Both release entries assert the exposed endpoint and manager flag `0x609`.
Separate passive PC reads confirm key 2 inventory `0x52e` with
`0x52f`/`0x530` clear, and key 3 inventory `0x530` with `0x52e`/`0x52f`
clear. These are **not all three keys on one run**. Both endpoints have
`0x60a`/`0x60b`, pickup `0x1e`, contact `0x608` and finish `0x528` clear;
`0x43` is set. Spring Set/chest flags `0x56c`/`0x5ec`/`0x445` remain set
on key 2's branch and clear on key 3's branch. Jump Springs ownership
`0x521` is clear on both. No Jump Springs development is needed for either
demonstrated key route, so the conditional Roll-development investigation
is skipped. This does not establish that every combined return route
works without them.

#### Records, barriers and inputs

Key 2 comes from area 1's manager spawn table `D_8011070C`: key selector
2 at `(-5108,-401,-319)`. Key handler `Stg_step_cardon_interaction_prompt` maps selectors
1/2/3 to `0x52f`/`0x52e`/`0x530`. From the Spring Set platform the route
jumps east down to the -385 platform near `(-7288,-385,-3857)`, follows
it south near `(-7109,-1765)`, jumps the corner to `(-6843,-1387)`, then
moves east toward `(-5123,-1025)` and jumps onto the key platform.
Ordinary jumps clear these local gaps; message acknowledgement settles
at the retained endpoint. Private approach attempts that dropped to the
-1 floor did not prove the upper platform unreachable.

Key 3's area-2 table `D_80110734` instead spawns the 20/35 crate,
f04=1, at `(-9472,-1153,-8960)`. The route from the north stairs
uses ordinary jumps via the western supports near x=-8960/-9472 to the
special E0/17/1 platform at `(-9472,-384,-8960)`, parameter 0x100.
Its `func_8010AE2C` collapse sets `0x60c`; the crate drops onto the west
belt at -769. CIRCLE on the crate itself only gives rusted-shut message
0x1a. The actual belt control is terrain 0x5001, parameter 0x8000:
message 6, choice 0 calls operation 16 and sets `0x60f` (operation 17
clears it). The retained route approaches the western panel from
`(-7713,-769,-8571)`, facing yaw 3004, and chooses 0.

`func_801021D4` applies gravity after `0x60c`; terrain handler
`Stage_trigger_test` moves the grounded crate east by 8 units per update while
`0x60f` is set. Both E0/17/4 contact records must clear its path:
`(-5640,-960,-8960)` and `(-2056,-576,-8960)`, parameters 1 and 0.
`Stg_player_contact` requires distance below 900 plus the bearing window;
`Stg_player_contact_tip_over` (was `func_8010B468`) rotates them and changes barriers 0x61402/0x61302 to
0x60402/0x60302. Walking east along z approximately -8960 opens both
by pass 35282 at `(-1950,-1,-8931)`, HP 19.

The continuation moves onto the north side of the east belt near
`(-600,-1,-9520)`, alternates R2+SQUARE/R2 while waiting, then closes
on the tossed key. The crate's x>0 branch spawns 60/2a, f03=1, f0c=3;
`func_80108D30`/`80108E00` toss it northwest before contact sets `0x530`.
The first retained key message sample is pass 36404; it is dismissed
before the endpoint. The emitter 60/1b at `(134,-74,-8964)` and nearby
moving actors make waiting beside the southern panel hazardous: private
south-side trials lost HP or died, while the retained north-side route
keeps HP 19. No particular damage source is inferred from those losses.

#### Exact remaining gate and lane6 handoff

A private continuation from key 1 successfully takes its adjacent upper
door: area 0 at `(-6888,-1153,2175)`, CIRCLE toward the door
`(-6912,-1152,1792)`, returns to area 1, ending pass 36623 at
`(-6912,-1153,1120)`, yaw 0, HP 19. The attempted eastward crossing toward
key 2 stalls at x=-6689, y=-1153, z approximately 1120. Jumping does not
clear that tested wall; the northern detour drops to y=-1 and does not
regain key 2's y=-385 platform. That combined route remains unresolved,
not proved impossible. The private probe is not a retained release route.

The finish prerequisite is consequently missing: no run here has all
`0x52e`/`0x52f`/`0x530`, and `0x60b` remains clear. The area-0 E0/17/0
record is at `(-3179,-1280,2816)`; its marker handler
`func_8010B9D0` first waits for contact `0x608`, then requires `0x60b`
and choice byte 0 before shrinking f2c to zero and setting pickup `0x1e`.
`Stg_obj_init_child` separately creates a child at `(1278,-598,2816)`;
that child's position must not be substituted for the parent's spawn position.
The manager `func_8010C6B4` reconstructs `0x609`/`0x60a`/`0x60b` from
one/two/three inventory flags after area loads.

With `0x1e`, `func_80100370` state 3 starts scene `0x19`.
`func_80100870` state 2, when `Fade_timer==0`, sets `0x528` and calls
`Game_advance_pending_chapter`, which increments Game_work+0x53 (pending chapter).
This sequence and pending chapter 4 were not reached. No earned chapter-4
card exists from this task; lane6's `seg_lake_connected_card` remains a
forged chapter-4 survey seed and must not be relabeled input-earned.
No further flag/position/equipment forge is offered as a route solution.

#### Reproduction and comparison bounds

Normalized SHA-256 (`pressscript.format_script`, min_hold=4):

| Leg | SHA-256 |
| --- | --- |
| key 2 | `4877b57060b5c8ae5ea163e6e00e10c87798a6b782a8308a32b45ec938f67bde` |
| key 3 | `1b2248fb3aed9cd5b8814a1b8a756268291a5dd16d2453dd44fb4c67aa3e8b68` |

Replay each complete file with its declared end pass (35400 or 37000):

```sh
.venv/bin/python tools/pc/jev_play.py replay config/pc_play_seg_cardon_key3.press \
  --backend pc --card1 build/pc/segroute27/forest.mcd --cd-timing cpu \
  --end-pass 37000 --from-pass 4500 --step 6 --timeout 900 \
  --out build/pc/segroute44/replay-key3
```

Private cards, passive reads, logs and failed inputs remain under ignored
`build/pc/segroute44/`. No game C, PC runtime or tool implementation changed;
no isolated PC stop or wrong game behavior was found. The release manifest
now has 187 entries, adding only these two key checkpoints. Farm test:
lane tip, orchestrator.

The single same-card CPU-timed Redux comparison for each new file first
differs at sampled pass **6720**, same through 6714: PC z=-1441 versus
Redux z=-1409. Sampling starts at 4500 with step 6 and does not establish
the first differing intervening pass. Key 2's comparison times out at
900 seconds after pausing at frame 54001, PC 0x80025b04, RA 0x800258d4;
its last sample is pass 25782, stage 0/window 19,
`(4575,-1,-4986)`, yaw 3652, HP 80, chapter/pending 0/0.
Key 3 likewise diverges in the inherited prefix, before its new leg.
These PC endpoints are not PS1 route acceptance; no extra Redux run is
used to investigate the independently assigned timing divergence.

### P-S46: Forest to all three Cardon keys and pending chapter 4 in one chain (m7-segroute46-r1)

**PC reach.** `config/pc_play_seg_cardon_chained.press` (5,298 presses,
end pass 51498, CPU CD timing) continues lane6's `card-forest-entrance`,
plays the unchanged Forest body inputs, wins the exterior battle, earns
keys 1, 2 and 3 in order, returns to the central console and finishes
scene 0x19. Pickup `0x1e`, finish flag `0x528`, and pending chapter **4**
are live in that same run. No game/runtime C change was needed.
This supersedes P-S44's separate-key and combined-finish limitations on
PC; it does not establish a PS1 playthrough or an unforged New Game chain.

#### Card provenance and first differences

Step 1 merged master `eb4a13cf325cdab3cff10ef59afb6c82f38ad7d6`, after the
orchestrator confirmed segroute42–44 had merged. The merge/range base is
`f2d44c453aa03dcc296dce47f72f75c8b53b5cda`.
The start card was copied from lane6's
`build/pc/p28/forest-chained.mcd`; SHA-256
`a4fee4d03a915f929896dd8ac75da3b2e5c2db041d1e3efb0ba9b6cc52aa6ee1`.
A fresh five-entry dependency replay regenerated the identical card and
passed `forest-chained-chapter3` (local evidence
`build/pc/release-check/run-zlyiloww/results.json`).

The chain is `card-attack-boss` -> `card-road-stage10` ->
`card-woods-boss-604` -> `card-forest-entrance` -> this file.
It retains P22's upstream forges: the attack-boss flags and uptown
loadout (third special slot, life-gauge item/HP 96 and damage-cut levels),
and the woods-boss defeat flag `0x604` standing in for the unrouted second
phase. The raid/license/Forest approach after those seeds is input-earned.
No additional flag, position, chapter, HP or equipment forge was made.
In particular this is **not** the older `seg_forest_chapter2_card` survey
seed, and no Jump Springs ownership flag `0x521` was added.

All 314 pass-based Forest inputs (320 including the six CD-based loading
inputs) are unchanged from `pc_play_seg_forest_chapter3.press`.
The first complete sampled state difference against the old Forest seed
is at pass 4938 (health/equipment mode); at the common finish pose the
chained route has HP 96, mode 11 and 488 random calls versus the old
seed's 487. `mode` here is Player_work+0x170, the special-slot field.
Pending chapter 3 is still earned at pass 8388. The common Forest endpoint
is pass 18014, stage 3/area 0/window 22, `(-2850,-1,-21279)`, yaw 2085.

Against **each** committed forged-seed key file (`key1`, `key2`, `key3`),
the first input difference is the same: after 510 shared pass-based
presses, the chain uses `pass:19800 UP+R2+SQUARE,120`, while each old file
next uses `pass:19804 UP,6`. The exterior fight and later movement were
adapted to the actual chained state. Key 2 and key 3 no longer restart
from independent seed branches: their local legs start after the preceding
key below, with the earlier inventory retained.

| Checkpoint | Pass | Stage/area/window | Position, yaw; HP | Passive inventory evidence |
| --- | --- | --- | --- | --- |
| Underground arrival | 25120 | 14/0/33 | (-3179,-418,2816), 2048; 31 | Battle flags `0x30/0x31c` set |
| Key 1 | 34876 | 14/0/33 | (-6888,-1153,2175), 2048; 16 | `0x52f/0x609` set; other keys clear |
| Key 2, contact/message | 39760 | 14/1/33 | (-4258,-385,282), 2176; 14 | `0x52e/0x52f/0x609/0x60a` set |
| Key 3, message dismissed | 47060 | 14/2/33 | (-543,-1,-9632), 1270; 14 | `0x52e/0x52f/0x530`, `0x609/0x60a/0x60b` set |
| Finish | 51498 | 14/0/33 | (656,-481,2848), 3052; 14 | `0x1e/0x528` set, chapter/pending 3/4 |

The key-1 pillar timings were retained after rebuilding the approach.
Its upper door returns to area 1; the route drops north to the lower
floor, regains the ramp and jumps to the middle corridor. It then follows
the north stairs and upper stepping supports for key 2. After key 2 it
returns over the middle gap and the north stairs, reaches the conveyor
crate via the upper supports, walks onto the crate to collapse it, returns
to the western panel and confirms choice 0. Walking east along z near
-8960 opens both bearing-triggered barriers; firing/waiting on the north
side and closing on the tossed key earns key 3. A key-looking message
alone was not counted: the passive inventory read confirms all three.
Retained inputs include harmless alignment waits/failed approaches; this
is a reproducible completion route, not a shortest-path or clean-damage run.

#### Three-key return, console, finish and lane6 card

The return crosses both area-1 gaps at height -385. The second return
jump runs south from z=-3618, grabs the central corridor near z=-2563
and climbs; walking straight across this gap instead falls to y=-1.
The central door returns to area 0 at pass 49174,
`(-768,-385,1952)`, HP 14. The console approach reaches
`(656,-481,2848)`, yaw 3052; CIRCLE sets `0x608` at pass 49270.
The dialogue reaches choice 0, confirmed with CROSS. After the shrink
and scene wait, the six-pass replay first samples pending chapter 4 at pass 50376
(last sampled 3 at 50370).

Passive end reads (`build/pc/segroute46/chain-finish-facts/gdb.log`)
find `0x30/0x31c/0x56c/0x5ec/0x445/0x43`, all three inventory/count
flags, `0x608/0x60c/0x60f`, pickup `0x1e`, and finish `0x528` set.
`0x521/0x524/0x7e3` remain clear.
The E0/17/0 parent's spawn is still `(-3179,-1280,2816)`, distinct
from its child `(1278,-598,2816)`. Its handler `func_8010B9D0`
requires console contact, `0x60b` and answer byte 0, then shrinks f2c
and sets pickup `0x1e`. `func_80100370` starts scene `0x19` after the
pickup (a separate passive function-entry trace observes the request
between press events 49478 and 49490), and `func_80100870` sets `0x528`
and increments the pending
chapter when its scene wait clears. The parameter `0x0d` passed to
`Scene_add_fade_step` is a **fade-table selector**, not a stage transfer;
the measured finish remains stage 14/area 0.

Release entry **`card-cardon-chapter4`**, milestone `seg_cardon_chained`,
replays this complete file from `card-forest-entrance`, checks the four
key/finish checkpoints and saves at pass 51499 (`chain: copy`). It has
no stage, entry, position or story override. Lane6 should use this card
producer rather than relabeling `seg_lake_connected_card` as earned.
The saved chapter/pending values are 3/4; Continue copies pending to
current (`Game_entry_state`).

The complete PC replay reaches pass 51498 with zero errors/midpass calls
(`build/pc/segroute46/replay-chain/probe.log`, 231 s).
The six-entry dependency check passes all facts and saves the card
(`build/pc/release-check/run-uolfwld3/results.json`, 195.448 s).
Its output is
`build/pc/cards/release-run-uolfwld3-card-cardon-chapter4.mcd`, SHA-256
`72ecb7091f09781f36cffa47ab54cc041820bab0784c9e754adf15b2c9acf43d`;
the one BASLUS-00603 save passes its checksums. A fresh Continue with
only the six loading inputs reaches pass 8000 at the saved pose, chapter
**4/4**, HP 96, zero errors/midpass calls
(`build/pc/segroute46/reload-chapter4/probe.log`). Continue restores life;
the earned finish before saving has HP 14.

**One same-card Redux comparison.** The complete file is the input to
both backends, from the identical lane6 Forest card, sampled every six
passes from 4500. The strict comparison first differs at **6714**,
same through **6708**: z is PC **-1314**, Redux **-1345**; all other
fields at that sample agree. This is in the unchanged Forest prefix,
before Cardon. The PC finish therefore does not establish Redux completion.
The requested end is 51498 with timeout 900; Redux failed/timed out with
`emulator paused (CPU exception?)` at frame 54005, pc `0x800735e0`;
its last probe was pass 25823 in stage 12, before the finish. No second Redux attempt or timing
investigation was made.

Normalized input SHA-256 (`pressscript.format_script`, min_hold=4):
`a30a528c3f6d958c9da48ef631f3bcb24c3bee03300499a2a50bc48a17d38b86`.
Reproduce with the freshly generated `card-forest-entrance` card:

```sh
.venv/bin/python tools/pc/jev_play.py replay config/pc_play_seg_cardon_chained.press --backend pc --cd-timing cpu --card1 build/pc/segroute46/forest-chained.mcd --from-pass 4500 --step 6 --end-pass 51498 --out build/pc/segroute46/replay-chain --timeout 900
.venv/bin/python tools/pc/jev_play.py replay config/pc_play_seg_cardon_chained.press --backend redux --redux /home/chris/MML1/bin/pcsx-redux/pcsx-redux --cd-timing cpu --card1 build/pc/segroute46/forest-chained.mcd --from-pass 4500 --step 6 --end-pass 51498 --out build/pc/segroute46/redux-chain --timeout 900
```

No card, RAM snapshot, state, game data or generated assembly is committed.
Farm testing belongs to the orchestrator on the lane tip.

## P-S57 — exact Woods defeat condition and inherited loadout

[P-S57 setter, carrier conditions, bounded search and ancestry evidence](../pc-playthrough-segroute57.md).
Woods `0x604` remains unearned: 1055 input-only carrier trials observe no
delivery or boss damage (corrected maximum sampled carrier accumulation 0/30). The exact setter is the stage10 boss death
handler `func_8010E254`, state3, after the carrier-delivery damage path.
A disclosed `0x604`-only survey on the earned road card follows the
unchanged Forest entrance inputs to the same pose and chapter, with
HP80 rather than96. This does not replace the active survey ancestry;
the later health and combat differences remain to be routed. No IDs are
retired and the raised Clozer entrance remains outside this study.

## P-S61 — Woods shot interception and comparison limits

This investigation has not earned `0x604` or replaced `card-woods-boss-604`.
No release milestone, accepted press file, count or ID changes. The
inherited-loadout Cardon continuation remains pending after Woods, as in P-S57.
No game C, PC runtime or CPU timing model changes.

**Same inputs, different combat states.** Ground (P-S57 air-burst trial000)
and airborne (trial006) inputs were replayed on PC and Redux from the same
private earned road card, through pass16500 with zero probe errors. Both
retain boss life1536 during their living arena windows. However, the
backends already diverge before combat; this does not prove damage
equivalence. The PC raw-watch reader originally added one to `frame_calls`;
subtract one from its original ground/air labels to pair with probe passes.
The corrected early reader uses `frame_calls` directly.

An earlier ground replay to10050, sampled every pass, first differs among
the shared gameplay keys examined from4500 at CD finish12: PC reaches12
at5090, Redux at5091. Game mode differs at5091 (3/2), x at5093
(-1902/-1903). Finish11 agrees at5077; finishes13 and14 agree at5325 and6737.
Decoded player/actor semantics reconverge by6000, then differ again at7124;
the first text pointer difference is7043 and message-bit difference7123.
Player HP first differs at7620 (PC80 / Redux76), before the later combat.
Finish15 is PC7062/Redux7061, so that later edge cannot explain the earlier
text difference. The detailed cycle cause is unproved. The frozen 1.0
CPU timing model remains in force; these observations establish neither
an independent damage defect nor identical combat windows.

Filtering the original watches to stage10/window29 with positive HP gives
PC/Redux ground windows of6470/371 samples and air windows of1102/435.
Only ground PC samples include the actual kind0/selector0 carrier:541
samples, accumulation0, hit words0 or0x04000000 (zero low24 amount).
Active shot-record samples are4153/197 ground and307/42 air; these are
samples, not distinct shots. Empty Redux carrier windows cannot establish
an equivalence result.

**A measured obstruction.** Passive PC call and hardware-write traces on
the original ground inputs finish at10345, zero probe errors, HP64.
At `frame_calls`10331, `func_80051BE4` writes shot slot1's `+0x7C` hit
word2052 (0x0804); `Hit_queue_target` subsequently clears it. The queued
contact is kind1, part0, object0x800C3B24, value0x01000004. That object is
the main boss's kind1/selector0 record, not the vulnerable carrier.
`func_80043A8C` terminates this shot on its nonzero hit word before the
age check; the separately traced world/actor helper returns were zero.
This shot hits the main boss before reaching the carrier. Expiry alone
was an earlier hypothesis and is not the demonstrated cause.

The incomplete ground contact census reached12982 before its timeout:
89 recorded contacts through12979, all with that boss part0, no carrier
low24 hit. A bounded airborne trace completes16500 with zero probe errors;
13 recorded contacts, passes10015..11012, all against the same boss part0
(12 returns2052, one257). The contact breakpoints were enabled at sampled
pass tops10000..11000; updates before the next sampled top account for
records beyond11000. Neither census proves that every possible shot is
obstructed. Pass-top segment geometry also finds no radius40 carrier
intersection in241 eligible ground-PC shot/carrier pairs (nearest286.57
units); the other three watches have no eligible pairs. This is sampled
geometry, not the exact collision-update geometry.

**Actor identity correction.** Recounting all1055 P-S57 driver files with
both kind0 and selector0 required gives38584 carrier samples, all with
`f332=0` and zero low24 hit. The old accumulation16 came from selector1.
The P-S57 detail and summary now state that correction. A separate
trial059 replay to16500 has zero probe errors and no nonzero low24 hit
at `func_8010490C` entry. Neither sampling nor that single call trace
proves the absence of all transient hits in all trials.

**Bounded input work.** Six completed searches add297 ordinary-input
trials:48 close-range,60 carrier-side,36 airborne,84 continuous-approach,
24 mine-request and45 chase-and-fire trials. The last batch fires while
approaching instead of waiting to reach a moving destination. Every row has zero driver/probe errors, minimum
boss life1536, maximum sampled actual-carrier accumulation0, no carrier
return and no604. Mine button requests alone do not prove expenditure or
an explosion. The invalid two-pass-hold setup trials are excluded.
These finite failures do not prove impossibility or a runtime defect.

The exact unmet condition remains P-S57's carrier interruption while it
holds the bomb: nonzero low24 damage with an accepted `0x38000000` class
and `f328 & 8`, then either class `0x20000000` or accumulated damage at
least metadata byte+0x29 (30 in this arena). The return handler can release
the bomb only while `f328 & 0x20` remains set. Boss death state3 later sets
`0x604`; clearing the phase-one gauge does not do so. No successful
carrier interruption or delivery has been recorded here.

Private evidence and diagnostic drivers are retained under the ignored
`build/pc/segroute61/`: `early/first-difference.json`, original `ground/`
and `air/` replay logs/watches, `hit-writer*`, `hit-object*`,
`ground-contacts.jsonl`, `air-contacts-short*`, `shot-geometry.json`,
`carrier-recount.json`, `carrier-hit*`, and each search's `results.jsonl`
and per-trial inputs/drivers (including `carrier-chase-search/`).
Cards and raw actor bytes stay private;
none is committed. No new PS1 route-acceptance claim is made.

## P-S63: accepted Woods attacks, no earned boss flag

[The hit-class study](woods-hit-classes.md) corrects the class-direction
hypothesis from P-S61: the earned Power Raiser beta buster emits
`0x08000020`, which the carrier mask accepts and whose damage32 exceeds
the captured threshold30. The normal-arm kick and owned Splash Mine also
provide accepted classes. Ordinary inputs reach raised arena shelves, but
no carrier interrupt or earned `0x604` was recorded. The inherited
`card-woods-boss-604` forge, downstream identifiers and endpoint contracts
remain unchanged; this is not a newly earned route or Cardon completion.

## P-S65 — earned HP80 Cardon survey

The separate [earned-loadout continuation](../pc-playthrough-segroute65.md)
reaches the same chapter-4 handoff by inputs, with HP46. Its four new
survey IDs reapply only the disclosed Woods `0x604` forge to the earned
road card; they preserve the historical HP96 cards and route unchanged.
The new exterior and underground files each have a full PC replay and
one bounded same-card Redux comparison. Clozer's raised entrance remains
an open input gap; no Woods completion or Redux completion is claimed.

Historical: m7-segroute96 (P-S96, [4](4-maingate-ending.md)) started that chain from decomp's `seg_forest_earned80_card`; the
m7-segroute96merge merge dropped that card, and the chain starts from master's `card-earned-forest-604-survey` (P-S75, row E1).

## P-70: Data's heal before the woods-license save (m7-pcplay70)

`card-earned-woods-license` (lane3's P-S75 leg, `config/pc_play_seg_woods_earned_license.press`, from `card-road-stage10`) saved
at life 33 of 80, so the forest card's Continue gave +47. m7-pcplay70 puts a detour into that leg after City Hall:
- Cut at 44740 (area 0, after the City Hall exit). A livewalk walk to (600, 1361), then CIRCLE facing yaw 3064 opens SUPPORT
  (gmode 5) six passes later.
- `card-cityhall-unforged-heal`'s menu presses (Talk to Data, Energy Charge; shifted +2136): life 80 at 47124. Leave puts the
  player at (544, -769, 1408), yaw 1024, with control back at 52900 (a new check).
- A livewalk walk by the old points to (511, -9803), then CIRCLE at yaw 0: stage 5 at (1024, 9216), the old leg's door spawn. The
  old presses after 45708 follow, shifted +8008. Same end place at 55518 (stage 5, (6177, -1, -1503), yaw 2136), life 80.
- Stage 5: of 907 compared samples, 15 differ in x for a moment (2688 against 2704 near the old 45990); the end is the same.
- The saved card differs from the old one only in life (+0x1CC, 33 → 80) and play time: the title text (+0x2F to +0x37),
  +0x104 to +0x108, and +0x180/+0x181. +0x180 is `Game_play_frames`, the play-time frame counter (`Save_image_build`,
  `src/main/memcard_save.c`: `SV(u32, 0x180) = GW(u32, 0xC)`), which counts every frame up to 0xA4CB7F.
- The child, `card-earned-forest-604-survey`, replays all 3,093 state lines identically (rand too) from either card and ends at
  life 80 in both; its card differs only in play time, so every later card inherits only play-time differences.

## P-S107: the road card at full life (m7-segroute107)

`card-road-stage10` (`config/pc_play_road_stage10_shop.press`, from `card-cityhall-unforged-heal`) saved at 32 of 80: Data's heal at
25684 (80), then Yass (stage 16) cost 38 in three hits and the road (stage 10) 10 in one. m7-segroute107 keeps the presses below 26700:
- Yass by `tools/pc/livewalk.py` from 26710: the old path as walking legs with a dodge (r 700, side 1) of the kind-0x2D shots and the
  kind-0x33 / 0x3B records, a 50-step WAIT at (8339, -682) while the two kind-0x33 records leave the path south of it, the door at
  (8641, -4558) by CIRCLE at yaw 32: stage 17 at 28568 with no hit (a `routesearch.py sweep` of the wait: 5..230 steps, only 50 is
  clean). Blind waits and jumps inserted into the old presses lose the path (72 variants, none reaches stage 17 with fewer hits).
- The old stage-17 and stage-10 presses moved -14, with a CROSS,4 at 30204 that jumps the stage-10 hit (sweep v058).
- The card holds the player's position (+0x1C0) and yaw (+0x1C8), and the Continue restores them (a child from a card saved at another
  point diverges at its first state line). So 1-pass taps (three sweeps from 30290: a rest at the wall at (-1895, 9695), R1 6 + 4 + 1
  passes for yaw 1152 -> 1280, then UP 1 and DOWN+RIGHT 1) bring the player through the old saved pose (-1903, -1537, 9695) yaw 1280
  at 30476, with the Woods trigger (flag 0x7E1, set near x -2200) still clear. The card is saved there.
- The new card differs from the old (`build/pc/cards/release-run-a2apv3kj-card-road-stage10.mcd`) only in life (+0x1CC, 32 -> 80),
  play time (+0x37, +0x108, +0x180/+0x181) and the seal's random seed and sum words (`Save_image_seal`: +0x170, +0x1B0, +0x1F0, +0x370,
  +0x1D30, +0x1EE0 blocks).
- All eight children (`route-woods_boss_gauge`, `-mines`, `-after_boss`, `card-woods-boss-won`, `route-woods_exit_license`,
  `card-forest-entrance`, `card-earned-woods-license`, `card-earned-road-604-survey`) replay every state line identically from either
  card, rand_calls too (step 4; ignored `build/pc/sr107/kids/*-{old,new}/probe.log`).
- Evidence: /home/chris/MML1-lane3/build/pc/sr107/rs/swr3/v015/probe.log passes 30054-30476: hp@30474=80 hp@30476=80 hits=0 (ignored log)
  The original run reported no hit after 26710. The retained `build/pc/sr107/rs/road1/probe.log` records 0 hits over passes 27600-30400.

## P-S111: the attack card at full life (m7-segroute111)

`card-attack` (`config/pc_play_attack.press`, from New Game) saved at 30 of 80: stage 9 (the husband's maze, entered at 41770) cost
50 in four hits, at 43726 and 43818 (a kind-3 snake's bite and a kind-6 shot at the slope's top) and at 47690 and 47910 (the snakes
on the way back). m7-segroute111 keeps the presses below 43571:
- Stage 9 by `tools/pc/livewalk.py walk` from 43571 (no card: the preamble from New Game; `--card1` is optional since this task):
  the ramp to (22831, 8371); a HUNT of the kind-0x19 snakes the husband waits on, within 1600 (a wider hunt walks over a kill's drop:
  Zenny 30, not the card's 20); a HUNT of the kind-3 snake inside the husband's area (fire 500, dodge side 1); the talk by CIRCLE facing
  yaw 0 from the fence at (22809, 7506) (st09 `func_801080B8` starts it only when no other in-use record lies in its area, so the
  snake must go first); a 385-step WAIT for the scene; the old climb presses; the way back as walking legs with no hit, and the exit
  by CIRCLE at yaw 1941: the door interaction at 46447 (was 49190) at life 80, Zenny 20 (pc_game.log logs the
  stage-9 line at 46449; the stage change follows the door).
- The old presses from 49827 follow, moved by -2747. Uptown's foes move with the timing: -2743 + k for k in -6..6 gives no hit only
  for k -6, -4, -3, 2 and 5 (the others take 16..40 or end in stage 4); k -4 is taken. The card is saved at 87281 (was 90028) in the
  same place, stage 5 area 1 at (5634, -1, -1599) yaw 2048, life 80 (checks at 65608 and 87279). `route-attack` (the same file to
  its end) ends at 91353 (was 94100) at (1016, -1, 7587), life 80.
- The new card differs from the old (`build/pc/cards/release-run-a2apv3kj-card-attack.mcd`) in life (+0x1CC, 30 -> 80), play time
  (+0x31..+0x37, +0x105..+0x108), the seal's seed and sum words (+0x170, +0x1B0, +0x1F0, +0x370, +0x1D30, +0x1EE0 blocks) and the map
  visit record (+0x1331..+0x134C, inside `Map_visit_words`'s image +0x1280..+0x1C7F: the live walk visits other cells of stage 9's
  maps; the user's ruling of 2026-11-17 keeps such a card). Place, Zenny, inventory, weapon, flags and chapter are equal.
- All six children (`route-attack_card`, `-robot1`, `-robots`, `-item`, `-unforged`, `card-attack-unforged-win`) replay every state
  line identically from either card, rand_calls too (step 1; ignored `build/pc/sr111/kold/*.jev` against `build/pc/sr111/knew/*.jev`).
- `card-attack-unforged-win` (life 11) stays a join: robot 1 costs 35 and the boss 50 (61 -> 11); 36 live KITE legs on the boss from
  31790 (near 400, 600, 800; far 900, 960, 1020, 1100; turn 150, 250, 350; Splash Mine) end at best at 11, most die (ignored
  `build/pc/sr111/boss2/`).
- Evidence (ignored, `S pass=` lines): `/home/chris/MML1-lane3/build/pc/release-check/run-lhy7l96_/card-attack.jev`: life 80 at
  87279 (the check before the save); `/home/chris/MML1-lane3/build/pc/release-check/run-lhy7l96_/route-attack.jev`: life 80 at 91353
  (the end); `build/pc/sr111/final1/probe.log` samples every two passes: life 80 at 65608, 87280 and 91352.

## P-S112: the attack win card at 62 (m7-segroute112)

`card-attack-unforged-win` (`config/pc_play_attack_unforged.press`, from `card-attack`) saved at 11 of 80: robot 1 cost 35 (80 -> 45,
its cube +16: 61 at the boss) and the boss 50. m7-segroute112 keeps the presses below 22262 (robot 0 down, hp 49) and re-records the
rest (scratch: ignored `build/pc/sr112/`):
- **Robot 0's second cube** at (1538, 4400) cannot be kept for after robot 1: it is gone by the time robot 1 is down (a walk over it
  then gives nothing). Leaving it out moves robot 1's ambush (doorroute KITE `ambush`, `rapid`, home (1100, 5000), unchanged): robot 1
  is down at 27782 after one hit (73 -> 68 at 25561), its wreck at (513, 6086), the item (`shots=` kind 13) at (513, 6186).
- **Robot 1's drop** is the life cube and several Zenny crystals around the wreck (none of them in `recs=` or `shots=`). Walks over
  the cube from other points took 25 to 110 Zenny (a card with Zenny 155 would differ from the old one in Zenny). A livewalk sweep
  of one waypoint from 27800 (x 300..800, z 5700..6100, with 1, 60 or 150 idle steps first; 90 runs, `cs1/`, `cs60/`, `cs150/`) found
  (400, 5900) with no wait: hp 80 at 27861, Zenny 45, then the item. After 150 idle steps the cube is gone too.
- **The boss** (pool `Pool_class40_records` record b0, kind 0, life 4096) from 31790 at hp 80. Its 32-hit is a fan of kind-1 shots from
  sub-mode 9. A KITE sweep with the Splash Mine (near 300..1000, far 900..1020, turn 150..350; 45 legs, `bs3/`) all die; climbs
  (`routesearch.py climb`, each branch a one-press SEQ (a jump: CROSS, LEFT/RIGHT/DOWN+CROSS, or nothing) then the KITE with near
  600..1000, far 900, turn 150..350; `cj2/`, `cj3/`, `cj4/`: 616, 620 and 240 runs) reach a win at 62: RIGHT+CROSS at 32080, LEFT+CROSS at 32108, CROSS at
  32111, three hits (32021 -10, 32076 -4, 32123 -4), the boss at life 0 by 33010 with all 24 energy used, scene 7.
- End as before: pass 38200, stage 5 area 1 at (-512, -1, 6400), Zenny 45, mine energy 0; the card at 38201 with life 62. Checks:
  22600 (hp 73, (1210, 4738)), 31800 (hp 80, (1024, 7136)), 38200 (hp 62).
- The card (`build/pc/cards/sr112-card-attack-unforged-win.mcd`) differs from the old one
  (`build/pc/cards/release-run-lhy7l96_-card-attack-unforged-win.mcd`) in life (+0x1CC, 11 -> 62) and the seal's seed and sum words
  (+0x170, +0x1B0, +0x1F0, +0x370, +0x1D30, +0x1EE0 blocks) only; play time and the map visit record are equal.
- All seven children (`route-cityhall_raid`, `route-car_heal_yass`, `route-road_stage10`, `card-cityhall-unforged-heal`,
  `attack-unforged-win-continue`, `cityhall-unforged-seven`, `cityhall-unforged-heal`) replay every state line identically from
  either card, rand_calls too (step 1; 5,203 to 59,073 lines each, 0 differ; ignored `build/pc/sr112/kold/*.jev` against
  `build/pc/sr112/knew/*.jev`): the Continue sets life from life_max. End place, Zenny, inventory, weapon and its energy, flags and
  chapter are equal.
- On the discarded first preamble (robot 1's cube from (563, 5786), Zenny 155) the same search found a win at 80 (a RIGHT+CROSS at
  32437 over the fan, hp 80 at 38200): the life is in reach, but only with Zenny 110 above the card's (not committed).

## P-S113: the attack win card's boss without a hit (m7-segroute113, not retired)

`card-attack-unforged-win` stays at 62 of 80 (+18): a win with no hit exists, but only by letting the boss's shots wear down two stage
pieces, which changes the card and its children. Scratch: ignored `build/pc/sr113/`; same presses below 31790 as P-S112.
- **The boss's attacks** (pool `Pool_class40_records` record b0; its record point stays (1024, 8448) while the body moves, so KITE's
  near/far distances are to that point; the shots' origins show the body): sub-mode 6 from 32000 lobs kind-1 shots from high
  (y about -650; P-S112's 10 hit at 32021); sub-mode 9 fires aimed streams, one kind-1 shot every 4 passes at y about -100 (P-S112's
  4 hits at 32076 and 32123); its 32 hits come when the body is on the player (32658 on one route, the mines landing beside him).
- **Tool fix** (`2221990f4`): a KITE leg with a `dodge` ended mid-fight, because a dodge step skipped the leg's own step and its
  "moved 1,500 units in one step" arrival rule compared with the point from before the dodge.
- **A no-hit win at 80** (`j1/r1/P32648_v04`): livewalk from 31790, a KITE with a dodge of kind-1 shots (r 500, side -1, near 1000,
  turn 150) for 230 steps (no fire), then the P-S112 KITE (near 800, far 900, turn 150), and one climbed LEFT+CROSS at 32648 (else a
  32 hit at 32658). The boss at life 0 at 33080, end at (-512, 6400) from 33347, hp 80 at 38199. Endpoint comparison: the whole
  replay `rp80/` against P-S112's `build/pc/sr112/rp62` (both captured before `units5` / `units6` / `wrcut` existed, so one schema:
  the `S` marker and 73 `key=value` tokens, 72 distinct keys, `flag521` twice): at 38199 they differ in hp (62 -> 80) and rand_calls (222689 -> 222521) only. **But** on this route (the no-hit route
  this search found; the search did not show that every no-hit route must) the dodging let the stream wear group 0's window records
  79 (32105..32117) and 82 (32129..32141) to d 0: the card saved at 38201 has their states cleared (+0x493, +0x494) and the stage 5
  unit count +0x1E2 at 2 (`docs/key-facts.md`). Children comparison: `build/pc/sr113/k80/*.jev` (step 1, from the 80 card) against
  P-S112's `build/pc/sr112/knew/*.jev`; only `k80` has the three new fields, so they differ on every line raw, and the comparison
  drops them and compares every other field, rand_calls included: `attack-unforged-win-continue` matches on all 5,201 lines, the
  other six first diverge in yaw at pass 10187 (`route-cityhall_raid` ends in stage 0 at (2822, -4833), not stage 6). Not committed.
- **The state line's `wrcut`** (`3a092a0cf`; contract narrowed by m7-segroute113fix, `7de432aad`) counts the pieces the save's walk
  would clear and store: only whole 16-record words before the index's terminator (Stage_idx_save_choices never stores the last, partial
  word), and only in gmode 3. `-1` when the stage has no valid group (checked first: stage 0 in gmode 0 reads `-1`, e.g. pass 4 of
  both fix probes); `-3` for a stage with a valid group outside gmode 3 (during the stage load the index is in place before its
  objects are, which read 31 on the intact route from 4973 to 5112); `-2` an index outside RAM: 0 on P-S112's route, 2 on the 80 win,
  3 on a 72 and a 76 win from other dodge legs (the 72's card differs at +0x492, +0x495 and +0x497 as well). Searches then scored
  `wrcut != 0` as a loss:
  - dodge-then-KITE sweeps from 31790 (`w150/`, `w250/`, 264 runs with two named records; `rs1/`, 112 random dodge legs with
    wrcut): best piece-safe wins 24 (7 hits), 40 (3 hits) and 46 (7 hits);
  - re-branching the 80 route's dodge at 32060 / 32080 / 32095 (`r80_*/`, 162 runs): best piece-safe win 20;
  - a climb from P-S112's route before its three hits with 32 one-press or short moves (`j4/`, 512 runs): nothing above 62;
  - a climb from the 40 win (`rs1/v043`, hits 32168, 32798, 33052) before its first two hits (`j5/`, 216 runs): no child better.
- Lever left: a dodge that steps across the stream without a piece behind the player (the pieces' points are not on the state
  line; adding them would let a dodge choose its side), or the boss's sub-mode-9 windows timed with jumps instead of steps.


## P-S114: the attack win card's boss with every piece kept (m7-segroute114, not retired)

`card-attack-unforged-win` stays at 62 of 80 (+18, save at 38201): the best win found that keeps every stage piece (`wrcut` 0) is 60.
Scratch: ignored `build/pc/sr114/`; the same card-attack card and presses below 31790 as P-S113 (`build/pc/sr113/pre31790.press`).
- **The pieces on the state line** (`95b94f331`): with `--jev-recs`, ` pieces=p<record>:x:z:d` lists each record the save would clear
  once worn down. In st05 area 1 there are 31 in group 0, read at pass 32161 of the 80 route (`build/pc/sr114/pc1/probe.log`, the
  step-20 trace: `S pass=32161 ... x=136 ... z=8756 ... pieces=...,p79:-1024:5632:0,...,p82:-2560:6144:0,...,p98:-3072:7424:35,...`,
  31 items; m7-segroute114fix: it was cited as 32160): none north of z 7424; west 79 (-1024, 5632), 82 (-2560, 6144), 98
  (-3072, 7424), 81, 90, 70, 71; east 94 (3584, 6912), 84, 73, 86, 95; more far to the south. On that line 79 and 82 read d 0 and 98
  reads 35. The same trace dates the wear: d 75 for all three at 5141, 79 at 0 by 32121, 82 by 32141, 98 at 35 by 32161.
- **Where the shots go**: sub-mode 9's stream starts at about (850..1130, 8190..8265) (first sight of each kind-1 shot,
  `sr113/w150/v107`). The model: a shot that misses flies on along the line from there through the player. The 80 route's position
  during the stream (m7-segroute114fix, every sample): `sr113/rpw/probe.log`'s 30 samples 32101..32159 (step 2) span **x -376..232,
  z 8020..9044** (`32101:-156,8020` ... `32113:-376,8404` ... `32133:-256,9044` ... `32153:232,8756` ... `32159:136,8756`); the coarse
  `sr114/pc1` samples 32101, 32121, 32141 span x -276..-116, z 8020..8852 (32161: 136, 8756). The player stood west of the origin, so
  the lines ran west, from a little south of west (z 8020) to west-north-west (z 9044). **Qualified** (m7-segroute114fix2: minima over the sampled
  route and interval): of the 120 straight lines from the origin box's four corners through the 30 samples, one passes within 40
  units of 98 (39.75, from (1130, 8265) through pass 32101); the nearest any comes to 79 is about 2,115 units and to 82 about 1,254
  (the disc distance of `keep_clear`, centres only). So the stream's timing matches the wear of all three (above), but the
  straight-line model explains at most 98: 79 and 82 were worn by shots that did not fly straight on from the first sight through the
  player, or the IDX a/c reading as world x/z is off for them (inferred, not measured). P-S112's route stood at
  x 876..1516, z 7379..7866 (32040..32200, `sr112/rp62`), south-south-east of the origin, and its pieces stayed whole.
- **livewalk `keep`** (`ab0a3a19d`): a leg's `keep` treats the line from the newest shot's first point through the player as the line
  of fire and keeps it off discs (`pts`, or one disc per not yet worn piece of `pieces=`: centre + `off` on both axes, radius `r`). It
  picks the dodge's side and, with no shot to dodge, steps across.
- Measured (score: life on a win, -200 when the last `wrcut` is not 0; livewalk from 31790 unless a parent is named):
  - `k1/` (32 random, keep for the whole fight): all died.
  - Climb from P-S112's route with random dodge+keep legs (`c1/`, round 1, 96 runs; stopped in round 2): best -190.
  - `h1/` (19): segroute113's `h150b/v032` dodge KITE plus keep. The control without keep gives 48 with wrcut 2, as in P-S113. With
    keep (pieces off 384, r 700, step 400, hold 4) it gives **20 with wrcut 0** (3 hits).
  - `r80k_32060/32080/32095` (54): the 80 route re-branched with the keep leg. Best intact win 40 (10 hits).
  - Climb `j1/` (594) from the `h1` 20 (a one-press leg, then the dodge+keep leg for n steps, then the P-S112 KITE): 24, then **52**
    (`r2/P32304_v06`, one 28 hit at 33204).
  - Climb `j2/` (140) at that hit: **60, wrcut 0** (`r1/P33180_v12`: RIGHT 12 at 33180). Replayed whole (`rp60/`, step 2, to
    33600): hits 32069, 32081, 32093, 32107, 32109 (sub-mode 9's stream, 4 each), hp 60, the boss gone, wrcut 0 at 33600.
  - Climb `j3/` (980) before those five hits, with steps and timed jumps (CROSS / direction+CROSS 8, 20 or 40 passes ahead of each
    hit): round 1 best 14, round 2 best 36. Every branch that dodged the stream lost more life later.
  - Climb `j4/` (468 in two rounds: 180 branches at 32057 from a parent scored -664 with 5 hits, then 288 at 32071; a one-press
    leg, then the dodge+keep leg): round 1 best 20 (`r1/P32057_v15`), round 2 best **44, wrcut 0** (`r2/P32071_v15`: CROSS 8 at
    32071, keep pieces off 384, r 900, step 400, hold 4; hits 32075 and 32381; its last pass 32981, stage 5 area 1, life 44;
    m7-segroute114fix2, from the segroute114fix review).
- Not committed: 60 < 62, so no card, press file or release entry changed and no child was re-rooted.
- Lever left: the five-hit 60 route's stream hits at 32069..32109, with the player south of the origin (m7-segroute114fix2:
  `rp60/probe.log`'s 21 samples in that window span x 622..1048, z 7591..7731, against the origin's 850..1130, 8190..8265; the
  80 route's x -376..232 above is a different route and window). A step that keeps the line south (between 79's and 84's bearings)
  or north of the origin, and does not end the fight's later positioning, has not been found.

## P-S117: the attack win card at 80, the boss with no hit (m7-segroute117, m7-segroute117fix; retired in m7-e7retire1)

**Retired (m7-e7retire1, user ruling 2026-11-19).** The live `pieces` wear may differ when the saved piece bytes match and every
child card replays. With that ruling the 80 route below is the card again (`config/pc_play_attack_unforged.press`, commit
`7497a55e3`, a revert of `c7eee75ee` with the header's passes corrected: RIGHT 8 at 32150, RIGHT+CROSS 8 at 32152). It saves at
38201 at 80 of 80 (was 62), so E7 is retired and its Continue gives +0. `tools/statecmp.py state old62/probe.log@38200
new80/probe.log@38200 --cards OLD.mcd NEW.mcd --children RESULTS.json --card card-attack-unforged-win` holds: hp, rand_calls and
pieces differ; the saved piece states (image +0x480..+0x127F) are equal; all 7 children pass in the tip's release check (figures
in the m7-e7retire1 report). m7-e7retire1fix: the card has its own press file, `config/pc_play_attack_unforged_win.press` (the
same presses; the twin `route-attack_unforged` keeps `config/pc_play_attack_unforged.press`), and the ruling now also needs each
child's release-check row to record NEW's sha256 as its start card (`start_card_sha256`), so a run of the old card grants nothing.
The children counted: 164 descendants of E7, plus E7, `card-attack` and the twin, 167 entries. The history below is the record
from before the ruling.


`card-attack-unforged-win` (`config/pc_play_attack_unforged.press`, from `card-attack`) saves at 62 of 80 (P-S112: three hits,
32021 -10, 32076 -4, 32123 -4). m7-segroute117 found a route that saves it at **80 of 80** (same save pass 38201), but
m7-segroute117fix reverted it (`c7eee75ee`): the 80 run's live stage-piece wear (`pieces`) differs from the 62 run's, and the
2026-11-17 state-identity rule allows only life, the save pass and `rand_calls` to differ. The card stays at 62 (E7 open) until the
user rules on that field. The search record follows. Scratch: ignored `build/pc/sr117/` (deleted at m7-segroute117's end) and
`build/pc/s117f/` (kept: both routes' press files and their per-pass probes).
- **Where the climb ran.** Locally, niced, 14 jobs. The orchestrator ruling of 2026-11-19 02:40
  (`.team/orch/carried-findings.md`) accepts that: live walker searches stay local until `routesearch.py` has a farm mode, which
  covers m7-segroute117, whose brief asked for a farm climb. The fix round's sweeps ran locally too (8 jobs).
- **The parent.** Every earlier climb (P-S112 `cj2`..`cj4`, P-S113 `j4`; about 2,000 runs) kept a child only when it beat 62.
  Of P-S113 `j4`'s 512 children six branched before 32021 and took neither of the first two hits; all six died later, so none was
  climbed. Their summary rows give the branch's live hits only (from the branch pass). Re-run (`sr117/sa`, `sb`, `sc`, one run
  each, the same pre press and parameters): `j4/r1/P31996_v01` (CROSS 8 at 31996, KITE near 800, far 900, turn 250) reproduces its
  hits 32180, 32360, 32682, 33056 and the boss at 0 (`foe` -1), the player at -4 at 33578; `P32011_v03` (LEFT+CROSS) 9 hits and
  `P32011_v05` (RIGHT+CROSS) 5 hits, both dead.
- **The climb** (`routesearch.py climb`; parent `sr117/sa/v000`, `--after 32130 --backs 10,30,70`, 48 variants: 24 one- or
  two-press SEQs (CROSS and direction+CROSS jumps, 12/24-pass steps, waits, L1/R1, R2+TRIANGLE, a step then a jump) times turn
  150/250, then the KITE near 800, far 900; score: life on a win with `wrcut` 0 and the boss at 0, else -1000 + last pass / 100 -
  boss life / 50): round 1, 528 executions at 11 branch points (479 distinct press scripts), 14 wins: **80** (`r1/P32150_v35`,
  turn 250: RIGHT down at 32150 and RIGHT+CROSS down at 32152, eight passes each; no hit, `wrcut` 0), 76, 48 x3, 44, 40 x3, ...;
  round 2 stopped (the 80 parent takes no hit after 32150).
- **The 80 route** (`build/pc/s117f/new80.press`; not committed): the presses below 31996 are P-S112's (its three climbed jumps at
  32080, 32108 and 32111 come after and are gone), then CROSS 8 at 31996, RIGHT 8 at 32150 and RIGHT+CROSS 8 at 32152, each
  followed by the KITE.
- **Probes** (m7-segroute117fix; `pc_game --jev-log ... --jev-from 20000 --jev-step 1 --jev-recs`, `--cd-timing cpu`, from the
  release check's `card-attack`): `build/pc/s117f/new80/probe.log` (the 80 route) and `build/pc/s117f/old62/probe.log` (P-S112's
  route, the press file at `f119961c8`). `routesearch.py hits --after 20000`: 80 route, 25561 only (robot 1), hp 80 at 38201; 62
  route, 25561, 32021, 32076 and 32123, hp 62 at 38201. In the 80 probe hp is 80 on all 1,135 lines from 31790 to 32924, and the
  boss record (`recs=b0:0:<life>`) first reads life -4 at pass 32921 (probe line 12923); the 62 route's boss first reads -52 at
  33008 (line 13010).
- **`pieces`.** `tools/statecmp.py state old62/probe.log@38200 new80/probe.log@38200`: 76 of 79 keys equal; hp 62 -> 80,
  rand_calls 222689 -> 223473 and `pieces` differ ("State identity: fails: pieces differs outside the allowed set"). At 32924
  and at 38200 the differing pieces are p29 (236 in the 62 run, 256 in the 80 run) and p79, p82, p94 (75 against 35) and p95 (75
  against 55). The 62 run's only wear after 20000 is p29 256 -> 236 at 32152; the 80 run's seven (20 each)
  are p94 at 32484 and 32486, p79 at 32504 and 32509, p95 at 32504 and p82 at 32517 and 32519. None reaches 0, so
  `wrcut` stays 0 and the save clears nothing: the card's piece states (+0x492..+0x497) and the stage 5 unit count (+0x1E2) are
  equal to the 62 card's, and its 113 differing bytes are life (+0x1CC) and the seal blocks (release check `run-758nv4it`).
- **The search for equal wear** (m7-segroute117fix, `build/pc/s117f/sw<P>/`, 128 executions): `routesearch.py sweep` from the 80
  route cut at 32150, 32420, 32460 and 32476, the 32 one-SEQ variants of P-S113 (`sr113/jvars2.json`) then the KITE, with
  `--jev-wrec 0:29,0:79,0:82,0:94,0:95` on the state line; score: a win with `wrcut` 0 and the boss at 0, 100 for life 80, plus 10
  per piece equal to the 62 run's. From 32420, 32460 and 32476 the best rows (life 80) keep the 80 run's wear (256, 35, 35, 35,
  55); from 32150 the closest win is 48 (`v006`/`v007`, DOWN+CROSS 8: p79, p82, p95 at 75, p94 at 35, p29 256) and no win at 80.
  The 80 route's branch does reach the target p29 wear: 14 of the 128 runs end with p29 below 256, seven of them at 236 (32150
  `v004` and `v030`, 32420 `v024`, 32476 `v008`, `v014`, `v022` and `v024`), but none of the 14 is a win under the score (each
  loses Mega Man's life or times out with the boss alive; the best, 32476 `v008`, ends at life 56 with `done` false). So the search
  found the wear but no qualifying win with it.
- **Question for the user:** may the live wear field `pieces` differ when the saved piece bytes match and the children replay? With
  a yes the 80 route comes back as m7-segroute117 recorded it (release check 10/10 at `f34664061`, `run-7q6qnoc4`).
- The closed-loop DODGE leg of m7-segroute115fix was not tried: this boss's record point stays at (1024, 8448) while its body
  moves (P-S113), so DODGE's line from the boss is not the threat, and its shot dodge is the kind-1 dodge P-S113/P-S114 searched.

## P-71: Energy Charge before the cardon arrival save (m7-pcplay71)

`card-earned-cardon-arrival-survey` (`config/pc_play_seg_cardon_earned_arrival.press`) saved at life 42 of 80, so its Continue
gave +38. m7-pcplay71 puts a detour into the leg in stage 12, before the door to stage 14:
- From 22500 a livewalk walk to the support car (the `shots=` kind-17 record) at (2965, 3740), TURN to yaw 2048, CIRCLE at 22998:
  SUPPORT (gmode 5) two passes later. Without the TURN the yaw was about 400 off and SUPPORT never opened.
- The woods-license leg's menu presses (Talk to Data, Energy Charge), shifted: life 80 at 25148, control back at 30924 (a new
  check, (3232, -1, 3424), yaw 0).
- Energy Charge also refills the special weapon's energy, a saved field. A walk back to (3096, 5199), yaw 2056, then 16
  R2+TRIANGLE presses 60 passes apart (31310 on) spend it back to the old 12.
- The old presses from 22752 follow, shifted +9548. Same end place, saved at 34667 at 80 of 80 (the old 25116 check is now 34664,
  with `sp_energy: 12`).
- State lines from 22752 to the save (2,368 aligned samples, old 22752-25119 against new 32300-34667, pass, life and rand_calls
  set aside): all 2,368 differ in the `cd` counter, 4 higher on the new run (34 against 38 at the start, 37 against 41 at the save;
  the detour's extra CD reads). `shots` differ in 227 (stage 12, old 22752-22978), x (3096 against 3100) and yaw (2050 against
  2056) in 27 (stage 12, before the door's auto-walk). `recs` and every other field match. Evidence: ignored
  `build/pc/p71/ca-base1/probe.log` (old) and `build/pc/p71/sp9548/probe.log` (new).
- None of these is in the saved card: it differs from the old one only in life (+0x1CC, 42 → 80), play time and the save seal (the
  rand-seeded words). The child `card-earned-cardon-chapter4-survey` replays all 32,636 state lines identically (rand too) from the
  new card. The live-only differences stand by the orchestrator's ruling of 2026-11-17 (they may differ when the card differs only
  in the allowed bytes and every child replays identically).

## P-71: the chapter-4 survey card stays at life 46 (m7-pcplay71)

`card-earned-cardon-chapter4-survey` (`config/pc_play_seg_cardon_earned_keys.press`) takes four hits in stage 14 (11045, 11149,
14291, 27869) and one pickup (27729): life 46, Continue +34. Its leg never leaves stage 14, and its end place (656, -481, 2848),
yaw 3052, is the spot where the chapter-4 talk is started with CIRCLE, not a door spawn. A detour works up to the heal:
- From the area-0 spawn (30201): the stage-14 exit at (-3137, 2813), yaw 2132 (a CROSS jump onto the step at x -2840 first), the
  exit prompt, stage 12, the chapter-3 car at (3231, 3790) (CIRCLE from (3070, 3526) at yaw 2390), and Energy Charge: life 80.
  27 R2+TRIANGLE presses spend the special energy back to 5. The stage-12 door brings the player back to stage 14 at (-3179, 2816).
- It fails at the talk spot. The old leg reaches x 656 by a diagonal walk from the area 1 → 0 door spawn. The way back from stage
  12 comes from the west, and every walk or press stands on 687, 655 or 623 (a 32-unit grid one unit off). The area 0 → 1 door
  did not open from area 0 (CIRCLE at (-768, 1856), yaw 0), so the old spawn cannot be reached again either.
