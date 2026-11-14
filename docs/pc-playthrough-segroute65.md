# P-S65 — earned-loadout Cardon survey

The earned HP80 road loadout now reaches Cardon's chapter-4 handoff by
ordinary inputs. This is still a **survey**: `0x604` is forged and disclosed,
not earned. The historical HP96 `card-woods-boss-604`, Forest card and
passing Cardon route are unchanged. No Woods combat was attempted here.
The separate ancestry follows the orchestrator's answer during segroute65.
No game C, timing model or PC runtime changed.

## Why the segroute57 continuation died

P-S57 replayed the historical Cardon file from its separate HP80,
`0x604`-only Forest survey. The stage-12 exterior fight reduced HP80 to HP2
between passes 20012 and 20328. The first sampled HP0 is at pass28488,
`(-8222,-64,-1978)`, yaw368, still stage12/area0, chapter3/3. The rest
of the old presses pass through death and title into a new game. Zero
probe errors do not turn that into a Cardon completion. This observation
does not separate the smaller life gauge from equipment effects.

The new exterior route uses jumping Splash Mines against the four guards
(selector `0x33`), with roughly 100 passes between attacks. It bypasses
the obstructing barrier through `(-8000,-2300)` and `(-5400,-2200)`.
All four are defeated at pass21172, HP60, `(3295,-1,546)`, yaw-538.
The truck conversation and walk through the doors reach stage14/area0
at pass25120, `(-3179,-418,2816)`, yaw2048, HP42, chapter3/3.
There is no added health, equipment, position or story override.

## New branch and retained endpoints

The manifest has four additional entries, alongside all 251 historical
entries (255 total). Only the first adds a flag; every subsequent card
uses `chain: copy` without overrides.

| New id | Start card | Inputs and saved pass | PC endpoint |
| --- | --- | --- | --- |
| `card-earned-road-604-survey` | `card-road-stage10` | existing `pc_play_woods_forge.press`; save5150; set only `0x604` | earned road loadout, HP80; explicit Woods survey |
| `card-earned-forest-604-survey` | preceding new card | existing `pc_play_forest_entrance.press`; save19300 | stage3/area2 `(6144,-1,24576)`, yaw2136, HP80, chapter2/2 |
| `card-earned-cardon-arrival-survey` | preceding new card | new `pc_play_seg_cardon_earned_arrival.press`; save25119, end25120 | stage14/area0 `(-3179,-418,2816)`, yaw2048, HP42, chapter3/3 |
| `card-earned-cardon-chapter4-survey` | preceding new card | new `pc_play_seg_cardon_earned_keys.press`; save32635, end32636 | stage14/area0 `(656,-481,2848)`, yaw3052, HP46, chapter3/pending4 |

The intermediate arrival save uses the ordinary save/Continue path.
Continue restores the earned maximum of HP80; this is game behavior,
not a health override. The underground route first clears the grounded
`0x37` enemies with jumping mines (pass11386, HP48), then the remaining
`0x3e` flyers (pass14022, HP48). The upper corridor is regained at HP40.
The two-pass run-up before the spring jump reconnects to the old key
approach. Key1 is present at pass19012, `(-6888,-1153,2175)`, HP40.
Key2's message opens at23760; by24216 the message is closed and the player
is at `(-2327,-1,-2943)`, yaw0, HP40.

A passive flag trace of an unsuccessful belt trial showed `0x60f` set at
27564 and cleared at27778 by a second panel interaction. The successful
inputs omit that second confirmation and jump northeast onto the belt.
At28900 the player is `(-553,-1,-9527)`, yaw1365, HP46; a passive read
confirms all inventory flags `0x52e/0x52f/0x530` and count flags
`0x609/0x60a/0x60b`, plus `0x60c/0x60f`. The net HP40-to46 change includes ordinary recovery and later damage,
without any card modification.

A short west-wall alignment avoids the drift of the historical long
wall slide. The return crosses both area-1 gaps on the upper route and
reuses the historical console inputs. The finish sets `0x608` and reaches
pending chapter4 at the historical `(656,-481,2848)`, yaw3052. The full
PC endpoint has zero errors and zero midpass calls. Tests preserve the
historical HP96 branch and enforce the new ancestry, recipes, checkpoints
and endpoints.

