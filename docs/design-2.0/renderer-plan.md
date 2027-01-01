# 2.0 renderer: the work plan (after m7-vkbase1 and m7-vkcore20a)

This note follows the approved study [renderer.md](renderer.md) (R1: Vulkan renderer with a scaled VRAM; R2: precise
vertices and depth). It records what the first stage (task m7-vkbase1) built, what m7-vkcore20a added (rows V1 to V3: the
measured baseline, the semi-transparency modes, the mask test), how the two renderers are compared, and the rest of R1 and
R2 cut into tasks of at most one coder-day. It decides nothing new for the player: every 2.0 feature
stays an option, off by default, and the software renderer stays the default until the user says otherwise.

## Build ground (done in m7-vkbase1)

| Piece | Where | Notes |
|---|---|---|
| Vulkan headers | pinned in `tools/tools.lock` (`vulkan-headers`, `"optional": "vk"`, Khronos tag `vulkan-sdk-1.4.321.0`, sha256) | plain C headers, Apache-2.0 OR MIT; we use MIT |
| Shader compiler | pinned in `tools/tools.lock` (`glslang-src`, the same tag), built from source with CMake and Ninja | a build tool: runs on the build host, is never linked or shipped; BSD-style licences |
| Loader | none linked. `vk_device.c` opens the system's `libvulkan.so.1` (Linux) or, through `src/pc/win/vk_loader_win.c`, `vulkan-1.dll` (Windows) at run time and resolves every entry point itself (`VK_NO_PROTOTYPES`) | a machine without Vulkan still starts the game: the renderer reports that it cannot start and the software renderer goes on |
| Folder | `tools/pc/vk_sdk.py` puts everything in `$MML_VK_SDK`, else `${XDG_CACHE_HOME:-~/.cache}/mml1/vk-sdk/<key of the pins>` | outside the checkout by rule: a folder inside it (also through a symbolic link) is refused. No root, no system package |
| Build switch | `MML_VK=1` for `tools/pc/configure_pc.py` and `tools/pc/win/configure_win.py` (`make pc-vk`) | without it `src/pc/gpu/vk/*.c` are empty translation units (`present.c`: only the answer "not in this build"): `make pc`, `make win`, `make pc-check` and the release builds need no Vulkan file and are unchanged. With it and no complete folder the configure step stops and names `make pc-vk-sdk` |
| Shaders | `src/pc/gpu/vk/shaders/*.vert|.frag` (ours), compiled by the pinned compiler to C headers under `build/<dir>/vk/` | no SPIR-V in git |
| Notices | `tools/pc/notices.py`: a link that holds `gpu_vk.o` or `vk_device.o` gets the Vulkan-Headers notice from the folder's licence files, or the run fails | the headers are the only third-party text compiled into the program |
| Test driver | `tools/tools.lock` `mesa-vulkan-drivers-deb` (`"optional": "vk-test"`): Mesa's CPU driver from the pinned Ubuntu 24.04 package, unpacked without root by `vk_sdk.py swdriver` | a test tool for a machine or job image that has the loader but no driver; never linked, never shipped; MIT |

Commands: `make pc-vk-sdk` (fetch, verify, build the compiler), `make pc-vk` (build with the renderer and
`build/pc/pc_gpuvkcmp`), `make pc-vk-test` (the comparison below; `VK_SWDRIVER=1` uses the pinned CPU driver,
`VK_REPORT=1` prints the table without judging). `tools/fetch.py` (`make tools`) ignores the `vk` entries, so nobody
downloads them who does not ask for the Vulkan build.

**System packages: none needed** for the Linux build or for the test (the loader `libvulkan1` is already in the MJS job
image and on every desktop with a GPU driver). **Windows (MinGW):** the same headers and the same generated shader
headers; the generator passes the same flags. The job image has MinGW and `make win` runs there, and `MML_VK=1
make win-check` compiles and links the presenter there (m7-winvk20a; `docs/pc-windows.md`, "The Vulkan presenter"). The failure paths passed on the
Windows PC with a stand-in loader (12-22); the real driver has not run there yet: `tools/pc/win/vk_run.py --window`.

## What the renderer draws today

`src/pc/gpu/vk/gpu_vk.c` is a second consumer of the GP0/GP1 word stream (`gpu_vk_sink()`, the same `GpuPrimSink` the
software GPU implements). It is offscreen: it has no window of its own. Since V8 the game can run on it at scale 1 behind a
developer switch ("The sink switch" below); the picture then reaches the window as a copy of its VRAM.

- **VRAM:** the display target and its snapshot are 1024 N x 512 N. Above 1x the 1024 x 512 staging image
  is also a render target with its own snapshot. Both passes read native texture and palette words. Each
  reads its own previous destination for blending and mask tests. See [V9](renderer-scale.md).
- **Drawn:** fills (GP0 02h), uploads (GP0 A0h, with both mask settings), flat, Gouraud and textured triangles, quads and
  rectangles (4-bit, 8-bit and 15-bit textures, raw and modulated, texel 0 transparent, rectangle flips), opaque or in
  the four semi-transparency modes (V2), the draw area, the drawing offset with its 11-bit wrap, the hardware's size
  limit, "set mask while drawing" and "check mask before draw" (V3).
