# Emulator (PCSX-Redux; OpenBIOS, or the user's Scph7001.bin when it is there)

`make redux` builds an emulator from source that runs without a Sony BIOS (it builds OpenBIOS). On a machine that has a
`Scph7001.bin` next to the binary Redux uses that instead ("Which BIOS Redux runs", below), and the measurements here
probably were made on it (only some retained logs name the BIOS). Everything lands under the gitignored `bin/`; nothing is installed system-wide and the build never runs `sudo`.

## What it builds, and where

Driven by `tools/build_redux.sh`, pins in `tools/redux.lock`:

- **SDL3** (Ubuntu 24.04 has no `libsdl3-dev`): built from source into `bin/.local`, found via
  `PKG_CONFIG_PATH` when PCSX-Redux builds. Source in `bin/.build/SDL3/`.
- **PCSX-Redux**: cloned (recursive submodules) into `bin/pcsx-redux/`, built there. Binary:
  `bin/pcsx-redux/pcsx-redux`.
- **mipsel-none-elf toolchain** (binutils + GCC): built into `bin/mipsel-none-elf/`, used only to
  build OpenBIOS. The 5 GB build tree is deleted once the toolchain is installed.
- **OpenBIOS**: built with that toolchain inside the PCSX-Redux tree:
  `bin/pcsx-redux/src/mips/openbios/openbios.bin`. PCSX-Redux falls back to it on its own: with no Sony BIOS file a clean checkout
  works. **A `Scph7001.bin` in `bin/pcsx-redux/` is picked up first** (never committed: `bin/` is ignored); see "Which BIOS Redux runs".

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

## Local patches

`tools/redux-patches/*.patch` are our own diffs against `PCSX_REDUX_COMMIT`, applied in sorted
order by `ensure_pcsx_redux_source` right after checkout (see `tools/build_redux.sh`). Each patch
file opens with a `#`-comment header (what/why; `git apply` skips leading non-diff lines) followed
by plain `git diff` output. `tools/build_redux.sh --print-build-id` prints the `BUILD_ID` (which covers these files) and
`--check-stamp pcsx-redux-build` exits 0 when that stage's stamp holds it and the binary is there (read-only; used by
`tools/pc/redux_gpucap.py` to know the web server is the loopback one).

**Patches must be modify-only**: a patch may only change the contents of a file that already exists
in the pinned checkout. Creating, deleting, renaming, copying, or changing the mode of a file is not
supported — `assert_redux_patches_modify_only` classifies each patch with git's own read-only parser
(`git apply --summary`, which never touches any working tree or index) and `die`s with a clear
message, before anything is touched, if it reports a `create`/`delete`/`rename`/`copy`/`mode change`
line, or fails to parse the patch at all (an unparseable patch isn't trusted to be modify-only
either). Grepping each patch's own text for git's extended-diff headers (`new file mode`, `rename
from`, ...) was tried first and replaced: that only catches patches already in git's extended
format and misses an ordinary unified diff that creates or deletes a file via `--- /dev/null`/
`+++ /dev/null`, which has no such header line at all but which `git apply --summary` still
classifies correctly. Supporting create/rename patches (rather than rejecting them) was also tried
(see `redux_added_paths`, since removed) and dropped after review found real edge-case bugs in that
support (rename-detection defaults; tracking a patch-created file across a later changed/removed
patch) — modify-only is simpler and is all our patches actually need. It also keeps the identity
check itself simple: with every patch guaranteed modify-only, plain `HEAD` + `add -u` is always the
complete tracked content, since there's no create/delete/rename/copy a patch could introduce that
`add -u` would miss.

The patch set is part of the build's identity two ways:

- The checkout itself is self-verifying, not stamped: `pcsx_redux_source_valid` compares the whole
  tracked tree, not just each patch in isolation. It builds the tree `PCSX_REDUX_COMMIT` plus the
  current ordered patch set is expected to produce (`redux_expected_tree`: a throwaway
  `GIT_INDEX_FILE`, `read-tree $PCSX_REDUX_COMMIT`, `git apply --cached` each patch in order,
  `write-tree`) and compares it against the clone's actual tracked content right now
  (`redux_actual_tree`: another throwaway index, `read-tree HEAD`, `add -u`, `write-tree`) —
  neither ever touches the clone's real index or working tree. This catches a removed patch, a
  removed hunk, or any other tracked-file drift, including the empty-patch-set case; a per-patch
  "does this still reverse-apply" check can't, since a shorter or empty patch list just makes that
  loop vacuously pass. A checkout that is at the wrong commit, has a dirty submodule, or doesn't
  match that expected tree is repaired by `git reset --hard HEAD` to clear any managed tracked
  modifications *before* checking out the (possibly new) pin — never after, since a pin that
  touches the same tracked file as an installed patch would otherwise make `checkout --detach`
  refuse and exit before the reset meant to clear that patch ever ran — and then reapplying the
  current patches (untracked files — build output, the user's `Scph7001.bin`/save states — are
  never touched by any of this).
- The patches' combined sha256 feeds `BUILD_ID`'s flags fingerprint, so editing, adding or removing
  a patch invalidates every opaque stage's stamp exactly like a pins/flags change does (patches are
  expected to change about as rarely as pins). This is simple and correct but not fine-grained: a
  patch-only change still triggers a full clean rebuild of SDL3/toolchain/OpenBIOS too, even though
  only the PCSX-Redux native build actually depends on it. If that ever matters, do the incremental
  `make -C bin/pcsx-redux` by hand instead of going through the script (see `0001-*.patch`'s header
  for a worked example of when that was done).

Current patches:

- **`0001-spu-savestate-adpcm-kstopped.patch`** — fixes a savestate-load segfault:
  `AdpcmDecoder::saveTo`/`loadFrom` (`src/spu/adpcm.cc`) stored a voice's decode cursor as
  `int32(ptr - ramBase)`, with the `kStopped` sentinel (an all-ones pointer, for a voice that
  finished playback) relying on that arithmetic round-tripping. On a 64-bit host it doesn't:
  the truncated value restores a wild pointer, and the next block decode dereferences it. Fixed by
  giving `kStopped` its own explicit sentinel offset and, on load, mapping any offset outside
  `[0, spuMemSize)` to `kStopped` rather than dereferencing it. Diagnosed and fixed in
  `.team/redux-sstate-r1-report.md`; confirmed still present, unfixed, on upstream `main` (checked
  against `80d78dd6` on 2026-09-28). Reported upstream as
  [grumpycoders/pcsx-redux#2175](https://github.com/grumpycoders/pcsx-redux/issues/2175) (2026-09-28);
  drop the patch once a fix lands in a pin we move to. Confirmed in a GUI session too:
  `docs/stages.md`'s warp session 2 (`build/trace/play-20260927-warp14.log`) used 37 `savestate_loaded`
  events across the play session with no crash.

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

Builds default to `JOBS=12`: the Redux build stays at 12 although the project-wide cap (`tools/pc/jobs.py`, `PC_JOBS`) is 16 since 2026-10-22 (new 16-core CPU), because 16 C++ jobs at about 2.5 GB each (40 GB) would not fit under the `36G` cgroup cap below and would leave too little of the 62 GiB for the other lanes; it was raised from 6 when the machine got 62 GiB of RAM on 2026-10-09. Every heavy build step (`cmake --build`, `make`, `configure`'s
`make all-*`) runs inside its own transient `systemd-run --user --scope` cgroup, capped with
`MemoryHigh=$MEM_HIGH` (soft throttle, default `32G`), `MemoryMax=$MEM_MAX` (hard OOM-kill, default
`36G`, sized for 12 C++ jobs), and `MemorySwapMax=0`, plus `nice -n 19`. Override with the `MEM_MAX`/`MEM_HIGH`/`JOBS`
env vars (`JOBS` is clamped to 1..12: above 12 becomes 12, 0 or a non-number becomes 1, never unlimited). If a step is killed by the cap it fails the build with a message naming the cap and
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
  `6a5223a1` with OpenBIOS (the retained `build/trace/stdout.log` of 2026-09-26 13:34 says so; `Scph7001.bin` is dated that evening), headless. Not yet reported upstream.

## Which BIOS Redux runs

Redux's own search decides, not a flag of ours: with no `-bios` argument and no BIOS in its settings it loads a `Scph7001.bin` found next to the binary, else the
OpenBIOS fallback above. A scratch working directory **without** a `pcsx.json` does not change that (measured with `redux_rand.py`). **A scratch directory with a `pcsx.json` that has no BIOS key does**: `redux_libcard.py` writes one of its own (the card slots only) and Redux then ran **OpenBIOS even with `Scph7001.bin` beside the binary** (measured 2026-10-06, task m7-card-t1: no `-bios` gave `OpenBIOS detected (0b0359a7)`, `InitPAD` 167,611 cycles; with `-bios` the SCPH-7001, 39,324). So the five libcard captures made before that date ran on OpenBIOS (the BIOS of **those** logs is inferred from `InitPAD`'s cycle count, not recorded), and the tool now passes `-bios <Scph7001.bin beside the Redux binary>` by default (`--bios FILE`, `--bios none` for the old behaviour); each capture's `<variant>.bios` records the BIOS it ran on, and the file is checked against the output directory before anything starts (`redux_rand.check_inputs`). This is the one exception found to "the probes made since then most likely ran on the retail SCPH-7001" below; the other tools' `pcsx.json` handling was not examined. On the user's machine the file has been in
`bin/pcsx-redux/` since 2026-09-26 (19:41; the only retained log that shows OpenBIOS is `build/trace/stdout.log`, 13:34 that day), so **the probes made since then most likely ran on the
retail SCPH-7001 (US, CRC `502224b6`)**; the eight retained Redux logs from 2026-10-02 to 2026-10-04 that exist say so, the others were not recorded: the lines Redux prints at start-up are `Loaded BIOS: <path>` and `Known BIOS detected: SCPH-7001 (US)
(502224b6)` (OpenBIOS: `Loaded BIOS: .../openbios.bin`, `OpenBIOS detected (<crc>)`). A machine without the file runs OpenBIOS, and the measured BIOS-dependent numbers (kernel call
timing, event latencies, the card calls' durations, the generator's start value) may differ there. The earlier "OpenBIOS" wording in this file and in `docs/pc-port.md` was an assumption and
is corrected where it stood.

The BIOS is part of a measurement's conditions, so every Redux tool says which one it ran on (task biosid r1, 2026-10-04). `tools/smoke.py`'s `run_group` reads Redux's own start-up lines
(`Known BIOS detected: ...`, `OpenBIOS detected ...`, `Unknown bios loaded ...`, `Loaded BIOS: ...`) from its stdout whether or not `--log` is given (`Run.bios`; `smoke.bios_identity`, shared with
`redux_rand.py`), and each tool puts the identity into the evidence it retains; the BIOS image itself is never read. Where it lands: `smoke.py`, `redux_rand.py`, `redux_gte.py`, `redux_vram.py`,
`redux_gtemat.py`/`gtemat_check.py`, `redux_gpucap.py` and `redux_frame.py`/`frame_run.py` in the PASS/summary line (`BIOS SCPH-7001 (US) (502224b6)`); the JSONs `redux.json` (frame, `redux.bios`),
`redux.meta.json` (gte, `bios`), `kernel.json`, `libsnd.json`, `fncov` `default.json` and the `ramhash` files (`bios`); the strictly parsed probe logs, which cannot take a new line, have a sidecar
`<name>.bios` (`bios <identity>`: `libgpu/<exe>.bios`, `libcd/<exe>.bios`, `libcard/<variant>.bios`, `otmap/otmap.bios`, `gtemat/gtemat.bios` for the run's log and `gtemat/redux.bios` for a successful recording only: a failed refresh never changes the BIOS recorded beside the older results, and `gtemat_check.py` drops the old `redux.meta.json` before it refreshes, so a later `--reuse-redux` runs Redux again). A `--log` that names one of a tool's own outputs (`gtemat`: `gtemat.log`, `gtemat.bios`, `replay.in`, `redux.out`, `redux.bios`; `otmap`: `otmap.log`, `otmap.bios`) is a setup error (exit 2) before anything is written or started, since the log is published after the records and would replace them. A tool that runs Redux several times (ramhash, frame,
fncov, gpucap with `--redux-words`, and libgpu, libcd and libcard over their `--exe`/`--variant` runs) FAILs when the runs name different BIOSes (the libgpu/libcd/libcard runs all complete first, so each run's log and `.bios` stay as diagnostics). A run in which Redux printed no such line records `?` and says "BIOS unknown (Redux printed no BIOS start-up line)"; that
is not a failure by itself. The earlier records were not re-measured (user option A): those made before this change carry no BIOS field and say so where a later step reads them (`libsnd_check.py`,
`ramhash_compare.py`, `frame_run.py`, `gtemat_check.py`, `redux_gte.py --reuse-redux`).

## Boot smoke (`make smoke`)

`tools/smoke.py` boots a built disc image in PCSX-Redux, headless, and checks the game gets to its first stage and stays
alive. It is the coarse "does it still run" test that shifted and non-matching builds (M5) have to pass; the original image
and `build/us/MML.cue` (byte-identical to it) must pass too. Not part of `make check` (about a minute of wall time).

```
make smoke                                     # make disc, then the line below on build/us/MML.cue
.venv/bin/python tools/smoke.py [--cue build/us/MML.cue] [--elf build/us/main.elf] [--timeout 240]
                                [--frames 450] [--screenshots build/smoke] [--log build/smoke/redux.log]
```

It prints one line and exits 0 (pass), 1 (fail), 2 (setup error: no Redux binary, cue or ELF, a symbol missing from the ELF,
a `--log` file that cannot be opened, a `--screenshots` directory outside `build/` and the system temp directory) or
128+N (the wrapper itself was stopped by signal N):

```
smoke: PASS build/us/MML.cue (title @f1805, menu @f2316, stage @f2368, live 450 frames, longest gap between game frames 14, BIOS SCPH-7001 (US) (502224b6) [Scph7001.bin]) [47 s]
smoke: FAIL <cue>: <state> pc=<symbol+off> ra=<symbol+off> frame=N (<reason>) [N s]
```

`--elf` is the ELF of the build being tested (a shifted build has its own; the symbol addresses it reads move with it).
`--screenshots DIR` keeps two PNGs of the LIVE state (`live-mid`, `live-end`); they are game frames, so `DIR` must resolve
(symlinks followed) to somewhere under the repo's `build/` or the system temp directory, else exit 2 before anything runs,
and they are never committed. An `MML_SMOKE_SHOTS` in the caller's environment is dropped, not passed on.

### What it does

`tools/smoke.py` writes `smoke_syms.lua` next to the ELF (the addresses of the symbols in `SMOKE_SYMBOLS`, today
`Game_stage`, a signed byte at `Game_work+0x50`, and `Frame_vsync_count`; plus `Main_loop_lo`/`Main_loop_hi`, the extent of
the function in `SMOKE_RANGES`, today `Game_run_frame_loop`) and starts `bin/pcsx-redux/pcsx-redux -no-ui -lua_stdout -interpreter
-debugger -iso <cue> -run -dofile redux/boot_smoke.lua` under `nice -n 10`, in a process group of its own, in a scratch
directory with fresh memory cards (the real cards under `bin/pcsx-redux/` are never touched; the directory is deleted
afterwards). `-interpreter` because of the dynarec hang (Known issues above); `-debugger` so CPU exceptions are reported.
The script ends with `PCSX.quit(0|1)`, so Redux exits by itself once the result is written, and the wrapper only stops it
(SIGINT to the group, SIGKILL 5 s later; never `pkill`) at the wall-clock `--timeout`, or two seconds after the first
CPU-exception line on stdout (`First chance exception`, `Encountered reserved opcode`, `... unknown address`,
`Segmentation`: the strings are in `EXCEPTION_PATTERNS`). A `PASS` in the result file counts only if Redux then exited with
status 0 on its own: a hang until the timeout or a crash after it is `FAIL ... PASS was written but Redux did not exit ...`.
SIGINT, SIGTERM or SIGHUP sent to the wrapper stop the group and delete the scratch directory too (exit 128+N).

`redux/boot_smoke.lua` is a state machine on the `GPU::Vsync` event; every predicate is on RAM, none on a frame number, and
each state has a deadline in frames spent in it. A FAIL names the state whose step never happened:

| state | waits for | pad | deadline (frames) |
|---|---|---|---|
| `LOGO` | the stage-window word at `0x80100000` becomes `0x14`: LOGO.EXE's movie is over, `ROCK_NEO.EXE` runs and has loaded the title overlay | none | 4,000 |
| `TITLE` | `Game_stage == 1` and the window word `0x14` (the opening intro, "In a world covered by endless..."; a press skips it to the "PRESS START BUTTON" title, m7-gotitle1) | none | 2,000 |
| `MENU` | `Game_stage == 0`, window word `0x14` (New Game menu) | START every 120 frames | 1,500 |
| `STAGE` | window word `0x13` (the first stage overlay) | CROSS every 120 frames | 1,500 |
| `LIVE` | `--frames` (450) more frames: window word unchanged, the main loop's heartbeat in every window of 60 vsyncs (below), a screenshot that is not (nearly) one colour | none | n/a |

The heartbeat is the main loop's frame-end store to `Frame_vsync_count` (`0x80098888`): the VSync callback adds 1 per vsync
(an interrupt), the main loop (`Game_run_frame_loop`) stores 0 once per game frame. The word's value cannot tell them apart (a hang
with interrupts disabled leaves it constant, a hang with interrupts on keeps it rising by 1, and at 60 fps a repeated value is
legitimate), so the script puts a Write breakpoint (`PCSX.addBreakpoint(addr, "Write", 4, ...)`) on the word and counts the
stores whose `pc` lies inside the main loop's function (`Main_loop_lo` < pc <= `Main_loop_hi`, from the ELF; Redux calls the
invoker just before the store, with `pc` at the store). Such a store executes only when main-loop code runs, so a frozen guest
cannot produce one. At each vsync the count is compared with the last sample: more is a beat, and `LIVE` fails with `main loop
stopped` if 60 vsyncs pass without one. The invoker returns `true` (a `false` deletes the breakpoint; only the default invoker
pauses, so nothing pauses Redux or prints), runs under `pcall`, and the breakpoint object lives in `MML_SMOKE` (its finalizer
removes the breakpoint). Not the RAM checksum or the vsync counter: the emulator delivers vsyncs, and interrupt handlers (the
same callback, BIOS and library counters, stacks) keep changing RAM, while the guest's main loop is hung. Measured on the
original disc: a beat every 1-2 vsyncs in the first stage, worst gap 14 vsyncs in 300 LIVE frames (stage opening); a guest
looped on `j .` in the pacing wait, or with interrupts disabled, gives no beat. Blind spots: a hang that begins in the last 60
frames of `LIVE`; and the check assumes the frame-end store stays in `Game_run_frame_loop` (if a decompilation moves it into a
helper the smoke fails with `main loop stopped` from the first frame, and `SMOKE_RANGES` in `tools/smoke.py` is the one place
to point at the new function; a rename of `Game_run_frame_loop` is a setup error, not a silent pass).

On the original disc (interpreter): title at about frame 1,800 from boot, menu about 500 frames later, stage 50 after that.
The window word is a property of the overlay loaded at `0x80100000`, which does not move in a shifted build; `Game_stage`
lives in main and does, hence `smoke_syms.lua`.

### Reading a FAIL

- `<state>` is where it was waiting. `LOGO` with `pc` in `VSync`, `CD_sync` or the CD functions: the boot stalls on the disc;
  `MENU`/`STAGE` with `pc` in an idle loop: the game runs but never got the predicate (a wrong button, a changed predicate).
- `pc`/`ra` are the guest registers at the last vsync (or at the exception), resolved to `symbol+offset` against `--elf`
  when they fall inside one of its functions or objects; a plain hex address is the BIOS (`0xbfc...`), an overlay
  (`0x8010...`), or a build whose ELF is not the one given. After a CPU exception, `ra` names the caller of the bad jump.
- `(CPU exception: ...)`: the line Redux printed, e.g. `32-bit read from unknown address: 8ffffff0` (a jump into nowhere).
- `(deadline of N frames missed)`, `(wall-clock timeout of N s)` (the machine was slow, or the game hung; the last state and
  registers are from the last 60-frame report), `no result` (Redux crashed or never started the script; the last output
  lines are shown, `--log FILE` keeps all of them).
- `smoke: setup error: ...` (exit 2) means nothing was run.

## VRAM comparison (`make pc-vram`)

`tools/pc/redux_vram.py` runs the software GPU's synthetic scenes through PCSX-Redux and compares VRAM (`docs/pc-redux.md`,
"Comparing with PCSX-Redux"). Same launch discipline as the boot smoke: one headless process (`nice -n 10 pcsx-redux -no-ui
-lua_stdout -interpreter -softgpu -debugger -memcard1/-memcard2 <scratch> -exe <player> -run -dofile redux/gpu_vram.lua`) in its
own process group, a scratch directory, a wall-clock timeout, SIGINT to the group on timeout, never `pkill`. It differs from
`tools/smoke.py` in what it boots: not a disc but a small PS-X EXE of our own (`tools/pc/redux/gpu_player.S`, loaded with
`-exe`), and in the renderer: `-softgpu` is passed explicitly (`-no-ui -openglgpu` core-dumps without a window; the default
renderer gave identical VRAMs). The Lua side uses `PCSX.getMemPtr`, `PCSX.addBreakpoint(addr, 'Exec', 4, cause, invoker)`,
`PCSX.getRegisters` and `PCSX.quit`; it has no VRAM accessor, so the guest reads VRAM back with GP0(C0h) into RAM and Lua dumps
that RAM. The guest follows psx-spx's ready bits: GPUSTAT bit 26 is waited on before a command word only (its parameters and
the A0h image data follow at once), bit 27 before each GPUREAD word, every wait bounded; the GPUREAD words of the scenes' C0h
reads are logged and compared as well. Redux ends a CPU->VRAM transfer that is still waiting for data on GP1(00h), not on
GP1(01h) (measured). The final readback follows the same protocol (command word only after bit 26 reads 1) and its failures
are told apart in the guest's error word: bit 32 (bit 26 never came: nothing of the readback is written), bit 16 (the command
was sent but no read data came: Redux, for a transfer left waiting, which it does not signal in bit 26), then GP1(00h), a new
wait for bit 26 and a second readback; when that fails too, bits 64 and 8 (no image for the scene). The player does not infer
a pending upload from either symptom. The exporter's own guards (a primitive before E3h/E4h, a scene whose primitives change
nothing) are in `docs/pc-redux.md`, "Comparing with PCSX-Redux" ("How it runs", step 1). Everything
the runner writes (`--out`, `--log`, the scratch `build/pc/vram-work`) must be under the repo's `build/`, unlike the smoke's
temp-directory allowance. The scene blob, the symbol addresses and the result path reach the script through the environment variables
`MML_VRAM_PLAN`, `MML_VRAM_SYMS` and `MML_VRAM_RESULT`. The differences are judged against `config/pc_vram_acknowledged.yaml`
(`docs/pc-redux.md`, "Comparing with PCSX-Redux"): exit 0 when every one is listed. About 70 s; not part of `make`, `make check` or `tools/ci_local.sh`.