## Redux comparison limits

Both new files are parsed with `min_hold=1`, with CPU CD timing on PC
and the identical start card on PC and Redux. Each has one comparison,
bounded at pass8000;
these comparisons do not establish Redux completion.

- Arrival file: same through6708; first sampled difference6712,
  z PC-1314 versus Redux-1345. 70 of876 sampled lines differ. This is in
  the unchanged Forest prefix, before the new exterior combat.
- Keys file: **SAME through7925**, 857 compared state lines. Requested
  end8000 was not reached: Redux paused at frame17980, PC `0x8002aa18`,
  RA `0x8002a6d8` (`emulator paused (CPU exception?)`), followed by the
  300-second wall timeout. The final probe has zero errors/midpass calls.
  No second comparison or exception diagnosis was attempted.

Private evidence is under `build/pc/segroute65/`: `raw-end/` (arrival full
PC replay), `finish5/` (keys full PC replay), `key3hop5facts/gdb.log`
(passive three-key read), `flagtrace2/gdb.log`, `arrival-redux/` and
`keys-redux-prefix/`. Generated cards and process-memory observations stay out
of version control.

The complete files replay through the release runner, which parses them
with `min_hold=1` and checks their endpoints:

```sh
make release-check RELEASE_ARGS='--no-build --jobs 8'
```

The Redux Lua probe has a fixed four-pass minimum. The first keys setup
attempt rejected the future `UP,2` at14334 before play; it supplied no
comparison result. The valid comparison receives the file's exact prefix
through7999, omitting only later pass-based inputs. Both short taps
(`UP,2` at14334 and `R1,3` at22248) are beyond this comparison window.
This preserves every input through the requested comparison end without
changing the complete PC file. There is no Redux claim about those taps.
The Python API used is `jev_play.load_script_file(path, min_hold=1)`, then
`jev_run.run_probe('replay', prefix, out, end_pass=8000, from_pass=4500,
step=4, card1=card, redux=redux_path)`. All CD-relative loading inputs are
retained in the prefix.

## Next gap: Clozer's raised entrance remains open

The next unresolved input join on the existing release chain is the
raised boss entrance. This investigation used the historical chained
area-5 card (HP96), not the new earned Cardon descendant. Its area-5
start has neither key534 nor key535; the probes therefore establish
neither a new connected key route nor a replacement boss card.
The existing cards, IDs and end places remain intact.

Ordinary walking reaches area6 from area5 door2 at pass5588,
`(-256,-2,-2432)`, yaw2048. The player owns and has enabled the Jump
Springs (`0x521` and player `+0x16b` bit0). The north gate stops ground
movement near z-1057. The door to area7 is on top at y-577. Under the
roof, ordinary spring jumps hit the ceiling at player y-383. Holding
R2 with CROSS is not a jump, as already documented in pcplay24.

Bounded jump/buster trials died at7628 and9600. A jumping-mine trial
ended at9500 alive, HP48, without changing roof tile278's life halfword
at `+6` (still1). A grounded R2/buster prefix cleared the flyers and set
`0x64a`, ending at14000, HP84. With those foes gone, manual R2+UP then
R2+DOWN aim and buster pulses from `(629,-1,-1399)`, yaw3093, ended at14560,
HP84; the pitch reached -512 and tile278 remained intact. Evidence is in
`clozer-hole*`, `clozer-mine*` and `clozer-roof*` under the private task
folder. A further ten jump/aim cycles with mines end at15768 in area6, HP84,
without reaching the raised door (`clozer-airroof/`). None is a retained
release press file.

The missing condition is reaching the y-577 gate top/area6 door1, or
otherwise entering the raised area7/8 component by inputs. These finite
trials did not achieve it and do not prove that every input approach is
impossible. No required Woods item or flag beyond the inherited `0x604`
was identified, and no PC defect was demonstrated. The disclosed entrance
position join remains necessary for the currently retained release route.
