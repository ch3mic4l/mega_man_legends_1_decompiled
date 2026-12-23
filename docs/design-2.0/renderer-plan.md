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
software GPU implements). It is offscreen: no window, no presenter, nothing a player can select.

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
- **Readback:** `gpu_vk_read_vram` returns PS1 16-bit pixels (at N > 1 from the separate native pass).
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

**How the other layers attach here.** Neither is attached yet: with the switch on, both are absent from the picture until
these steps are done. In `pc_video_present` the SDL renderer is NULL while Vulkan shows the picture (`v->vk != NULL`), so a call that
draws with it after the picture needs that test.

- **m7-overlay20a's overlay** draws its items with `pc_overlay_sdl_draw` after the picture. `pc_overlay_item_rect` and
  `pc_overlay_item_draw` (`src/pc/features/overlay/`) name no presenter and give a premultiplied RGBA bitmap per item.
  Here: one image per item slot, filled when its look changes; then, in `record()` after the picture's quad and in the same
  render pass, one quad per item with a second pipeline (blend ONE, ONE_MINUS_SRC_ALPHA). It is drawn in window pixels, after
  any upscaler, so text stays sharp.
- **m7-fsr1a's filter** replaces `SDL_RenderTexture` for the picture. Here: its two passes run in `record()` between the
  picture's upload and the render pass, into an image of the size `vkpresent_fit_rect` gives, made again with the swapchain;
  the quad then shows that image one to one. The filter's own maths is shared, only the pass code is new.
- **V8** gives the presenter the Vulkan renderer's output: `gpu_vk.c` and `present.c` share one `VkDev` (opened with the
  surface), and the picture image is filled by a copy from the scaled VRAM instead of the upload in `record()`. A 24-bit
  picture (films) keeps the upload.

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
| Textured polygons, one colour | every differing pixel near: equal to the pixel the software renderer draws when every texture coordinate of the command is moved by -1, 0 or +1 (the texel-distance test: the command is drawn again eight times; a coordinate at 0 or 255 stays there); at most 30 permille, plus 8 pixels | the texture coordinate falls on the other side of a texel boundary: the pixel takes the neighbour texel, whose colour may be anything (step 31 is normal here, and so is a different mask bit). Measured: at most 13.63 permille |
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
`support-save2` fails the same card check with and without the census (MJS 261222-072705-68727f at `6ce2d01d19`), so not because of the hook. The stage is the game's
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

1. **Depth is a planned addition (P3, P4), not there yet.** Today `Vertex` holds integer x and y and no depth,
   `prim.vert` writes z = 0, and the render pass has one colour attachment. P3 adds the precise position and depth to
   the vertex, P4 the depth attachment, P6 the velocity attachment. No depth test runs before or after: the PS1's
   painter's order is what the ordering table gives.
2. **The 3D pass and the 2D pass stay separable.** FSR must see the 3D picture before the 2D picture (text, menus, HUD)
   is drawn; the user's GPU-Q2 wants 2D pixel-sharp. The decoder already knows which primitives are rectangles and
   which polygons; V9 adds the tag (3D, 2D, overlay) per primitive, decided from the R2 table (a vertex with a GTE
   record is 3D). Nothing in R1 may merge the two into one indistinguishable batch stream.
3. **The scaled VRAM is not the output.** The presenter (V7) reads the display rectangle out of VRAM into its own
   image; upscalers and the interpolated frame work on that image and on side attachments, never in VRAM. So VRAM keeps
   PS1 semantics (a game that reads its framebuffer back gets what it drew).
4. **A frame is a recorded list, not only pixels.** For interpolated 60 FPS the renderer must be able to draw the
   primitive list of a game frame twice with different vertex positions (the previous frame's and this frame's, blended
   at t = 0.5). So the batcher keeps the decoded primitives of the current and the previous game frame (vertex words,
   state, the R2 record ids) until the next flip, and drawing reads from that list. R1's batch buffer is already
   "decode, then draw"; V10 makes the list outlive the frame. Game code never sees it: game logic, ordering tables and
   `ps1ram` are untouched, and with the option off nothing is kept.
5. **Jitter.** FSR 2/3 needs a sub-pixel offset per presented frame: a planned addition of the upscaler work (U2). Today the push
   constants hold `scale`, `uv_round` and the draw area's two columns; the jitter adds an offset pair there, applied to 3D primitives only.
6. **Motion vectors** come from R2's table (the same vertex key in two consecutive frames gives the screen motion);
   primitives without a record get zero motion. R1 only has to keep the key with the vertex (item 4).
7. **No Vulkan handle is hidden.** `VkDev` exposes instance, physical device, device, queue and family: AMD's kit is
   given these and our images (the reason SDL_GPU was rejected in the study).
