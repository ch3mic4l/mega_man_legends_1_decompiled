![Mega Man Legends 1 Decompiled](docs/images/banner.jpg)

# Mega Man Legends (PS1) decompilation

A work-in-progress **matching decompilation** of *Mega Man Legends* for the PlayStation
(NTSC-U, SLUS-00603): C code that compiles back to byte-identical copies of the game's executables and
code overlays. A **native Linux PC port** and a **macOS port** build from the same source; release testing is in
progress.

**This repository contains no disc data or assets.** You need your own copy of the game as a disc image
(CHD or BIN/CUE) to build or run anything. See [docs/legal.md](docs/legal.md).

Build and play: [Build from your own disc](docs/building-from-your-disc.md), then
[Playing on Linux](docs/playing.md). On macOS, use the [macOS build and play guide](docs/building-macos.md) and
[Playing on macOS](docs/playing-macos.md). The roadmap and release criteria are in [docs/PLAN.md](docs/PLAN.md).

The project’s own work is [MIT-licensed](LICENSE). See the [license scope](docs/legal.md#publishing).

## Quick start (Linux x86-64)

Install the [build dependencies](docs/building-from-your-disc.md#dependencies) first. From a fresh
clone, with Python 3.14 and venv support (Python 3.12+ is untested):

```bash
make setup      # git hooks, pinned submodules, local Python venv (VENV_PYTHON overrides the default)
make tools      # downloads pinned compilers and tools into bin/
mkdir -p disks/us
ln -s /absolute/path/to/MEGAMAN_LEGENDS.chd disks/us/MEGAMAN_LEGENDS.chd
make extract    # CHD -> BIN/CUE, verify hashes, extract the disc's files into extract/us/
make
make check      # byte-identical PS1 rebuild
make pc         # native game and development programs; first SDL3 build takes minutes
build/pc/pc_game # choose your disc in the launcher and select Start
```

Replace the absolute disc path with your own image. For BIN/CUE input, follow the
[disc guide](docs/building-from-your-disc.md#first-build) instead of the CHD link/extraction step.

## Quick start (macOS)

The macOS port is built with Apple clang and CMake/Ninja from the pinned SDL3 and libchdr sources. It does not run
the PS1 matching build on the Mac: generate the no-game-bytes metadata snapshot once on Linux/Docker, copy or
commit `config/ps1_metadata.us.json`, then build and bundle on macOS. You still need your own US disc image; no
game data is shipped. Prerequisites, the snapshot step, `macos_app.py`, `make dist-macos`, signing and Linux-only
tasks are in [Building and playing on macOS](docs/building-macos.md); player paths and backups are in
[Playing on macOS](docs/playing-macos.md).

## Layout

| Path | Contents |
|---|---|
| `config/` | per-version configs, expected hashes, symbol files |
| `docs/` | plan, findings, file formats, legal rules |
| `include/`, `src/` | decompiled C (from milestone M3 on) |
| `tools/` | project scripts and pinned third-party tool submodules |
| `disks/`, `extract/`, `bin/`, `build/`, `asm/` | local only, never committed |
