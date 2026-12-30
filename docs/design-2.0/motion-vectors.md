# Motion vectors: the velocity picture

Plan row P6 of `renderer-plan.md` (m7-motionvec20a). FSR 2.3 and 3.1 (`upscalers-plan.md`) need, for every pixel of
the picture they enlarge, the way back to where the same surface point was one game frame earlier. This page says
what the renderer gives them, where the numbers come from and what it costs. No player option reads it yet: the
picture exists only when a developer asks for it.

## The switch

`MML_VK_VELOCITY=1` in the environment of `pc_game` (Vulkan renderer). One function reads it for the game,
`pc_motion_wanted()` in `src/pc/features/interp/motion.c`; the upscaler work (U2) changes that one line to ask
its own option instead. The renderer's own door is `vk_velocity_requested()` in `src/pc/gpu/vk/velocity.h`,
which `pc_motion_wanted()` returns.

With the switch off nothing of this exists: no image, no vertex buffer, no shader module, no pipeline, no draw, no
callback and no interpolation history. The renderer allocates what it allocated before, to the byte
(`tools/pc/velocity_play.py time` compares with the build of the revision before this work).

## The picture

Beside the depth picture (`depth.c`), the same size as the drawing image (1024 N x 512 N for drawing scale N),
format `R16G16B16A16_SFLOAT`. Read it with `gpu_vk_read_velocity` (four floats a pixel).

| Channel | Holds |
|---|---|
| r, g | where the surface point shown at this pixel was in the previous game frame **minus** where it is now, in pixels of this image (PS1 pixels times N). x to the right, y down. (0, 0) whenever the class is not 1. |
| b | 0; with `MML_VK_REACTIVE=1` how much the semi-transparent fragments since the last solid write changed the pixel ([upscalers-plan.md](upscalers-plan.md), "The mask") |
| a | the class (below) |

That is FSR's convention with `motionVectorScale` (1, 1) and the render size 320 N x 240 N: previous minus
current, in pixels of the render size, no jitter in it. The kit reads the first two channels; a 16-bit float
keeps 11 bits, so a vector of 128 drawing pixels is exact to an eighth of a pixel and smaller ones to less.
With "Smooth edges" the drawing image is larger than the picture shown by the shrink s: a reader that wants
pixels of the shown size multiplies by 1/s.

A pixel belongs to the last solid write in the order of the game's drawing commands, exactly as in the colour
picture and the depth picture: the three are drawn by one shader with one set of rules.

- A semi-transparent fragment, a transparent texel and a fragment the mask bit refuses leave the pixel as it was.
- A fill, an upload (a movie frame, a texture) and a copy set their rectangle to class 0.
- A pixel is sampled where the PS1 samples it, at its whole position: the pixel a corner lies on holds the
  corner's vector.
- Inside a polygon the vector is linear between the corners in the picture, the way the PS1 spreads texture
  coordinates. The texel shown at a pixel is the one this spreading picked, so this is the place where the
  same texel was shown before. No perspective correction is applied, on purpose.

## The classes

