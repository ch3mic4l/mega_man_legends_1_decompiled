## Video

The first picture of the port (M7 task 16): `pc_game` can show the display area of the software GPU's VRAM in an SDL3 window and write it as
PNG files. Both are opt-in; a plain `pc_game`, `make pc-game` and every automated step stay headless (no SDL video device needed: SDL's video
subsystem is not initialised unless `--window` is given, and `pc_game` runs with `SDL_VIDEO_DRIVER` and `DISPLAY` unset, as before).

**Sources.** `src/pc/gpu/display.{c,h}` (the display area and its conversion to 8-bit RGB), `png.{c,h}` and `framedump.{c,h}` (our PNG writer and
the confined file output) are in `libpcrt.a`, no SDL3. `src/pc/sdl/video.{c,h}` (the window, the texture, the event pump) is in `libpcsdl.a`; its header
has no SDL type. `src/pc/game/frontend.{c,h}` connects them to `pc_game`. `pc_game` now links `libpcsdl.a` and the static SDL3 (the pad input rides
the same event pump), so `make pc-game` needs the SDL3 build (`make tools` first, minutes the first time).

**What is shown.** The display area as the game last set it (`gpu_soft_display()`: GP1(05h) start x/y, GP1(08h) mode), re-read at every vblank:
width 256/320/512/640 from mode bits 0-1, 368 when bit 6 is set, height 240 (480 only when bit 2, 480 lines, and bit 5, interlace, are both set: `(mode & 0x24) == 0x24`); 15-bit pixels expand each 5-bit channel `c` to
`(c << 3) | (c >> 2)` (31 -> 255, mask bit ignored); 24-bit mode (bit 4) is handled (bytes R, G, B in memory order from the row's first halfword,
`w * 3 / 2` halfwords per row; hand-derived in `pc_videotest`) though the game has not been seen to set it; the area wraps at the VRAM edges as the
hardware's counters do; GP1(03h) (display off) is a black picture. [A] The size comes from the mode bits only, not from the ranges GP1(06h)/(07h):
the game's `PutDispEnv` sets both from one rectangle, so they agree for it; a game that narrows the range for overscan would show more than a TV
does. Interlaced 480-line modes show the whole 480-row frame (VRAM is 512 rows), not one field.

**Through Vulkan (developer switch).** `MML_VK_PRESENT=1` in a build made with `make pc-vk-game` replaces SDL's renderer by
`src/pc/sdl/video_vk.c` and `src/pc/gpu/vk/present.c` for the same picture, fits and filters; off, and in every ordinary build, the path here is
unchanged (`docs/design-2.0/renderer-plan.md`, "The presenter"). With `--renderer vulkan` the window takes the game's picture from the renderer's image at its scale: `docs/design-2.0/scale-play.md`; with `--smooth-edges` drawn twice as large and shrunk: `docs/design-2.0/smooth-edges.md`.

**The hook.** The picture is taken from a vblank observer of the virtual clock (`pc_clock_set_vblank_observer`, `src/pc/runtime/clock.h`, step 4):
called once for every counted vblank, in order, right after the counter and the pad refresh and before that vblank's VSyncCallback function. The
game's own code is not involved (no new `PC_HOOK` site). The window and the dumps are therefore per vblank (60 a second of model time), not per
game frame; the game's frame loop spends 2 vblanks per pass here (600 passes = 1,207 vblanks). `--dump-frame N` counts vblanks of the clock
(`pc_clock_vblanks()`, the counter `Frame_vsync_count` accumulates from), not passes of the loop. Installing either option also installs the software GPU
as the `DrawOTag` sink (`gpu_soft_reset()`, `gpu_soft_install()`): `pc_game` did not do that before, so VRAM stayed empty; a plain run still does not
(it draws nowhere, as before, and its RAM comparison is unaffected: VRAM is not in `ps1ram`).

