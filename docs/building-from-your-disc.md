# Build and run from your own disc

Use your own NTSC-U Mega Man Legends disc (SLUS-00603), as a CHD or a raw BIN/CUE image.
The repository supplies source and metadata; the disc supplies the game files. Other regions and revisions
are not supported by this build. See [legal.md](legal.md) for the data rules.

## Dependencies

Use Linux x86-64, Git, GNU Make, GCC/G++, CMake 3.25 or newer, Ninja, pkg-config,
Python 3.14 with venv support (Python 3.12+ is untested), MIPS binutils and a C preprocessor. Internet access is
needed for pinned submodules, Python packages and tool downloads. No system SDL3 or libchdr
installation is needed. Allow several GB of free space for disc extraction and both builds.

On Ubuntu, the user installs the build packages with:

```sh
sudo apt install build-essential git python3 python3-venv python3-dev cmake ninja-build pkg-config \
    binutils-mipsel-linux-gnu cpp-12 mame-tools
sudo apt install libx11-dev libxext-dev libxrandr-dev libxcursor-dev libxi-dev libxfixes-dev \
    libxss-dev libasound2-dev libpulse-dev
```

The second line supplies a desktop X11 video backend and ALSA/PulseAudio backends for SDL3;
SDL detects available backends during `make pc`. A running desktop display is needed for a window.
`mame-tools` supplies `chdman` for CHD extraction. On Ubuntu 26.04 the `pkg-config` command is provided by
`pkgconf`; a machine that already has `pkgconf` needs no separate `pkg-config` package. `python3-dev` is needed only if pip has to build a
package from source; the 2026-11-17 rehearsal installed every pinned package from wheels without it. `configure.py` uses the cross preprocessor when
installed, otherwise `cpp-12`; do not install the cross GCC package. GDB, FUSE and an emulator are
not needed to build or play the native game. No build step installs system packages.

The dry run was performed on Ubuntu 26.04 with Python 3.14; other distributions need equivalent
packages. `make setup` creates this clone's `.venv`; no pyenv installation is required.
Setup prefers the team's pinned pyenv Python 3.14.3 when installed, otherwise
`python3` from PATH. Use `VENV_PYTHON=/path/to/python3` to select another interpreter.

## First build

Clone the source repository into a new directory and change into it (replace `REPOSITORY_URL` with
your source repository's URL or local path):

```sh
git clone REPOSITORY_URL MML1
cd MML1
```

`make setup` initializes the pinned submodules and Python environment; `make tools`
fetches the pinned PS1 compilers, disc tools and SDL3 source. No system libchdr, zlib or zstd is needed:
the PC build compiles `tools/libchdr` and its bundled codecs with the host compiler.
The PC build compiles Dear ImGui v1.93.0 (`tools/imgui`) with host `g++` for the launcher in
`pc_game` and the standalone launcher demo. Both use the same static SDL3 install.

For a CHD, use an absolute path to your own image in the symbolic-link command below. Run each
command once, in order, from the clone's root:

```sh
make setup
make tools
mkdir -p disks/us
ln -s /absolute/path/to/MEGAMAN_LEGENDS.chd disks/us/MEGAMAN_LEGENDS.chd
make extract
make
make check
make pc
```

The first build downloads dependencies and compiles SDL3 from source; this can take several minutes.
For scale, the 2026-11-26 release dry run (m7-reldry3, two fresh clones on Ubuntu 26.04 from a local clone,
warm network, every step under `nice`) took: `make setup` 86-95 s, `make tools` 44-50 s, `make extract` 11 s,
`make` 45-48 s, `make check` 86-93 s, `make pc` 408-415 s, `make pc-check` 90-108 s, `make hygiene` 71-95 s,
about 15 minutes per clone; the 600-frame headless run took under a second.
Extraction and `make check` also read/write large disc files. Leave the commands running until their
exit status is known. Later builds reuse local outputs. If a download fails, fix connectivity and retry
the same command; no source edits or changes to the pinned versions are required.

`make extract` needs `chdman` for this initial CHD-to-BIN/CUE extraction. It verifies the disc against the
existing version metadata and extracts files under `extract/us/`; the matching build needs these inputs
and produces the ELF symbol information the PC build uses. Direct CHD input removes extraction from
runtime sector reads; it does not remove those initial build inputs. The CHD itself is opened read-only.

The PC player accepts a CUE with MODE2/2352 data and raw AUDIO tracks in one BIN or separate BIN files.

For build extraction, if you already have a raw BIN/CUE, put it at `disks/us/MML.bin` and `disks/us/MML.cue`. The CUE must name
the BIN and describe one `MODE2/2352` track starting at `INDEX 01 00:00:00`. Run the same commands, replacing
`make extract` with the following to keep your existing BIN rather than generating one from a CHD:

```sh
make -o disks/us/MML.bin extract
```

These messages are expected and do not mean a step failed (check the exit status instead):
- `make tools`: CMake "Deprecation Warning ... Compatibility with CMake < 3.10" from mkpsxiso's bundled code.
- `make extract`: dumpsxiso's "There is still a gap of 15900 sectors at the end of file system" (the
  `ZNULL.DAT` padding and pregap); the `verify: disc matches SLUS-00603` line that follows is the result.
