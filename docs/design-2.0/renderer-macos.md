# 2.0 design study: renderer and upscalers on macOS

Study only: options and a recommendation, no game code. Read on `macos/issue17-renderer-design`
(based on `mml1-2.0`) together with [README](README.md), [renderer.md](renderer.md),
[controls.md](controls.md), [save-timer.md](save-timer.md) and [../legal.md](../legal.md). The
portable Linux/Windows study is [renderer.md](renderer.md); this note only covers what changes on
macOS and what the macOS port can honestly offer.

## Summary

1. **Use Metal, not Vulkan-through-MoltenVK, for the macOS renderer.** The 2.0 study chose Vulkan
   for Linux/Windows because FSR 2.3/3.1 and DLSS need it there. macOS has no Vulkan runtime, no
   DLSS, and no officially supported FSR 2/3 backend; Metal is the system API, SDL3 already builds
   with its Metal backend, and MetalFX supplies native spatial and temporal upscalers. A shared,
   backend-neutral front end (GP0 decoding, scaled-VRAM layout, R2 vertex data, flicker lists,
   overlay draw list) keeps the Metal and future Vulkan backends from diverging.
2. **Keep the 1.0/software path untouched.** `gpu_soft` remains the default renderer and
   `src/pc/sdl/video.c` keeps its existing SDL_Renderer presentation path. Metal lives behind a new
   `GpuPrimSink` plus a separate presentation path; with every 2.0 option off the pixels, game
   state, headless replay and PS1 build are exactly today's.
3. **What macOS supports:** R1 (scaled VRAM) and R2 (precise vertices/depth/motion vectors), the
   flicker fixes and the overlay layer map cleanly onto Metal. FSR 1 (MIT, header-only) can run as a
   Metal pass. **MetalFX Spatial** (macOS 13+) and **MetalFX Temporal** (macOS 13+; reactive mask
   14.4+) are the native macOS upscaling options. **FSR 2.3/3.1 are greyed out** on the Metal path
   with the reason that AMD's SDK has no Metal/macOS backend, unless the user funds a MoltenVK
   feasibility spike; **every DLSS preset is greyed out** ("needs an NVIDIA RTX graphics card (not
   available on macOS)"). Nothing is hidden.
4. **60 FPS interpolation stays out of the first 2.0 macOS work.** It is API-neutral renderer work
   on top of R2, is not in the user's fixed feature list, and renders nothing the game logic
   produced; [renderer.md](renderer.md) already recommends deferring it. MetalFX Frame Interpolator
   (macOS 26+) is frame generation and is explicitly out of scope, like FSR/DLSS frame generation.
5. **No vendor files are committed.** AMD's MIT kit is fetched pinned outside the checkout as the
   Linux/Windows study requires; NVIDIA's SDK is never fetched on macOS; Metal and MetalFX are
   system frameworks; our own MSL shaders, overlay font and art are the only committed source.
   `docs/legal.md`'s no-game-bytes, no-Sony-SDK and pinned-download rules cover this completely.

## What the 2.0 study assumes, and what macOS actually has