**Options** (also in `pc_main.c`'s header):

| Option | Effect |
|---|---|
| `--window` | opens the window (resizable, first size `--scale` x 320x240, default 2; the picture letterboxed, nearest-neighbour scaling, so aspect and integer scaling are left to SDL's logical presentation), presents once per vblank, **paced to 60 presents a second** (it is a real-time view: the boot's CD time is paced too, so the first seconds are slow; a run that falls behind does not catch up in a burst). The keyboard and gamepads reach port 1 through `pad_sdl` (mapping in `pad_sdl.h`). Closing the window, SDL's quit event (also SIGINT/SIGTERM) or confirming Quit game ends the run: `pc_game: window closed`, exit 0. No device: `pc_game: setup error: the picture: --window: SDL_Init: ...`, exit 2. |
| `--scale N` | the window's first size, 1..8; needs `--window` |
| `--dump-frame N FILE` | repeatable (up to 64): the display area as it is at vblank N (N >= 1) written as an 8-bit RGB PNG (our writer: stored deflate, CRC-32, Adler-32; no new third-party code; big files, 230 KB for 320x240), prints `pc_game: dumped vblank N (WxH) to PATH`. Headless or with `--window`. FILE is absolute or relative to the repository root and must resolve under `<root>/build` (`src/pc/runtime/outpath.h`: no symbolic link in the path or as the file; the destination must be absent or a plain file with **one** hard link). Every destination is normalised and checked first, with nothing created, opened, truncated or removed; two dumps with the same normalised path are refused (the later one is named); a file name starting with `.pcout-` is refused; only then is each directory tried with a file made and removed again, so a bad path is exit 2 before the game starts (`pc_game: setup error: the picture: --dump-frame N: ...`). Every refusal message of the output paths (`outpath.c`, `framedump.c`, `ramhash.c`, `frontend.c`) says its reason first and ends with the path (an errno text sits before the path too), so a buffer that cuts a very long path short never cuts the reason (`tests/test_pc_ramhash.py`, `test_a_long_destination_keeps_the_reason_of_its_refusal`: absolute paths of 200, 254 and 290 characters). A dump goes to a uniquely named, exclusively created temporary (`.pcout-XXXXXX`, `mkstemp`, in the destination's directory, so no requested destination, existing file or link can be one), is fsync'd, and renamed over the destination; before the temporary is made and again just before the rename the destination must still be the same file (device and inode; absent stays absent) with one link, so a link or file put there after the start is refused (`pc_game: ... changed since the start of the run`, the run stops) and the destination is left as it was. FILE.tmp is therefore an ordinary destination of its own and is never touched by a dump of FILE. **With `--ramhash`/`--ramlines` the outputs of the run are validated together**: `pc_game` resolves the RAM writer's names first (`pc_ramhash_names`: the page result, and the lines result when `--ramlines` is given, each as written and behind the directory's real path), then looks at every dump destination against them and against each other (`pc_frontend_check`, nothing created, opened, truncated or removed), and only then opens the RAM writer and the frontend. A dump that is either of those names, in either option order and under any spelling (`dir/./X`, `dir/../dir/X`), is `pc_game: setup error: the picture: --dump-frame N: ... is one of the files the RAM hash output writes` with exit 2 and every file that was there unchanged; the lines name counts only when `--ramlines` is given. A dump the run ended before (`--frames`) is `pc_game: --dump-frame N: the run ended at vblank M` and exit 1. A stop at a `pc_missing_*` stub before it is that stop. |

`tools/pc/game_run.py` passes the options on: `--dump N [N ...]` is `--dump-frame N build/pc/frames/vblank<N>.png` for each N, `--dump-frame N FILE` goes
through; `make pc-game DUMP="300 600"` is the first. It prints `pc-game: dumps: written 300, 600` (and `not reached ...`). It never passes `--window`
(`pc_game --window` is run by hand; no automated step opens a window). The PNGs are game output: they stay under `build/` and are never committed.

**Test.** `pc_videotest` (`src/pc/videotest/`, in `make pc-test` and `make pc-san-test`; `tests/test_pc_video.py` is its Python half): the CRC-32 and Adler-32
check values; the RGB conversion on a synthetic VRAM (every hand-derived pixel, the expansion, the wrap in x and y, the 24-bit packing, a blank
display, a buffer one byte short); the display area as GP1(05h)/(08h)/(03h) set it (every width, 480 lines, 24-bit, the largest start); the PNG writer
and the confined output (files written under `build/pc/videotest-work/`, decoded with `zlib` only by the Python test against the same pixel formulas,
including a 240,200-byte image of four stored blocks; the refusals: outside `build/`, `..`, a symbolic link as directory or file, a hard-linked
final file, a directory as the file; destinations named like the old fixed temporary in both orders (each its own file), duplicates under two spellings, the reserved prefix, an existing `FILE.tmp` kept through a failed and a good setup, a destination turned into a hard link, a symbolic link or a new file after start-up; a dump equal to each of the RAM writer's result names (as written and as `dir/../dir/./X`, either position among two dumps; an existing file kept, nothing created; the lines names only when the lines file is part of the run; `tests/test_pc_ramhash.py` runs the same on `pc_game`, with a combined `--ramhash`/`--ramlines`/`--dump-frame` run that writes all its outputs); the four bit-2/bit-5 combinations of the display height); then the window on SDL's dummy video driver, with a conflicting `SDL_VIDEO_DRIVER`/`SDL_VIDEODRIVER`/`SDL_RENDER_DRIVER` in the environment and no `DISPLAY` (every open sets the hints with `SDL_HINT_OVERRIDE`, fails before creating a window if one is refused or does not read back, and checks `SDL_GetCurrentVideoDriver()` is `dummy`; a real window is never opened in a test) (open, present, the picture kept, a size change, quit by event and by
Escape as a menu request, a key reaching the pad core, the pacing lower bound, the refusals). `pc_padtest` also checks the clock observer (once per counted vblank,
in order, before the callback, not while vblank handling is off, nested vblanks included, kept across `pc_clock_reset`).

**What it shows today (2026-10-03, `make pc-game DUMP=...`, `--frames 6000`; `pc_game` then stops at `pc_missing_func: Title_draw_lower_quads`).** Vblank 100 and 300:
black, 256x240 (the boot's CD loads; the game has not set a display yet). Vblank 450: 320x240, the title demo's sky and sea, dark (fading in), a small
airship at the right edge. 600: the same, brighter, the first line of the opening text ("In a world covered by endless") rising from the bottom. 1000 to 4000: the
opening text scrolling by line (white, anti-aliased, over the sea and clouds, readable: "...Mother Lode...", "...Diggers..."), the airship drifting across.
6000: "Duty... Power... Who can say what truly motivates the Diggers?", a sea marker tower rising from the water. So textured, semi-transparent and
shaded primitives and the sky background render; no garbage and no gap is visible. The PRESS START screen and the New Game menu are later than the point
where `pc_game` stops (the Redux boot smoke's title is at its frame 1805, `make smoke`'s first-stage screenshots show the player in a dark room); the
pixel comparison with Redux at one game frame is task 17, not this one.

### Overlay layer

2.0's layer over the finished picture (m7-overlay20a; `docs/design-2.0/renderer.md`, option O): text, message windows, filled boxes, ring
segments and pictures at the window's own resolution, for the skip prompt, the play timer, the crosshair and the save messages. The Options
pages and the Skip prompt (pc-skip.md) use it; nothing draws by default. No game hook: it reads the game's font from the software VRAM and four tables of the game,
writes neither the game's memory nor the VRAM, and the dumps never hold it.

- **Layers of a picture** (`overlay_layers.c`, m7-optmenu20afix1): each feature has a fixed slot, from the bottom crosshair, play timer, Skip
  prompt, Options window. It gives its slot a function once, with `pc_overlay_layer_set`; `pc_overlay_compose` asks each for its list once a
  picture, and `on_vblank` in `frontend.c` hands the joined list to the presenter. That is the only place, so a new feature adds no line
  there (`overlay.h` shows what each slot's owner calls). The developer's test card has a slot too and replaces all others.
  - A picture holds 64 elements and 1,024 letters. If the layers want more, the upper ones keep theirs: the end of the lowest is left out,
    and the log says so once.
  - If no layer has anything, the presenter gets no list and works as without the overlay; the font is not even looked at.
- **Interface** (`src/pc/features/overlay/overlay.h`, no SDL type): a feature fills a `PcOverlay`, a fixed-size list. An item hangs from a
  corner (or the centre) of the shown picture; every length is a fraction of the picture's height, so nothing is stretched, also in the
  `stretch` fit. `pc_overlay_item_draw` turns an item into an RGBA bitmap; a presenter places and blends those bitmaps, and mixes a
  window's inside with the picture ("A window's inside" below), so another presenter needs its own version of
  `src/pc/sdl/overlay_sdl.c` and nothing else.
- **SDL presenter:** `pc_video_set_overlay` names the list; `pc_video_present` draws it between the game's texture and
  `SDL_RenderPresent`. Each item keeps a texture and is drawn again only when its look or the picture's height changes; moving it costs
  nothing. An empty list makes no SDL call and no allocation. An item that fails is left out with one message; the game goes on.
- **Font and window style** are the game's (user 2026-12-21), so the layer matches the game's message boxes. `pc_overlay_font_read` takes the
  letters from the font page at VRAM (960, 256) while the game runs, their steps from `Moji_glyph_advances`, the palette through
  `Moji_colour_cluts[0]` and the window's colours from `Moji_window_colours` and `Moji_window_gradients`. Nothing of it is in git or in the
  program: `overlay_font.c` holds only which text code shows which character. A feature calls it before it fills its list; it costs one
  comparison while nothing changed. Size `PC_OVERLAY_GAME_TEXT` is the game's own text size; letters are enlarged without smoothing.
- **A window's inside** is the game's operation, per channel, on whatever lies behind the window: B minus one colour, not below 0, then the
  mean of that and a second colour (m7-overlay20afix1). `pc_overlay_item_inside` gives the area and both colours; the presenter does the two
  steps there first, then blends the item's bitmap, which holds only the frame, over it.
  - A renderer with blend modes draws two flat quads: a reverse-subtract blend (destination minus source), then an ordinary blend at alpha
    128. It works in 8 bits and the game in 5, so a channel can end up to one 5-bit step higher. OpenGL takes the subtracting mode only when
    colour and alpha use the same operation.
  - SDL's software renderer has no such mode (`SDL_SetRenderDrawBlendMode` refuses it): the presenter reads back what is drawn there so
    far, mixes it with `pc_overlay_inside_mix` in the game's 5-bit arithmetic and draws the result. Over the game's own picture this is exact.
  - The Vulkan presenter (`src/pc/gpu/vk/present.c`) draws no overlay yet. It needs two pipelines for flat quads after the picture:
    `VK_BLEND_OP_REVERSE_SUBTRACT` with both colour factors `ONE` and `taken` as the colour, then `VK_BLEND_OP_ADD` with constant factors of a
    half and `added`; alpha keeps the destination's. Then the bitmaps, premultiplied (`ONE`, `ONE_MINUS_SRC_ALPHA`), all in list order and
    into a UNORM target (an sRGB one would blend other numbers).
- **Our own letters:** a character the page lacks, and every character until the game has loaded its page (or while something else lies
  there), gets a cell drawn from our own strokes in the same palette. No font file and no licence notice.
- **Test card:** `pc_game --window --overlay-test-card`. `tests/test_pc_overlay.py` checks its pixels at two window sizes in each fit
  mode, the work done by an empty layer, and equal RAM, VRAM and pictures over the first 700 vblanks of the boot with the card on and off.
  It also checks a window's inside over five backgrounds and every level of each channel, and each window of the running game (New Game to
  the first ruin) against ours over the same picture, with the software renderer and, given a Vulkan driver, with SDL's Vulkan one.

### Keyboard and mouse names

The [button picture study](../design-2.0/glyphs.md) records the width limits and the choice of option B.
`features/key_names.c` adjusts the sprites emitted by Moji_run_windows before drawing. It uses
the same GPU selection path as the watched font, so both renderers see the same strips. Options
draws page controls as overlay text. The skip prompt and launcher already use text for keys.
Use `--glyphs off` for the original page. With the US extract and SDL built, run
`tests/test_pc_glyphs.py` with GLYPH_SHEET and KEY_ROWS set to private output paths to save
the font samples and the before and after sheets beside the row data. Keep those pictures local.

### Skip cutscene

In a file of its own: [pc-skip.md](../pc-skip.md).

### Flicker capture

A developer option, off by default (m7-flickcap1; `docs/design-2.0/renderer.md`, "F. Flicker"; results: `docs/design-2.0/flicker.md`):
`pc_game --flicker-log FILE [--flicker-passes FIRST:LAST]`, FILE under `build/`. It says which patches of the picture changed and came back
within 8 passes, and why. `tools/pc/flicker_report.py FILE` sums a log up. Not together with `--dump-gpu-at` (both use the GPU's one tap).

- **What it watches** (`src/pc/features/flickcap/`): the GPU's input (tap and ordering-table sink), the last four painters of every pixel
  (`gpu_soft_set_history`), and the drawing code's reports: `PC_HOOK(draw_tile)`, `draw_source` and `draw_reject` in `world_draw.c`, `shadow.c`
  and `model_tables.c`, which name the object being drawn, its depth, and each face or object left out. It writes no game memory:
  `tests/test_pc_flickcap.py` compares the RAM hash at 13 checkpoints of a new game with the capture on and off.
- **`P` line, one per pass:** moment, vblank, the buffer shown and the one drawn into, the table walked and the pass that built it, counts of
  packets, primitives, `dropped_size`, clamped vertices, polygons torn by the drawing offset (`wrap_prims`), near rejects (objects, model
  faces), faces culled with a corner too near to project, tile lists cut short, model faces rejected as off screen though their box is on it,
  order changes, detail-level switches (and those that went back), pixels nothing painted, and flicker pixels by cause.
- **`timing` column:** `D` the shown buffer is the one drawn into, `W` it is not the one of the last picture, `S` no change of buffer, `T` the
  table walked is not the one the last pass built; `-` in step.
- **`F` line, one per patch of 24 pixels or more** that came back: the passes, pixels, cause, box, what was there and what stood there instead
  (`kind:id:command:texture box`; a tile's id is its cell, any other the record's PS1 address). The causes are listed in `flickcap.h`.
- **Limits:** a packet is named after the last source reported before it, so what an overlay draws with its own code carries the id of a map model or
  object before it. `moved` is motion, not flicker, and the report leaves it out, unless most of the picture is back after exactly one pass, pass after pass:
  then two pictures take turns, and the report names the span (`alternating`). A cause is that of the change in the drawing, not a judgement
  that it is a fault: blinking lights and an actor's invulnerability blink show up too (`shade`, `srcgone`). At most four layers a pixel are
  known, so `cover` can hide an order swap deeper down.

