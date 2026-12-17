# Building and playing on macOS

This guide covers the native macOS port (Apple silicon, arm64): prerequisites, the no-game-bytes PS1 metadata
snapshot, the macOS build, first run and the launcher, config and memory cards, the `.app` bundle, the release
package, troubleshooting, and what still has to run on Linux. The launcher pages, config keys and default controls
are described in [Playing on Linux](playing.md) and apply to macOS too; the macOS-specific player paths and backups
are in [Playing on macOS](playing-macos.md).

**This repository contains no game data, disc image or assets.** You need your own NTSC-U *Mega Man Legends* disc
image (SLUS-00603) as a CHD or BIN/CUE. Other regions and revisions are not supported. The game opens the image
read-only. See [Legal and hygiene rules](legal.md).

## Current state on this branch

- `config/ps1_metadata.us.json` (about 1.8 MiB, no game bytes) is committed in this tree; regenerate it only when
  units, symbols, overlays or tiers change (below).
- `make mac` passes `--metadata config/ps1_metadata.us.json` automatically when that snapshot file exists
  (`MAC_METADATA=...` overrides the path). Without the snapshot it falls back to the matching-tree ELF path
  (`build/us/main.elf`, overlay ELF/payload files, `objdiff.json` and splat link scripts). With the snapshot
  present, no Linux matching build tree is needed.
- `make mac-app` and `make dist-macos` depend on `make mac`, so they use the same metadata snapshot when present.
  You can also run `tools/pc/macos_app.py` or `tools/pc/dist.py --platform macos` directly after a build.
- First playability/parity evidence on macOS: [macOS parity report](pc-macos-parity.md).

## Prerequisites

On the Mac (Apple silicon; the packaged release is arm64, minimum macOS 11.0 according to the bundle's
`LSMinimumSystemVersion`):

- **Xcode Command Line Tools**: `xcode-select --install` supplies Apple `clang`/`clang++`, `make`, `codesign`,
  `iconutil`, `plutil` and the notarization tools. A full Xcode installation also works. The PC build uses Apple
  clang and system `libc++`, not GCC.
- **CMake 3.25 or newer** and **Ninja** (CMake configures SDL3, libchdr and `mkpsxiso`; the PC build uses Ninja;
  `configure_pc.py` passes `--fresh` to CMake, so CMake 3.24+ is needed by the SDL3 step).
- **pkg-config**, **Git**, and a **Python 3.14** with `venv` and `pip` (python.org or Homebrew; `python@3.14` is
  keg-only on Homebrew, so use its `python3.14` path if system `python3` is 3.9). Python 3.12+ is untested for the
  project; the Linux guide records Python 3.14 as the tested version.
- **Bash 4 or newer** only if you run `make setup`: `tools/maspsx-patch.sh` uses `mapfile`, which macOS's `/bin/bash`
  3.2 lacks. Homebrew `bash` on `PATH` works. The PC build does not need the maspsx patch; you can instead
  initialize the required submodules and venv manually (below).
- Internet access for the pinned submodules, pinned Python packages and the pinned SDL3 source; allow several GB
  for dependencies and the build. No system SDL3, libchdr, zlib or zstd package is needed: SDL3 is built static from
  the pinned source and libchdr (with its bundled codecs) is built from the pinned `tools/libchdr` submodule by the
  host compiler. No MIPS binutils, GCC, X11/Wayland or ALSA packages are needed on the Mac.
- **Your own US disc image**: CHD (supported by libchdr v0.3.0: `cdlz`, `cdzl`, `cdfl`, CD 2448-byte frames; not
  cooked or parent-dependent CHDs) or BIN/CUE. A CUE must name its BIN and describe one `MODE2/2352` track starting
  at `INDEX 01 00:00:00`; keep the BIN beside the CUE.

For example, with Homebrew (adjust `/opt/homebrew` if Homebrew is elsewhere):

```sh
xcode-select --install          # if the Command Line Tools are not installed yet
brew install cmake ninja pkg-config python@3.14 git bash
```