8. **Options.** Renderer, scale, "Fix flicker" (GPU-Q3: one option, on by default with the GPU renderer), upscaler and
   "30 FPS (original)" / "60 FPS" register in the option table of [options-menu.md](options-menu.md); the renderer reads
   them through one settings struct, set between frames only.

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
| V8 | The sink switch: the game's stream goes to the chosen renderer; frame start and end; the software GPU keeps running beside it in a debug mode ("shadow") for live comparison | `src/pc/gpu/gpu_select.c` (new), `src/pc/features/renderer_opt.c` (new) | V7 | the game is playable on the Vulkan renderer at N = 1 |
| V9 | [Renderer half implemented](renderer-scale.md), in-play selection pending. Scale N > 1: uploads and readbacks at scale, texture sampling between PS1 pixels (nearest for 2D, option for 3D), the 2D / 3D tag per primitive | `gpu_vk.c`, `shaders/prim.*` | V8 | N = 2, 4 in play; text and menus pixel-sharp (GPU-Q2) |
| V10 | The frame's primitive list kept across the flip (item 4 above), no behaviour change | `src/pc/gpu/vk/framelist.c` (new), `gpu_vk.c` (batcher) | V8 | harness unchanged; the list of two frames can be replayed in a test |
| V11 | Framebuffer effects at N > 1, from the census ("Framebuffer census" above; the census itself is done, m7-fbcensus20a and m7-fbcensus20afix1). (1) The texture-strip copies: V6's copy through the second image, a test with an overlapping source and destination, the five stages' strips equal to `gpu_soft` at N = 1 and the same picture at N = 2 and 4 (0.3 day). (2) The radial mesh of stage 26: the draw buffer as a 15-bit texture, sampled between PS1 pixels, never batched with what it reads (0.4 day). (3) The ending's palette in line 0 of the picture: find the builder (a write watch on the packet, or the census row's pass in a capture), decide (0.2 day). (4) Rerun the census when a replay of a screen not yet visited exists (0.1 day) | `gpu_vk.c` (texture sync), `src/pc/gpu/vk/copy.c` (with V6), `tools/pc/vk_fbcensus.py` | V6, V9 | each case of the census table right at N = 2 and 4 against `gpu_soft` scaled up; the census has no `GAP:` line that hides a case |
| V12 | Options in the game's menu: renderer, scale, fullscreen and resolution | `src/pc/features/renderer_opt.c`, the option table rows | V8, the options-menu task | options change between frames without a restart where possible |
| V13 (built: m7-winvk20a; the run on the PC is open) | Windows: MinGW compile and link with `MML_VK=1`, the notice in the Windows package, a run on the Windows PC by the orchestrator | `tools/pc/win/configure_win.py` (the M11 block), `tools/pc/win/win_check.sh`, `tools/pc/win/vk_run.py` (new), `docs/pc-windows.md` | V7 | `make win` with the renderer; first frame on the Windows PC |
| V14 | Speed and layouts: optimal image layouts instead of GENERAL, fewer copies between the two VRAM images, one submit per frame | `gpu_vk.c` | V8 | frame time at N = 4 on the user's machine on record |

### R2: precise vertices and depth

| Id | Task | Owns | Needs | Done when |
|---|---|---|---|---|
| P1 | The GTE record: a `PC_HOOK` in `src/pc/gte/gte.c` stores sub-pixel x, y and depth for every projected vertex, keyed by the address the screen word is stored to; the table lives outside `ps1ram` and is cleared per frame | `src/pc/features/precise/record.c` (new), the hook lines in `src/pc/gte/gte.c` | none (can start now) | a test proves the game's RAM hash is unchanged with the record on |
| P2 | The lookup: the sink is told the address of each primitive (the ordering-table walk knows it); hits and misses are counted per primitive class | `src/pc/features/precise/lookup.c` (new), `src/pc/gpu/gpu_select.c` | P1, V8 | hit rate per stage on record |
| P3 | Precise positions and depth as new vertex fields, read by the vertex shader, integer fallback on a miss | `shaders/prim.vert`, `gpu_vk.c` (vertex fill) | P2, V9 | no wobble on a turning camera at N = 4; option off = integer positions, harness unchanged |
| P4 | Depth attachment written from the record (no depth test for PS1 order; the buffer is for FSR and the flicker fix) | `gpu_vk.c` (render pass description), `src/pc/gpu/vk/depth.c` (new) | P3 | a depth picture of a stage that looks right |
| P5 | The misses: the places that copy or compute screen words by hand (`Tile_split_quad` and the like) get their own record calls through `PC_HOOK` | `src/pc/features/precise/`, hook lines in the named game files | P2 | hit rate above the number P2 set as the goal |
| P6 | Motion vectors from two frames of records; the velocity attachment | `src/pc/gpu/vk/velocity.c` (new), `framelist.c` | P4, V10 | a velocity picture of a moving camera that looks right |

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
