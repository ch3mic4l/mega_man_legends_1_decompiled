# Legal and hygiene rules

This project rebuilds Mega Man Legends' code from scratch as C. It must never contain or distribute the
game itself. These rules apply to every commit, human- or AI-written.

## Never in git
- Game bytes of any kind: disc images, extracted files, executables, overlays, textures, models, audio,
  video, RAM/VRAM dumps, emulator save states and memory cards.
- Generated assembly (`asm/`) or anything produced by splitting the game's binaries.
- Sony Psy-Q SDK files (headers, libraries, objects). Our `include/psyq/*.h` are written from public
  documentation (e.g. psx-spx) and observed usage.
- BIOS images, retail (e.g. the user's `Scph7001.bin` in the ignored `bin/pcsx-redux/`) or OpenBIOS.
- Leaked Capcom material of any kind. Names from the leftover source excerpts published by TCRF may be used
  for naming only (cite them in `docs/naming.md`); never paste them.
- Code, configs or scripts from `ChrisNonyminus/mml1`: it has no license. It may be used as a reference for
  facts (addresses, formats) only.
- `lab313ru/psx_psyq_signatures` (used by `tools/psyq_sigs.py`/`tools/psyq_detect.py`, docs/PLAN.md 1.4
  item 2): it has no license either (no `LICENSE`/`COPYING` file, no license text in its README, GitHub
  reports `license: null`). Same rule as `ChrisNonyminus/mml1`: kept only as a pinned download in `bin/`
  (sha256-verified via `tools/tools.lock`, gitignored, never committed), used for facts only -- the
  committed outputs (`config/symbols.us.*.psyq.txt`, `docs/psyq.md`) hold only names, addresses, sizes,
  counts and SDK version labels derived from it, never its signature byte data.

## How it is enforced
- `.gitignore` excludes `disks/ extract/ asm/ assets/ build/ expected/ bin/ .venv/` and game file types.
- `.githooks/pre-commit` and `.githooks/pre-push` run `tools/check_hygiene.py`, which rejects game-data
  paths and extensions, binaries (exceptions by exact path: `docs/images/banner.jpg`, the README banner, original
  fan art and not game data; user 2026-11-28; and its full-size PNG master `docs/images/banner-full.png`, user 2026-11-30, allowed up to 3 MiB; the PC build embeds it into `pc_game` as the launcher banner, generated under `build/`, no second copy), files over 512 KB (`docs/naming-log.md`, a growing hand-written log: 4 MB), assembly outside `tools/`/`tests/`, PlayStation
  executable headers, and large numeric data dumps in C files. Enable the hooks with
  `git config core.hooksPath .githooks` (done by `make setup`).
- In `--pre-push` the content rules (the list above) check every blob each pushed commit added or changed, so game data in
  an old commit is still refused; the layout rules (task hard logs in `docs/hard/`, the old single `docs/naming.md` /
  `docs/naming-log.md` past 512 KB) check only the tree of each pushed tip, so commits from before a layout rule existed
  still push. Historical blobs of the two naming files keep their pre-split allowance of 4 MiB (m7-pushhyg1).
- Local lane and session files (`.team/`, `handoffs/`, `HANDOFF.md`) are gitignored and never tracked, even force-added or as a submodule (gitlink): a layout
  rule refuses them (pre-commit, `--all`, each pushed tip; m7-pubaudit1).
- Never bypass the hooks with `--no-verify`. If a rule is wrong, fix the rule.

Task hard logs live in `docs/hard/hard-m7-*.md`. Hygiene rejects the old top-level location and prints the `git mv` fix.

## Third-party tools
Tools are pinned git submodules (`tools/`) or downloads verified by sha256 (`tools/tools.lock` → `bin/`),
never copied into the repo.

| Component | License and use | Release notice |
| --- | --- | --- |
| Dear ImGui v1.93.0 (`tools/imgui`, `c1aaac65e896a45f81f47a4d68f9959e0f86c859`) | MIT. Core and SDL3/SDL_Renderer3 backends for the PC launcher. | Ship `build/pc/LICENSE.imgui.txt` with `pc_game`. The build copies `tools/imgui/LICENSE.txt`, and `make release-check` checks the copy byte for byte.|
| FidelityFX Super Resolution 1 (`https://github.com/GPUOpen-Effects/FidelityFX-FSR`, `a21ffb8f6c13233ba336352bdff293894c706575`) | MIT. `src/pc/features/fsr1/fsr1.c` is a C port of its two passes and keeps AMD's copyright and permission notice. `src/pc/gpu/vk/shaders/easu.frag` and `src/pc/gpu/vk/shaders/rcas.frag` are ports of the same two passes as fragment shaders and name that file for the notice. | `tools/pc/notices.py` copies the notice from that file into `THIRD_PARTY_NOTICES.txt`. |
| Vulkan-Headers, Khronos tag `vulkan-sdk-1.4.321.0` (`tools/tools.lock` `vulkan-headers`, opt-in group `vk`) | Apache-2.0 OR MIT; used under MIT. C headers the 2.0 Vulkan renderer compiles against (`MML_VK=1` builds only); fetched by `tools/pc/vk_sdk.py` into a folder **outside the checkout**. No Vulkan library is linked: the system's loader is opened at run time. | `tools/pc/notices.py` adds the notice when the renderer's objects are in the link (required for both 2.x packages), and refuses the release if the licence files are missing. `tools/pc/dist.py --check` checks the program for the renderer and requires the full licence in the packaged notices. |
| glslang, the same tag (`glslang-src`, group `vk`) | BSD-3-Clause, BSD-2-Clause, MIT, Apache-2.0 parts (its `LICENSE.txt`). A build tool: compiles our own shaders to SPIR-V on the build host; built from source outside the checkout. | None: not linked, not shipped. The SPIR-V it makes of our shaders is our work. |
| Mesa Vulkan drivers 25.2.8, Ubuntu 24.04 package (`mesa-vulkan-drivers-deb`, group `vk-test`) | MIT. Its CPU driver (lavapipe) lets the renderer's tests run on a machine or job image without a GPU driver; unpacked outside the checkout by `vk_sdk.py swdriver`. | None: a test tool, not linked, not shipped. |
| AMD FidelityFX SDK v2.4.0, commit `7539ae8b` (`tools/tools.lock` `fidelityfx-sdk`, opt-in group `fsr`) | The kit's `docs/license.md` holds two licences: MIT for the files it lists, a binary-only licence for the rest. Used: only `Kits/FidelityFX/api`, `backend/vk` and `upscalers` (FSR 3.1 and FSR 2.3 with the Vulkan backend) and the one header of `framegeneration` they include (`ffx_frameinterpolation_resources.h`, identifiers only), every file of which `tools/pc/fsr_sdk.py` checks against the MIT list at fetch (one unlisted file and nothing is kept). Fetched and built **outside the checkout**; nothing of AMD's is in git: the tree holds our shims and scripts (`tools/pc/fsr/`). For the gate's step a finished Linux kit is kept on the project's own job storage (`tools/pc/fsr_kept.py`: the MIT-listed source, what was built from it, both licences); it is no release and is not published. | Every 2.0 package links the library (`make dist-linux` and `make dist-windows` build with MML_FSR=1; `tools/pc/dist.py` refuses one without it): the MIT text `fsr_sdk.py` saves as `licenses/FidelityFX-SDK/MIT.txt` goes into `THIRD_PARTY_NOTICES.txt`, and a package without that text is refused. |
| miniz 3.0.2 (`miniz-src`, group `fsr`) | MIT. The kit's Vulkan backend unpacks its shader blobs with it; compiled into the same static library, outside the checkout. | With the library: its `LICENSE` (`licenses/miniz/LICENSE`) goes into `THIRD_PARTY_NOTICES.txt`, held to the same check. |

No third-party PS1 SDK reimplementation (e.g. psyz, whose PC library compiles its own decompilation of Sony's Psy-Q
libraries) is used: not as a submodule, not partially, not as reference material to read (user decision, 2026-10-01). Our
platform layer (`src/pc/`) is written from public hardware documentation (psx-spx) and from behaviour observed by running
the game in PCSX-Redux as a black box. PCSX-Redux source is GPL and is neither copied nor read for implementation. SDL3
(zlib) is fetched pinned by sha256, never committed. CHD input uses libchdr (BSD-3-Clause), pinned as
`tools/libchdr` at release v0.3.0 (`93d8c239ff0d4e8d7722985992649fce12d2463b`), built statically with
its bundled codecs; its `LICENSE.txt` and the bundled dependency license notices remain in the submodule. Library code from the game binary
stays assembly and is never compiled into the PC build. The CHD track layout in `src/pc/cd/cd_image.c` follows MAME's
`src/lib/util/cdrom.cpp` (BSD-3-Clause), read for the format only; no code copied.

BIOS images (retail or OpenBIOS) are a black box like the Psy-Q libraries: their behaviour is observed through PCSX-Redux
and psx-spx, and an image is never read, disassembled or copied (user decision, 2026-10-04). Only results may be recorded:
return values, timings, addresses, and the identity Redux prints for the BIOS it loaded. Record: on 2026-10-04, while
checking that `0xBFC03D60` is a return address, 12 bytes of `Scph7001.bin` (offsets `0x3D58-0x3D63`) were read once;
nothing from them was kept or used, and `docs/pc-port.md` states the conclusion only as "most likely the retail BIOS's".

## Publishing

Button letters describe the player's controller, and we ship no console maker's artwork or logo.
The project adopted the [MIT license](../LICENSE) on 2026-11-28. It covers this project’s own work, including the platform layer, tools, documentation and the decompiled C as written here. It grants no rights to the original game, game data or third-party components. Third-party components retain their own terms, listed in the [release audit](release-audit-1.0.md).

The repo is local-only for now. Run `tools/check_hygiene.py --all` before publishing.

FARMDATA-1211 (2026-12-11, 22:5x) permits MJS to keep and use disc images,
extracted files, expected objects (including snapshots), audio, graphics and builds containing them at home or in the
user's private farm area. Declare these jobs with `--game-data`. Only MJS
chooses placement. Reserve `--home-only` for inputs that must remain at home,
including the publisher that reads the home masters. Never combine the flags.
Never put game data in git, releases, public storage, reports or logs.

Code, including assembly, disassembly, tools and verdicts,
may travel separately. The binary function-test and one-function permuter
packages retain their existing input limits. Generated assembly stays out of git.