"Unknown" is always vector (0, 0) with a class other than 1. The classes are `PcMotionClass` in
`src/pc/features/interp/motion.h` (the renderer's `GPU_VK_MOTION_*`).

| Class | Name | Meaning |
|---|---|---|
| 0 | none | nothing drawn here since the last clear, upload or copy |
| 1 | known | the vector is the measured one (it may be (0, 0): the point did not move) |
| 2 | no-record | the polygon has no projection record: 2D (status display, menus, text), lines, rectangles, a corner the recorder lost. In the picture itself 2.25 where it was drawn before anything 3D of its page (the backdrop; `velocity.h`), read back as 2 |
| 3 | cut | the pass cannot be compared with the one before: a camera cut, a change of stage or area, a menu or movie pass, a missed pass, a frame list that was not whole (`interp/eligible.c`) |
| 4 | new-object | the object has no part with this key in the pass before |
| 5 | object-jump | the object is there in both passes but moved farther than its kind ever moves in one pass (a reused slot, a teleport), or its kind has no measured limit and it moved, turned or was seen from another camera at all (`stands_still` in `interp/between.c`: one that did none of it is known, with (0, 0)) |
| 6 | unresolved | a record exists but gives no earlier place: a wrapped coordinate, a projection the resolver does not model, a vector that is not a number or longer than 4,096 pixels |

A polygon is known only if all its corners are; otherwise it takes the class of its first corner that is not.
`pc_game` prints the polygons per stage and class when it ends (`motion: stage ...` lines).

## Where the numbers come from

Nothing new decides what moved. The answers are the interpolation resolver's (`interp/between.c`, `resolve()`):
the same record of a corner (`precise/record.c`), the same history of two passes (`interp/history.c`), the same
object keys (`interp/keys.c`) and the same cut rules that place the in-between picture. `resolve()` now also
says why it has no answer; `pc_between_motion` turns one answer into a vector:

- exact corners (Steady models, or the depth picture's corners): the earlier exact place minus this one (the earlier place is
  not held to the picture's -1024 to 1023);
- whole-pixel corners: the earlier whole pixel minus the packet's.

`pc_between_answers()` switches the answers on without the private in-between picture, so the velocity picture
does not draw a frame twice. The frame order makes the live draw possible: `pc_between_frame` resolves a pass at
the top of the loop, before `DrawOTag` walks the ordering table that pass built.

The sink switch (`gpu_select.c`) asks `on_motion` (`motion.c`) for each polygon right after the exact corners,
then calls `gpu_vk_motion`. The renderer keeps one extra vertex per drawn vertex in a second buffer (binding 1)
and draws each batch a third time into the velocity picture with the shader variant `-DVELOCITY_PICTURE`.
The private picture of `--between-draw` and a list drawn again for checking never touch it.

## Limits

- The vector says where the surface was, not whether it was visible there: a point that was hidden behind
  something else in the previous frame still gets its vector. FSR compares depth to find those.
- Semi-transparent polygons leave no vector; what is under them keeps its own. Where they lie is in
  the third channel with `MML_VK_REACTIVE=1`; the mask made from it and from the classes is `src/pc/gpu/vk/reactive.h`.
- Texture animation and palette changes do not move a surface: the vector is that of the polygon.
- A sprite-shaped quad without a key is class 2 or 6.
- The sky and the other backdrop layers are sprites without a projection record: class 2, vector (0, 0), also where the
  in-between picture moves them (`interp/backdrop.c` shifts the kept list of that picture only; the velocity picture is not
  told). In a turn the sky moves and the picture says "not known" there. Lever: `backdrop.c` knows each layer's way.

## Measured

Revision afaa6bf7ad, software driver, drawing scale 2 unless said, whole runs from power-on or from a card to 144 passes
after the last scripted press (MJS 261225-135905-854219: `death shop scene flight`; 261225-135902-e91af2: `boss matrix`).
Shares are of all pixels of the display area over all passes of a stage, loading screens and menus included.

| Stage (seen in) | Passes | Known | None | No-record | Cut | New object | Object jump | Unresolved | Known, of what polygons drew |
|---|---|---|---|---|---|---|---|---|---|
| 0 (first ruin, flight scene) | 10,631 | 20.5% | 11.6% | 54.1% | 2.0% | 0.0% | 0.0% | 11.8% | 23.2% |
| 0 (boss room, five configurations) | 9,770 | 18.6% | 11.6% | 61.3% | 3.5% | 0.1% | 0.0% | 4.9% | 21.1% |
| 1 (title, menus, loading) | 11,585 | 0.2% | 5.7% | 93.6% | 0.4% | 0.0% | 0.0% | 0.0% | 0.3% |
| 2 (flight scene) | 3,837 | 27.5% | 2.8% | 42.4% | 0.5% | 0.0% | 0.0% | 26.9% | 28.2% |
| 3 (town, scripted scene) | 2,342 | 45.2% | 3.6% | 23.8% | 0.5% | 0.0% | 3.5% | 23.3% | 46.9% |
| 4 (shop, indoors) | 4,306 | 18.5% | 6.2% | 55.9% | 1.7% | 0.0% | 2.8% | 14.8% | 19.8% |
| 5 (town street) | 924 | 32.3% | 11.6% | 6.8% | 1.1% | 0.0% | 8.1% | 40.1% | 36.5% |
| 6 (town street) | 958 | 32.4% | 12.0% | 27.1% | 0.2% | 0.0% | 11.3% | 17.0% | 36.8% |
| 7 (attract scene) | 2,613 | 10.5% | 7.8% | 51.4% | 0.5% | 0.0% | 14.5% | 15.3% | 11.4% |

Single passes of play are much higher than these whole-run figures, which loading and menu passes pull down: the boss room
79.6% known (pass 5507), the scripted scene 73.0%, a turn in the shop 65.1%, the attract scene 71.0%.

The vectors were tried on the game's own colour: at each judged pass of a walk, the place a vector names in the pass before
differs from the pixel by 0.55 to 1.69 (three 5-bit channels summed, mean over the pixels moving 2 PS1 pixels or more); the
same place, half the vector, twice the vector and the reversed vector give 1.63 to 13.2 in the same passes, in each pass at
least 2.2 times the vector's figure (48 judged passes: 32 on the software driver in shop, flight and boss at 1x, 2x and 4x,
16 on the two cards; the vector was best in every one).

Cost on a card, the boss room, 144 passes, the faster of two runs (MJS 261225-130840-941167 and 261225-135646-53b12e at
ffdc2cf929, whose `src/` is that of afaa6bf7ad):

| Card | Scale | Off | On | Added | Added device memory |
|---|---|---|---|---|---|
| RTX 5080 | 2x | 2.321 ms a pass | 2.923 | 0.602 ms | 17,563,648 bytes |
| RTX 5080 | 4x | 2.365 | 3.035 | 0.670 ms | 67,895,296 bytes |
| RTX 2080 | 2x | 3.387 | 4.449 | 1.062 ms | 17,563,648 bytes |
| RTX 2080 | 4x | 3.524 | 4.494 | 0.971 ms | 67,895,296 bytes |

The two runs of one configuration differ by up to 0.7 ms on the RTX 2080 (BASE at 4x: 3.658 and 2.977) and by up to
0.15 ms on the RTX 5080, so the 2080's "added" figures are good to about half a millisecond. Off allocates what the
revision before this work allocates, to the byte, and makes no velocity draw.

The situations (revision af0d58be9e, on mml1-2.0 c620b64c47; software driver, 2x; MJS 261226-053017-c1220b, 261226-053019-9a1106,
261226-053022-654bff, 261226-053024-54f7b4, 261226-053026-b9873a; the card run 261226-053027-350b4c; run again at e2c8e8160a
on mml1-2.0 bb1e8e1ad8, after lane7's layers came in, with the same figures in every row: MJS 261226-085256-ea82fb,
261226-085258-e2a18e, 261226-085301-ea56a9, 261226-085303-1774a9, 261226-085306-1850fe, the card run 261226-085307-88635c).
In every one the game with the switch off and with it on equals the build of mml1-2.0 on every pass: display area, RAM, colour, sound.
Shares are of the picture over the situation's passes.

| Situation (group) | Passes | None | Known | No-record | Cut | New object | Object jump | Unresolved |
|---|---|---|---|---|---|---|---|---|
| title, intro and New Game (`played` boot) | 1..1400 | 35.5% | 23.2% | 14.8% | 0.4% | 0.0% | 0.0% | 26.1% |
| pause (`played`) | 1880..1989 | 8.5% | 13.3% | 64.0% | 0.8% | 0.0% | 0.0% | 13.5% |
| buster, nothing else equipped (`played`) | 2000..2099 | 23.4% | 43.2% | 3.9% | 1.7% | 0.0% | 0.0% | 27.9% |
| lock-on and a turn, scheme 1.0 (`played`) | 2100..2299 | 39.2% | 32.1% | 3.8% | 2.5% | 0.0% | 0.0% | 22.3% |
| lock-on and a turn, scheme 2.0 (`played2`) | 2100..2299 | 20.7% | 35.6% | 3.8% | 3.9% | 0.2% | 0.0% | 35.9% |
| quick turn sideways, 1.0 / 2.0 | 2300..2339 | 5.1% / 0.1% | 26.5% / 23.2% | 3.9% / 3.7% | 0.0% | 0.0% | 0.0% | 64.4% / 72.9% |
| quick turn by button, 1.0 / 2.0 | 2345..2394 | 4.5% / 0.2% | 28.3% / 25.3% | 3.8% / 3.7% | 1.6% / 0.0% | 0.0% | 0.0% | 61.7% / 70.7% |
| Continue: the card list (`save` a) | 3300..3499 | 46.3% | 0.0% | 53.0% | 0.6% | 0.0% | 0.0% | 0.0% |
| the stage after its load (`save` b) | 4900..5199 | 28.0% | 14.5% | 39.2% | 1.0% | 0.0% | 14.7% | 2.5% |
| the SUPPORT screen opening (`save` c) | 6950..7249 | 5.3% | 6.8% | 5.2% | 74.6% | 0.0% | 6.9% | 1.2% |
| the save screen (`save` d, e) | 8780..9079, 10500..10799 | 0.3%, 0.0% | 0.0% | 3.1%, 6.8% | 96.6%, 93.2% | 0.0% | 0.0% | 0.0% |
| START: the map (`screens`) | 3500..3660 | 0.0% | 0.0% | 100.0% | 0.0% | 0.0% | 0.0% | 0.0% |
| START: the options page, and a changed option | 4100..4300 | 0.0% | 0.0% | 100.0% | 0.0% | 0.0% | 0.0% | 0.0% |
| Splash Mine in the woods (`mines`) | 7200..7599 | 0.0% | 37.4% | 5.2% | 1.0% | 0.0% | 24.2% | 32.2% |
| a talk with a choice at a machine, START over it (`machine`) | 5500..5799 | 2.2% | 13.6% | 47.4% | 1.0% | 0.0% | 16.0% | 19.7% |
| Active Buster in a fight (`special`) | 5936..6420 | 0.0% | 53.9% | 11.0% | 25.3% | 0.0% | 6.4% | 3.4% |
| the focus lost (`window`, 4x) | 756..766 | 14.1% | 45.7% | 3.8% | 0.0% | 0.0% | 0.0% | 36.4% |
| paused in the window (`window`, 4x) | 820..899 | 0.0% | 0.0% | 100.0% | 0.0% | 0.0% | 0.0% | 0.0% |

`weapons`: with the empty hand and each of the 12 weapons of the equip menu in his hand (740 passes each, the Shield Arm
632) known is 43% to 53% for the first five (the empty hand to the Grenade Arm), 31% to 33% for the Spread Buster and the
Vacuum Arm, and 3.5% to 14% from the Active Buster on: the view is not the same from stretch to stretch (the presses of each turn him), and from pass 11,360
he stands at a wall that is unresolved on one side and class 5 on the other (48% of the picture at pass 15,450). He and the
weapon on his arm are known in the pictures looked at (passes 7,450 and 15,450).
The window rows: RAM, colour and sound of every pass equal with and without the picture (961 passes under gdb, the
Vulkan renderer at 4x in a window; the sound 5,699,704 bytes, sample for sample).
A movie: the PC game shows none (LOGO, the only MDEC caller, is not built); 0 passes of any run had a 24-bit display.
Stages seen besides the table above: 10 (woods) 26.6% known over 2,807 passes, 26 (the machine's room) 6.7% over 1,007,
29 (Sub-City street) 27.7% over 11,308 and 46.2% over 1,628 (the fight).

The comparison with the game's colour in these runs: 121 passes judged of 166 tried, the vector best in every one (0.015 to
12.4 against 0.57 to 26.5 for the same place, half, twice and reversed), with three exceptions to know. Machine pass 5725 is
a flash (all five figures 91.2 to 91.8 of 93 possible): it was accepted by 0.13 and says nothing. Boss pass 5215 (the boss
changes its pose) was accepted by 1.13 at 2x and 1.23 at 4x: 8.00 against 9.13. `save` has no pass to judge (its one moving
pass lies under a semi-transparent box) and claims no comparison. Not tried at all, and counted in each line: a pixel with a
tried place outside the picture, under a semi-transparent primitive's box, or where both passes show something without a
record (the status display, text): a wrong vector there is not found by this comparison.

Cost at e2c8e8160a on the RTX 5080 (MJS 261226-085307-88635c): 2x 2.111 ms a pass off, 2.616 on (+0.505 ms; BASE 2.105); 4x
2.201 off, 2.692 on (+0.491 ms; BASE 2.184); the added device memory as in the table above; off allocates what BASE
allocates, to the byte. (At af0d58be9e, MJS 261226-053027-350b4c: +0.535 ms and +0.538 ms.)

What the pictures show, and what is left for the upscaler work to decide:

- **Unresolved is large** where the camera is near big surfaces: the cockpit of the flight scene (59% of the picture),
  the counter and floor of the shop, the near ground of the town street (40% in stage 5). These are the resolver's
  refusals (`between.c`: a wrapped coordinate, a part of another lens). When this was measured it also refused corners too
  near the eye and those without an exact earlier place; since m7-pace60x20afix1 both have a vector. FSR treats an unknown pixel as not moving, which is wrong for them in a turn. Lever: the resolver, not this file.
- **Standing people are often class 5** (object jump: `continuous()` or `pc_interp_object` refuses the pair), 3% to 14% of
  a town stage. The in-between picture snaps the same objects. Lever: the key and limit rules of `interp/keys.c`.
  Since m7-fsrlive20a an object of a kind without a limit is known while it and the camera stand; the shares above are from before.
- **The longest vector called known was 654.6 PS1 pixels** (boss room at 4x, pass 5485), more than the picture is wide.
  The limit is 4,096 pixels of the image; a consumer may want to treat anything longer than the picture as unknown.

## Tests

| Command | Checks |
|---|---|
| `bash tools/pc/vk_velocity.sh` | the renderer alone (`tests/vk_velocity.c`): every pixel of hand-computed scenes at 1x, 2x and 4x, clears, classes, order, random vectors; eleven wrong builds must fail |
| `make pc-vk-steady-test PYTEST_ARGS='-k pc_motion'` | the whole chain on synthetic scenes (`tests/pc_motion.c`, `tests/test_pc_motion.py`): camera pan and turn, an object against a still wall, a cut, a new object, a jump, wrapped and split polygons; wrong sign, wrong unit and mixed-up keys must fail |
| `bash tools/pc/velocity_play.sh BASE death shop boss matrix time` | the game (needs the disc; a disposable checkout): the twin against the build of BASE, the picture, the share of pixels with a vector per stage, the cost |
| `bash tools/pc/velocity_play.sh BASE played played2 screens save mines machine special weapons window` | the situations: both control schemes, lock-on, quick turns, pause, the save screen, START's map and options, every weapon and the empty hand, the focus lost; the twin and the classes per situation |
| `bash tools/pc/velocity_play.sh BASE unjudged scene flight` | must end FAIL: a group whose vectors were tried on no pass is inconclusive |
| `.venv/bin/python -m pytest -q tests/test_velocity_play.py` | the comparison's rules on dumps of the capture's form (what is left out and what is still refused), the weapons plan, the window's keys |
