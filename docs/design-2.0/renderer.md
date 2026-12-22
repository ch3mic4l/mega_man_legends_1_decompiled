# 2.0 design study 3/4: renderer, upscalers and flicker

Study only: options and a recommendation, no code. Read at `mml1-2.0` `20bf398249` (the line numbers below are that
tree's). Feature definitions and the user's fixed answers: [README](README.md). The sibling studies ask two things of
this one: an overlay layer over the finished picture ([cutscene-skip.md](cutscene-skip.md), "Where it draws";
[save-timer.md](save-timer.md), the timer) and smoother motion ([controls.md](controls.md), item (3)).

## Summary

1. Today the game is drawn by our own **software rasterizer** into a 1024x512 16-bit VRAM; the 320x240 picture is scaled
   up by SDL. A higher resolution needs a **new GPU renderer behind the same primitive sink**, chosen per run; the
   software one stays and stays the default, so 1.0 mode cannot change.
2. **Vulkan, written directly** (SDL3 keeps the window): DLSS on Linux runs only on Vulkan, AMD's kit has DirectX 12 and
   Vulkan backends only, and SDL_GPU does not hand out the Vulkan objects either library needs.
3. **FSR 3.1 builds from AMD's published source on Linux: proven here** (shaders to SPIR-V, the C++ runtime and the
   Vulkan backend with g++, linked into one library with no missing symbols). The one GPU run was not done (not
   permitted in this session); the commands are under Evidence for the user.
4. **Licences fit `docs/legal.md`:** FSR 1, 2.3 and 3.1 and AMD's Vulkan backend are MIT. NVIDIA's DLSS library may ship
   with the game in binary form only, under NVIDIA's terms, with NVIDIA's marks on the splash screen and in the credits; each use of a mark needs
   NVIDIA's written approval first (a sample sent at least two weeks ahead).
5. **Flicker:** two causes are proven in the code (polygons dropped whole near the camera; one depth step shared by many
   polygons, drawn newest-added first). Which one makes each flicker the user saw is a hypothesis until a
   capture shows it. Fixes belong in the GPU renderer, fed by a PC-side copy of the data, never by changed game code.

## How it works today

"C" = read in our C; "asm" = seen in the game's assembly; "doc" = taken from a project document.

### The picture path

| Claim | Where | Read as |
|---|---|---|
| Decision D3: our own ordering-table walker and software GP0/GP1 rasterizer into a 1024x512x16 VRAM, shown through an SDL3 texture; "a GL/SDL_GPU backend later behind the same interface"; the bar is regression against PCSX-Redux, not hardware-exact. | `docs/PLAN.md:396`, `:481`, `:547` | doc |
| Once per game pass the frame loop waits `scratchpad[1]` vblanks, sets the display and draw environment, and calls `DrawOTag` on the ordering table built during the **previous** pass; then it swaps buffers and clears the next tables (an 8-entry one, a 4096-entry one and two 512-entry ones). | `src/main/game.c:145` to `:175` | C |
| After the threads have run, the same pass draws the screen effects, the fade overlay and the debug text, and uploads stage images. | `src/main/game.c:184` to `:187` | C |
| `gpu_walk_ot` follows the tag links and hands each primitive's words to one **sink**, a function pointer that can be swapped (`gpu_set_prim_sink`). Today's sink is the software GPU. | `src/pc/gpu/gpu_classic.c:22`, `:40` to `:79`; `src/pc/gpu/gpu_soft.h:132` to `:136` | C |
| The software GPU keeps the whole PS1 VRAM (`GPU_SOFT_VRAM_W` 1024 x `GPU_SOFT_VRAM_H` 512, 16-bit). It obeys the hardware's size rule: a polygon whose edge spans more than 1023 pixels across or 511 down is **not drawn** (counted in `dropped_size`). | `src/pc/gpu/gpu_soft.h:13`, `:31`; `src/pc/gpu/gpu_soft.c:345` to `:348`, `:670`, `:716` | C |
| The presenter reads the display area out of VRAM (320 wide in this game, 240 lines) into RGB. | `src/pc/gpu/display.c:8` to `:18`, `:24` | C |
| SDL3 shows it as a streaming texture with SDL's logical presentation: scale filter `nearest` or `linear`, fit `4:3` (letterbox), `integer` or `stretch`; the renderer driver can be chosen. | `src/pc/sdl/video.c:146` to `:153`, `:267` to `:273`; `src/pc/game/user_config.c:73`, `:74`, `:81` to `:84` | C |
| Options 1.0 has: `--window`, `--scale N` (first window size, 1..8), `--fullscreen`, and in the launcher the scale, full screen, filter, fit, monitor and renderer. | `docs/pc-port.md:2542`, `:2543`; `src/pc/game/pc_main.c:758`, `:791`; `src/pc/launcher/launcher.cpp:135` | doc + C |
| On Windows the same code runs through SDL's `direct3d11` renderer; the build is MinGW-w64 GCC 13.2 cross-compiled from Linux. | `docs/pc-windows.md:10`, `:88` | doc |
| The game never reads VRAM back: no call to `StoreImage` or `MoveImage` in the C or in the remaining assembly; `LoadImage` (upload) is called from one C file and two assembly files. | Evidence, census | C + asm |

