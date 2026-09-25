# Mega Man Legends (PS1) decompilation

A work-in-progress **matching decompilation** of *Mega Man Legends* for the PlayStation
(NTSC-U, SLUS-00603): C code that compiles back to byte-identical copies of the game's executables and
code overlays. The long-term goal is a **native PC port** built from the same source.

**This repository contains no game code or assets.** You need your own copy of the game as a disc image
(CHD or BIN/CUE) to build or run anything. See [docs/legal.md](docs/legal.md).

Status: **M0 (bootstrap).** The full roadmap is in [docs/PLAN.md](docs/PLAN.md).

## Quick start (Ubuntu 24.04)

```bash
sudo apt install -y binutils-mipsel-linux-gnu cpp-mipsel-linux-gnu ninja-build mame-tools \
                    libfuse2t64 gdb-multiarch
make setup      # git hooks, submodules, Python 3.14 venv (override with VENV_PYTHON=...)
make tools      # downloads pinned compilers and tools into bin/
# put your disc image at disks/us/MEGAMAN_LEGENDS.chd
make extract    # CHD -> BIN/CUE, verify hashes, extract the disc's files into extract/us/
```

## Layout

| Path | Contents |
|---|---|
| `config/` | per-version configs, expected hashes, symbol files |
| `docs/` | plan, findings, file formats, legal rules |
| `include/`, `src/` | decompiled C (from milestone M3 on) |
| `tools/` | project scripts and pinned third-party tool submodules |
| `disks/`, `extract/`, `bin/`, `build/`, `asm/` | local only, never committed |
