# P9: pictures with geometry beside the camera

Task `m7-p9pics1-r1`, 2026-11-11. The boss's black area, the tree's green quad,
and scene 2's green background also appear on Redux. The flight cards do not
resume the cockpit scene: the permitted nearest card-reachable comparison is
the falling player in stage 2. The two original brown cockpit pictures remain
unverified. Small PC raster differences remain in the compared views; they do
not account for the large black or green shapes. *m7-gpunear1 (below) closes
both: an area-4 card reaches the cockpit, whose two pictures are RGB-identical on
Redux, and on its tip the raster differences are gone.*

## Builds and method

The lane base is `15fa351012332002c65749e5937ac574a93a2406`. It lacks the stage-card
options. As the brief requests, cards and final PC comparisons use a detached
scratch build of master, `1a73671ce64b9ef07c7a40ca47850d9bd0be90e4`, including
the merged P7/P8 fixes. No master merge or game-code edit was made on lane3.
An earlier scratch build at `e15fb5913a46b3f2888e79691500ccee8747c75a` supplied
the initial cards; each final comparison reuses exactly the same card bytes on
the current PC build and Redux.
`make pc-game` on the final scratch build passed, including its 600-frame smoke.

Redux is the shared executable `~/MML1/bin/pcsx-redux/pcsx-redux`, version
`6a5223a1`, interpreter and software GPU, BIOS reported as
`SCPH-7001 (US) (502224b6) [Scph7001.bin]`. Each final Redux reference comes from
two fresh boots with identical moment records and RGB pictures. Source cards
are copied into disposable emulator slots; PC runs use `--card1-scratch`.
No save state, RAM injection, emulator-source reading, or BIOS reading is used.
Read-only RAM sampling records poses; diagnostic copies of our GPU trace final
pixel stores. Game data, cards and pictures remain ignored.

The method follows `tools/pc/redux_frame.py` and `frame_run.py`: capture the
320 by 240 display, compare RGB bytes, validate the stage/window, display buffer,
draw environment, display start/mode and pass-counter relationship, and check
every down/up event reached by the moment. All selected comparison moments have
no state or press problems under those checks; player poses are checked
separately below. These are measured comparisons, not a claim that the unchanged
`make pc-frame` reference set passes these new pictures.
The six Continue presses are `cd:9+400 START`, `+700 DOWN`, `+800 CROSS`,
`+1100 CROSS`, `+1300 CROSS`, `+1500 CROSS`, each held six passes. Town routes
then use absolute pass presses, identically on both sides.

The ignored evidence root is `build/pc/p9/m7-p9pics1-r1/`: `captures/` holds
YAML presses, pictures, logs, JSON comparisons and GP0 scenes; `cards/` holds
native cards; `drivers/` holds the small drivers; `logs/` holds build/check
logs. Its README identifies the authoritative runs and the manifest hashes
the evidence. The scratch worktree is removed after archiving.

## Same-card results

Positions below are measured player coordinates, with yaw in the game's units.
Differences count any unequal RGB pixel out of 76,800, without an added tolerance.

| P9 picture | Card and route | Comparison moment and pose | Result |
| --- | --- | --- | --- |
| Boss fight, `f1-sheet` black left | Stage 0, entry 3, saved point `(-479,-385,-1759,2177)`; six Continue presses | `cd:11+422`, PC pass 5497, Redux 5495; `(-479,-477,-1759)`, yaw 2177, area 3 | **Game.** 20 pixels differ (0.0260%), bounding box `(123,39)-(318,233)`, largest channel difference 148. Both have 16,040 near-black pixels in the left 140 columns; masks identical, no differing pixel inside that black mask. |
| Flight half brown, `br-21550` | Stage 2, entry 0, origin fallback `(0,-1,0,0)`; six Continue presses | Fallback `cd:10+3587`, PC pass 8628, Redux 8626; `(0,258,0)`, yaw 0, area 0 | **Original unverified; permitted fallback is the same game view.** 4 pixels differ (0.0052%), box `(137,148)-(151,165)`, max channel difference 90. The falling sky view agrees; neither brown cockpit shape is reached. |
| Flight all brown, `w4-21500` | Same card and presses | Fallback `cd:10+3537`, PC pass 8578, Redux 8576; `(0,15497,0)`, yaw 0, area 0 | **Original unverified; permitted fallback is the same game view.** 4 pixels differ (0.0052%), the same box and maximum as above. The falling sky view agrees; the all-brown scene is not reached. |
| Tree, `talk-27760` | Native town card, stage 3 entry 1 at `(-4575,-1,1423,1255)`, saved after arrival/talk; 228 presses including Continue | Absolute pass 6860, both `(-2496,-1,5065)`, yaw 2240, area 1, display buffer 1 | **Game.** 1,276 pixels differ (1.6615%), box whole display, max channel difference 231. Left-140 green pixels: PC 30,481, Redux 30,478, mask XOR 3. Both have the large green quad. GPU replay isolates 571 pixels; a separate 706-pixel moving-car/world-state difference remains (one pixel overlaps). |
| Scene 2, `v-s4-28400` | Same town-card bytes; police scene then CIRCLE at the Flutter actor, 195 presses including Continue | Absolute pass 7134, both `(-2924,-1,1164)`, yaw 2092, area 1, display buffer 1 | **Game.** 1,260 pixels differ (1.6406%), bounding box whole display, max channel difference 157. Left-140 green pixels: PC 27,649, Redux 27,650, mask XOR 9. The difference separates into 974 GPU pixels and 286 text-timing pixels below. |

Near-black means all RGB channels at most 16. Green means G exceeds both R and B
by more than 16; masks above are restricted to the left 140 columns. Supporting
scene-2 moments at passes 7100, 7126 and 7150 differ by 960, 1,118 and 1,043 pixels.
The final JSONs retain all measurements, not just the selected moments.

### Flight limitation

Stage 2 has no ordinary playable spawn; `stage_spawns.py` reports an origin
fallback. Continue from the fresh stage-2 card puts the player in the sky and
falling, on both PC and Redux, rather than in the cockpit. The same comparison
at `cd:10+422` has only two differing pixels. A second card saved during an
actual current-master flight at pass 18000 also continued into the falling
view on the PC. It was not substituted for the final same-card Redux pair.

The stage selector `st02:St02_start_transition_by_scene_flag` only calls `func_80100204` when
`D_800989FC` is zero; that initializer sets event `0x600`. In the investigated
Continue path the initializer is skipped and the cockpit scene is not selected.
A native card is not a suspended scene/camera/timer snapshot. This establishes
why these tested cards cannot supply the original cockpit poses; it does not
establish whether either original brown image is a GPU bug. Both original
images need a scene-entry Redux replay or a supported scene-resume fixture.

### Tree route and buffer phase

The original `talk-27760.png` came from `e3p.log`, not the later `talk/script.txt`.
Rebuilding the full 2,110-press prefix from that log on current master gives an
RGB-identical original image at pass 27760. The town-card route uses that run's
tail from pass 26400, shifted to pass 5500. At pass 6860 it reaches the original
pose and the same green quad; compared with the original PC image only 423 sky
pixels in rows 0 through 4 differ. This checks that the route identifies the
requested picture rather than another green view near a tree.

The adjacent pass 6861 has the same pose but the other buffer and a normal tree
trunk. A CD-relative comparison that lands on the other phase can therefore
invent a large error. The exact-pose pair at 6860 is used for the verdict.
Diagnostic passes 6790 and 6950 are rejected as whole-frame comparisons: their
player poses/yaws differ, despite the narrower frame-state and press checks
passing. At 6860 the CD-relative ages are PC `11+1771` and Redux `11+1774`.
Replaying the PC commands on Redux leaves 706 differing pixels in
`(108,0)-(313,69)`: chiefly a moving police car present in the Redux picture.
This is separate from the green geometry.

Read-only snapshots at pass 6860 confirm upstream world-state drift. The live
kind-`0x0E` record at `0x8009CF88` has position `(313,-1,8164)` on PC and
`(-840,-1,8445)` on Redux; its rotation is `(0,1344,4080)` versus `(0,759,4068)`.
The player still agrees, and both scene headers report scene 1, script 8,
step 4. The diagnostic Redux screenshot is RGB-identical to the authoritative
two-boot reference. Thus the residual is not evidence of a GTE error: the world
inputs already differ. The precise update or timing branch causing the drift
is not isolated, and the three-pass CD-age difference alone does not prove it.

### Scene 2 and text timing

Scene 2 is card-reachable by saving before the police/Flutter route, rather than
saving the middle of the scene. The player pose and buffer phase agree at all
four final absolute-pass moments. At pass 7134 the PC is at `cd:24+10`, Redux at
`cd:24+19`; the CD load timing differs by nine passes. Replaying the PC's GP0
stream through Redux's GPU leaves 286 pixels different from the Redux game,
all in `(43,77)-(105,97)`, where additional message glyphs have appeared.
The 974 GPU differences are disjoint from those glyph pixels. Both sides have
the large green background. No upstream GTE error is established by this pair.

## GPU isolation and follow-up

`redux_gpucap.py` captures the PC's GP0 stream with a three-pass lead, including
VRAM start state, and sends exactly those words to our `gpu_soft` and Redux's
GPU as a black box. Its `gpu_soft` picture is RGB-identical to the current PC
picture in all four cases. This isolates the following residuals to rasterizing
the same commands, rather than different GTE transforms or game logic:

| Captured case | Current pass / VRAM hash | Frame words / primitives | `gpu_soft` versus Redux GPU | Redux GPU versus Redux game |
| --- | --- | --- | --- | --- |
| Boss | 5497 / `a80578db` | 31,680 / 1,676 | 20 pixels; final writers: 11 semitransparent textured triangles `0x26`, 7 textured quads `0x2C`, 2 textured triangles `0x24` | RGB identical |
| Flight fallback | 8628 / `783eafcb` | 18,858 / 664 | 4 pixels; all final writers textured quads `0x2C` | RGB identical |
| Tree | 6860 / `eed67ed8` | 35,745 / 2,144 | 571 pixels, max channel difference 66; all final writers textured quads `0x2C` | 706 pixels, box `(108,0)-(313,69)`; separate world-state difference, not attributed to the rasterizer |
| Scene 2 | 7134 / `9eef5060` | 49,107 / 3,263 | 974 pixels, max channel difference 41; 914 final writers `0x2C`, 60 semitransparent flat quads `0x2A` | 286 message pixels, timing difference above |

Final writers come from instrumenting actual pixel stores in a scratch copy of
our GPU, not from testing unwrapped vertex bounding boxes. The traced renderer's
whole VRAM output equals the normal renderer's. The tree's green region includes
command 1311, a `0x2C` quad with raw GP0 vertices `(-243,740)`, `(74,589)`,
`(-328,1023)`, `(156,1023)`; draw offset and signed-coordinate wrap matter.
Scene 2's large green region likewise comes from `0x2C` quads in both GPUs.
Those facts identify the primitive paths, without claiming the small colour
differences are the cause of the large shapes.

No production fix is justified within the brief's 40-line bound. Proposed
follow-up **M: reduce P9 GP0 residuals**: minimize the four ignored scene captures
to single textured triangle/quad and semitransparent flat-quad cases, compare
coverage, UV interpolation/rounding, texture modulation and blend order against
Redux as a black box, then fix the demonstrated rule and add an independent
GPU regression. Estimate one to two days including reduction and verification;
the eventual code size is not established. Propose **M: scene-1 actor drift**:
trace the kind-`0x0E` object updates from the first differing pose on this card
route, distinguish CD/scene timing from arithmetic or control-flow divergence,
and add an assembly-derived regression for the demonstrated cause. Estimate
one day for diagnosis; fix size remains unknown. Separately retain **M: original
flight cockpit comparison** using a reproducible scene-entry Redux route,
estimated one day to establish the replay and compare both cockpit moments.
No texture, clipping or culling change should be inferred from the focal shapes.

Only this document is committed. No pictures, cards, scenes, generated data,
headers or game functions change. Lane checks apply to the lane commit; the
scratch master SHA above identifies the executable actually used for P9.

## First state divergence: m7-p9drift1 r1

This follow-up reuses the p9pics1 town card and the exact two press scripts.
The lane base is `36fa055260c939442d7597a62381efd75a26a54c`; master was **not
merged**. The own scratch worktree pins the same comparison-master commit as
p9pics1, `1a73671ce64b9ef07c7a40ca47850d9bd0be90e4`, so the investigation
starts with the executable that produced the reported 706/286 upstream pixels.
It is not a measurement of today's moving master. The town card SHA256 remains
`fb5ec8d9f904e0b5c076c458ee5f39e891db734ec774ac00a251d167a1f073de`.

Read-only traces sample **before** each loop-top press update, from pass 1
through tree 6860 / scene-2 7134. They retain the CD finish counter, the first
`0x100` bytes at Game_work, `0x50` at Scene_work, five `0xC4` message windows,
the first `0x100` player bytes and the first `0x80` bytes of each actor slot:
16 at `0x8009F108` (stride `0x3C0`), 32 at `0x8009CF88` (stride `0x10C`),
16 at `0x800BFB20` (stride `0x10C`), four at `0x800C3580` (stride `0x5A4`).
Actor comparisons include activation/state bytes `+0,+2,+3,+4,+8,+9`, position
halfwords `+0x14,+0x16,+0x18` and rotation `+0x54,+0x56,+0x58`; fields of
inactive slots are not interpreted as actors. Message comparisons include
flags, count/index, cursor x, draw/start/parse pointers and command step.
These are bounded state comparisons, not whole-RAM equivalence.

An independent fresh Redux boot with extra pad observations repeats every
original traced byte and the final picture. Redux remains the interpreter,
software GPU and SCPH-7001 US BIOS identified above. The rebuilt scratch PC
baseline also repeats the archived executable's entire trace byte for byte.
Scene-2's press at 7142 is beyond the selected moment; the second diagnostic
boot omits only that unreachable future press (194 reached presses).

### Earliest differences and the known CD effect

Both scripts share the boot and Continue prefix. The first CD counter
difference is pass **43**, PC `1`, Redux `2`. The first difference in the
sampled Game_work window is pass **133**, `Game_stage` at `0x800C1B60`,
PC `0`, Redux `1`. The stage-3 transition is PC 4940, Redux 4938. Actor-slot
activation already differs at 4938 (`0x8009F108 + 0`: PC 3, Redux 0), during
that transition; after both have loaded, the first live actor position
difference is pass **5093**, `0x8009F4C8 + 0x14`, PC -4896, Redux -4892.
At pass 5500 the Game_work timer at `+0x0C` is PC 10419, Redux 10422.

For completeness, the first raw message-window bytes differ during boot at
**133**, each window's `+0xC2` byte PC 0 versus Redux 255; these bytes are not
interpreted as message progress. Actor activation first differs at **210**,
`0x8009F108 +0`, PC 0 versus Redux 3; the first position difference in slots
live on both sides is **214**, `0x8009F108 +0x14`, PC 860 versus Redux 859.
CPB+NOSEEK removes these early actor differences too. The first raw Scene_work difference is
**202**, `+0` PC 0 versus Redux 1, and state `+4` 0 versus 1. The first
window-0 flags/count/draw/parse difference is the earlier menu at **4226**:
flags PC 0 versus Redux `0xA6000000`, count 0 versus 1, draw/parse 0 versus
`0x8008B511`. The player window first differs during initialization at **134**,
including halfword `+0x6E` PC 0 versus Redux 80. These precede town entry and
belong to the same CD-dependent
transition timing; CPB+NOSEEK removes them.