- `make`: assembler and old-compiler warnings (`missing .end`, `used $at`, `type mismatch with previous
  external decl`, a linker `RWX permissions` note); they come with the matching build.
- `make check`: `absrefs: note: ... lower the list` lines; the result is the `all 251 files byte-identical`
  line (the count grows with the project) and the closing shift-census line.
- `make pc`: host GCC warnings from the game C (`-Wparentheses`, `-Wpointer-sign`, `-Wreturn-type`,
  `-Wmaybe-uninitialized`; 183 `warning:` lines across `make` and `make pc` at the 2026-11-26 dry run) and SDL3's
  CMake configure output; the result is the closing `LINK build/pc/pc_game` / `LINK build/pc/pc_functest` lines and exit 0.

Keep the BIN/CUE together for later matching builds and `make check`. If your checkout predates the CHD
reader, initialize its dependency with `git submodule update --init tools/libchdr` before rebuilding.

## Run the native game

For persistent saves and startup from any directory, use the [player guide](playing.md).
The examples below use the developer runner, which retains its existing headless and scratch-card defaults.

```sh
# Headless, bounded run directly from the compressed image:
.venv/bin/python tools/pc/game_run.py --chd disks/us/MEGAMAN_LEGENDS.chd --frames 600

# Explicit BIN/CUE input:
.venv/bin/python tools/pc/game_run.py --cue disks/us/MML.cue --frames 600

# Interactive play (run by hand):
.venv/bin/python tools/pc/game_run.py --chd disks/us/MEGAMAN_LEGENDS.chd --frames 0 -- --window
```

The 600-frame command reports `pc-game: exited with status 0 (pc_game: frames 600 reached)` and exits 0;
its last line names the log: `pc-game: output in build/pc/pc_game.log`. A headless run needs no display or sound device. The runner passes the expected executable identity from `config/disc.us.yaml`. Its default memory card
is a scratch card; see [pc-card.md](pc-card.md) for persistent saves. Run logs go under `build/pc/`.
The binary also accepts `build/pc/pc_game --chd PATH` or `--cue PATH`, with the other options in
[commands.md](commands.md). Give one disc option. An explicit path is used as given, including when
it is missing or malformed. In developer mode (flags without `--play`), without either disc option the default is `disks/us/MML.cue`; only when that
CUE is absent does it use `disks/us/MEGAMAN_LEGENDS.chd`. The runner uses this same order.

