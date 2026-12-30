# Playthrough notes: Chapters 4-7: Lake Jyun, the takeoff and the air-battle joins

Part of the route notes split out of `docs/pc-playthrough.md` (milestone table, problems list, how to
reproduce, story order) on 2026-11-13. Sections keep their original order and text.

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

`st0b/effects_and_shots.c:func_80116728` selects the boat encounter: chapter must be 5 and 0x1d clear;
0x1b clear selects the first waves, 0x1b set/0x1c clear selects the transition, and both set select
the later encounter. Thus boarding after repair without 0x1b/0x1c is the first fight. The PC wave
route sets 0x1b at pass 25859 and starts scene 0x21 at 25860; neither 0x1d nor the later completion
0x1f was earned. `st0b/stage_start_step.c:Stg_stage_start_step`'s stage handler targets stage 20 / entry 0,
(256,-1,-29440), yaw 0 after the boat finish. Corridor probes from that later spawn died or stalled;
no corridor traversal is registered as a milestone.

The A6/A7 scene-trigger questions in lane3's pending `pc-ahead.md` update are partly resolved. In area 4, the key interaction
is the type-0x5001, parameter-0x8001 trigger near (-256,0,256); the marker at (-256,-220,768) is not
the interaction point. At (-256,-97,321), yaw 48, the player's forward probe reaches that trigger;
CIRCLE with the three key flags 0x531..0x533 sets completion 0x27. That flag was not forged.
`st14/stage_entry_and_scene_25.c:func_80100580` then waits for 0x27, starts scene 0x25, waits for its position trigger,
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
0x606/0x607/0x608 represent at least one/two/three keys (`st14/stage_objects.c`,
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
activates area-1/2 transfer handlers (`st14/stage_entry_and_scene_25.c`, `func_801003F4`, table
0x80114FB8, handlers `Stg_area_start_transition_0_on_flag_7B0_1`/`_2`); chapter 5 permits these chest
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
Note: ignored `build/pc/play/segroute11/wave-attribution/` and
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
0x1E set and `equipment: lake_boat_jump` ([recipe](../pc-ahead.md#the-lake-and-lake_boat-recipes-forged-m7-segroute11-r1)).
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
[the equipment notes](../pc-ahead.md#the-lake-and-lake_boat-recipes-forged-m7-segroute11-r1).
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

Retired by P-S48; P-S51 also retires the enclosing `seg_flutter_clozer` recipe entry. Historical reproduction:
run `make release-check`; it formerly regenerated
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

#### Chapter 4 → 7 from one card: lane1's connected file, then lane3's takeoff (m7-pcplay31)

Lane1 is paused, so lane6 took its chapter-4 → 6 step. **Lane1's route on the current code:** `seg_lake_connected_card` and
`seg_lake_connected` pass every checkpoint through 78000 (chapter 6/6) on this branch, whose `src/` and `include/` equal master's at
`2a01ff2a1`. The same-card Redux window 10380..10420 still first differs at pass **10393** (x/z PC 770/581, Redux 738/613; 29 of 41 lines
differ), the value lane1 recorded. No PC stop or wrong behaviour was found, so no PC fix was needed.

**Which forged items the inputs need.** Lane1's `lake_boat_jump` card was replayed with one item removed at a time, using the
same input file. That file records one adaptive policy as fixed inputs, so this shows what *these* inputs need, not what a new
recording could do without:

| Removed from `lake_boat_jump` | Result with lane1's inputs |
| --- | --- |
| life item 0x523 (max life 96 → 80) | **not needed**: every checkpoint position, chapter 6/6 at 78000, end HP 34 instead of 50 |
| parts 0x505/0x512/0x514 and the third slot | game over (stage 0) at pass ≈24200, in the first boat battle |
| special weapon slot 13 (levels 3/3/3/0, armed) | game over at pass 36859, in the second boat battle (both are won by 40000 with it) |
| damage cut 0x53A..0x53C | game over at pass ≈67700, at the ruins boss |
| Jump Springs 0x521 and +0x16B bit 0 | stuck in the ruins (stage 20) from pass 42068: the raised platforms |

The special weapon's file is one more CD read on each stage load. Without it, lane1's CD-anchored presses stall at pass 5078.
That run therefore used a private copy of the file whose anchors were re-counted against the baseline's state-event log.
**Forge cut:** only the life item. The new preset `lake_boat_jump_nolife` (`tools/pc/story_card.py`) is `lake_boat_jump` without it.
**Historical forge boundary (pcplay31).** At that recording, these inputs still needed forged parts, special weapon,
damage cut and Springs; Cardon 3 → 4 and the Spring Set floor had not been reached. **Superseded in part by P-S46/P-S48:**
P-S46 earns Cardon's finish/yellow refractor and the Spring Set; P-S48 develops/enables Springs and wins both boats on the
inherited uptown parts with the earned Splash Mine, without the recipe's 0x512 or Shining Laser. The inherited uptown loadout
and earlier story forges remain disclosed below. This does not establish that pcplay31's unchanged inputs work without its recipe.

**Onward: 6 → 7 on the same run.** Lane1's file ends on the boat deck at stage 11 / area 2, (-512,-257,-625). That is the place
where lane1's older `pc_play_seg_lake_return.press` ends, and lane3's `pc_play_seg_lake_takeoff.press` (segroute19) extends that
older file by 169 presses: Wily's boat to the workshop, its side door to the support car at stage 8 / area 0, then Roll's
destination 2 and the takeoff. `config/pc_play_seg_lake_takeoff_join.press` (171 presses) carries those 169 over to the
connected run with three changes:
- the CD anchors move from read 41 to 160 (the same stage-11 load; +119 for the later reads), with the first press at pass 78010;
- one `L1,37` turn comes first, because lane1 ends at yaw 2044 and lane3's file starts at yaw 0 (this turn gives yaw 4088);
- one extra `UP,6` goes before the stage-13 side door, because this run walks 26 units short there (x -1686 against -1712).

The start card `seg_lake_takeoff_join_card` is lane1's chapter-4 recipe with `lake_boat_jump_nolife`. It adds lane3's disclosed
earlier-story gaps from `seg_lake_takeoff_card`: 0x528 (yellow refractor, Cardon's reward), 0x53D and the parked car (8, 0).
It forges no key, victory, boss or chapter-6 flag. It leaves out 0x1F, which lane3's card also sets: with 0x1F, lane1's inputs
leave the Lake for stage 13 after the first boat battle (pass ≈28260). The 0x528/0x53D/car forge does not change the connected
part, whose checkpoint positions are unchanged.

`seg_lake_takeoff_join` replays the connected file unchanged and then this file, and checks:

| Pass | State (PC) |
| --- | --- |
| 29000 / 40000 | lane1's positions; chapter 5 then 6/6; HP 80 |
| 41000 .. 67498 | lane1's ruins positions; keys, gate and boss as in lane1's run; HP 80 → 72 |
| 78000 | stage 11 / area 2, (-512,-257,-625), HP 34 |
| 87700 | stage 27 / area 6, window 46, (-64,-1,192), yaw 2048, HP 34, **chapter 7/7**: lane3's takeoff endpoint |

Retired by P-S48; P-S51 also retires the enclosing `seg_flutter_clozer` recipe entry. Current handoff: `card-lake-chained-chapter7`.

**Historical card lane3's 6 → 8 started from:** `seg_lake_takeoff_join_card` with `seg_lake_takeoff_join`. That replaces the
forged chapter-6 `seg_lake_takeoff_card` (keys, 0x1F and stage 20 / entry 4 forged) with chapter 4 → 7 by inputs. 7 → 8, the
air battle, is still joined separately (P-S19.2).

**Redux.** One same-card window for the new file, 10380..10420 on `seg_lake_takeoff_join_card`: DIFFERENT, first at pass **10393** (same through 10392; x/z PC 770/581, Redux 738/613; 29 of 41 lines differ), the same as lane1's card. The prefix is lane1's
file, so the 10393 difference above (P-S1.3, assigned to the timing tasks) applies to it, and the takeoff part is PC-only, like
`seg_lake_takeoff`.

Cards, probe logs and the private variant files stay under `build/pc/p31/` (ignored).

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

### Lake takeoff and air battle (m7-segroute19-r1)

Both new recordings were made on lane3 after freeze `5785c71dd`, with PC CPU CD timing. Times and buttons are the only new recording data committed. No game C, PC runtime, timing, card-forger, input-runner or release YAML change was needed. The earlier segroute17 review notes 1–4 were committed first as `segroute17 review notes`; note 5 belongs to the orchestrator.

**6 → 7, with the prior-story gaps retained.** `config/pc_play_seg_lake_takeoff.press` has 2266 CD-relative presses. Its first 2097 presses are exactly lane1's `pc_play_seg_lake_return.press` (m7-segroute11's frozen boss/return recording). The extension takes Wily's boat back to the workshop, enters the front door, leaves through the second inside side door, walks to the support car at stage 8 / area 0 and selects Roll with menu choice 0. Roll's destination-2 result enters stage 24 / area 0 and scene `30`; its finish transfers to stage 27 / area 6. This earns the launch, rather than forging its reward or finish flags.

The card is still an artificial chapter-6 start. Generate `segroute19-lake-car-base.mcd` with New Game inputs `cd:9+400 START`, `cd:9+700 CROSS`, save `pass:8000` slot 0, `--save-stage 20 --save-entry 4 --save-pos=-256,-1,400,2048 --save-car 8,0`, through frame 8100 (generator CD timing off). Then run `tools/pc/story_card.py` with `--chapter 6 --equipment maingate --set-flag 0x1e --set-flag 0x1f --set-flag 0x531 --set-flag 0x532 --set-flag 0x533 --set-flag 0x521 --player-byte 0x16b=1 --set-flag 0x528 --set-flag 0x53d`, producing ignored `build/pc/segroute19/lake-car-prior.mcd`. The first flags/loadout reproduce lane1's Lake recipe. `528`, `53D`, and the active parked car are additional earlier-story gaps: the available Lake card does not earn them. `528` also supplies the dependent flags that `story_card.set_flag` models from the game's grant logic. The Lake controller parks the already-active car at stage 8 / area 0; the car record is near `(-6368,-1025,1664)`. The earlier forest NPC walk was neither this car nor a launch route.

Both cards pass their save checksums. The Lake start has `27/41/50/529/54/55/2EB` clear. Passive PC reads at the end confirm those flags set, chapter pair 7/7 and `2A` clear. Thus the red refractor `529`, return flag `54`, launch flags `55/2EB` and chapter increment are input-earned; the keys, loadout, chapter-6 entry and earlier support prerequisites remain forged. This is not a New Game-to-launch proof or a continuous natural chapter-4-to-7 recording.

Same-card Redux was replayed through pass 34000 and **misses the launch bound**. The first cross-backend state difference is pass 11146 (same through 11145): `txt` PC 1390443 / Redux 1390448. The first difference outside text is pass 11155: player Y -1 / -51, with text also different. Of 34000 state pairs, 22781 differ. Redux ends at stage 0 / window 39, `(0,0,0)`, yaw 0, HP 0, game mode 9 (game over), actor mode 0, random calls 28262, errors=midpass=0. Its last watch at 33960 has chapter pair 0/0, `529` set, and `50/54/55/2EB` clear. It never reaches the launch. CD anchors after 30 are not reached. Keep this as a **PC-only launch recording**. The brief assigns this play-phase class, including the older PC-NPC/Redux-miss return, to swfix **m7-cardframe3**; it is cited here without investigating or changing timing.

**7 → 8, the fight and its win condition.** `config/pc_play_seg_air_battle_win.press` contains 2208 CD-relative presses. In `src/ovl/st17/stage_entry_and_health_hits.c`, area-3 controller `func_80100778:131` starts `34`, then starts `35/36/37` on `605/606/607`. The fight defends the Flutter through five small flyers, a multipart large ship, and a final large foe. In `air_battle_timeline.c`, `func_8011552C` / `func_801166C8` require all five low death-mask bits; `func_80115780` and `func_80115A24` wait for the large foe's `f0C==1`. Each phase also requires `func_80116900` (Flutter life `D_800C1B6C>0`). Killing only the attackers while losing the Flutter is not a win. `Stg_spawn_linked_records` (st17) creates the later large-pool foes with selectors `12` and `0F`. The multipart hit handling is in `point_actors_shots.c`; the final foe's initialization/hit/death sequence is in `orbit_actor.c`. `func_8011A574:817–850` finishes scene `37`, restores the player, sets `2A`, increments, and transfers to stage 27 / area 8 at `(112,-1,216)`, yaw 3072.

The recording uses R2+SQUARE for the five flyers, then L1/R1 with SQUARE without R2 to aim at the multipart ship, then an R2+L1+TRIANGLE sweep for the last foe. CROSS advances messages. The live recording used six-pass decisions and `--jev-foe-sel 0x32,0x27,0x4f,0x12,0xf` for pool-16 tracking; that option tracks the small flyers, not the later large-pool records. The later passes used `--jev-foe` HUD tracking, whose observed maxima were 5184 and 2048. First PC live samples with `605/606` set were 10992/18374; transfer to stage 27 / area 8 first appeared at 23420. These are sample bounds, not exact instruction-write times.

Its separate `air.mcd` uses the same `--equipment maingate` loadout as the Lake recipe and is generated from `segroute19-air-base.mcd`: the same New Game/save timings, `--save-stage 23 --save-entry 3 --save-pos=0,-1,0,0`, then `story_card.py --chapter 7 --equipment maingate`. This supplies the chapter-7 air-battle entry and late equipment; it does not connect the takeoff endpoint to the fight. The loadout supplies attack parts `502/505/514`, third slot `526`, life item `523` (96 max HP), damage-cut flags `53A..53C` and special slot 13 at levels 3/3/3/0, armed with full energy. No `605/606/607/2A`, boss life, death bit or chapter 8 is forged. Passive PC endpoint reads confirm chapter 8/8 and `2A` set; the temporary phase flags clear during unload.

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


### Bounded Cardon finish and takeoff join audit (m7-segroute21-r1)

Lane3 now owns these milestone registrations while lane1 is paused. The segroute19 review notes were applied first: the Lake press header has the complete base-card recipe, the private decoder is explicitly uncommitted, and the air card is described as the same maingate loadout as Lake. No game C, PC runtime or timing change was needed.

**P-S19.2 remains open.** The verified air-entry gate is in stage 22 (`st16/flight_transition.c`, `func_80100C84`, case 10): chapter 7 and flag `21` request stage 23 / area 3, starting the `34` → `35` → `36` → `37` sequence described above. Otherwise it requests Flutter stage 27 / area 6. This is a stage-22 scene exit, not a demonstrated direct exit from the stage-24 takeoff. In Flutter, `st1b/flutter_story_scenes.c` starts scene `56` when `21` is set and `33` is clear, then sets `33`; its scene handler transfers to area 7, not the battle.

A private takeoff replay with additionally forged flag `21` reached area 7 at `(193,-1,-257)`, yaw 0, HP 84 by pass 55000, without reaching stage 23. From the unchanged takeoff card, a private walk first entered area 8 at pass 35272, at `(80,-1,384)`, yaw 0, HP 84. Thus area 8 alone does not prove victory or entry to the battle. A further room walk stopped at `(479,-1,399)` without reaching the intended NPC. No continuous 6 → 8 route or new join recording is claimed. These diagnostic attempts remain ignored.

**Cardon 3 → pending 4, with pickup supplied.** No lane6 route endpoint was available. `config/pc_play_seg_cardon_yellow_finish.press` contains six Continue/menu presses and ends at pass 12000. Generate a fresh New Game card using `cd:9+400 START`, `cd:9+700 CROSS`, frame limit 8100, CD timing off, save at `pass:8000` slot 0, `--save-stage 14 --save-entry 0 --save-pos=-3179,-385,2816,0`. Forge it with `story_card.py --chapter 3 --equipment maingate --set-flag 0x43 --set-flag 0x1e`. Door prerequisite `43`, refractor-collected flag `1E`, chapter 3, position and equipment are supplied gaps. Neither reward `528` nor chapter 4 is forged.

The controller `st0e/stage_entry_and_cutscene.c`, `func_80100370`, selects scene `19` for this chapter/area with those prerequisites. `func_80100870` grants `528`; `Game_advance_pending_chapter` increments the pending chapter byte. The automatic scene finish reaches stage/area/window 14/0/33, `(-3179,-418,2816)`, yaw 2048, HP 96, game mode 3 / actor mode 13, errors=midpass=0. Passive PC endpoint reads confirm current/pending chapter **3/4** and `528` set. This is a bounded automatic reward/scene finish, not a controllable chapter-4 endpoint, natural pickup, or three-key route. The unmodified chapter-3 start remained blocked by the door prerequisite; a separate supplied-three-key pickup attempt did not earn the collected flag. The natural chapter-3 route and the exit that adopts pending chapter 4 remain open.

**Release registrations.** `config/release_milestones.yaml` adds six entries: `seg_lake_takeoff_card`, `seg_lake_takeoff`, `seg_air_battle_card`, `seg_air_battle_win`, `seg_cardon_yellow_card`, and `seg_cardon_yellow_finish`. Each route uses its own freshly generated card and the disclosed forge. The two segroute19 endpoint facts are unchanged; Lake takeoff remains PC-only and its pass-11146 Redux difference stays assigned to **m7-cardframe3**, without reinvestigation. Cardon checks its pose, HP, stage/area/window and modes; chapter/reward evidence is a separate passive read, not a YAML assertion. The runner now accepts validated named equipment and saved player-selector bytes so it can reproduce the existing Lake card instead of silently weakening that recipe. Tool tests cover those options and invalid specifications.

Reproduce all registrations with `make release-check`. Reproduce the new endpoint with `tools/pc/jev_play.py replay config/pc_play_seg_cardon_yellow_finish.press --backend pc --card1 CARD --cd-timing cpu --end-pass 12000 --from-pass 1 --step 1 --out build/pc/segroute21/cardon-pc`. Use the same card/file/end with `--backend redux --redux /home/chris/MML1/bin/pcsx-redux/pcsx-redux --compare build/pc/segroute21/cardon-pc/probe.log` for its single paired comparison. Cards, snapshots, decoders, raw logs and watches remain ignored under `build/pc/segroute21/`.

### segroute21 review notes (m7-segroute23-r1)

The Cardon finish header now identifies its hand-written Continue/menu inputs and
the revision used for replay. Its fresh-card flags use decimal YAML values, as
the neighboring Lake recipe does (67 = 0x43, 30 = 0x1e).

The earlier lane3 Lake-waves failure used `seg_lake_cardon_card`, HP 80 and input
hash `d75afab20b6c0f77d16ffd07ddeaaf7c6768167ce8492894ea5a4df7d846121f`.
The current lane1 entry, inspected read-only in MML1-farmhits, instead uses
`seg_lake_boatwin_card`, HP 96 and hash
`eab7503e16ae6f2318e2e45d7bc19be8c17b258c154536579478410ea5d88997`.
That replacement is absent from this unmerged lane3 tip. The lane3 failure does
not establish a regression in that newer entry; the lane-tip farm/release check
remains the orchestrator's integration check. No lane1 entry is changed here.

### Natural Cardon and bounded air-join second look (m7-segroute23-r1)

**Cardon remains open.** This attempt supplied chapter 3 and a stage-14 / area-0
start, but supplied no flags, keys, pickup or equipment. The fresh New Game card
recipe is the segroute21 recipe above with `--save-pos=-5376,-769,4736,0` (the
stage-9 entrance side), then only `story_card.py --chapter 3`. Continue uses the
six menu presses in `pc_play_seg_cardon_yellow_finish.press`. Private waypoint
probes start at pass 6000, step 6, with the existing doorroute walker; the final
probe waits 500 decisions, approaches (-5376,2867), then attempts the first key
at (-6905,2867). At pass 14000 it remains in 14/0/33 at (-3039,-385,2081), yaw 0,
HP 80, game mode 3 / actor mode 0, without a missing-function stop. Passive reads
show current/pending chapter 3/3; flags `1E`, `43`, `528`, `52E`, `52F`, `530`,
`608`, `609`, `60A`, `60B` clear, with door lock `7E3` set. Earlier bounded
approaches from the final-room pose also failed to collect a key. These are
failed access probes, not evidence that the game cannot reach those places.
No new route file or milestone is promoted.

The own-game spawn table `D_801107D4` identifies the area-0 key at
(-6905,-1169,2867), selector 1, and area-1 key at (-5108,-401,-319), selector 2.
`st0e/ruins_actors.c`, `Stg_step_cardon_interaction_prompt`, grants `52F`, `52E` or `530` for
selectors 1, 2 or 3 after interaction. `func_8010C6B4` in
`switches_and_objects.c` counts these three owned keys into `609`/`60A`/`60B`.
`Stg_step_cardon_interaction_prompt` in `ruins_actors.c` also sets the first clear one of
`609`/`60A`/`60B` directly in state 0; the counter is not their only producer.
The refractor handler `func_8010B9D0` places its child at (1278,-598,2816),
waits for `60B` and the accepted message choice, then shrinks it and sets `1E`.
The chapter-3 controller `func_80100370` locks slot 3 while `43` is clear,
unlocks it after `43`, and subsequently waits for `1E` before scene `19`.
The input path to the keys, third-key encounter and natural producer of `43`
are still unproven here. Scene `19`'s existing reward/pending-chapter observation
does not close them. Main's `Game_entry_state` copies pending `b53` into current
`b52` only in the stage-install path with `spawn->flag15 == 0`; no input exit
that adopts chapter 4 was demonstrated.

**P-S19.2: exact earlier gate, still no continuous route.** Scene `37` is the
finale, not the battle-entry trigger. In stage 23, `st17/stage_entry_and_health_hits.c`,
`func_80100778`, starts scene `34`, then waits successively for flags
`605`, `606`, `607` to start `35`, `36`, `37`. The third battle phase sets
`607` in `st17/air_battle_timeline.c`, `func_80115A24`; it is not a Flutter
area-entry flag. The verified earlier battle-entry condition remains stage
22's `func_80100C84`, case 10: current chapter 7 **and flag `21`** request
stage 23 / area 3; otherwise Flutter 27 / area 6.

The missing transition out of Flutter has a more precise condition now.
Own-game `st1b`'s area-6 spawn list (`Flutter_entry_spawn_lists[6]`) contains a kind-C0,
selector-1C record with variant `f03=1`. Scratch table `Flutter_pool_C0_handlers[0x1C]`
selects `func_8010C3EC` (`route_tiles_refill.c`). In state 0 that record waits for
`Flutter_stage16_exit_flags[1]`, flag **`604`**. Its other variant waits for `649`.
After the message mask `D_80098A58 & 0x08000000` clears, then the unidentified globals
`Fade_timer == 0 && D_80098788 == 0`, it requests stage 22 / area 0
(area 2 for variant 0). Thus the area-6 `604` event, followed by the stage-22
chapter/`21` condition, is the demonstrated code chain to test. The retained
segroute21 hallway/area-8 walks did not demonstrate that event or the join;
no additional open-ended walk or new air route is promoted in this second look.
No isolated PC wrong behaviour was established, so there is no runtime fix.

**Lake provenance.** At inspection, master `9f129090e74b79a0b2c32a713e4c612881b0e528`
still has the older HP-80 `seg_lake_cardon_card` waves entry, as does this lane.
Lane1 `9e3e780f86adc895c12c453da69b48137981915b` has the HP-96
`seg_lake_boatwin_card` replacement described in the review notes above.
These are distinct revisions and recipes. Testing this unmerged lane does not
test lane1's replacement; it must be tested after integration. Lane1 was read
only. Private probes, passive reads and table decoders remain ignored under
`build/pc/segroute23/`; no card, snapshot or disc bytes are committed.

### Takeoff flag writers and bounded input check (m7-segroute24-r1)

**P-S19.2 remains open.** The unchanged Lake takeoff recipe reaches 27/6,
chapter 7/7, at pass 34000. Passive reads there show flags `21`, `33`, `44`,
`4C`, `604`, `649` and `1F0` clear; `1FF` is set. The loaded message bank is
`ST03_06.MSG` from `ST03_06.BIN`: its payload equals the PC's message storage
at `STAGE_MSG_DATA` (0x80153000). It is not the `ST03_FF.MSG` packaged in
`ST1B_00.BIN`/`ST1B_00B.BIN`. Bank presence and a command in it do not prove
that an input has executed that command.

The writer search covered main and st18 (workshop), st1b (Flutter), st16
(stage 22), their flag arguments and data tables, and their packaged messages.
There is no fixed C setter of `604`, `649` or `21` in those overlays. Main's
`func_8001DA8C(n)` writes the requested flag; its item dependants do not supply
these three. `Moji_cmd_9A_sce_flag_set` forwards the following little-endian
halfword to it. Save loading can restore flags, but is not an earned event.
`Flutter_stage16_exit_flags = {649,604}` in st1b is a **reader** table, not a setter.
The relevant authored paths are:

| Flag | Writer / event | Area and condition; measured reach |
| --- | --- | --- |
| `604` | st0a `func_8010E254`, enemy state 3 | Stage 10, chapter-1 woods fight: `26` -> scene `14` -> `604` -> `10` -> scene `15`. This is lane6 m7-pcplay17's mapping, cited without re-derivation; its input route is still open. `604` is reused between events, not a unique Flutter story flag. |
| `604` | Shared `ST03_06.MSG`, entry `17`, command offset `860` | Static dialogue path: entry `14` -> menu `15`, cursor 2 -> `17`; entry `17` requires `1F0`, otherwise redirects to `28`. Cursor 0 at its confirmation continues to the setter. This is a candidate in the active bank; execution by Flutter input was **not** demonstrated. |
| `649` | Shared `ST03_06.MSG`, entry `20`, command offset `9A8` | Entry `1E` -> menu `1F`, cursor 2 -> `20`, then confirmation cursor 0. No `1F0` test in `20`. No input execution demonstrated. |
| `21` | st13 `func_801139E8`, scene `38`, step 5 | Stage 19 / area 2 controller `func_801006DC`: `7B0` clear, `21` clear, then `4C` to unlock slot 2, then `44` to start scene `38`. Step 5 waits for `Fade_timer == 0` and script completion or `func_8001DE84()`. It sets `21`; the final fade requests stage **18 / area 0**, not stage 24. Chapter 7's area-2 handler table includes this controller; this is not established as a different-chapter-only writer. |

Message entry numbers and offsets above are hexadecimal. The bank's entry
starts are `14:569`, `15:758`, `17:7F1`, `1E:886`, `1F:8E7`, `20:948`.
The branch and choice interpretations follow main's `Moji_cmd_9C_sce_flag_branch`
and `Moji_cmd_97_choice_select`, not just a byte-pattern hit. The packaged
st18/st16 messages are dummy banks; st1b's packaged FF bank contains no 9A
setter for these three flags. This scoped census does not claim that the
reused temporary flag `604` has no setters elsewhere in the game.

A further static prerequisite is in `ST03_07.MSG`: entry `30` (offset `10FC`)
checks `1F0`, then cursor 1 selects entry `32`, whose cursor 1 selects `34`;
entry `34` sets `1F0` at offset `1476`. The chapter-7 area-7 spawn list
`Flutter_scene_07_area_07_spawns` creates a kind-25, subselector-1 actor with message entry `30`.
It starts at (1160,-1,236), but walks: the passive read at pass 36640 finds it
at (688,-1,236). Thus the spawn coordinate is not an interaction position at
an arbitrary later pass. The active area-7 bank was verified as `ST03_07.MSG`.

**Bounded input result.** From the unchanged takeoff card and full takeoff
press prefix, the targeted area-6 approaches ended at (-64,-1,253), HP 84,
without opening a message. A check from the original (-64,-1,192), yaw 2048
pose also opened none, ending at pass 36310 in 27/6, HP 84. The existing
hallway door path followed by an approach to the area-7 spawn coordinate
ended at pass 36640 in 27/7 at (1057,-1,271), yaw 3056, HP 84. That input
opened entry `21` of the area-7 bank (a nearby door), not the candidate NPC
menu. A subsequent bounded approach toward the observed actor position
ended at pass 38410, (671,-1,212), yaw 1016, HP 84, without a message.
At the pass-36640 passive endpoint, `1F0`, `21`, `604` and `649` remain clear.
These failed approaches do not establish that the writers are unreachable.

The exact unclosed chain remains: execute the appropriate dialogue event,
then area-6 `func_8010C3EC` variant 1 sees `604`, waits for the message mask
and unidentified globals described above, and requests 22/0. Stage 22's
`func_80100C84` case 10 enters 23/3 only with chapter 7 **and `21`**;
otherwise it returns to 27/6. Variant 0's `649` instead requests 22/2.
No input route to scene `38`, to those dialogue setters, or through the
stage-22 battle-entry gate was demonstrated. No additional flags or chapter
were forged. No isolated PC stop or wrong behaviour was established.

No new press file or milestone is promoted, and no new Redux comparison is
claimed. The existing takeoff pass-11146 difference remains assigned to
m7-cardframe3. The separate air-battle survey remains separate. Lane6's
chapter-1 findings are in its read-only `.team/m7-pcplay17-r1-report.md`
and its `docs/pc-playthrough.md`, "1 -> 2"; they do not supply `21` or close
this join. Decoder scripts, probes and passive reads stay ignored under
`build/pc/segroute24/`; only semantic facts are recorded here.

### Flutter join after release integration (m7-segroute26-r1)

Master's release routes and tools are merged with the six existing lane3
registrations: takeoff, air-battle victory and bounded Cardon finish, each with
its generated card. The combined manifest contains 164 unique entries. The
master Lake wave recipe supersedes the older failing recipe described above;
this integration does not claim that the earlier recording passed.

Two further input attempts start from the unchanged takeoff recording and
`build/pc/segroute19/lake-car-prior.mcd`, retaining its disclosed survey forges.
No further flag, chapter, equipment or RAM change is made. A closer approach
to `(-60,250)` followed by yaw 2048 / CIRCLE ends at pass 46822, stage 27 /
area 6, `(-64,-1,253)`, yaw 2048, HP 84, random calls 57683. It observes no
choice question and makes no transfer. A side approach via `(160,180)` toward
`(160,380)` fails to reach the second waypoint; at pass 45000 it remains in
27/6 at `(169,-1,137)`, yaw 2048, HP 84, random calls 57655. Its intended
north-side interaction is not executed. Both runs end normally with
errors=midpass=0 and game/actor modes 3/0.

These are failed walking/interaction attempts, not proof that the dialogue
writers are unreachable. No new press file or milestone is registered, and
no new Redux comparison is warranted. The existing takeoff first difference
at pass 11146 stays with m7-cardframe3. P-S19.2 (604/649 and the flag-21 join),
the continuous chapter 6-to-8 path and natural Cardon remain open. No PC stop
or incorrect behaviour was isolated and no runtime or timing change is made.
Private inputs and logs remain ignored under `build/pc/segroute26/`.

### P-S48 — Cardon chapter 4 through Lake takeoff to chapter 7 on the chained card (m7-segroute48-r1)

This continuation starts from `card-cardon-chapter4`, the P-S46 Forest-to-Cardon chain copy, with no save override or RAM edit.
It inherits the attack-boss flag/loadout and woods-604 forges disclosed in P-S46; this task adds none. Continue restores HP96
and enters stage14/area0 `(656,-481,2848)`, yaw3052, chapter4/4. The Lake recipe starts at stage13/area0, so the unchanged
connected inputs already differ on Continue and remain in Cardon through12000. A fresh continuation is required.

The continuation visits Roll in Forest12/0, earns 0x53D, develops the input-earned Spring Set (0x56C/0x5EC, chest0x445), then
enables Jump Springs (0x521; Player_work+0x16B bit0). It crosses Forest/town/Uptown to Lake. Its parts are 0x502/505/514,
slots3/6/21, buster levels7/2/2/1, with the inherited third slot0x526, life0x523/max96 and damage cut0x53A..53C/selector3.
Those remain upstream forges. The recipe's 0x512 and Shining Laser0x4CD/slot13/levels3/3/3/0/full energy are absent and
unearned. Splash Mine0x4CB/slot11 was earned upstream. Cardon supplies chapter4, 0x1E and yellow refractor0x528 by inputs;
this continuation supplies 0x53D and Springs. Saved raw zenny is75 at image+0x184; no zenny is added. The car starts parked12/0;
a passive read during this continuation shows it parked8/0. No car bytes are overridden.

The recording reaches Lake at33400 and adapts workshop/boat inputs to this state. First boarding is56874. First victory and
return to shore are69810 (player88, boat1260/2048); second victory is80138 (player88, boat112/2048), chapter6/6 on stage11/area2,
`(-512,-257,-768)`, yaw2048. The entrance lift reaches stage20/area0 at83642. Boat victories are input-earned. The failed
no-Springs branch and the failed reuse of the laser firing pattern with Splash Mine are separate surveys, not spliced into this run.

One same-card Redux comparison covers the unchanged prefix7900..11000: all3101 state lines are SAME through11000.
There is no state first difference in that window. PC/Redux PNG hashes differ; no pixel, full-route, audio or RAM identity is
claimed. The full-input environment exceeded its limit before Redux launch, so the identical634-press prefix was used for
the single comparison. No second comparison of this file was run. The later Lake continuation begins after this compared prefix.


The corrected second-chest contact is `(-5248,-769,-6388)`, yaw1024. At93454 the
chain has keys0x531/0x532 and counts0x606/0x607, but not the third key/count,
gate, boss activation/death or red refractor. Reusing the successful recipe's
next inputs with global passes shifted+42660 earns the third count0x608 at97570,
stage20/area2 `(7427,-769,-6406)`, yaw3088, HP48. Physical state (stage/area,
position, yaw, message/ask/selection/text/stun) matches886 sampled lines from
actual93454..98764 against recipe50794..56104. The first physical difference is
98770/recipe56110: y/z are actual-233/-23937 versus recipe-148/-24145 during a
door transfer. Life already differs; this is not a strict all-state SAME claim.

At107650 a passive own-PC read verifies all three keys0x531..533, counts0x606..608,
gate0x27, boss-active0x41 and red0x529 set; boss-death0x50 remains clear.
The red refractor is therefore already earned before the fight, not awarded by
the later death. The copied recipe fight dies at109576 with enemy788 HP left.
An adapted buster/strafe/jump fight instead kills the boss at108918, with player40
and enemy0, then enemy-1 at108966. At114000 the player is stage20/area4
`(1860,-470,-6503)`, yaw1344, HP40, chapter6/6, message0; a separate passive read
confirms0x27/41/50/529/531/532/533/606/607/608 all set. These reads and logs stay
under ignored `build/pc/segroute48/`.

The return inputs were adapted to carried health and positions. Copying the
recipe return dies at117150 in stage20/area0 near `(-33,-45,-24097)`, HP0.
The adapted corridor traversal avoids that ambush. The first ambush is passed with40 HP, then the next corridor costs11. Both flaps
are opened at their collision-wall contacts, and the recipe lift suffix shifted
+46298 is replayed from118302, `(247,-1,-29135)`, yaw8. The player reaches the deck
at118992 with29 HP; the copied takeoff CD anchors shifted+25 then reach stage27/area6
at132960, chapter7/7. At133998: `(-64,-1,192)`, yaw2048, HP29, mode3/message0.
This is the existing takeoff endpoint's pose and chapter with different carried
health (recipe34) and input-earned provenance. It is not all-state identity.

The new release milestone `seg_lake_chained` starts from `card-cardon-chapter4`;
its file is `config/pc_play_seg_lake_chained.press`. It introduces no forge.
It produces `card-lake-chained-chapter7`: saves133999 and finishes134000,
`chain: copy`, no stage/entry/position/chapter/flag/equipment/car override. Own-game
save succeeds with result0. The local card SHA-256 is
`6511a97af983df0a2eca18dfa7069395ee17ccf899d633ad1a7d6b0d6e0a63bf`.
Continue restores29 to96; this is game behavior, not a health edit.

The complete lane6 `seg_flutter_clozer` inputs are then replayed on that card,
rebased87700→8000 after Continue, in `config/pc_play_seg_flutter_clozer_chained.press`.
The carried state already differs at the first sample7900: HP96 vs recipe34,
flags0/4=1 vs0 and rand-call count58 vs272008; initial position/yaw agree.
Physical state agrees443 samples through10552 (recipe90252); first difference10558
(recipe90258) is actual x/z847/138 vs931/211. At10756/recipe90456, the expected NPC
talk is absent: actual `(847,-1,164)`, msg0 vs recipe`(1062,-1,246)`, msg1. This is
an observed missed contact, not an identified RNG or game bug. The copied route
later talks to Roll without0x1F0 and ends17700 at stage27/area6 `(-40,-1,253)`,
yaw2048, HP96, msg1, txt1390313, chapter7/7. Passive PC reads confirm0x1F0 and0x604
clear. It has not reached Clozer. The new release milestone
`seg_flutter_clozer_chained` records that bounded first-difference endpoint.

Retired registrations: `seg_lake_connected_card`, its sole consumer
`seg_lake_connected`, and `seg_lake_takeoff_join`, whose chapter7 endpoint is now
replaced by this chain. Their input files remain as historical controls and inputs
to `seg_flutter_clozer`. Its unreplaced complete Clozer endpoint still needs
`seg_lake_takeoff_join_card`, so that disclosed recipe producer and its consumer
remain registered. Other isolated Lake recipes retain their existing consumers.
There are210 entries. Lane6's next actual-card Clozer recording should start from
`card-lake-chained-chapter7`, not forge another chapter7 seed.

Against the connected recipe the first difference is already Continue at8000,
stage14/area0 instead of13/0. At the second-victory join the actual80138 and
recipe40000 positions agree, but actual HP88/mode11 differs from HP96/mode13.
An unchanged ruins suffix shifted CD+25/pass+40502 preserves the initial physical
route through82658; at82664 (recipe42162), actual stun1/knockback is
`(358,-1,-27141)`, yaw2176, against recipe`(256,-1,-27121)`, yaw2048, stun0.
Takeoff's carried yellow0x528, earned Roll0x53D, red0x529 and observed park8/0
are now present. The chapter7 join is reached and saved. The open item is lane6's Clozer adaptation:
walking-NPC contact/0x1F0, then Roll's0x604 question and the Flutter flight.
The second new file has its own single same-card Redux comparison: all962 presses,
end17700, completed626s. Strict first difference8044 (same through8038) is only
rand_calls, PC62 vs Redux61; first difference outside that count is14446,
x PC-232 vs Redux-264. In total546/1634 compared state lines differ. Redux ends
stage27/area6 `(-72,-1,143)`, yaw2048, HP96, chapter7/7, msg1, txt1390313,
errors0/midpass0; PC ends`(-40,-1,253)`. Both remain in Roll dialogue. Redux end
picture SHA1 is`0b9f59ca6af6870c7a215fc17183bd917e0a032c`; no pixel identity is
claimed. No retry. Evidence: `build/pc/segroute48/clozer-{chained,redux}/probe.log`.
No game/runtime change or PC bug fix is claimed. Private movement failures and
deaths are bounded routing failures, not evidence of emulator disagreement.

The bounded recording's normalized SHA-256 (`pressscript.format_script`, min_hold=1) is
`699fd4c8a652da5a356fc2cebd5f14ea9009c35822ff3c2ff913d6f0231822cd`.
The release checker generates its own `card-cardon-chapter4` dependency and replays the complete file;
a local reproduction with the already generated source card is:

```sh
.venv/bin/python tools/pc/jev_play.py replay config/pc_play_seg_lake_chained.press --backend pc --cd-timing cpu --card1 build/pc/cards/release-run-uolfwld3-card-cardon-chapter4.mcd --from-pass 7900 --step 6 --end-pass 133998 --out build/pc/segroute48/replay-chain --timeout 1000
```

The bounded Clozer comparison file's normalized SHA-256 (min_hold=1) is
`8ae7f2b7f6afb5094a2b6bbd16d85019e26d3b2b6cd21455cb0d4602e566e3ae`.
Reproduce its PC endpoint using the generated chapter7 card:

```sh
.venv/bin/python tools/pc/jev_play.py replay config/pc_play_seg_flutter_clozer_chained.press --backend pc --cd-timing cpu --card1 build/pc/cards/segroute48-lake-chained-chapter7.mcd --from-pass 7900 --step 6 --end-pass 17700 --out build/pc/segroute48/replay-clozer --timeout 900
```

### P-S67 — HP80 earned-loadout survey reaches takeoff

The segroute65 Cardon handoff now continues by input through Forest Roll's SUPPORT
conversation, Jump Springs development/enabling and Lake return. The new
`card-lake-earned-takeoff-survey` copies its parent without new overrides; it keeps
only the disclosed Woods0x604 survey ancestry. It saves chapter4/4 at34003,
Lake13/0 `(-1664,-129,1376)`, yaw3072, HP48/max80. Yellow0x528 and shrine0x1E were
already earned in the parent; Roll0x53D and Jump Springs0x521 are earned here.

`seg_lake_earned_boat1` then clears the first boat encounter and returns to shore
at43812, `(1800,-129,-40)`, yaw0, HP80, chapter5/5. Wily's repair reached chapter5
before combat. The retained boat has136/2048 HP; bounded second-battle trials lose
it, so no Clozer arrival or replacement of `seg_lake_takeoff_join_card` is claimed.
All existing IDs/endpoints remain. The earned takeoff loadout remains Power Raiser β /
Turbo Charger β, buster1/1/0/0, Splash Mine11 and380z, rather than the recipe loadout.

[Detailed provenance, complete flag differences and Redux limits](../pc-playthrough-segroute67.md).
Both files finish their PC replays; the single Redux attempt for each truncates
around7929, before either complete leg. No game/runtime fix was made.

### P-S71 — Life96, keys, Lake victory and Clozer

Six new copy-chain cards buy Life96 and the buster pair, win the second boat
fight, collect531/532/533, and reach stage20/area4 `(-223,-97,321)`, HP96,
with completion27 and red529 earned. They inherit the Woods604 forge via
`card-earned-road-604-survey`; no new forge is added. Existing endpoints remain.
A seventh leg wins the Lake boss, saving at stage20/area4
`(-123,-1,-8376)`, HP32, with death50 set. Return to the surface, takeoff and the
Clozer area5 are reached by two more legs. Three further legs retain the
ordinary area9 checkpoint, first Clozer key535 and generator49. A thirteenth
leg earns raised Guidance563 and returns to landed Flutter, HP64. Active Buster
and the roof route remain open. All new PC files finish; each
single Redux attempt stops before Continue, so the new route has no full PS1
acceptance. [Purchases, damage source, card legs and evidence](../pc-playthrough-segroute71.md).

### P-70: Energy Charge at the Machine Buster's support-car visit (m7-pcplay70)

`card-lake-earned-machine-buster` took its three hits (11600, 15922, 19726; life 56) before the Uptown support car, where the leg
does Roll's Item Development and Change Weapon (20480 to 25642). m7-pcplay70 adds Data's Energy Charge to that same visit: at the
last "who to talk to" (25466) DOWN to Data, Energy Charge (life 80 at 25672), back, then Leave (26208). The old presses after
25560 follow, shifted +648 (+644, +646, +652 and +656 move the player off the old path in stage 5: the walk's phase matters).
The 1,028 samples after the car match the old run in every field but life; same end place (stage 4, (-3584, -1, 3072), yaw 2048)
at 28344. The card differs only in life (56 → 80) and play time. The child `card-lake-earned-mb-ruins` replays 20,848 of 20,848
state lines identically; its card differs only in play time. The heal adds no CD read (the cd counter moves only on the Leave).

### P-71: takeoff-survey walks the stage-8 road clear of the traffic cars (m7-pcplay71)

`card-lake-earned-takeoff-survey` (`config/pc_play_seg_lake_earned_takeoff.press`) saved at life 48 of 80 (Continue +32). The four
hits are kind-4 traffic cars on the stage-8 road (the old walk runs along z -512), 8 each. m7-pcplay71 cuts the leg at 32176,
just after the stage-8 arrival, and walks it with livewalk along z -150, then by (-3062, -461), (-4215, 15), (-5298, 743) and
(-6128, 1583) to the door spot (-7135, 2276), TURN to yaw 1064: there at 32884 (a new check) with no hit. The old presses from the
door CIRCLE (33394) follow, shifted -506. Same end place (stage 13, (-1664, -129, 1376), yaw 3072), saved at 33497 at 80 of 80.
State lines from the door CIRCLE to the save (610 aligned samples, old 33394-34003 against new 32888-33497, pass, life and
rand_calls set aside): 522 differ, all in live-only fields. `recs` (actor records) differ in 522 (6 in stage 8, 516 in stage 13),
at the save too: f0 x 902 against 905, f3 x -180 against -306. `shots` differ in 125 (old 33394-33518). z (2263 against 2276) and
yaw (1080 against 1064) differ in 6, before the transition. Evidence: ignored `build/pc/p71/ts-base1/probe.log` (old) and
`build/pc/p71/tsd-506/probe.log` (new). None of these is in the saved card: it differs only in life (+0x1CC, 48 → 80), play time
and the save seal. They stand by the orchestrator's ruling of 2026-11-17 (live-only fields may differ when the card differs only in
the allowed bytes and every child replays identically). The child (`seg_lake_earned_boat1`, `card-lake-earned-boat1-won-survey`) replays all 43,812 state lines
identically from it.

### P-S115: the Machine Buster boss-won leg, a fight with fewer hits (m7-segroute115, m7-segroute115fix; not retired)
E6's last join: `card-lake-earned-mb-boss-won` saved at 16 of 80 (the Continue gave +64). No card change here; retired by P-S118 below (80 of 80). The search and the lever:
- **Hit list** (the press file replayed from the gate card): two 32-point hits from the boss (kind 23, life 2048), 12957 (its rush,
  sub-mode 2) and 14563 (its jump, sub-mode 6); nothing else hits. The boss's life is first 0 at 15535
  (`foe_dead(23)`, as in every winning sweep row).
- Evidence: /home/chris/MML1-lane3/build/pc/s115/base2/probe.log passes 10800-16000: hits=2 hp@15999=16 zenny_raw@15999=28
- **The end place is a jump's landing, not set by the scene:** the press at 15580 (RIGHT+L1+CROSS) jumps; the player lands at 15603 on
  (-123, -1, -8376), yaw 2384, and stands there to the save. It is no wall or corner stop: the same leg with its presses cut at the
  boss's death + 19 (the cut replay `build/pc/s115/t0`: last press 15552, cutoff 15554) ends at (-1079, -1, -8066), yaw 2708. A fight that differs must re-land that exact point and yaw, or the takeoff
  leg starts elsewhere (state identity, 11-17: place must match).
- **Search** (`routesearch.py sweep`, a press-edit runner: a direction, jump, strafe-off, fire-off or delay window edited into the
  leg's own presses, the rest kept; after the boss's death the presses are cut 19 passes on), 2,202 executions from the gate card
  (1,315 distinct press scripts: the first climb's 352 runs repeat the second climb's first four sweeps byte for byte, and some
  edits give the same presses):
  round 1, 401 short edits 8-128 passes before each hit; round 2, 313 edits across 10880-12930; round 3, 168 evasive moves of 40-90
  passes before each hit; then two branch-before-each-hit climbs (15 sweeps of 88): the first by the first hit's pass, the second by
  the boss's damage before the first hit.
- **Results:** each hit can be stepped out of (12957 by LEFT+L1 or DOWN+L1 for 40-90 passes from 12877-12917; the 14563 jump
  likewise), but no edit keeps the fight's damage: the open-loop presses after a dodge stop hitting the boss, or take new hits (a third
  hit is a death). Of the 2,202, none wins with fewer than two hits: in rounds 1, 2 and 3, 2, 7 and 2 candidates keep exactly
  two hits and still do not win, and the rest of the non-winners take three or four. Best: a climb chain (dir LEFT+L1 12897 60, dir LEFT 13629 90 strafe
  off, a 40-pass pause at 14993, dir LEFT+L1 15685 90) takes no hit to 16000, the boss at 1048 of 2048 (1000 of its damage dealt); that is round 3's retained no-hit best (8 zero-hit
  rows there), and climb rounds 4-6 reach the same 1048 only after a hit (no zero-hit row).
- Evidence: /home/chris/MML1-lane3/build/pc/s115/climb2/r3p1/v055/probe.log passes 10800-16000: hits=0 hp@15999=80
- **Lever left:** from that no-hit chain (or from the 12957 dodge), a closed-loop fight for the boss's other 1048 (about 27 buster
  hits of 40): the walker's DODGE/FIGHT acts lost every earlier try (m7-pcplay72/73), so a fighter that locks and fires while it
  steps out of sub-modes 2 and 6. The leg's frames and save pass then move (allowed), and after the kill a closed-loop re-landing of
  (-123, -1, -8376) yaw 2384 is needed (no stop pins it; the m7-pcplay76 wall-sync method, from the z -8159 edge the original slides
  along, is the first thing to try). Or, from m7-pcplay73, the splice held on +0x1D2 (a question for the user).
- **m7-segroute115fix: the closed-loop fight is won with no hit; the re-landing is not.** From the no-hit chain cut at 15870
  (`routesearch.py cut`; uncut, the old presses play over the live ones), a `routesearch.py beam` of the walker's DODGE act in
  200-pass slices (step 4, kept only with life 80; score: the boss's lowest life) kills the boss at 21374 with no hit and life 80.
  What works: no R2 (while R2 is held the d-pad does not walk and the shots fly low, y about -105, under the weak spot); a strafe
  with CROSS held 10-16 passes, then SQUAREs near the jump's apex (shots at y about -600 hit; 40 a hit). The terminal slice
  (`build/pc/s115f/b2/s21270/b2_03/cand.json`, the kill at 21374) is RIGHT+L1: RIGHT+L1+CROSS 12, then RIGHT+L1+SQUARE shots;
  of the chain's 28 slices from 15870, 20 strafe RIGHT+L1, 4 LEFT+R1 (s16870, s17070, s18870, s20670, each 40 off the boss), 1
  RIGHT alone and 3 stand still; no slice uses RIGHT+R1. The fight's presses, cut at 21378, replay open-loop from the gate card
  to the same kill.
- Evidence: /home/chris/MML1-lane3/build/pc/s115f/winrep/probe.log passes 10800-21398: hits=0 hp@21374=80
- **Search, fight:** 1,118 executions, 1,077 distinct press scripts (repeats: the same presses from different params; pre-sweeps fire1/fire2 17 each, orb1 12, jf1 16, cyc1 16, two controls;
  a first beam with R2 lock-on stopped after 72, it dealt no damage; the second beam 966 over 31 slices). A gap in
  `routesearch.py beam`: a goal candidate whose route ends early (the run stops after the kill) is not counted alive and is dropped;
  the win was read from its `cand.json`.
- **Search placement:** both searches ran locally (niced, 8 jobs), not on the farm: `tools/pc/routesearch.py` has no farm mode
  (a live run needs the walker beside the game). The orchestrator's ruling of 2026-11-19 01:00 (`.team/orch/carried-findings.md`,
  "2026-11-19 01:00 orchestrator ruling") accepts this local run in place of the assigned farm search; the review reproduced it
  from the retained inputs.
- **Search, re-landing:** 780 executions, 773 distinct press scripts, with an open-loop tail runner (no walker: the walker taps CROSS while a
  message is up, and a tap during message 16 jumps). The walk back reaches the z -8159 rail at rest (-888, -8159) yaw 2520 by
  21456; ten RIGHT taps and an L1/R1 turn pair sync on the corner (-33, -8399) at yaw 2384 exactly (the x -33 wall and the z
  -8399 wall). From rest each tap's move is fixed (UP hold 4 +111 z, UP+RIGHT +72, DOWN -79 x, DOWN+LEFT -153; even hold 1 moves
  to the wall), so the 23 above the z -8399 wall is finer than any single tap. Distance is the search's score,
  |x+123| + |z+8376| (+ |y+1|) + |yaw-2384|. Closest: (-112, -1, -8371) yaw 2384 at pass 21760, x 11 and z 5 off (16, no hit;
  `build/pc/s115f/move2/v120/cand.json`); exact x: (-123, -8399) yaw 2384 (z 23 off; `move4/v062/script.txt`); also (-115,
  -8367) (17; `move3/v011`). Those folders keep the script and the end pose only; the tails' life and message state samples
  were not kept, so no life or message claim is made for them.
