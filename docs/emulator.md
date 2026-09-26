# Emulator (PCSX-Redux + OpenBIOS)

`make redux` builds an emulator from source so tests don't need a Sony BIOS. Everything lands under
the gitignored `bin/`; nothing is installed system-wide and the build never runs `sudo`.

## What it builds, and where

Driven by `tools/build_redux.sh`, pins in `tools/redux.lock`:

- **SDL3** (Ubuntu 24.04 has no `libsdl3-dev`): built from source into `bin/.local`, found via
  `PKG_CONFIG_PATH` when PCSX-Redux builds. Source in `bin/.build/SDL3/`.
- **PCSX-Redux**: cloned (recursive submodules) into `bin/pcsx-redux/`, built there. Binary:
  `bin/pcsx-redux/pcsx-redux`.
- **mipsel-none-elf toolchain** (binutils + GCC): built into `bin/mipsel-none-elf/`, used only to
  build OpenBIOS. The 5 GB build tree is deleted once the toolchain is installed.
- **OpenBIOS**: built with that toolchain inside the PCSX-Redux tree:
  `bin/pcsx-redux/src/mips/openbios/openbios.bin`. PCSX-Redux finds it on its own — no Sony BIOS file
  is needed.

A single `BUILD_ID` (sha256 of `tools/redux.lock` plus a fingerprint of the build flags baked into
the script) identifies "what pins and flags this `bin/` was built from." Every stage except the
PCSX-Redux source checkout is opaque: it records `BUILD_ID` in `bin/.stamps/<name>.stamp`, written
only after its output validates (specific per-stage checks: SDL3's pkg-config file/headers/lib and
version; the PCSX-Redux binary's existence; the toolchain's installed `gcc`/`ld` plus target
`libgcc`/`libstdc++`; `openbios.bin`). A stamp that matches `BUILD_ID` and still validates is a fast
no-op; anything else — missing stamp, mismatched `BUILD_ID` (a pin or flag changed), or a stamp
that no longer validates — clears the stamp and does a full clean rebuild of that stage (a fresh
build dir, a fresh install prefix, `make clean`, or for OpenBIOS `make deepclean` — which also
cleans its nested `shell/` build, so an old-compiler shell object can't survive into a newly
stamped BIOS — before rebuilding). Because every opaque
stage shares one `BUILD_ID`, any pin change rebuilds everything downstream too; this is
intentional — pins change rarely, and it's simpler than tracking per-stage staleness. From scratch
a full build takes 30–60 minutes.

The PCSX-Redux source checkout is the one exception: it stays self-verifying (git HEAD at the
pinned commit, plus a strict submodule-status check), no stamp needed, since a git checkout proves
its own provenance.

An opaque stage never auto-adopts an unstamped-but-existing output — a built binary carries no
proof of which commit or tarball produced it. To bless an already-built `bin/` (e.g. a hand-built
one, or the first run after switching to this script) without rebuilding, run
`tools/build_redux.sh --adopt` explicitly; it validates each stage's outputs and writes the current
`BUILD_ID`'s stamp only if validation passes, and logs exactly what it's trusting (existence/version
only, not actual provenance).

## Apt prerequisites

`tools/build_redux.sh` checks these first and, if any are missing, prints the exact
`sudo apt-get install ...` line to run yourself — it never runs `sudo`:

- pkg-config dev packages for: capstone, libavcodec, libavformat, libavutil, libswresample, libuv,
  zlib, libcurl, freetype2
- `bison`, `flex`, `makeinfo` (texinfo), `m4`
- `libmpfr-dev`, `libmpc-dev` (for the GCC cross-build; gmp/mpfr/mpc themselves are fetched and
  self-checksummed by GCC's `contrib/download_prerequisites`)

## Memory safety

Builds default to `JOBS=6`. Every heavy build step (`cmake --build`, `make`, `configure`'s
`make all-*`) runs inside its own transient `systemd-run --user --scope` cgroup, capped with
`MemoryHigh=$MEM_HIGH` (soft throttle, default `14G`), `MemoryMax=$MEM_MAX` (hard OOM-kill, default
`16G`), and `MemorySwapMax=0`, plus `nice -n 19`. Override with the `MEM_MAX`/`MEM_HIGH`/`JOBS`
env vars. If a step is killed by the cap it fails the build with a message naming the cap and
`journalctl --user -b` as the place to confirm the OOM-kill. If `systemd-run --user` or the
delegated `memory` cgroup controller isn't available, the script refuses to build rather than run
unprotected; `REDUX_NO_CGROUP=1` opts out explicitly (loud warning every time it runs, no
protection). A `-j24` build without any cap froze the host once — this replaced an earlier
bash-level watchdog that kept producing new races (setsid fork ambiguity, cancellation races) across
two fix rounds; the kernel-enforced cgroup cap doesn't have that class of problem.

A `systemd-run` scope that *accepts* `MemoryHigh`/`MemoryMax`/`MemorySwapMax` is not proof they were
actually applied — systemd can start a unit with resource-control properties set even when the
memory controller isn't really delegated. So before the real build command execs, each scope reads
its own `memory.max`/`memory.high`/`memory.swap.max` straight from `/sys/fs/cgroup` (found via
`/proc/self/cgroup`) and refuses to run unless all three hold exactly the intended values.
`REDUX_NO_CGROUP=1` is the only way past this check too.

One real nuance found while testing this: setting `MemoryHigh` well below `MemoryMax` can make the
kernel throttle/reclaim a memory-hogging process for a long time (minutes, in one observed case)
before `MemoryMax` actually delivers the hard kill, rather than killing promptly the moment the
limit is crossed — expect a capped build to sometimes take noticeably longer to fail than a naive
reading of `MemoryMax` alone would suggest, especially for large anonymous, non-swappable
allocations. It does still fail correctly with the right message; it just isn't always fast about
it.

## Launching

Interactive, with the game disc:

```
bin/pcsx-redux/pcsx-redux -interpreter -iso disks/us/MML.cue -run
```

Headless, running a Lua script and printing its output to stdout:

```
bin/pcsx-redux/pcsx-redux -no-ui -lua_stdout -dofile x.lua
```

`-interpreter` selects the CPU interpreter instead of the default dynarec — see below for why that
currently matters.

## Known issues

- **Dynarec hang on the LOGO.EXE movie.** With the default dynarec, `LOGO.EXE` hangs on the
  `CAPCOM20.STR` movie: it spins at `0x80011590`–`0x800115a4` waiting for the word at `0x80059c2c` to
  become 0. Only the MDEC-out callback (registered with `DecDCToutCallback`, `0x800199a0`) clears it,
  after 20 `DecDCTout` slices of 1920 words, and that callback stops firing. With `-interpreter` the
  movie plays and `ROCK_NEO.EXE` is running by frame 1200 (`gp = 0x80097864`). Seen at PCSX-Redux
  `6a5223a1` with OpenBIOS, headless. Not yet reported upstream.