## Get the source, Python environment and pinned sources

Clone the repository (or use your worktree) and change into it.

Either run setup, which creates the local Python environment, initializes the pinned submodules, applies the
matching-only maspsx patches and installs the project hooks:

```sh
make setup VENV_PYTHON=/opt/homebrew/bin/python3.14
```

or, without `make setup`, do the PC-relevant parts by hand:

```sh
git submodule update --init --recursive
/opt/homebrew/bin/python3.14 -m venv .venv
.venv/bin/python -m pip install -q --upgrade pip
.venv/bin/python -m pip install -q -r requirements.txt
```

Run project Python as `.venv/bin/python`; do not rely on the macOS system `python3` (3.9). Then fetch the pinned
sources:

```sh
make tools
```

`make tools` downloads the pinned tools (the old PS1 GCC compilers, objdiff, SDL3 source, notice texts) and builds
`dumpsxiso`/`mkpsxiso`. The macOS PC build uses the pinned SDL3 source in `bin/sdl3-src` and the pinned
`tools/libchdr` and `tools/imgui` submodules; the old GCC, objdiff and image tools are matching-build inputs and are
unused on macOS. If your `python3` on `PATH` is still system 3.9, either run `.venv/bin/python tools/fetch.py`
instead or put Python 3.14 first on `PATH`; `fetch.py` needs Python 3.12+ for its tar extraction filter.

## Regenerating the PS1 metadata snapshot (Linux/Docker)