- **Left:** z +23 off the bottom wall at x -123 (a slide along the slanted wall, or a move landing from a jump), or a save at the
  new end place (a moved takeoff start is a question for the user: state identity keeps the place). No card, press or manifest change.

### P-S118: the boss-won end place re-landed by air-tapped jumps (m7-segroute118; card-lake-earned-mb-boss-won at 80 of 80)
E6's last join retired: `card-lake-earned-mb-boss-won` now saves at 80 of 80 (Continue +0, was +64) on its own press file,
`config/pc_play_seg_lake_earned_mb_boss_won.press` (the survey entry `card-lake-earned-life-boss-won-survey` keeps the old shared one).
- **Route:** m7-segroute115fix's no-hit fight (the boss dead at 21374, life 80) and walk back to the z -8159 rail (rest by 21456),
  the corner sync (ten RIGHT taps, L1 10 / R1 6: (-33, -8399) yaw 2384), DOWN 5 to (-128, -8399), then four jumps, each CROSS 1
  with one d-pad tap of 1 pass N passes after the takeoff: DOWN at 14 (along the wall), UP at 8, LEFT at 18, DOWN at 18. It lands on
  (-123, -1, -8376) yaw 2384 by 21860 and stands there; card at 22000, end check at 21998 (was 15998 / 15996).