| Component | Assumed in [renderer.md](renderer.md) | Reality on macOS |
|---|---|---|
| Graphics API | Vulkan, written directly, one path for Linux/Windows; SDL_GPU rejected because it hands out no native Vulkan handles. | **Metal** is the native low-overhead API on every supported Mac; SDL3 3.4.16 here is built with `SDL_METAL=ON` and `SDL_RENDER_METAL=ON` (`tools/pc/build_sdl3.py`). There is no Vulkan driver/runtime by default; Vulkan is only a translated layer (MoltenVK) that would have to be fetched and shipped. The design host (Apple M1 Max, macOS 27.2.1, SDK 27.2) reports Metal 4. |
| FSR SDK | AMD FidelityFX SDK 2.4.0: FSR 2.3.4 and FSR 3.1.5 built from source on Linux as Vulkan; FSR 1 is header-only MIT. | AMD's SDK targets DirectX 12 and Vulkan on Windows/Linux. It has **no Metal backend and no official macOS/Apple Silicon support**. FSR 1's EASU/RCAS header is portable (MIT) and can be compiled into an MSL pass; FSR 2.3/3.1 runtime and compute shaders would need a Metal port or an unsupported MoltenVK/Vulkan run. The Linux FSR 3.1 GPU run in the main study is still unproven. |
| DLSS/NGX | NVIDIA NGX SDK 310.9.16 on Vulkan (Linux/Windows); presets A–F/J/K/L/M listed, unsupported ones greyed out; binary extraction and NVIDIA mark approval apply. | **No macOS support.** NGX is NVIDIA RTX + NVIDIA driver on Windows/Linux; modern Macs have Apple silicon or AMD GPUs, and macOS has no NVIDIA driver. Not even MoltenVK can provide it. The macOS build never fetches or links NGX, carries no NVIDIA files, and needs no NVIDIA marks or approval; DLSS entries are simply greyed out. |
| MetalFX | Not in the Vulkan study. | Apple's system framework: `MTLFXSpatialScaler` (macOS 13+), `MTLFXTemporalScaler` (macOS 13+, reactive mask texture macOS 14.4+), and newer APIs on macOS 26+/27 (frame interpolator, denoised scaler). Created from an `MTLDevice`; availability is checked with `@available` and `supportsDevice:` and options are greyed out when unavailable. Frame interpolation is excluded as frame generation. |
| SDL3 window | SDL3 window plus a Vulkan surface; presenter owns pacing. | The same SDL3 window/pad/event code, but the Metal path uses `SDL_WINDOW_METAL` / `SDL_Metal_CreateView` and the `CAMetalLayer` from `SDL_Metal_GetLayer`; presentation is a Metal drawable with the same absolute 60 Hz pacing as `pc_video_present`. The existing SDL_Renderer path stays for 1.0/all-off and for the software renderer. |

Host facts checked for this note: `configure_pc.py` already selects Apple clang/clang++ on Darwin;
`build_sdl3.py` enables Cocoa, CoreAudio, Metal, OpenGL and the SDL Metal renderer; the 1.0 bundle
declares macOS 11.0 minimum (`docs/playing-macos.md`); the host SDK headers show the MetalFX
availability levels above. No GPU runtime measurement was made in this study.

## Metal renderer vs Vulkan through MoltenVK

