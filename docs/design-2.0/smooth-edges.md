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
| At 5 to 8 times the original size | the help line says `Only up to 4 times the original resolution`; the picture is the one without the option |
| No memory for the larger picture | the picture at the chosen size without the option; one line on stderr |
| Text, menus, HUD, message windows, backgrounds, films | not touched, to the pixel |

The row is live while the High resolution renderer runs, whatever the Renderer row says for the next start, and greyed
otherwise (m7-gfxrows20a). Two developer switches choose without it:
`--smooth-edges`, and `--smooth-edges-at VBLANK:0|1` (up to 32 times).
**One function reads the choice**, `pc_smooth_edges_option()` in `src/pc/features/smooth_edges.c`; the row needs no
change there. Each frame edge compares it with what the renderer was last asked for: the row also reads as off above 4x, and the
option table tells no one of a change that comes from the scale.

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

**FSR 1 comes after the shrink** (m7-fsr1vk20a): `picture_filters()` hands `enlarge()` the shrunk picture, or with the
option off the renderer's own. Either way FSR 1 gets the picture at the player's scale, and where the window is no larger in
both dimensions it passes that picture on to the Filter. A further filter takes its picture from `out` as well (descriptor set,
`w` and `h`), never from `pic`, which is K times too large with the option on. An image of the presenter may only be made or
dropped with no frame in flight, as `make_small` is.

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

(a game-data job on the machine with the card, after `make check`). It draws 60 frames of each of the nine captures at each
scale from 1 to 4, option off and on: 4,320 frames and 216 to warm up, under 5 minutes at up to 66 ms a frame. It prints the
milliseconds of a frame and the name of the device that drew them. `--passes N` takes another number of frames.
To measure again after a build, with the captures kept: `.venv/bin/python tools/pc/smooth_edges.py cost`.

## Tests

- `make pc-vk-smoothedges-test` (`tests/test_pc_smoothedges.py`, `tests/pc_smoothedges.c`), no game
  data: flat frames exact; every pixel against the mean worked out in double precision; pictures from memory; the
  limit; a device without room; a refused allocation at each allocation; 20 random orders of option, scale, renderer
  and window size with every Vulkan object counted. With FSR 1 on as well (`fsr`, `both`): the window equals, byte for byte, what
  the presenter makes of the shrunk picture given to it from memory, at the scales 1 to 4 and right after random changes of
  scale, option, FSR 1 and window. Each check has a planted fault that it must catch. With
  `MML_VK_VALIDATION=1` and the Khronos layer the random orders must also be silent.
- `make pc-vk-smoothedges SMOOTH_ARGS=pictures|moments|states|play|cost` (`tools/pc/smooth_edges.py`, needs the disc): the game's
  own frames and runs. `states` holds this definition: with the same input, a run with the option on, off or switched
  on the way gives on every pass the same game RAM as the original renderer, the same RAM hash chain and the same
  sound. No exception.
  `pictures --sheets` also writes the talk's close-up at scale 4 with neither filter, with one, the other and both.
  `play` runs whole stretches of the game in a window: at 48 vblanks each, not picked, the option's window must be the
  mean worked out in Python from the window of a run at twice the scale, and a run with seven switches must show
  exactly what the run with the setting in force shows.
  The title's label `Select Quit game` is ours and drawn after the shrink (point 4), so its pixels are no mean. Where a window
  shows it, that vblank's drawing commands are captured, from a run with the same RAM on every pass, and replayed at both
  scales without it. This picture is held to the mean, whole; the windows must be this picture outside the label's box, and
  the label over it inside: the frame's shades from the disc, the glass worked out, the letters those of the run without the
  option. No pixel is left out.

## Limits, on record

- A polygon that is not a plain sprite is part of the scene, also where a menu uses one: its edges are smoothed.
- Accepted difference (ruled 2026-12-23): at scale 1 only, a flat picture the game stretches can show the neighbouring texel where a
  pixel lies exactly half way between two (in the captures 12 to 14 pixels of one wall panel in the shop and one of the airship, none of text).
- Going from N with the option to 2 N without it keeps the images; every other change makes them again and shows, until
  the game has drawn both of its pages, enlarged original pixels (scale-play.md, "A change of scale while running").
