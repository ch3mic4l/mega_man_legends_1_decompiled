# Mega Man Legends PC 1.0 release contents and license audit

## What the player receives

The documented 1.0 delivery is a tagged Git source checkout. It contains the project's C and C++ source, build scripts, configuration and symbol metadata, documentation and tests. Gitlinks identify the pinned third-party source. The player fetches those submodules, the Python environment and the tools using the build guide. The project’s own work ships with the root [MIT license](../LICENSE). Retain its copyright and permission notice with copies or substantial portions. The guide’s fresh-clone rehearsal builds the executable locally. There is no documented binary package or installation target for `pc_game`. [First build and release checklist](building-from-your-disc.md#first-build)

The player supplies a US SLUS-00603 disc image. Extraction, split assembly, rebuilt PS1 files, `pc_game`, the launcher demo, tests and the support libraries are local outputs. Runtime reads the player's image and creates settings and memory-card files locally. Keep those files and all game assets, BIOS files, SDK material and downloaded tools out of the release. [Build guide](building-from-your-disc.md) · [Player guide](playing.md) · [Data rules](legal.md)

Use a Git clone with working submodule origins as the source delivery. A plain superproject archive leaves out submodule contents.

**Binary delivery decided (user, 2026-12-01).** 1.0 also ships ready-built programs as two GitHub releases on the project's private repository: **1.0 Linux** and **1.0 Windows**. Nothing is published publicly. The Linux asset is `make dist-linux`'s archive, which holds exactly `Mega Man Legends` (the release `pc_game` under the player's name, user 2026-12-04, m7-rel10name1; the Windows zip likewise `Mega Man Legends.exe`), `THIRD_PARTY_NOTICES.txt`, `LICENSE` and `README-FIRST.txt`. The Windows asset is m7-winpack2's `make dist-windows` archive, using the same notice generator with `--platform windows`. Contents, notice set and evidence are under [Binary delivery](#binary-delivery-12-01), and the steps under [Release procedure](#release-procedure).

## Libraries in the native game

The normal launcher's link uses static SDL3, libchdr and its codecs, Dear ImGui, libstdc++ and libgcc. The build uses the host C library and graphics, input and audio facilities available on the machine. The local pre-audit executable had ELF dependencies on `libc.so.6` and `libm.so.6`. SDL may load more libraries at runtime based on its configuration and the host. This was first a build-graph audit, with a local build used to check the available notices. For binaries, `tools/pc/notices.py` now repeats the inventory on every release build from the shipped executable's link map ([Binary delivery](#binary-delivery-12-01)). [Link rules](../tools/pc/configure_pc.py#L880) · [Launcher and game link](../tools/pc/configure_pc.py#L1111) · [SDL configuration](../tools/pc/build_sdl3.py#L35)

| Component and version or pin | In `pc_game` | Source and binary distribution | Current evidence |
| --- | --- | --- | --- |
| SDL3 3.4.16, SHA-256 `7322236cd12090c3eb40b9728be4d49c76f66ad17d04369584d4ecad5cf77c68` | Yes, static | zlib. Keep its notice in source, mark alterations, and preserve attribution. The zlib text has no binary notice delivery clause. Preserve the installed notice in any package for attribution. | Downloaded source has `LICENSE.txt`. CMake installs it under `build/pc/sdl3/install/share/licenses/SDL3/`. The game link has no package notice step for it. [Lock](../tools/tools.lock#L54) · [Pinned SDL license](https://github.com/libsdl-org/SDL/blob/release-3.4.16/LICENSE.txt) |
| SDL source dependencies at the SDL pin, including HIDAPI 0.14.0, yuv2rgb and stb_image | SDL compiles these with the local configuration. Exact archive member retention depends on the final link. | HIDAPI offers BSD-3-Clause, GPLv3 or its original terms. The BSD option and yuv2rgb's BSD-3-Clause require notices in source and in accompanying binary materials. stb_image offers MIT or public-domain terms. Include the selected notice when relying on MIT. Check other compiled source notices and generated desktop protocol code against the release configuration. | HIDAPI and yuv2rgb carry separate licenses in the upstream source, and stb_image carries its terms in the header. SDL's install copies the top-level notice. `pc_game` retains stb_image: the launcher decodes its JPEG banner through `SDL_ConvertPixels` from `SDL_PIXELFORMAT_MJPG` (m7-launchkey1). [HIDAPI choices](https://github.com/libsdl-org/SDL/blob/release-3.4.16/src/hidapi/LICENSE.txt) · [yuv2rgb notice](https://github.com/libsdl-org/SDL/blob/release-3.4.16/src/video/yuv2rgb/LICENSE) · [stb_image](https://github.com/libsdl-org/SDL/blob/release-3.4.16/src/video/stb_image.h) |
| libchdr v0.3.0, `93d8c239ff0d4e8d7722985992649fce12d2463b` | Yes, static | BSD-3-Clause. Keep notices, conditions and disclaimer in source and reproduce them in binary documentation or accompanying materials. Observe the no-endorsement clause. | Submodule has `LICENSE.txt`. Build has no libchdr notice copy to `build/pc/`. [License](https://github.com/rtissera/libchdr/blob/93d8c239ff0d4e8d7722985992649fce12d2463b/LICENSE.txt) · [Build archives](../tools/pc/build_libchdr.py#L12) |
| LZMA SDK 25.01, miniz 3.1.1, Zstandard 1.5.7 and dr_flac 0.13.3, all at the libchdr pin | Yes. LZMA, miniz and Zstandard are static archives. dr_flac compiles into libchdr. | LZMA SDK is public domain. Miniz's MIT terms require its notice with copies or substantial portions, including binary distributions. Choose Zstandard's BSD-3-Clause option and reproduce the text with source and binary distributions. dr_flac offers public domain or MIT-0, with no attribution condition under MIT-0. | LZMA has `deps/lzma-25.01/LICENSE`; miniz and dr_flac keep their terms in source. The Zstandard amalgamation points to upstream `LICENSE` and `COPYING`, which the vendored directory lacks. The libchdr build stages none of these notices for a binary. [Codec sources](https://github.com/rtissera/libchdr/tree/93d8c239ff0d4e8d7722985992649fce12d2463b/deps) · [Zstandard BSD text](https://raw.githubusercontent.com/facebook/zstd/v1.5.7/LICENSE) |
| Dear ImGui 1.93.0, `c1aaac65e896a45f81f47a4d68f9959e0f86c859` | Yes, static core, SDL3 input and SDL_Renderer3 backends | MIT. Keep the copyright and permission notice in source and binary copies. Its compiled units also include stb headers (MIT or public domain) and the embedded ProggyClean and ProggyForever fonts (MIT). Retain their applicable notices as well. | The checkout has the ImGui license and in-source third-party credits. The build copies `LICENSE.imgui.txt` beside `pc_game` and the launcher demo as a build dependency. The rule names only ImGui's top-level license. Check the exact font notices and whether the attributed Japanese glyph table survives the shipped link. [Pin](../tools/tools.lock#L2) · [Notice rule](../tools/pc/configure_pc.py#L1130) · [Font and glyph source](https://github.com/ocornut/imgui/blob/c1aaac65e896a45f81f47a4d68f9959e0f86c859/imgui_draw.cpp) |
| Host GCC runtime (local GCC 15.2.0) and glibc (local 2.43) | libstdc++ and libgcc are static in the launcher link. glibc and libm are system shared libraries. | The GCC-covered runtime files use GPLv3 with the GCC Runtime Library Exception, which permits eligible target code to be conveyed under independent terms. Redistribution of runtime files themselves is separate. If shipping glibc or other system libraries, check the actual files and meet their source and notice terms, including glibc's LGPL terms. | Supplied by the host distribution. The build neither pins these packages nor stages them or their notices. Record the toolchain and runtime packages for any binary deliverable. [GCC runtime terms](https://gcc.gnu.org/onlinedocs/libstdc++/manual/license.html) · [Game link](../tools/pc/configure_pc.py#L1137) |

## Tools on the player's build machine

These tools run on the host. None is linked into `pc_game`. The checkout carries the submodule pins and setup recipes. Upstream Git, downloads, pip and the system package manager supply the actual files. The source-only delivery leaves the local executables and environments out. Repacking any of them would require its own license and dependency inventory. [Setup and tools targets](../Makefile#L218) · [Submodule origins](../.gitmodules) · [Download pins and SHA-256 values](../tools/tools.lock)

| Component | Version or pin and terms | What a redistributor would need to retain or provide |
| --- | --- | --- |
| maspsx | `7686f845a181700534c83c0419183e38aeb3e49c`, MIT | Preserve the copyright and permission text with source or binary copies. It is in the upstream tree. The project's local patch series is tracked separately. |
| asm-differ | `0dd09af8f8008f1f880327cf0aca3b26d2562ea2`, Unlicense | Upstream provides its public-domain declaration and disclaimer. Retain the declaration to document provenance. |
| decomp-permuter | `059609d4aec73eb0650726772954e1ad575825f8`, MIT, with vendored pycparser and PLY 3.10 under BSD-3-Clause at that pin | Keep the MIT and both BSD notices in source copies and supply the BSD notices with any binary materials. All three texts are in the submodule. |
| mkpsxiso and dumpsxiso | `a6b11ea86e67c189137ac50a4066044b3fdb0525`, upstream GPLv2 text | Preserve notices and GPL text for source. A distributed executable needs the applicable GPLv2 corresponding-source arrangements. `make tools` builds locally from the pinned source and copies the tools to `bin/`. |
| mkpsxiso nested dependencies | FLAC `b430c3a58b64b70642ab5c72c36084dd4083d165` (libFLAC BSD-3-Clause, upstream also has GPL, LGPL and documentation terms for other files), ghc filesystem `0e72911ba0f37f3eb883b181b855a5f4eb046ca1` (MIT), miniaudio 0.11.25 at `9634bedb5b5a2ca38c1ee7108a9358a4e233f14d` (Unlicense or MIT-0), ThreadPool `251db61ff3e3c7b16436c9936c53e6f68ff07720` and tinyxml2 `3dcad8e3c38e7091ae3771bf63020027f91715ce` (zlib-style) | Their submodules carry their notices. If repacking the tools, reproduce libFLAC's BSD notice and the MIT notice, preserve the zlib-style source notices, and inventory any additional components in the repack. |
| old-gcc compiler downloads | 0.17 release, GCC 2.6.3 PSX, 2.7.2 PSX, 2.7.2 CDK and 2.8.1 PSX, each SHA-256 pinned. GPLv2-era GCC. | The cached archives list five build-tool executables each and contain no license text or source. Fetch directly from upstream as the guide does. Before mirroring, identify the corresponding source and variant patches for each exact binary, then meet GPL notice and source terms. [Upstream build sources and assets](https://github.com/decompals/old-gcc/tree/0.17) |
| objdiff and objdiff-cli | v3.8.1, independently SHA-256 pinned, MIT or Apache-2.0 | Preserve the selected license and attribution. For a binary mirror, include the dependency notices and any required Apache NOTICE material. The lock downloads upstream executables as individual files. [Upstream license declaration](https://raw.githubusercontent.com/encounter/objdiff/v3.8.1/Cargo.toml) |
| Psy-Q signature reference | `e9e46e7e133ef275a79bfce650924f98edb086bc`, SHA-256 pinned, no license recorded | Keep it as a facts-only reference in ignored `bin/`. The local fetch recipe reaches it during the normal build guide, although the build does not require a signature census. Omit the archive and signature bytes from all release material. [Reference policy](legal.md#never-in-git) · [Fetch target](../Makefile#L230) |
| System packages and Python tooling | Versions of GCC, GNU Make and binutils, CMake, Ninja, pkg-config/pkgconf, Python, chdman and optional desktop libraries come from the host distribution. The guide records the tested platform. Python direct pins are in `requirements.txt`; pip and transitive dependencies resolve at setup. | Install from their distribution. A mirror or offline bundle would need an exact resolved manifest, licenses and applicable source or offer for every package. No system or Python packages are in the checkout. [Host dependencies](building-from-your-disc.md#dependencies) · [Python pins](../requirements.txt) |

Direct Python pins in the reviewed environment include GPL-3.0-only m2c at `708d2d2cb2698f091a92492b328f73b24209f72d`, GPL-2.0-or-later Levenshtein 0.27.5, and Apache-2.0 ninja_syntax 1.7.2 and watchdog 6.0.0. The MIT group is splat64 0.50.0, spimdisasm 1.42.4, rabbitizer 1.16.2, mapfile_parser 2.13.2, PyYAML 6.0.3, toml 0.10.2, pytest 9.1.1, pytest-xdist 3.8.0 and execnet 2.1.2. colorama 0.4.6, cxxfilt 0.3.0 and unicorn 2.1.4 report BSD terms. pyelftools 0.33 is public domain with a separately licensed Construct copy. The NumPy 2.4.4 wheel carries multiple notices in addition to its BSD license. These are tool and test dependencies installed in `.venv/`. For source copies preserve upstream texts and attribution. For a repackaged wheel or environment reproduce the applicable MIT/BSD/Apache notices and honor the GPL distributions' source terms. Audit actual wheel contents and their bundled components if that delivery is ever chosen.

PCSX-Redux and OpenBIOS are comparison tools outside the player build guide. They are not runtime dependencies. Retain the facts-only separation in the legal rules. [Project rules](legal.md#third-party-tools)

## Tracked-file and provenance review

Reviewed the lane6 tree at `51cd6e29641c51c6e563444529422e0c2b486316` before adding the drafts. `git ls-files` listed 3,798 paths. The tracked-file hygiene scan on the claim commit `3153301f5a` exited 0 and printed nothing. The tag needs a fresh check. [Hygiene rules](../tools/check_hygiene.py#L1)

| Path class | Evidence |
| --- | --- |
| Disc, extracted and generated material | `git ls-files disks extract asm assets build expected bin .venv` returned zero paths. `git check-ignore -v` matched all eight directory classes. The current-tree hygiene scan also screens for forbidden extensions, binaries, PS-X EXE headers and numeric data dumps. |
| Deliberate source and metadata | The assembly-path review found nine hand-written `.S` probe sources under `tools/` and two `.inc` macro headers under `include/`. Config holds metadata, symbols and hashes. The one tracked JPG is the exact-path fan-art banner allowed by the legal rules. [Ignore rules](../.gitignore#L1) · [Legal rules](legal.md#how-it-is-enforced) |
| SDK and BIOS | `include/psyq/` contains 11 project headers. The SDK/BIOS path, extension and header-marker review found no tracked vendor binaries or SDK copyright markers. The project documents its headers as implementations from published facts and observed usage. [Legal rules](legal.md#never-in-git) |
| Unlicensed references | Searched the tracked tree for both reference names. The references observed in source, tools and config are the downloader, project-written census code, and symbol metadata documenting its provenance. The unlicensed trees are absent from the six gitlinks and the ignored tool/extraction paths have no tracked entries. This is a provenance and path review. It cannot prove source originality by matching project names. [Reference limits](legal.md#never-in-git) |
| Tracked working material | `git ls-files .team` listed `m7-stgfam5plus5fix-r1-report.md` and its `old-name-grep-after.txt`. Both were added by `6a65057b26` despite the `/.team/` ignore rule. m7-pubaudit1 removed them from the index (`git rm --cached`, no history rewrite), and a hygiene layout rule now refuses any tracked path at or under `.team/` or `handoffs/` and `HANDOFF.md`, files and submodule gitlinks alike (gitlinks since m7-pubaudit1fix1). [Ignore rule](../.gitignore#L59) · [Legal rules](legal.md#how-it-is-enforced) |

### Submodule provenance (m7-pubaudit1)

Every gitlink from `git submodule status --recursive` on the `decomp` tree after the merge of master `b79cf410c5`. URLs are from `.gitmodules` (nested ones from `tools/mkpsxiso/.gitmodules`). The license file is the top-level file present at the pinned commit (`git ls-tree`). "Named" means the tables above name the component and its pin.

| Path | URL | Pinned commit | License file at the pin | Named above |
| --- | --- | --- | --- | --- |
| `tools/maspsx` | `https://github.com/mkst/maspsx` | `7686f845a181700534c83c0419183e38aeb3e49c` | `LICENSE` (MIT) | yes |
| `tools/asm-differ` | `https://github.com/simonlindholm/asm-differ` | `0dd09af8f8008f1f880327cf0aca3b26d2562ea2` | `LICENSE` (Unlicense) | yes |
| `tools/decomp-permuter` | `https://github.com/simonlindholm/decomp-permuter` | `059609d4aec73eb0650726772954e1ad575825f8` | `LICENSE` (MIT) | yes |
| `tools/mkpsxiso` | `https://github.com/Lameguy64/mkpsxiso` | `a6b11ea86e67c189137ac50a4066044b3fdb0525` | `LICENSE.md` (GPLv2) | yes |
| `tools/mkpsxiso/flac` | `https://github.com/xiph/flac` | `b430c3a58b64b70642ab5c72c36084dd4083d165` | `COPYING.Xiph`, `COPYING.GPL`, `COPYING.LGPL`, `COPYING.FDL` | yes |
| `tools/mkpsxiso/ghc` | `https://github.com/gulrak/filesystem` | `0e72911ba0f37f3eb883b181b855a5f4eb046ca1` | `LICENSE` | yes |
| `tools/mkpsxiso/miniaudio` | `https://github.com/mackron/miniaudio` | `9634bedb5b5a2ca38c1ee7108a9358a4e233f14d` | `LICENSE` | yes |
| `tools/mkpsxiso/threadpool` | `https://github.com/log4cplus/ThreadPool` | `251db61ff3e3c7b16436c9936c53e6f68ff07720` | `COPYING` | yes |
| `tools/mkpsxiso/tinyxml2` | `https://github.com/leethomason/tinyxml2` | `3dcad8e3c38e7091ae3771bf63020027f91715ce` | `LICENSE.txt` | yes |
| `tools/libchdr` | `https://github.com/rtissera/libchdr.git` | `93d8c239ff0d4e8d7722985992649fce12d2463b` | `LICENSE.txt` (BSD-3-Clause) | yes |
| `tools/imgui` | `https://github.com/ocornut/imgui.git` | `c1aaac65e896a45f81f47a4d68f9959e0f86c859` | `LICENSE.txt` (MIT) | yes |

All origins are the public upstream repositories; none is `ChrisNonyminus/mml1`, `lab313ru/psx_psyq_signatures` or an SDK reimplementation. No gitlink lacks a license file at its pin.

History content scan (m7-pubaudit1, read-only, MJS job `261202-052640-f0cb5a` at `722ee8e465`): `tools/check_hygiene.py --pre-push` unchanged, fed one line for master `b79cf410c565af1ca6839085970e8d153229d0be` against the zero SHA in a scratch clone with no remotes, so its content rules checked every blob each of the 30,071 commits added or changed. Result: 0 content findings. The 2 layout findings were the two `.team/` files above at master's tip; the untracking commit removes them once merged. No history rewrite was made; the user decides that.

## macOS release packaging (issue #15)

The macOS port has its own release asset: `make dist-macos` (macOS host) builds `build/dist/mml-pc-<version>-macos-arm64.zip`
and its `.sha256`. The zip holds one folder with `Mega Man Legends.app` (the release program `build/pc/release/pc_game`
inside the bundle built by `tools/pc/macos_app.py`, with `Info.plist`, `AppIcon.icns`, `PkgInfo` and an ad-hoc signature when
`codesign` is available), plus `THIRD_PARTY_NOTICES.txt`, `LICENSE` and `README-FIRST.txt`. The version comes from
`DIST_VERSION`/`--version`, else the `v*-macos` tag on HEAD, else `dev-<12-hex commit>`; the zip is deterministic (sorted
members, fixed permissions and timestamps). `--check ARCHIVE` validates the archive and extracted bundle, and
`--check-exe` accepts arm64/universal Mach-O release executables. No game data, disc images or build paths are included.

Apple ld does not write GNU ld's `-Map`; `tools/pc/dist.py` replays the release link with `-Wl,-map,FILE` and requires a
byte-identical result (the relink keeps the `pc_game` basename so LC_UUID matches), then `tools/pc/notices.py --platform
macos` reads the Mach-O link map's `# Object files:` list. It classifies the project archives, static SDL3 (including its
Cocoa/CoreAudio/Metal framework backends), libchdr and its LZMA/miniz/Zstandard codecs, and Dear ImGui from the pinned
sources exactly as on Linux; Apple's system stubs and frameworks (`*.tbd`, `libSystem`, `libc++`, Cocoa, CoreAudio, Metal)
are listed as system libraries provided by macOS and are not shipped. There is no glibc, GCC runtime or MinGW-w64 section
on macOS, and any unknown archive or non-system dylib fails closed. The macOS notices also reproduce AMD's MIT copyright
and permission notice for the FSR 1 EASU/RCAS algorithm used by the project's own MSL implementation
(`src/pc/gpu/metal/upscaler.metal`; no AMD file is fetched, copied or committed). Architecture: the release binary is arm64
(or universal arm64/x86-64); foreign architectures and non-Mach-O executables are refused.

Code signing is verified when `codesign` is present, but public distribution still requires Apple Developer ID signing,
hardened runtime, a secure timestamp and notarization plus stapling by the release owner (no keys, certificates or
notarization profiles are stored in the repository; steps in [Playing on macOS](playing-macos.md)). A local/ad-hoc build
runs without notarization. Tests use a tiny clang-compiled Mach-O stub and throwaway bundle (`tests/test_pc_macos_dist.py`),
never game data.

## Follow-up tasks before publishing

| Where | Finding | Smallest follow-up |
| --- | --- | --- |
| [Default fetch](../tools/fetch.py) · [Unlicensed archive pin](../tools/tools.lock#L47) | `make tools` fetches the facts-only signature reference on the player path. | **Closed (m7-psyqoptin1).** `test_default_fetch_skips_psyq_sigs_url` verifies the default skip; `test_census_fetch_requests_psyq_sigs_url` verifies opt-in and lock maintenance; `test_census_fetch_refuses_wrong_sha256` checks rejection. Fresh-clone proof at `47735fc78e9dfef0f6e046c0d63ea546050fd6d2`: empty `bin/` → `make tools` exit 0, listing has no `psyq-sigs` → `make` exit 0 → `make pc-check` exit 0. Census tools retain the unchanged archive pin via `make tools-census`. |
| [Zstandard amalgamation notice](https://github.com/rtissera/libchdr/blob/93d8c239ff0d4e8d7722985992649fce12d2463b/deps/zstd-1.5.7/zstddeclib.c#L14) | The bundled source refers to license files absent from its directory. The source-only Git checkout points to that submodule. | **Closed for binaries (m7-relpack1).** `tools/tools.lock` pins Zstandard v1.5.7's BSD `LICENSE` (`zstd-license`, sha256 `70552664…c381c9d8`), and the generated notices reproduce it as the selected option. A source bundle (not planned) would still need the submodule, which is an upstream pin, to carry the text. |
| [ImGui notice staging](../tools/pc/configure_pc.py#L1130) · [SDL notice install](https://github.com/libsdl-org/SDL/blob/release-3.4.16/CMakeLists.txt#L4287) | No complete binary notice set existed. The ImGui rule covers one license, the SDL install stages only its main notice, and the libchdr build staged no notices. | **Closed (m7-relpack1).** `tools/pc/notices.py` builds the full set from the exact static link and `make dist-linux` ships it as `THIRD_PARTY_NOTICES.txt`. Evidence: [Binary delivery](#binary-delivery-12-01). |
| [Cache and fetch configuration](../tools/tools.lock) | Local old-gcc and objdiff downloads lack accompanying notice bundles. They are supplied upstream, outside the source checkout. | Keep direct upstream downloads. Any proposal to mirror them needs the corresponding-source and binary notice audit above first. |
| [Team ignore rule](../.gitignore#L59) · [Current-tree hygiene scope](../tools/check_hygiene.py#L1) | Two task artifacts are already tracked. The passing tip scan does not inspect all ancestor blobs or recurse into the third-party origins. | **Closed (m7-pubaudit1, rule completed by m7-pubaudit1fix1).** Both paths untracked and refused by a hygiene layout rule that also covers gitlinks (a submodule at or under `.team`/`handoffs`, or named `HANDOFF.md`; synthetic tests for `--staged`, `--all` and tip-only `--pre-push`); the full master history passed the pre-push content checks (0 findings); all 11 gitlinks are public upstreams with a license file at their pin. Evidence: [Submodule provenance](#submodule-provenance-m7-pubaudit1). |

The audit recommends tagging the source checkout once the release gates are met. The user decided on binary delivery on 2026-12-01 (private releases). Its contents and notice check follow.

## Binary delivery (12-01)

The decision is two private GitHub releases, **1.0 Linux** and **1.0 Windows**, from master (user, 2026-12-01). This section has m7-relpack1's evidence from a local build of the `decomp` lane, made before the release revision. Rerun every line at the tag.

**Exact static link.** `tools/pc/dist.py` replays `pc_game`'s link with `-Wl,-Map`. The relinked file was byte-identical to `build/pc/pc_game` (25,356,232 bytes). Archive members the map lists:

| Archive | Members | Notice component |
| --- | --- | --- |
| `libSDL3.a` (SDL 3.4.16) | 276 | SDL zlib, HIDAPI (BSD option), yuv2rgb (BSD-3), stb_image (MIT option), and 52 further notice blocks from the linked members' sources and their project headers: X11 keysym table, xsettings/EDID (Red Hat), Valve controller lists, dlmalloc and qsort, SDL_gfx rotate, Khronos Vulkan headers (Apache-2.0, text added), the generated code of 23 Wayland protocols, … |
| `libchdr-static.a` | 14 | libchdr BSD-3, dr_flac (Unlicense / MIT-0) |
| `libchdr-lzma.a`, `libminiz.a`, `libzstd.a` | 1 each | LZMA SDK public domain; miniz MIT + Unlicense statement; Zstandard BSD (pinned text) |
| `libimgui.a` (6 objects: core, draw, tables, widgets, SDL3 and SDL_Renderer3 backends) | 6 | ImGui MIT; imstb_rectpack/textedit/truetype (MIT option); ProggyClean and ProggyForever fonts (MIT). `GetGlyphRangesJapanese` (the CC BY 4.0 kanji list) is not in the binary (`nm`): no attribution needed. |
| `libstdc++.a`, `libgcc_eh.a` (GCC 15.2.0) | 92, 2 | GPLv3 + GCC Runtime Library Exception (text from the compiler's copyright file) |
| `libc_nonshared.a` (`atexit.oS`) and the glibc start files | 1 | LGPL-2.1+ with the link exception. The notice uses the standalone paragraph in the host's `libc6` copyright when present. For older layouts, including Ubuntu 24.04, it uses the SHA-256-verified header from glibc 2.39's `stdlib/atexit.c` (`bin/glibc-link-exception`). This is the linked archive member's source, and its exception also appears in the x86-64 start file. `libc.so.6`, `libm.so.6` and `ld-linux-x86-64.so.2` are the player's system libraries (`readelf -d`: the only `NEEDED` entries). [Pinned source](https://github.com/bminor/glibc/blob/ef321e23c20eebc6d6fb4044425c00e6df27b05f/stdlib/atexit.c) · [Start file](https://github.com/bminor/glibc/blob/ef321e23c20eebc6d6fb4044425c00e6df27b05f/sysdeps/x86_64/start.S) |
| project archives `libgame/libpcovl/libpcrt/libpcsdl/libpcstubs.a` | 139 | the project's MIT `LICENSE` (shipped beside the notices) |

An archive in the map that no component claims makes the generator refuse. A lost licence marker in a pinned source also refuses. The notice text cannot drift silently. Nothing in the archive is game data. `pc_game` embeds no disc bytes, and the launcher banner is the project's own fan art.

**Archive check.** m7-relpack1's `make dist-linux` run on its lane tip wrote 4 files (the task report has the member list and sha256s): `pc_game` (0755), `LICENSE`, `README-FIRST.txt` and `THIRD_PARTY_NOTICES.txt` (1,783 lines). The allow-list check passed. The folder unpacked under `~/.cache/mml-tmp/relpack1` passed two runs:

- the `boot-title` milestone replayed by `tools/pc/release_check.py --config <one entry> --program <unpacked>/pc_game` (title at pass 300, PASS);
- `./pc_game --play --headless --frames 2 --card1-scratch --chd …` from the unpacked folder with a fresh `HOME` (exit 0, `frames 2 reached`, new `config.ini`).

`strace` showed that the only checkout paths the player run opened were the disc image it was given and that image's folder. No repo file is needed beside `pc_game`.

**Findings (both resolved; user rulings 2026-12-01, m7-relpath1).**

| Finding | Effect | Choices | Resolution |
| --- | --- | --- | --- |
| The binary needs **glibc 2.43** (`acosf`, `asinf`, `atan2f`, `log10f` and `sqrtf` bind to `GLIBC_2.43`, and C23 `strtol`/`sscanf` to 2.38) because it is built on Ubuntu 26.04 | It does not start on older systems such as Ubuntu 24.04 (glibc 2.39) | (a) Ship as is and say so (the README names the minimum). (b) Build the release in a container with an older glibc, then check that the PC suites still pass there. (c) Pin older symbol versions in the link. | **Resolved: RP-Q1 (a).** Shipped as is for the private 1.0. `README-FIRST.txt` says: "Linux on x86-64 with glibc 2.43 or newer, e.g. Ubuntu 26.04 or newer" (the version read from the binary by `tools/pc/dist.py`, the example from its `GLIBC_EXAMPLES`). An older-glibc build ((b) or (c)) is a post-1.0 idea only. |
| `pc_game` embeds the build checkout path (`PC_REPO_ROOT`, for example `/home/<user>/<checkout>`) in its developer defaults and messages | The builder's user name appears in a binary that goes to the release page. Player mode does not use it. | (a) Build the release from a neutral path such as `/build/mml1`. (b) Make `PC_REPO_ROOT` a developer-only setting in a release build (PC build change). | **Resolved: RP-Q2 (b).** `make dist-linux` ships `build/pc/release/pc_game` (`tools/pc/configure_pc.py` `PCGAME_RELEASE`): pc_game's own sources compiled with `-DPC_RELEASE` and no `PC_REPO_ROOT`, linked with `--strip-debug` (the debug info's `DW_AT_comp_dir` is the checkout). Its developer options find their root at start-up (the executable's folder). The check: `tools/pc/dist.py` refuses when the binary, or any archive member, holds the checkout's root or the builder's home directory (read at run time, never hard-coded; `tests/test_pc_dist.py`). On 2026-12-01 it printed `dist: path check: build/pc/release/pc_game holds none of 2 build path(s) (checkout root, home)`; the developer `build/pc/pc_game` holds each 4 times. **Windows (m7-relpath1fix1):** the same for the binary M11 packages: `tools/pc/win/configure_win.py` builds `build/win/release/pc_game.exe` (its own objects and the launcher in `obj-release/` with `-DPC_RELEASE` and no `PC_REPO_ROOT`, linked by `linkxx_release` with `--strip-debug`); its root is its folder (`pc_win_data_root`, a drive-letter path) or `--data-root`. `tools/pc/dist.py --check-exe EXE` (ELF or PE, UTF-8 and UTF-16LE; m7-winpack2's zip calls it) printed on 2026-12-01 `dist: path check: build/win/release/pc_game.exe (PE) holds none of 2 build path(s)`; the developer `build/win/pc_game.exe` is refused (it holds the checkout path). On the Windows PC the release exe in `C:\MML1\mml-relpath1fix1\release`, run from the parent folder with no root or disc option, printed `pc_game: data root: C:/MML1/mml-relpath1fix1/release` and wrote its `--ramhash` and `--dump-frame 300` files into `release\build`, both byte-identical to Linux's (`run_remote.py --release`). |

**libdecor (m7-reldecor1, 2026-12-05).** The user's check of the tag candidate e0caf90bed found no title bar on GNOME/Wayland. Its
SDL3 was built in the MJS image without `libdecor-0-dev`, and SDL's configure step dropped libdecor silently (`SDL_WAYLAND_LIBDECOR
(Wanted: ON): OFF`; the program's `.note.dlopen` listed no `libdecor-0.so.0`, the developer build's did). The image now installs the
package, `tools/pc/build_sdl3.py` refuses a desktop SDL3 without it, and `tools/pc/dist.py` refuses a Linux program whose dlopen
notes lack `libdecor-0.so.0` (`tests/test_pc_libdecor.py`). Notices: libdecor is MIT (Expat; Debian's `libdecor-0-0` copyright).
SDL only loads the player's system copy at run time (`dlopen`); no libdecor code is linked or shipped, and the build compiles only
against its header's declarations, as with the dlopen'ed X11 and Wayland client libraries, so `THIRD_PARTY_NOTICES.txt` needs no
libdecor entry (the link map, which `tools/pc/notices.py` follows, has no libdecor archive).

**libusb (m7-rellibusb1, 2026-12-06; after the 1.0 tag, user RELDECOR1-Q1 "libusb post-tag").** The same gap for libusb: the
1.0 release's SDL3 was built in the MJS image without `libusb-1.0-0-dev` (`SDL_HIDAPI_LIBUSB (Wanted: ON): OFF`; no
`libusb-1.0.so.0` in its `.note.dlopen`, the developer build has it), so SDL's HIDAPI could not drive USB pads through libusb.
The image now installs the package, `tools/pc/build_sdl3.py` refuses a desktop SDL3 without it (`SDL_HIDAPI_LIBUSB` and
`SDL_HIDAPI_LIBUSB_SHARED` ON), and `tools/pc/dist.py` refuses a Linux program whose dlopen notes lack `libusb-1.0.so.0`
(`tests/test_pc_libusb.py`). Notices: libusb is LGPL-2.1-or-later. SDL builds it shared-only (`SDL_HIDAPI_LIBUSB_SHARED`: it
`dlopen`s the player's system `libusb-1.0.so.0` at run time and compiles only against `<libusb.h>` declarations); no libusb code
is linked or shipped and the link map has no libusb archive, so `THIRD_PARTY_NOTICES.txt` needs no libusb entry, as for
libdecor. A build that linked libusb statically would need one (and LGPL relinking terms): `build_sdl3.py` refuses that build.

## Release procedure

Assets come from the release revision on master. The tag checklist ([Release checklist](building-from-your-disc.md#release-checklist)) must be green at that revision first.

1. [x] Choose the revision: master, clean tree, all gates green. The Linux and Windows releases may use the same commit, or Windows may use a later one.
2. [x] Tag it locally: `git tag -a v1.0-linux -m "Mega Man Legends PC 1.0 (Linux)"`, and `v1.0-windows` for the Windows revision.
3. [x] Linux asset: on the tagged tree, `make tools` (the pinned licence texts), then `make dist-linux`. The version comes from the tag (`1.0`), giving `build/dist/mml-pc-1.0-linux-x86_64.tar.gz` and its `.sha256`. Keep the printed member list and sha256 for the release notes. Do not accept a `-dirty` or `dev-` name. (The glibc and checkout-path findings above are resolved: RP-Q1 (a) and RP-Q2 (b), m7-relpath1, 2026-12-01.)
4. [x] Linux proof: unpack the archive into a fresh folder outside the checkout and run the README's headless command against the unpacked `Mega Man Legends` with a fresh `HOME`, as above. Then the `boot-title` replay: write that one manifest entry to a file (for example `config/local/boot-title.yaml`, `version: 1` and a `milestones` list holding only the `boot-title` entry of `config/release_milestones.yaml`) and run `.venv/bin/python tools/pc/release_check.py --no-build --config <that file> --program "<unpacked>/Mega Man Legends"`. Since m7-relproc1 no workaround is needed: the stage set-up charge applies only the charged entries whose ids that file has (it prints which, F1), and the run folder and cards of a release program lie under `<unpacked>/build/`, where it may write (F2; the evidence line prints the path).
5. [x] Windows asset: in a fresh clone, first install the cross toolchain once: `tools/pc/win/mingw_install.sh bin/mingw-w64` (no root; [pc-windows.md](pc-windows.md)). Then `make dist-windows` (m7-winpack2) on the `v1.0-windows` revision. It uses the same allow-list idea, and its notices come from `tools/pc/notices.py --platform windows --map <pc_game.exe map>`.
5b. [x] Windows proof, as an MJS job on the Windows host (never a direct ssh run; user 2026-12-01): `.venv/bin/python tools/pc/win/run_remote.py --dir 'C:\MML1\mml-release' --zip build/dist/mml-pc-1.0-windows-x86_64.zip --linux "<unpacked Linux>/Mega Man Legends"`. One native Windows step unpacks the zip with `Expand-Archive` as a player would, puts the disc at `disks\us\` beside `Mega Man Legends.exe`, runs the README's headless command (`frames 2 reached`) and a 300-pass `--ramhash`, which must equal the hash the unpacked Linux program writes for the same options. It prints `run_remote: zip hash vs Linux: IDENTICAL (--frames 300)` and `run_remote: all passed`; keep the printed MJS ID for the release notes' evidence. The route replays of the zip's exe (`tools/pc/win/release_replay.py windows --zip`, m7-winproof1) are a further check once that task is merged.
6. [x] Release notes: [release-notes-1.0.md](release-notes-1.0.md). Fill the revision and date, then use the shared body plus the Linux or Windows section as each release's description.
7. [x] **Upload: done by the orchestrator, and only when the user says so.** Push the tags (`git push origin v1.0-linux v1.0-windows`), create the two releases "1.0 Linux" and "1.0 Windows" on the private repository, and attach each archive with its `.sha256`. Without the GitHub CLI `gh`, the repository's web page (Releases, "Draft a new release") or the REST API (`POST /repos/{owner}/{repo}/releases`, then each asset to its `upload_url`) does the same. No task uploads anything on its own initiative.

**Done for 1.0 (2026-12-05 22:35).** Tags `v1.0-linux` and `v1.0-windows`, both on `65e4041ccf9e67f7a5172598ca3e1e6cb7bd7a77`, pushed; the two private GitHub releases "1.0 Linux" and "1.0 Windows" created with `gh` by the orchestrator. Assets: `mml-pc-1.0-linux-x86_64.tar.gz` sha256 `9936a6556977a8b855792edb41af27c3d1be324ea3b589cdeafafc87d05f4007`, `mml-pc-1.0-windows-x86_64.zip` sha256 `d6ba7fa369abc38abe5af380bac60bbccc77151e3d98324a56e3738cb10d1820`, each with its `.sha256`; the orchestrator downloaded both again from the releases and verified them. [Release notes](release-notes-1.0.md).

### Rehearsal (m7-relrehearse1)

Rehearsal of steps 1-6 on 2026-12-02, master `ca63dca0a1963b5d5d67fcff808e2178f7e226fd`, in a scratch clone built by the
[build guide](building-from-your-disc.md) (`make setup`, `tools`, the CHD link, `extract`, `make`). The tags `v1.0-linux` and
`v1.0-windows` were made in the clone only. Nothing was pushed or uploaded. `make dist-linux` and `make dist-windows` ran
locally (user ruling WP-Q1 (a) + WP-Q1b, 2026-12-02). Windows runs went through MJS. The checkboxes above were left unticked for the
real release (ticked when it was done, 2026-12-05). Findings F1-F7 are in [hard-m7-relrehearse1.md](hard/hard-m7-relrehearse1.md).

| Step | Result |
| --- | --- |
| 3 Linux asset | `mml-pc-1.0-linux-x86_64.tar.gz`, 4,369,427 B, sha256 `5d8489798869774fc4a1071285ae92bdf5175f569ce16f7a3c33a17c6b07bff5` (`sha256sum -c` OK). Four members: `pc_game`, `LICENSE`, `README-FIRST.txt`, `THIRD_PARTY_NOTICES.txt` (1,783 lines). Version `1.0` from the tag, no `-dirty`/`dev-`. Path check clean. |
| 4 Linux proof | The README headless command with a fresh `HOME` printed `frames 2 reached` (exit 0) and wrote a new `config.ini`. `dist.py --check-exe` was clean. The `boot-title` replay passed only after two workarounds (F1, F2). |
| 5 Windows asset | `mml-pc-1.0-windows-x86_64.zip`, 11,376,551 B, sha256 `f9b45ee7bd06c962371b9107c0ad30f34febbb521d2cb4a500233229dec6d02e`. Four members, notices 2,147 lines. `--check-exe` REFUSED the shipped developer exe (F3, folded into m7-winproof1). |
| 5 Windows proof | MJS `261202-081257-6c7f70`, `C:\MML1\mml-relrehearse1`: `Expand-Archive`, then the README headless command (`frames 2 reached`). A 300-frame `--ramhash` matched the unpacked Linux `pc_game` byte for byte (F4: no `run_remote.py` mode for this). |
| Suites at REV | MJS `261202-080236-8cd35b` (`make check; make pc-check; make pc-test`) exit 0. MJS `261202-080241-cff454` (`make check; make pc-san-test`) `pc-san: PASS (25 programs, 12 negative controls ...)`. MJS `261202-080247-8d053f` (`make check; make release-check`) `PASS (373/373 milestones; ... stage set-up charge on, 66 charged entries)`. |
| 6 Release notes | Placeholders filled in the task report only. One stale sentence was found (F7). |
