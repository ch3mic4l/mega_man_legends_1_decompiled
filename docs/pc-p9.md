# P9: pictures with geometry beside the camera

Task `m7-p9pics1-r1`, 2026-11-11. The boss's black area, the tree's green quad,
and scene 2's green background also appear on Redux. The flight cards do not
resume the cockpit scene: the permitted nearest card-reachable comparison is
the falling player in stage 2. The two original brown cockpit pictures remain
unverified. Small PC raster differences remain in the compared views; they do
not account for the large black or green shapes.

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

The stage selector `st02:func_80100238` only calls `func_80100204` when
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
