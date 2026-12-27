# 2.0 renderer: the scale in play

Task m7-scaleplay20a (V9's second half; the renderer's half is [renderer-scale.md](renderer-scale.md), the plan
[renderer-plan.md](renderer-plan.md)). With the Vulkan renderer, `--scale N` (N = 1 to 8) draws the 3D scene N times as
large in each direction **and shows it at that size**: the window's picture comes from the renderer's own image on the
graphics device, not from a copy at the original size. Without `--renderer vulkan` nothing here runs and the game is as
it was.

    pc_game --renderer vulkan --window --scale 4        # the scene at four times the size, in a window that fits it
    pc_game --renderer vulkan --scale 4 --frames N ...  # headless: drawn at 4, nothing shown

## The option

The player chooses the scale in the row **Resolution** of the Graphics page (`graphics.resolution`, m7-gfxrows20a): Original (320x240), 2x, 3x,
4x, 6x, 8x or Display. The row can be used while the High resolution renderer **runs**, which is what the row Renderer said at the program's start;
a change shows at the next frame. **Display** is the smallest whole scale at least as large as the 320x240 picture in the window, at most 8, with
the fit in force (`pc_video_picture_size`), looked up every vblank, so it follows a resized window, full screen and the Scaling row; a minimised window
changes nothing. The row's help line says what is in force where that is not the value itself: `Follows the window. Now 4x.`, `Not enough graphics
memory for 8x. Now 5x.`, `This window can only show the original size.`, `This run was started with a fixed scale: 2x.`

The switches below are for developers; `--scale` wins over the row for its run and is not saved:

| Switch | Meaning |
|---|---|
| `--scale N` | as ever the window's first size; with `--renderer vulkan` also the scale the scene is drawn at (allowed without a window then) |
| `--scale-at VBLANK:N` | another scale from that vblank on, up to 32 times: as a change of the row does |
| `MML_SCALE_KEYS=1` (environment, with `--window`) | developer keys: F9 one scale down, F10 one up |
| `MML_SHOW_LOADING=1` (environment, with `--window`) | the window also shows the pictures `game.fast_loading` leaves out (`tools/pc/frame_rate_play.py`) |
| `--dump-shown` (with `--window`) | every `--dump-frame V FILE` writes the window as shown at vblank V (PPM, the window's size) instead of the display area; the pad is then the press script's (`--press`, `--press-file`), not the window's keys, so a window run takes the same input as a headless one. Only the Vulkan presenter keeps what it showed: a window on the original renderer (or after the presenter stopped) ends the run at the first such picture with the line `--dump-shown: the window's picture of vblank V was not shown through Vulkan`, never with another picture in its place. The presenter waits up to 10 s for a free image and 30 s for the device then (a player's window: 20 ms and 2 s), so a loaded machine is waited for; a picture that is left out all the same is never answered with the one before it (`test_a_capture_waits_long_and_a_player_does_not`) |
| `--unpaced` (with `--window --dump-shown`) | the test window does not wait for the next 1/60 s (`scale_play.py --part pace`: same memory, sound and pictures) |
| `--trace-passes` | one line a pass with a hash of the game's RAM (the twin test below) |