CHDs are decoded by [libchdr v0.3.0](https://github.com/rtissera/libchdr/releases/tag/v0.3.0), pinned to
`93d8c239ff0d4e8d7722985992649fce12d2463b`. The reader supports CD `cdlz`, `cdzl` and `cdfl` codecs,
2448-byte frames (2352 raw bytes plus 96 subcode bytes), and CHTR/CHT2 track metadata. Raw MODE1/MODE2
and AUDIO tracks are accepted. Four-frame storage padding is excluded from disc LBAs; stored pregaps
are retained, generated pregaps/postgaps read as zero sectors, and CD-DA sample byte order is converted
to the existing BIN interface. Cooked tracks and parent-dependent CHDs are rejected. The CD drive, XA
and CD-DA consumers continue to read the same 2352-byte sector interface. Layout details follow the
[MAME CD format implementation](https://github.com/mamedev/mame/blob/master/src/lib/util/cdrom.cpp)
and libchdr's public metadata definitions.

## Release checklist

See the [1.0 release notes draft](release-notes-1.0.md) and [release contents and license audit](release-audit-1.0.md).

A release tag must pass all of the following at that exact revision:

- A fresh Linux x86-64 clone builds using this guide and the user's own disc, then a second fresh
  clone confirms any setup fixes. No generated assets or tools are copied from another checkout.
- `make check`, `make pc-check`, `make hygiene`, tool tests and the range lints pass. The
  orchestrator runs `make pc-test` and `make pc-san-test` at the release revision through
  [MJS](mjs.md). Submit the default Linux replay below through MJS as well.
- From outside the clone, no-argument `pc_game` opens the launcher. Choose the disc and select **Start**
  to save the player's settings and reach the title. New Game reaches the first ruin; input, sound,
  persistent save, Continue and clean window shutdown are checked. A dummy-driver run is recorded as headless evidence
  and does not replace the desktop check.
  The headless evidence and the desktop steps are in [First-run check](#first-run-check) below.
- Run [`make release-check`](commands.md) for the replayable milestones in
  [pc-playthrough.md](pc-playthrough.md#milestones): menus, New Game, tutorial/fights/doors,
  pause, reset/attract/second New Game, Kattelox/city routes, death and generated save/Continue.
  Retain its timed per-entry results and logs at the release revision. In an MJS job the run folder is job
  scratch and goes with the container; `tools/pc/release_check.py` therefore copies the run's `results.json`
  (each entry's result and seconds) to `/mjs/jobs/<MJS ID>/release-check/<run folder>/results.json`, which MJS
  keeps, and prints that path (`release-check: kept ...`; m7-relproc1). The per-entry logs are not kept there:
  `mjs logs <MJS ID>` keeps the printed per-entry lines. Review any WARN for a
  newly added route. Keep the documented picture, listening and desktop acceptance checks.
  The [P3 stage census](pc-playthrough.md#p3-play-coverage-by-stage) records live input in all 24
  gameplay stages on unmodified routes, including the museum branch, and covers seven scripted scenes.
- For 1.0 audio sign-off, the user runs the [S23 listening check](pc-port/libsnd-libspu-stubs.md#listening-list-d9-s23) at the
  release revision. R-Q6 (user, 2026-11-29) closes S20 as an acknowledged deviation against the Redux emulator.
  The archived comparison reached 151/166 RMS channel-windows within ±1 dB and 21/21 bands per channel. The
  opening KON gap differs by 12 samples (0.27 ms). The fresh capture reached 149/166 with two further left-channel
  misses from Redux dry and wet changes. [S20 measurements](sound-d9-reverb.md#s20-reference-cadence-m7-s20scale1).

The Linux PC [earned chain](playthrough/README.md#the-chain-that-reaches-the-title-the-release-chain-m7-segroute109)
plays from New Game through the ending and back to the title in 38 links with zero forges or overrides.
[P3](pc-playthrough.md#p3-play-coverage-by-stage) stage coverage and the investigated [P9 near-camera cases](pc-p9.md)
are closed. The original [P12 story gate and P13 walker stall](pc-playthrough.md#problems-the-most-blocking-first) are resolved.

**Dry run, 2026-11-26** (m7-reldry3 r1, master `85c1f87f74`; history: its `make pc-test-farm` / `make pc-san-test-farm` rows predate the farm's retirement, and 1.0 was tagged on 2026-12-05):

| Gate | Result |
| --- | --- |
| Two fresh clones by this guide alone (`git clone`, `make setup`, `tools`, the CHD link, `extract`, `make`) | both PASS, about 15 min each; gaps fixed in this guide (expected `make pc` warnings, timings, reproducibility note) |
| `make check` (each clone) | PASS: `all 251 files byte-identical`, `verify: build/us/MML.bin matches SLUS-00603` |
| `make pc-check`, `make hygiene`, `make pc` (each clone) | PASS (exit 0) |
| `make release-check` (clone a, local window) | PASS (373/373 milestones; 1539 s wall; cd-timing cpu), 0 WARN, results record the revision and no dirty files |
| `make pc-test-farm` (clone a) | PASS (221,997,486 checks, 1275 functions, 24 jobs); `pc-cardtest` PASS |
| `make pc-san-test-farm` (clone a) | PASS (24 programs, 12 negative controls, disc checks and CHD game run ran) |
| Clone a vs clone b binaries | PS1 identical (`make check`); `pc_game` / `pc_functest` differ only in the checkout path and build ID (see [Local equality checks](#local-equality-checks)) |
| Headless first-run evidence (the reldry3 table of that day, since rewritten) | every row of that table reproduced: first run exit 2 + `config.ini`, title at pass 142, SIGINT 130 / SIGTERM 143, first ruin exit 0, Save 2 saves 0 bad, Continue 3 saves 0 bad. The current headless table (below) has no signal step and no unbounded title run; m7-reldry4 ran it through MJS at master `0585eaa693` and did not repeat the signal exit codes |
| Desktop first-run check, release listening | the user's; not run |

See [What still blocks 1.0](playthrough/README.md#what-still-blocks-10) for release status.
Run the release checklist at the tag revision. Release 1.0 keeps the original gameplay and menus.

## First-run check

**Headless check.** Set `SDL_VIDEO_DRIVER=dummy` and `SDL_AUDIO_DRIVER=dummy` in the environment. Use empty
scratch directories for `HOME`, `XDG_CONFIG_HOME` and `XDG_DATA_HOME`. Run from an empty directory outside the
clone and set `R` to its absolute checkout path. The first command skips the interactive disc picker.
The button files of the later rows were recorded with 1.0's options, and a player's start has 2.0's: before them add
`[options]` with `controls.scheme=1.0`, and `graphics.fix_flicker`, `game.run_and_shoot`, `game.fast_loading`, `game.save_anywhere`,
`game.play_timer`, `game.skip_cutscenes`, `game.mash_text`, `game.long_drops` and `game.pause_background` each `=off`, to the new `config-2.0.ini`.

| Step | Command (from the scratch working directory) | Result |
| --- | --- | --- |
| First run | `"$R/build/pc/pc_game" --no-launcher` | exit 2, one line `pc_game: No disc chosen yet. Start without --no-launcher and --headless to choose one in the launcher, or give --chd FILE (.chd or .pbp) or --cue FILE. See …/docs/playing.md.` Only `config-2.0.ini` is made. |
| Title | `"$R/build/pc/pc_game" --play --headless --frames 600 --trace-state` with `disc=$R/disks/us/MEGAMAN_LEGENDS.chd` set | trace reaches `stage=1 window=0x00000014` (the title), then exits at the frame limit |
| First ruin | `"$R/build/pc/pc_game" --play --headless --frames 5000 --press-file "$R/config/pc_r5_bgm.press" --trace-state` | exit 0, `stage=0 window=0x00000013` (first ruin, area 1); `card1.mcd` and its `.lock` made in `$XDG_DATA_HOME/mml-pc/` |
| Save | the support-car card (below) copied to `$XDG_DATA_HOME/mml-pc/card1.mcd`; `"$R/build/pc/pc_game" --play --headless --frames 12500 --press-file "$R/config/pc_play_savepoint.press"` | exit 0; `savesum_check.py`: DASH00, DASH01 ok |
| Continue | a second process, `"$R/build/pc/pc_game" --play --headless --frames 15000 --press-file "$R/config/pc_play_savepoint_load.press" --trace-state` | exit 0; stage 3 window 0x16 from file 2, saves file 3: 3 saves, 0 bad |

The support-car card is not a save the first-ruin run made: it is generated in its own run (desktop step 1
below), which plays `config/pc_play_citygate.press` and writes the fixture save at pass 26560 with four
overrides: the save's entry (`--save-entry 1`), the player's position and angle (`--save-pos -3306,-1,1664,1024`),
and the support car's placement (`--save-car 3,1`: the car parked at stage 3, area 1, where a route card made
this early has none). The in-game Save and the Continue after it both start from that generated card, in runs
separate from the first-ruin replay.

**Sanitizer.** A pre-change run (m7-freshrun1: `build/pc-san/pc_game` built before `005bbcbf4`, the Continue
run on a copy of the card): exit 0, the card byte-equal to the plain run's; one UBSan report inside libchdr
(`libchdr_bitstream.c:55`, a left shift in the pinned third-party decoder), none in our code. The final-tip
result is separate: `make pc-san-test-farm` at `f2dd971a4` (after the change) PASS (23 programs, disc checks ran).
That libchdr report is now exempted in that one file and every other UBSan report there stops the run (m7-chdsan1;
[pc-port.md](pc-port/sanitizers.md), "Sanitizers"); `make pc-san-test` runs the sanitized game on the CHD too.

No `.tmp` file is left; the empty `card1.mcd.lock` stays by design ([pc-card.md](pc-card.md)). A run with
no arguments opens the launcher; the headless rows use `--play --headless` (no launcher, no window) with the
same player settings and card.

**Desktop check** (the user, about 10 minutes, in a desktop session). It uses a scratch settings folder, so
your own settings and card are not touched. First set `R` to the clone's absolute path: `R=/path/to/MML1`.
For the dock name and icon, run `"$R/build/pc/pc_game" --install-desktop` once, before step 2: it writes the
app menu entry and icons into your `$XDG_DATA_HOME` and a **Mega Man Legends 2.0** shortcut on your desktop
([Dock name and icon](playing.md#dock-name-and-icon)). `make install-desktop` installs the entry and icons only,
without the desktop shortcut.

1. Make the save-point card first (about 2 minutes, headless, in the clone; the four `--save-…` overrides
   above):
   `cd "$R" && rm -f build/pc/cards/desk-sp.mcd && .venv/bin/python tools/pc/game_run.py --press-file config/pc_play_citygate.press --frames 26570 --save-at pass:26560 0 --save-card desk-sp.mcd --save-entry 1 --save-pos -3306,-1,1664,1024 --save-car 3,1 --timeout 900 -- --no-audio`
   (its `presses: … never went down` line is expected: the route goes on past the save).
2. Make the scratch folder, then point the settings at it (two commands: `T` is set before it is used):
   `T=$(mktemp -d) && export XDG_CONFIG_HOME="$T/config" XDG_DATA_HOME="$T/data"`
   then `cd "$T" && "$R/build/pc/pc_game"`. The launcher opens.
   (If `mktemp` fails, nothing is exported: stop there.) The two exports last until step 7 unsets them.
3. Choose your own CHD, CUE or PBP on the Disc page and select **Start**. The launcher saves
   `"$T/config/mml-pc/config-2.0.ini"` and opens the game. The logos lead to the title with music. F11 goes fullscreen and back.
4. Press Return, choose New Game with W and S, press Space. The opening scene plays (Return, then Space held for
   3 seconds, skips it). In the first ruin: W, A, S and D walk, the mouse turns, Space advances Roll's messages, sound effects play. A
   gamepad, if one is plugged in, moves Mega Man too.
5. Close the game window. The terminal shows `pc_game: window closed`, `echo $?` prints 0, and
   `"$T/data/mml-pc/card1.mcd"` exists (131,072 bytes).
6. `cp "$R/build/pc/cards/desk-sp.mcd" "$T/data/mml-pc/card1.mcd"` and run `"$R/build/pc/pc_game" --no-launcher`. At the title:
   Return, S to Continue, Space, then Space on Memory card 1, file 1 and the confirmations. Mega Man stands by
   Roll's support car: press left Shift (Circle) at the car, choose "Talk to Data", then "Save", Memory card 1,
   file 2, "Yes". Close the game window.
7. Run `"$R/build/pc/pc_game" --no-launcher` once more: Continue now lists files 1 and 2; load file 2 and see Mega Man by the car.
   Close the game window. Check that `echo $?` prints 0. Then end the scratch session in the same terminal:
   `cd "$R" && rm -rf "$T"; unset XDG_CONFIG_HOME XDG_DATA_HOME T`. Unsetting these variables restores
   the usual settings and card locations.

Write down anything that differs (no sound, a key that does nothing, a window that does not close).

## Local equality checks

With both representations of your own disc present:

```sh
.venv/bin/python tools/pc/configure_pc.py
nice -n 19 ninja -f build/pc/build.ninja -j4 build/pc/pc_chdcheck
build/pc/pc_chdcheck disks/us/MEGAMAN_LEGENDS.chd disks/us/MML.cue
.venv/bin/python -m pytest -q tests/test_chd_input.py
```

The checker compares every sector, computes and compares a SHA-1 per track, checks out-of-range reads,
and reads backwards across hunk boundaries. `--hashes` prints the per-track digests for local evidence
only: redirect that output into ignored `build/`, and never paste its digests into a committed file.
The tests generate synthetic images when `chdman` is already installed and otherwise skip those cases;
the real-disc comparison skips unless both of the user's images are present. No packages are installed
by the tests or the build.

**Reproducible builds.** The PS1 build is byte-identical by construction (`make check`). The native programs
are reproducible for the same checkout path: `tools/pc/configure_pc.py` compiles the clone's absolute root in as
`PC_REPO_ROOT` (developer mode's default `disks/us/` disc paths and the `docs/playing.md` hint), so two clones at
different paths differ only in those path bytes (in `.rodata` and the debug strings) and in the GNU build ID that
hashes them. The 2026-11-26 dry run (m7-reldry3, `85c1f87f74`, clones `.../reldry3/a` and `.../reldry3/b`, equal-length
paths): `pc_game` differed in 27 bytes (7 path bytes, the 20-byte build ID), `pc_functest` in 21 (1 path byte, the build
ID); nothing else. Check it with `cmp -l A/build/pc/pc_game B/build/pc/pc_game` and `readelf -n` for the build ID.

Never commit disc images, extracted files, executables, assets, decoded audio, screenshots, state logs,
RAM dumps or hashes of copyrighted content beyond the existing `config/` metadata. Keep these under
the ignored `disks/`, `extract/` and `build/` directories. Share source, synthetic test generators and
pass/fail counts only; keep the user's CHD read-only.