- **Blending is in the fragment shader, not in the pipeline (V2's choice).** A blended or mask-tested pixel reads the old
  pixel with `texelFetch` from the copy image and computes the PS1's 5-bit arithmetic itself (B/2+F/2, B+F, B-F, B+F/4,
  the texel's bit 15 choosing per pixel, the software renderer's rule R15 for a modulated texel). The pipeline has no
  blend state, so no `blend.c` was needed. The cost is a copy of the pixels drawn since the last copy before each such primitive that touches them
  (V14 reduces it). One primitive can overlap itself: a **folded quad**. A quad is drawn as the triangles 0-1-2 and 1-2-3
  (`gpu_soft`'s order); when vertices 0 and 3 lie on the same side of the edge 1-2 the two triangles overlap, and in
  `gpu_soft` the second blends over (or is mask-tested against) the pixels the first has just drawn. So for a quad that
  reads the old pixels, `put_primitive` (`gpu_vk.c`) tests the two signs (`side_of`) and, when the quad is folded, marks the
  quad's box drawn and brings the copy up to date (`tex_sync`) **between** its two triangles, so the second triangle
  reads the first one's pixels. A quad that is not folded, a triangle and a rectangle cover no pixel twice and get the
  one copy before the primitive. Batching (V14) must keep this: the two triangles of a folded reading quad can never go
  into one draw without the copy between them.
- **Two rules of the software renderer are in the shader at N = 1 and on scaled sprites** (they count PS1 pixels along a row, so they
  do not apply to scaled 3D): R10, a textured Gouraud polygon without dither takes its colour once per two pixels, counted from the
  first pixel of its row inside the draw area; and R15's lone last pixel of a span of odd length. The shader gets the
  triangle's three vertices and the draw area's columns for this and solves the row's first and last pixel itself.
- **Readback:** `gpu_vk_read_vram` returns PS1 16-bit pixels (at N > 1 from the separate native pass). Its buffer lies in cached
  memory (`vkdev_mapped_flags`, m7-vkread20a): from uncached memory each read of the VRAM is slow, and the window makes one per vblank.
  RTX 5080, a window on Xvfb, the first 1,147 pictures of a new game, without and with it (MJS 261224-021301-3e664a): 8.9 and 59.9 a
  second at scale 1, 7.3 and 26.5 at scale 4; the longest single picture 453 and 59 ms, 527 and 119 ms. Full screen is the same within
  4 % there: without a window manager "full screen" keeps the window's size. How much of these times is Xvfb's: the next section.
- **Dither and texture window (V4, V5)** use original pixel coordinates for the 4×4 pattern and apply E2 to
  texture coordinates before lookup. Above N = 1 sprites retain the native pattern. For 3D the pattern defaults off and `gpu_vk_scaled_dither(1)` enables it.
- **Lines and transfers (V6)** use integer line steps for each segment and PS1-resolution words for transfers.
  An overlapping copy reads earlier writes in scan order. GP0 C0h supplies two pixels per GPUREAD word.
- **Device choice** (`vk_device.c`): every device with a graphics queue and the needed format features is a candidate;
  a discrete GPU is preferred, then integrated, virtual, other, CPU. `MML_VK_DEVICE` (an index or a part of the name)
  overrides it.

The fragment shader works in the PS1's integers: the texel is fetched with `texelFetch` from the native snapshot at
its PS1 coordinate, the palette lookup and the modulation `(texel5 << 3) * colour8 >> 7` are computed as on the PS1, so
a flat or raw primitive can be exact and only interpolated values (Gouraud colours, texture coordinates across a
polygon) depend on the GPU's interpolation.

## Where the time of a picture goes

m7-speed4x20a. `pc_game --perf-log` has a column for each step (`src/pc/gpu/vk/vk_clock.{c,h}`: the program's clock for waits and calls,
the card's timestamps for its own work). `MML_VK_HANDOVER=0` in the environment beside `--perf-log` leaves out one step alone: the
finished picture is not given to the window system (`vkQueuePresentKHR`); everything before it is still done, into images of the same size.

RTX 2080, 1,206 pictures of the title and the opening film on Xvfb, 1920x1080, medians in ms (MJS 261225-165358-a49256; full screen under openbox):

| Run | window | between two pictures | handing over | all other work | the same run without the hand-over |
| --- | --- | --- | --- | --- | --- |
| 1x | 320x240 | 16.7 | 3.1 | 3.8 | 16.7 |
| 2x | 640x480 | 16.6 | 9.3 | 3.3 | 16.7 |
| 3x | 960x720 | 27.4 | 19.7 | 3.7 | 16.7 |
| 4x | 1280x960 | 48.0 | 31.6 | 3.5 | 16.7 |
| 8x | 1918x1055 | 75.5 | 58.3 | 4.4 | 16.7 (2560x1920) |
| 1x full screen | 1920x1080 | 80.0 | 63.1 | 4.1 | 16.7 |
| 2x full screen, FSR 1 | 1920x1080 | 79.6 | 62.7 | 4.0 | 16.7 |
| 4x full screen | 1920x1080 | 78.3 | 61.4 | 4.2 | 16.7 |
| 8x full screen | 1920x1080 | 77.8 | 60.6 | 4.3 | 16.7 |

- **The hand-over is the cause and grows with the window, not with the scale.** Xvfb has no card: the driver copies each picture back
  and writes it through the X socket (`xcb_put_image`, in the game's own thread). 1x is as slow as 8x when both fill the screen.
- An earlier reading, "2x full screen is fast and 4x full screen is slow", compared two sizes: without a window manager SDL's full
  screen stays at 640x480 and 1280x960.
- **Full screen on a 3840x2160 Xvfb (`gpu_run.py` today) looks like a hang and is none:** 406 ms go into the hand-over of each picture, the
  1,007 pictures of 500 passes took 425 s and the run ended by itself. Without the hand-over it took 18 s, and so it did on a real compositor,
  v2.0-test5.1 too (RTX 5080, 4x; MJS 261226-050453-ef3628). `game_run.py` calls such a run slow, not hung (`gpu_run.no_end`).
- **Of our own work** the card's part grows with the scale: 0.6, 0.9, 1.6 and 3.2 ms a picture on average at 1x, 2x, 4x and 8x, plus 0.3 ms
  for the copy back to memory. FSR 1 adds 2.8 ms at 1920x1080.
- **One slow picture was ours:** the renderer moved to the window's device with the game's first own picture, 60 to 140 ms in the
  middle of the start, at every scale. It now goes there with the first picture shown (`bring_renderer`, `present.c`).
  That changed four vblanks on purpose; see "The first two pictures after the film" below.
- **So was a second one:** the picture in which a prompt appears over the game. `overlay.c` averaged every pixel of its text from the
  font's texels, also where one clear or opaque texel covers the pixel whole. In full screen at 3840x2160 the slowest picture took 17.7 to
  18.2 ms on an RTX 2080 (MJS 261225-200150-922657). Now such a texel is taken as it is, the same pixels: the text's 3.2 to 4.3 ms are
  0.8 to 1.2 on an RTX 5080, about 1 ms more is the driver's memory for it (MJS 261226-013921-663ad8).

**The first two pictures after the film are not the ones they were, on purpose** (accepted by the orchestrator, 2026-12-26). They are the first two the
game draws itself, on show at vblanks 430 to 433 from power-on.

- *What changed, above 1x only* (52 vblanks compared in each run, four different inputs; MJS 261225-195342-ca2bb1):

  | Scale | pixels in the picture | changed at 430 and 431 | changed at 432 and 433 |
  | --- | --- | --- | --- |
  | 1x | 76,800 | 0 | 0 |
  | 2x | 307,200 | 2 | 26 |
  | 4x | 1,228,800 | 12 | 135 |

- *Why:* the move carries VRAM as original pixels. The game had already drawn part of these pictures when the renderer moved with the first of
  them, so that part was shown as original pixels enlarged: the old value of every changed pixel is exactly that. Now the renderer is on the
  window's device before the game draws, and the whole picture is drawn at the scale. A third program that moves at another moment (the
  40th picture shown) gives the new pictures pixel for pixel. The old ones were the wrong ones: do not bring them back.
- *Nothing else may differ,* in any picture at any scale.
- *What keeps it so:* the case `opening` of `make pc-vk-scaleplay-test` (`tests/pc_scaleplay.c`), at 2x and 4x: a film, then the game's own pictures,
  the first ones drawn while the film is still shown. The renderer moves with the first film picture, with the last one, before the film, or never
  (no window). All must be equal pixel for pixel and finer than original pixels. With the old late move planted it is red.

**To measure:** `make pc-vk-passtime` (`tools/pc/pass_time.py`, in a `--gpu` job) judges our own work for one picture at 4x and is
red when that is too much; three planted slowdowns prove it each time. Wall time on a hidden screen is no measure of speed.

**A real desktop** hands the picture on without copying it through the processor. `gpu_run.py --desktop` starts one without a monitor (sway, a
Wayland compositor drawing on the same card); `pass_time.py --desktop` measures there. RTX 2080, the same 1,206 pictures, medians in ms
(MJS 261225-174721-e9cab3, before the prompt's repair):

| Run | window | between two pictures | handing over | all other work (95 %) |
| --- | --- | --- | --- | --- |
| 1x | 320x240 | 16.7 | 0.9 | 3.5 (7.9) |
| 4x | 1280x960 | 16.7 | 1.1 | 4.2 (9.3) |
| 4x full screen | 3840x2160 | 16.7 | 1.4 | 3.4 (9.2) |
| 8x | 2560x1920 | 16.7 | 0.9 | 4.6 (12.4; 6 pictures of 1,206 over 16.7) |

## The presenter (V7, built in m7-vkpresent20a)

`MML_VK_PRESENT=1` in the environment of a build made with `MML_VK=1` (`make pc-vk-game`) shows the game's picture through
Vulkan. It is a developer switch: no option, no menu row. Off (unset, empty or `0`), `video.c` makes the calls it made before.

| File | What it does |
|---|---|
| `src/pc/gpu/vk/present.{c,h}` | surface, swapchain, one quad per picture. Knows no window system; its header has no Vulkan type |
| `src/pc/sdl/video_vk.{c,h}` | the SDL side: the switch, the surface, the window's size in pixels, one restart after a loss |
| `src/pc/sdl/video.c` | the branch: Vulkan first when asked for, today's start after a failure |
| `src/pc/gpu/vk/vk_device.c` | `vkdev_open_surface`: a device that can present to a surface. `vkdev_open` (offscreen) is unchanged |

- **Input today:** the RGB picture `video.c` gets from the software GPU, the display rectangle (GP1 05h to 08h) already cut
  out. So V7 shows every picture the game has now, films included, before the Vulkan renderer can draw them.
- **Place and filter:** `vkpresent_fit_rect` follows SDL's logical presentation (4:3 fit, integer, stretch), black around it.
  The sharp filter computes the source pixel in integers in `present.frag`; the smooth one is the GPU's linear sampler.
- **Speed:** `video.c` keeps its own 60 Hz pacing. Present mode MAILBOX, else IMMEDIATE, else FIFO. One picture in flight.
- **Resize and full screen:** a new swapchain when the window's size in pixels changed or the driver calls the old one out of
  date. A minimised window, or a covered one that gets no free image, leaves pictures out and the game goes on.
- **Loss:** a lost device or surface, or a GPU that does not answer for 2 s, is opened again once on the same window (one line on
  stderr; one picture is left out). Lost again within 120 pictures, or not to be opened: SDL's renderer takes over the
  same window, with one line.
- **Cannot start** (no loader, no driver, no device for this window, a build without Vulkan): one line,
  `pc_game: Vulkan cannot start: <why>; using the standard renderer`, then today's start.

**How the other layers attach here.** Both presenters draw the overlay after scaling. With Vulkan active,
`vkpresent_overlay` supplies the items and `record` calls `overlay_draw` in the final pass (`src/pc/gpu/vk/present.c`).

- **m7-overlay20a's overlay** draws its items with `pc_overlay_sdl_draw` after the picture. `pc_overlay_item_rect` and
  `pc_overlay_item_draw` (`src/pc/features/overlay/`) name no presenter and give a premultiplied RGBA bitmap per item.
  Here: one image per item slot, filled when its look changes; then, in `record()` after the picture's quad and in the same
  render pass, one quad per item with a second pipeline (blend ONE, ONE_MINUS_SRC_ALPHA). It is drawn in window pixels, after
  any upscaler, so text stays sharp.
- **FSR 1** is attached (m7-fsr1vk20a; [pc-port.md](../pc-port/fsr-1.md), "FSR 1"). `picture_filters()` runs it after the shrink of
  Smooth edges and before the window's render pass. Only its first pass, EASU, writes an image, of the picture's size in the window
  and made again when that size changes. The second, RCAS, is the shader of the window's own quad and draws straight into the window.
- **V9** (moved from V8, which shows the Vulkan VRAM through a readback: "The sink switch") gives the presenter the Vulkan
  renderer's output: `gpu_vk.c` and `present.c` share one `VkDev` (opened with the surface), and the picture image is filled
  by a copy from the scaled VRAM instead of the upload in `record()`. A 24-bit picture keeps the upload.

**Tested without a screen** (`make pc-vk-present-test VK_SWDRIVER=1`): SDL's offscreen video driver gives a headless surface, so
the swapchain is real and the driver is the pinned CPU one. Every pixel shown is read back: 4 picture sizes, 6 window
sizes, 3 fits, 2 filters, each placed by SDL's own rectangle, and equal to SDL's own drawing where the factor is whole. Resize,
full screen, no area, and injected faults (out of date, no free image, lost device, lost surface, restart refused).

**Needs a real screen** (for the user; `make pc-vk-game`, then the game with `--window` and `MML_VK_PRESENT=1`):

1. The start line on stderr says `renderer=vulkan (<the graphics card>)`; the picture has the colours and place of a run without the switch.
2. Drag the window's edge, maximise, F11 to full screen and back: no stretched or frozen picture stays.
3. Minimise for some seconds, cover the window, bring it back: sound and game speed go on, the picture returns.
4. The same on X11 and on Wayland (`SDL_VIDEO_DRIVER=x11` / `wayland`), and on a screen with a scale factor.
5. Suspend and wake the computer with the game open: the picture returns, or one line says that the standard renderer took over.
6. Windows: part of V13.

## The sink switch (V8, built in m7-vksink20a)

`src/pc/gpu/gpu_select.{c,h}` is the one place the game's GPU input passes: the Psy-Q HLE (`src/pc/psyq/libgpu.c`) sends its
GP0 and GP1 words and its GPUREAD reads there, the ordering-table walker's sink is installed there, and the picture's reader
(`src/pc/game/frontend.c`: the window, `--dump-frame`, `--dump-at`) takes its VRAM there. `src/pc/gpu/vk/vk_backend.{c,h}`
gives it the Vulkan GPU without a Vulkan type; in a build without `MML_VK` that file answers "this build has no Vulkan
renderer" and the switch needs no build flag.

| Mode | What runs | What the game and the picture see |
|---|---|---|
| original (the default) | the software GPU alone: every call of the switch is the software GPU's call of the same name (`gpu_soft_gp0`, `gpu_soft_gp1`, `gpu_soft_gpuread`, `gpu_soft_install`, `gpu_soft_vram`) and nothing else; Vulkan is not started | as before the switch existed |
| Vulkan | `gpu_vk` at scale 1 draws; the software GPU rasterizes nothing (`gpu_soft_set_drawing(0)`), but still gets every call of the three ports, whole, so it stays the one keeper of the GPU's state ("One state" below) | the picture is a copy of the Vulkan VRAM, read back when it is asked for (once per shown vblank, or per dump) |
| shadow (developers) | the software GPU exactly as in the original mode, and `gpu_vk` beside it with the same input | the software GPU's; every N-th frame the two VRAMs are compared after each call that draws |

- **The choice is the row Renderer of the Graphics page** (`graphics.renderer`, m7-gfxrows20a; `src/pc/features/renderer_opt.{c,h}`), read once at
  the program's start (`pc_renderer_opt_start`, with the settings in place and before the option table comes into force); `--renderer
  original|vulkan|shadow[:N]` wins for its run and is not saved. The table is told which renderer **runs** (`pc_option_set_running`), and every row
  that needs it (Resolution, FSR 2.3 and 3.1, a developer run's default of Fix flicker) goes by that, not by the choice for the next start.
  A player who never chose it meets no graphics driver: nothing is probed.
  **The game always starts.** No device, or one that fails: one line on stderr, the original renderer, and the row says `This system has no supported
  graphics device`; the value stays stored and `Original` can be chosen. A device lost in play: the software GPU goes on, and the row says so.
  A driver that takes the whole program down: `config-2.0.ini.renderer-start` is put beside the settings file before a start that the settings
  ask for and taken away after 60 passes of the frame loop or at an ordinary end; found at a start, that start and the following ones leave Vulkan alone
  until the player chooses the row again. A power cut in that first second looks the same. A build without the renderer greys the row:
  `Not included in this build`. Shadow mode is not a value of the player's option.
- **Frame start and end.** A frame, for the switch, ends at a GP1(05h) word (the display start: `PutDispEnv`, once per
  drawn frame). Nothing else in the stream marks one, and the renderer needs no other mark at scale 1.
- **Uploads** (GP0 A0h, the game's twelve `LoadImage` call sites): the software GPU takes them word for word, the data in
  as many calls as the library sends it. In Vulkan mode the switch keeps the data words and, when the upload is
  complete, writes the rectangle into the Vulkan VRAM under the two mask settings (read, rule, write; no read when "check"
  is off). In shadow mode the Vulkan GPU also runs the upload itself, which is what is compared. An upload that GP1(00h)
  or GP1(01h) ends in the middle keeps the pixels that arrived, as the software GPU's VRAM does (it writes each pixel as it
  comes): the switch writes them before it passes the word on ("What waits" below; m7-vksink20afix2).
- **Readbacks.** The game's code calls `StoreImage` and `MoveImage` nowhere (no call in the disassembly of the main
  program or of any overlay; `LoadImage` 12 times, `ClearImage` never), so no game state is read out of VRAM through the
  library. A GP0(C0h) read is still answered in every mode, always by the software GPU (the read's place, the GP1(10h)
  latch and GPUSTAT bit 27 are its own); in Vulkan mode the switch first puts the two pixels of each GPUREAD into the
  software VRAM from the Vulkan VRAM as it is then. The one reader of pixels is the picture path above.
- **VRAM-to-VRAM copies** (GP0 80h) do occur: the stage's scrolling textures send `DR_MOVE` packets through the ordering
  table (`src/ovl/st09/sprite_fx.c` and its family). `gpu_vk` skips the command until V6, so in Vulkan and shadow mode the
  switch does the copy itself on the Vulkan VRAM (read, the two mask settings, write): exact at scale 1, slow, and to be
  removed when V6's copy lands. A copy whose two rectangles meet (the VRAM's edges wrap) is done as `gpu_soft.c` does it,
  forward and pixel by pixel in a read of the whole VRAM, so a pixel the copy has already written is read again (the
  smear); V6's copy must keep that (case `overlap`).
- **Save states: none exist** in the PC port (a save is the game's own memory card). **Films: none exist** in the game
  (no call of the MDEC library in its code; the opening is drawn in real time). The display's 24-bit mode keeps working in
  every mode, because the picture is always converted from 16-bit VRAM words.
- **A failure never ends the game.** If Vulkan cannot start, one line on stderr, `pc_game: Vulkan cannot start: <why>;
  using the original renderer`, and the game runs on the original renderer. If the Vulkan GPU reports a failure while
  it draws (a lost device), one line, `pc_game: Vulkan stopped: <why>; using the original renderer`: the software VRAM
  becomes the last picture that was read back, the software GPU draws the input that came since (the journal, below) over
  it, and draws on from the next word.
- **When a change applies.** With the switch: at the start. `gpu_select_set_mode` can also change the mode at any word of
  the input, in every direction (the Vulkan GPU takes the software VRAM and the six environment words; the software GPU
  takes the Vulkan VRAM); see "One state". V12 decides whether the menu uses it.
- **Not done here, for V9:** the presenter and the renderer do not share a device yet. The picture goes Vulkan VRAM, readback,
  the frontend's RGB conversion, then the window's presenter (SDL's, or V7's with `MML_VK_PRESENT=1`). At scale 1 that is
  the same picture; above it the copy between the two images on one device is needed.
- **Whatever listens to the drawing or changes pixels does so through the switch**: "Who touches the drawing" below.

### Who touches the drawing (m7-sinkmerge20afix1)

**The one rule: a feature that listens to the drawing or changes pixels does so through the renderer switch, never past it.**
The switch has four calls for that (`gpu_select.h`), each the same in every mode:

| Call | For | Original and shadow | Vulkan |
|---|---|---|---|
| `gpu_select_set_packet_listener(before, after, user)` | hearing every ordering-table packet (the flicker recorder) | the switch owns the walker's sink; the listener is called around the renderer's own handling of the packet, so the Vulkan side of shadow mode gets the packet too | the same; it survives a change of mode and a failure |
| `gpu_select_watch(fn)` | hearing where pixels are written (the button pictures) | the software GPU's own write watch, event for event | the switch reports from the command, before the Vulkan GPU runs it: a fill's, a copy's and an upload's rectangle exactly as the software GPU gives them, an upload's end when its last data word arrived; a polygon's, a line's and a rectangle's pixels in the watched corner (x >= 960, y >= 256) one by one, as the original renderer reports them, because it makes the report: when the command's box reaches the corner the software GPU draws that one command over a copy of the Vulkan VRAM with the watch set (`watch_exact`; m7-sinkmerge20afix2) |
| `gpu_select_read_rect`, `gpu_select_write_rect` | a feature's own pixels | read: the software VRAM. Write: the software VRAM and, in shadow mode, the Vulkan VRAM too (a write made in the middle of a call is kept with its pixels and its place in the call, and the Vulkan side of the call gets it at that place: before the command the software GPU stood at, or behind the data that completed an upload; in compared frames and in the others, so a later command of the same call samples it on both sides; m7-sinkmerge20afix2), so the two copies stay alike and no comparison changes | the Vulkan VRAM as the commands so far left it; a write also goes into the journal at its place (the word of the call the Vulkan side had reached), so a failure loses no picture |
| `gpu_select_hold_soft_pixels(on)` | a recorder of what only the original renderer has (its per-pixel history) | granted; while it is held, a change to Vulkan is refused (`a recorder of the original renderer's pixels is running`) | refused |

What is state and not pixels needs no such call: the software GPU takes every GP0 call, GP1 word and GPUREAD in every mode
("One state"), so its tap and its observer (the input words), its environment, its display state and its counters are the
same in every mode, and a feature may read them from it directly.

The list, collected by one rule that a test applies to the tree (`tests/test_sink_wiring.py`,
`test_every_place_that_touches_the_drawing_is_listed_and_goes_through_the_switch`): every call, in `src/pc/**/*.c` and `*.cpp`,
of a function named `gpu_soft_*`, `vkback_*` or `gpu_vk_*`, of `gpu_set_prim_sink`, or of `gpu_select_on_mode` or the listener calls above; outside
the GPUs themselves (`gpu_soft.c`, `gpu_select.c`, `gpu_classic.c`, `gpu/vk/`) and outside the folders of the GPUs' own test
programs, which are not part of the game (`gpusoft/`, `gpuvk/`, `gputest/`, `videotest/`, `functest/`). The rule gives
40 rows, 64 calls. A call the list does not have fails the test, and so does any listed call of a function that
draws, reads or writes pixels behind the switch (`gpu_soft_gp0`, `gpu_soft_vram`, `gpu_soft_install`, `gpu_set_prim_sink`, ...):
none is left. (The ports themselves, `gpu_select_gp0`, `gpu_select_vram` and the like, are the switch, including the font reader in
Options, the Psy-Q HLE, the frontend and the picture of `--dump-gpu-at`, which now starts from the renderer
that draws.)

| File | Call | Count | Class |
|---|---|---|---|
| `src/pc/features/fix_flicker/fix_flicker.c` | `gpu_select_on_mode` | 1 | through the switch |
| `src/pc/features/fix_flicker/fix_flicker.c` | `gpu_soft_set_offset_wrap` | 1 | state the software GPU keeps in every mode |
| `src/pc/features/flickcap/flickcap.c` | `gpu_soft_offset_wrap` | 1 | state the software GPU keeps in every mode |
| `src/pc/features/flickcap/flickcap.c` | `gpu_select_hold_soft_pixels` | 3 | the original renderer's pixels: refused on Vulkan before the start |
| `src/pc/features/flickcap/flickcap.c` | `gpu_select_set_packet_listener` | 2 | through the switch |
| `src/pc/features/flickcap/flickcap.c` | `gpu_soft_set_history` | 2 | the original renderer's pixels: refused on Vulkan before the start |
| `src/pc/features/flickcap/flickcap.c` | `gpu_soft_set_history_id` | 3 | the original renderer's pixels: refused on Vulkan before the start |
| `src/pc/features/flickcap/flickcap.c` | `gpu_soft_set_tap` | 2 | state the software GPU keeps in every mode |
| `src/pc/features/flickcap/flickcap.c` | `gpu_soft_env` | 2 | state the software GPU keeps in every mode |
| `src/pc/features/flickcap/flickcap.c` | `gpu_soft_stats` | 2 | state the software GPU keeps in every mode |
| `src/pc/features/glyphs.c` | `gpu_select_watch` | 1 | through the switch |
| `src/pc/features/glyphs.c` | `gpu_select_read_rect` | 3 | through the switch |
| `src/pc/features/glyphs.c` | `gpu_select_write_rect` | 1 | through the switch |
| `src/pc/features/glyphs.c` | `vkback_pictures` | 1 | a sharp picture over the cell, High resolution only: VRAM and the native picture keep the cell |
| `src/pc/features/interp/steps.c` | `gpu_soft_env` | 1 | state the software GPU keeps in every mode |
| `src/pc/features/interp/steps.c` | `gpu_soft_set_tap` | 2 | state the software GPU keeps in every mode |
| `src/pc/features/interp/steps.c` | `gpu_soft_stats` | 2 | state the software GPU keeps in every mode |
| `src/pc/features/key_names.c` | `gpu_select_write_rect` | 1 | through the switch |
| `src/pc/features/precise/lookup.c` | `gpu_soft_set_observer` | 1 | state the software GPU keeps in every mode |
| `src/pc/features/renderer_opt.c` | `vkback_built` | 4 | state the software GPU keeps in every mode |
| `src/pc/features/renderer_opt.c` | `vkback_device` | 1 | state the software GPU keeps in every mode |
| `src/pc/features/steady_models.c` | `vkback_exact_counts` | 1 | state the software GPU keeps in every mode |
| `src/pc/features/upscale/live.c` | `vkback_generation` | 1 | state the software GPU keeps in every mode |
| `src/pc/features/upscale/live.c` | `vkback_page_world` | 1 | state the software GPU keeps in every mode |
| `src/pc/features/upscale/live.c` | `vkback_unshifted` | 1 | state the software GPU keeps in every mode |
| `src/pc/features/upscale/live.c` | `vkback_page_clears` | 1 | state the software GPU keeps in every mode |
| `src/pc/game/frontend.c` | `gpu_soft_display` | 2 | state the software GPU keeps in every mode |
| `src/pc/game/frontend.c` | `gpu_select_set_unseen` | 1 | leaves out drawing nobody sees: original and Vulkan by one rule, shadow draws all |
| `src/pc/game/pc_main.c` | `vkback_upscaler` | 3 | state the software GPU keeps in every mode |
| `src/pc/gpu/display.c` | `gpu_soft_display` | 1 | state the software GPU keeps in every mode |
| `src/pc/gpu/classcensus.c` | `gpu_soft_env` | 1 | state the software GPU keeps in every mode |
| `src/pc/gpu/classcensus.c` | `gpu_soft_set_tap` | 2 | state the software GPU keeps in every mode |
| `src/pc/gpu/classcensus.c` | `gpu_soft_stats` | 3 | state the software GPU keeps in every mode |
| `src/pc/gpu/fbcensus.c` | `gpu_soft_display` | 1 | state the software GPU keeps in every mode |
| `src/pc/gpu/fbcensus.c` | `gpu_soft_env` | 1 | state the software GPU keeps in every mode |
| `src/pc/gpu/fbcensus.c` | `gpu_soft_set_observer` | 2 | state the software GPU keeps in every mode |
| `src/pc/gpu/gpucap.c` | `gpu_soft_display` | 1 | state the software GPU keeps in every mode |
| `src/pc/gpu/gpucap.c` | `gpu_soft_env` | 1 | state the software GPU keeps in every mode |
| `src/pc/gpu/gpucap.c` | `gpu_soft_set_tap` | 2 | state the software GPU keeps in every mode |
| `src/pc/gpu/gpucap.c` | `gpu_soft_xfer_pending` | 1 | state the software GPU keeps in every mode |

The five classes:

- **through the switch**: the calls above. `renderer_opt.c` starts the Vulkan back end through it too, and never only to ask whether
  this system has a device.
- **state the software GPU keeps in every mode**: the framebuffer census (`PC_FBCENSUS_DIR`: the observer, the environment
  and the display state; no pixel), `--precise-trace` (the observer: the input words; no pixel), `--dump-gpu-at` (the tap, the
  environment, the display state; its starting VRAM comes from `gpu_select_vram`), the picture's display rectangle, the flicker recorder's tap, environment and counters,
  and those of `--steps-log` (what still moves at 30 with 60 FPS on; no pixel).
- **leaves out drawing nobody sees: original and Vulkan by one rule, shadow draws all**: Skip cutscene's flag
  (`gpu_select_set_unseen`; `docs/pc-skip.md`, "What is not drawn"). The rule is one function, `gpu_soft_unseen_at`, asked by
  the software GPU for each polygon, line and rectangle and by the Vulkan GPU where it would put one into its vertex buffer.
- **a sharp picture over the cell, High resolution only: VRAM and the native picture keep the cell**: `glyphs.c` says which cells of the font page have a button
  picture of ours and paints them when asked (`glyphs.md`, "Sharp pictures"). Nothing is read, and the pass at the game's own size draws the cell.
- **the original renderer's pixels: refused on Vulkan before the start**: the flicker recorder's per-pixel history
  (`gpu_soft_set_history`: which primitive drew each pixel last) exists only where the software GPU rasterizes.
  `pc_game --renderer vulkan --flicker-log FILE` ends before the window opens with one line, `pc_game: setup error:
  --flicker-log: the flicker capture reads the original renderer's pixel history: not with --renderer vulkan` (if Vulkan
  could not start, the run is on the original renderer and the recorder works). In shadow mode it records as ever, and
  the comparisons are the ones a run without it makes (same calls compared, same rows).

A headless run (`--window` not given) with the census or the flicker recorder installs the switch, once, where it used to
install the software GPU twice behind the switch's back.

Limits. In Vulkan mode, if the Vulkan VRAM cannot be read when a primitive's box reaches the font's corner, the part of
the box in the corner is reported as written (the pictures go back to the font's own; the failed read ends the mode at
the end of that call). A feature's write of more than 4,096 journal words inside one call is
not journalled; the picture is read back right after that call instead. The Renderer row applies at the
program's start only, before a recorder begins, so a change of renderer while one holds the software pixels can only come from a test.

Proof: `make pc-vk-select-test`, cases `listener`, `glyphs` and `scope` of `tests/pc_gpuselect.c`, and the recorder's
scenes in shadow mode and its refusal (`tests/test_pc_flickcap.py`); seventeen mutants of `gpu_select.c`, each of which makes a
case fail (`SWITCH_MUTANTS` in `tests/test_pc_gpuselect.py`).

### Where the switch decides by a box, a count or a late write (m7-sinkmerge20afix2)

Three reviews found a place where shadow mode or the Vulkan mode decided by something coarser than the pixels: a share
instead of each pixel, a box instead of the pixels drawn, a write made when the call was over instead of at its place.
The list of every such place, collected by one rule that a test applies to the tree (`tests/test_sink_wiring.py`,
`test_every_place_that_decides_by_a_box_a_count_or_a_late_write_is_listed`): every function of `gpu_select.c` whose body
names a `Box`, a `Span` or a `Patch`, a `TOL_*` number, `PATCHES`, a `JOURNAL_*` number, `s.every`, `j_big`,
`patch_lost`, `patches_late`, `pixels_carried`, `pixels_stray` or `ends_unread`. The rule gives 29 functions. The test's reader
knows file scope by the braces, not by the column a line starts in, and fails (`unparsed`) on anything there that it
cannot name (m7-sinkmerge20afix3). "Exact" means the
decision is the one the pixels (or the input's order) give; anything else says why no wrong pixel is called fine by it.

| Function | Decides by | Exact, or why it is safe |
|---|---|---|
| `span_add` | the union of the boxes of a call's commands | safe: it only makes the compared box larger; a pixel that differs outside it is found when its compared frame ends (`frame_end`: stray, no verdict) |
| `span_rect` | a fill's, copy's or upload's rectangle; one that wraps is the whole VRAM | exact for a rectangle, a superset for a wrap |
| `span_clip` | the vertices' box, cut to the drawing area: a rectangle's corner moved by the offset; a polygon's or line's vertices each with the offset and the sum wrapped to 11 signed bits, as both renderers wrap it (`gpu_soft.c`, R14) | safe: a superset of what the software GPU draws (it draws no pixel outside it), used only to bound what is read. Until m7-sinkmerge20afix3 the sums were not wrapped: the box of a polygon with a vertex past 1023 lay where nothing was drawn (the town replay at `shadow:15`: 346 pixels of one ground quad in frame 6645, found once the leftover was asked at the frame's end); control `sampled_wrapped`, mutant `box-without-the-wrap` |
| `command_span` | the three above, per command | as above |
| `span_box` | the box cut to the VRAM | exact |
| `watch_command` | whether a primitive's box reaches the watched corner: only whether to ask `watch_exact`; a fill, a copy and an upload by their rectangle | exact: no pixel of a primitive lies outside its box, and the original renderer reports fills, copies and uploads by the same rectangle |
| `watch_exact` | the pixels the software GPU writes; the box only when the Vulkan VRAM cannot be read | exact; on a failed read safe: the write is reported (the listener drops its pictures, it never keeps them over a changed font) and the mode ends |
| `patch_apply` | the place in the call and the pixel values of a listener's write | exact |
| `patch_rest` | a late write: a patch whose place was not met, or that did not fit (`patch_lost`) | none is expected; one is counted (`patches_late`) and the report gives no verdict |
| `gpu_select_write_rect` | a count: 64 patches and one VRAM of pixels a call | more: `patch_lost`, as above (the button pictures write 8 cells of 36 pixels) |
| `journal_start`, `journal_add`, `vulkan_call` | a count: the journal's size (`j_big`) | exact: a full journal has the picture read back and starts again; a call larger than the journal has it read back right after the call; no input is lost (cases `streams`, `cuts`) |
| `journal_patch` | a count: the room kept for a call's patches (4,096 words) | exact while it fits (the button pictures: 184 words a call). The stated limit above: a larger write is not journalled and the picture is read back after the call, so only a failure inside that very call loses it |
| `journal_replay` | the place (`at`) of each patch in its call | exact |
| `fall_back`, `gpu_select_set_mode` | they clear the patches and the counts | exact: nothing is pending between two calls. A failure that ends shadow mode in a compared frame counts that frame as `ends_unread` (its leftover was never asked): no verdict |
| `judge`, `box_get` | the box, as the part of the software VRAM to draw in and put back | exact: the polygon draws nowhere else |
| `tex_step`, `row_outside` | the numbers of the tolerance (`TOL_*`) | the reference test's rule and numbers (`vkcmp.c`): each differing pixel near or far, then the share; `tests/test_sink_wiring.py` holds the two files' numbers equal |
| `compare` | the box of the call; whether the call can be judged | safe: outside the box see `span_add`; a call that cannot be judged has its differing pixels counted as not judged (no verdict) |
| `compare_carried` | a count of pixels that differ between two calls, over the whole VRAM, then put right | where a compared frame ends: stray, no verdict. At the start of a compared frame behind frames that were not compared: `carried`, printed and not part of the verdict. That is the sampling `shadow:N` asks for: only every N-th frame is judged, and the line says so; `shadow:1` judges every frame |
| `frame_end` | where a compared frame ends: its GP1(05h) word, a change of mode, the report when no frame boundary follows | exact: the leftover is asked before a frame that is not compared can add to it, so under `shadow:N` a stray pixel is never called carried (cases `sampled` at 4 and 15). A picture that cannot be read there is counted (`ends_unread`): no verdict |
| `call_span` | the class of a call is its first drawing command's | safe: with more than one drawing command a differing pixel of an interpolated class is not judged, and any differing pixel of an exact class fails its row |
| `vk_feed` | the union of the upload rectangles completed in a call, compared when the call is over | exact: both copies are compared at the same moment, the end of the call (before, an upload was compared in the middle of the call against the software picture at its end) |
| `shadow_call` | a fill and a copy count their whole rectangle as touched | safe: `touched` only feeds the share of interpolated rows; these rows are exact |
| `gpu_select_gp1` | `s.every`: which frames are compared | the sampling, as `compare_carried`; the frame that ends is asked first (`frame_end`) |
| `gpu_select_report` | the counts, into one verdict | `inside` only when no row is outside and nothing was left unjudged, stray, late or unread; it ends the compared frame under way first (`frame_end`) |

### One state (m7-vksink20afix1)

A change of renderer, by choice or by a failure, may fall on any word of the input, and from there on the picture and
the port reads must be the uninterrupted original renderer's, but for the pixels the Vulkan GPU drew before (the
tolerance below). The switch gets this by never moving state. In every mode the software GPU takes every GP0 call,
every GP1 word and every GPUREAD, whole and in the game's own calls; in Vulkan mode with its drawing off. So what the
GPU holds between two commands is the software GPU's at every word, kept by its own decoder, and `gpu_select.c` holds no
copy: where its decoder needs the environment or a transfer's place, it asks the software GPU before the call and
follows the call's commands from there. Only pixels cross a change.

Everything `gpu_soft.c` keeps between two commands, and what carries it across:

| State (`gpu_soft.c`) | Changed by | Across a change of mode |
|---|---|---|
| draw mode (texture page, blend mode, colour depth, dither, flips) | `exec_env` GP0(E1h); `exec_polygon`: a textured polygon's own page attribute (bits 0-8 and 11); `gp1_reset` | the software GPU decodes both in every mode; to Vulkan: `gpu_soft_env`'s six words |
| texture window, drawing area, offset, mask settings | `exec_env` GP0(E2h..E6h); `gp1_reset` | the same |
| an upload half sent (rectangle, pixels done) | `gpu_soft_gp0` GP0(A0h), `wr_feed`; ended by GP1(00h), GP1(01h) | place: the software GPU's (`gpu_soft_xfers`); pixels: with drawing off they are not stored, the switch keeps the data words (`up_words`) and writes them under the mask rule into the Vulkan VRAM at the end, and into the picture read back before that |
| a read half done (rectangle, pixels delivered) | `gpu_soft_gp0` GP0(C0h), `gpu_soft_gpuread`; ended by GP1(00h), GP1(01h) | the software GPU's; in Vulkan mode the pixels of each GPUREAD are fetched into its VRAM first |
| the GPUREAD latch | `gp1_info` GP1(10h), `gpu_soft_gpuread` | the software GPU's |
| display state, IRQ flag, DMA direction | `gpu_soft_gp1` GP1(02h..08h), `gp1_reset`; GP0(1Fh) | the software GPU's |
| the counters | every command | the software GPU's (the same counts in every mode) |
| a polyline half sent | nothing: a command that does not end in its call is an overrun, the rest of the call is skipped | nothing to carry (the software GPU counts the overrun in every mode) |
| the VRAM | every drawing command, fill, copy, upload | to Vulkan: the whole VRAM written; from Vulkan by choice: the Vulkan VRAM read back, plus an unfinished upload's pixels; after a failure: the last readback plus the journal, drawn by the software GPU |

**The journal.** A lost device cannot be read. In Vulkan mode the switch keeps every GP0 call and GP1 word since the
picture was last read back (once per shown vblank; 16 MB at most: a full journal reads the picture back and starts
again), and the software GPU's state at that moment. After a failure the software VRAM is that picture, the software
GPU's state is set back to the journal's start, it draws the journal with its listeners silent, and its state is put
forward again: uploads, copies and primitives since the last picture are not lost, and they are the original renderer's
own pixels.

**What waits (m7-vksink20afix2).** The rule: after every single word the game can send (GP0, GP1, a read), a change of
renderer at that point, by choice or by a failure, leaves the VRAM, GPUREAD and the drawing state as if the software GPU
had taken every word alone (drawn pixels within the tolerance, uploads, fills and copies exactly). So everything that is
received and not yet in a VRAM needs an owner at every event:

| What waits, and where | What ends the wait | GP1(00h), GP1(01h) | Another GP1 word | A change by choice | A failure |
|---|---|---|---|---|---|
| an upload's data words (`gpu_select.c` `up_words`, from the first word received in this mode) | the upload's last word: written to the Vulkan VRAM under the mask setting | `up_cancel`: the pixels received are written to the Vulkan VRAM at the upload's place, under the mask setting in force before the word (GP1(00h) clears it afterwards); then dropped | stays | to the original: written into the picture read back (`gpu_select_vram`); to or from shadow mode: stays, the upload ends through `up_words` | the journal holds the words; the pixels sent before the journal's start are in its starting picture |
| the Vulkan GPU's own copy of an upload (shadow mode only: `gpu_vk.c` `wr_buf`, counted by `xfer_left`) | the last word: written by `gpu_vk.c`, then compared | dropped by `gpu_vk_gp1` (the pixels come from `up_words`, row above) | stays | to Vulkan: ended with GP1(01h) to the Vulkan GPU alone, `up_words` goes on; to the original: dropped with the device | dropped with the device (the software GPU drew every pixel itself) |
| vertices not yet drawn, an open render pass and command buffer (`gpu_vk.c`: the batch) | a change of the drawing area or environment (`batch_emit`), every read of the Vulkan VRAM (`submit_wait`) | GP1(00h): emitted under the old area (`env_reset`); GP1(01h): stays | stays | the change reads the VRAM, so drawn first | lost with the device: the journal draws those commands |
| the journal (`gpu_select.c`: every GP0 call and GP1 word since the last picture read back, Vulkan mode only) | the next picture read back (once per shown vblank, or when it is full) | added like any word | added | to the original: the picture is read, the journal emptied; to shadow mode: the same | drawn by the software GPU over the last picture; `gpu_select_vram` meets a failure also when its picture is fresh, so no call can go on past one |
| a read half done (GP0(C0h): the software GPU's place and count; no pixels wait) | its last GPUREAD | ended by the software GPU | stays | nothing to move: in Vulkan mode each GPUREAD fetches its two pixels from the Vulkan VRAM then | the fallback comes first, then the software GPU answers from its own VRAM |
| a copy (GP0 80h) | nothing waits: done at once on the Vulkan VRAM by the switch | - | - | - | in the journal |
| half a primitive, a polyline without its end | nothing waits: a command that does not end in its call is an overrun and the rest of the call is skipped, by both decoders | - | - | - | - |
| the kept frame lists (`framelist.c`, where m7-framelist20a is present) | the flip after next | a cancelled upload's received pixels stay an entry | GP1(05h): the flip | begun again (towards the original: dropped) | dropped |

GP1 words 40h to FFh are the words 00h to 3Fh again: the switch, the software GPU and `gpu_vk_gp1` all take the low six
bits.

Proof: `make pc-vk-select-test`, cases `carry` and `streams` (1,200 random streams cut at two random words, each changed
by choice and by a forced failure and compared with its uninterrupted original run; a mutant that does not carry a
textured polygon's page fails both), and since m7-vksink20afix2 `cancel`, `overlap` and `cuts` (20 short streams of the
commands both renderers draw to the bit, the renderer changed after every word, before every GP1 word and before every
read, each cut run four ways, every pixel compared and none taken from another run: 1,516 cuts, 23 of them right before
and 23 right after a word that cancels an upload in the middle). The `streams` case compares the whole VRAM before
every change and every read in Vulkan mode, and only then takes a differing pixel from the original run, and only inside
the box of a command the Vulkan GPU draws within its tolerance or with a known gap; each such pixel is counted and
printed, and one anywhere else fails. Its streams cancel uploads in the middle (1,298 times in the 1,200 streams, 83 to
134 per run of 100), copy over a copy's own source and mirror GP1 words. A mutant of `gpu_select.c` that drops a
cancelled upload fails `cancel`, `cuts` and `streams`. Cost in Vulkan mode: the software GPU's decoder per command (no pixel), one copy of
the call into the journal, and uploads through the switch instead of the Vulkan GPU's own GP0(A0h).

### Shadow mode

`--renderer shadow:N` compares every N-th frame (default 30). At the start of a compared frame the whole VRAMs are
compared: what the frames in between left different is counted as "carried" and put right. Where a compared frame ends
(the next frame's start, a change of mode, the report) they are compared again: what differs then lies outside every
compared call, was judged by nobody and is counted as stray (m7-sinkmerge20afix3: asked there and not at the next
compared frame, which under N > 1 could not tell it from carried pixels). In between, after each call that
draws (one ordering-table packet, or one library call), the box of that call is read from both VRAMs. The pixels the
software GPU changed are the "touched" ones; the pixels that differ are charged to the call's GP0 code; and the Vulkan
VRAM's box is set to the software result, so a difference is charged once. The first difference of a run is printed at
once with its class:

    gpu_select: shadow: first difference in frame F: 2Ch (quad, flat, texture): D of T pixels, largest step S, first at (X, Y) original=0x.... vulkan=0x....

At exit the switch prints one row per class (`gpu_select: class ...`: commands, compared, touched, differing, permille,
step, far, not_judged, held, no_pixels) and one verdict: `gpu_select: shadow: inside the tolerance`, `outside the tolerance: <codes>` or
`no verdict: pixels were not judged`. The tolerance is the one below ("Tolerance"), and every pixel is judged the way the
renderer's own reference test judges it (`src/pc/gpuvk/vkcmp.c`; m7-sinkmerge20afix2), whether it was drawn under
dithering, under a texture window or as a line: lines, rectangles, fills, copies, uploads and flat untextured polygons
exact; a Gouraud or textured polygon pixel by pixel, then by its share (15 or 30 permille of the touched pixels plus 8).
A differing pixel of such a polygon must be covered by it and be near: the mask bit equal, a Gouraud colour within one
5-bit step, a texture's colour that of a texel at most the polygon's step away (the software GPU draws the command again,
in its own VRAM and state, both put back, with every pixel's texel moved, `gpu_soft_set_texel_move`: the texel-distance
test, run live only for calls that differ). A pixel that is not near is far, and one far pixel fails its row: a wrong mask bit, an arbitrary
colour, a pixel beside the polygon.

What the comparison cannot judge is never called fine. It is counted, printed as `not judged`, and the run then ends
`no verdict` (or `outside`), never `inside`, so `make pc-vk-shadow` fails on it:

    gpu_select: shadow: not judged: N differing pixels of interpolated polygons, in calls that cannot be drawn again one command at a time: <codes>
    gpu_select: shadow: not judged: N pixels differing outside every compared call
    gpu_select: shadow: found K times; the first: N pixels in frame F, inside x=X y=Y w=W h=H
    gpu_select: shadow: not judged: N writes of a listener reached the Vulkan copy late
    gpu_select: shadow: not judged: N compared frames ended with the Vulkan picture unreadable

The first: a call that holds more than the one polygon (a second drawing command, an upload), a call a listener wrote
pixels in, or any call while the flicker recorder holds the software GPU's paint history (the redrawing would enter it);
the row ends in `NOT JUDGED`. The second: pixels found different where a compared frame ends. The line behind it names
the first find. To learn which call left them, run with `PC_GPUSELECT_STRAY=1` in the environment: the picture is then asked behind every compared call too
(slow), and the first 16 finds are printed with their call's first words (`gpu_select: stray: frame F: ...`). The fourth: the Vulkan
picture could not be read there, or a failure ended shadow mode in a compared frame. Pixels left by frames that were not
compared are counted apart (`carried`) and are not part of the verdict: `shadow:N` judges every N-th frame.
The three kinds V4 to V6 brought have rows of their own (`... under dithering`, `... under a texture window`, lines) and
one line each after the table, so that a run says whether each kind came at all:

    gpu_select: shadow: dithered polygons: judged in N compared calls
    gpu_select: shadow: textured under a texture window: not seen (no verdict)
    gpu_select: shadow: lines: seen in N commands, none in a compared call (no verdict)

A kind that never came, or came only in frames that were not compared, has no verdict; it is never printed as equal, and
a row that was never compared ends in `(not compared: no verdict)`. Negative controls (`make pc-vk-select-test`, case
`scope`): one wrong pixel on the Vulkan side makes the run end `outside the tolerance` for a line, for a textured
rectangle under a texture window, for a dithered Gouraud triangle (a pixel beside it, one step away in colour) and, each
by itself, for a wrong mask bit and for an arbitrary colour in a textured quad under a texture window and in a dithered
textured triangle; two polygons in one call, one polygon under the recorder's hold, one in a call a listener wrote in
and a pixel outside every compared call end `no verdict`.

`compared=` counts the calls charged to the row: a call is charged to its first command's class. `held=` counts the row's
commands in compared calls that have a pixel inside the drawing area, at whatever place in the call, and `no_pixels=` its
commands with none (m7-shadowscope20a: the game sends its lines behind other commands, and parks unused ones outside the
area). A row with `held=0` ends `(not compared: no verdict)`. The first command of a class without a pixel and the first
far pixels of a class are printed once each, with the drawing state and the command's words:

    gpu_select: shadow: first command with no pixel of 52h (...): frame F; drawing area ... offset ...; command: ...
    gpu_select: shadow: first far pixels of 24h (...): frame F, K far of D differing in the box ..., first at (X, Y) ...

The real scenes for each kind are under "Scenes for the side-by-side check".

### Scenes for the side-by-side check (m7-shadowscope20a)

Shadow mode says of every kind of drawing whether it came and was judged; this part says where in the real game each kind
comes, and what the check found there with every frame compared (`--renderer shadow:1`).

**How the scenes were found.** The class census (`src/pc/gpu/classcensus.c`, a developer hook on the software GPU's tap;
`tools/pc/vk_classcensus.py`; command row in `docs/commands/pc.md`) counts, per run, the GP0 commands of 20 kinds and the
pass each first came in. Which kinds a command is of is decided from psx-spx's rules alone (`classcensus_kinds`), with no
code of either renderer, and each run's table is checked against two counts made by other code (the software GPU's own
decoder and the framebuffer census). Two searches, headless:

| Search | Runs | Passes | Kinds seen |
| --- | --- | --- | --- |
| the 31 stages (`tools/pc/ssweep.sh`, New Game placed in each stage of the overlay table, 20,000 passes each) | 31 of 31 | 620,000 | 7 of 18: polygon, rectangle, fill, upload, semi-0, semi-1, semi-2 |
| the 373 entries of `config/release_milestones.yaml` (every replay, card and Continue run of the release check) | 372 of 373 | 10,213,911 | 11 of 19: those seven, and line, copy, dither-polygon, button-cell |
| the same 373 entries again, with the kind `line-inside` | 372 of 373 | 10,213,911 | 12 of 20: those eleven and line-inside (72 runs of the 84 with a line; 577,804 of 995,948 line commands) |

The one run without a table is `support-continue-save3`: it depends on `support-save2`, whose card check fails on plain
`mml1-2.0` (the release check still reads the 1.0 card file; m7-releasecard20a repairs it). It is a `GAP:` line of the
merge and is in no figure.

**Kinds no run holds**, in 372 runs and 31 stages: polylines, GP0(C0h) reads, dithered lines, textured polygons and
rectangles under a texture window, semi-transparency mode 3, the mask bit set and the mask bit checked. The stage sweep
sees less than the replays because its runs stand still in each stage. For these eight kinds `tests/vk_prim.c` (`make
pc-vk-test`) sends a made-up list through both renderers, where nothing may differ, with one control per kind: the first
command of the kind gets one wrong pixel on the Vulkan side and the run must count it.

**The scenes** (`config/pc_shadow_scenes.yaml`, read by `tools/pc/vk_shadow.py --moments`; each is the input of the run
the census named, up to a pass behind the kind's first command). `shadow_kinds:` makes the shadow run itself say that
the kind came in a compared frame and was judged: a row is judged by `held=` (its commands in compared calls that have a
pixel inside the drawing area), never by `commands=` or `compared=` alone.

| Scene | Kind | From | Result at N = 1 |
| --- | --- | --- | --- |
| `button-text` | button pictures in a talk; semi-transparency modes 0, 1, 2 | power on, the tutorial window of the first ruin (pass 1300) | inside the tolerance, with the default pictures and with `controls.button_pictures=ybax`: seven kinds judged; the text's sprites (64h) 27,041 compared, 0 differing |
| `lake-copy` | VRAM-to-VRAM copies (80h) | the lake, stage 20 area 2 (pass 5300) | inside: 464 copies, 464 held, 0 differing; modes 0, 1, 2 judged |
| `museum-dither` | dithered polygons | the museum route from the Forest entrance (pass 5400) | inside: 3Ah under dithering, 120 commands, 119 held (1 with no pixel in the drawing area), 0 differing |
| `lake-line` | lines (52h) | the lake, stage 20 area 4 (pass 5300) | inside: 1,812 line commands, 1,812 held, 31,246 pixels touched, 0 differing; modes 0, 1, 2 judged |
| `cardon-line` | lines (52h) on an earned save | Cardon Forest's underground on the chapter 4 route (pass 6300) | the lines: 11,084 commands, 1,072 held, 16,558 pixels touched, 0 differing (10,012 with no pixel in the drawing area). The scene **fails**: `outside the tolerance: 24h, 2Ch` (the finding below) |

**The button pictures** (the picture pair of `button-text`): the window reads "Use the [button] button to fire!"; the
picture is a square by default and a circle with a letter under `ybax`, in both renderers. The Vulkan picture differs from
the original's in 98 of 76,800 pixels (largest channel difference 116 of 255), all in rows the tolerance allows (Gouraud
and textured polygons of the room behind the window); the text's sprites are equal to the bit.

**Lines.** The census's kind `line` counts commands. The 1,040 line commands (52h) of the Cardon run's first 5,200 passes all lie outside the
drawing area: the first, in frame 4887, runs from (1023, 698) to (1023, 715) before the offset, with the drawing area
x 0 to 319, y 256 to 495 and the offset (0, 256). The game parks unused lines at x = 1023. So a count of line commands
does not show that a line draws, and shadow mode's row said `commands=1040 compared=0`. Two things follow. Shadow mode
now books every command of a compared call (a call was charged to its first command only, and the game sends its lines
behind other commands), prints `held=` and `no_pixels=` per row, and prints the first command of a class with no pixel in
the drawing area with its words (`gpu_select: shadow: first command with no pixel of XXh ...`). And the census has the
kind `line-inside`: a line or polyline with a segment inside the size limit whose box, with the drawing offset wrapped,
meets the drawing area.
The second search with that kind names 72 runs of the 84; the earliest is `seg_lake_key` (pass 5103), the scene
`lake-line`: 1,812 line commands, every one held, 31,246 pixels touched, none differing. The Cardon run's first line
inside the area comes at pass 6173, so `cardon-line` runs to pass 6300: of its 11,084 line commands 1,072 are held, with
16,558 pixels touched and none differing. The lines of both scenes are semi-transparent Gouraud lines (52h) under mode 1.

**Finding in the drawing (m7-shadowscope20a; repaired by m7-shadowscope20afix1, below).** The Cardon scene ended
`outside the tolerance: 24h, 2Ch`: 7 far pixels of textured triangles and 19 of textured quads in 6,101 compared frames.
The first of each (frame 4895, a 24h triangle; frame 4899, a 2Ch quad) is a ground polygon with a vertex at y = 1023:
with the drawing offset 256 the sum passes 1023 and wraps to 11 signed bits (R14: `src/pc/gpu/gpu_soft.c:385`,
`src/pc/gpu/vk/gpu_vk.c:643`), so the polygon is about 1,780 rows tall after the wrap, of which the drawing area shows
240. The size check reads the fields as they arrive (`gpu_soft.c:664`, `gpu_vk.c:641`) and lets it through in both
renderers. One pixel of 45 differing (the triangle) and one of 153 (the quad) is far: a pixel along an edge that one
renderer covers and the other leaves as background (the original leaves it in the first, Vulkan in the second). The judge
already takes the wrapped vertices (`gpu_select.c`, `tex_rates`), and the texture's rate along the edge is small (u
constant, v over 32 texels), so it is no steep polygon: the two renderers disagree about the edge of a wrapped polygon
this tall by one pixel.

**The repair (m7-shadowscope20afix1).** The rule that differed is not in the wrap, the size check or the edge rule: both
renderers wrap the sum, check the size on the fields as they arrive, and cover a pixel inside or on a top or left edge.
It is where the triangle is cut. The software GPU walks the polygon's own edges through its integer vertices and keeps
the pixels of the drawing area. The Vulkan GPU's viewport was VRAM (1024 by 512 times the scale), and a triangle with a
vertex outside the viewport may be clipped by the driver before it is rasterised (how far outside it must lie is the
driver's choice); a clipped edge runs through a new vertex that is no
integer position, and a pixel along it is lost or gained. A vertex sum that wraps to y = -769 lies outside twice VRAM's
height. Now the viewport holds every position a vertex can have (`gpu_vk.c`, `objects_make`: a square of 4096 PS1
coordinates from -2048, every sum with and without the wrap; 2048 from -1024, every wrapped sum, where the device does
not take the first at this scale; VRAM's width as before where it takes neither), `prim.vert` maps positions into it,
and the scissor keeps the pixels to the drawing area as before. Nothing else in the drawing changed.
The direct test is `pc_vkprim --wrapped` in `make pc-vk-test` (`tests/vk_prim.c`): the two game polygons' vertices (a
triangle and a quad with a vertex at y = 1023 under the offset 256) in both windings, the same with the vertex at 767
(the sum 1023, the last that does not wrap) and 768 (the first that does), the same on the x axis, flat white on black
so that every pixel is exact; a hunt of 200 random triangles and quads a scale and offset rule; and the game's
commands word for word with a texture, through the harness's judge. Three sides must agree on every pixel: the software
GPU, the Vulkan GPU's native VRAM, and an oracle written in the test from the rule alone; at scale N the large picture
is judged by the scale's own rule, the same edge rule on the vertices times N. The hunt counts the polygons that have a
vertex outside twice VRAM's size and a pixel in the drawing area, and fails with fewer than 20 of them. Limits: at a scale where
the device takes only the 2048 square (scale 8 on a device whose largest viewport is 16,384), a sum outside -1024..1023,
which only "Fix flicker" on can make, may still be clipped by the driver; the game's options offer scales up to 4.
The scene `cardon-ground` (`config/pc_shadow_scenes.yaml`) is `cardon-line` cut at pass 5200 (the shadow run's frame 5001; a cut at pass 5000 ends at frame 4801, before the frames 4895 and 4899): the passes with these
polygons, for both states of "Fix flicker".

**The last far pixel was the judge's (m7-shadowscope20afix1).** With the viewport repaired the scene kept one far pixel
of the 26: a 24h triangle of frame 4897 (vertices (209, 800), (287, -769), (231, 1000) after the wrap; u 255 at all
three, v 0, 31, 16), at (248, 457). There the exact v is 20.986. The Vulkan GPU takes texel 20. The software GPU's R9
steps v down the left edge by a truncated 16.16 slope, once a row, and after 1,226 rows of this wrapped polygon (the
PS1's size limit allows 511) it stands 0.016 too high: 21.0015, texel 21. One texel apart is what the tolerance allows
("Tolerance", textured polygons). The judge tried it by drawing the command with its texture coordinates moved by one,
and a coordinate at 0 cannot go to -1: v 0, 31, 16 became 0, 30, 15, a stretched texture and not a moved one, and R9 on
it gives 19.994, texel 19. So neither move gave texel 20 and the pixel was far. The judge (`gpu_select.c`, `judge`) and
the reference test (`gpuvk/vkcmp.c`, `far_pixels`) now ask the software GPU for the texel (du, dv) away at every pixel
(`gpu_soft_set_texel_move`, for these two callers only: the game never sets it), each coordinate kept inside 0..255, so
a texel past the end of the range is no neighbour and nothing wraps to the other side. For a polygon whose coordinates
all can move, that is the same picture word for word as moving them (R9's edge and row steps do not depend on a common
offset). `pc_vkprim --wrapped` holds the triangle of frame 4897 word for word (red before this change: 1 far), the
device's own cases (texels moved against vertices moved; u 255 or v 0 everywhere moved outward is the picture as it
came) and two more planted faults: `texel2` (the Vulkan side takes a texel two rows away where the step is one: far) and
`move` (the software GPU moves two rows more than asked: every case of the device fails). The hunt takes another seed
with `VKPRIM_HUNT_SEED=HEX` (eight hex digits, not 0; anything else is refused with exit 2).

**A folded quad is judged triangle by triangle (m7-shadowscope20afix1).** The situation runs (every frame, "Fix flicker"
off) found one far pixel each in two more wrapped quads: a 2Ch of the town (frame 6295, at (178, 346)) and a
semi-transparent 2Eh of the arena (frame 7615, at (61, 473)). In both, vertex sums wrap, the quad folds, and its two
triangles lie over each other ("One primitive can overlap itself", above). The Vulkan GPU already draws the second
triangle over the first as the software GPU does (`put_primitive`), so the renderer needed no change. The far pixels
were the judge's: in the overlap a pixel holds a texel of each triangle, the second blended over the first (2Eh) or the
first seen through the second's transparent texel (2Ch), and each renderer may take either one a texel apart by itself;
the judge moved both triangles' texels by the same move. `judge` (`gpu_select.c`) and `far_pixels` (`gpuvk/vkcmp.c`)
now also draw a quad whose steps are at most 2 (`TOL_PAIR_STEP`) with a move within its steps for each triangle
(`gpu_soft_set_texel_move_second`), every pair of two different moves (72 at the steps 1 and 1, at most 600), for the
pixels no single move made near. A quad with a step of 3 or more gets no pairs and its pixels stay far; a pixel that
needs a move beyond the quad's step in either triangle stays far.
`pc_vkprim --wrapped` holds both quads word for word (the arena's: 11 far pixels at every scale before this change) and
the town's once more on a palette with transparent entries (1 far pixel without the pairs), and planted faults:
`pairs` (no pairs tried: the arena's 11 and the town's 1 are far again), `steep` and `steepv` (the folded quads judged
with a step of 3 in u, in v, the first that gets no pairs: far) and `pair2` (the Vulkan side holds a pixel no pair
within reach gives: far in every folded quad). `make pc-vk-select-test` holds the arena's quad through shadow mode
(case `folded`) and the mutant `pairs-not-tried`, which calls the same run outside the tolerance.

**A quad can fold without a wrapped sum, and be a little steep.** The situation `special-weapon` found one far pixel
in both states of "Fix flicker": a semi-transparent 2Eh of sub-city 1's street (frame 5916, at (68, 120)), a sliver seen
from its edge, (71,116) (65,125) (71,115) (66,124). Its two triangles lie over each other; the second runs 66 texels of
u a pixel, so the quad's u step is 2, and the pairs, then only for steps of 1, were not tried. The pixel lies on the edge
both triangles share, half way between two texels in each. The pairs now go up to a step of 2 (above). `pc_vkprim
--wrapped` holds this quad word for word on a texture and a palette made so that two texels added to black name both,
and the fault `pair1` (pairs only at the steps 1 and 1, the rule before: the street's quad is far again, the arena's and
the town's are not); `make pc-vk-select-test` holds it through shadow mode (case `folded2`) with the mutant
`pairs-only-at-step-1`. Since ties are exact (below, "Ties") the renderer draws this quad as the original does, so both checks plant
the pixel: the colour only a texel for each triangle gives, and no single move.

**A feature is judged only by its own pixels (m7-shadowscope20afix1, review finding 2).** `call_span` books a command's
features (dithering, the semi-transparency mode, the mask bits, a texture window) as judged only when the command's own
span has a pixel inside the drawing area, the rule of `held`: a dithered line parked outside the area behind a visible
rectangle is seen and not judged, and a scene that requires `dither-line` then fails; the same line inside the area is
judged (`make pc-vk-select-test`, the case of the rectangle and the line).

**One wrong pixel is never called equal** (the twin test of the verdict: `make pc-vk-select-test`, case `hunt` of
`tests/pc_gpuselect.c`). 240 random calls of one to three commands of nine kinds (flat, Gouraud, textured and
semi-transparent polygons, flat and textured rectangles, a line, a polyline, a shaded line) under a random draw mode
(dithering, the four semi-transparency modes, a texture window) are drawn clean, then again with one pixel of the Vulkan
VRAM made wrong inside the box of one of the call's commands: the mask bit set on the Vulkan side only, with the software
GPU's colour or an arbitrary one, and the mask check on, so the second draw cannot put it right. The second report must
never say `inside the tolerance`, whichever command of the call the pixel belongs to.
Result: 240 seeds, 229 calls inside the tolerance before the pixel, 0 wrong pixels called inside; each of the nine kinds
held the pixel at least 10 times as the call's first command and at least 8 times behind another. Three planted faults of
the switch (a far pixel not counted, a call that cannot be judged called fine, the three kinds booked as a known gap)
each make the case fail with the first seed printed.

**Situations beside the scenes (m7-shadowscope20afix1).** The scenes are picked by kind of drawing; a part of the game
no scene or moment passes through has three files of the same form: `config/pc_shadow_situations.yaml` (`title-options-pause`:
from power-on the title menu's Options screen, New Game, the soft reset, the pause screen and the return from it;
`shop-start-menu`: the earned City Hall save, the Junk Shop's buy list and the START screen with two parts equipped) and
`config/pc_shadow_situations_fight.yaml` (`lock-on-fight`: the first ruin's first two fights, locked on and firing), and
`config/pc_shadow_situations_screens.yaml` (`map-start-options`: the map and the options page of the START screen, the run
of `config/pc_scale_play_screens.yaml`; `save-screen`: that file's card at the support car, Data's choice and the game's own
save screen up to "Save complete"; `special-weapon`: sub-city 1's street from an earned save, the special weapon fired locked on
until its first record is down). A file has one press script from power-on, hence three files. They carry no `shadow_kinds:`; each is run with
every frame compared in both states of "Fix flicker".

**Limits.** `held=` means the command's box meets the drawing area, not that it changed a pixel. A call's differing
pixels are charged to its first command's class. A read (C0h) is the original renderer's in shadow mode and is never
compared. The census's runs are the release check's and the stage sweep's: a kind that only another route shows is not
found by it, and is named above as not seen with the extent of the search, never as absent from the game.

### What the switch still does itself

In Vulkan and in shadow mode the switch counts the commands of the three kinds above and prints them at exit, with what
it does on the CPU instead of the Vulkan GPU (`gpu_select: seen: dithered polygons=N, textured under a texture window=N,
lines=N; done by the switch on the CPU: copies=N, reads=N`). The Vulkan GPU draws all three kinds (V4 to V6). A
VRAM-to-VRAM copy (80h) and a GP0(C0h) read are still done by the switch on the Vulkan VRAM, right and slow; the
renderer's own copy and read are reached by `pc_gpuvkcmp` only.

The measured counts per scene are under "Measured", "The game through the switch".

## The comparison harness

`build/pc/pc_gpuvkcmp [--scale N] [--device NAME] [--strict] FILE` plays one captured stream (`GPUSCN02`: what
`src/pc/gpu/gpucap.c` records from the running game with `--gpu-capture`, or the synthetic scenes
`pc_gpusoft --export-scenes DIR` writes) through `gpu_soft` and `gpu_vk` side by side. After every command that draws
(02h, 20h to 9Fh, the end of an A0h upload) it reads both VRAMs back and counts the pixels that differ, then copies the
software result over the differing rectangle of the Vulkan VRAM, so one difference is charged to the primitive that
made it and not to everything drawn after it. The same table scores all V1 to V6 draws in captures and synthetic scenes,
including dither, texture windows, lines and VRAM copies. It reports GP0 opcodes, primitives, pixels
touched, pixels differing, the largest channel difference in 5-bit steps, and the pixels whose mask bit differs, that
are far, that are on steep polygons and that got no verdict (below). Every differing pixel of a drawing command gets a
verdict; the count of those that got none is printed as "not tested", and its tolerance is 0.

It needs no GPU: any Vulkan driver will do, and `make pc-vk-test VK_SWDRIVER=1` brings its own CPU driver. A capture
of the game holds game graphics, so MJS runs it with `--game-data` and the capture stays inside the job; the synthetic scenes
are ours and run anywhere.

### Tolerance

Set by V1 (m7-vkcore20a) from the measured tables below; the numbers are the `TOL_*` constants of `src/pc/gpuvk/vkcmp.c`.
Every row of the table (one GP0 code) is judged by itself.

| Class | Tolerance | Reason |
|---|---|---|
| Exact: fills, uploads, lines, VRAM copies, flat untextured polygons, every rectangle; opaque, semi-transparent or under the mask test | 0 pixels | Lines use integer arithmetic and copies preserve words subject to mask settings. For other exact draws, coverage follows the same top-left rule at pixel centres, and colours, texels and the four blends are computed in integers. A difference here is a bug |
| Gouraud polygons without a texture | every differing pixel near: the mask bit equal, each 5-bit channel at most 1 step away; at most 15 permille of the row's touched pixels, plus 8 pixels | `gpu_soft` interpolates in fixed point with the rounding fitted to PCSX-Redux (its rules R9, R10); a GPU interpolates in floating point with barycentric weights. The two agree except where a value falls on a rounding boundary, and there by one step. Measured: at most 6.67 permille (a game capture), 2.01 in the synthetic scenes |
| Textured polygons, one colour | every differing pixel near: equal to the pixel the software renderer draws when the texel of every pixel is moved by -1, 0 or +1 in u and in v (the texel-distance test: the command is drawn again eight times with `gpu_soft_set_texel_move`; a pixel's coordinate at 0 or 255 stays there; until m7-shadowscope20afix1 the command's own coordinates were moved, which stretches the texture when one of them is at 0 or 255); at most 30 permille, plus 8 pixels | the texture coordinate falls on the other side of a texel boundary: the pixel takes the neighbour texel, whose colour may be anything (step 31 is normal here, and so is a different mask bit). Measured: at most 13.63 permille |
| Textured Gouraud polygons | the same test, the colour within 1 step of such a pixel; at most 30 permille, plus 8 pixels | both effects together. Measured: at most 7.53 permille |
| Steep textured polygons | judged like the others, with a larger move (m7-vkcore20afix1): the texel-distance test moves u by up to S_u and v by up to S_v whole texels, where S is 1 while that coordinate runs at most 64 texels per pixel (in x and in y, from the polygon's vertices), one more texel per further 64 texels per pixel, and never more than 64 (a quarter of a coordinate's range). Their differing pixels also have their own column, as information, and count in the row's share | one rule for every polygon: the two renderers may take their sample 1/64 of a pixel apart, and at least one texel is allowed. Where the texture runs faster than 64 texels per pixel that difference of position is more than one texel, so the step follows the polygon's own rate. Only synthetic scenes have such polygons (41 differing pixels, 0 far): thin triangles whose texture runs 700 to 4,400 texels per pixel; with a ceiling of 4 texels 12 of those pixels were far, with 64 none. No polygon of the two game captures is steep |
| Outside the primitive, mask bit | a differing pixel the polygon does not cover is far in every interpolated class, whatever its colour (the coverage test: the software renderer draws the polygon's outline twice more, flat and opaque, in black and in white, without the mask test; the pixels the two pictures differ in are the covered ones). A wrong mask bit is far unless a texel within the step has that bit | neither is interpolation rounding |
| Coverage of polygon edges | 0 pixels for edges on integer vertices | Vulkan's rasterisation rule with 8 sub-pixel bits is exact for PS1 coordinates (integers up to 1023) |

A pixel that is not near is **far**; no row may hold one, steep polygon or not. `make pc-vk-test` proves the rule on the
first steep polygon of the synthetic scenes with three negative controls (`--wrong-steep far|beside|mask`: a colour 16
steps away on a pixel it drew, one bit of the pixel just left of its first covered pixel, the mask bit of a pixel it
drew): each must count exactly 1 far pixel and end `--strict` with 1. The share limits are about twice the largest measured share of
their kind: they catch a rule that goes wrong (the first stage's textured Gouraud rows stood at 250 permille), not a
rounding band that moves by a pixel on another driver.

Why a tolerance at all, and not byte equality: the software renderer stays the reference and the default; the GPU
renderer exists to draw at N > 1, where no byte equality can exist anyway. At N = 1 the comparison proves the rules
(coverage, texture addressing, palette, modulation, blending, mask) are the same; the tolerance covers only interpolation
rounding. `--strict` makes the exit status 1 when any row is outside it. It names every opcode with a nonzero mask column.
The positive control substitutes the adjacent texel at one pixel of a raw textured triangle. Its colour
matches but its mask bit differs. The full neighbouring value must pass and count as one mask difference.

### Ties (m7-texelties20a)

A texel or a colour is `floor(v + 1/2)` of a value v that is linear over the triangle (the four-tap filter: `floor(v)`). Steps of
1/2 or 1/4 texel a pixel put whole rows of pixels exactly on the edge between two texels. A card interpolates in floating point, a hair to
either side, so it took one texel here and the other there; the original rounds a tie up (R9).

**The rule** (`round_at` in prim.frag, which also builds the velocity, reactive and depth pictures). The vertex carries the three
corners' u, v and colours as bytes. The card's value only gives a first whole number e. The distance from e to the true
value is then `over / (2 A)`, both whole numbers: `over = 2 (wa a + wb b + wc c) + (h - 2 e) A`, with wa, wb, wc the edge functions at the pixel, A
their sum (twice the triangle's area in drawn pixels) and h = 1, or 0 for the filter. `e + floor(over / (2 A))` is the
answer, exact for every pixel, on a tie or not. There is no "near" limit to choose, and no push that could move a
texel that is not on a tie.

**Why 32 bits are enough.** The sum is right modulo 2^32, so only its true size counts: `|over| < 2 A (|error of v| + 1)`. The second part is
at most 2 x 33.5 million (1023 x 511 at scale 8). The error of v grows with the slope, and a sliver's slope has no useful bound; but slope
times A has one. The plane equation adds terms of at most slope x length, slope <= 255 L / A, each a few units of 2^-24 off, so
`2 A x error` is at most about k x 2^-24 x 2 x 2 x 255 x 8184 x 4088 = 2,000 k, k being the number of roundings, for the
largest triangle and for the thinnest alike. Measured: at most 4,045 (scale 8, the RTX 5080 and the RTX 2080 alike), half a million times below 2^31. A falling value and a triangle drawn the other way round change signs only: A is made
positive and the division rounds down on both sides of zero.

**What still differs from the original.** R9 cuts its slopes and row starts to 16.16 fixed point. A slope of 1/3 is a little too small
there, so a pixel that truly lies on a tie, or a hair above one, can come out a texel lower. The renderer takes the true value. Those pixels
are what the tolerance ("Tolerance") is for; its limits did not change. Their number no longer depends on the card: `vk_shadow.py` counts
61,340 on the RTX 5080 and on the RTX 2080.

**Where the integers are not used.** Sprites have an exact rule of their own. Precise vertices off the whole pixels, and the upscaler's shifted
drawing, draw other corners than the whole ones (MODE_OFF_GRID, set in gpu_vk.c and prim.vert): there the card's value is taken as it is. The
original has no such pixel to be equal to. Precise vertices that lie on whole pixels use the integers.

`tools/pc/vk_scale.sh` measures the error on the card at the scales 1 to 8 (a shader that writes v's bits; largest triangle, slivers) and
fails when `2 A x error` passes a quarter of 2^31; `ties` in tests/vk_scale.c compares every pixel with 64-bit integers: nearest, filtered and
Gouraud, at any slope, also where the picture cuts the triangle.

### Why textured Gouraud polygons differed (V1)

The first stage measured 34h at 256.45 and 3Ch at 249.57 permille (m7-vkbase1, tip `094507d115`, MJS
261221-164941-a6df9b), and asked whether texture-coordinate rounding was the cause. It was not: the texels were right
and the colour was wrong by one step. The software renderer's rule R10 gives a textured Gouraud polygon without dither
its colour **once per two pixels**, counted from the first pixel of the row inside the draw area; the first stage's
shader interpolated a colour for every pixel, so about every second pixel of a row with a colour gradient was one
5-bit step off. The shader now follows the rule at N = 1 (above, "Two rules of the software renderer"), and the two rows
stand at 7.53 and 6.81 permille, the same band as the flat textured rows: what is left is texel-boundary rounding.

### Measured

m7-vkcore20a, revision `afc5580648`, MJS 261221-204610-a17110: N = 1, Mesa's CPU driver (llvmpipe, LLVM 20.1.2).
"Permille" is the share of the touched pixels that differ, "step" the largest channel difference in 5-bit steps, "far"
and "steep" as above. All three runs ended "inside the tolerance" under `--strict`.

**The 104 synthetic scenes of `pc_gpusoft`** (in scope):

| Code | Class | Commands | With a difference | Pixels touched | Pixels differing | Permille | Step | Far | Steep |
|---|---|---|---|---|---|---|---|---|---|
| 02h | fill | 1811 | 0 | 2678736 | 0 | 0.00 | 0 | 0 | 0 |
| 20h, 28h | triangle and quad, flat | 8251 | 0 | 122253 | 0 | 0.00 | 0 | 0 | 0 |
| 22h, 2Ah | triangle and quad, flat, semi-transparent | 620 | 0 | 436439 | 0 | 0.00 | 0 | 0 | 0 |
| 25h | triangle, flat, raw texture | 261 | 58 | 147127 | 2005 | 13.63 | 31 | 0 | 27 |
| 2Ch | quad, flat, texture | 240 | 41 | 374327 | 2198 | 5.87 | 31 | 0 | 0 |
| 2Dh | quad, flat, raw texture | 301 | 81 | 354133 | 922 | 2.60 | 31 | 0 | 14 |
| 2Eh, 2Fh | quad, flat, texture and raw texture, semi-transparent | 66 | 0 | 170336 | 0 | 0.00 | 0 | 0 | 0 |
| 30h | triangle, Gouraud | 484 | 44 | 86706 | 89 | 1.03 | 1 | 0 | 0 |
| 32h | triangle, Gouraud, semi-transparent | 4 | 2 | 21929 | 44 | 2.01 | 1 | 0 | 0 |
| 34h | triangle, Gouraud, texture | 63 | 18 | 44469 | 335 | 7.53 | 31 | 0 | 0 |
| 38h | quad, Gouraud | 342 | 74 | 277022 | 265 | 0.96 | 1 | 0 | 0 |
| 3Ah | quad, Gouraud, semi-transparent | 4 | 1 | 45483 | 1 | 0.02 | 1 | 0 | 0 |
| 3Ch | quad, Gouraud, texture | 67 | 22 | 97436 | 664 | 6.81 | 31 | 0 | 0 |
| 60h to 7Eh | the 20 rectangle classes, 8 of them semi-transparent | 1445 | 0 | 650175 | 0 | 0.00 | 0 | 0 | 0 |
| A0h | upload | 323 | 0 | 5800526 | 0 | 0.00 | 0 | 0 | 0 |

Exact classes: 12450 commands, 0 differing pixels. Interpolated classes: 1832 commands, 6523 of 1618968 touched pixels
differ, 4.03 permille; 0 far pixels, 41 on steep polygons; largest Gouraud step 1; no row outside. The mask bit differs
on 2 pixels (25h: a neighbour texel with another bit 15, inside the texel-distance test).

Fix round m7-vkcore20afix1, revision `0559a0302d`, MJS 261221-231359-5d64e2 (the same driver): with the steep polygons
judged, the coverage test and the count of pixels without a verdict, the three runs gave the same tables (synthetic
scenes: 6523 differing pixels, 41 on steep polygons, 0 far; title 1296, stage 1742, no steep polygon, 0 far), 0 pixels
not tested in each, all "inside the tolerance" under `--strict`; the three steep controls each counted 1 far pixel
(scene 84, a 25h command with texture rates 29 and 80 texels per pixel in u and v, so steps 1 and 2) and ended with 1.

**Title screen** (one frame of the game, captured in the job with `pc_game --dump-gpu-at`; the capture stayed in the job):

| Code | Class | Commands | With a difference | Pixels touched | Pixels differing | Permille | Step | Far | Steep |
|---|---|---|---|---|---|---|---|---|---|
| 02h | fill | 12 | 0 | 560024 | 0 | 0.00 | 0 | 0 | 0 |
| 2Ch | quad, flat, texture | 40 | 8 | 532864 | 16 | 0.03 | 19 | 0 | 0 |
| 38h | quad, Gouraud | 8 | 4 | 192000 | 1280 | 6.67 | 1 | 0 | 0 |
| 3Ah | quad, Gouraud, semi-transparent | 8 | 0 | 40744 | 0 | 0.00 | 0 | 0 | 0 |
| A0h | upload | 17 | 0 | 279422 | 0 | 0.00 | 0 | 0 | 0 |

Interpolated classes: 1296 of 765608 touched pixels, 1.69 permille; nothing out of scope in the frame. The mask bit differs on
the 16 pixels of 2Ch (a neighbour texel with another bit 15; none is far).

**First stage** (one frame in play, the same way):

| Code | Class | Commands | With a difference | Pixels touched | Pixels differing | Permille | Step | Far | Steep |
|---|---|---|---|---|---|---|---|---|---|
| 02h | fill | 12 | 0 | 527472 | 0 | 0.00 | 0 | 0 | 0 |
| 24h | triangle, flat, texture | 912 | 8 | 6069 | 8 | 1.32 | 1 | 0 | 0 |
| 2Ah | quad, flat, semi-transparent | 8 | 0 | 23328 | 0 | 0.00 | 0 | 0 | 0 |
| 2Ch | quad, flat, texture | 2626 | 390 | 655496 | 1734 | 2.65 | 14 | 0 | 0 |
| 2Eh | quad, flat, texture, semi-transparent | 144 | 0 | 8200 | 0 | 0.00 | 0 | 0 | 0 |
| 38h | quad, Gouraud | 8 | 0 | 256 | 0 | 0.00 | 0 | 0 | 0 |
| A0h | upload | 17 | 0 | 377217 | 0 | 0.00 | 0 | 0 | 0 |

Interpolated classes: 1742 of 670021 touched pixels, 2.60 permille; nothing out of scope in the frame.

Limits of these figures: one driver (llvmpipe), one frame of each of two scenes, N = 1 only. A hardware driver may move
the rounding bands (V8 measures the user's machine); the game's dithered and windowed primitives, lines and copies did
not occur in the two frames.

### V4 to V6 synthetic results

At `ff6e1c538d` (m7-vkprim20a, MJS 261221-233417-5add2a, lavapipe), `tests/vk_prim.c` replayed all 107
exported scenes at N = 1 with the same verdicts and per-command repair as the capture tool. The table now comes from
`pc_gpuvkcmp`. Strict `make pc-vk-test` also runs `pc_vkprim` for the extra checks. All draws were in scope, with zero unsupported commands.

| Sweep | Result |
|---|---|
| V4, including dither-phase | Across all 3,029 interpolated commands, 8,498 of 2,618,807 touched pixels differed (3.24 per mille). Maximum Gouraud step 1. All 41 steep differences judged, zero far or untested pixels, every row within tolerance. A separate N = 2 tile matched with dithering off and with the original phase enabled. |
| V5, tex-window and window-wrap | All 37 textured commands with active E2 matched exactly. |
| V6, including line-copy-read | Zero differing pixels across 15,217 exact commands, including every line and polyline and 28 copies touching 229,125 pixels. All 2,223 GPUREAD words matched both the software renderer and the recording. |

**Negative control:** `make pc-vk-test` runs the harness a second time with `--wrong-pixel 20`: one bit of one pixel is
flipped in the Vulkan VRAM after a flat triangle. That run must count exactly 1 differing pixel in the exact classes and
end with exit status 1; otherwise the target fails.

**The game through the switch** (m7-vksink20a; MJS 261222-001836-16ae1b at `ba763cfcca`, `make pc-vk-shadow VK_SWDRIVER=1`, llvmpipe;
three replays from power-on, each run with the original renderer, with Vulkan and in shadow mode every 15 frames). Run again on
the merged 2.0 with m7-vkprim20a's drawing behind the switch (m7-sinkmerge20a; MJS 261222-100127-be8389 at `360974b5a6`): every
figure of the table, of the per-class line and of the six pictures came out the same, digit for digit, and so did the first difference:

| Replay (moments) | Frames | GP0 calls | Frames compared | Calls compared | Differing pixels, in scope | Carried in | Dithered | Texture window | Lines | Copies | Verdict |
|---|---|---|---|---|---|---|---|---|---|---|---|
| power-on (intro-start, title-logo, menu-new-game, door-pre) | 4,998 | 2,346,385 | 333 | 138,829 | 24,693 | 23,696 | 0 | 0 | 0 | 0 | inside the tolerance |
| ruin-boss (boss-dark-left) | 5,296 | 2,287,138 | 353 | 132,183 | 12,533 | 19,887 | 0 | 0 | 0 | 0 | inside the tolerance |
| town (tree-green) | 6,661 | 3,811,774 | 444 | 210,012 | 65,781 | 58,043 | 0 | 0 | 0 | 0 | inside the tolerance |

Per class, the largest share of differing pixels over the three runs (permille of the pixels the class touched; largest step):
24h triangle, flat, texture 4.70 (22); 2Ch quad, flat, texture 2.77 (31); 2Eh the same, semi-transparent 0.65 (25); 38h quad,
Gouraud 6.52 (1, no far pixel). Exact in all three runs (0 differing): 02h fills, 26h, 2Ah, 3Ah, 62h and 64h rectangles, 74h, A0h
uploads. The first difference of every run is the same one: frame 15, 2Ch, 1 of 28 pixels, step 6.

The RAM hash chain of the Vulkan run and of the shadow run equals the original run's at every checkpoint (13, 12 and 12).
The six pictures, Vulkan against original (320x240 = 76,800 pixels): intro-start 0 pixels differ, title-logo 322, menu-new-game
320, door-pre 278, boss-dark-left 17, tree-green 509 (texel-boundary pixels of textured polygons and one-step Gouraud bands).

Limits: none of the four kinds occurs in these replays (no dithered polygon, no texture window, no line, no copy: the
game leaves dithering off here and the scrolling-texture stages are not on these routes), so V4 to V6 are still unproven in play and
the counts above say nothing about them. "Carried in" is what the 14 frames between two compared ones left different: the same
interpolation differences, counted once more on pixels that stay on screen. One driver (llvmpipe), scale 1. The texel-distance
test is not run live (see "Shadow mode").

After the merge (m7-sinkmerge20a) the limit is the same one, for the same reason: the three replays hold no dithered polygon, no
texture window, no line and no copy, so the run has no "skipped" row and also no row that proves m7-vkprim20a's lines, copies,
windows and dither in play. Those are proven only by `make pc-vk-test` (captures and synthetic scenes). One thing of the
switch is older than that drawing and was left as it is: the
switch does an 80h copy itself on the CPU (`vk_copy`) and answers a C0h read itself, so `src/pc/gpu/vk/copy.c`'s copy and
`gpu_vk_gpuread` are reached by `pc_gpuvkcmp` only, never from the game. (Closed by m7-sinkmerge20afix1, "Who touches the
drawing" and "Shadow mode": shadow mode now judges lines, texture windows and dithered polygons, and the census, the flicker
recorder and the button pictures go through the switch.)

Still open, found by reading the merged tree (not run; a task of its own):

- (Closed by m7-gfxrows20a: the Renderer option's row is live, "The sink switch" above.) The programs players get are built without `MML_VK=1`,
  so there the row says `Not included in this build`.

## Framebuffer census

The census half of V11 (m7-fbcensus20a, m7-fbcensus20afix1; study R1 (c)): where does the game use the picture itself as a texture, copy it, read it
back or upload over it? At a scale above 1 each such place breaks unless the renderer knows it.

**How it is taken.** `src/pc/gpu/fbcensus.c` is a developer hook at the software GPU's input (an observer beside the capture tap of
`gpu_soft`; nothing is installed unless the environment names a folder, `PC_FBCENSUS_DIR`). It sees every GP0 command and GP1 word
before it runs and keeps the "picture": the display rectangle now and the one before, and the areas drawn to in this frame and the
last (the drawing area in force at each primitive, each fill, each copy's destination). It records six classes: `TEX` (a textured
primitive whose sampled texels overlap the picture), `TEXPAGE` (only its 256-texel page does), `CLUT` (its palette row does),
`COPY` (every GP0 80h), `READ` (every GP0 C0h) and `UPLOAD` (a GP0 A0h over the picture), each with the frame, the pass, the stage,
the command byte, the areas and who built it: the packet's address for an ordering-table packet, the call chain for a command sent
directly. The stage is part of a row's key: the same packet met in two stages is two rows, each named from its own stage's overlay.
Every area is a region, the rectangles of VRAM the access really touches: one function (`fbcensus_access`) splits every command's
areas where the GPU wraps them (a transfer, a fill and a palette row at x 1024 and y 512; texture coordinates at 256 inside the page
and through the texture window; a page at the VRAM's right edge), so an access whose wrapped part alone lies in the picture is a row
like any other. A region holds six rectangles; an access that would need more is counted (`split_over`) and is a `GAP:`. `tools/pc/vk_fbcensus.py merge` reads one table per replay of `config/release_milestones.yaml`, checks every field, names
the builders and prints the coverage and a `GAP:` line for whatever it could not read as clean; `report` groups the rows into cases.

**The run** (MJS 261222-133244-0e7711 at `ec7813131e`: `PC_FBCENSUS_DIR=... tools/pc/release_check.py --jobs 8 --timeout 10800`, then `merge` and `report`;
the second census, with the stage in the key and the wraps followed):
372 of the 373 replays gave a table: 10,139,122 frames, 6,246,189,934 GP0 commands, 6,044,617,067 textured primitives,
20,980,470 uploads, 2,909,938 VRAM copies, 0 VRAM reads, 10,042,479 fills. Rows (occurrences): `TEX` 576,570 (16,086,930), `TEXPAGE` 8,010
(130,466,089), `CLUT` 20 (4,470), `COPY` 20,442 (2,909,938), `READ` 0, `UPLOAD` 0. No access had more parts than a region holds
(`split_over=0` in all 372 heads) and no row of the merged table has a region of more than one rectangle: in these replays no
access that the census records wraps. `merge` ended with 210 `GAP:` lines of two kinds: 1 replay without a table
(limit 3), and 209 whose head list of distinct drawing areas is cut at 32 entries (`seen_over`: the list is a summary only, the
detection does not read it, but the list of drawn areas printed for those replays is not complete). No `GAP:` line names a dropped
row; the count of drawn areas past the sixteen a frame keeps (`area_over`) is 0 in the 163 heads without a `GAP:` line and in the
199 of the 209 `seen_over` lines the job's log shows (it prints the first 200 lines; the other 10 were not read, and the tables went
with the job's scratch).

**Against the first census** (MJS 261222-012150-8fec8e at `b1176e2cd5`, 371 replays, format 1: the stage outside the key, boxes cut
at the VRAM's edge and at U or V 255): the rows and occurrences of every class are the same numbers, and so are the stage lists and
the areas of each case in the table below. The second run adds `long-play` (the totals grow by 483,061 frames, its frame count when run alone, and 191,643,414 GP0 commands; no row of any
class). A key with the stage in it can only split rows, so the equal row counts say that no key of the first census was met in two
stages of one replay: its stage lists were right. Following the wraps added no row: nothing in these replays reaches the picture
through a wrap. No negative sentence below changes; each now also holds for a wrapped access.

**Limits.** (1) The builder of an ordering-table packet is its address, and every case found lies in a frame's primitive buffer, so
the table below names the functions from the code (the only callers of `SetDrawMove`, the one writer of a 15-bit page word that
points at a display buffer), not from the hook. The stage is in each row's key, so the stage lists
below, and the overlay symbol file a packet is looked up in, are those of every occurrence. (2) Exact regions: the transfers (upload, read, copy), the fill and a textured rectangle without a texture window (the texels of its pixels
inside the drawing area). Upper bounds, so a row may name a texel that was not read but never misses one that was: a textured polygon (the box of its corners' coordinates),
a primitive under a texture window (the box between the lowest and the highest coordinate the window leaves) and the palette row (16 or 256 entries, whichever are read).
`tests/fbcensus_driver.c` (`regions`) compares the regions with the words the software GPU reads and writes: 500 random accesses of each of eleven kinds with a fixed seed. (3) The census covers what the replays visit: all 31 stages (0 to 30) were
visited; `support-continue-save3` gave no table (its parent
`support-save2` failed its card check in the census run; the parent's own table was written and is counted).
That was a fault of the check, not of the game or the hook: it read the 1.0 card, not the `-2.0` one the program saves to (repaired by m7-releasecard20a,
2026-12-23), so a new census should have all 373. The stage is the game's
stage byte read at every frame, whether or not a stage is loaded: the value it holds before the first stage loads counts as a visit
(so "stage 0 visited" also rests on the replay list, which has replays that play in it). The hook records
the stage, not the screen, so coverage by screen is only what the replay list says (title, the options menu, pause, shops, save and
Continue, game over, the ending and the epilogue of stage 30 are in it); whether the map, the status and item screens and each movie
were on screen is not measured.

### The cases, and what the renderer must do

| What a player sees | Where (census) | Built by | Size in VRAM | At scale 2 and 4 |
|---|---|---|---|---|
| Moving surfaces of five stages (water and the like): a texture strip rotated a few rows per frame | stages 9, 11, 14, 17 and 20: 2,909,938 `COPY` (GP0 80h from the ordering table, `DR_MOVE`), each strip in two parts (the wrap); source and destination both in texture pages (x 320 to 895, y 256 to 511), never in a display buffer. The `TEX` and `TEXPAGE` rows with target `drawn` or `drawn-last` (146,176,277 occurrences, polygons 24h, 26h, 2Ch, 2Eh) are the polygons that sample those strips in the frame of the copy or the next | `Stg_vram_strip_scroll` (`src/ovl/st09/sprite_fx.c`, `st0e/switches_and_objects.c`, `st11/vram_strip_scroll.c`, `st14/boss_and_lake_group.c`), `Stg_scroll_vram_strips` (`st0b/lake_encounter.c`) | strips 8 or 16 wide, 1 to 64 high | **Scale the copy.** The copy runs in the scaled VRAM image, N times each coordinate and size, in stream order: a polygon later in the same ordering table samples the moved strip, so the copy image must be brought up to date after it (`tex_sync`). Texels there were uploaded as N x N blocks, so the scaled copy is exact. This is V6's copy (GP0 80h) with one rule added: source and destination may overlap (a strip moves inside its own column), so the copy goes through the second image, never in place |
| The round distortion of the scene in the last stage (a lens over the picture: eleven rings of sixteen quads) | stage 26: 376,696 `TEX` and 46 `TEXPAGE` occurrences (7 replays), polygon 2Ch on the 15-bit pages 100h, 101h, 110h and 111h (x 0 or 64, y 0 or 256), target `display-last`: the buffer being drawn, sampled while it is drawn | `Effect_draw_radial_mesh` (`src/main/world_draw.c`), called by `Scene_draw_step` for each live record of pool class 60 | up to 320 x 240 of the draw buffer per frame, 176 quads | **Special case, small.** The texel fetch already reads the copy image, which is brought up to date before a textured primitive, so the picture drawn so far is there at scale N. Two things to add: the page word must count as "reads the draw buffer" even when batching (V14) would put the quads in one draw with the scene, and the fetch must sample between PS1 pixels (V9's sampling for 3D) or the lens shows the scaled picture in PS1-pixel blocks |
| Nothing known (a palette inside the picture) | stage 30 (the ending): 4,470 polygons 2Ch on page 1Dh whose palette word is 4 or 5: 16 entries at (64, 0) or (80, 0), line 0 of the first display buffer | not identified (a primitive buffer packet; no upload wrote a palette there in these replays) | 16 x 1 | **Read at scale 1, and look first.** A palette entry is fetched at N times its PS1 coordinate (the top-left sample), which is what the shader does today; that equals the PS1's value only where the line was uploaded or drawn flat. V11 finds the builder and decides whether these polygons show at all (texels of index 0 are transparent) before anything is built for it |
| Screen fades | no case: the fade is untextured semi-transparent polygons; its draw-mode packets carry a 15-bit page word (`GetTPage(2, ...)`, `src/main/game.c`, `src/main/cd_loader.c`) but no primitive samples it | `Fade_overlay_draw_modes` | - | **Nothing** (blending reads the scaled picture already, V2) |
| Wipes, reflections, the pause picture, the map | no case in any replay read: no `READ` at all (the game's C never calls `StoreImage` or `MoveImage`), no `UPLOAD` over a display buffer or a drawn area, no `COPY` from or to a display buffer; none of the three through a wrapped part either (the second census) | - | - | **Nothing**, as far as the replays go (limit 3) |

**For V6 and V9.** VRAM reads by the CPU (GP0 C0h) do not occur, so `gpu_vk_read_vram`'s top-left sample is a debug path only; an
upload never lands on the picture, so no upload has to be merged with scaled drawing.

## What R1 must keep open

For FSR 2.3 / 3.1 (study U2) and for 60 FPS drawing by interpolation (GPU-Q5b: the game's logic stays at 30):

1. **Depth follows the ordering table (P3, P4).** The vertex can carry a precise place and view depth.
   The optional second draw writes reciprocal depth to a separate image. Neither draw uses a depth test.
   Motion vectors are a separate step (P6).
2. **The 3D pass and the 2D pass stay separable.** FSR must see the 3D picture before the 2D picture (text, menus, HUD)
   is drawn; the user's GPU-Q2 wants 2D pixel-sharp. The decoder already knows which primitives are rectangles and
   which polygons; V9 adds the tag (3D, 2D, overlay) per primitive, decided from the R2 table (a vertex with a GTE
   record is 3D). Nothing in R1 may merge the two into one indistinguishable batch stream.
3. **The scaled VRAM is not the output.** The presenter (V7) reads the display rectangle out of VRAM into its own
   image; upscalers and the interpolated frame work on that image and on side attachments, never in VRAM. So VRAM keeps
   PS1 semantics (a game that reads its framebuffer back gets what it drew).
4. **A frame is a recorded list, not only pixels.** For interpolated 60 FPS the renderer must be able to draw the
   primitive list of a game frame twice with different vertex positions (the previous frame's and this frame's, blended
   at t = 0.5). So the decoded primitives of the current and the previous game frame are kept (vertex words,
   state, room for the R2 record ids) until the next flip. Built in V10: "The kept frame lists" below. Game code never
   sees them: game logic, ordering tables and `ps1ram` are untouched, and with the option off nothing is kept.
5. **Jitter.** FSR 2/3 needs a sub-pixel offset per presented frame: a planned addition of the upscaler work (U2). Today the push
   constants hold `scale`, `uv_round` and the draw area's two columns; the jitter adds an offset pair there, applied to 3D primitives only.
6. **Motion vectors** come from R2's table (the same vertex key in two consecutive frames gives the screen motion);
   primitives without a record get zero motion. R1 only has to keep the key with the vertex (item 4).
7. **No Vulkan handle is hidden.** `VkDev` exposes instance, physical device, device, queue and family: AMD's kit is
   given these and our images (the reason SDL_GPU was rejected in the study).
8. **Options.** Renderer, scale, "Fix flicker" (FLICKER-Q1, on for players with either renderer), upscaler and
   "30 FPS (original)" / "60 FPS" register in the option table of [options-menu.md](options-menu.md); the renderer reads
   them through one settings struct, set between frames only.

## The kept frame lists (V10, built in m7-framelist20a)

`src/pc/gpu/vk/framelist.c` (interface and field list: `framelist.h`) holds what was drawn in the current game frame and
in the one before it. Plain C in every build, no Vulkan type, nothing allocated; it draws nothing itself. Not a line of
`gpu_vk.c` changed: the lists are fed by the sink switch (`gpu_select.c`) from the one decoder every word for the Vulkan
renderer passes, so they hold exactly what that renderer was given, in Vulkan and in shadow mode. With the original
renderer, or with the switch `--frame-list` off (the default), no function of the file is called.

**An entry** is one whole command in draw order: a polygon, rectangle, line or polyline with its words; a fill; a
VRAM-to-VRAM copy; an upload's pixels as they arrived (the rectangle, the first pixel, the data words); a read (it
changes nothing and is not drawn again, but it marks where the game read between two primitives). Each entry carries
the drawing state it met as the six GP0(E1h to E6h) words (page, blend, depth, dither; texture window; drawing area;
offset; mask), decoded on request by `framelist_state`, which also applies a textured polygon's own page and blend
mode. It carries the address its first word was read from when it came through an ordering table (inside the arena,
behind the packet's tag; NULL for a libgpu call such as `LoadImage`), which is the key R2's vertex records use, and
four free words for R2's record ids, one per vertex (`framelist_last` gives the entry just added to whoever fills them;
since P2 they hold the ids of the side table of exact corners while the lookup is on, 0 for a whole-pixel corner and
while it is off: [precise-lookup.md](precise-lookup.md), "The side table").

A listener's pixels (`gpu_select_write_rect`: the button pictures) are no input of the game, but the picture has them: they
are kept as an upload under no mask bit, at the place where the renderer got them, before the command whose report the
listener answered (m7-precisejoin20a). A list drawn again is heard by no listener, and none is drawn again in shadow
mode while a recorder holds the software GPU's pixels (`gpu_select_hold_soft_pixels`). A listener must not write between two
pieces of one upload: the Vulkan side writes an upload whole at its end, over such a picture, while the list would hold
the picture on top. Nothing does today: `LoadImage` (`src/pc/psyq/libgpu.c`) sends its pieces in one loop, and the reports
come with the upload's command and behind its last word.

**What a frame is.** A frame begins right after a GP1(05h) word (the display start: the game's flip) and ends with the
next one. The definition is by the picture: *drawing list N again onto the VRAM as it was when frame N began gives the
VRAM as it was when frame N ended*, all 1024 x 512 pixels, and the picture shown is the display rectangle of that VRAM.

| Event | What the lists do |
|---|---|
| a flip (GP1(05h)) | the current list becomes the previous one, the one before it is gone, a new whole list begins |
| a vblank without a flip (the picture is presented again, or read) | nothing: the lists are as they were |
| two flips with nothing between them | an empty list; drawing it again changes nothing, which is what happened |
| a pass the game draws but never shows (no flip between two passes) | both passes are one frame: one list |
| a load | its uploads are entries like any other; a frame with more data than the ceiling is marked not replayable (below) |
| a movie | each film frame's uploads are entries; a film frame is a frame like any other |
| an upload cut by a flip, or cancelled by GP1(00h/01h) | each list holds the pixels that arrived in its frame; the cancelled rest is in no list |
| the change to the original renderer | both lists are gone (`FRAMELIST_NONE`); nothing is kept while it draws |
| the change from the original renderer, or between Vulkan and shadow mode | the lists begin again in the middle of the frame: the current one is `FRAMELIST_PARTIAL` (the equality holds from where it began, but it is not a whole game frame), the previous one is none; the first flip makes whole lists again |
| a lost device (any failure of the Vulkan GPU) | both lists are gone; the original renderer goes on |
| `gpu_select_reset` (the GPU reset at start), a cleared VRAM | as a change of renderer: the lists begin again |
| a skipped scene, fast loading | no rule of their own: they change which words reach the GPU and when, not what a frame is. The drawing a skipped scene leaves out (`gpu_soft_set_unseen`) is also left out on Vulkan. Each entry remembers its visibility |

**The ceiling.** Each of the two lists has room for 16,384 entries and 2,097,152 words (command words and upload
data), fixed arrays of about 9.4 MiB each on a 64-bit host (static storage, separate from the scaled snapshots below). Measured on the three replay groups of
`tools/pc/vk_shadow.py` (power-on, town, ruin and boss; 16,961 lists a mode, MJS 261222-055225-b2ec91): the largest
list asked for 1,649 entries and 977,743 words, of which 13,794 were command words; the rest was the upload data of a
load. The ceiling is about ten times those entries and twice those words (the first ceiling, 1,048,576 words, left 7%
and was raised). A frame that asks for more is
marked not replayable: the entries kept so far stay readable, `need_entries` and `need_words` go on counting what the
frame asked for, `framelist_replay` refuses the list, and the next frame starts clean. A later feature must handle
that state (show the frame as it is, without an in-between picture).

**Drawing a list again.** `framelist_replay(which, gp0, draw, user)` sends list 0 (current) or 1 (previous) as GP0
calls that carry their own state: before an entry the state words that differ from the last ones sent, then the
command. `draw` may skip entries. `gpu_select_framelist_check` is the test of the definition on the live renderer: it
puts back the VRAM a frame began on, draws the list again (with the software GPU in shadow mode, with the Vulkan GPU
through the switch in Vulkan mode), compares the whole VRAM with what the direct run left, and restores everything.
`--frame-list check[:N]` does that at every N-th flip of a run and prints `gpu_select: frame list: drawn again every N:
checked=C differing=D not replayable=R unsure=U` at exit; `tools/pc/vk_shadow.py --frame-list N` runs the game's replays
that way and fails without that line, with C = 0, D > 0 or U > 0.

**Scaled Vulkan replay (m7-steady20afix2).** Each exact polygon supplies its own saved record IDs for
position, depth and texture interpolation. If lookup fails the polygon uses whole corners and the missing
record counter rises once for that polygon. Above 1x the check also starts from the saved drawing image,
compares every RGBA byte before downsampling and restores the live image, even when checking the previous
list mid-frame. Smooth edges uses twice the selected scale on each axis. A scale change restarts the lists.
Each draw uses its original scene-skip visibility even if skipping begins or ends before the flip.
A missing snapshot or a split upload at either scaled boundary makes the check inconclusive.
Before N4, even unchecked keeping read back a full scaled image each flip (about 11 ms at 4x). Keeping scaled lists costs four full images (two starting
images, live and replay), 128 MiB total at drawing scale 4x, allocated when entering that scale.

On llvmpipe with Steady models on at 4x and Smooth edges off, the pc_steady test picture took 19.7 ms
to draw and another 104.5 ms to check at the flip (5.3 times the direct cost, MJS 261224-063332-07dc47,
one sample before a separate scene ran out of memory). Smooth edges at 4x drew at 8x and took 46.9 and
385.0 ms respectively. The check includes transfers, comparison and restoration. For 60 FPS, time the
intermediate draw separately and keep the full check out of the presentation loop.

**How the 60 FPS task asks for "this frame's list with other vertex positions"**: [interpolation.md](interpolation.md),
"The kept list, as N4 reads it".

N5 must budget for the presenter's fence. N4 records the private draws in
the live command buffer without waiting at the flip. In a window the next
`gpu_vk_picture` calls `submit_wait`, so the game thread still waits for
any unfinished private draws along with the live picture before presenting.

## Tasks

At most one coder-day each. "Owns" lists the files a task may change; two tasks may run at the same time only when
their owned files do not overlap. All renderer code stays under `src/pc/gpu/vk/` and (for options and hooks)
`src/pc/features/`; game C gets at most `PC_HOOK()` lines; `make check` stays byte-identical.

### R1: the rest of the renderer

| Id | Task | Owns | Needs | Done when |
|---|---|---|---|---|
| V1 (done, m7-vkcore20a) | Measured baseline: run the harness on the synthetic scenes and on two game captures (title, first stage) at N = 1, fix what the exact classes show, set the tolerance numbers | `src/pc/gpu/vk/gpu_vk.c`, `shaders/prim.*`, `src/pc/gpuvk/vkcmp.c`, this note | m7-vkbase1 | exact classes at 0; table and final numbers in this note; `make pc-vk-test` strict in a job |
| V2 (done, m7-vkcore20a) | Semi-transparency, the four modes (B/2+F/2, B+F, B-F, B+F/4), with the texture's bit 15 choosing per texel | `shaders/prim.frag`, `gpu_vk.c` (no `blend.c`: the destination read was picked) | V1 | modes are exact at N = 1 for flat primitives (integer maths: mode 0 and 3 need the destination in the shader, so the draw reads the copy image or uses a two-pass form; the task picks and measures) |
| V3 (done, m7-vkcore20a) | Mask bit: "check mask before draw" (GP0 E6h bit 1) | `shaders/prim.frag`, `gpu_vk.c` (state only) | V2 (shares the destination read) | the mask scenes of `pc_gpusoft` equal |
| V4 (done, m7-vkprim20a) | Dithering (the 4x4 table, Gouraud and modulated-texture polygons only; at N > 1 an option decides between the PS1 pattern per PS1 pixel and none) | `shaders/prim.frag`, `src/pc/gpu/vk/dither.h` (new) | V1 | dithered classes inside the tolerance at N = 1 |
| V5 (done, m7-vkprim20a) | Texture window (GP0 E2h) | `shaders/prim.frag`, `gpu_vk.c` (state only) | V1 | window scenes equal |
| V6 (done, m7-vkprim20a) | Lines (40h to 5Fh, polylines) and VRAM-to-VRAM copy (80h), GP0 C0h port read | `src/pc/gpu/vk/lines.c`, `src/pc/gpu/vk/copy.c` (new) | V1 | the harness has no "skipped" row |
| V7 (built: m7-vkpresent20a; "The presenter" above) | Presenter: a Vulkan surface on the SDL window, swapchain, the display rectangle (GP1 05h to 08h) scaled into it with the modes of today's presenter (integer, aspect), window resize, device loss | `src/pc/gpu/vk/present.c` (new), `src/pc/sdl/video_vk.c` (new), a switch in `src/pc/sdl/video.c` | m7-vkbase1 | a game frame on screen through Vulkan with a developer switch; the software path untouched when the switch is off |
| V8 (built: m7-vksink20a; "The sink switch" above) | The sink switch: the game's stream goes to the chosen renderer; frame start and end; the software GPU keeps running beside it in a debug mode ("shadow") for live comparison | `src/pc/gpu/gpu_select.c` (new), `src/pc/features/renderer_opt.c` (new) | V7 | the game is playable on the Vulkan renderer at N = 1 |
| V9 | [Renderer](renderer-scale.md) and [in-play resolution selection](scale-play.md) built (m7-scaleplay20a). Scale N > 1: uploads and readbacks at scale, texture sampling between PS1 pixels (nearest for 2D, option for 3D), the 2D / 3D tag per primitive | `gpu_vk.c`, `shaders/prim.*` | V8 | N = 2, 4 in play; text and menus pixel-sharp (GPU-Q2) |
| V10 | **Done (m7-framelist20a).** The frame's primitive list kept across the flip (item 4 above), no behaviour change: "The kept frame lists" above | `src/pc/gpu/vk/framelist.c` (new), `gpu_select.c` (the feed and the replay check; no line of `gpu_vk.c`) | V8 | harness unchanged; every list of random streams and of the game's replays drawn again equals the direct run (`make pc-vk-select-test`, `tools/pc/vk_shadow.py --frame-list N`) |
| V11 | Framebuffer effects at N > 1, from the census ("Framebuffer census" above; the census itself is done, m7-fbcensus20a and m7-fbcensus20afix1). (1) The texture-strip copies: V6's copy through the second image, a test with an overlapping source and destination, the five stages' strips equal to `gpu_soft` at N = 1 and the same picture at N = 2 and 4 (0.3 day). (2) The radial mesh of stage 26: the draw buffer as a 15-bit texture, sampled between PS1 pixels, never batched with what it reads (0.4 day). (3) The ending's palette in line 0 of the picture: find the builder (a write watch on the packet, or the census row's pass in a capture), decide (0.2 day). (4) Rerun the census when a replay of a screen not yet visited exists (0.1 day) | `gpu_vk.c` (texture sync), `src/pc/gpu/vk/copy.c` (with V6), `tools/pc/vk_fbcensus.py` | V6, V9 | each case of the census table right at N = 2 and 4 against `gpu_soft` scaled up; the census has no `GAP:` line that hides a case |
| V12 | Built (m7-gfxrows20a). Display and Resolution change in play. Renderer changes on restart. | `src/pc/features/options/option_table.c` | V8, the options-menu task | options change between frames without a restart where possible |
| V13 (built: m7-winvk20a; the run on the PC is open) | Windows: MinGW compile and link with `MML_VK=1`, the notice in the Windows package, a run on the Windows PC by the orchestrator | `tools/pc/win/configure_win.py` (the M11 block), `tools/pc/win/win_check.sh`, `tools/pc/win/vk_run.py` (new), `docs/pc-windows.md` | V7 | `make win` with the renderer; first frame on the Windows PC |
| V14 | Built (m7-vkspeed20a). Track image layouts and reduce command recording costs. [Scale changes](scale-play.md) can still stall on allocation. | `gpu_vk.c` | V8 | frame time at N = 4 on the user's machine on record |

### R2: precise vertices and depth

| Id | Task | Owns | Needs | Done when |
|---|---|---|---|---|
| P1 | Built. The [GTE record](gte-record.md) stores projected coordinates and view depth by destination address outside game RAM. | `src/pc/features/precise/record.c` | none | a test proves the game's RAM hash is unchanged with the record on |
| P2 | The lookup: the sink is told the address of each primitive (the ordering-table walk knows it); hits and misses are counted per primitive class | `src/pc/features/precise/lookup.c` (new), `src/pc/gpu/gpu_select.c` | P1, V8 | hit rate per stage on record (done, m7-precise20a: [precise-lookup.md](precise-lookup.md); every stage's share is P1's, and the note names P5's goal) |
| P3 | Precise positions and depth as new vertex fields, read by the vertex shader, integer fallback on a miss | `shaders/prim.vert`, `gpu_vk.c` (vertex fill) | P2, V9 | no wobble on a turning camera at N = 4; option off = integer positions, harness unchanged; **built** (m7-steady20a: [steady-models.md](steady-models.md); the option `graphics.steady_models`) |
| P4 | **Done (m7-depthimage20a).** Optional reciprocal depth in packet order | `gpu_vk.c`, `src/pc/gpu/vk/depth.c` | P3 | paired stage pictures and a slanted plane checked per pixel |
| P5 | **Done (m7-precisewriters20a, joined in m7-precisejoin20a).** The misses: the places that copy or compute screen words by hand (`Tile_split_quad` and the like) get their own record calls through `PC_HOOK` | `src/pc/features/precise/`, hook lines in the named game files | P2 | hit rate above the number P2 set as the goal |
| P6 | **Done (m7-motionvec20a: [motion-vectors.md](motion-vectors.md); a developer switch, no option reads it yet).** Motion vectors from two frames of records; the velocity attachment | `src/pc/gpu/vk/velocity.c` (new), `framelist.c` | P4, V10 | a velocity picture of a moving camera that looks right |

### P4 depth picture

Set `MML_VK_DEPTH=1` before starting the Vulkan renderer. With the switch off there is no image,
extra draw or depth readback. With it on, `gpu_vk_read_depth` takes a rectangle in drawing pixels
and returns one row-major float per pixel. The rectangle begins at the display origin times the
drawing scale. Read before shrinking for Smooth edges. A zero return invalidates the entire result.

`src/pc/gpu/vk/depth.c` defines which writes survive. The image is R32_SFLOAT over the full
1024 × 512 VRAM times the drawing scale on each axis. It uses 2 MiB at 1× and 32 MiB at 4×
before alignment. The two display buffers share that allocation. Readback reuses the staging buffer.
Near is 1 SZ unit, larger values of 1/z are nearer and zero means unknown at infinity. A consumer
uses inverted and infinite depth. At 1× or with Steady models off the record supplies z alone.
The original integer screen positions, sprite classification and colour draw stay in force.

On lavapipe with four threads, the 144-pass ruin turn with Steady models off took
8.89 ms per picture without depth and 15.15 ms with it at 1× (1.70×).
At 4× the times were 57.59 and 84.24 ms (1.46×). These are whole-game timings
with the queue drained at each endpoint and no capture during the turn. The renderer
reported 15,925,248 and 18,022,400 bytes at 1×, 80,936,960 and 114,491,392 at 4×
(MJS 261224-094554-bc2cfa, e1380665e7, before the later town replay ran out of memory).
The final revision (3c618d4303, MJS 261224-125403-79c718) measured 4.51 and 9.60 ms at 1× (2.13×), 18.21 and 28.24 ms at 4× (1.55×).

**With the picture in between and the kept list (m7-gfxstack20a).** The private picture has its own depth image: copied from the
live one when the private colour is seeded, drawn, cleared and written by the same rules, with each corner's SZ between its two
frames (`gpu_vk_between_depth`). No private draw reaches the live depth. A list check draws into that second image too
(`gpu_vk_depth_aside`), because its whole-VRAM writes would clear the live one. A corner that only carries depth (`whole`) stays
whole-pixel in both replays, so the switch changes no colour. Cost while both switches are on: two more depth images.

### Order and what can run in parallel

1. **V1, V2 and V3** are done (m7-vkcore20a).
2. Then three lanes at once: **V4, V5 and V6** (done, m7-vkprim20a); **V7 then V8**
   (presenter and switch: own files); **P1** (GTE record: own files). **V4, V5 and V6** each touch `prim.frag` or new
   files of their own: one coder takes them one after the other, so that `prim.frag` has one owner at a time.
3. After V8: **V9**, **V10** and **V13** by different coders (V9 owns `gpu_vk.c` then; V10 only the batcher part, so
   V10 starts when V9's upload work has merged); **P2** follows P1 and V8.
4. Then **V11, V12, V14** and **P3 to P6** in their "Needs" order. The flicker fixes (study F1, F2) and the upscalers
   (U2; GPU-Q1: the FSR 3.1 GPU run is the first job of that work) start when P4 and P6 are in.

The shared files are `gpu_vk.c` and `shaders/prim.frag`: a task that needs one of them outside its row says so in its
claim, and the orchestrator does not run two such tasks at once.

## State of the first stage

Written by m7-vkbase1, brought up to date by m7-vkcore20a; the job numbers are under "Measured".

- Build ground: done as described above.
- Renderer and harness: written, compiled and linked on Linux; V1 to V3 done; the tolerance, the tables and their limits are under
  "Tolerance" and "Measured" above.