### The game's 3D drawing (what a new renderer receives)

| Claim | Where | Read as |
|---|---|---|
| Vertices are projected by the GTE to **whole-pixel** screen positions; the primitive in memory holds only those 2D integers (and colour, UV). No depth per vertex reaches the GPU. | `src/main/game_8002C794.c:230` (RTPT), `:252` to `:254`, `:259` (the screen words stored into the primitive) | C |
| Depth order is the ordering table: a primitive is linked into the slot of its depth. Map tiles use the **largest** of their corner depths / 8; models and effects depth / 8; the shadow quad the GTE average / 2. Primitives in the same slot are drawn **newest first**: a link prepends the primitive to its slot (`addPrim`: the primitive takes the slot's old link, the slot then points at the primitive) and the walker follows the links from the head. A run chained beforehand and linked in one go (`addPrims`, `catPrim`) keeps its own order from its first packet to its last, and the run as a whole goes in front of everything linked to that slot earlier. | `src/main/game_800203A8.c:845` to `:853`; `src/main/game_8002D004.c:405`; `src/main/game_8002C794.c:261` to `:264`; `include/psyq/libgpu.h:81`, `:82`, `:87`, `:88`, `:99`; `src/pc/gpu/gpu_classic.c:56` to `:78` | C |
| **Near and far rejection is whole-primitive.** The shadow quad is dropped when its centre depth is under `0x30` or beyond the far limit (`scratchpad+6`); effect sprites and model parts are dropped under `0xC0` or beyond 4x the far limit. Nothing is clipped against a near plane. | `src/main/game_8002C794.c:186` to `:193`; `src/main/game_8002D004.c:220`, `:265` | C |
| Map tiles are culled by a reach test on the tile's rotated centre and drawn with one of **three detail levels chosen by that centre's depth** (bands at `0x401`, `0xAF1`, `0x1C21`); tiles nearer than `0x401` are queued and drawn **subdivided** (each quad split 3x3, `Tile_split_quad`) against texture warping. | `src/main/game_800203A8.c:615` to `:645` (`Map_cell_cull`), `:664` to `:713` (`Tile_draw_by_depth`), `:1004` to `:1013` | C |
| A tile face is culled by its winding (NCLIP); a **culled one-sided face ends the whole subdivided list** of that tile. | `src/main/game_800203A8.c:798` to `:806` | C |
| The game runs one pass per `scratchpad[1]` vblanks (30 a second per the controls study). | `src/main/game.c:147` to `:151`; [controls.md](controls.md) item (3) | C + doc |

## Options

Every option below is PC-only (`src/pc/` plus `PC_HOOK()` sites on `mml1-2.0`), so the PS1 build's bytes cannot change
(`make check`). The **1.0-mode guarantee** shared by all of them: the software rasterizer stays and stays the default;
the game cannot observe which renderer drew (it never reads VRAM back), so game state is the same whichever renderer
draws; and the release-chain replay keeps running headless on the software renderer.

### R. The GPU renderer (needed by everything except FSR 1 on today's picture)

- **R1. Vulkan renderer with a scaled VRAM (recommended).** A second sink (`gpu_vk`) decodes the same GP0 words and draws
  each primitive with the GPU into a VRAM image N times larger (N = 1..8, or chosen to fit the display), the way the
  hardware-upscaling PS1 emulators do. Texture pages, palettes and uploads (`LoadImage`, GP0 A0h) go to the same scaled
  image; the display area is read from it at N times 320x240.
  - **What the player sees:** sharp 3D at the display's resolution; 2D (text, menus, sprites) stays pixel art, scaled.
  - **Touches:** new `src/pc/gpu/vk/` (device, VRAM image, pipelines, presenter), `src/pc/sdl/video.c` (a Vulkan window
    path beside today's SDL renderer), options in the game's menu ([README](README.md): options live in the game).
  - **What breaks at N > 1, and the answer:** (a) VRAM reads and copies (GP0 C0h, 80h): the game uses none (census); keep
    a 1x shadow copy for safety. (b) Texture-page tricks (a sprite reading another sprite's pixels, palettes in VRAM):
    textures are sampled from the scaled image at their own unscaled coordinates; the scaled VRAM handles it as long as
    uploads are written at scale. (c) Framebuffer effects (an effect sampling the screen as a texture): **not checked**;
    a capture with `src/pc/gpu/gpucap.c` over a stage would list every textured primitive whose page overlaps the two
    display buffers. (d) Whole-pixel vertices: at N > 1 the edges are sharp but polygons still snap and wobble a full
    PS1 pixel, because the game stores integers. Fixing that is R2.
  - **Size:** 15 to 25 coder-days. **Risk:** semi-transparency modes, the mask bit and dithering need care to look like
    the software renderer; compare frames against `gpu_soft` downscaled, not byte for byte.
- **R2. Precise vertices ("PGXP-style"), on top of R1.** Our GTE (`src/pc/gte/gte.c`) is ours, so a PC hook in it can
  record each projected vertex with sub-pixel x, y and its depth, keyed by the game address the screen word is stored
  to. The renderer looks up each primitive's vertex words in that table; a hit gives precise positions and a **per-vertex
  depth**, a miss falls back to the integers. Game memory and game state are unchanged (the table lives outside
  `ps1ram`).
  - **Gives:** no wobble; the depth that FSR 2/3 and DLSS need; the data a near-plane fix needs (flicker below).
  - **Size:** 5 to 10 coder-days. **Risk:** the table must follow the game's own stores (GTE `SWC2`, and the few places
    that copy or compute screen words by hand, such as `Tile_split_quad` averaging corners): a miss is safe but shows.
- **R3. OpenGL instead of Vulkan.** Simpler to start, but neither FSR 2/3 (no GL backend in AMD's kit) nor DLSS on Linux
  (Vulkan only) would work. Rejected.
- **R4. SDL_GPU instead of Vulkan.** SDL 3.4.16 (our pinned SDL) exposes no `VkDevice`, `VkImage` or command buffer
  (`SDL_GetGPUDeviceProperties` returns names and driver strings only), so AMD's and NVIDIA's libraries cannot be given
  our images. Fine for R1 alone, a dead end for the upscalers. Rejected. (Worth a recheck if SDL adds native handles.)

### U. Upscalers (one option, every version listed, unsupported ones greyed out with the reason)

The option lists: Off, FSR 1, FSR 2.3, FSR 3.1, DLSS (one entry per preset, below). **Quality** is a second setting
(Native/AA, Quality, Balanced, Performance, Ultra performance). A start-up check decides what is grey and why:

| Entry | Grey when | Reason shown |
|---|---|---|
| FSR 1 | never (any GPU, also on today's renderer) | - |
| FSR 2.3, FSR 3.1 | the Vulkan renderer did not start; the build left them out | "needs the Vulkan renderer" / "not in this build" |
| DLSS presets, each one, the deprecated E and F too | no NVIDIA RTX GPU; driver too old or NGX not answering; `libnvidia-ngx-dlss.so` / `nvngx_dlss.dll` not found; the DLSS library in use no longer carries that preset | "needs an NVIDIA RTX graphics card" / "update the NVIDIA driver" / "DLSS library not installed" / "removed from this DLSS library by NVIDIA" |

- **U1. FSR 1 (first, as the user ordered).** A two-pass spatial filter (EASU upscale, RCAS sharpen) over the finished
  picture, header-only HLSL/GLSL (`ffx_fsr1.h`, MIT). On today's 320x240 picture it can run in the presenter (a small
  Vulkan or SDL GPU render-state pass); with R1 it runs on the scaled image. **Honest expectation:** FSR 1 is made for
  1.5x to 2x on an anti-aliased picture; from 320x240 to 1440p the gain over `linear` is small. Its real use is R1 at a
  lower internal scale. **Size:** 3 to 5 coder-days. **1.0 mode:** the option off draws exactly today's path.
- **U2. FSR 2.3 and FSR 3.1 (after R1 and R2).** Both need, per game pass: the colour at render resolution, a depth
  buffer, per-pixel motion vectors, a sub-pixel **jittered** projection, and a reset flag on cuts.
  - Depth: from R2 (per-vertex depth written into a depth buffer as the primitives draw; the game's painter's order is
    kept, depth is only recorded).
  - Jitter: applied in the R2 hook (the projected vertex moves by the jitter before it reaches the renderer); never in
    the game's GTE result, so game state is untouched.
  - Motion vectors: **camera motion** from depth and last pass's camera matrix (GTE rotation and translation, already in
    our GTE state) covers the world; **moving objects** need last pass's position of the same vertex, keyed by (model
    vertex source address, object record): feasible in the R2 hook, the largest piece of work here. Where it misses,
    mark the pixels reactive (the kit's reactive mask) so they ghost less.
  - The game draws one pass per two vblanks: the upscaler runs once per game pass; presenting stays at 60.
  - **Size:** 15 to 25 coder-days for both (the kit gives one API for both versions). **Risk:** 2D layers (text boxes,
    HUD) must be drawn after the upscaler or marked as composition, or they smear.
- **U3. DLSS (same inputs as U2).** NVIDIA's NGX API (`nvsdk_ngx_vk.h`, `libnvsdk_ngx.a` on Linux) with the runtime
  library `libnvidia-ngx-dlss.so.310.9.16` / `nvngx_dlss.dll`. The "version" is a **render preset** of that one
  library. In SDK 310.9.16 (`include/nvsdk_ngx_defs.h:70` to `:88`): presets A to D **removed**; **E, F deprecated**
  (the older CNN models); **J and K** (the DLSS 4 transformer; K the recommended default for DLAA/Quality/Balanced);
  **L and M** (the DLSS 4.5 second-generation transformer: M default for Performance, L for Ultra performance); G, H, I,
  N, O "do not use" (they fall back to the default, so they are not versions the SDK carries). **The list has one entry
  for every preset the pinned header carries, the deprecated ones too** (the user's fixed answer: every carried version
  is listed; one the system cannot run is greyed out with the reason, never hidden): DLSS 4.5 (M), DLSS 4.5 (L),
  DLSS 4 (K), DLSS 4 (J), "DLSS 3 (E, deprecated)" and "DLSS 3 (F, deprecated)". The word "deprecated" is part of
  the two entries' names, with a one-line note that NVIDIA may remove them; they are selectable wherever DLSS is. The
  product names for E and F are ours (NVIDIA's header gives only the letter and "Deprecated"); settle them in U3.
  **Availability is decided by capability, not by age:** the start-up check calls NGX's capability query on the Vulkan
  device (`NVSDK_NGX_VULKAN_Init` then the `SuperSampling.Available` parameter) and greys every DLSS entry with its
  answer and reason (table above). An entry whose preset a later SDK pin removes (as A to D were), or that the DLSS
  library in use no longer honours, stays in the list greyed out with "removed from this DLSS library by NVIDIA" for
  as long as the build's header names it; when a new pin drops the name, the entry goes with it. **Not checked:**
  whether NGX can be asked about one preset (the header shows no such query); if it cannot, the per-preset grey state
  follows the pinned header and the library version, and that is U3's first item.
  **Size:** 4 to 6 coder-days on top of U2. **Risk:** NVIDIA may disable a broken integration remotely (licence
  section 6.2) and updates the DLSS library over the air (6.1).
- **U4. Out of scope (user):** FSR 4, frame generation (FSR 3 FG, DLSS FG), ray reconstruction, Neural Rendering.

### The answers asked for FSR 2.3 and 3.1

| Question | Answer | Source read |
|---|---|---|
| (a) Built from AMD's published source on Linux, or only through AMD's Windows DLLs? | **From source, proven for the build** (Evidence 2): the 19 compute shaders of FSR 3.1.5 and FSR 2.3.4 compile to valid SPIR-V on Linux; the runtime, both upscaler providers and the Vulkan backend compile with g++ 15 and link into one shared library with no undefined symbol. AMD does not support it: it took a shim header for MSVC-only calls, a stand-in for AMD's shader compiler (not in the public kit), the per-library provider list (not in the kit either), and a larger context size because `wchar_t` is 4 bytes on Linux. The 16-bit shader variants need DXC (Microsoft's compiler); glslang cannot build them, so the proof used 32-bit maths only. **Not yet proven:** a dispatch on the GPU (see Evidence 3). | `FidelityFX-SDK` tag `v2.4.0`, commit `7539ae8b`; its `readme.md` (FSR 2.3.4, FSR 3.1.5) |
| (b) Licence against `docs/legal.md` | The kit's `docs/license.md` has two licences: a default **binary-only** licence ("no reverse engineering", redistribution "in binary form only") for files not listed, and **MIT** for the 943 listed files. Every file under `Kits/FidelityFX/upscalers`, `backend`, `api` and `signedbin` is on the MIT list (checked by script, 0 unlisted). MIT fits our MIT project; the notice goes into the release's third-party list (`docs/legal.md:64`, the release audit). Nothing of AMD's is committed: the kit is fetched at build time (pinned tag, checksum) into a cache outside the checkout, as the DLSS SDK is (Licences, below). | `docs/license.md` lines 1 to 15 and 961 to 969 of the kit |
| (c) Can the MinGW Windows build call AMD's API? | Very likely, **not tested**: the kit compiled with GCC on Linux once the MSVC calls were shimmed, and MinGW is GCC with `windows.h`. Building from source avoids AMD's DLLs, which were built with MSVC and export a C API (`ffxCreateContext`...), callable from MinGW too if ever wanted. The loader `.lib` files are MSVC import libraries; not needed when built from source. A MinGW compile is a short follow-up job. | the proof build; `Kits/FidelityFX/signedbin` file list |
| (d) Which graphics API? | **Vulkan** on both systems: the one API that serves FSR 2.3/3.1 (DirectX 12 or Vulkan in AMD's kit) and DLSS on Linux (NGX's Vulkan API; the Linux libraries in NVIDIA's SDK). DirectX 12 would need a second renderer for Linux. GL: no backend in AMD's kit. SDL_GPU: no native handles (R4). | kit `readme.md`; DLSS SDK file list `lib/Linux_x86_64/` |

### Licences (`docs/legal.md`: "Vendor kits ... stay out of the repository; their licences are checked")

- **AMD (FSR 1, 2.3, 3.1, Vulkan backend):** MIT (above). Requirement: keep AMD's copyright and permission notice in the
  release notices. Compatible with our MIT licence and with `docs/legal.md`'s rule that third-party components keep their
  own terms (`docs/legal.md:64`).
- **NVIDIA (DLSS SDK 310.9.16, `LICENSE.txt`, "NVIDIA RTX SDKs LICENSE"):**
  - Redistribution: allowed for "software and materials within the SDK ... as incorporated in object code format into a
    software application" (1.c), and the application "must have material additional functionality" (2.a): shipping
    `libnvidia-ngx-dlss.so` / `nvngx_dlss.dll` beside the game is allowed; shipping the SDK on its own is not (4.b).
  - Terms passed on: we must distribute it "subject to the terms at least as protective as" NVIDIA's (2.c): the DLSS
    files ship under NVIDIA's terms, **not** under our MIT licence; the release notice must say so.
  - Open source: we "may not use the SDK in any manner that would cause it to become subject to an open source software
    license" (4.e). MIT does not do that (it puts no condition on other components), and the SDK is never in our source
    tree, so the project stays compatible. A GPL project could not ship it; that is not us.
  - Attribution: "include the NVIDIA Marks on splash screens, in the about box ... and in credits for game applications"
    (7.1.b). The 2.0 build that carries DLSS needs an NVIDIA/DLSS mark on a start screen and in the credits; marketing
    mentions need NVIDIA's approval (7.1.a).
  - **Approval of every use of a mark (7.2.c, `LICENSE.txt:99` of the pinned release):** the trademark licence covers
    "NVIDIA RTX" and "NVIDIA GeForce RTX" (with GeForce products), follows NVIDIA's guidelines for style, colour and
    typeface, and requires us to "submit a sample of each proposed use of NVIDIA's Marks at least two (2) weeks prior
    to the desired implementation of such use to obtain NVIDIA's prior written approval"; "If NVIDIA does not respond
    within ten (10) business days ... the sample will be deemed unapproved". So the logo screen, the about/credits line
    and any mention on the release page are each a sample to send, and **silence is a no**. Also 7.3.b: no combining
    an NVIDIA mark with other content without written approval. A DLSS build is not released until the written
    approval exists; a build without DLSS (`MML_DLSS` off) carries no NVIDIA mark and needs none. Sending the samples
    is the user's step (the licensee and publisher): question 4.
  - Reverse engineering of the SDK is forbidden (4.a); our decompilation concerns the PS1 game only, never NVIDIA's files.
  - **How the SDK is obtained at build time (the user's fixed answer: fetched and installed outside the repository):**
    the pinned `NVIDIA/DLSS` release (tag `v310.9.16`, checksums verified) is fetched by a `tools/`-side script into a
    directory **outside the checkout**: by default the user's cache, `${XDG_CACHE_HOME:-~/.cache}/mml1/dlss-sdk/v310.9.16`,
    or a prefix the user already installed it to. The build never looks inside the repository for it (not `bin/`, not
    any gitignored folder: ignoring a folder only stops tracking). The build input is explicit: `MML_DLSS_SDK=<that
    directory>` (the headers and `libnvsdk_ngx.a` are read from there), and `MML_DLSS=1` turns the feature on; with
    `MML_DLSS=1` and no valid `MML_DLSS_SDK` the build stops with a message naming the fetch script, never a silent
    fallback. The fetch script refuses a destination inside the checkout. The release package copies the one runtime
    library and NVIDIA's licence from that directory next to the game. Never committed (golden rule 1 and
    `docs/legal.md`); AMD's kit, although MIT, is fetched the same way so no vendor file sits in the tree.

### O. The overlay layer (skip prompt, play timer, load-menu time)

- Drawn by the PC presentation layer **after** any upscaler, at the output resolution, as the last pass before present:
  the hold-to-skip prompt above the play timer, both bottom right (skip answer Q6). Text is rendered at the output's own
  pixel size, so it is sharp at any game scale.
- It never adds primitives to the game's ordering tables or writes game memory, so 1.0 mode (overlay off) draws the same
  pixels as today, and the release replay (headless) is unaffected.
- With today's renderer it is a second SDL texture drawn after the game texture (`src/pc/sdl/video.c:267` onward); with
  R1 a last Vulkan pass. Both need the same small text drawing module. **Size:** 2 to 3 coder-days.

### F. Flicker (both kinds are the original's behaviour; 2.0 work)

**Settled by capture 2026-12-21: [flicker.md](flicker.md).** In both named scenes the cause is a fourth one, not listed here (polygons torn by
the drawing offset; fix F4). The hypotheses below are kept as they were written.

**Proven in the code:**

1. **Whole-primitive near rejection.** A primitive whose depth is under a threshold is dropped whole (`0x30` for the
   shadow, `0xC0` for model parts and effects), and nothing is clipped against a near plane
   (`src/main/game_8002C794.c:192`, `src/main/game_8002D004.c:220`, `:265`). Map tiles have no near test at all: a
   vertex at or behind the camera gives the GTE a saturated screen position, and then either the winding test flips
   (the face, and in the subdivided path the **rest of that tile's faces**, is dropped: `src/main/game_800203A8.c:798`
   to `:806`) or the polygon spans more than 1023x511 pixels and the GPU **refuses to draw it**
   (`src/pc/gpu/gpu_soft.c:345` to `:348`). As the camera moves along a wall these switch on and off from pass to pass.
2. **Shared depth slots.** Map tiles are sorted by their **largest** corner depth / 8, other objects by depth / 8 or
   average / 2 (`src/main/game_800203A8.c:853`, `src/main/game_8002D004.c:405`, `src/main/game_8002C794.c:263`).
   Primitives in one slot draw **newest first** (reverse insertion order: the link prepends, the walker starts at the
   head; a pre-chained run keeps its own order and goes in front as a whole: `include/psyq/libgpu.h:81`, `:99`;
   `src/pc/gpu/gpu_classic.c:56` onward), so within a slot the object the game links **last** is drawn first and is
   painted over by the ones linked before it. Two surfaces close in depth can swap order from one pass to the next
   when a small camera move changes which one sorts deeper, or which slot one of them falls into.
3. **Detail levels by distance.** A tile switches model at fixed depths of its centre (`src/main/game_800203A8.c:689`
   to `:704`); at a band edge a small camera movement swaps the model back and forth.

**Hypotheses (not proven):** (b), flicker when the camera moves into certain places, is most likely cause 1 (the camera
pushed against walls by the collision code; tiles near the camera vanish or come back), possibly 3. (a), flicker in
cutscenes, is most likely cause 2 (close-ups with characters, shadows and sprites in the same depth range) or cause 1
when a scene's camera passes close to scenery. **Double-buffer timing is unlikely but unproven,
not ruled out:** the walker draws a finished table of the previous pass (`src/main/game.c:162` to `:175`), which speaks
against a half-built table being shown; and the same flicker in the emulator speaks against a fault of our PC timing
only, not against a timing fault of the original game that the emulator reproduces. Neither fact shows that the right
buffer is displayed and the right one drawn at the flickering frames. **The capture that would settle it:** at a known
flicker spot, log per presented frame the display area and draw area the game set (`PutDispEnv`/`PutDrawEnv`: GP1
05h, GP0 E3h to E5h), which ordering table was walked and whether its build had finished, and the vblank count, and
save both buffers of the frame before, at and after each flicker. Timing is the cause if a flickering frame displays
the buffer being drawn, or the same buffer twice, or a table from the wrong pass; it is excluded if the displayed
buffer is always the one completed in the pass before and the bad pixels are already in that completed buffer.
**Not checked:**
a primitive-buffer limit that would skip objects in busy scenes (none found in the C; about 230 functions are still
assembly).

**How to prove it cheaply:** with the existing PC build, add a capture over a few seconds at a known flicker spot
(`src/pc/gpu/gpucap.c`, frame dumps) and count, per frame, `dropped_size` and the primitives whose vertices sit at the
saturated screen edge; for cause 2 diff the ordering-table order between two flickering frames (as walked: newest first within a slot); the
same capture carries the buffer log for the timing alternative above. A Redux run was not
needed for this study.

**Fixes (options, all on the GPU renderer, with R2):**

- **F1. Near-plane clipping in the renderer.** A `PC_HOOK()` at each rejection site and in the tile path records the
  rejected or saturated polygon's original vertices (from R2's table) into a PC-side list, not into game memory; the
  renderer clips them against a near plane and draws them. Game state unchanged; option off = today's picture.
  **Size:** 8 to 12 coder-days. **Risk:** surfaces the original never showed (the inside of a wall) may appear; test per
  stage.
- **F2. Depth-tested drawing of opaque 3D** using R2's per-vertex depth, painter's order kept for semi-transparent and
  2D primitives. Ends sort-order swaps. **Size:** 5 to 8 coder-days. **Risk:** effects that rely on the order (decals,
  shadows drawn on the floor at the same depth) need a small depth bias; look at every stage.
- **F3. Hysteresis on the detail-level choice:** changes game code and game state (which model is drawn decides the
  primitive buffer's contents); possible only behind a hook that leaves the original choice in 1.0 mode. Lowest value;
  not recommended unless captures show cause 3.
- **Tests:** a capture at each known flicker spot (the user names a few), the same replay with the option on and off:
  the frames with the option off must equal today's frames byte for byte, the state with it on must equal the release
  chain (the renderer draws, it does not change the game).

## Recommendation

Build in this order: **O** (the overlay layer, needed by two other studies) and **U1 FSR 1** on today's presenter;
then **R1** (Vulkan renderer, scaled VRAM) with **R2** (precise vertices and depth); then **F2/F1** (the flicker fixes,
which need R2's data); then **U2** (FSR 2.3 and 3.1 in one go, one kit) and **U3** (DLSS presets), which share all
their inputs. Vulkan on both systems, one code path, build switches only for DLSS and the kit. Rough total 55 to 90
coder-days. Why: every wanted upscaler runs on Vulkan on both systems, the expensive inputs (depth, motion vectors,
jitter) are the same for FSR 2/3 and DLSS, and native resolution (R1) gives most of the visible gain before any
upscaler. What would change it: if the user only wants sharper 3D and accepts FSR 1 alone, R2's motion vectors and U2/U3
drop out (about 40 coder-days less); if the GPU run of FSR 3.1 on Linux fails in a way the kit cannot fix, U2 would
fall back to FSR 2.3 only or to DLSS only on Linux.

**Release dependency of U3 (DLSS):** the logo screen and the credits line are not the whole obligation. Before a DLSS
build is released, a sample of each proposed use of NVIDIA's marks goes to NVIDIA at least two weeks before it is
implemented, and the release waits for NVIDIA's written approval; no answer within ten business days counts as not
approved (licence 7.2.c, above). Plan it as its own step at the start of U3, not at the end: design the screen and the
credits line as mock-ups, the user sends them, U3's code can go on meanwhile, and the DLSS switch stays off in release
builds until the approval is in hand. Without approval 2.0 ships with FSR only; nothing else in the plan depends on it.

## Open questions for the user

1. **FSR 3.1 GPU run:** still open. It needs a session allowed to build and run code made from AMD's downloaded
   source (or you): rebuild the Linux library by the steps of Evidence 2 and upscale four frames on your RTX 5080
   (Evidence 3). The proof's throwaway files were deleted (Evidence); the steps to redo them are recorded there.
   *Recommendation:* do it as the first job of U2, before U2 is planned in detail.
2. **2D at native resolution:** text, menus and sprites are pixel art; keep them pixel-sharp scaled (recommended), or
   smooth them with the 3D? *Recommendation:* keep them as pixel art; it is the original look.
3. **Flicker fixes as options:** F1 and F2 change what the player sees compared with the original (F1 can show surfaces
   the original never drew). One option "Fix flicker" (both), or two? *Recommendation:* one option, off in 1.0 mode,
   on by default with the GPU renderer.
4. **DLSS attribution and NVIDIA's approval (an action for you):** NVIDIA requires its marks on a splash screen and in
   the credits of a build that carries DLSS (7.1.b), and its written approval of each use beforehand: a sample sent at
   least two weeks before implementation, and no answer in ten business days means not approved (7.2.c). Add a short
   start-up logo screen only when DLSS is in the build, and a line in the credits? *Recommendation:* yes, only in DLSS
   builds; and since you are the licensee and publisher, you send NVIDIA the mock-ups of the screen and the credits
   line (a session prepares them) at the start of U3. Until the written approval arrives the DLSS switch stays off in
   release builds. Are you willing to make that request, under your name or the project's?
5. **Smoother motion (controls study, item 3):** drawing between game passes (interpolating positions to 60 a second)
   is a renderer feature but not on the user's list, and it is close to frame generation, which is out. *Recommendation:*
   leave it out of 2.0; reconsider after R2 exists.

## Evidence

All work outside the repository, in `~/.cache/mml-tmp/design2gpu1` (deleted at the end). Nothing fetched was committed.
Our own throwaway files of the proof (the generator, the shims, the provider list, the test program and a `build.sh`;
237 lines in all, no AMD or NVIDIA file) were first kept in `~/.cache/mml-tmp/design2gpu1-proof/` and then **deleted**
(orchestrator ruling of 2026-12-02 on review finding 6; nothing of them is in git). Items 2 and 3 below record the
method, versions and commands needed to write them again; redoing it is about half a day.

1. **Code reading:** `rg`/`grep` and `sed` over `src/main`, `src/pc`, `docs`; the census "no `StoreImage`/`MoveImage`":
   `grep -rlw` over `src/main src/ovl` (0 files each) and `grep -rl "jal\s\+MoveImage"` over the local `asm/us` (0
   files; `LoadImage` 1 C file, 2 assembly files). SDL: `bin/.local/include/SDL3/SDL_gpu.h` (SDL 3.4.16) has no native
   handle property; `SDL_GetGPUDeviceProperties` documents name and driver strings only.
2. **FSR 3.1 on Linux, build:** host Ubuntu 26.04, g++ 15, glslang 16.2.0 (`glslangValidator` 11:16.2.0), spirv-val
   from the distribution, Vulkan headers 1.4.341, NVIDIA RTX 5080 driver 595.99.02 (`libnvidia-ngx.so.595.99.02`
   present).
   - `git clone --depth 1 https://github.com/GPUOpen-LibrariesAndSDKs/FidelityFX-SDK.git` -> `7539ae8b`, "AMD FSR SDK
     2.4.0" (2026-10-28); FSR 2.3.4, FSR 3.1.5. Licence map: a script matched every file of `upscalers`, `backend`,
     `api`, `signedbin` against `docs/license.md`'s MIT list: 72, 7, 34, 10 files, **0 unlisted**.
   - Shaders: `glslangValidator -D -V -S comp -e CS --target-env vulkan1.2 -DFFX_GPU=1 -DFFX_HLSL=1 -DFFX_HLSL_SM=60
     -DFFX_HALF=0 -D<prefix>_OPTION_*=... -I.../api/internal/gpu -I.../upscalers/fsr3/include/gpu` on each pass, then
     `spirv-val --target-env vulkan1.2`: **10 FSR 3.1 passes and 9 FSR 2.3 passes valid** (3.5 to 125 KB each).
     `FFX_HLSL_SM=62` fails (`float32_t` types) and `FFX_HALF=1` fails in glslang: those variants need DXC.
   - The kit has no build files for its runtime and no shader compiler: the permutation headers
     (`*_permutations.h`, 72 of them) were written by a throwaway Python script that compiles one permutation per pass
     with glslang (bindings shifted: textures 0, storage images 100, constant buffers 200, samplers 320, which is the
     sampler offset `ffx_vk.cpp` uses) and reflects names and bindings from the SPIR-V.
   - C++: `g++ -std=c++20 -O1 -c -fPIC -D__declspec(x)= -DFFX_BACKEND_VK -include linux_shim.h ...` on the 11 runtime,
     provider and backend files plus the two shader-blob files: **all compile**. Changes needed: a shim header
     (`FFX_UNUSED`, `UNREFERENCED_PARAMETER`, `strncpy_s`, `wcscpy_s`, `strcpy_s`, `swprintf_s`, `_countof`, `_TRUNCATE`,
     the `ui64` literal, `<codecvt>`); a stub for `ffxProviderExternal` (the driver-side provider slot the kit uses but
     never defines; always empty); `FFX_SDK_DEFAULT_CONTEXT_SIZE` raised from 128 KiB to 256 KiB (`wchar_t` names make
     the private contexts larger on Linux: the kit's static size checks failed); a 10-line provider list (FSR 3.1 and
     FSR 2.3) for the two non-inline `GetProvider` functions; miniz 3.0.2 from source for the backend's blob
     decompression. Where the two source changes go: the stub is included in `api/internal/ffx_provider.h` just before
     `struct InternalContextHeader`; the size is the one `#define` in `api/internal/ffx_internal_types.h`. Include
     paths of the compile: `api/include`, `api/internal`, `backend/vk`, `upscalers/include`, `upscalers/fsr3/include`,
     `upscalers/fsr3/internal`, the generated headers and miniz; every `.cpp` under `api`, `backend/vk` and
     `upscalers`; miniz's `miniz.c`, `miniz_tdef.c`, `miniz_tinfl.c` with gcc; two one-line stand-in headers the kit
     expects from its own build (`git_hash_branch.h`, `miniz_export.h`).
   - Link: `g++ -shared -Wl,--no-undefined -o libffx_fsr_vk_linux.so *.o -lvulkan` -> 1.5 MB, exports
     `ffxCreateContext`, `ffxDispatch`, `ffxQuery`, `ffxDestroyContext`; **no undefined symbol**.
3. **FSR 3.1 on Linux, GPU run: not done.** A 90-line headless Vulkan test (`run_fsr.cpp`: one 320x240 -> 640x480
   upscale, four frames, read back, check the mean colour equals the input) was written; building and running it was
   refused by this session's permission check (it runs code built from downloaded sources), and a Linux DXC download
   was refused too. To finish it: redo item 2 in a scratch folder outside the repository, write the test again and link
   it (`g++ -std=c++20 -O1 '-D__declspec(x)=' -I<kit>/api/include -I<kit>/upscalers/include run_fsr.cpp -L<obj>
   -lffx_fsr_vk_linux -lvulkan`), then run it. A pass prints `ffxCreateContext(upscale) = 0`, `ffxDispatch frame 0 = 0` and a mean colour near
   `0.5 0.25 0.75 1`.
4. **DLSS SDK:** GitHub `NVIDIA/DLSS`, latest release `v310.9.16` (2026-10-16): `LICENSE.txt` read in full for sections
   1, 2, 4, 6 and 7 (quoted above); `include/nvsdk_ngx_defs.h:70` to `:88` (presets); file list: Linux x86-64
   `libnvsdk_ngx.a` and `libnvidia-ngx-dlss.so.310.9.16`, Windows `nvngx_dlss.dll` and MSVC `.lib` files. Preset to
   product names (M and L = DLSS 4.5, K = DLSS 4): NVIDIA's DLSS 4.5 announcement
   (https://www.nvidia.com/en-us/geforce/news/dlss-4-5-dynamic-multi-frame-gen-6x-2nd-gen-transformer-super-res/) and
   reviews (https://www.notebookcheck.net/DLSS-4-5-image-quality-and-performance-analysis-2nd-gen-Transformer-brings-improved-visual-fidelity-with-hidden-performance-penalty.1194908.0.html).
   **Open for U3:** the MinGW Windows build and NVIDIA's MSVC static `nvsdk_ngx_s.lib`: linking an MSVC static library
   with MinGW is not reliable; load NGX dynamically or build that one module with clang-cl. Not tested.
5. **Not run:** no Redux run (not needed), no farm or MJS job (nothing heavy), no PS1 or PC build (no source touched).
