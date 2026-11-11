# Build and run from your own disc

Use your own NTSC-U Mega Man Legends disc (SLUS-00603), as a CHD or a raw BIN/CUE image.
The repository supplies source and metadata; the disc supplies the game files. Other regions and revisions
are not supported by this build. See [legal.md](legal.md) for the data rules.

## First build

Use the development environment in the [README](../README.md), plus the host C compiler, CMake and Ninja
for the native build. `make setup` initializes the pinned submodules and Python environment; `make tools`
fetches the pinned PS1 compilers, disc tools and SDL3 source. No system libchdr, zlib or zstd is needed:
the PC build compiles `tools/libchdr` and its bundled codecs with the host compiler.

For a CHD, place your image at `disks/us/MEGAMAN_LEGENDS.chd` (or make a local symbolic link to it):

```sh
make setup
make tools
make extract
make
make check
make pc
```

`make extract` needs `chdman` for this initial CHD-to-BIN/CUE extraction. It verifies the disc against the
existing version metadata and extracts files under `extract/us/`; the matching build needs these inputs
and produces the ELF symbol information the PC build uses. Direct CHD input removes extraction from
runtime sector reads; it does not remove those initial build inputs. The CHD itself is opened read-only.

If you already have a raw BIN/CUE, put it at `disks/us/MML.bin` and `disks/us/MML.cue`. The CUE must name
the BIN and describe one `MODE2/2352` track starting at `INDEX 01 00:00:00`. Run the same commands, replacing
`make extract` with the following to keep your existing BIN rather than generating one from a CHD:

```sh
make -o disks/us/MML.bin extract
```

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

The runner passes the expected executable identity from `config/disc.us.yaml`. Its default memory card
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

Never commit disc images, extracted files, executables, assets, decoded audio, screenshots, state logs,
RAM dumps or hashes of copyrighted content beyond the existing `config/` metadata. Keep these under
the ignored `disks/`, `extract/` and `build/` directories. Share source, synthetic test generators and
pass/fail counts only; keep the user's CHD read-only.
