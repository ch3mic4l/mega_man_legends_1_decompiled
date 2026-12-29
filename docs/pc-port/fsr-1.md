## FSR 1

`graphics.upscaler=fsr1` puts AMD's FidelityFX Super Resolution 1 over the finished picture, in place of `[display] filter`: EASU enlarges
it along its edges, RCAS sharpens the result (0.25 stops under the full strength, AMD's sample's default). Off by default.

* **Where it runs.** The SDL presenter uses up to eight CPU threads. The Vulkan presenter uses two fragment shaders on the
  scaled picture (1x through 8x). EASU writes a floating-point image and RCAS draws it into the window before overlays.
  Both dimensions must grow. Otherwise the usual Filter setting applies. For example, 4x at 960x720 skips FSR 1.
* **Code.** `src/pc/features/fsr1/fsr1.c` is the filter, a port of `ffx-fsr/ffx_fsr1.h` at a pinned commit (named there with AMD's MIT licence;
  `tools/pc/notices.py` copies that licence into the release's notices). `src/pc/sdl/fsr1_sdl.c` holds the threads and the texture. `pc_video_present`
  calls it once, after clearing the window and before anything drawn over the picture; when it draws nothing, the plain picture is drawn.
* **SDL output.** The texture has the size of the picture in the window (`[display] fit` decides it) and is drawn one pixel to one. A
  picture that comes again, as each of the game's 30 a second does, is not filtered again. A window no larger than the picture shows it plain.
* **Cost** of presenting one new picture with the software renderer, 8 threads on a shared EPYC 7702P server (MJS 261221-170250-c11e9b;
  one present each, off / on): 1440x1080 1.4 / 20.8 ms, 2880x2160 5.4 / 55.2 ms. A new picture comes every 33 ms at best, so 4K is too slow
  on such a processor.
* **When it cannot run.** Vulkan logs one warning per presenter, draws with Filter and retries after a resize.
  On SDL, without the memory or a texture of that size, the plain picture is shown, the option's row says `Not possible at this
  window size`, and the next change of size tries again.
* **With Smooth edges on** FSR 1 works on the shrunk picture ([smooth-edges.md](../design-2.0/smooth-edges.md)).
* **Text and menus** already in the game picture pass through FSR 1. Window overlays are drawn afterward at window resolution.

Tests: `tests/test_fsr1.py` and `tests/test_pc_vkpresent.py`. The filter is compared with AMD's own shader text compiled as C++ (`tests/fsr1_reference.py` writes
`tests/data/fsr1_reference.txt`, and `tests/fsr1_scaled.py` uses that generator with a five-bit input for `tests/fsr1_scaled.txt`).
With the Vulkan SDK installed, measure 4x to 1920x1440 on the default driver with
`MML_FSR_COST=1 PYTEST_ADDOPTS="-s -k test_fsr_cost" make pc-vk-present-test`. The test uses the offscreen SDL driver.

