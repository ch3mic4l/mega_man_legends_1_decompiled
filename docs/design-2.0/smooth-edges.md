# 2.0 renderer: "Smooth edges"

Task m7-smoothedge20a. An option of the Vulkan renderer, off by default: the scene is drawn twice as large in each
direction as the scale the player chose and shrunk to that scale, so an edge between two faces is a blend instead of a
staircase. It stands on [scale-play.md](scale-play.md) (the scale in play) and uses the place that document keeps for
filters of the whole picture. With the option off, and with the original renderer, nothing here runs.

    pc_game --renderer vulkan --window --scale 2 --smooth-edges     # drawn at 4, shown at 2

## What the player gets

| | |
|---|---|
| Row | `Smooth edges` on the Graphics page, `Off` / `On`, `graphics.smooth_edges`, `Off` by default |
| With the original renderer | greyed: `Needs the High resolution renderer` |
| Above 4 times the original size | the row says `Only up to 4 times the original resolution`; the picture is the one without the option |
| No memory for the larger picture | the picture at the chosen size without the option; one line on stderr |
| Text, menus, HUD, message windows, backgrounds, films | not touched, to the pixel |

The row waits for the Renderer row (`.built = PC_OPTION_LATER`). Until then two developer switches choose:
`--smooth-edges`, and `--smooth-edges-at VBLANK:0|1` (up to 32 times), which does what the row's change handler does.
**One function reads the choice**, `pc_smooth_edges_option()` in `src/pc/features/smooth_edges.c`; the row needs no
change there. The line to change when the Renderer row is live is the row's own `.built` in `option_table.c`.

## How it works

1. `render_scale.c` asks the renderer for a picture of N x K: K is `pc_smooth_edges_factor(N)`, 2 with the option on
   and 2 N at most 8 (the renderer's limit), else 1. `gpu_vk_set_picture` makes the images at N K. A change of the
   option is a change of the scale: at a frame edge, VRAM carried over as words.
2. The presenter copies the display area at N K into `pic`, as it does at every scale.
3. `picture_filters()`, first of all filters: `shrink.frag` gives each pixel of the picture at N the mean of its K x K
   samples **in linear light** (the sRGB curve undone, the mean, the curve again). A mean of the stored values would
   make every blend too dark. A block of equal samples is passed on as it is, without curve or rounding.
4. The window places, filters and overlays the picture at N as it would without the option.

Flat pictures stay exact because of 3 and of one property of the renderer: rectangles, sprites, fills, copies and
quads that are plain sprites are drawn as whole original pixels at every scale ([renderer-scale.md](renderer-scale.md)),
so each of their blocks has four equal samples.

`gpu_select_scale()` stays N, the scale the player chose; `gpu_select_shrink()` is K. Everything that reported a scale
reports the same number with the option on.

**What the next filter must know** (FSR 1 on this presenter, m7-fsr1vk20a): inside `picture_filters()` take the picture
from `out` (its descriptor set, `w` and `h`), not from `pic`. With the option on `pic` is K times too large and `out`
is the shrunk picture; with it off `out` is `pic`. Either way it is the picture at the player's scale, UNORM with the
sRGB curve in its values, in the layout a shader reads, and the frame's command buffer is outside any render pass.
Make an image of its own, draw with `draw_into` (its pass ends with the barrier a following shader needs), put it in
`out`. An image of the presenter may only be made or dropped with no frame in flight, as `make_small` is.

## Why not multisampling

Multisampling (MSAA) also gives smooth edges, and for less shading: the pixel shader runs once a pixel and only the
coverage is taken several times. It was not chosen. This renderer reads its own picture back all the time: textures,
palettes and blends live in the same VRAM image that is drawn into, so each multisampled image would have to be
resolved before every such read, many times a frame, and a resolved edge read as a texture or blended again is no
longer one of the game's colours. The transparent texels that cut out trees, fences and characters are decided in the
shader, so multisampling would leave their edges as they are, and the hairline cracks between faces, which come from
coverage, would stay as well. Drawing larger costs four times the pixels, but it treats all of these alike, needs no
change to how the game's pictures are drawn, and uses only what the scale already had to prove. Its cost is paid by
the graphics card alone.

## Memory

The renderer's images grow with the square of N K, so the option takes what the scale 2 N takes, and the presenter
holds two pictures: 320 N K x 240 N K and 320 N x 240 N, four bytes a pixel.

The renderer's images and buffers, in MiB (job 261223-041036-622ceb, the `limit` case; the driver's own needs not counted):