After both town loads, the scene-2 message first differs at **6153**, window 0:
flags PC
`0xA7000000`, Redux `0xA6040000`; count PC 0, Redux 5; draw and parse pointers
PC `0x801540E1`, Redux `0x801540E6`. At 6323 Scene_work state `+4` is
`0x00020002` versus `0x00030002`, counter `+0x10` 0 versus 1. By 7134 the
counter is 467 versus 471, and the parse pointer `0x80154534` versus
`0x8015453E`. A raw Scene_work byte at `+1` differs earlier, at 5088; it is
not used here as a scene-state or timer diagnosis.

This is the known cdlag2 timing family, not a new message-body bug.
The cdlag2 report (`m7-cdlag2-r1`, swfix, docs commit
`354a22e314f4d1ccf93140345182b125b412ab05`) measured approximately **17.9
cycles/byte** in all three `Cd_state_read_chunks` copy loops and ReadS status
**0x42 (Seek)** on PC versus **0x22 (Read)** on Redux. On its different route,
XA finishes 15–19 accumulate lags 1,2,3,4,5 passes; finish 20 inherits five.
It also measured scheduler work of 28 and 12.4 CD ticks in passes 4119/4120,
against about 0.7 on quiet passes. Those pass-specific charges are not copied
to these routes.

Own scratch ablations use CPB = the 17.9-cycle byte charge and NOSEEK = Read
from the initial read response. Neither is committed or accepted as a new
timing/Seek ruling. Entries below are the first loop top observing a finish,
not the instruction timestamp of Cd_request_finish.

| Diagnostic | First differing CD-counter pass | Finish 2 / 7 / 9 / 10 / 11 first observed |
| --- | --- | --- |
| Original PC | 43 | 44 / 205 / 3420 / 5011 / 5090 |
| CPB only | 203 | 43 / 204 / 3419 / 5010 / 5088 |
| NOSEEK only | 43 | 44 / 204 / 3419 / 5010 / 5089 |
| CPB + NOSEEK | None through either target | 43 / 203 / 3418 / 5009 / 5087 |
| Redux | Reference | 43 / 203 / 3418 / 5009 / 5087 |

CPB+NOSEEK aligns **every** CD counter and byte of the sampled Game_work
window at every pass on both routes. For scene 2 it also aligns every byte
of the sampled Scene_work and message windows from pass 1 through 7134,
removing all 286 extra text
pixels: the image difference changes from 1260 to the prior 974 GPU pixels.
This establishes the causal timing dependency on these routes without
claiming that two switches implement a general CPU model.

### Tree residual: loop and input phase

CD alignment alone leaves the tree's 706 upstream pixels. Its first remaining
player position difference is pass **6347**: PC x/z `(-6096,-177)`, Redux
`(-6111,-205)`; both were `(-6111,-205)` at 6346. Read-only observations at
the scheduler entry, after Pads_update, locate the preceding cause at **6346**:
PC raw pad `0xFFEF`, now `0x0010` (UP), pressed `0x0010`, released `0x0400`;
Redux raw `0xFBFF`, now `0x0400` (L1), pressed/released zero. Redux sees UP
in 6347. Thus the same scripted edge becomes visible to game logic a pass
later. All earlier pad observations agree in the CD-aligned replay.

Scene 2 has the same phenomenon earlier, at **5864**: PC raw `0xFF3F`,
now/pressed `0x00C0` (DOWN+LEFT), versus Redux raw `0xFFFF`, now/pressed zero;
Redux sees the chord at 5865. Player x/z first differ at 5865, PC
`(-2464,5085)` versus Redux `(-2496,5065)`. This transient input difference
does not cause its selected text residual: CPB+NOSEEK already removes that.

On the tree route the later effects are Scene_work at **6748**, state
`0x0001000A` versus `1`, counter 20 versus 0; message window 0 at **6765**;
and the car at **6831**, state byte 5 versus 7, position `(479,-1,7990)`
versus `(458,-1,8020)`, yaw 0 versus 1504. It reaches the previously reported
different car poses at 6860 even though the player has reconverged.

For a causal control, a scratch PC pad source consumes the **observed Redux
now-mask per pass**, through normal packet encoding and Pads_update. Combined
with CPB+NOSEEK this removes every compared player position, actor
activation/state/position/rotation, scene and message difference after town
load through both target moments. Tree's final image difference becomes
570 pixels (scene 2 stays 974); the car pose now equals Redux's. This control
changes input delivery, so it is diagnostic evidence, not a successful
same-script production replay or a portable fix.

The reduced trace locates the cause more precisely than packet latency:
the loop's phase relative to vblank differs. At Redux pass 6346, loop top is
CPU cycle 8375220846, Pads_update 8375227656 and scheduler 8375234276, all
GPU frame 14839, still holding L1. The next GPU::Vsync applies the UP override
at cycle 8375623409, frame 14840: **after** Pads_update. Packet writes then
follow, and the next pass consumes UP. In the CD-aligned PC run, pass 6346
starts at vblank 13131, waits through vblanks 13132 and 13133, then executes
Pads_update and the scheduler at 13133 with UP already received. Thus a
packet-transfer-delay patch alone would not address the observed Redux
ordering. Loop-top pass is not a common input-sampling phase on the two
machines. This is a timing/probe boundary before the FUNCTIONAL game bodies;
the trace does not establish a new game-body bug.

A uniform one-pass input delay would change the many earlier edges that
already agree. No such patch, route-specific delay, measured mask table or
game-state injection is proposed for production. Proposed follow-up **M:
model loop/vblank input phase**: measure the frame counter and work time
before the loop's vblank wait and between loop top, Pads_update and vblank
around these two reduced edges; distinguish missing CPU elapsed time from
the probe's edge contract, then implement the demonstrated general timing
rule. Regressions must cover agreeing and late edges, overlapping holds and
releases. Estimate one day, roughly 80–150 lines across runtime/probe and
tests; the final model needs measurement and is not an established <=40-line
repair. Keep the CPU-time/Seek decision with cdlag2. This investigation
supplies before/after controls without changing any C body, PS1 codegen,
shared type or accepted GPU reference.

### Original cockpit scene-entry attempt

Both original New Game input prefixes were reconstructed from their recorded
press events and replayed from a fresh native card. The original PC executable
reproduces `br-21550` and `w4-21500` pixel for pixel, including stage-2 entry
at pass 17858, window 21 at 17865 and game mode 3 at 17961. At the selected
moments it is stage 2, window 21, player `(0,0,0)`, yaw 0, HP 80, CD finish 64.

Both complete Redux replays reach 21550 and validate all scripted press,
release and capture markers, but **do not reproduce scene entry**. At 21500
and 21550 Redux remains stage 0, window 19, player `(3824,-1,-11743)`, yaw 47,
scene/script/step 0, CD finish 24. These are different scenes; the resulting
pictures cannot accept or reject either cockpit focal point. The original
flight comparison therefore remains open. A follow-up must establish a
Redux scene-entry route with checked story milestones and input timing,
then repeat both moments; it must not substitute game-state injection or
the prior origin-camera fallback. Estimate one day to establish that route
and perform the comparison.

Ignored evidence is under `build/pc/p9/m7-p9drift1-r1/`: drivers, exact input
scripts and cards, per-pass binary traces, timing CSVs, diagnostic source
patch, both executables, captures and check logs. Its README describes record
layout, reruns and the changed-input control; its SHA256 manifest identifies
the local artifacts. No pictures, cards, RAM or generated data are committed.

## The cockpit and the current renderer: m7-gpunear1 r1

Task `m7-gpunear1-r1`, 2026-11-11, lane swfix. The PC build is this lane's tip
after the master merge `a144b5db8` (`pc_game`'s default CD timing, `off`); Redux
is the same `6a5223a1`, interpreter, software GPU, SCPH-7001 (US) BIOS. Every
run uses one card on both sides (a scratch copy on Redux, `--card1-scratch` on
the PC) and p9pics1's six Continue presses. Evidence under
`build/pc/gpunear1/` (ignored: cards, pictures, logs, drivers).

**Cockpit card.** `config/pc_play_kattelox.press` has no press between pass
13916 (the boss is dead) and 22700 (the landing talk): area 4, the takeoff and
the flight run on their own. A card saved at pass 15600, in area 4
(`game_run.py --press-file config/pc_play_kattelox.press --save-at pass:15600 0
--save-card gpunear1-a4.mcd`; stage 0, window 0x13, CD finish 61; SHA256
`4eb19347e85a3783...`), continues into area 4 and replays the takeoff and stage 2
without input. The original route's stage-2 finishes 62/63/64 become 13/14/15
on the card, so the original moments are `cd:15+3537` (`w4-21500`) and
`cd:15+3587` (`br-21550`). On the PC both pictures equal today's rebuild of
the original route at passes 21500 / 21550 pixel for pixel (the old
`br-21550.png` file itself differs by 27 px, R9 renderer changes since it was
made). Redux's smoke needs `MML_SMOKE_LIVE_ANY_WINDOW=1` (the window word leaves
the stage at the flight).

| Moment | PC pass | Redux pass | Result |
| --- | --- | --- | --- |
| `cd:15+3537`, all brown (`w4-21500`) | 11560 | 11556 | **Game.** RGB-identical; frame state (buffer, draw area, display start, mode) and all 6 press events agree |
| `cd:15+3587`, cockpit half dark red/brown (`br-21550`) | 11610 | 11606 | **Game.** RGB-identical; frame state and press events agree |

Two fresh Redux boots agree byte for byte in records and RGB. Player and area
read back as stage 2, `(0,0,0)`, yaw 0 on both sides (the flight is a scene).
The dark-red shape is the cockpit wall next to the camera, as the original
draws it.

**p9pics1's cards on this tip.** Lane3's three cards and press files, run on
this tip's PC build, against its two-boot Redux references (same EXE, same Redux):

| Case | Against Redux | Against p9pics1's PC picture |
| --- | --- | --- |
| Boss `cd:11+422` | RGB-identical | 20 px (the old GPU residual, gone) |
| Tree pass 6860 | 706 px, box `(108,0)-(313,69)`: the moving police car (world state, "Tree residual" above) | 571 px (the old GPU residual, gone) |
| Scene 2 pass 7134 | 286 px, box `(43,77)-(105,97)`: message glyphs (the CD-finish lag, "Scene 2 and text timing") | 974 px (the old GPU residual, gone) |

The removed residuals are exactly p9pics1's "gpu_soft versus Redux GPU" figures;
this lane's renderer fixes since `1a73671c` (R15 `27eeb15d1`, R9 `6a2c21329`,
oversize quads `7f133f296`) account for them, so the proposed follow-up **M:
reduce P9 GP0 residuals** is no longer needed. The car and glyph differences
stay with the input/vblank-phase and CD-timing follow-ups above. No renderer or
GTE change: nothing in P9 differs from Redux in the picture's own geometry.
`make pc-frame` (13 moments: 8 match, 5 acknowledged) and `make pc-vram` (104
scenes: 68 match, 36 acknowledged) are unchanged. The card moments cannot join
`config/pc_frame_moments.yaml` until it can name a card (`docs/pc-playthrough.md`, P4).

## The moments the gate holds: m7-cardframe1 r1

Task `m7-cardframe1-r1`, 2026-11-11, lane swfix, after the master merge
`543d1f6db` (`pc_game` defaults to `--cd-timing cpu`). `make pc-frame` can now
name a card (`docs/commands.md`, `make pc-frame`): the PC makes it from a
committed press file and a save moment, both sides Continue from the same bytes.

| Gate moment | Card (made on the PC, `--cd-timing off`) | P9 picture | PC / Redux pass | Result |
| --- | --- | --- | --- | --- |
| `boss-dark-left`, `cd:11+422` | `ruin-boss`: `config/pc_frame_newgame.press`, save at pass 8000, stage 0 entry 3 at `(-479,-385,-1759,2177)`; SHA256 `285be4e6...`, p9pics1's card | `f1-sheet` | 5495 / 5495 | MATCH |
| `flight-brown`, `cd:15+3537` | `island-top`: `config/pc_play_kattelox.press`, save at pass 15600; SHA256 `4eb19347...`, gpunear1's card (since m7-cardframe4 `58e21485...`, made under `cpu`) | `w4-21500` | 11556 / 11556 | MATCH |
| `flight-cockpit`, `cd:15+3587` | `island-top` | `br-21550` | 11606 / 11606 | MATCH |

The cards need `--cd-timing off`: both press files were recorded under it, and
under `cpu` the Kattelox route takes another path (the save lands at CD finish
24 instead of 61). The Continue runs use the PC's default `cpu` timing, under
which the PC's pass numbers now equal Redux's at these moments (gpunear1, under
`off`, had the PC 4 passes later). The new two-boot Redux references are
RGB-identical to gpunear1's and p9pics1's.

Not in the gate:
- **Tree, pass 6860.** On this tip the PC picture is RGB-identical to p9pics1's
  Redux reference (and pass 6861 too): the 706-pixel police car is gone under
  `cpu`. Its town card (`p9-talk-route.mcd`) came from an uncommitted
  2,110-press route and a 228-press continuation, so no committed press file
  makes it yet. Proposed (M): commit the town route as a press file (CD-relative
  where it crosses loads) and add the tree moment.
- **Scene 2, pass 7134.** Under `cpu` the continuation's pass-based presses take
  another path (about 70,000 pixels differ at every sampled pass, frame state
  agreeing); under `off` it differs by the 286 glyph pixels above. It needs the
  same committed route, with the presses moved to `cd:N+K` moments.

## The town card: m7-cardframe2 r1

Task `m7-cardframe2-r1`, 2026-11-11, lane swfix, on cardframe1's tip
`c744c0c6b` (no master merge; `pc_game` defaults to `--cd-timing cpu`). Redux
is the same `6a5223a1`, interpreter, software GPU, SCPH-7001 (US) BIOS. Ignored
evidence is under `build/pc/cf2/` and `build/pc/frame/`.

