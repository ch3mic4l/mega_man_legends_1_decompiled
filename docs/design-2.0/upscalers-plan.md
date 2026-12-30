# 2.0 upscalers: FSR 3.1 and FSR 2.3 from source (plan)

Follows the renderer study ([renderer.md](renderer.md), U2 and "The answers asked for FSR 2.3 and 3.1") and the renderer
plan ([renderer-plan.md](renderer-plan.md), "What R1 must keep open"). The study proved that AMD's kit **builds** on
Linux; it had not run one frame. This note records the build as it now stands in the tree, the first frames it
upscaled, what each version needs from our renderer every frame, and the work that is left (U2) in tasks of at most a
day. Task `m7-fsrkit20a`, 2026-12-21. Nothing here is used by the game yet.

## What is proven, and what is not

| Question | State | Evidence |
|---|---|---|
| Both versions build from AMD's published source on Linux (g++) | **Proven** | `make pc-fsr-sdk` in an MJS job, "Measured" below |
| Both build with the project's MinGW for Windows | **Proven for compile and link** (a static `fsrtest.exe`) | `make pc-fsr-sdk FSR_TARGET=windows`, same job |
| Both upscale frames through Vulkan on Linux | **Proven on Mesa's CPU driver** (lavapipe): 4 checks per version | `make pc-fsr-test FSR_SWDRIVER=1`, same job |
| The same on a real graphics card | **Proven on RTX 5080** (2026-12-23, 320x240 to 640x480 colour comparison: "U2-3. Display colours" below); `make pc-fsr-gpu` at 960x720 still open | `rtx-16.log`, `rtx-32.log` |
| A run on Windows | **Not run** (`MJS GAP (Windows)`): the test program is built; running it needs a Windows machine with a Vulkan driver | - |
| The 16-bit-float and wave-64 shader variants | **Not built**: they need Microsoft's shader compiler (DXC); the plain 32-bit variants stand in for them | "Build ground", item 3 |

## Build ground

`tools/pc/fsr_sdk.py` (targets `make pc-fsr-sdk`, `make pc-fsr-test`, `make pc-fsr-gpu`; `docs/commands/pc.md`). It
builds on the Vulkan build ground (`make pc-vk-sdk`: the pinned Vulkan headers and the glslang source).

1. **Pins.** `tools/tools.lock`, group `fsr`: `fidelityfx-sdk` (AMD FidelityFX SDK v2.4.0 by commit id
   `7539ae8b6568ad29ed78a753404351daf3b5cca7`, a 254 MB archive) and `miniz-src` (miniz 3.0.2, which the kit's Vulkan
   backend uses to unpack its shader blobs). Both by sha256. `tools/fetch.py` ignores the group.