| Criterion | Native Metal backend | Vulkan through MoltenVK |
|---|---|---|
| Runtime and packaging | System framework, no third-party runtime to fetch, build or ship. App bundle size unchanged. | MoltenVK is a third-party Vulkan-to-Metal translator (Apache-2.0) plus a Vulkan loader/ICD setup. Must be fetched/pinned outside the repo, built as a universal static lib or framework, copied into the bundle with its notice, and its ICD/loader paths configured inside the app. |
| Licence / `docs/legal.md` | Apple SDK frameworks; no vendor binary or header committed. | Apache-2.0 is compatible with MIT, but needs a pinned build input, release notice/audit entry and licence file in the bundle (same hygiene as SDL3/ImGui, still more moving parts). |
| Build | Objective-C++ (`.mm`) files in `src/pc/gpu/metal/` and a weak link of `-framework Metal`/`-framework MetalFX` (weak for MetalFX so macOS 11/12 can still run with it greyed). MSL compiled by `xcrun metal` at build time or at runtime from our own source. | CMake/Ninja or prebuilt XCFramework from MoltenVK, Vulkan headers/loader, portability-enumeration extensions, `VK_KHR_portability_enumeration` and `VK_INSTANCE_CREATE_ENUMERATE_PORTABILITY_BIT_KHR`; more build branches to maintain on macOS. |
| SDL3 integration | SDL creates the window and input; `SDL_Metal_CreateView`/`SDL_Metal_GetLayer` gives the drawable layer directly. No extra loader environment. | SDL creates an `SDL_WINDOW_VULKAN` window; need a discoverable Vulkan loader/ICD inside the bundle. SDL3 does support it, but the loader/ICD path is an extra packaging failure mode. |
| Shader portability | MSL shaders are a second source set; our renderer is a small primitive pipeline (coloured/textured quads, lines, blending, dither/mask, overlay, full-screen passes), so the MSL side is modest and testable with the same command fixtures. | Reuses the Linux/Windows SPIR-V shaders; MoltenVK translates SPIR-V to MSL with SPIRV-Cross. Shared shader source is the main advantage. |
| Upscalers | FSR 1 ported to MSL (small), plus **MetalFX Spatial/Temporal** as first-class system upscalers. | FSR 1 can run from SPIR-V; FSR 2.3/3.1's FidelityFX Vulkan backend *might* run through MoltenVK, but is officially unsupported and untested on macOS. DLSS still impossible. |
| Performance | Native Metal scheduling, unified memory on Apple silicon, direct CAMetalLayer presentation; best expected path. | Extra translation and API-emulation layer; performance risk in a 60 Hz-presented, 30 Hz simulation port; harder GPU debugging (Metal tools see translated workload). |
| Maintenance with Linux/Windows Vulkan | Two backends, but the hard parts (GP0 decode, VRAM scaling, R2 vertex table, motion vectors, flicker lists, overlay layout, tests) are shared; only pipelines/present differ. | One Vulkan API shape for all systems, but a vendor dependency and a compatibility matrix (MoltenVK quirks, unsupported Vulkan features) that Linux/Windows never test. |
| Universal binary / Intel | Works on both architectures with Apple's frameworks; x86-64 Metal is available on supported Intel Macs; MetalFX support is queried per device (`supportsDevice:`). | MoltenVK must be built/embedded for both architectures; same Intel Mac support caveat, plus loader architecture checks. |

**Recommendation: native Metal on macOS.** The only strong argument for MoltenVK is reusing the
Vulkan code path and possibly running AMD's FidelityFX Vulkan backend for FSR 2.3/3.1. Against it:
DLSS cannot work on macOS anyway; FSR 2.3/3.1 through MoltenVK is unsupported and unproven; the
macOS port would inherit a shipped third-party runtime and its packaging/licence/update burden;
and MetalFX gives a native temporal upscaler using exactly the R2 depth/motion/jitter inputs the
renderer already needs. Share as much as possible below the API: a renderer-neutral GPU command and
VRAM model consumed by both a Metal backend and (when it is implemented) the Vulkan backend, with
the soft renderer left alone.

If the user decides FSR 2.3/3.1 must run on macOS, the cheap decision point is a **time-boxed
scratch spike** (no committed vendor files) that fetches MoltenVK and AMD's kit outside the repo and
runs the 90-line headless FSR 3.1 dispatch test on this Mac. Only if that works should a MoltenVK
presentation/upscaler island be considered; it should not become the whole macOS renderer.

## Mapping the 2.0 features onto macOS