Everything reads the choice through **one function**, `pc_render_scale_option()` in
`src/pc/features/render_scale.c`: `--scale`'s, else the row's (the number in the value's name; for `display` the window's). The row's change calls
`pc_render_scale_set(N)`; it is made at the next frame edge (`pc_render_scale_frame`, in the frontend's vblank before anything reads the picture).

What the player is told, one line each on stderr: `pc_game: scale N` (N above 1, or a change);
`pc_game: scale N does not fit this graphics device; using scale M`; with `--renderer shadow` that the scale then sets
only the window's size; and once, if the window cannot take the picture from the graphics device, that it shows the
original size.

## Who reads the picture, and what they get at N > 1

The rule of [renderer-scale.md](renderer-scale.md) carries all of it: the game's VRAM is 1024 x 512 words at every
scale, word for word what scale 1 has; the scaled image is a second view that only the window reads.

| Reader | What it gets at N > 1 | Where it was run |
|---|---|---|
| The window (`pc_video_present` with the area, `vkpresent_draw_vram`) | the display area of the scaled image, w N x h N samples, converted on the graphics device and placed as a picture of w x h | `pc_scaleplay shown N` for N = 1, 2, 3, 4, 8 (every pixel of 36 windows each); `scale_play.py --part shown` (the game) |
| The window without the Vulkan presenter (it could not start, or was lost for good) | the original size, from VRAM words as before; one line says so | `pc_scaleplay lost`; `alloc` |
| Screenshots and frame dumps (`--dump-frame`, `--dump-at`, `pc_frametarget_write`) | the original size, from VRAM words: equal at every scale | `scale_play.py --part chains` (pictures equal among the scales) |
| `--dump-shown` (new) | the window's own pixels, overlay included | `scale_play.py --part shown` |
| Films | none exist in this game ([renderer-plan.md](renderer-plan.md), "The sink switch": no call of the MDEC library; the opening is drawn in real time) | read |
| The 24-bit display mode | the original size from VRAM words (`frontend.c`: an area with `depth24` is never handed over as the renderer's picture) | read; no moment of the replays uses the mode |
| Backgrounds the game copies inside VRAM (save screen, menus: GP0 80h) | the copy works in words; each written word fills its block of the scaled image (enlarged pixels, as at scale 1) | renderer-scale.md's tests; `pc_scaleplay change` (copies in the random frames) |
| The frame list (m7-framelist20a) | built (`src/pc/gpu/vk/framelist.c`); it keeps commands, not pixels, so the scale does not reach it | read |
| The game's own VRAM reads (GP0 C0h) | words | renderer-scale.md's tests; `scale_play.py` (RAM equal on every pass) |
| The software GPU as state keeper (`gpu_select_vram`, GPUSTAT, the display area) | words; the overlay's font, the capture tools (`gpucap.c`, `flickcap.c`) and the frontend read through it | `pc_scaleplay` (every case compares `gpu_select_vram`) |
| The fall back when Vulkan fails in play | the software GPU gets the VRAM words and draws on; the scale is 1 from then on and the window shows the original size | `pc_scaleplay alloc` (each failure that ends there), `pc_gpuselect fallback` |
| `--renderer shadow` | stays at scale 1: `gpu_select_set_scale` refuses a larger one ("the shadow mode compares the two renderers at the original size: its scale stays 1"); the game goes on and prints the line above | `pc_scaleplay rules` |

## The path of a picture

1. The renderer and the presenter share **one device**: the presenter (`present.c`) opens it for the window, and at
   the first picture shown, whatever it is, the renderer moves onto it (`bring_renderer`, `gpu_vk_move`: VRAM read as
   words, its objects made again on the new device, the words written back). The words are original pixels, so the move
   has to come before the game's first own picture: until m7-speed4x20a it came with it, and the
   first two pictures (vblanks 430 to 433 from power-on) had a few pixels in blocks of the original size: 2 and 26 at
   scale 2, 12 and 135 at scale 4. The case `opening` below pins it; the ruling is in
   [renderer-plan.md](renderer-plan.md#where-the-time-of-a-picture-goes). When the presenter closes or is lost the renderer moves back to a device of its own first. A renderer that cannot be moved has failed, and the switch falls back by its own rule. A renderer that **has
   failed** leaves too: its objects stay on the presenter's device until then, and the switch may notice the failure only
   after the presenter has closed. So `vkpresent_close` asks who has objects on its device (`gpu_vk_borrows`), not whether
   the renderer is well (`gpu_vk_on`). It is the one place that closes a presenter's device: a restart, other picture
   settings, the end of the window and a presenter given up all come through it.
2. `vkpresent_draw_vram` draws the display area of the renderer's image into the presenter's picture with
   `present_vram.frag` (the 5-bit channels widened as `pc_display_rgb` does, the area wrapping at the VRAM's edges), and
   waits for it: the renderer may draw on at once. No pixel passes through memory.
3. The window modes (aspect, integer, stretch, full screen, nearest or linear) place that picture by its **original**
   size, so at scale 1 the window shows exactly what it showed before, and a larger scale only puts more samples under
   the same rectangle.
4. The overlay (play timer, the options and prompts to come) is drawn by the presenter itself in the window's own
   pixels, after the picture's filter: it is as sharp at every scale as it was (`overlay.frag`, the items rasterised by
   the same `pc_overlay_item_draw` the SDL presenter uses).

**The images' layouts** are tracked at each use (`prepare_images` in `gpu_vk.c`, from the V14 speed work). `gpu_vk_picture`
draws what still waits and leaves the image in the layout a shader samples, which the presenter's descriptor names; the
renderer's next use takes it back from there. `objects_drop` forgets the layouts with the images, so after a change of
scale, a move or a lost device every new image starts undefined. `make pc-vk-scaleplay-layer` runs the changes, the move and
the loss under the Khronos validation layer: a software driver shows none of these faults in a pixel.

**The one place for picture filters** is `picture_filters()` in `present.c`: the scaled picture comes in (`pic`, w N x
h N), the picture for the window goes out, between step 2 and step 3. "Smooth edges" ([smooth-edges.md](smooth-edges.md))
and FSR 1 on this presenter stand there in that order. RCAS writes the window before the overlay.

## A change of scale while running

`gpu_vk_set_scale` at a frame edge: VRAM is read as words, the images are made again, the words are written back. The
game sees nothing: the words are the same. The scaled image then holds each word as a block of enlarged pixels, as a
run at scale 1 would have drawn it, until the game draws there again.

**What may differ from a run that had the scale from the start, and for how long.** Only the scaled image, never VRAM
words, game RAM or sound. It differs wherever something was drawn finer than a word before the change and has not been
drawn again since: on the synthetic frames that is the page drawn before the change, until the game's next frame on
that page (one frame later the other page still holds enlarged pixels; from the second frame nothing differs). In the
game it is the same while the game draws: the window equals the new scale's run within four vblanks (two of the game's
frames) in every change measured. While the game draws nothing (a still picture held during a load) the enlarged
pixels stay as long as the picture does: until the game's next frame, however long that is. `scale_play.py --part
shown` judges exactly this: from 16 vblanks after a change a pixel may differ from the new scale's run only if it
equals the old scale's run there and neither run has changed it since the change (`kept`); any other differing pixel
fails. The figures are on record in the task's report. Going down to scale 1 loses the finer samples at once: the image is
then the words themselves, and no pixel may differ from that vblank on. Going down to a scale above 1 (4 to 2) is as going
up: the image holds each word as a block until the game draws there again. Nothing is kept for a way back. The committed
test changes between 1 and 4 only; the other directions (2, 3 and 8, two changes on vblanks next to each other, the same
scale asked twice) were tried once by hand for the task's report.

## Memory

Scale N needs three images of 1024 N x 512 N (8192 x 4096 at N = 8, 128 MiB each) and the window's picture. When the
device refuses the memory, or its largest image is smaller, the renderer takes the largest scale below that works and
the line `scale N does not fit this graphics device; using scale M` says so; the same when only the window's picture
has no room (the presenter asks the renderer to go one scale down). If not even scale 1 can be made the renderer has
failed and the game goes on with the original renderer. Never a crash: `pc_scaleplay alloc once|from` plants a failed
allocation at every allocation of a short play in turn.

## Tests

- `make pc-vk-scaleplay-test [VK_SWDRIVER=1]` (`tests/test_pc_scaleplay.py`, `tests/pc_scaleplay.c`): synthetic frames
  through the switch, the game's window code and the presenter on SDL's offscreen driver; planted faults (`MUTANTS`), each
  failing its case. Where a case asks whether a change of scale or a move to another device kept VRAM it reads the
  Vulkan GPU's own VRAM (`gpu_vk_read_vram`): the switch's copy (`gpu_select_vram`) is renewed only after a command,
  and neither is one.
  The `order` cases (`tests/pc_scaleplay.c`, `case_order`) fail a submit and then close, restart, resize and fall back in
  every order named in the test and in random ones; the test keeps its own list of open devices and the images on each.
- `make pc-vk-scaleplay [VK_SWDRIVER=1] [SCALE_PLAY_ARGS=...]` (`tools/pc/scale_play.py`, needs the disc): the
  moments of `tools/pc/vk_shadow.py` at scale 1, 2 and 4, with changes of scale at random vblanks, with random input,
  and in a window; a second set of moments (`config/pc_scale_play_moments.yaml` with `--press-file
  config/pc_play_death.press`: a street, a shop, talking with a choice, a list over the scene, two pages of the START
  screen, a change of stage, the first fight, the game over, the attract scene, the title again) runs the same
  parts. Its definition: with the same input, a run on the Vulkan renderer at any scale, with or without
  changes of scale, gives on every pass the same game RAM as the original renderer, the same RAM hash chain and the
  same sound. No exception. A third set (`config/pc_scale_play_screens.yaml` with `--press-file
  config/pc_scale_play_screens.press`) holds the map, the options page and the save screen.
- `tests/test_scale_play.py` plants one fault in each thing `scale_play.py` judges: a bit of one pass's RAM hash, a page of
  one checkpoint, a sound of the same length, a fall back, another scale, a missing picture, a picture of another size.
- `tests/test_gfx_rows.py` (the two rows over a made-up device: every choice, order and failure) and `make pc-vk-gfxrows-test [VK_SWDRIVER=1]`
  (`tests/test_gfx_rows_live.py`, needs the disc: a player at the keyboard of the running game). `scale_play.py --by-rows` runs the replays with
  the rows in place of the switches. The live twin test has one exception to the definition above: the menu's sound for a press that changes a row
  of the Graphics page. A row that is greyed in one renderer refuses the press, so only the other run plays it. The twins run with that sound
  silent, and `test_the_menus_sound_is_the_only_exception` shows that with it they part at that very press.
- `make pc-vk-scaleplay-layer [VK_SWDRIVER=1]`: above, with five planted faults the layer must name.

## Limits, on record

- FSR 1 runs on either presenter. Vulkan keeps the usual Filter when either input dimension already fills the picture area.
- The frontend still converts the display area to RGB from VRAM words every vblank (the picture any other presenter
  shows, and `pc_video_last`): a readback of 1024 x 512 words a frame that the direct path does not need. Removing it
  is speed work still to do (m7-vkspeed20a cut the recording's costs, not this one).
- A change of scale costs a full VRAM read and write and new images: tens of milliseconds, one frame late at most.
- The overlay's blend inside the window is the graphics device's 8-bit blend, as with SDL's GPU renderers; against
  SDL's software drawing, which does the game's own sum on the 5-bit values and cuts off the half of an odd sum, a
  channel there can differ by half a 5-bit step: 4 of 255 measured, 5 allowed, 3 everywhere else (`pc_scaleplay overlay`
  prints both and the number of pixels judged by the wider limit).
- A real loss of the device also loses the renderer's VRAM: the renderer has then failed and the software GPU, which
  keeps the game's state, takes over.