## libgpu probe (`tools/pc/redux_libgpu.py`)

`tools/pc/redux_libgpu.py` measures the original libgpu in PCSX-Redux for the HLE (`docs/pc-port/libgpu-hle.md`, "libgpu HLE", "Measured
record"). Same launch discipline as the others: one headless process (`nice -n 10 pcsx-redux -no-ui -lua_stdout -interpreter
-debugger -exe <built EXE> -run -dofile redux/libgpu_probe.lua`) in its own process group, a scratch directory under
`build/pc/libgpu-work`, a timeout, SIGINT to the group, never `pkill`. It boots the built `ROCK_NEO.EXE` or `SLUS_006.03` (the
library is the one linked into that EXE: `--exe main|logo`), lets the EXE's crt0 run and takes over with a stub of ours
(`tools/pc/redux/libgpu_stub.{S,ld}`, assembled under `build/`) that calls one library function per step with the arguments
the Lua side puts into a mailbox. The Lua side uses `PCSX.addBreakpoint(addr, 'Write', 4, ...)` on GP0/GP1 and the DMA2/DMA6
registers (the written value is not passed to the callback: the script decodes the `sw` at the pc and reads its register),
walks a started channel-2 linked list in RAM, and `'Exec'` breakpoints at the stub's points (call, return, idle) for the
return value and the cycle count. The plan (about 4600 steps, one library call each) and the symbol addresses reach it through
`MML_LIBGPU_PLAN`; the raw log goes to `build/pc/libgpu/<exe>.log`. The stub also reads the real DMA2/DMA6 CHCR (before the call, after it, and in
the wait that precedes each next step), the Lua side stamps every DMA register store with the CPU cycle counter, and a
Read breakpoint on `0x1F8010A8`/`0x1F8010E8` counts the stub's own reads, so a wait on the wrong address fails the run; a wait
that expires fails it too (a `nowait` step skips the wait on purpose). The tool parses the log (`parse_log`, tested without Redux
in `tests/test_redux_libgpu.py`) and prints one block per step: the words, their order, the DMA registers and lists, the
return value and cycles, and the bytes of the memory the step looked at (filler rows trimmed). `--only SUBSTRING` runs a subset
(the `ResetGraph(0)` that initialises the GPU always runs first), `--list` prints the steps. Exit 0 the run completed, 1 it
failed (CPU exception, timeout, Lua error, an expired DMA wait, a stub that did not read the CHCR addresses), 2 setup error (no
Redux, no built EXE, an `--out` outside `build/` or not usable, an unusable scratch directory; one line on stderr, no traceback). About 3 s per
EXE; needs `make redux` and `make`; not part of `make`, `make check` or `tools/ci_local.sh`. Limits are in `docs/pc-port.md`.

## libcd probe (`tools/pc/redux_libcd.py`)

`tools/pc/redux_libcd.py` measures the original libcd in PCSX-Redux for the CD model (`docs/pc-port/cd-layer.md`, "CD layer", "Measured record"). Same launch discipline as the libgpu
probe: one headless process (`nice -n 10 pcsx-redux -no-ui -lua_stdout -interpreter -softgpu -debugger -memcard1/-memcard2 <scratch> -iso <cue> -exe <built EXE> -run
-dofile redux/libcd_probe.lua`) in its own process group, a scratch directory under `build/pc/libcd-work`, a timeout (default 900 s), SIGINT to the group, never `pkill`. The
**disc image is in the drive** (`-iso`, default `build/us/MML.cue`, only read): the library's reads need a real disc. It boots the built `ROCK_NEO.EXE` or `SLUS_006.03`
(`--exe main|logo`), lets the EXE's crt0 run, and at the function crt0 calls (an Exec breakpoint, `Game_run_frame_loop` / `Logo_main`) loads our stub (`tools/pc/redux/libcd_stub.{S,ld}`,
assembled under `build/`, at 0x801E0000) and points pc at it. The stub loops over a mailbox (function address, four arguments, a repeat count and delays) and calls one **library
function** per step (`CdInit`, `CdReset`, `CdControl`, `CdControlB`, `CdSync`, `CdMix`, the two callback setters, `ResetGraph`, and the library's `CdStatus`/`CdLastCom`/`CdMode`/`CdLastPos`
getters); the library's callbacks are two small entries of the stub that report to Lua (`cb_sync_entry`, `cb_ready_entry`), and the ready one can take sectors with `CdGetSector`
like the game's ring does (`take`). The Lua side uses `PCSX.addBreakpoint(addr, 'Write'|'Read', 1, ...)` on the four controller ports `0x1F801800..3` (the written value is not
passed to the callback: the script decodes the `sb` at the pc and reads its register; for a load it notes the destination and reads it two instructions later; the register index
last written to 0x1F801800 is tracked, since ports 2 and 3 mean different registers per index), `'Exec'` breakpoints at the stub's points (call, return, idle) for the return
value and the CPU cycle counter (`PCSX.getCPUCycles`, 33,868,800 a second), and for each `take` it matches the bytes that landed against the image to say which sector and offset
they came from (offsets and counts only; the destination is pre-filled with 0xA5 to count the bytes `CdGetSector` really wrote; the take buffer wraps inside a base and end the plan
gives, so a long read cannot run over it). **Callbacks that call the library** (`cbctl` steps): the stub's callbacks have stack frames and, when a step's `cbctl` asks, make a library call
themselves through `cc_run` (`CdControl`/`CdControlB`, a command, optionally after `CdSync(1)` and after a number of earlier callbacks); Lua logs `ccsync`, `ccall`, `cret` and `cbend`
lines (call and return times and values, where the callback ends), so the order of the nested interrupts and callbacks is visible (`docs/pc-port.md`, "Measured record", Q12).
The plan (818 steps, 18 cases and the always-run `ctrl` controls after the init steps) and the symbol addresses reach it through `MML_LIBCD_PLAN`, the verdict through `MML_LIBCD_RESULT`; the raw log goes to `build/pc/libcd/<exe>.log` (kept for a failed run too).

The tool parses the log (`parse_log`, tested without Redux in `tests/test_redux_libcd.py`) and prints **one line per step**: the command bytes the library wrote, each interrupt
as `INT<n>@<ticks>(<response bytes>)` from the command's write (a run of INT1 as its first two and the gaps between them), the callbacks with the interrupt number and result
bytes the library passed, the return value and how long the call took, the volume stores, the takes, the bytes of the result buffer. Times are model ticks (1/9000 s = 3763.2
cycles); `--cycles` prints CPU cycles, `--full` one event per line, `--raw` every port access too. `--only CASE` runs the named cases (exact names; the init steps always run),
`--list` prints the steps. **A PASS needs evidence**: the probe's own `PASS steps=N` is checked against the log (`validate`): the final `done` marker, every step logged with the plan's name, function and
arguments, every call returned, every step finished (`idle`, status-port count), the plan's expectations (command byte, a response interrupt, **a second response (INT2) where a case measures one, with the response bytes read through port 1** (a SeekP or Init and the `CdSync(0)` that waits for it are one pair: the INT2 may come in either step), INT1, ready and sync callbacks, takes (located in the image where the case's facts name a sector), the volume stores of `CdInit`/`CdReset(1)`/`CdMix`, callback calls paired with returns, **every planned memory look present whole (tag, address, length; the bytes are never judged)**; the per-case audit is in `docs/pc-port.md`, "Measured record"), **every callback entered and left (`cbend`, last-in first-out)**, the sector identification Q9 rests on (header and location, or a stated `ambiguous`), both sync callbacks of Q12's callback-in-callback steps, parameter bytes, callback result bytes, and **a mechanical deletion sweep** over the log shape (`tests/libcd_sweep.py`: every kind of observation removed, and every field that can be unrecovered (a port line's byte or register index) blanked, in every case's measuring steps must fail `validate` unless listed with a reason; volume and parameter bytes count only when recovered, and every Init and `ack`'s SeekP needs a sync callback across the command and its wait; `MML_LIBCD_REAL_LOG=build/pc/libcd/main.log` runs it on a retained capture), and the
**`ctrl` controls**, which run with every `--only` and install the callbacks they need themselves (the instrumentation seeing 4 index stores, 5 status reads, 3 loads of the response FIFO and 4 loads of port 3 from a stub routine that makes exactly those, a SeekP with its INT2, response bytes and sync callback, a read with INT1,
ready callback and take, a Pause with its INT2); a selection that needs a callback no earlier step installed is refused before Redux starts (exit 2); anything missing is a FAIL (exit 1) and the raw log is kept. Every output file is checked before Redux starts and written without following a symbolic link; a file with more than one hard link is refused (exit 2).
Exit 0 the run completed, 1 it failed (CPU exception, timeout, Lua error, a plan the probe did not finish, missing evidence), 2 setup error (no Redux, no built EXE or image, an unknown `--only` case,
an `--out` outside `build/` or not usable, a symlinked or hard-linked output, an unusable scratch directory; one line on stderr, no traceback), 128+n a terminating signal. About 60 s for the whole plan (the `readpos` case, 50 steps, alone about 3 s: ReadN/ReadS with a position and no Setloc of ours, `docs/pc-port.md` Q14); needs `make`
(the EXE and the image: `make disc` for the default one) and `make redux`; not part of `make`, `make check` or `tools/ci_local.sh`. Limits are in `docs/pc-port.md`.

## libcard probe (`tools/pc/redux_libcard.py`)

`tools/pc/redux_libcard.py` measures the memory-card calls and their events for the card HLE (`docs/pc-card.md`, "Memory card", "Measured record"; M7 task 19). Same launch
discipline as the libcd probe (one headless process in its own process group, `nice -n 10`, a scratch directory under `build/pc/libcard-work`, timeout, `-memcard1/-memcard2` fresh files
there; the disc is in the drive but only the EXE is used), with `redux/libcard_probe.lua` and the stub `tools/pc/redux/libcard_stub.{S,ld}` (at 0x801E0000). The run's working directory is
its scratch directory, which holds a `pcsx.json` of its own (`Mcd1Inserted` true, `Mcd2Inserted` false for `--variant nocard`: this is how Redux expresses an empty slot; the file in
`bin/pcsx-redux` is never touched). The card functions are **BIOS** calls (the EXE has 8-byte wrappers), so what is measured is the BIOS Redux loaded ("Which BIOS Redux runs"). **This tool's `pcsx.json` names no BIOS, and then Redux runs OpenBIOS even with `Scph7001.bin` beside its binary** (measured 2026-10-06 in task m7-card-t1: a run with no `-bios` reported `OpenBIOS detected (0b0359a7)` and `InitPAD` took 167,611 cycles, the same as in the five captures made before the BIOS was recorded; with `-bios` the file's SCPH-7001, 39,324): the tool passes `-bios <Scph7001.bin beside the Redux binary>` when that file exists (read only, never copied), `--bios FILE` names another, `--bios none` restores the old behaviour. The five earlier captures were OpenBIOS's; against SCPH-7001's, **302 of the 343 returns are equal** and the other 41 are 9 returns of calls that have none (`StartPAD`, `_new_card`), 27 `VSync` counters and 5 wait masks, none of any other function (`tools/pc/libcard_compare.py OLD_DIR NEW_DIR`, `docs/pc-card.md`, "Measured record, T1 r2"; r1 said "all 343", which was wrong). The probe sees an event delivery by a Write
breakpoint on the status word of each of the 8 control blocks in the kernel's event table (`0x4000` stored = delivered, `0x2000` = taken by `TestEvent` or `UnDeliverEvent`): the hardware class
`0xF0000011` is delivered inside the kernel and never passes the B-call vector, so an Exec breakpoint on that vector would miss it, and polling alone has the poll loop's granularity; the
stub's own `TestEvent` polls are the second observer and `validate` demands that they agree, **each hit with its own ready-to-busy transition**. Two more observers keep the first honest: the 8 status words read **straight from RAM** at the start and the end of every step (`evs`), and the probe's own counters per step of the stores it saw per event (`evn`), of the B-vector calls (`kbn`: an Exec breakpoint on `0x800000B0`, function 7 `DeliverEvent` and 0x20 `UnDeliverEvent`, live in every step) and of the vertical blanks (`vsn`); `validate` replays each step's store lines in order (ready and busy alternate, every value decoded, the end state equals the RAM read, the next step starts where this one ended) and checks the lines against the counters. `redux_libcard.py --revalidate DIR --variant V` judges a retained capture (`DIR/V.log`) against the current plan without Redux; `MML_LIBCARD_REAL_LOGS=build/pc/libcard` makes `tests/test_redux_libcard.py` run the deletion and field-blanking sweeps, kind-wide and per step, on the retained captures. A run that was stopped at the timeout is never a PASS. The breakpoint's store address is compared physically (the kernel addresses its table through
KUSEG), and the stored value is the register at the store (the instruction is `sw`). Vertical blanks are counted from the `GPU::Vsync` log lines, not a nominal 564,480 cycles. Nothing
is written to a card except a formula pattern of ours.

**Card images and snapshots (task m7-card-t1).** `--variant fresh|gameseq|newcard|unfmt|badhdr|baddir|full|populated|popfmt|dirty|stale` add the cases of `docs/pc-card.md`, "Measured record, T1". The card file of slot 1 (slot 2 for `stale`'s empty slot: `SLOT2_EMPTY`) can be an image built by `tools/pc/mcd_inspect.py` from a formula (`VARIANT_IMAGES`; the files are written into the scratch directory and passed as `-memcard1`/`-memcard2`); a step's `cards` list makes the probe copy the card file at the end of the step to `<scratch>/snap/<tag>.mcd` and log `card <tag> slot=N len=131072 fnv=H`; `validate` checks the copy's length and hash, the retained record is `<variant>.cards.txt` (`mcd_inspect.py`'s structural description of each copy, "changed since" the one before; never bytes): a **structured record** since r2, parsed by `mcd_inspect.parse_description`, one body per `card` line of the log, required complete by `--revalidate` and by a live run (`cards_problems`). A plan step's `expect` (`ret` `fd`/`nonzero`, `start_ready` a list of events) makes `validate` demand a set-up call that worked and the stale flags that were meant to be there when the call under test starts. `mcd_inspect.py build NAME OUT` publishes under `build/` only (`buildpath`: no symlinked or hard-linked target, exit 2). **What Redux cannot do:** the card file is read once at start (the buffer is C++-private; there is no Lua API for it and none to change `Mcd1Inserted` at run time), so a card cannot be replaced or inserted while the game runs; a NEW is reachable only through the BIOS's own state (`newcard`: no `_bu_init`). The stub has `r_peek(rounds, mask)`: a read of the 8 status words that never takes an event (`TestEvent` would reset it) and returns the lowest ready masked event's index + 1; the `stale` trials use it to start a call within ~34 cycles of a hardware-class flag showing, because the kernel resets such a flag about one vblank after delivering it. Software-class flags persist, so a settle of a few vblanks is enough for them.

## OT map probe (`tools/pc/redux_otmap.py`)

`tools/pc/redux_otmap.py` maps the game's own ordering tables and primitive buffers (`docs/pc-ordering.md`, "Game ordering tables and
primitive buffers"). It does not launch Redux differently from `make smoke`: it runs `redux/boot_smoke.lua` (so the same boot,
liveness and failure rules, `docs/emulator.md` "Boot smoke") with the environment variable `MML_SMOKE_PROBE` set to
`redux/otmap_probe.lua`; the boot script `dofile`s that file just before it reports the run as running (unset, nothing changes).
The probe is passive (Exec breakpoints on the library entry points, reads of RAM and the scratchpad; it writes no memory and no
register) and gets its addresses from a generated `otmap_syms.lua` (`MML_OTMAP_SYMS`), the log path from `MML_OTMAP_LOG`. At every
`DrawOTag` it walks the 24-bit chain through RAM (a limit of 1,048,576 tags; an unterminated or out-of-RAM chain is counted, not
followed). The runner uses a scratch directory under `build/pc/otmap-work`, keeps the raw log in `build/pc/otmap/otmap.log` and
refuses an `--out`, `--log` or final `otmap.log` that resolves outside `build/` or is a symlink (checked before Redux starts or
any file is opened). The first stage runs `--frames` frames (default 1200, ~60 s); the game plays itself (no input beyond the
smoke's own title and menu taps), so states the game only reaches by input (the SUPPORT overlay) are not covered.

A run counts only if the probe finished cleanly. The probe records a handler error or a failed log write (`error` lines, counted)
and writes the log's last line, `end errors=N frames=M`, only in its final dump: `boot_smoke.lua`'s `finish()` calls the optional
`MML_SMOKE.on_finish` hook right before `PCSX.quit`, and the probe stops its intermediate dumps from then on (the quit takes effect a
little later). The runner exits 1 for a log without that line (cut-off run, final dump not written, only an earlier snapshot left),
with an `error` line or a non-zero error count, with no LIVE frame and chain, or with an `end` frame count that is not the sum of the
phases.

## libsnd probe (`tools/pc/redux_libsnd.py`)

`tools/pc/redux_libsnd.py` measures the sound-library calls the game makes (`docs/pc-port/libsnd-libspu-stubs.md`, "libsnd/libspu stubs"). Like the OT map
probe it runs `redux/boot_smoke.lua` (title, New Game menu, first stage, `--frames` live frames, default 450, ~50 s) with
`MML_SMOKE_PROBE` set to `redux/libsnd_probe.lua`; the probe is passive (Exec and Read breakpoints, no memory or register write) and gets
its addresses from a generated `libsnd_syms.lua` (`MML_LIBSND_SYMS`: the 24 functions, the return site `jal + 8` of every call to them in
main.elf, main's non-C functions as the library's text ranges, `Game_stage`, gp), the log path from `MML_LIBSND_LOG`. A call is
logged at the function's entry (`a0..a3`, `ra`, `from=game|lib` by whether the caller's pc is in the library's text) and its `v0` at the
return site, matched to the pending call by `ra`. At each `SsVabOpenHeadSticky` it reads the VAB header as numbers (file size, programs,
tones, VAGs, the sum of the VAG size table), counts the head bytes the call changed in place (offset ranges only) and puts a Read
breakpoint on the head that lives until `SsVabClose`; every load from it is counted per (phase, id, caller side, offset, width).
Facts only: addresses, arguments, return values, sizes, counts and offsets; never memory contents.

The tool prints the calls and the distinct returns per smoke state, the `SsSetReservedVoice` sequence, per bank the header numbers, the
in-place change and the number of `SsVabTransBodyPartly` calls against the two counts the header implies, and the head reads per phase.
The raw log goes to `build/pc/libsnd/libsnd.log`, the full ordered call sequence and the analysis to `libsnd.json`
(`tools/pc/libsnd_check.py`, `make pc-libsnd`, reads it). A run counts only if the smoke passes and the probe finished cleanly (the `end`
line, written by the final dump `boot_smoke.lua`'s `finish()` triggers through `MML_SMOKE.on_finish`; no `error` line; **every logged call
has its `ret` line** (a call without one is evidence the probe lost, never a call that "need not return": the run fails naming the
sequence numbers and functions, and the probe reports a pending-call list that overflows its 64 entries as an `error` line instead of
dropping the oldest quietly); every open has its `vab` line); every output stays under `build/` (an `--out`, `--log` or output that
resolves outside, is a symlink or, when it exists, is not a plain file with exactly one hard link is exit 2, checked before Redux starts;
the writes go through `redux_libcd.write_output_file`, which opens without following a link and checks the open descriptor before the
truncation; Redux's stdout goes to a file in the private scratch directory, never to a name the caller chose (`smoke.run_group` opens its log with a plain `open("wb")`, which follows links), and `--log` is published from it through the same call after the run, failed and interrupted (SIGINT/SIGTERM) runs included (the probe log `libsnd.log` too), so a link put there during the run is refused and its target stays unchanged; `--out` is created before anything inside it is opened); exit 0 / 1 / 2 / 128+n as the other probes. `tests/test_redux_libsnd.py`: Redux mocked.

## Kernel-call probe (`tools/pc/redux_kernel.py`)

`tools/pc/redux_kernel.py` measures the BIOS kernel calls the game makes and three facts the HLE of `docs/pc-port/kernel-and-events.md`, "Kernel and events" and
`docs/pc-port/libgte-set-up-and-libsys.md`, "libgte set-up and libsys" assumed (M7 task 3, study `.team/m7-design-r1-report.md` A.1, C.3, C.5 item 2). Like the libsnd probe it runs
`redux/boot_smoke.lua` (title, New Game menu, first stage, `--frames` live frames, default 450, ~60 s) with `MML_SMOKE_PROBE` set to
`redux/kernel_probe.lua`; the probe is passive (Exec and Write breakpoints, register reads; one opt-in register write, below)
and gets its addresses from a generated Lua chunk (`MML_KERNEL_SYMS`), the log path from `MML_KERNEL_LOG` and the page-hash code from
`MML_KERNEL_FNV` (`redux/ramhash_fnv.lua`).

**What is watched.** The list is built from `build/us/main.elf` and `objdump -d`, never typed: every function whose body is the BIOS call
shape (`li t2,0xA0|0xB0|0xC0; jr t2; li t1,N`, or `li a0,N; syscall`) and that main calls with a `jal` (47), plus the library functions the
probe names (`InitGeom`, `__main`, the card, pad and root-counter calls), 56 in all, with the return site `jal + 8` of each of 247 call
sites. A call is logged at the entry (`a0..a3`, `ra`, `from=game|lib|ovl` by the caller's address, `th=` the running thread, read from
the kernel words at 0x108/0x110) and its `v0` at the return site, matched by `ra` per thread. Three kinds of call have no return line by
design and are counted in the `end` line: calls from overlays (no return site is watched there), `ReturnFromException` (never returns),
and a `ChangeTh` whose thread was abandoned (restart pattern: the slot's `OpenTh` return clears the thread's pending stack and logs a
`clear` line). A run counts only if the smoke passes, the `end` line is there with `errors=0`, `calls == rets + unwatched + cleared +
pending`, nothing but `ChangeTh`/`CloseTh` is left pending (at most 4, the contexts suspended at the end), a LIVE frame exists, and the two
measurements below have their evidence.

**InitGeom.** The 32 GTE control registers are read at the entry of `InitGeom`, before the call and after it (`cp2c` lines), and compared
with the seven writes `src/pc/psyq/libgte.c` makes (parsed from that file, so a change of the HLE is judged at once); verdict `MATCH` or the
list of differing registers. The state the call finds is whatever LOGO left, so a register the library may not write cannot be told from one
it writes with the same value. `--poison-geom` (`MML_KERNEL_POISON=1`) is the one active step: at the entry of `InitGeom` the probe writes
`0x5A5A0000 + i` into control registers 24..30, so every register the library really writes shows. It is opt-in and the smoke still has to
pass. The flag changes only the guest write, never the output directory: a poisoned run is
`.venv/bin/python tools/pc/redux_kernel.py --poison-geom --out build/pc/kernel-poison`, and choosing that directory is explicit (without
`--out` the poisoned capture would replace the passive one in `build/pc/kernel/`; the log's header says `poison=1`).

**`__main`.** From its entry to its return the probe counts the instructions executed (an Exec range breakpoint over main's text), the
distinct pcs, the stores to RAM (a Write breakpoint over the 2 MiB) and, as a second witness, how many of the 512 4 KiB pages hash
differently. A control window (from the return to the next kernel call) shows the store breakpoint and the hashes can see a change.
`.ctors` evidence is static: ELF sections, symbols matching ctor/dtor/init_array, the mentions in `main.map` and `main.ld`.

Outputs `build/pc/kernel/kernel.log` (the raw log, kept for a failed run too) and `kernel.json` (schema 1: the call sequence, per-state
counts against A.1, the InitGeom table, `__main`, the `.ctors` evidence); everything stays under `build/` (`--out`/`--log` outside, a
symlink, or an existing output that is not a plain single-link file is exit 2, checked before Redux starts, and so is any two of the
final log, the JSON and `--log` being the same file; writes through `buildpath.publish_confined`: the rule judged again at the write,
the directories walked with descriptors opened without following links (a directory swapped for a link during the run is exit 2, the
outside untouched), a temporary file in the same directory, fsync, rename, so an existing complete file survives a failed write;
Redux's stdout goes to the private scratch directory and `--log` is published from it afterwards, also for
failed and interrupted runs). Exit 0 / 1 (smoke failed, timeout, CPU exception, malformed or incomplete log) / 2 setup error / 128+n a
terminating signal. Facts only (names, addresses, values, counts). Not part of `make`, `make check`, `make pc-test` or `tools/ci_local.sh`; no
`make` target. Tests with Redux mocked: `tests/test_redux_kernel.py`.

## BIOS random generator probe (`tools/pc/redux_rand.py`)

`tools/pc/redux_rand.py` measures BIOS A(2Fh) `rand` and A(30h) `srand` for the PC's generator (`docs/pc-port/bios-random-generator.md`, "BIOS random generator"; task psxrand r1). Own guest `tools/pc/redux/rand_player.S`
(wrapped as a PS-X EXE like `gpu_player.S`, loaded with `-exe`), `redux/rand_probe.lua` (writes the plan in at the guest's `sync_point`, reads one result word per step at `finished_spin`),
headless as `redux_vram.py` (`-no-ui -interpreter -softgpu`, own process group, `nice -n 10`, a scratch directory under `build/pc/rand-work`, timeout); `--runs` runs must agree. Everything it
writes is under `build/pc/rand/`, every file a fixed name (`redux.rand`: the plan and the results, numbers only; `redux.log`: Redux's stdout of the last run; `pc.plan`/`pc.result`: the replay's files; `game.log` and `game-redux.log` of `--game`), so no output path is user-chosen and there is no `--log`. `--out` is checked as the other tools' (under `build/`, no symlink in it or its ancestors); an input (the Redux binary, `--bios`, `--cue`, the ELFs, `--replay`) that resolves (`realpath`, plus device/inode against the entries of `--out`) into `--out` or the scratch directory is exit 2 before anything is created or started. Only the fresh `mkdtemp` child of `build/pc/rand-work` is removed. `--game` runs the boot smoke with the passive `redux/rand_game_probe.lua` (an
Exec breakpoint on `rand` and on every `jal rand` + 8 of main, `st00`, `st01` and SUPPORT) and fits the game's own results to the sequence. **Which BIOS:** a plain scratch directory does not
make Redux use OpenBIOS: it prints `Loaded BIOS: .../Scph7001.bin` and `Known BIOS detected: SCPH-7001 (US)` (the user's file next to the binary), and the tool records that line in `redux.rand`;
`--bios FILE` passes `-bios` (the OpenBIOS image is `bin/pcsx-redux/src/mips/openbios/openbios.bin`, given as a path: Redux resolves a relative one from the scratch directory, where it is not
found). `--delay N` spins N iterations before the first `rand` (the start value does not depend on it; the spin stays in the plan the PC replays). `--game` validates the probe's footer (`end calls= rets= errors=`: once, no errors, one return per call, calls numbered 1..N), fits the offset on the first 64 results and then checks every result; `--bios FILE` reaches that run too, and `game.log` starts with `bios ...` / `redux ...` lines (the BIOS decides the start value, so a game run's evidence names it). Exit 0 / 1 a difference or a failed run / 2 setup error / 128+n a signal. ~5 s (the plan),
~50 s (`--game`); not part of `make`, `make check`, `make pc-test` or `tools/ci_local.sh`; no `make` target. Tests: `tests/test_redux_rand.py`.

## libgte matrix probe (`tools/pc/redux_gtemat.py`, `make pc-gtemat`)

`tools/pc/redux_gtemat.py` measures the libgte matrix and light calls (`docs/pc-port/libgte-set-up-and-libsys.md`, "libgte set-up and libsys"). It is an **active**
probe in the style of the libgpu one: Redux boots the built `ROCK_NEO.EXE` (`-exe`, `-interpreter -softgpu`, `nice -n 10`, own process
group, timeout), its crt0 runs, and at `main`'s entry (`Game_run_frame_loop`) `redux/gtemat_probe.lua` copies the stub `tools/pc/redux/gtemat_stub.S`
(assembled under `build/`, load address 0x801E0000) into RAM and points `pc` at it. The stub runs one **library function** per step: the Lua
side writes the step's mailbox (function address, `a0..a3`, the 64 GTE register values to load, by default a fixed formula
`i * 0x9E3779B1 + 0x7F4A7C15`) and its input buffers (0x801C0000.., our own data), the stub loads the registers (interrupts off, COP2 on; data
15, 28, 29 and 31 are not plain stores and are skipped), calls the function and stores `v0` and the 64 registers; the Lua side logs them
with the buffers the step asked to see. The plan is a Lua file generated per run (in chunks of 200 steps: LuaJIT allows 65,535 constants
per function); the cases are built by `make_steps` (hand-picked edges plus `--count` seeded random cases per function, default 300).
Cases the original cannot survive are not planned: `SetFogNear` with `h = 0` and `ratan2` with a zero maximum and `INT_MIN` as the other argument (`(0, 0)` itself returns 0 and is planned) did not return in the probe stub (Redux with OpenBIOS; the runs timed out, the mechanism is not known), **a sum beyond 31 bits stops in an overflow trap** (a zero sum of squares used to be listed here as a hang: it is not, `VectorNormal`/`VectorNormalS` return 0 and a zero vector, IR0 0x1C6C, and are planned since sweep72), `SquareRoot0` of a negative number is in the default plan (22 fixed, 90 power-edge and the random negatives, 412 of the default 1,071 cases): the original returns a value, and the PC HLE reproduces it, derived from those Redux observations (and a Read watch over RAM during each call, which saw one halfword read per call) as a black box (T9zz3 r3); the other stops are tested natively in `pc_libgtetest`, each in a child process. The `ratan2` plan contains every `(i, 1024)`, `i = 0..1024`, and the `VectorNormal` plan one vector per scale index 64..255: the two lookup tables of the HLE are computed from formulas, and these cases are what proves each entry.

The plan also covers `ApplyMatrixSV` (products that overflow 16 bits, the output aliasing the input vector, 0x10 bytes of the output looked at to see that the pad halfword is not written), `RotMatrixX`/`RotMatrixZ` (the `RotMatrixY` angle set) and `MulMatrix` (both matrices looked at after the call, so which one receives the product is part of the record, and the aliased `m0 == m1` call).

Facts only: arguments, register words, bytes of our own buffers. The log goes to `build/pc/gtemat/gtemat.log` (kept for a failed run too), the
plan to `replay.in`, the measured results to `redux.out` (the format `pc_libgtetest --replay` writes); everything stays under `build/`
(`--out`, `--log` outside, a symlink, or an existing output that is not a plain single-link file: exit 2). A run counts only if the Lua
side reports `PASS steps=N` and every step is logged complete. `--list` prints the plan without Redux. `make pc-gtemat`
(`tools/pc/gtemat_check.py`) runs the probe, then the PC side, and compares per function; `--reuse-redux` skips Redux when its
recording of the same plan, Redux binary, probe, stub, booted EXE and resolved addresses is on disk. The booted EXE is the built `build/us/ROCK_NEO.EXE`,
whose SHA-1 must be the original's (`config/disc.us.yaml`, else exit 2); the addresses the probe resolves from `build/us/main.elf` (the hook and the
functions of the plan) are part of the identity, the rest of the ELF is not; both are checked again after the run. The replay program opens its
output without following a link and refuses a file with several links (`pc_out_open`). ~10 s for the default plan, ~40 s at `--count 3000`.

## Function coverage probe (`tools/pc/redux_fncov.py`)

`tools/pc/redux_fncov.py` measures which functions the game enters on its way to the title screen, the New Game menu and the first
stage (`docs/pc-port/function-coverage.md`, "Function coverage"). Like the OT map probe it runs `redux/boot_smoke.lua` (the same boot, liveness and
failure rules) with `MML_SMOKE_PROBE` set, here to `redux/fncov_probe.lua`, which is passive (Exec breakpoints, reads of RAM and
registers, no writes) and gets its address list from `MML_FNCOV_LIST`, `Game_stage` and ROCK_NEO's gp (`_gp`) from a generated
`fncov_syms.lua` (`MML_FNCOV_SYMS`), and writes `MML_FNCOV_LOG`.

- **One breakpoint per function entry, split into passes.** Every breakpoint is an FFI callback and LuaJIT allows about 600 of
  them (a 620-breakpoint pass worked; the runner's default is `--pass-size 600`), so the ~1,860 addresses are split into balanced
  passes, each a full boot of ~2 minutes. The probe counts only while `gp` is ROCK_NEO's (LOGO.EXE, which runs first, has another gp
  and its own code at the same addresses). A breakpoint is an *entry*: a jump into the middle of a function is not seen.
- **Phases.** Hits are keyed by smoke state, `Game_stage` (signed byte) and the word at `0x80100000`, so the two stage overlays
  (`st01` with word `0x14`, `st00` with `0x13`, both linked at `0x80100000`) are told apart; SUPPORT is told by its address
  (`0x801D8000`). An entry at an address that is no function of the overlay loaded then is counted as such, not as a function. The log has counts, not
  times, so the tool orders the phases by the smoke's known sequence (state; then the window word: the previous load's leftover, the title
  overlay's `0x14`, the stage overlay's `0x13`; in MENU the wait for START, `Game_stage` 1, before the menu flag frame, 0) for the per-phase
  "new" column, which counts functions not entered in an earlier phase; the rungs do not depend on this order.
- **The menu dwell.** `--menu-dwell N` sets `MML_SMOKE_MENU_DWELL` for the boot script: when the New Game menu flag appears the script
  enters a state `DWELL`, holds it N vsyncs with no input (no deadline), then enters `STAGE`, whose CROSS taps start 30 vsyncs
  later as always. Unset or 0, the script goes straight to `STAGE` and is the smoke `make smoke` runs; `tools/smoke.py` and
  `tools/pc/redux_otmap.py` drop an `MML_SMOKE_MENU_DWELL` from the caller's environment, as they do `MML_SMOKE_SHOTS`.
- **Clean run.** The log's last line, `end errors=N hits=M vsyncs=V`, is written only by the final dump (`MML_SMOKE.on_finish`,
  as in the OT map probe); a pass counts only with that line, no `error` line, as many breakpoints as addresses, hit lines that add
  up to `hits`, and a passing smoke (a pass whose functions are never entered is valid, as every smaller `--pass-size` has some; a run with no
  entry in any pass is not). A smoke that fails, a timeout (per pass, default 600 s), or a CPU exception stops the run with
  exit 1 and keeps that pass's raw log under `build/pc/fncov/`.
- **What it says and does not.** One run in which nobody plays: the title opening, the START tap, (optionally a dwell), the first
  stage's opening. A function not entered is not shown to be unneeded; one entered only by a jump into its middle is missed (a probe
  on entries); a function reached through a table or a callback is seen, as it is entered; library functions are listed only if game code calls them
  directly. The universe (ELFs, C sources, `objdump`) is described in the tool's docstring.

## RAM hash probe (`tools/pc/redux_ramhash.py`)

`tools/pc/redux_ramhash.py` takes the Redux side of the boot-rung RAM comparison (`docs/pc-port/boot-rung-ram-comparison.md`, "Boot-rung RAM comparison"). Like the
OT map and function-coverage probes it runs `redux/boot_smoke.lua` with `MML_SMOKE_PROBE` set, here to `redux/ramhash_probe.lua`,
which is passive (Exec breakpoints, reads of RAM and registers, no writes). Its addresses come from a generated `ramhash_syms.lua`
(`MML_RAMHASH_SYMS`: `Game_stage`, `Main_entry` = `Game_run_frame_loop`, `Cd_request_finish`, `Main_gp` = the ELF's `_gp`), the hash module from
`MML_RAMHASH_FNV` (`redux/ramhash_fnv.lua`), the log from `MML_RAMHASH_LOG`, the selection from `MML_RAMHASH_MAX` and `MML_RAMHASH_MARGIN`.

- **Checkpoints.** One Exec breakpoint on `main`'s entry (the first time, gp ROCK_NEO's) and one on `Cd_request_finish` (every entry with
  that gp, after `main`). At each the probe hashes the 2 MiB in 512 pages inside the breakpoint handler (~0.5 million words, a few tens of
  ms in LuaJIT) and keeps the frame, the smoke state, the word at `0x80100000` and `Game_stage`. It stops taking checkpoints at the cap
  or, by default, one request after the first one with the title word `0x14`; the breakpoints stay set and then only return.
- **Output.** `ramhash 1`, a `hash` line, one `cp` line per checkpoint (the 512 hashes comma-separated), `error` lines, and a last line
  `end errors=N checkpoints=M` written only by the final dump (`MML_SMOKE.on_finish`, as the other probes); intermediate dumps every 300
  vsyncs. The runner exits 1 for a missing `end` line, an `error` line, a malformed or short checkpoint, checkpoint numbers or kinds out
  of order, or the wrong number of checkpoints for the selection.
- **Two runs.** The default is `--runs 2`: the logs must be identical in every hash and in frame, state, window word and stage. A run
  that differs is a failure naming the checkpoint and the page ranges (`redux_ramhash.py`'s determinism check; ~1 min each, ~2 min total).
- **Cost and confinement.** Each run is a whole boot smoke (`--frames` default 450). Everything is written under `build/pc/ramhash/`
  (`redux.json`, `run<k>.log`) and a scratch directory under `build/pc/ramhash-work`; an outside or symlinked `--out`/`--log` is exit 2,
  as in `redux_otmap.py`. Redux runs under `nice -n 10` in its own process group with a wall-clock timeout per run.

## GTE vector comparison (`make pc-gte`, `tools/pc/redux_gte.py`)

`tools/pc/redux_gte.py` runs the vectors of `tools/pc/gte_vectors.py` on PCSX-Redux's GTE and on `src/pc/gte/` and compares every
register of every vector (`docs/pc-port/gte.md`, "GTE", "Measured against PCSX-Redux"). Same launch discipline as the VRAM comparison:
one headless process (`nice -n 10 pcsx-redux -no-ui -lua_stdout -interpreter -softgpu -debugger -memcard1/-memcard2 <scratch> -exe
<player> -run -dofile redux/gte_vectors.lua`) in its own process group, a scratch directory under `build/pc/gte-work`, a wall-clock
timeout (default 900 s), SIGINT to the group, never `pkill`; everything it writes (`--out`, `--log`, the scratch) must be under the
repo's `build/`. The guest is our own PS-X EXE (`tools/pc/redux/gte_player.S` + `gte_player.ld`, assembled and linked by
`redux_vram.build_guest`, loaded with `-exe`): it knows nothing of vectors, only of *operations*, 8 bytes each (a MIPS instruction
word of the kinds MTC2 / CTC2 / MFC2 / CFC2 / LWC2 / SWC2 / COP2 command, and a value). Per operation it stores the value into a
scratch word and `$t0`, writes the instruction into a one-word slot through its **KSEG1 alias** (uncached: no instruction-cache
state is involved), jumps to it with interrupts off (Status.IEc clear, CU2 on) and stores `$t1` (what MFC2/CFC2 returned), the
scratch word (after SWC2) or, for a command, the number of exceptions it raised. The load delay slot after MFC2/CFC2 is respected
(the slot's next words do not read `$t1`). Nothing of Redux's GTE is read from Lua (no CP2 accessor is used): the guest reads
every register back with MFC2/CFC2 like any program. The Lua side uses the same primitives as `gpu_vram.lua` (`PCSX.getMemPtr`,
`PCSX.addBreakpoint(addr, 'Exec', 4, ...)` on `sync_point` and `finished_spin`, `PCSX.quit`): at `sync_point` it writes the
finished batch's result words to `<scratch>/redux/NNNN.out` and copies the next batch (at most 100,000 operations, whole vectors)
into the guest's input buffer (`MML_GTE_PLAN`, `MML_GTE_SYMS`, `MML_GTE_RESULT` carry the batches, the symbol addresses and the
result path). **A command number Redux does not implement fires a ReservedInstruction exception** (measured: all 42 unnamed
numbers); an exception pauses the emulator (`First chance exception`), so the Lua side resumes it from an
`ExecutionFlow::Pause` listener, the guest installs a handler at the general exception vector that counts it and steps over the
instruction, and `smoke.run_group(..., ignore_re=...)` does not take those lines for a failure (any other CPU exception still
does; so does an exception during a non-command operation: mailbox +38h). A full run is 11.7 million operations, 24 s in the
interpreter. The PC side is `build/pc/pc_gtetest --replay IN OUT` (`src/pc/gtetest/replay.c`: the same stream through
`pc_gte_mtc2/ctc2/mfc2/cfc2/lwc2/swc2/cmd`, one reset at the start). The runner rebuilds `build/pc/pc_gtetest` itself first
(`nice -n 19 ninja -j16`). `--reuse-redux` re-judges a change of `src/pc/gte/` against the Redux results kept in `build/pc/gte/redux.out`
without running Redux (about 15 s: regenerating the vectors dominates), but only when `redux.meta.json` records the same reference: Redux binary (path, SHA-256, commit),
guest EXE (SHA-256), Lua driver, flags and batch size, and vector stream; anything else runs Redux again (an `info:` line says what
differed). Every output is checked before the first write (under `build/`, no symlink); an `OSError` is exit 2 (`docs/pc-port.md`, "Measured against PCSX-Redux").

## Input recording and the Jev player (`tools/pc/jev_play.py`)

Three things around one artefact, the **press script** (`tools/pc/pressscript.py`): a text file, one press per line in the spelling of
`pc_game --press`, `MOMENT BUTTON[+BUTTON...][,HOLD]` (`cd:9+400 START`, `pass:4600 UP,100`; `#` comments; hold 4..N passes, default 6). The
same file replays through `pc_game --press` (`pressscript.script_to_pc_args`), `redux/frame_probe.lua` (`redux_frame`'s press dicts) and
`redux/jev_probe.lua`. The game-event clock and the press semantics (down at the loop top of the moment, up HOLD tops later, union of the
presses that are down, Redux needs a hold of at least 4) are `frame_probe.lua`'s. Everything is under `build/pc/jev/<mode>-<time>/` (or
`--out`, which must be under `build/`; same confinement rules as the other probes, exit 2); nothing from the game is committed.

```
.venv/bin/python tools/pc/jev_play.py record --end-pass N [--synth "PASS|BUTTON[+BUTTON]|HOLD;..."] [--preamble FILE|none] [--redux PATH]
.venv/bin/python tools/pc/jev_play.py record --window [--backend pc] [--preamble FILE]   # by hand, see below
.venv/bin/python tools/pc/jev_play.py play [--dry-run [--seed N]] [--from-pass 4500] [--step 6] [--max-queries 3000] [--max-seconds 3600]
                                           [--max-dollars 1.00] [--min-confidence 0.15] [--preamble FILE|none] [--end-pass N]
.venv/bin/python tools/pc/jev_play.py replay SCRIPT [--end-pass N] [--from-pass F --step K] [--compare PROBE.LOG]
```

Every subcommand takes `--backend redux|pc` (default `redux`): `pc` runs `build/pc/pc_game` instead of Redux, see "The PC backend" below; `play --backend pc
--crosscheck redux` replays the script it made on Redux and compares the two logs; `replay SCRIPT --backend redux --compare PC_PROBE.LOG` (or the
other way round) does the same for a script and a log you have (`--text-tolerance BYTES` on both: the explicit relaxed `txt` comparison). `--end-pass`, `--from-pass` and `--step` of `replay` default to those of the `--compare` log.

`--card1 FILE` on any subcommand starts from an existing 128 KiB card image. The PC backend passes it with
`--card1-scratch`; Redux receives a private copy in its temporary run directory. Neither saves changes back to the input.
The same option is forwarded to `--check-replay` and `play --crosscheck redux`. For a separate `replay --compare`, pass the
same card explicitly on both commands: the probe log does not contain or select a card. This supports the forged-card
segments in `docs/pc-playthrough.md`; the card remains an ignored local input.

All three run `redux/boot_smoke.lua` with `MML_SMOKE_NO_INPUT=1` and `redux/jev_probe.lua` through `MML_SMOKE_PROBE` (headless,
`-no-ui -interpreter -softgpu`, `nice`, own process group, timeout; pass `--redux ~/MML1/bin/pcsx-redux/pcsx-redux` from a worktree).
`jev_run.py` builds the environment and the symbol file (`Game_stage`, gp, `main`'s entry, the loop top, `Cd_request_finish` from the ELF) and
reads the probe's log; the log is `probe.log`, the end screenshot's SHA-1 is printed. ~40 ms of wall time per pass in interpreter mode: a
run to pass 6700 is ~4 min.

### Recorder

`record` logs `pad <pass> 0x<mask>` whenever the pad (what `pad.getButton` shows the game) differs at the first vsync after a loop top,
and `samples_to_presses` turns each button's run of passes into one press (buttons with the same start and length become a chord; a run
shorter than 4 passes is stretched to 4 and listed as a note, since Redux replays nothing shorter). Changes inside one pass are counted
(`midpass=` in the end line) and not recorded: **the script has the resolution of a pass**, so a human recording replays to within a pass
of timing, not to the frame. A synthetic source (`--synth`, the probe sets/clears the pad itself) is what the automated check uses; the
real window is by hand. **On Redux:**

```
nice .venv/bin/python tools/pc/jev_play.py record --window --end-pass 0 --preamble none --redux ~/MML1/bin/pcsx-redux/pcsx-redux
```

`--window` opens Redux with its UI, the keyboard is the Redux default pad 1 mapping (configure it in Redux), closing the window ends the
run, and the script is written from the log (flushed line by line, so a closed window leaves what it recorded). No automated step opens it
and `--check-replay` is off for it; replay it afterwards with `replay SCRIPT --end-pass N` (twice, `--compare` the logs).

**On the PC build (m7-jevtools):** the same recorder in `pc_game`, so a walk can be recorded on the backend the Jev player runs on:

```
nice .venv/bin/python tools/pc/jev_play.py record --backend pc --window
```

(`make pc-game` first; `build/pc/pc_game` and the disc are used as for every PC run; add `--out DIR` / `--script FILE` to choose where the script goes.
`record` plays no preamble unless `--preamble FILE` names one, `--preamble none` is the same as leaving it out.)
`pc_game` opens its window; the keys are the window's own pad (`src/pc/padinput`, `src/pc/sdl/pad_sdl.c`): arrows = D-pad, Z X A S = CROSS CIRCLE SQUARE
TRIANGLE, Q W = L1 R1, 1 2 = L2 R2, Enter = START, Right Shift = SELECT; an SDL gamepad is read by the same source. The title needs three START presses to
get to the first stage (`docs/hard-ptrorder.md`), so press them yourself (they are recorded like everything else) or give the recorder a preamble that does.
Close the window to stop; the program ends (`reason=run_ended`) and the
script is written from the log. Nothing is recorded before the game is in its frame loop. Under the hood this is `pc_game --jev-log FILE --jev-record
[--jev-synth "PASS|BUTTON[+BUTTON]|HOLD;..."]` (`src/pc/game/jev_link.c`): the recorder sits on the pad core as a pad source, so what it logs is the mask the
game is shown; it samples at the first pad refresh after each top of the frame loop, logs `pad <pass> 0x<mask>` when the mask changed, and counts changes
inside one pass in `midpass=`, like the Redux probe. `--jev-synth` is the synthetic source (it and `--press` are ORed with the real keys, so a headless
run is the automated check; they are allowed with `--window` only together with `--jev-record`). A window run is not checked by `--check-replay` (it is
the user's own; `--check-replay` defaults to 0 with `--window`); afterwards replay it with `replay SCRIPT --backend pc --end-pass N` twice and
`--compare` the logs, and on Redux with `replay SCRIPT --backend redux --compare PC_PROBE.LOG` (see "The cross-check").

The automated check of the PC recorder (`tests/test_jev_play.py`, with the real program when it and the disc are there): `record --backend pc --synth ...` headless,
then `replay --backend pc` twice, `--compare`d with the recorded run: the state lines and the SHA-1 of the end picture (`pc_game --dump-at pass:<end-1>`) agree.
A synthetic press that goes down before the game has refreshed the pad for the first time (pass < ~100) is not seen by the recorder.
After every `record`/`play` run `--check-replay N` (default 2) replays the script N times through the probe with **no player** and
compares each replay with the recorded run: the state line at every step pass (stage, window word, x, y, z, yaw, health, game mode,
player mode, message-window mask), the end state and the SHA-1 of the end screenshot, and the replays with each other.

### The Jev player

`play` pauses the game every `--step` passes (default 6) from `--from-pass` (default 4500, after the three START presses of the play path,
`docs/hard-ptrorder.md`; the preamble is `cd:9+400 START`, `cd:9+700 START`, `pass:4400 START`). The probe writes one **state line** to a FIFO and
**waits** (Redux does not run while Python thinks; `MML_JEV_WAIT_S` 120 s, then the run ends with an error), reads one reply line
(`A BUTTON[+BUTTON]|- HOLD` presses that chord for HOLD passes; `Q why` ends the run), and goes on. The FIFOs are in the run's private scratch
directory under `build/pc/jev-work/`, opened by Lua through libc `open/read/write/poll` (the Lua FFI has no blocking pipe), by Python
`O_RDWR`; a service thread answers while the main thread supervises Redux (`smoke.run_group` needs the main thread for its signal guard).
Every action is also written as a press: the run's `script.txt` is the preamble plus the actions, and replays to the same end state with no
Jev call.

**State fields** (state line = numbers read from RAM, `jev_probe.lua` `state_pairs`; the evidence is a watch of the play-path replay
`docs/hard-ptrorder.md` through pass 6700, `MML_JEV_WATCH`, and the decompiled code):

| field | RAM | how its meaning is known |
|---|---|---|
| `stage` | `Game_stage` (Game_work+0x50, signed byte) | named in `docs/naming.md` |
| `win` | word at `0x80100000` | the stage overlay's id (0x13 first stage, 0x14 title/menu), `redux/boot_smoke.lua` |
| `x`, `z`, `y` | `Player_work+0x14/0x18/0x16` (`include/playerpos.h`) | measured: UP changes z, LEFT/RIGHT change x, y is -1 on the ground; (x, z) is the ground plane |
| `yaw` | halfword `D_800B5206` | `src/pc/functest/Camera_reset_to_player.c` (camera yaw = yaw + 0x800), 4096 units a turn |
| `hp` | halfword `Player_life` (`Player_work+0x6E`) | Stage_trigger_test's alive test ("not negative"); measured 70, 60, 40, 20, 0, -10 at the death, one step per hit |
| `gmode` | byte `Game_work+0` | **guess**: 3 until the death, 9 from the pass the death starts (the game-over countdown); used only as a second "dead" signal |
| `mode` | signed byte `D_800B5320` | **guess**: a player mode, meaning unknown; stayed 0 on the play path; logged, not sent |
| `msg` | bit i set when bit 31 of `MojiSlot[i].flags` (`Moji_work + 0xC4*i`, `include/mojislot.h`) is set | measured: slot 0's flags are `0xAC000000..0x87xxxxxx` while a text window is open and `0x00508000`/`0x28100000`/0 once gone, so bit 31 = shown (**guess** beyond that) |
| `ask` | bit i set when slot i is shown and bit `0x800` of its flags is set | measured on the play path's first tutorial window (watched every 2 passes, "First real run" below): the flags are `0x...8000` for text and `0x87008800` in the 13x3 question window, where `RIGHT` changed the byte at slot+0x71 and `CROSS` then closed the window (**guess** beyond this one question) |
| `sel` | signed byte at `MojiSlot[i].+0x71` of the first question slot (0 without a question) | the byte `RIGHT` changed from 0 to 1 in that window; `Moji_run_windows` ors it into `Moji_window_answers` (the answer word), so 0 = the first answer, 1 = the second |
| `txt` | RAM offset of the parse position (`+0x6C`) of the first shown slot | measured: it moves while the text types (a glyph every 5-29 passes), stops while the window waits, and jumps back when the text starts again |

**What is sent to Jev** (`docs/legal.md`: numbers and enums derived from RAM plus our own words; nothing else). `jev_agent.Agent.request_state`:
`step`, `message_window_open` (msg != 0), `question_open` (ask != 0), `steps_in_window`, `health`, `health_lost_last_step`, `visits_to_current_cell`, `cells_visited_total`,
`new_cell_last_step`, `steps_since_new_cell`, `stuck`, `unexplored_is` (where the nearest never-visited cell lies relative to the way the player
faces: `ahead`, `ahead_left`, `left`, `behind_left`, `behind`, `behind_right`, `right`, `ahead_right`, or `nowhere_reachable`),
`unexplored_cells_away`, `what_each_move_leads_to` (for `forward`, `back`, `sidestep_left`, `sidestep_right`: `wall`, `unvisited` or
`visited_N_times`; m7-jevnav, "The first corridor" below; it replaced `neighbour_cell_visits`, four world-compass visit counts), `recent_actions`
(our option names, last 6) and `what_each_action_did_last_time` (our option name to `moved`/`turned`/`blocked`). The raw coordinates
and the yaw are not sent. Arithmetic (cells, displacement, walls, the search for the nearest unvisited cell, stuck) is done in code, because Jev is
weak at counting. One Choice question `step` per request with the instructions
(`jev_agent.INSTRUCTIONS`: "explore new places ... advance tutorials, text windows and doors, and avoid dying") and 13 options:
`forward`, `back`, `sidestep_left` (d-pad LEFT), `sidestep_right` (d-pad RIGHT), `forward_left`, `forward_right`, `turn_left` (L1), `turn_right` (R1),
`confirm` (CROSS), `cancel` (CIRCLE), `attack` (SQUARE), `lock_on_attack` (R2+SQUARE), `wait`; START/SELECT are never offered (until
m7-jevnav the d-pad LEFT/RIGHT were `left`/`right` "turn or move left" and L1/R1 `sidestep_*`: the other way round from what they do). A direction or lock-on
is held for the step; a tap is held 4 passes, so the pad is released before the next step. The request body is
`{state, model: "jev-latest", questions: {step: {type: "choice", instructions, criteria: {option: description}}}}`, about 2.1 KB (~700 input
tokens). Before **every HTTP attempt** (a retry is one) a key-free `request` record with an attempt id is written to `<out>/requests.jsonl` and
flushed (one unbuffered `os.write`; if it cannot be written nothing is sent), and after it an `outcome` record (status or failure kind, the
answer and confidence, and the response's usage reduced to two validated integers), so the user can see exactly what left the machine, failed
attempts included. The file is opened through directory descriptors that follow no link and checked on the opened descriptor before it is
truncated (`buildpath.open_confined_log`).

**Decisions.** Jev answers `{choice, probabilities, confidence}`. Below `--min-confidence` (default 0.15; the code rule: confirm in a window,
the escape sequence when stuck, else the d-pad direction toward the nearest unvisited cell) the code decides instead. Stuck =
3 consecutive movement actions with no displacement (below 40 units) and no turn, not counted while a text window is open or changing; after
5 the code overrides Jev with the escape sequence (back, left, right, forward-left, ...) until the player moves. A health below 0 or
`gmode` 9 ends the run (`Q the player died`).

*Message windows are the code's* (`Agent.window_action`, from the first real run): a question (`ask`) is answered without asking Jev, by moving
the selection to the wanted answer (`right` when the second is wanted, `left` for the first; the second at first) and confirming; when the text
starts again right after a confirmed question the code takes the other answer next time. A plain page is Jev's (confirm). A window gets the
buttons `cancel, confirm, right, left, forward, back, attack, wait`, one per step and round and round (`WINDOW_ESCAPE`), when nothing about it
changed (`txt`, `ask`, `sel`, the slots) for 30 steps, when it has stayed open 300 steps (the first tutorial's is ~100), or when its text restarted
4 times. A question keeps its priority over the duration and restart thresholds (a question in which nothing moves for 30 steps goes to the escape buttons like any idle window); the answer it confirms is tracked, also when the escape sequence's own `confirm` does it, so a text restart after it flips the answer. The window code is bounded by one episode budget: `WINDOW_RECOVERY_STEPS` = 80 decisions it takes (question actions, that is the select and confirm of every question, and escape buttons alike; ~480 passes at the 6-pass step) without progress end the run, at the 81st, with the stop reason `stuck in a message window: no progress in 80 window decisions` (a `Q` reply like any other quit: the press script and the logs are published). Progress, which restarts the count, is: the text getting further than ever in the window episode (a looping text does not), the player moving 40 units or more, the health changing, or the window closing; a new question, a changed selection and a text going back and forth are not (r6 had credits for the first 4 questions: a selection flipping every step or a text alternating between two positions under a question never reached an escape and ran for ever, r6 review P1). The answer the code confirmed stays pending until its outcome is seen: a text restart flips it, whenever it comes (also after open-window states with no question in between); the window closing, the text passing its high-water mark or a different question appearing (with no restart before it) consumes it (r6 review P2). A run can no longer spend its budget in one window. *Damage is the code's too* (second real run, `real-2`: 319 queries, $0.0128; the tutorial window passed by the question rule with no flip and no escape; then health 80 -> 0 between passes 5832 and 6282 in nine single-step hits of 4-20, the player died at 6444, and Jev, who saw `health_lost_last_step` above 0 in nine requests, answered attack 0 and lock_on_attack 0 times): a step in which health fell gives `lock_on_attack` for the next `HURT_FIRE_STEPS` = 3 steps (`Agent.decide`, after the window rules; a further hit starts the count again, but at most `HURT_FIRE_MAX` = 12 fire steps are given between two queries, however often health falls and recovers: r7 review, health alternating 80/79 gave 1,499 fire steps after one query), no query in those steps. No enemy table was used: nothing in the repository establishes one, so a state field for the nearest enemy would be a guess; the lock-on button picks the target itself. Replaying `real-2`'s 325 recorded states through the agent gives 23 fire steps over the nine hits. The death is now the stop reason (`the player died`). The instruction line says the code shoots. `play --dry-run --dry-decider tutorial` replaces the random decider by the rule
"confirm in a window, else forward".

**One bound for every code-owned rule** (r8; r7 review: the stuck override and the renewed hurt fire starved the decider for 1,495 and 1,499 steps with no stop). Every step the code decides without a query, whichever rule (message window, hurt fire, escape override), goes through `Agent.code_owned_step`: (1) the budget's caps are checked (`Budget.check_caps`: cancel, time, `--max-queries`, `--max-dollars`, as `begin_attempt` judges a free attempt), so an exhausted cap ends the run although the decider is never called; (2) one counter of consecutive code-owned steps (a query resets it) and one of those since the last progress. Progress is: the text getting further than ever in the window, the player moving 40 units or more, the health changing, a new map cell, or the window closing. `CODE_IDLE_MAX` = 100 steps with no progress, or `CODE_RUN_MAX` = 200 steps with or without it, end the run with the stop reason `<rule>: N steps ... decided by the code, no query` (the rule named; the window's own 80-decision allowance still ends a stuck window first with its own text). So between two queries there are never more than 200 steps (~1,200 passes at the 6-pass step), and the hurt fire is further capped (`HURT_FIRE_MAX`, 30 since the first-fight fix below). `summary.max_code_run` records the longest run. The property is tested on seeded random state streams (`test_property_*`), not only on the two reproductions.

**Budget and safety.** `--max-queries` (default 3000), `--max-seconds` (3600) and `--max-dollars` (1.00) are counted **per HTTP attempt**,
retries included, and checked before each one (and before each backoff sleep: a wait that would pass the time cap ends the run); the transport
gets the time left as its deadline, and the time cap also covers the code's own escape overrides. A cap that would be crossed ends the run cleanly (`Q ...`),
keeps the recording and prints the reason.

*The deadline covers the whole exchange.* A socket timeout limits one blocking read, so a server that sends a status line and then a header
line every few seconds could keep `getresponse()` running far past it. The default transport therefore runs the whole exchange (name lookup,
connect, TLS handshake, the request, the status line, every header line, the body) on a **worker thread** and waits for it at most until the
absolute deadline (the time left, at most 30 s). At the deadline the caller **cancels from outside**: the sockets are shut down with
`shutdown(SHUT_RDWR)` (which wakes a blocked `recv` at once, TLS included, because the shutdown goes through a duplicate of the descriptor
taken before the socket was wrapped), the worker is abandoned and the caller gets a `TimeoutError` (an unknown outcome: the reservation
stays spent). A thread-per-exchange was chosen over a select-based reader because `http.client`'s status/header parser and the TLS handshake
do their own blocking reads that a reader loop cannot bound; shutting the socket down from outside bounds them all. The one step nothing can
interrupt is the name lookup: the caller still returns at the deadline, and when the lookup finally returns the worker finds the exchange
cancelled, closes the socket and sends nothing. The caller returns at the deadline plus thread-scheduling slop (the tests allow 20 s, for a busy machine).
A plain-http URL is accepted by `JevClient(url=...)` for a loopback host only, so the tests can run the real `http.client` against a local
server that trickles headers; the key never leaves the machine unencrypted.

*Dispatch and shutdown share a lock.* After the request record is flushed, the client calls `Budget.begin_send()`, which, under the budget's
lock, refuses (`BudgetStop`) when the run was cancelled or the time is up; the attempt's reservation is released and an `outcome` record
`not_sent` is written (best effort). `Budget.cancel()` takes the same lock, so a send either began before it (and `cancel` waits for it: it
first cancels the exchanges in flight, which end within milliseconds, and returns when no send is running, `SHUTDOWN_WAIT` 10 s at most) or
never begins. A send counts as running until its reservation is settled and its `outcome` record is written (the successful answer's
settlement too), so the spend `result.json` snapshots and the request log both include the attempt that was cut short (an unknown outcome
keeps its 65,536-token reservation, and its record is in `requests.jsonl`). Once `cancel` has returned no request can start, whatever a worker was doing; `jev_play.py` cancels the budget before the
request log is closed, so the outcome of a send that was cut short is still written.

*The dollar bound.* Cost = input tokens x $0.042 per million (output is free; <https://docs.typesafe.ai/models.md>). Each attempt first
**reserves 64k = 65,536 input tokens ($0.00275)**, the API's documented limit per request ("64k tokens per request; 32k tokens for `state` plus
the longest question"): the API takes no more input than that, whatever the body's size or the tokenizer, so a reservation made from the
documentation's limit, not from an estimate of ours, cannot be exceeded by a working API. The attempt is refused when confirmed + kept +
in-flight + this reservation would cross `--max-dollars`. A `200` answer with valid usage replaces the reservation by the reported
`input_tokens`; anything else (a timeout, a lost connection, 4xx/5xx, a malformed or option-less answer without usable usage, a `200` with no
usage) **keeps the reservation as spent** (the summary says how many attempts did, "reserved for N attempts without usage"). A response that
reports more than the reservation means the API broke its documented limit: that spend is recorded and no further attempt is made. With the
1.00 default the reservation only matters in the last $0.003; a cap below it sends nothing. A request body over 262,144 bytes is not sent.
429/5xx/529 and connection errors are retried (5 attempts, backoff 1, 2, 4, 8 s, `Retry-After` up to 30 s), then the run stops cleanly;
401/422/400 are not retried. The summary (attempts, tokens, dollars, seconds) is printed at the end and written to `result.json`. `--dry-run`
replaces Jev with a seeded random decider that takes one zero-cost attempt per answer under the same caps: the whole pipeline, no key, no network.

*Nothing untrusted is echoed.* Every failure the client raises is a fixed text plus validated integers (`HTTP 429`, `connection error`,
`the answer is not one of the options`); no response text, no exception text and no response choice is interpolated, the agent keeps only an
exception's `.reason` (else its class name), and the usage logged is two integers or nothing.

*A failed run keeps its script.* On a failed, timed-out or interrupted live run `jev_play.py` writes the preamble plus the `act` lines that
reached the probe log as `script.txt` whose first comment line is `INCOMPLETE`, and `result.json` with `complete: false` (the probe log is
`failed-probe.log` and `probe.log`). It is not a verified recording: no end line, no replay check. The player thread is told to stop
(the budget is cancelled) when Redux has stopped, and waited for before the request log is closed; a closed log means a late worker sends nothing.
`run_probe(log=...)` writes Redux's output into the private scratch directory and publishes it through `buildpath.publish_confined`.

*Signals and the cleanup.* The terminating signals (INT, TERM, HUP) are held for the whole of `jev_play.py play`: `smoke.run_group` has its own
guard while Redux runs, and `run_probe` and `cmd_play` each hold another one over everything after it (the join of the player thread, the
publication of the logs, the partial press script and `result.json`, closing the request log, removing the scratch directory). A signal that
arrives there is recorded, the cleanup finishes, and `Terminated` (exit 128+n) is raised after it, replacing a failure that was in flight;
a signal that already ended Redux's run is the status that stays. The join of the player thread stops waiting when a signal is recorded (and
waits 2 s at most when the run is already ending on one): the budget is cancelled first, so a worker left inside a query sends nothing more.
On **every** path out of `run_probe` (normal, a signal, a join that timed out, a failure) the logs collected so far are published before the
scratch directory goes: `probe.log`, `redux.log` (Redux's output tail, from the scratch tee when the run was cut off) and the optional
`--log` copy, each through the confined publisher. On the normal path a refused destination is a setup error as before; on the others it is
a note on stderr, every destination is tried, and the outcome in flight (the signal, the `RunFailed`) is what propagates. The finished
destinations are tracked: a normal publication that raised at one destination (a refused link, a signal inside it) leaves the later ones to
the cleanup's call, which publishes them before the scratch directory goes.

**The key.** Read from `JEV_API_TOKEN` first, then `TYPESAFE_API_KEY`, then `~/.config/typesafe/api_key`; the first that holds something wins
(an empty or whitespace-only value counts as absent; one trailing newline is stripped; a value with other whitespace or non-ASCII is refused
without being echoed). The file is reached through directory descriptors opened `O_NOFOLLOW` from `/` (a symbolic link anywhere on the path is
refused), opened `O_NONBLOCK`, and judged on the opened descriptor: a plain file, one hard link, owned by you, no group/other bits, at most
512 bytes. None of the three: exit 2 with a message naming all three (the other modes and `--dry-run` need none). The key lives in memory and
in the `Authorization` header only: never in argv, a log, a file or the repository. HTTP is `http.client` from the standard library (no new
dependency).

### The PC backend (`--backend pc`, m7-jevpc, 2026-10-18)

The same player on the PC build instead of Redux: `jev_play.py record|play|replay --backend pc` (default `redux`). The user asked for it so that the
Jev player finds PC bugs: a Redux run can never meet a `pc_missing_func` stop. The agent, the client, the caps and what is sent to Jev are untouched
(`docs/legal.md`); the backend sits below them: `jev_play.run_game` calls `jev_run.run_probe` (Redux) or `jev_pcrun.run_pc` and gets the same `Result`.

**The program's side** (`src/pc/game/jev_link.{h,c}`, options in `pc_main.c`; headless only, refused with `--window`):

```
pc_game --jev-log FILE [--jev-from N] [--jev-step K] [--jev-end-pass N] [--jev-foe | --jev-foe-sel LIST] [--jev-live STATE_FIFO ACTION_FIFO [--jev-wait S]]
```

At the top of every pass of the game's frame loop (the input observer of `hooks.h`, the same seam as `--press`; not game code), when
`pass >= N and (pass - N) % K == 0` (defaults N = 0, K = 6; `jev_probe.lua`'s schedule), it writes the **state line** of the probe to the log:
`S pass=<P> cd=<C> stage=.. win=.. x=.. y=.. z=.. yaw=.. hp=.. gmode=.. mode=.. msg=.. ask=.. sel=.. txt=.. stun=.. lock=.. fire=.. rand_calls=..`.
`--jev-foe` (m7-pcplay3) appends ` foe=<life> fx=<x> fy=<y> fz=<z> fm=<f08 << 8 | f09>` for the object of the first taken enemy row (rows 2..4)
of the HUD block `Hud_work` (a boss's life bar: life halfword +0x6E, point +0x14/+0x16/+0x18), or ` foe=-1` with no row taken; `doorroute.py walk`'s KITE
leg reads it, and `jev_run`'s comparisons ignore the extra keys. `--jev-foe-sel LIST` (m7-pcplay11; comma-separated selectors 0..255,
decimal or 0x hex) takes the foe from the pool `D_8009F108` instead (16 records of 0x3C0, in-use bits `Pool_class20_in_use`; enemies with no HUD row,
such as st05 area 1's robots, selector 0x1C): the nearest (x/z) record in use and run (`flag & mask & 1`) whose ObjHdr kind is in LIST and
whose life is above 0, with ` fk=<selector> fn=<live count>` after `fm`, or ` foe=-1 fn=0` with none left (`src/pc/game/jev_foe.h`). With
`--jev-live` it also sends the line down the state FIFO, **waits** (the game does not run on) for one reply line on the action FIFO and goes on:

```
A <BUTTON[+BUTTON...]|-> <hold>    press that chord from this pass for <hold> passes (>= 4); `-` = nothing. It is added as a press of this pass
                                   (pc_pad_script_add_pass) and the scripted pad fires it at the same top.
Q <text>                           end the run (reason `player quit: <text, 80 characters>`)
```

No reply within `--jev-wait` seconds (default 120, the Redux side's `MML_JEV_WAIT_S`), a state FIFO that stays full for that long (no reader, or one that
does not read: the state descriptor is nonblocking and a write waits with `poll(POLLOUT)` up to a monotonic deadline of `--jev-wait`, going on after a partial
write or `EINTR`; reason `player: the state pipe stayed full within the wait`), a closed FIFO, a line over 4,096 bytes, or a reply that is none of the
two (unknown button, hold under 4, no hold) ends the run with an `error` line; Python raises `RunFailed` as it does for Redux. The FIFOs must be FIFOs
(`O_RDWR`, checked with `fstat`). The log (`--jev-log`, under `build/`, opened through `pc_out_open`) is `redux/jev_probe.lua`'s: `jev 1 mode=<live|replay>
backend=pc`, the `S` lines, an `act pass=<P> buttons=<chord|-> hold=<H>` line per reply, and a last `end pass=<P> errors=<n> midpass=0 reason=<text> <state
pairs>` (then `error <k> <text>`), every line flushed as it is written. `jev_run.parse_probe_log` reads both (the header's `backend=` is new, absent on
Redux). The run ends at the top of `--jev-end-pass` (reason `end_pass`, the state line of that pass written first when it is on the schedule), on `Q`,
on an error, or at `exit()` for any other cause (`run ended`, written by an `atexit` handler). **A closure stub's abort** (`pc_missing_func`,
`pc_missing_lib`: `missing.c` prints its stop line and calls `abort()`, which runs no exit function) is caught by a `SIGABRT` handler that writes the end
line (reason `abort`, the pass of the last top, the state at the stop) and lets the signal go on.

**The state line's RAM** (the same words as the Redux table above, read through `ps1ram`/the existing headers; no new literal address):

| field | PC source |
|---|---|
| `x`, `y`, `z`, `yaw`, `hp` | `PL_WORK` (`include/plwork.h`) at `D_800B51B0`: `pos.x/y/z`, `rot.y`, `life` |
| `stun`, `lock`, `fire` | `(f168 \| f169) != 0`, `f174 & 0x02`, `f174 & 0x80` of the same record (jev_probe.lua's bytes) |
| `rand_calls` | how many times the game has called `rand()` since the program started (m7-jevtools) | **Redux:** the probe counts entries of main's `rand` wrapper (an Exec breakpoint on the ELF symbol `rand`, which main and the overlays call). **PC:** `psyq_rand` calls (`psyq_rand_calls()`, `src/pc/psyq/libkernel.c`). Not RAM; it is the number the two backends must agree on for the same `rand()` sequence to reach the same decisions. The cross-check compares it like the other fields (below) when both logs have it, so older logs without it still compare |
| `gmode`, `mode` | `D_800C1B10[0]` as an unsigned byte; `D_800B5320[0]` as a signed byte |
| `stage` | `Game_stage` (signed byte) |
| `chapter`, `pending_chapter` | `D_800C1B62[0]` / `Game_pending_chapter[0]`, Game_work+0x52/+0x53, read as bytes; Redux reads the same RAM bytes. The scene finish increments pending, and the next stage install copies it to current. Compared when both logs contain the fields; older logs omit them. |
| `win` | the word at `PS1_STAGE_WINDOW`, printed unsigned |
| `msg`, `ask`, `sel`, `txt` | the five `MojiSlot`s of `Moji_work` (`include/mojislot.h`): bit 31 of `flags` = shown (`msg` bit i; `txt` = `w6C & PS1_RAM_MASK` of the first), bit `0x800` = a question (`ask` bit i; `sel` = `b71` of the first) |

`jev_pcrun.run_pc` is `run_probe` for this program: it writes the preamble to a press file (`--press-file`, no 32 cap, no environment string), makes the
two FIFOs in the private scratch directory (`build/pc/jev-work/`) in `live` mode and answers them with `jev_run.PipeService` on a thread, and runs the
program under `game_run.run` (own process group, wall-clock timeout, `MML_PC_MISSING=abort`, the disc and a scratch card as for `game_run.py`). It
publishes `probe.log` and `pc_game.log` (the program's output) under `--out`. **How a run ends** (`Result.stop_reason`, printed as `jev-play: stop
reason: ...` and written to `result.json` as `end_reason`):

| ending | stop reason | exit of `jev_play.py` |
|---|---|---|
| the top of `--end-pass` | `end pass` | 0 |
| the agent quit (`Q`) | `player quit: <why>` (e.g. `the player died`, budget caps) | 0 |
| a closure stub fired | `pc_missing_func: <name> (0x<addr>)` / `pc_missing_lib: <name> (0x<addr>)` | 0: **the result the backend exists for** (the next function the PC needs); press script, logs and report line are published as for any stop |
| a timeout, another signal, an `error` line, a log without an end line | the run failed (`RunFailed`) | 1, the partial press script published as INCOMPLETE |

`record --backend pc` is the PC pad recorder ("Recorder", `pc_game --jev-record`): `--window` records the real keys, `--synth` a synthetic source, and the
script is written from the `pad` lines like the Redux recorder's. `--check-replay` replays the script on the same backend.

**The cross-check** (`jev_run.crosscheck`; `play --backend pc --crosscheck redux`, or `replay SCRIPT --backend redux --compare PC_PROBE.LOG` / the other
way round): a PC run's press script is replayed on Redux with the schedule and the end pass of the PC log, and the two logs are compared at every pass
both logged, up to the earlier end, with **one field comparator** (`jev_run.field_diffs`) for the samples and the end state alike, on every field except
`cd` (the counter is not the same count on the two backends; "Same-moment frames" has the constant 2 for `cd:` moments), **`txt` included**. One allowance:
`win` while the PC run has not shown a window yet and Redux's word is not a window id (before the game sets it, Redux's RAM holds what the BIOS left:
0x80010... at passes 1-121; `jev_run.window_is_boot_residue`); once the PC run has had a window, a 0 is a difference, and 0 against a valid Redux window id
is one from the start. The end line is compared only when the PC run ended at its end pass (the protocol reason `end_pass`, which the parsed log keeps;
`Result.stop_reason` is the display text); a run that stopped at a closure stub ends in the middle of a pass, which Redux cannot be stopped at, so the
comparison ends at the last state line. Output: `cross-check: SAME to pass N (k state lines compared)` or `cross-check: DIFFERENT, first at pass P (same to pass Q):
<field> PC a vs Redux b, ...`, the number of lines that differ and, when the first difference is only `txt`, `first difference outside txt: pass P: ...` (or `none`),
so that a text lag does not hide a movement or health difference; exit 1 on a difference. **`rand_calls`** (m7-jevtools) is compared like any field when both logs have it (an older log without it still compares on the rest), so a run in which the two
backends draw a different number of `rand()` values is DIFFERENT even while x/y/z/yaw agree; when the first differing line includes it the result adds
`cross-check: the rand() call count differs alone|with <fields> at the first difference; first difference outside rand_calls: pass P: ...` (or `none`), so that a
draw-count difference is reported as such and does not hide a visible one (the existing verdicts on the other fields do not change). **The relaxed mode is explicit:** `--text-tolerance BYTES`
(`play --crosscheck`, `replay --compare`; default 0) lets a `txt` difference of at most that many bytes through (the message text's parse position follows the print
speed, which the two backends time a little apart, see the finding below), and the result then says `cross-check: SAME except text to pass N` with a line giving
how many state lines differ in `txt`, the first pass and the largest difference; never a plain SAME. The same-backend comparison (`replay --compare` with a log of the
same backend, and `--check-replay`) is exact on every field, `txt` and the end state included.

**Replaying a run that ended at a closure stub.** The stub fires in the middle of pass P (the end line says `end pass=P`, with the state at the abort), but
`--jev-end-pass P` ends a run at the top of P. So the default `--check-replay` runs and a same-backend `replay --compare` of a stop log replay the PC build to
`--jev-end-pass P+1` (`jev_play.replay_end_pass`): they reach the stub again and compare the stop identity (`pc_missing_func:_name_(0x...)`), the stop pass and
the state at the stop (`jev_run.compare_trajectories`); a replay that does not stop, or stops elsewhere, is a difference. A cross-backend comparison keeps P (Redux
cannot stop mid-pass). `replay --compare LOG` takes the schedule from the log's state lines (first pass, gcd of the gaps); one state line keeps its own pass
(its step reaches the log's end pass, so the replay logs that line and no other), and a log with none needs `--from-pass` and `--step` (setup error, exit 2).

**The user's route on both backends (m7-jevpc, item 3, 2026-10-18).** The user played `pc_game --window` from the title to the second door of the first
stage (it stopped at `pc_missing_func: Scene_door_dispatch`), then recorded the same walk in Redux: 172 presses, end pass 3262 (the route and Redux's state log
are local files, never committed). Replayed with `game_run.py --press-file ROUTE --trace-state --timeout 900 -- --jev-log LOG --jev-from 1 --jev-step 30
--jev-end-pass 3262` (**1.2 s** for the 3,262 passes, all 172 presses went down) and compared at the 109 state lines both logs have (passes 1, 31, ...,
3241 + the end line); three logs: `rec` = Redux while the user played (the log the route came with), `rep` = Redux replaying the route's script (164 s),
`pc` = `pc_game` replaying it:

| pass | log | cd | x | z | yaw | gmode | msg | note |
|---|---|---|---|---|---|---|---|---|
| 1 | rec / rep / pc | 0 | 0 | 0 | 0 | 0 | 0 | `win` 0x80010... on Redux (BIOS leftovers), 0 on the PC, to pass 121; equal from 151 |
| 751 | rec / rep / pc | 14 | 2822 | -5121 | 0 | 3 | 0 | the last pass all three agree on every field |
| 781 | rec | 15 | **2662** | -5633 | 0 | 3 | 1 | |
| 781 | rep / pc | 15 | **2682** | -5633 | 0 | 3 | 1 | the first difference: `x`, 20 units (one step) |
| 1441 | rec | 21 | 2662 | -6529 | 3896 | 3 | 0 | |
| 1441 | rep / pc | 21 | 2682 | -6529 | 3919 | 3 | 0 | the turn comes out 23 units of yaw apart |
| 2251 | rec | 31 | -175 | -9707 | 1709 | 3 | 0 | |
| 2251 | rep / pc | 31 | -365 | -9722 | 1644 | 3 | 0 | |
| 2371 | rec | 32 | -163 | -8169 | 2189 | 3 | 1 | a message window opens (an NPC) |
| 2371 | rep / pc | 31 | -416 | -9505 | 2124 | 3 | 0 | no window: the player is somewhere else |
| 3031 | rec | 35 | -256 | **6272** | 2048 | **2** | 0 | the door: `gmode` 2 and a jump of z into the next room |
| 3031 | rep / pc | 31 | -351 | -8513 | 1312 | 3 | 0 | against a wall |
| 3241 / end | rec | 36 | -256 | 6560 | 2048 | 3 | 0 | |
| 3241 / end | rep / pc | 31 | -351 | -8513 | 1312 | 3 | 0 | |

* **`pc` and `rep` agree** on every field of all 109 state lines and on the end state but `txt` (`jev_run.crosscheck` with `--text-tolerance 64`: `SAME except text to
  pass 3262`; by default it says `DIFFERENT, first at pass 781 (same to pass 751): txt PC 1388593 vs Redux 1388594`, `14 of 109 compared state lines differ`, `first
  difference outside txt: none`; the `win` residue of passes 1-121 is not a difference): 14 state
  lines differ by 1-9 bytes (the message text's parse position; the PC types a few glyphs later than Redux, first at pass 781 where a window opens, and
  the lag grows to 9 bytes over a long window; no field that matters follows it). The `win` word aside (passes 1-121), **the PC reproduces Redux's replay
  exactly**: no PC bug shows on this route.
* **`rec` and `rep` differ** from pass 781 on (83 of 109 state lines), on Redux alone. So the script does not reproduce the user's Redux run: the
  difference is in the script, not in the PC. The cause is the script's resolution: a recording keeps the pad of the first vsync of a pass (`midpass=181`
  changes inside a pass are dropped, taps are stretched to 4 passes: the route's header lists them). The first RIGHT (`pass:756 RIGHT,7`) moves the
  player 160 units in the recording and 140 in both replays; `RIGHT,8` gives 160 on the PC. Adding one pass to every hold of the script brings the PC to
  the recording's x/z/yaw up to pass 1411 (the remaining difference there is the window text, `txt` and `cd`), after which the missing and extra passes of the
  172 presses drift apart again. It is a **pass-timing difference of the script, not a PC behaviour difference** (and `cd:` moments in a
  recording would be as good as `pass:` ones only if the recording kept them).
* **The route does not reach `Scene_door_dispatch` on the PC**, nor in Redux's replay. At pass 3262 both stand at x=-351 z=-8513 facing a wall in the
  first corridor of stage 0, short of the door the recording went through at pass ~3031. The PC run ends at the end of the script (`end_pass`),
  with no `pc_missing_*` stop. To reach the door on the PC, record the walk on the PC (`record --backend pc --window`, "Recorder"), or start the Jev player
  from this route's last good point (pass 751, `--from-pass 751`, a preamble cut there).

**Redux's limits seen by the cross-check.** (1) *Long runs* (m7-jevtools, item 4: **cause found, worked around in our probe**): Redux's Lua probe used to die with
`stack overflow` (then Redux's `terminate called without an active exception`) at frame ≈ 32,750: twice, with different scripts, at frame 32,723 (pass 15,444, 1,792
presses fired) and frame 32,760 (pass 15,616, 2,231 presses). It is not the frame count and not our probe's code: it is a **stack leak in Redux's Lua event glue**.
`bin/pcsx-redux/src/core/eventslua.cc` (`createListener`) runs every event on the listener's own coroutine: its lambda pushes the `EVENT_LISTENERS` table and the
listener's info table, calls `L.pcall(1)`, and never pops them (`Lua::pcall`, `src/lua/luawrapper.cc`, returns the result count on success and leaves the stack to
the caller). Two slots leak per event; LuaJIT's stack ends at `LUAI_MAXSTACK` = 65,500 slots, so a `GPU::Vsync` listener fails on its ~32,750th event, and
**every vsync is an event**. Breakpoint handlers are FFI
callbacks and do not leak (the probe's breakpoints run hundreds of thousands of times). **Workaround, in our code:** `redux/vsync_rotate.lua` (loaded by
`boot_smoke.lua`) gives the probes `MML_SMOKE.vsync_listener(fn)`: the listeners are removed and created again, in the same order, every 8,192 events
(`MML_SMOKE_VSYNC_ROTATE` changes it), from the main-loop store breakpoint's handler (CPU side, never inside an event: removing the running listener would free it
under Redux's dispatch loop). A fresh listener has a fresh coroutine and an empty stack. `boot_smoke.lua`, `jev_probe.lua`, `frame_probe.lua` and `libsnd_probe.lua` use it
(the last two since D9 R5: the long stage-music recording's libsnd probe died of `stack overflow` at vsync ~21,800, earlier than a lone listener
would, then `An unknown exception occured.`); the other probes (`fncov_probe`, `kernel_probe`, ...) still register plain listeners and would die
the same way on a long run (none runs that long). No upstream report
(user decision: they decide). Test: `tests/test_redux_vsync_rotate.py` (the helper under real LuaJIT with an event bus that leaks the same two slots a
listener: the plain listener dies at event 32,751, the rotated ones run 100,000 events in order). Proof on Redux:
*Reproduced* with the cheapest real script (no Jev, no network): `replay build/pc/jev/rt-3/script.txt --backend redux --from-pass 4500 --step 500 --end-pass 17500`
(a 6-press script; about 30 minutes of wall time on a loaded machine) with the old probe: the last state line is pass 15,500, no end line, and Redux's log
ends with Lua's stack dump of **65,489 entries, 65,488 of them `(Table)`, then `stack overflow` at `[C]`** and `An unknown exception occured.` (the dump is the leak itself:
two tables per event, 32,744 events). *Fixed:* the same replay with `vsync_rotate.lua` reaches `end pass=17500 errors=0` and `PASS jev-probe pass=17500` in 752 s;
17,500 passes are about 36,900 frames at the measured 2.03 frames a pass of that stretch (frame 10,931 at pass 4,700, frame 32,723 at pass 15,444 in the earlier run),
so the run is 4,000 frames past the old limit. A 300-pass replay with `MML_SMOKE_VSYNC_ROTATE=100` (many rotations) is still `SAME` as the PC log.

`jev_play.py` also prints the Redux failure and still compares what Redux logged
(`cross-check ... as far as it got`), exit 1, for any other way Redux dies; the PC backend has no such limit (a 21,274-pass run: 8 minutes of waiting for Jev, 9 s replayed).
(2) *Long press lists*: since m7-pcplay44 the press list goes to Redux in a scratch file (`MML_JEV_PRESS_FILE`, read by `redux/jev_probe.lua`), not one environment string (Linux caps that at 131,072 bytes, about 4,200 presses), so any length is taken; see `docs/commands.md`.

**What the cross-check found** (all the same scripts replayed on both; Redux `-interpreter -softgpu`):

| script (made on the PC backend) | cross-check |
|---|---|
| the user's route, 172 presses, 3,262 passes | `SAME except text to pass 3262` with `--text-tolerance 64` (109 state lines; `txt` differs at 14, by at most 9 bytes), strict `DIFFERENT, first at pass 781: txt`, nothing outside `txt`; see the table above |
| `play --dry-run --preamble ROUTE --from-pass 3262 --end-pass 15000` (2,094 presses) | `SAME to pass 15000` (1,957 state lines) |
| the real Jev run from the route (3,174 presses, to pass 21,274) | `SAME to pass 15616` (2,060 state lines), where Redux died (frame 32,760) |
| `play --dry-run` from the default preamble, `--end-pass 12000` (1,227 presses) | **DIFFERENT, first at pass 5208** (same to 5202); cause: the PC's CD-finish lag shifts the `rand()` draws (m7-jevdiv, below); the lag's own cause, the loader's unmodelled CPU time, is the m7-cdlag1 paragraph below |

The last one is a real difference between the backends, the first the Jev player found. Replayed with a state line every pass (`replay SCRIPT
--from-pass 5160 --step 1` on both), the two are the same to pass 5204: x=2900 z=-6956 yaw=3832, UP held since 5202, the player walking into the wall
at the end of a corridor. At pass 5205 `stun` goes 0 -> 1 on both (the player is hit and knocked back, hp unchanged) and the yaw becomes **3704 on Redux and 3960
on the PC** (3832 -/+ 128): the same hit knocks the player back the other way, and everything after follows (26 of the 71 lines to 5230 differ, then the walk
goes on apart). It is the first `stun` of the run. **Cause (m7-jevdiv r1): not a bug of the hit code.** The turn is `rand() & 0x100` - 0x80 in `Player_hit_react`; the two backends draw the same `rand()` sequence but the
PC is one pass late at the stage's last CD finish (`cd` 14 at pass 4482 on Redux, 4483 on the PC, the known finish lag of `docs/pc-port/boot-rung-ram-comparison.md`, "Boot-rung RAM comparison", Timing), so Redux has made the 14 draws of one more
actor-update pass when the hit comes (draw 2,181, bit 0x100 clear, against the PC's draw 2,167, bit set). Skipping 14 draws in a scratch build makes the strict replay comparison `SAME to pass 5230` over the 71-line window 5160-5230 (unpatched: the same window agrees only to pass 5204); the longer patched run (step 6) agrees in x/y/z/yaw/hp/gmode/stun/lock/fire to the player's death at
~6000 and on to ~6480, with `txt` (58 sampled passes from 4560) and `cd` (three samples) still differing and the finish transition differing before 4500; after the death the game-over scene differs (Redux steps on at pass 6481 with no START in the script, the PC's `SsIsEos` never ends). The text is in `docs/pc-port.md` (the same heading). To see it: `replay SCRIPT --backend pc|redux
--from-pass 5160 --end-pass 5230 --step 1` on both, and a probe on the `rand` return sites (`redux/rand_game_probe.lua` chained after `jev_probe.lua` for Redux, a breakpoint on `psyq_rand` for the PC) for the draw order.
**The same window with the `rand_calls` field (m7-jevtools):** `replay build/pc/jev/dry-default-xc12k/script.txt --from-pass 5160 --end-pass 5230 --step 1` on both backends and
`--compare` of the two logs says `cross-check: DIFFERENT, first at pass 5160 (same to pass 0): rand_calls PC 1551 vs Redux 1565`, `cross-check: the rand() call count
differs alone at the first difference; first difference outside rand_calls: pass 5205: x PC 2932 vs Redux 2927, z PC -6950 vs Redux -6938, yaw PC 3960 vs Redux 3704, rand_calls PC 2182
vs Redux 2196`: the Redux run has made **14 more `rand()` calls** than the PC at the start of the window (one actor-update pass of draws, the CD-finish lag above) and the offset
stays 14 (+14 a pass on both) until the hit at 5205, where the yaw splits. So the count shows the lag directly, before any visible field moves. (The line `72 of 71 compared
state lines differ` printed with it counts the end state as a difference but not as a compared line; an old quirk of that line, not changed.) The recorded rt-3 script (3 START presses
and three walks, 4,800 passes; `pc` and `redux` replays) agrees in `rand_calls` to the end: its only difference is `txt` by 1 byte from pass 4596 (`first difference outside txt:
none`), the known text lag.

**Why the PC finishes request 14 a pass late (m7-cdlag1 r1, 2026-11-11; not fixed: the fix charges game CPU time, a user decision).** The script was made
again with `play --backend pc --dry-run --end-pass 12000 --check-replay 0` (the same 1,227 presses) and replayed with `--step 1` on both backends, Redux with
`--watch` and a scratch Lua probe (cycle counter at `Cd_supervise`, `Cd_ready_cb_ring`, `LoadImage`, the libcd calls and the loader's copy routines), the PC with a
scratch tracer (nothing kept). Request 14 is a `Cd_state_read_chunks` chunk load (ReadN, then state 3 empties the 10-slot sector ring every pass, `while (Cd_ring_flags[slot] == 1)`,
until a record of type -1). The drive agrees: on both the sectors come every 60 ticks with the same counts, ReadN to the first sector 122.9 ticks on Redux and 122 on
the PC. The end-marker sector arrives early in a pass, just after `Cd_supervise` has started: at vblank + 16.1 ticks on Redux (`Cd_supervise` at + 8.8) and at vblank
+ 4 on the PC (`Cd_supervise` at + 1). In that pass (4480) the loader copies the last 1,515 bytes (0x5EB) of a type-0 record with its byte loop (`*dst++ = *src++`),
which takes Redux about 7 ticks (~17.9 CPU cycles a byte), so the end marker's interrupt lands during the copy and the same loop takes it: state 4 is set in pass
4480, `Cd_request_finish` runs in 4481 and `cd` is 14 from pass 4482. The PC spends no model time on game code, so the loop ends before the sector, which waits
for pass 4481; the finish runs in 4482 and `cd` is 14 from 4483. Pass 4470 shows the same thing (a 624-byte tail, about 3 ticks; the next sector, at + 15.5, lands
during it on Redux). **Proof** (a scratch patch, reverted): charging 17.9 cycles a byte of that loop to the PC's clock (`pc_clock_advance`, which delivers the
ring callback) moves only finish 14, to pass 4482 like Redux (finishes 1-13 and 15-21 stay on their passes; every PC state line before pass 4482 is unchanged;
`make pc-ramhash` still 6 of 6 MATCH); adding the block copy's cost (~3,650 cycles a 2 KB sector) and the ReadN pass's CPU time before the ReadN (~2.8 ticks)
changes nothing more on this run. The replay against a Redux log of passes 4400-12000 (step 2): unpatched, the player fields (x/z/yaw) first differ at pass 5206
(hp 5334); with the charge, x/y/z/yaw/hp/stun/lock/fire agree to the death and differ first at pass 6482, the game-over jingle (`SsIsEos`, above). Not a strict
`SAME`: four other differences remain, none from request 14: `rand_calls` in 4400-4421 (a 3-draw phase offset of a draw every 4 passes, equal again at 81 before
`cd` 13), `txt` from 4550 (the text lag), `ask` from 5096, and finishes 15-20 one to five passes late on the PC (Redux 4549-4550, 4611-4612, <=4712, <=4774,
<=4848, <=4950; PC 4551, 4614, 4714, 4778, 4853, 4955). Finish 15 was probed (passes 4520-4556): a `Cd_state_read_range` XA read whose Setmode, Setfilter, Setloc,
ReadS and finish all fall in Redux's pass 4549 (status 0x20 at once), where the PC's first ReadS response carries the Seek bit and the finish comes a pass later:
the kept psx-spx deviation of `docs/pc-port/same-moment-frames.md`, "Same-moment frames". Finishes 16-20: the m7-cdlag2 paragraph below. **What the fix needs:** the CPU time of the game code itself, which no `src/pc/` code sees: the byte loop is plain C with no
library call in or after it before the ring flag is read again. So the charge needs a `PC_HOOK` in `Cd_state_read_chunks`'s PC body (FUNCTIONAL, so PS1 codegen is untouched),
which this task's brief (`src/pc/` only) did not allow, and a per-routine CPU cost is a new timing-model choice (the user's: `docs/pc-port/boot-rung-ram-comparison.md`, "Boot-rung RAM
comparison", Timing).

**Why finishes 15-20 are late, and what a timing model needs (m7-cdlag2 r1, 2026-11-11; measured, nothing changed).** Same script and method as
m7-cdlag1, with a scratch Lua probe on Redux (cycle counter at `Cd_supervise`, the libcd calls, `Cd_request_finish`, the main loop's calls) and a scratch
tracer on the PC (loop tops, vblanks, drive commands and responses, sectors, `Cd_supervise`, the ring callback, the queue head at each finish), all reverted.
Passes are the jev probe's (the pass at which `Cd_request_finish` is entered; `cd` changes one pass later). Finishes 15-19 are kind-4 XA reads of file 209
(`Cd_state_read_range`, channels 0-4, enqueued by the text command `Moji_cmd_8F_cd_load`), 20 is kind 2 (a Pause), 21 kind 7, 22 a kind-6 load.

| finish | request | Redux issue / finish | PC issue / finish | class |
|---|---|---|---|---|
| 15 | XA ch 0, 0..0xE0 | 4549 / 4549 | 4549 / 4550 | (b) Seek bit: +1 |
| 16 | XA ch 1, 0..0x1A0 | 4611 / 4611 | 4612 / 4613 | (b): +1 inherited (issue), +1 own |
| 17 | XA ch 2, 0..0xC0 | 4710 / 4710 | 4712 / 4713 | (b): +2 inherited, +1 own |
| 18 | XA ch 3, 0..0x140 | 4773 / 4773 | 4776 / 4777 | (b): +3 inherited, +1 own |
| 19 | XA ch 4, 0..0x1C0 | 4847 / 4847 | 4851 / 4852 | (b): +4 inherited, +1 own |
| 20 | kind 2 (Pause) | 4949 / 4949 | 4954 / 4954 | (b) inherited: +5, no own lag |
| 21 | kind 7 | 5112 / 5114 | 5112 / 5114 | none |
| 22 | kind 6 | `cd` 22 by 6028 (step-2 log) | `cd` 22 from 6552 unpatched, by 6028 with the byte charge | (a) of finish 14, through the replay's divergence at 5206 |

Each XA read issues Setfilter, Setloc and ReadS with `CdControlB`, and state 3 of `Cd_state_read_range` ends the request once the status byte of ReadS's own
response (`Cd_last_status[0]`) has Read (0x20). On Redux it has it at once, and the finish follows the ReadS by ~28,300 cycles (7.5 ticks) in the same pass. On the
PC the response is 0x42 (Seek: psx-spx's implicit seek until the first sector), so state 3 waits for the next pass's Getstat (0x22). `Moji_cmd_8F_cd_load`
tests the same byte (`Cd_is_reading`), so the text resumes a pass later too. The next clip's request is enqueued by the text one pass later than the time
before, so the lag grows by one per clip: 1, 2, 3, 4, 5. Finish 20 is the Pause the text issues after clip 19 and carries its +5. Finish 21 is not tied to
the text and lands in Redux's pass. Drive time is not the cause: the clips' ReadS-to-Pause spans agree to the pass (Redux 4549-4600, 4611-4701, 4710-4755,
4773-4844, 4847-4943; PC 4549-4601, then each span the same length, shifted by the issue lag), and load 10's ReadN-to-last-sector span is 31,804.4 ticks on
Redux and 31,802 on the PC. No class (c) case was found. One small class (d) difference is left: clip 15's Pause comes at 4601 on the PC (4600 on Redux) with
the Seek bit dropped too. It does not carry on (clip 16 is enqueued in Redux's pass 4611 all the same), and it was not traced further. The `txt` difference from 4550 and `ask` from 5096 come from the same chain.

**Scratch proofs** (reverted; the PC from pass 0 to 4560, step 1, against a Redux log of the same span, step 1, ~3 min): (1) the byte charge of all three
byte-copy loops of `Cd_state_read_chunks` (the same 8-instruction body, the count reloaded each byte; ~17.9 cycles a byte at every call, so finishes 2-12 move too,
unlike m7-cdlag1's scratch); (2) the Seek bit dropped from the status (Read shown from the first response, as on Redux); (3) the thread time Redux spends in
`func_80012C80` (the thread scheduler, i.e. the game's threads) in passes 4119 (28 ticks) and 4120 (12.4 ticks), charged after it. Finish passes 1-15:
Redux 14, 42, 131, 174, 185, 194, 202, 3328, 3417, 4228, 4252, 4257, 4420, 4481, 4549. The PC unpatched: 14, 43, 132, 175, 186, 195, 204, 3330, 3419, 4230, 4254,
4260, 4420, 4482, 4550 (+1 from finish 2: byte loops of load 2; +2 from 7: XA read 7, the Seek bit; +3 at 12: XA read 12). With (1) and (2): equal to 9, then
10-12 a pass early (4227, 4251, 4256), because Redux issues load 10's ReadN at vblank + 21.2 ticks in pass 4120 (`func_80012C80` ran from + 7.9 to + 20.3; it
usually takes 0.7) where the PC issues it at + 1. The last sector then lands 14 ticks after the top of pass 4227 on Redux and 2 ticks before it on the PC.
With (1), (2) and (3): every finish 1-15 equal, and every state field of the jev probe equal from pass 142 to 4560 (`win` differs in passes 1-141 on every
variant, the unpatched one too). With (1) alone, finish 10 lands right only because the Seek bit makes its ReadN a pass late (4121): the two errors cancel.

**12k replay** (PC passes 4400-12000, step 2, against `cdlag-rx-12k`): unpatched, the player first differs at 5206. With (1), or (1) and (3), the Seek
bit kept: the player fields agree to 6480 and first differ at 6482 (the game-over jingle, `SsIsEos`, D9); `cd` and `txt` differ from 4550 and `ask` from 5096
(the Seek chain above), and `rand_calls` agrees to 6748. With (1), (2) and (3): **every field equal from 4400 to 6480**; the first difference across the compared
fields is at 6482, the jingle, field by field: cd/x/y/z/yaw/hp/stun 6482, gmode 6556, rand_calls 6750, msg/txt 9844, ask 10698, sel 11216,
lock/fire 11452. So on this script the PC's remaining CD-timing differences are the game's own CPU time (a) and the kept Seek-bit deviation (b).

**What a timing model would need** (Redux cycles; a tick is 3,763.2 cycles, a vblank 150 ticks): the byte-copy loops of `Cd_state_read_chunks` (three sites,
~17.9 cycles a byte; this script copies 248 to 10,884 bytes a load); the game threads run by `func_80012C80` (0.7 ticks in a quiet pass, 12.4 and 28
in passes 4120 and 4119; `Cd_supervise` itself, which follows it, runs at vblank + 40 to 50 ticks in ~3,100 of the first 4,559 passes, the title and menu, and
at + 5 to 15 in play), so a per-routine charge cannot cover it alone: it needs the CPU time of game code in general, or a per-pass measure from Redux; the
block copy `func_800176DC` (~3,650 cycles a 2 KB sector) changes nothing on this script. The Seek-bit deviation is the user's ruling (kept); with it kept,
the (a) charges alone give player-field agreement to the jingle, not `cd`/`txt` agreement.

**Runs of the player on the PC backend (2026-10-18)** (wall = the game's run, not the whole command; the machine was shared with other jobs, load 30+ on 24 cores, at the end):

| backend | preamble | what | stop reason | passes | steps | wall | queries | dollars |
|---|---|---|---|---|---|---|---|---|
| pc | default (3 START) | `--dry-run`, seeded | `end pass` | 22,512 | 3,002 | 5 s (14 s with the 2 replays, both MATCH) | 0 (dry) | 0 |
| pc | the user's route, `--from-pass 3262` | `--dry-run` | `player quit: the player died` | 18,460 | 2,533 | 5 s (6 s) | 0 (dry) | 0 |
| pc | default | `--dry-run --end-pass 12000`, cross-check | `end pass` | 12,000 | 1,250 | 3 s; Redux replay 577 s | 0 | 0 |
| pc | the user's route | `--dry-run --end-pass 15000`, cross-check | `end pass` | 15,000 | 1,957 | 6 s; Redux replay 682 s | 0 | 0 |
| **pc** | **the user's route, `--from-pass 3262`** | **real Jev, `--max-dollars 0.25`** | `end pass` | 21,274 | 3,002 | 484 s | 2,111 HTTP attempts | $0.1227 (2.92 M input, 258 k output tokens) |
| redux | default | the same dry run, `--end-pass 4700`, for comparison | none: the 900 s wall-clock timeout hit at pass 4500, the first step (135 CPU-seconds used; the machine's load was 35 on 24 cores) | 4,500 | 0 | >900 s | 0 | 0 |

For the Redux row: the live Redux run was starved by other jobs and never got to its first question; its CPU time shows the cost of the preamble alone. A Redux replay costs about 50 ms of wall time per pass when the machine is quiet (164 s for the route's 3,262 passes, 577 s for 12,000),
the PC build 0.2-0.4 ms (1.2 s for the same 3,262): about **150-200 times faster**. No run on the PC backend stopped at a `pc_missing_*`: every run stayed
in the first area of stage 0 (stage 0, window 0x13 / 19). The real run's agent asked 2,111 times, never fell back to the rules, was never hurt (min health 80),
visited 3 cells and spent most steps (1,581 of 3,002) with nothing left to visit in the pocket it stood in: the route's end is a corridor wall, not the door
(see the item-3 table), so the real run could not meet `Scene_door_dispatch`. Its cross-check: `SAME to pass 15616` (see above).

### First real run (r4's player, 2026-10-08) and what it showed

The first live run (`--max-queries 1500`, Jev `jev-latest`) cost **$0.0579** (1,379,550 input tokens, about 920 a request, 177,000 output
tokens) in 757 s, key in no file, both replays MATCH. But Jev **walked 5 steps and then confirmed 1,495 times**: a message window opened at pass
4526 and `msg` stayed 1 to the end; position never changed, `stuck` stayed false (not counted while a window is open), `cancel` was never tried,
Jev's confidence was 0.62-0.95. The instructions said "choose confirm to turn the page", and it did.

*Diagnosis* (scripted replays with the slot area dumped every 2 passes, `MML_JEV_WATCH`; nothing needed a key): the window is the first
tutorial's. Its text types for about 400 passes (one glyph every 5-29 passes, the pad does not speed it), then a second page, then the 13x3
window "Read instructions again?" whose selection starts on **Yes**. `confirm` takes Yes, the text starts again (the parse position jumps
from `0x801531d1` back to `0x8015311b`) and the loop is 156 passes long; the 4-on-2-off `CROSS` tap was never the problem (pages turn with
it). The hand play path moves the selection first (`RIGHT,8` at pass 5320, byte +0x71 of the slot 0 -> 1) and `CROSS` then closes the window
(flags `0x87008800` -> `0x87528000` -> `0x00508000`, `msg` 0 at pass 5388). So there was no stuck game and no state field that said "stuck"
because the window *did* change: its text restarted. Replaying Jev's own script (`real-1/script.txt`, cut at pass 6300) shows the loop
in 156-pass turns from pass 5072 on.

*Fix*: `ask`, `sel` and `txt` in the state line (table above); the code answers a question itself (right to the second answer, then confirm;
the other answer if the text restarts after a confirmed question) and treats a window that does not change (30 steps), stays open (300 steps)
or restarts its text (4 times) as stuck, trying `cancel, confirm, right, left, forward, back, attack, wait` one per step. The request grew by
`question_open` and `steps_in_window` (2,130 bytes against 2,085, about 930 tokens). **Proof without a key**: `play --dry-run --dry-decider
tutorial --end-pass 6200` (confirm in a window, else forward) took 284 steps, asked 267 times, the code handled the 2 question steps; the
window opened at pass 4530, the question at 5076 (`ask` 1, `sel` 0), `sel` 1 at 5082, `msg` 0 at 5088, replays MATCH twice. The hand path
(`replay`, same fields) has the same window at the same place (x 2822, z -5633), the same text offset at the question (`txt` 1389009), and its
window closes at pass 5388; the scripted player's at 5088, 300 passes sooner because its `CROSS` taps turn the pages earlier, and at pass 6200 it
stands at z -11743 (hand path: z -9889).

Tests: `tests/test_jev_play.py` (HTTP mocked, no key needed): request shape, key sources and file rules (symlinked ancestors, a mode changed before the open, a FIFO), redaction through the agent and the persisted files, retries, the three caps per attempt and the dollar reservation, the request log order and confinement, the partial script, the press-script
round trip and the recording-to-presses conversion, the probe-log parser, stuck detection, the agent's replies and fall-backs, and that the
request holds only numbers, booleans and our words.

### The first fight (real-3, 2026-10-08) and what it showed

The third real run (final r8 code, 304 queries, 16 cells) died at pass 6438: health 80 -> 0 between passes 5592 and 6246. Redux replays of its own
press script (`real-3/script.txt`; replay is deterministic, the same hits at the same passes) with `MML_JEV_WATCH` dumps of the player record
and the enemy table, and screenshots (`MML_JEV_SHOTS`, new; `MML_JEV_WATCH_FROM`, new: the dump starts at that pass), showed:

* Six hits land, at passes 5594, 5824, 5836, 5990, 6242 and 6434 (health 80, 60, 52, 36, 16, 0, -8). Each hit **knocks the player down**: the
  halfword at `Player_work+0x168` (`0x800B5318`, `stun` in the state line) is `0x0101` from the hit for about 26-28 passes (~5 steps at the
  6-pass step) and the game takes no pad input in it.
* Jev never chose an attack in this run; every `R2+SQUARE` step was the code's hurt fire, 3 steps after each loss. All 42 sampled passes with
  `R2+SQUARE` held lay inside a knock-down window; in the 370 sampled passes the "shot accepted" bit (`fire`, bit 0x80 of `0x800B5324`) was never
  set. The fire sat wholly inside the knock-down, so it never shot once.
* `R2+SQUARE` itself works: held 100 passes from pass 5995 on a replay of the same run, the player turns to the enemy, shoots, an enemy dies, and
  health stays 40 over the whole hold. The hand play path (21 presses, `docs/hard-ptrorder.md`) also takes hits in this corridor (health -10 by pass
  6468 in the replay, `fire` set in 12 of 600 sampled passes): the corridor is not survivable by chance, only by shooting once the player is up.

*Cause*: the code's hurt fire was 3 steps long and began at the step the hit showed, i.e. inside the ~5-step knock-down. Every shot was pressed
into a player who could not act, and then Jev (who walks) was asked again.

*Fix* (`tools/pc/jev_agent.py`, `redux/jev_probe.lua`): the state line gains `stun`, `lock` (bit 0x02 of `0x800B5324`, GUESS: a target is locked)
and `fire` (bit 0x80, GUESS: the shot is accepted); only `stun` decides anything. The hurt fire is now `HURT_FIRE_STEPS` = 10 steps **counted
once the player is up**: a step in which `stun` is set is fired but not counted. `HURT_FIRE_MAX` = 30 is the cap on all fire steps (knocked
down or not) between two queries, so a flag that never clears cannot hold the fire; the fire still goes through `Agent.code_owned_step`, so the
r8 bounds (caps checked on every step, `CODE_IDLE_MAX`, `CODE_RUN_MAX`) apply unchanged. A new hit renews the count. The request gains the
boolean `knocked_down` and the instructions say so (`summary` gains `stun_steps` and `fire_seen`). An older log without the keys still parses
(`stun` 0).

*Key-free check* (`play --dry-run --seed N --end-pass 7000`, the random decider; no key, nothing sent): see the report of m7-jevfight-r1 for the
numbers. With the old constants (3 steps, 12 max, no knock-down awareness) the same seeds gave: seed 1 min health 12, seed 2 **died at pass
5976**, seed 3 min health 32. With the fix: seed 1 min health 8, seed 2 min health 20, seed 3 min health 64, none dead at pass 7000.

### The first corridor (m7-jevnav, 2026-10-09) and what it showed

real-4 survived the first fight but visited 16 cells, as real-2 and real-3 had, and answered `left` 838 times in 1,502 steps. Evidence
(`real-4/probe.log`, replays under `build/pc/jev/expA`, 13 screenshots of the hand play path with `redux_frame.py --moments`, two identical runs;
the pictures stay under `build/pc/jev-shots/`, never committed):

* **The controls were mislabelled.** Replays of one press at a time: the d-pad `UP`/`DOWN` walk along the facing (~160 units per 6-pass step);
  d-pad `LEFT`/`RIGHT` **strafe** (the yaw does not change); `L1`/`R1` **turn on the spot** (L1 lowers the yaw, R1 raises it, ramping to ~430 units
  a step; 4096 units a turn; the facing is `(-sin, -cos)` of the yaw and its left `(cos, -sin)`; position x/z, yaw 0 walks toward -z). Jev's
  `left` ("turn or move left") was a strafe into the wall of the corridor, `sidestep_left` (L1) a turn that moves nothing.
* **The first area is larger than the 16 cells every early run saw (corrected in m7-jevnav r2; the first version of this paragraph called it
  "one corridor, all of the area", which was wrong).** The first nav runs saw a strip x 2593..4063, z -4833 down to a dead end at -11743, and the
  r1 agent's wall memory (see "Why the strip looked closed" below) made it look closed. Across the eight retained trajectories (`nav-f1`, `nav-f2`,
  `nav-r1..3`, and the three r2 frontier runs) the player stood in **55 distinct 512-unit cells**: x from -4575 to 4532, z from -12255 to -4129
  (the five nav runs alone: 21, the strip plus (6,-10), (7,-10), (7,-9), (8,-10), (8,-9) near the start, the last at x = 4532, and (5,-21), which `nav-f1`
  stood in at pass 5298; `real-3` and `real-4` add no cell). This is **observed coverage, not a measured boundary**: no run stopped because nothing was left to visit. The cells form a "U"
  with a crossbar: the strip at cell x 5 (z -10..-23), a mirror strip at x -7 (z -10..-23), a crossbar along z -20 between them, and a centre
  column at x -1 going north to z -24 (-12255). A tutorial window ("Read instructions again?") opens ~pass 5100-5300 after a text, enemies (green
  robots) enter around pass 5500.
* **Why `left` for 838 steps.** The cell grid was in world compass directions and counted the cell behind the wall (`x_minus`) as 0 visits, so
  "move toward the fewest-visits neighbour" meant pressing into the wall; the alternating `left` and `forward` kept `nomove_streak` from
  reaching the escape; nothing remembered a wall; and the options were not relative to the heading.

*Fix* (`tools/pc/jev_agent.py`; every number sent is derived from RAM, the rest is our own words): options renamed to what they do
(`sidestep_left`/`sidestep_right` d-pad, `turn_left`/`turn_right` L1/R1); a wall memory (`WALL_AFTER` = 2 failed walks out of one cell in one
direction, not counted while knocked down or in a window, forgotten by a walk that went through); a BFS over visited cells to the nearest
unvisited one, told as `unexplored_is` (a heading-relative sector or `nowhere_reachable`) and `unexplored_cells_away`; `what_each_move_leads_to`
(`wall` / `unvisited` / `visited_N_times` per walking option) replaces `neighbour_cell_visits`. The code owns three more bounded rules, all
through `code_owned_step` and counted in the summary: a turn streak longer than `TURN_STREAK_MAX` = 12 is replaced by a step toward the
unvisited cell; after `STALL_STEPS` = 45 steps with no new cell the code walks to it (`EXPLORE_MAX` = 30 steps, `EXPLORE_COOLDOWN` = 40);
and when no reachable cell is unvisited it gives `FIGHT_STEPS` = 12 steps of lock-on fire every `FIGHT_COOLDOWN` = 40 steps (**guess**:
that fighting, or the events it causes, is what opens the way on; nothing measured says so). `play --dry-run --dry-decider frontier` is the
decider that follows `unexplored_is` (`tutorial` and `random` remain).

*Why the strip looked closed, and the r2 fix (m7-jevnav r2, review of r1 P1).* The game does **not** slide along a wall for a steep heading: any component of a
move that points into a wall blocks the whole move (measured at the `nav-f2` dead end, x 2593, yaw 2627; a shallow heading does slide, see r3 below). The r1 memory counted every failed walk out of a cell as evidence
against that cell edge, so the two oblique `sidestep_left` presses of `nav-f2` at passes 5778..5790 (world direction (-0.62, +0.78), half of it
along the x = 2593 wall: the game stood still) made `z_plus` of the dead-end cell (5,-23) a "wall" although the player had walked in through it.
The way out was then gone from the map and the agent reported `nowhere_reachable`, and began its fight bursts, with the rest of the area
unseen. Now (`Agent.failure`, `note_crossing`, `walk_action`): a failure is evidence only for the edge along the move's dominant axis, and
only when the edge failed `WALL_AFTER` = 2 times and the failures rule out a side wall as the cause (r3 below: one *exactly* cardinal, or two with
the minor component on opposite sides from the same spot), so oblique failures only produce the word `blocked_from_here` for that option; an **observed crossing** of an edge (the player was in one cell, then in its neighbour) is never a
wall and clears that edge's failures; and the code's own walk turns the player to line a move up (at most `ALIGN_TURNS_MAX` = 6 turns, never
reversing within a run, `ALIGN_EPISODES` = 2 per edge) before it presses it, which is where a cardinal wall comes from. Regressions:
`nav-f2`'s retained states (passes 5574..5802, the corridor behind the dead end stays searchable), an independent no-slide collision model
(`_sim(noslide=True)`, 69 cells: no `nowhere_reachable` and no fight burst while a cell remains), the crossing and alignment rules; with the r1 behaviour restored four of them fail. The new rules are under the run bounds like the old ones:
a spent query or dollar cap ends each of walk, line-up turn, wall-walk and fight burst without a query (8 cases) and the turn cut (2), mixed-rule seeded
streams assert the shared `code_run` / `code_idle` counters, the idle and run stops and that every rule ran, streams of sustained turn answers
must trigger the turn cut within `TURN_STREAK_MAX`, and the review's mutation (`code_owned_step` returning at once for `explore` and `fight`)
fails 11 tests (it is also a test: `test_the_guard_bypass_mutation_is_caught`).

*Not established*: what leaves the area. The hand play path (`docs/hard-ptrorder.md`, "The play path"; Redux, 2,600 passes of walking, a window, turning,
lock-on and shooting, to pass 7000; the player dies at ~6500 and the Game Over screen follows) and a scripted frontier walk with lock-on fire (`r2-front`, to pass 6600; and the 4506 run
to 10000) were replayed with `MML_JEV_WATCH` on `Sce_flag` (`0x800BE378`, 0x80 bytes), `Game_work` (`0x800C1B10`, 0x210) and `Scene_work`
(`0x800C4C48`, 0x100) every 30 passes (`jev_run.run_probe(..., watch=...)`, now published as `watch.txt` beside the probe log):
**nothing leaves the area.** `Game_stage` stays 0 and the window word 0x13 the whole time; the only game-mode changes (the hand path, logged from pass 4400) are 3 -> 2 -> 3
at passes 4424..4484 (the first text) and 9 at pass 6500 (Game Over); the three frontier runs, logged from 4500, stay in mode 3; the only `Sce_flag` byte that changes is +0x70
(0 -> 0x40 at pass 4440, the first tutorial text; +0x3F 2 -> 0 at pass 6870 in the hand path is after the Game Over), and `Scene_work`'s only
changes are at the same pass (+0x0, four bytes 95 -> 105). A walk over 50 cells, with the hurt fire and the lock-on, changes neither. So **nobody knows the exit yet**:
no kill, no cell and no text so far moves a progress word. The only lead is the centre column (x ~ -33, z = -12255, the north end of the
x -1 column, where the 4506 run stood still and fought at health 4 -> 0 in its last 160 passes): the farthest point any run reached.
That is a lead, not a finding.

*Key-free check, r1 code* (`play --dry-run --end-pass 10000`, Redux headless, nothing sent; each run replayed twice, every replay MATCH; **superseded**: the 16 cells, the 8 walls and the 13 fight bursts of the frontier rows came from the false walls above):

| decider | steps | asked | cells | walls | min health | died | code walks / fight bursts |
|---|---|---|---|---|---|---|---|
| frontier (r1 code, no fight rule) | 917 | 797 | 16 | 8 | 6 | no | 60 steps in 2 walks / - |
| frontier (with the fight rule) | 917 | 652 | 16 | 8 | 14 | no | 60 in 2 / 156 steps in 13 |
| random seed 1 | 917 | 579 | 13 | 8 | 42 | no | 284 in 12 / 0 |
| random seed 2 | 917 | 556 | 13 | 8 | 26 | no | 304 in 12 / 0 |
| random seed 3 | 917 | 583 | 11 | 8 | 64 | no | 299 in 13 / 0 |

(replay 1/2 and 2/2: `MATCH (917 state lines, end pass 10000, ...)` for all five; one seed-3 attempt stalled in the BIOS at the logo, frame 660, a
Redux flake before any agent code ran, and was rerun.) What this table shows is the controls and the direction words working (the frontier walker needed ~150 steps for the strip where real-4 needed 1,502; the random decider's turns no longer run on). Its conclusion that the 16 cells were the whole area is withdrawn.

*Key-free check, r2 code* (`play --dry-run --dry-decider frontier --end-pass 10000`, same machine; the `--from-pass` values differ only to show that
the result is not one lucky timing):

| from pass | steps | asked | cells | walls (edges seen crossed) | min health | died | code walks / fight bursts | replay |
|---|---|---|---|---|---|---|---|---|
| 4500 (default) | 348 | 202 | 16 | 5 (15) | -10 | yes, pass 6588, in the dead end at z -11297 | 75 in 3 / 0 | 2/2 MATCH |
| 4506 | 916 | 649 | 50 | 67 (49) | 0 | no | 181 in 7 / 0 | 1/1 MATCH |
| 4530 | 912 | 626 | 46 | 61 (45) | 2 | no | 200 in 7 / 0 | 1/1 MATCH |

No run reported `nowhere_reachable` or began a fight burst, and none left (0, 0x13). The 4500 run died before it had returned from the dead end
(the strip's enemies reach the same spot where the hand play path dies at ~6590); with five walls found, all at z -22/-23 (the dead end's box),
the way back stayed open in its map. The two other runs walked the crossbar and both side strips (the grid they covered is the "U" above).

No r2 run reports a walk-out of the dead end or starts a fight burst (the default run dies in the dead end), so the fight rule has not been exercised
and nothing here recommends a keyed run to test it. What is missing is the exit itself (see "Not established" above): the only location to investigate is the
centre column's north end (x about -33, z -12255), where the retained 4506 trajectory stood still at the farthest point reached. A key-free measurement of it
would be a scripted dry run (`play --dry-run` or `replay` of a press script that gets the player there) with `MML_JEV_WATCH` on the same three regions, to see
whether anything near that point moves a progress word; it establishes no exit or kill condition, and a keyed run waits for such evidence.

*Side walls and nearly cardinal heads (m7-jevnav r3, review of r2 P1).* The r2 rule took a minor component under 0.02 of the major (about one degree) as
proof that a failure was the major edge's. It is not: with no slide, even 0.0046 of minor component into a flush side wall (the review's start (3473, -4167,
3793): yaw 4093 at (4063, -7551), `forward` = (+0.0046, -0.99999), 0.7 units of 160) stops the whole move, so the open edge ((7,-15), z_minus) was walled.
Now `EXACT_TAN` = 0.001 (0.06 degrees: a heading on the axis to within the rounding of a step), and two failures with the minor component on opposite sides
count only when made from the same spot (an actual failed attempt of each sign, their positions along the minor axis within `SAME_SPOT` = 64 units, which a turn on the spot leaves at 0; the failed positions are kept, at most `SPOTS_MAX` = 16 per sign, and nothing between two of them counts as observed (r4)): a side wall
within reach can stop only one of them, whereas the same two failures at opposite walls of a passage prove nothing. A one-sided failure keeps the line-up turn
coming (`ALIGN_EPISODES`), toward the axis and past it; the turn (26 degrees) overshoots the 19-degree window for a nearly cardinal head, the walk then tries that
oblique heading at once, and if it fails from the same spot the edge is a wall, if it moves the player the failures are forgotten. Two more rules came from
the first live check of this fix (the 4506 dry run stood in the dead end for 750 steps with 16 cells): **the game does slide along a wall for a shallow
heading** (`sidestep_left` at yaw 1865, (-0.96, -0.28), at x = 2593: x unchanged, z moved 44 a step; the steeper (-0.62, +0.78) at the same wall stood still, so
"no slide" holds only for steep headings), so a move that went nowhere along its edge's axis but slid along the other one, in the commanded direction and by at
most `SLIDE_MAX` = 200 units, the displacement along the edge's axis itself below `MOVE_EPS` in absolute value (a carry backwards along the axis is not a slide; r4), counts as a failure of that edge, conclusive at once (the other component got through); and when the escape override is due
(`ESCAPE_AFTER` blocked presses) while the edge the walk wants has one-sided failures and line-up runs left, the walk's turn (`confirm`) comes before the
escape sequence, which would otherwise lead the player away from the spot for ever. Regression: the review's start in the independent no-slide property (both
deciders, 900 steps, every wall found borders the outside of the box), its stationary states (`SIDE_WALL_STATE`), the cardinal and the far-apart cases, the
turn-past-the-axis confirmation, the slide rule with its three negatives, the escape-before-confirm test, a 5,000-step no-slide walk from that start (no wall
inside the box, 25 or more edges found, 50 or more cells) and a sliding model (`noslide=False`) from three starts (no wall inside the box, 30 or more cells).
Measured in the two models (cells covered after 2,500 steps; the box has 69 cells; false walls 0 in all 40 runs), starts (2822,-4833,0), (2593,-11743,2627),
(4063,-1,1100), (3000,-8000,2627), (3473,-4167,3793), the frontier decider then the tutorial decider: no-slide 69 69 34 69 58 | 34 51 32 50 34, sliding
69 69 69 54 36 | 34 61 60 55 33. **Not solved:** several starts stall below 69 (an edge whose failures stay one-sided, or a decider that keeps pressing into a
wall); r2 reached 69 from (3473,-4167,3793) only through the false wall. Live key-free dry runs of the final code (`play --dry-run --dry-decider frontier
--end-pass 10000`, replay 1/1 MATCH each): from pass 4506 **24 cells**, 39 walls, no death (r2: 50 cells; the first r3 commit: 16), the last ~340 steps spent
alternating between (1493,-10024) and (1550,-10207) on the crossbar after reaching its west end (cell x 2, z -20); from 4530 **41 cells**, 63 walls (r2: 46). So
the live walk covers less than r2's did from 4506: the false-wall-free map is also a less lucky one, and the oscillation on the crossbar is an open walker defect.

### What leaves the first area? A key-free measurement (m7-jevexit r1, 2026-10-09; r2 corrects it)

**Supported: no exit and no stage change found.** In the measured runs (the 21-press hand path, the walker's `fight-d1` run, the north-end interaction
script `exit-r1-e1.txt`, and the r2 walks below) nothing wrote the stage-change request byte (`Game_work`+0x81, 0x800C1B91), `Game_stage` (0x800C1B60), the
area byte (0x800C1B61), the spawn/request record (`Stage_request..`, 0x1A bytes) or the window word (0x80100000) after the title/tutorial set-up (passes about
4119-4502: the load of the stage and `func_80101260`, which fills the record once), and the hand run's death path (6495-6496) is a state-byte change only.
**Not supported: that the area has no progress.** The scenario flags (below) do change in the first area; they are progress candidates (what the area's
hint messages have been read), not an exit signal, and `jev_agent` still has no goal field: the flags that changed are bookkeeping of messages, and
nothing in the evidence ties one of them to leaving (see "The lead").

*Tools (diagnostics only, `replay`).* `--wwatch 0xADDR:0xLEN[,...]` (`MML_JEV_WWATCH`): Write breakpoints on the ranges, from `--wwatch-from`, at most
`--wwatch-max` (default 20000) lines, to `<out>/wwatch.txt`. **r2 changed what a line means.** Redux calls a Write breakpoint *before* the store executes (the
r1 money counter trailed the game's values by one store: the pre-store bytes were logged as `new`). The log is now `redux/jev_wwatch.lua` (tested under
LuaJIT in `tests/test_jev_play.py`, four tests: consecutive changed/unchanged stores, the final store seen at the next pass or the end, widths, range edges,
the start pass and the cap, and r3's eight-byte and 40-byte block writes whose every byte is asserted; old and new are formatted byte by byte, no numeric conversion): each store is kept pending with its pre-store bytes (the bytes of its width inside the watched ranges) and is settled at the
next callback (every store touching a watched byte calls back first), at the top of the next pass or at the end of the run, when the post-store bytes are read.
A line is `wr <pass> 0x<addr> w<width>[ n<observed>] pc= ra= old=<bytes> new=<bytes> <cause>` for a store that changed a byte it touches (old and new of the
same store); stores that left the bytes as they were are counted only, and the file ends with `wsum stores= changed= unchanged= capped=`. A write that
bypasses the breakpoints (a DMA the emulator does not report) would be attributed to the last store of the range. `--shots P,P,...`: the display area of those
passes as `<out>/shot<P>.raw` (game output under `build/`, never committed). `--watch`/`--watch-every`/`--watch-from` are reachable from `replay`.

*Non-perturbation, as measured.* With the r2 write watch on 0x800BE378..0x800BE477 (the flag region), 0x800C1B2C..37, 0x800C1B60..61, 0x800C1B91, 0x800C3558..71
and 0x80100000..03, plus `--watch 0x800BE378:0x100 --watch-every 6`, the replays of the r1 scripts reproduce the r1 runs: `fight-d1` to pass 6700 `compare with
exit-r1-d1/probe.log: MATCH`, end picture SHA-1 c21ed617...; the hand path `exit-r1-hand` MATCH, d4682461...; `exit-r1-e1.txt` to 6900 states identical to
`exit-r1-e1`, befd0f0b.... That is a statement about those three runs and this watch set only (the Write breakpoints did not change the game's state line at
any logged pass or the end picture); the screenshot runs are different: a Redux run with the screenshot call diverged from the unrequested run from pass 5562,
so pictures are for looking and the watch runs (no shots) are what compares.

*The flag region.* `func_8001D8C0` clears the whole scenario array `Sce_flag` (0x100 bytes, 0x800BE378..0x800BE477, 0x800 flags); flag n is bit `0x80 >> (n&7)`
of byte `n >> 3` (`Sce_flag_test` reads, `func_8001DA8C` sets, `Sce_flag_clear` clears). The r1 watch covered 0x800BE378.. only partly; r2 watches all 0x100 bytes.
Changes in the three runs (pass: flag, writer `ra`):
 - 133-134 and again 4119-4120 (`func_8001D8C0(0)` from `func_800156B0`, then the stage set-up in `func_8001570C..15774` and `func_80067E5C`): flags 0x1FE, 0x38A,
   0x3C7, 0x4C0, 0x527, 0x58A-0x58F, 0x5A3, 0x5A4, 0x5C0 cleared and set again (the default state of a stage start: nothing the player did).
 - 4254 `ra=801004E8` (st00 loader code): 0x604 set; 4419 `ra=801012E0`: cleared; 4419 `ra=8001DA44`: **0x381** set (the tutorial's end).
 - **0x610** (byte 0x800BE43A bit 0x80) at 5106 (`fight-d1`) / 5386 (hand), **0x612** (0x20) at 5308 / 6020, **0x613** (0x10) at 6206-6219 (`ra=801148DC`),
   all three by the st00 box-trigger handlers below.
 - **0x631, 0x636** at 5641, **0x635** at 5724, **0x633** at 5765 (`fight-d1`; byte 0x800BE43E, `ra=80111C34`, the second st00 system `func_80111810`), and,
   in `exit-r1-e1`, **0x637, 0x634** at 6741-6758 and **0x638** at 6771 (0x800BE43F), the pads of the north-end script.
 - Nothing wrote flag 0x7B0/0x7B1 (byte 0x800BE46E/F), the request/spawn record, or the request byte in any run.

*Which st00 handlers set them.* `St00_run_entry_op_list` walks the stage's trigger list `D_8011CC9C[D_800C1B61[0]]` (indexed by the **area byte**: entries 1 and 2 are the first and second area of stage 0; 0x10-byte entries `{op, b1, ox, oy, w, h, ..., state@+8}`)
and calls `D_8011CB24[op]`. Ops 1, 2, 3, 4, 7 and 8 have the same shape: while their flag (and 0x622) is clear, **state 0**: when `func_801159F8` says the player is in
the box (the player's `s16` x and z shifted right by 9, so cells of 512 units: `(u16)(cx - ox) < w` and `(u16)(cz - oy) < h`) it sets state 1 and shows the message
`b1` (`func_80053A08(0, b1)`); **state 1**: once the message window has closed (`D_80098A58` bit 0x08000000 clear) it sets the flag and may start a voice
(`Cd_enqueue_7_id(n)`: a CD request kind 7) or a sound (`func_8002EE90`). So these flags mean "the player walked in the box and read its message". Ops 0 and 5 are voice triggers only (box entered: state 1 and `Cd_enqueue_7_id(0)` / `(0xA)`, no message, no flag), and op 6 is gated by flag 0x607. The box of cell
(ox, oy, w, h) is x in [512 ox, 512 (ox+w) - 1], z in [512 oy, 512 (oy+h) - 1] in world coordinates (player fields x = 0x800B51C4, z = 0x800B51C8):

| op | handler | b1 | box x | box z | flag (effect) |
|---|---|---|---|---|---|
| 0 | `func_801145F4` | 0 | 3072..3583 | -5120..-4609 | none: while 0x610 is clear, the box starts voice 0 once (state 1) |
| 1 | `func_8011466C` | 0 | 2560..3071 | -6144..-5633 | **0x610** (+ voice 5, sound 0x27E, `D_800B526D |= 0x40` while the message is up) |
| 2 | `func_80114774` | 2 | 2560..3071 | -9728..-9217 | **0x612** (+ voice 6) |
| 3 | `func_80114838` | 3 | -512..-1 | -10240..-9729 | **0x613** |
| 4 | `func_801148F4` | 4 | -3584..-3073 | -10240..-9217 | **0x614** (message 4 or 5 by the facing; sound 0x27E) |
| 5 | `func_80114A34` | 6 | -3584..-3073 | -8192..-7681 | none: while 0x615 is clear, the box starts voice 0xA once |
| 6 | `func_80114AAC` | 6 | -4096..-2561 | -5120..-4609 | needs 0x607 (else nothing); then message 6, **0x615** at once, message 7 and **0x61F** when no actor of the 16 slots is left in its box |
| 7 | `func_80114C88` | 9 | -512..-1 | -9728..-9217 | **0x616** (voice 0xE) |
| 8 | `func_80114D90` | 11 | -512..-1 | -8192..-7681 | **0x617** (voice 7) |

(The positions of the changes agree with the boxes: 0x610 at pass 5400 stood in cell (5, -12) at (2822, -5633); 0x613 was set about 50 passes after the player left the
op 3 box, once the message was closed. Area 2's list, ops 9-16, `func_80114E98`..`func_801156C8`, sets 0x618-0x61C; three of those handlers are still
`INCLUDE_ASM`.) The second system, `func_80111810`, is pad-edge driven: its lists of 12-byte entries (a cell box, a key flag and a target record) set 0x631-0x643
(key 0: boxes x 2560..3071 / z -5632..-4609 and x -512..-1 / z -9728..-9217; key 1: x -1536..1023 / z -8192..-7169 and z -6656..-5633), the 0x63x flags above.

*Where an exit is, and the local doors (r3 corrects r2).* It is not the request byte. `Stage_trigger_test` (called every frame for the player from `Actor_frame_update` while flag 0x200 is
clear) asks `Map_trigger_lookup` for the trigger box found a short step ahead of the player (the player's point plus the vector (0, 0, -0x40) turned by the player's angle `+0x56`)
and, by the hit's type, searches the stage's door list `Stg_ent` (scratchpad 0x50, loaded by `func_8010038C` from `D_8011AC40[D_800C1B61[0]]`: the **area byte** indexes it, entries
1 and 2 are the first and the second area of stage 0) for the entry with the hit's position. **Type 3 is the door.** In order: `rec+0xBD` must be 0 (else the function returns at once);
the gate `func_80051970` (player state byte `+9` 0, 1 or 4, `+0x184` zero, `+0x11E & +0x136` non-zero, `func_8004324C()` zero); the entry's position equal to the hit's; the player's
angle within 0x200 of the entry's angle or of that plus 0x800 (`((a - ent.ang + 0x200) & 0x400) == 0`), and by the quarter of the player's angle the player on the right side
of the door's point (for the quarter 0 the player's z not below the door's, 2 not above it, 1 and 3 the same in x); then the lock test `func_800519E4`: it passes (returns 0) only when
flag **0x7E0** and flag `0x7E0 | (ent.flags & 0x1F)` are both clear (byte 0x800BE474, bit `0x80 >> (n & 7)`; otherwise it returns 1, and shows the entry's message
`Player_post_request(0, 0, 0, ent.h4)` unless a flag of the 0x7C0 bank is set); then **`ent.flags & 0x8000` clear: set event 0x7B1 and return, a local door; set: the transfer** (fills the request
record `Stage_request`, sound `func_8002EE90(0x56, 5)`, sets 0x7B0, `func_8001F6C4`), which main state 3 (`D_80082114[3]` = `Game_play_state`) carries out: at state 3 / substate 2 a request byte of
1 maps to state 5 (`Support_screen_state`) and 2 to state 6 (`func_800164B4`, back to 3 / 2); the spawn-stage comparison is that handler's **substate 6** (`spawn->clear14 == 3`, then `rec->b50 !=
spawn->b16` sends the machine to state 1 / substate 1, the same stage to state 2 / substate 0). No st00 code writes 0x800C1B91.

Area 1's door list (stage 0, area byte 1): `(-256, 0, -9472, ang 0)` and `(-256, 0, -8448, 0)` (flags 0, so `0x8000` clear: **local doors**, not refusals) and **`(-256, 0, -5376,
ang 2048)` -> `(-256, -1, 6272, 2048)`** (flags 0x8000, `b7` = 2: the transfer to area 2, which keeps stage 0 and changes the area byte to 2; area 2's own doors lead to `(-256, -1, -5248)` and
`(-256, -385, -1920)`). The decoded rectangles and coordinates are the data's; that the hit boxes are these entries' 512-unit cells is **not measured** (the position test compares the
hit's computed position with the entry's, which `Map_trigger_lookup` derives from the trigger data).

*What consumes 0x7B1: the door object (st00, `D_8011C928`, per object from `Stg_tile_trigger_update`, state byte `+8`).* Event 0x7B1 starts a local door opening, and the lock and the tile are the conditions:
 - state 0 `Stg_tile_trigger_init`: set-up (identity matrix, the tile `Map_cell_tile` of the object's point `+0x38` into `+0x44`, `+0x2C` = the IDX node word of that tile, `+0x30` = the HED node of that
   word's first word with bit 0x1000 cleared), state 1.
 - state 1 `func_80112568` (waiting): with 0x7B1 set, **the player's tile equal to `+0x44`** and **flag `0x7E0 + (s8 +0xD)` clear** it goes to state 2 (`+0xB` = 0x10, sets event 0x7B2, sound 0x105 at the object's point). (A
   kind-4 object also queues a 0x28-byte effect record while flag 0x7E1 is set.)
 - state 2 `func_801126DC` (opening): 0x10 passes of the matrix turned about Y; at the end state 3, bit 2 of the object's flag byte cleared, sound 0x185, event 0x7B2 cleared and **the saved node
   `+0x30` stored into the tile's IDX record** (the 12-byte records at `STAGE_IDX`, node word at `+8`, index `+0x44`): that tile's collision node is replaced.
 - state 3 `func_801127A0` (open): with 0x7B0 set and 0x7B1 clear, or with 0x7B0 clear and the player's tile no longer `+0x44` (then also clearing 0x7B1), it starts the closing (state 4, `+0xB` = 0x10, 0x7B2 set,
   sound 0x106); otherwise it stays open.
 - state 4 `Stg_tile_trigger_close` (closing): 0x10 passes, then state 5, sound 0x186, 0x7B2 cleared; state 5 `Stg_tile_trigger_restore_node` puts `+0x2C` back into the tile's IDX record and the state to 0.
So 0x7B1 is the request "open the door under the player's tile" and what it opens is local: it swaps the collision node of one tile; **it is not a refusal**, and absence of a stage change after it says
nothing. That the swapped node removes the wall the walks met is **inferred, not measured** (no run set 0x7B1 or stood in a swapped tile).

*The lead, and what was tried.* Flag 0x7E0 was clear in every run: no store to 0x800BE474 in the nine write-watched runs below (r2's from pass 0, r3's from 4000), so `func_800519E4` would pass the two flags-0 doors.
The r2 walks (a) `exit-r2-sA.txt`, (b) `exit-r2-sB.txt` met a wall at z = -9761 and read as "a wall in front of the nearer doors": r3 shows the wall was met only at x >= 0 with a heading that pressed into it (UP+LEFT
at yaw 2400: a move pointing into a wall blocks the whole move, `docs/emulator.md` above). **r3 (press scripts `exit-r3-C1.txt`..`C5.txt`, not committed: sB's presses to 6143, then `LEFT,6` repeated to 6270):** the pure strafe
`LEFT` from (58, -9761, yaw 2400) moved the player at once to **(-106, -9712)**, a place no UP+LEFT walk reached, 49 units south of the wall line, inside x -512..-1, z >= -9728: the door column of the first door (cell x -512..-1, z -9728..-9217) and the box
of op 7 (`func_80114C88`, message `b1` = 9, flag 0x616). At pass 6150 `msg` = 1 (a message window), the player record's `+0xBD` = 0x40 and `+9` 2 then 0, and the player then **stood still for the rest of every run** (to pass 7200). While a window is
open `+0xBD` is non-zero, so `Stage_trigger_test` returns at its first test and no door hit can happen: 0x7B1 never set (no store to 0x800BE46E, by `wwatch`), no flag, record or request write after pass 6000. The window did not close: `UP` presses
(C2, from 6276) did nothing, and `CROSS,4` every 12 passes from 6210 to 7200 (C5; three presses in C4) left `msg` = 1 for the whole run while the text pointer `txt` moved back and forth between 1389835 and 1389967 (typing, pages and restarts); a
screenshot at pass 6300 (C6, picture only) shows the player facing a grey door-like wall with the window open and empty. **Why the window does not close, and whether it is op 7's, is not established** (the box test fits the position; the text and the
button that closes it were not found). Every run of C1-C6 ends in the same state (x -106, z -9712, hp 46; the C6 run took a screenshot, which can change a run, and agrees). So the nearer door is **reached, not refused**; whether it opens, and whether a
walk past it leads toward the transfer door at (-256, 0, -5376), is **unconfirmed**: no press script opens a door or reaches a request, and there is no goal field (`jev_agent` unchanged: a field from the flags would count message reads as progress).

*Money, corrected.* The word 0x800C1B2C written by `Game_zenny_add` (`Stage_effect_pickup_test`+0xE8 at `pc=800432B8`, `ra=80046AF4`) goes 0 -> 5 at pass 5833, 5 -> 0xA at 5835, 0xA -> 0xF at 5868
(old and new of the same store; r1 printed 0 -> 0 -> 5 -> 0xA because it logged the pre-store bytes of the next store as `new`). `Game_zenny_add(amount, k, which)` adds `amount` to it (clamped to 999,999), or
subtracts it from 0x800C1B30/34 for k = 0: a Zenny-style counter, not a progress or exit signal. The hand path's attack did not change it. No `Sce_flag` or record word changed at a kill.

*Remains.* (a) Why the window at (-106, -9712) does not close with `CROSS` (which text it is, what closes it; a screenshot with the text drawn, or the window state words, would say); (b) whether, once it is closed, a hit
(`UP` at yaw 2400 faces the door) sets 0x7B1 and the first door opens, and what a walk through it reaches (the second door at z = -8448 is the same kind; the transfer door at z = -5376 is the one that leaves the area); (c) an Exec trace of the return of
`Stage_trigger_test`'s call in `Actor_frame_update` (the hit type and parameter per pass), which would say which cells are doors without walking; (d) the `INCLUDE_ASM` handlers of area 2. A keyed run still cannot be justified by this evidence.