| Feature | How it maps to Metal / macOS | Notes and risks |
|---|---|---|
| **R1: GPU renderer + scaled VRAM** | New `src/pc/gpu/metal/` implements `GpuPrimSink` and the GP0/GP1 subset `gpu_soft` implements; same `gpu_classic` walker and `PC_HOOK` sites. Keep a 1x CPU-side VRAM shadow (1 MiB) for `LoadImage`, GP0 A0h uploads, GP0 C0h/80h safety and exact texel/palette semantics; maintain a GPU render target/VRAM image at N× (N = 1..8, capped by `maxTextureDimension2D` and memory budget) for primitives, with scaled uploads/pages. Decode blend, mask bit, dither, texture window and semi-transparency to match `gpu_soft` behaviour; compare downscaled frames with tolerance, never byte-for-byte against software. Output the display area (320x240 at N×, including 24-bit/fullscreen/blank state from `pc_display_area`) to the native drawable size: Retina/backing pixels, letterbox/integer/stretch, nearest/linear, windowed/fullscreen/borderless. | Estimate 15–25 coder-days (same shape as the main study). Risk: blend/mask/dither/texel-edge differences; per-primitive CPU decoding overhead; high-DPI attachments and resize/display changes. VRAM memory: roughly `1024*512*4*N²` bytes at 4 bytes per pixel (RGBA8): ~2 MiB at N=1,
~32 MiB at N=4, ~128 MiB at N=8, plus depth/motion/reactive/output targets; cap N for very large drawables and Intel GPUs. `gpu_soft` stays default and is never modified for 1.0. |
| **Full screen / windowed / game resolution** | "Game resolution" is the internal R1 scale N and/or upscaler quality choice; "Full screen or windowed" is SDL window fullscreen (desktop/borderless, no exclusive mode switch) presenting to the `CAMetalLayer` drawable at its true backing-pixel resolution. Preserve the existing filter/fit/monitor settings and 60 Hz pacing. | On macOS 1.0 today fullscreen is already SDL desktop fullscreen; keep that user experience. Changing renderer/options in the in-game menu may recreate the Metal view/attachments at the menu boundary; game state is untouched (renderer never writes game memory). |
| **R2: precise vertices, depth, motion vectors** | The PC hook in our GTE (`src/pc/gte/gte.c`) is API-independent: record sub-pixel x/y and depth keyed by the game screen-word address in a table outside `ps1ram`, and look them up when decoding each primitive; miss falls back to the integer words. Metal writes per-vertex depth into a depth attachment while keeping the game's painter's order for colour until F2. Apply the sub-pixel jitter in the R2 hook only, never in GTE output/game state. Motion vectors for temporal upscaling: camera motion from depth and the previous camera matrix from GTE rotation/translation; moving objects from the previous pass's position keyed by (model vertex source address, object record); mark misses reactive. | Estimate 5–10 coder-days for vertices/depth; motion-vector/object-key work is part of the temporal upscaler phase (shared by MetalFX Temporal and any future FSR 2/3). Risks: the table must follow the game's own screen-word stores (GTE `SWC2` and manual copies such as `Tile_split_quad`); misses are safe but visible. Depth convention must be mapped explicitly (Metal NDC z 0..1); 2D/HUD must not feed motion vectors. |
| **60 FPS interpolation** | The loop presents once per vblank (60 Hz) while game logic runs one pass per two vblanks (30 Hz), so today each game picture is shown twice. Render-level interpolation would use R2's previous/current vertex data to synthesize the intermediate picture at the second vblank; it needs visibility, ordering, particles, 2D/HUD and cutscene handling. MetalFX Frame Interpolator (macOS 26+) is frame generation (excluded). | **Defer; not in the initial 2.0 macOS scope.** It is not in the user's fixed feature list, [renderer.md](renderer.md) recommends leaving it out, and it is close to excluded frame generation. It is API-neutral if later approved: a separate study/phase after R2, with no guarantee of clean results in 30 Hz logic/animated textures. |
| **Flicker fixes (F1 near clipping, F2 depth-tested opaque 3D)** | Same hooks and data as the main study. First capture the user's known flicker spots with the existing `gpucap`/frame-dump path on the software renderer (it does not need Metal) to confirm causes 1/2/3. **F1:** at each rejection/saturated tile site, record original vertices from R2 into a PC-side list; clip against a near plane on the CPU and submit the clipped triangles to Metal; never modify game memory. **F2:** draw opaque 3D with the Metal depth buffer from R2 depth while preserving painter's order for semi-transparent and 2D primitives; use a small depth bias for decals/shadows. | Estimate 13–20 coder-days (F2 5–8, F1 8–12), after R2. Risks: F1 can reveal wall interiors the original never drew; F2 can reorder decals/shadows at equal depth; both are visible changes and must be options (recommended one "Fix flicker" option, off in 1.0 mode). Option off must produce today's pixels/state; test per stage and with replay state equality. |
| **Overlay layer (skip prompt, timer, load/clear time)** | PC presentation layer after game picture and **after** any upscaler, at output pixel resolution, as the final pass before present: skip text/ring, `HH:MM:SS` timer bottom right, load-menu time, clear-time line. Make a small platform-neutral 2D draw list/text bitmap module (own font/art per `docs/legal.md`). Draw it as a Metal pass on the Metal path and as a second SDL texture/composite pass on the existing SDL path (needed when a 2.0 overlay option is on but the software renderer is selected). It never adds OT primitives or writes game memory. | Estimate 2–3 coder-days once the renderer/presenter hook exists (the skip/save studies size their own logic separately). Must work with nearest/linear and all fit modes; must be crisp on Retina. With overlay off/1.0 mode, no extra pass and identical pixels. |
| **FSR 1** | MIT header-only EASU upsample + RCAS sharpen, ported/compiled to an MSL full-screen pass over the finished picture; runs in the Metal presenter over either the 320x240 software picture or R1's scaled image. Can be offered on today's software renderer path by switching only the presentation path to Metal when enabled (1.0/all-off stays on the old path). Fetch AMD's file pinned outside the checkout like the main study, or keep a clean MSL implementation with AMD's MIT notice; never commit vendor files. | Estimate 3–5 coder-days. Honest expectation from the main study: FSR 1 is designed for 1.5–2× on anti-aliased input; from 320x240 to 1440p the gain over linear is small; its real value is R1 at a lower internal scale. Quality setting only becomes meaningful with R1 internal scale (otherwise show it fixed or disabled with reason). |
| **FSR 2.3 / FSR 3.1** | AMD's runtime/compute shaders have no Metal backend. Native Metal would require an unsupported port; MoltenVK would be an unsupported Vulkan-run experiment. All R2 temporal inputs they need (color, depth, motion vectors, jitter, reset, reactive mask) are nevertheless built for MetalFX Temporal and future reuse. | **Grey out on macOS** with reason "requires the Vulkan renderer (AMD FSR has no Metal/macOS backend; not in this build)" — or keep them out of the macOS build's list only if the shared UI marks them "not in this build". Both versions stay listed, greyed, never hidden. Revisit only if the MoltenVK/FSR spike is approved and succeeds. |
| **MetalFX Spatial / Temporal** | Add macOS-native upscaler entries alongside the shared list. **Spatial** (`MTLFXSpatialScaler`, macOS 13+): spatial upscale + sharpening of the finished picture, works with software or R1. **Temporal** (`MTLFXTemporalScaler`, macOS 13+): consumes R1/R2 colour, depth, motion vectors and jitter; optional reactive mask on macOS 14.4+; reset history on cuts/loads; draw 2D/HUD after upscaling or mark composition so text does not smear. Quality levels (Native/AA, Quality, Balanced, Performance, Ultra performance) choose internal render resolution vs output, matching the main study's second setting. Greying: "needs macOS 13 or later", "graphics device does not support MetalFX", "needs the GPU renderer and precise depth". | Estimate 12–20 coder-days for temporal integration including the shared motion-vector/jitter/reactive-mask work (smaller than the main study's U2 15–25 because MetalFX supplies the temporal algorithm; motion vectors remain the largest piece). Risks: ghosting on animated 2D/sprites, jitter/reset correctness, availability differences on Intel/older macOS, temporal quality vs FSR/DLSS; test cuts, text boxes, menus, cutscenes. |
| **DLSS** | Not available. All preset entries (including deprecated E/F and the newer transformer presets) appear greyed out with "needs an NVIDIA RTX graphics card (not available on macOS)". No NGX headers/library are fetched, linked, loaded or shipped on macOS; no NVIDIA splash/credits or approval is required for a macOS build that never carries DLSS. | Per [renderer.md](renderer.md), the portable build's NVIDIA licence obligations (binary redistribution, marks, written approval) stay with a DLSS-enabled Linux/Windows build; macOS has none. If the shared options list is built from the DLSS header on other OSes, keep the macOS list static/greyed with the same names. |