- Evidence: /home/chris/MML1-lane3/build/pc/s118/p5/v089/probe.log passes 10800-22100: hits=0 hp@21998=80
- **The lever:** CROSS alone jumps straight up (no move); a d-pad tap during the jump gives the player a velocity that lasts to
  the landing, so the step shrinks with the delay: from (-128, -8399) UP+LEFT at 7..11 moves z +35, +32, +28, +25, +22, UP at 7..11
  z +24, +22, +20, +17, +15, and a tap at 18-19 moves 0-3. Steps do not add exactly (sub-unit carry: a combination that sums to +23
  from one start lands 1-3 off from another), so the search swept combinations against many wall starts. A tap together with CROSS
  (UP+CROSS etc.) or 1 pass after it does not move; yaw stays 2384 through every jump and tap (no L1/R1 needed after the sync).
- **Search** (open-loop tail runner, `routesearch.py sweep` with a `cmd` runner: the fight-and-rail press file
  `build/pc/s115f/win/rail21456.press`, then a list of [buttons, hold, gap] from 21460; score as P-S115's, |x+123| + |z+8376| +
  |y+1| + |yaw-2384|): 347 executions, 344 distinct press scripts, in six sweeps: t0 the corner-sync replay (1); p1 single walk
  taps and jumps from (-128, -8399) (66); p2 air-tap delays and three wall starts (30); p3 two-jump z combinations (46); p4 four
  combinations against 21 wall starts (84; best (-123, -8374), 2 off); p5 an additional correction jump from each of the six selected starts (120: 20 three-jump, 80 four-jump and 20 five-jump tails): v089
  exact, five more at 1 off. All ran locally, niced, 8 jobs (the 2026-11-19 01:00 ruling: live searches stay local).
- **State identity** (`tools/statecmp.py state build/pc/s115/base2/probe.log@15997 build/pc/s118/p5/v089/probe.log@21998
  --drop foe`; `foe` is the runner's foe-record field, absent from the old capture): 76 of 79 shared fields equal; differ (3): pass
  15997 -> 21998, hp 16 -> 80, rand_calls 6668 -> 6750; `pieces`, `recs`, `shots`, flags, Zenny, place and yaw equal. Identity holds.
- **Closure** (m7-segroute118fix, on the merged tree with master's generated chain table): E6's owner removed from
  `config/release_chain_table.yaml`, `tools/pc/chain_table.py --write`, then `--check`: "chain_table: ok: the release-chain table
  matches the manifest". Live totals: 38 links, 0 forges, 36 of 37 cards at full life; row 2 (+18) the only refill.
- **Release check** on the changed chain (`--config build/pc/s118/rc/sub.yaml`: the 17 ancestors from New Game, boss-won and its 51
  descendants, 69 entries): 69/69 PASS (`build/pc/release-check/run-g5ui0ee7/results.json` at 12b927e68); the children replay
  unchanged from the new card (the Continue gave the old card +64 to 80; the new one starts at 80).