The PC build needs symbol names/addresses, overlay windows and tags, data-symbol slots, aliases, the unit/source
mapping and function tiers. On Linux these come from the PS1 matching build (`build/us/main.elf`, overlay ELF/.bin
files, `objdiff.json` and splat's linker scripts). A Mac cannot run that matching build, so the build reads the
committed, deterministic JSON snapshot instead. The snapshot contains **only metadata, no game bytes or code/data
words**; [pc-metadata.md](pc-metadata.md) documents its schema and validation. If you only want to play or build the
PC port, skip this section: `config/ps1_metadata.us.json` is already in the tree.

To regenerate it on an x86-64 Linux host or Docker container with your own disc image (follow the full
[Linux build guide](building-from-your-disc.md) to install dependencies and extract the disc), run:

```sh
make setup
make tools
# put your disc image at disks/us/MEGAMAN_LEGENDS.chd and run:
make extract
make
make expected
.venv/bin/python tools/pc/ps1_metadata.py --build-dir build/us --out config/ps1_metadata.us.json
```

For a BIN/CUE, place `MML.bin` and `MML.cue` in `disks/us/` and use
`make -o disks/us/MML.bin extract`, as in the Linux guide. `make expected` creates `objdiff.json`; the extractor
validates the snapshot with the loader's strict schema and refuses inconsistent input. Do not commit the disc,
extracted files, `build/us`, `expected`, `asm/` or any ELF/payload/bin; copy or commit **only**
`config/ps1_metadata.us.json`:

```sh
git add config/ps1_metadata.us.json
git commit -m '[pc] commit PS1 metadata snapshot'   # if you maintain the branch
```

Copy that one file into the same path in the macOS checkout if the snapshot was generated elsewhere. Keep it up to
date when units, symbols or tiers change: a stale snapshot is reported by `configure_pc.py`.

## Build on macOS

With the snapshot in `config/ps1_metadata.us.json` and the pinned sources fetched, configure and build directly:

```sh
.venv/bin/python tools/pc/configure_pc.py --metadata config/ps1_metadata.us.json
nice -n 19 ninja -f build/pc/build.ninja -j16
```

`configure_pc.py` detects Darwin (or pass `--platform darwin`) and writes `build/pc/build.ninja` for Apple
`clang`/`clang++` (`CC`/`CXX` override the compilers). The Darwin branch drops Linux-only flags and linker scripts,
uses Mach-O `-Wl,-dead_strip`/`-Wl,-S`, links `syms.o` or `arena_macho.o` with the `macho_arena.py` layout check,
and omits the Linux-only `pc_functest`, `pc_desktop_entry` and desktop-install steps. With `--metadata`, no
`build/us/main.elf`, overlay ELF/payload, `objdiff.json` or splat link script is read; the PC sources are still
compiled natively.

Ninja builds, from pinned sources and the host toolchain:

- `tools/libchdr` and its bundled LZMA/miniz/Zstandard codecs into `build/pc/chdr` (no system libraries);
- static SDL3 3.4.16 from `bin/sdl3-src` via CMake + Ninja into `build/pc/sdl3/install`, with Cocoa video,
  CoreAudio, Metal/OpenGL renderer backends and Apple frameworks (first time takes minutes; no system SDL3);
- Dear ImGui with Apple `clang++` and system `libc++` for the launcher;
- the PC archives, generated data symbols, test programs that exist on Darwin, and both game programs:
  `build/pc/pc_game` (development) and `build/pc/release/pc_game` (release, no checkout path baked in).

The build uses the same fixed 16-job cap in the Makefile; `-j16` or lower is recommended. Re-run
`configure_pc.py --metadata ...` after changing the snapshot, config or sources that affect the Ninja graph; Ninja
reuses unchanged outputs. To force a clean PC build, remove `build/pc` (the next build rebuilds SDL3 too) or
remove `build/pc/obj*` and the archives to keep SDL3. `ninja -f build/pc/build.ninja libs` builds the archives and
symbols without SDL3.

`make mac` (and `make pc` on macOS) runs the same configure-and-Ninja steps, passing `--metadata
config/ps1_metadata.us.json` automatically when that snapshot is present; otherwise it uses the matching build
tree (`build/us/main.elf` etc.). The explicit command above is equivalent when the snapshot path is custom. The
Linux/Windows build paths are unchanged.

### Architectures and the universal build (issue #24)

The macOS build is architecture-selectable; `make mac` remains **arm64 by default**, so existing arm64
builds and the 1.0/software path are unchanged:

```sh
make mac                          # arm64, build/pc
make mac MAC_ARCH=x86_64          # Intel slice, build/pc-x86_64
make mac MAC_ARCH=universal       # universal arm64+x86_64, build/pc-universal (lipo, no app bundle)
make mac-universal                # universal build plus build/pc-universal/Mega Man Legends.app
make mac-app MAC_ARCH=universal   # the same app bundle (build/pc-universal/Mega Man Legends.app)
```

`MAC_ARCH` accepts `arm64`, `x86_64` or `universal`; `MAC_ARCHS` is the list-spelling alias
(`MAC_ARCHS='arm64 x86_64'` or `MAC_ARCHS=universal`). The equivalent direct options are
`.venv/bin/python tools/pc/configure_pc.py --arch arm64|x86_64|universal` (with `--platform darwin` when
cross-generating). `make mac`/`make mac-app`/`make dist-macos` use the selected architecture and its build tree:
`build/pc` for arm64 (the existing default), `build/pc-x86_64` for x86_64, and `build/pc-universal` for
universal (with clean per-architecture slice trees under `build/pc-universal/arm64/` and
`build/pc-universal/x86_64/`). `configure_pc.py --arch universal` writes a top-level
`build/pc-universal/build.ninja` that `subninja`s both slices, so no object, static library, SDL3, libchdr or
Dear ImGui build ever mixes architectures.

Each architecture is built with Apple `clang`/`clang++`/Objective-C++ and `-arch arm64` or `-arch x86_64` plus
`-mmacosx-version-min=11.0` on every object and link (C, C++, Objective-C++, the host runtime, launcher,
ImGui, `pc_game`, its release variant and every test program); the arena assembly (`tools/pc/arena_macho.S`)
and generated `syms.s` use the same target and the Mach-O arena checks handle thin and fat images. Static
SDL3 (`tools/pc/build_sdl3.py --arch <slice> --deployment-target 11.0`) and libchdr
(`tools/pc/build_libchdr.py --arch <slice> --deployment-target 11.0`) are configured with
`CMAKE_OSX_ARCHITECTURES` and `CMAKE_OSX_DEPLOYMENT_TARGET=11.0` into their own slice directories; Dear ImGui
is compiled per slice into `libimgui.a`. Metal shaders are compiled per slice with the same
`tools/pc/build_metal_shader.py` (`xcrun metal -mmacosx-version-min=11.0`, producing an architecture-independent
`MTLB` metallib, not a thin Mach-O); the top-level universal tree copies the metallib beside the universal
executables. `lipo -create` combines every thin executable and static archive into `build/pc-universal/` and
the universal link check reruns `tools/pc/macho_arena.py` on both slices of every executable. Linux and Windows
generation ignore `--arch` and keep their existing output byte for byte.

Local validation on an Apple-silicon host can inspect the slices with
`lipo -info build/pc-universal/pc_game`, `otool -l build/pc-universal/pc_game | grep -E 'arch|minos'` (minos
11.0 in both slices), `codesign --verify --deep --strict "build/pc-universal/Mega Man Legends.app"` and a bounded
arm64 smoke. An x86_64 slice can run under Rosetta (`arch -x86_64 build/pc-universal/pc_game ...`) when Rosetta
is installed, which exercises the x86_64 code and Metal translation but **not an Intel GPU**: real Intel/MetalFX
runtime behaviour cannot be validated on an Apple-silicon host; the Intel MetalFX grey-out and R1 scale cap
are covered by the pure-C policy tests with mocked devices, and by the Metal-side query under the current
device.

## First run and the launcher

Run the built program with no arguments from any directory:

```sh
/path/to/MML1/build/pc/pc_game
```

The launcher opens (800×660; resizable). Choose your disc under **Disc** (the native macOS file picker, or the
built-in browser if the picker is unavailable), or pick a recent image. **Start** becomes available when the image
is recognised as the NTSC-U SLUS-00603 executable; selecting it saves the absolute disc path to the config and
starts the game. The launcher pages are **Disc**, **Display**, **Audio**, **Controls**, **Memory cards** and
**Advanced**; Tab/Enter or a gamepad's directional pad and confirm button navigate. Close a native file picker
before returning to the launcher. Quit, Escape and the window close control leave the config file as it was.

For one run without changing the configured disc:

```sh
/path/to/MML1/build/pc/pc_game --play --chd /path/to/MEGAMAN_LEGENDS.chd
# Or: --play --cue /path/to/MML.cue
```

`--chd`/`--cue` override `[game] disc`. An explicit `--chd` or `--cue` starts directly unless `--launcher` is also
given; `--launcher` forces the launcher, and `--no-launcher` starts directly with the configured disc. With
**Skip launcher on startup** enabled, hold Shift at launch or pass `--launcher` to force the launcher. With no disc
configured, the first-run message names the config file and how to set `disc=` or pass `--chd`/`--cue`. A bounded
headless startup check (no window or audio device, scratch card, leaves your card untouched) is:

```sh
/path/to/MML1/build/pc/pc_game --play --headless --frames 2 --card1-scratch \
  --chd /path/to/MEGAMAN_LEGENDS.chd
```

At the title, press Return (Start), use the arrow keys to choose New Game and Z (Cross) to confirm. Return skips the
opening scene; in the first ruin Z advances Roll's tutorial messages. Default controls: arrows move, Z is Cross,
X is Circle, A is Square, S is Triangle, Q/W are L1/R1, 1/2 are L2/R2, Right Shift is Select, and Return or keypad
Enter is Start. Bindings can be changed on the launcher's **Controls** page or in `[keyboard]`/`[gamepad]`
(see [Playing on Linux](playing.md#controls)). **F11 toggles fullscreen** (as does `[game] fullscreen=true` or
`--fullscreen` at start). **Escape closes the game window and quits** (exit 0, with `pc_game: window closed` when
run from a terminal); closing the window does the same. Escape and F11 are reserved for the window and cannot be
bound to a game button.

The macOS bundle has its own `AppIcon.icns` and bundle identity (`org.mml1.MegaManLegends`); macOS has no XDG
desktop entry, and `pc_game --install-desktop` / `make install-desktop` are Linux-only (the macOS build prints a
Linux-only message and exits 2).

## Config, memory cards and backups

On macOS the player files live in the standard Application Support folder:

- Config: `~/Library/Application Support/Mega Man Legends PC/config.ini`
- Card 1: `~/Library/Application Support/Mega Man Legends PC/card1.mcd`
- Card 2 (when enabled): `~/Library/Application Support/Mega Man Legends PC/card2.mcd`

The config directory is created when you first save settings from the launcher or start directly; a blank
131,072-byte card is created when a persistent card is first opened. Card 2 is disabled by default. Relative
`disc=` and card paths in the config resolve from the config directory, so they stay inside Application Support.

An **absolute** `XDG_CONFIG_HOME` or `XDG_DATA_HOME` overrides its own default root on macOS too, keeping the Linux
layout (`$XDG_CONFIG_HOME/mml-pc/config.ini`, `$XDG_DATA_HOME/mml-pc/card1.mcd` and `card2.mcd`); empty or relative
XDG values are ignored and use Application Support. The two variables are independent. `HOME` must be absolute when
Application Support is used.

`--card1 PATH` / `--card2 PATH` choose a card for one run; `--no-card1` / `--no-card2` disable a slot;
`--card1-scratch` / `--card2-scratch` play from memory without modifying the persistent card. Quit the game before
backing up or replacing a card (cards are written back on exit), then copy `config.ini`, `card1.mcd` and, if used,
`card2.mcd` to a backup location. Restore while the game is closed and keep card files at their full
131,072-byte size. See [Playing on macOS](playing-macos.md#config-and-saves) and
[the memory-card guide](pc-card.md) for more.

## App bundle

After building (above), create the `.app` bundle in `build/pc/Mega Man Legends.app` (or
`build/pc-universal/Mega Man Legends.app` for the universal build):

```sh
.venv/bin/python tools/pc/macos_app.py --version 1.0
# or, once the make prerequisites have a matching tree:
make mac-app
make mac-app MAC_ARCH=universal      # universal bundle under build/pc-universal/
make mac-universal                   # universal build plus the universal app bundle
```

`tools/pc/macos_app.py` copies the release program `build/pc/release/pc_game` if present (otherwise
`build/pc/pc_game`; `--build-dir build/pc-universal` for the universal tree) into `Contents/MacOS/pc_game`, writes
`Contents/Info.plist` (`CFBundleIdentifier` =
`org.mml1.MegaManLegends`, name `Mega Man Legends`, executable `pc_game`, version,
`LSMinimumSystemVersion=11.0`, `NSHighResolutionCapable`, game category, `CFBundleIconFile=AppIcon`), generates
`Contents/Resources/AppIcon.icns` from the project's own icon drawing (white MML1 on cyan; no external art or game
data) and writes `Contents/PkgInfo`. `--arch arm64|x86_64|universal` validates the copied Mach-O executable before
signing (`universal` requires both arm64 and x86_64 slices); the universal `pc_game` is lipo'd by the build first,
then the bundle is signed. When `codesign` is installed it ad-hoc signs and verifies the bundle
(`codesign --force --deep --sign -`). Options include `--no-sign`, `--sign-identity 'Developer ID Application: ...'`
(hardened runtime/timestamp; it does not notarize), `--icns-method python` (pure-Python ICNS fallback),
`--min-system-version`, `--out DIR|APP`, `--arch`, and `--check APP [--arch ...]`. On the Make target use
`MAC_APP_VERSION`, `MAC_APP_ARGS`, `MAC_ARCH` and `MAC_BUILD_DIR`.

The bundle contains no disc or save data and needs no write access to its own folder: run it from Finder, from
`/Applications`, or from outside the checkout and it uses the Application Support paths above. Double-click, or:

```sh
open "build/pc/Mega Man Legends.app"
open "build/pc/Mega Man Legends.app" --args --play --chd /path/to/MEGAMAN_LEGENDS.chd
"build/pc/Mega Man Legends.app/Contents/MacOS/pc_game" --launcher --chd /path/to/MEGAMAN_LEGENDS.chd
```

The last form runs the bundle executable directly in a terminal, which is useful for seeing its stderr messages.
A local ad-hoc signed build may trigger Gatekeeper's unidentified-developer warning: right-click the app and choose
**Open**, or allow it in **System Settings → Privacy & Security**.

## Release package, signing and notarization

Build the macOS release archive directly after the snapshot build:

```sh
.venv/bin/python tools/pc/dist.py --platform macos --version 1.0
# universal arm64+x86_64:
.venv/bin/python tools/pc/dist.py --platform macos --arch universal --version 1.0
# or with the Make targets (require make mac's prerequisites):
make dist-macos DIST_VERSION=1.0
make dist-macos DIST_VERSION=1.0 MAC_ARCH=universal
make dist-macos-universal DIST_VERSION=1.0
```

`tools/pc/dist.py` builds and validates `build/dist/mml-pc-<version>-macos-arm64.zip` (the default arm64 asset)
or `build/dist/mml-pc-<version>-macos-universal.zip` for `--arch universal` (or `MAC_ARCH=universal`), plus its
`.sha256`. The deterministic zip contains one top folder with `Mega Man Legends.app`, `THIRD_PARTY_NOTICES.txt`,
`LICENSE` and `README-FIRST.txt`; the universal README and notices header name the universal architecture and Apple
silicon or Intel. For arm64 it replays the single release link with Apple ld `-Wl,-map,FILE`; for universal it
replays each slice's link with a map, checks each slice against its thin binary, lipo's the relinked slices and
checks the result against the shipped universal binary. It generates third-party notices from the Mach-O link map
(project archives, static SDL3, libchdr and its codecs, Dear ImGui; Apple system stubs/frameworks are listed as
system-provided and not shipped), verifies the bundle and code signature when present, and refuses non-Mach-O or
foreign-architecture executables, a thin image where universal is required, stray archive members, links, build
paths, PlayStation/disc headers and missing bundle files. No game data is included. The version is
`DIST_VERSION`/`--version`, else the `v*-macos` tag on HEAD, else `dev-<12-hex commit>` (`-dirty` if tracked files
are modified). `--no-sign` and `--sign-identity ID` pass through to signing (or `DIST_MACOS_ARGS` for the Make
target). `--check ARCHIVE` validates an existing archive and requires both arm64+x86_64 for
`-macos-universal.zip`; `--check-exe EXE [--arch arm64|x86_64|universal]` checks one Mach-O executable's
architecture (both slices for universal) and build paths. Uploads nothing.

`make dist-macos` writes the final archive but **does not notarize**. For public distribution the release owner
needs an Apple Developer ID Application certificate, hardened runtime, a secure timestamp and notarization, using
their own keychain profile. No keys, certificates, passwords or notarization profiles are stored in this repository.

```sh
codesign --force --deep --options runtime --timestamp \
  --sign "Developer ID Application: NAME (TEAMID)" "Mega Man Legends.app"
ditto -c -k --keepParent "Mega Man Legends.app" "Mega Man Legends.app.zip"
xcrun notarytool submit "Mega Man Legends.app.zip" --keychain-profile "AC_PASSWORD_PROFILE" --wait
xcrun stapler staple "Mega Man Legends.app"
spctl --assess --type execute --verbose=4 "Mega Man Legends.app"
```

Local builds are ad-hoc signed for local use only; they are not notarized. Never commit signing identities,
keychains, profiles or secrets.

## Troubleshooting and logs

- **See the game's messages.** `pc_game` writes startup/errors/exit summaries to **stderr**. Launch the bundle
  executable from Terminal (or pass args through `open --args`) to see them; for example a window run logs
  `pc_game: video=cocoa renderer=<name> startup=...` once video opens, and exits with `pc_game: window closed` on
  Escape/close. Redirect stderr to a file outside git if you need to keep it. The developer runner
  `tools/pc/game_run.py` writes its log to `build/pc/pc_game.log`; `--perf-log FILE` writes timing CSV only under the
  checkout's `build/` and is opt-in (see [Performance](playing.md#performance)). Frame dumps and `--audio-wav`
  outputs also go under `build/` and are game-derived local outputs: never commit logs, pictures, WAVs, cards or
  dumps.
- **Display or renderer problems.** Startup probes video; on macOS it stays on Cocoa and falls back to the software
  renderer if the chosen renderer fails. Try forcing software rendering with `SDL_RENDER_DRIVER=software` or
  `[display] renderer=software`, then restart. Check `[display] monitor`, `fit`, `filter`, `scale` and `fullscreen`;
  F11 toggles fullscreen, Escape quits. The SDL3 configure log is `build/pc/sdl3/configure.log` if the build could
  not find the macOS frameworks.
- **No sound / audio glitches.** Check `[audio] volume`, `mute` and `audio_latency` (20–180 ms). On exit a
  `pc_game: audio: ...` summary reports dropped frames/underruns; available output devices come from CoreAudio. A
  bounded test with no audio device can use `--no-audio` with a window or `--play --headless`.
- **Config/disc errors.** Invalid values warn on stderr and fall back to defaults; unknown keys warn too. Settings
  are read at startup, so restart after editing. If no disc is configured, the first-run message names the created
  config file and how to set `disc=`/use `--chd`/`--cue`. Explicit `--chd`/`--cue` paths are used as given even when
  missing or malformed (exit 2, `pc_game: setup error: ...`). Check that the CUE names a BIN beside it and describes
  one `MODE2/2352` track at `INDEX 01 00:00:00`; CHDs must be raw CD CHDs supported by libchdr, not cooked or
  parent-dependent. Start is only enabled for the US SLUS-00603 executable fingerprint; other regions/revisions are
  repackaged/unsupported. Keep your disc image read-only.
- **Path errors.** If the native Application Support path cannot be resolved, set an absolute `HOME` or absolute
  `XDG_CONFIG_HOME`/`XDG_DATA_HOME`; relative paths in the config resolve from the config directory. Card files
  must be 131,072 bytes; a second process holding a card lock exits 2. Quit the other process, or use
  `--card1-scratch` for a throwaway run. Back up cards only while the game is closed.
- **Build/configure errors.** `configure_pc.py` naming `build/us/main.elf` or a missing metadata snapshot means the
  snapshot has not been copied from Linux to `config/ps1_metadata.us.json` (or passed with `--metadata`/`MAC_METADATA`). A
  missing SDL3 source means run `make tools` (or `.venv/bin/python tools/fetch.py`); missing
  `tools/libchdr`/`tools/imgui` means initialize the pinned submodules. Ensure CMake, Ninja and Xcode command-line
  tools are installed and that project Python is `.venv/bin/python` (3.14); `make tools` invokes `python3` from
  `PATH`, so put Python 3.14 first or use the fetch command directly. If a snapshot is stale after a source update,
  regenerate it on Linux and rerun `configure_pc.py --metadata ...`.
- **App or release checks.** Verify a bundle with `.venv/bin/python tools/pc/macos_app.py --check "build/pc/Mega
  Man Legends.app"`; verify a release zip with `tools/pc/dist.py --check build/dist/<archive>.zip`. Gatekeeper's
  unresolved-developer warning on a local ad-hoc build is expected; right-click **Open**. Public distribution
  needs the Developer ID signing and notarization above.

## Legal and data rules

This is an unofficial fan project, not endorsed by Capcom. The project's own work is MIT-licensed; third-party
components keep their licenses (SDL3 zlib, libchdr BSD-3-Clause with bundled codec notices, Dear ImGui MIT, and
Apple system libraries provided by macOS), listed in the release's `THIRD_PARTY_NOTICES.txt`. The repository,
build tree and release must never contain game data: no disc images, extracted files, generated assembly, rebuilt
PS1 binaries, game assets, audio, screenshots, RAM dumps, memory cards, BIOS files or Sony SDK files. Only the
validated metadata snapshot (`config/ps1_metadata.us.json`, names/addresses/sizes/tiers, no game bytes) is copied
from the matching build. Keep your disc image read-only and all local outputs under the gitignored directories
(`disks/`, `extract/`, `build/`, `asm/`, `expected/`, `bin/`, `.venv/`). Read [legal.md](legal.md) before
publishing anything.

## What is Linux-only, and using Linux or Docker for it

The native macOS build/player path is `configure_pc.py --metadata`, Ninja, `pc_game`, `macos_app.py` and
`dist.py --platform macos`. Everything below is Linux-only or has only been verified on Linux:

| Task | Status on macOS | Where to run it |
| --- | --- | --- |
| PS1 matching build: `make extract`, `make`, `make expected`, `make check`, disc/MIPS tools (`bin/gcc-*`, `objdump`, `dumpsxiso`, `mkpsxiso`), `tools/pc/ps1_metadata.py` extraction | Linux-only (old-gcc/objdiff/MIPS binutils are Linux tools; no PS1 matching path on macOS) | x86-64 Linux or Docker, following [building-from-your-disc.md](building-from-your-disc.md) |
| `make pc-check` (host GCC syntax/lint, whole-tree declarations, platform lint) and `make pc-test` (runtime programs plus `pc_functest` function-equivalence suite) | Not a macOS suite; `pc_functest` is omitted from Darwin builds and the full test target is Linux-oriented | Linux or Docker (use a built tree there) |
| Sanitizer suites `make pc-san` / `make pc-san-test` (ASan + UBSan, negative controls, sanitizer function tests) | Not verified on macOS on this branch; treated as Linux-only | Linux or Docker / Linux host |
| PCSX-Redux oracle and comparisons (`make redux`, `make smoke`, `make pc-frame`, `make pc-ramhash`, `pc-gtelib`, `pc-libsnd`, release replay) | Linux-only (Redux/OpenBIOS build and matching/disc artifacts) | Linux or Docker / Linux host, per [emulator.md](emulator.md) and [pc-port.md](pc-port.md) |
| XDG desktop integration: `make install-desktop`, `pc_game --install-desktop`/`--uninstall-desktop` | Linux-only; macOS prints a Linux-only message and exits 2 | Not needed on macOS; use the `.app` bundle |
| Linux/Windows release packaging and cross-builds (`make dist-linux`, `make dist-windows`, `make win`) | Linux-side release tasks | Linux |

No prebuilt Docker image for the matching build is provided. Use an x86-64 Linux host or an x86-64 Linux container
(the Linux guide is tested on Ubuntu 26.04; install the packages in
[its Dependencies section](building-from-your-disc.md#dependencies)). On Apple silicon, Docker can emulate
`linux/amd64`, but that is slow and is not the tested release/performance path. Mount the checkout and your own
disc image read-only into the container; never bake game data into an image or commit it. In the Linux environment,
follow the same sequence:

```sh
make setup
make tools
# place your own image at disks/us/MEGAMAN_LEGENDS.chd (or MML.bin + MML.cue) and adjust extract for BIN/CUE:
make extract
make
make expected
.venv/bin/python tools/pc/ps1_metadata.py --build-dir build/us --out config/ps1_metadata.us.json
make check          # byte-identical PS1 rebuild
make pc-check
make pc-test        # includes pc_functest on Linux
make pc-san-test    # sanitizer suite; not verified on macOS
```

Copy back only `config/ps1_metadata.us.json` (metadata, no game bytes) if you generated it in a container or on
another machine. Leave the disc, `build/`, `expected/`, `asm/`, `extract/`, logs and dumps there; do not commit
them.