## Parity, tests and legal boundaries

- **1.0-mode / options-off pixel parity:** `gpu_soft` remains default; `pc_video_open_player` and
  `pc_video_present` keep their current SDL_Renderer path when no 2.0 graphics option is active;
  the Metal view, renderer, FSR 1 and MetalFX passes are created only when the selected option needs
  them. No 2.0 renderer or upscaler path can write `ps1ram`, ordering tables or game state, and the
  game never reads VRAM back (`renderer.md`, "The picture path"). The all-off release-chain replay
  (373 milestones, `README.md` line 16) and `make check` for the PS1 build stay the standing gates.
  Tests must include: software GPU hashes/tests unchanged; 1.0 session frames byte-identical with
  all options off; replay state identical with each renderer/upscaler/flicker option on and off;
  overlay-off frames identical; overlay-on picture tests; GPU-vs-software comparison downscaled
  with tolerance (not byte equality).
- **No new game bytes or vendor files:** `docs/legal.md` forbids game data, BIOS/Sony SDK files,
  leaked material and unlicensed source; third-party tools are pinned downloads/submodules or
  fetched into `bin/`/cache, never copied into the repo, and third-party components keep their own
  terms and are listed in the release audit (`docs/legal.md` lines 41–66). AMD FSR 1's MIT notice
  must be in the release notices; our MSL shaders, own font/art, and build scripts can be
  committed. Metal/MetalFX require no bundled Apple files. If MoltenVK is ever used it is
  Apache-2.0, fetched pinned outside the checkout and listed in the release audit like the other
  third-party components. The NVIDIA terms quoted in [renderer.md](renderer.md) (`LICENSE.txt`
  redistribution/marks/approval) do not attach to a macOS build without NGX.