2. **Folder.** `$MML_FSR_SDK` or `~/.cache/mml1/fsr-sdk/<key>`, never inside the checkout (refused). A build's
   **identity** is the two pins, the two Vulkan pins, the script, every file of `tools/pc/fsr/` and the script's
   settings (the three edits, the kit parts kept, the shader compiler's options and command line, both targets' compile
   flags); `<key>` is a checksum over it, so a new pin or a changed shim builds in a new folder. One function computes
   it (`identity`), one compares it (`same_identity`). Each step's record (`fetched.json`, `compiler.json`,
   `shaders.json`, `built-<target>.json`) holds the whole identity and the checksum of every file the step answers for
   (the licence and edited files; the shader compiler; everything generated; the library and the test program). A step
   whose result could be reused (`fetch --keep`, the shader compiler, the shaders, a second target) and `check` take a
   record only when it is whole, of this identity and its files still have those checksums (`record_faults`): `{}`,
   another program's object, a missing field, another identity or a changed file is an incomplete folder, and under a
   fixed `$MML_FSR_SDK` a changed script, shim, edit, pin or setting redoes every step (m7-fsrkit20afix1). Of the kit only `Kits/FidelityFX/api`, `backend/vk` and `upscalers` are unpacked
   (frame generation, the DirectX backends, the samples and AMD's signed DLLs are not), plus one header the FSR 3
   upscaler's resource list includes by a relative path:
   `framegeneration/fsr3/include/gpu/frameinterpolation/ffx_frameinterpolation_resources.h` (a list of identifiers, on
   the MIT list; named exactly in the script as `KIT_FILES`; no frame generation code is built). `fetch --keep` (what
   `make pc-fsr-sdk` runs) leaves a folder that already holds the fetch of this identity alone, so the second target
   reuses the shaders and the first target's library stays.
3. **Shaders.** The kit ships HLSL and expects AMD's own shader tool, which is not in the public kit. Ours: glslang
   built with its HLSL front end compiles each pass for every value of its permutation key (`-D FFX_HLSL_SM=60`,
   `FFX_HALF=0`; register shifts texture 0, UAV 100, constant buffer 200, sampler 320, the last fixed by the kit's
   backend); a small SPIR-V reader in the script takes the resource names and bindings out of each module (only the
   resources the entry point's code reaches, as AMD's tool lists them: FSR 3.1's reactive-mask pass declares an image
   it never uses, whose name the kit's table lacks) and writes
   the `*_permutations.h` tables the kit's C++ includes. Equal modules are stored once. glslang cannot build the
   16-bit-float (`FFX_HALF=1`) and wave-64 variants (they need shader model 6.2 through DXC), so those four table
   names per pass are aliases of the plain one: the same picture, possibly slower on a GPU that would profit.
4. **Ours in the tree** (`tools/pc/fsr/`, nothing of AMD's): `mml_ffx_shim.h` (force-included: the MSVC-only literal
   suffix `ui64`, the `_s` C functions, `_countof`, `<math.h>`, `<codecvt>`, `<locale>` and the kit's
   `FFX_UNUSED` for files that use them without their header when built with g++ 13),
   `mml_ffx_provider_external.h` (a stand-in for the driver-side
   provider class the public source names but does not define; always "no provider"), `mml_ffx_providers.cpp` (the
   provider list: FSR 3.1 and FSR 2.3; the kit's own list lives in a file it does not publish) and `fsrtest.cpp`.
5. **Three edits of the kit's files, made at fetch, each refused unless its anchor text is there exactly once:**
   `api/internal/ffx_provider.h` gains the include of our stand-in; `api/internal/ffx_internal_types.h` has
   `FFX_SDK_DEFAULT_CONTEXT_SIZE` raised from 128 KiB to 256 KiB (the kit's contexts hold `wchar_t` names, 4 bytes each
   on Linux against 2 on Windows; with the original size context creation overruns its buffer);
   `backend/vk/ffx_vk.cpp`'s `findMemoryTypeIndex` gains a fallback: for its own textures the kit accepts only a memory
   type the host cannot see, a device whose every type is host-visible (Mesa's CPU driver: one type) has none and
   `ffxCreateContext` fails with return code 3; our lines then take the first device-local type. A device with a
   hidden type (every discrete GPU) never reaches them.
6. **Result.** One static library per target, `lib/<target>/libmml_ffx_fsr_vk.a` (the kit's API, both providers, the
   Vulkan backend, miniz, the SPIR-V blobs), and the test program. Linux: g++, `-std=c++20`. Windows: the project's
   MinGW (`bin/mingw-w64`), linked `-static`, against an import library for `vulkan-1.dll` made on the spot from the
   list of Vulkan functions the objects call (no file of a Vulkan SDK or of Windows is needed).
7. **Linking the Vulkan loader.** The kit's backend calls the instance-level Vulkan functions directly (device-level
   ones go through `vkGetDeviceProcAddr`). Our renderer opens the loader at run time and links none
   (`renderer-plan.md`, "Build ground"). With `MML_VK=1 MML_FSR=1`, `tools/pc/fsr_link.py` compares the kit calls
   with the compiled wrappers and gives those calls and the kit’s miniz private names in a build-local copy.
   `ffx_loader.c` resolves the whole table through the renderer on open and disables it before teardown.
   An incomplete table returns `VK_ERROR_INITIALIZATION_FAILED`, NULL for a procedure address, or no action
   for void functions (`ffx_loader_error()` reports the error). Only `make pc-fsr-link-test FSR_SWDRIVER=1`
   creates contexts through this bridge. The game links both providers without invoking either.

## Measured

One MJS job at revision `3824cccdc8` (MJS `261221-233501-04ccad`, 8 CPUs, a job image without any graphics driver;
176 s for everything below from an empty cache folder, the unit tests of the script included).

**Build.** 110 kit files kept, all on the kit's MIT list of 943. Shaders: 18 passes, 1,152 compiles, 95 distinct
SPIR-V modules, 4,427,128 bytes. The generated tables and blobs take 36 MB of disk, the kept source 2.3 MB.

| Target | Compiler | `libmml_ffx_fsr_vk.a` | Test program |
|---|---|---|---|
| Linux | g++ 13.3.0 | 4,980,508 bytes (19 objects) | `fsrtest` 4,905,704 bytes |
| Windows | the project's MinGW, g++ 13 (posix threads) | 4,845,572 bytes (19 objects) | `fsrtest.exe` 5,732,478 bytes, static |

About 5 MB would be added to the game by the two versions together (most of it the SPIR-V).

**Frames.** `make pc-fsr-test FSR_SWDRIVER=1`: Mesa 25.2.8's CPU driver (llvmpipe, LLVM 20.1.2, Vulkan 1.4.318), 4
frames, 320x240 to 640x480, reference: the same view drawn natively at 640x480 with 16 samples per pixel. PSNR in dB
of the last frame; "bilinear" is the 320x240 picture enlarged bilinearly. The kit at the pinned commit names its
versions **3.1.6** and **2.3.4** (the study expected 3.1.5; the name is the kit's own, read at run time).

| Run | FSR 3.1.6 | FSR 2.3.4 | Bilinear | Check |
|---|---|---|---|---|
| `moving` (camera moves, true motion vectors) | 20.44 | 19.71 | 19.06 | both beat bilinear: ok |
| `static` (camera stands) | 20.06 | 19.95 | 18.91 | both beat bilinear: ok |
| `cut` (other view in the last frame, reset flag set) | 19.40 | 18.24 | 19.42 | beats `cut-noreset`: ok |
| `cut-noreset` (the same cut, no flag) | 13.91 | 16.62 | 19.42 | - |
| `wrongmv` (motion vectors negated: negative control) | 15.57 | 17.59 | 19.06 | worse than `moving`: ok |

`fsrtest: PASS (2 versions, 4 checks each)`. What the figures say and do not say:
- With four frames of history the gain over bilinear is small (3.1: +1.4 dB moving, 2.3: +0.7 dB); the kit gathers
  detail over its jitter sequence (32 phases at 2x). `make pc-fsr-gpu` runs 16 frames.
- The frame after a cut has one frame of samples: both versions are then at or below bilinear (3.1: 19.40 against
  19.42; 2.3: 18.24). That is the kit's behaviour, not a fault of the reset; without the flag the picture is far worse
  (the old view bleeds in). The check asked of a cut is therefore "better with the flag than without", not "better than
  bilinear".
- The controls move the score by 2 to 6 dB, so a wrong sign of motion vectors or a missed cut in our renderer will
  show in the same test.

**Times and memory (CPU driver: no measure of a graphics card).**

| | FSR 3.1.6 | FSR 2.3.4 |
|---|---|---|
| Context creation (pipelines of all passes) | 565 to 826 ms | 217 to 301 ms |
| First frame of the first run (the driver compiles the shaders) | 2,210 ms | 1,128 ms |
| Later frames, 320x240 to 640x480 | 35 to 60 ms | 34 to 57 ms |
| GPU memory the kit reports for its own images | 8.1 MiB | 13.1 MiB |

The memory figures are for a 640x480 output and grow with the output's area.

## What each version needs from our renderer, every frame

Both versions are driven through the kit's one API (`ffxCreateContext`, `ffxDispatch`, `ffxQuery`,
`ffxDestroyContext`; the version is chosen at context creation with an `ffxOverrideVersion` descriptor holding an id
from `ffxQueryDescGetVersions`). Their inputs are the same; FSR 2.3 differs inside (other passes, other internal
images). "As the test gives it" is what `fsrtest` proved working.

| Input | What the kit wants | As the test gives it | From our renderer |
|---|---|---|---|
| Colour | The shaders assume linear RGB. Both pinned versions ignore `FFX_UPSCALE_ENABLE_NON_LINEAR_COLORSPACE` at creation and `FFX_UPSCALE_FLAG_NON_LINEAR_COLOR_SRGB` at dispatch. | `R8G8B8A8_UNORM`, no flags | Use the presenter's display codes at render size before the 2D layer (U2-3 below). |
| Depth | one channel at render size; default 0 = near, 1 = far, finite far plane (flags exist for inverted and infinite) | `R32_SFLOAT`, 0 near to 1 far, near 0.1, far 100 | **P4** (the depth attachment written from the R2 record). The PS1 has no near and far plane: U2-2 fixes a mapping from the GTE's `SZ` (16-bit) to 0..1 and the two numbers passed as `cameraNear` and `cameraFar` |
| Motion vectors | two channels at render size (or display size with a flag): where the surface was in the previous frame **minus** where it is now, multiplied by `motionVectorScale` to give pixels of the render size; without jitter unless `..._JITTER_CANCELLATION` is set | `R32G32_SFLOAT`, in pixels, scale (1, 1), no jitter | **P6** (the velocity attachment: the same R2 vertex key in two frames). `R16G16_SFLOAT` is enough. Primitives without a record: zero |
| Jitter | a sub-pixel offset of the projection per frame, in pixels, from `ffxQuery` (a Halton(2, 3) sequence, `8 x (display width / render width)^2` phases: 32 at 2x, 18 at 1.5x); the same numbers go into `jitterOffset` | the picture is moved by (jx, jy): the pixel centre samples the unjittered position (x + 0.5 - jx, y + 0.5 - jy), y down | plan item 5: an offset pair in the push constants, 3D primitives only, never in the game's GTE result. The sign convention above is the one that scored; a wrong sign blurs, which the test's scores would show |
| Reset | `reset = true` on the first frame and on every cut: history is dropped | first frame, and the cut of the `cut` run | U2-4: a camera cut, a scene change, a movie, a menu page, a fade from black. First source: a jump of the camera position beyond a threshold; second: the game's scene state |
| Sizes | `renderSize` and `upscaleSize` per dispatch, both at most the maxima given at creation | 320x240 to 640x480 | render size = PS1 size x scale N; output = the window's 3D rectangle. A new maximum means a new context |
| Camera numbers | `cameraNear`, `cameraFar`, `cameraFovAngleVertical` (radians), `viewSpaceToMetersFactor` | 0.1, 100, 60 degrees, 1 | from the GTE's projection distance `H` and the screen height: `fov = 2 atan(120 / H)` for 240 lines (U2-2) |
| Frame time | `frameTimeDelta` in milliseconds | 33.3 | the game pass: 33.3 (NTSC, one pass per two vblanks) |
| Exposure | `preExposure` = 1; a 1x1 exposure image is optional (or the auto-exposure flag) | 1, none | 1, none: the picture is not HDR |
| Reactive mask, transparency mask | optional `R8_UNORM` images at render size: where the picture changes without motion vectors (semi-transparent primitives, texture animation) | none | **U2-6, built** ("The mask" below): both images, of the picture just drawn, at render size, from `gpu_vk_reactive` |
| Output | an image at display size the kit writes as a storage image | `R8G8B8A8_UNORM`, storage usage | the presenter's upscaled 3D image; the 2D layer is drawn over it afterwards (plan item 2) |
| Image states | each resource is handed over with the layout it is in (`COMPUTE_READ` = shader-read-only, `UNORDERED_ACCESS` = general); the kit returns it in that layout | inputs shader-read-only, output general | as the test |
| Command buffer | the kit records its compute passes into our command buffer (`commandList`); nothing is submitted by the kit | one command buffer, submitted and waited for by the test | between the 3D pass and the 2D pass of the frame |

Per device the kit needs Vulkan with compute shaders, storage-image support for the formats its internal images use
(`R16G16B16A16_SFLOAT`, `R16G16_SFLOAT`, `R16_SFLOAT`, `R16_SNORM`, `R8_UNORM`, `R8G8_UNORM`, `R32_UINT`,
`R11G11B10_UFLOAT`, `R32G32B32A32_SFLOAT`), and no extension: the backend looks for a handful (subgroup size control,
16-bit floats, dedicated allocation) and uses what it finds.

## Which plan rows give it

| Need | Plan row | State |
|---|---|---|
| Precise positions and depth per vertex | P3 | **built** (`m7-steady20a`, [steady-models.md](steady-models.md)) |
| Depth image | **P4** (`src/pc/gpu/vk/depth.c`) | planned |
| Motion-vector image | **P6** (`src/pc/gpu/vk/velocity.c`; needs P4 and V10, the frame list) | there, behind the developer switch `MML_VK_VELOCITY=1` (`motion-vectors.md`: convention, classes, cost, the share of pixels with a vector); U2 changes the one line that asks for it |
| 3D picture separate from the 2D layer | V9 (2D / 3D classification) and U2-7 (world / ink split) | **built for the final screen run** (V9 classification in `m7-vkscale20a`/`m7-scaleplay20a`, [renderer-scale.md](renderer-scale.md); U2-7 `layers.world`/`layers.ink` split via `gpu_vk_layers_at` in `m7-text2d20a`/`m7-text2d20afix1`, `src/pc/gpu/vk/gpu_vk.c:2107-2161`, `src/pc/gpu/vk/present.c:834-836,1050-1056`, see `U2-7 in the Vulkan presenter` below; falls back to the finished picture on unsafe writes or transfers, and 60 FPS replay join at `gpu_vk_layers_at` is still open) |
| An output image that is not VRAM | V7 (the presenter) | **built** (`m7-vkpresent20a`, `src/pc/gpu/vk/present.c`) |
| Device, queue and images handed to the kit | `VkDev` (plan item 7) | there |
| Jitter, reset, camera numbers, the option | U2 (below) | this plan |

P4 and P6 are the gate, as the renderer plan says: without a depth and a motion-vector image there is nothing to
dispatch.

## The option, and when a version is greyed out

One option lists the versions (`docs/design-2.0/README.md`, "Upscalers"); a second sets the quality level (the
ratio between render size and output: 1.5x, 1.7x, 2x, 3x in the kit's terms). A version the system cannot run is shown
greyed with its reason, never hidden. The reasons, each decided once at start and again when the renderer changes:

| Reason shown | How it is found |
|---|---|
| "Needs the GPU renderer" | the renderer option is not Vulkan |
| "Not in this build" | the game was built without the kit (the library is opt-in, as `MML_VK` is) |
| "Not supported by this graphics card" | a probe: `ffxQueryDescGetVersions` lists the version **and** a small context of that version (64x64 to 128x128) is created and destroyed without error on the game's device. This catches a missing image format or compute support without our own list of requirements going stale |
| "Needs depth and motion data" | P4 or P6 is switched off (a debug state; never in a release) |
| "Works at 30 FPS" | Frame rate is 60 ("Live" below) |
| "Stopped on this graphics card" | it failed while playing; another Resolution, Quality or window size tries again |

The versions' names come from the kit's own list at run time (the names it returns start with `3.1.` and `2.3.`), so
the menu shows what was really built. The option's text names the technique and its version only.

## Licence findings

- The kit's `docs/license.md` is two licences in one file: a default licence (binary form only, no reverse
  engineering) and the MIT licence for the files it lists one by one. Every file under `Kits/FidelityFX/api`,
  `backend/vk` and `upscalers` is on the MIT list, and so is the one header kept from `framegeneration` ("Build
  ground", item 2). `fsr_sdk.py fetch` checks this on every fetch against the list in
  the fetched kit itself and keeps nothing when one file is not listed; it also refuses a licence text after the list
  that is not the MIT text. So a later kit that moves a file off the list cannot slip in with a new pin.
- Nothing of AMD's is in git or in an ignored folder of the tree. Ours are the shims, the provider list, the script
  and the test program. The three edits are made to the fetched copy outside the checkout.
- miniz is MIT.
- For a release that links the library: the MIT text (saved as `licenses/FidelityFX-SDK/MIT.txt`, with the kit's
  whole `license.md` beside it) and miniz's `LICENSE` go into the third-party list (`docs/legal.md`, "Third-party
  tools"; `tools/pc/notices.py` uses the linked API and miniz archive members). The SPIR-V blobs are compiled from MIT files.
- AMD's signed DLLs (`signedbin`) are not used and not fetched into the build.
- "FSR" and "FidelityFX" are AMD's names. A menu entry naming the technique is descriptive use; the release's
  notices carry the licence text. No AMD logo or artwork is used.

## The run on a real card

Not run in this task. On a machine with a GPU and a working Vulkan driver (the loader `libvulkan.so.1` and the
vendor's driver; no SDK), in a checkout of this branch:

    make pc-vk-sdk && make pc-fsr-sdk && make pc-fsr-gpu

`make pc-fsr-gpu` runs `fsrtest --device gpu --frames 16 --size 960x720`: it takes the first discrete or integrated
GPU (exit 2, with the device list, when Vulkan offers only a CPU driver or nothing), prints the device, and per
version and run the PSNR against the native picture, the bilinear score, the time to create the context, and the
times of the first and of the later frames (submit and wait of the kit's passes), then the eight checks and `PASS`
or `FAIL`. It needs network once (the two archives, 254 MB), about 3 GB of disk in `~/.cache/mml1` and no root.
`fsrtest --list` shows the devices. What it will answer that the CPU driver cannot: the real cost per frame at
960x720 to 1920x1440, and whether the 32-bit shader variants are fast enough or the 16-bit ones are worth a DXC step.

## U2 in tasks of at most a day

Each needs P4 and P6 unless it says otherwise. Order as listed.

| Task | Work | Files | Done when |
|---|---|---|---|
| U2-1 (**built**) | The library in the PC build: `MML_FSR=1` in `tools/pc/configure_pc.py` (as `MML_VK`), link `libmml_ffx_fsr_vk.a`; the loader question of "Build ground" item 7: a small C file of ours that defines the instance-level Vulkan functions the backend calls and forwards each to the loader our renderer opened (the list is the one `fsr_sdk.py` already extracts for the Windows import library); `notices.py` sections. Needs neither P4 nor P6 | `configure_pc.py`, `src/pc/gpu/vk/ffx_loader.c` (new), `tools/pc/notices.py` | `make pc-vk` with `MML_FSR=1` links on Linux and MinGW; the release check lists both notices |
| U2-2 (**built**) | The upscaler module: context per version and size, the dispatch, depth mapping (`SZ` to 0..1) and the camera numbers from the GTE's `H` | `src/pc/features/upscale/` (new), `src/pc/gpu/vk/` hook | a unit test dispatches on synthetic images through our `VkDev` on the CPU driver |
| U2-3 (**done**, "U2-3. Display colours" below) | Colour: the non-linear flags tried against the linear path on the test's frames with a gamma-encoded picture; the better one kept | `fsrtest.cpp`, the module | a table of both scores in this note |
| U2-4 | Jitter in the push constants (3D primitives only) and the phase counter; reset on cuts (camera jump, scene change, movie, menu) | `src/pc/gpu/vk/gpu_vk.c`, `shaders/prim.*`, the module | a captured stage frame sequence upscaled without smear across a cut (home job: game graphics) |
| U2-5 (**done**, options) | The launcher previews build and renderer support. The game probes both kit versions on the rendering device after the first game picture in a window, or at startup without a window. | `src/pc/features/options/option_table.c`, `options-menu.md` | Joined to the picture in `m7-fsrlive20a` (`PC_FSR_JOINED` is 1): both versions and Quality can be chosen ("Live" below). |
| U2-6 (**built**, "The mask" below) | Both masks from semi-transparent primitives, primitives without an R2 record and changed colour | `src/pc/gpu/vk/reactive.*`, `shaders/reactive.*`, the module | ghosting of a semi-transparent effect measured with and without the mask |
| U2-7 | The 2D layer after the upscaler at output size (text and HUD pixel-sharp, GPU-Q2) | presenter | a text box over an upscaled stage picture, sharp |
| U2-8 | The run on real cards (this note's command, then the game) on Linux and Windows; the 16-bit variants only if the times ask for them (a DXC build step) | - | times per frame at 2x for both versions on the user's card |

## Open points

- **The real card.** 320x240 to 640x480 colour comparison ran on the RTX 5080 on 2026-12-23 ("U2-3. Display colours" below); `make pc-fsr-gpu` at 960x720 and timing on game scenes are still open (U2-8).
- **Windows.** The library and `fsrtest.exe` compile and link with MinGW; no frame was upscaled on Windows
  (`MJS GAP (Windows)`: an MJS Windows job with a Vulkan driver, running the static `fsrtest.exe`, is what it needs).
- **Version name.** The pinned kit calls its FSR 3 upscaler 3.1.6, not 3.1.5. The menu takes the name from the kit, so
  nothing depends on it; the design notes that say 3.1.5 mean this version.
- **16-bit and wave-64 shader variants** are aliases of the 32-bit ones ("Build ground", item 3). Whether that costs
  speed on a real card is U2-8's question.
- **The three edits of kit files** ("Build ground", item 5) are ours to carry to a later pin: each stops the fetch
  when its anchor is gone. The memory-type fallback is only reached on a device without a hidden memory type; that it
  is never reached on a discrete GPU is read from the code, not yet seen on one.
- **Scores on game pictures.** The synthetic scene is ray-cast (a checkered floor, a striped wall, a sphere); it
  proves the inputs' conventions, not how the game's flat-shaded, low-resolution-texture pictures gain. U2-4 measures that.

## Live

`m7-fsrlive20a`: the player chooses FSR 2.3 or 3.1 in Options, "Upscaler", and sees it at once, at 30 FPS. Code:
`src/pc/features/upscale/live.c` (the game's side), `picture.c` (what the two sides tell each other), `live_picture` in
`src/pc/gpu/vk/present.c` (the window's side), `shaders/compose.frag`.

**One picture.** At the top of a pass the game's side takes a picture's number, shift, reset, time and lens and gives it to the
display page the pass draws on. The renderer makes depth, motion data, masks and the text layer by itself while a version is
chosen; no developer switch is needed. A pass later the page is shown: the presenter finds the picture by the page's count of
clears, sends the world through the library once, and puts the text layer over the output at the window's size. The second
vertical blank of the same picture takes the output again and only the text anew.

**When a picture is shown as drawn.** A movie, a loading screen, a flat screen, a page that was not cleared or was drawn on after it was shown, a picture of another
image set, size or version, and everything after a failure. It is then the very picture Off gives. The next ones are drawn
without a shift, and the first one through the library starts a new history. Only the one picture that was already drawn when
this begins can carry its shift (less than one drawn pixel).

**A new history** starts with the first picture, on every cut of "U2-4" and on every gap in the pictures' numbers.

**The sizes.** The scene is drawn at `max(2, ceil(Resolution / ratio))` times 320x240 and comes out at the size of the picture
in the window (from the drawn size up to 8 times it, never above the card's largest image, so no pair asks for more than the
card can do). A window that is being pulled keeps the old size until it has stood still for 10 pictures. Drawn sizes:

| Resolution | Native (1) | Quality (1.5) | Balanced (1.7) | Performance (2) | Ultra performance (3) |
|---|---|---|---|---|---|
| Original (320x240) | 640x480 | 640x480 | 640x480 | 640x480 | 640x480 |
| 2x (640x480) | 640x480 | 640x480 | 640x480 | 640x480 | 640x480 |
| 3x (960x720) | 960x720 | 640x480 | 640x480 | 640x480 | 640x480 |
| 4x (1280x960) | 1280x960 | 960x720 | 960x720 | 640x480 | 640x480 |
| 6x (1920x1440) | 1920x1440 | 1280x960 | 1280x960 | 960x720 | 640x480 |
| 8x (2560x1920) | 2560x1920 | 1920x1440 | 1600x1200 | 1280x960 | 960x720 |

In a window the card is asked with the first game picture. Until then the scene is already drawn at the size of the version
chosen, so nothing changes size when the answer comes; the answer and a switch between the versions keep the corners' places of
the picture in hand. A new Resolution or Quality that changes the drawn size draws that one picture in whole pixels, as before.

Twice the original is the least because the renderer has no depth picture of its own below it. `Display` counts as the
multiple that fills the window.

**60 FPS.** Versions 2.3 and 3.1 and the frame rate 60 shut each other out, each greyed with its reason; no setting is changed
behind the player's back. FSR 1 works with both. A config file that holds both keeps both; the frame rate stands and the
upscaler is Off until one is changed.

**A failure** (the context, a dispatch, memory) closes the library, says one line in the log (`pc_game: FSR 3.1 stopped: ...; the
picture goes on without it`) and the game goes on with the drawn picture. Another Resolution, Quality or window size tries again.

**A standing picture** settles in two rounds of the sample point: a part of the window (20 x 20 of 640 x 480) then moves by 2 of 255 at most.
That is the rule, not what is reached everywhere. **What is left is accepted for 2.0** (orchestrator's ruling, 2026-12-29 23:1x: both versions are off by
default, and single parts move by 3 to 10 of 255, never blank, old or doubled). It is named place by place in `tools/pc/upscale_remainder.txt`, for each route,
version and Resolution; another place, one more stretch or a larger step is red, and so is anything over 2 on a route that is not named there. Players are told in
`docs/playing.md`. Parts that move (one counts each time it stands), by at most, at 2x (RTX 5080;
MJS 261229-231955-6dc8af, the mines twice with the same result; `shop` 3.1 and `changes` 261229-115140-ff1b77 and 261229-105455-3a1687):

| Route | 2.3 | 3.1 |
|---|---|---|
| `boss` | 3, by 4 | 6, by 3 |
| `changes` | 3, by 3 | none |
| `death` | 21, by 5 | 12, by 4 |
| `flight` | 7, by 4 | 4, by 3 |
| `machine` | 34, by 4 | 3, by 4 |
| `mines` | 42, by 10 | 17, by 8 |
| `played` at 1x | 3, by 3 | none |
| `played2` | 2, by 3 | none |
| `save` | 35, by 8 | 14, by 6 |
| `scene` | 3, by 3 | 1, by 3 |
| `screens` | 2, by 3 | none |
| `shop` | 5, by 3 | 1, by 3 |
| `special` | 1, by 3 | 1, by 3 |
| `weapons` | 63, by 7 | 33, by 7 |

The most is in the mines at 2x (MJS 261229-200707-7eff3e, RTX 5080):

| Mines at 2x | 2.3: parts that move, by at most | 3.1 |
|---|---|---|
| as it is | 42, by 10 | 17, by 8 |
| without the mark on an edge to the backdrop where a pixel has no vector (916a350dd0) | 27, by 6 | 4, by 4 |
| without our mask | 14, by 4 | 3, by 3 |

That mark is needed: without it 3.1 shows the old picture's trees in the sky after a camera cut in the town (MJS 261229-074105-964ebe).
Without the mask the picture is wrong in other places of the mines too (rule `near` red for both versions).
2.3 shown at the size it is drawn at has only 8 samples a round and moves a part by 3 without our mask as well (MJS 261228-213500-8a90b7).

**After 2.0: the unchanged SDK sample on a standing scene first.** Before anything of the mask is changed again, AMD's own sample program, unchanged, shows a
standing scene in both versions, and its parts are measured in the same way: what moves there too is the library's, and only the rest is ours to look for.

**The proof** is `tools/pc/upscale_play.sh` (`docs/commands/pc.md`): the running game on a card against the same input with the
upscaler Off. Not measured here: the time a picture takes (U2-8).

## U2-3. Display colours

The pinned kit declares two bits in `Kits/FidelityFX/upscalers/include/ffx_upscale.h` (57, 64, 80, 111).
Bit 8 at creation means perceptual colour. Bit 1 at dispatch specifies sRGB. Neither pinned provider
uses the pair for colour conversion. Paths below are relative to `Kits/FidelityFX/upscalers/fsr3/`.

| Provider | Creation and upscale dispatch | Shader input |
|---|---|---|
| 2.3.4 | `internal/ffx_provider_fsr2.cpp:30-49,96,287-319` drops bit 8 and copies no dispatch flags. Line 336 belongs to reactive mask generation. | `include/gpu/fsr2/ffx_fsr2_depth_clip.h:207-217` assumes linear RGB, loads it and applies exposure preparation before YCoCg. |
| 3.1.6 | `internal/ffx_provider_fsr3upscale.cpp:32-51,104,393-403` drops bit 8 and forwards only the debug view bit. Line 421 is for reactive masks. | `include/gpu/fsr3upscaler/ffx_fsr3upscaler_prepare_inputs.h:127-134` assumes linear RGB and computes luma directly from loaded channels. |

`--colour all` starts fresh histories for raw display bytes (UNORM), the same bytes with both flags,
and explicit sRGB decoding to RGBA32F with one sRGB encoding after float readback. This avoids shadow
quantisation in an intermediate linear byte buffer. The flagged run checks the descriptors and compares
every RGB byte on every frame against raw. A difference calls for a new provider audit.

The four synthetic views use hard-edged tiles, a dark palette, bright lamps on dark surfaces and a ramp
across texels. Night and ramp use the 4×4 signed offsets before truncation to five bits
(`src/pc/gpu/vk/shaders/prim.frag:39,140-142,241`). The test uses a cell per pixel in each grid.
The scaled renderer can instead anchor dither to original pixels. Its 4× drawing still blends and clamps
channel codes directly (`prim.frag:219-243`). Thus **encoded** is the closer reference for averaging
its samples. A 4× draw alone does not perform a 16-sample resolve. **Light** assumes an sRGB display,
decodes each sample, averages in linear light and re-encodes. Both use the same 4×4 subpixel positions
at output resolution and score in display RGB. Bilinear uses an unjittered input. Flicker is the mean
absolute change in 8-bit RGB between adjacent frames, zero for still bilinear. Start-up covers the
first seven pairs (or all available if shorter). Settled covers the last eight pairs from 24 frames
onward. Shorter runs print “no settled window”. This split measures time since reset. The 16-frame
tail can still catch decay in FSR 2, so use 32 frames for the decision. The cut resets on the last frame.

**U2-2 should use raw display codes without flags for both 2.3.4 and 3.1.6.** The decision rests on the encoded reference, as the lead in light varies with size and run length and settled change is a weak tie-breaker.
On lavapipe at 320×240 → 640×480 (`--colour all --frames 32`), the
four still views give these final-frame PSNRs in dB (mean / worst, higher is better) and changes
in channel codes (lower is better). Flagged output matched raw byte for byte on every frame.

| Version | Setting | Encoded | Light | Start-up | Settled |
|---|---|---|---|---:|---:|
| 2.3.4 | Raw or flagged | 28.77 / 23.57 | 27.35 / 22.40 | 6.4200 | 0.2047 |
| 2.3.4 | Linear | 26.78 / 22.22 | 27.47 / 22.90 | 6.8560 | 0.2152 |
| 3.1.6 | Raw or flagged | 27.57 / 22.21 | 26.27 / 21.36 | 0.6197 | 0.1313 |
| 3.1.6 | Linear | 26.40 / 21.12 | 26.86 / 21.67 | 0.7261 | 0.1367 |
| Both | Bilinear | 24.18 / 18.91 | 23.78 / 18.69 | 0 | 0 |

Against encoded, raw leads linear by 1.99 dB for FSR 2 and 1.18 dB for FSR 3 on average.
Against light, linear leads by 0.13 and 0.58 dB respectively. In motion raw leads on both
references (encoded / light gains of 1.41 / 0.22 and 1.52 / 0.16 dB respectively).
Revisit each choice if the renderer starts blending in linear light, a provider acts on the flags,
or GPU captures of game scenes show that linear improves the renderer-matched score or visibly
reduces shimmer without sacrificing detail.

RTX 5080, 320×240 to 640×480, same four still views (December 23, rtx-16.log and
rtx-32.log). Mean / worst in dB. The old logs label a 16-frame tail that we now omit.

| Frames | Version | Setting | Encoded | Light | Start-up | Settled |
|---|---|---|---|---|---:|---:|
| 16 | 2.3.4 | Raw | 27.31 / 21.88 | 26.29 / 21.05 | 6.4199 | — |
| 16 | 2.3.4 | Linear | 25.54 / 20.73 | 25.97 / 21.16 | 6.8550 | — |
| 16 | 3.1.6 | Raw | 26.60 / 21.06 | 25.52 / 20.40 | 0.6172 | — |
| 16 | 3.1.6 | Linear | 25.59 / 20.11 | 25.87 / 20.49 | 0.7260 | — |
| 32 | 2.3.4 | Raw | 28.75 / 23.55 | 27.33 / 22.37 | 6.4199 | 0.2039 |
| 32 | 2.3.4 | Linear | 26.78 / 22.22 | 27.47 / 22.89 | 6.8550 | 0.2159 |
| 32 | 3.1.6 | Raw | 27.56 / 22.19 | 26.26 / 21.34 | 0.6172 | 0.1302 |
| 32 | 3.1.6 | Linear | 26.40 / 21.13 | 26.86 / 21.68 | 0.7260 | 0.1374 |
| 16 / 32 | Both | Bilinear | 24.18 / 18.91 | 23.78 / 18.69 | 0 | — / 0 |

## The mask

U2-6. An upscaler that works over time keeps old colour where the motion vector says the surface is the same one. It has no
vector for a semi-transparent polygon, for a primitive without a projection record, for an object the resolver gave up on
or for a texture that runs, and there it leaves the old picture standing (a ghost). Two images of one byte a pixel, the
size of the drawn picture, tell it where: `reactive` (how little the old colour counts) and `transparency` (how little it
is locked). `src/pc/gpu/vk/reactive.h` holds the definition, `reactive.c` and `shaders/reactive.frag` make it.
Developer switch `MML_VK_REACTIVE=1`, which needs `MML_VK_VELOCITY=1`; without it there is no image, no pipeline and no draw.
Since `m7-fsrlive20a` the game makes it for every picture that goes through FSR 2.3 or 3.1, without the switch ("Live" below).

**What it knows of a pixel.**

- The **class** of the velocity picture: known, or why not (nothing drawn, no record, a cut, a new object, a jump, unresolved).
- The **cover**: the sum of what each semi-transparent fragment since the last solid write changed in the pixel, in the
  velocity picture's third channel. A solid fragment empties it. It is drawn only for a batch that holds a semi-transparent primitive.
- **Changed**, 0 to 1, the largest of three. The colour: how far it lies outside the colours the last picture had in the 3 x 3
  pixels around the place the vector names; 0 up to a distance of 0.1 of full scale, 1 from 0.2 on. The cover: how far it
  lies outside the covers of the same 3 x 3 pixels, so that a veil's edge counts where the wall's grain hides its colour. The
  vector: 1 where the pixel has one and none of the nine had, or the other way round, so that a thing without motion data
  counts when it comes or goes, whatever its colour. And 1 without a last picture.
  The nine places allow for the moving sample point and hide the first pixel past an edge that moved. So the nine pixels around this one
  are held against them as a whole too: 1 where six or more of the nine changed between having a vector and having none, and the same
  for the cover's sum (the exact rule is in `reactive.h`). An edge that moves by one pixel does not count, one that moves by two does.
  **An edge against nothing never counts** (`m7-fsrlive20a`): where the eighteen pixels of the two nines hold only a vector or nothing
  drawn, both of them, and no veil. The upscaler has depth and motion for both sides. In the first ruin a wall seen edge-on, about a
  pixel wide at the drawn size, came and went with the sample point, was marked each time and lost its past: it swung by up to 173 of
  255 (2.3) and 120 (3.1) in a picture that stood still, by 63 and 39 without a mask (MJS 261228-205539-dd9838). The price: a surface that changes its colour
  is not marked in the one pixel next to such an edge.
  **Nor does an edge in depth of what stands still**: all eighteen with a vector, none 1/16 of a drawn pixel long, and a depth, the nearest
  under 1/1.25 of the farthest, no veil. That wall mostly has dark drawn walls on both sides, not nothing, and only depth tells its edge
  from a texture that runs or a stain. A thing that moves, and the camera, keep the marks they had. For this the mask reads the depth picture
  and keeps the last one (4 bytes a drawn pixel more).
  **Nor does an edge of what stands still against the backdrop**: the sky and the far hills are flat pictures without a motion record, drawn
  before anything 3D since the page's clear (the velocity picture says so, class 2.25). In the mines a seam between the ground and a wall,
  thinner than a drawn pixel, shows the violet sky at some sample points; each time it was marked as something new and lost its past, and
  parts of the window swung by up to 11 of 255 in step with the sample point (MJS 261229-060319-cade5d). When the camera or the thing
  moves, all marks stay as they were. So do they where the standing thing itself goes: each of the two nines must have a vector somewhere.
  **Nor does a texture finer than the picture, where it stands still**: the pixel has a vector and more than 1.01 texels along u or v (the
  velocity picture marks it), all eighteen have a vector, none 1/16 of a drawn pixel long, no veil, and the two nines share their colours
  (`reactive.h`). Texels at least a pixel wide are always somewhere in a nine; narrower ones come and go with the sample point. The lettering
  on the police car's bonnet and grass seen at a flat angle were marked for that and lost their past: in the standing pictures of the first
  town at 2x thirteen parts of the window (2.3) and fifteen (3.1) moved by up to 17 and 12 of 255, by 3 at most without a mask (MJS
  261229-022412-087117). A screen or a lamp that changes colour is still marked, but not in the one pixel next to its edge.

A texture animation leaves no mark in the drawing commands that is not also left by an ordinary change of texture page, so it is
**not told by itself**: it is seen through "changed", and one that changes less than 0.1 between two pictures is not seen.

**The values** (`vk_reactive_tables`), each still -> changed:

| Class | FSR 2.3.4 reactive | transparency | FSR 3.1.6 reactive | transparency | Why |
|---|---|---|---|---|---|
| known vector | 0 -> 1 | 0 -> 1 | 0 -> 1 | 0 -> 1 | nothing where the vector is right; the ground a glow has just left is known and changed: without this the ghost behind the thing stays |
| none, no record, lost | 0 -> 1 | 0.1 -> 1 | 0.05 -> 1 | 0 -> 1 | what stands loses least sharpness with the small value in `transparency` for 2.3 and in `reactive` for 3.1 |
| semi-transparent | 0 -> 1 | 0.1 -> 1 | 0.05 -> 1 | 0 -> 1 | the same; mixed in by the cover times 8, so a faint veil counts less |

1 and not 0.9: AMD's advice for both versions is to keep `reactive` under 1. Measured here, 0.9 leaves part of the ghost: at the
front of a walking person 24.9 against 22.5 (3.1) and 27.5 against 22.6 (2.3), behind smoke 15.8 against 13.8 (3.1), and what stands is the
same with both (MJS 261226-181916-bf46a7; the first grid of 0, 0.3, 0.6 and 0.9, where the largest was best: 261226-171950-abc94d).
The bounds of "changed": from 0.05 to 0.15 the grain of a textured wall counts as change under the jitter, and 3.1 is further off where all
stands (12.60 against 12.38 without a mask; from 0.1 to 0.2 it is 12.46). Wider bounds are no better at a shadow's ghost (behind it 13.94
from 0.2 to 0.4, 13.72 from 0.1 to 0.2) and see less of a texture that runs.

**A pixel narrower for 3.1.6** (`narrow` in the table: 0 for 2.3.4, 2 for 3.1.6; m7-reactive20afix1). FSR 3.1's own pass
(`DilateReactiveMasks`, prepare-reactivity) takes the largest `reactive` of the 3 x 3 pixels around each one and sets that pixel's
gathered past to nothing; it grows back by a third a picture. So a mark as wide as the change takes the past away from the
unmarked pixel beside it as well. With `narrow` 2 the `reactive` picture takes the least "changed" of the nine pixels, so that the
library's widening ends where the change ends; a change under three pixels wide, which would have no mark left at all, keeps
"changed" as it is (the pixel keeps it where the largest "least" of its nine is under its own value). `transparency` is not
narrowed: the library reads it as it is and takes no past away with it. The reason and the price are under "In the game" below.

**Measured** (`tools/pc/reactive_upscale.cpp`, made-up scenes, 320x240 to 640x480, 36 pictures with a moving sample point, the software
driver): mean error of a colour byte against the same picture drawn at the output size. "On": where the thing is; "behind":
where it was in the last ten pictures, the ghost. The wall alone has about 12, which is what the upscaler makes of its grain.

"Front": the part the thing reached since the last picture, where the ghost is strongest.

| Scene | 2.3.4 on, without -> with | front | behind | 3.1.6 on | front | behind |
|---|---|---|---|---|---|---|
| a light added to the wall, moving | 24.5 -> 13.0 | 51.3 -> 13.1 | 21.0 -> 13.7 | 21.9 -> 13.1 | 39.7 -> 12.4 | 15.9 -> 13.6 |
| smoke, half and half | 16.9 -> 9.4 | 31.0 -> 8.9 | 20.7 -> 13.7 | 19.7 -> 9.4 | 38.3 -> 8.2 | 19.7 -> 13.6 |
| a shadow (the wall minus a colour) | 19.7 -> 12.7 | 37.4 -> 13.6 | 20.9 -> 13.7 | 28.2 -> 12.9 | 41.6 -> 12.4 | 18.7 -> 13.6 |
| a person of class 5 (object jump), walking | 53.4 -> 24.2 | 50.4 -> 22.6 | 18.6 -> 13.0 | 56.7 -> 24.4 | 54.6 -> 22.5 | 15.2 -> 13.2 |
| a bar of the 2D layer, running | 11.6 -> 3.8 | 22.4 -> 2.0 | 17.4 -> 13.3 | 6.3 -> 3.7 | 19.0 -> 2.7 | 13.4 -> 13.3 |
| a texture that runs on a standing wall | 48.0 -> 22.5 | - | - | 57.3 -> 21.7 | - | - |
| a person standing in the picture, the wall moving | 19.20 -> 19.14 | - | - | 18.18 -> 18.19 | - | - |
| all still: a person without a vector | 17.31 -> 17.29 | - | - | 16.59 -> 16.70 | - | - |
| all still: glass | 6.880 -> 6.884 | - | - | 6.825 -> 6.859 | - | - |

Sharpness where all stands (the mean step from a pixel to its right neighbour, over the wall): 10.84 -> 10.81 with 2.3.4, 9.13 -> 9.20 with 3.1.6.
The same mode holds these scenes and eighty random ones (other places, sizes, speeds, directions, a moving wall) to written rules,
and a full mask must break them, and where there is a ghost an empty one and the last picture's too: `refusal` in `tools/pc/reactive_upscale.cpp`.

The table above and its 3.1.6 columns were measured before `narrow`; the 2.3.4 columns hold as they are.

A thing that moves by less than three drawn pixels a picture is only seen as an edge that moved in some pictures, for the sample
point moves too. The rule for its front follows from what a ghost is (`front_stays`): the part of the front that lies along a
slow edge may keep up to half of the ghost (`SLOW_PART`), the rest of the front 30 %, mixed by how much of the front is which;
a front where even a full mask takes nothing away has no ghost to remove and must only not grow; and an empty mask is held to no
mask in the ghost's own measure. With the mask as wide as the change every one of the 138 runs passes and every planted mask is
refused or, where there is no ghost, not asked: seeds 0 to 59, both versions (MJS 261227-010457-18f8ed at `8e9179f04c`; random
scene 35 with 3.1.6 among them, whose last picture's mask and empty mask the rule of the first round let through).

Seeds 60 to 79 were added after every rule and limit of the judge stood (`6537188756`; seeds 40 to 59 are not fresh for the
last rule, which was written after 41 and 56 had been red with 2.3.4) and no rule was changed for them (MJS 261227-132205-452d6b,
with `narrow` 2 in the 3.1.6 table). With 2.3.4, whose mask is as wide as the change, all twenty pass and every planted mask is
refused. With 3.1.6 every planted mask is refused or, where there is no ghost, not asked (three scenes), and the mask in use is
red in four of the twenty (60, 62, 67, 70), as below.

**The known remainder of the 3.1.6 mask (decided, m7-reactive20afix2).** With `narrow` 2 the mask in use fails the judge of
made-up scenes with 3.1.6 in twenty runs, all at one rule, "the ghost at its front stays": where a thing has just arrived, a
part of its old picture is still seen for a moment. These are the shadow and the random scenes 7 12 13 15 17 18 25 27 30 37 39
47 49 50 57 (of the seeds 0 to 59) and 60 62 67 70 (of the fresh seeds 60 to 79); 2.3.4 is green in all. The orchestrator ruled
on 2026-12-27 that `narrow` 2 stays and that there is no third repair: the game's own scripted scene decided (its rest is at
0.891 of the rest without a mask, inside the unchanged 1 % limit; the mask as wide as the change, which is green in these
made-up scenes, put it 19.7 % outside), and in the red fronts the mask still takes most of the ghost away. The judge is not
loosened for it. No limit changed, no scene and no seed was dropped.

What remains, in plain words: with FSR 3.1.6 the front edge of a thing that has no motion data keeps a part of its ghost in
these twenty made-up scenes. Of the ghost that marking the whole picture would take away there, the mask takes away 91 % in the
shadow and between 29 % (random 49) and 91 % in the others (the table's last column is the part left; marking the whole picture
is not a choice: the judge refuses it in every scene for the error it adds to the rest of the picture).
Nothing else is wrong in these runs: the rest of the picture, its sharpness, and the ghost on the thing and behind it pass.

The twenty runs are written down as an exact list in `tools/pc/reactive_upscale.cpp` (`REMAINDERS`), each with the error at its
front (mean distance of a colour byte from the picture drawn at 4x, of 255) without a mask, with the mask in use and with the
whole picture marked, as MJS 261227-132205-452d6b measured them at `6537188756` (the software driver with one thread prints the
same digits every time: MJS 261227-102221-7117f8 had them for the seeds 0 to 59):

| Run (3.1.6) | Front without a mask | With the mask in use | Whole picture marked | Ghost left (in use less whole) | Part of the ghost left |
|---|---|---|---|---|---|
| shadow | 41.610 | 14.856 | 12.292 | 2.564 | 9 % |
| random 7 | 20.513 | 16.108 | 14.144 | 1.964 | 31 % |
| random 12 | 13.323 | 11.201 | 10.184 | 1.017 | 32 % |
| random 13 | 58.728 | 33.111 | 30.152 | 2.959 | 10 % |
| random 15 | 61.874 | 28.318 | 21.231 | 7.087 | 17 % |
| random 17 | 22.310 | 20.814 | 18.663 | 2.151 | 59 % |
| random 18 | 57.510 | 28.534 | 25.617 | 2.917 | 9 % |
| random 25 | 26.239 | 21.203 | 17.061 | 4.142 | 45 % |
| random 27 | 25.681 | 22.769 | 18.350 | 4.419 | 60 % |
| random 30 | 24.337 | 21.959 | 17.999 | 3.960 | 62 % |
| random 37 | 20.145 | 19.358 | 17.579 | 1.779 | 69 % |
| random 39 | 3.302 | 2.792 | 1.863 | 0.929 | 65 % |
| random 47 | 44.009 | 27.134 | 19.106 | 8.028 | 32 % |
| random 49 | 3.135 | 2.752 | 1.829 | 0.923 | 71 % |
| random 50 | 27.228 | 22.919 | 18.608 | 4.311 | 50 % |
| random 57 | 23.228 | 16.964 | 13.853 | 3.111 | 33 % |
| random 60 | 27.918 | 24.423 | 19.528 | 4.895 | 58 % |
| random 62 | 23.933 | 18.786 | 14.834 | 3.952 | 43 % |
| random 67 | 9.634 | 7.464 | 6.530 | 0.934 | 30 % |
| random 70 | 55.518 | 24.589 | 19.025 | 5.564 | 15 % |

That was the software driver. Drawing tests run on a graphics card since m7-cardmask20a, and `REMAINDERS` holds the figures of the card: NVIDIA
GeForce RTX 2080, MJS 261228-214314-049848. The RTX 5080 is held to the same rows within the judge's noise. No rule and no limit changed. Why the
rows differ from those of the software driver is known by elimination only: the same program, scenes and masks on another device.

| Run (3.1.6), on the card | Front without a mask | With the mask in use | Whole picture marked | Ghost left (in use less whole) | Part of the ghost left |
|---|---|---|---|---|---|
| shadow | 41.811 | 14.842 | 12.285 | 2.557 | 9 % |
| random 7 | 20.305 | 15.839 | 13.866 | 1.973 | 31 % |
| random 12 | 13.247 | 11.125 | 10.196 | 0.929 | 30 % |
| random 13 | 58.297 | 33.077 | 30.115 | 2.962 | 11 % |
| random 15 | 62.041 | 28.335 | 21.238 | 7.097 | 17 % |
| random 17 | 22.350 | 20.838 | 18.675 | 2.164 | 59 % |
| random 18 | 57.402 | 28.652 | 25.739 | 2.913 | 9 % |
| random 25 | 26.752 | 21.732 | 17.678 | 4.055 | 45 % |
| random 27 | 25.610 | 22.711 | 18.279 | 4.432 | 60 % |
| random 30 | 24.338 | 21.961 | 18.003 | 3.957 | 62 % |
| random 37 | 20.186 | 19.412 | 17.570 | 1.841 | 70 % |
| random 39 | 3.292 | 2.786 | 1.857 | 0.929 | 65 % |
| random 47 | 43.936 | 27.129 | 19.090 | 8.039 | 32 % |
| random 49 | 3.132 | 2.753 | 1.828 | 0.924 | 71 % |
| random 50 | 27.192 | 22.800 | 18.474 | 4.326 | 50 % |
| random 57 | 23.143 | 16.888 | 13.435 | 3.452 | 36 % |
| random 60 | 27.892 | 24.411 | 19.517 | 4.894 | 58 % |
| random 62 | 23.917 | 18.774 | 14.829 | 3.946 | 43 % |
| random 67 | 9.570 | 7.438 | 6.503 | 0.934 | 30 % |
| random 70 | 55.500 | 24.579 | 19.017 | 5.562 | 15 % |
| bar | 19.024 | 5.205 | 2.702 | 2.503 | 15 % |

**The twenty-first run, `bar` (orchestrator's ruling 2026-12-29, m7-fsrlive20a; OPEN, for after 2.0).** Its row was measured on the RTX 5080
at `b5f77f40a8` (MJS 261229-160211-dc71d8). 2.503 of 255 is left at the front of a bar without motion data that runs over a standing wall; 2.5 is
allowed and stays allowed. Before the mask knew textures finer than the picture it was 2.482 on the same card (261228-201909-209065), and without
that one rule it is again (261229-164535-5bfbfc): the wall's pixels beside the bar lose a mark they never needed, and that mark also covered a
little of the bar's front. The rule keeps standing lettering and grass from flickering, so it stays. The figure lies nearer to the limit
than the judge's own noise, so another card may pass it; the row (`at_limit`) is stale only when its front is better than written by more than that
noise. Worse than written by more than the noise is red as in every row.

`reactive_unit.sh check` is red when
- a run outside the list is refused by any rule (as before the list);
- a listed run is refused by another rule than the front's: all rules are asked of it, not only the first that refuses, so a
  new ghost on the thing, behind it or in the rest of the picture cannot hide behind the known one;
- a listed run passes the rule of the front, or its front without a mask or with the whole picture marked is no longer the
  figure written down: the list is stale and must be measured and written again;
- a listed front is worse than its written figure by more than the judge's own noise (0.5 % of the figure and 0.01, the measure
  by which the judge calls two figures the same since the first round);
- the mask does not lower a listed front against no mask by more than that noise;
- the number of runs that passed as known remainders is not twenty-one.
Each of the first four rules about the list has a planted fault in that command, another mask put in the place of the one in
use in one run (`REACTIVE_FAULT`): an empty mask in `glow` (outside the list, red at "the ghost on it stays"), the mask as wide
as the change in the shadow (green at its front: the list would be stale), the last picture's mask in the shadow (worse than
written, though it lowers the ghost) and an empty mask in the shadow (lowers nothing). A fifth fault, the last picture's mask in the `bar`,
holds the row at the limit to "worse than written". Each must end red with exactly its
rule's line. The rules themselves are also held from both sides on numbers written out by hand (`rules_hold`).
At `d616ac7489` (MJS 261227-151123-6730e4, the whole `reactive_unit.sh check`, green): every one of the twenty printed its written
front to the last digit, `reactive_unit: check: 20 runs passed as known remainders, 20 written down`, and
`reactive_unit: check: 4 of 4 planted faults of the known remainders refused`.

**In the game** (`tools/pc/reactive_play.sh`, a card; 36 passes drawn at 2x with the moving sample point and upscaled to 4x, the
last four held against the same passes drawn at 4x; MJS 261227-114513-c11afa at `20af67e5bf`, RTX 2080; the mask is the one in use):

| Stretch | 2.3.4 on, without -> with | behind | rest | 3.1.6 on | behind | rest |
|---|---|---|---|---|---|---|
| a scripted scene, an effect (passes 4202 to 4237) | 9.67 -> 6.73 | 3.76 -> 3.65 | 5.16 -> 5.09 | 10.33 -> 6.74 | 5.61 -> 3.29 | 3.70 -> 3.30 |
| a scripted scene, a figure (4503 to 4538) | 11.81 -> 8.13 | 3.21 -> 2.66 | 8.22 -> 5.68 | 12.28 -> 7.43 | 3.01 -> 2.12 | 5.33 -> 4.63 |
| a boss, an effect (5253 to 5288) | 3.08 -> 1.95 | 1.37 -> 1.24 | 1.91 -> 1.87 | 3.52 -> 2.45 | 1.47 -> 1.36 | 1.85 -> 1.83 |
| a boss, a figure without a vector (5563 to 5598) | 1.67 -> 0.86 | 1.05 -> 0.63 | 3.36 -> 3.20 | 1.24 -> 0.82 | 0.79 -> 0.66 | 3.39 -> 3.33 |

The rest with the mask is 0.986, 0.690, 0.980 and 0.952 of the rest without it for 2.3.4 and 0.891, 0.870, 0.989 and 0.985 for
3.1.6: all inside the limit of 1.01. The same passes without the moving sample point are replayed beside them and shown, not judged.

**Why `narrow`.** Measured with the moving sample point and the mask as wide as the change, the scripted scene's effect stretch
was still outside with 3.1.6: rest 4.431 with the mask against 3.703 without, 1.197 (MJS 261227-005954-578bc4). That rest is
2,832 output pixels a pass of 1,228,800, none with a vector. The replay makes the mask again from the capture with its marks
altered, which showed where the harm is (MJS 261227-084048-2e6201): the marks of the judged passes alone 3.058, the marks of the
passes before them alone 4.810; in the `reactive` picture (4.483 alone), not in `transparency` (3.387 alone). So unmarked pixels
had lost their past a few pictures earlier, to marks beside them: the library's own widening. The three masks in that stretch
with 3.1.6 (the last card run; the first two made again by the replay):

| Mask | on | behind | rest | unit scenes |
|---|---|---|---|---|
| none | 10.33 | 5.61 | 3.70 | - |
| as wide as the change (before) | 6.63 | 3.32 | 4.43 | all green |
| a pixel narrower everywhere (`narrow` 1) | 8.62 | 3.60 | 3.56 | 27 red |
| narrower, a thin change kept (`narrow` 2, in use) | 6.74 | 3.29 | 3.30 | 16 red |

A full mask is no answer: the rest rises (4.19 in that stretch with 3.1.6, 5.81 against 5.33 at the figure).

The replay holds itself to two rules of its own. A mask made again without altering it must be the game's mask and be judged
like it; where a value lies half way between two bytes (2.3.4's 0.1 is 25.5 steps: the card writes 25 for an unmarked pixel
under a veil and 26 elsewhere) it takes the game's byte, for the library tells the two apart (rest 5.606 against 5.678 at the
scripted scene's figure). And the sample point's shift it tells the library must be the picture's own: told the shift of the pass
before or after, the pixels at rest with a known vector are further off (boss, effect: 0.835 against 1.141 and 1.152 with 2.3.4;
figure: 4.170 against 5.203 and 4.769). A scripted scene has no pixel with a vector, the library takes them as standing while the
wall scrolls, and a neighbour's shift is as good there (the whole picture 6.418, 6.414, 6.428), so the rule is asked only in a
stretch with such pixels on a hundredth of the picture, says so where it is not, and `reactive_play.py` holds which stretches
are asked to a list of its own. Both rules were written after the last card run, which they had refused in the scripted scene's
figure stretch: see the task's report for what ran with them.

**For the caller.** `gpu_vk_reactive` once for each drawn picture, after its last command and before the next picture's first; `fresh`
at a cut (U2-4's reset). The images go into `UpscaleFrame.reactive` and `.transparency`, both or neither. They are gone with the next
size, scale or device. A picture shown twice without being drawn again must not be asked for twice: its vectors would
be read against itself.

## U2-7 in the Vulkan presenter

The two 320 by 240 display pages at rows 0 and 256 each need a complete clear before a split.
The switch forwards R2 corner hits from the live ordering table. One hit keeps the polygon
in the world. An addressed polygon with no hits, a rectangle or a line can start the screen
layer. A later world draw returns the page to WORLD. The next screen run starts from
the complete image so far, including any backdrop. Unknown polygon source, incomplete recording, direct framebuffer
texture, partial fill or transfer into the page makes it unsafe. The presenter then uses the
ordinary finished picture. A panel behind a model therefore keeps its place.

At the first screen draw the renderer saves the world on that page. It keeps drawing normally
and mirrors surviving fragments into a second attachment. RGB stores the signed
colour term in quarter steps about 128. Alpha stores one minus the remaining world
weight. A half blend halves that weight, opaque sets it to zero, and additive,
quarter-additive and subtractive draws leave it alone. RCAS applies the transform after sharpening.
Where the transform misses the native result by more than half a five-bit step
(intermediate saturation), that channel keeps the finished native value. Destination
reads still use the original draw, including its mask and blend results. Even a stroke whose
colour equals its background covers the filtered world. Neither attachment feeds game reads.

In present.c, picture_filters enlarges the saved world when FSR 1 is active and the window
is larger. The window pass draws the covered samples with nearest filtering before PC overlays.
A future enlarger can consume the same world and use the same final pass. RGB uploads and
unsupported views use the whole picture. The letters case of tests/pc_scaleplay.c exercises
both pages, mixed order, transfers, missing provenance, mask protection and the off path.

Join 60 FPS at gpu_vk_layers_at in src/pc/gpu/vk/gpu_vk.c. When the presenter
selects the finished in-between image, it must also select the world and ink
captured during that same replay. The live page pair describes a different
instant. Until replay owns a pair, presenting the whole in-between picture can
alternate filtered and sharp letters. So at 60 FPS there are no layers
(`pc_steady_models_pass`): text is enlarged with the picture, as before U2-7, and does
not flicker. The presenter never composes them over an in-between picture (the
`between-text` case of tests/pc_scaleplay.c).

## U2-4. Sampling a picture and starting a new history

The caller keeps one zeroed `UpscaleSequence` per renderer. With the depth and
velocity pictures enabled, sample `upscale_game_view` just after
`pc_between_pass` and before drawing the incoming ordering table. Pass an
identity for the active settings that changes when a setting changes. Call
`upscale_begin` once, keep its `UpscaleFrame` with that draw page through
the flip and fill in its images, time, projection and command buffer for
`upscale_run`. A negative return means skip dispatch. Call `upscale_stop`
if abandoning the picture or switching off. With the choice closed the game
does none of this. The disposable replay exercises the interface.

The phase starts at zero after a reset. The SDK supplies both the period
and the two signed render-pixel offsets. The vertex shader adds them after
scaling for corners with recorded positive depth, even whole-pixel ones.
The native draw used by game reads, the screen layer, unrecorded geometry
and private draws retain their old positions. The scaled colour, depth and
velocity passes agree on coverage. Velocity values remain differences of
unjittered positions. A lost projection record therefore leaves a world
polygon unshifted, just as it leaves a hole in the depth picture.

The first picture, recreated renderer, changed dimensions or settings,
stage or area, active scene or mode, main screen, title, START, support, card or Options page,
movie or load boundary, start of a fade, or an N7 camera cut drops history.
The game says "placed" again and again for a camera that stays where it is; such a placement is no cut, since the picture
before was seen from the same place (m7-fsrlive20a: in the mines five of them had been seen as steps of 4 to 11 of 255).
The question is asked at the end of the pass that placed the camera, before `pc_between_pass` takes its events over: asked after it,
the answer is a pass late, and a cut nearer than the thresholds kept the old picture's past (pass 5728 of the town scene).
For camera cuts use the placement and follow decisions and wrapped distance
and angle thresholds in interp/eligible.h. A long interval alone leaves
history intact. Pass logs count missed and extra resets against these events.
They cannot recognize an artistic cut that has no corresponding event or
camera jump. The replay changes the preceding colours while holding the
cut picture fixed, then counts differing output pixels with and without
the reset for each version. The input pictures stay in the job.

#### The sample point beside 60 FPS (m7-fsrjoin20a)

A picture in between is a replay of the game's list into a set of its own
(gpu_vk_between_begin to _end). While one is open the renderer has no sample
point: the shift is 0, no velocity and no cover is written, the depth goes to
the set's own picture, and gpu_vk_jitter and gpu_vk_reactive refuse. So the
colour, depth, motion data and hint the renderer holds stay those of the last
game picture, and a picture in between is a plain picture at the unshifted
place. Seeds and replays make no new image set (gpu_vk_generation stays), and
the phase is stepped by upscale_begin alone, once a game picture, so a picture
shown twice does not step it. tests/vk_jitter.c holds this for one to
GPU_VK_BETWEEN_MAX pictures in between and for the mask (the same bytes with
two pictures in between as with none); tools/pc/jitter_unit.sh runs it on a
graphics card (never on a software driver: without a card it exits 2) and plants
the four faults (the shift in a replay, its velocity, the mask during one, a new
image set).

In the game the two do not meet yet. With the motion data on
(MML_VK_VELOCITY=1) pc_main.c asks pc_between_answers at its start, and
"Frame rate" 60 then cannot start: between.c's start() returns false while
the answers are held, and the game goes on at 30 (tests/pc_between.c, case
motion-first). With the player's option the two rows shut each other
out instead ("Live" below). The join that draws the upscaler's
output has to lift that refusal and then give each picture in between an input
of its own; that is not built here.

### U2-8 picture review

In the special and weapons runs, 24.7% and 8.0% of corners respectively
had no projection record. Those are upper bounds on loss because they include
ordinary 2D. Step through a pan and a slow turn at the same scale with the
shift off and on. Look for an edge on a wall or character that moves with the
camera but skips the subpixel shift of its neighbours, leaving a seam or
shimmer. Check that primitive against the projection producer. A screen-fixed
glyph or HUD edge that stays put through the pan is expected.

The window continuation permits just three changed probes outside docs.
The Git blobs below pin the capture header, Python comparison and shell
launcher in that order for the two retained weapon groups.

The pins record a review; they do not prove one, because this file is left out
of the comparison, so a probe and its pin can change in one commit. They did in
m7-reactive20afix1: the comparison now holds the count of image rebuilds in the
views to the renderer's own `image-rebuild` lines (exactly one move onto the
presenter in the window's schedule; tests/test_jitter_play.py), and the launcher
says why it refuses. On the branch that joins the mask with the sample point the
`window` mode refuses, rightly: that tree is no longer the one of 3065923ca9
plus three probes, so the kept rows are not about its program. The new check has
its made-up tests only; no window run of the jitter tool was made with it.
On that branch `prepare` and `resume` run at the tree they are called from
(m7-fsrjoin20a; docs/commands/pc.md): the cards come from a job on a CPU, the
card job plays every group and the window at its own revision, and no row of an
older tree is taken.

The first whole run on a card at the joined tree (MJS 261227-202701-b62333 at
f7dbfdfd25) showed that the count "one step in the views" was written for the
tree of 89110e961d: since 9669b5cde9 the renderer comes to the window's device
with the first picture shown, so its move onto the presenter is before the first
view and all 961 views stand on the same image set. The rule is now told by the
order of the program's own output (tools/pc/jitter_play.py, `rebuilds`): every
view stands on the image set of the renderer's last line before it (`from` + 1),
the lines count on one by one, the views step as often as lines stand between
views (0 here, 1 at 89110e961d), and there is exactly one move onto the
presenter. Its planted faults run on each run's own output (`plant_rebuilds`);
the missing reset at a new image set is planted at a step put into the views
when the run has none.

<!-- jitter probes
32b2a78f8d640ce7e3b93824d62674d0a9492c36
e581536eeb9a76a8668be84d37f081e3439b5ff2
315756b41550797c074f2ae3f81a48d695cd5967
-->
