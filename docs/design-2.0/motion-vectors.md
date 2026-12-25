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
| b | 0 (kept free) |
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
| 2 | no-record | the polygon has no projection record: 2D (status display, menus, text), lines, rectangles, a corner the recorder lost |
| 3 | cut | the pass cannot be compared with the one before: a camera cut, a change of stage or area, a menu or movie pass, a missed pass, a frame list that was not whole (`interp/eligible.c`) |
| 4 | new-object | the object has no part with this key in the pass before |
| 5 | object-jump | the object is there in both passes but moved farther than its kind ever moves in one pass (a reused slot, a teleport) |
| 6 | unresolved | a record exists but gives no earlier place: a wrapped coordinate, a projection the resolver does not model, a vector that is not a number or longer than 4,096 pixels |

A polygon is known only if all its corners are; otherwise it takes the class of its first corner that is not.
`pc_game` prints the polygons per stage and class when it ends (`motion: stage ...` lines).

## Where the numbers come from

Nothing new decides what moved. The answers are the interpolation resolver's (`interp/between.c`, `resolve()`):
the same record of a corner (`precise/record.c`), the same history of two passes (`interp/history.c`), the same
object keys (`interp/keys.c`) and the same cut rules that place the in-between picture. `resolve()` now also
says why it has no answer; `pc_between_motion` turns one answer into a vector:

- exact corners (Steady models, or the depth picture's corners): the earlier exact place minus this one;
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
- Semi-transparent polygons leave no vector; what is under them keeps its own. FSR's reactive mask is U2-6's.
- Texture animation and palette changes do not move a surface: the vector is that of the polygon.
- A sprite-shaped quad without a key is class 2 or 6; counts per stage are in the report of the task.

## Tests

| Command | Checks |
|---|---|
| `bash tools/pc/vk_velocity.sh` | the renderer alone (`tests/vk_velocity.c`): every pixel of hand-computed scenes at 1x, 2x and 4x, clears, classes, order, random vectors; eleven wrong builds must fail |
| `make pc-vk-steady-test PYTEST_ARGS='-k pc_motion'` | the whole chain on synthetic scenes (`tests/pc_motion.c`, `tests/test_pc_motion.py`): camera pan and turn, an object against a still wall, a cut, a new object, a jump, wrapped and split polygons; wrong sign, wrong unit and mixed-up keys must fail |
| `bash tools/pc/velocity_play.sh BASE death shop boss matrix time` | the game (needs the disc; a disposable checkout): the twin against the build of BASE, the picture, the share of pixels with a vector per stage, the cost |