- **Universal binary / Intel Macs:** issue #24 implements the universal arm64+x86_64 build
  (`configure_pc.py --arch arm64|x86_64|universal`, `make mac-universal`, `MAC_ARCH`), building all
  C/C++/Objective-C++ objects, static SDL3, Dear ImGui, libchdr and Metal shaders per slice with
  macOS 11.0 deployment target, then `lipo` into universal executables/static libs and signing the
  universal `.app` after the lipo; the `.app` minimum stays macOS 11.0. The device capability policy
  (`src/pc/gpu/cap_policy.{c,h}`) exposes architecture/GPU kind in the Metal/upscaler caps, greys
  MetalFX on macOS 11/12, unsupported devices and Intel GPUs (weak-linked framework, `@available`
  and `supportsDevice:`), and caps R1's N from the 2D texture limit and working-set memory (Apple 8x,
  Intel 4x, discrete 6x; allocation failure retries down to 1x). x86_64 slices run under Rosetta on
  the Apple-silicon design host; no Intel GPU hardware was tested, so Intel/MetalFX behaviour is
  covered by the pure-C policy tests with mocked devices and the Metal-side query on the host.
- **Retina/HiDPI and display changes:** sizes are in drawable pixels
  (`SDL_GetWindowSizeInPixels`/layer `drawableSize`), not logical points; handle resize, monitor
  move, fullscreen toggle and backing-scale changes by reallocating attachments. Fullscreen on
  macOS remains borderless/desktop, which is already the 1.0 behaviour.

## Performance expectations and risks

- The design host (Apple M1 Max, 32-core GPU, Metal 4) should handle R1 at 4×–8× internal
  resolution and MetalFX Temporal at common window/Retina sizes comfortably at the fixed 60 Hz
  present pace, because the 30 Hz game pass leaves headroom. This is an expectation, not a
  measurement: no code or GPU benchmark was run in this study.
