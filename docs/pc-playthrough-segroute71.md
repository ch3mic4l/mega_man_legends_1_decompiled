# P-S71: Life96, three Lake keys, boss victory and Clozer on the earned-loadout branch

The retained PC chain buys a Life Gauge, wins the second boat fight, collects all
three Lake keys, earns the red refractor, wins the Lake boss and takes off for Clozer. These are survey continuations: every parent still inherits the
Woods flag **0x604 forge via `card-earned-road-604-survey`**. There is no new forge,
position override, inventory grant or equipment override. Existing IDs and end
places remain registered.

## Purchases and measured budget

The new `life_ruins` input file starts from `card-lake-earned-boat1-won-survey`,
with max life80 and380z. The Junk Shop in Market stage4/area1 buys the earned
Motor0x55E for1280z and Blumebear Parts0x55B for320z: wallet1980z. Buying the
Life Gauge0x523 for500z raises current/max life to96 and leaves1480z at pass24808.
Power Raiser0x509 costs860z and Range Booster0x50A costs520z; both are bought by
pass25096, leaving100z (`zenny_raw=10`). They are equipped by35688, giving
buster attack/energy/range/rapid **2/1/2/0**, parts10/11/0. Old parts0x50D/0x50F
remain owned.

The observed next Life Gauge price is1000z at max96 (the later max112 tier is
3000z, from lane6's decoded shop notes). The observed canteen price is650z and
the damage cut price9500z. The retained purchases leave100z; the old two parts'
observed resale offers total80z, insufficient for any of those additions. This
is a measured budget for this route, not a claim that further pickups or enemy
refractors cannot fund them. Additional money chests were located in owned stage
spawn records, but their rewards were not collected in this recording. Clozer
ground combat collects enemy refractors: the later area9 checkpoint carries
850z, up from100z. This money is not in the earlier area5 card.

The new boat attempt ends with player96 and boat524/2048 at49368. The lift is
approached from the shore, with short Circle presses; the saved entrance endpoint
is stage20/area0 `(256,-34,-29440)`, yaw2048. No old second-victory endpoint was
replaced.

## Retained legs and card chain

All filenames below have prefix `config/pc_play_seg_lake_earned_` and suffix
`.press`. All IDs have prefix `card-lake-earned-` and suffix `-survey`. Each card
uses `chain: copy`, one normal slot-0 save, and no overrides. Continue restores
current life to96 between legs. Chapter/current pending chapter is6/6 through
the boss, then7/7 after takeoff. World coordinates are `(x,y,z)`.

| File stem / ID middle | Parent ID middle | Full replay end pass | Stage/area, position, yaw | HP | Save / final check |
| --- | --- | --- | --- | --- | --- |
| `life_ruins` / `life-ruins` | `boat1-won` | 52500 | 20/0, `(256,-34,-29440)`,2048 | 96 | 52498 /52496 |
| `life_key1` / `life-key1` | `life-ruins` | 12622 | 20/1, `(-5831,-769,-15627)`,1084 | 66 | 12620 /12616 |
| `life_key2` / `life-key2` | `life-key1` | 11792 | 20/2, `(-5290,-769,-6416)`,1048 | 48 | 11790 /11788 |
| `life_key2_home` / `life-key2-home` | `life-key2` | 9402 | 20/1, `(1280,-769,-11168)`,0 | 96 | 9400 /9396 |
| `life_key3` / `life-key3` | `life-key2-home` | 11902 | 20/2, `(7344,-769,-6392)`,3048 | 48 | 11900 /11896 |
| `life_gate` / `life-gate` | `life-key3` | 24116 | 20/4, `(-223,-97,321)`,12 | 96 | 24114 /24112 |
| `life_boss_won` / `life-boss-won` | `life-gate` | 16000 | 20/4, `(-123,-1,-8376)`,2384 | 32 | 15998 /15996 |
| `life_takeoff` / `life-takeoff` | `life-boss-won` | 41000 | 27/6, `(-64,-1,192)`,2048 | 16 | 40998 /40996 |
| `life_clozer_area5` / `life-clozer-area5` | `life-takeoff` | 26736 | 19/5, `(-4864,-769,-1184)`,2048 | 96 | 26735 /26732 |
| `life_clozer_area9` / `life-clozer-area9` | `life-clozer-area5` | 8280 | 19/9, `(-4352,-1153,-800)`,0 | 56 | 8279 /8276 |
| `life_clozer_key535` / `life-clozer-key535` | `life-clozer-area9` | 8870 | 19/8, `(-6200,-1,781)`,1048 | 16 | 8868 /8864 |
| `life_clozer_generator` / `life-clozer-generator` | `life-clozer-key535` | 7334 | 19/8, `(-41,-1,833)`,3048 | 96 | 7332 /7328 |
| `life_clozer_guidance_flutter` / `life-clozer-guidance-flutter` | `life-clozer-generator` | 14800 | 19/11, `(-424,-1,-192)`,2048 | 64 | 14798 /14796 |

The key1 card generation intentionally uses `press_count: 560`: the full file has
561 presses, but save12620 exits before that pass's final Circle down. The whole
file is separately replayed through12622. All other scripts are replayed whole
for their card saves. The key2 return save waits until room initialization is
stable; an earlier scratch save during transfer resumed at the default room
position and was discarded.

Key1 is item0x531 / count0x606; key2 is0x532 /0x607; key3 is0x533 /0x608. The west
room2 pit needs a forward jump after turning west: strafing alone falls short.
The east return uses the south room2 door back to room1, then the east approach.
Short jump and shooting segments cross the guarded approaches. For the final
pedestal, a ledge hang at y-209 is insufficient: climb/jump onto the top at y-97,
face north and choose the first Circle question option. Passive PC reads at the
actual input pass24112 confirm keys531/532/533, counts605/606/607/608, completion27
and red529 all1; boss activation41 and death50 are0. Evidence:
`build/pc/segroute71/life-gate-verified/{read.gdb,facts.json,probe.log}`. The release
checker directly asserts the available count flags, endpoint, HP, wallet and
loadout;27/529 are additional passive mechanism evidence.

## What dealt32 damage

The old earned entrance trial's collision at pass13320 writes `0x04000020` to the
player's hit word. Its source is pool `D_8009F108`, slot4, actor `0x800A0008`,
selector03, attack substate0x0A (`f0A=1`), position `(-3202,-385,-21917)`.
The collision pair links `actor+0x33C`; its registered damage is `0x04880020`,
against player pair `0x800B5338`. `Player_hit_react` consumes it at13321, and the
next state has HP80→48. A similar write at13304 is ignored during invulnerability.
This is the close attack registered by st14 `func_80105E20` in
`text_801011D4.c` and selected by `func_8010770C` in `text_80106850.c`.
The separate selector23 projectile at11727 carries40 damage (`0x08000028`).

Room1 also has a distinct48-point hit: pass8142, selector3D, slot6 at
`0x800A0788`, substate4, source `actor+0x368`, registered `0x05080030`.
Consumption8143 produces HP80→32. The retained key routes survive those rooms;
no damage reduction or fabricated invulnerability was added. Corrected passive
traces record both the debugger frame counter and the actual jev input pass;
they agree for these damage events:
`build/pc/segroute71/{subgate,next}-sources-correct/events.jsonl`.

## Boss and continuation limits

The gate card reaches the boss at pass10856, area4 `(-306,-1,-3654)`, HP96,
boss2048. Separate ground jumps and airborne Square fire with rightward orbit
reduce damage. Longer airborne Cross holds, a leftward dodge at14540, and a
short forward move at14940 complete the winning recording. The boss disappears
at15584 with player32. The full file ends16000 at `(-123,-1,-8376)`, yaw2384;
the normal save is15998. Passive input-pass15996 reads confirm activation41,
death50, completion27, red529 and all three key/count flags set, max life96.
Evidence: `build/pc/segroute71/life-boss-won/script.txt` and
`life-boss-verified/facts.json`. The release probe asserts endpoint, HP and
loadout; death50 is separate passive evidence. No emulator defect was isolated
and no game C or `src/pc` fix was made.

The successful return crosses room3 and climbs room2 via the central x1280
steps at y-1, -385 and -769. The room1 wall near z-18127 is a door opened with
Circle. The return through area0 ends at the lift with HP16. Owned PC floor-query
maps in `build/pc/segroute71/map-{east,center}/grid.json` informed the search;
`life-takeoff-direct/script.txt` records the actual successful inputs. At the
lower lift tile `(216,-34,-29486)`, yaw2056, choose option0 to ascend. Continue
through the surface and takeoff in one recording: a scratch save on the surface
resumed the previous underground checkpoint and was discarded. The chapter7
save at40998 resumes correctly and reaches Clozer with the existing lane3 flight
and console inputs. Those previously committed lane3 bodies are reused, including
the console tail's documented historical lane6 provenance; no current lane6
files were copied. Clozer console endpoint: stage19/area2, HP96; passive input-pass20196 confirms
4C=1 (`life-clozer-console-verified/facts.json`). The old area3 combat recording dies with this loadout. Live KITE near900/far1600,
turn650, held Square and aim60 clears all four selector37 guards; the west door
and area3 door4 lead to area5 at26712, HP96. Save26735 waits for step2 and preserves the initialized entrance; Continue
resumes at the west entrance with HP96. The earlier26722 scratch save was
discarded because room initialization had not finished.
Waiting to26998 lets the fresh area5 guards hit and knock the player away; that
late scratch card was discarded.

A separate scratch route from the key3 card opens the Joint Plug chest at
`(256,-769,-3840)` from its north side, player `(251,-769,-3961)`, yaw2048.
It needs jumps down from the surrounding y-385 lip. The native image shows the
reward; passive input-pass13796 reads confirm570 and457 set. Evidence:
`build/pc/segroute71/life-joint-verified/facts.json`, `chest-look.png` and
`life-jointnear/script.txt`. This branch is not registered as a new milestone or
part of the retained gate card; it has not returned to Roll or developed526.

Lane6's read-only Clozer method was inspected: use its generator49/lift route,
raised west walkway, Guidance Unit563 development to Active Buster4C8, break the
area6 panel, grab the rim to the roof, then clear generator53 and approach the
raised area8 key536 walkway. No lane6 files were copied. The new branch reaches Clozer, its console and area5. The ordinary area9
checkpoint heals96; alternating jump holds on the ramps, then the upper door
and west area8 chest earn key535 at HP16. Plain walking and early turn variants
die to40-point hits. The next leg crosses ground area8 and activates generator49 at HP96. Passive
input-pass7328 confirms49/535=1 and534/536/53/563/4C8=0;
`life-clozer-generator-verified/facts.json`. The next retained leg reaches the raised walk and returns to Flutter.

The final continuous leg starts from the generator card. It descends area9,
returns through ground area5 around the central platform via `(256,1800)` and
`(-500,1800)`, takes the powered area4 lift, and crosses area3's west local door
to the raised area5 chest. Circle facing2048 from `(-5312,-416)` earns Guidance
Unit563 at input-pass11284. It then returns by the L-shaped west ledge, area3,
the powered area1 lift and area0 exit, reaching landed Flutter stage19/area11 at
HP64. This reuses lane6's generator/lift/raised-chest conditions with newly
recorded inputs. Passive reads in `life-clozer-guidance-verified/facts.json` and
`life-clozer-guidance-flutter-verified/facts.json` confirm563; the latter is the
retained final input-pass14796. The ordinary trace does not expose563 or4C8,
so these are passive PC observations, not release-manifest assertions. Active
Buster development, roof panel/rim, generator53 and keys534/536 remain open.
A scratch Roll menu selection took off instead of confirming development; it
is not retained. Intermediate underground save copies resumed ground-room
defaults and were discarded; the retained leg runs continuously to Flutter.
Its normal Flutter save was separately Continued through6000, preserving the
Flutter endpoint and healing current HP to96.

## Redux scope and reproduction

Each new file had one same-card Redux replay attempt, `min_hold=1`, from0,
step4, with the full PC end pass requested. PC completed every full file. Redux
stopped before Continue: these are startup comparisons, not PS1 acceptance of the
new routes. The attempted comparison timeout was90s; each Redux log records its
own MENU stop/paused exception. No retry or full-route SAME is claimed.

| PC label (under `build/pc/segroute71/redux-`) | Compared startup states | Last SAME pass |
| --- | --- | --- |
| `life-ruins-final` | 477 | 1910 |
| `life-key1b` | 477 | 1910 |
| `life-key2` | 474 | 1898 |
| `life-key2-return` | 477 | 1909 |
| `life-key3-stable` | 477 | 1909 |
| `life-gatejump2` | 474 | 1898 |
| `life-boss-won` | 473 | 1893 |
| `life-takeoff-direct` | 478 | 1913 |
| `life-clozer-area5` | 477 | 1911 |
| `life-clozer-area9` | 478 | 1913 |
| `life-clozer-key535-healed-jump` | 474 | 1898 |
| `life-clozer-generator-from535` | 477 | 1910 |
| `life-clozer-guidance-flutter-continuous6` | 477 | 1910 |

Each directory retains `pc/probe.log`, `comparison.json`, `failure.txt` and the
Redux logs. The separate segroute69 review fix is documented in
[the prior survey](pc-playthrough-segroute69.md): its original4500..7900 window
predated the new presses, and the from0 attempts also stopped before Continue.
All three from0 review attempts compare SAME through1930 (482 states), then
stop in MENU at frame5380 and time out at90s. Range reports PC80011CF0; pair
and interception report PC80011CEC, all RA80011EB8. Their artifacts are
`build/pc/segroute71/review-redux-from0-{range,pair,intercept}`. The four old Lake
entries now explicitly name the inherited604 forge.

Replay a new file from its generated parent card with:

```sh
.venv/bin/python - <<'PYREPLAY'
import sys
from pathlib import Path
sys.path.insert(0, 'tools/pc')
import jev_play, jev_pcrun
jev_pcrun.run_pc('replay', jev_play.load_script_file(
    'config/pc_play_seg_lake_earned_life_gate.press', min_hold=1),
    Path('build/pc/segroute71/replay-gate'), cd_timing='cpu',
    card1=Path('build/pc/cards/seg71-life-key3.mcd'),
    from_pass=0, step=4, end_pass=24116, timeout=900)
PYREPLAY
```

New milestone IDs `seg_lake_earned_life_{ruins,key1,key2,key2_home,key3,gate,boss_won,takeoff,clozer_area5,clozer_area9,clozer_key535,clozer_generator,clozer_guidance_flutter}`
bring the manifest to275 entries. Tests pin every new fact, card parent, save
recipe, end pass, input hash and the key1 prefix count; every fact has a negative
mutation assertion. The task report records the full release and final revision
checks. Private cards, images, debugger reads and logs remain ignored evidence;
no game bytes are committed.