**The route.** p9pics1's town card (`fb5ec8d9...`) came from lane6's `e3p` run
(`build/pc/play/p3/e3p.log` in lane6's tree, 2,134 presses). Its first 1,888
presses (every press before pass 26400) are now `config/pc_play_town.press`,
each moved to its CD-relative moment `cd:N+K` read from the same press lines,
holds kept. Under `--cd-timing off` it replays the run: pass 26500, stage 3
area 1, player `(-4575,-1,1423)`, yaw 1255, hp 80, in control. Its first 1,799
presses have the same moments and buttons as `config/pc_play_kattelox.press`; from the landing talk
(pass 22696) the two scripts differ.

Under `cpu` the CD-relative moments hold through CD finish 34 (pass about
3100; each load ends one pass earlier than under `off`, so press 380 goes down
15 passes earlier; the state samples every 100 passes agree). Then the first ruin's area-1
fights go another way (actor and player positions differ by pass 3200) and
press 381 (`cd:35+4`) is never reached. With `pass:` moments every route leaves
at pass 1680 (cdflip1). A fight needs a route recorded under `cpu` (lane6's
m7-pcplay9), not moved moments, so the card is made under `off`, like the
other two.

**The card and the tree moment.** `town`: the route, a save at pass 26400 (CD
finish 81) forged to stage 3 entry 1 at `(-4575,-1,1423,1255)`, the pose the
player already has; SHA256 `8fd37dd0...`. It is not p9pics1's card, which was
saved at pass 6500 of a Continue run. After the six Continue presses the run
walks `config/pc_frame_tree.press`: e3p's 222 presses from pass 26400 to 27760
(p9pics1's `tree-actual` tail), as `cd:11+K` from the PC run under `cpu`. A card
names that file as `run_press_file`; its presses follow the card's `press:`
list on both sides (`docs/commands.md`, `make pc-frame`).

| Gate moment | Card | P9 picture | PC / Redux pass | Result |
| --- | --- | --- | --- | --- |
| `tree-green`, `cd:11+1774` | `town`, `8fd37dd0...` | `talk-27760` | 6860 / 6860, player `(-2496,-1,5065)`, yaw 2240 | MATCH |

The new Redux picture is RGB-identical to p9pics1's `tree-actual` reference
(card `fb5ec8d9...`), and the PC picture is too. `make pc-frame`: 16 moments,
16 match before (cardframe1's tip), **17 moments, 17 match** after. The full
new reference took 2 boots of 202 s, 2 of 219 s (`ruin-boss`), 2 of 424 s
(`island-top`) and 2 of 266 s (`town`); a run on a current reference 137 s.

**Scene 2 under `cpu`.** Same card (`fb5ec8d9...`), same 195 presses (`pass:`),
traced at every loop top in p9drift1's record layout (read-only gdb on the PC,
its Redux trace reused): every sampled byte and the CD counters agree through
pass 6020. The first difference is pass **6021**, `Player_work+9` (PC 2, Redux
8): at pass 6020 the script presses UP+CROSS, and Redux's player starts its jump
in that pass while the PC's starts one pass later (y `-29` at 6021 on Redux, at
6022 on the PC). Under `off` the PC jumps in 6020 like Redux. Both sides put the
press down at the same pass and vblank (PC vblank 12491, Redux frame 14170, two
per pass). Cause class: timing, the input phase of an edge-triggered button
under the CPU-time model. Whether it is the acknowledged 150-tick vblank
period (lane rules, 2026-11-11) is not measured. The paths part from there
(Redux's CD finish 12 at 6153, the PC's never comes), so about 70,000 pixels
differ. Neither a match nor an acknowledged cause: scene 2 is not added.

**Can the two older card moments move to `cpu`?** Each card's `cd_timing` is
the timing its press file needs; the Continue runs already use `cpu`.
- `ruin-boss` (`config/pc_frame_newgame.press`: New Game, no input after the
  menu): under `cpu` the generator makes another card (`4f714177...`; the save
  at pass 8000 is `cd:14+602` instead of `+598`), and the PC picture at
  `cd:11+422` from it is RGB-identical to the current Redux reference. It can
  move: drop `cd_timing` and take a new reference for that card (2 x 219 s).
- `island-top` (`config/pc_play_kattelox.press`): no. Under `cpu` the route
  leaves at pass 1680, before area 4. When lane6's m7-pcplay9 replaces that
  file with its `cpu` recording, the card must change with it in the same
  merge: drop `cd_timing` and move `save_at` to the new route's area-4 pass
  (the cache key holds the press file's hash, so the card is made again and
  `make pc-frame` asks for a new reference).
- `town`: when a `cpu` route to the town exists, rebase this file on it; the
  tree walk already uses `cpu` moments.

## Scene 2's press under cpu: m7-inphase5 r1

Task `m7-inphase5-r1`, 2026-11-11, lane swfix, BASE `9c3e70372` (master merged
into cardframe2's tip). Redux `6a5223a1`, interpreter, software GPU, SCPH-7001
(US). Read-only gdb on `pc_game` and scratch own-game Lua breakpoints in
black-box Redux; ignored evidence under `build/pc/inphase5/`. No code is landed
(below); the candidate patch is kept outside the tree.

**The mechanism (scene 2, pass 6020, UP+CROSS put down at that top).** The
press reaches the pad buffer at the next vblank (the PC's pad core and the
Redux probe both hand it over there), so the pass reads it only if a vblank
falls between its top and `Pads_update` (0x80012298), which happens only when
the top waits (`Frame_vsync_count` below 2).

| Pass 6020 | PC `cpu` | PC `off` | Redux |
| --- | --- | --- | --- |
| pass length (ticks) | 303.2 | 300.0 | 299.7 |
| `Frame_vsync_count` at the top | 2 (no wait) | 0 (waits 129.0) | 1 (waits 28.9) |
| work of the pass, wait excluded | 303.2 | 171.0 | 270.8 |
| `Pads_update` after the top | +1.0, before the vblank (+32.9) | after the wait | +31.4, after the vblank |
| pad `now` (0x800C0C26) read in 6020 | **0x0010** (0x4010 in 6021) | 0x4010 | **0x4010** |

The first differing value is the latched pad word: Redux has 0x4010 in pass
6020, the PC only in 6021, so `Player_work+9` is 2 against 8 at 6021. The PC's
play pass carries 32.4 ticks more work than Redux's (303.2 against 270.8), so
from the pass before (each over two vblanks, the top 3.3 ticks earlier against
the vblank each pass) the top no longer waits. 20.3 ticks of that is `VSync(1)`,
the game's free-running timer: 21 calls a play pass (one at the wake, 20 inside
the threads), each a whole tick on the PC (`VSYNC_POLL_TICKS`, an [A] choice),
65 cycles on Redux from `jal` to return (57 from entry; 14,721 calls over passes
5500-6200, median and minimum 57). The other 12.1 is the threads' RTPT-fitted
charge; it stays inside the wait.

**The candidate (not landed).** With the CPU-time model on, `VSync(1)` charges
its 65 cycles instead of a tick, and the loop head's library calls charge Redux's
measured cycles, every call the same in passes 40-140 and 5995-6025 (from `jal`
to return): `DrawSync(0)` 231, `DrawSync(1)` 131, `ResetGraph(1)` 231,
`PutDispEnv` 701, `PutDrawEnv` 1,248, `DrawOTag` 424, `ClearOTagR(ot, n)` 238 + n
(277 / 714 / 4,339 for n 8 / 0x200 / 0x1000, errors -31 / +36 / -4). 34 lines in
`src/pc/psyq/libetc.c`, `libgpu.c` and `src/pc/runtime/cpu_time.h`; nothing while
the model is off. Pass 6020 is then 299.6 ticks, the top waits 16.7, and the
press is read in 6020. A variant with the `VSync(1)` charge alone (57 cycles)
gives the same rows.

| Row (switch on unless named) | BASE | candidate |
| --- | --- | --- |
| scene 2, p9drift1's trace, 7,134 passes | 1,114 differ, first 6021 | **0 differ** |
| tree route, consumed mask, 58 Redux edges | 57, 6502 left | 57, 6502 left |
| A2 `Game_work`, passes 1-5300: Cardon / Lake / Main Gate | 0 / 0 / 0 differ | **1 / 1 / 1** (pass 82) |
| A2 Clozer | 234 (from 5067) | 235 (82, then 5067 on) |
| cross-check, inphase3's Redux log | first difference 6481 | the same, byte-identical log |
| 12,000-pass run: CD finishes 1-37 and end picture | finish 25 at 6480 ... 37 at 11235 | byte-identical log |
| lane1's Lake waves route, passes 10393 / 18955 | x 770, z 613 / yaw 2420 (Redux 738, 645 / 2424) | byte-identical log: neither closes |
| `make pc-ramhash` | PASS 6 of 6 | PASS 6 of 6 |
| `make pc-frame` | 17 moments, 17 match | 17 moments, 17 match (scene 2 not added: not landed) |

**Why A2 pass 82 moves.** It is a CD copy at the sector edge, and BASE matches it
by 0.01 ticks (38 cycles). In pass 81 the CD loader copies one sector (128 calls
of `func_800176DC`) after `Cd_supervise`. On Redux the next sector's interrupt
comes 5.2 ticks after `Cd_supervise` starts and the copy ends after 2.6, so
`Game_work` +0x1B8/+0x1B9 change in 82. On the PC the drive's sectors fall on whole
ticks (the CPU-time carry is not part of the drive's time): BASE's copy loop ends
at tick fraction .990 of the tick before the sector's, the candidate's (its loop
head 0.9 ticks later, closer to Redux's) runs over that tick, so it takes the
sector in 81. The PC's sector is 2.3 ticks after `Cd_supervise`, against Redux's
5.2. Of that difference, 2.0 ticks is the vblank period's drift between the
read (pass 43) and pass 82 (Redux 149.979 ticks a vblank, measured again here).
The rest is the drive's first-sector delay: 122 whole ticks from the command's
tick on the PC, 122.96 on Redux. A scratch build with Redux's vblank period and
the candidate still has pass 82 on Cardon and Clozer (Clozer's other 234 go);
BASE with that vblank: Cardon 0, Clozer 234. Redux's vblank interrupt itself is 5.44 ticks (3.88 from the
vblank to the game's callback, 1.55 from there to the wake); the PC charges none
of it, which shifts the whole loop head, not this phase.

**Size.** Landing scene 2 by itself is S (the candidate, plus a `pc_cdtest`
case for the `VSync(1)` charge), but it needs pass 82 acknowledged as a sub-tick
edge, or the drive's time made fractional first. That second part is M: the CD
model's events would be scheduled in the CPU-time model's decicycles, not
`pc_cd_now()` ticks (`src/pc/cd/cd_drive.c` and the clock's boundary loop; every
`pc_cdtest` timing expectation, all 37 CD finishes and the A2/A4 rows rerun).
Lake's 10393 and 18955 are the opposite case: the PC's passes are too short (the
top waits, Redux's does not), so they belong to the play-phase model of "P9 and
Clozer's 8156" (`docs/pc-port.md`, L), not to this charge.

## Scene 2 in the gate: m7-inphase6 r1

Task `m7-inphase6-r1`, 2026-11-11, lane swfix, BASE `4af51873f` (master merged
into inphase5's tip; it carries the ruling "Orchestrator 2026-11-11 17:00",
`docs/lane-rules.md`). Redux `6a5223a1`, interpreter, software GPU, SCPH-7001
(US). Ignored evidence under `build/pc/inphase6/`.

**Landed.** inphase5's candidate, as measured there: with the CPU-time model on,
`VSync(1)` charges 65 cycles instead of a whole tick, and the loop head's library
calls charge Redux's cycles (`DrawSync(0)` 231, `DrawSync(1)` 131,
`ResetGraph(1)` 231, `PutDispEnv` 701, `PutDrawEnv` 1,248, `DrawOTag` 424,
`ClearOTagR` 238 + n; `src/pc/runtime/cpu_time.h`, `src/pc/psyq/libetc.c`,
`libgpu.c`). The whole candidate, not the `VSync(1)`-only variant: both give the
same rows (inphase5 and here), and the library charges are measured costs the
loop really has, so they bring the wake-to-`Cd_supervise` span nearer Redux's
(2.6 ticks against Redux 2.9, BASE 1.7). With the model off nothing changes.
`pc_cdtest` checks it (35,365 checks, was 35,341).

Measured on the merged tree, BASE against the landed charge (`pc_game`'s default `cpu`;
cards, presses and Redux references as in inphase5):

| Row | BASE `4af51873f` | with the charge |
| --- | --- | --- |
| scene 2, p9drift1's trace, 7,134 passes | 1,114 differ, first 6021 | **0 differ** |
| A2 `Game_work` 1-5300: Cardon / Lake / Main Gate | 0 / 0 / 0 differ | 1 / 1 / 1 (pass 82, +0x1B8/+0x1B9): **acknowledged** |
| A2 Clozer | 234 (from 5067, finish 11: the vblank period) | 235 (82, then 5067 on) |
| tree route, consumed mask, 58 Redux edges | 57, 6502 left | 57, 6502 left |
| cdlag2's script, 12,000 passes, CD finishes 1-37 | finish 24 at 6137 ... 37 at 11235, end sha1 `eabd0a9e...` | byte-identical log |
| strict cross-check, inphase3's Redux log | first difference 6481 | byte-identical log |
| Lake waves (lane1's press, lake-cardon card), 10388-19000 | 10393 z 613 (Redux 645) | byte-identical log |
| `make pc-ramhash` (the boot rung) | PASS 6 of 6 | PASS 6 of 6 |
| `make pc-frame` | 17 moments, 17 match; `scene2-flutter` not reached (no CD finish after 11 in 180 s) | **18 moments, 18 match** |
| `make release-check` | `seg_lake_waves` FAIL (stage 0 at 26000, expected 11; only that entry and its card rerun) | 93 of 94: that entry, the same fact |

**A2 pass 82** is the acknowledged CD-edge deviation (the ruling above; `docs/pc-port/boot-rung-ram-comparison.md`,
"Acknowledged deviations of the default"): the drive's sectors fall on whole ticks,
and BASE matched that pass by 38 cycles. No other row got worse. `pc-frame` and
`pc-ramhash` need no acknowledgement: both pass.

**`make release-check`.** 93 of 94 milestones pass with the charge. The one failure,
`seg_lake_waves` (`cd_timing: cpu`, `config/pc_play_seg_lake_waves.press`, its card
generated by `seg_lake_cardon_card`), fails the same way with BASE's program
(stage 0 at pass 26000 against 11), on game code equal to master's: it fails on
master already, so it is not a route this charge moved. No route was re-recorded.

**Scene 2 in the gate.** The moment needs a committed route to its card, and
p9pics1's card (`fb5ec8d9...`) came from an uncommitted one. The `town` card
(`8fd37dd0...`, cardframe2) serves: Continue from it, then scene 2's script
replays Redux's scene-2 trace (made from `fb5ec8d9...`) at all 7,134 passes in
every traced byte but the card's own play-time counters (`Game_work` +0x0C,
+0x0D, +0x1C, from pass 4938). The script's 188 presses after Continue
(passes 5390-7130) are `config/pc_frame_scene2.press`, each moved to `cd:N+K`
from the PC's own press lines under `cpu` (anchored on the latest finish: a
`cd:11+K` press is never pressed once finish 12 has come); its last press (7142)
falls after the moment and is left out. `config/pc_frame_moments.yaml` gets the
card `town-scene2` (the `town` entry with that `run_press_file`; the same card
bytes) and the moment `scene2-flutter`, `cd:24+19` (pass 7134, PC and Redux):
MATCH. The new Redux reference: 2 boots each of 203/202 s (plain moments),
219 s (`ruin-boss`), 423 s (`island-top`), 273/283 s (`town`) and 318/274 s
(`town-scene2`), 2,837 s in all, run to run identical; the 17 older moments
still match it.

## Cards under cpu and the play-phase gap: m7-cardframe3 r1

Task `m7-cardframe3-r1`, 2026-11-11, lane swfix, BASE `7d1f8a372` (inphase6's tip,
review APPROVE, no master merge). Redux `6a5223a1`, interpreter, software GPU,
SCPH-7001 (US). The cpu model is frozen ("Orchestrator 2026-11-11 17:05"): no
timing code changed. Ignored evidence under `build/pc/cardframe3/` and
`build/pc/frame/`.

**Cards under cpu.** The moments already run under the game's default (`cpu`);
only the making of three cards was pinned `off`. Each card made again under cpu:

| card (route) | under cpu | result |
| --- | --- | --- |
| `ruin-boss` (`config/pc_frame_newgame.press`, save at pass 8000, forged) | saves at the same CD event (finish 14, since 598 against 602); 5 card frames differ | **moved**: new Redux reference, `boss-dark-left` MATCH |
| `island-top` (`config/pc_play_kattelox.press`, pass-anchored) | finish 25 never comes (24 from about pass 1855; off gets it at about 1985); at the save pass 15600 the run is at finish 24 against 61 | stays `off` (moved to `cpu` by m7-cardframe4 with the route's `cpu` recording, below) |
| `town`, `town-scene2` (`config/pc_play_town.press`, cd-anchored) | the CIRCLE at `cd:34+790` fires, then finish 35 never comes; 760 of 3,776 press events fire | stays `off` |

Both routes were recorded under `off` and are among those re-recorded after the
freeze; the two cards move then. `make pc-frame`: 18 of 18 before and after (new
reference 2,963 s, run to run identical).

**m7-cardframe4 (2026-11-11, swfix, BASE `4391e9103`): `island-top` moved to `cpu`.** lowram2's master
merge (`89a1c5f59`) brought lane6's m7-pcplay9 `cpu` recording of `config/pc_play_kattelox.press`, but the
card stayed `off` (the same-merge step above was missed). Made `off` from the `cpu` presses, the card saved at
finish 24, since 4549 (`52e8721f...`), and Redux booted from it never reached `cd:15+3537` (two 600 s timeouts,
paused at frame 35996): `make pc-frame` failed on the BASE. Under `cpu` the route is in area 4 from pass
14755 to the takeoff at 17621 (stage 2), so `save_at: pass:15600` stays; the card (`58e21485...`) saves at
finish 59, since 772. New Redux reference (two runs identical; `island-top` 2 x 423 s), `make pc-frame`: 18
moments, 18 match. `town` / `town-scene2` stay `off` (`config/pc_play_town.press` is still the `off`
recording; card `8fd37dd0...` unchanged): they move when that route is re-recorded after the freeze.

**The play-phase gap (measurement only).** Per pass: `Frame_vsync_count` at the
wait's exit (`Game_run_frame_loop` + 0x74 on Redux, `game.c` line 160 on the PC), which is
the pass's vblank count, and the work span from the wake to the next loop top.
Scratch probes only (a copy of `redux/jev_probe.lua` with two Exec breakpoints;
gdb on `pc_game`); same card and presses on both sides, `cpu`.

Populations. *Paired passes*: pass p counts when both sides logged p and p + 1
(the work span of p ends at the top of p + 1); "passes" and "count differs" are
over all paired passes of the run. *Gameplay*: the stage after the title, from
pass 4950 (the probe's stage label: town stage 3 4950-6998, robot stage 5
4950-11398, Lake stage 13 4950-17049 then stage 11 17050-18999), and only the
passes where **both** work spans are under 4 vb (this drops the load passes; one
pass per stage). The work-overrun pair, the fit and the mean gap are over the
gameplay population; the whole-run overrun pair (all paired passes, no filter) is
given beside it. Named pass windows are means over every paired pass in the window.

| route | paired passes | count differs (whole run) | work >= 2.0 vb Redux, PC: gameplay (n) / whole run | work gap Redux - PC (ticks a pass, gameplay) |
| --- | --- | --- | --- | --- |
| town card + Continue + `config/pc_frame_tree.press` | 1-6,998 (6,998) | 63 (0.9%): 61 in the town (of 2,049), 2 at the stage load | 295, 256 (2,048) / 310, 258 | town mean 2.1 (fit Redux = 1.006 x PC + 0.007 vb) |
| lane6's `p9att.mcd` + `pc_play_attack_robot1.press` | 1-11,398 (11,398) | 316 (2.8%): 314 in stage 5 | 2,067, 1,949 (6,448) / 2,082, 1,951 | stage 5 mean 10.4 (fit 0.948 x PC + 0.144); scene 5950-7449 about 0; quiet 7450-9449 -14 to +15; fight 9450-10949 **+43 to +48** |
| lane1's `lake-cardon.mcd` + `pc_play_seg_lake_waves.press` | 1-18,999 (18,999) | 15 (0.08%) | 124 + 146 = 270, **0** (12,099 + 1,949) / 286, 2 | Lake mean 3.6 (fit 1.133 x PC - 0.124), 9950-10949 **+47**; stage 11 mean 13.9 (fit 1.119 x PC - 0.070), 18950-18999 **+43** |

The whole run's two PC overruns are the stage-load passes (365 and 73 vblanks on
the PC, 140 + 202 + 16 on Redux, below); in gameplay the PC never reaches 2.0 vb on
the Lake route.

All three share the boot and title (passes 1-4949): there Redux's work is 12-23
ticks a pass longer, harmless (no pass near the budget), and the stage load at
4535 splits differently (PC 365 + 73 vblanks, Redux 140 + 202 + 16).

*The class.* P20 and both Lake transitions are the same passes: heavy play where
Redux's work sits at the two-vblank budget and the PC's 0.25-0.34 vblank under it.
Robot 9947-9949: Redux 1.99 / 2.00 / 2.02 vb, PC 1.67 / 1.70 / 1.62. Lake 10392:
1.98 against 1.72; 18954: 2.02 against 1.72. The vblank count is 2 on both sides
at all of them (the brief's "3 against 2" does not show as a count): Redux's pass
overruns its budget and reaches the top with no wait, so `Pads_update` reads the
pad before the vblank that delivers the next press. The PC waits a third of a
vblank, takes the press first and latches it one pass early. That is segroute8's
observation at 10393/18955. Count flips (2/3 one pass apart) are mostly the other
case: passes that overrun on both sides (robot's scene, the town), where a sub-tick
phase decides the count.

*Where the time is (robot, passes 7450-10449, ticks a pass, Redux - PC).* The game
threads (`func_80012C80`): +8 (the scene's tail), -19 (quiet), **+41** (the
fight). Callees the model does not charge: `Sound_frame_step` 2.4-3.0,
`Moji_run_windows` 0.7-3.5, `Cd_supervise` 0.4-0.9, `Stage_image_upload` 0.4, the loop
head 0.3. The final `DrawSync(0)` waits under 0.2 ticks on both sides: Redux's
software GPU does not hold the CPU, so the missing cost is not GPU draw time. It
is the game's own CPU work under Redux's interpreter timing, which the threads
charge (0.7 ticks + 684 cycles per RTPT, fitted on the tree route,
`src/pc/runtime/cpu_time.h`) follows only on average. It over-charges light play
and under-charges the fight (three robots, shots, the player's push-out) by about
23%.

**A play-phase model (proposal, not landed).**
- *A, size M:* refit the threads charge on more of what a pass does (RTPT plus the
  other GTE commands, primitives added, live actors), with fixed charges for the
  four uncharged callees (about 5 ticks). Fit on these three routes and hold one out.
  Accept only if P20 and Lake 10393/18955 close and no other pass opens. The
  threshold passes need about 1% accuracy, against 20% swings between scenes, so A
  lowers the rate rather than closing the class.
- *B, size L:* per-function costs: Redux interpreter cycles per call of each game
  function, PC call counts (an instrumented timing build), a generated table.
  Closer, still mean costs per call; a large tool chain.
- *What either breaks:* every recording under `cpu`. That means lane1's Lake
  segment routes and pickup routes (their release entries and card generators),
  lane6's `pc_play_attack_robot1.press` and its other cpu routes,
  `config/pc_frame_scene2.press` (cd-anchored from the PC's own press lines under
  cpu) and the `ruin-boss` card, plus the inphase rows: scene 2's 0 of 7,134, A2
  pass 82, cdlag2's finishes 24-37 and the Clozer and finish-24 acknowledgements.
  So the change needs the orchestrator's go under the freeze and a
  `make release-check` naming every moved route.
- Redux's interpreter timing is not the console's either, so B buys agreement
  with Redux, not with a PS1. Until a real-console measurement exists, an
  acknowledged deviation for this class is the cheaper choice.

## Earned-card Clozer frame comparisons (m7-framecover1)

The frame tools booted each earned release card on PC and Redux with the same
six Continue presses and no input after Continue. The PC ran under
`--cd-timing cpu`. The press phases agree. In all three rooms, CD finish 12
falls on PC pass 5091 and Redux pass 5092. At the same CD-relative moment the
display buffer index, address and VRAM Y therefore differ. The stage and
window agree (19 and 0x26).

| Earned save | Moment | PC / Redux pass | Why it stays out of `make pc-frame` |
| --- | --- | --- | --- |
| Clozer area 5 | `cd:12+120` | 5211 / 5212 | CD timing, opposite buffers. RGB agrees. |
| Clozer area 5 | `cd:12+181` | 5272 / 5273 | CD timing, opposite buffers. Two pixels differ at (41,58)–(42,60), maximum channel delta 9. |
| Clozer area 9 | `cd:12+120` | 5211 / 5212 | CD timing, opposite buffers. RGB agrees. |
| Clozer area 9 | `cd:12+181` | 5272 / 5273 | CD timing, opposite buffers. One pixel differs at (178,186), maximum channel delta 57. |
| Clozer generator room | `cd:12+120` | 5211 / 5212 | CD timing, opposite buffers. RGB agrees. |
| Clozer generator room | `cd:12+181` | 5272 / 5273 | CD timing, opposite buffers. RGB agrees. |

The two small pixel differences were measured with the buffer phase already
different. In area 5, sampling the PC one pass later, at the Redux pass
number, aligned the buffer but changed the picture by 5,150 and 1,177 pixels
respectively. The equal pass samples are one loop apart relative to CD
completion. The CD phase difference alone keeps these frames out of the gate.

## Later earned-card frame comparisons (m7-framecover2)

The frame cards replay their release recipes from New Game under
`--cd-timing cpu`. Both sides Continue from the same bytes. Each Redux
reference uses two boots whose state records and pictures agree.

For Clozer, the last observed CD completion is number 12 at PC pass 5091
and Redux pass 5092. The new trial offsets put over 600 loop passes between
that completion and the pictures. Equal offsets still give opposite display
buffers. Equal pass numbers align the buffer and put the two scenes one
loop apart relative to CD completion. The area 5 wall at pass 5901
(810/809 loops since the read) and the generator at pass 5700 (609/608)
agree in both display state and RGB.

| Earned save | Moment | PC / Redux pass | Why it stays out of `make pc-frame` |
| --- | --- | --- | --- |
| Clozer area 5 | `cd:12+609` | 5700 / 5701 | CD timing flips the buffer. Two pixels also differ at (36,61)–(37,62), max channel delta 8. |
| Clozer area 5 | `cd:12+810` | 5901 / 5902 | CD timing flips the buffer. RGB agrees. |
| Clozer area 5 | `pass:5700` | 5700 / 5700 | One loop of CD-relative phase separates the scenes. The attack area and HUD visibly differ, with 2,127 differing pixels at (16,61)–(185,239), max delta 223. |
| Clozer generator | `cd:12+609` | 5700 / 5701 | CD timing flips the buffer. RGB agrees. |
| Clozer generator | `cd:12+810` | 5901 / 5902 | CD timing flips the buffer. RGB agrees. |
| Clozer generator | `pass:5901` | 5901 / 5901 | One loop of CD-relative phase separates the scenes. The player's pose differs, with 409 differing pixels at (131,119)–(188,232), max delta 239. |
| Uptown boss approach | `pass:13740` | 13740 / 13740 | Rendered pixel split at equal CD phase (`cd:24+291`) and display state. Three pixels differ at (115,200), (116,201) and (208,216), max delta 41. |
| Uptown boss approach | `pass:13930` | 13930 / 13930 | Rendered pixel split at equal CD phase (`cd:24+481`) and display state. The same three pixels differ, max delta 41. |
| Machine Buster arena | `pass:9180` | 9180 / 9180 | Rendered pixel split at equal CD phase (`cd:15+59`) and display state. One pixel at (172,91) is RGB (66,66,74) on PC and (49,49,57) on Redux. Each color occurs at a neighboring pixel. |

The Uptown boss's white flash and darkened scene match at passes 13440 and
13998. Between the two excluded boss frames the Redux picture changes by
5,417 pixels, while the PC-to-Redux differences stay on the same three
coordinates. The specific drawing operation remains unresolved.
The arena's cut at pass 9020 and its blue shockwave at pass 9310 match.

Two trials ended during probe validation or setup, before pixel comparison.

| Earned save and continuation | Moments | Probe result |
| --- | --- | --- |
| Clozer console, `config/pc_play_seg_lake_earned_life_clozer_air_first.press` | `pass:12700`, `12900`, `13100`, `13300`, `13500`, `13700`, `14300` | Redux captured the frames. The first boot failed press validation because the probe exits at pass 14300 and the committed continuation still schedules presses from `pass:18024` onward, starting at press 299. |
| Machine Buster branch Main Gate door, `config/pc_play_seg_lake_earned_mb_maingate_through.press` | `pass:58190` | The frame runner's press parser rejects the two-loop `CROSS` at line 19, `pass:5400`. The continuation has 16,777 presses against the frame runner's 2,000-event cap. |

## Clozer takeoff and ending frames (m7-framecover3)

Both sides booted with the same card bytes and replayed the same inputs. The
PC used `cpu` CD timing. Redux took each card group twice. The two boots agreed
on all pixels and compared display state. The gate compares full RGB and
display state at the listed loop passes.

The Clozer Console card (`card-lake-earned-mb-clozer-console`) walks the
unchanged `config/pc_play_seg_lake_earned_life_clozer_air_first.press`. The
capture stops at pass 14300 after 298 of the script's 1,097 presses. Press 299
is due at pass 18024. Presses that are due still need exactly one down and a
release at the script's hold length when that release falls within the run.

The ending uses a frame-only save at pass 54590 of the earned
`seg_lake_earned_mb_maingate_mb_won` route. It saves the stage-27 chapter-11
state after the route's final checkpoint with no override. Both sides Continue
from that save and replay the 24 presses from P-S108, restored byte for byte
as `config/pc_frame_ending.press`. This is the Continue that refills life from
56 to 112. P-S110's uninterrupted release route still plays through without
that refill. See [Machine Buster and the ending](playthrough/4-maingate-ending.md)
for the two recipes.

| Card group | Pass | Picture | Result |
|---|---|---|---|
| `clozer-takeoff-flight` | `pass:12700` | the transition into the takeoff scene | MATCH |
| `clozer-takeoff-flight` | `pass:12900` | Roll in the cockpit just before takeoff | MATCH |
| `clozer-takeoff-flight` | `pass:13100` | the Flutter lifting beside the Clozer tower | MATCH |
| `clozer-takeoff-flight` | `pass:13300` | the Flutter turning away from the Clozer tower | MATCH |
| `clozer-takeoff-flight` | `pass:13500` | the Flutter climbing with its engines lit | MATCH |
| `clozer-takeoff-flight` | `pass:13700` | the transition into the first air battle | MATCH |
| `clozer-takeoff-flight` | `pass:14300` | the Flutter and the enemy airship in flight | MATCH |
| `ending-from-win` | `pass:6780` | the ending camera following the Flutter | MATCH |
| `ending-from-win` | `pass:6781` | the ending camera a game loop later | MATCH |
| `ending-from-win` | `pass:7400` | the later Flutter flyby in the ending | MATCH |
| `ending-from-win` | `pass:13700` | the first sampled column of rolling ending credits | MATCH |
| `ending-from-win` | `pass:18000` | a later column of rolling ending credits | MATCH |
| `ending-from-win` | `pass:25770` | the opening ocean pan after the ending returns to the intro | MATCH |

The takeoff and turn captures differ by 44,075 RGB pixels from each other.
The two consecutive ending camera captures differ by 5,767 pixels from
each other. Each capture matches its counterpart exactly.

### Uninterrupted ending trial

Both runners accepted all 16,777 presses from
`config/pc_play_seg_lake_earned_mb_maingate_through.press` on the earned
Main Gate door card. The input log has 33,554 down and up events with equal
scripted coordinates. The two-loop CROSS at pass 5400 went up at pass 5402,
with four VSyncs in between in each run, and both sides logged
`cd:13+78` to `cd:13+80`. The first CD-count split observed at a press event was
pass 17558 during the fight. PC was at `cd:23+4870` and Redux had completed
another request (`cd:24+1`). By pass 20162 PC was still in stage 26 and Redux
was in stage 7. The later picture differences follow this route-state split.

| Main Gate door card pass | PC picture phase | Redux phase | Result |
|---|---|---|---|
| `pass:54500` | Chapter 11 scene, stage 27 at `cd:36+180` | Stage 0 at `cd:52+26358` | DIFF, fight route divergence |
| `pass:58500` | Ending camera, stage 30 at `cd:41+347` | Stage 0 at `cd:52+30358` | DIFF, fight route divergence |
| `pass:70000` | Credits, stage 30 at `cd:43+7387` | Stage 0 at `cd:52+41858` | DIFF, fight route divergence |
| `pass:77300` | Opening after the return to the title, stage 1 at `cd:52+31` | Stage 0 at `cd:52+49158` | DIFF, fight route divergence |

## Clozer's CD finish 12: the stage set-up's CPU time (m7-cdphase1)

**Inputs (game output under `build/`, not committed; the commands below run from `build/pc/cdphase1`).** Per-pass traces of the Clozer
area 5 card after the six Continue presses. PC: `tools/pc/frametrace_pc.py` on the default `cpu` timing, `pc-c5.trace` (vblank indices,
`vbl=`); `pc-c5t.trace` is the same run with the model tick (`t=`) on each record. Redux: `redux_frame.run_once` with the card and
`redux/frame_probe.lua`'s pass trace, `-interpreter`, SCPH-7001: `r-c5/redux.trace` (frame indices); `r-c5h/`, `r-c5i/` and `r-c5s/`
are the same run with the cycle counter (`cyc=`) and scratch probe records (the Lua probe edits are reverted; their outputs are kept):
`S` = Redux's PC sampled at each vblank (its first `S` of a frame is the vblank's cycle), `H0`/`H1` around `Stage_idx_hed_init`'s
search, `H2`..`H4` around the lighting loop (`H3 n= sk=`: one record per `Light_bake_item_faces` call, primitives and skipped ones), `H6` the
mask loop's start. Apple Market: `pc-amb.trace`, `r-amb/`, `r-ambh/`, `r-ambi/`. Each record belongs to the pass of the `T` line
before it. Every figure below was re-extracted from these files in m7-cdphase1fix unless it says "not retained".

**Where the lead starts: commands and finishes.** The ordered `CdControlB`, `CdControl` and `Cd_request_finish` (`C`) records, grouped
by pass, over the shared passes 1-5122 (records before pass 1, the card's load, are left out; the PC holds three more command groups there):
```
k() { awk '$1=="T"{p=$2} p>=1 && p<=5122 && ($1~/^CdControlB?$/||$1=="C"){print p, $1, ($1=="C"?"":$2)}' "$1"; }
diff <(k pc-c5.trace) <(k r-c5/redux.trace)
```
It prints three differing pass rows and nothing else: PC Pause (`CdControl a0=9`) in 5090 and finish 12 in 5091, Redux Pause in 5091
and finish 12 in 5092. The first displaced command is that Pause; finishes 1-11 have zero differing rows (passes 14, 42, 131, 174,
185, 194, 202, 3328, 3417, 4975, 5078 on both sides; `awk '$1=="T"{p=$2} $1=="C"{print p}' FILE`). The PC's area 9 and generator cards
(`pc-area9-base.trace`, `pc-gen-base.trace`) give the same 12 passes and the same three rows against `r-c5/redux.trace`. No Redux pass
trace of those two cards was taken: Redux's finish-12 pass for them is from the retained frame reference `frame/redux.json`
(moments `clozer-area9` and `clozer-generator`: `cd:12+120` at pass 5212, so request 12 finished in 5092; the earlier m7-framecover1
reference gave the same). Apple Market (`card-lake-earned-machine-buster`): the same `diff` on `pc-amb.trace` / `r-amb/redux.trace` over
passes 1-5119 prints nothing (finish 12 in 5089 on both).
**The command comparison is not the first CD difference.** Ring deliveries (`Cd_ready_cb_ring` per pass) already differ at passes 81
and 82 (PC 6/5, Redux 5/6; 43 differing passes up to 5122 on Clozer area 5, 32 up to 5119 on Apple Market), without moving any command
or finish 1-11:
```
r() { awk '$1=="T"{p=$2} $1=="Cd_ready_cb_ring"&&p>=1&&p<=5122{n[p]++} END{for(i=1;i<=5122;i++)print i, n[i]+0}' "$1"; }
diff <(r pc-c5.trace) <(r r-c5/redux.trace)
```

**Finish 12 a pass apart.** Request 12 is a chunk read: `CdControlB` ReadN (6) in pass 5080 on both sides, then 19 ring sectors
on both (the first 2 sector periods after the command, the second 30 periods later: the drive model's reposition stall, the same on
Redux), Pause (`CdControl` 9) when the last is in. Sectors per pass from 5087 on, PC / Redux: 4/2, 5/5, 5/5, 4/5, 0/1: Redux's stream runs
about two sectors (120 ticks) later, its Pause falls in pass 5091 instead of 5090, and the finish a pass later. The difference is where
ReadN falls in its vblank, in ticks (or cycles) after the vblank, not in vblank indices: **PC 3 ticks after the vblank**
(`sed -n '/^T 5080 /,/^T 5081 /p' pc-c5t.trace`: `V` at tick 1,617,450, `CdControlB a0=6` at 1,617,453), **Redux 91.7 ticks after**
(`r-c5h/redux.trace`: the first `S` of frame 12287 at cycle 6,934,715,323, `CdControlB a0=6 frame=12287` at 6,935,060,581: 345,258
cycles; a tick is 3,763.2 cycles, 33,868,800 Hz over 150 ticks a 60 Hz vblank). Latency to the first sector agrees (PC: the next
`Cd_ready_cb_ring` at tick 1,617,575, 122 ticks; Redux: at cycle 6,935,523,135, 462,554 cycles = 122.9).

**Cause: CPU time of the stage set-up, not the vblank.** The pass before (5079, the first after finish 11) takes **16 vblanks on Redux**
(`T 5079` in frame 12271, `T 5080` in 12287) and 2 on the PC. Its wake (`V a0=1 frame=12273`) to the closing `DrawSync(0)` (`D a0=0`,
cycle 6,935,038,297) is 8,204,092 cycles (2,180 ticks); the next pass then starts without a wait, part-way into a vblank, and issues
ReadN there. The `S` samples and the `H` probes (`r-c5i/redux.trace`, `r-ambi/redux.trace`) place the time in `Stage_main_step`'s
set-up branch (it runs when the stage's sound bank changes):
| segment (Redux cycles; `r-*i/redux.trace`) | Clozer area 5 | Apple Market | operations |
|---|---|---|---|
| `Stage_idx_hed_init`'s IDX x HED search (`H0` to `H1`) | 1,431,973 | 102,526 | 2,048 IDX records; 37,270 / 1,638 HED compares (not retained) |
| `Light_stage_models` lighting, `Light_bake_item_faces` per item (`H2` to `H4`) | 6,572,930 | 4,372,295 | 2,302 / 1,628 calls; 11,996 / 7,956 lit and 5,456 / 4,306 skipped primitives (the late `H3` records) |
| `Stage_image_set_stp_bits`'s mask loop and the pass's end (`H6` to the next `D a0=0`) | 187,922 | 219,422 | 4,026 / 2,440 zero and 4,166 / 5,752 nonzero halfwords (not retained) |
The call and primitive counts are Redux's, summed from the `H3` records after frame 12000
(`awk '$1=="H3"{split($2,n,"=");split($3,s,"=");split($4,f,"="); if(f[2]>12000){c++;N+=n[2];S+=s[2]}} END{print c,N-S,S}'`); the
PC's equal counts and the IDX, HED and halfword counts came from scratch counters on the PC build and were **not retained**. The PC
charges none of it (`src/pc/runtime/cpu_time.h` charges only the loader's copies, the clears, the threads' base and RTPT and the
library calls). A scratch 149.978-tick vblank (inphase1's figure; `pc-c5-vb.trace`, reverted) leaves finish 12 at 5091: this is not the
accepted vblank deviation. Apple Market's set-up is shorter (8 vblanks; ReadN 61.9 ticks into its vblank: `r-ambh/redux.trace`, the
first `S` of frame 12275 to `CdControlB a0=6`, 232,806 cycles) and its finish 12 lands on the same pass either way.

**The fix measured, then reverted.** Commit f2b7659f5 (reverted by a6e5d26ce) charged the set-up at `PC_HOOK` sites: per IDX record
21.0 cycles, per HED compare 37.2, per `Light_bake_item_faces` call 110, per skipped primitive 24, per lit primitive 515 (`OuterProduct0`,
`VectorNormal`, `NormalColorCol`), per zero / nonzero halfword of the mask loop 12.6 / 32.5 (fitted on the two cards; each segment's
total within 3 ticks of Redux's: Clozer 2,173 model ticks against 2,177.2, Apple Market 1,249 against 1,247.5; the commit's `pc_cdtest`
case held both, rerun by building f2b7659f5). PS1 code unchanged (`make check` green). With it, PC traces (`pc-clozer5-fix.trace`,
`pc-area9-fix.trace`, `pc-gen-fix.trace`, `pc-amb-fix.trace`): the `k` `diff` above prints nothing for all four (Clozer against
`r-c5/redux.trace`, Apple Market against `r-amb/redux.trace`): Clozer area 5, area 9 and generator have finish 12 in **5092**
(Redux's pass), finishes 1-11 unchanged, Apple Market unchanged (finish 12 in 5089). The fixed ReadN phases (area 5 79 ticks into
its vblank against Redux's 91.7; Apple Market 56 against 61.9) came from tick traces of the fixed build that were **not retained**
(the `*-fix.trace` files hold vblank indices only).
**Not committed:** as the default it breaks the release chain. Release check at e8ceffa9c (the fix's tip), all entries on the farm:
**189/372 PASS** (`build/pc/release-check/farm-r4ppa9oy/results.json`, revision e8ceffa9c4c22d82878ba0c27928298a3685f1a9). The 183
failed entries are **nine roots and their 174 dependents**. The roots: one stage assertion, `card-road-stage10` (pass 25684: stage 5,
expected 6), and eight short press lists, the Clozer routes from `seg_lake_takeoff_join_card` (`seg_clozer_two_keys`, `_generator`,
`_gen_flutter`, `_boss_card`, `_boss`, `_flutter_buster`, `_down_panel`, `_ledge_lift`), each 2,921 presses short (e.g. 5405/8326
presses went down); the other 174 fail on a failed dependency. Explanation, **not proven for each failure**: the routes were recorded
under the PC's old timing, and the charge moves stage loads later in their pass phase (shown above for the Clozer cards' finish 12;
Apple Market's finish 12 stays in 5089), so a press script timed by pass can leave its path. The first displaced input of each root
was not located.
**The six Clozer frame samples at the tip (no charge).** Inputs in `build/pc/cdphase1/frame/`: the PC logs `pc_game-clozer-area5.log`,
`pc_game-clozer-area9.log`, `pc_game-clozer-generator.log` (one `dumped moment` line per sample), the PC pictures `pc/<moment>.png`,
the Redux reference `redux.json` and `redux/<moment>.png` (a fresh `tools/pc/redux_frame.py` run, 2 runs identical; `framefix/` holds
a second run, byte-identical); comparator `tools/pc/frame_run.py`'s `compare_pixels` (RGB bytes, 320x240) over the PNGs read with
`redux_frame.read_png`, and the logged fields compared one by one. At all six samples the logged common fields that differ are
`pass`, `counter`, `buf`, `db` and `sy` (PC 5211 / 5272, Redux 5212 / 5273: opposite buffers). Differing RGB pixels, early / later
sample (`cd:12+120` / `cd:12+181`): area 5 0 / 2, area 9 0 / 1, generator 0 / 0.
**Size if chosen:** the code is small (S: about 85 lines, the reverted commit); landing it as the default needs the routes re-rooted from
`card-road-stage10` and from the Clozer routes' common start (L: 183 entries depend on them). An opt-in switch beside `--cd-timing` (S)
would keep the release chain but the gate's card moments run on the default.

## Stage set-up default retry (m7-cdphase2 r1, 2026-11-26)

The user's 2026-11-26 ruling is to preserve original CD timing; a fast-loading option belongs after 1.0. The fitted stage set-up CPU charge was reapplied experimentally at the renamed hook sites with the same rates above. It remains **uncommitted**: the required route and picture gates did not all pass, so the existing `cpu` default still omits this stage set-up charge. No fast-loading option was added.

The synthetic `pc_cdtest` control passed 35,368 checks, including the 2,173-tick Clozer and 1,249-tick Apple totals; removing the lit-primitive charge made both total assertions fail. These are synthetic operation counts from the earlier fit, not a newly measured runtime census. `make check` stayed green with the experimental hooks.

The first road geometry split was pass 12291 on returning from the Junk Shop: yaw 1920 versus 2176 and Z -425 versus -437. A fresh ordinary-pad walk reached Data, Yass, and the stage-10 save pose. `statecmp` compared the original save at 30476 with the candidate at 30349: 72/75 keys equal, with only the permitted HP (80 to 72), pass and `rand_calls` differences. Its direct children did not all replay. Advancing the final Continue CROSS from `cd:9+1500` to `+1499` restored the gauge child, and the mines child passed unchanged; the six longer Woods legs still failed. The earliest subsequent geometry split was pass 14819. Several aim-boundary repairs and an ordinary UP pulse at 17025 restored later stretches, but the best sequential repair next diverged at pass 18106 and did not finish the fight. The road candidate and dependent input edits were not committed.

For all eight Clozer roots, the first strict split was the boat turn at `cd:85+38` (pass 33385), yaw 1593 versus 1609. Shortening RIGHT at `cd:85+33` from four passes to three restored all eight root endpoints. Each segment was compared against its own original input tail with `statecmp`; all 75/75 keys matched. The boss save card was byte-identical, and all eight of its direct children passed from that newly generated card. This shared-prefix candidate was retained with the experiment rather than committed ahead of the unresolved road chain.

Fresh Redux references (two identical boots per card group) and charged-PC comparisons were also made for the six requested `cd:12+120` / `+181` moments on retained, pre-charge earned cards. These are **diagnostic**, not newly re-rooted production frame fixtures: area 5 early, area 9 early, and both generator samples MATCH; area 5 later differs at two pixels (maximum channel difference 9), and area 9 later at one pixel (maximum 57). Both sides reach passes 5212 / 5273. No acknowledgement or production frame moment was added.

Task evidence is retained under ignored `build/pc/cdphase2/` and `.team/m7-cdphase2-r1-*.txt`: `attempt-all.patch`, the road and Woods candidate press files, per-root Clozer captures, state comparisons and diagnostic frame comparisons. The next retry needs a completed Woods fight and six matching pictures before the stage set-up charge can become the default.

## Stage set-up continuation (m7-cdphase3 r1, 2026-11-26)

The six longer Woods descendants now have a successful ordinary-pad recording under the fitted stage set-up charge. A fresh fight reaches boss life zero at pass 33790 with HP33 and closes the post-fight message at 35956. Its five original continuation tails pass. The sixth, the earned-license save, needs a new ordinary-pad walk after pass 54526: different random calls move the road traffic, so the original tail enters the wrong gate. The new walk reaches the original stage-5 save pose `(6177,-1,-1503)`, yaw 2136, with the original equipment and flags. All six manifest checks pass. Fresh uncharged original-script replays provide their baselines; `tools/statecmp.py` reports 76 of 77 distinct endpoint keys equal for each child, with only `rand_calls` different. These are experimental replays, not acceptance for a committed charged tree. The records and state evidence are retained in `.team/m7-cdphase3-r1-keep/` and `.team/m7-cdphase3-r1-woods-six-final-state.txt`.

The two late Clozer picture differences are isolated to drawing pass 5271, visible at the loop-top capture on pass 5273 (`cd:12+181`). Replaying the same captured GPU stream on Redux reproduces the reference picture; the PC rasterizer reproduces its original two-pixel area-5 difference and one-pixel area-9 difference. In the two-pass captures, area 5 primitive 486 is a Gouraud quad (`38h`), vertices `(43,57),(42,57),(38,65),(43,66)`; area 9 primitive 84 is a textured quad (`2Ch`), vertices `(169,179),(181,188),(173,183),(182,188)`. A private counterfactual reverses triangle order only for those exact two quads: both pictures then MATCH Redux. The full capture, comparison and counterfactual records are retained under `.team/m7-cdphase3-r1-keep/build/clozer-cap-two/`; `.team/m7-cdphase3-r1-clozer-targeted.txt` records the matches.

This is the existing [R16 quad triangle-order ruling](pc-redux.md), which retains psx-spx order. The user ruled option A on 2026-11-26 ~21:15: keep that order and acknowledge the two late Clozer differences as R16 deviations. The two exact R16 counts are recorded, as comments, in `config/pc_frame_acknowledged.yaml`; the six moments are deferred with the charge. The private order reversal is evidence only; no renderer change is landed. The original phase-2 patch and full Clozer prefix were copied to `.team/m7-cdphase3-r1-keep/` before further work, protecting them from a build clean.

The whole-chain charged diagnostic completed 332/373 milestones using 35 repaired inputs. Its two direct failures were `seg_ch9_chained_stage8_card` and `card-lake-earned-mb-uptown-win`; the rest were dependency skips. Subsequent isolated controls repair stage8 and all seven descendants: delay only `cd:11+7/+13` UP to `+8/+14` on stage8, then the final Continue by one pass on the descendants. Each endpoint compares 77/77 equal against its fresh uncharged control. The selected bundle therefore contains 43 repaired entries; its checksum validation is structural evidence, not a combined release PASS.

Lake MB Uptown remains unresolved. The first geometry split is pass 21840; the closest boundary endpoint has HP 96 after a death and automatic Continue, with the wrong chapter, pose and cutscene state (statecmp: 70/77 equal). Fresh ordinary-pad fight attempts die. Its unchanged acceptance checks remain required, including chapter 9 and the original post-fight pose; stage 25/area 3 alone does not establish victory. All attempt evidence and private order-reversal evidence remain under `.team/m7-cdphase3-r1-keep/`.

The user accepted keeping the whole-chain-green gate on 2026-11-26 after the R16 ruling. Charge 365cdc38e7 and its 43-entry route bundle were therefore reverted in commit 9c254550c4; the inclusive historical span 365cdc38e7..9c254550c4 is known red (the charged intermediate tips did not satisfy the whole-chain gate); the current default again omits the stage set-up charge. The charged production frame attempt independently confirms the unresolved Uptown failure while generating its reference cards (5629/5630 presses). Keep original fitted rates and all measured route/input evidence for the next repair; do not treat R16 acknowledgement as release acceptance. R16 option A remains ruled and renderer order is unchanged.

The six new cd12+120/+181 Clozer production samples are deferred with the charge: the unchanged default has the previously measured one-pass buffer-parity mismatch at all six. The existing 74 production samples remain the frame gate; exact R16 acknowledgements and the two-boot diagnostic evidence remain available for the charged retry.

The two exact R16 entries remain recorded as comments in the production acknowledgement list while their moments are deferred; its strict loader rejects active entries for unlisted moments. Reactivate those entries together with the six charged samples after the route gate passes.


### Original-timing retry, m7-cdphase4 r1 (2026-11-27)

The original 35-input charged diagnostic reproduces 332/373. A fresh charged
city-gauge parent permits the Uptown repair: shorten only pass 21812
`UP+RIGHT+CROSS` from six passes to five. All original checks pass, HP stays
at least 96, and `tools/statecmp.py state` reports `Equal: 83 of 83` against
the same-parent uncharged control, including the captured actor/weapon fields.
The stage8 repair and seven descendants likewise retain `Equal: 77 of 77`.

The combined 44-entry charged experiment still fails: `release-check: FAIL
(351/373 milestones; 1629.586s wall; default cd-timing=cpu)`. Uptown and the
stage8 subtree pass. Six train-family failures remain
(train, engine0, engine, clear, key3room, street3-out) plus maingate-entry,
an incomplete press count of 4378/5250 on the same street3 start; fifteen
descendants are skipped. The cdphase6 diagnosis below refines that count: it
follows a death/restart and does not establish a separate press-desync cause.
The first sampled train geometry divergence is pass 13238,
after overlapping L1 holds and the pass 13236 UP+RIGHT chord. Ordinary-pad
phase, hold, chord and local-window searches found no passing repair.

The charge and 44-route candidate remain private under
`.team/m7-cdphase4-r1-keep/`; no charged input or hook is landed. Isolated
endpoint equality does not satisfy the unchanged-default child gate, so the
route bundle is deferred together. The current CPU timing default and rule
R4 stay unchanged. Next work is a fresh train controller under the unchanged
acceptance checks, followed by the whole charged chain and committed-tip
state/child checks. Optional fast loading remains a post-1.0 feature.

### Fresh train controller retry, m7-cdphase5 r1 (2026-11-27)

Fresh feedback-controller beams used mob repulsion, absolute engine/car damage
ranking, the car's observed open-state byte, and a car-destroyed seed with
mob-focus behavior. These differ from the earlier phase/chord/hold sweeps.
The completed beams evaluated 416, 1559 and 240 candidates; the last destroyed
the final car but left engine life 960 and player HP 12. A further beam timed
out (exit 124); one retained slice reached engine life 360, but no train-clear
flag or release milestone passed. Slice minima are partial progress only.

No controller passes isolation, so no route or charge-default change lands.
Next: continue from the retained car-destroyed controller, repair engine-window
positioning, then validate train/engine0/engine/clear/key3room/street3-out and
maingate-entry separately (see the cdphase6 diagnosis below). Only a green combined charged
chain and committed-tip child checks permit the default, routes, R4 update,
deferred charged frame samples and exact R16 acknowledgements to land together.


### Engine-window positioning and maingate diagnosis, m7-cdphase6 r1 (2026-11-27)

The retained car-destroyed route can now destroy the engine: a 48-candidate
routesearch sweep used motion-derived engine direction, normalized open-state
bits, and freeze/lock/rear/orbit window positioning. Candidate v023 reached
engine life -40 with player HP 12 at pass 51024. A six-candidate post-engine
sweep found one survivor through the 59024 bound (last sample 59022), with
flags 68/618 set. A key-room
continuation set flag 539; a detour around the return wall left stage 29 at
pass 64438 and survived through the 66024 bound (last sample 66022).
These are geometric results only:
Zenny rose from 303 to 548, whereas the canonical cleared state requires 318.
No new route passes state identity or release acceptance. Input-only pickup
avoidance did not produce an accepted combat route in this attempt.

The historical combined maingate log entered main state 9 at pass 13939,
then restarted through stages 7, 1 and 0, before the first absent press (4133).
Thus 4378/5250 is an observed incomplete count after death/restart, not proof
of a separate press-desync mechanism. An isolated charged replay from the
historical street3-out card reaches stage 26/area 9 alive at pass 14000;
this narrows the investigation to the train prefix/splice. It does not prove
identity from a freshly repaired charged parent or acceptance of the chain.

Clean-input pickup-avoidance beams trim future parent presses before feedback
control starts. The clean seed reached pass 24996 at HP 64 / Zenny 303;
combat-weighted, direct-car-window and low-life-mob-priority continuations
then evaluated 95, 240 and 144 candidates respectively. Their best endpoints
retained engine life 1080 with no flag 68. Earlier radial/tangent experiments
that overlapped untrimmed future parent presses are measured experiments only,
not clean feedback evidence. All searches used routesearch; the long beams
were divided into bounded segments. No controller passes canonical isolation,
so none is committed and the charge default remains unchanged.

Next: repair the clean-input car fight while avoiding pickups, allowing only
the canonical net gain of 15 Zenny (303 to 318), then splice the demonstrated
engine-window/key-room/exit geometry and validate every intermediate gate.
Replay maingate-entry from that freshly repaired parent before materialising
canonical cards and testing the combined charged chain. A fourth 3.5-hour
attempt looks unlikely to finish: pickup avoidance currently stalls the car
fight, and the intermediate gates and all child identities remain unvalidated.
Private specs, controllers and captures are retained under the ignored
`.team/m7-cdphase6-r1-keep/cache/`; no game data is committed.


### Accepted train endpoint and charged replay audit, m7-cdphase7 r1 (2026-11-27)

The user accepted cdphase6's new train endpoint on November 27: Zenny 548
replaces 318, together with the other state changes caused by that route.
The selected continuation is `engine-window1/v023 -> post1/v001 ->
key1/v000 -> exit2/v000`, from the retained engine360/car-destroyed prefix.
It destroys the engine, sets the key flag and returns to stage 8 alive;
its last sample is pass 66022, HP 12. This supersedes the preceding retry's
requirement to recover 318 through input alone. PC versus Redux and every
other acceptance condition remain required. The accepted endpoint is a
reference choice, not a claim that this controller passes those comparisons.

The old and new validated save images differ in Zenny 318 -> 548, HP
36 -> 12, playtime 695870 -> 757355, scene timer (Game_work +0x62)
121 -> 122, saved piece group 48 record 20 (3 -> 0) and record 36
(0 -> 3), and 17 visited-map bytes. Display metadata (eight bytes) and
seals/checksums (110 bytes) also change; no scene-flag byte changes.
The ignored task report lists each map byte. `tools/statecmp.py state`
on matched Continue replays at pass 6000 finds 80 shared fields, 79 equal;
only Zenny differs then. That loaded-state comparison does not erase the
raw saved-piece and visited-map differences.

The full selected controller fails the Redux comparison before train combat.
Dense samples agree through pass 5743; at 5744 PC has x/z/yaw
-707/-1040/2405, Redux -724/-1067/2333. Six routesearch variants
(shortened/capped lock holds, removing R2 or UP, waiting, removing L1)
all retain endpoint differences. This is a new input-divergence obstacle,
independent of the now-authorized money difference. Four freeze controls
(from 5700/5720/5730/5740 through 6500): 5700, 5720 and 5740 agree on endpoint
and sampled checkpoints with no moved presses, 5730 differs; the matching
ones stop combat (HP 20/-4/-4) and are diagnostic only.

All 15 recursive descendants were replayed on PC from fresh saved states,
plus maingate-entry separately. Their original checkpoints match apart from
the inherited +230 Zenny, except maingate-entry's special-weapon energy
32 versus required 0. An input-only energy-drain sweep reaches energy 0
on PC. Its fresh proof completes input validation but has seven endpoint
fields different from Redux (PC stage 26, Redux stage 4), so it is not an
accepted repair. An earlier colliding-card attempt failed input validation.
All 16 legs were also compared against Redux using the corresponding PC
parent cards: eight endpoints match and eight differ. Of the eight matching
endpoints, four also have matching sampled checkpoints and no moved presses;
the others still have timing differences. These independent probes do not
validate the connected chain, whose train and maingate parents fail.
No route is committed as passing isolation on that evidence.

The charge default, canonical hashes, R4 timing switch, deferred charged
frame samples and R16 acknowledgements remain gated on the complete passing
charged chain. The default stays cpu. Next repair the pass-5744 input
split on both implementations, then replay the six train milestones,
regenerate the accepted parent card, repair maingate-entry including input
and energy checks, and rerun all 15 descendants. Budget at least another
3.5-hour repair box plus roughly 25 minutes per whole-chain farm verdict;
the combat divergence makes a completion estimate uncertain. Private
controllers, cards and captures remain under ignored task evidence, never git.

### Train split traced to pad/vblank phase, m7-cdphase8 r1 (2026-11-27)

The accepted unchanged controller was replayed with full 2 MiB RAM snapshots
at every loop top from 5700 through 5745, then with pad stores and vblanks
traced around 5742. The whole Player_work record (0x5f4 bytes) agrees at
5742. At 5743 its first differing byte is +0x94 in the pose/animation area;
held/edge at +0x11c/+0x11e are PC 0x8610/0x8210 versus Redux 0x0400/0.
Geometry still agrees at 5743; x/z/yaw split at 5744 as previously recorded.
Game_work agrees throughout 5741 through 5744. Other RAM regions already
contain differences, including native pointer/render storage; these captures
do not establish whole-machine identity or classify every actor-pool byte.
Native PC RNG state has no corresponding field in these Redux captures.

The causal processed-input store is Pad_update (MATCHING, 0x800121ac),
whose store at 0x80012214 writes PadState.now at 0x800c0c26. Its inputs
differ: on PC pass 5742 reads raw 0x79ef and computes 0x8610, while Redux
reads 0xfbff and computes 0x0400. Redux receives raw 0x79ef later in that
pass and processes it at 5743. This persists into the next loop-top capture;
it is not a half-written observer sample or a different Pad_update formula.

At the loop top entering 5742, PC Frame_vsync_count is 1 against wait limit
2, so pc_hook_idle supplies a vblank and pc_pad_vblank refreshes the pad
before Pads_update. Redux already has count 2 and skips that wait; its next
GPU vblank, frame 13608, arrives during game work after Pads_update. Thus
the same loop-top press is consumed in different gameplay passes. PC's
post-thread charging path and Redux's execution distribute vblanks across
the loop differently. This is classification (b), a timing-model boundary
mismatch, rather than evidence for repairing a FUNCTIONAL game body.

The same phase (Redux count 2 at the loop top, PC 1 plus an idle vblank) holds at every traced pass 5738-5743; 5742 is where the raw pad word first changes inside it. Earlier passes were not traced.

No unique replacement gameplay cost or charging phase follows from this
trace. R4 freezes the gameplay calibration, and the November 26 ruling
preserves original setup timing. Should a follow-up measure and revise the
frozen gameplay-thread CPU phase/cost while retaining original setup rates,
150-tick vblanks and every comparison? This attempt stops at that question;
no guessed charge adjustment, moved press or relaxed comparison is applied.
The default remains cpu. The six train gates, fifteen descendants and
maingate energy-0 repair remain blocked behind that timing repair, followed
by the complete charged farm gate. Budget another measurement/repair box
before estimating those route validations. Raw RAM and private observers
are retained only under ignored `.team/m7-cdphase8-r1-keep/`.

### Train thread cost and accumulated phase, m7-cdphase9 r1 (2026-11-28)

The accepted R3a controller and its street3 parent were replayed in Redux
(`-interpreter -softgpu`) and the retained charged PC build from cdphase8.
The Redux probe times the `Thread_slots_run` call at 0x80011e70 through its
return at 0x80011e78. The PC probe times entry through the first instruction
of `Sound_frame_step`, after `pc_hook_cpu_threads`. PC ticks include the
charged library work inside the threads. One tick is 3,763.2 Redux cycles.
Three Redux replays with successively more breakpoints produced identical
route traces and identical cycles at the shared probe points.

| Pass | Redux cycles | Redux ticks | Charged PC ticks | Vblanks Redux / PC | RTPT Redux / PC |
| --- | ---: | ---: | ---: | ---: | ---: |
| 5738 | 1,120,097 | 297.65 | 271 | 2 / 1 | 1484 / 1484 |
| 5739 | 1,105,196 | 293.68 | 264 | 2 / 1 | 1450 / 1450 |
| 5740 | 1,097,664 | 291.68 | 271 | 2 / 1 | 1484 / 1484 |
| 5741 | 1,046,200 | 278.01 | 247 | 2 / 1 | 1355 / 1355 |
| 5742 | 1,014,952 | 269.70 | 234 | 2 / 1 | 1283 / 1283 |
| 5743 | 977,897 | 259.86 | 228 | 2 / 1 | 1274 / 1250 |

RTPT totals from the linked main and st1d instruction sites and the PC
counter agree on 143 of the 151 paired passes (5600–5750). On 5742,
`Game_step_frame` spends 64.90 ticks from its first call through the
simulation before `Camera_scene_step`, then 15.22 more through camera,
collision and stage work before `Scene_draw_step`. Neither section runs an
RTPT. Scene drawing spends 114.75 ticks for 608 RTPTs. `Actor_draw_all`
spends 33.71 ticks for 401 RTPTs, and the jointed pools spend 38.62 for 274.
At 684 cycles per RTPT those three draw sections would receive 110.51,
72.89 and 49.80 ticks respectively. At 5738–5741 actor drawing uses the same
401 RTPTs in 23.00–23.19 ticks. The second vblank is inside actor drawing
at 5742 and inside scene drawing at 5738–5741, so the measured section
spans include interrupt work in different places. A total RTPT count does
not isolate the simulation work, draw paths or interrupts.

The archived R4 samples were paired by pass using `sched`/`schedret` and
the PC stats from the 684-cycle runs. For the 0.7-tick base plus 684 cycles
per RTPT, the median signed and absolute errors (Redux minus model) are
−0.32 / 5.07 ticks over 1,870 tree passes, +3.55 / 7.38 over 3,300 Clozer
walk passes and +0.17 / 14.32 over 2,200 P4 passes. These are charge-only
errors, including load passes and any late route divergence. At 925 RTPTs,
tree pass 6311 takes 147.92 ticks and 6650 takes 182.71. At 677 RTPTs,
Clozer pass 7886 takes 114.17 ticks and 5870 takes 160.32. On the train,
Redux is already 7.65–42.69 ticks ahead of the PC's measured thread work
on every paired pass 5600–5737. A new global RTPT rate would miss the
workload and phase differences shown by these controls.

Redux has count 2 at every loop top 5730–5744. The charged PC has count 1
at every top 5600–5751 and supplies a vblank in the idle wait. By 5742
Redux enters the threads 50.94 ticks before its next vblank. The PC enters
3 ticks after an idle vblank. Redux's thread return to the following top
takes 3.52–4.57 ticks in the six passes, against less than one charged PC
tick. A debugger control substituted each measured Redux duration for the
PC post-thread charge from 5738 onward (keeping existing in-thread library
charges). Only the top at 5739 reached count 2 and the input still arrived
early at 5742. Starting the same substitution at 5600 gave count 2 at
the tops of 5733–5743. The input became 0x8610 at 5743 on both sides and
the full Player_work records match at loop tops 5742–5745 against the
retained Redux RAM. The control still takes an idle vblank at 5744 where
Redux skips it. It demonstrates how duration and lead-in phase affect the
split. It uses measured per-pass values for diagnosis and supplies no
runtime timing rule or full route equivalence.

The default and setup charges stay under R4. The next model needs a native
work signal for the measured simulation outside the projection pipeline and
separate timing for the draw paths, validated over the lead-in and the R4
controls. The six train milestones, accepted parent, maingate energy-0 and
input check, fifteen descendants and charged farm gate remain open.

### Opt-in charge, charged chain and a cost-model trial, m7-cdcharge1 r1 (2026-11-30)

**The switch.** `pc_game --stage-setup-charge` turns the fitted set-up charge of cdphase1 back on at its six `PC_HOOK` sites,
with the same rates (`src/pc/runtime/cpu_time.h`; `pc_cpu_setup_charge_enable`), only while the CPU-time model is on. It is off
by default, so the default timing and every committed route are unchanged (R4). `tools/pc/release_check.py --stage-setup-charge`
passes it to every replay, and to the farm job, and replaces each manifest entry that `config/release_charged.yaml` holds by that
file's entry of the same id. That file now holds the 44 routes cdphase2/3/4 re-rooted under the charge: the 43 of
`365cdc38e7`, reverted by `9c254550c4`, and cdphase4's Uptown repair. They are unchanged apart from their press paths
(`config/release_inputs/charged/`). `pc_cdtest` checks the switch off, the model off and the two fitted totals (2,173 and 1,249 ticks).

**The charged chain today** (farm, all 373 entries, `--stage-setup-charge`):

| Run | Revision | Overlay | Result | Root failures |
|---|---|---|---|---|
| A: `farm-4ilga4sr` (job 3tmk9rnq) | `2e7cc188b4` | none | 189/373 | 9: `card-road-stage10` (pass 25684: stage=5, expected 6) and the eight Clozer routes from `seg_lake_takeoff_join_card`, each 2,921 presses short |
| B: `farm-kewgntek` (job 3tnavvio) | `b5b390cff9` | 44 entries | 351/373 | 7: the six train-family entries (`card-lake-earned-mb-street3-train`, `-engine0`, `-engine`, `-clear` at pass 14400: x=0, expected 8727; `card-lake-earned-mb-key3room` at 28990 and `-street3-out` at 30090: stage=7, expected 29) and `card-lake-earned-mb-maingate-entry` (4378/5250 presses went down) |
| C: `farm-uhav9266` (job 3tvuyrj8) | `29c9ef4f55` | 44 entries + trial T1 | 173/373 | 11, among them `card-attack` (pass 87279: area=0, expected 1), `route-attack` and `seg_lake_boatwin`, which pass in A |

Run A reproduces cdphase1's 189 (372 entries then) with the same nine roots. Every one of them has a re-rooted entry in the overlay,
so all nine are class (a), routes to re-root under the charge. With the overlay (run B) all nine and their dependents pass. That
is cdphase4's 351/373 again, now on today's manifest. Of the 38 legs of the earned chain (`docs/pc-reduxchain.md`), 35 pass. The
first failure is leg 36, `card-lake-earned-mb-maingate-entry`, which takes legs 37 and 38 with it. Classified:
- **(a) a route to re-root, no kept repair: `card-lake-earned-mb-maingate-entry`.** From the charged `card-lake-earned-mb-street3`
  card it reaches main state 9 (game over) at pass 13939 in stage 29, then restarts through stages 7 and 0, where the presses run
  out. This is cdphase6's pass and path; the first displaced input is still not located.
- **(b) the cost model: the six train-family entries** (cdphase8/9: the PC's loop-top vblank phase on the train is off by 30-36
  ticks, so pad presses land a pass early). They are siblings of the chain, so the 38 chain legs do not depend on them, but the
  whole-chain gate does. The accepted R3a controller is not in the overlay: it fails the Redux comparison at pass 5744.

The 15 dependency failures are the descendants of these seven.

**Trial T1, refused: a post-thread charge.** cdphase9's retained traces (`.team/m7-cdphase9-r1-evidence/`) give Redux's time from
`Thread_slots_run`'s return to the next loop top on all 151 train passes 5600-5750: median 13,241 cycles (3.52 ticks), minimum
13,225; 42 passes run longer, with an interrupt inside (maximum 21,251). The charged PC spends 231 cycles there (DrawSync(0)) on
every pass. Today's charged PC replays cdphase9's train control byte for byte: the same 40,701 trace rows. T1 charged the other
13,010 cycles after the threads, under the switch only. On the train control every loop top moved about 3.5 ticks toward Redux:
the mean |PC - Redux| loop-top phase over passes 5601-5729, where both have count 1, went from 30.7 to 27.2 ticks. Nothing discrete
moved. Loop-top vblank counts still match on 137 of 152 tops, and the PC still never reaches count 2 where Redux does (5730-5744).
The first processed-pad split is still pass 5743 (PC 0x8610, Redux 0x0400); 13,250 and 11,500 cycles gave the same. On the whole
charged chain T1 broke three legs that passed without it (run C above), so it was reverted (`5f0f90b385`).

**Where the train's in-thread gap is** (measured, no trial). The PC's passes on the train are 30-36 ticks shorter than Redux's.
The in-thread difference, Redux minus PC, has a median of 17.9 ticks (range -2.4 to 42.7) over the 151 passes; the post-thread
segment adds 3.5 more. Redux's own section times (`redux-rtpt.csv`, medians over 151 passes) are:

| Section | Ticks | RTPTs | Cycles per RTPT |
|---|---:|---:|---:|
| simulation, `Game_step_frame` to `Camera_scene_step` | 49.58 | 0 | - |
| camera, collision and stage, to `Scene_draw_step` | 11.17 | 0 | - |
| scene drawing | 86.58 | 429 | 759 |
| actor drawing | 22.98 | 381 | 227 |
| jointed pools | 24.58 | 168 | 551 |

A flat 684 cycles per RTPT charges actor drawing about three times what Redux spends. The roughly 61 ticks of simulation and
camera work run no RTPT, so the model covers them only through that average. Closing the gap on the train therefore needs
separate rates per draw path and a native signal for the simulation. The fit needs the same section census on the R4 controls (tree, Clozer walk, P4), which no
retained trace holds. A global constant breaks routes that match, as T1 shows.

**Next.** The charged default still waits on the whole chain (R4, the user's gate). Two parts are open. First, re-root
`card-lake-earned-mb-maingate-entry` under the charge (class (a)): locate its first split before pass 13939 against the same
leg's uncharged run, then add the repaired entry to `config/release_charged.yaml` and replay its two descendants. Second, the
train family (class (b)) needs a cost model with per-draw-path RTPT rates and a simulation signal, fitted on a Redux section
census of the train and the R4 controls, then the charged chain run again. The run and trial outputs are under the ignored
`build/pc/release-check/farm-{4ilga4sr,kewgntek,uhav9266}/` (B with captures).

### Main Gate re-root and a per-draw-path trial, m7-cdcharge2 r1 (2026-11-30)

**Main Gate entry: class (b), re-rooted.** Dense state logs (every pass from 3800) of `card-lake-earned-mb-maingate-entry`, charged
and uncharged, from both the charged and the uncharged street3 card: the start card makes no difference, the charge does. The charge
adds 10 vblanks at pass 5067 and 8 more at stage 29's set-up; passes and presses stay the same. The first state split (x, z, yaw)
is pass 13237, the pass after one that is a vblank shorter charged. So the Main Gate entry fails by the same vblank-phase mechanism
as the train (class (b), not (a)). Its press run contains the whole street3-out train fight: the street3-out presses are its first
4,099 lines. The entry was re-rooted on the charged train controller that cdphase7 accepted (save at pass 66022, the user's
2026-11-27 train endpoint), with the energy0-proof Main Gate leg spliced after it (`routesearch.py splice`, ready pass 5101, child CD
count 12). The new entry (`config/release_inputs/charged/cdcharge2-card-lake-earned-mb-maingate-entry.press`) keeps every original
check at pass +35232; Zenny is 230 higher, as on the accepted train endpoint. Its eight descendants (door, through, the three areas,
the arena and the two fight phases, and the win) replay unchanged presses from it; their overlay entries differ only in Zenny
(+230). `routelint.py --charged` now lints the overlay in place of the manifest entries it replaces.

**Section census of the R4 controls** (Redux, `Game_step_frame`'s call sites, passes without a vblank inside the section; ticks are
medians):

| Control (passes) | Simulation | Camera | Scene | Actor | Jointed | Thread |
|---|---:|---:|---:|---:|---:|---:|
| tree (5000-6870) | 40.48 | 0.80 | 97.62 (514 RTPT) | 24.46 (377) | 11.16 (79) | 187.16 |
| Clozer walk (5000-8300) | 41.06 | 1.21 | 59.23 (305) | 18.34 (354) | 0.83 (0) | 129.78 |
| P4 (4400-6600) | 51.49 | 7.84 | 52.34 (250) | 20.65 (385) | 7.61 (50) | 120.84 |
| train (5600-5750, cdphase9) | 49.58 | 11.17 | 86.58 (429) | 22.98 (381) | 24.58 (168) | - |

Per-path rates differ between controls (scene 297-821 cycles per RTPT, actor 176-641), so no single set of rates fits all four
well. A least-squares fit of the whole thread time on all four controls gives 60.70 ticks per pass plus 641.5 cycles per scene RTPT,
147.5 per actor RTPT and 848.3 per jointed RTPT. Its median miss is 8.9 ticks on the tree (the landed flat 684 misses by 5.4), 9.5
on the Clozer walk (7.6), 17.8 on P4 (19.1) and 10.6 on the train (18.8).

**Trial T2, refused: per-draw-path rates.** `PC_HOOK` marks around `Game_step_frame`'s draw calls recorded the RTPT count per path,
and under `--stage-setup-charge` only, `pc_hook_cpu_threads` charged the fitted terms in place of 684 cycles per RTPT. On the train
control (cdphase9's, today's charged build reproduces its 40,701 trace rows exactly): mean loop-top phase |PC - Redux| over passes
5601-5729 from 30.7 to 23.6 ticks, loop-top vblank counts equal on 138 of 152 tops (was 137; the PC reaches count 2 once, at 5736),
processed pads 151/152 as before, and the first split unchanged at pass 5743 (PC 0x8610, Redux 0x0400). The local screen on the
three legs T1 broke failed all three: `card-attack` and `route-attack` (pass 65608: stage 3, expected 5) and `seg_lake_boatwin`
(3,559 of 4,239 presses went down); the same screen without T2 passes all three. So T2 was reverted without a farm run.

**Provenance of the figures above (m7-cdcharge2fix1, 2026-11-30).** The farm figures below come from retained, clean runs
(`results.json` names the revision). The figures above do not: the dense Main Gate state logs (passes 5067, 13237, 13939), the
Redux census of the tree, Clozer walk and P4 controls, the least-squares fit and its misses, T2's train comparison and the local
screen came from scratch scripts and logs that cdcharge2 deleted. They are kept here as that task's notes, not as evidence, and
nothing depends on them: the re-root rests on the farm runs. What can still be checked: run B (`farm-kewgntek`, revision
`b5b390cff97d0657a9fbbae4c5f052d86bc2eded`, clean) fails the old entry with "4378/5250 presses went down". The 30.7-tick "before"
figure is not evidence either (m7-cdcharge2fix2): cdphase9's PC trace was made by cdphase8's retained probe binary, whose build
revision and clean or dirty state were never recorded, so no PC baseline is attributed. Re-derived from `redux-rtpt.csv` (each section between its marks, passes with
a vblank inside the section left out), the train census row reads simulation 49.49, camera 11.17, scene 73.66 (406.5 RTPT),
actor 21.30 (385) and jointed 24.53 (168). Only camera matches the table, so its method is not known. T2 was a dirty build on
`f3558b3f69` and was never committed. The three screen legs pass clean in runs D and E (below).

**Charged chain after the re-root** (farm `farm-lvzja6z7`, job 40kt6u7k, revision `6ef0acea89`, `release_check.py --farm
--stage-setup-charge`): 360/373 milestones, 53 charged entries; the 38 earned-chain legs all pass (were 35). Against run B of
m7-cdcharge1 (`farm-kewgntek`, 351/373) nine entries newly pass (the Main Gate entry and its eight descendants) and none that
passed fails. The 13 failures are the six train-family roots (`card-lake-earned-mb-street3-train`, `-engine`, `-engine0` and
`-clear` at pass 14400: x=0, expected 8727; `-street3-out` at pass 30090 and `-key3room` at pass 28990: stage=7, expected 29) and
seven entries that start from them (`-junkshop`, `-maingate-entry-blaster`, `-maingate-door-blaster`, `-maingate-omega-gauge`,
`-maingate-door-omega`, `seg_lake_earned_mb_maingate_omega_mb_won`, `seg_lake_earned_mb_maingate_omega_through`).

**Next.** The charged default is the user's call (R4): the chain is green charged, the whole release check is not. Two ways
to close the 13: re-root the six train-family entries on the cdphase7 controller the way the Main Gate entry was (their presses
contain the same train fight), or a cost model that moves the train's first split (5743); neither per-pass constants (T1) nor
per-path rates fitted across the controls (T2) did, and both broke routes that match. `tools/pc/redux_chain.py` has no charge
pass-through yet, so no charge-on PC/Redux comparison of the chain exists. (m7-cdcharge3 did the re-root and added the
pass-through: [below](#train-family-re-root-and-the-charge-on-redux-pass-through-m7-cdcharge3-r1-2026-12-01).)

### Train family re-root and the charge-on Redux pass-through, m7-cdcharge3 r1 (2026-12-01)

**Plan from evidence.** Each of the six train-family roots (`card-lake-earned-mb-street3-train`, `-engine`, `-engine0`, `-clear`,
`card-lake-earned-mb-key3room`, `-street3-out`) was replayed charged and uncharged on its committed presses from the charged
street3 card (farm `farm-lvzja6z7` run D's capture). All six split charged at pass 13237 (x/z/yaw) and the player dies at 13785,
as the Main Gate entry did (m7-cdcharge2). Their committed presses equal the cdphase6/7 charged train controller's up to pass
13224. So the six were re-rooted as prefixes of one controller press run. That run was cut at the accepted endpoint's save pass
66022 from `cdcharge2-card-lake-earned-mb-maingate-entry.press`, with its spliced Main Gate leg dropped. The new files are
`config/release_inputs/charged/cdcharge3-street3-train-controller.press` (8695 presses, last `pass:64450`; the four street entries
and `-street3-out` each set a `press_count` for their frames) and `cdcharge3-card-lake-earned-mb-key3room.press` (cut after its
last UP at 60206). The seven entries that start from them keep their committed presses; their overlay copies differ only in Zenny
(+230 where nonzero, R3a). The overlay now holds 66 entries.

**Charged timeline of the controller** (per-pass PC trace from pass 5000 with `--jev-foe`; the cars are kind 0x48, the engine is
the HUD foe row, 2560 maximum):

| Pass | Event |
|---:|---|
| 13224 / 13237 / 13785 | last press equal to the committed route's / first charged-uncharged state split / the committed presses die charged |
| 30590 | second car destroyed |
| 47840-48700 | engine 960 -> 160 |
| 48945 / 48965 | engine HUD row 0 / -40 (destroyed) |
| 50020 | Zenny 548 |
| 52796 | flags 0x68 and 0x618 (msg 16 from 52798 to 53005) |
| 59723 / 59773 / 60088 | key flag 0x539 / pending chapter 10 / chapter 10 at the door (5343, -512) |
| 60212 | x = 3615: the committed key-room walk at +30072 passes |
| 64438 / 66022 | stage 8 / save (the accepted endpoint) |

Per-entry ends: train 31000 (both cars destroyed, engine 960), engine 48710 (160), engine0 48960 (HUD row 0), clear 52996 (card at
52976, 180 passes after the flags, as the committed card), key3room 60232 (card at 60222), street3-out 66052 (card at 66022). The
three cards use `chain: copy`.

**State against the committed cards** (`tools/statecmp.py`). The street3-out card (save 66022 vs 30790) and the key3room card
(60222 vs 30140) differ only in the save pass, life, `rand_calls` and Zenny (318 -> 548, R3a). The clear card (52976 vs 29000) also
differs in place: x/z/yaw (-3144, 4431, 2433) instead of the committed card's (5188, -1787, 3894). It has no children, but R3 does not let a report
accept a place difference. It stays an open question: restore it by a walk, or accept it (the place is restored by inputs in m7-cdcharge4, below).

**Charge-on PC/Redux comparison** (`redux_chain.py --stage-setup-charge`, revision `0b52740eec`, pc_game sha256 `25dbcf92…`,
Redux unlimited 1555 s, BIOS SCPH-7001 (US)). Leg `card-lake-earned-mb-maingate-entry` (the re-rooted entry: the train controller
plus the spliced Main Gate leg) to endpoint pass 75721: 24 of 27 fields differ. First CD split at 6767 (PC 12+1688, Redux 13+1),
stage split at 8161 (PC 29 at 12+3082, Redux 7 at 16+943), first press in another stage UP+LEFT+SQUARE at 8166, 952 presses moved or
missing, press downs 9753 PC / 8874 Redux. Redux ends on the title (stage 0, life 80); the PC ends in stage 26 area 9 with life
112. The uncharged comparison of the pre-re-root entry ([docs/pc-reduxchain.md](pc-reduxchain.md), 23 of 27 differ at 39592) has
the same first CD split (6767, 12+1688 / 13+1) and the same stage split (8161, 12+3082 / 16+943). Both are in the shared presses before 13224.
The charge therefore brings no new or earlier divergence on this leg. In both cases Redux leaves the PC's route in the train
early, so the comparison does not validate the controller itself.

**Release checks.** Interim charged (farm `farm-yqnqja_c`, job 4fowseys, revision `bcdbcc4750`, clean): 373/373, 66 charged entries.
Against cdcharge2's 360 run (`farm-0yakhurq`, revision `0904a87f78`) the 13 failures pass, and nothing that passed fails. The
final charged run on the task tip is in the m7-cdcharge3 report.

**Default not flipped.** The charged release check is 373/373, and the charge-on Redux leg shows no divergence that the uncharged
one lacks. The clear card's place (above) is still an open R3 question, so the default stays uncharged.
`--stage-setup-charge` remains opt-in.

Retained evidence (gitignored, `build/pc/cdcharge3/`): `d1.jev`/`.log` (per-pass charged controller), `cars.jev`, `eng.jev`, the
charged/uncharged committed-press traces per root, the 13/13 local leg run `legs-0upd7bwj`, and the Redux comparison
`redux/card-lake-earned-mb-maingate-entry-xji86jsm/comparison.json`.

### The clear card's place restored by inputs, m7-cdcharge4 r1 (2026-12-01)

Question CC3-Q1 (the re-rooted `card-lake-earned-mb-street3-clear` at another place than the committed card), taking the
recommended path: (c) save where the controller crosses the committed place, else (b) walk there before the save.

**(c) does not exist.** In the per-pass controller trace (`build/pc/cdcharge3/d1.jev`) from the flags (52796) to the stage-8 save
(66022), the closest approach to (5188, -1787) is 1180 units: (5211, -607) at 59517-59528 (area 2, before the key room at 59584).

**Why a plain walk is not enough.** The committed card stands where the player was when the last small record died (flags at
28820, no movement until the save at 29000). L1/R1 turn in steps that are multiples of 4 (4, 8, 12, ... up to 72 a pass, from 4
again after each release), D-pad strafes keep the yaw, and with every record gone R2, L2, SQUARE, TRIANGLE, CROSS and CIRCLE do
not turn the player (measured from (4641, -899)). The controller's yaw after its last kill is 2433 (1 mod 4); 3894 is 2 mod 4. Only
R2 (turn to the target) changes the residue, so it has to happen before the last kill. Holding R2 for 4 of the 6 passes of the
press at 52722 (`R2+SQUARE,4`, `SQUARE,2`) leaves yaw 2438; the flags still fire at 52796, life 12, 548z. Other holds at
52716-52770 gave residues 0, 1 and 3 (and 2 at 52722 h2, 52728 h1-h3 and 52758 h2-h4).

**Movement facts** (stage 29 area 2, yaw 2438): a single D-pad direction moves 32 units a pass (forward (18.0, 26.4), right
(26.4, -18.0)) from the first held pass, and a hold of n passes from standstill moves n passes. Diagonals start and stop with a
transient pass. Walls at z = -607 (x above about 4840) and z = -1569 (x 5150-5510) and at x = 4831 (z -1139 to -1301). Two forward
legs at two yaws reach any point within their sum, and yaw steps of 4 give about 0.2 units of granularity there.

**The route** (`config/release_inputs/charged/cdcharge4-street3-clear.press`, the clear entry's own file; the controller file and
the other train-family entries are unchanged): the controller to 52788 with the R2 change; after the clear message (msg 0 at
53005) the controller's own walk from the clear spot (its presses 59024-59510, 6000 passes earlier) to (5193, -607); DOWN round
the wall to (4596, -977); RIGHT 23 and DOWN+RIGHT 10 to (4973, -1809); then L1 to yaw 2194, forward 5, R1 to 3490, forward 7, R1
to 3894: (5188, -1787) yaw 3894 at 53711, saved at 53720 (frames 53740).

**State against the committed card** (`tools/statecmp.py state`, the committed state at 29000 against the state line at 53719): x,
z and yaw equal. Differ: save pass, life 36 -> 12, `rand_calls`, Zenny 318 -> 548 (R3a), and `cd` 14 -> 15, `msg` 16 -> 0, `txt`
1388983 -> 0. The committed card was saved during the stage-clear message (180 passes after its flags); in the charged controller
that state (cd 14, msg 16, txt 1388983) holds only from 52972 to 53004, while the player stands where the last record died. So
these three live fields cannot match at the committed place. `cd` counts entries of `Cd_request_finish` since boot (the `cd:N+K` moment counter, docs/pc-port.md), `msg`/`txt` are the message box's state.
Card bytes: the new card and cdcharge3's 52976 card differ in 126 bytes (13 runs). Two saves at 53712 and 53720 of the same run
(same place, cd, msg and txt) already differ in 29, so the rest is not attributed here.

**Default.** Not flipped: `tools/statecmp.py state` (committed 29000 against 53719) fails the identity only on `cd`, `msg` and
`txt` beyond R3's allowed set and R3a's Zenny, and R3 asks for a ruling on those three live fields (the m7-cdcharge4 report). The
charged release check on the task's final clean tip (`33f2395a5d397ddb80631fc06b63d568d9b32f64`, local, `--stage-setup-charge --jobs 8`, run `run-g0wjr3ju`) is
373/373 with 66 charged entries, the clear entry passing. `--stage-setup-charge` stays opt-in.

Earlier run labels separate launch/build from recorded revision: `run-e703liyn` launched/built `658a5cd1d5` and recorded `72abcf014bc6f9f450fa8fb5d8f82cfd522d9024`; `run-4v5hz89i` launched `a7a0ffa3e5` and recorded `33f2395a5d397ddb80631fc06b63d568d9b32f64`. Neither replaces the clean final-tip run above.

### The charge becomes the default, m7-cdcharge5 r1 (2026-12-01)

**Rule [R3b]** (`docs/lane-rules-route.md`, user 2026-12-01 20:2x, CC4-Q1 (a); commit `0155e54bcb`): on the charged
`card-lake-earned-mb-street3-clear` card only, `cd`, `msg` and `txt` may differ from the committed card (live, never replayed:
nothing starts from that card). Its place and every other field must still match; it waives no child replay, milestone fact or
comparison, and `tools/statecmp.py`'s default allow list is unchanged. `statecmp.py state` (committed 29000 against cdcharge4's
53719) with `--allow hp,pass,rand_calls,cd,msg,txt,zenny_raw` (R3, R3a, R3b): 68 of 75 keys equal, "State identity: holds"; with the
default allow list it still fails on `cd`, `msg`, `txt` and `zenny_raw`.

**The flip** (commit `aa7f370589`, on its own): `pc_game` turns the stage set-up charge on at start; `--no-stage-setup-charge` turns
it off (the pre-2026-12-01 default, for comparisons) and `--stage-setup-charge` is still accepted. How the route overlay is chosen:
before, `release_check.py` read `config/release_charged.yaml` (66 entries replacing the manifest's of the same id) only with
`--stage-setup-charge`; now it reads it by default and passes `--stage-setup-charge` to every replay, and `--no-stage-setup-charge`
runs `config/release_milestones.yaml` alone with `pc_game --no-stage-setup-charge`. `redux_chain.py` follows the same default (its
PC side: charged entries and charged start cards); `frame_card.py`'s uncharged cards (`make pc-frame`'s `release_card` moments)
pass `--no-stage-setup-charge`, so they stay the pre-flip cards.

**Release checks** (local, `--no-build --jobs 8`, the `pc_game` built at `aa7f370589`; both runs started 21:04 and ended 22:38):
- default, no flag: `release-check: PASS (373/373 milestones; 5645.151s wall; default cd-timing=cpu; stage set-up charge on, 66
  charged entries)`, run `run-0be0tvf4`.
- `--no-stage-setup-charge`: `release-check: PASS (373/373 milestones; 5648.468s wall; default cd-timing=cpu; stage set-up charge
  off, --no-stage-setup-charge)`, run `run-lfi32sjj`.

Both `results.json` record revision `26a4181974` (dirty none): `revision()` is read at the end of a run, and another task's five
commits (m7-namepass18fix1: declarations in five C files, one functest, `config/xdecl_exceptions.yaml`, claims) landed on the branch
meanwhile. The binary was built before them and no file the release check reads changed. `make pc-test` and `make pc-san-test`
(revision `26a4181974`) pass with no re-ack: no functest, `pc-frame` moment, ramhash or cdtest moved.

**Still open:** the Redux chain comparison under the charge has one measured leg (cdcharge3's Main Gate entry); the other charged
legs have no Redux figures yet.