- Main CPU cost stays GP0 decode and R2 lookups; batch primitives into shared vertex/uniform buffers
  and cache pipeline states by blend/texture/mask mode to avoid per-primitive Metal draws. Avoid
  CPU-GPU readbacks during play; keep the existing one-frame latency/pacing model and present 60
  times a second without letting the 30 Hz pass block on the GPU.
- Risks: semi-transparency/mask/dither fidelity versus `gpu_soft`; R2 misses/incorrect screen-word
  keys; temporal ghosting and cutscene/reset handling; flicker fixes changing art the original
  showed; Metal shader compilation hitch (precompile `.metallib`, runtime-source fallback); large
  Retina/4K attachments and Intel memory limits; MetalFX unavailable on older OS/Intel; MoltenVK if
  ever chosen adds translation overhead and packaging risk. Headless CI cannot exercise Metal;
  GPU tests need a macOS GPU host and software tests remain the regression baseline.

## Phased implementation plan (after the 1.0 tag, sizes are coder-days)

| Phase | Work | Size | Risk |
|---|---|---|---|
| P0 | Capability/packaging spike: SDL3 Metal view + `CAMetalLayer`, MetalFX `supportsDevice:` on host and any Intel/older-OS target, weak-link/availability checks, app-bundle and universal-build constraints; decide questions 1–4 below. No vendor files committed. | 1–2 | Low |
| P1 | Overlay layer (own font/art, platform-neutral draw list, SDL-path compositing) so skip/timer/save studies can land; Metal presenter for the existing software picture at native drawable/Retina/fullscreen with the current pacing; keep old path when off. | 4–6 | Low–medium |
| P2 | FSR 1 Metal pass over the finished picture (fetched MIT header or own MSL port) and macOS-native MetalFX Spatial entry, with grey reasons and option-off parity tests. | 3–5 | Low–medium |
| P3 | **R1:** Metal sink + scaled VRAM (N 1..8, 1× CPU shadow), GP0/GP1 decode, primitive pipelines, displays, fullscreen/windowed/game-resolution options, downscaled comparisons against `gpu_soft`; shared renderer-neutral front end extracted where it helps the future Vulkan backend. | 15–25 | High |
| P4 | **R2:** GTE hook table, precise vertices + per-vertex depth, fallback, tests; jitter plumbing prepared. | 5–10 | Medium |
| P5 | Flicker: capture at user flicker spots and confirm causes; F2 depth-tested opaque 3D; F1 near-plane clipping from R2 vertices; option, per-stage visual review and state-parity tests. | 13–20 | Medium–high |
| P6 | **MetalFX Temporal** for macOS 13+: R2 motion vectors (camera + moving objects), jitter, reactive mask (14.4+ or fallback), history reset on cuts/loads, 2D/HUD composition, quality levels, greying for OS/device; shared with any future FSR temporal path. | 12–20 | Medium–high |
| P7 | Universal binary/Intel packaging and validation, if required: lipo/arch builds of all dependencies, Intel GPU smoke tests, N caps and grey checks. | 3–5 | Medium |
| Deferred | Time-boxed MoltenVK + AMD FidelityFX FSR 3.1 feasibility spike (only if user asks for FSR 2/3 on macOS); 60 FPS render interpolation (separate study after R2, only if approved). | 5–10 / 10–20+ | High |

Recommended build order: P0 → P1 → P2 → P3 → P4 → P5 → P6 → P7 if required. Rough total for the
recommended macOS path is **55–90 coder-days** (similar to the main study; R1 alone delivers sharp
native-resolution 3D earlier and is the biggest visible gain). Stop points are explicit: after P2
software picture with FSR 1/MetalFX Spatial; after P3 sharp R1 rendering; after P5 flicker fixes
(with R2); after P6 temporal upscaling.

### Explicit non-goals

- No change to 1.0-mode rendering, software GPU defaults, headless replay or PS1 bytes; no game
  logic/timing changes from the renderer or overlays.