| Scale chosen | Off | On |
|---|---|---|
| 1 | not measured | 26 |
| 2 | 26 | 74 |
| 3 | 46, worked out | 154 |
| 4 | 74 | 266 |
| 5 | 110 | 110, not in force |
| 6 | 154 | 154, not in force |
| 7 | 206 | 206, not in force |
| 8 | 266 | 266, not in force |

"Off" at 2 and 4 is the row "On" of half that scale: the same images. Drawn at D (D from 2 to 8) the
renderer holds 10,944,512 + 4,194,304 D x D bytes: that gives all six measured sizes to the byte, and the 46 MiB at 3. The presenter's two pictures come on top: 5.9 MiB
with the option on at scale 2, 23.4 MiB at 4.

When the memory is refused, the order is: the size the player chose without the option, then one scale less at a time,
then the original renderer. The player's scale is never given up for the option.

## Cost on a graphics card

    make pc-vk-sdk && bash tools/pc/vk_scale.sh captures && .venv/bin/python tools/pc/smooth_edges.py cost

(a game-data job on the machine with the card, after `make check`). It prints the milliseconds of a frame at each
scale, option off and on, for the nine captured frames, and the name of the device that drew them.

## Tests

- `make pc-vk-smoothedges-test [VK_SWDRIVER=1]` (`tests/test_pc_smoothedges.py`, `tests/pc_smoothedges.c`), no game
  data: flat frames exact; every pixel against the mean worked out in double precision; pictures from memory; the
  limit; a device without room; a refused allocation at each allocation; 20 random orders of option, scale, renderer
  and window size with every Vulkan object counted. Each check has a planted fault that it must catch. With
  `MML_VK_VALIDATION=1` and the Khronos layer the random orders must also be silent.
- `make pc-vk-smoothedges SMOOTH_ARGS=pictures|moments|states|play|cost` (`tools/pc/smooth_edges.py`, needs the disc): the game's
  own frames and runs. `states` holds this definition: with the same input, a run with the option on, off or switched
  on the way gives on every pass the same game RAM as the original renderer, the same RAM hash chain and the same
  sound. No exception.
  `play` runs whole stretches of the game in a window: at 48 vblanks each, not picked, the option's window must be the
  mean worked out in Python from the window of a run at twice the scale, and a run with seven switches must show
  exactly what the run with the setting in force shows.

## Limits, on record

- A polygon that is not a plain sprite is part of the scene, also where a menu uses one: its edges are smoothed.
- At the original size only, a flat picture that the game stretches (its rectangle is larger or smaller than its texture) can
  show the neighbouring texel in single rows or columns with the option on: exactly half way between two texels the graphics
  driver chooses at scale 1, and every larger drawing takes the higher one ([renderer-scale.md](renderer-scale.md)). It is the
  same step a change from scale 1 to scale 2 makes. In the nine captures it is one row of a wall panel in the shop (row 115,
  12 pixels; 14 in the talk there), and one pixel of the airship in the story after a GAME OVER (312,62: a quad one pixel wide whose
  corners are no even stretch); no pixel of text, a menu or the HUD. `pictures` and `moments` allow such a pixel only where the tie is
  worked out from the drawing command, each half of the quad from its own three corners, and nothing was drawn over it.
- Going from N with the option to 2 N without it keeps the images; every other change makes them again and shows, until
  the game has drawn both of its pages, enlarged original pixels (scale-play.md, "A change of scale while running").