- No Vulkan runtime or MoltenVK in the recommended macOS path; no bundled third-party GPU runtime.
- No DLSS/NGX on macOS (not possible), no NVIDIA files/marks/approval for macOS builds; no port of
  AMD's FSR 2.3/3.1 runtime to Metal in this plan.
- No FSR 4, frame generation (FSR 3 FG, DLSS FG, MetalFX Frame Interpolator), ray reconstruction,
  neural rendering, 60 FPS game-logic/frame interpolation, HDR, ray tracing or free camera.
- No change to the game's GTE/ordering-table/drawing code beyond PC-only hooks; no VRAM readback
  dependency; no third-party font/button art.
- No App Store sandboxing/notarization changes here (existing bundle/notarization path in
  `docs/playing-macos.md` remains); universal binary only if P7 is approved.

## Open questions for the user

1. **FSR 2.3/3.1 on macOS:** recommended: grey them out on the Metal path ("requires the Vulkan
   renderer; AMD FSR has no Metal/macOS backend; not in this build") and ship FSR 1 plus MetalFX
   Spatial/Temporal. Alternative: fund the time-boxed MoltenVK + AMD FidelityFX Vulkan spike first,
   accepting unsupported/unproven performance and a shipped MoltenVK dependency if it works.
2. **MetalFX entries in the upscaler list:** recommended: add "MetalFX Spatial" and "MetalFX
   Temporal" as macOS-native entries in the same upscaler option, with quality levels and grey
   reasons when the OS/device rejects them. Without them macOS has no temporal upscaler unless
   FSR 2/3 is made to work through MoltenVK.
3. **Minimum macOS / Intel:** recommended: keep the `.app` minimum at macOS 11.0, weak-link
   MetalFX, and grey it on 11/12 or unsupported Intel GPUs; ship arm64 first and add a universal
   arm64+x86_64 build only if you want Intel Macs in 2.0. Alternative: raise 2.0's minimum to
   macOS 13.0 (1.0 stays 11.0) so MetalFX is always available where MetalFX spatial/temporal
   exists. Which Macs must 2.0 support?
4. **60 FPS interpolation:** confirm it stays out of 2.0 (recommended, per the main study and
   because it is not in the fixed feature list), or commission a separate post-R2 study if smoother
   motion is wanted. MetalFX Frame Interpolator is not a substitute (frame generation, macOS 26+,
   excluded like FSR/DLSS frame generation).
5. **DLSS greying wording:** confirm all DLSS preset entries stay in the shared option list, greyed
   out on macOS with "needs an NVIDIA RTX graphics card (not available on macOS)", and that no
   NVIDIA SDK/marks/approval steps run for macOS builds.
6. **Overlay on the legacy path:** recommended: the overlay layer works on the existing SDL path as
   well as Metal, so 2.0 timer/skip options work with the software renderer; enabling FSR 1 on the
   software picture switches only presentation to Metal. Is that acceptable, or should any Metal
   use require the GPU renderer option explicitly?

## Evidence

Read-only study on `macos/issue17-renderer-design` (`mml1-2.0` base): `docs/design-2.0/README.md`,
`renderer.md`, `controls.md`, `save-timer.md`, `cutscene-skip.md`, `docs/pc-port.md` renderer/GPU
sections, `docs/legal.md`, `docs/playing-macos.md`, `src/pc/gpu/gpu_soft.{c,h}`, `display.{c,h}`,
`gpucap.h`, `gpu_classic.c`, `src/pc/sdl/video.{c,h}`, `src/pc/game/frontend.c`, `src/main/game.c`
frame loop, `tools/pc/configure_pc.py` and `tools/pc/build_sdl3.py`; host checks (`sw_vers`,
`system_profiler`, `pkg-config sdl3`, Homebrew/SDK headers) and the host MacOSX 27.2 SDK's
`MetalFX.framework/Headers/{MTLFXSpatialScaler,MTLFXTemporalScaler,MTLFXFrameInterpolator}.h`.
No build, test, GPU benchmark, vendor download, or code change was performed for this design note;
no external vendor file was created or committed.
